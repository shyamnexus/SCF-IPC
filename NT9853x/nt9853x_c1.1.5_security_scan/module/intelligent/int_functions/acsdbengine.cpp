#include "acsdbengine.h"

#ifdef _SUPPORT_INT_V3_
#include <fstream>
#include "comm_def.h"
#include "sqlite3.h"
#include "sgstring.h"
#include "mainthread.h"
#include "acsalarmmanager.h"
#include "sgstringlist.h"
#include "featurecalculator.h"
#include "softtimer.h"
#include "timerpool.h"
#include "cmder.h"
#include "dbintf.h"
#include "aifsdbadapter.h"
#include "hddmanage.h"
#ifdef _SUPPORT_OPTEE_SECURE_STORAGE_
#include "opteemanage.h"
#endif
#include <random>
#define MIN_DB_PARTITION_SPACE_V1 (128 * 1024 * 1024LL) 
#define MIN_DB_PARTITION_SPACE_V2 (256 * 1024 * 1024LL) 
#define MIN_DB_PARTITION_SPACE_V3 (512 * 1024 * 1024LL) 

#define MAX_ACS_USERS_NUM 10000 

#define MAX_LOG_USERS_NUM_V1 10000 
#define MAX_LOG_USERS_NUM_V2 20000 
#define MAX_LOG_USERS_NUM_V3 40000 


static const char *SQLCHIP_ACSUSERS_DB = "acsusers_sqlcipher.db";

using std::ifstream;
using std::ofstream;


static bool checkSqlcipherType(const char *path, const char *key)
{
    //select count(*) from sqlite_master where type='table' and name not like 'sqlite_%';

    sqlite3 *db = NULL;
    int rc = sqlite3_open_v2(path, &db, SQLITE_OPEN_READONLY, NULL);
    if (rc != SQLITE_OK)
    {
        return false;
    }

    sqlite3_key(db, key, strlen(key));

    bool bEmptyTable = true;
    const char *sql = "select count(*) from sqlite_master where type='table'; ";
    sqlite3_stmt *stmt = NULL;
    rc = sqlite3_prepare_v2(db, sql, strlen(sql), &stmt, NULL);
    if (rc != SQLITE_OK) {
        DEBUG("sqlite3_prepare_v2() error: %s !\n", sqlite3_errmsg(db));
    } else {
        while (1) {
            rc = sqlite3_step(stmt);
            if (rc != SQLITE_ROW) {
                if (rc == SQLITE_ERROR)
                    DEBUG("sqlite3_step() error: %s !\n", sqlite3_errmsg(db));
                break;
            }

            int cnt = sqlite3_column_int(stmt, 0);
            bEmptyTable = cnt > 0 ? false : true;
        }
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);

    return !bEmptyTable;
}

static void readBlob(struct sqlite3_stmt *stmt, int col, SharedCArray &buf)
{
    int sz = sqlite3_column_bytes(stmt, col);
    const void *pSrc = sqlite3_column_blob(stmt, col);

    if (sz > 0 && pSrc)
    {
        buf.resize(sz);
        rs_memcpy_s(buf.data(), buf.size(), pSrc, sz);
    }
}

static void readFeature(struct sqlite3_stmt *stmt, int col, SharedCArray &buf,
                        int ftVerCol, uint32_t &ftVersion)
{
    readBlob(stmt, col, buf);
    ftVersion = sqlite3_column_int(stmt, ftVerCol);
}

ACSDBEngine *ACSDBEngine::m_pSelf = NULL;

ACSDBEngine::ACSDBEngine() : mStorageBytes(0), mUsableBytes(0),
                           mMinDBPartitionSpace(0), mMaxUsersNum(0), mMaxLogUsersNum(0),
                           m_pDB(NULL), mLogDbState(DBS_Stoped), m_bCancelOpt(false),
                           m_bUpdateChecking(false), m_bDefragmenting(true),
                           m_bFDBEncrypted(false), m_bFeatureUpdating(false),
                           m_bNeedRun(true)
{
    pthread_mutex_init(&mDBLocker, NULL);
    pthread_mutex_init(&mLogLocker, NULL);
    pthread_mutex_init(&mCheckLocker, NULL);

    mNotifier = SoftTimer::newTimer(this);
    mNotifier->set(30000, true, std::bind(&ACSDBEngine::notifyChanges, this));
}

static SGString formatHexStringKey()
{
#ifdef _SUPPORT_OPTEE_SECURE_STORAGE_
    SGString keystr(OpteeManage::Instance()->GetRawDataPtr(OpteeManage::DATABASE_KEY_E));
#endif

    return keystr;
}

void ACSDBEngine::create()
{
    if (m_pSelf)
    {
        return;
    }

    m_pSelf = new ACSDBEngine;
}

ACSDBEngine::~ACSDBEngine()
{
    stop();
}

void ACSDBEngine::init()
{
    if (!m_bDefragmenting)
    {
        return;
    }

    AiDBTask *pTask = new AiDBTask;
    pTask->Type = DBTT_Defragment;
    addTask(pTask);
}

bool ACSDBEngine::start()
{
    hl::mutex::scoped_lock lm(mCtrlLocker);
    m_bNeedRun = true;

    if (m_bDefragmenting)
    {
        return false;
    }

    asyncCall(std::bind(&ACSDBEngine::startDB, this, true));

    return true;
}

int ACSDBEngine::getDBUserCount(const AcsDBSearchReq &c, bool bForce)
{
    if (!bForce && updateChecking())
        return 0;

    SGByteArray cSql(userSearchCond(c).toUtf8());
    qint64 faceCnt = counting(cSql.constData(), cSql.size(), false);
    return faceCnt > 0 ? faceCnt : 0;
}

SGVector<int64_t> ACSDBEngine::getDBUsersId()
{
    SGVector<int64_t> ids;

    if (updateChecking())
    {
        return ids;
    }

    pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        pthread_mutex_unlock(&mDBLocker);
        return ids;
    }

    SGByteArray sql("select id from t_users;");
    ids = _getValues(sql.constData(), sql.size(), m_pDB, true);

    pthread_mutex_unlock(&mDBLocker);

    return ids;
}

int ACSDBEngine::processTask(Task *t)
{
    AiDBTask *pTask = static_cast<AiDBTask *>(t);

    switch (pTask->Type)
    {
    case DBTT_ValidateConfigs:
    {
        validateConfigs();
        break;
    }
    case DBTT_Defragment:
    {
        defragmentDB();
        break;
    }
    default:
    {
        break;
    }
    }

    return true;
}



int ACSDBEngine::addUser(ACSUserInfo &user, bool notify, bool force)
{
    if (updateChecking())
    {
        return AORT_UPDATING_FEATURE;
    }

    pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        pthread_mutex_unlock(&mDBLocker);
        return AORT_NO_DB;
    }

    if (!force && userReachMax())
    {
        pthread_mutex_unlock(&mDBLocker);
        return AORT_OVER_MAX_COUNT;
    }

    const char *c_sql = "insert into t_users (uuid, name, gender, floor, room, authflags, "
                            "role, sdt, edt, validcount, schedid, notify, qrcode, ftversion, "
                            "sfeature, feature, photo) values (?1, ?2, ?3, ?4, ?5, ?6, ?7, "
                            "?8, ?9, ?10, ?11, ?12, ?13, ?14, ?15, ?16, ?17);";

    int result = AORT_SUCCESS;
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, c_sql, strlen(c_sql), &stmt, NULL);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
        result = AORT_DB_EXEC_FAILED;
    }

    bool bCalcFeature = user.Photo.size() > 0 && user.Feature.isEmpty();

    if (bCalcFeature)
    {
        FeatureCalculator::featureOfImage(user.Photo, user.Feature,
                                          user.FtVersion, user.SFeature);
    }
    else if (user.SFeature.isEmpty() && user.Feature.size() > 0)
    {
        FeatureCalculator::calcShortFeature(user.Feature, user.SFeature);
    }

    if (result == AORT_SUCCESS && user.Photo.size() > 0 && user.Feature.isEmpty())
    {
        result = AORT_CALC_FEATURE_FAILED;
    }

    if (result == AORT_SUCCESS)
    {
        sqlite3_bind_text(stmt, 1, user.Uuid.constData(), user.Uuid.size(), SQLITE_STATIC);
        sqlite3_bind_text(stmt, 2, user.Name.constData(), user.Name.size(), SQLITE_STATIC);
        sqlite3_bind_int(stmt, 3, user.Gender);
        sqlite3_bind_text(stmt, 4, user.Floor.constData(), user.Floor.size(), SQLITE_STATIC);
        sqlite3_bind_text(stmt, 5, user.Room.constData(), user.Room.size(), SQLITE_STATIC);
        sqlite3_bind_int(stmt, 6, user.AuthFlags);
        sqlite3_bind_int(stmt, 7, user.Role);
        sqlite3_bind_int64(stmt, 8, user.ValidSdt);
        sqlite3_bind_int64(stmt, 9, user.ValidEdt);
        sqlite3_bind_int(stmt, 10, user.ValidCount);
        sqlite3_bind_int(stmt, 11, user.SchedId);
        sqlite3_bind_int(stmt, 12, user.Notify);
        sqlite3_bind_text(stmt, 13, user.QRCode.constData(), user.QRCode.size(), SQLITE_STATIC);
        sqlite3_bind_int(stmt, 14, user.FtVersion);

        if (user.SFeature.size() > 0)
            sqlite3_bind_blob(stmt, 15, user.SFeature.data(), user.SFeature.size(), SQLITE_STATIC);

        if (user.Feature.size() > 0)
            sqlite3_bind_blob(stmt, 16, user.Feature.data(), user.Feature.size(), SQLITE_STATIC);

        if (user.Photo.size() > 0)
            sqlite3_bind_blob(stmt, 17, user.Photo.constData(), user.Photo.size(), SQLITE_STATIC);

        rc = sqlite3_step(stmt);

        if (rc == SQLITE_DONE)
        {
            user.Id = sqlite3_last_insert_rowid(m_pDB);
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pDB));

            if (rc == SQLITE_CONSTRAINT)
            {
                result = AORT_MORE_FILE_EXIST;
            }
            else if (rc == SQLITE_FULL)
            {
                result = AORT_OVER_MAX_COUNT;
            }
            else
            {
                result = AORT_DB_EXEC_FAILED;
            }
        }
    }

    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&mDBLocker);

    if (result == AORT_SUCCESS && notify)
    {
        notifyChangesLater();
    }

    return result;
}

