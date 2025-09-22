#include "aidbengine.h"

#ifdef _SUPPORT_INT_V3_
#include <fstream>
#include "comm_def.h"
#include "RSNetProtocol.h"
#include "sqlite3.h"
#include "sgstring.h"
#include "mainthread.h"
#include "facealarmmanager.h"
#include "platealarmmanager.h"
#include "sgstringlist.h"
#include "sgdatetime.h"
#include "featurecalculator.h"
#include "softtimer.h"
#include "timerpool.h"
#include "exception.h"
#include "cmder.h"
#include "dbintf.h"
#include "aifsdbadapter.h"
#include "hddmanage.h"
#include "intelligent.h"
#include "json_param_manage.h"
#ifdef _SUPPORT_OPTEE_SECURE_STORAGE_
#include "opteemanage.h"
#endif

#define AI_DB_VERSION 20181022

#define MIN_DB_PARTITION_SPACE_V1 (128 * 1024 * 1024LL) 
#define MIN_DB_PARTITION_SPACE_V2 (256 * 1024 * 1024LL) 
#define MIN_DB_PARTITION_SPACE_V3 (512 * 1024 * 1024LL) 

#define MAX_GRP_FACES_NUM_V1 2000  
#define MAX_GRP_FACES_NUM_V2 5000  
#define MAX_GRP_FACES_NUM_V3 10000 

#define MAX_LOG_FACES_NUM_V1 10000 
#define MAX_LOG_FACES_NUM_V2 20000 
#define MAX_LOG_FACES_NUM_V3 40000 

#define MAX_PLATE_GROUP_NUM 16     
#define MAX_PLATE_GROUP_COUNT 5000 
#define MAX_PLATE_TOTAL 10000      

static const char *SQLCHIP_FACES_DB = "faces_sqlcipher_v1.db";
static const char *SQLCHIP_PLATES_DB = "plates_sqlcipher_v1.db";
extern MainThread *pgMainThread;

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

static void readBlob(struct sqlite3_stmt *stmt, int col, void *pDst, int dstSz)
{
    int sz = sgMin(sqlite3_column_bytes(stmt, col), dstSz);
    const void *pSrc = sqlite3_column_blob(stmt, col);
    bool flage = true;
    if(sz > dstSz)
    {
        sz = dstSz;
        flage = false;
    }

    if (sz > 0 && pSrc && flage)
    {
        rs_memcpy_s(pDst, sz, pSrc, sz);
    }
}

static void readBlob(struct sqlite3_stmt *stmt, int col, SGVector<char> &buf)
{
    int sz = sqlite3_column_bytes(stmt, col);
    const void *pSrc = sqlite3_column_blob(stmt, col);

    bool flage = true;
    if(sz > buf.size())
    {
        sz = buf.size();
        flage = false;
    }
    
    if (sz > 0 && pSrc && flage)
    {
        buf.resize(sz);
        rs_memcpy_s(buf.data(), buf.size(), pSrc, sz);
    }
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

static void readFeature(struct sqlite3_stmt *stmt, int col, SharedCArray &buf, int ftVerCol, uint32_t &ftVersion)
{
    readBlob(stmt, col, buf);
    ftVersion = sqlite3_column_int(stmt, ftVerCol);
}

AIDBEngine *AIDBEngine::m_pSelf = NULL;

AIDBEngine::AIDBEngine() : mStorageBytes(0), mUsableBytes(0),
                           mMinDBPartitionSpace(0), mMaxGrpFacesNum(0), mMaxLogFacesNum(0),
                           m_pDB(NULL), m_pPlateDB(NULL), mLogDbState(DBS_Stoped),
                           m_bCancelOpt(false), m_bUpdateChecking(false), m_bDefragmenting(true),
                           m_bFDBEncrypted(false), m_bFeatureUpdating(false), m_bNeedRun(true)
{
    pthread_mutex_init(&mDBLocker, NULL);
    pthread_mutex_init(&mPlateDBLocker, NULL);
    pthread_mutex_init(&mLogLocker, NULL);
    pthread_mutex_init(&mCheckLocker, NULL);

    mFaceNotifier = SoftTimer::newTimer(this);
    mPlateNotifier = SoftTimer::newTimer(this);
    mFaceNotifier->set(30000, true, std::bind(&AIDBEngine::notifyChanges, this, DBType_Face_E));
    mPlateNotifier->set(30000, true, std::bind(&AIDBEngine::notifyChanges, this, DBType_Plate_E));
}

static SGString formatHexStringKey()
{
#ifdef _SUPPORT_OPTEE_SECURE_STORAGE_
    SGString keystr(OpteeManage::Instance()->GetRawDataPtr(OpteeManage::DATABASE_KEY_E));
#endif

    return keystr;
}

void AIDBEngine::create()
{
    if (m_pSelf)
    {
        return;
    }

    m_pSelf = new AIDBEngine;
}

AIDBEngine::~AIDBEngine()
{
    stop();
}

void AIDBEngine::init()
{
    if (!m_bDefragmenting)
    {
        return;
    }

    AiDBTask *pTask = new AiDBTask;
    pTask->Type = DBTT_Defragment;
    addTask(pTask);
}

bool AIDBEngine::start()
{
    hl::mutex::scoped_lock lm(mCtrlLocker);
    m_bNeedRun = true;

    if (m_bDefragmenting)
    {
        return false;
    }

    asyncCall(std::bind(&AIDBEngine::startDB, this, true));

    return true;
}

void AIDBEngine::syncDBSheduleToParam()
{
    for (int ch = 0; ch < MAX_CHN_NUM; ++ch)
    {
        if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_DLFD))
        {
            SGVector<SharedDLGroup> grps(getFaceGroupConfigs(~0x0, false));

            for (int i = 0; i < grps.size(); i++)
            {
                setFRAlarmScheduleToParam(ch, grps[i]->Id, grps[i]->AlarmSchedule[ch]);
            }
        }

        if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_LPD))
        {
            SGVector<SharedDLGroup> grps(getPlateGroupConfigs(false));

            for (int i = 0; i < grps.size(); i++)
            {
                setLPRAlarmScheduleToParam(ch, grps[i]->Id, grps[i]->AlarmSchedule[ch]);
            }
        }
    }
}

void AIDBEngine::setFRAlarmScheduleToParam(int channel, const qint64 GrpId, const ScheduleGroupData_t AlarmSchedule[8])
{
    std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule;
    IpcSysJsonPara::schedule_group_data tmp_data(0, 0, 0, 0);
    u8Schedule.clear();

    for (unsigned int i = 0; i < 8; i++) 
    {
        tmp_data._enable = AlarmSchedule[i]._enable;
        tmp_data._start_time = AlarmSchedule[i]._start_time;
        tmp_data._end_time = AlarmSchedule[i]._end_time;
        tmp_data._weekday = AlarmSchedule[i]._weekday;
        u8Schedule.push_back(tmp_data);
    }
    pIpcJParmManage().SetScheduleParameter(GrpId, IpcSysJsonPara::JST_ALM_FR, u8Schedule, channel);
}

void AIDBEngine::setLPRAlarmScheduleToParam(int channel, const qint64 GrpId, const ScheduleGroupData_t AlarmSchedule[8])
{
    std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule;
    IpcSysJsonPara::schedule_group_data tmp_data(0, 0, 0, 0);
    u8Schedule.clear();

    for (unsigned int i = 0; i < 8; i++) 
    {
        tmp_data._enable = AlarmSchedule[i]._enable;
        tmp_data._start_time = AlarmSchedule[i]._start_time;
        tmp_data._end_time = AlarmSchedule[i]._end_time;
        tmp_data._weekday = AlarmSchedule[i]._weekday;
        u8Schedule.push_back(tmp_data);
    }

    pIpcJParmManage().SetScheduleParameter(GrpId, IpcSysJsonPara::JST_ALM_LPR, u8Schedule, channel);
}

AIFaceCntInfo AIDBEngine::getFaceCount(const FaceInfo &c, bool bForce, bool bGetExtFaceCnt)
{
    AIFaceCntInfo info;
    rs_memset_s(&info, sizeof(AIFaceCntInfo), 0, sizeof(AIFaceCntInfo));

    if (!bForce && updateChecking())
    {
        return info;
    }

    if (bGetExtFaceCnt)
    {
        SGString extSql("select count(*) from t_reffaces where faceid in (%1);");
        SGString inSql(faceSearchCond(c, 0, -1, false, true));
        inSql.remove(inSql.size() - 1, 1);
        extSql = extSql.arg(inSql);

        SGByteArray cExtSql(extSql.toUtf8());
        qint64 extFcCnt = counting(cExtSql.constData(), cExtSql.size(), false);

        if (extFcCnt > 0)
        {
            info.ExtraFaceCnt = extFcCnt;
        }
    }

    SGByteArray cSql(faceSearchCond(c).toUtf8());
    qint64 faceCnt = counting(cSql.constData(), cSql.size(), false);

    if (faceCnt > 0)
    {
        info.FaceInfoCnt = faceCnt;
    }

    return info;
}

SGVector<RS_S64> AIDBEngine::getDBFacesId(const SGVector<qint64> &grps)
{
    SGVector<RS_S64> ids;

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

    SGString cond("select id from t_faces");
    if (grps.size())
    {
        cond += " where grpid in (";

        for (int i = 0; i < grps.size(); i++)
        {
            cond += SGString::number(grps[i]);
            cond += (i < grps.size() - 1) ? ',' : ')';
        }
    }

    cond += ';';

    SGByteArray sql(cond.toUtf8());
    ids = _getValues(sql.constData(), sql.size(), m_pDB, true);

    pthread_mutex_unlock(&mDBLocker);

    return ids;
}

int AIDBEngine::processTask(Task *t)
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



int AIDBEngine::addFace(FaceInfo &face, bool notify, bool force, qint64 internalGrp)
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

    if (!force && faceReachMax())
    {
        pthread_mutex_unlock(&mDBLocker);
        return AORT_OVER_MAX_COUNT;
    }

    face.ModifyCnt = 1;
    face.MD5 = AiTools::md5Of(face.Image);

    char *c_sql0 = sqlite3_mprintf("select id from t_faces where md5=%Q;", face.MD5.constData());
    qint64 id = _getValue(c_sql0, strlen(c_sql0), m_pDB, true);
    sqlite3_free(c_sql0);

    char *c_sql = NULL;
    if (id < 0)
    {
        c_sql = sqlite3_mprintf("insert into t_faces (grpid, name, sex, age, modifycnt, country, "
                                "nation, native, idcode, occupation, phone, email, domicile, remark, image, "
                                "feature, version, policy, md5) values (%lld, %Q, %d, %d, %d, %Q, %Q, %Q, %Q, %Q, "
                                "%Q, %Q, %Q, %Q, ?1, ?2, ?3, ?4, %Q);",
                                face.GrpId,
                                face.Name.constData(), face.Sex, face.Age, face.ModifyCnt,
                                face.Country.constData(), face.Nation.constData(),
                                face.NativePos.constData(), face.IdCode.constData(),
                                face.Occupaiton.constData(), face.Phone.constData(),
                                face.Email.constData(), face.Domicile.constData(),
                                face.Remark.constData(), face.MD5.constData());
    }
    else
    {
        c_sql = sqlite3_mprintf("update t_faces set grpid=%lld, name=%Q, sex=%d, age=%d, modifycnt=%d, "
                                "country=%Q, nation=%Q, native=%Q, idcode=%Q, occupation=%Q, phone=%Q, "
                                "email=%Q, domicile=%Q, remark=%Q, image=?1, feature=?2, version=?3, "
                                "policy=?4, md5=%Q where id=%lld;",
                                face.GrpId,
                                face.Name.constData(), face.Sex, face.Age, face.ModifyCnt,
                                face.Country.constData(), face.Nation.constData(),
                                face.NativePos.constData(), face.IdCode.constData(),
                                face.Occupaiton.constData(), face.Phone.constData(),
                                face.Email.constData(), face.Domicile.constData(),
                                face.Remark.constData(), face.MD5.constData(), id);
    }

    int result = AORT_SUCCESS;
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, c_sql, strlen(c_sql), &stmt, NULL);
    sqlite3_free(c_sql);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
        result = AORT_DB_EXEC_FAILED;
    }

    bool bCalcFeature = face.Feature.isEmpty();

    if (bCalcFeature)
    {
        FeatureCalculator::featureOfImage(face.Image, face.Feature, face.FtVersion);
    }

    SharedCArray &feature = face.Feature;

    if (result == AORT_SUCCESS)
    {
        sqlite3_bind_blob(stmt, 1, face.Image.constData(), face.Image.size(), SQLITE_STATIC);

        if (feature.isEmpty())
        {
            result = AORT_CALC_FEATURE_FAILED;
        }
        else
        {
            sqlite3_bind_blob(stmt, 2, feature.data(), feature.size(), SQLITE_STATIC);
        }

        sqlite3_bind_int(stmt, 3, face.FtVersion);
        sqlite3_bind_blob(stmt, 4, face.EnableChnAlarm.constData(), face.EnableChnAlarm.size(), SQLITE_STATIC);
    }

    if (result == AORT_SUCCESS)
    {
        rc = sqlite3_step(stmt);

        if (rc == SQLITE_DONE)
        {
            if (id < 0)
            {
                face.Id = sqlite3_last_insert_rowid(m_pDB);
            }
            else
            {
                face.Id = id;
            }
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
        notifyChangesLater(DBType_Face_E);
    }

    return result;
}


int AIDBEngine::addInternalFace(FaceInfo &face, bool notify, bool force, qint64 internalGrp)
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

    if (!force && faceReachMax())
    {
        pthread_mutex_unlock(&mDBLocker);
        return AORT_OVER_MAX_COUNT;
    }

    face.ModifyCnt = 1;
    face.MD5 = AiTools::md5Of(face.Image);

    char *c_sql0 = sqlite3_mprintf("select id from t_faces where md5=%Q;", face.MD5.constData());
    qint64 id = _getValue(c_sql0, strlen(c_sql0), m_pDB, true);
    sqlite3_free(c_sql0);

    char *c_sql = NULL;
    if (id < 0)
    {
        c_sql = sqlite3_mprintf("insert into t_faces (grpid, name, sex, age, modifycnt, country, "
                                "nation, native, idcode, occupation, phone, email, domicile, remark, image, "
                                "feature, version, policy, md5) values (%lld, %Q, %d, %d, %d, %Q, %Q, %Q, %Q, %Q, "
                                "%Q, %Q, %Q, %Q, ?1, ?2, ?3, ?4, %Q);",
                                face.GrpId,
                                face.Name.constData(), face.Sex, face.Age, face.ModifyCnt,
                                face.Country.constData(), face.Nation.constData(),
                                face.NativePos.constData(), face.IdCode.constData(),
                                face.Occupaiton.constData(), face.Phone.constData(),
                                face.Email.constData(), face.Domicile.constData(),
                                face.Remark.constData(), face.MD5.constData());
    }
    else
    {
		c_sql = sqlite3_mprintf("update t_faces set grpid=%lld, name=%Q, sex=%d, age=%d, modifycnt=%d, "
	                                "country=%Q, nation=%Q, native=%Q, idcode=%Q, occupation=%Q, phone=%Q, "
	                                "email=%Q, domicile=%Q, remark=%Q, image=?1, feature=?2, version=?3, "
	                                "policy=?4, md5=%Q where grpid=%lld and id=%lld;", face.GrpId,
				                    face.Name.constData(), face.Sex, face.Age, face.ModifyCnt,
				                    face.Country.constData(), face.Nation.constData(),
				                    face.NativePos.constData(), face.IdCode.constData(),
				                    face.Occupaiton.constData(), face.Phone.constData(),
				                    face.Email.constData(), face.Domicile.constData(),
				                    face.Remark.constData(), face.MD5.constData(), face.GrpId, id);
    }

    int result = AORT_SUCCESS;
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, c_sql, strlen(c_sql), &stmt, NULL);
    sqlite3_free(c_sql);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
        result = AORT_DB_EXEC_FAILED;
    }

    bool bCalcFeature = face.Feature.isEmpty();

    if (bCalcFeature)
    {
        FeatureCalculator::featureOfImage(face.Image, face.Feature, face.FtVersion);
    }

    SharedCArray &feature = face.Feature;

    if (result == AORT_SUCCESS)
    {
        sqlite3_bind_blob(stmt, 1, face.Image.constData(), face.Image.size(), SQLITE_STATIC);

        if (feature.isEmpty())
        {
            result = AORT_CALC_FEATURE_FAILED;
        }
        else
        {
            sqlite3_bind_blob(stmt, 2, feature.data(), feature.size(), SQLITE_STATIC);
        }

        sqlite3_bind_int(stmt, 3, face.FtVersion);
        sqlite3_bind_blob(stmt, 4, face.EnableChnAlarm.constData(), face.EnableChnAlarm.size(), SQLITE_STATIC);
    }

    if (result == AORT_SUCCESS)
    {
        rc = sqlite3_step(stmt);

        if (rc == SQLITE_DONE)
        {
            if (id < 0)
            {
                face.Id = sqlite3_last_insert_rowid(m_pDB);
            }
            else
            {
                face.Id = id;
            }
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
        notifyChangesLater(DBType_Face_E);
    }

    return result;
}

