#ifdef _SUPPORT_NETWORK_WIFI_56X_
#include <boost/format.hpp>
#include "wifimanage.h"
#include "wpacontrol.h"
#include "cmder.h"
#if defined(_NEED_CONVERT_STRUCT_PARAM_)
#include "rsparammanage.h"
#endif
#include "rsapplyparams.h"
#include "mediamanage.h"
#include "mainthread.h"
#ifdef _SUPPORT_NETWORK_P2PPUSH_
#include "p2p_common.h"
#include "p2p_handler.h"
#endif
#include "netparamadapter.h"
#include "devhal_impl.h"
#include <sys/ioctl.h>
#include <linux/wireless.h>
#ifdef _SUPPORT_DEVICE_LEDSTATUS_
#include "ledmanage.h"
#endif
#ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_
#include "voicebroadcast.h"
#endif
#ifdef _SUPPORT_SYSTEM_NTP_
//#include "ntpmanage.h"
#include "ntpclient.h"
#endif
#ifdef _SUPPORT_SYSTEM_OTA_
//#include "otamanage.h"
#endif
#include "upgrade.h"
#include "timerpool.h"
#include "commonfunc.h"
#include "systimemanage.h"
#include "json_param_manage.h"
#include <random>

#define CHECK_WPA_STATE_INTERVAL    3           
#define CHECK_SIGNAL_INTERVAL       10          
#define CHECK_IP_INTERVAL           (5 * 60)    
#define CHECK_RSSI_INTERVAL         (10 * 60)   
#define CHECK_RSSI_TIMES            5           
#define CONFIG_CTRL_IFACE_DIR                   "/var/run/wpa_supplicant"

WifiManage::WifiManage()
{
    m_u8WpaMode = INVALID_WPA_MODE;
    m_bRouterScaning = false;
    m_u8WifiConnectStatus = 0;
    m_ThreadId = -1;
	firstConnetRoute = false;
}

