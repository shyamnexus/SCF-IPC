#include "rs_p2p_intf.h"
#include <hl/smart_buffer.h>
#include <app_interface/app_interface.h>
#include <app_agent/app_agent.pb.cc>
#include <app_agent/server/server.h>
#include <app_agent/server/server_impl.h>
#include <hl/crypto/pwd.h>
#include "mainthread.h"
#include "hddmanage.h"
#include "systimemanage.h"
// #include "rsacipher.h"
#include "flashmanage.h"
#ifdef _SUPPORT_AUDITLOG_TO_TMP_
#include "cwritelog.h"
#endif
#include "commonfunc.h"
#include "json_param_manage.h"
#include "product_category_manage.h"

namespace app_agent
{
    void get_param(const hl::app_agent_server::rep_callback &repcb)
    {
        const IpcSysJsonPara::KeyParam_t *pstKeyParam = NULL;
        GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);

        IpcSysJsonPara::Rsp2pIotParam_t stRsp2pIotParam = {0};
        IpcSysJsonPara::Rsp2pFlashParam_t stRsp2pFlashParam = {0};
        FlashManage::Instance()->ReadFlash(FlashManage::P2PParam_E, &stRsp2pFlashParam, sizeof(IpcSysJsonPara::Rsp2pFlashParam_t));
        char decbuf[512] = {0};
        int declen = 0, enclen = 0;
        ReadOnlyparam_t stReadOnlyparam = {0};
        pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
        std::shared_ptr<std::vector<char>> buf = std::make_shared<std::vector<char>>();
        App2Agent::GetParam msg;

