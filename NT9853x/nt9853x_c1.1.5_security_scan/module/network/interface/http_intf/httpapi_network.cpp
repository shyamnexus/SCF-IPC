#include <hl/certificate_manager.h>
#include "httpapi_session.h"
#include "httpapi_optlog.h"
#include "httpapi_common.h"
#include "httpapi_network.h"
#include "netinterface.h"
#include "base64.h"
#include "rskeyagreement.h"
#include "usermanage.h"
#include "mainthread.h"

#ifdef _SUPPORT_UPNP_
#include "intf_upnp.h"
#endif
#ifdef _SUPPORT_DDNS_
#include "ddns.h"
#endif
#ifdef _SUPPORT_FTP_
#include "ftpuploader.h"
#endif
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
#include "pub_metadata.h"
#endif
#include <zlib.h>
#include "rsapplyparams.h"
#include "json_param_manage.h"
#if defined(_SUPPORT_NETWORK_WIFI_56X_)
#include "wifimanage.h"
#endif
#ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_
#include "voicebroadcast.h"
#endif
#ifdef _SUPPORT_OUTLOOK_EMAIL_
#include "emailmanage.h"
#endif

namespace mini_http
{
    bool checkExceptVideoPwdParamChanged(IpcSysJsonPara::NetGeneralParam_t *pOldNetParam, IpcSysJsonPara::NetGeneralParam_t *pNewNetParam) 
    {
        if (memcmp(pOldNetParam->IPAddr, pNewNetParam->IPAddr, sizeof(pNewNetParam->IPAddr)) ||
            memcmp(pOldNetParam->Netmask, pNewNetParam->Netmask, sizeof(pNewNetParam->Netmask)) ||
            memcmp(pOldNetParam->Gateway, pNewNetParam->Gateway, sizeof(pNewNetParam->Gateway)) ||
            memcmp(pOldNetParam->Dns1, pNewNetParam->Dns1, sizeof(pNewNetParam->Dns1)) ||
            memcmp(pOldNetParam->Dns2, pNewNetParam->Dns2, sizeof(pNewNetParam->Dns2)) ||
            memcmp(pOldNetParam->PPPOEuser, pNewNetParam->PPPOEuser, sizeof(pNewNetParam->PPPOEuser)) ||
            memcmp(pOldNetParam->Password, pNewNetParam->Password, sizeof(pNewNetParam->Password)) ||
            (pOldNetParam->NetworkMode != pNewNetParam->NetworkMode) ||
            (pOldNetParam->ClientPort != pNewNetParam->ClientPort) ||
            (pOldNetParam->WebPort != pNewNetParam->WebPort) ||
            (pOldNetParam->MobilePort != pNewNetParam->MobilePort) ||
            (pOldNetParam->UseUPNP != pNewNetParam->UseUPNP) ||
            (pOldNetParam->UPnP_TMEnable != pNewNetParam->UPnP_TMEnable) ||
            (pOldNetParam->httpsPort != pNewNetParam->httpsPort) ||
            (pOldNetParam->httpEnable != pNewNetParam->httpEnable) ||
            (pOldNetParam->httpsEnable != pNewNetParam->httpsEnable) ||
            (pOldNetParam->u16ClientPortEx != pNewNetParam->u16ClientPortEx) ||
            (pOldNetParam->u16WebPortEx != pNewNetParam->u16WebPortEx) ||
            (pOldNetParam->u16httpsPortEx != pNewNetParam->u16httpsPortEx) ||
            (pOldNetParam->u16RtspPortEx != pNewNetParam->u16RtspPortEx) ||
            (pOldNetParam->u8UPnPAuto != pNewNetParam->u8UPnPAuto) ||
            (pOldNetParam->DnsType != pNewNetParam->DnsType) ||
            memcmp(pOldNetParam->NewUseUPNP, pNewNetParam->NewUseUPNP, sizeof(pNewNetParam->NewUseUPNP)) ||
            memcmp(pOldNetParam->NewUPnPAuto, pNewNetParam->NewUPnPAuto, sizeof(pNewNetParam->NewUPnPAuto)))
        {
            return true;
        }
        else
        {
            return false;
        }
    }

    void action_netBaseConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        bool writelog = (type == ACTION_SET) ? true : false;
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, writelog);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if ((ACTION_SET == type) && !(UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param)))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiObjectNode ndWan("wan");
        ApiNode<bool> ndDhcp("dhcp");
        ApiRangeNode<string> ndIPAddress("ip_address", 7, 15);
        ApiRangeNode<string> ndSubnetMask("subnet_mask", 7, 15);
        ApiRangeNode<string> ndGateway("gateway", 7, 15);

        ApiNode<bool> ndDhcpv6("dhcpv6");
         
        ApiRangeNode<string> ndipv6_address("ipv6_address", 0, 127);
        ApiRangeNode<int> ndipv6_prefixlen("ipv6_prefixlen", 1, 128);
        ApiRangeNode<string> ndipv6_gateway("ipv6_gateway", 0, 127);

        ApiRangeNode<string> ndDns1("dns1", 7, 15);
        ApiRangeNode<string> ndDns2("dns2", 7, 15);
        ApiRangeNode<string> ndipv6_Dns1("ipv6_dns1", 0, 127);
        ApiRangeNode<string> ndipv6_Dns2("ipv6_dns2", 0, 127);

        ApiNode<bool> ndmain_MulticastEnable("main_multicast_enable");
        ApiRangeNode<string> ndmain_MulticastAddress("main_multicast_address", 7, 15);
        ApiRangeNode<int> ndmain_MulticastPort("main_multicast_port", 1024, 65535);

        ApiNode<bool> ndsub_MulticastEnable("sub_multicast_enable");
        ApiRangeNode<string> ndsub_MulticastAddress("sub_multicast_address", 7, 15);

        ApiObjectNode ndLan("lan");
        ApiObjectNode ndPPPoE("pppoe");
        ApiNode<bool> ndEnable("enable");
        ApiRangeNode<string> ndUser("username", 0, 35);
        ApiRangeNode<string> ndPassword("password", 0, 35);
        ApiObjectNode ndencPwd("base_enc_password");
        ApiRangeNode<string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);
        ApiNode<bool> ndPasswordEmpty("password_empty");
        ApiNode<bool> ndPppoeNewStruct("pppoenewstruct");

        ApiObjectNode nd3G("3g");
        ApiRangeNode<string> ndApn("apn", 0, 35);
        ApiRangeNode<string> ndDialCode("dial_code", 0, 35);
#if defined(_SUPPORT_NETWORK_WIFI_) || defined(_SUPPORT_NETWORK_WIFI_56X_)
        ApiObjectNode ndWifi("wifi");
        ApiRangeNode<string> ndSSID("ssid", 0, 127);
        ApiFixedNode<string, 2> ndWifiStatus("status", list_of("Unconnected")("Connected"), list_of(0)(1));
		#if defined(_SUPPORT_NETWORK_WIFI_56X_)
        ApiFixedNode<string, 1> ndWifiNetMode("network_mode_type", list_of("Dhcp"), list_of(0));
		#else
		ApiFixedNode<string, 2> ndWifiNetMode("network_mode_type", list_of("Dhcp")("Static"), list_of(0)(1));
        #endif
#endif

        ApiArrayNode ndPort("port", 0, 4);
        ApiObjectNode ndPortItem("");

        ApiFixedNode<string, 4> ndPortType("service", list_of("Web")("Client")("Https")("Rtsp"), list_of(0)(1)(2)(3));
        ApiFixedNode<string, 1> ndProtocol("protocol", list_of("TCP"), list_of(0));
        ApiRangeNode<int> ndInternalPort("internal_port", 1, 65535);
#ifdef _SUPPORT_UPNP_
        ApiRangeNode<int> ndExtPort("external_port", 1, 65535);
        ApiFixedNode<string, 2> ndUpnpStatus("upnp_status", list_of("Inactive")("Active"), list_of(0)(1));
        ApiFixedNode<string, 2> ndMapingStrategy("maping_strategy", list_of("Auto")("Manual"), list_of(1)(0));
        ApiNode<bool> ndUpnp("upnp");
#endif

        ApiRangeNode<string> ndUpnpExternIP("extern_ip", 0, 15);
#ifdef _SUPPORT_NETWORK_P2PPUSH_
        ApiNode<bool> ndP2PSwitch("p2p_switch");
#endif
        ApiFixedNode<string, 2> ndConnectionProtocol("connection_protocol", list_of("svnp")("onvif"), list_of(1)(0));
        ApiNode<bool> ndManualIpConflict("manual_ip_conflict");

        ApiFixedNode<string, MAX_CHN_NUM> ndChannelItem("");
        initChannelNode(ndChannelItem, 0, GetMaxChnNum());
        ApiArrayNode ndVideoEncryptTransfer("video_encrypt_transfer", 0, MAX_CHN_NUM);
        ApiNode<bool> ndAudioEncryptTransfer("audio_encrypt_transfer");
        ApiFixedNode<string, 1> ndOperType("oper_type", list_of("get_default_data"), false, 0);
   
        const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();

        string Transfer;
        int nValue = 0;
        bool bFind = false;

        if (type == ACTION_RANGE)
        {
            hl::json::Value &wanObj = rep.AddMemberRange(ndWan);
			if(!pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
			{
				rep.AddItemsMemberRange(ndDhcp, &wanObj);
				rep.AddItemsMemberRange(ndIPAddress, &wanObj);
				rep.AddItemsMemberRange(ndSubnetMask, &wanObj);
				rep.AddItemsMemberRange(ndGateway, &wanObj);

				if (cpstFuncSwitch->IPV6Enable)
				{
					ndipv6_prefixlen.SetDefaultValue(64);
					rep.AddItemsMemberRange(ndDhcpv6, &wanObj);
					rep.AddItemsMemberRange(ndipv6_prefixlen, &wanObj, "", "", AutoReply::MODE_R, true, true);
					rep.AddItemsMemberRange(ndipv6_address, &wanObj);
					rep.AddItemsMemberRange(ndipv6_gateway, &wanObj);
					rep.AddItemsMemberRange(ndipv6_Dns1, &wanObj);
					rep.AddItemsMemberRange(ndipv6_Dns2, &wanObj);
				}

				rep.AddItemsMemberRange(ndDns1, &wanObj);
				rep.AddItemsMemberRange(ndDns2, &wanObj);
			}

            rep.AddItemsMemberRange(ndmain_MulticastAddress, &wanObj);
            rep.AddItemsMemberRange(ndmain_MulticastEnable, &wanObj);
            ndmain_MulticastPort.SetDefaultValue(10000);
            rep.AddItemsMemberRange(ndmain_MulticastPort, &wanObj);

            hl::json::Value &objPPPoE = rep.AddMemberRange(ndPPPoE);
            rep.AddItemsMemberRange(ndEnable, &objPPPoE);
            hl::json::Value &retndUser = rep.AddItemsMemberRange(ndUser, &objPPPoE, "Each range {min_len,max_len} corresponds to one enable state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(ndUser, 0, 35, &retndUser);
            rep.AddMemberValueRange(ndUser, 1, 35, &retndUser);
            hl::json::Value &retndPassword = rep.AddItemsMemberRange(ndPassword, &objPPPoE, "Each range {min_len,max_len} corresponds to one enable state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(ndPassword, 0, 35, &retndPassword);
            rep.AddMemberValueRange(ndPassword, 1, 35, &retndPassword);

            rep.AddItemsMemberRange(ndPasswordEmpty, &objPPPoE);
            rep.AddItemsMemberRange(ndPppoeNewStruct, &objPPPoE);
            rep.AddItemsMemberRange(ndIPAddress, &objPPPoE);

#if defined(_SUPPORT_NETWORK_WIFI_) || defined(_SUPPORT_NETWORK_WIFI_56X_)
			#if defined(_SUPPORT_NETWORK_WIFI_56X_)
			if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
			#endif
			{
				hl::json::Value &objWifi = rep.AddMemberRange(ndWifi);
				#ifndef _SUPPORT_NETWORK_WIFI_56X_ 
				rep.AddItemsMemberRange(ndEnable, &objWifi);
				#endif
				
                #if defined(_SUPPORT_NETWORK_WIFI_56X_)
                rep.AddItemsMemberRange(ndWifiNetMode, &objWifi, "", "", AutoReply::MODE_NONE, true, false, false, "", "", false, "", false, true);
                #else
                rep.AddItemsMemberRange(ndWifiNetMode, &objWifi);
                #endif
				rep.AddItemsMemberRange(ndIPAddress, &objWifi);
				rep.AddItemsMemberRange(ndSubnetMask, &objWifi);
				rep.AddItemsMemberRange(ndGateway, &objWifi);
				rep.AddItemsMemberRange(ndSSID, &objWifi);
				rep.AddItemsMemberRange(ndPassword, &objWifi);
				rep.AddItemsMemberRange(ndPasswordEmpty, &objWifi);
				rep.AddItemsMemberRange(ndWifiStatus, &objWifi, "", "", AutoReply::MODE_R);
			}
#endif

            hl::json::Value &objPort = rep.AddMemberRange(ndPort);
            if (objPort != rep.GetDoc())
            {
                for (int i = 0; i != ndPortType.GetUseCount(); ++i)
                {
                    hl::json::Value port(rapidjson::kObjectType);

                    if (ndPortType.GetSrcValueByIndex(i, nValue))
                    {
                        rep.AddMember(ndPortType, nValue, &port);
                        rep.AddMemberRange(ndProtocol, &port, "", "", AutoReply::MODE_R);

                        switch (nValue)
                        {
                        case 0:
                        {
                            ndInternalPort.SetDefaultValue(80);
                            rep.AddMemberRange(ndInternalPort, &port, "", "", AutoReply::MODE_R, true, true);
                            break;
                        }
                        case 1:
                        {
                            ndInternalPort.SetDefaultValue(9000);
                            rep.AddMemberRange(ndInternalPort, &port, "", "", AutoReply::MODE_R, true, true);
                            break;
                        }
                        case 2:
                        {
                            ndInternalPort.SetDefaultValue(554);
                            rep.AddMemberRange(ndInternalPort, &port, "", "", AutoReply::MODE_R, true, true);
                            break;
                        }
                        case 3:
                        {
                            ndInternalPort.SetDefaultValue(443);
                            rep.AddMemberRange(ndInternalPort, &port, "", "", AutoReply::MODE_R, true, true);
                            break;
                        }
                        default:
                            break;
                        }
				#ifdef _SUPPORT_UPNP_
                        ndExtPort.SetDefaultValue(80);
                        rep.AddMemberRange(ndExtPort, &port, "", "", AutoReply::MODE_R, true, true);
                        rep.AddMemberRange(ndUpnpStatus, &port, "", "", AutoReply::MODE_R);
                        rep.AddMemberRange(ndMapingStrategy, &port);
                        rep.AddMemberRange(ndUpnp, &port);
				#endif
                        rep.AddItemsMemberRange(port, &objPort);
                    }
                }
            }

#if defined(UPNP_MAP)
            rep.AddMemberRange(ndUpnpExternIP, NULL, "", "", AutoReply::MODE_R);
#endif

#ifdef _SUPPORT_NETWORK_P2PPUSH_
#ifdef _SUPPORT_RSP2P_
            ReadOnlyparam_t stReadOnlyparam = {0};
            pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
            if (P2P_INVALID != MainThread::Instance()->GetP2pType() || strlen((char *)stReadOnlyparam.rsIotId) > 0)
#else
            if (P2P_INVALID != MainThread::Instance()->GetP2pType())
#endif
            {
                // rep.AddMemberRange(ndP2PSwitch);
            }
#endif
            rep.AddMemberRange(ndManualIpConflict);
#if defined(_UI_5_0_) && !defined(_SDK_SC335X_16M_)
            rep.AddMemberRange(ndVideoEncryptTransfer, ndChannelItem);
            rep.AddMemberRange(ndAudioEncryptTransfer);
#endif

            ApiNode<bool> ndDefaultBtn("btn_get_default_data");
            ApiFixedNode<string, 1> ndPageType("page_type", list_of("net_port_conf"), false, 0);
            std::string sTransfer;

            if (rep.FindMember(ndPageType, sTransfer))
            {
                if(sTransfer == "net_port_conf")
                {
                    rep.AddMember(ndDefaultBtn, true);
                }
                else
                {
                    rep.AddMember(ndDefaultBtn, false);
                }
            }
        }
        else if (type == ACTION_GET)
        {
            std::string sTransfer;
            int opertype = -1;
            if (rep.FindMember(ndOperType, sTransfer))
            {
                if (sTransfer == "get_default_data")
                {
                    opertype = 0;
                }
            }

            if(opertype == 0)
            {
                IpcSysJsonPara::NetGeneralParam_t pNetGenDefParam = {0};
                GetStructDefParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, pNetGenDefParam);
                IpcSysJsonPara::RtspParam_t pstRtspDefParam = {0};
                GetStructDefParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, pstRtspDefParam);
                IpcSysJsonPara::HttpsParam_t pstHttpsDefParam = {0};
                GetStructDefParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS, pstHttpsDefParam);
            #ifdef _SUPPORT_NETWORK_P2PPUSH_
                IpcSysJsonPara::SysGeneralParam_t pSysGenDefparam = {0};
                GetStructDefParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, pSysGenDefparam); 
            #endif
                IpcSysJsonPara::MulticastParam_t pMulticastDefParam = {0};
                GetStructDefParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MULTICAST, pMulticastDefParam);
            
                hl::json::Value wanObj(hl::json::kObjectType);
                rep.AddMember(ndmain_MulticastPort, pMulticastDefParam.MainMulticastPort, &wanObj);
                rep.AddMember(ndWan, wanObj);

                hl::json::Value objectArray(hl::json::kArrayType);
                RS_U16 tInnerPorts[4] = {pNetGenDefParam.WebPort, pNetGenDefParam.ClientPort,
                                                (RS_U16)pstHttpsDefParam.HttpsPort, pstRtspDefParam.RtspPort};
                
        #ifdef _SUPPORT_UPNP_
                RS_U16 tExtoutPorts[RUSE_BOTTON] = {pNetGenDefParam.u16WebPortEx, pNetGenDefParam.u16ClientPortEx,
                                                    pNetGenDefParam.u16httpsPortEx, pNetGenDefParam.u16RtspPortEx};
                int tPortState[RUSE_BOTTON] = {0, 0, 0, 0};

                for (int i = 0; i < RUSE_BOTTON; ++i)
                {
                    tPortState[i] = Intf_UPnP::Instance()->checkExternPortVaild((RSIPC_UPnP_STATUS_E)i);
                }

                tExtoutPorts[0] = 80;
                tExtoutPorts[1] = 9000;
                tExtoutPorts[2] = 443;
                tExtoutPorts[3] = 554;
        #endif


            for (int i = 0; i < 4; ++i)
            {
                if (i == 1 || i == 0)
                    continue;

                hl::json::Value objWebPort(rapidjson::kObjectType);

                rep.AddMember(ndPortType, i, &objWebPort);
                rep.AddMember(ndProtocol, 0, &objWebPort);
                rep.AddMember(ndInternalPort, tInnerPorts[i], &objWebPort);
    #ifdef _SUPPORT_UPNP_
                rep.AddMember(ndExtPort, tExtoutPorts[i] > 0 ? tExtoutPorts[i] : tInnerPorts[i], &objWebPort);
                rep.AddMember(ndUpnpStatus, tPortState[i], &objWebPort);
                rep.AddMember(ndMapingStrategy, pNetGenDefParam.NewUPnPAuto[i], &objWebPort);
                rep.AddMember(ndUpnp, pNetGenDefParam.NewUseUPNP[i], &objWebPort);
    #endif
                rep.AddMember(ndPortItem, objWebPort, &objectArray);
            }

            rep.AddMember(ndPort, ndPortItem, objectArray);
            
    #ifdef _SUPPORT_UPNP_
            rep.AddMember(ndUpnpExternIP, Intf_UPnP::Instance()->checkExternIPAdrress());
    #endif
    #ifdef _SUPPORT_NETWORK_P2PPUSH_
    #ifdef _SUPPORT_RSP2P_
                ReadOnlyparam_t stReadOnlyparam = {0};
                pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
                if (P2P_INVALID != MainThread::Instance()->GetP2pType() ||
                    strlen((char *)stReadOnlyparam.rsIotId) > 0)
    #else
                if (P2P_INVALID != MainThread::Instance()->GetP2pType())
    #endif
                {
                    if (pSysGenDefparam.P2PSwitch == 0 || pSysGenDefparam.P2PSwitch == 1)
                    {
                        // rep.AddMember(ndP2PSwitch, 1);
                    }
                    else
                    {
                        // rep.AddMember(ndP2PSwitch, 0);
                    }
                }
    #endif

            }
            else
            {
            const IpcSysJsonPara::NetGeneralParam_t *pNetGenParam = NULL;
            GetStructPtrM(pNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
            const IpcSysJsonPara::RtspParam_t *pstRtspParam = NULL;
            GetStructPtrM(pstRtspParam, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);
            const IpcSysJsonPara::HttpsParam_t *pstHttpsParam = NULL;
            GetStructPtrM(pstHttpsParam, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);
            const IpcSysJsonPara::MulticastParam_t *pstMulticastParam = NULL;
            GetStructPtrM(pstMulticastParam, IpcSysJsonPara::MulticastParam_t, IpcSysJsonPara::TYPE_NETWORK_MULTICAST);
            const IpcSysJsonPara::Net3GParam_t *pNet3GParam = NULL;
            GetStructPtrM(pNet3GParam, IpcSysJsonPara::Net3GParam_t, IpcSysJsonPara::TYPE_NETWORK_3G);
#ifdef _SUPPORT_NETWORK_P2PPUSH_
            const IpcSysJsonPara::SysGeneralParam_t *pSysGenparam = NULL;
            GetStructPtrM(pSysGenparam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
#endif

            IpcSysJsonPara::Ipv6setting_t strIpv6Param, strIpv6ParamBp = {0};
            IpcSysJsonPara::NetGeneralParam_t pNetGen = {0};
            IpcSysJsonPara::MulticastParam_t pMulticastParam = {0};
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPV6, strIpv6Param);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, pNetGen);
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MULTICAST, pMulticastParam);
            rs_memcpy_s(&strIpv6ParamBp, sizeof(strIpv6ParamBp), &strIpv6Param, sizeof(strIpv6ParamBp));

            hl::json::Value wanObj(hl::json::kObjectType);
            hl::json::Value objPPPoE(hl::json::kObjectType);

#if defined(_UI_5_0_)
			#if defined(_SUPPORT_NETWORK_WIFI_56X_)
			if(!pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
			#endif
			{
				if (CHK_BIT(&pNetGenParam->NetworkMode, DHCPV6))
				{
					rep.AddMember(ndDhcpv6, 1, &wanObj);
				}
				else
				{
					rep.AddMember(ndDhcpv6, 0, &wanObj);
				}

				if (CHK_BIT(&pNetGenParam->NetworkMode, DHCP) ||
					CHK_BIT(&pNetGenParam->NetworkMode, PPPOE) ||
					CHK_BIT(&pNetGenParam->NetworkMode, WIFI))
				{
					#if defined(_SUPPORT_NETWORK_WIFI_56X_)
					std::string strIpAddr;
					if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
					{
						strIpAddr = GetDevIpAddr(NULL, "wlan0");
					}
					else
					{
						strIpAddr = GetDevIpAddr(NULL, "eth0");	
					}
					#else
					std::string strIpAddr = GetDevIpAddr(NULL, "eth0");
					#endif
					if (strIpAddr.empty())
					{
						strIpAddr = NetParamArrayToString(pNetGen.IPAddr);
					}

					rep.AddMember(ndIPAddress, strIpAddr, &wanObj);
					if (CHK_BIT(&pNetGenParam->NetworkMode, DHCP))
					{
						rep.AddMember(ndDhcp, 1, &wanObj);
					}
					else
					{
						rep.AddMember(ndDhcp, 0, &wanObj);
					}
					#if defined(_SUPPORT_NETWORK_WIFI_56X_)
					std::string strNetMask;
					if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
					{
						strNetMask = GetDevNetMask(NULL, "wlan0");
					}
					else
					{
						strNetMask = GetDevNetMask(NULL, "eth0");	
					}
					#else
					std::string strNetMask = GetDevNetMask(NULL, "eth0");
					#endif
					rep.AddMember(ndSubnetMask, strNetMask, &wanObj);
				}
				else // dhcp  pppoe
				{
					if (IPToString(Transfer, pNetGen.IPAddr))
					{
						rep.AddMember(ndIPAddress, Transfer, &wanObj);
						rep.AddMember(ndDhcp, 0, &wanObj);
					}

					if (IPToString(Transfer, pNetGen.Netmask))
					{
						rep.AddMember(ndSubnetMask, Transfer, &wanObj);
					}
				}
#if !defined(__PLATFORM_MTK_SSC335X__) && !defined(__PLATFORM_NT9856X__)
				if (cpstFuncSwitch->IPV6Enable)
				{
					if (CHK_BIT(&pNetGenParam->NetworkMode, DHCPV6))
					{
						int ret = 0;
						DEBUG("get IPV6\n");
						ret = MainThread::Instance()->GetIPV6Addr_NEW(&strIpv6Param, RS_TRUE);

						if (ret == 0)
						{
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPV6, strIpv6Param, false);
							RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_IPV6, &strIpv6ParamBp, &strIpv6Param);
						}
					}
				}