int AIDBEngine::modifyFace(const FaceInfo &face, bool notify)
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

    bool bModifyImg = face.Image.size();
    bool bModifyFeature = bModifyImg || face.Feature.size();

    int modifyCnt = face.ModifyCnt + 1;

    SGString cond;

    if (face.MD5.isEmpty())
    {
        cond.sprintf("id=%lld", face.Id);
    }
    else
    {
        cond.sprintf("md5='%s'", face.MD5.constData());
    }

    char *c_sql = sqlite3_mprintf("update t_faces set name=%Q, sex=%d, age=%d, "
                                  "modifycnt=%d, country=%Q, nation=%Q, native=%Q, "
                                  "idcode=%Q, occupation=%Q, phone=%Q, email=%Q, "
                                  "domicile=%Q, remark=%Q%s%s, policy=?4%s where %s;",
                                  face.Name.constData(), face.Sex, face.Age, modifyCnt,
                                  face.Country.constData(), face.Nation.constData(),
                                  face.NativePos.constData(), face.IdCode.constData(),
                                  face.Occupaiton.constData(), face.Phone.constData(),
                                  face.Email.constData(), face.Domicile.constData(),
                                  face.Remark.constData(), bModifyImg ? ", image=?1" : "",
                                  bModifyFeature ? ", feature=?2, version=?3" : "",
                                  bModifyImg ? ", md5=?5" : "", cond.toUtf8().constData());

    sqlite3_stmt *stmt = NULL;
    int result = AORT_SUCCESS;
    int rc = sqlite3_prepare_v2(m_pDB, c_sql, strlen(c_sql), &stmt, NULL);
    sqlite3_free(c_sql);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
        result = AORT_DB_EXEC_FAILED;
    }

    bool bCalcFeature = bModifyImg && face.Feature.isEmpty();
    SGByteArray md5(AiTools::md5Of(face.Image));
    SharedCArray feature;
    quint32 ftVersion = face.FtVersion;

    if (bCalcFeature)
    {
        FeatureCalculator::featureOfImage(face.Image, feature, ftVersion);
    }
    else
    {
        feature = face.Feature;
    }

    if (result == AORT_SUCCESS)
    {
        if (bModifyImg)
        {
            sqlite3_bind_blob(stmt, 1, face.Image.constData(), face.Image.size(), SQLITE_STATIC);
            sqlite3_bind_text(stmt, 5, md5.constData(), md5.size(), SQLITE_STATIC);
        }

        if (bModifyFeature)
        {
            if (feature.isEmpty())
            {
                result = AORT_CALC_FEATURE_FAILED;
            }
            else
            {
                sqlite3_bind_blob(stmt, 2, feature.data(), feature.size(), SQLITE_STATIC);
                sqlite3_bind_int(stmt, 3, ftVersion);
            }
        }

        sqlite3_bind_blob(stmt, 4, face.EnableChnAlarm.constData(), face.EnableChnAlarm.size(), SQLITE_STATIC);
    }

    if (result == AORT_SUCCESS)
    {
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
        notifyChangesLater(DBType_Face_E);
    }

    return result;
}

AIDBEngine::DBEncryptType AIDBEngine::dbEncryptType(const char *fName)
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

bool AIDBEngine::updateChecking() const
{
    return m_bUpdateChecking || m_bDefragmenting;
}

int AIDBEngine::deleteFace(const FaceInfo &face, bool notify)
{
    if (updateChecking())
    {
        return AORT_UPDATING_FEATURE;
    }

    SGString cond;

    if (face.MD5.isEmpty())
    {
        cond.sprintf("id=%lld", face.Id);
    }
    else
    {
        cond.sprintf("md5='%s'", face.MD5.constData());
    }

    char *c_sql = sqlite3_mprintf("delete from t_faces where %s;", cond.toUtf8().constData());
    int rc = exec(c_sql);
    sqlite3_free(c_sql);

    if (rc == AORT_SUCCESS && notify)
    {
        notifyChangesLater(DBType_Face_E);
    }

    return rc;
}

int AIDBEngine::deleteFaces(const SGVector<RS_S64> &facesId)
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

    const char *c_sql = "delete from t_faces where id=?1";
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
        for (int i = 0; i < facesId.size(); i++)
        {
            sqlite3_reset(stmt);
            sqlite3_bind_int64(stmt, 1, facesId[i]);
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
        notifyChangesLater(DBType_Face_E);
    }

    return successCnt;
}

int AIDBEngine::changeFaceGroup(const FaceInfo &face, RS_S64 grpId, bool notify)
{
    if (updateChecking())
    {
        return AORT_UPDATING_FEATURE;
    }

    SGString cond;
    if (face.MD5.isEmpty())
    {
        cond.sprintf("id=%lld", face.Id);
    }
    else
    {
        cond.sprintf("md5='%s'", face.MD5.constData());
    }

    char *c_sql = sqlite3_mprintf("update t_faces set grpid=%lld where %s;", grpId, cond.toUtf8().constData());
    int rc = exec(c_sql);
    sqlite3_free(c_sql);

    if (rc == AORT_SUCCESS && notify)
    {
        notifyChangesLater(DBType_Face_E);
    }

    return rc;
}

int AIDBEngine::addFaceGroup(DLGroupConfig &cfg, bool notify)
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

    if (groupCount(cfg.DetectType, false) >= 17)
    {
        pthread_mutex_unlock(&mDBLocker);
        return AORT_OVER_MAX_COUNT;
    }

    defaultGroupConfig(cfg, DBType_Face_E);

    char *c_sql = sqlite3_mprintf("insert or replace into t_params (grpname, policy, type, similarity, candel, "
                                  "grpenabled, alarmenabled, chnpolicy, alarmoutenable, alarmoutlink, latchtime, "
                                  "email, ftp, cloud, alarmschedule) values (%Q, %d, %d, %d, %d, %d, %d, ?1, ?2, "
                                  "?3, ?4, ?5, ?6, ?7, ?8);",
                                  cfg.Name, cfg.Policy, cfg.DetectType, cfg.Similarity, cfg.bCanDel, cfg.GrpSwitch,
                                  cfg.AlarmSwitch);

    int result = AORT_SUCCESS;
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, c_sql, strlen(c_sql), &stmt, NULL);
    sqlite3_free(c_sql);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
        result = AORT_DB_EXEC_FAILED;
    }

    if (result == AORT_SUCCESS)
    {
        sqlite3_bind_int(stmt, 1, cfg.ChnSwitch);
        sqlite3_bind_int(stmt, 2, cfg.AlarmOutEnable);
        sqlite3_bind_blob(stmt, 3, cfg.AlarmOutLink, sizeof(cfg.AlarmOutLink), SQLITE_STATIC);
        sqlite3_bind_blob(stmt, 4, cfg.AlarmOutTime, sizeof(cfg.AlarmOutTime), SQLITE_STATIC);
        sqlite3_bind_int(stmt, 5, cfg.SendEmail);
        sqlite3_bind_int(stmt, 6, cfg.UploadToFtp);
        sqlite3_bind_int(stmt, 7, cfg.UploadToCloud);
        sqlite3_bind_blob(stmt, 8, cfg.AlarmSchedule, sizeof(cfg.AlarmSchedule), SQLITE_STATIC);

        rc = sqlite3_step(stmt);

        if (rc == SQLITE_ERROR)
        {
            result = AORT_DB_EXEC_FAILED;
            CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pDB));
        }
        else
        {
            cfg.Id = sqlite3_last_insert_rowid(m_pDB);
        }
    }

    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&mDBLocker);

    for (int ch = 0; ch < MAX_CHN_NUM; ++ch)
    {
        pIpcJParmManage().ModifySqlSchedule(cfg.Id, true, false, ch);
        setFRAlarmScheduleToParam(ch, cfg.Id, cfg.AlarmSchedule[ch]);
    }

    if (result == AORT_SUCCESS && notify)
    {
        notifyChangesLater(DBType_Face_E);
    }

    return result;
}

int AIDBEngine::modifyFaceGroup(const DLGroupConfig &cfg, bool notify)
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

    if (cfg.Id < 0)
    {
        pthread_mutex_unlock(&mDBLocker);
        return AORT_GROUP_INVALID;
    }

    char *c_sql = sqlite3_mprintf("update t_params set grpname=%Q, policy=%d, type=%d, similarity=%d, grpenabled=%d, "
                                  "alarmenabled=%d, chnpolicy=?1, alarmoutenable=?2, alarmoutlink=?3, latchtime=?4, "
                                  "email=?5, ftp=?6, cloud=?7, alarmschedule=?8 where id=%lld;",
                                  cfg.Name, cfg.Policy, cfg.DetectType, cfg.Similarity, cfg.GrpSwitch, cfg.AlarmSwitch, cfg.Id);

    int result = AORT_SUCCESS;
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, c_sql, strlen(c_sql), &stmt, NULL);
    sqlite3_free(c_sql);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
        result = AORT_DB_EXEC_FAILED;
    }

    if (result == AORT_SUCCESS)
    {
        sqlite3_bind_int(stmt, 1, cfg.ChnSwitch);
        sqlite3_bind_int(stmt, 2, cfg.AlarmOutEnable);
        sqlite3_bind_blob(stmt, 3, cfg.AlarmOutLink, sizeof(cfg.AlarmOutLink), SQLITE_STATIC);
        sqlite3_bind_blob(stmt, 4, cfg.AlarmOutTime, sizeof(cfg.AlarmOutTime), SQLITE_STATIC);
        sqlite3_bind_int(stmt, 5, cfg.SendEmail);
        sqlite3_bind_int(stmt, 6, cfg.UploadToFtp);
        sqlite3_bind_int(stmt, 7, cfg.UploadToCloud);
        sqlite3_bind_blob(stmt, 8, cfg.AlarmSchedule, sizeof(cfg.AlarmSchedule), SQLITE_STATIC);

        rc = sqlite3_step(stmt);

        if (rc == SQLITE_ERROR)
        {
            result = AORT_DB_EXEC_FAILED;
            CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pDB));
        }
    }

    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&mDBLocker);

    for (int ch = 0; ch < MAX_CHN_NUM; ++ch)
    {
        setFRAlarmScheduleToParam(ch, cfg.Id, cfg.AlarmSchedule[ch]);
    }

    if (result == AORT_SUCCESS && notify)
    {
        notifyChangesLater(DBType_Face_E);
    }

    return result;
}

int AIDBEngine::deleteFaceGroup(const DLGroupConfig &cfg, bool notify)
{
    if (updateChecking())
    {
        return AORT_UPDATING_FEATURE;
    }

    char *c_sql = sqlite3_mprintf("delete from t_params where id=%lld and candel=1;", cfg.Id);
    int rc = exec(c_sql);
    int changecount = 0;
    changecount = sqlite3_changes(m_pDB);
    sqlite3_free(c_sql);

    for (int ch = 0; ch < MAX_CHN_NUM; ++ch)
    {
        pIpcJParmManage().ModifySqlSchedule(cfg.Id, false, true, ch);
        const ScheduleGroupData_t Schedule[8]{};
        setFRAlarmScheduleToParam(ch, cfg.Id, Schedule);
    }

    if (rc == AORT_SUCCESS && changecount && notify)
    {
        notifyChangesLater(DBType_Face_E);
    }

    return changecount ? AORT_SUCCESS : AORT_GRP_INVALID_OR_INTERNAL;
}

int AIDBEngine::addExtraFaceImage(ExtraFaceInfo &face, bool notify, qint64 internalGrp)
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

    if (faceReachMax())
    {
        pthread_mutex_unlock(&mDBLocker);
        return AORT_OVER_MAX_COUNT;
    }

    char *c_sql0 = sqlite3_mprintf("select count(*) from t_reffaces where faceid=%lld;", face.FaceId);
    int lastCnt = _getValue(c_sql0, strlen(c_sql0), m_pDB, false);
    sqlite3_free(c_sql0);

    if (lastCnt >= 10)
    {
        pthread_mutex_unlock(&mDBLocker);
        return AORT_OVER_MAX_COUNT;
    }

    char *c_sql = sqlite3_mprintf("insert or replace into t_reffaces (faceid, image, feature, "
                                  "version) values (%lld, ?1, ?2, ?3);",
                                  face.FaceId);

    int result = AORT_SUCCESS;
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, c_sql, strlen(c_sql), &stmt, NULL);
    sqlite3_free(c_sql);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
        result = AORT_DB_EXEC_FAILED;
    }

    bool bCalcFeature = face.Feature.isEmpty();

    if (bCalcFeature)
    {
        FeatureCalculator::featureOfImage(face.Image, face.Feature, face.FtVersion);
    }

    SharedCArray &feature = face.Feature;

    if (result == AORT_SUCCESS)
    {
        sqlite3_bind_blob(stmt, 1, face.Image.constData(), face.Image.size(), SQLITE_STATIC);

        if (feature.isEmpty())
        {
            result = AORT_CALC_FEATURE_FAILED;
        }
        else
        {
            sqlite3_bind_blob(stmt, 2, feature.data(), feature.size(), SQLITE_STATIC);
            sqlite3_bind_int(stmt, 3, face.FtVersion);
        }
    }

    if (result == AORT_SUCCESS)
    {
        rc = sqlite3_step(stmt);

        if (rc == SQLITE_ERROR)
        {
            result = AORT_DB_EXEC_FAILED;
            CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pDB));
        }
        else
        {
            face.Id = sqlite3_last_insert_rowid(m_pDB);
        }
    }

    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&mDBLocker);

    if (result == AORT_SUCCESS && notify)
    {
        notifyChangesLater(DBType_Face_E);
    }

    return result;
}

int AIDBEngine::deleteExtraFaceImage(const ExtraFaceInfo &face, bool notify)
{
    if (updateChecking())
    {
        return AORT_UPDATING_FEATURE;
    }

    char *c_sql = sqlite3_mprintf("delete from t_reffaces where id=%lld;", face.Id);
    int rc = exec(c_sql);
    int changecount = 0;
    changecount = sqlite3_changes(m_pDB);
    sqlite3_free(c_sql);

    if (rc == AORT_SUCCESS && changecount && notify)
    {
        notifyChangesLater(DBType_Face_E);
    }

    return changecount ? AORT_SUCCESS : AORT_NOT_EXIST;
}

int AIDBEngine::resetDBFacesFeature(const SGVector<RS_S64> &fcIds, const SGVector<RS_S64> &extFcIds)
{
    pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        pthread_mutex_unlock(&mDBLocker);
        return AORT_NO_DB;
    }

    beginTransaction(m_pDB);
    const char *sql_1 = "update t_faces set version=x'ffffffff' where id=?1;";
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
        for (int i = 0; i < fcIds.size(); i++)
        {
            sqlite3_reset(stmt);
            sqlite3_bind_int64(stmt, 1, fcIds[i]);

            rc = sqlite3_step(stmt);

            if (rc != SQLITE_DONE)
            {
                CDEBUG(DBG_COLOR_RED, "sqlite3_step() error(%d): %s", rc, sqlite3_errmsg(m_pDB));
                result = AORT_DB_EXEC_FAILED;
            }
        }
    }

    sqlite3_finalize(stmt);
    const char *sql_2 = "update t_reffaces set version=x'ffffffff' where id=?1;";

    rc = sqlite3_prepare_v2(m_pDB, sql_2, strlen(sql_2), &stmt, NULL);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
        result = AORT_DB_EXEC_FAILED;
    }
    else
    {
        for (int i = 0; i < extFcIds.size(); i++)
        {
            sqlite3_reset(stmt);
            sqlite3_bind_int64(stmt, 1, extFcIds[i]);

            rc = sqlite3_step(stmt);
            if (rc == SQLITE_ERROR)
            {
                result = AORT_DB_EXEC_FAILED;
                CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pDB));
            }
        }
    }

    sqlite3_finalize(stmt);
    commitTransaction(m_pDB);
    pthread_mutex_unlock(&mDBLocker);

    return result;
}

void AIDBEngine::checkHistoryFaces()
{
    RS_S64 grpId = getInternalGroupId(DLDT_Face);
    if (grpId < 0)
    {
        return;
    }

    FaceInfo sc;
    sc.GrpId = grpId;
    sc.Age = 0xff;
    sc.Sex = HST_All;

    AIFaceCntInfo faceCnt = getFaceCount(sc, true);

    if (faceCnt.FaceInfoCnt <= 0)
    {
        return;
    }

    SGList<FaceInfo> fcs(getFaces(sc, 0, faceCnt.FaceInfoCnt, true, false, false, false));

    if (fcs.size() < 300)
    {
        return;
    }

    for (int i = fcs.size() - 1; i > 300; i--)
    {
        deleteFace(fcs[i]);
    }
}

bool AIDBEngine::checkDiskSpace()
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

    RS_U64 u64HddTotalSize = CHddManage::Instance()->GetHddSize(0);

    if (u64HddTotalSize <= (4 * 1024 * 1024 * 1024LL)) 
    {
        mMinDBPartitionSpace = MIN_DB_PARTITION_SPACE_V1;
        mMaxGrpFacesNum = MAX_GRP_FACES_NUM_V1;
        mMaxLogFacesNum = MAX_LOG_FACES_NUM_V1;
    }
    else if (u64HddTotalSize <= (8 * 1024 * 1024 * 1024LL)) 
    {
        mMinDBPartitionSpace = MIN_DB_PARTITION_SPACE_V2;
        mMaxGrpFacesNum = MAX_GRP_FACES_NUM_V2;
        mMaxLogFacesNum = MAX_LOG_FACES_NUM_V2;
    }
    else 
    {
        mMinDBPartitionSpace = MIN_DB_PARTITION_SPACE_V3;
        mMaxGrpFacesNum = MAX_GRP_FACES_NUM_V3;
        mMaxLogFacesNum = MAX_LOG_FACES_NUM_V3;
    }

    const float oneGBytes = 1024 * 1024 * 1024;

    DEBUG("u64HddTotalSize = %fGB, mStorageBytes = %fGB, mUsableBytes = %fGB, mDBMinPartitionSpace = %fGB", u64HddTotalSize / oneGBytes,
          mStorageBytes / oneGBytes,
          mUsableBytes / oneGBytes,
          mMinDBPartitionSpace / oneGBytes);

    DEBUG("mGrpMaxFacesNum = %u, mLogMaxNum = %u", mMaxGrpFacesNum, mMaxLogFacesNum);

    return true;
}

