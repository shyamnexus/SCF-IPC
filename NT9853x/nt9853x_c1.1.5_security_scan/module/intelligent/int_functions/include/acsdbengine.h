#ifndef ACSDBENGINE_H
#define ACSDBENGINE_H

#ifdef _SUPPORT_INT_V3_
#include "sgbytearray.h"
#include "sgvector.h"
#include "sglist.h"
#include "sgstring.h"
#include "sgmap.h"
#include "taskqueue.h"
#include "aitools.h"
#include "softtimer.h"

#define GET_SDCARD_RW_STATUS "mount | grep \"/dev/mmcblk1p1\" | sed 's/.*(\\([^)]*\\)).*/\\1/' | awk -F',' '{print $1}' > /tmp/sdcard_rw_status"

struct sqlite3;
struct sqlite3_stmt;

/**
 * @brief The ACSDBEngine class   ACS -> Access Control System
 */

class ACSDBEngine : public TaskQueue
{
public:
    static void create();
    static ACSDBEngine *self() { return m_pSelf; }
    ~ACSDBEngine();

    void init();
    bool start();
    void stop();
    int getDBUserCount(const AcsDBSearchReq &cond, bool bForce = false);
    SGVector<int64_t> getDBUsersId();
    SGList<ACSUserInfo> getUsers(const AcsDBSearchReq &cond, int start, int count,
                                 bool desc, bool bSimpleInfo, bool bWithImage,
                                 bool bWithFeature, bool bWithLock = true);
    SGList<ACSUserInfo> getUsers(const SGVector<int64_t> &ids,
                                 int start, int count, bool bSimpleInfo,
                                 bool bWithImage, bool bWithFeature);
    SGList<FeatureInfo> getUserFeatures(bool bShortFeature = false);
    bool getUserFeatures(SGList<ExtFeatureInfo> &features);
    bool getUser(int64_t id, ACSUserInfo &user, bool bWithImage = false,
                 bool bWithFeature = false, bool bWithCards = false);
    bool getUser(const SGByteArray &uuid, ACSUserInfo &user, bool bWithImage = false,
                 bool bWithFeature = false, bool bWithCards = false);
    int addUser(ACSUserInfo &user, bool notify = false, bool force = false);
    int modifyUser(const ACSUserInfo &user, bool notify = false, bool bForceModifyImg = false);
    int deleteUser(const ACSUserInfo &user, bool notify = false);
    int deleteUsers(const SGVector<int64_t> &usersId);
    SGByteArray createUserQRCode(int64_t id);
    int modifyValidCount(int64_t id, int validCnt);
    SGVector< SGList<ACSCardInfo> > getCards(const SGVector<int64_t> &userIds, bool bWithLock = true);
    bool getCardInfo(const SGByteArray &cardId, ACSCardInfo &info);
    int addCard(ACSCardInfo &card);
    int modifyCard(ACSCardInfo &card);
    int deleteCard(int64_t id);
    int deleteCards(const SGVector<int64_t> &id);
    int resetDBUsersFeature(const SGVector<int64_t> &ids);
    bool formatAIStorage();
    int64_t getSnapUserCount(const ACSSnapSearchReq &cond);
    SGList<SAISnapedAcsInfo> getSnapUsers(const ACSSnapSearchReq &req, int start, int count,
                                           bool bWithFaceImg, bool bWithBodyImg,
                                           bool bWithBgImg, bool bWithFeature);
    SGList<SAISnapedAcsInfo> getSnapUsers(const SGVector<AIDiskId_t> &ids, int from, int count,
                                           bool bWithFaceImg, bool bWithBodyImg,
                                           bool bWithBgImg, bool bWithFeature);
    SGVector<AIFeatureID> getSnapedFeaturesId(const ACSSnapSearchReq &req, int start, int count);
    SGVector<AIFeatureID> getSnapedFeaturesId(const SGVector<AIDiskId_t> &userIds, int start, int count);
    SGVector<AIDiskId_t> getSnapedUsersId(const ACSSnapSearchReq &req, int start, int count);
    void getSnapsFeature(const SGVector<AIFeatureID> &ftIds, SGList<SAISnapedAcsInfo> &users);
    void getSnapFeature(const AIFeatureID &ftId, SAISnapedAcsInfo &user);
    void logSnapedUser(const SACSSnapCache &fCache, ACSEventType_e type);
    void logUserEvent(int64_t id, const DateTime_t &dt, ACSEventType_e type);
    void logUserEvent(const ACSUserInfo &user, const DateTime_t &dt, ACSEventType_e type);
    static SGString validRootDBPath();
    static bool openDB(const char *dbName, sqlite3 **db, bool &encrypted, bool bAutoCreate = true);