#endif
			}
#else
            if (pNetGenParam->NetworkMode == DHCP || pNetGenParam->NetworkMode == PPPOE ||
                pNetGenParam->NetworkMode == WIFI || pNetGenParam->NetworkMode == DHCPV6)
            {
                std::string strIpAddr = GetDevIpAddr(NULL, "eth0");
                if (strIpAddr.empty())
                {
                    strIpAddr = NetParamArrayToString(pNetGen.IPAddr);
                }

                rep.AddMember(ndIPAddress, strIpAddr, &wanObj);
                if (CHK_BIT(&pNetGenParam->NetworkMode, DHCP))
                {
                    rep.AddMember(ndDhcp, 1, &wanObj);
                }
                else
                {
                    rep.AddMember(ndDhcp, 0, &wanObj);
                }

                std::string strNetMask = GetDevNetMask(NULL, "eth0");
                rep.AddMember(ndSubnetMask, strNetMask, &wanObj);
            }
            else // dhcp  pppoe
            {
                if (IPToString(Transfer, pNetGen.IPAddr))
                {
                    rep.AddMember(ndIPAddress, Transfer, &wanObj);
                    rep.AddMember(ndDhcp, 0, &wanObj);
                }

                if (IPToString(Transfer, pNetGen.Netmask))
                {
                    rep.AddMember(ndSubnetMask, Transfer, &wanObj);
                }
            }
#endif

            RS_U8 u8GateWay[4] = {0};
            if (CHK_BIT(&pNetGenParam->NetworkMode, DHCP) || CHK_BIT(&pNetGenParam->NetworkMode, PPPOE) ||
                CHK_BIT(&pNetGenParam->NetworkMode, WIFI))
            {
            	#if defined(_SUPPORT_NETWORK_WIFI_56X_)
				if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
				{
					GetGateWayFromFile(u8GateWay, "wlan0");
				}
				else
				{
					GetGateWayFromFile(u8GateWay, "eth0");
				}
				#else
                GetGateWayFromFile(u8GateWay, "eth0");
				#endif
            }
            else
            {
                rs_memcpy_s(u8GateWay, sizeof(u8GateWay), pNetGen.Gateway, sizeof(pNetGen.Gateway));
            }

            if (IPToString(Transfer, u8GateWay))
            {
                rep.AddMember(ndGateway, Transfer, &wanObj);
            }

            RS_U8 u8Dns1[4] = {0};
            if (GetDnsAddr(u8Dns1) < 0)
            {
                RS_U8 u8ipv4Dns[2][4];
                MainThread::Instance()->GetIpv4DnsAddr(u8ipv4Dns[0], sizeof(u8ipv4Dns[0]), u8ipv4Dns[1], sizeof(u8ipv4Dns[1]));

                if (strlen((char *)u8ipv4Dns[0]))
                {
                    if (IPToString(Transfer, u8ipv4Dns[0]))
                    {
                        rep.AddMember(ndDns1, Transfer, &wanObj);
                    }
                }

                if (IPToString(Transfer, pNetGen.Dns2))
                {
                    rep.AddMember(ndDns2, Transfer, &wanObj);
                }
            }
            else
            {
                if (IPToString(Transfer, u8Dns1))
                {
                    rep.AddMember(ndDns1, Transfer, &wanObj);
                }

                if (IPToString(Transfer, pNetGen.Dns2))
                {
                    rep.AddMember(ndDns2, Transfer, &wanObj);
                }
            }

#if !defined(__PLATFORM_MTK_SSC335X__) && !defined(__PLATFORM_NT9856X__)
            if (cpstFuncSwitch->IPV6Enable)
            {
                RS_S8 tmpGW[128] = {0};

                if (CHK_BIT(&pNetGenParam->NetworkMode, DHCPV6))
                {
                    rep.AddMember(ndipv6_prefixlen, strIpv6Param.prefixlen, &wanObj);
                    Transfer = strIpv6Param.Global_ipv6_addr;
                    rep.AddMember(ndipv6_address, Transfer, &wanObj);
                    rs_sprintf_s(tmpGW, sizeof(tmpGW), "%s/%d", strIpv6Param.Global_ipv6_addr, strIpv6Param.prefixlen);
                    Transfer = tmpGW;
                    rep.AddMember(ndipv6_gateway, Transfer, &wanObj);
                }
                else
                {
                    rep.AddMember(ndipv6_prefixlen, strIpv6Param.prefixlen, &wanObj);
                    Transfer = strIpv6Param.Local_ipv6_addr;
                    rep.AddMember(ndipv6_address, Transfer, &wanObj);
                    rs_sprintf_s(tmpGW, sizeof(tmpGW), "%s/%d", strIpv6Param.Local_ipv6_addr, strIpv6Param.prefixlen);
                    Transfer = tmpGW;
                    rep.AddMember(ndipv6_gateway, Transfer, &wanObj);
                }

                RS_U8 ipv6dns[2][40] = {0};
                MainThread::Instance()->GetIpv6DnsAddr(ipv6dns[0], sizeof(ipv6dns[0]), ipv6dns[1], sizeof(ipv6dns[1]));

                if (strlen((char *)ipv6dns[0]) != 0)
                {
                    RS_S8 tmpip[40] = {0};
                    rs_memcpy_s(tmpip, sizeof(ipv6dns[0]), ipv6dns[0], sizeof(ipv6dns[0]));
                    Transfer = tmpip;
                    rep.AddMember(ndipv6_Dns1, Transfer, &wanObj);
                }
                else
                {
                    if (strlen(strIpv6Param.ipv6_dns1_addr))
                    {
                        Transfer = strIpv6Param.ipv6_dns1_addr;
                        rep.AddMember(ndipv6_Dns1, Transfer, &wanObj);
                        MainThread::Instance()->SetIpv6Dns(strIpv6Param.ipv6_dns1_addr);
                    }
                    else
                    {
                        char tmp[40] = "2001:4860:4860::8888";
                        Transfer = tmp;
                        rep.AddMember(ndipv6_Dns1, Transfer, &wanObj);
                        MainThread::Instance()->SetIpv6Dns(tmp);
                    }
                }

                if (strlen((char *)ipv6dns[1]) != 0)
                {
                    RS_S8 tmpip[40] = {0};
                    rs_memcpy_s(tmpip, sizeof(ipv6dns[1]), ipv6dns[1], sizeof(ipv6dns[1]));
                    Transfer = tmpip;
                    rep.AddMember(ndipv6_Dns2, Transfer, &wanObj);
                }
                else
                {
                    if (strlen(strIpv6Param.ipv6_dns2_addr))
                    {
                        Transfer = strIpv6Param.ipv6_dns2_addr;
                        rep.AddMember(ndipv6_Dns2, Transfer, &wanObj);
                        MainThread::Instance()->SetIpv6Dns(strIpv6Param.ipv6_dns2_addr);
                    }
                    else
                    {
                        char tmp2[40] = "2001:4860:4860::8844";
                        Transfer = tmp2;
                        rep.AddMember(ndipv6_Dns2, Transfer, &wanObj);
                        MainThread::Instance()->SetIpv6Dns(tmp2);
                    }
                }
            }
#endif

            rep.AddMember(ndmain_MulticastEnable, pstMulticastParam->MulticastSwitch, &wanObj);
            Transfer = pMulticastParam.MainMulticastAddr;
            rep.AddMember(ndmain_MulticastAddress, Transfer, &wanObj);
            rep.AddMember(ndmain_MulticastPort, pMulticastParam.MainMulticastPort, &wanObj);

            rep.AddMember(ndWan, wanObj);

            hl::json::Value objectArray(hl::json::kArrayType);
            RS_U16 tInnerPorts[4] = {pNetGenParam->WebPort, pNetGenParam->ClientPort,
                                          (RS_U16)pstHttpsParam->HttpsPort, pstRtspParam->RtspPort};
			
#ifdef _SUPPORT_UPNP_
            RS_U16 tExtoutPorts[RUSE_BOTTON] = {pNetGenParam->u16WebPortEx, pNetGenParam->u16ClientPortEx,
                                                pNetGenParam->u16httpsPortEx, pNetGenParam->u16RtspPortEx};
            int tPortState[RUSE_BOTTON] = {0, 0, 0, 0};

            for (int i = 0; i < RUSE_BOTTON; ++i)
            {
                tPortState[i] = Intf_UPnP::Instance()->checkExternPortVaild((RSIPC_UPnP_STATUS_E)i);
            }

            tExtoutPorts[0] = Intf_UPnP::Instance()->checkExternWebPort();
            tExtoutPorts[1] = Intf_UPnP::Instance()->checkExternClientPort();
            tExtoutPorts[2] = Intf_UPnP::Instance()->checkExternHttpsPort();
            tExtoutPorts[3] = Intf_UPnP::Instance()->checkExternRtspPort();
#endif

            for (int i = 0; i < 4; ++i)
            {
                if (i == 1 || i == 0)
                    continue;

                hl::json::Value objWebPort(rapidjson::kObjectType);

                rep.AddMember(ndPortType, i, &objWebPort);
                rep.AddMember(ndProtocol, 0, &objWebPort);
                rep.AddMember(ndInternalPort, tInnerPorts[i], &objWebPort);
				
#ifdef _SUPPORT_UPNP_		
                if(ndUpnp, pNetGenParam->NewUseUPNP[i] == 1)
                {
                    rep.AddMember(ndExtPort, tExtoutPorts[i] > 0 ? tExtoutPorts[i] : tInnerPorts[i], &objWebPort);
                }
                else
                {
                    if(i == 0)
                    {
                        rep.AddMember(ndExtPort, pNetGenParam->u16WebPortEx, &objWebPort);
                    }
                    else if(i == 2)
                    {
                        rep.AddMember(ndExtPort, pNetGenParam->u16httpsPortEx, &objWebPort);
                    }
                    else if(i == 3)
                    {
                        rep.AddMember(ndExtPort, pNetGenParam->u16RtspPortEx, &objWebPort);
                    }
                }
                rep.AddMember(ndUpnpStatus, tPortState[i], &objWebPort);
                rep.AddMember(ndMapingStrategy, pNetGenParam->NewUPnPAuto[i], &objWebPort);
                rep.AddMember(ndUpnp, pNetGenParam->NewUseUPNP[i], &objWebPort);
#endif
                rep.AddMember(ndPortItem, objWebPort, &objectArray);
            }

            rep.AddMember(ndPort, ndPortItem, objectArray);
			
#ifdef _SUPPORT_UPNP_
            rep.AddMember(ndUpnpExternIP, Intf_UPnP::Instance()->checkExternIPAdrress());
#endif

            int tmp = CHK_BIT(&pNetGenParam->NetworkMode, PPPOE) ? 1 : 0;
            rep.AddMember(ndEnable, tmp, &objPPPoE);
            Transfer = pNetGen.PPPOEuser;
            rep.AddMember(ndUser, Transfer, &objPPPoE);
            Transfer = "";
            rep.AddMember(ndPassword, Transfer, &objPPPoE);
            rep.AddMember(ndPasswordEmpty, strlen(pNetGen.Password) ? false : true, &objPPPoE);
            rep.AddMember(ndPppoeNewStruct, true, &objPPPoE);

            std::string strIpAddr = GetDevIpAddr(NULL, "ppp0");
            if (strIpAddr.empty())
            {
                strIpAddr = NetParamArrayToString(pNetGen.IPAddr);
            }

            rep.AddMember(ndIPAddress, strIpAddr, &objPPPoE);
            rep.AddMember(ndPPPoE, objPPPoE);

#if defined(_SUPPORT_NETWORK_WIFI_) || defined(_SUPPORT_NETWORK_WIFI_56X_)
			#if defined(_SUPPORT_NETWORK_WIFI_56X_)
			if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
			#endif
			{
				const IpcSysJsonPara::NewWifiParam_t *pstWifi = NULL;
				GetStructPtrM(pstWifi, IpcSysJsonPara::NewWifiParam_t, IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
				hl::json::Value objWifi(hl::json::kObjectType);

				rep.AddMember(ndEnable, pstWifi->wifiSwitch, &objWifi);
				rep.AddMember(ndWifiNetMode, pstWifi->netMode, &objWifi);

				if (pstWifi->netMode == WIRELESS_DHCP)
				{
					strIpAddr = GetDevIpAddr(NULL, "wlan0");
					rep.AddMember(ndIPAddress, strIpAddr, &objWifi);

					std::string strNetMask = GetDevNetMask(NULL, "wlan0");
					if (strNetMask.empty())
					{
						strNetMask = GetDevNetMask(NULL, "eth0");
					}
					rep.AddMember(ndSubnetMask, strNetMask, &objWifi);
					rs_memcpy_s(u8GateWay, sizeof(u8GateWay), pstWifi->gateway, sizeof(pstWifi->gateway));
					GetGateWayFromFile(u8GateWay, "wlan0");

					if (IPToString(Transfer, u8GateWay))
					{
						rep.AddMember(ndGateway, Transfer, &objWifi);
					}
				}
				else
				{
					if (IPToString(Transfer, (RS_U8 *)pstWifi->ip))
					{
						rep.AddMember(ndIPAddress, Transfer, &objWifi);
					}

					if (IPToString(Transfer, (RS_U8 *)pstWifi->netmask))
					{
						rep.AddMember(ndSubnetMask, Transfer, &objWifi);
					}

					if (IPToString(Transfer, (RS_U8 *)pstWifi->gateway))
					{
						rep.AddMember(ndGateway, Transfer, &objWifi);
					}
				}

				Transfer = pstWifi->ssid;
				rep.AddMember(ndSSID, Transfer, &objWifi);
				Transfer = "";  
				rep.AddMember(ndPassword, Transfer, &objWifi);
				Transfer = pstWifi->pwd;
				rep.AddMember(ndPasswordEmpty, Transfer.length() ? false : true, &objWifi);

				if (pstWifi->wifiSwitch == false)
				{
					rep.AddMember(ndWifiStatus, false, &objWifi);
				}
				else
				{
					
					#ifdef _SUPPORT_NETWORK_WIFI_56X_
					rep.AddMember(ndWifiStatus, WifiManage::Instance()->GetWifiConnectStatus() == 1 ? true : false, &objWifi);
					#else
					rep.AddMember(ndWifiStatus, pCMainThread()->m_stRemoteWifiStatus.RetVal ? true : false, &objWifi);
					#endif
				}

				rep.AddMember(ndWifi, objWifi);
			}
#endif

#ifdef _SUPPORT_NETWORK_P2PPUSH_
#ifdef _SUPPORT_RSP2P_
            ReadOnlyparam_t stReadOnlyparam = {0};
            pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
            if (P2P_INVALID != MainThread::Instance()->GetP2pType() ||
                strlen((char *)stReadOnlyparam.rsIotId) > 0)
#else
            if (P2P_INVALID != MainThread::Instance()->GetP2pType())
#endif
            {
                if (pSysGenparam->P2PSwitch == 0 || pSysGenparam->P2PSwitch == 1)
                {
                    // rep.AddMember(ndP2PSwitch, 1);
                }
                else
                {
                    // rep.AddMember(ndP2PSwitch, 0);
                }
            }
#endif

#if defined(_UI_5_0_) && !defined(_SDK_SC335X_16M_)
            hl::json::Value encryptChn(hl::json::kArrayType);
            for (int ch = 0; ch < GetMaxChnNum(); ch++)
            {
                
                if(CHK_BIT(&pNetGenParam->VideoPwdTransfer, ch))
                {
                    rep.AddMember(ndChannelItem, ch, &encryptChn);
                }
            }
            rep.AddMember(ndVideoEncryptTransfer, ndChannelItem, encryptChn);
            rep.AddMember(ndAudioEncryptTransfer, pNetGenParam->AudioPwdTransfer);
           
#endif
            }
        }
        else if (type == ACTION_SET)
        {
            if (CHK_BIT_SHORT(&MainThread::Instance()->m_IPChangeFlag, 0))
            {
                return rep.SetRespond(0, "network params are configing!!!", "data_saving_busy");
            }

            httpoptlog::WebEventOptLog optlog(NET_CLT_NETSET, atoi(user_name.c_str()), remoteip);
#if defined(_SUPPORT_NETWORK_WIFI_) || defined(_SUPPORT_NETWORK_WIFI_56X_)
            IpcSysJsonPara::NewWifiParam_t WiFiParam, WiFiParambp;
            rs_memset_s(&WiFiParam, sizeof(WiFiParam), 0, sizeof(WiFiParam));
            rs_memset_s(&WiFiParambp, sizeof(WiFiParambp), 0, sizeof(WiFiParambp));
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, WiFiParam);
            rs_memcpy_s(&WiFiParambp, sizeof(WiFiParam), &WiFiParam, sizeof(WiFiParam));
#endif

            MainThread::Instance()->m_IPChangeFlag = 0;
            SET_BIT_SHORT(&pCMainThread()->m_IPChangeFlag, 0);

            IpcSysJsonPara::NetGeneralParam_t netParam, netParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, netParam);
            rs_memcpy_s(&netParamBp, sizeof(netParam), &netParam, sizeof(netParam));

            IpcSysJsonPara::HttpsParam_t httpsParam, httpsParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS, httpsParam);
            rs_memcpy_s(&httpsParamBp, sizeof(IpcSysJsonPara::HttpsParam_t), &httpsParam, sizeof(IpcSysJsonPara::HttpsParam_t));

            IpcSysJsonPara::MulticastParam_t multiParam, multiParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MULTICAST, multiParam);
            rs_memcpy_s(&multiParamBp, sizeof(multiParam), &multiParam, sizeof(multiParam));

            IpcSysJsonPara::Ipv6setting_t ipv6Param, ipv6ParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPV6, ipv6Param);
            rs_memcpy_s(&ipv6ParamBp, sizeof(IpcSysJsonPara::Ipv6setting_t), &ipv6Param, sizeof(IpcSysJsonPara::Ipv6setting_t));

            IpcSysJsonPara::RtspParam_t rtspParam, rtspParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, rtspParam);
            rs_memcpy_s(&rtspParamBp, sizeof(IpcSysJsonPara::RtspParam_t), &rtspParam, sizeof(IpcSysJsonPara::RtspParam_t));

            IpcSysJsonPara::SysGeneralParam_t SysGenparam, SysGenparamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, SysGenparam);
            rs_memcpy_s(&SysGenparamBp, sizeof(IpcSysJsonPara::SysGeneralParam_t), &SysGenparam, sizeof(IpcSysJsonPara::SysGeneralParam_t));

            IpcSysJsonPara::Net3GParam_t Net3GParam, Net3GParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_3G, Net3GParam);
            rs_memcpy_s(&Net3GParamBp, sizeof(IpcSysJsonPara::Net3GParam_t), &Net3GParam, sizeof(IpcSysJsonPara::Net3GParam_t));

#if defined(_SUPPORT_NETWORK_WIFI_) || defined(_SUPPORT_NETWORK_WIFI_56X_)
			#if defined(_SUPPORT_NETWORK_WIFI_56X_)
			if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
			#endif
			{
				const hl::json::Value &objWifi = rep.FindMember(ndWifi, bFind);

				if (bFind && objWifi.IsObject())
				{
					if (rep.FindMember(ndEnable, nValue, &objWifi))
					{
						WiFiParam.wifiSwitch = nValue ? true : false;

						if (nValue == true)
						{
							netParam.NetworkMode = 0;
	#ifdef _UI_5_0_
							netParam.NetworkMode = netParamBp.NetworkMode;
							SET_BIT(&netParam.NetworkMode, WIFI);
	#else
							netParam.NetworkMode = WIFI;
	#endif
						}
						else
						{
							netParam.NetworkMode = 0;
	#ifdef _UI_5_0_
							netParam.NetworkMode = netParamBp.NetworkMode;
							CLR_BIT(&netParam.NetworkMode, WIFI);
	#else
							netParam.NetworkMode = STATIC;
	#endif
						}
					}

					if (rep.FindMember(ndWifiNetMode, nValue, &objWifi))
					{
						WiFiParam.netMode = nValue;
					}

					if (rep.FindMember(ndIPAddress, Transfer, &objWifi))
					{
						if (!parseIP(Transfer))
						{
							return rep.SetRespond(0, "The request data error! <" + (ndIPAddress.ObjName() + " [" + Transfer + "]>"));
						}

						if (!stringToIP(Transfer, WiFiParam.ip))
						{
							return rep.SetRespond(0, "The request data error! <" + (ndIPAddress.ObjName() + " [" + Transfer + "]>"));
						}
					}

					if (rep.FindMember(ndSubnetMask, Transfer, &objWifi))
					{
						if (!stringToIP(Transfer, WiFiParam.netmask))
						{
							return rep.SetRespond(0, "The request data error! <" + (ndSubnetMask.ObjName() + " [" + Transfer + "]>"));
						}
					}

					if (rep.FindMember(ndGateway, Transfer, &objWifi))
					{
						if (!stringToIP(Transfer, WiFiParam.gateway))
						{
							return rep.SetRespond(0, "The request data error! <" + (ndGateway.ObjName() + " [" + Transfer + "]>"));
						}
					}

					if (rep.FindMember(ndSSID, Transfer, &objWifi))
					{
						if (Transfer.length() > 0)
						{
							if (Transfer.length() < 129)
							{
								rs_strcpy_s(WiFiParam.ssid, sizeof(WiFiParam.ssid), Transfer.c_str());
							}
							else
							{
								MainThread::Instance()->m_IPChangeFlag = 0;
								return rep.SetRespond(0, "The  Wifi SSID out of range !");
							}
						}
					}

					const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind, &objWifi);
					if (bFind && objInfo.IsObject())
					{
						string peer_key;

						if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo) &&
							rep.FindMember(ndPeerKey, peer_key, &objInfo))
						{
							string out;

							if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out) && out.size())
							{
								if (out.length() > 0 && out.length() < 129)
								{
									rs_strcpy_s(WiFiParam.pwd, sizeof(WiFiParam.pwd), out.c_str());
								}
								else
								{
									MainThread::Instance()->m_IPChangeFlag = 0;
									return rep.SetRespond(0, "The  Wifi Password out of range !");
								}
							}
							else
							{
								Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
								rep.AddInValidMember(Transfer);
							}
						}
					}
				}
            }
#endif

            const hl::json::Value &objPPPoE = rep.FindMember(ndPPPoE, bFind);
            if (bFind && objPPPoE.IsObject())
            {
                httpoptlog::WebEventOptLog optlog(NET_CLT_NETSET, atoi(user_name.c_str()), remoteip, "PPPOE");
                if (rep.FindMember(ndEnable, nValue, &objPPPoE))
                {
                    if (nValue == true)
                    {
                        netParam.NetworkMode = 0;
#if defined(_UI_5_0_)
                        netParam.NetworkMode = netParamBp.NetworkMode;
                        SET_BIT(&netParam.NetworkMode, PPPOE);
#else
                        netParam.NetworkMode = PPPOE;
#endif

                        if (rep.FindMember(ndUser, Transfer, &objPPPoE))
                        {
                            if (Transfer.empty())
                            {
                                MainThread::Instance()->m_IPChangeFlag = 0;
                                return rep.SetRespond(0, "username empty!", "username_empty", 500);
                            }

                            if (nValue && Transfer.length() > 0 && Transfer.length() < 35)
                            {
                                MainThread::Instance()->m_IPChangeFlag = 0;
                                rs_strcpy_s(netParam.PPPOEuser, sizeof(netParam.PPPOEuser), Transfer.c_str());
                            }
                            else
                            {
                                MainThread::Instance()->m_IPChangeFlag = 0;
                                return rep.SetRespond(0, "The  username out of range !");
                            }
                        }
                        else
                        {
                            MainThread::Instance()->m_IPChangeFlag = 0;
                            return rep.SetRespond(0, "The request data error! <" + (ndUser.ObjName() + " [" + Transfer + "]>"));
                        }

                        const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind, &objPPPoE);
                        if (bFind && objInfo.IsObject())
                        {
                            string peer_key;

                            if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo) &&
                                rep.FindMember(ndPeerKey, peer_key, &objInfo))
                            {
                                string out;

                                if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out) && out.size())
                                {
                                    if (out.empty())
                                    {
                                        MainThread::Instance()->m_IPChangeFlag = 0;
                                        return rep.SetRespond(0, "password empty!", "password_empty", 500);
                                    }

                                    if (out.length() > 0 && out.length() < 35)
                                    {
                                        MainThread::Instance()->m_IPChangeFlag = 0;
                                        rs_strcpy_s(netParam.Password, sizeof(netParam.Password), out.c_str());
                                    }
                                    else
                                    {
                                        MainThread::Instance()->m_IPChangeFlag = 0;
                                        return rep.SetRespond(0, "The  password out of range !");
                                    }
                                }
                                else
                                {
                                    Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                                    rep.AddInValidMember(Transfer);
                                }
                            }
                        }
                    }
                    else
                    {
                        netParam.NetworkMode = 0;

#if defined(_UI_5_0_)
                        netParam.NetworkMode = netParamBp.NetworkMode;
                        CLR_BIT(&netParam.NetworkMode, PPPOE);
#else
                        netParam.NetworkMode = STATIC;
#endif

                        if (rep.FindMember(ndUser, Transfer, &objPPPoE))
                        {
                            if (Transfer.length() >= 0 && Transfer.length() < 35)
                            {
                                rs_strcpy_s(netParam.PPPOEuser, sizeof(netParam.PPPOEuser), Transfer.c_str());
                            }
                        }

                        const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind, &objPPPoE);
                        if (bFind && objInfo.IsObject())
                        {
                            string peer_key;

                            if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo) &&
                                rep.FindMember(ndPeerKey, peer_key, &objInfo))
                            {
                                string out;

                                if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out) && out.size())
                                {
                                    rs_strcpy_s(netParam.Password, sizeof(netParam.Password), out.c_str());
                                }
                                else
                                {
                                    Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                                    rep.AddInValidMember(Transfer);
                                }
                            }
                        }
                    }
                }
            }

            const hl::json::Value &wanObj = rep.FindMember(ndWan, bFind);

