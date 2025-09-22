#ifndef AI_HTTP_INTF_H
#define AI_HTTP_INTF_H

#if defined(_SUPPORT_INT_V3_)
#include <hl/smart_buffer.h>
#include <map>
//#include <hl/vector.h>
#include <hl/http/server.h>
#include <hl/json.h>
#include <functional>

#include <string>
#include <boost/typeof/typeof.hpp>
#include <web/common/api_param.h>
#include <web/login/login.h>
	
#include "timerpool.h"
#include "taskqueue.h"
#include "aitools.h"


//#define UPGRADE_HEAD_SIZE 1024
#define AI_TOKEN "/API/AI/Token"


typedef struct  
{
	RS_U32 usekey;
	RS_U32 seq;
	RS_U32 uid;
	RS_U32 s32msgtype;
	RS_U32 s32subtype;
	RS_U8  version;
	std::string msgType;
}msgaistinfo_s;


enum OperateType {
	OT_AddGroup,
	OT_ModifyGroup,
	OT_DeleteGroup,
	OT_GetGroup,
	OT_AddFaces,
	OT_ModifyFaces,
	OT_DeleteFaces,
	OT_ChangeFacesGroup,
	OT_AddExtraFaces,
	OT_DeleteExtraFaces,
	OT_SearchDBFaces,
	OT_GetDBFaces,
	OT_GetDBFacesById,
	OT_GetExtraFaces,
	OT_GetExtraFaceById,
	OT_SearchSnapedFaces,
	OT_GetSnapedFaces,
	OT_GetSnapedFacesById,
	OT_StopSearchSnapedFaces,
	OT_AddCompareFaces,
	OT_SearchSnapedObjects,
	OT_GetSnapedObjects,
	OT_GetSnapedObjectsById,
	OT_StopSearchSnapedObjects,
	OT_SearchFaceStatistics,
	OT_GetFaceStatistics,
	OT_GetObjectStatistics,
	OT_GetDBFacesId,
	OT_GetSnapedFeatruresId,
	OT_FilterSnapedFaces,
	OT_MatchAddedFaces,
	OT_MaintainDB,
	OT_GetCCStatistics,
	OT_GetHeatMapStatistics,
	OT_GetImagesFeature,
	OT_AddPlateGroup,
	OT_ModifyPlateGroup,
	OT_DeletePlateGroup,
	OT_GetPlateGroup,
	OT_AddPlates,
	OT_ModifyPlates,
	OT_DeletePlates,
	OT_ChangePlatesGroup,
	OT_GetDBPlateCount,
	OT_GetDBPlatesId,
	OT_GetDBPlatesById,
	OT_SearchSnapedPlates,
	OT_GetFaceGrpsId,
	OT_GetPlateGrpsId,
	OT_GetDBAccessByFilter,
	OT_GetDBAccessById,
	OT_ModifyAccess,
	OT_DeleteAccess,
	OT_ReadCardAccess,
	OT_GenerateAccess,
	OT_AddAccess,

	OT_Max
};

typedef std::function<void(const hl::http::server::connection_ptr&, const hl::json::Value&, const std::string&, const std::string&, const std::string&)> MsgHandlerCbFunc_t;
typedef std::function<void(const std::string&, const std::string&)> MsgCloseCbFunc_t;
				
namespace web
{
	using namespace hl::http;

	class http_ai : public hl::strand::cpu
	{
	
	public:
		
		http_ai() : m_desTokenTid(0), m_tokenValid(false), m_pBuf(NULL) {}
		static http_ai& instance();
		void register_api(const register_api_param& param);
		bool LinkWriteNotify(const server::connection_ptr& conn, const hl::json::Value& jv/*,  const std::function<void(const std::string& session_id, U32 flag)>& WriteRespcb */);
		void RegisterDataLink(const char *msgtype, MsgHandlerCbFunc_t &aicb, int maxSize);
		void RegisterDataLinkClose(const char *msgtype, MsgCloseCbFunc_t &aicb);
		
	private:
		void destroyTokenCb();
		void reply(const server::connection_ptr& conn, std::string& strJson, hl::http::reply::status_code_enum statusCode);
        void close(const server::connection_ptr& conn, const std::string& session_id, const std::string& token);
		void data_callback(bool ok, const server::connection_ptr& conn, const server::message_type& body, const std::string& user_id, const std::string& session_id, const std::string& token, bool is_auth = true);
		void done(bool ok, const server::connection_ptr& conn, const server::message_type& body);
		void start_register_api(bool ok, const server::connection_ptr& conn, const server::message_type& body);
		
		//void action_AiToken(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
		
		std::map<std::string, MsgHandlerCbFunc_t> m_mregistMsg;
		std::map<std::string, MsgHandlerCbFunc_t> m_mNewdataLinkRegist;
		std::map<std::string, MsgCloseCbFunc_t>  m_mNewdataLinkCloseFunRegist;
		
		pthread_mutex_t g_dataLinknotifyfd;
		
		timer_id m_desTokenTid;
		bool m_tokenValid;
		char m_token[36];
		char *m_pBuf;
		size_t m_pos;
	};

}
	
#endif

#endif // AI_HTTP_INTF_H