    static SGStringList getColumnNames(sqlite3 *pDb, const char *table);
    static bool addIntegerColumn(sqlite3 *pDb, const char *table, const char *newCol, int defaultValue = -1);
    static bool addTextColumn(sqlite3 *pDb, const char *table, const char *newCol,
                              bool bCreateIndex = false, bool bUnique = false);
    static bool addBlobColumn(sqlite3 *pDb, const char *table, const char *newCol);

    enum DBState_e
    {
        DBS_Stoped,
        DBS_Running,
        DBS_Malformed,
        DBS_Max
    };

private:
    enum DBTaskType
    {
        DBTT_ValidateConfigs = 1000,
        DBTT_Defragment,
        DBTT_Max
    };

    enum DBEncryptType
    {
        DET_Normal,
        DET_EncBySQLCipher,  
        DET_Invalid,      
        DET_NotExist      
    };

    struct AiDBTask : Task
    {
        SGVector<char> Msg;
        SAISnapCache sCache;
        int Type;
    };

    struct SimpleLogInfo
    {
        uint64_t Time;
        int64_t Id;
        int64_t DataId;
        int64_t FeatureId;
    };

    ACSDBEngine();

    bool _getUser(int64_t id, const SGByteArray &uuid, ACSUserInfo &user,
                  bool bWithImage, bool bWithFeature, bool bWithCards);

    int exec(const char *sql, int (*callback)(void *, int, char **, char **) = NULL, void *parm = NULL);
    qint64 counting(const char *sql, int length, bool bWithLock = true);
    void beginTransaction(sqlite3 *pDb);
    void commitTransaction(sqlite3 *pDb);
    SGByteArray columnText(sqlite3_stmt *stmt, int column) const;
    SGString userSearchCond(const AcsDBSearchReq &c, int start = -1, int count = -1,
                            bool desc = false, bool onlyId = false);
    bool startDB(bool bCheckPath);
    void closeDB(bool bWithLocker);
    void closeLogDB();
    bool checkDBPath();
    void defragmentDB();
    void validateConfigs();
    void cleanUpTempDB();
    void checkTablesColumns();
    bool checkDiskSpace();
    void setLogDbState(int state);
    void notifyChangesLater();
    void notifyChanges();
    bool userReachMax();
    SGString tempDBPathOf(const char *fName);
    SGString pathOf(const char *fName);
    std::string getRawDiskNode(const std::string &mntPath);
    bool updateChecking() const;
    int processTask(Task *t);
    const char *threadName() const { return "ACSDBEngine"; }
    bool checkSDcardRWstate();

    static qint64 _getValue(const char *sql, int length, sqlite3 *pDb, bool bInt64 = false, int *pRet = NULL);
    static SGVector<int64_t> _getValues(const char *sql, int length, sqlite3 *pDb, bool bInt64 = false, int *pRet = NULL);
    static DBEncryptType dbEncryptType(const char *fName);

    RS_U64 mStorageBytes;
    RS_U64 mUsableBytes;

    uint64_t mMinDBPartitionSpace; 
    RS_U32 mMaxUsersNum;      
    RS_U32 mMaxLogUsersNum;      

    std::string mDbRootPath;
    std::string mDbPath;
    std::string mLogRawPart;
    std::string mLogIdxPath;
    hl::mutex mCtrlLocker;
    pthread_mutex_t mDBLocker;
    pthread_mutex_t mLogLocker;
    pthread_mutex_t mCheckLocker;
    SharedTimer mNotifier;
    SharedTimer mPlateNotifier;
    sqlite3 *m_pDB;
    int mLogDbState;
    bool m_bCancelOpt;
    bool m_bUpdateChecking;
    bool m_bDefragmenting;
    bool m_bFDBEncrypted;
    bool m_bFeatureUpdating;
    bool m_bNeedRun;

    static ACSDBEngine *m_pSelf;
};

////////////////////////////////////////////////////////////////////////////////



#include "sgstringlist.h"

class ACSDBDefragmenter
{
public:
    ACSDBDefragmenter(const char *pDbPath, bool bEncrypt = true);
    virtual ~ACSDBDefragmenter();

private:
    int defragment();
    void removeTempDb();
    bool initTempDb();
    bool attachTempDb();
    bool copyTable(int tableIndex);
    bool exec(sqlite3 *pDb, const char *sql);
    SGStringList sqlsInSqliteMaster();
    SGStringList tables();
    SGString nameOfColumn0(int tableIndex);

    SGStringList mTableSqls;
    SGStringList mTables;
    SGString mDbPath;
    SGByteArray mTmpDbPath;
    SGByteArray mEncKey;
    sqlite3 *m_pSrcDb;
    bool m_bEncryptNewDB;
};

#endif

#endif // ACSDBENGINE_H