#ifndef _UI_5_0_
            if (netParam.NetworkMode != PPPOE)
#endif
            {
                if (rep.FindMember(ndDhcp, nValue, &wanObj))
                {
                    switch (nValue)
                    {
                    case 1:
                    {
                        netParam.NetworkMode = 0;
#if defined(_UI_5_0_)
                        netParam.NetworkMode = netParamBp.NetworkMode;
                        SET_BIT(&netParam.NetworkMode, DHCP);
                        CLR_BIT(&netParam.NetworkMode, STATIC);
#else
                        netParam.NetworkMode = DHCP;
#endif
                        break;
                    }
                    case 0:
                    default:
                    {
                        netParam.NetworkMode = 0;
#if defined(_UI_5_0_)
                        netParam.NetworkMode = netParamBp.NetworkMode;
                        SET_BIT(&netParam.NetworkMode, STATIC);
                        CLR_BIT(&netParam.NetworkMode, DHCP);
#else
                        netParam.NetworkMode = STATIC;
#endif
                        break;
                    }
                    }
                }

                if (rep.FindMember(ndDhcpv6, nValue, &wanObj))
                {
                    switch (nValue)
                    {
                    case 1:
                    {
                        SET_BIT(&netParam.NetworkMode, DHCPV6);
                        break;
                    }
                    case 0:
                    default:
                    {
                        CLR_BIT(&netParam.NetworkMode, DHCPV6);
                        break;
                    }
                    }
                }
            }

            DEBUG("newNewMode=0x%x, oldNewMode=0x%x", netParam.NetworkMode, netParamBp.NetworkMode);

            if (rep.FindMember(ndIPAddress, Transfer, &wanObj))
            {
                if (!parseIP(Transfer))
                {
                    MainThread::Instance()->m_IPChangeFlag = 0;
                    return rep.SetRespond(0, "The request data error! <" + (ndIPAddress.ObjName() + " [" + Transfer + "]>"));
                }

                if (!stringToIP(Transfer, netParam.IPAddr))
                {
                    MainThread::Instance()->m_IPChangeFlag = 0;
                    return rep.SetRespond(0, "The request data error! <" + (ndIPAddress.ObjName() + " [" + Transfer + "]>"));
                }
            }
            else
            {
                #if defined(_SUPPORT_NETWORK_WIFI_56X_)
                std::string strIpAddr;
                if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
                {
                    strIpAddr = GetDevIpAddr(NULL, "wlan0");
                }
                else
                {
                    strIpAddr = GetDevIpAddr(NULL, "eth0");	
                }
                #else
                std::string strIpAddr = GetDevIpAddr(NULL, "eth0");
                #endif
				stringToIP(strIpAddr, netParam.IPAddr);
                stringToIP(strIpAddr, netParamBp.IPAddr);
            }

            if (rep.FindMember(ndSubnetMask, Transfer, &wanObj))
            {
                if (!stringToIP(Transfer, netParam.Netmask))
                {
                    MainThread::Instance()->m_IPChangeFlag = 0;
                    return rep.SetRespond(0, "The request data error! <" + (ndSubnetMask.ObjName() + " [" + Transfer + "]>"));
                }
            }
            else
            {
                #if defined(_SUPPORT_NETWORK_WIFI_56X_)
                std::string strNetMask;
                if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
                {
                    strNetMask = GetDevNetMask(NULL, "wlan0");
                }
                else
                {
                    strNetMask = GetDevNetMask(NULL, "eth0");	
                }
                #else
                std::string strNetMask = GetDevNetMask(NULL, "eth0");
                #endif
                stringToIP(strNetMask, netParam.Netmask);
                stringToIP(strNetMask, netParamBp.Netmask);
            }

            if (rep.FindMember(ndGateway, Transfer, &wanObj))
            {
                if (!stringToIP(Transfer, netParam.Gateway))
                {
                    MainThread::Instance()->m_IPChangeFlag = 0;
                    return rep.SetRespond(0, "The request data error! <" + (ndGateway.ObjName() + " [" + Transfer + "]>"));
                }
            }
            else
            { 
                RS_U8 u8GateWay[4] = {0};
                #if defined(_SUPPORT_NETWORK_WIFI_56X_)
				if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
				{
					GetGateWayFromFile(u8GateWay, "wlan0");
				}
				else
				{
					GetGateWayFromFile(u8GateWay, "eth0");
				}
				#else
                GetGateWayFromFile(u8GateWay, "eth0");
				#endif
                rs_memcpy_s(netParam.Gateway, sizeof(netParam.Gateway), u8GateWay, sizeof(u8GateWay));
                rs_memcpy_s(netParamBp.Gateway, sizeof(netParamBp.Gateway), u8GateWay, sizeof(u8GateWay));
            }

            RS_U8 u8ipv4Dns[2][4];
            MainThread::Instance()->GetIpv4DnsAddr(u8ipv4Dns[0], sizeof(u8ipv4Dns[0]), u8ipv4Dns[1], sizeof(u8ipv4Dns[1]));		
            if (rep.FindMember(ndDns1, Transfer, &wanObj))
            {
                if (!stringToIP(Transfer, netParam.Dns1))
                {
                    MainThread::Instance()->m_IPChangeFlag = 0;
                    return rep.SetRespond(0, "The request data error! <" + (ndDns1.ObjName() + " [" + Transfer + "]>"));
                }
            }
            else
            { 
                rs_memcpy_s(netParam.Dns1, sizeof(netParam.Dns1), u8ipv4Dns[0], sizeof(u8ipv4Dns[0]));
                rs_memcpy_s(netParamBp.Dns1, sizeof(netParamBp.Dns1), u8ipv4Dns[0], sizeof(u8ipv4Dns[0]));
                
            }
            if (rep.FindMember(ndDns2, Transfer, &wanObj))
            {
                if (!stringToIP(Transfer, netParam.Dns2))
                {
                    MainThread::Instance()->m_IPChangeFlag = 0;
                    return rep.SetRespond(0, "The request data error! <" + (ndDns2.ObjName() + " [" + Transfer + "]>"));
                }
            }
            else
            {
                rs_memcpy_s(netParam.Dns2, sizeof(netParam.Dns2), u8ipv4Dns[1], sizeof(u8ipv4Dns[1]));
                rs_memcpy_s(netParamBp.Dns2, sizeof(netParamBp.Dns2), u8ipv4Dns[1], sizeof(u8ipv4Dns[1]));
            }

            if (cpstFuncSwitch->IPV6Enable)
            {
                if (rep.FindMember(ndipv6_prefixlen, nValue, &wanObj)) 
                {
                    if (nValue > 0 && nValue < 129)
                    {
                        ipv6Param.prefixlen = nValue;
                    }
                    else
                    {
                        MainThread::Instance()->m_IPChangeFlag = 0;
                        return rep.SetRespond(0, "The request data error! <" + (ndipv6_prefixlen.ObjName() + " [" + Transfer + "]>"));
                    }
                }

                if (rep.FindMember(ndipv6_address, Transfer, &wanObj))
                {
                    if (CheckIpv6Param(Transfer))
                    {
                        if (!CHK_BIT(&netParam.NetworkMode, DHCPV6))
                        {
                            rs_strcpy_s(ipv6Param.Local_ipv6_addr, sizeof(ipv6Param.Local_ipv6_addr), Transfer.c_str());
                        }
                    }
                    else
                    {
                        MainThread::Instance()->m_IPChangeFlag = 0;
                        return rep.SetRespond(0, "The request data error! <" + (ndipv6_address.ObjName() + " [" + Transfer + "]>"));
                    }
                }

                if (rep.FindMember(ndipv6_Dns1, Transfer, &wanObj))
                {
                    MainThread::Instance()->SetIpv4Dns(RS_TRUE);

                    if (CheckIpv6Param(Transfer))
                    {
                        rs_strcpy_s(ipv6Param.ipv6_dns1_addr, sizeof(ipv6Param.ipv6_dns1_addr), Transfer.c_str())
                            MainThread::Instance()->SetIpv6Dns(ipv6Param.ipv6_dns1_addr);
                        DEBUG("ipv6Param.ipv6_dns1_addr = %s", ipv6Param.ipv6_dns1_addr);
                    }
                    else
                    {
                        MainThread::Instance()->m_IPChangeFlag = 0;
                        return rep.SetRespond(0, "The request data error! <" + (ndipv6_Dns1.ObjName() + " [" + Transfer + "]>"));
                    }
                }

                if (rep.FindMember(ndipv6_Dns2, Transfer, &wanObj))
                {
                    if (CheckIpv6Param(Transfer))
                    {
                        rs_strcpy_s(ipv6Param.ipv6_dns2_addr, sizeof(ipv6Param.ipv6_dns2_addr), Transfer.c_str());
                        MainThread::Instance()->SetIpv6Dns(ipv6Param.ipv6_dns2_addr);
                        DEBUG("ipv6Param.ipv6_dns2_addr = %s", ipv6Param.ipv6_dns2_addr);
                    }
                    else
                    {
                        MainThread::Instance()->m_IPChangeFlag = 0;
                        return rep.SetRespond(0, "The request data error! <" + (ndipv6_Dns2.ObjName() + " [" + Transfer + "]>"));
                    }
                }
            }

            if (rep.FindMember(ndmain_MulticastEnable, nValue, &wanObj))
            {
                multiParam.MulticastSwitch = nValue;
            }

            if (rep.FindMember(ndmain_MulticastPort, nValue, &wanObj))
            {
                multiParam.MainMulticastPort = nValue;
            }

            if (multiParam.MulticastSwitch == 1 && rep.FindMember(ndmain_MulticastAddress, Transfer, &wanObj))
            {
                if (Transfer.length() >= 7 && Transfer.length() <= 15)
                {
                    int ret = 0;
                    int ip1, ip2, ip3, ip4;
                    ret = sscanf(Transfer.c_str(), "%03d.%03d.%03d.%03d", &ip1, &ip2, &ip3, &ip4);

                    if (ret != 4)
                    {
                        MainThread::Instance()->m_IPChangeFlag = 0;
                        return rep.SetRespond(0, "The request data error! <" + (ndIPAddress.ObjName() + " [" + Transfer + "]>"));
                    }

                    if (ip1 < 224 || ip1 > 239)
                    {
                        MainThread::Instance()->m_IPChangeFlag = 0;
                        return rep.SetRespond(0, "The request data error! <" + (ndIPAddress.ObjName() + " [" + Transfer + "]>"));
                    }

                    if (ip2 > 255 || ip3 > 255 || ip4 > 255)
                    {
                        MainThread::Instance()->m_IPChangeFlag = 0;
                        return rep.SetRespond(0, "The request data error! <" + (ndIPAddress.ObjName() + " [" + Transfer + "]>"));
                    }

                    rs_memset_s(multiParam.MainMulticastAddr, sizeof(multiParam.MainMulticastAddr), 0, sizeof(multiParam.MainMulticastAddr));
                    rs_strcpy_s(multiParam.MainMulticastAddr, sizeof(multiParam.MainMulticastAddr), Transfer.c_str());
                    rs_memset_s(multiParam.AudioMulticastAddr, sizeof(multiParam.AudioMulticastAddr), 0, sizeof(multiParam.AudioMulticastAddr));
                    rs_strcpy_s(multiParam.AudioMulticastAddr, sizeof(multiParam.AudioMulticastAddr), Transfer.c_str());
                }
            }

            const hl::json::Value &objectArray = rep.FindMember(ndPort, bFind);
            if (bFind && objectArray.IsArray())
            {
                int i = 0;
                int len = objectArray.Size();

                for (i = 0; i < len; i++)
                {
                    const hl::json::Value &obj = objectArray[i];

                    if (rep.FindMember(ndPortType, nValue, &obj))
                    {
                        int type = nValue;

                        if (type == 0) // web
                        {
                            if (rep.FindMember(ndInternalPort, nValue, &obj))
                            {
                                netParam.WebPort = nValue;
                            }
						#ifdef _SUPPORT_UPNP_
                            if (rep.FindMember(ndExtPort, nValue, &obj))
                            {
                                netParam.u16WebPortEx = nValue;
                            }

                            if (rep.FindMember(ndUpnp, nValue, &obj))
                            {
                                netParam.NewUseUPNP[0] = nValue;
                            }

                            if (rep.FindMember(ndMapingStrategy, nValue, &obj))
                            {
                                netParam.NewUPnPAuto[0] = nValue;
                            }
						#endif
                        }
                        else if (type == 1) // client
                        {
                            if (rep.FindMember(ndInternalPort, nValue, &obj))
                            {
                                netParam.ClientPort = nValue;
                            }
						#ifdef _SUPPORT_UPNP_
                            if (rep.FindMember(ndExtPort, nValue, &obj))
                            {
                                netParam.u16ClientPortEx = nValue;
                            }

                            if (rep.FindMember(ndUpnp, nValue, &obj))
                            {
                                netParam.NewUseUPNP[1] = nValue;
                            }

                            if (rep.FindMember(ndMapingStrategy, nValue, &obj))
                            {
                                netParam.NewUPnPAuto[1] = nValue;
                            }
						#endif
                        }
                        else if (type == 2) // https
                        {
                            if (rep.FindMember(ndInternalPort, nValue, &obj))
                            {
                                httpsParam.HttpsPort = nValue;
                            }
                            else
                            {
                                netParam.httpsPort = 443;
                            }
					#ifdef _SUPPORT_UPNP_
                            if (rep.FindMember(ndExtPort, nValue, &obj))
                            {
                                netParam.u16httpsPortEx = nValue;
                            }

                            if (rep.FindMember(ndUpnp, nValue, &obj))
                            {
                                netParam.NewUseUPNP[2] = nValue;
                            }

                            if (rep.FindMember(ndMapingStrategy, nValue, &obj))
                            {
                                netParam.NewUPnPAuto[2] = nValue;
                            }
					#endif
                        }
                        else if (type == 3) // rtsp
                        {
                            if (rep.FindMember(ndInternalPort, nValue, &obj))
                            {
                                rtspParam.RtspPort = nValue;
                            }
						#ifdef _SUPPORT_UPNP_
                            if (rep.FindMember(ndExtPort, nValue, &obj))
                            {
                                netParam.u16RtspPortEx = nValue;
                            }

                            if (rep.FindMember(ndUpnp, nValue, &obj))
                            {
                                netParam.NewUseUPNP[3] = nValue;
                            }

                            if (rep.FindMember(ndMapingStrategy, nValue, &obj))
                            {
                                netParam.NewUPnPAuto[3] = nValue;
                            }
						#endif
                        }
                    }
                }

                netParam.UseUPNP = 0;

                for (i = 0; i < 4; i++)
                {
                    if (1 == netParam.NewUseUPNP[i])
                    {
                        netParam.UseUPNP = 1;
                    }
                }
            }

#ifdef _SUPPORT_NETWORK_P2PPUSH_
            RS_U8 P2PSwitchChange = 0;
#ifdef _SUPPORT_RSP2P_
            ReadOnlyparam_t stReadOnlyparam = {0};
            pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
            if (P2P_INVALID != MainThread::Instance()->GetP2pType() ||
                strlen((char *)stReadOnlyparam.rsIotId) > 0)
#else
            if (P2P_INVALID != MainThread::Instance()->GetP2pType())
#endif
            {
                // if (rep.FindMember(ndP2PSwitch, nValue))
                // {
                //     if ((nValue && (SysGenparam.P2PSwitch == 2)) || (!nValue && (SysGenparam.P2PSwitch != 2)))
                //     {
                //         P2PSwitchChange = 1;
                //     }

                //     if (nValue)
                //     {
                //         SysGenparam.P2PSwitch = 1;
                //     }
                //     else
                //     {
                //         SysGenparam.P2PSwitch = 2;
                //     }
                // }
            }
#endif

            if (rep.FindMember(ndConnectionProtocol, nValue, &wanObj))
            {
                Net3GParam.ConnectProcotol = nValue;
            }

#if defined(_UI_5_0_) && !defined(_SDK_SC335X_16M_)
            bool isneedchangeEncrypt = true;
            auto it = MainThread::Instance()->m_mapNVRSid.find(sid);
            if (it != MainThread::Instance()->m_mapNVRSid.end())
            {
                isneedchangeEncrypt = false;
            }

            list<int> lstChannel;
            if (rep.FindMember(ndVideoEncryptTransfer, ndChannelItem, lstChannel) && isneedchangeEncrypt)
            {
               netParam.VideoPwdTransfer = 0;
                for (auto &iter : lstChannel)
                    SET_BIT(&netParam.VideoPwdTransfer, iter);
            }

            if (rep.FindMember(ndAudioEncryptTransfer, nValue) && isneedchangeEncrypt)
            {
                netParam.AudioPwdTransfer = nValue;
            }

#endif
            if (rep.HasInValidMember())
            {
                optlog.SetOpResult(RE_PARAMETER_ERROR);
                MainThread::Instance()->m_IPChangeFlag = 0;
                return rep.SetRespond(0, "The request data error!");
            }

            /////port conflict/////
            std::vector<RS_U32> vu32Port;
            GetConflictPort(&netParam, IpcSysJsonPara::TYPE_NETWORK_GRNERAL, &vu32Port);
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, &vu32Port);
            GetConflictPort(&httpsParam, IpcSysJsonPara::TYPE_NETWORK_HTTPS, &vu32Port);
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_FTP_NEW, &vu32Port);
            GetConflictPort(&rtspParam, IpcSysJsonPara::TYPE_NETWORK_RTSP, &vu32Port);
            GetConflictPort(&multiParam, IpcSysJsonPara::TYPE_NETWORK_MULTICAST, &vu32Port);
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_ONVIF, &vu32Port);
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_SNMP, &vu32Port);

            if (CheckPortConflict(vu32Port))
            {
                MainThread::Instance()->m_IPChangeFlag = 0;
                return rep.SetRespond(0, "network_port_conflict!", "network_port_conflict");
            }

#if defined(_SUPPORT_NETWORK_WIFI_) || defined(_SUPPORT_NETWORK_WIFI_56X_)
			#if defined(_SUPPORT_NETWORK_WIFI_56X_)
			if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
			#endif
			{
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, WiFiParam, false);
				RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, &WiFiParambp, &WiFiParam);
			}
#endif

            if (netParam.WebPort != netParamBp.WebPort)
            {
                SET_BIT_SHORT(&MainThread::Instance()->m_IPChangeFlag, 4);
            }

            if (0 != memcmp(&netParam, &netParamBp, sizeof(IpcSysJsonPara::NetGeneralParam_t)))
            {
                if (CheckIPadress(netParam.IPAddr, netParam.Netmask, netParam.Gateway) == RS_FALSE)
                {
                    pCMainThread()->m_IPChangeFlag = 0;
                    return rep.SetRespond(0, "net_config_invalid", "err_net_config_invalid", 400);
                }

                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, netParam, false);
                if (checkExceptVideoPwdParamChanged(&netParamBp, &netParam)) 
                {
                    SET_BIT_SHORT(&MainThread::Instance()->m_IPChangeFlag, 1);
                }
                else
                {
                    MainThread::Instance()->m_IPChangeFlag = 0;
                }
            }

            if (rtspParam.RtspPort != rtspParamBp.RtspPort)
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, rtspParam, false);

                if (rtspParam.RtspSwitch == SWITCH_ON)
                {
                    SET_BIT_SHORT(&MainThread::Instance()->m_IPChangeFlag, 2);
                }
            }

            if (httpsParam.HttpsPort != httpsParamBp.HttpsPort)
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS, httpsParam, false);
                SET_BIT_SHORT(&MainThread::Instance()->m_IPChangeFlag, 3);
            }

            bool isSaveFlash = false;
			if(memcmp(&SysGenparam, &SysGenparamBp, sizeof(SysGenparam)) || memcmp(&multiParam, &multiParamBp, sizeof(multiParam)) || 
				memcmp(&ipv6Param, &ipv6ParamBp, sizeof(ipv6Param)) || memcmp(&Net3GParam, &Net3GParamBp, sizeof(Net3GParam)))
			{
				isSaveFlash = true;
			}

            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, SysGenparam, false);
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MULTICAST, multiParam, false);
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPV6, ipv6Param, false);
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_3G, Net3GParam, isSaveFlash);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_MULTICAST, &multiParamBp, &multiParam);

#ifndef __PLATFORM_MTK_SSC335X__
            if (cpstFuncSwitch->IPV6Enable)
            {
                if (!CHK_BIT(&netParam.NetworkMode, DHCPV6))
                {
                    MainThread::Instance()->SetIPV6Addr(&ipv6Param);
                }
            }
#endif

#ifdef _SUPPORT_NETWORK_P2PPUSH_
            if (P2PSwitchChange == 1)
            {
                if (SysGenparam.P2PSwitch == 2)
                {
                    if (!MainThread::Instance()->CloseP2P())
                    {
                        DEBUG("Close P2P is Failed");
                    }
                }
                else
                {
                    if (!MainThread::Instance()->OpenP2P())
                    {
                        DEBUG("Enable P2P is Failed");
                    }
                }

                P2PSwitchChange = 0;
            }
