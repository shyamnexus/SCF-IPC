#include "wpa_supplicant.h"
#include "mainthread.h"
#include "netlib.h"
#include "check_net.h"
#include "cmder.h"

RsWpaCtrlAdapter* RsWpaCtrlAdapter::m_pInstance = NULL;
RsWpaCtrlAdapter *RsWpaCtrlAdapter::Instance()
{
    if(!m_pInstance)
    {
        m_pInstance = new RsWpaCtrlAdapter;
    }

    return m_pInstance;
}

#if defined(__PLATFORM_MTK_SSC327DE__)
#define NLWS_ETH_CONNECT_SUCCESS()
#define NLWS_ETH_CONNECT_FAILED()
#define NLWS_ETH_CONNECT_ERROR()
																					
#define NLWS_PPP_CONNECT_SUCCESS()
#define NLWS_PPP_CONNECT_FAILED()
#define NLWS_PPP_CONNECT_ERROR()
																					
#define NLWS_WLAN_CONNECT_SUCCESS()    IPC_HAL_GPIO_SetBit(0,0,0)     // green
#define NLWS_WLAN_CONNECT_FAILED()     IPC_HAL_GPIO_SetBit(0,0,1)
#define NLWS_WLAN_CONNECT_ERROR()      do{ \
										IPC_HAL_GPIO_SetBit(0,0,1); \
										mSleep(100); \
										IPC_HAL_GPIO_SetBit(0,0,0); \
										if(CHK_BIT(&RsWpaCtrlAdapter::Instance()->m_u8NetLightWorkStatus[0], NLWS_WLAN_STATUS)) \
										{ \
											CObjectLock objLock(&RsWpaCtrlAdapter::Instance()->m_cLightStatustLock); \
											CLR_BIT(&RsWpaCtrlAdapter::Instance()->m_u8NetLightWorkStatus[0], NLWS_WLAN_STATUS); \
										} \
										}while(0)
#else
#define NLWS_ETH_CONNECT_SUCCESS()
#define NLWS_ETH_CONNECT_FAILED()
#define NLWS_ETH_CONNECT_ERROR()

#define NLWS_PPP_CONNECT_SUCCESS()
#define NLWS_PPP_CONNECT_FAILED()
#define NLWS_PPP_CONNECT_ERROR()

#define NLWS_WLAN_CONNECT_SUCCESS()
#define NLWS_WLAN_CONNECT_FAILED()
#define NLWS_WLAN_CONNECT_ERROR()
#endif

static RS_VOID *CheckNetLightThreadBody(RS_VOID* pvin)
{
	prctl(PR_SET_NAME, (unsigned long)"CheckNetLightThreadBody", 0,0,0);
	RsWpaCtrlAdapter* pCRsWpaCtlAdapter = (RsWpaCtrlAdapter *)pvin;

	sleep(10);

    while(1)
	{
        if(CHK_BIT(&pCRsWpaCtlAdapter->m_u8NetLightWorkStatus[0], NLWS_ETH_CONNECT))
        {
            if(CHK_BIT(&pCRsWpaCtlAdapter->m_u8NetLightWorkStatus[0], NLWS_ETH_ERROR))
            {
                NLWS_ETH_CONNECT_ERROR();
            }
            else if(!CHK_BIT(&pCRsWpaCtlAdapter->m_u8NetLightWorkStatus[0], NLWS_ETH_STATUS))
            {
                NLWS_ETH_CONNECT_SUCCESS();
                CObjectLock objLock(&pCRsWpaCtlAdapter->m_cLightStatustLock);
                SET_BIT(&pCRsWpaCtlAdapter->m_u8NetLightWorkStatus[0], NLWS_ETH_STATUS);
            }
        }
        else if(CHK_BIT(&pCRsWpaCtlAdapter->m_u8NetLightWorkStatus[0], NLWS_ETH_STATUS))
        {
            NLWS_ETH_CONNECT_FAILED();
            CObjectLock objLock(&pCRsWpaCtlAdapter->m_cLightStatustLock);
            CLR_BIT(&pCRsWpaCtlAdapter->m_u8NetLightWorkStatus[0], NLWS_ETH_STATUS);
        }

        if(CHK_BIT(&pCRsWpaCtlAdapter->m_u8NetLightWorkStatus[0], NLWS_PPP_CONNECT))
        {
            if(CHK_BIT(&pCRsWpaCtlAdapter->m_u8NetLightWorkStatus[0], NLWS_PPP_ERROR))
            {
                NLWS_PPP_CONNECT_ERROR();
            }
            else if(!CHK_BIT(&pCRsWpaCtlAdapter->m_u8NetLightWorkStatus[0], NLWS_PPP_STATUS))
            {
                NLWS_PPP_CONNECT_SUCCESS();
                CObjectLock objLock(&pCRsWpaCtlAdapter->m_cLightStatustLock);
                SET_BIT(&pCRsWpaCtlAdapter->m_u8NetLightWorkStatus[0], NLWS_PPP_STATUS);
            }
        }
        else if(CHK_BIT(&pCRsWpaCtlAdapter->m_u8NetLightWorkStatus[0], NLWS_PPP_STATUS))
        {
            NLWS_PPP_CONNECT_FAILED();
            CObjectLock objLock(&pCRsWpaCtlAdapter->m_cLightStatustLock);
            CLR_BIT(&pCRsWpaCtlAdapter->m_u8NetLightWorkStatus[0], NLWS_PPP_STATUS);
        }

        if(CHK_BIT(&pCRsWpaCtlAdapter->m_u8NetLightWorkStatus[0], NLWS_WLAN_CONNECT))
        {
            if(CHK_BIT(&pCRsWpaCtlAdapter->m_u8NetLightWorkStatus[0], NLWS_WLAN_ERROR))
            {
                NLWS_WLAN_CONNECT_ERROR();
            }
            else if(!CHK_BIT(&pCRsWpaCtlAdapter->m_u8NetLightWorkStatus[0], NLWS_WLAN_STATUS))
            {
                NLWS_WLAN_CONNECT_SUCCESS();
                CObjectLock objLock(&pCRsWpaCtlAdapter->m_cLightStatustLock);
                SET_BIT(&pCRsWpaCtlAdapter->m_u8NetLightWorkStatus[0], NLWS_WLAN_STATUS);
            }
        }
        else if(CHK_BIT(&pCRsWpaCtlAdapter->m_u8NetLightWorkStatus[0], NLWS_WLAN_STATUS))
        {
            NLWS_WLAN_CONNECT_FAILED();
            CObjectLock objLock(&pCRsWpaCtlAdapter->m_cLightStatustLock);
            CLR_BIT(&pCRsWpaCtlAdapter->m_u8NetLightWorkStatus[0], NLWS_WLAN_STATUS);
        }
        mSleep(100);
	}

	return NULL;
}

