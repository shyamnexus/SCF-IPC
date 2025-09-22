#include "check_net.h"
#ifdef _SUPPORT_NETWORK_WIFI_
#include "wpa_supplicant.h"
#endif
#ifdef _SUPPORT_NETWORK_WIFI_56X_
#include "wifimanage.h"
#endif
#include "mainthread.h"
#include "commonfunc.h"
#include "commondebug.h"
#include "alarmmanage.h"
#include "cmder.h"
#include "json_param_manage.h"
#ifdef _SUPPORT_RS_CLOUD_
#include "rs_cloud.h"
#endif

CheckNet::CheckNet()
{
	m_CheckNetState = INITAL;
	m_u8NetBreak = -1;							
	m_u8IpPusable = -1;	
#ifdef _SUPPORT_NETWORK_WIFI_
	m_u8Wlan0IpPusable = -1;
#endif
	m_u8CheckPeriod = 0;
	m_NetLib_chkState = CHKNETLIB_normal;
	m_NetLib_trys = 0;
#if defined(__PLATFORM_MTK_SSC335X__)
	m_NetLib_userMax = 6;
#else
	m_NetLib_userMax = 20;
#endif
	pthread_mutex_init(&m_StateChangeLock, NULL);
}


RS_BOOL CheckNet::InitCheckNet()
{
	if (CreateDetachedThread(CheckNetStateThread, this) < 0)
	{
		DEBUG("create check net state thread failed");
		return RS_FALSE;
	}
	return RS_TRUE;
}

