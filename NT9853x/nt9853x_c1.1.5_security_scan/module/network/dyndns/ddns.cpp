/********************************************************
  File name: ddns.cpp
  Author:wz gx
  Date: 2014/12/05
  Description: DDNS
********************************************************/
#include <sys/time.h>
#include "ddns.h"
#include "mainthread.h"
#include "netinterface.h"
// #include <ddns/detail/dyndns/dyndns_impl.h>
#include <ddns/detail/ddns_noip/noip_normal.h>
#include "json_param_manage.h"

#ifdef _SUPPORT_UPNP_
#include "intf_upnp.h"
#endif
#ifdef _SUPPORT_SPECOHTTP_
#include "speco_ddns_api.h"
#endif
#ifdef _SUPPORT_EVERFOCUS_HTTP_
#include "everfocus_ddns_client.h"
#endif
#ifdef _SUPPORT_LILINHTTP_
#include "lilin_ddns.h"

static void lilin_ddns_callback(const std::string& r)
{
	LLDDNS_DBG("result %1%", r);
}
#endif

int ddns_state = 0;
#include "changeip_ddns.h"
static void changeip_callback(int result)
{
	DEBUG("result = %d", result);
	switch(result)
	{
		case 1:
			ddns_state = DYNDNS_ERR_OK;
		break;
		case -1:
			ddns_state = DYNDNS_ERR_nohostuser;
		break;
		default:
			ddns_state = DYNDNS_ERR_UNKNOWN;
		break;
	}
}

static void noip_callback(int result)
{
	DEBUG("result = %d", result);
	switch(result)
	{
		case 0:
			ddns_state = DYNDNS_ERR_OK;
		break;
		default:
			ddns_state = DYNDNS_ERR_UNKNOWN;
		break;
	}
}

Ddns* Ddns::m_pInstance = NULL;
Ddns *Ddns::Instance()
{
    if(!m_pInstance)
    {
        m_pInstance = new Ddns;
    }

    return m_pInstance;
}


RS_VOID* DdnsThread(RS_VOID* para)
{
	Ddns* pDdns = (Ddns*)para;
	pDdns->DdnsThreadBody();
	return NULL;
}

Ddns::Ddns()
{
	bUpdate = RS_FALSE;
	pthread_mutex_init(&m_ddnsLock, NULL);
	pthread_cond_init(&m_ddnsCond, NULL);
	m_pCallBack = NULL;
	m_pCallBackParam = NULL;
    m_DdnsInfo = (IpcSysJsonPara::DdnsParam_t *)malloc(sizeof(IpcSysJsonPara::DdnsParam_t));
    m_DdnsTestFlag = RS_FALSE;
}

Ddns::~Ddns()
{
	pthread_mutex_destroy(&m_ddnsLock);
	pthread_cond_destroy(&m_ddnsCond);
}

#ifdef _SUPPORT_SPECOHTTP_
void FSpecoDdnsRet(speco_ddns::e_speco eStatus, void *pvUser)
{
    int *piRetVal = reinterpret_cast<int *>(pvUser);
   	switch(eStatus)
   	{
		case 0: 
			*piRetVal = DYNDNS_ERR_OK;
			break;
		case 1: 
			*piRetVal = DYNDNS_ERR_CONNECT_TIMEOUT;//network fail
			break;
		case 2: 
			*piRetVal = DYNDNS_ERR_dnserr;//Failed.
			break;
		case 3: 
			*piRetVal = DYNDNS_ERR_RECEIVE;//	Failed, an invalid parameter was passed to the returning function.
			break;
		default:
			*piRetVal = DYNDNS_ERR_UNKNOWN;
			break;			
   	}
   	DEBUG("\e[31m FSpecoDdnsRet eStatus:%d piRetVal:%d\n\e[0m",eStatus,*piRetVal);
}
#endif

RS_VOID Ddns::InitDdns()
{
	if (CreateDetachedThread(DdnsThread, this) < 0)
	{
		DEBUG("create thread failed");
		exit(0);
	}
}