#if defined(__PLATFORM_MTK_SSC327DE__)
#define OPEN_ALARM_LIGHT()    IPC_HAL_GPIO_SetBit(1,0,0)      // red
#define CLOSE_ALARM_LIGHT()   IPC_HAL_GPIO_SetBit(1,0,1)
#else
#define OPEN_ALARM_LIGHT()
#define CLOSE_ALARM_LIGHT()
#endif
static RS_VOID *CheckAlarmLightThreadBody(RS_VOID* pvin)
{
	prctl(PR_SET_NAME, (unsigned long)"CheckAlarmLightThreadBody", 0,0,0);
    //MainThread* pCMainThread = (MainThread *)pvin;

    sleep(10);

    while(1)
    {
		if(AlarmManage::Instance()->CheckInAlarm(ALARM_MOTION) ||
            AlarmManage::Instance()->CheckInAlarm(ALARM_MOTION_PIR))
		{
			for(RS_S32 i = 0; i < 2; i++)
			{
                OPEN_ALARM_LIGHT();
				usleep(300000);
				CLOSE_ALARM_LIGHT();
				usleep(300000);
			}
		}
		else
		{
			sleep(2);
			continue;
		}
	}

    return NULL;
}
#define REMOTE_WIFI_CONNECT_SUCCESS()   do{ \
                                            if(0 == MainThread::Instance()->m_stRemoteWifiStatus.RetVal) \
                                            { \
                                                CObjectLock objLock(&MainThread::Instance()->m_cRemoteWifiStatustLock); \
                                                MainThread::Instance()->m_stRemoteWifiStatus.RetVal = 1; \
                                            } \
                                        }while(0)

#define REMOTE_WIFI_CONNECT_FALIED()    do{ \
                                            if(1 == MainThread::Instance()->m_stRemoteWifiStatus.RetVal) \
                                            { \
                                                CObjectLock objLock(&MainThread::Instance()->m_cRemoteWifiStatustLock); \
                                                MainThread::Instance()->m_stRemoteWifiStatus.RetVal = 0; \
                                            } \
                                            if(CheckNet::Instance()->GetWlanIpConflictStatus() != 0) \
                                            { \
                                                MainThread::Instance()->m_pCRsWpaCtrlAdapter->StopWpaModule(); \
                                            } \
                                        }while(0)

