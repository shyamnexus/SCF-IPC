/********************************************************
  File name: onvif.cpp
  Author:wz gx
  Date: 2015/01/06
  Description: onvif  
********************************************************/
#include <time.h>
#include <hl/module_versions_manager.h>
#include "onvif_intf.h"
#include "mainthread.h"
#include "recordthread.h"
#include "alarmlist.h"
#include "systimemanage.h"
#include "sensormanage.h"
#include "netinterface.h"
#include "usermanage.h"
#include "log.h"
#include "dome_public.h"
#include "rfsframe.h"
#include "alarmio.h"
#if defined(SUPPORT_VE_VIRTUAL_I) 
#include "filemanage.h"
#endif
#ifdef _SUPPORT_NETWORK_ONVIF_
#include "onvifparamadapter.h"
#endif
#include "httpapi_session.h"
#include "timerpool.h"
#include <sys/sysinfo.h>
#include "httpapi_common.h"
#include "rfs.h"
#include "rsapplyparams.h"
#ifdef _SUPPORT_2D_PRIVACYZONE_CHANGE_
#include "privacyzone.h"
#endif
#include "json_param_manage.h"
#include "httpapi_network.h"
#include "mediamanage.h"
#ifdef _SUPPORT_INT_V3_
#include "intelligent.h"
#endif

#include "onvifpattern.h"
#include "pub_whitelistapi.h"
using namespace white_list;

OnvifParamAdpter* OnvifParamAdpter::m_pInstance = NULL;

char DNSDoMain[64]="IPC";

#define Window_x 704;
#define Window_y 576;
#ifndef __PLATFORM_MTK_SSC335X__
char OnvifMotionName[64]={0};
#endif
#ifdef USE_IOSERVICE_POOL
void OnvifPtzTimer::start_timer()
{
	handle_timer.expires_after(boost::asio::chrono::milliseconds(1000));
	handle_timer.async_wait(std::bind(&OnvifPtzTimer::on_timer, this));
}

void OnvifPtzTimer::on_timer()
{
	DEBUG("++++++++++++++++++++++++++++++++++++++++++++\r\n");
	DEBUG("TEST_onvifparamadapter_cpp", "_stop=%d, _timeout=%d", _stop, _timeout);
	DEBUG("++++++++++++++++++++++++++++++++++++++++++++\r\n");
	if(_stop)
	{
		return;
	}

	if(_timeout <= 0)
	{
		if(RS_FALSE == _pOnvifParam->GetIsGetPtzStopCmd())
		{
			//_pOnvifParam->RunPtzCmd(ONVIF_PTZ_STOP, 0, 0, 0, 0);
			_pOnvifParam->RunPtzCmd(0,ONVIF_PTZ_STOP, 0, 0, 0, 0);
		}

		_stop = 1;		
		return;
	}

	if(_pOnvifParam->GetIsGetPtzStopCmd())
	{
		_pOnvifParam->SetIsGetPtzStopCmd(RS_FALSE);
		_stop = 1;
		return;
	}

	_timeout--;
	start_timer();
}

void OnvifPtzTimer::restart_timer(int timeout)
{
	_stop = 0;
	_timeout = timeout;
	start_timer();
}

void OnvifPtzTimer::stop_timer()
{
	_stop = 1;
	handle_timer.cancel();
	ho::thread::sleep(100);
}
#endif

OnvifParamAdpter *OnvifParamAdpter::Instance()
{
    if(!m_pInstance)
    {
        m_pInstance = new OnvifParamAdpter;
    }

    return m_pInstance;
}

struct onvif_record_serach
{
	static char create(ONVIF_RECORD_SEARCH_INFO &orsi)
	{
		
		onvif_record_serach::instance().check_state();
		if(onvif_record_serach::instance().searchinfo->size() < 200)
		{
			struct sysinfo sysInfoCur{};
			sysinfo(&sysInfoCur);	
			if(orsi.search_type == 0)
				orsi.search_token = boost::str(boost::format("search_token_%d")%onvif_record_serach::instance().num++);
			else
				orsi.search_token = boost::str(boost::format("search_event_token_%d")%onvif_record_serach::instance().num++);
			orsi.last_time = sysInfoCur.uptime; 
			orsi.eventsendsize = 0;
			onvif_record_serach::instance().searchinfo->emplace_back(orsi); 
			
			DEBUG("startPoint=%lu, endPoint=%lu orsi.search_token=%s,MaxMatches:%d,profile_token:%s", \
                    orsi.startPoint, orsi.endPoint, orsi.search_token.c_str(),orsi.maxmatches,orsi.profile_token.c_str());
			return 0;
		}
		return -1;
	}
	
	static char get(ONVIF_RECORD_SEARCH_INFO &req_orsi)
	{
		DEBUG("req_orsi.profile_token=%s,orsi.search_token=%s, startPoint=%lu, endPoint=%lu,MaxMatches:%d ", 
				req_orsi.profile_token.c_str(),req_orsi.search_token.c_str(),  req_orsi.startPoint, req_orsi.endPoint,req_orsi.maxmatches);
		onvif_record_serach::instance().check_state();
		
		for(auto& i: *onvif_record_serach::instance().searchinfo)
		{
			DEBUG("req_orsi.search_token=%s, orsi.search_token=%s, startPoint=%lu, endPoint=%lu maxmatches:%d ,i.profile_token=%s ", 
				req_orsi.search_token.c_str(), i.search_token.c_str(), i.startPoint, i.endPoint,i.maxmatches,i.profile_token.c_str());
			if(i.search_token == req_orsi.search_token)
			{	
				i.maxresult = req_orsi.maxresult;
				i.minresult = req_orsi.minresult;
				i.timeout = req_orsi.timeout;
				//i.maxmatches = req_orsi.maxmatches;
				req_orsi = i;
				return 0;
			}
		}
		return -1;
	}

    static char set(ONVIF_RECORD_SEARCH_INFO &req_orsi)
    {
        for(size_t i = 0; i < onvif_record_serach::instance().searchinfo->size(); i++)
        {
            if(onvif_record_serach::instance().searchinfo->at(i).search_token == req_orsi.search_token)
            {               
                onvif_record_serach::instance().searchinfo->at(i) = req_orsi;
                return 0;
                
            }
        }
        return -1;
    }
        
	static char delete_token(const char *token, time_t *endpoint)
	{
		if(token == NULL)
			return -1;
		onvif_record_serach::instance().check_state();
		 *endpoint = time(NULL);
		 
		for(size_t i = 0; i < onvif_record_serach::instance().searchinfo->size(); i++)
		{
			if(onvif_record_serach::instance().searchinfo->at(i).search_token == token)
			{
			    *endpoint = onvif_record_serach::instance().searchinfo->at(i).endPoint;
				onvif_record_serach::instance().searchinfo->erase(onvif_record_serach::instance().searchinfo->begin() + i);
				return 0;
			}
		}
		return -1;
	}
private:
	static onvif_record_serach &instance()
	{
		static onvif_record_serach os;
		return os;
	}
	
	static void check_state()
	{		
		struct sysinfo sysInfoCur{};
		sysinfo(&sysInfoCur);
		for (std::vector<ONVIF_RECORD_SEARCH_INFO>::iterator it = onvif_record_serach::instance().searchinfo->begin(); it != onvif_record_serach::instance().searchinfo->end() && onvif_record_serach::instance().searchinfo->size();)
		{
			if((sysInfoCur.uptime - it->last_time) >  (it->timeout > 60 ? 60 : it->timeout))
			{
				it = onvif_record_serach::instance().searchinfo->erase(it);

			}
			else
			{
				++it;
			}
		}
	}
	std::shared_ptr<std::vector<ONVIF_RECORD_SEARCH_INFO>> searchinfo{std::make_shared<std::vector<ONVIF_RECORD_SEARCH_INFO>>()};
	unsigned int num{};
};



#ifdef USE_IOSERVICE_POOL
OnvifParamAdpter::OnvifParamAdpter():m_onvifPtzTimer(this)
#else
OnvifParamAdpter::OnvifParamAdpter()
#endif
{
	m_operateType = 0;
	m_OnvifPtzStopFlag = 0;
	m_s8OnvifDiscoveryExit = 0;
	m_bOnvifTestToolRebootflag = RS_FALSE;
	rs_memset_s(u8OnvifVersion, sizeof(u8OnvifVersion), 0, sizeof(u8OnvifVersion));
	rs_memset_s(&m_stOnvifNetInfo, sizeof(ONVIF_NET_CONFIG_INFO_TYPE), 0, sizeof(ONVIF_NET_CONFIG_INFO_TYPE));
}

RS_S32 OnvifParamAdpter::GetDevInfo(ONVIF_DEVICE_INFO_TYPE *pDevInfo)
{
	if(!pDevInfo)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}

	DEBUG("OK");
    MainThread *pCMainthread = MainThread::Instance();
	const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
	GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
	const IpcSysJsonPara::FuncSwitch_t* pstFuncSwitch = pIpcJParmManage().getFuncSwitch();

	#if 0
	RS_S8 Model[64] = {0};
	RS_S32 s32Len = strlen(pstKeyParam->DeviceType) > 63 ? 63 : strlen(pstKeyParam->DeviceType);
	for(RS_S32 i = 0;i < s32Len;i++)
	{
		if(pstKeyParam->DeviceType[i] != ' ')
		{
			Model[i] = pstKeyParam->DeviceType[i];
		}
		else
		{
			Model[i] = '_';
		}
	}
	#endif
	rs_strcpy_s(pDevInfo->model, sizeof(pDevInfo->model), pstKeyParam->DeviceType);
	
	rs_strcpy_s(pDevInfo->location, sizeof(pDevInfo->location), " ");
	

	rs_strncpy_s(pDevInfo->firmwareVersion, 128, pIpcJParmManage().getFuncSwitch()->AppVersion,\
		                         sizeof(pIpcJParmManage().getFuncSwitch()->AppVersion));
	
	rs_strcpy_s(pDevInfo->serialNumber,	sizeof(pDevInfo->serialNumber), "10001");
	

	if(strlen(pstKeyParam->MainBoard ) != 0 && strstr(pstKeyParam->MainBoard,"RS-") != NULL)
	{
		rs_strcpy_s(pDevInfo->hardwareId, sizeof(pDevInfo->hardwareId), pstKeyParam->MainBoard + 3);
	}
	else
	{
		rs_memcpy_s(pDevInfo->hardwareId, sizeof(pDevInfo->hardwareId), pstKeyParam->MainBoard, sizeof(pstKeyParam->MainBoard));
	}
	
	
	GetCustomerNameStr(pDevInfo->manufacturer, pstKeyParam->IECustom, sizeof(pDevInfo->manufacturer));
	


	if(pstFuncSwitch->IsRsDomeProduct)
	{
		pDevInfo->AutoFocusFlag = RS_TRUE;
	}

	if((pstFuncSwitch->AutoFocusEnable || pstFuncSwitch->ZoomFocusEnable) && !pstFuncSwitch->IsRsDomeProduct)
	{
		pDevInfo->AutoFocusFlag = RS_TRUE;
	}

	#if defined(__PLATFORM_AX620__)
	#ifdef _SUPPORT_RS_FOCUS_
		if(pIpcJParmManage().getFuncSwitch()->SupportRSFocus)
		{
			pDevInfo->AutoFocusFlag = RS_TRUE;
		}
	#endif
	#endif

	pDevInfo->SdCardFlag    = pstFuncSwitch->RecToFileEnable;
	pDevInfo->VideoCodeType = 1;

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetHostName(ONVIF_HOST_NAME_INFO_TYPE *pHostNameInfo)
{
	const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
	GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);

	rs_strcpy_s(pHostNameInfo->hostName, sizeof(pHostNameInfo->hostName), pstKeyParam->DeviceName);

	for(RS_S32 i = 0; i < LEN_128; i++)
	{ 
        if(pHostNameInfo->hostName[i] == '_' || pHostNameInfo->hostName[i] == ' ' || pHostNameInfo->hostName[i] == '/')
		{
			pHostNameInfo->hostName[i] = '-';
		}
	}

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::SetHostName(ONVIF_HOST_NAME_INFO_TYPE *pHostNameInfo)
{
	for(RS_S32 i = 0; i < LEN_128; i++)
	{
		if(pHostNameInfo->hostName[i] == '_')
		{
			return RS_FAILURE;
		}
	}
	ReadOnlyparam_t stReadOnlyParam;
    pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam);

    IpcSysJsonPara::KeyParam_t stkeyParam;

	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stkeyParam);		
	rs_memcpy_s(stkeyParam.DeviceName, sizeof(stkeyParam.DeviceName), pHostNameInfo->hostName, sizeof(stkeyParam.hostName));
	rs_memcpy_s(stReadOnlyParam.DeviceName, sizeof(stReadOnlyParam.DeviceName), pHostNameInfo->hostName, sizeof(stkeyParam.hostName));
	if (pIpcJParmManage().readonly_param()->WriteBackupParam(&stReadOnlyParam) == RS_FALSE)
	{
		 DEBUG("WriteBackupParam failed...");
	}

	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stkeyParam, true);	

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::SetSysDateTime(ONVIF_TIME_INFO_TYPE* data)
{
	if(!data)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}

    MainThread *pCMainthread = MainThread::Instance();
    IpcSysJsonPara::NtpParam_t stNtpParam, stNtpParamBp;
    IpcSysJsonPara::DstParam_t stDstParam;
    
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, stNtpParam);
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_DST, stDstParam);

    rs_memcpy_s(&stNtpParamBp, sizeof(stNtpParam), &stNtpParam, sizeof(stNtpParam));

	stNtpParam.NtpSwitch = data->useNtp;
	RS_S32 i = 0;
	RS_S8* ps8Str = NULL;
	RS_S8 s8str[8] = {0};

	
	if((strstr(data->zoneName, "UTC")) != NULL)
	{
		if(strstr(data->zoneName, "-") != NULL)
		{
			s8str[0] = '-';
		}
		else
		{
			s8str[0] = '+';
		}
	}
	else
	{
		if((strstr(data->zoneName, "-")) != NULL)
		{	
			s8str[0] = '+';
		}
		else if((strstr(data->zoneName, "+")) != NULL)
		{
			s8str[0] = '-';
		}
		else
		{
			s8str[0] = '-';
		}
	}

	ps8Str = data->zoneName; 
	while(*ps8Str != '\0')
	{
		if(('0' <= *ps8Str && '9' >= *ps8Str) || *ps8Str == ':')
		{
			s8str[++i] = *ps8Str;
			ps8Str++;
			if(!(('0' <= *ps8Str && '9' >= *ps8Str) || *ps8Str == ':'))
			{
				break;
			}
			ps8Str--;
		}
		ps8Str++;
	}
	ps8Str = NULL;

	stNtpParam.TimeZone = GetOnvifTimeZone((const RS_S8*)s8str);
	DEBUG("TimeZone = %d", stNtpParam.TimeZone);
	if(stNtpParam.TimeZone == 100)
	{
		data->InvaidTimezone = 1;
	}
	else
	{
		data->InvaidTimezone = 0;
	}
	stDstParam.DstSwitch = data->tm_daylightSaving ? RS_TRUE : RS_FALSE;
	stNtpParam.NtpSwitch = data->useNtp;
	rs_strcpy_s((RS_S8 *)stNtpParam.UTCZoneName, sizeof(stNtpParam.UTCZoneName), data->zoneName);
	DEBUG("UTCZoneName = %s", stNtpParam.UTCZoneName);
	DEBUG("IsGmtCstFlag = %d, tm_daylightSaving = %d", data->IsGmtCstFlag, data->tm_daylightSaving);
	stNtpParam.IsGmtCstFlag = data->IsGmtCstFlag;

	if(stNtpParam.NtpSwitch)
	{
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, stNtpParam, false);
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_DST, stDstParam, false);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_NTP, &stNtpParamBp, &stNtpParam);
		return RS_SUCCESS;
	}

	DateTime_t stTime;
	stTime.year   = data->tm_year + 1900 -2000;
	stTime.month  = data->tm_mon + 1;
	stTime.day    = data->tm_day;
	stTime.hour   = data->tm_hour;
	stTime.minute = data->tm_min;
	stTime.second = data->tm_sec;

	DEBUG("[%d] [%d] year:%d, month:%d, day:%d, hour:%d, minute:%d, second:%d", data->tm_zone, data->tm_daylightSaving,\
					 stTime.year, stTime.month, stTime.day, stTime.hour, stTime.minute, stTime.second);
	
	stNtpParam.IsGmtCstFlag = data->IsGmtCstFlag;
	
	stDstParam.DstSwitch = data->tm_daylightSaving ? RS_TRUE : RS_FALSE;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, stNtpParam, false);
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_DST, stDstParam, false);

	CalDateTime(&stTime, stNtpParam.TimeZone);
    stTime.year += 2000;
	SysTimeManage::SetSysTime(&stTime);

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetSysDateTime(ONVIF_TIME_INFO_TYPE* data)
{
	if(!data)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}

    MainThread *pCMainthread = MainThread::Instance();
	const IpcSysJsonPara::NtpParam_t* pstNtpParam = NULL;
	GetStructPtrM(pstNtpParam, IpcSysJsonPara::NtpParam_t, IpcSysJsonPara::TYPE_SYSTEM_NTP);
	const IpcSysJsonPara::DstParam_t* pstDstParam = NULL;
	GetStructPtrM(pstDstParam, IpcSysJsonPara::DstParam_t, IpcSysJsonPara::TYPE_SYSTEM_DST);

	RS_S8 *current_tz;
	RS_S8 pTzStr[32];

	rs_memset_s(pTzStr, sizeof(pTzStr), 0, sizeof(pTzStr));
	
    DateTime_t dateTime = SysTimeManage::GetSysTime();
	struct tm utcTime, tmpTime;
	
	rs_memset_s(&utcTime, sizeof(utcTime), 0, sizeof(utcTime));
	rs_memset_s(&tmpTime, sizeof(tmpTime), 0, sizeof(tmpTime));

	tmpTime.tm_year = dateTime.year-1900;
	tmpTime.tm_mon = dateTime.month-1;
	tmpTime.tm_mday = dateTime.day;
	tmpTime.tm_hour = dateTime.hour;
	tmpTime.tm_min = dateTime.minute;
	tmpTime.tm_sec = dateTime.second;
	DEBUG("%d:%d:%d:%d:%d",tmpTime.tm_year,tmpTime.tm_mon,tmpTime.tm_mday,tmpTime.tm_hour,tmpTime.tm_min);
	time_t tmpUtc = mktime(&tmpTime);
	gmtime_r(&tmpUtc, &utcTime);
	data->tm_year = utcTime.tm_year+1900;
	data->tm_mon = utcTime.tm_mon+1;
	data->tm_day = utcTime.tm_mday;

	data->tm_hour = utcTime.tm_hour;
	data->tm_min = utcTime.tm_min;
	data->tm_sec = utcTime.tm_sec;
	data->tm_daylightSaving = pstDstParam->DstSwitch;
	data->tm_zone = pstNtpParam->TimeZone;//27
	//RS_U8 TimeZone = CST(pNtpParam->TimeZone);

	DEBUG("%d:%d:%d:%d:%d",utcTime.tm_year,utcTime.tm_mon,utcTime.tm_mday,utcTime.tm_hour,utcTime.tm_min);
	GetOnvifTimeZoneStr(pstNtpParam->TimeZone, pTzStr, sizeof(pTzStr));
	
	//data->tm_zone = pTzStr;
	data->useNtp = pstNtpParam->NtpSwitch;	
	DEBUG("NtpSwitch = %d, tm_zone = %d, zoneName = %s, tm_daylightSaving = %d", pstNtpParam->NtpSwitch,data->tm_zone, data->zoneName, data->tm_daylightSaving);
	DEBUG("\e[1;31m pNtpParam->GetZoneName = %s pTzStr = %s\e[0m", pstNtpParam->UTCZoneName, pTzStr);
	rs_sprintf_s(data->zoneName, sizeof(data->zoneName), "%s", pstNtpParam->UTCZoneName);
	DEBUG("data->zoneName = %s", data->zoneName);

	time_t utc = 0, rtc = 0, dif = 0;
	struct tm tm = {0};
	data->IsGmtCstFlag = pstNtpParam->IsGmtCstFlag;

	time(&rtc);
	gmtime_r(&rtc, &tm);
	utc = mktime(&tm);
	dif = (-1)*(rtc - utc);
	DEBUG("dif = %ld",dif);
	data->timeDiff = dif;

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetRtspInfo(ONVIF_RTSP_INFO_TYPE *pRtspInfo)
{
	const IpcSysJsonPara::RtspParam_t* pstRtspParam = NULL;
	GetStructPtrM(pstRtspParam, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);

	rs_memset_s(pRtspInfo, sizeof(ONVIF_RTSP_INFO_TYPE), 0, sizeof(ONVIF_RTSP_INFO_TYPE));
	pRtspInfo->RtspEnable = pstRtspParam->RtspSwitch;
	pRtspInfo->rtspPort = pstRtspParam->RtspPort;
	rs_strcpy_s(pRtspInfo->rtspUserName, sizeof(pRtspInfo->rtspUserName), pstRtspParam->RtspUserName);
	rs_strcpy_s(pRtspInfo->rtspPassword, sizeof(pRtspInfo->rtspPassword), pstRtspParam->RtspPassword);

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetImageRange(ONVIF_COLOR_OPTIONS_INFO_TYPE *pimagerange)
{
	if(!pimagerange)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}
	const IpcSysJsonPara::CameraParam_t* pCamera = NULL;
	GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
	const IpcSysJsonPara::ColorParam_t* pstColorParam = NULL;
	GetStructPtrM(pstColorParam, IpcSysJsonPara::ColorParam_t, IpcSysJsonPara::TYPE_RECORD_COLOR);

	pimagerange->brightnessMin = 0;
	pimagerange->brightnessMax = 255;
	pimagerange->contrastMin = 0;
	pimagerange->contrastMax = 255;
	pimagerange->saturationMin = 0;
	pimagerange->saturationMax = 255;
	pimagerange->sharpnessMin = 0;
	pimagerange->sharpnessMax = 255;
	if(pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable || \
	   pIpcJParmManage().getFuncSwitch()->AutoFocusEnable || \
	   pIpcJParmManage().getFuncSwitch()->SupportRSFocus)	
	{
		pimagerange->foucsMode[0] = 1;//0:auto 1:MANUAL
		pimagerange->foucsModeSize = 1;
	}
	else
	{
		pimagerange->foucsModeSize = 0;
	}
	#if 0
	pimagerange->backlightLevelMax = 15;
	pimagerange->backlightLevelMin = 1;
	
	pimagerange->exposureTimemMax = 1;//pCamera->ShutterSpeedMax;
	pimagerange->exposureTimemMin = 0;//pCamera->ShutterSpeedMin;
	
	pimagerange->whitebalanceRgainMax = 255;//manaul
	pimagerange->whitebalanceRgainMin = 0;//manaul
	pimagerange->whitebalanceBgainMax = 255;//manaul
	pimagerange->whitebalanceBgainMin = 0;//manaul

	pimagerange->ircutfilterMode[0] = 0;
	pimagerange->ircutfilterMode[1] = 1;
	pimagerange->ircutfilterMode[2] = 2;//off:0, on:1, auto: 2
	pimagerange->ircutfilterModeSize = 3;
	
	pimagerange->ircutfilterAutoBoundaryType[0] = 0; 
	pimagerange->ircutfilterAutoBoundaryType[1] = 1; 
	pimagerange->ircutfilterAutoBoundaryType[2] = 2; 
	pimagerange->ircutfilterAutoBoundaryTypeSize = 3;
	pimagerange->irResponsetimeMax = 36;
	pimagerange->irResponsetimeMin = 1;
	#endif
	
		
	#if 0
	pimagerange->backlightMode[0] = 0; //off:0, on:1
	pimagerange->backlightMode[1] = 1;
	pimagerange->backlightModeSize = 2;

	pimagerange->exposureMode[0] = 0; //off:0, on:1
	pimagerange->exposureMode[1] = 1;
	pimagerange->exposureModeSize = 2;

	pimagerange->whitebalanceMode[0] = 0; //off:0, on:1
	pimagerange->whitebalanceMode[1] = 1;
	pimagerange->whitebalanceModeSize = 2;

	pimagerange->noiseReductionLevel = 255;
	#endif
	
	return RS_SUCCESS;
}

RS_VOID OnvifParamAdpter::ChangeCharBit(RS_U8 *c)
{
    RS_S32 mask = 0x80;
	RS_U8 a=0;
    
    for (RS_S32 i = 0; i < 8; i++)
    {
        if (*c & mask)
        {
			a |= (1<<i);
        }
        mask >>= 1;
    }

    *c = a;
	return;
}

RS_S32 OnvifParamAdpter::GetMotionConfig(ONVIF_MOTION_CONFIG_TYPE *motionCfg,int Chnnum)
{
	const IpcSysJsonPara::MotionParam_t* pstMotionParam = NULL;
	GetStructPtrM(pstMotionParam, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);

	RS_S32 s32Sensitivity;
	rs_memset_s(motionCfg, sizeof(ONVIF_MOTION_CONFIG_TYPE), 0, sizeof(ONVIF_MOTION_CONFIG_TYPE));

	s32Sensitivity = (7 - pstMotionParam[Chnnum].Sensitivity) * 15;
	s32Sensitivity = ((s32Sensitivity > 100) ? 100 : s32Sensitivity);
	
	/*if((s32Sensitivity <= pstMotionParam->OnvifSensitivity) && ((s32Sensitivity + 15) >= pstMotionParam->OnvifSensitivity))
	{
		motionCfg->sensitivity[0] = pstMotionParam->OnvifSensitivity;
	}
	else*/
	if (s32Sensitivity >= 0 &&s32Sensitivity <= 100)
	{
		motionCfg->sensitivity = s32Sensitivity;
	}
	else if(s32Sensitivity > 100)
	{
		motionCfg->sensitivity = 100;
	}
	else
	{
		motionCfg->sensitivity = 0;
	}

	motionCfg->MotionSwitch = pstMotionParam[Chnnum].MotionSwitch;

	/*if(pstMotionParam[Chnnum].MotionSwitch == RS_FALSE)
	{
    	motionCfg[Chnnum].sensitivity = 0;
	}*/

	motionCfg->alarmOnDelay = 1000;
	motionCfg->alarmOffDelay = 1000;
	motionCfg->minCount = 4;
	motionCfg->colums = 20;
	motionCfg->rows = 15;
	memset(motionCfg->rulename, 0, sizeof(motionCfg->rulename));
	rs_memcpy_s(motionCfg->rulename, sizeof(motionCfg->rulename), pstMotionParam[Chnnum].MotionRulename, sizeof(pstMotionParam[Chnnum].MotionRulename));
	printf("[%s] [%d]   motionCfg->rulename:%s\n",__FUNCTION__,__LINE__,motionCfg->rulename);
	printf("[%s] [%d]   pstMotionParam[Chnnum].MotionRulename:%s\n",__FUNCTION__,__LINE__,pstMotionParam[Chnnum].MotionRulename);
	memset(motionCfg->analyticsmodulename, 0, sizeof(motionCfg->analyticsmodulename));
	rs_memcpy_s(motionCfg->analyticsmodulename, sizeof(motionCfg->analyticsmodulename), pstMotionParam[Chnnum].AnalyticsModuleName, sizeof(pstMotionParam[Chnnum].AnalyticsModuleName));
	//printf("\033[1;31;40m<%s>(%d)==== OnvifMotionName:%s ==== \033[0m\n", __func__, __LINE__,motionCfg->name);

	SquareTransformation((RS_U8 *)pstMotionParam[Chnnum].RegionSetting, motionCfg->cellBits, 1);

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::SetMotionConfig(ONVIF_MOTION_CONFIG_TYPE *motionCfg, int Chnnum )
{
	RS_S32 s32Sensitivity, s32RetValue = 0;
	RS_U8 u8RegionSetting[200] = {0};
	int s32Switch = 0;

    unsigned int u32ChnBit = 0;
    SET_BIT_UNINT(&u32ChnBit, Chnnum);
	IpcSysJsonPara::MotionParam_t stMotionParam[MAX_CHN_NUM], stMotionParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParam);
	rs_memcpy_s(stMotionParamBp, sizeof(stMotionParam), stMotionParam, sizeof(stMotionParam));

    /*
 
    1 8,         
                                                                                          8(100    100)
    |    1    |     2    |    3     |    4     |    5     |    6     |     7     |        
    0         15         30         45         60         75         90         100
    */
	
	rs_strcpy_s(stMotionParam[Chnnum].MotionRulename, sizeof(stMotionParam[Chnnum].MotionRulename), motionCfg->rulename);
	rs_strcpy_s(stMotionParam[Chnnum].AnalyticsModuleName, sizeof(stMotionParam[Chnnum].AnalyticsModuleName), motionCfg->analyticsmodulename);
	stMotionParam[Chnnum].OnvifSensitivity = motionCfg->sensitivity;
	s32Sensitivity = motionCfg->sensitivity / 15;
	s32Sensitivity = (motionCfg->sensitivity == 100) ? 7 : s32Sensitivity;
	stMotionParam[Chnnum].Sensitivity = 7 - s32Sensitivity;

	s32RetValue = SquareTransformation(u8RegionSetting, motionCfg->cellBits, 0);
	rs_memcpy_s(stMotionParam[Chnnum].RegionSetting, sizeof(stMotionParam[Chnnum].RegionSetting), u8RegionSetting, sizeof(u8RegionSetting));
	s32Switch = (s32RetValue > 0) ? 1 : 0;

#ifdef _SUPPORT_INT_V3_
	if (s32Switch && stMotionParam[Chnnum].TargetType)
	{
		if (CIntelligent::Instance()->IsChnSupportIntType(Chnnum, E_INT_CONTROL_SMD))
		{	
		#ifdef _SDK_SC338Q_64M_ 
			const IpcSysJsonPara::MainStreamParam_t *pstMainStream = NULL;
			GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);
			const IpcSysJsonPara::SubStreamParam_t *pstSubStream = NULL;
			GetStructPtrM(pstSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
			const IpcSysJsonPara::MobileStreamParam_t *pstMobileStream = NULL;
			GetStructPtrM(pstMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);

			if ((stMotionParam[Chnnum].SMDswitch != 0) && s32Switch)
			{
				if (pstMainStream[Chnnum].UseVideoTypePlus || pstSubStream[Chnnum].UseVideoTypePlus || pstMobileStream[Chnnum].UseVideoTypePlus)
				{
					DEBUG("Illegal Operation, aganist the intelligent mutual exclusion !");
					return RS_FAILURE;
				}
			}
		#endif	
		}
	}
#endif

	if (s32Switch && stMotionParam[Chnnum].TargetType)
		CIntelligent::Instance()->CloseMutualAi(E_INT_CONTROL_SMD, Chnnum);

	stMotionParam[Chnnum].MotionSwitch = s32Switch;
    if(memcmp(stMotionParam, stMotionParamBp, sizeof(stMotionParam)))
    {
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParam, u32ChnBit, true);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParamBp, stMotionParam, u32ChnBit);
    }

	return RS_SUCCESS;
}


RS_S32 OnvifParamAdpter::DelMotionConfig(ONVIF_MOTION_CONFIG_TYPE *motionCfg)
{
	if(!motionCfg)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}

	IpcSysJsonPara::MotionParam_t stMotionParam[MAX_CHN_NUM];
	pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParam);

	if(strcmp(motionCfg->rulename, stMotionParam[0].MotionRulename) != 0)
	{
		rs_memset_s(stMotionParam[0].MotionRulename, sizeof(stMotionParam[0].MotionRulename), 0, sizeof(stMotionParam[0].MotionRulename));
		rs_memset_s(stMotionParam[0].AnalyticsModuleName, sizeof(stMotionParam[0].AnalyticsModuleName), 0, sizeof(stMotionParam[0].AnalyticsModuleName));
		stMotionParam[0].MotionSwitch = 0;
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParam, true);
	}

	return RS_SUCCESS;
}


RS_S32 OnvifParamAdpter::GetRecordCHNNUM(int * pvData)
{

	for(RS_S32 i = 0 ; i < GetMaxChnNum(); i++)
	{
		record_time_t stStart{0};
		record_time_t stEnd{0};
		RS_S8 chnaddr = 0;
		chnaddr = pow(2,i);
		rfs_get_rec_range(&chnaddr,4,REC_ALL,&stStart,&stEnd);

		if(stStart.year != 0 && stStart.month != 0 && stStart.day != 0)
			pvData[i] = 1;
		
		//printf("\033[1;31;40m<%s>(%d)====  i:%d,start:%d-%d-%d %d:%d:%d ==== \033[0m\n", __func__, __LINE__,i,stStart.year,stStart.month,stStart.day,stStart.hour,stStart.minute,stStart.second);
		//printf("\033[1;31;40m<%s>(%d)====  stEnd:%d-%d-%d %d:%d:%d ==== \033[0m\n", __func__, __LINE__,stEnd.year,stEnd.month,stEnd.day,stEnd.hour,stEnd.minute,stEnd.second);
	}

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetRecordConfig(ONVIF_RECORDJOB_CFG_INFO_TYPE *pRecordCfg,int chno)
{
	const IpcSysJsonPara::RecGeneralParam_t* pstRecordParam = NULL;
	GetStructPtrM(pstRecordParam, IpcSysJsonPara::RecGeneralParam_t, IpcSysJsonPara::TYPE_RECORD_GENERAL);

	if(pstRecordParam[chno].ChnSwitch == SWITCH_ON)
	{
		rs_memcpy_s(pRecordCfg->recordMode, sizeof(pRecordCfg->recordMode), "Active", sizeof("Active"));
	}
	else
	{
		rs_memcpy_s(pRecordCfg->recordMode, sizeof(pRecordCfg->recordMode), "Idle", sizeof("Idle"));
	}

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::SetRecordConfig(ONVIF_RECORDJOB_CFG_INFO_TYPE *pRecordCfg)
{
    MainThread *pCMainthread = MainThread::Instance();

	IpcSysJsonPara::RecGeneralParam_t stRecordParam[MAX_CHN_NUM], stRecordParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_GENERAL, stRecordParam);
	rs_memcpy_s(stRecordParamBp, sizeof(stRecordParam), stRecordParam, sizeof(stRecordParam));

	for(RS_S32 i = 0 ; i < GetMaxChnNum(); i++)
	{
	    DEBUG("recordMode: %s", pRecordCfg->recordMode);

		if(strcmp(pRecordCfg->recordMode, "Active") == 0)
		{
			stRecordParam[i].ChnSwitch = SWITCH_ON;
		}
		else if(strcmp(pRecordCfg->recordMode, "Idle") == 0)
		{
			stRecordParam[i].ChnSwitch = SWITCH_OFF;
		}
		else
		{
            DEBUG("Error recordMode: %s", pRecordCfg->recordMode);
		}

		if((i == GetMaxChnNum() - 1) && (0 != memcmp(stRecordParam, stRecordParamBp, sizeof(stRecordParam))))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_GENERAL, stRecordParam, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_GENERAL, stRecordParamBp, stRecordParam);
		}
	}

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetRecordTime(ONVIF_RECORD_TIME_INFO_TYPE *pRecvTime)
{
	record_time_t stStart;
	record_time_t stEnd;
	rfs_get_start_end_time(&stStart, &stEnd);

	struct tm stStartTime = {0};
	struct tm stEndTime = {0};

	pRecvTime->DataFrom = 0;
	pRecvTime->DataUntil = 0;
	pRecvTime->flags = 1;

	 
	if((stStart.year == 0) && (stEnd.year == 0))
	{
		pRecvTime->flags = 0;
		return RS_SUCCESS;
	}

	stStartTime.tm_year   = stStart.year + 2000 - 1900;
	stStartTime.tm_mon    = stStart.month - 1;
	stStartTime.tm_mday   = stStart.day;
	stStartTime.tm_hour   = stStart.hour;
	stStartTime.tm_min    = stStart.minute;
	stStartTime.tm_sec    = stStart.second;

	stEndTime.tm_year   = stEnd.year + 2000 - 1900;
	stEndTime.tm_mon    = stEnd.month - 1;
	stEndTime.tm_mday   = stEnd.day;
	stEndTime.tm_hour   = stEnd.hour;
	stEndTime.tm_min    = stEnd.minute;
	stEndTime.tm_sec    = stEnd.second;

	pRecvTime->DataFrom= timegm(&stStartTime);
	pRecvTime->DataUntil= timegm(&stEndTime);

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetSometimeRecordTime(ONVIF_RECORD_TIME_SET_INFO *pGetTime , ONVIF_RECORD_TIME_INFO_TYPE *pChooseTime)
{
	RS_S32 s32ChnNO = 0;
	RS_S32 s32FindHandle;
#if defined(SUPPORT_VE_VIRTUAL_I)
    fs_rec_input_t fs_rec_input;
#else
	rec_input_t stRecInput = {0};
#endif

	output_event_t stOutputEvent, stTmpEvent;
	record_time_t stRecStart, stRecEnd;
	RS_S32 s32Ret = 0;

	struct tm *pStart = gmtime(&pChooseTime->DataFrom);
	stRecStart.year   = pStart->tm_year + 1900 - 2000;
 	stRecStart.month  = pStart->tm_mon + 1;
 	stRecStart.day    = pStart->tm_mday;
 	stRecStart.hour   = pStart->tm_hour;
 	stRecStart.minute = pStart->tm_min;
 	stRecStart.second = pStart->tm_sec;

	struct tm *pEnd  = gmtime(&pChooseTime->DataUntil);

	 
	stRecEnd.year   = pEnd->tm_year + 1900 - 2000;
 	stRecEnd.month  = pEnd->tm_mon + 1;
 	stRecEnd.day    = pEnd->tm_mday;
 	stRecEnd.hour   = pEnd->tm_hour;
 	stRecEnd.minute = pEnd->tm_min;
 	stRecEnd.second = pEnd->tm_sec;
#if defined(SUPPORT_VE_VIRTUAL_I)
    fs_rec_input.input.data_type = RFS_DATA_TYPE_REC;
    fs_rec_input.input.search_type = RFS_FIND_BY_TIMEPOINT;
    fs_rec_input.input.record_type = REC_ALL;
    fs_rec_input.input.start_time = stRecStart;
    fs_rec_input.input.end_time = stRecEnd;
	pGetTime->recordSetSize = 0;
    s32FindHandle = rfs_find_start(&fs_rec_input.input, NULL);
#else
	stRecInput.record_type = REC_ALL;
	stRecInput.data_type	= RFS_DATA_TYPE_REC;
	stRecInput.search_type	= RFS_FIND_BY_TIMEPOINT;

	stRecInput.chncount = 1;
#ifndef RFS_INTEGRATED_RECTYPE
	stRecInput.record_and_type = 0;
#endif
	stRecInput.reserved [0] = 0;
	RS_S8 chnaddr = 1;
	stRecInput.chnbitaddr = &chnaddr;

	stRecInput.start_time	= stRecStart;
	stRecInput.end_time 	= stRecEnd;

	pGetTime->recordSetSize = 0;

	s32FindHandle = rfs_find_start(&stRecInput, NULL);
#endif

	if(s32FindHandle < 0)
	{
		DEBUG("rfs_find_start fail, error code: <%d> ...", s32FindHandle);
		return RS_FAILURE;
	}

	if((s32Ret = rfs_event_seek(s32FindHandle, s32ChnNO, &stRecStart, &stRecEnd, 0)) != 0)
	{
		DEBUG("rfs_event_seek fail, error code: <%d> ...", s32Ret);
		rfs_find_stop(s32FindHandle);
		return RS_FAILURE;
	}

	if ((s32Ret = rfs_get_current_event(s32FindHandle, s32ChnNO, &stOutputEvent)) != 0)
	{
		DEBUG("rfs_get_current_event fail, error code: <%d> ...", s32Ret);
		rfs_find_stop(s32FindHandle);
		return RS_FAILURE;
	}

	rs_memcpy_s(&stTmpEvent, sizeof(output_event_t), &stOutputEvent, sizeof(output_event_t));
	if(1)
	{
		while((stRecStart.datetime !=  stOutputEvent.start_time.datetime) ||
				(stRecEnd.datetime !=  stOutputEvent.end_time.datetime))
		{
			pStart->tm_year   = stOutputEvent.start_time.year + 2000 - 1900;
			pStart->tm_mon    = stOutputEvent.start_time.month - 1;
			pStart->tm_mday   = stOutputEvent.start_time.day;
			pStart->tm_hour   = stOutputEvent.start_time.hour;
			pStart->tm_min    = stOutputEvent.start_time.minute;
			pStart->tm_sec    = stOutputEvent.start_time.second;

			if(pChooseTime->DataFrom > timegm(pStart))
			{
				pGetTime->recordStartSet[pGetTime->recordSetSize] = pChooseTime->DataFrom;
			}
			else
			{
				pGetTime->recordStartSet[pGetTime->recordSetSize] = timegm(pStart);
			}

			pEnd->tm_year   = stOutputEvent.end_time.year + 2000 - 1900;
			pEnd->tm_mon    = stOutputEvent.end_time.month - 1;
			pEnd->tm_mday   = stOutputEvent.end_time.day;
			pEnd->tm_hour   = stOutputEvent.end_time.hour;
			pEnd->tm_min    = stOutputEvent.end_time.minute;
			pEnd->tm_sec    = stOutputEvent.end_time.second;
			if(pChooseTime->DataUntil < timegm(pStart))
			{
				pGetTime->recordStartSet[pGetTime->recordSetSize] = pChooseTime->DataUntil;
			}

            if(++pGetTime->recordSetSize >= 512)
            {
				DEBUG("get record list size max ...");
                break;
            }

			s32Ret = rfs_get_next_event(s32FindHandle, s32ChnNO, &stOutputEvent);
			if(s32Ret == EFS_EVENT_TAIL)/*the last event*/
			{
				DEBUG("rfs_get_next_event over ...");
				rs_memcpy_s(&stOutputEvent, sizeof(output_event_t), &stTmpEvent, sizeof(output_event_t));
				break;
			}
			else if(s32Ret < 0)
			{
				DEBUG("rfs_get_next_event fail, error code: <%d> ...", s32Ret);
				rfs_find_stop(s32FindHandle);
				return RS_FAILURE;
			}
			else    /*current wirting event may update the end_time*/
			{
				rs_memcpy_s(&stTmpEvent, sizeof(output_event_t), &stOutputEvent, sizeof(output_event_t));
			}
		}
	}
	rfs_find_stop(s32FindHandle);
	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetUrl(ONVIF_REPLAY_URI_INFO_TYPE *pGetUrl,int chno)
{
	record_time_t stStart;
	record_time_t stEnd;
	rfs_get_start_end_time(&stStart, &stEnd);

	struct tm stStartTime;
	struct tm stEndTime;

	stStartTime.tm_year   = stStart.year + 2000 - 1900;
	stStartTime.tm_mon    = stStart.month - 1;
	stStartTime.tm_mday   = stStart.day;
	stStartTime.tm_hour   = stStart.hour;
	stStartTime.tm_min    = stStart.minute;
	stStartTime.tm_sec    = stStart.second;

	stEndTime.tm_year   = stEnd.year + 2000 - 1900;
	stEndTime.tm_mon    = stEnd.month - 1;
	stEndTime.tm_mday   = stEnd.day;
	stEndTime.tm_hour   = stEnd.hour;
	stEndTime.tm_min    = stEnd.minute;
	stEndTime.tm_sec    = stEnd.second;

	std::string strIpAddr = GetDevIpAddr(NULL, "eth0");

#ifndef _SUPPORT_CORELIB_RTSP_
	const IpcSysJsonPara::RtspParam_t* pstRtsp = NULL;
	GetStructPtrM(pstRtsp, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);
	rs_sprintf_s(pGetUrl->Url, sizeof(pGetUrl->Url), "rtsp://%s/cam/playback?channel=0%d&starttime=%d-%d-%dT%d:%d:%dZ&endtime=%d-%d-%dT%d:%d:%dZ", \
		strIpAddr.c_str(), chno + 1,pstRtsp->RtspPort, stStartTime.tm_year + 1900, stStartTime.tm_mon + 1, \
		stStartTime.tm_mday, stStartTime.tm_hour, stStartTime.tm_min, stStartTime.tm_sec, stEndTime.tm_year + 1900, stEndTime.tm_mon + 1, \
		stEndTime.tm_mday, stEndTime.tm_hour, stEndTime.tm_min, stEndTime.tm_sec);
#else
	if(pGetUrl->Protocol == ONVIF_TRANSPORT_PROTOCOL_HTTP)
	{
		const IpcSysJsonPara::RecGeneralParam_t* pstRecGenParam =pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RecGeneralParam_t>(IpcSysJsonPara::TYPE_RECORD_GENERAL);
		const IpcSysJsonPara::NetGeneralParam_t* pstNetGeneral = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);

		if(pstNetGeneral->WebPort == 80)
		{
			rs_sprintf_s(pGetUrl->Url, sizeof(pGetUrl->Url), "http://%s/rtsp/playback?channel=%d&subtype=%d&starttime=%d-%d-%dT%d:%d:%dZ&endtime=%d-%d-%dT%d:%d:%dZ&localtime=true", \
			strIpAddr.c_str(),chno + 1,pstRecGenParam[0].RecStreamMode, stStartTime.tm_year + 1900, stStartTime.tm_mon + 1, \
			stStartTime.tm_mday, stStartTime.tm_hour, stStartTime.tm_min, stStartTime.tm_sec, stEndTime.tm_year + 1900, stEndTime.tm_mon + 1, \
			stEndTime.tm_mday, stEndTime.tm_hour, stEndTime.tm_min, stEndTime.tm_sec);
			
		}
		else
		{
			rs_sprintf_s(pGetUrl->Url, sizeof(pGetUrl->Url), "http://%s:%d/rtsp/playback?channel=%d&subtype=%d&starttime=%d-%d-%dT%d:%d:%dZ&endtime=%d-%d-%dT%d:%d:%dZ&localtime=true", \
						strIpAddr.c_str(),pstNetGeneral->WebPort,chno + 1,pstRecGenParam[0].RecStreamMode, stStartTime.tm_year + 1900, stStartTime.tm_mon + 1, \
						stStartTime.tm_mday, stStartTime.tm_hour, stStartTime.tm_min, stStartTime.tm_sec, stEndTime.tm_year + 1900, stEndTime.tm_mon + 1, \
						stEndTime.tm_mday, stEndTime.tm_hour, stEndTime.tm_min, stEndTime.tm_sec);
		}
	}
	else
	{
		const IpcSysJsonPara::RtspParam_t* pstRtsp = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RtspParam_t>(IpcSysJsonPara::TYPE_NETWORK_RTSP);
		rs_sprintf_s(pGetUrl->Url, sizeof(pGetUrl->Url), "rtsp://%s:%d/rtsp/playback?channel=%d&starttime=%d-%d-%dT%d:%d:%dZ&endtime=%d-%d-%dT%d:%d:%dZ&localtime=true", \
			strIpAddr.c_str(),pstRtsp->RtspPort,chno + 1,stStartTime.tm_year + 1900, stStartTime.tm_mon + 1, \
			stStartTime.tm_mday, stStartTime.tm_hour, stStartTime.tm_min, stStartTime.tm_sec, stEndTime.tm_year + 1900, stEndTime.tm_mon + 1, \
			stEndTime.tm_mday, stEndTime.tm_hour, stEndTime.tm_min, stEndTime.tm_sec);
	}
#endif
	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetSdRecAbility(ONVIF_IPC_COMPATIBLE_SDRECORD_INFO_TYPE *pGetSdRecord)
{
	pGetSdRecord->recordCompatible = (RS_S32)pIpcJParmManage().getFuncSwitch()->RecToFileEnable;
	return RS_SUCCESS;
}


RS_S32 OnvifParamAdpter::GetSnapUrlInfo(ONVIF_SNAP_INFO_TYPE *pSnapUrlInfo,char *ProfileToken)
{
	const IpcSysJsonPara::NetGeneralParam_t* pstNetGeneral = NULL;
	GetStructPtrM(pstNetGeneral, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);

	std::string strIpAddr = GetDevIpAddr(NULL, "eth0");
	rs_sprintf_s(pSnapUrlInfo->snapPath, sizeof(pSnapUrlInfo->snapPath), "http://%s:%d/API/OnvifSnapshot/Get?%s", strIpAddr.c_str(), pstNetGeneral->WebPort,ProfileToken);

	printf("\033[1;31;40m<%s>(%d)==== snapPath:%s==== \033[0m\n", __func__, __LINE__,pSnapUrlInfo->snapPath);
	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::OnvifRestionConvert(RS_S32 s32Res, RS_BOOL isSet2Onvif)
{
	RS_S32 s32OnvifRes = 0;

	if(isSet2Onvif)
	{
		switch(s32Res)
		{
			case RES_QVGA:		s32OnvifRes = ONVIF_RESOLUTION_QVGA;		break;
			case RES_720P:		s32OnvifRes = ONVIF_RESOLUTION_720P;		break;
			case RES_1080P:    s32OnvifRes = ONVIF_RESOLUTION_1080P;		break;
			case RES_JUNI_3M:	s32OnvifRes = ONVIF_RESOLUTION_2304x1296;	break;
			case RES_4M:    s32OnvifRes = ONVIF_RESOLUTION_2592x1520;	break;
			case RES_5M:    s32OnvifRes = ONVIF_RESOLUTION_2592x1944;	break;
			case RES_4K:    s32OnvifRes = ONVIF_RESOLUTION_3840x2160;	break;
			case RES_D1:		s32OnvifRes = ONVIF_RESOLUTION_D1_NTSC; 	break;
			case RES_VGA:		s32OnvifRes = ONVIF_RESOLUTION_VGA;			break;
			case RES_960P:		s32OnvifRes = ONVIF_RESOLUTION_960P;		break;
			case RES_3M:    s32OnvifRes = ONVIF_RESOLUTION_2048x1536;	break;
			case RES_MINI_3M:	s32OnvifRes = ONVIF_RESOLUTION_2048x1520;	break;
			case RES_JUNI_4M:	s32OnvifRes = ONVIF_RESOLUTION_2560x1440;	break;
			case RES_JUNI_5M:	s32OnvifRes = ONVIF_RESOLUTION_3072x1728;	break;		
			case RES_JUNI_4K:	s32OnvifRes = ONVIF_RESOLUTION_2880x2160;	break;	
			case RES_12M:    s32OnvifRes = ONVIF_RESOLUTION_4096x3072;	break;

			case RES_FE_240:      s32OnvifRes = ONVIF_RESOLUTION_240x240;		break;
			case RES_FE_256:      s32OnvifRes = ONVIF_RESOLUTION_256x256;		break;
			case RES_FE_480:      s32OnvifRes = ONVIF_RESOLUTION_480x480;		break;
			case RES_FE_512:      s32OnvifRes = ONVIF_RESOLUTION_512x512;		break;
			case RES_FE_720:      s32OnvifRes = ONVIF_RESOLUTION_720x720;		break;
			case RES_FE_1024:	s32OnvifRes = ONVIF_RESOLUTION_1024x1024;	break;
			case RES_FE_1080:	s32OnvifRes = ONVIF_RESOLUTION_1088x1088;	break;
			case RES_FE_1520:	s32OnvifRes = ONVIF_RESOLUTION_1520x1520;	break;
			case RES_FE_1536:	s32OnvifRes = ONVIF_RESOLUTION_1536x1536;	break;
			case RES_FE_1944:	s32OnvifRes = ONVIF_RESOLUTION_1944x1944;	break;
			case RES_FE_2048:	s32OnvifRes = ONVIF_RESOLUTION_2048x2048;	break;
			case RES_FE_2128:	s32OnvifRes = ONVIF_RESOLUTION_2128x2128;	break;
			case RES_FE_2160:	s32OnvifRes = ONVIF_RESOLUTION_2160x2160;	break;
			case RES_9M:    s32OnvifRes = ONVIF_RESOLUTION_3008x3008;	break;
			case RES_WQHD_5M:	s32OnvifRes = ONVIF_RESOLUTION_2880x1620;	break;
			case RES_FE_2560:	s32OnvifRes = ONVIF_RESOLUTION_2560x2560;	break;
			case RES_FE_3000:	s32OnvifRes = ONVIF_RESOLUTION_3000x3000;	break;
			case RES_3840_3000:    s32OnvifRes = ONVIF_RESOLUTION_4000x3000;	break;
			case RES_2688_1520:	s32OnvifRes = ONVIF_RESOLUTION_2688x1520;	break;
		#if !defined(__PLATFORM_MTK_SSC369G__)
			case RES_4512_2512:	s32OnvifRes = ONVIF_RESOLUTION_4512x2512;	break;
		#endif
			default:
			{
				if(pIpcJParmManage().getFuncSwitch()->FishEyeEnable)
				{
					s32OnvifRes = ONVIF_RESOLUTION_1088x1088;	
				}
				else
				{
					s32OnvifRes = ONVIF_RESOLUTION_1080P;
				}
			}
			break;
		}
	}
	else
	{
		switch(s32Res)
		{
		    case ONVIF_RESOLUTION_320x224:
			case ONVIF_RESOLUTION_QVGA:			s32OnvifRes = RES_QVGA;		break;
			case ONVIF_RESOLUTION_D1_NTSC:		s32OnvifRes = RES_D1;	 	break;
			case ONVIF_RESOLUTION_VGA:			s32OnvifRes = RES_VGA;		break;
		    case ONVIF_RESOLUTION_1280x704:
			case ONVIF_RESOLUTION_720P:			s32OnvifRes = RES_720P;    break;
			case ONVIF_RESOLUTION_960P:			s32OnvifRes = RES_960P;    break;
		    case ONVIF_RESOLUTION_1920x1056:
			case ONVIF_RESOLUTION_1080P:		s32OnvifRes = RES_1080P;	break;
			case ONVIF_RESOLUTION_2048x1536:	s32OnvifRes = RES_3M;   break;
			case ONVIF_RESOLUTION_2304x1280:
			case ONVIF_RESOLUTION_2304x1296:	s32OnvifRes = RES_JUNI_3M;	break;
			case ONVIF_RESOLUTION_2048x1520:	s32OnvifRes = RES_MINI_3M;	break;
			case ONVIF_RESOLUTION_2560x1440:	s32OnvifRes = RES_JUNI_4M;	break;
			case ONVIF_RESOLUTION_2592x1504:
			case ONVIF_RESOLUTION_2592x1520:	s32OnvifRes = RES_4M;   break;
			case ONVIF_RESOLUTION_3072x1728:	s32OnvifRes = RES_JUNI_5M;	break;
		    case ONVIF_RESOLUTION_2592x1920:
			case ONVIF_RESOLUTION_2592x1944:	s32OnvifRes = RES_5M;   break;
			case ONVIF_RESOLUTION_2880x2160:	s32OnvifRes = RES_JUNI_4K;	break;
			case ONVIF_RESOLUTION_3840x2144:
			case ONVIF_RESOLUTION_3840x2160:	s32OnvifRes = RES_4K;   break;
			case ONVIF_RESOLUTION_4096x3072:	s32OnvifRes = RES_12M;   break;

			case ONVIF_RESOLUTION_240x240:		s32OnvifRes = RES_FE_240;	    break;
			case ONVIF_RESOLUTION_256x256:		s32OnvifRes = RES_FE_256;	    break;
			case ONVIF_RESOLUTION_480x480:		s32OnvifRes = RES_FE_480;     break;
			case ONVIF_RESOLUTION_512x512:		s32OnvifRes = RES_FE_512;	    break;
			case ONVIF_RESOLUTION_720x720:		s32OnvifRes = RES_FE_720;	    break;
			case ONVIF_RESOLUTION_1024x1024:	s32OnvifRes = RES_FE_1024;	break;
			case ONVIF_RESOLUTION_1088x1088:	s32OnvifRes = RES_FE_1080;	break;
			case ONVIF_RESOLUTION_1520x1520:	s32OnvifRes = RES_FE_1520;	break;
			case ONVIF_RESOLUTION_1536x1536:	s32OnvifRes = RES_FE_1536;	break;
			case ONVIF_RESOLUTION_1944x1944:	s32OnvifRes = RES_FE_1944;	break;
			case ONVIF_RESOLUTION_2048x2048:	s32OnvifRes = RES_FE_2048;	break;
			case ONVIF_RESOLUTION_2128x2128:	s32OnvifRes = RES_FE_2128;	break;
			case ONVIF_RESOLUTION_2160x2160:	s32OnvifRes = RES_FE_2160;	break;
			case ONVIF_RESOLUTION_3008x3008:	s32OnvifRes = RES_9M;   break;
			case ONVIF_RESOLUTION_2880x1620:	s32OnvifRes = RES_WQHD_5M;	break;
			case ONVIF_RESOLUTION_2560x2560:	s32OnvifRes = RES_FE_2560;	break;
			case ONVIF_RESOLUTION_3000x3000:	s32OnvifRes = RES_FE_3000;	break;		
			case ONVIF_RESOLUTION_4000x3000:	s32OnvifRes = RES_3840_3000;   break;
			case ONVIF_RESOLUTION_2688x1520:	s32OnvifRes = RES_2688_1520;   break;
		#if !defined(__PLATFORM_MTK_SSC369G__)
			case ONVIF_RESOLUTION_4512x2512:	s32OnvifRes = RES_4512_2512;   break;
		#endif
			default:
			{
				if(pIpcJParmManage().getFuncSwitch()->FishEyeEnable)
				{
					s32OnvifRes = RES_FE_1080;	
				}
				else
				{
					s32OnvifRes = RES_1080P;
				}
			}
			break;
		}
	}
	return s32OnvifRes;
}

RS_S32 OnvifParamAdpter::msgMainStreamEncodeConfig(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE *pstGetVideoOptions, RS_S32 s32Type,int ChnNum)
{
    MainThread *pCMainthread = MainThread::Instance();
	const IpcSysJsonPara::MainStreamParam_t* pstMainParam = NULL;
	GetStructPtrM(pstMainParam, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);	
	const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
	GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

	RS_S32 s32Size = sizeof(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE);
	pstGetVideoOptions->channel = 0;
	pstGetVideoOptions->sizeH264ProfilesSupported = 1;
	pstGetVideoOptions->H264ProfilesSupported[0] = 0;
	pstGetVideoOptions->EncodingIntervalMax = 1;
	pstGetVideoOptions->EncodingIntervalMin = 1;
	pstGetVideoOptions->encoding = 2;	// H.264
	pstGetVideoOptions->qualityMax = 5;
	pstGetVideoOptions->qualityMin = 0;

	pstGetVideoOptions->bitrateMin = 256;
#ifdef _SUPPORT_URMET_BITRATE_
    pstGetVideoOptions->bitrateMax = 8192;
#else
	if((pIpcJParmManage().getFuncSwitch()->FishEyeEnable || pIpcJParmManage().getFuncSwitch()->IPC4KEnable))
	{
		pstGetVideoOptions->bitrateMax = 16384;
	}
	else
	{
#if defined(_SDK_SC335X_128M_) || defined(_SDK_SC335X_16M_) 
		pstGetVideoOptions->bitrateMax = 4096;
#else
        pstGetVideoOptions->bitrateMax = 8192;
#endif
	}
#endif

    tvsystem_t eFormat = pstCamera->FlickerCtrl ? TS_NTSC : TS_PAL;
    std::vector<Resolution_E> vResList = SensorManage::Instance()->GetResList(ChnNum, MENC_TYPE_BIGSTREAM);

#if defined(_SDK_NT98525_)
    Resolution_E eRes = vResList[vResList.size() - 2];
    pstGetVideoOptions->sizeResolutionsAvailable = vResList.size() - 1;
    pstGetVideoOptions->frameRateMin = 1;
    pstGetVideoOptions->frameRateMax = MediaManage::GetStreamMaxFps(ChnNum, MENC_TYPE_BIGSTREAM, eFormat, eRes);
#else
    pstGetVideoOptions->sizeResolutionsAvailable = vResList.size();
    pstGetVideoOptions->frameRateMin = 1;
    pstGetVideoOptions->frameRateMax = MediaManage::GetStreamMaxFps(ChnNum, MENC_TYPE_BIGSTREAM, eFormat,
                                                                                (Resolution_E)pstMainParam[ChnNum].Resolution);
#endif
	
	for(RS_S32 i = 0; i < pstGetVideoOptions->sizeResolutionsAvailable; i++)
	{
		pstGetVideoOptions->resolutionsArray[i] = OnvifRestionConvert(vResList[i], RS_TRUE);
	}

	pstGetVideoOptions->govLenghtMin = pstGetVideoOptions->frameRateMin;
	pstGetVideoOptions->govLenghtMax = 4 * pstGetVideoOptions->frameRateMax;

	if(C4T_VIDEO_ENCODE2_OPTIONS == s32Type)
	{
		pstGetVideoOptions++;
		s32Size += sizeof(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE);
		pstGetVideoOptions->channel = 0;
		pstGetVideoOptions->EncodingIntervalMax = 1;
		pstGetVideoOptions->EncodingIntervalMin = 1;
		pstGetVideoOptions->encoding = 3;	// H.265
		pstGetVideoOptions->qualityMax = 5;
		pstGetVideoOptions->qualityMin = 0;

		pstGetVideoOptions->bitrateMin = 256;
#ifdef _SUPPORT_URMET_BITRATE_
        pstGetVideoOptions->bitrateMax = 8192;
#else
		if((pIpcJParmManage().getFuncSwitch()->FishEyeEnable || pIpcJParmManage().getFuncSwitch()->IPC4KEnable))
		{
			pstGetVideoOptions->bitrateMax = 16384;
		}
		else
        {
#if defined(_SDK_SC335X_128M_) || defined(_SDK_SC335X_16M_) 
			pstGetVideoOptions->bitrateMax = 4096;
#else
            pstGetVideoOptions->bitrateMax = 8192;
#endif
        }
#endif

        pstGetVideoOptions->sizeResolutionsAvailable = vResList.size();
        pstGetVideoOptions->frameRateMin = 1;
        pstGetVideoOptions->frameRateMax = MediaManage::GetStreamMaxFps(ChnNum, MENC_TYPE_BIGSTREAM, eFormat,
                                                                                    (Resolution_E)pstMainParam[ChnNum].Resolution);
		
		for(RS_S32 i = 0; i < pstGetVideoOptions->sizeResolutionsAvailable; i++)
		{
			pstGetVideoOptions->resolutionsArray[i] = OnvifRestionConvert(vResList[i], RS_TRUE);
		}

		pstGetVideoOptions->govLenghtMin = pstGetVideoOptions->frameRateMin;
		pstGetVideoOptions->govLenghtMax = 4 * pstGetVideoOptions->frameRateMax;
	}

	return s32Size;
}


RS_S32 OnvifParamAdpter::msgSubStreamEncodeConfig(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE *pstGetVideoOptions, RS_S32 s32Type,int ChnNum)
{
    MainThread *pCMainthread = MainThread::Instance();
	const IpcSysJsonPara::MainStreamParam_t* pstMainParam = NULL;
	GetStructPtrM(pstMainParam, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);
	const IpcSysJsonPara::SubStreamParam_t* pstSubParam = NULL;
	GetStructPtrM(pstSubParam, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
	const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
	GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

	RS_S32 s32Size = sizeof(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE);
	tvsystem_t eFormat = pstCamera->FlickerCtrl ? TS_NTSC : TS_PAL;
	pstGetVideoOptions->channel = 1;
	pstGetVideoOptions->sizeH264ProfilesSupported = 1;
	pstGetVideoOptions->H264ProfilesSupported[0] = 0;
	pstGetVideoOptions->EncodingIntervalMax = 1;
	pstGetVideoOptions->EncodingIntervalMin = 1;
	pstGetVideoOptions->encoding = 2;	// H.264
	pstGetVideoOptions->qualityMax = 5;
	pstGetVideoOptions->qualityMin = 0;

	pstGetVideoOptions->bitrateMin = 128;

#ifdef _SUPPORT_URMET_BITRATE_
	pstGetVideoOptions->bitrateMax = 5120;
#else
#if defined(_SDK_SC335X_128M_) || defined(_SDK_SC335X_16M_) 
	pstGetVideoOptions->bitrateMax = 1024;
#else
	pstGetVideoOptions->bitrateMax = 4096;
#endif
#endif

	int sizeResolutionsAvailable = 0;
    std::vector<Resolution_E> vResList = SensorManage::Instance()->GetResList(ChnNum, MENC_TYPE_SMALLSTREAM);

	for (const auto &pair : vResList)
	{
		if(ProductType::Instance()->GetProductTypeInfo()->sensorType[ChnNum] == SENSOR_OV12895_9M)
		{
			if(pstMainParam->Resolution == RES_3840_3000)
			{
				if(pair != RES_VGA && pair != RES_960P)
					continue;
			}
			else
			{
				if(pair == RES_VGA || pair == RES_960P)
					continue;
			}
		}
#if defined(__PLATFORM_NT9852X__)
		if(pIpcJParmManage().getFuncSwitch()->CGJFlag)
		{
			IpcSysJsonPara::CoverParam_t(*pstCover)[MAX_COVER_NUM] = NULL;
			GetStructPtrArrayM(pstCover, IpcSysJsonPara::CoverParam_t, IpcSysJsonPara::TYPE_LIVE_COVER, MAX_COVER_NUM);
			if (!pstCover[0][0].CoverEnable && (pair == RES_QVGA))
			{
				continue;
			}
		}
#endif

		pstGetVideoOptions->resolutionsArray[sizeResolutionsAvailable] = OnvifRestionConvert(pair, RS_TRUE);
		sizeResolutionsAvailable++;
	}
	pstGetVideoOptions->sizeResolutionsAvailable = sizeResolutionsAvailable;

	pstGetVideoOptions->frameRateMin = 1;
#ifdef _SDK_SC327DE_128M_
	if(ProductType::Instance()->GetProductTypeInfo()->sensorType[ChnNum] == SENSOR_SC5235)
	{
		pstGetVideoOptions->frameRateMax = 20;
	}
	else
	{
		pstGetVideoOptions->frameRateMax = (eFormat == TS_PAL) ? 25 : 30;
	}
#else	
	pstGetVideoOptions->frameRateMax = MediaManage::GetStreamMaxFps(ChnNum, MENC_TYPE_SMALLSTREAM, eFormat,
                                                                                (Resolution_E)pstSubParam[ChnNum].Resolution);
#endif
	pstGetVideoOptions->govLenghtMin = pstGetVideoOptions->frameRateMin;
	pstGetVideoOptions->govLenghtMax = 4 * pstGetVideoOptions->frameRateMax;

	if(C4T_VIDEO_ENCODE2_OPTIONS == s32Type)
	{
		pstGetVideoOptions++;
		s32Size += sizeof(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE);
		pstGetVideoOptions->channel = 1;
		pstGetVideoOptions->EncodingIntervalMax = 1;
		pstGetVideoOptions->EncodingIntervalMin = 1;
		pstGetVideoOptions->encoding = 3;	// H.265
		pstGetVideoOptions->qualityMax = 5;
		pstGetVideoOptions->qualityMin = 0;

		pstGetVideoOptions->bitrateMin = 128;

#ifdef _SUPPORT_URMET_BITRATE_
		pstGetVideoOptions->bitrateMax = 5120;
#else
#if defined(_SDK_SC335X_128M_) || defined(_SDK_SC335X_16M_) 
        pstGetVideoOptions->bitrateMax = 1024;
#else
		pstGetVideoOptions->bitrateMax = 4096;
#endif
#endif
		sizeResolutionsAvailable = 0;
		for (const auto &pair : vResList)
		{
			if(ProductType::Instance()->GetProductTypeInfo()->sensorType[ChnNum] == SENSOR_OV12895_9M)
			{
				if(pstMainParam->Resolution == RES_3840_3000)
				{
					if(pair != RES_VGA && pair != RES_960P)
						continue;
				}
				else
				{
					if(pair == RES_VGA || pair == RES_960P)
						continue;
				}		
			}	
#if defined(__PLATFORM_NT9852X__)
			if(pIpcJParmManage().getFuncSwitch()->CGJFlag)
			{
				IpcSysJsonPara::CoverParam_t(*pstCover)[MAX_COVER_NUM] = NULL;
				GetStructPtrArrayM(pstCover, IpcSysJsonPara::CoverParam_t, IpcSysJsonPara::TYPE_LIVE_COVER, MAX_COVER_NUM);
				if (!pstCover[0][0].CoverEnable && (pair == RES_QVGA))
				{
					continue;
				}
			}
#endif
			pstGetVideoOptions->resolutionsArray[sizeResolutionsAvailable] = OnvifRestionConvert(pair, RS_TRUE);
			sizeResolutionsAvailable++;
		}
		pstGetVideoOptions->sizeResolutionsAvailable = sizeResolutionsAvailable;

		pstGetVideoOptions->frameRateMin = 1;
#ifdef _SDK_SC327DE_128M_
		pstGetVideoOptions->frameRateMax = ProductType::Instance()->GetProductTypeInfo()->sensorType[ChnNum] == SENSOR_SC5235 ? 20:30;
#else
		pstGetVideoOptions->frameRateMax = MediaManage::GetStreamMaxFps(ChnNum, MENC_TYPE_SMALLSTREAM, eFormat,
                                                                                    (Resolution_E)pstSubParam[ChnNum].Resolution);
#endif
		pstGetVideoOptions->govLenghtMin = pstGetVideoOptions->frameRateMin;
		pstGetVideoOptions->govLenghtMax = 4 * pstGetVideoOptions->frameRateMax;
	}

	/* Support mjpeg */
	if(pIpcJParmManage().getFuncSwitch()->JPEGEnable)
	{
		ONVIF_VIDEO_ENCODE_OPTIONS_TYPE *spcltmpOet = pstGetVideoOptions;
		rs_memcpy_s(++pstGetVideoOptions, sizeof(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE), spcltmpOet, sizeof(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE));
		s32Size += sizeof(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE);
		pstGetVideoOptions->channel = 1;
		pstGetVideoOptions->EncodingIntervalMax = 1;
		pstGetVideoOptions->EncodingIntervalMin = 1;
		pstGetVideoOptions->encoding = 0;	// MJPEG
		pstGetVideoOptions->qualityMax = 5;
		pstGetVideoOptions->qualityMin = 0;
		
		pstGetVideoOptions->bitrateMin = 128;
#ifdef _SUPPORT_URMET_BITRATE_
		pstGetVideoOptions->bitrateMax = 5120;
#else
		pstGetVideoOptions->bitrateMax = 4096;
#endif	
		sizeResolutionsAvailable = 0;
		for (const auto &pair : vResList)
		{
			if(ProductType::Instance()->GetProductTypeInfo()->sensorType[ChnNum] == SENSOR_OV12895_9M)
			{
				if(pstMainParam->Resolution == RES_3840_3000)
				{
					if(pair != RES_VGA && pair != RES_960P)
						continue;
				}
				else
				{
					if(pair == RES_VGA || pair == RES_960P)
						continue;
				}		
			}
			#if defined(__PLATFORM_NT9852X__)
			if(pIpcJParmManage().getFuncSwitch()->CGJFlag)
			{
				IpcSysJsonPara::CoverParam_t(*pstCover)[MAX_COVER_NUM] = NULL;
				GetStructPtrArrayM(pstCover, IpcSysJsonPara::CoverParam_t, IpcSysJsonPara::TYPE_LIVE_COVER, MAX_COVER_NUM);
				if (!pstCover[0][0].CoverEnable && (pair == RES_QVGA))
				{
					continue;
				}
			}
			#endif
			pstGetVideoOptions->resolutionsArray[sizeResolutionsAvailable] = OnvifRestionConvert(pair, RS_TRUE);
			sizeResolutionsAvailable++;
		}
		pstGetVideoOptions->sizeResolutionsAvailable = sizeResolutionsAvailable;
		
		pstGetVideoOptions->frameRateMin = 1;
#ifdef _SDK_SC327DE_128M_
		if(ProductType::Instance()->GetProductTypeInfo()->sensorType[ChnNum] == SENSOR_SC5235)
		{
			pstGetVideoOptions->frameRateMax = 20;
		}
		else
		{
			pstGetVideoOptions->frameRateMax = (eFormat == TS_PAL) ? 25:30;
		}
#else
		pstGetVideoOptions->frameRateMax = MediaManage::GetStreamMaxFps(ChnNum, MENC_TYPE_SMALLSTREAM, eFormat,
                                                                                    (Resolution_E)pstSubParam[ChnNum].Resolution);
#endif
		pstGetVideoOptions->govLenghtMin = pstGetVideoOptions->frameRateMin;
		pstGetVideoOptions->govLenghtMax = 4 * pstGetVideoOptions->frameRateMax;
	}

	return s32Size;
}

RS_S32 OnvifParamAdpter::msgMobileStreamEncodeConfig(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE *pstGetVideoOptions, RS_S32 s32Type,int ChnNum)
{
    MainThread *pCMainthread = MainThread::Instance();
	const IpcSysJsonPara::MainStreamParam_t* pstMainParam = NULL;
	GetStructPtrM(pstMainParam, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);
	const IpcSysJsonPara::MobileStreamParam_t* pstMobileParam = NULL;
	GetStructPtrM(pstMobileParam, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);
	const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
	GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

	RS_S32 s32Size = sizeof(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE);
	tvsystem_t eFormat = pstCamera->FlickerCtrl ? TS_NTSC : TS_PAL;
	pstGetVideoOptions->channel = 2;
	pstGetVideoOptions->sizeH264ProfilesSupported = 1;
	pstGetVideoOptions->H264ProfilesSupported[0] = 0;
	pstGetVideoOptions->EncodingIntervalMax = 1;
	pstGetVideoOptions->EncodingIntervalMin = 1;
	pstGetVideoOptions->encoding = 2;	// H.264
	pstGetVideoOptions->qualityMax = 5;
	pstGetVideoOptions->qualityMin = 0;

	pstGetVideoOptions->bitrateMin = 8;
#ifdef _SUPPORT_URMET_BITRATE_
    pstGetVideoOptions->bitrateMax = 5120;
#else
    pstGetVideoOptions->bitrateMax = 1536;
#endif

	int sizeResolutionsAvailable = 0;
    std::vector<Resolution_E> vResList = SensorManage::Instance()->GetResList(ChnNum, MENC_TYPE_MOBILESTREAM);

	for (const auto &pair : vResList)
	{
		if(ProductType::Instance()->GetProductTypeInfo()->sensorType[ChnNum] == SENSOR_OV12895_9M)
		{
			if(pstMainParam->Resolution == RES_3840_3000)
			{
				if(pair != RES_VGA )
					continue;
			}
			else
			{
				if(pair == RES_VGA)
					continue;
			}
		}
		#if defined(__PLATFORM_NT9852X__)
		if(pIpcJParmManage().getFuncSwitch()->CGJFlag)
		{
			IpcSysJsonPara::CoverParam_t(*pstCover)[MAX_COVER_NUM] = NULL;
			GetStructPtrArrayM(pstCover, IpcSysJsonPara::CoverParam_t, IpcSysJsonPara::TYPE_LIVE_COVER, MAX_COVER_NUM);
			if (!pstCover[0][0].CoverEnable && (pair == RES_QVGA))
			{
				continue;
			}
		}
		#endif
		pstGetVideoOptions->resolutionsArray[sizeResolutionsAvailable] = OnvifRestionConvert(pair, RS_TRUE);
		sizeResolutionsAvailable++;
	}
	pstGetVideoOptions->sizeResolutionsAvailable = sizeResolutionsAvailable;

	pstGetVideoOptions->frameRateMin = 1;
#ifdef _SDK_SC327DE_128M_
	if(ProductType::Instance()->GetProductTypeInfo()->sensorType[ChnNum] == SENSOR_SC5235)
	{
		pstGetVideoOptions->frameRateMax =  20;
	}
	else
	{
		pstGetVideoOptions->frameRateMax = (eFormat == TS_PAL) ? 25 : 30;
	}
#else
	pstGetVideoOptions->frameRateMax = MediaManage::GetStreamMaxFps(ChnNum, MENC_TYPE_MOBILESTREAM, eFormat,
                                                                                (Resolution_E)pstMobileParam[ChnNum].Resolution);
#endif
	pstGetVideoOptions->govLenghtMin = pstGetVideoOptions->frameRateMin;
	pstGetVideoOptions->govLenghtMax = 4 * pstGetVideoOptions->frameRateMax;

	if(C4T_VIDEO_ENCODE2_OPTIONS == s32Type)
	{
		pstGetVideoOptions++;
		s32Size += sizeof(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE);
		pstGetVideoOptions->channel = 2;
		pstGetVideoOptions->EncodingIntervalMax = 1;
		pstGetVideoOptions->EncodingIntervalMin = 1;
		pstGetVideoOptions->encoding = 3;	// H.265
		pstGetVideoOptions->qualityMax = 5;
		pstGetVideoOptions->qualityMin = 0;

		pstGetVideoOptions->bitrateMin = 8;
#ifdef _SUPPORT_URMET_BITRATE_
        pstGetVideoOptions->bitrateMax = 5120;
#else
        pstGetVideoOptions->bitrateMax = 1536;
#endif

		sizeResolutionsAvailable = 0;
		for (const auto &pair : vResList)
		{
			if(ProductType::Instance()->GetProductTypeInfo()->sensorType[ChnNum] == SENSOR_OV12895_9M)
			{
				if(pstMainParam->Resolution == RES_3840_3000)
				{
					if(pair != RES_VGA )
						continue;
				}
				else
				{
					if(pair == RES_VGA)
						continue;
				}
			}
#if defined(__PLATFORM_NT9852X__)
			if(pIpcJParmManage().getFuncSwitch()->CGJFlag)
			{
				IpcSysJsonPara::CoverParam_t(*pstCover)[MAX_COVER_NUM] = NULL;
				GetStructPtrArrayM(pstCover, IpcSysJsonPara::CoverParam_t, IpcSysJsonPara::TYPE_LIVE_COVER, MAX_COVER_NUM);
				if (!pstCover[0][0].CoverEnable && (pair == RES_QVGA))
				{
					continue;
				}
			}
#endif
			pstGetVideoOptions->resolutionsArray[sizeResolutionsAvailable] = OnvifRestionConvert(pair, RS_TRUE);
			sizeResolutionsAvailable++;
		}
		pstGetVideoOptions->sizeResolutionsAvailable = sizeResolutionsAvailable;

		pstGetVideoOptions->frameRateMin = 1;
#ifdef _SDK_SC327DE_128M_
		if(ProductType::Instance()->GetProductTypeInfo()->sensorType[ChnNum] == SENSOR_SC5235)
		{
			pstGetVideoOptions->frameRateMax = 20;
		}
		else
		{
			pstGetVideoOptions->frameRateMax = (eFormat == TS_PAL) ? 25 : 30;
		}
#else
		pstGetVideoOptions->frameRateMax = MediaManage::GetStreamMaxFps(ChnNum, MENC_TYPE_MOBILESTREAM, eFormat,
                                                                                    (Resolution_E)pstMobileParam[ChnNum].Resolution);
#endif
		pstGetVideoOptions->govLenghtMin = pstGetVideoOptions->frameRateMin;
		pstGetVideoOptions->govLenghtMax = 4 * pstGetVideoOptions->frameRateMax;
	}

	return s32Size;
}

RS_S32 OnvifParamAdpter::msgAllStreamEncodeConfig(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE *pstGetVideoOptions, RS_S32 s32Type)
{
    MainThread *pCMainthread = MainThread::Instance();

	const IpcSysJsonPara::MainStreamParam_t* pstMainParam = NULL;
	GetStructPtrM(pstMainParam, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);									
	const IpcSysJsonPara::SubStreamParam_t* pstSubParam = NULL;
	GetStructPtrM(pstSubParam, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
	
	const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
	GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
	const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
	GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);

	RS_S32 s32Size = sizeof(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE);
	tvsystem_t eFormat = pstCamera->FlickerCtrl ? TS_NTSC : TS_PAL;

	pstGetVideoOptions->channel = 3;
	pstGetVideoOptions->sizeH264ProfilesSupported = 1;
	pstGetVideoOptions->H264ProfilesSupported[0] = 0;
	pstGetVideoOptions->EncodingIntervalMax = 1;
	pstGetVideoOptions->EncodingIntervalMin = 1;
	pstGetVideoOptions->encoding = 2;
	pstGetVideoOptions->qualityMax = 5;
	pstGetVideoOptions->qualityMin = 0;

	pstGetVideoOptions->bitrateMin = 256;
#ifdef _SUPPORT_URMET_BITRATE_
    pstGetVideoOptions->bitrateMax = 8192;
#else
	if((pIpcJParmManage().getFuncSwitch()->FishEyeEnable || pIpcJParmManage().getFuncSwitch()->IPC4KEnable))
	{
		pstGetVideoOptions->bitrateMax = 16384;
	}
	else
	{
        pstGetVideoOptions->bitrateMax = 8192;
    }
#endif

    std::vector<Resolution_E> vMainResList = SensorManage::Instance()->GetResList(0, MENC_TYPE_BIGSTREAM);
    std::vector<Resolution_E> vSubResList = SensorManage::Instance()->GetResList(0, MENC_TYPE_SMALLSTREAM);

	if(pstKeyParam->SensorType == SENSOR_IMX326_5M && pIpcJParmManage().getFuncSwitch()->FishEyeResolutionEnable)
	{
		RS_S32 availableRes[2]= {0};
		availableRes[0] = vMainResList.size() - 7;
		availableRes[1] = vSubResList.size() - 3;
		pstGetVideoOptions->sizeResolutionsAvailable = availableRes[0] + availableRes[1];
		for(RS_S32 i = 0; i < pstGetVideoOptions->sizeResolutionsAvailable; i++)
		{
			if(i < availableRes[1])
			{
				pstGetVideoOptions->resolutionsArray[i] = OnvifRestionConvert(vSubResList[i + 3], RS_TRUE);
			}
			else
			{
				pstGetVideoOptions->resolutionsArray[i] = OnvifRestionConvert(vMainResList[i - availableRes[1] + 7], RS_TRUE);
			}
		}
	}
	else
	{
#if defined(_SDK_NT98525_)
		if(pstMainParam->VideoType == VT_H264)
		{
			pstGetVideoOptions->sizeResolutionsAvailable = vMainResList.size() - 1;
			if(pstMainParam->Resolution == RES_WQHD_5M)
			{
				Resolution_E eRes = vMainResList[vMainResList.size() - 2];
				pstGetVideoOptions->frameRateMin = 1;
				pstGetVideoOptions->frameRateMax = MediaManage::GetStreamMaxFps(0, MENC_TYPE_BIGSTREAM, eFormat, eRes);
			}
			else
			{
				pstGetVideoOptions->frameRateMin = 1;
				pstGetVideoOptions->frameRateMax = MediaManage::GetStreamMaxFps(0, MENC_TYPE_BIGSTREAM, eFormat,
                                                                                            (Resolution_E)pstMainParam[0].Resolution);
			}
		}
		else
#endif
		{
			pstGetVideoOptions->sizeResolutionsAvailable = vMainResList.size();
			pstGetVideoOptions->frameRateMin = 1;
			pstGetVideoOptions->frameRateMax = MediaManage::GetStreamMaxFps(0, MENC_TYPE_BIGSTREAM, eFormat,
                                                                                        (Resolution_E)pstMainParam[0].Resolution);
		}
		
		DEBUG("[%s]<%d>-------sizeResolutionsAvailable: %d\n",__func__,__LINE__,pstGetVideoOptions->sizeResolutionsAvailable);

		pstGetVideoOptions->sizeResolutionsAvailable += vSubResList.size();

		for(RS_S32 i = 0; i < pstGetVideoOptions->sizeResolutionsAvailable; i++)
		{
			if(i < vSubResList.size())
			{
				pstGetVideoOptions->resolutionsArray[i] = OnvifRestionConvert(vSubResList[i], RS_TRUE);
			}
			else
			{
				pstGetVideoOptions->resolutionsArray[i] = OnvifRestionConvert(vMainResList[i - vSubResList.size()], RS_TRUE);
			}
		}
	}
	#if defined(__PLATFORM_NT9852X__)
		pstGetVideoOptions->resolutionAlign.isAlign = RS_TRUE;
		pstGetVideoOptions->resolutionAlign.widthAlignBit = 16;
		pstGetVideoOptions->resolutionAlign.heightAlignBit = 8;
	#else
		pstGetVideoOptions->resolutionAlign.isAlign = RS_FALSE;
	#endif
    pstGetVideoOptions->govLenghtMin = pstGetVideoOptions->frameRateMin;
	pstGetVideoOptions->govLenghtMax = 4 * pstGetVideoOptions->frameRateMax;

	if(C4T_VIDEO_ENCODE2_OPTIONS == s32Type)
	{
		pstGetVideoOptions++;
		s32Size += sizeof(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE);
		pstGetVideoOptions->channel = 3;
		pstGetVideoOptions->EncodingIntervalMax = 1;
		pstGetVideoOptions->EncodingIntervalMin = 1;
		pstGetVideoOptions->encoding = 3;	// H.265
		pstGetVideoOptions->qualityMax = 5;
		pstGetVideoOptions->qualityMin = 0;

		pstGetVideoOptions->bitrateMin = 256;
#ifdef _SUPPORT_URMET_BITRATE_
        pstGetVideoOptions->bitrateMax = 8192;
#else
		if((pIpcJParmManage().getFuncSwitch()->FishEyeEnable || pIpcJParmManage().getFuncSwitch()->IPC4KEnable))
		{
			pstGetVideoOptions->bitrateMax = 16384;
		}
		else
    	{
            pstGetVideoOptions->bitrateMax = 8192;
        }
#endif

		if(pstKeyParam->SensorType == SENSOR_IMX326_5M && pIpcJParmManage().getFuncSwitch()->FishEyeResolutionEnable)
		{
			RS_S32 availableRes[2]= {0};
			availableRes[0] = vMainResList.size() - 7;
			availableRes[1] = vSubResList.size() - 3;
			pstGetVideoOptions->sizeResolutionsAvailable = availableRes[0] + availableRes[1];
			for(RS_S32 i = 0; i < pstGetVideoOptions->sizeResolutionsAvailable; i++)
			{
				if(i < availableRes[1])
				{
					pstGetVideoOptions->resolutionsArray[i] = OnvifRestionConvert(vSubResList[i + 3], RS_TRUE);
				}
				else
				{
					pstGetVideoOptions->resolutionsArray[i] = OnvifRestionConvert(vMainResList[i - availableRes[1] + 7], RS_TRUE);
				}
			}
		}
		else
		{
#if defined(_SDK_NT98525_)
			if(pstMainParam->VideoType == VT_H264)
			{
				pstGetVideoOptions->sizeResolutionsAvailable = vMainResList.size();
				if(pstMainParam->Resolution == RES_WQHD_5M)
				{
					Resolution_E eRes = vMainResList[vMainResList.size() - 2];
					pstGetVideoOptions->frameRateMin = 1;
					pstGetVideoOptions->frameRateMax = MediaManage::GetStreamMaxFps(0, MENC_TYPE_BIGSTREAM, eFormat, eRes);
				}
				else
				{
					pstGetVideoOptions->frameRateMin = 1;
					pstGetVideoOptions->frameRateMax = MediaManage::GetStreamMaxFps(0, MENC_TYPE_BIGSTREAM, eFormat,
                                                                                                (Resolution_E)pstMainParam[0].Resolution);
				}
			}
			else
#endif
			{
				pstGetVideoOptions->sizeResolutionsAvailable = vMainResList.size();
				pstGetVideoOptions->frameRateMin = 1;
				pstGetVideoOptions->frameRateMax = MediaManage::GetStreamMaxFps(0, MENC_TYPE_BIGSTREAM, eFormat,
                                                                                            (Resolution_E)pstMainParam[0].Resolution);
			}
			
			pstGetVideoOptions->sizeResolutionsAvailable += vSubResList.size();

			for(RS_S32 i = 0; i < pstGetVideoOptions->sizeResolutionsAvailable; i++)
			{
				if(i < vSubResList.size())
				{
					pstGetVideoOptions->resolutionsArray[i] = OnvifRestionConvert(vSubResList[i], RS_TRUE);
				}
				else
				{
					pstGetVideoOptions->resolutionsArray[i] = OnvifRestionConvert(vMainResList[i - vSubResList.size()], RS_TRUE);
				}
			}
		}
		#if defined(__PLATFORM_NT9852X__)
		pstGetVideoOptions->resolutionAlign.isAlign = RS_TRUE;
		pstGetVideoOptions->resolutionAlign.widthAlignBit = 16;
		pstGetVideoOptions->resolutionAlign.heightAlignBit = 8;
		#else
		pstGetVideoOptions->resolutionAlign.isAlign = RS_FALSE;
		#endif
        pstGetVideoOptions->govLenghtMin = pstGetVideoOptions->frameRateMin;
		pstGetVideoOptions->govLenghtMax = 4 * pstGetVideoOptions->frameRateMax;
	}

	/* Support mjpeg */
	if(pIpcJParmManage().getFuncSwitch()->JPEGEnable)
	{
		ONVIF_VIDEO_ENCODE_OPTIONS_TYPE *spcltmpOet = pstGetVideoOptions;
		rs_memcpy_s(++pstGetVideoOptions, sizeof(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE), spcltmpOet, sizeof(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE));
		s32Size += sizeof(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE);
		pstGetVideoOptions->channel = 3;
		pstGetVideoOptions->EncodingIntervalMax = 1;
		pstGetVideoOptions->EncodingIntervalMin = 1;
		pstGetVideoOptions->encoding = 0;	// MJPEG
		pstGetVideoOptions->qualityMax = 5;
		pstGetVideoOptions->qualityMin = 0;
		
		pstGetVideoOptions->bitrateMin = 128;
#ifdef _SUPPORT_URMET_BITRATE_
        pstGetVideoOptions->bitrateMax = 5120;
#else
        pstGetVideoOptions->bitrateMax = 4096;
#endif
		pstGetVideoOptions->sizeResolutionsAvailable = vSubResList.size();
		for (int i = 0; i < pstGetVideoOptions->sizeResolutionsAvailable; i++)
		{
			pstGetVideoOptions->resolutionsArray[i] = OnvifRestionConvert(vSubResList[i], RS_TRUE);
		}
		
		pstGetVideoOptions->frameRateMin = 1;
		pstGetVideoOptions->frameRateMax = MediaManage::GetStreamMaxFps(0, MENC_TYPE_SMALLSTREAM, eFormat,
                                                                                    (Resolution_E)pstSubParam[0].Resolution);
		pstGetVideoOptions->govLenghtMin = pstGetVideoOptions->frameRateMin;
		pstGetVideoOptions->govLenghtMax = 4 * pstGetVideoOptions->frameRateMax;
	}

	return s32Size;
}

/* config for C4T_VIDEO_ENCODE_OPTIONS */
RS_S32 OnvifParamAdpter::GetVideoStreamRange(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE *pGetVideoOptions, int chno)
{
	int ChnNum = 0,StreamType = 0;
	int streamNumperChn;
#ifdef NOT_SUPPORT_MOBILESTREAM
	streamNumperChn = 2;
#else
	streamNumperChn = 3;
#endif
	if(chno == -1)
	{
		StreamType = 3;
	}
	else
	{
		ChnNum = chno/streamNumperChn; 
		StreamType = chno % streamNumperChn; 
	}

	RS_S32 s32Size = 0;

	switch(StreamType)
	{
		case 0:
		{
			s32Size = msgMainStreamEncodeConfig(pGetVideoOptions, C4T_VIDEO_ENCODE_OPTIONS,ChnNum);
			break;
		}
		case 1:
		{
			s32Size = msgSubStreamEncodeConfig(pGetVideoOptions, C4T_VIDEO_ENCODE_OPTIONS,ChnNum);
			break;
		}
		case 2:
		{
			if (MediaManage::IsChnSupportMobileStream(ChnNum))
			    s32Size = msgMobileStreamEncodeConfig(pGetVideoOptions, C4T_VIDEO_ENCODE_OPTIONS,ChnNum);
			break;
		}
		case 3:
		{
			s32Size = msgAllStreamEncodeConfig(pGetVideoOptions, C4T_VIDEO_ENCODE_OPTIONS);
			break;
		}
		default:
		{
			DEBUG("Error StreamType:%d", StreamType);
			break;
		}
	}

	return s32Size;
}

/* config for C4T_VIDEO_ENCODE2_OPTIONS */
RS_S32 OnvifParamAdpter::GetVideoStreamRange2(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE *pGetVideoOptions, int chno)
{
	int ChnNum = 0,StreamType = 0;
	int streamNumperChn;
#ifdef NOT_SUPPORT_MOBILESTREAM
	streamNumperChn = 2;
#else
	streamNumperChn = 3;
#endif
	if(chno == -1)
	{
		StreamType = 3;
	}
	else
	{
		ChnNum = chno/streamNumperChn; 
		StreamType = chno % streamNumperChn; 
	}

	RS_S32 s32Size = 0;

	switch(StreamType)
	{
		case 0:
		{
			s32Size = msgMainStreamEncodeConfig(pGetVideoOptions, C4T_VIDEO_ENCODE2_OPTIONS,ChnNum);
			break;
		}
		case 1:
		{
			s32Size = msgSubStreamEncodeConfig(pGetVideoOptions, C4T_VIDEO_ENCODE2_OPTIONS,ChnNum);
			break;
		}
		case 2:
		{
			if (MediaManage::IsChnSupportMobileStream(ChnNum))
			    s32Size = msgMobileStreamEncodeConfig(pGetVideoOptions, C4T_VIDEO_ENCODE2_OPTIONS,ChnNum);
			break;
		}
		case 3:
		{
			s32Size = msgAllStreamEncodeConfig(pGetVideoOptions, C4T_VIDEO_ENCODE2_OPTIONS);
			break;
		}
		default:
		{
			DEBUG("Error StreamType:%d", StreamType);
			break;
		}
	}

	return s32Size;
}

RS_S32 OnvifParamAdpter::GetVideoStreamInfo(ONVIF_VIDEO_ENCODE_TYPE *pGetVideoStream, int chno)
{
	if(!pGetVideoStream)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}

	int ChnNum = 0,StreamType = 0;
	int streamNumperChn;
#ifdef NOT_SUPPORT_MOBILESTREAM
	streamNumperChn = 2;
#else
	streamNumperChn = 3;
#endif
	ChnNum = chno/streamNumperChn; 
	StreamType = chno % streamNumperChn; 

    MainThread *pCMainthread = MainThread::Instance();

	const IpcSysJsonPara::MulticastParam_t* pstMulticastParam = NULL;
	GetStructPtrM(pstMulticastParam, IpcSysJsonPara::MulticastParam_t, IpcSysJsonPara::TYPE_NETWORK_MULTICAST);

	RS_U8 u8Resolution, u8Encoding;

    switch(StreamType)
    {
        case 2:
        {
    		const IpcSysJsonPara::MobileStreamParam_t* pstMobileParam = NULL;
			GetStructPtrM(pstMobileParam, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);
    		pGetVideoStream->chno = ONVIF_VIDEO_ENCODE_CHNO_2;
    		u8Encoding = pstMobileParam[ChnNum].VideoType;
    		u8Resolution = pstMobileParam[ChnNum].Resolution;

    		if (pstMobileParam[ChnNum].BitrateMode == 1)
    		{
				pGetVideoStream->bitrate = pstMobileParam[ChnNum].CustomBitrate;
    		}
    		else
    		{
				pGetVideoStream->bitrate = MediaManage::GetSubStreamBitrate((SUB_BitrateMode_E)pstMobileParam[ChnNum].Bitrate);
    		}

    		pGetVideoStream->frameRate = pstMobileParam[ChnNum].Fps;
    		pGetVideoStream->quality = pstMobileParam[ChnNum].VideoQuality;	
    		pGetVideoStream->IFrameIterval = 1;
    		pGetVideoStream->govLenght = pstMobileParam[ChnNum].IFrameInterval;

    		if(pstMobileParam[ChnNum].BitrateType)
    		{
    			pGetVideoStream->constBitRate = 0;
    		}
    		else
    		{
    			pGetVideoStream->constBitRate = 1;
    		}

    		pGetVideoStream->ProfileLevel = pstMobileParam[ChnNum].ProfileLevel;
    		rs_snprintf_s(pGetVideoStream->multicast_addr, sizeof(pGetVideoStream->multicast_addr), sizeof(pGetVideoStream->multicast_addr)-1, "%s", pstMulticastParam->MobileMulticastAddr);
    		pGetVideoStream->multicast_port = pstMulticastParam->MobileMulticastPort;
    	}
            break;
        case 1:
        {
    		const IpcSysJsonPara::SubStreamParam_t* pstSubParam = NULL;
			GetStructPtrM(pstSubParam, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
    		pGetVideoStream->chno = ONVIF_VIDEO_ENCODE_CHNO_1;
    		u8Encoding = pstSubParam[ChnNum].VideoType;		
    		u8Resolution = pstSubParam[ChnNum].Resolution;

    		if (pstSubParam[ChnNum].BitrateMode == 1)
    		{
    			pGetVideoStream->bitrate = pstSubParam[ChnNum].CustomBitrate;
    		}
    		else
    		{
    			pGetVideoStream->bitrate = MediaManage::GetSubStreamBitrate((SUB_BitrateMode_E)pstSubParam[ChnNum].Bitrate);
    		}

    		pGetVideoStream->frameRate = pstSubParam[ChnNum].Fps;
    		pGetVideoStream->quality = pstSubParam[ChnNum].VideoQuality;		
    		pGetVideoStream->IFrameIterval = 1;
    		pGetVideoStream->govLenght = pstSubParam[ChnNum].IFrameInterval;

    		if(pstSubParam[ChnNum].BitrateType)
    		{
    			pGetVideoStream->constBitRate = 0;
    		}
    		else
    		{
    			pGetVideoStream->constBitRate = 1;
    		}

    		pGetVideoStream->ProfileLevel = pstSubParam[ChnNum].ProfileLevel;
    		rs_snprintf_s(pGetVideoStream->multicast_addr, sizeof(pGetVideoStream->multicast_addr), sizeof(pGetVideoStream->multicast_addr)-1, "%s", pstMulticastParam->SubMulticastAddr);
    		pGetVideoStream->multicast_port = pstMulticastParam->SubMulticastPort;
    	}
            break;
        case 0:
        default:
        {		     
            const IpcSysJsonPara::MainStreamParam_t* pstMainParam = NULL;
			GetStructPtrM(pstMainParam, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);

    		pGetVideoStream->chno = ONVIF_VIDEO_ENCODE_CHNO_0;
    		u8Encoding = pstMainParam[ChnNum].VideoType;
    		#if defined(_SDK_NT98525_)
			if((u8Resolution == RES_WQHD_5M) && (u8Encoding == VT_H264))
			{
                std::vector<Resolution_E> vResList = SensorManage::Instance()->GetResList(chn, MENC_TYPE_BIGSTREAM);
				u8Resolution = vResList[vResList.size() - 2];//lpw
			}
			else
			#endif
			{
    			u8Resolution = pstMainParam[ChnNum].Resolution;
			}
			DEBUG("[%s]<%d>-------Resolution: %d\n",__func__,__LINE__,u8Resolution);
    		if(pstMainParam[ChnNum].BitrateMode == 1)
    		{
    			pGetVideoStream->bitrate = pstMainParam[ChnNum].CustomBitrate;
    		}
    		else
    		{
    			pGetVideoStream->bitrate = MediaManage::GetMainStreamBitrate((MAIN_BitrateMode_E)pstMainParam[ChnNum].Bitrate);
    		}

    		pGetVideoStream->frameRate = pstMainParam[ChnNum].Fps;
    		pGetVideoStream->quality = pstMainParam[ChnNum].VideoQuality;
    		pGetVideoStream->IFrameIterval = 1;
    		pGetVideoStream->govLenght = pstMainParam[ChnNum].IFrameInterval;

    		if(pstMainParam[ChnNum].BitrateType)
    		{
    			pGetVideoStream->constBitRate = 0;
    		}
    		else
    		{
    			pGetVideoStream->constBitRate = 1;
    		}

    		pGetVideoStream->ProfileLevel = pstMainParam[ChnNum].ProfileLevel;
    		rs_snprintf_s(pGetVideoStream->multicast_addr, sizeof(pGetVideoStream->multicast_addr), sizeof(pGetVideoStream->multicast_addr)-1, "%s", pstMulticastParam->MainMulticastAddr);
    		pGetVideoStream->multicast_port = pstMulticastParam->MainMulticastPort;
    	}
            break;
    }

	if(u8Encoding == VT_MJPEG)
	{
		pGetVideoStream->encoding = 0;
	}
	else if(u8Encoding == VT_H264)
	{	
		pGetVideoStream->encoding = 2;
	}
	else if(u8Encoding == VT_H265 )
	{
		pGetVideoStream->encoding = 3;
	}

	pGetVideoStream->resolution = (ONVIF_RESOLUTION_E)OnvifRestionConvert(u8Resolution, RS_TRUE);

	DEBUG("url -> %s:%d", pGetVideoStream->multicast_addr, pGetVideoStream->multicast_port);
	#if defined(__PLATFORM_NT9852X__)
	pGetVideoStream->resolutionAlign.isAlign = RS_TRUE;
	pGetVideoStream->resolutionAlign.widthAlignBit = 16;
	pGetVideoStream->resolutionAlign.heightAlignBit = 8;
	#else
	pGetVideoStream->resolutionAlign.isAlign = RS_FALSE;
	#endif

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::SetVideoStreamInfo(ONVIF_VIDEO_ENCODE_TYPE *pSetVideoStream, int chno)
{
	if(!pSetVideoStream)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}

	DEBUG("url -> %s:%d", pSetVideoStream->multicast_addr, pSetVideoStream->multicast_port);

    MainThread *pCMainthread = MainThread::Instance();

	IpcSysJsonPara::MulticastParam_t stMulticastParam, stMulticastParamBp;	
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MULTICAST, stMulticastParam);
	rs_memcpy_s(&stMulticastParamBp, sizeof(stMulticastParam), &stMulticastParam, sizeof(stMulticastParam));

	IpcSysJsonPara::VolumeParam_t stVolumeParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);

	int ChnNum = 0,StreamType = 0;
	int streamNumperChn;
#ifdef NOT_SUPPORT_MOBILESTREAM
	streamNumperChn = 2;
#else
	streamNumperChn = 3;
#endif

	ChnNum = chno/streamNumperChn; 
	StreamType = chno % streamNumperChn; 

	RS_U8 u8Resolution, u8Encoding = VT_H264;
	if(pSetVideoStream->encoding == 0)
	{
		u8Encoding = VT_MJPEG;
	}
	else if(pSetVideoStream->encoding == 2)
	{	
		u8Encoding = VT_H264;
	}
	else if(pSetVideoStream->encoding == 3)
	{
		u8Encoding = VT_H265;
	}

	u8Resolution = (RS_U8)OnvifRestionConvert(pSetVideoStream->resolution, RS_FALSE);

    switch(StreamType)
    {
        case 2:
        {
            IpcSysJsonPara::MobileStreamParam_t stMobileStream[MAX_CHN_NUM], stMobileStreamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, stMobileStream);
            rs_memcpy_s(stMobileStreamBp, sizeof(stMobileStream), stMobileStream, sizeof(stMobileStream));

    		//for(RS_U8 i = 0; i < GetMaxChnNum();i++)
    		{
    			stMobileStream[ChnNum].VideoType = u8Encoding;
    			stMobileStream[ChnNum].UseVideoTypePlus = 0;
    			stMobileStream[ChnNum].Resolution = u8Resolution;
    			stMobileStream[ChnNum].BitrateMode = 1;		
    			stMobileStream[ChnNum].CustomBitrate = (pSetVideoStream->bitrate < 8) ? 8 : pSetVideoStream->bitrate;
    			stMobileStream[ChnNum].CustomBitrate = (stMobileStream[ChnNum].CustomBitrate > 1536) ? 1536 : stMobileStream[ChnNum].CustomBitrate;

				stMobileStream[ChnNum].Fps = pSetVideoStream->frameRate;
    			stMobileStream[ChnNum].VideoQuality = pSetVideoStream->quality;	
    			stMobileStream[ChnNum].IFrameInterval = pSetVideoStream->govLenght <= (4*stMobileStream[ChnNum].Fps) ? pSetVideoStream->govLenght:4*stMobileStream[ChnNum].Fps;
    			stMobileStream[ChnNum].govLenght = 1;

    			if(pSetVideoStream->constBitRate)
    			{
    				stMobileStream[ChnNum].BitrateType = 0;
    			}
    			else
    			{
    				stMobileStream[ChnNum].BitrateType = 1;
    			}

    			stMobileStream[ChnNum].ProfileLevel = pSetVideoStream->ProfileLevel;
    		}

    		if(stMobileStream[0].AudioSwitch == 1 && stVolumeParam.AudioSwitch == 0)
    		{
    			stVolumeParam.AudioSwitch = 1;
    			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
    		}

    		if(0 != memcmp(stMobileStreamBp, stMobileStream, sizeof(stMobileStream)))
    		{
    			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, stMobileStream, false);
    			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, stMobileStreamBp, stMobileStream, 0, false);
    		}

    		rs_snprintf_s(stMulticastParam.MobileMulticastAddr, sizeof(stMulticastParam.MobileMulticastAddr), sizeof(stMulticastParam.MobileMulticastAddr)-1, "%s", pSetVideoStream->multicast_addr);
    		stMulticastParam.MobileMulticastPort = pSetVideoStream->multicast_port;
    	}
            break;
        case 1:
        {
            IpcSysJsonPara::SubStreamParam_t stSubStream[MAX_CHN_NUM], stSubStreamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStream);
            rs_memcpy_s(stSubStreamBp, sizeof(stSubStream), stSubStream, sizeof(stSubStream));

    		//for(RS_U8 i = 0; i < GetMaxChnNum();i++)
    		{
    			stSubStream[ChnNum].VideoType = u8Encoding;
    			stSubStream[ChnNum].UseVideoTypePlus = 0;
    			stSubStream[ChnNum].Resolution = u8Resolution;
    			stSubStream[ChnNum].BitrateMode = 1;		
    			stSubStream[ChnNum].CustomBitrate = (pSetVideoStream->bitrate < 128) ? 128 : pSetVideoStream->bitrate;
    			stSubStream[ChnNum].CustomBitrate = (stSubStream[ChnNum].CustomBitrate > 4096) ? 4096 : stSubStream[ChnNum].CustomBitrate;

    			stSubStream[ChnNum].Fps = pSetVideoStream->frameRate;
    			stSubStream[ChnNum].VideoQuality = pSetVideoStream->quality;		
    			stSubStream[ChnNum].IFrameInterval = pSetVideoStream->govLenght <= (4*stSubStream[ChnNum].Fps) ? pSetVideoStream->govLenght:4*stSubStream[ChnNum].Fps;
    			stSubStream[ChnNum].govLenght = 1;

    			if(pSetVideoStream->constBitRate)
    			{
    				stSubStream[ChnNum].BitrateType = 0;
    			}
    			else
    			{
    				stSubStream[ChnNum].BitrateType = 1;
    			}

    			stSubStream[ChnNum].ProfileLevel = pSetVideoStream->ProfileLevel;
    		}

    		if(stSubStream[0].AudioSwitch == 1 && stVolumeParam.AudioSwitch == 0)
    		{
    			stVolumeParam.AudioSwitch = 1;
    			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
    		}

    		if(0 != memcmp(stSubStreamBp, stSubStream, sizeof(stSubStream)))
    		{
    			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStream, false);
    			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, stSubStreamBp, stSubStream, 0, false);
    		}

    		rs_snprintf_s(stMulticastParam.SubMulticastAddr, 32, 32-1, "%s", pSetVideoStream->multicast_addr);
    		stMulticastParam.SubMulticastPort = pSetVideoStream->multicast_port;
    	}
            break;
        case 0:
        default:
        {
            const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
			GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);			
            IpcSysJsonPara::MainStreamParam_t stMainStream[MAX_CHN_NUM], stMainStreamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStream);
            rs_memcpy_s(stMainStreamBp, sizeof(stMainStream), stMainStream, sizeof(stMainStream));
			
    		pSetVideoStream->chno = ONVIF_VIDEO_ENCODE_CHNO_0;
    		//for(RS_U8 i = 0; i < GetMaxChnNum(); i++)
    		{
    			stMainStream[ChnNum].VideoType = u8Encoding;
    			stMainStream[ChnNum].UseVideoTypePlus = 0;
    			#if defined(_SDK_NT98525_)
    			if((stMainStream[ChnNum].VideoType == VT_H264) && (stMainStream[ChnNum].Resolution == RES_WQHD_5M))
				{
                    std::vector<Resolution_E> vResList = SensorManage::Instance()->GetResList(ChnNum, MENC_TYPE_BIGSTREAM);
					stMainStream[ChnNum].Resolution = vResList[vResList.size() - 2];//lpw
				}
				else
				#endif
				{
					stMainStream[ChnNum].Resolution = u8Resolution;
				}
				DEBUG("[%s]<%d>-------Resolution: %d\n",__func__,__LINE__,stMainStream[ChnNum].Resolution);
    			stMainStream[ChnNum].BitrateMode = 1;
    			stMainStream[ChnNum].CustomBitrate = (pSetVideoStream->bitrate < 256) ? 256 : pSetVideoStream->bitrate;

    			if(pstKeyParam->SensorType == SENSOR_SC8238_4K || pstKeyParam->SensorType == SENSOR_IMX274 || pstKeyParam->SensorType == SENSOR_OV12895_8M ||\
				 pstKeyParam->SensorType == SENSOR_IMX415 || pstKeyParam->SensorType == SENSOR_OS08C10 || pstKeyParam->SensorType == SENSOR_IMX678 || pstKeyParam->SensorType == SENSOR_SC850SL)
    			{
    				stMainStream[ChnNum].CustomBitrate = (stMainStream[ChnNum].CustomBitrate > 16384) ? 16384 : stMainStream[ChnNum].CustomBitrate;
    			}
    			else
    			{
    				stMainStream[ChnNum].CustomBitrate = (stMainStream[ChnNum].CustomBitrate > 8192) ? 8192 : stMainStream[ChnNum].CustomBitrate;
    			}

    			stMainStream[ChnNum].Fps = pSetVideoStream->frameRate;
    			stMainStream[ChnNum].VideoQuality = pSetVideoStream->quality;
    			stMainStream[ChnNum].IFrameInterval = pSetVideoStream->govLenght <= (4*stMainStream[ChnNum].Fps) ? pSetVideoStream->govLenght:4*stMainStream[ChnNum].Fps;
    			stMainStream[ChnNum].govLenght = 1;

    			if(pSetVideoStream->constBitRate)
    			{
    				stMainStream[ChnNum].BitrateType = 0;
    			}
    			else
    			{
    				stMainStream[ChnNum].BitrateType = 1;
    			}
    			
    			stMainStream[ChnNum].ProfileLevel = pSetVideoStream->ProfileLevel;
    		}

    		if(stMainStream[0].AudioSwitch == 1 && stVolumeParam.AudioSwitch == 0)
    		{
    			stVolumeParam.AudioSwitch = 1;
    			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
    		}

    		if(0 != memcmp(stMainStreamBp, stMainStream, sizeof(stMainStream)))
    		{
    			IpcSysJsonPara::MainStreamParam_t stAlarmStream[MAX_CHN_NUM];
    			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, stAlarmStream);
    			stAlarmStream[0].Resolution = stMainStream[0].Resolution;
    			stAlarmStream[0].VideoType	= stMainStream[0].VideoType;
    			stAlarmStream[0].UseVideoTypePlus = stMainStream[0].UseVideoTypePlus;
				
				stAlarmStream[0].Fps = stMainStream[0].Fps;
				stAlarmStream[0].BitrateMode = stMainStream[0].BitrateMode;
				stAlarmStream[0].CustomBitrate = stMainStream[0].CustomBitrate;
				stAlarmStream[0].BitrateType = stMainStream[0].BitrateType;
				stAlarmStream[0].VideoQuality = stMainStream[0].VideoQuality;
				stAlarmStream[0].IFrameInterval = stMainStream[0].IFrameInterval;
				
    			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, stAlarmStream, false);
    			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStream, false);
    			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamBp, stMainStream, 0, false);
    		}

    		rs_snprintf_s(stMulticastParam.MainMulticastAddr, 32, 32-1, "%s", pSetVideoStream->multicast_addr);
    		stMulticastParam.MainMulticastPort = pSetVideoStream->multicast_port;
    	}
            break;
    }
	
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MULTICAST, stMulticastParam, true);
	if(0 != memcmp(&stMulticastParamBp, &stMulticastParam, sizeof(stMulticastParam)))
	{
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_MULTICAST, &stMulticastParamBp, &stMulticastParam, 0, false);
	}

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetAudioEncodeOptions(ONVIF_AUDIO_ENCODE_OPTIONS_TYPE *pGetAudioEncodeOptions)
{
	pGetAudioEncodeOptions->numOfAudioEncodeType = AudioEncoding__MAX;

	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__G711A].audioEncType 			= AudioEncoding__G711A;
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__G711A].bitRateVector[0] 		= 64;        
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__G711A].numOfBitRate			= 1;
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__G711A].numOfSampleRate		= 1;
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__G711A].sampleRateVector[0]	= 8;         

	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__G711U].audioEncType 			= AudioEncoding__G711U;
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__G711U].bitRateVector[0] 		= 64;
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__G711U].numOfBitRate			= 1;
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__G711U].numOfSampleRate		= 1;
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__G711U].sampleRateVector[0]	= 8;

	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__ADPCM].audioEncType 			= AudioEncoding__ADPCM;
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__ADPCM].bitRateVector[0] 		= 32;
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__ADPCM].numOfBitRate			= 1;
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__ADPCM].numOfSampleRate		= 1;
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__ADPCM].sampleRateVector[0]	= 8;

	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__G726].audioEncType 			= AudioEncoding__G726;
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__G726].bitRateVector[0] 		= 16;
#if 0
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__G726].bitRateVector[1] 		= 24;
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__G726].bitRateVector[2] 		= 32;
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__G726].bitRateVector[3] 		= 40;
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__G726].numOfBitRate			= 4;
#else
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__G726].numOfBitRate			= 1;
#endif
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__G726].numOfSampleRate		= 1;
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__G726].sampleRateVector[0]	= 8;

	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__AAC].audioEncType 			= AudioEncoding__AAC;
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__AAC].bitRateVector[0] 		= 24;
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__AAC].numOfBitRate			= 1;
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__AAC].numOfSampleRate		    = 1;
	pGetAudioEncodeOptions->audioEncodeInfo[AudioEncoding__AAC].sampleRateVector[0]	    = 8;

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetAudioStreamInfo(ONVIF_AUDIO_ENCODE_TYPE *pGetAudioStream)
{
	if(!pGetAudioStream)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}

	/*0:G711A,1:G711U,2:ADPCM,3:G726_16K,4:G726_24K,5:G726_32K,6:G726_40K*/
	const IpcSysJsonPara::VolumeParam_t* pstVolumeParam = NULL;
	GetStructPtrM(pstVolumeParam, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
	const IpcSysJsonPara::MulticastParam_t* pstMulticastParam = NULL;
	GetStructPtrM(pstMulticastParam, IpcSysJsonPara::MulticastParam_t, IpcSysJsonPara::TYPE_NETWORK_MULTICAST);

	pGetAudioStream->chno = 0;
	switch(pstVolumeParam->Audiotype)
	{
		case AT_G711A:
		{
			pGetAudioStream->encoding 	= AudioEncoding__G711A;
			pGetAudioStream->bitrate 	= 64;
			pGetAudioStream->sampleRate = 8;
		}
			break;
		case AT_G711U:
		{
			pGetAudioStream->encoding 	= AudioEncoding__G711U;
			pGetAudioStream->bitrate 	= 64;
			pGetAudioStream->sampleRate = 8;
		}
			break;
		case AT_ADPCM:
		{
			pGetAudioStream->encoding 	= AudioEncoding__ADPCM;
			pGetAudioStream->bitrate 	= 32;
			pGetAudioStream->sampleRate = 8;
		}
			break;
		case AT_G726_16K:
		{
			pGetAudioStream->encoding 	= AudioEncoding__G726;
			pGetAudioStream->bitrate 	= 16;
			pGetAudioStream->sampleRate = 8;
		}
			break;
		case AT_G726_24K:
		{
			pGetAudioStream->encoding 	= AudioEncoding__G726;
			pGetAudioStream->bitrate 	= 24;
			pGetAudioStream->sampleRate = 8;
		}
			break;
		case AT_G726_32K:
		{
			pGetAudioStream->encoding 	= AudioEncoding__G726;
			pGetAudioStream->bitrate 	= 32;
			pGetAudioStream->sampleRate = 8;
		}
			break;
		case AT_G726_40K:
		{
			pGetAudioStream->encoding 	= AudioEncoding__G726;
			pGetAudioStream->bitrate 	= 40;
			pGetAudioStream->sampleRate = 8;
		}
			break;
		default:
		{
			DEBUG("Audiotype err!!");
			return RS_FAILURE;
		}
			break;
	}

	rs_snprintf_s(pGetAudioStream->multicast_addr, 32, 32-1, "%s", pstMulticastParam->AudioMulticastAddr);
	pGetAudioStream->multicast_port = pstMulticastParam->AudioMulticastPort;
		
	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::SetAudioStreamInfo(ONVIF_AUDIO_ENCODE_TYPE *pSetAudioStream)
{
	if(!pSetAudioStream)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}

    MainThread *pCMainthread = MainThread::Instance();

	IpcSysJsonPara::MainStreamParam_t stMainStream[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStream);

	IpcSysJsonPara::MulticastParam_t stMulticastParam, stMulticastParamBp;	
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MULTICAST, stMulticastParam);
	rs_memcpy_s(&stMulticastParamBp, sizeof(IpcSysJsonPara::MulticastParam_t), &stMulticastParam, sizeof(IpcSysJsonPara::MulticastParam_t));
	
	IpcSysJsonPara::VolumeParam_t stVolumeParam, stVolumeParamBp;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);
	rs_memcpy_s(&stVolumeParamBp, sizeof(IpcSysJsonPara::VolumeParam_t), &stVolumeParam, sizeof(IpcSysJsonPara::VolumeParam_t));

	/*0:G711A,1:G711U,2:ADPCM,3:G726_16K,4:G726_24K,5:G726_32K,6:G726_40K*/
	if(pSetAudioStream->encoding == AudioEncoding__G711A)
	{
		stVolumeParam.Audiotype = AT_G711A;
	}
	else if(pSetAudioStream->encoding == AudioEncoding__G711U)
	{
		stVolumeParam.Audiotype = AT_G711U;
	}
	else if(pSetAudioStream->encoding == AudioEncoding__ADPCM)
	{
		stVolumeParam.Audiotype = AT_ADPCM;
	}
	else if(pSetAudioStream->encoding == AudioEncoding__G726)
	{
		if(pSetAudioStream->bitrate == 16)
		{
			stVolumeParam.Audiotype = AT_G726_16K;
		}
		else if(pSetAudioStream->bitrate == 24)
		{
			stVolumeParam.Audiotype = AT_G726_24K;
		}
		else if(pSetAudioStream->bitrate == 32)
		{
			stVolumeParam.Audiotype = AT_G726_32K;
		}
		else if(pSetAudioStream->bitrate == 40)
		{
			stVolumeParam.Audiotype = AT_G726_40K;
		}
		else
		{
			DEBUG("Audiotype err!!");
			return RS_FAILURE;
		}
	}
	else
	{
		DEBUG("Audiotype err!!");
		return RS_FAILURE;
	}

	rs_snprintf_s(stMulticastParam.AudioMulticastAddr, 32, 32-1, "%s", pSetAudioStream->multicast_addr);
	stMulticastParam.AudioMulticastPort= pSetAudioStream->multicast_port;

	if(0 != memcmp(&stMulticastParamBp, &stMulticastParam, sizeof(IpcSysJsonPara::MulticastParam_t)))
	{
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MULTICAST, stMulticastParam, false);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_MULTICAST, &stMulticastParamBp, &stMulticastParam);
	}

	if(0 != memcmp(&stVolumeParamBp, &stVolumeParam, sizeof(IpcSysJsonPara::VolumeParam_t)))
	{
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_VOLUME, &stVolumeParamBp, &stVolumeParam);
	}

	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStream, true);
	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStream, stMainStream);

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetVideoStreamNum()
{
	RS_S32 s32StreamNum = 2;

	return s32StreamNum;
}

RS_S32 OnvifParamAdpter::GetVideoRotateParam(ONVIF_VIDEO_MAX_AREA_TYPE *pGetVideoRotate)
{
	//const IpcSysJsonPara::CameraParam_t* pstVideoRoate = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
	const IpcSysJsonPara::CameraParam_t* pstVideoRoate = NULL;
	GetStructPtrM(pstVideoRoate, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
	pGetVideoRotate->rotateDegree = pstVideoRoate->Rotate * 90;
	pGetVideoRotate->rotateMode = 1;
    
	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::SetVideoRotateParam(ONVIF_VIDEO_MAX_AREA_TYPE *pSetVideoRotate)
{
    MainThread *pCMainthread = MainThread::Instance();

	IpcSysJsonPara::CameraParam_t stVideoParam[MAX_CHN_NUM], stVideoParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stVideoParam);
	rs_memcpy_s(stVideoParamBp, sizeof(stVideoParamBp), stVideoParam, sizeof(stVideoParamBp));

	if(pSetVideoRotate->rotateMode == 0)
		stVideoParam[0].Rotate = 0;
	else
	{
		stVideoParam[0].Rotate = pSetVideoRotate->rotateDegree / 90;
	}

	if(0 != memcmp(stVideoParamBp, stVideoParam, sizeof(stVideoParam)))
    {
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stVideoParam, true);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stVideoParamBp, stVideoParam);
    }

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetVideoRotateRangeParam(ONVIF_VIDEO_SOURCE_OPTIONS_TYPE *pGetVideoRotateRange)
{
	bool isSupportCorridor = IsSupportCorridorMode(0); 

	if(isSupportCorridor == true)
	{
		pGetVideoRotateRange->DegreeList[0] = 90;
		pGetVideoRotateRange->DegreeList[1] = 180;
		pGetVideoRotateRange->DegreeList[2] = 270;
		pGetVideoRotateRange->DegreeListSize = 3;
		pGetVideoRotateRange->RotateMode[0] = 0;
		pGetVideoRotateRange->RotateMode[1] = 1;
		pGetVideoRotateRange->RotateModeSize = 2;
	}
	else
	{	
		pGetVideoRotateRange->DegreeList[0] = 180;
		pGetVideoRotateRange->DegreeListSize = 1;
		pGetVideoRotateRange->RotateMode[0] = 0;
		pGetVideoRotateRange->RotateMode[1] = 1;
		pGetVideoRotateRange->RotateModeSize = 2;
	}
	return 0;
}


RS_S32 OnvifParamAdpter::GetImagingParam(ONVIF_COLOR_INFO_TYPE *pimage)
{
	if(!pimage)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}
 
	const IpcSysJsonPara::ColorParam_t* pstColorParam = NULL;
	GetStructPtrM(pstColorParam, IpcSysJsonPara::ColorParam_t, IpcSysJsonPara::TYPE_RECORD_COLOR);
	const IpcSysJsonPara::AUTO_FOCUS_INFO_T* pAutoFocusParam = NULL;
	GetStructPtrM(pAutoFocusParam, IpcSysJsonPara::AUTO_FOCUS_INFO_T, IpcSysJsonPara::TYPE_AUTOFOCUS_INFO);
	const IpcSysJsonPara::CameraParam_t* pCamera = NULL;
	GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
	int foucsMode = -1;
	//rs_memset_s(pimage, sizeof( ONVIF_COLOR_INFO_TYPE), 0, sizeof( ONVIF_COLOR_INFO_TYPE));

	if(pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable || pIpcJParmManage().getFuncSwitch()->AutoFocusEnable || pIpcJParmManage().getFuncSwitch()->SupportRSFocus)
		foucsMode = 1; 
	else
		foucsMode = 1;
	
	for(int i=0;i < GetMaxChnNum();i++)
	{
		pimage->brightness = pstColorParam[i].Bright;
		pimage->contrast = pstColorParam[i].Contrast;
		pimage->saturation = pstColorParam[i].Saturation;
		pimage->sharpness = pstColorParam[i].Sharpness;
		pimage->foucsMode = foucsMode;
		pimage++;
	}
	
	#if 0
	pimage->backlightMode = (char)(pCamera->BackLightMode == 1? 1 : 0);
	pimage->exposureMode = (char)(pCamera->ShutterMode < 1 ? 0 : 1);
	pimage->whitebalanceMode = (char)(pCamera->WBMode < 1 ? 0 : 1);
	//pimage->ircutfilterMode = (char)pCamera->IRCutMode;  //off:0, on:1, auto: 2
	DEBUG("********Get pCamera->ImageSetting = %d, pCamera->IRCutMode = %d***********", pCamera->ImageSetting, pCamera->IRCutMode)

	if(pCamera->IRCutMode == 0){
		pimage->ircutfilterMode = 2;
		//pimage->ircutfilterAutoBoundaryType = '0'; 
	}
	else if(pCamera->IRCutMode == 1){
		pimage->ircutfilterMode = 1;
		//pimage->ircutfilterAutoBoundaryType = '2'; 
	}
	else if(pCamera->IRCutMode == 2){
		pimage->ircutfilterMode = 0;
		//pimage->ircutfilterAutoBoundaryType = '1'; 
	}
	
	pimage->irBoundaryOffest = 0;
	pimage->irResponsetime = (RS_S64)pCamera->IRCutDelay;
	pimage->whitebalanceRgain = (float)pCamera->Rgain;
	pimage->whitebalanceBgain = (float)pCamera->Bgain;
	pimage->noiseReductionLevel = (float)pCamera->R3dnrThreshTarget;
	pimage->exposureTime = (float)pCamera->ShutterSpeed;
	pimage->backlightLevel = (float)pCamera->BackLightLevel;
	#endif
	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::SetImagingParam(ONVIF_COLOR_INFO_TYPE *pimage)
{
	if(!pimage)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}

    MainThread *pCMainthread = MainThread::Instance();

	IpcSysJsonPara::ColorParam_t stColorParam[MAX_CHN_NUM], stColorParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, stColorParam);
	rs_memcpy_s(stColorParamBp, sizeof(stColorParam), stColorParam, sizeof(stColorParam));

	for(RS_S32 i = 0; i < GetMaxChnNum(); i++)
	{
		stColorParam[i].Bright		= pimage->brightness;
		stColorParam[i].Contrast	= pimage->contrast;
		stColorParam[i].Saturation	= pimage->saturation;
		stColorParam[i].Sharpness	= pimage->sharpness;

		if((i == GetMaxChnNum() - 1) && (0 != memcmp(stColorParamBp, stColorParam, sizeof(stColorParam))))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, stColorParam, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_COLOR, stColorParamBp, stColorParam);
		}
		
		pimage++;
	}

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetStreamUri(ONVIF_RTSP_URL_INFO_TYPE *pUrlInfo, ONVIF_RTSP_URL_INFO_TYPE *pRtspInfo)
{
	if(!pUrlInfo)
	{
		DEBUG("null ptr ...");
		return RS_FAILURE;
	}
	
	DEBUG("OK");
    MainThread *pCMainthread = MainThread::Instance();

	const IpcSysJsonPara::NetGeneralParam_t* pstNetGeneral = NULL;
	GetStructPtrM(pstNetGeneral, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
	std::string strIpAddr = GetDevIpAddr(NULL, "eth0");

	int ChnNum = 0,StreamType = 0;
	
	ChnNum = pRtspInfo->chno + 1; 
	StreamType = pRtspInfo->streamtype; 

	if(ChnNum > GetMaxChnNum())
		ChnNum = 1;

	if(CHK_BIT(&pstNetGeneral->NetworkMode, WIFI) && (strIpAddr.empty()))
	{		
		strIpAddr = GetDevIpAddr(NULL, "wlan0");
	}
	
	MENC_STREAM_TYPE_E mst = MENC_TYPE_BUTT;
	switch(StreamType)
	{
		case 0:
			mst = MENC_TYPE_BIGSTREAM;
			break;
		case 1:
			mst = MENC_TYPE_SMALLSTREAM;
			break;
		case 2:
            mst = MediaManage::IsChnSupportMobileStream(ChnNum) ? MENC_TYPE_MOBILESTREAM : MENC_TYPE_SMALLSTREAM;
			break;
#ifdef _SUPPORT_STREAM_FOURTH_
		case 3:
			mst = MENC_TYPE_FOURTHSTREAM;
			break;
#endif
		default:
			mst = MENC_TYPE_SMALLSTREAM;
			break;
	}

	DEBUG("chn=%d,StreamType:%d,type=%d,ChnNum=%d,StreamType:%d", pRtspInfo->chno, pRtspInfo->streamtype,pRtspInfo->type,ChnNum,StreamType);

#ifndef _SUPPORT_CORELIB_RTSP_
	const IpcSysJsonPara::RtspParam_t* pstRtsp = NULL;
	GetStructPtrM(pstRtsp, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);
	if(pRtspInfo->type == ONVIF_RTSP_MUTICAST)
	{
		if(pRtspInfo->transport == 3)
		{
			if(pstNetGeneral->WebPort == 80)
			{
				rs_sprintf_s(pUrlInfo->rtspUrl, sizeof(pUrlInfo->rtspUrl), "http://%s/ONVIF_RTSP/multicast/metadata/ch0%d/%d", strIpAddr.c_str(),ChnNum,mst);
			}
			else
			{
				rs_sprintf_s(pUrlInfo->rtspUrl, sizeof(pUrlInfo->rtspUrl), "http://%s:%d/ONVIF_RTSP/multicast/metadata/ch0%d/%d", strIpAddr.c_str(), pstNetGeneral->WebPort,ChnNum, mst);

			}
		}
		else
		{
			rs_sprintf_s(pUrlInfo->rtspUrl, sizeof(pUrlInfo->rtspUrl), "rtsp://%s:%d/multicast/metadata/ch0%d/%d", strIpAddr.c_str(), pstRtsp->RtspPort, ChnNum,mst);
		}
	}
	else
	{
		if(pRtspInfo->transport == 3)
		{
			if(pstNetGeneral->WebPort == 80)
			{
				rs_sprintf_s(pUrlInfo->rtspUrl, sizeof(pUrlInfo->rtspUrl), "http://%s/ONVIF_RTSP/metadata/ch0%d/%d", strIpAddr.c_str(),ChnNum, mst);
			}
			else
			{
				rs_sprintf_s(pUrlInfo->rtspUrl, sizeof(pUrlInfo->rtspUrl), "http://%s:%d/ONVIF_RTSP/metadata/ch0%d/%d", strIpAddr.c_str(), pstNetGeneral->WebPort,ChnNum, mst);
			}
		}
		else
		{
			rs_sprintf_s(pUrlInfo->rtspUrl, sizeof(pUrlInfo->rtspUrl), "rtsp://%s:%d/metadata/ch0%d/%d", strIpAddr.c_str(), pstRtsp->RtspPort,ChnNum,mst);
		}
	}
#else
	const IpcSysJsonPara::RtspParam_t* pstRtsp = NULL;
	GetStructPtrM(pstRtsp, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);

	if(pRtspInfo->type == ONVIF_RTSP_MUTICAST)
	{
		if(pRtspInfo->OpenMetadataStream)
		{
	
			if(pRtspInfo->transport == 3)//http
			{
				if(pstNetGeneral->WebPort == 80){
					rs_sprintf_s(pUrlInfo->rtspUrl, sizeof(pUrlInfo->rtspUrl), "http://%s/ONVIF_RTSP/multicast/ch0%d/%d&onvif_metadata=true",strIpAddr.c_str(),ChnNum,	mst);
				}
				else
				{
					rs_sprintf_s(pUrlInfo->rtspUrl, sizeof(pUrlInfo->rtspUrl), "http://%s:%d/ONVIF_RTSP/multicast/ch0%d/%d&onvif_metadata=true",strIpAddr.c_str(),pstNetGeneral->WebPort,ChnNum, mst);
				}
			}
			else
			{
				rs_sprintf_s(pUrlInfo->rtspUrl, sizeof(pUrlInfo->rtspUrl), "rtsp://%s:%d/rtsp/streaming?channel=%d&subtype=%d&multicast=true&onvif_metadata=true",strIpAddr.c_str(), pstRtsp->RtspPort, ChnNum,mst);
			}
		}
		else
		{
			if(pRtspInfo->transport == 3)//http
			{
				if(pstNetGeneral->WebPort == 80){
					rs_sprintf_s(pUrlInfo->rtspUrl, sizeof(pUrlInfo->rtspUrl), "http://%s/ONVIF_RTSP/multicast/ch0%d/%d",strIpAddr.c_str(),ChnNum,	mst);
				}
				else
				{
					rs_sprintf_s(pUrlInfo->rtspUrl, sizeof(pUrlInfo->rtspUrl), "http://%s:%d/ONVIF_RTSP/multicast/ch0%d/%d",strIpAddr.c_str(),pstNetGeneral->WebPort,ChnNum, mst);
				}
			}
			else
			{
				rs_sprintf_s(pUrlInfo->rtspUrl, sizeof(pUrlInfo->rtspUrl), "rtsp://%s:%d/rtsp/streaming?channel=%d&subtype=%d&multicast=true",strIpAddr.c_str(), pstRtsp->RtspPort, ChnNum,mst);
			}
		}
	}
	else
	{
		if(pRtspInfo->OpenMetadataStream )
		{
			if(pRtspInfo->transport == 3)//http
			{
				if(pstNetGeneral->WebPort == 80){
					rs_sprintf_s(pUrlInfo->rtspUrl, sizeof(pUrlInfo->rtspUrl), "http://%s/rtsp/streaming?channel=%d&subtype=%d&onvif_metadata=true",strIpAddr.c_str(),	ChnNum,mst);
				}
				else
				{
					rs_sprintf_s(pUrlInfo->rtspUrl, sizeof(pUrlInfo->rtspUrl), "http://%s:%d/rtsp/streaming?channel=%d&subtype=%d&onvif_metadata=true",strIpAddr.c_str(),pstNetGeneral->WebPort,ChnNum, mst);
				}
			}
			else
			{
				rs_sprintf_s(pUrlInfo->rtspUrl, sizeof(pUrlInfo->rtspUrl), "rtsp://%s:%d/rtsp/streaming?channel=%d&subtype=%d&onvif_metadata=true",strIpAddr.c_str(),pstRtsp->RtspPort,ChnNum, mst);
			}
		}
		else
		{
			if(pRtspInfo->transport == 3)//http
			{
				if(pstNetGeneral->WebPort == 80){
					rs_sprintf_s(pUrlInfo->rtspUrl, sizeof(pUrlInfo->rtspUrl), "http://%s/rtsp/streaming?channel=%d&subtype=%d",strIpAddr.c_str(),ChnNum,	mst);
				}
				else
				{
					rs_sprintf_s(pUrlInfo->rtspUrl, sizeof(pUrlInfo->rtspUrl), "http://%s:%d/rtsp/streaming?channel=%d&subtype=%d",strIpAddr.c_str(),pstNetGeneral->WebPort,ChnNum, mst);
				}
			}
			else
			{
				rs_sprintf_s(pUrlInfo->rtspUrl, sizeof(pUrlInfo->rtspUrl), "rtsp://%s:%d/rtsp/streaming?channel=%d&subtype=%d",strIpAddr.c_str(),pstRtsp->RtspPort, ChnNum,mst);
			}

		}
	}
#endif
	DEBUG(">>>> Url: %s", pUrlInfo->rtspUrl);
	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::SendAlarmInfo(unsigned int u32AlarmChn,ONVIF_ALARM_TYPE_E alarmType, int state, unsigned int u32AlarmInChn)
{
	RS_S8 s8Buff[1024];
	ONVIF_ALARM_INFO_TYPE *pstAlarmInfo = (ONVIF_ALARM_INFO_TYPE*)s8Buff;	

	pstAlarmInfo->alarmType = alarmType;
	pstAlarmInfo->alarmStatus = state;
	pstAlarmInfo->timeStamp = time(NULL);
	pstAlarmInfo->alarmChn = u32AlarmChn;
	pstAlarmInfo->alarmInChn = u32AlarmInChn;
	return ONVIF_Fifo_Write((RS_VOID *)pstAlarmInfo, sizeof(ONVIF_ALARM_INFO_TYPE));
}

RS_S32 OnvifParamAdpter::GetNTP(ONVIF_NTP_INFO_TYPE *pGsm)
{
	if(!pGsm)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}

	const IpcSysJsonPara::NtpParam_t* pstNtpParam = NULL;
	GetStructPtrM(pstNtpParam, IpcSysJsonPara::NtpParam_t, IpcSysJsonPara::TYPE_SYSTEM_NTP);
	const RS_S8* ps8NtpServer = NULL;
	
	switch(pstNtpParam->NtpServer)
	{
		case 0:
			ps8NtpServer = "time.windows.com";
			break;
		case 1:
			ps8NtpServer = "time.nist.gov";
			break;
		case 2:
			ps8NtpServer = "pool.ntp.org";
			break;
		case 3:
			ps8NtpServer = "ntp.lorexddns.net";
			break;
		case 255:
			ps8NtpServer = (RS_S8*)pstNtpParam->NtpServAddr;
			break;
		default:
			ps8NtpServer = "time.windows.com";
			break;
	}

	rs_memset_s(pGsm, sizeof( ONVIF_NTP_INFO_TYPE), 0, sizeof( ONVIF_NTP_INFO_TYPE));
	rs_strcpy_s(pGsm->ntpServer, sizeof(pGsm->ntpServer), ps8NtpServer);

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::SetNTP(ONVIF_NTP_INFO_TYPE *pGsm)
{
	if(!pGsm)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}

    MainThread *pCMainthread = MainThread::Instance();

	IpcSysJsonPara::NtpParam_t stNtpParam, stNtpParamBp;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, stNtpParam);
	rs_memcpy_s(&stNtpParamBp, sizeof(IpcSysJsonPara::NtpParam_t), &stNtpParam, sizeof(IpcSysJsonPara::NtpParam_t));

	const RS_S8* cs8NtpServer[256] = {"time.windows.com", "time.nist.gov", "pool.ntp.org", "ntp.lorexddns.net"};
	
	if(strcmp(pGsm->ntpServer, cs8NtpServer[0]) == 0)
	{
		stNtpParam.NtpServer = 0;
	}
	else if(strcmp(pGsm->ntpServer, cs8NtpServer[1]) == 0)
	{
		stNtpParam.NtpServer = 1;
	}
	else if(strcmp(pGsm->ntpServer, cs8NtpServer[2]) == 0)
	{
		stNtpParam.NtpServer = 2;
	}
	else if(strcmp(pGsm->ntpServer, cs8NtpServer[3]) == 0)
	{
		stNtpParam.NtpServer = 3;
	}
	else
	{
		stNtpParam.NtpServer = 255;
		rs_strcpy_s((RS_S8*)stNtpParam.NtpServAddr, sizeof(stNtpParam.NtpServAddr), pGsm->ntpServer);
	}

    if(0 != memcmp(&stNtpParamBp, &stNtpParam, sizeof(IpcSysJsonPara::NtpParam_t)))
    {
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, stNtpParam, true);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_NTP, &stNtpParamBp, &stNtpParam);
    }

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::RestartOnvifScan()
{
	m_bOnvifTestToolRebootflag = RS_TRUE;
	DEBUG("ReBoot*[%s]*<%d>* Restart Onvif Scan \n", __func__, __LINE__);			
    MainThread::Instance()->DelayRebootSystem(1);

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::CheckNetPortInfo(ONVIF_NET_CONFIG_INFO_TYPE *pNetInfo)
{
	if(!pNetInfo)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}

	if(pNetInfo->httpPort == pNetInfo->rtspPort ||
		pNetInfo->httpPort == pNetInfo->httpsPort)
	{
		return RS_FAILURE;
	}

	if(pNetInfo->httpsPort == pNetInfo->rtspPort)
	{
		return RS_FAILURE;
	}

	return RS_SUCCESS;				
}


RS_S32 OnvifParamAdpter::SquareTransformation(unsigned char *big, unsigned char *small, int bDirection)
{
	RS_S32 ret=0, squareW=22, squareH=15;
	RS_S32 w=0, h=0, bit=0, bit1=0, bit2=0, bit3=0, bit4=0;

	if(bDirection == 0) 		
	{
		for(RS_S32 i = 0; i < 64; i++) 	///???198??
		{
			ChangeCharBit(&small[i]);
		}
	}
		
	for(w=0; w<squareW; w++)
	{
		for(h=0; h<squareH; h++)
		{
			bit=w+h*squareW;
			bit1=2*w+2*h*(squareW*2);
			bit2=bit1+1;
			bit3=bit1+(squareW*2);
			bit4=bit3+1;
				
			if(bDirection == 0)			
			{
				if(CHK_BIT(small, bit))
				{
					SET_BIT(big, bit1);
					SET_BIT(big, bit2);
					SET_BIT(big, bit3);
					SET_BIT(big, bit4);
					ret += 1;
				}
			}
			else if(bDirection == 1)	
			{
				if(CHK_BIT(big, bit1) || CHK_BIT(big, bit2) || CHK_BIT(big, bit3) || CHK_BIT(big, bit4))
				{
					SET_BIT(small, bit);
					ret += 1;
				}
			}
			else
			{
				return -1;
			}
		}
	}

	if(bDirection == 1) 		
	{
		for(RS_S32 i=0; i<64; i++) 	
		{
			ChangeCharBit(&small[i]);
		}
	}
	
	return ret;
}

RS_VOID* OnvifParamAdpter::NetCfgDelaySetThread(RS_VOID* para)
{
	
	prctl(PR_SET_NAME, (unsigned long)"NetCfgDelaySetThread", 0,0,0);
    OnvifParamAdpter *pCOnvifAdapter = (OnvifParamAdpter *)para;
	pCOnvifAdapter->SetNetInfo(&pCOnvifAdapter->m_stOnvifNetInfo);

	return NULL;
}

RS_S32 OnvifParamAdpter::NetCfgDelaySet(ONVIF_NET_CONFIG_INFO_TYPE *pNetInfo)
{
	rs_memcpy_s(&m_stOnvifNetInfo, sizeof(ONVIF_NET_CONFIG_INFO_TYPE), pNetInfo, sizeof(ONVIF_NET_CONFIG_INFO_TYPE));

	if (CreateDetachedThread(NetCfgDelaySetThread, this) < 0)
	{
		DEBUG("create thread failed");
		exit(0);
	}

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::SetNetInfo(ONVIF_NET_CONFIG_INFO_TYPE *pNetInfo)
{
	if(!pNetInfo || CheckNetPortInfo(pNetInfo) < 0)
	{
		return RS_FAILURE;
	}

    MainThread *pCMainthread = MainThread::Instance();
	const IpcSysJsonPara::NewEmailParam_t* pstEmailParam = NULL;
	GetStructPtrM(pstEmailParam, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
	const IpcSysJsonPara::NewFtpParam_t* pstFtp = NULL;
	GetStructPtrM(pstFtp, IpcSysJsonPara::NewFtpParam_t, IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);
	const IpcSysJsonPara::MulticastParam_t* pstMulticast = NULL;
	GetStructPtrM(pstMulticast, IpcSysJsonPara::MulticastParam_t, IpcSysJsonPara::TYPE_NETWORK_MULTICAST);

	IpcSysJsonPara::NetGeneralParam_t stNetGeneral, stNetGeneralBp;
	IpcSysJsonPara::RtspParam_t stRtspParam, stRtspParamBp;
	IpcSysJsonPara::HttpsParam_t stHttpsParam, stHttpsParamBp;

	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, stNetGeneral);
	rs_memcpy_s(&stNetGeneralBp, sizeof(IpcSysJsonPara::NetGeneralParam_t), &stNetGeneral, sizeof(IpcSysJsonPara::NetGeneralParam_t));

	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS, stHttpsParam);
	rs_memcpy_s(&stHttpsParamBp, sizeof(IpcSysJsonPara::HttpsParam_t), &stHttpsParam, sizeof(IpcSysJsonPara::HttpsParam_t));

	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, stRtspParam);
	rs_memcpy_s(&stRtspParamBp, sizeof(IpcSysJsonPara::RtspParam_t), &stRtspParam, sizeof(IpcSysJsonPara::RtspParam_t));

	for(RS_S32 i = 0; i < 4; i++)
	{
		//stNetGeneral.IPAddr[i]  = (pNetInfo->ipaddr >> (i * 8)) & 0xff;
		stNetGeneral.Netmask[i] = (pNetInfo->netmask >> (i * 8)) & 0xff;
		//stNetGeneral.Gateway[i] = (pNetInfo->gateway >> (i * 8)) & 0xff;
		//stNetGeneral.Dns1[i]    = (pNetInfo->dns >> (i * 8)) & 0xff;
		//stNetGeneral.Dns2[i]    = (pNetInfo->dns2 >> (i * 8)) & 0xff;
	}
	
	stringToIP(pNetInfo->ipv4, stNetGeneral.IPAddr);
	stringToIP(pNetInfo->ipv4dns, stNetGeneral.Dns1);
	stringToIP(pNetInfo->ipv4dns2, stNetGeneral.Dns2);
	stringToIP(pNetInfo->ipv4gateway,stNetGeneral.Gateway);

	std::string strIP;
	IPToString(strIP, stNetGeneral.IPAddr);
	if (!parseIP(strIP))
	{
		DEBUG("Illegal IP address ...");
		return RS_FAILURE;
	}

	if(CheckIPadress(stNetGeneral.IPAddr, stNetGeneral.Netmask, stNetGeneral.Gateway) == RS_FALSE)
	{
		DEBUG(" Param error (ip,netmask,gateway mismatch) ...");
		return RS_FAILURE;
	}
	
	if(pNetInfo->ipv4dhcpenbale == 1)
	{
#if defined(_UI_5_0_)
        stNetGeneral.NetworkMode = 0;
        SET_BIT(&stNetGeneral.NetworkMode, DHCP);
        CLR_BIT(&stNetGeneral.NetworkMode, STATIC);
#else	
		stNetGeneral.NetworkMode = DHCP;
#endif
	}
	else
	{
#if defined(_UI_5_0_)
        stNetGeneral.NetworkMode = 0;
        SET_BIT(&stNetGeneral.NetworkMode, STATIC);
        CLR_BIT(&stNetGeneral.NetworkMode, DHCP);
#else
		stNetGeneral.NetworkMode = STATIC;
#endif
	}

    if(VALID_PORT(pNetInfo->httpPort))
    {
    	stNetGeneral.WebPort = pNetInfo->httpPort;
    }
	stNetGeneral.httpEnable = pNetInfo->httpEnable;

    if(VALID_PORT(pNetInfo->httpsPort))
    {
        stHttpsParam.HttpsPort = pNetInfo->httpsPort;
    }
	stHttpsParam.HttpsSwitch = pNetInfo->httpsEnable;

    if(VALID_PORT(pNetInfo->rtspPort))
    {
    	stRtspParam.RtspPort = pNetInfo->rtspPort;
    }
	stRtspParam.RtspSwitch = pNetInfo->rtspEnable;

    std::vector<RS_U32> vu32Port;
    RS_BOOL bPortConflict = RS_FALSE;

    vu32Port.push_back(stNetGeneral.ClientPort);
    vu32Port.push_back(stNetGeneral.WebPort);
    vu32Port.push_back(stNetGeneral.MobilePort);
    vu32Port.push_back(stHttpsParam.HttpsPort);
    vu32Port.push_back(stRtspParam.RtspPort);
    vu32Port.push_back(pstEmailParam->Port);
    vu32Port.push_back(pstFtp->FtpPort);
    vu32Port.push_back(pstMulticast->MainMulticastPort);
    vu32Port.push_back(pstMulticast->SubMulticastPort);
    vu32Port.push_back(pstMulticast->MobileMulticastPort);
    vu32Port.push_back(pstMulticast->AudioMulticastPort);
    vu32Port.push_back(pstMulticast->MetadataMulticastPort);
    vu32Port.push_back(ONVIF_ALARM_PORT);

    if(vu32Port.size() > 1)
    {
        std::sort(vu32Port.begin(), vu32Port.end());
        std::vector<RS_U32>::iterator iter = vu32Port.begin();
        do
        {
            if((iter + 1 != vu32Port.end()) && (*iter == *(iter + 1)))
            {
                bPortConflict = RS_TRUE;
                break;
            }
        }
        while(++iter != vu32Port.end());
    }

	if (stNetGeneral.WebPort != stNetGeneralBp.WebPort)
	{
		SET_BIT_SHORT(&MainThread::Instance()->m_IPChangeFlag, 4);
	}

	if (0 != memcmp(&stNetGeneral, &stNetGeneralBp, sizeof(IpcSysJsonPara::NetGeneralParam_t)))
	{
		if (CheckIPadress(stNetGeneral.IPAddr, stNetGeneral.Netmask, stNetGeneral.Gateway) == RS_FALSE)
		{
			pCMainThread()->m_IPChangeFlag = 0;
			return RS_FAILURE;
		}

		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, stNetGeneral, false);
		if (mini_http::checkExceptVideoPwdParamChanged(&stNetGeneralBp, &stNetGeneral)) 
		{
			SET_BIT_SHORT(&MainThread::Instance()->m_IPChangeFlag, 1);
		}
		else
		{
			MainThread::Instance()->m_IPChangeFlag = 0;
		}
	}

	if (stRtspParam.RtspPort != stRtspParamBp.RtspPort)
	{
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, stRtspParam, false);

		if (stRtspParam.RtspSwitch == SWITCH_ON)
		{
			SET_BIT_SHORT(&MainThread::Instance()->m_IPChangeFlag, 2);
		}
	}

	if (stHttpsParam.HttpsPort != stHttpsParamBp.HttpsPort)
	{
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS, stHttpsParam, false);
		SET_BIT_SHORT(&MainThread::Instance()->m_IPChangeFlag, 3);
	}

    if(bPortConflict == RS_TRUE)
	{
    	DEBUG("network port conflict ...");
		return RS_FAILURE;
	}

    if(0 != memcmp(&stRtspParamBp, &stRtspParam, sizeof(IpcSysJsonPara::RtspParam_t)))
    {
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, stRtspParam, false);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_RTSP, &stRtspParamBp, &stRtspParam);
    }

    if(0 != memcmp(&stHttpsParamBp, &stHttpsParam, sizeof(IpcSysJsonPara::HttpsParam_t)))
    {
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS, stHttpsParam, false);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_HTTPS, &stHttpsParamBp, &stHttpsParam);
    }

	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, stNetGeneral, true);
	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_GRNERAL, &stNetGeneralBp, &stNetGeneral);
	pCMainthread->SetNetParamter(&stNetGeneralBp, &stNetGeneral);

    sleep(1);

	for (RS_U8 i = 0; i < 30; i++)
	{
		onvif_hello();
		mSleep(100);
	}

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::SetNetDnsInfo(ONVIF_NET_CONFIG_INFO_TYPE *pNetInfo)
{
	if(!pNetInfo || CheckNetPortInfo(pNetInfo) < 0)
	{
		return RS_FAILURE;
	}

	IpcSysJsonPara::NetGeneralParam_t stNetGeneral, stNetGeneralBp;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, stNetGeneral);
	rs_memcpy_s(&stNetGeneralBp, sizeof(IpcSysJsonPara::NetGeneralParam_t), &stNetGeneral, sizeof(IpcSysJsonPara::NetGeneralParam_t));

	/*for(RS_S32 i = 0; i < 4; i++)
	{
		stNetGeneral.Dns1[i] = (pNetInfo->dns >> (i * 8)) & 0xff;
		stNetGeneral.Dns2[i] = (pNetInfo->dns2 >> (i * 8)) & 0xff;
	}*/
	stringToIP(pNetInfo->ipv4dns, stNetGeneral.Dns1);
	stringToIP(pNetInfo->ipv4dns2, stNetGeneral.Dns2);

	rs_memcpy_s(DNSDoMain, sizeof(DNSDoMain), pNetInfo->domain, sizeof(DNSDoMain));

	if(0 != memcmp(&stNetGeneralBp, &stNetGeneral, sizeof(IpcSysJsonPara::NetGeneralParam_t)))
	{
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, stNetGeneral, true);
	}

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetNetInfo(ONVIF_NET_CONFIG_INFO_TYPE *pNetInfo)
{
	if(!pNetInfo)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}

	const IpcSysJsonPara::NetGeneralParam_t* pstNetGeneral = NULL;
	GetStructPtrM(pstNetGeneral, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
	const IpcSysJsonPara::RtspParam_t* pstRtstParam = NULL;
	GetStructPtrM(pstRtstParam, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);
	const IpcSysJsonPara::HttpsParam_t* pstHttpsParam = NULL;
	GetStructPtrM(pstHttpsParam, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);

	std::string strIpAddr = GetDevIpAddr(NULL, "eth0");
	rs_strcpy_s(pNetInfo->ipv4, sizeof(pNetInfo->ipv4), strIpAddr.c_str());
	
	rs_memcpy_s(pNetInfo->domain, sizeof(pNetInfo->domain), DNSDoMain, sizeof(DNSDoMain));

	unsigned char u8NetMask[4] {};
	GetDevNetMask(u8NetMask, "eth0");
	rs_memcpy_s(&pNetInfo->netmask, sizeof(pNetInfo->netmask), (long*)u8NetMask, sizeof(u8NetMask));

	char s8GetWayStr[32] {};
	rs_sprintf_s(s8GetWayStr, sizeof(s8GetWayStr), "%d.%d.%d.%d", pstNetGeneral->Gateway[0], pstNetGeneral->Gateway[1], pstNetGeneral->Gateway[2], pstNetGeneral->Gateway[3]);

#if defined(_UI_5_0_)
    if(CHK_BIT(&pstNetGeneral->NetworkMode, WIFI))
    {
    	if(strIpAddr.empty())
		{
			strIpAddr = GetDevIpAddr(NULL, "wlan0");
			rs_strcpy_s(pNetInfo->ipv4, sizeof(pNetInfo->ipv4), strIpAddr.c_str());
			GetDevNetMask(u8NetMask, "wlan0");
        	rs_memcpy_s(&pNetInfo->netmask, sizeof(pNetInfo->netmask), (long*)u8NetMask, sizeof(u8NetMask));
		}
		
       unsigned char u8GetWay[4] {};
        if((-1 != GetGateWayFromFile(u8GetWay, "wlan0")) || (-1 != GetGateWayFromFile(u8GetWay, "eth0")))
        {
           rs_memset_s(s8GetWayStr, sizeof(s8GetWayStr), 0, sizeof(s8GetWayStr));
    	   rs_sprintf_s(s8GetWayStr, sizeof(s8GetWayStr), "%d.%d.%d.%d", u8GetWay[0], u8GetWay[1], u8GetWay[2], u8GetWay[3]);
    	}
    }
    else if(CHK_BIT(&pstNetGeneral->NetworkMode, PPPOE))
    {
        unsigned char u8GetWay[4] {};
        if((-1 != GetGateWayFromFile(u8GetWay, "ppp0")) || (-1 != GetGateWayFromFile(u8GetWay, "eth0")))
        {
            rs_memset_s(s8GetWayStr, sizeof(s8GetWayStr), 0, sizeof(s8GetWayStr));
    		rs_sprintf_s(s8GetWayStr, sizeof(s8GetWayStr), "%d.%d.%d.%d", u8GetWay[0], u8GetWay[1], u8GetWay[2], u8GetWay[3]);
    	}
    }
    else
    {
        unsigned char u8GetWay[4] {};
        if(-1 != GetGateWayFromFile(u8GetWay, "eth0"))
        {
           rs_memset_s(s8GetWayStr, sizeof(s8GetWayStr), 0, sizeof(s8GetWayStr));
    	   rs_sprintf_s(s8GetWayStr, sizeof(s8GetWayStr), "%d.%d.%d.%d", u8GetWay[0], u8GetWay[1], u8GetWay[2], u8GetWay[3]);
    	}
    }
#else
	unsigned char u8GetWay[4] {};
	if((pstNetGeneral->NetworkMode == DHCP) && (-1 != GetGateWayFromFile(u8GateWay, "eth0")))
	{
		rs_memset_s(s8GetWayStr, sizeof(s8GetWayStr), 0, sizeof(s8GetWayStr));
    	rs_sprintf_s(s8GetWayStr, sizeof(s8GetWayStr), "%d.%d.%d.%d", u8GetWay[0], u8GetWay[1], u8GetWay[2], u8GetWay[3]);
	}
#endif
	rs_sprintf_s(pNetInfo->ipv4gateway, sizeof(pNetInfo->ipv4gateway), "%s", s8GetWayStr);
	rs_sprintf_s(pNetInfo->ipv4dns, sizeof(pNetInfo->ipv4dns), "%d.%d.%d.%d", pstNetGeneral->Dns1[0], pstNetGeneral->Dns1[1], pstNetGeneral->Dns1[2], pstNetGeneral->Dns1[3]);
	rs_sprintf_s(pNetInfo->ipv4dns2, sizeof(pNetInfo->ipv4dns2), "%d.%d.%d.%d", pstNetGeneral->Dns2[0], pstNetGeneral->Dns2[1], pstNetGeneral->Dns2[2], pstNetGeneral->Dns2[3]);

#if defined(_UI_5_0_)
    if(CHK_BIT(&pstNetGeneral->NetworkMode, DHCP))
#else
	if(pstNetGeneral->NetworkMode == DHCP)
#endif
	{
		pNetInfo->ipv4dhcpenbale = 1;
	}
	else
	{
		pNetInfo->ipv4dhcpenbale = 0;
	}

	pNetInfo->httpPort = pstNetGeneral->WebPort;
	pNetInfo->httpEnable = pstNetGeneral->httpEnable;

	pNetInfo->httpsPort = pstHttpsParam->HttpsPort;
	pNetInfo->httpsEnable = pstHttpsParam->HttpsSwitch;

	pNetInfo->rtspPort = pstRtstParam->RtspPort;
	pNetInfo->rtspEnable = pstRtstParam->RtspSwitch;

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetUserInfo(ONVIF_USER_INFO_TYPE *pUserInfo)
{
	if(!pUserInfo)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}

	const IpcSysJsonPara::UserParam_t* pstUser = NULL;
	GetStructPtrM(pstUser, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
	RS_S32 s32UserNum=0;

	for(RS_S32 i = 0; i < MAX_USER_NUM; i++)
	{
		if(pstUser[i].UserSwitch == 1)
		{
			pUserInfo->authority = pstUser[i].OnvifRight;
			rs_strcpy_s(pUserInfo->userName, sizeof(pUserInfo->userName), pstUser[i].UserName);
			rs_strcpy_s(pUserInfo->password, sizeof(pUserInfo->password), pstUser[i].Password);
			++s32UserNum;
			pUserInfo++;
		}
	}

	return s32UserNum;
}

RS_S32 OnvifParamAdpter::CreateUserInfo(ONVIF_USER_INFO_TYPE *pUserInfo)
{
	if(!pUserInfo)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}

	if(strlen(pUserInfo->password) == 0)
	{
		return RS_FAILURE;
	}

    MainThread *pCMainthread = MainThread::Instance();

	IpcSysJsonPara::UserParam_t stUserParam[MAX_USER_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam);

	RS_S32 i = 0;

	for(i = 0; i < MAX_USER_NUM; i++)
	{			
		if(stUserParam[i].UserSwitch != 1)
		{
			break;
		}
	}
	
	if(i == MAX_USER_NUM)
	{
		return RS_FAILURE;
	}
	
	rs_strcpy_s(stUserParam[i].UserName, sizeof(stUserParam[i].UserName), pUserInfo->userName);
	rs_strcpy_s(stUserParam[i].Password, sizeof(stUserParam[i].Password), pUserInfo->password);
	rs_strcpy_s(stUserParam[i].PwdConfirm, sizeof(stUserParam[i].PwdConfirm), pUserInfo->password);
	stUserParam[i].OnvifRight = pUserInfo->authority;
	stUserParam[i].UserSwitch = 1;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam, false);

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::ModifyUserInfo(ONVIF_USER_INFO_TYPE *pUserInfo)
{
	if(!pUserInfo)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}

	RS_S32 newPwLength = strlen(pUserInfo->password);
	if(newPwLength == 0)
	{
		return RS_FAILURE;
	}

    
	if(UserManage::PVR_OK != UserManage::checkPassword(pUserInfo->password, newPwLength))
	{
		return RS_FAILURE;
	}

    MainThread *pCMainthread = MainThread::Instance();
	IpcSysJsonPara::RtspParam_t stRtsp,stRtspBp;

	IpcSysJsonPara::UserParam_t stUserParam[MAX_USER_NUM], stUserParamBp[MAX_USER_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam);
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, stRtsp);

	rs_memcpy_s(stUserParamBp, sizeof(stUserParam), stUserParam, sizeof(stUserParam));
	rs_memcpy_s(&stRtspBp, sizeof(IpcSysJsonPara::RtspParam_t), &stRtsp, sizeof(IpcSysJsonPara::RtspParam_t));

	for(RS_S32 i = 0; i < MAX_USER_NUM; i++)
	{
		if(strcmp(pUserInfo->userName, stUserParam[i].UserName) == 0)
		{
			rs_strcpy_s(stRtsp.RtspPassword, sizeof(stRtsp.RtspPassword), pUserInfo->password);
			rs_strcpy_s(stUserParam[i].Password, sizeof(stUserParam[i].Password), pUserInfo->password);
			rs_strcpy_s(stUserParam[i].PwdConfirm, sizeof(stUserParam[i].PwdConfirm), pUserInfo->password);
			stUserParam[i].OnvifRight= pUserInfo->authority;
			break;
		}
	}

	if(0 != memcmp(stUserParam[0].Password, stUserParamBp[0].Password, sizeof(stUserParam[0].Password)))
	{
		stUserParam[0].stLastModifyPasswd = SysTimeManage::GetSysTime();
        stUserParam[0].stLastModifyPasswd.year -= 2000;
		//pthread_mutex_lock(&pCMainthread->m_ModifyPasswordLock);
		//pCMainthread->m_bNeedModifyPassword = RS_FALSE;
		//pthread_mutex_unlock(&pCMainthread->m_ModifyPasswordLock);
	}

	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam, false);
	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_USER, &stUserParamBp, &stUserParam);
	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_RTSP,&stRtspBp,&stRtsp);
	
	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::DelUserInfo(ONVIF_USER_INFO_TYPE *pUserInfo)
{
	if(!pUserInfo)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}

	IpcSysJsonPara::UserParam_t stUserParam[MAX_USER_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam);

	for(RS_S32 i = 1; i < MAX_USER_NUM; i++)
	{
		if(strcmp(pUserInfo->userName, stUserParam[i].UserName) == 0)
		{
			stUserParam[i].UserSwitch = 0;
			break;
		}
	}

	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam, true);
	
	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::ResetFactory(RS_S8 IsSoft)
{
    MainThread *pCMainthread = MainThread::Instance();

	RS_S32 start = IpcSysJsonPara::TYPE_SYSTEM_GENERAL;
	RS_S32 end   = IpcSysJsonPara::JPT_MAX;

	for(RS_S32 i = start; i < end; i++)
	{
		if(i == IpcSysJsonPara::TYPE_NETWORK_GRNERAL && IsSoft)
			continue;
		
		pIpcJParmManage().DefaultParameter((IpcSysJsonPara::JsonParamType_E)i);
	}

	if(pIpcJParmManage().getFuncSwitch()->LogEnable)
	{
		IpcLog_t log{};
		log.MainType = LOG_SYSTEM;
		log.SubType = SYS_DEFAULT;
		log.Operation = SYSTEM_DEFAULT;
		Log::Instance()->WriteLog(log);
	}

	RestartOnvifScan();
	return RS_SUCCESS;
}

RS_U8 OnvifParamAdpter::GetOnvifBitrate(RS_S32 bitrate, MENC_STREAM_TYPE_E mst)
{
	RS_S32 s32Bitrate = 0;

	switch(mst)
	{
	    case MENC_TYPE_BIGSTREAM:
    	{
#ifndef _SUPPORT_URMET_BITRATE_
    		if(bitrate <= 32)
    		{
    			s32Bitrate = MAIN_BITRATE_32k;
    		}
    		else if(bitrate <= 48)
    		{
    			s32Bitrate = MAIN_BITRATE_48k;
    		}
    		else if(bitrate <= 64)
    		{
    			s32Bitrate = MAIN_BITRATE_64k;
    		}
    		else if(bitrate <= 80)
    		{
    			s32Bitrate = MAIN_BITRATE_80k;
    		}
    		else if(bitrate <= 96)
    		{
    			s32Bitrate = MAIN_BITRATE_96k;
    		}
    		else if(bitrate <= 128)
    		{
    			s32Bitrate = MAIN_BITRATE_128k;
    		}
    		else if(bitrate <= 160)
    		{
    			s32Bitrate = MAIN_BITRATE_160k;
    		}
    		else if(bitrate <= 192)
    		{
    			s32Bitrate = MAIN_BITRATE_192k;
    		}
    		else if(bitrate <= 224)
    		{
    			s32Bitrate = MAIN_BITRATE_224k;
    		}
    		else if(bitrate <= 256)
    		{
    			s32Bitrate = MAIN_BITRATE_256k;
    		}
            else if(bitrate <= 320)
            {
                s32Bitrate = MAIN_BITRATE_320k;
            }
#else
    		if(bitrate <= 256)
    		{
    			s32Bitrate = MAIN_BITRATE_256k;
    		}
#endif
    		else if(bitrate <= 384)
    		{
    			s32Bitrate = MAIN_BITRATE_384k;
    		}
#ifndef _SUPPORT_URMET_BITRATE_
    		else if(bitrate <= 448)
    		{
    			s32Bitrate = MAIN_BITRATE_448k;
    		}
#endif
    		else if(bitrate <= 512)
    		{
    			s32Bitrate = MAIN_BITRATE_512k;
    		}
#ifndef _SUPPORT_URMET_BITRATE_
    		else if(bitrate <= 640)
    		{
    			s32Bitrate = MAIN_BITRATE_640k;
    		}
#endif
    		else if(bitrate <= 768)
    		{
    			s32Bitrate = MAIN_BITRATE_768k;
    		}
#ifndef _SUPPORT_URMET_BITRATE_
    		else if(bitrate <= 896)
    		{
    			s32Bitrate = MAIN_BITRATE_896k;
    		}
#endif
    		else if(bitrate <= 1024)
    		{
    			s32Bitrate = MAIN_BITRATE_1024k;
    		}
#ifndef _SUPPORT_URMET_BITRATE_
    		else if(bitrate <= 1280)
    		{
    			s32Bitrate = MAIN_BITRATE_1280k;
    		}
#endif
    		else if(bitrate <= 1536)
    		{
    			s32Bitrate = MAIN_BITRATE_1536k;
    		}
#ifndef _SUPPORT_URMET_BITRATE_
    		else if(bitrate <= 1792)
    		{
    			s32Bitrate = MAIN_BITRATE_1792k;
    		}
#endif
    		else if(bitrate <= 2048)
    		{
    			s32Bitrate = MAIN_BITRATE_2048k;
    		}
    		else if(bitrate <= 3072)
    		{
    			s32Bitrate = MAIN_BITRATE_3072k;
    		}
    		else if(bitrate <= 4096)
    		{
    			s32Bitrate = MAIN_BITRATE_4096k;
    		}
    		else if(bitrate <= 5120)
    		{
    			s32Bitrate = MAIN_BITRATE_5120k;
    		}
    		else if(bitrate <= 6144)
    		{
    			s32Bitrate = MAIN_BITRATE_6144k;
    		}
    		else if(bitrate <= 8192)
    		{
    			s32Bitrate = MAIN_BITRATE_8192k;
    		}
    		else if(bitrate <= 10240)
    		{
    			s32Bitrate = MAIN_BITRATE_10240k;
    		}
    		else if(bitrate <= 12288)
    		{
    			s32Bitrate = MAIN_BITRATE_12288k;
    		}
#ifndef _SUPPORT_URMET_BITRATE_
    		else if(bitrate <= 16384)
    		{
    			s32Bitrate = MAIN_BITRATE_16384k;
    		}	
    		else
    		{
    			s32Bitrate = MAIN_BITRATE_16384k;
    		}
#endif
    	}
	        break;
	    case MENC_TYPE_SMALLSTREAM:
    	{
#ifndef _SUPPORT_URMET_BITRATE_
    		if(bitrate <= 8)
    		{
    			s32Bitrate = SUB_BITRATE_8k;
    		}
    		else if(bitrate <= 16)
    		{
    			s32Bitrate = SUB_BITRATE_16k;
    		}
    		else if(bitrate <= 24)
    		{
    			s32Bitrate = SUB_BITRATE_24k;
    		}
    		else if(bitrate <= 32)
    		{
    			s32Bitrate = SUB_BITRATE_32k;
    		}
    		else if(bitrate <= 48)
    		{
    			s32Bitrate = SUB_BITRATE_48k;
    		}
    		else if(bitrate <= 64)
    		{
    			s32Bitrate = SUB_BITRATE_64k;
    		}
    		else if(bitrate <= 80)
    		{
    			s32Bitrate = SUB_BITRATE_80k;
    		}
#else
    		if(bitrate <= 64)
    		{
    			s32Bitrate = SUB_BITRATE_64k;
    		}
#endif
    		else if(bitrate <= 96)
    		{
    			s32Bitrate = SUB_BITRATE_96k;
    		}
    		else if(bitrate <= 128)
    		{
    			s32Bitrate = SUB_BITRATE_128k;
    		}
#ifndef _SUPPORT_URMET_BITRATE_
    		else if(bitrate <= 160)
    		{
    			s32Bitrate = SUB_BITRATE_160k;
    		}
    		else if(bitrate <= 192)
    		{
    			s32Bitrate = SUB_BITRATE_192k;
    		}
    		else if(bitrate <= 224)
    		{
    			s32Bitrate = SUB_BITRATE_224k;
    		}
#endif
    		else if(bitrate <= 256)
    		{
    			s32Bitrate = SUB_BITRATE_256k;
    		}
#ifndef _SUPPORT_URMET_BITRATE_
    		else if(bitrate <= 320)
    		{
    			s32Bitrate = SUB_BITRATE_320k;
    		}
#endif
    		else if(bitrate <= 384)
    		{
    			s32Bitrate = SUB_BITRATE_384k;
    		}
#ifndef _SUPPORT_URMET_BITRATE_
    		else if(bitrate <= 448)
    		{
    			s32Bitrate = SUB_BITRATE_448k;
    		}
#endif
    		else if(bitrate <= 512)
    		{
    			s32Bitrate = SUB_BITRATE_512k;
    		}
    		else if(bitrate <= 768)
    		{
    			s32Bitrate = SUB_BITRATE_768k;
    		}
#ifdef _SUPPORT_URMET_BITRATE_
    		else if(bitrate <= 896)
    		{
    			s32Bitrate = SUB_BITRATE_896k;
    		}
#endif
    		else if(bitrate <= 1024)
    		{
    			s32Bitrate = SUB_BITRATE_1024k;
    		}
    		else if(bitrate <= 1536)
    		{
    			s32Bitrate = SUB_BITRATE_1536k;
    		}
    		else if(bitrate <= 2048)
    		{
    			s32Bitrate = SUB_BITRATE_2048k;
    		}
#ifndef _SUPPORT_URMET_BITRATE_
    		else if(bitrate <= 3072)
    		{
    			s32Bitrate = SUB_BITRATE_3072k;
    		}	
    		else if(bitrate <= 4096)
    		{
    			s32Bitrate = SUB_BITRATE_4096k;
    		}
    		else if(bitrate <= 5120)
    		{
    			s32Bitrate = SUB_BITRATE_5120k;
    		}
    		else
    		{
    			s32Bitrate = SUB_BITRATE_5120k;			
    		}
#endif
    	}
	        break;
	    case MENC_TYPE_MOBILESTREAM:
	    default:
    	{
#ifndef _SUPPORT_URMET_BITRATE_
    		if(bitrate <= 8)
    		{
    			s32Bitrate = SUB_BITRATE_8k;
    		}
    		else if(bitrate <= 16)
    		{
    			s32Bitrate = SUB_BITRATE_16k;
    		}
    		else if(bitrate <= 24)
    		{
    			s32Bitrate = SUB_BITRATE_24k;
    		}
    		else if(bitrate <= 32)
    		{
    			s32Bitrate = SUB_BITRATE_32k;
    		}
    		else if(bitrate <= 48)
    		{
    			s32Bitrate = SUB_BITRATE_48k;
    		}
    		else if(bitrate <= 64)
    		{
    			s32Bitrate = SUB_BITRATE_64k;
    		}
    		else if(bitrate <= 80)
    		{
    			s32Bitrate = SUB_BITRATE_80k;
    		}
#else
    		if(bitrate <= 64)
    		{
    			s32Bitrate = SUB_BITRATE_64k;
    		}
#endif
    		else if(bitrate <= 96)
    		{
    			s32Bitrate = SUB_BITRATE_96k;
    		}
    		else if(bitrate <= 128)
    		{
    			s32Bitrate = SUB_BITRATE_128k;
    		}
#ifndef _SUPPORT_URMET_BITRATE_
    		else if(bitrate <= 160)
    		{
    			s32Bitrate = SUB_BITRATE_160k;
    		}
    		else if(bitrate <= 192)
    		{
    			s32Bitrate = SUB_BITRATE_192k;
    		}
    		else if(bitrate <= 224)
    		{
    			s32Bitrate = SUB_BITRATE_224k;
    		}
#endif
    		else if(bitrate <= 256)
    		{
    			s32Bitrate = SUB_BITRATE_256k;
    		}
#ifndef _SUPPORT_URMET_BITRATE_
    		else if(bitrate <= 320)
    		{
    			s32Bitrate = SUB_BITRATE_320k;
    		}
#endif
    		else if(bitrate <= 384)
    		{
    			s32Bitrate = SUB_BITRATE_384k;
    		}
#ifndef _SUPPORT_URMET_BITRATE_
    		else if(bitrate <= 448)
    		{
    			s32Bitrate = SUB_BITRATE_448k;
    		}
#endif
    		else if(bitrate <= 512)
    		{
    			s32Bitrate = SUB_BITRATE_512k;
    		}
    		else if(bitrate <= 768)
    		{
    			s32Bitrate = SUB_BITRATE_768k;
    		}
#ifdef _SUPPORT_URMET_BITRATE_
    		else if(bitrate <= 896)
    		{
    			s32Bitrate = SUB_BITRATE_896k;
    		}
#endif
    		else if(bitrate <= 1024)
    		{
    			s32Bitrate = SUB_BITRATE_1024k;
    		}
    		else if(bitrate <= 1536)
    		{
    			s32Bitrate = SUB_BITRATE_1536k;
    		}
#ifdef _SUPPORT_URMET_BITRATE_
    		else if(bitrate <= 1792)
    		{
    			s32Bitrate = SUB_BITRATE_1792k;
    		}
    		else
    		{
    			s32Bitrate = SUB_BITRATE_2048k;
    		}
#else
            else
            {
                s32Bitrate = SUB_BITRATE_1536k;         
            }
#endif
    	}
	        break;
	}

	return s32Bitrate;
}

RS_S32 OnvifParamAdpter::GetOnvifTimeZoneStr(RS_S32 tz , RS_S8* pTzStr, int ptz_sz)
{
	GetCSTTimeZoneStr(tz, pTzStr, ptz_sz);
	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetOnvifTimeZone(const RS_S8* pTzStr)
{
	RS_S32 timeZone = GetTimeZone(pTzStr);
	return timeZone;
}

RS_S32 OnvifParamAdpter::GetOsdInfo(ONVIF_OSD_CFG_INFO_TYPE * pGetOsdinfo)
{
	if(!pGetOsdinfo)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}

	//const IpcSysJsonPara::OSDParam_t (*pstOsdParam)[MAX_OSD_NUM] = (const IpcSysJsonPara::OSDParam_t (*)[MAX_OSD_NUM])pIpcJParmManage().GetStructPtr<IpcSysJsonPara::OSDParam_t>(IpcSysJsonPara::TYPE_LIVE_OSD);
	const IpcSysJsonPara::OSDParam_t (*pstOsdParam)[MAX_OSD_NUM] = NULL;
	GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
	//const IpcSysJsonPara::SysGeneralParam_t *pstSysGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SysGeneralParam_t>(IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
	const IpcSysJsonPara::SysGeneralParam_t* pstSysGenParam = NULL;
	GetStructPtrM(pstSysGenParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);

	for(RS_S32 i = 0 ; i < GetMaxChnNum() ; i++)
	{
		 
		pGetOsdinfo->dateDisplaySwitch = pstOsdParam[i][OSD_PREVIEW_TIME].OSDSwitch;     
		pGetOsdinfo->datePosX    = pstOsdParam[i][OSD_PREVIEW_TIME].Rect.X;
		pGetOsdinfo->datePosY    = pstOsdParam[i][OSD_PREVIEW_TIME].Rect.Y;
		pGetOsdinfo->DateFormat = pstSysGenParam->DateMode;
		pGetOsdinfo->TimeFormat = pstSysGenParam->TimeMode;

		 
		pGetOsdinfo->chnalDisplaySwitch = pstOsdParam[i][OSD_CHN_NAME].OSDSwitch;
		pGetOsdinfo->chnalPosX    = pstOsdParam[i][OSD_CHN_NAME].Rect.X;
		pGetOsdinfo->chnalPosY    = pstOsdParam[i][OSD_CHN_NAME].Rect.Y;
		rs_memcpy_s(pGetOsdinfo->plainText, sizeof(pGetOsdinfo->plainText), pstOsdParam[i][OSD_CHN_NAME].Content, sizeof(pGetOsdinfo->plainText));
		pGetOsdinfo++;
	}

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::SetOsdInfo(ONVIF_OSD_CFG_INFO_TYPE * pSetOsdinfo, int Chnnum)
{
    MainThread *pCMainthread = MainThread::Instance();

	IpcSysJsonPara::OSDParam_t stOsdParam[MAX_CHN_NUM][MAX_OSD_NUM],OsdPramBp[MAX_CHN_NUM][MAX_OSD_NUM];
	IpcSysJsonPara::SysGeneralParam_t stSysGenParam, stSysGenParamBp;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGenParam);
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, stOsdParam);
	rs_memcpy_s(OsdPramBp, sizeof(stOsdParam), stOsdParam, sizeof(stOsdParam));
	rs_memcpy_s(&stSysGenParamBp, sizeof(stSysGenParam), &stSysGenParam, sizeof(stSysGenParam));
	
	for(RS_S32 i = 0 ; i < GetMaxChnNum(); i++)
	{
		stOsdParam[i][OSD_PREVIEW_TIME].OSDSwitch = pSetOsdinfo[i].dateDisplaySwitch;
		if((pSetOsdinfo[i].datePosX >= 0 && pSetOsdinfo[i].datePosX <= 704) &&
			(pSetOsdinfo[i].datePosY >= 0 && pSetOsdinfo[i].datePosY <= 576))
		{
			stOsdParam[i][OSD_PREVIEW_TIME].Rect.X    = pSetOsdinfo[i].datePosX;
			stOsdParam[i][OSD_PREVIEW_TIME].Rect.Y    = pSetOsdinfo[i].datePosY;
		}

		if (stOsdParam[i][OSD_PREVIEW_TIME].Rect.X != OsdPramBp[i][OSD_PREVIEW_TIME].Rect.X ||
			stOsdParam[i][OSD_PREVIEW_TIME].Rect.Y != OsdPramBp[i][OSD_PREVIEW_TIME].Rect.Y)
		{
			stOsdParam[i][OSD_PREVIEW_TIME].OSDEdge = 0;
		}

		stSysGenParam.DateMode = pSetOsdinfo[Chnnum].DateFormat;
		stSysGenParam.TimeMode = pSetOsdinfo[Chnnum].TimeFormat;

		stOsdParam[i][OSD_CHN_NAME].OSDSwitch = pSetOsdinfo[i].chnalDisplaySwitch;
		if((pSetOsdinfo[i].chnalPosX >= 0 && pSetOsdinfo[i].chnalPosX <= 704) &&
			(pSetOsdinfo[i].chnalPosY >= 0 && pSetOsdinfo[i].chnalPosY <= 576))
		{
			stOsdParam[i][OSD_CHN_NAME].Rect.X    = pSetOsdinfo[i].chnalPosX;
			stOsdParam[i][OSD_CHN_NAME].Rect.Y    = pSetOsdinfo[i].chnalPosY;
		}

		if (stOsdParam[i][OSD_CHN_NAME].Rect.X != OsdPramBp[i][OSD_CHN_NAME].Rect.X ||
            stOsdParam[i][OSD_CHN_NAME].Rect.Y != OsdPramBp[i][OSD_CHN_NAME].Rect.Y)
        {
            stOsdParam[i][OSD_CHN_NAME].OSDEdge = 0;
        }

        string Transfer(pSetOsdinfo[i].plainText, 31);
		Filter_IllegalText(Transfer, Transfer.size(), stOsdParam[i][OSD_CHN_NAME].Content, sizeof(stOsdParam[i][OSD_CHN_NAME].Content));
	}
		
	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGenParam, false);
	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, stOsdParam, true);


	if(memcmp(stOsdParam, OsdPramBp, sizeof(stOsdParam)))
	{
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_LIVE_OSD, &OsdPramBp, &stOsdParam);
	}
	if(memcmp(&stSysGenParam, &stSysGenParamBp, sizeof(stSysGenParam)))
	{
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_GENERAL, &stSysGenParamBp, &stSysGenParam);
	}

	return RS_SUCCESS;
}

RS_VOID OnvifParamAdpter::RunPtzForDF(RS_S32 chnnum, RS_S32 operateType, RS_S32 point, RS_S32 speedX, RS_S32 speedY, RS_S32 zoomSpeed, RS_VOID *ptzinfo)
{
	RS_U32 ch = chnnum; 	
	MainThread *pCMainthread = MainThread::Instance();
	RS_U32 u32CurrentCmd = FOCUS_MAX;
	switch ( operateType )
	{
		case ONVIF_PTZ_STOP:
		{

			if(m_OnvifPtzStopFlag == 0 && pCMainthread->m_OnvifPtzCheckCount != 0)
			{
				pCMainthread->GetAutoFocusCurCmd(ch, u32CurrentCmd);
				if(u32CurrentCmd != FOCUS_AUTOFOCUS)
				{
					pCMainthread->SetFocusParam(ch, m_operateType, 0, 1);
				}
				pCMainthread->m_OnvifPtzCheckCount = 0;
			}
			break;
		}
		case ONVIF_PTZ_ZOOM_IN:
		{
			m_OnvifPtzStopFlag = 1;
			m_operateType = FOCUS_ZOOM_IN;
			pCMainthread->GetAutoFocusCurCmd(ch, u32CurrentCmd);
			if(u32CurrentCmd != FOCUS_AUTOFOCUS)
			{
				pCMainthread->SetFocusParam(ch, FOCUS_ZOOM_IN, 0, 0);
			}
			m_OnvifPtzStopFlag = 0;
			break;
		}
		case ONVIF_PTZ_ZOOM_OUT:
		{
			m_OnvifPtzStopFlag = 1;
			m_operateType = FOCUS_ZOOM_OUT;
			pCMainthread->GetAutoFocusCurCmd(ch, u32CurrentCmd);
			if(u32CurrentCmd != FOCUS_AUTOFOCUS)
			{
				pCMainthread->SetFocusParam(ch, FOCUS_ZOOM_OUT, 0, 0); 
			}
			m_OnvifPtzStopFlag = 0;
			break;
		}
		case ONVIF_PTZ_FOCUS_NEAR:
		{
			m_OnvifPtzStopFlag = 1;
			m_operateType = FOCUS_NEAR;
			pCMainthread->GetAutoFocusCurCmd(ch, u32CurrentCmd);
			if(u32CurrentCmd != FOCUS_AUTOFOCUS)
			{
				pCMainthread->SetFocusParam(ch, FOCUS_NEAR, 0, 0); 
			}
			m_OnvifPtzStopFlag = 0;			
			break;
		}
		case ONVIF_PTZ_FOCUS_FAR:
		{
			m_OnvifPtzStopFlag = 1;
			m_operateType = FOCUS_FAR;
			pCMainthread->GetAutoFocusCurCmd(ch, u32CurrentCmd);
			if(u32CurrentCmd != FOCUS_AUTOFOCUS)
			{
				pCMainthread->SetFocusParam(ch, FOCUS_FAR, 0, 0); 
			}
			m_OnvifPtzStopFlag = 0;
			break;
		}
		default:
		{
			DEBUG("ptz not support operateType %d\r\n", operateType);
			break;
		}
	}
}

RS_VOID OnvifParamAdpter::RunPtzForAF(RS_S32 s32Cmd, RS_S32 s32Index, RS_S32 s32Param2)
{
	MainThread *pCMainthread = MainThread::Instance();
	int ctlSpeed = 5;
	int	ctlCmd = s32Cmd;
	int SpeedOrIndex = s32Index;
	int flag = s32Param2;

	switch (ctlCmd)
	{
		case ONVIF_PTZ_STOP:
			ctlCmd = m_operateType;
			flag = 2;
			break;
		case ONVIF_PTZ_ZOOM_IN:
			m_operateType = PTZLOCAL_CMD_ZOOMIN;
			ctlCmd = PTZLOCAL_CMD_ZOOMIN;
			flag  = 1;
			break;
		case ONVIF_PTZ_ZOOM_OUT:
			m_operateType = PTZLOCAL_CMD_ZOOMOUT;
			ctlCmd = PTZLOCAL_CMD_ZOOMOUT;
			flag  = 1;
			break;
		case ONVIF_PTZ_FOCUS_NEAR:
			m_operateType = PTZLOCAL_CMD_FOCUSNEAR;
			ctlCmd = PTZLOCAL_CMD_FOCUSNEAR;
			flag  = 1;
			break;
		case ONVIF_PTZ_FOCUS_FAR:
			m_operateType = PTZLOCAL_CMD_FOCUSFAR;
			ctlCmd = PTZLOCAL_CMD_FOCUSFAR;
			flag  = 1;
			break;
		/*
		case PTZLOCAL_AUTO_FOCUS:
			ctlCmd = PTZLOCAL_AUTO_FOCUS;
			break;
		case PTZLOCAL_REFRESH_INFOR:
			ctlCmd = PTZLOCAL_REFRESH_INFOR; 	//refresh
			break;
		case PTZLOCAL_CMD_DEFAULT:
		{
			ctlCmd = PTZLOCAL_CMD_DEFAULT;		//default
		}
			break;
		case PTZLOCAL_CMD_IRISOPEN:
			ctlCmd = PTZLOCAL_CMD_IRISOPEN;
			break;
		case PTZLOCAL_CMD_IRISCLOSE:
			ctlCmd = PTZLOCAL_CMD_IRISCLOSE;
			break;
		*/
		default:
			break;
	}
	
	printf("\033[1;31;40m<%s>(%d) *** cmd[%d] flag[%d]***   \033[0m\n", __func__, __LINE__, ctlCmd, flag); 
	#if defined(__PLATFORM_AX620__)
	MainThread::Instance()->AfCtrl(ctlCmd, SpeedOrIndex, flag);
	#endif
}

RS_VOID OnvifParamAdpter::RunPtzForDome(RS_S32 operateType, RS_S32 point, RS_S32 speedX, RS_S32 speedY, RS_S32 zoomSpeed, RS_VOID *ptzinfo)
{
	//static_assert(sizeof(RsOnvifPtzCrlInfo_t) == sizeof(DomeRsOnvifInfo_T), "DomeMode::RsOnvifPtzCrlInfo_t && DomeRsOnvifInfo_T no equel!!!");
	static_assert(static_cast<int>(DOME_ONVIF_PTZ_SET_SHUTTER_SPEED) == static_cast<int>(ONVIF_PTZ_SET_SHUTTER_SPEED), "DomeMode::DOME_ONVIF_PTZ_COUNT &ONVIF_PTZ_CONTROL_CODE，cmdenum no equel!!!");

	MainThread *pCMainthread = MainThread::Instance();

	DomeRsOnvifInfo_T ptzCrl = {0};
	RS_S32 speedx = RangeMap(speedX, 0, 64, 1, 100);
	RS_S32 speedy = RangeMap(speedY, 0, 64, 1, 100);
	RS_U32 u32CurrentCmd = FOCUS_MAX;
	IpcSysJsonPara::PTZ_INFO_S pPtzParam, pPtzParamBp;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
	rs_memcpy_s(&pPtzParamBp, sizeof(IpcSysJsonPara::PTZ_INFO_S), &pPtzParam, sizeof(IpcSysJsonPara::PTZ_INFO_S));

	switch (operateType)
	{
		case ONVIF_PTZ_STOP:
		{
			CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_STOP,  &ptzCrl);
			if(pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
			{
				pCMainthread->GetAutoFocusCurCmd(0, u32CurrentCmd);
				if(u32CurrentCmd != FOCUS_AUTOFOCUS)
				{
					if(m_operateType <= FOCUS_FAR)
					{
						if(m_operateType <= FOCUS_ZOOM_OUT)
						{
							CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_DF_FOCUS_ZOOM_STOP, &ptzCrl);
						}
						else
						{
							CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_DF_FOCUS_FOCUS_STOP, &ptzCrl);
						}
						m_operateType = FOCUS_MAX;
					}
					else
					{
						CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_DF_FOCUS_STOP, &ptzCrl);
					}
				}
			}
			break;
		}
		case ONVIF_PTZ_UP:
		{
			ptzCrl.SpeedOrIndex = speedy;
			CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_UP, &ptzCrl);
			break;
		}
		case ONVIF_PTZ_DOWN:
		{
			ptzCrl.SpeedOrIndex = speedy;
			CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_DOWN, &ptzCrl);
			break;
		}
		case ONVIF_PTZ_LEFT:
		{
			ptzCrl.SpeedOrIndex = speedx;
			CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_LEFT, &ptzCrl);
			break;
		}
		case ONVIF_PTZ_RIGHT:
		{
			ptzCrl.SpeedOrIndex = speedx;
			CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_RIGHT, &ptzCrl);
			break;
		}
		case ONVIF_PTZ_LEFT_UP:
		{
			ptzCrl.SpeedOrIndex = speedx;
			ptzCrl.SpeedOrIndex = speedy;
			CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_LEFT_UP, &ptzCrl);
			break;
		}
		case ONVIF_PTZ_LEFT_DOWN:
		{
			ptzCrl.SpeedOrIndex = speedx;
			ptzCrl.SpeedOrIndex = speedy;
			CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_LEFT_DOWN, &ptzCrl);
			break;
		}
		case ONVIF_PTZ_RIGHT_UP:
		{
			ptzCrl.SpeedOrIndex = speedx;
			ptzCrl.SpeedOrIndex = speedy;
			CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_RIGHT_UP, &ptzCrl);
			break;
		}
		case ONVIF_PTZ_RIGHT_DOWN:
		{
			ptzCrl.SpeedOrIndex = speedx;
			ptzCrl.SpeedOrIndex = speedy;
			CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_RIGHT_DOWN, &ptzCrl);
			break;
		}
		case ONVIF_PTZ_ZOOM_IN:
		{
			m_OnvifPtzStopFlag = 1;
			m_operateType = FOCUS_ZOOM_IN;
			CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_ZOOM_IN, &ptzCrl);
			m_OnvifPtzStopFlag = 0;
			break;
		}
		case ONVIF_PTZ_ZOOM_OUT:
		{
			m_OnvifPtzStopFlag = 1;
			m_operateType = FOCUS_ZOOM_OUT;
			CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_ZOOM_OUT, &ptzCrl);
			m_OnvifPtzStopFlag = 0;
			break;
		}
		case ONVIF_PTZ_FOCUS_NEAR:
		{
			m_OnvifPtzStopFlag = 1;
			m_operateType = FOCUS_NEAR;
			CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_FOCUS_NEAR, &ptzCrl);
			m_OnvifPtzStopFlag = 0;
			break;
		}
		case ONVIF_PTZ_FOCUS_FAR:
		{
			m_OnvifPtzStopFlag = 1;
			m_operateType = FOCUS_FAR;
			CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_FOCUS_FAR, &ptzCrl);
			m_OnvifPtzStopFlag = 0;
			break;
		}
		case ONVIF_PTZ_IRIS_ADD:
		{
			CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_IRIS_ADD, &ptzCrl);
			break;
		}
		case ONVIF_PTZ_IRIS_REDUCE:
		{
			CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_IRIS_REDUCE, &ptzCrl);
			break;
		}
		case ONVIF_PTZ_PERSET_POINT:
		{
			PRESET_ITEM_TYPE *PresetInfo = (PRESET_ITEM_TYPE *)ptzinfo;
			rs_memset_s(pPtzParam.preset_point[point - 1].token, sizeof(pPtzParam.preset_point[point - 1].token), 0, sizeof(pPtzParam.preset_point[point - 1].token));
			rs_memset_s(pPtzParam.preset_point[point - 1].name, sizeof(pPtzParam.preset_point[point - 1].name), 0, sizeof(pPtzParam.preset_point[point - 1].name));
			rs_memcpy_s(pPtzParam.preset_point[point- 1].name, sizeof(pPtzParam.preset_point[point- 1].name), PresetInfo->name, sizeof(PresetInfo->name));
			rs_sprintf_s(pPtzParam.preset_point[point - 1].token, sizeof(pPtzParam.preset_point[point - 1].token), "%d", point);
			pPtzParam.preset_point[point - 1].PresetBusy = 1;
			pPtzParam.preset_point[point - 1].time_interval = 3;//s32Time;
			if(pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
			{
				DomePosRadInfo_T stMs41908Pos = {};
				unsigned int zoomPositionMax = 0;
                unsigned int zoomPositionCur = 0;
#if !defined(__PLATFORM_AX620__) && !defined(__PLATFORM_NT9856X__)
               	OperationAFManager::Instance()->Get(0)->Rs_GetAutoFocusValue(AF_GET_ZOOM_VALUE, (unsigned int *)&zoomPositionMax, (unsigned int *)&zoomPositionCur);
#endif
				CIntfDomeManage::Instance()->TakeDomePosRadInfo(stMs41908Pos);
				pPtzParam.preset_point[point - 1].panPos = stMs41908Pos.panPos;
				pPtzParam.preset_point[point - 1].tiltPos = stMs41908Pos.tiltPos;
				pPtzParam.preset_point[point - 1].zoomPos = zoomPositionCur;
                pPtzParam.preset_point[point - 1].focusPos = stMs41908Pos.focusValue;
			}
			else
			{
				pPtzParam.preset_point[point - 1].panPos = 22;
				pPtzParam.preset_point[point - 1].tiltPos = 33;
			}
			ptzCrl.point = point;
			if(!pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
			{	
				CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_PERSET_POINT, &ptzCrl); 
			}

			break;
		}
		case ONVIF_PTZ_GOTO_POINT:
		{
			if(pPtzParam.preset_point[point - 1].PresetBusy)
			{
				ptzCrl.point = point;
				if(pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
				{
					ptzCrl.panPos = pPtzParam.preset_point[point - 1].panPos;
					ptzCrl.tiltPos = pPtzParam.preset_point[point - 1].tiltPos;
					ptzCrl.zoomPos = pPtzParam.preset_point[point - 1].zoomPos;
                	ptzCrl.focusPos = pPtzParam.preset_point[point - 1].focusPos;
				}
				CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_GOTO_POINT, &ptzCrl);
			}
			break;
		}
		case ONVIF_PTZ_CLEAR_POINT:
		{
			pPtzParam.preset_point[point-1].PresetBusy = 0;
			rs_memset_s(pPtzParam.preset_point[point - 1].token, sizeof(pPtzParam.preset_point[point - 1].token), 0, sizeof(pPtzParam.preset_point[point - 1].token));
			rs_memset_s(pPtzParam.preset_point[point - 1].name, sizeof(pPtzParam.preset_point[point - 1].name), 0, sizeof(pPtzParam.preset_point[point - 1].name));
			//rs_sprintf_s(pPtzParam.preset_point[point - 1].token, sizeof(pPtzParam.preset_point[point - 1].token), "%d", point);
			pPtzParam.preset_point[point - 1].time_interval = 0;
			pPtzParam.preset_point[point - 1].panPos = 0;
			pPtzParam.preset_point[point - 1].tiltPos = 0;
			ptzCrl.point = point;
			if(!pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
			{	
			CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_CLEAR_POINT, &ptzCrl);
			}
			break;
		}
		default:
		{
			DEBUG("ptz not support operateType %d\r\n", operateType);
			break;
		}

	}
	if(memcmp(&pPtzParam, &pPtzParamBp,sizeof(IpcSysJsonPara::PTZ_INFO_S)) != 0)
	{
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);
	}
}


RS_VOID OnvifParamAdpter::RunPtzCmd(RS_S32 chnnum, RS_S32 operateType, RS_S32 point, RS_S32 speedX, RS_S32 speedY, RS_S32 zoomSpeed, RS_VOID *ptzinfo)
{
	if(pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
	{
		return RunPtzForDome(operateType, point, speedX, speedY, zoomSpeed, ptzinfo);
	}

	#if defined(__PLATFORM_AX620__)
	#ifdef _SUPPORT_RS_FOCUS_
		if(pIpcJParmManage().getFuncSwitch()->SupportRSFocus)
		{
			return RunPtzForAF(operateType, 0, 1);
		}
	#endif
	#endif

	return RunPtzForDF(chnnum,operateType, point, speedX, speedY, zoomSpeed, ptzinfo);
}

RS_S32 OnvifParamAdpter::SetVideoMaxArea(ONVIF_VIDEO_MAX_AREA_TYPE * pVideoMaxArea)
{
	MainThread *pCMainthread = MainThread::Instance();
	IpcSysJsonPara::CameraParam_t stVideoParam[MAX_CHN_NUM], stVideoParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stVideoParam);
	rs_memcpy_s(stVideoParamBp, sizeof(stVideoParamBp), stVideoParam, sizeof(stVideoParamBp));

	if(pVideoMaxArea->rotateMode == 0)
		stVideoParam[0].Rotate = 0;
	else
	{
		stVideoParam[0].Rotate = pVideoMaxArea->rotateDegree / 90;
	}

	if(0 != memcmp(stVideoParamBp, stVideoParam, sizeof(stVideoParam)))
	{
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stVideoParam, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stVideoParamBp, stVideoParam);
	}
#if 0
    MainThread *pCMainthread = MainThread::Instance();

	Size_t stSize = {0, 0};
	stSize.h = pVideoMaxArea->currentheight;
	stSize.w = pVideoMaxArea->currentWidth;

	Resolution_E enRes = GetResolution(stSize);

	IpcSysJsonPara::MainStreamParam_t stMainStream[MAX_CHN_NUM], stMainStreamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStream);
	rs_memcpy_s(stMainStreamBp, sizeof(stMainStream), stMainStream, sizeof(stMainStream));

	IpcSysJsonPara::VolumeParam_t stVolumeParam;
	rs_memset_s(&stVolumeParam, sizeof(VolumeParam_t), 0, sizeof(VolumeParam_t));
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);

	for(RS_U32 i = 0;i < GetMaxChnNum(); i++)
	{
		stMainStream[i].Resolution = enRes;
	}

	if(stMainStream[0].AudioSwitch == 1 && stVolumeParam.AudioSwitch == 0)
	{
		stVolumeParam.AudioSwitch = 1;
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
	}

	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStream, true);
	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamBp, stMainStream);
#endif	
	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetVideoMaxArea(ONVIF_VIDEO_MAX_AREA_TYPE * pVideoMaxArea)
{
    MainThread *pCMainthread = MainThread::Instance();

	Size_t stMaxSize = {0,0};
	Size_t stMinSize = {0,0};
	Size_t stCurrentSize = {0,0};

	const IpcSysJsonPara::MainStreamParam_t* pstMainStream = NULL;
	GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);									
	
	for(int i=0;i < GetMaxChnNum();i++)
	{
        std::vector<Resolution_E> vResList = SensorManage::Instance()->GetResList(i, MENC_TYPE_BIGSTREAM);

		stCurrentSize = GetImageSize((Resolution_E)pstMainStream[i].Resolution);
		Resolution_E enMaxRes= vResList[vResList.size() - 1]; 
		stMaxSize = GetImageSize(enMaxRes);
	
		Resolution_E enMinRes= vResList[0];
		stMinSize = GetImageSize(enMinRes);

		pVideoMaxArea->frameRate = pstMainStream[i].Fps;
		pVideoMaxArea->currentheight = stCurrentSize.h;
		pVideoMaxArea->currentWidth  = stCurrentSize.w;
		pVideoMaxArea->maxHeight	 = stMaxSize.h;
		pVideoMaxArea->maxWidth 	 = stMaxSize.w;
		pVideoMaxArea->minHeight	 = stMinSize.h;
		pVideoMaxArea->minWidth 	 = stMinSize.w;
		pVideoMaxArea++;
	}

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetRelayOutput(ONVIF_RELAY_OUTPUT_TYPE *pRelayOutput)
{	
	if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum == 0)
    {
		return RS_FAILURE;
    }
	//const IpcSysJsonPara::IOParam_t* pstIOParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::IOParam_t>(IpcSysJsonPara::TYPE_ALARM_IO);
	const IpcSysJsonPara::IOParam_t* pstIOParam = NULL;
	GetStructPtrM(pstIOParam, IpcSysJsonPara::IOParam_t, IpcSysJsonPara::TYPE_ALARM_IO);									
	//const IpcSysJsonPara::OnvifParam_t* pstOnvifParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::OnvifParam_t>(IpcSysJsonPara::TYPE_NETWORK_ONVIF);
	const IpcSysJsonPara::OnvifParam_t* pstOnvifParam = NULL;
	GetStructPtrM(pstOnvifParam, IpcSysJsonPara::OnvifParam_t, IpcSysJsonPara::TYPE_NETWORK_ONVIF);	

	for (int s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum; s32Index++)
	{
		pRelayOutput[s32Index].relayMode =  pstOnvifParam->RelayOutput.relayMode;
		pRelayOutput[s32Index].logicalState = pstOnvifParam->RelayOutput.logicalState;
		pRelayOutput[s32Index].idleState = pstOnvifParam->RelayOutput.idleState;
		
		switch(pstIOParam[s32Index].AlarmOutTime)
		{
			case 0:
				pRelayOutput[s32Index].delayTime = 5000;//5s
				break;
			case 1:
				pRelayOutput[s32Index].delayTime = 10000;//10s
				break;
			case 2:
				pRelayOutput[s32Index].delayTime = 20000;//20s
				break;
			case 3:
				pRelayOutput[s32Index].delayTime = 30000;//30s
				break;
			default:
				pRelayOutput[s32Index].delayTime = 5000;//5s
				break;
		}
	}

	return sizeof(ONVIF_RELAY_OUTPUT_TYPE);
}

RS_S32 OnvifParamAdpter::SetRelayOutput(ONVIF_RELAY_OUTPUT_TYPE *pRelayOutput)
{
	int alarmOutChn = pRelayOutput->alarmOutChn;
    if((pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum == 0) || (alarmOutChn < 0) || (alarmOutChn >= pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum))
    {
		return RS_FAILURE;
    }
	MainThread *pCMainthread = MainThread::Instance();

	IpcSysJsonPara::IOParam_t stIOParam[MAX_ALARMIO_GROUPNUM], stIOParamBp[MAX_ALARMIO_GROUPNUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_IO, stIOParam);
	rs_memcpy_s(stIOParamBp, sizeof(stIOParam), stIOParam, sizeof(stIOParam));
	unsigned int u32WorkSec = 0;
#if 0
	if (pRelayOutput->idleState == 0)
	{
		stIOParam[alarmOutChn].IoAlarmSet = 2;
	}
	else if (pRelayOutput->idleState == 1)
	{
		stIOParam[alarmOutChn].IoAlarmSet = 0;
	}
#endif

	if (!pRelayOutput->relayMode)//monostable
	{

		switch(pRelayOutput->delayTime)
		{
			case 5000:
				stIOParam[alarmOutChn].AlarmOutTime = 0;
				u32WorkSec = 5;
				break;
			case 10000:
				stIOParam[alarmOutChn].AlarmOutTime = 1;
				u32WorkSec = 10;
				break;
			case 20000:
				stIOParam[alarmOutChn].AlarmOutTime = 2;
				u32WorkSec = 20;
				break;
			case 30000:
				stIOParam[alarmOutChn].AlarmOutTime = 3;
				u32WorkSec = 30;
				break;
			default:
				stIOParam[alarmOutChn].AlarmOutTime = 0;
				u32WorkSec = 0;
				break;
		}

	}

		
	if (0 != memcmp(stIOParamBp, stIOParam, sizeof(stIOParam)))
	{
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_IO, stIOParam, true);
	}

	IpcSysJsonPara::OnvifParam_t stOnvifParam;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_ONVIF, stOnvifParam);

	if(stOnvifParam.RelayOutput.relayMode)
	{
		if(pRelayOutput->relayMode == stOnvifParam.RelayOutput.relayMode && \
		   pRelayOutput->idleState == stOnvifParam.RelayOutput.idleState)
		{
			DEBUG("idleState:%d, logicalState:%d", pRelayOutput->idleState, pRelayOutput->logicalState);
			if(pRelayOutput->idleState)
			{
                AlarmIO::Instance()->RemoteCtrlOutput(alarmOutChn, pRelayOutput->logicalState ? true : false);
			}
			else
			{
                AlarmIO::Instance()->RemoteCtrlOutput(alarmOutChn, pRelayOutput->logicalState ? false : true);
			}
		}
	}
	else
	{
		DEBUG("idleState:%d,logicalState:%d, u32WorkSec:%d", pRelayOutput->idleState, pRelayOutput->logicalState, u32WorkSec);
		if(pRelayOutput->relayMode == stOnvifParam.RelayOutput.relayMode && \
		    pRelayOutput->idleState == stOnvifParam.RelayOutput.idleState)
		{
			if(pRelayOutput->idleState)
			{
                AlarmIO::Instance()->RemoteCtrlOutput(alarmOutChn, pRelayOutput->logicalState ? true : false);
			}
			else
			{
                AlarmIO::Instance()->RemoteCtrlOutput(alarmOutChn, pRelayOutput->logicalState ? false : true);
			}
		}
	}	

	if (pRelayOutput->logicalState != stOnvifParam.RelayOutput.logicalState || \
		pRelayOutput->relayMode != stOnvifParam.RelayOutput.relayMode || \
		pRelayOutput->idleState != stOnvifParam.RelayOutput.idleState)
	{
		stOnvifParam.RelayOutput.relayMode 	= pRelayOutput->relayMode;
		stOnvifParam.RelayOutput.logicalState = pRelayOutput->logicalState;
		stOnvifParam.RelayOutput.idleState	= pRelayOutput->idleState;

		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_ONVIF, stOnvifParam, true);
	}

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetRelayInput(ONVIF_RELAY_INPUT_TYPE *pRelayInput)
{
	const IpcSysJsonPara::IOParam_t* pstIOParam = NULL;
	GetStructPtrM(pstIOParam, IpcSysJsonPara::IOParam_t, IpcSysJsonPara::TYPE_ALARM_IO);		

	for (int s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum; s32Index++)
	{
		if(pstIOParam[s32Index].IoAlarmSet == 0)
		{
			pRelayInput[s32Index].idleState = 1;
		}
		else if(pstIOParam[s32Index].IoAlarmSet == 1)
		{
			pRelayInput[s32Index].idleState = 0;
		}
		else
		{
			pRelayInput[s32Index].idleState = 0;
		}
	}
	
	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::SetRelayInput(ONVIF_RELAY_INPUT_TYPE *pRelayInput)
{
	IpcSysJsonPara::IOParam_t stIOParam[MAX_ALARMIO_GROUPNUM], stIOParamBp[MAX_ALARMIO_GROUPNUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_IO, stIOParam);
	rs_memcpy_s(stIOParamBp, sizeof(stIOParam), stIOParam, sizeof(stIOParam));
	int alarmInChn = pRelayInput->alarmInChn;

	if(pRelayInput->idleState == 0)
	{
		stIOParam[alarmInChn].AlarmSetting = 1;
		stIOParam[alarmInChn].IoAlarmSet = 1;
	}
	else if(pRelayInput->idleState == 1)
	{
		stIOParam[alarmInChn].AlarmSetting = 1;
		stIOParam[alarmInChn].IoAlarmSet = 0;
	}
		
	if (0 != memcmp(stIOParamBp, stIOParam, sizeof(stIOParam)))
	{
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_IO, stIOParam, true);                
	}

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetDiscoveryMode(ONVIF_DISCOVERY_MODE_TYPE *pDiscoveryMode)
{
	IpcSysJsonPara::OnvifParam_t stOnvifParam;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_ONVIF, stOnvifParam);
	if(MainThread::Instance()->m_bSystemReboot == RS_TRUE)
	{
		stOnvifParam.DiscoveryMode.discoveryMode = 1;
	}
	size_t copy_len = sizeof(stOnvifParam.DiscoveryMode) < sizeof(ONVIF_DISCOVERY_MODE_TYPE) ? sizeof(stOnvifParam.DiscoveryMode) : sizeof(ONVIF_DISCOVERY_MODE_TYPE);
	rs_memcpy_s(pDiscoveryMode, sizeof(ONVIF_DISCOVERY_MODE_TYPE), &stOnvifParam.DiscoveryMode, copy_len);

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::SetDiscoveryMode(ONVIF_DISCOVERY_MODE_TYPE *pDiscoveryMode)
{
	IpcSysJsonPara::OnvifParam_t stOnvifParam;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_ONVIF, stOnvifParam);
	if(0 == memcmp(&stOnvifParam.DiscoveryMode, pDiscoveryMode, sizeof(IpcSysJsonPara::OnvifDiscoveryMode_t)))
	{
		return RS_SUCCESS;
	}

	rs_memcpy_s(&stOnvifParam.DiscoveryMode, sizeof(IpcSysJsonPara::OnvifDiscoveryMode_t), pDiscoveryMode, sizeof(IpcSysJsonPara::OnvifDiscoveryMode_t));
	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_ONVIF, stOnvifParam, true);

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetDeviceScope(ONVIF_DEVICE_SCOPE * pDeviceScope)
{
	const IpcSysJsonPara::OnvifParam_t* pstOnvifParam = NULL;
	GetStructPtrM(pstOnvifParam, IpcSysJsonPara::OnvifParam_t, IpcSysJsonPara::TYPE_NETWORK_ONVIF);		
	rs_memcpy_s(pDeviceScope, sizeof(ONVIF_DEVICE_SCOPE), &pstOnvifParam->DeviceScope, sizeof(pstOnvifParam->DeviceScope));

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::SetDeviceScope(ONVIF_DEVICE_SCOPE * pDeviceScope)
{
	IpcSysJsonPara::OnvifParam_t stOnvifParam;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_ONVIF, stOnvifParam);

	if(0 == memcmp(&stOnvifParam.DeviceScope, pDeviceScope, sizeof(IpcSysJsonPara::OnvifDeviceScope_t)))
	{
		return RS_SUCCESS;
	}

	rs_memcpy_s(&stOnvifParam.DeviceScope, sizeof(IpcSysJsonPara::OnvifDeviceScope_t), pDeviceScope, sizeof(IpcSysJsonPara::OnvifDeviceScope_t));
	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_ONVIF, stOnvifParam, true);

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetIPCCapability(ONVIF_IPC_Capability_TYPE *pRecvData)
{
    MainThread *pCMainthread = MainThread::Instance();
    rs_memset_s(pRecvData, sizeof(ONVIF_IPC_Capability_TYPE), 0, sizeof(ONVIF_IPC_Capability_TYPE));
	const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();

		//if(cpstFuncSwitch->DualTalkEnable)
	if(pIpcJParmManage().getFuncSwitch()->AudioShowFlag || pIpcJParmManage().getFuncSwitch()->MicInEnable)
	{
		pRecvData->IsAudioSupport = 1;
	}

	if(cpstFuncSwitch->DualTalkEnable)
	{
		pRecvData->IsAudioOutput = 1;
	}

	pRecvData->IsJPEGSupport = pIpcJParmManage().getFuncSwitch()->JPEGEnable;
	pRecvData->IsIoSupport = pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum;
	
	for (int chn = 0; chn < GetMaxChnNum(); chn++)
	{
		if (CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_MD))
		{
			pRecvData->IsAlarmSupportBit[chn] |= (1 << (ONVIF_ALARM_MOTION - 1));
			pRecvData->IsAlarmSupportBit[chn] |= (1 << (ONVIF_ALARM_VIDEO_SOURCE - 1));
		}
	#ifndef _SDK_FLASH_8M_
		for (int s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum; s32Index++)
        {
            pRecvData->IsAlarmSupportBit[s32Index] |= (1 << (ONVIF_ALARM_IO_INPUT - 1));
        }
		for (int s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum; s32Index++)
        {
            pRecvData->IsAlarmSupportBit[s32Index] |= (1 << (ONVIF_ALARM_IO_OUTPUT - 1));
        }
	#endif
	#if defined(_SUPPORT_NETHDD_) || !defined(_SDK_FLASH_8M_)
		if (pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
		{
			pRecvData->IsAlarmSupportBit[chn] |= (1 << (ONVIF_ALARM_JOBSTATE - 1));
			pRecvData->IsAlarmSupportBit[chn] |= (1 << (ONVIF_ALARM_RECORDINGCFG - 1));
			pRecvData->IsAlarmSupportBit[chn] |= (1 << (ONVIF_ALARM_TRACKCFG - 1));
			pRecvData->IsAlarmSupportBit[chn] |= (1 << (ONVIF_ALARM_JOBCFG - 1));
		}
	#endif
		if (pIpcJParmManage().getFuncSwitch()->PirEnable)
		{
			pRecvData->IsAlarmSupportBit[chn] |= (1 << (ONVIF_ALARM_PIR - 1));
		}
	#ifdef _SUPPORT_AUDIODECTION_
		if (pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
		{
			pRecvData->IsAlarmSupportBit[chn] |= (1 << (ONVIF_ALARM_SOUND_DETECTION - 1));
		}
	#endif
		pRecvData->IsAlarmSupportBit[chn] |= (1 << (ONVIF_ALARM_IMAGE_BLURRY - 1));
		pRecvData->IsAlarmSupportBit[chn] |= (1 << (ONVIF_ALARM_IMAGE_DARK - 1));
		pRecvData->IsAlarmSupportBit[chn] |= (1 << (ONVIF_ALARM_IMAGE_GLOBAL_SCENE - 1));
		pRecvData->IsAlarmSupportBit[chn] |= (1 << (ONVIF_ALARM_IMAGE_BRIGHT - 1));
		if (CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_DLFD))
		{
			pRecvData->IsAlarmSupportBit[chn] |= (1 << (ONVIF_ALARM_FD - 1));
		}
		if (CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_DLPD))
		{
			pRecvData->IsAlarmSupportBit[chn] |= (1 << (ONVIF_ALARM_PD - 1));
		}
		if (CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_LCD))
		{
			pRecvData->IsAlarmSupportBit[chn] |= (1 << (ONVIF_ALARM_PERIMETER_LINE - 1));
		}
		if (CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_PID))
		{
			pRecvData->IsAlarmSupportBit[chn] |= (1 << (ONVIF_ALARM_PERIMETER - 1));
		}
		if (CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_SOD))
		{
			pRecvData->IsAlarmSupportBit[chn] |= (1 << (ONVIF_ALARM_OSC - 1));
		}
		if (CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_CC))
		{
			pRecvData->IsAlarmSupportBit[chn] |= (1 << (ONVIF_ALARM_CC - 1));
		}
		if (CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_CD))
		{
			pRecvData->IsAlarmSupportBit[chn] |= (1 << (ONVIF_ALARM_CD - 1));
		}
		if (CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_QD))
		{
			pRecvData->IsAlarmSupportBit[chn] |= (1 << (ONVIF_ALARM_QD - 1));
		}
		if (CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_LPD))
		{
			pRecvData->IsAlarmSupportBit[chn] |= (1 << (ONVIF_ALARM_LPD - 1));
		}
		if (CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_OD))
		{
			pRecvData->IsAlarmSupportBit[chn] |= (1 << (ONVIF_ALARM_OD - 1));
		}
		if (CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_FR))
		{
			pRecvData->IsAlarmSupportBitExt[chn] |= (1 << (ONVIF_ALARM_AD - 31 - 1));
		}
		if (&pIpcJParmManage().getFuncSwitch()->SupportRSD)
		{
			pRecvData->IsAlarmSupportBit[0] |= (1 << (ONVIF_ALARM_RSD - 1));
		}

		if (CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_INTRUSION))
		{
			pRecvData->IsAlarmSupportBitExt[chn] |= (1 << (ONVIF_ALARM_INTRUSION - 31 - 1));
		}
		if (CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_REGIONENTRANCE))
		{
			pRecvData->IsAlarmSupportBitExt[chn] |= (1 << (ONVIF_ALARM_REGION_ENTRANCE - 31 - 1));
		}
		if (CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_REGIONEXITING))
		{
			pRecvData->IsAlarmSupportBitExt[chn] |= (1 << (ONVIF_ALARM_REGION_EXITING - 31 - 1));
		}
		
	}
//
	if(pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
	{
		pRecvData->MaximumNumberOfPresetTours = 4;
		pRecvData->PTZPresetTourOperation[0] = 0;
		pRecvData->PTZPresetTourOperation[1] = 1;
		pRecvData->PTZPresetTourOperationSize = 2;


		pRecvData->MaximumNumberOfPresets = 255;
		if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
		{
			pRecvData->HomeSupported = 1;
		}
		else
		{
			pRecvData->HomeSupported = 0; 
		}

	}
	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetMasksInfo(ONVIF_Mask_CFG_INFO_TYPE * pMasksInfo,int chno)
{
	ONVIF_Mask_CFG_INFO_TYPE * GetVideocover = pMasksInfo;

	IpcSysJsonPara::CoverParam_t (*pstCover)[MAX_COVER_NUM] = NULL;
	GetStructPtrArrayM(pstCover, IpcSysJsonPara::CoverParam_t, IpcSysJsonPara::TYPE_LIVE_COVER, MAX_COVER_NUM);
	RS_S32 masksnum = 0;
	Size_t tsize{704, 576};
	Size_t stCurSize;
	Rect_t stCoverTmp[MAX_COVER_NUM]={0};
	const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
	GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
	rs_memcpy_s(&stCurSize, sizeof(Size_t), &tsize, sizeof(Size_t));

	for(RS_S32 j = 0;j < GetMaxChnNum(); j++)
	{
		for(RS_S32 i = 0;i < MAX_COVER_NUM; i++)
		{
			GetVideocover->MaskNo = i;
			GetVideocover->Enabled = 1;
			GetVideocover->ColorX = 16;
			GetVideocover->ColorY = 128;
			GetVideocover->ColorZ = 128;

		#ifdef _SUPPORT_2D_PRIVACYZONE_CHANGE_
				if(pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable || pIpcJParmManage().getFuncSwitch()->SupportRSFocus)
				{
					Rect_t stCurRect = PrivacyZone::Instance()->GetCurCoverRect(j, i);
            		rs_memcpy_s(&pstCover[j][i].Rect, sizeof(pstCover[j][i].Rect),
                        &stCurRect, sizeof(stCurRect));
				}
		#endif
			GetVideocover->Enabled = pstCover[j][i].CoverEnable;

			if(pstCover[j][i].CoverSwitch)
			{
				GetVideocover->CoverSwitch = 1;
				GetVideocover->MaskNo = j * MAX_COVER_NUM + i;
				GetVideocover->ColorX = 16;
				GetVideocover->ColorY = 128;
				GetVideocover->ColorZ = 128;

				if(pstCamera[j].Mirror)
				{
					stCoverTmp[i].X = tsize.w - pstCover[j][i].Rect.X - pstCover[j][i].Rect.Width;
				}
				else
				{
					stCoverTmp[i].X = pstCover[j][i].Rect.X;
				}
				if(pstCamera[j].Flip)
				{
					stCoverTmp[i].Y = tsize.h - pstCover[j][i].Rect.Y - pstCover[j][i].Rect.Height;
				}
				else
				{
					stCoverTmp[i].Y = pstCover[j][i].Rect.Y;
				}
				stCoverTmp[i].Width = pstCover[j][i].Rect.Width;
				stCoverTmp[i].Height= pstCover[j][i].Rect.Height;

				if(pstCamera[j].Rotate == 1)
				{
					stCurSize.w = tsize.h;
					stCurSize.h = tsize.w;
					RS_S32 tmpX = stCoverTmp[i].X;
					RS_S32 tmpY =stCoverTmp[i].Y;
					RS_S32 tmpW = stCoverTmp[i].Width;
					RS_S32 tmpH = stCoverTmp[i].Height;
					stCoverTmp[i].X = (tsize.h-tmpH-tmpY);
					stCoverTmp[i].Y = tmpX;
					stCoverTmp[i].Width = tmpH;
					stCoverTmp[i].Height= tmpW;
				}
				else if(pstCamera[j].Rotate == 2)
				{
					stCoverTmp[i].X = tsize.w - stCoverTmp[i].X - stCoverTmp[i].Width;
					stCoverTmp[i].Y = tsize.h - stCoverTmp[i].Y - stCoverTmp[i].Height;
				}
				else if(pstCamera[j].Rotate == 3)
				{
					stCurSize.w = tsize.h;
					stCurSize.h = tsize.w;
					RS_S32 tmpX = stCoverTmp[i].X;
					RS_S32 tmpY = stCoverTmp[i].Y;
					RS_S32 tmpW = stCoverTmp[i].Width;
					RS_S32 tmpH = stCoverTmp[i].Height;
					stCoverTmp[i].X = tmpY;
					stCoverTmp[i].Y = (tsize.w - tmpX - tmpW);
					stCoverTmp[i].Width = tmpH;
					stCoverTmp[i].Height= tmpW;
				}
				stCoverTmp[i].X = stCoverTmp[i].X * tsize.w / stCurSize.w;
				stCoverTmp[i].Y = stCoverTmp[i].Y * tsize.h / stCurSize.h;
				stCoverTmp[i].Width = stCoverTmp[i].Width * tsize.w / stCurSize.w;
				stCoverTmp[i].Height= stCoverTmp[i].Height* tsize.h / stCurSize.h;
				
				GetVideocover->Polygon[0].x = stCoverTmp[i].X;
				GetVideocover->Polygon[0].y = stCoverTmp[i].Y;
				GetVideocover->Polygon[1].x = stCoverTmp[i].X + stCoverTmp[i].Width;
				GetVideocover->Polygon[1].y = stCoverTmp[i].Y;
				GetVideocover->Polygon[2].x = stCoverTmp[i].X + stCoverTmp[i].Width;
				GetVideocover->Polygon[2].y = stCoverTmp[i].Y + stCoverTmp[i].Height;			
				GetVideocover->Polygon[3].x = stCoverTmp[i].X;
				GetVideocover->Polygon[3].y = stCoverTmp[i].Y + stCoverTmp[i].Height;

				rs_sprintf_s(GetVideocover->MaskType, sizeof(GetVideocover->MaskType), "%s", "Color");
				masksnum++;
			}
			else
			{
				GetVideocover->CoverSwitch = 0;
				GetVideocover->MaskNo = j * MAX_COVER_NUM + i;
			}
			GetVideocover++;
		}
		
	}
	

	return masksnum;
}

RS_S32 OnvifParamAdpter::SetMasksInfo(ONVIF_Mask_CFG_INFO_TYPE * pMasksInfo,int ChnNum)
{
	DEBUG("");
	MainThread *pCMainthread = MainThread::Instance();

	ONVIF_Mask_CFG_INFO_TYPE * SetVideocover = pMasksInfo;
	IpcSysJsonPara::CoverParam_t coverParam[MAX_CHN_NUM][MAX_COVER_NUM], coverParam_bp[MAX_CHN_NUM][MAX_COVER_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_COVER, coverParam);
	rs_memcpy_s(coverParam_bp,sizeof(coverParam_bp),coverParam,sizeof(coverParam));

	Size_t tsize{704, 576};
	Size_t stCurSize;
	rs_memcpy_s(&stCurSize, sizeof(Size_t), &tsize, sizeof(Size_t));
	//const IpcSysJsonPara::CameraParam_t* pstCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
	const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
	GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

    unsigned char u8IndexBit = 0;
	for(RS_S32 i = 0; i < MAX_COVER_NUM; i++)
	{
		coverParam[ChnNum][i].CoverEnable = SetVideocover->Enabled;
		if(SetVideocover->MaskNo == ChnNum * MAX_COVER_NUM + i)
		{
			coverParam[ChnNum][i].CoverSwitch = SetVideocover->CoverSwitch;
			if(SetVideocover->CoverSwitch)
			{
				if(pstCamera->Mirror)
				{
					coverParam[ChnNum][i].Rect.X = tsize.w - SetVideocover->Polygon[0].x - ABS((SetVideocover->Polygon[2].x - SetVideocover->Polygon[0].x));
				}
				else
				{
					coverParam[ChnNum][i].Rect.X = SetVideocover->Polygon[0].x;
				}
				
				if(pstCamera->Flip)
				{
					coverParam[ChnNum][i].Rect.Y = tsize.h - SetVideocover->Polygon[0].y - ABS((SetVideocover->Polygon[2].y - SetVideocover->Polygon[0].y));
				}
				else
				{
					coverParam[ChnNum][i].Rect.Y = SetVideocover->Polygon[0].y;
				}
				
				coverParam[ChnNum][i].Rect.Width  = ABS((SetVideocover->Polygon[2].x - SetVideocover->Polygon[0].x));
				coverParam[ChnNum][i].Rect.Height = ABS((SetVideocover->Polygon[2].y - SetVideocover->Polygon[0].y));
				
				if(pstCamera->Rotate == 1)  
				{
					stCurSize.w = tsize.h;
					stCurSize.h = tsize.w;
					RS_S32 tmpX = coverParam[ChnNum][i].Rect.X;
					RS_S32 tmpY = coverParam[ChnNum][i].Rect.Y;
					RS_S32 tmpW = coverParam[ChnNum][i].Rect.Width;
					RS_S32 tmpH = coverParam[ChnNum][i].Rect.Height;
					coverParam[ChnNum][i].Rect.X 	 = tmpY;
					coverParam[ChnNum][i].Rect.Y 	 = (tsize.w - tmpX - tmpW);
					coverParam[ChnNum][i].Rect.Width  = tmpH;
					coverParam[ChnNum][i].Rect.Height = tmpW;
				}
				else if(pstCamera->Rotate == 2) 
				{
					coverParam[ChnNum][i].Rect.X = tsize.w - coverParam[ChnNum][i].Rect.X - coverParam[ChnNum][i].Rect.Width;
					coverParam[ChnNum][i].Rect.Y = tsize.h - coverParam[ChnNum][i].Rect.Y - coverParam[ChnNum][i].Rect.Height;
				}
				else if(pstCamera->Rotate == 3) 
				{
					stCurSize.w = tsize.h;
					stCurSize.h = tsize.w;
					RS_S32 tmpX = coverParam[ChnNum][i].Rect.X;
					RS_S32 tmpY = coverParam[ChnNum][i].Rect.Y;
					RS_S32 tmpW = coverParam[ChnNum][i].Rect.Width;
					RS_S32 tmpH = coverParam[ChnNum][i].Rect.Height;
					coverParam[ChnNum][i].Rect.X 	 = (tsize.h - tmpH - tmpY);
					coverParam[ChnNum][i].Rect.Y 	 = tmpX;
					coverParam[ChnNum][i].Rect.Width  = tmpH;
					coverParam[ChnNum][i].Rect.Height = tmpW;
				}

				coverParam[ChnNum][i].Rect.X 	 = coverParam[ChnNum][i].Rect.X * tsize.w / stCurSize.w;
				coverParam[ChnNum][i].Rect.Y 	 = coverParam[ChnNum][i].Rect.Y * tsize.h / stCurSize.h;
				coverParam[ChnNum][i].Rect.Width  = coverParam[ChnNum][i].Rect.Width * tsize.w / stCurSize.w;
				coverParam[ChnNum][i].Rect.Height = coverParam[ChnNum][i].Rect.Height * tsize.h / stCurSize.h;

				if(coverParam[ChnNum][i].CoverSwitch && ((coverParam[ChnNum][i].Rect.Width == 0)||(coverParam[ChnNum][i].Rect.Height == 0)))
				{
					DEBUG("video cover data error!");
					return RS_FAILURE;
				}

                bool isChange =false;
#ifdef _SUPPORT_2D_PRIVACYZONE_CHANGE_
                if (pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable || pIpcJParmManage().getFuncSwitch()->SupportRSFocus)
                {
                    Rect_t stCurRect = PrivacyZone::Instance()->GetCurCoverRect(ChnNum, i);
                    if (memcmp(&stCurRect, &coverParam[ChnNum][i].Rect, sizeof(stCurRect)))
                    {
                        isChange = true;
                    }
                    else
                    {
                        rs_memcpy_s(&coverParam[ChnNum][i].Rect, sizeof(coverParam[ChnNum][i].Rect),
                                    &coverParam_bp[ChnNum][i].Rect, sizeof(coverParam[ChnNum][i].Rect));
                    }
                }
#endif

                if(pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
				{
					DomePosRadInfo_T stPosInfo;
					CIntfDomeManage::Instance()->TakeDomePosRadInfo(stPosInfo);
					coverParam[ChnNum][i].BallPosh = stPosInfo.posRadh;
					coverParam[ChnNum][i].BallPosv = stPosInfo.posRadv;
					coverParam[ChnNum][i].BallZoom = stPosInfo.zoomValue;
					coverParam[ChnNum][i].CurrentRect.X = coverParam[ChnNum][i].Rect.X;
					coverParam[ChnNum][i].CurrentRect.Y = coverParam[ChnNum][i].Rect.Y;
					coverParam[ChnNum][i].CurrentRect.Width = coverParam[ChnNum][i].Rect.Width;
					coverParam[ChnNum][i].CurrentRect.Height = coverParam[ChnNum][i].Rect.Height;
					if(coverParam[ChnNum][i].CoverSwitch)
					{
						CIntfDomeManage::Instance()->PTZ_NOMCU_SavePrivacyZonePara(i, 	coverParam[ChnNum][i].Rect.X,
																						coverParam[ChnNum][i].Rect.Y,
																						coverParam[ChnNum][i].Rect.Width,
																						coverParam[ChnNum][i].Rect.Height);
					}
					if(0 == i)
					{
						printf("\033[1;32m CurrentRect X=%d Y=%d Width=%d Height=%d\033[0m\n", coverParam[ChnNum][i].CurrentRect.X, coverParam[ChnNum][i].CurrentRect.Y, coverParam[ChnNum][i].CurrentRect.Width, coverParam[ChnNum][i].CurrentRect.Height);
					}
				}

				#ifdef _SUPPORT_2D_PRIVACYZONE_CHANGE_
				else
				{
					if((pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable || pIpcJParmManage().getFuncSwitch()->SupportRSFocus) && isChange)
					{
						coverParam[ChnNum][i].BallZoom = PrivacyZone::Instance()->GetCurZoomValue(ChnNum);
                        SET_BIT(&u8IndexBit, i);
						PrivacyZone::Instance()->SavePrivacyZoneParam(ChnNum, u8IndexBit);

					}
				}
				#endif

				DEBUG(" switch:%d  (%d, %d) w=%d, h=%d", coverParam[ChnNum][i].CoverSwitch,\
															coverParam[ChnNum][i].Rect.X , \
															coverParam[ChnNum][i].Rect.Y, \
															coverParam[ChnNum][i].Rect.Width, \
															coverParam[ChnNum][i].Rect.Height);
			}
		}
	}
#if defined(__PLATFORM_NT9852X__) //chao guang jiao:98529
	if(pIpcJParmManage().getFuncSwitch()->CGJFlag)
	{
		bool isopen = false;
		for(RS_S32 i = 0; i < 4; i++)
		{
			if(coverParam[ChnNum][i].CoverEnable && !coverParam_bp[ChnNum][i].CoverEnable)
				isopen = true;

		}
		pCMainthread->DillwithCGJCOVER(isopen);
	}
#endif
	if(memcmp(coverParam, coverParam_bp, sizeof(coverParam_bp)))
	{
		unsigned int u32ChnParamBit = 0;
		SET_BIT_UNINT(&u32ChnParamBit, ChnNum);
		SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_COVER, coverParam, u32ChnParamBit, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_LIVE_COVER, coverParam_bp, coverParam, u32ChnParamBit);
	}

	return RS_SUCCESS;
}

#if 0
RS_S32 OnvifParamAdpter::StartMulticast(ONVIF_MULTICAST_STREAM_TYPE * pstStreamType)
{
	//const IpcSysJsonPara::MulticastParam_t *pstMulticastParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MulticastParam_t>(IpcSysJsonPara::TYPE_NETWORK_MULTICAST);
	const IpcSysJsonPara::MulticastParam_t* pstMulticastParam = NULL;
	GetStructPtrM(pstMulticastParam, IpcSysJsonPara::MulticastParam_t, IpcSysJsonPara::TYPE_NETWORK_MULTICAST);

	RtspOnvifMulticastParm stParamInfo;
	rs_memset_s(&stParamInfo, sizeof(RtspOnvifMulticastParm), 0, sizeof(RtspOnvifMulticastParm));

	stParamInfo.profile = pstStreamType->channel;
	stParamInfo.set_audio = pstStreamType->set_audio;
	stParamInfo.set_video = pstStreamType->set_video;
	if(stParamInfo.profile == 0)
	{
		rs_snprintf_s(stParamInfo.video_multicast_addr, 16, 16-1, "%s", pstMulticastParam->MainMulticastAddr);
		stParamInfo.video_multicast_port = pstMulticastParam->MainMulticastPort;
	}
	else if(stParamInfo.profile == 1)
	{
		rs_snprintf_s(stParamInfo.video_multicast_addr, 16, 16-1, "%s", pstMulticastParam->SubMulticastAddr);
		stParamInfo.video_multicast_port = pstMulticastParam->SubMulticastPort;
	}
	else if(stParamInfo.profile == 2)
	{
		rs_snprintf_s(stParamInfo.video_multicast_addr, 16, 16-1, "%s", pstMulticastParam->MobileMulticastAddr);
		stParamInfo.video_multicast_port = pstMulticastParam->MobileMulticastPort;
	}
	else
	{
		rs_snprintf_s(stParamInfo.video_multicast_addr, 16, 16-1, "%s", pstMulticastParam->MainMulticastAddr);
		stParamInfo.video_multicast_port = pstMulticastParam->MainMulticastPort;
	}

	rs_snprintf_s(stParamInfo.audio_multicast_addr, 16, 16-1, "%s", pstMulticastParam->AudioMulticastAddr);
	stParamInfo.audio_multicast_port = pstMulticastParam->AudioMulticastPort;

    DEBUG(">>>>>>> profile<%d> --> %s:%d", stParamInfo.profile, stParamInfo.audio_multicast_addr, stParamInfo.audio_multicast_port);

	RTSP_Onvif_Startmulticst(&stParamInfo);

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::StopMulticast(unsigned char profile)
{
	RTSP_Onvif_Stopmulticst(profile);

	return RS_SUCCESS;
}
#endif
RS_S32 OnvifParamAdpter::GetAudioOutputInfo(ONVIF_AUDIO_OUTPUT_TYPE * pAudioInfo)
{
	//const IpcSysJsonPara::VolumeParam_t *pstVolumeParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::VolumeParam_t>(IpcSysJsonPara::TYPE_RECORD_VOLUME);
	const IpcSysJsonPara::VolumeParam_t* pstVolumeParam = NULL;
	GetStructPtrM(pstVolumeParam, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
	pAudioInfo->outputlevel = pstVolumeParam->LineOutVolume;

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::SetAudioOutputInfo(ONVIF_AUDIO_OUTPUT_TYPE * pAudioInfo)
{
    MainThread *pCMainthread = MainThread::Instance();

	IpcSysJsonPara::VolumeParam_t stVolumeParam, stVolumeParamBp;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);
	rs_memcpy_s(&stVolumeParamBp, sizeof(IpcSysJsonPara::VolumeParam_t), &stVolumeParam, sizeof(IpcSysJsonPara::VolumeParam_t));

	stVolumeParam.LineOutVolume = pAudioInfo->outputlevel;

	if(0 != memcmp(&stVolumeParamBp, &stVolumeParam, sizeof(IpcSysJsonPara::VolumeParam_t)))
	{
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, true);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_VOLUME, &stVolumeParamBp, &stVolumeParam);
	}

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetAudioOutputOptionInfo(ONVIF_AUDIO_OUTPUT_OPTIONS_TYPE * pAudioInfo)
{
	pAudioInfo->outputlevelMin = 0;
	pAudioInfo->outputlevelMax = 10;

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetMetadata(ONVIF_METADATA_INFO_TYPE *pMetadata)
{
	//const IpcSysJsonPara::MulticastParam_t *pstMulticastParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MulticastParam_t>(IpcSysJsonPara::TYPE_NETWORK_MULTICAST);
	const IpcSysJsonPara::MulticastParam_t* pstMulticastParam = NULL;
	GetStructPtrM(pstMulticastParam, IpcSysJsonPara::MulticastParam_t, IpcSysJsonPara::TYPE_NETWORK_MULTICAST);
	rs_snprintf_s(pMetadata->multicast_addr, 32, 32-1, "%s", pstMulticastParam->MetadataMulticastAddr);
	pMetadata->multicast_port= pstMulticastParam->MetadataMulticastPort;

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::SetMetadata(ONVIF_METADATA_INFO_TYPE *pMetadata)
{
    MainThread *pCMainthread = MainThread::Instance();

	IpcSysJsonPara::MulticastParam_t stMulticastParam, stMulticastParamBp;	
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MULTICAST, stMulticastParam);
	rs_memcpy_s(&stMulticastParamBp, sizeof(IpcSysJsonPara::MulticastParam_t), &stMulticastParam, sizeof(IpcSysJsonPara::MulticastParam_t));

	rs_snprintf_s(stMulticastParam.MetadataMulticastAddr, 32, 32-1, "%s", pMetadata->multicast_addr);
	stMulticastParam.MetadataMulticastPort = pMetadata->multicast_port;

	if(0 != memcmp(&stMulticastParamBp, &stMulticastParam, sizeof(IpcSysJsonPara::MulticastParam_t)))
	{
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MULTICAST, stMulticastParam, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_MULTICAST, &stMulticastParamBp, &stMulticastParam);
	}

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetFWUpgradeinfo(ONVIF_TYPE_INFO_E *pvData,ONVIF_START_FIRMWARE_UPGRADE_TYPE *pMetadata)
{
	HttpUpgrade *pHttpUpgrade = &HttpUpgrade::instance();
	char token[256] = {0};
	char uri_buff[256] = {0};
	OnvifParamAdpter::Instance()->Tokengeneration(token);
	rs_sprintf_s(uri_buff, sizeof(uri_buff), "http://%s:%d/API/Maintenance/OnvifUpgrade/Upgrade",pvData->hostIP,pvData->hostPort);
	rs_snprintf_s(pMetadata->UploadUri, sizeof(pMetadata->UploadUri), strlen(uri_buff)+strlen(token)+18, \
					"%s?x-upgrade-token=%s", uri_buff,token);

	
	pMetadata->UploadDelay = 60;
	pMetadata->ExpectedDownTime = 60;
	
	DEBUG("LEAVE______^^^^^^~,pMetadata->UploadUri = %s, pvData.hostIP = %s\n",pMetadata->UploadUri,pvData->hostIP);
	
	return RS_SUCCESS;  
}

RS_VOID OnvifParamAdpter::Tokengeneration(char* ptrtoken)
{
	DEBUG("\033[1;31;40m OK~~~ \033[0m");
	HttpUpgrade *pHttpUpgrade = &HttpUpgrade::instance();
	
	
	if(pHttpUpgrade->isTokenValid())
	{
		char *tmpToken = pHttpUpgrade->getToken();
		rs_memcpy_s(ptrtoken, strlen(tmpToken), tmpToken, strlen(tmpToken));
		DEBUG("token exit\n");
	}
	else
	{
		unsigned char tbuf[16] = {0};		
		string Transfer;
		//string fileName;
		size_t fileSize;
		
		if (RAND_bytes(tbuf, 16) == 1)
		{
			DEBUG("token generation success!\n");
			boost::container::vector<unsigned char> token;
			token.insert(token.end(), tbuf, tbuf + sizeof(tbuf));
			Transfer = web::base64::byte_to_hexstr(token);	
			pHttpUpgrade->setToken(Transfer.c_str(), (int)Transfer.size());
			pHttpUpgrade->setTokenValid(true);
			pHttpUpgrade->setUpgradeParam(fileSize, NULL, 0);
			//pHttpUpgrade->setUpgrpackName(fileName.c_str());
			pHttpUpgrade->m_desTokenTid = TimerPool::singleShot(60*1000, std::bind(&HttpUpgrade::destroyTokenCb, pHttpUpgrade)); 
			rs_memcpy_s(ptrtoken, strlen(Transfer.c_str()), Transfer.c_str(), strlen(Transfer.c_str()));
		}
		else
		{
			
			DEBUG("token generation failed!\n");
			return;
		}
		
		return ;
	}
	
}

RS_S32 OnvifParamAdpter::GetPresetPointInfo(ONVIF_PRESET_INFO_TYPE *PresetInfo)
{
	if (pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
	{
		int search_i = 0;
		PRESET_ITEM_TYPE SortedOnvifPreset[256] = {0};
		//const IpcSysJsonPara::PTZ_INFO_S *pHkPtzParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PTZ_INFO_S>(IpcSysJsonPara::TYPE_HK_PTZ_INFO);
		const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
		GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
		for (search_i = 0; search_i < 255; search_i++)
		{
			if(strlen(pHkPtzParam->preset_point[search_i].token) == 0)
			{
				continue;
			}
		
			char token_num[64] = {0};
			rs_sprintf_s(token_num, sizeof(token_num), "%d", (search_i + 1));
			rs_strcpy_s(SortedOnvifPreset[search_i].token, sizeof(SortedOnvifPreset[search_i].token), token_num);
			if (strlen(pHkPtzParam->preset_point[search_i].name) != 0)
			{
				rs_memcpy_s(SortedOnvifPreset[search_i].name, sizeof(SortedOnvifPreset[search_i].name), pHkPtzParam->preset_point[search_i].name, sizeof(SortedOnvifPreset[search_i].name));
			}
			else 
			{
				rs_sprintf_s(SortedOnvifPreset[search_i].name, sizeof(SortedOnvifPreset[search_i].name), "point %s", token_num);
			}
			
			SortedOnvifPreset[search_i].speed.pantilt_x = 0;
			SortedOnvifPreset[search_i].speed.pantilt_y = 0;
			SortedOnvifPreset[search_i].speed.zoom_x = 0;

			PresetInfo->presets.push_back(SortedOnvifPreset[search_i]);
		}
	}
	return 0;
}

RS_S32 OnvifParamAdpter::SetPresetPointInfo(PRESET_ITEM_TYPE *PresetInfo)
{
	int PresetNum = 0;
	if (pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
	{
		const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
		GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
		int search_i = 0;

		if(PresetInfo->name[LEN_32-1] != 0)
		{
			DEBUG(" name length error!!!!!");
			return -1;
		}
		if( 0 != strlen(PresetInfo->token) )
		{
			PresetNum=atoi(PresetInfo->token);
			if(PresetNum > 0 && PresetNum < 256)
			{
				RunPtzCmd(0,ONVIF_PTZ_PERSET_POINT, PresetNum, 0, 0, 0, (RS_VOID *)PresetInfo);
			}
		}
		else 
		{
			for(search_i = 0; search_i<255; search_i++)
			{
				if(pHkPtzParam->preset_point[search_i].PresetBusy == 0)
				{
					break;
				}
			}
			
			PresetNum = search_i + 1;
			rs_sprintf_s(PresetInfo->token, sizeof(PresetInfo->token), "%d", PresetNum);
			RunPtzCmd(0,ONVIF_PTZ_PERSET_POINT, PresetNum, 0, 0, 0, (RS_VOID *)PresetInfo);
		}

	}
	return PresetNum;
}



RS_S32 OnvifParamAdpter::GotoPresetPoint(PRESET_ITEM_TYPE *PresetInfo)
{
	if (pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
	{
		//const IpcSysJsonPara::PTZ_INFO_S *pHkPtzParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PTZ_INFO_S>(IpcSysJsonPara::TYPE_HK_PTZ_INFO);
		const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
		GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
		int PresetNum = 0;
		if( 0 != strlen(PresetInfo->token) )
		{
			PresetNum=atoi(PresetInfo->token);
			if(PresetNum > 0 && PresetNum < 256)
			{
				if(pHkPtzParam->preset_point[PresetNum-1].PresetBusy == 1)
				{
					RunPtzCmd(0,ONVIF_PTZ_GOTO_POINT, PresetNum, 0, 0, 0);
				}
				return RS_SUCCESS;
			}
		}
	}
	return -1;
}

RS_S32 OnvifParamAdpter::DelPresetPoint(char *PresetToken)
{
	if (pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
	{
		//const IpcSysJsonPara::PTZ_INFO_S *pHkPtzParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PTZ_INFO_S>(IpcSysJsonPara::TYPE_HK_PTZ_INFO);
		const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
		GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
		int PresetNum = 0;
		if( 0 != strlen(PresetToken) )
		{
			PresetNum=atoi(PresetToken);
			if(PresetNum > 0 && PresetNum < 256)
			{
				if(pHkPtzParam->preset_point[PresetNum-1].PresetBusy == 1)
				{
					RunPtzCmd(0,ONVIF_PTZ_CLEAR_POINT, PresetNum, 0, 0, 0);
				}
			}
		}
	}
	return RS_SUCCESS;
}

RS_VOID OnvifParamAdpter::GetPTZStatusInfo(ONVIF_PTZ_SPEED_TYPE *pvRecvData)
{
	DomePosRadInfo_T stPosInfo;
	CIntfDomeManage::Instance()->TakeDomePosRadInfo(stPosInfo);
	
	int posAngleH = (int)(stPosInfo.posRadh * 180/3.14);
	int posAngleV = (int)(stPosInfo.posRadv * 180/3.14);
	int factor    = stPosInfo.zoomFactor;
	
	
	int DisplayFactor = 0;
	CIntfDomeManage::Instance()->GetDisplayFactor(DisplayFactor);

	
	float posAngleH_x = (float)(RangeMap(posAngleH, 0, 360, -1000, 1000)) / 1000;
	float posAngleH_y = (float)(RangeMap(posAngleV, -10, 90, -1000, 1000)) / 1000;
	float factor_x = (float)(RangeMap(factor, 1, DisplayFactor, 0, 1000)) / 1000;

	pvRecvData->pantilt_x = posAngleH_x;
	pvRecvData->pantilt_y = posAngleH_y;
	pvRecvData->zoom_x = factor_x;

	return ;
}

RS_VOID OnvifParamAdpter::SetSynchronizationPoint(ONVIF_RTSP_URL_INFO_TYPE *pRtspUrlinfo)
{
	int chn_no = pRtspUrlinfo->chno;
	int type = pRtspUrlinfo->streamtype;

	DEBUG("\033[1;31;40m<%s>(%d)====  chn_no: %d, type:%d ==== \033[0m\n", __func__, __LINE__,chn_no,type);

	//return  NULL;
}

static RS_VOID F_RecordString_EventList(time_t t, const std::string& state, ONVIF_EVENT_RESULTS_INFO *pEveSearchrResults, const std::string& PropertyOperation, ONVIF_RECORD_SEARCH_INFO *pRecSearch)
{
	DEBUG("getting time[%d] ", t);
	struct tm tm{};
	gmtime_r(&t, &tm);
	string chn;
	bool f_video = true, f_audio = true, f_meta = true;
	std::string timebuf = boost::str(boost::format("<tt:Message UtcTime=\"%04d-%02d-%02dT%02d:%02d:%02dZ\" PropertyOperation=\"%s\">")% (tm.tm_year+1900)% (tm.tm_mon+1)% tm.tm_mday
	% tm.tm_hour% tm.tm_min% tm.tm_sec %PropertyOperation);
	ONVIF_EVENT_SEARCH_INFO oesi{};

	if(pEveSearchrResults->oesi.size() >= pRecSearch->maxmatches || pEveSearchrResults->oesi.size() >= pRecSearch->maxresult || pEveSearchrResults->oesi.size() >= 500)
		return;
		
	oesi.event_time = t;
	oesi.event = timebuf;	
	oesi.topic = "tns1:RecordingHistory/Recording/State";
	//oesi.recording_token = "RecordingToken";
	oesi.recording_token = pRecSearch->profile_token;
	oesi.track_token = "VIDEO001";
	if(pRecSearch->profile_token.length() != 0)
	{
		chn= pRecSearch->profile_token.substr(pRecSearch->profile_token.length()-1,1);
	}
	oesi.event += boost::str(boost::format("<tt:Source><tt:SimpleItem Name=\"RecordingToken\" Value=\"%s\"/></tt:Source><tt:Data><tt:SimpleItem Name=\"IsRecording\" Value=\"%s\"/></tt:Data></tt:Message>")% pRecSearch->profile_token % state);
	oesi.startStateEvent = pRecSearch->include_start_state;
	pEveSearchrResults->oesi.emplace_back(oesi);
	
	oesi.topic = "tns1:RecordingHistory/Track/State";

	if(pEveSearchrResults->oesi.size() >= pRecSearch->maxmatches || pEveSearchrResults->oesi.size() >= pRecSearch->maxresult || pEveSearchrResults->oesi.size() >= 500)
		return;
	if(pRecSearch->filter.empty() || pRecSearch->filter.find("Video") != std::string::npos)
	{
		oesi.track_token = "VideoTrackToken_" + chn;
		oesi.event = timebuf;	
		oesi.event += boost::str(boost::format("<tt:Source><tt:SimpleItem Name=\"RecordingToken\" Value=\"%s\"/><tt:SimpleItem Name=\"Track\" Value=\"%s\"/></tt:Source><tt:Data><tt:SimpleItem Name=\"IsDataPresent\" Value=\"%s\"/></tt:Data></tt:Message>")% pRecSearch->profile_token % oesi.track_token % state);
		pEveSearchrResults->oesi.emplace_back(oesi);
	}
	
	if(pEveSearchrResults->oesi.size() >= pRecSearch->maxmatches || pEveSearchrResults->oesi.size() >= pRecSearch->maxresult || pEveSearchrResults->oesi.size() >= 500)
		return;
	if(pRecSearch->filter.empty() || pRecSearch->filter.find("Metadata") != std::string::npos)
	{
		oesi.track_token = "MetaTrackToken_" + chn;
		oesi.event = timebuf;	
		oesi.event += boost::str(boost::format("<tt:Source><tt:SimpleItem Name=\"RecordingToken\" Value=\"%s\"/><tt:SimpleItem Name=\"Track\" Value=\"%s\"/></tt:Source><tt:Data><tt:SimpleItem Name=\"IsDataPresent\" Value=\"%s\"/></tt:Data></tt:Message>")% pRecSearch->profile_token % oesi.track_token % state);
		pEveSearchrResults->oesi.emplace_back(oesi);
	}
	
	if(pEveSearchrResults->oesi.size() >= pRecSearch->maxmatches || pEveSearchrResults->oesi.size() >= pRecSearch->maxresult || pEveSearchrResults->oesi.size() >= 500)
		return;
	if(pRecSearch->filter.empty() || pRecSearch->filter.find("Audio") != std::string::npos)
	{
		oesi.track_token = "AudioTrackToken_" + chn;
		oesi.event = timebuf;	
		oesi.event += boost::str(boost::format("<tt:Source><tt:SimpleItem Name=\"RecordingToken\" Value=\"%s\"/><tt:SimpleItem Name=\"Track\" Value=\"%s\"/></tt:Source><tt:Data><tt:SimpleItem Name=\"IsDataPresent\" Value=\"%s\"/></tt:Data></tt:Message>")% pRecSearch->profile_token % oesi.track_token % state);
		pEveSearchrResults->oesi.emplace_back(oesi);	
	}	
}


static RS_VOID B_RecordString_EventList(time_t t, const std::string& state, ONVIF_EVENT_RESULTS_INFO *pEveSearchrResults, const std::string& PropertyOperation, ONVIF_RECORD_SEARCH_INFO *pRecSearch, int& include_start_state_size, bool include_start_state = false)
{
	DEBUG("getting time[%d] ", t);
	struct tm tm{};
	gmtime_r(&t, &tm);
	bool f_video = true, f_audio = true, f_meta = true;
	string chn;
	std::string timebuf = boost::str(boost::format("<tt:Message UtcTime=\"%04d-%02d-%02dT%02d:%02d:%02dZ\" PropertyOperation=\"%s\">")% (tm.tm_year+1900)% (tm.tm_mon+1)% tm.tm_mday
	% tm.tm_hour% tm.tm_min% tm.tm_sec %PropertyOperation);
	std::vector<ONVIF_EVENT_SEARCH_INFO	> poesi;
	
	ONVIF_EVENT_SEARCH_INFO oesi{};

	oesi.event_time = t;
	oesi.event = timebuf;	
	oesi.topic = "tns1:RecordingHistory/Recording/State";
	oesi.recording_token = pRecSearch->profile_token;
	oesi.track_token = "VIDEO001";
	if(pRecSearch->profile_token.length() != 0)
	{
		chn= pRecSearch->profile_token.substr(pRecSearch->profile_token.length()-1,1);
	}
	oesi.event += boost::str(boost::format("<tt:Source><tt:SimpleItem Name=\"RecordingToken\" Value=\"%s\"/></tt:Source><tt:Data><tt:SimpleItem Name=\"IsRecording\" Value=\"%s\"/></tt:Data></tt:Message>")%pRecSearch->profile_token % state);
	oesi.startStateEvent = include_start_state;
	poesi.emplace_back(oesi);

	oesi.topic = "tns1:RecordingHistory/Track/State";
	if(pEveSearchrResults->oesi.size() >= pRecSearch->maxmatches || pEveSearchrResults->oesi.size() >= pRecSearch->maxresult || pEveSearchrResults->oesi.size() >= 500)
		return;
	if(pRecSearch->filter.empty() || pRecSearch->filter.find("Video") != std::string::npos)
	{
		oesi.track_token = "VideoTrackToken_" + chn;
		oesi.event = timebuf;	
		oesi.event += boost::str(boost::format("<tt:Source><tt:SimpleItem Name=\"RecordingToken\" Value=\"%s\"/><tt:SimpleItem Name=\"Track\" Value=\"%s\"/></tt:Source><tt:Data><tt:SimpleItem Name=\"IsDataPresent\" Value=\"%s\"/></tt:Data></tt:Message>")% pRecSearch->profile_token % oesi.track_token % state);
		poesi.emplace_back(oesi);
	}

	if(pEveSearchrResults->oesi.size() >= pRecSearch->maxmatches || pEveSearchrResults->oesi.size() >= pRecSearch->maxresult || pEveSearchrResults->oesi.size() >= 500)
		return;
	if(pRecSearch->filter.empty() || pRecSearch->filter.find("Metadata") != std::string::npos)
	{
		oesi.track_token = "MetaTrackToken_" + chn;
		oesi.event = timebuf;	
		oesi.event += boost::str(boost::format("<tt:Source><tt:SimpleItem Name=\"RecordingToken\" Value=\"%s\"/><tt:SimpleItem Name=\"Track\" Value=\"%s\"/></tt:Source><tt:Data><tt:SimpleItem Name=\"IsDataPresent\" Value=\"%s\"/></tt:Data></tt:Message>")% pRecSearch->profile_token % oesi.track_token % state);
		poesi.emplace_back(oesi);
		
	}
	
	if(pEveSearchrResults->oesi.size() >= pRecSearch->maxmatches || pEveSearchrResults->oesi.size() >= pRecSearch->maxresult || pEveSearchrResults->oesi.size() >= 500)
		return;
	if(pRecSearch->filter.empty() || pRecSearch->filter.find("Audio") != std::string::npos)
	{
		oesi.track_token = "AudioTrackToken_" + chn;
		oesi.event = timebuf;	
		oesi.event += boost::str(boost::format("<tt:Source><tt:SimpleItem Name=\"RecordingToken\" Value=\"%s\"/><tt:SimpleItem Name=\"Track\" Value=\"%s\"/></tt:Source><tt:Data><tt:SimpleItem Name=\"IsDataPresent\" Value=\"%s\"/></tt:Data></tt:Message>")% pRecSearch->profile_token % oesi.track_token % state);
		poesi.emplace_back(oesi);	
	}	

	pEveSearchrResults->oesi.insert(pEveSearchrResults->oesi.begin() + include_start_state_size, poesi.begin(), poesi.end());	
	include_start_state_size += pRecSearch->include_start_state ? poesi.size() : 0;
}

static RS_VOID GetRecordingSearch(ONVIF_RECORD_SEARCH_INFO *pRecSearch,ONVIF_RECORD_RESULTS_INFO *pRecSearchrResults)
{
	time_t utc = 0, rtc = 0;
	int dif = 0;
	struct tm tm = {};
	time(&rtc);
	gmtime_r(&rtc, &tm);
	utc = mktime(&tm);
	dif = (-1)*(rtc - utc);
	
	const IpcSysJsonPara::RecGeneralParam_t* pstRecordParam = NULL;
	GetStructPtrM(pstRecordParam, IpcSysJsonPara::RecGeneralParam_t, IpcSysJsonPara::TYPE_RECORD_GENERAL);
	
	RS_S8 chn = 0,SearchNum = 0;
	if(pRecSearch->profile_token == "RecordingToken_1")
		chn = 1;
	else if(pRecSearch->profile_token == "RecordingToken_2")
		chn = 2;
	else if(pRecSearch->profile_token == "RecordingToken_3")
		chn = 3;
	else if(pRecSearch->profile_token == "RecordingToken_4")
		chn = 4;
	
	if(chn == 0)
		SearchNum = 4;
	else
		SearchNum = 1;

	ONVIF_RECORD_INFO ori[SearchNum];

	record_time_t stStart;
	record_time_t stEnd;
	//rec_output_event_t out = {0};
	//int outfsmFd = 0;
	rfs_get_start_end_time(&stStart, &stEnd);
		 
	DEBUG("ttttttttttttttt stStart.datetime =%llu, stEnd.datetime=%llu\n", stStart.datetime, stEnd.datetime);

	struct tm stStartTime = {0};
	struct tm stEndTime = {0};

	stStartTime.tm_year   = stStart.year + 2000 - 1900;
	stStartTime.tm_mon    = stStart.month - 1;
	stStartTime.tm_mday   = stStart.day;
	stStartTime.tm_hour   = stStart.hour;
	stStartTime.tm_min    = stStart.minute;
	stStartTime.tm_sec    = stStart.second;

	stEndTime.tm_year   = stEnd.year + 2000 - 1900;
	stEndTime.tm_mon    = stEnd.month - 1;
	stEndTime.tm_mday   = stEnd.day;
	stEndTime.tm_hour   = stEnd.hour;
	stEndTime.tm_min    = stEnd.minute;
	stEndTime.tm_sec    = stEnd.second;
	DEBUG("starttime=[%d-%d-%d %d:%d:%d], endtime=[%d-%d-%d %d:%d:%d]", 
				stStartTime.tm_year, stStartTime.tm_mon, stStartTime.tm_mday, stStartTime.tm_hour, stStartTime.tm_min, stStartTime.tm_sec,
				 stEndTime.tm_year, stEndTime.tm_mon, stEndTime.tm_mday, stEndTime.tm_hour, stEndTime.tm_min, stEndTime.tm_sec);
	//ori.data_from= timegm(&stStartTime) + dif;
	//ori.data_to= timegm(&stEndTime)+ dif;

	if(pRecSearch->maxresult != 0)
		SearchNum = SearchNum > pRecSearch->maxresult ? pRecSearch->maxresult : SearchNum;
			 
	for(int i = 0; i < SearchNum; i++)
	{
		if(SearchNum == 4 || pRecSearch->profile_token.length()==0)
			chn = i+1;
			
		ori[i].recording_token = "RecordingToken_" +std::to_string(chn);
		ori[i].source_id = "SourceId_" +std::to_string(chn);
		ori[i].name = "IpCamera_" +std::to_string(chn);

		ori[i].track_token[0] = "VideoTrackToken_" +std::to_string(chn);
		ori[i].track_token[1] = "MetaTrackToken_" +std::to_string(chn);
		ori[i].track_token[2] = "AudioTrackToken_" +std::to_string(chn);
		ori[i].track_description[0] = "VideoTrackToken description";
		ori[i].track_description[1] = "MetaTrackToken description";
		ori[i].track_description[2] = "AudioTrackToken description";
		ori[i].track_size = 3;
		ori[i].loaction = "unknow";
		ori[i].description = "RecordSearchdDescription";
		ori[i].address = "http://www.onvif.org/ver10/schema/Profile";
		ori[i].content = "RecordContent";
		ori[i].status = pstRecordParam[chn - 1].ChnSwitch == SWITCH_ON ? 1:2;

		ori[i].data_from= timegm(&stStartTime) + dif;
		ori[i].data_to= timegm(&stEndTime)+ dif;

		for(int j=0;j<3;j++)
		{
			ori[i].track_from[j]=timegm(&stStartTime) + dif;
			ori[i].track_to[j]=timegm(&stEndTime)+ dif;
		}
		pRecSearchrResults->ori.emplace_back(std::move(ori[i]));
	}
	
	pRecSearchrResults->SearchState = 2; //"Compeleted"
}

 
static RS_U64 dateTimetoU64(const DateTime_t &stRsTime)
{
	//RS_U64 s32Time = 0;
	struct tm tmTime = {0};
	struct timeval tvTime = {0, 0};
	
	tmTime.tm_year = stRsTime.year - 1900;	 
	tmTime.tm_mon  = stRsTime.month - 1;	 
	tmTime.tm_mday = stRsTime.day;
	tmTime.tm_hour = stRsTime.hour;
	tmTime.tm_min  = stRsTime.minute;
	tmTime.tm_sec  = stRsTime.second;

	tvTime.tv_sec = mktime(&tmTime);

	return tvTime.tv_sec;
}

static RS_S32 GetRecordEventSearch(ONVIF_RECORD_SEARCH_INFO *pRecSearch, ONVIF_EVENT_RESULTS_INFO *pEveSearchrResults )
{	
	time_t utc = 0, rtc = 0;
	int dif = 0;
	struct tm tm = {};

	time(&rtc);
	gmtime_r(&rtc, &tm);
	utc = mktime(&tm);
	dif = (-1)*(rtc - utc);
		
	RS_S32 s32ChnNO = 0;
	RS_S32 s32FindHandle;
	rec_output_event_t Output_eventAll{};
	record_time_t stRecStart, stRecEnd;
	struct tm pStart{}, pEnd{};
	RS_S32 s32Ret = 0;
#if 0//defined(SUPPORT_VE_VIRTUAL_I)
	fs_rec_input_t fs_rec_input;
#else
	rec_input_t stRecInput = {0};
#endif	
	auto datafrom = pRecSearch->startPoint - dif;
	auto datato = pRecSearch->endPoint  - dif;
	if(datafrom == datato)
	{
		record_time_t stStart;
		record_time_t stEnd;
		DateTime_t s_start = {0}, s_end = {0};

		rfs_get_start_end_time(&stStart, &stEnd);
		TimeTypeSwitch(&stStart, &s_start);
		TimeTypeSwitch(&stEnd, &s_end);
		DEBUG("ststart[%d/%d/%d-%d/%d/%d], stend[%d/%d/%d-%d/%d/%d]", \
			s_start.year, s_start.month, s_start.day, s_start.hour, s_start.minute, s_start.second, \
			s_end.year, s_end.month, s_end.day, s_end.hour, s_end.minute, s_end.second);
		datafrom = dateTimetoU64(s_start);
		datato = dateTimetoU64(s_end);
		stRecStart.year   = s_start.year - 2000;
		stRecStart.month  = s_start.month;
		stRecStart.day    = s_start.day;
		stRecStart.hour   = s_start.hour;
		stRecStart.minute = s_start.minute;
		stRecStart.second = s_start.second;
		
		 
		gmtime_r(&datato, &pEnd);
		stRecEnd.year   = s_end.year - 2000;
		stRecEnd.month  = s_end.month;
		stRecEnd.day    = s_end.day;
		stRecEnd.hour   = s_end.hour;
		stRecEnd.minute = s_end.minute;
		stRecEnd.second = s_end.second;
	}
	else
	{
		if (datafrom > datato)
		{
			std::swap(datafrom, datato);
		}
		//DEBUG("utc[%u] - rtc[%u] dif=%d\n", utc, rtc, dif)
		
		gmtime_r(&datafrom, &pStart);
		stRecStart.year   = pStart.tm_year + 1900 - 2000;
		stRecStart.month  = pStart.tm_mon + 1;
		stRecStart.day    = pStart.tm_mday;
		stRecStart.hour   = pStart.tm_hour;
		stRecStart.minute = pStart.tm_min;
		stRecStart.second = pStart.tm_sec;
		
		 
		gmtime_r(&datato, &pEnd);
		stRecEnd.year   = pEnd.tm_year + 1900 - 2000;
		stRecEnd.month  = pEnd.tm_mon + 1;
		stRecEnd.day    = pEnd.tm_mday;
		stRecEnd.hour   = pEnd.tm_hour;
		stRecEnd.minute = pEnd.tm_min;
		stRecEnd.second = pEnd.tm_sec;
	}
#if 0//defined(SUPPORT_VE_VIRTUAL_I)
	fs_rec_input.input.data_type = RFS_DATA_TYPE_REC;
	fs_rec_input.input.search_type = RFS_FIND_BY_TIMEPOINT;
	fs_rec_input.input.record_type = REC_ALL;
	fs_rec_input.input.start_time = stRecStart;
	fs_rec_input.input.end_time = stRecEnd;
	//pGetTime->recordSetSize = 0;
	s32FindHandle = rfs_find_start(&fs_rec_input.input, NULL);
#else
	stRecInput.record_type = REC_NORMAL;
	DEBUG("start[%u] - end[%u] dif=%d\n", datafrom, datato, dif);

	if(pRecSearch->filter.empty())
	{
		stRecInput.record_type |= REC_ALL;
	}
	else
	{
		if(pRecSearch->filter.find("Metadata") != std::string::npos)
		{
			stRecInput.record_type |= REC_SMART;
			stRecInput.record_type |= PIC_ALL_ALARM;
		}
		if(pRecSearch->filter.find("Audio") != std::string::npos)
		{
			stRecInput.record_type |= SoundRec;
		}
		if(pRecSearch->filter.find("Video") != std::string::npos)
		{
			stRecInput.record_type = REC_ALL;
		}
	}

	if(pRecSearch->maxmatches <= 0)
	{
		pRecSearch->maxmatches = 20000;
	}
	
	if(pRecSearch->maxresult <= 0)
	{
		pRecSearch->maxresult = 500;
	}
	
	stRecInput.data_type	= RFS_DATA_TYPE_REC;
	stRecInput.search_type	= 2;
	stRecInput.chncount = GetMaxChnNum();
#ifndef RFS_INTEGRATED_RECTYPE
	stRecInput.record_and_type = 0;
#endif
	stRecInput.reserved [0] = 0;
	RS_S8 chnaddr = 0;
	if(pRecSearch->profile_token == "RecordingToken_1")
		chnaddr = 1;
	else if(pRecSearch->profile_token == "RecordingToken_2")
		chnaddr = 2;
	else if(pRecSearch->profile_token == "RecordingToken_3")
		chnaddr = 4;
	else if(pRecSearch->profile_token == "RecordingToken_4")
		chnaddr = 8;
	
	stRecInput.chnbitaddr = &chnaddr;
	stRecInput.start_time	= stRecStart;
	stRecInput.end_time 	= stRecEnd;

	s32FindHandle = rfs_find_start(&stRecInput, &Output_eventAll);
#endif

	if(s32FindHandle < 0)
	{
		DEBUG("rfs_find_start fail, error code: <%d> ...", s32FindHandle);
		return RS_FAILURE;
	}
	
	struct sysinfo infoCur {};
	struct sysinfo infoEnd{};
	sysinfo(&infoCur);
	DEBUG("all event_number=%d ", Output_eventAll.event_nums);

	/*
	\
		   && ((pEveSearchrResults->oesi.size() + EachEventMsgNum <= pRecSearch->maxresult) ||(pEveSearchrResults->oesi.size() < pRecSearch->maxmatches ))\
		   && pEveSearchrResults->oesi.size() <= 500; 

	*/
	std::vector<std::pair<time_t, time_t>> events_time;
	for(int j = 0; j < Output_eventAll.event_nums; j++)
	{
		pStart.tm_year   = Output_eventAll.buf[j].start_time.year + 2000 - 1900;
		pStart.tm_mon    = Output_eventAll.buf[j].start_time.month - 1;
		pStart.tm_mday   = Output_eventAll.buf[j].start_time.day;
		pStart.tm_hour   = Output_eventAll.buf[j].start_time.hour;
		pStart.tm_min    = Output_eventAll.buf[j].start_time.minute;
		pStart.tm_sec    = Output_eventAll.buf[j].start_time.second;

		pEnd.tm_year   = Output_eventAll.buf[j].end_time.year + 2000 - 1900;
		pEnd.tm_mon    = Output_eventAll.buf[j].end_time.month - 1;
		pEnd.tm_mday   = Output_eventAll.buf[j].end_time.day;
		pEnd.tm_hour   = Output_eventAll.buf[j].end_time.hour;
		pEnd.tm_min    = Output_eventAll.buf[j].end_time.minute;
		pEnd.tm_sec    = Output_eventAll.buf[j].end_time.second;

		time_t t_s = timegm(&pStart) + dif, t_e = timegm(&pEnd) + dif;	
		if(pRecSearch->startPoint <= pRecSearch->endPoint)	
		{
		
			if(t_s < pRecSearch->startPoint || t_e > pRecSearch->endPoint)
			{
				continue;
			}
		
		}
		else
		{
			if(t_s < pRecSearch->endPoint || t_e > pRecSearch->startPoint)
			{
				continue;
			}
		}

		if(events_time.empty())
			events_time.emplace_back(t_s, t_e);
		else
		{
			if(events_time.back().second == t_s)
				events_time.back().second = t_e;
			else
				events_time.emplace_back(t_s, t_e);
		}
	}

	size_t i = 0;
	int include_start_state_size = 0;
	for(; i < events_time.size(); i++)
	{
			
		if(pRecSearch->startPoint <= pRecSearch->endPoint)	
		{
			if(pRecSearch->include_start_state && datafrom != events_time.at(i).first)
			{
				cout << "11" << endl;
				F_RecordString_EventList(pRecSearch->startPoint, "false", pEveSearchrResults,  "Initialized", pRecSearch);
				pRecSearch->include_start_state = false;
			}
			
			if(events_time.at(i).first <= datato)
				F_RecordString_EventList(events_time.at(i).first, "true", pEveSearchrResults, "Changed", pRecSearch);
			if(events_time.at(i).second <= datato)
				F_RecordString_EventList(events_time.at(i).second, "false", pEveSearchrResults, "Changed", pRecSearch);
			//cout << "i:" << i << endl;
		}
		else												
		{
			if(pRecSearch->include_start_state && datafrom != events_time.at(i).first)
			{
				cout << "11" << endl;
				B_RecordString_EventList(pRecSearch->startPoint, "false", pEveSearchrResults,  "Initialized", pRecSearch, include_start_state_size, true);
				pRecSearch->include_start_state = false;
				B_RecordString_EventList(pRecSearch->endPoint, "false", pEveSearchrResults,  "Initialized", pRecSearch, include_start_state_size, true);
			}
		
			if(events_time.at(i).first <= datato)
				B_RecordString_EventList(events_time.at(i).first, "true", pEveSearchrResults,  "Changed", pRecSearch, include_start_state_size);
			if(events_time.at(i).second <= datato)
				B_RecordString_EventList(events_time.at(i).second, "false", pEveSearchrResults,  "Changed", pRecSearch, include_start_state_size);

		}
		
		if(pEveSearchrResults->oesi.size() >= pRecSearch->maxmatches || pEveSearchrResults->oesi.size() >= pRecSearch->maxresult || pEveSearchrResults->oesi.size() >= 500)
			break;	
		
		sysinfo(&infoEnd);
		if((infoCur.uptime - infoEnd.uptime >= pRecSearch->timeout))
		{
			//DEBUG("pRecSearch.timeout <%d> ...", pRecSearch->timeout);
			break;
		}
	}
	pRecSearch->eventsendsize += pEveSearchrResults->oesi.size();
	pRecSearch->endPoint = time(0);
	if(i < events_time.size() && (pRecSearch->eventsendsize < pRecSearch->maxmatches))
	{		
		pRecSearch->startPoint = events_time.at(i).first;		
		pEveSearchrResults->SearchState = 1; //"Searching"
	}
	else
		pEveSearchrResults->SearchState = 2; //"Compeleted"
	onvif_record_serach::set(*pRecSearch);
	//DEBUG("==========%d timeout[%d]", pRecSearch->maxresult, pRecSearch->timeout);
	//DEBUG("==========%lu, search_state:%d", pEveSearchrResults->oesi.size(), pEveSearchrResults->SearchState);
	rfs_find_stop(s32FindHandle);		
	
	return RS_SUCCESS;
	

}

RS_S32 OnvifParamAdpter::GetRecordEventList(ONVIF_RECORD_SEARCH_INFO * pvData, void *pvRecvData)
{
	ONVIF_RECORD_SEARCH_INFO *pRecSearch = (ONVIF_RECORD_SEARCH_INFO *)pvData;
	
	if(onvif_record_serach::get(*pRecSearch))
	{
		DEBUG("\033[1;31;40m<%s>(%d)====  RS_FAILURE==== \033[0m\n", __func__, __LINE__);
		return RS_FAILURE;
	}
	
	if(pRecSearch->maxmatches > 0)
	{
		pRecSearch->maxresult = pRecSearch->maxmatches;
	}
	
	ONVIF_RECORD_RESULTS_INFO *pRecSearchrResults = NULL;
	ONVIF_EVENT_RESULTS_INFO *pEveSearchrResults = NULL;
	if(pRecSearch->search_type == 0)
		pRecSearchrResults = (ONVIF_RECORD_RESULTS_INFO *)pvRecvData;
	else
		pEveSearchrResults = (ONVIF_EVENT_RESULTS_INFO *)pvRecvData;

	//DEBUG("\033[1;31;40m<%s>(%d)==== search_type:%d  ==== \033[0m\n", __func__, __LINE__,pRecSearch->search_type);
	if(pRecSearch->search_type == 0)
	{
		GetRecordingSearch(pRecSearch,pRecSearchrResults);
		return sizeof(ONVIF_RECORD_RESULTS_INFO);
	}
	else
	{
		/*DEBUG("orsi.search_token=%s, startPoint=%lu, endPoint=%lu ", 
				pRecSearch->search_token.c_str(), pRecSearch->startPoint, pRecSearch->endPoint);*/
		GetRecordEventSearch(pRecSearch, pEveSearchrResults);
		return sizeof(ONVIF_EVENT_RESULTS_INFO);
	}
	
}

void GetAllRecodTime( time_t &pStart, time_t &pEnd)
{
	record_time_t stStart;
	record_time_t stEnd;
	rfs_get_start_end_time(&stStart, &stEnd);		  

	struct tm stStartTime = {0};
	struct tm stEndTime = {0};
	time_t utc = 0, rtc = 0;
	int dif = 0;
	struct tm tm = {};
	gmtime_r(&rtc, &tm);
	utc = mktime(&tm);
	dif = (-1)*(rtc - utc);

	stStartTime.tm_year	= stStart.year + 2000 - 1900;
	stStartTime.tm_mon	= stStart.month - 1;
	stStartTime.tm_mday	= stStart.day;
	stStartTime.tm_hour	= stStart.hour;
	stStartTime.tm_min	= stStart.minute;
	stStartTime.tm_sec	= stStart.second;

	stEndTime.tm_year   = stEnd.year + 2000 - 1900;
	stEndTime.tm_mon	  = stEnd.month - 1;
	stEndTime.tm_mday   = stEnd.day;
	stEndTime.tm_hour   = stEnd.hour;
	stEndTime.tm_min	  = stEnd.minute;
	stEndTime.tm_sec	  = stEnd.second;

	pStart = timegm(&stStartTime) + dif; 
	pEnd = 	timegm(&stEndTime) + dif; 

}

int IsRecodTime(time_t *pRecord,RSFrameHead *pVideoFrameHead,RSFrameHead *pAudioFrameHead,time_t &pEventStart, time_t &pEventEnd,int &RecordBitrate)
{
	rec_output_event_t Output_eventAll{};
	rec_input_t stRecInput = {0};
	record_time_t stRecStart,stRecEnd;
	struct tm FindRecod;
	time_t utc = 0, rtc = 0;
	int dif = 0;
	struct tm tm = {};
	gmtime_r(&rtc, &tm);
	utc = mktime(&tm);
	dif = (-1)*(rtc - utc);
	time_t TmpData = *pRecord - dif;
	gmtime_r(&TmpData,&FindRecod);
	stRecStart.year   = FindRecod.tm_year + 1900 - 2000;
	stRecStart.month  = FindRecod.tm_mon + 1;
	stRecStart.day	  = FindRecod.tm_mday;
	stRecStart.hour   = FindRecod.tm_hour;
	stRecStart.minute = FindRecod.tm_min;
	stRecStart.second = FindRecod.tm_sec;

	stRecEnd.year	= FindRecod.tm_year + 1900 - 2000;
	stRecEnd.month	= FindRecod.tm_mon + 1;
	stRecEnd.day	= FindRecod.tm_mday;
	stRecEnd.hour	= 23;
	stRecEnd.minute = 59;
	stRecEnd.second = 59;
	
	stRecInput.record_type = REC_NORMAL;
	stRecInput.record_type |= REC_ALL;
	stRecInput.data_type	= RFS_DATA_TYPE_REC;
	stRecInput.search_type	= 2;
	stRecInput.chncount = 1;
#ifndef RFS_INTEGRATED_RECTYPE	
	stRecInput.record_and_type = 0;
#endif
	stRecInput.reserved [0] = 0;
	RS_S8 chnaddr = 1;
	stRecInput.chnbitaddr = &chnaddr;
	stRecInput.start_time	= stRecStart;
	stRecInput.end_time 	= stRecEnd;
#if defined(RFS_INTEGRATED_RECTYPE)
	RS_U64 num = 0;
	stRecInput.pIntegratedRecType = &num; 
#endif

	RS_S32 s32FindHandle = rfs_find_start(&stRecInput, &Output_eventAll);
	if(s32FindHandle < 0)
	{
		DEBUG("rfs_find_start fail, error code: <%d> ...", s32FindHandle);
		return RS_FAILURE;
	}
	//DEBUG("all event_number=%d ", Output_eventAll.event_nums);
	struct tm pStart{}, pEnd{};

	pStart.tm_year	 = Output_eventAll.buf[0].start_time.year + 2000 - 1900;
	pStart.tm_mon	 = Output_eventAll.buf[0].start_time.month - 1;
	pStart.tm_mday	 = Output_eventAll.buf[0].start_time.day;
	pStart.tm_hour	 = Output_eventAll.buf[0].start_time.hour;
	pStart.tm_min	 = Output_eventAll.buf[0].start_time.minute;
	pStart.tm_sec	 = Output_eventAll.buf[0].start_time.second;

	pEnd.tm_year   = Output_eventAll.buf[0].end_time.year + 2000 - 1900;
	pEnd.tm_mon    = Output_eventAll.buf[0].end_time.month - 1;
	pEnd.tm_mday   = Output_eventAll.buf[0].end_time.day;
	pEnd.tm_hour   = Output_eventAll.buf[0].end_time.hour;
	pEnd.tm_min    = Output_eventAll.buf[0].end_time.minute;
	pEnd.tm_sec    = Output_eventAll.buf[0].end_time.second;	

	time_t t_s = timegm(&pStart) + dif, t_e = timegm(&pEnd) + dif;
	pEventStart =t_s,pEventEnd = t_e;
	if(t_s > *pRecord || t_e < *pRecord)
	{
		rfs_find_stop(s32FindHandle);
		return RS_FAILURE;
	}
	else
	{
		RfsFrameInterface::SearchInfo info;
		info.startTime.year = pStart.tm_year+1900;
		info.startTime.month = pStart.tm_mon+1;
		info.startTime.day = pStart.tm_mday;
		info.startTime.hour = pStart.tm_hour;
		info.startTime.minute = pStart.tm_min;
		info.startTime.second = pStart.tm_sec;

		info.endTime = info.startTime;
		info.endTime.hour = pEnd.tm_hour;
		info.endTime.minute = pEnd.tm_min;
		info.endTime.second = pEnd.tm_sec;
		DEBUG("stRecStart[%d/%d/%d-%d/%d/%d], stRecEnd[%d/%d/%d-%d/%d/%d]", \
			info.startTime.year, info.startTime.month, info.startTime.day, info.startTime.hour, info.startTime.minute, info.startTime.second, \
			info.endTime.year, info.endTime.month, info.endTime.day, info.endTime.hour, info.endTime.minute, info.endTime.second);			
		info.recordType = 0xffffffff;
		info.streamType = 0;
		
		RfsFrameInterface *rfs = RfsFrameInterface::create();
		RfsFrameInterface::FrameS frame;
		rfs->start(info);
		rfs->seek(info.startTime);	
		RecordBitrate = rfs->aveBitrate();
		int GetAudioFlag = 0;
		int GetVidioFlag = 0;
		while(1)
		{
			RSFrameHead *tmp =NULL;
			if (rfs->getFrame(frame) < 0)
			{
				DEBUG("\033[1;31;40m<%s>(%d)==== Get record frame error! ==== \033[0m\n", __func__, __LINE__);
				rfs_find_stop(s32FindHandle);
				rfs->release();
				return RS_FAILURE; 
			}

			if(NULL == frame.pFrameHead)
			{
				DEBUG("\033[1;31;40m<%s>(%d)==== Get record frame data end! ==== \033[0m\n", __func__, __LINE__);
				rfs_find_stop(s32FindHandle);
				rfs->release();
				return RS_FAILURE;
			}

			tmp= (RSFrameHead *)frame.pFrameHead;
			if(RSAFrame== tmp->FrameType)
			{
				GetAudioFlag++;
				pAudioFrameHead->EncodeType = tmp->EncodeType;

			}
			else if(RSIFrame== tmp->FrameType)
			{
				GetVidioFlag++;	
				pVideoFrameHead->EncodeType =tmp->EncodeType;
				pVideoFrameHead->VideoHead.Width =tmp->VideoHead.Width;
				pVideoFrameHead->VideoHead.Height =tmp->VideoHead.Height;
				pVideoFrameHead->VideoHead.FrameRate =tmp->VideoHead.FrameRate;
			}
			if(GetAudioFlag && GetVidioFlag)
				break;
		}

		rfs_find_stop(s32FindHandle);
		rfs->release();

		return RS_SUCCESS;
	}
	
}

RS_S32 OnvifParamAdpter::GetMediaAttributes(time_t *pvData,ONVIF_MediaAttributes *pvRecvData)
{
	RSFrameHead VideoFrameHead{};
	RSFrameHead AudioFrameHead{};
	time_t  RecordStart,RecordEnd;
	time_t  EventStart,EventEnd;
	int RecordBitrate = 0;
	GetAllRecodTime(RecordStart,RecordEnd);
	if(RecordStart > *pvData || RecordEnd < *pvData)
	{
		return RS_FAILURE;
	}
	else
	{	
		if(IsRecodTime(pvData,&VideoFrameHead,&AudioFrameHead,EventStart,EventEnd,RecordBitrate) != RS_SUCCESS)
			return RS_FAILURE;
	}

	/*DEBUG("\033[1;31;40m<%s>(%d)==== Video_EncodeType:%d,Width:%d,Height:%d,FrameRate:%d,Audio_EncodeType:%d,RecordBitrate:%d ==== \033[0m\n", __func__, __LINE__,\
				VideoFrameHead.EncodeType,VideoFrameHead.VideoHead.Width,VideoFrameHead.VideoHead.Height,VideoFrameHead.VideoHead.FrameRate,AudioFrameHead.EncodeType,RecordBitrate);*/


	ONVIF_MediaAttribute media_attribute{};
	ONVIF_TrackAttribute Attribute{};
	ONVIF_TrackInformation track{};
	ONVIF_VideoAttributes Video{};
	ONVIF_AudioAttributes Audio{};

	track.TrackToken="VideoTrackToken";
	track.Description ="VideoTrackToken description";;
	track.TrackType = TrackType_Video;
	track.DataFrom =RecordStart;
	track.DataTo =RecordEnd;
	Attribute.TrackInformation.emplace_back(std::move(track));

	if(VideoFrameHead.EncodeType == RSVideoH264FFMPEG)
	{
		Video.Encoding ="H264";
	}
	else if(VideoFrameHead.EncodeType == RSVideoH265FFMPEG)
	{
		Video.Encoding ="H265";
	}
	else if(VideoFrameHead.EncodeType == RSVideoEncodeMJPEG)
	{
		Video.Encoding ="MJPEG";
	}
	else
	{
		Video.Encoding ="unknown";
	}
	Video.Bitrate = RecordBitrate;
	Video.Framerate = VideoFrameHead.VideoHead.FrameRate;
	Video.Height =VideoFrameHead.VideoHead.Height;
	Video.Width =VideoFrameHead.VideoHead.Width;
	Attribute.VideoAttributes.emplace_back(std::move(Video));
	media_attribute.TrackAttributes.emplace_back(std::move(Attribute));


	track.TrackToken="AudioTrackToken";
	track.Description ="AudioTrackToken description";;
	track.TrackType = TrackType_Audio;	
	Attribute.TrackInformation.emplace_back(std::move(track));


	Audio.Bitrate=16;
	if(AudioFrameHead.EncodeType == RSAudioEncodeG711A)
	{
		Audio.Encoding="G711A";
	}
	else if (AudioFrameHead.EncodeType == RSAudioEncodeG711U)
	{
		Audio.Encoding="G711U";
	}
	else
	{
		Audio.Encoding ="unknown";
	}
	Audio.Samplerate=8000;
	Attribute.AudioAttributes.emplace_back(std::move(Audio));
	media_attribute.TrackAttributes.emplace_back(std::move(Attribute));



	track.TrackToken="MetaTrackToken";
	track.Description ="MetaTrackToken description";;
	track.TrackType = TrackType_Metadata;
	Attribute.TrackInformation.emplace_back(std::move(track));

	media_attribute.RecordingToken="RecordingToken";
	media_attribute.From=EventStart;
	media_attribute.Until=EventEnd;

	media_attribute.TrackAttributes.emplace_back(std::move(Attribute));
	pvRecvData->MediaAttributes.emplace_back(std::move(media_attribute));

	return sizeof(ONVIF_MediaAttributes);
}

static int CheckAIMutual(int Chnnum,INT_CONTROL_TYPE_E type)
{
	 
	std::map<int, int> mapMutualType = CIntelligent::Instance()->CheckMutualType(Chnnum, type);
	if(mapMutualType[Chnnum] > 0)
	{
		DEBUG("Illegal Operation, aganist the intelligent mutual exclusion !");
		return -1;
	}

	DEBUG("OK");
	return 0;
}

#ifndef __PLATFORM_NT9856X__
RS_S32 OnvifParamAdpter::setLinecrossingCountsensitive(int value,int Chnnum)
{
	DEBUG("OK");
	IpcSysJsonPara::PDFDCCParam_t stCCParam[MAX_CHN_NUM], stCCParamBp[MAX_CHN_NUM];
	pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_CC, stCCParam);
	rs_memcpy_s(stCCParamBp, sizeof(stCCParam), stCCParam, sizeof(stCCParam));
	
	stCCParam[Chnnum].Sensitive = value > 100 ? 4 : (value/25 + 1);
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, stCCParam, true);
	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CC, stCCParamBp, stCCParam);

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::setFieldetectionSensitive(int value,int Chnnum)
{
	DEBUG("OK");
	IpcSysJsonPara::PerimeterLineParam_t stPIDParam[MAX_CHN_NUM], stPIDParamBp[MAX_CHN_NUM];
	pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPIDParam);
	rs_memcpy_s(stPIDParamBp, sizeof(stPIDParam), stPIDParam, sizeof(stPIDParam));
	
	stPIDParam[Chnnum].Sensitive = value > 100 ? 4 : (value/25 + 1);
	
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPIDParam, true);	
	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPIDParamBp, stPIDParam);
	
	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::setLinedetectionSensitive(int value,int Chnnum)
{
	DEBUG("OK");
	IpcSysJsonPara::PerimeterLineParam_t stLCDParam[MAX_CHN_NUM], stLCDParamBp[MAX_CHN_NUM];
	pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stLCDParam);
	rs_memcpy_s(stLCDParamBp, sizeof(stLCDParam), stLCDParam, sizeof(stLCDParam));
	
	stLCDParam[Chnnum].Sensitive = value > 100 ? 4 : (value/25 + 1);
	
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stLCDParam, true);	
	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stLCDParamBp, stLCDParam);
	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::setLinecrossingCountconfig(ONVIF_CROSSING_TYPE *pvRecvData, int Chnnum)
{
	DEBUG("OK");
	if(!pvRecvData)
	{
		CDEBUG(DBG_COLOR_RED, "DelIntMember pvData point is empty");
		return RS_FALSE;
	}

	IpcSysJsonPara::PDFDCCParam_t stCCParam[MAX_CHN_NUM], stCCParamBp[MAX_CHN_NUM];
	pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_CC, stCCParam);
	rs_memcpy_s(stCCParamBp, sizeof(stCCParam), stCCParam, sizeof(stCCParam));
	int rule_name = 0;
	

	for(int i = 0; i < 1; i++)	
	{
		rs_memset_s(&stCCParam[Chnnum].RuleName[i],64,0,64);
		rs_memcpy_s(stCCParam[Chnnum].RuleName[i], sizeof(stCCParam[Chnnum].RuleName[i]), pvRecvData->name.c_str(), pvRecvData->name.length());	
		rs_memcpy_s(stCCParam[Chnnum].AnalyticsModuleName[i], sizeof(stCCParam[Chnnum].AnalyticsModuleName[i]), pvRecvData->analyticsmodulename.c_str(), pvRecvData->analyticsmodulename.length());
		
		SET_BIT(&stCCParam[Chnnum].RuleSwitch, rule_name); // rule1 ==> 0bit
		
		if( pvRecvData->polygon.size() != 6)
		{
			CDEBUG(DBG_COLOR_RED,"onvif intelligent error cc point size is less than 6");
			return RS_FALSE;
		}

		stCCParam[Chnnum].RuleLine[(0 * CC_RULE_POINTS + 0)/2].StartX = (RS_S16)pvRecvData->polygon.at(0).x;
		stCCParam[Chnnum].RuleLine[(0 * CC_RULE_POINTS + 0)/2].StartY = (RS_S16)pvRecvData->polygon.at(0).y;
		stCCParam[Chnnum].RuleLine[(0 * CC_RULE_POINTS + 0)/2].EndX = (RS_S16)pvRecvData->polygon.at(1).x;
		stCCParam[Chnnum].RuleLine[(0 * CC_RULE_POINTS + 0)/2].EndY = (RS_S16)pvRecvData->polygon.at(1).y;

		stCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 17].StartX = (RS_S16)pvRecvData->polygon.at(2).x;
		stCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 16].EndX = (RS_S16)pvRecvData->polygon.at(2).x;

		stCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 17].StartY = (RS_S16)pvRecvData->polygon.at(2).y;
		stCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 16].EndY = (RS_S16)pvRecvData->polygon.at(2).y;

		stCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 16].StartX = (RS_S16)pvRecvData->polygon.at(3).x;
		stCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 19].EndX = (RS_S16)pvRecvData->polygon.at(3).x;

		stCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 16].StartY = (RS_S16)pvRecvData->polygon.at(3).y;
		stCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 19].EndY = (RS_S16)pvRecvData->polygon.at(3).y;	
		
		stCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 19].StartX = (RS_S16)pvRecvData->polygon.at(4).x;
		stCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 18].EndX = (RS_S16)pvRecvData->polygon.at(4).x;	

		stCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 19].StartY = (RS_S16)pvRecvData->polygon.at(4).y;
		stCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 18].EndY = (RS_S16)pvRecvData->polygon.at(4).y;	

		stCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 18].StartX = (RS_S16)pvRecvData->polygon.at(5).x;
		stCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 17].EndX = (RS_S16)pvRecvData->polygon.at(5).x;

		stCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 18].StartY = (RS_S16)pvRecvData->polygon.at(5).y;
		stCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 17].EndY = (RS_S16)pvRecvData->polygon.at(5).y;
		CDEBUG(DBG_COLOR_BLUE, "set_CCpolygon", "(%f,%f), (%f, %f)",\
			pvRecvData->polygon[0].x, pvRecvData->polygon[0].y, pvRecvData->polygon[1].x, pvRecvData->polygon[1].y);
		
		if(strstr(pvRecvData->direction.c_str(), "Right"))//Right Left Any
		{
			SET_BIT(&stCCParam[Chnnum].RuleType, rule_name*2);
			CLR_BIT(&stCCParam[Chnnum].RuleType, rule_name*2+1);  
		}
		else if(strstr(pvRecvData->direction.c_str(), "Left"))
		{
			CLR_BIT(&stCCParam[Chnnum].RuleType, rule_name*2);
			CLR_BIT(&stCCParam[Chnnum].RuleType, rule_name*2+1);  
		}
		else if(strstr(pvRecvData->direction.c_str(), "Any"))
		{
			CLR_BIT(&stCCParam[Chnnum].RuleType, rule_name*2);
			SET_BIT(&stCCParam[Chnnum].RuleType, rule_name*2+1);  
		}


        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, stCCParam, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CC, stCCParamBp, stCCParam);
		
		
	}
	
	return RS_SUCCESS;
}
 static void getDetdirection(RS_U8 RuleType, char* direction)
{
	char A_direction[3][16]={"Right","Left", "Any"};

	switch(RuleType)
	{
		case 0: rs_strcpy_s(direction, sizeof(char)*16, A_direction[1]); break;
		case 1: rs_strcpy_s(direction, sizeof(char)*16, A_direction[0]); break;
		case 2: rs_strcpy_s(direction, sizeof(char)*16, A_direction[2]); break;
		default: rs_strcpy_s(direction, sizeof(char)*16, A_direction[2]); break;
	}
	
}

RS_S32 OnvifParamAdpter::GetLineCrossingCountConfig(ONVIF_CROSSINGS_TYPE *pvRecvData,int Chnnum)
{
	DEBUG("OK");
	if(!pvRecvData)
	{
		CDEBUG(DBG_COLOR_RED, "CC pvData point is empty");
		return RS_FALSE;
	}

	const IpcSysJsonPara::PDFDCCParam_t* pstCCParam = NULL;
	GetStructPtrM(pstCCParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_CC);

	pvRecvData->weight = (float)Window_x;
	pvRecvData->height = (float)Window_y;
	pvRecvData->sensitivity = (int)(pstCCParam[Chnnum].Sensitive+1) * 25;
    int CC_Rule_NUM = 1;
	for(int i = 0; i < CC_Rule_NUM; i++)
	{	
		RS_S8 nameStr[32] = {0}, dirStr[16] = {0};
		ONVIF_CROSSING_TYPE Cc;
		
		rs_memset_s(dirStr, sizeof(dirStr), 0, sizeof(dirStr));
		getDetdirection(pstCCParam[Chnnum].RuleTypeAdd, dirStr);
		
		if(strlen(pstCCParam[Chnnum].RuleName[0]) == 0)
		{
			Cc.name.clear();
		}
		else
		{
			Cc.name = pstCCParam[Chnnum].RuleName[0];
		}
		Cc.analyticsmodulename = pstCCParam[Chnnum].AnalyticsModuleName[0];
		Cc.direction = dirStr;

		ONVIF_Polygon_fPoint tmp{};
		
		tmp.x =  (float)pstCCParam[Chnnum].RuleLine[(0 * CC_RULE_POINTS + 0)/2].StartX;
		tmp.y =  (float)pstCCParam[Chnnum].RuleLine[(0 * CC_RULE_POINTS + 0)/2].StartY;
		Cc.polygon.push_back(tmp);
		tmp.x =  (float)pstCCParam[Chnnum].RuleLine[(0 * CC_RULE_POINTS + 0)/2].EndX;
		tmp.y =  (float)pstCCParam[Chnnum].RuleLine[(0 * CC_RULE_POINTS + 0)/2].EndY;	
		Cc.polygon.push_back(tmp);
		tmp.x =  (float)pstCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 16].EndX;
		tmp.y =  (float)pstCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 16].EndY;
		Cc.polygon.push_back(tmp);
		tmp.x =  (float)pstCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 16].StartX;
		tmp.y =  (float)pstCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 16].StartY;	
		Cc.polygon.push_back(tmp);
		tmp.x =  (float)pstCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 18].EndX;
		tmp.y =  (float)pstCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 18].EndY;	
		Cc.polygon.push_back(tmp);
		tmp.x =  (float)pstCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 18].StartX;
		tmp.y =  (float)pstCCParam[Chnnum].RuleLine[0 * CC_RULE_POINTS + 18].StartY;	
		Cc.polygon.push_back(tmp);
		DEBUG("Cc.name = %s get_CCpolygon,(%f,%f), (%f, %f)",\
			Cc.name.c_str(),Cc.polygon[0].x, Cc.polygon[0].y, Cc.polygon[1].x, Cc.polygon[1].y);
		
		pvRecvData->oct.emplace_back(Cc);
	}
	
	DEBUG("OK");

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::setFieldetectionConfig(ONVIF_FIELD_TYPE *pvRecvData, int Chnnum)
{
	DEBUG("OK");
	if(!pvRecvData)
	{
		CDEBUG(DBG_COLOR_RED, "DelIntMember pvData point is empty");
		return RS_FALSE;
	}
	
	int rule_name = 0;
	IpcSysJsonPara::PerimeterParam_t stPIDParam[MAX_CHN_NUM], stPIDParamBp[MAX_CHN_NUM];
	pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPIDParam);
	rs_memcpy_s(stPIDParamBp, sizeof(stPIDParam), stPIDParam, sizeof(stPIDParam));

	for(int i = 0; i < 1; i++)	
	{
		char tmpstr[32] = {0};
		rs_memcpy_s(stPIDParam[Chnnum].RuleName[i], sizeof(stPIDParam[Chnnum].RuleName[i]), pvRecvData->name.c_str(), pvRecvData->name.length());
		rs_memcpy_s(stPIDParam[Chnnum].AnalyticsModuleName[i], sizeof(stPIDParam[Chnnum].AnalyticsModuleName[i]), pvRecvData->analyticsmodulename.c_str(), pvRecvData->analyticsmodulename.length());
		SET_BIT(&stPIDParam[Chnnum].RuleSwitch, rule_name);

		for(int j = 0; j < 2; j++)	//0 1 | 2 3 | 4 5 | 6 7
		{
			stPIDParam[Chnnum].RuleLine[(rule_name * PEA_AREA_RULE_POINTS + j)/2].StartX = pvRecvData->polygons.at(2*j).x;
			stPIDParam[Chnnum].RuleLine[(rule_name * PEA_AREA_RULE_POINTS + j)/2].StartY = pvRecvData->polygons.at(2*j).y;
			stPIDParam[Chnnum].RuleLine[(rule_name * PEA_AREA_RULE_POINTS + j)/2].EndX = pvRecvData->polygons.at(2*j+1).x;
			stPIDParam[Chnnum].RuleLine[(rule_name * PEA_AREA_RULE_POINTS + j)/2].EndY = pvRecvData->polygons.at(2*j+1).y;
		}
		
		if(strstr(pvRecvData->direction.c_str(), "Right"))//Right Left Any
		{
			SET_BIT(&stPIDParam[Chnnum].RuleType, rule_name*2);
			CLR_BIT(&stPIDParam[Chnnum].RuleType, rule_name*2+1);  
		}
		else if(strstr(pvRecvData->direction.c_str(), "Left"))
		{
			CLR_BIT(&stPIDParam[Chnnum].RuleType, rule_name*2);
			CLR_BIT(&stPIDParam[Chnnum].RuleType, rule_name*2+1);  
		}
		else if(strstr(pvRecvData->direction.c_str(), "Any"))
		{
			CLR_BIT(&stPIDParam[Chnnum].RuleType, rule_name*2);
			SET_BIT(&stPIDParam[Chnnum].RuleType, rule_name*2+1);  
		}
		
		stPIDParam[Chnnum].ChnSwitch = pvRecvData->ChnSwitch;
		stPIDParam[Chnnum].RuleSwitch = pvRecvData->ChnSwitch;
		
		DEBUG("pvRecvData->ChnSwitch : %d",pvRecvData->ChnSwitch);
		if((stPIDParam[Chnnum].ChnSwitch != stPIDParamBp[Chnnum].ChnSwitch) && (stPIDParam[Chnnum].ChnSwitch != 0))
		{
			if(CheckAIMutual(Chnnum,E_INT_CONTROL_PID) != 0)
			{
				stPIDParam[Chnnum].ChnSwitch = 0;
			}
		}

        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPIDParam, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPIDParamBp, stPIDParam);
	}

	return RS_SUCCESS;
}


RS_S32 OnvifParamAdpter::GetFieldDetectionConfig(ONVIF_FIELDS_TYPE *pvRecvData,int Chnnum)
{
	DEBUG("OK");
	if(!pvRecvData)
	{
		CDEBUG(DBG_COLOR_RED, "PID pvData point is empty");
		return RS_FALSE;
	}
	
	const IpcSysJsonPara::PerimeterParam_t* pstPIDParam = NULL;
	GetStructPtrM(pstPIDParam, IpcSysJsonPara::PerimeterParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER);
	pvRecvData->weight = (float)Window_x;
	pvRecvData->height = (float)Window_y;
	pvRecvData->sensitivity = (int)(pstPIDParam[Chnnum].Sensitive+1) * 25;
	int FID_Rule_NUM = 4;
	for(int i = 0; i < FID_Rule_NUM; i++)
	{	
		if(!CHK_BIT(&pstPIDParam[Chnnum].RuleSwitch, i) || !pstPIDParam[Chnnum].ChnSwitch)
		{
			continue;
		}
		
		RS_S8 nameStr[32] = {0};
		ONVIF_FIELD_TYPE pid;
		ONVIF_Polygon_fPoint line1 = {0}, line2 = {0};		
		RS_S8 dirStr[16] = {0};
		rs_memset_s(dirStr, sizeof(dirStr), 0, sizeof(dirStr));
		if (!CHK_BIT(&pstPIDParam[Chnnum].RuleType, i * 2) && CHK_BIT(&pstPIDParam[Chnnum].RuleType, i * 2 + 1))
		{
			getDetdirection(2, dirStr);//A<-->B
		}
		else if (CHK_BIT(&pstPIDParam[Chnnum].RuleType, i * 2) && !CHK_BIT(&pstPIDParam[Chnnum].RuleType, i * 2 + 1))
		{
			getDetdirection(1, dirStr); //B->A
		}
		else
		{
			getDetdirection(0, dirStr); // A->B
		}
		
		pid.direction = dirStr;
		pid.name = pstPIDParam[Chnnum].RuleName[i];
		pid.analyticsmodulename = pstPIDParam[Chnnum].AnalyticsModuleName[i];
		
		for(int j = 0; j < 2; j++)	
		{
			line1.x=  (float)pstPIDParam[Chnnum].RuleLine[(i * PEA_AREA_RULE_POINTS + j)/2].StartX;
			line1.y=  (float)pstPIDParam[Chnnum].RuleLine[(i * PEA_AREA_RULE_POINTS + j)/2].StartY;
			pid.polygons.emplace_back(line1);
			
			line2.x=  (float)pstPIDParam[Chnnum].RuleLine[(i * PEA_AREA_RULE_POINTS + j)/2].EndX;
			line2.y=  (float)pstPIDParam[Chnnum].RuleLine[(i * PEA_AREA_RULE_POINTS + j)/2].EndY;
			pid.polygons.emplace_back(line2);
		}
		pvRecvData->oft.emplace_back(pid);
	}
	
	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetLinedetectionConfig(ONVIF_FIELDS_TYPE *pvRecvData, int Chnnum)
{
	DEBUG("OK");
	if(!pvRecvData)
	{
		DEBUG("onvif intelligent error", "LCD pvData point is empty");
		return RS_FALSE;
	}
	
	const IpcSysJsonPara::PerimeterLineParam_t* pstLCDParam = NULL;
	GetStructPtrM(pstLCDParam, IpcSysJsonPara::PerimeterLineParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_LINE);
	
	pvRecvData->weight = (float)Window_x;
	pvRecvData->height = (float)Window_y;
	pvRecvData->sensitivity = (int)(pstLCDParam[Chnnum].Sensitive+1) * 25;
	bool f_needsave = RS_FALSE;
	int LCD_Rule_NUM = 4;

	for(int i = 0; i < 1; i++)
	{
		RS_S8 nameStr[32] = {0};
		ONVIF_FIELD_TYPE lcd;
		ONVIF_Polygon_fPoint line1 = {0}, line2 = {0};
		RS_S8 dirStr[16] = {0};
		rs_memset_s(dirStr, sizeof(dirStr), 0, sizeof(dirStr));
		if (!CHK_BIT(&pstLCDParam[Chnnum].RuleType, i * 2) && CHK_BIT(&pstLCDParam[Chnnum].RuleType, i * 2 + 1))
		{
			getDetdirection(2, dirStr);//A<-->B
		}
		else if (CHK_BIT(&pstLCDParam[Chnnum].RuleType, i * 2) && !CHK_BIT(&pstLCDParam[Chnnum].RuleType, i * 2 + 1))
		{
			getDetdirection(1, dirStr); //B->A
		}
		else
		{
			getDetdirection(0, dirStr); // A->B
		}
		lcd.direction = dirStr;
		
//		lcd.name = pstLCDParam[Chnnum].RuleName[i];
//		lcd.analyticsmodulename = pstLCDParam[Chnnum].AnalyticsModuleName[i];

		line1.x=  (float)pstLCDParam[Chnnum].RuleLine[(i * PEA_LINE_RULE_POINTS)/2].StartX;
		line1.y=  (float)pstLCDParam[Chnnum].RuleLine[(i * PEA_LINE_RULE_POINTS)/2].StartY;
		lcd.polygons.emplace_back(line1);
		
		line2.x=  (float)pstLCDParam[Chnnum].RuleLine[(i * PEA_LINE_RULE_POINTS)/2].EndX;
		line2.y=  (float)pstLCDParam[Chnnum].RuleLine[(i * PEA_LINE_RULE_POINTS)/2].EndY;
		
		lcd.polygons.emplace_back(line2);
		pvRecvData->oft.emplace_back(lcd);
	}
	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::setLinedetectionConfig(ONVIF_FIELD_TYPE *pvData, int Chnnum)
{
	DEBUG("OK");
	if(!pvData)
	{
		DEBUG("onvif intelligent error", "DelIntMember pvData point is empty");
		return RS_FALSE;
	}
	
	int rule_name = 0;

	IpcSysJsonPara::PerimeterLineParam_t stLCDParam[MAX_CHN_NUM], stLCDParamBp[MAX_CHN_NUM];
	pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stLCDParam);
	rs_memcpy_s(stLCDParamBp, sizeof(stLCDParam), stLCDParam, sizeof(stLCDParam));
	
	int LCD_Rule_NUM = 4;

	for(int i = 0; i < 1; i++)	
	{
//		rs_memcpy_s(stLCDParam[Chnnum].RuleName[i], sizeof(stLCDParam[Chnnum].RuleName[i]), pvData->name.c_str(), pvData->name.length());
//		rs_memcpy_s(stLCDParam[Chnnum].AnalyticsModuleName[i], sizeof(stLCDParam[Chnnum].AnalyticsModuleName[i]), pvData->analyticsmodulename.c_str(), pvData->analyticsmodulename.length());
		SET_BIT(&stLCDParam[Chnnum].RuleSwitch, rule_name);


		stLCDParam[Chnnum].RuleLine[(i * PEA_LINE_RULE_POINTS)/2].StartX = pvData->polygons.at(0).x;
		stLCDParam[Chnnum].RuleLine[(i * PEA_LINE_RULE_POINTS)/2].StartY = pvData->polygons.at(0).y;
		stLCDParam[Chnnum].RuleLine[(i * PEA_LINE_RULE_POINTS)/2].EndX = pvData->polygons.at(1).x;
		stLCDParam[Chnnum].RuleLine[(i * PEA_LINE_RULE_POINTS)/2].EndY = pvData->polygons.at(1).y;

		if(strstr(pvData->direction.c_str(), "Right"))//Right Left Any
		{
			SET_BIT(&stLCDParam[Chnnum].RuleType, rule_name*2);
			CLR_BIT(&stLCDParam[Chnnum].RuleType, rule_name*2+1);  
		}
		else if(strstr(pvData->direction.c_str(), "Left"))
		{
			CLR_BIT(&stLCDParam[Chnnum].RuleType, rule_name*2);
			CLR_BIT(&stLCDParam[Chnnum].RuleType, rule_name*2+1);  
		}
		else if(strstr(pvData->direction.c_str(), "Any"))
		{
			CLR_BIT(&stLCDParam[Chnnum].RuleType, rule_name*2);
			SET_BIT(&stLCDParam[Chnnum].RuleType, rule_name*2+1);  
		}
		
		stLCDParam[Chnnum].ChnSwitch = pvData->ChnSwitch;
		stLCDParam[Chnnum].RuleSwitch = pvData->ChnSwitch;
		
		DEBUG("pvRecvData->ChnSwitch : %d",pvData->ChnSwitch);
		if((stLCDParam[Chnnum].ChnSwitch != stLCDParamBp[Chnnum].ChnSwitch) && (stLCDParam[Chnnum].ChnSwitch != 0))
		{
			if(CheckAIMutual(Chnnum,E_INT_CONTROL_LCD) != 0)
			{
				stLCDParam[Chnnum].ChnSwitch = 0;
			}
		}

		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stLCDParam, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stLCDParamBp, stLCDParam);
	}

	return RS_SUCCESS;
}
RS_S32 OnvifParamAdpter::SetFacerecorgnizeConfig(ONVIF_FACERECORGNIZE_TYPE *pvRecvData, int Chnnum)
{
	#ifndef __PLATFORM_MTK_SSC335X__
	IpcSysJsonPara::PDFDCCParam_t stFDParam[MAX_CHN_NUM], stFDParamBp[MAX_CHN_NUM];
	pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_FD, stFDParam);
	rs_memcpy_s(stFDParamBp, sizeof(stFDParam), stFDParam, sizeof(stFDParam));
	printf("\033[1;31;40m<%s>(%d)==== rulename:%s ==== \033[0m\n", __func__, __LINE__,pvRecvData->rulename.c_str());

	rs_memcpy_s(stFDParam[Chnnum].RuleName[0], sizeof(stFDParam[Chnnum].RuleName[0]), pvRecvData->rulename.c_str(), pvRecvData->rulename.length());
	rs_memcpy_s(stFDParam[Chnnum].AnalyticsModuleName[0], sizeof(stFDParam[Chnnum].AnalyticsModuleName[0]), pvRecvData->analyticsmodulename.c_str(), pvRecvData->analyticsmodulename.length());

	stFDParam[Chnnum].Scene = pvRecvData->Scene;
	stFDParam[Chnnum].pdfd.RuleKind = pvRecvData->RuleKind;
	stFDParam[Chnnum].RuleTypeAdd = pvRecvData->RuleTypeAdd;
	/* line */
	stFDParam[Chnnum].RuleLine[0 * FD_RULE_POINTS + 16].StartX =  pvRecvData->LinePoint.at(0).x;
	stFDParam[Chnnum].RuleLine[0 * FD_RULE_POINTS + 16].StartY = pvRecvData->LinePoint.at(0).y;
	stFDParam[Chnnum].RuleLine[0 * FD_RULE_POINTS + 16].EndX =  pvRecvData->LinePoint.at(1).x;
	stFDParam[Chnnum].RuleLine[0 * FD_RULE_POINTS + 16].EndY = pvRecvData->LinePoint.at(1).y;

	/* rect */
	for(int i = 0,j = 0; i < 2; i++,j++)
	{
		stFDParam[Chnnum].RuleLine[0 * FD_RULE_POINTS + i].StartX =  pvRecvData->RectPoint.at(j).x;
		stFDParam[Chnnum].RuleLine[0 * FD_RULE_POINTS +i].StartY = pvRecvData->RectPoint.at(j).y;
		j++;
		stFDParam[Chnnum].RuleLine[0 * FD_RULE_POINTS + i].EndX =  pvRecvData->RectPoint.at(j).x;
		stFDParam[Chnnum].RuleLine[0 * FD_RULE_POINTS + i].EndY = pvRecvData->RectPoint.at(j).y;
	}
	stFDParam[Chnnum].ChnSwitch = pvRecvData->ChnSwitch;
	stFDParam[Chnnum].RuleSwitch = pvRecvData->ChnSwitch;
	if((stFDParam[Chnnum].ChnSwitch != stFDParamBp[0].ChnSwitch) && (stFDParam[0].ChnSwitch != 0))
	{
		if(CheckAIMutual(Chnnum,E_INT_CONTROL_DLFD) != 0)
		{
			stFDParam[Chnnum].ChnSwitch = 0;
		}
	}

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFDParam, true);
	#endif
	return RS_SUCCESS;
}
RS_S32 OnvifParamAdpter::GetFaceRecorgnizeConfig(ONVIF_FACERECORGNIZE_TYPE *pvRecvData, int Chnnum)
{
	#ifndef __PLATFORM_MTK_SSC335X__
	const IpcSysJsonPara::PDFDCCParam_t* pstFDParam = NULL;
	GetStructPtrM(pstFDParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);
			
	if(strlen(pstFDParam[Chnnum].RuleName[0]) == 0)
	{
		pvRecvData->rulename.clear();
	}
	else
	{
		pvRecvData->rulename = pstFDParam[Chnnum].RuleName[0];
	}
	pvRecvData->ChnSwitch = pstFDParam[Chnnum].ChnSwitch;

	pvRecvData->analyticsmodulename = pstFDParam[Chnnum].AnalyticsModuleName[0];

	ONVIF_Polygon_fPoint tmp{};
	tmp.x = pstFDParam[Chnnum].RuleLine[0 * FD_RULE_POINTS + 16].StartX;
	tmp.y = pstFDParam[Chnnum].RuleLine[0 * FD_RULE_POINTS + 16].StartY;
	pvRecvData->LinePoint.push_back(tmp);
	tmp.x = pstFDParam[Chnnum].RuleLine[0 * FD_RULE_POINTS + 16].EndX;
	tmp.y = pstFDParam[Chnnum].RuleLine[0 * FD_RULE_POINTS + 16].EndY;
	pvRecvData->LinePoint.push_back(tmp);
	
	/* RectPoinit */
	for(int i = 0;i<2;i++)
	{
		tmp.x = pstFDParam[Chnnum].RuleLine[0 * FD_RULE_POINTS + i].StartX;
		tmp.y = pstFDParam[Chnnum].RuleLine[0 * FD_RULE_POINTS + i].StartY;
		pvRecvData->RectPoint.push_back(tmp);
		tmp.x = pstFDParam[Chnnum].RuleLine[0 * FD_RULE_POINTS + i].EndX;
		tmp.y = pstFDParam[Chnnum].RuleLine[0 * FD_RULE_POINTS + i].EndY;
		pvRecvData->RectPoint.push_back(tmp);
	}

	#endif
	return RS_SUCCESS;
}
RS_S32 OnvifParamAdpter::SetLicenserecorgnizeConfig(ONVIF_LICENSERECORGNIZE_TYPE *pvRecvData, int Chnnum)
{
	#ifndef __PLATFORM_MTK_SSC335X__
	IpcSysJsonPara::LPDParam_t stLPDParam[MAX_CHN_NUM], stLPDParamBp[MAX_CHN_NUM];
	pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParam);
	rs_memcpy_s(stLPDParamBp, sizeof(stLPDParam), stLPDParam, sizeof(stLPDParam));

	printf("\033[1;31;40m<%s>(%d)==== rulename:%s ==== \033[0m\n", __func__, __LINE__,pvRecvData->rulename.c_str());
	rs_memcpy_s(stLPDParam[Chnnum].RuleName[0], sizeof(stLPDParam[Chnnum].RuleName[0]), pvRecvData->rulename.c_str(), pvRecvData->rulename.length());
	rs_memcpy_s(stLPDParam[Chnnum].AnalyticsModuleName[0], sizeof(stLPDParam[Chnnum].AnalyticsModuleName[0]), pvRecvData->analyticsmodulename.c_str(), pvRecvData->analyticsmodulename.length());

   	//stLPDParam[0].Sensitive = pvData->Sensitive;
   	stLPDParam[Chnnum].DetectRange = pvRecvData->DetectRange;

	for(int i = 0;i < 8; i++)
	{
		stLPDParam[Chnnum].RuleLine[0 * LPD_RULE_POINTS + i].x = pvRecvData->RectPoint.at(i).x;
		stLPDParam[Chnnum].RuleLine[0 * LPD_RULE_POINTS + i].y = pvRecvData->RectPoint.at(i).y;
	}
	
	stLPDParam[Chnnum].ChnSwitch = pvRecvData->ChnSwitch;
	stLPDParam[Chnnum].RuleSwitch = pvRecvData->ChnSwitch;
	if((stLPDParam[Chnnum].ChnSwitch != stLPDParamBp[Chnnum].ChnSwitch) && (stLPDParam[Chnnum].ChnSwitch != 0))
	{
		if(CheckAIMutual(Chnnum,E_INT_CONTROL_LPD) != 0)
		{
			stLPDParam[Chnnum].ChnSwitch = 0;
		}
	}

   	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParam, true);
	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParamBp, stLPDParam);
	#endif
	return RS_SUCCESS;
}
RS_S32 OnvifParamAdpter::GetLicenseRecorgnizeConfig(ONVIF_LICENSERECORGNIZE_TYPE *pvRecvData,int Chnnum)
{
	#ifndef __PLATFORM_MTK_SSC335X__
	
	if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
	{
		const IpcSysJsonPara::LPDParam_t* pstLPDParam = NULL;
		GetStructPtrM(pstLPDParam, IpcSysJsonPara::LPDParam_t, IpcSysJsonPara::TYPE_ALARM_LPD);
			
		if(strlen(pstLPDParam[Chnnum].RuleName[0]) == 0)
		{
			pvRecvData->rulename.clear();
		}
		else
		{
			pvRecvData->rulename = pstLPDParam[Chnnum].RuleName[0];
		}
		pvRecvData->ChnSwitch = pstLPDParam[Chnnum].ChnSwitch;

		pvRecvData->analyticsmodulename = pstLPDParam[Chnnum].AnalyticsModuleName[0];

		pvRecvData->DetectRange =  pstLPDParam[Chnnum].DetectRange;
		//pvRecvData->Sensitive =  pstLPDParam[Chnnum].Sensitive;

		ONVIF_Polygon_fPoint tmp{};
		for(int i = 0;i < 8; i++)
		{
			tmp.x = pstLPDParam[Chnnum].RuleLine[0 * LPD_RULE_POINTS + i].x;
			tmp.y = pstLPDParam[Chnnum].RuleLine[0 * LPD_RULE_POINTS + i].y;
			pvRecvData->RectPoint.push_back(tmp);
		}

	}
	#endif
	return RS_SUCCESS;
}
#endif
static int getRulenumber(char* rulename, int int_type, int Chnnum)	
{
	int rule_num = 0;
	switch(int_type){
		case INT_TYPE_CC:	//cc
		{	
			const IpcSysJsonPara::PDFDCCParam_t* pstCCParam = NULL;
			GetStructPtrM(pstCCParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_CC);
			if(strcmp(pstCCParam[Chnnum].RuleName[0], rulename) != 0)
			{
				rule_num = -1;
			}
			else
			{
				rule_num = 1;
			}
			
		}
		break;
		case INT_TYPE_PID:	//pid
		{
			const IpcSysJsonPara::PerimeterParam_t* pstPIDParam = NULL;
			GetStructPtrM(pstPIDParam, IpcSysJsonPara::PerimeterParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER);
			for(int num=0; num<MAX_RULES_NUM; num++)
			{
				if(strcmp(pstPIDParam[Chnnum].RuleName[num], rulename) == 0)
				{
					rule_num = num;
					break;
				}
			}
		}
		break;
		case INT_TYPE_LCD:	//lcd
		{
//			const IpcSysJsonPara::PerimeterLineParam_t* pstLcdParam = NULL;
//			GetStructPtrM(pstLcdParam, IpcSysJsonPara::PerimeterLineParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_LINE);
//			for(int num=0; num<MAX_RULES_NUM; num++)
//			{
//				if(strcmp(pstLcdParam[Chnnum].RuleName[num], rulename) == 0)
//				{
//					rule_num = num;
//					break;
//				}
//			}
		}
		break;
		default:
		{
			DEBUG("error type :%d", int_type);
			return -1;
		}

	}
	
	return rule_num;
}

static void delIntmember(RS_S8* rulename, ONVIF_INT_TYPE_E int_type, int Chnnum)
{
	DEBUG("OK");
	int rule_number = 0; 
	
	switch(int_type)
	{
		case INT_TYPE_PID:
		{
			IpcSysJsonPara::PerimeterParam_t stPIDParam[MAX_CHN_NUM], stPIDParamBp[MAX_CHN_NUM];
			pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPIDParam);
			rs_memcpy_s(stPIDParamBp, sizeof(stPIDParam), stPIDParam, sizeof(stPIDParam));

			rule_number = getRulenumber(rulename, int_type, Chnnum);
			if(rule_number == -1)
			{
				return;
			}
			//DEBUG(DBG_ONVIF, "PID rule_number:%d******", rule_number)
			stPIDParam[Chnnum].ChnSwitch = 0;
			CLR_BIT(&stPIDParam[Chnnum].RuleSwitch, rule_number);
			for(int i = 0; i < 2; i++)	//0 1 | 2 3 | 4 5 | 6 7
			{
				stPIDParam[Chnnum].RuleLine[(rule_number * PEA_AREA_RULE_POINTS + i)/2].StartX = 0;
				stPIDParam[Chnnum].RuleLine[(rule_number * PEA_AREA_RULE_POINTS + i)/2].StartY = 0;
				stPIDParam[Chnnum].RuleLine[(rule_number * PEA_AREA_RULE_POINTS + i)/2].EndX = 0;
				stPIDParam[Chnnum].RuleLine[(rule_number * PEA_AREA_RULE_POINTS + i)/2].EndY = 0;
			}
			CLR_BIT(&stPIDParam[Chnnum].RuleType, rule_number*2);
			CLR_BIT(&stPIDParam[Chnnum].RuleType, rule_number*2+1);  
			rs_memset_s(stPIDParam[Chnnum].RuleName[0], sizeof(stPIDParam[Chnnum].RuleName[0]), 0, sizeof(stPIDParam[Chnnum].RuleName[0]));

            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPIDParam, true);      
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPIDParamBp, stPIDParam);
			
		}break;
		case INT_TYPE_LCD:
		{
			IpcSysJsonPara::PerimeterLineParam_t stLCDParam[MAX_CHN_NUM], stLCDParamBp[MAX_CHN_NUM];
			pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stLCDParam);
			rs_memcpy_s(stLCDParamBp, sizeof(stLCDParam), stLCDParam, sizeof(stLCDParam));

			rule_number = getRulenumber(rulename, int_type, Chnnum);
			if(rule_number == -1)
			{
				return;
			}
			//DEBUG(DBG_ONVIF, "PID rule_number:%d******", rule_number)
			stLCDParam[Chnnum].ChnSwitch = 0;
			CLR_BIT(&stLCDParam[Chnnum].RuleSwitch, rule_number);
			for(int i = 0; i < 2; i++)	//0 1 | 2 3 | 4 5 | 6 7
			{
				stLCDParam[Chnnum].RuleLine[(rule_number * PEA_AREA_RULE_POINTS + i)/2].StartX = 0;
				stLCDParam[Chnnum].RuleLine[(rule_number * PEA_AREA_RULE_POINTS + i)/2].StartY = 0;
				stLCDParam[Chnnum].RuleLine[(rule_number * PEA_AREA_RULE_POINTS + i)/2].EndX = 0;
				stLCDParam[Chnnum].RuleLine[(rule_number * PEA_AREA_RULE_POINTS + i)/2].EndY = 0;
			}
			CLR_BIT(&stLCDParam[Chnnum].RuleType, rule_number*2);
			CLR_BIT(&stLCDParam[Chnnum].RuleType, rule_number*2+1);  
//			rs_memset_s(stLCDParam[Chnnum].RuleName[0], sizeof(stLCDParam[Chnnum].RuleName[0]), 0, sizeof(stLCDParam[Chnnum].RuleName[0]));

            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stLCDParam, true);      
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stLCDParamBp, stLCDParam);
			
		}break;
		case INT_TYPE_CC:
		{
			IpcSysJsonPara::PDFDCCParam_t stCCParam[MAX_CHN_NUM], stCCParamBp[MAX_CHN_NUM];
			pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_CC, stCCParam);
			rs_memcpy_s(stCCParamBp, sizeof(stCCParam), stCCParam, sizeof(stCCParam));
	
			rule_number = getRulenumber(rulename, int_type, Chnnum);
			if(rule_number == -1)
			{
				return;
			}
			//DEBUG(DBG_ONVIF, "LCD rule_number:%d******", rule_number)
			stCCParam[Chnnum].ChnSwitch = 0;
			CLR_BIT(&stCCParam[Chnnum].RuleSwitch, rule_number);
			
			stCCParam[Chnnum].RuleLine[((rule_number-1) * PEA_LINE_RULE_POINTS + 0)/2].StartX = 0;
			stCCParam[Chnnum].RuleLine[((rule_number-1) * PEA_LINE_RULE_POINTS + 0)/2].StartY = 0;
		
			stCCParam[Chnnum].RuleLine[((rule_number-1) * PEA_LINE_RULE_POINTS + 0)/2].EndX = 0;
			stCCParam[Chnnum].RuleLine[((rule_number-1) * PEA_LINE_RULE_POINTS + 0)/2].EndY = 0;

			for(int i = 16;i<20;i++)
			{
				stCCParam[Chnnum].RuleLine[((rule_number-1) * PEA_LINE_RULE_POINTS )+i].StartX = 0;
				stCCParam[Chnnum].RuleLine[((rule_number-1) * PEA_LINE_RULE_POINTS )+i].EndX = 0;
				stCCParam[Chnnum].RuleLine[((rule_number-1) * PEA_LINE_RULE_POINTS )+i].StartY = 0;
				stCCParam[Chnnum].RuleLine[((rule_number-1) * PEA_LINE_RULE_POINTS )+i].EndY = 0;
			}

			CLR_BIT(&stCCParam[Chnnum].RuleType, rule_number*2);
			CLR_BIT(&stCCParam[Chnnum].RuleType, rule_number*2+1);  
			rs_memset_s(stCCParam[Chnnum].RuleName[0], sizeof(stCCParam[Chnnum].RuleName[0]), 0, sizeof(stCCParam[Chnnum].RuleName[0]));
			
          	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, stCCParam, true);      
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CC, stCCParamBp, stCCParam);
			
		}break;
		case INT_TYPE_DLPD:
		{
			IpcSysJsonPara::PDFDCCParam_t stPDParam[MAX_CHN_NUM], stPDParamBp[MAX_CHN_NUM];
			pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_PD, stPDParam);
			rs_memcpy_s(stPDParamBp, sizeof(stPDParam), stPDParam, sizeof(stPDParam));
		
			rs_memset_s(stPDParam[Chnnum].RuleName[0], sizeof(stPDParam[Chnnum].RuleName[0]), 0, sizeof(stPDParam[Chnnum].RuleName[0]));
			stPDParam[Chnnum].ChnSwitch = 0;
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PD, stPDParam, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PD, stPDParamBp, stPDParam);
			
		}
		break;
		case INT_TYPE_DLFD:
		{
			IpcSysJsonPara::PDFDCCParam_t stFDParam[MAX_CHN_NUM], stFDParamBp[MAX_CHN_NUM];
			pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_FD, stFDParam);
			rs_memcpy_s(stFDParamBp, sizeof(stFDParam), stFDParam, sizeof(stFDParam));
		
			rs_memset_s(stFDParam[Chnnum].RuleName[0], sizeof(stFDParam[Chnnum].RuleName[0]), 0, sizeof(stFDParam[Chnnum].RuleName[0]));
			stFDParam[Chnnum].ChnSwitch = 0;
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFDParam, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_FD, stFDParamBp, stFDParam);
			
		}
		break;
		case INT_TYPE_LPD:
		{
			IpcSysJsonPara::LPDParam_t stLPDParam[MAX_CHN_NUM], stLPDParamBp[MAX_CHN_NUM];
			pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParam);
			rs_memcpy_s(stLPDParamBp, sizeof(stLPDParam), stLPDParam, sizeof(stLPDParam));
		
			rs_memset_s(stLPDParam[Chnnum].RuleName[0], sizeof(stLPDParam[Chnnum].RuleName[0]), 0, sizeof(stLPDParam[Chnnum].RuleName[0]));
			stLPDParam[Chnnum].ChnSwitch = 0;
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParam, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParamBp, stLPDParam);
		}
		break;
		case INT_TYPE_MD:
		{
			IpcSysJsonPara::MotionParam_t stMotionParam[MAX_CHN_NUM], stMotionParamBp[MAX_CHN_NUM];
			pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParam);
			rs_memcpy_s(stMotionParamBp, sizeof(stMotionParam), stMotionParam, sizeof(stMotionParam));	
		
			if(strcmp(rulename, stMotionParam[Chnnum].MotionRulename) == 0)
			{
				rs_memset_s(stMotionParam[Chnnum].MotionRulename, sizeof(stMotionParam[Chnnum].MotionRulename), 0, sizeof(stMotionParam[Chnnum].MotionRulename));
				rs_memset_s(stMotionParam[Chnnum].RegionSetting, sizeof(stMotionParam[Chnnum].RegionSetting), 0, sizeof(stMotionParam[Chnnum].RegionSetting));

				stMotionParam[Chnnum].MotionSwitch = 0;
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParam, true);
				RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParamBp, stMotionParam);
			}
		}
		break;
		default:
		{
			CDEBUG(DBG_COLOR_RED, "int_type error:%d", int_type);	
			return;
		}
	}
	
}

RS_S32 OnvifParamAdpter::DelIntMembers(char **pvRecvData, int s32RecvLen, int Chnnum)
{
	DEBUG("OK");
	if(!pvRecvData || !s32RecvLen)
	{
		CDEBUG(DBG_COLOR_RED, "DelIntMember pvData point is empty");
		return RS_FALSE;
	}
	
	IpcSysJsonPara::PDFDCCParam_t stFDParam[MAX_CHN_NUM], stFDParamBp[MAX_CHN_NUM];
	pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_FD, stFDParam);
	rs_memcpy_s(stFDParamBp, sizeof(stFDParam), stFDParam, sizeof(stFDParam));
	IpcSysJsonPara::PDFDCCParam_t stPDParam[MAX_CHN_NUM], stPDParamBp[MAX_CHN_NUM];
	pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_PD, stPDParam);
	rs_memcpy_s(stPDParamBp, sizeof(stPDParam), stPDParam, sizeof(stPDParam));
	IpcSysJsonPara::PDFDCCParam_t stCCParam[MAX_CHN_NUM], stCCParamBp[MAX_CHN_NUM];
	pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_CC, stCCParam);
	rs_memcpy_s(stCCParamBp, sizeof(stCCParam), stCCParam, sizeof(stCCParam));
	IpcSysJsonPara::PerimeterParam_t stPIDParam[MAX_CHN_NUM], stPIDParamBp[MAX_CHN_NUM];
	pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPIDParam);
	rs_memcpy_s(stPIDParamBp, sizeof(stPIDParam), stPIDParam, sizeof(stPIDParam));
	IpcSysJsonPara::PerimeterLineParam_t stLCDParam[MAX_CHN_NUM], stLCDParamBp[MAX_CHN_NUM];
	pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stLCDParam);
	rs_memcpy_s(stPIDParamBp, sizeof(stPIDParam), stPIDParam, sizeof(stPIDParam));
	IpcSysJsonPara::MotionParam_t stMotionParam[MAX_CHN_NUM], stMotionParamBp[MAX_CHN_NUM];
	pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParam);
	rs_memcpy_s(stMotionParamBp, sizeof(stMotionParam), stMotionParam, sizeof(stMotionParam));
	IpcSysJsonPara::LPDParam_t stLPDParam[MAX_CHN_NUM], stLPDParamBp[MAX_CHN_NUM];
	pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParam);
	rs_memcpy_s(stLPDParamBp, sizeof(stLPDParam), stLPDParam, sizeof(stLPDParam));
	
	std::string rule_name[s32RecvLen] = {};
	char **pname = pvRecvData;
	
	for(int i = 0; i < s32RecvLen; i++) //0:lcd 1: pid
	{
		rule_name[i] = *(pname + i);
		//DEBUG(DBG_ONVIF, " rule_name[i].c_str():%s******", rule_name[i].c_str());
		if(strcmp(stCCParam[Chnnum].RuleName[0], rule_name[i].c_str()) == 0)
		{
			delIntmember(stCCParam[Chnnum].RuleName[0], INT_TYPE_CC, Chnnum);
		}
		else if(strcmp(stPIDParam[Chnnum].RuleName[0], rule_name[i].c_str()) == 0)
		{
			delIntmember(stPIDParam[Chnnum].RuleName[0], INT_TYPE_PID, Chnnum);
		}
//		else if(strcmp(stLCDParam[Chnnum].RuleName[0], rule_name[i].c_str()) == 0)
//		{
//			delIntmember(stLCDParam[Chnnum].RuleName[0], INT_TYPE_LCD, Chnnum);
//		}
		else if(strcmp(stMotionParam[Chnnum].MotionRulename, rule_name[i].c_str()) == 0)
		{
			delIntmember(stMotionParam[Chnnum].MotionRulename, INT_TYPE_MD, Chnnum);
		}
		else if(strcmp(stFDParam[Chnnum].RuleName[0], rule_name[i].c_str()) == 0)
		{
			delIntmember(stFDParam[Chnnum].RuleName[0], INT_TYPE_DLFD, Chnnum);
		}
		else if(strcmp(stLPDParam[Chnnum].RuleName[0], rule_name[i].c_str()) == 0)
		{
			delIntmember(stLPDParam[Chnnum].RuleName[0], INT_TYPE_LPD, Chnnum);
		}
		else if(strcmp(stPDParam[Chnnum].RuleName[0], rule_name[i].c_str()) == 0)
		{
			delIntmember(stPDParam[Chnnum].RuleName[0], INT_TYPE_DLPD, Chnnum);
		}
		else
		{
			cout << "rule_name[i]=" << rule_name[i] << endl;
			DEBUG("there is no suitable rulename");
		}
	}
  
	return RS_SUCCESS; 
}

OnvifParamAdpter::~OnvifParamAdpter()
{
}

RS_VOID OnvifParamAdpter::CheckOnvifServerStatus()
{
    if(CHK_BIT(&m_s8OnvifDiscoveryExit, 0))
    {
        if(CreateDetachedThread(OnvifScanThreadHelloBye, this) < 0)
        {
            DEBUG("OnvifScanThreadHelloBye create thread failed!");
        }
        else
        {
            CLR_BIT(&m_s8OnvifDiscoveryExit, 0);
            DEBUG("\e[1;32m restart OnvifScanThreadHelloBye \e[0m");
        }
    }
    if(CHK_BIT(&m_s8OnvifDiscoveryExit, 1))
    {
        if(CreateDetachedThread(OnvifScanThreadProbe, this) < 0)
        {
            DEBUG("OnvifScanThreadProbe create thread failed!");
        }
        else
        {
            CLR_BIT(&m_s8OnvifDiscoveryExit, 1);
            DEBUG("\e[1;32m restart OnvifScanThreadProbe \e[0m");
        }
    }

    return;
}

RS_VOID *OnvifParamAdpter::OnvifServerThread(RS_VOID* para)
{
	prctl(PR_SET_NAME, (unsigned long)"OnvifServerThread", 0,0,0);
	StartOnvifServer();
	DEBUG("OnvifServerThread is down !");
	return NULL;
}

RS_VOID *OnvifParamAdpter::OnvifScanThreadHelloBye(RS_VOID* para)
{
	prctl(PR_SET_NAME, (unsigned long)"OnvifScanThreadHelloBye", 0,0,0);
    OnvifParamAdpter *pCOnvifAdpter = OnvifParamAdpter::Instance();
	CLR_BIT(&pCOnvifAdpter->m_s8OnvifDiscoveryExit, 0);
	StartOnvifDiscoveryHelloBye();
	DEBUG("\e[1;31m OnvifScanThreadHelloBye is down !\e[0m");
	SET_BIT(&pCOnvifAdpter->m_s8OnvifDiscoveryExit, 0);
	return NULL;
}

RS_VOID *OnvifParamAdpter::OnvifScanThreadProbe(RS_VOID* para)
{
	prctl(PR_SET_NAME, (unsigned long)"OnvifScanThreadProbe", 0,0,0);
    OnvifParamAdpter *pCOnvifAdpter = OnvifParamAdpter::Instance();
	CLR_BIT(&pCOnvifAdpter->m_s8OnvifDiscoveryExit, 1);
	StartOnvifDiscoveryProbe();
	DEBUG("\e[1;31m OnvifScanThreadProbe is down !\e[0m");
	SET_BIT(&pCOnvifAdpter->m_s8OnvifDiscoveryExit, 1);
	return NULL;
}

RS_VOID OnvifParamAdpter::InitOnvifServer()
{
	#ifdef __RS_DOME__
		InitPresetTourMap();
	#endif

	//const IpcSysJsonPara::NetGeneralParam_t* pNetGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
	const IpcSysJsonPara::NetGeneralParam_t* pNetGenParam = NULL;
	GetStructPtrM(pNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
	const IpcSysJsonPara::HttpsParam_t *pstHttpsParam = NULL;
    GetStructPtrM(pstHttpsParam, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);

    std::set<std::string>& WLapiSet = hl::http::server::__detail::whitelist();
	WLapiSet.insert(white_list::getNormalWhitelistApi(white_list::WL_ONVIF_API_REGISTER_E));
	WLapiSet.insert(white_list::getNormalWhitelistApi(white_list::WL_ONVIF_EXT_API_REGISTER_E));

	boost::shared_ptr<onvifServer::register_onvif_server> o_s = 
		boost::make_shared<onvifServer::register_onvif_server>(pstHttpsParam->HttpsPort);
	o_s->register_onvif_api();

	if(CreateDetachedThread(OnvifServerThread, this) < 0)
	{
		DEBUG("InitOnvif create thread failed!");
		return;
	}

	sleep(2);
    if(CreateDetachedThread(OnvifScanThreadProbe, this) < 0)
    {
        DEBUG("OnvifScanThreadProbe create thread failed!");
        return;
    }

	sleep(2);
	if(CreateDetachedThread(OnvifScanThreadHelloBye, this) < 0)
	{
		DEBUG("OnvifScanThreadHelloBye create thread failed!");
		return;
	}

	sleep(1);
	ONVIF_Fifo_WriteCreate();
	DEBUG("OK");

	return;
}

RS_S32 OnvifParamAdpter::msgOnvifProcessGet(RS_S32 s32Type, RS_VOID *pvData, RS_S32 s32Len, RS_VOID *pvRecvData, RS_S32 s32RecvLen)
{
    RS_S32 s32RetValue = 0;

    OnvifParamAdpter *pCOnvifAdpter = OnvifParamAdpter::Instance();
    switch(s32Type)
    {
        case SHM_MSG_DEVICE_INFO:
        {
            pCOnvifAdpter->GetDevInfo((ONVIF_DEVICE_INFO_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_DEVICE_INFO_TYPE);
        }
            break;
        case SHM_MSG_VIDEO_ENCODE_NUM_INFO:
        {
			ONVIF_VIDEO_ENCODER_NUM_TYPE *pstVideoEncoderNum = (ONVIF_VIDEO_ENCODER_NUM_TYPE*)pvRecvData;
            pstVideoEncoderNum->totalVideoEncodeNum = pCOnvifAdpter->GetVideoStreamNum();
			MainThread *pCMainthread = MainThread::Instance();
			//const IpcSysJsonPara::MobileStreamParam_t* pstMobileStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MOBILE);
			const IpcSysJsonPara::MobileStreamParam_t* pstMobileStream = NULL;
			GetStructPtrM(pstMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);

			pstVideoEncoderNum->ChnStreamNum.clear();

			if (MediaManage::IsChnSupportMobileStream(0))
			{
				if(pstMobileStream->VideoSwtich == SWITCH_OFF)
				{
					pstVideoEncoderNum->ChnStreamNum[0] = 2;
					pstVideoEncoderNum->totalProfile = 2;
				}
				else
				{
					pstVideoEncoderNum->ChnStreamNum[0] = 3;
					pstVideoEncoderNum->totalProfile = 3;
				}
			}
			else
			{
				pstVideoEncoderNum->ChnStreamNum[0] = 2;
				pstVideoEncoderNum->totalProfile = 2;
			}
			
			#if defined(_SUPPORT_THERMAL_) && defined(__PLATFORM_NT9852X__)
			pstVideoEncoderNum->ChnStreamNum[0] = 3;
			pstVideoEncoderNum->ChnStreamNum[1] = 2;
			pstVideoEncoderNum->totalProfile = 5;
			#else
			for(int chn = 0; chn < GetMaxChnNum(); chn++)
			{
				pstVideoEncoderNum->ChnStreamNum[chn] = pstVideoEncoderNum->totalProfile;
			}
			pstVideoEncoderNum->totalProfile = GetMaxChnNum() * pstVideoEncoderNum->totalProfile;
			#endif

            s32RetValue = sizeof(ONVIF_VIDEO_ENCODER_NUM_TYPE);
        }
            break;
        case SHM_MSG_VIDEO_ENCODE_INFO:
        {
            pCOnvifAdpter->GetVideoStreamInfo((ONVIF_VIDEO_ENCODE_TYPE *)pvRecvData, *(RS_S32 *)pvData);
            s32RetValue = sizeof(ONVIF_VIDEO_ENCODE_TYPE);
        }
            break;
        case SHM_MSG_VIDEO_ENCODE_OPTIONS_INFO:
        {
            s32RetValue = pCOnvifAdpter->GetVideoStreamRange((ONVIF_VIDEO_ENCODE_OPTIONS_TYPE *)pvRecvData, *(RS_S32 *)pvData);
        }
            break;
        case SHM_MSG_AUDIO_ENCODE_INFO:
        {
            pCOnvifAdpter->GetAudioStreamInfo((ONVIF_AUDIO_ENCODE_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_AUDIO_ENCODE_TYPE);
        }
            break;
        case SHM_MSG_AUDIO_ENCODE_OPTIONS_INFO:
        {
            pCOnvifAdpter->GetAudioEncodeOptions((ONVIF_AUDIO_ENCODE_OPTIONS_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_AUDIO_ENCODE_OPTIONS_TYPE);
        }
            break;
        case SHM_MSG_RTSP_INFO:
        {
            pCOnvifAdpter->GetRtspInfo((ONVIF_RTSP_INFO_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_RTSP_INFO_TYPE);
        }
            break;
        case SHM_MSG_COLOR_INFO:
        {
            pCOnvifAdpter->GetImagingParam((ONVIF_COLOR_INFO_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_COLOR_INFO_TYPE);
        }
            break;
        case SHM_MSG_USER_INFO:
        {
            RS_S32 s32UserNum = pCOnvifAdpter->GetUserInfo((ONVIF_USER_INFO_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_USER_INFO_TYPE) * s32UserNum;
        }
            break;
        case SHM_MSG_DNS_INFO:
        {
            pCOnvifAdpter->GetNetInfo((ONVIF_NET_CONFIG_INFO_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_NET_CONFIG_INFO_TYPE);
        }
            break;
        case SHM_MSG_NTP_INFO:
        {
            pCOnvifAdpter->GetNTP((ONVIF_NTP_INFO_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_NTP_INFO_TYPE);
        }
            break;
        case SHM_MSG_NET_CONFIG_INFO:
        {
            pCOnvifAdpter->GetNetInfo((ONVIF_NET_CONFIG_INFO_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_NET_CONFIG_INFO_TYPE);
        }
            break;
        case SHM_MSG_PTZ_CONTROL_INFO:
        {
			if(pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
			{
            	*(RS_S32 *)pvRecvData = 0;
			}
			else
			{
				MainThread* pCMainthread = MainThread::Instance();
				if((pIpcJParmManage().getFuncSwitch()->AutoFocusEnable || \
					pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable) &&
					(pIpcJParmManage().getFuncSwitch()->Box485Enable== RS_FALSE))
				{
					if(pCMainthread->m_OnvifPtzCheckCount == 0 || pCMainthread->m_OnvifPtzCheckCount == 5)
					{
						m_OnvifPtzStopFlag = 0;
						pCMainthread->m_OnvifPtzCheckCount = 0;
						*(RS_S32 *)pvRecvData = 0;
					}
					else
					{
						*(RS_S32 *)pvRecvData = 1;
					}
				}
				else
				{
					*(RS_S32 *)pvRecvData = 0;
				}
				
				#if defined(__PLATFORM_AX620__)
				#ifdef _SUPPORT_RS_FOCUS_
				if(pIpcJParmManage().getFuncSwitch()->SupportRSFocus)
				{
					m_OnvifPtzStopFlag = 0;
					pCMainthread->m_OnvifPtzCheckCount = 0;
					*(RS_S32 *)pvRecvData = 0;
				}
				#endif
				#endif
			}
			
            DEBUG("PtzState:<%d> PtzStopFlag:<%d>", *(RS_S32 *)pvRecvData, m_OnvifPtzStopFlag);            
            s32RetValue = sizeof(RS_S32);          
        }
            break;
        case SHM_MSG_TIME_INFO:
        {
            pCOnvifAdpter->GetSysDateTime((ONVIF_TIME_INFO_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_TIME_INFO_TYPE);
        }
            break;
        case SHM_MSG_HOST_NAME_INFO:
        {
            pCOnvifAdpter->GetHostName((ONVIF_HOST_NAME_INFO_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_HOST_NAME_INFO_TYPE);
        }
            break;
        case SHM_MSG_REBOOT_INFO:
        {
            pCOnvifAdpter->RestartOnvifScan();
        }
            break;
        case SHM_MSG_SNAP_INFO:
        {
			pCOnvifAdpter->GetSnapUrlInfo((ONVIF_SNAP_INFO_TYPE *)pvRecvData,(char *)pvData);
            s32RetValue = sizeof(ONVIF_SNAP_INFO_TYPE);
        }
            break;
        case SHM_MSG_ALARM_INFO:
        {
            ONVIF_ALARM_INFO_TYPE *pstAlarmInfo = (ONVIF_ALARM_INFO_TYPE *)pvRecvData;      
            pstAlarmInfo->alarmType = ONVIF_ALARM_MOTION;
            s32RetValue = sizeof(ONVIF_ALARM_INFO_TYPE);
        }
            break;
        case SHM_MSG_COLOR_OPTIONS_INFO:
        {
            pCOnvifAdpter->GetImageRange((ONVIF_COLOR_OPTIONS_INFO_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_COLOR_OPTIONS_INFO_TYPE);
        }
            break;
        case SHM_MSG_MUTICAST_CONTROL_INFO:
        {
            s32RetValue = sizeof(ONVIF_MUTICAST_INFO_TYPE);
        }
            break;
        case SHM_MSG_LOG_INFO:
        {
            ONVIF_LOG_ITEM_INFO_TYPE *pstLogInfo = (ONVIF_LOG_ITEM_INFO_TYPE *)pvRecvData;      
            rs_strcpy_s(pstLogInfo->event, sizeof(pstLogInfo->event), "test log");
            rs_strcpy_s(pstLogInfo->time, sizeof(pstLogInfo->time),"2000/11/11 8:50:66");
            pstLogInfo++;
            rs_strcpy_s(pstLogInfo->event, sizeof(pstLogInfo->event),"system log");
            rs_strcpy_s(pstLogInfo->time, sizeof(pstLogInfo->time),"2014/07/05 8:50:66");
            s32RetValue = sizeof(ONVIF_LOG_ITEM_INFO_TYPE) * 2;
        }
            break;
        case SHM_MSG_RTSP_URL_INFO:
        {
            pCOnvifAdpter->GetStreamUri((ONVIF_RTSP_URL_INFO_TYPE *)pvRecvData, (ONVIF_RTSP_URL_INFO_TYPE *)pvData);
            s32RetValue = sizeof(ONVIF_RTSP_URL_INFO_TYPE);         
        }
            break;
        case SHM_MSG_MOTION_CONFIG_INFO:
        {
            pCOnvifAdpter->GetMotionConfig((ONVIF_MOTION_CONFIG_TYPE *)pvRecvData,*(RS_S32 *)pvData);
            s32RetValue = sizeof(ONVIF_MOTION_CONFIG_TYPE);
        }
            break;
        case SHM_MSG_VIDEO_ENCODE2_OPTIONS_INFO:
        {            
        	s32RetValue = pCOnvifAdpter->GetVideoStreamRange2((ONVIF_VIDEO_ENCODE_OPTIONS_TYPE *)pvRecvData, *(RS_S32 *)pvData);        
		}
            break;
        case SHM_MSG_OSD_CFG_INFO:
        {
            pCOnvifAdpter->GetOsdInfo((ONVIF_OSD_CFG_INFO_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_OSD_CFG_INFO_TYPE);
        }
            break;
        case SHM_MSG_REPLAY_URL_INFO:
        {
            pCOnvifAdpter->GetUrl((ONVIF_REPLAY_URI_INFO_TYPE *)pvRecvData,*(RS_S32 *)pvData);
            s32RetValue = sizeof(ONVIF_REPLAY_URI_INFO_TYPE);
        }
            break;
        case SHM_MSG_RECORD_TIME_INFO:
        {
            pCOnvifAdpter->GetRecordTime((ONVIF_RECORD_TIME_INFO_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_RECORD_TIME_INFO_TYPE);
        }
            break;
        case SHM_MSG_RECORD_TIME_SET_INFO:
        {
            pCOnvifAdpter->GetSometimeRecordTime((ONVIF_RECORD_TIME_SET_INFO *)pvRecvData, (ONVIF_RECORD_TIME_INFO_TYPE *)pvData);
            s32RetValue = sizeof(ONVIF_RECORD_TIME_SET_INFO);
        }
            break;
        case SHM_MSG_RECORDJOB_CFG_TYPE_INFO:
        {
            pCOnvifAdpter->GetRecordConfig((ONVIF_RECORDJOB_CFG_INFO_TYPE *)pvRecvData, *(RS_S32 *)pvData);
            s32RetValue = sizeof(ONVIF_RECORDJOB_CFG_INFO_TYPE);
        }
            break;
        case SHM_MSG_IPC_COMPATIBLE_SDRECORD_INFO:
        {
            pCOnvifAdpter->GetSdRecAbility((ONVIF_IPC_COMPATIBLE_SDRECORD_INFO_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_IPC_COMPATIBLE_SDRECORD_INFO_TYPE);
        }
            break;
        case SHM_MSG_VIDEO_ROTATE_INFO:
        {
            pCOnvifAdpter->GetVideoRotateParam((ONVIF_VIDEO_MAX_AREA_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_VIDEO_MAX_AREA_TYPE);
        }
            break;
        case SHM_MSG_VIDEO_MAX_AREA_INFO:
        {
            pCOnvifAdpter->GetVideoMaxArea((ONVIF_VIDEO_MAX_AREA_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_VIDEO_MAX_AREA_TYPE);
        }
            break;
        case SHM_MSG_ONVIF_RELAY_OUTPUT_INFO:
        {
            s32RetValue = pCOnvifAdpter->GetRelayOutput((ONVIF_RELAY_OUTPUT_TYPE *)pvRecvData);
            //s32RetValue = sizeof(ONVIF_RELAY_OUTPUT_TYPE);
        }
            break;
        case SHM_MSG_ONVIF_DISCOVERY_MODE_INFO:
        {
            pCOnvifAdpter->GetDiscoveryMode((ONVIF_DISCOVERY_MODE_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_DISCOVERY_MODE_TYPE);
        }
            break;
        case SHM_MSG_ONVIF_DEVICE_SCOPE_INFO:
        {
            pCOnvifAdpter->GetDeviceScope((ONVIF_DEVICE_SCOPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_DEVICE_SCOPE);
        }
            break;
        case SHM_MSG_ONVIF_MASK_CFG_INFO:
        {
			RS_S32 s32MaskNum = pCOnvifAdpter->GetMasksInfo((ONVIF_Mask_CFG_INFO_TYPE *)pvRecvData,*(RS_S32 *)pvData);
            s32RetValue = sizeof(ONVIF_Mask_CFG_INFO_TYPE) * s32MaskNum;
        }
            break;
        case SHM_MSG_ONVIF_IPC_CAPALIBITY_INFO:
        {
            pCOnvifAdpter->GetIPCCapability((ONVIF_IPC_Capability_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_IPC_Capability_TYPE);
        }
            break;
        case SHM_MSG_ONVIF_RELAY_INPUT_INFO:
        {
            pCOnvifAdpter->GetRelayInput((ONVIF_RELAY_INPUT_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_RELAY_INPUT_TYPE);
        }
            break;
        case SHM_MSG_AUDIO_OUTPUT_INFO:
        {
            pCOnvifAdpter->GetAudioOutputInfo((ONVIF_AUDIO_OUTPUT_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_AUDIO_OUTPUT_TYPE);
        }
            break;
        case SHM_MSG_AUDIO_OUTPUT_OPTIONS_INFO:
        {
            pCOnvifAdpter->GetAudioOutputOptionInfo((ONVIF_AUDIO_OUTPUT_OPTIONS_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_AUDIO_OUTPUT_OPTIONS_TYPE);
        }
            break;
        case SHM_MSG_METADATA_INFO_INFO:
        {
            pCOnvifAdpter->GetMetadata((ONVIF_METADATA_INFO_TYPE *)pvRecvData);
            s32RetValue = sizeof(ONVIF_METADATA_INFO_TYPE);
        }
            break;
		case SHM_MSG_VIDEO_SOURCE_OPTIONS_INFO:
		{
			pCOnvifAdpter->GetVideoRotateRangeParam((ONVIF_VIDEO_SOURCE_OPTIONS_TYPE *)pvRecvData);
			s32RetValue = sizeof(ONVIF_VIDEO_SOURCE_OPTIONS_TYPE);
		}
			break;
		case SHM_MSG_START_FIRMWARE_UPGRADE_INFO:
		{
			if(RS_SUCCESS == pCOnvifAdpter->GetFWUpgradeinfo((ONVIF_TYPE_INFO_E *)pvData, (ONVIF_START_FIRMWARE_UPGRADE_TYPE *)pvRecvData));
            {
                s32RetValue = sizeof(ONVIF_START_FIRMWARE_UPGRADE_TYPE);
            }
		}
		break;
		case ONVIF_MSG_PRESET_INFO:
		{
			pCOnvifAdpter->GetPresetPointInfo((ONVIF_PRESET_INFO_TYPE *)pvRecvData);
			s32RetValue = sizeof(ONVIF_PRESET_INFO_TYPE);
		}
		break;
		case ONVIF_MSG_PRESET_TOUR_INFO:
		{
			#ifdef __RS_DOME__
			pCOnvifAdpter->GetPresetTour((ONVIF_PRESET_TOUR_INFO_TYPE *)pvRecvData);
			s32RetValue = sizeof(ONVIF_PRESET_TOUR_INFO_TYPE);
			#endif
		}
		break;
		case ONVIF_MSG_RECORD_SEARCH_INFO:
		{
			s32RetValue = pCOnvifAdpter->GetRecordEventList((ONVIF_RECORD_SEARCH_INFO *)pvData, (ONVIF_RECORD_RESULTS_INFO *)pvRecvData);	
		}	
		break;
		case SHM_MSG_MEDIA_ATTRIBUITES:
		{
			
			DEBUG("\033[1m;42;32m ENTER SHM_MSG_MEDIA_ATTRIBUITES \033[0m\n");//lpw
			s32RetValue = pCOnvifAdpter->GetMediaAttributes((time_t *)pvData,(ONVIF_MediaAttributes *)pvRecvData);
			//s32RetValue = sizeof(ONVIF_MediaAttributes);
			s32RetValue = sizeof(ONVIF_RECORDJOB_CFG_INFO_TYPE);
		}
		break;
		case SHM_MSG_MASK_OPTIONS_INFO:
		{
			*(RS_S32 *)pvRecvData = MAX_COVER_NUM;
			s32RetValue = sizeof(int);
		}
		break;
		case SHM_MSG_MAX_RECORDCHNNUM_INFO:
		{
			pCOnvifAdpter->GetRecordCHNNUM((int *)pvRecvData);
            s32RetValue = sizeof(int);
		}
		break;
		case SHM_MSG_IPCTYPE_INFO:
		{	
		#if defined(_SUPPORT_THERMAL_)
			*(RS_S32 *)pvRecvData = IPC_THERMAL;
		#elif defined(__PLATFORM_MTK_SSC369G__)
			*(RS_S32 *)pvRecvData = IPC_FourEye;
		#else
			*(RS_S32 *)pvRecvData = IPC_NORMAL;
		#endif
			s32RetValue = sizeof(int);
		}
		break;
		case SHM_MSG_LINE_DETECTOR_INFO:
		{
			#ifndef __PLATFORM_NT9856X__
			s32RetValue = pCOnvifAdpter->GetLineCrossingCountConfig((ONVIF_CROSSINGS_TYPE *)pvRecvData,*(RS_S32 *)pvData);
			#endif
		}
		break;
		case SHM_MSG_FIELD_DETECTOR_INFO:
		{
			#ifndef __PLATFORM_NT9856X__
			s32RetValue = pCOnvifAdpter->GetFieldDetectionConfig((ONVIF_FIELDS_TYPE *)pvRecvData,*(RS_S32 *)pvData);
			#endif
		}
		break;
		case SHM_MSG_FACE_RECORGNIZE_INFO:
		{
			#ifndef __PLATFORM_NT9856X__
			s32RetValue = pCOnvifAdpter->GetFaceRecorgnizeConfig((ONVIF_FACERECORGNIZE_TYPE *) pvRecvData,*(RS_S32 *)pvData);
			#endif
		}
		break;
		case SHM_MSG_LICENSE_RECORGNIZE_INFO:
		{
			#ifndef __PLATFORM_NT9856X__
			s32RetValue = pCOnvifAdpter->GetLicenseRecorgnizeConfig((ONVIF_LICENSERECORGNIZE_TYPE *) pvRecvData,*(RS_S32 *)pvData);
			#endif
		}
		break;
		case SHM_MSG_PERIMETER_LINE_INFO:
		{
			#ifndef __PLATFORM_NT9856X__
			s32RetValue = pCOnvifAdpter->GetLinedetectionConfig((ONVIF_FIELDS_TYPE *)pvRecvData,*(RS_S32 *)pvData);
			#endif
		}
		break;
		case SHM_MSG_PTZ_STATUS_INFO:
		{
			pCOnvifAdpter->GetPTZStatusInfo((ONVIF_PTZ_SPEED_TYPE *)pvRecvData);
			s32RetValue = sizeof(ONVIF_PTZ_SPEED_TYPE);
		}
		break;
        default:
            DEBUG("type<%d> is not impletion ...", s32Type);
            break;
    }

    return s32RetValue;
}

RS_VOID OnvifParamAdpter::checkOnvifPtzTimeout(RS_S32 timeOut)
{
    do
    {
        if(m_isGetPtzStopCmd)
        {
            m_isGetPtzStopCmd = RS_FALSE;
            return;
        }
        ho::thread::sleep(1000);
    }while(--timeOut);

    if(RS_FALSE == m_isGetPtzStopCmd)
    {
		RunPtzCmd(0,ONVIF_PTZ_STOP, 0, 0, 0, 0);
    }
}

RS_S32 OnvifParamAdpter::msgOnvifProcessSet(RS_S32 s32Type, RS_VOID *pvData, RS_S32 s32Len, RS_VOID *pvRecvData, RS_S32 s32RecvLen)
{
    RS_S32 s32RetValue = 0;

    OnvifParamAdpter *pCOnvifAdpter = OnvifParamAdpter::Instance();

    switch(s32Type)
    {
        case SHM_MSG_VIDEO_ENCODE_INFO:
        {
            ONVIF_VIDEO_ENCODE_TYPE *pstVideoEncodeInfo = (ONVIF_VIDEO_ENCODE_TYPE *)pvData;
            if(RS_SUCCESS == pCOnvifAdpter->SetVideoStreamInfo(pstVideoEncodeInfo, pstVideoEncodeInfo->chno))
            {
                s32RetValue = sizeof(ONVIF_VIDEO_ENCODE_TYPE);
            }
        }
            break;
        case SHM_MSG_AUDIO_ENCODE_INFO:
        {
            if(RS_SUCCESS == pCOnvifAdpter->SetAudioStreamInfo((ONVIF_AUDIO_ENCODE_TYPE *)pvData))
            {
                s32RetValue = sizeof(ONVIF_AUDIO_ENCODE_TYPE);
            }
        }
            break;
        case SHM_MSG_AUDIO_ENCODE_OPTIONS_INFO:
        {
            s32RetValue = sizeof(ONVIF_AUDIO_ENCODE_TYPE);
        }
            break;
        case SHM_MSG_COLOR_INFO:
        {
            if(RS_SUCCESS == pCOnvifAdpter->SetImagingParam((ONVIF_COLOR_INFO_TYPE *)pvData))
            {
                s32RetValue = sizeof(ONVIF_COLOR_INFO_TYPE);
            }
        }
            break;
        case SHM_MSG_USER_INFO:
        {
            if(RS_SUCCESS == pCOnvifAdpter->ModifyUserInfo((ONVIF_USER_INFO_TYPE *)pvData))
            {
                s32RetValue = sizeof(ONVIF_USER_INFO_TYPE);
            }
        }
            break;
        case SHM_MSG_DNS_INFO:
        {
            if(RS_SUCCESS == pCOnvifAdpter->SetNetDnsInfo((ONVIF_NET_CONFIG_INFO_TYPE *)pvData))
            {
                s32RetValue = sizeof(ONVIF_NET_CONFIG_INFO_TYPE);
            }
        }
            break;
        case SHM_MSG_NTP_INFO:
        {
            if(RS_SUCCESS == pCOnvifAdpter->SetNTP((ONVIF_NTP_INFO_TYPE *)pvData))
            {
                s32RetValue = sizeof(ONVIF_NTP_INFO_TYPE);
            }
        }
            break;
        case SHM_MSG_NET_CONFIG_INFO:
        {
            if(RS_SUCCESS == pCOnvifAdpter->NetCfgDelaySet((ONVIF_NET_CONFIG_INFO_TYPE *)pvData))
            {
                s32RetValue = sizeof(ONVIF_NET_CONFIG_INFO_TYPE);
            }
        }
            break;
		
        case SHM_MSG_PTZ_CONTROL_INFO:
        {
       	 	int chnnum = 0;
       		chnnum = *(RS_S32 *)pvRecvData;
			
            ONVIF_PTZ_CONTROL_INFO_TYPE *pstPtzCtlInfo = (ONVIF_PTZ_CONTROL_INFO_TYPE *)pvData;
			if(pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
			{
				pCOnvifAdpter->RunPtzCmd(chnnum,pstPtzCtlInfo->operateType, pstPtzCtlInfo->point, pstPtzCtlInfo->speedX, \
										pstPtzCtlInfo->speedY, pstPtzCtlInfo->zoomSpeed);
			}
			else
			{
				if((pIpcJParmManage().getFuncSwitch()->AutoFocusEnable || \
					pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable) &&
					(pIpcJParmManage().getFuncSwitch()->Box485Enable== RS_FALSE))
				{
					if(pstPtzCtlInfo->operateType == ONVIF_PTZ_ZOOM_IN || pstPtzCtlInfo->operateType == ONVIF_PTZ_ZOOM_OUT || \
						pstPtzCtlInfo->operateType == ONVIF_PTZ_FOCUS_NEAR || pstPtzCtlInfo->operateType == ONVIF_PTZ_FOCUS_FAR)
					{
						MainThread* pCMainthread = MainThread::Instance();
						pCMainthread->m_OnvifPtzCheckCount++;
						if(pCMainthread->m_OnvifPtzCheckCount == 1)
						{
							pCOnvifAdpter->m_isGetPtzStopCmd = RS_FALSE;
							if(pstPtzCtlInfo->timeout)
							{
							#ifdef USE_IOSERVICE_POOL
								m_onvifPtzTimer.stop_timer();
								pCOnvifAdpter->m_isGetPtzStopCmd = RS_FALSE;
								m_onvifPtzTimer.restart_timer((int)(pstPtzCtlInfo->timeout));
							#else
								OnvifService::async_call(std::bind(&OnvifParamAdpter::checkOnvifPtzTimeout, this, pstPtzCtlInfo->timeout));
							#endif
							}
							pCOnvifAdpter->RunPtzCmd(chnnum,pstPtzCtlInfo->operateType, pstPtzCtlInfo->point, pstPtzCtlInfo->speedX, \
												pstPtzCtlInfo->speedY, pstPtzCtlInfo->zoomSpeed);
						}
					}
					else if(pstPtzCtlInfo->operateType == ONVIF_PTZ_STOP)
					{
						pCOnvifAdpter->m_isGetPtzStopCmd = RS_TRUE;
						pCOnvifAdpter->RunPtzCmd(chnnum,pstPtzCtlInfo->operateType, pstPtzCtlInfo->point, pstPtzCtlInfo->speedX, \
												pstPtzCtlInfo->speedY, pstPtzCtlInfo->zoomSpeed);
					}
				}
				else
				{
					if(pstPtzCtlInfo->operateType != ONVIF_PTZ_ZOOM_IN && pstPtzCtlInfo->operateType != ONVIF_PTZ_ZOOM_OUT && \
						pstPtzCtlInfo->operateType != ONVIF_PTZ_FOCUS_NEAR && pstPtzCtlInfo->operateType != ONVIF_PTZ_FOCUS_FAR && \
						pstPtzCtlInfo->operateType != ONVIF_PTZ_STOP)
						{
							pCOnvifAdpter->RunPtzCmd(chnnum,pstPtzCtlInfo->operateType, pstPtzCtlInfo->point, pstPtzCtlInfo->speedX, \
													pstPtzCtlInfo->speedY, pstPtzCtlInfo->zoomSpeed);
						}
				}
				
				#if defined(__PLATFORM_AX620__)
				#ifdef _SUPPORT_RS_FOCUS_
				if(pIpcJParmManage().getFuncSwitch()->SupportRSFocus)
				{
					if(pstPtzCtlInfo->operateType == ONVIF_PTZ_ZOOM_IN || pstPtzCtlInfo->operateType == ONVIF_PTZ_ZOOM_OUT || \
						pstPtzCtlInfo->operateType == ONVIF_PTZ_FOCUS_NEAR || pstPtzCtlInfo->operateType == ONVIF_PTZ_FOCUS_FAR)
					{
						pCOnvifAdpter->RunPtzForAF(pstPtzCtlInfo->operateType, 0, 1);
					}
					else if(pstPtzCtlInfo->operateType == ONVIF_PTZ_STOP)
					{
						pCOnvifAdpter->RunPtzForAF(pstPtzCtlInfo->operateType, 0, 2);
					}
				}
				#endif
				#endif
			}
            s32RetValue = sizeof(ONVIF_PTZ_CONTROL_INFO_TYPE);
        }
            break;
		
        case SHM_MSG_TIME_INFO:
        {
            ONVIF_TIME_INFO_TYPE *pstTimeInfo = (ONVIF_TIME_INFO_TYPE *)pvData;
            pCOnvifAdpter->SetSysDateTime(pstTimeInfo);
            if(pstTimeInfo->InvaidTimezone != 1)
            {
                s32RetValue = sizeof(ONVIF_TIME_INFO_TYPE);
            }
        }
            break;
        case SHM_MSG_FACTORY_SOFT_INFO:
        {
            pCOnvifAdpter->ResetFactory(RS_TRUE);
            s32RetValue = sizeof(ONVIF_FACTORY_DEFAULT_INFO_TYPE);
        }
            break;
		case SHM_MSG_FACTORY_HARD_INFO:
        {
            pCOnvifAdpter->ResetFactory(RS_FALSE);
            s32RetValue = sizeof(ONVIF_FACTORY_DEFAULT_INFO_TYPE);
        }
            break;
        case SHM_MSG_HOST_NAME_INFO:
        {
            if(RS_SUCCESS == pCOnvifAdpter->SetHostName((ONVIF_HOST_NAME_INFO_TYPE *)pvData))
            {
                s32RetValue = sizeof(ONVIF_HOST_NAME_INFO_TYPE);
            }
        }
            break;
        case SHM_MSG_REBOOT_INFO:
        {
            pCOnvifAdpter->RestartOnvifScan();
        }
            break;
        case SHM_MSG_MOTION_CONFIG_INFO:
        {
            if(RS_SUCCESS == pCOnvifAdpter->SetMotionConfig((ONVIF_MOTION_CONFIG_TYPE *)pvData,*(RS_S32 *)pvRecvData))
            {
                s32RetValue = sizeof(ONVIF_MOTION_CONFIG_TYPE);
            }
        }
            break;
        case SHM_MSG_OSD_CFG_INFO:
        {
            if(RS_SUCCESS == pCOnvifAdpter->SetOsdInfo((ONVIF_OSD_CFG_INFO_TYPE *)pvData,*(RS_S32 *)pvRecvData))
            {
                s32RetValue = sizeof(ONVIF_OSD_CFG_INFO_TYPE);
            }
        }
            break;    
        case SHM_MSG_RECORDJOB_CFG_TYPE_INFO:
        {
            if(RS_SUCCESS == pCOnvifAdpter->SetRecordConfig((ONVIF_RECORDJOB_CFG_INFO_TYPE *)pvData))
            {
                s32RetValue = sizeof(ONVIF_RECORDJOB_CFG_INFO_TYPE);
            }
        }
            break;
        case SHM_MSG_VIDEO_ROTATE_INFO:
        {
            if(RS_SUCCESS == pCOnvifAdpter->SetVideoRotateParam((ONVIF_VIDEO_MAX_AREA_TYPE *)pvData))
            {
                s32RetValue = sizeof(ONVIF_VIDEO_MAX_AREA_TYPE);
            }
        }
            break;
        case SHM_MSG_VIDEO_MAX_AREA_INFO:
        {
            if(RS_SUCCESS == pCOnvifAdpter->SetVideoMaxArea((ONVIF_VIDEO_MAX_AREA_TYPE *)pvData))
            {
                s32RetValue = sizeof(ONVIF_VIDEO_MAX_AREA_TYPE);
            }
        }
            break;
        case SHM_MSG_ONVIF_RELAY_OUTPUT_INFO:
        {
            if(RS_SUCCESS == pCOnvifAdpter->SetRelayOutput((ONVIF_RELAY_OUTPUT_TYPE *)pvData))
            {
                s32RetValue = sizeof(ONVIF_RELAY_OUTPUT_TYPE);
            }
        }
            break;
        case SHM_MSG_ONVIF_DISCOVERY_MODE_INFO:
        {
            if(RS_SUCCESS == pCOnvifAdpter->SetDiscoveryMode((ONVIF_DISCOVERY_MODE_TYPE *)pvData))
            {
                s32RetValue = sizeof(ONVIF_DISCOVERY_MODE_TYPE);
            }
        }
            break;
        case SHM_MSG_ONVIF_DEVICE_SCOPE_INFO:
        {
            if(RS_SUCCESS == pCOnvifAdpter->SetDeviceScope((ONVIF_DEVICE_SCOPE *)pvData))
            {
                s32RetValue = sizeof(ONVIF_DEVICE_SCOPE);
            }
        }
            break;
        case SHM_MSG_ONVIF_MASK_CFG_INFO:
        {
            if(RS_SUCCESS == pCOnvifAdpter->SetMasksInfo((ONVIF_Mask_CFG_INFO_TYPE *)pvData,*(RS_S32 *)pvRecvData))
            {
                s32RetValue = sizeof(ONVIF_Mask_CFG_INFO_TYPE);
            }
        }
            break;
        case SHM_MSG_ONVIF_RELAY_INPUT_INFO:
        {
            if(RS_SUCCESS == pCOnvifAdpter->SetRelayInput((ONVIF_RELAY_INPUT_TYPE *)pvData))
            {
                s32RetValue = sizeof(ONVIF_RELAY_INPUT_TYPE);
            }
        }
            break;
        case SHM_MSG_ONVIF_START_MULTICAST_INFO:
        {
           	/*if(RS_SUCCESS == pCOnvifAdpter->StartMulticast((ONVIF_MULTICAST_STREAM_TYPE *)pvData))
            {
                s32RetValue = sizeof(ONVIF_MULTICAST_STREAM_TYPE);
            }*/
        }
            break;
        case SHM_MSG_ONVIF_STOP_MULTICAST_INFO:
        {
            /*if(RS_SUCCESS == pCOnvifAdpter->StopMulticast(*(RS_U8 *)pvData))
            {
                s32RetValue = sizeof(RS_S32);
            }*/
        }
            break;
        case SHM_MSG_AUDIO_OUTPUT_INFO:
        {
            if(RS_SUCCESS == pCOnvifAdpter->SetAudioOutputInfo((ONVIF_AUDIO_OUTPUT_TYPE *)pvData))
            {
                s32RetValue = sizeof(ONVIF_AUDIO_OUTPUT_TYPE);
            }
        }
            break;
        case SHM_MSG_METADATA_INFO_INFO:
        {
            if(RS_SUCCESS == pCOnvifAdpter->SetMetadata((ONVIF_METADATA_INFO_TYPE *)pvData))
            {
                s32RetValue = sizeof(ONVIF_METADATA_INFO_TYPE);
            }
        }
            break;
		case ONVIF_MSG_PRESET_INFO:
        {
			DEBUG("");
			pCOnvifAdpter->SetPresetPointInfo((PRESET_ITEM_TYPE *)pvData);
            s32RetValue = sizeof(PRESET_ITEM_TYPE);
        }
            break;
		case SHM_MSG_SYNCHRONIZATION_POINT_INFO:
		{
			 DEBUG("pvData = %s", pvData);
			 if(pvData != NULL)
			 {
				pCOnvifAdpter->SetSynchronizationPoint((ONVIF_RTSP_URL_INFO_TYPE *)pvData);
				s32RetValue = sizeof(ONVIF_RTSP_URL_INFO_TYPE);
			 }			
		}
			break;
		case SHM_MSG_LINE_DETECTOR_INFO:
    	{
    		if(!pIpcJParmManage().getFuncSwitch()->CGJFlag)
			{
    		if(s32Len == sizeof(int))
    		{
    			if(pvData != NULL)
			 	{
					pCOnvifAdpter->setLinecrossingCountsensitive(*((int *)pvData),*(RS_S32 *)pvRecvData);
    			}
			}
			else
			{
		    	if(RS_SUCCESS == pCOnvifAdpter->setLinecrossingCountconfig((ONVIF_CROSSING_TYPE*)pvRecvData, s32RecvLen))
		        {
		            s32RetValue = s32RecvLen;//sizeof(ONVIF_USER_INFO_TYPE);
		        }
			}
			}
			break;
		}
		case SHM_MSG_FIELD_DETECTOR_INFO:
    	{
    		if(!pIpcJParmManage().getFuncSwitch()->CGJFlag)
			{
    		if(s32Len == sizeof(int))
    		{
    			if(pvData != NULL)
			 	{
					pCOnvifAdpter->setFieldetectionSensitive(*((int *)pvData),*(RS_S32 *)pvRecvData);
    			}
			}
			else
			{
				if(RS_SUCCESS == pCOnvifAdpter->setFieldetectionConfig((ONVIF_FIELD_TYPE*)pvRecvData, s32RecvLen))
		        {
		            s32RetValue = s32RecvLen;//sizeof(ONVIF_USER_INFO_TYPE);
		        }
			}
			}
			break;
		}
		case SHM_MSG_FACE_RECORGNIZE_INFO:
		{
			if(!pIpcJParmManage().getFuncSwitch()->CGJFlag)
			{
			pCOnvifAdpter->SetFacerecorgnizeConfig((ONVIF_FACERECORGNIZE_TYPE *) pvRecvData, s32RecvLen);
			s32RetValue = sizeof(ONVIF_FACERECORGNIZE_TYPE);
			}
		}
			break;
		case SHM_MSG_LICENSE_RECORGNIZE_INFO:
		{
			if(!pIpcJParmManage().getFuncSwitch()->CGJFlag)
			{
			pCOnvifAdpter->SetLicenserecorgnizeConfig((ONVIF_LICENSERECORGNIZE_TYPE *) pvRecvData, s32RecvLen);
			s32RetValue = sizeof(ONVIF_LICENSERECORGNIZE_TYPE);
			}
		}
			break;
		case SHM_MSG_PERIMETER_LINE_INFO:
    	{
			if(!pIpcJParmManage().getFuncSwitch()->CGJFlag)
			{
	    		if(s32Len == sizeof(int))
	    		{
					if(pvData != NULL)
					{
						pCOnvifAdpter->setLinedetectionSensitive(*((int *)pvData), *(RS_S32 *)pvRecvData);
					}
				}
				else
				{
			    	if(RS_SUCCESS == pCOnvifAdpter->setLinedetectionConfig((ONVIF_FIELD_TYPE*)pvData, *(RS_S32 *)pvRecvData))
			        {
			            s32RetValue = s32RecvLen;
			        }
				}
			}
		}
			break;
        default:
            DEBUG("type<%d> is not impletion ...", s32Type);
            break;
    }

    return s32RetValue;
}

RS_S32 OnvifParamAdpter::msgOnvifProcessInsert(RS_S32 s32Type, RS_VOID *pvData, RS_S32 s32Len, RS_VOID *pvRecvData, RS_S32 s32RecvLen)
{
    RS_S32 s32RetValue = 0;

    OnvifParamAdpter *pCOnvifAdpter = OnvifParamAdpter::Instance();

    switch(s32Type)
    {
        case SHM_MSG_USER_INFO:
        {
            if(RS_SUCCESS == pCOnvifAdpter->CreateUserInfo((ONVIF_USER_INFO_TYPE *)pvData))
            {
                s32RetValue = sizeof(ONVIF_USER_INFO_TYPE);
            }
			
			 break;
        }
		case ONVIF_MSG_RECORD_SEARCH_INFO:
		{		
			if(s32Len == (int)sizeof(ONVIF_RECORD_SEARCH_INFO))
			{
				if (pvData == NULL)
					return RS_FAILURE;

				ONVIF_RECORD_SEARCH_INFO *orst = (ONVIF_RECORD_SEARCH_INFO *)pvData;
				if(onvif_record_serach::create(*orst))
					return RS_FAILURE;

			}
			return RS_SUCCESS;

			break;
			
		}
		case ONVIF_MSG_PRESET_TOUR_INFO:
		{
			#ifdef __RS_DOME__
			if(RS_SUCCESS == pCOnvifAdpter->CreatePresetTour(pvRecvData, s32RecvLen))
            {
                s32RetValue = s32RecvLen;
            }
			#endif
		}
			break;
        default:
            DEBUG("type<%d> is not impletion ...", s32Type);
            break;
    }

    return s32RetValue;
}

RS_S32 OnvifParamAdpter::msgOnvifProcessModify(RS_S32 s32Type, RS_VOID *pvData, RS_S32 s32Len, RS_VOID *pvRecvData, RS_S32 s32RecvLen)
{
    RS_S32 s32RetValue = 0;
	OnvifParamAdpter *pCOnvifAdpter = OnvifParamAdpter::Instance();

    switch(s32Type)
    {
		case ONVIF_MSG_PRESET_TOUR_INFO:
			{
				#ifdef __RS_DOME__
				if(RS_SUCCESS == ModifyPresetTour((ONVIF_PRESET_TOUR_TYPE *)pvData))
				{
					s32RetValue = sizeof(ONVIF_PRESET_TOUR_TYPE);
				}
				#endif
			}
			break;
    	case SHM_MSG_LINE_DETECTOR_INFO:
    	{
    		#ifndef __PLATFORM_NT9856X__
	    	if(RS_SUCCESS == pCOnvifAdpter->setLinecrossingCountconfig((ONVIF_CROSSING_TYPE*)pvRecvData, s32RecvLen))
	        {
	            s32RetValue = s32RecvLen;//sizeof(ONVIF_USER_INFO_TYPE);
	        }
	        #endif
			break;
		}
		case SHM_MSG_FIELD_DETECTOR_INFO:
    	{
    		#ifndef __PLATFORM_NT9856X__
	    	if(RS_SUCCESS == pCOnvifAdpter->setFieldetectionConfig((ONVIF_FIELD_TYPE*)pvRecvData, s32RecvLen))
	        {
	            s32RetValue = s32RecvLen;//sizeof(ONVIF_USER_INFO_TYPE);
	        }
	        #endif
			break;
		}
        default:
            DEBUG("type<%d> is not impletion ...", s32Type);
            break;
    }

    return s32RetValue;
}

RS_S32 OnvifParamAdpter::msgOnvifProcessDelete(RS_S32 s32Type, RS_VOID *pvData, RS_S32 s32Len, RS_VOID *pvRecvData, RS_S32 s32RecvLen)
{
    RS_S32 s32RetValue = 0;

    OnvifParamAdpter *pCOnvifAdpter = OnvifParamAdpter::Instance();

    switch(s32Type)
    {
        case SHM_MSG_USER_INFO:
        {
            if(RS_SUCCESS == pCOnvifAdpter->DelUserInfo((ONVIF_USER_INFO_TYPE *)pvData))
            {
                s32RetValue = sizeof(ONVIF_USER_INFO_TYPE);
            }
			break;
        }
		case ONVIF_MSG_PRESET_INFO:
        {
        	 DEBUG("pvData = %p", pvData);
			 if(pvData != NULL)
			 {
			 	 if(RS_SUCCESS == pCOnvifAdpter->DelPresetPoint((char *)pvData))
	            {
	                s32RetValue = sizeof(ONVIF_USER_INFO_TYPE);
	            }
			 }
			 
			  break;
        }
		case ONVIF_MSG_RECORD_SEARCH_INFO:
		{
			std::string token = std::string((char *)pvData, s32Len);
			time_t *endpoint = (time_t *)pvRecvData;
			if(onvif_record_serach::delete_token(token.c_str(), endpoint))
			    return RS_FAILURE;
			break;
		}
#ifndef __PLATFORM_MTK_SSC335X__
		case SHM_MSG_MOTION_CONFIG_INFO:
		{
			if(RS_SUCCESS == pCOnvifAdpter->DelMotionConfig((ONVIF_MOTION_CONFIG_TYPE *)pvData))
			{
				s32RetValue = sizeof(ONVIF_MOTION_CONFIG_TYPE);
			}
		}
			break;
#endif
		case ONVIF_MSG_PRESET_TOUR_INFO:
		{
			#ifdef __RS_DOME__
			if(RS_SUCCESS == pCOnvifAdpter->DelPreseTourLine((char*)pvData))
			{
				s32RetValue = RS_SUCCESS;
			}
			#endif
		}
			break;
		case SHM_MSG_ANALYTICS_INFO:
		{
			if(RS_SUCCESS == pCOnvifAdpter->DelIntMembers((char **)pvRecvData, s32RecvLen, *(RS_S32 *)pvRecvData))
            {
                s32RetValue = s32RecvLen;//sizeof(ONVIF_USER_INFO_TYPE);
            }
		}
			break;
        default:
            DEBUG("type<%d> is not impletion ...", s32Type);
            break;
    }

    return s32RetValue;
}

RS_S32 OnvifParamAdpter::msgOnvifProcessControl(RS_S32 s32Type, RS_VOID *pvData, RS_S32 s32Len, RS_VOID *pvRecvData, RS_S32 s32RecvLen)
{
    RS_S32 s32RetValue = 0;

    OnvifParamAdpter *pCOnvifAdpter = OnvifParamAdpter::Instance();

    switch(s32Type)
    {
        case SHM_MSG_REBOOT_INFO:
        {
            pCOnvifAdpter->RestartOnvifScan();
        }
            break;
		case ONVIF_MSG_PRESET_INFO:
		{
			pCOnvifAdpter->GotoPresetPoint((PRESET_ITEM_TYPE *)pvData);
		}
			break;
		case ONVIF_MSG_PRESET_TOUR_INFO:
		{
			#ifdef __RS_DOME__
			char **p = (char**)pvData;
			int *o = (int*)pvRecvData;
			DEBUG("\033[1;31;40m<%s>(%d)[lwk][----operation=%d-s32RecvLen=%d-pvRecvData=%p-]\033[0m\n", __func__, __LINE__,*o,s32RecvLen,pvRecvData);
			pCOnvifAdpter->OperatePresetTour(*p, *o);
			#endif
		}
			break;
        default:
            DEBUG("type<%d> is not impletion ...", s32Type);
            break;
    }

    return s32RetValue;
}
#ifndef MAX_TOURLINE_NUM
#define MAX_TOURLINE_NUM 4
#endif
#ifdef __RS_DOME__
RS_S32 OnvifParamAdpter::InitPresetTourMap()
{
	if(m_tokenTourMap.empty())
	{
		//const IpcSysJsonPara::PTZ_INFO_S *pHkPtzParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PTZ_INFO_S>(IpcSysJsonPara::TYPE_HK_PTZ_INFO);
		const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
		GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
		//const IpcSysJsonPara::DomeParam_t* stDomeParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::DomeParam_t>(IpcSysJsonPara::TYPE_PTZ);
		const IpcSysJsonPara::DomeParam_t* stDomeParam = NULL;
		GetStructPtrM(stDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
		for (size_t i = 0; i < MAX_TOURLINE_NUM; i++)
		{
			bool bneed = false;
			m_MapToken[i] = RS_FALSE;
			for(size_t j = 0; j < 32; ++j)
			{
				if(stDomeParam->stDomeTourParam.u8Trace[i][j] != 0 && stDomeParam->stDomeTourParam.u8Trace[i][j] <= 255)
				{
					bneed = true;
					break;
				}
			}
			/* code */
			if(bneed)
			{
				char buf[32] = {};
				ONVIF_PRESET_TOUR_TYPE stOnvifPresetTour = {};
				rs_sprintf_s(buf, sizeof(buf), "%d", i + 1);
				stOnvifPresetTour.auto_start = false;
				rs_sprintf_s(stOnvifPresetTour.name, sizeof(stOnvifPresetTour.name), "Tour%d", i + 1);
				stOnvifPresetTour.state = 0;
				rs_strcpy_s(stOnvifPresetTour.token, sizeof(stOnvifPresetTour.token), buf);
				for(size_t j = 0; j < 32; ++j)
				{
					if(stDomeParam->stDomeTourParam.u8Trace[i][j] != 0 && stDomeParam->stDomeTourParam.u8Trace[i][j] <= 255)
					{
						PRESET_ITEM_TYPE stPresetItem{};
						rs_sprintf_s(stPresetItem.token, sizeof(stPresetItem.token), "%d", stDomeParam->stDomeTourParam.u8Trace[i][j]);
						rs_strcpy_s(stPresetItem.name, sizeof(stPresetItem.name)pHkPtzParam->preset_point[stDomeParam->stDomeTourParam.u8Trace[i][j]].name);
						DEBUG("\033[1;31;40m<%s>(%d)[lwk][--stPresetItem.token=%s-----]\033[0m\n", __func__, __LINE__,stPresetItem.token);
						stPresetItem.speed = ONVIF_PTZ_SPEED_TYPE{  (float)pHkPtzParam->preset_point[stDomeParam->stDomeTourParam.u8Trace[i][j]].panPos,
																	(float)pHkPtzParam->preset_point[stDomeParam->stDomeTourParam.u8Trace[i][j]].tiltPos,
																	(float)pHkPtzParam->preset_point[stDomeParam->stDomeTourParam.u8Trace[i][j]].zoomPos,
																	(float)pHkPtzParam->preset_point[stDomeParam->stDomeTourParam.u8Trace[i][j]].focusPos};
						stPresetItem.stay_time = stDomeParam->stDomeTourParam.u8TraceInterval;
						stOnvifPresetTour.presets.push_back(stPresetItem);
						bneed = true;
					}
				}
				DEBUG("\033[1;31;40m<%s>(%d)[lwk][-------]\033[0m\n", __func__, __LINE__);
				m_tokenTourMap.insert(std::pair<string, ONVIF_PRESET_TOUR_TYPE>(string(buf), stOnvifPresetTour));
				m_MapToken[i] = RS_TRUE;
			}
		}
	}
	DEBUG("InitOnvif map!!");
	return RS_SUCCESS;
	
}


RS_S32 OnvifParamAdpter::CreatePresetTour(RS_VOID *pvRecvData, size_t s32RecvLen)
{DEBUG("\033[1;31;40m<%s>(%d)[lwk][-------]\033[0m\n", __func__, __LINE__);
	if(!pvRecvData)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}

	rs_memset_s(pvRecvData, s32RecvLen, 0, s32RecvLen);

	//const IpcSysJsonPara::DomeParam_t* pstDomeParam =  pIpcJParmManage().GetStructPtr<IpcSysJsonPara::DomeParam_t>(IpcSysJsonPara::TYPE_PTZ);
	const IpcSysJsonPara::DomeParam_t* pstDomeParam = NULL;
	GetStructPtrM(pstDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
	int idleid = 0;
	for(size_t i = 0; i < 4; i++)
	{
		if(m_MapToken[i] == RS_FALSE)
		{
			idleid = i + 1;
			break;
		}
	}
DEBUG("\033[1;31;40m<%s>(%d)[lwk][--aaaaaaddddd-idleid=%d----]\033[0m\n", __func__, __LINE__,idleid);
	if(idleid >= 1 && idleid <= MAX_TOURLINE_NUM)
	{
		rs_memset_s((char*)pvRecvData, s32RecvLen, 0, s32RecvLen);
		rs_sprintf_s((char*)pvRecvData, s32RecvLen, "%d", idleid);
		string Transfer((char*)pvRecvData);
#if 1
		ONVIF_PRESET_TOUR_TYPE stOnvifPresetTour{};
		stOnvifPresetTour.auto_start = false;
		rs_sprintf_s(stOnvifPresetTour.name, sizeof(stOnvifPresetTour.name), "Tour%d", idleid);
		stOnvifPresetTour.presets.clear();
		stOnvifPresetTour.state = 0;
		rs_strcpy_s(stOnvifPresetTour.token, sizeof(stOnvifPresetTour.token) ,Transfer.c_str());
		//if(idleid < MAX_TOURLINE_NUM)
		{
			//const IpcSysJsonPara::PTZ_INFO_S *pHkPtzParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PTZ_INFO_S>(IpcSysJsonPara::TYPE_HK_PTZ_INFO);
			const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
			GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
			//const IpcSysJsonPara::DomeParam_t* stDomeParam =  pIpcJParmManage().GetStructPtr<IpcSysJsonPara::DomeParam_t>(IpcSysJsonPara::TYPE_PTZ);
			const IpcSysJsonPara::DomeParam_t* stDomeParam = NULL;
			GetStructPtrM(stDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
			DEBUG("\033[1;31;40m<%s>(%d)[lwk][---idleid=%d----]\033[0m\n", __func__, __LINE__,idleid);
			int pos = idleid - 1;
			for(size_t j = 0; j < 32; ++j)
			{
				if(stDomeParam->stDomeTourParam.u8Trace[pos][j] != 0 && stDomeParam->stDomeTourParam.u8Trace[pos][j] <= 255)
				{
					PRESET_ITEM_TYPE stPresetItem{};
					rs_sprintf_s(stPresetItem.token, sizeof(stPresetItem.token), "%d", stDomeParam->stDomeTourParam.u8Trace[pos][j]);
					DEBUG("\033[1;31;40m<%s>(%d)[lwk][---set-point=%s----]\033[0m\n", __func__, __LINE__,stPresetItem.token);
					rs_strcpy_s(stPresetItem.name, sizeof(stPresetItem.name), pHkPtzParam->preset_point[stDomeParam->stDomeTourParam.u8Trace[pos][j]].name);
					stPresetItem.speed = ONVIF_PTZ_SPEED_TYPE{  (float)pHkPtzParam->preset_point[stDomeParam->stDomeTourParam.u8Trace[pos][j]].panPos,
																(float)pHkPtzParam->preset_point[stDomeParam->stDomeTourParam.u8Trace[pos][j]].tiltPos,
																(float)pHkPtzParam->preset_point[stDomeParam->stDomeTourParam.u8Trace[pos][j]].zoomPos,
																(float)pHkPtzParam->preset_point[stDomeParam->stDomeTourParam.u8Trace[pos][j]].focusPos};
					stPresetItem.stay_time = stDomeParam->stDomeTourParam.u8TraceInterval;
					stOnvifPresetTour.presets.push_back(std::move(stPresetItem));
				}
			}
		}
		m_tokenTourMap.insert(std::pair<string, ONVIF_PRESET_TOUR_TYPE>(Transfer, stOnvifPresetTour));
		m_MapToken[idleid - 1] = RS_TRUE;
#endif
		DEBUG("token generation success! is [%s]\n",Transfer.c_str());

	}
	else
	{
		return RS_FAILURE;
	}

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::DelPreseTourLine(char *pPresetTourToken)
{
	DEBUG("token pPresetTourToken=%s! ]\n",pPresetTourToken);
	if(!pPresetTourToken)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}

	string tokenstr(pPresetTourToken);
	if(tokenstr.empty())
	{
		DEBUG("tokenstr null!!");
		return RS_FAILURE;
	}

	auto it = m_tokenTourMap.find(tokenstr);
	if(it == m_tokenTourMap.end())
	{
		DEBUG("empty map null!!");
		return RS_FAILURE;
	}

	int id = atoi(pPresetTourToken) - 1;
	m_MapToken[id] = RS_FALSE;

	m_tokenTourMap.erase(it);

	IpcSysJsonPara::DomeParam_t stDomeParam{};
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);
	rs_memset_s(stDomeParam.stDomeTourParam.u8Trace[id], sizeof(stDomeParam.stDomeTourParam.u8Trace[id]), 0, sizeof(stDomeParam.stDomeTourParam.u8Trace[id]));
	stDomeParam.stDomeTourParam.u8TraceInterval = 20;//15
	stDomeParam.stDomeTourParam.u8TraceState = 0;
	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, false);
	stopPresetTour();
	return RS_TRUE;
}


RS_S32 OnvifParamAdpter::ModifyPresetTour(ONVIF_PRESET_TOUR_TYPE *pvData)
{
	if(!pvData)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}
DEBUG("\033[1;31;40m<%s>(%d)[lwk][-11--pvData->token=%s----]\033[0m\n", __func__, __LINE__,pvData->token);
	string tokenstr(pvData->token);
	if(tokenstr.empty())
	{
		DEBUG("tokenstr null!!");
		return RS_FAILURE;
	}

	auto it = m_tokenTourMap.find(tokenstr);
	if(it == m_tokenTourMap.end())
	{
		DEBUG("empty map null!!");
		return RS_FAILURE;
	}
	ONVIF_PRESET_TOUR_TYPE& stSrcOnvifPresetTour = it->second;
	//rs_memset_s(stSrcOnvifPresetTour.name, sizeof(stSrcOnvifPresetTour.name), 0 , sizeof(stSrcOnvifPresetTour.name))
	//strcpy(stSrcOnvifPresetTour.name, pvData->name);
	// stSrcOnvifPresetTour.presets = pvData->presets;
	// stSrcOnvifPresetTour.auto_start = pvData->auto_start;
	//stSrcOnvifPresetTour.state = pvData->state;
	stSrcOnvifPresetTour.state = 0;
	/*clear*/

	if(!pvData->presets.empty())
	{
		int i = 0;
		int id = atoi(stSrcOnvifPresetTour.token) - 1;
		IpcSysJsonPara::DomeParam_t stDomeParam{};
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);
		DomeRsOnvifInfo_T clearTrace{};
		rs_memset_s(stDomeParam.stDomeTourParam.u8Trace[id], sizeof(stDomeParam.stDomeTourParam.u8Trace[id]), 0, sizeof(stDomeParam.stDomeTourParam.u8Trace[id]));
		clearTrace.SpeedOrIndex = 0;
		clearTrace.lineSpeed = id+1;
		clearTrace.curiseMode = 4;
		CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_CTRL_TOUR_DELETE, &clearTrace);
		usleep(200 * 1000);
	DEBUG("\033[1;31;40m<%s>(%d)[lwk][---444--pvData->presets.size()=%d--]\033[0m\n", __func__, __LINE__,pvData->presets.size());

		stSrcOnvifPresetTour.presets.swap(pvData->presets);
		// for(auto point : pvData->presets)
		// {
		// 	stSrcOnvifPresetTour.presets.push_back(point);
		// }
		//stSrcOnvifPresetTour.presets.push_back(pvData->presets.back());

		for(auto item : stSrcOnvifPresetTour.presets)
		{
			DEBUG("\033[1;31;40m<%s>(%d)[lwk][---set=%s----]\033[0m\n", __func__, __LINE__,item.token);
			stDomeParam.stDomeTourParam.u8Trace[id][i++] = atoi(item.token);
			// DomeRsOnvifInfo_T addTrace{};

			
			
			// addTrace.lineSpeed = id+1;
			// addTrace.curiseMode = 4;
			// CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_CTRL_TOUR_ADD_PRESET, &addTrace);
			// usleep(200 * 1000);
		}
		stDomeParam.stDomeTourParam.u8TraceInterval = 20;//15
		stDomeParam.stDomeTourParam.u8TraceState = 0;
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, true);
	}
	else
	{
		int id = atoi(stSrcOnvifPresetTour.token) - 1;
		IpcSysJsonPara::DomeParam_t stDomeParam{};
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);
		DomeRsOnvifInfo_T clearTrace{};
		rs_memset_s(stDomeParam.stDomeTourParam.u8Trace[id], sizeof(stDomeParam.stDomeTourParam.u8Trace[id]), 0, sizeof(stDomeParam.stDomeTourParam.u8Trace[id]));
		stSrcOnvifPresetTour.presets.swap(pvData->presets);
		stDomeParam.stDomeTourParam.u8TraceInterval = 20;//15
		stDomeParam.stDomeTourParam.u8TraceState = 0;
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, true);
	}
	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::OperatePresetTour(char *pPresetTourToken, int operation)
{DEBUG("\033[1;31;40m<%s>(%d)[lwk][---pPresetTourToken=%s--operation=%d--]\033[0m\n", __func__, __LINE__,pPresetTourToken,operation);
	if(!pPresetTourToken)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}

	string tokenstr(pPresetTourToken);
	if(tokenstr.empty())
	{
		DEBUG("tokenstr null!!");
		return RS_FAILURE;
	}

	auto it = m_tokenTourMap.find(tokenstr);
	if(it == m_tokenTourMap.end())
	{
		DEBUG("empty map null!!");
		return RS_FAILURE;
	}

	ONVIF_PRESET_TOUR_TYPE& stSrcOnvifPresetTour = it->second;
	int id = atoi(pPresetTourToken);
	if(id < 0)
	{
		DEBUG("id err!!");
		return RS_FAILURE;
	}

	if(operation == PTZPresetTourOperation__Start)
	{
		DomeRsOnvifInfo_T PtzCtrlInfo {};
		IpcSysJsonPara::PTZ_INFO_S pPtzParam{};
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
		IpcSysJsonPara::PtzScheduleSet_t pPtzScheduleParam{};
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET, pPtzScheduleParam);
		IpcSysJsonPara::DomeParam_t stDomeParam{};
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);
		stSrcOnvifPresetTour.state = 1;
		
		
		// DomeRsOnvifInfo_T addTrace = {0};
		// for( auto item : stSrcOnvifPresetTour.presets)
		// {
		
		
		// 	addTrace.lineSpeed = id+1;
		// 	addTrace.curiseMode = 4;
		// 	CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_CTRL_TOUR_ADD_PRESET, &addTrace);
		
		// }
		PtzCtrlInfo.lineSpeed = id;
		PtzCtrlInfo.SpeedOrIndex = id;
		PtzCtrlInfo.curiseTime = stDomeParam.stDomeTourParam.u8TraceInterval;
		stDomeParam.stDomeTourParam.u8TraceState = id - 1;

		int s32Index = PtzCtrlInfo.SpeedOrIndex - 1;
		int s32Speed = PtzCtrlInfo.SpeedOrIndex - 1;
		int s32Time = PtzCtrlInfo.curiseTime;

		PtzCtrlInfo.lineSpeed = id;
		PtzCtrlInfo.SpeedOrIndex = id;

		if (CIntfDomeManage::Instance()->IsBeltTimesCanUse() != true)
		{
			pPtzParam.currentCruiseMode = PTZ_MODE_TOUR;
		}
		else
		{
			DEBUG("IsBeltTimesCanUse over!!");
			return RS_FAILURE;
		}

		pPtzScheduleParam.TourRecoverflag = s32Speed;
		pPtzScheduleParam.ScheduleTourWayFlag = s32Speed;
		pPtzScheduleParam.Interval_time[s32Speed - 1] = (BYTE)s32Time;
		pPtzScheduleParam.RecoverPtzFlag = 5;

		DomeRsOnvifInfo_T clearTrace{};
		clearTrace.SpeedOrIndex = 0;
		clearTrace.lineSpeed = id;
		clearTrace.curiseMode = 4;

		CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_CTRL_TOUR_DELETE, &clearTrace);
		usleep(500 * 1000);
DEBUG("\033[1;31;40m<%s>(%d)[lwk][---stSrcOnvifPresetTour.presets=%d----]\033[0m\n", __func__, __LINE__,stSrcOnvifPresetTour.presets.size());
		for(auto item : stSrcOnvifPresetTour.presets)
		{
			DEBUG("\033[1;31;40m<%s>(%d)[lwk][--id=%d-set=%s----]\033[0m\n", __func__, __LINE__,id,item.token);
			DomeRsOnvifInfo_T addTrace{};
			
			addTrace.SpeedOrIndex = atoi(item.token); 
			addTrace.lineSpeed = id;
			addTrace.curiseMode = 4;
			CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_CTRL_TOUR_ADD_PRESET, &addTrace);
			usleep(200 * 1000);
		}

		CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_CTRL_TOUR_START, &PtzCtrlInfo);

		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, false); 
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET, pPtzScheduleParam, false);  
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);  
	}
	else
	{
		stSrcOnvifPresetTour.state = 0;
		stopPresetTour();
	}

	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::stopPresetTour()
{
	IpcSysJsonPara::PTZ_INFO_S pPtzParam = {};
	IpcSysJsonPara::DomeParam_t stDomeParam = {};
	IpcSysJsonPara::PtzScheduleSet_t pPtzScheduleParam = {};
	DomeRsOnvifInfo_T PtzCtrlInfo = {};
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET, pPtzScheduleParam);
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);

	stDomeParam.stDomeTourParam.u8TraceState = 0;
	pPtzScheduleParam.RecoverPtzFlag = 0;
	pPtzParam.currentCruiseMode = PTZ_NO_CRUISE;

	CIntfDomeManage::Instance()->CtrPtzMode(DOME_ONVIF_PTZ_CTRL_TOUR_STOP, &PtzCtrlInfo);
	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, false);  
	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET, pPtzScheduleParam, false);  
	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);  
	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::updatePresetTour()
{
	//const IpcSysJsonPara::PTZ_INFO_S *pHkPtzParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PTZ_INFO_S>(IpcSysJsonPara::TYPE_HK_PTZ_INFO);
	const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
	GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
	//const IpcSysJsonPara::DomeParam_t* stDomeParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::DomeParam_t>(IpcSysJsonPara::TYPE_PTZ);
	const IpcSysJsonPara::DomeParam_t* stDomeParam = NULL;
	GetStructPtrM(stDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);

	for (size_t i = 0; i < MAX_TOURLINE_NUM; i++)
	{
		std::vector<PRESET_ITEM_TYPE> t_presets;
 		//item.presets.clear();
		for(size_t j = 0; j < 32; ++j)
		{
			if(stDomeParam->stDomeTourParam.u8Trace[i][j] != 0 && stDomeParam->stDomeTourParam.u8Trace[i][j] <= 255)
			{
				PRESET_ITEM_TYPE stPresetItem{};
				rs_sprintf_s(stPresetItem.token, sizeof(stPresetItem.token), "%d", stDomeParam->stDomeTourParam.u8Trace[i][j]);
				rs_strcpy_s(stPresetItem.name, sizeof(stPresetItem.name), pHkPtzParam->preset_point[stDomeParam->stDomeTourParam.u8Trace[i][j]].name);
				stPresetItem.speed = ONVIF_PTZ_SPEED_TYPE{  (float)pHkPtzParam->preset_point[stDomeParam->stDomeTourParam.u8Trace[i][j]].panPos,
															(float)pHkPtzParam->preset_point[stDomeParam->stDomeTourParam.u8Trace[i][j]].tiltPos,
															(float)pHkPtzParam->preset_point[stDomeParam->stDomeTourParam.u8Trace[i][j]].zoomPos,
															(float)pHkPtzParam->preset_point[stDomeParam->stDomeTourParam.u8Trace[i][j]].focusPos};
				stPresetItem.stay_time = stDomeParam->stDomeTourParam.u8TraceInterval;
				t_presets.push_back(stPresetItem);
			}
		}

		if(t_presets.size() != 0)
		{
			string tokenstr = to_string(i+1);
			auto it = m_tokenTourMap.find(tokenstr);
			if(it == m_tokenTourMap.end())
			{DEBUG("\033[1;33m [%s]<%d>[lwk][---Tournumchange-222-]\033[0;39m\n",__func__,__LINE__);
				char buf[32] = {};
				ONVIF_PRESET_TOUR_TYPE stOnvifPresetTour = {};
				rs_sprintf_s(buf, sizeof(buf), "%d", i + 1);
				stOnvifPresetTour.auto_start = false;
				rs_sprintf_s(stOnvifPresetTour.name, sizeof(stOnvifPresetTour.name), "Tour%d", i + 1);
				stOnvifPresetTour.state = 0;
				rs_strcpy_s(stOnvifPresetTour.token, sizeof(stOnvifPresetTour.token), buf);
				stOnvifPresetTour.presets.swap(t_presets);
				m_tokenTourMap.insert(std::pair<string, ONVIF_PRESET_TOUR_TYPE>(string(buf), stOnvifPresetTour));
			}
			else
			{DEBUG("\033[1;33m [%s]<%d>[lwk][---Tournumchange-333-]\033[0;39m\n",__func__,__LINE__);
				ONVIF_PRESET_TOUR_TYPE& stSrcOnvifPresetTour = it->second;
				stSrcOnvifPresetTour.presets.swap(t_presets);
			}
		}
	}
	return RS_SUCCESS;
}

RS_S32 OnvifParamAdpter::GetPresetTour(ONVIF_PRESET_TOUR_INFO_TYPE *pPresetTourToken)
{
	if(!pPresetTourToken)
	{
		DEBUG("null ptr!!");
		return RS_FAILURE;
	}

	// if(m_tokenTourMap.empty())
	// {
	// 	const PTZ_INFO_S *pHkPtzParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PTZ_INFO_S>(IpcSysJsonPara::TYPE_HK_PTZ_INFO);
	// 	const DomeParam_t* stDomeParam = IpcParameter::Instance()->GetJsonParamrToStructParam<DomeParam_t>(TYPE_PTZ);
	// 	for (size_t i = 0; i < MAX_TOURLINE_NUM; i++)
	// 	{
	// 		/* code */
	// 		bool bneed = false;
	// 		char buf[32] = {};
	// 		ONVIF_PRESET_TOUR_TYPE stOnvifPresetTour = {};
	// 		rs_sprintf_s(buf, sizeof(buf), "%d", i + 1);
	// 		stOnvifPresetTour.auto_start = false;
	// 		rs_sprintf_s(stOnvifPresetTour.name, sizeof(stOnvifPresetTour.name), "Tour%d", i + 1);
	// 		stOnvifPresetTour.state = 0;
	// 		strcpy(stOnvifPresetTour.token, buf);
	// 		for(size_t j = 0; j < 32; ++j)
	// 		{
	// 			if(stDomeParam->stDomeTourParam.u8Trace[i][j] != 0 && stDomeParam->stDomeTourParam.u8Trace[i][j] <= 255)
	// 			{
	// 				PRESET_ITEM_TYPE stPresetItem{};
	// 				rs_sprintf_s(stPresetItem.token, sizeof(stPresetItem.token), "%d", stDomeParam->stDomeTourParam.u8Trace[i][j]);
	// 				strcpy(stPresetItem.name, pHkPtzParam->preset_point[stDomeParam->stDomeTourParam.u8Trace[i][j]].name);
	// 				DEBUG("\033[1;31;40m<%s>(%d)[lwk][--stPresetItem.token=%s-----]\033[0m\n", __func__, __LINE__,stPresetItem.token);
	// 				stPresetItem.speed = ONVIF_PTZ_SPEED_TYPE{  (float)pHkPtzParam->preset_point[stDomeParam->stDomeTourParam.u8Trace[i][j]].panPos,
	// 															(float)pHkPtzParam->preset_point[stDomeParam->stDomeTourParam.u8Trace[i][j]].tiltPos,
	// 															(float)pHkPtzParam->preset_point[stDomeParam->stDomeTourParam.u8Trace[i][j]].zoomPos,
	// 															(float)pHkPtzParam->preset_point[stDomeParam->stDomeTourParam.u8Trace[i][j]].focusPos};
	// 				stPresetItem.stay_time = stDomeParam->stDomeTourParam.u8TraceInterval;
	// 				stOnvifPresetTour.presets.push_back(stPresetItem);
	// 				bneed = true;
	// 			}
	// 		}
	// 	//DEBUG("\033[1;31;40m<%s>(%d)[lwk][--bneed=%d-----]\033[0m\n", __func__, __LINE__,bneed);
	// 		if(bneed)
	// 		{
	// 			DEBUG("\033[1;31;40m<%s>(%d)[lwk][-------]\033[0m\n", __func__, __LINE__);
	// 			m_tokenTourMap.insert(std::pair<string, ONVIF_PRESET_TOUR_TYPE>(string(buf), stOnvifPresetTour));
	// 		}
	// 	}
	// }
	DEBUG("\033[1;31;40m<%s>(%d)[lwk][---m_tokenTourMap.size()-=%d---]\033[0m\n", __func__, __LINE__,m_tokenTourMap.size());
	if(!m_tokenTourMap.empty())
	{
		for(auto item : m_tokenTourMap)
		{
			// DEBUG("\033[1;31;40m<%s>(%d)[lwk][---item.second.token=%s-name=%s---]\033[0m\n", __func__, __LINE__,item.second.token,item.second.name);
			// DEBUG("\033[1;31;40m<%s>(%d)[lwk][---item.second.auto_start=%d-state=%d---]\033[0m\n", __func__, __LINE__,item.second.auto_start,item.second.state);
			pPresetTourToken->presettours.push_back(item.second);
		}
	}

	return RS_SUCCESS;
}

#endif

int OnvifMsgProcess(int type, int subType, void* data, int len, void* pRecvData, int recvDataLen)
{
    RS_S32 s32RetValue = 0;

    if(type > PROC_MSG_TYPE_PARAM_SET)
        DEBUG("\e[1;31m >>>>>> Type<%d>, Operation<%d> *******\e[0m", subType, type);

    switch(type)
    {
        case PROC_MSG_TYPE_PARAM_GET:
            s32RetValue = OnvifParamAdpter::Instance()->msgOnvifProcessGet(subType, data, len, pRecvData, recvDataLen);
            break;
        case PROC_MSG_TYPE_PARAM_SET:
            s32RetValue = OnvifParamAdpter::Instance()->msgOnvifProcessSet(subType, data, len, pRecvData, recvDataLen);
            break;
        case PROC_MSG_TYPE_PARAM_INSERT:
            s32RetValue = OnvifParamAdpter::Instance()->msgOnvifProcessInsert(subType, data, len, pRecvData, recvDataLen);
            break;
        case PROC_MSG_TYPE_PARAM_MODIFY:
            s32RetValue = OnvifParamAdpter::Instance()->msgOnvifProcessModify(subType, data, len, pRecvData, recvDataLen);
            break;
        case PROC_MSG_TYPE_PARAM_DEL:
            s32RetValue = OnvifParamAdpter::Instance()->msgOnvifProcessDelete(subType, data, len, pRecvData, recvDataLen);
            break;
        case PROC_MSG_TYPE_CONTROL:
            s32RetValue = OnvifParamAdpter::Instance()->msgOnvifProcessControl(subType, data, len, pRecvData, recvDataLen);
            break;
		case PROC_MSG_TYPE_GOTO :
			s32RetValue = OnvifParamAdpter::Instance()->msgOnvifProcessControl(subType, data, len, pRecvData, recvDataLen);
            break;
        default:
            DEBUG("no such operation:%d", type);
            break;
    }

    return s32RetValue;
}
 int IsOptimusCustomer(void)
{
	return  0;
}

void SetOnvifServerVersion(char *ONVIF_VERSION_NAME, char *ONVIF_VERSION_VALUE)
{
	rs_memcpy_s(OnvifParamAdpter::Instance()->GetOnvifVersion(), 16, ONVIF_VERSION_VALUE, 16);
	return hl::module_versions_manager::add(ONVIF_VERSION_NAME, ONVIF_VERSION_VALUE);
}

int IsOnvifDevAuthorization()
{
	return 1;
}

bool NeedSoapHeader()
{
	return  1;
}
bool NeedPreset()
{
	if(pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)	
		return 1;
	else
		return 0;
}
