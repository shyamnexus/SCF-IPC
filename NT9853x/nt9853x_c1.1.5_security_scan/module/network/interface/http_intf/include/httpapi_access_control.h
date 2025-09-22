#ifndef __HTTPAPI__ACCESS_CONTROL__H___
#define __HTTPAPI__ACCESS_CONTROL__H___

#include "httpapi_intf.h"

namespace mini_http
{	
	/***************************************Access Control********************************/
    void action_AuthenticationSettings(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type);
    void action_rangeAuthenticationSettings(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getAuthenticationSettings(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setAuthenticationSettings(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
 
    void action_DoorParameters(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type);
    void action_rangeDoorParameters(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getDoorParameters(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setDoorParameters(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);

    void action_RS485(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type);
    void action_rangeRS485(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getRS485(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setRS485(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
   
    void action_WiegandSettings(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type);
    void action_rangeWiegandSettings(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getWiegandSettings(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setWiegandSettings(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
	
    void action_UserInformation(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type);
    void action_rangeUserInformation(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_getUserInformation(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_setUserInformation(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);

    void action_CardType(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type);
    void action_RangeCardType(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_GetCardType(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_SetCardType(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);

    void action_CardSetting(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type);
    void action_RangeCardSetting(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_GetCardSetting(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_SetCardSetting(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
}
#endif