#endif

            if (MainThread::Instance()->m_IPChangeFlag != 0)
            {
                MainThread::Instance()->DelaySetNetParamter(&netParamBp, &netParam);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_GRNERAL, &netParamBp, &netParam);
            }

             
            if (netParam.NewUseUPNP[0] != netParamBp.NewUseUPNP[0] ||
                netParam.NewUseUPNP[1] != netParamBp.NewUseUPNP[1] ||
                netParam.NewUseUPNP[2] != netParamBp.NewUseUPNP[2] ||
                netParam.NewUseUPNP[3] != netParamBp.NewUseUPNP[3])
            {
                sleep(5);
            }

            rep.SetRespond(1);
        }
        else if (type == ACTION_TEST)
        {
            bool bFind = false;
            const hl::json::Value &wanObj = rep.FindMember(ndWan, bFind);

            if (bFind && rep.FindMember(ndIPAddress, Transfer, &wanObj))
            {
                if (!parseIP(Transfer))
                {
                    return rep.SetRespond(0, "The request data error! <" + (ndIPAddress.ObjName() + " [" + Transfer + "]>"));
                }

                if (MainThread::Instance()->checkIPConflict((char *)Transfer.c_str()) == 0)
                {
                    rep.SetRespond(1);
                }
                else
                {
                    rep.SetRespond(0, "address_conflicting", "err_address_conflicting");
                }
            }
            else
            {
                return rep.SetRespond(0, "The request data error!");
            }
        }
    }

    void action_rangeNetBaseConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_NetGeneralConfig);
    }

    void action_getNetBaseConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_NetGeneralConfig);
    }

    void action_setNetBaseConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_NetGeneralConfig);
    }

    void action_testNetBaseConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_TEST, AST_NetGeneralConfig);
    }

    static bool GetHttpsUploadRetVal(hl::certificate::__detail::upload_cert_code retVal, std::string &retStr)
    {
        char tempStr[][32] = {"upload_failed", "upload_success", "length_too_long",
                              "unsafe_siganature", "cert_key_not_match", "invalid_cert_time",
                              "invalid_private_key", "invalid_cert", "invalid_key_usage",
                              "invalid_cert_chain", "invalid_cacert", "invalid_cacert_time"};
        if (retVal >= hl::certificate::__detail::upload_failed &&
            retVal <= hl::certificate::__detail::invalid_cacert_time)
        {
            retStr = tempStr[retVal];
        }
        else
        {
            retStr = "unknow error";
        }

        return true;
    }

    void action_httpsConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, 0);

        if (!rep.IsValid(user_name))
            return;

        if ((ACTION_SET == type) && !(UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param)))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        string Transfer;
        int nValue = 0;

        ApiNode<bool> ndHttpsEnable("https_enable");
        ApiFixedNode<string, 2> ndFileType("file_type", list_of("Default")("Custom"), list_of(1)(0));
        ApiFixedNode<string, 3> ndOperate("operate", list_of("Install")("Uninstall")("Switch"), false, 0);
        ApiFixedNode<int, 2> ndFileExist("file_exist", list_of(0)(1), true, 0);
        ApiRangeNode<string> ca_file("ca_file", 0, 10 * 1024);
        ApiRangeNode<string> key_file("key_file", 0, 10 * 1024);
        ApiRangeNode<string> rootca_file("root_ca_file", 0, 10 * 1024);
        ApiRangeNode<string> subject("subject", 0, 128);
        ApiRangeNode<string> issuer("issuer", 0, 128);
        ApiRangeNode<string> not_before("not_before", 0, 128);
        ApiRangeNode<string> not_after("not_after", 0, 128);

        if (type == ACTION_RANGE)
        {
            // rep.AddMemberRange(ndHttpsEnable);
            rep.AddMemberRange(ndFileType);
            rep.AddMemberRange(ndFileExist);
            rep.AddMemberRange(ca_file);
            rep.AddMemberRange(key_file);
            rep.AddMemberRange(rootca_file);
            rep.AddMemberRange(ndOperate);
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::HttpsParam_t *pHttpsParam = NULL;
            GetStructPtrM(pHttpsParam, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);

            

            if (pHttpsParam->HttpsType) 
            {
                rep.AddMember(ndFileType, 0);
            }
            else 
            {
                rep.AddMember(ndFileType, 1);
            }

            // if (RSParamManger::self()->mbcertificate_param.user_cert.empty())
            if (pHttpsParam->fileExist == 0) 
            {
                rep.AddMember(ndFileExist, 0);
            }
            else
            {
                rep.AddMember(ndFileExist, 1);
                hl::certificate::cert_info info = hl::certificate::manager::user_cert_info();
                rep.AddMember(subject, info.subject);
                rep.AddMember(issuer, info.issuer);
                rep.AddMember(not_before, info.not_before);
                rep.AddMember(not_after, info.not_after);
            }
        }
        else if (type == ACTION_SET)
        {
            httpoptlog::WebEventOptLog optlog(NET_CLT_HTTPS, atoi(user_name.c_str()), remoteip);
            IpcSysJsonPara::HttpsParam_t HttpsParam, HttpsParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS, HttpsParam);
            rs_memcpy_s(&HttpsParamBp, sizeof(IpcSysJsonPara::HttpsParam_t), &HttpsParam, sizeof(IpcSysJsonPara::HttpsParam_t));
            hl::certificate::__detail::upload_cert_code itmpRet1;
            bool bswitch = false;
            string failreply;

            if (rep.FindMember(ndHttpsEnable, nValue))
                HttpsParam.HttpsSwitch = nValue ? SWITCH_ON : SWITCH_OFF;

            if (rep.FindMember(ndFileType, nValue))
            {
                if (nValue) // Default
                {
                    HttpsParam.HttpsType = 0;
                }
                else // Custom
                {
                    HttpsParam.HttpsType = 1;
                }
            }
            if (rep.FindMember(ndOperate, nValue, NULL))
            {
                int vv = nValue;
                std::string user_ca, root_ca, key_ca;

                if (vv == 0) // install
                {
                    if (rep.FindMember(ca_file, user_ca) && rep.FindMember(key_file, key_ca))
                    {
                        rep.FindMember(rootca_file, root_ca);
                        itmpRet1 = hl::certificate::manager::upload(user_ca, key_ca, std::string());
                        if (hl::certificate::__detail::upload_success == itmpRet1)
                        {
                            HttpsParam.fileExist = 1;
                        }
                        else
                        {
                            // failreply = "install_failed";
                            GetHttpsUploadRetVal(itmpRet1, failreply);
                            return rep.SetRespond(0, "install_failed", failreply, 400);
                        }
                    }
                    else
                    {
                        return rep.SetRespond(0, "Save parameter failed!", "param_error", 400);
                    }
                }
                else if (vv == 1) // uninstall
                {
                    // if (RSParamManger::self()->mbcertificate_param.is_self_signed)
                    if (HttpsParam.HttpsType) 
                    {
                        itmpRet1 = hl::certificate::manager::upload(std::string(), std::string(), std::string());

                        if (hl::certificate::__detail::upload_success == itmpRet1)
                        {
                            HttpsParam.fileExist = 0;
                        }
                        else
                        {
                            failreply = GetHttpsUploadRetVal(itmpRet1, failreply);
                            return rep.SetRespond(0, "uninstall_failed", failreply, 400);
                        }
                        HttpsParam.HttpsType = 0;
                    }
                    else
                    {
                        return rep.SetRespond(0, failreply, "uninstall_not_allow", 400);
                    }
                }
                else if (vv == 2) // switch type
                {
                    if (rep.FindMember(ndFileType, nValue, NULL))
                    {
                        bswitch = hl::certificate::manager::switching(nValue);
                        if (false == bswitch)
                        {
                            return rep.SetRespond(0, "switch_failed", "switch_failed", 400);
                        }

                        if (HttpsParam.HttpsType)
                        {
                            hl::certificate::cert_info info1 = hl::certificate::manager::user_cert_info();
                            CertificateRemainTime(info1.not_after);
                        }
                        else
                        {
                            std::string afertime;
                            CertificateRemainTime(afertime);
                        }
                    }
                    else
                    {
                        return rep.SetRespond(0, "switch parameter failed!", "param_error", 400);
                    }
                }
                else
                {
                    return rep.SetRespond(0, "Unknow parameter failed!", "param_error", 400);
                }
            }
            else
            {
                return rep.SetRespond(0, "operate parameter failed!", "param_error", 400);
            }

            Transfer.clear();

            if (rep.HasInValidMember())
            {
                return rep.SetRespond(0, "The request data error!", "param_error", 400);
            }

            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS, HttpsParam, true);
            rep.SetRespond(1);
        }
    }

    void action_rangeHttpsConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_Https);
    }

    void action_getHttpsConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_Https);
    }

    void action_setHttpsConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_Https);
    }

    void action_Ipv6Config(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        bool writelog = (type == ACTION_SET) ? true : false;
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, writelog);

        if (!rep.IsValid(user_name))
            return;

        if (ACTION_SET == type && !UserManage::checkAdminUser(user_name.c_str()))
        {
            rep.SetRespond(0, "No permission!", "no_permission");
            return;
        }

        ApiRangeNode<int> ndprefixlen("prefixlen", 1, 127);
        ApiRangeNode<string> ndipv6_ip_address("local_ipv6_addr", 14, 39);
        ApiRangeNode<string> ndipv6_gateway("global_ipv6_addr", 7, 39);
        string Transfer;
        int nValue = 0;

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndprefixlen);
            rep.AddMemberRange(ndipv6_ip_address);
            rep.AddMemberRange(ndipv6_gateway);
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::Ipv6setting_t *pIPV6Param = NULL;
            GetStructPtrM(pIPV6Param, IpcSysJsonPara::Ipv6setting_t, IpcSysJsonPara::TYPE_NETWORK_IPV6);

            rep.AddMember(ndprefixlen, pIPV6Param->prefixlen);

            Transfer = pIPV6Param->Local_ipv6_addr;
            rep.AddMember(ndipv6_ip_address, Transfer);

            Transfer = pIPV6Param->Global_ipv6_addr;
            rep.AddMember(ndipv6_gateway, Transfer);
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::Ipv6setting_t ipv6Param;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPV6, ipv6Param);

            if (rep.FindMember(ndprefixlen, nValue))
                ipv6Param.prefixlen = nValue;

            if (rep.FindMember(ndipv6_ip_address, Transfer))
                rs_strcpy_s(ipv6Param.Local_ipv6_addr, sizeof(ipv6Param.Local_ipv6_addr), Transfer.c_str());

            if (rep.FindMember(ndipv6_gateway, Transfer))
                rs_strcpy_s(ipv6Param.Global_ipv6_addr, sizeof(ipv6Param.Global_ipv6_addr), Transfer.c_str());

            if (rep.HasInValidMember())
                return rep.SetRespond(0, "The request data error!");

            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPV6, ipv6Param, true);
            rep.SetRespond(1);
        }
    }

    void action_rangeIpv6Config(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_IPV6);
    }

    void action_getIpv6Config(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_IPV6);
    }

    void action_setIpv6Config(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_IPV6);
    }

    void action_RtspConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, 0);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if ((ACTION_SET == type) && !(UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param)))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiNode<bool> ndRtspEnable("rtsp_enable");
        ApiRangeNode<string> ndUsername("username", 0, 32);
        ApiRangeNode<string> ndPassword("password", 0, 32);
        ApiNode<bool> ndPasswordEmpty("password_empty");
        ApiNode<bool> ndCheckFlag("rtsp_check_flag");
        ApiNode<bool> ndAnonymousLogin("anonymous_login");
        ApiNode<bool> ndIpeyeEnable("ipeye_enable");
        ApiRangeNode<string> ndIpeyeLink("ipeye_link", 0, 32);
        ApiNode<bool> ndnotSupportMobile("notSupportMobile");
        ApiRangeNode<string> ndRtsp_Url("rtsp_url", 0, 64);
		ApiFixedNode<std::string, 3> ndMetadataPlatform("metadata_platform", list_of("None")("General")("Milestone"), list_of(0)(1)(2));
        string Transfer;
        int nValue = 0;

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndRtspEnable);
            rep.AddMemberRange(ndCheckFlag);
            rep.AddMemberRange(ndAnonymousLogin);
#if defined(_SDK_SC335X_16M_)
            rep.AddMemberRange(ndnotSupportMobile);
#endif
            if (pIpcJParmManage().getFuncSwitch()->IPEYEEnable)
            {
                rep.AddMemberRange(ndIpeyeEnable);
                
            }
            rep.AddMemberRange(ndRtsp_Url);

            #ifdef _SUPPORT_RTSP_METADATA_STREAM_
            rep.AddMemberRange(ndMetadataPlatform);
            #endif        
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::RtspParam_t *pstRtspParam = NULL;
            GetStructPtrM(pstRtspParam, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);

            rep.AddMember(ndRtspEnable, pstRtspParam->RtspSwitch);
            rep.AddMember(ndCheckFlag, pstRtspParam->CheckFlag);
            rep.AddMember(ndAnonymousLogin, pstRtspParam->AnonymousLogin);
#ifdef _SUPPORT_CORELIB_RTSP_
            Transfer = "rtsp://IP:RtspPort/rtsp/streaming?channel=01&subtype=A";
#else
            Transfer = "rtsp://IP:RtspPort/ch01/A";
#endif
            rep.AddMember(ndRtsp_Url, Transfer);
            if (pIpcJParmManage().getFuncSwitch()->IPEYEEnable)
            {
                rep.AddMember(ndIpeyeEnable, pstRtspParam->IPEYEEnable);
                
            }
			
            #ifdef _SUPPORT_RTSP_METADATA_STREAM_
			switch (pstRtspParam->MetaDataPlatform)
			{
				case (unsigned char)pub_common::cfgMeta::platformSupport::none: 		rep.AddMember(ndMetadataPlatform, 0); break;
				case (unsigned char)pub_common::cfgMeta::platformSupport::general:		rep.AddMember(ndMetadataPlatform, 1); break;
				case (unsigned char)pub_common::cfgMeta::platformSupport::milestone:	rep.AddMember(ndMetadataPlatform, 2); break;
				default: rep.AddMember(ndMetadataPlatform, 0);
			}
            #endif
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::RtspParam_t stRtspParam, stRtspParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, stRtspParam);
            rs_memcpy_s(&stRtspParamBp, sizeof(IpcSysJsonPara::RtspParam_t), &stRtspParam, sizeof(IpcSysJsonPara::RtspParam_t));
            httpoptlog::WebEventOptLog optlog(NET_CLT_RTSPSET, atoi(user_name.c_str()), remoteip);
            if (rep.FindMember(ndRtspEnable, nValue))
            {
                stRtspParam.RtspSwitch = nValue;
            }

            if (rep.FindMember(ndCheckFlag, nValue))
            {
                stRtspParam.CheckFlag = nValue;
            }

            if (rep.FindMember(ndAnonymousLogin, nValue))
            {
                stRtspParam.AnonymousLogin = nValue;
            }

            if (pIpcJParmManage().getFuncSwitch()->IPEYEEnable && rep.FindMember(ndIpeyeEnable, nValue))
            {
                stRtspParam.IPEYEEnable = nValue;
            }
			
            #ifdef _SUPPORT_RTSP_METADATA_STREAM_
			if (rep.FindMember(ndMetadataPlatform, nValue))
			{
				switch (nValue)
				{
					case 0: 	stRtspParam.MetaDataPlatform = (unsigned char)pub_common::cfgMeta::platformSupport::none; break;
					case 1: 	stRtspParam.MetaDataPlatform = (unsigned char)pub_common::cfgMeta::platformSupport::general; break;
					case 2: 	stRtspParam.MetaDataPlatform = (unsigned char)pub_common::cfgMeta::platformSupport::milestone; break;
					default:	stRtspParam.MetaDataPlatform = (unsigned char)pub_common::cfgMeta::platformSupport::none;
				}
			}
            #endif

            if (rep.HasInValidMember())
            {
                optlog.SetOpResult(RE_PARAMETER_ERROR);
                return rep.SetRespond(0, "The request data error!");
            }

            if (memcmp(&stRtspParam, &stRtspParamBp, sizeof(IpcSysJsonPara::RtspParam_t)) != 0)
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, stRtspParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_RTSP, &stRtspParamBp, &stRtspParam);
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeRtspConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_Rtsp);
    }

    void action_getRtspConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_Rtsp);
    }

    void action_setRtspConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_Rtsp);
    }