void *WifiManage::WifiManageThread(void *pParam)
{
    prctl(PR_SET_NAME, (unsigned long)"WifiManageThread", 0, 0, 0);
    
    WifiManage *pManage = (WifiManage *)pParam;
    //const RS_WIFI_PARAM_S *pstWifiParam = RSParamManger::Instance()->GetStructPtr<RS_WIFI_PARAM_S>(RSPT_WIFI);
    const IpcSysJsonPara::NewWifiParam_t* pstWifiParam = NULL;
	GetStructPtrM(pstWifiParam, IpcSysJsonPara::NewWifiParam_t, IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);

    unsigned int u32LastCheckStateTime = 0;     
    unsigned int u32LastCheckSignalTime = 0;    
    unsigned int u32LastCheckRssiTime = 0;      
    unsigned int u32LastCheckIpTime = 0;        
    unsigned char u8CheckRssiTimes = 0;         
    int s32RssiValue[CHECK_RSSI_TIMES] {};      
    unsigned char u8OldSignalStrength = 0xff;   
    unsigned int u32WifiDisConnectTime = 0;     
    unsigned int u32NoWlan0DhcpIpTime = 0;      

    if((pManage->m_u8WifiConnectStatus == 1) && (pstWifiParam->netMode == DHCP))
    {
        
        std::string strIpAddr = GetDevIpAddr(NULL, "wlan0");
        if(strIpAddr.empty())
        {
            u32NoWlan0DhcpIpTime = SysTimeManage::GetClockMonotonicSec();
            CDEBUG(DBG_COLOR_RED, "u32NoWlan0DhcpIpTime = %u", u32NoWlan0DhcpIpTime);
        }
    }
    else if(pManage->m_u8WifiConnectStatus != 1)
    {
        
        u32WifiDisConnectTime = SysTimeManage::GetClockMonotonicSec();
        CDEBUG(DBG_COLOR_RED, "u32WifiDisConnectTime = %u", u32WifiDisConnectTime);
    }

    while(1)
    {
        //const RS_OSD_PARAM_S *pstOsdParam = RSParamManger::Instance()->GetStructPtr<RS_OSD_PARAM_S>(RSPT_OSD);
        const IpcSysJsonPara::OSDParam_t (*pstOsdParam)[MAX_OSD_NUM] = NULL;
	    GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
        
        unsigned int u32CurSec = SysTimeManage::GetClockMonotonicSec();
        
        
        if(pstWifiParam->wifiSwitch && (pManage->m_bRouterScaning == false) && (pManage->m_u8WifiConnectStatus != 2) && \
            (0 != strlen(pstWifiParam->ssid)) && (u32CurSec - u32LastCheckStateTime >= CHECK_WPA_STATE_INTERVAL))
        {
            u32LastCheckStateTime = u32CurSec;
            
            std::string strState;
            if(pManage->GetWpaState("wpa_state", strState))
            {
                if(strState == "COMPLETED")
                {
                    if(pManage->m_u8WifiConnectStatus != 1)
                    {
                    	#ifdef _SUPPORT_DEVICE_LEDSTATUS_
						unsigned int u32CodeLifespan = 0;
            			int s32CodeStatus = RsCloud::Instance()->GetDynamicCodeStatus(u32CodeLifespan);
						
				        if(pIpcJParmManage().getFuncSwitch()->LedStatuMode && s32CodeStatus != RsCloud::DynamicQRCode_S::Bound_E)
				        {
				            LedManage::Instance()->SetStatus(LedManage::WIFI_CONNECTED);
				        }
				    	#endif
                        pManage->ProcessWifiNetwork(true);
                        u32WifiDisConnectTime = 0;
                        CDEBUG(DBG_COLOR_GREEN, "Wifi connect");
                    }

                    pManage->m_u8WifiConnectStatus = 1;
                }
                else if(1 == pManage->m_u8WifiConnectStatus)
                {
                	#ifdef _SUPPORT_DEVICE_LEDSTATUS_
			        if(pIpcJParmManage().getFuncSwitch()->LedStatuMode)
			        {
			            LedManage::Instance()->SetStatus(LedManage::CONNECT_BREAK);
			        }
			    	#endif
                    pManage->m_u8WifiConnectStatus = 0;

                    /* if(ipccommon::check_bit<unsigned int>(&RSParamManger::Instance()->CheckFuncSwitch()->support_osd_mode, OSD_CHN_PIC) && \
                       pstOsdParam->osd[OSD_CHN_PIC].enable)
                    {
                        MediaManage::Instance()->UpdateOsdPicCfg(0xff);     
                    } */
                    
                    pManage->ProcessWifiNetwork(false);
                    CDEBUG(DBG_COLOR_RED, "Wifi disconnect, strState:%s", strState.c_str());

                    
                    if(u32WifiDisConnectTime == 0)
                    {
                        u32WifiDisConnectTime = SysTimeManage::GetClockMonotonicSec();
                        CDEBUG(DBG_COLOR_RED, "u32WifiDisConnectTime = %u", u32WifiDisConnectTime);
                    }
                }
                else if(u32WifiDisConnectTime != 0)
                {
                    
                    if(u32CurSec - u32WifiDisConnectTime >= 30*60)
                    {
                        CDEBUG(DBG_COLOR_RED, "u32CurSec = %u, u32WifiDisConnectTime = %u", u32CurSec, u32WifiDisConnectTime);
                        pManage->StopWpaModule();
                        ho::thread::sleep(1000);
                        if(1 == pManage->ConnectRouter())
                        {
                            
                            u32WifiDisConnectTime = 0;
                        }
                        else
                        {
                            
                            u32WifiDisConnectTime = u32CurSec;
                        }
                    }
                }
            }
            
            std::string strBssid;
            if(pManage->GetWpaState("bssid", strBssid) && strBssid.size() && (pManage->m_strBssid != strBssid))
            {
                CDEBUG(DBG_COLOR_RED, "Bssid change, %s --> %s", pManage->m_strBssid.c_str(), strBssid.c_str());
                pManage->m_strBssid = strBssid;
            }
        }

        
        /* if(ipccommon::check_bit<unsigned int>(&RSParamManger::Instance()->CheckFuncSwitch()->support_osd_mode, OSD_CHN_PIC) && \ pstOsdParam->osd[OSD_CHN_PIC].enable && (1 == pManage->m_u8WifiConnectStatus) && (u32CurSec - u64LastCheckSignalTime >= CHECK_SIGNAL_INTERVAL))
        {
            u64LastCheckSignalTime = u32CurSec;
            unsigned char u8NewSignalStrength = 0xff;
            pManage->GetSignalStrength(&u8NewSignalStrength);
            if(u8NewSignalStrength != u8OldSignalStrength)
            {
                TDEBUG("u8NewSignalStrength = %d", u8NewSignalStrength);
                //MediaManage::Instance()->UpdateOsdPicCfg(u8NewSignalStrength);
                u8OldSignalStrength = u8NewSignalStrength;
            }
        } */

        
        if((1 == pManage->m_u8WifiConnectStatus) && (u32LastCheckRssiTime == 0))
        {
            
            u32LastCheckRssiTime = u32CurSec;
        }
        else if((1 == pManage->m_u8WifiConnectStatus) && ((u32CurSec - u32LastCheckRssiTime >= CHECK_RSSI_INTERVAL) || (u8CheckRssiTimes > 0)))
        {
            u32LastCheckRssiTime = u32CurSec;

            if(u8CheckRssiTimes == 0)
            {
                u8CheckRssiTimes = 1;
            }
            else
            {
                u8CheckRssiTimes++;
            }

            s32RssiValue[u8CheckRssiTimes - 1] = pManage->GetSignalStrength();
            
            
            if(u8CheckRssiTimes == CHECK_RSSI_TIMES)
            {
                int s32TotalValue = 0;
                for(int i = 0; i < CHECK_RSSI_TIMES; i++)
                {
                    s32TotalValue += s32RssiValue[i];
                }

                int s32AverValue = s32TotalValue / CHECK_RSSI_TIMES;
                DEBUG("s32AverValue = %d", s32AverValue);
                
                if(s32AverValue <= -60)
                {
                    pManage->ChangeHighRssiRouter(s32AverValue);
                }

                rs_memset_s(s32RssiValue, sizeof(s32RssiValue), 0, sizeof(s32RssiValue));
                u8CheckRssiTimes = 0;
            }
        }
        else if((1 != pManage->m_u8WifiConnectStatus) && (u8CheckRssiTimes > 0))
        {
            
            rs_memset_s(s32RssiValue, sizeof(s32RssiValue), 0, sizeof(s32RssiValue));
            u8CheckRssiTimes = 0;
        }

        
        if((pstWifiParam->netMode == DHCP) && (pManage->m_u8WifiConnectStatus == 1) && \
            (u32CurSec - u32LastCheckIpTime >= CHECK_IP_INTERVAL))
        {
            u32LastCheckIpTime = u32CurSec;
            
            std::string strIpAddr = GetDevIpAddr(NULL, "wlan0");
            if(strIpAddr.empty())
            {
                if(u32NoWlan0DhcpIpTime == 0)
                {
                    
                    u32NoWlan0DhcpIpTime = SysTimeManage::GetClockMonotonicSec();
                    CDEBUG(DBG_COLOR_RED, "u32NoWlan0DhcpIpTime = %u", u32NoWlan0DhcpIpTime);
                }
                else
                {
                    
                    if(u32CurSec - u32NoWlan0DhcpIpTime >= 30*60)
                    {
                        CDEBUG(DBG_COLOR_RED, "u32NoWlan0DhcpIpTime = %u", u32NoWlan0DhcpIpTime);

                        pManage->ProcessWifiNetwork(false);
                        ho::thread::sleep(1000);
                        pManage->ProcessWifiNetwork(true);

                        
                        u32NoWlan0DhcpIpTime = u32CurSec;
                    }
                }
            }
            else if(u32NoWlan0DhcpIpTime == 0)
            {
                u32NoWlan0DhcpIpTime = 0;
                CDEBUG(DBG_COLOR_GREEN, "IpAddr is ok, %s", strIpAddr.c_str());
            }
        }

        ho::thread::sleep(1000);
    }

    return NULL;
}

