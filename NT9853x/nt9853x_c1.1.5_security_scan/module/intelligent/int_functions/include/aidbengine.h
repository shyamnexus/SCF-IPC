#ifndef AIDBENGINE_H
#define AIDBENGINE_H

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

struct AiGroupReqInfo
{
    RS_U32 TypeFlag;
    RS_U8 bDefault;
};

struct sqlite3;
struct sqlite3_stmt;

class AIDBEngine : public TaskQueue
{
public:
    static void create();
    static AIDBEngine *self() { return m_pSelf; }
    ~AIDBEngine();

    void init();
    bool start();
    void stop();
    void syncDBSheduleToParam();
    void setFRAlarmScheduleToParam(int channel, const qint64 GrpId, const ScheduleGroupData_t AlarmSchedule[8]);
    void setLPRAlarmScheduleToParam(int channel, const qint64 GrpId, const ScheduleGroupData_t AlarmSchedule[8]);
    AIFaceCntInfo getFaceCount(const FaceInfo &cond, bool bForce = false, bool bGetExtFaceCnt = false);
    SGVector<RS_S64> getDBFacesId(const SGVector<qint64> &grps);
    SGList<FaceInfo> getFaces(const FaceInfo &cond, int start, int count,
                              bool desc, bool bSimpleInfo, bool bWithImage,
                              bool bWithFeature, bool bWithLock = true);
    SGList<FaceInfo> getFaces(const SGVector<RS_S64> &ids,
                              const std::vector<std::string> &md5s,
                              int start, int count, bool bSimpleInfo,
                              bool bWithImage, bool bWithFeature);
    SGList<FeatureInfo> getFaceFeatures(qint64 grpId);
    SGList<FeatureInfo> getFaceFeatures(const SGVector<qint64> &ids, int start, int count);
    bool getFaceFeatures(SGList<ExtFeatureInfo> &features);
    bool getFace(RS_S64 id, FaceInfo &face, bool bWithImage = false, bool bWithFeature = false);
    RS_S64 getInternalGroupId(int detectType);
    int addFace(FaceInfo &face, bool notify = false, bool force = false, qint64 internalGrp = -1);
    int addInternalFace(FaceInfo &face, bool notify = false, bool force = false, qint64 internalGrp = -1);
    int modifyFace(const FaceInfo &face, bool notify = false);
    int deleteFace(const FaceInfo &face, bool notify = false);
    int deleteFaces(const SGVector<RS_S64> &facesId);
    int changeFaceGroup(const FaceInfo &face, RS_S64 grpId, bool notify = false);
    int addFaceGroup(DLGroupConfig &cfg, bool notify = false);
    int modifyFaceGroup(const DLGroupConfig &cfg, bool notify = false);
    int deleteFaceGroup(const DLGroupConfig &cfg, bool notify = false);
    int addExtraFaceImage(ExtraFaceInfo &face, bool notify = false, qint64 internalGrp = -1);
    int deleteExtraFaceImage(const ExtraFaceInfo &face, bool notify = false);
    int resetDBFacesFeature(const SGVector<RS_S64> &fcIds, const SGVector<RS_S64> &extFcIds);
    SGVector<SharedDLGroup> getFaceGroupConfigs(RS_U32 typeFlag, bool bDefault, bool bWithInternal = true);
    SGList<ExtraFaceInfo> getExtraFaces(RS_S64 faceId, bool bWithImage, bool bWithFeature);
    bool getExtraFace(RS_S64 id, ExtraFaceInfo &face, bool bWithImage = false, bool bWithFeature = false);
    SGVector<int> addPlateGroups(DLGroupConfig *pGrp, int grpCnt, bool bNotify = false);
    SGVector<int> modifyPlateGroups(DLGroupConfig *pGrp, int grpCnt, bool bNotify = false);
    SGVector<int> deletePlateGroups(RS_U32 *pGrpId, int grpCnt, bool bNotify = false);
    SGVector<int> addPlates(const SGList<PlateInfo> &plates, bool bNotify = false);
    SGVector<int> modifyPlates(const SGList<PlateInfo> &plates, bool bNotify = false);
    SGVector<int> changePlatesGroup(const SGVector<SGByteArray> &platesId, RS_U32 grpId, bool bNotify = false);
    SGVector<int> deletePlates(const SGList<PlateInfo> &plates, bool bNotify = false);
    SGVector<SharedDLGroup> getPlateGroupConfigs(bool bDefault = false);
    int getDBPlateCount(const PlateInfo &cond);
    SGVector<SGByteArray> getDBPlatesId(const PlateInfo &cond);
    SGVector<SGByteArray> getDBPlatesId(const SGVector<RS_U32> &grpsId);
    SGList<PlateInfo> getDBPlates(const SGVector<SGByteArray> &ids, int start, int count);
    bool getPlateInfo(const SGByteArray &id, PlateInfo &plate);
    bool formatAIStorage();
    qint64 getSnapFaceCount(const AISnapSearchReq &cond);
    SGList<SAISnapedFaceInfo> getSnapFaces(const AISnapSearchReq &req, int start, int count,
                                           bool bWithFaceImg, bool bWithBodyImg,
                                           bool bWithBgImg, bool bWithFeature);
    SGList<SAISnapedFaceInfo> getSnapFaces(const SGVector<AIDiskId_t> &ids, int from, int count,
                                           bool bWithFaceImg, bool bWithBodyImg,
                                           bool bWithBgImg, bool bWithFeature);
    SGVector<AIFeatureID> getSnapedFeaturesId(const AISnapSearchReq &req, int start, int count);
    SGVector<AIFeatureID> getSnapedFeaturesId(const SGVector<AIDiskId_t> &faceIds, int start, int count);
    SGVector<AIDiskId_t> getSnapedFacesId(const AISnapSearchReq &req, int start, int count);
    void getSnapsFeature(const SGVector<AIFeatureID> &ftIds, SGList<SAISnapedFaceInfo> &faces);
    void getSnapFeature(const AIFeatureID &ftId, SAISnapedFaceInfo &face);
    qint64 getSnapObjectCount(const AIObjSearchReq &cond);
    SGVector<AIDiskId_t> getSnapedObjectsId(const AIObjSearchReq &req, int start, int count);
    SGList<SAISnapedObjInfo> getSnapObjects(const AIObjSearchReq &req, int start, int count, bool bForIndex, bool bWithObjImg, bool bWithBgImg);
    SGList<SAISnapedObjInfo> getSnapObjects(const SGVector<AIDiskId_t> &ids, int from, int count, bool bWithObjImg, bool bWithBgImg);
    bool getSnapedPlatesId(const SGVector<AIDiskId_t> &ids, int start, int count, SGStringList &platesId);
    qint64 getLogCount(const AILogSearchReq &req);
    AIFaceReportInfo getFaceReport(const AISnapSearchReq &req);
    SGList<AILogInfo> getFaceLogs(const AILogSearchReq &req, int start, int count);
    SGVector<int> getLogOverview(const SGVector<qint64> &startSecs, const SGBitArray &chns, quint32 typeFlags);
    void logFace(const SAISnapCache &fCache);
    void logObject(const SAISnapCache &oCache);
    static SGString validRootDBPath();
    static bool openDB(const char *dbName, sqlite3 **db, bool &encrypted, bool bAutoCreate = true);
    unsigned int getMaxGrpFacesNum() { return mMaxGrpFacesNum; }
    unsigned int getMaxLogFacesNum() { return mMaxLogFacesNum; }