#ifdef _SUPPORT_EMAIL_
    bool isValidEmail(const char *pcEmail)
    {
        if (NULL == pcEmail)
        {
            return false;
        }

        int itmpIndex = 0;
        int itmpAtPos = 0;
        int itmpAtTimes = 0;
        int itmpLastDotPos = 0;
        IpcSysJsonPara::NewEmailParam_t emailParam;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, emailParam);

        while ('\0' != *(pcEmail + itmpIndex))
        {
            char ctmpChar = *(pcEmail + itmpIndex);

            if (!isprint(ctmpChar) || isspace(ctmpChar))
            {
                 
                return false;
            }

            if ('@' == ctmpChar)
            {
                itmpAtPos = itmpIndex;
                itmpAtTimes++;
            }
            else if ('.' == ctmpChar)
            {
                itmpLastDotPos = itmpIndex;
            }

            itmpIndex++;
        }

        if (itmpIndex >= (int)sizeof(emailParam.From) || 0 == itmpAtPos || itmpAtTimes > 1 ||
            (itmpLastDotPos - 2) < itmpAtPos || (itmpIndex - itmpLastDotPos) < 3 ||
            (itmpIndex - itmpLastDotPos) > 5) 
        {
            return false;
        }
        else
        {
            return true;
        }
    }

	#if defined(_SUPPORT_OUTLOOK_EMAIL_)
	static void outLookEmailActiveCb(int iRet, AutoReply* rep)
	{
		std::string Transfer;
		ApiRangeNode<string> ndverifUrl("url", 0, 256);
		ApiRangeNode<string> ndUserCode("user_code", 0, 64);

		if (0 == iRet) 
		{
			Transfer = EmailManage::Instance()->m_pstOutlookEmail->getVerifUrl();
			rep->AddMember(ndverifUrl, Transfer);
			Transfer.clear();
			Transfer = EmailManage::Instance()->m_pstOutlookEmail->getUserCode();
			rep->AddMember(ndUserCode, Transfer);
			rep->SetRespond(1);
		}
		else
		{
			rep->SetRespond(0, "", "outlook_email_activated_failed");
		}
	}
	#endif

    void action_emailConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, 0);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if ((ACTION_SET == type || ACTION_TEST == type || ACTION_Activate == type) && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiNode<bool> ndEmailEnable("email_enable");
        ApiNode<bool> ndPasswordEmpty("password_empty");
        ApiObjectNode ndRecvEmail("recvemail");
        ApiRangeNode<int> ndSMTPPort("smtp_port", 1, 65535);
        ApiRangeNode<int> ndTestId("test_id", 1, 65535);
        ApiFixedNode<int, 4> ndIntervalTime("interval_time", list_of(1)(3)(5)(10), false, 0);
        ApiRangeNode<string> ndSMTPServer("smtp_server", 0, 127);
        ApiRangeNode<string> ndUserName("username", 0, 127);
        ApiRangeNode<string> ndPassword("password", 0, 127);
        ApiObjectNode ndencPwd("base_enc_password");
        ApiRangeNode<string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);
        ApiRangeNode<string> ndServer("sender", 0, 127);
        ApiRangeNode<string> ndRecvEmail1("recvemail_1", 0, 127);
        ApiRangeNode<string> ndRecvEmail2("recvemail_2", 0, 127);
        ApiRangeNode<string> ndRecvEmail3("recvemail_3", 0, 127);
        ApiFixedNode<string, 3> ndEmailTestFlag("email_test_flag", list_of("Start")("Stop")("Query"), false, 0); 
        ApiFixedNode<string, 3> ndTestState("test_state", list_of("testing")("Ok"), false, 0);                   
        ApiFixedNode<string, 4> ndEncryption("encryption", list_of("Disable")("SSL")("TLS")("Auto"), list_of(0)(1)(2)(3));
		#if defined(_SUPPORT_OUTLOOK_EMAIL_)
        ApiFixedNode<string, 2> ndEmailType("email_type",list_of("Outlook")("Other"),list_of(0)(1));
        ApiNode<bool> ndActiveBtn("active_btn");
        ApiFixedNode<string, 2> ndOutlookActive("outlook_active",list_of("Inactive")("Active"),list_of(0)(1));
        ApiRangeNode<string> ndActiveAccount("activated_account", 0, 128); 
        ApiRangeNode<string> ndverifUrl("url", 0, 256);
        ApiRangeNode<string> ndUserCode("user_code", 0, 64);
    	#endif
        string Transfer;
        int nValue = 0;
        bool bFind = false;

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndEmailEnable);
            rep.AddMemberRange(ndEncryption);
            ndSMTPPort.SetDefaultValue(25);
            rep.AddMemberRange(ndSMTPPort, NULL, "", "", AutoReply::MODE_R, true, true);
            hl::json::Value &retSMTPServer = rep.AddMemberRange(ndSMTPServer, NULL, "Each range {min_len,max_len} corresponds to one email_enable state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(ndSMTPServer, 0, 127, &retSMTPServer);
            rep.AddMemberValueRange(ndSMTPServer, 1, 127, &retSMTPServer);
            hl::json::Value &retUserName = rep.AddMemberRange(ndUserName, NULL, "Each range {min_len,max_len} corresponds to one email_enable state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(ndUserName, 0, 127, &retUserName);
            rep.AddMemberValueRange(ndUserName, 1, 127, &retUserName);
            rep.AddMemberRange(ndPassword);
            rep.AddMemberRange(ndPasswordEmpty);
            // rep.AddMemberRange(ndServer);
            hl::json::Value &retSender = rep.AddMemberRange(ndServer, NULL, "Each range {min_len,max_len} corresponds to one email_enable state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(ndServer, 0, 127, &retSender);
            rep.AddMemberValueRange(ndServer, 1, 127, &retSender);
            hl::json::Value &retRecvEmail = rep.AddMemberRange(ndRecvEmail, NULL, "When email_enable state is [true], at least one recvemail must be configured.");
            hl::json::Value &retRecvEmail1 = rep.AddItemsMemberRange(ndRecvEmail1, &retRecvEmail);
            rep.AddMemberValueRange(ndRecvEmail1, 0, 127, &retRecvEmail1);
            rep.AddMemberValueRange(ndRecvEmail1, 1, 127, &retRecvEmail1);
            hl::json::Value &retRecvEmail2 = rep.AddItemsMemberRange(ndRecvEmail2, &retRecvEmail);
            rep.AddMemberValueRange(ndRecvEmail2, 0, 127, &retRecvEmail2);
            rep.AddMemberValueRange(ndRecvEmail2, 1, 127, &retRecvEmail2);
            hl::json::Value &retRecvEmail3 = rep.AddItemsMemberRange(ndRecvEmail3, &retRecvEmail);
            rep.AddMemberValueRange(ndRecvEmail3, 0, 127, &retRecvEmail3);
            rep.AddMemberValueRange(ndRecvEmail3, 1, 127, &retRecvEmail3);
            rep.AddMemberRange(ndIntervalTime, NULL, "", "minute");
			#if defined(_SUPPORT_OUTLOOK_EMAIL_)
			rep.AddMemberRange(ndActiveBtn);
			rep.AddMemberRange(ndEmailType);
			rep.AddMemberRange(ndOutlookActive);
			rep.AddMemberRange(ndActiveAccount);
			rep.AddMemberRange(ndverifUrl);
			rep.AddMemberRange(ndUserCode);
			#endif
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::NewEmailParam_t *pEmailParam = NULL;
            GetStructPtrM(pEmailParam, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);

            rep.AddMember(ndEmailEnable, pEmailParam->EmailSwitch);
            rep.AddMember(ndEncryption, pEmailParam->SSLSwitch);
            rep.AddMember(ndSMTPPort, pEmailParam->Port);
            Transfer = pEmailParam->SMTP;
            rep.AddMember(ndSMTPServer, Transfer);
            Transfer = pEmailParam->usename;
            rep.AddMember(ndUserName, Transfer);
            Transfer = "";
            rep.AddMember(ndPassword, Transfer);
            rep.AddMember(ndPasswordEmpty, strlen(pEmailParam->Password) ? false : true);
            Transfer = pEmailParam->From;
            rep.AddMember(ndServer, Transfer);

            hl::json::Value recvEmailObj(hl::json::kObjectType);
            Transfer = pEmailParam->To[0];
            rep.AddMember(ndRecvEmail1, Transfer, &recvEmailObj);
            Transfer = pEmailParam->To[1];
            rep.AddMember(ndRecvEmail2, Transfer, &recvEmailObj);
            Transfer = pEmailParam->To[2];
            rep.AddMember(ndRecvEmail3, Transfer, &recvEmailObj);
            rep.AddMember(ndRecvEmail, recvEmailObj);
            rep.AddMember(ndIntervalTime, pEmailParam->Intervaltime);
			#if defined(_SUPPORT_OUTLOOK_EMAIL_)
			rep.AddMember(ndEmailType, pEmailParam->EmailType);
			if(pEmailParam->EmailType == 0)
				rep.AddMember(ndActiveBtn, true);
			else
				rep.AddMember(ndActiveBtn, false);

			
			if(EMAIL_ACTIVATED == EmailManage::Instance()->m_pstOutlookEmail->getActivateStatus())
				rep.AddMember(ndOutlookActive, 1);
			else
				rep.AddMember(ndOutlookActive, 0);
			
			if(strlen(pEmailParam->OutlookAcount))
				Transfer = pEmailParam->OutlookAcount;
			else
				Transfer = "";
			rep.AddMember(ndActiveAccount, Transfer);
			#endif
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::NewEmailParam_t emailParam, emailParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, emailParam);
            rs_memcpy_s(&emailParamBp, sizeof(emailParamBp), &emailParam, sizeof(emailParam));
            httpoptlog::WebEventOptLog optlog(NET_CLT_EMAILSET, atoi(user_name.c_str()), remoteip);
            if (rep.FindMember(ndEmailEnable, nValue))
            {
                emailParam.EmailSwitch = nValue;
            }

			#if defined(_SUPPORT_OUTLOOK_EMAIL_)
			if (rep.FindMember(ndEmailType, nValue))
			{
				emailParam.EmailType = nValue;
			}
			#endif

            if (rep.FindMember(ndEncryption, nValue))
            {
                emailParam.SSLSwitch = nValue;
            }

            if (rep.FindMember(ndSMTPPort, nValue))
            {
                emailParam.Port = nValue;
            }

            if (rep.FindMember(ndSMTPServer, Transfer))
            {
                if (emailParam.EmailSwitch && Transfer.empty() && emailParam.EmailType)
                {
                    Transfer = "< " + (ndSMTPServer.ObjName() + " out of range >,");
                    rep.AddInValidMember(Transfer);
                }
                else
                {
                    rs_strcpy_s(emailParam.SMTP, sizeof(emailParam.SMTP), Transfer.c_str());
                }
            }
            else
            {
                Transfer = "< " + (ndSMTPServer.ObjName() + " must be configured >,");
                rep.AddInValidMember(Transfer);
            }

            if (rep.FindMember(ndUserName, Transfer))
            {
                if (emailParam.EmailSwitch && Transfer.empty() && emailParam.EmailType)
                {
                    Transfer = "< " + (ndUserName.ObjName() + " out of range >,");
                    rep.AddInValidMember(Transfer);
                }
                else
                {
                    rs_strcpy_s(emailParam.usename, sizeof(emailParam.usename), Transfer.c_str());
                }
            }
            else
            {
                Transfer = "< " + (ndUserName.ObjName() + " must be configured >,");
                rep.AddInValidMember(Transfer);
            }

            const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind);
            if (bFind && objInfo.IsObject())
            {
                string peer_key;
                if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo) &&
                    rep.FindMember(ndPeerKey, peer_key, &objInfo))
                {
                    string out;

                    if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out) && out.size())
                    {
                        rs_strcpy_s(emailParam.Password, sizeof(emailParam.Password), out.c_str());
                    }
                    else
                    {
                        Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                        rep.AddInValidMember(Transfer);
                    }
                }
            }

            if (rep.FindMember(ndServer, Transfer))
            {
                if (emailParam.EmailSwitch && Transfer.empty() && emailParam.EmailType)
                {
                    Transfer = "< " + (ndServer.ObjName() + " out of range >,");
                    rep.AddInValidMember(Transfer);
                }
                else
                {
                    rs_strcpy_s(emailParam.From, sizeof(emailParam.From), Transfer.c_str());
                }
            }

            const hl::json::Value &recvEmailObj = rep.FindMember(ndRecvEmail, bFind);
            if (bFind && recvEmailObj.IsObject())
            {
                bool receiverIsEmpty = true;
                if (rep.FindMember(ndRecvEmail1, Transfer, &recvEmailObj))
                {
                    if (emailParam.EmailSwitch && !Transfer.empty())
                    {
                        receiverIsEmpty = false;
                    }
                    if (!Transfer.empty() && !isValidEmail(Transfer.c_str()))
                    {
                        Transfer = "< " + (ndRecvEmail1.ObjName() + " format is incorrect >,");
                        rep.AddInValidMember(Transfer);
                    }
                    else
                    {
                        rs_strcpy_s(emailParam.To[0], sizeof(emailParam.To[0]), Transfer.c_str());
                    }
                }

                if (rep.FindMember(ndRecvEmail2, Transfer, &recvEmailObj))
                {
                    if (emailParam.EmailSwitch && !Transfer.empty())
                    {
                        receiverIsEmpty = false;
                    }
                    if (!Transfer.empty() && !isValidEmail(Transfer.c_str()))
                    {
                        Transfer = "< " + (ndRecvEmail2.ObjName() + " format is incorrect >,");
                        rep.AddInValidMember(Transfer);
                    }
                    else
                    {
                        rs_strcpy_s(emailParam.To[1], sizeof(emailParam.To[1]), Transfer.c_str());
                    }
                }

                if (rep.FindMember(ndRecvEmail3, Transfer, &recvEmailObj))
                {
                    if (emailParam.EmailSwitch && !Transfer.empty())
                    {
                        receiverIsEmpty = false;
                    }
                    if (!Transfer.empty() && !isValidEmail(Transfer.c_str()))
                    {
                        Transfer = "< " + (ndRecvEmail3.ObjName() + " format is incorrect >,");
                        rep.AddInValidMember(Transfer);
                    }
                    else
                    {
                        rs_strcpy_s(emailParam.To[2], sizeof(emailParam.To[2]), Transfer.c_str());
                    }
                }

                if (emailParam.EmailSwitch && receiverIsEmpty)
                {
                    Transfer = "< When email_enable state is [true], at least one recvemail must be configured. >,";
                    rep.AddInValidMember(Transfer);
                }
            }

            if (rep.FindMember(ndIntervalTime, nValue))
            {
                emailParam.Intervaltime = nValue;
            }

            /////port conflict/////
            std::vector<RS_U32> vu32Port;
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_GRNERAL, &vu32Port);
            GetConflictPort(&emailParam, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, &vu32Port);
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_HTTPS, &vu32Port);
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_FTP_NEW, &vu32Port);
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_RTSP, &vu32Port);
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_MULTICAST, &vu32Port);
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_ONVIF, &vu32Port);
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_SNMP, &vu32Port);

            if (CheckPortConflict(vu32Port))
            {
                MainThread::Instance()->m_IPChangeFlag = 0;
                return rep.SetRespond(0, "network_port_conflict!", "network_port_conflict");
            }

            if (rep.HasInValidMember())
            {
                optlog.SetOpResult(RE_PARAMETER_ERROR);
                return rep.SetRespond(0, "The request data error!");
            }

            if (memcmp(&emailParam, &emailParamBp, sizeof(emailParam)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, emailParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, &emailParamBp, &emailParam);
            }

            rep.SetRespond(1);
        }
        else if (type == ACTION_TEST)
        {
            int s32TestCmd = -1;

            if (rep.FindMember(ndEmailTestFlag, nValue))
            {
                s32TestCmd = nValue;
            }
            else
            {
                return rep.SetRespond(0, "The requested command error!");
            }

            unsigned int u32TestId = 0;
            if (rep.FindMember(ndTestId, nValue))
            {
                u32TestId = nValue;
            }

            if (s32TestCmd == 0) // start test
            {
                IpcSysJsonPara::NewEmailParam_t emailParam;
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, emailParam);

                if (rep.FindMember(ndEmailEnable, nValue))
                {
                    emailParam.EmailSwitch = nValue;
                }

                if (rep.FindMember(ndEncryption, nValue))
                {
                    emailParam.SSLSwitch = nValue;
                }

                if (rep.FindMember(ndSMTPPort, nValue))
                {
                    emailParam.Port = nValue;
                }

                if (rep.FindMember(ndSMTPServer, Transfer))
                {
                    if (emailParam.EmailSwitch && Transfer.empty() && emailParam.EmailType)
                    {
                        Transfer = "< " + (ndSMTPServer.ObjName() + " out of range >,");
                        rep.AddInValidMember(Transfer);
                    }
                    else
                    {
                        rs_strcpy_s(emailParam.SMTP, sizeof(emailParam.SMTP), Transfer.c_str());
                    }
                }
                else
                {
                    Transfer = "< " + (ndSMTPServer.ObjName() + " must be configured >,");
                    rep.AddInValidMember(Transfer);
                }

                if (rep.FindMember(ndUserName, Transfer))
                {
                    if (emailParam.EmailSwitch && Transfer.empty() && emailParam.EmailType)
                    {
                        Transfer = "< " + (ndUserName.ObjName() + " out of range >,");
                        rep.AddInValidMember(Transfer);
                    }
                    else
                    {
                        rs_strcpy_s(emailParam.usename, sizeof(emailParam.usename), Transfer.c_str());
                    }
                }
                else
                {
                    Transfer = "< " + (ndUserName.ObjName() + " must be configured >,");
                    rep.AddInValidMember(Transfer);
                }

                const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind);
                if (bFind && objInfo.IsObject())
                {
                    string peer_key;
                    if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo) &&
                        rep.FindMember(ndPeerKey, peer_key, &objInfo))
                    {
                        string out;

                        if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out) && out.size())
                        {
                            rs_strcpy_s(emailParam.Password, sizeof(emailParam.usename), out.c_str());
                        }
                        else
                        {
                            Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                            rep.AddInValidMember(Transfer);
                        }
                    }
                }

                if (rep.FindMember(ndServer, Transfer))
                {
                    if (emailParam.EmailSwitch && Transfer.empty() && emailParam.EmailType)
                    {
                        Transfer = "< " + (ndServer.ObjName() + " out of range >,");
                        rep.AddInValidMember(Transfer);
                    }
                    else
                    {
                        rs_strcpy_s(emailParam.From, sizeof(emailParam.From), Transfer.c_str());
                    }
                }
                else
                {
                    Transfer = "< " + (ndServer.ObjName() + " must be configured >,");
                    rep.AddInValidMember(Transfer);
                }

                const hl::json::Value &recvEmailObj = rep.FindMember(ndRecvEmail, bFind);
                if (bFind && recvEmailObj.IsObject())
                {
                    bool receiverIsEmpty = true;
                    if (rep.FindMember(ndRecvEmail1, Transfer, &recvEmailObj))
                    {
                        if (emailParam.EmailSwitch && !Transfer.empty())
                        {
                            receiverIsEmpty = false;
                        }

                        if (!Transfer.empty() && !isValidEmail(Transfer.c_str()))
                        {
                            Transfer = "< " + (ndRecvEmail1.ObjName() + " format is incorrect >,");
                            rep.AddInValidMember(Transfer);
                        }
                        else
                        {
                            rs_strcpy_s(emailParam.To[0], sizeof(emailParam.To[0]), Transfer.c_str());
                        }
                    }

                    if (rep.FindMember(ndRecvEmail2, Transfer, &recvEmailObj))
                    {
                        if (emailParam.EmailSwitch && !Transfer.empty())
                        {
                            receiverIsEmpty = false;
                        }

                        if (!Transfer.empty() && !isValidEmail(Transfer.c_str()))
                        {
                            Transfer = "< " + (ndRecvEmail2.ObjName() + " format is incorrect >,");
                            rep.AddInValidMember(Transfer);
                        }
                        else
                        {
                            rs_strcpy_s(emailParam.To[1], sizeof(emailParam.To[1]), Transfer.c_str());
                        }
                    }

                    if (rep.FindMember(ndRecvEmail3, Transfer, &recvEmailObj))
                    {
                        if (emailParam.EmailSwitch && !Transfer.empty())
                        {
                            receiverIsEmpty = false;
                        }

                        if (!Transfer.empty() && !isValidEmail(Transfer.c_str()))
                        {
                            Transfer = "< " + (ndRecvEmail3.ObjName() + " format is incorrect >,");
                            rep.AddInValidMember(Transfer);
                        }
                        else
                        {
                            rs_strcpy_s(emailParam.To[2], sizeof(emailParam.To[2]), Transfer.c_str());
                        }
                    }

                    if (emailParam.EmailSwitch && receiverIsEmpty)
                    {
                        Transfer = "< When email_enable state is [true], at least one recvemail must be configured. >,";
                        rep.AddInValidMember(Transfer);
                    }
                }

                if (rep.FindMember(ndIntervalTime, nValue))
                {
                    emailParam.Intervaltime = nValue;
                }

                if (rep.HasInValidMember())
                {
                    return rep.SetRespond(0, "The request data error!");
                }

                if (false == ApiEmailTest::Instance()->StartTest(sid, emailParam, u32TestId, atoi(user_name.c_str()), remoteip))
                {
                    return rep.SetRespond(0, "StartTest failed", "operation_failed");
                }

                rep.AddMember(ndTestId, u32TestId);
                return rep.SetRespond(1);
            }
            else if (s32TestCmd == 1) // stop test
            {
                if (false == ApiEmailTest::Instance()->StopTest(sid, u32TestId))
                {
                    return rep.SetRespond(0, "StopTest failed", "operation_failed");
                }
            }
            else if (s32TestCmd == 2) // query test result
            {
                int s32State = 0, s32Result = 0;
                if (false == ApiEmailTest::Instance()->TestResult(sid, u32TestId, s32State, s32Result))
                {
                    return rep.SetRespond(0, "TestResult failed", "operation_failed");
                }

                if (s32State == 0) // Not testing
                {
                    return rep.SetRespond(0, "Not testing", "operation_failed");
                }
                if (s32State == 1) // Testing
                {
                    rep.AddMember(ndTestState, 0);
                    return rep.SetRespond(1);
                }
                else // Test finish
                {
                    rep.AddMember(ndTestState, 1);

                    if (s32Result == CURLE_OK)
                    {
                        return rep.SetRespond(1);
                    }
                    else if ((s32Result == CURLE_COULDNT_RESOLVE_PROXY) ||
                             (s32Result == CURLE_COULDNT_RESOLVE_HOST))
                    {
                        return rep.SetRespond(0, "", "net_unreachable_or_dns_wrong", 500);
                    }
                    else if (s32Result == CURLE_COULDNT_CONNECT)
                    {
                        return rep.SetRespond(0, "", "connect_server_err");
                    }
                    else if (s32Result == CURLE_SSL_CONNECT_ERROR)
                    {
                        return rep.SetRespond(0, "", "tls_ssl_handshake_err");
                    }
                    else if ((s32Result == CURLUE_BAD_PORT_NUMBER) ||
                             (s32Result == CURLUE_NO_PORT))
                    {
                        return rep.SetRespond(0, "", "check_smtp_port");
                    }
                    else if (s32Result == CURLE_AUTH_ERROR)
                    {
                        return rep.SetRespond(0, "", "user_auth_failed");
                    }
                    else
                    {
                        return rep.SetRespond(0, "", "data_error");
                    }
                }
            }
        }
		#ifdef _SUPPORT_OUTLOOK_EMAIL_
		else if (type == ACTION_Activate)
		{
			IpcSysJsonPara::NewEmailParam_t emailParam,emailParamBp;
			pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, &emailParam);
			rs_memcpy_s(&emailParamBp, sizeof(IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW), &emailParam, sizeof(IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW));
			httpoptlog::WebEventOptLog optlog(NET_CLT_EMAILSET, atoi(user_name.c_str()), remoteip);
			int state = -1;
			if (rep.FindMember(ndOutlookActive, nValue))
			{
				state = nValue;
			}
			if (rep.FindMember(ndEmailType, nValue) && 0 == nValue) 
			{
                    
                    //EmailManage::Instance()->m_pstOutlookEmail->activeOutlookEmail(std::bind(
                    //        outLookEmailActiveCb, std::placeholders::_1, &rep));
					if(state)
					{
						EmailManage::Instance()->m_pstOutlookEmail->deactivateOutlookEmail();
					}
					else
					{
						if(EmailManage::Instance()->m_pstOutlookEmail->getUserCodeAndUrl())
						{
							Transfer = EmailManage::Instance()->m_pstOutlookEmail->getVerifUrl();
                            if(Transfer.empty())
                            {
                                rep.SetRespond(0, "Activation failed!", "activate_failed");
                            }
							rep.AddMember(ndverifUrl, Transfer);
							Transfer.clear();
							Transfer = EmailManage::Instance()->m_pstOutlookEmail->getUserCode();
                            if(Transfer.empty())
                            {
                                rep.SetRespond(0, "Activation failed!", "activate_failed");
                            }
							DEBUG("getUserCode:%s!", Transfer.c_str());
							rep.AddMember(ndUserCode, Transfer);
						}
					}
			}
		}
		#endif
    }

    void action_rangeEmailConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_Email);
    }

    void action_getEmailConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_Email);
    }

    void action_setEmailConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_Email);
    }

    void action_testEmailConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_TEST, AST_Email);
    }
	#if defined(_SUPPORT_OUTLOOK_EMAIL_)
	void action_ControlEmailConfig(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& handle)
	{
		postWebEvent(info, handle, ACTION_Activate, AST_Email);
	}
	#endif
#endif

    void action_ftpConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if ((ACTION_SET == type) && !(UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param)))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiNode<bool> ndFtpEnable("ftp_enable");
        ApiNode<bool> ndpassword_empty("password_empty");
        ApiNode<bool> ndUploadPictureEnable("upload_picture");
#ifdef _SUPPORT_VIDEO_UPLOAD_
        ApiNode<bool> ndUploadVideoEnable("upload_video");
#endif

        ApiRangeNode<int> ndPort("port", 1, 65535);
        ApiRangeNode<string> ndUserName("username", 0, 64);
        ApiRangeNode<string> ndPassword("password", 0, 64);
        ApiObjectNode ndencPwd("base_enc_password");
        ApiRangeNode<string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);
        ApiRangeNode<string> ndServerip("server_ip", 0, 64);
		ApiNode<bool> ndFtpTest("ftp_test");
		ApiFixedNode<string, 2> ndEncMode("enc_mode", list_of("SFTP"), list_of(FtpUploader::TYPE_SFTP));
		ApiRangeNode<string> ndDirectoryName("directory_name", 0, 95);
        string Transfer;
        int nValue = 0;

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndFtpEnable);
            rep.AddMemberRange(ndEncMode);

            hl::json::Value &retServerip = rep.AddMemberRange(ndServerip, NULL, "Each range {min_len,max_len} corresponds to one ftp_enable state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(ndServerip, 0, 63, &retServerip);
            rep.AddMemberValueRange(ndServerip, 1, 63, &retServerip);
            ndPort.SetDefaultValue(21);
            rep.AddMemberRange(ndPort, NULL, "", "", AutoReply::MODE_R, true, true);

            hl::json::Value &retUserName = rep.AddMemberRange(ndUserName, NULL, "Each range {min_len,max_len} corresponds to one ftp_enable state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(ndUserName, 0, 63, &retUserName);
            rep.AddMemberValueRange(ndUserName, 1, 63, &retUserName);

            hl::json::Value &retPassword = rep.AddMemberRange(ndPassword, NULL, "Each range {min_len,max_len} corresponds to one ftp_enable state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(ndPassword, 0, 63, &retPassword);
            rep.AddMemberValueRange(ndPassword, 1, 63, &retPassword);

            rep.AddMemberRange(ndpassword_empty);
            rep.AddMemberRange(ndUploadPictureEnable);
			rep.AddMember(ndFtpTest, true);
			 hl::json::Value &retDirName = rep.AddMemberRange(ndDirectoryName, NULL, "Each range {min_len,max_len} corresponds to one ftp_enable state [false,true].", "", AutoReply::MODE_RW, false);
             ApiRangeNode<string> ndSpecial("specialFilter", 1, 36);
             string Transfer = "*:?\\\"<>|#(){}~@* ";
             rep.AddMember(ndSpecial, Transfer, &retDirName);
             rep.AddMemberValueRange(ndDirectoryName, 0, 95, &retDirName);
             rep.AddMemberValueRange(ndDirectoryName, 1, 95, &retDirName);
#ifdef _SUPPORT_VIDEO_UPLOAD_
            rep.AddMemberRange(ndUploadVideoEnable);
#endif
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::NewFtpParam_t *pFtp = NULL;
            GetStructPtrM(pFtp, IpcSysJsonPara::NewFtpParam_t, IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);

            rep.AddMember(ndFtpEnable, pFtp->FtpSwitch);
            rep.AddMember(ndEncMode, pFtp->FtpMode);
            Transfer = pFtp->FtpServer;
            rep.AddMember(ndServerip, Transfer);
            rep.AddMember(ndPort, pFtp->FtpPort);
            Transfer = pFtp->FtpLoginName;
            rep.AddMember(ndUserName, Transfer);
            Transfer = "";
            rep.AddMember(ndPassword, Transfer);
            rep.AddMember(ndpassword_empty, strlen(pFtp->FtpLoginPwd) ? false : true);

            RS_S32 bitValue = pFtp->ReqTypeMask & (0x01 << 1);
            if (bitValue == 2) // pic
            {
                // bitValue /= bitValue;
                bitValue = 1;
            }

            rep.AddMember(ndUploadPictureEnable, bitValue); 

			Transfer = pFtp->FilePath;
			rep.AddMember(ndDirectoryName, Transfer);

#ifdef _SUPPORT_VIDEO_UPLOAD_
            bitValue = pFtp->ReqTypeMask & (0x01 << 2);
            if (bitValue == 4) // video
            {
                bitValue = 1;
            }

            rep.AddMember(ndUploadVideoEnable, bitValue); 
#endif
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::NewFtpParam_t FtpParam, FtpParambp;
            rs_memset_s(&FtpParam, sizeof(FtpParam), 0, sizeof(FtpParam));
            rs_memset_s(&FtpParambp, sizeof(FtpParambp), 0, sizeof(FtpParambp));

            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_FTP_NEW, FtpParam);
            rs_memcpy_s(&FtpParambp, sizeof(FtpParam), &FtpParam, sizeof(FtpParam));

            if (rep.FindMember(ndFtpEnable, nValue))
            {
                FtpParam.FtpSwitch = nValue;
            }

            if (rep.FindMember(ndEncMode, nValue))
			{
				FtpParam.FtpMode = nValue;
			}

            bool FtpSwitch = FtpParam.FtpSwitch ? true : false;

            
            if (rep.FindMember(ndUploadPictureEnable, nValue))
            {
                if (nValue == 0)
                {
                    // FtpParam.ReqTypeMask = 0;
                    FtpParam.ReqTypeMask &= ~(0x01 << 1);
                }
                else // 2--pic
                {
                    FtpParam.ReqTypeMask |= (0x01 << 1); // upload---pic
                }
            }

#ifdef _SUPPORT_VIDEO_UPLOAD_
            if (rep.FindMember(ndUploadVideoEnable, nValue))
            {
                if (nValue == 0)
                {
                    FtpParam.ReqTypeMask &= ~(0x01 << 2);
                }
                else // 4--video
                {
                    FtpParam.ReqTypeMask |= (0x01 << 2); // upload---video
                }
            }
#endif

            if (rep.FindMember(ndServerip, Transfer))
            {
                if (FtpSwitch && Transfer.length() > 0 && Transfer.length() < 65)
                {
                    rs_strcpy_s(FtpParam.FtpServer, sizeof(FtpParam.FtpServer), Transfer.c_str());
                }
                else
                {
                    if (!FtpSwitch && Transfer.length() < 65)
                    {
                        rs_strcpy_s(FtpParam.FtpServer, sizeof(FtpParam.FtpServer), Transfer.c_str());
                    }
                    else
                        return rep.SetRespond(0, "The  server_ip out of range !");
                }
            }

            if (rep.FindMember(ndUserName, Transfer))
            {
                if (FtpSwitch && Transfer.length() > 0 && Transfer.length() < 65)
                {
                    rs_strcpy_s(FtpParam.FtpLoginName, sizeof(FtpParam.FtpLoginName), Transfer.c_str());
                }
                else
                {
                    if (!FtpSwitch && Transfer.length() < 65)
                    {
                        rs_strcpy_s(FtpParam.FtpLoginName, sizeof(FtpParam.FtpLoginName), Transfer.c_str());
                    }
                    else
                        return rep.SetRespond(0, "The  username out of range !");
                }
            }

			if (rep.FindMember(ndDirectoryName, Transfer))
            {
                 rs_strcpy_s(FtpParam.FilePath, sizeof(FtpParam.FilePath), Transfer.c_str());
            }

            httpoptlog::WebEventOptLog optlog(NET_CLT_FTPSET, atoi(user_name.c_str()), remoteip);
            bool bFind = false;
            const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind);
            if (bFind && objInfo.IsObject())
            {
                string peer_key;
                if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo) &&
                    rep.FindMember(ndPeerKey, peer_key, &objInfo))
                {
                    string out;
                    if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out))
                    {
                        if (FtpSwitch && out.empty())
                        {
                            Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                            rep.AddInValidMember(Transfer);
                        }
                        else
                        {
                            rs_strcpy_s(FtpParam.FtpLoginPwd, sizeof(FtpParam.FtpLoginPwd), out.c_str());
                        }
                    }
                    else
                    {
                        Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                        rep.AddInValidMember(Transfer);
                    }
                }
            }
            else
            {
                if (FtpSwitch && !strlen(FtpParam.FtpLoginPwd))
                {
                    Transfer = "< " + (ndencPwd.ObjName() + " must be configured >,");
                    rep.AddInValidMember(Transfer);
                }
            }

            if (rep.FindMember(ndPort, nValue))
            {

                if (FtpSwitch && nValue > 0 && nValue < 65536)
                {
                    FtpParam.FtpPort = nValue;
                }
                else
                {
                    if (!FtpSwitch && nValue < 65536)
                    {
                        FtpParam.FtpPort = nValue;
                    }
                    else
                    {
                        return rep.SetRespond(0, "The FtpPort out of range !");
                    }
                }
            }
            else
            {
                if (FtpSwitch) 
                {
                    return rep.SetRespond(0, "The FtpPort out of range,FtpPort no nValue!");
                }
            }

            /////port conflict/////
            std::vector<RS_U32> vu32Port;
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_GRNERAL, &vu32Port);
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, &vu32Port);
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_HTTPS, &vu32Port);
            GetConflictPort(&FtpParam, IpcSysJsonPara::TYPE_NETWORK_FTP_NEW, &vu32Port);
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_RTSP, &vu32Port);
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_MULTICAST, &vu32Port);
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_ONVIF, &vu32Port);
            GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_SNMP, &vu32Port);

            if (CheckPortConflict(vu32Port))
            {
                MainThread::Instance()->m_IPChangeFlag = 0;
                return rep.SetRespond(0, "network_port_conflict!", "network_port_conflict");
            }

            if (rep.HasInValidMember())
            {
                rep.SetRespond(0, "The request data error!");
                return;
            }

            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_FTP_NEW, FtpParam, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_FTP_NEW, &FtpParambp, &FtpParam);

            rep.SetRespond(1);
        }
        else if (type == ACTION_TEST)
        {
            FtpSet_t stFtpParam;
            rs_memset_s(&stFtpParam, sizeof(FtpSet_t), 0, sizeof(FtpSet_t));
			const IpcSysJsonPara::NewFtpParam_t *pFtp = NULL;
            GetStructPtrM(pFtp, IpcSysJsonPara::NewFtpParam_t, IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);

            if (rep.FindMember(ndServerip, Transfer))
            {
                rs_strcpy_s(stFtpParam.FtpIpAddr, sizeof(stFtpParam.FtpIpAddr), Transfer.c_str());
            }

            if (rep.FindMember(ndPort, nValue))
            {
                stFtpParam.FtpPort = nValue;
            }

            if (rep.FindMember(ndUserName, Transfer))
            {
                rs_strcpy_s(stFtpParam.FtpLoginName, sizeof(stFtpParam.FtpLoginName), Transfer.c_str());
            }

			if (rep.FindMember(ndDirectoryName, Transfer))
            {
                 rs_strcpy_s(stFtpParam.PicFilePath, sizeof(stFtpParam.PicFilePath), Transfer.c_str());
            }

            bool bFind = false;
            const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind);
            if (bFind && objInfo.IsObject())
            {
                string peer_key;
                if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo) &&
                    rep.FindMember(ndPeerKey, peer_key, &objInfo))
                {
                    string out;
                    if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out))
                    {
                        if (out.empty())
                        {
                            Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                            rep.AddInValidMember(Transfer);
                        }
                        else
                        {
                            rs_strcpy_s(stFtpParam.FtpLoginPwd, sizeof(stFtpParam.FtpLoginPwd), out.c_str());
                        }
                    }
                    else
                    {
                        Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                        rep.AddInValidMember(Transfer);
                    }
                }
            }
            else
            {
                if (!strlen(stFtpParam.FtpLoginPwd) && !strlen(pFtp->FtpLoginPwd))
                {
                    Transfer = "< " + (ndencPwd.ObjName() + " must be configured >,");
                    rep.AddInValidMember(Transfer);
                }
				else
				{
					rs_strcpy_s(stFtpParam.FtpLoginPwd, sizeof(stFtpParam.FtpLoginPwd), pFtp->FtpLoginPwd);
				}
            }

            if (rep.FindMember(ndEncMode, nValue))
	        {
	        	stFtpParam.FtpType = nValue;
			}
            int ret = FtpUploader::Testing(stFtpParam.FtpIpAddr, stFtpParam.FtpPort, stFtpParam.FtpLoginName,
                                           stFtpParam.FtpLoginPwd, stFtpParam.PicFilePath, stFtpParam.CertPem,
                                           stFtpParam.PrivateKey, stFtpParam.CertPwd, stFtpParam.PrivateKeyPwd,
                                           stFtpParam.EncMode, stFtpParam.FtpType);

            switch (ret)
            {
            case RSFTP_PARAM_ILLEGAL_E:
                return rep.SetRespond(0, "Illegal parameter!");
            case RSFTP_CONNECT_FAILED_E:
                return rep.SetRespond(0, "Fail to connect FTP!");
            case RSFTP_LOGINED_FAILED_E:
                return rep.SetRespond(0, "User login failed!");
            case RSFTP_WRITEFILE_FAILED_E:
                return rep.SetRespond(0, "Write to file failed!");
            case RSFTP_CREATDIR_FAILED_E:
                return rep.SetRespond(0, "Create file folder failed!");
            case RSFTP_FTPCLOSE_FAILED_E:
                return rep.SetRespond(0, "Close FTP service failed!");
            case RSFTP_WRITEFILE_SUCCESS_E:
                return rep.SetRespond(1);
            default:
                return rep.SetRespond(0, "", "data_error");
            }
        }
    }

    void action_rangeFtpConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_FTP);
    }

    void action_getFtpConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_FTP);
    }

    void action_setFtpConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_FTP);
    }

    void action_testFtpConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_TEST, AST_FTP);
    }