RS_VOID *CheckNet::CheckNetStateThread(RS_VOID *para)
{
	prctl(PR_SET_NAME, (unsigned long)"CheckNetStateThread", 0,0,0);

	CheckNet*	pCheckNet	= (CheckNet*)para;
	MainThread* pCMainThread = MainThread::Instance();
	sleep(15);

#ifdef _SUPPORT_NETWORK_WIFI_
    RS_U8 u8WlanIPAddr[4] = {0};
    RS_U8 u8WlanNetMask[4] = {0};
    RS_U8 u8EthIPAddr[4] = {0};
    RS_U8 u8EthNetMask[4] = {0};
    RS_S8 s8WlanIpStr[32] = {0};
#endif

	#ifdef _SUPPORT_NETWORK_WIFI_56X_
	bool bIpAddrConflict = false;       
    unsigned char u8ChecInterval = 0;   
    unsigned char u8Wlan0Status = 0;    
    unsigned char u8PPPoEStatus = 0;    
    unsigned char u8Eth0Status = 0;     
	#endif

	int chechWifi, checkDhcp = 0, checkPPPOE = 0;
	while(1)
	{
		const IpcSysJsonPara::NetGeneralParam_t* pstNetGeneral = NULL;
		GetStructPtrM(pstNetGeneral, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);

	#ifdef _SUPPORT_NETWORK_WIFI_
		const IpcSysJsonPara::NewWifiParam_t* pstWifiParam = NULL;
		GetStructPtrM(pstWifiParam, IpcSysJsonPara::NewWifiParam_t, IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
	#endif		
		switch(pCheckNet->m_CheckNetState)
		{
			case NORMAL:
			{
				/* eth0 */
				pCheckNet->m_u8NetBreak = pCMainThread->getNetLinkState() <= 0 ? 0 : 1;

				if(pCheckNet->m_u8NetBreak)
				{
                    AlarmManage::Instance()->UploadAlarm(ALARM_OFFLINE, false);
				}
				
				if(pCheckNet->m_u8CheckPeriod >= 60)
				{
					pCheckNet->m_u8IpPusable = pCMainThread->checkIPConflict();
					pCheckNet->m_u8CheckPeriod = 0;
				}
				#ifdef _SUPPORT_NETWORK_WIFI_56X_
				if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
				{
					unsigned int u32CodeLifespan = 0;
                	int s32CodeStatus = RsCloud::Instance()->GetDynamicCodeStatus(u32CodeLifespan);
					if(s32CodeStatus == RsCloud::DynamicQRCode_S::Bound_E)
					{
						if(RsCloud::ONLINE == RsCloud::Instance()->GetConnectState())
						{
							CheckNet::Instance()->ModifyCheckNetState(CONNECT_WIFI);
							break;
						}
						else if(RsCloud::DISCONNECTED == RsCloud::Instance()->GetConnectState())
						{
							CheckNet::Instance()->ModifyCheckNetState(OFFLINE);
							break;
						}
					}
					else 
					{
						if(1 == WifiManage::Instance()->GetWifiConnectStatus())
						{
							CheckNet::Instance()->ModifyCheckNetState(CONNECT_WIFI);
							break;
						}
						else
						{
							CheckNet::Instance()->ModifyCheckNetState(OFFLINE);
							break;
						}
					}
				}
				#endif
				if(pCheckNet->m_u8IpPusable)
				{
					CheckNet::Instance()->ModifyCheckNetState(ERROR);
				}
				
				if(!pCheckNet->m_u8NetBreak)
				{
					CheckNet::Instance()->ModifyCheckNetState(OFFLINE);
				}

				/*dhcp - eth0*/
				#ifndef _SUPPORT_AUTHORIZATION_
				if(CHK_BIT(&pstNetGeneral->NetworkMode, DHCP))
				{
					if(checkDhcp >= 5)
					{
						if(pCheckNet->m_CheckNetState == NORMAL)
						{
							Cmder::system(CHECK_ETH0_DHCP_ORDER);
							if(0 != access("/tmp/dhcp_eth0", 0))
							{
								CheckNet::Instance()->PushDhcpCmdQueue("eth0_dhcp_restart");
								DEBUG("uhdcpc started!!!");
							}
						}
						checkDhcp = 0;
					}
					checkDhcp++;
				}
				else
				{
					checkDhcp = 0;
				}
				#endif
			}
				break;
			case OFFLINE:
			{
				#ifdef _SUPPORT_NETWORK_WIFI_56X_
				if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
				{
					unsigned int u32CodeLifespan = 0;
                	int s32CodeStatus = RsCloud::Instance()->GetDynamicCodeStatus(u32CodeLifespan);
					if(s32CodeStatus == RsCloud::DynamicQRCode_S::Bound_E)
					{
						if(RsCloud::ONLINE == RsCloud::Instance()->GetConnectState())
						{
							CheckNet::Instance()->ModifyCheckNetState(CONNECT_WIFI);
							AlarmManage::Instance()->UploadAlarm(ALARM_OFFLINE, false);
							break;
						}
						else if(RsCloud::DISCONNECTED == RsCloud::Instance()->GetConnectState())
						{
							DEBUG("Ethernet Interface Offline!!!");
							AlarmManage::Instance()->UploadAlarm(ALARM_OFFLINE, true);
							break;
						}
					}
					else 
					{
						if(1 == WifiManage::Instance()->GetWifiConnectStatus())
						{
							CheckNet::Instance()->ModifyCheckNetState(CONNECT_WIFI);
							AlarmManage::Instance()->UploadAlarm(ALARM_OFFLINE, false);
							break;
						}
						else
						{
							DEBUG("Ethernet Interface Offline!!!");
							AlarmManage::Instance()->UploadAlarm(ALARM_OFFLINE, true);
							break;
						}
					}
				}
				#endif
				pCheckNet->m_u8NetBreak = pCMainThread->getNetLinkState() <= 0 ? 0 : 1;
				if(0 == pCheckNet->m_u8NetBreak)
				{
					DEBUG("Ethernet Interface Offline!!!");
					AlarmManage::Instance()->UploadAlarm(ALARM_OFFLINE, true);
				}
				else
				{
					CheckNet::Instance()->ModifyCheckNetState(NORMAL);
				}
			}
				break;
			case CHECK_PPPOE:
			{
				if(checkPPPOE >= 60)
				{
					CheckNet::Instance()->ModifyCheckNetState(NORMAL);
					checkPPPOE = 0;
				}
				else
				{
					checkPPPOE++;
					if(CHK_BIT(&pstNetGeneral->NetworkMode, PPPOE))
					{
						Cmder::system("rm /tmp/ret -fr;ifconfig ppp0|grep \"Link encap\";fg=$?;if [ 0 -eq ${fg} ]; then echo ${fg} > /tmp/ret; fi");

						if(!access("/tmp/ret", 0))
						{
							CheckNet::Instance()->ModifyCheckNetState(CONNECT_PPPOE);
							checkPPPOE = 0;
						}
					}
				}
			}
				break;
			case CONNECT_PPPOE:
			{
				if(CHK_BIT(&pstNetGeneral->NetworkMode, PPPOE))
				{
					DEBUG("PPPOE Link is up!!!");
					CheckNet::Instance()->ModifyCheckNetState(NORMAL);
					RS_U8 getIP[4] = {0};
					if(GetPppoePtpIP(getIP))
					{
						RS_U8 cmd[64] = {0};
						rs_sprintf_s((char*)cmd, sizeof(cmd), "route add default gw %d.%d.%d.%d dev ppp0", getIP[0], getIP[1], getIP[2], getIP[3]);
						Cmder::system((char*)cmd);
					}
					else
					{
						DEBUG("get ppp0 default gateway error!");
					}
				}
			}
				break;
			#ifdef _SUPPORT_NETWORK_WIFI_
			case CONNECT_WIFI:
			{
				sleep(2);
				RS_S8 s8Cmd[128] = {0};
				DEBUG("\033[1;31;40m<%s>(%d)==== getNetLinkState:%d ==== \033[0m\n", __func__, __LINE__,MainThread::Instance()->getNetLinkState());
				if(MainThread::Instance()->getNetLinkState() == 1)
				{ 
					RS_S8 u8NetAddrStr[32] = {0};
					RS_U8 u8GateWay[4] = {0};
					IpcSysJsonPara::NewWifiParam_t WiFiParam;
				    rs_memset_s(&WiFiParam, sizeof(WiFiParam), 0, sizeof(WiFiParam)); 
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, WiFiParam);
				
					if(-1 != GetGateWayFromFile(u8GateWay, "wlan0"))
					{
						rs_sprintf_s(u8NetAddrStr, sizeof(u8NetAddrStr), "%d.%d.%d.%d", u8GateWay[0], u8GateWay[1], u8GateWay[2], u8GateWay[3]);
						rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/route del default gw %s dev wlan0 ", SYS_SBIN_PATH, u8NetAddrStr);					
						Cmder::system(s8Cmd);

						rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "echo nameserver %s >> /etc/resolv.conf",u8NetAddrStr);
						Cmder::system(s8Cmd);
						
						stringToIP(u8NetAddrStr, WiFiParam.gateway);				
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, WiFiParam, true);                      
					}
						
				}
				else
				{
					rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "echo nameserver %d.%d.%d.%d >> /etc/resolv.conf",pstWifiParam->gateway[0],pstWifiParam->gateway[1],pstWifiParam->gateway[2],pstWifiParam->gateway[3]);
					Cmder::system(s8Cmd);
			
				    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig eth0 0.0.0.0", SYS_SBIN_PATH);
				    Cmder::system(s8Cmd);				
				}
				
				pthread_mutex_lock(&pCheckNet->m_StateChangeLock);
				pCheckNet->m_CheckNetState = NORMAL;
				pthread_mutex_unlock(&pCheckNet->m_StateChangeLock);
			}
				break;
			case CONNECTING_WIFI:
			{
				int checkTimes = 0;
				RS_S32 RepeatStatus = -1;

				while(1)
				{
					if(NULL != pCMainThread->m_pCRsWpaCtrlAdapter && CHK_BIT(&pstNetGeneral->NetworkMode, WIFI))
					{						
						RepeatStatus = pCMainThread->m_pCRsWpaCtrlAdapter->GetWifiStationStatu();
					}

					if(RepeatStatus == 1)
					{
						DEBUG("WIFI connect success!!!");
						pthread_mutex_lock(&pCheckNet->m_StateChangeLock);
						pCheckNet->m_CheckNetState = CONNECT_WIFI;
						pthread_mutex_unlock(&pCheckNet->m_StateChangeLock);
						break;
					}
					else if(checkTimes++ >= 10)
					{
						DEBUG("WIFI connect fail!!!");
						pthread_mutex_lock(&pCheckNet->m_StateChangeLock);
						pCheckNet->m_CheckNetState = NORMAL;
						pthread_mutex_unlock(&pCheckNet->m_StateChangeLock);
						break;
					}
					sleep(1);
				}
			}
				break;
			#elif defined(_SUPPORT_NETWORK_WIFI_56X_)
			case CONNECT_WIFI:
			{
				if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
				{
					
					if((WifiManage::AP_MODE == WifiManage::Instance()->GetWpaMode()) || \
						(2 == WifiManage::Instance()->GetWifiConnectStatus()) || (3 == WifiManage::Instance()->GetWifiConnectStatus()))
					{
						u8Wlan0Status = 1;
					}
					else
					{
						u8Wlan0Status = (1 == WifiManage::Instance()->GetWifiConnectStatus()) ? 1 : 0;
						if(u8Wlan0Status)
						{
							if(0 == u8ChecInterval)
							{
								bIpAddrConflict = pCMainThread->checkIPConflict(NULL, "wlan0");
								if(bIpAddrConflict)
								{
									CDEBUG(DBG_COLOR_RED, "IpAddr(wlan0) conflict!");
								}
								else
								{
									unsigned int u32CodeLifespan = 0;
				                	int s32CodeStatus = RsCloud::Instance()->GetDynamicCodeStatus(u32CodeLifespan);
									if(s32CodeStatus == RsCloud::DynamicQRCode_S::Bound_E && RsCloud::DISCONNECTED == RsCloud::Instance()->GetConnectState())
									{
										CheckNet::Instance()->ModifyCheckNetState(OFFLINE);
									}
									else
									{
										if(1 != WifiManage::Instance()->GetWifiConnectStatus())
										{
											CheckNet::Instance()->ModifyCheckNetState(OFFLINE);
										}
									}
								}
							}
							else
							{
								unsigned int u32CodeLifespan = 0;
			                	int s32CodeStatus = RsCloud::Instance()->GetDynamicCodeStatus(u32CodeLifespan);
								if(s32CodeStatus == RsCloud::DynamicQRCode_S::Bound_E)
								{
									if(RsCloud::ONLINE == RsCloud::Instance()->GetConnectState())
									{
										AlarmManage::Instance()->UploadAlarm(ALARM_OFFLINE, false);
										break;
									}
									else if(RsCloud::DISCONNECTED == RsCloud::Instance()->GetConnectState())
									{
										CheckNet::Instance()->ModifyCheckNetState(OFFLINE);
										break;
									}
								}
								else 
								{
									if(1 == WifiManage::Instance()->GetWifiConnectStatus())
									{
										AlarmManage::Instance()->UploadAlarm(ALARM_OFFLINE, false);
										break;
									}
									else
									{
										CheckNet::Instance()->ModifyCheckNetState(OFFLINE);
									}
								}

							}
							
							break;
						}
						else
						{
							unsigned int u32CodeLifespan = 0;
		                	int s32CodeStatus = RsCloud::Instance()->GetDynamicCodeStatus(u32CodeLifespan);
							if(s32CodeStatus == RsCloud::DynamicQRCode_S::Bound_E)
							{
								if(RsCloud::ONLINE == RsCloud::Instance()->GetConnectState())
								{
									AlarmManage::Instance()->UploadAlarm(ALARM_OFFLINE, false);
									break;
								}
								else if(RsCloud::DISCONNECTED == RsCloud::Instance()->GetConnectState())
								{
									CheckNet::Instance()->ModifyCheckNetState(OFFLINE);
									break;
								}
							}
							else 
							{
								if(1 == WifiManage::Instance()->GetWifiConnectStatus())
								{
									AlarmManage::Instance()->UploadAlarm(ALARM_OFFLINE, false);
									break;
								}
								else
								{
									CheckNet::Instance()->ModifyCheckNetState(OFFLINE);
									break;
								}
							}
						}
					}
					
					u8Eth0Status = GetNetLinkState();
					if(u8Eth0Status)
					{
						if(0 == u8ChecInterval)
						{
							
							bIpAddrConflict = pCMainThread->checkIPConflict();
							if(bIpAddrConflict)
							{
								CDEBUG(DBG_COLOR_RED, "IpAddr(eth0) conflict!");
							}
						}
						
						break;
					}
				}
			}
				break;
			#endif
			case ERROR:
			{
                if(pCheckNet->m_u8IpPusable)
				{
					DEBUG("Ethernet Interface IP address Conflict!!!");
					pCheckNet->m_u8IpPusable = 0;
				}

			#ifdef _SUPPORT_NETWORK_WIFI_
				if(pCheckNet->m_u8Wlan0NetBreak)
				{
					DEBUG("Wireless Interface Offline!!!");
					pCheckNet->m_u8Wlan0NetBreak = 0;
				}
				else if(pCheckNet->m_u8Wlan0IpPusable)
				{
					DEBUG("Wireless Interface IP address Conflict!!!");
					pCheckNet->m_u8Wlan0IpPusable = 0;
				}
			#endif

				CheckNet::Instance()->ModifyCheckNetState(NORMAL);
			}
				break;
			case INITAL:
			default:
				break;
		}

		/* wlan0 */
		#ifdef _SUPPORT_NETWORK_WIFI_
			if(chechWifi >= 10)
			{
				chechWifi = 0;
				if(NULL != pCMainThread->m_pCRsWpaCtrlAdapter && !pCMainThread->m_pCRsWpaCtrlAdapter->CheckWpaWorkStatus())
				{
					RS_S32 RepeatStatus = -1;
					if(pCMainThread->m_pCRsWpaCtrlAdapter != NULL)
					{
						RepeatStatus = pCMainThread->m_pCRsWpaCtrlAdapter->GetWifiStationStatu();
					}
					
					if((pstWifiParam->wifiSwitch == 1) && (RepeatStatus == 0))
					{	
						pCMainThread->m_pCRsWpaCtrlAdapter->Connect(pstWifiParam->ssid, pstWifiParam->pwd, "WPA-PSK", pCMainThread->m_pCRsWpaCtrlAdapter->GetWifiInitStatus());
					}
				}
			}
		
			if(pCMainThread->m_pCRsWpaCtrlAdapter && ((pCheckNet->m_u8NetBreak == 0)) && \
				((pstWifiParam->wifiSwitch == 0) || (pCMainThread->m_stRemoteWifiStatus.RetVal == 0) || (pCheckNet->m_u8Wlan0IpPusable == 1)))
			{
				CObjectLock objLock(&pCMainThread->m_pCRsWpaCtrlAdapter->m_cLightStatustLock);
				SET_BIT(&pCMainThread->m_pCRsWpaCtrlAdapter->m_u8NetLightWorkStatus[0], NLWS_WLAN_ERROR);
			}
			else if(pCMainThread->m_pCRsWpaCtrlAdapter)
			{
				CObjectLock objLock(&pCMainThread->m_pCRsWpaCtrlAdapter->m_cLightStatustLock);
				CLR_BIT(&pCMainThread->m_pCRsWpaCtrlAdapter->m_u8NetLightWorkStatus[0], NLWS_WLAN_ERROR);
			}		 
		#endif
		