bool WifiManage::InitWifiManage()
{
    /* if(0 == RSParamManger::Instance()->CheckFuncSwitch()->support_network_wifi)
    {
        CDEBUG(DBG_COLOR_RED, "Device not support wifi");
        return false;
    } */

    
    if(false == GetWifiDriverLinkState())
    {
        CDEBUG(DBG_COLOR_RED, "GetWifiDriverLinkState failed");
        return false;
    }

    if(RS_FALSE == GetNetLinkState())
    {
        std::string system_cmd = boost::str(boost::format("%s/ifconfig eth0 down") % SYS_SBIN_PATH);
        Cmder::system(system_cmd.c_str());
    }

    
    {
        ReadOnlyparam_t stReadOnlyParam {};
    	//RSParamManger::Instance()->ReadFactoryParam(&stReadOnlyParam);
        pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam);
        unsigned char u8MacAddr[32] {};
        rs_memcpy_s(u8MacAddr, sizeof(u8MacAddr), stReadOnlyParam.MacAddr, sizeof(stReadOnlyParam.MacAddr));

    	if(((stReadOnlyParam.MacAddr[0] == 0x0) && (stReadOnlyParam.MacAddr[1] == 0x0) && (stReadOnlyParam.MacAddr[2] == 0x0) && \
            (stReadOnlyParam.MacAddr[3] == 0x0) && (stReadOnlyParam.MacAddr[4] == 0x0) && (stReadOnlyParam.MacAddr[5] == 0x0)) || \
            ((stReadOnlyParam.MacAddr[0] == 0xff) && (stReadOnlyParam.MacAddr[1] == 0xff) && (stReadOnlyParam.MacAddr[2] == 0xff) && \
            (stReadOnlyParam.MacAddr[3] == 0xff) && (stReadOnlyParam.MacAddr[4] == 0xff) && (stReadOnlyParam.MacAddr[5] == 0xff)) || \
            ((stReadOnlyParam.MacAddr[0] == 0x00) && (stReadOnlyParam.MacAddr[1] == 0x11) && (stReadOnlyParam.MacAddr[2] == 0x22) && \
            (stReadOnlyParam.MacAddr[3] == 0x33) && (stReadOnlyParam.MacAddr[4] == 0x44) && (stReadOnlyParam.MacAddr[5] == 0x55)))
        {
            struct timespec t;
            clock_gettime(CLOCK_MONOTONIC, &t);
            
            unsigned char *ptime = (unsigned char *)&t.tv_nsec;

            u8MacAddr[0] = 0x00;
            u8MacAddr[1] = 0x23;
            u8MacAddr[2] = 0x63;
            u8MacAddr[3] = ptime[0]%178;
            u8MacAddr[4] = ptime[1]%226;
            u8MacAddr[5] = ptime[2]%234;
            

            CDEBUG(DBG_COLOR_YELLOW, "Read param MacAddr:%02X-%02X-%02X-%02X-%02X-%02X, Rand use MacAddr:%02X-%02X-%02X-%02X-%02X-%02X", \
                                                 stReadOnlyParam.MacAddr[0], stReadOnlyParam.MacAddr[1], stReadOnlyParam.MacAddr[2], \
                                                 stReadOnlyParam.MacAddr[3], stReadOnlyParam.MacAddr[4], stReadOnlyParam.MacAddr[5], \
                                                 u8MacAddr[0], u8MacAddr[1], u8MacAddr[2], u8MacAddr[3], u8MacAddr[4], u8MacAddr[5]);
        }
        
    	char s8Cmd[128] {};
    	rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig wlan0 hw ether %02x:%02x:%02x:%02x:%02x:%02x", SYS_SBIN_PATH,
    				 		                (u8MacAddr[0] & 0xFF), (u8MacAddr[1] & 0xFF), (u8MacAddr[2] & 0xFF), \
    					 		            (u8MacAddr[3] & 0xFF), (u8MacAddr[4] & 0xFF), (u8MacAddr[5] & 0xFF));
    	Cmder::system(s8Cmd);
    }

    
    //const RS_WIFI_PARAM_S *pstWifiParam = RSParamManger::Instance()->GetStructPtr<RS_WIFI_PARAM_S>(RSPT_WIFI);
    const IpcSysJsonPara::NewWifiParam_t* pstWifiParam = NULL;
	GetStructPtrM(pstWifiParam, IpcSysJsonPara::NewWifiParam_t, IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
    
    if((0 == pstWifiParam->wifiSwitch) || (0 == strlen(pstWifiParam->ssid)))
    {
        StartWpaModule(AP_MODE);
    }
    else
    {
        
    #ifdef _SUPPORT_DEVICE_LEDSTATUS_
        if(pIpcJParmManage().getFuncSwitch()->LedStatuMode)
        {
            LedManage::Instance()->SetStatus(LedManage::CONNECT_BREAK);
        }
    #endif

        ConnectRouter();
    }
    
    DEBUG("Ok");
    return true;
}

/**
 
 
 */
bool WifiManage::GetWifiDriverLinkState()
{
    /* if(0 == RSParamManger::Instance()->CheckFuncSwitch()->support_network_wifi)
    {
        CDEBUG(DBG_COLOR_RED, "Device not support wifi");
        return false;
    } */

	struct ifreq ifr;
    
    int s32Fd = socket(AF_INET, SOCK_DGRAM, 0);
	if(s32Fd < 0)
	{
		CDEBUG(DBG_COLOR_RED, "socket failed, err:%s", strerror(errno));
		return false;
	}

	rs_memset_s(&ifr, sizeof(ifr), 0, sizeof(ifr));
	rs_strncpy_s(ifr.ifr_name, IFNAMSIZ, "wlan0", IFNAMSIZ-1);
	ifr.ifr_name[IFNAMSIZ-1] = '\0';
    
	if(ioctl(s32Fd, SIOCGIFINDEX, &ifr) != 0)
	{
        CDEBUG(DBG_COLOR_RED, "ioctl failed, err:%s", strerror(errno));
		close(s32Fd);
		return false;
	}

	if(ioctl(s32Fd, SIOCGIFFLAGS, &ifr) != 0)
	{
        CDEBUG(DBG_COLOR_RED, "ioctl failed, err:%s", strerror(errno));
		close(s32Fd);
		return false;
	}
    
	close(s32Fd);
    DEBUG("Ok");
	return true;
}

/**
 
 
 */