int ACSDBEngine::modifyUser(const ACSUserInfo &user, bool notify,
                            bool bForceModifyImg)
{
    if (updateChecking())
    {
        return AORT_UPDATING_FEATURE;
    }

    pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        pthread_mutex_unlock(&mDBLocker);
        return AORT_NO_DB;
    }

    bool bModifyImg = user.Photo.size();
    bool bModifyFeature = bModifyImg || user.Feature.size();

    const char *ftSql = (bModifyFeature || bForceModifyImg) ? ", ftversion=?14, sfeature=?15, feature=?16" : "";
    const char *imgSql = (bModifyImg || bForceModifyImg) ? ", photo=?17" : "";
    char *c_sql = sqlite3_mprintf("update t_users set name=?2, gender=?3, floor=?4, room=?5, "
                                  "authflags=?6, role=?7, sdt=?8, edt=?9, validcount=?10, "
                                  "schedid=?11, notify=?12, qrcode=?13%s%s where id=?1;", ftSql, imgSql);


    sqlite3_stmt *stmt = NULL;
    int result = AORT_SUCCESS;
    int rc = sqlite3_prepare_v2(m_pDB, c_sql, strlen(c_sql), &stmt, NULL);
    sqlite3_free(c_sql);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
        result = AORT_DB_EXEC_FAILED;
    }

    bool bCalcFeature = bModifyImg && user.Feature.isEmpty();
    SharedCArray feature;
    SharedCArray sfeature;
    quint32 ftVersion = user.FtVersion;
    if (bCalcFeature)
    {
        FeatureCalculator::featureOfImage(user.Photo, feature, ftVersion, sfeature);
    }
    else
    {
        feature = user.Feature;
        sfeature = user.SFeature;

        if (sfeature.isEmpty())
            FeatureCalculator::calcShortFeature(feature, sfeature);
    }

    if (result == AORT_SUCCESS && bModifyFeature && feature.isEmpty())
    {
        result = AORT_CALC_FEATURE_FAILED;
    }

    if (result == AORT_SUCCESS)
    {
        sqlite3_bind_int64(stmt, 1, user.Id);
        sqlite3_bind_text(stmt, 2, user.Name.constData(), user.Name.size(), SQLITE_STATIC);
        sqlite3_bind_int(stmt, 3, user.Gender);
        sqlite3_bind_text(stmt, 4, user.Floor.constData(), user.Floor.size(), SQLITE_STATIC);
        sqlite3_bind_text(stmt, 5, user.Room.constData(), user.Room.size(), SQLITE_STATIC);
        sqlite3_bind_int(stmt, 6, user.AuthFlags);
        sqlite3_bind_int(stmt, 7, user.Role);
        sqlite3_bind_int(stmt, 8, user.ValidSdt);
        sqlite3_bind_int(stmt, 9, user.ValidEdt);
        sqlite3_bind_int(stmt, 10, user.ValidCount);
        sqlite3_bind_int(stmt, 11, user.SchedId);
        sqlite3_bind_int(stmt, 12, user.Notify);
        sqlite3_bind_text(stmt, 13, user.QRCode.constData(), user.QRCode.size(), SQLITE_STATIC);
        sqlite3_bind_int(stmt, 14, user.FtVersion);

        if (bModifyFeature)
        {
            sqlite3_bind_blob(stmt, 15, user.SFeature.data(), user.SFeature.size(), SQLITE_STATIC);
            sqlite3_bind_blob(stmt, 16, user.Feature.data(), user.Feature.size(), SQLITE_STATIC);
        }

        if (bModifyImg)
        {
            sqlite3_bind_blob(stmt, 17, user.Photo.constData(), user.Photo.size(), SQLITE_STATIC);
        }

        rc = sqlite3_step(stmt);

        if (rc != SQLITE_DONE)
        {
            CDEBUG(DBG_COLOR_RED, "sqlite3_step() error(%d): %s", rc, sqlite3_errmsg(m_pDB));
            result = AORT_DB_EXEC_FAILED;
        }
    }

    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&mDBLocker);

    if (result == AORT_SUCCESS && notify)
    {
        notifyChangesLater();
    }

    return result;
}

ACSDBEngine::DBEncryptType ACSDBEngine::dbEncryptType(const char *fName)
{
    if (access(fName, F_OK) != 0)
    {
        return DET_NotExist;
    }

    if (checkSqlcipherType(fName, formatHexStringKey().toUtf8().constData()))
    {
        DEBUG("checkSqlcipherType DET_EncBySQLCipher");
        return DET_EncBySQLCipher;
    }

    ifstream rs(fName, std::ios_base::in | std::ios_base::binary);
    if (!rs.is_open()) {
        CDEBUG(DBG_COLOR_RED, "DB(%s) open failed, %s !!!\n", fName, strerror(errno));
        return DET_Invalid;
    }

    std::vector<char> header(16);
    rs.read(header.data(), header.size());

    size_t rdSize = rs.gcount();
    if (rs.is_open())
        rs.close();

    if (rdSize != header.size())
        return DET_Invalid;

    const char *dbHeader = "SQLite format 3";

    if (strncmp(header.data(), dbHeader, header.size()) == 0)
        return DET_Normal;

    return DET_Invalid;
}

bool ACSDBEngine::updateChecking() const
{
    return m_bUpdateChecking || m_bDefragmenting;
}

int ACSDBEngine::deleteUser(const ACSUserInfo &user, bool notify)
{
    if (updateChecking())
    {
        return AORT_UPDATING_FEATURE;
    }

    char *c_sql = sqlite3_mprintf("delete from t_users where id=%lld;", user.Id);
    int rc = exec(c_sql);
    sqlite3_free(c_sql);

    if (rc == AORT_SUCCESS && notify)
    {
        notifyChangesLater();
    }

    return rc;
}

int ACSDBEngine::deleteUsers(const SGVector<int64_t> &usersId)
{
    int successCnt = 0;

    if (updateChecking())
    {
        return successCnt;
    }

    pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        pthread_mutex_unlock(&mDBLocker);
        return successCnt;
    }

    beginTransaction(m_pDB);

    const char *c_sql = "delete from t_users where id=?1";
    int result = AORT_SUCCESS;
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, c_sql, strlen(c_sql), &stmt, NULL);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
        result = AORT_DB_EXEC_FAILED;
    }

    if (result == AORT_SUCCESS)
    {
        for (int i = 0; i < usersId.size(); i++)
        {
            sqlite3_reset(stmt);
            sqlite3_bind_int64(stmt, 1, usersId[i]);
            rc = sqlite3_step(stmt);

            if (rc == SQLITE_DONE)
            {
                successCnt++;
            }
            else
            {
                result = AORT_DB_EXEC_FAILED;
                CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pDB));
            }
        }
    }

    sqlite3_finalize(stmt);

    commitTransaction(m_pDB);

    pthread_mutex_unlock(&mDBLocker);

    if (successCnt > 0)
    {
        notifyChangesLater();
    }

    return successCnt;
}

SGByteArray ACSDBEngine::createUserQRCode(int64_t id)
{
    ACSUserInfo user;

    if (!getUser(id, user))
    {
        CDEBUG(DBG_COLOR_RED, "getUser(id=%lld) failed!\n", id);
        return SGByteArray();
    }

    SGString ssecs(SGString::number(time(NULL)));
    ssecs = ssecs.right(9);

    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    
    char suffix[10];
    sprintf(suffix, "%08x", (unsigned long)(t.tv_nsec % 0x100000000));

    SGString qrcode(user.Uuid.constData());
    qrcode.append('|');
    qrcode.append(ssecs);
    qrcode.append('|');
    qrcode.append(suffix);
    user.QRCode = qrcode.toUtf8();

    int rc = modifyUser(user);
    if (rc != AORT_SUCCESS)
    {
        CDEBUG(DBG_COLOR_RED, "modifyUser(id=%lld) failed, rc=%d!", id, rc);
        return SGByteArray();
    }

    return user.QRCode;
}

int ACSDBEngine::modifyValidCount(int64_t id, int validCnt)
{
    if (updateChecking())
    {
        return AORT_UPDATING_FEATURE;
    }

    char *c_sql = sqlite3_mprintf("update t_users set validcount=%d "
                                  "where id=%lld;", validCnt, id);
    int rc = exec(c_sql);
    sqlite3_free(c_sql);

    return rc;
}

SGVector< SGList<ACSCardInfo> > ACSDBEngine::getCards(const SGVector<int64_t> &userIds, bool bWithLock)
{
    SGVector< SGList<ACSCardInfo> > usersCards;

    if (updateChecking())
    {
        return usersCards;
    }

    if (bWithLock)
        pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        if (bWithLock)
            pthread_mutex_unlock(&mDBLocker);

        return usersCards;
    }

    const char *sql = "select id, userid, cardid, type from t_cards where userid=?1 "
                      "order by id asc;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, sql, strlen(sql), &stmt, NULL);
    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
    }

    for (int i = 0; i < userIds.size(); i++)
    {
        sqlite3_reset(stmt);
        sqlite3_bind_int64(stmt, 1, userIds[i]);

        SGList<ACSCardInfo> cards;

        while (1)
        {
            rc = sqlite3_step(stmt);

            if (rc != SQLITE_ROW)
            {
                if (rc == SQLITE_ERROR)
                {
                    CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pDB));
                }

                break;
            }

            ACSCardInfo info;

            info.Id = sqlite3_column_int64(stmt, 0);
            info.UserId = sqlite3_column_int64(stmt, 1);
            info.CardId = columnText(stmt, 2);
            info.Type = sqlite3_column_int(stmt, 3);

            cards.append(info);
        }

        usersCards.append(cards);
    }

    sqlite3_finalize(stmt);

    if (bWithLock)
        pthread_mutex_unlock(&mDBLocker);

    return usersCards;
}

bool ACSDBEngine::getCardInfo(const SGByteArray &cardId, ACSCardInfo &info)
{
    if (updateChecking())
    {
        return false;
    }

    pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        pthread_mutex_unlock(&mDBLocker);
        return false;
    }

    const char *sql = "select id, userid, cardid, type from t_cards where cardid glob ?1;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, sql, strlen(sql), &stmt, NULL);
    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
    }

    sqlite3_reset(stmt);
    sqlite3_bind_text(stmt, 1, cardId.constData(), cardId.size(), SQLITE_STATIC);

    rc = sqlite3_step(stmt);

    if (rc == SQLITE_ROW)
    {
        info.Id = sqlite3_column_int64(stmt, 0);
        info.UserId = sqlite3_column_int64(stmt, 1);
        info.CardId = columnText(stmt, 2);
        info.Type = sqlite3_column_int(stmt, 3);
    }
    else
    {
        if (rc == SQLITE_ERROR)
        {
            CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pDB));
        }
    }

    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&mDBLocker);

    return rc == SQLITE_ROW;
}