static RS_VOID *CheckWirelessLinkState(RS_VOID* pvin)
{
	prctl(PR_SET_NAME, (unsigned long)"CheckWirelessLinkState");

	MainThread* pCMainThead = (MainThread*)pvin;

    while(1)
    {    
		//const IpcSysJsonPara::NewWifiParam_t* pstWifiParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewWifiParam_t>(IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
		const IpcSysJsonPara::NewWifiParam_t* pstWifiParam = NULL;
		GetStructPtrM(pstWifiParam, IpcSysJsonPara::NewWifiParam_t, IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
		//const IpcSysJsonPara::NetGeneralParam_t* pstNetGeneral = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
		const IpcSysJsonPara::NetGeneralParam_t* pstNetGeneral = NULL;
		GetStructPtrM(pstNetGeneral, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
		
        if(RS_FALSE == pCMainThead->m_pCRsWpaCtrlAdapter->CheckWpaWorkStatus())
        {
#if 0
            DEBUG("\e[1;31m GetWpaModeInitStatus<%d> GetWifiInitStatus<%d> GetWpaCtrlPtr<%p>\e[0m", \
                pCMainThead->m_pCRsWpaCtrlAdapter->GetWpaModeInitStatus(), \
                pCMainThead->m_pCRsWpaCtrlAdapter->GetWifiInitStatus(), \
                pCMainThead->m_pCRsWpaCtrlAdapter->GetWpaCtrlPtr());
#endif
            if(pCMainThead->m_pCRsWpaCtrlAdapter->GetWpaModeInitStatus() && \
                pCMainThead->m_pCRsWpaCtrlAdapter->GetWifiInitStatus() && (pstWifiParam->wifiSwitch == 1) && \
                (NULL != pCMainThead->m_pCRsWpaCtrlAdapter->GetWpaCtrlPtr()))
            {

				RS_S32 status = pCMainThead->m_pCRsWpaCtrlAdapter->GetWifiStationStatu();
				if(status == 1 /*&& (CheckNet::Instance()->GetWlanIpConflictStatus() == 0)*/)
                {                      
                    REMOTE_WIFI_CONNECT_SUCCESS();
                }
                else
                {
                    REMOTE_WIFI_CONNECT_FALIED();
                }
            }
            else
            {
                REMOTE_WIFI_CONNECT_FALIED();
            }

            if(1 == MainThread::Instance()->m_stRemoteWifiStatus.RetVal)
            {
            	RS_S8 s8Msg[512] = {0};
				
			#if defined(_UI_5_0_)
                if(CHK_BIT_UNINT(&pstNetGeneral->NetworkMode, PPPOE))
            #else
                if(pstNetGeneral->NetworkMode == PPPOE)        
            #endif
                {
                    RS_U8 u8GateWay[4] = {0};
                    if(-1 != GetGateWayFromFile(u8GateWay, "wlan0"))
                    {
                        RS_S8 u8GateWayStr[32] = {0};
                        rs_sprintf_s(u8GateWayStr, sizeof(u8GateWayStr), "%u.%u.%u.%u", u8GateWay[0], u8GateWay[1], u8GateWay[2], u8GateWay[3]);
                        rs_sprintf_s(s8Msg,  sizeof(s8Msg), "%s/route del default gw %s", SYS_SBIN_PATH, u8GateWayStr);
                        Cmder::system(s8Msg);
                    }
                }
            }
        }

        sleep(90);
    }
	
	return NULL;
}

RsWpaCtrlAdapter::RsWpaCtrlAdapter()
{
    m_pstWpaCtrl = NULL;
    m_pstWifiRouterList = NULL;
    m_s32WifiRouterNum = 0;
    m_s32WifiIndex = 0;
    m_s32WifiNetLight = 0;
    rs_memset_s(m_u8WifiIPAddr, sizeof(m_u8WifiIPAddr), 0, sizeof(m_u8WifiIPAddr));
    rs_memset_s(m_u8NetLightWorkStatus, sizeof(m_u8NetLightWorkStatus), 0, sizeof(m_u8NetLightWorkStatus));
    m_isInitWpaMode = RS_FALSE;
    m_isInitAPMode = RS_FALSE;
    m_isInitWifi = RS_FALSE;
    m_isWifiConnecting = RS_FALSE;
    m_isWifiScanning = RS_FALSE;
    m_isQrCoreChecking = RS_FALSE;
	m_isNetLighRuning = RS_TRUE;

    CreateDetachedThread(CheckNetLightThreadBody, this);
    CreateDetachedThread(CheckAlarmLightThreadBody, MainThread::Instance());
    CreateDetachedThread(CheckWirelessLinkState, MainThread::Instance());
}

RsWpaCtrlAdapter::~RsWpaCtrlAdapter()
{
    if(m_pstWpaCtrl != NULL)
    {
        wpa_ctrl_close(m_pstWpaCtrl);
        m_pstWpaCtrl = NULL;
    }
    if(m_pstWifiRouterList != NULL)
    {
        delete[] m_pstWifiRouterList;
        m_pstWifiRouterList = NULL;
    }
}

static RS_BOOL GetWirelessDriverLinkState()
{
	const RS_S8 *intf_name = "wlan0";

	RS_S32 s32Fd;
	struct ifreq stIfrq;

	if((s32Fd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
	{
		DEBUG("socket:%s", strerror(errno));
		return RS_FALSE;
	}

	rs_memset_s(&stIfrq, sizeof(stIfrq), 0, sizeof(stIfrq));
	rs_strncpy_s(stIfrq.ifr_name, IFNAMSIZ, intf_name, IFNAMSIZ-1);
	stIfrq.ifr_name[IFNAMSIZ-1] = '\0';
	if (ioctl(s32Fd, SIOCGIFINDEX, &stIfrq) != 0)
	{
		DEBUG("socket:%s", strerror(errno));
		close(s32Fd);
		return RS_FALSE;
	}

	if (ioctl(s32Fd, SIOCGIFFLAGS, &stIfrq) != 0) {
		DEBUG("socket:%s", strerror(errno));
		close(s32Fd);
		return RS_FALSE;
	}

	close(s32Fd);

	return RS_TRUE;
}

RS_BOOL RsWpaCtrlAdapter::InitWifiDrive()
{
    return RS_TRUE;
}

RS_VOID RsWpaCtrlAdapter::ConfigWifi()
{
    MainThread *pCMainThead = MainThread::Instance();
	//const IpcSysJsonPara::KeyParam_t* pstKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
	const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
	GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
	//const IpcSysJsonPara::NewWifiParam_t* pstWifiParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewWifiParam_t>(IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
	const IpcSysJsonPara::NewWifiParam_t* pstWifiParam = NULL;
	GetStructPtrM(pstWifiParam, IpcSysJsonPara::NewWifiParam_t, IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);

	RS_S8 s8Cmd[128] = {0};
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cp -far /mnt/rtl_hostapd_2G.conf /tmp");
	Cmder::system(s8Cmd);

#ifdef _SUPPORT_NETWORK_P2PPUSH_
	//const IpcSysJsonPara::P2PParam_t* pstP2pParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::P2PParam_t>(IpcSysJsonPara::TYPE_NETWORK_P2P);
	const IpcSysJsonPara::P2PParam_t* pstP2pParam = NULL;
	GetStructPtrM(pstP2pParam, IpcSysJsonPara::P2PParam_t, IpcSysJsonPara::TYPE_NETWORK_P2P);
    if((pCMainThead->GetP2pType(const_cast<IpcSysJsonPara::P2PParam_t *>(pstP2pParam)) != 0) && (strlen(pstP2pParam->Uid) != 0))
    {
        rs_memset_s(s8Cmd, 128, 0, 128);
    	rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "echo ssid=CARD_%s >> /tmp/rtl_hostapd_2G.conf", (P2P_RST_TUTK == pCMainThead->GetP2pType()) ? (pstP2pParam->Uid + 3) : pstP2pParam->Uid);  
    	Cmder::system(s8Cmd);

        rs_memset_s(s8Cmd, 128, 0, 128);
    	rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "echo wpa_passphrase=%s >>	/tmp/rtl_hostapd_2G.conf", (P2P_RST_TUTK == pCMainThead->GetP2pType()) ? (pstP2pParam->Uid + 3) : pstP2pParam->Uid);
    	Cmder::system(s8Cmd);
    }
    else
#endif
    {
	    rs_memset_s(s8Cmd, 128, 0, 128);
		rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "echo ssid=CARD_%s >> /tmp/rtl_hostapd_2G.conf", pstKeyParam->ProductType + 3);
		Cmder::system(s8Cmd);

	    rs_memset_s(s8Cmd, 128, 0, 128);		
		rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "echo wpa_passphrase=%s >> /tmp/rtl_hostapd_2G.conf", pstKeyParam->ProductType + 3);
		Cmder::system(s8Cmd);
	}

	 
    RS_BOOL isDeivceOK = GetWirelessDriverLinkState();

	if(isDeivceOK && m_isInitWifi == RS_FALSE)
	{
		if((pstWifiParam->wifiSwitch == 0) || (strlen(pstWifiParam->ssid) == 0))
		{
          	StartWpaModule(RS_TRUE);
		}
		else 
        {
        	if(strlen(pstWifiParam->pwd) != 0)
        	{
        		Connect(pstWifiParam->ssid, pstWifiParam->pwd, "WPA-PSK", m_isInitWifi);
        	}
        	else
        	{
        		Connect(pstWifiParam->ssid, pstWifiParam->pwd, "NONE", m_isInitWifi);
        	}
        }
	}

    CObjectLock objLock(&m_cLightStatustLock);
    SET_BIT(&m_u8NetLightWorkStatus[0], NLWS_WLAN_CONNECT);

    return;
}

static RS_S32 isDecCharacter(RS_U8 u8hex)
{
    if((u8hex >= '0') && (u8hex <= '9'))
    {
        return (u8hex - '0');
    }

    return -1;
}

static RS_S32 convertDecStringToValue(const RS_S8 *cps8in, RS_S32 *ps32out)
{
    if(cps8in && ps32out)
    {
        RS_U32 index = 0;
        RS_S32 temp;

        *ps32out = 0;
        while((temp = isDecCharacter(cps8in[index])) >= 0)
        {
            *ps32out = *ps32out * 10 + temp;
            index ++;
        }

        if(strlen(cps8in) == index)
        {
            return 0;
        }
    }

    return -1;
}