void WifiManage::StartWpaModule(unsigned char u8WpaMode,bool brocast)
{
    /* if(0 == RSParamManger::Instance()->CheckFuncSwitch()->support_network_wifi)
    {
        CDEBUG(DBG_COLOR_RED, "Device not support wifi");
        return;
    } */

    Cmder::system("killall hostapd; killall udhcpd;");
    Cmder::system("killall start_wpa.sh; killall wpa_dog.sh; killall wpa_supplicant;");

    ProcessWifiNetwork(false);

    
    if(WpaControl::Instance()->GetWpaCtrlPtr())
    {
        WpaControl::Instance()->Close();
    }
    if(AP_MODE == u8WpaMode)
    {
        
        {
            ReadOnlyparam_t stReadOnlyParam = {0};
            //RSParamManger::Instance()->ReadFactoryParam(&stReadOnlyParam, NULL);
            pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam);
            std::string system_cmd;
            Cmder::system("cp -far /mnt/rtl_hostapd_2G.conf /tmp");
            
        #ifdef _SUPPORT_PRODUCT_CONSUMER_
            
            std::string sProductCode = "0000";
            if(strlen(stReadOnlyParam.ProductCode))
            {
                sProductCode = stReadOnlyParam.ProductCode;
            }
            
            std::shared_ptr<hl::json::document> spcltmpDom(std::make_shared<hl::json::document>());
            hl::json::Value jvRsCloudInfoObj(hl::json::kObjectType);
            //RSParamManger::Instance()->ReadPersonalFactoryParam("RsCloudInfo", jvRsCloudInfoObj);

            //if((jvRsCloudInfoObj.HasMember("cloud_id")) && jvRsCloudInfoObj["cloud_id"].IsString())
            if(0)
            {
                system_cmd = boost::str(boost::format("echo ssid=RC-%s-%s >> /tmp/rtl_hostapd_2G.conf") % sProductCode.c_str() % jvRsCloudInfoObj["cloud_id"].GetString());
            }
            else
            {
                system_cmd = boost::str(boost::format("echo ssid=RC-%s-000000000000000 >> /tmp/rtl_hostapd_2G.conf") % sProductCode.c_str());
            }
            
        	Cmder::system(system_cmd.c_str());
        #else
            #ifndef _SUPPORT_RS_CLOUD_
            //const RS_P2P_PARAM_S *pstP2pParam = RSParamManger::Instance()->GetStructPtr<RS_P2P_PARAM_S>(RSPT_P2P);
            IpcSysJsonPara::P2PParam_t* pstP2pParam = NULL;
		    GetStructPtrM(pstP2pParam, IpcSysJsonPara::P2PParam_t, IpcSysJsonPara::TYPE_NETWORK_P2P);
            int s32P2PType = MainThread::Instance()->GetP2pType(pstP2pParam);

            if((P2P_INVALID != s32P2PType) && (0 != strlen(pstP2pParam->Uid)))
            {
                system_cmd = boost::str(boost::format("echo ssid=RP-RPW1B-%s >> /tmp/rtl_hostapd_2G.conf") % ((P2P_RST_TUTK == s32P2PType) ? (pstP2pParam->Uid + 3) : pstP2pParam->Uid));
            	Cmder::system(system_cmd.c_str());
                system_cmd = boost::str(boost::format("echo wpa_passphrase=%s >> /tmp/rtl_hostapd_2G.conf") % ((P2P_RST_TUTK == s32P2PType) ? (pstP2pParam->Uid + 3) : pstP2pParam->Uid));
            	Cmder::system(system_cmd.c_str());
            }
            else
            #endif
            {
				std::string prefix = GetCustomerCode(3);
				system_cmd = boost::str(boost::format("echo ssid=%s-%s-%s >> /tmp/rtl_hostapd_2G.conf") % (prefix.c_str()) % (stReadOnlyParam.ProductCode) % (stReadOnlyParam.CloudId));
				Cmder::system(system_cmd.c_str());
            }
        #endif
        }
		Cmder::system("/mnt/hostapd /tmp/rtl_hostapd_2G.conf -B");
        Cmder::system("udhcpd -fS /mnt/udhcpd.conf &");
        
        
        m_bRouterScaning = false;
        m_u8WifiConnectStatus = 0;

    #ifdef _SUPPORT_DEVICE_LEDSTATUS_
        if(pIpcJParmManage().getFuncSwitch()->LedStatuMode)
        {
            LedManage::Instance()->SetStatus(LedManage::AP_MODE);
        }
    #endif
        
    #ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_
		if(brocast)
		{
        	VoiceBroadcastManage::Instance()->StartBroadcast(VoiceBroadcastManage::VBT_PLEASE_CONFIGURE_WIFI);
			firstConnetRoute = true;
		}
		else
		{
			firstConnetRoute = false;
		}
    #endif
	}
    else if(STA_MODE == u8WpaMode)
    {
		Cmder::system("rm -rf /tmp/rtl_hostapd_2G.conf; rm -rf /tmp/wpa_supplicant.conf; cp -rf /mnt/wpa_supplicant.conf /tmp/wpa_supplicant.conf");
    }

    m_u8WpaMode = u8WpaMode;
    DEBUG("u8WpaMode = %d", u8WpaMode);
}

void WifiManage::StopWpaModule()
{
    /* if(0 == RSParamManger::Instance()->CheckFuncSwitch()->support_network_wifi)
    {
        CDEBUG(DBG_COLOR_RED, "Device not support wifi");
        return;
    } */

    Cmder::system("killall hostapd; killall udhcpd;");
    Cmder::system("killall start_wpa.sh; killall wpa_dog.sh; killall wpa_supplicant; rm -rf /tmp/wpa_supplicant.conf;");

    
    if(WpaControl::Instance()->GetWpaCtrlPtr())
    {
        WpaControl::Instance()->Close();
    }

    ProcessWifiNetwork(false);
    std::string system_cmd = boost::str(boost::format("%s/ifconfig wlan0 down") % SYS_SBIN_PATH);
    Cmder::system(system_cmd.c_str());
    
    
    m_u8WpaMode = INVALID_WPA_MODE;
    m_bRouterScaning = false;
    m_u8WifiConnectStatus = 0;

    DEBUG("Ok");
}

/**
  */