void AIDBEngine::setLogDbState(int state)
{
    if (state == mLogDbState)
    {
        return;
    }

    mLogDbState = state;
}

SGVector<SharedDLGroup> AIDBEngine::getFaceGroupConfigs(RS_U32 typeFlag, bool bDefault, bool bWithInternal)
{
    SGVector<SharedDLGroup> configs;

    /*
    if (updateChecking())
    {
        return configs;
    }*/

    pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        pthread_mutex_unlock(&mDBLocker);
		CDEBUG(DBG_COLOR_RED, "getFaceGroupConfigs fail,m_pDB is null!\n");
        return configs;
    }

    char *sql = sqlite3_mprintf("select * from t_params where (1 << type) & %d != 0;", typeFlag);
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, sql, strlen(sql), &stmt, NULL);
    sqlite3_free(sql);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
    }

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

        RS_U8 policy = sqlite3_column_int(stmt, 2);
        if (policy == DLDP_Internal && !bWithInternal)
        {
            continue;
        }

        SharedDLGroup cfg(std::make_shared<DLGroupConfig>());
        rs_memset_s(cfg.get(), sizeof(DLGroupConfig), 0, sizeof(DLGroupConfig));

        cfg->Policy = policy;
        cfg->Id = sqlite3_column_int(stmt, 0);
        const uchar *cs = sqlite3_column_text(stmt, 1);
        if (cs)
        {
            rs_strncpy_s(cfg->Name, sizeof(cfg->Name), (char *)cs, sizeof(cfg->Name) - 1);
        }

        cfg->DetectType = sqlite3_column_int(stmt, 3);
        cfg->bCanDel = sqlite3_column_int(stmt, 5);

        if (bDefault)
        {
            defaultGroupConfig(*cfg, DBType_Face_E);
        }
        else
        {
            cfg->Similarity = sqlite3_column_int(stmt, 4);
            cfg->GrpSwitch = sqlite3_column_int(stmt, 6);
            cfg->AlarmSwitch = sqlite3_column_int(stmt, 7);
            cfg->ChnSwitch = sqlite3_column_int(stmt, 8);
            cfg->AlarmOutEnable = sqlite3_column_int(stmt, 9);
            readBlob(stmt, 10, cfg->AlarmOutLink, sizeof(cfg->AlarmOutLink));
            readBlob(stmt, 11, cfg->AlarmOutTime, sizeof(cfg->AlarmOutTime));
            cfg->SendEmail = sqlite3_column_int(stmt, 12);
            cfg->UploadToFtp = sqlite3_column_int(stmt, 13);
            cfg->UploadToCloud = sqlite3_column_int(stmt, 14);
            readBlob(stmt, 15, cfg->AlarmSchedule, sizeof(cfg->AlarmSchedule));
        }

        configs.append(cfg);
    }

    sqlite3_finalize(stmt);
    pthread_mutex_unlock(&mDBLocker);
    return configs;
}

SGList<ExtraFaceInfo> AIDBEngine::getExtraFaces(RS_S64 faceId, bool bWithImage, bool bWithFeature)
{
    SGList<ExtraFaceInfo> faces;

    if (updateChecking())
    {
        return faces;
    }

    pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        pthread_mutex_unlock(&mDBLocker);
        return faces;
    }

    char *sql = sqlite3_mprintf("select * from t_reffaces where faceid=%lld "
                                "order by id asc;",
                                faceId);
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, sql, strlen(sql), &stmt, NULL);
    sqlite3_free(sql);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
    }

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

        ExtraFaceInfo info;

        info.Id = sqlite3_column_int(stmt, 0);
        info.FaceId = sqlite3_column_int64(stmt, 1);

        if (bWithImage)
        {
            readBlob(stmt, 2, info.Image);
        }

        if (bWithFeature)
        {
            readBlob(stmt, 3, info.Feature);
            info.FtVersion = sqlite3_column_int(stmt, 4);
        }

        faces.append(info);
    }

    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&mDBLocker);

    return faces;
}

bool AIDBEngine::getExtraFace(RS_S64 id, ExtraFaceInfo &face, bool bWithImage, bool bWithFeature)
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

    char *sql = sqlite3_mprintf("select * from t_reffaces where id=%lld;", id);
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, sql, strlen(sql), &stmt, NULL);
    sqlite3_free(sql);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
    }

    rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW)
    {
        face.Id = sqlite3_column_int(stmt, 0);
        face.FaceId = sqlite3_column_int(stmt, 1);

        if (bWithImage)
        {
            readBlob(stmt, 2, face.Image);
        }

        if (bWithFeature)
        {
            readBlob(stmt, 3, face.Feature);
            face.FtVersion = sqlite3_column_int(stmt, 4);
        }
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

bool AIDBEngine::formatAIStorage()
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

qint64 AIDBEngine::getSnapFaceCount(const AISnapSearchReq &cond)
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
    info.SType = ASST_GetSnapFaceCount;
    info.pReq = &cond;

    int faceCnt = rfs::dbSerchCount(info);

    faceCnt = (faceCnt == -1) ? 0 : faceCnt; 

    pthread_mutex_unlock(&mLogLocker);

    return faceCnt;
}