    static SGStringList getColumnNames(sqlite3 *pDb, const char *table);
    static bool addIntegerColumn(sqlite3 *pDb, const char *table, const char *newCol, int defaultValue = -1);
    static bool addTextColumn(sqlite3 *pDb, const char *table, const char *newCol, bool bCreateIndex = false, bool bUnique = false);
    static bool addBlobColumn(sqlite3 *pDb, const char *table, const char *newCol);

    enum DBType_E
    {
        DBType_Face_E,
        DBType_Plate_E,
        DBType_Max
    };

    enum ModelType
    {
        MT_Otureo,
        MT_Count
    };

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
        DBTT_CacheFaceLog,
        DBTT_CacheObjectLog,
        DBTT_FlushLog,
        DBTT_Defragment,
        DBTT_Max
    };

    enum DBCopyOption
    {
        DCO_Encryption,
        DCO_Decryption,
        DCO_None
    };

    enum DBEncryptType
    {
        DET_Normal,       
        DET_EncOnBackup,  
        DET_EncBySQLite,  
        DET_EncBySQLCipher,  
        DET_Invalid,      
        DET_NotExist      
    };

    enum ResultItemType
    {
        RIT_AllItem,
        RIT_OnlyFeature,
        RIT_OnlyId
    };

    struct AiDBTask : Task
    {
        SGVector<char> Msg;
        SAISnapCache sCache;
        int Type;
    };

    struct SimpleLogInfo
    {
        RS_U64 Time;
        RS_S64 Id;
        RS_S64 DataId;
        RS_S64 FeatureId;
    };

    AIDBEngine();
    int exec(const char *sql, bool bLog = false, int (*callback)(void *, int, char **, char **) = NULL, void *parm = NULL);
    qint64 counting(const char *sql, int length, bool bWithLock = true);
    void beginTransaction(sqlite3 *pDb);
    void commitTransaction(sqlite3 *pDb);
    SGByteArray columnText(sqlite3_stmt *stmt, int column) const;
    SGString faceSearchCond(const FaceInfo &c, int start = -1, int count = -1, bool desc = false, bool onlyId = false);
    SGString plateSearchCond(const PlateInfo &c, int start = -1, int count = -1, bool desc = false, bool onlyId = false);
    void resetLogDB(char *pMsgData);
    bool startDB(bool bCheckPath);
    void closeDB(bool bWithLocker);
    void closePlateDB(bool bWithLocker);
    void closeLogDB();
    bool checkDBPath();
    void defragmentDB();
    void validateConfigs();
    void validateFaceDefaultGroup();
    void validatePlateDefaultGroup();
    void checkMd5OfAddedFaces();
    void cleanUpTempDB();
    void checkTablesColumns();
    void overwriteLog(int writedfaceCnt, int writedObjCnt);
    void getMatchedFacesId(SGList<SAISnapedFaceInfo> &faces);
    void defaultGroupConfig(DLGroupConfig &cfg, DBType_E eType);
    void checkHistoryFaces();
    bool checkDiskSpace();
    void setLogDbState(int state);
    int updateExtFacesFeature(qint64 faceId, int &updatedCnt);
    void notifyChangesLater(DBType_E eType);
    void notifyChanges(DBType_E eType);
    bool faceReachMax();
    bool plateReachMax(int grpId, bool bWithLock, int &plateCnt);
    int groupCount(int grpType, bool bWithLock = true);
    int plateGroupCount(bool bWithLock);
    SGString tempDBPathOf(const char *fName);
    SGString pathOf(const char *fName);
    std::string getRawDiskNode(const std::string &mntPath);
    bool updateChecking() const;
    int processTask(Task *t);
    const char *threadName() const { return "AIDBEngine"; }
    bool checkSDcardRWstate();

    static qint64 _getValue(const char *sql, int length, sqlite3 *pDb, bool bInt64 = false, int *pRet = NULL);
    static SGVector<RS_S64> _getValues(const char *sql, int length, sqlite3 *pDb, bool bInt64 = false, int *pRet = NULL);
    static RS_S64 _getInternalGroupId(int detectType, sqlite3 *pDb);
    static DBEncryptType dbEncryptType(const char *fName);

    RS_U64 mStorageBytes;
    RS_U64 mUsableBytes;

    RS_U64 mMinDBPartitionSpace; 
    RS_U32 mMaxGrpFacesNum;      
    RS_U32 mMaxLogFacesNum;      

    std::string mDbRootPath;
    std::string mFaceDbPath;
    std::string mPlateDbPath;
    std::string mLogRawPart;
    std::string mLogIdxPath;
    hl::mutex mCtrlLocker;
    pthread_mutex_t mDBLocker;
    pthread_mutex_t mPlateDBLocker;
    pthread_mutex_t mLogLocker;
    pthread_mutex_t mCheckLocker;
    SharedTimer mFaceNotifier;
    SharedTimer mPlateNotifier;
    sqlite3 *m_pDB;
    sqlite3 *m_pPlateDB;
    int mLogDbState;
    bool m_bCancelOpt;
    bool m_bUpdateChecking;
    bool m_bDefragmenting;
    bool m_bFDBEncrypted;
    bool m_bFeatureUpdating;
    bool m_bNeedRun;

    static AIDBEngine *m_pSelf;
};

////////////////////////////////////////////////////////////////////////////////



#include "sgstringlist.h"

class DBDefragmenter
{
public:
    DBDefragmenter(const char *pDbPath, bool bEncrypt = true);
    virtual ~DBDefragmenter();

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

#endif // AIDBENGINE_H
