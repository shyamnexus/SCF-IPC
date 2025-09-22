#pragma once
#include <app_interface/app_interface.h>
#include <multicast/proto/multicast.pb.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <iostream>
#include <map>
#include <sl/std/functional>
#include <sl/std/memory>
#include <string>
#include <vector>
#include <sl/crypto/exchange.h>
#include <sl/crypto/aes_gcm.h>
#include <multicast/impl/context.h>
#include <multicast/server.h>
#include "mainthread.h"
#include "httpapi_common.h"
#include "rsapplyparams.h"
#include "json_param.h"
#include <sl/crypto/base64.h>
#include <sl/crypto/ed25519_signature.h>
#include "product_category_manage.h"

#define SHA256_OUT_LEN 32

namespace multicast_server
{

    namespace __detail
    {

        typedef std::function<bool(const std::string &)> verify_fun;
		
		void multicast_reboot()
        {
            Cmder::system("reboot -f");

            while(1)
            {
                ho::thread::sleep(1000);
            }
        }

        inline void multicast_getinfo(multicast::DecReply &dec_reply)
        {
            auto reply_s_d = dec_reply.mutable_search();
            auto dev_info = reply_s_d->mutable_dev_info();
            const IpcSysJsonPara::KeyParam_t *pKeyparam = NULL;
            GetStructPtrM(pKeyparam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
            ReadOnlyparam_t stReadOnlyparam {};
            pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
            const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();
            const IpcSysJsonPara::NetGeneralParam_t *pNetGeneralparam = NULL;
            GetStructPtrM(pNetGeneralparam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);

#if defined(_SUPPORT_NETWORK_WIFI_) || defined(_SUPPORT_NETWORK_WIFI_56X_)
            const IpcSysJsonPara::NewWifiParam_t *pNewWifiparam = NULL;
            GetStructPtrM(pNewWifiparam, IpcSysJsonPara::NewWifiParam_t, IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
#endif
#ifdef _SUPPORT_NETWORK_P2PPUSH_
            const IpcSysJsonPara::P2PParam_t *pstP2pParam = NULL;
            GetStructPtrM(pstP2pParam, IpcSysJsonPara::P2PParam_t, IpcSysJsonPara::TYPE_NETWORK_P2P);
#endif

            IpcSysJsonPara::Ipv6setting_t pIpv6param = {0};
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPV6, pIpv6param);

            std::string transfer;
            char devtypestr[32] = {0};
            rs_strncpy_s(devtypestr, sizeof(devtypestr), pKeyparam->DeviceType, sizeof(pKeyparam->DeviceType) - 1);
            transfer = devtypestr;
            dev_info->set_dev_type(transfer);
            transfer = pIpcJParmManage().getFuncSwitch()->AppVersion;
            dev_info->set_software_version(transfer);
            transfer = " ";
            
            dev_info->set_manufacture(transfer); 

            char devnamestr[32] = {0};
            rs_strncpy_s(devnamestr, sizeof(devnamestr), pKeyparam->DeviceName, sizeof(pKeyparam->DeviceName) - 1);
            transfer = devnamestr;
            dev_info->set_dev_name(transfer);

#ifdef _SUPPORT_NETWORK_P2PPUSH_
            transfer.clear();
            char p2pidstr[32] = {0};
            if (P2P_RST_TUTK == MainThread::Instance()->GetP2pType())
            {
                rs_strncpy_s(p2pidstr, sizeof(p2pidstr), pstP2pParam->Uid + 3, sizeof(pstP2pParam->Uid) - 3);
            }
            else
            {
                rs_strncpy_s(p2pidstr, sizeof(p2pidstr), pstP2pParam->Uid, sizeof(pstP2pParam->Uid) - 1);
            }
            transfer = IsInvalidchar(p2pidstr, sizeof(p2pidstr)) ? "" : p2pidstr;

#ifdef _SUPPORT_RSP2P_
            char iotidstr[32] = {0};
            rs_strncpy_s(iotidstr, sizeof(iotidstr), (char *)stReadOnlyparam.rsIotId, sizeof(stReadOnlyparam.rsIotId) - 1);
            if (!(IsInvalidchar(iotidstr, sizeof(iotidstr)) || strlen(iotidstr) < 10))
            {
                transfer = iotidstr;
            }
#endif
            dev_info->set_p2pid(transfer);
#endif
            dev_info->set_channel_num(GetMaxChnNum());
            dev_info->set_analog_num(0);
            dev_info->set_dev_category(multicast::DevCategory::IPC);
            dev_info->set_is_activated(!UserManage::isUserFirstLogin(0));

#ifdef _SUPPORT_RS_CLOUD_
            if(ProductCategoryManage::Instance()->IsSupportCloud())
            {
                transfer = IsInvalidchar(stReadOnlyparam.CloudId, sizeof(stReadOnlyparam.CloudId)) ? "" : stReadOnlyparam.CloudId;
                dev_info->set_cloud_id(transfer);
                const IpcSysJsonPara::ConsumerInfoParam_t* pstConsumerInfo = NULL;
                GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);
                dev_info->set_cloud_switch(pstConsumerInfo->cloud_switch);
                dev_info->set_is_added(strlen(pstConsumerInfo->user_email) ? true : false);
                transfer = cpstFuncSwitch->product_code;
                dev_info->set_product_code(transfer);
            }
#endif

            std::string sMacAddr;
#if defined(_SUPPORT_NETWORK_WIFI_56X_)
		if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
		{
        	sMacAddr = GetDevMacAddr(NULL, "wlan0");
		}
		else
		{
			sMacAddr = GetDevMacAddr(NULL, "eth0");
		}
#else         
#ifdef _SUPPORT_NETWORK_WIFI_
            sMacAddr = GetDevMacAddr(NULL, "wlan0");
            if (sMacAddr.empty())
#endif
            {
                sMacAddr = GetDevMacAddr(NULL, "eth0");
            }
#endif

            if (sMacAddr.empty())
            {
                char s8MacAddr[32]{};
                rs_sprintf_s(s8MacAddr, sizeof(s8MacAddr), "%02X-%02X-%02X-%02X-%02X-%02X",
                             pKeyparam->MacAddr[0], pKeyparam->MacAddr[1], pKeyparam->MacAddr[2],
                             pKeyparam->MacAddr[3], pKeyparam->MacAddr[4], pKeyparam->MacAddr[5]);
                sMacAddr = s8MacAddr;
            }
            dev_info->set_mac(sMacAddr.c_str(), sMacAddr.size());
            std::string sIpAddr;
#if defined(_SUPPORT_NETWORK_WIFI_56X_)
			if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
			{
            	sIpAddr = GetDevIpAddr(NULL, "wlan0");
			}
			else
			{
				sIpAddr = GetDevIpAddr(NULL, "eth0");
			}
#else
            sIpAddr = GetDevIpAddr(NULL, "eth0");
#ifdef _SUPPORT_NETWORK_WIFI_
            if (sIpAddr.empty())
            {
                sIpAddr = GetDevIpAddr(NULL, "wlan0");
            }
#endif
#endif
            dev_info->set_wired_ip(sIpAddr);

            RS_U8 DNS[2][40]{};
            if (CHK_BIT(&pNetGeneralparam->NetworkMode, DHCP))
            {
                MainThread::Instance()->GetIpv4DnsAddr(DNS[0],sizeof(DNS[0]),DNS[1],sizeof(DNS[0]));
            }

            if (!strlen((char *)DNS[0]))
            {
                IPToString(transfer, pNetGeneralparam->Dns1);
                dev_info->set_wired_dns1(transfer);
                IPToString(transfer, pNetGeneralparam->Dns2);
                dev_info->set_wired_dns2(transfer);
            }
            else
            {
                IPToString(transfer, DNS[0]);
                dev_info->set_wired_dns1(transfer);
                if (IPToString(transfer, DNS[1]))
                {
                    if (DNS[1][0] == 0 &&
                        DNS[1][1] == 0 &&
                        DNS[1][2] == 0 &&
                        DNS[1][3] == 0)
                        transfer.clear();
                    dev_info->set_wired_dns2(transfer);
                }
            }
            std::string sNetMask;
#if defined(_SUPPORT_NETWORK_WIFI_56X_)
			if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
			{
            	sNetMask = GetDevNetMask(NULL, "wlan0");
			}
			else
			{
				sNetMask = GetDevNetMask(NULL, "eth0");
			}
#else
            sNetMask = GetDevNetMask(NULL, "eth0");
#ifdef _SUPPORT_NETWORK_WIFI_
            if (sNetMask.empty())
            {
                sNetMask = GetDevNetMask(NULL, "wlan0");
            }
#endif
#endif
            dev_info->set_wired_mask(sNetMask);

            std::string sGateWay;
#if defined(_SUPPORT_NETWORK_WIFI_56X_)
			if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
			{
            	sGateWay = GetDevGateWay(NULL, "wlan0");
			}
			else
			{
				sGateWay = GetDevGateWay(NULL, "eth0");
			}
#else
            sGateWay = GetDevGateWay(NULL, "eth0");
#ifdef _SUPPORT_NETWORK_WIFI_
            if (sGateWay.empty())
            {
                sGateWay = GetDevGateWay(NULL, "wlan0");
            }
#endif
#endif
            dev_info->set_wired_gw(sGateWay);

            dev_info->set_web_port(pNetGeneralparam->u16httpsPortEx);
            const IpcSysJsonPara::HttpsParam_t* pstHttpsParam = NULL;
            GetStructPtrM(pstHttpsParam, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);

            dev_info->set_https_port(pNetGeneralparam->u16httpsPortEx);
            // dev_info->set_media_port(pNetGeneralparam->ClientPort);
            dev_info->set_is_wired_connect(true);
            dev_info->set_is_dhcp(CHK_BIT(&pNetGeneralparam->NetworkMode, DHCP));

#if defined(_SUPPORT_NETWORK_WIFI_) || defined(_SUPPORT_NETWORK_WIFI_56X_)
            if (CHK_BIT(&pNetGeneralparam->NetworkMode, WIFI))
            {
                sIpAddr = GetDevIpAddr(NULL, "wlan0");
                dev_info->set_wireless_ip(sIpAddr);
                dev_info->set_is_wifi_connected(true);
            }
            else
            {
                dev_info->set_wireless_ip(sIpAddr);
                dev_info->set_is_wifi_connected(false);
            }
            dev_info->set_is_enable_wifi(pNewWifiparam->wifiSwitch);
#endif
            if (pIpcJParmManage().getFuncSwitch()->IPV6Enable)
            {
                char s8Ipv6Addr[128] {};
                rs_sprintf_s(s8Ipv6Addr, sizeof(s8Ipv6Addr), "%s/%d", pIpv6param.Local_ipv6_addr, pIpv6param.prefixlen);
                dev_info->set_ip6_link_local(s8Ipv6Addr, strlen(s8Ipv6Addr));
            }

            /*   
 
                  ，  mutable_*/
            auto dev_limit = reply_s_d->mutable_dev_limit();
            dev_limit->set_wired_ip(true);
            dev_limit->set_wired_gw(true);
            dev_limit->set_wired_mask(true);
            dev_limit->set_is_dhcp(true);

            auto rule = dev_limit->mutable_password();
#if defined(NEW_PASSWORD_RULE)
            rule->set_min_length(PASSWORD_MIN_LENGTH);
#else
            rule->set_min_length(SYS_MIN_PASSWORD_LENGTH);
#endif

            rule->set_max_length(SYS_MAX_PASSWORD_LENGTH);
            rule->set_least_combine_number(1);
            
            auto web_port = dev_limit->mutable_web_port();
            web_port->set_fixed_value(false);
            web_port->add_values(1);
            web_port->add_values(65535);

            auto media_port = dev_limit->mutable_media_port();
            media_port->set_fixed_value(false);
            media_port->add_values(1);
            media_port->add_values(65535);

            
            rule->add_character_lists(multicast::DeviceInfoLimit_CharacterType_ALPHA);
            rule->add_character_lists(multicast::DeviceInfoLimit_CharacterType_DIGIT);
            rule->add_character_lists(multicast::DeviceInfoLimit_CharacterType_SPECIAL);
            rule->set_special_character_set("`~!@#$%^&*()-_=+\\|[{}];:'\",<.>/?");

            reply_s_d->add_ids(multicast::DeviceInfo::kDevTypeFieldNumber);
            reply_s_d->add_ids(multicast::DeviceInfo::kSoftwareVersionFieldNumber);
            reply_s_d->add_ids(multicast::DeviceInfo::kDevNameFieldNumber);
            reply_s_d->add_ids(multicast::DeviceInfo::kMacFieldNumber);
            reply_s_d->add_ids(multicast::DeviceInfo::kPhynameFieldNumber);
            reply_s_d->add_ids(multicast::DeviceInfo::kManufactureFieldNumber);
#ifdef _SUPPORT_RSPUSH_
            reply_s_d->add_ids(multicast::DeviceInfo::kP2PidFieldNumber);
#endif
            reply_s_d->add_ids(multicast::DeviceInfo::kChannelNumFieldNumber);
            reply_s_d->add_ids(multicast::DeviceInfo::kAnalogNumFieldNumber);
            reply_s_d->add_ids(multicast::DeviceInfo::kDevCategoryFieldNumber);
            reply_s_d->add_ids(multicast::DeviceInfo::kIsActivatedFieldNumber);
            reply_s_d->add_ids(multicast::DeviceInfo::kWiredIpFieldNumber);
            reply_s_d->add_ids(multicast::DeviceInfo::kWiredMaskFieldNumber);
            reply_s_d->add_ids(multicast::DeviceInfo::kWiredGwFieldNumber);
            reply_s_d->add_ids(multicast::DeviceInfo::kWiredDns1FieldNumber);
            reply_s_d->add_ids(multicast::DeviceInfo::kWiredDns2FieldNumber);
            reply_s_d->add_ids(multicast::DeviceInfo::kMediaPortFieldNumber);
            reply_s_d->add_ids(multicast::DeviceInfo::kIsDhcpFieldNumber);
            reply_s_d->add_ids(multicast::DeviceInfo::kIsWiredConnectFieldNumber);
            reply_s_d->add_ids(multicast::DeviceInfo::kIp6LinkLocalFieldNumber);
            reply_s_d->add_ids(multicast::DeviceInfo::kWebPortFieldNumber);
        }