int WifiManage::ConnectRouter(RouterInfo_S *pstRouterInfo)
{
    
    if(2 == m_u8WifiConnectStatus)
    {
        CDEBUG(DBG_COLOR_RED, "m_u8WifiConnectStatus = 2");
        return -1;
    }

    m_u8WifiConnectStatus = 2;
    CDEBUG(DBG_COLOR_YELLOW, "Start to connect router ...");
    
    
	if(pstRouterInfo)
    	StartWpaModule(STA_MODE);
	else
		StartWpaModule(STA_MODE,false);

    
    {
        RouterInfo_S stRouterInfo {};
        //const RS_WIFI_PARAM_S *pstWifiParam = RSParamManger::Instance()->GetStructPtr<RS_WIFI_PARAM_S>(RSPT_WIFI);
        const IpcSysJsonPara::NewWifiParam_t* pstWifiParam = NULL;
	    GetStructPtrM(pstWifiParam, IpcSysJsonPara::NewWifiParam_t, IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
         
        std::string temp;
        switch (pstWifiParam->encryptType)
        {
        case 0:
            temp = "NONE";
            break;
        case 1:
            temp = "WEP";
            break;
        case 2:
            temp = "WPAPSK";
            break;
        case 3:
            temp = "WPA2PSK";
            break;
        case 4:
            temp = "WPANONE";
            break;
        default:
            break;
        }
        if(pstRouterInfo)
        {
            rs_strcpy_s(stRouterInfo.ssid, sizeof(stRouterInfo.ssid), pstRouterInfo->ssid);
        	rs_strcpy_s(stRouterInfo.password, sizeof(stRouterInfo.password), pstRouterInfo->password);
            rs_strcpy_s(stRouterInfo.encryption_type, sizeof(stRouterInfo.encryption_type), pstRouterInfo->encryption_type);
        }
        else
        {
            rs_strcpy_s(stRouterInfo.ssid, sizeof(stRouterInfo.ssid), pstWifiParam->ssid);
        	rs_strcpy_s(stRouterInfo.password, sizeof(stRouterInfo.password), pstWifiParam->pwd);
            if(0 <= pstWifiParam->encryptType && 4 >= pstWifiParam->encryptType)
            {
                rs_memcpy_s(stRouterInfo.encryption_type, siezeof(stRouterInfo.encryption_type), temp.c_str(), temp.size()+1);
            }
        }

        std::string strInfo;
        if(0 == strlen(stRouterInfo.password))
        {
            strInfo = boost::str(boost::format("\nnetwork={\nssid=\"%1%\"\nscan_ssid=1\nkey_mgmt=NONE\npriority=255\n}")
                                                % stRouterInfo.ssid);
        }
        else
        {
            strInfo = boost::str(boost::format("\nnetwork={\nssid=\"%1%\"\nscan_ssid=1\npsk=\"%2%\"\npriority=255\n}")
                                                % stRouterInfo.ssid % stRouterInfo.password);
        }
        FILE *fp = fopen("/tmp/wpa_supplicant.conf", "a+");
        if(fp == NULL)
        {
            CDEBUG(DBG_COLOR_RED, "fopen /tmp/wpa_supplicant.conf failed, err:%s", strerror(errno));
            m_u8WifiConnectStatus = 0;
            return -1;
        }
        
        if(fwrite(strInfo.c_str(), strInfo.size(), 1, fp) <= 0)
        {
            CDEBUG(DBG_COLOR_RED, "fwrite /tmp/wpa_supplicant.conf failed");
            fclose(fp);
            m_u8WifiConnectStatus = 0;
            return -1;
        }

        fclose(fp);
    }
    system("/sbin/ifconfig wlan0 up");
    ho::thread::sleep(500);
    Cmder::system("rm -rf /var/run/wpa_supplicant");
    ho::thread::sleep(100);
    
    Cmder::system("/mnt/start_wpa.sh /tmp/wpa_supplicant.conf");
    //Cmder::system("/mnt/wpa_supplicant -B -i wlan0 -c /tmp/wpa_supplicant.conf -D nl80211");
    ho::thread::sleep(1500);

    Cmder::system("/mnt/wpa_dog.sh /tmp/wpa_supplicant.conf &");

    
    unsigned char u8Count = 20;
    while(u8Count > 0)
    {
        std::string strState;
        if(false == GetWpaState("wpa_state", strState))
        {
            CDEBUG(DBG_COLOR_RED, "GetWpaState failed");
            break;
        }
        
        if(strState == "COMPLETED")
        {
            m_u8WifiConnectStatus = 1;
            break;
        }
        else
        {
            u8Count--;
            CDEBUG(DBG_COLOR_RED, "strState:%s", strState.c_str());
            ho::thread::sleep(500);
        }
    }

    
    if(m_u8WifiConnectStatus == 1)
    {
        ProcessWifiNetwork(true);
        
        GetWpaState("bssid", m_strBssid);
    }
    else
    {
        if(m_u8WifiConnectStatus == 2)
        {
            m_u8WifiConnectStatus = 0;
        }

        
        CDEBUG(DBG_COLOR_YELLOW, "Scan to confirm the environment");
        std::vector<RouterInfo_S> vRouterInfo;
        ScanRouter(vRouterInfo, false);
    }

    
    if(m_ThreadId < 0)
    {
        m_ThreadId = CreateDetachedThread(WifiManageThread, this);
        if(m_ThreadId < 0)
    	{
            CDEBUG(DBG_COLOR_RED, "Create WifiManageThread failed");
    	}
    }

    CDEBUG(DBG_COLOR_GREEN, "m_u8WifiConnectStatus = %d, m_strBssid:%s", m_u8WifiConnectStatus, m_strBssid.c_str());
    return m_u8WifiConnectStatus;
}

/**
  */
bool WifiManage::ScanRouter(std::vector<RouterInfo_S> &vRouterInfo, bool bFilterSameSsid)
{
    /* if(0 == RSParamManger::Instance()->CheckFuncSwitch()->support_network_wifi)
    {
        CDEBUG(DBG_COLOR_RED, "Device not support wifi");
        return false;
    } */

    m_bRouterScaning = true;
    CDEBUG(DBG_COLOR_YELLOW, "Start to scan router ...");

    
	if(STA_MODE != m_u8WpaMode)
	{
        StartWpaModule(WifiManage::STA_MODE);

        
        Cmder::system("/mnt/start_wpa.sh /tmp/wpa_supplicant.conf");
        Cmder::system("/mnt/wpa_dog.sh /tmp/wpa_supplicant.conf &");
	}
    
    if(NULL == WpaControl::Instance()->GetWpaCtrlPtr())
    {
        std::string sPath = boost::str(boost::format("%s/wlan0") % CONFIG_CTRL_IFACE_DIR);
        if(false == WpaControl::Instance()->Open(sPath))
        {
            CDEBUG(DBG_COLOR_RED, "Open %s failed", sPath.c_str());
            m_bRouterScaning = false;
            return false;
        }
    }

    std::string sReply;
    if(false == WpaControl::Instance()->Request("SCAN", sReply))
    {
        CDEBUG(DBG_COLOR_RED, "Request failed");
        return false;
    }
    
    ho::thread::sleep(2000);    

    unsigned char u8Times = 0;
    do
    {
        u8Times++;
        if(false == WpaControl::Instance()->Request("SCAN_RESULTS", sReply))
        {
            CDEBUG(DBG_COLOR_RED, "Request failed");
            break;
        }
        
        ho::thread::sleep(500);
    }while((sReply.size() <= 48) && (u8Times < 3));

    vRouterInfo.clear();
    std::size_t s32Pos = sReply.find('\n');
    if(std::string::npos != s32Pos)
    {
        std::string str = sReply.substr(s32Pos + 1);
        vRouterInfo = AnalysisRouterList(str, bFilterSameSsid);
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "sReply err:%s", sReply.c_str());
    }

    m_bRouterScaning = false;
    DEBUG("vRouterInfo.size() = %d", vRouterInfo.size());
    return true;
}

