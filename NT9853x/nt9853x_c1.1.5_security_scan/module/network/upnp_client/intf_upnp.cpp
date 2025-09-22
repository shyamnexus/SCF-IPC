#include "intf_upnp.h"
#include "upnpsearch_ser.h"
#include "mainthread.h"
#include "netlib.h"
#include "json_param_manage.h"
#include <sstream>

Intf_UPnP::Intf_UPnP():m_u16ClientPortEx(0), m_u16WebPortEx(0), 
			m_u16httpsPortEx(0), m_u16RtspPortEx(0), m_u16UPnPMapStatus(0)
{
	//const IpcSysJsonPara::NetGeneralParam_t* pstNetGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
	const IpcSysJsonPara::NetGeneralParam_t* pstNetGenParam = NULL;
	GetStructPtrM(pstNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
	
	m_u16ClientPortEx = pstNetGenParam->u16ClientPortEx;
	m_u16WebPortEx = pstNetGenParam->u16WebPortEx;
	m_u16httpsPortEx = pstNetGenParam->u16httpsPortEx;
	m_u16RtspPortEx = pstNetGenParam->u16RtspPortEx;
}

void Intf_UPnP::startUpnpServer()
{
	//const IpcSysJsonPara::NetGeneralParam_t* pstNetGeneral = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);	
	const IpcSysJsonPara::NetGeneralParam_t* pstNetGeneral = NULL;
	GetStructPtrM(pstNetGeneral, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
	//const IpcSysJsonPara::RtspParam_t* pstRtspParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RtspParam_t>(IpcSysJsonPara::TYPE_NETWORK_RTSP);
	const IpcSysJsonPara::RtspParam_t* pstRtspParam = NULL;
	GetStructPtrM(pstRtspParam, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);
	//const IpcSysJsonPara::HttpsParam_t* pstHttpsParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::HttpsParam_t>(IpcSysJsonPara::TYPE_NETWORK_HTTPS);
	const IpcSysJsonPara::HttpsParam_t* pstHttpsParam = NULL;
	GetStructPtrM(pstHttpsParam, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);

    if(pstNetGeneral->UseUPNP)
    {
        string eths = "eth0";
#if defined(_UI_5_0_)
        if(CHK_BIT(&pstNetGeneral->NetworkMode, WIFI))
#else
        if(pstNetGeneral->NetworkMode == WIFI)
#endif
        {
            eths = "wlan0";
        }

        std::map<std::string, std::string> pmaps;
        std::ostringstream os;
        std::string orgPorts[RUSE_BOTTON];
        std::string mapOutPorts[RUSE_BOTTON];

        RS_U16 u16OrgPorts[RUSE_BOTTON] = {pstNetGeneral->WebPort, pstNetGeneral->ClientPort, (RS_U16)pstHttpsParam->HttpsPort, pstRtspParam->RtspPort};
        RS_U16 u16MapPorts[RUSE_BOTTON] = {pstNetGeneral->u16WebPortEx, pstNetGeneral->u16ClientPortEx, pstNetGeneral->u16httpsPortEx, pstNetGeneral->u16RtspPortEx};

        RS_U8 u8Localip[4] = {0};
        GetIpAndNetMask(u8Localip, NULL, "eth0");

        for(int i = 0; i < RUSE_BOTTON; ++i)
        {
            do
            {
                os.str("");
                os << u16OrgPorts[i];
                orgPorts[i] = os.str();
            }while(0);

            if(1 == pstNetGeneral->NewUPnPAuto[i])
            {
                u16MapPorts[i] = 0;
            }

            do
            {
                os.str("");
                os << u16MapPorts[i];
                mapOutPorts[i] = os.str();
            }while(0);

            if(1 == pstNetGeneral->NewUseUPNP[i])
            {
                pmaps.insert(std::pair<std::string, std::string>(orgPorts[i], mapOutPorts[i]));
                DEBUG("config UPnP client maping (%d): %s -> %s", i, orgPorts[i].c_str(), mapOutPorts[i].c_str());
            }
        }

        upnp_client_name_spec::startUpnpServer(pmaps, HL_STRAND_BIND(&Intf_UPnP::new_upnp_funcs_cb, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), eths, 900);
        DEBUG("OK");
    }
}

void Intf_UPnP::stopUpnpServer()
{
    return upnp_client_name_spec::stopUpnpServer();
}

void Intf_UPnP::new_upnp_funcs_cb(const std::string &estring, const std::map<std::string, std::string> &portmaps, upnp_client_name_spec::UPNP_OPT_E opt)
{
	//const IpcSysJsonPara::NetGeneralParam_t* pstNetGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
	const IpcSysJsonPara::NetGeneralParam_t* pstNetGenParam = NULL;
	GetStructPtrM(pstNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
	//const IpcSysJsonPara::HttpsParam_t* pstHttpsParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::HttpsParam_t>(IpcSysJsonPara::TYPE_NETWORK_HTTPS);
	const IpcSysJsonPara::HttpsParam_t* pstHttpsParam = NULL;
	GetStructPtrM(pstHttpsParam, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);
	//const IpcSysJsonPara::RtspParam_t* pstRtspParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RtspParam_t>(IpcSysJsonPara::TYPE_NETWORK_RTSP);
	const IpcSysJsonPara::RtspParam_t* pstRtspParam = NULL;
	GetStructPtrM(pstRtspParam, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);

	switch (opt)
	{
		case upnp_client_name_spec::ADD_PORT_E:
			if (portmaps.size() != 0)
			{
				if (estring == "200 success")
				{
				    DEBUG("<%s>(%d) port map success-------->>>>>>>%s,%s, ret=%s\n", __func__, __LINE__, \
    				        portmaps.begin()->first.c_str(), portmaps.begin()->second.c_str(), estring.c_str());
					if(pstNetGenParam->ClientPort == atoi(portmaps.begin()->first.c_str()) 
						/*&& m_u16ClientPortEx != atoi(portmaps.begin()->second.c_str())*/)
					{
						m_u16ClientPortEx = atoi(portmaps.begin()->second.c_str());
						SET_BIT_SHORT(&m_u16UPnPMapStatus, 1);
					}
					else if(pstNetGenParam->WebPort == atoi(portmaps.begin()->first.c_str()) 
						/*&& m_u16WebPortEx != atoi(portmaps.begin()->second.c_str())*/)
					{
						m_u16WebPortEx = atoi(portmaps.begin()->second.c_str());
						SET_BIT_SHORT(&m_u16UPnPMapStatus, 0);
					}
					else if(pstHttpsParam->HttpsPort == (RS_U32)atoi(portmaps.begin()->first.c_str()) 
						/*&& m_u16httpsPortEx != atoi(portmaps.begin()->second.c_str())*/)
					{
						m_u16httpsPortEx = atoi(portmaps.begin()->second.c_str());
						SET_BIT_SHORT(&m_u16UPnPMapStatus, 2);
					}
					else if(pstRtspParam->RtspPort == atoi(portmaps.begin()->first.c_str()) 
						/*&& m_u16RtspPortEx != atoi(portmaps.begin()->second.c_str())*/)
					{
						m_u16RtspPortEx = atoi(portmaps.begin()->second.c_str());
						SET_BIT_SHORT(&m_u16UPnPMapStatus, 3);
					}
				}
				else
				{
				    DEBUG("<%s>(%d) port map failed-------->>>>>>>%s,%s, ret=%s\n", __func__, __LINE__, \
    				        portmaps.begin()->first.c_str(), portmaps.begin()->second.c_str(), estring.c_str());
					if(pstNetGenParam->ClientPort == atoi(portmaps.begin()->first.c_str()) || \
						m_u16ClientPortEx == atoi(portmaps.begin()->second.c_str()))
					{
						m_u16ClientPortEx = 0;
						CLR_BIT_SHORT(&m_u16UPnPMapStatus, 1);
					}
					else if(pstNetGenParam->WebPort == atoi(portmaps.begin()->first.c_str()) || \
						m_u16WebPortEx == atoi(portmaps.begin()->second.c_str()))
					{
						m_u16WebPortEx = 0;
						CLR_BIT_SHORT(&m_u16UPnPMapStatus, 0);
					}
					else if(pstHttpsParam->HttpsPort == (RS_U32)atoi(portmaps.begin()->first.c_str()) || \
						m_u16httpsPortEx == atoi(portmaps.begin()->second.c_str()))
					{
						m_u16httpsPortEx = 0;
						CLR_BIT_SHORT(&m_u16UPnPMapStatus, 2);
					}
					else if(pstRtspParam->RtspPort == atoi(portmaps.begin()->first.c_str()) || \
						m_u16RtspPortEx == atoi(portmaps.begin()->second.c_str()))
					{
						m_u16RtspPortEx = 0;
						CLR_BIT_SHORT(&m_u16UPnPMapStatus, 3);
					}
				}
			}
			else
			{
				m_u16ClientPortEx = pstNetGenParam->u16ClientPortEx;
				m_u16WebPortEx = pstNetGenParam->u16WebPortEx;
				m_u16httpsPortEx = pstNetGenParam->u16httpsPortEx;
				m_u16RtspPortEx = pstNetGenParam->u16RtspPortEx;
				m_u16UPnPMapStatus = 0;
                DEBUG("<%s>(%d) add map failed ret string-------->>>>>>>%s\n", __func__, __LINE__, estring.c_str());
			}
			    break;
		case upnp_client_name_spec::DEL_PORT_E:
			if (estring == "200 success")
			{
                DEBUG("<%s>(%d) del map success-------->>>>>>>%s,%s, ret=%s\n", __func__, __LINE__, \
                        portmaps.begin()->first.c_str(), portmaps.begin()->second.c_str(), estring.c_str());
				if(pstNetGenParam->ClientPort == atoi(portmaps.begin()->first.c_str()) || \
					m_u16ClientPortEx == atoi(portmaps.begin()->second.c_str()))
				{
					m_u16ClientPortEx = 0;
					CLR_BIT_SHORT(&m_u16UPnPMapStatus, 1);
				}
				else if(pstNetGenParam->WebPort == atoi(portmaps.begin()->first.c_str()) || \
					m_u16WebPortEx == atoi(portmaps.begin()->second.c_str()))
				{
					m_u16WebPortEx = 0;
					CLR_BIT_SHORT(&m_u16UPnPMapStatus, 0);
				}
				else if(pstHttpsParam->HttpsPort == (RS_U32)atoi(portmaps.begin()->first.c_str()) || \
					m_u16httpsPortEx == atoi(portmaps.begin()->second.c_str()))
				{
					m_u16httpsPortEx = 0;
					CLR_BIT_SHORT(&m_u16UPnPMapStatus, 2);
				}
				else if(pstRtspParam->RtspPort == atoi(portmaps.begin()->first.c_str()) || \
					m_u16RtspPortEx == atoi(portmaps.begin()->second.c_str()))
				{
					m_u16RtspPortEx = 0;
					CLR_BIT_SHORT(&m_u16UPnPMapStatus, 3);
				}
			}
			else
			{
                DEBUG("<%s>(%d) del map failed ret string-------->>>>>>>%s\n", __func__, __LINE__, estring.c_str());
			}
			    break;
		case upnp_client_name_spec::GET_IP_E:
			if(!estring.empty())
			{
				m_sExternIPAddr = estring;
                DEBUG("<%s>(%d) get ip ret string-------->>>>>>>%s\n", __func__, __LINE__, estring.c_str());
			}
			    break;
		default:
			if(!estring.empty())
			{
                DEBUG("<%s>(%d) get other string-------->>>>>>>%s\n", __func__, __LINE__, estring.c_str());
			}
			    break;
	}
}

#ifdef _SUPPORT_LILINHTTP_
#define RSUPNP_URL     			"http://www.meritlilin.com"
#define RSUPNP_FLAG     		"Upnp-HDIPCam-1_0"
#define RSUPNP_MANUFACTURER     "LILIN"
#elif defined(_SUPPORT_EVERFOCUS_HTTP_)
#define RSUPNP_URL     			"http://www.everfocus.com.tw"
#define RSUPNP_FLAG     		"Upnp-EF-IPCam-1"
#define RSUPNP_MANUFACTURER     "EverFocus"
#else
#define RSUPNP_URL     			"http://www.secureye.com"
#define RSUPNP_FLAG     		"Upnp-DS-Secureye-IPC-1_0"
#define RSUPNP_MANUFACTURER     "SECUREYE"
#endif

void Intf_UPnP::startUpnpDiscover()
{
	if(pIpcJParmManage().getFuncSwitch()->SupportUPnPDiscover)
	{
		//const IpcSysJsonPara::KeyParam_t* pKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
		const IpcSysJsonPara::KeyParam_t* pKeyParam = NULL;
		GetStructPtrM(pKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
		//const IpcSysJsonPara::NetGeneralParam_t* pNetGeneral = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::NetGeneralParam_t>(IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
		const IpcSysJsonPara::NetGeneralParam_t* pNetGeneral = NULL;
		GetStructPtrM(pNetGeneral, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);

		UpnpDiscovParam_t stDiscParam = {0};

		RS_S8 s8Ipaddr[32] = {0};
		RS_S8 s8Mac[32] = {0};
		RS_S8 s8Name[128] = {0};

		if(pNetGeneral->NetworkMode == DHCP)
		{
			RS_U8 u8Localip[32] = {0};	
			RS_U8 u8Netmask[32] = {0};
			GetIpAndNetMask(u8Localip, u8Netmask, "eth0");
			
			rs_sprintf_s(s8Ipaddr, sizeof(s8Ipaddr), "%d.%d.%d.%d", (RS_U8)u8Localip[0], (RS_U8)u8Localip[1], (RS_U8)u8Localip[2], (RS_U8)u8Localip[3]);
		}			
		else
		{
			rs_sprintf_s(s8Ipaddr, sizeof(s8Ipaddr), "%d.%d.%d.%d", pNetGeneral->IPAddr[0], pNetGeneral->IPAddr[1], pNetGeneral->IPAddr[2], pNetGeneral->IPAddr[3]);
		}

		rs_sprintf_s(s8Mac, sizeof(s8Mac), "%02x%02x%02x%02x%02x%02x", \
							(pKeyParam->MacAddr[0] & 0xFF), (pKeyParam->MacAddr[1] & 0xFF), \
							(pKeyParam->MacAddr[2] & 0xFF), (pKeyParam->MacAddr[3] & 0xFF), \
							(pKeyParam->MacAddr[4] & 0xFF), (pKeyParam->MacAddr[5] & 0xFF));
		
		rs_sprintf_s(s8Name, sizeof(s8Name), "%s", pKeyParam->DeviceName);
		
		
        rs_memcpy_s(stDiscParam.device_ip, sizeof(stDiscParam.device_ip), s8Ipaddr, sizeof(stDiscParam.device_ip));
		stDiscParam.web_port = pNetGeneral->WebPort;
		stDiscParam.url = RSUPNP_URL;
	    #ifdef _SUPPORT_LILINHTTP_
        rs_memcpy_s(stDiscParam.sn, sizeof(stDiscParam.sn), s8Mac, sizeof(stDiscParam.sn));
	    #elif defined(_SUPPORT_EVERFOCUS_HTTP_)
        rs_memcpy_s(stDiscParam.sn, sizeof(stDiscParam.sn), pKeyParam->ServiceIDEx, sizeof(stDiscParam.sn));
	    #else
		if(pKeyParam->ServiceID[0] == '\0')
		{
            rs_memcpy_s(stDiscParam.sn, sizeof(stDiscParam.sn), s8Mac, sizeof(stDiscParam.sn));
		}
		else
		{
            rs_memcpy_s(stDiscParam.sn, sizeof(stDiscParam.sn), pKeyParam->ServiceID, sizeof(stDiscParam.sn));
		}
	    #endif
        rs_memcpy_s(stDiscParam.name, sizeof(stDiscParam.name), s8Name, sizeof(stDiscParam.name));
		stDiscParam.flag = RSUPNP_FLAG;
		stDiscParam.manufacturer = RSUPNP_MANUFACTURER;
		stDiscParam.port = 52013;
		
		Discovery_Ser(stDiscParam);
        DEBUG("OK");
	}
}

void Intf_UPnP::stopUpnpDiscover()
{
    return Stop_Discovery_Ser();
}