static RS_VOID analysisRouterList(RS_S8 *ps8Src, Routpeat_t *pstDest, RS_S32 & s32Num)
{
    if(!ps8Src || !pstDest)
    {
        return;
    }

    const RS_S8 cs8SegCha[] = "\n";
    RS_S32 s32Index = 0;
    RS_S8 *ps8Str1 = NULL, *ps8Str2 = NULL, *ps8Str3 = NULL;
    RS_BOOL isEapCah = RS_FALSE;
    RS_S8 s8SSCha[64][128];
    RS_S32 s32SSChaNum = 0;
    rs_memset_s(s8SSCha, 64*128, 0, 64*128);

    ps8Str1 = strtok(ps8Src, cs8SegCha);

    while(NULL != ps8Str1)
    {
        isEapCah = RS_FALSE;
        RS_S32 s32Key = 0;
        ps8Str3 = ps8Str1;

        do
        {
            ps8Str2 = strchr(ps8Str3, '\t');
            switch(s32Key)
            {
                case 4:
                {
                    RS_S8 s8Value[128] = {0};
                    rs_memcpy_s(s8Value, sizeof(s8Value), ps8Str3, strlen(ps8Str3));

                     
                    if((strlen(s8Value) == 0) || (strstr(s8Value, "\\x00") != NULL) || (strstr(s8Value, "\\x") != NULL))
                    {
                        isEapCah = RS_TRUE;
                    }
                    else
                    {
                        RS_S32 i = 0;
                        for(; i < s32SSChaNum; i++)
                        {
                            if(0 == strcmp(s8SSCha[i], s8Value))
                            {
                                break;
                            }
                        }

                        if(i == s32SSChaNum)
                        {
                            rs_memcpy_s(s8SSCha[i], sizeof(s8SSCha[i]), s8Value, 128);
                            s32SSChaNum++;
                        }
                        else
                        {
                            isEapCah = RS_TRUE;
                        }
                        
                    }
                }
                    break;
                default:
                    break;
            }

            if(s32Key == 4)
            {
                ps8Str3 = NULL;
                break;
            }
            else
            {
                s32Key++;
                ps8Str3 = ps8Str2 + 1;
            }
        }while((NULL != ps8Str2) || (NULL != ps8Str3));

        if(isEapCah)
        {
            s32Num--;
            ps8Str1 = strtok(NULL, cs8SegCha);
            if(s32Index >= s32Num)
            {
                break;
            }
            continue;
        }

        s32Key= 0;
        do
        {
            ps8Str2 = strchr(ps8Str1, '\t');
            switch(s32Key)
            {
                case 0:
                {
                    rs_memcpy_s(pstDest[s32Index].mac, sizeof(pstDest[s32Index].mac), ps8Str1, ps8Str2 - ps8Str1);
                }
                    break;
                case 2:
                {
                    RS_S8 s8Value[16] = {0};
                    rs_memcpy_s(s8Value, sizeof(s8Value), ps8Str1, ps8Str2 - ps8Str1);
                    RS_S32 s32Rssi = -1;
                    s32Rssi = atoi(s8Value);
                    switch(4 * (s32Rssi + 120) / 45)
                    {
                        case 0:
                        {
                            pstDest[s32Index].rssi = 70;
                        }
                            break;
                        case 1:
                        {
                            pstDest[s32Index].rssi = 60;
                        }
                            break;                           
                        case 2:
                        {
                            pstDest[s32Index].rssi = 50;
                        }
                            break;
                        case 3:
                        {
                            pstDest[s32Index].rssi = 40;
                        }
                            break;
                        case 4:
                        default:
                        {
                            pstDest[s32Index].rssi = 30;
                        }
                            break;
                    }
                }
                    break;
                case 3:
                {
                    rs_memcpy_s(pstDest[s32Index].security, sizeof(pstDest[s32Index].security), ps8Str1, ps8Str2 - ps8Str1);
                }
                    break;
                case 4:
                {
                    rs_memcpy_s(pstDest[s32Index].ssid, sizeof(pstDest[s32Index].ssid), ps8Str1, strlen(ps8Str1));
                }
                    break;
                case 1:
                default:
                    break;
            }

            if(s32Key == 4)
            {
                ps8Str1 = NULL;
                break;
            }
            else
            {
                s32Key++;
                ps8Str1 = ps8Str2 + 1;
            }
        }while((NULL != ps8Str2) || (NULL != ps8Str1));
#if 0
        DEBUG("\e[1;31m No.%d --> mac<%s> rssi<%d> security<%s> ssid<%s> \e[0m", s32Index, \
                            pstDest[s32Index].mac, pstDest[s32Index].rssi, pstDest[s32Index].security, pstDest[s32Index].ssid);
#endif
        s32Index++;
        ps8Str1 = strtok(NULL, cs8SegCha);
        if(s32Index >= s32Num)  break;
    }
}