static bool _getSnapFaces(std::vector<rfs::DiskId> &ids, SGList<SAISnapedFaceInfo> &faces,
                          bool bWithFaceImg, bool bWithBodyImg, bool bWithBgImg, bool bWithFeature)
{
    rfs::DataFeatGet get;
    rfs::rfsVsv infos;
    get.getPicInfo(ids, infos, DLDT_Face);

    if (infos.size() != ids.size())
    {
        CDEBUG(DBG_COLOR_RED, "rfs::DataFeatGet::getPicInfo() error!\n");
        return false;
    }

    for (uint i = 0; i < infos.size(); i++)
    {
        SAISnapedFaceInfo sfc = boost::make_shared<SnapedFaceInfo>();
        faces.append(sfc);

        rs_memcpy_s(&sfc->Id, sizeof(sfc->Id), &ids[i], sizeof(rfs::DiskId));
        const std::shared_ptr<std::vector<char>> &info = infos[i];

        if (info)
        {
            if (info->size() < sizeof(AISnapDataHeader_t))
            {
                continue;
            }

            AISnapDataHeader_t *pHd = (AISnapDataHeader_t *)info->data();

            if (pHd->DataType != DLDT_Face)
            {
                continue;
            }

            if (pHd->Version >= 1 && info->size() >= sizeof(AISnapFaceDataV1_t))
            {
                AISnapFaceDataV1_t *pSi = (AISnapFaceDataV1_t *)info->data();
                sfc->Chn = pSi->Chn;
                sfc->Score = pSi->Score;
                sfc->StartTime = pSi->STime;
                sfc->EndTime = pSi->ETime;
                sfc->SnapId = pSi->SnapId;
                sfc->MatchedId = pSi->MatchedId;
                sfc->MatchedMD5.fromRawBytes(pSi->MatchedMd5, sizeof(pSi->MatchedMd5));
                sfc->Similarity = -1;
                sfc->Gender = pSi->Gender;
                sfc->Age = pSi->Age;
                sfc->Expression = pSi->Expression;
                sfc->Beauty = pSi->Beauty;
                sfc->Race = pSi->Race;
                sfc->GlassType = pSi->Glass;
                sfc->MouthMask = pSi->MouthMask;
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
        for (int i = 0; i < faces.size(); i++)
        {
            std::shared_ptr<std::vector<char>> info;
            rfs::rfsVsv imgs;
            get.getPicDate(ids[i], info, imgType, imgs);

            SAISnapedFaceInfo &sfc = faces[i];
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

        for (int i = 0; i < faces.size(); i++)
        {
            SAISnapedFaceInfo &sfc = faces[i];
            sfc->Feature = fts[i];
            rs_memcpy_s(&sfc->FtVersion, sizeof(sfc->FtVersion), fts[i]->data(), sizeof(RS_U32));
        }
    }

    return true;
}

static bool _getSnapOjbects(std::vector<rfs::DiskId> &ids, SGList<SAISnapedObjInfo> &objs,
                            bool bWithFaceImg, bool bWithBodyImg,
                            bool bWithCarImg, bool bWithBgImg)
{
    rfs::DataFeatGet get;
    rfs::rfsVsv infos;
    get.getPicInfo(ids, infos, DLDT_Object);

    if (infos.size() != ids.size())
    {
        CDEBUG(DBG_COLOR_RED, "rfs::DataFeatGet::getPicInfo() error!\n");
        return false;
    }

    for (uint i = 0; i < infos.size(); i++)
    {
        SAISnapedObjInfo sObj = std::make_shared<SnapedObjInfo>();
        objs.append(sObj);

        rs_memcpy_s(&sObj->Id, sizeof(sObj->Id), &ids[i], sizeof(rfs::DiskId));
        const std::shared_ptr<std::vector<char>> &info = infos[i];

        if (info)
        {
            if (info->size() < sizeof(AISnapDataHeader_t))
            {
                continue;
            }

            AISnapDataHeader_t *pHd = (AISnapDataHeader_t *)info->data();

            if (pHd->DataType != DLDT_Object)
            {

                continue;
            }
            if (pHd->Version >= 4 && info->size() >= sizeof(AISnapObjDataV4_t)) 
            {
                AISnapObjDataV4_t *pDV4 = (AISnapObjDataV4_t *)info->data();
                sObj->Chn = pDV4->Chn;
                sObj->Type = pDV4->Type;
                sObj->StartTime = pDV4->STime;
                sObj->EndTime = pDV4->ETime;
                sObj->SnapId = pDV4->SnapId;
                sObj->GrpId = pDV4->GrpId;
                sObj->Plate.fromRawBytes(pDV4->Plate);
                sObj->MatchedPlate.fromRawBytes(pDV4->MatchedPlate);
            }
            else 
            {
                if (pHd->Version >= 1 && info->size() >= sizeof(AISnapObjDataV1_t))
                {
                    AISnapObjDataV1_t *pSi = (AISnapObjDataV1_t *)info->data();
                    sObj->Chn = pSi->Chn;
                    sObj->Type = pSi->Type;
                    sObj->StartTime = pSi->STime;
                    sObj->EndTime = pSi->ETime;
                    sObj->SnapId = pSi->SnapId;
                }

                if (pHd->Version >= 2 && info->size() >= sizeof(AISnapObjDataV2_t))
                {
                    AISnapObjDataV2_t *pDV2 = (AISnapObjDataV2_t *)info->data();
                    sObj->Plate.fromRawBytes(pDV2->Plate);
                }

                if (pHd->Version >= 3 && info->size() >= sizeof(AISnapObjDataV3_t))
                {
                    AISnapObjDataV3_t *pDV3 = (AISnapObjDataV3_t *)info->data();
                    sObj->MatchedPlate.fromRawBytes(pDV3->MatchedPlate);
                    sObj->GrpId = pDV3->GrpId;
                }
                else
                {
                    sObj->GrpId = 0xffffffff;
                }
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

    if (bWithCarImg)
    {
        imgType.picFix |= 0x1 << 2;
    }

    if (bWithBgImg)
    {
        imgType.picFix |= 0x1 << 3;
    }

    if (imgType.picFix != 0x0)
    {
        for (int i = 0; i < objs.size(); i++)
        {
            std::shared_ptr<std::vector<char>> info;
            rfs::rfsVsv imgs;
            get.getPicDate(ids[i], info, imgType, imgs);

            SharedCArray faceImg, bodyImg, carImg;
            SAISnapedObjInfo &sObj = objs[i];
            uint picIdx = 0;

            if (bWithFaceImg && picIdx < imgs.size())
            {
                faceImg = imgs[picIdx++];
            }

            if (bWithBodyImg && picIdx < imgs.size())
            {
                bodyImg = imgs[picIdx++];
            }

            if (bWithCarImg && picIdx < imgs.size())
            {
                carImg = imgs[picIdx++];
            }

            if (bWithBgImg && picIdx < imgs.size())
            {
                sObj->BgImg = imgs[picIdx++];
            }

            if (bodyImg.size() > 0)
            {
                sObj->ObjImg = bodyImg;
            }
            else if (carImg.size() > 0)
            {
                sObj->ObjImg = carImg;
            }
            else
            {
                sObj->ObjImg = faceImg;
            }
        }
    }

    return true;
}

SGList<SAISnapedFaceInfo> AIDBEngine::getSnapFaces(const AISnapSearchReq &req, int start, int count,
                                                   bool bWithFaceImg, bool bWithBodyImg,
                                                   bool bWithBgImg, bool bWithFeature)
{
    SGList<SAISnapedFaceInfo> faces;

    pthread_mutex_lock(&mLogLocker);

    if (mLogDbState != DBS_Running)
    {
        pthread_mutex_unlock(&mLogLocker);
        return faces;
    }

    AIFsSearchReq_t info;
    info.stime = req.StartTime;
    info.etime = req.EndTime;
    info.SType = ASST_GetSnapFaces;
    info.pReq = &req;

    std::vector<rfs::DiskId> diskIds;
    rfs::SearchCriteria cond(mMaxLogFacesNum, req.SortType);
    rfs::dbSerchStart(info, diskIds, cond);

    if (start >= (int)diskIds.size())
    {
        pthread_mutex_unlock(&mLogLocker);
        return faces;
    }

    uint end = start + count;
    end = sgMin((unsigned int)diskIds.size(), end);

    std::vector<rfs::DiskId> reqIds(end - start);

    if (reqIds.size())
    {
        size_t bytes = reqIds.size() * sizeof(rfs::DiskId);
        rs_memcpy_s(reqIds.data(), bytes, diskIds.data() + start, bytes);
    }

    _getSnapFaces(reqIds, faces, bWithFaceImg, bWithBodyImg, bWithBgImg, bWithFeature);

    pthread_mutex_unlock(&mLogLocker);

    return faces;
}

SGList<SAISnapedFaceInfo> AIDBEngine::getSnapFaces(const SGVector<AIDiskId_t> &ids, int from, int count,
                                                   bool bWithFaceImg, bool bWithBodyImg,
                                                   bool bWithBgImg, bool bWithFeature)
{
    SGList<SAISnapedFaceInfo> faces;

    pthread_mutex_lock(&mLogLocker);

    if (mLogDbState != DBS_Running || from >= ids.size())
    {
        pthread_mutex_unlock(&mLogLocker);
        return faces;
    }

    int end = from + count;
    end = end <= ids.size() ? end : ids.size();

    std::vector<rfs::DiskId> reqIds(end - from);

    if (reqIds.size())
    {
        size_t bytes = reqIds.size() * sizeof(rfs::DiskId);
        rs_memcpy_s(reqIds.data(), bytes, ids.data() + from, bytes);
    }

    _getSnapFaces(reqIds, faces, bWithFaceImg, bWithBodyImg, bWithBgImg, bWithFeature);

    pthread_mutex_unlock(&mLogLocker);

    return faces;
}

SGVector<AIFeatureID> AIDBEngine::getSnapedFeaturesId(const AISnapSearchReq &req, int start, int count)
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
    info.SType = ASST_GetSnapFaces;
    info.pReq = &req;

    std::vector<rfs::DiskId> diskIds;
    rfs::SearchCriteria cond(mMaxLogFacesNum, req.SortType);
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

SGVector<AIFeatureID> AIDBEngine::getSnapedFeaturesId(const SGVector<AIDiskId_t> &faceIds, int start, int count)
{
    SGVector<AIFeatureID> indexs;

    if (start >= faceIds.size())
    {
        return indexs;
    }

    int end = start + count;
    end = end <= faceIds.size() ? end : faceIds.size();

    indexs.resize(end - start);
    size_t bytes = indexs.size() * sizeof(AIFeatureID);

    rs_memcpy_s(indexs.data(), bytes, faceIds.data() + start, bytes);

    return indexs;
}

SGVector<AIDiskId_t> AIDBEngine::getSnapedFacesId(const AISnapSearchReq &req, int start, int count)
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
    info.SType = ASST_GetSnapFaces;
    info.pReq = &req;

    uint end = start + count;
    std::vector<rfs::DiskId> diskIds;
    rfs::SearchCriteria cond(sgMin(end, uint(mMaxLogFacesNum)), req.SortType);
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

SGVector<AIDiskId_t> AIDBEngine::getSnapedObjectsId(const AIObjSearchReq &req, int start, int count)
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
    info.SType = ASST_GetSnapObjects;
    info.pReq = &req;

    uint end = start + count;
    std::vector<rfs::DiskId> diskIds;
    rfs::SearchCriteria cond(sgMin(end, uint(mMaxLogFacesNum)), req.SortType);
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

qint64 AIDBEngine::getLogCount(const AILogSearchReq &req)
{
    pthread_mutex_lock(&mLogLocker);

    if (mLogDbState != DBS_Running)
    {
        pthread_mutex_unlock(&mLogLocker);
        return 0;
    }

    AISnapSearchReq searchReq;
    searchReq.StartTime = req.StartTime;
    searchReq.EndTime = req.EndTime;
    searchReq.ChnFlags = req.ChnFlags;
    searchReq.Groups = req.Groups;

    AIFsSearchReq_t info;
    info.stime = req.StartTime;
    info.etime = req.EndTime;
    info.SType = ASST_GetSnapFaceCount;
    info.pReq = &searchReq;

    int logCnt = rfs::dbSerchCount(info);

    logCnt = (logCnt == -1) ? 0 : logCnt; 

    pthread_mutex_unlock(&mLogLocker);

    return logCnt;
}

AIFaceReportInfo AIDBEngine::getFaceReport(const AISnapSearchReq &req)
{
    AIFaceReportInfo result;
    rs_memset_s(&result, sizeof(result), 0, sizeof(result));

    pthread_mutex_lock(&mLogLocker);
    if (mLogDbState != DBS_Running)
    {
        pthread_mutex_unlock(&mLogLocker);
        return result;
    }

    AISnapSearchReq sReq = req;
    AIFaceSearchAttr &sAttr = sReq.FaceAttr;

    AIFsSearchReq_t info;
    info.stime = req.StartTime;
    info.etime = req.EndTime;
    info.SType = ASST_GetSnapFaceCount;
    info.pReq = &sReq;

    for (int i = 0; i < GD_Max; i++)
    {
        sAttr.GenderFlags = 0x0;
        sg_set_bit((uchar *)&sAttr.GenderFlags, i);

        int faceCnt = rfs::dbSerchCount(info);

        faceCnt = (faceCnt == -1) ? 0 : faceCnt; 

        if (faceCnt > 0)
        {
            result.GenderCnt[i] = faceCnt;
        }
    }

    int ageMaxCnt = sgMin(int(req.FaceAttr.AgeGrpCnt), 8);
    sAttr.GenderFlags = req.FaceAttr.GenderFlags;
    sAttr.AgeGrpCnt = 1;

    for (int i = 0; i < ageMaxCnt; i++)
    {
        sAttr.MinAge[0] = req.FaceAttr.MinAge[i];
        sAttr.MaxAge[0] = req.FaceAttr.MaxAge[i];

        int faceCnt = rfs::dbSerchCount(info);

        faceCnt = (faceCnt == -1) ? 0 : faceCnt; 

        if (faceCnt > 0)
        {
            result.AgeCnt[i] = faceCnt;
        }
    }

    pthread_mutex_unlock(&mLogLocker);

    return result;
}

qint64 AIDBEngine::getSnapObjectCount(const AIObjSearchReq &cond)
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
    info.SType = ASST_GetSnapObjectCount;
    info.pReq = &cond;
    int logCnt = rfs::dbSerchCount(info);

    logCnt = (logCnt == -1) ? 0 : logCnt; 

    pthread_mutex_unlock(&mLogLocker);

    return logCnt;
}

SGList<SAISnapedObjInfo> AIDBEngine::getSnapObjects(const AIObjSearchReq &req, int start, int count,
                                                    bool bForIndex, bool bWithObjImg, bool bWithBgImg)
{
    SGList<SAISnapedObjInfo> objects;

    pthread_mutex_lock(&mLogLocker);

    if (mLogDbState != DBS_Running)
    {
        pthread_mutex_unlock(&mLogLocker);
        return objects;
    }

    AIFsSearchReq_t info;
    info.stime = req.StartTime;
    info.etime = req.EndTime;
    info.SType = ASST_GetSnapObjects;
    info.pReq = &req;

    std::vector<rfs::DiskId> diskIds;
    rfs::SearchCriteria cond(mMaxLogFacesNum, req.SortType);
    rfs::dbSerchStart(info, diskIds, cond);

    if (start >= (int)diskIds.size())
    {
        pthread_mutex_unlock(&mLogLocker);
        return objects;
    }

    uint end = start + count;
    end = sgMin((unsigned int)diskIds.size(), end);

    std::vector<rfs::DiskId> reqIds(end - start);
    if (reqIds.size())
    {
        size_t bytes = reqIds.size() * sizeof(rfs::DiskId);

        rs_memcpy_s(reqIds.data(), bytes, diskIds.data() + start, bytes);
    }

    if (bForIndex)
    {
        bWithObjImg = false;
        bWithBgImg = false;
    }

    _getSnapOjbects(reqIds, objects, bWithObjImg, bWithObjImg, bWithObjImg, bWithBgImg);

    pthread_mutex_unlock(&mLogLocker);

    return objects;
}

SGList<SAISnapedObjInfo> AIDBEngine::getSnapObjects(const SGVector<AIDiskId_t> &ids, int from, int count,
                                                    bool bWithObjImg, bool bWithBgImg)
{
    SGList<SAISnapedObjInfo> objects;

    pthread_mutex_lock(&mLogLocker);
    if (mLogDbState != DBS_Running || from >= ids.size())
    {
        pthread_mutex_unlock(&mLogLocker);
        return objects;
    }

    int end = from + count;
    end = end <= ids.size() ? end : ids.size();

    std::vector<rfs::DiskId> reqIds(end - from);

    if (reqIds.size())
    {
        size_t bytes = reqIds.size() * sizeof(rfs::DiskId);

        rs_memcpy_s(reqIds.data(), bytes, ids.data() + from, bytes);
    }

    _getSnapOjbects(reqIds, objects, bWithObjImg, bWithObjImg, bWithObjImg, bWithBgImg);

    pthread_mutex_unlock(&mLogLocker);

    return objects;
}

SGList<AILogInfo> AIDBEngine::getFaceLogs(const AILogSearchReq &req, int start, int count)
{
    SGList<AILogInfo> logs;

    pthread_mutex_lock(&mLogLocker);

    if (mLogDbState != DBS_Running)
    {
        pthread_mutex_unlock(&mLogLocker);
        return logs;
    }

    AISnapSearchReq searchReq;
    searchReq.StartTime = req.StartTime;
    searchReq.EndTime = req.EndTime;
    searchReq.ChnFlags = req.ChnFlags;
    searchReq.Groups = req.Groups;

    AIFsSearchReq_t info;
    info.stime = req.StartTime;
    info.etime = req.EndTime;
    info.SType = ASST_GetSnapFaces;
    info.pReq = &searchReq;

    uint end = start + count;
    std::vector<rfs::DiskId> diskIds;
    rfs::dbSerchStart(info, diskIds, rfs::SearchCriteria(end, ARST_Ascending));

    end = sgMin((unsigned int)diskIds.size(), end);

    std::vector<rfs::DiskId> reqIds(end - start);
    if (reqIds.size())
    {
        size_t bytes = reqIds.size() * sizeof(rfs::DiskId);
        rs_memcpy_s(reqIds.data(), bytes, diskIds.data() + start, bytes);
    }

    rfs::DataFeatGet get;
    rfs::rfsVsv infos;
    get.getPicInfo(reqIds, infos);

    for (uint i = 0; i < infos.size(); i++)
    {
        const std::shared_ptr<std::vector<char>> &info = infos[i];

        if (info)
        {
            if (info->size() < sizeof(AISnapDataHeader_t))
            {
                continue;
            }

            AISnapDataHeader_t *pHd = (AISnapDataHeader_t *)info->data();

            if (pHd->DataType != DLDT_Face)
            {
                continue;
            }

            if (pHd->Version == 1 && info->size() >= sizeof(AISnapFaceDataV1_t))
            {
                AISnapFaceDataV1_t *pSi = (AISnapFaceDataV1_t *)info->data();

                AILogInfo lg;
                lg.Grp = pSi->GrpId;
                lg.Chn = pSi->Chn;
                lg.Time = pSi->STime;
                lg.Type = req.Type;

                logs.append(lg);
            }
        }
    }

    pthread_mutex_unlock(&mLogLocker);

    return logs;
}

SGVector<int> AIDBEngine::getLogOverview(const SGVector<qint64> &startSecs, const SGBitArray &chns, quint32 typeFlags)
{
    pthread_mutex_lock(&mLogLocker);

    SGVector<int> overview(startSecs.size() - 1, 0);

    if (mLogDbState != DBS_Running)
    {
        pthread_mutex_unlock(&mLogLocker);
        return overview;
    }

    if (sg_bit_isset(&typeFlags, ACPT_Face))
    {
        AISnapSearchReq searchReq;
        searchReq.ChnFlags = chns;

        AIFsSearchReq_t info;
        info.SType = ASST_GetSnapFaceCount;
        info.pReq = &searchReq;

        for (int i = 0; i < startSecs.size() - 1; i++)
        {
            searchReq.StartTime = startSecs[i];
            searchReq.EndTime = startSecs[i + 1];
            info.stime = searchReq.StartTime;
            info.etime = searchReq.EndTime;

            int faceCnt = rfs::dbSerchCount(info);
            faceCnt = (faceCnt == -1) ? 0 : faceCnt; 
            overview[i] = faceCnt >= 0 ? faceCnt : 0;
        }
    }
    else if (typeFlags != 0x0)
    {
        AIObjSearchReq searchReq;
        searchReq.ChnFlags = chns;

        for (int t = ACPT_HumanBody; t < ACPT_Count; t++)
        {
            if (sg_bit_isset(&typeFlags, t))
            {
                searchReq.Types.append(t);
            }
        }

        AIFsSearchReq_t info;
        info.SType = ASST_GetSnapObjectCount;
        info.pReq = &searchReq;

        for (int i = 0; i < startSecs.size() - 1; i++)
        {
            searchReq.StartTime = startSecs[i];
            searchReq.EndTime = startSecs[i + 1];
            info.stime = searchReq.StartTime;
            info.etime = searchReq.EndTime;

            int objCnt = rfs::dbSerchCount(info);
            objCnt = (objCnt == -1) ? 0 : objCnt; 
            overview[i] = objCnt >= 0 ? objCnt : 0;
        }
    }

    pthread_mutex_unlock(&mLogLocker);

    return overview;
}

void AIDBEngine::logFace(const SAISnapCache &fCache)
{
    if (mLogDbState != DBS_Running)
    {
        CDEBUG(DBG_COLOR_RED, "DB is not running!");
        return;
    }

    const SAICamSnapedInfo &sfc = fCache->SInfo;
    const AIFaceAttr &fAttr = sfc->FaceAttr;

    SharedCArray info(sizeof(AISnapFaceData_t));

    AISnapFaceData_t *pSDat = (AISnapFaceData_t *)info.data();
    pSDat->Header.Version = 1;
    pSDat->Header.DataType = DLDT_Face;
    pSDat->GrpId = fCache->Grp ? fCache->Grp->Id : -1;
    pSDat->STime = AiTools::recTimeToTime_t(sfc->StartTime);
    pSDat->ETime = AiTools::recTimeToTime_t(sfc->EndTime);
    pSDat->MatchedId = fCache->Id;
    pSDat->SnapId = sfc->Id;
    pSDat->Chn = sfc->Chn;
    pSDat->Score = sfc->Score;
    pSDat->Gender = fAttr.Gender;
    pSDat->Age = fAttr.Age;
    pSDat->Expression = fAttr.Expression;
    pSDat->Beauty = fAttr.Beauty;
    pSDat->Race = fAttr.Race;
    pSDat->Glass = fAttr.GlassType;
    pSDat->MouthMask = fAttr.MouthMask;
    pSDat->FtSize = sfc->Feature.size();

    if (fCache->UUId.size() > 0)
    {
        rs_strncpy_s(pSDat->MatchedMd5, sizeof(pSDat->MatchedMd5), fCache->UUId.constData(), sizeof(pSDat->MatchedMd5) - 1);
    }

    SharedCArray emptyArray(0);
    rfs::rfsVsv imgs;
    imgs.push_back(sfc->FaceImg.d() ? sfc->FaceImg.d() : emptyArray.d());
    imgs.push_back(sfc->BodyImg.d() ? sfc->BodyImg.d() : emptyArray.d());
    imgs.push_back(emptyArray.d());
    imgs.push_back(sfc->BgImg.d() ? sfc->BgImg.d() : emptyArray.d());

    rfs::write(info.d(), sfc->Feature.d() ? sfc->Feature.d() : emptyArray.d(),
               imgs, pSDat->STime, emptyArray.d());
}

void AIDBEngine::logObject(const SAISnapCache &oCache)
{
    if (mLogDbState != DBS_Running)
    {
        return;
    }

    const SAICamSnapedInfo &sObj = oCache->SInfo;
    SharedCArray info(sizeof(AISnapObjData_t));
    AISnapObjDataV4_t *pSV4 = (AISnapObjDataV4_t *)info.data();

    pSV4->Header.Version = 4;
    pSV4->Header.DataType = DLDT_Object;
    pSV4->STime = AiTools::recTimeToTime_t(sObj->StartTime);
    pSV4->ETime = AiTools::recTimeToTime_t(sObj->EndTime);
    pSV4->SnapId = sObj->Id;
    pSV4->Chn = sObj->Chn;
    pSV4->Type = sObj->PicType;
    pSV4->GrpId = oCache->Grp ? oCache->Grp->Id : 0xffffffff;

    SharedCArray emptyArray(0);
    SharedCArray plate(0);
    SharedCArray smallImg;

    if (pSV4->Type == ACPT_LicensePlate)
    {
        smallImg = sObj->PlateImg;

        if (sObj->Feature.size() > 0)
        {
            rs_strncpy_s(pSV4->Plate, sizeof(pSV4->Plate), sObj->Feature.constData(), sObj->Feature.size());
            plate.resize(40);
            rs_strncpy_s(plate.data(), plate.size(), pSV4->Plate, sizeof(pSV4->Plate));
        }
        else
        {
            rs_memset_s(pSV4->Plate, sizeof(pSV4->Plate), 0, sizeof(pSV4->Plate));
        }
    }
    else
    {
        smallImg = sObj->FaceImg;
        rs_memset_s(pSV4->Plate, sizeof(pSV4->Plate), 0, sizeof(pSV4->Plate));
    }

    if (oCache->UUId.size() > 0)
    {
        rs_strncpy_s(pSV4->MatchedPlate, sizeof(pSV4->MatchedPlate), oCache->UUId.constData(), oCache->UUId.size());
    }
    else
    {
        rs_memset_s(pSV4->MatchedPlate, sizeof(pSV4->MatchedPlate), 0, sizeof(pSV4->MatchedPlate));
    }

    rfs::rfsVsv imgs;
    imgs.push_back(smallImg.d() ? smallImg.d() : emptyArray.d());
    imgs.push_back(sObj->BodyImg.d() ? sObj->BodyImg.d() : emptyArray.d());
    imgs.push_back(sObj->CarImg.d() ? sObj->CarImg.d() : emptyArray.d());
    imgs.push_back(sObj->BgImg.d() ? sObj->BgImg.d() : emptyArray.d());

    rfs::write(info.d(), emptyArray.d(), imgs, pSV4->STime, plate.d());
}

SGString AIDBEngine::validRootDBPath()
{
    SGString rootPath(EXTEND_MOUNT_DIR);
    SGString dbName("faces.db");
    SGString chiperName(SQLCHIP_FACES_DB);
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

    SGByteArray cPath((rootPath + dbName).toUtf8());

    if (access(cPath.constData(), F_OK) != 0)
    {
        CDEBUG(DBG_COLOR_RED, "DBPath %s is not exist!\n", cPath.constData());
    }

    int encType = dbEncryptType(cPath.constData());

    if (encType < DET_Invalid)
    {
        return rootPath;
    }

    return SGString();
}

SGList<FaceInfo> AIDBEngine::getFaces(const FaceInfo &cond, int start, int count, bool desc, bool bSimpleInfo,
                                      bool bWithImage, bool bWithFeature, bool bWithLock)
{
    SGList<FaceInfo> faces;

    if (bWithLock && updateChecking())
    {
        return faces;
    }

    if (bWithLock)
    {
        pthread_mutex_lock(&mDBLocker);

        if (!m_pDB)
        {
            pthread_mutex_unlock(&mDBLocker);
            return faces;
        }
    }

    SGByteArray cSql(faceSearchCond(cond, start, count, desc).toUtf8());

    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, cSql.constData(), cSql.size(), &stmt, NULL);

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

            FaceInfo info;

            info.Id = sqlite3_column_int64(stmt, 0);
            info.GrpId = sqlite3_column_int64(stmt, 1);
            info.Name = columnText(stmt, 2);
            info.MD5 = columnText(stmt, 19);

            if (!bSimpleInfo)
            {
                info.Sex = sqlite3_column_int(stmt, 3);
                info.Age = sqlite3_column_int(stmt, 4);
                info.ModifyCnt = sqlite3_column_int(stmt, 5);
                info.Country = columnText(stmt, 6);
                info.Nation = columnText(stmt, 7);
                info.NativePos = columnText(stmt, 8);
                info.IdCode = columnText(stmt, 9);
                info.Occupaiton = columnText(stmt, 10);
                info.Phone = columnText(stmt, 11);
                info.Email = columnText(stmt, 12);
                info.Domicile = columnText(stmt, 13);
                info.Remark = columnText(stmt, 14);
                readBlob(stmt, 18, info.EnableChnAlarm);
            }

            if (bWithImage)
            {
                readBlob(stmt, 15, info.Image);
            }

            if (bWithFeature)
            {
                readBlob(stmt, 16, info.Feature);
                info.FtVersion = sqlite3_column_int(stmt, 17);
            }

            faces.append(info);
        }
    }

    sqlite3_finalize(stmt);

    if (bWithLock)
    {
        pthread_mutex_unlock(&mDBLocker);
    }

    return faces;
}

SGList<FaceInfo> AIDBEngine::getFaces(const SGVector<RS_S64> &ids, const std::vector<std::string> &md5s, int from, int count,
                                      bool bSimpleInfo, bool bWithImage, bool bWithFeature)
{
    SGList<FaceInfo> faces;

    if (updateChecking())
    {
        return faces;
    }

    pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        pthread_mutex_unlock(&mDBLocker);
        return faces;
    }

    bool bUseMd5 = md5s.size();

    int end = from + count;
    const char *sql = NULL;

    if (bUseMd5)
    {
        end = end < int(md5s.size()) ? end : md5s.size();
        sql = "select * from t_faces where md5=?1;";
    }
    else
    {
        end = end < int(ids.size()) ? end : ids.size();
        sql = "select * from t_faces where id=?1;";
    }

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

            if (bUseMd5)
            {
                sqlite3_bind_text(stmt, 1, md5s[i].c_str(), md5s[i].size(), SQLITE_STATIC);
            }
            else
            {
                sqlite3_bind_int64(stmt, 1, ids[i]);
            }

            rc = sqlite3_step(stmt);

            if (rc == SQLITE_ROW)
            {
                FaceInfo info;

                info.Id = sqlite3_column_int64(stmt, 0);
                info.GrpId = sqlite3_column_int64(stmt, 1);
                info.Name = columnText(stmt, 2);
                info.MD5 = columnText(stmt, 19);

                if (!bSimpleInfo)
                {
                    info.Sex = sqlite3_column_int(stmt, 3);
                    info.Age = sqlite3_column_int(stmt, 4);
                    info.ModifyCnt = sqlite3_column_int(stmt, 5);
                    info.Country = columnText(stmt, 6);
                    info.Nation = columnText(stmt, 7);
                    info.NativePos = columnText(stmt, 8);
                    info.IdCode = columnText(stmt, 9);
                    info.Occupaiton = columnText(stmt, 10);
                    info.Phone = columnText(stmt, 11);
                    info.Email = columnText(stmt, 12);
                    info.Domicile = columnText(stmt, 13);
                    info.Remark = columnText(stmt, 14);
                    readBlob(stmt, 18, info.EnableChnAlarm);
                }

                if (bWithImage)
                {
                    readBlob(stmt, 15, info.Image);
                }

                if (bWithFeature)
                {
                    readBlob(stmt, 16, info.Feature);
                    info.FtVersion = sqlite3_column_int(stmt, 17);
                }

                faces.append(info);
            }
        }
    }

    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&mDBLocker);

    return faces;
}