int ACSDBEngine::addCard(ACSCardInfo &card)
{
    if (updateChecking())
    {
        return AORT_UPDATING_FEATURE;
    }

    pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        pthread_mutex_unlock(&mDBLocker);
        return AORT_NO_DB;
    }

    char *c_sql0 = sqlite3_mprintf("select count(*) from t_cards where userid=%lld;", card.UserId);
    int lastCnt = _getValue(c_sql0, strlen(c_sql0), m_pDB, false);
    sqlite3_free(c_sql0);

    if (lastCnt >= 10)
    {
        pthread_mutex_unlock(&mDBLocker);
        return AORT_OVER_MAX_COUNT;
    }

    const char *c_sql = "insert or replace into t_cards (userid, cardid, type) "
                        "values (?1, ?2, ?3);";

    int result = AORT_SUCCESS;
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, c_sql, strlen(c_sql), &stmt, NULL);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
        result = AORT_DB_EXEC_FAILED;
    }

    if (result == AORT_SUCCESS)
    {
        sqlite3_bind_int64(stmt, 1, card.UserId);
        sqlite3_bind_text(stmt, 2, card.CardId.constData(), card.CardId.size(), SQLITE_STATIC);
        sqlite3_bind_int(stmt, 3, card.Type);

        rc = sqlite3_step(stmt);

        if (rc == SQLITE_ERROR)
        {
            result = AORT_DB_EXEC_FAILED;
            CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pDB));
        }
        else
        {
            card.Id = sqlite3_last_insert_rowid(m_pDB);
        }
    }

    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&mDBLocker);

    return result;
}

int ACSDBEngine::modifyCard(ACSCardInfo &card)
{
    if (updateChecking())
    {
        return AORT_UPDATING_FEATURE;
    }

    pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        pthread_mutex_unlock(&mDBLocker);
        return AORT_NO_DB;
    }

    const char *c_sql = "update t_cards set cardid=?2, type=?3 where id=?1;";

    sqlite3_stmt *stmt = NULL;
    int result = AORT_SUCCESS;
    int rc = sqlite3_prepare_v2(m_pDB, c_sql, strlen(c_sql), &stmt, NULL);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
        result = AORT_DB_EXEC_FAILED;
    }

    if (result == AORT_SUCCESS)
    {
        sqlite3_bind_int64(stmt, 1, card.Id);
        sqlite3_bind_text(stmt, 2, card.CardId.constData(), card.CardId.size(), SQLITE_STATIC);
        sqlite3_bind_int(stmt, 3, card.Type);

        rc = sqlite3_step(stmt);

        if (rc != SQLITE_DONE)
        {
            CDEBUG(DBG_COLOR_RED, "sqlite3_step() error(%d): %s", rc, sqlite3_errmsg(m_pDB));
            result = AORT_DB_EXEC_FAILED;
        }
    }

    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&mDBLocker);

    return result;
}

int ACSDBEngine::deleteCard(int64_t id)
{
    if (updateChecking())
    {
        return AORT_UPDATING_FEATURE;
    }

    char *c_sql = sqlite3_mprintf("delete from t_cards where id=%lld;", id);
    int rc = exec(c_sql);
    sqlite3_free(c_sql);

    return rc;
}

int ACSDBEngine::deleteCards(const SGVector<int64_t> &id)
{
    int successCnt = 0;

    if (updateChecking())
    {
        return successCnt;
    }

    pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        pthread_mutex_unlock(&mDBLocker);
        return successCnt;
    }

    beginTransaction(m_pDB);

    const char *c_sql = "delete from t_cards where id=?1";
    int result = AORT_SUCCESS;
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, c_sql, strlen(c_sql), &stmt, NULL);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
        result = AORT_DB_EXEC_FAILED;
    }

    if (result == AORT_SUCCESS)
    {
        for (int i = 0; i < id.size(); i++)
        {
            sqlite3_reset(stmt);
            sqlite3_bind_int64(stmt, 1, id[i]);

            rc = sqlite3_step(stmt);

            if (rc == SQLITE_DONE)
            {
                successCnt++;
            }
            else
            {
                result = AORT_DB_EXEC_FAILED;
                CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pDB));
            }
        }
    }

    sqlite3_finalize(stmt);

    commitTransaction(m_pDB);

    pthread_mutex_unlock(&mDBLocker);

    if (successCnt > 0)
    {
        notifyChangesLater();
    }

    return successCnt;
}

int ACSDBEngine::resetDBUsersFeature(const SGVector<int64_t> &ids)
{
    pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        pthread_mutex_unlock(&mDBLocker);
        return AORT_NO_DB;
    }

    beginTransaction(m_pDB);
    const char *sql_1 = "update t_users set ftversion=x'ffffffff' where id=?1;";
    sqlite3_stmt *stmt = NULL;
    int result = AORT_SUCCESS;
    int rc = sqlite3_prepare_v2(m_pDB, sql_1, strlen(sql_1), &stmt, NULL);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
        result = AORT_DB_EXEC_FAILED;
    }
    else
    {
        for (int i = 0; i < ids.size(); i++)
        {
            sqlite3_reset(stmt);
            sqlite3_bind_int64(stmt, 1, ids[i]);

            rc = sqlite3_step(stmt);

            if (rc != SQLITE_DONE)
            {
                CDEBUG(DBG_COLOR_RED, "sqlite3_step() error(%d): %s", rc, sqlite3_errmsg(m_pDB));
                result = AORT_DB_EXEC_FAILED;
            }
        }
    }

    sqlite3_finalize(stmt);
    commitTransaction(m_pDB);
    pthread_mutex_unlock(&mDBLocker);

    return result;
}

bool ACSDBEngine::checkDiskSpace()
{
    if (!m_bNeedRun || mDbRootPath.empty())
    {
        return false;
    }

    RS_U64 free = 0;

    if (!GetMountDevInfo(mDbRootPath.c_str(), mStorageBytes, mUsableBytes, free, 'B'))
    {
        return false;
    }

    uint64_t u64HddTotalSize = CHddManage::Instance()->GetHddSize(0);

    if (u64HddTotalSize <= (4 * 1024 * 1024 * 1024LL)) 
    {
        mMinDBPartitionSpace = MIN_DB_PARTITION_SPACE_V1;
        mMaxUsersNum = MAX_ACS_USERS_NUM;
        mMaxLogUsersNum = MAX_LOG_USERS_NUM_V1;
    }
    else if (u64HddTotalSize <= (8 * 1024 * 1024 * 1024LL)) 
    {
        mMinDBPartitionSpace = MIN_DB_PARTITION_SPACE_V2;
        mMaxUsersNum = MAX_ACS_USERS_NUM;
        mMaxLogUsersNum = MAX_LOG_USERS_NUM_V2;
    }
    else 
    {
        mMinDBPartitionSpace = MIN_DB_PARTITION_SPACE_V3;
        mMaxUsersNum = MAX_ACS_USERS_NUM;
        mMaxLogUsersNum = MAX_LOG_USERS_NUM_V3;
    }

    const float oneGBytes = 1024 * 1024 * 1024;

    DEBUG("u64HddTotalSize = %fGB, mStorageBytes = %fGB, mUsableBytes = %fGB, mDBMinPartitionSpace = %fGB",
          u64HddTotalSize / oneGBytes, mStorageBytes / oneGBytes,
          mUsableBytes / oneGBytes, mMinDBPartitionSpace / oneGBytes);

    DEBUG("mGrpMaxFacesNum = %u, mLogMaxNum = %u", mMaxUsersNum, mMaxLogUsersNum);

    return true;
}

void ACSDBEngine::setLogDbState(int state)
{
    if (state == mLogDbState)
    {
        return;
    }

    mLogDbState = state;
}

bool ACSDBEngine::formatAIStorage()
{
    pthread_mutex_lock(&mLogLocker);

    if (mLogDbState == DBS_Running)
    {
        pthread_mutex_unlock(&mLogLocker);
        return false;
    }

    int rc = rfs::format(mLogRawPart.c_str(), std::string(), rfs::BlockSizeE::_256);
    pthread_mutex_unlock(&mLogLocker);
    return rc == 0;
}

int64_t ACSDBEngine::getSnapUserCount(const ACSSnapSearchReq &cond)
{
    pthread_mutex_lock(&mLogLocker);

    if (mLogDbState != DBS_Running)
    {
        pthread_mutex_unlock(&mLogLocker);
        return 0;
    }

    AIFsSearchReq_t info;
    info.stime = cond.StartTime;
    info.etime = cond.EndTime;
    info.SType = ASST_GetSnapAcsUserCount;
    info.pReq = &cond;

    int userCnt = rfs::dbSerchCount(info);

    userCnt = (userCnt == -1) ? 0 : userCnt; 

    pthread_mutex_unlock(&mLogLocker);

    return userCnt;
}