RS_S32 RsWpaCtrlAdapter::Connect(const RS_S8 *pstSSID, const RS_S8 *pstPassword, const RS_S8* pstMode, RS_BOOL isInit)
{
	RS_S8 s8Cmd[128] = {0};
	DEBUG("recive:<ENCMODE>%s, <SSID >%s, <PW>%s", pstMode, pstSSID, pstPassword);
    if(isInit == RS_FALSE)
    {
	    sleep(1);
        StartWpaModule(RS_FALSE);	//sta
    }
    else
    {
        m_isInitWpaMode = RS_TRUE;
    }

    m_isQrCoreChecking = RS_FALSE;

	//const IpcSysJsonPara::NewWifiParam_t* pstWifi = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewWifiParam_t>(IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
	const IpcSysJsonPara::NewWifiParam_t* pstWifi = NULL;
	GetStructPtrM(pstWifi, IpcSysJsonPara::NewWifiParam_t, IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
	//const IpcSysJsonPara::NetGeneralParam_t* pstNetGeneral = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
	const IpcSysJsonPara::NetGeneralParam_t* pstNetGeneral = NULL;
	GetStructPtrM(pstNetGeneral, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);

    if(0 == strlen(pstWifi->ssid))
    {
        IpcSysJsonPara::NewWifiParam_t stWifiParam = {0};
        rs_strcpy_s(stWifiParam.ssid, sizeof(stWifiParam.ssid), pstSSID);
        rs_strcpy_s(stWifiParam.pwd, sizeof(stWifiParam.pwd), pstPassword);

        if(!strcmp(pstMode, "WPA-PSK") || !strcmp(pstMode, "WPA_PSK") || !strcmp(pstMode, "WPAPSK"))
        {
            stWifiParam.encryptType = 2;
        }
        else if(!strcmp(pstMode, "WPA2-PSK") || !strcmp(pstMode, "WPA2_PSK") || !strcmp(pstMode, "WPA2PSK"))
        {
            stWifiParam.encryptType = 3;
        }
        else if(!strcmp(pstMode, "NONE"))
        {
            stWifiParam.encryptType = 0;
        }
        else
        {
            DEBUG("No support WifiEncryptType :%s, <SSID >%s, <PW>%s", pstMode, pstSSID, pstPassword);
            return RS_FALSE;
        }

        stWifiParam.wifiSwitch = 1;
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, stWifiParam, true); 
    }

    if(isInit == RS_FALSE)
    {
		InitWifiRouterStation();
	}
    else
    {
        Routpeat_t stRoutpeat = {0};
        rs_strcpy_s(stRoutpeat.ssid, sizeof(stRoutpeat.ssid), pstSSID);
        rs_strcpy_s(stRoutpeat.pskValue, sizeof(stRoutpeat.pskValue), pstPassword);
        InitWifiRouterStation(&stRoutpeat);
    }

	m_isQrCoreChecking = RS_TRUE;

	if(m_pstWifiRouterList != NULL)
	{
		delete[] m_pstWifiRouterList;
		m_pstWifiRouterList= NULL;
	}

    sleep(1);
#if 0
    if(1 == MainThread::Instance()->m_stRemoteWifiStatus.RetVal)
    {

#if defined(_UI_5_0_)
        if(CHK_BIT_UNINT(&pstNetGeneral->NetworkMode, PPPOE))
        #else
        if(pstNetGeneral->NetworkMode == PPPOE)        
        #endif
        {
            RS_U8 u8GateWay[4] = {0};
            if(-1 != GetGateWayFromFile(u8GateWay, "wlan0"))
            {
            	rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
                RS_S8 u8GateWayStr[32] = {0};
                rs_sprintf_s(u8GateWayStr, sizeof(u8GateWayStr), "%u.%u.%u.%u", u8GateWay[0], u8GateWay[1], u8GateWay[2], u8GateWay[3]);
                rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/route del default gw %s", SYS_SBIN_PATH, u8GateWayStr);
                Cmder::system(s8Cmd);
            }
        }
    }
#else
	if(1 == MainThread::Instance()->m_stRemoteWifiStatus.RetVal)
    {
		RS_U8 u8GateWay[4] = {0};
        if(-1 != GetGateWayFromFile(u8GateWay, "wlan0"))
        {
        	rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
        	rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "echo nameserver  %d.%d.%d.%d  >  /etc/resolv.conf", u8GateWay[0], u8GateWay[1], \
                                                                                u8GateWay[2], u8GateWay[3]);
            Cmder::system(s8Cmd);
		#if defined(_UI_5_0_)
	        if(CHK_BIT_UNINT(&pstNetGeneral->NetworkMode, PPPOE))
		#else
	        if(pstNetGeneral->NetworkMode == PPPOE)
		#endif
	        {
	        	rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
	            RS_S8 u8GateWayStr[32] = {0};
	            rs_sprintf_s(u8GateWayStr, sizeof(u8GateWayStr), "%u.%u.%u.%u", u8GateWay[0], u8GateWay[1], u8GateWay[2], u8GateWay[3]);
	            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/route del default gw %s", SYS_SBIN_PATH, u8GateWayStr);
	            Cmder::system(s8Cmd);
	        }
        }
    }
#endif

#if defined(__PLATFORM_MTK_SSC327DE__)
    if(1 == MainThread::Instance()->m_stRemoteWifiStatus.RetVal && pstWifi->isOnlineAPconnect != RS_TRUE)
    {
		RS_U8 u8IpAddr [4] = {0};
		RS_U8 u8NetMask [4] = {0};
		RS_U8 u8NetAddr [4] = {0};
		RS_U8 num = 0;
		while(-1 != GetIpAndNetMask(u8IpAddr, u8NetMask, "eth0") && num++ < 3)
		{
			RS_S8 u8NetMaskStr[32] = {0};
			RS_S8 u8NetAddrStr[32] = {0};
			for(int i = 0;i < 4; i++)
			{
				u8NetAddr[i] = u8IpAddr[i] & u8NetMask[i];
			}
			rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
			rs_sprintf_s(u8NetAddrStr, sizeof(u8NetAddrStr), "%u.%u.%u.%u", u8NetAddr[0], u8NetAddr[1], u8NetAddr[2], u8NetAddr[3]);
			rs_sprintf_s(u8NetMaskStr, sizeof(u8NetMaskStr), "%u.%u.%u.%u", u8NetMask[0], u8NetMask[1], u8NetMask[2], u8NetMask[3]);
			DEBUG("\033[1;31;40m<%s>(%d)====u8NetAddrStr:%s  u8NetMaskStr:%s \033[0m\n", __func__, __LINE__,u8NetAddrStr,u8NetMaskStr);
			rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/route del -net %s netmask %s dev eth0", SYS_SBIN_PATH, u8NetAddrStr, u8NetMaskStr);
			DEBUG("\033[1;31;40m<%s>(%d)====cmd: %s \033[0m\n", __func__, __LINE__,s8Cmd);
			Cmder::system(s8Cmd);
		}
	}
#endif

	if(pstWifi->netMode == WIRELESS_STATIC)
	{
		rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
		Cmder::system("killall -9 udhcpc");
		rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig wlan0 %d.%d.%d.%d netmask %d.%d.%d.%d", SYS_SBIN_PATH,pstWifi->ip[0],pstWifi->ip[1],pstWifi->ip[2],pstWifi->ip[3],
			pstWifi->netmask[0],pstWifi->netmask[1],pstWifi->netmask[2],pstWifi->netmask[3]);
		Cmder::system(s8Cmd);

		{
			RS_S8 u8NetAddrStr[32] = {0};
			rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
			rs_sprintf_s(u8NetAddrStr, sizeof(u8NetAddrStr), "%u.%u.%u.%u", pstWifi->gateway[0], pstWifi->gateway[1], pstWifi->gateway[2], pstWifi->gateway[3]);
			rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/route add default gw %s dev wlan0 ", SYS_SBIN_PATH, u8NetAddrStr);
			Cmder::system(s8Cmd);
		}
	}
	CheckNet::Instance()->m_CheckNetState = CONNECTING_WIFI;
    return RS_TRUE;
}