#ifdef _SUPPORT_NETWORK_WIFI_56X_
		if(!pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
#endif
		{
			if(INITAL != pCheckNet->m_CheckNetState && CHECK_PPPOE != pCheckNet->m_CheckNetState)
			{
				CheckNet::Instance()->CheckNetLibUserslimit();
			}
			CheckNet::Instance()->ExecuteDhcpCmd();
		}

		sleep(1);
		pCheckNet->m_u8CheckPeriod++;
		#ifdef _SUPPORT_NETWORK_WIFI_
		chechWifi++;
		#endif
	}

	return NULL;
}

void CheckNet::CheckNetLibUserslimit()
{
	static unsigned int t_try = 0;
	RS_U8 u_nums = 0;
	
	u_nums = MainThread::Instance()->GetLiveUserNums();
	if(t_try>30)
	{
		//CDEBUG(DBG_COLOR_RED, "Current number of login users on port 9000:[%d]",u_nums);
		t_try = 0;
	}
	t_try++;
	
	if(CHKNETLIB_normal == m_NetLib_chkState && u_nums > m_NetLib_userMax)
	{
		m_NetLib_trys++;
		if(m_NetLib_trys>60)
		{
			m_NetLib_chkState = CHKNETLIB_except_01;
			m_NetLib_trys = 0;
			//CDEBUG(DBG_COLOR_RED, "Port 9000 has exceeded the specified maximum number of users, preparing to restart");
			MainThread::Instance()->RebootSystem();
		}
	}
}