SGList<FeatureInfo> AIDBEngine::getFaceFeatures(qint64 grpId)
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

    char *sql = sqlite3_mprintf("select id, feature, version, md5 from t_faces "
                                "where grpid=%lld;",
                                grpId);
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
            readBlob(stmt, 1, info.Feature);
            info.FtVersion = sqlite3_column_int(stmt, 2);
            info.MD5 = columnText(stmt, 3);

            featues.append(info);
        }
    }

    sqlite3_finalize(stmt);

    const char *sql_2 = "select id, feature, version from t_reffaces where faceid=?1;";
    rc = sqlite3_prepare_v2(m_pDB, sql_2, strlen(sql_2), &stmt, NULL);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
    }
    else
    {
        for (int i = 0; i < featues.size(); i++)
        {
            FeatureInfo &faceFt = featues[i];

            sqlite3_reset(stmt);
            sqlite3_bind_int64(stmt, 1, faceFt.Id);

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
                readBlob(stmt, 1, info.Feature);
                info.FtVersion = sqlite3_column_int(stmt, 2);

                faceFt.ExtraInfo.append(info);
            }
        }
    }

    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&mDBLocker);

    return featues;
}

SGList<FeatureInfo> AIDBEngine::getFaceFeatures(const SGVector<qint64> &ids, int start, int count)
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

    const char *sql = "select feature, version, md5 from t_faces where id=?1;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, sql, strlen(sql), &stmt, NULL);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
    }
    else
    {
        int end = start + count;
        end = end <= ids.size() ? end : ids.size();

        for (int i = start; i < end; i++)
        {
            sqlite3_reset(stmt);
            sqlite3_bind_int64(stmt, 1, ids[i]);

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
                info.Id = ids[i];
                readBlob(stmt, 0, info.Feature);
                info.FtVersion = sqlite3_column_int(stmt, 1);
                info.MD5 = columnText(stmt, 2);

                featues.append(info);
            }
        }
    }

    sqlite3_finalize(stmt);

    const char *sql_2 = "select id, feature, version from t_reffaces where faceid=?1;";
    rc = sqlite3_prepare_v2(m_pDB, sql_2, strlen(sql_2), &stmt, NULL);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
    }
    else
    {
        for (int i = 0; i < featues.size(); i++)
        {
            FeatureInfo &faceFt = featues[i];
            sqlite3_reset(stmt);
            sqlite3_bind_int64(stmt, 1, faceFt.Id);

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
                readBlob(stmt, 1, info.Feature);
                info.FtVersion = sqlite3_column_int(stmt, 2);

                faceFt.ExtraInfo.append(info);
            }
        }
    }

    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&mDBLocker);

    return featues;
}

bool AIDBEngine::getFaceFeatures(SGList<ExtFeatureInfo> &features)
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
    const char *sql = "select feature, version from t_faces where id=?1;";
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

    const char *sql_2 = "select feature, version from t_reffaces where id=?1;";
    rc = sqlite3_prepare_v2(m_pDB, sql_2, strlen(sql_2), &stmt, NULL);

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

            if (!efi.bIsExtra)
            {
                continue;
            }

            sqlite3_reset(stmt);
            sqlite3_bind_int(stmt, 1, efi.ExtId);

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

bool AIDBEngine::getFace(RS_S64 id, FaceInfo &face, bool bWithImage, bool bWithFeature)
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

    char *sql = sqlite3_mprintf("select * from t_faces where id=%lld;", id);
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, sql, strlen(sql), &stmt, NULL);
    sqlite3_free(sql);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
    }

    rc = sqlite3_step(stmt);

    if (rc == SQLITE_ROW)
    {
        face.Id = sqlite3_column_int64(stmt, 0);
        face.GrpId = sqlite3_column_int64(stmt, 1);
        face.Name = columnText(stmt, 2);
        face.Sex = sqlite3_column_int(stmt, 3);
        face.Age = sqlite3_column_int(stmt, 4);
        face.ModifyCnt = sqlite3_column_int(stmt, 5);
        face.Country = columnText(stmt, 6);
        face.Nation = columnText(stmt, 7);
        face.NativePos = columnText(stmt, 8);
        face.IdCode = columnText(stmt, 9);
        face.Occupaiton = columnText(stmt, 10);
        face.Phone = columnText(stmt, 11);
        face.Email = columnText(stmt, 12);
        face.Domicile = columnText(stmt, 13);
        face.Remark = columnText(stmt, 14);
        readBlob(stmt, 18, face.EnableChnAlarm);
        face.MD5 = columnText(stmt, 19);

        if (bWithImage)
        {
            readBlob(stmt, 15, face.Image);
        }

        if (bWithFeature)
        {
            readFeature(stmt, 16, face.Feature, 17, face.FtVersion);
        }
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

RS_S64 AIDBEngine::getInternalGroupId(int detectType)
{
    if (updateChecking())
    {
        return -1;
    }

    pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        pthread_mutex_unlock(&mDBLocker);
        return false;
    }

    RS_S64 id = _getInternalGroupId(detectType, m_pDB);
    pthread_mutex_unlock(&mDBLocker);

    return id;
}

bool AIDBEngine::openDB(const char *dbName, sqlite3 **db, bool &encrypted, bool bAutoCreate)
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

        CDEBUG(DBG_COLOR_RED, "openDB(%s) failed, invalid partition, storageBytes = %fGB, mMinDBPartitionSpace = %fGB", dbName, storageBytes / oneGBytes, m_pSelf->mMinDBPartitionSpace / oneGBytes);
        return false;
    }

    DBEncryptType type = dbEncryptType(dbName);
    if (type != DET_Normal && type != DET_EncBySQLite && type != DET_NotExist && type != DET_EncBySQLCipher)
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

    bool bEncrypt = type == DET_EncBySQLite || type == DET_NotExist || type == DET_EncBySQLCipher;
    if (bEncrypt)
    {
        //SGString key = formatHexStringKey().toUtf8();
        sqlite3_key(*db, formatHexStringKey().toUtf8().constData(), strlen(formatHexStringKey().toUtf8().constData()));
        encrypted = true;
    }
    else
    {
        encrypted = false;
    }

    return true;
}

bool AIDBEngine::startDB(bool bCheckPath)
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
        singleShot(60000, std::bind(&AIDBEngine::startDB, this, false));
        return false;
    }

    DEBUG("mDbRootPath:(%s), mFaceDbPath:(%s), mLogRawPart:(%s), mLogIdxPath:(%s)",
          mDbRootPath.c_str(), mFaceDbPath.c_str(), mLogRawPart.c_str(), mLogIdxPath.c_str());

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
        if (!openDB(mFaceDbPath.c_str(), &m_pDB, m_bFDBEncrypted))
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

        DEBUG("openDB (%s) successful, encrypted = %d", mFaceDbPath.c_str(), m_bFDBEncrypted);

        static const char *sql = "PRAGMA foreign_keys=ON;"
                                 "PRAGMA synchronous=FULL;"
                                 "PRAGMA temp_store = MEMORY;"
                                 "create table if not exists t_params ("
                                 "id integer primary key autoincrement,"
                                 "grpname text,"
                                 "policy integer,"
                                 "type integer,"
                                 "similarity integer,"
                                 "candel integer,"
                                 "grpenabled integer,"
                                 "alarmenabled integer,"
                                 "chnpolicy integer,"
                                 "alarmoutenable integer,"
                                 "alarmoutlink blob,"
                                 "latchtime blob,"
                                 "email integer,"
                                 "ftp integer,"
                                 "cloud integer,"
                                 "alarmschedule blob,"
                                 "unique(id)"
                                 ");"

                                 "create table if not exists t_faces ("
                                 "id integer primary key autoincrement,"
                                 "grpid integer references t_params(id) on delete cascade on update cascade,"
                                 "name text,"
                                 "sex integer,"
                                 "age integer,"
                                 "modifycnt integer,"
                                 "country text,"
                                 "nation text,"
                                 "native text,"
                                 "idcode text,"
                                 "occupation text,"
                                 "phone text,"
                                 "email text,"
                                 "domicile text,"
                                 "remark text,"
                                 "image blob,"
                                 "feature blob,"
                                 "version integer default 0,"
                                 "policy blob,"
                                 "md5 text,"
                                 "unique(id, md5)"
                                 ");"

                                 "create table if not exists t_configs ("
                                 "cfgname text,"
                                 "cfgvalue integer,"
                                 "unique(cfgname)"
                                 ");"

                                 "create table if not exists t_reffaces ("
                                 "id integer primary key autoincrement,"
                                 "faceid integer references t_faces(id) on delete cascade on update cascade,"
                                 "image blob,"
                                 "feature blob,"
                                 "version integer default 0,"
                                 "unique(id)"
                                 ");"

                                 "create index if not exists index_t_faces_grpid on t_faces (grpid);"
                                 "create unique index if not exists index_t_faces_md5 on t_faces (md5);"
                                 "create index if not exists index_t_reffaces_faceid on t_reffaces (faceid);";

        bFaceDbOk = sqlite3_exec(m_pDB, sql, NULL, NULL, NULL) == SQLITE_OK;
    }

    pthread_mutex_unlock(&mDBLocker);

    /////////// init plate db ///////////////////////////////////////////////////
    if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
    {
        bool bPlateDbOk = false;
        bool bPDBEncrypted = false;

        pthread_mutex_lock(&mPlateDBLocker);

        if (!m_pPlateDB)
        {
            if (!openDB(mPlateDbPath.c_str(), &m_pPlateDB, bPDBEncrypted))
            {
                m_pPlateDB = NULL;
                pthread_mutex_unlock(&mPlateDBLocker);
                return false;
            }

            DEBUG("openDB (%s) successful, encrypted = %d", mPlateDbPath.c_str(), bPDBEncrypted);

            static const char *sql = "PRAGMA foreign_keys=ON;"
                                     "PRAGMA synchronous=FULL;"
                                     "PRAGMA temp_store = MEMORY;"
                                     "create table if not exists t_params ("
                                     "id integer primary key autoincrement,"
                                     "grpname text,"
                                     "policy integer,"
                                     "type integer,"
                                     "similarity integer,"
                                     "candel integer,"
                                     "grpenabled integer,"
                                     "alarmenabled integer,"
                                     "chnpolicy integer,"
                                     "alarmoutenable integer,"
                                     "alarmoutlink blob,"
                                     "latchtime blob,"
                                     "email integer,"
                                     "ftp integer,"
                                     "cloud integer,"
                                     "alarmschedule blob,"
                                     "unique(id)"
                                     ");"

                                     "create table if not exists t_plates ("
                                     "id text primary key,"
                                     "grpid integer references t_params(id) on delete cascade on update cascade,"
                                     "platecolor integer,"
                                     "carbrand text,"
                                     "cartype text,"
                                     "owner text,"
                                     "sex integer,"
                                     "idcode text,"
                                     "occupation text,"
                                     "phone text,"
                                     "domicile text,"
                                     "remark text,"
                                     "policy blob,"
                                     "audio blob,"
                                     "audiochn blob,"
                                     "audiotm blob,"
                                     "unique(id)"
                                     ");"

                                     "create index if not exists index_t_plates_grpid on t_plates (grpid);"
                                     "create unique index if not exists index_t_plates_id on t_plates (id);";

            bPlateDbOk = sqlite3_exec(m_pPlateDB, sql, NULL, NULL, NULL) == SQLITE_OK;
        }

        pthread_mutex_unlock(&mPlateDBLocker);
    }

    /////////// init log db ////////////////////////////////////////////////////
    pthread_mutex_lock(&mLogLocker);

    if (mLogDbState != DBS_Running && mLogRawPart.size())
    {
        mkdir(mLogIdxPath.c_str(), 0777);
        int rc = rfs::start(mLogRawPart.c_str(), mLogIdxPath.c_str(), AIFsDBAdapter::create, false, true);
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

void AIDBEngine::stop()
{
    hl::mutex::scoped_lock lm(mCtrlLocker);
    m_bNeedRun = false;

    closeDB(true);

    if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
    {
        closePlateDB(true);
        notifyChangesLater(DBType_Plate_E);
    }

    closeLogDB();
    notifyChangesLater(DBType_Face_E);
}

void AIDBEngine::closeDB(bool bWithLocker)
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

void AIDBEngine::closeLogDB()
{
    pthread_mutex_lock(&mLogLocker);

    if (mLogDbState == DBS_Running)
    {
        rfs::stop();
    }

    setLogDbState(DBS_Stoped);
    pthread_mutex_unlock(&mLogLocker);
}

bool AIDBEngine::checkDBPath()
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

    mFaceDbPath = mDbRootPath + SQLCHIP_FACES_DB;//"faces.db";
    mPlateDbPath = mDbRootPath + SQLCHIP_PLATES_DB;//"plates.db";
    mLogIdxPath = mDbRootPath + "ai-log-index";
    mLogRawPart = getRawDiskNode(mDbRootPath);

    return bValid;
}

bool AIDBEngine::checkSDcardRWstate()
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
                CDEBUG(DBG_COLOR_RED, "SD card state is read only!!! Not start AIDBEngine!!!");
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

void AIDBEngine::defragmentDB()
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
            singleShot(60000, std::bind(&AIDBEngine::defragmentDB, this));
            return;
        }

        pthread_mutex_lock(&mDBLocker);
        cleanUpTempDB();

        if (bPathValid)
        {
            DBDefragmenter(mFaceDbPath.c_str());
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
        singleShot(60000, std::bind(&AIDBEngine::defragmentDB, this));
    }
}

void AIDBEngine::validateConfigs()
{
    pthread_mutex_lock(&mCheckLocker);
    m_bUpdateChecking = true;

    checkTablesColumns();   
    checkMd5OfAddedFaces(); 

    m_bUpdateChecking = false;
    pthread_mutex_unlock(&mCheckLocker);

    validateFaceDefaultGroup(); 
    notifyChangesLater(DBType_Face_E);

    if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
    {
        validatePlateDefaultGroup();
        notifyChangesLater(DBType_Plate_E);
    }

    syncDBSheduleToParam(); 
}

void AIDBEngine::validateFaceDefaultGroup()
{
    SGVector<SharedDLGroup> grps(getFaceGroupConfigs(~0x0, false));
    bool bInternalOk = false, bFaceAllowOk = false, bFaceDenyOk = false, bFaceStrangerOk = false;

    for (int i = 0; i < grps.size(); i++)
    {
        if (grps[i]->bCanDel)
        {
            continue;
        }

        if (grps[i]->DetectType == DLDT_Face)
        {
            if (grps[i]->Policy == DLDP_Allow)
            {
                bFaceAllowOk = true;
            }
            else if (grps[i]->Policy == DLDP_Deny)
            {
                bFaceDenyOk = true;
            }
            else if (grps[i]->Policy == DLDP_Unknown)
            {
                bFaceStrangerOk = true;
            }
            else if (grps[i]->Policy == DLDP_Internal) 
            {
                bInternalOk = true;
            }
        }
    }

    DLGroupConfig cfg{};

    if (!bInternalOk)
    {
         
        rs_strcpy_s(cfg.Name, sizeof(cfg.Name), "Internal");
        cfg.DetectType = DLDT_Face;
        cfg.Policy = DLDP_Internal;
        addFaceGroup(cfg);
    }

    if (!bFaceAllowOk)
    {
        rs_strcpy_s(cfg.Name, sizeof(cfg.Name), "Allow List");
        cfg.DetectType = DLDT_Face;
        cfg.Policy = DLDP_Allow;
        addFaceGroup(cfg);
    }

    if (!bFaceDenyOk)
    {
        rs_strcpy_s(cfg.Name, sizeof(cfg.Name), "Block List");
        cfg.DetectType = DLDT_Face;
        cfg.Policy = DLDP_Deny;
        addFaceGroup(cfg);
    }

    if (!bFaceStrangerOk)
    {
        rs_strcpy_s(cfg.Name, sizeof(cfg.Name), "Stranger");
        cfg.DetectType = DLDT_Face;
        cfg.Policy = DLDP_Unknown;
        addFaceGroup(cfg);
    }
}