#ifndef __PLATFORM_MTK_SSC335X__
    void action_IPFilterConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if ((ACTION_SET == type) && !(UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param)))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiNode<bool> ndIPFilterEnable("enable");
        ApiFixedNode<string, 2> ndChooseIPFilter("choose", list_of("Whitelist")("Blacklist"), false, 0);
        ApiFixedNode<string, 2> ndRestrictedType("restricted_type", list_of("Whitelist")("Blacklist"), false, 0);
        ApiFixedNode<string, 2> ndAddressType("ip_type", list_of("Ipv4")("Ipv6"), false, 0);
        ApiArrayNode ndWhitelist("whitelist", 0, 64);
        ApiArrayNode ndBlacklist("blacklist", 0, 64);
        ApiRangeNode<string> ndStartAddress("start_address", 0, 16);
        ApiRangeNode<string> ndEndAddress("end_address", 0, 16);
        ApiObjectNode ndListItem("");

        string Transfer;
        int nValue = 0;

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndIPFilterEnable);
            //rep.AddMemberRange(ndChooseIPFilter);
            rep.AddMemberRange(ndRestrictedType);

            hl::json::Value &whiteValue = rep.AddMemberRange(ndWhitelist, ndListItem);
            if (whiteValue != rep.GetData())
            {
                rep.AddMemberRange(ndStartAddress, &whiteValue);
                rep.AddMemberRange(ndEndAddress, &whiteValue);
                rep.AddMemberRange(ndAddressType, &whiteValue);
            }

            hl::json::Value &blackValue = rep.AddMemberRange(ndBlacklist, ndListItem);
            if (blackValue != rep.GetData())
            {
                rep.AddMemberRange(ndStartAddress, &blackValue);
                rep.AddMemberRange(ndEndAddress, &blackValue);
                rep.AddMemberRange(ndAddressType, &blackValue);
            }
        }
        else if (type == ACTION_GET)
        {
            unsigned int tnums = 0;
            const IpcSysJsonPara::NewIPFilterParam_t *pstNewIPFilter = NULL;
            GetStructPtrM(pstNewIPFilter, IpcSysJsonPara::NewIPFilterParam_t, IpcSysJsonPara::TYPE_NETWORK_IPFILTER_NEW);

            rep.AddMember(ndIPFilterEnable, pstNewIPFilter->EnableIPFilter);
            //rep.AddMember(ndChooseIPFilter, pstNewIPFilter->ChooseIPFilter);
            rep.AddMember(ndRestrictedType, pstNewIPFilter->RestrictedType);

            char buf[64] = {0};
            hl::json::Value arrWhiteList(hl::json::kArrayType);
            tnums = pstNewIPFilter->WhitelistCount > 100 ? 0 : pstNewIPFilter->WhitelistCount;
            for (unsigned int i = 0; i < tnums; i++)
            {
                hl::json::Value objWhiteItem(hl::json::kObjectType);

                rep.AddMember(ndAddressType, pstNewIPFilter->Whitelist[i].IPType, &objWhiteItem);

                rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
                Transfer.clear();
                Transfer = ipv6ToString(pstNewIPFilter->Whitelist[i].StartIPAddress, buf, pstNewIPFilter->Whitelist[i].IPType);
                rep.AddMember(ndStartAddress, Transfer, &objWhiteItem);
                rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
                Transfer.clear();
                Transfer = ipv6ToString(pstNewIPFilter->Whitelist[i].EndIPAddress, buf, pstNewIPFilter->Whitelist[i].IPType);
                rep.AddMember(ndEndAddress, Transfer, &objWhiteItem);

                rep.AddMember(ndListItem, objWhiteItem, &arrWhiteList);
            }

            rep.AddMember(ndWhitelist, ndListItem, arrWhiteList);

            hl::json::Value arrBlackList(hl::json::kArrayType);
            tnums = pstNewIPFilter->BlacklistCount > 100 ? 0 : pstNewIPFilter->BlacklistCount;
            for (unsigned int i = 0; i < tnums; i++)
            {
                hl::json::Value objBlackItem(hl::json::kObjectType);

                rep.AddMember(ndAddressType, pstNewIPFilter->Blacklist[i].IPType, &objBlackItem);

                rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
                Transfer.clear();
                Transfer = ipv6ToString(pstNewIPFilter->Blacklist[i].StartIPAddress, buf, pstNewIPFilter->Blacklist[i].IPType);
                rep.AddMember(ndStartAddress, Transfer, &objBlackItem);
                rs_memset_s(buf, sizeof(buf), 0, sizeof(buf));
                Transfer.clear();
                Transfer = ipv6ToString(pstNewIPFilter->Blacklist[i].EndIPAddress, buf, pstNewIPFilter->Blacklist[i].IPType);
                rep.AddMember(ndEndAddress, Transfer, &objBlackItem);

                rep.AddMember(ndListItem, objBlackItem, &arrBlackList);
            }

            rep.AddMember(ndBlacklist, ndListItem, arrBlackList);
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::NewIPFilterParam_t stIPFilterParam, stIPFilterParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPFILTER_NEW, stIPFilterParam);
            rs_memcpy_s(&stIPFilterParamBp, sizeof(stIPFilterParam), &stIPFilterParam, sizeof(stIPFilterParam));
            httpoptlog::WebEventOptLog optlog(NET_CLT_IPFILTER, atoi(user_name.c_str()), remoteip);
            if (rep.FindMember(ndIPFilterEnable, nValue))
                stIPFilterParam.EnableIPFilter = nValue;
            /*if (rep.FindMember(ndChooseIPFilter, nValue))
                stIPFilterParam.ChooseIPFilter = nValue;*/
            if (rep.FindMember(ndRestrictedType, nValue))
            {
                stIPFilterParam.RestrictedType = nValue;
				stIPFilterParam.ChooseIPFilter = nValue;
            }
            bool isFindWhiteList = false;
            bool isFindBlackList = false;
            const hl::json::Value &arrWhiteList = rep.FindMember(ndWhitelist, isFindWhiteList);
            const hl::json::Value &arrBlackList = rep.FindMember(ndBlacklist, isFindBlackList);

            if (stIPFilterParam.EnableIPFilter && !stIPFilterParam.ChooseIPFilter && !arrWhiteList.Size())
            {
                return rep.SetRespond(0, "To enable the whitelist function, you need to enter IP!", "ip_filter_list_empty");
            }
            else if (stIPFilterParam.EnableIPFilter && stIPFilterParam.ChooseIPFilter && !arrBlackList.Size())
            {
                return rep.SetRespond(0, "To enable the backelist function, you need to enter IP!", "ip_filter_list_empty");
            }

            if (isFindWhiteList && arrWhiteList.IsArray())
            {
                if (arrWhiteList.Size() > MAX_IP_LIMIT_NUM)
                {
                    return rep.SetRespond(0, "Lists over limit!");
                }

                stIPFilterParam.WhitelistCount = arrWhiteList.Size();

                for (unsigned int i = 0; i < MAX_IP_LIMIT_NUM; ++i)
                {
                    rs_memset_s(stIPFilterParam.Whitelist[i].StartIPAddress, sizeof(stIPFilterParam.Whitelist[i].StartIPAddress), 0, sizeof(stIPFilterParam.Whitelist[i].StartIPAddress));
                    rs_memset_s(stIPFilterParam.Whitelist[i].EndIPAddress, sizeof(stIPFilterParam.Whitelist[i].EndIPAddress), 0, sizeof(stIPFilterParam.Whitelist[i].EndIPAddress));

                    if (i < arrWhiteList.Size())
                    {
                        const hl::json::Value &objWhiteItem = arrWhiteList[i];

                        if (rep.FindMember(ndAddressType, nValue, &objWhiteItem))
                        {
                            stIPFilterParam.Whitelist[i].IPType = nValue;
                        }

                        if (rep.FindMember(ndStartAddress, Transfer, &objWhiteItem))
                        {
                            stringToIpv6(Transfer.c_str(), stIPFilterParam.Whitelist[i].StartIPAddress, stIPFilterParam.Whitelist[i].IPType);
                        }

                        string lastStr = Transfer;
                        if (rep.FindMember(ndEndAddress, Transfer, &objWhiteItem))
                        {
                            stringToIpv6(Transfer.c_str(), stIPFilterParam.Whitelist[i].EndIPAddress, stIPFilterParam.Whitelist[i].IPType);
                        }
                        if ((lastStr > Transfer) && (lastStr.length() >= Transfer.length()))
                        {
                            return rep.SetRespond(0, "Start IP can not lager than End IP!");
                        }
                    }
                }
            }

            if (isFindBlackList && arrBlackList.IsArray())
            {
                if (arrBlackList.Size() > MAX_IP_LIMIT_NUM)
                {
                    return rep.SetRespond(0, "Lists over limit!");
                }

                stIPFilterParam.BlacklistCount = arrBlackList.Size();

                for (unsigned int i = 0; i < MAX_IP_LIMIT_NUM; ++i)
                {
                    rs_memset_s(stIPFilterParam.Blacklist[i].StartIPAddress, sizeof(stIPFilterParam.Blacklist[i].StartIPAddress), 0, sizeof(stIPFilterParam.Blacklist[i].StartIPAddress));
                    rs_memset_s(stIPFilterParam.Blacklist[i].EndIPAddress, sizeof(stIPFilterParam.Blacklist[i].StartIPAddress), 0, sizeof(stIPFilterParam.Blacklist[i].StartIPAddress));

                    if (i < arrBlackList.Size())
                    {
                        const hl::json::Value &objBlackItem = arrBlackList[i];

                        if (rep.FindMember(ndAddressType, nValue, &objBlackItem))
                        {
                            stIPFilterParam.Blacklist[i].IPType = nValue;
                        }

                        if (rep.FindMember(ndStartAddress, Transfer, &objBlackItem))
                        {
                            stringToIpv6(Transfer.c_str(), stIPFilterParam.Blacklist[i].StartIPAddress, stIPFilterParam.Blacklist[i].IPType);
                        }

                        string lastStr = Transfer;

                        if (rep.FindMember(ndEndAddress, Transfer, &objBlackItem))
                        {
                            stringToIpv6(Transfer.c_str(), stIPFilterParam.Blacklist[i].EndIPAddress, stIPFilterParam.Blacklist[i].IPType);
                        }

                        if ((lastStr > Transfer) && (lastStr.length() >= Transfer.length()))
                        {
                            return rep.SetRespond(0, "Start IP can not lager than End IP!");
                        }
                    }
                }
            }

            if (rep.HasInValidMember())
            {
                optlog.SetOpResult(RE_PARAMETER_ERROR);
                return rep.SetRespond(0, "The request data error!");
            }

            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPFILTER_NEW, stIPFilterParam, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_IPFILTER_NEW, &stIPFilterParamBp, &stIPFilterParam);
        }

        return rep.SetRespond(1);
    }

    void action_rangeIPFilterConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_IPFilter);
    }

    void action_getIPFilterConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_IPFilter);
    }

    void action_setIPFilterConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_IPFilter);
    }
#endif

#ifdef _SUPPORT_DDNS_
    void action_DDNSConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &sid, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, 0);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if ((ACTION_SET == type || type == ACTION_TEST) && !(UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param)))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiNode<bool> ndDDNSEnable("ddns_enable");
        ApiFixedNode<string, 3> ndServer("server", list_of("NO_IP")("CHANGEIP"), list_of(12)(14));
        ApiFixedNode<string, 4> ndSwannServer("server", list_of("DDNS_3322")("DYNDNS")("NO_IP")("SWANNDVR"), list_of(3)(4)(12)(17));
#ifdef _SUPPORT_URMETHTTP_
        ApiFixedNode<string, 5> ndUrmetServer("server", list_of("DDNS_3322")("DYNDNS")("NO_IP")("URMETDDNS")("URMETDDNS2"), list_of(DDNS_3322)(DYNDNS)(NO_IP)(URMETDDNS)(URMETDDNS2));
        ApiFixedNode<string, 2> ndURMETDDNS("URMETDDNS", list_of("service_id")("getId"), false, 0);
        ApiFixedNode<string, 2> ndURMETDDNS2("URMETDDNS2", list_of("service_id")("getId"), false, 0);
#endif
        ApiRangeNode<string> ndDomain("domain", 0, 35);
        ApiFixedNode<string, 33> ndDomainSuffix("domain_suffix");
        ApiRangeNode<string> ndUser("username", 0, 35);
        ApiRangeNode<string> ndPassword("password", 0, 35);
        ApiObjectNode ndencPwd("base_enc_password");
        ApiRangeNode<string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);
        ApiNode<bool> ndPasswordEmpty("password_empty");
        ApiNode<bool> ndPageDisable("page_disable");
        ApiRangeNode<string> ndservice_id("service_id", 0, 32);
        ApiObjectNode ndServerContent("server_content"); 
        ApiFixedNode<string, 4> ndCHANGEIP("CHANGEIP", list_of("domain")("username")("password")("ddnstest"), false, 0);
        ApiFixedNode<string, 4> ndNO_IP("NO_IP", list_of("domain")("username")("password")("ddnstest"), false, 0);

        string Transfer;
        int nValue = 0;
        bool bFind = false;

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndPageDisable,true);
            rep.AddMemberRange(ndDDNSEnable);
            rep.AddMemberRange(ndPasswordEmpty);

            rep.AddMemberRange(ndServer);
            

            hl::json::Value &retDomain = rep.AddMemberRange(ndDomain, NULL, "Each range {min_len,max_len} corresponds to one ddns_enable state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(ndDomain, 0, 35, &retDomain);
            rep.AddMemberValueRange(ndDomain, 1, 35, &retDomain);

            hl::json::Value &retUser = rep.AddMemberRange(ndUser, NULL, "Each range {min_len,max_len} corresponds to one ddns_enable state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(ndUser, 0, 35, &retUser);
            rep.AddMemberValueRange(ndUser, 1, 35, &retUser);

            hl::json::Value &retPassword = rep.AddMemberRange(ndPassword, NULL, "Each range {min_len,max_len} corresponds to one ddns_enable state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(ndPassword, 0, 35, &retPassword);
            rep.AddMemberValueRange(ndPassword, 1, 35, &retPassword);

            hl::json::Value &ServerContentItem = rep.AddMemberRange(ndServerContent);
            rep.AddItemsMemberRange(ndCHANGEIP, &ServerContentItem);
            rep.AddItemsMemberRange(ndNO_IP, &ServerContentItem);
#ifdef _SUPPORT_URMETHTTP_
            rep.AddItemsMemberRange(ndURMETDDNS, &ServerContentItem);
            rep.AddItemsMemberRange(ndURMETDDNS2, &ServerContentItem);
#endif
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::DdnsParam_t *pDdnsParam = NULL;
            GetStructPtrM(pDdnsParam, IpcSysJsonPara::DdnsParam_t, IpcSysJsonPara::TYPE_NETWORK_DDNS);

            rep.AddMember(ndDDNSEnable, pDdnsParam->DdnsSwitch);

            
            rep.AddMember(ndServer, pDdnsParam->ServerAddr[0]);
            

            Transfer = pDdnsParam->HostName;
            rep.AddMember(ndDomain, Transfer);

            Transfer = pDdnsParam->UserName;
            rep.AddMember(ndUser, Transfer);

            rep.AddMember(ndPasswordEmpty, strlen(pDdnsParam->Password) ? false : true);
            Transfer = "";
            rep.AddMember(ndPassword, Transfer); // LSL
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::DdnsParam_t ddnsParam, ddnsParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_DDNS, ddnsParam);
            rs_memcpy_s(&ddnsParamBp, sizeof(ddnsParam), &ddnsParam, sizeof(ddnsParam));

            if (rep.FindMember(ndDDNSEnable, nValue))
            {
                ddnsParam.DdnsSwitch = nValue;
            }

            
            if (rep.FindMember(ndServer, nValue))
            {
                ddnsParam.ServerAddr[0] = nValue;
            }
            

            if (rep.FindMember(ndDomain, Transfer))
            {
                rs_strcpy_s(ddnsParam.HostName, sizeof(ddnsParam.HostName), Transfer.c_str());
            }

            if (rep.FindMember(ndUser, Transfer))
            {
                rs_strcpy_s(ddnsParam.UserName, sizeof(ddnsParam.UserName), Transfer.c_str());
            }
            httpoptlog::WebEventOptLog optlog(NET_CLT_DDNSSET, atoi(user_name.c_str()), remoteip);

            const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind);
            if (bFind && objInfo.IsObject())
            {
                string peer_key;
                if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo) &&
                    rep.FindMember(ndPeerKey, peer_key, &objInfo))
                {
                    string out;

                    if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out) && out.size())
                    {
                        if (ddnsParam.DdnsSwitch && out.empty())
                        {
                            Transfer = "< " + (ndencPwd.ObjName() + " out of range >,");
                            rep.AddInValidMember(Transfer);
                        }
                        else
                        {
                            rs_strcpy_s(ddnsParam.Password, sizeof(ddnsParam.Password), out.c_str());
                        }
                    }
                    else
                    {
                        Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                        rep.AddInValidMember(Transfer);
                    }
                }
            }
            else
            {
                if (ddnsParam.DdnsSwitch && !strlen(ddnsParam.Password))
                {
                    Transfer = "< " + (ndencPwd.ObjName() + " must be configured >,");
                    rep.AddInValidMember(Transfer);
                }
            }

            if (rep.HasInValidMember())
            {
                return rep.SetRespond(0, "The request data error!");
            }

            if (memcmp(&ddnsParam, &ddnsParamBp, sizeof(ddnsParam)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_DDNS, ddnsParam, true);
                Ddns::Instance()->DdnsUpdate(NULL, NULL);
            }

            rep.SetRespond(1);
        }
        else if (type == ACTION_TEST)
        {
            IpcSysJsonPara::DdnsParam_t *testDdns = Ddns::Instance()->m_DdnsInfo;

            
            if (rep.FindMember(ndServer, nValue))
            {
                testDdns->ServerAddr[0] = nValue;
            }
            

            if (rep.FindMember(ndDomain, Transfer))
            {
                rs_strcpy_s(testDdns->HostName, sizeof(testDdns->HostName), Transfer.c_str());
            }

            if (rep.FindMember(ndUser, Transfer))
            {
                rs_strcpy_s(testDdns->UserName, sizeof(testDdns->UserName), Transfer.c_str());
            }

            if (rep.FindMember(ndPassword, Transfer))
            {
                rs_strcpy_s(testDdns->Password, sizeof(testDdns->Password), Transfer.c_str());
            }

            const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind);
            if (bFind && objInfo.IsObject())
            {
                string peer_key;
                if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo) &&
                    rep.FindMember(ndPeerKey, peer_key, &objInfo))
                {
                    string out;

                    if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out) && out.size())
                    {
                        if (out.empty())
                        {
                            Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                            rep.AddInValidMember(Transfer);
                        }
                        else
                        {
                            rs_strcpy_s(testDdns->Password, sizeof(testDdns->Password), out.c_str());
                        }
                    }
                    else
                    {
                        Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                        rep.AddInValidMember(Transfer);
                    }
                }
            }
            else
            {
                const IpcSysJsonPara::DdnsParam_t *pDdnsParam = NULL;
                GetStructPtrM(pDdnsParam, IpcSysJsonPara::DdnsParam_t, IpcSysJsonPara::TYPE_NETWORK_DDNS);

                if (!strlen(pDdnsParam->Password) && !strlen(testDdns->Password))
                {
                    Transfer = "< " + (ndencPwd.ObjName() + " must be configured >,");
                    rep.AddInValidMember(Transfer);
                }
                else
                {
                    rs_strcpy_s(testDdns->Password, sizeof(testDdns->Password), pDdnsParam->Password);
                }
            }

            Ddns::Instance()->m_DdnsTestFlag = RS_TRUE;
            int result = -1;
            result = MainThread::Instance()->DDNSTest();

            switch (result)
            {
            case 0:
                return rep.SetRespond(1);
            case -1:
                return rep.SetRespond(0, "System error!");
            case DYNDNS_ERR_DNS:
                return rep.SetRespond(0, "net_unreachable_or_dns_wrong", "connect_error", 500);
            case DYNDNS_ERR_SOCKET:
                return rep.SetRespond(0, "Socket create error", "connect_error");
            case DYNDNS_ERR_CONNECT:
                return rep.SetRespond(0, "Connect failed", "connect_error");
            case DYNDNS_ERR_CONNECT_TIMEOUT:
                return rep.SetRespond(0, "Connect server timed out", "connect_error");
            case DYNDNS_ERR_CONNECT_IP_TIMEOUT:
                return rep.SetRespond(0, "Connect IP server timed out", "connect_error");
            case DYNDNS_ERR_CONNECT_DDNS_TIMEOUT:
                return rep.SetRespond(0, "Connect DDNS server timed out", "connect_error");
            case DYNDNS_ERR_GETSOCKOPT:
                return rep.SetRespond(0, "Get socket opt error", "network_info_error");
            case DYNDNS_ERR_SETSOCKOPT:
                return rep.SetRespond(0, "Set socket opt error", "network_info_error");
            case DYNDNS_ERR_SELECT:
                return rep.SetRespond(0, "Select error", "send_error");
            case DYNDNS_ERR_SEND:
                return rep.SetRespond(0, "Send data error", "send_error");
            case DYNDNS_ERR_SEND_TIMEOUT:
                return rep.SetRespond(0, "Send request to DynDNS server timed out", "send_error");
            case DYNDNS_ERR_RECEIVE:
                return rep.SetRespond(0, "Receive data error", "reveive_error");
            case DYNDNS_ERR_RECEIVE_TIMEOUT:
                return rep.SetRespond(0, "DDNS Server Response Timed Out", "reveive_error");
            case DYNDNS_ERR_HTTPGET:
                return rep.SetRespond(0, "Http get data error", "reveive_error");
            case DYNDNS_ERR_badauth:
                return rep.SetRespond(0, "Invalid user name or password", "user_auth_failed");
            case DYNDNS_ERR_nohost:
                return rep.SetRespond(0, "Host name does not exist", "network_info_error");
            case DYNDNS_ERR_nohostuser:
                return rep.SetRespond(0, "Host name or user name does not exist", "network_info_error");
            case DYNDNS_ERR_abuse:
                return rep.SetRespond(0, "Host name exists, but blocked", "network_info_error");
            case DYNDNS_ERR_911:
                return rep.SetRespond(0, "The user name or password cannot be NULL", "network_info_error");
            case DYNDNS_ERR_badsys:
                return rep.SetRespond(0, "Invalid system", "network_info_error");
            case DYNDNS_ERR_badagent:
                return rep.SetRespond(0, "Invalid agent", "network_info_error");
            case DYNDNS_ERR_not_donator:
                return rep.SetRespond(0, "Not donator, update stopped", "network_info_error");
            case DYNDNS_ERR_not_fqdn:
                return rep.SetRespond(0, "Not a fully-qualified domain name", "network_info_error");
            case DYNDNS_ERR_not_yours:
                return rep.SetRespond(0, "Host exists but under different account", "network_info_error");
            case DYNDNS_ERR_numhost:
                return rep.SetRespond(0, "Too many or too few hosts found", "network_info_error");
            case DYNDNS_ERR_dnserr:
                return rep.SetRespond(0, "DNS service error, please try again an hour later", "connect_error");
            case DYNDNS_ERR_IP_RESPONSE:
                return rep.SetRespond(0, "Requested IP address failed", "send_error");
            default:
                return rep.SetRespond(0, "", "unknown_error");
            }
        }