RS_S32 RsWpaCtrlAdapter::InitWifiRouterStation(RS_VOID* pvin)
{
	DEBUG("OK");

    MainThread* pCMainThread = MainThread::Instance();
	//const IpcSysJsonPara::NewWifiParam_t* pstWifi = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NewWifiParam_t>(IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
	//const IpcSysJsonPara::NetGeneralParam_t* pstNetGeneralParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
	const IpcSysJsonPara::NewWifiParam_t* pstWifi = NULL;
	GetStructPtrM(pstWifi, IpcSysJsonPara::NewWifiParam_t, IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
	const IpcSysJsonPara::NetGeneralParam_t* pstNetGeneralParam = NULL;
	GetStructPtrM(pstNetGeneralParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);

    RS_S8 s8Cmd[128] = {0};
    RS_S8* ps8Msg = new RS_S8[2048];
    RS_S8* ps8Pos = NULL;
    RS_S32 s32RetValue = -1;
    size_t stSize = 2048;

	Routpeat_t stRoutPeat;
	rs_memset_s(&stRoutPeat, sizeof(Routpeat_t), 0, sizeof(Routpeat_t));

	Routpeat_t* pstRoutPeat = (Routpeat_t*)pvin;
    if(pstRoutPeat != NULL)
    {
        if((0 == strlen(pstRoutPeat->ssid)) || (8 > strlen(pstRoutPeat->pskValue)))
        {
            return 0;
        }

        rs_memcpy_s(stRoutPeat.ssid, sizeof(stRoutPeat.ssid), pstRoutPeat->ssid, sizeof(stRoutPeat.ssid));
        rs_memcpy_s(stRoutPeat.pskValue, sizeof(stRoutPeat.pskValue), pstRoutPeat->pskValue, sizeof(stRoutPeat.pskValue));
    }
    else
    {
    	rs_memcpy_s(stRoutPeat.ssid, sizeof(stRoutPeat.ssid), pstWifi->ssid, strlen(pstWifi->ssid) + 1);
    	rs_memcpy_s(stRoutPeat.pskValue, sizeof(stRoutPeat.pskValue), pstWifi->pwd, sizeof(stRoutPeat.pskValue));
    }

    m_isWifiConnecting = RS_TRUE;

    if(RS_FALSE == pCMainThread->m_isWifiConfigJoin)
    {
        GetWifiRouterStation();
        sleep(1);
    }

    pCMainThread->m_isWifiConfigJoin = RS_FALSE;
    s32RetValue = SetWifiRouterStation(stRoutPeat);
    sleep(1);

    if(0 == s32RetValue)
    {
        Cmder::system("killall -9 udhcpc");
        rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
#if defined(__PLATFORM_MTK_SSC327DE__)
		rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/udhcpc -i wlan0 -s /mnt/udhcpc.script &", SYS_SBIN_PATH);

#else
		rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/udhcpc -i wlan0 &", SYS_SBIN_PATH);
#endif
		Cmder::system(s8Cmd);
		usleep(1000);


#if defined(_UI_5_0_)
        if(CHK_BIT_UNINT(&pstNetGeneralParam->NetworkMode, DHCP))
#else
        if(pstNetGeneralParam->NetworkMode == DHCP)        
#endif
        {
            rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
        	#if defined(__PLATFORM_MTK_SSC335X__) || defined(__PLATFORM_MTK_SSC327DE__)
        	rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/udhcpc -i eth0 -s /etc/init.d/udhcpc.script &", SYS_SBIN_PATH);
        	#else
        	rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/udhcpc -i eth0 -s /mnt/udhcpc.script &", SYS_SBIN_PATH);
        	#endif
            Cmder::system(s8Cmd);
        }

        if(pstRoutPeat == NULL)
        {
            rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "echo nameserver  %d.%d.%d.%d  >  /etc/resolv.conf", pstNetGeneralParam->Dns1[0], pstNetGeneralParam->Dns1[1], \
                                                                                pstNetGeneralParam->Dns1[2], pstNetGeneralParam->Dns1[3]);
            Cmder::system(s8Cmd);
        }
        else
        {
            m_isInitWpaMode = RS_TRUE;

    		IpcSysJsonPara::NewWifiParam_t stWifi;
    		IpcSysJsonPara::NetGeneralParam_t stNetGeneralParam;
    		
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, stWifi);
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, stNetGeneralParam);
    		rs_memcpy_s(stWifi.ssid, sizeof(stWifi.ssid), stRoutPeat.ssid, sizeof(stWifi.ssid));
    		rs_memcpy_s(stWifi.pwd, sizeof(stWifi.pwd), stRoutPeat.pskValue, sizeof(stRoutPeat.pskValue));
    		stWifi.wifiSwitch = 1;
		#if defined(_UI_5_0_)
    		SET_BIT_UNINT(&stNetGeneralParam.NetworkMode, WIFI);
    	#else
    		stNetGeneralParam.NetworkMode = WIFI;
        #endif
    		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, stWifi, false);
    		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, stNetGeneralParam, true);
        }

        if(m_pstWpaCtrl == NULL)
        {
            RS_S8 s8Path[MAX_FILE_NAME_LEN] = {0};
            rs_sprintf_s(s8Path, sizeof(s8Path), "%s/wlan0", CONFIG_CTRL_IFACE_DIR);
            m_pstWpaCtrl = wpa_ctrl_open(s8Path);
            if(m_pstWpaCtrl == NULL)
            {
                DEBUG("wpa_ctrl_open(%s) failed ...", s8Path);
                s32RetValue = -2;
                goto RETURN_POS;
            }
        }

        for(RS_S32 i = 0; i < 3; i++)
        {
            stSize = 2048;
            rs_memset_s(ps8Msg, 2048, 0, 2048);
            wpa_ctrl_request(m_pstWpaCtrl, "STATUS", strlen("STATUS"), ps8Msg, &stSize);
            ps8Pos = strstr(ps8Msg, "wpa_state=");
            if(ps8Pos != NULL)
            {
                if(strncmp(ps8Pos + strlen("wpa_state="), "COMPLETED", strlen("COMPLETED")) == 0)
                {
                    s32RetValue = 1;
                    REMOTE_WIFI_CONNECT_SUCCESS();
                    break;
                }
            }
            sleep(8);
        }

		//CDEBUG(DBG_COLOR_GREEN, "eth0 down");
	    //rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig eth0 down", SYS_SBIN_PATH);
	    //Cmder::system(s8Cmd);
	}
    else
    {
    	DEBUG("wlan 0 connect failed, system will clear wifi parameter and set network static mode ...");
       
       	IpcSysJsonPara::NetGeneralParam_t stNetGeneralParam;
       
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, stNetGeneralParam);
       
#if defined(_UI_5_0_)
        CLR_BIT_UNINT(&stNetGeneralParam.NetworkMode, WIFI);
#else
        stNetGeneralParam.NetworkMode = STATIC;
#endif
        
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, stNetGeneralParam, true);
    }