void AIDBEngine::checkMd5OfAddedFaces()
{
    pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        pthread_mutex_unlock(&mDBLocker);
        return;
    }

    const char *sql_1 = "select id from t_faces where md5 is null;";
    SGVector<RS_S64> ids(_getValues(sql_1, strlen(sql_1), m_pDB, true));

    if (ids.size())
    {
        std::vector<std::string> md5s;
        SGVector<RS_S64> errIds;

        const char *sql_2 = "select image from t_faces where id=?1;";
        sqlite3_stmt *stmt = NULL;
        int rc = sqlite3_prepare_v2(m_pDB, sql_2, strlen(sql_2), &stmt, NULL);

        if (rc != SQLITE_OK)
        {
            CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
        }
        else
        {
            for (int i = 0; i < ids.size(); i++)
            {
                sqlite3_reset(stmt);
                sqlite3_bind_int64(stmt, 1, ids[i]);

                rc = sqlite3_step(stmt);

                if (rc == SQLITE_ROW)
                {
                    SharedCArray img;
                    readBlob(stmt, 0, img);

                    SGByteArray md5(AiTools::md5Of(img));

                    if (md5.isEmpty())
                    {
                        md5s.push_back(std::string());
                        errIds.append(ids[i]);
                    }
                    else
                    {
                        md5s.push_back(md5.constData());
                    }
                }
                else
                {
                    md5s.push_back(std::string());
                }
            }
        }

        sqlite3_finalize(stmt);

        if (md5s.size())
        {
            beginTransaction(m_pDB);

            const char *sql = "update t_faces set md5=?1 where id=?2;";
            sqlite3_stmt *stmt = NULL;
            int rc = sqlite3_prepare_v2(m_pDB, sql, strlen(sql), &stmt, NULL);

            if (rc != SQLITE_OK)
            {
                CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
            }
            else
            {
                for (int i = 0; i < ids.size(); i++)
                {
                    if (md5s[i].empty())
                    {
                        continue;
                    }

                    sqlite3_reset(stmt);
                    sqlite3_bind_text(stmt, 1, md5s[i].c_str(), md5s[i].size(), SQLITE_STATIC);
                    sqlite3_bind_int64(stmt, 2, ids[i]);

                    rc = sqlite3_step(stmt);

                    if (rc != SQLITE_DONE)
                    {
                        CDEBUG(DBG_COLOR_RED, "sqlite3_step() error(%d): %s", rc, sqlite3_errmsg(m_pDB));

                        if (rc == SQLITE_CONSTRAINT)
                        {
                            errIds.append(ids[i]);
                        }
                    }
                }
            }

            sqlite3_finalize(stmt);

            commitTransaction(m_pDB);
        }

        if (errIds.size())
        {
            beginTransaction(m_pDB);

            const char *sql = "delete from t_faces where id=?1;";
            sqlite3_stmt *stmt = NULL;
            int rc = sqlite3_prepare_v2(m_pDB, sql, strlen(sql), &stmt, NULL);

            if (rc != SQLITE_OK)
            {
                CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
            }
            else
            {
                for (int i = 0; i < errIds.size(); i++)
                {
                    sqlite3_reset(stmt);
                    sqlite3_bind_int64(stmt, 1, errIds[i]);

                    rc = sqlite3_step(stmt);

                    if (rc != SQLITE_DONE)
                    {
                        CDEBUG(DBG_COLOR_RED, "sqlite3_step() error(%d): %s", rc, sqlite3_errmsg(m_pDB));
                    }
                }
            }

            sqlite3_finalize(stmt);

            commitTransaction(m_pDB);
        }
    }

    pthread_mutex_unlock(&mDBLocker);
}

void AIDBEngine::cleanUpTempDB()
{
    SGString cmd("rm -f ");
    cmd += tempDBPathOf("*");
    Cmder::system(cmd.toUtf8().constData());
}

void AIDBEngine::checkTablesColumns()
{
    pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        pthread_mutex_unlock(&mDBLocker);
        return;
    }

    SGStringList paraCols(getColumnNames(m_pDB, "t_params"));

    if (!paraCols.contains("chnpolicy"))
    {
        addBlobColumn(m_pDB, "t_params", "chnpolicy");
    }

    SGStringList facesCols(getColumnNames(m_pDB, "t_faces"));

    if (!facesCols.contains("version"))
    {
        addIntegerColumn(m_pDB, "t_faces", "version");
    }

    if (!facesCols.contains("policy"))
    {
        addBlobColumn(m_pDB, "t_faces", "policy");
    }

    if (!facesCols.contains("md5"))
    {
        addTextColumn(m_pDB, "t_faces", "md5", true, true);
    }

    SGStringList refFacesCols(getColumnNames(m_pDB, "t_reffaces"));

    if (!refFacesCols.contains("version"))
    {
        addIntegerColumn(m_pDB, "t_reffaces", "version");
    }

    pthread_mutex_unlock(&mDBLocker);
}

void AIDBEngine::getMatchedFacesId(SGList<SAISnapedFaceInfo> &faces)
{
    pthread_mutex_lock(&mDBLocker);

    if (!m_pDB)
    {
        pthread_mutex_unlock(&mDBLocker);
        return;
    }

    qint64 internalGrp = _getInternalGroupId(DLDT_Face, m_pDB);

    char *sql = sqlite3_mprintf("select id from t_faces where grpid!=%lld and md5=?1;", internalGrp);
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pDB, sql, strlen(sql), &stmt, NULL);
    sqlite3_free(sql);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pDB));
    }
    else
    {
        for (int i = 0; i < faces.size(); i++)
        {
            const SGByteArray &md5 = faces[i]->MatchedMD5;

            if (faces[i]->MatchedId >= 0 || md5.isEmpty())
            {
                continue;
            }

            sqlite3_reset(stmt);
            sqlite3_bind_text(stmt, 1, md5.constData(), md5.size(), SQLITE_STATIC);

            rc = sqlite3_step(stmt);

            if (rc == SQLITE_ROW)
            {
                faces[i]->MatchedId = sqlite3_column_int64(stmt, 0);
            }
            else
            {
                faces[i]->Similarity = -1;
            }
        }
    }

    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&mDBLocker);
}

void AIDBEngine::getSnapsFeature(const SGVector<AIFeatureID> &ftIds, SGList<SAISnapedFaceInfo> &faces)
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
        SAISnapedFaceInfo &sfc = faces[i];
        sfc->Feature = fts[i];

        rs_memcpy_s(&sfc->FtVersion, sizeof(RS_U32), fts[i]->data(), sizeof(RS_U32));
    }

    pthread_mutex_unlock(&mLogLocker);
}

void AIDBEngine::getSnapFeature(const AIFeatureID &ftId, SAISnapedFaceInfo &face)
{
    SGVector<AIFeatureID> ftIds;
    SGList<SAISnapedFaceInfo> faces;

    ftIds.append(ftId);
    faces.append(face);

    getSnapsFeature(ftIds, faces);
}

SGStringList AIDBEngine::getColumnNames(sqlite3 *pDb, const char *table)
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

bool AIDBEngine::addIntegerColumn(sqlite3 *pDb, const char *table, const char *newCol, int defaultValue)
{
    char *sql = sqlite3_mprintf("alter table %s add %s integer default %d;", table, newCol, defaultValue);
    int rc = sqlite3_exec(pDb, sql, NULL, NULL, NULL);
    sqlite3_free(sql);

    return rc == SQLITE_OK;
}

bool AIDBEngine::addTextColumn(sqlite3 *pDb, const char *table, const char *newCol, bool bCreateIndex, bool bUnique)
{
    char *sql = sqlite3_mprintf("alter table %s add %s text;", table, newCol);
    int rc = sqlite3_exec(pDb, sql, NULL, NULL, NULL);
    sqlite3_free(sql);

    if (rc == SQLITE_OK && bCreateIndex)
    {
        sql = sqlite3_mprintf("create %s index if not exists index_t_faces_%s on %s (%s);", bUnique ? "unique" : "", newCol, table, newCol);
        rc = sqlite3_exec(pDb, sql, NULL, NULL, NULL);
        sqlite3_free(sql);
    }

    return rc == SQLITE_OK;
}

bool AIDBEngine::addBlobColumn(sqlite3 *pDb, const char *table, const char *newCol)
{
    char *sql = sqlite3_mprintf("alter table %s add %s blob;", table, newCol);
    int rc = sqlite3_exec(pDb, sql, NULL, NULL, NULL);
    sqlite3_free(sql);

    return rc == SQLITE_OK;
}

void AIDBEngine::defaultGroupConfig(DLGroupConfig &cfg, DBType_E eType)
{
    if (eType == DBType_Face_E)
    {
        cfg.Similarity = 70;
    }
    else if (eType == DBType_Plate_E)
    {
        cfg.Similarity = 1;
    }

    cfg.GrpSwitch = 1;
    cfg.AlarmSwitch = 1;
    cfg.ChnSwitch = 0;
    cfg.AlarmOutEnable = 0;
    cfg.SendEmail = 0;
    cfg.UploadToFtp = 0;
    cfg.UploadToCloud = 0;
    rs_memset_s(cfg.AlarmSchedule, sizeof(cfg.AlarmSchedule), 0, sizeof(cfg.AlarmSchedule));
    rs_memset_s(cfg.AlarmOutLink, sizeof(cfg.AlarmOutLink), 0, sizeof(cfg.AlarmOutLink));
    rs_memset_s(cfg.AlarmOutTime, sizeof(cfg.AlarmOutTime), 0x5, sizeof(cfg.AlarmOutTime));

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        SET_BIT(&cfg.ChnSwitch, s32Chn);
        SET_BIT(&cfg.UploadToFtp, s32Chn);

        cfg.AlarmSchedule[s32Chn][0]._enable = 1;
        cfg.AlarmSchedule[s32Chn][0]._start_time = 0;
        cfg.AlarmSchedule[s32Chn][0]._end_time = 24 * 60;
        for (int j = 0; j <= 7; j++)
        {
            SET_BIT_UNINT(&cfg.AlarmSchedule[s32Chn][0]._weekday, j);
        }
    }
}

void AIDBEngine::notifyChangesLater(DBType_E eType)
{
    if (eType == DBType_Face_E)
    {
        mFaceNotifier->start();
    }
    else if (eType == DBType_Plate_E)
    {
        mPlateNotifier->start();
    }
}

void AIDBEngine::notifyChanges(DBType_E eType)
{
    if (eType == DBType_Face_E)
    {
        FaceAlarmManager::reloadGroupInfo();
        checkHistoryFaces();
    }
    else if (eType == DBType_Plate_E)
    {
        PlateAlarmManager::reloadGroupInfo();
    }
}

bool AIDBEngine::faceReachMax()
{
    char *sql_1 = sqlite3_mprintf("select count(*) from t_faces;");
    unsigned int fCnt = counting(sql_1, strlen(sql_1), false);

    sqlite3_free(sql_1);

    if (fCnt >= 0)
    {
        return (fCnt >= mMaxGrpFacesNum);
    }

    return false;
}

int AIDBEngine::groupCount(int grpType, bool bWithLock)
{
    char sql[70];
    rs_memset_s(sql, sizeof(sql), 0, sizeof(sql));
    rs_sprintf_s(sql, sizeof(sql), "select count(*) from t_params where type=%d;", grpType);
    return counting(sql, strlen(sql), bWithLock);
}

SGString AIDBEngine::tempDBPathOf(const char *fName)
{
    SGString path(pathOf(mFaceDbPath.c_str()));
    path += fName;
    path += ".tempdb";

    return path;
}

SGString AIDBEngine::pathOf(const char *fName)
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

std::string AIDBEngine::getRawDiskNode(const std::string &mntPath)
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

int AIDBEngine::exec(const char *sql, bool bLog, int (*callback)(void *, int, char **, char **), void *parm)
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

qint64 AIDBEngine::counting(const char *sql, int length, bool bWithLock)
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

qint64 AIDBEngine::_getValue(const char *sql, int length, sqlite3 *pDb, bool bInt64, int *pRet)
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

RS_S64 AIDBEngine::_getInternalGroupId(int detectType, sqlite3 *pDb)
{
    char *sql = sqlite3_mprintf("select id from t_params where type=%d and policy=%d;", detectType, DLDP_Internal);
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(pDb, sql, strlen(sql), &stmt, NULL);
    sqlite3_free(sql);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(pDb));
    }

    RS_S64 id = -1;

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

        id = sqlite3_column_int(stmt, 0);

        if (id >= 0)
        {
            break;
        }
    }

    sqlite3_finalize(stmt);

    return id;
}

SGVector<RS_S64> AIDBEngine::_getValues(const char *sql, int length, sqlite3 *pDb, bool bInt64, int *pRet)
{
    SGVector<RS_S64> vals;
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

void AIDBEngine::beginTransaction(sqlite3 *pDb)
{
    sqlite3_exec(pDb, "begin;", NULL, NULL, NULL);
}

void AIDBEngine::commitTransaction(sqlite3 *pDb)
{
    sqlite3_exec(pDb, "commit;", NULL, NULL, NULL);
}

SGByteArray AIDBEngine::columnText(sqlite3_stmt *stmt, int column) const
{
    SGByteArray rss;
    const unsigned char *cs = sqlite3_column_text(stmt, column);

    if (cs)
    {
        rss.fromRawBytes((char *)cs);
    }

    return rss;
}

SGString AIDBEngine::faceSearchCond(const FaceInfo &c, int start, int count, bool desc, bool onlyId)
{
    SGString sql("select %1 from t_faces where name like '%%2%'");
    sql = sql.arg(start < 0 ? "count(*)" : (onlyId ? "id" : "*")).arg(c.Name.constData());

    if (c.GrpId >= 0)
    {
        sql += SGString(" and grpid=%1").arg(c.GrpId);
    }

    if (c.Sex < HST_All)
    {
        sql += SGString(" and sex=%1").arg(c.Sex);
    }

    if (c.Age != 0xff)
    {
        sql += SGString(" and age=%1").arg(c.Age);
    }

    if (c.Country.size())
    {
        sql += SGString(" and country like '%%1%'").arg(c.Country.constData());
    }

    if (c.Nation.size())
    {
        sql += SGString(" and nation like '%%1%'").arg(c.Nation.constData());
    }

    if (c.NativePos.size())
    {
        sql += SGString(" and native like '%%1%'").arg(c.NativePos.constData());
    }

    if (c.IdCode.size())
    {
        sql += SGString(" and idcode like '%%1%'").arg(c.IdCode.constData());
    }

    if (c.Occupaiton.size())
    {
        sql += SGString(" and occupation like '%%1%'").arg(c.Occupaiton.constData());
    }

    if (c.Phone.size())
    {
        sql += SGString(" and phone like '%%1%'").arg(c.Phone.constData());
    }

    if (c.Email.size())
    {
        sql += SGString(" and email like '%%1%'").arg(c.Email.constData());
    }

    if (c.Domicile.size())
    {
        sql += SGString(" and domicile like '%%1%'").arg(c.Domicile.constData());
    }

    if (c.Remark.size())
    {
        sql += SGString(" and remark like '%%1%'").arg(c.Remark.constData());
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

SGVector<int> AIDBEngine::addPlateGroups(DLGroupConfig *pGrp, int grpCnt, bool bNotify)
{
    SGVector<int> results(grpCnt, AORT_SUCCESS);

    pthread_mutex_lock(&mPlateDBLocker);

    if (!m_pPlateDB)
    {
        pthread_mutex_unlock(&mPlateDBLocker);
        CDEBUG(DBG_COLOR_RED, "No database!");
        results.fill(AORT_NO_DB, results.size());
        return results;
    }

    if (plateGroupCount(false) >= MAX_PLATE_GROUP_NUM)
    {
        pthread_mutex_unlock(&mPlateDBLocker);
        CDEBUG(DBG_COLOR_RED, "Over the limit!");
        results.fill(AORT_OVER_MAX_COUNT, results.size());
        return results;
    }

    beginTransaction(m_pPlateDB);

    const char *sql = "insert or replace into t_params (grpname, policy, type, similarity, candel, "
                      "grpenabled, alarmenabled, chnpolicy, alarmoutenable, alarmoutlink, latchtime, "
                      "email, ftp, cloud, alarmschedule) values (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9, "
                      "?10, ?11, ?12, ?13, ?14, ?15);";

    int successCnt = 0;
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pPlateDB, sql, strlen(sql), &stmt, NULL);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s!", sqlite3_errmsg(m_pPlateDB));
        results.fill(AORT_DB_EXEC_FAILED, results.size());
    }
    else
    {
        for (int i = 0; i < grpCnt; i++)
        {
            DLGroupConfig &cfg = pGrp[i];
            defaultGroupConfig(cfg, DBType_Plate_E);
            cfg.DetectType = DLDT_Plate;

            sqlite3_reset(stmt);
            sqlite3_bind_text(stmt, 1, cfg.Name, -1, SQLITE_STATIC);
            sqlite3_bind_int(stmt, 2, cfg.Policy);
            sqlite3_bind_int(stmt, 3, cfg.DetectType);
            sqlite3_bind_int(stmt, 4, cfg.Similarity);
            sqlite3_bind_int(stmt, 5, cfg.bCanDel);     
            sqlite3_bind_int(stmt, 6, cfg.GrpSwitch);
            sqlite3_bind_int(stmt, 7, cfg.AlarmSwitch);
            sqlite3_bind_int(stmt, 8, cfg.ChnSwitch);
            sqlite3_bind_int(stmt, 9, cfg.AlarmOutEnable);
            sqlite3_bind_blob(stmt, 10, cfg.AlarmOutLink, sizeof(cfg.AlarmOutLink), SQLITE_STATIC);
            sqlite3_bind_blob(stmt, 11, cfg.AlarmOutTime, sizeof(cfg.AlarmOutTime), SQLITE_STATIC);
            sqlite3_bind_int(stmt, 12, cfg.SendEmail);
            sqlite3_bind_int(stmt, 13, cfg.UploadToFtp);
            sqlite3_bind_int(stmt, 14, cfg.UploadToCloud);
            sqlite3_bind_blob(stmt, 15, cfg.AlarmSchedule, sizeof(cfg.AlarmSchedule), SQLITE_STATIC);

            rc = sqlite3_step(stmt);
            if (rc == SQLITE_ERROR)
            {
                results[i] = AORT_DB_EXEC_FAILED;
                CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s!", sqlite3_errmsg(m_pPlateDB));
            }
            else
            {
                cfg.Id = sqlite3_last_insert_rowid(m_pPlateDB);
                successCnt++;
                for (int ch = 0; ch < MAX_CHN_NUM; ch++)
                {
                    setLPRAlarmScheduleToParam(ch, cfg.Id, cfg.AlarmSchedule[ch]);
                }
            }
        }
    }

    sqlite3_finalize(stmt);
    commitTransaction(m_pPlateDB);
    pthread_mutex_unlock(&mPlateDBLocker);

    if (successCnt > 0 && bNotify)
    {
        notifyChangesLater(DBType_Plate_E);
    }

    return results;
}

SGVector<int> AIDBEngine::modifyPlateGroups(DLGroupConfig *pGrp, int grpCnt, bool bNotify)
{
    SGVector<int> results(grpCnt, AORT_SUCCESS);

    pthread_mutex_lock(&mPlateDBLocker);

    if (!m_pPlateDB)
    {
        pthread_mutex_unlock(&mPlateDBLocker);
        CDEBUG(DBG_COLOR_RED, "No database!");
        results.fill(AORT_NO_DB, results.size());
        return results;
    }

    beginTransaction(m_pPlateDB);

    const char *sql = "update t_params set grpname=?2, policy=?3, type=?4, similarity=?5, candel=?6, "
                      "grpenabled=?7, alarmenabled=?8, chnpolicy=?9, alarmoutenable=?10, alarmoutlink=?11, "
                      "latchtime=?12, email=?13, ftp=?14, cloud=?15, alarmschedule=?16 where id=?1;";

    int successCnt = 0;
    sqlite3_stmt *stmt = NULL;

    int rc = sqlite3_prepare_v2(m_pPlateDB, sql, strlen(sql), &stmt, NULL);
    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s!", sqlite3_errmsg(m_pPlateDB));
        results.fill(AORT_DB_EXEC_FAILED, results.size());
    }
    else
    {
        for (int i = 0; i < grpCnt; i++)
        {
            DLGroupConfig &cfg = pGrp[i];

            sqlite3_reset(stmt);
            sqlite3_bind_int(stmt, 1, cfg.Id);
            sqlite3_bind_text(stmt, 2, cfg.Name, -1, SQLITE_STATIC);
            sqlite3_bind_int(stmt, 3, cfg.Policy);
            sqlite3_bind_int(stmt, 4, cfg.DetectType);
            sqlite3_bind_int(stmt, 5, cfg.Similarity);
            sqlite3_bind_int(stmt, 6, cfg.bCanDel);
            sqlite3_bind_int(stmt, 7, cfg.GrpSwitch);
            sqlite3_bind_int(stmt, 8, cfg.AlarmSwitch);
            sqlite3_bind_int(stmt, 9, cfg.ChnSwitch);
            sqlite3_bind_int(stmt, 10, cfg.AlarmOutEnable);
            sqlite3_bind_blob(stmt, 11, cfg.AlarmOutLink, sizeof(cfg.AlarmOutLink), SQLITE_STATIC);
            sqlite3_bind_blob(stmt, 12, cfg.AlarmOutTime, sizeof(cfg.AlarmOutTime), SQLITE_STATIC);
            sqlite3_bind_int(stmt, 13, cfg.SendEmail);
            sqlite3_bind_int(stmt, 14, cfg.UploadToFtp);
            sqlite3_bind_int(stmt, 15, cfg.UploadToCloud);
            sqlite3_bind_blob(stmt, 16, cfg.AlarmSchedule, sizeof(cfg.AlarmSchedule), SQLITE_STATIC);

            rc = sqlite3_step(stmt);
            if (rc == SQLITE_ERROR)
            {
                results[i] = AORT_DB_EXEC_FAILED;
                CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pPlateDB));
            }
            else
            {
                successCnt++;
                for (int ch = 0; ch < MAX_CHN_NUM; ch++)
                {
                    setLPRAlarmScheduleToParam(ch, cfg.Id, cfg.AlarmSchedule[ch]);
                }
            }
        }
    }

    sqlite3_finalize(stmt);

    commitTransaction(m_pPlateDB);

    pthread_mutex_unlock(&mPlateDBLocker);

    if (successCnt > 0 && bNotify)
    {
        notifyChangesLater(DBType_Plate_E);
    }

    return results;
}