static bool _getSnapUsers(std::vector<rfs::DiskId> &ids, SGList<SAISnapedAcsInfo> &users,
                          bool bWithFaceImg, bool bWithBodyImg,
                          bool bWithBgImg, bool bWithFeature)
{
    rfs::DataFeatGet get;
    rfs::rfsVsv infos;
    get.getPicInfo(ids, infos, DLDT_ACSUser);

    if (infos.size() != ids.size())
    {
        CDEBUG(DBG_COLOR_RED, "rfs::DataFeatGet::getPicInfo() error!\n");
        return false;
    }

    for (uint i = 0; i < infos.size(); i++)
    {
        SAISnapedAcsInfo sfc = std::make_shared<SnapedAcsInfo>();
        users.append(sfc);

        rs_memcpy_s(&sfc->Id, sizeof(sfc->Id), &ids[i], sizeof(rfs::DiskId));
        const std::shared_ptr<std::vector<char>> &info = infos[i];

        if (info)
        {
            if (info->size() < sizeof(AISnapDataHeader_t))
            {
                continue;
            }

            AISnapDataHeader_t *pHd = (AISnapDataHeader_t *)info->data();

            if (pHd->DataType != DLDT_ACSUser)
            {
                continue;
            }

            if (pHd->Version >= 1 && info->size() >= sizeof(AISnapAcsDataV1_t))
            {
                AISnapAcsDataV1_t *pSi = (AISnapAcsDataV1_t *)info->data();
                sfc->StartTime = pSi->STime;
                sfc->EndTime = pSi->ETime;
                sfc->SnapId = pSi->SnapId;
                sfc->UserId = pSi->UserId;
                sfc->Similarity = pSi->Similarity;
                sfc->AuthFlags = pSi->AuthFlags;
                sfc->EventType = pSi->EventType;
            }
        }
    }

    rfs::SearchTypeInfo imgType;
    imgType.picFix = 0x0;

    if (bWithFaceImg)
    {
        imgType.picFix |= 0x1;
    }

    if (bWithBodyImg)
    {
        imgType.picFix |= 0x1 << 1;
    }

    if (bWithBgImg)
    {
        imgType.picFix |= 0x1 << 3;
    }

    if (imgType.picFix != 0x0)
    {
        for (int i = 0; i < users.size(); i++)
        {
            std::shared_ptr<std::vector<char>> info;
            rfs::rfsVsv imgs;
            get.getPicDate(ids[i], info, imgType, imgs);

            SAISnapedAcsInfo &sfc = users[i];
            uint picIdx = 0;

            if (bWithFaceImg && picIdx < imgs.size())
            {
                sfc->FaceImg = imgs[picIdx++];
            }

            if (bWithBodyImg && picIdx < imgs.size())
            {
                sfc->BodyImg = imgs[picIdx++];
            }

            if (bWithBgImg && picIdx < imgs.size())
            {
                sfc->BgImg = imgs[picIdx++];
            }
        }
    }

    if (bWithFeature)
    {
        rfs::rfsVsv fts;
        get.getPicFeat(ids, fts);

        if (ids.size() != fts.size())
        {
            CDEBUG(DBG_COLOR_RED, "rfs::DataFeatGet::getPicFeat() error!\n");
            return false;
        }

        rfs::rfsVsv sfts;
        get.getPicShortFeat(ids, sfts);

        if (ids.size() != sfts.size())
        {
            CDEBUG(DBG_COLOR_RED, "rfs::DataFeatGet::getPicShortFeat() error!\n");
            return false;
        }

        for (int i = 0; i < users.size(); i++)
        {
            SAISnapedAcsInfo &sfc = users[i];
            sfc->Feature = fts[i];
            sfc->SFeature = sfts[i];

            if (sfc->Feature.data())
            {
                rs_memcpy_s(&sfc->FtVersion, sizeof(sfc->FtVersion), sfc->Feature.data(), sizeof(uint32_t));
            }
            else
            {
                sfc->FtVersion = NULL_AI_MODEL_VERSION;
            }
        }
    }

    return true;
}

SGList<SAISnapedAcsInfo> ACSDBEngine::getSnapUsers(const ACSSnapSearchReq &req, int start, int count,
                                                   bool bWithFaceImg, bool bWithBodyImg,
                                                   bool bWithBgImg, bool bWithFeature)
{
    SGList<SAISnapedAcsInfo> users;

    pthread_mutex_lock(&mLogLocker);

    if (mLogDbState != DBS_Running)
    {
        pthread_mutex_unlock(&mLogLocker);
        return users;
    }

    AIFsSearchReq_t info;
    info.stime = req.StartTime;
    info.etime = req.EndTime;
    info.SType = ASST_GetSnapAcsUsers;
    info.pReq = &req;

    std::vector<rfs::DiskId> diskIds;
    rfs::SearchCriteria cond(mMaxLogUsersNum, req.SortType);
    rfs::dbSerchStart(info, diskIds, cond);

    if (start >= (int)diskIds.size())
    {
        pthread_mutex_unlock(&mLogLocker);
        return users;
    }

    uint end = start + count;
    end = sgMin((unsigned int)diskIds.size(), end);

    std::vector<rfs::DiskId> reqIds(end - start);

    if (reqIds.size())
    {
        size_t bytes = reqIds.size() * sizeof(rfs::DiskId);
        rs_memcpy_s(reqIds.data(), bytes, diskIds.data() + start, bytes);
    }

    _getSnapUsers(reqIds, users, bWithFaceImg, bWithBodyImg, bWithBgImg, bWithFeature);

    pthread_mutex_unlock(&mLogLocker);

    return users;
}

SGList<SAISnapedAcsInfo> ACSDBEngine::getSnapUsers(const SGVector<AIDiskId_t> &ids, int from, int count,
                                                   bool bWithFaceImg, bool bWithBodyImg,
                                                   bool bWithBgImg, bool bWithFeature)
{
    SGList<SAISnapedAcsInfo> uses;

    pthread_mutex_lock(&mLogLocker);

    if (mLogDbState != DBS_Running || from >= ids.size())
    {
        pthread_mutex_unlock(&mLogLocker);
        return uses;
    }

    int end = from + count;
    end = end <= ids.size() ? end : ids.size();

    std::vector<rfs::DiskId> reqIds(end - from);

    if (reqIds.size())
    {
        size_t bytes = reqIds.size() * sizeof(rfs::DiskId);
        rs_memcpy_s(reqIds.data(), bytes, ids.data() + from, bytes);
    }

    _getSnapUsers(reqIds, uses, bWithFaceImg, bWithBodyImg, bWithBgImg, bWithFeature);

    pthread_mutex_unlock(&mLogLocker);

    return uses;
}

SGVector<AIFeatureID> ACSDBEngine::getSnapedFeaturesId(const ACSSnapSearchReq &req, int start, int count)
{
    SGVector<AIFeatureID> indexs;

    pthread_mutex_lock(&mLogLocker);

    if (mLogDbState != DBS_Running)
    {
        pthread_mutex_unlock(&mLogLocker);
        return indexs;
    }

    AIFsSearchReq_t info;
    info.stime = req.StartTime;
    info.etime = req.EndTime;
    info.SType = ASST_GetSnapAcsUsers;
    info.pReq = &req;

    std::vector<rfs::DiskId> diskIds;
    rfs::SearchCriteria cond(mMaxLogUsersNum, req.SortType);
    rfs::dbSerchStart(info, diskIds, cond);

    uint end = start + count;
    end = end <= diskIds.size() ? end : diskIds.size();
    int indexCnt = end - start;

    if (indexCnt <= 0)
    {
        pthread_mutex_unlock(&mLogLocker);
        return indexs;
    }

    indexs.resize(indexCnt);

    size_t bytes = indexs.size() * sizeof(AIFeatureID);

    rs_memcpy_s(indexs.data(), bytes, diskIds.data() + start, bytes);

    pthread_mutex_unlock(&mLogLocker);

    return indexs;
}

SGVector<AIFeatureID> ACSDBEngine::getSnapedFeaturesId(const SGVector<AIDiskId_t> &userIds,
                                                       int start, int count)
{
    SGVector<AIFeatureID> indexs;

    if (start >= userIds.size())
    {
        return indexs;
    }

    int end = start + count;
    end = end <= userIds.size() ? end : userIds.size();

    indexs.resize(end - start);
    size_t bytes = indexs.size() * sizeof(AIFeatureID);

    rs_memcpy_s(indexs.data(), bytes, userIds.data() + start, bytes);

    return indexs;
}

SGVector<AIDiskId_t> ACSDBEngine::getSnapedUsersId(const ACSSnapSearchReq &req,
                                                   int start, int count)
{
    SGVector<AIDiskId_t> ids;

    pthread_mutex_lock(&mLogLocker);

    if (mLogDbState != DBS_Running)
    {
        pthread_mutex_unlock(&mLogLocker);
        return ids;
    }

    AIFsSearchReq_t info;
    info.stime = req.StartTime;
    info.etime = req.EndTime;
    info.SType = ASST_GetSnapAcsUsers;
    info.pReq = &req;

    uint end = start + count;
    std::vector<rfs::DiskId> diskIds;
    rfs::SearchCriteria cond(sgMin(end, uint(mMaxLogUsersNum)), req.SortType);
    rfs::dbSerchStart(info, diskIds, cond);

    end = end <= diskIds.size() ? end : diskIds.size();

    if (end > uint(start))
    {
        ids.resize(end - start);
        size_t bytes = ids.size() * sizeof(rfs::DiskId);

        rs_memcpy_s(ids.data(), bytes, diskIds.data() + start, bytes);
    }

    pthread_mutex_unlock(&mLogLocker);

    return ids;
}

void ACSDBEngine::logSnapedUser(const SACSSnapCache &fCache, ACSEventType_e type)
{
    if (mLogDbState != DBS_Running)
    {
        CDEBUG(DBG_COLOR_RED, "DB is not running!");
        return;
    }

    const SACSCamSnapedInfo &sfc = fCache->SInfo;

    SharedCArray info(sizeof(AISnapAcsData_t));

    AISnapAcsData_t *pSDat = (AISnapAcsData_t *)info.data();
    AISnapAcsDataV1_t *pSV1 = pSDat;
    pSV1->Header.Version = 1;
    pSV1->Header.DataType = DLDT_ACSUser;
    pSV1->STime = AiTools::recTimeToTime_t(sfc->StartTime);
    pSV1->ETime = AiTools::recTimeToTime_t(sfc->EndTime);
    pSV1->UserId = fCache->Id;
    pSV1->SnapId = sfc->Id;
    pSV1->Similarity = fCache->Similarity;
    pSV1->AuthFlags = fCache->AuthFlags;
    pSV1->EventType = type;

    if (sfc->SFeature.isEmpty()) {
        sfc->SFeature.resize(sizeof(AIShortFeature));
        *((uint32_t *)sfc->SFeature.data()) = sfc->FtVersion;
    }

    SharedCArray emptyArray(0);
    rfs::rfsVsv imgs;
    imgs.push_back(sfc->FaceImg.d() ? sfc->FaceImg.d() : emptyArray.d());
    imgs.push_back(emptyArray.d());
    imgs.push_back(emptyArray.d());
    imgs.push_back(sfc->BgImg.d() ? sfc->BgImg.d() : emptyArray.d());

    rfs::write(info.d(), sfc->Feature.d() ? sfc->Feature.d() : emptyArray.d(), imgs,
               pSV1->STime, sfc->SFeature.d() ? sfc->SFeature.d() : emptyArray.d());
}

void ACSDBEngine::logUserEvent(int64_t id, const DateTime_t &dt, ACSEventType_e type)
{
    if (mLogDbState != DBS_Running)
    {
        CDEBUG(DBG_COLOR_RED, "DB is not running!");
        return;
    }

    ACSUserInfo user;
    if (id >= 0)
        getUser(id, user);

    logUserEvent(user, dt, type);
}

