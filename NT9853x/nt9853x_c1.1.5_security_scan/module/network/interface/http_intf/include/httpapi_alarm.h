#ifndef __HTTPAPI__ALARM_H__
#define __HTTPAPI__ALARM_H__

#include "httpapi_intf.h"
#include "NewEventAlarm.h"
typedef struct _int_alarm_stat_info_t_
{
	AlarmType_E alarmType;
	std::string jsonStr;
}INT_ALARM_STAT_INFO_t;

namespace mini_http
{	
	//-----------------------------------Event Check---------------------------------------------------------------------------
	void getIntAlarmSubTypeInfoMap(std::map<int, INT_ALARM_STAT_INFO_t> &tsubtypemap);
	void action_alarmReport(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	void action_eventCheck(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, const std::string& sid);
	void eventchkpublic(AutoReply &rep,ALARM_INFO_S &AlarmInfo,int &type,hl::json::Value &arrAlarmList,int SnapId = 0,bool SnapFlag = false);

	void action_NewEventCheck(AutoReply& rep,const std::string& sid,std::vector<std::shared_ptr<newAlarmBase>> &eventV,bool isPushImg = true);
	void action_OldEventCheck(AutoReply& rep,const std::string& sid);
	std::string GetAlarmTimeStr(const std::string sTimeFormat, ALARM_INFO_S &stAlarmInfo);
		
	
    void action_IOAlarmConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, const std::string& sid, ACTION_TYPE type);
    void action_rangeIOAlarmConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_getIOAlarmConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_setIOAlarmConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	void action_AlarmOutputConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, const std::string& sid, ACTION_TYPE type);
    void action_rangeAlarmOutputConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_getAlarmOutputConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_setAlarmOutputConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);

    void action_motionAlarmConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, const std::string& sid, ACTION_TYPE type);
    void action_rangeMotionAlarmConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_getMotionAlarmConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
    void action_setMotionAlarmConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);

	void action_CombinationAlarmConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, const std::string& sid, ACTION_TYPE type);
	void action_rangeCombinationAlarmConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	void action_getCombinationAlarmConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	void action_setCombinationAlarmConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	
#ifdef _SUPPORT_EVENTPUSH_
	void action_EventPushConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, ACTION_TYPE type);
	void action_rangeEventPushConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	void action_getEventPushConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	void action_setEventPushConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
#endif	
	void action_DisarmConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, ACTION_TYPE type);
	void action_setDisarmConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);

	void action_TakeoverLinkageConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, ACTION_TYPE type);
	void action_setLinkageConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	void action_triggerAlarmLinkage(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);

	/*Flood Light*/
	 void action_floodLightConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, const std::string& sid, ACTION_TYPE type);
	 void action_rangefloodLightConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	 void action_getfloodLightConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	 void action_setfloodLightConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	 void action_defaulfloodLightConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	 
	 /*AUDIO  Alarm*/
#ifdef _SUPPORT_AUDIODETECTION_
	 void action_SoundDetectionConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, const std::string& sid, ACTION_TYPE type);
	 void action_rangeSoundDetectionConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	 void action_getSoundDetectionConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	 void action_setSoundDetectionConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
#endif
	 /*Occlusion Detection	Alarm*/
#if	!defined(_SDK_SC335X_16M_) && !defined(_SDK_SC327DE_128M_)
	 void action_OcclusionDetectionConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, const std::string &sid, ACTION_TYPE type);
	 void action_rangeOcclusionDetectionConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	 void action_getOcclusionDetectionConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	 void action_setOcclusionDetectionConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
#endif
	 void action_PIRConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, ACTION_TYPE type);
	 void action_rangePIRConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	 void action_getPIRConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	 void action_setPIRConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);

	 void handleAlarmLinkageSwitchValue(int type,std::string alarmtype,int linkagetype,int &linkagevalue);
	 void action_AlarmLinkageSchedule(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, ACTION_TYPE type);
	 void action_rangeAlarmLinkageSchedule(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	 void action_getAlarmLinkageSchedule(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	 void action_setAlarmLinkageSchedule(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);

	 void action_VoiceAlarmConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, const std::string &sid, ACTION_TYPE type);
	 void action_rangeVoiceAlarmConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	 void action_getVoiceAlarmConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	 void action_setVoiceAlarmConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	 void action_VoiceAlarmFileConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, ACTION_TYPE type);
	 void action_setVoiceAlarmFileConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	 void action_DeleteVoiceAlarmFile(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, ACTION_TYPE type);
	 void action_DeleteVoiceAlarmFileConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);

	 void action_DisarmingAlarmConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type);
	 void action_rangeDisarmingAlarmConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	 void action_getDisarmingAlarmConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	 void action_setDisarmingAlarmConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);

#if defined(_SUPPORT_COLLECTVOICE_)
	void action_VoiceTestConfig(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, ACTION_TYPE type);
	void action_rangeVoiceTestConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	void action_getVoiceTestConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	void action_setVoiceTestConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);

	void action_ImportVoiceTestFile(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, ACTION_TYPE type);
	void action_importVoiceTestFileConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	void action_ExportVoiceTestFile(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, ACTION_TYPE type);
	void action_exportVoiceTestFileConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);

	void action_PlayVoiceTestFile(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, ACTION_TYPE type);
	void action_playVoiceTestFileConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
	void action_DeleteVoiceTestFile(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, ACTION_TYPE type);
	void action_deleteVoiceTestFileConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);

	void action_CheckVoiceTestFile(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, ACTION_TYPE type);
	void action_checkVoiceTestFileConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);

	void action_CollectVoiceTestFile(const hl::json::Value& v, const web::reply_handle_type& handle, const std::string& user_name, const std::string& remoteip, ACTION_TYPE type);
	void action_collectVoiceTestFileConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);
#endif

	void action_triggerAlarmByRemote(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle);

}

#endif