        inline multicast::DecReply_UpdateInfo_ErrorCode multicast_setinfo(const multicast::DecRequest_UpdateInfo &update, verify_fun verify)
        {
            if (0 != MainThread::Instance()->m_IPChangeFlag)
            {
                return multicast::DecReply_UpdateInfo_ErrorCode_UPDATE_FAILED;
            }

            const multicast::DeviceInfo &info = update.dst_dev_info();
            const IpcSysJsonPara::UserParam_t *pstUserParam = NULL;
            GetStructPtrM(pstUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);

            if (strcmp(update.username().c_str(), pstUserParam->UserName) || !verify(std::string(pstUserParam->Password)))
            {
                CDEBUG(DBG_COLOR_RED, "username or pwd error !!!\n");
                return multicast::DecReply_UpdateInfo_ErrorCode_AUTH_FAILED;
            }

            IpcSysJsonPara::NetGeneralParam_t pNetworkparam, pNetworkparamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, pNetworkparam);
            rs_memcpy_s(&pNetworkparamBp, sizeof(pNetworkparam), &pNetworkparam, sizeof(pNetworkparam));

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

            for (int i = 0; i < update.ids_size(); i++)
            {
                unsigned int tids = 0;

                tids = update.ids(i);
                switch (tids)
                {
                case multicast::DeviceInfo::kWiredIpFieldNumber: // ip
                {
                    stringToIP(info.wired_ip(), pNetworkparam.IPAddr);
                }
                break;
                case multicast::DeviceInfo::kWiredMaskFieldNumber: // mask
                {
                    stringToIP(info.wired_mask(), pNetworkparam.Netmask);
                }
                break;
                case multicast::DeviceInfo::kWiredGwFieldNumber: // gw
                {
                    stringToIP(info.wired_gw(), pNetworkparam.Gateway);
                }
                break;
                case multicast::DeviceInfo::kIsDhcpFieldNumber: // static|dhcp
                {
                    if (info.is_dhcp())
                    {
                        SET_BIT(&pNetworkparam.NetworkMode, DHCP);
                        CLR_BIT(&pNetworkparam.NetworkMode, STATIC);
                    }
                    else
                    {
                        SET_BIT(&pNetworkparam.NetworkMode, STATIC);
                        CLR_BIT(&pNetworkparam.NetworkMode, DHCP);
                    }
                }
                break;
                case multicast::DeviceInfo::kWebPortFieldNumber: // web port
                {
                    pNetworkparam.WebPort = info.web_port();
                }
                break;
                // case multicast::DeviceInfo::kMediaPortFieldNumber: // media port
                // {
                //     pNetworkparam.ClientPort = info.media_port();
                // }
                break;
                default:
                    std::cout << "ids error: " << tids << std::endl;
                    break;
                }
            }