void ACSDBEngine::logUserEvent(const ACSUserInfo &user, const DateTime_t &dt,
                               ACSEventType_e type)
{
    if (mLogDbState != DBS_Running)
    {
        CDEBUG(DBG_COLOR_RED, "DB is not running!");
        return;
    }

    SharedCArray info(sizeof(AISnapAcsData_t));

    AISnapAcsData_t *pSDat = (AISnapAcsData_t *)info.data();
    AISnapAcsDataV1_t *pSV1 = pSDat;
    pSV1->Header.Version = 1;
    pSV1->Header.DataType = DLDT_ACSUser;
    pSV1->STime = AiTools::dateTimeToTime_t(dt);
    pSV1->ETime = pSV1->STime;
    pSV1->UserId = user.Id;
    pSV1->SnapId = 0;
    pSV1->Similarity = -1;
    pSV1->AuthFlags = user.AuthFlags;
    pSV1->EventType = type;

    SharedCArray emptyArray(0);
    rfs::rfsVsv imgs;
    imgs.push_back(emptyArray.d());
    imgs.push_back(emptyArray.d());
    imgs.push_back(emptyArray.d());
    imgs.push_back(emptyArray.d());

    rfs::write(info.d(), emptyArray.d(), imgs, pSV1->STime, emptyArray.d());
}
SGString ACSDBEngine::validRootDBPath()
{
    SGString rootPath(EXTEND_MOUNT_DIR);
    SGString chiperName(SQLCHIP_ACSUSERS_DB);
    rootPath += "/";

    SGByteArray chiperPath((rootPath + chiperName).toUtf8());

    if (access(chiperPath.constData(), F_OK) != 0)
    {
        CDEBUG(DBG_COLOR_RED, "DBPath %s is not exist!\n", chiperPath.constData());
    }

    int chiperencType = dbEncryptType(chiperPath.constData());

    if (chiperencType < DET_Invalid)
    {
        return rootPath;
    }

    return SGString();
}

SGList<ACSUserInfo> ACSDBEngine::getUsers(const AcsDBSearchReq &cond, int start,
                                          int count, bool desc, bool bSimpleInfo,
                                          bool bWithImage, bool bWithFeature,
                                          bool bWithLock)
{
    SGList<ACSUserInfo> users;

    if (bWithLock && updateChecking())
    {
        return users;
    }

    if (bWithLock)
    {
        pthread_mutex_lock(&mDBLocker);

        if (!m_pDB)
        {
            pthread_mutex_unlock(&mDBLocker);
            return users;
        }
    }

    SGByteArray cSql(userSearchCond(cond, start, count, desc).toUtf8());

    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, cSql.constData(), cSql.size(), &stmt, NULL);

    SGVector<int64_t> ids;

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
    }
    else
    {
        while (1)
        {
            rc = sqlite3_step(stmt);

            if (rc != SQLITE_ROW)
            {
                if (rc == SQLITE_ERROR)
                {
                    CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pDB));
                }

                break;
            }

            ACSUserInfo info;

            info.Id = sqlite3_column_int64(stmt, 0);
            info.Uuid = columnText(stmt, 1);
            info.Name = columnText(stmt, 2);

            if (!bSimpleInfo)
            {
                info.Gender = sqlite3_column_int(stmt, 3);
                info.Floor = columnText(stmt, 4);
                info.Room = columnText(stmt, 5);
                info.AuthFlags = sqlite3_column_int(stmt, 6);
                info.Role = sqlite3_column_int(stmt, 7);
                info.ValidSdt = sqlite3_column_int(stmt, 8);
                info.ValidEdt = sqlite3_column_int(stmt, 9);
                info.ValidCount = sqlite3_column_int(stmt, 10);
                info.SchedId = sqlite3_column_int(stmt, 11);
                info.Notify = sqlite3_column_int(stmt, 12);
                info.QRCode = columnText(stmt, 13);

                ids.append(info.Id);
            }

            if (bWithFeature)
            {
                info.FtVersion = sqlite3_column_int(stmt, 14);
                readBlob(stmt, 15, info.SFeature);
                readBlob(stmt, 16, info.Feature);
            }

            if (bWithImage)
            {
                readBlob(stmt, 17, info.Photo);
            }

            users.append(info);
        }
    }

    sqlite3_finalize(stmt);

    if (ids.size() > 0)
    {
        SGVector< SGList<ACSCardInfo> > usersCards(getCards(ids, false));
        if (usersCards.size() == users.size())
        {
            for (int i = 0; i < users.size(); i++)
                users[i].Cards = usersCards[i];
        }
    }

    if (bWithLock)
    {
        pthread_mutex_unlock(&mDBLocker);
    }

    return users;
}

SGList<ACSUserInfo> ACSDBEngine::getUsers(const SGVector<int64_t> &ids, int from, int count,
                                          bool bSimpleInfo, bool bWithImage, bool bWithFeature)
{
    SGList<ACSUserInfo> users;

    if (updateChecking())
    {
        return users;
    }

    pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        pthread_mutex_unlock(&mDBLocker);
        return users;
    }

    int end = from + count;
    const char *sql = NULL;

    end = end < int(ids.size()) ? end : ids.size();
    sql = "select * from t_users where id=?1;";

    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, sql, strlen(sql), &stmt, NULL);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
    }
    else
    {
        for (int i = from; i < end; i++)
        {
            sqlite3_reset(stmt);

            sqlite3_bind_int64(stmt, 1, ids[i]);
            rc = sqlite3_step(stmt);

            if (rc == SQLITE_ROW)
            {
                ACSUserInfo info;

                info.Id = sqlite3_column_int64(stmt, 0);
                info.Uuid = columnText(stmt, 1);
                info.Name = columnText(stmt, 2);

                if (!bSimpleInfo)
                {
                    info.Gender = sqlite3_column_int(stmt, 3);
                    info.Floor = columnText(stmt, 4);
                    info.Room = columnText(stmt, 5);
                    info.AuthFlags = sqlite3_column_int(stmt, 6);
                    info.Role = sqlite3_column_int(stmt, 7);
                    info.ValidSdt = sqlite3_column_int64(stmt, 8);
                    info.ValidEdt = sqlite3_column_int64(stmt, 9);
                    info.ValidCount = sqlite3_column_int(stmt, 10);
                    info.SchedId = sqlite3_column_int(stmt, 11);
                    info.Notify = sqlite3_column_int(stmt, 12);
                    info.QRCode = columnText(stmt, 13);
                }

                if (bWithFeature)
                {
                    info.FtVersion = sqlite3_column_int(stmt, 14);
                    readBlob(stmt, 15, info.SFeature);
                    readBlob(stmt, 16, info.Feature);
                }

                if (bWithImage)
                {
                    readBlob(stmt, 17, info.Photo);
                }

                users.append(info);
            }
        }
    }

    sqlite3_finalize(stmt);

    if (!bSimpleInfo)
    {
        SGVector< SGList<ACSCardInfo> > usersCards(getCards(ids, false));
        if (usersCards.size() == users.size())
        {
            for (int i = 0; i < users.size(); i++)
                users[i].Cards = usersCards[i];
        }
    }

    pthread_mutex_unlock(&mDBLocker);

    return users;
}

SGList<FeatureInfo> ACSDBEngine::getUserFeatures(bool bShortFeature)
{
    SGList<FeatureInfo> featues;

    if (updateChecking())
    {
        return featues;
    }

    pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        pthread_mutex_unlock(&mDBLocker);
        return featues;
    }

    const char *ft = bShortFeature ? "sfeature" : "feature";
    char *sql = sqlite3_mprintf("select id, %s, ftversion from t_users;", ft);

    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, sql, strlen(sql), &stmt, NULL);
    sqlite3_free(sql);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
    }
    else
    {
        while (1)
        {
            rc = sqlite3_step(stmt);

            if (rc != SQLITE_ROW)
            {
                if (rc == SQLITE_ERROR)
                {
                    CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pDB));
                }

                break;
            }

            FeatureInfo info;
            info.Id = sqlite3_column_int64(stmt, 0);
            info.FtVersion = sqlite3_column_int(stmt, 2);

            if (bShortFeature)
                readBlob(stmt, 1, info.SFeature);
            else
                readBlob(stmt, 1, info.Feature);

            featues.append(info);
        }
    }

    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&mDBLocker);

    return featues;
}

bool ACSDBEngine::getUserFeatures(SGList<ExtFeatureInfo> &features)
{
    if (updateChecking())
    {
        return false;
    }

    pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        pthread_mutex_unlock(&mDBLocker);
        return false;
    }

    bool bOk = true;
    const char *sql = "select feature, version from t_users where id=?1;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, sql, strlen(sql), &stmt, NULL);

    if (rc != SQLITE_OK)
    {
        bOk = false;
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
    }
    else
    {
        for (int i = 0; i < features.size(); i++)
        {
            ExtFeatureInfo &efi = features[i];

            if (efi.bIsExtra)
            {
                continue;
            }

            sqlite3_reset(stmt);
            sqlite3_bind_int64(stmt, 1, efi.FaceId);

            rc = sqlite3_step(stmt);
            if (rc != SQLITE_ROW)
            {
                if (rc == SQLITE_ERROR)
                {
                    CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pDB));
                }

                continue;
            }

            readFeature(stmt, 0, efi.Feature, 1, efi.FtVersion);
        }
    }

    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&mDBLocker);

    return bOk;
}

bool ACSDBEngine::getUser(int64_t id, ACSUserInfo &user, bool bWithImage,
                          bool bWithFeature, bool bWithCards)
{
    return _getUser(id, SGByteArray(), user, bWithImage, bWithFeature, bWithCards);
}

bool ACSDBEngine::getUser(const SGByteArray &uuid, ACSUserInfo &user, bool bWithImage,
                          bool bWithFeature, bool bWithCards)
{
    return _getUser(-1, uuid, user, bWithImage, bWithFeature, bWithCards);
}