RETURN_POS:
    m_isWifiConnecting = RS_FALSE;
    delete[] ps8Msg;
    ps8Msg = NULL;
    ps8Pos = NULL;

    return s32RetValue;
}

RS_S32 RsWpaCtrlAdapter::GetWifiRouterStation(RS_S8 *ps8Buf, RS_S32 s32Size)
{
	DEBUG("OK");

    RS_S32 s32RetValue = 0;
    RS_S8 s8Path[MAX_FILE_NAME_LEN] = {0};
    RS_S8* ps8Msg = new RS_S8[4096];
    RS_S8* ps8Pos = NULL;
    RS_U8 u8RetryCount = 0;
    size_t stSize = 4096;

    RS_S8 s8Cmd[128] = {0};
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig wlan0 up", SYS_SBIN_PATH);
    Cmder::system(s8Cmd);

    m_isWifiScanning = RS_TRUE;

    if(m_pstWifiRouterList != NULL)
    {
        delete[] m_pstWifiRouterList;
        m_pstWifiRouterList = NULL;
    }

	if(m_pstWpaCtrl == NULL)
	{
		rs_sprintf_s(s8Path, sizeof(s8Path), "%s/wlan0", CONFIG_CTRL_IFACE_DIR);
		m_pstWpaCtrl = wpa_ctrl_open(s8Path);
		if(m_pstWpaCtrl == NULL)
		{
			DEBUG("wpa_ctrl_open(%s) failed ...", s8Path);
			s32RetValue = -2;
            goto RETURN_POS;
		}
	}

    do
    {
        m_s32WifiRouterNum = 0;

        u8RetryCount++;
        stSize = 4096;
        rs_memset_s(ps8Msg, 4096, 0, 4096);
        wpa_ctrl_request(m_pstWpaCtrl, "SCAN", strlen("SCAN"), ps8Msg, &stSize);

        sleep(2);

        RS_S8 s8Times = 0;
        do
        {
            s8Times++;
            stSize = 4096;
            rs_memset_s(ps8Msg, 4096, 0, 4096);
            wpa_ctrl_request(m_pstWpaCtrl, "SCAN_RESULTS", strlen("SCAN_RESULTS"), ps8Msg, &stSize);
            sleep(2);
        }while((strlen(ps8Msg) <= 48) && (s8Times < 3));

        for(RS_S32 i = 0; i < (RS_S32)strlen(ps8Msg); i++)
        {
            if(ps8Msg[i] == '\n')
            {
                m_s32WifiRouterNum++;
            }
        }

        m_s32WifiRouterNum--;
    }while((m_s32WifiRouterNum <= 0) && (u8RetryCount <= 5));

    if(m_s32WifiRouterNum > 0)
    {
        m_pstWifiRouterList = new Routpeat_t[m_s32WifiRouterNum];
        rs_memset_s(m_pstWifiRouterList, sizeof(Routpeat_t)*m_s32WifiRouterNum, 0, sizeof(Routpeat_t)*m_s32WifiRouterNum);

        ps8Pos = ps8Msg;
        ps8Pos = strchr(ps8Pos, '\n');
        analysisRouterList(ps8Pos + 1, m_pstWifiRouterList, m_s32WifiRouterNum);

        if(ps8Buf != NULL)
        {
            if(s32Size >= (RS_S32)(m_s32WifiRouterNum * sizeof(Routpeat_t)))
            {
    			rs_memcpy_s(ps8Buf, m_s32WifiRouterNum * sizeof(Routpeat_t), m_pstWifiRouterList, (m_s32WifiRouterNum * sizeof(Routpeat_t)));
    			m_isWifiScanning = RS_FALSE;
    			return (m_s32WifiRouterNum * sizeof(Routpeat_t));
    		}
            else
            {
    			rs_memcpy_s(ps8Buf, ALIGN(s32Size, sizeof(Routpeat_t)), m_pstWifiRouterList, ALIGN(s32Size, sizeof(Routpeat_t)));
    			m_isWifiScanning = RS_FALSE;
    			return ALIGN(s32Size, sizeof(Routpeat_t));
    		}
        }
    }
    else if(ps8Buf != NULL)
    {
        ps8Buf = NULL;
        s32RetValue = -1;
    }

RETURN_POS:
    m_isWifiScanning = RS_FALSE;
    delete[] ps8Msg;
    ps8Msg = NULL;
    ps8Pos = NULL;

    return s32RetValue;
}

