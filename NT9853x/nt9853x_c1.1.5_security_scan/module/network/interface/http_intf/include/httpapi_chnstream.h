#ifndef __HTTPAPI_CHN_STREAM__H__
#define __HTTPAPI_CHN_STREAM__H__

#include "httpapi_intf.h"

#define MAX_STREAM_FPS 60

namespace mini_http
{
	void action_OSDConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, ACTION_TYPE type);
	void action_rangeOSDConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	void action_getOSDConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	void action_setOSDConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	
	void action_imageControlConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, const std::string& sid, ACTION_TYPE type);
    void action_rangeImageControlConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_getImageControlConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_setImageControlConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	void action_defaulImageControlConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);

#ifdef _SUPPORT_THERMAL_
    void action_infraredCorrControlConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, ACTION_TYPE type);
    void action_callInfraredCorrControlConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
#endif

    void action_colorConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, ACTION_TYPE type);
    void action_rangeColorConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_getColorConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_setColorConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	void action_defaultColorConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);	
	
    void action_videoCoverConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, ACTION_TYPE type);
    void action_rangeVideoCoverConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_getVideoCoverConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_setVideoCoverConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
#if	!defined(_SDK_SC335X_16M_)
    void action_RoiConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, ACTION_TYPE type);
    void action_rangeRoiConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_getRoiConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_setRoiConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
#endif
    //-----------------------------------Stream--------------------------------------------------
    void action_streamConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, 
    							const std::string& sid, ACTION_TYPE type, MENC_STREAM_TYPE_E streamType);
    void action_rangeMainStreamConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_getMainStreamConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_setMainStreamConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);

    void action_rangeSubStreamConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_getSubStreamConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_setSubStreamConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);

    void action_rangeMobileStreamConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_getMobileStreamConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_setMobileStreamConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);

#ifdef _SUPPORT_STREAM_FOURTH_
	void action_rangeFourthStreamConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_getFourthStreamConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_setFourthStreamConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
#endif

	void action_eventstreamConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, const std::string& sid, ACTION_TYPE type);
	void action_rangeEventStreamConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_getEventStreamConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_setEventStreamConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
#ifdef _SUPPORT_SDCAPTURE_
    void action_captureConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, ACTION_TYPE type);
    void action_rangeCaptureConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_getCaptureConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_setCaptureConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
#endif
    void action_StreamUrlConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, ACTION_TYPE type);
    void action_getStreamUrlConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
}

#endif