bool ACSDBEngine::_getUser(int64_t id, const SGByteArray &uuid, ACSUserInfo &user,
                           bool bWithImage, bool bWithFeature, bool bWithCards)
{
    if (updateChecking())
    {
        return false;
    }

    pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        pthread_mutex_unlock(&mDBLocker);
        return false;
    }

    const char *sql_id = "select * from t_users where id=?1;";
    const char *sql_uuid = "select * from t_users where uuid glob ?1;";

    const char *sql = NULL;
    if (uuid.isEmpty())
        sql = sql_id;
    else
        sql = sql_uuid;

    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, sql, strlen(sql), &stmt, NULL);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
    }
    else
    {
        if (sql == sql_id)
            sqlite3_bind_int64(stmt, 1, id);
        else
            sqlite3_bind_text(stmt, 1, uuid.constData(), uuid.size(), SQLITE_STATIC);

        rc = sqlite3_step(stmt);

        if (rc == SQLITE_ROW)
        {
            user.Id = sqlite3_column_int64(stmt, 0);
            user.Uuid = columnText(stmt, 1);
            user.Name = columnText(stmt, 2);
            user.Gender = sqlite3_column_int(stmt, 3);
            user.Floor = columnText(stmt, 4);
            user.Room = columnText(stmt, 5);
            user.AuthFlags = sqlite3_column_int(stmt, 6);
            user.Role = sqlite3_column_int(stmt, 7);
            user.ValidSdt = sqlite3_column_int(stmt, 8);
            user.ValidEdt = sqlite3_column_int(stmt, 9);
            user.ValidCount = sqlite3_column_int(stmt, 10);
            user.SchedId = sqlite3_column_int(stmt, 11);
            user.Notify = sqlite3_column_int(stmt, 12);
            user.QRCode = columnText(stmt, 13);

            if (bWithFeature)
            {
                user.FtVersion = sqlite3_column_int(stmt, 14);
                readBlob(stmt, 15, user.SFeature);
                readBlob(stmt, 16, user.Feature);
            }

            if (bWithImage)
            {
                readBlob(stmt, 17, user.Photo);
            }

            if (bWithCards)
            {
                SGVector<int64_t> userIds;
                userIds.append(id);
                SGVector< SGList<ACSCardInfo> > usersCards(getCards(userIds, false));
                if (usersCards.size() > 0)
                    user.Cards = usersCards.first();
            }
        }
        else
        {
            if (rc == SQLITE_ERROR)
            {
                CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pDB));
            }
        }
    }

    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&mDBLocker);

    return rc == SQLITE_ROW;
}

bool ACSDBEngine::openDB(const char *dbName, sqlite3 **db, bool &encrypted, bool bAutoCreate)
{
    RS_U64 usable = 0, free = 0, storageBytes = 0;
    SGString path(dbName);

    int pos = path.lastIndexOf('/');
    if (pos < 0)
    {
        CDEBUG(DBG_COLOR_RED, "openDB(%s) failed, need absolute path", dbName);
        return false;
    }

    path = path.left(pos + 1);
    if (!GetMountDevInfo(path.toUtf8().constData(), storageBytes, usable, free, 'B'))
    {
        CDEBUG(DBG_COLOR_RED, "openDB(%s) failed, GetMountDevInfo() error", dbName);
        return false;
    }

    if (storageBytes < m_pSelf->mMinDBPartitionSpace)
    {
        const float oneGBytes = 1024 * 1024 * 1024;

        CDEBUG(DBG_COLOR_RED, "openDB(%s) failed, invalid partition, storageBytes = %fGB, mMinDBPartitionSpace = %fGB",
               dbName, storageBytes / oneGBytes, m_pSelf->mMinDBPartitionSpace / oneGBytes);
        return false;
    }

    DBEncryptType type = dbEncryptType(dbName);
    if (type != DET_NotExist && type != DET_Normal && type != DET_EncBySQLCipher)
    {
        return false;
    }

    if (type == DET_NotExist && !bAutoCreate)
    {
        return false;
    }

    int ret = sqlite3_open(dbName, db);
    if (ret != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "openDB(%s) open failed: %s\n", dbName, sqlite3_errstr(ret));
        return false;
    }

    bool bEncrypt = type == DET_NotExist || type == DET_EncBySQLCipher;
    if (bEncrypt)
    {
        SGByteArray key(formatHexStringKey().toUtf8());
        sqlite3_key(*db, key.constData(), key.size());
        encrypted = true;
    }
    else
    {
        encrypted = false;
    }

    return true;
}

bool ACSDBEngine::startDB(bool bCheckPath)
{
    hl::mutex::scoped_lock lm(mCtrlLocker);

    if (!m_bNeedRun)
    {
        return false;
    }

    if (!checkSDcardRWstate())
    {
        CDEBUG(DBG_COLOR_RED, "checkSDcardRWstate return false!");
        return false;
    }

    if (bCheckPath && !checkDBPath())
    {
        CDEBUG(DBG_COLOR_RED, "CheckDBPath return false!");
        singleShot(60000, std::bind(&ACSDBEngine::startDB, this, false));
        return false;
    }

    DEBUG("[ACSDBEngine]: mDbRootPath:(%s), mDbPath:(%s), mLogRawPart:(%s), mLogIdxPath:(%s)",
          mDbRootPath.c_str(), mDbPath.c_str(), mLogRawPart.c_str(), mLogIdxPath.c_str());

    if (!checkDiskSpace())
    {
        CDEBUG(DBG_COLOR_RED, "CheckDiskSpace return false!");
        return false;
    }

    /////////// init face db ///////////////////////////////////////////////////
    pthread_mutex_lock(&mDBLocker);

    bool bFaceDbOk = true;
    if (!m_pDB)
    {
        if (!openDB(mDbPath.c_str(), &m_pDB, m_bFDBEncrypted))
        {
            m_pDB = NULL;
            pthread_mutex_unlock(&mDBLocker);

            CDEBUG(DBG_COLOR_RED, "Open DB failed!");

            return false;
        }

        if (!m_pDB)
        {
            CDEBUG(DBG_COLOR_RED, "m_pDB is NULL!");
        }

        DEBUG("openDB (%s) successful, encrypted = %d", mDbPath.c_str(), m_bFDBEncrypted);

        static const char *sql = "PRAGMA foreign_keys=ON;"
                                 "PRAGMA synchronous=FULL;"
                                 "PRAGMA temp_store = MEMORY;"
                                 "create table if not exists t_users ("
                                     "id integer primary key autoincrement,"
                                     "uuid text not null unique,"
                                     "name text,"
                                     "gender integer,"
                                     "floor text,"
                                     "room text,"
                                     "authflags integer,"
                                     "role integer,"
                                     "sdt integer,"
                                     "edt integer,"
                                     "validcount integer,"
                                     "schedid integer,"
                                     "notify integer,"
                                     "qrcode text,"
                                     "ftversion integer,"
                                     "sfeature blob,"
                                     "feature blob,"
                                     "photo blob"
                                 ");"
                                 "create table if not exists t_cards ("
                                     "id integer primary key autoincrement,"
                                     "userid integer references t_users(id) on delete cascade on update cascade,"
                                     "cardid text not null unique,"
                                     "type integer"
                                 ");"

                                 "create index if not exists index_t_users_uuid on t_users (uuid);";

        bFaceDbOk = sqlite3_exec(m_pDB, sql, NULL, NULL, NULL) == SQLITE_OK;
    }

    pthread_mutex_unlock(&mDBLocker);

    /////////// init log db ////////////////////////////////////////////////////
    pthread_mutex_lock(&mLogLocker);

    if (mLogDbState != DBS_Running && mLogRawPart.size())
    {
        mkdir(mLogIdxPath.c_str(), 0777);
        int rc = rfs::start(mLogRawPart.c_str(), mLogIdxPath.c_str(),
                            AIFsDBAdapter::create, false, true, 68);
        setLogDbState(rc == 0 ? DBS_Running : (rc == -2 ? DBS_Malformed : DBS_Stoped));
    }

    bool bLogDbOk = mLogDbState == DBS_Running;

    pthread_mutex_unlock(&mLogLocker);

    if (bFaceDbOk)
    {
        AiDBTask *pTask = new AiDBTask;
        pTask->Type = DBTT_ValidateConfigs;
        TaskQueue::addTask(pTask);
    }

    return bFaceDbOk || bLogDbOk;
}

void ACSDBEngine::stop()
{
    hl::mutex::scoped_lock lm(mCtrlLocker);
    m_bNeedRun = false;

    closeDB(true);
    closeLogDB();
    notifyChangesLater();
}

void ACSDBEngine::closeDB(bool bWithLocker)
{
    if (bWithLocker)
    {
        pthread_mutex_lock(&mDBLocker);
    }

    if (m_pDB)
    {
        while (int rc = sqlite3_close(m_pDB) != SQLITE_OK)
        {
            sleep(1);
            CDEBUG(DBG_COLOR_RED, "sqlite3_close() failed (%d)", rc);
        }

        m_pDB = NULL;
    }

    if (bWithLocker)
    {
        pthread_mutex_unlock(&mDBLocker);
    }
}

void ACSDBEngine::closeLogDB()
{
    pthread_mutex_lock(&mLogLocker);

    if (mLogDbState == DBS_Running)
    {
        rfs::stop();
    }

    setLogDbState(DBS_Stoped);
    pthread_mutex_unlock(&mLogLocker);
}

bool ACSDBEngine::checkDBPath()
{
    bool bValid = false;
    SGString rootPath(validRootDBPath());

    if (rootPath.isEmpty())
    {
        mDbRootPath = EXTEND_MOUNT_DIR;
        mDbRootPath += "/";
    }
    else
    {
        mDbRootPath = rootPath.toUtf8().constData();
        bValid = true;
    }

    DEBUG("mDbRootPath: %s", mDbRootPath.c_str());

    mDbPath = mDbRootPath + SQLCHIP_ACSUSERS_DB;
    mLogIdxPath = mDbRootPath + "ai-log-index";
    mLogRawPart = getRawDiskNode(mDbRootPath);

    return bValid;
}

bool ACSDBEngine::checkSDcardRWstate()
{
    Cmder::system(GET_SDCARD_RW_STATUS);
    if (0 == access("/tmp/sdcard_rw_status", 0))
    {
        FILE *fp = NULL;
        fp = fopen("/tmp/sdcard_rw_status", "r");
        if (fp)
        {
            char status[10] = {0};
            fseek(fp, 0L, SEEK_END);
            int filesize = ftell(fp);
            fseek(fp, 0L, SEEK_SET);
            fread(status, filesize, 1, fp);
            if (strncmp(status, "ro", 2) == 0)
            {
                CDEBUG(DBG_COLOR_RED, "SD card state is read only!!! Not start ACSDBEngine!!!");
                fclose(fp);
                return false;
            }

            fclose(fp);
            return true;
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "fopen /tmp/sdcard_rw_status failed!!!");
        }
    }
    return false;
}

void ACSDBEngine::defragmentDB()
{
    if (m_pDB)
    {
        return;
    }

    static int callCnt = 0;
    callCnt++;

    bool bPathValid = checkDBPath();

    if (bPathValid || callCnt >= 2)
    {
        if (!m_bNeedRun)
        {
            singleShot(60000, std::bind(&ACSDBEngine::defragmentDB, this));
            return;
        }

        pthread_mutex_lock(&mDBLocker);
        cleanUpTempDB();

        if (bPathValid)
        {
            ACSDBDefragmenter(mDbPath.c_str());
        }

        pthread_mutex_unlock(&mDBLocker);
        sleep(1);
        startDB(false);

        if (mLogDbState != DBS_Running)
        {
            CDEBUG(DBG_COLOR_RED, "DB is not running, state = %d", mLogDbState);

            CHddManage::Instance()->SetSDStatus(HDDS_DBUPGRADE);
        }

        m_bDefragmenting = false;
    }
    else
    {
        singleShot(60000, std::bind(&ACSDBEngine::defragmentDB, this));
    }
}