RS_S32 RsWpaCtrlAdapter::SetWifiRouterStation(Routpeat_t & stRoutPeat)
{
    RS_S8 s8Path[MAX_FILE_NAME_LEN] = {0};
    RS_S8 s8Cmd[128] = {0};
    RS_S8* ps8Msg = new RS_S8[2048];
    RS_S8* ps8Pos = NULL;
    RS_S32 s32RetValue = 0;
    RS_S32 s32Index = 0;
    size_t stSize = 2048;

	pthread_mutex_lock(&CheckNet::Instance()->m_StateChangeLock);
	CheckNet::Instance()->m_CheckNetState = NORMAL;
	pthread_mutex_unlock(&CheckNet::Instance()->m_StateChangeLock);

	if(m_pstWpaCtrl == NULL)
	{
		rs_sprintf_s(s8Path,  sizeof(s8Path), "%s/wlan0", CONFIG_CTRL_IFACE_DIR);
		m_pstWpaCtrl = wpa_ctrl_open(s8Path);
		if(m_pstWpaCtrl == NULL)
		{
			DEBUG("wpa_ctrl_open(%s) failed ...", s8Path);
            s32RetValue = -2;
            goto RETURN_POS;
		}
	}

    for(RS_S32 i = 0; i <= m_s32WifiIndex; i++)
    {
        stSize = 2048;
        rs_memset_s(s8Cmd, 128, 0, 128);
        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "REMOVE_NETWORK %d", i);
        wpa_ctrl_request(m_pstWpaCtrl, s8Cmd, strlen(s8Cmd), ps8Msg, &stSize);
    }

    m_s32WifiIndex = -1;

    for(RS_S32 i = 0; i < m_s32WifiRouterNum; i++)
    {
		if(m_pstWifiRouterList != NULL)
   		{
			if(0 == strcmp(stRoutPeat.ssid, m_pstWifiRouterList[i].ssid))
			{
				rs_memcpy_s(stRoutPeat.security, sizeof(stRoutPeat.security), m_pstWifiRouterList[i].security, sizeof(stRoutPeat.security));
				break;
			}
		}
    }

    if(stRoutPeat.security[0] == '\0')
    {
        DEBUG("there is no ssid named <%s> ...", stRoutPeat.ssid);
        s32RetValue = -3;
        goto RETURN_POS;
    }
    else
    {
        DEBUG("find ssid named <%s> support {%s} ...", stRoutPeat.ssid, stRoutPeat.security);
    }

    stSize = 2048;
    rs_memset_s(ps8Msg, 2048, 0, 2048);
    wpa_ctrl_request(m_pstWpaCtrl, "ADD_NETWORK", strlen("ADD_NETWORK"), ps8Msg, &stSize);

    ps8Pos = strchr(ps8Msg, '\n');
    if(ps8Pos == NULL)
    {
        s32RetValue = -1;
        goto RETURN_POS;
    }

    ps8Msg[ps8Pos - ps8Msg] = '\0';

    if(convertDecStringToValue(ps8Msg, &(s32Index)) < 0)
    {
        s32RetValue = -1;
        goto RETURN_POS;
    }

    m_s32WifiIndex = s32Index;
    stSize = 2048;
    rs_memset_s(s8Cmd, 128, 0, 128);
    rs_memset_s(ps8Msg, 2048, 0, 2048);

    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "SET_NETWORK %d ssid \"%s\"", m_s32WifiIndex, stRoutPeat.ssid);
    wpa_ctrl_request(m_pstWpaCtrl, s8Cmd, strlen(s8Cmd), ps8Msg, &stSize);

    stSize = 2048;
    rs_memset_s(s8Cmd, 128, 0, 128);
    rs_memset_s(ps8Msg, 2048, 0, 2048);
    if(strstr(stRoutPeat.security, "[ESS]") != NULL)
    {
        if(strstr(stRoutPeat.security, "WPA") != NULL)
        {
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "SET_NETWORK %d psk \"%s\"", m_s32WifiIndex, stRoutPeat.pskValue);
        }
        else
        {
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "SET_NETWORK %d key_mgmt NONE", m_s32WifiIndex);
        }
    }

    wpa_ctrl_request(m_pstWpaCtrl, s8Cmd, strlen(s8Cmd), ps8Msg, &stSize);

    stSize = 2048;
    rs_memset_s(s8Cmd, 128, 0, 128);
    rs_memset_s(ps8Msg, 2048, 0, 2048);

    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "ENABLE_NETWORK %d", m_s32WifiIndex);

    wpa_ctrl_request(m_pstWpaCtrl, s8Cmd, strlen(s8Cmd), ps8Msg, &stSize);

RETURN_POS:
    delete[] ps8Msg;
    ps8Msg = NULL;
    ps8Pos = NULL;

    return s32RetValue;
}

RS_VOID RsWpaCtrlAdapter::StartWpaModule(RS_BOOL isApMode)
{
    RS_S8 s8Cmd[128] = {0};

    Cmder::system("killall -9 dnsmasq");
    Cmder::system("killall -9 hostapd");
    Cmder::system("killall -9 udhcpd");
    Cmder::system("killall -9 wpa_dog.sh");
    Cmder::system("killall -9 wpa_supplicant");

    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig wlan0 down", SYS_SBIN_PATH);
    Cmder::system(s8Cmd);
    sleep(1);

    rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig wlan0 up", SYS_SBIN_PATH);
    Cmder::system(s8Cmd);
    sleep(1);

    if(isApMode)    // AP mode
    {
        rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
		Cmder::system("/mnt/hostapd /tmp/rtl_hostapd_2G.conf -B");
        Cmder::system("udhcpd -fS /mnt/udhcpd.conf &");
        sleep(1);
        m_isInitAPMode = RS_TRUE;
        m_isInitWifi = RS_FALSE;
	}
    else            // STA mode
    {
		Cmder::system("/mnt/wpa_dog.sh &");
        m_isInitAPMode = RS_FALSE;
		m_isInitWifi = RS_TRUE;
        sleep(7);
		//if(MainThread::Instance()->GetMediaServer() != NULL)
		{
			MainThread::Instance()->STA_StartP2PThread();		
		}
		
    }

    m_isInitWpaMode = RS_TRUE;

    return;
}

RS_VOID RsWpaCtrlAdapter::StopWpaModule()
{
	RS_S8 s8Cmd[128] = {0};

	RS_U8 u8GateWay[4] = {0};
	if(-1 != GetGateWayFromFile(u8GateWay, "wlan0"))
	{
		rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
	    RS_S8 u8GateWayStr[32] = {0};
	    rs_sprintf_s(u8GateWayStr, sizeof(u8GateWayStr), "%u.%u.%u.%u", u8GateWay[0], u8GateWay[1], u8GateWay[2], u8GateWay[3]);
	    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/route del default gw %s", SYS_SBIN_PATH, u8GateWayStr);
	    Cmder::system(s8Cmd);
	}
	
	rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig wlan0 0.0.0.0", SYS_SBIN_PATH);
    Cmder::system(s8Cmd);
	usleep(1000);

	rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
	rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig wlan0 down", SYS_SBIN_PATH);
	Cmder::system(s8Cmd);

	usleep(1000);
    m_isInitWpaMode = RS_FALSE;

    return;
}

RS_S32 RsWpaCtrlAdapter::GetWifiStationStatu()
{
    RS_S32 RepeatStatus = -1;
    if(NULL != m_pstWpaCtrl)
	{
        RS_S8 *pctmpReply = NULL;
        RS_S8 pctmpReplyBuf[2048] = {0};
		size_t pctmpReplylen = sizeof(pctmpReplyBuf);
        rs_memset_s(pctmpReplyBuf, pctmpReplylen, 0, pctmpReplylen);
        wpa_ctrl_request(m_pstWpaCtrl, "STATUS", strlen("STATUS"), pctmpReplyBuf, &pctmpReplylen);

        RepeatStatus = 0;
        if(NULL != (pctmpReply = strstr(pctmpReplyBuf, "wpa_state=")))
		{
            pctmpReply += strlen("wpa_state=");
            if(0 == strncmp(pctmpReply, "COMPLETED", strlen("COMPLETED")))
			{
                RepeatStatus = 1;			
			}
			else if(0 == strncmp(pctmpReply, "SCANNING", strlen("SCANNING")))
			{
                RepeatStatus = 2;
			}	
			else if(0 == strncmp(pctmpReply, "DISCONNECTED", strlen("DISCONNECTED")))
			{
                RepeatStatus = 3;
			}
			else if(0 == strncmp(pctmpReply, "4WAY_HANDSHAKE", strlen("4WAY_HANDSHAKE")))
			{
				RepeatStatus = 4;
			}
			
		}
	}
    return RepeatStatus;
}



