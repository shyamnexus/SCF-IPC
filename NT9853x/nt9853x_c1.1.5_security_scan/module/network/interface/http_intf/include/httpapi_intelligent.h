#ifndef __HTTPAPI__INTERLLIGENT_H___
#define __HTTPAPI__INTERLLIGENT_H___

#include "httpapi_intf.h"

namespace mini_http
{
#if defined(_SUPPORT_BEIJING_SMART_)
    /*OPD */
    void action_OPDConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type);
    void action_rangeOPDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getOPDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setOPDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);

    void action_FDDConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type);
    void action_rangeFDDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getFDDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setFDDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);

    void action_BBDConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type);
    void action_rangeBBDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getBBDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setBBDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);

    void action_SVDConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type);
    void action_rangeSVDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getSVDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setSVDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);

    void action_AI_Bjjy_processAlarm(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
#endif

    /*Intelligent*/
    /*Perimeter Intrusion Detection*/
    void action_PIDConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip,  const std::string& sid, ACTION_TYPE type);
    void action_rangePIDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getPIDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setPIDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);

    /*Intrusion Detection*/
    void action_IntrusionConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string& sid, ACTION_TYPE type);
    void action_rangeIntrusionConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getIntrusionConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setIntrusionConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);

    /*RegionEntrance Detection*/
    void action_RegionEntranceConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string& sid, ACTION_TYPE type);
    void action_rangeRegionEntranceConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getRegionEntranceConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setRegionEntranceConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);

    /*RegionExiting Detection*/
    void action_RegionExitingConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string& sid, ACTION_TYPE type);
    void action_rangeRegionExitingConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getRegionExitingConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setRegionExitingConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);

    /*Line Crossing Detection*/
    void action_LCDConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip,  const std::string& sid, ACTION_TYPE type);
    void action_rangeLCDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getLCDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setLCDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);

	#if !defined(__PLATFORM_NT9856X__)
    /*Stationary Object Detection*/
    void action_SODConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip,  const std::string& sid, ACTION_TYPE type);
    void action_rangeSODConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getSODConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setSODConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
	#endif
    /*Pedestrian Detection*/
    void action_PDConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip,  const std::string& sid, ACTION_TYPE type);
    void action_rangePDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getPDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setPDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);

    /*Face Detection*/
    void action_FDConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip,  const std::string &sid,  ACTION_TYPE type);
    void action_rangeFDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getFDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setFDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);

    /*Cross Counting*/
    void action_CCConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip,  const std::string& sid, ACTION_TYPE type);
    void action_rangeCCConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getCCConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setCCConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);

    /*Heat Map*/
    void action_HMConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string& sid, ACTION_TYPE type);
    void action_rangeHMConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getHMConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setHMConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);

	#if !defined(__PLATFORM_NT9856X__)
    /* Crowd Density Detection */
    void action_CDConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string& sid, ACTION_TYPE type);
    void action_rangeCDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getCDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setCDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);

    /* Queue Lenght Detection */
    void action_QDConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip,  const std::string& sid, ACTION_TYPE type);
    void action_rangeQDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getQDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setQDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);

    /* License Plate Recognition */
    void action_LPDConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip,  const std::string& sid, ACTION_TYPE type);
    void action_rangeLPDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getLPDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setLPDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
	#endif
    /* Rare Sound Detection */
    void action_RSDConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip,  const std::string& sid, ACTION_TYPE type);
    void action_rangeRSDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getRSDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setRSDConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
	#if !defined(__PLATFORM_NT9856X__)
    /* Attribute Detection */
    void action_AttributeDetectConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type);
    void action_rangeAttributeDetectConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getAttributeDetectConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setAttributeDetectConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);

    /* AI model */
    void action_AIModelConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type);
    void action_rangeAIModelConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getAIModelConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setAIModelConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);

    /* Face Attendance */
    void action_FDAttendanceConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type);
    void action_rangeFDAttendanceConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getFDAttendanceConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setFDAttendanceConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);

    /* CC Statistics */
    void action_CCStatisticsConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type);
    void action_rangeCCStatisticsConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getCCStatisticsConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_searchCCStatisticsConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);

    /* HM Statistics */
    void action_HeatMapStatisticsConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type);
    void action_rangeHeatMapStatisticsConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getHeatMapStatisticsConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_searchHeatMapStatisticsConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
	#endif
    void action_AI_processAlarm(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_AI_takeAlarm(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name,
                             const std::string &remoteip, const std::string &sid);

	#if !defined(__PLATFORM_NT9856X__)
    void action_AIFuncSchdule(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type);
    void action_rangeAIFuncSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getAIFuncSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setAIFuncSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);

#if defined(_SUPPORT_INT_V3_) && defined(__RS_DOME__)
    /*AutoTrack*/
    void action_AutoTrack(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type);
    void action_rangeAutoTrack(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_getAutoTrack(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    void action_setAutoTrack(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
#endif

    void action_GetImagesFeature(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle);
    #endif
    void action_getIntProcStatus(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
}

#endif