SGVector<int> AIDBEngine::deletePlateGroups(RS_U32 *pGrpId, int grpCnt, bool bNotify)
{
    SGVector<int> results(grpCnt, AORT_SUCCESS);

    pthread_mutex_lock(&mPlateDBLocker);

    if (!m_pPlateDB)
    {
        pthread_mutex_unlock(&mPlateDBLocker);
        CDEBUG(DBG_COLOR_RED, "No database!");
        results.fill(AORT_NO_DB, results.size());
        return results;
    }

    beginTransaction(m_pPlateDB);

    const char *sql = "delete from t_params where id=?1 and candel=1;";
    int successCnt = 0;
    sqlite3_stmt *stmt = NULL;

    int rc = sqlite3_prepare_v2(m_pPlateDB, sql, strlen(sql), &stmt, NULL);
    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pPlateDB));
        results.fill(AORT_DB_EXEC_FAILED, results.size());
    }
    else
    {
        for (int i = 0; i < grpCnt; i++)
        {
            sqlite3_reset(stmt);
            sqlite3_bind_int(stmt, 1, pGrpId[i]);

            rc = sqlite3_step(stmt);
            if (rc == SQLITE_ERROR)
            {
                results[i] = AORT_DB_EXEC_FAILED;
                CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pPlateDB));
            }
            else
            {
                successCnt++;
                const ScheduleGroupData_t Schedule[8]{};
                for (int ch = 0; ch < MAX_CHN_NUM; ch++)
                {
                    setLPRAlarmScheduleToParam(ch, pGrpId[i], Schedule);
                }
            }
        }
    }

    sqlite3_finalize(stmt);

    commitTransaction(m_pPlateDB);

    pthread_mutex_unlock(&mPlateDBLocker);

    if (successCnt > 0 && bNotify)
    {
        notifyChangesLater(DBType_Plate_E);
    }

    return results;
}

SGVector<int> AIDBEngine::addPlates(const SGList<PlateInfo> &plates, bool bNotify)
{
    SGVector<int> results(plates.size(), AORT_SUCCESS);

    pthread_mutex_lock(&mPlateDBLocker);

    if (!m_pPlateDB)
    {
        pthread_mutex_unlock(&mPlateDBLocker);
        CDEBUG(DBG_COLOR_RED, "No database!");
        results.fill(AORT_NO_DB, results.size());
        return results;
    }

    int totalPlateCnt = 0;

    if (plateReachMax(-1, false, totalPlateCnt))
    {
        pthread_mutex_unlock(&mPlateDBLocker);
        CDEBUG(DBG_COLOR_RED, "Over the limit");
        results.fill(AORT_OVER_MAX_COUNT, results.size());
        return results;
    }

    SGMap<int64_t, uint32_t> grpPlatesCnt;

    for (int i = 0; i < plates.size(); i++)
    {
        int platesCnt = grpPlatesCnt.value(plates[i].GrpId, 0xffffffff);

        if (uint32_t(platesCnt) == 0xffffffff)
        {
            if (plateReachMax(plates[i].GrpId, false, platesCnt))
            {
                results[i] = AORT_GRP_PLATE_OVER_MAX;
            }

            grpPlatesCnt[plates[i].GrpId] = platesCnt;
        }
        else
        {
            if (platesCnt >= MAX_PLATE_GROUP_COUNT)
            {
                results[i] = AORT_GRP_PLATE_OVER_MAX;
            }
        }
    }

    beginTransaction(m_pPlateDB);

    const char *sql = "insert or replace into t_plates (id, grpid, platecolor, carbrand, cartype, "
                      "owner, sex, idcode, occupation, phone, domicile, remark, policy, audio, "
                      "audiochn, audiotm) values (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9, ?10, ?11, "
                      "?12, ?13, ?14, ?15, ?16);";

    bool bTotalOverMax = false, bGrpOverMax = false;
    int successCnt = 0;
    sqlite3_stmt *stmt = NULL;

    int rc = sqlite3_prepare_v2(m_pPlateDB, sql, strlen(sql), &stmt, NULL);
    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pPlateDB));
        results.fill(AORT_DB_EXEC_FAILED, results.size());
    }
    else
    {
        int i = 0;

        for (; i < plates.size(); i++)
        {
            if (results[i] == AORT_GRP_PLATE_OVER_MAX)
            {
                continue;
            }

            const PlateInfo &plate = plates[i];
            if(plate.Id.isEmpty())
            {
                results[i] = AORT_INVALID_PARAM;
                continue;
            }

            sqlite3_reset(stmt);
            sqlite3_bind_text(stmt, 1, plate.Id.constData(), -1, SQLITE_STATIC);
            sqlite3_bind_int(stmt, 2, plate.GrpId);
            sqlite3_bind_int(stmt, 3, plate.PlateColor);
            sqlite3_bind_text(stmt, 4, plate.CarBrand.constData(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 5, plate.CarType.constData(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 6, plate.Owner.constData(), -1, SQLITE_STATIC);
            sqlite3_bind_int(stmt, 7, plate.Sex);
            sqlite3_bind_text(stmt, 8, plate.IdCode.constData(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 9, plate.Occupation.constData(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 10, plate.Phone.constData(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 11, plate.Domicile.constData(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 12, plate.Remark.constData(), -1, SQLITE_STATIC);
            sqlite3_bind_blob(stmt, 13, plate.EnableChnAlarm.constData(), plate.EnableChnAlarm.size(), SQLITE_STATIC);
            sqlite3_bind_blob(stmt, 14, plate.AudioFiles.constData(), plate.AudioFiles.size(), SQLITE_STATIC);
            sqlite3_bind_blob(stmt, 15, plate.AudioChns.constData(), plate.AudioChns.size(), SQLITE_STATIC);
            sqlite3_bind_blob(stmt, 16, plate.AudioSchedule.constData(), plate.AudioSchedule.size(), SQLITE_STATIC);

            rc = sqlite3_step(stmt);
            if (rc != SQLITE_DONE)
            {
                CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pPlateDB));

                if (rc == SQLITE_CONSTRAINT)
                {
                    results[i] = AORT_MORE_FILE_EXIST;
                }
                else
                {
                    results[i] = AORT_DB_EXEC_FAILED;
                }
            }
            else
            {
                successCnt++;
                totalPlateCnt++;

                if (totalPlateCnt >= MAX_PLATE_TOTAL)
                {
                    bTotalOverMax = true;
                    i++;
                    break;
                }

                int grpPlateCnt = ++grpPlatesCnt[plate.GrpId];

                if (grpPlateCnt >= MAX_PLATE_GROUP_COUNT)
                {
                    bGrpOverMax = true;
                    i++;
                    break;
                }
            }
        }

        for (; i < plates.size(); i++)
        {
            if (bTotalOverMax)
            {
                results[i] = AORT_OVER_MAX_COUNT;
            }
            else if (bGrpOverMax)
            {
                results[i] = AORT_GRP_PLATE_OVER_MAX;
            }
            else
            {
                results[i] = AORT_DB_EXEC_FAILED;
            }
        }
    }

    sqlite3_finalize(stmt);

    commitTransaction(m_pPlateDB);

    pthread_mutex_unlock(&mPlateDBLocker);

    if (successCnt > 0 && bNotify)
    {
        notifyChangesLater(DBType_Plate_E);
    }

    return results;
}

SGVector<int> AIDBEngine::modifyPlates(const SGList<PlateInfo> &plates, bool bNotify)
{
    SGVector<int> results(plates.size(), AORT_SUCCESS);

    pthread_mutex_lock(&mPlateDBLocker);

    if (!m_pPlateDB)
    {
        pthread_mutex_unlock(&mPlateDBLocker);
        CDEBUG(DBG_COLOR_RED, "No database!");
        results.fill(AORT_NO_DB, results.size());
        return results;
    }

    beginTransaction(m_pPlateDB);

    const char *sql = "update t_plates set grpid=?2, platecolor=?3, carbrand=?4, cartype=?5, "
                      "owner=?6, sex=?7, idcode=?8, occupation=?9, phone=?10, domicile=?11, "
                      "remark=?12, policy=?13, audio=?14, audiochn=?15, audiotm=?16 where id=?1;";

    int successCnt = 0;
    sqlite3_stmt *stmt = NULL;

    int rc = sqlite3_prepare_v2(m_pPlateDB, sql, strlen(sql), &stmt, NULL);
    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pPlateDB));
        results.fill(AORT_DB_EXEC_FAILED, results.size());
    }
    else
    {
        for (int i = 0; i < plates.size(); i++)
        {
            const PlateInfo &plate = plates[i];
            sqlite3_reset(stmt);
            sqlite3_bind_text(stmt, 1, plate.Id.constData(), -1, SQLITE_STATIC);
            sqlite3_bind_int(stmt, 2, plate.GrpId);
            sqlite3_bind_int(stmt, 3, plate.PlateColor);
            sqlite3_bind_text(stmt, 4, plate.CarBrand.constData(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 5, plate.CarType.constData(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 6, plate.Owner.constData(), -1, SQLITE_STATIC);
            sqlite3_bind_int(stmt, 7, plate.Sex);
            sqlite3_bind_text(stmt, 8, plate.IdCode.constData(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 9, plate.Occupation.constData(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 10, plate.Phone.constData(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 11, plate.Domicile.constData(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 12, plate.Remark.constData(), -1, SQLITE_STATIC);
            sqlite3_bind_blob(stmt, 13, plate.EnableChnAlarm.constData(), plate.EnableChnAlarm.size(), SQLITE_STATIC);
            sqlite3_bind_blob(stmt, 14, plate.AudioFiles.constData(), plate.AudioFiles.size(), SQLITE_STATIC);
            sqlite3_bind_blob(stmt, 15, plate.AudioChns.constData(), plate.AudioChns.size(), SQLITE_STATIC);
            sqlite3_bind_blob(stmt, 16, plate.AudioSchedule.constData(), plate.AudioSchedule.size(), SQLITE_STATIC);

            rc = sqlite3_step(stmt);
            if (rc != SQLITE_DONE)
            {
                CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pPlateDB));

                if (rc == SQLITE_CONSTRAINT)
                {
                    results[i] = AORT_MORE_FILE_EXIST;
                }
                else
                {
                    results[i] = AORT_DB_EXEC_FAILED;
                }
            }
            else
            {
                successCnt++;
            }
        }
    }

    sqlite3_finalize(stmt);

    commitTransaction(m_pPlateDB);

    pthread_mutex_unlock(&mPlateDBLocker);

    if (successCnt > 0 && bNotify)
    {
        notifyChangesLater(DBType_Plate_E);
    }

    return results;
}

SGVector<int> AIDBEngine::changePlatesGroup(const SGVector<SGByteArray> &platesId, RS_U32 grpId, bool bNotify)
{
    SGVector<int> results(platesId.size(), AORT_SUCCESS);

    pthread_mutex_lock(&mPlateDBLocker);

    if (!m_pPlateDB)
    {
        pthread_mutex_unlock(&mPlateDBLocker);
        CDEBUG(DBG_COLOR_RED, "No database!");
        results.fill(AORT_NO_DB, results.size());
        return results;
    }

    beginTransaction(m_pPlateDB);

    const char *sql = "update t_plates set grpid=?2 where id=?1;";

    int successCnt = 0;
    sqlite3_stmt *stmt = NULL;

    int rc = sqlite3_prepare_v2(m_pPlateDB, sql, strlen(sql), &stmt, NULL);
    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pPlateDB));
        results.fill(AORT_DB_EXEC_FAILED, results.size());
    }
    else
    {
        for (int i = 0; i < platesId.size(); i++)
        {
            const SGByteArray &pid = platesId[i];
            sqlite3_reset(stmt);
            sqlite3_bind_text(stmt, 1, pid.constData(), -1, SQLITE_STATIC);
            sqlite3_bind_int(stmt, 2, grpId);

            rc = sqlite3_step(stmt);
            if (rc != SQLITE_DONE)
            {
                CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pPlateDB));

                if (rc == SQLITE_CONSTRAINT)
                {
                    results[i] = AORT_MORE_FILE_EXIST;
                }
                else
                {
                    results[i] = AORT_DB_EXEC_FAILED;
                }
            }
            else
            {
                successCnt++;
            }
        }
    }

    sqlite3_finalize(stmt);

    commitTransaction(m_pPlateDB);

    pthread_mutex_unlock(&mPlateDBLocker);

    if (successCnt > 0 && bNotify)
    {
        notifyChangesLater(DBType_Plate_E);
    }

    return results;
}

SGVector<int> AIDBEngine::deletePlates(const SGList<PlateInfo> &plates, bool bNotify)
{
    SGVector<int> results(plates.size(), AORT_SUCCESS);

    pthread_mutex_lock(&mPlateDBLocker);

    if (!m_pPlateDB)
    {
        pthread_mutex_unlock(&mPlateDBLocker);
        CDEBUG(DBG_COLOR_RED, "No database!");
        results.fill(AORT_NO_DB, results.size());
        return results;
    }

    beginTransaction(m_pPlateDB);

    const char *sql = "delete from t_plates where id=?1;";

    int successCnt = 0;
    sqlite3_stmt *stmt = NULL;

    int rc = sqlite3_prepare_v2(m_pPlateDB, sql, strlen(sql), &stmt, NULL);
    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pPlateDB));
        results.fill(AORT_DB_EXEC_FAILED, results.size());
    }
    else
    {
        for (int i = 0; i < plates.size(); i++)
        {
            const PlateInfo &plt = plates[i];
            sqlite3_reset(stmt);
            sqlite3_bind_text(stmt, 1, plt.Id.constData(), -1, SQLITE_STATIC);

            rc = sqlite3_step(stmt);
            if (rc != SQLITE_DONE)
            {
                CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pPlateDB));

                if (rc == SQLITE_CONSTRAINT)
                {
                    results[i] = AORT_MORE_FILE_EXIST;
                }
                else
                {
                    results[i] = AORT_DB_EXEC_FAILED;
                }
            }
            else
            {
                successCnt++;
            }
        }
    }

    sqlite3_finalize(stmt);

    commitTransaction(m_pPlateDB);

    pthread_mutex_unlock(&mPlateDBLocker);

    if (successCnt > 0 && bNotify)
    {
        notifyChangesLater(DBType_Plate_E);
    }

    return results;
}

