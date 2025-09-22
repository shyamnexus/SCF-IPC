#include <boost/exception/to_string.hpp>
#include "systimemanage.h"
#include "alarmlist.h"
#include "rsprivate.h"
#include "usermanage.h"
#include "autoreply.h"
#include "api_heartbeat.h"
#include "httpapi_intf.h"
#include "httpapi_network.h"
#include "httpapi_session.h"
#include "httpapi_intelligent.h"
#include "httpapi_chnstream.h"
#include "httpapi_alarm.h"
#include "httpapi_system.h"
#include "httpapi_upgrade.h"
#ifdef _SUPPORT_RS_CLOUD_
#include "httpapi_rscloud.h"
#endif
#ifdef _SUPPORT_THERMAL_
#include "httpapi_thermal.h"
#endif
#ifdef _SUPPORT_INT_V3_
#include "httpalarmcache.h"
#endif
#include "httpapi_eventconfig.h"
#include "json_param_manage.h"
#ifdef _SUPPORT_EMAIL_
#include "emailmanage.h"
#endif
#include "httpapi_previewside.h"
#include "httpapi_access_control.h"
//****************************Email test*********************************
#ifdef _SUPPORT_EMAIL_
void ApiEmailTest::AsyncTest(std::string sSid, const IpcSysJsonPara::NewEmailParam_t stParam)
{
    if (ApiSessionManage::instanc()->isSessionExist(sSid) || sSid == PASSTHOUGH_SID)
    {
        EmailManage::EmailData_S stEmailData(&stParam);
        stEmailData.AddNetInfoText();
        stEmailData.AddText("this is the email test");

		int s32Result = -1;
		if (stParam.EmailType)
			s32Result = EmailManage::Instance()->SendEmail(stEmailData);
		#if defined(_SUPPORT_OUTLOOK_EMAIL_)
		else
			s32Result = EmailManage::Instance()->m_pstOutlookEmail->sendOutlookEmail(stEmailData);
		#endif

		
		if(sSid == PASSTHOUGH_SID)
		{
			ApiSessionManage::instanc()->m_mpudlock.lock();
			ApiSessionManage::instanc()->passUserData.stEmailTest.s32State = 2;
			ApiSessionManage::instanc()->passUserData.stEmailTest.s32Result = s32Result;
			ApiSessionManage::instanc()->m_mpudlock.unlock();
		}

        UserData_t stUserData{};
        ApiSessionManage::instanc()->getUserData(sSid, stUserData);
        stUserData.stEmailTest.s32State = 2;
        stUserData.stEmailTest.s32Result = s32Result;
        ApiSessionManage::instanc()->updateUserData(sSid, &stUserData);
    }
}

bool ApiEmailTest::StartTest(std::string sSid, const IpcSysJsonPara::NewEmailParam_t stParam,
                             unsigned int &u32TestId, int s32UserId, std::string sRemoteIp)
{
	
	if(sSid == PASSTHOUGH_SID)
	{
		if (u32TestId == 0) 
		{
			u32TestId = ((++m_u32TestId != 0) ? m_u32TestId : ++m_u32TestId);
		}

		ApiSessionManage::instanc()->m_mpudlock.lock();
		ApiSessionManage::instanc()->passUserData.stEmailTest.u32TestId = u32TestId;
		ApiSessionManage::instanc()->passUserData.stEmailTest.s32State = 1;
		ApiSessionManage::instanc()->m_mpudlock.unlock();

		TimerPool::singleShot(10, std::bind(&ApiEmailTest::AsyncTest, this, sSid, stParam), {"SendTestEmail"});
		return true;
	}

    if (sSid.empty() || !ApiSessionManage::instanc()->isSessionExist(sSid))
    {
        CDEBUG(DBG_COLOR_RED, "StartTest failed, sSid : %s", sSid.c_str());
        return false;
    }

    UserData_t stUserData{};
    ApiSessionManage::instanc()->getUserData(sSid, stUserData);
    if (u32TestId == 0) 
    {
        u32TestId = ((++m_u32TestId != 0) ? m_u32TestId : ++m_u32TestId);
    }
    stUserData.stEmailTest.u32TestId = u32TestId;
    stUserData.stEmailTest.s32State = 1;

    if (ApiSessionManage::instanc()->updateUserData(sSid, &stUserData) < 0)
    {
        CDEBUG(DBG_COLOR_RED, "updateUserData failed, sSid : %s, u32TestId = %d",
               sSid.c_str(), u32TestId);
        return false;
    }

    TimerPool::singleShot(10, std::bind(&ApiEmailTest::AsyncTest, this, sSid, stParam), {"SendTestEmail"});
    return true;
}

bool ApiEmailTest::StopTest(std::string sSid, unsigned int u32TestId)
{
	
	if(sSid == PASSTHOUGH_SID)
	{
		if (ApiSessionManage::instanc()->passUserData.stEmailTest.u32TestId != u32TestId || u32TestId == 0)
		{
			CDEBUG(DBG_COLOR_RED, "u32TestId = %d, stUserData.stEmailTest.u32TestId = %d",
               u32TestId, ApiSessionManage::instanc()->passUserData.stEmailTest.u32TestId);
			return false;
		}

		ApiSessionManage::instanc()->m_mpudlock.lock();
		ApiSessionManage::instanc()->passUserData.stEmailTest.s32State = 0;
		ApiSessionManage::instanc()->m_mpudlock.unlock();

		return true;
	}

    if (sSid.empty() || !ApiSessionManage::instanc()->isSessionExist(sSid))
    {
        CDEBUG(DBG_COLOR_RED, "StartTest failed, sSid : %s", sSid.c_str());
        return false;
    }

    UserData_t stUserData{};
    ApiSessionManage::instanc()->getUserData(sSid, stUserData);

    if (stUserData.stEmailTest.u32TestId != u32TestId || u32TestId == 0)
    {
        CDEBUG(DBG_COLOR_RED, "u32TestId = %d, stUserData.stEmailTest.u32TestId = %d",
               u32TestId, stUserData.stEmailTest.u32TestId);
        return false;
    }

    stUserData.stEmailTest.s32State = 0;
    ApiSessionManage::instanc()->updateUserData(sSid, &stUserData);
    return true;
}

bool ApiEmailTest::TestResult(std::string sSid, unsigned int u32TestId, int &s32State, int &s32Result)
{
	
	if(sSid == PASSTHOUGH_SID)
	{
		if (ApiSessionManage::instanc()->passUserData.stEmailTest.u32TestId != u32TestId || u32TestId == 0)
		{
			CDEBUG(DBG_COLOR_RED, "u32TestId = %d, stUserData.stEmailTest.u32TestId = %d",
				u32TestId, ApiSessionManage::instanc()->passUserData.stEmailTest.u32TestId);
			return false;
		}

		ApiSessionManage::instanc()->m_mpudlock.lock();
		s32State = ApiSessionManage::instanc()->passUserData.stEmailTest.s32State;
		s32Result = ApiSessionManage::instanc()->passUserData.stEmailTest.s32Result;

		if (ApiSessionManage::instanc()->passUserData.stEmailTest.s32State == 2)
		{
			ApiSessionManage::instanc()->passUserData.stEmailTest.s32State = 0;
		}
		ApiSessionManage::instanc()->m_mpudlock.unlock();

		return true;
	}
	
    if (sSid.empty() || !ApiSessionManage::instanc()->isSessionExist(sSid))
    {
        CDEBUG(DBG_COLOR_RED, "StartTest failed, sSid : %s", sSid.c_str());
        return false;
    }

    UserData_t stUserData{};
    ApiSessionManage::instanc()->getUserData(sSid, stUserData);

    if (stUserData.stEmailTest.u32TestId != u32TestId || u32TestId == 0)
    {
        CDEBUG(DBG_COLOR_RED, "u32TestId = %d, stUserData.stEmailTest.u32TestId = %d",
               u32TestId, stUserData.stEmailTest.u32TestId);
        return false;
    }

    s32State = stUserData.stEmailTest.s32State;
    s32Result = stUserData.stEmailTest.s32Result;

    if (stUserData.stEmailTest.s32State == 2)
    {
        stUserData.stEmailTest.s32State = 0;
        ApiSessionManage::instanc()->updateUserData(sSid, &stUserData);
    }

    return true;
}
#endif

//****************************API Task*********************************
void ApiSetTaskQueue::AddMsgTask(const hl::json::shared_value v, const web::reply_handle_type &handle, const std::string user_name, const std::string remoteip,
                                 mini_http::ACTION_TYPE type, mini_http::API_SETTING_TYPE_E pgType, const std::string sid, bool chkFrequecy)
{
    MsgTask *ptmpMsgTask = new MsgTask();
    ptmpMsgTask->sV = v;
    ptmpMsgTask->taskHandle = handle;
    ptmpMsgTask->user_name = user_name;
    ptmpMsgTask->remoteip = remoteip;
    ptmpMsgTask->type = type;
    ptmpMsgTask->sid = sid;
    ptmpMsgTask->pgType = pgType;
    ptmpMsgTask->chkFrequecy = chkFrequecy;
    addTask(ptmpMsgTask);
}

int ApiSetTaskQueue::processTask(Task *t)
{
    return HandleTask(t);
}