#ifdef _SUPPORT_URMETHTTP_
RS_VOID Ddns::GetURMETDDNSID()
{
	DEBUG("GetURMETDDNSID OK");
	
	const IpcSysJsonPara::DdnsParam_t* pDdnsParam = NULL;
	GetStructPtrM(pDdnsParam, IpcSysJsonPara::DdnsParam_t, IpcSysJsonPara::TYPE_NETWORK_DDNS);
	RS_S32 ddnsId = pDdnsParam->ServerAddr[0];
	RS_S32 ret = 0;
	static S8 sUrmet2_ser_IP[36] = {0};

	const IpcSysJsonPara::KeyParam_t* pKeyParam = NULL;
	GetStructPtrM(pKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
	const IpcSysJsonPara::NetGeneralParam_t* pNetGenParam = NULL;
	GetStructPtrM(pNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
	IpcSysJsonPara::KeyParam_t keyParam;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, keyParam);

	std::string strIpAddr = GetDevIpAddr(NULL, "eth0");

	if(URMETDDNS == ddnsId)
	{	
		RS_S32 s32Result = -1;
		RS_S8 s8DevId[36] = {0};
		RS_S8 s8MacAddr[36] = {0};
		RS_S8 s8RmIP[36] = DDNS_ADDR;
		RS_S8 s8UrMetDdnsFlag = 1;
		RS_S8 s8GtcDdnsFlag = -1;
		RS_S8 s8AlphatechDdnsFlag = 0;
		rs_sprintf_s(s8MacAddr, sizeof(s8MacAddr), "%02X-%02X-%02X-%02X-%02X-%02X", \
							(pKeyParam->MacAddr[0] & 0xFF), (pKeyParam->MacAddr[1] & 0xFF), \
							(pKeyParam->MacAddr[2] & 0xFF), (pKeyParam->MacAddr[3] & 0xFF), \
							(pKeyParam->MacAddr[4] & 0xFF), (pKeyParam->MacAddr[5] & 0xFF));

		RS_S8 devType[32] = {0};
		rs_sprintf_s(devType, sizeof(devType), "%lld", pKeyParam->DeviceTypeCode);
		DEV_INFO_S stDevInfo = {pKeyParam->ServiceIDEx,
								devType,
								pKeyParam->DeviceName,
								s8MacAddr,
								EASYSTRING_6,
								s8RmIP,
								strIpAddr.c_str(),
								pNetGenParam->ClientPort,
								pNetGenParam->WebPort,
								1, 
								s8UrMetDdnsFlag,
								s8AlphatechDdnsFlag, 
								s8GtcDdnsFlag
								};
		
		ret = Ddns_Register(&stDevInfo, &s32Result, s8DevId, sizeof(s8DevId));
		
		if ((0 == ret) && (0 == s32Result))
		{
			s8DevId[10] = '\0';
			rs_strncpy_s(keyParam.ServiceIDEx, sizeof(keyParam.ServiceIDEx), s8DevId,11);	
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, keyParam, true);
			DEBUG("URMET_GenerateDDNSId = %s\n", s8DevId);
		}
		ret = Ddns_Update(&stDevInfo, &s32Result, s8DevId, sizeof(s8DevId));
		DEBUG("s32Result = %d", s32Result);
		
		if ((0 == ret) && (0 != s32Result))
		{
			if (1 == s32Result)
			{
				ret = 28;
			}
			else if(2 == s32Result)
			{	
				ret = 29;
			}
			else
			{
				ret = 30;
			}
		}
	}
	else if(URMETDDNS2 == ddnsId) //Urmet_DDNS2
	{
		S8 s8MacAddr[36] = {0};
		S8 s8RmIP[36] = DDNS_ADDR;
		S8 sUrmet2_cur_ser_IP[36] = {0};
		S8 ddnsID[128] = {0};
		rs_sprintf_s(s8MacAddr, sizeof(s8MacAddr), "%02X%02X%02X%02X%02X%02X", \
						(pKeyParam->MacAddr[0] & 0xFF), (pKeyParam->MacAddr[1] & 0xFF), \
						(pKeyParam->MacAddr[2] & 0xFF), (pKeyParam->MacAddr[3] & 0xFF), \
						(pKeyParam->MacAddr[4] & 0xFF), (pKeyParam->MacAddr[5] & 0xFF));
		
		URMET_DevInfo_t urmet_DevInfo;
		rs_memset_s(&urmet_DevInfo, sizeof(urmet_DevInfo), 0, sizeof(urmet_DevInfo));
		rs_strcpy_s(urmet_DevInfo.s8DevID, sizeof(urmet_DevInfo.s8DevID), pKeyParam->ServiceID); 	
		rs_strcpy_s(urmet_DevInfo.s8DevType, sizeof(urmet_DevInfo.s8DevType), pKeyParam->DeviceType);
		rs_strcpy_s(urmet_DevInfo.s8DevName, sizeof(urmet_DevInfo.s8DevName), pKeyParam->DeviceName);
		rs_strcpy_s(urmet_DevInfo.s8DevMac, sizeof(urmet_DevInfo.s8DevMac), s8MacAddr);
		rs_strcpy_s(urmet_DevInfo.s8DevKey, sizeof(urmet_DevInfo.s8DevKey), EASYSTRING_6);
		rs_strcpy_s(urmet_DevInfo.s8RemoteIP, sizeof(urmet_DevInfo.s8RemoteIP), s8RmIP);
		rs_strcpy_s(urmet_DevInfo.s8LocalIP, sizeof(urmet_DevInfo.s8LocalIP), strIpAddr.c_str());
		urmet_DevInfo.u16MediaPort	= pNetGenParam->ClientPort;
		urmet_DevInfo.u16HttpPort	= pNetGenParam->WebPort;
		urmet_DevInfo.u32ChannelNum = 1;
		if(0 == URMET_GetMyIPAddr(sUrmet2_cur_ser_IP))
		{
			sleep(3);
			rs_strcpy_s(urmet_DevInfo.s8RemoteIP, sizeof(urmet_DevInfo.s8RemoteIP), sUrmet2_cur_ser_IP);
			if(0==URMET_GenerateDDNSId(&urmet_DevInfo , &ddnsID[0]))
			{
				rs_strncpy_s(keyParam.ServiceID, sizeof(keyParam.ServiceID), ddnsID,32-1);
				rs_strcpy_s(urmet_DevInfo.s8DevID, sizeof(urmet_DevInfo.s8DevID), pKeyParam->ServiceID); 	
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, keyParam, true);
			}

			rs_strcpy_s(sUrmet2_ser_IP, sizeof(sUrmet2_ser_IP), sUrmet2_cur_ser_IP); 
			ret = URMET_UpdateDDNS(&urmet_DevInfo);
		}
	}
	
	if(ret == 0)
	{
		DEBUG("GetURMETDDNSID Ok!");
	}
	else
	{
		DEBUG("GetURMETDDNSID Error!");
	}
}
#endif

