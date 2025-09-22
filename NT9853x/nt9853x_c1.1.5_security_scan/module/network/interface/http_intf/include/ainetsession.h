#ifndef AINETSESSION_H
#define AINETSESSION_H

#if defined(_SUPPORT_INT_V3_)
#include <stdint.h>
#include <hl/mutex.h>
#include <hl/json.h>
#include <hl/http/server.h>

#include "sgmap.h"
#include "sgvector.h"
#include "taskqueue.h"
#include "aitools.h"
#include "ai_http_intf.h"
#ifdef _SUPPORT_RS_CLOUD_
#include "rsapi_define.h"
#endif
#include "acsdbengine.h"
class AIFileManager;
class AIDBEngine;
class AINetSession : public TaskQueue
{
public:
	enum AgeGroup_e {
		AG_18_Blow,
		AG_18_25,
		AG_26_30,
		AG_31_35,
		AG_36_40,
		AG_41_50,
		AG_51_Above,
		AG_None,
		AG_Count
	};
	
	enum BeautyGroup_e {
		BG_VeryLow,
		BG_Low,
		BG_Middle,
		BG_High,
		BG_VeryHigh,
		BG_Count
	};
	
	enum FaceExpression_e {
		FE_Expressionless,
		FE_Smile,
		FE_Laugh,
		FE_Max
	};
	
	enum GlassType_e {
		GT_None,
		GT_Sunglasses,
		GT_NormalGlasses,
		GT_AllGlassType,
		GT_Max
	};
	
	enum Gender_e {
		GD_Female,
		GD_Male,
		GD_Max
	};
	
	enum MouthMask_e {
		MM_None,
		MM_MaskExist,
		MM_Max
	};
	
	enum HumanRace_e {
		HR_Yellow,
		HR_White,
		HR_Black,
		HR_Arab,
		HR_RaceMax
	};

	
	struct ApiInfo
    {
        ApiInfo(const std::string& u, OperateType opType = OT_Max, const int maxSize = 1000 * 1024, const std::string& head = "/API/"){
            url = head + u;
            opt = opType;
            size = maxSize;
        }
        std::string url;
        OperateType opt;
        int size;
    };
	
    static void initAiApiBindInfo(std::vector<ApiInfo>& vec);
	static void InitApi();
    static void sessionNotifyApi(const hl::http::server::connection_ptr& conn, const rapidjson::Value &dat,
                                		const std::string& session_id, const std::string& user_id, const std::string& token, int optType);
	#if 0
	static void sessionNotify(boost::shared_ptr<void> vid, const hl::json::Value &dat,
							  const char *, int optType);
	#endif
    static void replySendFinishedApi(const std::string& session_id, const std::string& token, uint32_t flag = 0);
	
	static void replySendFinished(uint32_t sid, uint32_t flag);

    static AINetSession *createSession(const std::string& session_id, const std::string& token);
	static AINetSession *createSession(uint32_t sid);
    static void closeSession(const std::string& session_id);
	static void closeSession(uint32_t sid);
    static AINetSession *session(const std::string& session_id);
	static AINetSession *session(uint32_t sid);

    static void AIExpiredNotify_CB(const std::string& session_id, const std::string& token);

	AINetSession(uint32_t sid);
    AINetSession(std::string uuid);
    AINetSession();
    void getAIJson(int type, hl::json::document &rsApiDocRec, hl::json::document &rsApiRes, std::string user_id);
    void getAIJsonGroup(int type, hl::json::document &rsApiDocRec, hl::json::document &rsApiRes, std::string user_id, rs_api::RsApi_Result_E& stresult, std::string& streason);
    ~AINetSession();

private:
    enum AIDBOptType {
        ADOT_Add,
        ADOT_Modify,
        ADOT_Delete,
        ADOT_Move,
        ADOT_Max
    };

    enum AIDBMaintianType {
        ADMT_GetDBInfo,
        ADMT_DoingBackup,
        ADMT_StartImport,
        ADMT_DoingImport,
        ADMT_StopImport
    };