#ifdef _SUPPORT_URMETHTTP_
        else if (type == ACTION_GETDDNSID)
        {
            const IpcSysJsonPara::KeyParam_t *pKeyParam = NULL;
            GetStructPtrM(pKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
            const IpcSysJsonPara::DdnsParam_t *pDDNSParam = NULL;
            GetStructPtrM(pDDNSParam, IpcSysJsonPara::DdnsParam_t, IpcSysJsonPara::TYPE_NETWORK_DDNS);

            if ((NULL == strstr((RS_S8 *)pKeyParam->ServiceID, "ur") && pDDNSParam->ServerAddr[0] == URMETDDNS2) ||
                (NULL == strstr((RS_S8 *)pKeyParam->ServiceIDEx, "sn") && pDDNSParam->ServerAddr[0] == URMETDDNS))
            {
                Ddns::Instance()->GetURMETDDNSID();
            }

            if (pDDNSParam->ServerAddr[0] == URMETDDNS2)
            {
                if (NULL == strstr((RS_S8 *)pKeyParam->ServiceID, "ur"))
                {
                    DEBUG("GetDDNSID failed");
                    Transfer = "";
                    rep.AddMember(ndservice_id, Transfer);
                    DEBUG("*****ddnsid:%s\n", Transfer.c_str());
                    return rep.SetRespond(0, "Connect DDNS server timed out", "connect_ddns_server_timeout");
                }
                else
                {
                    Transfer = pKeyParam->ServiceID;
                    rep.AddMember(ndservice_id, Transfer);
                    DEBUG("*****ddnsid:%s\n", Transfer.c_str());
                }
            }
            else if (pDDNSParam->ServerAddr[0] == URMETDDNS)
            {
                if (NULL == strstr((RS_S8 *)pKeyParam->ServiceIDEx, "sn"))
                {
                    DEBUG("GetDDNSID failed");
                    Transfer = "";
                    rep.AddMember(ndservice_id, Transfer);
                    DEBUG("*****ddnsid:%s\n", Transfer.c_str());
                    return rep.SetRespond(0, "Connect DDNS server timed out", "connect_ddns_server_timeout");
                }
                else
                {
                    Transfer = pKeyParam->ServiceIDEx;
                    rep.AddMember(ndservice_id, Transfer);
                    DEBUG("*****ddnsid:%s\n", Transfer.c_str());
                }
            }
        }
#endif
    }

    void action_rangeDDNSConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_DDNS);
    }

    void action_getDDNSConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_DDNS);
    }

    void action_setDDNSConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_DDNS);
    }

    void action_testDDNSConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_TEST, AST_DDNS);
    }
#ifdef _SUPPORT_URMETHTTP_
    void action_DDNSGetIdConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GETDDNSID, AST_DDNS);
    }
#endif
#endif

#if defined(__PLATFORM_NT9856X__) &&  defined(_SDK_NT98566_)
	void action_56xWlan(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
	{
		HTTP_API_CALL_DBG
        bool writelog = (type == ACTION_SET) ? true : false;
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, writelog);

        if (!rep.IsValid(user_name))
            return;
        if (ACTION_SET == type && !UserManage::checkAdminUser(user_name.c_str()))
        {
            rep.SetRespond(0, "No permission!", "no_permission");
            return;
        }

        string Transfer;
        int nValue = 0;
        ApiArrayNode ndWifiInfo("wifi_info", 0, 100);
        ApiObjectNode ndWifiItem("");
        ApiRangeNode<string> ndSSID("ssid", 0, 35);                  
        ApiRangeNode<int> ndSignalStrength("signal_strength", 0, 4); 
        ApiRangeNode<string> ndSecurity("security", 0, 127);         

        
        ApiFixedNode<string, 1> ndWifiNetMode("network_mode_type", list_of("Dhcp"), list_of(0)); 
        ApiRangeNode<string> ndIPAddress("ip_address", 7, 15);                                                
        ApiRangeNode<string> ndSubnetMask("subnet_mask", 7, 15);                                              
        ApiRangeNode<string> ndGateway("gateway", 7, 15);                                                     
        ApiRangeNode<string> ndPasswordy("password", 0, 127);                                                 
        ApiObjectNode ndencPwd("base_enc_password");
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);
        ApiRangeNode<string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);

        if (type == ACTION_RANGE)
        {
            hl::json::Value &ndWifiInfoItem = rep.AddMemberRange(ndWifiInfo);
            rep.AddItemsMemberRange(ndSSID, &ndWifiInfoItem);
            rep.AddItemsMemberRange(ndSignalStrength, &ndWifiInfoItem);
            rep.AddItemsMemberRange(ndSecurity, &ndWifiInfoItem);

            rep.AddItemsMemberRange(ndPasswordy, &ndWifiInfoItem);
        }

		else if (type == ACTION_GET) // ScanWlan
        {
        	std::vector<RouterInfo_S> vRouterInfo;
			if(!WifiManage::Instance()->ScanRouter(vRouterInfo,true))
			{
				rep.SetRespond(0, "No available wifi found!");
				rep.SetRespond(1);
			}

			int Routernumber = vRouterInfo.size() > 100 ? 100 : vRouterInfo.size();
			hl::json::Value objWiFiNewArray(hl::json::kArrayType);

            for (int i = 0; i < Routernumber; i++)
            {
                hl::json::Value objWiFiNew(hl::json::kObjectType);
                std::string Transfer;

                Transfer = vRouterInfo[i].ssid;
                rep.AddMember(ndSSID, Transfer, &objWiFiNew);
                rep.AddMember(ndSignalStrength, vRouterInfo[i].signal_strength[1], &objWiFiNew);
                Transfer = vRouterInfo[i].encryption_type;
                rep.AddMember(ndSecurity, Transfer, &objWiFiNew);
                rep.AddMember(ndWifiItem, objWiFiNew, &objWiFiNewArray);
            }
                rep.AddMember(ndWifiInfo, ndWifiItem, objWiFiNewArray);
			
		}
		else if (type == ACTION_SET) // JoinWlan
        {
			IpcSysJsonPara::NewWifiParam_t WifiParam, WifiParambp;
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, WifiParam);
            rs_memcpy_s(&WifiParambp, sizeof(WifiParam), &WifiParam, sizeof(WifiParam));
			bool bFind = false;
			
			RouterInfo_S pstRouterInfo{};
			const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind);
			if (bFind && objInfo.IsObject())
			{
				string peer_key;

				if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo) &&
					rep.FindMember(ndPeerKey, peer_key, &objInfo))
				{
					string out;

					if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out) && out.size())
					{
						if (out.length() > 0 && out.length() < 37)
						{
							rs_strcpy_s(pstRouterInfo.password, sizeof(pstRouterInfo.password), out.c_str());
							rs_strcpy_s(WifiParam.pwd, sizeof(WifiParam.pwd), out.c_str());
							CDEBUG(DBG_COLOR_GREEN, "enc passw[%s]", pstRouterInfo.password);
						}
						else
						{
							MainThread::Instance()->m_IPChangeFlag = 0;
							return rep.SetRespond(0, "The  Wifi Password out of range !");
						}
					}
					else
					{
						Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
						return rep.SetRespond(0, Transfer);
					}
				}
			}

			WifiParam.wifiSwitch = 1;

			std::string Transfer;

			if (rep.FindMember(ndWifiNetMode, nValue))
			{
				WifiParam.netMode = nValue;
			}

			if (rep.FindMember(ndIPAddress, Transfer))
			{
				if (WifiParam.netMode != WIRELESS_DHCP)
				{
					if (!parseIP(Transfer))
					{
						return rep.SetRespond(0, "The request data error! <" + (ndIPAddress.ObjName() + " [" + Transfer + "]>"));
					}
				}
				if (!stringToIP(Transfer, WifiParam.ip))
				{
					return rep.SetRespond(0, "The request data error! <" + (ndIPAddress.ObjName() + " [" + Transfer + "]>"));
				}
			}

			if (rep.FindMember(ndSubnetMask, Transfer))
			{
				if (!stringToIP(Transfer, WifiParam.netmask))
				{
					return rep.SetRespond(0, "The request data error! <" + (ndSubnetMask.ObjName() + " [" + Transfer + "]>"));
				}
			}

			if (rep.FindMember(ndGateway, Transfer))
			{
				if (!stringToIP(Transfer, WifiParam.gateway))
				{
					return rep.SetRespond(0, "The request data error! <" + (ndGateway.ObjName() + " [" + Transfer + "]>"));
				}
			}

			if (rep.FindMember(ndSSID, Transfer))
			{
				if (Transfer.length() > 0)
				{
					if (Transfer.length() < 129)
					{
						rs_strcpy_s(WifiParam.ssid, sizeof(WifiParam.ssid), Transfer.c_str());
						rs_strcpy_s(pstRouterInfo.ssid, sizeof(pstRouterInfo.ssid), WifiParam.ssid);
					}
					else
						return rep.SetRespond(0, "The  Wifi SSID out of range !");
				}
				else
				{
					rs_strcpy_s(pstRouterInfo.ssid, sizeof(pstRouterInfo.ssid), WifiParam.ssid);
				}
			}
			else
			{
				rs_strcpy_s(pstRouterInfo.ssid, sizeof(pstRouterInfo.ssid), WifiParam.ssid);
			}


			if (strlen(WifiParam.pwd) == 0)
			{
				WifiParam.encryptType= 0;
				rs_strcpy_s(pstRouterInfo.encryption_type, sizeof(pstRouterInfo.encryption_type), "NONE");
			}
			else
			{
				WifiParam.encryptType = 2;
				rs_strcpy_s(pstRouterInfo.encryption_type, sizeof(pstRouterInfo.encryption_type), "WPAPSK");
			}

			#ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_
            VoiceBroadcastManage::Instance()->StartBroadcast(VoiceBroadcastManage::VBT_WIFI_CONNECTING);
           	#endif
			if (WifiManage::Instance()->ConnectRouter(&pstRouterInfo) != 1)
			{
				#ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_
	            VoiceBroadcastManage::Instance()->StartBroadcast(VoiceBroadcastManage::VBT_CONFIGURE_WIFI_FAILED);
	           	#endif

				sleep(2);
				
				#ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_
	            VoiceBroadcastManage::Instance()->StartBroadcast(VoiceBroadcastManage::VBT_WIFI_CONNECTING);
	           	#endif
				
				if(WifiManage::Instance()->ConnectRouter() != 1)
				{
					#ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_
		            VoiceBroadcastManage::Instance()->StartBroadcast(VoiceBroadcastManage::VBT_CONFIGURE_WIFI_FAILED);
		           	#endif
				}
				else
				{
					#ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_
		            VoiceBroadcastManage::Instance()->StartBroadcast(VoiceBroadcastManage::VBT_CONFIGURE_WIFI_SUCCESS);
		           	#endif
				}
				return rep.SetRespond(0, "WiFi connection failed!");
			}
			else
			{
				#ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_
	            VoiceBroadcastManage::Instance()->StartBroadcast(VoiceBroadcastManage::VBT_CONFIGURE_WIFI_SUCCESS);
	           	#endif
				MainThread::Instance()->m_bBlockedRestart = RS_TRUE;
            	SET_JSON_PARAME_CB(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, WifiParam, true, MainThread::Instance()->blocked_restart_callback);
            	while (MainThread::Instance()->m_bBlockedRestart)
                	usleep(100);
				return rep.SetRespond(1);
			}
		}
	}
#endif


#ifdef _SUPPORT_NETWORK_WIFI_
    void action_wlan(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        bool writelog = (type == ACTION_SET) ? true : false;
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, writelog);

        if (!rep.IsValid(user_name))
            return;
        if (ACTION_SET == type && !UserManage::checkAdminUser(user_name.c_str()))
        {
            rep.SetRespond(0, "No permission!", "no_permission");
            return;
        }

        if (pCMainThread()->m_pCRsWpaCtrlAdapter == NULL)
        {
            return rep.SetRespond(0, "The error request!");
        }

        if (pCMainThread()->m_pCRsWpaCtrlAdapter->GetWifiInitStatus() == RS_FALSE)
        {
            pCMainThread()->m_pCRsWpaCtrlAdapter->StartWpaModule(RS_FALSE);
        }

        string Transfer;
        int nValue = 0;
        ApiArrayNode ndWifiInfo("wifi_info", 0, 100);
        ApiObjectNode ndWifiItem("");
        ApiRangeNode<string> ndSSID("ssid", 0, 35);                  
        ApiRangeNode<int> ndSignalStrength("signal_strength", 0, 4); 
        ApiRangeNode<string> ndSecurity("security", 0, 127);         

        ApiFixedNode<string, 2> ndWifiNetMode("network_mode_type", list_of("Dhcp")("Static"), list_of(0)(1)); 
        ApiRangeNode<string> ndIPAddress("ip_address", 7, 15);                                                
        ApiRangeNode<string> ndSubnetMask("subnet_mask", 7, 15);                                              
        ApiRangeNode<string> ndGateway("gateway", 7, 15);                                                     
        ApiRangeNode<string> ndPasswordy("password", 0, 127);                                                 
        ApiObjectNode ndencPwd("base_enc_password");
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);
        ApiRangeNode<string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);

        if (type == ACTION_RANGE)
        {
            hl::json::Value &ndWifiInfoItem = rep.AddMemberRange(ndWifiInfo);
            rep.AddItemsMemberRange(ndSSID, &ndWifiInfoItem);
            rep.AddItemsMemberRange(ndSignalStrength, &ndWifiInfoItem);
            rep.AddItemsMemberRange(ndSecurity, &ndWifiInfoItem);

            rep.AddItemsMemberRange(ndPasswordy, &ndWifiInfoItem);
        }
        else if (type == ACTION_GET) // ScanWlan
        {
            Routpeat_t *pstRoutpeat = new Routpeat_t[100];
            RS_S32 s32GetSize = pCMainThread()->m_pCRsWpaCtrlAdapter->GetWifiRouterStation((RS_S8 *)pstRoutpeat, sizeof(Routpeat_t) * 100);
            if (s32GetSize < 0)
            {
                delete[] pstRoutpeat;
                pstRoutpeat = NULL;
                if (-2 == s32GetSize)
                {
                    return rep.SetRespond(0, "Get Wifi List Failed!");
                }
                else
                {
                    return rep.SetRespond(1, "Wifi router not found!");
                }
            }

            RS_S32 Routernumber = pCMainThread()->m_pCRsWpaCtrlAdapter->GetWifiRouternumber();

            Routernumber = Routernumber > 100 ? 100 : Routernumber;

            if (pIpcJParmManage().getFuncSwitch()->WirelessEnable || pIpcJParmManage().getFuncSwitch()->WifiEnable)
            {
                hl::json::Value objWiFiNewArray(hl::json::kArrayType);

                for (int i = 0; i < Routernumber; i++)
                {
                    hl::json::Value objWiFiNew(hl::json::kObjectType);
                    std::string Transfer;

                    Transfer = pstRoutpeat[i].ssid;
                    rep.AddMember(ndSSID, Transfer, &objWiFiNew);
                    rep.AddMember(ndSignalStrength, pstRoutpeat[i].rssi / 10, &objWiFiNew);
                    Transfer = pstRoutpeat[i].security;
                    rep.AddMember(ndSecurity, Transfer, &objWiFiNew);
                    rep.AddMember(ndWifiItem, objWiFiNew, &objWiFiNewArray);
                }

                rep.AddMember(ndWifiInfo, ndWifiItem, objWiFiNewArray);
            }
            else
            {
                delete[] pstRoutpeat;
                pstRoutpeat = NULL;
                rep.SetRespond(0, "No available wifi found!");
            }

            delete[] pstRoutpeat;
            pstRoutpeat = NULL;
            pCMainThread()->m_isWifiConfigJoin = RS_TRUE;
            rep.SetRespond(1);
        }

        else if (type == ACTION_SET) // JoinWlan
        {
            IpcSysJsonPara::NewWifiParam_t WifiParam, WifiParambp;
            Routpeat_t stRoutpeat;
            rs_memset_s(&stRoutpeat, sizeof(stRoutpeat), 0, sizeof(stRoutpeat));
            rs_memset_s(&WifiParam, sizeof(WifiParam), 0, sizeof(WifiParam));
            rs_memset_s(&WifiParambp, sizeof(WifiParambp), 0, sizeof(WifiParambp));
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, WifiParam);
            rs_memcpy_s(&WifiParambp, sizeof(WifiParam), &WifiParam, sizeof(WifiParam));

            bool bFind = false;
            
            const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind);
            if (bFind && objInfo.IsObject())
            {
                string peer_key;

                if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo) &&
                    rep.FindMember(ndPeerKey, peer_key, &objInfo))
                {
                    string out;

                    if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out) && out.size())
                    {
                        if (out.length() > 0 && out.length() < 37)
                        {
                            rs_strcpy_s(stRoutpeat.pskValue, sizeof(stRoutpeat.pskValue), out.c_str());
                            CDEBUG(DBG_COLOR_GREEN, "enc passw[%s]", stRoutpeat.pskValue);
                        }
                        else
                        {
                            MainThread::Instance()->m_IPChangeFlag = 0;
                            return rep.SetRespond(0, "The  Wifi Password out of range !");
                        }
                    }
                    else
                    {
                        Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                        return rep.SetRespond(0, Transfer);
                    }
                }
            }

            WifiParam.wifiSwitch = 1;

            std::string Transfer;

            if (rep.FindMember(ndWifiNetMode, nValue))
            {
                WifiParam.netMode = nValue;
            }

            if (rep.FindMember(ndIPAddress, Transfer))
            {
                if (WifiParam.netMode != WIRELESS_DHCP)
                {
                    if (!parseIP(Transfer))
                    {
                        return rep.SetRespond(0, "The request data error! <" + (ndIPAddress.ObjName() + " [" + Transfer + "]>"));
                    }
                }
                if (!stringToIP(Transfer, WifiParam.ip))
                {
                    return rep.SetRespond(0, "The request data error! <" + (ndIPAddress.ObjName() + " [" + Transfer + "]>"));
                }
            }

            if (rep.FindMember(ndSubnetMask, Transfer))
            {
                if (!stringToIP(Transfer, WifiParam.netmask))
                {
                    return rep.SetRespond(0, "The request data error! <" + (ndSubnetMask.ObjName() + " [" + Transfer + "]>"));
                }
            }

            if (rep.FindMember(ndGateway, Transfer))
            {
                if (!stringToIP(Transfer, WifiParam.gateway))
                {
                    return rep.SetRespond(0, "The request data error! <" + (ndGateway.ObjName() + " [" + Transfer + "]>"));
                }
            }

            if (rep.FindMember(ndSSID, Transfer))
            {
                if (Transfer.length() > 0)
                {
                    if (Transfer.length() < 129)
                    {
                        rs_strcpy_s(WifiParam.ssid, sizeof(WifiParam.ssid), Transfer.c_str());
                        rs_strcpy_s(stRoutpeat.ssid, sizeof(stRoutpeat.ssid), WifiParam.ssid);
                    }
                    else
                        return rep.SetRespond(0, "The  Wifi SSID out of range !");
                }
                else
                {
                    rs_strcpy_s(stRoutpeat.ssid, sizeof(stRoutpeat.ssid), WifiParam.ssid);
                }
            }
            else
            {
                rs_strcpy_s(stRoutpeat.ssid, sizeof(stRoutpeat.ssid), WifiParam.ssid);
            }

            WifiParam.isOnlineAPconnect = RS_TRUE;
            MainThread::Instance()->m_bBlockedRestart = RS_TRUE;
            SET_JSON_PARAME_CB(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, WifiParam, true, MainThread::Instance()->blocked_restart_callback);
            while (MainThread::Instance()->m_bBlockedRestart)
                usleep(100);

            char WifiEncryptType = {0};
            if (strlen(WifiParam.pwd) != 0)
            {
                rs_memcpy_s(&WifiEncryptType, sizeof("NONE"), "NONE", sizeof("NONE"));
            }
            else
            {
                rs_memcpy_s(&WifiEncryptType, sizeof("WPA-PSK"), "WPA-PSK", sizeof("WPA-PSK"));
            }

            RS_BOOL wifiStatus = pCMainThread()->m_pCRsWpaCtrlAdapter->GetWifiInitStatus();
            if (pCMainThread()->m_pCRsWpaCtrlAdapter->Connect(stRoutpeat.ssid, stRoutpeat.pskValue, &WifiEncryptType, wifiStatus) != RS_FALSE)
            {
                return rep.SetRespond(1);
            }
            else
            {
                IpcSysJsonPara::NewWifiParam_t WifiParam = {0};
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, WifiParam);
                WifiParam.isOnlineAPconnect = RS_FALSE;
                SET_JSON_PARAME_CB(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, WifiParam, true, MainThread::Instance()->blocked_restart_callback);
                return rep.SetRespond(0, "WiFi connection failed!");
            }
        }
    }
#endif

#if defined(__PLATFORM_NT9856X__) || defined(_SUPPORT_NETWORK_WIFI_)
    void action_rangeWlan(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_Wifi);
    }
    void action_scanWlan(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_Wifi);
    }

    void action_joinWlan(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_Wifi);
    }
#endif