/**
  */
std::vector<RouterInfo_S> WifiManage::AnalysisRouterList(const std::string sData, bool bFilterSameSsid)
{
    std::vector<RouterInfo_S> vRouterInfo;
    
    if(sData.empty())
    {
        CDEBUG(DBG_COLOR_RED, "sData is empty");
        return vRouterInfo;
    }
    
	std::string sRemain = sData;
	
	while(1)
	{
		std::size_t s32Pos = sRemain.find('\n');
		if(std::string::npos == s32Pos)
		{
			break;
		}
		else
		{
			
			std::string sCurLine = sRemain.substr(0, s32Pos);
			if(sCurLine.empty())
			{
				break;
			}
			else
			{
				
				RouterInfo_S stRouterInfo = {0};
				unsigned char u8Col = 1;
				std::string sLineRemain = sCurLine;
				
				while(1)
				{
					std::size_t s32StartPos = sLineRemain.find('\t');
					if(std::string::npos == s32StartPos)
					{
						
						if(u8Col == 5)
						{
							
							if(sLineRemain.size())
							{
							    std::string strOutput = Utf8ToStr(sLineRemain.c_str());
								rs_memcpy_s(stRouterInfo.ssid, sizeof(stRouterInfo.ssid), strOutput.c_str(), strOutput.size());
							}
						}
						
						break;
					}
					else
					{
						
						std::string sColData = sLineRemain.substr(0, s32StartPos);
						if(sColData.empty())
						{
							break;
						}

						if(u8Col == 1)
						{
                            
                            rs_memcpy_s(stRouterInfo.bssid, sizeof(stRouterInfo.bssid), sColData.c_str(), sColData.size());
						}
						else if(u8Col == 3)
						{
							
							stRouterInfo.signal_strength[0] = atoi(sColData.c_str());
							if(stRouterInfo.signal_strength[0] <= -100)
							{
							    stRouterInfo.signal_strength[1] = 0;
							}
							else if((stRouterInfo.signal_strength[0] > -100) && (stRouterInfo.signal_strength[0] <= -88))
							{
                                stRouterInfo.signal_strength[1] = 1;
							}
							else if((stRouterInfo.signal_strength[0] > -88) && (stRouterInfo.signal_strength[0] <= -66))
							{
                                stRouterInfo.signal_strength[1] = 2;
							}
							else if((stRouterInfo.signal_strength[0] > -66) && (stRouterInfo.signal_strength[0] <= -55))
							{
                                stRouterInfo.signal_strength[1] = 3;
							}
							else if(stRouterInfo.signal_strength[0] > -55)
							{
                                stRouterInfo.signal_strength[1] = 4;
							}
						}
						else if(u8Col == 4)
						{
							
							rs_memcpy_s(stRouterInfo.encryption_type, sizeof(stRouterInfo.encryption_type), sColData.c_str(), sColData.size());
						}
						
						
						sLineRemain = sLineRemain.substr(s32StartPos+1, sLineRemain.size()-s32StartPos-1);
						if(sLineRemain.empty())
						{
							break;
						}
						
						u8Col++;
					}
				}

				if(0 != strlen(stRouterInfo.ssid))
				{
				    if(bFilterSameSsid)
				    {
    				    
    				    bool bRepeat = false;
                        for(auto iter = vRouterInfo.begin(); iter != vRouterInfo.end(); iter++)
                        {
                            if(0 == strcmp(iter->ssid, stRouterInfo.ssid))
                            {
                                bRepeat = true;
                                break;
                            }
                        }

                        if(bRepeat == false)
                        {
                            vRouterInfo.push_back(stRouterInfo);
                        }
                    }
                    else
                    {
                        vRouterInfo.push_back(stRouterInfo);
                    }
				}
				
				
				sRemain = sRemain.substr(s32Pos+1, sRemain.size()-s32Pos-1);
				if(sRemain.empty())
				{
					break;
				}
			}
		}
	}

	for(auto iter = vRouterInfo.begin(); iter != vRouterInfo.end(); iter++)
	{
        CDEBUG(DBG_COLOR_PURPLE, "ssid:%s, bssid:%s, signal:%d, encryption:%s", iter->ssid, iter->bssid, iter->signal_strength[0], iter->encryption_type);
	}
    
    return vRouterInfo;
}

/**
  */