    struct NetReqInfo : Task {
		hl::http::server::connection_ptr conn;
		boost::shared_ptr<void> vid;
        hl::json::document doc;
        int optType;
		bool bhttpOpt;
		std::string user_id;
    };	
	
	AiTools::SDocument facesOperationApi(rapidjson::Value &dat, int optType, std::string user_id);
    AiTools::SDocument extraFacesOperationApi(rapidjson::Value &dat, int optType, std::string user_id);
	AiTools::SDocument groupOperationApi(rapidjson::Value &dat, int detectType, int optType, std::string user_id);
    AiTools::SDocument MobilegroupOperationApi(rapidjson::Value &dat, int detectType, int optType, std::string user_id, rs_api::RsApi_Result_E& stresult, std::string& streason);
    AiTools::SDocument groupOperation(rapidjson::Value &dat, int optType, std::string user_id);
    AiTools::SDocument facesOperation(rapidjson::Value &dat, int optType, std::string user_id);
    AiTools::SDocument extraFacesOperation(rapidjson::Value &dat, int optType, std::string user_id);
    AiTools::SDocument getGroupsId(rapidjson::Value &dat, int detectType, std::string user_id);
    AiTools::SDocument getGroups(rapidjson::Value &dat, int detectType, std::string user_id);
    AiTools::SDocument searchDBFaces(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument getDBFacesId(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument getDBFaces(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument getExtraFaces(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument getDBFacesById(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument getExtraFaceById(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument platesOperationApi(rapidjson::Value &dat, int optType, std::string user_id);
    AiTools::SDocument getDBPlatesCount(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument getDBPlatesId(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument getDBPlatesById(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument searchSnapedFaces(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument getSnapedFaces(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument getSnapedFacesById(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument getSnapedFeaturesId(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument filterSnapedFaces(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument matchedAddedFaces(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument addCompareFaces(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument searchSnapedObjects(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument searchSnapedPlates(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument getSnapedObjects(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument getSnapedObjectsById(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument searchFaceStatistics(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument getFaceStatistics(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument getObjectStatistics(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument getCcStatistics(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument getHeatMapStatistics(rapidjson::Value &dat, std::string user_id);

	AiTools::SDocument accessOperationApi(rapidjson::Value &dat, int optType, std::string user_id);
	AiTools::SDocument getDBAccessByFilter(rapidjson::Value &dat, std::string user_id);
	AiTools::SDocument getDBAccessById(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument accessReadCardApi(rapidjson::Value &dat, std::string user_id);
    AiTools::SDocument accessGenerateApi(rapidjson::Value &dat, std::string user_id);

    AiTools::SDocument stopSearch(rapidjson::Value &dat, std::string user_id);
    SGVector<int> engines(rapidjson::Value &dat) const;

    AiTools::SDocument createDocument(rapidjson::Value &dat);
    void getDBInfo(rapidjson::Value &dat, AiTools::SDocument &doc);
    void doBackupDB(rapidjson::Value &dat, AiTools::SDocument &doc);
    void startImportDB(rapidjson::Value &dat, AiTools::SDocument &doc);
    void doImportDB(rapidjson::Value &dat, AiTools::SDocument &doc);
    void stopImportDB(rapidjson::Value &, AiTools::SDocument &doc);
    void dump(const char *func, int line, const rapidjson::Value &dat);
    int processTask(Task *);
    const char *threadName() const { return "AINetSession"; }

    pthread_mutex_t mSendLocker;
    pthread_cond_t mSendFinished;
    AIDBInfo mImportDB;
    std::string mStrId;
	uint32_t mSId;
    AIFileManager *m_pFmEng0;
    AIFileManager *m_pFmEng1;
    AIDBEngine *m_pDB;
    ACSDBEngine *m_pACSDB;
    bool m_bClosed;

    static SGMap<std::string, AINetSession *> mSessionsApi;
    static hl::mutex mSessionLockerApi;
	
    static SGMap<uint32_t, AINetSession *> mSessions;
    static hl::mutex mSessionLocker;
};

#endif

#endif // AINETSESSION_H