CheckNet::~CheckNet()
{
	pthread_mutex_destroy(&m_StateChangeLock);
}

bool CheckNet::GetNetStateString(CheckState_E stidx, std::string& stmStr)
{
	char tempstr[NET_STATE_MAX][32]={"INITAL", "NORMAL", "OFFLINE", "CHECK_PPPOE", \
									"CONNECT_PPPOE", "CONNECT_WIFI", "CONNECTING_WIFI", "ERROR"};
	
	if(stidx >= INITAL && stidx < NET_STATE_MAX)
	{
		stmStr = tempstr[stidx];
		return true;
	}
	else
	{
		stmStr = "Unknow NET STATE";
		return false;
	}
}

void CheckNet::ModifyCheckNetState(CheckState_E state)
{
	std::string curstmString, newstmString;
	pthread_mutex_lock(&m_StateChangeLock);
	GetNetStateString(m_CheckNetState, curstmString);
	GetNetStateString(state, newstmString);
	
	m_CheckNetState = state;
	DEBUG("Net Link Status: %s -> %s!!!", curstmString.c_str(), newstmString.c_str());
	pthread_mutex_unlock(&m_StateChangeLock);
}
	
void CheckNet::PushDhcpCmdQueue(std::string cmd)
{
	modCommon::AutoLock tauto(m_quelock);
	queDhcpCmd.push(cmd);
}

