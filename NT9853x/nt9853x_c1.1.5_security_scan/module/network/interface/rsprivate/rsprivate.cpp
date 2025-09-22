/********************************************************
  File name: rsprivate.cpp
  Author:wz gx
  Date: 2015/01/06
  Description:     
********************************************************/
#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include "rsapplyparams.h"
#include "rsprivate.h"
#include "netinterface.h"
#include "mainthread.h"
#include "snapmanager.h"
#include "log.h"
#include "hddmanage.h"
#include "recordmanage.h"
#include "lightsiren_manager.h"
#include "huili.h"
#include "recordthread.h"
#ifdef _SUPPORT_NETWORK_ONVIF_
#include "onvif_intf.h"
#endif
#include "aitools.h"
#include "systimemanage.h"
#include "ircutmanage.h"
#include "flashmanage.h"
#include "sensor_list.h"
#include "filemanage.h"
#include "dst.h"
#include "ntpclient.h"
#include "upgrade.h"
#include "cmder.h"
#include "NewEventAlarm.h"
#include "linkrecord.h"
#include "alarmio.h"
#ifdef __RS_DOME__
#include "dome_ptzctrl.h"
#include "dome_impl.h"
#endif
#include "json_param_manage.h"
#include "mediamanage.h"
#ifdef _SUPPORT_UPNP_
	#include "intf_upnp.h"
#endif

#include "dome_public.h"

#if defined(_SUPPORT_PARAM_ENCRYPTION_) || defined(_SUPPORT_UPGRADE_ENCRYPTION_)
	#include "ciphermanage.h"
#endif

#ifdef _SUPPORT_CLOUDSTORAGE_
	#include "cloudcontroller.h"
#endif

#if defined(_SUPPORT_INT_V3_)
#if !defined(__PLATFORM_NT9856X__)
#include "aidbengine.h"
#endif
#include "int_analyse.h"
#endif
#ifdef _SUPPORT_DDNS_
	#include "ddns.h"
#endif
#ifdef _SUPPORT_NETWORK_ONVIF_
	#include "onvifparamadapter.h"
#endif

#include "speakermanage.h"

#if defined(__PLATFORM_AX620__)
#include "ax_isp.h"
#endif
#include "product_category_manage.h"
#include "pub_customer.h"

extern int get_auth_file();

S32 UserPreviewInfo_S::s32DualtalkReaderId = -1;
char UserPreviewInfo_S::isInDualtalk = 0;
unsigned long long UserPreviewInfo_S::dualtalkPts = 0;

static RS_U32 gMainBitRate[] ={32,48,64,80,96,128,160,192,224,256,320,384,448,512,640,768,896,1024,1280,1536,1792,2048,4096,5120,6144,8192,10240,12288,3072,16384};
static RS_U32 gSubBitRate[]  ={8,16,24,32,48,64,80,96,128,160,192,224,256,320,384,448,512,768,1024,1536,2048,3072,4096,5120};

RS_S8 TranslateContest[128] = "this is the email test";
RS_S8 Subject[64];
RS_S8 Contentheader[256];

#ifdef _SUPPORT_FTPUPGRADE_
RS_S8 OldAPPVersion[8];
RS_S8 NewAPPVersion[8];
RS_S8 IsFtpUpgradeToNew;
#endif

RS_S32 GetRealDualtalkChn()
{
	return MAX_CHN_NUM;
}

bool user_verify(const std::string& pwd, const std::string& userpwd)
{
    return (pwd == userpwd) ? true : false;
}

#ifdef __PLATFORM_MTK_SSC327DE__
namespace privatetask
{
	int PrivateExecutor::pushTask(const PrivateTaskType& tasktype, const void* pAtg)
	{
		PrivateTaskInfo* pTask = new PrivateTaskInfo();
		pTask->type = tasktype;
		if(pTask->type == Private_Task_Type_SetSysTime)
		{
			const NetSetTimePrivateArg* pTimePrivateArg = (const NetSetTimePrivateArg*)pAtg;
			if(pTimePrivateArg && pTimePrivateArg->pstDateTime)
			{
				setTimePrivateArg* NewTimePrivateArg = new setTimePrivateArg;
				if(NewTimePrivateArg)
				{
					rs_memset_s(NewTimePrivateArg, sizeof(setTimePrivateArg), 0, sizeof(setTimePrivateArg));
					NewTimePrivateArg->pstDateTime = new DateTime_t;
					if(NewTimePrivateArg->pstDateTime)
					{
						NewTimePrivateArg->pstDateTime->year   = pTimePrivateArg->pstDateTime->Year > 2000 ? pTimePrivateArg->pstDateTime->Year-2000 : pTimePrivateArg->pstDateTime->Year;
						NewTimePrivateArg->pstDateTime->month  = pTimePrivateArg->pstDateTime->Month;
						NewTimePrivateArg->pstDateTime->day    = pTimePrivateArg->pstDateTime->Day;
						NewTimePrivateArg->pstDateTime->hour   = pTimePrivateArg->pstDateTime->Hour;
						NewTimePrivateArg->pstDateTime->minute = pTimePrivateArg->pstDateTime->Minute;
						NewTimePrivateArg->pstDateTime->second = pTimePrivateArg->pstDateTime->Second;
						CalculateWeek(NewTimePrivateArg->pstDateTime->year, NewTimePrivateArg->pstDateTime->month, NewTimePrivateArg->pstDateTime->day, &NewTimePrivateArg->pstDateTime->week);
					}

					if(pTimePrivateArg->pTzone)
					{
						RS_S32 strLen = strlen(pTimePrivateArg->pTzone)+1;
						NewTimePrivateArg->pTzone = (char*)malloc(strLen);
						if(NewTimePrivateArg->pTzone)
						{
							rs_memset_s(NewTimePrivateArg->pTzone, strLen, 0, strLen);
							rs_strncpy_s(NewTimePrivateArg->pTzone, strLen, pTimePrivateArg->pTzone, strLen);
						}
					}
					else
					{
						NewTimePrivateArg->pTzone = nullptr;
					}
					pTask->pmArg = (void*)NewTimePrivateArg;
				}
			}
		}
		TaskQueue::addTask(pTask);
		return 0;
	}

	int PrivateExecutor::processTask(Task *ptask)
	{
		PrivateTaskInfo* pstPrivateTaskInfo = static_cast<PrivateTaskInfo*>(ptask);
		if(pstPrivateTaskInfo->type == Private_Task_Type_SetSysTime)
		{
			setTimePrivateArg* NewTimePrivateArg = (setTimePrivateArg*)pstPrivateTaskInfo->pmArg;
			if(NewTimePrivateArg && NewTimePrivateArg->pTzone)
			{
				NewTimePrivateArg->pstDateTime.year += 2000;
                SysTimeManage::SetSysTime(&NewTimePrivateArg->pstDateTime);

				if(NewTimePrivateArg->pTzone)
				{
					free(NewTimePrivateArg->pTzone);
					NewTimePrivateArg->pTzone = nullptr;
				}

				if(NewTimePrivateArg->pstDateTime)
				{
					delete NewTimePrivateArg->pstDateTime;
					NewTimePrivateArg->pstDateTime = nullptr;
				}
				delete NewTimePrivateArg;
				NewTimePrivateArg = nullptr;
				pstPrivateTaskInfo->pmArg = nullptr;

			}
			else if(NewTimePrivateArg)
			{
				if(NewTimePrivateArg->pTzone == nullptr)
				{
					NewTimePrivateArg->pstDateTime.year += 2000;
                    SysTimeManage::SetSysTime(&NewTimePrivateArg->pstDateTime);

					if(NewTimePrivateArg->pstDateTime)
					{
						delete NewTimePrivateArg->pstDateTime;
						NewTimePrivateArg->pstDateTime = nullptr;
					}
					delete NewTimePrivateArg;
					NewTimePrivateArg = nullptr;
					pstPrivateTaskInfo->pmArg = nullptr;
				}
			}
		}
	}

	void PrivateExecutor::taskDroped(Task *ptask)
	{
		DEBUG("OK");
	}

	const char* PrivateExecutor::threadName() const
	{
		return "PrivateExecutor";
	}
}
#endif

RsPrivate::RsPrivate()
{
	m_pMainThread = MainThread::Instance();
	m_pFileManager = CFileManage::Instance();
	for(RS_S32 i=0;i < MAX_USER_CONN;i++)
	{
		rs_memset_s(&m_vecUPI[i],sizeof(m_vecUPI[0]),0,sizeof(m_vecUPI[0]));
	}
	pthread_mutex_init(&m_upi_usr_access,NULL);
	pthread_rwlock_init(&m_rwlock_translate_dualtalk, NULL);
	m_translateInit_dualtalk = true;
	m_AuthUserID = 0;
}

RsPrivate::~RsPrivate()
{

}

RS_S32 RsPrivate::CheckUser(const char *s)
{
	DEBUG("OK");
	if(!s)
	{
		DEBUG(" s is NULL!");
		return -1;
	}

	//const IpcSysJsonPara::UserParam_t* pstUserParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::UserParam_t>(IpcSysJsonPara::TYPE_SYSTEM_USER);
	const IpcSysJsonPara::UserParam_t* pstUserParam = NULL;
	GetStructPtrM(pstUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
	RS_S32 s32UserID = -1;
	
	using rapidjson::Document;
	Document doc;
	doc.Parse<0>(s);
	if (doc.HasParseError())
	{
		return -1;
	}

    string userName = doc["userName"].GetString();
    string userPwd = doc["userPwd"].GetString();

#if defined(_UI_5_0_) && defined(_SUPPORT_CUSTOM_CONFIG_)
    if(CustomConfig::Instance()->getCustomDefParam()->UserParam_t_SuperPwd == 1)
#endif
    {
		RS_S8 pwd[32] = {0};
		RS_S8 macAddr[32] = {0};
		RS_S8 serviceID[32]={0};

		char devtime[64] = {0};
		struct tm local_tm;
		time_t realtime;
		time(&realtime);
		localtime_r(&realtime,&local_tm);

		rs_sprintf_s(devtime, sizeof(devtime), "%04d-%02d-%02d", local_tm.tm_year + 1900,
				local_tm.tm_mon + 1, local_tm.tm_mday);
		//const IpcSysJsonPara::KeyParam_t* pstKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
		const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
		GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
		rs_sprintf_s(macAddr, sizeof(macAddr), "%02X-%02X-%02X-%02X-%02X-%02X", \
							(pstKeyParam->MacAddr[0] & 0xFF), (pstKeyParam->MacAddr[1] & 0xFF), \
							(pstKeyParam->MacAddr[2] & 0xFF), (pstKeyParam->MacAddr[3] & 0xFF), \
							(pstKeyParam->MacAddr[4] & 0xFF), (pstKeyParam->MacAddr[5] & 0xFF));

		
		GeneratePassword((RS_S8 *)"DEFAULT", devtime, macAddr, pwd);
		

		if(!strcmp(userPwd.c_str(), pwd))
		{
			return 1; /* super user */
		}
    }

    user_auth::auth_result re = user_auth::auth(std::bind(user_verify, std::placeholders::_1, userPwd), userName, NULL);
    if(re.result == user_auth::RES_NO_USER)
    {
        s32UserID = EUSER_NOUSER;
    }
    else if(re.result == user_auth::RES_USER_BLOCKED)
    {
        s32UserID = EUSER_USER_BLOCKED;
    }
    else if(re.result == user_auth::RES_VERIFY_FAILED)
    {
        s32UserID = EUSER_AUTHFAILD;
    }
	else if(re.result == user_auth::RES_USER_FORBIDIP)
	{
        s32UserID = EUSER_USER_FORBIDIP;
	}

    if (re.result != user_auth::RES_OK)
    {
        return s32UserID;
    }
	
	for(RS_S32 i = 0; i < MAX_USER_NUM; i++)
	{
		if(strcmp(userName.c_str(), pstUserParam[i].UserName))
		{
			continue;
		}

		if(pstUserParam[i].UserSwitch == SWITCH_ON)
		{
			if(!CHK_BIT_UNINT(&pstUserParam[i].UserSetRight, 2))
			{
				s32UserID = EUSER_PERMDENY;
				DEBUG("Login error: permission deny!" );
			}
			else
			{
				if(pstUserParam[i].PwdSwitch== SWITCH_ON)   
				{
					if (!strcmp(userPwd.c_str(), pstUserParam[i].Password))
					{
						s32UserID = i + 2;	/* normal user */
					}
					else
					{
						s32UserID = EUSER_AUTHFAILD;
						DEBUG("Login error: authority faild!");
					}
				}
				else
				{
					if(strlen(userPwd.c_str()) != 0)
					{
						s32UserID = EUSER_AUTHFAILD;
						DEBUG("Login error: authority faild!");
					}
					else
					{
						s32UserID = i + 2; /* normal user */
					}
				}
			}
		}
		
	}
	return s32UserID;
}
#if 0
RS_S32 RsPrivate::GetDevInfo(RS_VOID *pDevInfo, S32 s32LocalUserID )
{
	if(!pDevInfo)
	{
		return -1;
	}

/*
 
*	[DEVINFO_S]
*	Added or subtracted code according to the structure order,
*  and no random modification of this function code is prohibited.
*
**/
	DEVINFO_S* pstDevInfo = (DEVINFO_S*)pDevInfo;

	const IpcSysJsonPara::FuncSwitch_t* cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();
	//const IpcSysJsonPara::KeyParam_t *cpstKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
	const IpcSysJsonPara::KeyParam_t* cpstKeyParam = NULL;
	GetStructPtrM(cpstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
	//const IpcSysJsonPara::UserParam_t *cpstUserParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::UserParam_t>(IpcSysJsonPara::TYPE_SYSTEM_USER);
	const IpcSysJsonPara::UserParam_t* cpstUserParam = NULL;
	GetStructPtrM(cpstUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
	//const IpcSysJsonPara::FishEyeParam_t *cpstFishEyeParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::FishEyeParam_t>(IpcSysJsonPara::TYPE_FISHEYE_SET);
	const IpcSysJsonPara::FishEyeParam_t* cpstFishEyeParam = NULL;
	GetStructPtrM(cpstFishEyeParam, IpcSysJsonPara::FishEyeParam_t, IpcSysJsonPara::TYPE_FISHEYE_SET);
	//const IpcSysJsonPara::HttpsParam_t* pHttpsParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::HttpsParam_t>(IpcSysJsonPara::TYPE_NETWORK_HTTPS);	
	const IpcSysJsonPara::HttpsParam_t* pHttpsParam = NULL;
	GetStructPtrM(pHttpsParam, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);
#if defined(_SUPPORT_PARAM_COMPRESS_) && defined(_SUPPORT_PARAM_ENCRYPTION_)
	//const IpcSysJsonPara::SysGeneralParam_t *cpstSysGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SysGeneralParam_t>(IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
	const IpcSysJsonPara::SysGeneralParam_t* cpstSysGenParam = NULL;
	GetStructPtrM(cpstSysGenParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
#endif

	rs_memset_s(pstDevInfo, sizeof(DEVINFO_S), 0, sizeof(DEVINFO_S));

	pstDevInfo->u64DevType = cpstKeyParam->DeviceTypeCode; 
	rs_memcpy_s(pstDevInfo->s8DeviceType, sizeof(pstDevInfo->s8DeviceType), cpstKeyParam->DeviceType, sizeof(cpstKeyParam->DeviceType));
	rs_memcpy_s(pstDevInfo->s8DevSwVer, sizeof(pstDevInfo->s8DevSwVer), cpstFuncSwitch->AppVersion, sizeof(cpstFuncSwitch->AppVersion));
	rs_memcpy_s(pstDevInfo->s8DevName, sizeof(pstDevInfo->s8DevName), cpstKeyParam->DeviceName, sizeof(cpstKeyParam->DeviceName)); 

#ifdef _SUPPORT_NETWORK_WIFI_
	RS_U8 tMacAddr[6],tIPAddr[4];
	if(-1 == GetNetworkState(NULL, NULL, tIPAddr, NULL, NULL, "eth0"))
	{
		GetNetworkState(tMacAddr, NULL, tIPAddr, NULL, NULL, "wlan0");
		rs_sprintf_s(pstDevInfo->s8MacAddr, sizeof(pstDevInfo->s8MacAddr), "%02X-%02X-%02X-%02X-%02X-%02X", \
	        					(tMacAddr[0] & 0xFF), (tMacAddr[1] & 0xFF), \
								(tMacAddr[2] & 0xFF), (tMacAddr[3] & 0xFF), \
								(tMacAddr[4] & 0xFF), (tMacAddr[5] & 0xFF));
	}
	else
#endif		
	{
		rs_sprintf_s(pstDevInfo->s8MacAddr, sizeof(pstDevInfo->s8MacAddr), "%02X-%02X-%02X-%02X-%02X-%02X", \
		        				(cpstKeyParam->MacAddr[0] & 0xFF), (cpstKeyParam->MacAddr[1] & 0xFF), \
								(cpstKeyParam->MacAddr[2] & 0xFF), (cpstKeyParam->MacAddr[3] & 0xFF), \
								(cpstKeyParam->MacAddr[4] & 0xFF), (cpstKeyParam->MacAddr[5] & 0xFF));
	}
	
	if(cpstFuncSwitch->IECustomer == CUSTOMER_ZIP)
	{
		rs_memcpy_s(pstDevInfo->SerialNum, sizeof(pstDevInfo->SerialNum), cpstKeyParam->ServiceID, sizeof(cpstKeyParam->ServiceID));
	}

	pstDevInfo->u32DeviceID		  = 0;		  
	pstDevInfo->u32TotalFPS_D1	  = 150;
	pstDevInfo->u8ChannelNum = MAX_CHN_NUM;
	pstDevInfo->u8VideoFormat 	  = TS_NTSC;
#ifndef _SDK_FLASH_8M_
	pstDevInfo->u8AlarmInNum	  = cpstFuncSwitch->u8IOAlarmInNum;
	pstDevInfo->u8AlarmOutNum 	  = cpstFuncSwitch->u8IOAlarmOutNum;
#endif
#ifdef _SUPPORT_INT_V3_
	pstDevInfo->u8AIAnalyzeCap	  = 0;//(U8)cpstFuncSwitch->IntelligentEnable;
	pstDevInfo->u8AIAnalyzeChannels = MAX_CHN_NUM;
#endif
	pstDevInfo->u8SerialNum		  = 0;
	pstDevInfo->u8AudioNum		  = 1;

	pstDevInfo->u8ResolutioFrameFix = 0;
	pstDevInfo->u8PreviewOff        = 0;
	pstDevInfo->u8VideoCoverNum     = 4;
	pstDevInfo->u8SupportSpot       = 0;
	pstDevInfo->u8SubStreamMin      = 0;
	pstDevInfo->u8SubStreamMax      = 28;
	pstDevInfo->u8SubStreamRestrict = 0;
	pstDevInfo->u8RouterShowTag     = 0;

	pstDevInfo->u32PlatFormShowTag  = *(UINT*)"PLEn";
	pstDevInfo->stUserRights.u8UserPlayBack = 1;
	pstDevInfo->stUserRights.u8UserRtsp = 1;
	if(s32LocalUserID != 1 && s32LocalUserID != 2)
	{
		pstDevInfo->stUserRights.u32UserSetRight	  = cpstUserParam[s32LocalUserID-2].UserSetRight;
		pstDevInfo->stUserRights.u8UserPreview	  = cpstUserParam[s32LocalUserID-2].UserPreview;
		pstDevInfo->stUserRights.u8UserPlayBack	  = cpstUserParam[s32LocalUserID-2].UserPlayBack;
		pstDevInfo->stUserRights.u8UserBackup 	  = cpstUserParam[s32LocalUserID-2].UserBackup;
		pstDevInfo->stUserRights.u32PreviewChannel  = cpstUserParam[s32LocalUserID-2].PreviewChannel;
		//pstDevInfo->stUserRights.u32PlayBackChannel = cpstUserParam[s32LocalUserID-2].PlayBackChannel;
		pstDevInfo->stUserRights.u32BackupChannel   = cpstUserParam[s32LocalUserID-2].BackupChannel;
		pstDevInfo->stUserRights.u8MainStream   = 1;
		pstDevInfo->stUserRights.u8SbuStream	  = 1;
		pstDevInfo->stUserRights.u8MobileStream = 1;
		if(CHK_BIT_UNINT(&pstDevInfo->stUserRights.u32UserSetRight, CuriseRight))
		{
			pstDevInfo->stUserRights.u8UserPtzControl = 1;
			pstDevInfo->stUserRights.u32PtzControlChannel = 1;
		}
		else
		{
			pstDevInfo->stUserRights.u8UserPtzControl = 0;
			pstDevInfo->stUserRights.u32PtzControlChannel = 0;
		}
		if(pstDevInfo->stUserRights.u8UserPlayBack == 1)
		{
			pstDevInfo->stUserRights.u32PlayBackChannel = 1;
			pstDevInfo->stUserRights.u8UserBackup = 0xff;
			pstDevInfo->stUserRights.u32BackupChannel = 0xffffffff;
		}
		else 
		{
			pstDevInfo->stUserRights.u32PlayBackChannel = 0;
			pstDevInfo->stUserRights.u8UserBackup = 0x0;
			pstDevInfo->stUserRights.u32BackupChannel = 0x0;
		}
	}

	pstDevInfo->u8LanShowTag          = 0;
	pstDevInfo->u8VideoActivateSwitch = 0;
	pstDevInfo->u8MotionMode          = 2;
    pstDevInfo->u8ResolutionMode      = 6;
    pstDevInfo->WriteFlashFlag        = 1;
	pstDevInfo->u8HidePhonePage       = 1;
	pstDevInfo->u8UpgradeType         = 1;
	pstDevInfo->u8ElecLockFlag        = 0;

	pstDevInfo->u32TotalFPS_960		= 150;
	pstDevInfo->u8WifiStatus			= 0;
	if(cpstFuncSwitch->FishEyeEnable)
	{
		pstDevInfo->u8MaxPreviewNum		= 30;
	}
	else
	{
	#ifdef _SUPPORT_INT_V3_
		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD) || \
		    CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
		{
			pstDevInfo->u8MaxPreviewNum		= 12;
		}
		else
	#endif
		{
			pstDevInfo->u8MaxPreviewNum		= 10;
		}
		
	}
	pstDevInfo->u8RtspPageEnable		= (U8)cpstFuncSwitch->RtspEnable;
#ifdef _SUPPORT_FTP_
	pstDevInfo->u8FtpPageFlag 		= (U8)cpstFuncSwitch->FtpEnable;
#endif
	if(cpstFuncSwitch->c32PasswordFlag == RS_TRUE)
	{
		pstDevInfo->c32PasswordFlag	  = 1;
	}

	if(cpstFuncSwitch->IsRsDomeProduct == RS_TRUE)
	{
		pstDevInfo->u8PtzHiddenFlag		= 0;
	}
	else
	{
		pstDevInfo->u8PtzHiddenFlag		= ((cpstFuncSwitch->AutoFocusEnable || cpstFuncSwitch->ZoomFocusEnable) && \
					(s32LocalUserID < 3 || CHK_BIT_UNINT(&pstDevInfo->stUserRights.u32UserSetRight, CuriseRight))) ? 0 : 1;
	}

	pstDevInfo->u8UrmetDevStatusFlag	= 0;
	pstDevInfo->u8FileSystemFlag		= 1;
#ifdef _SUPPORT_NETWORK_P2PPUSH_
	pstDevInfo->u8KguardP2pUidFlag	= (pIpcJParmManage().getFuncSwitch()->P2pType != 0) ? 1 : 0;
#endif
#if defined(__PLATFORM_MTK_SSC335X__)
	pstDevInfo->u8MaxUserNum        = 10; 
#else
	pstDevInfo->u8MaxUserNum        = 30;
#endif

	pstDevInfo->u8EmailFlagSwitch 	= (U8)cpstFuncSwitch->EmailEnable;
	pstDevInfo->u8EmailScheduleFlag	= 1;
	
	pstDevInfo->s8PlaybackMutex		= 0;
	pstDevInfo->u8_3GFlagSwitch		= 0;
	pstDevInfo->u8_3GFlag 			= 0;
	pstDevInfo->u8RecordTypeFlag	= 0;
	pstDevInfo->u8SystemIDCtrl		= 0;
	pstDevInfo->u8FtpPcSendFlag		= 1;
	pstDevInfo->u8AutoMaintenance   = 0;
#if defined(_SUPPORT_CLOUDSTORAGE_)// && !defined(_UI_5_0_)
	if(cpstFuncSwitch->DropBoxEnable)
	{
		pstDevInfo->u8CloudeStorageFlag   = 1;
		pstDevInfo->u8CloudSGSerSwitch	= 4;
	}
	else
	{
		pstDevInfo->u8CloudeStorageFlag   = 0;
		pstDevInfo->u8CloudSGSerSwitch	= 0;
	}
#endif
	pstDevInfo->u8ShieldColoSetFlag	= 0;
#ifdef _SUPPORT_INT_V3_
	pstDevInfo->u8IntelligentAnalysis = 0;//(U8)cpstFuncSwitch->IntelligentEnable;
#endif
	pstDevInfo->u8RemoteUpgradeMode	= 1;
	pstDevInfo->u8CloudeSGType        = 1;
	pstDevInfo->u8NewAdapterQTParamFlag = 1;
	pstDevInfo->u8CloudStorageMode	= 0;
	pstDevInfo->u8VBRFlag 			= 0;

#ifdef _SUPPORT_FTPUPGRADE_
	if(cpstFuncSwitch->FtpUpgradeEnable)
	{	
		pstDevInfo->u8RemoteFtpUpgradeSupport = 1;	
	}
#endif
	pstDevInfo->u8MainStreamMutex     = 0; 
	pstDevInfo->u8PtzSupported        = 0;
	pstDevInfo->u8PasswordSwitch      = 0;
	pstDevInfo->u8NvrFlag             = 1;
    pstDevInfo->u8MaintainUserEnabled = 1;
    pstDevInfo->u8MaxPOENum           = 0;
    pstDevInfo->u8UiType              = 50;
    pstDevInfo->u32ProtocolType       = 0;

   	pstDevInfo->u8ChipNum             = 1;
#if !defined(_SDK_FLASH_8M_) && !defined(__PLATFORM_MTK_SSC327DE__)
    pstDevInfo->u8pppoeFlag           = 1;
#endif
    pstDevInfo->u8BitrateMode         = BIT_1_2_4_6_8;
    pstDevInfo->u8FrameAutoFlag       = 0;
#ifdef _SUPPORT_NETWORK_P2PPUSH_
	//const IpcSysJsonPara::P2PParam_t * pstP2Param = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::P2PParam_t>(IpcSysJsonPara::TYPE_NETWORK_P2P);
	const IpcSysJsonPara::P2PParam_t* pstP2Param = NULL;
	GetStructPtrM(pstP2Param, IpcSysJsonPara::P2PParam_t, IpcSysJsonPara::TYPE_NETWORK_P2P);

	ReadOnlyparam_t stReadOnlyparam = {0};
	pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
	
	if(P2P_INVALID == m_pMainThread->GetP2pType())
	{
		IpcSysJsonPara::P2PParam_t stParam = {0};
		rs_memcpy_s(&stParam, sizeof(IpcSysJsonPara::P2PParam_t), pstP2Param, sizeof(IpcSysJsonPara::P2PParam_t));

		m_pMainThread->GetP2pType(&stParam);
	}

    if(P2P_RST_TUTK == m_pMainThread->GetP2pType())
	{
		rs_memcpy_s(pstDevInfo->s8P2pId, sizeof(pstDevInfo->s8P2pId), pstP2Param->Uid+3, sizeof(pstP2Param->Uid)-3);
		pstDevInfo->u8PushType = PUSH_TUTK_NEW;
	}
#ifdef _SUPPORT_RSPUSH_
    else if(m_pMainThread->CheckUUIDKey())
	{
        if(P2P_RST_TUTK == m_pMainThread->GetP2pType())
		{
            rs_memcpy_s(pstDevInfo->s8P2pId, sizeof(pstDevInfo->s8P2pId), pstP2Param->Uid + 3, sizeof(pstP2Param->Uid) - 3);
		}
		else
		{
			rs_memcpy_s(pstDevInfo->s8P2pId, sizeof(pstDevInfo->s8P2pId), pstP2Param->Uid, sizeof(pstP2Param->Uid));
		}
		pstDevInfo->u8PushType = PUSH_AL;
	}
#endif
    else
	{
		rs_memcpy_s(pstDevInfo->s8P2pId, sizeof(pstDevInfo->s8P2pId), pstP2Param->Uid, sizeof(pstP2Param->Uid));
		pstDevInfo->u8PushType = PUSH_BAIDU;
	}
#endif

#ifdef _SUPPORT_RSP2P_	
	if((strlen((char*)stReadOnlyparam.rsIotId) > 10) && verifyArray(stReadOnlyparam.rsIotId[0]))
	{
		rs_memcpy_s(pstDevInfo->s8P2pId, sizeof(pstDevInfo->s8P2pId), (char*)stReadOnlyparam.rsIotId, sizeof(stReadOnlyparam.rsIotId));
	}
#endif

	SET_BIT_UNINT(&pstDevInfo->u32PushType, SHOW_HDD);
    SET_BIT_UNINT(&pstDevInfo->u32PushType, SHOW_MOTION);
	if(cpstFuncSwitch->PirEnable == RS_TRUE)
	{
		SET_BIT_UNINT(&pstDevInfo->u32PushType, SHOW_PIR);
	}
	if(cpstFuncSwitch->u8IOAlarmInNum)
	{
		SET_BIT_UNINT(&pstDevInfo->u32PushType, SHOW_IO);
	}
	#ifdef _SUPPORT_INT_V3_
    SET_BIT_UNINT(&pstDevInfo->u32PushType, SHOW_SMART);
	#endif
	
	pstDevInfo->u8PushEnabled = 0;

	pstDevInfo->u8GetAlarmChns = 1;
	pstDevInfo->u8AIFlag = 1;   // 2015.12.11

	pstDevInfo->u32PageControl = 0;
	if(cpstFuncSwitch->IRISEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->u32PageControl,BIT1_E);
	}
	if(cpstFuncSwitch->IECustomer == CUSTOMER_SAMSUNG)
	{
		SET_BIT_UNINT(&pstDevInfo->u32PageControl,BIT2_E);
	}
#ifdef _SUPPORT_INT_V3_
	if(CIntelligent::Instance()->HasChnSupportIntType() && !(cpstFuncSwitch->DoubleEyeEnable) && \
		!(cpstFuncSwitch->FishEyeEnable) && !(cpstFuncSwitch->FishEyeResolutionEnable))
	{
		SET_BIT_UNINT(&pstDevInfo->u32PageControl,BIT3_E);
	}
#elif defined(_UI_5_0_) && defined(__PLATFORM_MTK_SSC327DE__) && defined(__PLATFORM_MTK_SSC335X__)
    if(cpstFuncSwitch->AudioShowFlag)
    {
        SET_BIT_UNINT(&pstDevInfo->u32PageControl, BIT3_E);     
    }
#endif
	if(cpstFuncSwitch->AreaEncodeEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->u32PageControl,BIT4_E);
	}

#ifdef _SUPPORT_INT_V3_
	if(CIntelligent::Instance()->HasChnSupportIntType() && !cpstFuncSwitch->DoubleEyeEnable && !cpstFuncSwitch->FishEyeEnable && \
	    !cpstFuncSwitch->FishEyeResolutionEnable && (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC) || \
	    CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD) || CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD)))
	{
		SET_BIT_UNINT(&pstDevInfo->u32PageControl,BIT5_E);
	}
#endif
	if(cpstFuncSwitch->UseParamControl)
	{
		SET_BIT_UNINT(&pstDevInfo->u32PageControl,BIT8_E);
	}
	if(cpstFuncSwitch->UseElectricityPlateform)
	{
		SET_BIT_UNINT(&pstDevInfo->u32PageControl,BIT9_E);
	}
	if(cpstFuncSwitch->SupportImageSearch)
	{
		SET_BIT_UNINT(&pstDevInfo->u32PageControl,BIT10_E);	// snap schedule
	}
	SET_BIT_UNINT(&pstDevInfo->u32PageControl,BIT18_E); //1:IE recoed flag enable, 0: IE recoed flag disable
	SET_BIT_UNINT(&pstDevInfo->u32PageControl,BIT20_E);// BIT20_E	0:old , 1:all alarm status and device capbiliti use RemoteChnStatusRpt struct(2016,11.14 add)
	if(pIpcJParmManage().getFuncSwitch()->IECustomer != CUSTOMER_ZIP)
	{
		SET_BIT_UNINT(&pstDevInfo->u32PageControl,BIT23_E);//1: add NTP  user defined, 0 not add
	}
	
#ifdef _SUPPORT_NETWORK_P2PPUSH_
	if(CUSTOMER_SPECO != cpstFuncSwitch->IECustomer && CUSTOMER_LOREX != cpstFuncSwitch->IECustomer && \
	    P2P_INVALID != m_pMainThread->GetP2pType())
	{
		SET_BIT_UNINT(&pstDevInfo->u32PageControl,BIT24_E);////display or hide p2p swith ,0:hide, 1:display
	}
#endif
#ifndef _SDK_FLASH_8M_
	if((cpstFuncSwitch->u8IOAlarmInNum || cpstFuncSwitch->u8IOAlarmOutNum) && cpstFuncSwitch->IOtriggerEnable != RS_TRUE)
	{
		SET_BIT_UNINT(&pstDevInfo->u32PageControl,BIT25_E); //BIT25_E 1:support I/O Alarm,0 not support
	}
#endif
	if(cpstFuncSwitch->AudioShowFlag)
	{
		SET_BIT_UNINT(&pstDevInfo->u32PageControl,BIT26_E); //BIT26_E 1:support Audio In/Out，0 not support
	}
	if(cpstFuncSwitch->DoubleEyeEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->u32PageControl,BIT31_E);
	}

#ifdef _SUPPORT_EMAIL_
	pstDevInfo->NewEmailTest = 1;
#else
	pstDevInfo->NewEmailTest = 0;
#endif
	if(cpstFuncSwitch->IsRsDomeProduct == RS_TRUE)
	{
		pstDevInfo->u8HKDemoFlag = 1;	
	}
	else
	{
		pstDevInfo->u8HKDemoFlag	 = (cpstFuncSwitch->Box485Enable) ? 1 : 0;
	}

	if(cpstFuncSwitch->IPC4KEnable)
	{
	    pstDevInfo->fishEyeIpcCap.isFishEye = 0;
	    pstDevInfo->fishEyeIpcCap.isSupportHard_dec = 0;
	}
	else if(cpstFuncSwitch->DoubleEyeEnable)
	{
		pstDevInfo->fishEyeIpcCap.isFishEye = 0;
    	pstDevInfo->fishEyeIpcCap.isSupportHard_dec = 0;
	}
	else if(cpstFuncSwitch->FishEyeEnable)
	{
		pstDevInfo->fishEyeIpcCap.isFishEye = 1;
		pstDevInfo->fishEyeIpcCap.isSupportHard_dec = 0;
		pstDevInfo->fishEyeIpcCap.curShowMode = cpstFishEyeParam->mode[cpstFishEyeParam->code_mode].show_mode;
		if(pstDevInfo->fishEyeIpcCap.curShowMode == 0 || pstDevInfo->fishEyeIpcCap.curShowMode == 1 || \
		    cpstFishEyeParam->code_mode == 0)
		{
			pstDevInfo->fishEyeIpcCap.curStreamNum = 1; 
		}
		else
		{
			pstDevInfo->fishEyeIpcCap.curStreamNum = 4; 
		}
	}
	else if(cpstFuncSwitch->FishEyeResolutionEnable)
	{
		pstDevInfo->fishEyeIpcCap.isFishEye = 1;
		pstDevInfo->fishEyeIpcCap.isSupportHard_dec = 0;
		pstDevInfo->fishEyeIpcCap.curStreamNum = 1;
	}

	rs_memcpy_s(pstDevInfo->manufacture, sizeof(pstDevInfo->manufacture), GetmanufactureStr().c_str(), GetmanufactureStr().size());

	pstDevInfo->DefualtStream = (cpstFuncSwitch->IPC4KEnable && CUSTOMER_NS != cpstFuncSwitch->IECustomer && \
	                    CUSTOMER_NELLYS != cpstFuncSwitch->IECustomer) ? 1 : 0;

	SET_BIT_UNINT(&pstDevInfo->PageControl2,PBIT3_E);
	if(cpstFuncSwitch->PirEnable && \
	    (cpstFuncSwitch->IECustomer == CUSTOMER_SWANN || cpstFuncSwitch->IECustomer == CUSTOMER_LOREX))
	{
		SET_BIT_UNINT(&pstDevInfo->PageControl2,PBIT5_E);//pir and motion
	}

    if (false == MediaManage::IsChnSupportMobileStream(0))
    {
    	SET_BIT_UNINT(&pstDevInfo->PageControl2,PBIT6_E);	// not support mobile stream
    }

	SET_BIT_UNINT(&pstDevInfo->PageControl2,PBIT7_E);	// corridor mode

#if defined(__PLATFORM_MTK_SSC339G__)
	#if !defined(_SDK_SC338Q_64M_)
	CLR_BIT_UNINT(&pstDevInfo->PageControl2,PBIT7_E);	// corridor mode
	#endif
#endif

#ifdef _SUPPORT_NETWORK_GB28181_
	SET_BIT_UNINT(&pstDevInfo->PageControl2, PBIT8_E);
#endif
#ifdef _SUPPORT_EMAIL_
	SET_BIT_UNINT(&pstDevInfo->PageControl2, PBIT9_E);
#endif
	if(cpstFuncSwitch->PirEnable && cpstFuncSwitch->IECustomer != CUSTOMER_SWANN && \
	    cpstFuncSwitch->IECustomer != CUSTOMER_LOREX)
	{
		SET_BIT_UNINT(&pstDevInfo->PageControl2,PBIT12_E); // pir  
	}
#ifdef _SUPPORT_NETWORK_WIFI_
	if(cpstFuncSwitch->WirelessEnable || cpstFuncSwitch->WifiEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->PageControl2,PBIT17_E);
	}
#endif
	if(cpstFuncSwitch->AlarmStreamEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->PageControl2,PBIT19_E);
	}
#ifdef _SUPPORT_FTPUPGRADE_
	if(cpstFuncSwitch->FtpUpgradeEnable)
	{	
		SET_BIT_UNINT(&pstDevInfo->PageControl2,PBIT24_E);
	}
#endif
	SET_BIT_UNINT(&pstDevInfo->PageControl2,PBIT25_E);
	if(cpstFuncSwitch->AutoFocusEnable)
	{
		CLR_BIT_UNINT(&pstDevInfo->PageControl2,PBIT25_E);
	}
#ifndef _SDK_FLASH_8M_
	if(cpstFuncSwitch->IOtriggerEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->PageControl2,PBIT26_E); //1:SUPPORT I/O Trigger 0:NOT SUPPORT
	}
#endif
	if(cpstFuncSwitch->FloodLightFlag || cpstFuncSwitch->SMDFloodLightFlag)
	{
		SET_BIT_UNINT(&pstDevInfo->PageControl2,PBIT27_E); //  FloodLigh
	}
#if !defined(_SDK_FLASH_8M_)
	if(cpstFuncSwitch->AudioAlarmFlag)
	{
		SET_BIT_UNINT(&pstDevInfo->PageControl2,PBIT28_E); //  speaker
	}
#endif
	SET_BIT_UNINT(&pstDevInfo->PageControl2,PBIT29_E);//no support ROI

#ifdef _SUPPORT_SNMPD_
	if(cpstFuncSwitch->SnmpEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->PageControl2,PBIT30_E);//1: add Snmp  user defined, 0 not add
	}
#endif
	SET_BIT_UNINT(&pstDevInfo->PageControl2,PBIT31_E);
	if(cpstFuncSwitch->ZoomFocusEnable)
	{
		m_pMainThread->GetAutoFocusMax(0, (RS_U32*)&pstDevInfo->AutoFocusDefault.maxZoomPosition, 
									(RS_U32*)&pstDevInfo->AutoFocusDefault.maxFocusPosition);
	}
	pstDevInfo->AutoFocusDefault.mixFocusPosition = 0;
	pstDevInfo->AutoFocusDefault.mixZoomPosition  = 0;
	 if(cpstFuncSwitch->ZoomFocusEnable || cpstFuncSwitch->SupportNoMcuDome)
	{
		pstDevInfo->AutoFocusDefault.PTZVersion = 1;
	}
	else
	{
		pstDevInfo->AutoFocusDefault.PTZVersion = 0;	
	}
	if(cpstFuncSwitch->c32UserNameFlag)
	{
		pstDevInfo->s8UserNameFlag = 1;
	}
	if(cpstFuncSwitch->DualTalkEnable)
	{
		#if defined(_SDK_SC327DE_128M_) || defined(_SDK_SC335X_16M_)
			pstDevInfo->s8TalkMode = 1;
		#else
			pstDevInfo->s8TalkMode = 3;
		#endif
	}
#ifdef SUPPORT_VE_VIRTUAL_I
	if(cpstFuncSwitch->VirtualIFrameEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->ControlBit,CTBIT1_E);
	}
#endif
	if(cpstKeyParam->SupportSdCard)
	{
		SET_BIT_UNINT(&pstDevInfo->ControlBit,CTBIT2_E);
	}
	if(cpstFuncSwitch->IECustomer == CUSTOMER_URMET && cpstFuncSwitch->UrmetHttpEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->ControlBit,CTBIT6_E);
	}
	if(cpstFuncSwitch->HttpsEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->ControlBit,CTBIT9_E);
	}
	if(cpstFuncSwitch->IRlightEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->ControlBit,CTBIT10_E);
	}
	if(cpstFuncSwitch->IRlightTime)
	{
		SET_BIT_UNINT(&pstDevInfo->ControlBit,CTBIT11_E);
	}
	if(cpstFuncSwitch->HidenGPIOAuto)
	{
		SET_BIT_UNINT(&pstDevInfo->ControlBit,CTBIT12_E);
	}
	if(cpstFuncSwitch->IECustomer== CUSTOMER_HIVIEWER)
	{
		SET_BIT_UNINT(&pstDevInfo->ControlBit,CTBIT13_E);
	}
#ifdef _SUPPORT_AUDIODETECTION_
	if(cpstFuncSwitch->SoundDetectionEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->ControlBit, CTBIT15_E);
	}

	if(cpstFuncSwitch->SupportRSD)
	{
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_171);
	}
#endif
	if(cpstFuncSwitch->FTPVideoEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->ControlBit,CTBIT16_E);
	}
#if defined(_UI_5_0_) && !defined(_SDK_FLASH_8M_)
	SET_BIT_UNINT(&pstDevInfo->ControlBit,CTBIT22_E);
#endif
#ifdef _SUPPORT_FTPUPGRADE_
	if(cpstFuncSwitch->FtpUpgradeEnable)
	{	
		SET_BIT_UNINT(&pstDevInfo->ControlBit, CTBIT25_E);
	}
#endif
	if(cpstFuncSwitch->MotionSearchFlag)
	{
		SET_BIT_UNINT(&pstDevInfo->ControlBit,CTBIT28_E);
	}
	if(cpstFuncSwitch->IECustomer != CUSTOMER_ZIP && cpstFuncSwitch->IECustomer != CUSTOMER_LOREX && \
	    cpstFuncSwitch->IECustomer != CUSTOMER_NELLYS && CUSTOMER_SPECO != cpstFuncSwitch->IECustomer && \
	    cpstFuncSwitch->IECustomer != CUSTOMER_URMET)
	{
		SET_BIT_UNINT(&pstDevInfo->ControlBit,CTBIT29_E);
	}
#ifdef _SUPPORT_INT_V3_
    if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_OD))
    {
        CLR_BIT_UNINT(&pstDevInfo->ControlBit2,COBIT4_E);
        SET_BIT_UNINT(&pstDevInfo->ControlBit2,COBIT0_E);
    }
    else
#endif
    {
        SET_BIT_UNINT(&pstDevInfo->ControlBit2,COBIT4_E);
        CLR_BIT_UNINT(&pstDevInfo->ControlBit2,COBIT0_E);
    }

	if(cpstFuncSwitch->IsRsDomeProduct == RS_TRUE)
	{
		SET_BIT_UNINT(&pstDevInfo->ControlBit2,COBIT5_E);
		SET_BIT_UNINT(&pstDevInfo->ControlBit2,COBIT6_E);
		if(pIpcJParmManage().getFuncSwitch()->SupportPIRIS)
		{
			SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_154);
		}
	}


	SET_BIT_UNINT(&pstDevInfo->ControlBit2,COBIT7_E);
	SET_BIT_UNINT(&pstDevInfo->ControlBit2,COBIT8_E);
	SET_BIT_UNINT(&pstDevInfo->ControlBit2, COBIT10_E);
	SET_BIT_UNINT(&pstDevInfo->ControlBit2,COBIT16_E);	// cancel wb indoor mode
#ifdef _SUPPORT_IPEYE_
	if(cpstFuncSwitch->IPEYEEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->ControlBit2,COBIT17_E);
	}
#endif
	if(cpstFuncSwitch->IntelligentPlusPIR)
	{
		SET_BIT_UNINT(&pstDevInfo->ControlBit2,COBIT18_E);
	}
#ifdef _SUPPORT_EMAIL_
	SET_BIT_UNINT(&pstDevInfo->ControlBit2, COBIT21_E);
#endif
#ifdef _SUPPORT_CLOUDSTORAGE_
#if 0
    if(cpstFuncSwitch->DropBoxEnable == RS_FALSE)
    {
    	SET_BIT_UNINT(&pstDevInfo->ControlBit2, COBIT22_E);
    }
#endif
    SET_BIT_UNINT(&pstDevInfo->ControlBit2, COBIT22_E);     // check ?????
#endif
	SET_BIT_UNINT(&pstDevInfo->ControlBit2,COBIT26_E);		//  mtk  ?????  check 
#ifdef _SUPPORT_NETHDD_
	if(cpstFuncSwitch->NasEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->ControlBit2,COBIT28_E);
	}
#endif
	if(cpstFuncSwitch->IECustomer == CUSTOMER_EVERFOCUS)
	{
		#if defined(_SUPPORT_PARAM_COMPRESS_) && defined(_SUPPORT_PARAM_ENCRYPTION_)
		pstDevInfo->ClientAutoLogoutTime = cpstSysGenParam->ClientAutoLogoutTime;
		#endif
	}
#ifdef _SUPPORT_FTPUPGRADE_
	if(cpstFuncSwitch->FtpUpgradeEnable)
	{	
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_4);
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_155);
	}
#endif

#ifdef _SUPPORT_NETWORK_IEEE8021X_	
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_138);  
#endif

	if(cpstFuncSwitch->BLCSliderEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_5);		//  mtk check ????
	}
	if((cpstFuncSwitch->FloodLightFlag || cpstFuncSwitch->SMDFloodLightFlag) && \
	cpstFuncSwitch->IECustomer != CUSTOMER_LOREX && cpstFuncSwitch->IECustomer != CUSTOMER_SWANN)
	{
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_10);
	}
	if(cpstFuncSwitch->SupportImageSearch)
	{
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_11);
	}
	SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_13);
	if(cpstFuncSwitch->BlackWhiteColorEnable)
	{
		
	}
	if(cpstFuncSwitch->HLCEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_17);
	}
#if defined(_UI_5_0_) && !defined(_SUPPORT_INT_V3_)
    SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_18);
	SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_20); 
#endif
#ifdef _UI_5_0_
	SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_23);	
#endif
	SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_24);
#ifdef _SUPPORT_INT_V3_
	if(CIntelligent::Instance()->HasChnSupportIntType() && !(cpstFuncSwitch->DoubleEyeEnable) && \
		!(cpstFuncSwitch->FishEyeEnable) && !(cpstFuncSwitch->FishEyeResolutionEnable))
	{
	
	#ifdef _SUPPORT_INT_V3_
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_76);
		CLR_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_50);

		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
		{
			SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_25);
			SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_26);
		}
		else
		{
			SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_19);
		}

		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
		{
			SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_3);
			if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_FR))
			{	
				SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_39);
			}
			SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_132);
		}
		else
		{
			SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_21);
		}

		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_HEATMAP))
		{
			SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_133);
		}

		if(0 == CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
		{
			SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_20);
		}

		if((0 == CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID)) && \
			(0 == CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD)) && \
			(0 == CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD)))
		{
			SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_18);
		}

		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
		{
			SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_152);
		}

		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
		{
			SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_153);
		}

		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
		{
			SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_169);
		}
	#endif
	}

	if(cpstFuncSwitch->SupportAIv2Analisys)
	{
		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
		{
			SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_6);	// For VMS
			SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_7);
		}

		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD) || \
			CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID) || \
			CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
		{
			SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_32);
		}

		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_93);
	}
#endif

	if(pIpcJParmManage().getFuncSwitch()->SupportSirenAudioType == RS_TRUE)
	{
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_97);
	}

	if(cpstFuncSwitch->IECustomer == CUSTOMER_CCTV_DIRECT)
	{
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_27);
	}
	if(cpstFuncSwitch->WaterMarkEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_29);
	}
	if(!cpstFuncSwitch->DdnsEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_34);
	}
	if(!cpstFuncSwitch->UpnpEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_36);
	}
	if(!cpstFuncSwitch->EmailEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_37);
	}
	if(!cpstFuncSwitch->IPFilterFlag)
	{
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_38);
	}
#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
    SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_40);	
    SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_41);
#endif
#ifdef _UI_5_0_
    SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_45);	
#endif
	SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_49);	//if play the huaxiankuang anniu

	if(cpstFuncSwitch->MulticastEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_51);
	}
#ifdef _SUPPORT_LILINHTTP_
	if(CHK_BIT_BYTE(&cpstKeyParam->LilinFuncsFeature, 0))
	{
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_52);
	}
#endif

#ifdef _SUPPORT_NETHDD_
#endif

#ifdef _SUPPORT_STREAM_FOURTH_
	SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_61);
#endif
	SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_69);
    if(cpstFuncSwitch->AntiFlicker && cpstFuncSwitch->SupportHDPROFlickerCtrl == RS_FALSE)
    {
        SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_77);
    }
	if(cpstFuncSwitch->SupportLarga)
	{
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_80);
	}

	if(cpstFuncSwitch->SupportFullColorMode)
	{
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_157);
	}

	if(cpstFuncSwitch->DualTalkEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_143);
	}
	if(cpstFuncSwitch->AudioShowFlag)
	{
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_146);
	}
#if defined(__PLATFORM_NT9852X__)
	SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_147);
#endif

#ifdef SUPPORT_MULITEDITABLE_OSD
    SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_89);
#endif

	SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0],CoBitAry_91);//wy  NVR AI PLD lcd

#ifdef SUPPORT_PWM_IRLED_CONTROL
	if((cpstFuncSwitch->LEDType > 1 && (cpstFuncSwitch->LED1ControlType > 0 || cpstFuncSwitch->LED2ControlType > 0)) || \
    	(cpstFuncSwitch->LEDType > 0 && cpstFuncSwitch->LED1ControlType > 0))
	{
    	SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_95);
        SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_103);
	}
	else if(cpstFuncSwitch->WarmLightEnable > 0 && cpstFuncSwitch->WarmLightControlType > 0)
	{
    	SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_95);
        SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_103);
    	SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_104);
	}
#endif

#ifdef _SUPPORT_NETWORK_WIFI_
    if(cpstFuncSwitch->WirelessEnable || cpstFuncSwitch->WifiEnable)
    {
        SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_112);
    }
#endif

    if(cpstFuncSwitch->RedBlueLightEnable)
    {
       SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_156);
    }

	if(cpstFuncSwitch->RecToFileEnable)
	{
		SET_BIT_UNINT(&pstDevInfo->u32ControlBitArray[0], CoBitAry_175);
	}
	pstDevInfo->u16DevTypeFlag |= (0x1 << 2);
	if(cpstFuncSwitch->IECustomer == CUSTOMER_SPECO)
	{
		if((strncmp(cpstKeyParam->ProductType, "RS-CH226M2C-S-28PW",strlen("RS-CH226M2C-S-28PW")) == 0) || \
		    (strncmp(cpstKeyParam->ProductType, "RS-CH226M2C-TF-28PW",strlen("RS-CH226M2C-TF-28PW")) == 0))
		{
			pstDevInfo->specoPID = 0x7000;
		}
		else if((strncmp(cpstKeyParam->ProductType, "RS-CH228M2NN-2812PW",strlen("RS-CH228M2NN-2812PW")) == 0) || \
		    (strncmp(cpstKeyParam->ProductType, "RS-CH228M2NN-A2812PW",strlen("RS-CH228M2NN-A2812PW")) == 0))
		{
			pstDevInfo->specoPID = 0x7002;
		}
		else if((strncmp(cpstKeyParam->ProductType, "RS-CH628M2FA-2812PW",strlen("RS-CH628M2FA-2812PW")) == 0) || \
		    (strncmp(cpstKeyParam->ProductType, "RS-CH628M2FA-A2812PW",strlen("RS-CH628M2FA-A2812PW")) == 0))
		{
			pstDevInfo->specoPID = 0x7003;
		}
		else if(strncmp(cpstKeyParam->ProductType, "RS-CH628M2R-28PW",strlen("RS-CH628M2R-28PW")) == 0)
		{
			pstDevInfo->specoPID = 0x7001;
		}
		else
		{
			pstDevInfo->specoPID = 0x7000;
		}
	}

#if (defined(_SUPPORT_INT_V3_)) && \
	(defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__))
    for(RS_S32 i = 0; i < 16; i++)
	{
    	// pstDevInfo->modelVersion[i] = CIntAnalyse::Instance()->GetModelVersion(i);
    }
#endif

#if defined(__PLATFORM_MTK_SSC335X__) || defined(_SDK_SC30KD_64M_) || defined(__PLATFORM_MTK_SSC327DE__)
    pstDevInfo->u32PlayBackMaxNum = 1;
#endif
	pstDevInfo->isFirstLogin = cpstUserParam->FirstLoginFlag;

#if 1 //def _SUPPORT_NETWORK_WIFI_
	rs_memcpy_s(pstDevInfo->http_api_version, sizeof(pstDevInfo->http_api_version), HTTP_API_VERSION_VALUE, sizeof(pstDevInfo->http_api_version));
	#ifdef _SUPPORT_RSHTTPAPI_
	pstDevInfo->support_http_api_config_net = 1;
	#else 
	pstDevInfo->support_http_api_config_net = 0;
	#endif
	pstDevInfo->https_port = (short)pHttpsParam->HttpsPort;	
#endif

	/*
 
	*	[DEVINFO_S]
	*	Added or subtracted code according to the structure order,
	*  and no random modification of this function code is prohibited.
	*
	**/
	if(cpstFuncSwitch->u8IOAlarmInNum && (cpstFuncSwitch->IECustomer == CUSTOMER_VIPAKS))
	{
		ALARM_INFO_S stAlarmInfo{};
		stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
		stAlarmInfo.AlarmType = IO_ALARM_STATE_CHANGE_E;
		AlarmList::Instance()->WriteAlarmIntoList(&stAlarmInfo);
	}

	return 0;
}

RS_S32 RsPrivate::GetDevChnInfo(RS_VOID * pDevChnsInfo, RS_S32 s32ChnNum)
{
	DEBUG("OK");
	DEVCHN_INFO_S * pstDevChn = (DEVCHN_INFO_S *)pDevChnsInfo;
	
	if(!pstDevChn)
	{
		return -1;
	}

	pstDevChn->u8ChannelNum = MAX_CHN_NUM;
	
	RS_U32 structSize = sizeof(DEVCHN_INFO_S);
	RS_BOOL bNeedShowGM = RS_TRUE;
	RS_BOOL bNeedShowGI = RS_TRUE;
	RS_U8 RecordState[BITS_TO_BYTES(MAX_CHN_NUM)] = {0};
	
	for(RS_S32 chn = 0; chn < MAX_CHN_NUM; chn++)
	{
		if(AlarmManage::Instance()->CheckInAlarm(ALARM_IO) && bNeedShowGI == RS_TRUE)
		{
			SET_BIT_UNINT((BYTE *)&pstDevChn->u8IOState, chn);
		}

		if(AlarmManage::Instance()->CheckInAlarm(ALARM_IO) && bNeedShowGM == RS_TRUE)
		{
			SET_BIT_UNINT((BYTE *)&pstDevChn->u8MDState, chn);
		}

		//const IpcSysJsonPara::RecGeneralParam_t* pRecGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RecGeneralParam_t>(IpcSysJsonPara::TYPE_RECORD_GENERAL);
		const IpcSysJsonPara::RecGeneralParam_t* pRecGenParam = NULL;
		GetStructPtrM(pRecGenParam, IpcSysJsonPara::RecGeneralParam_t, IpcSysJsonPara::TYPE_RECORD_GENERAL);
		if(pRecGenParam[chn].ChnSwitch == SWITCH_ON)
		{
			if(CHK_BIT(RecordState, chn))
			{
				SET_BIT_UNINT((BYTE *)&pstDevChn->u8RecState, chn);
			}
		}

		if(pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
		{
			//const IpcSysJsonPara::StorageDevParam_t* pStorage = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::StorageDevParam_t>(IpcSysJsonPara::TYPE_STORAGE_DEVICE);
			const IpcSysJsonPara::StorageDevParam_t* pStorage = NULL;
			GetStructPtrM(pStorage, IpcSysJsonPara::StorageDevParam_t, IpcSysJsonPara::TYPE_STORAGE_DEVICE);
			HDD_STATE_E hddState[MAX_REC_HDD_NUM];
			for(RS_S32 hdd = 0; hdd < CHddManage::Instance()->GetMaxHddNum(); hdd++)
			{
				CHddManage::Instance()->UpdateHddStatus();
				CHddManage::Instance()->GetHddState(hddState);
				if(hddState[hdd] == HDDS_OK || (hddState[hdd] == HDDS_FULL && pStorage->OverWriteSwitch))
				{
					pstDevChn->u8HddState = RSNET_HDDSTATUS_OK;
				}
				else
				{
					pstDevChn->u8HddState = RSNET_HDDSTATUS_FERROR;
				}
			}
		}
		else
		{
			pstDevChn->u8HddState = RSNET_HDDSTATUS_OK;
		}
		pstDevChn->u8CurChnState = 2;
		pstDevChn->u32Abilities = 7;
	}	

	return structSize;
}
#endif


RS_U64 RsPrivate::GetDevType()
{
	return RSIPC_DEVICE_CODE;
}

RS_S32 RsPrivate::GetDeviceName(RS_S8 *ps8DeviceNameBuffer)
{
	DEBUG("OK");
	if(!ps8DeviceNameBuffer)
	{
		return -1;
	}
	//const IpcSysJsonPara::KeyParam_t* cpstKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
	const IpcSysJsonPara::KeyParam_t* cpstKeyParam = NULL;
	GetStructPtrM(cpstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
	rs_memcpy_s(ps8DeviceNameBuffer, sizeof(cpstKeyParam->DeviceName), cpstKeyParam->DeviceName, sizeof(cpstKeyParam->DeviceName));
	return 0;
}

RS_S32 RsPrivate::GetDevChnNum()
{
	DEBUG("OK");
    return MAX_CHN_NUM;
}

RS_S32 RsPrivate::GetMaxUserNum()
{
	DEBUG("OK");
	return MAX_USER_NUM;
}

RS_S32 RsPrivate::GetDevHddNum()
{
	DEBUG("OK");
	return MAX_REC_HDD_NUM;
}

RS_S32 RsPrivate::GetImageWidth(RS_U32 u32Chn, RS_U32 *pu32ImageWidth, RS_U32 *pu32ImageHight)
{
	DEBUG("OK");
	if(!pu32ImageWidth || !pu32ImageHight || (u32Chn < 0 || u32Chn >= MAX_CHN_NUM))
	{
		return -1;
	}

	//const IpcSysJsonPara::MainStreamParam_t* pMainStreamParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);
	const IpcSysJsonPara::MainStreamParam_t* pMainStreamParam = NULL;
	GetStructPtrM(pMainStreamParam, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);		
	if(pMainStreamParam[u32Chn].Resolution < RES_MAX)
	{
		Size_t size = GetImageSize((Resolution_E)pMainStreamParam[u32Chn].Resolution);
		*pu32ImageWidth = size.w;
		*pu32ImageHight = size.h;
	}
	else
	{
		DEBUG("Error Resolution = %d\n",pMainStreamParam[u32Chn].Resolution);
	}
	return 0;
}

RS_S32 RsPrivate::GetSystemTime(DateTime *pSystemTime)
{
	DEBUG("OK");
	if(!pSystemTime)
	{
		return -1;
	}
	DateTime_t dateTime = SysTimeManage::GetSysTime();
	pSystemTime->Year   = dateTime.year;
	pSystemTime->Month  = dateTime.month;
	pSystemTime->Day    = dateTime.day;
	pSystemTime->Hour   = dateTime.hour;
	pSystemTime->Minute = dateTime.minute;
	pSystemTime->Second = dateTime.second;
	return 0;
}

RS_S32 RsPrivate::SetSystemTime(DateTime *pTime)
{
	DEBUG("OK");
	if(!pTime)
	{
		return -1;
	}
	 
	#ifndef __PLATFORM_MTK_SSC327DE__
	DateTime_t dateTime;
	dateTime.year   = pTime->Year;
	dateTime.month  = pTime->Month;
	dateTime.day    = pTime->Day;
	dateTime.hour   = pTime->Hour;
	dateTime.minute = pTime->Minute;
	dateTime.second = pTime->Second;
	SysTimeManage::SetSysTime(&dateTime);
	#else
	privatetask::NetSetTimePrivateArg stNetSetTimePrivateArg;
	stNetSetTimePrivateArg.pstDateTime = pTime;
	stNetSetTimePrivateArg.pTzone = nullptr;
	privatetask::PrivateExecutor::Instance()->pushTask(privatetask::Private_Task_Type_SetSysTime, &stNetSetTimePrivateArg);
	#endif
	return 0;
}

RS_S32 RsPrivate::SetSysTime(DateTime *pTime, const S8 *pTzone )
{
	DEBUG("OK");
	if(!pTime)
	{
		return -1;
	}
	 
	#ifndef __PLATFORM_MTK_SSC327DE__
	DateTime_t dateTime;
	dateTime.year   = pTime->Year > 2000 ? pTime->Year : pTime->Year + 2000;
	dateTime.month  = pTime->Month;
	dateTime.day    = pTime->Day;
	dateTime.hour   = pTime->Hour;
	dateTime.minute = pTime->Minute;
	dateTime.second = pTime->Second;
	SysTimeManage::SetSysTime(&dateTime);
	#else
	privatetask::NetSetTimePrivateArg stNetSetTimePrivateArg;
	stNetSetTimePrivateArg.pstDateTime = pTime;
	stNetSetTimePrivateArg.pTzone = (char*)pTzone;
	privatetask::PrivateExecutor::Instance()->pushTask(privatetask::Private_Task_Type_SetSysTime, &stNetSetTimePrivateArg);
	#endif
	return 0;
}

RS_S32 RsPrivate::bcastSetsysTime(DateTime *pTime, int pTzone )
{
	#ifdef _SUPPORT_NETWORK_WIFI_
	if(!pIpcJParmManage().getFuncSwitch()->WirelessEnable && !pIpcJParmManage().getFuncSwitch()->WifiEnable)
	{
		return -1;
	}
	else
	{
		if(!RsWpaCtrlAdapter::Instance()->GetAPModeInitStatus())
		{
			DEBUG("no APmode");
			return -1;
		}
	}
	
	static int lastmodifytm = 0;
	
	if(	!VALID_MONTH(pTime->Month) || !VALID_DAY(pTime->Day)\
		|| !VALID_HOUR(pTime->Hour) || !VALID_MINUTE(pTime->Minute) || !VALID_SECOND(pTime->Second))
	{
		DEBUG("error time <%04d-%02d-%02d %02d:%02d:%02d> ...", \
            pTime->Year, pTime->Month, pTime->Day, pTime->Hour, pTime->Minute, pTime->Second);
        return -1;
	}
	int curtime = pTime->Second + pTime->Minute * 60 + pTime->Hour * 3600;	
	if(curtime - lastmodifytm < 120) 
	{
		CDEBUG(DBG_COLOR_RED, "too frequence opt cur<%d>, last<%d>", curtime, lastmodifytm);
		return -1;
	}else{
		lastmodifytm = curtime;
	}	

	IpcSysJsonPara::NtpParam_t stNtpParam, stNtpParamBp;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, stNtpParam);
	rs_memcpy_s(&stNtpParamBp, sizeof(stNtpParam), &stNtpParam, sizeof(stNtpParam));

	DateTime_t stDateTime;
	rs_memset_s(&stDateTime, sizeof(stDateTime), 0, sizeof(stDateTime));
	rs_memcpy_s(&stDateTime, sizeof(stDateTime), pTime, sizeof(stDateTime))

	stNtpParam.TimeZone = pTzone+20;
	GetCSTTimeZoneStr(stNtpParam.TimeZone, (RS_S8 *)stNtpParam.UTCZoneName, sizeof(stNtpParam.UTCZoneName));

    stDateTime.year += 2000;
	if(false == SysTimeManage::SetSysTime(&stDateTime))
	{
		return -1;
	}

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, stNtpParam, true);
	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_NTP, &stNtpParamBp, &stNtpParam);
	#endif
	return 0;
}

RS_S32 RsPrivate::RestartMachine()
{
	DEBUG("OK");
	ALARM_INFO_S stAlarmInfo;
	rs_memset_s(&stAlarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
	stAlarmInfo.AlarmType = DEVSTATUS_REPORT_E;
	stAlarmInfo.GeneralAlarm.s32Status = 2;
	newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
	DEBUG("ReBoot*[%s]*<%d>* Restart machine function turned on \n", __func__, __LINE__);			
	m_pMainThread->DelayRebootSystem(5);
	return 0;
}

RS_U16 RsPrivate::GetMediaPort()
{
	DEBUG("OK");
	//const IpcSysJsonPara::NetGeneralParam_t* pNetParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
	const IpcSysJsonPara::NetGeneralParam_t* pNetParam = NULL;
	GetStructPtrM(pNetParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);		
	return pNetParam->ClientPort;
}

RS_U16 RsPrivate::GetWebPort()
{
	DEBUG("OK");
	//const IpcSysJsonPara::NetGeneralParam_t* pNetParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
	const IpcSysJsonPara::NetGeneralParam_t* pNetParam = NULL;
	GetStructPtrM(pNetParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);		
	return pNetParam->u16httpsPortEx;
}

RS_U16 RsPrivate::GetMobilePort()
{
	//const IpcSysJsonPara::NetGeneralParam_t* pNetParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
	const IpcSysJsonPara::NetGeneralParam_t* pNetParam = NULL;
	GetStructPtrM(pNetParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);		
	return pNetParam->MobilePort;
}

RS_S32 RsPrivate::GetFrameRate(RS_U32 u32Channel, RS_S32 enStreamType)
{
	DEBUG("OK");
	if(u32Channel < 0 || u32Channel >= MAX_CHN_NUM)
	{
		return -1;
	}
	RS_S32 frameRate = 0;
	const IpcSysJsonPara::MainStreamParam_t* pMainStream = NULL;
	const IpcSysJsonPara::SubStreamParam_t* pSubStream = NULL;
	const IpcSysJsonPara::MobileStreamParam_t* pMobileStream = NULL;

	switch(enStreamType)
	{
		case 0:/*subStream*/
		{
			//pSubStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SubStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_SUB);
			GetStructPtrM(pSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);	
			frameRate = pSubStream[u32Channel].Fps;
		}
		break;
		case 1:/*mainStream*/
		{
			//pMainStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);
			GetStructPtrM(pMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);	
			frameRate = pMainStream[u32Channel].Fps;
		}
		break;
		case 2:/*mobileStream*/
		{
			//pMobileStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MOBILE);
			GetStructPtrM(pMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);	
			frameRate = pMobileStream[u32Channel].Fps;
		}
		break;
		case 3:/*dualTalk*/
		default:
			frameRate = -1;
			break;
	}
	return frameRate;
}

RS_S32 RsPrivate::GetDevResolution()
{
	DEBUG("OK");
	RS_S32 enDevResType = 0; 
	RS_U64 u64DevType = GetDevType();
	RS_U32 u32Val = (u64DevType >> 32) & 0xFF;

	switch ( u32Val )
	{
		case 0:/* CIF */
			enDevResType = DEV_RES_CIF;
			break;
		case 1:/* D1 */
			enDevResType = DEV_RES_D1;
			break;
		case 2:/* 720p */
			enDevResType = DEV_RES_720P;
			break;
		case 3:/* 960p */
			enDevResType = DEV_RES_960P;
			break;
		case 4:/* 1080I */
			enDevResType = DEV_RES_1080I;
			break;
		case 5:/* 1080P */
			enDevResType = DEV_RES_1080P;
			break;
		case 6:/* 3M */
			enDevResType = DEV_RES_3M;
			break;
		case 7:/* 5M */
			enDevResType = DEV_RES_5M;
			break;
		default:
			enDevResType = DEV_RES_1080P;
			break;
	}
	enDevResType = DEV_RES_1080P;
	DEBUG("-----enDevResType=%d---------", enDevResType);
	return enDevResType;
}

RS_S32 RsPrivate::GetHttpAuthType()
{
	DEBUG("OK");
	//const IpcSysJsonPara::RtspParam_t* pRtspParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RtspParam_t>(IpcSysJsonPara::TYPE_NETWORK_RTSP);
	const IpcSysJsonPara::RtspParam_t* pRtspParam = NULL;
	GetStructPtrM(pRtspParam, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);	

	RS_S32 auth = 0;  
	S32 s32AuthType = 0;
	if(pIpcJParmManage().getFuncSwitch()->RtspEnable)
	{
		s32AuthType = pRtspParam->RTSPAuthType;
	}
	auth = s32AuthType;
	return auth;
}

RS_S32 RsPrivate::GetMainthreadRunFlag()
{
	DEBUG("OK");
	if(RS_TRUE == m_pMainThread->GetMTStatus())
	{
		return 1;
	}
	else
	{
		return 0;
	}
}

RS_S32 RsPrivate::GetNetworkState(RS_U8* macaddr, RS_S32 *s32Mode, RS_U8 *pu8Ip, RS_U8 *pu8NetMask, RS_U8* pgateWay, const RS_S8 *peth)
{
    if(!peth)
    {
    	DEBUG("error interface ...");
    	return -1;
    }

	RS_S32 s32RetValue = 0;
	//const IpcSysJsonPara::NetGeneralParam_t* pstNetParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
	const IpcSysJsonPara::NetGeneralParam_t* pstNetParam = NULL;
	GetStructPtrM(pstNetParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);	

#if 1
    if(macaddr)
    {
        s32RetValue += GetMacAddress(peth, macaddr);
        if(s32RetValue)
        {
        	DEBUG("GetMacAddress: %d", s32RetValue);
        }
    }
#endif

    if(pgateWay && GetGateWayFromFile(pgateWay, peth))
    {
        DEBUG("check %s 's getwayip<%d.%d.%d.%d> invalid, default get eth0 's getwayip ...", \
                                peth, pgateWay[0], pgateWay[1], pgateWay[2], pgateWay[3]);
        if(GetGateWayFromFile(pgateWay, "eth0"))
        {
            DEBUG("check eth0 getwayip<%d.%d.%d.%d> error, give param from storage ...", \
                                pgateWay[0], pgateWay[1], pgateWay[2], pgateWay[3]);
            rs_memcpy_s(pgateWay, 4, pstNetParam->Gateway, 4);
        }
    }

    if(pu8Ip || pu8NetMask)
    {
        RS_U8 u8NoUsedIp[4] = {0};

        if(!pu8Ip)
        {
            pu8Ip = u8NoUsedIp;
        }

        s32RetValue += GetIpAndNetMask(pu8Ip, pu8NetMask, peth);
        if(s32RetValue)
        {
        	DEBUG("GetIpAndNetMask: %d", s32RetValue);
        }

        if(pu8NetMask && (RS_FALSE == CheckMaskAdress(pu8NetMask)))
        {
            DEBUG("check %s 's netmask<%d.%d.%d.%d> invalid, default get eth0 's netmask ...", \
                                    peth, pu8NetMask[0], pu8NetMask[1], pu8NetMask[2], pu8NetMask[3]);
            if(GetIpAndNetMask(u8NoUsedIp, pu8NetMask) < 0)
            {
                DEBUG("check eth0 mask<%d.%d.%d.%d> netmask error, give param from storage ...", \
                                    pu8NetMask[0], pu8NetMask[1], pu8NetMask[2], pu8NetMask[3]);
                rs_memcpy_s(pu8NetMask, 4, pstNetParam->Netmask, 4);
            }
        }
    }

    if(s32Mode)
    {
#if defined(_UI_5_0_)
        if(CHK_BIT(&pstNetParam->NetworkMode, PPPOE))
        {
            *s32Mode = PPPOE;
        }
        else if(CHK_BIT(&pstNetParam->NetworkMode, WIFI))
        {
            *s32Mode = WIFI;
        }
        else if(CHK_BIT(&pstNetParam->NetworkMode, DHCP))
        {
            *s32Mode = DHCP;
        }
#else
        if(pstNetParam->NetworkMode == PPPOE)
        {
            *s32Mode = PPPOE;
        }
        else if(pstNetParam->NetworkMode == WIFI)
        {
            *s32Mode = WIFI;
        }
        else if(pstNetParam->NetworkMode == DHCP)
        {
            *s32Mode = DHCP;
        }
#endif
        else
        {
            *s32Mode = STATIC;
        }
    }

	return s32RetValue;
}

RS_S32 RsPrivate::GetDnsAddrs(RS_U8 (*pu8Dns)[4], RS_S32 s32DnsNum)
{
	DEBUG("OK");
	if(!pu8Dns)
	{
		return -1;
	}

	IpcSysJsonPara::NetGeneralParam_t stNetParam;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, stNetParam);

    if(GetDnsAddr(pu8Dns[0]) > 0)
    {
        if(memcmp(stNetParam.Dns1, pu8Dns[0], 4) != 0)
        {
            rs_memcpy_s(stNetParam.Dns1, 4, pu8Dns[0], 4);
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, stNetParam, false);
        }
    }

    for (RS_S32 i = 0; i < 4; i++ )
    {
        pu8Dns[0][i] = stNetParam.Dns1[i];
        pu8Dns[1][i] = stNetParam.Dns2[i];
    }

	return 0;
}

RS_S32 RsPrivate::GetHostname(RS_S8 *ps8Hostname)
{
	DEBUG("OK");
	if(!ps8Hostname)
	{
		return -1;
	}

	//const IpcSysJsonPara::DdnsParam_t* pDdnsParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::DdnsParam_t>(IpcSysJsonPara::TYPE_NETWORK_DDNS);
	const IpcSysJsonPara::DdnsParam_t* pDdnsParam = NULL;
	GetStructPtrM(pDdnsParam, IpcSysJsonPara::DdnsParam_t, IpcSysJsonPara::TYPE_NETWORK_DDNS);	
	rs_strncpy_s(ps8Hostname, sizeof(pDdnsParam->HostName), pDdnsParam->HostName, sizeof(pDdnsParam->HostName));
	return 0;
}

#ifdef _SUPPORT_DDNS_
RS_S32 RsPrivate::DDNSTest()
{
	DEBUG("OK");
	return MainThread::Instance()->DDNSTest();
}

RS_S32 RsPrivate::DdnsParamAdapter(RS_VOID* pDdnsSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pDdnsSet)
	{
		return -1;
	}
	RSNet_DDNSSet_t *pDDNSset = (RSNet_DDNSSet_t *)pDdnsSet;
	RS_U8 structSize = sizeof(RSNet_DDNSSet_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::DdnsParam_t* pDdns = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::DdnsParam_t>(IpcSysJsonPara::TYPE_NETWORK_DDNS);
		const IpcSysJsonPara::DdnsParam_t* pDdns = NULL;
		GetStructPtrM(pDdns, IpcSysJsonPara::DdnsParam_t, IpcSysJsonPara::TYPE_NETWORK_DDNS);	
		//const IpcSysJsonPara::KeyParam_t* pkeyParam =  pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
		const IpcSysJsonPara::KeyParam_t* pkeyParam = NULL;
		GetStructPtrM(pkeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
		pDDNSset->DDNSUseFlag = pDdns->DDNSUseFlag;
		pDDNSset->extendDDNS  = pDdns->extendDDNS;
		pDDNSset->UseDDNS     = pDdns->DdnsSwitch;
		rs_memcpy_s(pDDNSset->HostName, sizeof(pDDNSset->HostName), pDdns->HostName, sizeof(pDdns->HostName));
		rs_memcpy_s(pDDNSset->UserName, sizeof(pDDNSset->UserName), pDdns->UserName, sizeof(pDdns->UserName));
		rs_memcpy_s(pDDNSset->UserPW,   sizeof(pDDNSset->UserPW), pDdns->Password, sizeof(pDdns->Password));

		if( pDdns->ServerAddr[0]==URMETDDNS2)
		{
		    rs_strcpy_s((char *)pDDNSset->HostName, sizeof(pDDNSset->HostName), "URMET");
			rs_strcpy_s((char *)pDDNSset->UserName, sizeof(pDDNSset->UserName), "URMET");
			rs_strcpy_s((char *)pDDNSset->UserPW,   sizeof(pDDNSset->UserPW), "URMET");
		}

		if(pDdns->ServerAddr[0] == URMETDDNS)
		{
			rs_memcpy_s(pDDNSset->DDNSID, 12, pkeyParam->ServiceIDEx, 12);
		}
		else
		{
			rs_memcpy_s(pDDNSset->DDNSID, 12, pkeyParam->ServiceID, 12);
		}
		pDDNSset->ServerAddr = pDdns->ServerAddr[0];
		pDDNSset->StructSize = structSize;
	}
	else
	{
		if(size < structSize)
		{
			RSNet_DDNSSet_t tmpDdnsSet;
			DdnsParamAdapter(&tmpDdnsSet, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pDDNSset+size, structSize-size, (RS_S8*)&tmpDdnsSet+size, structSize-size);
		}

		IpcSysJsonPara::DdnsParam_t ddnsParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_DDNS, ddnsParam);
		ddnsParam.DDNSUseFlag = pDDNSset->DDNSUseFlag;
		ddnsParam.extendDDNS  = pDDNSset->extendDDNS;
		ddnsParam.DdnsSwitch = pDDNSset->UseDDNS;
		rs_memcpy_s(ddnsParam.HostName, sizeof(ddnsParam.HostName), pDDNSset->HostName, sizeof(ddnsParam.HostName));
		rs_memcpy_s(ddnsParam.UserName, sizeof(ddnsParam.UserName), pDDNSset->UserName, sizeof(ddnsParam.UserName));
		rs_memcpy_s(ddnsParam.Password, sizeof(ddnsParam.Password), pDDNSset->UserPW,   sizeof(ddnsParam.Password));
		ddnsParam.ServerAddr[0] = pDDNSset->ServerAddr;
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_DDNS, ddnsParam, true);
	}
	return 0;
}
#endif

RS_S32 RsPrivate::FocusPointSetParamAdapter(RS_VOID* pFocusPointSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	ReadOnlyparam_t stReadOnlyparam;
	RSNet_FocusPointSet_t *pstFocusPoint = (RSNet_FocusPointSet_t *)pFocusPointSet;
	if(!pstFocusPoint)
	{
		return -1;
	}
	if(bDirection == ParamToNet)
	{
	}
	else
	{
		pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
		rs_memcpy_s(stReadOnlyparam.FocusPoint.focus, sizeof(stReadOnlyparam.FocusPoint.focus), pstFocusPoint->focus ,sizeof(stReadOnlyparam.FocusPoint.focus));
		stReadOnlyparam.AfParmFlag = 5;
		if(pIpcJParmManage().readonly_param()->WriteBackupParam(&stReadOnlyparam) == RS_FALSE)
		{
			DEBUG("fun:%s, line:%d, write failed\n", __FUNCTION__, __LINE__);
			return -1;
		}
		DEBUG("ReBoot*[%s]*<%d>*The restart flag is set\n", __func__, __LINE__);	
		m_pMainThread->m_RebootSystemFlag = 1;
	}
	return 0;
}

RS_VOID RsPrivate::GetChannelName(std::string &name, std::string &devname, int ch)
{
	DEBUG("OK");
	//const IpcSysJsonPara::KeyParam_t* pstKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
	const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
	GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
	if(ch == 0)
	{
		DEBUG("pKeyParam->DeviceName = %s\n", pstKeyParam->DeviceName);
		name = "CH1";
		devname = std::string(pstKeyParam->DeviceName);
	}
	return;
}

RS_S32 RsPrivate::BaseInfoParamAdapter(RS_VOID* pBaseInfoSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pBaseInfoSet)
	{
		return -1;
	}
	RSNet_SystemBaseInfo_t *pBaseInfo = (RSNet_SystemBaseInfo_t *)pBaseInfoSet;
	RS_U32 structSize = sizeof(RSNet_SystemBaseInfo_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::KeyParam_t* pstKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
		const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
		GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
		//const IpcSysJsonPara::SysGeneralParam_t* pstSysGeneralParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SysGeneralParam_t>(IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
		const IpcSysJsonPara::SysGeneralParam_t* pstSysGeneralParam = NULL;
		GetStructPtrM(pstSysGeneralParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
		IpcSysJsonPara::FuncSwitch_t* pTmpFuncSwitch = const_cast<IpcSysJsonPara::FuncSwitch_t*>(pIpcJParmManage().getFuncSwitch());
		
		rs_memcpy_s(pBaseInfo->DeviceName, sizeof(pBaseInfo->DeviceName), pstKeyParam->DeviceName, sizeof(pstKeyParam->DeviceName));
		rs_memcpy_s(pBaseInfo->SoftwareVer, sizeof(pBaseInfo->SoftwareVer), pIpcJParmManage().getFuncSwitch()->AppVersion, sizeof(pIpcJParmManage().getFuncSwitch()->AppVersion));
		rs_memcpy_s(pBaseInfo->IEVer, sizeof(pBaseInfo->IEVer), pIpcJParmManage().getFuncSwitch()->IEVersion, sizeof(pstKeyParam->IEVer));
#ifdef _SUPPORT_NETWORK_P2PPUSH_
		//const IpcSysJsonPara::P2PParam_t* pstP2pParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::P2PParam_t>(IpcSysJsonPara::TYPE_NETWORK_P2P);
		const IpcSysJsonPara::P2PParam_t* pstP2pParam = NULL;
		GetStructPtrM(pstP2pParam, IpcSysJsonPara::P2PParam_t, IpcSysJsonPara::TYPE_NETWORK_P2P);
		if(P2P_RST_TUTK == m_pMainThread->GetP2pType())
		{
			rs_memcpy_s(pBaseInfo->P2pUID, sizeof(pBaseInfo->P2pUID), pstP2pParam->Uid+3, sizeof(pstP2pParam->Uid)-3);
		}
		else
		{
			rs_memcpy_s(pBaseInfo->P2pUID, sizeof(pBaseInfo->P2pUID), pstP2pParam->Uid, sizeof(pstP2pParam->Uid));
		}
#endif

		RS_S8 macAddr[36] = {0};
		rs_sprintf_s(macAddr, sizeof(macAddr), "%02X-%02X-%02X-%02X-%02X-%02X", \
							(pstKeyParam->MacAddr[0] & 0xFF), (pstKeyParam->MacAddr[1] & 0xFF), \
							(pstKeyParam->MacAddr[2] & 0xFF), (pstKeyParam->MacAddr[3] & 0xFF), \
							(pstKeyParam->MacAddr[4] & 0xFF), (pstKeyParam->MacAddr[5] & 0xFF));
		rs_memcpy_s(pBaseInfo->MacAddr, sizeof(pBaseInfo->MacAddr), macAddr, sizeof(pBaseInfo->MacAddr));
		rs_memcpy_s(pBaseInfo->DeviceType, sizeof(pBaseInfo->DeviceType), pstKeyParam->DeviceType, sizeof(pstKeyParam->DeviceType));


		if(strlen(pstKeyParam->MainBoard ) != 0 && strstr(pstKeyParam->MainBoard,"RS-") != NULL)
		{
			rs_strcpy_s((char *)pBaseInfo->HardwareVer, sizeof(pBaseInfo->HardwareVer), pstKeyParam->MainBoard + 3);
		}
		else
		{
			rs_memcpy_s(pBaseInfo->HardwareVer, sizeof(pBaseInfo->HardwareVer), pstKeyParam->MainBoard, sizeof(pstKeyParam->MainBoard));
		}
		
		
		pBaseInfo->P2pIDFlag = 1;
		if(pstSysGeneralParam->P2PSwitch == 1 || pstSysGeneralParam->P2PSwitch == 0)
		{
			pBaseInfo->P2PSwitchFlag = 1;
		}
		else
		{
			pBaseInfo->P2PSwitchFlag = 0;
		}
		pBaseInfo->Language = pTmpFuncSwitch->CurLanguage;
		pBaseInfo->TvSystem = pTmpFuncSwitch->NTSCFormat;

		pBaseInfo->StructSize = structSize;
	}
	else
	{
		if(size < structSize)
		{
			RSNet_SystemBaseInfo_t tmpBaseInfo;
			BaseInfoParamAdapter(&tmpBaseInfo, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pBaseInfo+size, structSize-size, (RS_S8*)&tmpBaseInfo+size, structSize-size);
		}

		ReadOnlyparam_t stReadOnlyParam;
		rs_memset_s(&stReadOnlyParam, sizeof(ReadOnlyparam_t), 0, sizeof(ReadOnlyparam_t));
		if(pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam) != RS_TRUE)
		{
			DEBUG("ReadBackupParam fail!");
			return -1;
		}
		
		IpcSysJsonPara::KeyParam_t stKeyParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stKeyParam);

		rs_memcpy_s(stReadOnlyParam.DeviceName, sizeof(stReadOnlyParam.DeviceName), pBaseInfo->DeviceName,  sizeof(stKeyParam.DeviceName));
		rs_memcpy_s(stReadOnlyParam.serialNum,  sizeof(stReadOnlyParam.serialNum), pBaseInfo->P2pKeyID,    sizeof(pBaseInfo->P2pKeyID));
		rs_memcpy_s(stKeyParam.DeviceName, sizeof(stKeyParam.DeviceName), pBaseInfo->DeviceName,  sizeof(stKeyParam.DeviceName));
		rs_memcpy_s(stKeyParam.ServiceID,  sizeof(stKeyParam.ServiceID), pBaseInfo->P2pKeyID,    sizeof(pBaseInfo->P2pKeyID));

		if(pIpcJParmManage().readonly_param()->WriteBackupParam(&stReadOnlyParam) == RS_FALSE)
		{
			DEBUG("WriteBackupParam fail!");
			return -1;
		}
		
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stKeyParam, true);
	}

	return 0;
}

RS_S32 RsPrivate::SystemParamInfoExAdapter(RS_VOID* pIntManage, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pIntManage)
	{
		return -1;
	}
	RSNet_SysParamInfoEx_t *pstSysParamInfo = (RSNet_SysParamInfoEx_t *)pIntManage;
	RS_U32 structSize = sizeof(RSNet_SysParamInfoEx_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::KeyParam_t* pstKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
		const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
		GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
		//const IpcSysJsonPara::SysGeneralParam_t* pstSysGeneralParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SysGeneralParam_t>(IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
		const IpcSysJsonPara::SysGeneralParam_t* pstSysGeneralParam = NULL;
		GetStructPtrM(pstSysGeneralParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
		if(pstSysGeneralParam->P2PSwitch == 1 || pstSysGeneralParam->P2PSwitch == 0)
		{
			pstSysParamInfo->bP2pIDUsed= 1;
		}
		else
		{
			pstSysParamInfo->bP2pIDUsed= 0;
		}

		
		if(pstKeyParam->ServiceID[0] == '\0')
		{
			rs_memcpy_s(pstSysParamInfo->DeviceIDEx, sizeof(pstSysParamInfo->DeviceIDEx), "000000", sizeof("000000"));
		}
		else
		{
			rs_memcpy_s(pstSysParamInfo->DeviceIDEx, sizeof(pstSysParamInfo->DeviceIDEx), pstKeyParam->ServiceID, sizeof(pstKeyParam->ServiceID));
		}
		

		if(pstKeyParam->AFVersion[0] == '\0')
		{
			rs_memcpy_s(pstSysParamInfo->AFVersion, sizeof(pstSysParamInfo->AFVersion), "20161312.000", sizeof("20161312.000"));
		}
		else
		{
			rs_memcpy_s(pstSysParamInfo->AFVersion, sizeof(pstSysParamInfo->AFVersion), pstKeyParam->AFVersion, sizeof(pstSysParamInfo->AFVersion));
		}
#ifdef _SUPPORT_LILINHTTP_
		std::string name;
		std::string model;
		name.append(pstKeyParam->DeviceType);
		LilinParamAdapter::Instance()->LilinModelMap(name, model);
		rs_sprintf_s((RS_S8 *)pstSysParamInfo->lorexModel, sizeof(pstSysParamInfo->lorexModel), "%s", model.c_str());
		pstSysParamInfo->u64SysFeature = LilinParamAdapter::Instance()->GetLilinSysFeature();
#endif

		pstSysParamInfo->StructSize = structSize;
	}
	else
	{
#ifdef _SUPPORT_NETWORK_P2PPUSH_
		if(size < structSize)
		{
			RSNet_SysParamInfoEx_t tmpSysParamInfo;
			SystemParamInfoExAdapter(&tmpSysParamInfo, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pstSysParamInfo+size, structSize-size, (RS_S8*)&tmpSysParamInfo+size, structSize-size);
		}
		RS_U8 P2PSwitchChange = 0;
		IpcSysJsonPara::SysGeneralParam_t stSysGeneralParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGeneralParam);
		if(stSysGeneralParam.P2PSwitch != pstSysParamInfo->bP2pIDUsed)
		{
			P2PSwitchChange = 1;
		}
		if(pstSysParamInfo->bP2pIDUsed)
		{
			stSysGeneralParam.P2PSwitch = 1;
		}
		else
		{
			stSysGeneralParam.P2PSwitch = 2;
		}
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGeneralParam, true);
		if(P2PSwitchChange == 1)
		{
			if(stSysGeneralParam.P2PSwitch == 2)
			{
				if(!m_pMainThread->CloseP2P())
				{
					DEBUG("Close P2P is Failed");
				}
			}
			else
			{
				if(!m_pMainThread->OpenP2P())
				{
					DEBUG("Enable P2P is Failed");
				}
			}
			P2PSwitchChange = 0;
		}
#else
	return -1;
#endif
	}
	return 0;
}

RS_S32 RsPrivate::LiveParamAdapter(RS_VOID* pSoleLiveSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("LiveParamAdapter OK");

	if(!pSoleLiveSet || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}

	RS_U32 structSize = sizeof(RSNetNew_SoleLivingset_t);
	RSNetNew_SoleLivingset_t *pSoleLiveset = (RSNetNew_SoleLivingset_t *)pSoleLiveSet;
	const IpcSysJsonPara::FuncSwitch_t* pFuncSwitch = pIpcJParmManage().getFuncSwitch();
	
	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::OSDParam_t (*pstOsdParam)[MAX_OSD_NUM] = (const IpcSysJsonPara::OSDParam_t (*)[MAX_OSD_NUM])pIpcJParmManage().GetStructPtr<IpcSysJsonPara::OSDParam_t>(IpcSysJsonPara::TYPE_LIVE_OSD);
		const IpcSysJsonPara::OSDParam_t (*pstOsdParam)[MAX_OSD_NUM] = NULL;
		GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
		//const IpcSysJsonPara::SysGeneralParam_t *pstSysGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SysGeneralParam_t>(IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
		const IpcSysJsonPara::SysGeneralParam_t* pstSysGenParam = NULL;
		GetStructPtrM(pstSysGenParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
		//const IpcSysJsonPara::CameraParam_t *pstCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
		GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		
		pSoleLiveset->ChnName2Enable    = RS_FALSE;
		pSoleLiveset->WaterMark         = 0;
		pSoleLiveset->ChnNamePosX 		= pstOsdParam[s32ChnNO][OSD_CHN_NAME].Rect.X;
		pSoleLiveset->ChnNamePosY 		= pstOsdParam[s32ChnNO][OSD_CHN_NAME].Rect.Y;
		pSoleLiveset->ChnNamePosX2      = pstOsdParam[s32ChnNO][OSD_CHN_NAME1].Rect.X;
		pSoleLiveset->ChnNamePosY2      = pstOsdParam[s32ChnNO][OSD_CHN_NAME1].Rect.Y;
		pSoleLiveset->DateTimePosX 		= pstOsdParam[s32ChnNO][OSD_PREVIEW_TIME].Rect.X;
		pSoleLiveset->DateTimePosY 		= pstOsdParam[s32ChnNO][OSD_PREVIEW_TIME].Rect.Y;
		pSoleLiveset->WaterMaskPosX		= pstOsdParam[s32ChnNO][OSD_CHN_PIC].Rect.X;
		pSoleLiveset->WaterMaskPosY		= pstOsdParam[s32ChnNO][OSD_CHN_PIC].Rect.Y;
		pSoleLiveset->ShowChnNameFlag 	= pstOsdParam[s32ChnNO][OSD_CHN_NAME].OSDSwitch;
		pSoleLiveset->ShowDateTimeFlag 	= pstOsdParam[s32ChnNO][OSD_PREVIEW_TIME].OSDSwitch;
		pSoleLiveset->ShowChnNameFlag2  = pstOsdParam[s32ChnNO][OSD_CHN_NAME1].OSDSwitch;

		pSoleLiveset->ShowChnAlarmFlag 	= pstOsdParam[s32ChnNO][OSD_CHN_ALARM].OSDSwitch;
		pSoleLiveset->SupportChnAlarmFlag = pstOsdParam[s32ChnNO][OSD_CHN_ALARM].OSDSwitch;
		pSoleLiveset->ChnAlarmPosX      = pstOsdParam[s32ChnNO][OSD_CHN_ALARM].Rect.X;
		pSoleLiveset->ChnAlarmPosY      = pstOsdParam[s32ChnNO][OSD_CHN_ALARM].Rect.Y;
		
		pSoleLiveset->TimeMode 			= pstSysGenParam->TimeMode;
		pSoleLiveset->DateMode 			= pstSysGenParam->DateMode;
		pSoleLiveset->fgAlpha           = pstOsdParam[s32ChnNO][OSD_PREVIEW_TIME].Alpha;
		pSoleLiveset->FlickerCtrl 		= pstCamera->FlickerCtrl;

		rs_memcpy_s(pSoleLiveset->ChnName,  sizeof(pSoleLiveset->ChnName),  pstOsdParam[s32ChnNO][OSD_CHN_NAME].Content,  sizeof(pSoleLiveset->ChnName));
		
		rs_memcpy_s(pSoleLiveset->ChnName2,  sizeof(pSoleLiveset->ChnName2), pstOsdParam[s32ChnNO][OSD_CHN_NAME1].Content, sizeof(pSoleLiveset->ChnName2));

		pSoleLiveset->ChannelMask       = (1 << s32ChnNO);
		pSoleLiveset->StructSize = structSize;
	}
	else
	{
		RS_BOOL SetOSDName;
		IpcSysJsonPara::OSDParam_t OsdPram[MAX_CHN_NUM][MAX_OSD_NUM], OsdPramBp[MAX_CHN_NUM][MAX_OSD_NUM];
		IpcSysJsonPara::CameraParam_t cameraParam[MAX_CHN_NUM], cameraParamBp[MAX_CHN_NUM];
		IpcSysJsonPara::CameraParam_t cameraParam_night[MAX_CHN_NUM], cameraParam_night_Bp[MAX_CHN_NUM];
		IpcSysJsonPara::MainStreamParam_t MainStreamParam[MAX_CHN_NUM], MainStreamParamBp[MAX_CHN_NUM];
		IpcSysJsonPara::SubStreamParam_t SubStreamParam[MAX_CHN_NUM], SubStreamParamBp[MAX_CHN_NUM];
		IpcSysJsonPara::MobileStreamParam_t MobileStreamParam[MAX_CHN_NUM], MobileStreamParamBp[MAX_CHN_NUM];
		IpcSysJsonPara::SysGeneralParam_t SysGenParam, SysGenParamBp;

		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, SysGenParam);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, OsdPram);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, cameraParam);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, cameraParam_night);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, MainStreamParam);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, SubStreamParam);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, MobileStreamParam);

		rs_memcpy_s(&SysGenParamBp, sizeof(SysGenParam), &SysGenParam, sizeof(SysGenParam));
		rs_memcpy_s(OsdPramBp, sizeof(OsdPram), OsdPram, sizeof(OsdPram));
		rs_memcpy_s(cameraParamBp, sizeof(cameraParam), cameraParam, sizeof(cameraParam));
		rs_memcpy_s(cameraParam_night_Bp, sizeof(cameraParam_night), cameraParam_night, sizeof(cameraParam_night));
		rs_memcpy_s(MainStreamParamBp, sizeof(MainStreamParam), MainStreamParam, sizeof(MainStreamParam));
		rs_memcpy_s(SubStreamParamBp, sizeof(SubStreamParam), SubStreamParam, sizeof(SubStreamParam));
		rs_memcpy_s(MobileStreamParamBp, sizeof(MobileStreamParam), MobileStreamParam, sizeof(MobileStreamParam));

		for(RS_S32 i= 0; i < MAX_CHN_NUM; i++)
		{
			if(CHK_BIT_UNINT(&pSoleLiveset->ChannelMask, i))
			{
				if(size < structSize)
				{
					RSNetNew_SoleLivingset_t tmpSoleLive;
					LiveParamAdapter(&tmpSoleLive, i, ParamToNet, 0);
					rs_memcpy_s((RS_S8*)pSoleLiveset+size, structSize-size, (RS_S8*)&tmpSoleLive+size, structSize-size);
				}

				if(cameraParam[i].FlickerCtrl != pSoleLiveset->FlickerCtrl)
				{
					if(pSoleLiveset->FlickerCtrl == 0 || (pIpcJParmManage().getFuncSwitch()->SupportHDPROFlickerCtrl == RS_TRUE && pSoleLiveset->FlickerCtrl == 3))/*50Hz*/
					{
						 
						if(MainStreamParam[i].Fps > 25)
						{
							 
							if(MainStreamParam[i].IFrameInterval == MainStreamParam[i].Fps)
							{
								MainStreamParam[i].IFrameInterval = 25;
							}
							
							MainStreamParam[i].Fps = 25;
							
							for(RS_S32 idx = 0;idx < 8;idx++)
							{
								if(MainStreamParam[i].RoiParam[idx].ROIBgFrameRate > 25)
								{
									MainStreamParam[i].RoiParam[idx].ROIBgFrameRate = 25;
								}
							}
						}
						if(SubStreamParam[i].Fps > 25)
						{
							 
							if(SubStreamParam[i].IFrameInterval == SubStreamParam[i].Fps)
							{
								SubStreamParam[i].IFrameInterval = 25;
							}
							
							SubStreamParam[i].Fps = 25;
							
							for(RS_S32 idx = 0;idx < 8;idx++)
							{
								if(SubStreamParam[i].RoiParam[idx].ROIBgFrameRate > 25)
								{
									SubStreamParam[i].RoiParam[idx].ROIBgFrameRate = 25;
								}
							}
						}
						if(MobileStreamParam[i].Fps > 25)
						{
							 
							if(MobileStreamParam[i].IFrameInterval == MobileStreamParam[i].Fps)
							{
								MobileStreamParam[i].IFrameInterval = 25;
							}
							
							MobileStreamParam[i].Fps = 25;
							
							for(RS_S32 idx = 0;idx < 8;idx++)
							{
								if(MobileStreamParam[i].RoiParam[idx].ROIBgFrameRate > 25)
								{
									MobileStreamParam[i].RoiParam[idx].ROIBgFrameRate = 25;
								}
							}
						}
					}
					else if(pSoleLiveset->FlickerCtrl == 1 || (pIpcJParmManage().getFuncSwitch()->SupportHDPROFlickerCtrl == RS_TRUE && pSoleLiveset->FlickerCtrl == 4))/*60Hz*/
					{
						if(MainStreamParam[i].Fps == 25)
						{
							MainStreamParam[i].Fps = 30;
							
							if(MainStreamParam[i].IFrameInterval == 25)
							{
								MainStreamParam[i].IFrameInterval = 30;
							}
							
							for(RS_S32 idx = 0;idx < 8;idx++)
							{
								if(MainStreamParam[i].RoiParam[idx].ROIBgFrameRate == 25)
								{
									MainStreamParam[i].RoiParam[idx].ROIBgFrameRate = 30;
								}
							}
						}
						
						if(SubStreamParam[i].Fps == 25)
						{
							SubStreamParam[i].Fps = 30;
							
							if(SubStreamParam[i].IFrameInterval == 25)
							{
								SubStreamParam[i].IFrameInterval = 30;
							}
							
							for(RS_S32 idx = 0;idx < 8;idx++)
							{
								if(SubStreamParam[i].RoiParam[idx].ROIBgFrameRate == 25)
								{
									SubStreamParam[i].RoiParam[idx].ROIBgFrameRate = 30;
								}
							}
						}
						
						if(MobileStreamParam[i].Fps == 25)
						{
							MobileStreamParam[i].Fps = 30;
							
							if(MobileStreamParam[i].IFrameInterval == 25)
							{
								MobileStreamParam[i].IFrameInterval = 30;
							}
							
							for(RS_S32 idx = 0;idx < 8;idx++)
							{
								if(MobileStreamParam[i].RoiParam[idx].ROIBgFrameRate == 25)
								{
									MobileStreamParam[i].RoiParam[idx].ROIBgFrameRate = 30;
								}
							}
						}
					}
				}

				if(pFuncSwitch->BlackWhiteColorEnable == RS_TRUE)
				{
					cameraParam[i].FlickerCtrl = pSoleLiveset->FlickerCtrl;
					cameraParam_night[i].FlickerCtrl = pSoleLiveset->FlickerCtrl;
				}
				else
				{
					cameraParam[i].FlickerCtrl = pSoleLiveset->FlickerCtrl;
				}

				if(i == 0)
				{
					OsdPram[i][OSD_CHN_NAME].OSDSwitch = pSoleLiveset->ShowChnNameFlag;
					OsdPram[i][OSD_CHN_NAME].OSDType   = OSD_CHN_NAME;
					OsdPram[i][OSD_CHN_NAME].Rect.X    = pSoleLiveset->ChnNamePosX;
					OsdPram[i][OSD_CHN_NAME].Rect.Y    = pSoleLiveset->ChnNamePosY;
					OsdPram[i][OSD_CHN_NAME].Alpha     = pSoleLiveset->fgAlpha;

					if(memcmp(OsdPram[i][OSD_CHN_NAME].Content, pSoleLiveset->ChnName, sizeof(OsdPram[i][OSD_CHN_NAME].Content))!= 0)
					{
						SetOSDName = RS_TRUE;
					}
					
					rs_memcpy_s(OsdPram[i][OSD_CHN_NAME].Content, sizeof(OsdPram[i][OSD_CHN_NAME].Content), pSoleLiveset->ChnName, sizeof(OsdPram[i][OSD_CHN_NAME].Content));
					

					OsdPram[i][OSD_CHN_NAME1].OSDSwitch = pSoleLiveset->ShowChnNameFlag2;
					OsdPram[i][OSD_CHN_NAME1].OSDType   = OSD_CHN_NAME1;
					OsdPram[i][OSD_CHN_NAME1].Rect.X    = pSoleLiveset->ChnNamePosX2;
					OsdPram[i][OSD_CHN_NAME1].Rect.Y    = pSoleLiveset->ChnNamePosY2;
					OsdPram[i][OSD_CHN_NAME1].Alpha     = pSoleLiveset->fgAlpha;
					rs_memcpy_s(OsdPram[i][OSD_CHN_NAME1].Content, sizeof(OsdPram[i][OSD_CHN_NAME].Content), pSoleLiveset->ChnName2, sizeof(OsdPram[i][OSD_CHN_NAME1].Content));

					OsdPram[i][OSD_PREVIEW_TIME].OSDSwitch = pSoleLiveset->ShowDateTimeFlag;
					OsdPram[i][OSD_PREVIEW_TIME].OSDType   = OSD_PREVIEW_TIME;
					OsdPram[i][OSD_PREVIEW_TIME].Rect.X    = pSoleLiveset->DateTimePosX;
					OsdPram[i][OSD_PREVIEW_TIME].Rect.Y    = pSoleLiveset->DateTimePosY;
					OsdPram[i][OSD_PREVIEW_TIME].Alpha     = pSoleLiveset->fgAlpha;
					SysGenParam.TimeMode = pSoleLiveset->TimeMode;
					SysGenParam.DateMode = pSoleLiveset->DateMode;

					OsdPram[i][OSD_CHN_ALARM].OSDSwitch = pSoleLiveset->ShowChnAlarmFlag; //wy
					OsdPram[i][OSD_CHN_ALARM].OSDSwitch = pSoleLiveset->SupportChnAlarmFlag; //wy
					OsdPram[i][OSD_CHN_ALARM].OSDType   = OSD_CHN_ALARM;
					OsdPram[i][OSD_CHN_ALARM].Rect.X    = pSoleLiveset->ChnAlarmPosX;
					OsdPram[i][OSD_CHN_ALARM].Rect.Y    = pSoleLiveset->ChnAlarmPosY;
					OsdPram[i][OSD_CHN_ALARM].Alpha	   = pSoleLiveset->fgAlpha;

					
					SysGenParam.WatermarkSwitch = pSoleLiveset->WaterMark;
					OsdPram[i][OSD_CHN_PIC].OSDSwitch = pSoleLiveset->WaterMark;
					
					
					OsdPram[i][OSD_CHN_PIC].OSDType   = OSD_CHN_PIC;
					OsdPram[i][OSD_CHN_PIC].Rect.X    = pSoleLiveset->WaterMaskPosX;
					OsdPram[i][OSD_CHN_PIC].Rect.Y    = pSoleLiveset->WaterMaskPosY;
					//OsdPram[i][OSD_CHN_PIC].Alpha     = pSoleLiveset->fgAlpha;
				}

				if(i == MAX_CHN_NUM-1)
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, MainStreamParam, false);
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, SubStreamParam, false);
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, MobileStreamParam, false);
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, cameraParam, false);
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, cameraParam_night, false);
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, SysGenParam, false);
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, OsdPram, true);
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, cameraParam, false);
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, cameraParam_night, false);
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, OsdPram, false);
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, MainStreamParam, false);
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, SubStreamParam, false);
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, MobileStreamParam, false);
				}
				
				break;
			}
		}

		if(memcmp(cameraParam, cameraParamBp, sizeof(cameraParam)))
		{
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, cameraParamBp, cameraParam);
		}

		if(memcmp(cameraParam_night, cameraParam_night_Bp, sizeof(cameraParam_night)))
		{
        	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, cameraParam_night_Bp, cameraParam_night);
		}

		if(memcmp(OsdPram, OsdPramBp, sizeof(OsdPram)))
		{
        	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_LIVE_OSD, OsdPramBp, OsdPram);
		}

		if(memcmp(&SysGenParam, &SysGenParamBp, sizeof(SysGenParam)))
		{
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_GENERAL, &SysGenParamBp, &SysGenParam);
		}
		
		if(memcmp(MainStreamParam, MainStreamParamBp, sizeof(MainStreamParam)))
		{
        	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, MainStreamParamBp, MainStreamParam);
		}

		if(memcmp(SubStreamParam, SubStreamParamBp, sizeof(SubStreamParam)))
		{
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, SubStreamParamBp, SubStreamParam);
		}

		if(memcmp(MobileStreamParam, MobileStreamParamBp, sizeof(MobileStreamParam)))
		{
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, MobileStreamParamBp, MobileStreamParam);
		}
		
		if(SetOSDName == RS_TRUE)
		{
			
			SetOSDName = RS_FALSE;
		}
	}
	return 0;
}

RS_S32 RsPrivate::Base3GInfoParamAdapter(RS_VOID* p3GInfoSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!p3GInfoSet)
	{
		return -1;
	}
	RSNet_SystemBase3GInfo_t *pBase3GInfo = (RSNet_SystemBase3GInfo_t *)p3GInfoSet;
	RS_U32 structSize = sizeof(RSNet_SystemBase3GInfo_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::Net3GParam_t* pNet3G = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::Net3GParam_t>(IpcSysJsonPara::TYPE_NETWORK_3G);
		const IpcSysJsonPara::Net3GParam_t* pNet3G = NULL;
		GetStructPtrM(pNet3G, IpcSysJsonPara::Net3GParam_t, IpcSysJsonPara::TYPE_NETWORK_3G);
		switch(pNet3G->NetworkType)
		{
			case WCDMA:
				rs_strcpy_s((RS_S8*)pBase3GInfo->SignalType, sizeof(pBase3GInfo->SignalType), "WCDMA");
				break;
			case EVDO:
				rs_strcpy_s((RS_S8*)pBase3GInfo->SignalType, sizeof(pBase3GInfo->SignalType), "EVDO");
				break;
			default:
				break;
		}

		//const IpcSysJsonPara::NetGeneralParam_t* pNetGeneral = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
		const IpcSysJsonPara::NetGeneralParam_t* pNetGeneral = NULL;
		GetStructPtrM(pNetGeneral, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
		rs_memcpy_s(pBase3GInfo->IpAddr, sizeof(pBase3GInfo->IpAddr), pNetGeneral->IPAddr, sizeof(pBase3GInfo->IpAddr));
		pBase3GInfo->StructSize = structSize;
	}
	else
	{
		if(size < structSize)
		{
			RSNet_SystemBase3GInfo_t tmpBase3GInfo;
			Base3GInfoParamAdapter(&tmpBase3GInfo, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pBase3GInfo+size, structSize-size, (RS_S8*)&tmpBase3GInfo, structSize-size);
		}
		IpcSysJsonPara::Net3GParam_t net3GParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_3G, net3GParam);
		/*
 
		*/
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_3G, net3GParam, true);
	}

	return 0;
}

RS_S32 RsPrivate::HddParamAdapter(RS_VOID* pSoleHddSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("Chn<%d>", s32ChnNO);
	if(!pSoleHddSet || (s32ChnNO < 0 || s32ChnNO >= CHddManage::Instance()->GetMaxHddNum()) ||
	(pIpcJParmManage().getFuncSwitch()->RecToFileEnable == RS_FALSE))
	{
		return -1;
	}

	RSNet_SoleHddInfo_t *pstHddSet = (RSNet_SoleHddInfo_t *)pSoleHddSet;

	if(bDirection == ParamToNet)
	{
		RS_U64 u64TotalSize, u64FreeSpace, u64FreeTime, u64TotalTime;
		HDD_STATE_E enState;
		CHddManage::Instance()->GetHddStateInfo(s32ChnNO, &enState, &u64TotalSize, &u64TotalTime, &u64FreeSpace, &u64FreeTime);
		if (HDDS_OK == enState || HDDS_FULL == enState || HDDS_RDONLY == enState)
		{
			pstHddSet->HddState      = enState;
			pstHddSet->HddTotalSize  = u64TotalSize >> 10;		
			pstHddSet->HddFreeSize   = u64FreeSpace >> 10;
			pstHddSet->HddFreeRecord = u64FreeTime / 3600;		
		}
		else
		{
			 
			if(enState == HDDS_DBUPGRADE)
			{
				pstHddSet->HddState = 1;
			}
			else
			{
				pstHddSet->HddState = enState;
			}
			
			pstHddSet->HddTotalSize  = 0;
			pstHddSet->HddFreeSize   = 0;
			pstHddSet->HddFreeRecord = 0;
		}
		pstHddSet->HddMask = (1 << s32ChnNO);
		pstHddSet->StructSize = sizeof(RSNet_SoleHddInfo_t);
	}

	return 0;
}

RS_S32 RsPrivate::HddParamAdapter(RS_VOID* pHddSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pHddSet)
	{
		return -1;
	}

	RSNet_HddInfo_t *pstHddOverWrite = (RSNet_HddInfo_t *)pHddSet;
	RS_U32 structSize = sizeof(RSNet_HddInfo_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::StorageDevParam_t* pstStorageDev = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::StorageDevParam_t>(IpcSysJsonPara::TYPE_STORAGE_DEVICE);
		const IpcSysJsonPara::StorageDevParam_t* pstStorageDev = NULL;
		GetStructPtrM(pstStorageDev, IpcSysJsonPara::StorageDevParam_t, IpcSysJsonPara::TYPE_STORAGE_DEVICE);
		pstHddOverWrite->OverWrite       = pstStorageDev->OverWriteSwitch;
		pstHddOverWrite->OverWritePeriod = pstStorageDev->OverWritePeriod;
		pstHddOverWrite->Redundancy      = pstStorageDev->Redundancy;
		pstHddOverWrite->StructSize      = structSize;
	}
	else
	{
		if(size < structSize)
		{
			RSNet_HddInfo_t tmpHddOverWrite;
			HddParamAdapter(&tmpHddOverWrite, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pstHddOverWrite + size, structSize - size, (RS_S8*)&tmpHddOverWrite + size, structSize - size);
		}

		IpcSysJsonPara::StorageDevParam_t stStorageDevParam, stStorageDevParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STORAGE_DEVICE, stStorageDevParam);
		rs_memcpy_s(&stStorageDevParamBp, sizeof(IpcSysJsonPara::StorageDevParam_t), &stStorageDevParam, sizeof(IpcSysJsonPara::StorageDevParam_t));

		stStorageDevParam.OverWritePeriod = pstHddOverWrite->OverWritePeriod;
		stStorageDevParam.OverWriteSwitch = pstHddOverWrite->OverWrite;
		switch(stStorageDevParam.OverWritePeriod)
		{
			case 0:
			default:
				stStorageDevParam.OverWritePeriod = 0;
				break;
			case 1:
				stStorageDevParam.OverWritePeriod = 0;
				break;
			case 2:
				stStorageDevParam.OverWritePeriod = 1 * 24; 
				break;
			case 3:
				stStorageDevParam.OverWritePeriod = 3 * 24; 
				break;
			case 4:
				stStorageDevParam.OverWritePeriod = 7 * 24;
				break;
			case 5:
				stStorageDevParam.OverWritePeriod = 14 * 24;
				break;
			case 6:
				stStorageDevParam.OverWritePeriod = 30 * 24;
				break;
			case 7:
				stStorageDevParam.OverWritePeriod = 90 * 24;
				break;
		}

		stStorageDevParam.Redundancy      = pstHddOverWrite->Redundancy;
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STORAGE_DEVICE, stStorageDevParam, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STORAGE_DEVICE, &stStorageDevParamBp, &stStorageDevParam);
	}
	return 0;
}

RS_S32 RsPrivate::UserInfoParamAdapter(RS_VOID* pSoleUserInfoSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pSoleUserInfoSet || (s32ChnNO < 0 || s32ChnNO >= MAX_USER_NUM))
	{
		return -1;
	}
	RSNet_SoleUserInfo_t *pSoleUserset = (RSNet_SoleUserInfo_t *)pSoleUserInfoSet;
	RS_U32 structSize = sizeof(RSNet_SoleUserInfo_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::UserParam_t *pUserParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::UserParam_t>(IpcSysJsonPara::TYPE_SYSTEM_USER);
		const IpcSysJsonPara::UserParam_t* pUserParam = NULL;
		GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
		pSoleUserset->HaveUser   = pUserParam[s32ChnNO].UserSwitch;
		pSoleUserset->HaveSwitch = pUserParam[s32ChnNO].PwdSwitch;
		pSoleUserset->UserStatus = pUserParam[s32ChnNO].IsLive;
		if(pIpcJParmManage().getFuncSwitch()->c32UserNameFlag == RS_TRUE)
		{
			rs_memcpy_s(pSoleUserset->c32UserName, sizeof(pSoleUserset->c32UserName), pUserParam[s32ChnNO].UserName, sizeof(pSoleUserset->c32UserName));
		}
		else
		{
			rs_memcpy_s(pSoleUserset->UserName, sizeof(pSoleUserset->UserName),     pUserParam[s32ChnNO].UserName,   sizeof(pSoleUserset->UserName));
		}

		if(pIpcJParmManage().getFuncSwitch()->c32PasswordFlag == RS_TRUE)
		{
			rs_memcpy_s(pSoleUserset->c32Password, sizeof(pSoleUserset->c32Password), pUserParam[s32ChnNO].Password, sizeof(pSoleUserset->c32Password));
		}
		else
		{
			rs_memcpy_s(pSoleUserset->Password, sizeof(pSoleUserset->Password),  pUserParam[s32ChnNO].Password,   sizeof(pSoleUserset->Password));
		}

		pSoleUserset->UserRights.UserPreview     = pUserParam[s32ChnNO].UserPreview;
		pSoleUserset->UserRights.UserPlayBack    = pUserParam[s32ChnNO].UserPlayBack;
		pSoleUserset->UserRights.UserBackup      = pUserParam[s32ChnNO].UserBackup;
		pSoleUserset->UserRights.PreviewChannel  = pUserParam[s32ChnNO].PreviewChannel;
		//pSoleUserset->UserRights.PlayBackChannel = pUserParam[s32ChnNO].PlayBackChannel;
		pSoleUserset->UserRights.BackupChannel   = pUserParam[s32ChnNO].BackupChannel;
		pSoleUserset->UserRights.u8UserRtsp 	 = pUserParam[s32ChnNO].RtspRight;
		pSoleUserset->UserRights.OnivfRight		 = pUserParam[s32ChnNO].OnvifRight;
		pSoleUserset->UserRights.UserSetRight    = pUserParam[s32ChnNO].UserSetRight;
		if(pSoleUserset->UserRights.UserPlayBack == 1)
		{
			pSoleUserset->UserRights.PlayBackChannel = 1;
		}
		else
		{
			pSoleUserset->UserRights.PlayBackChannel = 0;
		}
		if(pSoleUserset->UserRights.UserSetRight & (1<<5))
		{
			pSoleUserset->UserRights.UserPtzControl = 1;
			pSoleUserset->UserRights.PtzControlChannel = 1;
		}
		else
		{
			pSoleUserset->UserRights.UserPtzControl	= 0;
			pSoleUserset->UserRights.PtzControlChannel = 0;
		}

		if(pSoleUserset->UserRights.UserSetRight & (1<<8))
		{
			pSoleUserset->UserRights.UserBackup = 1;
		}
		else
		{
			pSoleUserset->UserRights.UserBackup = 0;
		}
		pSoleUserset->UserMask = 1 << s32ChnNO;
		pSoleUserset->StructSize = structSize;
	}
	else
	{
		#if defined(_UI_5_0_) && defined(_SUPPORT_CUSTOM_CONFIG_)
		if(CustomConfig::Instance()->getCustomDefParam()->UserParam_t_SuperPwd && \
		    ((memcmp(pSoleUserset->c32UserName, "root", strlen("root")) == 0) || \
		    (memcmp(pSoleUserset->UserName, "root", strlen("root")) == 0)))
		{
			DEBUG("save falied,user name must not be root!");
			return -1;
		}
		#endif

		IpcSysJsonPara::UserParam_t userParam[MAX_USER_NUM],userParamBp[MAX_USER_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, userParam);
		rs_memcpy_s(userParamBp, sizeof(userParam), userParam, sizeof(userParam));

		for( RS_S32 i = 0; i < MAX_USER_NUM ; i++ )
		{
			if(CHK_BIT_UNINT(&pSoleUserset->UserMask, i))
			{
				if(size < structSize)
				{
					RSNet_SoleUserInfo_t tmpSoleUserset;
					UserInfoParamAdapter(&tmpSoleUserset, i, ParamToNet, 0);
					rs_memcpy_s((RS_S8*)pSoleUserset+size, structSize-size, (RS_S8*)&tmpSoleUserset+size, structSize-size);
				}

				for(RS_S32 k = 0; k < MAX_USER_NUM; k++) 
				{
					if(pIpcJParmManage().getFuncSwitch()->c32UserNameFlag == RS_TRUE)
					{
						if((k != i) && memcmp(userParam[k].UserName, pSoleUserset->c32UserName, sizeof(pSoleUserset->c32UserName)) == 0)
						{
							DEBUG("save falied,user name must not be the same!");
							return -1;
						}
					}
					else
					{
						if((k != i) && memcmp(userParam[k].UserName, pSoleUserset->UserName, sizeof(pSoleUserset->UserName)) == 0)
						{
							DEBUG("save falied,user name must not be the same!");
							return -1;
						}
					}
				}

				if(pIpcJParmManage().getFuncSwitch()->c32UserNameFlag == RS_TRUE)
				{
					rs_memcpy_s(userParam[i].UserName, sizeof(userParam[i].UserName), pSoleUserset->c32UserName, sizeof(pSoleUserset->c32UserName));
				}
				else
				{
					rs_memcpy_s(userParam[i].UserName, sizeof(userParam[i].UserName), pSoleUserset->UserName, sizeof(pSoleUserset->UserName));
				}

				if(pIpcJParmManage().getFuncSwitch()->c32PasswordFlag == RS_TRUE)
				{
					rs_memcpy_s(userParam[i].Password, sizeof(userParam[i].Password),   pSoleUserset->c32Password, sizeof(pSoleUserset->c32Password));
					rs_memcpy_s(userParam[i].PwdConfirm, sizeof(userParam[i].PwdConfirm), pSoleUserset->c32Password, sizeof(pSoleUserset->c32Password));
				}
				else
				{
					rs_memcpy_s(userParam[i].Password, sizeof(userParam[i].Password),   pSoleUserset->Password, sizeof(pSoleUserset->Password));
					rs_memcpy_s(userParam[i].PwdConfirm, sizeof(userParam[i].PwdConfirm), pSoleUserset->Password, sizeof(pSoleUserset->Password));
				}

				userParam[i].UserSwitch  = pSoleUserset->HaveUser;
				userParam[i].PwdSwitch   = pSoleUserset->HaveSwitch;
				userParam[i].IsLive      = pSoleUserset->UserStatus;

				userParam[i].UserPreview     = pSoleUserset->UserRights.UserPreview;
				userParam[i].UserPlayBack    = pSoleUserset->UserRights.UserPlayBack;
				userParam[i].UserBackup      = pSoleUserset->UserRights.UserBackup;
				userParam[i].PreviewChannel  = pSoleUserset->UserRights.PreviewChannel;
				userParam[i].PlayBackChannel = pSoleUserset->UserRights.PlayBackChannel;
				userParam[i].BackupChannel   = pSoleUserset->UserRights.BackupChannel;
				userParam[i].RtspRight	 = pSoleUserset->UserRights.u8UserRtsp;
				userParam[i].OnvifRight	 = pSoleUserset->UserRights.OnivfRight;
				userParam[i].UserSetRight    = pSoleUserset->UserRights.UserSetRight;
				userParam[i].UserSetRight |= RIGHT_LOGIN;  

				if(pSoleUserset->UserRights.UserPtzControl == 1)
				{
					userParam[i].UserSetRight |= RIGHT_PTZ;
				}
				else
				{
					userParam[i].UserSetRight &= ~(RIGHT_PTZ);
				}

				if(userParam[i].UserPreview == 1)
				{
					userParam[i].UserSetRight |= RIGHT_AUDIO;
				}
				else
				{
					userParam[i].UserSetRight &= ~(RIGHT_AUDIO);
				}
				if(userParam[i].UserPlayBack || userParam[i].PlayBackChannel)
				{
					userParam[i].UserSetRight |= RIGHT_BACKUP;
					userParam[i].UserSetRight |= RIGHT_PLAYBACK;
					userParam[i].UserBackup = 0xff;
					userParam[i].BackupChannel = 0xffffffff;
				}
				else
				{
					userParam[i].UserSetRight &= ~(RIGHT_BACKUP);
					userParam[i].UserSetRight &= ~(RIGHT_PLAYBACK);
					userParam[i].UserBackup = 0x0;
					userParam[i].BackupChannel = 0x0;
				}
				
				
				userParam[0].FirstLoginFlag = false;


				if(i == 0)
				{
					if(0 != memcmp(userParam, userParamBp, sizeof(IpcSysJsonPara::UserParam_t)))
					{
						IpcSysJsonPara::RtspParam_t Rtsp;
						IpcSysJsonPara::RtspParam_t RtspBp;
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, Rtsp);
						rs_memcpy_s(&RtspBp,sizeof(IpcSysJsonPara::RtspParam_t),&Rtsp,sizeof(IpcSysJsonPara::RtspParam_t));
						rs_memcpy_s(Rtsp.RtspUserName, sizeof(Rtsp.RtspUserName), userParam[0].UserName,sizeof(Rtsp.RtspUserName));
						rs_memcpy_s(Rtsp.RtspPassword, sizeof(Rtsp.RtspPassword), userParam[0].Password,sizeof(Rtsp.RtspPassword));
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, Rtsp, false); 
						RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_RTSP,&RtspBp,&Rtsp);
					}

					if(0 != memcmp(userParam[i].Password, userParamBp[i].Password, sizeof(userParam[i].Password)))
					{
						userParam[i].stLastModifyPasswd = SysTimeManage::GetSysTime();
                        userParam[i].stLastModifyPasswd.year -= 2000;
						//pthread_mutex_lock(&m_pMainThread->m_ModifyPasswordLock);
						//m_pMainThread->m_bNeedModifyPassword = RS_FALSE;
						//pthread_mutex_unlock(&m_pMainThread->m_ModifyPasswordLock);
					}	

					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, userParam, false);
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_USER, &userParamBp, &userParam);
				}
				else
				{
					if(userParam[i].RtspRight != userParamBp[i].RtspRight)
					{
						IpcSysJsonPara::RtspParam_t Rtsp;
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, Rtsp);
						RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_RTSP,&Rtsp,&Rtsp);
					}
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, userParam, false);
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_USER, &userParamBp, &userParam);
				}
				break;
			}
		}
	}
	return 0;
}

RS_S32 RsPrivate::MainStreamParamAdapter(RS_VOID* pSoleMainStreamSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
#if 0
	if(!pSoleMainStreamSet || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}
	
	RSNetNew_SoleStreamset_t *pstSoleMainStream = (RSNetNew_SoleStreamset_t *)pSoleMainStreamSet;
    const SensorCfg_t* pstSensorCfg = SensorConfig::Instance()->checkSensorCfg(s32ChnNO);

	RS_U32 structSize = sizeof(RSNetNew_SoleStreamset_t);
	RS_S32 Format = 0;
	
	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::MainStreamParam_t* pstMainStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);
		const IpcSysJsonPara::MainStreamParam_t* pstMainStream = NULL;
		GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);	
		//const IpcSysJsonPara::CameraParam_t *pstCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
		GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

		pstSoleMainStream->VideoSwitch 	= 1;
		pstSoleMainStream->Fps        	= pstMainStream[s32ChnNO].Fps;
		pstSoleMainStream->Bitrate		= (RS_MainBitrate_e)pstMainStream[s32ChnNO].Bitrate;
		pstSoleMainStream->BitRateMode 	= pstMainStream[s32ChnNO].BitrateMode;
		pstSoleMainStream->BitrateType 	= pstMainStream[s32ChnNO].BitrateType;
		pstSoleMainStream->CustomBitrate 	= pstMainStream[s32ChnNO].CustomBitrate;
		pstSoleMainStream->VideoQuality   = pstMainStream[s32ChnNO].VideoQuality;
		pstSoleMainStream->IFrameInterval = pstMainStream[s32ChnNO].IFrameInterval;
		pstSoleMainStream->AudioSwitch    = pstMainStream[s32ChnNO].AudioSwitch;
		pstSoleMainStream->AudioEncType   = pstMainStream[s32ChnNO].Audiotype;
		pstSoleMainStream->VideoEncType   = pstMainStream[s32ChnNO].VideoType;
		pstSoleMainStream->ProfileLevel   = pstMainStream[s32ChnNO].ProfileLevel;
		pstSoleMainStream->HaveAudio		= pIpcJParmManage().getFuncSwitch()->AudioShowFlag;
		
		if (pIpcJParmManage().getFuncSwitch()->SimulateMjpegEnable)
		{
			pstSoleMainStream->UseJPEG = pIpcJParmManage().getFuncSwitch()->SimulateMjpegEnable;
		}
		else
		{
			pstSoleMainStream->UseJPEG		= 0;
		}
		
		
		
	#ifdef _SUPPORT_CUSTOM_CONFIG_
		pstSoleMainStream->UsedEncType = pIpcJParmManage().getFuncSwitch()->Func_Shield_H265;
	#else
		pstSoleMainStream->UsedEncType = 0;
	#endif
		pstSoleMainStream->Num = pstSensorCfg->availableResSize[0];
		
		if(pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable)
		{
			pstSoleMainStream->UsedEncType=IPC_RS_H264_H265_plus_e;
			
		 	if(pstMainStream->UseVideoTypePlus==1)
		 	{
				if(pstMainStream[s32ChnNO].VideoType==VT_H264)
				{
					pstSoleMainStream->VideoEncType   = VT_H264_PLUS;
				}
				else if(pstMainStream[s32ChnNO].VideoType==VT_H265)
				{
					pstSoleMainStream->VideoEncType   = VT_H265_PLUS;
				}
				else
				{
				   pstSoleMainStream->VideoEncType   = VT_H264;
				}
		 	}
		}
		
		#if defined(_SDK_NT98525_)
		if(pstSoleMainStream->VideoEncType == VT_H264)
		{
			pstSoleMainStream->Num = pstSensorCfg->availableResSize[0] -1;
		}
		else
		#endif 
		{
			pstSoleMainStream->Num = pstSensorCfg->availableResSize[0];//lpw
		}

		DEBUG("[%s]<%d>-------Num: %d\n",__func__,__LINE__,pstSoleMainStream->Num);

		for(RS_S32 i = 0; i < pstSoleMainStream->Num; i++)
		{
			Resolution_E res = (Resolution_E)pstSensorCfg->availableResIndex[0][i];
			pstSoleMainStream->Range[i].FrameRateMin = pstSensorCfg->minFpsByRes[res];
			Size_t size = GetImageSize(res);
			pstSoleMainStream->Range[i].ResolutionHight = size.h;
			pstSoleMainStream->Range[i].ResolutionWidth = size.w;

			if(res == pstMainStream[s32ChnNO].Resolution)
			{
				pstSoleMainStream->ResolutionsetIndex = i;
			}

			RS_U8 u8MaxFps = 0;
			RS_S32 s32Format = 0;
			
			if(pstCamera->FlickerCtrl == 1 || \
				((pstCamera->FlickerCtrl == 2 || pstCamera->FlickerCtrl == 4) && \
					(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_HD_PRO_NORMAL  || pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_BNI)))
			{
				s32Format = 1;
			}
			else
			{
				s32Format = 0;
			}

			pstSoleMainStream->Range[i].FrameRateMax = MainThread::Instance()->GetStreamMaxFps(MENC_TYPE_BIGSTREAM, s32Format, res, 0);
			
			if(i == pstSoleMainStream->ResolutionsetIndex && pstSoleMainStream->Fps > pstSoleMainStream->Range[i].FrameRateMax)
			{
				pstSoleMainStream->Fps = pstSoleMainStream->Range[i].FrameRateMax;
			}
			
	#ifdef _SUPPORT_URMET_BITRATE_
			for(RS_S32 k = MAIN_BITRATE_256k; k <= MAIN_BITRATE_8192k; ++k)
			{
				SET_BIT_UNINT(&pstSoleMainStream->Range[i].BitrateRange, k);
			}
	#else   // no _SUPPORT_URMET_BITRATE_
			RS_S32 MaxBitrateRange = MAIN_BITRATE_8192k;
			
			if((pIpcJParmManage().getFuncSwitch()->FishEyeEnable || \
				pIpcJParmManage().getFuncSwitch()->IPC4KEnable))
			{
				MaxBitrateRange = MAIN_BITRATE_16384k;
			}
			else
			{
				SET_BIT_UNINT(&pstSoleMainStream->Range[i].BitrateRange, MAIN_BITRATE_3072k);
			}

		#if defined(_SDK_SC335X_128M_) || defined(_SDK_SC335X_16M_) 
			MaxBitrateRange = MAIN_BITRATE_4096k;
        #endif

			for(RS_S32 k = MAIN_BITRATE_256k; k <= MaxBitrateRange; ++k)
			{
				SET_BIT_UNINT(&pstSoleMainStream->Range[i].BitrateRange, k);
			}
	#endif
		}
		
		pstSoleMainStream->ChannelMask    = (1 << s32ChnNO);
		pstSoleMainStream->StructSize     = structSize;
	}
	else
	{
		IpcSysJsonPara::MainStreamParam_t mainStreamParam[MAX_CHN_NUM], mainStreamParamBp[MAX_CHN_NUM];
		IpcSysJsonPara::MainStreamParam_t stAlarmStream[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, stAlarmStream);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam);
		rs_memcpy_s(mainStreamParamBp,sizeof(mainStreamParam),mainStreamParam,sizeof(mainStreamParam));
		bool isNeedreboot=RS_FALSE;
		 
		IpcSysJsonPara::VolumeParam_t volumeParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam);

		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(CHK_BIT_UNINT(&pstSoleMainStream->ChannelMask, i))
			{
				if(size < structSize)
				{
					RSNetNew_SoleStreamset_t tmpMainStreamParam;
					MainStreamParamAdapter(&tmpMainStreamParam, i, ParamToNet, 0);
					rs_memcpy_s((RS_S8*)pstSoleMainStream+size, structSize-size, (RS_S8*)&tmpMainStreamParam+size, structSize-size);
				}
				
				mainStreamParam[i].BitrateType    = pstSoleMainStream->BitrateType;
				mainStreamParam[i].BitrateMode    = pstSoleMainStream->BitRateMode;
				mainStreamParam[i].Bitrate        = pstSoleMainStream->Bitrate;
				mainStreamParam[i].CustomBitrate  = pstSoleMainStream->CustomBitrate;
				mainStreamParam[i].VideoQuality   = pstSoleMainStream->VideoQuality;
				mainStreamParam[i].IFrameInterval = pstSoleMainStream->IFrameInterval;
				mainStreamParam[i].AudioSwitch    = pstSoleMainStream->AudioSwitch;
				mainStreamParam[i].Audiotype	  = pstSoleMainStream->AudioEncType;
				mainStreamParam[i].VideoType 	  = pstSoleMainStream->VideoEncType;
				mainStreamParam[i].ProfileLevel   = pstSoleMainStream->ProfileLevel;

				if(pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable)
				{
					if(mainStreamParam[i].VideoType == VT_H264_PLUS || mainStreamParam[i].VideoType == VT_H265_PLUS)
					{
                    #if defined(_SDK_SC338Q_64M_) && defined(_SUPPORT_INT_V3_)
                        if(CIntelligent::Instance()->CheckAiSwitchValue(i) > 0)
                        {
                            return -1;
                        }
                    #endif

						if(mainStreamParam[i].VideoType == VT_H264_PLUS)
						{
							mainStreamParam[i].VideoType = VT_H264;
							mainStreamParam[i].UseVideoTypePlus = 1;
						}
						else if(mainStreamParam[i].VideoType == VT_H265_PLUS)
						{
							mainStreamParam[i].VideoType   = VT_H265;
							mainStreamParam[i].UseVideoTypePlus = 1;
						}
						else
						{
							mainStreamParam[i].UseVideoTypePlus = 1;
						}
					}
					else
					{
						mainStreamParam[i].UseVideoTypePlus = 0;
					}
				}

				if(pstSoleMainStream->ResolutionsetIndex >= pstSensorCfg->availableResSize[0])
				{
					pstSoleMainStream->ResolutionsetIndex = 2; 
				}
				#if defined(_SDK_NT98525_)
				if((mainStreamParam[i].VideoType == VT_H264) && (mainStreamParam[i].Resolution == RES_WQHD_5M))
				{
					mainStreamParam[i].Resolution = pstSensorCfg->availableResIndex[0][pstSensorCfg->availableResSize[0] - 2];
				}
				else
				#endif
				{
					mainStreamParam[i].Resolution = pstSensorCfg->availableResIndex[0][pstSoleMainStream->ResolutionsetIndex];//lpw
				}

				DEBUG("[%s]<%d>-------Resolution: %d\n",__func__,__LINE__,mainStreamParam[i].Resolution);
				
				mainStreamParam[i].Fps = pstSoleMainStream->Fps;
				
				

				HandleAreaParamChanged(mainStreamParam[i].Resolution);

				stAlarmStream[i].Resolution = mainStreamParam[i].Resolution;
				stAlarmStream[i].VideoType  = mainStreamParam[i].VideoType;
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, stAlarmStream, false);
				
				if(i == MAX_CHN_NUM-1)
				{
					//const IpcSysJsonPara::SubStreamParam_t* pSubStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SubStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_SUB);
					const IpcSysJsonPara::SubStreamParam_t* pSubStream = NULL;
					GetStructPtrM(pSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
					//const IpcSysJsonPara::MobileStreamParam_t* pMobileStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MOBILE);
					const IpcSysJsonPara::MobileStreamParam_t* pMobileStream = NULL;
					GetStructPtrM(pMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);
				#ifdef _SUPPORT_STREAM_FOURTH_
					//const IpcSysJsonPara::MobileStreamParam_t* pFourthStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_FOURTH);
					const IpcSysJsonPara::MobileStreamParam_t* pFourthStream = NULL;
					GetStructPtrM(pFourthStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_FOURTH);
				#endif
				
					if(mainStreamParam[i].AudioSwitch == 1 && volumeParam.AudioSwitch == 0)
					{
						volumeParam.AudioSwitch = 1;
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam, false);
					}

					

					#if defined(__PLATFORM_MTK_SSC327DE__)
					isNeedreboot = MainThread::Instance()->JudgeSteamParamNeedReboot((void*)mainStreamParam, (void*)mainStreamParamBp, MENC_TYPE_BIGSTREAM);
					#endif
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam, true);
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN,mainStreamParamBp,mainStreamParam);
					
					if(isNeedreboot)
					{
						MainThread::Instance()->DelayRebootSystem(2);
					}
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam, false);
				}
				
				break;
			}
		}
	}
#endif
	return 0;
}

RS_S32 RsPrivate::AlarmStreamParamAdapter(VOID *pSoleStreamset, S32 s32ChnNO, BOOL bDirection, U32 u32ParseSize)
{
	DEBUG("OK");
	if(!pSoleStreamset || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}
#if 0
	RSNetNew_SoleStreamset_t *pstAlarmSoleStreamSet = (RSNetNew_SoleStreamset_t *)pSoleStreamset;
    const SensorCfg_t* pstSensorCfg = SensorConfig::Instance()->checkSensorCfg(s32ChnNO);

	RS_S32 s32Format = 0;
	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::MainStreamParam_t* pstAlarmStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_ALARM);
		const IpcSysJsonPara::MainStreamParam_t* pstAlarmStream = NULL;
		GetStructPtrM(pstAlarmStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_ALARM);
		//const IpcSysJsonPara::CameraParam_t *pstCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
		GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

		pstAlarmSoleStreamSet->VideoSwitch	= 1;
		pstAlarmSoleStreamSet->Fps			= pstAlarmStream[s32ChnNO].Fps;
		pstAlarmSoleStreamSet->Bitrate		= (RS_MainBitrate_e)pstAlarmStream[s32ChnNO].Bitrate;
		pstAlarmSoleStreamSet->BitRateMode	= pstAlarmStream[s32ChnNO].BitrateMode;
		pstAlarmSoleStreamSet->BitrateType	= pstAlarmStream[s32ChnNO].BitrateType;
		pstAlarmSoleStreamSet->CustomBitrate = pstAlarmStream[s32ChnNO].CustomBitrate;
		pstAlarmSoleStreamSet->VideoQuality	= pstAlarmStream[s32ChnNO].VideoQuality;
		pstAlarmSoleStreamSet->IFrameInterval = pstAlarmStream[s32ChnNO].IFrameInterval;
		pstAlarmSoleStreamSet->AudioSwitch	= pstAlarmStream[s32ChnNO].AudioSwitch;
		pstAlarmSoleStreamSet->AudioEncType	= pstAlarmStream[s32ChnNO].Audiotype;
		pstAlarmSoleStreamSet->VideoEncType	= pstAlarmStream[s32ChnNO].VideoType;
		pstAlarmSoleStreamSet->ProfileLevel	= pstAlarmStream[s32ChnNO].ProfileLevel;
		pstAlarmSoleStreamSet->HaveAudio = pIpcJParmManage().getFuncSwitch()->AudioShowFlag;
		pstAlarmSoleStreamSet->AMRSwitch = pstAlarmStream[s32ChnNO].ETRSwitch;

		if (pIpcJParmManage().getFuncSwitch()->SimulateMjpegEnable)
		{
			pstAlarmSoleStreamSet->UseJPEG = pIpcJParmManage().getFuncSwitch()->SimulateMjpegEnable;
		}
		else
		{
			pstAlarmSoleStreamSet->UseJPEG		= 0;
		}
#ifdef _SUPPORT_CUSTOM_CONFIG_
		pstAlarmSoleStreamSet->UsedEncType	= pIpcJParmManage().getFuncSwitch()->Func_Shield_H265;
#else
		pstAlarmSoleStreamSet->UsedEncType	= 0;
#endif
		//pstAlarmSoleStreamSet->Num = pstSensorCfg->availableResSize[0];
		
		#if defined(_SDK_NT98525_)
		if(pstAlarmSoleStreamSet->VideoEncType == VT_H264)
		{
			pstAlarmSoleStreamSet->Num = pstSensorCfg->availableResSize[0] -1;
		}
		else
		#endif 
		{
			pstAlarmSoleStreamSet->Num = pstSensorCfg->availableResSize[0];//lpw
		}
		DEBUG("[%s]<%d>-------Num: %d\n",__func__,__LINE__,pstAlarmSoleStreamSet->Num);
		
		if(pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable)
		{
			pstAlarmSoleStreamSet->UsedEncType=IPC_RS_H264_H265_plus_e;
			if(pstAlarmStream->UseVideoTypePlus == 1)
			{
				if(pstAlarmStream[s32ChnNO].VideoType == VT_H264)
				{
					pstAlarmSoleStreamSet->VideoEncType	= VT_H264_PLUS;
				}
				else if(pstAlarmStream[s32ChnNO].VideoType == VT_H265)
				{
					pstAlarmSoleStreamSet->VideoEncType	= VT_H265_PLUS;
				}
				else
				{
					pstAlarmSoleStreamSet->VideoEncType = VT_H264;
				}
			}
		}

		for(RS_S32 i = 0; i < pstAlarmSoleStreamSet->Num; i++)
		{
			Resolution_E res = (Resolution_E)pstSensorCfg->availableResIndex[0][i];
			pstAlarmSoleStreamSet->Range[i].FrameRateMin = pstSensorCfg->minFpsByRes[res];
			Size_t size = GetImageSize(res);
			pstAlarmSoleStreamSet->Range[i].ResolutionHight = size.h;
			pstAlarmSoleStreamSet->Range[i].ResolutionWidth = size.w;
			if(res == pstAlarmStream[s32ChnNO].Resolution)
			{
				pstAlarmSoleStreamSet->ResolutionsetIndex = i;
			}
			if(pstCamera->FlickerCtrl == 1)
			{
				pstAlarmSoleStreamSet->Range[i].FrameRateMax = 30;
				s32Format = 1;
			}
			else
			{
				if(pIpcJParmManage().getFuncSwitch()->IPC4KEnable == RS_TRUE)
				{
					pstAlarmSoleStreamSet->Range[i].FrameRateMax = 30;
				}
				else
				{
					pstAlarmSoleStreamSet->Range[i].FrameRateMax = 25;
				}
				s32Format = 0;
			}

			if(pstAlarmSoleStreamSet->Range[i].FrameRateMax > pstSensorCfg->maxFpsByRes[s32Format][res])
			{
				pstAlarmSoleStreamSet->Range[i].FrameRateMax = pstSensorCfg->maxFpsByRes[s32Format][res];
			}

			if(i == pstAlarmSoleStreamSet->ResolutionsetIndex && pstAlarmSoleStreamSet->Fps > pstAlarmSoleStreamSet->Range[i].FrameRateMax)
			{
				pstAlarmSoleStreamSet->Fps = pstAlarmSoleStreamSet->Range[i].FrameRateMax;
			}

			RS_S32 MaxBitrateRange = 26;
			if(pIpcJParmManage().getFuncSwitch()->FishEyeEnable || \
				pIpcJParmManage().getFuncSwitch()->IPC4KEnable)
			{
				MaxBitrateRange = 30;
			}
			else
			{
				SET_BIT_UNINT(&pstAlarmSoleStreamSet->Range[i].BitrateRange,	28);
			}
			for(RS_S32 k = 9; k < MaxBitrateRange; k++)
			{
				SET_BIT_UNINT(&pstAlarmSoleStreamSet->Range[i].BitrateRange, k);
			}
		}
		pstAlarmSoleStreamSet->ChannelMask	= (1 << s32ChnNO);
		pstAlarmSoleStreamSet->StructSize 	= sizeof(RSNetNew_SoleStreamset_t);
	}
	else
	{
		IpcSysJsonPara::MainStreamParam_t stAlarmStream[MAX_CHN_NUM], stAlarmStreamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, stAlarmStream);
		rs_memcpy_s(stAlarmStreamBp, sizeof(stAlarmStream), stAlarmStream, sizeof(stAlarmStream));

		IpcSysJsonPara::VolumeParam_t stVolumeParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);
		
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(CHK_BIT_UNINT(&pstAlarmSoleStreamSet->ChannelMask, i))
			{
				if(u32ParseSize < sizeof(RSNetNew_SoleStreamset_t))
				{
					RSNetNew_SoleStreamset_t tmpAlarmStreamParam;
					AlarmStreamParamAdapter(&tmpAlarmStreamParam, i, ParamToNet, 0);
					rs_memcpy_s((RS_S8*)pstAlarmSoleStreamSet + u32ParseSize, sizeof(RSNetNew_SoleStreamset_t) - u32ParseSize, (RS_S8*)&tmpAlarmStreamParam + u32ParseSize, sizeof(RSNetNew_SoleStreamset_t) - u32ParseSize);
				}

				stAlarmStream[i].BitrateType	  = pstAlarmSoleStreamSet->BitrateType;
				stAlarmStream[i].BitrateMode	  = pstAlarmSoleStreamSet->BitRateMode;
				stAlarmStream[i].Bitrate		  = pstAlarmSoleStreamSet->Bitrate;
				stAlarmStream[i].CustomBitrate  = pstAlarmSoleStreamSet->CustomBitrate;
				stAlarmStream[i].VideoQuality   = pstAlarmSoleStreamSet->VideoQuality;
				stAlarmStream[i].IFrameInterval = pstAlarmSoleStreamSet->IFrameInterval;
				stAlarmStream[i].AudioSwitch	  = pstAlarmSoleStreamSet->AudioSwitch;
				stAlarmStream[i].Audiotype	  = pstAlarmSoleStreamSet->AudioEncType;
				stAlarmStream[i].VideoType	  = pstAlarmSoleStreamSet->VideoEncType;
				stAlarmStream[i].ProfileLevel   = pstAlarmSoleStreamSet->ProfileLevel;
				stAlarmStream[i].ETRSwitch 		= pstAlarmSoleStreamSet->AMRSwitch;

                if(pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable)
                {
                    if(stAlarmStream[i].VideoType == VT_H264_PLUS || stAlarmStream[i].VideoType == VT_H265_PLUS)
                    {
                        if(stAlarmStream[i].VideoType == VT_H264_PLUS)
                        {
                        	stAlarmStream[i].VideoType   = VT_H264;
                        	stAlarmStream[i].UseVideoTypePlus = 1;
                        }
                        else if(stAlarmStream[i].VideoType == VT_H265_PLUS)
                        {
                        	stAlarmStream[i].VideoType = VT_H265;
                        	stAlarmStream[i].UseVideoTypePlus = 1;
                        }
                        else
                        {
                        	stAlarmStream[i].UseVideoTypePlus = 1;
                        }
                    }
                    else
                    {
                        stAlarmStream[i].UseVideoTypePlus = 0;
                    }
                }

				if(pstAlarmSoleStreamSet->ResolutionsetIndex >= pstSensorCfg->availableResSize[0])
				{
					pstAlarmSoleStreamSet->ResolutionsetIndex = 2;
				}

				//stAlarmStream[i].Resolution = pstSensorCfg->availableResIndex[0][pstAlarmSoleStreamSet->ResolutionsetIndex];
				
				#if defined(_SDK_NT98525_)
				if((stAlarmStream[i].VideoType == VT_H264) && (stAlarmStream[i].Resolution == RES_WQHD_5M))
				{
					stAlarmStream[i].Resolution = pstSensorCfg->availableResIndex[0][pstSensorCfg->availableResSize[0] - 2];
				}
				else
				#endif
				{
					stAlarmStream[i].Resolution = pstSensorCfg->availableResIndex[0][pstAlarmSoleStreamSet->ResolutionsetIndex];//lpw
					
				}
				DEBUG("[%s]<%d>-------Resolution: %d\n",__func__,__LINE__,stAlarmStream[i].Resolution);
				
				stAlarmStream[i].Fps = pstAlarmSoleStreamSet->Fps;

				HandleAreaParamChanged(stAlarmStream[i].Resolution);

				if(i == MAX_CHN_NUM-1)
				{
					if(stAlarmStream[i].AudioSwitch == 1 && stVolumeParam.AudioSwitch == 0)
					{
						stVolumeParam.AudioSwitch = 1;
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
					}
					
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, stAlarmStream, true);
				}
				
				break;
			}
		}
	}
#endif
	return 0;
}

RS_S32 RsPrivate::AlarmStreamStateParamAdapter(VOID *pSoleStreamset, S32 s32ChnNO, BOOL bDirection, U32 u32ParseSize)
{
	DEBUG("OK");
	if(!pSoleStreamset || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}

	RSNet_AlarmState_t *pstStreamSetFlag = (RSNet_AlarmState_t *)pSoleStreamset;

	IpcSysJsonPara::MainStreamParam_t stAlarmStream[MAX_CHN_NUM];
	IpcSysJsonPara::MainStreamParam_t stMainStreamParam[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamParam);
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, stAlarmStream);

	if(pstStreamSetFlag->code == 1)
	{
	    MediaManage::Instance()->SetAlarmStreamState(true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamParam, stAlarmStream);
	}
	else
	{
	    MediaManage::Instance()->SetAlarmStreamState(false);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, stAlarmStream, stMainStreamParam);
	}

	return 0;
}

RS_S32 RsPrivate::SubStreamParamAdapter(RS_VOID* pSoleSubStreamSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
#if 0
	if(!pSoleSubStreamSet || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}
	
	RSNetNew_SoleStreamset_t *pSoleSubStream = (RSNetNew_SoleStreamset_t *)pSoleSubStreamSet;
    const SensorCfg_t* pstSensorCfg = SensorConfig::Instance()->checkSensorCfg(s32ChnNO);

	RS_U32 structSize = sizeof(RSNetNew_SoleStreamset_t);
	RS_S32 Format = 0;
	
	if(bDirection == ParamToNet)
	{
		const IpcSysJsonPara::SubStreamParam_t* pSubStream = NULL;
		GetStructPtrM(pSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
		const IpcSysJsonPara::CameraParam_t* pCamera = NULL;
		GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::MainStreamParam_t* pMainStream = NULL;
		GetStructPtrM(pMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);	

		{
			pSoleSubStream->VideoSwitch 	= 1;
		}
		pSoleSubStream->Fps        		= pSubStream[s32ChnNO].Fps;
		pSoleSubStream->Bitrate			= (RS_SubBitrate_e)pSubStream[s32ChnNO].Bitrate;
		pSoleSubStream->BitRateMode 	= pSubStream[s32ChnNO].BitrateMode;
		pSoleSubStream->BitrateType 	= pSubStream[s32ChnNO].BitrateType;
		pSoleSubStream->CustomBitrate 	= pSubStream[s32ChnNO].CustomBitrate;
		pSoleSubStream->VideoQuality    = pSubStream[s32ChnNO].VideoQuality;
		pSoleSubStream->AudioSwitch 	= pSubStream[s32ChnNO].AudioSwitch;
		pSoleSubStream->IFrameInterval  = pSubStream[s32ChnNO].IFrameInterval;
		pSoleSubStream->HaveAudio       = pIpcJParmManage().getFuncSwitch()->AudioShowFlag;
		pSoleSubStream->VideoEncType    = pSubStream[s32ChnNO].VideoType;
		pSoleSubStream->ProfileLevel    = pSubStream[s32ChnNO].ProfileLevel;
		
		if (pIpcJParmManage().getFuncSwitch()->SimulateMjpegEnable)
		{
			pSoleSubStream->UseJPEG = pIpcJParmManage().getFuncSwitch()->SimulateMjpegEnable;
		}
		else
		{
			pSoleSubStream->UseJPEG		= pIpcJParmManage().getFuncSwitch()->JPEGEnable;
		}
		
		
	#ifdef _SUPPORT_CUSTOM_CONFIG_
		pSoleSubStream->UsedEncType    = pIpcJParmManage().getFuncSwitch()->Func_Shield_H265;
	#else
        pSoleSubStream->UsedEncType	= 0;
	#endif
		pSoleSubStream->Num = pstSensorCfg->availableResSize[1];
    
		if(pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable)
		{
			pSoleSubStream->UsedEncType=IPC_RS_H264_H265_plus_e;
			
			if(pSubStream->UseVideoTypePlus==1)
			{
				if(pSubStream[s32ChnNO].VideoType==VT_H264)
				{
				   pSoleSubStream->VideoEncType   = VT_H264_PLUS;
				}
				else if(pSubStream[s32ChnNO].VideoType==VT_H265)
				{
					pSoleSubStream->VideoEncType   = VT_H265_PLUS;
				}
				else
				{
					pSoleSubStream->VideoEncType   = VT_H264;
				}
			}
		}
		
		for(RS_S32 i = 0; i < pSoleSubStream->Num; i++)
		{
			Resolution_E res = (Resolution_E)pstSensorCfg->availableResIndex[1][i];
			Size_t size = GetImageSize(res);
		
			if(res == RES_D1 && pCamera->FlickerCtrl == 1)
			{
				size.h = 480; 
			}
			
			pSoleSubStream->Range[i].ResolutionHight = size.h;
			pSoleSubStream->Range[i].ResolutionWidth = size.w;
			
			if(res == pSubStream[s32ChnNO].Resolution)
			{
				pSoleSubStream->ResolutionsetIndex = i;
			}
			
			pSoleSubStream->Range[i].FrameRateMin = pstSensorCfg->minFpsByRes[res];

			RS_U8 u8MaxFps = 0;
			RS_S32 s32Format = 0;
			
			if(pCamera->FlickerCtrl == 1)
			{
				s32Format = 1;
			}
			else
			{
				s32Format = 0;
			}

			pSoleSubStream->Range[i].FrameRateMax = MainThread::Instance()->GetStreamMaxFps(MENC_TYPE_SMALLSTREAM, s32Format, res, 0);

			if(i == pSoleSubStream->ResolutionsetIndex && pSoleSubStream->Fps > pSoleSubStream->Range[i].FrameRateMax)
			{
				pSoleSubStream->Fps = pSoleSubStream->Range[i].FrameRateMax;
			}

			 
	#ifdef _SUPPORT_URMET_BITRATE_
			for(RS_S32 k = SUB_BITRATE_64k; k <= SUB_BITRATE_2048k; ++k)
			{
				SET_BIT_UNINT(&pSoleSubStream->Range[i].BitrateRange, k);
			}
	#else
        #if defined(_SDK_SC335X_128M_) || defined(_SDK_SC335X_16M_) 
			for(RS_S32 k = SUB_BITRATE_128k; k <= SUB_BITRATE_1024k; ++k)
        #else
			for(RS_S32 k = SUB_BITRATE_128k; k <= SUB_BITRATE_4096k; ++k)
        #endif
			{
				SET_BIT_UNINT(&pSoleSubStream->Range[i].BitrateRange, k);
			}
	#endif
		}
		pSoleSubStream->ChannelMask     = (1 << s32ChnNO);
		pSoleSubStream->StructSize      = structSize;
	}
	else
	{
		IpcSysJsonPara::SubStreamParam_t subStreamParam[MAX_CHN_NUM],subStreamParamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam);
		rs_memcpy_s(subStreamParamBp,sizeof(IpcSysJsonPara::SubStreamParam_t),subStreamParam,sizeof(IpcSysJsonPara::SubStreamParam_t));
		//const IpcSysJsonPara::CameraParam_t *pCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::CameraParam_t* pCamera = NULL;
		GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		 
		IpcSysJsonPara::VolumeParam_t volumeParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam);
		bool isNeedreboot=RS_FALSE;
		
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(CHK_BIT_UNINT(&pSoleSubStream->ChannelMask, i))
			{
				if(size < structSize)
				{
					RSNetNew_SoleStreamset_t tmpSubStreamParam;
					SubStreamParamAdapter(&tmpSubStreamParam, i, ParamToNet, 0);
					rs_memcpy_s((RS_S8*)pSoleSubStream+size, structSize-size, (RS_S8*)&tmpSubStreamParam+size, structSize-size);
				}
			
				subStreamParam[i].BitrateType   = pSoleSubStream->BitrateType;
				subStreamParam[i].BitrateMode   = pSoleSubStream->BitRateMode;
				subStreamParam[i].Fps           = pSoleSubStream->Fps;
				subStreamParam[i].Bitrate       = pSoleSubStream->Bitrate;
				subStreamParam[i].CustomBitrate = pSoleSubStream->CustomBitrate;
				subStreamParam[i].VideoQuality  = pSoleSubStream->VideoQuality;
				subStreamParam[i].IFrameInterval= pSoleSubStream->IFrameInterval;
				subStreamParam[i].AudioSwitch   = pSoleSubStream->AudioSwitch;
				subStreamParam[i].VideoType 	= pSoleSubStream->VideoEncType;
				subStreamParam[i].ProfileLevel  = pSoleSubStream->ProfileLevel;

				if(pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable)
				{
					if(subStreamParam[i].VideoType ==VT_H264_PLUS || subStreamParam[i].VideoType == VT_H265_PLUS)
					{
					#if defined(_SDK_SC338Q_64M_) && defined(_SUPPORT_INT_V3_)
                        if(CIntelligent::Instance()->CheckAiSwitchValue(i) > 0)
                        {
                            return -1;
                        }
                    #endif

						if(subStreamParam[i].VideoType ==VT_H264_PLUS)
						{
							subStreamParam[i].VideoType   = VT_H264;
							subStreamParam[i].UseVideoTypePlus=1;
						}
						else if(subStreamParam[i].VideoType==VT_H265_PLUS)
						{
							subStreamParam[i].VideoType   = VT_H265;
							subStreamParam[i].UseVideoTypePlus=1;
						}
						else
						{
							subStreamParam[i].UseVideoTypePlus=1;
						}
					}
					else
					{
						subStreamParam[i].UseVideoTypePlus=0;
					}
				}
				
				if(pSoleSubStream->ResolutionsetIndex >= pstSensorCfg->availableResSize[1])
				{
					pSoleSubStream->ResolutionsetIndex = 2; 
				}
				
				subStreamParam[i].Resolution = pstSensorCfg->availableResIndex[1][pSoleSubStream->ResolutionsetIndex];
				subStreamParam[i].Fps = pSoleSubStream->Fps;
				
				if(pCamera->FlickerCtrl == 0)
				{
					Format = 0;
				}
				else
				{
					Format = 1;
				}
				
				if(subStreamParam[i].Fps > pstSensorCfg->maxFpsByRes[Format][subStreamParam[i].Resolution])
				{
					subStreamParam[i].Fps      = pstSensorCfg->maxFpsByRes[Format][subStreamParam[i].Resolution];
				}

				

				if(i == MAX_CHN_NUM-1)
				{
					//const IpcSysJsonPara::MainStreamParam_t* pMainStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);
					const IpcSysJsonPara::MainStreamParam_t* pMainStream = NULL;
					GetStructPtrM(pMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);
					//const IpcSysJsonPara::MobileStreamParam_t* pMobileStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MOBILE);
					const IpcSysJsonPara::MobileStreamParam_t* pMobileStream = NULL;
					GetStructPtrM(pMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);
				#ifdef _SUPPORT_STREAM_FOURTH_
					//const IpcSysJsonPara::MobileStreamParam_t* pFourthStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_FOURTH);
					const IpcSysJsonPara::MobileStreamParam_t* pFourthStream = NULL;
					GetStructPtrM(pFourthStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_FOURTH);
				#endif
				
					if(subStreamParam[i].AudioSwitch == 1 && volumeParam.AudioSwitch == 0)
					{
						volumeParam.AudioSwitch = 1;
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam, false);
					}

					

				#if defined(__PLATFORM_MTK_SSC327DE__)
					isNeedreboot = MainThread::Instance()->JudgeSteamParamNeedReboot((void*)subStreamParam, (void*)subStreamParamBp, MENC_TYPE_SMALLSTREAM);
				#endif					
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam, true);
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParamBp, subStreamParam);
					if(isNeedreboot)
					{
						MainThread::Instance()->DelayRebootSystem(2);
					}
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam, false);
				}
				
				break;
			}
		}
	}
#endif
	return 0;
}


RS_S32 RsPrivate::MobileStreamParamAdapter(RS_VOID* pSoleMobileStreamSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
#if 0
	if(!pSoleMobileStreamSet || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}
	
	RSNetNew_SoleStreamset_t *pSoleMobileStream = (RSNetNew_SoleStreamset_t *)pSoleMobileStreamSet;
    const SensorCfg_t* pstSensorCfg = SensorConfig::Instance()->checkSensorCfg(s32ChnNO);

	RS_U32 structSize = sizeof(RSNetNew_SoleStreamset_t);
	RS_S32 Format = 0;

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::MobileStreamParam_t* pMobileStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MOBILE);
		const IpcSysJsonPara::MobileStreamParam_t* pMobileStream = NULL;
		GetStructPtrM(pMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);
		//const IpcSysJsonPara::CameraParam_t *pCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::CameraParam_t* pCamera = NULL;
		GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		//const IpcSysJsonPara::MainStreamParam_t* pMainStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);
		const IpcSysJsonPara::MainStreamParam_t* pMainStream = NULL;
		GetStructPtrM(pMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);

		pSoleMobileStream->VideoSwitch 		  = pMobileStream[s32ChnNO].VideoSwtich;
		pSoleMobileStream->Fps 				  = pMobileStream[s32ChnNO].Fps;
		pSoleMobileStream->Bitrate 			  = (RS_SubBitrate_e)pMobileStream[s32ChnNO].Bitrate;
		pSoleMobileStream->BitRateMode 		  = pMobileStream[s32ChnNO].BitrateMode;
		pSoleMobileStream->BitrateType 		  = pMobileStream[s32ChnNO].BitrateType;
		pSoleMobileStream->CustomBitrate	  = pMobileStream[s32ChnNO].CustomBitrate;
		pSoleMobileStream->VideoQuality       = pMobileStream[s32ChnNO].VideoQuality;
		pSoleMobileStream->ResolutionsetIndex = 0;
		pSoleMobileStream->AudioSwitch 		  = pMobileStream[s32ChnNO].AudioSwitch;
		pSoleMobileStream->IFrameInterval     = pMobileStream[s32ChnNO].IFrameInterval;
		pSoleMobileStream->HaveAudio		  = pIpcJParmManage().getFuncSwitch()->AudioShowFlag;
		pSoleMobileStream->VideoEncType       = pMobileStream[s32ChnNO].VideoType;
		pSoleMobileStream->ProfileLevel       = pMobileStream[s32ChnNO].ProfileLevel;
		
		if (pIpcJParmManage().getFuncSwitch()->SimulateMjpegEnable)
		{
			pSoleMobileStream->UseJPEG	 = pIpcJParmManage().getFuncSwitch()->SimulateMjpegEnable;
		}
		else
		{
			pSoleMobileStream->UseJPEG			  = 0;
		}
	
	#ifdef _SUPPORT_CUSTOM_CONFIG_
		pSoleMobileStream->UsedEncType         = pIpcJParmManage().getFuncSwitch()->Func_Shield_H265;
	#else
    	pSoleMobileStream->UsedEncType = 0;
	#endif

		pSoleMobileStream->Num = pstSensorCfg->availableResSize[2];
	#if defined(_SDK_NT98529_)
		if(pstSensorCfg->sensorType == SENSOR_SC4210 && pCamera->FlickerCtrl == 1)
		{
			pSoleMobileStream->Num = pstSensorCfg->availableResSize[1] - 1;
		}
	#endif

	 	if(pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable)
		{
			pSoleMobileStream->UsedEncType = IPC_RS_H264_H265_plus_e;
			
			if(pMobileStream->UseVideoTypePlus == 1)
			{
				if(pMobileStream[s32ChnNO].VideoType == VT_H264)
				{
					pSoleMobileStream->VideoEncType = VT_H264_PLUS;
				}
				else if(pMobileStream[s32ChnNO].VideoType == VT_H265)
				{
					pSoleMobileStream->VideoEncType = VT_H265_PLUS;
				}
				else
				{
					pSoleMobileStream->VideoEncType = VT_H264;
				}
			}
		}

		for(int i = 0; i < pSoleMobileStream->Num; i++)
		{
			Resolution_E res = (Resolution_E)pstSensorCfg->availableResIndex[2][i];
			Size_t size = GetImageSize(res);
		
			pSoleMobileStream->Range[i].ResolutionHight = size.h;
			pSoleMobileStream->Range[i].ResolutionWidth = size.w;
			
			if(res == pMobileStream[s32ChnNO].Resolution)
			{
				pSoleMobileStream->ResolutionsetIndex = i;
			}
			
			pSoleMobileStream->Range[i].FrameRateMin = pstSensorCfg->minFpsByRes[res];

			RS_U8 u8MaxFps = 0;
			RS_S32 s32Format = 0;
			
			if(pCamera->FlickerCtrl == 1)
			{
				s32Format = 1;
			}
			else
			{
				s32Format = 0;
			}

			pSoleMobileStream->Range[i].FrameRateMax = MainThread::Instance()->GetStreamMaxFps(MENC_TYPE_MOBILESTREAM, s32Format, res, 0);

			if(i == pSoleMobileStream->ResolutionsetIndex && pSoleMobileStream->Fps > pSoleMobileStream->Range[i].FrameRateMax)
			{
				pSoleMobileStream->Fps = pSoleMobileStream->Range[i].FrameRateMax;
			}
			
		#ifdef _SUPPORT_URMET_BITRATE_
			for(RS_S32 k = SUB_BITRATE_64k; k <= SUB_BITRATE_2048k; ++k)
			{
				SET_BIT_UNINT(&pSoleMobileStream->Range[i].BitrateRange, k);
			}
		#else
			for(RS_S32 k = SUB_BITRATE_8k; k <= SUB_BITRATE_1536k; ++k)
			{
				SET_BIT_UNINT(&pSoleMobileStream->Range[i].BitrateRange, k);
			}
		#endif
		}
		
		pSoleMobileStream->ChannelMask        = (1 << s32ChnNO);
		pSoleMobileStream->StructSize         = structSize;
	}
	else
	{
		IpcSysJsonPara::MobileStreamParam_t mobileStreamParam[MAX_CHN_NUM];
		IpcSysJsonPara::MobileStreamParam_t mobileStreamParamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam);
		rs_memcpy_s(mobileStreamParamBp, sizeof(mobileStreamParam), mobileStreamParam, sizeof(mobileStreamParam));
		 
		IpcSysJsonPara::VolumeParam_t volumeParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam);
		bool isNeedreboot=RS_FALSE;
		
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(CHK_BIT_UNINT(&pSoleMobileStream->ChannelMask, i))
			{
				if(size < structSize)
				{
					RSNetNew_SoleStreamset_t tmpMobileStreamParam;
					MobileStreamParamAdapter(&tmpMobileStreamParam, i, ParamToNet, 0);
					rs_memcpy_s((RS_S8*)pSoleMobileStream+size, structSize-size, (RS_S8*)&tmpMobileStreamParam+size, structSize-size);
				}
				
				mobileStreamParam[i].VideoSwtich   = pSoleMobileStream->VideoSwitch;
				mobileStreamParam[i].BitrateType   = pSoleMobileStream->BitrateType;
				mobileStreamParam[i].BitrateMode   = pSoleMobileStream->BitRateMode;
				mobileStreamParam[i].Fps           = pSoleMobileStream->Fps;
				mobileStreamParam[i].Bitrate       = pSoleMobileStream->Bitrate;
				mobileStreamParam[i].CustomBitrate = pSoleMobileStream->CustomBitrate;
				mobileStreamParam[i].VideoQuality  = pSoleMobileStream->VideoQuality;
				mobileStreamParam[i].IFrameInterval= pSoleMobileStream->IFrameInterval;
				mobileStreamParam[i].AudioSwitch   = pSoleMobileStream->AudioSwitch;
				mobileStreamParam[i].VideoType 	   = pSoleMobileStream->VideoEncType;
				mobileStreamParam[i].ProfileLevel  = pSoleMobileStream->ProfileLevel;
				mobileStreamParam[i].Resolution	   = pstSensorCfg->availableResIndex[2][pSoleMobileStream->ResolutionsetIndex];
			
				

				if(pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable)
				{
					if(mobileStreamParam[i].VideoType == VT_H264_PLUS || mobileStreamParam[i].VideoType == VT_H265_PLUS)
					{
					#if defined(_SDK_SC338Q_64M_) && defined(_SUPPORT_INT_V3_)
                        if(CIntelligent::Instance()->CheckAiSwitchValue(i) > 0)
                        {
                            return -1;
                        }
                    #endif

						if(mobileStreamParam[i].VideoType == VT_H264_PLUS)
						{
							mobileStreamParam[i].VideoType = VT_H264;
							mobileStreamParam[i].UseVideoTypePlus = 1;
						}
						else if(mobileStreamParam[i].VideoType == VT_H265_PLUS)
						{
							mobileStreamParam[i].VideoType = VT_H265;
							mobileStreamParam[i].UseVideoTypePlus = 1;
						}
						else
						{
							mobileStreamParam[i].UseVideoTypePlus = 1;
						}
					}
					else
					{
						mobileStreamParam[i].UseVideoTypePlus = 0;
					}
				}

				if(i == MAX_CHN_NUM-1)
				{
					//const IpcSysJsonPara::MainStreamParam_t* pMainStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);
					const IpcSysJsonPara::MainStreamParam_t* pMainStream = NULL;
					GetStructPtrM(pMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);
					//const IpcSysJsonPara::SubStreamParam_t* pSubStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SubStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_SUB);
					const IpcSysJsonPara::SubStreamParam_t* pSubStream = NULL;
					GetStructPtrM(pSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
				#ifdef _SUPPORT_STREAM_FOURTH_
					//const IpcSysJsonPara::MobileStreamParam_t* pFourthStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_FOURTH);
					const IpcSysJsonPara::MobileStreamParam_t* pFourthStream = NULL;
					GetStructPtrM(pFourthStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_FOURTH);
				#endif
				
					if(mobileStreamParam[i].AudioSwitch == 1 && volumeParam.AudioSwitch == 0)
					{
						volumeParam.AudioSwitch = 1;
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam, false);
					}

					

				#if defined(__PLATFORM_MTK_SSC327DE__)
					isNeedreboot = MainThread::Instance()->JudgeSteamParamNeedReboot((void*)mobileStreamParam, (void*)mobileStreamParamBp, MENC_TYPE_MOBILESTREAM);
				#endif

					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam, true);
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE,mobileStreamParamBp,mobileStreamParam);
					if(isNeedreboot)
					{
						MainThread::Instance()->DelayRebootSystem(2);
					}
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam, false);
				}
				
				break;
			}
		}
	}
#endif
	return 0;
}

RS_S32 RsPrivate::HandleAreaParamChanged(RS_U8 pResolution)
{
#if 0
	RS_S32 w, h, pModify = 0;

    const SensorCfg_t* pstSensorCfg = SensorConfig::Instance()->checkSensorCfg(0);
	IpcSysJsonPara::CutAreaStream_t stAreaStream[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_AREA, stAreaStream);

	if(pIpcJParmManage().getFuncSwitch()->UseRes2M == RS_FALSE)
	{
		w = pstSensorCfg->viCaptureAttr[pResolution].Width;
		h = pstSensorCfg->viCaptureAttr[pResolution].Height;
	}
	else
	{
		Size_t stSize = GetImageSize(RES_1080P);
		w = stSize.w;
		h = stSize.h;
	}

	if(stAreaStream[0].x + stAreaStream[0].w > w)
	{
		pModify = 1;
		stAreaStream[0].x = w - stAreaStream[0].w;
	}

	if(stAreaStream[0].y + stAreaStream[0].h > h)
	{
		pModify = 1;
		stAreaStream[0].y = h - stAreaStream[0].h;
	}

	if(pModify==1)
	{
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_AREA, stAreaStream, false);
	}
#endif
	return 0;
}

RS_S32 RsPrivate::ModifyAreaStreamParamAdapter(RS_VOID* pSoleAreaStreamSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
#if 0
	if(!pSoleAreaStreamSet || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}

	RS_S32 Format = 0;
	RS_U32 structSize = sizeof(RSNetNew_AreaStreamset_t);
	RSNetNew_AreaStreamset_t *pSoleAreaStream = (RSNetNew_AreaStreamset_t *)pSoleAreaStreamSet;
	//const IpcSysJsonPara::MainStreamParam_t* pMainStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);
	const IpcSysJsonPara::MainStreamParam_t* pMainStream = NULL;
	GetStructPtrM(pMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);
    const SensorCfg_t* pstSensorCfg = SensorConfig::Instance()->checkSensorCfg(s32ChnNO);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::MobileStreamParam_t* pMobileStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MOBILE);
		const IpcSysJsonPara::MobileStreamParam_t* pMobileStream = NULL;
		GetStructPtrM(pMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);
		//const IpcSysJsonPara::CameraParam_t *pCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::CameraParam_t* pCamera = NULL;
		GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		//const IpcSysJsonPara::CutAreaStream_t* pAreaStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CutAreaStream_t>(IpcSysJsonPara::TYPE_STREAM_AREA);
		const IpcSysJsonPara::CutAreaStream_t* pAreaStream = NULL;
		GetStructPtrM(pAreaStream, IpcSysJsonPara::CutAreaStream_t, IpcSysJsonPara::TYPE_STREAM_AREA);

		pSoleAreaStream->rsAreaStreamSet.VideoSwitch 		  = pMobileStream[s32ChnNO].VideoSwtich;
		pSoleAreaStream->rsAreaStreamSet.Fps 				  = pMobileStream[s32ChnNO].Fps;
		pSoleAreaStream->rsAreaStreamSet.Bitrate 			  = (RS_SubBitrate_e)pMobileStream[s32ChnNO].Bitrate;
		pSoleAreaStream->rsAreaStreamSet.BitRateMode 		  = pMobileStream[s32ChnNO].BitrateMode;
		pSoleAreaStream->rsAreaStreamSet.BitrateType 		  = pMobileStream[s32ChnNO].BitrateType;
		pSoleAreaStream->rsAreaStreamSet.CustomBitrate	  = pMobileStream[s32ChnNO].CustomBitrate;
		pSoleAreaStream->rsAreaStreamSet.VideoQuality       = pMobileStream[s32ChnNO].VideoQuality;
		pSoleAreaStream->rsAreaStreamSet.AudioSwitch 		  = pMobileStream[s32ChnNO].AudioSwitch;
		pSoleAreaStream->rsAreaStreamSet.IFrameInterval     = pMobileStream[s32ChnNO].IFrameInterval;
		pSoleAreaStream->rsAreaStreamSet.HaveAudio     		= pIpcJParmManage().getFuncSwitch()->AudioShowFlag;
		pSoleAreaStream->rsAreaStreamSet.VideoEncType       = pMobileStream[s32ChnNO].VideoType;
		pSoleAreaStream->rsAreaStreamSet.ProfileLevel       = pMobileStream[s32ChnNO].ProfileLevel;
		if (pIpcJParmManage().getFuncSwitch()->SimulateMjpegEnable)
		{
			pSoleAreaStream->rsAreaStreamSet.UseJPEG = pIpcJParmManage().getFuncSwitch()->SimulateMjpegEnable;
		}
		else
		{
			pSoleAreaStream->rsAreaStreamSet.UseJPEG			= 0;
		}
#ifdef _SUPPORT_CUSTOM_CONFIG_
		pSoleAreaStream->rsAreaStreamSet.UsedEncType    	= pIpcJParmManage().getFuncSwitch()->Func_Shield_H265;
#else
		pSoleAreaStream->rsAreaStreamSet.UsedEncType = 0;
#endif
		
		/////pSoleMobileStream->Num = 1;
		Size_t size;
		pSoleAreaStream->rsAreaStreamSet.Num = pstSensorCfg->availableResSize[2];
		for(int i = 0; i < pSoleAreaStream->rsAreaStreamSet.Num; i++)
		{
			Resolution_E res = (Resolution_E)pstSensorCfg->availableResIndex[2][i];
			size = GetImageSize(res);
			if(res == RES_D1 && pCamera->FlickerCtrl == 1)
			{
				size.h = 480; 
			}
			pSoleAreaStream->rsAreaStreamSet.Range[i].ResolutionHight = size.h;
			pSoleAreaStream->rsAreaStreamSet.Range[i].ResolutionWidth = size.w;
			if(res == pMobileStream[s32ChnNO].Resolution)
			{
				pSoleAreaStream->rsAreaStreamSet.ResolutionsetIndex = i;
				pSoleAreaStream->rect.w = size.w;
				pSoleAreaStream->rect.h = size.h;
			}
			pSoleAreaStream->rsAreaStreamSet.Range[i].FrameRateMin = pstSensorCfg->minFpsByRes[res];

			if(pCamera->FlickerCtrl == 1)
			{
				pSoleAreaStream->rsAreaStreamSet.Range[i].FrameRateMax = 30;
				Format = 1;
			}
			else
			{
				pSoleAreaStream->rsAreaStreamSet.Range[i].FrameRateMax = 25;
				Format = 0;
			}
			if(pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable)
			{
				pSoleAreaStream->rsAreaStreamSet.UsedEncType=IPC_RS_H264_H265_plus_e;
		        if(pMobileStream->UseVideoTypePlus==1)
		        {
			    	if(pMobileStream[s32ChnNO].VideoType==VT_H264)
			        {
			        	pSoleAreaStream->rsAreaStreamSet.VideoEncType   = VT_H264_PLUS;
			        }
					else if(pMobileStream[s32ChnNO].VideoType==VT_H265)
					{
					  	pSoleAreaStream->rsAreaStreamSet.VideoEncType   = VT_H265_PLUS;
					}
					else
					{
					 	pSoleAreaStream->rsAreaStreamSet.VideoEncType   = VT_H264;
					}
			 	}
			}

			if(pSoleAreaStream->rsAreaStreamSet.Range[i].FrameRateMax > pstSensorCfg->maxFpsByRes[Format][res])
			{
				pSoleAreaStream->rsAreaStreamSet.Range[i].FrameRateMax = pstSensorCfg->maxFpsByRes[Format][res];
			}
			if(pMainStream[s32ChnNO].Resolution == RES_4M || pMainStream[s32ChnNO].Resolution == RES_5M || \
			   pMainStream[s32ChnNO].Resolution == RES_FE_2048 || pMainStream[s32ChnNO].Resolution == RES_FE_1944 || \
			   pMainStream[s32ChnNO].Resolution == RES_FE_2160 || pMainStream[s32ChnNO].Resolution == RES_FE_2128 || \
			   pMainStream[s32ChnNO].Resolution == RES_JUNI_5M || pMainStream[s32ChnNO].Resolution == RES_JUNI_4M)
			{
				if(pSoleAreaStream->rsAreaStreamSet.Range[i].FrameRateMax > pstSensorCfg->maxFpsByRes[Format][pMainStream[0].Resolution])
				{
					pSoleAreaStream->rsAreaStreamSet.Range[i].FrameRateMax = pstSensorCfg->maxFpsByRes[Format][pMainStream[0].Resolution];
				}
			}
			for(RS_S32 k = 0; k < 20; k++)
			{
				SET_BIT_UNINT(&pSoleAreaStream->rsAreaStreamSet.Range[i].BitrateRange, k);
			}
		}


#if 0
		const IpcSysJsonPara::KeyParam_t* pKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
		Resolution_E res = RES_1080P;

		if(pIpcJParmManage().getFuncSwitch()->UseRes2M == RS_FALSE)
		{
			if(pKeyParam->SensorType == SENSOR_AR0330_3M || pKeyParam->SensorType == SENSOR_IMX123)
			{
				res = RES_3M;
			}
			else if(pKeyParam->SensorType == SENSOR_OV4689_4M)
			{
				res = RES_4M;
			}
			else
			{
				res = RES_1080P;
			}
		}
		GetImageSize(res, &size);
#endif

		///if(pIpcJParmManage().getFuncSwitch()->UseRes2M == RS_FALSE)
		///{
			pSoleAreaStream->res_w = pstSensorCfg->viCaptureAttr[pMainStream[0].Resolution].Width;
			pSoleAreaStream->res_h = pstSensorCfg->viCaptureAttr[pMainStream[0].Resolution].Height;
		///}
		/*
		else
		{
			GetImageSize(RES_1080P, &size);
			pSoleAreaStream->res_w = size.w;
			pSoleAreaStream->res_h = size.h;
		}
		*/

		if(pCamera->Mirror)
		{
			pSoleAreaStream->rect.x = pSoleAreaStream->res_w - pAreaStream->x - pSoleAreaStream->rect.w;
		}
		else
		{
			pSoleAreaStream->rect.x = pAreaStream->x;
		}
		if(pCamera->Flip)
		{
			pSoleAreaStream->rect.y = pSoleAreaStream->res_h - pAreaStream->y - pSoleAreaStream->rect.h;
		}
		else
		{
			pSoleAreaStream->rect.y = pAreaStream->y;
		}

		if(pCamera->Rotate == 1)
		{
			RS_S32 tmpX = pSoleAreaStream->rect.x;
			RS_S32 tmpY = pSoleAreaStream->rect.y;
			RS_S32 tmpW = pSoleAreaStream->rect.w;
			RS_S32 tmpH = pSoleAreaStream->rect.h;
			pSoleAreaStream->rect.x = (pSoleAreaStream->res_h - tmpH-tmpY);
			pSoleAreaStream->rect.y = tmpX;
			pSoleAreaStream->rect.w = tmpH;
			pSoleAreaStream->rect.h = tmpW;
		}
		else if(pCamera->Rotate == 2)
		{
			pSoleAreaStream->rect.x = pSoleAreaStream->res_w - pAreaStream->x - pSoleAreaStream->rect.w;
			pSoleAreaStream->rect.y = pSoleAreaStream->res_h - pAreaStream->y - pSoleAreaStream->rect.h;
		}
		else if(pCamera->Rotate == 3)
		{
			RS_S32 tmpX = pSoleAreaStream->rect.x;
			RS_S32 tmpY = pSoleAreaStream->rect.y;
			RS_S32 tmpW = pSoleAreaStream->rect.w;
			RS_S32 tmpH = pSoleAreaStream->rect.h;
			pSoleAreaStream->rect.x = tmpY;
			pSoleAreaStream->rect.y = (pSoleAreaStream->res_w - tmpX - tmpW);
			pSoleAreaStream->rect.w = tmpH;
			pSoleAreaStream->rect.h = tmpW;
		}

		pSoleAreaStream->areaSwitch = pAreaStream->areaSwitch;
		pSoleAreaStream->rsAreaStreamSet.ChannelMask  = (1 << s32ChnNO);
		pSoleAreaStream->rsAreaStreamSet.StructSize  = structSize;
		pSoleAreaStream->ChannelMask = (1 << s32ChnNO);
		pSoleAreaStream->StructSize = structSize;
	}
	else
	{
		IpcSysJsonPara::MobileStreamParam_t mobileStreamParam[MAX_CHN_NUM];
		IpcSysJsonPara::MobileStreamParam_t mobileStreamParamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam);
		rs_memcpy_s(mobileStreamParamBp, sizeof(mobileStreamParam), mobileStreamParam, sizeof(mobileStreamParam));

		IpcSysJsonPara::CutAreaStream_t areaStreamParam[MAX_CHN_NUM];
		IpcSysJsonPara::CutAreaStream_t areaStreamParamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_AREA, areaStreamParam);
		rs_memcpy_s(areaStreamParamBp, sizeof(areaStreamParam), areaStreamParam, sizeof(areaStreamParam));
		//const IpcSysJsonPara::CameraParam_t *pCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::CameraParam_t* pCamera = NULL;
		GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		 
		IpcSysJsonPara::VolumeParam_t volumeParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam);
		bool isNeedreboot=RS_FALSE;
		
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(CHK_BIT_UNINT(&pSoleAreaStream->ChannelMask, i))
			{
				if(size < structSize)
				{
					RSNetNew_SoleStreamset_t tmpMobileStreamParam;
					MobileStreamParamAdapter(&tmpMobileStreamParam, i, ParamToNet, 0);
					rs_memcpy_s((RS_S8*)&pSoleAreaStream->rsAreaStreamSet+size, structSize-size, (RS_S8*)&tmpMobileStreamParam+size, structSize-size);
				}

				
				areaStreamParam->areaSwitch = pSoleAreaStream->areaSwitch;
				areaStreamParam->x = pSoleAreaStream->rect.x;
				areaStreamParam->y = pSoleAreaStream->rect.y;
				areaStreamParam->w = pSoleAreaStream->rect.w;
				areaStreamParam->h = pSoleAreaStream->rect.h;
				if(pCamera->Mirror)
				{
					areaStreamParam->x = pSoleAreaStream->res_w - pSoleAreaStream->rect.x - pSoleAreaStream->rect.w;
				}
				else
				{
					areaStreamParam->x = pSoleAreaStream->rect.x;
				}
				if(pCamera->Flip)
				{
					areaStreamParam->y = pSoleAreaStream->res_h - pSoleAreaStream->rect.y - pSoleAreaStream->rect.h;
				}
				else
				{
					areaStreamParam->y = pSoleAreaStream->rect.y;
				}

				if(pCamera->Rotate == 1)
				{
					RS_S32 tmpX = pSoleAreaStream->rect.x;
					RS_S32 tmpY = pSoleAreaStream->rect.y;
					RS_S32 tmpW = pSoleAreaStream->rect.w;
					RS_S32 tmpH = pSoleAreaStream->rect.h;
					areaStreamParam->x = (pSoleAreaStream->res_h - tmpH-tmpY);
					areaStreamParam->y = tmpX;
					areaStreamParam->w = tmpH;
					areaStreamParam->h = tmpW;
				}
				else if(pCamera->Rotate == 2)
				{
					areaStreamParam->x = pSoleAreaStream->res_w - pSoleAreaStream->rect.x - pSoleAreaStream->rect.w;
					areaStreamParam->y = pSoleAreaStream->res_h - pSoleAreaStream->rect.y - pSoleAreaStream->rect.h;
				}
				else if(pCamera->Rotate == 3)
				{
					RS_S32 tmpX = pSoleAreaStream->rect.x;
					RS_S32 tmpY = pSoleAreaStream->rect.y;
					RS_S32 tmpW = pSoleAreaStream->rect.w;
					RS_S32 tmpH = pSoleAreaStream->rect.h;
					areaStreamParam->x = tmpY;
					areaStreamParam->y = (pSoleAreaStream->res_w - tmpX - tmpW);
					areaStreamParam->w = tmpH;
					areaStreamParam->h = tmpW;
				}

				
				mobileStreamParam[i].VideoSwtich   = pSoleAreaStream->rsAreaStreamSet.VideoSwitch;
				mobileStreamParam[i].BitrateType   = pSoleAreaStream->rsAreaStreamSet.BitrateType;
				mobileStreamParam[i].BitrateMode   = pSoleAreaStream->rsAreaStreamSet.BitRateMode;
				mobileStreamParam[i].Fps           = pSoleAreaStream->rsAreaStreamSet.Fps;
				mobileStreamParam[i].Bitrate       = pSoleAreaStream->rsAreaStreamSet.Bitrate;
				mobileStreamParam[i].CustomBitrate = pSoleAreaStream->rsAreaStreamSet.CustomBitrate;
				mobileStreamParam[i].VideoQuality  = pSoleAreaStream->rsAreaStreamSet.VideoQuality;
				mobileStreamParam[i].IFrameInterval= pSoleAreaStream->rsAreaStreamSet.IFrameInterval;
				mobileStreamParam[i].AudioSwitch   = pSoleAreaStream->rsAreaStreamSet.AudioSwitch;
				mobileStreamParam[i].VideoType 	   = pSoleAreaStream->rsAreaStreamSet.VideoEncType;
				mobileStreamParam[i].ProfileLevel  = pSoleAreaStream->rsAreaStreamSet.ProfileLevel;
				////mobileStreamParam[i].UseJPEG	   = 0;
				if(pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable)
				{
	                if(mobileStreamParam[i].VideoType ==VT_H264_PLUS || mobileStreamParam[i].VideoType == VT_H265_PLUS)
					{
						if(mobileStreamParam[i].VideoType ==VT_H264_PLUS)
						{
						   	mobileStreamParam[i].VideoType   = VT_H264;
							mobileStreamParam[i].UseVideoTypePlus=1;
						}
						else if(mobileStreamParam[i].VideoType==VT_H265_PLUS)
						{
							mobileStreamParam[i].VideoType   = VT_H265;
							mobileStreamParam[i].UseVideoTypePlus=1;
						}
						else
						{
							mobileStreamParam[i].UseVideoTypePlus=1;
						}
					}
					else
					{
						mobileStreamParam[i].UseVideoTypePlus=0;
					}
				}
				
				mobileStreamParam[i].Resolution	= pstSensorCfg->availableResIndex[2][pSoleAreaStream->rsAreaStreamSet.ResolutionsetIndex];

				if(i == MAX_CHN_NUM-1)
				{
					if(mobileStreamParam[i].AudioSwitch == 1 && volumeParam.AudioSwitch == 0)
					{
						volumeParam.AudioSwitch = 1;
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam, false);
					}
				#if defined(__PLATFORM_MTK_SSC327DE__)
					isNeedreboot = MainThread::Instance()->JudgeSteamParamNeedReboot((void*)mobileStreamParam, (void*)mobileStreamParamBp, MENC_TYPE_MOBILESTREAM);
				#endif
					
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_AREA, areaStreamParam, false);
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_AREA,areaStreamParamBp,areaStreamParam);
					
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam, true);
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE,mobileStreamParamBp,mobileStreamParam);
					if(isNeedreboot)
					{
						MainThread::Instance()->DelayRebootSystem(2);
					}
				}
				else
				{
					if(mobileStreamParam[i].AudioSwitch == 1 && volumeParam.AudioSwitch == 0)
					{
						volumeParam.AudioSwitch = 1;
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam, false);
					}
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam, false);
				}
				break;
			}
		}
	}
#endif
	return 0;
}

RS_S32 RsPrivate::NetBasicParamAdapter(RS_VOID* pNetBasicSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pNetBasicSet)
	{
		return -1;
	}

	RSNet_NetworkBaseSet_t *pstNetworkBaseset = (RSNet_NetworkBaseSet_t *)pNetBasicSet;

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::NetGeneralParam_t* pstNetGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
		const IpcSysJsonPara::NetGeneralParam_t* pstNetGenParam = NULL;
		GetStructPtrM(pstNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
		//const IpcSysJsonPara::Net3GParam_t* pstNet3G = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::Net3GParam_t>(IpcSysJsonPara::TYPE_NETWORK_3G);
		const IpcSysJsonPara::Net3GParam_t* pstNet3G = NULL;
		GetStructPtrM(pstNet3G, IpcSysJsonPara::Net3GParam_t, IpcSysJsonPara::TYPE_NETWORK_3G);
		//const IpcSysJsonPara::SysGeneralParam_t* pstSysGeneralParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SysGeneralParam_t>(IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
		const IpcSysJsonPara::SysGeneralParam_t* pstSysGeneralParam = NULL;
		GetStructPtrM(pstSysGeneralParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
		//const IpcSysJsonPara::NewWifiParam_t* pstWifi = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewWifiParam_t>(IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
		const IpcSysJsonPara::NewWifiParam_t* pstWifi = NULL;
		GetStructPtrM(pstWifi, IpcSysJsonPara::NewWifiParam_t, IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
		//const IpcSysJsonPara::HttpsParam_t* pstHttpsParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::HttpsParam_t>(IpcSysJsonPara::TYPE_NETWORK_HTTPS);
		const IpcSysJsonPara::HttpsParam_t* pstHttpsParam = NULL;
		GetStructPtrM(pstHttpsParam, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);

		rs_memcpy_s(pstNetworkBaseset->APN,          sizeof(pstNetworkBaseset->APN), pstNet3G->Apn,              sizeof(pstNet3G->Apn));
		rs_memcpy_s(pstNetworkBaseset->DialCode,     sizeof(pstNetworkBaseset->DialCode), pstNet3G->DataServer,       sizeof(pstNet3G->DataServer));
		rs_memcpy_s(pstNetworkBaseset->User3G,       sizeof(pstNetworkBaseset->User3G), pstNet3G->UserName,         sizeof(pstNet3G->UserName));
		rs_memcpy_s(pstNetworkBaseset->Pwd3G,        sizeof(pstNetworkBaseset->Pwd3G), pstNet3G->Password,         sizeof(pstNet3G->Password));
        rs_memcpy_s(pstNetworkBaseset->IPAddr,       sizeof(pstNetworkBaseset->IPAddr), pstNetGenParam->IPAddr,     sizeof(pstNetworkBaseset->IPAddr));
		rs_memcpy_s(pstNetworkBaseset->NetMask,      sizeof(pstNetworkBaseset->NetMask), pstNetGenParam->Netmask,    sizeof(pstNetworkBaseset->NetMask));
		rs_memcpy_s(pstNetworkBaseset->GateWay,      sizeof(pstNetworkBaseset->GateWay), pstNetGenParam->Gateway,    sizeof(pstNetworkBaseset->GateWay));
		rs_memcpy_s(pstNetworkBaseset->dns1,         sizeof(pstNetworkBaseset->dns1), pstNetGenParam->Dns1,       sizeof(pstNetworkBaseset->dns1));
		rs_memcpy_s(pstNetworkBaseset->dns2,         sizeof(pstNetworkBaseset->dns2), pstNetGenParam->Dns2,       sizeof(pstNetworkBaseset->dns2));
		rs_memcpy_s(pstNetworkBaseset->PPPOEuser,    sizeof(pstNetworkBaseset->PPPOEuser), pstNetGenParam->PPPOEuser,  sizeof(pstNetGenParam->PPPOEuser));
		rs_memcpy_s(pstNetworkBaseset->Password,     sizeof(pstNetworkBaseset->Password), pstNetGenParam->Password,   sizeof(pstNetGenParam->Password));
		rs_memcpy_s(pstNetworkBaseset->WirelessUser, sizeof(pstNetworkBaseset->WirelessUser), pstWifi->ssid,              sizeof(pstNetworkBaseset->WirelessUser));
		rs_memcpy_s(pstNetworkBaseset->WirelessPwd,  sizeof(pstNetworkBaseset->WirelessPwd), pstWifi->pwd,               sizeof(pstNetworkBaseset->WirelessPwd));
		if(pstSysGeneralParam->P2PSwitch == 1 || pstSysGeneralParam->P2PSwitch == 0)
		{
			pstNetworkBaseset->P2Pswitch = 1;
		}
		else
		{
			pstNetworkBaseset->P2Pswitch = 0;
		}

		pstNetworkBaseset->Connect_Procotol     = pstNet3G->ConnectProcotol;
		pstNetworkBaseset->Port                 = pstNetGenParam->ClientPort;
		pstNetworkBaseset->WebPort              = pstNetGenParam->WebPort;
		#if defined(_UI_5_0_)
        if(CHK_BIT(&pstNetGenParam->NetworkMode, STATIC))
        {
            pstNetworkBaseset->NetworkMode = STATIC;
        }
        else if(CHK_BIT(&pstNetGenParam->NetworkMode, DHCP))
        {
            pstNetworkBaseset->NetworkMode = DHCP;
        }
        else if(CHK_BIT(&pstNetGenParam->NetworkMode, PPPOE))
        {
            pstNetworkBaseset->NetworkMode = PPPOE;
        }
        else if(CHK_BIT(&pstNetGenParam->NetworkMode, WIFI))
        {
            pstNetworkBaseset->NetworkMode = WIFI;
        }
        else
        {
            pstNetworkBaseset->NetworkMode = STATIC;
        }

        pstNetworkBaseset->EnableDHCP   = CHK_BIT(&pstNetGenParam->NetworkMode, DHCP) ? 1 : 0;
        pstNetworkBaseset->EnablePPPOE  = CHK_BIT(&pstNetGenParam->NetworkMode, PPPOE) ? 1 : 0;
        pstNetworkBaseset->Enable3G     = CHK_BIT(&pstNetGenParam->NetworkMode, NET3G) ? 1 : 0;
        pstNetworkBaseset->EnableWifi   = pstWifi->wifiSwitch;

        #else
        pstNetworkBaseset->NetworkMode = pstNetGenParam->NetworkMode;
		#endif

		pstNetworkBaseset->UseUPNP     = pstNetGenParam->UseUPNP;
		pstNetworkBaseset->MobilePort  = pstNetGenParam->MobilePort;
		pstNetworkBaseset->UPnP_TMEnable = pstNetGenParam->UPnP_TMEnable;
		pstNetworkBaseset->UseIPV6	 = pIpcJParmManage().getFuncSwitch()->IPV6Enable;

		pstNetworkBaseset->useUPnPStrategy =  0;
		pstNetworkBaseset->UPnPAutoSwitch = pstNetGenParam->u8UPnPAuto;
		pstNetworkBaseset->WebExtPort = pstNetGenParam->u16WebPortEx;
		pstNetworkBaseset->ClientExtPort = pstNetGenParam->u16ClientPortEx;
		pstNetworkBaseset->HttpsExtPort = pstNetGenParam->u16httpsPortEx;
		pstNetworkBaseset->HttpsIntPort = pstHttpsParam->HttpsPort;

#ifdef _SUPPORT_UPNP_
		pstNetworkBaseset->ClientAutoExtPort = Intf_UPnP::Instance()->checkExternClientPort();
		pstNetworkBaseset->WebAutoExtPort = Intf_UPnP::Instance()->checkExternWebPort();
		pstNetworkBaseset->HttpsAutoExtPort = Intf_UPnP::Instance()->checkExternHttpsPort();
		pstNetworkBaseset->RtspAutoExtPort = Intf_UPnP::Instance()->checkExternRtspPort();
		pstNetworkBaseset->ExternWebPortStatus = Intf_UPnP::Instance()->checkExternPortVaild(RUSE_WEB_PORT);
		pstNetworkBaseset->ExternPortStatus = Intf_UPnP::Instance()->checkExternPortVaild(RUSE_CLIENT_PORT);
		pstNetworkBaseset->ExternHttpsPortStatus = Intf_UPnP::Instance()->checkExternPortVaild(RUSE_HTTPS_PORT);
		pstNetworkBaseset->ExternRtspPortStatus = Intf_UPnP::Instance()->checkExternPortVaild(RUSE_RTSP_PORT);
#endif

        pstNetworkBaseset->WifiStation = 0;
#if defined(_UI_5_0_)
        if(CHK_BIT(&pstNetGenParam->NetworkMode, DHCP) || CHK_BIT(&pstNetGenParam->NetworkMode, PPPOE) || \
            CHK_BIT(&pstNetGenParam->NetworkMode, WIFI))
        {
            RS_U8 u8IpAddr [4] = {0};
            RS_U8 u8NetMask [4] = {0};
            RS_U8 u8GateWay [4] = {0};
            RS_U8 u8Dns [4] = {0};

            if(-1 != GetIpAndNetMask(u8IpAddr, u8NetMask))
            {
                rs_memcpy_s(pstNetworkBaseset->IPAddr, sizeof(pstNetworkBaseset->IPAddr),   u8IpAddr,   sizeof(u8IpAddr));
                rs_memcpy_s(pstNetworkBaseset->NetMask, sizeof(pstNetworkBaseset->NetMask),  u8NetMask,   sizeof(u8NetMask));
            }

            if(-1 != GetGateWayFromFile(u8GateWay, "eth0"))
            {
                rs_memcpy_s(pstNetworkBaseset->GateWay, sizeof(pstNetworkBaseset->GateWay),   u8GateWay, sizeof(u8GateWay));
            }

            if(-1 != GetDnsAddr(u8Dns))
            {
                rs_memcpy_s(pstNetworkBaseset->dns1, sizeof(pstNetworkBaseset->dns1),   u8Dns, sizeof(u8Dns));
            }

            if(CHK_BIT(&pstNetGenParam->NetworkMode, WIFI))
            {
                GetIpAndNetMask(pstNetworkBaseset->WifiIPAddr, NULL, "wlan0");
                #ifdef _SUPPORT_NETWORK_WIFI_
    			pstNetworkBaseset->WifiStation = m_pMainThread->m_stRemoteWifiStatus.RetVal;
                #endif
            }

            if(CHK_BIT(&pstNetGenParam->NetworkMode, PPPOE))
            {
                if(-1 != GetIpAndNetMask(u8IpAddr, u8NetMask, "ppp0"))
                {
                    rs_memcpy_s(pstNetworkBaseset->IPAddr, sizeof(pstNetworkBaseset->IPAddr),   u8IpAddr,   sizeof(u8IpAddr));
                    rs_memcpy_s(pstNetworkBaseset->NetMask, sizeof(pstNetworkBaseset->NetMask),   u8NetMask,   sizeof(u8NetMask));
                }
                if(-1 != GetGateWayFromFile(u8GateWay, "ppp0"))
                {
                    rs_memcpy_s(pstNetworkBaseset->GateWay, sizeof(pstNetworkBaseset->GateWay),   u8GateWay, sizeof(u8GateWay));
                }
            }
        }
#else
		if(pstNetGenParam->NetworkMode == DHCP)
		{
			RS_U8 u8IpAddr [4] = {0};
			RS_U8 u8NetMask [4] = {0};
			RS_U8 u8GateWay [4] = {0};
            RS_U8 u8Dns [4] = {0};

			if(-1 != GetNetworkState(NULL, NULL, u8IpAddr, u8NetMask, NULL, "eth0"))
			{
				rs_memcpy_s(pstNetworkBaseset->IPAddr, sizeof(pstNetworkBaseset->IPAddr),  u8IpAddr,   sizeof(u8IpAddr));
				rs_memcpy_s(pstNetworkBaseset->NetMask, sizeof(pstNetworkBaseset->NetMask),   u8NetMask,   sizeof(u8NetMask));
			}
			else
			{
				rs_memcpy_s(pstNetworkBaseset->IPAddr, sizeof(pstNetworkBaseset->IPAddr),   pstNetGenParam->IPAddr,   sizeof(pstNetworkBaseset->IPAddr));
			}
			if(-1 != GetGateWayFromFile(u8GateWay, "eth0"))
			{
				rs_memcpy_s(pstNetworkBaseset->GateWay, sizeof(pstNetworkBaseset->GateWay),   u8GateWay,	sizeof(u8GateWay));
			}
            if(-1 != GetDnsAddr(u8Dns))
            {
                rs_memcpy_s(pstNetworkBaseset->dns1, sizeof(pstNetworkBaseset->dns1),   u8Dns, sizeof(u8Dns));
            }
		}
		else if(pstNetGenParam->NetworkMode == PPPOE)
		{
			RS_U8 u8IpAddr [4] = {0};
			RS_U8 u8NetMask [4] = {0};

			if(-1 != GetNetworkState(NULL, NULL, u8IpAddr, u8NetMask, NULL, "ppp0"))
			{
				rs_memcpy_s(pstNetworkBaseset->IPAddr, sizeof(pstNetworkBaseset->IPAddr),   u8IpAddr,   sizeof(u8IpAddr));
				rs_memcpy_s(pstNetworkBaseset->NetMask,  sizeof(pstNetworkBaseset->NetMask),  u8NetMask,   sizeof(u8NetMask));
			}
			else
			{
				rs_memcpy_s(pstNetworkBaseset->IPAddr,sizeof(pstNetworkBaseset->IPAddr),    pstNetGenParam->IPAddr,   sizeof(pstNetworkBaseset->IPAddr));
			}
		}
		else if(pstNetGenParam->NetworkMode == WIFI)
		{
			RS_U8 u8IpAddr [4] = {0};
			if(-1 != GetNetworkState(NULL, NULL, u8IpAddr, NULL, NULL, "wlan0"))
			{
				rs_memcpy_s(pstNetworkBaseset->WifiIPAddr,  sizeof(pstNetworkBaseset->WifiIPAddr),  u8IpAddr,   sizeof(u8IpAddr));
			}
			else
			{
				rs_memcpy_s(pstNetworkBaseset->WifiIPAddr, sizeof(pstNetworkBaseset->WifiIPAddr),   pstNetGenParam->IPAddr,   sizeof(pstNetworkBaseset->WifiIPAddr));
			}
			rs_memcpy_s(pstNetworkBaseset->IPAddr, sizeof(pstNetworkBaseset->IPAddr),   pstNetGenParam->IPAddr,   sizeof(pstNetworkBaseset->IPAddr));
            #ifdef _SUPPORT_NETWORK_WIFI_
            pstNetworkBaseset->WifiStation = m_pMainThread->m_stRemoteWifiStatus.RetVal;
            #endif
		}
#endif

		pstNetworkBaseset->StructSize  = sizeof(RSNet_NetworkBaseSet_t);
	}
	else
	{
		if(size < sizeof(RSNet_NetworkBaseSet_t))
		{
			RSNet_NetworkBaseSet_t tmpNetGenParam;
			NetBasicParamAdapter(&tmpNetGenParam, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pstNetworkBaseset+size, sizeof(RSNet_NetworkBaseSet_t)-size, (RS_S8*)&tmpNetGenParam+size, sizeof(RSNet_NetworkBaseSet_t)-size);
		}

		IpcSysJsonPara::NetGeneralParam_t stNetGenParam, stNetGenParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, stNetGenParam);
		rs_memcpy_s(&stNetGenParamBp, sizeof(IpcSysJsonPara::NetGeneralParam_t), &stNetGenParam, sizeof(IpcSysJsonPara::NetGeneralParam_t));

		IpcSysJsonPara::Net3GParam_t stNet3GParam, stNet3GParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_3G, stNet3GParam);
		rs_memcpy_s(&stNet3GParamBp,  sizeof(IpcSysJsonPara::Net3GParam_t),  &stNet3GParam,  sizeof(IpcSysJsonPara::Net3GParam_t));

		IpcSysJsonPara::KeyParam_t stKeyParam, stKeyParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stKeyParam);
		rs_memcpy_s(&stKeyParamBp,  sizeof(IpcSysJsonPara::KeyParam_t),  &stKeyParam,  sizeof(IpcSysJsonPara::KeyParam_t));

		IpcSysJsonPara::NewWifiParam_t stWifi,stWifiBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, stWifi);
		rs_memcpy_s(&stWifiBp,  sizeof(IpcSysJsonPara::NewWifiParam_t),  &stWifi,  sizeof(IpcSysJsonPara::NewWifiParam_t));

		IpcSysJsonPara::HttpsParam_t stHttpsParam, stHttpsParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS, stHttpsParam);
		rs_memcpy_s(&stHttpsParamBp, sizeof(IpcSysJsonPara::HttpsParam_t), &stHttpsParam, sizeof(IpcSysJsonPara::HttpsParam_t));

		rs_memcpy_s(stNet3GParam.Apn,		sizeof(stNet3GParam.Apn),  pstNetworkBaseset->APN,		 sizeof(stNet3GParam.Apn));
		rs_memcpy_s(stNet3GParam.DataServer,sizeof(stNet3GParam.DataServer),pstNetworkBaseset->DialCode,	 sizeof(stNet3GParam.DataServer));
		rs_memcpy_s(stNet3GParam.UserName,  sizeof(stNet3GParam.UserName),pstNetworkBaseset->WirelessUser, sizeof(stNet3GParam.UserName));
		rs_memcpy_s(stNet3GParam.Password,  sizeof(stNet3GParam.Password), pstNetworkBaseset->WirelessPwd,  sizeof(stNet3GParam.Password));

#if defined(_UI_5_0_)
        if(!CHK_BIT(&stNetGenParam.NetworkMode, PPPOE))
#endif
		{
            do
            {
                if((RS_FALSE == CheckMaskAdress(pstNetworkBaseset->NetMask)) || \
                (RS_FALSE == CheckIPadress(pstNetworkBaseset->IPAddr, pstNetworkBaseset->NetMask, pstNetworkBaseset->GateWay)))
                {
                    DEBUG("check ip<%03d.%03d.%03d.%03d> netmask<%03d.%03d.%03d.%03d> gateway<%03d.%03d.%03d.%03d> error ...", \
                        pstNetworkBaseset->IPAddr[0], pstNetworkBaseset->IPAddr[1], pstNetworkBaseset->IPAddr[2], pstNetworkBaseset->IPAddr[3], \
                        pstNetworkBaseset->NetMask[0], pstNetworkBaseset->NetMask[1], pstNetworkBaseset->NetMask[2], pstNetworkBaseset->NetMask[3], \
                        pstNetworkBaseset->GateWay[0], pstNetworkBaseset->GateWay[1], pstNetworkBaseset->GateWay[2], pstNetworkBaseset->GateWay[3]);
                    break;
                }

                rs_memcpy_s(stNetGenParam.IPAddr,  sizeof(stNetGenParam.IPAddr),   pstNetworkBaseset->IPAddr,       sizeof(pstNetworkBaseset->IPAddr));
                rs_memcpy_s(stNetGenParam.Gateway, sizeof(stNetGenParam.Gateway),   pstNetworkBaseset->GateWay,      sizeof(pstNetworkBaseset->GateWay));
            }while(0);
		}

		rs_memcpy_s(stNetGenParam.Dns1,	    sizeof(stNetGenParam.Dns1), pstNetworkBaseset->dns1,	     sizeof(pstNetworkBaseset->dns1));
		rs_memcpy_s(stNetGenParam.Dns2,	    sizeof(stNetGenParam.Dns2), pstNetworkBaseset->dns2,	     sizeof(pstNetworkBaseset->dns2));
		rs_memcpy_s(stNetGenParam.PPPOEuser,sizeof(stNetGenParam.PPPOEuser),  pstNetworkBaseset->PPPOEuser,    sizeof(stNetGenParam.PPPOEuser));
		rs_memcpy_s(stNetGenParam.Password, sizeof(stNetGenParam.Password),  pstNetworkBaseset->Password,     sizeof(stNetGenParam.Password));
		rs_memcpy_s(stWifi.ssid,            sizeof(stWifi.ssid),  pstNetworkBaseset->WirelessUser, sizeof(pstNetworkBaseset->WirelessUser));
		rs_memcpy_s(stWifi.pwd,             sizeof(stWifi.pwd),  pstNetworkBaseset->WirelessPwd,  sizeof(pstNetworkBaseset->WirelessPwd));

		stNet3GParam.ConnectProcotol = pstNetworkBaseset->Connect_Procotol;
		stNetGenParam.ClientPort  = pstNetworkBaseset->Port;
		stNetGenParam.WebPort     = pstNetworkBaseset->WebPort;
		stKeyParam.ClientPort		= pstNetworkBaseset->Port;
		stKeyParam.WebPort        = pstNetworkBaseset->WebPort;

		#if defined(_UI_5_0_)
        RS_U32 u32NetworkMode = 0;
        stWifi.wifiSwitch = 0;

        if(CHK_BIT(&stNetGenParam.NetworkMode, STATIC))
        {
            u32NetworkMode = STATIC;
        }
        else if(CHK_BIT(&stNetGenParam.NetworkMode, DHCP))
        {
            u32NetworkMode = DHCP;
        }
        else if(CHK_BIT(&stNetGenParam.NetworkMode, PPPOE))
        {
            u32NetworkMode = PPPOE;
        }
        else if(CHK_BIT(&stNetGenParam.NetworkMode, WIFI))
        {
            u32NetworkMode = WIFI;
        }
        else
        {
            u32NetworkMode = STATIC;
        }

        if(u32NetworkMode != pstNetworkBaseset->NetworkMode)
        {
            stNetGenParam.NetworkMode = 0;
            switch(pstNetworkBaseset->NetworkMode)
            {
                case WIFI:
                {
                    SET_BIT(&stNetGenParam.NetworkMode, WIFI);
                    stWifi.wifiSwitch = 1;
                }
                    break;
                case PPPOE:
                {
                    SET_BIT(&stNetGenParam.NetworkMode, PPPOE);
                }
                    break;
                case DHCP:
                {
                    SET_BIT(&stNetGenParam.NetworkMode, DHCP);
                }
                    break;
                case STATIC:
                default:
                {
                    SET_BIT(&stNetGenParam.NetworkMode, STATIC);
                }
                    break;
            }
        }
        else
        {
            if(1 == pstNetworkBaseset->EnableDHCP)
            {
                SET_BIT(&stNetGenParam.NetworkMode, DHCP);
                CLR_BIT(&stNetGenParam.NetworkMode, STATIC);
            }
            else
            {
                SET_BIT(&stNetGenParam.NetworkMode, STATIC);
                CLR_BIT(&stNetGenParam.NetworkMode, DHCP);
            }
            if(1 == pstNetworkBaseset->EnablePPPOE)
            {
                SET_BIT(&stNetGenParam.NetworkMode, PPPOE);
            }
            else
            {
                CLR_BIT(&stNetGenParam.NetworkMode, PPPOE);
            }
            if(1 == pstNetworkBaseset->Enable3G)
            {
                SET_BIT(&stNetGenParam.NetworkMode, NET3G);
            }
            else
            {
                CLR_BIT(&stNetGenParam.NetworkMode, NET3G);
            }
            if(1 == pstNetworkBaseset->EnableWifi)
            {
                SET_BIT(&stNetGenParam.NetworkMode, WIFI);
                stWifi.wifiSwitch = 1;
            }
            else
            {
                CLR_BIT(&stNetGenParam.NetworkMode, WIFI);
            }
        }

        if(CHK_BIT(&stNetGenParam.NetworkMode, PPPOE) && \
            ((stNetGenParam.PPPOEuser[0] == '\0') || (stNetGenParam.Password[0] == '\0')))
        {
            DEBUG("check PPPoE no username or passwd ...");
            return -1;
        }
		#else
		stNetGenParam.NetworkMode = pstNetworkBaseset->NetworkMode;
        if(pstNetworkBaseset->NetworkMode == WIFI)
        {
            stWifi.wifiSwitch = 1;
        }
        else
        {
            stWifi.wifiSwitch = 0;
        }

        if((stNetGenParam.NetworkMode == PPPOE) && \
            ((stNetGenParam.PPPOEuser[0] == '\0') || (stNetGenParam.Password[0] == '\0')))
        {
            DEBUG("check PPPoE no username or passwd ...");
            return -1;
        }
		#endif

		stNetGenParam.UseUPNP     = pstNetworkBaseset->UseUPNP;
		stNetGenParam.MobilePort  = pstNetworkBaseset->MobilePort;
		stHttpsParam.HttpsPort    = pstNetworkBaseset->HttpsIntPort;
		stNetGenParam.UPnP_TMEnable = pstNetworkBaseset->UPnP_TMEnable;

		//const IpcSysJsonPara::NewEmailParam_t* pstEmailParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewEmailParam_t>(IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
		const IpcSysJsonPara::NewEmailParam_t* pstEmailParam = NULL;
		GetStructPtrM(pstEmailParam, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
		//const IpcSysJsonPara::NewFtpParam_t* pstFtp = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewFtpParam_t>(IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);
		const IpcSysJsonPara::NewFtpParam_t* pstFtp = NULL;
		GetStructPtrM(pstFtp, IpcSysJsonPara::NewFtpParam_t, IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);
		//const IpcSysJsonPara::RtspParam_t *pstRtspParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RtspParam_t>(IpcSysJsonPara::TYPE_NETWORK_RTSP);
		const IpcSysJsonPara::RtspParam_t* pstRtspParam = NULL;
		GetStructPtrM(pstRtspParam, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);
		//const IpcSysJsonPara::MulticastParam_t* pstMulticast = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MulticastParam_t>(IpcSysJsonPara::TYPE_NETWORK_MULTICAST);
		const IpcSysJsonPara::MulticastParam_t* pstMulticast = NULL;
		GetStructPtrM(pstMulticast, IpcSysJsonPara::MulticastParam_t, IpcSysJsonPara::TYPE_NETWORK_MULTICAST);
        std::vector<RS_U32> vu32Port;
        RS_BOOL bPortConflict = RS_FALSE;

        vu32Port.push_back(stNetGenParam.ClientPort);
        vu32Port.push_back(stNetGenParam.WebPort);
        vu32Port.push_back(stNetGenParam.MobilePort);
        vu32Port.push_back(stHttpsParam.HttpsPort);
        vu32Port.push_back(pstEmailParam->Port);
        vu32Port.push_back(pstFtp->FtpPort);
        vu32Port.push_back(pstRtspParam->RtspPort);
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

        if(!VALID_PORT(stNetGenParam.ClientPort) || !VALID_PORT(stNetGenParam.WebPort) || \
        !VALID_PORT(stNetGenParam.MobilePort) || !VALID_PORT(stHttpsParam.HttpsPort) || \
        (bPortConflict == RS_TRUE))
		{
        	DEBUG("network port error or conflict ...");
			return -1;
		}

		stNetGenParam.u8UPnPAuto = pstNetworkBaseset->UPnPAutoSwitch;
		if(stNetGenParam.u8UPnPAuto == 0)
		{
            stNetGenParam.u16httpsPortEx = pstNetworkBaseset->HttpsExtPort;
			stNetGenParam.u16ClientPortEx = pstNetworkBaseset->ClientExtPort;
			stNetGenParam.u16WebPortEx = pstNetworkBaseset->WebExtPort;
		}

#ifdef _SUPPORT_NETWORK_P2PPUSH_
		RS_U8 P2PSwitchChange = 0;
		IpcSysJsonPara::SysGeneralParam_t stSysGeneralParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGeneralParam);
		if(stSysGeneralParam.P2PSwitch != pstNetworkBaseset->P2Pswitch)
		{
			P2PSwitchChange = 1;
		}
		if(pstNetworkBaseset->P2Pswitch)
		{
			stSysGeneralParam.P2PSwitch =  1;
		}
		else
		{
			stSysGeneralParam.P2PSwitch =  2;
		}
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGeneralParam, false);
		if(P2PSwitchChange == 1)
		{
			if(stSysGeneralParam.P2PSwitch == 2)
			{
				if(!m_pMainThread->CloseP2P())
				{
					DEBUG("Close P2P is Failed");
				}
			}
			else
			{
				if(!m_pMainThread->OpenP2P())
				{
					DEBUG("Enable P2P is Failed");
				}
			}
			P2PSwitchChange = 0;
		}
#endif

        if(0 != memcmp(&stNet3GParamBp, &stNet3GParam, sizeof(stNet3GParam)))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_3G, stNet3GParam, false);
		}
        if(0 != memcmp(&stKeyParamBp, &stKeyParam, sizeof(stKeyParam)))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stKeyParam, false);
		}
        if(0 != memcmp(&stHttpsParamBp, &stHttpsParam, sizeof(stHttpsParam)))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS, stHttpsParam, false);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_HTTPS, &stHttpsParamBp, &stHttpsParam);
		}
        if(0 != memcmp(&stHttpsParamBp, &stHttpsParam, sizeof(stHttpsParam)))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS, stHttpsParam, false);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_HTTPS, &stHttpsParamBp, &stHttpsParam);
		}
        if(0 != memcmp(&stWifiBp, &stWifi, sizeof(stWifi)))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, stWifi, false);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, &stWifiBp, &stWifi);
		}

        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, stNetGenParam, true);
		m_pMainThread->DelaySetNetParamter(&stNetGenParamBp, &stNetGenParam);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_GRNERAL, &stNetGenParamBp, &stNetGenParam);
	}

	return 0;
}

RS_S32 RsPrivate::MobileParamAdapter(RS_VOID* pMobileSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pMobileSet)
	{
		return -1;
	}

	RSNet_MobileSet_t *pstMobileset = (RSNet_MobileSet_t *)pMobileSet;

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::MobileParam_t* pstMobile =  pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileParam_t>(IpcSysJsonPara::TYPE_NETWORK_MOBILE);
		const IpcSysJsonPara::MobileParam_t* pstMobile = NULL;
		GetStructPtrM(pstMobile, IpcSysJsonPara::MobileParam_t, IpcSysJsonPara::TYPE_NETWORK_MOBILE);
		rs_memcpy_s(pstMobileset->MobileUserName, sizeof(pstMobileset->MobileUserName), pstMobile->UserName, sizeof(pstMobile->UserName));
		rs_memcpy_s(pstMobileset->MobileUserPwd, sizeof(pstMobileset->MobileUserPwd), pstMobile->UserPwd, sizeof(pstMobile->UserPwd));
		pstMobileset->StructSize = sizeof(RSNet_MobileSet_t);
	}
	else
	{
		if(size < sizeof(RSNet_MobileSet_t))
		{
			RSNet_MobileSet_t mobileSet;
			MobileParamAdapter(&mobileSet, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pstMobileset+size, sizeof(RSNet_MobileSet_t)-size, (RS_S8*)&mobileSet+size, sizeof(RSNet_MobileSet_t)-size);
		}

		IpcSysJsonPara::MobileParam_t stMobileParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MOBILE, stMobileParam);
		rs_memcpy_s(stMobileParam.UserName, sizeof(stMobileParam.UserName), pstMobileset->MobileUserName, sizeof(stMobileParam.UserName));
		rs_memcpy_s(stMobileParam.UserPwd, sizeof(stMobileParam.UserPwd), pstMobileset->MobileUserPwd, sizeof(stMobileParam.UserPwd));
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MOBILE, stMobileParam, true);
	}

	return 0;
}

#ifndef _SDK_FLASH_8M_
RS_S32 RsPrivate::HTTPsParamAdapter(RS_VOID* pHttpsSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pHttpsSet)
	{
		return -1;
	}

	RSNet_HttpsParam_t *pstHttpsSet = (RSNet_HttpsParam_t *)pHttpsSet;

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::HttpsParam_t* pstHttpsParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::HttpsParam_t>(IpcSysJsonPara::TYPE_NETWORK_HTTPS);
		const IpcSysJsonPara::HttpsParam_t* pstHttpsParam = NULL;
		GetStructPtrM(pstHttpsParam, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);
		pstHttpsSet->HttpsSwitch = pstHttpsParam->HttpsSwitch;
		pstHttpsSet->HttpsType   = pstHttpsParam->HttpsType;
		pstHttpsSet->HttpsPort   = pstHttpsParam->HttpsPort;
		pstHttpsSet->Structsize  = sizeof(RSNet_HttpsParam_t);
	}
	else
	{
		if(size < sizeof(RSNet_HttpsParam_t))
		{
			RSNet_HttpsParam_t tmpHttpsSet;
			HTTPsParamAdapter(&tmpHttpsSet, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pstHttpsSet+size, sizeof(RSNet_HttpsParam_t)-size, (RS_S8*)&tmpHttpsSet+size, sizeof(RSNet_HttpsParam_t)-size);
		}

        //const IpcSysJsonPara::NetGeneralParam_t* pstGeneralParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
        const IpcSysJsonPara::NetGeneralParam_t* pstGeneralParam = NULL;
		GetStructPtrM(pstGeneralParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
		//const IpcSysJsonPara::NewEmailParam_t* pstEmailParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewEmailParam_t>(IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
		const IpcSysJsonPara::NewEmailParam_t* pstEmailParam = NULL;
		GetStructPtrM(pstEmailParam, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
		//const IpcSysJsonPara::RtspParam_t *pstRtspParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RtspParam_t>(IpcSysJsonPara::TYPE_NETWORK_RTSP);
		const IpcSysJsonPara::RtspParam_t* pstRtspParam = NULL;
		GetStructPtrM(pstRtspParam, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);
		//const IpcSysJsonPara::NewFtpParam_t* pstFtp = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewFtpParam_t>(IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);
		const IpcSysJsonPara::NewFtpParam_t* pstFtp = NULL;
		GetStructPtrM(pstFtp, IpcSysJsonPara::NewFtpParam_t, IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);
		//const IpcSysJsonPara::MulticastParam_t* pstMulticast = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MulticastParam_t>(IpcSysJsonPara::TYPE_NETWORK_MULTICAST);
		const IpcSysJsonPara::MulticastParam_t* pstMulticast = NULL;
		GetStructPtrM(pstMulticast, IpcSysJsonPara::MulticastParam_t, IpcSysJsonPara::TYPE_NETWORK_MULTICAST);

		IpcSysJsonPara::HttpsParam_t stHttpParam, stHttpParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS, stHttpParam);
		rs_memcpy_s(&stHttpParamBp, sizeof(IpcSysJsonPara::HttpsParam_t), &stHttpParam, sizeof(IpcSysJsonPara::HttpsParam_t));

		stHttpParam.HttpsSwitch = pstHttpsSet->HttpsSwitch;
		stHttpParam.HttpsType   = pstHttpsSet->HttpsType;
		stHttpParam.HttpsPort   = pstHttpsSet->HttpsPort;

        std::vector<RS_U32> vu32Port;
        RS_BOOL bPortConflict = RS_FALSE;

        vu32Port.push_back(stHttpParam.HttpsPort);
        vu32Port.push_back(pstGeneralParam->ClientPort);
        vu32Port.push_back(pstGeneralParam->WebPort);
        vu32Port.push_back(pstGeneralParam->MobilePort);
        vu32Port.push_back(pstRtspParam->RtspPort);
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

        if(!VALID_PORT(stHttpParam.HttpsPort) || (bPortConflict == RS_TRUE))
		{
        	DEBUG("network port error or conflict ...");
			return -1;
		}

		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS, stHttpParam, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_HTTPS, &stHttpParamBp, &stHttpParam);
	}

	return 0;
}

RS_S32 RsPrivate::CertificatesParamAdapter(RS_VOID* pCertificatesSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pCertificatesSet)
	{
		return -1;
	}

	RSNet_CertificatesParam_t *pstCertificatesset = (RSNet_CertificatesParam_t *)pCertificatesSet;

	if(bDirection == ParamToNet)
	{
		return -1;
	}
	else
	{
		IpcSysJsonPara::HttpsFileParam_t stHttpsFileParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS_FILE, stHttpsFileParam);
		RS_S8 s8CertFile[8 * 1024];
		rs_memset_s(s8CertFile, 8 * 1024, 0, 8 * 1024);

		switch(pstCertificatesset->Certype)
		{
			case HTTPs_Certificate:
			{
				rs_memcpy_s(s8CertFile, sizeof(s8CertFile), pstCertificatesset->Cerbuf, pstCertificatesset->CerLen);
				rs_memcpy_s(&s8CertFile[0] + pstCertificatesset->CerLen, stHttpsFileParam.HttpsFileSize[1], &stHttpsFileParam.HttpsFile[0] + stHttpsFileParam.HttpsFileSize[0], stHttpsFileParam.HttpsFileSize[1]);
				stHttpsFileParam.HttpsFileSize[0] = pstCertificatesset->CerLen;
			}
    			break;
			case HTTps_Key:
			{
				rs_memcpy_s(&s8CertFile[0], stHttpsFileParam.HttpsFileSize[0], &stHttpsFileParam.HttpsFile[0], stHttpsFileParam.HttpsFileSize[0]);
				rs_memcpy_s(&s8CertFile[0] + stHttpsFileParam.HttpsFileSize[0], pstCertificatesset->CerLen, pstCertificatesset->Cerbuf, pstCertificatesset->CerLen);
				stHttpsFileParam.HttpsFileSize[1] = pstCertificatesset->CerLen;
			}
			    break;
			default:
			{
			    DEBUG("unknow type<%d>", pstCertificatesset->Certype);
				return RS_FALSE;
                break;
			}
		}
		
		// size_t certFileLen = strlen(s8CertFile); 
		// if (certFileLen >= sizeof(stHttpsFileParam.HttpsFile)) 
		// {
		// 	certFileLen = sizeof(stHttpsFileParam.HttpsFile) - 1;
		// }
		// rs_memcpy_s(stHttpsFileParam.HttpsFile, sizeof(stHttpsFileParam.HttpsFile), s8CertFile, certFileLen);
		// stHttpsFileParam.HttpsFile[certFileLen] = '\0';
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS_FILE, stHttpsFileParam, true);
	}

	return 0;
}
#endif

#ifdef _SUPPORT_SNMPD_
RS_S32 RsPrivate::SnmpParamAdapter(RS_VOID* pSnmpSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pSnmpSet)
	{
		return -1;
	}

	RSNet_Snmp_t *pstSNMPset = (RSNet_Snmp_t *)pSnmpSet;

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::SnmpParam_t* pstSnmpParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SnmpParam_t>(IpcSysJsonPara::TYPE_NETWORK_SNMP);
		const IpcSysJsonPara::SnmpParam_t* pstSnmpParam = NULL;
		GetStructPtrM(pstSnmpParam, IpcSysJsonPara::SnmpParam_t, IpcSysJsonPara::TYPE_NETWORK_SNMP);

		pstSNMPset->SnmpPort = pstSnmpParam->SnmpPort;
		pstSNMPset->Trapport = pstSnmpParam->Trapport;
		pstSNMPset->SnmpVersions = pstSnmpParam->SnmpVersions;
		pstSNMPset->SecurityLevel = pstSnmpParam->SecurityLevel;
		pstSNMPset->snmpEnable = pstSnmpParam->SnmpEnable;

		rs_memcpy_s(pstSNMPset->TrapIPAddr, sizeof(pstSNMPset->TrapIPAddr), pstSnmpParam->TrapIPAddr, sizeof(pstSnmpParam->TrapIPAddr));
		rs_memcpy_s(pstSNMPset->readcommunity, sizeof(pstSNMPset->readcommunity), pstSnmpParam->readcommunity, sizeof(pstSnmpParam->readcommunity) );
		rs_memcpy_s(pstSNMPset->writecommunity, sizeof(pstSNMPset->writecommunity), pstSnmpParam->writecommunity, sizeof(pstSnmpParam->writecommunity));

        RS_U8 u8NetIp[4] = {0};
		RS_S8 s8TemIP[32] = {0};
        RS_U8 u8Mac[6] = {0};

        GetMacAddress("eth0", u8Mac);
        GetNetworkState(NULL, NULL, u8NetIp, NULL, NULL, "eth0");
        rs_sprintf_s(s8TemIP, sizeof(s8TemIP), "%d.%d.%d.%d", u8NetIp[0], u8NetIp[1], u8NetIp[2], u8NetIp[3]);
		rs_memcpy_s(pstSNMPset->IpcIp, sizeof(pstSNMPset->IpcIp), s8TemIP, sizeof(s8TemIP));
	    rs_memcpy_s(pstSNMPset->Mac, sizeof(pstSNMPset->Mac), u8Mac, sizeof(u8Mac));
		rs_memcpy_s(pstSNMPset->Authentication, sizeof(pstSNMPset->Authentication), pstSnmpParam->Authentication, sizeof(pstSnmpParam->Authentication));
		pstSNMPset->StructSize = sizeof(RSNet_Snmp_t);
	}
	else
	{
	     if(size < sizeof(RSNet_Snmp_t))
		{
			RSNet_Snmp_t tmpSnmpParam;
			SnmpParamAdapter(&tmpSnmpParam, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pstSNMPset+size, sizeof(RSNet_Snmp_t)-size, (RS_S8*)&tmpSnmpParam+size, sizeof(RSNet_Snmp_t)-size);
		}

		IpcSysJsonPara::SnmpParam_t stSnmpParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_SNMP, stSnmpParam);

		stSnmpParam.SnmpVersions = pstSNMPset->SnmpVersions;
		stSnmpParam.SecurityLevel = pstSNMPset->SecurityLevel;
	    stSnmpParam.SnmpEnable = pstSNMPset->snmpEnable;
		stSnmpParam.SnmpPort = pstSNMPset->SnmpPort;
		stSnmpParam.Trapport = pstSNMPset->Trapport;
		rs_memcpy_s(stSnmpParam.readcommunity, sizeof(stSnmpParam.readcommunity), pstSNMPset->readcommunity, sizeof(pstSNMPset->readcommunity));
		rs_memcpy_s(stSnmpParam.writecommunity, sizeof(stSnmpParam.writecommunity), pstSNMPset->writecommunity, sizeof(pstSNMPset->writecommunity));
		rs_memcpy_s(stSnmpParam.TrapIPAddr, sizeof(stSnmpParam.TrapIPAddr), pstSNMPset->TrapIPAddr, sizeof(pstSNMPset->TrapIPAddr));
		if(pstSNMPset->SnmpVersions == 4)
		{
			rs_memcpy_s(stSnmpParam.Authentication, sizeof(stSnmpParam.Authentication), pstSNMPset->Authentication, sizeof(pstSNMPset->Authentication));
		}

		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_SNMP, stSnmpParam, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_SNMP, (RS_VOID *)-1, &stSnmpParam);
	}

	return 0;
}
#endif

RS_S32 RsPrivate::PushParamAdapter(RS_VOID* pVVPushSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pVVPushSet)
	{
		return -1;
	}
	RSNet_Push_Subscrip *pVVPUSHSet = (RSNet_Push_Subscrip *)pVVPushSet;
	RS_U32 structSize = sizeof(RSNet_Push_Subscrip);
	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::VVPushSubscripParam_t* pVVPush = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::VVPushSubscripParam_t>(IpcSysJsonPara::TYPE_NETWORK_VVPUSH);
		const IpcSysJsonPara::VVPushSubscripParam_t* pVVPush = NULL;
		GetStructPtrM(pVVPush, IpcSysJsonPara::VVPushSubscripParam_t, IpcSysJsonPara::TYPE_NETWORK_VVPUSH);
		pVVPUSHSet->StructSize = structSize;
		pVVPUSHSet->intellect  = pVVPush->intellect;
		for(RS_U8 i = 0; i < 8; i++)
		{
			pVVPUSHSet->ioAlarm[i]     = pVVPush->ioAlarm[i];
			pVVPUSHSet->motionAlarm[i] = pVVPush->motionAlarm[i];
			pVVPUSHSet->pirAlarm[i]    = pVVPush->pirAlarm[i];
		}
		DEBUG("<PushParamAdapter> ---GET pVVPUSHSet->intellect = %d\n",pVVPUSHSet->intellect);
	}
	else
	{
		if(size < structSize)
		{
			RSNet_Push_Subscrip tmpVVPushSet;
			PushParamAdapter(&tmpVVPushSet, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pVVPUSHSet+size, structSize-size, (RS_S8*)&tmpVVPushSet+size, structSize-size);
		}
		IpcSysJsonPara::VVPushSubscripParam_t VVPushParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_VVPUSH, VVPushParam);
		VVPushParam.intellect = pVVPUSHSet->intellect;
		for(RS_U8 i = 0; i < 8; i++)
		{
			VVPushParam.ioAlarm[i]     = pVVPUSHSet->ioAlarm[i];
			VVPushParam.motionAlarm[i] = pVVPUSHSet->motionAlarm[i];
			VVPushParam.pirAlarm[i]    = pVVPUSHSet->pirAlarm[i];
		}
		DEBUG("<PushParamAdapter> ---SET pVVPUSHSet->intellect = %d\n",pVVPUSHSet->intellect);
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_VVPUSH, VVPushParam, true);

	}
	return 0;
}

#ifdef _SUPPORT_EMAIL_
S32 RsPrivate::NewEmailTest()
{
	DEBUG("OK");
	if(pIpcJParmManage().getFuncSwitch()->EmailEnable)
	{
		return 0;
	}
	else
	{
		return -1;
	}
}

RS_VOID RsPrivate::GetEmailTestContent(const RS_S8** pContent, const RS_S8** pSubject,  const RS_S8** pContentHead)
{
#ifdef _SUPPORT_EMAIL_
	//const IpcSysJsonPara::KeyParam_t* pKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
	const IpcSysJsonPara::KeyParam_t* pKeyParam = NULL;
	GetStructPtrM(pKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
	//const IpcSysJsonPara::NetGeneralParam_t* pNetGeneral = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
	const IpcSysJsonPara::NetGeneralParam_t* pNetGeneral = NULL;
	GetStructPtrM(pNetGeneral, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);

	rs_memset_s(Subject, 64, 0, 64);
	rs_memset_s(Contentheader, 256, 0, 256);

	*pContent = TranslateContest;   

	RS_U8 u8IpAddr [4] = {0};
	if(-1 != GetNetworkState(NULL, NULL, u8IpAddr, NULL, NULL, "eth0"))
	{
		rs_sprintf_s(Contentheader, sizeof(Contentheader), "IP: %d.%d.%d.%d\nMAC address: %02X-%02X-%02X-%02X-%02X-%02X",\
							u8IpAddr[0],u8IpAddr[1],u8IpAddr[2],u8IpAddr[3],\
							(pKeyParam->MacAddr[0] & 0xFF), (pKeyParam->MacAddr[1] & 0xFF), \
							(pKeyParam->MacAddr[2] & 0xFF), (pKeyParam->MacAddr[3] & 0xFF), \
							(pKeyParam->MacAddr[4] & 0xFF), (pKeyParam->MacAddr[5] & 0xFF));
	}
	else
	{
		rs_sprintf_s(Contentheader, sizeof(Contentheader), "IP: %d.%d.%d.%d\nMAC address: %02X-%02X-%02X-%02X-%02X-%02X",\
						pNetGeneral->IPAddr[0], pNetGeneral->IPAddr[1], pNetGeneral->IPAddr[2], pNetGeneral->IPAddr[3],\
						(pKeyParam->MacAddr[0] & 0xFF), (pKeyParam->MacAddr[1] & 0xFF), \
						(pKeyParam->MacAddr[2] & 0xFF), (pKeyParam->MacAddr[3] & 0xFF), \
						(pKeyParam->MacAddr[4] & 0xFF), (pKeyParam->MacAddr[5] & 0xFF));
	}

	rs_sprintf_s(Subject, sizeof(Subject), "%s", pKeyParam->DeviceName);
	*pSubject = Subject;
	*pContentHead = Contentheader;
#endif
}

RS_S32 RsPrivate::EmailParamAdapter(RS_VOID* pEmailSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	return 0;
}

RS_S32 RsPrivate::NewEmailParamAdapter(RS_VOID* pEmailSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pEmailSet)
	{
		return -1;
	}

	RSNet_NewEmailSet_t *pstEmailset = (RSNet_NewEmailSet_t *)pEmailSet;

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::NewEmailParam_t* pstEmail = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewEmailParam_t>(IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
		const IpcSysJsonPara::NewEmailParam_t* pstEmail = NULL;
		GetStructPtrM(pstEmail, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
		
		pstEmailset->EmailSwitch	= pstEmail->EmailSwitch;
		
		pstEmailset->intervaltime = pstEmail->Intervaltime;
		pstEmailset->Port         = pstEmail->Port;
		pstEmailset->SSLSwitch    = pstEmail->SSLSwitch;
		pstEmailset->kgCheck		= pstEmail->kgCheck;
		for(RS_S32 i = 0; i < 3; i++)
		{
			rs_memcpy_s(pstEmailset->RecvEmail[i], sizeof(pstEmail->To[i]), pstEmail->To[i], sizeof(pstEmail->To[i]));
		}
		rs_memcpy_s(pstEmailset->SendEmail,  sizeof(pstEmailset->SendEmail),    pstEmail->From,     sizeof(pstEmail->From));
		rs_memcpy_s(pstEmailset->SendEmailPW, sizeof(pstEmailset->SendEmailPW),   pstEmail->Password, sizeof(pstEmail->Password));
		rs_memcpy_s(pstEmailset->SMTP,        sizeof(pstEmailset->SMTP),   pstEmail->SMTP,     sizeof(pstEmail->SMTP));
		rs_memcpy_s(pstEmailset->usename,	sizeof(pstEmailset->usename),    pstEmail->usename,	 sizeof(pstEmail->usename));
		pstEmailset->StructSize = sizeof(RSNet_NewEmailSet_t);
	}
	else
	{
		if(size < sizeof(RSNet_NewEmailSet_t))
		{
			RSNet_NewEmailSet_t tmpEmailParam;
			//EmailParamAdapter(&tmpEmailParam, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pstEmailset+size, sizeof(RSNet_NewEmailSet_t)-size, (RS_S8*)&tmpEmailParam+size, sizeof(RSNet_NewEmailSet_t)-size);
		}
		
		IpcSysJsonPara::NewEmailParam_t stEmailParam;
		//const IpcSysJsonPara::NetGeneralParam_t* pstGeneralParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
		const IpcSysJsonPara::NetGeneralParam_t* pstGeneralParam = NULL;
		GetStructPtrM(pstGeneralParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
		//const IpcSysJsonPara::RtspParam_t* pstRtspParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RtspParam_t>(IpcSysJsonPara::TYPE_NETWORK_RTSP);
		const IpcSysJsonPara::RtspParam_t* pstRtspParam = NULL;
		GetStructPtrM(pstRtspParam, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);

		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, stEmailParam);
		
		stEmailParam.EmailSwitch	= pstEmailset->EmailSwitch;
		
		stEmailParam.Intervaltime = pstEmailset->intervaltime;
		stEmailParam.Port         = pstEmailset->Port;
		stEmailParam.SSLSwitch    = pstEmailset->SSLSwitch;
		stEmailParam.kgCheck		= pstEmailset->kgCheck;
		for(RS_S32 i = 0; i < 3; i++)
		{
			rs_memcpy_s(stEmailParam.To[i], sizeof(stEmailParam.To[i]), pstEmailset->RecvEmail[i], sizeof(stEmailParam.To[i]));
		}
		rs_memcpy_s(stEmailParam.From, sizeof(stEmailParam.From), pstEmailset->SendEmail, sizeof(stEmailParam.From));
		rs_memcpy_s(stEmailParam.Password, sizeof(stEmailParam.Password), pstEmailset->SendEmailPW, sizeof(stEmailParam.Password));	
		rs_memcpy_s(stEmailParam.SMTP, sizeof(stEmailParam.SMTP), pstEmailset->SMTP, sizeof(stEmailParam.SMTP));
		rs_memcpy_s(stEmailParam.usename, sizeof(stEmailParam.usename), pstEmailset->usename, sizeof(stEmailParam.usename));
		if((stEmailParam.Port == pstGeneralParam->ClientPort) || (stEmailParam.Port == pstGeneralParam->WebPort) ||
			(stEmailParam.Port == pstGeneralParam->MobilePort) || (stEmailParam.Port == pstRtspParam->RtspPort) ||
			 stEmailParam.Port == ONVIF_ALARM_PORT)
		{
			DEBUG("Set Email port repeat with other port! EmailPort=%d\n", stEmailParam.Port);
			return -1;
		}

		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, stEmailParam, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, &stEmailParam, &stEmailParam);
	}
	return 0;
}
#endif

RS_S32 RsPrivate::MotionParamAdapter(RS_VOID* pSoleMotionSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pSoleMotionSet || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}

	RSNet_SoleMotionSet_t *pSoleMotion = (RSNet_SoleMotionSet_t *)pSoleMotionSet;
	RS_U32 structSize = sizeof(RSNet_SoleMotionSet_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::MotionParam_t* pMotionParam	= pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MotionParam_t>(IpcSysJsonPara::TYPE_ALARM_MOTION);
		const IpcSysJsonPara::MotionParam_t* pMotionParam = NULL;
		GetStructPtrM(pMotionParam, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);
		//const IpcSysJsonPara::FloodLightParam_t* pFloodParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::FloodLightParam_t>(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
		const IpcSysJsonPara::FloodLightParam_t* pFloodParam = NULL;
		GetStructPtrM(pFloodParam, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);

		if(pIpcJParmManage().getFuncSwitch()->PirEnable)
		{
			pSoleMotion->Pirflag        = 1;
		}
		else
		{
			pSoleMotion->Pirflag        = 0;
		}

		pSoleMotion->Sensitivity	= pMotionParam[s32ChnNO].Sensitivity;
		pSoleMotion->SensitivityExNight = pMotionParam[s32ChnNO].SensitivityExNight;
		pSoleMotion->ChnSwitch		= pMotionParam[s32ChnNO].MotionSwitch;
		pSoleMotion->SendEmail		= pMotionParam[s32ChnNO].EmailLink;
		pSoleMotion->RecordDelayTime= pMotionParam[s32ChnNO].RecordDelayTime;
		pSoleMotion->Record			= pMotionParam[s32ChnNO].RecordSwitch;
		pSoleMotion->AlarmOut 		= pMotionParam[s32ChnNO].AlarmOutManager;
		pSoleMotion->AlarmOutTime 	= pMotionParam[s32ChnNO].AlarmOutTime;
		pSoleMotion->LightLinkage 	= pMotionParam[s32ChnNO].LightLinkage;
		pSoleMotion->sendToFTP		= pMotionParam[s32ChnNO].FtpUploadSwitch;
		pSoleMotion->CloudNotify		= pMotionParam[s32ChnNO].CloudSwitch;
		pSoleMotion->LoudSpeaker = pFloodParam->SirenSwitch;		

		if(pIpcJParmManage().getFuncSwitch()->MotionHalfBlock)
		{
			MotionHalfTransformation(pSoleMotion->BlockRegion.RegionSetting3531, (RS_U8 *)const_cast<RS_S8 *>(pMotionParam[s32ChnNO].RegionSetting), RS_FALSE);
			pSoleMotion->MbCol		= MOTION_HBLOCK / 2; // Ntsc 60 HZ 44*30
			pSoleMotion->MbRow		= MOTION_VBLOCK / 2;
		}
		else
		{
			rs_memcpy_s(pSoleMotion->BlockRegion.RegionSetting3531, sizeof(pMotionParam[s32ChnNO].RegionSetting), pMotionParam[s32ChnNO].RegionSetting,sizeof(pMotionParam[s32ChnNO].RegionSetting));
			pSoleMotion->MbCol		= MOTION_HBLOCK; // Ntsc 60 HZ 44*30
			pSoleMotion->MbRow		= MOTION_VBLOCK;
		}
		pSoleMotion->ChannelMask	= (1 << s32ChnNO);
		pSoleMotion->StructSize		= structSize;
	}
	else
	{
		IpcSysJsonPara::MotionParam_t MotionParam[MAX_CHN_NUM], MotionParamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, MotionParam);
		rs_memcpy_s(MotionParamBp,sizeof(MotionParam),MotionParam,sizeof(MotionParam));

		IpcSysJsonPara::FloodLightParam_t FloodLightParam, FloodLightParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, FloodLightParam);
		rs_memcpy_s(&FloodLightParamBp, sizeof(IpcSysJsonPara::FloodLightParam_t), &FloodLightParam, sizeof(IpcSysJsonPara::FloodLightParam_t));

		for( RS_S32 i = 0; i < MAX_CHN_NUM; i++ )
		{
			if(CHK_BIT_UNINT(&pSoleMotion->ChannelMask, i) )
			{
				if(size < structSize)
				{
					RSNet_SoleMotionSet_t tmpSoleMotion;
					MotionParamAdapter(&tmpSoleMotion, i ,ParamToNet, 0);
					rs_memcpy_s((RS_S8*)pSoleMotion+size, structSize-size, (RS_S8*)&tmpSoleMotion+size, structSize-size);
				}
				MotionParam[i].Sensitivity		  = pSoleMotion->Sensitivity;
				MotionParam[i].SensitivityExNight = pSoleMotion->SensitivityExNight;
				MotionParam[i].MotionSwitch		  = pSoleMotion->ChnSwitch;
				MotionParam[i].EmailLink		  = pSoleMotion->SendEmail;
				MotionParam[i].AlarmOutTime 	  = pSoleMotion->AlarmOutTime;
				MotionParam[i].RecordDelayTime	  = pSoleMotion->RecordDelayTime;
				MotionParam[i].AlarmOutManager = pSoleMotion->AlarmOut;
				MotionParam[i].RecordSwitch 	  = pSoleMotion->Record;
				MotionParam[i].LightLinkage 	  = pSoleMotion->LightLinkage;
				//MotionParam[i].OnvifSensitivity   = (7-MotionParam[i].Sensitivity)*10;
				MotionParam[i].FtpUploadSwitch		  = pSoleMotion->sendToFTP;
				MotionParam[i].CloudSwitch	  = pSoleMotion->CloudNotify;

				if(pIpcJParmManage().getFuncSwitch()->MotionHalfBlock)
				{
					MotionHalfTransformation(pSoleMotion->BlockRegion.RegionSetting3531, (RS_U8 *)MotionParam[i].RegionSetting, RS_TRUE);
				}
				else
				{
					rs_memcpy_s(MotionParam[i].RegionSetting, sizeof(MotionParam[i].RegionSetting), pSoleMotion->BlockRegion.RegionSetting3531, sizeof(MotionParam[i].RegionSetting));
				}

				
				FloodLightParam.SirenSwitch = pSoleMotion->LoudSpeaker;		
				

				if(i == MAX_CHN_NUM-1)
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, FloodLightParam, false);
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, &FloodLightParamBp, &FloodLightParam);
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, MotionParam, true);
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MOTION, MotionParamBp,MotionParam);
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, MotionParam, false);
				}
				break;
			}
		}
	}
	return 0;
}
RS_S32 RsPrivate::SoundAlarmParamAdapter(RS_VOID* pSoleAudioSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	
	if(!pSoleAudioSet || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}

	RSNet_SoleSoundDetectionParam_t *pSoleAudio = (RSNet_SoleSoundDetectionParam_t *)pSoleAudioSet;
	RS_U32 structSize = sizeof(RSNet_SoleSoundDetectionParam_t);
	
	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::SoundDetectionParam_t* pSoundParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SoundDetectionParam_t>(IpcSysJsonPara::TYPE_SOUND_DETECTION);
		const IpcSysJsonPara::SoundDetectionParam_t* pSoundParam = NULL;
		GetStructPtrM(pSoundParam, IpcSysJsonPara::SoundDetectionParam_t, IpcSysJsonPara::TYPE_SOUND_DETECTION);
		RS_U8 u8SdEventScheduleValue[8][48] = {0};
        pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_EVT_SD, u8SdEventScheduleValue, 0);

		pSoleAudio->AudioAlarmSwitch	= pSoundParam[s32ChnNO].AudioAlarmSwitch;
		pSoleAudio->AudioInputEnable	= pSoundParam[s32ChnNO].AudioInputEnable;
		pSoleAudio->RiseSwitch			= pSoundParam[s32ChnNO].RiseSwitch;
		pSoleAudio->SoundIntensity		= pSoundParam[s32ChnNO].SoundIntensity;
		pSoleAudio->RiseSensitivity		= pSoundParam[s32ChnNO].RiseSensitivity;
		pSoleAudio->DeclineSensitivity	= pSoundParam[s32ChnNO].DeclineSensitivity;
		pSoleAudio->DeclineSwitch		= pSoundParam[s32ChnNO].DeclineSwitch;
		pSoleAudio->EmailLink			= pSoundParam[s32ChnNO].EmailLink;
		pSoleAudio->RecordDelayTime		= pSoundParam[s32ChnNO].RecordDelayTime;
		pSoleAudio->RecordSwitch		= pSoundParam[s32ChnNO].RecordSwitch;
		pSoleAudio->AlarmOut			= pSoundParam[s32ChnNO].AlarmOut;
		pSoleAudio->AlarmOutTime		= pSoundParam[s32ChnNO].AlarmOutTime;
		pSoleAudio->ChannelMask			= (1 << s32ChnNO);
		pSoleAudio->StructSize			= structSize;
		rs_memcpy_s(&pSoleAudio->TimeSchedule, sizeof(u8SdEventScheduleValue), &u8SdEventScheduleValue, sizeof(u8SdEventScheduleValue));
	}
	else
	{
		IpcSysJsonPara::SoundDetectionParam_t SoundParam[MAX_CHN_NUM],SoundParamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SOUND_DETECTION, SoundParam);
		rs_memcpy_s(SoundParamBp,sizeof(SoundParam),SoundParam,sizeof(SoundParam));

		for( RS_S32 i = 0; i < MAX_CHN_NUM; i++ )
		{
			if(CHK_BIT_UNINT(&pSoleAudio->ChannelMask, i) )
			{
				if(size < structSize)
				{
					RSNet_SoleSoundDetectionParam_t tmpSoleSound;
					SoundAlarmParamAdapter(&tmpSoleSound, i ,ParamToNet, 0);
					rs_memcpy_s((RS_S8*)pSoleAudio+size, structSize-size, (RS_S8*)&tmpSoleSound+size, structSize-size);
				}
				
				SoundParam[i].AudioAlarmSwitch	 = pSoleAudio->AudioAlarmSwitch;
				SoundParam[i].AudioInputEnable	 = pSoleAudio->AudioInputEnable;
				SoundParam[i].RiseSwitch		 = pSoleAudio->RiseSwitch;
				SoundParam[i].SoundIntensity	 = pSoleAudio->SoundIntensity;
				SoundParam[i].RiseSensitivity	 = pSoleAudio->RiseSensitivity;
				SoundParam[i].DeclineSensitivity = pSoleAudio->DeclineSensitivity;
				SoundParam[i].DeclineSwitch		 = pSoleAudio->DeclineSwitch;
				SoundParam[i].AlarmOut		  	 = pSoleAudio->AlarmOut;
				SoundParam[i].AlarmOutTime		 = pSoleAudio->AlarmOutTime;
				SoundParam[i].RecordSwitch		 = pSoleAudio->RecordSwitch;
				SoundParam[i].RecordDelayTime	 = pSoleAudio->RecordDelayTime;
				SoundParam[i].EmailLink			 = pSoleAudio->EmailLink;
				SoundParam[i].FtpUploadSwitch	 = pSoleAudio->FtpUploadSwitch;

				RS_U8 u8SdEventScheduleValue[8][48] = {0};
				rs_memcpy_s(&u8SdEventScheduleValue, sizeof(pSoleAudio->TimeSchedule), &pSoleAudio->TimeSchedule, sizeof(pSoleAudio->TimeSchedule));
				pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_EVT_SD, u8SdEventScheduleValue, 0);
				
				break;
			}
		}
		
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SOUND_DETECTION, &SoundParamBp, &SoundParam); 
	}
	
	return 0;
}

RS_S32 RsPrivate::PirParamAdapter(RS_VOID* pSolePirSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");

	if(!pSolePirSet || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}

	RSNet_SolePirMotionSet_t *pSolePir = (RSNet_SolePirMotionSet_t *)pSolePirSet;
	RS_U32 structSize = sizeof(RSNet_SolePirMotionSet_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::MotionPirParam_t* pMotionPirParam	= pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MotionPirParam_t>(IpcSysJsonPara::TYPE_ALARM_PIR_MOTION);
		const IpcSysJsonPara::MotionPirParam_t* pMotionPirParam = NULL;
		GetStructPtrM(pMotionPirParam, IpcSysJsonPara::MotionPirParam_t, IpcSysJsonPara::TYPE_ALARM_PIR_MOTION);
		//const IpcSysJsonPara::FloodLightParam_t* pFloodParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::FloodLightParam_t>(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
		const IpcSysJsonPara::FloodLightParam_t* pFloodParam = NULL;
		GetStructPtrM(pFloodParam, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);

		pSolePir->Sensitivity	= pMotionPirParam[s32ChnNO].Sensitivity;
		pSolePir->ChnSwitch		= pMotionPirParam[s32ChnNO].MotionPirSwitch;
		pSolePir->SendEmail		= pMotionPirParam[s32ChnNO].EmailLink;
		pSolePir->RecordDelayTime= pMotionPirParam[s32ChnNO].RecordDelayTime;
		pSolePir->Record			= pMotionPirParam[s32ChnNO].RecordSwitch;
		pSolePir->AlarmOut 		= pMotionPirParam[s32ChnNO].AlarmOutManager;
		pSolePir->AlarmOutTime 	= pMotionPirParam[s32ChnNO].AlarmOutTime;
		pSolePir->LightLinkage = pMotionPirParam[s32ChnNO].LightLinkage;
		pSolePir->LoudSpeaker = pFloodParam->SirenSwitch;		

		if(pIpcJParmManage().getFuncSwitch()->MotionHalfBlock)
		{
			MotionHalfTransformation(pSolePir->BlockRegion.RegionSetting3531, (RS_U8 *)const_cast<RS_S8 *>(pMotionPirParam[s32ChnNO].RegionSetting), RS_FALSE);
			pSolePir->MbCol 	 = MOTION_HBLOCK / 2; // Ntsc 60 HZ 44*30
			pSolePir->MbRow 	 = MOTION_VBLOCK / 2;
		}
		else
		{
			rs_memcpy_s(pSolePir->BlockRegion.RegionSetting3531,sizeof(pMotionPirParam[s32ChnNO].RegionSetting),pMotionPirParam[s32ChnNO].RegionSetting,sizeof(pMotionPirParam[s32ChnNO].RegionSetting));
			pSolePir->MbCol 	 = MOTION_HBLOCK; // Ntsc 60 HZ 44*30
			pSolePir->MbRow 	 = MOTION_VBLOCK;
		}

		pSolePir->ChannelMask	= (1 << s32ChnNO);
		pSolePir->StructSize		= structSize;
	}
	else
	{
		IpcSysJsonPara::MotionPirParam_t MotionPirParam[MAX_CHN_NUM], MotionPirParamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, MotionPirParam);
		rs_memcpy_s(MotionPirParamBp, sizeof(MotionPirParam), MotionPirParam, sizeof(MotionPirParam));

		IpcSysJsonPara::FloodLightParam_t FloodLightParam, FloodLightParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, FloodLightParam);
		rs_memcpy_s(&FloodLightParamBp, sizeof(IpcSysJsonPara::FloodLightParam_t), &FloodLightParam, sizeof(IpcSysJsonPara::FloodLightParam_t));

		for( RS_S32 i = 0; i < MAX_CHN_NUM; i++ )
		{
			if(CHK_BIT_UNINT(&pSolePir->ChannelMask, i) )
			{
				if(size < structSize)
				{
					RSNet_SolePirMotionSet_t tmpSolePir;
					PirParamAdapter(&tmpSolePir, i ,ParamToNet, 0);
					rs_memcpy_s((RS_S8*)pSolePir+size, structSize-size, (RS_S8*)&tmpSolePir+size, structSize-size);
				}

				MotionPirParam[i].Sensitivity		  = pSolePir->Sensitivity;
				MotionPirParam[i].MotionPirSwitch		  = pSolePir->ChnSwitch;
				MotionPirParam[i].EmailLink		  = pSolePir->SendEmail;
				MotionPirParam[i].AlarmOutTime 	  = pSolePir->AlarmOutTime;
				MotionPirParam[i].RecordDelayTime	  = pSolePir->RecordDelayTime;
				MotionPirParam[i].AlarmOutManager = pSolePir->AlarmOut;
				MotionPirParam[i].RecordSwitch 	  = pSolePir->Record;
				MotionPirParam[i].LightLinkage = pSolePir->LightLinkage;
				MotionPirParam[i].OnvifSensitivity   = (7-MotionPirParam[i].Sensitivity)*10;
				FloodLightParam.SirenSwitch = pSolePir->LoudSpeaker;		

				if(pIpcJParmManage().getFuncSwitch()->MotionHalfBlock)
				{
					MotionHalfTransformation(pSolePir->BlockRegion.RegionSetting3531, (RS_U8 *)MotionPirParam[i].RegionSetting, RS_TRUE);
				}
				else
				{
					rs_memcpy_s(MotionPirParam[i].RegionSetting, sizeof(MotionPirParam[i].RegionSetting), pSolePir->BlockRegion.RegionSetting3531, sizeof(MotionPirParam[i].RegionSetting));
				}

				if(i == MAX_CHN_NUM-1)
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, FloodLightParam, false);
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, &FloodLightParamBp, &FloodLightParam);
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, MotionPirParam, true);
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, MotionPirParam, false);
				}
				break;
			}
		}
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, MotionPirParamBp, MotionPirParam); 
	}
	return 0;
}

RS_S32 RsPrivate::RequestIDR(int chnID, BYTE enStreamType)
{
	return 0;
}

RS_S32 RsPrivate::AbnormalParamAdapter(RS_VOID* pSoleAbnormalSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("--------------");
	if(!pSoleAbnormalSet || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}

	if(bDirection == ParamToNet)
	{

	}
	else
	{

	}

	return 0;
}

RS_S32 RsPrivate::IOAlarmParamAdapter(RS_VOID* pSoleIOSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("IOAlarmParamAdapter OK");
	if(!pSoleIOSet || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}
	RSNet_SoleIOAlarmSet_t *pSoleIOAlarm = (RSNet_SoleIOAlarmSet_t *)pSoleIOSet;
	RS_U32 structSize = sizeof(RSNet_SoleIOAlarmSet_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::IOParam_t* pIOParam 	= pIpcJParmManage().GetStructPtr<IpcSysJsonPara::IOParam_t>(IpcSysJsonPara::TYPE_ALARM_IO);
		const IpcSysJsonPara::IOParam_t* pIOParam = NULL;
		GetStructPtrM(pIOParam, IpcSysJsonPara::IOParam_t, IpcSysJsonPara::TYPE_ALARM_IO);
		pSoleIOAlarm->IoAlarmSet 	     = pIOParam[s32ChnNO].IoAlarmSet;
		pSoleIOAlarm->AlarmOut  	     = pIOParam[s32ChnNO].AlarmOutManager;
		pSoleIOAlarm->AlarmOutTime 	     = pIOParam[s32ChnNO].AlarmOutTime;
		pSoleIOAlarm->RecordDelayTime    = pIOParam[s32ChnNO].RecordDelayTime;
		pSoleIOAlarm->SendEmail 	     = pIOParam[s32ChnNO].EmailLink;
		pSoleIOAlarm->Record 		     = pIOParam[s32ChnNO].RecordSwitch;
		pSoleIOAlarm->FtpPicLink            = pIOParam[s32ChnNO].FtpUploadSwitch;
		pSoleIOAlarm->ChannelMask 	     = (1 << s32ChnNO);
		pSoleIOAlarm->StructSize	     = structSize;
		pSoleIOAlarm->sendToFTP			 = pIOParam[s32ChnNO].FtpUploadSwitch;
		pSoleIOAlarm->UrmetCloudNotify = pIOParam[s32ChnNO].CloudSwitch;
	}
	else
	{
		IpcSysJsonPara::IOParam_t IOParam[MAX_ALARMIO_GROUPNUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_IO, IOParam);
		for( RS_S32 i = 0; i < MAX_ALARMIO_GROUPNUM; i++ )
		{
			if(CHK_BIT_UNINT(&pSoleIOAlarm->ChannelMask, i) )
			{
				if(size < structSize)
				{
					RSNet_SoleIOAlarmSet_t tmpSoleIOAlarm;
					IOAlarmParamAdapter(&tmpSoleIOAlarm, i ,ParamToNet, 0);
					rs_memcpy_s((RS_S8*)pSoleIOAlarm+size, structSize-size, (RS_S8*)&tmpSoleIOAlarm+size, structSize-size);
				}
				IOParam[i].IoAlarmSet		= pSoleIOAlarm->IoAlarmSet;
				IOParam[i].AlarmOutTime 	= pSoleIOAlarm->AlarmOutTime;
				IOParam[i].RecordDelayTime	= pSoleIOAlarm->RecordDelayTime;
				IOParam[i].EmailLink		= pSoleIOAlarm->SendEmail;
				IOParam[i].AlarmOutManager = pSoleIOAlarm->AlarmOut;
				IOParam[i].RecordSwitch 	= pSoleIOAlarm->Record;
				IOParam[i].FtpUploadSwitch  = pSoleIOAlarm->FtpPicLink;
				IOParam[i].FtpUploadSwitch		= pSoleIOAlarm->sendToFTP;
				IOParam[i].CloudSwitch		= pSoleIOAlarm->UrmetCloudNotify;
				if(i == MAX_ALARMIO_GROUPNUM-1)
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_IO, IOParam, true);
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_IO, IOParam, false);
				}
				break;
			}
		}
	}

	return 0;
}

RS_S32 RsPrivate::ModifyAlarmOutScParamAdapter(VOID *pSoleAlarmOutScheduleset, S32 s32ChnNO, BOOL bDirection, U32 u32Parsesize)
{
	DEBUG("OK");
	#if 0 //hdp
	if(!pSoleAlarmOutScheduleset)
	{
		return -1;
	}

	RSNetNew_SoleAlarmOutScheduleset_t *pstAlarmSchedule = (RSNetNew_SoleAlarmOutScheduleset_t *)pSoleAlarmOutScheduleset;
	RS_U32 structSize = sizeof(RSNetNew_SoleAlarmOutScheduleset_t);
	if(bDirection == ParamToNet)
	{
		const IpcSysJsonPara::ScheduleParam_t *pScheduleParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::ScheduleParam_t>(IpcSysJsonPara::TYPE_SCHEDULE);

		for(RS_S32 i = 0;i < 7;i++)
		{
			for(RS_S32 k = 0;k < 48;k++)
			{
				pstAlarmSchedule->AlarmOutScHalfHour[i][k] = CHK_BIT_UNINT(&pScheduleParam->Schedule[s32ChnNO][i][k], 18) ? 1 : 0;
			}
		}
		pstAlarmSchedule->ChannelMask = (1 << s32ChnNO);
		pstAlarmSchedule->StructSize = structSize;
	}
	else
	{
		IpcSysJsonPara::ScheduleParam_t scheduleParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SCHEDULE, scheduleParam);

		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(CHK_BIT_UNINT(&pstAlarmSchedule->ChannelMask, i))
			{
				if(u32Parsesize < structSize)
				{
					RSNetNew_SoleAlarmOutScheduleset_t tmpSoleSchedule;
					ModifyAlarmOutScParamAdapter(&tmpSoleSchedule,i,ParamToNet,0);
					rs_memcpy_s((RS_S8*)pstAlarmSchedule+u32Parsesize, structSize-u32Parsesize, (RS_S8*)&tmpSoleSchedule+u32Parsesize, structSize-u32Parsesize);
				}
				for(RS_S32 k = 0; k < 7; k++)// 0-sunday 1-monday ... 6-saturday
				{
					for(RS_S32 j = 0; j < 48; j++)
					{
						if(pstAlarmSchedule->AlarmOutScHalfHour[k][j])
						{
							SET_BIT_UNINT(&scheduleParam.Schedule[i][k][j], 18);
						}
						else
						{
							CLR_BIT_UNINT(&scheduleParam.Schedule[i][k][j], 18);
						}
					}
				}

				if( i == MAX_CHN_NUM - 1)
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SCHEDULE, scheduleParam, true);
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SCHEDULE, scheduleParam, false);
				}
				break;
			}
		}
	}
	#endif
	return 0;
}

RS_S32 RsPrivate::RecordParamAdapter(RS_VOID* pRecordSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pRecordSet)
	{
		return -1;
	}
	RSNet_RecordSet_t *pRecordset = (RSNet_RecordSet_t *)pRecordSet;
	RS_U32 structSize = sizeof(RSNet_RecordSet_t);
	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::RecGeneralParam_t *pRecGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RecGeneralParam_t>(IpcSysJsonPara::TYPE_RECORD_GENERAL);
		const IpcSysJsonPara::RecGeneralParam_t* pRecGenParam = NULL;
		GetStructPtrM(pRecGenParam, IpcSysJsonPara::RecGeneralParam_t, IpcSysJsonPara::TYPE_RECORD_GENERAL);
		pRecordset->PreRecordTime = pRecGenParam[0].PreRecSwitch;
		pRecordset->StructSize = structSize;
	}
	else
	{
		IpcSysJsonPara::RecGeneralParam_t RecGenParam[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_GENERAL,RecGenParam);
		if(size < structSize)
		{
			RSNet_RecordSet_t tmpRecord;
			RecordParamAdapter(&tmpRecord, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pRecordset+size, structSize-size, (RS_S8*)&tmpRecord+size, structSize-size);
		}
		RecGenParam[0].PreRecSwitch = pRecordset->PreRecordTime;
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_GENERAL, RecGenParam, true);
	}
	return 0;
}

RS_S32 RsPrivate::RecordParamAdapter(RS_VOID* pSoleRecordSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pSoleRecordSet || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}
	RSNet_SoleRecordSet_t *pSoleRecord = (RSNet_SoleRecordSet_t *)pSoleRecordSet;
	RS_U32 structSize = sizeof(RSNet_SoleRecordSet_t);
	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::RecGeneralParam_t *pRecGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RecGeneralParam_t>(IpcSysJsonPara::TYPE_RECORD_GENERAL);
		const IpcSysJsonPara::RecGeneralParam_t* pRecGenParam = NULL;
		GetStructPtrM(pRecGenParam, IpcSysJsonPara::RecGeneralParam_t, IpcSysJsonPara::TYPE_RECORD_GENERAL);
		pSoleRecord->ChnCloseOrOpen 	= pRecGenParam[s32ChnNO].ChnSwitch;
		pSoleRecord->RecordStreamMode 	= pRecGenParam[s32ChnNO].RecStreamMode;
		pSoleRecord->PreRecSwitch 		= pRecGenParam[0].PreRecSwitch;
		pSoleRecord->OffLineRecSwitch	= pRecGenParam[s32ChnNO].OffLineRecSwitch;
		pSoleRecord->ChannelMask 		= (1 << s32ChnNO);
		pSoleRecord->StructSize 		= structSize;
	}
	else
	{
		IpcSysJsonPara::RecGeneralParam_t RecGenParam[MAX_CHN_NUM], RecGenParamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_GENERAL,RecGenParam);
		rs_memcpy_s(RecGenParamBp, sizeof(RecGenParamBp), RecGenParam, sizeof(RecGenParamBp));

		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(CHK_BIT_UNINT(&pSoleRecord->ChannelMask, i))
			{
				if(size < structSize)
				{
					RSNet_SoleRecordSet_t tmpSoleRecord;
					RecordParamAdapter(&tmpSoleRecord, i, ParamToNet, 0);
					rs_memcpy_s((RS_S8*)pSoleRecord+size, structSize-size, (RS_S8*)&tmpSoleRecord+size, structSize-size);
				}
				RecGenParam[i].ChnSwitch	= pSoleRecord->ChnCloseOrOpen;
				RecGenParam[i].RecStreamMode = pSoleRecord->RecordStreamMode;
				RecGenParam[i].OffLineRecSwitch = pSoleRecord->OffLineRecSwitch;
				if(i == MAX_CHN_NUM-1)
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_GENERAL, RecGenParam, true);
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_GENERAL, RecGenParamBp, RecGenParam);
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_GENERAL, RecGenParam, false);
				}
				break;
			}
		}
	}
	return 0;
}

RS_S32 RsPrivate::IntelligentRecParamAdapter(RS_VOID* pSoleScheduledSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pSoleScheduledSet || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}

	RSNet_SoleIntelliRecSchedule_t *pSoleSchedule = (RSNet_SoleIntelliRecSchedule_t *)pSoleScheduledSet;
	
	RS_U32 structSize = sizeof(RSNet_SoleIntelliRecSchedule_t);

	if(bDirection == ParamToNet)
	{
		RS_U8 u8IntelligentRecordSchedule[8][48] = {0};
		pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_REC_SMART, u8IntelligentRecordSchedule, 0);
		
		for(RS_S32 i = 0; i < 7; i++)
		{
			for(RS_S32 j = 0; j < 48; j++)
			{
				if(u8IntelligentRecordSchedule[i][j])	// intelligent
				{
					SET_BIT(&pSoleSchedule->HalfHour[i][j], 0);
				}
				else
				{
					CLR_BIT(&pSoleSchedule->HalfHour[i][j], 0);
				}
			}
		}

		pSoleSchedule->ChannelMask = (1 << s32ChnNO);
		pSoleSchedule->StructSize = structSize;
	}
	else
	{
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(CHK_BIT_UNINT(&pSoleSchedule->ChannelMask, i))
			{
				if(size < structSize)
				{
					RSNet_SoleScheduleSet_t tmpSoleSchedule;
					IntelligentRecParamAdapter(&tmpSoleSchedule,i,ParamToNet,0);
					rs_memcpy_s((RS_S8*)pSoleSchedule+size, structSize-size, (RS_S8*)&tmpSoleSchedule+size, structSize-size);
				}

				RS_U8 u8IntelligentRecordSchedule[8][48] = {0};
				
				for(RS_S32 k = 0; k < 7; k++)// 0-sunday 1-monday ... 6-saturday
				{
					for(RS_S32 j = 0; j < 48; j++)
					{
						if(CHK_BIT(&pSoleSchedule->HalfHour[k][j], 0))	// intelligent
						{
							u8IntelligentRecordSchedule[k][j] = 1;
						}
						else
						{
							u8IntelligentRecordSchedule[k][j] = 0;
						}
					}
				}

				pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_REC_SMART, u8IntelligentRecordSchedule, 0);
				
				break;
			}
		}
	}
	
	return 0;
}

RS_S32 RsPrivate::ScheduleParamAdapter(RS_VOID* pSoleScheduledSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pSoleScheduledSet || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}

	RSNet_SoleScheduleSet_t *pSoleSchedule = (RSNet_SoleScheduleSet_t *)pSoleScheduledSet;
	RS_U32 structSize = sizeof(RSNet_SoleScheduleSet_t);
	if(bDirection == ParamToNet)
	{
		pSoleSchedule->ChannelMask = (1 << s32ChnNO);

		RS_U8 u8NormalRecordScheduleValue[8][48] = {0};
        pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_REC_NORMAL, u8NormalRecordScheduleValue, 0);
        RS_U8 u8MDRecordScheduleValue[8][48] = {0};
        pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_REC_MOTION, u8MDRecordScheduleValue, 0);
        RS_U8 u8IORecordScheduleValue[8][48] = {0};
        pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_REC_IO, u8IORecordScheduleValue, 0);
        RS_U8 u8SDRecordScheduleValue[8][48] = {0};
        pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_REC_SD, u8SDRecordScheduleValue, 0);
        RS_U8 u8PIRRecordScheduleValue[8][48] = {0};
        pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_REC_PIR, u8PIRRecordScheduleValue, 0);
        
		for(RS_S32 i = 0; i < 7; i++)
		{
			for(RS_S32 j = 0; j < 48; j++)
			{
				for(RS_S32 chkbit = 0; chkbit < 8; chkbit++)
				{
					switch(chkbit)
					{
						case 0:	//normal record
						{
							if(u8NormalRecordScheduleValue[i][j])
							{
								SET_BIT(&pSoleSchedule->HalfHour[i][j], chkbit);
							}
							else
							{
								CLR_BIT(&pSoleSchedule->HalfHour[i][j], chkbit);
							}
							break;
						}
						case 1:	//motion alarm record
						{
							if(u8MDRecordScheduleValue[i][j])
							{
								SET_BIT(&pSoleSchedule->HalfHour[i][j], chkbit);
							}
							else
							{
								CLR_BIT(&pSoleSchedule->HalfHour[i][j], chkbit);
							}
							break;
						}
						case 2:	//io alarm record
						{
							if(u8IORecordScheduleValue[i][j])
							{
								SET_BIT(&pSoleSchedule->HalfHour[i][j], chkbit);
							}
							else
							{
								CLR_BIT(&pSoleSchedule->HalfHour[i][j], chkbit);
							}
							break;
						}
						case 6:	//sound alarm record
						{
							if(u8SDRecordScheduleValue[i][j])
							{
								SET_BIT(&pSoleSchedule->HalfHourExt[i][j], chkbit);
							}
							else
							{
								CLR_BIT(&pSoleSchedule->HalfHourExt[i][j], chkbit);
							}
							break;
						}
						case 7:	//pir alarm record
						{
							if(u8PIRRecordScheduleValue[i][j])
							{
								SET_BIT(&pSoleSchedule->HalfHour[i][j], chkbit);
							}
							else
							{
								CLR_BIT(&pSoleSchedule->HalfHour[i][j], chkbit);
							}
							break;
						}
						default:
							break;
					}
				}
			}
		}
		
		pSoleSchedule->ChannelMask = (1 << s32ChnNO);
		pSoleSchedule->StructSize = structSize;
	}
	else
	{
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(CHK_BIT_UNINT(&pSoleSchedule->ChannelMask, i))
			{
				if(size < structSize)
				{
					RSNet_SoleScheduleSet_t tmpSoleSchedule;
					ScheduleParamAdapter(&tmpSoleSchedule,i,ParamToNet,0);
					rs_memcpy_s((RS_S8*)pSoleSchedule+size, structSize-size, (RS_S8*)&tmpSoleSchedule+size, structSize-size);
				}

				RS_U8 u8NormalRecordScheduleValue[8][48] = {0};
				RS_U8 u8MDRecordScheduleValue[8][48] = {0};
				RS_U8 u8IORecordScheduleValue[8][48] = {0};
				RS_U8 u8SDRecordScheduleValue[8][48] = {0};
				RS_U8 u8PIRRecordScheduleValue[8][48] = {0};
				 
				for(RS_S32 k = 0; k < 7; k++)// 0-sunday 1-monday ... 6-saturday
				{
					for(RS_S32 j = 0; j < 48; j++)
					{
						for(RS_S32 chkbit = 0; chkbit < 8; chkbit++)
						{
							switch(chkbit)
							{
								case 0:	//normal record
								{
									u8NormalRecordScheduleValue[k][j] = (CHK_BIT(&pSoleSchedule->HalfHour[k][j], chkbit)) ? 1 : 0;
									break;
								}
								case 1:	//motion alarm record
								{
									u8MDRecordScheduleValue[k][j] = (CHK_BIT(&pSoleSchedule->HalfHour[k][j], chkbit)) ? 1 : 0;
									break;
								}
								case 2:	//io alarm record
								{
									u8IORecordScheduleValue[k][j] = (CHK_BIT(&pSoleSchedule->HalfHour[k][j], chkbit)) ? 1 : 0;
									break;
								}
								case 6:	//sound alarm record
								{
									u8SDRecordScheduleValue[k][j] = (CHK_BIT(&pSoleSchedule->HalfHourExt[k][j], chkbit)) ? 1 : 0;
									break;
								}
								case 7:	//pir alarm record
								{
									u8PIRRecordScheduleValue[k][j] = (CHK_BIT(&pSoleSchedule->HalfHour[k][j], chkbit)) ? 1 : 0;
									break;
								}
								default:
									break;
							}
						}
					}
				}

				pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_REC_NORMAL, u8NormalRecordScheduleValue, 0);
				pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_REC_MOTION, u8MDRecordScheduleValue, 0);
				pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_REC_IO, u8IORecordScheduleValue, 0);
				pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_REC_SD, u8SDRecordScheduleValue, 0);
				pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_REC_PIR, u8PIRRecordScheduleValue, 0, true);
				
				break;
			}
		}
	}
	return 0;
}


#ifdef _SUPPORT_EMAIL_
RS_VOID GetEmailScheduleStruct(RS_U32 Schedule[8][48], RS_U32 ScheduleExt[8][48])
{

	std::map<int, int> JstMap;
	JstMap[IpcSysJsonPara::JST_ELM_NORMAL]	 = 0;
	JstMap[IpcSysJsonPara::JST_ELM_MOTION]	 = 1;
	JstMap[IpcSysJsonPara::JST_ELM_IO]		 = 2;
	JstMap[IpcSysJsonPara::JST_ELM_PIR]		 = 3;
	JstMap[IpcSysJsonPara::JST_ELM_SMART]	 = 4;
	JstMap[IpcSysJsonPara::JST_ELM_VT]		 = 5;
	JstMap[IpcSysJsonPara::JST_ELM_PID]		 = 6;
	JstMap[IpcSysJsonPara::JST_ELM_LCD]		 = 7;

	std::map<int, int>::iterator it;
	for (it = JstMap.begin(); it != JstMap.end(); it++)
	{
		RS_U8 u8EmailScheduleValue[8][48] = {0};
		pIpcJParmManage().GetScheduleParameter(it->first, u8EmailScheduleValue, 0);
	
		for(int i = 0; i < 7; i++)
		{
			for(int j = 0; j < 48; j++)
			{
				CLR_BIT_BYTE(&Schedule[i][j], it->second);
				if(u8EmailScheduleValue[i][j])
				{
					SET_BIT_BYTE(&Schedule[i][j], it->second);
				}
			}
		}
	}

	std::map<int, int> JstMapExt;
	JstMap[IpcSysJsonPara::JST_ELM_SOD]	 	= 0;
	JstMap[IpcSysJsonPara::JST_ELM_PD]	 	= 1;
	JstMap[IpcSysJsonPara::JST_ELM_FD]		= 2;
	JstMap[IpcSysJsonPara::JST_ELM_CC]		= 3;
	JstMap[IpcSysJsonPara::JST_ELM_FR]	 	= 4;
	JstMap[IpcSysJsonPara::JST_ELM_FATT]	= 5;
	JstMap[IpcSysJsonPara::JST_ELM_CD]		= 6;
	JstMap[IpcSysJsonPara::JST_ELM_QD]		= 7;
	JstMap[IpcSysJsonPara::JST_ELM_LPD]	 	= 8;
	JstMap[IpcSysJsonPara::JST_ELM_LPR]		= 9;
	JstMap[IpcSysJsonPara::JST_ELM_RSD]		= 10;

	std::map<int, int>::iterator itExt;
	for (itExt = JstMap.begin(); itExt != JstMap.end(); itExt++)
	{
		RS_U8 u8EmailScheduleValue[8][48] = {0};
		pIpcJParmManage().GetScheduleParameter(itExt->first, u8EmailScheduleValue, 0);
	
		for(int i = 0; i < 7; i++)
		{
			for(int j = 0; j < 48; j++)
			{
				CLR_BIT_BYTE(&ScheduleExt[i][j], itExt->second);
				if(u8EmailScheduleValue[i][j])
				{
					SET_BIT_BYTE(&ScheduleExt[i][j], itExt->second);
				}
			}
		}
	}
}

RS_VOID SaveEmailScheduleStruct(RS_U32 Schedule[8][48], RS_U32 ScheduleExt[8][48])
{

	std::map<int, int> JstMap;
	JstMap[IpcSysJsonPara::JST_ELM_NORMAL]	 = 0;
	JstMap[IpcSysJsonPara::JST_ELM_MOTION]	 = 1;
	JstMap[IpcSysJsonPara::JST_ELM_IO]		 = 2;
	JstMap[IpcSysJsonPara::JST_ELM_PIR]		 = 3;
	JstMap[IpcSysJsonPara::JST_ELM_SMART]	 = 4;
	JstMap[IpcSysJsonPara::JST_ELM_VT]		 = 5;
	JstMap[IpcSysJsonPara::JST_ELM_PID]		 = 6;
	JstMap[IpcSysJsonPara::JST_ELM_LCD]		 = 7;

	std::map<int, int>::iterator it;
	for (it = JstMap.begin(); it != JstMap.end(); it++)
	{
		RS_U8 u8EmailScheduleValue[8][48] = {0};

		for(int i = 0; i < 7; i++)
		{
			for(int j = 0; j < 48; j++)
			{
				u8EmailScheduleValue[i][j] = (CHK_BIT_UNINT(&Schedule[i][j], it->second)) ? 1 : 0;
			}
		}

		pIpcJParmManage().SetScheduleParameter(it->first, u8EmailScheduleValue, 0);
	}

	std::map<int, int> JstMapExt;
	JstMap[IpcSysJsonPara::JST_ELM_SOD]	 	= 0;
	JstMap[IpcSysJsonPara::JST_ELM_PD]	 	= 1;
	JstMap[IpcSysJsonPara::JST_ELM_FD]		= 2;
	JstMap[IpcSysJsonPara::JST_ELM_CC]		= 3;
	JstMap[IpcSysJsonPara::JST_ELM_FR]	 	= 4;
	JstMap[IpcSysJsonPara::JST_ELM_FATT]	= 5;
	JstMap[IpcSysJsonPara::JST_ELM_CD]		= 6;
	JstMap[IpcSysJsonPara::JST_ELM_QD]		= 7;
	JstMap[IpcSysJsonPara::JST_ELM_LPD]	 	= 8;
	JstMap[IpcSysJsonPara::JST_ELM_LPR]		= 9;
	JstMap[IpcSysJsonPara::JST_ELM_RSD]		= 10;

	std::map<int, int>::iterator itExt;
	for (itExt = JstMap.begin(); itExt != JstMap.end(); itExt++)
	{
		RS_U8 u8EmailScheduleValue[8][48] = {0};
	
		for(int i = 0; i < 7; i++)
		{
			for(int j = 0; j < 48; j++)
			{
				u8EmailScheduleValue[i][j] = (CHK_BIT_UNINT(&Schedule[i][j], itExt->second)) ? 1 : 0;
			}
		}

		if(itExt->first == JstMap.size())
		{
			pIpcJParmManage().SetScheduleParameter(itExt->first, u8EmailScheduleValue, 0, true);
		}
		else
		{
			pIpcJParmManage().SetScheduleParameter(itExt->first, u8EmailScheduleValue, 0);
		}

	}
}

RS_S32 RsPrivate::EmailScheduleParamAdapter(RS_VOID* pEmailScheduleSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pEmailScheduleSet)
	{
		return -1;
	}
	RSNetNew_EmailScheduleset_t *pEmailSchedule = (RSNetNew_EmailScheduleset_t *)pEmailScheduleSet;
	RS_U32 structSize = sizeof(RSNetNew_EmailScheduleset_t);
	int i,k;
	if(bDirection == ParamToNet)
	{
		RS_U32 Schedule[8][48] = {0};
		RS_U32 ScheduleExt[8][48] = {0};
		GetEmailScheduleStruct(Schedule, ScheduleExt);

		 
		for(i = 0;i < 7;i++)
		{
			for(k = 0;k < 48;k++)
			{
				pEmailSchedule->EventScHalfHour[i][k] = (Schedule[i][k] >> 8) & 0xff;
				/*Schedule[0][i][k] is U32 and pEmailSchedule->EventScHalfHour[i][k] is U8
 
				 */
				// 2016.03.09
				pEmailSchedule->EventScHalfHourExt[i][k] = ScheduleExt[i][k];
			}
		}

		pEmailSchedule->StructSize = structSize;
	}
	else
	{
		if(size < structSize)
		{
			RSNetNew_EmailScheduleset_t tmpEmailSchedule;
			EmailScheduleParamAdapter(&tmpEmailSchedule, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pEmailSchedule+size, structSize-size, (RS_S8*)&tmpEmailSchedule+size, structSize-size);
		}

		RS_U32 Schedule[8][48] = {0};
		RS_U32 ScheduleExt[8][48] = {0};
		GetEmailScheduleStruct(Schedule, ScheduleExt);

		for(i = 0;i < 7;i++)
		{
			for(k = 0;k < 48;k++)
			{
				Schedule[i][k] = (Schedule[i][k] & 0xffff00ff) | (pEmailSchedule->EventScHalfHour[i][k] << 8);
				/*Schedule[0][k][j] is U32 and pEmailSchedule->EventScHalfHour[i][k] is U8
 
				 */
				// 2016.03.09
				ScheduleExt[i][k] = pEmailSchedule->EventScHalfHourExt[i][k];
			}
		}
		SaveEmailScheduleStruct(Schedule, ScheduleExt);

	}
	return 0;
}

#endif

RS_S32 RsPrivate::PtzScheduleParamAdapter(RS_VOID* pPTZScheduleSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("---PtzScheduleParamAdapter---");
	if(!pPTZScheduleSet)
	{
		return -1;
	}
	RSNet_SolePTZScheduleSet_t *pPTZSchedule = (RSNet_SolePTZScheduleSet_t *)pPTZScheduleSet;
	RS_U32 structSize = sizeof(RSNet_SolePTZScheduleSet_t);
	int i,k;
	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::PtzScheduleSet_t* pPtzSchedule = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PtzScheduleSet_t>(IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET);
		const IpcSysJsonPara::PtzScheduleSet_t* pPtzSchedule = NULL;
		GetStructPtrM(pPtzSchedule, IpcSysJsonPara::PtzScheduleSet_t, IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET);

		for(i = 0;i < 7;i++)
		{
			for(k = 0;k < 48;k++)
			{
				//pPTZSchedule->EventScHalfHour[i][k] = pPtzSchedule->EventScHalfHour[i][k]; //hdp
			}
		}
		pPTZSchedule->CruiseSwhich = pPtzSchedule->CruiseSwhich;
		pPTZSchedule->Recovertime  = pPtzSchedule->Recovertime;
		DEBUG("-ParamToNet   Recovertime:%d\n,---",pPTZSchedule->Recovertime);
		DEBUG("ParamToNet  CruiseSwhich:%d  Recovertime:%d,---",pPTZSchedule->CruiseSwhich,pPTZSchedule->Recovertime);
		pPTZSchedule->StructSize   = structSize;
	}
	else
	{
		if(size < structSize)
		{
			RSNet_SolePTZScheduleSet_t tmpPTZSchedule;
			PtzScheduleParamAdapter(&tmpPTZSchedule, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pPTZSchedule+size, structSize-size, (RS_S8*)&tmpPTZSchedule+size, structSize-size);
		}
		IpcSysJsonPara::PtzScheduleSet_t pPtzScheduleParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET, pPtzScheduleParam);
		for(i = 0;i < 7;i++)
		{
			for(k = 0;k < 48;k++)
			{
				//pPtzScheduleParam.EventScHalfHour[i][k] = pPTZSchedule->EventScHalfHour[i][k]; //hdp
			}
		}
		pPtzScheduleParam.CruiseSwhich = pPTZSchedule->CruiseSwhich;
		pPtzScheduleParam.Recovertime  = pPTZSchedule->Recovertime;
		DEBUG("-NetToParam   Recovertime:%d\n,---",pPTZSchedule->Recovertime);
		DEBUG("-NetToParam CruiseSwhich:%d  Recovertime:%d\n,---",pPTZSchedule->CruiseSwhich,pPTZSchedule->Recovertime);
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET, pPtzScheduleParam, true);
	}
	return 0;
}

RS_S32 RsPrivate::ShelterParamAdapter(RS_VOID* pSoleShelterSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pSoleShelterSet || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}	
	
	RSNet_SoleVideoCover_t *pstSoleVideocoverset = (RSNet_SoleVideoCover_t *)pSoleShelterSet;
	//const IpcSysJsonPara::CameraParam_t* pstCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
	const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
	GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

	Size_t tsize{704, 576};
	Size_t stCurSize;
	rs_memcpy_s(&stCurSize, sizeof(Size_t), &tsize, sizeof(Size_t));

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::CoverParam_t (*pstCover)[MAX_COVER_NUM] = (const IpcSysJsonPara::CoverParam_t (*)[MAX_COVER_NUM])pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CoverParam_t>(IpcSysJsonPara::TYPE_LIVE_COVER);
		IpcSysJsonPara::CoverParam_t (*pstCover)[MAX_COVER_NUM] = NULL;
		GetStructPtrArrayM(pstCover, IpcSysJsonPara::CoverParam_t, IpcSysJsonPara::TYPE_LIVE_COVER, MAX_COVER_NUM);
        pstSoleVideocoverset->VideoCoverNum = 0;
		pstSoleVideocoverset->VideoCoverSwitch = pstCover[s32ChnNO][0].CoverEnable;  
		for(RS_S32 i = 0; i < MAX_COVER_NUM; i++)
		{
			pstSoleVideocoverset->VideoCoverArea[i].CoverSwitch = pstCover[s32ChnNO][i].CoverSwitch;
			if(pstCamera->Mirror)
			{
				pstSoleVideocoverset->VideoCoverArea[i].x = tsize.w - pstCover[s32ChnNO][i].Rect.X - pstCover[s32ChnNO][i].Rect.Width;
			}
			else
			{
				pstSoleVideocoverset->VideoCoverArea[i].x = pstCover[s32ChnNO][i].Rect.X;
			}

			if(pstCamera->Flip)
			{
				pstSoleVideocoverset->VideoCoverArea[i].y = tsize.h - pstCover[s32ChnNO][i].Rect.Y - pstCover[s32ChnNO][i].Rect.Height;
			}
			else
			{
				pstSoleVideocoverset->VideoCoverArea[i].y = pstCover[s32ChnNO][i].Rect.Y;
			}

			pstSoleVideocoverset->VideoCoverArea[i].w = pstCover[s32ChnNO][i].Rect.Width;
			pstSoleVideocoverset->VideoCoverArea[i].h = pstCover[s32ChnNO][i].Rect.Height;

			if(pstCamera->Rotate == 1)
			{
				stCurSize.w = tsize.h;
				stCurSize.h = tsize.w;
				RS_S32 tmpX = pstSoleVideocoverset->VideoCoverArea[i].x;
				RS_S32 tmpY = pstSoleVideocoverset->VideoCoverArea[i].y;
				RS_S32 tmpW = pstSoleVideocoverset->VideoCoverArea[i].w;
				RS_S32 tmpH = pstSoleVideocoverset->VideoCoverArea[i].h;
				pstSoleVideocoverset->VideoCoverArea[i].x = ((pstCamera->Mirror && !pstCamera->Flip) || (pstCamera->Flip && !pstCamera->Mirror)) ? tmpY : (tsize.h - tmpH - tmpY);
				pstSoleVideocoverset->VideoCoverArea[i].y = ((pstCamera->Mirror && !pstCamera->Flip) || (pstCamera->Flip && !pstCamera->Mirror)) ? (tsize.w - tmpX - tmpW) : tmpX;
				pstSoleVideocoverset->VideoCoverArea[i].w = tmpH;
				pstSoleVideocoverset->VideoCoverArea[i].h = tmpW;
			}
			else if(pstCamera->Rotate == 2)
			{
				pstSoleVideocoverset->VideoCoverArea[i].x = tsize.w - pstSoleVideocoverset->VideoCoverArea[i].x - pstSoleVideocoverset->VideoCoverArea[i].w;
				pstSoleVideocoverset->VideoCoverArea[i].y = tsize.h - pstSoleVideocoverset->VideoCoverArea[i].y - pstSoleVideocoverset->VideoCoverArea[i].h;
			}
			else if(pstCamera->Rotate == 3)
			{
				stCurSize.w = tsize.h;
				stCurSize.h = tsize.w;
				RS_S32 tmpX = pstSoleVideocoverset->VideoCoverArea[i].x;
				RS_S32 tmpY = pstSoleVideocoverset->VideoCoverArea[i].y;
				RS_S32 tmpW = pstSoleVideocoverset->VideoCoverArea[i].w;
				RS_S32 tmpH = pstSoleVideocoverset->VideoCoverArea[i].h;
				pstSoleVideocoverset->VideoCoverArea[i].x = ((pstCamera->Mirror && !pstCamera->Flip) || (pstCamera->Flip && !pstCamera->Mirror)) ? (tsize.h - tmpH - tmpY) : tmpY;
				pstSoleVideocoverset->VideoCoverArea[i].y = ((pstCamera->Mirror && !pstCamera->Flip) || (pstCamera->Flip && !pstCamera->Mirror)) ? tmpX : (tsize.w - tmpX - tmpW);
				pstSoleVideocoverset->VideoCoverArea[i].w = tmpH;
				pstSoleVideocoverset->VideoCoverArea[i].h = tmpW;
			}

			pstSoleVideocoverset->VideoCoverArea[i].x = pstSoleVideocoverset->VideoCoverArea[i].x * tsize.w / stCurSize.w;
			pstSoleVideocoverset->VideoCoverArea[i].y = pstSoleVideocoverset->VideoCoverArea[i].y * tsize.h / stCurSize.h;
			pstSoleVideocoverset->VideoCoverArea[i].w = pstSoleVideocoverset->VideoCoverArea[i].w * tsize.w / stCurSize.w;
			pstSoleVideocoverset->VideoCoverArea[i].h = pstSoleVideocoverset->VideoCoverArea[i].h * tsize.h / stCurSize.h;
		}

		pstSoleVideocoverset->ChannelMask = (1 << s32ChnNO);
		pstSoleVideocoverset->StructSize = sizeof(RSNet_SoleVideoCover_t);
	}
	else
	{
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(CHK_BIT_UNINT(&pstSoleVideocoverset->ChannelMask, i))
			{
				if(size < sizeof(RSNet_SoleVideoCover_t))
				{
					RSNet_SoleVideoCover_t tmpCoverSet;
					ShelterParamAdapter(&tmpCoverSet, i, ParamToNet, 0);
					rs_memcpy_s((RS_S8*)pstSoleVideocoverset + size, sizeof(RSNet_SoleVideoCover_t) - size, (RS_S8*)&tmpCoverSet + size, sizeof(RSNet_SoleVideoCover_t) - size);
				}

				IpcSysJsonPara::CoverParam_t stCoverParam[MAX_CHN_NUM][MAX_COVER_NUM];
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_COVER, stCoverParam);
				for(RS_S32 c = 0; c < MAX_COVER_NUM; c++)
				{	
					if(pstSoleVideocoverset->VideoCoverArea[c].CoverSwitch && ((pstSoleVideocoverset->VideoCoverArea[c].w == 0)||(pstSoleVideocoverset->VideoCoverArea[c].h == 0)))
					{
						DEBUG("video cover data error!");
						return -1;	
					}
					
					stCoverParam[i][c].CoverEnable = pstSoleVideocoverset->VideoCoverSwitch ? SWITCH_ON : SWITCH_OFF;
					stCoverParam[i][c].CoverSwitch = pstSoleVideocoverset->VideoCoverArea[c].CoverSwitch ? SWITCH_ON : SWITCH_OFF;
					if(pstCamera->Mirror)
					{
						stCoverParam[i][c].Rect.X = tsize.w - pstSoleVideocoverset->VideoCoverArea[c].x - pstSoleVideocoverset->VideoCoverArea[c].w;
					}
					else
					{
						stCoverParam[i][c].Rect.X = pstSoleVideocoverset->VideoCoverArea[c].x;
					}

					if(pstCamera->Flip)
					{
						stCoverParam[i][c].Rect.Y = tsize.h - pstSoleVideocoverset->VideoCoverArea[c].y - pstSoleVideocoverset->VideoCoverArea[c].h;
					}
					else
					{
						stCoverParam[i][c].Rect.Y = pstSoleVideocoverset->VideoCoverArea[c].y;
					}

					stCoverParam[i][c].Rect.Width  = pstSoleVideocoverset->VideoCoverArea[c].w;
					stCoverParam[i][c].Rect.Height = pstSoleVideocoverset->VideoCoverArea[c].h;

					if(pstCamera->Rotate == 1)  
					{
						stCurSize.w = tsize.h;
						stCurSize.h = tsize.w;
						RS_S32 tmpX = stCoverParam[i][c].Rect.X;
						RS_S32 tmpY = stCoverParam[i][c].Rect.Y;
						RS_S32 tmpW = stCoverParam[i][c].Rect.Width;
						RS_S32 tmpH = stCoverParam[i][c].Rect.Height;
						stCoverParam[i][c].Rect.X 	 = tmpY;
						stCoverParam[i][c].Rect.Y 	 = (tsize.w - tmpX - tmpW);
						stCoverParam[i][c].Rect.Width  = tmpH;
						stCoverParam[i][c].Rect.Height = tmpW;
					}
					else if(pstCamera->Rotate == 2) 
					{
						stCoverParam[i][c].Rect.X = tsize.w - stCoverParam[i][c].Rect.X - stCoverParam[i][c].Rect.Width;
						stCoverParam[i][c].Rect.Y = tsize.h - stCoverParam[i][c].Rect.Y - stCoverParam[i][c].Rect.Height;
					}
					else if(pstCamera->Rotate == 3) 
					{
						stCurSize.w = tsize.h;
						stCurSize.h = tsize.w;
						RS_S32 tmpX = stCoverParam[i][c].Rect.X;
						RS_S32 tmpY = stCoverParam[i][c].Rect.Y;
						RS_S32 tmpW = stCoverParam[i][c].Rect.Width;
						RS_S32 tmpH = stCoverParam[i][c].Rect.Height;
						stCoverParam[i][c].Rect.X      = (tsize.h - tmpH - tmpY);
						stCoverParam[i][c].Rect.Y      = tmpX;
						stCoverParam[i][c].Rect.Width  = tmpH;
						stCoverParam[i][c].Rect.Height = tmpW;
					}

					stCoverParam[i][c].Rect.X      = stCoverParam[i][c].Rect.X * tsize.w / stCurSize.w;
					stCoverParam[i][c].Rect.Y      = stCoverParam[i][c].Rect.Y * tsize.h / stCurSize.h;
					stCoverParam[i][c].Rect.Width  = stCoverParam[i][c].Rect.Width * tsize.w / stCurSize.w;
					stCoverParam[i][c].Rect.Height = stCoverParam[i][c].Rect.Height * tsize.h / stCurSize.h;
				
					DEBUG(" switch:%d  (%d, %d) w=%d, h=%d", stCoverParam[i][c].CoverSwitch,\
						                                        pstSoleVideocoverset->VideoCoverArea[c].x, \
						                                        pstSoleVideocoverset->VideoCoverArea[c].y, \
						                                        pstSoleVideocoverset->VideoCoverArea[c].w, \
						                                        pstSoleVideocoverset->VideoCoverArea[c].h);

					if(pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct == RS_TRUE)
					{
						DomePosRadInfo_T stPosInfo;
						CIntfDomeManage::Instance()->TakeDomePosRadInfo(stPosInfo);
						stCoverParam[i][c].BallPosh = stPosInfo.posRadh;
						stCoverParam[i][c].BallPosv = stPosInfo.posRadv;
						stCoverParam[i][c].BallZoom = stPosInfo.zoomValue;
						stCoverParam[i][c].CurrentRect.X = stCoverParam[i][c].Rect.X;
						stCoverParam[i][c].CurrentRect.Y = stCoverParam[i][c].Rect.Y;
						stCoverParam[i][c].CurrentRect.Height = stCoverParam[i][c].Rect.Height;
						stCoverParam[i][c].CurrentRect.Width  = stCoverParam[i][c].Rect.Width;
						if(stCoverParam[i][c].CoverSwitch)
						{
							CIntfDomeManage::Instance()->PTZ_NOMCU_SavePrivacyZonePara(c, 	stCoverParam[i][c].Rect.X,
																							stCoverParam[i][c].Rect.Y,
																							stCoverParam[i][c].Rect.Width,
																							stCoverParam[i][c].Rect.Height);
						}
						//MainThread::Instance()->TakeCurrentToOriginalByRect(stCoverParam[i][c].Rect, stCoverParam[i][c].Rect);
					}
				}
				if(i == MAX_CHN_NUM-1)
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_COVER, stCoverParam, true);				
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_COVER, stCoverParam, false);				
				}
				break;
			}
		}
	}

 	return 0;
}

RS_S32 RsPrivate::ColorParamAdapter(RS_VOID* pSoleColorSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
#if 0
	if(!pSoleColorSet || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}
	RSNet_SoleColorSet_t *pSoleColor = (RSNet_SoleColorSet_t *)pSoleColorSet;
	RS_U32 structSize = sizeof(RSNet_SoleColorSet_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::ColorParam_t *pColorParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::ColorParam_t>(IpcSysJsonPara::TYPE_RECORD_COLOR);
		const IpcSysJsonPara::ColorParam_t* pColorParam = NULL;
		GetStructPtrM(pColorParam, IpcSysJsonPara::ColorParam_t, IpcSysJsonPara::TYPE_RECORD_COLOR);
		//const IpcSysJsonPara::ColorParam_t *pBlackWhiteColorParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::ColorParam_t>(IpcSysJsonPara::TYPE_BLACKWHITE_COLOR);
		const IpcSysJsonPara::ColorParam_t* pBlackWhiteColorParam = NULL;
		GetStructPtrM(pBlackWhiteColorParam, IpcSysJsonPara::ColorParam_t, IpcSysJsonPara::TYPE_BLACKWHITE_COLOR);

		if(IrCutEngine::Instance()->getCurIRstate(0)== 0 && \
		    pIpcJParmManage().getFuncSwitch()->BlackWhiteColorEnable == RS_TRUE)
		{
			pSoleColor->ChannelMask = (1 << s32ChnNO);
			pSoleColor->Chroma 		= pBlackWhiteColorParam[s32ChnNO].Hue;
			pSoleColor->Brightness 	= pBlackWhiteColorParam[s32ChnNO].Bright;
			pSoleColor->contrast 	= pBlackWhiteColorParam[s32ChnNO].Contrast;
			pSoleColor->saturation 	= pBlackWhiteColorParam[s32ChnNO].Saturation;
			pSoleColor->Sharpness 	= pBlackWhiteColorParam[s32ChnNO].Sharpness;
			pSoleColor->ColorMode 	= 1;
			pSoleColor->StructSize  = structSize;
			pSoleColor->ShowDefault = 1;
		}
		else
		{
			pSoleColor->ChannelMask = (1 << s32ChnNO);
			pSoleColor->Chroma 		= pColorParam[s32ChnNO].Hue;
			pSoleColor->Brightness 	= pColorParam[s32ChnNO].Bright;
			pSoleColor->contrast 	= pColorParam[s32ChnNO].Contrast;
			pSoleColor->saturation 	= pColorParam[s32ChnNO].Saturation;
			pSoleColor->Sharpness 	= pColorParam[s32ChnNO].Sharpness;
			pSoleColor->ColorMode 	= 1;
			pSoleColor->StructSize  = structSize;
			pSoleColor->ShowDefault = 1;
		}
	}
	else
	{
		IpcSysJsonPara::ColorParam_t ColorParam[MAX_CHN_NUM], ColorParamBp[MAX_CHN_NUM];
		IpcSysJsonPara::ColorParam_t BlackWhiteColorParam[MAX_CHN_NUM], BlackWhiteColorParamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParam);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_BLACKWHITE_COLOR, BlackWhiteColorParam);
		rs_memcpy_s(ColorParamBp, sizeof(ColorParamBp), ColorParam, sizeof(ColorParam));
		rs_memcpy_s(BlackWhiteColorParamBp, sizeof(BlackWhiteColorParamBp), BlackWhiteColorParam, sizeof(BlackWhiteColorParam));
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(CHK_BIT_UNINT(&pSoleColor->ChannelMask, i))
			{
				if(size < structSize)
				{
					RSNet_SoleColorSet_t tmpSoleColor;
					ColorParamAdapter(&tmpSoleColor, i, ParamToNet,0);
					rs_memcpy_s((RS_S8*)pSoleColor+size, structSize-size, (RS_S8*)&tmpSoleColor+size, structSize-size);
				}

				if(pSoleColor->DefaultColor)
				{
					if(IrCutEngine::Instance()->getCurIRstate(0) == 0 && \
					    pIpcJParmManage().getFuncSwitch()->BlackWhiteColorEnable == RS_TRUE)
					{
						pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_BLACKWHITE_COLOR);
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_BLACKWHITE_COLOR, BlackWhiteColorParam);
						rs_memcpy_s(BlackWhiteColorParamBp, sizeof(BlackWhiteColorParamBp), BlackWhiteColorParam, sizeof(BlackWhiteColorParam));
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_BLACKWHITE_COLOR, BlackWhiteColorParam, true);
						RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_BLACKWHITE_COLOR, BlackWhiteColorParam, BlackWhiteColorParamBp);
					}
					else
					{
						pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_RECORD_COLOR);
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParam);
						rs_memcpy_s(ColorParamBp, sizeof(ColorParamBp), ColorParam, sizeof(ColorParam));
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParam, true);
						RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParam, ColorParamBp);
					}
				}
				else
				{
					if(IrCutEngine::Instance()->getCurIRstate(0) == 0 && \
					    pIpcJParmManage().getFuncSwitch()->BlackWhiteColorEnable == RS_TRUE)
					{
						BlackWhiteColorParam[i].Hue 		= pSoleColor->Chroma;
						BlackWhiteColorParam[i].Bright 	= pSoleColor->Brightness;
						BlackWhiteColorParam[i].Contrast 	= pSoleColor->contrast;
						BlackWhiteColorParam[i].Saturation= pSoleColor->saturation;
						BlackWhiteColorParam[i].Sharpness = pSoleColor->Sharpness;
						if(i == MAX_CHN_NUM-1)
						{
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_BLACKWHITE_COLOR, BlackWhiteColorParam, true);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_BLACKWHITE_COLOR, BlackWhiteColorParam, BlackWhiteColorParamBp);
						}
						else
						{
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_BLACKWHITE_COLOR, BlackWhiteColorParam, false);
						}
					}
					else
					{
						ColorParam[i].Hue 		= pSoleColor->Chroma;
						ColorParam[i].Bright 	= pSoleColor->Brightness;
						ColorParam[i].Contrast 	= pSoleColor->contrast;
						ColorParam[i].Saturation= pSoleColor->saturation;
						ColorParam[i].Sharpness = pSoleColor->Sharpness;
						if(i == MAX_CHN_NUM-1)
						{
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParam, true);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParam, ColorParamBp);
						}
						else
						{
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParam, false);
						}
					}
					break;
				}
			}
		}
	}
#endif
    return 0;
}

#if defined(_SUPPORT_INT_V3_)

RS_S32 RsPrivate::IntManageParamAdapter(RS_VOID *pSoleIntManage, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 u32ParseSize)
{
	DEBUG(" ---IntManageParamAdapter---");
	if(!pSoleIntManage || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}
	RSNet_SoleIntManage_t *pSoleManage = (RSNet_SoleIntManage_t *)pSoleIntManage;

	RS_U32 structSize = sizeof(RSNet_SoleIntManage_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::IntManageParam_t* pIntManagePara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::IntManageParam_t>(IpcSysJsonPara::TYPE_LIVE_INT_MANAGE);
		const IpcSysJsonPara::IntManageParam_t* pIntManagePara = NULL;
		GetStructPtrM(pIntManagePara, IpcSysJsonPara::IntManageParam_t, IpcSysJsonPara::TYPE_LIVE_INT_MANAGE);
		pSoleManage->StructSize  = structSize;
		pSoleManage->ChannelMask = (1 << s32ChnNO);

		pSoleManage->SceneDisplay     = pIntManagePara->SceneDisplay;
		pSoleManage->FunSwitchDisplay = pIntManagePara->FunSwitchDisplay;
		pSoleManage->RecordDisplay 	  = pIntManagePara->RecordDisplay;
		pSoleManage->EmailDisplay  	  = pIntManagePara->EmailDisplay;
		pSoleManage->AlarmOutDisplay  = pIntManagePara->AlarmOutDisplay;
		pSoleManage->AlramDisplay     = pIntManagePara->AlramDisplay;
		pSoleManage->InCountDisplay   = pIntManagePara->InCountDisplay;
		pSoleManage->OutCountDisplay  = pIntManagePara->OutCountDisplay;
	}
	DEBUG("\033[1;31;40m Intelligent update--> FunSwitch:%d Record:%d Email:%d AlarmOut:%d Alram:%d [In:%d Out:%d]\033[0m\n",
		   pSoleManage->FunSwitchDisplay,pSoleManage->RecordDisplay,pSoleManage->EmailDisplay,
		   pSoleManage->AlarmOutDisplay,pSoleManage->AlramDisplay,pSoleManage->InCountDisplay,pSoleManage->OutCountDisplay);

	return 0;

}
#if 0
RS_S32 RsPrivate::SearchSmartCount(SearchSmartCountReq *pSearchSmartCountReq, SearchSmartCountResp *pSearchSmartCountResp)
{
	#if 0 
	DEBUG(" ---SearchSmartCount---");

	SearchReport_t pSearchDate;

	pSearchDate.starTime.year = pSearchSmartCountReq->starTime.Year-2000;
	pSearchDate.starTime.month = pSearchSmartCountReq->starTime.Month;
	pSearchDate.starTime.day = pSearchSmartCountReq->starTime.Day;

	pSearchDate.starTime.hour = pSearchSmartCountReq->starTime.Hour;
	pSearchDate.starTime.minute = pSearchSmartCountReq->starTime.Minute;
	pSearchDate.starTime.second = pSearchSmartCountReq->starTime.Second;

	pSearchDate.alarmType = pSearchSmartCountReq->alarmType;
	pSearchDate.reportType = pSearchSmartCountReq->reportType;
	pSearchDate.censusType = pSearchSmartCountReq->censusType;

	pSearchSmartCountResp->alarmType = pSearchSmartCountReq->alarmType;
	pSearchSmartCountResp->version = 1;

    IntManager::Instance()->SearchIntAlarmCount(&pSearchDate, pSearchSmartCountResp->report, pSearchSmartCountResp->reportExt);

	DEBUG("search date:[%d %d %d %d] type:%d, format:%d, In/Out type:%d,\n",
		   pSearchSmartCountReq->starTime.Year,pSearchSmartCountReq->starTime.Month,pSearchSmartCountReq->starTime.Day,pSearchSmartCountReq->starTime.Hour,
		   pSearchSmartCountReq->alarmType,pSearchSmartCountReq->reportType,pSearchSmartCountReq->censusType);
	DEBUG("result date:[%d %d %d %d] type:%d, format:%d, In/Out type:%d,\n",
		   pSearchDate.starTime.year,pSearchDate.starTime.month,pSearchDate.starTime.day,pSearchDate.starTime.hour,
		   pSearchDate.alarmType,pSearchDate.reportType,pSearchDate.censusType);
	for (int i = 0; i < 32; i++)
	{
		DEBUG("%d [%d][%d]\n",i,pSearchSmartCountResp->report[i],pSearchSmartCountResp->reportExt[i]);
	}

	#endif
	return 0;
}
#endif
#endif

RS_S32 RsPrivate::DefaultParamAdapter(RS_VOID* pDefaultSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
#if 0
	if(!pDefaultSet)
	{
		return -1;
	}
	
	RSNet_DefaultSet_t *pDefaultset = (RSNet_DefaultSet_t *)pDefaultSet;
	
	if(pIpcJParmManage().getFuncSwitch()->LogEnable)
	{
		IpcLog_t log{};
		log.MainType = LOG_SYSTEM;
		log.SubType = SYS_DEFAULT;
		log.Operation = SYSTEM_DEFAULT;
		Log::Instance()->WriteLog(log);
	}

	RS_S32 ret = 0;
	
	if(bDirection == ParamToNet)
	{
		
	}
	else
	{
		RS_BOOL bRestart = RS_FALSE;
		RS_BOOL bReConfigMedia = RS_FALSE;
		RS_S32 start = 0, end = 0, i = 0;
		std::vector<unsigned int> DefaultScheduleVec;
		DefaultScheduleVec.clear();
		
		if((pDefaultset->NetworkSet_flag == 1) || (pDefaultset->SystemSet_flag))
		{
			bRestart = RS_TRUE;
		}

		 
		
		if(pDefaultset->DisplaySet_flag)
		{
			IpcSysJsonPara::ColorParam_t ColorParam[MAX_CHN_NUM], ColorParamBp[MAX_CHN_NUM];
			IpcSysJsonPara::ColorParam_t BlackWhiteColorParam[MAX_CHN_NUM],BlackWhiteColorParamBp[MAX_CHN_NUM];
			IpcSysJsonPara::CameraParam_t  camera[MAX_CHN_NUM], cameraBp[MAX_CHN_NUM];
			IpcSysJsonPara::CameraParam_t  camera_night[MAX_CHN_NUM], camera_nightBp[MAX_CHN_NUM];
			IpcSysJsonPara::MainStreamParam_t alarmStreamParam[MAX_CHN_NUM], alarmStreamParamBp[MAX_CHN_NUM];
			IpcSysJsonPara::MainStreamParam_t mainStreamParam[MAX_CHN_NUM], mainStreamParamBp[MAX_CHN_NUM];
			IpcSysJsonPara::SubStreamParam_t subStreamParam[MAX_CHN_NUM], subStreamParamBp[MAX_CHN_NUM];
			IpcSysJsonPara::MobileStreamParam_t mobileStreamParam[MAX_CHN_NUM], mobileStreamParamBp[MAX_CHN_NUM];
		#ifdef _SUPPORT_STREAM_FOURTH_
			IpcSysJsonPara::MobileStreamParam_t fourthStreamParam[MAX_CHN_NUM], fourthStreamParamBp[MAX_CHN_NUM];
		#endif

			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParamBp);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_BLACKWHITE_COLOR, BlackWhiteColorParamBp);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, cameraBp);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, camera_nightBp);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, alarmStreamParamBp);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParamBp);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParamBp);
		#ifdef _SUPPORT_STREAM_FOURTH_
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, fourthStreamParamBp);
		#endif

			IpcSysJsonPara::PreviewCtrl_t OldPreviewCtrl, NewPreviewCtrl;
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, OldPreviewCtrl);
			
			start = IpcSysJsonPara::TYPE_LIVE_GENERAL;
			end = IpcSysJsonPara::TYPE_PREVIEW_CTRL;
			
			for(i = start; i <= end; i++)
			{
				pIpcJParmManage().DefaultParameter((IpcSysJsonPara::JsonParamType_E)i);
			}
			
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_RECORD_COLOR);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_BLACKWHITE_COLOR);
			
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParam);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_BLACKWHITE_COLOR, BlackWhiteColorParam);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, camera);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, camera_night);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, alarmStreamParam);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam);
		#ifdef _SUPPORT_STREAM_FOURTH_
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, fourthStreamParam);
		#endif

			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam, false);
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam, false);
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam, false);
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, alarmStreamParam, false);
		#ifdef _SUPPORT_STREAM_FOURTH_
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, fourthStreamParam, false);
		#endif
			if(IrCutEngine::Instance()->getCurIRstate(0) == 0 && \
			    pIpcJParmManage().getFuncSwitch()->BlackWhiteColorEnable == RS_TRUE)
			{
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_BLACKWHITE_COLOR, BlackWhiteColorParam, false);
				
				if((bRestart != RS_TRUE) && (memcmp(BlackWhiteColorParam, BlackWhiteColorParamBp, sizeof(BlackWhiteColorParam))))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_BLACKWHITE_COLOR, BlackWhiteColorParamBp, BlackWhiteColorParam);
				}
			}
			else
			{
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParam, false);
				
				if((bRestart != RS_TRUE) && (memcmp(ColorParam, ColorParamBp, sizeof(ColorParam))))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParamBp, ColorParam);
				}
			}
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, NewPreviewCtrl);
			
			if(bRestart != RS_TRUE)
			{
				if(memcmp(mainStreamParam, mainStreamParamBp, sizeof(mainStreamParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp, mainStreamParam);
				}

				if(memcmp(subStreamParam, subStreamParamBp, sizeof(subStreamParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParamBp, subStreamParam);
				}

				if(memcmp(mobileStreamParam, mobileStreamParamBp, sizeof(mobileStreamParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParamBp, mobileStreamParam);
				}

			#ifdef _SUPPORT_STREAM_FOURTH_
				if(memcmp(fourthStreamParam, fourthStreamParamBp, sizeof(fourthStreamParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_FOURTH, fourthStreamParamBp, fourthStreamParam);
				}
			#endif

				if(memcmp(ColorParam, ColorParamBp, sizeof(ColorParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParamBp, ColorParam);				
				}

				if(memcmp(camera, cameraBp, sizeof(camera)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, cameraBp, camera);
				}

				if(memcmp(camera_night, camera_nightBp, sizeof(camera_night)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, camera_nightBp, camera_night);
				}

				if(pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct == RS_FALSE)
				{
					if(memcmp(&NewPreviewCtrl, &OldPreviewCtrl, sizeof(NewPreviewCtrl)))
					{
						RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PREVIEW_CTRL, &OldPreviewCtrl, &NewPreviewCtrl);
					}
				}

			}
			
		#ifdef _UI_5_0_
			IpcSysJsonPara::PreviewCtrl_t NewPreviewParam, OldPreviewParam;
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, NewPreviewParam);
			rs_memcpy_s(&OldPreviewParam, sizeof(NewPreviewParam), &NewPreviewParam, sizeof(NewPreviewParam));
			
			IpcSysJsonPara::FloodLightParam_t NewFloodParam, OldFloodParam;
			IpcSysJsonPara::MotionParam_t NewMotionParam,OldMotionParam;
			IpcSysJsonPara::MotionPirParam_t NewMotionPirParam,OldMotionPirParam;
			
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, OldFloodParam);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, OldMotionParam);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, OldMotionPirParam);

			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_PIR_MOTION);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
            pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_VoiceAlarm_PARAM);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_MOTION);

			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, NewMotionParam);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, NewMotionPirParam);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, NewFloodParam);

			NewMotionParam.AlarmOutTime			= OldMotionParam.AlarmOutTime;
			NewMotionParam.RecordDelayTime		= OldMotionParam.RecordDelayTime;
			NewMotionParam.AlarmOutManager	= OldMotionParam.AlarmOutManager;
			NewMotionParam.EmailLink			= OldMotionParam.EmailLink;
			NewMotionParam.RecordSwitch			= OldMotionParam.RecordSwitch;
			NewMotionParam.FtpUploadSwitch		= OldMotionParam.FtpUploadSwitch;
			NewMotionParam.CloudSwitch			= OldMotionParam.CloudSwitch;

			NewMotionPirParam.AlarmOutTime			= OldMotionPirParam.AlarmOutTime;
			NewMotionPirParam.RecordDelayTime		= OldMotionPirParam.RecordDelayTime;
			NewMotionPirParam.AlarmOutManager	= OldMotionPirParam.AlarmOutManager;
			NewMotionPirParam.EmailLink				= OldMotionPirParam.EmailLink;
			NewMotionPirParam.RecordSwitch			= OldMotionPirParam.RecordSwitch;
			NewMotionPirParam.FtpUploadSwitch		= OldMotionPirParam.FtpUploadSwitch;
			NewMotionPirParam.CloudSwitch			= OldMotionPirParam.CloudSwitch;

			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, NewMotionParam, false);
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, NewMotionPirParam, false);

			if(memcmp(&NewMotionParam, &OldMotionParam, sizeof(NewMotionParam)))
			{
				RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MOTION, &OldMotionParam, &NewMotionParam);
			}

			if(memcmp(&NewMotionPirParam, &OldMotionPirParam, sizeof(NewMotionPirParam)))
			{
				RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, &OldMotionPirParam, &NewMotionPirParam);
			}
			
			NewPreviewParam.FlashLight = NewFloodParam.FloodLightMode;
			NewPreviewParam.FlashFrequency = NewFloodParam.StrobeFrequency;
			NewPreviewParam.FloodLightValue = 50;
			
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, NewPreviewParam, false);
		
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, NewFloodParam, false);
			
			if(bRestart != RS_TRUE)
			{
				if(memcmp(&NewPreviewParam, &OldPreviewParam, sizeof(NewPreviewParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PREVIEW_CTRL, &OldPreviewParam, &NewPreviewParam);
				}
				
				if(memcmp(&NewFloodParam, &OldFloodParam, sizeof(NewFloodParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, &OldFloodParam, &NewFloodParam);
				}
			}
			
			IpcSysJsonPara::VolumeParam_t volumeParam, volumeParamBp;
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam);
			rs_memcpy_s(&volumeParamBp, sizeof(IpcSysJsonPara::VolumeParam_t), &volumeParam, sizeof(IpcSysJsonPara::VolumeParam_t));
			
			
			volumeParam.SirenVolume = 7;
			
			
			if(0 != memcmp(&volumeParam, &volumeParamBp, sizeof(volumeParam)))
			{
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam, false);
				
				if(bRestart != RS_TRUE)
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_VOLUME, &volumeParamBp, &volumeParam);
				}
			}
		#endif

			
			pIpcJParmManage().GetDefaultScheduleVec(IpcSysJsonPara::TYPE_SCHEDULE_IMAGE, DefaultScheduleVec);
		
			bReConfigMedia = RS_TRUE;
		}
		
		if(pDefaultset->RecordSet_flag)
		{
			start = IpcSysJsonPara::TYPE_RECORD_GENERAL;
			end = IpcSysJsonPara::TYPE_RECORD_CAPTURE;

			for(i = start; i <= end; i++)
			{
				pIpcJParmManage().DefaultParameter((IpcSysJsonPara::JsonParamType_E)i);
			}
			
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_RECORD_CAPTURE);
			
		#ifdef _UI_5_0_
            IpcSysJsonPara::MainStreamParam_t mainStreamParam[MAX_CHN_NUM], mainStreamParamBp[MAX_CHN_NUM];
            IpcSysJsonPara::SubStreamParam_t subStreamParam[MAX_CHN_NUM], subStreamParamBp[MAX_CHN_NUM];
            IpcSysJsonPara::MobileStreamParam_t mobileStreamParam[MAX_CHN_NUM], mobileStreamParamBp[MAX_CHN_NUM];
		#ifdef _SUPPORT_STREAM_FOURTH_
            IpcSysJsonPara::MobileStreamParam_t fourthStreamParam[MAX_CHN_NUM], fourthStreamParamBp[MAX_CHN_NUM];
		#endif
			
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParamBp);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParamBp);
		#ifdef _SUPPORT_STREAM_FOURTH_
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, fourthStreamParamBp);
		#endif
			
            start = IpcSysJsonPara::TYPE_STREAM_MAIN;
            end   = IpcSysJsonPara::TYPE_STREAM_AREA;
            
            for(i = start; i <= end; i++)
            {
                pIpcJParmManage().DefaultParameter((IpcSysJsonPara::JsonParamType_E)i);
            }

            
			if (pDefaultset->DisplaySet_flag)
			{
				pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_LIVE_GENERAL);
			}

		#ifdef _SUPPORT_STREAM_FOURTH_
            pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_STREAM_FOURTH);
		#endif

            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam);
		#ifdef _SUPPORT_STREAM_FOURTH_
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, fourthStreamParam);
		#endif
			
            
            			
            if(bRestart != RS_TRUE)
            {
                if(memcmp(mainStreamParam, mainStreamParamBp, sizeof(mainStreamParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp, mainStreamParam);
				}

				if(memcmp(subStreamParam, subStreamParamBp, sizeof(subStreamParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParamBp, subStreamParam);
				}

				if(memcmp(mobileStreamParam, mobileStreamParamBp, sizeof(mobileStreamParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParamBp, mobileStreamParam);
				}

			#ifdef _SUPPORT_STREAM_FOURTH_
				if(memcmp(fourthStreamParam, fourthStreamParamBp, sizeof(fourthStreamParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_FOURTH, fourthStreamParamBp, fourthStreamParam);
				}
			#endif
            }
		#endif

			
			pIpcJParmManage().GetDefaultScheduleVec(IpcSysJsonPara::TYPE_SCHEDULE_NORMALRECORD, DefaultScheduleVec);
			bReConfigMedia = RS_TRUE;
		}

		if(pDefaultset->Ptz_flag)
		{
			if(pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
			{
				pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_HK_PTZ_INFO);
				pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET);
				pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_PTZ);
				CIntfDomeManage::Instance()->CtrCancelTrackMode();
				DomeRsPrivateInfo_T PtzCtrlInfo = {0};
				CIntfDomeManage::Instance()->CtrPtzMode(DOME_RSPRIVATE_CTRL_CMD_DEFAULT, &PtzCtrlInfo);
			}
		}

		if(pDefaultset->NetworkSet_flag)
		{
			if(pDefaultset->NetworkSet_flag == 1)
			{
				bRestart = RS_TRUE;
				start = IpcSysJsonPara::TYPE_NETWORK_GRNERAL;
			}
			else
			{
				start = IpcSysJsonPara::TYPE_NETWORK_3G;
			}
			
			end = IpcSysJsonPara::TYPE_NETWORK_VVPUSH;
			
			for(i=start;i<end;i++)
			{
				pIpcJParmManage().DefaultParameter((IpcSysJsonPara::JsonParamType_E)i);
			}

			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_SNMP);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_HTTPS);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_STREAM_ALARM);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_MULTICAST);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
			
		#ifdef _UI_5_0_
			IpcSysJsonPara::NewIPFilterParam_t stNewIpfilter, stNewIpfilterBp;
			
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPFILTER_NEW, stNewIpfilter);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_IPFILTER_NEW);
			
    		if(bRestart != RS_TRUE)
    		{
    			if(memcmp(&stNewIpfilter, &stNewIpfilterBp, sizeof(stNewIpfilter)))
    			{
                	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_IPFILTER_NEW, &stNewIpfilterBp, &stNewIpfilter);
				}
    		}
		#else
			IpcSysJsonPara::MainStreamParam_t mainStreamParam[MAX_CHN_NUM], mainStreamParamBp[MAX_CHN_NUM];
			IpcSysJsonPara::SubStreamParam_t subStreamParam[MAX_CHN_NUM], subStreamParamBp[MAX_CHN_NUM];
			IpcSysJsonPara::MobileStreamParam_t mobileStreamParam[MAX_CHN_NUM], mobileStreamParamBp[MAX_CHN_NUM];
			#ifdef _SUPPORT_STREAM_FOURTH_
			IpcSysJsonPara::MobileStreamParam_t fourthStreamParam[MAX_CHN_NUM], fourthStreamParamBp[MAX_CHN_NUM];
			#endif
			
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParamBp);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParamBp);
			#ifdef _SUPPORT_STREAM_FOURTH_
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, fourthStreamParamBp);
			#endif
			
			start = IpcSysJsonPara::TYPE_STREAM_MAIN;
			end   = IpcSysJsonPara::TYPE_STREAM_AREA;
			
			for(i = start; i <= end; i++)
			{
				pIpcJParmManage().DefaultParameter((ParamType_E)i);
			}

			
			if (pDefaultset->DisplaySet_flag)
			{
				pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_LIVE_GENERAL);
			}

			#ifdef _SUPPORT_STREAM_FOURTH_
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_STREAM_FOURTH);
			#endif

			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam);
			#ifdef _SUPPORT_STREAM_FOURTH_
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, fourthStreamParam);
			#endif
			
			
						
			if(bRestart != RS_TRUE)
			{
				if(memcmp(mainStreamParam, mainStreamParamBp, sizeof(mainStreamParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp, mainStreamParam);
				}

				if(memcmp(subStreamParam, subStreamParamBp, sizeof(subStreamParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParamBp, subStreamParam);
				}

				if(memcmp(mobileStreamParam, mobileStreamParamBp, sizeof(mobileStreamParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParamBp, mobileStreamParam);
				}

			#ifdef _SUPPORT_STREAM_FOURTH_
				if(memcmp(fourthStreamParam, fourthStreamParamBp, sizeof(fourthStreamParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_FOURTH, fourthStreamParamBp, fourthStreamParam);
				}
			#endif
			}
		#endif
		
			bReConfigMedia = RS_TRUE;
		}
		
		if(pDefaultset->AlarmSet_flag)
		{
		#ifdef _UI_5_0_
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_IO);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_HEATMAP);

			IpcSysJsonPara::MotionParam_t NewMotionParam,OldMotionParam;
			IpcSysJsonPara::MotionPirParam_t NewMotionPirParam,OldMotionPirParam;

			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, OldMotionParam);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, OldMotionPirParam);

			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_PIR_MOTION);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_MOTION);

			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, NewMotionParam);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, NewMotionPirParam);
			
			OldMotionParam.AlarmOutTime			= NewMotionParam.AlarmOutTime;
			OldMotionParam.RecordDelayTime		= NewMotionParam.RecordDelayTime;
			OldMotionParam.AlarmOutManager	= NewMotionParam.AlarmOutManager;
			OldMotionParam.EmailLink			= NewMotionParam.EmailLink;
			OldMotionParam.RecordSwitch			= NewMotionParam.RecordSwitch;
			OldMotionParam.FtpUploadSwitch		= NewMotionParam.FtpUploadSwitch;
			OldMotionParam.CloudSwitch			= NewMotionParam.CloudSwitch;

			OldMotionPirParam.AlarmOutTime			= NewMotionPirParam.AlarmOutTime;
			OldMotionPirParam.RecordDelayTime		= NewMotionPirParam.RecordDelayTime;
			OldMotionPirParam.AlarmOutManager	= NewMotionPirParam.AlarmOutManager;
			OldMotionPirParam.EmailLink				= NewMotionPirParam.EmailLink;
			OldMotionPirParam.RecordSwitch			= NewMotionPirParam.RecordSwitch;
			OldMotionPirParam.FtpUploadSwitch		= NewMotionPirParam.FtpUploadSwitch;
			OldMotionPirParam.CloudSwitch			= NewMotionPirParam.CloudSwitch;
			
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, OldMotionParam, false);
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, OldMotionPirParam, false);
		#else
			start = IpcSysJsonPara::TYPE_ALARM_IO;
			end = IpcSysJsonPara::TYPE_ALARM_OD;
			
			for(i = start; i <= end; i++)
			{
				pIpcJParmManage().DefaultParameter((ParamType_E)i);
			}
			
			IpcSysJsonPara::PreviewCtrl_t NewPreviewParam, OldPreviewParam;
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, NewPreviewParam);
			rs_memcpy_s(&OldPreviewParam, sizeof(NewPreviewParam), &NewPreviewParam, sizeof(NewPreviewParam));
			
			IpcSysJsonPara::FloodLightParam_t NewFloodParam, OldFloodParam;
			
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, OldFloodParam);
			
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_PIR_MOTION);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_SOUND_DETECTION);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_VoiceAlarm_PARAM);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_PIR_SCHEDULE_SET);
			
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, NewFloodParam);
			
			NewPreviewParam.FlashLight = NewFloodParam.FloodLightMode;
			NewPreviewParam.FlashFrequency = NewFloodParam.StrobeFrequency;
			NewPreviewParam.FloodLightValue = 50;
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, NewPreviewParam, false);
			
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, NewFloodParam, false);
			
			if(bRestart != RS_TRUE)
			{
				if(memcmp(&NewPreviewParam, &OldPreviewParam, sizeof(NewPreviewParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PREVIEW_CTRL, &OldPreviewParam, &NewPreviewParam);
				}

				if(memcmp(&NewFloodParam, &OldFloodParam, sizeof(NewFloodParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, &OldFloodParam, &NewFloodParam);
				}
			}
			
			IpcSysJsonPara::VolumeParam_t volumeParam, volumeParamBp;
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam);
			rs_memcpy_s(&volumeParamBp, sizeof(VolumeParam_t), &volumeParam, sizeof(VolumeParam_t));
			
			
			volumeParam.SirenVolume = 7;
			
			
			if(memcmp(&volumeParam, &volumeParamBp, sizeof(volumeParam)))
			{
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam, false);
				
				if(bRestart != RS_TRUE)
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_VOLUME, &volumeParamBp, &volumeParam);
				}
			}
		#endif

			
			pIpcJParmManage().GetDefaultScheduleVec(IpcSysJsonPara::TYPE_SCHEDULE_EVENT, DefaultScheduleVec);
			bReConfigMedia = RS_TRUE;
		}
		
		if(pDefaultset->DeviceSet_flag)
		{
			start = IpcSysJsonPara::TYPE_STORAGE_DEVICE;
			end = IpcSysJsonPara::TYPE_FISHEYE_SET;
			
			IpcSysJsonPara::FishEyeParam_t FishEyeParam ,OldFishEyeParam;
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FISHEYE_SET, OldFishEyeParam);
			
			for(i = start; i <= end; i++)
			{
				if(i != IpcSysJsonPara::TYPE_PTZ_SETING)
				{
					pIpcJParmManage().DefaultParameter((IpcSysJsonPara::JsonParamType_E)i);
				}
			}
			
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_RECORD_VOLUME);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW);
			
		#ifdef _SUPPORT_NETHDD_
			IpcSysJsonPara::NASDeviceInfo_t stNASDeviceNew, stNASDeviceOld;
			rs_memset_s(&stNASDeviceNew, sizeof(IpcSysJsonPara::NASDeviceInfo_t), 0, sizeof(IpcSysJsonPara::NASDeviceInfo_t));
			rs_memset_s(&stNASDeviceOld, sizeof(IpcSysJsonPara::NASDeviceInfo_t), 0, sizeof(IpcSysJsonPara::NASDeviceInfo_t));
			
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NAS_DEVICE, stNASDeviceOld);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NAS_DEVICE);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NAS_DEVICE, stNASDeviceNew);
		#endif
					
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FISHEYE_SET, FishEyeParam);
			
			if(bRestart != RS_TRUE)
			{
				if(memcmp(&FishEyeParam, &OldFishEyeParam, sizeof(FishEyeParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_FISHEYE_SET, &OldFishEyeParam, &FishEyeParam);
				}
				
			#ifdef _SUPPORT_NETHDD_
				if(memcmp(&stNASDeviceOld, &stNASDeviceNew, sizeof(IpcSysJsonPara::NASDeviceInfo_t)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NAS_DEVICE, &stNASDeviceOld, &stNASDeviceNew);
				}
			#endif
			}
			
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_CUSTOM_RECORD);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_PRESET_INFO_PARAM);
		}
		
		if(pDefaultset->SystemSet_flag)
		{
			start = IpcSysJsonPara::TYPE_SYSTEM_USER;
			end = IpcSysJsonPara::TYPE_SYSTEM_DST;
			
			IpcSysJsonPara::NtpParam_t NtpParam, ntpParambp;
			
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, ntpParambp);
			
			for(i = start; i <= end; i++)
			{
				pIpcJParmManage().DefaultParameter((IpcSysJsonPara::JsonParamType_E)i);
			}
			
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_RECOVERPWD);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_USERLOGININFO);
		
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, NtpParam);
			
			if(bRestart != RS_TRUE)
			{
				if(memcmp(&NtpParam, &ntpParambp, sizeof(NtpParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_NTP, &ntpParambp, &NtpParam);
				}
			}
		}
		
		if(pDefaultset->AdvanceSet_flag)
		{
			start = IpcSysJsonPara::TYPE_SYSTEM_GENERAL;
			end = IpcSysJsonPara::TYPE_SYSTEM_GENERAL;
			
			for(i = start; i <= end; i++)
			{
				pIpcJParmManage().DefaultParameter((IpcSysJsonPara::JsonParamType_E)i);
			}
			
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
			#ifdef _SUPPORT_URMETHTTP_
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_URMETHTTP);
			#endif
			
			bReConfigMedia = RS_TRUE;
		}
		
		if(pDefaultset->IntelligentSet_flag)
		{
			IpcSysJsonPara::PerimeterParam_t     PerimeterParam[MAX_CHN_NUM],     PerimeterParamBp[MAX_CHN_NUM];
			IpcSysJsonPara::PerimeterLineParam_t PerimeterLineParam[MAX_CHN_NUM], PerimeterLineParamBp[MAX_CHN_NUM];
			IpcSysJsonPara::OscParam_t           OscParam[MAX_CHN_NUM],           OscParamBp[MAX_CHN_NUM];
			IpcSysJsonPara::PDFDCCParam_t 		 PdParam[MAX_CHN_NUM],  		  PdParamBp[MAX_CHN_NUM];
			IpcSysJsonPara::PDFDCCParam_t 		 FdParam[MAX_CHN_NUM],  		  FdParamBp[MAX_CHN_NUM];
			IpcSysJsonPara::PDFDCCParam_t 		 CcParam[MAX_CHN_NUM],  		  CcParamBp[MAX_CHN_NUM];
			IpcSysJsonPara::HeatMapParam_t		 HmParam[MAX_CHN_NUM],  		  HmParamBp[MAX_CHN_NUM];

			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, PerimeterLineParamBp);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, PerimeterParamBp);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OSC, OscParamBp);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PD, PdParamBp);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, FdParamBp);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, CcParamBp);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_HEATMAP, HmParamBp);
			
			start = IpcSysJsonPara::TYPE_ALARM_PEA_LINE;
			end   = IpcSysJsonPara::TYPE_ALARM_CC;
			
			for(i = start; i <= end; i++)
			{
				pIpcJParmManage().DefaultParameter((IpcSysJsonPara::JsonParamType_E)i);
			}

			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_HEATMAP);
			
		#ifdef _UI_5_0_
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_SOUND_DETECTION);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_OD);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_HEATMAP);
		#endif
			
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, PerimeterLineParam);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, PerimeterParam);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OSC, OscParam);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PD, PdParam);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, FdParam);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, CcParam);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_HEATMAP, HmParam);

			
			IpcSysJsonPara::CDQDParam_t stCDOldParam = {0}, stCDNewParam = {0};
			IpcSysJsonPara::CDQDParam_t stQDOldParam = {0}, stQDNewParam = {0};
			IpcSysJsonPara::LPDParam_t stLPDOldParam = {0}, stLPDNewParam = {0};
			IpcSysJsonPara::RSDParam_t stRSDOldParam = {0}, stRSDNewParam = {0};
			IpcSysJsonPara::AIFuncSchedParam_t stAIFuncSchedOldParam = {0}, stAIFuncSchedNewParam = {0};
        
        #ifdef _SUPPORT_INT_V3_
            if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
			{
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDAREA, stCDOldParam);
				pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_CROWDAREA);
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDAREA, stCDNewParam);
			}

            if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
			{
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDQUE, stQDOldParam);
				pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_CROWDQUE);
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDQUE, stQDNewParam);
			}

            if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
			{
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_LPD, stLPDOldParam);
				pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_LPD);
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_LPD, stLPDNewParam);
			}
        #endif

			if(pIpcJParmManage().getFuncSwitch()->SupportRSD)
			{
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_RSD, stRSDOldParam);
				pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_ALARM_RSD);
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_RSD, stRSDNewParam);
			}

		#if defined(_SUPPORT_INT_V3_)
			if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
			{
				pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_AIFACEATD);
				pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_AIFACEATT);
			}

			if(pIpcJParmManage().getFuncSwitch()->SupportAIFuncSchedule)
			{
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_AIFUNC_SCHEDULE, stAIFuncSchedOldParam);
				pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_AIFUNC_SCHEDULE);
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_AIFUNC_SCHEDULE, stAIFuncSchedNewParam);
			}
		#endif

			
		#if defined(_SUPPORT_INT_V3_)
			IpcSysJsonPara::OSDParam_t stOsdParam[MAX_CHN_NUM][MAX_OSD_NUM], stOsdParamBp[MAX_CHN_NUM][MAX_OSD_NUM];
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, stOsdParam);
			rs_memcpy_s(stOsdParamBp, sizeof(stOsdParam), stOsdParam, sizeof(stOsdParam));

			if(stOsdParam[0][OSD_CHN_ALARM].OSDSwitch == SWITCH_ON)
			{
				stOsdParam[0][OSD_CHN_ALARM].OSDSwitch = SWITCH_OFF;
				
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, stOsdParam, false);

				if(bRestart != RS_TRUE)
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_LIVE_OSD, &stOsdParamBp, &stOsdParam);
				}
			}
		#endif

			 
			if(bRestart != RS_TRUE)
			{
				if(memcmp(PerimeterLineParam, PerimeterLineParamBp, sizeof(PerimeterLineParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_LINE, PerimeterLineParamBp, PerimeterLineParam);
				}
				
				if(memcmp(PerimeterParam, PerimeterParamBp, sizeof(PerimeterParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, PerimeterParamBp, PerimeterParam);
				}

				if(memcmp(OscParam, OscParamBp, sizeof(OscParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_OSC, OscParamBp, OscParam);
				}
				
				if(memcmp(PdParam, PdParamBp, sizeof(PdParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PD, PdParamBp, PdParam);
				}
				
				if(memcmp(FdParam, FdParamBp, sizeof(FdParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_FD, FdParamBp, FdParam);
				}

				if(memcmp(CcParam, CcParamBp, sizeof(CcParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CC, CcParamBp, CcParam);
				}

				if(memcmp(HmParam, HmParamBp, sizeof(HmParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_HEATMAP, HmParamBp, HmParam);
				}
				
			#if defined(_SUPPORT_INT_V3_) && (defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__))//wy
				if(memcmp(&stCDNewParam, &stCDOldParam, sizeof(stCDNewParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CROWDAREA, &stCDOldParam, &stCDNewParam);
				}

				if(memcmp(&stQDNewParam, &stQDOldParam, sizeof(stQDNewParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CROWDQUE, &stQDOldParam, &stQDNewParam);
				}
				#if defined(__PLATFORM_MTK_SSC339G__)
				if(memcmp(&stLPDNewParam, &stLPDOldParam, sizeof(stLPDNewParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_LPD, &stLPDOldParam, &stLPDNewParam);
				}

				if(memcmp(&stRSDNewParam, &stRSDOldParam, sizeof(stRSDNewParam)))
				{
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_RSD, &stRSDOldParam, &stRSDNewParam);
				}
				#endif
			#endif
			#if defined(_SUPPORT_INT_V3_)
				if(pIpcJParmManage().getFuncSwitch()->SupportAIFuncSchedule)
				{
					if(memcmp(&stAIFuncSchedNewParam, &stAIFuncSchedOldParam, sizeof(stAIFuncSchedNewParam)))
					{
						RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_AIFUNC_SCHEDULE, &stAIFuncSchedOldParam, &stAIFuncSchedNewParam);
					}
				}
			#endif
			}

			
			pIpcJParmManage().GetDefaultScheduleVec(IpcSysJsonPara::TYPE_SCHEDULE_INT, DefaultScheduleVec);
			bReConfigMedia = RS_TRUE;
		}

		if(pDefaultset->NetworkSet_flag  && pDefaultset->SystemSet_flag)
		{
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_IPEYE);
		}

		
		if(!DefaultScheduleVec.empty())
		{
			pIpcJParmManage().DefaultScheduleParameter(DefaultScheduleVec, 0);
		}
		
		if(bRestart)
		{
			m_pMainThread->m_bBlockedRestart = RS_TRUE;
			SAVE_JSON_PARAME(pIpcJParmManage(), SAVE_PARAM_ALL, MainThread::blocked_restart_callback);
			while(m_pMainThread->m_bBlockedRestart)
			{
				usleep(100);
			}
			
			SET_BIT_UNINT(&ret, 3);
			
			ALARM_INFO_S stAlarmInfo;
			rs_memset_s(&stAlarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
			stAlarmInfo.AlarmType = DEVSTATUS_REPORT_E;
			stAlarmInfo.GeneralAlarm.s32Status = 2;
			newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
		}
		else
		{
            if(pDefaultset->NetworkSet_flag > 1)
            {
                IpcSysJsonPara::NetGeneralParam_t stNetGenParam, stNetGenParamBp;
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, stNetGenParam);
                rs_memcpy_s(&stNetGenParamBp, sizeof(IpcSysJsonPara::NetGeneralParam_t), &stNetGenParam, sizeof(IpcSysJsonPara::NetGeneralParam_t));

			#if defined(_UI_5_0_)
                if(CHK_BIT_UNINT(&stNetGenParam.NetworkMode, WIFI))
                {
                    CLR_BIT_UNINT(&stNetGenParam.NetworkMode, WIFI);
                }
            #else
                if(stNetGenParam.NetworkMode == WIFI)
                {
                    stNetGenParam.NetworkMode = STATIC;
                }
            #endif
            	
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, stNetGenParam, false);
                m_pMainThread->DelaySetNetParamter(&stNetGenParamBp, &stNetGenParam);

                if(memcmp(&stNetGenParam, &stNetGenParamBp, sizeof(stNetGenParam)))
                {
                	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_GRNERAL, &stNetGenParamBp, &stNetGenParam);
				}
            }
			
			SAVE_JSON_PARAME(pIpcJParmManage(), SAVE_PARAM_ALL, NULL);
			if(bReConfigMedia == RS_TRUE)
			{
			}
		}
	}
#endif

	return 0;
}

RS_S32 RsPrivate::GeneralParamAdapter(RS_VOID* pGeneralSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pGeneralSet)
	{
		return -1;
	}
	RSNet_GeneralInfoSet_t *pstGeneralInfo = (RSNet_GeneralInfoSet_t *)pGeneralSet;

	DateTime_t dateTime;

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::SysGeneralParam_t *pstSysGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SysGeneralParam_t>(IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
		const IpcSysJsonPara::SysGeneralParam_t* pstSysGenParam = NULL;
		GetStructPtrM(pstSysGenParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
		//const IpcSysJsonPara::DstParam_t *pstDstParam 	= pIpcJParmManage().GetStructPtr<IpcSysJsonPara::DstParam_t>(IpcSysJsonPara::TYPE_SYSTEM_DST);
		const IpcSysJsonPara::DstParam_t* pstDstParam = NULL;
		GetStructPtrM(pstDstParam, IpcSysJsonPara::DstParam_t, IpcSysJsonPara::TYPE_SYSTEM_DST);
		//const IpcSysJsonPara::NtpParam_t *pstNtpParam 	= pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NtpParam_t>(IpcSysJsonPara::TYPE_SYSTEM_NTP);
		const IpcSysJsonPara::NtpParam_t* pstNtpParam = NULL;
		GetStructPtrM(pstNtpParam, IpcSysJsonPara::NtpParam_t, IpcSysJsonPara::TYPE_SYSTEM_NTP);
		pstGeneralInfo->LanguageMask 	= pstSysGenParam->LangUseFlag;
		pstGeneralInfo->Language		= pstSysGenParam->CurrentLang;
		pstGeneralInfo->VideoFormat	= TS_NTSC;

		pstGeneralInfo->DateMode		= pstSysGenParam->DateMode; 
		pstGeneralInfo->TimeMode		= pstSysGenParam->TimeMode;

		pstGeneralInfo->DstSet.DateMode = pstSysGenParam->DateMode; 
		pstGeneralInfo->DstSet.TimeMode = pstSysGenParam->TimeMode;

		 
		sleep(1);
		dateTime = SysTimeManage::GetSysTime();
        dateTime.year -= 2000;
		rs_memcpy_s(&pstGeneralInfo->DstSet.time, sizeof(pstGeneralInfo->DstSet.time), &dateTime, sizeof(pstGeneralInfo->DstSet.time));
		pstGeneralInfo->DstSet.DateMode 	= pstSysGenParam->DateMode;
		pstGeneralInfo->DstSet.TimeMode 	= pstSysGenParam->TimeMode;
		pstGeneralInfo->DstSet.Dst 		= pstDstParam->DstSwitch;
		pstGeneralInfo->DstSet.Offset 	= pstDstParam->OffSet;
		pstGeneralInfo->DstSet.DstMode 	= pstDstParam->DstMode;
		pstGeneralInfo->DstSet.StartMonth = pstDstParam->StartMonth;
		pstGeneralInfo->DstSet.StartWeek 	= pstDstParam->StartWeek;
		pstGeneralInfo->DstSet.StartWeekDay = pstDstParam->StartWeekDay;
		pstGeneralInfo->DstSet.EndMonth 	= pstDstParam->EndMonth;
		pstGeneralInfo->DstSet.EndWeek 	= pstDstParam->EndWeek;
		pstGeneralInfo->DstSet.EndWeekDay = pstDstParam->EndWeekDay;
		pstGeneralInfo->DstSet.StartSecond= pstDstParam->StartSecond;
		pstGeneralInfo->DstSet.EndSecond 	= pstDstParam->EndSecond;
		rs_memcpy_s(pstGeneralInfo->DstSet.StartDate, sizeof(pstGeneralInfo->DstSet.StartDate), pstDstParam->StartDate, sizeof(pstDstParam->StartDate));
		rs_memcpy_s(pstGeneralInfo->DstSet.StartHour, sizeof(pstGeneralInfo->DstSet.StartHour), pstDstParam->StartHour, sizeof(pstDstParam->StartHour));
		rs_memcpy_s(pstGeneralInfo->DstSet.EndDate, sizeof(pstGeneralInfo->DstSet.EndDate), pstDstParam->EndDate, sizeof(pstDstParam->EndDate));
		rs_memcpy_s(pstGeneralInfo->DstSet.EndHour, sizeof(pstGeneralInfo->DstSet.EndHour), pstDstParam->EndHour, sizeof(pstDstParam->EndHour));
		pstGeneralInfo->DstSet.StructSize = sizeof(RSNet_DSTSet_t);

		 
		pstGeneralInfo->NtpSet.UseNtp 	= pstNtpParam->NtpSwitch;
		pstGeneralInfo->NtpSet.TimeZone 	= pstNtpParam->TimeZone;
		#ifdef NEW_IE    
		pstGeneralInfo->NtpSet.NtpIPAddr[0] = pstNtpParam->NtpServer;
		#else
		pstGeneralInfo->NtpSet.NtpSerFlag = pstNtpParam->NtpServer;
		#endif
		pstGeneralInfo->NtpSet.NtpPort 	= pstNtpParam->NtpPort;
		pstGeneralInfo->NtpSet.SyncPeriod = pstNtpParam->SyncPeriod;
		rs_memcpy_s(pstGeneralInfo->NtpServAddr, sizeof(pstGeneralInfo->NtpServAddr), pstNtpParam->NtpServAddr, sizeof(pstNtpParam->NtpServAddr));
		pstGeneralInfo->NtpSet.StructSize = sizeof(RSNet_NtpSet_t);
		pstGeneralInfo->StructSize 		= sizeof(RSNet_GeneralInfoSet_t);
	}
	else
	{
		if(size < sizeof(RSNet_GeneralInfoSet_t))
		{
			RSNet_GeneralInfoSet_t tmpGerneralInfo;
			GeneralParamAdapter(&tmpGerneralInfo,ParamToNet,0);
			rs_memcpy_s((RS_S8*)pstGeneralInfo + size, sizeof(RSNet_GeneralInfoSet_t) - size, (RS_S8*)&tmpGerneralInfo + size, sizeof(RSNet_GeneralInfoSet_t) - size);
		}

		IpcSysJsonPara::SysGeneralParam_t stSysGenParam, stSysGenParamBp;
		IpcSysJsonPara::DstParam_t stDstParam, stDstParamBp;
		IpcSysJsonPara::NtpParam_t stNtpParam, stNtpParamBp;

		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGenParam);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_DST, stDstParam);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, stNtpParam);

		rs_memcpy_s(&stSysGenParamBp, sizeof(IpcSysJsonPara::SysGeneralParam_t), &stSysGenParam, sizeof(IpcSysJsonPara::SysGeneralParam_t));
		rs_memcpy_s(&stDstParamBp, sizeof(IpcSysJsonPara::DstParam_t), &stDstParam, sizeof(IpcSysJsonPara::DstParam_t));
		rs_memcpy_s(&stNtpParamBp, sizeof(IpcSysJsonPara::NtpParam_t), &stNtpParam, sizeof(IpcSysJsonPara::NtpParam_t));

		stSysGenParam.LangUseFlag	= pstGeneralInfo->LanguageMask;
		stSysGenParam.CurrentLang = pstGeneralInfo->Language;
		stSysGenParam.VideoFormat = TS_NTSC;

		if(pstGeneralInfo->DstSet.Dst != 3)
		{
			stSysGenParam.DateMode 	= pstGeneralInfo->DstSet.DateMode;
			stSysGenParam.TimeMode 	= pstGeneralInfo->DstSet.TimeMode;
			stDstParam.DstSwitch		= pstGeneralInfo->DstSet.Dst;
			stDstParam.OffSet 		= pstGeneralInfo->DstSet.Offset;
			stDstParam.DstMode 		= pstGeneralInfo->DstSet.DstMode;
			stDstParam.StartMonth 	= pstGeneralInfo->DstSet.StartMonth;
			stDstParam.StartWeek 		= pstGeneralInfo->DstSet.StartWeek;
			stDstParam.StartWeekDay 	= pstGeneralInfo->DstSet.StartWeekDay;
			stDstParam.EndMonth 		= pstGeneralInfo->DstSet.EndMonth;
			stDstParam.EndWeek 		= pstGeneralInfo->DstSet.EndWeek;
			stDstParam.EndWeekDay 	= pstGeneralInfo->DstSet.EndWeekDay;
			stDstParam.StartSecond 	= pstGeneralInfo->DstSet.StartSecond;
			stDstParam.EndSecond 		= pstGeneralInfo->DstSet.EndSecond;
			rs_memcpy_s(stDstParam.StartDate, sizeof(stDstParam.StartDate), pstGeneralInfo->DstSet.StartDate, sizeof(stDstParam.StartDate));
			rs_memcpy_s(stDstParam.StartHour, sizeof(stDstParam.StartHour), pstGeneralInfo->DstSet.StartHour, sizeof(stDstParam.StartHour));
			rs_memcpy_s(stDstParam.EndDate, sizeof(stDstParam.EndDate),   pstGeneralInfo->DstSet.EndDate, sizeof(stDstParam.EndDate));
			rs_memcpy_s(stDstParam.EndHour, sizeof(stDstParam.EndHour),  pstGeneralInfo->DstSet.EndHour, sizeof(stDstParam.EndHour));
			
			DateTime_t stSetTime = {0};
			stSetTime.year   = pstGeneralInfo->DstSet.time.Year + 2000;
			stSetTime.month  = pstGeneralInfo->DstSet.time.Month;
			stSetTime.day    = pstGeneralInfo->DstSet.time.Day;
			stSetTime.hour   = pstGeneralInfo->DstSet.time.Hour;
			stSetTime.minute = pstGeneralInfo->DstSet.time.Minute;
			stSetTime.second = pstGeneralInfo->DstSet.time.Second;
			SysTimeManage::SetSysTime(&stSetTime);

			stNtpParam.NtpSwitch 	= pstGeneralInfo->NtpSet.UseNtp;
			stNtpParam.TimeZone 	= pstGeneralInfo->NtpSet.TimeZone;
			GetCSTTimeZoneStr(stNtpParam.TimeZone, (RS_S8 *)stNtpParam.UTCZoneName, sizeof(stNtpParam.UTCZoneName));
			#ifdef NEW_IE    
			stNtpParam.NtpServer 	= pstGeneralInfo->NtpSet.NtpIPAddr[0];
			#else
			stNtpParam.NtpServer 	= pstGeneralInfo->NtpSet.NtpSerFlag;
			#endif
			stNtpParam.NtpPort 	= pstGeneralInfo->NtpSet.NtpPort;
			stNtpParam.SyncPeriod = pstGeneralInfo->NtpSet.SyncPeriod;
			rs_memcpy_s(stNtpParam.NtpServAddr, sizeof(stNtpParam.NtpServAddr), pstGeneralInfo->NtpServAddr, sizeof(pstGeneralInfo->NtpServAddr));
			if(stNtpParam.NtpServer == 255)
			{
				NtpThread::Instance()->NtpUpdateTime(NULL, NULL);
			}

            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_DST, stDstParam, false);
		}
		else
		{
			return 0;   
		}

		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGenParam, false);
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, stNtpParam, false);

		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_GENERAL, &stSysGenParamBp, &stSysGenParam);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_NTP, &stNtpParamBp, &stNtpParam);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_DST, &stDstParamBp, &stDstParam);
		
	}

	return 0;
}

RS_S32 RsPrivate::MaintainParamAdapter(RS_VOID* pMaintainSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pMaintainSet)
	{
		return -1;
	}

	RSNet_MaintainSet_t *pstMaintain = (RSNet_MaintainSet_t *)pMaintainSet;

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::SysGeneralParam_t *pstSysGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SysGeneralParam_t>(IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
		const IpcSysJsonPara::SysGeneralParam_t* pstSysGenParam = NULL;
		GetStructPtrM(pstSysGenParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
		//const IpcSysJsonPara::CameraParam_t *pstCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
		GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		pstMaintain->automaintain 	= pstSysGenParam->AutoMaintainSwitch;
		pstMaintain->maintainperiod1 	= pstSysGenParam->MaintainPeriod1;
		pstMaintain->maintainperiod2 	= pstSysGenParam->MaintainPeriod2;
		pstMaintain->defaultuserid 	= 1;//admin
		pstMaintain->TimeFormat  		= pstSysGenParam->TimeMode;
		pstMaintain->EnableUser 	    = 0;
		pstMaintain->EnabledUserList  = 0;
		pstMaintain->time[0] = pstSysGenParam->Time[0];
		pstMaintain->time[1] = pstSysGenParam->Time[1];
		pstMaintain->time[2] = pstSysGenParam->Time[2];
		pstMaintain->time[3] = pstSysGenParam->Time[3];
		pstMaintain->StructSize 		= sizeof(RSNet_MaintainSet_t);
		if(pstCamera->LEDEnable == 4)
		{
			pstMaintain->IRLed = 0;
		}
		else
		{
			pstMaintain->IRLed = 1;
		}
	}
	else
	{
		if(size < sizeof(RSNet_MaintainSet_t))
		{
			RSNet_MaintainSet_t tmpMaintain;
			MaintainParamAdapter(&tmpMaintain, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pstMaintain + size, sizeof(RSNet_MaintainSet_t) - size, (RS_S8*)&tmpMaintain + size, sizeof(RSNet_MaintainSet_t) - size);
		}

		IpcSysJsonPara::SysGeneralParam_t stSysGenParam;
		IpcSysJsonPara::CameraParam_t stCamera;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGenParam);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera);
		stSysGenParam.AutoMaintainSwitch 	= pstMaintain->automaintain;
		stSysGenParam.MaintainPeriod1 	= pstMaintain->maintainperiod1;
		stSysGenParam.MaintainPeriod2 	= pstMaintain->maintainperiod2;
		stSysGenParam.TimeMode 			= pstMaintain->TimeFormat;
		stSysGenParam.Time[0]             = pstMaintain->time[0];
		stSysGenParam.Time[1]             = pstMaintain->time[1];
		stSysGenParam.Time[2]             = pstMaintain->time[2];
		stSysGenParam.Time[3]             = pstMaintain->time[3];
		if(pstMaintain->IRLed == 0)
		{
			stCamera.LEDEnable = 4;
		}
		else
		{
			stCamera.LEDEnable = 2;
		}

		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera, false);
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGenParam, true);
	}

	return 0;
}

RS_S32 RsPrivate::RtspParamAdapter(RS_VOID* pvRtspSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pvRtspSet)
	{
		return -1;
	}

	RSNet_Rtsp_t *pstRtspSet = (RSNet_Rtsp_t *)pvRtspSet;
    //const IpcSysJsonPara::NetGeneralParam_t* pstGeneralParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
    const IpcSysJsonPara::NetGeneralParam_t* pstGeneralParam = NULL;
	GetStructPtrM(pstGeneralParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::RtspParam_t *pstRtspParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RtspParam_t>(IpcSysJsonPara::TYPE_NETWORK_RTSP);
		const IpcSysJsonPara::RtspParam_t* pstRtspParam = NULL;
		GetStructPtrM(pstRtspParam, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);
		pstRtspSet->RtspPort 	= pstRtspParam->RtspPort;
		pstRtspSet->enAuthMode 	= pstRtspParam->RTSPAuthType;
		pstRtspSet->RtspEnable 	= pstRtspParam->RtspSwitch;
		pstRtspSet->Checkflag 	= pstRtspParam->CheckFlag;
		pstRtspSet->anonymousLogin = pstRtspParam->AnonymousLogin;
		pstRtspSet->IpEyeEnable = pstRtspParam->IPEYEEnable;
		pstRtspSet->RtspExtPort = pstGeneralParam->u16RtspPortEx;

		rs_memcpy_s(pstRtspSet->RtspUserName,sizeof(pstRtspSet->RtspUserName), pstRtspParam->RtspUserName,sizeof(pstRtspParam->RtspUserName));
		rs_memcpy_s(pstRtspSet->RtspPassword,sizeof(pstRtspSet->RtspPassword), pstRtspParam->RtspPassword,sizeof(pstRtspParam->RtspPassword));
		pstRtspSet->StructSize = sizeof(RSNet_Rtsp_t);
	}
	else
	{
		if(size < sizeof(RSNet_Rtsp_t))
		{
			RSNet_Rtsp_t tmpRtsp;
			RtspParamAdapter(&tmpRtsp, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pstRtspSet + size, sizeof(RSNet_Rtsp_t) - size, (RS_S8*)&tmpRtsp + size, sizeof(RSNet_Rtsp_t) - size);
		}

		//const IpcSysJsonPara::NewEmailParam_t* pstEmailParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewEmailParam_t>(IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
		const IpcSysJsonPara::NewEmailParam_t* pstEmailParam = NULL;
		GetStructPtrM(pstEmailParam, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
		//const IpcSysJsonPara::NewFtpParam_t* pstFtp = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewFtpParam_t>(IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);
		const IpcSysJsonPara::NewFtpParam_t* pstFtp = NULL;
		GetStructPtrM(pstFtp, IpcSysJsonPara::NewFtpParam_t, IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);
		//const IpcSysJsonPara::MulticastParam_t* pstMulticast = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MulticastParam_t>(IpcSysJsonPara::TYPE_NETWORK_MULTICAST);
		const IpcSysJsonPara::MulticastParam_t* pstMulticast = NULL;
		GetStructPtrM(pstMulticast, IpcSysJsonPara::MulticastParam_t, IpcSysJsonPara::TYPE_NETWORK_MULTICAST);
		//const IpcSysJsonPara::HttpsParam_t* pstHttpsParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::HttpsParam_t>(IpcSysJsonPara::TYPE_NETWORK_HTTPS);
		const IpcSysJsonPara::HttpsParam_t* pstHttpsParam = NULL;
		GetStructPtrM(pstHttpsParam, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);

		IpcSysJsonPara::RtspParam_t stRtspParam, stRtspParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, stRtspParam);
		rs_memcpy_s(&stRtspParamBp, sizeof(IpcSysJsonPara::RtspParam_t), &stRtspParam, sizeof(IpcSysJsonPara::RtspParam_t));

		IpcSysJsonPara::NetGeneralParam_t stNetGeneralParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, stNetGeneralParam);

		stRtspParam.RtspPort 	= pstRtspSet->RtspPort;
		stRtspParam.RTSPAuthType= pstRtspSet->enAuthMode;
		stRtspParam.RtspSwitch	= pstRtspSet->RtspEnable;
		stRtspParam.CheckFlag	= pstRtspSet->Checkflag;
		stRtspParam.AnonymousLogin 	= pstRtspSet->anonymousLogin;
		stRtspParam.IPEYEEnable= pstRtspSet->IpEyeEnable;
        stNetGeneralParam.u16RtspPortEx = pstRtspSet->RtspExtPort;

		rs_memcpy_s(stRtspParam.RtspUserName, sizeof(stRtspParam.RtspUserName), pstRtspSet->RtspUserName, sizeof(stRtspParam.RtspUserName));
		rs_memcpy_s(stRtspParam.RtspPassword, sizeof(stRtspParam.RtspPassword), pstRtspSet->RtspPassword, sizeof(stRtspParam.RtspPassword));

        std::vector<RS_U32> vu32Port;
        RS_BOOL bPortConflict = RS_FALSE;

        vu32Port.push_back(stRtspParam.RtspPort);
        vu32Port.push_back(pstGeneralParam->ClientPort);
        vu32Port.push_back(pstGeneralParam->WebPort);
        vu32Port.push_back(pstGeneralParam->MobilePort);
        vu32Port.push_back(pstHttpsParam->HttpsPort);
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

        if(!VALID_PORT(stRtspParam.RtspPort) || (bPortConflict == RS_TRUE))
		{
        	DEBUG("network port error or conflict ...");
			return -1;
		}

		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, stNetGeneralParam, false);
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, stRtspParam, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_RTSP, &stRtspParamBp, &stRtspParam);
	}

	return 0;
}

RS_S32 RsPrivate::KeyConfParamAdapter(RS_VOID* pvKeyConf, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pvKeyConf)
	{
		return -1;
	}
	
	RSNet_KeyConf_t *pstKeyCfg = (RSNet_KeyConf_t *)pvKeyConf;
	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::KeyParam_t* pstKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
		const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
		GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
		rs_memcpy_s(pstKeyCfg->Mac, sizeof(pstKeyCfg->Mac), pstKeyParam->MacAddr, sizeof(pstKeyParam->MacAddr));
		rs_memcpy_s(pstKeyCfg->serialNum, sizeof(pstKeyCfg->serialNum), pstKeyParam->ServiceID, sizeof(pstKeyParam->ServiceID));
		rs_memcpy_s(pstKeyCfg->SnNum, sizeof(pstKeyCfg->SnNum), pstKeyParam->ServiceIDEx, sizeof(pstKeyCfg->SnNum));
		pstKeyCfg->StructSize = sizeof(RSNet_KeyConf_t);
	}
	else
	{
		if(size < sizeof(RSNet_KeyConf_t))
		{
			RSNet_KeyConf_t tmpKeyCfg;
			KeyConfParamAdapter(&tmpKeyCfg, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pstKeyCfg + size, (sizeof(RSNet_KeyConf_t) - size), (RS_S8*)&tmpKeyCfg + size, sizeof(RSNet_KeyConf_t) - size);
		}

		IpcSysJsonPara::KeyParam_t stKeyParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stKeyParam);
		#if defined(_RSPRIVATE_SET_)
		rs_memcpy_s(stKeyParam.MacAddr, sizeof(stKeyParam.MacAddr), pstKeyCfg->Mac, sizeof(pstKeyCfg->Mac));
		rs_memcpy_s(stKeyParam.ServiceID, sizeof(stKeyParam.ServiceID), pstKeyCfg->serialNum, sizeof(pstKeyCfg->serialNum));
		#endif	
		rs_memcpy_s(stKeyParam.ServiceIDEx, sizeof(stKeyParam.ServiceIDEx), pstKeyCfg->SnNum, sizeof(pstKeyCfg->SnNum));

		ReadOnlyparam_t stReadOnlyParam;
        pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam);
		#if defined(_RSPRIVATE_SET_)
		rs_memcpy_s(stReadOnlyParam.MacAddr, sizeof(stReadOnlyParam.MacAddr), pstKeyCfg->Mac, 6);
		rs_memcpy_s(stReadOnlyParam.serialNum, sizeof(stReadOnlyParam.serialNum), pstKeyCfg->serialNum, sizeof(stReadOnlyParam.serialNum));
		#endif	
		rs_memcpy_s(stReadOnlyParam.SnNum, sizeof(stReadOnlyParam.SnNum), pstKeyCfg->SnNum, sizeof(stReadOnlyParam.SnNum));
		SET_BIT_UNINT(&stReadOnlyParam.u32ParamReadOnlyUseFirst, 0);
		pIpcJParmManage().readonly_param()->WriteBackupParam(&stReadOnlyParam);

		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stKeyParam, true);
	}
	return 0;
}

RS_S32 RsPrivate::KeyParamSetAdapter(RS_VOID *pIDSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	RSNet_KeyBackupSet_t *pstKeyBuckupSet = (RSNet_KeyBackupSet_t*)pIDSet;

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::KeyParam_t* cpstKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
		const IpcSysJsonPara::KeyParam_t* cpstKeyParam = NULL;
		GetStructPtrM(cpstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
		ReadOnlyparam_t stReadOnlyParam;
		rs_memset_s(&stReadOnlyParam, sizeof(ReadOnlyparam_t), 0, sizeof(ReadOnlyparam_t));
		if(pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam) != RS_TRUE)
		{
			DEBUG("ReadBackupParam fail!");
			return -1;
		}

		rs_memcpy_s(pstKeyBuckupSet->SerialNumber, sizeof(pstKeyBuckupSet->SerialNumber), cpstKeyParam->ServiceID, sizeof(pstKeyBuckupSet->SerialNumber));
		rs_memcpy_s(pstKeyBuckupSet->DeviceName, sizeof(pstKeyBuckupSet->DeviceName), stReadOnlyParam.DeviceName, sizeof(stReadOnlyParam.DeviceName));
		rs_memcpy_s(pstKeyBuckupSet->ProductType, sizeof(pstKeyBuckupSet->ProductType), stReadOnlyParam.ProductType, sizeof(stReadOnlyParam.ProductType));
		rs_memcpy_s(pstKeyBuckupSet->DeviceType, sizeof(pstKeyBuckupSet->DeviceType), stReadOnlyParam.DeviceType, sizeof(stReadOnlyParam.DeviceType));
		rs_memcpy_s(pstKeyBuckupSet->MainBoardName, sizeof(pstKeyBuckupSet->MainBoardName), stReadOnlyParam.MainBoardType, sizeof(pstKeyBuckupSet->MainBoardName));
		rs_memcpy_s(pstKeyBuckupSet->CustomType, sizeof(pstKeyBuckupSet->CustomType), stReadOnlyParam.CustomType, sizeof(stReadOnlyParam.CustomType));
		pstKeyBuckupSet->FunctionCode = 0;
		StrtoU64(stReadOnlyParam.FunctionCode, pstKeyBuckupSet->FunctionCode);
		pstKeyBuckupSet->KsaiIntelligentFlag = stReadOnlyParam.KsaiIntelligent.KsaiEnable;
		if(pIpcJParmManage().getFuncSwitch()->IsNeedFlip == RS_TRUE)
		{
			pstKeyBuckupSet->AngleRotation = (stReadOnlyParam.AngleRotation + 2) % 4;   
		}
		else
		{
			pstKeyBuckupSet->AngleRotation = stReadOnlyParam.AngleRotation;
		}
		pstKeyBuckupSet->StructSize = sizeof(RSNet_KeyBackupSet_t);
		pstKeyBuckupSet->MinFoaclLength = stReadOnlyParam.MinFoaclLength;
		pstKeyBuckupSet->MaxFoaclLength = stReadOnlyParam.MaxFoaclLength;
	}
	else
	{
    	RS_BOOL isRemoteReset = RS_FALSE;      
    	RS_BOOL isRemoteReboot = RS_FALSE;     
		IpcSysJsonPara::KeyParam_t stKeyParam, stKeyParamBp;
		ReadOnlyparam_t stReadOnlyParam;
		if(pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam) != RS_TRUE)
		{
			DEBUG("ReadBackupParam fail!");
			return -1;
		}

		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stKeyParam);
		rs_memcpy_s(&stKeyParamBp, sizeof(IpcSysJsonPara::KeyParam_t), &stKeyParam, sizeof(IpcSysJsonPara::KeyParam_t));

		rs_memset_s(stReadOnlyParam.KeyUsedMagic, sizeof(stReadOnlyParam.KeyUsedMagic), 0 ,sizeof(stReadOnlyParam.KeyUsedMagic));
		rs_memcpy_s(stReadOnlyParam.KeyUsedMagic, sizeof(stReadOnlyParam.KeyUsedMagic), KEY_USED_MAGIC, strlen(KEY_USED_MAGIC));
#if defined(_RSPRIVATE_SET_)
		if(CHK_BIT_UNINT(&pstKeyBuckupSet->ParamTypes, KEYTYPE_PROUUCTTYPE))       
		{
			if(strlen((char *)pstKeyBuckupSet->ProductType) >= 64)
			{
				DEBUG("ProductType is too long ...");
				return -1;
			}

			rs_memset_s(stReadOnlyParam.ProductType, sizeof(stReadOnlyParam.ProductType), 0, sizeof(stReadOnlyParam.ProductType));
			rs_memcpy_s(stKeyParam.ProductType, sizeof(stKeyParam.ProductType), pstKeyBuckupSet->ProductType, sizeof(stKeyParam.ProductType));
			rs_memcpy_s(stReadOnlyParam.ProductType, sizeof(stReadOnlyParam.ProductType), pstKeyBuckupSet->ProductType, sizeof(stReadOnlyParam.ProductType));
			DEBUG("ProductType is %s .", pstKeyBuckupSet->ProductType);

			for(RS_U8 i = 0; i < sizeof(stKeyParam.ProductType); i++)
			{
				if(stKeyParam.ProductType[i] != stKeyParamBp.ProductType[i])
				{
					isRemoteReset = RS_TRUE;
					break;
				}
			}

            if(ProductType::Instance()->ParseProductType((const RS_S8*)pstKeyBuckupSet->ProductType) == RS_FALSE)
            {
            	DEBUG("ParseProductType fail!");
				return -1;
			}

            if(0 != strcmp(ProductType::Instance()->GetProductTypeInfo()->SensorType, stReadOnlyParam.SensorType))
            {
                stReadOnlyParam.FunctionParam.SensorTypeFunc = 0;
            }

			if(ProductType::Instance()->GetSensorAndChipInfo((RS_S8*)stReadOnlyParam.SensorType, (RS_S8*)stReadOnlyParam.ChipType) == RS_FALSE)
			{
				DEBUG("GetSensorAndChipInfo fail!");
				return -1;
			}

            unsigned int u32SensorList[4] = {0};
            ipccommon::sensor::filelist::instance().checkSensorSupport("/mnt/sensor_configs", u32SensorList);

            if(!CHK_BIT_UNINT(&u32SensorList[0], ProductType::Instance()->GetProductTypeInfo()->sensorType))
            {
                DEBUG("not support sensor type <%d>, please check ...", ProductType::Instance()->GetProductTypeInfo()->sensorType);
                return -1;
            }

			isRemoteReboot = RS_TRUE;
		}
#endif

		if(CHK_BIT_UNINT(&pstKeyBuckupSet->ParamTypes, KEYTYPE_DEVICETYPE))        
		{
			if(strlen((char *)pstKeyBuckupSet->DeviceType) >= 32)
			{
				DEBUG("DeviceType is too long ...");
				return -1;
			}

			string Device_type((char *)pstKeyBuckupSet->DeviceType);
			Filter_IllegalText(Device_type,Device_type.size(),stKeyParam.DeviceType,sizeof(stKeyParam.DeviceType));
			Filter_IllegalText(Device_type,Device_type.size(),stReadOnlyParam.DeviceType,sizeof(stReadOnlyParam.DeviceType));
			DEBUG("DeviceType is %s .", pstKeyBuckupSet->DeviceType);
			isRemoteReboot = RS_TRUE;
		}

		if(CHK_BIT_UNINT(&pstKeyBuckupSet->ParamTypes, KEYTYPE_DEVICENAME))        
		{
			if(strlen((char *)pstKeyBuckupSet->DeviceName) >= 32)
			{
				DEBUG("DeviceName is too long ...");
				return -1;
			}

			string Device_Name((char *)pstKeyBuckupSet->DeviceName);
			Filter_IllegalText(Device_Name,Device_Name.size(),stKeyParam.DeviceName,sizeof(stKeyParam.DeviceName));
			Filter_IllegalText(Device_Name,Device_Name.size(),stReadOnlyParam.DeviceName,sizeof(stReadOnlyParam.DeviceName));
			DEBUG("DeviceName is %s .", pstKeyBuckupSet->DeviceName);
			isRemoteReboot = RS_TRUE;
		}

#if defined(_RSPRIVATE_SET_)
		if(CHK_BIT_UNINT(&pstKeyBuckupSet->ParamTypes, KEYTYPE_CUSTOMTYPE))        
		{
			if(strlen((char *)pstKeyBuckupSet->CustomType) >= 32)
			{
				DEBUG("CustomType is too long ...");
				return -1;
			}

			RS_U32 Custom = 0;
			RS_U32 CurLang = 0;
			RS_U32 Language = 0;
			RS_U32 LanguageExtend = 0;
			if(GetCustomAndLang((RS_S8 *)pstKeyBuckupSet->CustomType, &Custom, &CurLang, &Language,&LanguageExtend) == RS_FALSE)
			{
				DEBUG("Error CustomType,CustomType is:%s .", pstKeyBuckupSet->CustomType);
				return -1;
			}

			stKeyParam.CurLanguage = CurLang;
			rs_memset_s(stReadOnlyParam.CustomType, sizeof(stReadOnlyParam.CustomType), 0, sizeof(stReadOnlyParam.CustomType));
			rs_memset_s(stReadOnlyParam.CustomTypeUsedFlag, sizeof(stReadOnlyParam.CustomTypeUsedFlag), 0, sizeof(stReadOnlyParam.CustomTypeUsedFlag));
			rs_memcpy_s(stReadOnlyParam.CustomType, sizeof(stReadOnlyParam.CustomType), pstKeyBuckupSet->CustomType, sizeof(stReadOnlyParam.CustomType));
			rs_memcpy_s(stReadOnlyParam.CustomTypeUsedFlag, sizeof(stReadOnlyParam.CustomTypeUsedFlag), CUSTOM_USED_MAGIC, strlen(CUSTOM_USED_MAGIC));
			DEBUG("CustomType is %s,CustomTypeUsedFlag=%s, len=%d .", pstKeyBuckupSet->CustomType, \
                        			    stReadOnlyParam.CustomTypeUsedFlag, strlen(CUSTOM_USED_MAGIC));
			isRemoteReset = RS_TRUE;
		}
#endif

		if(CHK_BIT_UNINT(&pstKeyBuckupSet->ParamTypes, KEYTYPE_MAINBOARDNAME))         
		{
			if(strlen((char *)pstKeyBuckupSet->MainBoardName) >= 16)
			{
				DEBUG("MainBoardName is too long ...");
				return -1;
			}

			rs_memset_s(stReadOnlyParam.MainBoardType, sizeof(stReadOnlyParam.MainBoardType), 0, sizeof(stReadOnlyParam.MainBoardType));
			rs_memcpy_s(stReadOnlyParam.MainBoardType, sizeof(stReadOnlyParam.MainBoardType), pstKeyBuckupSet->MainBoardName, sizeof(pstKeyBuckupSet->MainBoardName));
			rs_memcpy_s(stKeyParam.MainBoard, sizeof(stKeyParam.MainBoard), pstKeyBuckupSet->MainBoardName, sizeof(pstKeyBuckupSet->MainBoardName));
			DEBUG("MainBoardName is %s .", pstKeyBuckupSet->MainBoardName);
			isRemoteReboot = RS_TRUE;
		}
#if defined(_RSPRIVATE_SET_)
		if(CHK_BIT_UNINT(&pstKeyBuckupSet->ParamTypes, KEYTYPE_FUNCTIONCODE))      
		{
			rs_memset_s(stReadOnlyParam.FuncCodeUsedFlag, sizeof(stReadOnlyParam.FuncCodeUsedFlag), 0, sizeof(stReadOnlyParam.FuncCodeUsedFlag));
			rs_memset_s(stReadOnlyParam.FunctionCode, sizeof(stReadOnlyParam.FunctionCode), 0, sizeof(stReadOnlyParam.FunctionCode));
			rs_memcpy_s(stReadOnlyParam.FuncCodeUsedFlag, sizeof(stReadOnlyParam.FuncCodeUsedFlag), FUNCCODE_USED_MAGIC, strlen(FUNCCODE_USED_MAGIC));
			U64toStr(pstKeyBuckupSet->FunctionCode, stReadOnlyParam.FunctionCode);
			DEBUG("FunctionCode is %x,%x,%x,%x,%x,%x,%x,%x,FunctionCode=%lld .", stReadOnlyParam.FunctionCode[0], \
			    stReadOnlyParam.FunctionCode[1], stReadOnlyParam.FunctionCode[2], stReadOnlyParam.FunctionCode[3], \
			    stReadOnlyParam.FunctionCode[4], stReadOnlyParam.FunctionCode[5], stReadOnlyParam.FunctionCode[6], \
			    stReadOnlyParam.FunctionCode[7], pstKeyBuckupSet->FunctionCode);
			isRemoteReboot = RS_TRUE;
		}

        if(CHK_BIT_UNINT(&pstKeyBuckupSet->ParamTypes, KEYTYPE_ANGLEROTATION))         
        {
            if(pstKeyBuckupSet->AngleRotation >= 4)
            {
                return -1;
            }
            else
            {
                stReadOnlyParam.AngleRotation = pstKeyBuckupSet->AngleRotation;
                SET_BIT_UNINT(&stReadOnlyParam.u32ParamReadOnlyUseFirst, 1);
                IpcSysJsonPara::CameraParam_t  camera[MAX_CHN_NUM], cameraBp[MAX_CHN_NUM];
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, camera);
                rs_memcpy_s(cameraBp, sizeof(camera), camera, sizeof(camera));
				if(pIpcJParmManage().getFuncSwitch()->IsNeedFlip == RS_TRUE)
				{
					stReadOnlyParam.AngleRotation = (stReadOnlyParam.AngleRotation + 2) % 4;   
				}
                camera[0].Rotate = stReadOnlyParam.AngleRotation;
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA,camera,true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, cameraBp, camera);
                DEBUG("ReadOnlyParam.AngleRotation = %d .", stReadOnlyParam.AngleRotation);
            }
        }
#endif

        if(stKeyParam.IECustom == CUSTOMER_OWL)
		{
			rs_memset_s(stKeyParam.DeviceType, sizeof(stKeyParam.DeviceType), 0, sizeof(stKeyParam.DeviceType));
			rs_memset_s(stReadOnlyParam.DeviceType, sizeof(stReadOnlyParam.DeviceType), 0, sizeof(stReadOnlyParam.DeviceType));
			if(0 == strncmp((const char*)pstKeyBuckupSet->ProductType, "RS-CH242H3CG-36PW-M-OWL", strlen("RS-CH242H3CG-36PW-M-OWL")))
			{
				rs_memcpy_s(stKeyParam.DeviceType, sizeof(stKeyParam.DeviceType), "CAM-IH8-BA", strlen("CAM-IH8-BA"));
				rs_memcpy_s(stReadOnlyParam.DeviceType, sizeof(stReadOnlyParam.DeviceType), "CAM-IH8-BA", strlen("CAM-IH8-BA"));
			}
			else if(0 == strncmp((const char*)pstKeyBuckupSet->ProductType, "RS-CH342H3KC-36PW-M-OWL", strlen("RS-CH342H3KC-36PW-M-OWL")))
			{
				rs_memcpy_s(stKeyParam.DeviceType, sizeof(stKeyParam.DeviceType), "CAM-IH8-DA", strlen("CAM-IH8-DA"));
				rs_memcpy_s(stReadOnlyParam.DeviceType, sizeof(stReadOnlyParam.DeviceType), "CAM-IH8-DA", strlen("CAM-IH8-DA"));
			}
			else
			{
				rs_memcpy_s(stKeyParam.DeviceType, sizeof(stKeyParam.DeviceType), "CAM-IH8-BA", strlen("CAM-IH8-BA"));
				rs_memcpy_s(stReadOnlyParam.DeviceType, sizeof(stReadOnlyParam.DeviceType), "CAM-IH8-BA", strlen("CAM-IH8-BA"));
			}
		}

		if(stReadOnlyParam.MinFoaclLength != pstKeyBuckupSet->MinFoaclLength || \
			stReadOnlyParam.MaxFoaclLength != pstKeyBuckupSet->MaxFoaclLength)
		{
			stReadOnlyParam.MinFoaclLength = pstKeyBuckupSet->MinFoaclLength;
			stReadOnlyParam.MaxFoaclLength = pstKeyBuckupSet->MaxFoaclLength;
			isRemoteReboot = RS_TRUE;
		}

		if(pIpcJParmManage().readonly_param()->WriteBackupParam(&stReadOnlyParam) == RS_FALSE)
		{
			DEBUG("WriteBackupParam fail!");
			return -1;
		}

		stKeyParam.KeyParamVer = KeyParamVerNo;
		rs_memcpy_s(stKeyParam.KeyParamFlag, 2, "KV", 2);
		SET_BIT_UNINT(&stKeyParam.KeyParamSwitch, SWITCH_BIT0_E);

        m_pMainThread->m_bBlockedRestart = RS_TRUE;
		SET_JSON_PARAME_CB(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stKeyParam, RS_TRUE, MainThread::blocked_restart_callback);
        while(m_pMainThread->m_bBlockedRestart)    sleep(2);

    	if(isRemoteReset || isRemoteReboot)
    	{
    		TimerPool::singleShot(3000, std::bind(&MainThread::RestoreFactory, pCMainThread()), TDT_NewDriver);
    	}
	}

	return 0;
}

RS_S32 RsPrivate::IntAvdParamAdapter(RS_VOID* pSoleAvdSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pSoleAvdSet || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}

	if(bDirection == ParamToNet)
	{

	}
	else
	{

	}

	return 0;
}

#if defined(_SUPPORT_INT_V3_)
 
RS_S32 RsPrivate::IntelligentParamAdapter(RS_VOID* pSoleIntelligentSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pSoleIntelligentSet || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}
	RSNet_SoleIntelligentSet_t *pSoleIntelligent = (RSNet_SoleIntelligentSet_t *)pSoleIntelligentSet;
	RS_U32 structSize = sizeof(RSNet_SoleIntelligentSet_t);
	int i,j,k;
	RS_U8 RuleMask = 0;
	RS_U8 RuleTypeMask = 0;
	RS_U8 LineMask = 0;
	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::PerimeterLineParam_t* pPerimeter = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PerimeterLineParam_t>(IpcSysJsonPara::TYPE_ALARM_PEA_LINE);// 2015.11.19
		const IpcSysJsonPara::PerimeterLineParam_t* pPerimeter = NULL;
		GetStructPtrM(pPerimeter, IpcSysJsonPara::PerimeterLineParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_LINE);
		pSoleIntelligent->Enable 					= pPerimeter[s32ChnNO].ChnSwitch;
		pSoleIntelligent->IntAlarm.AlarmOut 		= pPerimeter[s32ChnNO].AlarmOutTime ? 1:0;
		pSoleIntelligent->IntAlarm.ShowMessage 		= 1;
		pSoleIntelligent->IntAlarm.SendEmail		= pPerimeter[s32ChnNO].EmailLink;
		pSoleIntelligent->IntAlarm.Record			= pPerimeter[s32ChnNO].RecordSwitch;
		pSoleIntelligent->IntAlarm.RecordDelayTime 	= pPerimeter[s32ChnNO].RecordDelayTime;
		pSoleIntelligent->IntAlarm.AlarmOutTime		= pPerimeter[s32ChnNO].AlarmOutTime;
		pSoleIntelligent->IntAlarm.AlarmOutManager[0] = pPerimeter[s32ChnNO].AlarmOutManager;
		pSoleIntelligent->IntAlarm.StructSize		= sizeof(RSNet_SoleIntAlarmSet_t);
		for(i = 0;i < RS_MAX_RULENUM;i++)
		{
			pSoleIntelligent->RuleNumber[i].RuleEnable 	= (pPerimeter[s32ChnNO].RuleSwitch&(1<<i))? 1:0;
			pSoleIntelligent->RuleNumber[i].RuleType   	= (pPerimeter[s32ChnNO].RuleType&(1<<i))? 1:0;
			pSoleIntelligent->RuleNumber[i].Direction	= (pPerimeter[s32ChnNO].LineTwoWay&(1<<i))? 1:0;;
			pSoleIntelligent->RuleNumber[i].StructSize 	= sizeof(RSNet_RuleNum_t);
			pSoleIntelligent->TriWire[i*2].x			= pPerimeter[s32ChnNO].RuleLine[i*8].StartX;
			pSoleIntelligent->TriWire[i*2].y 			= pPerimeter[s32ChnNO].RuleLine[i*8].StartY;
			pSoleIntelligent->TriWire[i*2].RuleNum 		= i;
			pSoleIntelligent->TriWire[i*2+1].x			= pPerimeter[s32ChnNO].RuleLine[i*8].EndX;
			pSoleIntelligent->TriWire[i*2+1].y 			= pPerimeter[s32ChnNO].RuleLine[i*8].EndY;
			pSoleIntelligent->TriWire[i*2+1].RuleNum 	= i;
			for(k = 0;k < 8;k=k+2)
			{
				pSoleIntelligent->Perimeter[i*8+k].x 	= pPerimeter[s32ChnNO].RuleLine[i*8+k].StartX;
				pSoleIntelligent->Perimeter[i*8+k].y 	= pPerimeter[s32ChnNO].RuleLine[i*8+k].StartY;
				pSoleIntelligent->Perimeter[i*8+k+1].x 	= pPerimeter[s32ChnNO].RuleLine[i*8+k+1].StartX;
				pSoleIntelligent->Perimeter[i*8+k+1].y 	= pPerimeter[s32ChnNO].RuleLine[i*8+k+1].StartY;
				pSoleIntelligent->Perimeter[i*8+k].RuleNum 	= i;
				pSoleIntelligent->Perimeter[i*8+k+1].RuleNum= i;
			}
		}
		pSoleIntelligent->StructSize = structSize;
	}
	else
	{
		IpcSysJsonPara::PerimeterLineParam_t PermeterParam[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, PermeterParam);// 2015.11.19
		for(i = 0; i < MAX_CHN_NUM; i++)
		{
			if(CHK_BIT_UNINT(&pSoleIntelligent->ChannelMask, i))
			{
				if(size < structSize)
				{
					RSNet_SoleIntelligentSet_t tmpSoleIntelligent;
					IntelligentParamAdapter(&tmpSoleIntelligent,i, ParamToNet, 0);
					rs_memcpy_s((RS_S8*)pSoleIntelligent+size, structSize-size, (RS_S8*)&tmpSoleIntelligent+size, structSize-size);
				}
				#ifdef _SDK_SC338Q_64M_
				if(pSoleIntelligent->Enable && judgeVirtualframeOpen(0))
				{
					return -1;
				}
				#endif
				PermeterParam[i].ChnSwitch 		= pSoleIntelligent->Enable;
				PermeterParam[i].AlarmOutTime 	= pSoleIntelligent->IntAlarm.AlarmOutTime;
				PermeterParam[i].RecordDelayTime= pSoleIntelligent->IntAlarm.RecordDelayTime;
				PermeterParam[i].AlarmOutManager = pSoleIntelligent->IntAlarm.AlarmOutManager[0];
				PermeterParam[i].EmailLink 		= pSoleIntelligent->IntAlarm.SendEmail;
				PermeterParam[i].RecordSwitch 	= pSoleIntelligent->IntAlarm.Record;
				for(j = 0; j < RS_MAX_RULENUM; j++)
				{
					PermeterParam[i].RuleSwitch	= pSoleIntelligent->RuleNumber[j].RuleEnable;
					RuleMask 		|= (pSoleIntelligent->RuleNumber[j].RuleEnable?(1 << j):0);
					RuleTypeMask 	|= (pSoleIntelligent->RuleNumber[j].RuleType?(1 << j):0);
					LineMask		|= (pSoleIntelligent->RuleNumber[j].Direction?(1 << j):0);
					if(pSoleIntelligent->RuleNumber[j].RuleType == 0)
					{
						PermeterParam[i].RuleLine[j*8].StartX 	= pSoleIntelligent->TriWire[j*2].x;
						PermeterParam[i].RuleLine[j*8].StartY 	= pSoleIntelligent->TriWire[j*2].y;
						PermeterParam[i].RuleLine[j*8].EndX	 = pSoleIntelligent->TriWire[j*2+1].x;
						PermeterParam[i].RuleLine[j*8].EndY	 = pSoleIntelligent->TriWire[j*2+1].y;
					}
					else if(pSoleIntelligent->RuleNumber[j].RuleType == 1)
					{
						for(k = 0; k < 8; k++)
						{
							PermeterParam[i].RuleLine[j*8+k].StartX = pSoleIntelligent->Perimeter[j*8+k].x;
							PermeterParam[i].RuleLine[j*8+k].StartY = pSoleIntelligent->Perimeter[j*8+k].y;
							PermeterParam[i].RuleLine[j*8+k].EndX   = pSoleIntelligent->Perimeter[(j*8+k+1)%(RS_MAX_RULENUM*8)].x;
							PermeterParam[i].RuleLine[j*8+k].EndY   = pSoleIntelligent->Perimeter[(j*8+k+1)%(RS_MAX_RULENUM*8)].y;
						}
					}
				}
				PermeterParam[i].RuleSwitch = RuleMask;
				PermeterParam[i].RuleType	= RuleTypeMask;
				PermeterParam[i].LineTwoWay = LineMask;
				if( i == MAX_CHN_NUM-1)
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, PermeterParam, true);
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, PermeterParam, false);
				}
			}
		}
	}
	return 0;
}

 
RS_S32 RsPrivate::GoodsLostLegacyParamAdapter(RS_VOID *pSoleGoodsLostLegacy, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 u32ParseSize)
{
	DEBUG("OK");
#if 0
	if(!pSoleGoodsLostLegacy || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}
	RSNet_SoleGoodsLostLegacy_t *pSoleOSC = (RSNet_SoleGoodsLostLegacy_t *)pSoleGoodsLostLegacy;

	RS_S32 i = 0, j = 0, k = 0;
	RS_U32 structSize = sizeof(RSNet_SoleGoodsLostLegacy_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::OscParam_t* pOSCPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::OscParam_t>(IpcSysJsonPara::TYPE_ALARM_OSC);
		const IpcSysJsonPara::OscParam_t* pOSCPara = NULL;
		GetStructPtrM(pOSCPara, IpcSysJsonPara::OscParam_t, IpcSysJsonPara::TYPE_ALARM_OSC);

		pSoleOSC->ChnSwitch    		= pOSCPara->ChnSwitch;
		pSoleOSC->AlarmOutTime 		= pOSCPara->AlarmOutTime;
		pSoleOSC->RecordDelayTime 	= pOSCPara->RecordDelayTime;
		pSoleOSC->AlarmOutManager[0]= pOSCPara->AlarmOutManager;
		pSoleOSC->SendEmail			= pOSCPara->EmailLink;
		pSoleOSC->Record			= pOSCPara->RecordSwitch;
		pSoleOSC->ShowMessage 		= 1;

		pSoleOSC->RuleSwitch		= pOSCPara->RuleSwitch;
//		pSoleOSC->RuleType			= pOSCPara->RuleType;
		pSoleOSC->RuleScene			= pOSCPara->Scene;
		pSoleOSC->Sensitive			= pOSCPara->Sensitive;
		pSoleOSC->NewRuleType       = pOSCPara->RuleType; // 2015.12.10
		pSoleOSC->sendToFTP			= pOSCPara->FtpUploadSwitch;
		
		pSoleOSC->DrawLineEnable = 1;
		
		
		pSoleOSC->IVALines = 1;
		
		for(i = 0;i < RS_MAX_RULENUM;i++)
		{
			pSoleOSC->RuleRectEnable[i] = pOSCPara->RuleRectEnable[i];
			for(k = 0;k < OSC_RULE_POINTS;k++)
			{
				pSoleOSC->RuleRect[i*OSC_RULE_POINTS+k].x1 = pOSCPara->RuleRect[i*OSC_RULE_POINTS+k].StartX;
				pSoleOSC->RuleRect[i*OSC_RULE_POINTS+k].y1 = pOSCPara->RuleRect[i*OSC_RULE_POINTS+k].StartY;
				pSoleOSC->RuleRect[i*OSC_RULE_POINTS+k].x2 = pOSCPara->RuleRect[i*OSC_RULE_POINTS+k].EndX;
				pSoleOSC->RuleRect[i*OSC_RULE_POINTS+k].y2 = pOSCPara->RuleRect[i*OSC_RULE_POINTS+k].EndY;
			}
		}
		pSoleOSC->StructSize = structSize;
	}
	else
	{
		IpcSysJsonPara::OscParam_t stOSCPara[MAX_CHN_NUM],stOSCParaOld[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OSC, stOSCPara);
		rs_memcpy_s(stOSCParaOld,sizeof(IpcSysJsonPara::OscParam_t),stOSCPara,MAX_CHN_NUM*sizeof(IpcSysJsonPara::OscParam_t));

		for(j = 0; j < MAX_CHN_NUM; j++)
		{
			//if(CHK_BIT_UNINT(&pSoleOSC->ChannelMask, j))
			{
				if(u32ParseSize < structSize)
				{
					RSNet_SoleGoodsLostLegacy_t tmpSoleOSC; // 2016.03.22
					GoodsLostLegacyParamAdapter(&tmpSoleOSC,i, ParamToNet, 0);
					rs_memcpy_s((RS_S8*)pSoleOSC+u32ParseSize, structSize-u32ParseSize, (RS_S8*)&tmpSoleOSC+u32ParseSize, structSize-u32ParseSize);
				}
				#ifdef _SDK_SC338Q_64M_
				if(pSoleOSC->ChnSwitch && judgeVirtualframeOpen(0))
				{
					return -1;
				}
				#endif
				stOSCPara[j].ChnSwitch 			= pSoleOSC->ChnSwitch;
				stOSCPara[j].AlarmOutTime 		= pSoleOSC->AlarmOutTime;
				stOSCPara[j].RecordDelayTime 	= pSoleOSC->RecordDelayTime;
				stOSCPara[j].AlarmOutManager 	= pSoleOSC->AlarmOutManager[0];
				stOSCPara[j].EmailLink 			= pSoleOSC->SendEmail;
				stOSCPara[j].RecordSwitch 		= pSoleOSC->Record;
				stOSCPara[j].IVALines		= pSoleOSC->IVALines;
				stOSCPara[j].DrawLineEnable		= pSoleOSC->DrawLineEnable;
				stOSCPara[j].RuleSwitch 		= pSoleOSC->RuleSwitch;
//				stOSCPara[j].RuleType 			= pSoleOSC->RuleType;
				stOSCPara[j].Scene 				= pSoleOSC->RuleScene;
				stOSCPara[j].Sensitive 			= pSoleOSC->Sensitive;
				stOSCPara[j].RuleType 	    	= pSoleOSC->NewRuleType; // 2015.12.10
				stOSCPara[j].FtpUploadSwitch	= pSoleOSC->sendToFTP;
				for(i = 0; i < RS_MAX_RULENUM; i++)
				{
					stOSCPara[j].RuleRectEnable[i] = pSoleOSC->RuleRectEnable[i];
					for(k = 0; k < OSC_RULE_POINTS; k++)
					{
						stOSCPara[j].RuleRect[i*OSC_RULE_POINTS+k].StartX = pSoleOSC->RuleRect[i*OSC_RULE_POINTS+k].x1;
						stOSCPara[j].RuleRect[i*OSC_RULE_POINTS+k].StartY = pSoleOSC->RuleRect[i*OSC_RULE_POINTS+k].y1;
						stOSCPara[j].RuleRect[i*OSC_RULE_POINTS+k].EndX   = pSoleOSC->RuleRect[i*OSC_RULE_POINTS+k].x2;
						stOSCPara[j].RuleRect[i*OSC_RULE_POINTS+k].EndY   = pSoleOSC->RuleRect[i*OSC_RULE_POINTS+k].y2;

						if (stOSCPara[j].RuleRect[i*OSC_RULE_POINTS+k].StartX + stOSCPara[j].RuleRect[i*OSC_RULE_POINTS+k].StartY +
							stOSCPara[j].RuleRect[i*OSC_RULE_POINTS+k].EndX + stOSCPara[j].RuleRect[i*OSC_RULE_POINTS+k].EndY > 0)
						{ 
							if (stOSCPara[j].RuleRect[i*OSC_RULE_POINTS+k].StartX == 0 && stOSCPara[j].RuleRect[i*OSC_RULE_POINTS+k].StartY == 0)
							{
								stOSCPara[j].RuleRect[i*OSC_RULE_POINTS+k].StartX = 1;
								stOSCPara[j].RuleRect[i*OSC_RULE_POINTS+k].StartY = 1;
							}
							else if (stOSCPara[j].RuleRect[i*OSC_RULE_POINTS+k].EndX == 0 && stOSCPara[j].RuleRect[i*OSC_RULE_POINTS+k].EndY == 0)
							{
								stOSCPara[j].RuleRect[i*OSC_RULE_POINTS+k].EndX = 1;
								stOSCPara[j].RuleRect[i*OSC_RULE_POINTS+k].EndY = 1;
							}
						}

					}
				}
				if( j == MAX_CHN_NUM-1)
				{
					//const IpcSysJsonPara::IntManageParam_t* pIntManagePara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::IntManageParam_t>(IpcSysJsonPara::TYPE_LIVE_INT_MANAGE);
					const IpcSysJsonPara::IntManageParam_t* pIntManagePara = NULL;
					GetStructPtrM(pIntManagePara, IpcSysJsonPara::IntManageParam_t, IpcSysJsonPara::TYPE_LIVE_INT_MANAGE);
					if(stOSCPara->ChnSwitch != stOSCParaOld->ChnSwitch && stOSCPara->ChnSwitch == 1)
					{
						std::map<int, int> mapMutualType = CIntelligent::Instance()->CheckMutualType(j, E_INT_CONTROL_SOD);
                        if(mapMutualType.size())
                        {
                            DEBUG("\e[1;33;41m Illegal Operation, aganist the intelligent mutual exclusion !\e[0m");
                            return -1;
                        }

						if(SensorConfig::Instance()->checkSensorCfg(0)->sensorType == SENSOR_IMX307_2M)
						{
							//const IpcSysJsonPara::CameraParam_t* pCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
							const IpcSysJsonPara::CameraParam_t* pCamera = NULL;
							GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

							IpcSysJsonPara::MainStreamParam_t mainStreamParam[MAX_CHN_NUM],mainStreamParamBp[MAX_CHN_NUM];
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam);
							rs_memcpy_s(mainStreamParamBp,sizeof(mainStreamParam),mainStreamParam,sizeof(mainStreamParam));
							if((pCamera->FlickerCtrl == 1 && mainStreamParam->Fps > 30) || (pCamera->FlickerCtrl == 0 && mainStreamParam->Fps > 25))
							{
								mainStreamParam->Fps = pCamera->FlickerCtrl ? 30 : 25;
								SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam, false);
								RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp, mainStreamParam);
							}

							IpcSysJsonPara::SubStreamParam_t subStreamParam[MAX_CHN_NUM], subStreamParamBp[MAX_CHN_NUM];
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam);
							rs_memcpy_s(subStreamParamBp,sizeof(subStreamParam),subStreamParam,sizeof(subStreamParam));
							if((pCamera->FlickerCtrl == 1 && subStreamParam->Fps > 30) || (pCamera->FlickerCtrl == 0 && subStreamParam->Fps > 25))
							{
								subStreamParam->Fps = pCamera->FlickerCtrl ? 30 : 25;
								SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam, false);
								RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParamBp, subStreamParam);
							}

							IpcSysJsonPara::MobileStreamParam_t mobileStreamParam[MAX_CHN_NUM], mobileStreamParamBp[MAX_CHN_NUM];
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam);
							rs_memcpy_s(mobileStreamParamBp,sizeof(mobileStreamParam),mobileStreamParam,sizeof(mobileStreamParam));
							if((pCamera->FlickerCtrl == 1 && mobileStreamParam->Fps > 30) || (pCamera->FlickerCtrl == 0 && mobileStreamParam->Fps > 25))
							{
								mobileStreamParam->Fps = pCamera->FlickerCtrl ? 30 : 25;
								SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam, false);
								RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParamBp, mobileStreamParam);
							}
						}
					}

					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OSC, stOSCPara, true);
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_OSC,&stOSCParaOld, &stOSCPara);
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OSC, stOSCPara, false);
				}
			}
		}

	}
#endif

	return 0;
}


RS_S32 RsPrivate::PerimeterLineParamAdapter(RS_VOID *pSolePerimeterLine, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 u32ParseSize)
{
	DEBUG("OK");

#if 0
	if(!pSolePerimeterLine || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}
	RSNet_SolePerimeterLine_t *pSolePEALine = (RSNet_SolePerimeterLine_t *)pSolePerimeterLine;

	RS_S32 i = 0, j = 0, k = 0;
	RS_U32 structSize = sizeof(RSNet_SolePerimeterLine_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::PerimeterLineParam_t* pPEAPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PerimeterLineParam_t>(IpcSysJsonPara::TYPE_ALARM_PEA_LINE);
		const IpcSysJsonPara::PerimeterLineParam_t* pPEAPara = NULL;
		GetStructPtrM(pPEAPara, IpcSysJsonPara::PerimeterLineParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_LINE);

		pSolePEALine->ChnSwitch			= pPEAPara->ChnSwitch;
		pSolePEALine->AlarmOutTime		= pPEAPara->AlarmOutTime;
		pSolePEALine->RecordDelayTime	= pPEAPara->RecordDelayTime;
		pSolePEALine->AlarmOutManager[0]= pPEAPara->AlarmOutManager;
		pSolePEALine->SendEmail			= pPEAPara->EmailLink;
		pSolePEALine->Record			= pPEAPara->RecordSwitch;
		pSolePEALine->ShowMessage		= 1;

		pSolePEALine->RuleSwitch		= pPEAPara->RuleSwitch;
//		pSolePEALine->RuleType			= pPEAPara->RuleType;
//		pSolePEALine->LineTwoWay		= pPEAPara->LineTwoWay;
		pSolePEALine->RuleScene			= pPEAPara->Scene;
		pSolePEALine->Sensitive			= (pPEAPara->Sensitive - 1)/25;
		pSolePEALine->NewRuleType       = pPEAPara->RuleType; // 2015.12.10
		pSolePEALine->sendToFTP			= pPEAPara->FtpUploadSwitch;
		
		pSolePEALine->DrawLineEnable = 1;
		
		
		pSolePEALine->IVALines = pPEAPara->IVALines;
		
		
		pSolePEALine->IVALines = 1;
		
		for(i = 0;i < RS_MAX_RULENUM;i++)
		{
			for(k = 0;k < PEA_LINE_RULE_POINTS;k++)
			{
				pSolePEALine->RuleLine[i*PEA_LINE_RULE_POINTS+k].x1 = pPEAPara->RuleLine[i*PEA_LINE_RULE_POINTS+k].StartX;
				pSolePEALine->RuleLine[i*PEA_LINE_RULE_POINTS+k].y1 = pPEAPara->RuleLine[i*PEA_LINE_RULE_POINTS+k].StartY;
				pSolePEALine->RuleLine[i*PEA_LINE_RULE_POINTS+k].x2 = pPEAPara->RuleLine[i*PEA_LINE_RULE_POINTS+k].EndX;
				pSolePEALine->RuleLine[i*PEA_LINE_RULE_POINTS+k].y2 = pPEAPara->RuleLine[i*PEA_LINE_RULE_POINTS+k].EndY;
			}
		}
		pSolePEALine->StructSize = structSize;

	}
	else
	{
		IpcSysJsonPara::PerimeterLineParam_t stPEAPara[MAX_CHN_NUM],stPEAParaOld[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stPEAPara);
		rs_memcpy_s(stPEAParaOld,sizeof(IpcSysJsonPara::PerimeterLineParam_t), stPEAPara,MAX_CHN_NUM*sizeof(IpcSysJsonPara::PerimeterLineParam_t));

		for(j = 0; j < MAX_CHN_NUM; j++)
		{
			// if(CHK_BIT_UNINT(&pSolePEALine->ChannelMask, j))
			{
				if(u32ParseSize < structSize)
				{
					RSNet_SolePerimeterLine_t tmpPEA; // 2016.03.22
					PerimeterLineParamAdapter(&tmpPEA,i, ParamToNet, 0);
					rs_memcpy_s((RS_S8*)pSolePEALine+u32ParseSize, structSize-u32ParseSize, (RS_S8*)&tmpPEA+u32ParseSize, structSize-u32ParseSize);
				}
				#ifdef _SDK_SC338Q_64M_
				if(pSolePEALine->ChnSwitch && judgeVirtualframeOpen(0))
				{
					return -1;
				}
				#endif
				stPEAPara[j].ChnSwitch			= pSolePEALine->ChnSwitch;
				stPEAPara[j].AlarmOutTime		= pSolePEALine->AlarmOutTime;
				stPEAPara[j].RecordDelayTime	= pSolePEALine->RecordDelayTime;
				stPEAPara[j].AlarmOutManager = pSolePEALine->AlarmOutManager[0];
				stPEAPara[j].EmailLink			= pSolePEALine->SendEmail;
				stPEAPara[j].RecordSwitch		= pSolePEALine->Record;
				stPEAPara[j].IVALines		    = pSolePEALine->IVALines;
				stPEAPara[j].DrawLineEnable		= pSolePEALine->DrawLineEnable;
				stPEAPara[j].RuleSwitch			= pSolePEALine->RuleSwitch;
//				stPEAPara[j].RuleType			= pSolePEALine->RuleType;
//				stPEAPara[j].LineTwoWay			= pSolePEALine->LineTwoWay;
				stPEAPara[j].Scene				= pSolePEALine->RuleScene;
				stPEAPara[j].Sensitive			= (pSolePEALine->Sensitive+1) * 25;
				
				stPEAPara[j].RuleType 		    = pSolePEALine->NewRuleType; // 2015.12.10
				stPEAPara[j].FtpUploadSwitch	= pSolePEALine->sendToFTP;
				for(i = 0; i < RS_MAX_RULENUM; i++)
				{
					for(k = 0; k < PEA_LINE_RULE_POINTS; k++)
					{
						stPEAPara[j].RuleLine[i*PEA_LINE_RULE_POINTS+k].StartX = pSolePEALine->RuleLine[i*PEA_LINE_RULE_POINTS+k].x1;
						stPEAPara[j].RuleLine[i*PEA_LINE_RULE_POINTS+k].StartY = pSolePEALine->RuleLine[i*PEA_LINE_RULE_POINTS+k].y1;
						stPEAPara[j].RuleLine[i*PEA_LINE_RULE_POINTS+k].EndX   = pSolePEALine->RuleLine[i*PEA_LINE_RULE_POINTS+k].x2;
						stPEAPara[j].RuleLine[i*PEA_LINE_RULE_POINTS+k].EndY   = pSolePEALine->RuleLine[i*PEA_LINE_RULE_POINTS+k].y2;
						if (stPEAPara[j].RuleLine[i*PEA_LINE_RULE_POINTS+k].StartX + stPEAPara[j].RuleLine[i*PEA_LINE_RULE_POINTS+k].StartY +
							stPEAPara[j].RuleLine[i*PEA_LINE_RULE_POINTS+k].EndX + stPEAPara[j].RuleLine[i*PEA_LINE_RULE_POINTS+k].EndY > 0)
						{ 
							if (stPEAPara[j].RuleLine[i*PEA_LINE_RULE_POINTS+k].StartX == 0 && stPEAPara[j].RuleLine[i*PEA_LINE_RULE_POINTS+k].StartY == 0)
							{
								stPEAPara[j].RuleLine[i*PEA_LINE_RULE_POINTS+k].StartX = 1;
								stPEAPara[j].RuleLine[i*PEA_LINE_RULE_POINTS+k].StartY = 1;
							}
							else if (stPEAPara[j].RuleLine[i*PEA_LINE_RULE_POINTS+k].EndX == 0 && stPEAPara[j].RuleLine[i*PEA_LINE_RULE_POINTS+k].EndY == 0)
							{
								stPEAPara[j].RuleLine[i*PEA_LINE_RULE_POINTS+k].EndX = 1;
								stPEAPara[j].RuleLine[i*PEA_LINE_RULE_POINTS+k].EndY = 1;
							}
						}
					}
				}
				if( j == MAX_CHN_NUM-1)
				{
					if(stPEAPara->ChnSwitch != stPEAParaOld->ChnSwitch && stPEAPara->ChnSwitch == 1)
					{
                        std::map<int, int> mapMutualType = CIntelligent::Instance()->CheckMutualType(j, E_INT_CONTROL_PID);
                        if(mapMutualType.size())
                        {
                            DEBUG("\e[1;33;41m Illegal Operation, aganist the intelligent mutual exclusion !\e[0m");
                            return -1;
                        }

						if(SensorConfig::Instance()->checkSensorCfg(0)->sensorType == SENSOR_IMX307_2M)
						{
							//const IpcSysJsonPara::CameraParam_t* pCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
							const IpcSysJsonPara::CameraParam_t* pCamera = NULL;
							GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

							IpcSysJsonPara::MainStreamParam_t mainStreamParam[MAX_CHN_NUM],mainStreamParamBp[MAX_CHN_NUM];
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam);
							rs_memcpy_s(mainStreamParamBp,sizeof(mainStreamParam),mainStreamParam,sizeof(mainStreamParam));
							if((pCamera->FlickerCtrl == 1 && mainStreamParam->Fps > 30) || (pCamera->FlickerCtrl == 0 && mainStreamParam->Fps > 25))
							{
								mainStreamParam->Fps = pCamera->FlickerCtrl ? 30 : 25;
								SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam, false);
								RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp, mainStreamParam);
							}

							IpcSysJsonPara::SubStreamParam_t subStreamParam[MAX_CHN_NUM], subStreamParamBp[MAX_CHN_NUM];
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam);
							rs_memcpy_s(subStreamParamBp,sizeof(subStreamParam),subStreamParam,sizeof(subStreamParam));
							if((pCamera->FlickerCtrl == 1 && subStreamParam->Fps > 30) || (pCamera->FlickerCtrl == 0 && subStreamParam->Fps > 25))
							{
								subStreamParam->Fps = pCamera->FlickerCtrl ? 30 : 25;
								SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam, false);
								RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParamBp, subStreamParam);
							}

							IpcSysJsonPara::MobileStreamParam_t mobileStreamParam[MAX_CHN_NUM], mobileStreamParamBp[MAX_CHN_NUM];
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam);
							rs_memcpy_s(mobileStreamParamBp,sizeof(mobileStreamParam),mobileStreamParam,sizeof(mobileStreamParam));
							if((pCamera->FlickerCtrl == 1 && mobileStreamParam->Fps > 30) || (pCamera->FlickerCtrl == 0 && mobileStreamParam->Fps > 25))
							{
								mobileStreamParam->Fps = pCamera->FlickerCtrl ? 30 : 25;
								SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam, false);
								RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParamBp, mobileStreamParam);
							}
						}
					}
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stPEAPara, true);
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_LINE,&stPEAParaOld,&stPEAPara);
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stPEAPara, false);
				}
			}
		}

	}
#endif
    
    return 0;
}


RS_S32 RsPrivate::PerimeterParamAdapter(RS_VOID *pSolePerimeter, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 u32ParseSize)
{
	DEBUG("OK");
	if(!pSolePerimeter || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}
	RSNet_SolePerimeterLine_t *pSolePEAArea = (RSNet_SolePerimeterLine_t *)pSolePerimeter;

	RS_S32 i = 0, j = 0, k = 0;
	RS_U32 structSize = sizeof(RSNet_SolePerimeterLine_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::PerimeterParam_t* pPEAPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PerimeterParam_t>(IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER);
		const IpcSysJsonPara::PerimeterParam_t* pPEAPara = NULL;
		GetStructPtrM(pPEAPara, IpcSysJsonPara::PerimeterParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER);

		pSolePEAArea->ChnSwitch 		= pPEAPara->ChnSwitch;
		pSolePEAArea->AlarmOutTime		= pPEAPara->AlarmOutTime;
		pSolePEAArea->RecordDelayTime	= pPEAPara->RecordDelayTime;
		pSolePEAArea->AlarmOutManager[0]= pPEAPara->AlarmOutManager;
		pSolePEAArea->SendEmail 		= pPEAPara->EmailLink;
		pSolePEAArea->Record			= pPEAPara->RecordSwitch;
		pSolePEAArea->ShowMessage		= 1;

		pSolePEAArea->RuleSwitch		= pPEAPara->RuleSwitch;
//		pSolePEAArea->RuleType			= pPEAPara->RuleType;
//		pSolePEAArea->LineTwoWay		= pPEAPara->LineTwoWay;
		pSolePEAArea->RuleScene 		= pPEAPara->Scene;
		pSolePEAArea->Sensitive 		= pPEAPara->Sensitive;
		pSolePEAArea->NewRuleType       = pPEAPara->RuleType; // 2015.12.10
		pSolePEAArea->sendToFTP			= pPEAPara->FtpUploadSwitch;
		
		pSolePEAArea->DrawLineEnable = 1;
		
		
		pSolePEAArea->IVALines = 1;
		
		for(i = 0;i < RS_MAX_RULENUM;i++)
		{
			for(k = 0;k < PEA_AREA_RULE_POINTS;k++)
			{
				pSolePEAArea->RuleLine[i*PEA_AREA_RULE_POINTS+k].x1 = pPEAPara->RuleLine[i*PEA_AREA_RULE_POINTS+k].StartX;
				pSolePEAArea->RuleLine[i*PEA_AREA_RULE_POINTS+k].y1 = pPEAPara->RuleLine[i*PEA_AREA_RULE_POINTS+k].StartY;
				pSolePEAArea->RuleLine[i*PEA_AREA_RULE_POINTS+k].x2 = pPEAPara->RuleLine[i*PEA_AREA_RULE_POINTS+k].EndX;
				pSolePEAArea->RuleLine[i*PEA_AREA_RULE_POINTS+k].y2 = pPEAPara->RuleLine[i*PEA_AREA_RULE_POINTS+k].EndY;
			}
		}
		pSolePEAArea->StructSize = structSize;

	}
	else
	{
		IpcSysJsonPara::PerimeterParam_t stPEAPara[MAX_CHN_NUM],stPEAParaOld[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPEAPara);
		rs_memcpy_s(stPEAParaOld,sizeof(IpcSysJsonPara::PerimeterParam_t),stPEAPara,MAX_CHN_NUM*sizeof(IpcSysJsonPara::PerimeterParam_t));

		for(j = 0; j < MAX_CHN_NUM; j++)
		{
			// if(CHK_BIT_UNINT(&pSolePEAArea->ChannelMask, j))
			{
				if(u32ParseSize < structSize)
				{
					RSNet_SolePerimeterLine_t tmpPEA;//2016.03.22
					PerimeterParamAdapter(&tmpPEA,i, ParamToNet, 0);
					rs_memcpy_s((RS_S8*)pSolePEAArea+u32ParseSize, structSize-u32ParseSize, (RS_S8*)&tmpPEA+u32ParseSize, structSize-u32ParseSize);
				}
				#ifdef _SDK_SC338Q_64M_
				if(pSolePEAArea->ChnSwitch && judgeVirtualframeOpen(0))
				{
					return -1;
				}
				#endif
				stPEAPara[j].ChnSwitch			= pSolePEAArea->ChnSwitch;
				stPEAPara[j].AlarmOutTime		= pSolePEAArea->AlarmOutTime;
				stPEAPara[j].RecordDelayTime	= pSolePEAArea->RecordDelayTime;
				stPEAPara[j].AlarmOutManager = pSolePEAArea->AlarmOutManager[0];
				stPEAPara[j].EmailLink			= pSolePEAArea->SendEmail;
				stPEAPara[j].RecordSwitch		= pSolePEAArea->Record;
				stPEAPara[j].IVALines		    = pSolePEAArea->IVALines;
				stPEAPara[j].DrawLineEnable		= pSolePEAArea->DrawLineEnable;
				stPEAPara[j].RuleSwitch 		= pSolePEAArea->RuleSwitch;
//				stPEAPara[j].RuleType			= pSolePEAArea->RuleType;
//				stPEAPara[j].LineTwoWay 		= pSolePEAArea->LineTwoWay;
				stPEAPara[j].Scene				= pSolePEAArea->RuleScene;
				stPEAPara[j].Sensitive			= pSolePEAArea->Sensitive;
				stPEAPara[j].RuleType     	    = pSolePEAArea->NewRuleType; // 2015.12.10
				stPEAPara[j].FtpUploadSwitch	= pSolePEAArea->sendToFTP;
				for(i = 0; i < RS_MAX_RULENUM; i++)
				{
					for(k = 0; k < PEA_AREA_RULE_POINTS; k++)
					{
						stPEAPara[j].RuleLine[i*PEA_AREA_RULE_POINTS+k].StartX = pSolePEAArea->RuleLine[i*PEA_AREA_RULE_POINTS+k].x1;
						stPEAPara[j].RuleLine[i*PEA_AREA_RULE_POINTS+k].StartY = pSolePEAArea->RuleLine[i*PEA_AREA_RULE_POINTS+k].y1;
						stPEAPara[j].RuleLine[i*PEA_AREA_RULE_POINTS+k].EndX   = pSolePEAArea->RuleLine[i*PEA_AREA_RULE_POINTS+k].x2;
						stPEAPara[j].RuleLine[i*PEA_AREA_RULE_POINTS+k].EndY   = pSolePEAArea->RuleLine[i*PEA_AREA_RULE_POINTS+k].y2;
						if (stPEAPara[j].RuleLine[i*PEA_AREA_RULE_POINTS+k].StartX + stPEAPara[j].RuleLine[i*PEA_AREA_RULE_POINTS+k].StartY +
							stPEAPara[j].RuleLine[i*PEA_AREA_RULE_POINTS+k].EndX + stPEAPara[j].RuleLine[i*PEA_AREA_RULE_POINTS+k].EndY > 0)
						{ 
							if (stPEAPara[j].RuleLine[i*PEA_AREA_RULE_POINTS+k].StartX == 0 && stPEAPara[j].RuleLine[i*PEA_AREA_RULE_POINTS+k].StartY == 0)
							{
								stPEAPara[j].RuleLine[i*PEA_AREA_RULE_POINTS+k].StartX = 1;
								stPEAPara[j].RuleLine[i*PEA_AREA_RULE_POINTS+k].StartY = 1;
							}
							else if (stPEAPara[j].RuleLine[i*PEA_AREA_RULE_POINTS+k].EndX == 0 && stPEAPara[j].RuleLine[i*PEA_AREA_RULE_POINTS+k].EndY == 0)
							{
								stPEAPara[j].RuleLine[i*PEA_AREA_RULE_POINTS+k].EndX = 1;
								stPEAPara[j].RuleLine[i*PEA_AREA_RULE_POINTS+k].EndY = 1;
							}
						}

					}
				}
				if( j == MAX_CHN_NUM-1)
				{
					if(stPEAPara->ChnSwitch != stPEAParaOld->ChnSwitch && stPEAPara->ChnSwitch == 1)
					{
                        std::map<int, int> mapMutualType = CIntelligent::Instance()->CheckMutualType(j, E_INT_CONTROL_LCD);
                        if(mapMutualType.size())
                        {
                            DEBUG("\e[1;33;41m Illegal Operation, aganist the intelligent mutual exclusion !\e[0m");
                            return -1;
                        }

						if(ProductType::Instance()->GetProductTypeInfo()->sensorType[s32ChnNO] == SENSOR_IMX307_2M)
						{
							//const IpcSysJsonPara::CameraParam_t* pCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
							const IpcSysJsonPara::CameraParam_t* pCamera = NULL;
							GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

							IpcSysJsonPara::MainStreamParam_t mainStreamParam[MAX_CHN_NUM],mainStreamParamBp[MAX_CHN_NUM];
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam);
							rs_memcpy_s(mainStreamParamBp,sizeof(mainStreamParam),mainStreamParam,sizeof(mainStreamParam));
							if((pCamera->FlickerCtrl == 1 && mainStreamParam->Fps > 30) || (pCamera->FlickerCtrl == 0 && mainStreamParam->Fps > 25))
							{
								mainStreamParam->Fps = pCamera->FlickerCtrl ? 30 : 25;
								SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam, false);
								RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp, mainStreamParam);
							}

							IpcSysJsonPara::SubStreamParam_t subStreamParam[MAX_CHN_NUM], subStreamParamBp[MAX_CHN_NUM];
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam);
							rs_memcpy_s(subStreamParamBp,sizeof(subStreamParam),subStreamParam,sizeof(subStreamParam));
							if((pCamera->FlickerCtrl == 1 && subStreamParam->Fps > 30) || (pCamera->FlickerCtrl == 0 && subStreamParam->Fps > 25))
							{
								subStreamParam->Fps = pCamera->FlickerCtrl ? 30 : 25;
								SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam, false);
								RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParamBp, subStreamParam);
							}

							IpcSysJsonPara::MobileStreamParam_t mobileStreamParam[MAX_CHN_NUM], mobileStreamParamBp[MAX_CHN_NUM];
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam);
							rs_memcpy_s(mobileStreamParamBp,sizeof(mobileStreamParam),mobileStreamParam,sizeof(mobileStreamParam));
							if((pCamera->FlickerCtrl == 1 && mobileStreamParam->Fps > 30) || (pCamera->FlickerCtrl == 0 && mobileStreamParam->Fps > 25))
							{
								mobileStreamParam->Fps = pCamera->FlickerCtrl ? 30 : 25;
								SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam, false);
								RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParamBp, mobileStreamParam);
							}
						}
					}
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPEAPara, true);
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER,&stPEAParaOld,&stPEAPara);
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPEAPara, false);
				}
			}
		}

	}
	return 0;
}

// PD 2016.03.09
RS_S32 RsPrivate::IntPdParamAdapter(RS_VOID *pSoleIntHD, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 u32ParseSize)
{
	DEBUG("OK");
	if(!pSoleIntHD || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}
	RSNet_SoleIntHumanFace_t *pSolePD = (RSNet_SoleIntHumanFace_t *)pSoleIntHD;

	RS_S32 i=0,j=0,k=0;
	RS_U32 structSize = sizeof(RSNet_SoleIntHumanFace_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::PDFDCCParam_t* pPDPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PDFDCCParam_t>(IpcSysJsonPara::TYPE_ALARM_PD);
		const IpcSysJsonPara::PDFDCCParam_t* pPDPara = NULL;
		GetStructPtrM(pPDPara, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD);

		pSolePD->ChnSwitch    		= pPDPara->ChnSwitch;
		pSolePD->AlarmOutTime 		= pPDPara->AlarmOutTime;
		pSolePD->RecordDelayTime 	= pPDPara->RecordDelayTime;
		pSolePD->AlarmOutManager[0] = pPDPara->AlarmOutManager;

		pSolePD->Record				= pPDPara->RecordSwitch;
		pSolePD->SendEmail			= pPDPara->EmailLink;
		pSolePD->ShowMessage 		= 1;
		pSolePD->RuleScene			= pPDPara->Scene;
		pSolePD->Sensitive			= pPDPara->Sensitive;
		pSolePD->RuleSwitch			= pPDPara->RuleSwitch;
		pSolePD->RuleType			= pPDPara->RuleType;
		pSolePD->sendToFTP			= pPDPara->FtpUploadSwitch;

		
		pSolePD->DrawLineEnable = 1;
		
		
		pSolePD->IVALines = 1;
		
		for(i = 0;i < RS_MAX_RULENUM;i++)
		{
			for(k = 0;k < HD_RULE_POINTS;k++)
			{
				pSolePD->RuleLine[i*HD_RULE_POINTS+k].x1 = pPDPara->RuleLine[i*HD_RULE_POINTS+k].StartX;
				pSolePD->RuleLine[i*HD_RULE_POINTS+k].y1 = pPDPara->RuleLine[i*HD_RULE_POINTS+k].StartY;
				pSolePD->RuleLine[i*HD_RULE_POINTS+k].x2 = pPDPara->RuleLine[i*HD_RULE_POINTS+k].EndX;
				pSolePD->RuleLine[i*HD_RULE_POINTS+k].y2 = pPDPara->RuleLine[i*HD_RULE_POINTS+k].EndY;
			}
		}
		pSolePD->StructSize = structSize;
		pSolePD->SnapInterval= pPDPara->SnapInterval;
		pSolePD->SnapModel = pPDPara->pdfd.SnapModel;
		pSolePD->FaceType = pPDPara->pdfd.FaceType;
		pSolePD->SnapNum = pPDPara->pdfd.SnapFrameNum;
		pSolePD->RollRange = pPDPara->pdfd.RollRange;
		pSolePD->PitchRange = pPDPara->pdfd.PitchRange;
		pSolePD->YawRange = pPDPara->pdfd.YawRange;
		pSolePD->BlurStage = pPDPara->pdfd.BlurStage;
		pSolePD->MinPixel = pPDPara->pdfd.MinPixel;
		pSolePD->RuleKind = pPDPara->pdfd.RuleKind;
		pSolePD->DetectType	= pPDPara->pdfd.DetectType;
		pSolePD->MotionDet = pPDPara->pdfd.MotionDet;
		DEBUG("$$$$$$$(Sensitive,MinPixel,MotionDet) is (%d,%d,%d)********\n",pSolePD->Sensitive,pSolePD->MinPixel,pSolePD->MotionDet);
		DEBUG("\e[33m func:%s line:%d DetectType:%d RuleScene:%d SnapModel:%d snapnum:%d FaceType:%d RollRange:%d PitchRange:%d YawRange:%d BlurStage:%d MinPixel:%d RuleKind:%d\n\e[0m",
		__func__,__LINE__,pSolePD->DetectType,pSolePD->RuleScene,pSolePD->SnapModel,pSolePD->SnapNum,pSolePD->FaceType,pSolePD->RollRange,pSolePD->PitchRange,pSolePD->YawRange,pSolePD->BlurStage, pSolePD->MinPixel,pSolePD->RuleKind);
	}
	else
	{
		IpcSysJsonPara::PDFDCCParam_t stPDPara[MAX_CHN_NUM],stPDParaOld[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PD, stPDPara);
		rs_memcpy_s(stPDParaOld,sizeof(IpcSysJsonPara::PDFDCCParam_t),stPDPara,MAX_CHN_NUM*sizeof(IpcSysJsonPara::PDFDCCParam_t));
		for(j = 0; j < MAX_CHN_NUM; j++)
		{
			// if(CHK_BIT_UNINT(&pSoleHD->ChannelMask, j))
			{
				if(u32ParseSize < structSize)
				{
					RSNet_SoleIntHumanFace_t tmpPD; // 2016.03.22
					IntPdParamAdapter(&tmpPD,i, ParamToNet, 0);
					rs_memcpy_s((RS_S8*)pSolePD+u32ParseSize, structSize-u32ParseSize, (RS_S8*)&tmpPD+u32ParseSize, structSize-u32ParseSize);
				}
				#ifdef _SDK_SC338Q_64M_
				if(pSolePD->ChnSwitch && judgeVirtualframeOpen(0))
				{
					return -1;
				}
				#endif
				stPDPara[j].ChnSwitch			= pSolePD->ChnSwitch;
				stPDPara[j].AlarmOutTime		= pSolePD->AlarmOutTime;
				stPDPara[j].RecordDelayTime		= pSolePD->RecordDelayTime;
				stPDPara[j].AlarmOutManager  = pSolePD->AlarmOutManager[0];

				stPDPara[j].RecordSwitch		= pSolePD->Record;
				stPDPara[j].EmailLink			= pSolePD->SendEmail;
				stPDPara[j].IVALines		    = pSolePD->IVALines;
				stPDPara[j].DrawLineEnable		= pSolePD->DrawLineEnable;
				stPDPara[j].RuleSwitch 			= pSolePD->RuleSwitch;
				stPDPara[j].RuleType			= pSolePD->RuleType;
				stPDPara[j].Scene				= pSolePD->RuleScene;
				stPDPara[j].Sensitive			= pSolePD->Sensitive;
				stPDPara[j].FtpUploadSwitch		= pSolePD->sendToFTP;

				stPDPara[j].pdfd.DetectType		= pSolePD->DetectType;
				stPDPara[j].RuleSwitch 			= pSolePD->RuleSwitch;
				stPDPara[j].RuleType 			= pSolePD->RuleType;
				stPDPara[j].Scene 				= pSolePD->RuleScene;
				stPDPara[j].Sensitive 			= pSolePD->Sensitive;
				stPDPara[j].FtpUploadSwitch		= pSolePD->sendToFTP;
				stPDPara[j].SnapInterval		= pSolePD->SnapInterval;
				stPDPara[j].pdfd.SnapModel 		= pSolePD->SnapModel;
				stPDPara[j].pdfd.SnapFrameNum 	= pSolePD->SnapNum;
				stPDPara[j].pdfd.FaceType 		= pSolePD->FaceType;
				stPDPara[j].pdfd.RollRange 		= pSolePD->RollRange;
				stPDPara[j].pdfd.PitchRange 	= pSolePD->PitchRange;
				stPDPara[j].pdfd.YawRange 		= pSolePD->YawRange;
				stPDPara[j].pdfd.BlurStage 		= pSolePD->BlurStage;
				stPDPara[j].pdfd.MinPixel		= pSolePD->MinPixel;
				stPDPara[j].pdfd.RuleKind		= pSolePD->RuleKind;
				stPDPara[j].pdfd.MotionDet      = pSolePD->MotionDet;
				DEBUG("\e[33m func:%s line:%d	chn:%d DetectType:%d RuleScene:%d snapNum:%d SnapModel:%d FaceType:%d RollRange:%d PitchRange:%d YawRange:%d BlurStage:%d MinPixel:%d RuleKind:%d\n\e[0m",
				__func__,__LINE__,j,pSolePD->DetectType,pSolePD->RuleScene,pSolePD->SnapNum,pSolePD->SnapModel,pSolePD->FaceType,pSolePD->RollRange,pSolePD->PitchRange,pSolePD->YawRange,pSolePD->BlurStage,pSolePD->MinPixel,pSolePD->RuleKind);

				for(i = 0; i < RS_MAX_RULENUM; i++)
				{
					for(k = 0; k < HD_RULE_POINTS; k++)
					{
						stPDPara[j].RuleLine[i*HD_RULE_POINTS+k].StartX = pSolePD->RuleLine[i*HD_RULE_POINTS+k].x1;
						stPDPara[j].RuleLine[i*HD_RULE_POINTS+k].StartY = pSolePD->RuleLine[i*HD_RULE_POINTS+k].y1;
						stPDPara[j].RuleLine[i*HD_RULE_POINTS+k].EndX   = pSolePD->RuleLine[i*HD_RULE_POINTS+k].x2;
						stPDPara[j].RuleLine[i*HD_RULE_POINTS+k].EndY   = pSolePD->RuleLine[i*HD_RULE_POINTS+k].y2;

						if (stPDPara[j].RuleLine[i*HD_RULE_POINTS+k].StartX + stPDPara[j].RuleLine[i*HD_RULE_POINTS+k].StartY +
							stPDPara[j].RuleLine[i*HD_RULE_POINTS+k].EndX + stPDPara[j].RuleLine[i*HD_RULE_POINTS+k].EndY > 0)
						{ 
							if (stPDPara[j].RuleLine[i*HD_RULE_POINTS+k].StartX == 0 && stPDPara[j].RuleLine[i*HD_RULE_POINTS+k].StartY == 0)
							{
								stPDPara[j].RuleLine[i*HD_RULE_POINTS+k].StartX = 1;
								stPDPara[j].RuleLine[i*HD_RULE_POINTS+k].StartY = 1;
							}
							else if (stPDPara[j].RuleLine[i*HD_RULE_POINTS+k].EndX == 0 && stPDPara[j].RuleLine[i*HD_RULE_POINTS+k].EndY == 0)
							{
								stPDPara[j].RuleLine[i*HD_RULE_POINTS+k].EndX = 1;
								stPDPara[j].RuleLine[i*HD_RULE_POINTS+k].EndY = 1;
							}
						}

					}
				}
				
				if( j == MAX_CHN_NUM-1)
				{					
					const IpcSysJsonPara::IntManageParam_t* pIntManagePara = NULL;
					GetStructPtrM(pIntManagePara, IpcSysJsonPara::IntManageParam_t, IpcSysJsonPara::TYPE_LIVE_INT_MANAGE);
					if(stPDPara->ChnSwitch != stPDParaOld->ChnSwitch && stPDPara->ChnSwitch == 1)
					{
                        std::map<int, int> mapMutualType = CIntelligent::Instance()->CheckMutualType(j, E_INT_CONTROL_DLPD);
                        if(mapMutualType.size())
                        {
                            DEBUG("\e[1;33;41m Illegal Operation, aganist the intelligent mutual exclusion !\e[0m");
                            return -1;
                        }

						if(ProductType::Instance()->GetProductTypeInfo()->sensorType[s32ChnNO] == SENSOR_IMX307_2M)
						{
							const IpcSysJsonPara::CameraParam_t* pCamera = NULL;
							GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

							IpcSysJsonPara::MainStreamParam_t mainStreamParam[MAX_CHN_NUM],mainStreamParamBp[MAX_CHN_NUM];
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam);
							rs_memcpy_s(mainStreamParamBp,sizeof(mainStreamParam),mainStreamParam,sizeof(mainStreamParam));
							if((pCamera->FlickerCtrl == 1 && mainStreamParam->Fps > 30) || (pCamera->FlickerCtrl == 0 && mainStreamParam->Fps > 25))
							{
								mainStreamParam->Fps = pCamera->FlickerCtrl ? 30 : 25;
								SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam, false);
								RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp, mainStreamParam);
							}

							IpcSysJsonPara::SubStreamParam_t subStreamParam[MAX_CHN_NUM], subStreamParamBp[MAX_CHN_NUM];
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam);
							rs_memcpy_s(subStreamParamBp,sizeof(subStreamParam),subStreamParam,sizeof(subStreamParam));
							if((pCamera->FlickerCtrl == 1 && subStreamParam->Fps > 30) || (pCamera->FlickerCtrl == 0 && subStreamParam->Fps > 25))
							{
								subStreamParam->Fps = pCamera->FlickerCtrl ? 30 : 25;
								SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam, false);
								RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParamBp, subStreamParam);
							}

							IpcSysJsonPara::MobileStreamParam_t mobileStreamParam[MAX_CHN_NUM], mobileStreamParamBp[MAX_CHN_NUM];
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam);
							rs_memcpy_s(mobileStreamParamBp,sizeof(mobileStreamParam),mobileStreamParam,sizeof(mobileStreamParam));
							if((pCamera->FlickerCtrl == 1 && mobileStreamParam->Fps > 30) || (pCamera->FlickerCtrl == 0 && mobileStreamParam->Fps > 25))
							{
								mobileStreamParam->Fps = pCamera->FlickerCtrl ? 30 : 25;
								SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam, false);
								RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParamBp, mobileStreamParam);
							}
						}
					}
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PD, stPDPara, true);
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PD,&stPDParaOld,&stPDPara);
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PD, stPDPara, false);
				}
			}
		}

	}

	return 0;

}

// FD 2016.03.09
RS_S32 RsPrivate::IntFdParamAdapter(RS_VOID *pSoleIntFD, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 u32ParseSize)
{
	DEBUG("OK");
	if(!pSoleIntFD || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}
	RSNet_SoleIntHumanFace_t *pSoleFD = (RSNet_SoleIntHumanFace_t *)pSoleIntFD;

	RS_S32 i=0,j=0,k=0;
	RS_U32 structSize = sizeof(RSNet_SoleIntHumanFace_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::PDFDCCParam_t* pFDPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PDFDCCParam_t>(IpcSysJsonPara::TYPE_ALARM_FD);
		const IpcSysJsonPara::PDFDCCParam_t* pFDPara = NULL;
		GetStructPtrM(pFDPara, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);
		pSoleFD->ChnSwitch    		= pFDPara->ChnSwitch;
		pSoleFD->AlarmOutTime 		= pFDPara->AlarmOutTime;
		pSoleFD->RecordDelayTime 	= pFDPara->RecordDelayTime;
		pSoleFD->AlarmOutManager[0] = pFDPara->AlarmOutManager;

		pSoleFD->Record				= pFDPara->RecordSwitch;
		pSoleFD->SendEmail			= pFDPara->EmailLink;
		pSoleFD->ShowMessage 		= 1;
		pSoleFD->RuleScene			= pFDPara->Scene;
		pSoleFD->Sensitive			= pFDPara->Sensitive;
		pSoleFD->RuleSwitch			= pFDPara->RuleSwitch;
		pSoleFD->RuleType			= pFDPara->RuleType;
		pSoleFD->SnapInterval		= pFDPara->SnapInterval;

		
		pSoleFD->DrawLineEnable	 = 1;
		
		
		pSoleFD->IVALines	 = 1;
		
		pSoleFD->sendToFTP			= pFDPara->FtpUploadSwitch;
		for(i = 0;i < RS_MAX_RULENUM * 2;i++)
		{
			for(k = 0;k < FD_RULE_POINTS;k++)
			{
				pSoleFD->RuleLine[i*FD_RULE_POINTS+k].x1 = pFDPara->RuleLine[i*FD_RULE_POINTS+k].StartX;
				pSoleFD->RuleLine[i*FD_RULE_POINTS+k].y1 = pFDPara->RuleLine[i*FD_RULE_POINTS+k].StartY;
				pSoleFD->RuleLine[i*FD_RULE_POINTS+k].x2 = pFDPara->RuleLine[i*FD_RULE_POINTS+k].EndX;
				pSoleFD->RuleLine[i*FD_RULE_POINTS+k].y2 = pFDPara->RuleLine[i*FD_RULE_POINTS+k].EndY;
			}
		}

		pSoleFD->StructSize		= structSize;
		pSoleFD->SnapModel 		= pFDPara->pdfd.SnapModel;
		pSoleFD->FaceType 		= pFDPara->pdfd.FaceType;
		pSoleFD->SnapNum 		= pFDPara->pdfd.SnapFrameNum;
		pSoleFD->RollRange 		= pFDPara->pdfd.RollRange;
		pSoleFD->PitchRange 	= pFDPara->pdfd.PitchRange;
		pSoleFD->YawRange 		= pFDPara->pdfd.YawRange;
		pSoleFD->BlurStage 		= pFDPara->pdfd.BlurStage;
		pSoleFD->MinPixel 		= pFDPara->pdfd.MinPixel;
		pSoleFD->RuleKind 		= pFDPara->pdfd.RuleKind;
		pSoleFD->MotionDet 		= pFDPara->pdfd.MotionDet;
		pSoleFD->FaceEnhance 	= pFDPara->FaceEnhance;
		DEBUG("\e[33m func:%s line:%d RuleType:%d RuleScene:%d SnapModel:%d snapnum:%d FaceType:%d RollRange:%d PitchRange:%d YawRange:%d BlurStage:%d MinPixel:%d RuleKind:%d MotionDet:%d FaceEnhance:%d\n\e[0m",
		__func__,__LINE__, pSoleFD->RuleType, pSoleFD->RuleScene,pSoleFD->SnapModel,pSoleFD->SnapNum,pSoleFD->FaceType,pSoleFD->RollRange,pSoleFD->PitchRange,pSoleFD->YawRange,pSoleFD->BlurStage, pSoleFD->MinPixel,pSoleFD->RuleKind, pSoleFD->MotionDet, pSoleFD->FaceEnhance);
	}
	else
	{
		IpcSysJsonPara::PDFDCCParam_t stFDPara[MAX_CHN_NUM], stFDParaOld[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFDPara);
		rs_memcpy_s(stFDParaOld,sizeof(IpcSysJsonPara::PDFDCCParam_t),stFDPara,MAX_CHN_NUM*sizeof(IpcSysJsonPara::PDFDCCParam_t));
		for(j = 0; j < MAX_CHN_NUM; j++)
		{
			//if(CHK_BIT_UNINT(&pSoleFD->ChannelMask, j))
			{
				if(u32ParseSize < structSize)
				{
					RSNet_SoleIntHumanFace_t tmpSoleFD; // 2016.03.22
					IntFdParamAdapter(&tmpSoleFD,i, ParamToNet, 0);
					rs_memcpy_s((RS_S8*)pSoleFD+u32ParseSize, structSize-u32ParseSize, (RS_S8*)&tmpSoleFD+u32ParseSize, structSize-u32ParseSize);
				}
				#ifdef _SDK_SC338Q_64M_
				if(pSoleFD->ChnSwitch && judgeVirtualframeOpen(0))
				{
					return -1;
				}
				#endif
				stFDPara[j].ChnSwitch 			= pSoleFD->ChnSwitch;
				if(stFDPara[j].ChnSwitch == RS_TRUE)
					stFDPara[j].PrivacyAgreement = RS_TRUE;
				stFDPara[j].AlarmOutTime 		= pSoleFD->AlarmOutTime;
				stFDPara[j].RecordDelayTime 	= pSoleFD->RecordDelayTime;
				stFDPara[j].AlarmOutManager  = pSoleFD->AlarmOutManager[0];
				stFDPara[j].IVALines     		= pSoleFD->IVALines;
				stFDPara[j].DrawLineEnable		= pSoleFD->DrawLineEnable;
				stFDPara[j].RecordSwitch 		= pSoleFD->Record;
				stFDPara[j].EmailLink 			= pSoleFD->SendEmail;

				stFDPara[j].RuleSwitch 			= pSoleFD->RuleSwitch;
				stFDPara[j].RuleType 			= pSoleFD->RuleType;
				stFDPara[j].Scene 				= pSoleFD->RuleScene;
				stFDPara[j].Sensitive 			= pSoleFD->Sensitive;
				stFDPara[j].FtpUploadSwitch		= pSoleFD->sendToFTP;
				stFDPara[j].SnapInterval		= pSoleFD->SnapInterval;
				stFDPara[j].pdfd.SnapModel 		= pSoleFD->SnapModel;
				stFDPara[j].pdfd.SnapFrameNum 	= pSoleFD->SnapNum;
				stFDPara[j].pdfd.FaceType 		= pSoleFD->FaceType;
				stFDPara[j].pdfd.RollRange 		= pSoleFD->RollRange;
				stFDPara[j].pdfd.PitchRange 	= pSoleFD->PitchRange;
				stFDPara[j].pdfd.YawRange 		= pSoleFD->YawRange;
				stFDPara[j].pdfd.BlurStage 		= pSoleFD->BlurStage;
				stFDPara[j].pdfd.MinPixel		= pSoleFD->MinPixel;
				stFDPara[j].pdfd.RuleKind		= pSoleFD->RuleKind;
				stFDPara[j].pdfd.MotionDet      = pSoleFD->MotionDet;
				stFDPara[j].FaceEnhance			= pSoleFD->FaceEnhance;
				DEBUG("\e[33m func:%s line:%d	chn:%d RuleType:%d RuleScene:%d snapNum:%d SnapModel:%d FaceType:%d RollRange:%d PitchRange:%d YawRange:%d BlurStage:%d MinPixel:%d RuleKind:%d MotionDet:%d FaceEnhance:%d\n\e[0m",
				__func__,__LINE__,j, pSoleFD->RuleType,pSoleFD->RuleScene,pSoleFD->SnapNum,pSoleFD->SnapModel,pSoleFD->FaceType,pSoleFD->RollRange,pSoleFD->PitchRange,pSoleFD->YawRange,pSoleFD->BlurStage,pSoleFD->MinPixel,pSoleFD->RuleKind, pSoleFD->MotionDet, pSoleFD->FaceEnhance);
				
				for(i = 0; i < RS_MAX_RULENUM * 2; i++)
				{
					for(k = 0; k < FD_RULE_POINTS; k++)
					{
						stFDPara[j].RuleLine[i*FD_RULE_POINTS+k].StartX = pSoleFD->RuleLine[i*FD_RULE_POINTS+k].x1;
						stFDPara[j].RuleLine[i*FD_RULE_POINTS+k].StartY = pSoleFD->RuleLine[i*FD_RULE_POINTS+k].y1;
						stFDPara[j].RuleLine[i*FD_RULE_POINTS+k].EndX	= pSoleFD->RuleLine[i*FD_RULE_POINTS+k].x2;
						stFDPara[j].RuleLine[i*FD_RULE_POINTS+k].EndY	= pSoleFD->RuleLine[i*FD_RULE_POINTS+k].y2;

						if (stFDPara[j].RuleLine[i*FD_RULE_POINTS+k].StartX + stFDPara[j].RuleLine[i*FD_RULE_POINTS+k].StartY +
							stFDPara[j].RuleLine[i*FD_RULE_POINTS+k].EndX + stFDPara[j].RuleLine[i*FD_RULE_POINTS+k].EndY > 0)
						{ 
							if (stFDPara[j].RuleLine[i*FD_RULE_POINTS+k].StartX == 0 && stFDPara[j].RuleLine[i*FD_RULE_POINTS+k].StartY == 0)
							{
								stFDPara[j].RuleLine[i*FD_RULE_POINTS+k].StartX = 1;
								stFDPara[j].RuleLine[i*FD_RULE_POINTS+k].StartY = 1;
							}
							else if (stFDPara[j].RuleLine[i*FD_RULE_POINTS+k].EndX == 0 && stFDPara[j].RuleLine[i*FD_RULE_POINTS+k].EndY == 0)
							{
								stFDPara[j].RuleLine[i*FD_RULE_POINTS+k].EndX = 1;
								stFDPara[j].RuleLine[i*FD_RULE_POINTS+k].EndY = 1;
							}
						}
					}
				}
				

				if(j == MAX_CHN_NUM-1)
				{					
					const IpcSysJsonPara::IntManageParam_t* pIntManagePara = NULL;
					GetStructPtrM(pIntManagePara, IpcSysJsonPara::IntManageParam_t, IpcSysJsonPara::TYPE_LIVE_INT_MANAGE);
					if(stFDPara->ChnSwitch != stFDParaOld->ChnSwitch && stFDPara->ChnSwitch == 1)
					{
                        std::map<int, int> mapMutualType = CIntelligent::Instance()->CheckMutualType(j, E_INT_CONTROL_DLFD);
                        if(mapMutualType.size())
                        {
                            DEBUG("\e[1;33;41m Illegal Operation, aganist the intelligent mutual exclusion !\e[0m");
                            return -1;
                        }

						if(ProductType::Instance()->GetProductTypeInfo()->sensorType[s32ChnNO] == SENSOR_IMX307_2M)
						{
							const IpcSysJsonPara::CameraParam_t* pCamera = NULL;
							GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

							IpcSysJsonPara::MainStreamParam_t mainStreamParam[MAX_CHN_NUM],mainStreamParamBp[MAX_CHN_NUM];
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam);
							rs_memcpy_s(mainStreamParamBp,sizeof(mainStreamParam),mainStreamParam,sizeof(mainStreamParam));
							if((pCamera->FlickerCtrl == 1 && mainStreamParam->Fps > 30) || (pCamera->FlickerCtrl == 0 && mainStreamParam->Fps > 25))
							{
								mainStreamParam->Fps = pCamera->FlickerCtrl ? 30 : 25;
								SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam, false);
								RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp, mainStreamParam);
							}

							IpcSysJsonPara::SubStreamParam_t subStreamParam[MAX_CHN_NUM], subStreamParamBp[MAX_CHN_NUM];
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam);
							rs_memcpy_s(subStreamParamBp,sizeof(subStreamParam),subStreamParam,sizeof(subStreamParam));
							if((pCamera->FlickerCtrl == 1 && subStreamParam->Fps > 30) || (pCamera->FlickerCtrl == 0 && subStreamParam->Fps > 25))
							{
								subStreamParam->Fps = pCamera->FlickerCtrl ? 30 : 25;
								SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam, false);
								RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParamBp, subStreamParam);
							}

							IpcSysJsonPara::MobileStreamParam_t mobileStreamParam[MAX_CHN_NUM], mobileStreamParamBp[MAX_CHN_NUM];
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam);
							rs_memcpy_s(mobileStreamParamBp,sizeof(mobileStreamParam),mobileStreamParam,sizeof(mobileStreamParam));
							if((pCamera->FlickerCtrl == 1 && mobileStreamParam->Fps > 30) || (pCamera->FlickerCtrl == 0 && mobileStreamParam->Fps > 25))
							{
								mobileStreamParam->Fps = pCamera->FlickerCtrl ? 30 : 25;
								SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam, false);
								RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParamBp, mobileStreamParam);
							}
						}
					}
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFDPara, true);
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_FD,&stFDParaOld, &stFDPara);
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFDPara, false);
				}
			}
		}

	}
	return 0;
}

// CC 2016.03.09
RS_S32 RsPrivate::IntCcParamAdapter(RS_VOID *pSoleIntCC, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 u32ParseSize)
{
	DEBUG("OK");
	if(!pSoleIntCC || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}
	RSNet_SoleIntHumanFace_t *pSoleCC = (RSNet_SoleIntHumanFace_t *)pSoleIntCC;

	RS_S32 i = 0, j = 0, k = 0;
	RS_U32 structSize = sizeof(RSNet_SoleIntHumanFace_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::PDFDCCParam_t* pCCPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PDFDCCParam_t>(IpcSysJsonPara::TYPE_ALARM_CC);
		const IpcSysJsonPara::PDFDCCParam_t* pCCPara = NULL;
		GetStructPtrM(pCCPara, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_CC);

		pSoleCC->ChnSwitch    		 = pCCPara->ChnSwitch;
		pSoleCC->AlarmOutTime 		 = pCCPara->AlarmOutTime;
		pSoleCC->RecordDelayTime 	 = pCCPara->RecordDelayTime;
		pSoleCC->AlarmOutManager[0]  = pCCPara->AlarmOutManager;

		pSoleCC->Record			     = pCCPara->RecordSwitch;
		pSoleCC->SendEmail			 = pCCPara->EmailLink;
		pSoleCC->ShowMessage 		 = 1;
		pSoleCC->RuleScene			 = pCCPara->Scene;
		pSoleCC->Sensitive			 = pCCPara->Sensitive;

		pSoleCC->RuleSwitch		     = pCCPara->RuleSwitch;
		pSoleCC->RuleType			 = pCCPara->RuleType;

		pSoleCC->RuleTypeAdd         = pCCPara->RuleTypeAdd; // 2017.11.10
		
		pSoleCC->DrawLineEnable	 = 1;
		
		
		pSoleCC->IVALines	 = 1;
		
		pSoleCC->sendToFTP			 = pCCPara->FtpUploadSwitch;
		for(i = 0;i < RS_MAX_RULENUM;i++)
		{
			for(k = 0;k < CC_RULE_POINTS;k++)
			{
				pSoleCC->RuleLine[i*CC_RULE_POINTS+k].x1 = pCCPara->RuleLine[i*CC_RULE_POINTS+k].StartX;
				pSoleCC->RuleLine[i*CC_RULE_POINTS+k].y1 = pCCPara->RuleLine[i*CC_RULE_POINTS+k].StartY;
				pSoleCC->RuleLine[i*CC_RULE_POINTS+k].x2 = pCCPara->RuleLine[i*CC_RULE_POINTS+k].EndX;
				pSoleCC->RuleLine[i*CC_RULE_POINTS+k].y2 = pCCPara->RuleLine[i*CC_RULE_POINTS+k].EndY;
			}
		}
		pSoleCC->StructSize = structSize;
	}
	else
	{
		IpcSysJsonPara::PDFDCCParam_t stCCPara[MAX_CHN_NUM],stPCCParaOld[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, stCCPara);
		rs_memcpy_s(stPCCParaOld,sizeof(IpcSysJsonPara::PDFDCCParam_t),stCCPara, MAX_CHN_NUM*sizeof(IpcSysJsonPara::PDFDCCParam_t));

		for(j = 0; j < MAX_CHN_NUM; j++)
		{
			// if(CHK_BIT_UNINT(&pSolePCC->ChannelMask, j))
			{
				if(u32ParseSize < structSize)
				{
					RSNet_SoleIntHumanFace_t tmpCC; // 2016.03.22
					IntCcParamAdapter(&tmpCC,i, ParamToNet, 0);
					rs_memcpy_s((RS_S8*)pSoleCC+u32ParseSize, structSize-u32ParseSize, (RS_S8*)&tmpCC+u32ParseSize, structSize-u32ParseSize);
				}
				#ifdef _SDK_SC338Q_64M_
				if(pSoleCC->ChnSwitch && judgeVirtualframeOpen(0))
				{
					return -1;
				}
				#endif
				stCCPara[j].ChnSwitch			= pSoleCC->ChnSwitch;
				stCCPara[j].AlarmOutTime		= pSoleCC->AlarmOutTime;
				stCCPara[j].RecordDelayTime		= pSoleCC->RecordDelayTime;
				stCCPara[j].AlarmOutManager  = pSoleCC->AlarmOutManager[0];
				stCCPara[j].IVALines     		= pSoleCC->IVALines;
				stCCPara[j].DrawLineEnable		= pSoleCC->DrawLineEnable;
				stCCPara[j].RecordSwitch		= pSoleCC->Record;
				stCCPara[j].EmailLink			= pSoleCC->SendEmail;

				stCCPara[j].RuleSwitch 			= pSoleCC->RuleSwitch;
				stCCPara[j].RuleType			= pSoleCC->RuleType;
				stCCPara[j].RuleTypeAdd         = pSoleCC->RuleTypeAdd; // 2017.11.10
				stCCPara[j].Scene				= pSoleCC->RuleScene;
				stCCPara[j].Sensitive			= pSoleCC->Sensitive;
				stCCPara[j].FtpUploadSwitch		= pSoleCC->sendToFTP;
				for(i = 0; i < RS_MAX_RULENUM; i++)
				{
					for(k = 0; k < CC_RULE_POINTS; k++)
					{
						stCCPara[j].RuleLine[i*CC_RULE_POINTS+k].StartX = pSoleCC->RuleLine[i*CC_RULE_POINTS+k].x1;
						stCCPara[j].RuleLine[i*CC_RULE_POINTS+k].StartY = pSoleCC->RuleLine[i*CC_RULE_POINTS+k].y1;
						stCCPara[j].RuleLine[i*CC_RULE_POINTS+k].EndX   = pSoleCC->RuleLine[i*CC_RULE_POINTS+k].x2;
						stCCPara[j].RuleLine[i*CC_RULE_POINTS+k].EndY   = pSoleCC->RuleLine[i*CC_RULE_POINTS+k].y2;

						if (stCCPara[j].RuleLine[i*CC_RULE_POINTS+k].StartX + stCCPara[j].RuleLine[i*CC_RULE_POINTS+k].StartY +
							stCCPara[j].RuleLine[i*CC_RULE_POINTS+k].EndX + stCCPara[j].RuleLine[i*CC_RULE_POINTS+k].EndY > 0)
						{ 
							if (stCCPara[j].RuleLine[i*CC_RULE_POINTS+k].StartX == 0 && stCCPara[j].RuleLine[i*CC_RULE_POINTS+k].StartY == 0)
							{
								stCCPara[j].RuleLine[i*CC_RULE_POINTS+k].StartX = 1;
								stCCPara[j].RuleLine[i*CC_RULE_POINTS+k].StartY = 1;
							}
							else if (stCCPara[j].RuleLine[i*CC_RULE_POINTS+k].EndX == 0 && stCCPara[j].RuleLine[i*CC_RULE_POINTS+k].EndY == 0)
							{
								stCCPara[j].RuleLine[i*CC_RULE_POINTS+k].EndX = 1;
								stCCPara[j].RuleLine[i*CC_RULE_POINTS+k].EndY = 1;
							}
						}

					}
				}
				if( j == MAX_CHN_NUM-1)
				{
					if(stCCPara->ChnSwitch != stPCCParaOld->ChnSwitch && stCCPara->ChnSwitch == 1)
					{
                        std::map<int, int> mapMutualType = CIntelligent::Instance()->CheckMutualType(j, E_INT_CONTROL_CC);
                        if(mapMutualType.size())
                        {
                            DEBUG("\e[1;33;41m Illegal Operation, aganist the intelligent mutual exclusion !\e[0m");
                            return -1;
                        }

						if(ProductType::Instance()->GetProductTypeInfo()->sensorType[s32ChnNO] == SENSOR_IMX307_2M)
						{
							//const IpcSysJsonPara::CameraParam_t* pCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
							const IpcSysJsonPara::CameraParam_t* pCamera = NULL;
							GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

							IpcSysJsonPara::MainStreamParam_t mainStreamParam[MAX_CHN_NUM],mainStreamParamBp[MAX_CHN_NUM];
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam);
							rs_memcpy_s(mainStreamParamBp,sizeof(mainStreamParam),mainStreamParam,sizeof(mainStreamParam));
							if((pCamera->FlickerCtrl == 1 && mainStreamParam->Fps > 30) || (pCamera->FlickerCtrl == 0 && mainStreamParam->Fps > 25))
							{
								mainStreamParam->Fps = pCamera->FlickerCtrl ? 30 : 25;
								SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam, false);
								RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp, mainStreamParam);
							}

							IpcSysJsonPara::SubStreamParam_t subStreamParam[MAX_CHN_NUM], subStreamParamBp[MAX_CHN_NUM];
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam);
							rs_memcpy_s(subStreamParamBp,sizeof(subStreamParam),subStreamParam,sizeof(subStreamParam));
							if((pCamera->FlickerCtrl == 1 && subStreamParam->Fps > 30) || (pCamera->FlickerCtrl == 0 && subStreamParam->Fps > 25))
							{
								subStreamParam->Fps = pCamera->FlickerCtrl ? 30 : 25;
								SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam, false);
								RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParamBp, subStreamParam);
							}

							IpcSysJsonPara::MobileStreamParam_t mobileStreamParam[MAX_CHN_NUM], mobileStreamParamBp[MAX_CHN_NUM];
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam);
							rs_memcpy_s(mobileStreamParamBp,sizeof(mobileStreamParam),mobileStreamParam,sizeof(mobileStreamParam));
							if((pCamera->FlickerCtrl == 1 && mobileStreamParam->Fps > 30) || (pCamera->FlickerCtrl == 0 && mobileStreamParam->Fps > 25))
							{
								mobileStreamParam->Fps = pCamera->FlickerCtrl ? 30 : 25;
								SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam, false);
								RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParamBp, mobileStreamParam);
							}
						}
					}
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, stCCPara, true);
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CC,&stPCCParaOld,&stCCPara);
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, stCCPara, false);
				}
			}
		}

	}

	return 0;

}

#endif
 
#ifndef _SDK_FLASH_8M_
RS_S32 RsPrivate::PlatformParamAdapter(RS_VOID* pPlatformSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("--------------");
	if(!pPlatformSet)
	{
		return -1;
	}
	RSNet_PlatformSet_t *pPlatform = (RSNet_PlatformSet_t *)pPlatformSet;
	RS_U32 structSize = sizeof(RSNet_PlatformSet_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::PlatformParam_t* pPlatformPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PlatformParam_t>(IpcSysJsonPara::TYPE_NETWORK_PLATFORM);
		const IpcSysJsonPara::PlatformParam_t* pPlatformPara = NULL;
		GetStructPtrM(pPlatformPara, IpcSysJsonPara::PlatformParam_t, IpcSysJsonPara::TYPE_NETWORK_PLATFORM);
		rs_memcpy_s(pPlatform->PuID,sizeof(pPlatform->PuID), pPlatformPara->PuID,sizeof(pPlatformPara->PuID));
		rs_memcpy_s(pPlatform->PlatformAddr, sizeof(pPlatform->PlatformAddr), pPlatformPara->PlatformIPAddr,sizeof(pPlatformPara->PlatformIPAddr));
		pPlatform->PlatformPort 	= pPlatformPara->PlatformPort;
		pPlatform->PlatformSelect	= pPlatformPara->PlatformSelect;
		pPlatform->PlatformEnable	= pPlatformPara->PlatformSwitch;
		pPlatform->MediaConType 	= pPlatformPara->MediaConType;
		pPlatform->PlatFormShowTag	= pPlatformPara->PlatformShowTag;
		pPlatform->StructSize		= structSize;
	}
	else
	{
		if(size < structSize)
		{
			RSNet_PlatformSet_t tmpPlatform;
			PlatformParamAdapter(&tmpPlatform, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pPlatform+size, structSize-size, (RS_S8*)&tmpPlatform+size, structSize-size);
		}
		IpcSysJsonPara::PlatformParam_t PlatformParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_PLATFORM, PlatformParam);
		rs_memcpy_s(PlatformParam.PuID, sizeof(PlatformParam.PuID), pPlatform->PuID,sizeof(PlatformParam.PuID));
		rs_memcpy_s(PlatformParam.PlatformIPAddr,sizeof(PlatformParam.PlatformIPAddr),pPlatform->PlatformAddr,sizeof(PlatformParam.PlatformIPAddr));
		PlatformParam.PlatformPort		= pPlatform->PlatformPort;
		PlatformParam.PlatformSelect	= pPlatform->PlatformSelect;
		PlatformParam.PlatformSwitch	= pPlatform->PlatformEnable;
		PlatformParam.MediaConType		= pPlatform->MediaConType;
		PlatformParam.PlatformShowTag	= pPlatform->PlatFormShowTag;
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_PLATFORM, PlatformParam, true);
	}

	return 0;
}

RS_S32 RsPrivate::NewIpFilterParamAdapter(VOID *pvIPFilter, BOOL bDirection, U32 u32ParseSize)
{
	DEBUG("OK");
	if(!pvIPFilter)
	{
		return -1;
	}
	
    RSNet_NetworkIPFilter_t *pstIPFilterSet = (RSNet_NetworkIPFilter_t *)pvIPFilter;
    if (bDirection == ParamToNet)
    {
		//const IpcSysJsonPara::NewIPFilterParam_t* pstNewIPFilter = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewIPFilterParam_t>(IpcSysJsonPara::TYPE_NETWORK_IPFILTER_NEW);
		const IpcSysJsonPara::NewIPFilterParam_t* pstNewIPFilter = NULL;
		GetStructPtrM(pstNewIPFilter, IpcSysJsonPara::NewIPFilterParam_t, IpcSysJsonPara::TYPE_NETWORK_IPFILTER_NEW);
        pstIPFilterSet->EnableIPFilter = pstNewIPFilter->EnableIPFilter;
        pstIPFilterSet->ChooseIPFilter = pstNewIPFilter->ChooseIPFilter;
        pstIPFilterSet->RestrictedType = pstNewIPFilter->RestrictedType;
        pstIPFilterSet->BlacklistCount = pstNewIPFilter->BlacklistCount;
        pstIPFilterSet->WhitelistCount = pstNewIPFilter->WhitelistCount;
        rs_memcpy_s(pstIPFilterSet->Whitelist, sizeof(pstIPFilterSet->Whitelist), pstNewIPFilter->Whitelist, sizeof(pstIPFilterSet->Whitelist));
        rs_memcpy_s(pstIPFilterSet->Blacklist, sizeof(pstIPFilterSet->Blacklist), pstNewIPFilter->Blacklist, sizeof(pstIPFilterSet->Blacklist));
		pstIPFilterSet->StructSize = sizeof(RSNet_NetworkIPFilter_t);
	}
    else /*NetToParam*/
    {
        if (u32ParseSize < sizeof(RSNet_NetworkIPFilter_t))
        {
			RSNet_NetworkIPFilter_t stmpIPFilterSet;
            NewIpFilterParamAdapter( &stmpIPFilterSet, 0, ParamToNet);
            rs_memcpy_s(((RS_S8 *)pstIPFilterSet + u32ParseSize), (sizeof(RSNet_NetworkIPFilter_t) - u32ParseSize), ((RS_S8 *)&stmpIPFilterSet + u32ParseSize),\
                    (sizeof(RSNet_NetworkIPFilter_t) - u32ParseSize));
        }
		IpcSysJsonPara::NewIPFilterParam_t stNewIPFilterParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPFILTER_NEW, stNewIPFilterParam);

        stNewIPFilterParam.EnableIPFilter = pstIPFilterSet->EnableIPFilter;
      	stNewIPFilterParam.ChooseIPFilter = pstIPFilterSet->ChooseIPFilter;
       	stNewIPFilterParam.RestrictedType = pstIPFilterSet->RestrictedType;
        stNewIPFilterParam.BlacklistCount = pstIPFilterSet->BlacklistCount;
        stNewIPFilterParam.WhitelistCount = pstIPFilterSet->WhitelistCount;
		//if(pstIPFilterSet->Whitelist !=NULL)
       	 	//rs_memcpy_s(stNewIPFilterParam.Whitelist, sizeof(pstIPFilterSet->Whitelist), pstIPFilterSet->Whitelist, sizeof(pstIPFilterSet->Whitelist));
		//if(pstIPFilterSet->Blacklist !=NULL)
			//rs_memcpy_s(stNewIPFilterParam.Blacklist, sizeof(pstIPFilterSet->Blacklist), pstIPFilterSet->Blacklist, sizeof(pstIPFilterSet->Blacklist));
		if(pstIPFilterSet->WhitelistCount > 0)
		{
			for(RS_U32 i = 0; i < pstIPFilterSet->WhitelistCount; i++)
			{
					stNewIPFilterParam.Whitelist[i].IPType = pstIPFilterSet->Whitelist[i].IPType;
					rs_memcpy_s(stNewIPFilterParam.Whitelist[i].StartIPAddress, sizeof(pstIPFilterSet->Whitelist[i].StratIPAddress), pstIPFilterSet->Whitelist[i].StratIPAddress, sizeof(pstIPFilterSet->Whitelist[i].StratIPAddress));
                    rs_memcpy_s(stNewIPFilterParam.Whitelist[i].EndIPAddress, sizeof(pstIPFilterSet->Whitelist[i].EndIPAddress),pstIPFilterSet->Whitelist[i].EndIPAddress, sizeof(pstIPFilterSet->Whitelist[i].EndIPAddress));
			}
		}
		if(pstIPFilterSet->BlacklistCount > 0)
		{
			for(RS_U32 i = 0; i < pstIPFilterSet->BlacklistCount; i++)
			{
					stNewIPFilterParam.Blacklist[i].IPType = pstIPFilterSet->Blacklist[i].IPType;
					rs_memcpy_s(stNewIPFilterParam.Blacklist[i].StartIPAddress, sizeof(pstIPFilterSet->Blacklist[i].StratIPAddress), pstIPFilterSet->Blacklist[i].StratIPAddress, sizeof(pstIPFilterSet->Blacklist[i].StratIPAddress));
                    rs_memcpy_s(stNewIPFilterParam.Blacklist[i].EndIPAddress, sizeof(pstIPFilterSet->Blacklist[i].EndIPAddress),pstIPFilterSet->Blacklist[i].EndIPAddress, sizeof(pstIPFilterSet->Blacklist[i].EndIPAddress));
			}
		}
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPFILTER_NEW, stNewIPFilterParam, true);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_IPFILTER_NEW, &stNewIPFilterParam, &stNewIPFilterParam);
	}
    return 0;
}
#endif

RS_BOOL ExchangeIRCutSchedule(TimeSet_t &StartTime, TimeSet_t &EndTime)
{
#if 0
	RS_U8 u8IRCutScheduleValue[8][48] = {0};

	RS_U8 u8StartHalfHour = 0, u8EndHalfHour = 0;

	u8StartHalfHour = StartTime.Hour * 2;
	u8StartHalfHour += (StartTime.Minute / 30) ? 1 : 0;			
	u8StartHalfHour += ((StartTime.Minute % 30) > 15) ? 1 : 0;	

	u8EndHalfHour = EndTime.Hour * 2;
	u8EndHalfHour += (EndTime.Minute / 30) ? 1 : 0;			
	u8EndHalfHour += ((EndTime.Minute % 30) > 15) ? 1 : 0;	

	StartTime.Hour = u8StartHalfHour / 2;
	StartTime.Minute = (u8StartHalfHour % 2) ? 30 : 0;

	EndTime.Hour = u8EndHalfHour / 2;
	EndTime.Minute = (u8EndHalfHour % 2) ? 30 : 0;

	for(RS_U32 day = IpcSysJsonPara::WK_SUN; day < IpcSysJsonPara::WK_MAX; day++)
	{
		for(RS_U32 halfhour = 0; halfhour < 48; halfhour++)
		{
			
			if((StartTime.Hour * 60 + StartTime.Minute) > (EndTime.Hour * 60 + EndTime.Minute))
			{
				if((halfhour >= u8EndHalfHour) && (halfhour < u8StartHalfHour))
				{
					u8IRCutScheduleValue[day][halfhour] = 1;
				}
				else
				{
					u8IRCutScheduleValue[day][halfhour] = 0;
				}
			}
			else
			{
				if((halfhour >= u8StartHalfHour) && (halfhour < u8EndHalfHour))
				{
					u8IRCutScheduleValue[day][halfhour] = 0;
				}
				else
				{
					u8IRCutScheduleValue[day][halfhour] = 1;
				}
			}
		}
	}

	pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_IRCUT_MODE, u8IRCutScheduleValue, 0);
#endif
	return RS_TRUE;
}

RS_S32 RsPrivate::IPCImageParamAdapter(RS_VOID *pSoleIPCImageSet, RS_S32 s32ChnNo, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
#if 0
	if(!pSoleIPCImageSet || (s32ChnNo < 0 || s32ChnNo >= MAX_CHN_NUM))
	{
		return -1;
	}
	
	RSNetNew_CameraSet_t *pSoleImageSet = (RSNetNew_CameraSet_t *)pSoleIPCImageSet;
    const SensorCfg_t* pstSensorCfg = SensorConfig::Instance()->checkSensorCfg(s32ChnNo);
	RS_U32 structSize = sizeof(RSNetNew_CameraSet_t);
	
	 
	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::CameraParam_t* pstCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
		GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

		pSoleImageSet->BackLightLevel	= pstCamera[s32ChnNo].BackLightLevelBp;
		pSoleImageSet->BackLightMode	= pstCamera[s32ChnNo].BackLightSwitch;
		pSoleImageSet->BackLightZone	= pstCamera[s32ChnNo].BackLightZone;
		pSoleImageSet->Bgain            = pstCamera[s32ChnNo].Bgain;
		pSoleImageSet->DwdrMode         = pstCamera[s32ChnNo].DwdrMode;
		pSoleImageSet->DwdrStrength     = pstCamera[s32ChnNo].DwdrStrength;
		pSoleImageSet->eShutterSpeed    = pstCamera[s32ChnNo].ShutterSpeed;
		pSoleImageSet->FlickerCtrl      = pstCamera[s32ChnNo].FlickerCtrl;
		pSoleImageSet->Flip             = pstCamera[s32ChnNo].Flip;
		pSoleImageSet->GainControlMode  = pstCamera[s32ChnNo].GainControlMode;
		pSoleImageSet->Ggain            = pstCamera[s32ChnNo].Ggain;
		pSoleImageSet->IRCutDelay       = pstCamera[s32ChnNo].IRCutDelay;
		pSoleImageSet->IRCutMode        = pstCamera[s32ChnNo].IRCutMode;
		pSoleImageSet->IRCutSensitive   = pstCamera[s32ChnNo].IRCutSensitive;
		pSoleImageSet->IRFuncType       = pstCamera[s32ChnNo].IRFuncType;
		pSoleImageSet->Mirror           = pstCamera[s32ChnNo].Mirror;
		pSoleImageSet->R3dnrMode        = pstCamera[s32ChnNo].R3dnrMode;
		pSoleImageSet->R3dnrThreshTarget= pstCamera[s32ChnNo].R3dnrThreshTarget;
		pSoleImageSet->Rgain            = pstCamera[s32ChnNo].Rgain;
		if(pIpcJParmManage().getFuncSwitch()->IsNeedFlip == RS_TRUE)
		{
			pSoleImageSet->Rotate           = (pstCamera[s32ChnNo].Rotate + 2 ) % 4;   
		}
		else
		{
			pSoleImageSet->Rotate           = pstCamera[s32ChnNo].Rotate;
		}
		pSoleImageSet->ShutterMode      = pstCamera[s32ChnNo].ShutterMode;
		pSoleImageSet->WBMode           = pstCamera[s32ChnNo].WBMode;
		pSoleImageSet->DefogMode        = pstCamera[s32ChnNo].DefogMode;
		pSoleImageSet->DefogStrength    = pstCamera[s32ChnNo].DefogStrength;
		pSoleImageSet->IRISMode      	= pstCamera[s32ChnNo].IRISEnable;
		pSoleImageSet->autofocus		= pstCamera[s32ChnNo].AutoFocusSwitch;
		pSoleImageSet->AgcMode			= pIpcJParmManage().getFuncSwitch()->AGCSliderEnable;
		pSoleImageSet->BackLightLevelCheck = pIpcJParmManage().getFuncSwitch()->BLCSliderEnable;	// new backlight level is from 1 to 15
		pSoleImageSet->StartTime.Hour	= pstCamera[s32ChnNo].StartTime.Hour;
		pSoleImageSet->StartTime.Minute = pstCamera[s32ChnNo].StartTime.Minute;
		pSoleImageSet->EndTime.Hour 	= pstCamera[s32ChnNo].EndTime.Hour;
		pSoleImageSet->EndTime.Minute	= pstCamera[s32ChnNo].EndTime.Minute;
		pSoleImageSet->IRLEDStrength	= pstCamera[s32ChnNo].IRLEDStrength;
		pSoleImageSet->IRLEDStrengthEx	= pstCamera[s32ChnNo].IRLEDStrengthEx;
		pSoleImageSet->WDRFlag          = (pstSensorCfg->bNeedSetViWdr) ? 0:1;
		pSoleImageSet->HLCStrength		= pstCamera[s32ChnNo].HLCStrength;
		pSoleImageSet->HLCSwitch		= pstCamera[s32ChnNo].HLCSwitch;

		if(pIpcJParmManage().getFuncSwitch()->SupportPIRIS)
		{
			pSoleImageSet->ShutterSpeedMax	= pstCamera[s32ChnNo].ShutterSpeedMax;
			pSoleImageSet->ShutterSpeedMin	= pstCamera[s32ChnNo].ShutterSpeedMin;
			pSoleImageSet->IrisValue		= pstCamera[s32ChnNo].IrisValue;
			pSoleImageSet->IrisMax			= pstCamera[s32ChnNo].IrisMax;
			pSoleImageSet->IrisMin			= pstCamera[s32ChnNo].IrisMin;
		}
		
		if(pstCamera[s32ChnNo].LEDEnable == 4)
		{
			pSoleImageSet->LEDEnable =0;
		}
		else if(pstCamera[s32ChnNo].LEDEnable == 3)
		{
			pSoleImageSet->LEDEnable = 1;
		}
		else if(pstCamera[s32ChnNo].LEDEnable == 5)
		{
			pSoleImageSet->LEDEnable = 3;
		}
		else
		{
			pSoleImageSet->LEDEnable = 2;
		}

	#ifdef SUPPORT_PWM_IRLED_CONTROL
		if(pIpcJParmManage().getFuncSwitch()->LEDType == 2)
		{
			pSoleImageSet->IRLEDNum = 2;
		}
		else
		{
			pSoleImageSet->IRLEDNum = 1;
		}
	#endif
		
		pSoleImageSet->AntiShakeEnable    = pstCamera[s32ChnNo].AntiShakeEnable;
		pSoleImageSet->AntiShakeLevel     = pstCamera[s32ChnNo].AntiShakeLevel;
		pSoleImageSet->ChannelMask      = (1 << s32ChnNo);
		pSoleImageSet->StructSize       = structSize;
#if 0
		DEBUG("++++++++++++++get+++++++++++++ DwdrMode = %d", pSoleImageSet->DwdrMode);
		DEBUG("++++++++++++++get+++++++++++++ FlickerCtrl = %d", pCamera[s32ChnNo].FlickerCtrl);
		DEBUG("++++++++++++get+++++++++++++++ ShutterSpeed = %d", pCamera[s32ChnNo].ShutterSpeed);
#endif
	}
	else
	{
		 
		bool isWDRorDWDR = (SensorConfig::Instance()->checkSensorCfg(s32ChnNo)->bNeedSetViWdr) ? true : false;	//true:use wdr, false:use dwdr

		if(isWDRorDWDR && (pSoleImageSet->DwdrMode == 1) && \
			((pSoleImageSet->eShutterSpeed == 0) || (pSoleImageSet->eShutterSpeed == 1) || (pSoleImageSet->eShutterSpeed == 2)))
		{
			DEBUG("WDR and shutter_speed are mutually exclusive!");
			return -1;
		}
	
		IpcSysJsonPara::CameraParam_t  camera[MAX_CHN_NUM], cameraBp[MAX_CHN_NUM];
		IpcSysJsonPara::CameraParam_t  camera_night[MAX_CHN_NUM], cameraBp_night[MAX_CHN_NUM];
		rs_memset_s(camera, sizeof(camera), 0, sizeof(camera));
		rs_memset_s(cameraBp, sizeof(cameraBp), 0, sizeof(cameraBp));
		rs_memset_s(camera_night, sizeof(camera_night), 0, sizeof(camera_night));
		rs_memset_s(cameraBp_night, sizeof(cameraBp_night), 0, sizeof(cameraBp_night));
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, camera);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, camera_night);
		rs_memcpy_s(cameraBp, sizeof(camera), camera, sizeof(camera));
		rs_memcpy_s(cameraBp_night, sizeof(camera_night), camera_night, sizeof(camera_night));
				
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(CHK_BIT_UNINT(&pSoleImageSet->ChannelMask, i))
			{
				if(size < structSize)
				{
					RSNetNew_CameraSet_t tmpImageSet;
					IPCImageParamAdapter(&tmpImageSet, i, ParamToNet, 0);
					rs_memcpy_s((RS_S8*)pSoleImageSet+size, structSize-size, (RS_S8*)&tmpImageSet+size, structSize-size);
				}

				if(pSoleImageSet->LEDEnable == 0)
				{
					camera[i].LEDEnable = 4;
				}
				else if(pSoleImageSet->LEDEnable == 1)
				{
					camera[i].LEDEnable = 3;
				}
				else if(pSoleImageSet->LEDEnable == 3)
				{
					camera[i].LEDEnable = 5;
				}
				else
				{
					camera[i].LEDEnable = 2;
				}

				 
				if((pIpcJParmManage().getFuncSwitch()->SupportFullColorMode) && (cameraBp[i].ImageSetting == 0))
				{
					if((pSoleImageSet->IRCutMode != cameraBp[i].IRCutMode) || (pSoleImageSet->IRCutDelay != cameraBp[i].IRCutDelay) || \
						(camera[i].LEDEnable != cameraBp[i].LEDEnable) || (pSoleImageSet->IRLEDStrength != cameraBp[i].IRLEDStrength) || \
						(pSoleImageSet->IRLEDStrengthEx != cameraBp[i].IRLEDStrengthEx) || (pSoleImageSet->StartTime.Hour != cameraBp[i].StartTime.Hour) || \
						(pSoleImageSet->StartTime.Minute != cameraBp[i].StartTime.Minute) || (pSoleImageSet->EndTime.Hour != cameraBp[i].EndTime.Hour) || \
						(pSoleImageSet->EndTime.Minute != cameraBp[i].EndTime.Minute))
					{
						return -1;
					}
				}

				if(pSoleImageSet->BackLightLevel > 15)
				{
					camera[i].BackLightLevel	= 15;
					camera[i].BackLightLevelBp	= 15;
				}
				else if(pSoleImageSet->BackLightLevel < 1)
				{
					if(pSoleImageSet->BackLightLevelCheck)
					{
						camera[i].BackLightLevel	= 1;
						camera[i].BackLightLevelBp	= 1;
					}
					else
					{
						camera[i].BackLightLevel	= 0;
						camera[i].BackLightLevelBp	= 0;
					}
				}
				else
				{
					camera[i].BackLightLevel	= pSoleImageSet->BackLightLevel;
					camera[i].BackLightLevelBp	= pSoleImageSet->BackLightLevel;
				}

				camera[i].AntiShakeLevel	= pSoleImageSet->AntiShakeLevel;
				camera[i].AntiShakeEnable 	= pSoleImageSet->AntiShakeEnable;
				camera[i].BackLightSwitch	= pSoleImageSet->BackLightMode;
				camera[i].BackLightZone 	= pSoleImageSet->BackLightZone;
				camera[i].Bgain			    = pSoleImageSet->Bgain;
				camera[i].DwdrMode 		    = pSoleImageSet->DwdrMode;
				camera[i].DwdrStrength 	    = pSoleImageSet->DwdrStrength;
				if(pSoleImageSet->ShutterMode == 1 && pSoleImageSet->eShutterSpeed == 29)
				{
					if(camera[i].FlickerCtrl == 0)//50hz 1/100
						camera[i].ShutterSpeed = 7;
					else if(camera[i].FlickerCtrl == 1)//60hz 1/120							
						camera[i].ShutterSpeed = 8;
				}
				else
				{
					camera[i].ShutterSpeed = pSoleImageSet->eShutterSpeed;
				}
				camera[i].Flip 			    = pSoleImageSet->Flip;
				camera[i].GainControlMode   = pSoleImageSet->GainControlMode;
				camera[i].Ggain			    = pSoleImageSet->Ggain;
				camera[i].IRCutDelay	    = pSoleImageSet->IRCutDelay;
				camera[i].IRCutMode		    = pSoleImageSet->IRCutMode;
				if (pIpcJParmManage().getFuncSwitch()->HidenGPIOAuto == RS_TRUE && camera[i].IRCutMode == 0)
				{
					camera[i].IRCutMode = 3;
				}
				camera[i].IRCutSensitive    = pSoleImageSet->IRCutSensitive;
				//camera[i].IRFuncType        = pSoleImageSet->IRFuncType;
				camera[i].Mirror		    = pSoleImageSet->Mirror;
				camera[i].R3dnrMode		    = pSoleImageSet->R3dnrMode;
				camera[i].R3dnrThreshTarget = pSoleImageSet->R3dnrThreshTarget;
				camera[i].Rgain			    = pSoleImageSet->Rgain;
				camera[i].ShutterMode		= pSoleImageSet->ShutterMode;
				camera[i].WBMode			= pSoleImageSet->WBMode;
				camera[i].DefogMode         = pSoleImageSet->DefogMode;
				camera[i].DefogStrength     = pSoleImageSet->DefogStrength;
				if(pIpcJParmManage().getFuncSwitch()->IsNeedFlip == RS_TRUE)
				{
					camera->Rotate           	= (pSoleImageSet->Rotate + 2 ) % 4;   
				}
				else
				{
					camera[i].Rotate			= pSoleImageSet->Rotate;
				}

				camera[i].IRISEnable        = pSoleImageSet->IRISMode;
				camera[i].AutoFocusSwitch 	= pSoleImageSet->autofocus;
				camera[i].StartTime.Hour    = pSoleImageSet->StartTime.Hour;
				camera[i].StartTime.Minute  = pSoleImageSet->StartTime.Minute;
				camera[i].EndTime.Hour      = pSoleImageSet->EndTime.Hour;
				camera[i].EndTime.Minute    = pSoleImageSet->EndTime.Minute;
				camera[i].HLCSwitch			= pSoleImageSet->HLCSwitch;
				camera[i].HLCStrength		= pSoleImageSet->HLCStrength;
				camera[i].IRLEDStrength     = pSoleImageSet->IRLEDStrength;
				camera[i].IRLEDStrengthEx   = pSoleImageSet->IRLEDStrengthEx;
				
				if(pIpcJParmManage().getFuncSwitch()->SupportPIRIS)
				{
					camera[i].ShutterSpeedMax	= pSoleImageSet->ShutterSpeedMax;
					camera[i].ShutterSpeedMin	= pSoleImageSet->ShutterSpeedMin;
					camera[i].IrisValue			= pSoleImageSet->IrisValue;
					camera[i].IrisMax			= pSoleImageSet->IrisMax;
					camera[i].IrisMin			= pSoleImageSet->IrisMin;
				}
				
				
					if(camera[i].BackLightSwitch == SWITCH_ON)
					{
						switch(camera[i].BackLightZone)
						{
							case 0:	// TOP
							{
								camera[i].BackLightMode = 2;
								break;
							}
							case 1:	// LEFT
							{
								camera[i].BackLightMode = 4;
								break;
							}
							case 2:	// BUTTON
							{
								camera[i].BackLightMode = 3;
								break;
							}
							case 3:	// RIGHT
							{
								camera[i].BackLightMode = 5;
								break;
							}
							case 4:	// CENTRE AREA
							default:
							{
								camera[i].BackLightMode = 6;
								break;
							}
						}
					}
					else
					{
						camera[i].BackLightMode = 0;
					}
				}

				if(pSoleImageSet->AgcMode)
				{
					SET_BIT(&camera[i].NewParamUsedCheck, 1);
				}
				else
				{
					CLR_BIT(&camera[i].NewParamUsedCheck, 1);
				}

				if(pSoleImageSet->BackLightLevelCheck)
				{
					SET_BIT(&camera[i].NewParamUsedCheck, 0);
				}
				else
				{
					CLR_BIT(&camera[i].NewParamUsedCheck, 0);
				}

				 
				if((pIpcJParmManage().getFuncSwitch()->SupportFullColorMode) && \
					(cameraBp[i].ImageSetting == 1 || cameraBp[i].ImageSetting == 3) && (camera[i].IRCutMode == 5))
				{
					ExchangeIRCutSchedule(camera[i].StartTime, camera[i].EndTime);
				}

				if(i == MAX_CHN_NUM-1)
				{
					if(pIpcJParmManage().getFuncSwitch()->BlackWhiteColorEnable)
					{
						camera[i].CameraParamMode = 1;
						rs_memcpy_s(camera_night, sizeof(camera_night), camera, sizeof(camera));
					}
					
					if(memcmp(camera, cameraBp, sizeof(camera)) != 0)
					{
						MainThread::Instance()->DealWithCameraParam(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, cameraBp, camera, 1);
					}
					
					if (pIpcJParmManage().getFuncSwitch()->BlackWhiteColorEnable && (0 != memcmp(cameraBp_night, camera_night,sizeof(camera_night))))
					{
						MainThread::Instance()->DealWithCameraParam(IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, cameraBp_night, camera_night, 1);
				    }
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, camera, false);
				}
				
				break;
			}
		}
	}
#endif
    return 0;
}

RS_S32 RsPrivate::IPCCamerModeParamAdapter(RS_VOID *pSoleCamerModeSet, RS_S32 s32ChnNo, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
#if 0
	if(!pSoleCamerModeSet || (s32ChnNo < 0 || s32ChnNo >= MAX_CHN_NUM))
	{
		return -1;
	}
	RSNetNew_CameraModeSet_t *pSoleImageModeSet = (RSNetNew_CameraModeSet_t *)pSoleCamerModeSet;
    const SensorCfg_t* pstSensorCfg = SensorConfig::Instance()->checkSensorCfg(s32ChnNo);
	
	RS_U32 structSize = sizeof(RSNetNew_CameraSet_t);
	if(bDirection == ParamToNet)
	{
		const IpcSysJsonPara::CameraParam_t* pCamera = NULL;
		GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::CameraParam_t* pCameraNight = NULL;
		GetStructPtrM(pCameraNight, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT);

		pSoleImageModeSet->cameraSet[1].BackLightLevel		= pCamera[s32ChnNo].BackLightLevelBp;
		pSoleImageModeSet->cameraSet[1].BackLightMode		= pCamera[s32ChnNo].BackLightSwitch;
		pSoleImageModeSet->cameraSet[1].BackLightZone		= pCamera[s32ChnNo].BackLightZone;
		pSoleImageModeSet->cameraSet[1].Bgain            		= pCamera[s32ChnNo].Bgain;
		pSoleImageModeSet->cameraSet[1].DwdrMode         	= pCamera[s32ChnNo].DwdrMode;
		pSoleImageModeSet->cameraSet[1].DwdrStrength     	= pCamera[s32ChnNo].DwdrStrength;
		pSoleImageModeSet->cameraSet[1].eShutterSpeed    	= pCamera[s32ChnNo].ShutterSpeed;
		pSoleImageModeSet->cameraSet[1].FlickerCtrl      		= pCamera[s32ChnNo].FlickerCtrl;
		pSoleImageModeSet->cameraSet[1].Flip             			= pCamera[s32ChnNo].Flip;
		pSoleImageModeSet->cameraSet[1].GainControlMode = pCamera[s32ChnNo].GainControlMode;
		pSoleImageModeSet->cameraSet[1].Ggain            		= pCamera[s32ChnNo].Ggain;
		pSoleImageModeSet->cameraSet[1].IRCutDelay       	= pCamera[s32ChnNo].IRCutDelay;
		pSoleImageModeSet->cameraSet[1].IRCutMode        	= pCamera[s32ChnNo].IRCutMode;
		pSoleImageModeSet->cameraSet[1].IRCutSensitive   	= pCamera[s32ChnNo].IRCutSensitive;
		pSoleImageModeSet->cameraSet[1].IRFuncType       	= pCamera[s32ChnNo].IRFuncType;
		pSoleImageModeSet->cameraSet[1].Mirror           		= pCamera[s32ChnNo].Mirror;
		pSoleImageModeSet->cameraSet[1].R3dnrMode        	= pCamera[s32ChnNo].R3dnrMode;
		pSoleImageModeSet->cameraSet[1].R3dnrThreshTarget = pCamera[s32ChnNo].R3dnrThreshTarget;
		pSoleImageModeSet->cameraSet[1].Rgain            		= pCamera[s32ChnNo].Rgain;
		if(pIpcJParmManage().getFuncSwitch()->IsNeedFlip == RS_TRUE)
		{
			pSoleImageModeSet->cameraSet[1].Rotate           		= (pCamera[s32ChnNo].Rotate + 2 ) % 4;   
		}
		else
		{
			pSoleImageModeSet->cameraSet[1].Rotate           		= pCamera[s32ChnNo].Rotate;
		}
		pSoleImageModeSet->cameraSet[1].ShutterMode      	= pCamera[s32ChnNo].ShutterMode;
		pSoleImageModeSet->cameraSet[1].WBMode           	= pCamera[s32ChnNo].WBMode;
		pSoleImageModeSet->cameraSet[1].DefogMode        	= pCamera[s32ChnNo].DefogMode;
		pSoleImageModeSet->cameraSet[1].DefogStrength    	= pCamera[s32ChnNo].DefogStrength;
		pSoleImageModeSet->cameraSet[1].IRISMode      	 	= pCamera[s32ChnNo].IRISEnable;
		pSoleImageModeSet->mode							 	= pCamera[s32ChnNo].CameraParamMode;
		pSoleImageModeSet->cameraSet[1].AgcMode				= pIpcJParmManage().getFuncSwitch()->AGCSliderEnable;
		pSoleImageModeSet->cameraSet[1].StartTime.Hour      = pCamera[s32ChnNo].StartTime.Hour;
		pSoleImageModeSet->cameraSet[1].StartTime.Minute    = pCamera[s32ChnNo].StartTime.Minute;
		pSoleImageModeSet->cameraSet[1].EndTime.Hour        = pCamera[s32ChnNo].EndTime.Hour;
		pSoleImageModeSet->cameraSet[1].EndTime.Minute      = pCamera[s32ChnNo].EndTime.Minute;
		pSoleImageModeSet->cameraSet[1].BackLightLevelCheck = pIpcJParmManage().getFuncSwitch()->BLCSliderEnable;	// new backlight level is from 1 to 15
		pSoleImageModeSet->cameraSet[1].WDRFlag= (pstSensorCfg->bNeedSetViWdr) ? 0:1;
		pSoleImageModeSet->cameraSet[1].HLCStrength			= pCamera[s32ChnNo].HLCStrength;
		pSoleImageModeSet->cameraSet[1].HLCSwitch			= pCamera[s32ChnNo].HLCSwitch;
		pSoleImageModeSet->cameraSet[1].ChannelMask      	= (1 << s32ChnNo);
		pSoleImageModeSet->cameraSet[1].StructSize       		= structSize;
		if(pCamera[s32ChnNo].LEDEnable == 4)
		{
			pSoleImageModeSet->cameraSet[1].LEDEnable =0;
		}
		else if(pCamera[s32ChnNo].LEDEnable == 3)
		{
			pSoleImageModeSet->cameraSet[1].LEDEnable = 1;
		}
		else
		{
			pSoleImageModeSet->cameraSet[1].LEDEnable = 2;
		}

#ifdef SUPPORT_PWM_IRLED_CONTROL
		if(pIpcJParmManage().getFuncSwitch()->LEDType == 2)
		{
			pSoleImageModeSet->cameraSet[1].IRLEDNum = 2;
		}
		else
		{
			pSoleImageModeSet->cameraSet[1].IRLEDNum = 1;
		}
#endif

		pSoleImageModeSet->cameraSet[2].BackLightLevel		= pCameraNight[s32ChnNo].BackLightLevelBp;
		pSoleImageModeSet->cameraSet[2].BackLightMode		= pCameraNight[s32ChnNo].BackLightSwitch;
		pSoleImageModeSet->cameraSet[2].BackLightZone		= pCameraNight[s32ChnNo].BackLightZone;
		pSoleImageModeSet->cameraSet[2].Bgain            		= pCameraNight[s32ChnNo].Bgain;
		pSoleImageModeSet->cameraSet[2].DwdrMode         	= pCameraNight[s32ChnNo].DwdrMode;
		pSoleImageModeSet->cameraSet[2].DwdrStrength     	= pCameraNight[s32ChnNo].DwdrStrength;
		pSoleImageModeSet->cameraSet[2].eShutterSpeed    	= pCameraNight[s32ChnNo].ShutterSpeed;
		pSoleImageModeSet->cameraSet[2].FlickerCtrl      		= pCamera[s32ChnNo].FlickerCtrl;
		pSoleImageModeSet->cameraSet[2].Flip             		= pCamera[s32ChnNo].Flip;
		pSoleImageModeSet->cameraSet[2].GainControlMode	= pCameraNight[s32ChnNo].GainControlMode;
		pSoleImageModeSet->cameraSet[2].Ggain            		= pCameraNight[s32ChnNo].Ggain;
		pSoleImageModeSet->cameraSet[2].IRCutDelay       	= pCamera[s32ChnNo].IRCutDelay;
		pSoleImageModeSet->cameraSet[2].IRCutMode        	= pCamera[s32ChnNo].IRCutMode;
		pSoleImageModeSet->cameraSet[2].IRCutSensitive   	= pCameraNight[s32ChnNo].IRCutSensitive;
		pSoleImageModeSet->cameraSet[2].IRFuncType       	= pCameraNight[s32ChnNo].IRFuncType;
		pSoleImageModeSet->cameraSet[2].Mirror           		= pCamera[s32ChnNo].Mirror;
		pSoleImageModeSet->cameraSet[2].R3dnrMode        	= pCameraNight[s32ChnNo].R3dnrMode;
		pSoleImageModeSet->cameraSet[2].R3dnrThreshTarget = pCameraNight[s32ChnNo].R3dnrThreshTarget;
		pSoleImageModeSet->cameraSet[2].Rgain            		= pCameraNight[s32ChnNo].Rgain;
		if(pIpcJParmManage().getFuncSwitch()->IsNeedFlip == RS_TRUE)
		{
			pSoleImageModeSet->cameraSet[2].Rotate           		= (pCamera[s32ChnNo].Rotate + 2 ) % 4;   
		}
		else
		{
			pSoleImageModeSet->cameraSet[2].Rotate           		= pCamera[s32ChnNo].Rotate;
		}
		pSoleImageModeSet->cameraSet[2].ShutterMode      	= pCameraNight[s32ChnNo].ShutterMode;
		pSoleImageModeSet->cameraSet[2].WBMode           	= pCameraNight[s32ChnNo].WBMode;
		pSoleImageModeSet->cameraSet[2].DefogMode        	= pCameraNight[s32ChnNo].DefogMode;
		pSoleImageModeSet->cameraSet[2].DefogStrength    	= pCameraNight[s32ChnNo].DefogStrength;
		pSoleImageModeSet->cameraSet[2].IRISMode      	 	= pCameraNight[s32ChnNo].IRISEnable;
		pSoleImageModeSet->cameraSet[2].AgcMode				= pIpcJParmManage().getFuncSwitch()->AGCSliderEnable;
		pSoleImageModeSet->cameraSet[2].StartTime.Hour      = pCamera[s32ChnNo].StartTime.Hour;
		pSoleImageModeSet->cameraSet[2].StartTime.Minute    = pCamera[s32ChnNo].StartTime.Minute;
		pSoleImageModeSet->cameraSet[2].EndTime.Hour        = pCamera[s32ChnNo].EndTime.Hour;
		pSoleImageModeSet->cameraSet[2].EndTime.Minute      = pCamera[s32ChnNo].EndTime.Minute;
		pSoleImageModeSet->cameraSet[2].BackLightLevelCheck = pIpcJParmManage().getFuncSwitch()->BLCSliderEnable;	// new backlight level is from 1 to 15
		pSoleImageModeSet->cameraSet[2].WDRFlag = (pstSensorCfg->bNeedSetViWdr) ? 0:1;
		pSoleImageModeSet->cameraSet[2].HLCStrength			= pCameraNight[s32ChnNo].HLCStrength;
		pSoleImageModeSet->cameraSet[2].HLCSwitch			= pCameraNight[s32ChnNo].HLCSwitch;
		pSoleImageModeSet->cameraSet[2].ChannelMask      	= (1 << s32ChnNo);
		pSoleImageModeSet->cameraSet[2].StructSize       		= structSize;
		if(pCamera[s32ChnNo].LEDEnable == 4)
		{
			pSoleImageModeSet->cameraSet[2].LEDEnable =0;
		}
		else if(pCamera[s32ChnNo].LEDEnable == 3)
		{
			pSoleImageModeSet->cameraSet[2].LEDEnable = 1;
		}
		else
		{
			pSoleImageModeSet->cameraSet[2].LEDEnable = 2;
		}

#ifdef SUPPORT_PWM_IRLED_CONTROL
		if(pIpcJParmManage().getFuncSwitch()->LEDType == 2)
		{
			pSoleImageModeSet->cameraSet[2].IRLEDNum = 2;
		}
		else
		{
			pSoleImageModeSet->cameraSet[2].IRLEDNum = 1;
		}
#endif

		pSoleImageModeSet->StructSize = sizeof(RSNetNew_CameraModeSet_t);
	}
	else
	{
		IpcSysJsonPara::CameraParam_t  camera[MAX_CHN_NUM], cameraBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, camera);
		rs_memcpy_s(cameraBp, sizeof(camera), camera, sizeof(camera));
		IpcSysJsonPara::CameraParam_t  camera_night[MAX_CHN_NUM], cameraBp_night[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, camera_night);
		rs_memcpy_s(cameraBp_night, sizeof(camera_night), camera_night, sizeof(camera_night));
		RS_S32 i = 0;
		if(size < structSize)
		{
			RSNetNew_CameraModeSet_t tmpCameraModeSet;
			IPCCamerModeParamAdapter(&tmpCameraModeSet, i, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pSoleImageModeSet+size, structSize-size, (RS_S8*)&tmpCameraModeSet+size, structSize-size);
		}
		if(pSoleImageModeSet->mode == 1)
		{
			camera[i].Flip 		 = pSoleImageModeSet->cameraSet[1].Flip;
			camera[i].IRCutDelay = pSoleImageModeSet->cameraSet[1].IRCutDelay;
			camera[i].IRCutMode	 = pSoleImageModeSet->cameraSet[1].IRCutMode;
			camera[i].Mirror	 = pSoleImageModeSet->cameraSet[1].Mirror;
			if(pIpcJParmManage().getFuncSwitch()->IsNeedFlip == RS_TRUE)
			{
				camera[i].Rotate	 = (pSoleImageModeSet->cameraSet[1].Rotate + 2 ) % 4;   
			}
			else
			{
				camera[i].Rotate	 = pSoleImageModeSet->cameraSet[1].Rotate;
			}

			camera[i].StartTime.Hour    = pSoleImageModeSet->cameraSet[1].StartTime.Hour;
			camera[i].StartTime.Minute  = pSoleImageModeSet->cameraSet[1].StartTime.Minute;
			camera[i].EndTime.Hour      = pSoleImageModeSet->cameraSet[1].EndTime.Hour;
			camera[i].EndTime.Minute    = pSoleImageModeSet->cameraSet[1].EndTime.Minute;

			camera_night[i].Flip				= camera[i].Flip;
			camera_night[i].IRCutDelay			= camera[i].IRCutDelay;
			camera_night[i].IRCutMode			= camera[i].IRCutMode;
			camera_night[i].Mirror				= camera[i].Mirror;
			camera_night[i].Rotate				= camera[i].Rotate;
			camera_night[i].LEDEnable			= camera[i].LEDEnable;
			camera_night[i].StartTime.Hour      = camera[i].StartTime.Hour;
			camera_night[i].StartTime.Minute    = camera[i].StartTime.Minute;
			camera_night[i].EndTime.Hour      	= camera[i].EndTime.Hour;
			camera_night[i].EndTime.Minute      = camera[i].EndTime.Minute;

			//DEBUG("aaa------camera[i].StartTime.Minute = %d",camera[i].StartTime.Minute);
			//DEBUG("aaa---pSoleImageModeSet->cameraSet[1].EndTime.Minute = %d",pSoleImageModeSet->cameraSet[1].EndTime.Minute);
			//DEBUG("bbb---camera[i].EndTime.Minute = %d",camera[i].EndTime.Minute);

			if(pSoleImageModeSet->cameraSet[1].BackLightLevel > 15)
			{
				camera[i].BackLightLevel = 15;
				camera[i].BackLightLevelBp = 15;
			}
			else if(pSoleImageModeSet->cameraSet[1].BackLightLevel < 1)
			{
				if(pSoleImageModeSet->cameraSet[1].BackLightLevelCheck)
				{
					camera[i].BackLightLevel = 1;
					camera[i].BackLightLevelBp = 1;
				}
				else
				{
					camera[i].BackLightLevel = 0;
					camera[i].BackLightLevelBp = 1;
				}
			}
			else
			{
				camera[i].BackLightLevel = pSoleImageModeSet->cameraSet[1].BackLightLevel;
				camera[i].BackLightLevelBp = pSoleImageModeSet->cameraSet[1].BackLightLevel;
			}
			camera[i].BackLightSwitch		= pSoleImageModeSet->cameraSet[1].BackLightMode;
			camera[i].BackLightZone 		= pSoleImageModeSet->cameraSet[1].BackLightZone;
			camera[i].Bgain			    	= pSoleImageModeSet->cameraSet[1].Bgain;
			camera[i].DwdrMode 		= pSoleImageModeSet->cameraSet[1].DwdrMode;
			camera[i].DwdrStrength 	    	= pSoleImageModeSet->cameraSet[1].DwdrStrength;
			camera[i].ShutterSpeed	    	= pSoleImageModeSet->cameraSet[1].eShutterSpeed;
			camera[i].GainControlMode  = pSoleImageModeSet->cameraSet[1].GainControlMode;
			camera[i].Ggain			    	= pSoleImageModeSet->cameraSet[1].Ggain;
			camera[i].IRCutSensitive    	= pSoleImageModeSet->cameraSet[1].IRCutSensitive;
			camera[i].R3dnrMode		= pSoleImageModeSet->cameraSet[1].R3dnrMode;
			camera[i].R3dnrThreshTarget = pSoleImageModeSet->cameraSet[1].R3dnrThreshTarget;
			camera[i].Rgain			    	= pSoleImageModeSet->cameraSet[1].Rgain;
			camera[i].ShutterMode		= pSoleImageModeSet->cameraSet[1].ShutterMode;
			camera[i].WBMode			= pSoleImageModeSet->cameraSet[1].WBMode;
			camera[i].DefogMode         	= pSoleImageModeSet->cameraSet[1].DefogMode;
			camera[i].DefogStrength     	= pSoleImageModeSet->cameraSet[1].DefogStrength;
			camera[i].IRISEnable        	= pSoleImageModeSet->cameraSet[1].IRISMode;
			camera[i].HLCStrength			= pSoleImageModeSet->cameraSet[1].HLCStrength;
			camera[i].HLCSwitch				= pSoleImageModeSet->cameraSet[1].HLCSwitch;
			if(pSoleImageModeSet->cameraSet[1].LEDEnable == 0)
			{
				camera[i].LEDEnable = 4;
			}
			else if(pSoleImageModeSet->cameraSet[1].LEDEnable == 1)
			{
				camera[i].LEDEnable = 3;
			}
			else
			{
				camera[i].LEDEnable = 2;
			}
			if(pSoleImageModeSet->cameraSet[1].BackLightLevelCheck)
			{
				SET_BIT(&camera[i].NewParamUsedCheck, 0);
			}
			else
			{
				CLR_BIT(&camera[i].NewParamUsedCheck, 0);
			}
			if(pSoleImageModeSet->cameraSet[1].AgcMode)
			{
				SET_BIT(&camera[i].NewParamUsedCheck, 1);
			}
			else
			{
				CLR_BIT(&camera[i].NewParamUsedCheck, 1);
			}
		}
		else if(pSoleImageModeSet->mode == 2)
		{
			camera[i].Flip 			    			= pSoleImageModeSet->cameraSet[2].Flip;
			camera[i].IRCutDelay					= pSoleImageModeSet->cameraSet[2].IRCutDelay;
			camera[i].IRCutMode 				= pSoleImageModeSet->cameraSet[2].IRCutMode;
			camera[i].Mirror		    				= pSoleImageModeSet->cameraSet[2].Mirror;
			if(pIpcJParmManage().getFuncSwitch()->IsNeedFlip == RS_TRUE)
			{
				camera[i].Rotate						=(pSoleImageModeSet->cameraSet[2].Rotate + 2 ) % 4;   
			}
			else
			{
				camera[i].Rotate						= pSoleImageModeSet->cameraSet[2].Rotate;
			}

			camera[i].StartTime.Hour    = pSoleImageModeSet->cameraSet[2].StartTime.Hour;
			camera[i].StartTime.Minute  = pSoleImageModeSet->cameraSet[2].StartTime.Minute;
			camera[i].EndTime.Hour      = pSoleImageModeSet->cameraSet[2].EndTime.Hour;
			camera[i].EndTime.Minute    = pSoleImageModeSet->cameraSet[2].EndTime.Minute;
			//DEBUG("2222---camera[i].StartTime.Minute = %d",camera[i].StartTime.Minute);
			//DEBUG("---camera[i].EndTime.Minute = %d",camera[i].EndTime.Minute);
			if(pSoleImageModeSet->cameraSet[2].LEDEnable == 0)
			{
				camera[i].LEDEnable = 4;
			}
			else if(pSoleImageModeSet->cameraSet[2].LEDEnable == 1)
			{
				camera[i].LEDEnable = 3;
			}
			else
			{
				camera[i].LEDEnable = 2;
			}
				camera_night[i].Flip					= camera[i].Flip;
			camera_night[i].IRCutDelay			= camera[i].IRCutDelay;
			camera_night[i].IRCutMode			= camera[i].IRCutMode;
			camera_night[i].Mirror				= camera[i].Mirror;
			camera_night[i].Rotate				= camera[i].Rotate;
			camera_night[i].LEDEnable			= camera[i].LEDEnable;
			camera_night[i].StartTime.Hour      = camera[i].StartTime.Hour;
			camera_night[i].StartTime.Minute      = camera[i].StartTime.Minute;
			camera_night[i].EndTime.Hour      = camera[i].EndTime.Hour;
			camera_night[i].EndTime.Minute      = camera[i].EndTime.Minute;

			if(pSoleImageModeSet->cameraSet[2].BackLightLevel > 15)
			{
				camera_night[i].BackLightLevel = 15;
				camera_night[i].BackLightLevelBp = 15;
			}
			else if(pSoleImageModeSet->cameraSet[2].BackLightLevel < 1)
			{
				if(pSoleImageModeSet->cameraSet[2].BackLightLevelCheck)
				{
					camera_night[i].BackLightLevel = 1;
					camera_night[i].BackLightLevelBp = 1;
				}
				else
				{
					camera_night[i].BackLightLevel = 0;
					camera_night[i].BackLightLevelBp = 1;
				}
			}
			else
			{
				camera_night[i].BackLightLevel = pSoleImageModeSet->cameraSet[2].BackLightLevel;
				camera_night[i].BackLightLevelBp = pSoleImageModeSet->cameraSet[2].BackLightLevel;
			}
			camera_night[i].BackLightSwitch 	= pSoleImageModeSet->cameraSet[2].BackLightMode;
			camera_night[i].BackLightZone		= pSoleImageModeSet->cameraSet[2].BackLightZone;
			camera_night[i].Bgain			    	= pSoleImageModeSet->cameraSet[2].Bgain;
			camera_night[i].DwdrMode 		    	= pSoleImageModeSet->cameraSet[2].DwdrMode;
			camera_night[i].DwdrStrength 	    	= pSoleImageModeSet->cameraSet[2].DwdrStrength;
			camera_night[i].ShutterSpeed	    	= pSoleImageModeSet->cameraSet[2].eShutterSpeed;
			camera_night[i].GainControlMode   	= pSoleImageModeSet->cameraSet[2].GainControlMode;
			camera_night[i].Ggain			    	= pSoleImageModeSet->cameraSet[2].Ggain;
			camera_night[i].IRCutSensitive   	= pSoleImageModeSet->cameraSet[2].IRCutSensitive;
			camera_night[i].R3dnrMode		    	= pSoleImageModeSet->cameraSet[2].R3dnrMode;
			camera_night[i].R3dnrThreshTarget   = pSoleImageModeSet->cameraSet[2].R3dnrThreshTarget;
			camera_night[i].Rgain			    	= pSoleImageModeSet->cameraSet[2].Rgain;
			camera_night[i].ShutterMode		= pSoleImageModeSet->cameraSet[2].ShutterMode;
			camera_night[i].WBMode			= pSoleImageModeSet->cameraSet[2].WBMode;
			camera_night[i].DefogMode         	= pSoleImageModeSet->cameraSet[2].DefogMode;
			camera_night[i].DefogStrength    	= pSoleImageModeSet->cameraSet[2].DefogStrength;
			camera_night[i].IRISEnable        		= pSoleImageModeSet->cameraSet[2].IRISMode;
			camera_night[i].HLCStrength			= pSoleImageModeSet->cameraSet[2].HLCStrength;
			camera_night[i].HLCSwitch				= pSoleImageModeSet->cameraSet[2].HLCSwitch;
			if(pSoleImageModeSet->cameraSet[2].BackLightLevelCheck)
			{
				SET_BIT(&camera[i].NewParamUsedCheck, 0);
			}
			else
			{
				CLR_BIT(&camera[i].NewParamUsedCheck, 0);
			}
		}
		camera[i].CameraParamMode	= pSoleImageModeSet->mode;

		
		{
			if(pSoleImageModeSet->mode == 1)
			{
				if(camera[i].BackLightSwitch == SWITCH_ON)
				{
					switch(camera[i].BackLightZone)
					{
						case 0:
						{
							camera[i].BackLightMode = 2;
							break;
						}
						case 1:
						{
							camera[i].BackLightMode = 4;
							break;
						}
						case 2:
						{
							camera[i].BackLightMode = 3;
							break;
						}
						case 3:
						{
							camera[i].BackLightMode = 5;
							break;
						}
						case 4:
						default:
						{
							camera[i].BackLightMode = 6;
							break;
						}
					}
				}
				else
				{
					camera[i].BackLightMode = 0;
				}
			}
			else if(pSoleImageModeSet->mode == 2)
			{
				if(camera_night[i].BackLightSwitch == SWITCH_ON)
				{
					switch(camera_night[i].BackLightZone)
					{
						case 0:
						{
							camera_night[i].BackLightMode = 2;
							break;
						}
						case 1:
						{
							camera_night[i].BackLightMode = 4;
							break;
						}
						case 2:
						{
							camera_night[i].BackLightMode = 3;
							break;
						}
						case 3:
						{
							camera_night[i].BackLightMode = 5;
							break;
						}
						case 4:
						default:
						{
							camera_night[i].BackLightMode = 6;
							break;
						}
					}
				}
				else
				{
					camera_night[i].BackLightMode = 0;
				}
				if(pSoleImageModeSet->cameraSet[1].BackLightLevelCheck)
				{
					SET_BIT(&camera_night[i].NewParamUsedCheck, 0);
				}
				else
				{
					CLR_BIT(&camera_night[i].NewParamUsedCheck, 0);
				}
			}
		}
		#if 0
		if(i == MAX_CHN_NUM -1)
		{
			DEBUG("pSoleImageModeSet->mode = %d\n",pSoleImageModeSet->mode);
			if(camera[i].CameraParamMode == 1)
			{
				if(memcmp(cameraBp,camera,sizeof(CameraParam_t)) != 0)
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, camera, true);
					if(cameraBp[i].CameraParamMode == camera[i].CameraParamMode)
					{
						RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, cameraBp, camera);
					}
					else
					{
						RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, cameraBp_night, camera);
					}
				}
			}
			else if(camera[i].CameraParamMode == 2)
			{
				if(memcmp(cameraBp,camera,sizeof(CameraParam_t)) != 0)
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, camera, true);
				if(memcmp(cameraBp_night,camera_night,sizeof(CameraParam_t)) != 0)
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, camera_night, true);
					DEBUG("2222222222222222222222222222222222222222222");
					if(cameraBp[i].CameraParamMode == camera[i].CameraParamMode)
					{
						RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, cameraBp_night, camera_night);
					}
					else
					{
						RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, cameraBp, camera_night);
					}
				}
			}
		}
		else
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, camera, false);
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, camera_night, false);
		}
		#endif
		if(i == 0)
		{
			if(memcmp(cameraBp,camera,sizeof(IpcSysJsonPara::CameraParam_t)) != 0)
			{
				if(camera[i].DwdrMode == 1)
				{
					if(pstSensorCfg->sensorType == SENSOR_IMX274)
					{
						IpcSysJsonPara::MainStreamParam_t mainStreamParam[MAX_CHN_NUM],mainStreamParamBp[MAX_CHN_NUM];
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam);
						rs_memcpy_s(mainStreamParamBp,sizeof(mainStreamParam),mainStreamParam,sizeof(mainStreamParam));
						if(mainStreamParam[i].Fps > 25)
						{
							mainStreamParam[i].Fps = 25;
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam, false);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp, mainStreamParam);
						}

						IpcSysJsonPara::SubStreamParam_t subStreamParam[MAX_CHN_NUM], subStreamParamBp[MAX_CHN_NUM];
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam);
						rs_memcpy_s(subStreamParamBp,sizeof(subStreamParam),subStreamParam,sizeof(subStreamParam));
						if(subStreamParam[i].Fps > 25)
						{
							subStreamParam[i].Fps = 25;
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam, false);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParamBp, subStreamParam);
						}

						IpcSysJsonPara::MobileStreamParam_t mobileStreamParam[MAX_CHN_NUM], mobileStreamParamBp[MAX_CHN_NUM];
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam);
						rs_memcpy_s(mobileStreamParamBp,sizeof(mobileStreamParam),mobileStreamParam,sizeof(mobileStreamParam));
						if(mobileStreamParam[i].Fps > 25)
						{
							mobileStreamParam[i].Fps = 25;
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam, false);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParamBp, mobileStreamParam);
						}
					}
					else if(pstSensorCfg->sensorType == SENSOR_IMX307_2M)
					{
						IpcSysJsonPara::MainStreamParam_t mainStreamParam[MAX_CHN_NUM],mainStreamParamBp[MAX_CHN_NUM];
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam);
						rs_memcpy_s(mainStreamParamBp,sizeof(mainStreamParam),mainStreamParam,sizeof(mainStreamParam));
						if((camera[i].FlickerCtrl == 1 && mainStreamParam[i].Fps > 30) || (camera[i].FlickerCtrl == 0 && mainStreamParam[i].Fps > 25))
						{
							mainStreamParam[i].Fps = camera[i].FlickerCtrl ? 30 : 25;
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam, false);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp, mainStreamParam);
						}

						IpcSysJsonPara::SubStreamParam_t subStreamParam[MAX_CHN_NUM], subStreamParamBp[MAX_CHN_NUM];
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam);
						rs_memcpy_s(subStreamParamBp,sizeof(subStreamParam),subStreamParam,sizeof(subStreamParam));
						if((camera[i].FlickerCtrl == 1 && subStreamParam[i].Fps > 30) || (camera[i].FlickerCtrl == 0 && subStreamParam[i].Fps > 25))
						{
							subStreamParam[i].Fps = camera[i].FlickerCtrl ? 30 : 25;
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam, false);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParamBp, subStreamParam);
						}

						IpcSysJsonPara::MobileStreamParam_t mobileStreamParam[MAX_CHN_NUM], mobileStreamParamBp[MAX_CHN_NUM];
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam);
						rs_memcpy_s(mobileStreamParamBp,sizeof(mobileStreamParam),mobileStreamParam,sizeof(mobileStreamParam));
						if((camera[i].FlickerCtrl == 1 && mobileStreamParam[i].Fps > 30) || (camera[i].FlickerCtrl == 0 && mobileStreamParam[i].Fps > 25))
						{
							mobileStreamParam[i].Fps = camera[i].FlickerCtrl ? 30 : 25;
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam, false);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParamBp, mobileStreamParam);
						}
					}
				}
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, camera, true);
			}
			if(memcmp(cameraBp_night,camera_night,sizeof(IpcSysJsonPara::CameraParam_t)) != 0)
			{
				if(camera_night[i].DwdrMode == 1)
				{
					if(pstSensorCfg->sensorType == SENSOR_IMX274)
					{
						IpcSysJsonPara::MainStreamParam_t mainStreamParam[MAX_CHN_NUM],mainStreamParamBp[MAX_CHN_NUM];
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam);
						rs_memcpy_s(mainStreamParamBp,sizeof(mainStreamParam),mainStreamParam,sizeof(mainStreamParam));
						if(mainStreamParam[i].Fps > 25)
						{
							mainStreamParam[i].Fps = 25;
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam, false);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp, mainStreamParam);
						}

						IpcSysJsonPara::SubStreamParam_t subStreamParam[MAX_CHN_NUM], subStreamParamBp[MAX_CHN_NUM];
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam);
						rs_memcpy_s(subStreamParamBp,sizeof(subStreamParam),subStreamParam,sizeof(subStreamParam));
						if(subStreamParam[i].Fps > 25)
						{
							subStreamParam[i].Fps = 25;
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam, false);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParamBp, subStreamParam);
						}

						IpcSysJsonPara::MobileStreamParam_t mobileStreamParam[MAX_CHN_NUM], mobileStreamParamBp[MAX_CHN_NUM];
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam);
						rs_memcpy_s(mobileStreamParamBp,sizeof(mobileStreamParam),mobileStreamParam,sizeof(mobileStreamParam));
						if(mobileStreamParam[i].Fps > 25)
						{
							mobileStreamParam[i].Fps = 25;
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam, false);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParamBp, mobileStreamParam);
						}
					}
					else if(pstSensorCfg->sensorType == SENSOR_IMX307_2M)
					{
						IpcSysJsonPara::MainStreamParam_t mainStreamParam[MAX_CHN_NUM],mainStreamParamBp[MAX_CHN_NUM];
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam);
						rs_memcpy_s(mainStreamParamBp,sizeof(mainStreamParam),mainStreamParam,sizeof(mainStreamParam));
						if((camera_night[i].FlickerCtrl == 1 && mainStreamParam[i].Fps > 30) || (camera_night[i].FlickerCtrl == 0 && mainStreamParam[i].Fps > 25))
						{
							mainStreamParam[i].Fps = camera_night[i].FlickerCtrl ? 30 : 25;
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam, false);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp, mainStreamParam);
						}

						IpcSysJsonPara::SubStreamParam_t subStreamParam[MAX_CHN_NUM], subStreamParamBp[MAX_CHN_NUM];
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam);
						rs_memcpy_s(subStreamParamBp,sizeof(subStreamParam),subStreamParam,sizeof(subStreamParam));
						if((camera_night[i].FlickerCtrl == 1 && subStreamParam[i].Fps > 30) || (camera_night[i].FlickerCtrl == 0 && subStreamParam[i].Fps > 25))
						{
							subStreamParam[i].Fps = camera_night[i].FlickerCtrl ? 30 : 25;
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam, false);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParamBp, subStreamParam);
						}

						IpcSysJsonPara::MobileStreamParam_t mobileStreamParam[MAX_CHN_NUM], mobileStreamParamBp[MAX_CHN_NUM];
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam);
						rs_memcpy_s(mobileStreamParamBp,sizeof(mobileStreamParam),mobileStreamParam,sizeof(mobileStreamParam));
						if((camera_night[i].FlickerCtrl == 1 && mobileStreamParam[i].Fps > 30) || (camera_night[i].FlickerCtrl == 0 && mobileStreamParam[i].Fps > 25))
						{
							mobileStreamParam[i].Fps = camera_night[i].FlickerCtrl ? 30 : 25;
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam, false);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParamBp, mobileStreamParam);
						}
					}
				}
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, camera_night, true);
			}

			if(IrCutEngine::Instance()->getCurIRstate(0) == 1)
			{
				RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, cameraBp, camera);
			}
			else if(IrCutEngine::Instance()->getCurIRstate(0) == 0)
			{
				RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, cameraBp_night, camera_night);
			}
		}
		else
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, camera, false);
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, camera_night, false);
		}
	}
#endif
    return 0;
}
#if 0
RS_S32 RsPrivate::GetDefaultParamAdapter(VOID *pDefaultSet, VOID *pSoleDefaultSet, S32 s32ChnNO, U8 u8Page, U32 u32Parsesize)
{
	DEBUG("OK");

	if(!pSoleDefaultSet)
	{
		return -1;
	}

	switch(u8Page)
	{
		case DefaultPage_IpcImage:
		{
			RS_U32 structSize = sizeof(RSNetNew_CameraSet_t);
			IpcSysJsonPara::CameraParam_t  stCamera[MAX_CHN_NUM], stCameraBp[MAX_CHN_NUM];
			RSNetNew_CameraSet_t *pstSoleImageSet = (RSNetNew_CameraSet_t *)pSoleDefaultSet;
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCameraBp);

			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera);

			pstSoleImageSet->BackLightMode	= stCamera[s32ChnNO].BackLightSwitch;
			pstSoleImageSet->BackLightLevel	= stCamera[s32ChnNO].BackLightLevel;
			pstSoleImageSet->BackLightZone	= stCamera[s32ChnNO].BackLightZone;
			pstSoleImageSet->Bgain            = stCamera[s32ChnNO].Bgain;
			pstSoleImageSet->DwdrMode         = stCamera[s32ChnNO].DwdrMode;
			pstSoleImageSet->DwdrStrength     = stCamera[s32ChnNO].DwdrStrength;
			pstSoleImageSet->eShutterSpeed    = stCamera[s32ChnNO].ShutterSpeed;
			pstSoleImageSet->Flip             = stCamera[s32ChnNO].Flip;
			pstSoleImageSet->GainControlMode  = stCamera[s32ChnNO].GainControlMode;
			pstSoleImageSet->Ggain            = stCamera[s32ChnNO].Ggain;
			pstSoleImageSet->IRCutDelay       = stCamera[s32ChnNO].IRCutDelay;
			pstSoleImageSet->IRCutMode        = stCamera[s32ChnNO].IRCutMode;
			pstSoleImageSet->IRCutSensitive   = stCamera[s32ChnNO].IRCutSensitive;
			pstSoleImageSet->Mirror           = stCamera[s32ChnNO].Mirror;
			pstSoleImageSet->R3dnrMode        = stCamera[s32ChnNO].R3dnrMode;
			pstSoleImageSet->R3dnrThreshTarget= stCamera[s32ChnNO].R3dnrThreshTarget;
			pstSoleImageSet->Rgain            = stCamera[s32ChnNO].Rgain;
			if(pIpcJParmManage().getFuncSwitch()->IsNeedFlip == RS_TRUE)
			{
				pstSoleImageSet->Rotate           = (stCamera[s32ChnNO].Rotate + 2 ) % 4;   
			}
			else
			{
				pstSoleImageSet->Rotate           = stCamera[s32ChnNO].Rotate;
			}
			pstSoleImageSet->ShutterMode      = stCamera[s32ChnNO].ShutterMode;
			pstSoleImageSet->WBMode           = stCamera[s32ChnNO].WBMode;
			pstSoleImageSet->DefogMode        = stCamera[s32ChnNO].DefogMode;
			pstSoleImageSet->DefogStrength    = stCamera[s32ChnNO].DefogStrength;
			pstSoleImageSet->AgcMode			= pIpcJParmManage().getFuncSwitch()->AGCSliderEnable;
			pstSoleImageSet->BackLightLevelCheck = pIpcJParmManage().getFuncSwitch()->BLCSliderEnable;
			stCamera[s32ChnNO].FlickerCtrl	= stCameraBp[s32ChnNO].FlickerCtrl;
			pstSoleImageSet->FlickerCtrl		= stCamera[s32ChnNO].FlickerCtrl;
			pstSoleImageSet->ChannelMask      = (1 << s32ChnNO);
			pstSoleImageSet->StructSize       = structSize;
			pstSoleImageSet->AntiShakeEnable  = stCamera[s32ChnNO].AntiShakeEnable;
            pstSoleImageSet->AntiShakeLevel   = stCamera[s32ChnNO].AntiShakeLevel;
			pstSoleImageSet->WDRFlag		  = (pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_LOREX || \
			                            			SensorConfig::Instance()->checkSensorCfg(s32ChnNO)->bNeedSetViWdr) ? 0:1;
			pstSoleImageSet->HLCSwitch        = stCamera[s32ChnNO].HLCSwitch;
			pstSoleImageSet->HLCStrength	  = stCamera[s32ChnNO].HLCStrength;
			pstSoleImageSet->IRLEDStrength    = stCamera[s32ChnNO].IRLEDStrength;
			pstSoleImageSet->IRLEDStrengthEx  = stCamera[s32ChnNO].IRLEDStrengthEx;
			pstSoleImageSet->StartTime.Hour = stCamera[s32ChnNO].StartTime.Hour;
			pstSoleImageSet->StartTime.Minute = stCamera[s32ChnNO].StartTime.Minute;
			pstSoleImageSet->EndTime.Hour = stCamera[s32ChnNO].EndTime.Hour;
			pstSoleImageSet->EndTime.Minute = stCamera[s32ChnNO].EndTime.Minute;
			
			if(stCamera[s32ChnNO].LEDEnable == 4)
			{
				pstSoleImageSet->LEDEnable = 0;
			}
			else if(stCamera[s32ChnNO].LEDEnable == 3)
			{
				pstSoleImageSet->LEDEnable = 1;
			}
			else if(stCamera[s32ChnNO].LEDEnable == 5)
			{
				pstSoleImageSet->LEDEnable = 3;
			}
			else 
			{
				pstSoleImageSet->LEDEnable = 2;
			}

		#ifdef SUPPORT_PWM_IRLED_CONTROL
            if(pIpcJParmManage().getFuncSwitch()->LEDType == 2)
            {
                pstSoleImageSet->IRLEDNum = 2;
            }
            else
            {
                pstSoleImageSet->IRLEDNum = 1;
            }
		#endif

		if(pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct == RS_TRUE)
		{
			pstSoleImageSet->ShutterSpeedMax = 0;
			pstSoleImageSet->ShutterSpeedMin = 26;
			pstSoleImageSet->IrisValue = DOME_IRIS_F_NO_1_4;
			pstSoleImageSet->IrisMax = 100;
			pstSoleImageSet->IrisMin = 0;
		}

			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCameraBp, stCamera);
			if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_REDLINE)
			{
				IpcSysJsonPara::ColorParam_t stColorParam[MAX_CHN_NUM], stColorParamBp[MAX_CHN_NUM];
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, stColorParamBp);
				pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_RECORD_COLOR);
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, stColorParam);
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, stColorParam, true);
				RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_COLOR, stColorParamBp, stColorParam);
			}
			break;
		}
		case DefaultPage_IpcCamerMode:
		{
			RS_U32 structSize = sizeof(RSNetNew_CameraSet_t);
			RSNetNew_CameraModeSet_t *pstSoleImageSet = (RSNetNew_CameraModeSet_t *)pSoleDefaultSet;

			IpcSysJsonPara::CameraParam_t  stCamera[MAX_CHN_NUM], stCameraBp[MAX_CHN_NUM];
			IpcSysJsonPara::CameraParam_t  stCameraNight[MAX_CHN_NUM], stCameraNightBp[MAX_CHN_NUM];

			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCameraBp);;
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, stCameraNightBp);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, stCameraNight);

			pstSoleImageSet->mode							=  stCamera[s32ChnNO].CameraParamMode;
			pstSoleImageSet->cameraSet[1].BackLightLevel	 = stCamera[s32ChnNO].BackLightLevel;
			pstSoleImageSet->cameraSet[1].BackLightMode	 = stCamera[s32ChnNO].BackLightSwitch;
			pstSoleImageSet->cameraSet[1].BackLightZone	= stCamera[s32ChnNO].BackLightZone;
			pstSoleImageSet->cameraSet[1].Bgain			 = stCamera[s32ChnNO].Bgain;
			pstSoleImageSet->cameraSet[1].DwdrMode		 = stCamera[s32ChnNO].DwdrMode;
			pstSoleImageSet->cameraSet[1].DwdrStrength	 = stCamera[s32ChnNO].DwdrStrength;
			pstSoleImageSet->cameraSet[1].eShutterSpeed	 = stCamera[s32ChnNO].ShutterSpeed;
			pstSoleImageSet->cameraSet[1].Flip			 = stCamera[s32ChnNO].Flip;
			pstSoleImageSet->cameraSet[1].GainControlMode  = stCamera[s32ChnNO].GainControlMode;
			pstSoleImageSet->cameraSet[1].Ggain			 = stCamera[s32ChnNO].Ggain;
			pstSoleImageSet->cameraSet[1].IRCutDelay		 = stCamera[s32ChnNO].IRCutDelay;
			pstSoleImageSet->cameraSet[1].IRCutMode		 = stCamera[s32ChnNO].IRCutMode;
			pstSoleImageSet->cameraSet[1].IRCutSensitive	 = stCamera[s32ChnNO].IRCutSensitive;
			pstSoleImageSet->cameraSet[1].Mirror			 = stCamera[s32ChnNO].Mirror;
			pstSoleImageSet->cameraSet[1].R3dnrMode		 = stCamera[s32ChnNO].R3dnrMode;
			pstSoleImageSet->cameraSet[1].R3dnrThreshTarget= stCamera[s32ChnNO].R3dnrThreshTarget;
			pstSoleImageSet->cameraSet[1].Rgain			 = stCamera[s32ChnNO].Rgain;
			if(pIpcJParmManage().getFuncSwitch()->IsNeedFlip == RS_TRUE)
			{
				pstSoleImageSet->cameraSet[1].Rotate         = (stCamera[s32ChnNO].Rotate + 2 ) % 4;   
			}
			else
			{
				pstSoleImageSet->cameraSet[1].Rotate		 = stCamera[s32ChnNO].Rotate;
			}
			pstSoleImageSet->cameraSet[1].ShutterMode 	 = stCamera[s32ChnNO].ShutterMode;
			pstSoleImageSet->cameraSet[1].WBMode			 = stCamera[s32ChnNO].WBMode;
			pstSoleImageSet->cameraSet[1].DefogMode		 = stCamera[s32ChnNO].DefogMode;
			pstSoleImageSet->cameraSet[1].DefogStrength	 = stCamera[s32ChnNO].DefogStrength;
			pstSoleImageSet->cameraSet[1].AgcMode			 = pIpcJParmManage().getFuncSwitch()->AGCSliderEnable;
			pstSoleImageSet->cameraSet[1].BackLightLevelCheck = pIpcJParmManage().getFuncSwitch()->BLCSliderEnable;
			stCamera[s32ChnNO].FlickerCtrl				 = stCameraBp[s32ChnNO].FlickerCtrl;
			pstSoleImageSet->cameraSet[1].FlickerCtrl		 = stCamera[s32ChnNO].FlickerCtrl;
			pstSoleImageSet->cameraSet[1].WDRFlag          = (pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_LOREX || \
			                                                SensorConfig::Instance()->checkSensorCfg(s32ChnNO)->bNeedSetViWdr) ? 0:1;
			pstSoleImageSet->cameraSet[1].HLCSwitch        = stCamera[s32ChnNO].HLCSwitch;
			pstSoleImageSet->cameraSet[1].HLCStrength      = stCamera[s32ChnNO].HLCStrength;
			pstSoleImageSet->cameraSet[1].IRLEDStrength = stCamera[s32ChnNO].IRLEDStrength;
			pstSoleImageSet->cameraSet[1].IRLEDStrengthEx = stCamera[s32ChnNO].IRLEDStrengthEx;
			pstSoleImageSet->cameraSet[1].ChannelMask 	 = (1 << s32ChnNO);
			pstSoleImageSet->cameraSet[1].StructSize		 = structSize;

			pstSoleImageSet->cameraSet[2].BackLightLevel	 = stCameraNight[s32ChnNO].BackLightLevel;
			pstSoleImageSet->cameraSet[2].BackLightMode	 = stCameraNight[s32ChnNO].BackLightSwitch;
			pstSoleImageSet->cameraSet[2].BackLightZone	= stCameraNight[s32ChnNO].BackLightZone;
			pstSoleImageSet->cameraSet[2].Bgain			 = stCameraNight[s32ChnNO].Bgain;
			pstSoleImageSet->cameraSet[2].DwdrMode		 = stCameraNight[s32ChnNO].DwdrMode;
			pstSoleImageSet->cameraSet[2].DwdrStrength	 = stCameraNight[s32ChnNO].DwdrStrength;
			pstSoleImageSet->cameraSet[2].eShutterSpeed	 = stCameraNight[s32ChnNO].ShutterSpeed;
			pstSoleImageSet->cameraSet[2].Flip			 = stCameraNight[s32ChnNO].Flip;
			pstSoleImageSet->cameraSet[2].GainControlMode  = stCameraNight[s32ChnNO].GainControlMode;
			pstSoleImageSet->cameraSet[2].Ggain			 = stCameraNight[s32ChnNO].Ggain;
			pstSoleImageSet->cameraSet[2].IRCutDelay		 = stCameraNight[s32ChnNO].IRCutDelay;
			pstSoleImageSet->cameraSet[2].IRCutMode		 = stCameraNight[s32ChnNO].IRCutMode;
			pstSoleImageSet->cameraSet[2].IRCutSensitive	 = stCameraNight[s32ChnNO].IRCutSensitive;
			pstSoleImageSet->cameraSet[2].Mirror			 = stCameraNight[s32ChnNO].Mirror;
			pstSoleImageSet->cameraSet[2].R3dnrMode		 = stCameraNight[s32ChnNO].R3dnrMode;
			pstSoleImageSet->cameraSet[2].R3dnrThreshTarget= stCameraNight[s32ChnNO].R3dnrThreshTarget;
			pstSoleImageSet->cameraSet[2].Rgain			 = stCameraNight[s32ChnNO].Rgain;
			if(pIpcJParmManage().getFuncSwitch()->IsNeedFlip == RS_TRUE)
			{
				pstSoleImageSet->cameraSet[2].Rotate         = (stCameraNight[s32ChnNO].Rotate + 2 ) % 4;   
			}
			else
			{
				pstSoleImageSet->cameraSet[2].Rotate		 = stCameraNight[s32ChnNO].Rotate;
			}
			pstSoleImageSet->cameraSet[2].ShutterMode 	 = stCameraNight[s32ChnNO].ShutterMode;
			pstSoleImageSet->cameraSet[2].WBMode			 = stCameraNight[s32ChnNO].WBMode;
			pstSoleImageSet->cameraSet[2].DefogMode		 = stCameraNight[s32ChnNO].DefogMode;
			pstSoleImageSet->cameraSet[2].DefogStrength	 = stCameraNight[s32ChnNO].DefogStrength;
			pstSoleImageSet->cameraSet[2].AgcMode			 = pIpcJParmManage().getFuncSwitch()->AGCSliderEnable;
			pstSoleImageSet->cameraSet[2].BackLightLevelCheck = pIpcJParmManage().getFuncSwitch()->BLCSliderEnable;
			stCameraNight[s32ChnNO].FlickerCtrl				 = stCameraNightBp[s32ChnNO].FlickerCtrl;
			pstSoleImageSet->cameraSet[2].FlickerCtrl		 = stCameraNight[s32ChnNO].FlickerCtrl;
			pstSoleImageSet->cameraSet[2].WDRFlag			 = (pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_LOREX || \
			                                            SensorConfig::Instance()->checkSensorCfg(s32ChnNO)->bNeedSetViWdr) ? 0:1;
			pstSoleImageSet->cameraSet[2].HLCStrength		 = stCameraNight[s32ChnNO].HLCStrength;
			pstSoleImageSet->cameraSet[2].HLCSwitch		 = stCameraNight[s32ChnNO].HLCSwitch;
			pstSoleImageSet->cameraSet[2].IRLEDStrength = stCameraNight[s32ChnNO].IRLEDStrength;
			pstSoleImageSet->cameraSet[2].IRLEDStrengthEx = stCameraNight[s32ChnNO].IRLEDStrengthEx;
			pstSoleImageSet->cameraSet[2].ChannelMask 	 = (1 << s32ChnNO);
			pstSoleImageSet->cameraSet[2].StructSize		 = structSize;
			if(stCamera[s32ChnNO].LEDEnable == 4)
			{
				pstSoleImageSet->cameraSet[1].LEDEnable = 0;
				pstSoleImageSet->cameraSet[2].LEDEnable = 0;
			}
			else if(stCamera[s32ChnNO].LEDEnable == 3)
			{
				pstSoleImageSet->cameraSet[1].LEDEnable = 1;
				pstSoleImageSet->cameraSet[2].LEDEnable = 1;
			}
			else if(stCamera[s32ChnNO].LEDEnable == 5)
			{
				pstSoleImageSet->cameraSet[1].LEDEnable = 3;
				pstSoleImageSet->cameraSet[2].LEDEnable = 3;
			}
			else
			{
				pstSoleImageSet->cameraSet[1].LEDEnable = 2;
				pstSoleImageSet->cameraSet[2].LEDEnable = 2;
			}

#ifdef SUPPORT_PWM_IRLED_CONTROL
            if(pIpcJParmManage().getFuncSwitch()->LEDType == 2)
            {
                pstSoleImageSet->cameraSet[1].IRLEDNum = 2;
                pstSoleImageSet->cameraSet[2].IRLEDNum = 2;
            }
            else
            {
                pstSoleImageSet->cameraSet[1].IRLEDNum = 1;
                pstSoleImageSet->cameraSet[2].IRLEDNum = 1;
            }
#endif
			pstSoleImageSet->StructSize = sizeof(RSNetNew_CameraModeSet_t);

			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera, false);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCameraBp, stCamera);

			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, stCameraNight, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, stCameraNightBp, stCameraNight);		
			break;
		}
		case DefaultPage_Schedule:
		{
			RSNet_SoleScheduleSet_t *pSoleSchedule = (RSNet_SoleScheduleSet_t *)pSoleDefaultSet;
			RS_U32 structSize = sizeof(RSNet_SoleScheduleSet_t);
			pSoleSchedule->ChannelMask = (1 << s32ChnNO);
			pSoleSchedule->StructSize = structSize;

			RS_U8 NomalRecSchedule[8][48] = {0};
			RS_U8 MotionRecSchedule[8][48] = {0};
			RS_U8 IoRecSchedule[8][48] = {0};
			RS_U8 PirRecSchedule[8][48] = {0};
			RS_U8 SoundAlarmRecSchedule[8][48] = {0};
			for(RS_U8 i = 0; i < MAX_CHN_NUM; i++)
			{
				for(RS_U8 w = 0; w < 7; w++)
				{
					for(RS_U8 h = 0; h < 48; h++)
					{
						if(pIpcJParmManage().getFuncSwitch()->IECustomer != CUSTOMER_SWANN)
						{
							NomalRecSchedule[w][h] = 1; 
							SET_BIT(&pSoleSchedule->HalfHour[w][h], 0);
							MotionRecSchedule[w][h] = 0; 
							CLR_BIT(&pSoleSchedule->HalfHour[w][h], 1);
						}
						else
						{
							NomalRecSchedule[w][h] = 0; 
							CLR_BIT(&pSoleSchedule->HalfHour[w][h], 0);
							MotionRecSchedule[w][h] = 1; 
							SET_BIT(&pSoleSchedule->HalfHour[w][h], 1);
						}
						IoRecSchedule[w][h] = 0; 
						CLR_BIT(&pSoleSchedule->HalfHour[w][h], 2);
						PirRecSchedule[w][h] = 0; 
						CLR_BIT(&pSoleSchedule->HalfHour[w][h], 7);
						SoundAlarmRecSchedule[w][h] = 0; 
						CLR_BIT(&pSoleSchedule->HalfHourExt[w][h], 6);
						if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_HD_PRO || \
						pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_HD_PRO_NORMAL || \
						pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_BNI || \
						pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_UHDPRO)
						{
							MotionRecSchedule[w][h] = 1; 
							SET_BIT(&pSoleSchedule->HalfHour[w][h], 1);
							IoRecSchedule[w][h] = 1; 
							SET_BIT(&pSoleSchedule->HalfHour[w][h], 2);
						}
					}
				}
			}
			
			pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_REC_NORMAL, NomalRecSchedule, 0);
			pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_REC_MOTION, MotionRecSchedule, 0);
			pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_REC_IO, IoRecSchedule, 0);
			pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_REC_PIR, PirRecSchedule, 0);
			pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_REC_SD, SoundAlarmRecSchedule, 0);

			break;
		}
		case DefaultPage_Smart_Schedule:
		{
			RSNet_SoleIntelliRecSchedule_t *pSoleSchedule = (RSNet_SoleIntelliRecSchedule_t *)pSoleDefaultSet;
			RS_U32 structSize = sizeof(RSNet_SoleIntelliRecSchedule_t);

			for(RS_S32 i = 0; i < 7; i++)
			{
				for(RS_S32 j = 0; j < 48; j++)
				{
					SET_BIT(&pSoleSchedule->HalfHour[i][j], 0);
				}
			}
			pSoleSchedule->ChannelMask = (1 << s32ChnNO);
			pSoleSchedule->StructSize = structSize;
			break;
		}
		case DefaultPage_FloodLigh:
		{
			RSNet_SoleFloodLightSet_t *pSoleFloodLight = (RSNet_SoleFloodLightSet_t *)pSoleDefaultSet;
			RS_U32 structSize = sizeof(RSNet_SoleFloodLightSet_t);

			IpcSysJsonPara::PreviewCtrl_t PreviewCtrl, PreviewCtrlBp;
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, PreviewCtrl);
			rs_memcpy_s(&PreviewCtrlBp, sizeof(IpcSysJsonPara::PreviewCtrl_t), &PreviewCtrl, sizeof(IpcSysJsonPara::PreviewCtrl_t));

			IpcSysJsonPara::FloodLightParam_t FloodLightParam, FloodLightParamBp;
			pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, FloodLightParam);
			rs_memcpy_s(&FloodLightParamBp, sizeof(IpcSysJsonPara::FloodLightParam_t), &FloodLightParam, sizeof(IpcSysJsonPara::FloodLightParam_t));

			IpcSysJsonPara::VolumeParam_t volumeParam, volumeParamBp;
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam);
			rs_memcpy_s(&volumeParamBp, sizeof(IpcSysJsonPara::VolumeParam_t), &volumeParam, sizeof(IpcSysJsonPara::VolumeParam_t));

			pSoleFloodLight->BrightTime = FloodLightParam.BrightTime;
			pSoleFloodLight->ChannelMask = (1 << s32ChnNO);
			pSoleFloodLight->FloodLightMode = FloodLightParam.FloodLightMode;
			PreviewCtrl.FlashLight = FloodLightParam.FloodLightMode;
			pSoleFloodLight->FloodLightSwitch = FloodLightParam.FloodLightSwitch;
			pSoleFloodLight->StrobeFrequency = FloodLightParam.StrobeFrequency;
			if(pIpcJParmManage().getFuncSwitch()->IECustomer != CUSTOMER_LOREX)
			{
				pSoleFloodLight->Sensitivity = FloodLightParam.Sensitivity;
				pSoleFloodLight->SensitivityExNight = FloodLightParam.SensitivityExNight;
			}
			pSoleFloodLight->AlarmOutTime = FloodLightParam.AlarmOutTime;
			pSoleFloodLight->AlarmOut = FloodLightParam.AlarmOutManager;
			pSoleFloodLight->RecordDelayTime = FloodLightParam.RecordDelayTime;
			pSoleFloodLight->EmailLink = FloodLightParam.EmailLink;
			pSoleFloodLight->RecordSwitch = FloodLightParam.RecordSwitch;
			pSoleFloodLight->loudAlarmLink = FloodLightParam.loudAlarmLink;
			pSoleFloodLight->SirenSwitch = FloodLightParam.SirenSwitch;
			pSoleFloodLight->SirenTime = FloodLightParam.SirenTime;
			pSoleFloodLight->ColorImageCtrl = FloodLightParam.ColorImageCtrl;
			if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_LOREX)
			{
				volumeParam.SirenVolume = 8;
				volumeParam.LineOutVolume = volumeParam.SirenVolume;
			}
			else if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_SWANN)
			{
				volumeParam.SirenVolume = 9;
			}
			else
			{
				volumeParam.SirenVolume = 5;
			}
			pSoleFloodLight->SirenValue = volumeParam.SirenVolume;
			pSoleFloodLight->FloodLightValue = 50;
			PreviewCtrl.FloodLightValue = pSoleFloodLight->FloodLightValue;
			PreviewCtrl.FlashFrequency = pSoleFloodLight->StrobeFrequency;

			if(pIpcJParmManage().getFuncSwitch()->MotionHalfBlock)
			{
				MotionHalfTransformation(pSoleFloodLight->BlockRegion.RegionSetting3531, FloodLightParam.RegionSetting, RS_FALSE);
				pSoleFloodLight->MbCol		= MOTION_HBLOCK / 2; // Ntsc 60 HZ 44*30
				pSoleFloodLight->MbRow		= MOTION_VBLOCK / 2;
			}
			else
			{
				rs_memcpy_s(pSoleFloodLight->BlockRegion.RegionSetting3531, sizeof(FloodLightParam.RegionSetting), FloodLightParam.RegionSetting, sizeof(FloodLightParam.RegionSetting));
				pSoleFloodLight->MbCol		= MOTION_HBLOCK; // Ntsc 60 HZ 44*30
				pSoleFloodLight->MbRow		= MOTION_VBLOCK;
			}

			pSoleFloodLight->StructSize = structSize;

			//rs_memcpy_s(&pSoleFloodLight->TimeSchedule, sizeof(FloodLightParam.TimeSchedule[s32ChnNO]), &FloodLightParam.TimeSchedule[s32ChnNO], sizeof(FloodLightParam.TimeSchedule[s32ChnNO])); //hdp
			if(0 != memcmp(&PreviewCtrl, &PreviewCtrlBp, sizeof(IpcSysJsonPara::PreviewCtrl_t)))
			{
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, PreviewCtrl, false);
				RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PREVIEW_CTRL, &PreviewCtrlBp, &PreviewCtrl);
			}
			if(0 != memcmp(&volumeParam, &volumeParamBp, sizeof(volumeParam)))
			{
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam, false);
				RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_VOLUME, &volumeParamBp, &volumeParam);
			}
			if(0 != memcmp(&FloodLightParam, &FloodLightParamBp, sizeof(IpcSysJsonPara::FloodLightParam_t)))
			{
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, FloodLightParam, false);
				RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, &FloodLightParamBp, &FloodLightParam);
			}
			break;
		}
		case DefaultPage_PtzSchedule:
		{
			break;
		}
		case DefaultPage_FaceFrontalView:
		{
			RSNet_SoleIntHumanFace_t *pSoleFaceView = (RSNet_SoleIntHumanFace_t*)pSoleDefaultSet;
			RS_U32 structSize = sizeof(RSNet_SoleIntHumanFace_t);
			IpcSysJsonPara::PDFDCCParam_t stFDPara[MAX_CHN_NUM];
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFDPara);

			pSoleFaceView->ChnSwitch			= stFDPara->ChnSwitch;
			pSoleFaceView->AlarmOutTime		= stFDPara->AlarmOutTime;
			pSoleFaceView->RecordDelayTime	= stFDPara->RecordDelayTime;
			pSoleFaceView->AlarmOutManager[0] = stFDPara->AlarmOutManager;

			pSoleFaceView->Record 			= stFDPara->RecordSwitch;
			pSoleFaceView->SendEmail			= stFDPara->EmailLink;
			pSoleFaceView->ShowMessage		= 1;
			pSoleFaceView->RuleScene			= stFDPara->Scene;
			pSoleFaceView->Sensitive			= stFDPara->Sensitive;
			pSoleFaceView->RuleSwitch 		= stFDPara->RuleSwitch;
			pSoleFaceView->RuleType			= stFDPara->RuleType;
			pSoleFaceView->SnapInterval		= stFDPara->SnapInterval;

			if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_SAFE_LOCK)
			{
				pSoleFaceView->DrawLineEnable = stFDPara->DrawLineEnable;
			}
			else
			{
				pSoleFaceView->DrawLineEnable  = 1;
			}
			if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_BORINATO)
			{
				pSoleFaceView->IVALines	= stFDPara->IVALines;
			}
			else
			{
				pSoleFaceView->IVALines	 = 1;
			}
			pSoleFaceView->sendToFTP			= stFDPara->FtpUploadSwitch;

			for(RS_S32 i = 0;i < RS_MAX_RULENUM * 2;i++)
			{
				for(RS_S32 k = 0;k < FD_RULE_POINTS;k++)
				{
					pSoleFaceView->RuleLine[i*FD_RULE_POINTS+k].x1 = stFDPara->RuleLine[i*FD_RULE_POINTS+k].StartX;
					pSoleFaceView->RuleLine[i*FD_RULE_POINTS+k].y1 = stFDPara->RuleLine[i*FD_RULE_POINTS+k].StartY;
					pSoleFaceView->RuleLine[i*FD_RULE_POINTS+k].x2 = stFDPara->RuleLine[i*FD_RULE_POINTS+k].EndX;
					pSoleFaceView->RuleLine[i*FD_RULE_POINTS+k].y2 = stFDPara->RuleLine[i*FD_RULE_POINTS+k].EndY;
				}
			}
			pSoleFaceView->StructSize = structSize;
			pSoleFaceView->SnapModel = stFDPara->pdfd.SnapModel;
			pSoleFaceView->SnapNum = stFDPara->pdfd.SnapFrameNum;
			pSoleFaceView->FaceType = stFDPara->pdfd.FaceType;
			pSoleFaceView->RuleKind = stFDPara->pdfd.RuleKind;

			stFDPara->pdfd.RollRange = 30;
			stFDPara->pdfd.PitchRange = 30;
			stFDPara->pdfd.YawRange = 45;
			stFDPara->pdfd.BlurStage = 100;
			stFDPara->pdfd.MinPixel = 64;

			pSoleFaceView->RollRange = stFDPara->pdfd.RollRange;
			pSoleFaceView->PitchRange = stFDPara->pdfd.PitchRange;
			pSoleFaceView->YawRange = stFDPara->pdfd.YawRange;
			pSoleFaceView->BlurStage = stFDPara->pdfd.BlurStage;
			pSoleFaceView->MinPixel = stFDPara->pdfd.MinPixel;

			break;
		}
		case DefaultPage_FaceMultiView:
		{
			RSNet_SoleIntHumanFace_t *pSoleFaceView = (RSNet_SoleIntHumanFace_t*)pSoleDefaultSet;
			RS_U32 structSize = sizeof(RSNet_SoleIntHumanFace_t);
			IpcSysJsonPara::PDFDCCParam_t stFDPara[MAX_CHN_NUM];
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFDPara);

			pSoleFaceView->ChnSwitch			= stFDPara->ChnSwitch;
			pSoleFaceView->AlarmOutTime		= stFDPara->AlarmOutTime;
			pSoleFaceView->RecordDelayTime	= stFDPara->RecordDelayTime;
			pSoleFaceView->AlarmOutManager[0] = stFDPara->AlarmOutManager;

			pSoleFaceView->Record 			= stFDPara->RecordSwitch;
			pSoleFaceView->SendEmail			= stFDPara->EmailLink;
			pSoleFaceView->ShowMessage		= 1;
			pSoleFaceView->RuleScene			= stFDPara->Scene;
			pSoleFaceView->Sensitive			= stFDPara->Sensitive;
			pSoleFaceView->RuleSwitch 		= stFDPara->RuleSwitch;
			pSoleFaceView->RuleType			= stFDPara->RuleType;
			pSoleFaceView->SnapInterval		= stFDPara->SnapInterval;

			if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_SAFE_LOCK)
			{
				pSoleFaceView->DrawLineEnable = stFDPara->DrawLineEnable;
			}
			else
			{
				pSoleFaceView->DrawLineEnable  = 1;
			}
			if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_BORINATO)
			{
				pSoleFaceView->IVALines	= stFDPara->IVALines;
			}
			else
			{
				pSoleFaceView->IVALines	 = 1;
			}
			pSoleFaceView->sendToFTP			= stFDPara->FtpUploadSwitch;
			for(RS_S32 i = 0;i < RS_MAX_RULENUM * 2;i++)
			{
				for(RS_S32 k = 0;k < FD_RULE_POINTS;k++)
				{
					pSoleFaceView->RuleLine[i*FD_RULE_POINTS+k].x1 = stFDPara->RuleLine[i*FD_RULE_POINTS+k].StartX;
					pSoleFaceView->RuleLine[i*FD_RULE_POINTS+k].y1 = stFDPara->RuleLine[i*FD_RULE_POINTS+k].StartY;
					pSoleFaceView->RuleLine[i*FD_RULE_POINTS+k].x2 = stFDPara->RuleLine[i*FD_RULE_POINTS+k].EndX;
					pSoleFaceView->RuleLine[i*FD_RULE_POINTS+k].y2 = stFDPara->RuleLine[i*FD_RULE_POINTS+k].EndY;
				}
			}
			pSoleFaceView->StructSize = structSize;
			pSoleFaceView->SnapModel = stFDPara->pdfd.SnapModel;
			pSoleFaceView->SnapNum = stFDPara->pdfd.SnapFrameNum;
			pSoleFaceView->FaceType = stFDPara->pdfd.FaceType;
			pSoleFaceView->RuleKind = stFDPara->pdfd.RuleKind;

			stFDPara->pdfd.RollRange = 180;
			stFDPara->pdfd.PitchRange = 180;
			stFDPara->pdfd.YawRange = 180;
			stFDPara->pdfd.BlurStage = 100;
			stFDPara->pdfd.MinPixel = 32;

			pSoleFaceView->RollRange = stFDPara->pdfd.RollRange;
			pSoleFaceView->PitchRange = stFDPara->pdfd.PitchRange;
			pSoleFaceView->YawRange = stFDPara->pdfd.YawRange;
			pSoleFaceView->BlurStage = stFDPara->pdfd.BlurStage;
			pSoleFaceView->MinPixel = stFDPara->pdfd.MinPixel;

			break;
		}
		case DefaultPage_QtAlarmOutSche:
		{
			RSNetNew_SoleAlarmOutScheduleset_t *pSoleSchedule = (RSNetNew_SoleAlarmOutScheduleset_t *)pSoleDefaultSet;
			RS_U32 structSize = sizeof(RSNetNew_SoleAlarmOutScheduleset_t);
			pSoleSchedule->ChannelMask = (1 << s32ChnNO);
			pSoleSchedule->StructSize = structSize;

			RS_U8 MotionAlarmOutRecSchedule[8][48] = {0};
			pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_ALM_MOTION, MotionAlarmOutRecSchedule, 0);

			for(RS_S32 i = 0; i < 7; i++)
			{
				for(RS_S32 j = 0; j < 48; j++)
				{
					if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_HONEYWELL)
					{
						MotionAlarmOutRecSchedule[i][j] = 0;
						pSoleSchedule->AlarmOutScHalfHour[i][j] = 0;
					}
					else
					{
						MotionAlarmOutRecSchedule[i][j] = 1;
						pSoleSchedule->AlarmOutScHalfHour[i][j] = 1;
					}
				}
			}

			pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_ALM_MOTION, MotionAlarmOutRecSchedule, 0);
			break;
		}
		default :
			DEBUG("This pagetype is not implement,u8Page=%d",u8Page);
			break;
	}

	return 0;
}
#endif
RS_S32 RsPrivate::LensCoverParamAdapter(RS_VOID *pSoleODSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pSoleODSet)
	{
		return -1;
	}
	RSNet_SoleODParam_t* pSoleOD = (RSNet_SoleODParam_t*)pSoleODSet;
	RS_U32 structSize = sizeof(RSNet_SoleODParam_t);
	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::ODParam_t* pOdParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::ODParam_t>(IpcSysJsonPara::TYPE_ALARM_OD);
		const IpcSysJsonPara::ODParam_t* pOdParam = NULL;
		GetStructPtrM(pOdParam, IpcSysJsonPara::ODParam_t, IpcSysJsonPara::TYPE_ALARM_OD);
		pSoleOD->ODSwitch    = pOdParam[s32ChnNO].ODSwitch;
		pSoleOD->Sensitivity = pOdParam[s32ChnNO].Sensitivity;
		pSoleOD->EmailLink   = pOdParam[s32ChnNO].EmailLink;
		pSoleOD->Alarmout	 = pOdParam[s32ChnNO].AlarmOutManager;
		pSoleOD->LatchTime   = pOdParam[s32ChnNO].AlarmOutTime;
		pSoleOD->ChannelMask = (1 << s32ChnNO);
		pSoleOD->StructSize  = structSize;
		pSoleOD->sendToFTP	 = pOdParam[s32ChnNO].FtpUploadSwitch;
	}
	else
	{
		IpcSysJsonPara::ODParam_t OdParam[MAX_CHN_NUM], OdParamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OD, OdParam);
		rs_memcpy_s(OdParamBp, sizeof(IpcSysJsonPara::ODParam_t), OdParam, sizeof(IpcSysJsonPara::ODParam_t));

		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(CHK_BIT_UNINT(&pSoleOD->ChannelMask, i))
			{
				if(size < structSize)
				{
					IpcSysJsonPara::ODParam_t tmpOdParam;
					LensCoverParamAdapter(&tmpOdParam, i, ParamToNet, 0);
				}

				OdParam[i].ODSwitch	   = pSoleOD->ODSwitch;
				OdParam[i].Sensitivity = pSoleOD->Sensitivity;
				OdParam[i].EmailLink   = pSoleOD->EmailLink;
				OdParam[i].AlarmOutManager = pSoleOD->Alarmout;
				OdParam[i].AlarmOutTime		 = pSoleOD->LatchTime;
				OdParam[i].FtpUploadSwitch	 = pSoleOD->sendToFTP;
				if(i == MAX_CHN_NUM-1)
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OD, OdParam, true);
					RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_OD, OdParamBp, OdParam);
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OD, OdParam, false);
				}
				break;
			}
		}
	}
	return 0;
}

RS_S32 RsPrivate::NetAbnormalParamAdapter(RS_VOID *pNetAlarmSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pNetAlarmSet)
	{
		return -1;
	}

	RSNet_NetBreakSet_t *pNetParam = (RSNet_NetBreakSet_t *)pNetAlarmSet;

	if (bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::NetAbnormalParam_t * pParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetAbnormalParam_t>(IpcSysJsonPara::TYPE_ALARM_NET);
		const IpcSysJsonPara::NetAbnormalParam_t* pParam = NULL;
		GetStructPtrM(pParam, IpcSysJsonPara::NetAbnormalParam_t, IpcSysJsonPara::TYPE_ALARM_NET);
		rs_memset_s(pNetParam, sizeof(IpcSysJsonPara::NetAbnormalParam_t), 0, sizeof(IpcSysJsonPara::NetAbnormalParam_t));
		pNetParam->ChnSwitch=pParam->netBreakSwitch;
		pNetParam->AlarmOut=pParam->netBreakAlarmOut[0];
		pNetParam->IPPushableSwitch=pParam->ipPusableSwitch;
		pNetParam->IPPushableAlarmOut=pParam->ipPusableAlarmOut[0];
		pNetParam->StructSize = sizeof(RSNet_NetBreakSet_t);
	}
	else
	{
		IpcSysJsonPara::NetAbnormalParam_t param;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_NET, param);
		rs_memset_s(&param, sizeof(IpcSysJsonPara::NetAbnormalParam_t), 0, sizeof(IpcSysJsonPara::NetAbnormalParam_t));
		param.netBreakSwitch=pNetParam->ChnSwitch;
		param.netBreakAlarmOut[0]=pNetParam->AlarmOut;
		param.ipPusableSwitch=pNetParam->IPPushableSwitch;
		param.ipPusableAlarmOut[0]=pNetParam->IPPushableAlarmOut;
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_NET, param, true);
	}

	return 0;
}

#ifdef _SUPPORT_NETWORK_P2PPUSH_
RS_S32 RsPrivate::P2pIDParamAdapter(RS_VOID *pSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pSet)
	{
		return -1;
	}

	RSNet_P2pQrCodeIdSet_t *pstP2pParamSet = (RSNet_P2pQrCodeIdSet_t *)pSet;
	RS_U32 structSize = sizeof(RSNet_P2pQrCodeIdSet_t);

	if (bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::P2PParam_t * pstP2pParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::P2PParam_t>(IpcSysJsonPara::TYPE_NETWORK_P2P);
		const IpcSysJsonPara::P2PParam_t* pstP2pParam = NULL;
		GetStructPtrM(pstP2pParam, IpcSysJsonPara::P2PParam_t, IpcSysJsonPara::TYPE_NETWORK_P2P);
		rs_memcpy_s(pstP2pParamSet->QrCodeID, sizeof(pstP2pParam->Uid), pstP2pParam->Uid, sizeof(pstP2pParam->Uid));
		pstP2pParamSet->StructSize = structSize;
	}
	else
	{
		#if defined(_RSPRIVATE_SET_)
		IpcSysJsonPara::Rsp2pFlashParam_t pstP2pFlashParam = {0};
		FlashManage::Instance()->ReadFlash(FlashManage::P2PParam_E, &pstP2pFlashParam, sizeof(IpcSysJsonPara::Rsp2pFlashParam_t));
		rs_memcpy_s(pstP2pFlashParam.P2PParamSet.Uid, sizeof(pstP2pFlashParam.P2PParamSet.Uid), pstP2pParamSet->QrCodeID, sizeof(pstP2pFlashParam.P2PParamSet.Uid));
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_P2P, pstP2pFlashParam.P2PParamSet, true);
		FlashManage::Instance()->WriteFlash(FlashManage::P2PParam_E, &pstP2pFlashParam, sizeof(IpcSysJsonPara::Rsp2pFlashParam_t));
		#endif
	}
	return 0;
}
#endif

RS_S32 RsPrivate::VoiceParamAdapter(RS_VOID *pVoiceSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pVoiceSet)
	{
		return -1;
	}
	RSNet_VoiceSet_t* pVoice = (RSNet_VoiceSet_t*)pVoiceSet;
	RS_U32 structSize = sizeof(RSNet_VoiceSet_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::VolumeParam_t* pstVolume = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::VolumeParam_t>(IpcSysJsonPara::TYPE_RECORD_VOLUME);
		const IpcSysJsonPara::VolumeParam_t* pstVolume = NULL;
		GetStructPtrM(pstVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
		pVoice->Audio         = pstVolume->AudioSwitch;
		pVoice->LineOutVolume = pstVolume->LineOutVolume;
		pVoice->MicInVolume   = pstVolume->MicInVolume;
		pVoice->AdecEncoding  = pstVolume->Audiotype;
		pVoice->Bitrate       = pstVolume->AudioBitRate;
		pVoice->AdecEncodingSupport = (0x1 << AT_G711A | 0x1 << AT_G711U);


         
		pVoice->AdecEncodingSupport &= ~(0x1 << AT_ADPCM | 0x1 << AT_G726_24K | 0x1 << AT_G726_32K | 0x1 << AT_G726_40K);

		pVoice->StructSize    = structSize;
	}
	else
	{
		if(size < structSize)
		{
			RSNet_VoiceSet_t tmpVoiceset;
			VoiceParamAdapter(&tmpVoiceset, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pVoice+size, structSize-size, (RS_S8*)&tmpVoiceset+size, structSize-size);
		}

		IpcSysJsonPara::VolumeParam_t volumeParam, volumeBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam);
		rs_memcpy_s(&volumeBp, sizeof(IpcSysJsonPara::VolumeParam_t), &volumeParam, sizeof(IpcSysJsonPara::VolumeParam_t));
		//volumeParam.AudioSwitch   = pVoice->Audio;
		volumeParam.Audiotype	  = pVoice->AdecEncoding;
		volumeParam.AudioBitRate  = AudioBR_64k;
		volumeParam.LineOutVolume = pVoice->LineOutVolume;
		
		volumeParam.MicInVolume   = pVoice->MicInVolume;
		m_pMainThread->ChangeAllStreamVolSwitch(volumeBp.AudioSwitch, volumeParam.AudioSwitch);
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_VOLUME, &volumeBp, &volumeParam);
	}
	return 0;
}

RS_S32 RsPrivate::ColorCtrl( RS_S32 s32ChnNO, RS_U32 u32Chnroma, RS_U32 u32Bightness, RS_U32 u32Contrast, RS_U32 u32Saturation)
{
	DEBUG("OK");
#if 0
	IpcSysJsonPara::ColorParam_t ColorParam[MAX_CHN_NUM], ColorParamBp[MAX_CHN_NUM];
	IpcSysJsonPara::ColorParam_t BlackWhiteColorParam[MAX_CHN_NUM], BlackWhiteColorParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParam);
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_BLACKWHITE_COLOR, BlackWhiteColorParam);

	rs_memcpy_s(ColorParamBp, sizeof(IpcSysJsonPara::ColorParam_t), ColorParam, sizeof(IpcSysJsonPara::ColorParam_t));
	rs_memcpy_s(BlackWhiteColorParamBp, sizeof(IpcSysJsonPara::ColorParam_t), BlackWhiteColorParam, sizeof(IpcSysJsonPara::ColorParam_t));

	ColorParam[0].Hue		= u32Chnroma > 256 ? 256 : u32Chnroma;
	ColorParam[0].Bright	= u32Bightness > 256 ? 256 : u32Bightness;
	ColorParam[0].Contrast	= u32Contrast > 256 ? 256 : u32Contrast;
	ColorParam[0].Saturation = u32Saturation > 256 ? 256 : u32Saturation;

	BlackWhiteColorParam[0].Hue		= u32Chnroma > 256 ? 256 : u32Chnroma;
	BlackWhiteColorParam[0].Bright	= u32Bightness > 256 ? 256 : u32Bightness;
	BlackWhiteColorParam[0].Contrast	= u32Contrast > 256 ? 256 : u32Contrast;
	BlackWhiteColorParam[0].Saturation = u32Saturation > 256 ? 256 : u32Saturation;

	if(IrCutEngine::Instance()->getCurIRstate(0) == 0 && \
	    pIpcJParmManage().getFuncSwitch()->BlackWhiteColorEnable== RS_TRUE)
	{
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_BLACKWHITE_COLOR, BlackWhiteColorParam, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_BLACKWHITE_COLOR, BlackWhiteColorParam, BlackWhiteColorParamBp);
	}
	else
	{
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParam, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_COLOR, ColorParam, ColorParamBp);
	}
#endif
	return 0;
}

RS_S32 RsPrivate::FeaturesTest( RS_U32 u32Features)
{
	if(pIpcJParmManage().getFuncSwitch()->DualTalkEnable == 1)
	{
		return 1;
	}
	else
	{
		return 0;
	}
}
RS_S32 RsPrivate::IPCLoadDefault(void)
{
	DEBUG("OK");
	if(pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct == RS_TRUE)
	{
		
		DEBUG("Clear point times num!");
		IpcSysJsonPara::DomeParam_t stDomeParam = {0};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);
		stDomeParam.stDomePointParam.u32PointTimesNum = 0;
		//pIpcJParmManage().SetParameter(IpcSysJsonPara::TYPE_PTZ, &stDomeParam, true);
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, true);

		
		DEBUG("Clear belt times!");
		IpcSysJsonPara::PTZ_INFO_S pPtzParam = {0};
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
		pPtzParam.panBeltTimes = 0;
		pPtzParam.tiltBeltTimes = 0;
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);
		//PtzManager::Instance()->ptzControl(PTZ_BELTS_TIMES_CLEAR, 0, 0);
	}
	TimerPool::singleShot(3000, std::bind(&MainThread::RestoreFactory, pCMainThread()), TDT_NewDriver);
	return 0;
}

RS_BOOL RsPrivate::GetChPlaybackAuth(S32 s32ChnNO, S8* UserName)
{
	if(!UserName || (s32ChnNO < 0 || s32ChnNO > MAX_CHN_NUM))
	{
		return RS_FALSE;
	}

	RS_S32 s32UserID = -1;

	//const IpcSysJsonPara::UserParam_t *pstUserParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::UserParam_t>(IpcSysJsonPara::TYPE_SYSTEM_USER);
	const IpcSysJsonPara::UserParam_t* pstUserParam = NULL;
	GetStructPtrM(pstUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
	for(RS_S32 i = 0; i < MAX_USER_NUM; i++)
	{
		if(strcmp(UserName, pstUserParam[i].UserName) == 0)
		{
			s32UserID = i;
			break;
		}
	}

	if((s32UserID < 0) || \
        (pstUserParam[s32UserID].PlayBackChannel == 0 || \
        pstUserParam[s32UserID].UserPlayBack == 0 || \
        !CHK_BIT_BYTE(&pstUserParam[s32UserID].UserSetRight, 7)))
	{
		return RS_FALSE;
	}

	return RS_TRUE;
}
RS_S32 RsPrivate::GetRsPushAppInfo(RS_VOID *pAppinfo)
{
	//const IpcSysJsonPara::PushInfoParam_t* pstPushParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PushInfoParam_t>(IpcSysJsonPara::TYPE_NETWORK_PUSH);
	const IpcSysJsonPara::PushInfoParam_t* pstPushParam = NULL;
	GetStructPtrM(pstPushParam, IpcSysJsonPara::PushInfoParam_t, IpcSysJsonPara::TYPE_NETWORK_PUSH);
	rs_memcpy_s(pAppinfo, sizeof(IpcSysJsonPara::PushInfoParam_t)*MAX_PUSH_NUM, pstPushParam, sizeof(IpcSysJsonPara::PushInfoParam_t)*MAX_PUSH_NUM); 
	DEBUG("------->>>>rstoke=%s", pstPushParam[0].device_token);
	return 0;
}

RS_S32 RsPrivate::ResetRsPushAppInfo()
{
	return 0;
}

BOOL RsPrivate::IsEncodeEnabled(char msgversion)
{
	switch(msgversion)
	{
		case 0:
			return RS_FALSE;
			break;
		case 2:
			return RS_TRUE;
			break;
		case 3:
			return RS_TRUE;
			break;
		default:
			break;
	}
	return -1;
}

RS_S32 RsPrivate::PushInfoParamAdapter(RS_VOID *pPushInfoSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");

	RSNet_PushInfo_t *pPushInfo= (RSNet_PushInfo_t*)pPushInfoSet;
	int i = 0;


	if(bDirection == ParamToNet)
	{
		if (pPushInfo != NULL)
		{
			return -1;
		}
	}
	else
	{
		if (pPushInfo != NULL)
		{
			IpcSysJsonPara::PushInfoParam_t Pushparam[MAX_PUSH_NUM];
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_PUSH, Pushparam);
			//const IpcSysJsonPara::KeyParam_t* pKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
			const IpcSysJsonPara::KeyParam_t* pKeyParam = NULL;
			GetStructPtrM(pKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
			DEBUG("devtoke=%s",pPushInfo->device_token);
			DEBUG("apikey=%s",pPushInfo->api_key);
			DEBUG("flag=%d",pPushInfo->push_flag);
			for(i = 0; i < MAX_PUSH_NUM; i++)
			{
				if(Pushparam[i].push_flag == 1 && strlen(Pushparam[i].channel_id) > 1)
				{
					DEBUG(" i %d  devtoke=%s",i,Pushparam[i].device_token);
					DEBUG(" i %d  channel_id=%s",i,Pushparam[i].channel_id);
					DEBUG("i %d	apikey=%s",i,Pushparam[i].api_key);
					DEBUG(" i   %d  flag=%d",i,Pushparam[i].push_flag);
					if(strcmp(Pushparam[i].channel_id, pPushInfo->channel_id) == 0
							&& strcmp(Pushparam[i].api_key, pPushInfo->api_key) == 0)
					{
						if(pPushInfo->push_flag == 0)
						{
							rs_memset_s(&Pushparam[i], sizeof(RSNet_PushInfo_t), 0, sizeof(RSNet_PushInfo_t));
							DEBUG("-------------------- ");
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_PUSH, Pushparam, true);
							return 0;
						}
						else
						{
							if (i >= 0 && i < MAX_PUSH_NUM)
								rs_memcpy_s(&Pushparam[i], sizeof(IpcSysJsonPara::PushInfoParam_t), pPushInfo, sizeof(IpcSysJsonPara::PushInfoParam_t));
							if(Pushparam[i].deviece_name[0] == '\0')
							{
								rs_memcpy_s(Pushparam[i].deviece_name, 256, pKeyParam->DeviceName, sizeof(pKeyParam->DeviceName));
							}
							DEBUG("-------------------- ");
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_PUSH, Pushparam, true);
							return 0;
						}
					}
					else
					{
						if(strcmp(Pushparam[i].channel_id, pPushInfo->channel_id) == 0
								|| strcmp(Pushparam[i].api_key, pPushInfo->api_key) == 0)
						{
							if(pPushInfo->push_flag == 0)
							{
								rs_memset_s(&Pushparam[i], sizeof(RSNet_PushInfo_t), 0, sizeof(RSNet_PushInfo_t));
								DEBUG("-------------------- ");
								SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_PUSH, Pushparam, true);
								return 0;
							}
						}
					}
				}
			}

			if(pPushInfo->push_flag == 0)  
				return 0;

			for(i = 0; i < MAX_PUSH_NUM; i++)
			{
				if(Pushparam[i].push_flag != 1 )
				{
					if(pPushInfo->push_flag == 1)
					{
						DEBUG("------->>>>i=%d, toke=%s",i,pPushInfo->device_token);
						if (i >= 0 && i < MAX_PUSH_NUM)
							rs_memcpy_s(&Pushparam[i], sizeof(IpcSysJsonPara::PushInfoParam_t), pPushInfo, sizeof(IpcSysJsonPara::PushInfoParam_t));
						if(Pushparam[i].deviece_name[0] == '\0')
						{
							rs_memcpy_s(Pushparam[i].deviece_name, 256, pKeyParam->DeviceName, sizeof(pKeyParam->DeviceName));
						}
						DEBUG("--->>>>rstoke=%s", Pushparam[i].device_token);
						break;
					}
				}
			}
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_PUSH, Pushparam, true);
		}
	}
	if(i == MAX_PUSH_NUM)
	{
		DEBUG("func[%s]-------------------- %d\n",__func__,__LINE__);
		return -1;
	}

	return 0;
}

#ifndef __PLATFORM_MTK_SSC335X__
RS_S32 RsPrivate::IPV6ParamAdapter(RS_VOID *pIpv6InfoSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pIpv6InfoSet)
	{
		return -1;
	}

	RSNet_IPV6_t *pstIpv6ParamSet = (RSNet_IPV6_t *)pIpv6InfoSet;

	if (bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::Ipv6setting_t* pstIpv6 = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::Ipv6setting_t>(IpcSysJsonPara::TYPE_NETWORK_IPV6);
		const IpcSysJsonPara::Ipv6setting_t* pstIpv6 = NULL;
		GetStructPtrM(pstIpv6, IpcSysJsonPara::Ipv6setting_t, IpcSysJsonPara::TYPE_NETWORK_IPV6);
		pstIpv6ParamSet->StructSize = sizeof(RSNet_IPV6_t);
		pstIpv6ParamSet->prefixlen = pstIpv6->prefixlen;
		rs_strcpy_s(pstIpv6ParamSet->Local_ipv6_addr, sizeof(pstIpv6ParamSet->Local_ipv6_addr), pstIpv6->Local_ipv6_addr);
		rs_strcpy_s(pstIpv6ParamSet->Global_ipv6_addr, sizeof(pstIpv6ParamSet->Global_ipv6_addr), pstIpv6->Global_ipv6_addr);
		rs_strcpy_s(pstIpv6ParamSet->ipv6_dns_addr, sizeof(pstIpv6ParamSet->ipv6_dns_addr), pstIpv6->ipv6_dns1_addr);
	}
	else
	{
		IpcSysJsonPara::Ipv6setting_t stIpv6;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPV6, stIpv6);
		stIpv6.prefixlen = pstIpv6ParamSet->prefixlen;
		rs_strcpy_s(stIpv6.Local_ipv6_addr, sizeof(stIpv6.Local_ipv6_addr), pstIpv6ParamSet->Local_ipv6_addr);
		rs_strcpy_s(stIpv6.Global_ipv6_addr, sizeof(stIpv6.Global_ipv6_addr), pstIpv6ParamSet->Global_ipv6_addr);
		rs_strcpy_s(stIpv6.ipv6_dns1_addr, sizeof(stIpv6.ipv6_dns1_addr), pstIpv6ParamSet->ipv6_dns_addr);
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPV6, stIpv6, true);
		m_pMainThread->SetIPV6Addr(&stIpv6);
	}
	return 0;
}
#endif
RS_S32 RsPrivate::CapSetParamAdapter(RS_VOID *pCapParamSet, RS_S32 s32Chn, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pCapParamSet || (s32Chn < 0 || s32Chn >= MAX_CHN_NUM))
	{
		return -1;
	}

	RSNet_SoleCaptureSet_t *pstCaptureSet = (RSNet_SoleCaptureSet_t *)pCapParamSet;

	if (bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::CaptureParam_t* pstCaptrueParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CaptureParam_t>(IpcSysJsonPara::TYPE_RECORD_CAPTURE);
		const IpcSysJsonPara::CaptureParam_t* pstCaptrueParam = NULL;
		GetStructPtrM(pstCaptrueParam, IpcSysJsonPara::CaptureParam_t, IpcSysJsonPara::TYPE_RECORD_CAPTURE);

		pstCaptureSet->ChnEnable = pstCaptrueParam[s32Chn].ChnSwitch;
		pstCaptureSet->ManualEnable = pstCaptrueParam[s32Chn].ManualSwitch;
		pstCaptureSet->StreamType = pstCaptrueParam[s32Chn].StreamType;
		pstCaptureSet->NormalCapInterv = pstCaptrueParam[s32Chn].NormalCapInterval;
		pstCaptureSet->AlarmCapInterv = pstCaptrueParam[s32Chn].AlarmCapInterval;
		pstCaptureSet->HideStreamType = 1;	
		pstCaptureSet->ChannelMask = (1 << s32Chn);
		pstCaptureSet->StructSize = sizeof(RSNet_SoleCaptureSet_t);
	}
	else
	{
		if(size < sizeof(RSNet_SoleCaptureSet_t))
		{
			RSNet_SoleCaptureSet_t tmpCaptrueParam;
			CapSetParamAdapter(&tmpCaptrueParam, 0, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pstCaptureSet + size, sizeof(RSNet_SoleCaptureSet_t) - size, (RS_S8*)&tmpCaptrueParam + size, sizeof(RSNet_SoleCaptureSet_t) - size);
		}

		IpcSysJsonPara::CaptureParam_t stCaptureParam[MAX_CHN_NUM], stCaptureParamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_CAPTURE, stCaptureParam);
		rs_memcpy_s(&stCaptureParamBp, sizeof(IpcSysJsonPara::CaptureParam_t), &stCaptureParam, sizeof(IpcSysJsonPara::CaptureParam_t)*MAX_CHN_NUM);

		stCaptureParam[s32Chn].ChnSwitch = pstCaptureSet->ChnEnable;
		stCaptureParam[s32Chn].ManualSwitch = pstCaptureSet->ManualEnable;
		stCaptureParam[s32Chn].StreamType = pstCaptureSet->StreamType;
		stCaptureParam[s32Chn].NormalCapInterval = pstCaptureSet->NormalCapInterv;
		stCaptureParam[s32Chn].AlarmCapInterval = pstCaptureSet->AlarmCapInterv;

		if(memcmp(stCaptureParam, stCaptureParamBp, sizeof(IpcSysJsonPara::CaptureParam_t)*MAX_CHN_NUM) != 0)
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_CAPTURE, stCaptureParam, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_CAPTURE, stCaptureParamBp, stCaptureParam);
		}
	}

	return 0;
}

RS_S32 RsPrivate::PtzParamAdapter(RS_VOID* pSolePtzSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pSolePtzSet)
	{
		return -1;
	}

	RSNet_SolePTZSet_t *pSolePtzset = (RSNet_SolePTZSet_t *)pSolePtzSet;
	//const IpcSysJsonPara::Ptz_Set_t* pstPtzSet = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::Ptz_Set_t>(IpcSysJsonPara::TYPE_PTZ_SETING);
	const IpcSysJsonPara::Ptz_Set_t* pstPtzSet = NULL;
	GetStructPtrM(pstPtzSet, IpcSysJsonPara::Ptz_Set_t, IpcSysJsonPara::TYPE_PTZ_SETING);


	if ( bDirection == ParamToNet)
	{
		pSolePtzset->Protocol =  pstPtzSet->UnitPtz[0].Protocol;
		pSolePtzset->Baudrate = pstPtzSet->UnitPtz[0].Baudrate;
		pSolePtzset->DataBit = pstPtzSet->UnitPtz[0].DataBit;
		pSolePtzset->StopBit = pstPtzSet->UnitPtz[0].StopBit;
		pSolePtzset->Check = pstPtzSet->UnitPtz[0].Check;
		pSolePtzset->Number = pstPtzSet->UnitPtz[0].Number;
		pSolePtzset->EnablePtzCruise = pstPtzSet->UnitPtz[0].EnablePtzCruise;
		pSolePtzset->ChannelMask = 1;
		pSolePtzset->StructSize = sizeof(RSNet_SolePTZSet_t);
	}
	else //NetToParam
	{
		IpcSysJsonPara::Ptz_Set_t ptzset, ptzsetBp;
		rs_memcpy_s(&ptzsetBp, sizeof(IpcSysJsonPara::Ptz_Set_t), pstPtzSet, sizeof(IpcSysJsonPara::Ptz_Set_t));
		ptzset.UnitPtz[0].Protocol = pSolePtzset->Protocol;
		ptzset.UnitPtz[0].Baudrate = pSolePtzset->Baudrate;
		ptzset.UnitPtz[0].DataBit  = pSolePtzset->DataBit ;
		ptzset.UnitPtz[0].StopBit  = pSolePtzset->StopBit ;
		ptzset.UnitPtz[0].Check    = pSolePtzset->Check  ;
		//ptzset.UnitPtz[0].Number   = pSolePtzset->Number  ;
		ptzset.UnitPtz[0].EnablePtzCruise = pSolePtzset->EnablePtzCruise;

		if(0 != memcmp(&ptzset, &ptzsetBp, sizeof(IpcSysJsonPara::Ptz_Set_t)))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SETING, ptzset, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PTZ_SETING, &ptzset, &ptzsetBp);
		}
	}

	return 0;
}

RS_S32 RsPrivate::AutoFocusParamAdapter(RS_VOID* pSoleAutoFocusSet, RS_S32 s32ChnNO,BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pSoleAutoFocusSet)
	{
		return -1;
	}

	RS_U32 structSize	= sizeof(RSNet_IPCAutoFocusInfo_t);
	RSNet_IPCAutoFocusInfo_t* pSoleAutoFocusset = (RSNet_IPCAutoFocusInfo_t*)pSoleAutoFocusSet;
	//const IpcSysJsonPara::AUTO_FOCUS_INFO_T* AutoFocusParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::AUTO_FOCUS_INFO_T>(IpcSysJsonPara::TYPE_AUTOFOCUS_INFO);
	const IpcSysJsonPara::AUTO_FOCUS_INFO_T* AutoFocusParam = NULL;
	GetStructPtrM(AutoFocusParam, IpcSysJsonPara::AUTO_FOCUS_INFO_T, IpcSysJsonPara::TYPE_AUTOFOCUS_INFO);
	if(bDirection == ParamToNet)
	{
		pSoleAutoFocusset->AFMode  			= AutoFocusParam->AFMode;
		pSoleAutoFocusset->LensInitSwitch 	= AutoFocusParam->LensInitSwitch;
		pSoleAutoFocusset->PowerMode 		= AutoFocusParam->PowerMode;
		pSoleAutoFocusset->TDNAFSwitch 		= AutoFocusParam->TDNAFSwitch;

		pSoleAutoFocusset->channel 			= (1 << s32ChnNO);
		pSoleAutoFocusset->structsize		= structSize;
		DEBUG("AFMode:%d,LensInitSwitch:%d,PowerMode:%d,TDNAFSwitch:%d\n\n\n\n",\
			pSoleAutoFocusset->AFMode,pSoleAutoFocusset->LensInitSwitch,pSoleAutoFocusset->PowerMode,pSoleAutoFocusset->TDNAFSwitch );
	}
	else
	{
		IpcSysJsonPara::AUTO_FOCUS_INFO_T pAutoFocusSet;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_AUTOFOCUS_INFO, pAutoFocusSet);
		if(size < structSize)
		{
			RSNet_IPCAutoFocusInfo_t tmpIPCAutoFocus;
			AutoFocusParamAdapter(&tmpIPCAutoFocus,0, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pSoleAutoFocusset+size, structSize-size, (RS_S8*)&tmpIPCAutoFocus+size, structSize-size);
		}
		pAutoFocusSet.AFMode 			= pSoleAutoFocusset->AFMode;
		pAutoFocusSet.LensInitSwitch 	= pSoleAutoFocusset->LensInitSwitch;
		pAutoFocusSet.PowerMode 		= pSoleAutoFocusset->PowerMode;
		pAutoFocusSet.TDNAFSwitch		= pSoleAutoFocusset->TDNAFSwitch;
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_AUTOFOCUS_INFO,pAutoFocusSet,true);
	}
	return 0;
}

RS_S32 RsPrivate::FishEyeParamAdapter(RS_VOID *pFishEyeSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pFishEyeSet)
	{
		return -1;
	}
#if 0
	 
	RSNet_FishEye_t* pSoleFishEye = (RSNet_FishEye_t*)pFishEyeSet;
	//const IpcSysJsonPara::FishEyeParam_t* pFishEyeParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::FishEyeParam_t>(IpcSysJsonPara::TYPE_FISHEYE_SET);
	const IpcSysJsonPara::FishEyeParam_t* pFishEyeParam = NULL;
	GetStructPtrM(pFishEyeParam, IpcSysJsonPara::FishEyeParam_t, IpcSysJsonPara::TYPE_FISHEYE_SET);
	RS_U32 structSize = sizeof(RSNet_FishEye_t);
	int i = 0, j = 0;

	if(bDirection == ParamToNet)
	{

		pSoleFishEye->StructSize = structSize;
		pSoleFishEye->code_mode  = pFishEyeParam->code_mode;
		pSoleFishEye->mode[0].mount_mode = pFishEyeParam->mode[0].mount_mode;
		pSoleFishEye->mode[0].init_angle = pFishEyeParam->mode[0].init_angle;
		pSoleFishEye->mode[0].show_mode = pFishEyeParam->mode[0].show_mode;

		pSoleFishEye->mode[1].mount_mode = pFishEyeParam->mode[1].mount_mode;
		pSoleFishEye->mode[1].init_angle = pFishEyeParam->mode[1].init_angle;
		pSoleFishEye->mode[1].show_mode = pFishEyeParam->mode[1].show_mode;


		for(i = 0; i < 2; i++)
        {
            for(j = 0; j < 4; j++)
            {
                DEBUG("1hhhh i %d, j %d...... x %d, %d\r\n", i, j, pFishEyeParam->mode1_pos[i][j].x, pFishEyeParam->mode1_pos[i][j].y);
            }
            for(j = 0; j < 4; j++)
            {
                DEBUG("2hhhh i %d, j %d...... x %d, %d\r\n", i, j, pFishEyeParam->mode2_pos[i][j].x, pFishEyeParam->mode2_pos[i][j].y);
            }
            for(j = 0; j < 4; j++)
            {
                DEBUG("3hhhh i %d, j %d...... x %d, %d\r\n", i, j, pFishEyeParam->mode3_pos[i][j].x, pFishEyeParam->mode3_pos[i][j].y);
            }
        }


        if(pSoleFishEye->mode[pSoleFishEye->code_mode].mount_mode == 0)
        {
            if(pSoleFishEye->mode[pSoleFishEye->code_mode].show_mode == 2)
            {
                for(j = 0; j < 4; j++)
                {
                    pSoleFishEye->pos[j].x = pFishEyeParam->mode1_pos[1][j].x;
                    pSoleFishEye->pos[j].y = pFishEyeParam->mode1_pos[1][j].y;
                }
            }
            else if(pSoleFishEye->mode[pSoleFishEye->code_mode].show_mode == 3)
            {
                for(j = 0; j < 4; j++)
                {
                    pSoleFishEye->pos[j].x = pFishEyeParam->mode1_pos[0][j].x;
                    pSoleFishEye->pos[j].y = pFishEyeParam->mode1_pos[0][j].y;
                }
            }
        }
        else if(pSoleFishEye->mode[pSoleFishEye->code_mode].mount_mode == 1)
        {
            if(pSoleFishEye->mode[pSoleFishEye->code_mode].show_mode == 2)
            {
                for(j = 0; j < 4; j++)
                {
                    pSoleFishEye->pos[j].x = pFishEyeParam->mode2_pos[1][j].x;
                    pSoleFishEye->pos[j].y = pFishEyeParam->mode2_pos[1][j].y;
                }
            }
            else if(pSoleFishEye->mode[pSoleFishEye->code_mode].show_mode == 3)
            {
                for(j = 0; j < 4; j++)
                {
                    pSoleFishEye->pos[j].x = pFishEyeParam->mode2_pos[0][j].x;
                    pSoleFishEye->pos[j].y = pFishEyeParam->mode2_pos[0][j].y;
                }
            }
        }
        else if(pSoleFishEye->mode[pSoleFishEye->code_mode].mount_mode == 2)
        {
            if(pSoleFishEye->mode[pSoleFishEye->code_mode].show_mode == 2)
            {
                for(j = 0; j < 4; j++)
                {
                    pSoleFishEye->pos[j].x = pFishEyeParam->mode3_pos[1][j].x;
                    pSoleFishEye->pos[j].y = pFishEyeParam->mode3_pos[1][j].y;
                }
            }
            else if(pSoleFishEye->mode[pSoleFishEye->code_mode].show_mode == 3)
            {
                for(j = 0; j < 4; j++)
                {
                    pSoleFishEye->pos[j].x = pFishEyeParam->mode3_pos[0][j].x;
                    pSoleFishEye->pos[j].y = pFishEyeParam->mode3_pos[0][j].y;
                }
            }
        }

        for(i = 0; i < 4; i++)
        {
            pSoleFishEye->pos[i].w = 1920;
            pSoleFishEye->pos[i].h = 1080;
        }

		#if 0   
		DEBUG("get FishEyeParam.code_mode = %d\n",pSoleFishEye->code_mode);
		DEBUG("pSoleFishEye.mode[0].mount_mode = %d\n",pSoleFishEye->mode[0].mount_mode);
		DEBUG("pSoleFishEye->mode[0].show_mode = %d\n",pSoleFishEye->mode[0].show_mode);

		DEBUG("pSoleFishEye.mode[1].mount_mode = %d\n",pSoleFishEye->mode[1].mount_mode);
		DEBUG("pSoleFishEye->mode[1].show_mode = %d\n",pSoleFishEye->mode[1].show_mode);

		DEBUG("pSoleFishEye->pos[0].x = %d, y = %d\n",pSoleFishEye->pos[0].x, pSoleFishEye->pos[0].y);
		DEBUG("pSoleFishEye->pos[1].x = %d, y = %d\n",pSoleFishEye->pos[1].x, pSoleFishEye->pos[1].y);
		DEBUG("pSoleFishEye->pos[2].x = %d, y = %d\n",pSoleFishEye->pos[2].x, pSoleFishEye->pos[2].y);
		DEBUG("pSoleFishEye->pos[3].x = %d, y = %d\n",pSoleFishEye->pos[3].x, pSoleFishEye->pos[3].y);

        RS_S32 x1 = 0, y1 = 0;
        RS_S32 x2 = 0, y2 = 0;
        RS_S32 x3 = 0, y3 = 0;
        CMediaManage *pMediaManage = CMediaManage::Instance();

        pMediaManage->GetVirtPtzCurrCoordinate(1, x1, y1);
        pMediaManage->GetVirtPtzCurrCoordinate(2, x2, y2);
        pMediaManage->GetVirtPtzCurrCoordinate(3, x3, y3);
		DEBUG("xxxxxxxxxxxxx %d.%d,   %d.%d    %d.%d\r\n", x1, y1, x2, y2, x3, y3);
		#endif

	}
	else
	{
		IpcSysJsonPara::FishEyeParam_t FishEyeParam ,OldFishEyeParam;

		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FISHEYE_SET, FishEyeParam);

		rs_memcpy_s(&OldFishEyeParam, sizeof(IpcSysJsonPara::FishEyeParam_t), &FishEyeParam, sizeof(IpcSysJsonPara::FishEyeParam_t));

		FishEyeParam.code_mode  = pSoleFishEye->code_mode;
		FishEyeParam.mode[0].mount_mode = pSoleFishEye->mode[0].mount_mode;
		FishEyeParam.mode[0].show_mode = pSoleFishEye->mode[0].show_mode;
		FishEyeParam.mode[0].init_angle = pSoleFishEye->mode[0].init_angle;

		FishEyeParam.mode[1].mount_mode = pSoleFishEye->mode[1].mount_mode;
		FishEyeParam.mode[1].show_mode = pSoleFishEye->mode[1].show_mode;
		FishEyeParam.mode[1].init_angle = pSoleFishEye->mode[1].init_angle;

		#if 0  
		DEBUG("set FishEyeParam.code_mode = %d\n",FishEyeParam.code_mode);
		DEBUG("pSoleFishEye.mode[0].mount_mode = %d\n",pSoleFishEye->mode[0].mount_mode);
		DEBUG("pSoleFishEye->mode[0].show_mode = %d\n",pSoleFishEye->mode[0].show_mode);

		DEBUG("pSoleFishEye.mode[1].mount_mode = %d\n",pSoleFishEye->mode[1].mount_mode);
		DEBUG("pSoleFishEye->mode[1].show_mode = %d\n",pSoleFishEye->mode[1].show_mode);

		DEBUG("pSoleFishEye->pos[0].x = %d, y = %d\n",pSoleFishEye->pos[0].x, pSoleFishEye->pos[0].y);
		DEBUG("pSoleFishEye->pos[1].x = %d, y = %d\n",pSoleFishEye->pos[1].x, pSoleFishEye->pos[1].y);
		DEBUG("pSoleFishEye->pos[2].x = %d, y = %d\n",pSoleFishEye->pos[2].x, pSoleFishEye->pos[2].y);
		DEBUG("pSoleFishEye->pos[3].x = %d, y = %d\n",pSoleFishEye->pos[3].x, pSoleFishEye->pos[3].y);
		#endif

#if 0
        for(i = 0; i < 4; i++)
        {
		    FishEyeParam.pos[i].x = pSoleFishEye->pos[i].x;
		    FishEyeParam.pos[i].y = pSoleFishEye->pos[i].y;
        }
#endif
        if(pSoleFishEye->bsave_pos == 1)
        {
            if(pSoleFishEye->mode[pSoleFishEye->code_mode].mount_mode == 0)
            {
                if(pSoleFishEye->mode[pSoleFishEye->code_mode].show_mode == 2)
                {
                    for(j = 0; j < 4; j++)
                    {
                        FishEyeParam.mode1_pos[1][j].x = pSoleFishEye->pos[j].x;
                        FishEyeParam.mode1_pos[1][j].y = pSoleFishEye->pos[j].y;
                    }
                }
                else if(pSoleFishEye->mode[pSoleFishEye->code_mode].show_mode == 3)
                {
                    for(j = 0; j < 4; j++)
                    {
                        FishEyeParam.mode1_pos[0][j].x = pSoleFishEye->pos[j].x;
                        FishEyeParam.mode1_pos[0][j].y = pSoleFishEye->pos[j].y;
                    }
                }
            }
            else if(pSoleFishEye->mode[pSoleFishEye->code_mode].mount_mode == 1)
            {
                if(pSoleFishEye->mode[pSoleFishEye->code_mode].show_mode == 2)
                {
                    for(j = 0; j < 4; j++)
                    {
                        FishEyeParam.mode2_pos[1][j].x = pSoleFishEye->pos[j].x;
                        FishEyeParam.mode2_pos[1][j].y = pSoleFishEye->pos[j].y;
                    }
                }
                else if(pSoleFishEye->mode[pSoleFishEye->code_mode].show_mode == 3)
                {
                    for(j = 0; j < 4; j++)
                    {
                        FishEyeParam.mode2_pos[0][j].x = pSoleFishEye->pos[j].x;
                        FishEyeParam.mode2_pos[0][j].y = pSoleFishEye->pos[j].y;
                    }
                }
            }
            else if(pSoleFishEye->mode[pSoleFishEye->code_mode].mount_mode == 2)
            {
                if(pSoleFishEye->mode[pSoleFishEye->code_mode].show_mode == 2)
                {
                    for(j = 0; j < 4; j++)
                    {
                        FishEyeParam.mode3_pos[1][j].x = pSoleFishEye->pos[j].x;
                        FishEyeParam.mode3_pos[1][j].y = pSoleFishEye->pos[j].y;
                    }
                }
                else if(pSoleFishEye->mode[pSoleFishEye->code_mode].show_mode == 3)
                {
                    for(j = 0; j < 4; j++)
                    {
                        FishEyeParam.mode3_pos[0][j].x = pSoleFishEye->pos[j].x;
                        FishEyeParam.mode3_pos[0][j].y = pSoleFishEye->pos[j].y;
                    }
                }
            }
        }
		for(i = 0; i < 2; i++)
        {
            for(j = 0; j < 4; j++)
            {
                DEBUG("h1hhhh i %d, j %d...... x %d, %d\r\n", i, j, FishEyeParam.mode1_pos[i][j].x, FishEyeParam.mode1_pos[i][j].y);
            }
            for(j = 0; j < 4; j++)
            {
               DEBUG("h2hhhh i %d, j %d...... x %d, %d\r\n", i, j, FishEyeParam.mode2_pos[i][j].x, FishEyeParam.mode2_pos[i][j].y);
            }
            for(j = 0; j < 4; j++)
            {
                DEBUG("h3hhhh i %d, j %d...... x %d, %d\r\n", i, j, FishEyeParam.mode3_pos[i][j].x, FishEyeParam.mode3_pos[i][j].y);
            }
        }

		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FISHEYE_SET, FishEyeParam, true);

		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_FISHEYE_SET, &OldFishEyeParam, &FishEyeParam);

	}
#endif
	return 0;
}

#ifdef _SUPPORT_URMETHTTP_
RS_S32 RsPrivate::UrmetHttpParamAdapter(RS_VOID* pSoleUrmetHttpSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
       int i = 0;
	DEBUG("OK");
	if(!pSoleUrmetHttpSet)
	{
		return -1;
	}
	RSNet_UrmetHttpParam_t *pUrmetHttpset = (RSNet_UrmetHttpParam_t *)pSoleUrmetHttpSet;
	RS_U32 structSize = sizeof(RSNet_UrmetHttpParam_t);
	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::UrmetHttpParam_t* pUrmetHttp = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::UrmetHttpParam_t>(IpcSysJsonPara::TYPE_NETWORK_URMETHTTP);
		const IpcSysJsonPara::UrmetHttpParam_t* pUrmetHttp = NULL;
		GetStructPtrM(pUrmetHttp, IpcSysJsonPara::UrmetHttpParam_t, IpcSysJsonPara::TYPE_NETWORK_URMETHTTP);
		pUrmetHttpset->UrmetNotificationSwitch=pUrmetHttp->UrmetNotificationSwitch;
		pUrmetHttpset->CurAlarmType =pUrmetHttp->CurAlarmType;
		pUrmetHttpset->UrmetAlarmBitEnable =pUrmetHttp->UrmetAlarmBitEnable;
		rs_memcpy_s(pUrmetHttpset->UrmetName, sizeof(pUrmetHttpset->UrmetName), pUrmetHttp->UrmetName, sizeof(pUrmetHttp->UrmetName));
		rs_memcpy_s(pUrmetHttpset->UrmetURL, sizeof(pUrmetHttpset->UrmetURL), pUrmetHttp->UrmetURL, sizeof(pUrmetHttp->UrmetURL));
		rs_memcpy_s(pUrmetHttpset->UserName, sizeof(pUrmetHttpset->UserName),   pUrmetHttp->UserName, sizeof(pUrmetHttp->UserName));
		rs_memcpy_s(pUrmetHttpset->Password, sizeof(pUrmetHttpset->Password),   pUrmetHttp->Password, sizeof(pUrmetHttp->Password));
		for(i=0;i<9;i++)
		{
			pUrmetHttpset->UrmetNotificationAlarmInfo[i].AlarmType=pUrmetHttp->UrmetNotificationAlarmInfo[i].AlarmType;
			pUrmetHttpset->UrmetNotificationAlarmInfo[i].PostAlarmTime=pUrmetHttp->UrmetNotificationAlarmInfo[i].PostAlarmTime;
			pUrmetHttpset->UrmetNotificationAlarmInfo[i].IntervalTime=pUrmetHttp->UrmetNotificationAlarmInfo[i].IntervalTime;
			pUrmetHttpset->UrmetNotificationAlarmInfo[i].AlarmEnable=pUrmetHttp->UrmetNotificationAlarmInfo[i].AlarmEnable;
			rs_memcpy_s(pUrmetHttpset->UrmetNotificationAlarmInfo[i].MessageInfo, sizeof(pUrmetHttpset->UrmetNotificationAlarmInfo[i].MessageInfo),pUrmetHttp->UrmetNotificationAlarmInfo[i].MessageInfo, \
				sizeof(pUrmetHttpset->UrmetNotificationAlarmInfo[i].MessageInfo));
		}
		pUrmetHttpset->StructSize = structSize;
	}
	else
	{
		if(size < structSize)
		{
			RSNet_UrmetHttpParam_t tmpUrmetHttpSet;
			UrmetHttpParamAdapter(&tmpUrmetHttpSet, 0,ParamToNet,0);
			rs_memcpy_s((RS_S8*)pUrmetHttpset+size, structSize-size, (RS_S8*)&tmpUrmetHttpSet+size, structSize-size);
		}
		IpcSysJsonPara::UrmetHttpParam_t urmethttpParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_URMETHTTP, urmethttpParam);
              urmethttpParam.UrmetNotificationSwitch=pUrmetHttpset->UrmetNotificationSwitch;
		urmethttpParam.CurAlarmType =pUrmetHttpset->CurAlarmType;
		urmethttpParam.UrmetAlarmBitEnable =pUrmetHttpset->UrmetAlarmBitEnable;
		rs_memcpy_s(urmethttpParam.UrmetName, sizeof(urmethttpParam.UrmetName), pUrmetHttpset->UrmetName, sizeof(urmethttpParam.UrmetName));
		rs_memcpy_s(urmethttpParam.UrmetURL, sizeof(urmethttpParam.UrmetURL), pUrmetHttpset->UrmetURL, sizeof(urmethttpParam.UrmetURL));
		rs_memcpy_s(urmethttpParam.UserName, sizeof(urmethttpParam.UserName),   pUrmetHttpset->UserName, sizeof(urmethttpParam.UserName));
		rs_memcpy_s(urmethttpParam.Password, sizeof(urmethttpParam.Password),   pUrmetHttpset->Password, sizeof(urmethttpParam.Password));
		for(i=0;i<9;i++)
		{
			urmethttpParam.UrmetNotificationAlarmInfo[i].AlarmType=pUrmetHttpset->UrmetNotificationAlarmInfo[i].AlarmType;
			urmethttpParam.UrmetNotificationAlarmInfo[i].PostAlarmTime=pUrmetHttpset->UrmetNotificationAlarmInfo[i].PostAlarmTime;
			urmethttpParam.UrmetNotificationAlarmInfo[i].IntervalTime=pUrmetHttpset->UrmetNotificationAlarmInfo[i].IntervalTime;
			urmethttpParam.UrmetNotificationAlarmInfo[i].AlarmEnable=pUrmetHttpset->UrmetNotificationAlarmInfo[i].AlarmEnable;
			rs_memcpy_s(urmethttpParam.UrmetNotificationAlarmInfo[i].MessageInfo, sizeof(urmethttpParam.UrmetNotificationAlarmInfo[i].MessageInfo), pUrmetHttpset->UrmetNotificationAlarmInfo[i].MessageInfo, \
				sizeof(urmethttpParam.UrmetNotificationAlarmInfo[i].MessageInfo));
		}
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_URMETHTTP, urmethttpParam, true);
	}
	return 0;
}
#endif

RS_S32 RsPrivate::FishEyeCircleParamAdapter(RS_VOID *pFishEyeCircleSet, BOOL bDirection, RS_U32 size)
{
	 
	DEBUG("FishEyeCircleParamAdapter OK");
	if(!pFishEyeCircleSet)
	{
		return -1;
	}

	RSNet_FishEyeCircle_t* pSoleFishEyeCircle = (RSNet_FishEyeCircle_t*)pFishEyeCircleSet;
	RS_U32 structSize = sizeof(RSNet_FishEyeCircle_t);

	ReadOnlyparam_t stReadOnlyParam;
	if(pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam)!= RS_TRUE)
	{
		return -1;
	}

	if(bDirection == ParamToNet)
	{
		pSoleFishEyeCircle->structsize  = structSize;
		pSoleFishEyeCircle->channelmask = stReadOnlyParam.FishEyeCircle.channelmask;
		pSoleFishEyeCircle->cx          = stReadOnlyParam.FishEyeCircle.cx;
		pSoleFishEyeCircle->cy          = stReadOnlyParam.FishEyeCircle.cy;
		pSoleFishEyeCircle->cRadii      = stReadOnlyParam.FishEyeCircle.cRadii;
	#if 0       
		DEBUG("FishEyeCircleParamAdapter GET\n");
		DEBUG("pSoleFishEyeCircle->structsize  = %d\n",pSoleFishEyeCircle->structsize);
		DEBUG("pSoleFishEyeCircle->channelmask = %d\n",pSoleFishEyeCircle->channelmask);
		DEBUG("pSoleFishEyeCircle->cx          = %d\n",pSoleFishEyeCircle->cx);
		DEBUG("pSoleFishEyeCircle->cy          = %d\n",pSoleFishEyeCircle->cy);
		DEBUG("pSoleFishEyeCircle->cRadii      = %d\n",pSoleFishEyeCircle->cRadii);
	#endif

	}
	else
	{
		//const IpcSysJsonPara::CameraParam_t* pCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::CameraParam_t* pCamera = NULL;
		GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		stReadOnlyParam.FishEyeCircle.structsize   = structSize;
		stReadOnlyParam.FishEyeCircle.channelmask  = pSoleFishEyeCircle->channelmask;
		stReadOnlyParam.FishEyeCircle.cx           = pSoleFishEyeCircle->cx;
		stReadOnlyParam.FishEyeCircle.cy           = pSoleFishEyeCircle->cy;
		stReadOnlyParam.FishEyeCircle.cRadii       = pSoleFishEyeCircle->cRadii;

		stReadOnlyParam.FishEyeCircle.Mirror       = pCamera[0].Mirror;
		stReadOnlyParam.FishEyeCircle.Flip         = pCamera[0].Flip;
		stReadOnlyParam.FishEyeCircle.Rotate       = pCamera[0].Rotate;
	#if 0	    
		DEBUG("FishEyeCircleParamAdapter SET\n");
		DEBUG("stReadOnlyParam.FishEyeCircle.structsize  = %d\n",stReadOnlyParam.FishEyeCircle.structsize);
		DEBUG("stReadOnlyParam.FishEyeCircle.channelmask = %d\n",stReadOnlyParam.FishEyeCircle.channelmask);
		DEBUG("stReadOnlyParam.FishEyeCircle.cx          = %d\n",stReadOnlyParam.FishEyeCircle.cx);
		DEBUG("stReadOnlyParam.FishEyeCircle.cy          = %d\n",stReadOnlyParam.FishEyeCircle.cy);
		DEBUG("stReadOnlyParam.FishEyeCircle.cRadii      = %d\n",stReadOnlyParam.FishEyeCircle.cRadii);
	#endif
		if(pIpcJParmManage().readonly_param()->WriteBackupParam(&stReadOnlyParam)== RS_FALSE)
		{
			DEBUG("WriteBackupParam failed");
			return -1;
		}
		 
		DEBUG("ReBoot*[%s]*<%d>*The restart flag is set\n", __func__, __LINE__);	
		m_pMainThread->m_RebootSystemFlag = 1;
	}
	return 0;
}

RS_S32 RsPrivate::ROIParamAdapter(RS_VOID *pSoleROISet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");

	RSNet_SoleRoiParam_t* pstSoleRoi = (RSNet_SoleRoiParam_t*)pSoleROISet;
	RS_U32 structSize = sizeof(RSNet_SoleRoiParam_t);

	Size_t tsize{704, 576};
	Size_t stCurSize;
	//const IpcSysJsonPara::CameraParam_t* pstCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
	const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
	GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
	rs_memcpy_s(&stCurSize, sizeof(Size_t), &tsize, sizeof(Size_t));

	if(bDirection == ParamToNet)
	{
		const IpcSysJsonPara::RoiParam_t *pstRoiParam = NULL;
		if(s32ChnNO == 0)
		{
			//const IpcSysJsonPara::MainStreamParam_t* pstMainStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);
			const IpcSysJsonPara::MainStreamParam_t* pstMainStream = NULL;
			GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);
			pstRoiParam = pstMainStream[0].RoiParam;
			if(pstMainStream->Fps == 1)
			{
				pstSoleRoi->Maxfps = pstMainStream->Fps;
			}
			else
			{
				pstSoleRoi->Maxfps = pstMainStream->Fps - 1;
			}
		}
		else if(s32ChnNO == 1)
		{
			//const IpcSysJsonPara::SubStreamParam_t* pstSubStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SubStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_SUB);
			const IpcSysJsonPara::SubStreamParam_t* pstSubStream = NULL;
			GetStructPtrM(pstSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
			pstRoiParam = pstSubStream[0].RoiParam;
			if(pstSubStream->Fps == 1)
			{
				pstSoleRoi->Maxfps = pstSubStream->Fps;
			}
			else
			{
				pstSoleRoi->Maxfps = pstSubStream->Fps - 1;
			}
		}
		else if(s32ChnNO == 2)
		{
			//const IpcSysJsonPara::MobileStreamParam_t* pstMobileStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MOBILE);
			const IpcSysJsonPara::MobileStreamParam_t* pstMobileStream = NULL;
			GetStructPtrM(pstMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);
			pstRoiParam = pstMobileStream[0].RoiParam;
			if(pstMobileStream->Fps == 1)
			{
				pstSoleRoi->Maxfps = pstMobileStream->Fps;
			}
			else
			{
				pstSoleRoi->Maxfps = pstMobileStream->Fps - 1;
			}
		}
		else if(s32ChnNO == 3 || s32ChnNO == 6)
		{
			//const IpcSysJsonPara::MobileStreamParam_t* pstFourthStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_FOURTH);
			const IpcSysJsonPara::MobileStreamParam_t* pstFourthStream = NULL;
			GetStructPtrM(pstFourthStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_FOURTH);
			pstRoiParam = pstFourthStream[0].RoiParam;
			if(pstFourthStream->Fps == 1)
			{
				pstSoleRoi->Maxfps = pstFourthStream->Fps;
			}
			else
			{
				pstSoleRoi->Maxfps = pstFourthStream->Fps - 1;
			}
		}
		else
		{
			DEBUG("Get Unknown ROI StreamType = %d", s32ChnNO);
			pstSoleRoi->StructSize = structSize;
			return -1;
		}

		for(RS_S32 i = 0;i < 8;i++)
		{
			pstSoleRoi->roi[i].RoiIndex 	= pstRoiParam[i].RoiIndex;
			pstSoleRoi->roi[i].RoiSwitch 	= pstRoiParam[i].RoiSwitch;
			pstSoleRoi->roi[i].IsAbsQp 		= pstRoiParam[i].IsAbsQp;
			pstSoleRoi->roi[i].ROILevel 	= pstRoiParam[i].ROILevel;

			if((pstSoleRoi->Maxfps) <= pstRoiParam[i].ROIBgFrameRate)
			{
				pstSoleRoi->roi[i].ROIBgFrameRate = pstSoleRoi->Maxfps;
			}
			else
			{
				pstSoleRoi->roi[i].ROIBgFrameRate = pstRoiParam[i].ROIBgFrameRate;
			}

			if(pstCamera->Mirror)
			{
				pstSoleRoi->roi[i].Rect_x = tsize.w - pstRoiParam[i].Rect.X - pstRoiParam[i].Rect.Width;
			}
			else
			{
				pstSoleRoi->roi[i].Rect_x =  pstRoiParam[i].Rect.X;
			}
			if(pstCamera->Flip)
		    {
				pstSoleRoi->roi[i].Rect_y = tsize.h - pstRoiParam[i].Rect.Y - pstRoiParam[i].Rect.Height;
			}
			else
			{
				pstSoleRoi->roi[i].Rect_y = pstRoiParam[i].Rect.Y;
			}

			//pstSoleRoi->roi[i].Rect_x 	= pstRoiParam[i].Rect.X;
			//pstSoleRoi->roi[i].Rect_y 	= pstRoiParam[i].Rect.Y;
			pstSoleRoi->roi[i].Rect_w 	= pstRoiParam[i].Rect.Width;
			pstSoleRoi->roi[i].Rect_h 	= pstRoiParam[i].Rect.Height;

			if(pstCamera->Rotate == 1)
			{
				stCurSize.w = tsize.h;
				stCurSize.h = tsize.w;
				RS_S32 tmpX = pstSoleRoi->roi[i].Rect_x;
				RS_S32 tmpY = pstSoleRoi->roi[i].Rect_y ;
				RS_S32 tmpW = pstSoleRoi->roi[i].Rect_w ;
				RS_S32 tmpH = pstSoleRoi->roi[i].Rect_h ;
				pstSoleRoi->roi[i].Rect_x = (tsize.h-tmpH-tmpY);
				pstSoleRoi->roi[i].Rect_y = tmpX;
				pstSoleRoi->roi[i].Rect_w = tmpH;
				pstSoleRoi->roi[i].Rect_h = tmpW;
			}
			else if(pstCamera->Rotate == 2)
			{
				pstSoleRoi->roi[i].Rect_x = tsize.w - pstSoleRoi->roi[i].Rect_x - pstSoleRoi->roi[i].Rect_w;
				pstSoleRoi->roi[i].Rect_y = tsize.h - pstSoleRoi->roi[i].Rect_y - pstSoleRoi->roi[i].Rect_h;
			}
			else if(pstCamera->Rotate == 3)
			{
				stCurSize.w = tsize.h;
				stCurSize.h = tsize.w;
				RS_S32 tmpX = pstSoleRoi->roi[i].Rect_x;
				RS_S32 tmpY = pstSoleRoi->roi[i].Rect_y ;
				RS_S32 tmpW = pstSoleRoi->roi[i].Rect_w ;
				RS_S32 tmpH = pstSoleRoi->roi[i].Rect_h ;
				pstSoleRoi->roi[i].Rect_x = tmpY;
				pstSoleRoi->roi[i].Rect_y = (tsize.w - tmpX - tmpW);
				pstSoleRoi->roi[i].Rect_w = tmpH;
				pstSoleRoi->roi[i].Rect_h = tmpW;
			}

			pstSoleRoi->roi[i].Rect_x  = pstSoleRoi->roi[i].Rect_x  * tsize.w / stCurSize.w;
			pstSoleRoi->roi[i].Rect_y  = pstSoleRoi->roi[i].Rect_y * tsize.h / stCurSize.h;
			pstSoleRoi->roi[i].Rect_w  = pstSoleRoi->roi[i].Rect_w * tsize.w / stCurSize.w;
			pstSoleRoi->roi[i].Rect_h  = pstSoleRoi->roi[i].Rect_h * tsize.h / stCurSize.h;
		}

		pstSoleRoi->StreamType = (1 << s32ChnNO);
		pstSoleRoi->StructSize = structSize;
	}
	else
	{
		IpcSysJsonPara::RoiParam_t stRoiParam[8], stRoiParamBp[8];
		IpcSysJsonPara::RoiParam_t *pstRoi;
		RS_VOID *pvStreamParam;
		RS_U32 enTypeEnum;
		RS_S32 s32RealFps;

		IpcSysJsonPara::MainStreamParam_t stMainStreamParam[MAX_CHN_NUM];
		IpcSysJsonPara::SubStreamParam_t stSubStreamParam[MAX_CHN_NUM];
		IpcSysJsonPara::MobileStreamParam_t stMobileStreamParam[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamParam);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStreamParam);
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, stMobileStreamParam);

		if(pstSoleRoi->StreamType & 0x1)
		{
			pstRoi = stMainStreamParam[0].RoiParam;
			pvStreamParam = (RS_VOID*)stMainStreamParam;
			enTypeEnum = IpcSysJsonPara::TYPE_STREAM_MAIN;
			s32RealFps = stMainStreamParam[0].Fps;
		}
		else if(pstSoleRoi->StreamType & 0x2)
		{
			pstRoi = stSubStreamParam[0].RoiParam;
			pvStreamParam = (RS_VOID*)stSubStreamParam;
			enTypeEnum = IpcSysJsonPara::TYPE_STREAM_SUB;
			s32RealFps = stSubStreamParam[0].Fps;
		}
		else if(pstSoleRoi->StreamType & 0x4)
		{
			pstRoi = stMobileStreamParam[0].RoiParam;
			pvStreamParam = (RS_VOID*)stMobileStreamParam;
			enTypeEnum = IpcSysJsonPara::TYPE_STREAM_MOBILE;
			s32RealFps = stMobileStreamParam[0].Fps;
		}
		else
		{
			DEBUG("Set Unknown ROI StreamType = %d", pstSoleRoi->StreamType);
			return -1;
		}

		rs_memcpy_s(stRoiParam, sizeof(stRoiParam), pstRoi, sizeof(stRoiParam));

		if(size < structSize)
		{
			RSNet_SoleRoiParam_t tmpSoleRoiParam;
			tmpSoleRoiParam.StreamType = pstSoleRoi->StreamType;
			ROIParamAdapter(&tmpSoleRoiParam, 0, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pstSoleRoi+size, structSize-size, (RS_S8*)&tmpSoleRoiParam+size, structSize-size);
		}

		for(RS_S32 i = 0; i < 8; i++)
		{
			stRoiParam[i].RoiIndex 	= pstSoleRoi->roi[i].RoiIndex;
			stRoiParam[i].RoiSwitch 	= pstSoleRoi->roi[i].RoiSwitch;
			stRoiParam[i].IsAbsQp		= 0;//pstSoleRoi->roi[i].IsAbsQp;
			stRoiParam[i].ROILevel 	= pstSoleRoi->roi[i].ROILevel;

			 
			if(pstSoleRoi->roi[i].ROIBgFrameRate >= s32RealFps)
			{
				stRoiParam[i].ROIBgFrameRate = s32RealFps - 1;
			}
			else
			{
				stRoiParam[i].ROIBgFrameRate = pstSoleRoi->roi[i].ROIBgFrameRate;
			}

			if(pstCamera->Mirror)
			{
				stRoiParam[i].Rect.X = tsize.w - pstSoleRoi->roi[i].Rect_x - pstSoleRoi->roi[i].Rect_w;
			}
			else
			{
				stRoiParam[i].Rect.X = pstSoleRoi->roi[i].Rect_x;
			}
			if(pstCamera->Flip)
			{
				stRoiParam[i].Rect.Y = tsize.h - pstSoleRoi->roi[i].Rect_y - pstSoleRoi->roi[i].Rect_h;
			}
			else
			{
				stRoiParam[i].Rect.Y  = pstSoleRoi->roi[i].Rect_y;
			}

			stRoiParam[i].Rect.Width	= pstSoleRoi->roi[i].Rect_w;
			stRoiParam[i].Rect.Height	= pstSoleRoi->roi[i].Rect_h;

			if(pstCamera->Rotate == 1)  
			{
				stCurSize.w = tsize.h;
				stCurSize.h = tsize.w;
				RS_S32 tmpX = stRoiParam[i].Rect.X;
				RS_S32 tmpY = stRoiParam[i].Rect.Y;
				RS_S32 tmpW = stRoiParam[i].Rect.Width;
				RS_S32 tmpH = stRoiParam[i].Rect.Height;
				stRoiParam[i].Rect.X 	 = tmpY;
				stRoiParam[i].Rect.Y	 = (tsize.w - tmpX - tmpW);
				stRoiParam[i].Rect.Width  = tmpH;
				stRoiParam[i].Rect.Height = tmpW;
			}
			else if(pstCamera->Rotate == 2) 
			{
				stRoiParam[i].Rect.X = tsize.w - stRoiParam[i].Rect.X - stRoiParam[i].Rect.Width;
				stRoiParam[i].Rect.Y = tsize.h - stRoiParam[i].Rect.Y - stRoiParam[i].Rect.Height;
			}
			else if(pstCamera->Rotate == 3) 
			{
				stCurSize.w = tsize.h;
				stCurSize.h = tsize.w;
				RS_S32 tmpX = stRoiParam[i].Rect.X;
				RS_S32 tmpY = stRoiParam[i].Rect.Y;
				RS_S32 tmpW = stRoiParam[i].Rect.Width;
				RS_S32 tmpH = stRoiParam[i].Rect.Height;
				stRoiParam[i].Rect.X      = (tsize.h - tmpH - tmpY);
				stRoiParam[i].Rect.Y      = tmpX;
				stRoiParam[i].Rect.Width  = tmpH;
				stRoiParam[i].Rect.Height = tmpW;
			}

			stRoiParam[i].Rect.X    = stRoiParam[i].Rect.X * tsize.w / stCurSize.w;
			stRoiParam[i].Rect.Y    = stRoiParam[i].Rect.Y * tsize.h / stCurSize.h;
			stRoiParam[i].Rect.Width =  stRoiParam[i].Rect.Width * tsize.w / stCurSize.w;
			stRoiParam[i].Rect.Height = stRoiParam[i].Rect.Height * tsize.h / stCurSize.h;

			DEBUG(" switch:%d  (%d, %d) w=%d, h=%d", stRoiParam[i].RoiSwitch,\
					                                        pstSoleRoi->roi[i].Rect_x, \
					                                        pstSoleRoi->roi[i].Rect_y, \
					                                        pstSoleRoi->roi[i].Rect_w, \
					                                        pstSoleRoi->roi[i].Rect_h);
		}

		if(0 != memcmp(stRoiParam, stRoiParamBp, sizeof(stRoiParam)))
		{
			//rs_memcpy_s(pstRoi, sizeof(stRoiParam), stRoiParam, sizeof(stRoiParam));
			//SET_JSON_PARAME(pIpcJParmManage(), (IpcSysJsonPara::JsonParamType_E)enTypeEnum, pvStreamParam, true);
			//RsApplyParams::Instance()->ApplyParams((IpcSysJsonPara::JsonParamType_E)enTypeEnum, pvStreamParam, pvStreamParam);
		}

	}
	return 0;
}

#ifdef _SUPPORT_NETWORK_P2PPUSH_
RS_S32 RsPrivate::SaveP2pKeyFlash()
{
	IpcSysJsonPara::P2PParam_t stP2pParam = {0};
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_P2P, stP2pParam);
	return m_pMainThread->SaveP2pParam(&stP2pParam);
}
#endif

/*
1,  2.  3.   ,
	4.    5.  6.  
	7.   8.  9.   10.  
	11.HOL    12.PTG    13.PTB   （  ）
	14.CHT      15.TUR_    16.SVE_  
	17.JPN_   18.HUN_    19.BRG_    
	20.UKA_    
*/
/*RS_S32 RsPrivate::SetIELanguage(S32 iLang)
{
	DEBUG("OK,iLang=%d\n",iLang);
	 
	RS_U8 LanguageIndex[21] =
		{4,0,4,15,
		 11,6,7,16,
		 8,13,26,24,
		 14,30,1,25,
		 27,12,10,20,
		 32};
	if(iLang == 0)
	{
		return 0;
	}
	if((iLang < 0) || (iLang > 21))
	{
		DEBUG("Undefined language");
		return -1;
	}

	IpcSysJsonPara::KeyParam_t KeyParam;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, KeyParam);
	if (KeyParam.CurLanguage == LanguageIndex[iLang])
	{
		return 0;
	}
	KeyParam.CurLanguage = LanguageIndex[iLang];
	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, KeyParam, true);
	return 0;
}*/

RS_S32 RsPrivate::FtpParamAdapter(RS_VOID* pSoleFtpSet, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pSoleFtpSet)
	{
		return -1;
	}
	RSNet_SoleFtpSet_t* pSoleFtpset = (RSNet_SoleFtpSet_t*)pSoleFtpSet;
	RS_U32 structSize = sizeof(RSNet_SoleFtpSet_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::NewFtpParam_t* pFtp = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewFtpParam_t>(IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);
		const IpcSysJsonPara::NewFtpParam_t* pFtp = NULL;
		GetStructPtrM(pFtp, IpcSysJsonPara::NewFtpParam_t, IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);

		pSoleFtpset->ReqTypeMask = pFtp->ReqTypeMask;
		pSoleFtpset->RecType     = pFtp->RecType;
		pSoleFtpset->StructSize  = structSize;
	}
	else
	{
		if(size < structSize)
		{
			RSNet_SoleFtpSet_t tmpFtpset;
			FtpParamAdapter(&tmpFtpset, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pSoleFtpset+size, structSize-size, (RS_S8*)&tmpFtpset+size, structSize-size);
		}

		IpcSysJsonPara::NewFtpParam_t ftpParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_FTP_NEW, ftpParam);
		ftpParam.ReqTypeMask = pSoleFtpset->ReqTypeMask;
		ftpParam.RecType	 = pSoleFtpset->RecType;
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_FTP_NEW, ftpParam, true);
	}
	return 0;
}

RS_S32 RsPrivate::FtpParamAdapter(RS_VOID* pFtpSet, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pFtpSet)
	{
		return -1;
	}
	RSNet_FtpSet_t *pFtpSetting = (RSNet_FtpSet_t *)pFtpSet;
	RS_U32 structSize = sizeof(RSNet_FtpSet_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::NewFtpParam_t* pFtp =  pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewFtpParam_t>(IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);
		const IpcSysJsonPara::NewFtpParam_t* pFtp = NULL;
		GetStructPtrM(pFtp, IpcSysJsonPara::NewFtpParam_t, IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);
		rs_memcpy_s(pFtpSetting->FtpIpAddr,  sizeof(pFtpSetting->FtpIpAddr),  pFtp->FtpServer,    sizeof(pFtpSetting->FtpIpAddr));
		rs_memcpy_s(pFtpSetting->FtpLoginName, sizeof(pFtpSetting->FtpLoginName), pFtp->FtpLoginName, sizeof(pFtp->FtpLoginName));
		rs_memcpy_s(pFtpSetting->FtpLoginPwd,  sizeof(pFtpSetting->FtpLoginPwd), pFtp->FtpLoginPwd,  sizeof(pFtp->FtpLoginPwd));
		rs_memcpy_s(pFtpSetting->FilePath,     sizeof(pFtpSetting->FilePath), pFtp->FilePath,     sizeof(pFtpSetting->FilePath));
		rs_memcpy_s(pFtpSetting->FtpServer2,   sizeof(pFtpSetting->FtpServer2),   pFtp->FtpServer,     sizeof(pFtpSetting->FtpServer2));//20171023
		pFtpSetting->FtpPort		= pFtp->FtpPort;
		pFtpSetting->UseFtp			= pFtp->FtpSwitch;

		pFtpSetting->VideoStreamType = pFtp->VideoStreamType;
		pFtpSetting->SendFileSize	= 0x7fff;
		pFtpSetting->StructSize		= structSize;
	}
	else
	{
		if(size < structSize)
		{
			RSNet_FtpSet_t tmpFtpSet;
			FtpParamAdapter(&tmpFtpSet, ParamToNet, 0);
		}

		IpcSysJsonPara::NewFtpParam_t FtpParam, FtpParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_FTP_NEW, FtpParam);
		rs_memcpy_s(&FtpParamBp,  sizeof(IpcSysJsonPara::NewFtpParam_t), &FtpParam,  sizeof(IpcSysJsonPara::NewFtpParam_t));
		rs_memcpy_s(FtpParam.FtpLoginName,sizeof(FtpParam.FtpLoginName),pFtpSetting->FtpLoginName,sizeof(FtpParam.FtpLoginName));
		rs_memcpy_s(FtpParam.FtpLoginPwd,sizeof(FtpParam.FtpLoginPwd),pFtpSetting->FtpLoginPwd,sizeof(FtpParam.FtpLoginPwd));
		rs_memcpy_s(FtpParam.FilePath,sizeof(FtpParam.FilePath),pFtpSetting->FilePath,sizeof(FtpParam.FilePath));
		FtpParam.FtpPort 	= pFtpSetting->FtpPort;
		FtpParam.FtpSwitch 	= pFtpSetting->UseFtp;
		
		rs_memcpy_s(FtpParam.FtpServer,sizeof(FtpParam.FtpServer),pFtpSetting->FtpIpAddr,sizeof(pFtpSetting->FtpIpAddr));
		

		FtpParam.VideoStreamType = pFtpSetting->VideoStreamType;

		//const IpcSysJsonPara::NetGeneralParam_t* pstNetGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
		const IpcSysJsonPara::NetGeneralParam_t* pstNetGenParam = NULL;
		GetStructPtrM(pstNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
		//const IpcSysJsonPara::HttpsParam_t* pstHttpsParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::HttpsParam_t>(IpcSysJsonPara::TYPE_NETWORK_HTTPS);
		const IpcSysJsonPara::HttpsParam_t* pstHttpsParam = NULL;
		GetStructPtrM(pstHttpsParam, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);
		//const IpcSysJsonPara::NewEmailParam_t* pstEmailParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewEmailParam_t>(IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
		const IpcSysJsonPara::NewEmailParam_t* pstEmailParam = NULL;
		GetStructPtrM(pstEmailParam, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
		//const IpcSysJsonPara::RtspParam_t *pstRtspParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RtspParam_t>(IpcSysJsonPara::TYPE_NETWORK_RTSP);
		const IpcSysJsonPara::RtspParam_t* pstRtspParam = NULL;
		GetStructPtrM(pstRtspParam, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);
		//const IpcSysJsonPara::MulticastParam_t* pstMulticast = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MulticastParam_t>(IpcSysJsonPara::TYPE_NETWORK_MULTICAST);
		const IpcSysJsonPara::MulticastParam_t* pstMulticast = NULL;
		GetStructPtrM(pstMulticast, IpcSysJsonPara::MulticastParam_t, IpcSysJsonPara::TYPE_NETWORK_MULTICAST);

        std::vector<RS_U32> vu32Port;
        RS_BOOL bPortConflict = RS_FALSE;

        vu32Port.push_back(FtpParam.FtpPort);
        vu32Port.push_back(pstNetGenParam->ClientPort);
        vu32Port.push_back(pstNetGenParam->WebPort);
        vu32Port.push_back(pstNetGenParam->MobilePort);
        vu32Port.push_back(pstHttpsParam->HttpsPort);
        vu32Port.push_back(pstRtspParam->RtspPort);
        vu32Port.push_back(pstEmailParam->Port);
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

        if(!VALID_PORT(FtpParam.FtpPort) || (bPortConflict == RS_TRUE))
		{
        	DEBUG("network port error or conflict ...");
			return -1;
		}

		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_FTP_NEW, FtpParam, true);

		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_FTP_NEW, &FtpParamBp, &FtpParam);
	}
	return 0;
}

#ifdef _SUPPORT_CLOUDSTORAGE_
RS_S32 RsPrivate::CloudStorageParamAdapter(RS_VOID* pCloudStorage, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	#if 0
	if(!pCloudStorage)
	{
		return -1;
	}
	RSNet_CloudStorageSet_t* pCloudStorageSet = (RSNet_CloudStorageSet_t*)pCloudStorage;
	RS_U32 structSize = sizeof(RSNet_CloudStorageSet_t);

	if(bDirection == ParamToNet)
	{
		const IpcSysJsonPara::CloudStorageParam_t* pCloudParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CloudStorageParam_t>(IpcSysJsonPara::TYPE_NETWORK_CLOUD);
		pCloudStorageSet->StructSize = structSize;
		pCloudStorageSet->TimeTrigger = pCloudParam->TimeTrigger;
		pCloudStorageSet->Enable  = pCloudParam->CloudSwitch;
		pCloudStorageSet->MotionEnable  = pCloudParam->MotionSwitch;
		pCloudStorageSet->CloudType = pCloudParam->CloudType;
		rs_memcpy_s(pCloudStorageSet->DriveName, sizeof(pCloudStorageSet->DriveName), pCloudParam->DirName, sizeof(pCloudParam->DirName));
	}
	else
	{
		IpcSysJsonPara::CloudStorageParam_t pCloudParamSet;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_CLOUD, pCloudParamSet);
		pCloudParamSet.TimeTrigger = pCloudStorageSet->TimeTrigger;
		pCloudParamSet.CloudSwitch = pCloudStorageSet->Enable;
		pCloudParamSet.MotionSwitch = pCloudStorageSet->MotionEnable;
		pCloudParamSet.CloudType = pCloudStorageSet->CloudType;
		rs_memcpy_s(pCloudParamSet.DirName, sizeof(pCloudParamSet.DirName), pCloudStorageSet->DriveName, sizeof(pCloudStorageSet->DriveName));

		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_CLOUD, pCloudParamSet, true);
	}
	#endif

	return 0;
}

RS_S32 RsPrivate::CloudEmailParamAdapter(RS_VOID* pCloudEmail, BOOL bDirection, RS_U32 size)
{
	#if 0
	RSNet_NormalCloudStorageEmail_t *pNormalCloudeStorageEmailset = (RSNet_NormalCloudStorageEmail_t *)pCloudEmail;

	if ( bDirection == ParamToNet)
	{
		if (pNormalCloudeStorageEmailset != NULL)
		{
			const IpcSysJsonPara::CloudStorageParam_t* pCloudParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CloudStorageParam_t>(IpcSysJsonPara::TYPE_NETWORK_CLOUD);
			pNormalCloudeStorageEmailset->EmailSwitch = pCloudParam->CloudEmail.EmailSwitch;
			pNormalCloudeStorageEmailset->SSLSwitch = pCloudParam->CloudEmail.SSLSwitch;
			pNormalCloudeStorageEmailset->Port = pCloudParam->CloudEmail.Port;
			rs_memcpy_s(pNormalCloudeStorageEmailset->SMTP, sizeof(pNormalCloudeStorageEmailset->SMTP), pCloudParam->CloudEmail.SMTP, sizeof(pCloudParam->CloudEmail.SMTP));
			rs_memcpy_s(pNormalCloudeStorageEmailset->SendEmail, sizeof(pNormalCloudeStorageEmailset->SendEmail), pCloudParam->CloudEmail.From, sizeof(pCloudParam->CloudEmail.From));
			rs_memcpy_s(pNormalCloudeStorageEmailset->SendEmailPW, sizeof(pNormalCloudeStorageEmailset->SendEmailPW), pCloudParam->CloudEmail.Password, sizeof(pCloudParam->CloudEmail.Password));
			rs_memcpy_s(pNormalCloudeStorageEmailset->RecvEmail, sizeof(pNormalCloudeStorageEmailset->RecvEmail), pCloudParam->CloudEmail.To, sizeof(pCloudParam->CloudEmail.To));

			pNormalCloudeStorageEmailset->StructSize = sizeof(RSNet_NormalCloudStorageEmail_t);
		}
	}
	else //NetToParam
	{
		if(pNormalCloudeStorageEmailset != NULL)
		{
			IpcSysJsonPara::CloudStorageParam_t pCloudParamSet;
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_CLOUD, pCloudParamSet);
			pCloudParamSet.CloudEmail.EmailSwitch = pNormalCloudeStorageEmailset->EmailSwitch;
			pCloudParamSet.CloudEmail.SSLSwitch = pNormalCloudeStorageEmailset->SSLSwitch;
			pCloudParamSet.CloudEmail.Port = pNormalCloudeStorageEmailset->Port;

			rs_memcpy_s(pCloudParamSet.CloudEmail.SMTP, sizeof(pCloudParamSet.CloudEmail.SMTP), pNormalCloudeStorageEmailset->SMTP, sizeof(pNormalCloudeStorageEmailset->SMTP));
			rs_memcpy_s(pCloudParamSet.CloudEmail.From, sizeof(pCloudParamSet.CloudEmail.From), pNormalCloudeStorageEmailset->SendEmail, sizeof(pNormalCloudeStorageEmailset->SendEmail));
			rs_memcpy_s(pCloudParamSet.CloudEmail.Password, sizeof(pCloudParamSet.CloudEmail.Password), pNormalCloudeStorageEmailset->SendEmailPW, sizeof(pNormalCloudeStorageEmailset->SendEmailPW));
			rs_memcpy_s(pCloudParamSet.CloudEmail.To, sizeof(pCloudParamSet.CloudEmail.To), pNormalCloudeStorageEmailset->RecvEmail, sizeof(pNormalCloudeStorageEmailset->RecvEmail));

			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_CLOUD, pCloudParamSet, true);
		}
	}
	#endif
	return 0;
}

RS_S32 RsPrivate::NewCloudeStorageParamAdapter(VOID *pElem, VOID *pSole, S32 s32ChnNO, BOOL bDirection, U32 u32ParseSize)
{
	DEBUG("OK");
	#if 1
	RSNet_soleNewCloudStorage_t *pSoleset = (RSNet_soleNewCloudStorage_t*)pSole;
	RSNet_NewCloudStorage_t *pNewset = (RSNet_NewCloudStorage_t *)pElem;
	RSNet_soleNewCloudStorage_t tmpSoleset;
	int i;
	if (ParamToNet == bDirection)
	{
		//const IpcSysJsonPara::NewCloudStorage_t* pNewCloudStorage = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewCloudStorage_t>(IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW);
		const IpcSysJsonPara::NewCloudStorage_t* pNewCloudStorage = NULL;
		GetStructPtrM(pNewCloudStorage, IpcSysJsonPara::NewCloudStorage_t, IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW);
		//const IpcSysJsonPara::HttpsParam_t* pHttpsParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::HttpsParam_t>(IpcSysJsonPara::TYPE_NETWORK_HTTPS);
		const IpcSysJsonPara::HttpsParam_t* pHttpsParam = NULL;
		GetStructPtrM(pHttpsParam, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);
		if(NULL != pNewset)
		{
			pNewset->structsize = sizeof(RSNet_NewCloudStorage_t);
			rs_memcpy_s(pNewset->Dropboxtoken, sizeof(pNewCloudStorage->Dropboxtoken), pNewCloudStorage->Dropboxtoken, sizeof(pNewCloudStorage->Dropboxtoken));
			pNewset->CloudType = pNewCloudStorage->CloudType;
			pNewset->cloudEnable = pNewCloudStorage->CloudEnable;
			pNewset->HttpsEnable = pHttpsParam->HttpsSwitch;
		}
		if (NULL != pSoleset)
		{
			rs_memset_s(pSoleset, sizeof(RSNet_soleNewCloudStorage_t), 0, sizeof(RSNet_soleNewCloudStorage_t));
			pSoleset->structsize = sizeof(RSNet_soleNewCloudStorage_t);
			pSoleset->ChannelMask[s32ChnNO/32]	 = 1 << (s32ChnNO%32);
			pSoleset->MotionEnable = pNewCloudStorage->AlarmEnable;
			rs_memcpy_s(pSoleset->DriveName, sizeof(pSoleset->DriveName), pNewCloudStorage->DriveName, sizeof(pSoleset->DriveName));
		}
	}
	else/*NetToParam*/
	{
		IpcSysJsonPara::NewCloudStorage_t CloudStorage,CloudStorageBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW,CloudStorage);
		rs_memcpy_s(&CloudStorageBp,sizeof(IpcSysJsonPara::NewCloudStorage_t),&CloudStorage,sizeof(IpcSysJsonPara::NewCloudStorage_t));
		if(NULL != pNewset)
		{
			//rs_memcpy_s(CloudStorage.Dropboxtoken, pNewset->Dropboxtoken, sizeof(pNewset->Dropboxtoken));
			CloudStorage.CloudType = pNewset->CloudType;
			CloudStorage.CloudEnable = pNewset->cloudEnable;
		}

		if (NULL != pSoleset)
		{
			for (i = 0; i < MAX_CHN_NUM; i++)
			{
				if (CHK_BIT_UNINT(pSoleset->ChannelMask, i))
				{
					if (u32ParseSize < sizeof(RSNet_soleNewCloudStorage_t))
					{
						NewCloudeStorageParamAdapter(NULL, &tmpSoleset, i, ParamToNet, 0);
						rs_memcpy_s(((S8 *)pSoleset + u32ParseSize), (sizeof(RSNet_soleNewCloudStorage_t) - u32ParseSize), ((S8 *)&tmpSoleset + u32ParseSize), (sizeof(RSNet_soleNewCloudStorage_t) - u32ParseSize));
					}
					CloudStorage.AlarmEnable = pSoleset->MotionEnable;
					rs_memcpy_s(CloudStorage.DriveName, sizeof(pSoleset->DriveName), pSoleset->DriveName, sizeof(pSoleset->DriveName));
					RS_S32 len = strlen(CloudStorage.DriveName[0]);
					for(RS_U32 i = len - 1; i > 0;i--)
					{
						if(CloudStorage.DriveName[0][i] == ' ')
						{
							CloudStorage.DriveName[0][i] = '\0';
						}
						else
						{
                          break;
						}
					}
				}
			}
		}
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW, CloudStorage, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW, &CloudStorageBp, &CloudStorage);
	}

	#else
	if(!pSole)
	{
		DEBUG("pSole is NULL");
		return -1;
	}
	RSNet_soleNewCloudStorage_t *pSoleNewCloudStorage = (RSNet_soleNewCloudStorage_t*)pSole;
	RS_U32 structSize = sizeof(RSNet_soleNewCloudStorage_t);
	if (ParamToNet == bDirection)
	{
		const IpcSysJsonPara::NewCloudStorage_t* pNewCloudStorage = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewCloudStorage_t>(IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW);

		pSoleNewCloudStorage->MotionEnable = pNewCloudStorage->CloudEnable;
		rs_memcpy_s(pSoleNewCloudStorage->DriveName,pNewCloudStorage->DriveName,sizeof(pNewCloudStorage->DriveName));
		DEBUG("CloudEnable;%d,DriveName:%s",pSoleNewCloudStorage->MotionEnable,pSoleNewCloudStorage->DriveName);
		pSoleNewCloudStorage->structsize = structSize;
		pSoleNewCloudStorage->ChannelMask[s32ChnNO/32]	 = 1 << (s32ChnNO%32);
	}
	else
	{
		IpcSysJsonPara::NewCloudStorage_t CloudStorage,CloudStorageBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW,CloudStorage);
		rs_memcpy_s(&CloudStorageBp,&CloudStorage,sizeof(NewCloudStorage_t));

		for( RS_S32 i = 0; i < MAX_CHN_NUM; i++ )
		{
			if(CHK_BIT_UNINT(pSoleNewCloudStorage->ChannelMask, i) )
			{
				if (u32ParseSize < sizeof(RSNet_soleNewCloudStorage_t))
				{
					RSNet_soleNewCloudStorage_t tmpNewCloudStorage;
					NewCloudeStorageParamAdapter(&tmpNewCloudStorage, i, ParamToNet, 0);
					rs_memcpy_s(((S8 *)pSoleNewCloudStorage + u32ParseSize), ((S8 *)&tmpNewCloudStorage + u32ParseSize), (sizeof(RSNet_soleNewCloudStorage_t) - u32ParseSize));
				}
				CloudStorage.CloudEnable = pSoleNewCloudStorage->MotionEnable;
				rs_memcpy_s(CloudStorage.DriveName, pSoleNewCloudStorage->DriveName, sizeof(pSoleNewCloudStorage->DriveName));
			}
			if(i == MAX_CHN_NUM-1)
			{
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW, CloudStorage, true);
				RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW, &CloudStorageBp, &CloudStorage);
			}
			else
			{
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW, CloudStorage, false);
			}
			break;
		}
	}
	#endif
	return 0;
}

RS_S32 RsPrivate::ActivateCloudInfo(RS_S32* MsgInfoFlag, RS_VOID *pMsgInfo )
{
	DEBUG("OK");
	if(pMsgInfo == NULL)
	{
		DEBUG("Param invlaid");
		return -1;
	}

    //const IpcSysJsonPara::NewCloudStorage_t* pstNewCloudStorage = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewCloudStorage_t>(IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW);
    const IpcSysJsonPara::NewCloudStorage_t* pstNewCloudStorage = NULL;
	GetStructPtrM(pstNewCloudStorage, IpcSysJsonPara::NewCloudStorage_t, IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW);

	if(pIpcJParmManage().getFuncSwitch()->DropBoxEnable && pstNewCloudStorage->CloudEnable)
	{
	    if(CLOUD_ACTIVE_SUCCESS !=  CloudController::activateForRemote((char*)pMsgInfo, 500))
	    {
			DEBUG("Activate Cloud For Net failed");
			return -1;
		}
	}
	else
	{
		DEBUG("IPC no support Dropbox");
		return -1;
	}

	return 0;
}
#endif

RS_S32 RsPrivate::IsValidReader(RS_S32 s32ReaderID)
{
/*	RS_U32 u32UserKey = GET_USER(s32ReaderID);
	RS_S32 s32ChnNO_Org = GET_CHANNEL(s32ReaderID);
	RS_S32 s32Slot = GET_SLOT(s32ReaderID);
	RS_S32 iStreamType = GET_STREAM(s32ReaderID);
	BOOL bSoleDualtalkChn = 0;

	RS_S32 s32ChnNO = s32ChnNO_Org;
	if( s32ChnNO ==  MAX_CHN_NUM )
	{
		s32ChnNO = GetRealDualtalkChn();
		bSoleDualtalkChn = (s32ChnNO != 0);
	}

	if(iStreamType < 0 || iStreamType > 3)
	{
		DEBUG(" invalid stream type :%d \r\n",iStreamType);
		return -1;
	}

	if((s32ChnNO < 0 || s32ChnNO > MAX_CHN_NUM)||s32Slot > MAX_USER_CONN)
	{
		DEBUG(" invalid readerID : ReaderID=%d(usrKey=%d ch=%d slot=%d) \r\n",s32ReaderID,
				u32UserKey,s32ChnNO,s32Slot);
		return -1;
	}

	UserPreviewInfo_S* pstUPI = &m_vecUPI[s32Slot];
	if(pstUPI == NULL)
	{
		DEBUG(" The reader has been released or doesnt exist! ReaderID=%d(usrKey=%d ch=%d slot=%d)\r\n",s32ReaderID,
				u32UserKey,s32ChnNO,s32Slot);
		return -1;
	}
	if(pstUPI->chnServerUnit[s32ChnNO_Org].cbInUsed == 0)
	{
		DEBUG(" The usrkey does not match or the ch_stream has been released ! ReaderID=%d(usrKey=%d ch=%d slot=%d) \r\n",s32ReaderID,
				u32UserKey,s32ChnNO,s32Slot);
		return -1;
	}
	if(!bSoleDualtalkChn)
	{
		if(!pstUPI->chnServerUnit[s32ChnNO_Org].cbStreamOpen[iStreamType])
		{
			DEBUG(" ch_stream is open! ReaderID=%d(usrKey=%d ch=%d slot=%d) \r\n",s32ReaderID,
					u32UserKey, s32ChnNO, s32Slot);
			return -1;
		}
	}
	else
	{
		if(!pstUPI->isInDualtalk)
		{
			DEBUG(" dualtalk stream is open! ReaderID=%d(usrKey=%d ch=%d slot=%d) \r\n",s32ReaderID,
					u32UserKey, s32ChnNO, s32Slot);
			return -1;
		}
	}*/

	return 0;
}

RS_VOID RsPrivate::EnableNetworkTranslate(RS_S32 s32ChnNO, STREAMTYPE_E enStreamType)
{
	if(s32ChnNO == MAX_CHN_NUM )
	{
		s32ChnNO = GetRealDualtalkChn();
		if(s32ChnNO != 0)
		{
			pthread_rwlock_rdlock(&m_rwlock_translate_dualtalk);
			m_translateInit_dualtalk = true;
			pthread_rwlock_unlock(&m_rwlock_translate_dualtalk);
		}
	}
}

RS_VOID RsPrivate::DisableNetworkTranslate(RS_S32 s32ChnNO, STREAMTYPE_E enStreamType)
{
	if(s32ChnNO == MAX_CHN_NUM )
	{
		s32ChnNO = GetRealDualtalkChn();
		if(s32ChnNO != 0)
		{
			pthread_rwlock_rdlock(&m_rwlock_translate_dualtalk);
			m_translateInit_dualtalk = false;
			pthread_rwlock_unlock(&m_rwlock_translate_dualtalk);
		}
	}
}

RS_S32 RsPrivate::CheckNetworkTranslate(RS_S32 s32ChnNO, STREAMTYPE_E enStreamType)
{
	BOOL bAllowTrans=  false;
	if(s32ChnNO == MAX_CHN_NUM )
	{
		s32ChnNO = GetRealDualtalkChn();
		if(s32ChnNO != 0)
		{
			pthread_rwlock_rdlock(&m_rwlock_translate_dualtalk);
			bAllowTrans = m_translateInit_dualtalk;
			pthread_rwlock_unlock(&m_rwlock_translate_dualtalk);
			return bAllowTrans;
		}
	}
	return bAllowTrans ? 0 : -1;
}

RS_BOOL RsPrivate::IsEnableTranslate(RS_S32 s32ChnNO, STREAMTYPE_E enStreamType)
{
	RS_BOOL bAllowTrans=  RS_FALSE;
	if(s32ChnNO == MAX_CHN_NUM )
	{
		s32ChnNO = GetRealDualtalkChn();
		if(s32ChnNO != 0)
		{
			pthread_rwlock_rdlock(&m_rwlock_translate_dualtalk);
			bAllowTrans = (RS_BOOL)m_translateInit_dualtalk;
			pthread_rwlock_unlock(&m_rwlock_translate_dualtalk);
			return bAllowTrans;
		}
	}
	return bAllowTrans;
}

RS_S32 RsPrivate::GetRealFrame(VOID *preadid, FRAMEINFO_S *dataInfo)
{
	#if 0
	char *pos;
	stream_buffer::preview_reader rid = (stream_buffer::preview_reader)preadid;
	stream_buffer::preview_guard prevgd(rid);
	if(prevgd.is_overwritten())
	{
		return -1;
	}

	if(dataInfo != NULL)
	{
		pos = (char*)prevgd.get_frame();
		RSFrameHead* fpos = (RSFrameHead*)pos;
		if(pos != NULL)
		{
			unsigned int datalen = fpos->FrameSize+sizeof(RSFrameHead);
			dataInfo->bIsHasFrame = 1;
			if(dataInfo->ps8Buffer != NULL )
			{
				if( datalen <= dataInfo->u32FrameLen)
					rs_memcpy_s(dataInfo->ps8Buffer, fpos, datalen);
				else
				{
					free(dataInfo->ps8Buffer);
					dataInfo->ps8Buffer = (char*)malloc(datalen);
					dataInfo->u32FrameLen = datalen;
					rs_memcpy_s(dataInfo->ps8Buffer, fpos, datalen);
				}
			}
			else
			{
				dataInfo->ps8Buffer = (char*)malloc(datalen);
				dataInfo->u32FrameLen = datalen;
				rs_memcpy_s(dataInfo->ps8Buffer, fpos, datalen);
			}
		}
		else
		{
			return -1;
		}
	}
	#endif
	return 0;
}

RS_BOOL RsPrivate::StreamIsExist(RS_S32 s32ChnNO, STREAMTYPE_E enStreamType)
{
	return RS_TRUE;
}

RS_S32 RsPrivate::GetStreamBufSize(RS_S32 s32ChnNO, STREAMTYPE_E enStreamType)
{
	if(( s32ChnNO < 0 || s32ChnNO > MAX_CHN_NUM ))
	{
		DEBUG(" Invalid argument : %s \r\n",__FUNCTION__);
		return RS_FALSE;
	}
	if(enStreamType == STREAM_TYPE_MAIN)
	{
		return 1024*1024;
	}
	else if(enStreamType == STREAM_TYPE_SUB)
	{
		return 512*1024;
	}
	else
	{
		return 128*1024;
	}

}

RS_S32 RsPrivate::RequestIFrame(RS_S32 s32ChnNO, STREAMTYPE_E enStreamType)
{
	/*currently useless*/
	return 0;
}

RS_S32 RsPrivate::GetStreamInfo(RS_S32 s32ChnNO, STREAMTYPE_E enStreamType, STREAMINFO_S *si)
{
	Size_t size;
	switch(enStreamType)
	{
		case STREAM_TYPE_SUB:
			{
				//const IpcSysJsonPara::SubStreamParam_t*  pstSubStreamParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SubStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_SUB);
				const IpcSysJsonPara::SubStreamParam_t* pstSubStreamParam = NULL;
				GetStructPtrM(pstSubStreamParam, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
				si->videoAttr.encType    =  (VENCTYPE_E)(pstSubStreamParam[s32ChnNO].VideoType);
				if(pstSubStreamParam[s32ChnNO].BitrateMode == 0)
				{
					si->videoAttr.bitRate    =  gSubBitRate[pstSubStreamParam[s32ChnNO].Bitrate];
				}
				else
				{
					si->videoAttr.bitRate    =  pstSubStreamParam[s32ChnNO].CustomBitrate;
				}
				si->videoAttr.fFrameRate = pstSubStreamParam[s32ChnNO].Fps;
				size = GetImageSize((Resolution_E)pstSubStreamParam[s32ChnNO].Resolution);
				si->videoAttr.u32Height = size.h;
				si->videoAttr.u32Width = size.w;
				si->audioAttr.u32SampleRate = pstSubStreamParam[s32ChnNO].AudioBitRate;
				si->audioAttr.encType = (AENCTYPE_E)pstSubStreamParam[s32ChnNO].Audiotype;
			}
			break;
		case STREAM_TYPE_MAIN:
			{
                const IpcSysJsonPara::MainStreamParam_t *pstMainStreamEffect = NULL;
                GetStructPtrM(pstMainStreamEffect, IpcSysJsonPara::MainStreamParam_t,
                              MediaManage::Instance()->GetAlarmStreamState() ? IpcSysJsonPara::TYPE_STREAM_ALARM
                                                                             : IpcSysJsonPara::TYPE_STREAM_MAIN);

                si->videoAttr.encType = (VENCTYPE_E)(pstMainStreamEffect[s32ChnNO].VideoType);
				if(pstMainStreamEffect[s32ChnNO].BitrateMode == 0)
				{
					si->videoAttr.bitRate = gMainBitRate[pstMainStreamEffect[s32ChnNO].Bitrate];
				}
				else
				{
					si->videoAttr.bitRate = pstMainStreamEffect[s32ChnNO].CustomBitrate;
				}
				si->videoAttr.fFrameRate = pstMainStreamEffect[s32ChnNO].Fps;

				if(pstMainStreamEffect[s32ChnNO].Resolution == RES_9M)
				{
					si->videoAttr.u32Height = 3008;
					si->videoAttr.u32Width = 3008;
				}
				else if(pstMainStreamEffect[s32ChnNO].Resolution == RES_FE_1080)
				{
					si->videoAttr.u32Height = 1088;
					si->videoAttr.u32Width = 1088;
				}
				else
				{
					size = GetImageSize((Resolution_E)pstMainStreamEffect[s32ChnNO].Resolution);
					si->videoAttr.u32Height = size.h;
					si->videoAttr.u32Width = size.w;
				}

				si->audioAttr.u32SampleRate =  pstMainStreamEffect[s32ChnNO].AudioBitRate;
				si->audioAttr.encType  = (AENCTYPE_E) pstMainStreamEffect[s32ChnNO].Audiotype;
			}
			break;
		case STREAM_TYPE_MOBILE:
			{
				//const IpcSysJsonPara::MobileStreamParam_t*  pstMobileStreamParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MOBILE);
				const IpcSysJsonPara::MobileStreamParam_t* pstMobileStreamParam = NULL;
				GetStructPtrM(pstMobileStreamParam, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);
				si->videoAttr.encType     =  (VENCTYPE_E)(pstMobileStreamParam[s32ChnNO].VideoType);
				if(pstMobileStreamParam[s32ChnNO].BitrateMode == 0)
				{
					si->videoAttr.bitRate    =  gSubBitRate[pstMobileStreamParam[s32ChnNO].Bitrate];
				}
				else
				{
					si->videoAttr.bitRate    =  pstMobileStreamParam[s32ChnNO].CustomBitrate;
				}
				si->videoAttr.fFrameRate  =  pstMobileStreamParam[s32ChnNO].Fps;
				size = GetImageSize((Resolution_E)pstMobileStreamParam[s32ChnNO].Resolution);
				si->videoAttr.u32Height = size.h;
				si->videoAttr.u32Width = size.w;
				si->audioAttr.u32SampleRate = pstMobileStreamParam[s32ChnNO].AudioBitRate;
				si->audioAttr.encType = (AENCTYPE_E)pstMobileStreamParam[s32ChnNO].Audiotype;
			}
			break;
		case STREAM_TYPE_DUALTALK:
			break;
		case STREAM_TYPE_REPORT:
			break;
#ifdef _SUPPORT_STREAM_FOURTH_
		case STREAM_TYPE_FOURTH:
			{
				//const IpcSysJsonPara::MobileStreamParam_t* pstFourthStreamParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MobileStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_FOURTH);
				const IpcSysJsonPara::MobileStreamParam_t* pstFourthStreamParam = NULL;
				GetStructPtrM(pstFourthStreamParam, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_FOURTH);
				si->videoAttr.encType     =  (VENCTYPE_E)(pstFourthStreamParam[s32ChnNO].VideoType);
				if(pstFourthStreamParam[s32ChnNO].BitrateMode == 0)
				{
					si->videoAttr.bitRate    =  gSubBitRate[pstFourthStreamParam[s32ChnNO].Bitrate];
				}
				else
				{
					si->videoAttr.bitRate    =  pstFourthStreamParam[s32ChnNO].CustomBitrate;
				}
				si->videoAttr.fFrameRate  =  pstFourthStreamParam[s32ChnNO].Fps;
				size = GetImageSize((Resolution_E)pstFourthStreamParam[s32ChnNO].Resolution);
				si->videoAttr.u32Height = size.h;
				si->videoAttr.u32Width = size.w;
				si->audioAttr.u32SampleRate = pstFourthStreamParam[s32ChnNO].AudioBitRate;
				si->audioAttr.encType = (AENCTYPE_E)pstFourthStreamParam[s32ChnNO].Audiotype;
			}
			break;
#endif
		default:
			DEBUG(" invalid argument : enStreamType = %d \r\n",(int)enStreamType);
			return -1;
	}

	if(si->videoAttr.encType > VENC_H265)
	{
		si->videoAttr.encType = VENC_JPEG;
	}

	return 0;
}
#if 0
RS_S32 RsPrivate::OpenDualTalkDec(RS_S32 s32DualTalkChn)
{
	DEBUG("OK");
	return CMediaManage::Instance()->OpenDualTalkDec();
}

RS_S32 RsPrivate::CloseDualTalkDec(RS_S32 s32DualTalkChn)
{
	DEBUG("OK");
	return CMediaManage::Instance()->CloseDualTalkDec();
}

RS_S32 RsPrivate::InitDualTalkStream()
{
	return CMediaManage::Instance()->InitDualTalkStream();
}

RS_S32 RsPrivate::DestroyDualTalkStream()
{
	return CMediaManage::Instance()->DestroyDualTalkStream();
}

RS_S32 RsPrivate::EnableStorage(RS_BOOL bEnable)
{
	if(bEnable)
	{
        return CMediaManage::Instance()->InitDualTalkStream();
	}
	else
	{
        return CMediaManage::Instance()->DestroyDualTalkStream();
	}
}

RS_S32 RsPrivate::StoreFrame(RSFrameHead* pFrame)
{
	return CMediaManage::Instance()->StoreFrame(pFrame);
}

RS_S32 RsPrivate::ConsumeFrame(RSFrameHead* pFrame)
{
	return CMediaManage::Instance()->ConsumeFrame(pFrame);
}
#endif
#ifdef _SUPPORT_AUDIODETECTION_
RS_VOID RsPrivate::GetSDAlarmValue(RsNet_GetSDAlarmValueRsp_t &vl)
{
	vl.structSize = sizeof(RsNet_GetSDAlarmValueRsp_t);
	vl.sdvalue = 0;
	return;
}
#endif

RS_VOID RsPrivate::PassthroughTalkStart()
{
	DEBUG("OK");

	if(!pIpcJParmManage().getFuncSwitch()->DualTalkEnable)
	{
		return;
	}

	SpeakerManage::Instance()->Control(true);
	return;

}
RS_VOID RsPrivate::PassthroughTalkStop()
{
	DEBUG("OK");

	if(!pIpcJParmManage().getFuncSwitch()->DualTalkEnable)
	{
		return;
	}
	SpeakerManage::Instance()->Control(false);
	return;

}

RS_VOID RsPrivate::RemoteClientLogin(RS_U32 id, RS_U8 *mac)
{
	if(mac == NULL)
		return;
	
	string macstr = (RS_S8*)mac;
	string idstr = std::to_string(id);
	if(0 == macstr.length() || 0 == macstr.compare("00-00-00-00-00-00"))
	{	
		CDEBUG(DBG_COLOR_RED, "RemoteClientLogin id = %d mac is empty", id, mac);
		return;
	}
	ANRInfo_t stANRInfo{};
	stANRInfo.id = idstr;
	stANRInfo.dev_flag = macstr;
	for(auto it = MainThread::Instance()->m_veANRInfo.begin(); it != MainThread::Instance()->m_veANRInfo.end(); it++)
	{
		DEBUG("\e[1;35m [%s]<%d>[---it->dev_flag=%s----]\033[0m\n",__func__,__LINE__,it->dev_flag.c_str());
		if(0 == it->dev_flag.compare(stANRInfo.dev_flag))
		{
			if(it->start_time != 0)
			{
				DateTime_t endDate = SysTimeManage::GetSysTime();
                endDate.year -= 2000;
				DEBUG("\e[1;35m [%s]<%d>[-endDate[%d:%d:%d:%d]------]\033[0m\n",__func__,__LINE__,endDate.day,endDate.hour,endDate.minute,endDate.second);
				it->end_time = DateTimeToU32(&endDate);
				CDEBUG(DBG_COLOR_RED, "  end_time %d", it->end_time);
				it->id = idstr;
			}

			
            for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
            {
                LinkRecord::Instance()->SetSupplyNetBreakRec(s32Chn, false);
            }
			return;
		}
	}
	CDEBUG(DBG_COLOR_RED, "RemoteClientLogin id = %d info push", id);
	MainThread::Instance()->m_veANRInfo.push_back(stANRInfo);
	
}

RS_VOID RsPrivate::RemoteClientLogOut(RS_U32 id)
{
	CDEBUG(DBG_COLOR_RED, "RemoteClientLogOut id = %d ", id);
	string idstr = std::to_string(id);
	for(auto it = MainThread::Instance()->m_veANRInfo.begin(); it != MainThread::Instance()->m_veANRInfo.end(); it++)
	{
		DEBUG("\033[1;33m [%s]<%d>[---it->id=%s----]\033[0;39m\n",__func__,__LINE__,it->id.c_str());		
		if(it->id == idstr)
		{
			DEBUG("\033[1;33m [%s]<%d>[---it->enable=%d----]\033[0;39m\n",__func__,__LINE__,it->enable);
			if(it->enable == true)
			{
				DEBUG("\033[1;33m [%s]<%d>[-------]\033[0;39m\n",__func__,__LINE__);
				//struct timeval tval; 
				//gettimeofday(&tval, NULL); 
				//it->start_time = tval.tv_sec;
				DateTime_t startDate = SysTimeManage::GetSysTime();
                startDate.year -= 2000;
				
				DEBUG("\e[1;35m [%s]<%d>[-startDate[%d:%d:%d:%d]------]\033[0m\n",__func__,__LINE__,startDate.day,startDate.hour,startDate.minute,startDate.second);
				it->start_time = DateTimeToU32(&startDate);
				
				CDEBUG(DBG_COLOR_RED, "start_time %d ", it->start_time);
				
				for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
                {
                    LinkRecord::Instance()->SetSupplyNetBreakRec(s32Chn, true);
                }
			}
		}
	}
}

RS_S32 RsPrivate::GetPassThroughTalkStatus(int ch)
{
	DEBUG("OK");

	if(!pIpcJParmManage().getFuncSwitch()->DualTalkEnable)
	{
		return 0;
	}
	
	LightSiren_Manager::Instance()->remote_config_siren(0, false);

	SpeakerManage::Instance()->Control(true);

	return 0;
}

RS_VOID RsPrivate::PassthroughTalkEnd(RS_S32 s32DualTalkChn)
{
	DEBUG("OK");

	if(!pIpcJParmManage().getFuncSwitch()->DualTalkEnable)
	{
		return;
	}
	
	SpeakerManage::Instance()->Control(false);

	return;
}

RS_S32 RsPrivate::PassthroughTalkData(RSFrameHead* pRSFrame, RS_S32 s32DualTalkChn)
{
	if(!pIpcJParmManage().getFuncSwitch()->DualTalkEnable)
	{
		return -1;
	}

	if(pRSFrame == NULL || pRSFrame->FrameTag != RSFrameTag)
	{
		DEBUG("## frameinfo error ##");
		return -1;
	}

	 
	//const IpcSysJsonPara::VolumeParam_t* pstVolume = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::VolumeParam_t>(IpcSysJsonPara::TYPE_RECORD_VOLUME);
	const IpcSysJsonPara::VolumeParam_t* pstVolume = NULL;
	GetStructPtrM(pstVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
	if(pstVolume->AudioSwitch)
	{
	    std::vector<char> vData((484 + sizeof(RSFrameHead)), 0x0);
		rs_memcpy_s(vData.data(), (484 + sizeof(RSFrameHead)), pRSFrame, (484 + sizeof(RSFrameHead)));
		MediaManage::Instance()->SendDualTalkData((char *)vData.data(), (484 + sizeof(RSFrameHead)));
	}

	return 0;
}

RS_S32 RsPrivate::Play(RSFrameHead* pRSFrame, S32 s32DualTalkChn, char ipcflag)
{
	if(!pIpcJParmManage().getFuncSwitch()->DualTalkEnable)
	{
		return -1;
	}

	if( pRSFrame == NULL || pRSFrame->FrameTag != RSFrameTag )
	{
		DEBUG("frameinfo error !");
		return -1;
	}

	//HyWriteFile((RS_U8 *)pRSFrame + sizeof(RSFrameHead) + 4, 480);
	//HyWriteFile((RS_U8 *)pRSFrame + sizeof(RSFrameHead) + 4 + 480 + 4, 480);

	 
	//const IpcSysJsonPara::VolumeParam_t* pstVolume = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::VolumeParam_t>(IpcSysJsonPara::TYPE_RECORD_VOLUME);
	const IpcSysJsonPara::VolumeParam_t* pstVolume = NULL;
	GetStructPtrM(pstVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
	if(pstVolume->AudioSwitch)
	{
        std::vector<char> vData((484 + sizeof(RSFrameHead)), 0x0);
		rs_memcpy_s(vData.data(), (484 + sizeof(RSFrameHead)), pRSFrame, (484 + sizeof(RSFrameHead)));
		MediaManage::Instance()->SendDualTalkData((char *)vData.data(), (484 + sizeof(RSFrameHead)));
	}

	return 0;
}

RS_S32 RsPrivate::DisplayDualTalking()
{
	DEBUG("---------------------------------");
	return 1;
}

RS_S32 RsPrivate::RemoteCloseDualTalk(int ch , char flag)
{
	DEBUG("---------------------------------");
	return 1;
}

RS_S32 RsPrivate::CanDualtalkRelease()
{
	DEBUG("---------------------------------");
	return UserPreviewInfo_S::isInDualtalk ? 0 : 1;
}

#if 0
RS_S32 RsPrivate::GetDualtalkChn()
{
	return CMediaManage::Instance()->GetDualtalkChn();
}
#endif

RS_S32 RsPrivate::VideoActivation( U32 *u32ChannelBitmap)
{
 	return 0;
}

RS_BOOL RsPrivate::CloseDualTalkByUI(RS_S32 flag)
{
	return RS_FALSE;
}

 
RS_S32 RsPrivate::CheckIP(RS_U8 *paddr)
{
	if(pIpcJParmManage().getFuncSwitch()->IPFilterFlag )
	{
		 
		return 0;
	}

	if (NULL == paddr)
	{
		DEBUG("Invalid IP Address!\n");
		return -1;
	}

	RS_U8 ipaddr[16];
	RS_U8 ipBuff[64];
	int ipType = InvalidIP;

	IpcSysJsonPara::NewFilterIPAddress_t mBlacklist[64];   
	IpcSysJsonPara::NewFilterIPAddress_t mWhitelist[64];   
	rs_memset_s(mWhitelist, sizeof(mWhitelist), 0, sizeof(mWhitelist));
	rs_memset_s(mBlacklist, sizeof(mBlacklist), 0, sizeof(mBlacklist));

	rs_memset_s(ipaddr, sizeof(ipaddr), 0, sizeof(ipaddr));
	rs_memset_s(ipBuff, sizeof(ipBuff), 0, sizeof(ipBuff));
	//const IpcSysJsonPara::NewIPFilterParam_t *pIPFilter = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewIPFilterParam_t>(IpcSysJsonPara::TYPE_NETWORK_IPFILTER_NEW);
	const IpcSysJsonPara::NewIPFilterParam_t* pIPFilter = NULL;
	GetStructPtrM(pIPFilter, IpcSysJsonPara::NewIPFilterParam_t, IpcSysJsonPara::TYPE_NETWORK_IPFILTER_NEW);
	rs_memcpy_s(mWhitelist, sizeof(mWhitelist), pIPFilter->Whitelist, sizeof(mWhitelist));
	rs_memcpy_s(mBlacklist, sizeof(mBlacklist), pIPFilter->Blacklist, sizeof(mBlacklist));

	for (int i = 0; i < 64; i++)
	{
		
		if (Ipv4Address == mWhitelist[i].IPType)
		{
			ipv4ToIpv6((char *)mWhitelist[i].StartIPAddress, (char *)mWhitelist[i].StartIPAddress);
			ipv4ToIpv6((char *)mWhitelist[i].EndIPAddress, (char *)mWhitelist[i].EndIPAddress);
		}

		if (Ipv4Address == mBlacklist[i].IPType)
		{
			ipv4ToIpv6((char *)mBlacklist[i].StartIPAddress, (char *)mBlacklist[i].StartIPAddress);
			ipv4ToIpv6((char *)mBlacklist[i].EndIPAddress, (char *)mBlacklist[i].EndIPAddress);
		}
	}

	ipType = doJudgingIPtype((char *)paddr); 
	if (InvalidIP == ipType)
	{
		return -1;
	}

	if(Ipv4Address == ipType){
		rs_sprintf_s((char *)&ipBuff, sizeof(ipBuff), "::ffff:%s", paddr);
	}
	stringToIpv6(ipType? (char *)paddr : (char *)&ipBuff, ipaddr, Ipv6Address); 
	DEBUG("EnableIPFilter:%d\n",pIPFilter->EnableIPFilter);
	if (1 == pIPFilter->EnableIPFilter)
	{
		if (0 == pIPFilter->ChooseIPFilter) 
		{
			for (RS_U32 i = 0; i < pIPFilter->WhitelistCount; i++)
			{
				if(isContainAdder(mWhitelist[i].StartIPAddress,
								  mWhitelist[i].EndIPAddress,
								  ipaddr, 16))
					return 0;
			}

			return -1;
		}
		else if (1 == pIPFilter->ChooseIPFilter) 
		{
			for (RS_U32 i = 0; i < pIPFilter->BlacklistCount; i++)
			{
				if(isContainAdder(mBlacklist[i].StartIPAddress,
								  mBlacklist[i].EndIPAddress,
								  ipaddr, 16))
					return -1;
			}

			return 0;
		}
		else
		{
			return -1;
		}
	}
	else
	{
		return 0;
	}
}

RS_U32 RsPrivate::GetPlayBackMemSize(unsigned char streamType)
{
	 
#if defined(__PLATFORM_MTK_SSC339G__)
	#ifdef _SDK_SC338Q_64M_
	return 512*1024;
	#else
	return 1024*1024;
	#endif
#elif defined(__PLATFORM_MTK_SSC335X__) || defined(__PLATFORM_MTK_SSC327DE__)
	return 512*1024;
#else
	return (2048 * 1024);
#endif
}

RS_S32 RsPrivate::DeleteLogs()
{
	DEBUG("OK");
	return Log::Instance()->ClearLog();
}

RS_S32 RsPrivate::ParamImportAndExport(char *pfilename, char *parambuf, int parambuflen, char flag)
{
	if(!parambuf)
	{
		return -1;
	}

	if(flag == 0)//0: export, 1:import 
	{
		
		rs_memcpy_s(pfilename, sizeof(PARAMTER_PAGE_NAME), PARAMTER_PAGE_NAME, sizeof(PARAMTER_PAGE_NAME));
		

#if defined(_SUPPORT_PARAM_ENCRYPTION_) || defined(_SUPPORT_PARAM_COMPRESS_)
		return pIpcJParmManage().ExportParameter(parambuf,true);
#else
		if(pIpcJParmManage().ExportParameter(parambuf,false) < 0)
		{
			return -1;
		}
		return 0;//sizeof(RsIpcParam_t);
#endif
	}
	else if(flag == 1)
	{
#if defined(_SUPPORT_PARAM_ENCRYPTION_) || defined(_SUPPORT_PARAM_COMPRESS_)
		return pIpcJParmManage().ImportParameter(parambuf,true);
#else
		RS_S32 ret = pIpcJParmManage().ImportParameter(parambuf,false);
		if( ret == 1)
		{
			DEBUG("Import Param success!return:1");
			return 1;
		}
		else
		{
			DEBUG("Import Param failed!return:-1");
			return -1;
		}
#endif
	}
	return -1;
}

RS_S32 RsPrivate::GetProductCustomVal()
{
	//const IpcSysJsonPara::KeyParam_t* pKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
	const IpcSysJsonPara::KeyParam_t* pKeyParam = NULL;
	GetStructPtrM(pKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
	switch(pKeyParam->IECustom)
	{
		/*case CUSTOMER_CDOUBLES:
			return CUS_Cdoubles;
			break;*/
		case CUSTOMER_OPTIMUS:
			return CUS_OPTIMUS;
			break;
		case CUSTOMER_RAYDIN:
		case CUSTOMER_BALANDI:
			return CUS_RAYDIN;
			break;
		case CUSTOMER_WTW:
			return CUS_WTW;
			break;
		case CUSTOMER_HD_PRO:
			return CUS_HDPRO;
			break;
		case CUSTOMER_UHDPRO:
			return CUS_HDPRO;
			break;
		default:
			break;
	}

	return CUS_Normal;
}

RS_BOOL RsPrivate::IsZipDevices()
{
	
	return RS_FALSE;
}

RS_S32 RsPrivate::RequestAlarmListReaderID(RS_U32 *pu32ReturnReaderID)
{
	DEBUG("OK");
	return 0;
}

RS_S32 RsPrivate::ReleaseAlarmListReaderID(RS_U32 u32ReaderID)
{
	DEBUG("OK");
	return 0;
}

#if 0
RS_S32 RsPrivate::GetAlarmInfo(RS_U32 u32ReaderID, INTF_ALARM_INFO_S *pReturnAlarmInfo)
{
	if(!pReturnAlarmInfo)
	{
		return -1;
	}
	ALARM_INFO_S alarmInfo;
	rs_memset_s(&alarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));

	RS_S32 ret = AlarmList::Instance()->GetAlarmInfo(u32ReaderID, &alarmInfo);
	if(ret != 0 )
	{
		return ret;
	}

	if(DisarmManage::Instance()->CheckMobilePush())
	{
		return -2;
	}

	const IpcSysJsonPara::VVPushSubscripParam_t* pVVPush = NULL;
	GetStructPtrM(pVVPush, IpcSysJsonPara::VVPushSubscripParam_t, IpcSysJsonPara::TYPE_NETWORK_VVPUSH);
	rs_memcpy_s(&pReturnAlarmInfo->AlarmTime, sizeof(pReturnAlarmInfo->AlarmTime), &alarmInfo.AlarmTime, sizeof(pReturnAlarmInfo->AlarmTime));
	const IpcSysJsonPara::PushMsgParam_t* pstPushMsgParam = NULL;
	GetStructPtrM(pstPushMsgParam, IpcSysJsonPara::PushMsgParam_t, IpcSysJsonPara::TYPE_PUSHMSGPARAM);
     
	switch(alarmInfo.AlarmType)
	{
		case IO_ALARM_E:
			rs_memset_s(pReturnAlarmInfo->GeneralAlarm.IOName,sizeof(pReturnAlarmInfo->GeneralAlarm.IOName),0,sizeof(pReturnAlarmInfo->GeneralAlarm.IOName));
			pReturnAlarmInfo->AlarmType 				 = INTF_IO_ALARM_E;
			pReturnAlarmInfo->GeneralAlarm.s32Channel 	 = alarmInfo.GeneralAlarm.s32Channel;
			pReturnAlarmInfo->GeneralAlarm.s32Status  	 = alarmInfo.GeneralAlarm.s32Status;
			pReturnAlarmInfo->GeneralAlarm.s8RecState 	 = alarmInfo.GeneralAlarm.s8RecState;
			pReturnAlarmInfo->GeneralAlarm.s8RecSchedule = alarmInfo.GeneralAlarm.s8RecSchedule;
			pReturnAlarmInfo->GeneralAlarm.u32Abilities	 = alarmInfo.GeneralAlarm.u32Abilities;
			pReturnAlarmInfo->GeneralAlarm.u32ChannelBit = alarmInfo.GeneralAlarm.u32ChannelBit;
			rs_memset_s(pReturnAlarmInfo->GeneralAlarm.u32ChannelBit_EX, sizeof(pReturnAlarmInfo->GeneralAlarm.u32ChannelBit_EX), 0, sizeof(pReturnAlarmInfo->GeneralAlarm.u32ChannelBit_EX));
			if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_LOREX)
			{
				if(CHK_BIT_UNINT(&pVVPush->ioAlarm[0], 0))
				{
					pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_ON;
				}
				else
				{
					pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_OFF;
				}
			}
			else
			{
				pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_ON;
			}
			
			if(pIpcJParmManage().getFuncSwitch()->PushType == PUSH_TUTK_NEW)
			{
				if(pstPushMsgParam->ioAlarm == 1)
				{
					DEBUG("IO_ALARM_E PUSH SWITCH_ON");
					pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_ON;
				}
				else
				{
					DEBUG("IO_ALARM_E PUSH SWITCH_OFF");
					pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_OFF;
				}
			}
			break;
		case MOTION_ALARM_E:
			pReturnAlarmInfo->AlarmType 				 = INTF_MOTION_ALARM_E;
			pReturnAlarmInfo->GeneralAlarm.s32Channel    = alarmInfo.GeneralAlarm.s32Channel;
			pReturnAlarmInfo->GeneralAlarm.s32Status     = alarmInfo.GeneralAlarm.s32Status;
			pReturnAlarmInfo->GeneralAlarm.s8RecState    = alarmInfo.GeneralAlarm.s8RecState;
			pReturnAlarmInfo->GeneralAlarm.s8RecSchedule = alarmInfo.GeneralAlarm.s8RecSchedule;
			pReturnAlarmInfo->GeneralAlarm.u32Abilities  = alarmInfo.GeneralAlarm.u32Abilities;
			pReturnAlarmInfo->GeneralAlarm.u32ChannelBit = alarmInfo.GeneralAlarm.u32ChannelBit;
			rs_memset_s(pReturnAlarmInfo->GeneralAlarm.u32ChannelBit_EX, sizeof(pReturnAlarmInfo->GeneralAlarm.u32ChannelBit_EX), 0, sizeof(pReturnAlarmInfo->GeneralAlarm.u32ChannelBit_EX));
			if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_LOREX)
			{
				if(CHK_BIT_UNINT(&pVVPush->motionAlarm[0], 0))
				{
					pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_ON;
				}
				else
				{
					pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_OFF;
				}
			}
			else
			{
				pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_ON;
			}
			
			if(pIpcJParmManage().getFuncSwitch()->PushType == PUSH_TUTK_NEW)
			{
				if(pstPushMsgParam->motionAlarm == 1)
				{
					DEBUG("MOTION_ALARM_E PUSH SWITCH_ON");
					pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_ON;
				}
				else
				{
					DEBUG("MOTION_ALARM_E PUSH SWITCH_OFF");
					pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_OFF;
				}
			}
			break;
		case AI_ALARM_E:
			break;
		case AVD_ALARM_E:
			break;
		case AI_RULE_E:
			break;
		case VIDEOLOSS_ALARM_E:
			break;
		case HDD_ALARM_E:
			break;
		case DEVSTATUS_REPORT_E:
			pReturnAlarmInfo->AlarmType = INTF_DEVSTATUS_REPORT_E;
			pReturnAlarmInfo->GeneralAlarm.s32Status  = alarmInfo.GeneralAlarm.s32Status;
			pReturnAlarmInfo->GeneralAlarm.u32Abilities  = alarmInfo.GeneralAlarm.u32Abilities;
			pReturnAlarmInfo->GeneralAlarm.u32ChannelBit = alarmInfo.GeneralAlarm.u32ChannelBit;
			break;
		case TELMODULE_ALARM_E:
			break;
		case MDVR_ALARM_E:
			break;
		case ICCARD_ALARM_E:
			break;
		case RECORDSTATUS_ALARM_E:
			pReturnAlarmInfo->AlarmType = INTF_RECORDSTATUS_ALARM_E;
			pReturnAlarmInfo->RecordStatusAlarm.RecordAlarmType = alarmInfo.RecordStatusAlarm.RecordAlarmType;
			pReturnAlarmInfo->RecordStatusAlarm.ChannelNum   = alarmInfo.RecordStatusAlarm.ChannelNum;
			pReturnAlarmInfo->RecordStatusAlarm.RecordStatus = alarmInfo.RecordStatusAlarm.RecordStatus;
			pReturnAlarmInfo->RecordStatusAlarm.AlarmType 	 = alarmInfo.RecordStatusAlarm.SmartType;
			pReturnAlarmInfo->GeneralAlarm.u32Abilities  	 = alarmInfo.GeneralAlarm.u32Abilities;
			pReturnAlarmInfo->GeneralAlarm.u32ChannelBit = alarmInfo.GeneralAlarm.u32ChannelBit;
			break;
		case HDDSTATUS_ALARM_E:
			pReturnAlarmInfo->AlarmType = INTF_HDDSTATUS_ALARM_E;
			if(alarmInfo.HddStatusAlarm.HddStatus == HDDS_UNFORMAT)
			{
				pReturnAlarmInfo->HddStatusAlarm.HddStatus = RSNET_HDDSTATUS_UNFORMAT;
			}
	        else if(alarmInfo.HddStatusAlarm.HddStatus == HDDS_OK)
			{
				pReturnAlarmInfo->HddStatusAlarm.HddStatus = RSNET_HDDSTATUS_OK;
			}
	        else if(alarmInfo.HddStatusAlarm.HddStatus == HDDS_BAD)
			{
				pReturnAlarmInfo->HddStatusAlarm.HddStatus = RSNET_HDDSTATUS_BAD;
			}
	        else if(alarmInfo.HddStatusAlarm.HddStatus == HDDS_FULL)
			{
				pReturnAlarmInfo->HddStatusAlarm.HddStatus = RSNET_HDDSTATUS_FULL;
			}
	        else if(alarmInfo.HddStatusAlarm.HddStatus == HDDS_RDONLY)
			{
				pReturnAlarmInfo->HddStatusAlarm.HddStatus = RSNET_HDDSTATUS_FERROR;
			}
			else
			{
				pReturnAlarmInfo->HddStatusAlarm.HddStatus = RSNET_HDDSTATUS_NULL;
			}
			rs_memcpy_s(pReturnAlarmInfo->HddStatusAlarm.HddSN, sizeof(alarmInfo.HddStatusAlarm.HddSN), &alarmInfo.HddStatusAlarm.HddSN, sizeof(alarmInfo.HddStatusAlarm.HddSN));
			pReturnAlarmInfo->GeneralAlarm.u32Abilities  = alarmInfo.GeneralAlarm.u32Abilities;
			pReturnAlarmInfo->GeneralAlarm.u32ChannelBit = alarmInfo.GeneralAlarm.u32ChannelBit;
			
			if(pIpcJParmManage().getFuncSwitch()->PushType == PUSH_TUTK_NEW)
			{
				if(pstPushMsgParam->hddPush == 1)
				{
					DEBUG("HDDSTATUS_ALARM_E PUSH SWITCH_ON");
					pReturnAlarmInfo->HddStatusAlarm.s8PushEnable  = SWITCH_ON;
				}
				else
				{
					DEBUG("HDDSTATUS_ALARM_E PUSH SWITCH_OFF");
					pReturnAlarmInfo->HddStatusAlarm.s8PushEnable  = SWITCH_OFF;
				}
			}
			else
			{
				pReturnAlarmInfo->HddStatusAlarm.s8PushEnable  = SWITCH_ON;
				DEBUG("HDDSTATUS_ALARM_E PUSH SWITCH_ON");
			}
			break;
		case FTPUPGRADE_ALARM_E:
			pReturnAlarmInfo->AlarmType = INTF_UPGRADE_ALARM_E;
			pReturnAlarmInfo->FtpUpgradeAlarm.UpgradeProcess = alarmInfo.FtpUpgradeAlarm.UpgradeProcess;
			
			switch(alarmInfo.FtpUpgradeAlarm.UpgradeStatus)
			{
				case dlupgrade::DL_ST_DL_FINISH:
					pReturnAlarmInfo->FtpUpgradeAlarm.UpgradeStatus = 0;break;
				case dlupgrade::DL_ST_DOWNLOADING:
					pReturnAlarmInfo->FtpUpgradeAlarm.UpgradeStatus = 1;break;
				case dlupgrade::DL_ST_DL_FAILURE:
					pReturnAlarmInfo->FtpUpgradeAlarm.UpgradeStatus = 4;break;
				default:
					pReturnAlarmInfo->FtpUpgradeAlarm.UpgradeStatus = 1;break;
			}
			break;
		case VIDEO_HIDE_ALARM_E:
			pReturnAlarmInfo->AlarmType = INTF_VIDEO_HIDE_ALARM_E;
			pReturnAlarmInfo->GeneralAlarm.s32Channel 	 = alarmInfo.GeneralAlarm.s32Channel;
			pReturnAlarmInfo->GeneralAlarm.s32Status  	 = alarmInfo.GeneralAlarm.s32Status;
			pReturnAlarmInfo->GeneralAlarm.s8RecState 	 = alarmInfo.GeneralAlarm.s8RecState;
			pReturnAlarmInfo->GeneralAlarm.u32Abilities  = alarmInfo.GeneralAlarm.u32Abilities;
			pReturnAlarmInfo->GeneralAlarm.u32ChannelBit = alarmInfo.GeneralAlarm.u32ChannelBit;
			pReturnAlarmInfo->GeneralAlarm.u32AbilitiesEx = alarmInfo.GeneralAlarm.u32AbilitiesEx;
			break;
		case OSC_ALARM_E: // 2016.10.28
        	pReturnAlarmInfo->AlarmType = INTF_IPC_OSC_ALARM_E;
			pReturnAlarmInfo->GeneralAlarm.s32Channel 			= alarmInfo.GeneralAlarm.s32Channel;
			pReturnAlarmInfo->GeneralAlarm.s32Status  			= alarmInfo.GeneralAlarm.s32Status;
			pReturnAlarmInfo->GeneralAlarm.s8RecState 			= alarmInfo.GeneralAlarm.s8RecState;
			pReturnAlarmInfo->GeneralAlarm.s8RecSchedule 		= alarmInfo.GeneralAlarm.s8RecSchedule;
			pReturnAlarmInfo->GeneralAlarm.u8MsgValidFlagIPCWeb = alarmInfo.GeneralAlarm.u8MsgValidFlagIPCWeb;
			pReturnAlarmInfo->GeneralAlarm.u32Abilities  		= alarmInfo.GeneralAlarm.u32Abilities;
			pReturnAlarmInfo->GeneralAlarm.u32ChannelBit = alarmInfo.GeneralAlarm.u32ChannelBit;
			pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_ON;
			break;
		case PEALINE_ALARM_E: // 2015.11.30/2016.10.28
        	pReturnAlarmInfo->AlarmType = INTF_IPC_PEALINE_ALARM_E;
			pReturnAlarmInfo->GeneralAlarm.s32Channel 			= alarmInfo.GeneralAlarm.s32Channel;
			pReturnAlarmInfo->GeneralAlarm.s32Status  			= alarmInfo.GeneralAlarm.s32Status;
			pReturnAlarmInfo->GeneralAlarm.s8RecState 			= alarmInfo.GeneralAlarm.s8RecState;
			pReturnAlarmInfo->GeneralAlarm.s8RecSchedule 		= alarmInfo.GeneralAlarm.s8RecSchedule;
			pReturnAlarmInfo->GeneralAlarm.u8MsgValidFlagIPCWeb = alarmInfo.GeneralAlarm.u8MsgValidFlagIPCWeb;
			pReturnAlarmInfo->GeneralAlarm.u32Abilities  		= alarmInfo.GeneralAlarm.u32Abilities;
			pReturnAlarmInfo->GeneralAlarm.u32ChannelBit = alarmInfo.GeneralAlarm.u32ChannelBit;
			pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_ON;
			break;
		case PEAAREA_ALARM_E: // 2015.11.30/2016.10.28
        	pReturnAlarmInfo->AlarmType = INTF_IPC_PEAAREA_ALARM_E;
			pReturnAlarmInfo->GeneralAlarm.s32Channel 			= alarmInfo.GeneralAlarm.s32Channel;
			pReturnAlarmInfo->GeneralAlarm.s32Status  			= alarmInfo.GeneralAlarm.s32Status;
			pReturnAlarmInfo->GeneralAlarm.s8RecState 			= alarmInfo.GeneralAlarm.s8RecState;
			pReturnAlarmInfo->GeneralAlarm.s8RecSchedule 		= alarmInfo.GeneralAlarm.s8RecSchedule;
			pReturnAlarmInfo->GeneralAlarm.u8MsgValidFlagIPCWeb = alarmInfo.GeneralAlarm.u8MsgValidFlagIPCWeb;
			pReturnAlarmInfo->GeneralAlarm.u32Abilities  		= alarmInfo.GeneralAlarm.u32Abilities;
			pReturnAlarmInfo->GeneralAlarm.u32ChannelBit = alarmInfo.GeneralAlarm.u32ChannelBit;
			pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_ON;
			break;
		case HD_ALARM_E: // 2016.03.09/2016.10.28
        	pReturnAlarmInfo->AlarmType = INTF_IPC_HD_ALARM_E;
			pReturnAlarmInfo->GeneralAlarm.s32Channel 			= alarmInfo.GeneralAlarm.s32Channel;
			pReturnAlarmInfo->GeneralAlarm.s32Status  			= alarmInfo.GeneralAlarm.s32Status;
			pReturnAlarmInfo->GeneralAlarm.s8RecState 			= alarmInfo.GeneralAlarm.s8RecState;
			pReturnAlarmInfo->GeneralAlarm.s8RecSchedule 		= alarmInfo.GeneralAlarm.s8RecSchedule;
			pReturnAlarmInfo->GeneralAlarm.u8MsgValidFlagIPCWeb = alarmInfo.GeneralAlarm.u8MsgValidFlagIPCWeb;
			pReturnAlarmInfo->GeneralAlarm.u32Abilities 		= alarmInfo.GeneralAlarm.u32Abilities;
			pReturnAlarmInfo->GeneralAlarm.u32ChannelBit = alarmInfo.GeneralAlarm.u32ChannelBit;
			pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_ON;
			break;
		case FD_ALARM_E:// 2016.03.09/2016.10.28
        	pReturnAlarmInfo->AlarmType = INTF_IPC_FD_ALARM_E;
			pReturnAlarmInfo->GeneralAlarm.s32Channel 			= alarmInfo.GeneralAlarm.s32Channel;
			pReturnAlarmInfo->GeneralAlarm.s32Status  			= alarmInfo.GeneralAlarm.s32Status;
			pReturnAlarmInfo->GeneralAlarm.s8RecState 			= alarmInfo.GeneralAlarm.s8RecState;
			pReturnAlarmInfo->GeneralAlarm.s8RecSchedule 		= alarmInfo.GeneralAlarm.s8RecSchedule;
			pReturnAlarmInfo->GeneralAlarm.u8MsgValidFlagIPCWeb = alarmInfo.GeneralAlarm.u8MsgValidFlagIPCWeb;
			pReturnAlarmInfo->GeneralAlarm.u32Abilities  		= alarmInfo.GeneralAlarm.u32Abilities;
			pReturnAlarmInfo->GeneralAlarm.u32ChannelBit = alarmInfo.GeneralAlarm.u32ChannelBit;
			pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_ON;
			break;
		case AD_ALARM_E:// 2016.03.09/2016.10.28
        	pReturnAlarmInfo->AlarmType = INTF_IPC_AD_ALARM_E;
			pReturnAlarmInfo->GeneralAlarm.s32Channel 			= alarmInfo.GeneralAlarm.s32Channel;
			pReturnAlarmInfo->GeneralAlarm.s32Status  			= alarmInfo.GeneralAlarm.s32Status;
			pReturnAlarmInfo->GeneralAlarm.s8RecState 			= alarmInfo.GeneralAlarm.s8RecState;
			pReturnAlarmInfo->GeneralAlarm.s8RecSchedule 		= alarmInfo.GeneralAlarm.s8RecSchedule;
			pReturnAlarmInfo->GeneralAlarm.u8MsgValidFlagIPCWeb = alarmInfo.GeneralAlarm.u8MsgValidFlagIPCWeb;
			pReturnAlarmInfo->GeneralAlarm.u32Abilities  		= alarmInfo.GeneralAlarm.u32Abilities;
			pReturnAlarmInfo->GeneralAlarm.u32ChannelBit = alarmInfo.GeneralAlarm.u32ChannelBit;
			pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_ON;
			break;
		case CC_ALARM_E:// 2016.03.09/2016.10.28
        	pReturnAlarmInfo->AlarmType = INTF_IPC_PCC_ALARM_E;
			pReturnAlarmInfo->GeneralAlarm.s32Channel 			= alarmInfo.GeneralAlarm.s32Channel;
			pReturnAlarmInfo->GeneralAlarm.s32Status  			= alarmInfo.GeneralAlarm.s32Status;
			pReturnAlarmInfo->GeneralAlarm.s8RecState 			= alarmInfo.GeneralAlarm.s8RecState;
			pReturnAlarmInfo->GeneralAlarm.s8RecSchedule 		= alarmInfo.GeneralAlarm.s8RecSchedule;
			pReturnAlarmInfo->GeneralAlarm.u8MsgValidFlagIPCWeb = alarmInfo.GeneralAlarm.u8MsgValidFlagIPCWeb;
			pReturnAlarmInfo->GeneralAlarm.u32Abilities  		= alarmInfo.GeneralAlarm.u32Abilities;
			pReturnAlarmInfo->GeneralAlarm.u32ChannelBit = alarmInfo.GeneralAlarm.u32ChannelBit;
			pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_ON;
			break;
		case CD_ALARM_E:
        	pReturnAlarmInfo->AlarmType = INTF_IPC_CD_ALARM_E;
			pReturnAlarmInfo->GeneralAlarm.s32Channel 			= alarmInfo.GeneralAlarm.s32Channel;
			pReturnAlarmInfo->GeneralAlarm.s32Status  			= alarmInfo.GeneralAlarm.s32Status;
			pReturnAlarmInfo->GeneralAlarm.s8RecState 			= alarmInfo.GeneralAlarm.s8RecState;
			pReturnAlarmInfo->GeneralAlarm.s8RecSchedule 		= alarmInfo.GeneralAlarm.s8RecSchedule;
			pReturnAlarmInfo->GeneralAlarm.u8MsgValidFlagIPCWeb = alarmInfo.GeneralAlarm.u8MsgValidFlagIPCWeb;
			pReturnAlarmInfo->GeneralAlarm.u32Abilities  		= alarmInfo.GeneralAlarm.u32Abilities;
			pReturnAlarmInfo->GeneralAlarm.u32ChannelBit = alarmInfo.GeneralAlarm.u32ChannelBit;
			pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_ON;
			break;
		case QD_ALARM_E:
        	pReturnAlarmInfo->AlarmType = INTF_IPC_QD_ALARM_E;
			pReturnAlarmInfo->GeneralAlarm.s32Channel 			= alarmInfo.GeneralAlarm.s32Channel;
			pReturnAlarmInfo->GeneralAlarm.s32Status  			= alarmInfo.GeneralAlarm.s32Status;
			pReturnAlarmInfo->GeneralAlarm.s8RecState 			= alarmInfo.GeneralAlarm.s8RecState;
			pReturnAlarmInfo->GeneralAlarm.s8RecSchedule 		= alarmInfo.GeneralAlarm.s8RecSchedule;
			pReturnAlarmInfo->GeneralAlarm.u8MsgValidFlagIPCWeb = alarmInfo.GeneralAlarm.u8MsgValidFlagIPCWeb;
			pReturnAlarmInfo->GeneralAlarm.u32Abilities  		= alarmInfo.GeneralAlarm.u32Abilities;
			pReturnAlarmInfo->GeneralAlarm.u32ChannelBit = alarmInfo.GeneralAlarm.u32ChannelBit;
			pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_ON;
			break;
		case LPD_ALARM_E:
        	pReturnAlarmInfo->AlarmType = INTF_IPC_LPD_ALARM_E;
			pReturnAlarmInfo->GeneralAlarm.s32Channel 			= alarmInfo.GeneralAlarm.s32Channel;
			pReturnAlarmInfo->GeneralAlarm.s32Status  			= alarmInfo.GeneralAlarm.s32Status;
			pReturnAlarmInfo->GeneralAlarm.s8RecState 			= alarmInfo.GeneralAlarm.s8RecState;
			pReturnAlarmInfo->GeneralAlarm.s8RecSchedule 		= alarmInfo.GeneralAlarm.s8RecSchedule;
			pReturnAlarmInfo->GeneralAlarm.u8MsgValidFlagIPCWeb = alarmInfo.GeneralAlarm.u8MsgValidFlagIPCWeb;
			pReturnAlarmInfo->GeneralAlarm.u32Abilities  		= alarmInfo.GeneralAlarm.u32Abilities;
			pReturnAlarmInfo->GeneralAlarm.u32ChannelBit = alarmInfo.GeneralAlarm.u32ChannelBit;
			pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_ON;
			break;
		case RSD_ALARM_E:
        	pReturnAlarmInfo->AlarmType = INTF_IPC_RSD_ALARM_E;
			pReturnAlarmInfo->GeneralAlarm.s32Channel 			= alarmInfo.GeneralAlarm.s32Channel;
			pReturnAlarmInfo->GeneralAlarm.s32Status  			= alarmInfo.GeneralAlarm.s32Status;
			pReturnAlarmInfo->GeneralAlarm.s8RecState 			= alarmInfo.GeneralAlarm.s8RecState;
			pReturnAlarmInfo->GeneralAlarm.s8RecSchedule 		= alarmInfo.GeneralAlarm.s8RecSchedule;
			pReturnAlarmInfo->GeneralAlarm.u8MsgValidFlagIPCWeb = alarmInfo.GeneralAlarm.u8MsgValidFlagIPCWeb;
			pReturnAlarmInfo->GeneralAlarm.u32Abilities  		= alarmInfo.GeneralAlarm.u32Abilities;
			pReturnAlarmInfo->GeneralAlarm.u32ChannelBit = alarmInfo.GeneralAlarm.u32ChannelBit;
			pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_ON;
			break;
		case INT_MANAGE_ALARM_E:// 2016.03.09/2016.10.28
        	pReturnAlarmInfo->AlarmType = INTF_IPC_MANAGE_ALARM_E;
			pReturnAlarmInfo->GeneralAlarm.s32Channel 			= alarmInfo.GeneralAlarm.s32Channel;
			pReturnAlarmInfo->GeneralAlarm.s32Status  			= alarmInfo.GeneralAlarm.s32Status;
			pReturnAlarmInfo->GeneralAlarm.s8RecState 			= alarmInfo.GeneralAlarm.s8RecState;
			pReturnAlarmInfo->GeneralAlarm.s8RecSchedule 		= alarmInfo.GeneralAlarm.s8RecSchedule;
			pReturnAlarmInfo->GeneralAlarm.u32AlarmType 		= alarmInfo.GeneralAlarm.u32SmartType;
			pReturnAlarmInfo->GeneralAlarm.u8MsgValidFlagIPCWeb = alarmInfo.GeneralAlarm.u8MsgValidFlagIPCWeb;
			pReturnAlarmInfo->GeneralAlarm.u32Abilities  	    = alarmInfo.GeneralAlarm.u32Abilities;
			pReturnAlarmInfo->GeneralAlarm.bBoxEnable           = alarmInfo.GeneralAlarm.bBoxEnable;
			pReturnAlarmInfo->GeneralAlarm.bBoxDisplay          = alarmInfo.GeneralAlarm.bBoxDisplay;
			rs_memset_s(pReturnAlarmInfo->GeneralAlarm.u32ChannelBit_EX, sizeof(pReturnAlarmInfo->GeneralAlarm.u32ChannelBit_EX), 0, sizeof(pReturnAlarmInfo->GeneralAlarm.u32ChannelBit_EX));
			pReturnAlarmInfo->GeneralAlarm.u32ChannelBit = alarmInfo.GeneralAlarm.u32ChannelBit;
			if(pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_LOREX)
			{
				if(pVVPush->intellect == 1)
				{
					pReturnAlarmInfo->GeneralAlarm.s8PushEnable = SWITCH_ON;
				}
				else
				{
					pReturnAlarmInfo->GeneralAlarm.s8PushEnable = SWITCH_OFF;
				}
			}
			else
			{
				pReturnAlarmInfo->GeneralAlarm.s8PushEnable = SWITCH_ON;
			}
			
			if(pIpcJParmManage().getFuncSwitch()->PushType == PUSH_TUTK_NEW)
			{
				if(pstPushMsgParam->smartAlarm == 1)
				{
					DEBUG("INT_MANAGE_ALARM_E PUSH SWITCH_ON");
					pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_ON;
				}
				else
				{
					DEBUG("INT_MANAGE_ALARM_E PUSH SWITCH_OFF");
					pReturnAlarmInfo->GeneralAlarm.s8PushEnable  = SWITCH_OFF;
				}
			}
			break;
		case FISHEYE_CONFIG_E: //2016.09.02
			pReturnAlarmInfo->AlarmType = INTF_FISHEYE_IPC_STATE_E;
			pReturnAlarmInfo->FishEyeIpcState.code_mode = alarmInfo.FishEyeAlarm.code_mode;
			pReturnAlarmInfo->FishEyeIpcState.curShowMode = alarmInfo.FishEyeAlarm.curShowMode;
			pReturnAlarmInfo->FishEyeIpcState.curStreamNum = alarmInfo.FishEyeAlarm.curStreamNum;
			break;
		case AUTOFOCUS_INFOR_E:
			pReturnAlarmInfo->AlarmType = INTF_PTZ_IPC_ALARM_E;
			pReturnAlarmInfo->AUTOFOCUSAlarm.autoFocusState = alarmInfo.AutoFocusAlarm.autoFocusState;
			pReturnAlarmInfo->AUTOFOCUSAlarm.curFocusValue	 = alarmInfo.AutoFocusAlarm.curFocusValue;
			pReturnAlarmInfo->AUTOFOCUSAlarm.curZoomValue	 = alarmInfo.AutoFocusAlarm.curZoomValue;
			pReturnAlarmInfo->AUTOFOCUSAlarm.focusStep		 = alarmInfo.AutoFocusAlarm.focusStep;
			pReturnAlarmInfo->AUTOFOCUSAlarm.zoomStep		 = alarmInfo.AutoFocusAlarm.zoomStep;
			pReturnAlarmInfo->AUTOFOCUSAlarm.StructSize		 = alarmInfo.AutoFocusAlarm.StructSize;
			pReturnAlarmInfo->AUTOFOCUSAlarm.ShiftRange		 = alarmInfo.AutoFocusAlarm.ShiftRange;
			break;
		case MOTION_PIR_ALARM_E:
			pReturnAlarmInfo->AlarmType 				 = INTF_PIR_ALARM_E;
			pReturnAlarmInfo->GeneralAlarm.s32Channel    = alarmInfo.GeneralAlarm.s32Channel;
			pReturnAlarmInfo->GeneralAlarm.s32Status     = alarmInfo.GeneralAlarm.s32Status;
			pReturnAlarmInfo->GeneralAlarm.s8RecState    = alarmInfo.GeneralAlarm.s8RecState;
			pReturnAlarmInfo->GeneralAlarm.s8RecSchedule = alarmInfo.GeneralAlarm.s8RecSchedule;
			pReturnAlarmInfo->GeneralAlarm.u32Abilities  = alarmInfo.GeneralAlarm.u32Abilities;
			pReturnAlarmInfo->GeneralAlarm.u32ChannelBit = alarmInfo.GeneralAlarm.u32ChannelBit;
			break;
		case DEVPARAM_CHANGE:
			pReturnAlarmInfo->AlarmType 				 	= INTF_DEVPARAM_CHANGE;
			pReturnAlarmInfo->Param_Change_Alarm.chn		= alarmInfo.DecParamChange.chn;
			pReturnAlarmInfo->Param_Change_Alarm.pageType	= alarmInfo.DecParamChange.pageType;
			pReturnAlarmInfo->Param_Change_Alarm.StructSize = alarmInfo.DecParamChange.StructSize;
			break;
		case MOTION_SEARCH_ALARM_E:
			pReturnAlarmInfo->AlarmType 				       = INTF_MOTION_SMART_E;
			pReturnAlarmInfo->Smart_Motion_Alarm.s32Channel    = alarmInfo.MotionSearchAlarm.s32Channel;
			pReturnAlarmInfo->Smart_Motion_Alarm.s32Status     = alarmInfo.MotionSearchAlarm.s32Status;
			pReturnAlarmInfo->Smart_Motion_Alarm.u32ChannelBit = alarmInfo.MotionSearchAlarm.u32ChannelBit;
			pReturnAlarmInfo->Smart_Motion_Alarm.ChnId		   = alarmInfo.MotionSearchAlarm.ChnId;
			rs_memcpy_s(pReturnAlarmInfo->Smart_Motion_Alarm.MDState,18*4,alarmInfo.MotionSearchAlarm.MDState,18*4);
			rs_memcpy_s(&pReturnAlarmInfo->Smart_Motion_Alarm.MDtime,sizeof(record_time_t),&alarmInfo.MotionSearchAlarm.MDtime,sizeof(record_time_t));
			break;
		case PREVIEW_CONFIG_E:
			pReturnAlarmInfo->AlarmType                        = INTF_PREVIEW_CHANGE;
			pReturnAlarmInfo->Preview_Change_Alarm.StructSize       = alarmInfo.PreviewAlarm.StructSize;
			pReturnAlarmInfo->Preview_Change_Alarm.chn              = alarmInfo.PreviewAlarm.chn;
			pReturnAlarmInfo->Preview_Change_Alarm.FloodLightMode   = alarmInfo.PreviewAlarm.FloodLightMode;
			pReturnAlarmInfo->Preview_Change_Alarm.FloodLightValue  = alarmInfo.PreviewAlarm.FloodLightValue;
			pReturnAlarmInfo->Preview_Change_Alarm.AudioAlarmSwitch = alarmInfo.PreviewAlarm.AudioAlarmSwitch;
			pReturnAlarmInfo->Preview_Change_Alarm.FlashLight       = alarmInfo.PreviewAlarm.FlashLight;
			pReturnAlarmInfo->Preview_Change_Alarm.LineOutVolume 	= alarmInfo.PreviewAlarm.LineOutVolume;
			pReturnAlarmInfo->Preview_Change_Alarm.FlashFrequency 	= alarmInfo.PreviewAlarm.FlashFrequency;
			pReturnAlarmInfo->Preview_Change_Alarm.isDualtalkWorking = alarmInfo.PreviewAlarm.isDualtalkWorking;
			pReturnAlarmInfo->Preview_Change_Alarm.RedBlueLightSwitch = alarmInfo.PreviewAlarm.EnforcerLightSwitch;
			
			break;
		case SOUND_DETECTION_E:
			pReturnAlarmInfo->AlarmType 				 = INTF_SOUND_ALARM_E;
			pReturnAlarmInfo->GeneralAlarm.s32Channel 	 = alarmInfo.GeneralAlarm.s32Channel;
			pReturnAlarmInfo->GeneralAlarm.s32Status  	 = alarmInfo.GeneralAlarm.s32Status;
			pReturnAlarmInfo->GeneralAlarm.s8RecState 	 = alarmInfo.GeneralAlarm.s8RecState;
			pReturnAlarmInfo->GeneralAlarm.s8RecSchedule = alarmInfo.GeneralAlarm.s8RecSchedule;
			pReturnAlarmInfo->GeneralAlarm.u32Abilities	 = alarmInfo.GeneralAlarm.u32Abilities;
			pReturnAlarmInfo->GeneralAlarm.u32ChannelBit = alarmInfo.GeneralAlarm.u32ChannelBit;
			break;
		case DEVPASSWD_CHANGING_E:
			pReturnAlarmInfo->AlarmType 				 = INTF_DEVPASSWD_CHANGING_E;
			pReturnAlarmInfo->GeneralAlarm.s32Channel 	 = alarmInfo.GeneralAlarm.s32Channel;
			pReturnAlarmInfo->GeneralAlarm.u32ChannelBit = alarmInfo.GeneralAlarm.u32ChannelBit;
			break;
		case CLIENT_AUTO_LOGOUT_TIME_CHANGE_E:
			pReturnAlarmInfo->AlarmType 				 = INTF_CLIENT_AUTO_LOGOUT_TIME_CHANGE_E;
			pReturnAlarmInfo->GeneralAlarm.s32Channel    = alarmInfo.GeneralAlarm.s32Channel;
			pReturnAlarmInfo->GeneralAlarm.ClientAutoLogoutTime = alarmInfo.GeneralAlarm.ClientLogoutTime;
			break;
		case USER_LOGIN_E:
        {
            pReturnAlarmInfo->AlarmType 				 = INTF_JSON_INFO_E;
            pReturnAlarmInfo->GeneralAlarm.s32Channel    = alarmInfo.GeneralAlarm.s32Channel;

            AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
            spcltmpDom->SetObject();
            hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();

            spcltmpDom->AddMember("mainType", "userInfoAlarm", cltmpAltor);
            spcltmpDom->AddMember("subType", "userLogin", cltmpAltor);

            hl::json::Value cltmpVal1(hl::json::kObjectType);
            cltmpVal1.AddMember("userLoginFlag", alarmInfo.GeneralAlarm.Userlogin, cltmpAltor);
            cltmpVal1.AddMember("userName", std::string(alarmInfo.GeneralAlarm.Username), cltmpAltor);

            hl::json::Value cltmpVal2(hl::json::kObjectType);
            DateTime_t dateTime = SysTimeManage::GetSysTime();
            cltmpVal2.AddMember("year",dateTime.year, cltmpAltor);
            cltmpVal2.AddMember("month", dateTime.month, cltmpAltor);
            cltmpVal2.AddMember("date", dateTime.day, cltmpAltor);
            cltmpVal2.AddMember("hour",dateTime.hour, cltmpAltor);
            cltmpVal2.AddMember("minute", dateTime.minute, cltmpAltor);
            cltmpVal2.AddMember("second", dateTime.second, cltmpAltor);
            cltmpVal1.AddMember("userLoginTime", cltmpVal2, cltmpAltor);

            spcltmpDom->AddMember("infoData", cltmpVal1, cltmpAltor);
            rapidjson::StringBuffer buffer;
            rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
            spcltmpDom->Accept(writer);
            void * p = malloc(buffer.GetSize()+1);
            rs_memset_s(p,buffer.GetSize()+1,0,buffer.GetSize()+1);
            rs_memcpy_s(p,buffer.GetSize()+1,buffer.GetString(),buffer.GetSize()+1);	
            boost::shared_ptr<void> psd(p,&free);
            pReturnAlarmInfo->JsonInfo_alarm.pjson = psd;	
            pReturnAlarmInfo->JsonInfo_alarm.len = buffer.GetSize();
        }
			break;
		case IO_OUTPUT_ALARM_E:
		{
            pReturnAlarmInfo->AlarmType 				 = INTF_JSON_INFO_E;
            pReturnAlarmInfo->GeneralAlarm.s32Channel    = alarmInfo.GeneralAlarm.s32Channel;

            AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
            spcltmpDom->SetObject();
            hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();

            spcltmpDom->AddMember("mainType", "IO_Event_Alarm", cltmpAltor);
            spcltmpDom->AddMember("subType", "IO_Output", cltmpAltor);

            hl::json::Value cltmpVal1(hl::json::kObjectType);
            cltmpVal1.AddMember("status", alarmInfo.GeneralAlarm.s32Status, cltmpAltor);
            cltmpVal1.AddMember("ability", alarmInfo.GeneralAlarm.u32Abilities, cltmpAltor);
            cltmpVal1.AddMember("channel_bit", alarmInfo.GeneralAlarm.u32ChannelBit, cltmpAltor);

            hl::json::Value cltmpVal2(hl::json::kObjectType);
            cltmpVal2.AddMember("year", alarmInfo.AlarmTime.year, cltmpAltor);
            cltmpVal2.AddMember("month", alarmInfo.AlarmTime.month, cltmpAltor);
            cltmpVal2.AddMember("date", alarmInfo.AlarmTime.day, cltmpAltor);
            cltmpVal2.AddMember("hour", alarmInfo.AlarmTime.hour, cltmpAltor);
            cltmpVal2.AddMember("minute", alarmInfo.AlarmTime.minute, cltmpAltor);
            cltmpVal2.AddMember("second", alarmInfo.AlarmTime.second, cltmpAltor);
            cltmpVal1.AddMember("time", cltmpVal2, cltmpAltor);

            spcltmpDom->AddMember("info", cltmpVal1, cltmpAltor);

            rapidjson::StringBuffer buffer;
            rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
            spcltmpDom->Accept(writer);

            void * p = malloc(buffer.GetSize()+1);
            rs_memset_s(p, buffer.GetSize()+1, 0, buffer.GetSize()+1);
            rs_memcpy_s(p, buffer.GetSize()+1, buffer.GetString(), buffer.GetSize()+1);	
            boost::shared_ptr<void> psd(p, &free);

            pReturnAlarmInfo->JsonInfo_alarm.pjson = psd;	
            pReturnAlarmInfo->JsonInfo_alarm.len = buffer.GetSize();
        }
		    break;
		case ADMINUSER_INFO_CHANGE_E:
		{
            pReturnAlarmInfo->AlarmType 				 = INTF_JSON_INFO_E;
            pReturnAlarmInfo->GeneralAlarm.s32Channel    = alarmInfo.GeneralAlarm.s32Channel;

            AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
            spcltmpDom->SetObject();
            hl::json::document::AllocatorType &cltmpAltor = spcltmpDom->GetAllocator();

            spcltmpDom->AddMember("mainType", "userInfoAlarm", cltmpAltor);
            spcltmpDom->AddMember("subType", "adminUserInfoChange", cltmpAltor);

            hl::json::Value cltmpVal1(hl::json::kObjectType);

            hl::json::Value cltmpVal2(hl::json::kObjectType);
            cltmpVal2.AddMember("year", alarmInfo.AlarmTime.year, cltmpAltor);
            cltmpVal2.AddMember("month", alarmInfo.AlarmTime.month, cltmpAltor);
            cltmpVal2.AddMember("date", alarmInfo.AlarmTime.day, cltmpAltor);
            cltmpVal2.AddMember("hour", alarmInfo.AlarmTime.hour, cltmpAltor);
            cltmpVal2.AddMember("minute", alarmInfo.AlarmTime.minute, cltmpAltor);
            cltmpVal2.AddMember("second", alarmInfo.AlarmTime.second, cltmpAltor);
            cltmpVal1.AddMember("time", cltmpVal2, cltmpAltor);

            spcltmpDom->AddMember("info", cltmpVal1, cltmpAltor);

            rapidjson::StringBuffer buffer;
            rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
            spcltmpDom->Accept(writer);

            void * p = malloc(buffer.GetSize()+1);
            rs_memset_s(p, buffer.GetSize()+1, 0, buffer.GetSize()+1);
            rs_memcpy_s(p, buffer.GetSize()+1, buffer.GetString(), buffer.GetSize()+1);	
            boost::shared_ptr<void> psd(p, &free);

            pReturnAlarmInfo->JsonInfo_alarm.pjson = psd;	
            pReturnAlarmInfo->JsonInfo_alarm.len = buffer.GetSize();
        }
			break;
		case ALARM_AUDIO_PLAY_E:
		{
			DEBUG("\033[1;36;41m====LINE:%d=FUN:%s===ALARM_AUDIO_PLAY_E=\033[0m\n", __LINE__,__func__);
			pReturnAlarmInfo->AlarmType 				 = INTF_JSON_INFO_E;
			AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
			spcltmpDom->SetObject();
			hl::json::document::AllocatorType &allocaType = spcltmpDom->GetAllocator();
			hl::json::Value v0(hl::json::kObjectType);

			//hl::json::document::AllocatorType &cltmpAltor1 = spcltmpDom->GetAllocator();	
			hl::json::Value cltmpVal3(hl::json::kArrayType);
			for (int i = 0; i < MAX_CHN_NUM; i++)
			{
				
				hl::json::Value cltmpVal1(hl::json::kObjectType);
				
				cltmpVal1.AddMember("channel", i, allocaType);	
				if(alarmInfo.GeneralAlarm.s32Status == 0)
				{
					cltmpVal1.AddMember("AlarmName","AlarmAudioEnd",allocaType); 
				}
				else if(alarmInfo.GeneralAlarm.s32Status == 1)
				{
					string musicName;				
					if(musicName == "Bien-Bebe" || musicName == "Little-Star")
					{
						cltmpVal1.AddMember("SubType","LullabyMusic",allocaType); 
					}
					else
					{
						cltmpVal1.AddMember("SubType", "WarningAlarm", allocaType); 

					}
					cltmpVal1.AddMember("AlarmName", musicName, allocaType); 
				}
				cltmpVal3.PushBack(cltmpVal1,allocaType);

			}			

			v0.AddMember("channelInfo", cltmpVal3, allocaType);	
			spcltmpDom->AddMember("data", v0, allocaType);			
									
			spcltmpDom->AddMember("msgType", "setAlarmAudio", allocaType);
			
			rapidjson::StringBuffer buffer;
			rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
			spcltmpDom->Accept(writer);
			void * p = malloc(buffer.GetSize()+1);
			rs_memset_s(p, buffer.GetSize()+1, 0, buffer.GetSize()+1);
			rs_memcpy_s(p, buffer.GetSize()+1, buffer.GetString(),buffer.GetSize()+1);	
			boost::shared_ptr<void> psd(p,&free);
			pReturnAlarmInfo->JsonInfo_alarm.pjson = psd;	
			char * pstr = (char *) psd.get();
			DEBUG("\033[1;36;41m==%s==LINE:%d=FUN:%s====\033[0m\n",pstr, __LINE__,__func__);
			
			pReturnAlarmInfo->JsonInfo_alarm.len = buffer.GetSize();
			DEBUG("\033[1;36;41m==pReturnAlarmInfo->JsonInfo_alarm.len:%d==LINE:%d=FUN:%s====\033[0m\n",pReturnAlarmInfo->JsonInfo_alarm.len, __LINE__,__func__);
		}
			break;
		case PRIVACY_MODE_E:
		{
		}		
			break;
		case PRESET_NAME_E:
		{
		}
			break;
		case TRACE_MODE_E:
		{
		}
			break;
		case HDDSTATUS_E:
		{
			//DEBUG("\033[1;36;41m====LINE:%d=FUN:%s===HDDSTATUS_E=\033[0m\n", __LINE__,__func__);
			pReturnAlarmInfo->AlarmType = INTF_JSON_INFO_E;
			AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
			spcltmpDom->SetObject();
			hl::json::document::AllocatorType &allocaType = spcltmpDom->GetAllocator();
			hl::json::Value v0(hl::json::kObjectType);
			hl::json::Value cltmpVal1(hl::json::kArrayType);
	
			RS_U64 TotalSize, FreeSpace, FreeTime, TotalTime;
			RS_S32 active;
			HDD_STATE_E enState;
			if(CHddManage::Instance() != NULL)
			{
				CHddManage::Instance()->GetHddStateInfo(0, &enState, &TotalSize, &TotalTime, &FreeSpace, &FreeTime, &active);
			}
			
			if(enState != HDDS_NONE)
			{
				hl::json::Value cltmpVal2(hl::json::kObjectType);
				cltmpVal2.AddMember("HDDNo", 0 + 1, allocaType);
				cltmpVal2.AddMember("Status", enState, allocaType);
				cltmpVal1.PushBack(cltmpVal2, allocaType);							
			}
			v0.AddMember("HDDInfo", cltmpVal1, allocaType);
									
			spcltmpDom->AddMember("data", v0, allocaType);
			spcltmpDom->AddMember("msgType", "HDDStatus", allocaType);
			rapidjson::StringBuffer buffer;
			rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
			spcltmpDom->Accept(writer);
			void * p = malloc(buffer.GetSize()+1);
			rs_memset_s(p, buffer.GetSize()+1, 0, buffer.GetSize()+1);
			rs_memcpy_s(p, buffer.GetSize()+1, buffer.GetString(),buffer.GetSize()+1);	
			boost::shared_ptr<void> psd(p,&free);
			pReturnAlarmInfo->JsonInfo_alarm.pjson = psd;	
//			char * pstr = (char *) psd.get();
			//DEBUG("\033[1;36;41m==%s==LINE:%d=FUN:%s====\033[0m\n",pstr, __LINE__,__func__);
			pReturnAlarmInfo->JsonInfo_alarm.len = buffer.GetSize();
			//DEBUG("\033[1;36;41m==pReturnAlarmInfo->JsonInfo_alarm.len:%d==LINE:%d=FUN:%s====\033[0m\n",pReturnAlarmInfo->JsonInfo_alarm.len, __LINE__,__func__);
		}
			break;
		case HANW_HTTPVER_E:
		{
#if 0
defined(_SUPPORT_HTTPUPGRADE_)

			DEBUG("\033[1;36;41m====LINE:%d=FUN:%s===HANW_HTTPVER_E=\033[0m\n", __LINE__,__func__);
			pReturnAlarmInfo->AlarmType = INTF_JSON_INFO_E;
			AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
			spcltmpDom->SetObject();
			hl::json::document::AllocatorType &allocaType = spcltmpDom->GetAllocator();
			hl::json::Value v0(hl::json::kObjectType);

			std::string OldVersion;	
			std::string OldVersionEX;
			std::string NewVersion;	
			std::string NewVersionEX;			

			if(strlen(OldAPPVersion) == 0 || strlen(OldAPPVersionEX) == 0)
			{
				RS_S8 *str = NULL;
				RS_S8 curSoftVersion[512] = {0};
			    GetDeviceSoftVersion(curSoftVersion);
				rs_memcpy_s(OldAPPVersionEX,curSoftVersion,strlen(curSoftVersion))	;
				if(strstr(curSoftVersion,"-") != NULL)
				{
					str = strchr(curSoftVersion,'-');
				}
				else if(strstr(curSoftVersion,"_") != NULL)
				{
					str = strchr(curSoftVersion,'_');
				}
				rs_memcpy_s(OldAPPVersion,str + 1,strlen(str + 1))	;
			}
				
			OldVersion = OldAPPVersion;
			OldVersionEX = OldAPPVersionEX;
			NewVersion = NewAPPVersion;
			NewVersionEX = NewAPPVersionEX;

			v0.AddMember("OldVersion", OldVersion, allocaType);
			v0.AddMember("OldVersionEX", OldVersionEX, allocaType);
			v0.AddMember("NewVersion", NewVersion, allocaType);
			v0.AddMember("NewVersionEX", NewVersionEX, allocaType);

			spcltmpDom->AddMember("data", v0, allocaType);
			spcltmpDom->AddMember("msgType", "HttpFirmwareVesion", allocaType);
			
			//m_pMainThread->m_pHttpAutoUpgrade->CheckHttpVersion(0);

			rapidjson::StringBuffer buffer;
			rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
			spcltmpDom->Accept(writer);
			void * p = malloc(buffer.GetSize()+1);
			rs_memset_s(p, buffer.GetSize()+1, 0, buffer.GetSize()+1);
			rs_memcpy_s(p,buffer.GetString(),buffer.GetSize()+1);	
			boost::shared_ptr<void> psd(p,&free);
			pReturnAlarmInfo->JsonInfo_alarm.pjson = psd;	
			char * pstr = (char *) psd.get();
			DEBUG("\033[1;36;41m==%s==LINE:%d=FUN:%s====\033[0m\n",pstr, __LINE__,__func__);
			pReturnAlarmInfo->JsonInfo_alarm.len = buffer.GetSize();
			DEBUG("\033[1;36;41m==pReturnAlarmInfo->JsonInfo_alarm.len:%d==LINE:%d=FUN:%s====\033[0m\n",pReturnAlarmInfo->JsonInfo_alarm.len, __LINE__,__func__);
#endif
		}	
			break;
		case HANW_HTTPUPGRADE_E:
		{
			pReturnAlarmInfo->AlarmType 				 = INTF_UPGRADE_ALARM_E;
			pReturnAlarmInfo->FtpUpgradeAlarm.UpgradeProcess = alarmInfo.HttpUpgradeAlarm.UpgradeProcess;
			pReturnAlarmInfo->FtpUpgradeAlarm.UpgradeStatus = alarmInfo.HttpUpgradeAlarm.UpgradeStatus;
		}
			break;
		case DEVNAME_CHANGE_E:
		{
			//const IpcSysJsonPara::KeyParam_t* pstKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);	
			const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
			GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
			pReturnAlarmInfo->AlarmType = INTF_DEVNAME_CHANGE;
			rs_strcpy_s(pReturnAlarmInfo->Name_Change_Alarm.Name, sizeof(pReturnAlarmInfo->Name_Change_Alarm.Name), pstKeyParam->DeviceName);
		}	
			break;
		case HANW_CUS_AUDIOINFO_E:
		{
			pReturnAlarmInfo->AlarmType = INTF_JSON_INFO_E;
			AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
			spcltmpDom->SetObject();
			hl::json::document::AllocatorType &allocaType = spcltmpDom->GetAllocator();
			hl::json::Value v0(hl::json::kObjectType);

			//const IpcSysJsonPara::CustomRecordParm_t *pCustomRecordParm = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CustomRecordParm_t>(IpcSysJsonPara::TYPE_CUSTOM_RECORD);
			const IpcSysJsonPara::CustomRecordParm_t* pCustomRecordParm = NULL;
			GetStructPtrM(pCustomRecordParm, IpcSysJsonPara::CustomRecordParm_t, IpcSysJsonPara::TYPE_CUSTOM_RECORD);
			int num = 0;
			int confignum = 0;

			
			struct tmpStruct
			{
				int id;
				int attribute;
				int buse;
				string name;
			
				bool operator <(const tmpStruct& s)
				{
					return id < s.id;//up
				}
			};
			
			std::list<tmpStruct> strlist;
			for(int j = 0; j < MAX_AUDIOLIST_NUM; j++)
			{
				tmpStruct str1;
				if(pCustomRecordParm->AudioListIndex[j] != 0)
				{
					num++;
					str1.id = pCustomRecordParm->AudioListIndex[j];
					str1.name = pCustomRecordParm->AudioName[j];
					str1.attribute = pCustomRecordParm->AudioListIndex[j] > pCustomRecordParm->MaxSolidAudioNum ? 1:0;

					if(str1.attribute == 1)
					{
						confignum++;
					}
					str1.buse = pCustomRecordParm->Playlist[j] == 0 ? 0:1;
					strlist.push_back(str1);
				}
			}
			strlist.sort();
			hl::json::Value cltmpVal1(hl::json::kArrayType);
			for(std::list<tmpStruct>::iterator it = strlist.begin(); it != strlist.end(); ++it)
			{	
					hl::json::Value cltmpVal2(hl::json::kObjectType);
					cltmpVal2.AddMember("id", (*it).id, allocaType);
					cltmpVal2.AddMember("name", (*it).name, allocaType);
					cltmpVal2.AddMember("attribute", (*it).attribute, allocaType);
					cltmpVal2.AddMember("buse", (*it).buse, allocaType);
					cltmpVal1.PushBack(cltmpVal2, allocaType);	
			}											
			v0.AddMember("ListInfo", cltmpVal1, allocaType);
			v0.AddMember("isListfull", confignum < pCustomRecordParm->MaxConfigAudioNum ? 0:1, allocaType);		
			v0.AddMember("isPlayAudio", 0, allocaType);
			spcltmpDom->AddMember("data", v0, allocaType);
			spcltmpDom->AddMember("msgType", "getAudioList", allocaType);
		
			rapidjson::StringBuffer buffer;
			rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
			spcltmpDom->Accept(writer);
			void * p = malloc(buffer.GetSize()+1);
			rs_memset_s(p, buffer.GetSize()+1, 0, buffer.GetSize()+1);
			rs_memcpy_s(p, buffer.GetSize()+1, buffer.GetString(),buffer.GetSize()+1);	
			boost::shared_ptr<void> psd(p,&free);
			pReturnAlarmInfo->JsonInfo_alarm.pjson = psd;
			pReturnAlarmInfo->JsonInfo_alarm.len = buffer.GetSize();
		}
		    break;
		case IO_ALARM_STATE_CHANGE_E:
		{
			
			pReturnAlarmInfo->AlarmType = INTF_JSON_INFO_E;
			AiTools::SDocument spcltmpDom(boost::make_shared<AiTools::Document>());
			spcltmpDom->SetObject();
			hl::json::document::AllocatorType &allocaType = spcltmpDom->GetAllocator();
			hl::json::Value v0(hl::json::kArrayType);
			hl::json::Value v1(hl::json::kObjectType);
			//const IpcSysJsonPara::IOParam_t* pstIoAlarm = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::IOParam_t>(IpcSysJsonPara::TYPE_ALARM_IO);
			const IpcSysJsonPara::IOParam_t* pstIoAlarm = NULL;
			GetStructPtrM(pstIoAlarm, IpcSysJsonPara::IOParam_t, IpcSysJsonPara::TYPE_ALARM_IO);			

			v1.AddMember("chn", 0, allocaType); 
			v1.AddMember("ReportIoAlarmState", pstIoAlarm->IoAlarmSet, allocaType); //lpw

			v0.PushBack(v1, allocaType);

			spcltmpDom->AddMember("mainType", "RemoteCtl", allocaType);
			spcltmpDom->AddMember("subType", "IoAlarmStateChg", allocaType);
			spcltmpDom->AddMember("infoData", v0, allocaType);

			rapidjson::StringBuffer buffer;
			rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
			spcltmpDom->Accept(writer);
			void * p = malloc(buffer.GetSize()+1);
			rs_memset_s(p, buffer.GetSize()+1, 0, buffer.GetSize()+1);
			rs_memcpy_s(p, buffer.GetSize()+1, buffer.GetString(),buffer.GetSize()+1);	
			boost::shared_ptr<void> psd(p,&free);
			pReturnAlarmInfo->JsonInfo_alarm.pjson = psd;
			pReturnAlarmInfo->JsonInfo_alarm.len = buffer.GetSize();
		}
			break;
		default:
			break;
	}

	return 0;
}
#endif

#if 0
RS_S32 RsPrivate::RequestDevStatus(INTF_REQSUBMSG_E ReqSubMsgType ,DevAllStatusRpt *ReqDevStatusInfo)
{
	DEBUG("OK");
	DevAllStatusRpt *pReqDevStatusInfo = (DevAllStatusRpt *) ReqDevStatusInfo;
	rs_memset_s( pReqDevStatusInfo, sizeof( DevAllStatusRpt), 0, sizeof( DevAllStatusRpt));
	pReqDevStatusInfo->FtpNewVersFlag = 0;

	RS_U8 RecordState[BITS_TO_BYTES(MAX_CHN_NUM)] = {0};

	//RS_BOOL bNeedShowR = RS_TRUE;
	RS_BOOL bNeedShowGM = RS_TRUE;
	RS_BOOL bNeedShowGI = RS_TRUE;

	  // 2016.05.12
	RS_BOOL bNeedShowGS = RS_TRUE;

	//const IpcSysJsonPara::MotionParam_t* pMotionParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MotionParam_t>(IpcSysJsonPara::TYPE_ALARM_MOTION);
	const IpcSysJsonPara::MotionParam_t* pMotionParam = NULL;
	GetStructPtrM(pMotionParam, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);
	//const IpcSysJsonPara::IOParam_t* pIOParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::IOParam_t>(IpcSysJsonPara::TYPE_ALARM_IO);
	const IpcSysJsonPara::IOParam_t* pIOParam = NULL;
	GetStructPtrM(pIOParam, IpcSysJsonPara::IOParam_t, IpcSysJsonPara::TYPE_ALARM_IO);
	//const IpcSysJsonPara::ODParam_t* pOdParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::ODParam_t>(IpcSysJsonPara::TYPE_ALARM_OD);
	const IpcSysJsonPara::ODParam_t* pOdParam = NULL;
	GetStructPtrM(pOdParam, IpcSysJsonPara::ODParam_t, IpcSysJsonPara::TYPE_ALARM_OD);
	const IpcSysJsonPara::FuncSwitch_t* pstFuncSwitch = pIpcJParmManage().getFuncSwitch();

#ifdef _SUPPORT_INT_V3_
	if(!(pstFuncSwitch->DoubleEyeEnable) && \
		!(pstFuncSwitch->FishEyeEnable) && !(pstFuncSwitch->FishEyeResolutionEnable))
	{
		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
		{
			SET_BIT_UNINT(&pReqDevStatusInfo->PageIntelligent, IPCBIT0_E);
		}
		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
		{
			SET_BIT_UNINT(&pReqDevStatusInfo->PageIntelligent, IPCBIT1_E);
		}
		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
		{
			SET_BIT_UNINT(&pReqDevStatusInfo->PageIntelligent, IPCBIT2_E);
		}
		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
		{
			SET_BIT_UNINT(&pReqDevStatusInfo->PageIntelligent, IPCBIT5_E);
		}

		#if defined(__PLATFORM_MTK_SSC339G__) || \
			defined(_SDK_NT98528_) || defined(_SDK_NT98529_) || defined(_SDK_NT98525_)
		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
		{
			SET_BIT_UNINT(&pReqDevStatusInfo->PageIntelligent, IPCBIT7_E);
		}
		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
		{
			SET_BIT_UNINT(&pReqDevStatusInfo->PageIntelligent, IPCBIT8_E);
		}
		#endif
	}
#endif

	for(RS_S32 chn = 0; chn < MAX_CHN_NUM; chn++)
	{
		if(pstFuncSwitch->RecToFileEnable && NULL != CRecordManage::Instance())
		{
			CRecordManage::Instance()->GetCurRecordStateAndType(RecordState, NULL);

			//const IpcSysJsonPara::RecGeneralParam_t* pRecGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RecGeneralParam_t>(IpcSysJsonPara::TYPE_RECORD_GENERAL);
			const IpcSysJsonPara::RecGeneralParam_t* pRecGenParam = NULL;
			GetStructPtrM(pRecGenParam, IpcSysJsonPara::RecGeneralParam_t, IpcSysJsonPara::TYPE_RECORD_GENERAL);

			if(pRecGenParam[chn].ChnSwitch == SWITCH_ON)
			{
				SET_BIT_UNINT(&pReqDevStatusInfo->RecordEnable, chn);
				if(CHK_BIT(RecordState, chn))
				{
					SET_BIT_UNINT(&pReqDevStatusInfo->RecordStatus, chn);
					pReqDevStatusInfo->RecordAllStatus[chn] = 1;
				}
			}
		}

		pReqDevStatusInfo->IOEnable = pIOParam[chn].IoAlarmSet;
		if(AlarmManage::Instance()->CheckInAlarm(ALARM_IO) && bNeedShowGI == RS_TRUE)
		{
			SET_BIT_UNINT(&pReqDevStatusInfo->IOStatus, chn);
		}

		pReqDevStatusInfo->MotionEnable = pMotionParam[chn].MotionSwitch;
		if(AlarmManage::Instance()->CheckInAlarm(ALARM_IO) && bNeedShowGM == RS_TRUE)
		{
			SET_BIT_UNINT(&pReqDevStatusInfo->MotionStatus, chn);
		}

		pReqDevStatusInfo->CameraCoverSwitch = pOdParam[chn].ODSwitch;
		if(AlarmManage::Instance()->CheckInAlarm(ALARM_OD, chn))
		{
			SET_BIT_UNINT(&pReqDevStatusInfo->CameraCoverState, chn);
		}

		  // 2016.05.12
		if(AlarmManage::Instance()->CheckInAlarm(ALARM_PEAAREA, chn) && bNeedShowGS == RS_TRUE)
		{
			//SET_BIT_UNINT(&pReqDevStatusInfo->IntelligentStatus, INT_STAT_PID);
			pReqDevStatusInfo->IntelligentStatus = 1;
		}
		if(AlarmManage::Instance()->CheckInAlarm(ALARM_PEALINE, chn) && bNeedShowGS == RS_TRUE)
		{
			//SET_BIT_UNINT(&pReqDevStatusInfo->IntelligentStatus, INT_STAT_LCD);
			pReqDevStatusInfo->IntelligentStatus = 1;
		}
		if(AlarmManage::Instance()->CheckInAlarm(ALARM_OSC, chn) && bNeedShowGS == RS_TRUE)
		{
			//SET_BIT_UNINT(&pReqDevStatusInfo->IntelligentStatus, INT_STAT_OSC);
			pReqDevStatusInfo->IntelligentStatus = 1;
		}
		if(AlarmManage::Instance()->CheckInAlarm(ALARM_PD, chn) && bNeedShowGS == RS_TRUE)
		{
			//SET_BIT_UNINT(&pReqDevStatusInfo->IntelligentStatus, INT_STAT_PD);
			pReqDevStatusInfo->IntelligentStatus = 1;
		}
		if(AlarmManage::Instance()->CheckInAlarm(ALARM_FD, chn) && bNeedShowGS == RS_TRUE)
		{
			//SET_BIT_UNINT(&pReqDevStatusInfo->IntelligentStatus, INT_STAT_FD);
			pReqDevStatusInfo->IntelligentStatus = 1;
		}
		if(AlarmManage::Instance()->CheckInAlarm(ALARM_CC, chn) && bNeedShowGS == RS_TRUE)
		{
			//SET_BIT_UNINT(&pReqDevStatusInfo->IntelligentStatus, INT_STAT_CC);
			pReqDevStatusInfo->IntelligentStatus = 1;
		}
		if(AlarmManage::Instance()->CheckInAlarm(ALARM_CD, chn) && bNeedShowGS == RS_TRUE)
		{
			pReqDevStatusInfo->IntelligentStatus = 1;
		}
		if(AlarmManage::Instance()->CheckInAlarm(ALARM_QD, chn) && bNeedShowGS == RS_TRUE)
		{
			pReqDevStatusInfo->IntelligentStatus = 1;
		}
		if(AlarmManage::Instance()->CheckInAlarm(ALARM_LPD, chn) && bNeedShowGS == RS_TRUE)
		{
			pReqDevStatusInfo->IntelligentStatus = 1;
		}

		if(pReqDevStatusInfo->IntelligentStatus == 1)
		{
			pReqDevStatusInfo->RecordAllStatus[chn] = 0;
		}
	}

	if(pstFuncSwitch->RecToFileEnable)
	{
		//const IpcSysJsonPara::StorageDevParam_t* pstStorage = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::StorageDevParam_t>(IpcSysJsonPara::TYPE_STORAGE_DEVICE);
		const IpcSysJsonPara::StorageDevParam_t* pstStorage = NULL;
		GetStructPtrM(pstStorage, IpcSysJsonPara::StorageDevParam_t, IpcSysJsonPara::TYPE_STORAGE_DEVICE);
		HDD_STATE_E enHddState[MAX_REC_HDD_NUM];
		RS_U8 u8HddVildNum = 0;

        CHddManage::Instance()->UpdateHddStatus();
        CHddManage::Instance()->GetHddState(enHddState);
        
        for(RS_S32 s32HddID = 0; s32HddID < CHddManage::Instance()->GetMaxHddNum(); s32HddID++)
        {
            if((enHddState[s32HddID] == HDDS_OK || (enHddState[s32HddID] == HDDS_FULL && pstStorage->OverWriteSwitch)) && \
                CHddManage::Instance()->GetValidHddNum() > 0)
            {
                u8HddVildNum++;
            }
        }
        
        if(u8HddVildNum > 0)
        {
            pReqDevStatusInfo->HddStatus[0] = RSNET_HDDSTATUS_OK;
        }
        else
        {
            pReqDevStatusInfo->HddStatus[0] = RSNET_HDDSTATUS_FERROR;
        }
	}
	else
	{
        pReqDevStatusInfo->HddStatus[0] = RSNET_HDDSTATUS_OK;
	}

	return sizeof(DevAllStatusRpt);
}
#endif
RS_S32 RsPrivate::SnapIntoBuffer(S32 s32Chn, S8 *ps8FileName, S8 **ps8Buffer, LONG *plFileSize, S8 picResolution)
{
	DEBUG("OK");

    Resolution_E eSnapRes = MediaManage::MediaSnapResolutuonConfig(s32Chn);
    Size_t stSize = GetImageSize(eSnapRes);

    SnapManager::Image img;
    if (!SnapManager::GetImage(img, s32Chn, stSize.w, stSize.h))
    {
        CDEBUG(DBG_COLOR_RED, "get ch%d image failed, retry one time...", s32Chn + 1);
    }

	*ps8Buffer = img.Data.data();
	*plFileSize = img.Data.size();

	return 0;
}

RS_S32 RsPrivate::DestroySnap(S8 *ps8FileName, S8 *ps8Buffer)
{
	DEBUG("OK");
	return 0;
}

RS_S32 RsPrivate::CheckDeviceType(RS_S8* pDeviceType)
{
	DEBUG("OK");
	return 0;
}

RS_S32 RsPrivate::IsNewVersion(UPVersion_E upVersion, RS_S8* NewVersion)
{
	DEBUG("OK");
	return 0;
}

#if 0
RS_S32 RsPrivate::RemoteUpgradeHandle(RS_UpgradeFileHeader_t* pUpgradeHeader,RS_S8* pDataBuffer,RS_ULONG* pUpgradeBitmap, RS_ULONG upgradeFileSize,pUpgradeWriteFlashFunc UpgradeFunc ,RS_VOID *UGWriteFlashParam)
{
	DEBUG("OK");
	return 0;
}
#endif

RS_U32 RsPrivate::GetUpgradeMagic()
{
	DEBUG("OK");
	return 0;
}

RS_S32 RsPrivate::GetGenType(RS_S8 *ps8GenType)
{
	DEBUG("OK");
 	return 0;
}

RS_BOOL RsPrivate::IsValidUpgradePacket(RS_S8 *pPacketName)
{
	DEBUG("OK");
	return RS_TRUE;
}

RS_S32 RsPrivate::GetPacketUpgradeBitMap(RS_S8 *pPacketName, RS_ULONG*pUpgradeBitmap)
{
	DEBUG("OK");
 	return 0;
}

RS_S32 RsPrivate::PlatformUpgradeHandle(RS_S8 *ps8FileBuffer, RS_U32 u32FileSize, RS_ULONG UpgradeBitmap)
{
	DEBUG("OK");
	return 0;
}

RS_S32 RsPrivate::CheckFileHead(RS_UpgradeFileHeader_t* pUpgradeHeader, RS_U32 FileHeadSize)
{
	DEBUG("OK");
	return 0;
}

#ifdef _SUPPORT_FTPUPGRADE_   //HW
/* auto upgrade param adapter */
RS_S32 RsPrivate::FtpAutoUpgradeParamAdapter(RS_VOID* pSoleFtpupgradeSet,BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pSoleFtpupgradeSet)
	{
		return -1;
	}
	RSNet_FtpAutoUpgrade_t *pSoleftpupgrade = (RSNet_FtpAutoUpgrade_t*)pSoleFtpupgradeSet;
	RS_U32 structSize = sizeof(RSNet_FtpAutoUpgrade_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::FtpUpgradeParam_t* pFtpUpgarde = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::FtpUpgradeParam_t>(IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE);
		const IpcSysJsonPara::FtpUpgradeParam_t* pFtpUpgarde = NULL;
		GetStructPtrM(pFtpUpgarde, IpcSysJsonPara::FtpUpgradeParam_t, IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE);
		pSoleftpupgrade->AutoUpgradeEnable = pFtpUpgarde->FtpUpgradeSwitch;
		pSoleftpupgrade->AutoUpgradePrompt = pFtpUpgarde->FtpUpgradeTips;
		pSoleftpupgrade->StructSize = structSize;
	}
	else
	{
		IpcSysJsonPara::FtpUpgradeParam_t ftpUpgradeParam;
		if(size < structSize)
		{
			RSNet_FtpAutoUpgrade_t tmpFtpUpgrade;
			FtpAutoUpgradeParamAdapter(&tmpFtpUpgrade, ParamToNet, 0);
			rs_memcpy_s((RS_S8*)pSoleftpupgrade+size, structSize-size, (RS_S8*)&tmpFtpUpgrade+size, structSize-size);
		}
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE, ftpUpgradeParam);
		ftpUpgradeParam.FtpUpgradeSwitch = pSoleftpupgrade->AutoUpgradeEnable;
		ftpUpgradeParam.FtpUpgradeTips = pSoleftpupgrade->AutoUpgradePrompt;
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE, ftpUpgradeParam, true);
	}

	return 0;
}

RS_S32 RsPrivate::StartFtpUpgrade()
{
	DEBUG("OK");
	Upgrade::Instance()->StartOnlineUpgrade();
	return 0;
}

#if 0
 
RS_S32 RsPrivate::RequestHttpRemote(INTF_REQHTTPREMOTE_S *httpRemoteParam)
{
	DEBUG("OK");
	rs_memset_s(httpRemoteParam, sizeof(INTF_REQHTTPREMOTE_S), 0, sizeof(INTF_REQHTTPREMOTE_S)); 
	bool bret = false;
	int NewGrade = 1;
	dlupgrade::ChkVerResult chkRes;
	std::string curVer, newVer, packName;
	std::map<std::string, std::string> mapLangTips;
	bret = Upgrade::Instance()->OnlineCheckFirewareVersion(chkRes, curVer, newVer, packName, NewGrade, mapLangTips);
	if(bret)
	{
		curVer = dlupgrade::SubStrVersionDate(curVer, "_", 6);
		newVer = dlupgrade::SubStrVersionDate(newVer, "_", 6);
		rs_memcpy_s(httpRemoteParam->OldVersion, sizeof(httpRemoteParam->OldVersion), curVer.c_str(), curVer.length());
		rs_memcpy_s(httpRemoteParam->NewVersion, sizeof(httpRemoteParam->NewVersion), newVer.c_str(), newVer.length());
		rs_memcpy_s(httpRemoteParam->message, sizeof(httpRemoteParam->message), "New firmware version available,<br /> do you want to update?", sizeof("New firmware version available,<br /> do you want to update?")); 
	}
	else
	{
		curVer = dlupgrade::SubStrVersionDate(pIpcJParmManage().getFuncSwitch()->AppVersion, "_", 6);
		rs_memcpy_s(httpRemoteParam->OldVersion, sizeof(httpRemoteParam->OldVersion), curVer.c_str(), sizeof(httpRemoteParam->OldVersion));
		rs_memcpy_s(httpRemoteParam->NewVersion, sizeof(httpRemoteParam->NewVersion), curVer.c_str(),sizeof(httpRemoteParam->NewVersion));
		rs_memcpy_s(httpRemoteParam->message, sizeof(httpRemoteParam->message), "The latest version is currently installed", sizeof("The latest version is currently installed"));
	}
	return sizeof(httpRemoteParam);
}

RS_S32 RsPrivate::StartHttpUpgrade()
{
	DEBUG("OK");
#ifdef _SUPPORT_HANWHA_HTTPUPGRADE_
	m_pMainThread->m_pHANWHA_AUTOUPGRADE->StartMiniHttpUpgrade();
#endif
	return 0;
}

RS_S32 RsPrivate::GetDeviceSoftVersion(RS_S8* SoftVersion)
{
	DEBUG("OK");

	const IpcSysJsonPara::FuncSwitch_t* pstFuncSwitch = pIpcJParmManage().getFuncSwitch();
	rs_memcpy_s(SoftVersion, sizeof(pstFuncSwitch->AppVersion), pstFuncSwitch->AppVersion, sizeof(pstFuncSwitch->AppVersion));
	DEBUG("AppVersion<%s>, IEVersion<%s>, UpgradePrefix<%s>", \
				pstFuncSwitch->AppVersion, pstFuncSwitch->IEVersion, pstFuncSwitch->UpgradePrefix);
	return 0;
}

RS_S32 RsPrivate::DevNewModeUpgradeHandle(RS_S8 *ps8FileBuffer, RS_U32 u32FileSize, RS_ULONG UpgradeBitmap)
{
	DEBUG("OK");
	if(ps8FileBuffer == NULL || UpgradeBitmap == 0 || u32FileSize == 0)
	{
		DEBUG("Invalid arguments ...");
		return -1;
	}
	Upgrade::Instance()->RemoteUpgrade(ps8FileBuffer, UpgradeBitmap, u32FileSize);
	return 0;
}

RS_S32 RsPrivate::ComparePacketVersion(RS_S8 *pPacketOld, RS_S8 *pPacketNew)
{
	DEBUG("OK");
	RS_S8 AppOld[7] = {0};
	RS_S8 AppNew[7] = {0};
	RS_S8 *pPacketName;

	RS_S8 *ChipFlag = (RS_S8 *)"V1";

	if(strstr(pPacketOld,"-") != NULL)
	{
		if((strstr(pPacketOld, ChipFlag) == NULL) && (strstr(pPacketNew, ChipFlag) != NULL))
		{
			return 1;
		}
		else if((strstr(pPacketOld, ChipFlag) == NULL) && (strstr(pPacketNew, ChipFlag) == NULL))
		{
			return 0;
		}
		else if((strstr(pPacketOld, ChipFlag) != NULL) && (strstr(pPacketNew, ChipFlag) == NULL))
		{
			return 0;
		}
		else
		{
			rs_memcpy_s(AppOld, strchr(pPacketOld, '-') + 1, sizeof(AppOld) - 1 );
		}

	}
	else
	{
		if(strstr(pPacketNew, ChipFlag) == NULL)
		{
			return 0;
		}
		else
		{
			rs_memcpy_s(AppOld, strchr(pPacketOld, '_') + 1, sizeof(AppOld) - 1 );
		}
	}
	if(strstr(pPacketNew,"-") != NULL)
	{
		rs_memcpy_s(AppNew, strchr(pPacketNew, '-') + 1, sizeof(AppNew) - 1 );
	}
	if(strstr(pPacketNew,"_") != NULL)
	{

		pPacketName = strrchr(pPacketNew,'_')-6;
		rs_memcpy_s(AppNew, pPacketName, sizeof(AppNew) - 1 );
	}
	else
	{
		return 0;
	}

	DEBUG("Old<%s>, New<%s>", AppOld, AppNew);

	if(memcmp(AppNew, AppOld, sizeof(AppNew) - 1) > 0)
	{
		rs_memcpy_s(OldAPPVersion, AppOld, sizeof(AppOld));
		rs_memcpy_s(NewAPPVersion, AppNew, sizeof(AppOld));
		IsFtpUpgradeToNew = 1;
		return 1;
	}
	IsFtpUpgradeToNew = 0;
	return 0;
}
#endif
#endif

RS_VOID RsPrivate::EndRemoteUpgrade(RS_S8 **pBuf)
{
	DEBUG("OK");
	return ;
}

RS_S32 RsPrivate::StartRemoteUpgrade(RS_S8 **pBuf, RS_ULONG u32BufSize)
{
	if(pBuf == NULL || u32BufSize == 0)
	{
		DEBUG("Invalid arguments!\n");
		return -1;
	}
	if(RS_FALSE == Upgrade::Instance()->StartRemoteUpgrade((void **)pBuf, u32BufSize))
	{
		DEBUG("Memory request failed");
		return -1;
	}
	return 0;
}

RS_S32 RsPrivate::SetStateBitmap(StateBitmap_E state)
{
	DEBUG("OK");
	SET_BIT_BYTE(&Upgrade::Instance()->m_upgradeBitmap, state);
	return 0;
}

RS_S32 RsPrivate::CheckStateBitmap(StateBitmap_E state)
{
	DEBUG("OK");
	CHK_BIT_BYTE(&Upgrade::Instance()->m_upgradeBitmap, state);
	return 0;
}

RS_S32 RsPrivate::ClearStateBitmap(StateBitmap_E state)
{
	DEBUG("OK");
	CLR_BIT_BYTE(&Upgrade::Instance()->m_upgradeBitmap, state);
	return 0;
}

RS_S32 RsPrivate::CheckCRC(RS_ULONG stdCRC, const RS_S8* pBuffer, RS_ULONG len)
{
	DEBUG("OK");
	return ((stdCRC == GenerateCrc(0, pBuffer,len))?0:-1);
}

RS_S32 RsPrivate::CheckUpgradeInfo(RSNewMode_UpgradeFileHeader_t *pUpgradeHeader, RS_U32 FileHeadSize)
{
	DEBUG("OK");
	if((!pUpgradeHeader) || (FileHeadSize == 0))
	{
		DEBUG("file error ...");
		return -1;
	}

	if(pUpgradeHeader->UpGradeHead.upgradeTag != ProductCategoryManage::Instance()->GetUpgradeTag())
	{
		DEBUG("RSUpgradeTag not fit, upgrade will exit!\n");
		return -1;
	}

	if(pUpgradeHeader->UpGradeHead.ForceUpgrade == 0)
	{
		RS_S32 currentSeries = Upgrade::Instance()->GetCurMainBoardSeries();
		if(pUpgradeHeader->UpGradeHead.BoardID != currentSeries) 
		{
			DEBUG("CheckMainBoardSeries error, upgrade will exit!");
			DEBUG("pUpgradeHeader->UpGradeHead.BoardSeries=%d" ,pUpgradeHeader->UpGradeHead.BoardID); 
			return -1;
		}
#if 0
		RS_S32 sensorIndex = Upgrade::Instance()->GetCurSensorIndex();
		RS_U64 sensorTable = 0;
		sensorTable |= pUpgradeHeader->UpGradeHead.SensorTable[1];
		sensorTable = sensorTable << 32;
		sensorTable |= pUpgradeHeader->UpGradeHead.SensorTable[0];

		DEBUG("current sensor index:%d, sensortable:%lld", sensorIndex, sensorTable);
		if(sensorIndex >= 0 && ((0x01 << sensorIndex) & sensorTable))
		{

		}
		else
		{
			DEBUG("check sensor table error!");
			if((pUpgradeHeader->UpGradeHead.SensorID == ProductType::Instance()->GetProductTypeInfo()->sensorType[0]) &&
				(pUpgradeHeader->UpGradeHead.ChipType == ProductType::Instance()->GetProductTypeInfo()->chipType))
			{
				return 0;
			}
			return -1;
		}
#endif
	}
 	return 0;
}

#if 0
RS_S32 RsPrivate::StartFtpUpgradeSearchFile(const void *MsgBody, const int MsgLen, FtpUpgradFileVersionRsp *pResp)
{
	DEBUG("OK");
	return 0;
}
#endif

RS_S32 RsPrivate::CheckFilePartsToUpgrade(const RS_S8 *pUpgradeInfo, RS_ULONG* UpgradeBitmap, RS_ULONG* UpgradeFileSize)
{
	DEBUG("OK");
	NewMode_upgradefileheader_t *pUpgradeHeader = (NewMode_upgradefileheader_t *)pUpgradeInfo;
	char *pPackName = (char *)pUpgradeInfo + sizeof(RSNewMode_UpgradeFileHeader_t) + (pUpgradeHeader->partnum) * sizeof(NewMode_upgradefileheaderentry_t);
	char *pTailStr;
	char *pTmp = (char *)pUpgradeInfo + sizeof(NewMode_upgradefileheader_t) + sizeof(RS_UpgradeExtInfo_t);
	NewMode_upgradefileheaderentry_t *pUpgradePart = (NewMode_upgradefileheaderentry_t *)pTmp;
	*UpgradeBitmap = 0;
	*UpgradeFileSize = 0;

	if(NULL == (pTailStr = strchr(pPackName, '_')))
	{
		DEBUG("packetname (%s)error\n", pPackName);
		return -1;
	}
	
	std::string errCode, errReason; 
	if(false == Upgrade::Instance()->UpgradeHeadCheck((RS_U8 *)pUpgradeInfo, 0, pPackName, errCode, errReason))
	{	
		DEBUG("Upgrade Head Check error\n");
		return -1;
	}
		 
	for(int i = 0; i < pUpgradeHeader->partnum; i++)
	{
		pUpgradePart = (NewMode_upgradefileheaderentry_t *)(pTmp + i * sizeof(NewMode_upgradefileheaderentry_t));

		if(0 != Upgrade::Instance()->GetBitmapForUpgrade((unsigned int *)UpgradeBitmap, pUpgradePart, pTailStr))
		{
			return -1;
		}

		if(*UpgradeBitmap & 0x1<<pUpgradePart->partname)
		{
 			*UpgradeFileSize += pUpgradePart->bufLen;
		}
	}
	DEBUG("UpgradeBitmap = %ld UpgradeFileSize = %ld\n", *UpgradeBitmap, *UpgradeFileSize);

	return 0;
}

#if 0
RS_S32 RsPrivate::NewModeRemoteUpgradeHandle(RS_S8* pUpgradeHeaderPos, RS_S8* pDataBuffer, RS_ULONG upgradeBitmap, RS_ULONG upgradeFileSize, pUpgradeWriteFlashFunc UpgradeFunc, RS_VOID *UGWriteFlashParam)
{
	DEBUG("OK");
	if(pUpgradeHeaderPos == NULL || pDataBuffer == NULL || upgradeBitmap == 0 || upgradeFileSize == 0)
	{
		DEBUG("Invalid arguments!\n");
		return -1;
	}
	
	RSNewMode_UpgradeFileHeader_t *pUpgradeHeader = (RSNewMode_UpgradeFileHeader_t *)pUpgradeHeaderPos;
	NewMode_upgradefileheaderentry_t *pUpgradePart = NULL;						 
	RS_S8 *pTmp = pUpgradeHeaderPos + sizeof(RSNewMode_UpgradeFileHeader_t); 	 
	for (RS_S32 i = 0; i < pUpgradeHeader->UpGradeHead.partnum; i++)
	{
		pUpgradePart = (NewMode_upgradefileheaderentry_t *)(pTmp + i * sizeof(NewMode_upgradefileheaderentry_t));	
		if ((upgradeBitmap & 0x1 << pUpgradePart->partname) == 0)
		{
			pUpgradePart->bufLen = 0;
		}
	}

	Upgrade::Instance()->RemoteUpgrade(pUpgradeHeaderPos, pDataBuffer, upgradeBitmap, upgradeFileSize);
	
	return 0;
}
#endif

RS_BOOL RsPrivate::RemoteSearchLog(RS_VOID *pSearchInfo, RS_VOID *pSearchOut)
{
	DEBUG("OK");
#if 0//ndef SUPPORT_LOG_JSON_FORMAT
	if(!pSearchInfo || !pSearchOut || !pIpcJParmManage().getFuncSwitch()->LogEnable)
	{
		DEBUG("Illegal parameters or LOG function is NOT support!!!");
		return RS_FALSE;
	}

	LogSearchInput_t* pInput = (LogSearchInput_t*)pSearchInfo;

	if((pInput->MainType >= LOG_MAINTYPE_MAX && pInput->MainType != LOG_ALL)  || pInput->End.timeVal <= pInput->Start.timeVal)
	{
		rs_memset_s(pSearchOut, sizeof(LogSearchOutput_t), 0, sizeof(LogSearchOutput_t));
		return RS_FALSE;
	}

	LogSearchPara_t logSearchParam;
	rs_memcpy_s(&logSearchParam.Input, sizeof(LogSearchInput_t), pInput, sizeof(LogSearchInput_t));
	Log::Instance()->SearchLog(&logSearchParam);
	if(m_pMainThread->m_bHuiLiTime == RS_TRUE)
	{
		IpcLog_t* pLog = logSearchParam.Output.pLog;
		RS_S32 TotalNum = logSearchParam.Output.TotalNum;
		for(RS_S32 i = 0;i < TotalNum;i++)//logSearchParam.Output.TotalNum;i++)
		{
			pLog->time.time.year = pLog->time.time.year - 620;//-2000+HUILI_BASE_TIME
			MiladiToShamsi(&pLog->time.time.month, &pLog->time.time.day, (RS_U8 *)&pLog->time.time.year);
			pLog++;
		}
	}

	logSearchParam.Output.StructSize = sizeof(IpcLog_t);

	rs_memcpy_s(pSearchOut, sizeof(logSearchParam.Output), &logSearchParam.Output, sizeof(logSearchParam.Output));

	DEBUG("=================num = %d, StructSize=%d\n", logSearchParam.Output.TotalNum, logSearchParam.Output.StructSize);
#endif
	return RS_TRUE;
}

RS_BOOL RsPrivate::SearchLogRelease(RS_S8 *pSearchBuf)
{
	DEBUG("OK");
#ifndef SUPPORT_LOG_JSON_FORMAT
	if(!pSearchBuf || !pIpcJParmManage().getFuncSwitch()->LogEnable)
	{
		DEBUG("Illegal parameters or LOG function is NOT support!!!");
		return RS_FALSE;
	}

	LogSearchOutput_t* pOutPut = (LogSearchOutput_t*)pSearchBuf;
	Log::Instance()->ReleaseLog((RS_S8*)pOutPut);
#endif
	return RS_TRUE;
}

static RS_VOID* FormatThread(RS_VOID* pPara)
{
	
	prctl(PR_SET_NAME, (unsigned long)"FormatThread", 0,0,0);
	HDD_FORMAT_PARAM_S* pstHddParam = (HDD_FORMAT_PARAM_S*)pPara;
	MainThread* pCMainThread = (MainThread*)pstHddParam->data;
	CHddManage::Instance()->FormatHddThreadBody(pstHddParam);
	return NULL;
}

RS_S32 RsPrivate::HddFormat(RS_U32 u32HddBitmap, RS_U32 u32ChannelBitmap)
{
	if(pIpcJParmManage().getFuncSwitch()->RecToFileEnable == RS_FALSE ||\
	   CHddManage::Instance()->GetFormatFlag() == RS_TRUE ||\
	    CRecordManage::Instance() == NULL)
	{
		return -1;
	}

	DEBUG("u32HddBitmap = %d ", u32HddBitmap);
	HDD_FORMAT_PARAM_S hddParam;
	hddParam.State = HDD_FORMAT_STATE_FORMATTING;
	hddParam.HddBitmap = u32HddBitmap;
	hddParam.data = (RS_VOID*)m_pMainThread;

	CHddManage::Instance()->SetFormatFlag(RS_TRUE);
	RS_S32 ret = -1;

	m_pMainThread->StopRecordThread();

#if defined(_SUPPORT_INT_V3_) && !defined(__PLATFORM_NT9856X__)
	AIDBEngine *pstAIDBEngine = AIDBEngine::self();
	if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
	{
		if(pstAIDBEngine != NULL)
		{
			pstAIDBEngine->stop();
		}
	}
#endif
#if defined(_SUPPORT_VIDEO_UPLOAD_) && defined(_SUPPORT_CLOUDSTORAGE_)
	CloudController::block();
#endif
	if(CreateDetachedThread(FormatThread, &hddParam) < 0)
	{
		DEBUG("HddFormat create thread failed!\n");
		goto end;
	}

	while(hddParam.State != HDD_FORMAT_STATE_COMPLETED)
	{
		DEBUG("sd card formating please wait...\n");
		sleep(1);
	}

	if(hddParam.Result[0] == HFR_OK) 
	{
		DEBUG("sd card format successed!\n");
		ret = 0;
		goto end;
	}
	else
	{
		DEBUG("sd card format failed!\n");
		goto end;
	}
	
end:
	CHddManage::Instance()->InitHddManage();
	CHddManage::Instance()->SetFormatFlag(RS_FALSE);
	CRecordManage::Instance()->ResetHdd();
	m_pMainThread->StartRecordThread();

#if defined(_SUPPORT_INT_V3_) && !defined(__PLATFORM_NT9856X__)
	if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
	{
		if(pstAIDBEngine != NULL)
		{
			pstAIDBEngine->start();
		}
	}
#endif
#if defined(_SUPPORT_VIDEO_UPLOAD_) && defined(_SUPPORT_CLOUDSTORAGE_)
	if (CloudController::isBlocked())
	{
		CloudController::unblock();
	}
#endif
	return ret;
}


RS_BOOL RsPrivate::ValidateHdd()
{
	DEBUG("OK");
	if(pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
	{
 		return (CHddManage::Instance()->GetValidHddNum() > 0)? RS_TRUE:RS_FALSE;
	}
	else
	{
		return RS_FALSE;
	}
}
#if 0
RS_S32 RsPrivate::GetRecFileNum( RecSearch_t *pRec, RS_S32 *s32FsmFd )
{
	if(NULL == CFileManage::Instance())
		return -1;

	//DEBUG("-----------u32Type =%x newu32Type[0] =%x---------------", pRec->recordType, pRec->newRecordType[0]);
	S32 s32Num = 0;
	S32 s32TmpFsmFd = -1;
	U64 u64newType = 0x0;
	FSM_SEARCH_TYPE_S stSearchRecFileType;
	rs_memset_s(&stSearchRecFileType,sizeof(FSM_SEARCH_TYPE_S), 0 ,sizeof(FSM_SEARCH_TYPE_S));

	stSearchRecFileType.u32Channel		 = pRec->ch[0];
	stSearchRecFileType.s32DiskgroupNum  = 0;
	stSearchRecFileType.u32TimeSearchDst = 1;
	stSearchRecFileType.u32ScreenMax	 = DISPLAY_TRACK_MAX;  

	stSearchRecFileType.stStart.year   = pRec->pstart->Year - 2000;
	stSearchRecFileType.stStart.month  = pRec->pstart->Month;
	stSearchRecFileType.stStart.day    = pRec->pstart->Day;
	stSearchRecFileType.stStart.hour   = pRec->pstart->Hour;
	stSearchRecFileType.stStart.minute = pRec->pstart->Minute;
	stSearchRecFileType.stStart.second = pRec->pstart->Second;

	stSearchRecFileType.stEnd.year	 = pRec->pend->Year - 2000;
	stSearchRecFileType.stEnd.month  = pRec->pend->Month;
	stSearchRecFileType.stEnd.day	 = pRec->pend->Day;
	stSearchRecFileType.stEnd.hour	 = pRec->pend->Hour;
	stSearchRecFileType.stEnd.minute = pRec->pend->Minute;
	stSearchRecFileType.stEnd.second = pRec->pend->Second;

  // 2016.03.09
	
    //u64newType = ((((RS_U64)pRec->newRecordType[0] & 0xffffffff) << 16 )<< 16) | ((RS_U64)pRec->recordType & 0xffffffff);

	stSearchRecFileType.u32RecordType = 0x0;
	for (unsigned char i = 0; i < sizeof(RS_U64)*8; i++)
	{
		if (!(u64newType & (static_cast<RS_U64>(0x1) << i)))
		{
			continue;
		}
		switch(i)
		{
			case 0://NormalRec
				stSearchRecFileType.u32RecordType |= REC_NORMAL;
				break;
			case 1://MotionRec
				stSearchRecFileType.u32RecordType |= REC_MDALARM;
				break;
			case 2://IORec
				stSearchRecFileType.u32RecordType |= REC_IOALARM;
				break;
			case 3://PEALineRec
				stSearchRecFileType.u32RecordType |= REC_SMART_PEALINE;
				break;
			case 5://OSCRec
				stSearchRecFileType.u32RecordType |= REC_SMART_OSC;
				break;
			case 6://PEAAreaRec
				stSearchRecFileType.u32RecordType |= REC_SMART_PEAAREA;
				break;
			case 7://HDRec
				stSearchRecFileType.u32RecordType |= REC_SMART_HD;
				break;
			case 8://FDRec
				stSearchRecFileType.u32RecordType |= REC_SMART_FD;
				break;
			case 9://PCCRec
				stSearchRecFileType.u32RecordType |= REC_SMART_CC;
				break;
			case 10://PIRRec
				stSearchRecFileType.u32RecordType |= REC_PIRALARM;
				break;
			case 11://NetbreakRec
				stSearchRecFileType.u32RecordType |= REC_OFFLINEALARM;
				break;
	        case 12://SoundAlarmRecord
				stSearchRecFileType.u32RecordType |= REC_SOUND_ALARM;
				break;
	        case 14://FDAttributeAlarmRecord
				stSearchRecFileType.u32RecordType |= REC_FD_ATTRIBUTE;
				break;
			case 23://ODRec
				stSearchRecFileType.u32RecordType |= REC_VTALARM;
				break;
			case 34://IntrusionRec
				stSearchRecFileType.u32RecordType |= REC_INTRUSION;
				break;
			case 35://RegionEntranceRec
				stSearchRecFileType.u32RecordType |= REC_REGION_ENTRANCE;
				break;
			case 36://RegionExitingRec
				stSearchRecFileType.u32RecordType |= REC_REGION_EXITING;
				break;
			default:
				break;
		}
	}

	s32TmpFsmFd = CFileManage::Instance()->FSM_StartEventSearch( &stSearchRecFileType );
	if( s32TmpFsmFd < 0 )
	{
		return -1;
	}

	*s32FsmFd = s32TmpFsmFd;

	s32Num = CFileManage::Instance()->m_astFsManageHandler[s32TmpFsmFd].s32AllRecNum;

	 
	if( s32Num == 0)
	{
		CFileManage::Instance()->FSM_StopRecSearch( s32TmpFsmFd );
		*s32FsmFd = -1;
	}

	return s32Num;
}

RS_S32 RsPrivate::New_GetRecFileList( RS_S32 s32FsmFd, NEW_RECFILE_INFO_S *pstRecList )
{
	DEBUG("OK");
	S32 s32RecNum = 0;
	S32 s32I = 0;

	output_event_t *pstTmpAllRecSect = NULL;

	if( s32FsmFd < 0 || pstRecList ==NULL || CFileManage::Instance() == NULL)
	{
		DEBUG("s32FsmFd:%d < 0 || pstRecList == NULL", s32FsmFd);
		return -1;
	}

	s32RecNum = CFileManage::Instance()->m_astFsManageHandler[s32FsmFd].s32AllRecNum;

	pstTmpAllRecSect = CFileManage::Instance()->m_astFsManageHandler[s32FsmFd].pstAllRecSect;
	RS_U32 RecTypeForSearch = CFileManage::Instance()->m_astFsManageHandler[s32FsmFd].stSearchType.u32RecordType;
	for( s32I = 0; s32I < s32RecNum; s32I++)
	{
		rs_memset_s(pstRecList, sizeof(NEW_RECFILE_INFO_S), 0, sizeof(NEW_RECFILE_INFO_S));
		pstRecList->stStart.Year   = (U8)pstTmpAllRecSect->start_time.year + 2000;
		pstRecList->stStart.Month  = (U8)pstTmpAllRecSect->start_time.month;
		pstRecList->stStart.Day    = (U8)pstTmpAllRecSect->start_time.day;
		pstRecList->stStart.Hour   = (U8)pstTmpAllRecSect->start_time.hour;
		pstRecList->stStart.Minute = (U8)pstTmpAllRecSect->start_time.minute;
		pstRecList->stStart.Second = (U8)pstTmpAllRecSect->start_time.second;
		pstRecList->stEnd.Year	   = (U8)pstTmpAllRecSect->end_time.year + 2000;
		pstRecList->stEnd.Month    = (U8)pstTmpAllRecSect->end_time.month;
		pstRecList->stEnd.Day	   = (U8)pstTmpAllRecSect->end_time.day;
		pstRecList->stEnd.Hour	   = (U8)pstTmpAllRecSect->end_time.hour;
		pstRecList->stEnd.Minute   = (U8)pstTmpAllRecSect->end_time.minute;
		pstRecList->stEnd.Second   = (U8)pstTmpAllRecSect->end_time.second;
		pstRecList->u32Size 	   = (U32)(pstTmpAllRecSect->file_size);
		pstRecList->recordId	   = (S32)pstTmpAllRecSect->record_id;
		pstRecList->diskEventId    = (S32)pstTmpAllRecSect->disk_event_id;	
		#ifdef RFS_EVENT_LOCK
		pstRecList->lockstat	   = (S8)pstTmpAllRecSect->lock_flag;
		#endif

  // 2016.03.09
		
		if(pstTmpAllRecSect->rec_type & REC_PIRALARM && RecTypeForSearch & REC_PIRALARM)
		{
			pstRecList->u32Type =  PIRRecord;
		}
		else if(pstTmpAllRecSect->rec_type & REC_SMART & RecTypeForSearch & REC_SMART)
		{
			pstRecList->u32Type = AllIntelliRec;
		}
		else if (pstTmpAllRecSect->rec_type & REC_SOUND_ALARM  && RecTypeForSearch & REC_SOUND_ALARM)
		{
			pstRecList->u32Type = SoundAlarmRecord;
		}
		else if (pstTmpAllRecSect->rec_type & REC_IOALARM  && RecTypeForSearch & REC_IOALARM)
		{
			pstRecList->u32Type = IORecord;
		}
		else if (pstTmpAllRecSect->rec_type & REC_MDALARM  && RecTypeForSearch & REC_MDALARM)
		{
			pstRecList->u32Type = MotionRecord;
		}
		else if(pstTmpAllRecSect->rec_type & REC_OFFLINEALARM  && RecTypeForSearch & REC_OFFLINEALARM )
		{
			pstRecList->u32Type = NetbreakRecord;
		}
		else if((pstTmpAllRecSect->rec_type & REC_INTRUSION) && (RecTypeForSearch & REC_INTRUSION))
		{
			pstRecList->u32Type = IntrusionRecord;
		}
		else if((pstTmpAllRecSect->rec_type & REC_REGION_ENTRANCE) && (RecTypeForSearch & REC_REGION_ENTRANCE))
		{
			pstRecList->u32Type = RegionEntranceRecord;
		}
		else if((pstTmpAllRecSect->rec_type & REC_REGION_EXITING) && (RecTypeForSearch & REC_REGION_EXITING))
		{
			pstRecList->u32Type = RegionExitingRecord;
		}
		else
		{
			pstRecList->u32Type = NormalRecord;
		}

		pstRecList++;
		pstTmpAllRecSect++;

	}

	CFileManage::Instance()->FSM_StopRecSearch(s32FsmFd);
	s32FsmFd = -1;

	return s32I;

}

RS_S32 RsPrivate::GetRecFileList(RS_S32 s32FsmFd, RECFILE_INFO_S *pstRecList )
{
	DEBUG("OK");
	S32 s32RecNum = 0;
	S32 s32I = 0;

	output_event_t *pstTmpAllRecSect = NULL;

	if( s32FsmFd < 0 || pstRecList ==NULL || CFileManage::Instance() == NULL)
	{
		DEBUG("s32FsmFd:%d < 0 || pstRecList == NULL", s32FsmFd);
		return -1;
	}

	s32RecNum = CFileManage::Instance()->m_astFsManageHandler[s32FsmFd].s32AllRecNum;

	pstTmpAllRecSect = CFileManage::Instance()->m_astFsManageHandler[s32FsmFd].pstAllRecSect;
	RS_U32 RecTypeForSearch = CFileManage::Instance()->m_astFsManageHandler[s32FsmFd].stSearchType.u32RecordType;
	for( s32I = 0; s32I < s32RecNum; s32I++)
	{
		rs_memset_s(pstRecList, sizeof(RECFILE_INFO_S), 0, sizeof(RECFILE_INFO_S));
		pstRecList->stStart.Year   = (U8)pstTmpAllRecSect->start_time.year + 2000;
		pstRecList->stStart.Month  = (U8)pstTmpAllRecSect->start_time.month;
		pstRecList->stStart.Day    = (U8)pstTmpAllRecSect->start_time.day;
		pstRecList->stStart.Hour   = (U8)pstTmpAllRecSect->start_time.hour;
		pstRecList->stStart.Minute = (U8)pstTmpAllRecSect->start_time.minute;
		pstRecList->stStart.Second = (U8)pstTmpAllRecSect->start_time.second;
		pstRecList->stEnd.Year	   = (U8)pstTmpAllRecSect->end_time.year + 2000;
		pstRecList->stEnd.Month    = (U8)pstTmpAllRecSect->end_time.month;
		pstRecList->stEnd.Day	   = (U8)pstTmpAllRecSect->end_time.day;
		pstRecList->stEnd.Hour	   = (U8)pstTmpAllRecSect->end_time.hour;
		pstRecList->stEnd.Minute   = (U8)pstTmpAllRecSect->end_time.minute;
		pstRecList->stEnd.Second   = (U8)pstTmpAllRecSect->end_time.second;
		pstRecList->u32Size 	   = (U32)(pstTmpAllRecSect->file_size);
		#ifdef RFS_EVENT_LOCK
		pstRecList->lockstat	   = (S8)pstTmpAllRecSect->lock_flag;
		#endif

  // 2016.03.09
		
		if(pstTmpAllRecSect->rec_type & REC_PIRALARM && RecTypeForSearch & REC_PIRALARM)
		{
			pstRecList->u32Type =  PIRRecord;
		}
		else if(pstTmpAllRecSect->rec_type & REC_SMART & RecTypeForSearch & REC_SMART)
		{
			pstRecList->u32Type = AllIntelliRec;
		}
		else if (pstTmpAllRecSect->rec_type & REC_SOUND_ALARM  && RecTypeForSearch & REC_SOUND_ALARM)
		{
			pstRecList->u32Type = SoundAlarmRecord;
		}
		else if (pstTmpAllRecSect->rec_type & REC_IOALARM  && RecTypeForSearch & REC_IOALARM)
		{
			pstRecList->u32Type = IORecord;
		}
		else if (pstTmpAllRecSect->rec_type & REC_MDALARM  && RecTypeForSearch & REC_MDALARM)
		{
			pstRecList->u32Type = MotionRecord;
		}
		else if(pstTmpAllRecSect->rec_type & REC_OFFLINEALARM  && RecTypeForSearch & REC_OFFLINEALARM )
		{
			pstRecList->u32Type = NetbreakRecord;
		}
		else if((pstTmpAllRecSect->rec_type & REC_INTRUSION) && (RecTypeForSearch & REC_INTRUSION))
		{
			pstRecList->u32Type = IntrusionRecord;
		}
		else if((pstTmpAllRecSect->rec_type & REC_REGION_ENTRANCE) && (RecTypeForSearch & REC_REGION_ENTRANCE))
		{
			pstRecList->u32Type = RegionEntranceRecord;
		}
		else if((pstTmpAllRecSect->rec_type & REC_REGION_EXITING) && (RecTypeForSearch & REC_REGION_EXITING))
		{
			pstRecList->u32Type = RegionExitingRecord;
		}
		else
		{
			pstRecList->u32Type = NormalRecord;
		}
		pstRecList++;
		pstTmpAllRecSect++;

	}

	CFileManage::Instance()->FSM_StopRecSearch(s32FsmFd);
	s32FsmFd = -1;

	return s32I;

}

RS_S32 RsPrivate::GetRecFileCalendar(RecSearch_t *pRecSh, REC_CALENDAR_S *pstCalendar )
{
	DEBUG("OK");
	if(NULL == CFileManage::Instance())
		return -1;
	U64 au64DayBitMapUsedInfo[MAX_MONTH_DAY];
	S32 s32I;
	FSM_SEARCH_TYPE_S stSearchRecFileType;
	rs_memset_s(&stSearchRecFileType,sizeof(FSM_SEARCH_TYPE_S), 0 ,sizeof(FSM_SEARCH_TYPE_S));

	stSearchRecFileType.u32Channel = pRecSh->ch[0];
	stSearchRecFileType.u32RecordType = REC_ALL;

	//stSearchRecFileType.u32RecordType = u32Type;

	stSearchRecFileType.stStart.year  = pRecSh->pstart->Year - 2000;
	stSearchRecFileType.stStart.month = pRecSh->pstart->Month;
	stSearchRecFileType.stStart.day   = 1;
	stSearchRecFileType.stStart.hour  = 0;
	stSearchRecFileType.stStart.minute= 0;
	stSearchRecFileType.stStart.second= 0;

	stSearchRecFileType.stEnd.year	 = pRecSh->pstart->Year - 2000;
	stSearchRecFileType.stEnd.month  = pRecSh->pstart->Month;
	stSearchRecFileType.stEnd.day	 = 2;
	stSearchRecFileType.stEnd.hour	 = 0;
	stSearchRecFileType.stEnd.minute = 0;
	stSearchRecFileType.stEnd.second = 0;

	stSearchRecFileType.s32DiskgroupNum = 0;

	if( (s32I = CFileManage::Instance()->FSM_StartMonthSearch(&stSearchRecFileType, au64DayBitMapUsedInfo, RFS_DATA_TYPE_REC)) < 0 )
	{
		return -1;
	}
	CFileManage::Instance()->FSM_StopRecSearch(s32I);

	for ( s32I = 0; s32I < MAX_MONTH_DAY; s32I ++)
	{
		if(!(au64DayBitMapUsedInfo[s32I] & REC_ALL))
		{
			pstCalendar->bHasRec[s32I] = false;
			pstCalendar->u32Type[s32I] = SRFS_NONE;
		}
		else if((au64DayBitMapUsedInfo[s32I] & REC_ALL_ALARM)&&(au64DayBitMapUsedInfo[s32I] & 0x1))
		{
			pstCalendar->bHasRec[s32I] = true;
			pstCalendar->u32Type[s32I] = SRFS_BOTH;
		}
		else if((au64DayBitMapUsedInfo[s32I] & REC_ALL_ALARM))
		{
			pstCalendar->bHasRec[s32I] = true;
			pstCalendar->u32Type[s32I] = SRFS_ALARM;
		}
		else if((au64DayBitMapUsedInfo[s32I] & 0x1))
		{
			pstCalendar->bHasRec[s32I] = true;
			pstCalendar->u32Type[s32I] = SRFS_NORMAL;
		}
	}
	return 0;
}
#endif

typedef struct{
	S32 s32ChnNO;
	S32 s32FsFd;
	S32 s32FindHandle;
#if defined(SUPPORT_VE_VIRTUAL_I)
    S32 s32FirstRead;
#endif
}DevFsHandle_S;

#if 0
RS_S32 RsPrivate::DevFsOpen(RecSearch_t *pRec)
{
	DEBUG("OK");
#ifdef __PLATFORM_MTK_SSC369G__
    return 0;
#else
	S32 s32FsFd = 0;
	DevFsHandle_S *pstDevFsHandle = NULL;

	if(pRec->ch[0] >= MAX_CHN_NUM)
	{
		DEBUG("s32ChnNO:0x%x >= MAX_CHN_NUM", pRec->ch[0]);
		return (S32)pstDevFsHandle;
	}

	if((s32FsFd = rfs_read_start(pRec->ch[0])) < 0)
	{
		DEBUG("rfs_read_start Fail!");
		return (S32)pstDevFsHandle;
	}

	if((pstDevFsHandle = new DevFsHandle_S) == NULL)
	{
		return (S32)pstDevFsHandle;
	}

	pstDevFsHandle->s32ChnNO = pRec->ch[0];
	pstDevFsHandle->s32FsFd = s32FsFd;

	return (S32)pstDevFsHandle;
#endif
}

RS_S32 RsPrivate::DevFsClose(RS_S32 s32FsFd )
{
	DEBUG("OK");
#ifndef __PLATFORM_MTK_SSC369G__
	DevFsHandle_S *pstDevFsHandle = (DevFsHandle_S *)s32FsFd;

	if(pstDevFsHandle == NULL)
	{
		DEBUG("pstDevFsHandle == NULL");
		return -1;
	}

	rfs_read_stop(pstDevFsHandle->s32FsFd);
	pstDevFsHandle->s32FsFd = 0;

	if(pstDevFsHandle->s32FindHandle >= 0)
	{
		rfs_find_stop(pstDevFsHandle->s32FindHandle);
		pstDevFsHandle->s32FindHandle = -1;
	}

	delete pstDevFsHandle;
#endif
	return 0;
}

RS_S32 RsPrivate::DevFsReadData(RS_S32 s32FsFd, S8 *ps8ReadBuff, RS_S32 s32ReadLen , RS_S32 *s32Offset, RS_S32 s32SkipNum)
{
#ifdef __PLATFORM_MTK_SSC369G__
    return 0;
#else
	S32 s32ReadSize = -1;
	S32 s32Offsettemp = 0;

	DevFsHandle_S *pstDevFsHandle = (DevFsHandle_S *)s32FsFd;
	if (pstDevFsHandle == NULL)
	{
		DEBUG("pstDevFsHandle == NULL");
		return -1;
	}

	if (pstDevFsHandle->s32FsFd < 0)
	{
		DEBUG("s32FsFd < 0");
		return -1;
	}

#if defined(SUPPORT_VE_VIRTUAL_I)
    	RS_BOOL visible;
    	record_time_t time = {0};
	if (0 == s32SkipNum)
	{
		  record_time_t time;
		  
	        s32ReadSize = rfs_read(pstDevFsHandle->s32FsFd, ps8ReadBuff, s32ReadLen, &s32Offsettemp, &time);
			if (time.datetime) {
	            visible = RS_FALSE;
	        }
    }
    else if (0 < s32SkipNum)
    {
		s32ReadSize = rfs_get_next_kframe(pstDevFsHandle->s32FsFd, ps8ReadBuff, s32ReadLen, &s32Offsettemp, s32SkipNum,&time);
    }
    else
    {  
		s32ReadSize = rfs_get_prev_kframe(pstDevFsHandle->s32FsFd, ps8ReadBuff, s32ReadLen, &s32Offsettemp, -s32SkipNum,&time);
    }
    if (visible == false) {
        RSFrameHead &frameHead = *(RSFrameHead *)(ps8ReadBuff + s32Offsettemp);
        frameHead.bHide = 1;
    }
#else
	if (0 == s32SkipNum)
	{
		s32ReadSize = rfs_read(pstDevFsHandle->s32FsFd, ps8ReadBuff, s32ReadLen, &s32Offsettemp);
	}
	else if (0 < s32SkipNum)
	{
		s32ReadSize = rfs_get_next_kframe(pstDevFsHandle->s32FsFd, ps8ReadBuff, s32ReadLen, &s32Offsettemp, s32SkipNum);
	}
	else
	{
		s32ReadSize = rfs_get_prev_kframe(pstDevFsHandle->s32FsFd, ps8ReadBuff, s32ReadLen, &s32Offsettemp, s32SkipNum);
	}
#endif

	if (s32ReadSize <= 0)
	{
		if (0 == s32ReadSize)
		{
			DEBUG("dvrfs_read end of file");
			return 0;
		}
		DEBUG("dvrfs_read error: %d", s32ReadLen);
		return -1;
	}

	if (s32Offset)
		*s32Offset = s32Offsettemp;

	return s32ReadSize;
#endif
}

RS_S32 RsPrivate::DevFsGetNextFile(RS_S32 s32FsFd, REC_OUTPUT_DAY_S *pstRecOutPut )
{
	DEBUG("OK");
#ifndef __PLATFORM_MTK_SSC369G__
	S32 s32Ret = 0;
	output_event_t stOutputEvent;
	DevFsHandle_S *pstDevFsHandle = (DevFsHandle_S *)s32FsFd;

	if((pstDevFsHandle == NULL) || (pstDevFsHandle->s32FindHandle < 0))
	{
		DEBUG("pstDevFsHandle == NULL || pstDevFsHandle->s32FindHandle < 0\n");
		return -1;
	}

	if ((s32Ret = rfs_get_next_event(pstDevFsHandle->s32FindHandle, pstDevFsHandle->s32ChnNO, &stOutputEvent)) != 0)
	{
		DEBUG("rfs_get_next_event fail! Err:%d\n", s32Ret);
		return -1;
	}

	if ( pstRecOutPut )
	{
		RECORDTIME_TO_RECTIME(pstRecOutPut->stStart, stOutputEvent.start_time);
		RECORDTIME_TO_RECTIME(pstRecOutPut->stEnd, stOutputEvent.end_time);

		pstRecOutPut->u64RecSize = stOutputEvent.file_size;
		pstRecOutPut->u32RecType = stOutputEvent.rec_type;
		pstRecOutPut->u32RecFormat = stOutputEvent.rec_resolution;
		pstRecOutPut->s32ChnNO = stOutputEvent.chn;
		rs_memcpy_s(pstRecOutPut->u8RecDevPath, sizeof(output_event_t), &stOutputEvent, sizeof(output_event_t));
	}

	DEBUG("DevFsGetNextFile Event: start %d:%d:%d, end %d:%d:%d\n", stOutputEvent.start_time.hour,
			stOutputEvent.start_time.minute, stOutputEvent.start_time.second, stOutputEvent.end_time.hour,
			stOutputEvent.end_time.minute, stOutputEvent.end_time.second);
#endif
	return 0;
}

RS_S32 RsPrivate::DevFsFindStart(RS_S32 s32FsFd, RS_U32 u32RecType, DateTime *pStart, DateTime *pEnd,	REC_OUTPUT_DAY_S *pstRecOutPut )
{
	DEBUG("OK");
	if(NULL == CFileManage::Instance())
		return -1;
#ifndef __PLATFORM_MTK_SSC369G__
#if defined(SUPPORT_VE_VIRTUAL_I)
	fs_rec_input_t fs_rec_input;
#else
	rec_input_t stRecInput = {0};
#endif
	output_event_t stOutputEvent, stTmpEvent;
	record_time_t stRecStart, stRecEnd;
	S32 s32Ret = 0;

	DevFsHandle_S *pstDevFsHandle = (DevFsHandle_S *)s32FsFd;
	if(pstDevFsHandle == NULL)
	{
		DEBUG("pstDevFsHandle == NULL");
		return -1;
	}

#if defined(SUPPORT_VE_VIRTUAL_I)

	DATETIME_TO_RECORDTIME(stRecStart,	(*pStart));
	DATETIME_TO_RECORDTIME(stRecEnd,	(*pEnd));
    fs_rec_input.input.data_type = RFS_DATA_TYPE_REC;
    fs_rec_input.input.search_type = RFS_FIND_BY_TIMEPOINT;
    fs_rec_input.input.record_type = u32RecType; // ????????????? 2016.06.14
    fs_rec_input.input.start_time = stRecStart;
    fs_rec_input.input.end_time = stRecEnd;
    pstDevFsHandle->s32FindHandle = rfs_find_start(&fs_rec_input.input, NULL);
#else
	stRecInput.record_type = u32RecType; 

	DATETIME_TO_RECORDTIME(stRecStart,	(*pStart));
	DATETIME_TO_RECORDTIME(stRecEnd,	(*pEnd));

	stRecInput.data_type	= RFS_DATA_TYPE_REC;
	stRecInput.search_type	= RFS_FIND_BY_TIMEPOINT;

	stRecInput.chncount = 1; //(0x0 << pstSearchType->u32Channel);
#ifndef RFS_INTEGRATED_RECTYPE
	stRecInput.record_and_type = 0; // 1
#endif	
	stRecInput.reserved [0] = 0;
	char chnaddr = 1;
	stRecInput.chnbitaddr = &chnaddr;
	stRecInput.start_time	= stRecStart;
	stRecInput.end_time 	= stRecEnd;

	pstDevFsHandle->s32FindHandle = rfs_find_start(&stRecInput, NULL);
#endif
	if(pstDevFsHandle->s32FindHandle < 0)
	{
		DEBUG("rfs_find_start fail! Err:%d", pstDevFsHandle->s32FindHandle);
		return -1;
	}

	if((s32Ret = rfs_event_seek(pstDevFsHandle->s32FindHandle, pstDevFsHandle->s32ChnNO, &stRecStart, &stRecEnd, 0)) != 0)
	{
		DEBUG("rfs_event_seek fail! Err:%d\n", s32Ret);
		return -1;
	}

	if ((s32Ret = rfs_get_current_event(pstDevFsHandle->s32FindHandle, pstDevFsHandle->s32ChnNO, &stOutputEvent)) != 0)
	{
		DEBUG("rfs_get_current_event fail! Err:%d\n", s32Ret);
		return -1;
	}

	rs_memcpy_s(&stTmpEvent, sizeof(output_event_t), &stOutputEvent, sizeof(output_event_t));

	/*Search exact event for download!! YYH:2013.04.28*/
	if (pstRecOutPut && pstRecOutPut->u32EndSector)
	{
		if(pIpcJParmManage().getFuncSwitch()->LogEnable)
		{
			IpcLog_t log{};
			log.MainType = LOG_RECORD;
			log.SubType = REC_BACKUP;
			log.Operation = RECORD_BACKUP;
			Log::Instance()->WriteLog(log);
		}
		while (CFileManage::Instance()->CompareRecordTime(stRecStart, stOutputEvent.start_time) ||
				CFileManage::Instance()->CompareRecordTime(stRecEnd, stOutputEvent.end_time))
		{
			s32Ret = rfs_get_next_event(pstDevFsHandle->s32FindHandle, pstDevFsHandle->s32ChnNO, &stOutputEvent);
			if (s32Ret == EFS_EVENT_TAIL)/*the last event*/
			{
				DEBUG("rfs_get_next_event last! Err:%d\n", s32Ret);
				rs_memcpy_s(&stOutputEvent, sizeof(output_event_t), &stTmpEvent, sizeof(output_event_t));
				break;
			}
			else if (s32Ret < 0)
			{
				DEBUG("rfs_get_next_event fail! Err:%d\n", s32Ret);
				return -1;
			}
			else/*current wirting event may update the end_time*/
			{
				rs_memcpy_s(&stTmpEvent, sizeof(output_event_t), &stOutputEvent, sizeof(output_event_t));
			}
		}
	}
	else
	{
		if(pIpcJParmManage().getFuncSwitch()->LogEnable && pstRecOutPut->u32EndSector == 0)
		{
			IpcLog_t log{};
			log.MainType = LOG_RECORD;
			log.SubType = REC_PLAYBACK;
			log.Operation = RECORD_PLAYBACK;
			Log::Instance()->WriteLog(log);
		}
	}

	if ( CFileManage::Instance()->CompareRecordTime(stRecStart, stOutputEvent.start_time) > 0)
	{
		DEBUG("rfs_tseek stRecStart %d:%d:%d\n",
				stRecStart.hour, stRecStart.minute, stRecStart.second);

		if((s32Ret = rfs_tseek(pstDevFsHandle->s32FsFd, &stRecStart, FILE_SEEK_FRNT, MDEC_SEEK_TIME, &stOutputEvent)) != 0)
		{
			DEBUG("rfs_tseek fail! Err:%d\n", s32Ret);
			return -1;
		}
	}
	else
	{
		DEBUG("rfs_tseek stOutputEvent.start_time:%d:%d:%d\n",
				stOutputEvent.start_time.hour, stOutputEvent.start_time.minute, stOutputEvent.start_time.second);

		if((s32Ret = rfs_tseek(pstDevFsHandle->s32FsFd, &stOutputEvent.start_time, FILE_SEEK_FRNT, MDEC_SEEK_TIME, &stOutputEvent)) != 0)
		{
			DEBUG("rfs_tseek fail! Err:%d\n", s32Ret);
			return -1;
		}
	}

	if ( pstRecOutPut )
	{
		RECORDTIME_TO_RECTIME(pstRecOutPut->stStart, stOutputEvent.start_time);
		RECORDTIME_TO_RECTIME(pstRecOutPut->stEnd, stOutputEvent.end_time);

		pstRecOutPut->u64RecSize = stOutputEvent.file_size;
		pstRecOutPut->u32RecType = stOutputEvent.rec_type;
		pstRecOutPut->u32RecFormat = stOutputEvent.rec_resolution;
		pstRecOutPut->s32ChnNO = stOutputEvent.chn;

		rs_memcpy_s(pstRecOutPut->u8RecDevPath, sizeof(output_event_t), &stOutputEvent, sizeof(output_event_t));
	}

	DEBUG("GetCurrent Event: start %d:%d:%d, end %d:%d:%d\n", stOutputEvent.start_time.hour,
			stOutputEvent.start_time.minute, stOutputEvent.start_time.second, stOutputEvent.end_time.hour,
			stOutputEvent.end_time.minute, stOutputEvent.end_time.second);

 #if defined(SUPPORT_VE_VIRTUAL_I)
   pstDevFsHandle->s32FirstRead = true;
#endif
#endif
	return 0;
}

void RsPrivate::DevFsLockRecords(void *pstRecs, int pstlen)
{
    if (pstRecs == NULL)
    {
        DEBUG("pstRecs == NULL\n");
        return;
    }
#ifdef RFS_EVENT_LOCK
    int cnt = pstlen / sizeof(NewRecordDetailRsp);
    DEBUG("DevFsLockRecords Event: count = %d\n", cnt);
    NewRecordDetailRsp *stRecFileInfo = (NewRecordDetailRsp *)pstRecs;
    output_event_t *pOutEvent = new output_event_t;
    for (int i = 0; i < cnt; i++) {
        rs_memset_s(pOutEvent, sizeof(output_event_t), 0, sizeof(output_event_t));
        pOutEvent->record_id = stRecFileInfo[i].recordId;
        pOutEvent->disk_event_id = stRecFileInfo[i].diskEventId;
       DEBUG("DevFsLockRecords Event: record_id = %d disk_event_id=%d lockstat=%d\n", pOutEvent->record_id, pOutEvent->disk_event_id, stRecFileInfo[i].lockstat);
        if (stRecFileInfo[i].lockstat == 1)
        {
            if(rfs_lock_event(pOutEvent, false) != 0)
                stRecFileInfo[i].lockstat = 0;
        }
        else
        {
            if (rfs_unlock_event(pOutEvent, false) != 0)
                stRecFileInfo[i].lockstat = 1;
        }
        //DBG_NET_PRINT(LEVEL_INFO, "ret --> DevFsLockRecords Event: record_id = %d disk_event_id=%d lockstat=%d\n", pOutEvent->record_id, pOutEvent->disk_event_id, stRecFileInfo[i].lockstat);
    }
    delete pOutEvent;
    pOutEvent = NULL;
#endif
}


RS_S32 RsPrivate::DevFsSeek( S32 s32FsFd, DateTime *pStart, DateTime *pEnd, S32 s32Offset, RECFILE_INFO_S *pstOutPut )
{
	DEBUG("OK");
	return 0;
}

RS_S32 RsPrivate::DevFsSeek(RS_S32 s32FsFd, REC_TIME_S *pTimePoint, RS_S32 s32Offset, REC_OUTPUT_DAY_S *pstRecOutPut )
{
	DEBUG("OK");
#ifndef __PLATFORM_MTK_SSC369G__
	output_event_t *stOutputEvent;
	S32 s32Ret = 0;
	record_time_t stSeekTime;

	DevFsHandle_S *pstDevFsHandle = (DevFsHandle_S *)s32FsFd;
	if((pstDevFsHandle == NULL) || (pstDevFsHandle->s32FindHandle < 0))
	{
		DEBUG("pstDevFsHandle == NULL || pstDevFsHandle->s32FindHandle < 0\n");
		return -1;
	}

	if (pstRecOutPut == NULL)
	{
		DEBUG("pstRecOutPut == NULL\n");
		return -1;
	}

	stOutputEvent = (output_event_t*)pstRecOutPut->u8RecDevPath;
	RECTIME_TO_RECORDTIME(stSeekTime, (*pTimePoint));
	DEBUG("DevFsSeek TimePoint===>%d:%d:%d-%d:%d:%d\n",
			pTimePoint->s32Year,
			pTimePoint->s32Month,
			pTimePoint->s32Day,
			pTimePoint->s32Hour,
			pTimePoint->s32Min,
			pTimePoint->s32Sec);
	if ((s32Ret = rfs_tseek(pstDevFsHandle->s32FsFd, &stSeekTime, FILE_SEEK_FRNT, MDEC_SEEK_TIME, stOutputEvent)) == EFS_EVENT_TAIL)
	{
			DEBUG("rfs_tseek end! Err:%d\n", s32Ret);
			return -1;
	}
	else if (s32Ret != 0)
	{
			DEBUG("rfs_tseek fail! Err:%d\n", s32Ret);
			return 1;
	}

#if defined(SUPPORT_VE_VIRTUAL_I)
    pstDevFsHandle->s32FirstRead = true;
#endif
#endif
	return 0;
}

RS_S32 RsPrivate::DevFsFindEnd(RS_S32 s32FsFd )
{
	DEBUG("OK");
#ifndef __PLATFORM_MTK_SSC369G__
	DevFsHandle_S *pstDevFsHandle = (DevFsHandle_S *)s32FsFd;
	if(pstDevFsHandle == NULL)
	{
		DEBUG("pstDevFsHandle == NULL\n");
		return -1;
	}

	if(pstDevFsHandle->s32FindHandle >= 0)
	{
		rfs_find_stop(pstDevFsHandle->s32FindHandle);
		pstDevFsHandle->s32FindHandle = -1;
	}
#endif
	return 0;
}

RS_S32 RsPrivate::GetRecFileDayHalfHour(RecSearch_t *prec, REC_DAY_HALFHOUR_S *pstDayHalfHour )
{
	DEBUG("OK");

	U64 au64HalfHourBitMapUsedInfo[MAX_HALF_HOUR] = {0};
	S32 s32I = 0;
	FSM_SEARCH_TYPE_S stSearchRecFileType;
	rs_memset_s(&stSearchRecFileType ,sizeof(FSM_SEARCH_TYPE_S), 0 ,sizeof(FSM_SEARCH_TYPE_S));

	stSearchRecFileType.u32Channel    = prec->ch[0];
	stSearchRecFileType.u32RecordType = REC_ALL;
	//stSearchRecFileType.u32RecordType = u32Type;

	stSearchRecFileType.stStart.year   = prec->pstart->Year - 2000;
	stSearchRecFileType.stStart.month  = prec->pstart->Month;
	stSearchRecFileType.stStart.day    = prec->pstart->Day;
	stSearchRecFileType.stStart.hour   = 0;
	stSearchRecFileType.stStart.minute = 0;
	stSearchRecFileType.stStart.second = 0;

	stSearchRecFileType.stEnd.year	 = prec->pend->Year - 2000;
	stSearchRecFileType.stEnd.month  = prec->pend->Month;
	stSearchRecFileType.stEnd.day	 = prec->pend->Day;
	stSearchRecFileType.stEnd.hour	 = 23;
	stSearchRecFileType.stEnd.minute = 59;
	stSearchRecFileType.stEnd.second = 59;

	stSearchRecFileType.s32DiskgroupNum = 0;

	if((s32I = CFileManage::Instance()->FSM_StartHalfHourSearch(&stSearchRecFileType, au64HalfHourBitMapUsedInfo)) < 0)
	{
		return -1;
	}
	CFileManage::Instance()->FSM_StopRecSearch(s32I);

	for ( s32I = 0; s32I < MAX_HALF_HOUR; s32I ++)
	{
		if(!(au64HalfHourBitMapUsedInfo[s32I] & REC_ALL))
		{
			pstDayHalfHour->bHasRec[s32I] = false;
			pstDayHalfHour->u32Type[s32I] = SRFS_NONE;
		}
		else if((au64HalfHourBitMapUsedInfo[s32I] & REC_ALL_ALARM)&&(au64HalfHourBitMapUsedInfo[s32I] & 0x1))
		{
			pstDayHalfHour->bHasRec[s32I] = true;
			pstDayHalfHour->u32Type[s32I] = SRFS_BOTH;
		}
		else if((au64HalfHourBitMapUsedInfo[s32I] & REC_ALL_ALARM))
		{
			pstDayHalfHour->bHasRec[s32I] = true;
			pstDayHalfHour->u32Type[s32I] = SRFS_ALARM;
		}
		else if((au64HalfHourBitMapUsedInfo[s32I] & 0x1))
		{
			pstDayHalfHour->bHasRec[s32I] = true;
			pstDayHalfHour->u32Type[s32I] = SRFS_NORMAL;
		}
	}

	return 0;
}

RS_S32 RsPrivate::StartSearchRecord(RS_U32 u32Chn, RS_U32 u32FileType, DateTime StartTime, DateTime EndTime, RS_S32 *ps32FileCount)
{
	DEBUG("OK");
	if(CFileManage::Instance() == NULL)
		return -1;

	S32 s32SearchFd = -1;
	FSM_SEARCH_TYPE_S stSearchRecFileType;
	rs_memset_s(&stSearchRecFileType,sizeof(FSM_SEARCH_TYPE_S), 0 ,sizeof(FSM_SEARCH_TYPE_S));

	SET_BIT_UNINT(&stSearchRecFileType.u32Channel, u32Chn);
	stSearchRecFileType.s32DiskgroupNum = 0;
	stSearchRecFileType.u32ScreenMax = DISPLAY_TRACK_MAX;  

	stSearchRecFileType.stStart.year	= StartTime.Year - 2000;
	stSearchRecFileType.stStart.month	= StartTime.Month;
	stSearchRecFileType.stStart.day 	= StartTime.Day;
	stSearchRecFileType.stStart.hour	= StartTime.Hour;
	stSearchRecFileType.stStart.minute	= StartTime.Minute;
	stSearchRecFileType.stStart.second	= StartTime.Second;

	stSearchRecFileType.stEnd.year		= EndTime.Year - 2000;
	stSearchRecFileType.stEnd.month 	= EndTime.Month;
	stSearchRecFileType.stEnd.day		= EndTime.Day;
	stSearchRecFileType.stEnd.hour		= EndTime.Hour;
	stSearchRecFileType.stEnd.minute	= EndTime.Minute;
	stSearchRecFileType.stEnd.second	= EndTime.Second;

	// 2016.05.13
	if(u32FileType<=0)
	{
		return -1;
	}
	else
	{
		stSearchRecFileType.u32RecordType = u32FileType;
	}

#if 0
	if((u32FileType & Manual_FileType) || (u32FileType & Time_FileType))
	{
		if(u32FileType & Alarm_FileType)
		{
			stSearchRecFileType.u32RecordType = REC_ALL;
		}
		else
		{
			stSearchRecFileType.u32RecordType = REC_NORMAL;
		}
	}
	else if(u32FileType & Alarm_FileType)
	{
		stSearchRecFileType.u32RecordType = REC_ALL_ALARM;
	}
	else
	{
		return -1;
	}
#endif
	if((s32SearchFd = CFileManage::Instance()->FSM_StartEventSearch(&stSearchRecFileType)) < 0)
	{
		return -1;
	}

	*ps32FileCount = CFileManage::Instance()->m_astFsManageHandler[s32SearchFd].s32AllRecNum;
	 
	if(*ps32FileCount == 0)
	{
		CFileManage::Instance()->FSM_StopRecSearch(s32SearchFd);
		s32SearchFd = 0;
	}

	/*           ，         HIDVR_FSM_EndRecSearch             
	      GetRecordFile      ， GetRecordFile             */

	return s32SearchFd;
}

RS_S32 RsPrivate::GetOneSearchRecordResult(RS_S32 s32SearchFd, RS_S32 s32FileListNum, RECFILE_INFO_S *pFileListInfo)
{
	DEBUG("OK");
	S32 s32FileCount;

	output_event_t *pstTmpAllRecSect = NULL;
	//RS_BOOL bHuiLiTime = RS_FALSE;

	if((s32SearchFd < 0) || (pFileListInfo == NULL) || (CFileManage::Instance() == NULL))
	{
		return -1;
	}
	//bHuiLiTime = m_pMainThread->m_bHuiLiTime;
	s32FileCount = CFileManage::Instance()->m_astFsManageHandler[s32SearchFd].s32AllRecNum;
	if(s32FileListNum + 1 > s32FileCount)
	{ 
		return -1;
	}

	pstTmpAllRecSect = &CFileManage::Instance()->m_astFsManageHandler[s32SearchFd].pstAllRecSect[s32FileListNum];
	if(pstTmpAllRecSect == NULL)
	{
		return -1;
	}

	pFileListInfo->stStart.Year 	= pstTmpAllRecSect->start_time.year + 2000;
	pFileListInfo->stStart.Month	= pstTmpAllRecSect->start_time.month;
	pFileListInfo->stStart.Day		= pstTmpAllRecSect->start_time.day;
	pFileListInfo->stStart.Hour 	= pstTmpAllRecSect->start_time.hour;
	pFileListInfo->stStart.Minute	= pstTmpAllRecSect->start_time.minute;
	pFileListInfo->stStart.Second	= pstTmpAllRecSect->start_time.second;
	pFileListInfo->stEnd.Year		= pstTmpAllRecSect->end_time.year + 2000;
	pFileListInfo->stEnd.Month		= pstTmpAllRecSect->end_time.month;
	pFileListInfo->stEnd.Day		= pstTmpAllRecSect->end_time.day;
	pFileListInfo->stEnd.Hour		= pstTmpAllRecSect->end_time.hour;
	pFileListInfo->stEnd.Minute 	= pstTmpAllRecSect->end_time.minute;
	pFileListInfo->stEnd.Second 	= pstTmpAllRecSect->end_time.second;
	pFileListInfo->u32Size			= pstTmpAllRecSect->file_size;
#ifdef RFS_EVENT_LOCK
	pFileListInfo->lockstat 		= pstTmpAllRecSect->lock_flag;
#endif

	//CFileManage::Instance()->FSM_ConstructFileName(pFileListInfo->s8FileName, pstTmpAllRecSect, bHuiLiTime);

	if (CHK_BIT_LONG(&pstTmpAllRecSect->rec_type, 0))
	{
		pFileListInfo->u32Type = Manual_FileType;
	}
	else if (CHK_BIT_LONG(&pstTmpAllRecSect->rec_type, 1))
	{
		pFileListInfo->u32Type = Alarm_FileType;
	}
	else
	{
		pFileListInfo->u32Type = Manual_FileType;
	}
	return 0;
}

RS_S32 RsPrivate::EndSearchRecord(RS_S32 s32SearchFd)
{
	DEBUG("OK");
	if(NULL != CFileManage::Instance())
		return CFileManage::Instance()->FSM_StopRecSearch(s32SearchFd);
	else
		return RS_FALSE;
}

RS_BOOL RsPrivate::GetDevicePlaybackState()
{
	return RS_FALSE;
}

RS_BOOL RsPrivate::CheckDevPlaybackStatus()
{
	DEBUG("OK");
	return RS_TRUE;
}

RS_BOOL RsPrivate::IsFormatHdd()
{
	if(pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
	{
		return CHddManage::Instance()->GetFormatFlag();
	}
	else
	{
		return RS_FALSE;
	}
}
#endif
RS_BOOL RsPrivate::NewPtzFlag()
{
	return RS_TRUE;
}
#if 0
RS_S8 RsPrivate::NewPtzCtrl(RS_VOID *p, RS_S32 cmd)
{
	//S32 s32Ret     = 0, num = 0;
	S32 s32Ret = 0;
	static U8 s8TourPauseSecs[] = {5, 5, 5, 5}; 
	const S32 s32ActualSpeed[11] = {1, 1, 2, 7, 10, 15, 20, 32, 45, 50, 64}; 
	 
	//PTZControlReq *pstPtzCtrlReq = (PTZControlReq *)((S8 *)p + sizeof(MsgHead));
	PTZControlReq *pstPtzCtrlReq = (PTZControlReq *)p;
	S32 s32ChnNO = pstPtzCtrlReq->Channel;
	S32 s32Speed = pstPtzCtrlReq->Normal.Speed;
	S32 s32Flag  = pstPtzCtrlReq->Normal.Flag;
	S32 s32Index = pstPtzCtrlReq->Preset.Index;

	PTZControlSetPPCruise pstPpCruise = pstPtzCtrlReq->ppsCruise;
	PTZControlCallCruise pstCallCruise = pstPtzCtrlReq->idxCruise;
	//PTZSensorPresetInfo *pstReq  = NULL;
	rsPtzCrlInfo_t ptzCrl ;
	rs_memset_s(&ptzCrl,sizeof(ptzCrl),0,sizeof(ptzCrl));
    ptzCrl.chNo = s32ChnNO;
	if (s32Speed >= 0 && s32Speed <= 100)
	{
		ptzCrl.SpeedOrIndex = s32ActualSpeed[s32Speed / 10];
	}
	else
	{
		ptzCrl.SpeedOrIndex = 15;
	}
	ptzCrl.x = pstPtzCtrlReq->Position3D.x;
	ptzCrl.y = pstPtzCtrlReq->Position3D.y;
	ptzCrl.w = pstPtzCtrlReq->Position3D.w;
	ptzCrl.h = pstPtzCtrlReq->Position3D.h;
	ptzCrl.flag = s32Flag;
	DEBUG("---s32Cmd=%d,s32ChnNO=%d, s32Speed=%d,s32Flag=%d,s32Index=%d\n", cmd, s32ChnNO, s32Speed, s32Flag, s32Index);
	switch (cmd)
	{
		case MsgPTZUp:
			DEBUG("MsgPTZUp!" );
			s32Ret = PtzCtrl( PTZ_CMD_UP, &ptzCrl);
			break;
		case MsgPTZDown:
			DEBUG("MsgPTZDown!" );
			s32Ret = PtzCtrl( PTZ_CMD_DOWN, &ptzCrl);
			break;
		case MsgPTZLeft:
			DEBUG("MsgPTZLeft!" );
			s32Ret = PtzCtrl( PTZ_CMD_LEFT,  &ptzCrl);
			break;
		case MsgPTZRight:
			DEBUG("MsgPTZRight!" );
			s32Ret = PtzCtrl( PTZ_CMD_RIGHT,  &ptzCrl);
			break;
		case MsgPTZUpLeft:
			DEBUG("MsgPTZUpLeft!" );
			s32Ret = PtzCtrl( PTZ_CMD_UPLEFT,  &ptzCrl);
			break;
		case MsgPTZUpRight:
			DEBUG("MsgPTZUpRight!" );
			s32Ret = PtzCtrl( PTZ_CMD_UPRIGHT,  &ptzCrl);
			break;
		case MsgPTZDownLeft:
			DEBUG("MsgPTZDownLeft!" );
			s32Ret = PtzCtrl( PTZ_CMD_DOWNLEFT,  &ptzCrl);
			break;
		case MsgPTZDownRight:
			DEBUG("MsgPTZDownRight!" );
			s32Ret = PtzCtrl( PTZ_CMD_DOWNRIGHT,  &ptzCrl);
			break;
		case MsgPTZZoomIn:
			DEBUG("MsgPTZZoomIn!" );
			s32Ret = PtzCtrl( PTZ_CMD_ZOOMIN,  &ptzCrl);
			break;
		case MsgPTZZoomOut:
			DEBUG("MsgPTZZoomOut!" );
			s32Ret = PtzCtrl( PTZ_CMD_ZOOMOUT,  &ptzCrl);
			break;
		case MsgPTZFocusNear:
			DEBUG("MsgPTZFocusNear!" );
			s32Ret = PtzCtrl( PTZ_CMD_FOCUSNEAR, &ptzCrl);
			break;
		case MsgPTZFocusFar:
			DEBUG("MsgPTZFocusFar!" );
			s32Ret = PtzCtrl( PTZ_CMD_FOCUSFAR, &ptzCrl);
			break;
		case MsgPTZIRISOpen:
			DEBUG("MsgPTZIRISOpen!" );
			s32Ret = PtzCtrl( PTZ_CMD_IRISOPEN,  &ptzCrl);
			break;
		case MsgPTZIRISClose:
			DEBUG("MsgPTZIRISClose!" );
			s32Ret = PtzCtrl( PTZ_CMD_IRISCLOSE, &ptzCrl );
			break;
		case MsgPTZAutoScan:
			DEBUG("MsgPTZAutoScan!" );
			s32Ret = PtzCtrl( PTZ_CMD_AUTOSCAN,  &ptzCrl);
			break;
		case MsgPTZCruise:
			ptzCrl.lineSpeed  = pstPtzCtrlReq->Cruise.LineSpeed;
			ptzCrl.flag       = pstPtzCtrlReq->Cruise.Flag;
			ptzCrl.curiseTime = pstPtzCtrlReq->Cruise.Time;
			ptzCrl.curiseMode = pstPtzCtrlReq->Cruise.No;
			DEBUG("MsgPTZCruise lineSpeed=%d,time=%d,curiseMode=%d!" ,
					ptzCrl.lineSpeed, ptzCrl.curiseTime , ptzCrl.curiseMode);
			//s32Ret = PtzCtrl( PTZ_CMD_CRUISE,   &ptzCrl);
			
			s32Ret = PtzCtrl( PTZ_TOUR_STOP, &ptzCrl);
			break;

		case MsgPTZSetPreset:
			if(s32Index < PTZMinPresetIndex  || s32Index > PTZMaxPresetIndex)
			{
				s32Ret = -1;
				break;
			}
			DEBUG("MsgPTZSetPreset!" );
			ptzCrl.SpeedOrIndex = s32Index;
			ptzCrl.flag = 0;
			ptzCrl.curiseMode = 0;
			s32Ret = PtzCtrl( PTZ_CMD_SETPRESET, &ptzCrl);
			break;
		case MsgPTZClearPreset:
			if(s32Index < PTZMinPresetIndex  || s32Index > PTZMaxPresetIndex)
			{
				s32Ret = -1;
				break;
			}
			DEBUG("MsgPTZClearPreset!" );
			ptzCrl.SpeedOrIndex = s32Index;
			ptzCrl.flag = 0;
			s32Ret = PtzCtrl( PTZ_CMD_CLEARPRESET, &ptzCrl);
			break;
		case MsgPTZCallPreset:
			if(s32Index < PTZMinPresetIndex  || s32Index > PTZMaxPresetIndex)
			{
				s32Ret = -1;
				break;
			}
			DEBUG("MsgPTZCallPreset!" );
			ptzCrl.SpeedOrIndex = s32Index;
			ptzCrl.flag = 0;
			s32Ret = PtzCtrl( PTZ_CMD_CALLPRESET, &ptzCrl);
			break;
		case MsgPTZLineScanA:
			ptzCrl.SpeedOrIndex = s32Index;
			ptzCrl.flag = 0;
			s32Ret = PtzCtrl( PTZ_CMD_LINESCANSETA, &ptzCrl);
			break;
		case MsgPTZLockFocus:
			s32Ret = PtzCtrl( PTZ_CMD_LOCKFOCUS, &ptzCrl);
			break;
		case MsgPTZLineScanB:
			ptzCrl.SpeedOrIndex = s32Index;
			ptzCrl.flag = 0;
			s32Ret = PtzCtrl( PTZ_CMD_LINESCANSETB, &ptzCrl);
			break;
		case MsgPTZGuard:
			if(s32Index < PTZMinPresetIndex  || s32Index > PTZMaxPresetIndex)
			{
				s32Ret = -1;
				break;
			}
			DEBUG("MsgPTZGuard!" );
			ptzCrl.SpeedOrIndex = s32Index;
			ptzCrl.flag = 1;
			ptzCrl.curiseMode = 3;
			s32Ret = PtzCtrl( PTZ_CMD_SETPRESET, &ptzCrl );
			break;
		/*        ，     -1，             ，
		              */
		case MsgPTZGetPresetNum:
			{
				#if 0
				PTZPresetNum_t numinfo;
				s32Ret = GetPresetNum(pstPtzCtrlReq->Channel,&num);
				numinfo.PresetNum = num;
				rs_memcpy_s(p, sizeof(PTZPresetNum_t), &numinfo, sizeof(PTZPresetNum_t));
				#else
				s32Ret = -1;
				#endif
			}
			break;
		case MsgPTZSensorPresetInfoGet:
			{
				#if 0
				pstReq = (PTZSensorPresetInfo*)p;
				s32Ret = GetSensorPresetInfo((void*)pstReq);
				#else
				s32Ret = -1;
				#endif
			}
			break;
		case MsgPTZSensorPresetInfoSet:
			{
				#if 0
				pstReq = (PTZSensorPresetInfo*)p;
				s32Ret = SetSensorPresetInfo((void *)pstReq);
				#else
				s32Ret = -1;
				#endif
			}
			break;
		case MsgPTZSetPPCruise:
			DEBUG("MsgPTZSetPPCruise!" );
			if (s32Index < 1 || s32Index > 4)
			{
				s32Ret = -1;
				break;
			}
			ptzCrl.curiseMode = 4;
			ptzCrl.lineSpeed = s32Index; 
			s8TourPauseSecs[s32Index - 1] = pstPpCruise.PauseSecs; 
			if (pstPpCruise.PpCount <= 0)
			{
				s8TourPauseSecs[s32Index - 1] = 5;
			}
			 
			usleep(10000);
			ptzCrl.SpeedOrIndex = 0;	 
			s32Ret = PtzCtrl( PTZ_CMD_SETPRESET, &ptzCrl);
			for(int i =0; i < pstPpCruise.PpCount; i++)
			{
				usleep(200000); 
				ptzCrl.SpeedOrIndex =  pstPpCruise.Pps[i];
				s32Ret = PtzCtrl( PTZ_CMD_SETPRESET, &ptzCrl);
			}
			DEBUG("MsgPTZSetPPCruise!TrackId:%d, PauseSecs:%d",s32Index, s8TourPauseSecs[s32Index - 1]);
			break;
		case MsgPTZCallPPCruise:
			DEBUG("MsgPTZCallPPCruise!" );
			if (pstCallCruise.CruiseIndex < 1 || pstCallCruise.CruiseIndex > 4)
			{
				s32Ret = -1;
				break;
			}
			usleep(200000); 
			ptzCrl.SpeedOrIndex = pstCallCruise.CruiseIndex;
			ptzCrl.curiseTime = s8TourPauseSecs[ptzCrl.SpeedOrIndex - 1]; 
			DEBUG("MsgPTZCallPPCruise!TrackId:%d, PauseSecs:%d",ptzCrl.SpeedOrIndex, ptzCrl.curiseTime);
			s32Ret = PtzCtrl( PTZ_TOUR_START,&ptzCrl);
			break;
		case MsgPTZStartPattermCruise:
			DEBUG("MsgPTZStartPattermCruise!" );
			usleep(10000);
			ptzCrl.SpeedOrIndex = pstCallCruise.CruiseIndex;
			s32Ret = PtzCtrl( PTZ_PATTERN_RECORD_START, &ptzCrl);
			break;
		case MsgPTZEndPattermCruise:
			DEBUG("MsgPTZEndPattermCruise!" );
			usleep(10000);
			ptzCrl.SpeedOrIndex = pstCallCruise.CruiseIndex;
			s32Ret = PtzCtrl( PTZ_PATTERN_RECORD_STOP, &ptzCrl);
			break;
		case MsgPTZCallPattermCruise:
			DEBUG("MsgPTZCallPattermCruise!" );
			usleep(10000);
			ptzCrl.SpeedOrIndex = pstCallCruise.CruiseIndex;
			s32Ret = PtzCtrl( PTZ_PATTERN_START, &ptzCrl);
			break;
		case MsgPTZDefault:
			ptzCrl.flag = s32Flag;
			s32Ret = PtzCtrl( PTZ_CMD_DEFAULT, &ptzCrl);
			break;
		case MsgPTZ_ZOOM_POSITION:
			DEBUG("MsgPTZ_ZOOM_POSITION!" );
			s32Ret = PtzCtrl( PTZ_ZOOM_POSITION, &ptzCrl);
			break;
		case MsgPTZ_FOCUS_POSITION:
			DEBUG("MsgPTZ_FOCUS_POSITION!" );
			s32Ret = PtzCtrl( PTZ_FOCUS_POSITION, &ptzCrl);
			break;
		case MsgPTZ_ZOOM_MOVE:
			DEBUG("MsgPTZ_ZOOM_MOVE!" );
			s32Ret = PtzCtrl( PTZ_ZOOM_MOVE, &ptzCrl);
			break;
		case MsgPTZ_FOCUS_MOVE:
			DEBUG("MsgPTZ_FOCUS_MOVE!" );
			s32Ret = PtzCtrl( PTZ_FOCUS_MOVE, &ptzCrl);
			break;
		case MsgPTZ_AUTO_FOCUS:
			DEBUG("MsgPTZ_AUTO_FOCUS!" );
			s32Ret = PtzCtrl( PTZ_AUTO_FOCUS, &ptzCrl);
			break;
		case MsgPTZ_AREA_FOCUS:
			DEBUG("MsgPTZ_AREA_FOCUS!" );
			s32Ret = PtzCtrl( PTZ_AREA_FOCUS, &ptzCrl);
			break;
		case MsgPTZ_REFRESH_INFOR:
			DEBUG("MsgPTZ_REFRESH_INFOR!" );
			s32Ret = PtzCtrl( PTZ_REFRESH_INFOR, &ptzCrl);
			break;
		case MsgPTZ_CALIBRATION_SETTING:
			DEBUG("MsgPTZ_CALIBRATION_SETTING!" );
			s32Ret = PtzCtrl( PTZ_CALIBRATION_SETTING, &ptzCrl);
			break;
		case MsgPTZ_TOUR_START:
			DEBUG("MsgPTZ_TOUR_START!" );
			s32Ret = PtzCtrl( PTZ_TOUR_START, &ptzCrl);
			break;
		case MsgPTZ_TOUR_STOP:
			DEBUG("MsgPTZ_TOUR_STOP!" );
			s32Ret = PtzCtrl( PTZ_TOUR_STOP, &ptzCrl);
			break;
		case MsgPTZ_PATTERN_START:
			DEBUG("MsgPTZ_PATTERN_START!" );
			s32Ret = PtzCtrl( PTZ_PATTERN_START,  &ptzCrl);
			break;
		case MsgPTZ_PATTERN_STOP:
			DEBUG("MsgPTZ_PATTERN_STOP!" );
			s32Ret = PtzCtrl( PTZ_PATTERN_STOP,  &ptzCrl);
			break;
		case MsgPTZ_PATTERN_RECORD_START:
			DEBUG("MsgPTZ_PATTERN_RECORD_START!" );
			s32Ret = PtzCtrl( PTZ_PATTERN_RECORD_START,	&ptzCrl);
			break;
		case MsgPTZ_PATTERN_RECORD_STOP:
			DEBUG("MsgPTZ_PATTERN_RECORD_STOP!" );
			s32Ret = PtzCtrl( PTZ_PATTERN_RECORD_STOP,	&ptzCrl);
			break;
		case MsgPTZ_OSD:
			DEBUG("MsgPTZ_OSD!");
			s32Ret = PtzCtrl(PTZ_NET_OSD, &ptzCrl);
			break;
		case MsgPTZ_3D_POSITION:
			DEBUG("MsgPTZ_3D_POSITION!");
			s32Ret = PtzCtrl(PTZ_3D_POSITION, &ptzCrl);
			break;
		case MsgPTZ_LIGHT:
			DEBUG("MsgPTZ_LIGHT!");
			s32Ret = PtzCtrl(PTZ_LIGHT, &ptzCrl);
			break;
		case MsgPTZ_RAIN:
			DEBUG("MsgPTZ_RAIN!");
			s32Ret = PtzCtrl(PTZ_RAIN, &ptzCrl);
			break;
		case MsgPTZ_CALCPADNUM_SETTING:
			s32Ret = PtzCtrl(PTZ_CALCPADNUM_SETTING, &ptzCrl);
			break;
		default:
			break;
	}

	return (s32Ret < 0) ? -1 : 0;
}
#endif
RS_S32 RsPrivate::RsPrDfCtrl(int s32Chn, S32 s32Cmd, RS_S32 s32Index, RS_S32 s32Param2)
{
	DEBUG("OK");
	int s32LocalCmd = PTZLOCAL_Count;
	switch(s32Cmd)
	{
		case PTZ_CMD_ZOOMIN:
		{
			s32LocalCmd = PTZLOCAL_CMD_ZOOMIN;
		}
			break;
		case PTZ_CMD_ZOOMOUT:
		{
			s32LocalCmd = PTZLOCAL_CMD_ZOOMOUT;
		}
			break;
		case PTZ_CMD_FOCUSNEAR:
		{
			s32LocalCmd = PTZLOCAL_CMD_FOCUSNEAR;
		}
			break;
		case PTZ_CMD_FOCUSFAR:
		{
			s32LocalCmd = PTZLOCAL_CMD_FOCUSFAR;
		}
			break;
		case PTZ_CMD_SETPRESET:
		{
			s32LocalCmd = PTZLOCAL_CMD_SETPRESET;
		}
			break;
		case PTZ_CMD_CLEARPRESET:
		{
			s32LocalCmd = PTZLOCAL_CMD_CLEARPRESET;
		}
			break;
		case PTZ_CMD_CALLPRESET:
		{
			s32LocalCmd = PTZLOCAL_CMD_CALLPRESET;
		}
			break;
		case PTZ_CMD_DEFAULT:
		{
			s32LocalCmd = PTZLOCAL_CMD_DEFAULT;
		}
			break;
		case PTZ_ZOOM_POSITION:
		{
			s32LocalCmd = PTZLOCAL_ZOOM_POSITION;
		}
			break;
		case PTZ_FOCUS_POSITION:
		{
			s32LocalCmd = PTZLOCAL_FOCUS_POSITION;
		}
			break;
		case PTZ_ZOOM_MOVE:
		{
			s32LocalCmd = PTZLOCAL_ZOOM_MOVE;
		}
			break;
		case PTZ_FOCUS_MOVE:
		{
			s32LocalCmd = PTZLOCAL_FOCUS_MOVE;
		}
			break;
		case PTZ_REFRESH_INFOR:
		{
			s32LocalCmd = PTZLOCAL_REFRESH_INFOR;
		}
			break;
		case PTZ_AUTO_FOCUS:
		{
			s32LocalCmd = PTZLOCAL_AUTO_FOCUS;
		}
			break;
		case PTZ_AREA_FOCUS:
		{
			s32LocalCmd = PTZLOCAL_AREA_FOCUS;
		}
			break;
		case PTZ_CALIBRATION_SETTING:
		{
			s32LocalCmd = PTZLOCAL_CALIBRATION_SETTING;
		}
			break;
		default:
			break;
	}
	if(s32LocalCmd != PTZLOCAL_Count)
	{
		return MainThread::Instance()->DfCtrl(s32Chn, s32LocalCmd, s32Index, s32Param2);
	}
	return -1;
}

RS_S32 RsPrivate::RsPrHomeCarmaPanCtrl(S32 s32Cmd, RS_S32 s32Index, RS_S32 s32Param2)
{
	DEBUG("OK");
	int s32LocalCmd = PTZLOCAL_Count;
	if(s32LocalCmd != PTZLOCAL_Count)
	{
		return MainThread::Instance()->HomeCarmaPanCtrl(s32LocalCmd, s32Index, s32Param2);
	}
	return 0;
}
#if 0
RS_S32 RsPrivate::DomeCtrl(S32 s32Cmd, rsPtzCrlInfo_t *rsptz)
{
	DEBUG("OK");
	static_assert(static_cast<int>(DOME_RSPRIVATE_CTRL_Count) == static_cast<int>(PTZLOCAL_Count), "DomeMode::PTZLOCAL_CountPTZctrl，cmdenum no equel!!!");
	static_assert(static_cast<int>(DOME_RSPRIVATE_CTRL_Count) == static_cast<int>(PTZ_Count), "DomeMode::RSrsprivatePTZctrl，cmdenum no equel!!!");
	static_assert(sizeof(rsPtzCrlInfo_t) == sizeof(DomeRsPrivateInfo_T), "DomeMode::rsPtzCrlInfo_t && DomeRsPrivateInfo_T no equel!!!");

	CIntfDomeManage::Instance()->CtrPtzMode(static_cast<DOME_RSPRIVATE_CTRLCMD_E>(s32Cmd), (const DomeRsPrivateInfo_T*)(rsptz));
	return 0;
}

RS_S32 RsPrivate::FishEyeCtrl( S32 s32Cmd, rsPtzCrlInfo_t *rsptz)
{
	DEBUG("OK");
	RS_BOOL bPressing = rsptz->flag ? RS_FALSE : RS_TRUE ;
	CMediaManage *pCMediaManage = CMediaManage::Instance();
	if( pIpcJParmManage().getFuncSwitch()->FishEyeEnable)
	{
		pCMediaManage->SetPtzCmdInfo(rsptz->chNo, s32Cmd, rsptz->SpeedOrIndex, bPressing);

		if (PTZ_CMD_AUTOSCAN == s32Cmd)
		{
			if(pCMediaManage->IsPtzAutoScanState(rsptz->chNo))
			{
				pCMediaManage->SetPtzAutoScanState(rsptz->chNo, RS_FALSE);
			}
			else
			{
				pCMediaManage->SetPtzAutoScanState(rsptz->chNo, RS_TRUE);
			}

		}
		else
		{
			pCMediaManage->SetPtzAutoScanState(rsptz->chNo, RS_FALSE);
		}

		if (bPressing)
		{
			pCMediaManage->FisheyeVirtualPtzControl(rsptz->chNo, s32Cmd);
		}
	}
	return 0;
}
#endif

S8 g_PtzConveryFlag=0; // 1---criuse,2--line ,3--pattern
S8 g_PtzConveryNum=0;
#if 0
RS_S32 RsPrivate::PtzCtrl( S32 s32Cmd, rsPtzCrlInfo_t *rsptz)
{
	if(pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct == RS_TRUE)
	{
		DomeCtrl(s32Cmd, rsptz);
	}
	else
	{
		RsPrDfCtrl(rsptz->chNo, s32Cmd, rsptz->SpeedOrIndex, rsptz->flag);
	}
	return 0;
}
#endif

RS_S32 RsPrivate::PtzBindProtocol()
{
	DEBUG("OK");
	return 0;
}

RS_BOOL RsPrivate::IsGuiPtzAutoScan()
{
	DEBUG("OK");
	return RS_TRUE;
}

RS_S32 RsPrivate::GetSaveUserResult()
{
	return 0;
}

RS_S32 RsPrivate::CheckMac(U8 *pMac)
{
	return 0;
}

RS_BOOL RsPrivate::DevTelnetAndSerialCtrl(bool flag, int type)
{
    if(type == 0)
    {
        OperateTelnet(flag);
    }
    else if(type == 1)
    {
        OperateSerial(flag);
    }
    
	return RS_TRUE;
}

RS_S32 RsPrivate::IPCParamAdapter(RS_VOID *pSoleIPCSet, BOOL bDirection, RS_U32 u32ParseSize )
{
	if(pSoleIPCSet == NULL)
	{
		DEBUG("param is NULL ...");
		return -1;
	}

	DEBUG("OK");

	RSNet_SoleIPCSet_t *pstIPCParam = (RSNet_SoleIPCSet_t *)pSoleIPCSet;

	if( bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::KeyParam_t* pstkeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
		const IpcSysJsonPara::KeyParam_t* pstkeyParam = NULL;
		GetStructPtrM(pstkeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
		//const IpcSysJsonPara::NetGeneralParam_t* pstNetGeneral = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
		const IpcSysJsonPara::NetGeneralParam_t* pstNetGeneral = NULL;
		GetStructPtrM(pstNetGeneral, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);

		pstIPCParam->Port = pstkeyParam->ClientPort;
		pstIPCParam->IEport = pstkeyParam->WebPort;
		rs_memcpy_s(pstIPCParam->IPAddr, sizeof(pstIPCParam->IPAddr), pstNetGeneral->IPAddr, sizeof(pstIPCParam->IPAddr));
		rs_memcpy_s(pstIPCParam->macAddr, sizeof(pstIPCParam->macAddr), pstkeyParam->MacAddr, sizeof(pstkeyParam->MacAddr));
		rs_memcpy_s(pstIPCParam->IpcName, sizeof(pstIPCParam->IpcName), pstkeyParam->DeviceName, sizeof(pstkeyParam->DeviceName));
		rs_memcpy_s(pstIPCParam->SoftVersion, sizeof(pstIPCParam->SoftVersion), pIpcJParmManage().getFuncSwitch()->AppVersion, \
						sizeof(pIpcJParmManage().getFuncSwitch()->AppVersion));
		rs_memcpy_s(pstIPCParam->mask, sizeof(pstIPCParam->mask), pstNetGeneral->Netmask, sizeof(pstNetGeneral->Netmask));
		rs_memcpy_s(pstIPCParam->GateWay, sizeof(pstIPCParam->GateWay), pstNetGeneral->Gateway, sizeof(pstNetGeneral->Gateway));
		rs_memcpy_s(pstIPCParam->dns1, sizeof(pstIPCParam->dns1), pstNetGeneral->Dns1, sizeof(pstNetGeneral->Dns1));
		rs_memcpy_s(pstIPCParam->dns2, sizeof(pstIPCParam->dns2), pstNetGeneral->Dns2, sizeof(pstNetGeneral->Dns2));
#ifdef _SUPPORT_NETWORK_P2PPUSH_
		//const IpcSysJsonPara::P2PParam_t* pstP2PParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::P2PParam_t>(IpcSysJsonPara::TYPE_NETWORK_P2P);
		const IpcSysJsonPara::P2PParam_t* pstP2PParam = NULL;
		GetStructPtrM(pstP2PParam, IpcSysJsonPara::P2PParam_t, IpcSysJsonPara::TYPE_NETWORK_P2P);
		if(P2P_RST_TUTK == m_pMainThread->GetP2pType())
		{
			rs_memcpy_s(pstIPCParam->P2pUID, sizeof(pstIPCParam->P2pUID), pstP2PParam->Uid+3, sizeof(pstP2PParam->Uid)-3);
		}
		else
		{
			rs_memcpy_s(pstIPCParam->P2pUID, sizeof(pstIPCParam->P2pUID), pstP2PParam->Uid, sizeof(pstP2PParam->Uid));
		}
#endif
		pstIPCParam->StructSize = sizeof(RSNet_SoleIPCSet_t);
	}

	return 0;
}

#if defined(_SUPPORT_DDNS_) &&  defined(_SUPPORT_URMETHTTP_)
RS_S32 RsPrivate::GetDDNSID(char *ddnsid)
{
	if(ddnsid == NULL)
	{
		DEBUG("param is NULL ...");
		return -1;
	}

	DEBUG("OK");
	GetDDNSIDRsp *pGetDDNSID = (GetDDNSIDRsp *)ddnsid;

	//const IpcSysJsonPara::KeyParam_t* pKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
	const IpcSysJsonPara::KeyParam_t* pKeyParam = NULL;
	GetStructPtrM(pKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
	//const IpcSysJsonPara::DdnsParam_t* pDDNSParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::DdnsParam_t>(IpcSysJsonPara::TYPE_NETWORK_DDNS);
	const IpcSysJsonPara::DdnsParam_t* pDDNSParam = NULL;
	GetStructPtrM(pDDNSParam, IpcSysJsonPara::DdnsParam_t, IpcSysJsonPara::TYPE_NETWORK_DDNS);

	if((NULL==strstr((RS_S8 *)pKeyParam->ServiceID,"ur") && pDDNSParam->ServerAddr[0] == URMETDDNS2)||
	   (NULL==strstr((RS_S8 *)pKeyParam->ServiceIDEx,"sn") && pDDNSParam->ServerAddr[0] == URMETDDNS))
	{
		Ddns::Instance()->GetURMETDDNSID();
	}

	if(pDDNSParam->ServerAddr[0] == URMETDDNS2)
	{
		if(NULL==strstr((RS_S8 *)pKeyParam->ServiceID,"ur"))
		{
			DEBUG("GetDDNSID failed");
			rs_memset_s(pGetDDNSID->ddnsid,sizeof(pGetDDNSID->ddnsid),0,sizeof(pGetDDNSID->ddnsid));
			DEBUG("*****ddnsid:%s\n",pGetDDNSID->ddnsid);
			return -1;
		}
		else
		{
			rs_strcpy_s(pGetDDNSID->ddnsid, sizeof(pGetDDNSID->ddnsid), pKeyParam->ServiceID);
			DEBUG("*****ddnsid:%s\n",pGetDDNSID->ddnsid);
			return 0;
		}
	}
	else if(pDDNSParam->ServerAddr[0] == URMETDDNS)
	{
		if(NULL==strstr((RS_S8 *)pKeyParam->ServiceIDEx,"sn"))
		{
			DEBUG("GetDDNSID failed");
			rs_memset_s(pGetDDNSID->ddnsid,sizeof(pGetDDNSID->ddnsid),0,sizeof(pGetDDNSID->ddnsid));
			DEBUG("*****ddnsid:%s\n",pGetDDNSID->ddnsid);
			return -1;
		}
		else
		{
			rs_strcpy_s(pGetDDNSID->ddnsid, sizeof(pGetDDNSID->ddnsid), pKeyParam->ServiceIDEx);
			DEBUG("*****ddnsid:%s\n",pGetDDNSID->ddnsid);
			return 0;
		}
	}
	return 0;
}
#endif

RS_S32 RsPrivate::NVRIPCIOAlarmParamAdapter(RS_VOID *pSole, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 u32ParseSize)
{
	DEBUG("OK");
	if(!pSole || (s32ChnNO < 0 || s32ChnNO >= MAX_CHN_NUM))
	{
		return -1;
	}

	RSNet_SoleIOAlarmSet_t *pstSoleIOAlarm = (RSNet_SoleIOAlarmSet_t *)pSole;

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::IOParam_t* pstIOParam		= pIpcJParmManage().GetStructPtr<IpcSysJsonPara::IOParam_t>(IpcSysJsonPara::TYPE_ALARM_IO);
		const IpcSysJsonPara::IOParam_t* pstIOParam = NULL;
		GetStructPtrM(pstIOParam, IpcSysJsonPara::IOParam_t, IpcSysJsonPara::TYPE_ALARM_IO);
		pstSoleIOAlarm->IoAlarmSet		 = pstIOParam[s32ChnNO].IoAlarmSet;
		pstSoleIOAlarm->AlarmOut			 = pstIOParam[s32ChnNO].AlarmOutManager;
		pstSoleIOAlarm->AlarmOutTime		 = pstIOParam[s32ChnNO].AlarmOutTime;
		pstSoleIOAlarm->RecordDelayTime	 = pstIOParam[s32ChnNO].RecordDelayTime;
		pstSoleIOAlarm->SendEmail 		 = pstIOParam[s32ChnNO].EmailLink;
		pstSoleIOAlarm->Record			 = pstIOParam[s32ChnNO].RecordSwitch;
		pstSoleIOAlarm->FtpPicLink		 = pstIOParam[s32ChnNO].FtpUploadSwitch;
		pstSoleIOAlarm->ChannelMask		 = (1 << s32ChnNO);
		pstSoleIOAlarm->StructSize		 = sizeof(RSNet_SoleIOAlarmSet_t);
	}
	else
	{
		IpcSysJsonPara::IOParam_t stIOParam[MAX_ALARMIO_GROUPNUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_IO, stIOParam);
		for( RS_S32 i = 0; i < MAX_ALARMIO_GROUPNUM; i++ )
		{
			if(CHK_BIT_UNINT(&pstSoleIOAlarm->ChannelMask, i) )
			{
				if(u32ParseSize < sizeof(RSNet_SoleIOAlarmSet_t))
				{
					RSNet_SoleIOAlarmSet_t tmpSoleIOAlarm;
					IOAlarmParamAdapter(&tmpSoleIOAlarm, i ,ParamToNet, 0);
					rs_memcpy_s((RS_S8*)pstSoleIOAlarm + u32ParseSize, sizeof(RSNet_SoleIOAlarmSet_t) - u32ParseSize, (RS_S8*)&tmpSoleIOAlarm + u32ParseSize, sizeof(RSNet_SoleIOAlarmSet_t) - u32ParseSize);
				}
				stIOParam[i].IoAlarmSet		= pstSoleIOAlarm->IoAlarmSet;
				stIOParam[i].AlarmOutTime 	= pstSoleIOAlarm->AlarmOutTime;
				stIOParam[i].RecordDelayTime	= pstSoleIOAlarm->RecordDelayTime;
				stIOParam[i].EmailLink		= pstSoleIOAlarm->SendEmail;
				stIOParam[i].AlarmOutManager = pstSoleIOAlarm->AlarmOut;
				stIOParam[i].RecordSwitch 	= pstSoleIOAlarm->Record;
				stIOParam[i].FtpUploadSwitch	= pstSoleIOAlarm->FtpPicLink;

				if(i == MAX_ALARMIO_GROUPNUM-1)
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_IO, stIOParam, true);
				}
				else
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_IO, stIOParam, false);
				}
				break;
			}
		}
	}

	return 0;
}

RS_S32 RsPrivate::SetIOAlarmStatus(BOOL bStatus, S32 s32IOChn, U32 u32DelayTime)
{
	DEBUG("OK");
	if(s32IOChn < 0 || s32IOChn >= MAX_CHN_NUM)
	{
		return -1;
	}

	IpcSysJsonPara::IOParam_t stIOParam[MAX_ALARMIO_GROUPNUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_IO, stIOParam);

	if(u32DelayTime == 0)
	{
        AlarmIO::Instance()->RemoteCtrlOutput(s32IOChn, bStatus);
	}
	else
	{
		if(bStatus)
		{
			RS_S32 i = 0;
			unsigned int u32IndexBit = 0;
			SET_BIT_UNINT(&u32IndexBit, i);
			stIOParam[i].AlarmOutTime = u32DelayTime;
			SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_IO, stIOParam, u32IndexBit, true);
		}
	}

	return 0;
}

RS_S32 RsPrivate::FloodLightParamAdapter(RS_VOID* pSole, RS_S32 s32ChnNO, BOOL bDirection, RS_U32 size)
{
	DEBUG("OK");
	if(!pSole || (s32ChnNO < 0 || s32ChnNO > MAX_CHN_NUM))
	{
		return -1;
	}

	RSNet_SoleFloodLightSet_t *pSoleFloodLight = (RSNet_SoleFloodLightSet_t *)pSole;
	RS_U32 structSize = sizeof(RSNet_SoleFloodLightSet_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::FloodLightParam_t* pFloodLight = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::FloodLightParam_t>(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
		const IpcSysJsonPara::FloodLightParam_t* pFloodLight = NULL;
		GetStructPtrM(pFloodLight, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
		//const IpcSysJsonPara::PreviewCtrl_t* pPreviewCtrl = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PreviewCtrl_t>(IpcSysJsonPara::TYPE_PREVIEW_CTRL);
		const IpcSysJsonPara::PreviewCtrl_t* pPreviewCtrl = NULL;
		GetStructPtrM(pPreviewCtrl, IpcSysJsonPara::PreviewCtrl_t, IpcSysJsonPara::TYPE_PREVIEW_CTRL);
		//const IpcSysJsonPara::VolumeParam_t* pVolume = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::VolumeParam_t>(IpcSysJsonPara::TYPE_RECORD_VOLUME);
		const IpcSysJsonPara::VolumeParam_t* pVolume = NULL;
		GetStructPtrM(pVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
		//const IpcSysJsonPara::CameraParam_t* pCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::CameraParam_t* pCamera = NULL;
		GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

		 
		RS_U8 u8ScheduleValue[8][48] = {0};

		if(pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
		{
        	pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_SRN_MOTION, u8ScheduleValue, 0);
		}
		else if(pIpcJParmManage().getFuncSwitch()->FloodLightFlag)
		{
			pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_FLT_MOTION, u8ScheduleValue, 0);
		}
		else if(pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable)
		{
			pIpcJParmManage().GetScheduleParameter(IpcSysJsonPara::JST_EFT_MOTION, u8ScheduleValue, 0);
		}
		
		pSoleFloodLight->ChannelMask = (1<<s32ChnNO);
		pSoleFloodLight->StructSize = structSize;
		pSoleFloodLight->BrightTime = pFloodLight->BrightTime;
		if(pCamera->ImageSetting != 3)
		{
			pSoleFloodLight->FloodLightMode = pFloodLight->FloodLightMode;
			pSoleFloodLight->ColorImageCtrl = pFloodLight->ColorImageCtrl;
		}
		pSoleFloodLight->FloodLightValue = pPreviewCtrl->FloodLightValue;
		pSoleFloodLight->FloodLightSwitch = pFloodLight->FloodLightSwitch;
		pSoleFloodLight->StrobeFrequency = pFloodLight->StrobeFrequency;
		pSoleFloodLight->AlarmOut = pFloodLight->AlarmOutManager;
		pSoleFloodLight->AlarmOutTime = pFloodLight->AlarmOutTime;
		pSoleFloodLight->RecordDelayTime = pFloodLight->RecordDelayTime;
		pSoleFloodLight->EmailLink = pFloodLight->EmailLink;
		pSoleFloodLight->RecordSwitch = pFloodLight->RecordSwitch;
		pSoleFloodLight->Sensitivity = pFloodLight->Sensitivity;
		pSoleFloodLight->SensitivityExNight = pFloodLight->SensitivityExNight;
		pSoleFloodLight->loudAlarmLink = pFloodLight->loudAlarmLink;
		pSoleFloodLight->DualTalkVolume 	= pVolume->LineOutVolume;
		pSoleFloodLight->SirenValue	        = pVolume->SirenVolume;
		pSoleFloodLight->SirenSwitch = pFloodLight->SirenSwitch;
		pSoleFloodLight->SirenType = pFloodLight->SirenType;  
		pSoleFloodLight->SirenTime = pFloodLight->SirenTime;
        pSoleFloodLight->RedBlueLightSwitch = pFloodLight->EnforcerLightSwitch;
        pSoleFloodLight->RedBlueLightTime = pFloodLight->EnforcerBrightTime;

		rs_memcpy_s(&pSoleFloodLight->TimeSchedule, sizeof(u8ScheduleValue), &u8ScheduleValue, sizeof(u8ScheduleValue));

		if(pIpcJParmManage().getFuncSwitch()->MotionHalfBlock)
		{
			MotionHalfTransformation(pSoleFloodLight->BlockRegion.RegionSetting3531, const_cast<RS_U8 *>(pFloodLight->RegionSetting), RS_FALSE);
			pSoleFloodLight->MbCol		= MOTION_HBLOCK / 2; // Ntsc 60 HZ 44*30
			pSoleFloodLight->MbRow		= MOTION_VBLOCK / 2;
		}
		else
		{
			rs_memcpy_s(pSoleFloodLight->BlockRegion.RegionSetting3531, sizeof(pFloodLight->RegionSetting), pFloodLight->RegionSetting, sizeof(pFloodLight->RegionSetting));
			pSoleFloodLight->MbCol		= MOTION_HBLOCK; // Ntsc 60 HZ 44*30
			pSoleFloodLight->MbRow		= MOTION_VBLOCK;
		}
	}
	else
	{
		IpcSysJsonPara::FloodLightParam_t FloodLightParam, FloodLightParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, FloodLightParam);
		rs_memcpy_s(&FloodLightParamBp, sizeof(IpcSysJsonPara::FloodLightParam_t), &FloodLightParam, sizeof(IpcSysJsonPara::FloodLightParam_t));

		IpcSysJsonPara::PreviewCtrl_t PreviewCtrl, PreviewCtrlBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, PreviewCtrl);
		rs_memcpy_s(&PreviewCtrlBp, sizeof(IpcSysJsonPara::PreviewCtrl_t), &PreviewCtrl, sizeof(IpcSysJsonPara::PreviewCtrl_t));

		IpcSysJsonPara::VolumeParam_t volumeParam, volumeParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam);
		rs_memcpy_s(&volumeParamBp, sizeof(IpcSysJsonPara::VolumeParam_t), &volumeParam, sizeof(IpcSysJsonPara::VolumeParam_t));

		RS_U8 u8ScheduleValue[8][48] = {0};

		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(CHK_BIT_UNINT(&pSoleFloodLight->ChannelMask, i))
			{
				if(size < structSize)
				{
					RSNet_SoleFloodLightSet_t tmpSoleFloodLightSet;
					FloodLightParamAdapter(&tmpSoleFloodLightSet, 0, ParamToNet,0);
					rs_memcpy_s((RS_S8*)&FloodLightParam+size, structSize-size, (RS_S8*)&tmpSoleFloodLightSet+size, structSize-size);
				}

				FloodLightParam.BrightTime = pSoleFloodLight->BrightTime;
				FloodLightParam.FloodLightMode = pSoleFloodLight->FloodLightMode;
				PreviewCtrl.FlashLight = pSoleFloodLight->FloodLightMode;
				FloodLightParam.FloodLightSwitch = pSoleFloodLight->FloodLightSwitch;
				PreviewCtrl.FloodLightValue = pSoleFloodLight->FloodLightValue;
				FloodLightParam.StrobeFrequency = pSoleFloodLight->StrobeFrequency;
				PreviewCtrl.FlashFrequency = pSoleFloodLight->StrobeFrequency;
				FloodLightParam.AlarmOutTime = pSoleFloodLight->AlarmOutTime;
				FloodLightParam.AlarmOutManager = pSoleFloodLight->AlarmOut;
				FloodLightParam.EmailLink = pSoleFloodLight->EmailLink;
				FloodLightParam.RecordDelayTime = pSoleFloodLight->RecordDelayTime;
				FloodLightParam.RecordSwitch = pSoleFloodLight->RecordSwitch;
				
				if(pSoleFloodLight->SirenTime >= 5)
				{
					FloodLightParam.SirenTime    = pSoleFloodLight->SirenTime;
				}
				
				if(pSoleFloodLight->Sensitivity != 0)
				{
					FloodLightParam.Sensitivity = pSoleFloodLight->Sensitivity;
				}
				
				FloodLightParam.SensitivityExNight = pSoleFloodLight->SensitivityExNight;
				FloodLightParam.loudAlarmLink = pSoleFloodLight->loudAlarmLink;
				FloodLightParam.SirenSwitch = pSoleFloodLight->SirenSwitch;
				FloodLightParam.SirenType  = pSoleFloodLight->SirenType;			
				volumeParam.LineOutVolume = pSoleFloodLight->DualTalkVolume;
				FloodLightParam.OnvifSensitivity = (7 - pSoleFloodLight->Sensitivity) * 10;
				FloodLightParam.ColorImageCtrl = pSoleFloodLight->ColorImageCtrl;
                FloodLightParam.EnforcerLightSwitch = pSoleFloodLight->RedBlueLightSwitch;
				FloodLightParam.EnforcerBrightTime  = pSoleFloodLight->RedBlueLightTime;		
				
				if(0 != pSoleFloodLight->SirenValue)
				{
					volumeParam.SirenVolume  = pSoleFloodLight->SirenValue;
				}
				
				if(volumeParam.SirenVolume != volumeParam.LineOutVolume)
				{
					volumeParam.SirenVolume = volumeParam.LineOutVolume;
				}
				
				rs_memcpy_s(&u8ScheduleValue, sizeof(pSoleFloodLight->TimeSchedule), &pSoleFloodLight->TimeSchedule, sizeof(pSoleFloodLight->TimeSchedule));

				if(pIpcJParmManage().getFuncSwitch()->MotionHalfBlock)
				{
					MotionHalfTransformation(pSoleFloodLight->BlockRegion.RegionSetting3531, FloodLightParam.RegionSetting, RS_TRUE);
				}
				else
				{
					rs_memcpy_s(FloodLightParam.RegionSetting, sizeof(FloodLightParam.RegionSetting), pSoleFloodLight->BlockRegion.RegionSetting3531, sizeof(FloodLightParam.RegionSetting));
				}
			}
		}

		 
		if(pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
		{
			for(RS_S32 i = IpcSysJsonPara::JST_SRN_MOTION; i <= IpcSysJsonPara::JST_SRN_RSD; i++)
			{
				pIpcJParmManage().SetScheduleParameter((IpcSysJsonPara::JsonScheduleType)i, u8ScheduleValue, 0);
			}
		}
		
		if(pIpcJParmManage().getFuncSwitch()->FloodLightFlag)
		{
			for(RS_S32 i = IpcSysJsonPara::JST_FLT_MOTION; i <= IpcSysJsonPara::JST_FLT_RSD; i++)
			{
				pIpcJParmManage().SetScheduleParameter((IpcSysJsonPara::JsonScheduleType)i, u8ScheduleValue, 0);
			}
		}

		if(pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable)
		{
			for(RS_S32 i = IpcSysJsonPara::JST_EFT_MOTION; i <= IpcSysJsonPara::JST_EFT_RSD; i++)
			{
				pIpcJParmManage().SetScheduleParameter((IpcSysJsonPara::JsonScheduleType)i, u8ScheduleValue, 0);
			}
		}
		
		if(0 != memcmp(&PreviewCtrl, &PreviewCtrlBp, sizeof(IpcSysJsonPara::PreviewCtrl_t)))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, PreviewCtrl, false);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PREVIEW_CTRL, &PreviewCtrlBp, &PreviewCtrl);
		}
		
		if(0 != memcmp(&volumeParam, &volumeParamBp, sizeof(volumeParam)))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam, false);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_VOLUME, &volumeParamBp, &volumeParam);
		}
		
		if(0 != memcmp(&FloodLightParam, &FloodLightParamBp, sizeof(IpcSysJsonPara::FloodLightParam_t)))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, FloodLightParam, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, &FloodLightParamBp, &FloodLightParam);
		}
	}

	return 0;
}

RS_S32 RsPrivate::PreviewCtrlParamAdapter(RS_VOID *pSolePreviewCtrlSet,RS_S32 s32ChnNO, BOOL bDirection,RS_U32 size)
{
	DEBUG("OK");
#if 0
	if(!pSolePreviewCtrlSet || NULL == CRecordManage::Instance())
	{
		return -1;
	}
	
	RSNet_SolePreviewCtrl_t *pSolePreviewCtrl = (RSNet_SolePreviewCtrl_t *)pSolePreviewCtrlSet;
	RS_U32 structSize = sizeof(RSNet_SolePreviewCtrl_t);

	if(bDirection == ParamToNet)
	{
		//const IpcSysJsonPara::PreviewCtrl_t *pPreviewCtrl = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PreviewCtrl_t>(IpcSysJsonPara::TYPE_PREVIEW_CTRL);
		const IpcSysJsonPara::PreviewCtrl_t* pPreviewCtrl = NULL;
		GetStructPtrM(pPreviewCtrl, IpcSysJsonPara::PreviewCtrl_t, IpcSysJsonPara::TYPE_PREVIEW_CTRL);
		//const IpcSysJsonPara::FloodLightParam_t *pLightParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::FloodLightParam_t>(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
		const IpcSysJsonPara::FloodLightParam_t* pLightParam = NULL;
		GetStructPtrM(pLightParam, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
		//const IpcSysJsonPara::VolumeParam_t* pVolume = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::VolumeParam_t>(IpcSysJsonPara::TYPE_RECORD_VOLUME);
		const IpcSysJsonPara::VolumeParam_t* pVolume = NULL;
		GetStructPtrM(pVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
		//const IpcSysJsonPara::CameraParam_t* pCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::CameraParam_t* pCamera = NULL;
		GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

		
		if(pIpcJParmManage().getFuncSwitch()->IntCrossEnable == RS_TRUE)
		{
			if(pPreviewCtrl->IntCrossSwitch == 0)
			{
				pSolePreviewCtrl->IntCrossSwitch = 1;
			}
			else
			{
				pSolePreviewCtrl->IntCrossSwitch = 0;
			}
		}
		else
		{
			pSolePreviewCtrl->IntCrossSwitch = pPreviewCtrl->IntCrossSwitch;
		}
		
		pSolePreviewCtrl->ChannelMask = (1 << s32ChnNO);
		pSolePreviewCtrl->StructSize	= structSize;
		pSolePreviewCtrl->FloodLightMode   = pPreviewCtrl->FloodLightMode;
		pSolePreviewCtrl->FloodLightValue  = pPreviewCtrl->FloodLightValue;
		pSolePreviewCtrl->RedBlueLightSwitch   = pPreviewCtrl->EnforcerLightSwitch;
		
		if(pPreviewCtrl->AudioAlarmSwitch)
		{
			pSolePreviewCtrl->AudioAlarmSwitch = 0;
		}
		else
		{
			pSolePreviewCtrl->AudioAlarmSwitch = pPreviewCtrl->AudioAlarmSwitch;
		}
		
		#ifdef _SUPPORT_NETWORK_ONVIF_
		if(OnvifParamAdpter::Instance())
		{
			rs_memcpy_s(pSolePreviewCtrl->OnvifVersion, sizeof(pSolePreviewCtrl->OnvifVersion), OnvifParamAdpter::Instance()->GetOnvifVersion(), \
			            sizeof(pSolePreviewCtrl->OnvifVersion));
		}
		#endif
		
		pSolePreviewCtrl->LineOutVolume	   = pVolume->SirenVolume;
		pSolePreviewCtrl->FlashLight = pCamera->ImageSetting == 3 ? 0 : pLightParam->FloodLightMode;
		pSolePreviewCtrl->SnapFlag = 0;
		pSolePreviewCtrl->StrobeFrequency = pLightParam->StrobeFrequency;
	}
	else
	{
		/* manual snap control */
		#ifdef _SUPPORT_SNAP_
		{
			//const IpcSysJsonPara::CaptureParam_t *pstCaptureParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CaptureParam_t>(IpcSysJsonPara::TYPE_RECORD_CAPTURE);
			const IpcSysJsonPara::CaptureParam_t* pstCaptureParam = NULL;
			GetStructPtrM(pstCaptureParam, IpcSysJsonPara::CaptureParam_t, IpcSysJsonPara::TYPE_RECORD_CAPTURE);
			if(pIpcJParmManage().getFuncSwitch()->SupportImageSearch)
			{
				if(pSolePreviewCtrl->SnapFlag && pstCaptureParam->ManualSwitch)
				{
					CRecordManage::Instance()->GetRecordThreadPtr()->ManualCapture();
				}
			}
		}
		#endif

		IpcSysJsonPara::PreviewCtrl_t PreviewCtrl, PreviewCtrlBp;
		IpcSysJsonPara::VolumeParam_t volumeParam, volumeBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam);
		rs_memcpy_s(&volumeBp, sizeof(IpcSysJsonPara::VolumeParam_t), &volumeParam, sizeof(IpcSysJsonPara::VolumeParam_t));
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, PreviewCtrl);
		rs_memcpy_s(&PreviewCtrlBp, sizeof(IpcSysJsonPara::PreviewCtrl_t), &PreviewCtrl, sizeof(IpcSysJsonPara::PreviewCtrl_t));

		if(size < structSize)
		{
			RSNet_SolePreviewCtrl_t tmpSolePreviewCtrl;
			PreviewCtrlParamAdapter(&tmpSolePreviewCtrl, 0, ParamToNet,0);
			rs_memcpy_s((RS_S8*)&PreviewCtrl+size, structSize-size, (RS_S8*)&tmpSolePreviewCtrl+size, structSize-size);
		}

		IpcSysJsonPara::FloodLightParam_t FloodLightParam, FloodLightParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, FloodLightParam);
		rs_memcpy_s(&FloodLightParamBp, sizeof(IpcSysJsonPara::FloodLightParam_t), &FloodLightParam, sizeof(IpcSysJsonPara::FloodLightParam_t));

		if(pIpcJParmManage().getFuncSwitch()->IntCrossEnable == RS_TRUE)
		{
			if(pSolePreviewCtrl->IntCrossSwitch == 0)
			{
				PreviewCtrl.IntCrossSwitch = 1;
			}
			else
			{
				PreviewCtrl.IntCrossSwitch = 0;
			}
		}
		else
		{
			PreviewCtrl.IntCrossSwitch = pSolePreviewCtrl->IntCrossSwitch;
		}
		
		if(pSolePreviewCtrl->FloodLightValue == 0)
		{
			pSolePreviewCtrl->FloodLightValue = 5;
		}

		PreviewCtrl.FloodLightMode   = pSolePreviewCtrl->FloodLightMode;
		PreviewCtrl.FloodLightValue  = pSolePreviewCtrl->FloodLightValue;
		PreviewCtrl.AudioAlarmSwitch = pSolePreviewCtrl->AudioAlarmSwitch;
		PreviewCtrl.FlashLight 	  = pSolePreviewCtrl->FlashLight;
		PreviewCtrl.FlashFrequency = pSolePreviewCtrl->StrobeFrequency;
		FloodLightParam.FloodLightMode = pSolePreviewCtrl->FlashLight;
		FloodLightParam.StrobeFrequency = pSolePreviewCtrl->StrobeFrequency;
        PreviewCtrl.EnforcerLightSwitch = pSolePreviewCtrl->RedBlueLightSwitch;
   

		if(0 != pSolePreviewCtrl->LineOutVolume)
		{
			volumeParam.SirenVolume = pSolePreviewCtrl->LineOutVolume;
			
		}
		
		if(volumeParam.SirenVolume != volumeBp.SirenVolume)
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam, false);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_VOLUME, &volumeBp, &volumeParam);
		}

		if(PreviewCtrl.FloodLightMode != PreviewCtrlBp.FloodLightMode)
		{
			LightSiren_Manager::Instance()->remote_config_floodlight(PreviewCtrl.FloodLightMode, false);
		}

		if(PreviewCtrl.EnforcerLightSwitch != PreviewCtrlBp.EnforcerLightSwitch)
		{
			LightSiren_Manager::Instance()->remote_config_enforcerlight(PreviewCtrl.EnforcerLightSwitch, false);
		}

		if(PreviewCtrl.AudioAlarmSwitch != PreviewCtrlBp.AudioAlarmSwitch)
		{
			LightSiren_Manager::Instance()->remote_config_siren(PreviewCtrl.AudioAlarmSwitch, false);
		}

		if(PreviewCtrl.EnforcerLightSwitch != PreviewCtrlBp.EnforcerLightSwitch)
        {
            LightSiren_Manager::Instance()->remote_config_enforcerlight(PreviewCtrl.EnforcerLightSwitch, false);         
        }

		
		if(IrCutEngine::Instance()->getCurImageSet(0) == 0 && pIpcJParmManage().getFuncSwitch()->SupportFullColorMode)
		{
			PreviewCtrl.FloodLightMode = SWITCH_OFF;
		}

		if(0 != memcmp(&FloodLightParam, &FloodLightParamBp, sizeof(IpcSysJsonPara::FloodLightParam_t)))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, FloodLightParam, false);
		}
		
		if(0 != memcmp(&PreviewCtrlBp, &PreviewCtrl, sizeof(IpcSysJsonPara::PreviewCtrl_t)))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, PreviewCtrl, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PREVIEW_CTRL, &PreviewCtrlBp, &PreviewCtrl);
		}
	}
#endif
	return 0;
}

RS_BOOL RsPrivate::GetChPreviewAuth(  S32 s32ChnNO, S8* UserName)
{
	return RS_TRUE;
}

RS_BOOL RsPrivate::ActiaveChPreview(  S32 s32ChnNO, STREAMTYPE_E tp)
{
	return RS_TRUE;
}

RS_S32 RsPrivate::SavetoDev(VOID *pMsgBody,UINT MsgSize)
{
	if(pMsgBody == NULL)
	{
		DEBUG("param is NULL ...");
		return -1;
	}
	DEBUG("OK");
	RSNet_SoleSavetoDev_t *pSavetoDev = (RSNet_SoleSavetoDev_t *)pMsgBody;
	//const IpcSysJsonPara::UserParam_t *pUserParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::UserParam_t>(IpcSysJsonPara::TYPE_SYSTEM_USER);
	const IpcSysJsonPara::UserParam_t* pUserParam = NULL;
	GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
	DEBUG("Password:%s\n\n",pSavetoDev->Password);
	if(pUserParam[0].FirstLoginFlag == 1 )//|| m_pMainThread->m_bNeedModifyPassword)
	{
		IpcSysJsonPara::UserParam_t userParam[MAX_USER_NUM],userParamBp[MAX_USER_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, userParam);

		rs_memcpy_s(userParamBp,sizeof(IpcSysJsonPara::UserParam_t),userParam,sizeof(IpcSysJsonPara::UserParam_t));
		rs_memcpy_s(userParam[0].Password,sizeof(userParam[0].Password),pSavetoDev->Password,sizeof(userParam[0].Password));
		rs_memcpy_s(userParam[0].PwdConfirm,sizeof(userParam[0].PwdConfirm),pSavetoDev->Password,sizeof(userParam[0].PwdConfirm));
		userParam[0].FirstLoginFlag = 0;
		if(0 != memcmp(userParam, userParamBp, sizeof(IpcSysJsonPara::UserParam_t)))
		{
			IpcSysJsonPara::RtspParam_t Rtsp;
			IpcSysJsonPara::RtspParam_t RtspBp;
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, Rtsp);
			rs_memcpy_s(&RtspBp,sizeof(IpcSysJsonPara::RtspParam_t),&Rtsp,sizeof(IpcSysJsonPara::RtspParam_t));
			rs_memcpy_s(Rtsp.RtspPassword,sizeof(Rtsp.RtspPassword),userParam[0].Password,sizeof(Rtsp.RtspPassword));
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, Rtsp, false); 
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_RTSP,&RtspBp,&Rtsp);
			DEBUG("Rtsp.RtspPassword = %s\n",Rtsp.RtspPassword);
		}

		
		if(0 != memcmp(userParam[0].Password, userParamBp[0].Password, sizeof(userParam[0].Password)))
		{
			userParam[0].stLastModifyPasswd = SysTimeManage::GetSysTime();
            userParam[0].stLastModifyPasswd.year -= 2000;
			//pthread_mutex_lock(&m_pMainThread->m_ModifyPasswordLock);
			//m_pMainThread->m_bNeedModifyPassword = RS_FALSE;
			//pthread_mutex_unlock(&m_pMainThread->m_ModifyPasswordLock);
		}
		

		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER,userParam,true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_USER, &userParamBp, &userParam);
		m_pMainThread->SetCgiFileParam();
	}
	return 1;
}

RS_VOID RsPrivate::DevParamChangeHandle(RS_S32 ParamType)
{
	DEBUG("OK");
	ALARM_INFO_S alarmInfo;
	rs_memset_s(&alarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));

	alarmInfo.AlarmType 	  = DEVPARAM_CHANGE;
	alarmInfo.AlarmTime = SysTimeManage::GetSysTime();
	alarmInfo.DecParamChange.chn 		= 0;
	alarmInfo.DecParamChange.pageType 	= ParamType;
	alarmInfo.DecParamChange.StructSize = sizeof(DEVPARAM_CHANGE_S);

	newEventManage::instance().WriteAlarmIntoList(alarmInfo);
}

RS_VOID RsPrivate::ValidIPTestHandle(RS_VOID * param)
{
	DEBUG("OK");
	if(!param)
	{
		DEBUG("param is NULL ...");
		return;
	}
	RSNet_IsValidIP_t *pIsValidIPParam = (RSNet_IsValidIP_t*)param;

	if(m_pMainThread->checkIPConflict(pIsValidIPParam->TestIP))
	{
		pIsValidIPParam->valid =0;
	}
	else
	{
		pIsValidIPParam->valid =1;
	}
	pIsValidIPParam->StructSize = sizeof(RSNet_IsValidIP_t);
	return;
}

bool RsPrivate::MsgEncodeEnable(RS_S32 msgtype)
{
	#ifdef _SUPPORT_PROTOCOL_ENCRYPTION_
	return true;
	#else
	return false;
	#endif
}

#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
bool RsPrivate::OperationAuthority(RS_S32 opttype, RS_S32 &channel, RS_S8 *username, RS_S32 subtype, const RS_S8 *msg)
{
	if(NULL == username)
	{
		DEBUG("username is NULL");
		return false;
	}

	//const IpcSysJsonPara::UserParam_t *pstUserParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::UserParam_t>(IpcSysJsonPara::TYPE_SYSTEM_USER);
	const IpcSysJsonPara::UserParam_t* pstUserParam = NULL;
	GetStructPtrM(pstUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
	RS_S32 userID = -1;
	RS_S32 channelID = channel;

	if(opttype == MsgQueryRecord || opttype == MsgNewQueryRecord)
	{
		channelID = MAX_CHN_NUM;
		QueryRecordReq *pstQueryReq = (QueryRecordReq *)msg;
		if(subtype == MsgRecordDayOutline)
		{
			return true;
		}
		else
		{
			channelID = pstQueryReq->Channel;
		}

		if(channelID >= MAX_CHN_NUM)
		{
			DEBUG("channelID is inavlid");
			return false;
		}
	}

#if defined(_UI_5_0_) && defined(_SUPPORT_CUSTOM_CONFIG_)
	if(!strcmp(username, "root") && CustomConfig::Instance()->getCustomDefParam()->UserParam_t_SuperPwd)
	{
		return true;
	}
#endif

	for(RS_S32 i = 0; i < MAX_USER_NUM; i++)
	{
		if(0 == strcmp(username, pstUserParam[i].UserName))
		{
			userID = i;
			break;
		}
	}

	if(userID < 0)
	{
		DEBUG("userID is inavlid");
		return false;
	}

	switch(opttype)
	{
		case MsgRemoteParamImport:
		case MsgRemoteNewParamImport:
		case MsgRemoteParamBackup:
		case MsgRemoteParamNewBackup:
		case MsgDefaultParam:
		{
			return (CHK_BIT_UNINT(&(pstUserParam[userID].UserSetRight), 0) /*&& CHK_BIT_UNINT(&(pstUserParam[userID].UserSetRight), 3)*/);
			break;
		}
		case MsgDownloadRecordFile:
		{
			if(channelID < 0 || channelID >= MAX_CHN_NUM)
			{
				return false;
			}
			if(pstUserParam[userID].UserBackup && CHK_BIT(&(pstUserParam[userID].BackupChannel), channelID))
			{
				return true;
			}
			else
			{
				return false;
			}
			break;
		}
		case MsgRecordPlay:
		case MsgQueryRecord:
		case MsgNewQueryRecord:
		{
			if(channelID < 0 || channelID >= MAX_CHN_NUM)
			{
				return false;
			}
			if(pstUserParam[userID].UserPlayBack && CHK_BIT(&(pstUserParam[userID].PlayBackChannel), channelID))
			{
				return true;
			}
			else
			{
				return false;
			}
			break;
		}
		case MsgQueryLog:
		{
			return CHK_BIT_UNINT(&(pstUserParam[userID].UserSetRight), 4);
			break;
		}
		case MsgPTZControl:
		{
			if(channelID < 0 || channelID >= MAX_CHN_NUM)
			{
				return false;
			}
			if(CHK_BIT_UNINT(&(pstUserParam[userID].UserSetRight), 5))
			{
				return true;
			}
			else
			{
				return false;
			}
			break;
		}
		case MsgQueryParam:
		{
			if(subtype != MsgParamUser)
			{
				return true;
			}
			else
			{
				m_AuthUserID = userID;
				return true;
			}
			break;
		}
		case MsgSetParam:
		{
			if(subtype != MsgParamUser)
			{
				return CHK_BIT_UNINT(&(pstUserParam[userID].UserSetRight), 0);
			}
			else
			{
				if(userID == 0)
				{
					return true;
				}
				else
				{
					return false;
				}
			}
			break;
		}
		default:
		{
			return true;
			break;
		}
	}

	return true;
}

static RS_VOID *processUpgrade(RS_VOID *para)
{
#if 0
	prctl(PR_SET_NAME, (unsigned long)"processUpgrade", 0,0,0);
	upgradethreadpara_t *pstThreadPara = (upgradethreadpara_t *)para;
	Upgrade::Instance()->RemoteUpgrade(pstThreadPara->packetLen, pstThreadPara->pPacketName, pstThreadPara->pPacketBuf);
#endif
	return NULL;
}

RS_S32 RsPrivate::mallocforCipherDecryptUpgrade(RS_U32 filesize, RS_VOID** filebuf, RS_U32 *phyAddr)
{
	DEBUG("OK");

	Upgrade::Instance()->StartRemoteUpgrade(filebuf, filesize);

	if(NULL == *filebuf)
	{
		DEBUG("ReBoot*[%s]*<%d>*The application to upgrade the memory space failed\n", __func__, __LINE__);			
		m_pMainThread->RebootSystem(REBOOT_CODE_UPGRADE);
		return 1;
	}

	return 0;
}

RS_BOOL RsPrivate::checkforCipherDecryptUpgrade(RS_U8   * pstFileHead, RS_S8 *filename)
{
	DEBUG("OK");
	
	std::string errCode, errReason;
	RS_S8 *ps8TailStr = NULL;

	if(NULL == filename)
	{
		DEBUG("packetname error ...");
        return RS_FALSE;
	}

	rs_memset_s(m_Upgradefilename, sizeof(m_Upgradefilename), 0, sizeof(m_Upgradefilename));
	
	if(NULL == (ps8TailStr = strchr((RS_S8 *)filename, '_')))
	{
		rs_strcpy_s(m_Upgradefilename, sizeof(m_Upgradefilename), (const RS_S8 *)filename);
	}
	else
	{
		rs_strcpy_s(m_Upgradefilename, sizeof(m_Upgradefilename), (const RS_S8 *)ps8TailStr);
	}
	
	if(false == Upgrade::Instance()->UpgradeHeadCheck((RS_U8 *)pstFileHead, 0, filename, errCode, errReason))
	{
		DEBUG("errCode = %s errReason = %s", errCode.c_str(), errReason.c_str());
		return RS_FALSE;
	}
	
	return RS_TRUE;
}

#if defined(_SDK_MEM_64M_) || defined(_SDK_MEM_128M_)
#define UG_PHYADDR_EXPAND	(0)
#else
#define UG_PHYADDR_EXPAND	(3*1024*1024)
#endif

RS_S32 RsPrivate::RUG2Buf(UINT filesize,void *FileName,void **filebuf, UINT *phyaddr)
{
#if 0
	if(filesize == 0)
	{
		DEBUG("The size of new upgrade file is wrong, please check out ...");
		return 2;
	}

	if(*filebuf == NULL)
	{
		return mallocforCipherDecryptUpgrade(filesize + UG_PHYADDR_EXPAND, filebuf, phyaddr);
	}
	else
	{
		DEBUG("prepare for upgrade, phyaddr: %#4x ...", *phyaddr);
		upgradethreadpara_t *pstThreadPara = new upgradethreadpara_t;
		//RS_S8 *pUpgradeHead = NULL;
		RS_S8 *ps8Buffer = (RS_S8 *)*filebuf;
		
		if(RS_FALSE == checkforCipherDecryptUpgrade((RS_U8 *)ps8Buffer, (RS_S8 *)FileName))
		{
			DEBUG("ReBoot*[%s]*<%d>*Check Upgrade Header is failed\n", __func__, __LINE__);			
            m_pMainThread->RebootSystem(REBOOT_CODE_UPGRADE);
			return 2;
		}

		pstThreadPara->pPacketBuf  = (RS_S8 *)*filebuf;
		pstThreadPara->packetLen   = filesize;
		pstThreadPara->pPacketName = (RS_S8 *)&m_Upgradefilename;
		pstThreadPara->phyaddr     =  *phyaddr;
		pstThreadPara->pMainThread = m_pMainThread;
		
		CreateDetachedThread(processUpgrade, (RS_VOID *)pstThreadPara);
		SetStateBitmap(SB_UPGRADE_DOING);
		ClearStateBitmap(SB_UPGRADE_SUCC);
	}
#endif
    return 0;
}
#endif

#ifdef _SUPPORT_NETWORK_ONVIF_
RS_S32 RsPrivate::OnvifMulticastParamAdapter(char profile, char type, char *ip, int &port)
{
	if(ip == NULL)
		return -1;
	//const IpcSysJsonPara::MulticastParam_t *pstMulticastParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MulticastParam_t>(IpcSysJsonPara::TYPE_NETWORK_MULTICAST);
	const IpcSysJsonPara::MulticastParam_t* pstMulticastParam = NULL;
	GetStructPtrM(pstMulticastParam, IpcSysJsonPara::MulticastParam_t, IpcSysJsonPara::TYPE_NETWORK_MULTICAST);
	if(type == 0)
	{
		if(profile == 0)
		{
			rs_snprintf_s(ip, 16, 16, "%s", pstMulticastParam->MainMulticastAddr);
			port = pstMulticastParam->MainMulticastPort;
		}
		else if(profile == 1)
		{
			rs_snprintf_s(ip, 16, 16, "%s", pstMulticastParam->SubMulticastAddr);
			port = pstMulticastParam->SubMulticastPort;
		}
		else if(profile == 2)
		{
			rs_snprintf_s(ip, 16, 16, "%s", pstMulticastParam->MobileMulticastAddr);
			port = pstMulticastParam->MobileMulticastPort;
		}
		else
		{
			rs_snprintf_s(ip, 16, 16, "%s", pstMulticastParam->MainMulticastAddr);
			port = pstMulticastParam->MainMulticastPort;
		}
	}
	else if(type == 1)
	{
		rs_snprintf_s(ip, 16, 16, "%s", pstMulticastParam->AudioMulticastAddr);
		port = pstMulticastParam->AudioMulticastPort;
	}
	else if(type == 3)
	{
		rs_snprintf_s(ip, 16, 16, "%s", pstMulticastParam->MetadataMulticastAddr);
		port = pstMulticastParam->MetadataMulticastPort;
	}
	return 0;
}

RS_S32 RsPrivate::OnvifMetadataEventAdapter(char *xmlbuf, int *isInit)
{
	return ONVIF_MetadataStream_Event(xmlbuf, isInit);
}

RS_S32 RsPrivate::OnvifOpenDualtalk()
{
	DEBUG("OK");
	return MediaManage::Instance()->StartDualTalk();
}

RS_S32 RsPrivate::OnvifCloseDualtalk()
{
	DEBUG("OK");
	return MediaManage::Instance()->StopDualTalk();
}

RS_S32 RsPrivate::OnvifWriteDualtalk(RSFrameHead *pRSFrameHead)
{
	if(!pIpcJParmManage().getFuncSwitch()->DualTalkEnable)
	{
		return -1;
	}

	if(pRSFrameHead == NULL || pRSFrameHead->FrameTag != RSFrameTag )
	{
		DEBUG("frameinfo error ...");
		return -1;
	}

	//HyWriteFile((RS_U8 *)pRSFrame + sizeof(RSFrameHead) + 4, 480);
	//HyWriteFile((RS_U8 *)pRSFrame + sizeof(RSFrameHead) + 4 + 480 + 4, 480);

	 
	//const IpcSysJsonPara::VolumeParam_t* pstVolume = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::VolumeParam_t>(IpcSysJsonPara::TYPE_RECORD_VOLUME);
	const IpcSysJsonPara::VolumeParam_t* pstVolume = NULL;
	GetStructPtrM(pstVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
	if(pstVolume->AudioSwitch)
	{
        std::vector<char> vData((484 + sizeof(RSFrameHead)), 0x0);
		rs_memcpy_s(vData.data(), (484 + sizeof(RSFrameHead)), pRSFrameHead, (484 + sizeof(RSFrameHead)));
		MediaManage::Instance()->SendDualTalkData((char *)vData.data(), (484 + sizeof(RSFrameHead)));
	}

	return 0;
}

RS_S32 RsPrivate::RTSP_Onvif_IsOpenmulticst(int sttype)
{
	//const IpcSysJsonPara::MulticastParam_t* pstMulticast = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MulticastParam_t>(IpcSysJsonPara::TYPE_NETWORK_MULTICAST);
	const IpcSysJsonPara::MulticastParam_t* pstMulticast = NULL;
	GetStructPtrM(pstMulticast, IpcSysJsonPara::MulticastParam_t, IpcSysJsonPara::TYPE_NETWORK_MULTICAST);

	RS_S32 s32RetValue = 0;
	switch(sttype)
	{
		case 0:
			s32RetValue = pstMulticast->MulticastSwitch;
			break;
		case 1:
			s32RetValue = pstMulticast->SubMulticastwitch;
			break;
		default:
			s32RetValue = pstMulticast->MulticastSwitch;
			break;
	}

	return s32RetValue;
}
#endif

#ifdef _SUPPORT_NETWORK_WIFI_
RS_S32 RsPrivate::RouteDataHandle(char *buf, int bufsize, char flag)
{
    if(m_pMainThread->m_pCRsWpaCtrlAdapter == NULL)
    {
    	return 0;
    }

	if(m_pMainThread->m_pCRsWpaCtrlAdapter->GetWifiInitStatus() == RS_FALSE)
	{
		m_pMainThread->m_pCRsWpaCtrlAdapter->StartWpaModule(RS_FALSE);
	}

	if(flag == 0)
	{
        m_pMainThread->m_isWifiConfigJoin = RS_TRUE;
		return m_pMainThread->m_pCRsWpaCtrlAdapter->GetWifiRouterStation(buf, bufsize);
	}
	else if(flag == 1)
	{
		if(m_pMainThread->m_pCRsWpaCtrlAdapter->InitWifiRouterStation(buf) > 0)
		{
			return m_pMainThread->m_stRemoteWifiStatus.RetVal;
		}
	}

	return 0;
}
#endif

RS_VOID RsPrivate::ClientLoginInfo(string &localIp, string &remoteIp, string &LoginName)
{
    DEBUG("login info:<%s@%s> login %s ...", LoginName.c_str(), localIp.c_str(), remoteIp.c_str());
}

#if 0
RS_S32 RsPrivate::GetEventByEndtimeNum( RecSearch_t *pRec, S32 *s32FsmFd,S32 eventnum)
{
	DEBUG("OK");
	if(NULL == CFileManage::Instance())
		return -1;
	S32 s32Num = 0;
	S32 s32TmpFsmFd = -1;
	U64 u64newType = 0x0;
	FSM_SEARCH_TYPE_S stSearchRecFileType;
	rs_memset_s(&stSearchRecFileType,sizeof(FSM_SEARCH_TYPE_S), 0 ,sizeof(FSM_SEARCH_TYPE_S));
	
	stSearchRecFileType.u32Channel       = pRec->ch[0];
	stSearchRecFileType.s32DiskgroupNum  = 0;
	stSearchRecFileType.u32TimeSearchDst = 1;
	stSearchRecFileType.u32ScreenMax	 = DISPLAY_TRACK_MAX;  

	if(pRec->pend->Year != 0)
	{
		stSearchRecFileType.stEnd.year	 = pRec->pend->Year - 2000;
	}
	else
	{
		stSearchRecFileType.stEnd.year	 = 0;
	}
	
	stSearchRecFileType.stEnd.month  = pRec->pend->Month;
	stSearchRecFileType.stEnd.day	 = pRec->pend->Day;
	stSearchRecFileType.stEnd.hour	 = pRec->pend->Hour;
	stSearchRecFileType.stEnd.minute = pRec->pend->Minute;
	stSearchRecFileType.stEnd.second = pRec->pend->Second;

     
    //u64newType = ((((RS_U64)pRec->newRecordType[0] & 0xffffffff) << 16 )<< 16)  | ((RS_U64)pRec->recordType & 0xffffffff);

	stSearchRecFileType.u32RecordType = 0x0;
	for (unsigned char i = 0; i < sizeof(RS_U64)*8; i++)
	{
		if (!(u64newType & (static_cast<RS_U64>(0x1) << i)))
		{
			continue;
		}
		switch(i)
		{
			case 0://NormalRec
				stSearchRecFileType.u32RecordType |= REC_NORMAL;
				break;
			case 1://MotionRec
				stSearchRecFileType.u32RecordType |= REC_MDALARM;
				break;
			case 2://IORec
				stSearchRecFileType.u32RecordType |= REC_IOALARM;
				break;
			case 3://PEALineRec
				stSearchRecFileType.u32RecordType |= REC_SMART_PEALINE;
				break;
			case 5://OSCRec
				stSearchRecFileType.u32RecordType |= REC_SMART_OSC;
				break;
			case 6://PEAAreaRec
				stSearchRecFileType.u32RecordType |= REC_SMART_PEAAREA;
				break;
			case 7://HDRec
				stSearchRecFileType.u32RecordType |= REC_SMART_HD;
				break;
			case 8://FDRec
				stSearchRecFileType.u32RecordType |= REC_SMART_FD;
				break;
			case 9://PCCRec
				stSearchRecFileType.u32RecordType |= REC_SMART_CC;
				break;
			case 10://PIRRec
				stSearchRecFileType.u32RecordType |= REC_PIRALARM;
				break;	
			case 11://NetbreakRec
				stSearchRecFileType.u32RecordType |= REC_OFFLINEALARM;
				break;
			case 12://SoundAlarmRecord
				stSearchRecFileType.u32RecordType |= REC_SOUND_ALARM;
				break;
			default:
				break;
		}
	}
	
    s32TmpFsmFd = CFileManage::Instance()->FSM_StartEventSearchByEndTimeNum( &stSearchRecFileType ,eventnum);
    if( s32TmpFsmFd < 0 )
        return -1;
    *s32FsmFd = s32TmpFsmFd;

    s32Num = CFileManage::Instance()->m_astFsManageHandler[s32TmpFsmFd].s32AllRecNum;
     
    if( s32Num == 0)
    {
        CFileManage::Instance()->FSM_StopRecSearch( s32TmpFsmFd );
        *s32FsmFd = -1;
    }
    return s32Num;
}
#endif
RS_S32 RsPrivate::GetFtpUpgradeStatus(FtpUpgradeStatus* pMsgBody)
{
	DEBUG("OK");
	bool ret = RS_FALSE;
	dlupgrade::ChkVerResult chkRes;
	std::string curVer, newVer, packName;
	std::map<std::string, std::string> mapLangTips;
	int newGrade = 1;
	ret = Upgrade::Instance()->OnlineCheckFirewareVersion(chkRes, curVer, newVer, packName, newGrade, mapLangTips);
	pMsgBody->status = ret;
	dlupgrade::CompareFirewareVersion(chkRes, curVer.c_str(), newVer.c_str());

	return ret;
}