bool WifiManage::GetWpaState(const std::string strCheck, std::string &strState)
{
    /* if(0 == RSParamManger::Instance()->CheckFuncSwitch()->support_network_wifi)
    {
        CDEBUG(DBG_COLOR_RED, "Device not support wifi");
        return false;
    }
 */
    if(NULL == WpaControl::Instance()->GetWpaCtrlPtr())
    {
        std::string sPath = boost::str(boost::format("%s/wlan0") % CONFIG_CTRL_IFACE_DIR);
        if(false == WpaControl::Instance()->Open(sPath))
        {
            CDEBUG(DBG_COLOR_RED, "Open %s failed", sPath.c_str());
            return false;
        }
    }

    if(WpaControl::Instance()->GetWpaCtrlPtr())
    {
        std::string sReply;
        if(false == WpaControl::Instance()->Request("STATUS", sReply))
        {
            CDEBUG(DBG_COLOR_RED, "Request failed");
            return false;
        }

        std::size_t s32StartPos = sReply.find(strCheck);
        if(std::string::npos != s32StartPos)
        {
            
            std::string str1 = sReply.substr(s32StartPos);
            int s32EndPos = str1.find_first_of("\n");
            if(std::string::npos != s32EndPos)
            {
                strState = str1.substr(strCheck.size() + 1, s32EndPos - strCheck.size() - 1);
            }
        }
	}
	else
	{
        CDEBUG(DBG_COLOR_RED, "GetWpaCtrlPtr failed");
        return false;
    }

	return true;
}

/**
 
 
 
 * @description
 
 *          RSSI <= -88         --> 0
 *          -88 < RSSI <= -66   --> 1
 *          -66 < RSSI <= -55   --> 2
 *          -55 < RSSI          --> 3
 */
int WifiManage::GetSignalStrength(unsigned char *pu8SignalGrade)
{
    int s32RssiValue = 0;
    
    /* if(0 == RSParamManger::Instance()->CheckFuncSwitch()->support_network_wifi)
    {
        CDEBUG(DBG_COLOR_RED, "Device not support wifi");
        return s32RssiValue;
    } */

    if(NULL == WpaControl::Instance()->GetWpaCtrlPtr())
    {
        std::string sPath = boost::str(boost::format("%s/wlan0") % CONFIG_CTRL_IFACE_DIR);
        if(false == WpaControl::Instance()->Open(sPath))
        {
            CDEBUG(DBG_COLOR_RED, "Open %s failed", sPath.c_str());
            return s32RssiValue;
        }
    }

    if(WpaControl::Instance()->GetWpaCtrlPtr())
    {
        std::string sReply;
        WpaControl::Instance()->Request("SIGNAL_POLL", sReply);

        std::size_t s32StartPos = sReply.find("RSSI");
        if(std::string::npos != s32StartPos)
        {
            
            std::string str1 = sReply.substr(s32StartPos);
            int s32EndPos = str1.find_first_of("\n");
            if(std::string::npos != s32EndPos)
            {
                std::string strValue = str1.substr(strlen("RSSI="), s32EndPos - strlen("RSSI="));
                s32RssiValue = std::stoi(strValue);

                if(pu8SignalGrade)
                {
                	if(s32RssiValue <= -88)
                	{
                	    *pu8SignalGrade = 0;
                	}
                	else if((s32RssiValue > -88) && (s32RssiValue <= -66))
                	{
                	    *pu8SignalGrade = 1;
                	}
                	else if((s32RssiValue > -66) && (s32RssiValue <= -55))
                	{
                	    *pu8SignalGrade = 2;
                	}
                	else if(s32RssiValue > -55)
                	{
                	    *pu8SignalGrade = 3;
                	}
                }
            }
        }
	}

	return s32RssiValue;
}

bool WifiManage::GetIndexFromString(const std::string sData, int *ps32Index)
{
    if(sData.size() && ps32Index)
    {
        unsigned int u32StrIndex = 0;
        int s32Tmp = 0;
        *ps32Index = 0;
        
        while(1)
        {
            if((sData.at(u32StrIndex) >= '0') && (sData.at(u32StrIndex) <= '9'))
            {
                s32Tmp = sData.at(u32StrIndex) - '0';
                *ps32Index = *ps32Index * 10 + s32Tmp;
                u32StrIndex++;

                if(u32StrIndex >= sData.size())
                {
                    break;
                }
            }
            else
            {
                break;
            }
        }

        if(sData.size() == u32StrIndex)
        {
            return true;
        }
    }

    return false;
}

 /**
 
 
 */