void ACSDBEngine::validateConfigs()
{
    pthread_mutex_lock(&mCheckLocker);
    m_bUpdateChecking = true;

    checkTablesColumns();   
    m_bUpdateChecking = false;
    pthread_mutex_unlock(&mCheckLocker);

    notifyChangesLater();
}

void ACSDBEngine::cleanUpTempDB()
{
    SGString cmd("rm -f ");
    cmd += tempDBPathOf("*");
    Cmder::system(cmd.toUtf8().constData());
}

void ACSDBEngine::checkTablesColumns()
{
    pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        pthread_mutex_unlock(&mDBLocker);
        return;
    }

//    SGStringList usersCols(getColumnNames(m_pDB, "t_users"));

    pthread_mutex_unlock(&mDBLocker);
}

void ACSDBEngine::getSnapsFeature(const SGVector<AIFeatureID> &ftIds, SGList<SAISnapedAcsInfo> &users)
{
    pthread_mutex_lock(&mLogLocker);

    if (mLogDbState != DBS_Running)
    {
        pthread_mutex_unlock(&mLogLocker);
        return;
    }

    std::vector<rfs::DiskId> dIds(ftIds.size());
    size_t bytes = dIds.size() * sizeof(rfs::DiskId);

    rs_memcpy_s(dIds.data(), bytes, ftIds.data(), bytes);

#if defined(_SDK_NT98525_)
    Cmder::system("echo 3 > /proc/sys/vm/drop_caches");
#endif
    rfs::DataFeatGet get;
    rfs::rfsVsv fts;
    get.getPicFeat(dIds, fts);

    for (size_t i = 0; i < fts.size(); i++)
    {
        SAISnapedAcsInfo &sfc = users[i];
        sfc->Feature = fts[i];

        rs_memcpy_s(&sfc->FtVersion, sizeof(RS_U32), fts[i]->data(), sizeof(RS_U32));
    }

    pthread_mutex_unlock(&mLogLocker);
}

void ACSDBEngine::getSnapFeature(const AIFeatureID &ftId, SAISnapedAcsInfo &user)
{
    SGVector<AIFeatureID> ftIds;
    SGList<SAISnapedAcsInfo> faces;

    ftIds.append(ftId);
    faces.append(user);

    getSnapsFeature(ftIds, faces);
}

SGStringList ACSDBEngine::getColumnNames(sqlite3 *pDb, const char *table)
{
    char *sql = sqlite3_mprintf("select sql from sqlite_master where tbl_name='%s';", table);
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(pDb, sql, strlen(sql), &stmt, NULL);
    sqlite3_free(sql);

    bool bOk = true;

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(pDb));
        bOk = false;
    }

    SGStringList colNames;

    if (bOk)
    {
        while (1)
        {
            rc = sqlite3_step(stmt);

            if (rc == SQLITE_ROW)
            {
                const char *cs = (const char *)sqlite3_column_text(stmt, 0);
                SGString tSql(SGString::fromUtf8(cs));
                int sPos = tSql.indexOf('(') + 1;
                int ePos = tSql.lastIndexOf(')');

                if (sPos < 0 || ePos < 0 || sPos >= ePos)
                {
                    bOk = false;
                    break;
                }

                tSql = tSql.mid(sPos, ePos - sPos);
                SGStringList parts(tSql.split(',', SGString::KeepEmptyParts));

                for (int i = 0; i < parts.size(); i++)
                {
                    SGString iCol(parts[i].simplified());
                    int sz = iCol.indexOf(' ');
                    colNames.append(iCol.mid(0, sz));
                }
            }
            else
            {
                if (rc == SQLITE_ERROR)
                {
                    CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(pDb));
                }

                break;
            }
        }
    }

    sqlite3_finalize(stmt);

    return colNames;
}

bool ACSDBEngine::addIntegerColumn(sqlite3 *pDb, const char *table,
                                   const char *newCol, int defaultValue)
{
    char *sql = sqlite3_mprintf("alter table %s add %s integer default %d;",
                                table, newCol, defaultValue);
    int rc = sqlite3_exec(pDb, sql, NULL, NULL, NULL);
    sqlite3_free(sql);

    return rc == SQLITE_OK;
}

bool ACSDBEngine::addTextColumn(sqlite3 *pDb, const char *table, const char *newCol,
                                bool bCreateIndex, bool bUnique)
{
    char *sql = sqlite3_mprintf("alter table %s add %s text;", table, newCol);
    int rc = sqlite3_exec(pDb, sql, NULL, NULL, NULL);
    sqlite3_free(sql);

    if (rc == SQLITE_OK && bCreateIndex)
    {
        sql = sqlite3_mprintf("create %s index if not exists index_%s_%s on %s (%s);",
                              bUnique ? "unique" : "", table, newCol, table, newCol);
        rc = sqlite3_exec(pDb, sql, NULL, NULL, NULL);
        sqlite3_free(sql);
    }

    return rc == SQLITE_OK;
}

bool ACSDBEngine::addBlobColumn(sqlite3 *pDb, const char *table, const char *newCol)
{
    char *sql = sqlite3_mprintf("alter table %s add %s blob;", table, newCol);
    int rc = sqlite3_exec(pDb, sql, NULL, NULL, NULL);
    sqlite3_free(sql);

    return rc == SQLITE_OK;
}

void ACSDBEngine::notifyChangesLater()
{
    mNotifier->start();
}

void ACSDBEngine::notifyChanges()
{
    ACSAlarmManager::reloadAcsUserInfo();
}

bool ACSDBEngine::userReachMax()
{
    char *sql_1 = sqlite3_mprintf("select count(*) from t_users;");
    unsigned int fCnt = counting(sql_1, strlen(sql_1), false);

    sqlite3_free(sql_1);

    if (fCnt >= 0)
    {
        return (fCnt >= mMaxUsersNum);
    }

    return false;
}

SGString ACSDBEngine::tempDBPathOf(const char *fName)
{
    SGString path(pathOf(mDbPath.c_str()));
    path += fName;
    path += ".tempdb";

    return path;
}

SGString ACSDBEngine::pathOf(const char *fName)
{
    SGString fn(fName);
    SGString path;
    int nPos = fn.lastIndexOf('/');

    if (nPos >= 0)
    {
        path = fn.left(nPos + 1);
    }

    return path;
}

std::string ACSDBEngine::getRawDiskNode(const std::string &mntPath)
{
    std::string path(mntPath);

    if (path.size() <= 1)
    {
        return std::string();
    }

    if (path[path.size() - 1] == '/')
    {
        path.erase(path.size() - 1, 1);
    }

    std::ifstream f("/proc/mounts");

    if (!f)
    {
        return std::string();
    }

    std::string line;

    while (std::getline(f, line))
    {
        if (line.find(path) == std::string::npos)
        {
            continue;
        }

        SGString info(line.c_str(), line.size());
        int pos = info.indexOf(' ');

        if (pos < 0)
        {
            continue;
        }

        SGString node(info.left(pos));
        SGUcs2 &lastC = node.unicode()[node.size() - 1];

        if (lastC != SGUcs2('1'))
        {
            return std::string();
        }

        lastC = '2';
        SGByteArray nd(node.toUtf8());
        return std::string(nd.constData(), nd.size());
    }

    return std::string();
}

int ACSDBEngine::exec(const char *sql, int (*callback)(void *, int, char **, char **), void *parm)
{
    pthread_mutex_t *pLocker = &mDBLocker;
    sqlite3 *pDb = m_pDB;
    pthread_mutex_lock(pLocker);

    if (!pDb)
    {
        pthread_mutex_unlock(pLocker);
        return AORT_NO_DB;
    }

    int rc = sqlite3_exec(pDb, sql, callback, parm, NULL);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_exec() error (%s) !!!\n", sqlite3_errmsg(pDb));
    }

    pthread_mutex_unlock(pLocker);

    return (rc == SQLITE_OK) ? AORT_SUCCESS : AORT_DB_EXEC_FAILED;
}

qint64 ACSDBEngine::counting(const char *sql, int length, bool bWithLock)
{
    pthread_mutex_t *pLocker = bWithLock ? &mDBLocker : NULL;
    sqlite3 *pDb = m_pDB;

    if (pLocker)
    {
        pthread_mutex_lock(pLocker);
    }

    if (!pDb)
    {
        if (pLocker)
        {
            pthread_mutex_unlock(pLocker);
        }

        return AORT_NO_DB;
    }

    int rc = SQLITE_OK;
    qint64 result = _getValue(sql, length, pDb, false, &rc);

    if (pLocker)
    {
        pthread_mutex_unlock(pLocker);
    }

    return result;
}

qint64 ACSDBEngine::_getValue(const char *sql, int length, sqlite3 *pDb, bool bInt64, int *pRet)
{
    qint64 val = -1;
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(pDb, sql, length, &stmt, NULL);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(pDb));
    }
    else
    {
        while (1)
        {
            rc = sqlite3_step(stmt);

            if (rc == SQLITE_ROW)
            {
                val = bInt64 ? sqlite3_column_int64(stmt, 0) : sqlite3_column_int(stmt, 0);
            }
            else
            {
                if (rc == SQLITE_ERROR)
                {
                    CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(pDb));
                }

                break;
            }
        }
    }

    sqlite3_finalize(stmt);

    if (pRet)
    {
        *pRet = rc;
    }

    return val;
}

SGVector<int64_t> ACSDBEngine::_getValues(const char *sql, int length, sqlite3 *pDb, bool bInt64, int *pRet)
{
    SGVector<int64_t> vals;
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(pDb, sql, length, &stmt, NULL);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(pDb));
    }
    else
    {
        while (1)
        {
            rc = sqlite3_step(stmt);

            if (rc != SQLITE_ROW)
            {
                if (rc == SQLITE_ERROR)
                {
                    CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(pDb));
                }

                break;
            }

            vals.append(bInt64 ? sqlite3_column_int64(stmt, 0) : sqlite3_column_int(stmt, 0));
        }
    }

    sqlite3_finalize(stmt);

    if (pRet)
    {
        *pRet = rc;
    }

    return vals;
}