RS_VOID Ddns::DdnsUpdate(const IpcSysJsonPara::DdnsParam_t* pDdnsParam)
{
	RS_S32 ddnsId = pDdnsParam->ServerAddr[0];
	RS_S32 ret = 0;

	const IpcSysJsonPara::KeyParam_t* pKeyParam = NULL;
	GetStructPtrM(pKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
	const IpcSysJsonPara::NetGeneralParam_t* pNetGenParam = NULL;
	GetStructPtrM(pNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
    std::string strIpAddr = GetDevIpAddr(NULL, "eth0");
    {
		if ( SECUREYE == ddnsId )
		{
			RS_S8 s8MacAddr[36] = {0};
			RS_S8 s8RmIP[36] = DDNS_ADDR;
			RS_S8 s8UrMetDdnsFlag = 0;
			RS_S8 s8AlphatechDdnsFlag = 0;
		
			rs_sprintf_s(s8MacAddr, sizeof(s8MacAddr), "%02X-%02X-%02X-%02X-%02X-%02X",
								(pKeyParam->MacAddr[0] & 0xFF), (pKeyParam->MacAddr[1] & 0xFF), \
								(pKeyParam->MacAddr[2] & 0xFF), (pKeyParam->MacAddr[3] & 0xFF), \
								(pKeyParam->MacAddr[4] & 0xFF), (pKeyParam->MacAddr[5] & 0xFF));
		
			RS_S8 devType[32] = {0};
			rs_sprintf_s(devType, sizeof(devType), "%lld", pKeyParam->DeviceTypeCode);
			DEV_INFO_S stDevInfo = {pKeyParam->ServiceID,
									devType, 
									pKeyParam->DeviceName,
									s8MacAddr,
									EASYSTRING_6,
									s8RmIP,
									strIpAddr.c_str(),
									pNetGenParam->ClientPort,
									pNetGenParam->WebPort,
									MAX_CHN_NUM, 
									s8UrMetDdnsFlag,
									s8AlphatechDdnsFlag,};

			S32 s32Result = -1;
			S8 s8DevId[36] = {0};
			rs_memset_s(s8DevId, sizeof(s8DevId), 0, sizeof(s8DevId));
			rs_sprintf_s(s8DevId, sizeof(s8DevId), pKeyParam->ServiceID);
			if(s8DevId[0] == 's' && s8DevId[1] == 'n')
			{
				ret = Ddns_Update(&stDevInfo, &s32Result, s8DevId, sizeof(s8DevId));
				DEBUG("s32Result = %d", s32Result);
			
				if ((0 == ret) && (0 != s32Result))
				{
					if (1 == s32Result)
					{
						ret = 28;
					}
					else if(2 == s32Result)
					{	
						ret = 29;
					}
					else
					{
						ret = 30;
					}
				}
			}
		}
	#ifdef _SUPPORT_URMETHTTP_
		else if(URMETDDNS == ddnsId)
		{	
			DEBUG("DdnsUpdate URMETDDNS");
			RS_S32 s32Result = -1;
			RS_S8 s8DevId[36] = {0};
			RS_S8 s8MacAddr[36] = {0};
			RS_S8 s8RmIP[36] = DDNS_ADDR;
			RS_S8 s8UrMetDdnsFlag = 1;
			RS_S8 s8GtcDdnsFlag = -1;
			RS_S8 s8AlphatechDdnsFlag = 0;
			rs_sprintf_s(s8MacAddr, sizeof(s8MacAddr), "%02X-%02X-%02X-%02X-%02X-%02X",
								(pKeyParam->MacAddr[0] & 0xFF), (pKeyParam->MacAddr[1] & 0xFF), \
								(pKeyParam->MacAddr[2] & 0xFF), (pKeyParam->MacAddr[3] & 0xFF), \
								(pKeyParam->MacAddr[4] & 0xFF), (pKeyParam->MacAddr[5] & 0xFF));

			RS_S8 devType[32] = {0};
			rs_sprintf_s(devType, sizeof(devType), "%lld", pKeyParam->DeviceTypeCode);
			DEV_INFO_S stDevInfo = {
									pKeyParam->ServiceIDEx,
									devType,
									pKeyParam->DeviceName,
									s8MacAddr,
									EASYSTRING_6,
									s8RmIP,
									strIpAddr.c_srt(),
									pNetGenParam->ClientPort,
									pNetGenParam->WebPort,
									1, 
									s8UrMetDdnsFlag,
									s8AlphatechDdnsFlag, 
									s8GtcDdnsFlag
									};
		
			ret = Ddns_Update(&stDevInfo, &s32Result, s8DevId, sizeof(s8DevId));
			DEBUG("s32Result = %d", s32Result);
		
			if ((0 == ret) && (0 != s32Result))
			{
				if (1 == s32Result)
				{
					ret = 28;
				}
				else if(2 == s32Result)
				{	
					ret = 29;
				}
				else
				{
					ret = 30;
				}
			}
		}
		else if(URMETDDNS2 == ddnsId) //Urmet_DDNS2
		{
			DEBUG("DdnsUpdate URMETDDNS2");
			S8 s8MacAddr[36] = {0};
			S8 s8RmIP[36] = DDNS_ADDR;
			S8 sUrmet2_cur_ser_IP[36] = {0};
			rs_sprintf_s(s8MacAddr, sizeof(s8MacAddr),"%02X%02X%02X%02X%02X%02X",
								(pKeyParam->MacAddr[0] & 0xFF), (pKeyParam->MacAddr[1] & 0xFF), \
								(pKeyParam->MacAddr[2] & 0xFF), (pKeyParam->MacAddr[3] & 0xFF), \
								(pKeyParam->MacAddr[4] & 0xFF), (pKeyParam->MacAddr[5] & 0xFF));
		
			URMET_DevInfo_t urmet_DevInfo;
			rs_memset_s(&urmet_DevInfo, sizeof(urmet_DevInfo), 0, sizeof(urmet_DevInfo));
			rs_strcpy_s(urmet_DevInfo.s8DevID, sizeof(urmet_DevInfo.s8DevID), pKeyParam->ServiceID);		
			rs_strcpy_s(urmet_DevInfo.s8DevType, sizeof(urmet_DevInfo.s8DevType),pKeyParam->DeviceType);
			rs_strcpy_s(urmet_DevInfo.s8DevName, sizeof(urmet_DevInfo.s8DevName),pKeyParam->DeviceName);
			//rs_strcpy_s(urmet_DevInfo.s8DevType, sizeof(urmet_DevInfo.s8DevID),"IPCAMERA");
			//rs_strcpy_s(urmet_DevInfo.s8DevName, sizeof(urmet_DevInfo.s8DevID),"IPCAMERA");
			rs_strcpy_s(urmet_DevInfo.s8DevMac, sizeof(urmet_DevInfo.s8DevMac),s8MacAddr);
			rs_strcpy_s(urmet_DevInfo.s8DevKey, sizeof(urmet_DevInfo.s8DevKey),EASYSTRING_6);
			rs_strcpy_s(urmet_DevInfo.s8RemoteIP, sizeof(urmet_DevInfo.s8RemoteIP),s8RmIP);
			rs_strcpy_s(urmet_DevInfo.s8LocalIP, sizeof(urmet_DevInfo.s8LocalIP),strIpAddr.c_srt());
			urmet_DevInfo.u16MediaPort	= pNetGenParam->ClientPort;
			urmet_DevInfo.u16HttpPort	= pNetGenParam->WebPort;
			urmet_DevInfo.u32ChannelNum = 1;
			if(0 == URMET_GetMyIPAddr(sUrmet2_cur_ser_IP))
			{
				DEBUG("Urmet2_cur_ser_IP = %s\n", sUrmet2_cur_ser_IP);
				DEBUG("Urmet2_ser_IP = %s\n", sUrmet2_ser_IP);
				DEBUG("s8LcIP = %s\n",strIpAddr.c_srt());
				DEBUG("sUrmet2_old_s8LcIP = %s\n",sUrmet2_old_s8LcIP);
				DEBUG("sUrmet2_old_MediaPort = %d\n", sUrmet2_old_MediaPort);
				DEBUG("u16MediaPort = %d\n", urmet_DevInfo.u16MediaPort);
				DEBUG("sUrmet2_old_HttpPort = %d\n", sUrmet2_old_HttpPort);
				DEBUG("u16HttpPort = %d\n", urmet_DevInfo.u16HttpPort);
				if(0 != strcmp(sUrmet2_ser_IP, sUrmet2_cur_ser_IP) ||
				   0 != strcmp(sUrmet2_old_s8LcIP, strIpAddr.c_srt()) || 
				   sUrmet2_old_MediaPort != urmet_DevInfo.u16MediaPort ||
				   sUrmet2_old_HttpPort != urmet_DevInfo.u16HttpPort)
				{
				
					URMET_DevInfo_t URMET_DevInfo;
					if(0 == URMET_GetInfoByDDNSId(&URMET_DevInfo,urmet_DevInfo.s8DevID))
					{
						DEBUG("s8DevType = %s,s8DevMac:%s\n", URMET_DevInfo.s8DevType,URMET_DevInfo.s8DevMac);
						rs_strcpy_s(urmet_DevInfo.s8DevType, sizeof(urmet_DevInfo.s8DevType), URMET_DevInfo.s8DevType);
						rs_strcpy_s(urmet_DevInfo.s8DevMac, sizeof(urmet_DevInfo.s8DevMac),  URMET_DevInfo.s8DevMac);
						rs_strcpy_s(urmet_DevInfo.s8RemoteIP, sizeof(urmet_DevInfo.s8RemoteIP),sUrmet2_cur_ser_IP);
						ret = URMET_UpdateDDNS(&urmet_DevInfo);
						DEBUG("ret = %d\n", ret);
						rs_strcpy_s(sUrmet2_ser_IP, sizeof(sUrmet2_ser_IP), sUrmet2_cur_ser_IP);
						rs_strcpy_s(sUrmet2_old_s8LcIP, sizeof(sUrmet2_old_s8LcIP), strIpAddr.c_srt());
						sUrmet2_old_MediaPort = urmet_DevInfo.u16MediaPort;
						sUrmet2_old_HttpPort = urmet_DevInfo.u16HttpPort;
					}
				}
			}
		}
	#endif
	#ifdef _SUPPORT_SPECOHTTP_
		else if(SPECO_DDNS == ddnsId)
		{
			IpcSysJsonPara::RtspParam_t Rtsp;
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, Rtsp);
			speco_ddns::input_parm DdnsParmInfo;
			RS_S8 pctmpBuf[36] = {0};
			rs_sprintf_s(pctmpBuf, sizeof(pctmpBuf), "%02X%02X%02X%02X%02X%02X",
								(pKeyParam->MacAddr[0] & 0xFF), (pKeyParam->MacAddr[1] & 0xFF), \
								(pKeyParam->MacAddr[2] & 0xFF), (pKeyParam->MacAddr[3] & 0xFF), \
								(pKeyParam->MacAddr[4] & 0xFF), (pKeyParam->MacAddr[5] & 0xFF));
		
			DdnsParmInfo.mac_addr = pctmpBuf;
			DdnsParmInfo.series = "IPC";
			DdnsParmInfo.model = "IPC";
			DdnsParmInfo.fw_version = pIpcJParmManage().getFuncSwitch()->AppVersion;		

			rs_memset_s(pctmpBuf, sizeof(pctmpBuf), 0, sizeof(pctmpBuf));
			if(Intf_UPnP::Instance()->checkExternPortVaild(RUSE_WEB_PORT))
			{
				RS_U8 u8Localip[4] = {0};
				GetIpAndNetMask(u8Localip, NULL, "eth0");
				rs_sprintf_s(pctmpBuf, sizeof(pctmpBuf), "59%03d", u8Localip[3]);
			}
			else
			{
				rs_sprintf_s(pctmpBuf, sizeof(pctmpBuf), "%d", pNetGenParam->WebPort);
			}
			DdnsParmInfo.web_port = pctmpBuf;

		    rs_memset_s(pctmpBuf, sizeof(pctmpBuf), 0, sizeof(pctmpBuf));
		    rs_sprintf_s(pctmpBuf, sizeof(pctmpBuf), "%d", Rtsp.RtspPort);
		    DdnsParmInfo.rtsp_port = pctmpBuf;
				
			rs_memset_s(pctmpBuf, sizeof(pctmpBuf), 0, sizeof(pctmpBuf));
	    	rs_sprintf_s(pctmpBuf, sizeof(pctmpBuf), "SPECO%02x%02x%02x", (pKeyParam->MacAddr[3] & 0xFF), \
	    							(pKeyParam->MacAddr[4] & 0xFF), (pKeyParam->MacAddr[5] & 0xFF));
	    	DdnsParmInfo.ddns_name = pctmpBuf;
		
			ret = -1;
			speco_ddns::init(DdnsParmInfo, std::bind(&FSpecoDdnsRet, std::placeholders::_1, &ret));
		
			for (int i = 0; i < 6000; i++)
			{
				if(ret != -1)
					break;
				
				usleep(10000);
			}		
		}
	#endif
	#ifdef _SUPPORT_LILINHTTP_
		else if(LILINDDNS == ddnsId)
		{
			ddns::lilin_ddns_param ldp;
			RS_S8 pctmpBuf[36] = {0};
			
			ldp.callback = lilin_ddns_callback;
			ldp.account = (char *)pDdnsParam->UserName;
			ldp.password = (char *)pDdnsParam->Password;
			ldp.hostname = (char *)pDdnsParam->HostName;
			rs_memset_s(pctmpBuf, sizeof(pctmpBuf), 0, sizeof(pctmpBuf));
			ldp.local_ip = pctmpBuf;
			if(pIpcJParmManage().getFuncSwitch()->UpnpEnable && pNetGenParam->UseUPNP)
			{
				ldp.extern_ip = Intf_UPnP::Instance()->checkExternIPAdrress();
				ldp.extern_port = Intf_UPnP::Instance()->checkExternWebPort();
			}
			ldp.is_cacert_pem = true;
		#if defined(_SDK_SC335X_16M_) 
			ldp.cacert_pem_path = "/plugs/335_file/setting/cacert.pem";
		#else
			ldp.cacert_pem_path = "/mnt/setting/cacert.pem";
		#endif
			ldp.time_out = 60;
			rs_memset_s(pctmpBuf, sizeof(pctmpBuf), 0, sizeof(pctmpBuf));
			rs_sprintf_s(pctmpBuf, sizeof(pctmpBuf), "%02X%02X%02X%02X%02X%02X",
								(pKeyParam->MacAddr[0] & 0xFF), (pKeyParam->MacAddr[1] & 0xFF), \
								(pKeyParam->MacAddr[2] & 0xFF), (pKeyParam->MacAddr[3] & 0xFF), \
								(pKeyParam->MacAddr[4] & 0xFF), (pKeyParam->MacAddr[5] & 0xFF));
		
			ldp.mac = pctmpBuf;

			ddns::lilin_ddns::up(ldp);
		}
	#endif
	#ifdef _SUPPORT_EVERFOCUS_HTTP_
		else if(EVERFOCUS_DDNS == ddnsId)
		{
			RS_S8 *pHostname = (RS_S8 *)pDdnsParam->HostName;
			RS_S8 s8MacAddr[36] = {0};					
			RS_S32 opt_encrypt = 1; // use encrypted procotol					
			RS_S32 http_port = pNetGenParam->WebPort;					
			rs_sprintf_s(s8MacAddr, sizeof(s8MacAddr), "%02X-%02X-%02X-%02X-%02X-%02X",
								(pKeyParam->MacAddr[0] & 0xFF), (pKeyParam->MacAddr[1] & 0xFF), \
								(pKeyParam->MacAddr[2] & 0xFF), (pKeyParam->MacAddr[3] & 0xFF), \
								(pKeyParam->MacAddr[4] & 0xFF), (pKeyParam->MacAddr[5] & 0xFF));
					
			DEBUG("EVER_focus:: hostname=%s,s8MacAddr=%s,http_port=%d\n",pHostname,s8MacAddr,http_port);	
			ret = EVER_focus::ef_ddns_client(http_port, s8MacAddr, pHostname, opt_encrypt); 	
			DEBUG("EVER_focus::ef_ddns_client ret = %d\n",ret);				
		}
	#endif
		else if(CHANGEIP == ddnsId)
		{
			ddns::changeip_ddns::changeip_ddns_para changeip;
			changeip.userid = (char *)pDdnsParam->UserName;
			changeip.password = (char *)pDdnsParam->Password;
			changeip.hostname = (char *)pDdnsParam->HostName;
			changeip.verify_file = CACERT_PATH;
			changeip.callback = changeip_callback;
			ddns::changeip_ddns::changeip_ddns_start(changeip);
			DEBUG("Ddns Update ddnsId[%d]!", ddnsId);
			sleep(5);
		}
		else if(NO_IP == ddnsId)
		{
			ddns_noip::noip_ddns_param noip;
			noip.username = (char *)pDdnsParam->UserName;
			noip.password = (char *)pDdnsParam->Password;
			noip.hostname = (char *)pDdnsParam->HostName;
			noip.callback = noip_callback;
			noip.time_out = 60;
			std::shared_ptr<ddns_noip::updater> s_ddns_noip = std::make_shared<ddns_noip::updater>(noip);
			s_ddns_noip->start();
			DEBUG("Ddns Update ddnsId[%d]!", ddnsId);
			sleep(5);
		}
		else
		{	
			DDNS_INFO_S DdnsInfo;
			RS_S8 HostName[128] = {0};
			RS_S8 companyname[64] = {0};
			RS_S8 *pHostname = (RS_S8 *)pDdnsParam->HostName;
			RS_S8 *pUsername = (RS_S8 *)pDdnsParam->UserName;
			RS_S8 *pPassword = (RS_S8 *)pDdnsParam->Password;

			if(strlen(pUsername) == 0 || strlen(pPassword) == 0)
			{
				m_retVal = -1;
				DEBUG("username or password is null!");
				return;
			}
			DdnsInfo.ddns_id 	= (DDNS_SERVER_ID)ddnsId;
			DdnsInfo.host_name 	= (RS_S8 *)HostName;
			DdnsInfo.user_name 	= (RS_S8 *)pDdnsParam->UserName;
			DdnsInfo.pass_wd 	= (RS_S8 *)pDdnsParam->Password;
			rs_strcpy_s(HostName, sizeof(HostName), pHostname);
			if( LOREXDDNS == ddnsId )
			{
				strcat_s(HostName, sizeof(HostName), ".lorexddns.net");
			}
			else if( SWANNDVR == ddnsId )
			{
				strcat_s(HostName, sizeof(HostName), ".swanndvr.net");
			}
			else if( FLIRDDNS== ddnsId )
			{
				strcat_s(HostName, sizeof(HostName), ".myddns-flir.com");
			}
			else if(LOOKMAN == ddnsId)
			{
				strcat_s(HostName,sizeof(HostName), ".lookddns.com");
			}
			else if(NIGHTOWLDVR == ddnsId)
			{
				strcat_s(HostName,sizeof(HostName), ".nightowldvr.com");
			}
			

			GetCustomerNameStr(companyname, pKeyParam->IECustom, sizeof(companyname));
			DdnsInfo.company_name = companyname;
			DdnsInfo.device_name = pKeyParam->DeviceName;
			DdnsInfo.fw_version = pIpcJParmManage().getFuncSwitch()->AppVersion;

			// ret = update_DDNS(&DdnsInfo);
		}
		if(CHANGEIP == ddnsId || NO_IP == ddnsId)
		{
			ret = ddns_state;
			m_retVal = ret;
		}
		else
		{
			m_retVal = ret;
		}


		DEBUG("ret = %d", ret);

		if(ret == 0)
		{
			DEBUG("Ddns Update Ok!");
		}
		else
		{
			DEBUG("Ddns Update Error!");
		}
	}
}

RS_VOID Ddns::DdnsThreadBody()
{
	prctl(PR_SET_NAME, (unsigned long)"DdnsThreadBody", 0,0,0);
	struct timespec timeout;
	struct timeval now;
	RS_S32  ddnsId = -1;
	RS_S32  updateinterval = -1;
	while(1)
	{
		const IpcSysJsonPara::DdnsParam_t* pDdnsParam = NULL;
		GetStructPtrM(pDdnsParam, IpcSysJsonPara::DdnsParam_t, IpcSysJsonPara::TYPE_NETWORK_DDNS);
		if(pDdnsParam->DdnsSwitch == SWITCH_OFF && !m_DdnsTestFlag)
		{
			mSleep(1000);
			continue;
		}
		pthread_mutex_lock(&m_ddnsLock);
		if (gettimeofday(&now, NULL) < 0)
		{
			perror("gettimeofday");
			mSleep(1000*2);
			continue;
		}

        if(m_DdnsTestFlag)
        {
            ddnsId	= m_DdnsInfo->ServerAddr[0];
        }
        else
        {
            ddnsId	= pDdnsParam->ServerAddr[0];
        }
		
		if(SECUREYE == ddnsId || URMETDDNS == ddnsId || PDVRDDNS == ddnsId || NO_IP == ddnsId || \
			 URMETDDNS2 == ddnsId || SPECO_DDNS == ddnsId)
		{
			updateinterval = DYNDNS_UPDATE_INTERVAL * 5;
		}
		else
		{
			updateinterval = DYNDNS_UPDATE_INTERVAL;
		}
		timeout.tv_sec = now.tv_sec + updateinterval * 60;
		timeout.tv_nsec = now.tv_usec * 1000;

		int retcode = 0;
		while(RS_FALSE == bUpdate && retcode != ETIMEDOUT )
		{
			retcode = pthread_cond_timedwait(&m_ddnsCond, &m_ddnsLock, &timeout);
		}

        if(m_DdnsTestFlag)
        {
            DdnsUpdate(m_DdnsInfo);
            m_DdnsTestFlag = RS_FALSE;
        }
        else
        {
            DdnsUpdate(pDdnsParam);
        }
		
		if(m_pCallBack)
		{
			m_pCallBack(m_retVal, m_pCallBackParam);
		}
		bUpdate = RS_FALSE;
		pthread_mutex_unlock(&m_ddnsLock);

		if(m_retVal == DYNDNS_ERR_badauth || m_retVal == DYNDNS_ERR_nohost)
		{
			continue;//break;
		}	
	}
}

RS_VOID Ddns::DdnsUpdate(ThreadRetValuePtr pFunc, RS_VOID* para)
{
	pthread_mutex_lock(&m_ddnsLock);
	bUpdate = RS_TRUE;
	m_pCallBack = pFunc;
	m_pCallBackParam = para;
	pthread_mutex_unlock(&m_ddnsLock);
	pthread_cond_signal(&m_ddnsCond);
}