            int itmpRet = -1;
            if (1 == CheckIPadress(pNetworkparam.IPAddr, pNetworkparam.Netmask, pNetworkparam.Gateway))
            {

                std::vector<RS_U32> vu32Port;
                GetConflictPort(&pNetworkparam, IpcSysJsonPara::TYPE_NETWORK_GRNERAL, &vu32Port);
                GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, &vu32Port);
                GetConflictPort(pstHttpsParam, IpcSysJsonPara::TYPE_NETWORK_HTTPS, &vu32Port);
                GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_FTP_NEW, &vu32Port);
                GetConflictPort(pstRtspParam, IpcSysJsonPara::TYPE_NETWORK_RTSP, &vu32Port);
                GetConflictPort(pstMulticastParam, IpcSysJsonPara::TYPE_NETWORK_MULTICAST, &vu32Port);
                GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_ONVIF, &vu32Port);
                GetConflictPort(NULL, IpcSysJsonPara::TYPE_NETWORK_SNMP, &vu32Port);

                if (CheckPortConflict(vu32Port))
                {
                    MainThread::Instance()->m_IPChangeFlag = 0;
                    return multicast::DecReply_UpdateInfo_ErrorCode_CHECK_ERROR;
                }
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, pNetworkparam, true);
                itmpRet = 0;
                MainThread::Instance()->DelaySetNetParamter(&pNetworkparamBp, &pNetworkparam);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_GRNERAL, &pNetworkparamBp, &pNetworkparam);
            }

            return itmpRet == 0 ? multicast::DecReply_UpdateInfo_ErrorCode_NO_ERROR : multicast::DecReply_UpdateInfo_ErrorCode_UPDATE_FAILED;
        }

        inline multicast::DecReply_SetPassword_ErrorCode multicast_activate(const multicast::DecRequest_SetPassword &info)
        {
            if (!UserManage::isUserFirstLogin(0))
            {
                CDEBUG(DBG_COLOR_GREEN, "active", "no first login");
                return multicast::DecReply_SetPassword_ErrorCode_ACTIVATED;
            }

            IpcSysJsonPara::UserParam_t userParam[MAX_USER_NUM], userParamBp[MAX_USER_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, userParam);
            IpcSysJsonPara::RtspParam_t stRtsp, stRtspBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, stRtsp);

            rs_memcpy_s(userParamBp, sizeof(userParam), userParam, sizeof(userParam));
            rs_memcpy_s(&stRtspBp, sizeof(IpcSysJsonPara::RtspParam_t), &stRtsp, sizeof(IpcSysJsonPara::RtspParam_t));

            int result = UserManage::validatePassword(0, userParam[0].UserName, info.password().c_str());
            if (UserManage::PVR_OK != result)
                return multicast::DecReply_SetPassword_ErrorCode_RULE_NOT_MET;

            memset(userParam[0].Password, 0, sizeof(userParam[0].Password));
            rs_strncpy_s(userParam[0].Password, sizeof(userParam[0].Password), info.password().c_str(), sizeof(userParam[0].Password) - 1);
            rs_memcpy_s(stRtsp.RtspPassword, sizeof(stRtsp.RtspPassword), info.password().c_str(), sizeof(stRtsp.RtspPassword));
            userParam[0].FirstLoginFlag = 0;

            int itmpRet = -1;
            if (0 != memcmp(userParam, userParamBp, sizeof(IpcSysJsonPara::UserParam_t)))
            {
                userParam[0].stLastModifyPasswd = SysTimeManage::GetSysTime();
                userParam[0].stLastModifyPasswd.year -= 2000;
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, userParam, false);
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, stRtsp, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_USER, &userParamBp, &userParam);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_RTSP, &stRtspBp, &stRtsp);
                itmpRet = 0;
            }

            return itmpRet == 0 ? multicast::DecReply_SetPassword_ErrorCode_NO_ERROR : multicast::DecReply_SetPassword_ErrorCode_CHECK_ERROR;
        }

		multicast::DecReply_AuthOperate_ErrorCode multicast_load_default(const multicast::DecRequest_AuthOperate& info, verify_fun verify)
        {
            const multicast::DecRequest_AssemblyLoadDefault& request_default = info.load_default();

            SGVector<char> device_param(sizeof(IpcSysJsonPara::RsIpcDeviceParam_t), 0x0);
			if(!FlashManage::Instance()->ReadFlash(FlashManage::MainNormalParam_E, (RS_VOID *)device_param.data(), device_param.size()))
			{
				DEBUG("param_type:[%d] read error, default all param ...",FlashManage::MainNormalParam_E);
				return multicast::DecReply_AuthOperate_ErrorCode_AUTH_FAILED;
			}
			
			IpcSysJsonPara::RsIpcDeviceParam_t * pstIpcDeviceParam = (IpcSysJsonPara::RsIpcDeviceParam_t *)device_param.data();

            sl::crypto::ed25519_signature opt;
            std::string base64_decode_key(sl::crypto::base64::decoded_size(pstIpcDeviceParam->pki_after_autotest, strlen((char *)pstIpcDeviceParam->pki_after_autotest)), 0x00);
            bool is_xsignature_ok = (sl::crypto::base64::decode(&pstIpcDeviceParam->pki_after_autotest[0], strlen((char *)pstIpcDeviceParam->pki_after_autotest), const_cast<char *>(base64_decode_key.data()), base64_decode_key.size()) && \
                opt.gen_from_public_key(base64_decode_key) && opt.verify(request_default.signature(), info.nonce())) ? true : false;

            IpcSysJsonPara::UserParam_t stUserParam[MAX_USER_NUM], stUserParamBp[MAX_USER_NUM];
    		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam);
			bool is_verify_ok = (stUserParam[0].FirstLoginFlag || info.auth().empty() || info.username().empty() || \
                strcmp(info.username().c_str(), stUserParam[0].UserName) || !verify(std::string(stUserParam[0].Password))) ? false : true;
            if(is_xsignature_ok || is_verify_ok)
            {
                pIpcJParmManage().DefaultAllParam();
			    std::vector<unsigned int> DefaultScheduleVec;
			    for (int index = IpcSysJsonPara::TYPE_SCHEDULE_IMAGE; index < IpcSysJsonPara::TYPE_SCHEDULE_MAX; index++)
			    {
			        DefaultScheduleVec.clear();
			        pIpcJParmManage().GetDefaultScheduleVec((IpcSysJsonPara::DefaultScheduleType)index, DefaultScheduleVec);
			        
			        for(int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
			        {
			            pIpcJParmManage().DefaultScheduleParameter(DefaultScheduleVec, s32Chn);
			        }
			    }

                rs_memset_s(pstIpcDeviceParam->ssid_after_autotest, sizeof(pstIpcDeviceParam->ssid_after_autotest), 0, sizeof(pstIpcDeviceParam->ssid_after_autotest));
				rs_memset_s(pstIpcDeviceParam->psk_after_autotest, sizeof(pstIpcDeviceParam->psk_after_autotest), 0, sizeof(pstIpcDeviceParam->psk_after_autotest));

				rs_memcpy_s(device_param.data(), device_param.size(), pstIpcDeviceParam, sizeof(IpcSysJsonPara::RsIpcDeviceParam_t));
				if(!FlashManage::Instance()->WriteFlash( FlashManage::MainNormalParam_E , device_param.data(),sizeof(IpcSysJsonPara::RsIpcDeviceParam_t)))
				{
					DEBUG("write flash failed!");
					return multicast::DecReply_AuthOperate_ErrorCode_AUTH_FAILED;
				}
				//sync();
                TimerPool::singleShot(5 * 1000, std::bind(&multicast_reboot));
                CDEBUG(DBG_COLOR_PURPLE, "#AuthOperate# multicast_load_default OK");
                return multicast::DecReply_AuthOperate_ErrorCode_NO_ERROR;
            }

            CDEBUG(DBG_COLOR_RED, "#AuthOperate# username or pwd error ...");
            return multicast::DecReply_AuthOperate_ErrorCode_AUTH_FAILED;
        }
		#if 1
		multicast::DecReply_AuthOperate_ErrorCode multicast_get_ro_data(const multicast::DecRequest_AuthOperate& info, std::string &val, verify_fun verify)
		{
            const multicast::DecRequest_GetRoParam& request_get = info.get_ro_param();

            SGVector<char> device_param(sizeof(IpcSysJsonPara::RsIpcDeviceParam_t), 0x0);
			if(!FlashManage::Instance()->ReadFlash(FlashManage::MainNormalParam_E, (RS_VOID *)device_param.data(), device_param.size()))
			{
				DEBUG("param_type:[%d] read error, default all param ...",FlashManage::MainNormalParam_E);
				return multicast::DecReply_AuthOperate_ErrorCode_AUTH_FAILED;
			}
			
			IpcSysJsonPara::RsIpcDeviceParam_t * pstIpcDeviceParam = (IpcSysJsonPara::RsIpcDeviceParam_t *)device_param.data();
			ReadOnlyparam_t stReadOnlyParam;
			pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam);

            sl::crypto::ed25519_signature opt;
            std::string base64_decode_key(sl::crypto::base64::decoded_size(pstIpcDeviceParam->pki_after_autotest, strlen((char *)pstIpcDeviceParam->pki_after_autotest)), 0x00);
            bool is_xsignature_ok = (sl::crypto::base64::decode(&pstIpcDeviceParam->pki_after_autotest[0], strlen((char *)pstIpcDeviceParam->pki_after_autotest), const_cast<char *>(base64_decode_key.data()), base64_decode_key.size()) && \
                opt.gen_from_public_key(base64_decode_key) && opt.verify(request_get.param_auth(), info.nonce())) ? true : false;

            IpcSysJsonPara::UserParam_t stUserParam[MAX_USER_NUM], stUserParamBp[MAX_USER_NUM];
    		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam);
			bool is_verify_ok = (stUserParam[0].FirstLoginFlag || info.auth().empty() || info.username().empty() || \
                strcmp(info.username().c_str(), stUserParam[0].UserName) || !verify(std::string(stUserParam[0].Password))) ? false : true;
            if(is_xsignature_ok || is_verify_ok)
            {
            	const IpcSysJsonPara::P2PParam_t *pst2pParam = NULL;
           		GetStructPtrM(pst2pParam, IpcSysJsonPara::P2PParam_t, IpcSysJsonPara::TYPE_NETWORK_P2P);
                std::shared_ptr<hl::json::document> spcltmpDom(std::make_shared<hl::json::document>());
                spcltmpDom->SetObject();

                hl::json::Value objRoData(hl::json::kObjectType);
                hl::json::Value arrReqIte(hl::json::kArrayType);
                hl::json::Value objAttVal(hl::json::kObjectType);

                objRoData.AddMember("OrderDeviceID", (stReadOnlyParam.OrderDeviceId[0] == 0xff) ? "" : std::string((char*)stReadOnlyParam.OrderDeviceId), spcltmpDom->GetAllocator());
                objRoData.AddMember("TranscationID", (stReadOnlyParam.TranscationID[0] == 0xff) ? "" : std::string((char*)stReadOnlyParam.TranscationID), spcltmpDom->GetAllocator());
                objRoData.AddMember("DeviceID", (stReadOnlyParam.serialNum[0] == 0xff) ? "" : std::string((char*)stReadOnlyParam.serialNum), spcltmpDom->GetAllocator());
                objRoData.AddMember("device_type", (stReadOnlyParam.DeviceType[0] == 0xff) ? "" : std::string((char*)stReadOnlyParam.DeviceType), spcltmpDom->GetAllocator());
                objRoData.AddMember("device_name", (stReadOnlyParam.DeviceName[0] == 0xff) ? "" : std::string((char*)stReadOnlyParam.DeviceName), spcltmpDom->GetAllocator());
                objRoData.AddMember("mainboard_name", (stReadOnlyParam.MainBoardType[0] == 0xff) ? "" : std::string((char*)stReadOnlyParam.MainBoardType), spcltmpDom->GetAllocator());
                objRoData.AddMember("custom_type", (stReadOnlyParam.CustomType[0] == 0xff) ? "" : std::string((char*)stReadOnlyParam.CustomType), spcltmpDom->GetAllocator());
                
				objRoData.AddMember("ipc_product_type", (stReadOnlyParam.ProductType[0] == 0xff) ? "" : std::string((char*)stReadOnlyParam.ProductType), spcltmpDom->GetAllocator());
                objRoData.AddMember("ipc_product_code", (stReadOnlyParam.ProductCode[0] == 0xff) ? "" : std::string((char*)stReadOnlyParam.ProductCode), spcltmpDom->GetAllocator());

                objRoData.AddMember("p2p_id", (pst2pParam->Uid[0] == 0xff) ? "" : std::string(pst2pParam->Uid), spcltmpDom->GetAllocator());
                arrReqIte.PushBack("p2p_id", spcltmpDom->GetAllocator());
                objRoData.AddMember("uuid", (stReadOnlyParam.UUID[0] == 0xff) ? "" : std::string((char*)stReadOnlyParam.UUID), spcltmpDom->GetAllocator());
                arrReqIte.PushBack("uuid", spcltmpDom->GetAllocator());
                objRoData.AddMember("SN", (stReadOnlyParam.SnNum[0] == 0xff) ? "" : std::string((char*)stReadOnlyParam.SnNum), spcltmpDom->GetAllocator());

                {
                    std::vector<char> board_id(32, 0);
                    //rs_sprintf_s(const_cast<char *>(board_id.data()), board_id.size(), "%013llx", stReadOnlyParam.board_id);
                    objRoData.AddMember("board_id", std::string(board_id.data()), spcltmpDom->GetAllocator());
                }

                {
                    std::vector<char> mac(32, 0);
                    rs_sprintf_s(const_cast<char *>(mac.data()), mac.size(), "%02X:%02X:%02X:%02X:%02X:%02X", \
                        stReadOnlyParam.MacAddr[0], stReadOnlyParam.MacAddr[1], stReadOnlyParam.MacAddr[2], \
                        stReadOnlyParam.MacAddr[3], stReadOnlyParam.MacAddr[4], stReadOnlyParam.MacAddr[5]);
                    objRoData.AddMember("mac", std::string(mac.data()), spcltmpDom->GetAllocator());
                    arrReqIte.PushBack("mac", spcltmpDom->GetAllocator());
                }

                {
                    std::string push_type;
                #ifdef _SUPPORT_NETWORK_P2PPUSH_
                    switch(MainThread::Instance()->GetP2pType())
                    {
                        case P2P_SECUREYE_T2U:		push_type = "RS_push";      break;
                        case P2P_TUTK:				push_type = "tutk_push";    break;
                        case P2P_INVALID:			push_type = "no_config";    break;
                        default:					push_type = "baidu_push";   break;
                    }
                #endif
                #ifdef _SUPPORT_NETWORK_RSP2PAGENT_
                    {

						
	                    hl::json::Value arrIotId(hl::json::kArrayType);
						IpcSysJsonPara::Rsp2pFlashParam_t stRsp2pFlashParam = {0};
	                    IpcSysJsonPara::Rsp2pIotParam_t stRsp2pIotParam = {0};

	                    int enclen = 0, declen = 0;
	                    FlashManage::Instance()->ReadFlash(FlashManage::P2PParam_E, &stRsp2pFlashParam, sizeof(IpcSysJsonPara::Rsp2pFlashParam_t));
	                    enclen = hl::crypto::aes_256_gcm::encrypt_out_len(sizeof(stRsp2pFlashParam.Rsp2pIotParamSet.param));
	                    declen = sizeof(stRsp2pFlashParam.Rsp2pIotParamSet.param);
	                    if (declen == hl::crypto::aes_256_gcm::decrypt(stRsp2pFlashParam.Rsp2pIotParamSet.key, GCM_KEY_LEN,
                                                                   stRsp2pFlashParam.Rsp2pIotParamSet.databuf, enclen,
                                                                   &stRsp2pIotParam.param, declen))
                       {
                            if(stRsp2pIotParam.param.RSIotPrivateKeySize)
                            {
                                arrIotId.PushBack("*", spcltmpDom->GetAllocator());
                            }
                            else
                            {
                                arrIotId.PushBack("", spcltmpDom->GetAllocator());
                            }

                            if(stRsp2pIotParam.param.RSIotCertSize)
                            {
                                arrIotId.PushBack("*", spcltmpDom->GetAllocator());
                            }
                            else
                            {
                                arrIotId.PushBack("", spcltmpDom->GetAllocator());
                            }
                        }
                        

                        objAttVal.AddMember("iot_id", arrIotId, spcltmpDom->GetAllocator());
                    }
                #endif

                    objRoData.AddMember("push_type", push_type, spcltmpDom->GetAllocator());
				}

                {
                    std::string rotation_angle;
                    if(stReadOnlyParam.AngleRotation == 0)
                    {
                        rotation_angle = "0";
                    }
                    else if(stReadOnlyParam.AngleRotation == 2)
                    {
                        rotation_angle = "180";
                    }

                    objRoData.AddMember("rotation_angle", rotation_angle, spcltmpDom->GetAllocator());
                }

                objRoData.AddMember("iot_route_domain_suffix", (stReadOnlyParam.rsRouteDomainSuffix[0] == 0xff) ? "" : std::string((char*)stReadOnlyParam.rsRouteDomainSuffix), spcltmpDom->GetAllocator());
                objRoData.AddMember("iot_id", (stReadOnlyParam.rsIotId[0] == 0xff) ? "" : std::string((char*)stReadOnlyParam.rsIotId), spcltmpDom->GetAllocator());
                objRoData.AddMember("function_code", std::string((char*)stReadOnlyParam.FunctionCode ? "0" : "64"), spcltmpDom->GetAllocator());
                objRoData.AddMember("system_format", std::string(stReadOnlyParam.videoformat ? "NTSC" : "PAL"), spcltmpDom->GetAllocator());

                objRoData.AddMember("UseFuncFlag", "True", spcltmpDom->GetAllocator());
                objRoData.AddMember("AFFunc", "", spcltmpDom->GetAllocator());
                objRoData.AddMember("IRISFunc", "", spcltmpDom->GetAllocator());
                objRoData.AddMember("Box485Func", "", spcltmpDom->GetAllocator());
                objRoData.AddMember("SensorTypeFunc", "", spcltmpDom->GetAllocator());

                {
                    std::vector<std::string> vlLanguage;
                    vlLanguage.push_back("simplified Chinese");
                    vlLanguage.push_back("traditional Chinese");
                    vlLanguage.push_back("Czech");
                    vlLanguage.push_back("Danish");
                    vlLanguage.push_back("English");
                    vlLanguage.push_back("Finnish");
                    vlLanguage.push_back("French");
                    vlLanguage.push_back("German");
                    vlLanguage.push_back("Greek");
                    vlLanguage.push_back("Hebrew");
                    vlLanguage.push_back("Hungarian");
                    vlLanguage.push_back("Italian");
                    vlLanguage.push_back("Japanese");
                    vlLanguage.push_back("Polish");
                    vlLanguage.push_back("Portuguese");
                    vlLanguage.push_back("Russian");
                    vlLanguage.push_back("Spanish");
                    vlLanguage.push_back("Thai");
                    vlLanguage.push_back("Slovenian");
                    vlLanguage.push_back("Romanian");
                    vlLanguage.push_back("Bulgarian");
                    vlLanguage.push_back("Arabic");
                    vlLanguage.push_back("Indian");
                    vlLanguage.push_back("Vietnamese");
                    vlLanguage.push_back("Dutch");
                    vlLanguage.push_back("Turkish");
                    vlLanguage.push_back("Persian");
                    vlLanguage.push_back("Swedish");
                    vlLanguage.push_back("Korean");
                    vlLanguage.push_back("Indonesian");
                    vlLanguage.push_back("Portuguese (Brazil)");
                    vlLanguage.push_back("Flemish");
                    vlLanguage.push_back("Ukraine");
                    vlLanguage.push_back("Slovensky");

                    objRoData.AddMember("language", vlLanguage[pIpcJParmManage().getFuncSwitch()->CurLanguage], spcltmpDom->GetAllocator());
                }

                switch(stReadOnlyParam.FunctionParam.SDCardFunc)
                {
                    case 0:     objRoData.AddMember("SDCardFunc", "Not_Support", spcltmpDom->GetAllocator());   break;
                    case 1:     objRoData.AddMember("SDCardFunc", "Support", spcltmpDom->GetAllocator());       break;
                    default:    objRoData.AddMember("SDCardFunc", "", spcltmpDom->GetAllocator());              break;
                }

                switch(stReadOnlyParam.FunctionParam.ReSetButtonFunc)
                {
                    case 0:     objRoData.AddMember("ReSetButtonFunc", "Not_Support", spcltmpDom->GetAllocator());  break;
                    case 1:     objRoData.AddMember("ReSetButtonFunc", "Support", spcltmpDom->GetAllocator());      break;
                    default:    objRoData.AddMember("ReSetButtonFunc", "", spcltmpDom->GetAllocator());             break;
                }

                switch(stReadOnlyParam.FunctionParam.AudioInFunc)
                {
                    case 0:     objRoData.AddMember("AudioInFunc", "Not_Support", spcltmpDom->GetAllocator());  break;
                    case 1:     objRoData.AddMember("AudioInFunc", "Line_In", spcltmpDom->GetAllocator());      break;
                    case 2:     objRoData.AddMember("AudioInFunc", "Mic_In", spcltmpDom->GetAllocator());       break;
                    case 3:     objRoData.AddMember("AudioInFunc", "Mic_Line", spcltmpDom->GetAllocator());       break;
                    default:    objRoData.AddMember("AudioInFunc", "", spcltmpDom->GetAllocator());             break;
                }

                switch(stReadOnlyParam.FunctionParam.AudioOutFunc)
                {
                    case 0:     objRoData.AddMember("AudioOutFunc", "Not_Support", spcltmpDom->GetAllocator()); break;
                    case 1:     objRoData.AddMember("AudioOutFunc", "Line_Out", spcltmpDom->GetAllocator());    break;
                    case 2:     objRoData.AddMember("AudioOutFunc", "Horn", spcltmpDom->GetAllocator());        break;
                    case 3:     objRoData.AddMember("AudioOutFunc", "Horn_Line", spcltmpDom->GetAllocator());   break;
                    default:    objRoData.AddMember("AudioOutFunc", "", spcltmpDom->GetAllocator());            break;
                }

                switch(stReadOnlyParam.FunctionParam.RockerFunc)
                {
                    case 0:     objRoData.AddMember("RockerFunc", "Not_Support", spcltmpDom->GetAllocator());   break;
                    case 1:     objRoData.AddMember("RockerFunc", "Support", spcltmpDom->GetAllocator());       break;
                    default:    objRoData.AddMember("RockerFunc", "", spcltmpDom->GetAllocator());              break;
                }

                switch(stReadOnlyParam.FunctionParam.IRCutFunc)
                {
                    case 0:     objRoData.AddMember("IRCutFunc", "Not_Support", spcltmpDom->GetAllocator());    break;
                    case 1:     objRoData.AddMember("IRCutFunc", "Support", spcltmpDom->GetAllocator());        break;
                    default:    objRoData.AddMember("IRCutFunc", "", spcltmpDom->GetAllocator());               break;
                }

                switch(stReadOnlyParam.FunctionParam.PirFunc)
                {
                    case 0:     objRoData.AddMember("PirFunc", "Not_Support", spcltmpDom->GetAllocator());  break;
                    case 1:     objRoData.AddMember("PirFunc", "Support", spcltmpDom->GetAllocator());      break;
                    default:    objRoData.AddMember("PirFunc", "", spcltmpDom->GetAllocator());             break;
                }

                switch(stReadOnlyParam.FunctionParam.PhotosensoFunc)
                {
                    case 0:     objRoData.AddMember("PhotosensoFunc", "Not_Support", spcltmpDom->GetAllocator());   break;
                    case 1:     objRoData.AddMember("PhotosensoFunc", "Support_GPIO", spcltmpDom->GetAllocator());  break;
                    case 2:     objRoData.AddMember("PhotosensoFunc", "Support_adc", spcltmpDom->GetAllocator());   break;
                    default:    objRoData.AddMember("PhotosensoFunc", "", spcltmpDom->GetAllocator());              break;
                }

                switch(stReadOnlyParam.FunctionParam.DFFunc)
                {
                    case 0:     objRoData.AddMember("DFFunc", "Not_Support", spcltmpDom->GetAllocator());       break;
                    case 1:     objRoData.AddMember("DFFunc", "Support_Slow_Zoom", spcltmpDom->GetAllocator()); break;
                    case 2:     objRoData.AddMember("DFFunc", "Support_Fast_Zoom", spcltmpDom->GetAllocator()); break;
                    default:    objRoData.AddMember("DFFunc", "", spcltmpDom->GetAllocator());                  break;
                }

                switch(stReadOnlyParam.FunctionParam.WifiFunc)
                {
                    case 0:     objRoData.AddMember("WifiFunc", "Not_Support", spcltmpDom->GetAllocator()); break;
                    case 1:     objRoData.AddMember("WifiFunc", "Support", spcltmpDom->GetAllocator());     break;
                    default:    objRoData.AddMember("WifiFunc", "", spcltmpDom->GetAllocator());            break;
                }

                switch(stReadOnlyParam.FunctionParam.IOAlarmOutFunc)
                {
                    case 0:     objRoData.AddMember("IOAlarmOutFunc", "Not_Support", spcltmpDom->GetAllocator());           break;
                    case 1:     objRoData.AddMember("IOAlarmOutFunc", "Support_One_Group", spcltmpDom->GetAllocator());     break;
                    case 2:     objRoData.AddMember("IOAlarmOutFunc", "Support_Two_Groups", spcltmpDom->GetAllocator());    break;
                    default:    objRoData.AddMember("IOAlarmOutFunc", "", spcltmpDom->GetAllocator());                      break;
                }

                switch(stReadOnlyParam.FunctionParam.IOAlarmInFunc)
                {
                    case 0:     objRoData.AddMember("IOAlarmInFunc", "Not_Support", spcltmpDom->GetAllocator());        break;
                    case 1:     objRoData.AddMember("IOAlarmInFunc", "Support_One_Group", spcltmpDom->GetAllocator());  break;
                    case 2:     objRoData.AddMember("IOAlarmInFunc", "Support_Two_Groups", spcltmpDom->GetAllocator()); break;
                    default:    objRoData.AddMember("IOAlarmInFunc", "", spcltmpDom->GetAllocator());                   break;
                }

                switch(stReadOnlyParam.FunctionParam.LenTypeFunc)
                {
                    case 0:     objRoData.AddMember("LensModeFunc", "Prime_Lens", spcltmpDom->GetAllocator());          break;
                    case 1:     objRoData.AddMember("LensModeFunc", "Automatic_Zoom_Lens", spcltmpDom->GetAllocator()); break;
                    case 2:     objRoData.AddMember("LensModeFunc", "Manual_Zoom_Lens", spcltmpDom->GetAllocator());    break;
                    default:    objRoData.AddMember("LensModeFunc", "", spcltmpDom->GetAllocator());                    break;
                }

                switch(stReadOnlyParam.FunctionParam.WhiteLightFunc)
                {
                    case 0:     objRoData.AddMember("WhiteLightFunc", "Not_Support", spcltmpDom->GetAllocator());   break;
                    case 1:     objRoData.AddMember("WhiteLightFunc", "Support", spcltmpDom->GetAllocator());       break;
                    default:    objRoData.AddMember("WhiteLightFunc", "", spcltmpDom->GetAllocator());              break;
                }

                switch(stReadOnlyParam.FunctionParam.WhiteLightTypeFunc)
                {
                    case 0:     objRoData.AddMember("WhiteLightTypeFunc", "GPIO", spcltmpDom->GetAllocator());  break;
                    case 1:     objRoData.AddMember("WhiteLightTypeFunc", "PWM0", spcltmpDom->GetAllocator());  break;
                    case 2:     objRoData.AddMember("WhiteLightTypeFunc", "PWM1", spcltmpDom->GetAllocator());  break;
                    default:    objRoData.AddMember("WhiteLightTypeFunc", "", spcltmpDom->GetAllocator());      break;
                }

                switch(stReadOnlyParam.FunctionParam.WarmLightFunc)
                {
                    case 0:     objRoData.AddMember("WarmLightFunc", "Not_Support", spcltmpDom->GetAllocator());    break;
                    case 1:     objRoData.AddMember("WarmLightFunc", "Support", spcltmpDom->GetAllocator());        break;
                    default:    objRoData.AddMember("WarmLightFunc", "", spcltmpDom->GetAllocator());               break;
                }

                switch(stReadOnlyParam.FunctionParam.WarmLightTypeFunc)
                {
                    case 0:     objRoData.AddMember("WarmLightTypeFunc", "GPIO", spcltmpDom->GetAllocator());   break;
                    case 1:     objRoData.AddMember("WarmLightTypeFunc", "PWM0", spcltmpDom->GetAllocator());   break;
                    case 2:     objRoData.AddMember("WarmLightTypeFunc", "PWM1", spcltmpDom->GetAllocator());   break;
                    case 3:     objRoData.AddMember("WarmLightTypeFunc", "PWM2", spcltmpDom->GetAllocator());   break;
                    case 4:     objRoData.AddMember("WarmLightTypeFunc", "PWM3", spcltmpDom->GetAllocator());   break;
                    default:    objRoData.AddMember("WarmLightTypeFunc", "", spcltmpDom->GetAllocator());       break;
                }

                switch(stReadOnlyParam.FunctionParam.WarmLight2TypeFunc)
                {
                    case 0:     objRoData.AddMember("WarmLight2TypeFunc", "GPIO", spcltmpDom->GetAllocator());  break;
                    case 1:     objRoData.AddMember("WarmLight2TypeFunc", "PWM0", spcltmpDom->GetAllocator());  break;
                    case 2:     objRoData.AddMember("WarmLight2TypeFunc", "PWM1", spcltmpDom->GetAllocator());  break;
                    case 3:     objRoData.AddMember("WarmLight2TypeFunc", "PWM2", spcltmpDom->GetAllocator());  break;
                    case 4:     objRoData.AddMember("WarmLight2TypeFunc", "PWM3", spcltmpDom->GetAllocator());  break;
                    default:    objRoData.AddMember("WarmLight2TypeFunc", "", spcltmpDom->GetAllocator());      break;
                }

                switch(stReadOnlyParam.FunctionParam.LEDFunc)
                {
                    case 0:     objRoData.AddMember("LEDFunc", "Not_Support", spcltmpDom->GetAllocator());          break;
                    case 1:     objRoData.AddMember("LEDFunc", "Support_One_Group", spcltmpDom->GetAllocator());    break;
                    case 2:     objRoData.AddMember("LEDFunc", "Support_Two_Groups", spcltmpDom->GetAllocator());   break;
                    default:    objRoData.AddMember("LEDFunc", "", spcltmpDom->GetAllocator());                     break;
                }

                switch(stReadOnlyParam.FunctionParam.LenTypeFunc)
                {
                    case 0:     objRoData.AddMember("LED1TypeFunc", "GPIO", spcltmpDom->GetAllocator());    break;
                    case 1:     objRoData.AddMember("LED1TypeFunc", "PWM0", spcltmpDom->GetAllocator());    break;
                    case 2:     objRoData.AddMember("LED1TypeFunc", "PWM1", spcltmpDom->GetAllocator());    break;
                    default:    objRoData.AddMember("LED1TypeFunc", "", spcltmpDom->GetAllocator());        break;
                }

                switch(stReadOnlyParam.FunctionParam.LED2TypeFunc)
                {
                    case 0:     objRoData.AddMember("LED2TypeFunc", "GPIO", spcltmpDom->GetAllocator());    break;
                    case 1:     objRoData.AddMember("LED2TypeFunc", "PWM0", spcltmpDom->GetAllocator());    break;
                    case 2:     objRoData.AddMember("LED2TypeFunc", "PWM1", spcltmpDom->GetAllocator());    break;
                    default:    objRoData.AddMember("LED2TypeFunc", "", spcltmpDom->GetAllocator());        break;
                }

                switch(stReadOnlyParam.FunctionParam.EnforcerLightFunc)
                {
                    case 0:     objRoData.AddMember("EnforcerLightFunc", "Not_Support", spcltmpDom->GetAllocator());    break;
                    case 1:     objRoData.AddMember("EnforcerLightFunc", "Support", spcltmpDom->GetAllocator());        break;
                    default:    objRoData.AddMember("EnforcerLightFunc", "", spcltmpDom->GetAllocator());               break;
                }

                switch(stReadOnlyParam.FunctionParam.EnforcerLightMode)
                {
                    case 0:     objRoData.AddMember("EnforcerLightTypeFunc", "Red&Blue", spcltmpDom->GetAllocator());   break;
                    case 1:     objRoData.AddMember("EnforcerLightTypeFunc", "White", spcltmpDom->GetAllocator());      break;
                    default:    objRoData.AddMember("EnforcerLightTypeFunc", "", spcltmpDom->GetAllocator());           break;
                }

                switch(stReadOnlyParam.FunctionParam.SupportIndicator)
                {
                    case 0:     objRoData.AddMember("IndicatorLightFunc", "Not_Support", spcltmpDom->GetAllocator());           break;
                    case 1:     objRoData.AddMember("IndicatorLightFunc", "Support_Single_Color", spcltmpDom->GetAllocator());  break;
                    case 2:     objRoData.AddMember("IndicatorLightFunc", "Support_Two_Color", spcltmpDom->GetAllocator());     break;
                    case 3:     objRoData.AddMember("IndicatorLightFunc", "Support_Three_Color", spcltmpDom->GetAllocator());   break;
                    default:    objRoData.AddMember("IndicatorLightFunc", "", spcltmpDom->GetAllocator());                      break;
                }

                switch(stReadOnlyParam.FunctionParam.LenFactoryFunc)
                {
                    case 0:     objRoData.AddMember("LenFactoryFunc", "FUGUANG", spcltmpDom->GetAllocator());   break;
                    case 1:     objRoData.AddMember("LenFactoryFunc", "YUTONG", spcltmpDom->GetAllocator());    break;
                    case 2:     objRoData.AddMember("LenFactoryFunc", "FOCTEK", spcltmpDom->GetAllocator());    break;
                    case 3:     objRoData.AddMember("LenFactoryFunc", "KAILI", spcltmpDom->GetAllocator());     break;
                    default:    objRoData.AddMember("LenFactoryFunc", "", spcltmpDom->GetAllocator());          break;
                }

                switch(stReadOnlyParam.FunctionParam.LenTypeFunc)
                {
                    case 0:     objRoData.AddMember("LenTypeFunc", "FOCtek:D14-0622-IR-5MP-EE", spcltmpDom->GetAllocator());        break;
                    case 1:     objRoData.AddMember("LenTypeFunc", "HD027135FB.IR-MFZ2.1(2MP)", spcltmpDom->GetAllocator());        break;
                    case 2:     objRoData.AddMember("LenTypeFunc", "YT3005-B3+H50+IR0109", spcltmpDom->GetAllocator());             break;
                    case 3:     objRoData.AddMember("LenTypeFunc", "IR03312FB.IR-MFZ2.0(4K)", spcltmpDom->GetAllocator());          break;
                    case 4:     objRoData.AddMember("LenTypeFunc", "YTM0622FB.IR-JZ", spcltmpDom->GetAllocator());                  break;
                    case 5:     objRoData.AddMember("LenTypeFunc", "YT-3017FB.IR-JZ-2MP", spcltmpDom->GetAllocator());              break;
                    case 6:     objRoData.AddMember("LenTypeFunc", "YT3013FB.IR-JZ-2MP", spcltmpDom->GetAllocator());               break;
                    case 7:     objRoData.AddMember("LenTypeFunc", "HD003135FB.IR-MFZ2.1-1", spcltmpDom->GetAllocator());           break;
                    case 8:     objRoData.AddMember("LenTypeFunc", "YT30021FB.IR-JZ-3MP", spcltmpDom->GetAllocator());              break;
                    case 9:     objRoData.AddMember("LenTypeFunc", "LK77-D-6100-J04", spcltmpDom->GetAllocator());                  break;
                    case 10:    objRoData.AddMember("LenTypeFunc", "3MP/5MP FG20030", spcltmpDom->GetAllocator());                  break;
                    case 11:    objRoData.AddMember("LenTypeFunc", "YT30031FB.IR-JZ-DK-2MP+H146", spcltmpDom->GetAllocator());      break;
                    case 12:    objRoData.AddMember("LenTypeFunc", "YT30028FB.IR-JZ-DK+H146+IR0109", spcltmpDom->GetAllocator());   break;
                    case 13:    objRoData.AddMember("LenTypeFunc", "YT30035FB.IR-JZ-4MP+H157+IR0510", spcltmpDom->GetAllocator());  break;
                    case 14:    objRoData.AddMember("LenTypeFunc", "YT30033FB.IR-JZ-4MP+H157+IR0510", spcltmpDom->GetAllocator());  break;
                    default:    objRoData.AddMember("LenTypeFunc", "", spcltmpDom->GetAllocator());                                 break;
                }

                objRoData.AddMember("attached_values", objAttVal, spcltmpDom->GetAllocator());
                objRoData.AddMember("require_items", arrReqIte, spcltmpDom->GetAllocator());
                spcltmpDom->AddMember("result", "success", spcltmpDom->GetAllocator());
                spcltmpDom->AddMember("data", objRoData, spcltmpDom->GetAllocator());

                {
                    rapidjson::StringBuffer buffer;
                    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
                    spcltmpDom->Accept(writer);

                    val = buffer.GetString();
                }

                CDEBUG(DBG_COLOR_PURPLE, "#AuthOperate# multicast_get_ro_data OK");
                return multicast::DecReply_AuthOperate_ErrorCode_NO_ERROR;
            }

            CDEBUG(DBG_COLOR_RED, "#AuthOperate# username or pwd error ...");
            return multicast::DecReply_AuthOperate_ErrorCode_AUTH_FAILED;
        }
		#endif

		bool multicast_verify(const std::string& nonce, const std::string& auth, const std::string& pwd)
        {
            std::vector<unsigned char> md(SHA256_OUT_LEN, 0);
            std::string str = pwd + nonce;
            EVP_Digest(str.c_str(), str.size(), md.data(), NULL, EVP_sha256(), NULL);

            std::string tmp;
            tmp.insert(tmp.begin(), md.begin(), md.end());
            return (auth == tmp) ? true : false;
        }

        inline bool verify(const std::string &nonce, const std::string &auth, const std::string &pwd)
        {
            std::vector<unsigned char> md(SHA256_OUT_LEN, 0);
            std::string str = pwd + nonce;
            EVP_Digest(str.c_str(), str.size(), md.data(), NULL, EVP_sha256(), NULL);

            std::string tmp;
            tmp.insert(tmp.begin(), md.begin(), md.end());
            return auth == tmp;
        }

        inline bool checkSearchDevRequest(const multicast::Multicast_SearchDeviceRequest &sdr) // lsl
        {
            const IpcSysJsonPara::KeyParam_t *pKeyparam = NULL;
            GetStructPtrM(pKeyparam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
            if (sdr.must_understand())
            {
                for (int i = 0; i < sdr.dev_categorys_size(); i++)
                {
                    if (multicast::DevCategory::IPC == sdr.dev_categorys(i))
                    {
                        for (int j = 0; j < sdr.manufactures_size(); j++)
                        {
                            int customer = atoi(sdr.manufactures(j).c_str()); 

                            if (MainThread::Instance()->isNeedcustomerDivide())
                            {
                                if (pKeyparam->IECustom == (RS_U32)customer) 
                                {
                                    return true;
                                }
                            }
                            else
                            {
                                if (pKeyparam->IECustom == (RS_U32)customer || customer == -1) 
                                {
                                    return true;
                                }
                            }
                        }

                        return false;
                    }
                }
            }
            else
            {
                std::cout << "SearchDeviceRequest must_understand is false!" << std::endl;
                return true;
            }
            return false;
        }

    } // namespace __detail

    namespace dev
    {

        namespace __detail
        {
            struct server : std::enable_shared_from_this<server>
            {
                std::string _x25519_pubkey;
                std::string _my_dev_id;
                std::map<std::string, int> _nonce_map;
                boost::asio::steady_timer _timer_for_nonce;
                sl::crypto::exchange _exchange;
                std::map<std::string, int> mgs_auth_nonce_map;
                bool _dead{};

                server() : _timer_for_nonce(get_context())
                {
                    std::vector<unsigned char> buf(32, 0);
                    RAND_bytes(buf.data(), 32);
                    _my_dev_id.insert(_my_dev_id.begin(), buf.begin(), buf.end());

                    if (_exchange.gen(sl::crypto::exchange::X25519))
                    {
                        if (!_exchange.get_raw_public_key(_x25519_pubkey, false))
                            _x25519_pubkey = "";
                    }
                }

                void start()
                {
                    THREAD_ENSURE(&server::start, shared_from_this());

                    start_timer_for_nonce();
                    multicast_server::register_service(0x11aa, std::bind_front(&server::handle, shared_from_this()));
                }

                void start_timer_for_nonce()
                {
                    if (_dead)
                    {
                        return;
                    }

                    _timer_for_nonce.expires_after(std::chrono::seconds(1));
                    _timer_for_nonce.async_wait(
                        std::bind_front(&server::time_out_for_nonce, shared_from_this()));
                }

                void time_out_for_nonce(const boost::system::error_code &)
                {
                    if (_dead)
                        return;

                    for (auto iter = _nonce_map.begin(); iter != _nonce_map.end();)
                    {
                        iter->second--;
                        if (0 == iter->second)
                            _nonce_map.erase(iter++);
                        else
                            iter++;
                    }

					for (auto iter = mgs_auth_nonce_map.begin(); iter != mgs_auth_nonce_map.end();)
                    {
                        iter->second--;

                        if (0 == iter->second)
                        {
                            mgs_auth_nonce_map.erase(iter++);
                        }
                        else
                        {
                            iter++;
                        }
                    }

                    start_timer_for_nonce();
                }

                void handle(const std::string &body, const multicast_server::reply_handle &reply_handle, const std::string &net_card)
                {
                    multicast::Multicast receive{};
                    if (!receive.ParseFromString(body) || MainThread::Instance()->m_bSystemReboot == RS_TRUE)
                    {
                        std::cout << "ParseFromString error or system is rebooting" << std::endl;
                        return;
                    }

                    multicast::Multicast reply{};
                    for (auto &i : receive.vias())
                        reply.add_vias(i);
                    reply.set_key(_x25519_pubkey);
                    multicast::DecReply dec_reply{};
                    unsigned int delay{};
                    std::string privkey = receive.key();
                    std::string key, iv;
                    auto dec_reply_bytes = reply.mutable_reply();

                    switch (receive.msg_case())
                    {
                    case multicast::Multicast::kSearch:
                    {
                        const multicast::Multicast_SearchDeviceRequest s_d = receive.search();
                        delay = s_d.delay();
                        if (false == multicast_server::__detail::checkSearchDevRequest(s_d))
                        {
                            
                            
                            return;
                        }
                        multicast_server::__detail::multicast_getinfo(dec_reply);
                        dec_reply_bytes->set_search_key(_x25519_pubkey);

                        break;
                    }
                    case multicast::Multicast::kRequest:
                    {
                        std::string enc_request;
                        const multicast::Multicast_Request &m_r = receive.request();
                        delay = m_r.delay();
                        for (auto &i : m_r.pack_requests())
                        {
                            if (i.dev_id() == _my_dev_id)
                            {
                                enc_request = i.enc_request();
                                break;
                            }
                            else
                            {
                                std::cout << "cannot find my key in the list \n";
                            }
                        }

                        if (enc_request.empty())
                        {
                            std::cout << "cannot find my key in the list" << std::endl;
                            return;
                        }

                        if (!_exchange.derive_key_iv(privkey, key, iv))
                        {
                            std::cout << "derive_key_iv failed.\n";
                            return;
                        }

                        std::string out;
                        if (!sl::crypto::aes_gcm::decrypt(key, enc_request, out))
                        {
                            std::cout << "decrypt failed.\n";
                            return;
                        }

                        multicast::DecRequest dec_request;
                        if (!dec_request.ParseFromString(out))
                        {
                            std::cout << "ParseFromString failed.\n";
                            return;
                        }

                        switch (dec_request.msg_case())
                        {
                        case multicast::DecRequest::kSetPwd:
                        {
                            const multicast::DecRequest_SetPassword &s_p = dec_request.set_pwd();
                            auto reply_s_p = dec_reply.mutable_set_pwd();
                            reply_s_p->set_error_code(multicast_server::__detail::multicast_activate(s_p));
                            break;
                        }
                        case multicast::DecRequest::kUpdate:
                        {
                            multicast::DecReply_UpdateInfo *reply_u_i =
                                dec_reply.mutable_update();

                            const multicast::DecRequest_UpdateInfo &u_i = dec_request.update();

                            std::string nonce = u_i.nonce();
                            auto it_nonce = _nonce_map.find(nonce);
                            if (_nonce_map.size() > 20)
                            {
                                 
                                reply_u_i->set_error_code(multicast::DecReply::UpdateInfo::UPDATE_FAILED);
                                std::cout << "[multicast]nonce size too big, wait!!!\n";
                                break;
                            }
                            else if (it_nonce == _nonce_map.end())
                            {
                                 
                                std::vector<unsigned char> buf(32, 0);
                                RAND_bytes(buf.data(), 32);
                                std::string tmp_nonce(32, 0);
                                tmp_nonce.insert(tmp_nonce.begin(), buf.begin(), buf.end());
                                _nonce_map[tmp_nonce] = 30;
                                reply_u_i->set_nonce(tmp_nonce);
                                reply_u_i->set_error_code(multicast::DecReply::UpdateInfo::AUTH_FAILED);
                                std::cout << "[multicast server] tmp_nonce:" << tmp_nonce.size()
                                          << ",nonce:" << nonce.size() << std::endl;
                                std::cout << "[multicast]nonce is new, try again!!!\n";
                                break;
                            }

                            reply_u_i->set_error_code(multicast_server::__detail::multicast_setinfo(u_i, std::bind_front(&multicast_server::__detail::verify, nonce, u_i.auth())));
                            break;
                        }
				        case multicast::DecRequest::kAuthOp:
	                    {
	                        const multicast::DecRequest_AuthOperate& request_auth = dec_request.auth_op();
	                        multicast::DecReply_AuthOperate* reply_auth = dec_reply.mutable_auth_op();

	                        std::string request_nonce = request_auth.nonce();
	                        auto it_nonce =  mgs_auth_nonce_map.find(request_nonce);
	                        if (mgs_auth_nonce_map.size() > 20)
	                        {
	                            reply_auth->set_error_code(multicast::DecReply::AuthOperate::UPDATE_FAILED);
	                            CDEBUG(DBG_COLOR_RED, "#AuthOperate# nonce size too big, wait!!!");
	                            break;
	                        }
	                        else if (it_nonce == mgs_auth_nonce_map.end())
	                        {
	                            std::string rand_nonce(32, 0);
	                            RAND_bytes((unsigned char *)rand_nonce.data(), rand_nonce.size());
	                            mgs_auth_nonce_map[rand_nonce] = 30;
	                            reply_auth->set_nonce(rand_nonce);
	                            reply_auth->set_error_code(multicast::DecReply::AuthOperate::AUTH_FAILED);
	                            DEBUG("#AuthOperate# rand_nonce: %u, request_nonce: %u", rand_nonce.size(), request_nonce.size());
	                            CDEBUG(DBG_COLOR_YELLOW, "#AuthOperate# nonce is new, try again!!!");
	                            break;
	                        }

	                        switch(request_auth.msg_case())
	                        {
	                            case multicast::DecRequest_AuthOperate::kLoadDefault:
	                            {
	                                reply_auth->set_load_default(true);
	                                reply_auth->set_error_code(multicast_server::__detail::multicast_load_default(request_auth, std::bind_front(&multicast_server::__detail::multicast_verify, request_nonce, request_auth.auth())));
	                            }
	                                break;
	                            case multicast::DecRequest_AuthOperate::kGetRoParam:
	                            {
	                                std::string reply_json_param;
	                                reply_auth->set_error_code(multicast_server::__detail::multicast_get_ro_data(request_auth, reply_json_param, std::bind_front(&multicast_server::__detail::multicast_verify, request_nonce, request_auth.auth())));
	                                reply_auth->set_ro_param(reply_json_param);
	                            }
	                                break;
	                            default:
	                            {
	                                reply_auth->set_error_code(multicast::DecReply::AuthOperate::NO_SUPPORT);
	                            }
	                                break;
	                        }
	                    }
	                        break;
                        default:
                            return;
                        }

                        break;
                    }
                    default:
                        return;
                        break;
                    }

                    dec_reply.set_dev_id(_my_dev_id);
                    std::string dec_reply_str = dec_reply.SerializeAsString();
                    if (!_exchange.derive_key_iv(privkey, key, iv))
                    {
                        return;
                    }

                    std::string out;
                    if (!sl::crypto::aes_gcm::encrypt(sl::crypto::aes_gcm::BIT_256, key, iv, dec_reply_str, out))
                    {
                        std::cout << "encrypt failed.\n";
                        return;
                    }
                    dec_reply_bytes->set_dev_id(_my_dev_id);
                    dec_reply_bytes->set_enc_reply(out);
                    std::string reply_str = reply.SerializeAsString();
                    reply_handle(reply_str, delay);
                }
            };
        } // namespace __detail

        void start()
        {
            auto s = std::make_shared<__detail::server>();
            s->start();
        }

        bool server_status()
        {
            return multicast_server::server_status();
        }

    } // namespace dev

} // namespace multicast_server