void CheckNet::ExecuteDhcpCmd()
{
	m_quelock.lock();
	if(queDhcpCmd.empty())
	{
		m_quelock.unlock();
		return;
	}
	std::queue<std::string> tmpDhcpCmd = queDhcpCmd;
	while(!queDhcpCmd.empty()) queDhcpCmd.pop();
	m_quelock.unlock();
	
	std::string cmd_state;
	char s8Cmd[128] = {0};
	char pid[10] = {0};
	while(!tmpDhcpCmd.empty())
	{
		rs_memset_s(s8Cmd, 128, 0, 128);
		cmd_state = tmpDhcpCmd.front();
		if(cmd_state == "eth0_dhcp_restart")
		{
			Cmder::system(GET_ETH0_DHCP_PID_ORDER);
			FILE *fp = NULL;
			fp = fopen("/tmp/eth0_dhcp_pid", "r");
			if(NULL == fp)
			{
				DEBUG("fopen /tmp/eth0_dhcp_pid failed!!!");
				continue;
			}

			if(fgets(pid, sizeof(pid) - 1, fp) != NULL)
			{
				rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "kill -9 %s", pid);
				Cmder::system(s8Cmd);
			}
			fclose(fp);
			
			rs_memset_s(s8Cmd, 128, 0, 128);
#if defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_MTK_SSC327DE__) || \
	defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC379G__) || \
	defined(__PLATFORM_MTK_SSC335X__)
	        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/udhcpc -i eth0 -s /etc/init.d/udhcpc.script &", SYS_SBIN_PATH);
#else
	        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/udhcpc -i eth0 -s /mnt/udhcpc.script &", SYS_SBIN_PATH);
#endif
	        Cmder::system(s8Cmd);
		}
		
		tmpDhcpCmd.pop();
	}
}