        IpcSysJsonPara::P2P_ServerParam_t stP2pParam;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_P2PSERVER, stP2pParam);

        for (unsigned int i = 0; i < RSP2P_SERVER_NUM; i++)
        {
            DEBUG("stP2pParam.port[%d] =%d", i, stP2pParam.port[i]);
            if (stP2pParam.port[i] == 0)
                break;

            std::string strIp = NetParamArrayToString((unsigned char *)stP2pParam.ip[i]);
            DEBUG("strIp[%d] =%s, port[%d] =%d", i, strIp.c_str(), i, (RS_U32)stP2pParam.port[i]);
            Host *host = msg.add_host();
            host->set_ip(strIp);
            host->set_port((RS_U32)stP2pParam.port[i]);
        }

        std::string Transfer;
        Transfer = (char *)stReadOnlyparam.rsIotId;
        msg.set_iotid(Transfer);

        declen = sizeof(stRsp2pFlashParam.Rsp2pIotParamSet.param);
        enclen = hl::crypto::aes_256_gcm::encrypt_out_len(declen);
        if (declen == hl::crypto::aes_256_gcm::decrypt(stRsp2pFlashParam.Rsp2pIotParamSet.key, GCM_KEY_LEN,
                                                       stRsp2pFlashParam.Rsp2pIotParamSet.databuf, enclen,
                                                       &stRsp2pIotParam.param, declen))
        {
            std::string strKey((char *)stRsp2pIotParam.param.rsIotPrivateKey, stRsp2pIotParam.param.RSIotPrivateKeySize);
            msg.set_key(strKey);

            std::string strCert((char *)stRsp2pIotParam.param.rsIotCert, stRsp2pIotParam.param.RSIotCertSize);
            msg.set_iot_cert(strCert);
        }

        msg.set_ca_path(CACERT_PATH);
        Transfer.clear();
		if(PS_STATE_MATCHED == ProductCategoryManage::Instance()->GetProductCategoryState())
		{
			if(PROGRAM_SIGN_C1 == ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PROGRAM_SIGN))
			{
				if(memcmp(stReadOnlyparam.rsIotId, "cb", 2) == 0)
				{
					Transfer = std::string(".") + ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_SELF_DEVELOPED_P2P_DOAMIN_NAME);
				}
				else if((memcmp(stReadOnlyparam.rsIotId, "ne", 2) == 0) || (memcmp(stReadOnlyparam.rsIotId, "zx", 2) == 0))
				{
					Transfer = std::string(".") + ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_OLD_SELF_DEVELOPED_P2P_DOAMIN_NAME);
				}
				else  
				{
					Transfer = " ";
				}
			}
			else if(PROGRAM_SIGN_C2 == ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PROGRAM_SIGN))
			{
				if(memcmp(stReadOnlyparam.rsIotId, "sc", 2) == 0)
				{
					Transfer = std::string(".") + ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_SELF_DEVELOPED_P2P_DOAMIN_NAME);
				}
				else if((memcmp(stReadOnlyparam.rsIotId, "ne", 2) == 0) || (memcmp(stReadOnlyparam.rsIotId, "zx", 2) == 0))
				{
					Transfer = std::string(".") + ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_OLD_SELF_DEVELOPED_P2P_DOAMIN_NAME);
				}
				else  
				{
					Transfer = " ";
				}
			}
			else if(PROGRAM_SIGN_C3 == ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PROGRAM_SIGN))
			{
				if(memcmp(stReadOnlyparam.rsIotId, "op", 2) == 0)
				{
					Transfer = std::string(".") + ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_SELF_DEVELOPED_P2P_DOAMIN_NAME);
				}
				else if((memcmp(stReadOnlyparam.rsIotId, "ne", 2) == 0) || (memcmp(stReadOnlyparam.rsIotId, "zx", 2) == 0))
				{
					Transfer = std::string(".") + ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_OLD_SELF_DEVELOPED_P2P_DOAMIN_NAME);
				}
				else  
				{
					Transfer = " ";
				}
			}
		}
		else if(PC_STATE_UNBURNED == ProductCategoryManage::Instance()->GetProductCategoryState())
		{
			Transfer = std::string(".") + ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_OLD_SELF_DEVELOPED_P2P_DOAMIN_NAME);
		}
		else if(PC_STATE_MISMATCHED == ProductCategoryManage::Instance()->GetProductCategoryState())
		{
			Transfer = " ";
			CDEBUG(DBG_COLOR_BLUE, "Product category not match!");
		}
		
        msg.set_route_domain_suffix(Transfer);
        msg.set_support_wireless(false);
        buf->resize(msg.ByteSizeLong());
        if (msg.SerializeToArray(buf->data(), msg.ByteSizeLong()))
        {
            repcb(hl::shared_buffer(buf->data(), buf->size(), buf));
        }
    }

    void support_protocol(const hl::app_agent_server::rep_callback &repcb)
    {
        const IpcSysJsonPara::NetGeneralParam_t *pNetGenParam = NULL;
        GetStructPtrM(pNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
        const IpcSysJsonPara::HttpsParam_t *pstHttpsParam = NULL;
        GetStructPtrM(pstHttpsParam, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);
        ReadOnlyparam_t stReadOnlyparam = {0};
        pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);

        std::shared_ptr<std::vector<char>> buf = std::make_shared<std::vector<char>>();
        App2Agent::SupportProtocol msg;

        
        auto ap = msg.add_protocol();
        ap->set_name("1"); // http
        ap->set_port(pNetGenParam->WebPort);

        if (pstHttpsParam->HttpsSwitch)
        {
            ap = msg.add_protocol();
            ap->set_name("2"); // https
            ap->set_port(pstHttpsParam->HttpsPort);
        }

        ap = msg.add_protocol();
        ap->set_name("4"); // media
        ap->set_port(pNetGenParam->ClientPort);

        if (stReadOnlyparam.TelnetSwitch)
        {
            ap = msg.add_protocol();
            ap->set_name("8"); // telnet
            ap->set_port(23);
        }

        buf->resize(msg.ByteSizeLong());
        if (msg.SerializeToArray(buf->data(), msg.ByteSizeLong()))
        {
            repcb(hl::shared_buffer(buf->data(), buf->size(), buf));
        }
    }

    void get_wireless(const hl::app_agent_server::rep_callback &repcb)
    {
        const IpcSysJsonPara::NewWifiParam_t *pstWifi = NULL;
        GetStructPtrM(pstWifi, IpcSysJsonPara::NewWifiParam_t, IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);

        std::shared_ptr<std::vector<char>> buf = std::make_shared<std::vector<char>>();
        App2Agent::GetWireless msg;
        std::string wireless_ip;
#if defined(WIFI_CONNECTOR)
        if (pstWifi->wifiSwitch)
            IPToString(wireless_ip, pstWifi->ip);
#endif
        msg.set_ip(std::move(wireless_ip));

        buf->resize(msg.ByteSizeLong());
        if (msg.SerializeToArray(buf->data(), msg.ByteSizeLong()))
        {
            repcb(hl::shared_buffer(buf->data(), buf->size(), buf));
        }
    }

    void write_log(const hl::shared_buffer &sb, const hl::app_agent_server::rep_callback &repcb)
    {
        DEBUG("[%s]", sb.data());

#ifdef _SUPPORT_AUDITLOG_TO_TMP_
        std::string str = (char *)sb.data();
        WRITE_P2P_LOG(C_WriteLog::LOG_ERROR, str);
#endif
        repcb(hl::shared_buffer());
    }

    void report_network_state(const hl::shared_buffer &sb)
    {
        Agent2App::ReportState msg;
        if (msg.ParseFromArray(sb.data(), sb.size()))
        {
			char buf[32] = {0};
			FILE *file = fopen("/tmp/p2pState.dat","w+");
			int state = msg.state();
			if(state)
			{
				rs_sprintf_s(buf,sizeof(buf), "1");
			}
			else
			{
				rs_sprintf_s(buf,sizeof(buf), "0");
			}
			fwrite(buf,1,sizeof(buf),file);
			fclose(file);
        }
    }

    void save_host(const hl::shared_buffer &sb)
    {
        Agent2App::SaveIpList msg;
        if (msg.ParseFromArray(sb.data(), sb.size()))
        {
            IpcSysJsonPara::P2P_ServerParam_t stP2pParam;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_P2PSERVER, stP2pParam);

            Host host;
            int size = msg.host_size() > RSP2P_SERVER_NUM ? RSP2P_SERVER_NUM : msg.host_size();
            for (unsigned int i = 0; i < size; i++)
            {
                host = msg.host(i);
                NetParamStringToArray(host.ip(), (unsigned char *)stP2pParam.ip[i]);
                stP2pParam.port[i] = host.port();
            }
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_P2PSERVER, stP2pParam, true);
        }
    }

    static bool g_bDevStatusChange = false; 

    void dev_status_change()
    {
    	IpcSysJsonPara::P2P_ServerParam_t stP2pParam;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_P2PSERVER, stP2pParam);
		if(!stP2pParam.device_status_switch)
			g_bDevStatusChange = false;
		else
        	g_bDevStatusChange = true;
    }

    void dev_status_upload(const hl::app_agent_server::rep_callback &repcb)
    {
        //CDEBUG(DBG_COLOR_BLUE,"g_bDevStatusChange = %d",g_bDevStatusChange);
        if (g_bDevStatusChange)
        {
            g_bDevStatusChange = false;

            rapidjson::Value jvString(rapidjson::kStringType);
            hl::json::document jdDevStatusObj;
            jdDevStatusObj.SetObject();

            // "status"
            {
                hl::json::Value jvStatusObj(hl::json::kObjectType);

                // "storage"
                {
                    hl::json::Value jvStorageArr(hl::json::kArrayType);

                    if (CHddManage::Instance())
                    {
                        static const char *ps8Status[] = {"no_disk", "unformat", "normal", "full", "read_only", "bad",
                                                          "connecting", "offline", "multi_dev", "", "unformat"};

                        for (int s32Id = 0; s32Id < CHddManage::Instance()->GetMaxHddNum(); s32Id++)
                        {
                            hddinfo_t stHddInfo = CHddManage::Instance()->getHddinfoSt(s32Id);

                            char s8TotalSize[16]{};
                            rs_sprintf_s(s8TotalSize, sizeof(s8TotalSize), "%uMB", stHddInfo.TotalSize);

                            hl::json::Value jvStorageItemObj(hl::json::kObjectType);
                            jvStorageItemObj.AddMember("slot", s32Id, jdDevStatusObj.GetAllocator());
                            jvString.SetString(ps8Status[stHddInfo.status], strlen(ps8Status[stHddInfo.status]), jdDevStatusObj.GetAllocator());
                            jvStorageItemObj.AddMember("state", jvString, jdDevStatusObj.GetAllocator());
                            jvString.SetString(s8TotalSize, strlen(s8TotalSize), jdDevStatusObj.GetAllocator());
                            jvStorageItemObj.AddMember("capacity", jvString, jdDevStatusObj.GetAllocator());
                            jvStorageArr.PushBack(jvStorageItemObj, jdDevStatusObj.GetAllocator());
                        }
                    }

                    jvStatusObj.AddMember("storage", jvStorageArr, jdDevStatusObj.GetAllocator());
                }

                // "channel"
                {
                    hl::json::Value jvChannelArr(hl::json::kArrayType);

                    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
                    {
                        hl::json::Value jvChannelItemObj(hl::json::kObjectType);
                        jvChannelItemObj.AddMember("id", s32Chn, jdDevStatusObj.GetAllocator());
                        jvChannelItemObj.AddMember("state", "online", jdDevStatusObj.GetAllocator());
                        jvChannelArr.PushBack(jvChannelItemObj, jdDevStatusObj.GetAllocator());
                    }

                    jvStatusObj.AddMember("channel", jvChannelArr, jdDevStatusObj.GetAllocator());
                }

                jdDevStatusObj.AddMember("status", jvStatusObj, jdDevStatusObj.GetAllocator());
            }

            // "information"
            {
                ReadOnlyparam_t stReadOnlyParam{};
                pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam);
                const IpcSysJsonPara::NtpParam_t *pstNtpParam = NULL;
                GetStructPtrM(pstNtpParam, IpcSysJsonPara::NtpParam_t, IpcSysJsonPara::TYPE_SYSTEM_NTP);
                const IpcSysJsonPara::KeyParam_t *pstKeyParam = NULL;
                GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);

#ifdef _SUPPORT_NETWORK_P2PPUSH_
                const IpcSysJsonPara::P2PParam_t *pstP2PParam = NULL;
                GetStructPtrM(pstP2PParam, IpcSysJsonPara::P2PParam_t, IpcSysJsonPara::TYPE_NETWORK_P2P);
                std::string sP2PId = pstP2PParam->Uid;
                if (P2P_RST_TUTK == MainThread::Instance()->GetP2pType())
                {
                    sP2PId = sP2PId.substr(3); 
                }
#ifdef _SUPPORT_RSP2P_
                if (false == IsInvalidchar((char *)stReadOnlyParam.rsIotId, sizeof(stReadOnlyParam.rsIotId)))
                {
                    sP2PId = (char *)stReadOnlyParam.rsIotId;
                }
#endif
#endif

                std::string sMacAddr = GetDevMacAddr();
                char s8TimeZone[32]{}, s8DateTime[64]{};
                GetTimeZoneStr(pstNtpParam->TimeZone - 14, s8TimeZone, sizeof(s8TimeZone));

                DateTime_t stDateTime = SysTimeManage::GetSysTime();
                rs_sprintf_s(s8DateTime, sizeof(s8DateTime), "%04d-%02d-%02d %s %02d:%02d:%02d",
                             stDateTime.year, stDateTime.month, stDateTime.day, s8TimeZone, stDateTime.hour,
                             stDateTime.minute, stDateTime.second);
                std::string sMainBoard = pstKeyParam->MainBoard;
                if (strlen(pstKeyParam->MainBoard) != 0 && sMainBoard.find("RS-") != -1)
                {
                    sMainBoard = sMainBoard.substr(3);
                }
                hl::json::Value jvInfoObj(hl::json::kObjectType);
                #ifdef _SUPPORT_NETWORK_P2PPUSH_
                jvString.SetString(sP2PId.c_str(), sP2PId.size(), jdDevStatusObj.GetAllocator());
                jvInfoObj.AddMember("p2p_id", jvString, jdDevStatusObj.GetAllocator());
                #endif
                jvString.SetString(stReadOnlyParam.CloudId, strlen(stReadOnlyParam.CloudId), jdDevStatusObj.GetAllocator());
                jvInfoObj.AddMember("cloud_id", jvString, jdDevStatusObj.GetAllocator());
                jvString.SetString(pstKeyParam->DeviceType, strlen(pstKeyParam->DeviceType), jdDevStatusObj.GetAllocator());
                jvInfoObj.AddMember("product_type", jvString, jdDevStatusObj.GetAllocator());
                jvString.SetString(sMainBoard.c_str(), sMainBoard.size(), jdDevStatusObj.GetAllocator());
                jvInfoObj.AddMember("hardware_version", jvString, jdDevStatusObj.GetAllocator());
                jvString.SetString(pIpcJParmManage().getFuncSwitch()->AppVersion, strlen(pIpcJParmManage().getFuncSwitch()->AppVersion), jdDevStatusObj.GetAllocator());
                jvInfoObj.AddMember("software_version", jvString, jdDevStatusObj.GetAllocator());
                jvString.SetString(sMacAddr.c_str(), sMacAddr.size(), jdDevStatusObj.GetAllocator());
                jvInfoObj.AddMember("mac", jvString, jdDevStatusObj.GetAllocator());
                jvString.SetString(s8DateTime, strlen(s8DateTime), jdDevStatusObj.GetAllocator());
                jvInfoObj.AddMember("date", jvString, jdDevStatusObj.GetAllocator());
                jdDevStatusObj.AddMember("information", jvInfoObj, jdDevStatusObj.GetAllocator());
            }

            rapidjson::StringBuffer buffer;
            rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
            jdDevStatusObj.Accept(writer);
            std::shared_ptr<std::string> pstrDevStatus = std::make_shared<std::string>(buffer.GetString());
            repcb(hl::shared_buffer(pstrDevStatus->data(), pstrDevStatus->size(), pstrDevStatus));

            CDEBUG(DBG_COLOR_BLUE, "%s", pstrDevStatus->c_str());
        }
        else
        {
            repcb(hl::shared_buffer());
        }
    }

    void request_msg(size_t id, const hl::shared_buffer &sb, const hl::app_agent_server::rep_callback &repcb)
    {
        switch (static_cast<Id>(id))
        {
        case Id::GETPARAM:
            get_param(repcb);
            break;
        case Id::SUPPORTPROTOCOL:
            support_protocol(repcb);
            break;
        case Id::GETWIRELESS:
            get_wireless(repcb);
            break;
        case Id::WRITELOG:
            write_log(sb, repcb);
            break;
        case Id::REPORTSTATE:
            report_network_state(sb);
            break;
        case Id::SAVEIPLIST:
            save_host(sb);
            break;
        case Id::DEVSTATUSUPLOAD:
            dev_status_upload(repcb);
            break;
        default:
            CDEBUG(DBG_COLOR_RED, "Not match id = %d", id);
            break;
        }
    }

    void app_agent_server_start()
    {
        hl::app_agent_server::start(std::bind(&request_msg, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
    }
}

namespace app_interface
{
    namespace app_agent
    {
        std::vector<std::pair<std::string, unsigned short>> get_support_protocol()
        {
            const IpcSysJsonPara::NetGeneralParam_t *pNetGenParam = NULL;
            GetStructPtrM(pNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
            const IpcSysJsonPara::HttpsParam_t *pstHttpsParam = NULL;
            GetStructPtrM(pstHttpsParam, IpcSysJsonPara::HttpsParam_t, IpcSysJsonPara::TYPE_NETWORK_HTTPS);
            ReadOnlyparam_t stReadOnlyparam = {0};
            pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);

            /*	"1"  = "http"
                "2"  = "https"
                "4"  = "media"
                "8"  = "telnet"
                "64"  = "ssh" */
            std::vector<std::pair<std::string, unsigned short>> support_protocol;
            support_protocol.emplace_back("1", pNetGenParam->WebPort);

            if (pstHttpsParam->HttpsSwitch)
                support_protocol.emplace_back("2", pstHttpsParam->HttpsPort);

            support_protocol.emplace_back("4", pNetGenParam->ClientPort);

            if (stReadOnlyparam.TelnetSwitch)
                support_protocol.emplace_back("8", 23);

            return support_protocol;
        }

        std::string get_wireless_ip()
        {
            const IpcSysJsonPara::NewWifiParam_t *pstWifi = NULL;
            GetStructPtrM(pstWifi, IpcSysJsonPara::NewWifiParam_t, IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);

            std::string wireless_ip;
#if defined(WIFI_CONNECTOR)
            if (pstWifi->wifiSwitch)
                IPToString(wireless_ip, pstWifi->ip);
#endif

            return wireless_ip;
        }
    }

    namespace rs_p2p_intf
    {
        std::vector<std::string> get_device_ip_address()
        {
            std::string strIpAddr = GetDevIpAddr(NULL, "eth0");
            if (strIpAddr.empty())
            {
                IpcSysJsonPara::NetGeneralParam_t pNetGenParam;
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, pNetGenParam);
                IPToString(strIpAddr, pNetGenParam.IPAddr);
            }

            std::vector<std::string> dev_ip;
            dev_ip.emplace_back(strIpAddr);
            return dev_ip;
        }
    }
}