#ifdef _SUPPORT_NETWORK_IEEE8021X_
#include <zlib.h>

    void action_IEEE8021xConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));
        if (!rep.IsValid(user_name))
        {
            return;
        }

        if ((ACTION_SET == type) && !(UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param)))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiNode<bool> ndIeeeEnable("ieee_enable");
        ApiRangeNode<std::string> ndUserName("username", 0, 127);
        ApiRangeNode<std::string> ndPassword("password", 0, 127);
        ApiNode<bool> ndPasswordEmpty("password_empty");
        ApiObjectNode ndencPwd("base_enc_password");
        ApiRangeNode<std::string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        ApiRangeNode<std::string> ndPeerKey("peer_key", 0, 1024);
        
        ApiFixedNode<std::string, 6> ndProtocolType("authentication_type", list_of("EAP-MD5")("EAP-MSCHAPv2")("EAP-LEAP")("EAP-PEAP")("EAP-TTLS")("EAP-TLS"), list_of(0)(1)(2)(3)(4)(5));
        ApiFixedNode<std::string, 3> ndEapolVersion("eapol_version", list_of("IEEE802.1X-2001")("IEEE802.1X-2004")("IEEE802.1X-2010"), list_of(1)(2)(3));
        ApiObjectNode authentication("authentication");
        ApiObjectNode client_passwd_auth_only("client_passwd_auth_only");
        ApiObjectNode client_passwd_auth_server_certificate("client_passwd_auth_server_certificate");
        ApiObjectNode client_certificate_server_certificate("client_certificate_server_certificate");

        ApiRangeNode<std::string> ca_cert("ca_cert", 0, 10 * 1024);
        ApiRangeNode<std::string> client_cert("client_cert", 0, 10 * 1024);
        ApiRangeNode<std::string> private_key("private_key", 0, 10 * 1024);
        ApiRangeNode<std::string> ndPrivKeyPassword("private_key_password", 0, 127);
        ApiNode<bool> ndPrivKeyPasswordEmpty("private_key_password_empty");
        ApiObjectNode ndencPrivKeyPwd("base_enc_private_key_password");
        ApiNode<bool> ndInstallButton("install_button");
        ApiNode<bool> ndDeleteButton("delete_button");

        std::string Transfer;
        int nValue = 0;
        bool bFind = false;

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndIeeeEnable);
            hl::json::Value &retUserName = rep.AddMemberRange(ndUserName, NULL, "Each range {min_len,max_len} corresponds to one ieee_enable state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(ndUserName, 0, 127, &retUserName);
            rep.AddMemberValueRange(ndUserName, 1, 127, &retUserName);

            hl::json::Value &retPassword = rep.AddMemberRange(ndPassword, NULL, "Each range {min_len,max_len} corresponds to one ieee_enable state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(ndPassword, 0, 127, &retPassword);
            rep.AddMemberValueRange(ndPassword, 1, 127, &retPassword);
            rep.AddMemberRange(ndPasswordEmpty);
            rep.AddMemberRange(ndProtocolType);
            rep.AddMemberRange(ndEapolVersion);

            hl::json::Value &objItem = rep.AddMemberRange(authentication);
            hl::json::Value &objClientOnly = rep.AddItemsMemberRange(client_passwd_auth_only, &objItem);

            hl::json::Value &objClientPasswdServerCert = rep.AddItemsMemberRange(client_passwd_auth_server_certificate, &objItem);
            rep.AddMemberRange(ca_cert, &objClientPasswdServerCert);
            rep.AddMemberRange(ndInstallButton, &objClientPasswdServerCert);
            rep.AddMemberRange(ndDeleteButton, &objClientPasswdServerCert);

            hl::json::Value &objClientCertServerCert = rep.AddItemsMemberRange(client_certificate_server_certificate, &objItem);
            rep.AddMemberRange(ca_cert, &objClientCertServerCert);
            rep.AddMemberRange(client_cert, &objClientCertServerCert);
            rep.AddMemberRange(private_key, &objClientCertServerCert);
            rep.AddMemberRange(ndPrivKeyPassword, &objClientCertServerCert);
            rep.AddMemberRange(ndPrivKeyPasswordEmpty, &objClientCertServerCert);
            rep.AddMemberRange(ndInstallButton, &objClientCertServerCert);
            rep.AddMemberRange(ndDeleteButton, &objClientCertServerCert);
        }
        else if (type == ACTION_GET)
        {
            IpcSysJsonPara::NEW_IEEE8021XParam_t stNEWIEEE8021XParam;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_IEEE8021X, stNEWIEEE8021XParam);

            rep.AddMember(ndIeeeEnable, stNEWIEEE8021XParam.ieee8021x_switch);
            if(stNEWIEEE8021XParam.auth_methods == 0 || stNEWIEEE8021XParam.auth_methods == 1)
            {
                rep.AddMember(ndProtocolType, stNEWIEEE8021XParam.auth_methods);
            }
            else if(stNEWIEEE8021XParam.auth_methods == 2)                
            {
                DEBUG("[IEEE8021X] auth_methods = 2 not add!\n");
            }
            else if(stNEWIEEE8021XParam.auth_methods == 3 || stNEWIEEE8021XParam.auth_methods == 4 || stNEWIEEE8021XParam.auth_methods == 5)
            {
                rep.AddMember(ndProtocolType, stNEWIEEE8021XParam.auth_methods - 1);
            }
            else
            {
                DEBUG("[IEEE8021X] not this auth_methods add!\n");     
            }
            rep.AddMember(ndEapolVersion, stNEWIEEE8021XParam.eapol_version);

            Transfer = stNEWIEEE8021XParam.user_name;
            rep.AddMember(ndUserName, Transfer);

            Transfer = "";
            rep.AddMember(ndPassword, Transfer);
            rep.AddMember(ndPasswordEmpty, strlen(stNEWIEEE8021XParam.password) ? false : true);

            hl::json::Value objInfoItem(hl::json::kObjectType);
            {
                hl::json::Value objInfo(hl::json::kObjectType);

                if ((0 == stNEWIEEE8021XParam.ca_cert.https_custom_size[0]) ||
                    (0 == stNEWIEEE8021XParam.client_cert.https_custom_size[0]) ||
                    (0 == stNEWIEEE8021XParam.private_key.https_custom_size[0]))
                {
                    rep.AddMember(ndInstallButton, true, &objInfo);
                    rep.AddMember(ndDeleteButton, false, &objInfo);
                }
                else
                {
                    rep.AddMember(ndInstallButton, false, &objInfo);
                    rep.AddMember(ndDeleteButton, true, &objInfo);
                }

                Transfer = "";
                rep.AddMember(ndPrivKeyPassword, Transfer, &objInfo);
                rep.AddMember(ndPrivKeyPasswordEmpty, strlen(stNEWIEEE8021XParam.private_key_password) ? false : true, &objInfo);

                rep.AddMember(client_certificate_server_certificate, objInfo, &objInfoItem);
            }

            {
                hl::json::Value objInfo(hl::json::kObjectType);

                Transfer = "";
                rep.AddMember(ndPassword, Transfer, &objInfo);
                rep.AddMember(ndPasswordEmpty, strlen(stNEWIEEE8021XParam.password) ? false : true, &objInfo);

                if (0 == stNEWIEEE8021XParam.ca_cert.https_custom_size[0])
                {
                    rep.AddMember(ndInstallButton, true, &objInfo);
                    rep.AddMember(ndDeleteButton, false, &objInfo);
                }
                else
                {
                    rep.AddMember(ndInstallButton, false, &objInfo);
                    rep.AddMember(ndDeleteButton, true, &objInfo);
                }

                rep.AddMember(client_passwd_auth_server_certificate, objInfo, &objInfoItem);
            }

            {
                hl::json::Value objInfo(hl::json::kObjectType);
                rep.AddMember(client_passwd_auth_only, objInfo, &objInfoItem);
            }

            rep.AddMember(authentication, objInfoItem);
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::NEW_IEEE8021XParam_t stIeee8021xParam, stIeee8021xParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_IEEE8021X, stIeee8021xParam);
            rs_memcpy_s(&stIeee8021xParamBp, sizeof(stIeee8021xParam), &stIeee8021xParam, sizeof(stIeee8021xParam));
            if (rep.FindMember(ndIeeeEnable, nValue))
            {
                stIeee8021xParam.ieee8021x_switch = nValue;
            }
            if (rep.FindMember(ndUserName, Transfer))
            {
                if (stIeee8021xParam.ieee8021x_switch && Transfer.empty())
                {
                    Transfer = "< " + (ndUserName.ObjName() + " out of range >,");
                    rep.AddInValidMember(Transfer);
                }
                else
                {
                    rs_strcpy_s(stIeee8021xParam.user_name, sizeof(stIeee8021xParam.user_name), Transfer.c_str());
                }
            }
            else
            {
                Transfer = "< " + (ndUserName.ObjName() + " must be configured >,");
                rep.AddInValidMember(Transfer);
            }
            const hl::json::Value &objPwdInfo = rep.FindMember(ndencPwd, bFind);
            if (bFind && objPwdInfo.IsObject())
            {
                std::string peer_key;

                if (rep.FindMember(ndcipher, Transfer, &objPwdInfo) && rep.FindMember(ndseq, nValue, &objPwdInfo) &&
                    rep.FindMember(ndPeerKey, peer_key, &objPwdInfo))
                {
                    std::string out;

                    if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out) && out.size())
                    {
                        rs_strcpy_s(stIeee8021xParam.password, sizeof(stIeee8021xParam.password), out.c_str());
                    }
                    else
                    {
                        Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                        rep.AddInValidMember(Transfer);
                    }
                }
            }
            if (rep.FindMember(ndProtocolType, nValue))
            {
                if(nValue == 0 || nValue == 1)
                {
                    stIeee8021xParam.auth_methods = nValue;
                }
                else if(nValue == 2 || nValue == 3 || nValue == 4)
                {
                    stIeee8021xParam.auth_methods = nValue + 1;
                } 
                else
                {
                    CDEBUG(DBG_COLOR_GREEN,"ERROR: Invalid auth_methods value!");
                }
            }
            if (rep.FindMember(ndEapolVersion, nValue))
            {
                stIeee8021xParam.eapol_version = nValue;
            }
            const hl::json::Value &objAuthInfo = rep.FindMember(authentication, bFind);
            if (bFind && objAuthInfo.IsObject())
            {
                const hl::json::Value &objAuthClientPwdServerCertInfo = rep.FindMember(client_passwd_auth_server_certificate, bFind, &objAuthInfo);
                if (bFind && objAuthClientPwdServerCertInfo.IsObject())
                {
                    if (rep.FindMember(ndInstallButton, nValue, &objAuthClientPwdServerCertInfo))
                    {
                        std::string ca_cert_info;
                        if (rep.FindMember(ca_cert, ca_cert_info, &objAuthClientPwdServerCertInfo))
                        {
                            std::vector<unsigned char> zip_ca_info(MainThread::Instance()->align_up<unsigned int>(ca_cert_info.size(), 64), 0);
                            unsigned long int u64CaSize = zip_ca_info.size();
                            {
                                stIeee8021xParam.ca_cert.https_custom_size[0] = ca_cert_info.size();
                                stIeee8021xParam.ca_cert.https_custom_size[1] = u64CaSize;
                                rs_memset_s(&stIeee8021xParam.ca_cert.https_custom_certificate[0], sizeof(stIeee8021xParam.ca_cert.https_custom_certificate), 0, sizeof(stIeee8021xParam.ca_cert.https_custom_certificate));
                                rs_memcpy_s(&stIeee8021xParam.ca_cert.https_custom_certificate[0], sizeof(stIeee8021xParam.ca_cert.https_custom_certificate), ca_cert_info.data(), stIeee8021xParam.ca_cert.https_custom_size[1]);
                            }
                        }
                    }
                    else if (rep.FindMember(ndDeleteButton, nValue, &objAuthClientPwdServerCertInfo))
                    {
                        rs_memset_s(&stIeee8021xParam.ca_cert, sizeof(stIeee8021xParam.ca_cert), 0, sizeof(stIeee8021xParam.ca_cert));
                    }
                }
                const hl::json::Value &objAuthClientCertServerCertInfo = rep.FindMember(client_certificate_server_certificate, bFind, &objAuthInfo);
                if (bFind && objAuthClientCertServerCertInfo.IsObject())
                {
                    if (rep.FindMember(ndInstallButton, nValue, &objAuthClientCertServerCertInfo))
                    {
                        std::string ca_cert_info, client_cert_info, private_key_info, private_key_password;
                        if (rep.FindMember(ca_cert, ca_cert_info, &objAuthClientCertServerCertInfo) &&
                            rep.FindMember(client_cert, client_cert_info, &objAuthClientCertServerCertInfo) &&
                            rep.FindMember(private_key, private_key_info, &objAuthClientCertServerCertInfo))
                        {
                            std::vector<unsigned char> zip_ca_info(MainThread::Instance()->align_up<unsigned int>(ca_cert_info.size(), 64), 0);
                            unsigned long int u64CaSize = zip_ca_info.size();
                            {
                                stIeee8021xParam.ca_cert.https_custom_size[0] = ca_cert_info.size();
                                stIeee8021xParam.ca_cert.https_custom_size[1] = u64CaSize;
                                rs_memset_s(stIeee8021xParam.ca_cert.https_custom_certificate, sizeof(stIeee8021xParam.ca_cert.https_custom_certificate), 0, sizeof(stIeee8021xParam.ca_cert.https_custom_certificate));
                                rs_memcpy_s(stIeee8021xParam.ca_cert.https_custom_certificate, stIeee8021xParam.ca_cert.https_custom_size[1] +1, ca_cert_info.data(), stIeee8021xParam.ca_cert.https_custom_size[1]);
                            }

                            zip_ca_info.resize(MainThread::Instance()->align_up<unsigned int>(client_cert_info.size(), 64), 0);
                            u64CaSize = zip_ca_info.size();
                            {
                                stIeee8021xParam.client_cert.https_custom_size[0] = client_cert_info.size();
                                stIeee8021xParam.client_cert.https_custom_size[1] = u64CaSize;
                                rs_memset_s(&stIeee8021xParam.client_cert.https_custom_certificate[0], sizeof(stIeee8021xParam.client_cert.https_custom_certificate), 0, sizeof(stIeee8021xParam.client_cert.https_custom_certificate));
                                rs_memcpy_s(&stIeee8021xParam.client_cert.https_custom_certificate[0], sizeof(stIeee8021xParam.client_cert.https_custom_certificate), client_cert_info.data(), stIeee8021xParam.client_cert.https_custom_size[1]);
                            }

                            zip_ca_info.resize(MainThread::Instance()->align_up<unsigned int>(private_key_info.size(), 64), 0);
                            u64CaSize = zip_ca_info.size();
                            {
                                stIeee8021xParam.private_key.https_custom_size[0] = private_key_info.size();
                                stIeee8021xParam.private_key.https_custom_size[1] = u64CaSize;
                                rs_memset_s(&stIeee8021xParam.private_key.https_custom_certificate[0], sizeof(stIeee8021xParam.private_key.https_custom_certificate), 0, sizeof(stIeee8021xParam.private_key.https_custom_certificate));
                                rs_memcpy_s(&stIeee8021xParam.private_key.https_custom_certificate[0], sizeof(stIeee8021xParam.private_key.https_custom_certificate), private_key_info.data(), stIeee8021xParam.private_key.https_custom_size[1]);
                            }
                        }
                        const hl::json::Value &objPrvKeyPwdInfo = rep.FindMember(ndencPrivKeyPwd, bFind, &objAuthClientCertServerCertInfo);
                        if (bFind && objPrvKeyPwdInfo.IsObject())
                        {
                            std::string peer_key;

                            if (rep.FindMember(ndcipher, Transfer, &objPrvKeyPwdInfo) && rep.FindMember(ndseq, nValue, &objPrvKeyPwdInfo) &&
                                rep.FindMember(ndPeerKey, peer_key, &objPrvKeyPwdInfo))
                            {
                                std::string out;

                                if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out) && out.size())
                                {
                                    rs_memset_s(stIeee8021xParam.private_key_password, sizeof(stIeee8021xParam.private_key_password), 0, sizeof(stIeee8021xParam.private_key_password));
                                    rs_strcpy_s(stIeee8021xParam.private_key_password, sizeof(stIeee8021xParam.private_key_password), out.c_str());
                                }
                                else
                                {
                                    Transfer = "< " + (ndencPrivKeyPwd.ObjName() + " is invalid! >,");
                                    rep.AddInValidMember(Transfer);
                                }
                            }
                        }
                        else
                        {
                            if(stIeee8021xParam.auth_methods != 5)
                                rs_memset_s(stIeee8021xParam.private_key_password, sizeof(stIeee8021xParam.private_key_password), 0, sizeof(stIeee8021xParam.private_key_password));
                        }
                    }
                    else if (rep.FindMember(ndDeleteButton, nValue, &objAuthClientCertServerCertInfo))
                    {
                        rs_memset_s(&stIeee8021xParam.ca_cert, sizeof(stIeee8021xParam.ca_cert), 0, sizeof(stIeee8021xParam.ca_cert));
                        rs_memset_s(&stIeee8021xParam.client_cert, sizeof(stIeee8021xParam.client_cert), 0, sizeof(stIeee8021xParam.client_cert));
                        rs_memset_s(&stIeee8021xParam.private_key, sizeof(stIeee8021xParam.private_key), 0, sizeof(stIeee8021xParam.private_key));
                        rs_memset_s(&stIeee8021xParam.private_key_password[0], sizeof(stIeee8021xParam.private_key_password), 0, sizeof(stIeee8021xParam.private_key_password));
                    }
                }
            }
            if (rep.HasInValidMember())
            {
                return rep.SetRespond(0, "The request data error!");
            }

            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_IEEE8021X, stIeee8021xParam, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_IEEE8021X, &stIeee8021xParamBp, &stIeee8021xParam);
        }

        return rep.SetRespond(1);
    }

    void action_rangeIEEE8021xConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_IEEE8021x);
    }

    void action_getIEEE8021xConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_IEEE8021x);
    }

    void action_setIEEE8021xConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_IEEE8021x);
    }
#endif

#ifdef _SUPPORT_NETWORK_GB28181_
#define cfg_get_channel_num 1
    void action_gb28181Config(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));
        if (!rep.IsValid(user_name))
            return;

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            rep.SetRespond(0, "No permission!", "no_permission");
            return;
        }

        string Transfer;
        int nValue = 0;
        ApiRangeNode<int> server_port("server_port", 1, 65535);
        ApiFixedNode<int, 5> local_port("local_port", list_of(5060)(5061)(5062)(5063)(5064), true, 0);
        ApiFixedNode<int, 5> stream_port("stream_port", list_of(55550)(55551)(55552)(55553)(55554), true, 0);
        ApiRangeNode<int> heartbeatTime("heart_beat_time", 5, 255);
        ApiRangeNode<int> expires("expires", 30, 100000);
        ApiNode<bool> enableflag("enable_flag");
        ApiRangeNode<int> maxtimeouts("max_timeouts", 3, 255);
        ApiFixedNode<string, 2> streamtype("stream_type", list_of("Mainstream")("Substream"), list_of(0)(1));
        ApiRangeNode<string> server_ip("server_ip", 0, 32);
        ApiRangeNode<string> server_id("server_id", 0, 20);
        ApiRangeNode<string> device_id("device_id", 0, 20);
        ApiRangeNode<string> pwd("password", 0, 31);
        ApiNode<bool> ndPasswordEmpty("password_empty");
        ApiRangeNode<string> dev_name("device_name", 0, 31);
        ApiRangeNode<string> server_domain("server_domain", 0, 11);
        ApiArrayNode ndChannelIDlist("channel_nvr_id", 0, 1);
        ApiObjectNode ndListItem("");
        ApiRangeNode<string> ndChnID("channel_id", 0, 20);
        ApiObjectNode ndencPwd("enc_password");
        ApiRangeNode<string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);
        ApiFixedNode<string, 6> link_status("link_status", list_of("Not_Connect")("Register_success")("Network_error")("Password_deviceId_error")("GB28181_close")("GB28181_open"), false, 0);

        bool bFind = false;

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(server_port);
            rep.AddMemberRange(local_port);
            rep.AddMemberRange(stream_port);
            rep.AddMemberRange(heartbeatTime);
            rep.AddMemberRange(expires);
            rep.AddMemberRange(enableflag);
            rep.AddMemberRange(maxtimeouts);
            rep.AddMemberRange(streamtype);
            hl::json::Value &retServerIp = rep.AddMemberRange(server_ip, NULL, "Each range {min_len,max_len} corresponds to one enableflag state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(server_ip, 0, 32, &retServerIp);
            rep.AddMemberValueRange(server_ip, 1, 32, &retServerIp);
            hl::json::Value &retServerId = rep.AddMemberRange(server_id, NULL, "Each range {min_len,max_len} corresponds to one enableflag state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(server_id, 0, 20, &retServerId);
            rep.AddMemberValueRange(server_id, 1, 20, &retServerId);
            hl::json::Value &retDeviceId = rep.AddMemberRange(device_id, NULL, "Each range {min_len,max_len} corresponds to one enableflag state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(device_id, 0, 20, &retDeviceId);
            rep.AddMemberValueRange(device_id, 1, 20, &retDeviceId);
            hl::json::Value &retPassword = rep.AddMemberRange(pwd, NULL, "Each range {min_len,max_len} corresponds to one enableflag state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(pwd, 0, 31, &retPassword);
            rep.AddMemberValueRange(pwd, 1, 31, &retPassword);
            rep.AddMemberRange(ndPasswordEmpty);

            hl::json::Value &retDevName = rep.AddMemberRange(dev_name, NULL, "Each range {min_len,max_len} corresponds to one enableflag state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(dev_name, 0, 31, &retDevName);
            rep.AddMemberValueRange(dev_name, 1, 31, &retDevName);

            hl::json::Value &retServerDomain = rep.AddMemberRange(server_domain, NULL, "Each range {min_len,max_len} corresponds to one enableflag state [false,true].", "", AutoReply::MODE_RW, false);
            rep.AddMemberValueRange(server_domain, 0, 11, &retServerDomain);
            rep.AddMemberValueRange(server_domain, 1, 11, &retServerDomain);

            rep.AddMemberRange(link_status);
            hl::json::Value &chnIDValue = rep.AddMemberRange(ndChannelIDlist, ndListItem);
            if (chnIDValue != rep.GetData())
            {
                rep.AddMemberRange(ndChnID, &chnIDValue);
            }
        }
        else if (type == ACTION_GET)
        {
            IpcSysJsonPara::GB28181JsonParam_t stGB28181JsonParam;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_GB28181, stGB28181JsonParam);
            rep.AddMember(server_port, stGB28181JsonParam.server_port);
            rep.AddMember(local_port, stGB28181JsonParam.local_port);
            rep.AddMember(stream_port, stGB28181JsonParam.stream_port);
            rep.AddMember(heartbeatTime, stGB28181JsonParam.heartbeatTime);
            rep.AddMember(expires, stGB28181JsonParam.expires);
            rep.AddMember(enableflag, stGB28181JsonParam.enableflag);
            rep.AddMember(maxtimeouts, stGB28181JsonParam.maxtimeouts);
            rep.AddMember(streamtype, stGB28181JsonParam.streamtype);
            if (stGB28181JsonParam.enableflag == 0)
            {
                rep.AddMember(link_status, 4);
            }
            else
            {
                switch (MainThread::Instance()->get_gb28181_state())
                {
                case 0:
                    rep.AddMember(link_status, 0);
                    break;
                case 1:
                    rep.AddMember(link_status, 1);
                    break;
                case 2:
                    rep.AddMember(link_status, 2);
                    break;
                case 3:
                    rep.AddMember(link_status, 3);
                    break;
                case 4:
                    rep.AddMember(link_status, 4);
                    break;
                case 5:
                    rep.AddMember(link_status, 5);
                    break;
                default:
                    rep.AddMember(link_status, 0);
                }
            }

            Transfer = stGB28181JsonParam.server_ip;
            rep.AddMember(server_ip, Transfer);
            Transfer = stGB28181JsonParam.server_id;
            rep.AddMember(server_id, Transfer);
            Transfer = stGB28181JsonParam.device_id;
            rep.AddMember(device_id, Transfer);
            Transfer = "";
            rep.AddMember(pwd, Transfer);
            rep.AddMember(ndPasswordEmpty, strlen(stGB28181JsonParam.pwd) ? false : true);
            Transfer = stGB28181JsonParam.dev_name;
            rep.AddMember(dev_name, Transfer);
            Transfer = stGB28181JsonParam.server_domain;
            rep.AddMember(server_domain, Transfer);
            hl::json::Value ChnIdArray(hl::json::kArrayType);
            for (int i = 0; i < cfg_get_channel_num; i++)
            {
                hl::json::Value chnIDValue(hl::json::kObjectType);
                Transfer = stGB28181JsonParam.channel_nvr_id[i];
                rep.AddMember(ndChnID, Transfer, &chnIDValue);
                rep.AddMember(ndListItem, chnIDValue, &ChnIdArray);
            }
            rep.AddMember(ndChannelIDlist, ChnIdArray);
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::GB28181JsonParam_t stGB28181JsonParam;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_GB28181, stGB28181JsonParam);
            httpoptlog::WebEventOptLog optlog(NET_CLT_NETSET, atoi(user_name.c_str()), remoteip, "GB/T28181");
            if (rep.FindMember(enableflag, nValue))
                stGB28181JsonParam.enableflag = (RS_S16)nValue;
            if (rep.FindMember(server_port, nValue))
                stGB28181JsonParam.server_port = nValue;
            if (rep.FindMember(local_port, nValue))
                stGB28181JsonParam.local_port = nValue;
            if (rep.FindMember(stream_port, nValue))
                stGB28181JsonParam.stream_port = nValue;
            if (rep.FindMember(heartbeatTime, nValue))
                stGB28181JsonParam.heartbeatTime = nValue;
            if (rep.FindMember(expires, nValue))
                stGB28181JsonParam.expires = nValue;
            if (rep.FindMember(maxtimeouts, nValue))
                stGB28181JsonParam.maxtimeouts = nValue;
            if (rep.FindMember(streamtype, nValue))
                stGB28181JsonParam.streamtype = nValue;

            if (rep.FindMember(server_ip, Transfer))
            {
                rs_strcpy_s(stGB28181JsonParam.server_ip, sizeof(stGB28181JsonParam.server_ip), Transfer.c_str());
            }

            if (rep.FindMember(server_id, Transfer))
            {
                rs_strcpy_s(stGB28181JsonParam.server_id, sizeof(stGB28181JsonParam.server_id), Transfer.c_str());
            }

            if (rep.FindMember(device_id, Transfer))
            {
                rs_strcpy_s(stGB28181JsonParam.device_id, sizeof(stGB28181JsonParam.device_id), Transfer.c_str());
            }

            const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind);

            if (bFind && objInfo.IsObject())
            {
                string peer_key;
                if (rep.FindMember(ndcipher, Transfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo) && rep.FindMember(ndPeerKey, peer_key, &objInfo))
                {
                    string out;
                    if (RSKeyAgreenment::instance()->translate(peer_key, nValue, Transfer, out) && out.size())
                    {
                        if (out.length() > 0 && out.length() < 32)
                        {
                            rs_strcpy_s(stGB28181JsonParam.pwd, sizeof(stGB28181JsonParam.pwd), out.c_str());
                        }
                        else
                        {
                            return rep.SetRespond(0, "The password out of range !");
                        }
                    }
                    else
                    {
                        Transfer = "< " + (ndencPwd.ObjName() + " is invalid! >,");
                        rep.AddInValidMember(Transfer);
                    }
                }
            }

            if (rep.FindMember(dev_name, Transfer))
            {
                rs_strcpy_s(stGB28181JsonParam.dev_name, sizeof(stGB28181JsonParam.dev_name), Transfer.c_str());
            }

            if (rep.FindMember(server_domain, Transfer))
            {
                rs_strcpy_s(stGB28181JsonParam.server_domain, sizeof(stGB28181JsonParam.server_domain), Transfer.c_str());
            }

            const hl::json::Value &ChnIdArray = rep.FindMember(ndChannelIDlist, bFind);
            if (bFind && ChnIdArray.IsArray())
            {
                int cnt = ChnIdArray.Size();
                if (cnt > cfg_get_channel_num)
                    return rep.SetRespond(0, "Lists over limit!", "param_error");

                for (int i = 0; i < cfg_get_channel_num; i++)
                {
                    if (i < cnt)
                    {
                        const hl::json::Value &chnIDValue = ChnIdArray[i];

                        if (rep.FindMember(ndChnID, Transfer, &chnIDValue))
                        {
                            rs_strcpy_s(stGB28181JsonParam.channel_nvr_id[i], sizeof(stGB28181JsonParam.channel_nvr_id[i]), Transfer.c_str());
                            rs_strcpy_s(stGB28181JsonParam.alarm_id[i], sizeof(stGB28181JsonParam.alarm_id[i]), "34020000001340000001");
                        }
                    }
                }
            }
            if (rep.HasInValidMember())
                return rep.SetRespond(0, "The request data error!");
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_GB28181, stGB28181JsonParam, true);
            MainThread::Instance()->start_gb28181_north();
        }
    }
    void action_rangeGb28181Config(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_Gb28181);
    }
    void action_getGb28181Config(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_Gb28181);
    }
    void action_setGb28181Config(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_Gb28181);
    }
#endif
}