void WifiManage::ProcessWifiNetwork(bool bConnect)
{
    /* if(0 == RSParamManger::Instance()->CheckFuncSwitch()->support_network_wifi)
    {
        CDEBUG(DBG_COLOR_RED, "Device not support wifi");
        return;
    } */

    DEBUG("bConnect = %d", bConnect);
    
    std::string sCmd;
    //const RS_WIFI_PARAM_S *pstWifiParam = RSParamManger::Instance()->GetStructPtr<RS_WIFI_PARAM_S>(RSPT_WIFI);
    const IpcSysJsonPara::NewWifiParam_t* pstWifiParam = NULL;
	GetStructPtrM(pstWifiParam, IpcSysJsonPara::NewWifiParam_t, IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
    if(bConnect)
    {
        
        if(false == GetNetLinkState())
        {
            sCmd = boost::str(boost::format("%s/ifconfig eth0 down") % SYS_SBIN_PATH);
            Cmder::system(sCmd.c_str());
        }

        if(WIFI_STATIC == pstWifiParam->netMode)
        {
            sCmd = boost::str(boost::format("%s/ifconfig wlan0 %d.%d.%d.%d") % SYS_SBIN_PATH % (int)pstWifiParam->ip[0] % \
                        (int)pstWifiParam->ip[1] % (int)pstWifiParam->ip[2] % (int)pstWifiParam->ip[3]);
            Cmder::system(sCmd.c_str());
            
            sCmd = boost::str(boost::format("%s/route add default gw %u.%u.%u.%u dev wlan0") % SYS_SBIN_PATH % (int)pstWifiParam->gateway[0] % \
                        (int)pstWifiParam->gateway[1] % (int)pstWifiParam->gateway[2] % (int)pstWifiParam->gateway[3]);
            Cmder::system(sCmd.c_str());
        }
        else
        {
            Cmder::system("killall -9 udhcpc");

            //const RS_NET_PARAM_S *pstNetParam = RSParamManger::Instance()->GetStructPtr<RS_NET_PARAM_S>(RSPT_NETWORK);
            const IpcSysJsonPara::NetGeneralParam_t* pstNetParam = NULL;
	        GetStructPtrM(pstNetParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);	
            if(GetNetLinkState())
            {
                sCmd = boost::str(boost::format("%s/udhcpc -i eth0 -s /mnt/udhcpc.script &") % SYS_SBIN_PATH);
                Cmder::system(sCmd.c_str());
            }
        }

    #ifdef _SUPPORT_SYSTEM_NTP_
        NtpManage::Instance()->NtpUpdateTime();
    #endif
    }
    else
    {
        
        if(WIFI_DHCP == pstWifiParam->netMode)
        {
    		Cmder::system("killall -9 udhcpc");
            //const RS_NET_PARAM_S *pstNetParam = RSParamManger::Instance()->GetStructPtr<RS_NET_PARAM_S>(RSPT_NETWORK);
            const IpcSysJsonPara::NetGeneralParam_t* pstNetParam = NULL;
	        GetStructPtrM(pstNetParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);	
            if(GetNetLinkState())
            {
                sCmd = boost::str(boost::format("%s/udhcpc -i eth0 -s /mnt/udhcpc.script &") % SYS_SBIN_PATH);
                Cmder::system(sCmd.c_str());
            }
            
        }
    }
}

/**
 
 
 */
void WifiManage::ChangeHighRssiRouter(int s32CurRssiValue)
{
    
#ifdef _SUPPORT_SYSTEM_OTA_
    if((0 != OtaManage::Instance()->GetUpgradeState()) || Upgrade::Instance()->m_upgradeStatus)
#else
    //if(Upgrade::Instance()->m_upgradeStatus)
    if(0)
#endif
    {
        CDEBUG(DBG_COLOR_RED, "Device is upgrading, not change");
        return;
    }

    std::vector<RouterInfo_S> vRouterInfo;
    
    
    if(false == ScanRouter(vRouterInfo, false))
    {
        CDEBUG(DBG_COLOR_RED, "ScanRouter failed");
        return;
    }

    
    //const RS_WIFI_PARAM_S *pstWifiParam = RSParamManger::Instance()->GetStructPtr<RS_WIFI_PARAM_S>(RSPT_WIFI);
    const IpcSysJsonPara::NewWifiParam_t* pstWifiParam = NULL;
	GetStructPtrM(pstWifiParam, IpcSysJsonPara::NewWifiParam_t, IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
    for(auto iter = vRouterInfo.begin(); iter != vRouterInfo.end(); iter++)
    {
        if((0 == strcmp(iter->ssid, pstWifiParam->ssid)) && strcmp(iter->bssid, m_strBssid.c_str()) && \
            (iter->signal_strength[0] >= -40))
        {
            CDEBUG(DBG_COLOR_YELLOW, "Find bssid[%s] with better signal[%d]", iter->bssid, iter->signal_strength[0]);

            
            std::string sReply;
            WpaControl::Instance()->Request("REASSOCIATE", sReply);
            CDEBUG(DBG_COLOR_GREEN, "sReply:%s", sReply.c_str());
            return;
        }
    }
}

std::string WifiManage::Utf8ToStr(const char *ps8Utf8Data)
{
    std::string strOutput;
    if(!ps8Utf8Data)
    {
        return strOutput;
    }
    
    unsigned int j = 0;
    char s8TmpData[strlen(ps8Utf8Data)+1] {};
    
    for(unsigned int i = 0; i <= strlen(ps8Utf8Data); i++)
    {
        if((i < strlen(ps8Utf8Data)) && (ps8Utf8Data[i] == '\\'))
        {
            if(ps8Utf8Data[i+1] == '\\')
            {
                s8TmpData[j++] = ps8Utf8Data[i++];
            }
            else if(ps8Utf8Data[i+1] == 'x')
            {
                s8TmpData[j++] = '/';
                i++;
            }
            else if(ps8Utf8Data[i+1] == '"')
            {
                s8TmpData[j++] = '"';
                i++;
            }
            else
            {
                s8TmpData[j++] = ps8Utf8Data[i];
            }
        }
        else
        {
            s8TmpData[j++] = ps8Utf8Data[i];
        }
    }
    
	unsigned int n = 0;
	char s8TmpBuf[2] {};
    
	while(s8TmpData[n] != '\0')
	{		
		switch(s8TmpData[n])
		{
			case '/':
			{
				if(s8TmpData[n + 1] != '\0' && s8TmpData[n + 2] != '\0')
				{
					bool bOperate = false;
					
					if(s8TmpData[n + 1] >= '0' && s8TmpData[n + 1] <= '9')
					{
						s8TmpBuf[0] = s8TmpData[n + 1] - '0';
						bOperate = true;
					}
					else if(s8TmpData[n + 1] >= 'a' && s8TmpData[n + 1] <= 'f')
					{
						s8TmpBuf[0] = s8TmpData[n + 1] - 'a' + 10;
						bOperate = true;
					}
					else if(s8TmpData[n + 1] >= 'A' && s8TmpData[n + 1] <= 'F')
					{
						s8TmpBuf[0] = s8TmpData[n + 1] - 'A' + 10;
						bOperate = true;
					}
					
					if(s8TmpData[n + 2] >= '0' && s8TmpData[n + 2] <= '9')
					{
						s8TmpBuf[1] = s8TmpData[n + 2] - '0';
						bOperate = true;
					}
					else if(s8TmpData[n + 2] >= 'a' && s8TmpData[n + 2] <= 'f')
					{
						s8TmpBuf[1] = s8TmpData[n + 2] - 'a' + 10;
						bOperate = true;
					}
					else if(s8TmpData[n + 2] >= 'A' && s8TmpData[n + 2] <= 'F')
					{
						s8TmpBuf[1] = s8TmpData[n + 2] - 'A' + 10;
						bOperate = true;
					}

					if(bOperate)
					{
                        strOutput.push_back(s8TmpBuf[0] * 16 + s8TmpBuf[1]);
						n += 3;
					}
					else
					{
                        strOutput.push_back(s8TmpData[n++]);
					}
				}
				else
				{
					strOutput.push_back(s8TmpData[n++]);
				}
			}
				break;
			default:
			{
				strOutput.push_back(s8TmpData[n++]);
			}
				break;
		}
	}
    
	return strOutput;
}
#endif