void ACSDBEngine::beginTransaction(sqlite3 *pDb)
{
    sqlite3_exec(pDb, "begin;", NULL, NULL, NULL);
}

void ACSDBEngine::commitTransaction(sqlite3 *pDb)
{
    sqlite3_exec(pDb, "commit;", NULL, NULL, NULL);
}

SGByteArray ACSDBEngine::columnText(sqlite3_stmt *stmt, int column) const
{
    SGByteArray rss;
    const unsigned char *cs = sqlite3_column_text(stmt, column);

    if (cs)
    {
        rss.fromRawBytes((char *)cs);
    }

    return rss;
}

SGString ACSDBEngine::userSearchCond(const AcsDBSearchReq &c, int start, int count,
                                     bool desc, bool onlyId)
{
    const char *words = "id, uuid, name, gender, floor, room, authflags, role, "
                        "sdt, edt, validcount, schedid, notify, qrcode, ftversion, "
                        "sfeature, feature, photo";

    SGString sql("select %1 from t_users ");
    sql = sql.arg(start < 0 ? "count(*)" : (onlyId ? "id" : words));

    SGString orCond;

    if (c.Uuid.size() > 0)
    {
        orCond = SGString(" (uuid like '%%1%'").arg(c.Uuid.constData());
    }

    if (c.Name.size() > 0)
    {
        if (orCond.isEmpty())
            orCond = '(';
        else
            orCond += " or ";

        orCond += SGString(" name like '%%1%'").arg(c.Name.constData());
    }

    if (c.CardState != ACSCS_NoCard && c.CardId.size() > 0)
    {
        if (orCond.isEmpty())
            orCond = '(';
        else
            orCond += " or ";

        orCond += SGString("id in (select distinct userid from t_cards where "
                           "cardid like '%%1%')").arg(c.CardId.constData());
    }

    SGString cond;

    if (orCond.size() > 0)
    {
        orCond += ')';
        cond = "where ";
        cond += orCond;
    }

    if (c.Floor.size() > 0)
    {
        if (cond.isEmpty())
            cond = "where ";
        else
            cond += " and ";

        cond += SGString("floor like '%%1%'").arg(c.Floor.constData());
    }

    if (c.Room.size() > 0)
    {
        if (cond.isEmpty())
            cond = "where ";
        else
            cond += " and ";

        cond += SGString("room like '%%1%'").arg(c.Room.constData());
    }

    if (c.RoleFlags != 0)
    {
        if (cond.isEmpty())
            cond = "where ";
        else
            cond += " and ";

        cond += SGString("((1 << role) & %1)").arg(c.RoleFlags);
    }

    if (c.Gender >= 0)
    {
        if (cond.isEmpty())
            cond = "where ";
        else
            cond += " and ";

        cond += SGString("gender=%1 ").arg(c.Gender);
    }

    if (c.PhotoState >= 0)
    {
        if (cond.isEmpty())
            cond = "where ";
        else
            cond += " and ";

        cond += c.PhotoState == ACSPS_HasPoto ? "photo is not null"
                                             : "photo is null";
    }

    if (c.CardState >= 0)
    {
        if (cond.isEmpty())
            cond = "where ";
        else
            cond += " and ";

        cond += c.CardState == ACSCS_HasCard ? "id in" : "id not in";
        cond += " (select distinct userid from t_cards)";
    }

    if (cond.size() > 0)
    {
        sql += ' ';
        sql += cond;
    }

    if (desc)
    {
        sql += " order by id desc";
    }

    if (start >= 0 && count > 0)
    {
        sql += SGString(" limit %1 offset %2").arg(count).arg(start);
    }

    sql += ';';

    return sql;
}

ACSDBDefragmenter::ACSDBDefragmenter(const char *pDbPath, bool bEncrypt)
    : mDbPath(pDbPath), m_pSrcDb(NULL), m_bEncryptNewDB(bEncrypt)
{
    bool bEncrypted = false;

    if (!ACSDBEngine::openDB(pDbPath, &m_pSrcDb, bEncrypted, false))
    {
        CDEBUG(DBG_COLOR_RED, "Open DB failed!");
        m_pSrcDb = NULL;

        return;
    }

    int ret = defragment();

    if (ret != 0)
    {
        CDEBUG(DBG_COLOR_RED, "defragment failed, ret = %d", ret);

        return;
    }
}

ACSDBDefragmenter::~ACSDBDefragmenter()
{
    if (m_pSrcDb)
    {
        sqlite3_close(m_pSrcDb);
    }

    removeTempDb();
}

int ACSDBDefragmenter::defragment()
{
    if (!m_pSrcDb)
    {
        CDEBUG(DBG_COLOR_RED, "m_pSrcDb is Null");
        return -1;
    }

    mTableSqls = sqlsInSqliteMaster();
    mTables = tables();

    if (!initTempDb())
    {
        CDEBUG(DBG_COLOR_RED, "initTempDb() return failed!");
        return -2;
    }

    if (mTables.isEmpty())
    {
        CDEBUG(DBG_COLOR_RED, "mTables.isEmpty()");
        return -3;
    }

    if (!attachTempDb())
    {
        CDEBUG(DBG_COLOR_RED, "attachTempDb() return failed");
        return -4;
    }

    bool bSuccess = true;

    for (int i = 0; i < mTables.size(); i++)
    {
        if (!copyTable(i))
        {
            bSuccess = false;
            break;
        }
    }

    if (bSuccess)
    {
        rename(mTmpDbPath.constData(), mDbPath.toUtf8().constData());
    }

    return 0;
}

void ACSDBDefragmenter::removeTempDb()
{
    if (mTmpDbPath.isEmpty())
    {
        return;
    }

    if (access(mTmpDbPath.constData(), F_OK) == 0)
    {
        remove(mTmpDbPath.constData());
    }

    SGString jn(mTmpDbPath.constData());
    jn += "-journal";

    SGByteArray journal(jn.toUtf8());
    if (access(journal.constData(), F_OK) == 0)
    {
        remove(journal.constData());
    }
}

bool ACSDBDefragmenter::initTempDb()
{
    mTmpDbPath = SGByteArray();

    SGString tmpDbPath;
    int nPos = mDbPath.lastIndexOf('/');

    if (nPos >= 0)
    {
        tmpDbPath = mDbPath.left(nPos + 1);
    }

    tmpDbPath += "__tmp.db";
    mTmpDbPath = tmpDbPath.toUtf8();
    removeTempDb();

    sqlite3 *pTmpDb = NULL;
    int ret = sqlite3_open(mTmpDbPath.constData(), &pTmpDb);

    if (ret != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_open() open failed: %s\n", sqlite3_errstr(ret));
        return false;
    }

    if (m_bEncryptNewDB) {
        mEncKey = formatHexStringKey().toUtf8();
        sqlite3_key(pTmpDb, mEncKey.constData(), mEncKey.size());
    } else {
        mEncKey = SGByteArray();
    }

    bool bSuccess = true;
    for (int i = 0; i < mTableSqls.size(); i++)
    {
        if (!exec(pTmpDb, mTableSqls[i].toUtf8().constData()))
        {
            bSuccess = false;
            break;
        }
    }

    sqlite3_close(pTmpDb);

    return bSuccess;
}

bool ACSDBDefragmenter::attachTempDb()
{
    bool bEncrypt = m_bEncryptNewDB;
    char *sql = NULL;

    if (bEncrypt)
    {
        sql = sqlite3_mprintf("attach '%s' as newdb key \"%s\";", mTmpDbPath.constData(),
                               mEncKey.constData());
    }
    else
    {
        sql = sqlite3_mprintf("attach '%s' as newdb;", mTmpDbPath.constData());
    }

    bool bSuccess = exec(m_pSrcDb, sql);
    sqlite3_free(sql);

    return bSuccess;
}

bool ACSDBDefragmenter::copyTable(int tableIndex)
{
    SGByteArray name(mTables[tableIndex].toUtf8());
    SGByteArray col0(nameOfColumn0(tableIndex).toUtf8());

    if (col0.isEmpty())
    {
        return false;
    }

    char *sql = sqlite3_mprintf("insert into newdb.%s select * from %s order by %s asc;", name.constData(), name.constData(), col0.constData());
    bool bSuccess = exec(m_pSrcDb, sql);
    sqlite3_free(sql);

    return bSuccess;
}

bool ACSDBDefragmenter::exec(sqlite3 *pDb, const char *sql)
{
    int rc = sqlite3_exec(pDb, sql, NULL, NULL, NULL);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_exec() error: %s", sqlite3_errmsg(pDb));
        return false;
    }

    return true;
}

SGStringList ACSDBDefragmenter::sqlsInSqliteMaster()
{
    SGStringList dbSqls;

    const char *sql = "select sql from sqlite_master;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pSrcDb, sql, strlen(sql), &stmt, NULL);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pSrcDb));
    }
    else
    {
        while (1)
        {
            rc = sqlite3_step(stmt);

            if (rc != SQLITE_ROW)
            {
                if (rc == SQLITE_ERROR)
                {
                    CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pSrcDb));
                }

                break;
            }

            SGString s((const char *)sqlite3_column_text(stmt, 0));

            if (s.isEmpty() || s.contains("sqlite_sequence"))
            {
                continue;
            }

            dbSqls.append(s + ';');
        }
    }

    sqlite3_finalize(stmt);

    return dbSqls;
}

SGStringList ACSDBDefragmenter::tables()
{
    SGStringList tbls;

    const char *sql = "select tbl_name from sqlite_master where type='table';";

    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pSrcDb, sql, strlen(sql), &stmt, NULL);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pSrcDb));
    }
    else
    {
        while (1)
        {
            rc = sqlite3_step(stmt);

            if (rc != SQLITE_ROW)
            {
                if (rc == SQLITE_ERROR)
                {
                    CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pSrcDb));
                }

                break;
            }

            SGString s((const char *)sqlite3_column_text(stmt, 0));

            if (s.isEmpty() || s == "sqlite_sequence")
            {
                continue;
            }

            if (!tbls.contains(s))
            {
                tbls.append(s);
            }
        }
    }

    sqlite3_finalize(stmt);

    return tbls;
}

SGString ACSDBDefragmenter::nameOfColumn0(int tableIndex)
{
    SGString sql(mTableSqls[tableIndex]);
    int sPos = sql.indexOf('(');

    if (sPos > 0)
    {
        int ePos = sql.indexOf(' ', sPos);
        if (ePos > sPos)
        {
            return sql.mid(sPos + 1, ePos - sPos - 1);
        }
    }

    return SGString();
}
#endif