SGVector<SharedDLGroup> AIDBEngine::getPlateGroupConfigs(bool bDefault)
{
    SGVector<SharedDLGroup> configs;

    pthread_mutex_lock(&mPlateDBLocker);

    if (!m_pPlateDB)
    {
        pthread_mutex_unlock(&mPlateDBLocker);
        return configs;
    }

    const char *sql = "select * from t_params;";
    sqlite3_stmt *stmt = NULL;

    int rc = sqlite3_prepare_v2(m_pPlateDB, sql, strlen(sql), &stmt, NULL);
    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pPlateDB));
    }

    while (1)
    {
        rc = sqlite3_step(stmt);

        if (rc != SQLITE_ROW)
        {
            if (rc == SQLITE_ERROR)
            {
                CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pPlateDB));
            }

            break;
        }

        SharedDLGroup cfg(std::make_shared<DLGroupConfig>());
        rs_memset_s(cfg.get(), sizeof(DLGroupConfig), 0, sizeof(DLGroupConfig));

        cfg->Id = sqlite3_column_int(stmt, 0);
        const uchar *cs = sqlite3_column_text(stmt, 1);
        if (cs)
        {
            rs_strncpy_s(cfg->Name, sizeof(cfg->Name), (char *)cs, sizeof(cfg->Name));
        }
        cfg->Policy = sqlite3_column_int(stmt, 2);
        cfg->DetectType = sqlite3_column_int(stmt, 3);
        cfg->bCanDel = sqlite3_column_int(stmt, 5);

        if (bDefault)
        {
            defaultGroupConfig(*cfg, DBType_Plate_E);
        }
        else
        {
            cfg->Similarity = sqlite3_column_int(stmt, 4);
            cfg->GrpSwitch = sqlite3_column_int(stmt, 6);
            cfg->AlarmSwitch = sqlite3_column_int(stmt, 7);
            cfg->ChnSwitch = sqlite3_column_int(stmt, 8);
            cfg->AlarmOutEnable = sqlite3_column_int(stmt, 9);
            readBlob(stmt, 10, cfg->AlarmOutLink, sizeof(cfg->AlarmOutLink));
            readBlob(stmt, 11, cfg->AlarmOutTime, sizeof(cfg->AlarmOutLink));
            cfg->SendEmail = sqlite3_column_int(stmt, 12);
            cfg->UploadToFtp = sqlite3_column_int(stmt, 13);
            cfg->UploadToCloud = sqlite3_column_int(stmt, 14);
            readBlob(stmt, 15, cfg->AlarmSchedule, sizeof(cfg->AlarmSchedule));
        }

        configs.append(cfg);
    }

    sqlite3_finalize(stmt);
    pthread_mutex_unlock(&mPlateDBLocker);
    return configs;
}

int AIDBEngine::getDBPlateCount(const PlateInfo &cond)
{
    pthread_mutex_lock(&mPlateDBLocker);

    if (!m_pPlateDB)
    {
        pthread_mutex_unlock(&mPlateDBLocker);
        return AORT_NO_DB;
    }

    SGByteArray cSql(plateSearchCond(cond).toUtf8());
    qint64 result = _getValue(cSql.constData(), cSql.size(), m_pPlateDB, false);

    pthread_mutex_unlock(&mPlateDBLocker);

    return result;
}

SGVector<SGByteArray> AIDBEngine::getDBPlatesId(const PlateInfo &cond)
{
    SGVector<SGByteArray> ids;

    pthread_mutex_lock(&mPlateDBLocker);

    if (!m_pPlateDB)
    {
        pthread_mutex_unlock(&mPlateDBLocker);
        return ids;
    }

    SGByteArray cSql(plateSearchCond(cond, 0, -1, false, true).toUtf8());
    sqlite3_stmt *stmt = NULL;

    int rc = sqlite3_prepare_v2(m_pPlateDB, cSql.constData(), cSql.size(), &stmt, NULL);
    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pPlateDB));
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
                    CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pPlateDB));
                }

                break;
            }

            ids.append(columnText(stmt, 0));
        }
    }

    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&mPlateDBLocker);

    return ids;
}

SGVector<SGByteArray> AIDBEngine::getDBPlatesId(const SGVector<RS_U32> &grpsId)
{
    SGVector<SGByteArray> ids;

    pthread_mutex_lock(&mPlateDBLocker);

    if (!m_pPlateDB)
    {
        pthread_mutex_unlock(&mPlateDBLocker);
        return ids;
    }

    const char *sql = "select id from t_plates where grpid=?1;";
    sqlite3_stmt *stmt = NULL;

    int rc = sqlite3_prepare_v2(m_pPlateDB, sql, strlen(sql), &stmt, NULL);
    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pPlateDB));
    }
    else
    {
        for (int i = 0; i < grpsId.size(); i++)
        {
            sqlite3_reset(stmt);
            sqlite3_bind_int64(stmt, 1, grpsId[i]);

            while (1)
            {
                rc = sqlite3_step(stmt);

                if (rc != SQLITE_ROW)
                {
                    if (rc == SQLITE_ERROR)
                    {
                        CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pPlateDB));
                    }

                    break;
                }

                ids.append(columnText(stmt, 0));
            }
        }
    }

    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&mPlateDBLocker);

    return ids;
}

SGList<PlateInfo> AIDBEngine::getDBPlates(const SGVector<SGByteArray> &ids, int start, int count)
{
    SGList<PlateInfo> plates;

    pthread_mutex_lock(&mPlateDBLocker);

    if (!m_pPlateDB)
    {
        pthread_mutex_unlock(&mPlateDBLocker);
        return plates;
    }

    int end = start + count;
    end = end < ids.size() ? end : ids.size();

    const char *sql = "select * from t_plates where id=?1;";
    sqlite3_stmt *stmt = NULL;

    int rc = sqlite3_prepare_v2(m_pPlateDB, sql, strlen(sql), &stmt, NULL);
    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pPlateDB));
    }
    else
    {
        for (int i = start; i < end; i++)
        {
            sqlite3_reset(stmt);
            sqlite3_bind_text(stmt, 1, ids[i].constData(), ids[i].size(), SQLITE_STATIC);

            rc = sqlite3_step(stmt);
            if (rc == SQLITE_ROW)
            {
                PlateInfo info;

                info.Id = ids[i];
                info.GrpId = sqlite3_column_int(stmt, 1);
                info.PlateColor = sqlite3_column_int(stmt, 2);
                info.CarBrand = columnText(stmt, 3);
                info.CarType = columnText(stmt, 4);
                info.Owner = columnText(stmt, 5);
                info.Sex = sqlite3_column_int(stmt, 6);
                info.IdCode = columnText(stmt, 7);
                info.Occupation = columnText(stmt, 8);
                info.Phone = columnText(stmt, 9);
                info.Domicile = columnText(stmt, 10);
                info.Remark = columnText(stmt, 11);
                readBlob(stmt, 12, info.EnableChnAlarm);
                readBlob(stmt, 13, info.AudioFiles);
                readBlob(stmt, 14, info.AudioChns);
                readBlob(stmt, 15, info.AudioSchedule);

                plates.append(info);
            }
        }
    }

    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&mPlateDBLocker);

    return plates;
}

bool AIDBEngine::getPlateInfo(const SGByteArray &id, PlateInfo &plate)
{
    pthread_mutex_lock(&mPlateDBLocker);

    if (!m_pPlateDB)
    {
        pthread_mutex_unlock(&mPlateDBLocker);
        return false;
    }

    char *sql = sqlite3_mprintf("select * from t_plates where id=%Q;", id.constData());
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(m_pPlateDB, sql, strlen(sql), &stmt, NULL);
    sqlite3_free(sql);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_prepare_v2() error: %s", sqlite3_errmsg(m_pPlateDB));
    }

    rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW)
    {
        plate.Id = columnText(stmt, 0);
        plate.GrpId = sqlite3_column_int(stmt, 1);
        plate.PlateColor = sqlite3_column_int(stmt, 2);
        plate.CarBrand = columnText(stmt, 3);
        plate.CarType = columnText(stmt, 4);
        plate.Owner = columnText(stmt, 5);
        plate.Sex = sqlite3_column_int(stmt, 6);
        plate.IdCode = columnText(stmt, 7);
        plate.Occupation = columnText(stmt, 8);
        plate.Phone = columnText(stmt, 9);
        plate.Domicile = columnText(stmt, 10);
        plate.Remark = columnText(stmt, 11);
        readBlob(stmt, 12, plate.EnableChnAlarm);
        readBlob(stmt, 13, plate.AudioFiles);
        readBlob(stmt, 14, plate.AudioChns);
        readBlob(stmt, 15, plate.AudioSchedule);
    }
    else
    {
        if (rc == SQLITE_ERROR)
        {
            CDEBUG(DBG_COLOR_RED, "sqlite3_step() error: %s", sqlite3_errmsg(m_pPlateDB));
        }
    }

    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&mPlateDBLocker);

    return rc == SQLITE_ROW;
}

bool AIDBEngine::getSnapedPlatesId(const SGVector<AIDiskId_t> &ids, int start, int count, SGStringList &platesId)
{
    pthread_mutex_lock(&mLogLocker);

    if (mLogDbState != DBS_Running)
    {
        pthread_mutex_unlock(&mLogLocker);
        return false;
    }

    if (start >= (int)ids.size() || count < 1)
    {
        pthread_mutex_unlock(&mLogLocker);
        return false;
    }

    int end = start + count;
    end = sgMin(ids.size(), end);

    std::vector<rfs::DiskId> diskIds(end - start);
    size_t bytes = diskIds.size() * sizeof(rfs::DiskId);
    rs_memcpy_s(diskIds.data(), bytes, ids.data() + start, bytes);

    rfs::DataFeatGet get;
    rfs::rfsVsv sfts;
    get.getPicShortFeat(diskIds, sfts);

    bool bOk = false;

    if (diskIds.size() == sfts.size())
    {
        bOk = true;

        for (size_t i = 0; i < sfts.size(); i++)
        {
            const std::shared_ptr<std::vector<char>> &ft = sfts[i];

            if (ft)
            {
                platesId.append(SGString(ft->data(), ft->size()));
            }
            else
            {
                platesId.append(SGString());
            }
        }
    }

    pthread_mutex_unlock(&mLogLocker);

    return bOk;
}

void AIDBEngine::closePlateDB(bool bWithLocker)
{
    if (bWithLocker)
    {
        pthread_mutex_lock(&mPlateDBLocker);
    }

    if (m_pPlateDB)
    {
        while (int rc = sqlite3_close(m_pPlateDB) != SQLITE_OK)
        {
            sleep(1);
            CDEBUG(DBG_COLOR_RED, "sqlite3_close() failed (%d) !!!\n", rc);
        }

        m_pPlateDB = NULL;
    }

    if (bWithLocker)
    {
        pthread_mutex_unlock(&mPlateDBLocker);
    }
}

void AIDBEngine::validatePlateDefaultGroup()
{
    SGVector<SharedDLGroup> grps(getPlateGroupConfigs(false));
    bool bPlateAllowOk = false, bPlateDenyOk = false, bPlateUnknownOk = false;

    for (int i = 0; i < grps.size(); i++)
    {
        if (grps[i]->bCanDel)
        {
            continue;
        }

        if (grps[i]->Policy == DLDP_Allow)
        {
            bPlateAllowOk = true;
        }
        else if (grps[i]->Policy == DLDP_Deny)
        {
            bPlateDenyOk = true;
        }
        else if (grps[i]->Policy == DLDP_Unknown)
        {
            bPlateUnknownOk = true;
        }
    }

    DLGroupConfig cfg{};

    if (!bPlateAllowOk)
    {
        rs_strcpy_s(cfg.Name, sizeof(cfg.Name), "Allow List");
        cfg.Policy = DLDP_Allow;
        addPlateGroups(&cfg, 1);
    }

    if (!bPlateDenyOk)
    {
        rs_strcpy_s(cfg.Name, sizeof(cfg.Name), "Block List");
        cfg.Policy = DLDP_Deny;
        addPlateGroups(&cfg, 1);
    }

    if (!bPlateUnknownOk)
    {
        rs_strcpy_s(cfg.Name, sizeof(cfg.Name), "Unkown");
        cfg.Policy = DLDP_Unknown;
        addPlateGroups(&cfg, 1);
    }
}

bool AIDBEngine::plateReachMax(int grpId, bool bWithLock, int &plateCnt)
{
    if (bWithLock)
    {
        pthread_mutex_lock(&mPlateDBLocker);
    }

    if (grpId < 0)
    {
        const char *sql = "select count(*) from t_plates";
        plateCnt = _getValue(sql, strlen(sql), m_pPlateDB);
    }
    else
    {
        char *sql = sqlite3_mprintf("select count(*) from t_plates where grpid=%d;", grpId);
        plateCnt = _getValue(sql, strlen(sql), m_pPlateDB);
        sqlite3_free(sql);
    }

    if (bWithLock)
    {
        pthread_mutex_unlock(&mPlateDBLocker);
    }

    if (grpId < 0)
    {
        return plateCnt >= MAX_PLATE_TOTAL;
    }

    return plateCnt >= MAX_PLATE_GROUP_COUNT;
}

int AIDBEngine::plateGroupCount(bool bWithLock)
{
    const char *sql = "select count(*) from t_params;";

    if (bWithLock)
    {
        pthread_mutex_lock(&mPlateDBLocker);
    }

    int grpCnt = _getValue(sql, strlen(sql), m_pPlateDB);

    if (bWithLock)
    {
        pthread_mutex_unlock(&mPlateDBLocker);
    }

    return grpCnt;
}

SGString AIDBEngine::plateSearchCond(const PlateInfo &c, int start, int count, bool desc, bool onlyId)
{
    SGString sql("select %1 from t_plates where id like '%%2%'");
    sql = sql.arg(start < 0 ? "count(*)" : (onlyId ? "id" : "*")).arg(c.Id.constData());

    if (c.GrpId != 0xffffffff)
    {
        sql += SGString(" and grpid=%1").arg(c.GrpId);
    }

    if (c.Sex < HST_All)
    {
        sql += SGString(" and sex=%1").arg(c.Sex);
    }

    if (c.PlateColor < APC_Max)
    {
        sql += SGString(" and platecolor=%1").arg(c.PlateColor);
    }

    if (c.CarBrand.size())
    {
        sql += SGString(" and country like '%%1%'").arg(c.CarBrand.constData());
    }

    if (c.CarType.size())
    {
        sql += SGString(" and nation like '%%1%'").arg(c.CarType.constData());
    }

    if (c.Owner.size())
    {
        sql += SGString(" and native like '%%1%'").arg(c.Owner.constData());
    }

    if (c.IdCode.size())
    {
        sql += SGString(" and idcode like '%%1%'").arg(c.IdCode.constData());
    }

    if (c.Occupation.size())
    {
        sql += SGString(" and occupation like '%%1%'").arg(c.Occupation.constData());
    }

    if (c.Phone.size())
    {
        sql += SGString(" and phone like '%%1%'").arg(c.Phone.constData());
    }

    if (c.Domicile.size())
    {
        sql += SGString(" and domicile like '%%1%'").arg(c.Domicile.constData());
    }

    if (c.Remark.size())
    {
        sql += SGString(" and remark like '%%1%'").arg(c.Remark.constData());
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

DBDefragmenter::DBDefragmenter(const char *pDbPath, bool bEncrypt) : mDbPath(pDbPath), m_pSrcDb(NULL), m_bEncryptNewDB(bEncrypt)
{
    bool bEncrypted = false;

    if (!AIDBEngine::openDB(pDbPath, &m_pSrcDb, bEncrypted, false))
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

DBDefragmenter::~DBDefragmenter()
{
    if (m_pSrcDb)
    {
        sqlite3_close(m_pSrcDb);
    }

    removeTempDb();
}

int DBDefragmenter::defragment()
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

void DBDefragmenter::removeTempDb()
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

bool DBDefragmenter::initTempDb()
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

    if (m_bEncryptNewDB) 
	{
		mEncKey = formatHexStringKey().toUtf8();
		sqlite3_key(pTmpDb, mEncKey.constData(), mEncKey.size());
	}
	else
	{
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

bool DBDefragmenter::attachTempDb()
{
    bool bEncrypt = m_bEncryptNewDB;

    char *sql = NULL;

    if (bEncrypt)
    {
        sql = sqlite3_mprintf("attach '%s' as newdb key \"%s\";", mTmpDbPath.constData(), mEncKey.constData());
    }
    else
    {
        sql = sqlite3_mprintf("attach '%s' as newdb;", mTmpDbPath.constData());
    }

    bool bSuccess = exec(m_pSrcDb, sql);
    sqlite3_free(sql);

    return bSuccess;
}

bool DBDefragmenter::copyTable(int tableIndex)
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

bool DBDefragmenter::exec(sqlite3 *pDb, const char *sql)
{
    int rc = sqlite3_exec(pDb, sql, NULL, NULL, NULL);

    if (rc != SQLITE_OK)
    {
        CDEBUG(DBG_COLOR_RED, "sqlite3_exec() error: %s", sqlite3_errmsg(pDb));
        return false;
    }

    return true;
}

SGStringList DBDefragmenter::sqlsInSqliteMaster()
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

SGStringList DBDefragmenter::tables()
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

SGString DBDefragmenter::nameOfColumn0(int tableIndex)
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