int ApiSetTaskQueue::HandleTask(Task *t)
{
    MsgTask *pTask = (MsgTask *)t;

    if (true == pTask->chkFrequecy &&
        (pTask->type == mini_http::ACTION_SET || pTask->type == mini_http::ACTION_TEST ||
         pTask->type == mini_http::ACTION_DEFAULT))
    {
        if (ApiSessionManage::instanc()->judgeSessionFrequecy(pTask->sid) && !pTask->isPassThrough)
        {
            AutoReply rep(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip);
            rep.SetRespond(0, "Too frequent operation!", "frequent_operation");
            return 0;
        }
    }

    if (mini_http::AST_SysGeneralConfig == pTask->pgType) // System
    {
        mini_http::action_sysGeneralConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_DateAndTime == pTask->pgType)
    {
        mini_http::action_sysDateTimeConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    else if (mini_http::AST_NTPSettings == pTask->pgType)
    {
        mini_http::action_sysNtpConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_DSTSettings == pTask->pgType)
    {
        mini_http::action_sysDstConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_UserManagement == pTask->pgType)
    {
        mini_http::action_sysUserConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_Statement == pTask->pgType)
    {
        mini_http::action_StatementConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_NetGeneralConfig == pTask->pgType) // NetWork
    {
        mini_http::action_netBaseConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
#if defined(__PLATFORM_NT9856X__) || defined(_SUPPORT_NETWORK_WIFI_)
    else if (mini_http::AST_Wifi == pTask->pgType) // WIFI
    {
    #if defined(__PLATFORM_NT9856X__) &&  defined(_SDK_NT98566_)
		mini_http::action_56xWlan(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
	#elif !defined(_SDK_NT98566_F16M_)
        mini_http::action_wlan(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
	#endif
	}
#endif
#ifdef _SUPPORT_NETWORK_GB28181_
    else if (mini_http::AST_Gb28181 == pTask->pgType) // GB28181
    {
        mini_http::action_gb28181Config(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#endif
#ifdef _SUPPORT_DDNS_
    else if (mini_http::AST_DDNS == pTask->pgType)
    {
        mini_http::action_DDNSConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
#endif
#ifdef _SUPPORT_EMAIL_
    else if (mini_http::AST_Email == pTask->pgType)
    {
        mini_http::action_emailConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
#endif
    else if (mini_http::AST_IPV6 == pTask->pgType)
    {
        mini_http::action_Ipv6Config(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_FTP == pTask->pgType)
    {
        mini_http::action_ftpConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#ifndef __PLATFORM_MTK_SSC335X__
    else if (mini_http::AST_IPFilter == pTask->pgType)
    {
        mini_http::action_IPFilterConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#endif
#ifdef _SUPPORT_SNMPD_
    else if (mini_http::AST_Snmp == pTask->pgType)
    {
        mini_http::action_SnmpConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#endif
#ifdef _SUPPORT_RTMP_
    else if (mini_http::AST_RTMP == pTask->pgType)
    {
        mini_http::action_RtmpConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#endif
    else if (mini_http::AST_Rtsp == pTask->pgType)
    {
        mini_http::action_RtspConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_Https == pTask->pgType)
    {
        mini_http::action_httpsConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_DigitalChnConfig == pTask->pgType) // Channel
    {
        mini_http::action_IPChannelConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_LiveConfig == pTask->pgType)
    {
        mini_http::action_OSDConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_ImageCtrl == pTask->pgType)
    {
        mini_http::action_imageControlConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    else if (mini_http::AST_PICTURE_COLOR == pTask->pgType)
    {
        mini_http::action_colorConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_VideoCover == pTask->pgType)
    {
        mini_http::action_videoCoverConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#if !defined(_SDK_SC335X_16M_)
    else if (mini_http::AST_Roi == pTask->pgType)
    {
        mini_http::action_RoiConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#endif
    else if (mini_http::AST_MainStreamConfig == pTask->pgType) // Stream
    {
        mini_http::action_streamConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type, MENC_TYPE_BIGSTREAM);
    }
    else if (mini_http::AST_SubStreamConfig == pTask->pgType)
    {
        mini_http::action_streamConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type, MENC_TYPE_SMALLSTREAM);
    }
    else if (mini_http::AST_MobileStreamConfig == pTask->pgType)
    {
        mini_http::action_streamConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type, MENC_TYPE_MOBILESTREAM);
    }
#ifdef _SUPPORT_STREAM_FOURTH_
    else if (mini_http::AST_FourthStreamConfig == pTask->pgType)
    {
        mini_http::action_streamConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type, MENC_TYPE_FOURTHSTREAM);
    }
#endif
    else if (mini_http::AST_EventStreamConfig == pTask->pgType)
    {
        mini_http::action_eventstreamConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    else if (mini_http::AST_Motion == pTask->pgType)
    {
        mini_http::action_motionAlarmConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    else if (mini_http::AST_PIR == pTask->pgType)
    {
        mini_http::action_PIRConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_FloodLightSchedule == pTask->pgType)
    {
        mini_http::action_floodLightConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid,  pTask->type);
    }
    else if (mini_http::AST_DualtalkControl == pTask->pgType)
    {
        mini_http::action_DualtalkConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_LightSirenControl == pTask->pgType)
    {
        mini_http::action_LightSirenConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_ManulalarmControl == pTask->pgType)
    {
        mini_http::action_ManulAlarmControl(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_IOAlarm == pTask->pgType) // Alarm
    {
        mini_http::action_IOAlarmConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
	}
    else if (mini_http::AST_AlarmOutput == pTask->pgType) // Alarm
    {
        mini_http::action_AlarmOutputConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    else if (mini_http::AST_CombinationAlarm == pTask->pgType)
    {
        mini_http::action_CombinationAlarmConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    
    else if (mini_http::AST_AlarmLinkPtz == pTask->pgType)
    {
        mini_http::action_PTZLinkageConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#if !defined(_SDK_SC335X_16M_) && !defined(_SDK_SC327DE_128M_)
    else if (mini_http::AST_ODALARM == pTask->pgType)
    {
        mini_http::action_OcclusionDetectionConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
#endif
#ifdef _SUPPORT_AUDIODETECTION_
    else if (mini_http::AST_SDALARM == pTask->pgType)
    {
        mini_http::action_SoundDetectionConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
#endif
#if defined(_SUPPORT_INT_V3_)
    else if (mini_http::AST_PID == pTask->pgType)
    {
        mini_http::action_PIDConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    else if (mini_http::AST_LCD == pTask->pgType)
    {
        mini_http::action_LCDConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    #if !defined(__PLATFORM_NT9856X__)
    else if (mini_http::AST_SOD == pTask->pgType)
    {
        mini_http::action_SODConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    #endif
    else if (mini_http::AST_PD == pTask->pgType)
    {
        mini_http::action_PDConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    else if (mini_http::AST_FD== pTask->pgType)
    {
        mini_http::action_FDConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    else if (mini_http::AST_CC == pTask->pgType)
    {
        mini_http::action_CCConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
#if !defined(_SUPPORT_INT_V3_)
    else if (mini_http::AST_IntelligentAnalysis == pTask->pgType)
    {
        mini_http::action_IntelligentAnalysis(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#else
    else if (mini_http::AST_HM == pTask->pgType)
    {
        mini_http::action_HMConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip,  pTask->sid, pTask->type);
    }
    #if !defined(__PLATFORM_NT9856X__)
    else if (mini_http::AST_CD == pTask->pgType)
    {
        mini_http::action_CDConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip,  pTask->sid, pTask->type);
    }
    else if (mini_http::AST_QD == pTask->pgType)
    {
        mini_http::action_QDConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    else if (mini_http::AST_LPD == pTask->pgType)
    {
        mini_http::action_LPDConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    #endif
#ifdef _SUPPORT_AUDIODETECTION_
    else if (mini_http::AST_RSD == pTask->pgType)
    {
        mini_http::action_RSDConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
#endif
    else if (mini_http::AST_Intrusion == pTask->pgType)
    {
        mini_http::action_IntrusionConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    else if (mini_http::AST_RegionEntrance == pTask->pgType)
    {
        mini_http::action_RegionEntranceConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    else if (mini_http::AST_RegionExiting == pTask->pgType)
    {
        mini_http::action_RegionExitingConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    #if !defined(__PLATFORM_NT9856X__)
    else if (mini_http::AST_AIFuncSchedule == pTask->pgType)
    {
        mini_http::action_AIFuncSchdule(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    #endif
	else if (mini_http::AST_ChnSmart == pTask->pgType)
    {
        mini_http::action_ChnSmartConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
	else if (mini_http::AST_EventMenuSetting == pTask->pgType)
    {
        mini_http::action_EventSettingMenuConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#ifdef _SUPPORT_THERMAL_
    else if (mini_http::AST_EventMenuArea == pTask->pgType)
    {
        mini_http::action_EventAreaConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#endif
	else if (mini_http::AST_EventMenuPlan == pTask->pgType)
    {
        mini_http::action_EventPlanMenuConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_EventMenuLink == pTask->pgType)
    {
        mini_http::action_EventLinkMenuConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#endif
#endif
#ifdef _SUPPORT_THERMAL_
    else if (mini_http::AST_FIRE == pTask->pgType)
    {
        mini_http::action_FireDetectionConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_MEASURE == pTask->pgType)
    {
        mini_http::action_MeasurementConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_RULES == pTask->pgType)
    {
        mini_http::action_MeasurementRulesConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_TFuncSchedule == pTask->pgType)
    {
        mini_http::action_ThermalFuncSchdule(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if(mini_http::AST_MesureTempByPos == pTask->pgType)
    {
        mini_http::action_PreviewMeasurementTempByPosConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_InfraredCorr == pTask->pgType)
    {
        mini_http::action_infraredCorrControlConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#endif
    else if (mini_http::AST_AutoReboot == pTask->pgType)
    {
        mini_http::action_autoRebootConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_DeviceReboot == pTask->pgType)
    {
        mini_http::action_DeviceReboot(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_DiskManage == pTask->pgType) // Storage
    {
        mini_http::action_diskConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_DiskFormat == pTask->pgType)
    {
        mini_http::action_diskFormat(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#ifdef _SUPPORT_CLOUDSTORAGE_
    else if (mini_http::AST_SharedCloudConfig == pTask->pgType)
    {
        mini_http::action_cloudConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#endif
    else if (mini_http::AST_AudioManage == pTask->pgType)
    {
        mini_http::action_audioConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_ScheduleTemplate == pTask->pgType)
    {
        mini_http::action_schedulesTemplate(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip,  pTask->sid,  pTask->type);
    }
    else if (mini_http::AST_IOSchedule == pTask->pgType)
    {
        mini_http::action_IOSchedulesConfig("IO", pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    else if (mini_http::AST_RecordSchedule == pTask->pgType) // Schedules
    {
        mini_http::action_schedulesConfig("Record", pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip,  pTask->sid, pTask->type);
    }
#ifdef _SUPPORT_SDCAPTURE_
    else if (mini_http::AST_Capture == pTask->pgType)
    {
        mini_http::action_captureConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#endif
    else if (mini_http::AST_CaptureSchedule == pTask->pgType)
    {
        mini_http::action_schedulesConfig("Capture", pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid,  pTask->type);
    }
    else if (mini_http::AST_EmailSchedule == pTask->pgType)
    {
        mini_http::action_EmailSchedulesConfig("Email", pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip,  pTask->sid, pTask->type);
    }
	else if (mini_http::AST_DisarmingSchedule == pTask->pgType)
    {
        mini_http::action_DisarmingSchedulesConfig("Disarming", pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip,  pTask->sid, pTask->type);
    }
    else if (mini_http::AST_IntelligentSchedule == pTask->pgType)
    {
        mini_http::action_schedulesConfig("Intelligent", pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip,  pTask->sid, pTask->type);
    }
    else if (mini_http::AST_AISchedule == pTask->pgType)
    {
        mini_http::action_schedulesConfig("AI", pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip,  pTask->sid, pTask->type);
    }
    else if (mini_http::AST_DeterrenceSchedule == pTask->pgType)
    {
        mini_http::action_schedulesConfig("Deterrence", pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip,  pTask->sid, pTask->type);
    }
    else if (mini_http::AST_PTZSchedule == pTask->pgType)
    {
        mini_http::action_schedulesConfig("PTZ", pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip,  pTask->sid, pTask->type);
    }
    else if (mini_http::AST_AlarmSchedule == pTask->pgType)
    {
        mini_http::action_schedulesConfig("Alarm", pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip,  pTask->sid, pTask->type);
    }
    else if (mini_http::AST_PicSearch == pTask->pgType)
    {
        mini_http::action_searchPicture(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_RecordConfig == pTask->pgType)
    {
        mini_http::action_recordConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_SysFactoryReset == pTask->pgType)
    {
        mini_http::action_factoryReset(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_ImportExportParam == pTask->pgType)
    {
        mini_http::action_ImportExportParamManagement(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#ifdef __RS_DOME__
    else if (mini_http::AST_PtzConfig == pTask->pgType)
    {
        mini_http::action_PTZConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_PTZLinkageNVRConfig == pTask->pgType)
    {
        mini_http::action_PTZLinkageNVRConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#endif
    else if (mini_http::AST_PtzControl == pTask->pgType)
    {
        mini_http::action_ptzControl(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    else if (mini_http::AST_CloudUpgrade == pTask->pgType)
    {
        mini_http::action_CloudUpgrade(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_MonthSearch == pTask->pgType)
    {
        mini_http::action_searchMonth(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_GetDevInfo == pTask->pgType)
    {
        mini_http::res_getDeviceInfo(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    else if (mini_http::AST_FtpUpgrade == pTask->pgType)
    {
        mini_http::action_ftpUpgradeHandle(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type, true);
    }
    else if (mini_http::AST_HttpUpgrade == pTask->pgType)
    {
        mini_http::action_ftpUpgradeHandle(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type, false);
    }
    else if (mini_http::AST_DefoggingFan == pTask->pgType)
    {
#ifdef __RS_DOME__
        mini_http::action_defoggingFanConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
#endif
    }
    // BEIJING_SMART
#if defined(_SUPPORT_INT_V3_) && defined(_SUPPORT_BEIJING_SMART_)
    else if (mini_http::AST_OPD == pTask->pgType)
    {
        mini_http::action_OPDConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_SVD == pTask->pgType)
    {
        mini_http::action_SVDConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_FDD == pTask->pgType)
    {
        mini_http::action_FDDConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_BBD == pTask->pgType)
    {
        mini_http::action_BBDConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#endif
    else if (mini_http::AST_TagSearch == pTask->pgType)
    {
        mini_http::action_searchTag(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_TRANSKEY == pTask->pgType)
    {
        mini_http::action_transkey(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_AlarmLinkageSchedule == pTask->pgType)
    {
        mini_http::action_AlarmLinkageSchedule(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_DeveloperMode == pTask->pgType)
    {
        mini_http::action_DevelopMode(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    else if (mini_http::AST_SensorDebug == pTask->pgType)
    {
        mini_http::action_SensorDebug(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    else if (mini_http::AST_AlarmVoice == pTask->pgType)
    {
        mini_http::action_VoiceAlarmConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    else if (mini_http::AST_AlarmVoiceFile == pTask->pgType)
    {
        mini_http::action_VoiceAlarmFileConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_DisarmingAlarm == pTask->pgType)
    {
        mini_http::action_DisarmingAlarmConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_DeleteVoiceFile == pTask->pgType)
    {
        mini_http::action_DeleteVoiceAlarmFile(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#ifdef __RS_DOME__
    else if (mini_http::AST_Tracking == pTask->pgType)
    {
        mini_http::action_AutoTrack(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_PtzFuncSchedule == pTask->pgType)
    {
        mini_http::action_PtzFuncSchedule(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#endif

#ifdef _SUPPORT_EVENTPUSH_
    else if (mini_http::AST_EventMotion == pTask->pgType)
    {
        mini_http::action_EventPushConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#endif
#if defined(_SUPPORT_COLLECTVOICE_)
    else if (mini_http::AST_TestVoice == pTask->pgType)
    {
        mini_http::action_VoiceTestConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_ImportVoiceFile == pTask->pgType)
    {
        mini_http::action_ImportVoiceTestFile(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_ExportVoiceFile == pTask->pgType)
    {
        mini_http::action_ExportVoiceTestFile(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_PlayVoiceFile == pTask->pgType)
    {
        mini_http::action_PlayVoiceTestFile(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_DeleVoiceFile == pTask->pgType)
    {
        mini_http::action_DeleteVoiceTestFile(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_CheckVoiceFile == pTask->pgType)
    {
        mini_http::action_CheckVoiceTestFile(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_collectVoiceFile == pTask->pgType)
    {
        mini_http::action_CollectVoiceTestFile(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#endif
#ifdef _SUPPORT_NETWORK_IEEE8021X_
    else if (mini_http::AST_IEEE8021x == pTask->pgType)
    {
        mini_http::action_IEEE8021xConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#endif
    else if (mini_http::AST_Disarm == pTask->pgType)
    {
        mini_http::action_DisarmConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_LogCollection == pTask->pgType)
    {
        mini_http::action_NowPackUploadConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_LOGCollectionfile == pTask->pgType)
    {
        mini_http::action_LoguploadfileConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if(mini_http::AST_VoicePrompts == pTask->pgType)
	{
		mini_http::apiVoicePromptsSendData(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
	}
    else if(mini_http::AST_LinkageSet == pTask->pgType)
	{
		mini_http::action_TakeoverLinkageConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);	
	}
#ifdef _SUPPORT_RS_CLOUD_
    else if(mini_http::AST_CloudService == pTask->pgType)
	{
		mini_http::action_CloudService(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);	
	}
#endif
	else if (mini_http::AST_PreviewChannelControl == pTask->pgType)
    {
        mini_http::action_PreviewChannelControl(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#ifdef _SUPPORT_DEVICE_PTZ_CONSUMER_
	else if (mini_http::AST_Panorama == pTask->pgType)
    {
        mini_http::action_panorama(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#endif
    else if (mini_http::AST_RegionFocus == pTask->pgType)
    {
        mini_http::action_RegionFocus(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
	else if (mini_http::AST_Snapshot == pTask->pgType)
    {
        mini_http::action_Snapshot(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#ifdef __PLATFORM_NT9853X__
    else if (mini_http::AST_FisheyeHwDecode == pTask->pgType)
    {
        mini_http::action_FisheyeHwDecodeConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_FisheyePtz == pTask->pgType)
    {
        mini_http::action_FisheyePtzConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
	else if (mini_http::AST_AuthenticationSettings == pTask->pgType)
    {
        mini_http::action_AuthenticationSettings(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    else if (mini_http::AST_DoorParameters == pTask->pgType)
    {
        mini_http::action_DoorParameters(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    else if (mini_http::AST_RS485 == pTask->pgType)
    {
        mini_http::action_RS485(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    else if (mini_http::AST_WiegandSettings == pTask->pgType)
    {
        mini_http::action_WiegandSettings(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid, pTask->type);
    }
    else if (mini_http::AST_PreviewCalibration == pTask->pgType)
    {
        mini_http::action_PreviewCalibrationConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_DoorControlStatus == pTask->pgType)
    {
        mini_http::action_DoorControlStatusConfig(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_AccessUserInfo == pTask->pgType)
    {
        mini_http::action_UserInformation(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_CardType == pTask->pgType)
    {
        mini_http::action_CardType(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
    else if (mini_http::AST_CardSetting == pTask->pgType)
    {
        mini_http::action_CardSetting(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }
#endif

    if (pTask->type == mini_http::ACTION_SET)
    {
        auto it = MainThread::Instance()->m_mapNVRSid.find(pTask->sid);
        if (it == MainThread::Instance()->m_mapNVRSid.end())
        {
            ApiSessionManage::instanc()->pushSubscription(pTask->pgType);
        }
        else
        {
#if defined(_SDK_NT98529_) || defined(_SDK_SC30KQ_128M_)
            if (mini_http::AST_PID == pTask->pgType || mini_http::AST_LCD == pTask->pgType ||
                mini_http::AST_SOD == pTask->pgType || mini_http::AST_PD == pTask->pgType ||
                mini_http::AST_FD == pTask->pgType || mini_http::AST_CC == pTask->pgType ||
                mini_http::AST_HM == pTask->pgType || mini_http::AST_CD == pTask->pgType ||
                mini_http::AST_QD == pTask->pgType || mini_http::AST_LPD == pTask->pgType ||
                mini_http::AST_Intrusion == pTask->pgType || mini_http::AST_RegionEntrance == pTask->pgType ||
                mini_http::AST_RegionExiting == pTask->pgType || mini_http::AST_Motion == pTask->pgType ||
                mini_http::AST_ODALARM == pTask->pgType || mini_http::AST_ChnSmart == pTask->pgType || \
                mini_http::AST_EventMenuSetting == pTask->pgType)
            {
                ApiSessionManage::instanc()->pushSubscription(pTask->pgType);
            }
#endif

#if defined(_SDK_NT98525_)
            if (mini_http::AST_RTMP == pTask->pgType)
            {
                ApiSessionManage::instanc()->pushSubscription(pTask->pgType);
            }
#endif
			if(pIpcJParmManage().getFuncSwitch()->CGJFlag)
			{
				if(mini_http::AST_VideoCover == pTask->pgType)
				{
					ApiSessionManage::instanc()->pushSubscription(pTask->pgType);
				}
			}

        }
    }

    return 0;
}

//****************************Alarm Report*********************************
void AlarmEventTimer::AddMsgTask(const hl::json::shared_value v, const web::reply_handle_type &handle,
                                 const std::string &user_name, const std::string &remoteip, const std::string &sid)
{
    MsgTask *ptmpMsgTask = new MsgTask();
    ptmpMsgTask->sV = v;
    ptmpMsgTask->taskHandle = handle;
    ptmpMsgTask->user_name = user_name;
    ptmpMsgTask->remoteip = remoteip;
    ptmpMsgTask->sid = sid;
    addTask(ptmpMsgTask);
}

int AlarmEventTimer::processTask(Task *t)
{
    MsgTask *pTask = (MsgTask *)t;
    mini_http::action_eventCheck(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid);
    return 0;
}

AlarmEventTimer::~AlarmEventTimer()
{
}

//****************************AI Report*********************************
void AIEventTimer::AddMsgTask(const hl::json::shared_value v, const web::reply_handle_type &handle,
                              const std::string &user_name, const std::string &remoteip, const string &sid, unsigned int taskType)
{
    MsgTask *ptmpMsgTask = new MsgTask();
    ptmpMsgTask->sV = v;
    ptmpMsgTask->taskHandle = handle;
    ptmpMsgTask->user_name = user_name;
    ptmpMsgTask->remoteip = remoteip;
    ptmpMsgTask->sid = sid;
    ptmpMsgTask->taskType = taskType;

    addTask(ptmpMsgTask);
}

int AIEventTimer::processTask(Task *t)
{
    MsgTask *pTask = (MsgTask *)t;

    switch (pTask->taskType)
    {
    case 1: 
#ifdef _SUPPORT_INT_V3_
        mini_http::action_AI_takeAlarm(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid);
#endif
        break;
    case 2:
        mini_http::action_ptz_EventControlProgress(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid);
        break;
    default:
        DEBUG("unknow AIEventTime task!!!");
        break;
    }

    return 0;
}

AIEventTimer::~AIEventTimer()
{
    DEBUG(" AIEventTimer::~AIEventTimer called!!!");
}

//****************************AI Report*********************************
void PTZEventTimer::AddMsgTask(const hl::json::shared_value v, const web::reply_handle_type &handle,
                               const std::string &user_name, const std::string &remoteip, const string &sid)
{
    MsgTask *ptmpMsgTask = new MsgTask();
    ptmpMsgTask->sV = v;
    ptmpMsgTask->taskHandle = handle;
    ptmpMsgTask->user_name = user_name;
    ptmpMsgTask->remoteip = remoteip;
    ptmpMsgTask->sid = sid;

    addTask(ptmpMsgTask);
}

int PTZEventTimer::processTask(Task *t)
{
    MsgTask *pTask = (MsgTask *)t;

    mini_http::action_ptz_EventControlProgress(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->sid);
    return 0;
}

PTZEventTimer::~PTZEventTimer()
{
    DEBUG(" PtzEventTimer::~PtzEventTimer called!!!");
}

//****************************Snap*********************************
void SnapTimer::AddMsgTask(const hl::json::shared_value v, const web::reply_handle_type &handle,
                           const std::string &user_name, const std::string &remoteip, const string &sid, mini_http::ACTION_TYPE type, mini_http::API_SETTING_TYPE_E pgType)
{
    MsgTask *ptmpMsgTask = new MsgTask();
    ptmpMsgTask->sV = v;
    ptmpMsgTask->taskHandle = handle;
    ptmpMsgTask->user_name = user_name;
    ptmpMsgTask->remoteip = remoteip;
    ptmpMsgTask->sid = sid;
    ptmpMsgTask->pgType = pgType;
    ptmpMsgTask->type = type;

    addTask(ptmpMsgTask);
}

int SnapTimer::processTask(Task *t)
{
    MsgTask *pTask = (MsgTask *)t;

    if (mini_http::AST_Snapshot == pTask->pgType)
    {
        mini_http::action_Snapshot(pTask->sV.access(), pTask->taskHandle, pTask->user_name, pTask->remoteip, pTask->type);
    }

    return 0;
}

SnapTimer::~SnapTimer()
{
    DEBUG(" SnapTimer::~SnapTimer called!!!");
}

//****************************Session Management*********************************
ApiSessionManage::ApiSessionManage() : TaskQueue(20)
{
    _devReboot = 0;
    rs_memset_s(_ptzCtrlCommand, sizeof(_ptzCtrlCommand), -1, sizeof(_ptzCtrlCommand));
    _hddfmtResult = 0;
    _hddfmtStatus = 0;
    m_tsec_new = 0;
    m_tsec_old = 0;
    m_tsec_first = 1;
    _ioManulflag = 0;
	m_Imageoperation = 0;

    InitSubscribeApiVec();
    InitManualFlag();
}

ApiSessionManage::~ApiSessionManage()
{
}


void mini_http::expiredNotify_CB(const std::string &sid)
{
	HTTP_API_CALL_DBG
    if (sid.empty() || !ApiSessionManage::instanc()->isSessionExist(sid))
    {
        return;
    }

    newEventManage::instance().release(sid);
    ApiSessionManage::instanc()->AddMsgTask(sid);
}

void ApiSessionManage::InitSubscribeApiVec()
{
    m_mSupportSubscribeApi.insert(make_pair(mini_http::AST_MainStreamConfig, "StreamConfig/MainStream/"));
    m_mSupportSubscribeApi.insert(make_pair(mini_http::AST_SubStreamConfig, "StreamConfig/SubStream/"));
    m_mSupportSubscribeApi.insert(make_pair(mini_http::AST_MobileStreamConfig, "StreamConfig/MobileStream/"));
    m_mSupportSubscribeApi.insert(make_pair(mini_http::AST_EventStreamConfig, "StreamConfig/EventStream/"));
    m_mSupportSubscribeApi.insert(make_pair(mini_http::AST_AudioManage, "DeviceConfig/Audio/"));
    m_mSupportSubscribeApi.insert(make_pair(mini_http::AST_FloodLightSchedule, "AlarmConfig/Deterrence/"));
    m_mSupportSubscribeApi.insert(make_pair(mini_http::AST_ImageCtrl, "ChannelConfig/ImageControl/"));
    m_mSupportSubscribeApi.insert(make_pair(mini_http::AST_EventMenuSetting, "Event/SettingConfig/"));
}

void ApiSessionManage::InitManualFlag()
{
	m_ManualFlag.insert(make_pair("floodlight", 0));
	m_ManualFlag.insert(make_pair("enforcerlight", 0));
	m_ManualFlag.insert(make_pair("siren", 0));
	m_ManualFlag.insert(make_pair("IO", 0));
    m_ManualFlag.insert(make_pair("privatemode", 0));
}

int ApiSessionManage::register_session_exit_callback(const std::string sid)
{
    std::map<std::string, SessionInfo_t *>::iterator iter;
    if (sid.empty())
    {
        return -1;
    }

    iter = m_SessionManageList.find(sid);
    if (iter == m_SessionManageList.end())
    {
        return 0;
    }

    if (iter->second->bUse == false)
    {
        iter->second->bUse = true;
        iter->second->scope = web::login::get_scope();
        hl::expiration::get(iter->second->scope, sid, iter->second->nid, HL_STRAND_BIND(&mini_http::expiredNotify_CB, sid));
    }

    return 0;
}

int ApiSessionManage::addSidIntoList(int user_id, const std::string sid, SessionInfo_t *ssInfo)
{
    if (sid.empty() || ssInfo == NULL)
    {
        return -1;
    }

    m_mgrlock.lock();
    std::map<std::string, SessionInfo_t *>::iterator iter;
    iter = m_SessionManageList.find(sid);
    if (iter != m_SessionManageList.end())
    {
        m_mgrlock.unlock();
        return 0;
    }

    SessionInfo_t *tmpssInfo = new SessionInfo_t();
    tmpssInfo->scope = ssInfo->scope;
    tmpssInfo->nid = ssInfo->nid;
    tmpssInfo->user_id = user_id;
    tmpssInfo->sessionId = sid;
    tmpssInfo->bUse = false;
    tmpssInfo->userData = ssInfo->userData;
    tmpssInfo->f_nvrdev = ssInfo->f_nvrdev ? true : false;
    tmpssInfo->is_newschedule = false;

    tmpssInfo->start();
    m_SessionManageList.insert(std::map<std::string, SessionInfo_t *>::value_type(sid, tmpssInfo));
    std::string userID = boost::to_string(tmpssInfo->user_id);

    hl::expiration::get(tmpssInfo->scope, sid, tmpssInfo->nid, HL_STRAND_BIND(&mini_http::expiredNotify_CB, sid)); // lwl
    api_heartbeat::instance().login(sid, userID);                                                                  // lwl

    newEventManage::instance().CreRecList(sid); 

    m_mgrlock.unlock();

    int ret = register_session_exit_callback(sid);

    return ret;
}

void ApiSessionManage::removeSidFromList(const std::string sid)
{
    if (sid.empty() || judgeSidDestroy(sid))
    {
        return;
    }

    addSidIntoDelSet(sid);

    m_mgrlock.lock();
    std::map<std::string, SessionInfo_t *>::iterator iter;

    iter = m_SessionManageList.find(sid);
    if (iter != m_SessionManageList.end())
    {
        iter->second->bUse = false;
        api_heartbeat::instance().logout(sid);
        auto it = MainThread::Instance()->m_mapNVRSid.find(sid);
        if (it != MainThread::Instance()->m_mapNVRSid.end())
        {
            MainThread::Instance()->m_mapNVRSid.erase(it);
        }

        delete (iter->second);
        m_SessionManageList.erase(iter);
    }

    m_mgrlock.unlock();
    delSidIntoDelSet(sid);
}

int ApiSessionManage::sessionLogin(int user_id, const std::string &sid, SessionInfo_t *ssInfo)
{
    if (sid.empty() || judgeSidDestroy(sid))
    {
        return -1;
    }

    SessionInfo_t tmpssInfo;
    if (ssInfo != NULL)
    {
        tmpssInfo = *ssInfo;
    }

    int ret = addSidIntoList(user_id, sid, &tmpssInfo);

    return ret;
}

int ApiSessionManage::getUserData(const std::string &sid, UserData_t &userData)
{
    SessionInfo_t *pSessinfo = NULL;

    if (sid.empty() || judgeSidDestroy(sid))
    {
        return -1;
    }

    modCommon::AutoLock tauto(m_mgrlock); 
    pSessinfo = getSessInfo(sid);
    if (NULL == pSessinfo)
    {
        return -2;
    }

    if (EOK != memcpy_s(&userData, sizeof(userData), &pSessinfo->userData, sizeof(pSessinfo->userData)))
    {
        return -3;
    }

    return 0;
}

int ApiSessionManage::updateUserData(const std::string &sid, UserData_t *userData)
{
    SessionInfo_t *pSessinfo = NULL;

    if (sid.empty() || userData == NULL || judgeSidDestroy(sid))
    {
        return -1;
    }

    modCommon::AutoLock tauto(m_mgrlock); 
    pSessinfo = getSessInfo(sid);
    if (NULL == pSessinfo)
    {
        return -2;
    }

    rs_memcpy_s(&pSessinfo->userData, sizeof(pSessinfo->userData), userData, sizeof(pSessinfo->userData));
    if (NULL == &pSessinfo->userData)
    {
        return -3;
    }

    return 0;
}

bool ApiSessionManage::isSessionExist(const std::string &sid)
{
    SessionInfo_t *pSessinfo = NULL;

    if (sid.empty() || judgeSidDestroy(sid))
    {
        return false;
    }

    modCommon::AutoLock tauto(m_mgrlock); 
    pSessinfo = getSessInfo(sid);
    if (NULL == pSessinfo)
    {
        return false;
    }

    return true;
}

bool ApiSessionManage::getSessionDevType(const std::string &sid)
{
    SessionInfo_t *pSessinfo = NULL;

    if (sid.empty() || judgeSidDestroy(sid))
    {
        return false;
    }

    modCommon::AutoLock tauto(m_mgrlock); 
    pSessinfo = getSessInfo(sid);
    if (NULL != pSessinfo)
    {
        return pSessinfo->f_nvrdev;
    }

    return false;
}

bool ApiSessionManage::getSessionScheType(const std::string &sid)
{
    SessionInfo_t *pSessinfo = NULL;

	if(sid == PASSTHOUGH_SID)
	{
		return true;
	}

    if (sid.empty() || judgeSidDestroy(sid))
    {
        return false;
    }

    modCommon::AutoLock tauto(m_mgrlock); 
    pSessinfo = getSessInfo(sid);
    if (NULL != pSessinfo)
    {
        return pSessinfo->is_newschedule;
    }

    return false;
}

void ApiSessionManage::setSessionScheType(const std::string &sid, bool scheduletype)
{
    SessionInfo_t *pSessinfo = NULL;

    if (sid.empty() || judgeSidDestroy(sid))
    {
        return ;
    }

    modCommon::AutoLock tauto(m_mgrlock); 
    pSessinfo = getSessInfo(sid);
    if (NULL != pSessinfo)
    {
        pSessinfo->is_newschedule = scheduletype;
    }
}

int ApiSessionManage::setUserIntData(const std::string& sid, int setVal, SessUserDataType ty, int s32Chn)
{
    SessionInfo_t *pSessinfo = NULL;

    if (sid.empty() || judgeSidDestroy(sid))
    {
        return -1;
    }

    modCommon::AutoLock tauto(m_mgrlock); 
    pSessinfo = getSessInfo(sid);
    if (NULL == pSessinfo)
    {
        return -2;
    }

    switch (ty)
    {
    case SUDT_PTZ_isCalibration:
        pSessinfo->_ptzIsCalibration[s32Chn] = setVal;
        break;
    case SUDT_STREAM_maxBitrate:
        pSessinfo->_streamMaxBitrate = setVal;
        break;
    case SUDT_PTZ_ptzProcessChn:
        pSessinfo->_ptzProcessChn = setVal;
        break;
    default:
        return -3;
    }

    return 0;
}

int ApiSessionManage::getUserIntData(const std::string &sid, int &val, int defval, SessUserDataType ty, int s32Chn)
{
    SessionInfo_t *pSessinfo = NULL;

    val = defval;
    if (sid.empty() || judgeSidDestroy(sid))
    {
        return -1;
    }

    modCommon::AutoLock tauto(m_mgrlock); 
    pSessinfo = getSessInfo(sid);
    if (NULL == pSessinfo)
    {
        return -2;
    }

    switch (ty)
    {
    case SUDT_PTZ_isCalibration:
        val = pSessinfo->_ptzIsCalibration[s32Chn];
        break;
    case SUDT_STREAM_maxBitrate:
        val = pSessinfo->_streamMaxBitrate;
        break;
    case SUDT_PTZ_ptzProcessChn:
        val = pSessinfo->_ptzProcessChn;
        break;
    default:
        return -3;
    }

    return 0;
}

int ApiSessionManage::getSessionPtzReaderInfo(const std::string &sid, unsigned int &readIndex, unsigned int &readPos)
{
    SessionInfo_t *pSessinfo = NULL;
    if (sid.empty() || judgeSidDestroy(sid))
    {
        return -1;
    }

    modCommon::AutoLock tauto(m_mgrlock); 
    pSessinfo = getSessInfo(sid);
    if (NULL == pSessinfo)
    {
        return -2;
    }

    readIndex = pSessinfo->_ptzCtrlReadId;
	readPos = pSessinfo->_ptzCtrlReadPos;
    return 0;
}

int ApiSessionManage::setSessionPtzReaderInfo(const std::string& sid, unsigned int readIndex, unsigned int readPos)
{
    SessionInfo_t *pSessinfo = NULL;
    if (sid.empty() || judgeSidDestroy(sid))
    {
        return -1;
    }

    modCommon::AutoLock tauto(m_mgrlock); 
    pSessinfo = getSessInfo(sid);
    if (NULL == pSessinfo)
    {
        return -2;
    }

    pSessinfo->_ptzCtrlReadId = readIndex;
	pSessinfo->_ptzCtrlReadPos = readPos;
    return 0;
}

int ApiSessionManage::pushAPITaskList(const hl::json::shared_value v, const web::reply_handle_type &handle,
                                      const string user_name, const string remoteip, mini_http::ACTION_TYPE type,
                                      mini_http::API_SETTING_TYPE_E pgType, const string sid, bool chkFrequecy)
{
    SessionInfo_t *pSessinfo = NULL;

    if (sid.empty() || judgeSidDestroy(sid))
    {
        mini_http::reqDataParseFailed(handle);
        return -1;
    }

    modCommon::AutoLock tauto(m_mgrlock); 
    pSessinfo = getSessInfo(sid);
    if (NULL == pSessinfo)
    {
        mini_http::reqDataParseFailed(handle);
        return -2;
    }

    pSessinfo->apiTaskQueue->AddMsgTask(v, handle, user_name, remoteip, type, pgType, sid, chkFrequecy);
    return 0;
}

int ApiSessionManage::pushAlarmEventList(const hl::json::shared_value v, const web::reply_handle_type &handle, const string user_name, const string remoteip, const string sid)
{
    SessionInfo_t *pSessinfo = NULL;

    if (sid.empty() || judgeSidDestroy(sid))
    {
        mini_http::reqDataParseFailed(handle);
        return -1;
    }

    modCommon::AutoLock tauto(m_mgrlock); 
    pSessinfo = getSessInfo(sid);
    if (NULL == pSessinfo)
    {
        mini_http::reqDataParseFailed(handle);
        return -2;
    }

    pSessinfo->alarmEventTimer->AddMsgTask(v, handle, user_name, remoteip, sid);

    return 0;
}

int ApiSessionManage::pushAIorPtzEventList(const hl::json::shared_value v, const web::reply_handle_type &handle, const std::string user_name,
                                           const std::string remoteip, const std::string sid, unsigned int eventType)
{
    SessionInfo_t *pSessinfo = NULL;

    if (sid.empty() || judgeSidDestroy(sid))
    {
        mini_http::reqDataParseFailed(handle);
        return -1;
    }

    modCommon::AutoLock tauto(m_mgrlock); 

    pSessinfo = getSessInfo(sid);
    if (NULL == pSessinfo)
    {
        mini_http::reqDataParseFailed(handle);
        return -2;
    }

    pSessinfo->aiEventTimer->AddMsgTask(v, handle, user_name, remoteip, sid, eventType);

    return 0;
}

int ApiSessionManage::pushPtzEventList(const hl::json::shared_value v, const web::reply_handle_type &handle, const std::string user_name,
                                       const std::string remoteip, const std::string sid)
{
    SessionInfo_t *pSessinfo = NULL;

    if (sid.empty() || judgeSidDestroy(sid))
    {
        mini_http::reqDataParseFailed(handle);
        return -1;
    }

    modCommon::AutoLock tauto(m_mgrlock); 

    pSessinfo = getSessInfo(sid);
    if (NULL == pSessinfo)
    {
        mini_http::reqDataParseFailed(handle);
        return -2;
    }

    pSessinfo->ptzEventTimer->AddMsgTask(v, handle, user_name, remoteip, sid);

    return 0;
}

int ApiSessionManage::pushSnapList(const hl::json::shared_value v, const web::reply_handle_type &handle, const std::string user_name,
                                   const std::string remoteip, const std::string sid, mini_http::ACTION_TYPE type, mini_http::API_SETTING_TYPE_E pgType)
{
    SessionInfo_t *pSessinfo = NULL;

    if (sid.empty() || judgeSidDestroy(sid))
    {
        mini_http::reqDataParseFailed(handle);
        return -1;
    }

    modCommon::AutoLock tauto(m_mgrlock); 

    pSessinfo = getSessInfo(sid);
    if (NULL == pSessinfo)
    {
        mini_http::reqDataParseFailed(handle);
        return -2;
    }

    pSessinfo->snapTimer->AddMsgTask(v, handle, user_name, remoteip, sid, type, pgType);

    return 0;
}

bool ApiSessionManage::judgeSessionFrequecy(const string sid, bool special)
{
    SessionInfo_t *pSessinfo = NULL;

    if (sid.empty() || judgeSidDestroy(sid))
    {
        return false;
    }

    pSessinfo = getSessInfo(sid);
    if (NULL == pSessinfo)
    {
        return false;
    }

    return pSessinfo->judgeFrenqucy(special);
}

void ApiSessionManage::AddMsgTask(const std::string sid)
{
    if (sid.empty() || !ApiSessionManage::instanc()->isSessionExist(sid))
    {
        return;
    }

    MsgTask *ptmpMsgTask = new MsgTask();
    ptmpMsgTask->session_id = sid;

    addTask(ptmpMsgTask);
}

void ApiSessionManage::AddMsgTask(TaskQueue *s)
{
    if (!s)
    {
        return;
    }

    MsgTask *ptmpMsgTask = new MsgTask(External_Sessionid);
    ptmpMsgTask->pSession = s;
    addTask(ptmpMsgTask);
}

int ApiSessionManage::processTask(Task *t)
{
    MsgTask *pTask = (MsgTask *)t;

    if (pTask->task_type == Internal_Sessionid)
    {
        std::map<std::string, SessionInfo_t *>::iterator iter;
        iter = m_SessionManageList.find(pTask->session_id);
        if (iter == m_SessionManageList.end())
        {
            return 0;
        }

        SessionInfo_t *pMsg = iter->second;
        hl::expiration::erase_notify(pMsg->scope, pTask->session_id, pMsg->nid);
        // mini_http::apiEmailTest->stopTest(pTask->session_id);
        removeSidFromList(pTask->session_id);
    }
    else if (pTask->task_type == External_Sessionid)
    {
        pTask->destroyExSessionid();
    }

    return 0;
}

void ApiSessionManage::setDevReboot(unsigned char setval)
{
    modCommon::AutoLock tauto(m_mreboot_lock);
    _devReboot = setval;
}

unsigned char ApiSessionManage::getDevReboot()
{
    modCommon::AutoLock tauto(m_mreboot_lock);
    unsigned char tval = 0;

    tval = _devReboot;
    return tval;
}

void ApiSessionManage::setPtzCtrlCommand(int s32Chn, const std::string &sid, int cmd)
{
    if (sid.empty() || judgeSidDestroy(sid))
    {
        return;
    }
    modCommon::AutoLock tauto(m_mgrlock);
    _ptzCtrlCommand[s32Chn] = cmd;
}

int ApiSessionManage::getPtzCtrlCommand(int s32Chn, const std::string &sid)
{
    if (sid.empty() || judgeSidDestroy(sid))
    {
        return -1;
    }
    modCommon::AutoLock tauto(m_mgrlock);
    return _ptzCtrlCommand[s32Chn];
}

void ApiSessionManage::addSidIntoDelSet(const std::string &sid)
{
    modCommon::AutoLock amut(m_sessdel_mut);
    m_SessionDelSet.insert(sid);
}

void ApiSessionManage::delSidIntoDelSet(const std::string &sid)
{
    if (m_SessionDelSet.empty())
        return;

    modCommon::AutoLock amut(m_sessdel_mut);
    m_SessionDelSet.erase(sid);
}

bool ApiSessionManage::judgeSidDestroy(const std::string &sid)
{
    std::set<std::string>::iterator it;
    modCommon::AutoLock amut(m_sessdel_mut);

    if (m_SessionDelSet.empty())
        return false;

    it = m_SessionDelSet.find(sid);
    if (it != m_SessionDelSet.end())
    {
        return true;
    }

    return false;
}

void ApiSessionManage::addSidSubscribeApiInfo(const std::string sid, std::vector<std::string> veSubscribeApi)
{
    if (sid.empty() || veSubscribeApi.size() == 0)
    {
        return;
    }

    m_ssa_mutex.lock();
    bool needSubsAllApi = false;
    std::vector<std::string> veAllApi;
    for (int i = 0; i < veSubscribeApi.size(); i++)
    {
        if ("ALL" == veSubscribeApi[i])
        {
            getAllApiVec(veAllApi);
            needSubsAllApi = true;
        }
    }

    std::map<std::string, std::vector<std::string>>::iterator iter;
    iter = m_SessionSubscribeApi.find(sid);
    if (iter != m_SessionSubscribeApi.end())
    {
        std::vector<std::string> veOldSubs = iter->second;
        std::vector<std::string>::iterator it_newSubs, it_oldSubs;
        std::vector<std::string> veNewSubs;
        if (needSubsAllApi)
        {
            veNewSubs.insert(veNewSubs.end(), veAllApi.begin(), veAllApi.end());
        }
        else
        {
            veNewSubs.insert(veNewSubs.end(), veSubscribeApi.begin(), veSubscribeApi.end());
        }

        int isAdd = 0;
        for (it_newSubs = veNewSubs.begin(); it_newSubs != veNewSubs.end(); it_newSubs++)
        {
            for (it_oldSubs = veOldSubs.begin(); it_oldSubs != veOldSubs.end(); it_oldSubs++)
            {
                if (*it_newSubs == *it_oldSubs)
                {
                    isAdd = 0;
                    break;
                }

                isAdd = 1;
            }

            if (isAdd)
            {
                iter->second.push_back(*it_newSubs);
                isAdd = 0;
            }
        }
    }
    else
    {
        if (needSubsAllApi)
        {
            m_SessionSubscribeApi.insert(std::make_pair(sid, veAllApi));
        }
        else
        {
            m_SessionSubscribeApi.insert(std::make_pair(sid, veSubscribeApi));
        }
    }

    m_ssa_mutex.unlock();

    return;
}

void ApiSessionManage::removeSidSubscribeApiInfo(const std::string sid, std::vector<std::string> veSubscribeApi)
{
    if (sid.empty())
    {
        return;
    }

    m_ssa_mutex.lock();
    std::map<std::string, std::vector<std::string>>::iterator iter;
    iter = m_SessionSubscribeApi.find(sid);
    if (iter != m_SessionSubscribeApi.end())
    {
        if (veSubscribeApi.size() > 0)
        {
            std::vector<std::string>::iterator it_unSubs, it_Subs;
            for (it_unSubs = veSubscribeApi.begin(); it_unSubs != veSubscribeApi.end(); it_unSubs++)
            {
                for (it_Subs = iter->second.begin(); it_Subs != iter->second.end(); it_Subs++)
                {
                    if (*it_unSubs == *it_Subs)
                    {
                        iter->second.erase(it_Subs);
                        break;
                    }
                }

                if (*it_unSubs == "ALL")
                {
                    m_SessionSubscribeApi.erase(iter);
                    break;
                }
            }

            if (iter->second.size() < 1)
            {
                m_SessionSubscribeApi.erase(iter);
            }
        }
        else
        {
            m_SessionSubscribeApi.erase(iter);
        }
    }

    m_ssa_mutex.unlock();
    return;
}

void ApiSessionManage::pushSubscription(mini_http::API_SETTING_TYPE_E pgType)
{
    std::vector<std::string> vesubsUrl;
    std::map<mini_http::API_SETTING_TYPE_E, std::string>::iterator iter_supApi;
#if defined(_SDK_NT98529_) || defined(_SDK_SC30KQ_128M_)
    if (mini_http::AST_PID == pgType || mini_http::AST_LCD == pgType ||
        mini_http::AST_SOD == pgType || mini_http::AST_PD == pgType ||
        mini_http::AST_FD == pgType || mini_http::AST_CC == pgType ||
        mini_http::AST_HM == pgType || mini_http::AST_CD == pgType ||
        mini_http::AST_QD == pgType || mini_http::AST_LPD == pgType ||
        mini_http::AST_Intrusion == pgType || mini_http::AST_RegionEntrance == pgType ||
        mini_http::AST_RegionExiting == pgType || mini_http::AST_Motion == pgType ||
        mini_http::AST_ODALARM == pgType || mini_http::AST_ChnSmart == pgType || \
        mini_http::AST_EventMenuSetting == pgType)
    {
        mini_http::API_SETTING_TYPE_E pgTypeArr[] = {mini_http::AST_MainStreamConfig, mini_http::AST_SubStreamConfig, mini_http::AST_MobileStreamConfig};
        for (int i = 0; i < 3; i++)
        {
            iter_supApi = m_mSupportSubscribeApi.find(pgTypeArr[i]);
            if (iter_supApi != m_mSupportSubscribeApi.end())
            {
                std::string subsUrl = iter_supApi->second + "Get";
                vesubsUrl.push_back(subsUrl);

                subsUrl = iter_supApi->second + "Range";
                vesubsUrl.push_back(subsUrl);
            }
        }
    }
#endif

#if defined(_SDK_NT98525_)
    if (mini_http::AST_RTMP == pgType)
    {
        iter_supApi = m_mSupportSubscribeApi.find(mini_http::AST_MainStreamConfig);
        if (iter_supApi != m_mSupportSubscribeApi.end())
        {
            std::string subsUrl = iter_supApi->second + "Get";
            vesubsUrl.push_back(subsUrl);

            subsUrl = iter_supApi->second + "Range";
            vesubsUrl.push_back(subsUrl);
        }
    }
#endif

    if (mini_http::AST_SysFactoryReset == pgType)
    {
        for (iter_supApi = m_mSupportSubscribeApi.begin(); iter_supApi != m_mSupportSubscribeApi.end(); iter_supApi++)
        {
            std::string subsUrl = iter_supApi->second + "Get";
            vesubsUrl.push_back(subsUrl);

            subsUrl = iter_supApi->second + "Range";
            vesubsUrl.push_back(subsUrl);
        }
    }
    else
    {
        iter_supApi = m_mSupportSubscribeApi.find(pgType);
        if (iter_supApi != m_mSupportSubscribeApi.end())
        {
            std::string subsUrl = iter_supApi->second + "Get";
            vesubsUrl.push_back(subsUrl);

#if defined(_SDK_NT98525_)
            if (pgType == mini_http::AST_MainStreamConfig)
            {
                std::string subsUrl = iter_supApi->second + "Range";
                vesubsUrl.push_back(subsUrl);
            }
#endif
        }
    }
	
	if(pIpcJParmManage().getFuncSwitch()->CGJFlag)
	{
		if(mini_http::AST_VideoCover == pgType)
		{
			mini_http::API_SETTING_TYPE_E pgTypeArr[] = {mini_http::AST_MainStreamConfig, mini_http::AST_SubStreamConfig, mini_http::AST_MobileStreamConfig};
			for(int i = 0; i < 3; i++)
			{
				iter_supApi = m_mSupportSubscribeApi.find(pgTypeArr[i]);
				if(iter_supApi != m_mSupportSubscribeApi.end())
				{
					std::string subsUrl = iter_supApi->second + "Get";
					vesubsUrl.push_back(subsUrl);

					subsUrl = iter_supApi->second + "Range";
					vesubsUrl.push_back(subsUrl);
				}
			}
		}
	}

    if (mini_http::AST_ImageCtrl != pgType)
    {
        writeSubscriptionAlarmIntoList(vesubsUrl);
    }
}

void ApiSessionManage::writeSubscriptionAlarmIntoList(std::vector<std::string> vesubsUrl)
{
    m_NotifyApi.clear();
    std::map<std::string, std::vector<std::string>>::iterator iter_subsApi;
    for (iter_subsApi = m_SessionSubscribeApi.begin(); iter_subsApi != m_SessionSubscribeApi.end(); iter_subsApi++)
    {
        std::vector<std::string> veSubsApi_temp = iter_subsApi->second;
        std::vector<std::string> veNotifyApi;
        std::vector<std::string>::iterator iter_temp;
        for (iter_temp = veSubsApi_temp.begin(); iter_temp != veSubsApi_temp.end(); iter_temp++)
        {
            for (int i = 0; i < vesubsUrl.size(); i++)
            {
                if (vesubsUrl[i] == *iter_temp)
                {
                    veNotifyApi.push_back(*iter_temp);
                }
            }
        }
        m_NotifyApi.insert(make_pair(iter_subsApi->first, veNotifyApi));
    }

    ALARM_INFO_S stAlarmInfo;
    rs_memset_s(&stAlarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
    stAlarmInfo.AlarmType = DEVPARAM_CHANGE;
    stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
    stAlarmInfo.DecParamChange.chn = 0;
    stAlarmInfo.DecParamChange.pageType = 0;
    stAlarmInfo.DecParamChange.StructSize = sizeof(DEVPARAM_CHANGE_S);
	newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
}

void ApiSessionManage::getAllApiVec(std::vector<std::string> &veSubscribeApi)
{
    std::map<mini_http::API_SETTING_TYPE_E, std::string>::iterator iter;
    for (iter = m_mSupportSubscribeApi.begin(); iter != m_mSupportSubscribeApi.end(); iter++)
    {
    	if(iter->second == "Event/SettingConfig/") 
    	{
			std::string urlRange = iter->second + "Range" + "&&LicensePlate"; 
	        veSubscribeApi.push_back(urlRange);
	        std::string urlGet = iter->second + "Get" + "&&LicensePlate";
	        veSubscribeApi.push_back(urlGet);
		}
		else
		{
	        std::string urlRange = iter->second + "Range";
	        veSubscribeApi.push_back(urlRange);
	        std::string urlGet = iter->second + "Get";
	        veSubscribeApi.push_back(urlGet);
		}
    }
}

bool ApiSessionManage::APIRequestInterval()
{
    if (0 == m_tsec_old)
    {
        m_tsec_old = SysTimeManage::GetClockMonotonicMsec();
    }
    m_tsec_new = SysTimeManage::GetClockMonotonicMsec();
    if (m_tsec_new - m_tsec_old < 0)
        m_tsec_old = m_tsec_new;
    if ((m_tsec_new - m_tsec_old >= 20000) || m_tsec_first) 
    {
        m_tsec_old = m_tsec_new;
        m_tsec_first = 0;
        return true;
    }
    else
    {
        return false;
    }
}

void ApiSessionManage::setImageoperation(bool Imageoperation)
{
    modCommon::AutoLock opmut(m_operation_mutex);
    m_Imageoperation = Imageoperation;
}

bool ApiSessionManage::getImageoperation()
{
    modCommon::AutoLock opmut(m_operation_mutex);
    return m_Imageoperation;
}

//****************************HttpUpgrade start*******************************
HttpUpgrade &HttpUpgrade::instance()
{
    static HttpUpgrade s_http_upgrade;
    return s_http_upgrade;
}

void HttpUpgrade::setToken(const char *token, int size)
{
    int tsz = 0;

    tsz = size > 32 ? 32 : size;
    rs_memset_s(m_token, sizeof(m_token), 0, sizeof(m_token));
    rs_strncpy_s(m_token, sizeof(m_token), token, tsz);
}

void HttpUpgrade::setSaltKey(const unsigned char *saltkey, int size)
{
    rs_memset_s(m_saltkey, sizeof(m_saltkey), 0, sizeof(m_saltkey));
    rs_memcpy_s(m_saltkey, sizeof(m_saltkey), saltkey, size);
}

void HttpUpgrade::setUpgradeParam(size_t fileSize, bool requestToOld, unsigned int bitmap)
{
    m_fileSize = fileSize;
    m_requestToOld = requestToOld;
    m_bitmap = bitmap;
}

bool HttpUpgrade::chkToken(std::string &token)
{
    if (m_tokenValid && token == m_token)
        return true;

    return false;
}


void HttpUpgrade::destroyTokenCb()
{
    m_tokenValid = false;
    rs_memset_s(m_token, sizeof(m_token), 0, sizeof(m_token));
    CLR_BIT_BYTE(&Upgrade::Instance()->m_upgradeBitmap, SB_UPGRADE_DOING);
}

void *HttpUpgrade::begin(const std::string &token, size_t size, const std::string &user_id, const std::string &remote_ip, std::string &error_code)
{
    char *pbuf = NULL;
    int ret = 0;

    if (token.size() == 0 || strncmp(token.c_str(), m_token, 32) != 0)
    {
        DEBUG("token invalid!\n");
        error_code = "{\"version\":\"1.0\",\"error_code\":\"token_invalid\"}";
        CLR_BIT_BYTE(&Upgrade::Instance()->m_upgradeBitmap, SB_UPGRADE_DOING);
        return NULL;
    }
    else if (m_pBuf == NULL)
    {
        TimerPool::killTimer(m_desTokenTid);
        if (size > UPGRADE_PHYADDR_PREFIX)
        {
            error_code = "{\"version\":\"1.0\",\"reason\":\"File size is too large!\",\"error_code\":\"size_error\",\"data\":{\"file_limit\":50M}}";
            destroyTokenCb();
            return NULL;
        }

        if (m_fileSize != size)
        {
            error_code = "{\"version\":\"1.0\",\"reason\":\"File size is not equal to token file size!\",\"error_code\":\"file_error\"}";
            destroyTokenCb();
            return NULL;
        }

        if (Upgrade::Instance()->StartRemoteUpgrade((void **)&pbuf, m_fileSize) && pbuf)
        {
            m_pBuf = pbuf;
            error_code = "";
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "Get save upgrade package buffer failed, m_fileSize = %d", m_fileSize);
            error_code = "{\"version\":\"1.0\",\"error_code\":\"lack_memory\"}";
            destroyTokenCb();
            return NULL;
        }
    }

    DEBUG("Get upgrade package buffer ok, pbuf = %p", pbuf);
    return pbuf;
}

void *HttpUpgrade::begin_onvif(const std::string &token, size_t size, const std::string &user_id, const std::string &remote_ip, std::string &error_code)
{
    char *pbuf = NULL;
    int ret = 0;
    HttpUpgrade *pHttpUpgrade = &HttpUpgrade::instance();

    if (0 /*token.size() == 0 || strncmp(token.c_str(), m_token, 32) != 0*/)
    {
        DEBUG("token invalid!\n");
        error_code = "{\"version\":\"1.0\",\"error_code\":\"token_invalid\"}";
        CLR_BIT_BYTE(&Upgrade::Instance()->m_upgradeBitmap, SB_UPGRADE_DOING);
        return NULL;
    }
    else if (m_pBuf == NULL)
    {
        TimerPool::killTimer(m_desTokenTid);
        if (size > UPGRADE_PHYADDR_PREFIX)
        {
            error_code = "{\"version\":\"1.0\",\"reason\":\"File size is too large!\",\"error_code\":\"size_error\",\"data\":{\"file_limit\":50M}}";
            destroyTokenCb();
            return NULL;
        }

        if (/*m_fileSize*/ 0 == size)
        {
            DEBUG("m_fileSize =%u, size = %u", m_fileSize, size);
            error_code = "{\"version\":\"1.0\",\"reason\":\"File size is not equal to token file size!\",\"error_code\":\"file_error\"}";
            destroyTokenCb();
            return NULL;
        }
        pHttpUpgrade->setUpgradeParam(size, NULL, 0);

        if (Upgrade::Instance()->StartRemoteUpgrade((void **)&pbuf, size) && pbuf)
        {
            m_pBuf = pbuf;
            error_code = "";
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "Get save upgrade package buffer failed, m_fileSize = %d", m_fileSize);
            error_code = "{\"version\":\"1.0\",\"error_code\":\"lack_memory\"}";
            destroyTokenCb();
            return NULL;
        }
    }
    
    DEBUG("Get upgrade package buffer ok, pbuf = %p", pbuf);
    return pbuf;
}

void HttpUpgrade::end(void *p, const std::string &user_id, const std::string &remote_ip, std::string &error_code)
{
    if (p == NULL || m_pBuf == NULL || p != m_pBuf)
    {
        error_code = "{\"version\":\"1.0\",\"error_code\":\"pack_download_fialed\",\"reason\":\"download buffer exception!\"}";
        return;
    }

    Upgrade::Instance()->RemoteUpgrade(m_fileSize, m_fileName.c_str(), m_pBuf);
}

void HttpUpgrade::end_onvif(void *p, const std::string &user_id, const std::string &remote_ip, std::string &error_code)
{
    if (p == NULL || m_pBuf == NULL || p != m_pBuf)
    {
        error_code = "{\"version\":\"1.0\",\"error_code\":\"pack_download_fialed\",\"reason\":\"download buffer exception!\"}";
        return;
    }

    if (strlen(m_fileName.c_str()) == 0)
    {
        setUpgrpackName("onvif_upgrade_fireward");
    }

    Upgrade::Instance()->RemoteUpgrade_onvif(m_fileSize, m_fileName.c_str(), m_pBuf);
}

#ifdef _SUPPORT_COMPONENT_UPGRADE_
void *HttpUpgrade::begin_component(const std::string &token, size_t size, const std::string &user_id, const std::string &remote_ip, std::string &error_code)
{
    char *pbuf = NULL;
    int ret = 0;

    if (token.size() == 0 || strncmp(token.c_str(), m_token, 32) != 0)
    {
        DEBUG("token invalid!\n");
        error_code = "{\"version\":\"1.0\",\"error_code\":\"token_invalid\"}";
        CLR_BIT_BYTE(&Upgrade::Instance()->m_upgradeBitmap, SB_UPGRADE_DOING);
        return NULL;
    }
    else if (m_pBuf == NULL)
    {
        TimerPool::killTimer(m_desTokenTid);
        if (size > UPGRADE_PHYADDR_PREFIX)
        {
            error_code = "{\"version\":\"1.0\",\"reason\":\"File size is too large!\",\"error_code\":\"size_error\",\"data\":{\"file_limit\":50M}}";
            destroyTokenCb();
            return NULL;
        }

        if (m_fileSize != size)
        {
            error_code = "{\"version\":\"1.0\",\"reason\":\"File size is not equal to token file size!\",\"error_code\":\"file_error\"}";
            destroyTokenCb();
            return NULL;
        }

        if (Upgrade::Instance()->StartRemoteUpgrade((void **)&pbuf, m_fileSize) && pbuf)
        {
            m_pBuf = pbuf;
            error_code = "";
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "Get save upgrade package buffer failed, m_fileSize = %d", m_fileSize);
            error_code = "{\"version\":\"1.0\",\"error_code\":\"lack_memory\"}";
            destroyTokenCb();
            return NULL;
        }
    }

    DEBUG("Get upgrade package buffer ok, pbuf = %p", pbuf);
    return pbuf;
}

void HttpUpgrade::end_component(void *p, const std::string &user_id, const std::string &remote_ip, std::string &error_code)
{
    if (p == NULL || m_pBuf == NULL || p != m_pBuf)
    {
        error_code = "{\"version\":\"1.0\",\"error_code\":\"pack_download_fialed\",\"reason\":\"download buffer exception!\"}";
        return;
    }

    Upgrade::Instance()->RemoteComponentUpgrade(m_pBuf, m_fileSize, m_saltkey);
}
#endif

//****************************HttpUpgrade end*********************************

unsigned int maxfrenqucyTimes = 120;
bool compareTime(DateTime_t a, DateTime_t b)
{
    if (a.year != b.year || a.month != b.month || a.day != b.day)
        return true;
    int aa = a.hour * 3600 + a.minute * 60 + a.second;
    int bb = b.hour * 3600 + b.minute * 60 + b.second;
    if (abs(aa - bb) >= 30)
        return true;

    return false;
}

bool SessionInfo_t::judgeFrenqucy(bool special)
{
    DateTime_t curtime = SysTimeManage::GetSysTime();
    curtime.year -= 2000;

    DateTime_t lasttime;
    std::list<DateTime_t> &l = dateTimeList;

    if (special)
    {
        l = specialdateTimeList;
    }

    if (l.empty())
    {
        l.push_back(curtime);
        return false;
    }
    else
    {
        lasttime = l.back();
        if (compareTime(curtime, lasttime))
        {
            l.clear();
            l.push_back(curtime);
            return false;
        }
    }

    if (l.size() < maxfrenqucyTimes)
    {
        l.push_back(curtime);
        return false;
    }
    else
    {
        lasttime = l.front();
        if (compareTime(curtime, lasttime))
        {
            l.pop_front();
            l.push_back(curtime);
            return false;
        }
        else
        {
            return true;
        }
    }

    return false;
}

void SessionInfo_t::removeUserManage()
{
    LoginUserInfo::instance().RemoveUserInfo(user_id, sessionId);
}
