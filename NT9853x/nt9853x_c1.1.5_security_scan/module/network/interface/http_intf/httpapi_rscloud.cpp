#ifdef _SUPPORT_RS_CLOUD_

#include "httpapi_rscloud.h"
#include "rsapplyparams.h"
#include "rskeyagreement.h"
#include "rs_cloud.h"
#include "usermanage.h"
#include <sl/crypto/base64.h>
#include <sl/crypto/ed25519_signature.h>
#include "json_param_manage.h"
#include "httpapi_optlog.h"
#include "product_category_manage.h"

namespace mini_http
{
    void action_getCloudTransKey(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    	HTTP_API_CALL_DBG
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                reqDataParseFailed(handle);
                return;
            }

            v = &d;
        }

        AutoReply rep(*v, handle);

        IpcSysJsonPara::ConsumerInfoParam_t stConsumerInfo;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo);
        if (strlen(stConsumerInfo.user_email))
        {
            return rep.SetRespond(0, "Device is already exist!", "operation_failed");
        }

        ApiFixedNode<string, 2> ndtypeArray("type", list_of("base_salt")("base_x_public"), false, 0);
        ApiObjectNode ndKeyList("key_lists");
        ApiRangeNode<string> ndkey("key", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);
        ApiRangeNode<int> ndIter("iter", 0, 1000000);
        ApiObjectNode ndTypeObj("");
        vector<int> vcReqArray;
        bool bFind = false;
        std::string sTransfer;

        const hl::json::Value &objTypeInfo = rep.FindMember(ndtypeArray, bFind);
        if (bFind && objTypeInfo.IsArray())
        {
            int cnt = objTypeInfo.Size();
            if (cnt != 1)
                return rep.SetRespond(0, "Lists limit just one!", "param_error");

            const hl::json::Value &typeValue = objTypeInfo[0];
            int ch = -1;

            if (typeValue.IsString() && ndtypeArray.GetSrcValue(typeValue.GetString(), ch))
                vcReqArray.push_back(ch);
            else
                return rep.SetRespond(0, "The request data type error!", "param_error");
        }

        if (vcReqArray.size() == 0)
            return rep.SetRespond(0, "Required data type array error!", "param_error");

        for (int i = 0; i < (int)vcReqArray.size(); i++)
        {
            int seq = -1;
            string out;
            RSKeyAgreenment::instance()->request_key(vcReqArray[0], seq, out);

            if (seq < 0 || out.empty())
                return rep.SetRespond(0, "Failed to request key!", "internal_server_error", 500);

            hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndKeyList, bFind));
            if (!bFind)
            {
                hl::json::Value objKeyInfo(hl::json::kArrayType);
                hl::json::Value &retValue = rep.AddMember(ndKeyList, objKeyInfo);
                if (retValue != rep.GetData())
                    pChannelInfo = &retValue;
            }

            hl::json::Value objChannel(hl::json::kObjectType);
            rep.AddMember(ndtypeArray, vcReqArray[0], &objChannel);
            rep.AddMember(ndkey, out, &objChannel);

            if (vcReqArray[i] == 0)
                rep.AddMember(ndIter, PBK_ITER, &objChannel);

            rep.AddMember(ndseq, seq, &objChannel);
            rep.AddMember(ndTypeObj, objChannel, pChannelInfo);
        }
    }

    void action_setCloudNetworkparam(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
    	HTTP_API_CALL_DBG
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                reqDataParseFailed(handle);
                return;
            }

            v = &d;
        }

        AutoReply rep(*v, handle);

        IpcSysJsonPara::ConsumerInfoParam_t stConsumerInfo{};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo);
        if (strlen(stConsumerInfo.user_email))
        {
            return rep.SetRespond(0, "Device is already exist!", "operation_failed");
        }

        std::string remoteip = info->remote_ip;
        std::string sTransfer;

        ApiObjectNode ndEncryptionPassword("encryption_password");
        ApiRangeNode<string> ndCipher("cipher", 0, 1024);
        ApiRangeNode<string> ndPeerKey("peer_key", 0, 1024);
        ApiRangeNode<int> ndSeq("seq", 0, 1000000);

        ApiRangeNode<string> ndCloudHost("cloud_host", 1, 128);
        ApiRangeNode<string> ndCloudPort("cloud_port", 1, 128);
        ApiRangeNode<string> ndDid("user_did", 1, 128);
        ApiRangeNode<string> ndUid("user_uid", 1, 128);
        ApiRangeNode<string> ndCid("customer_id", 1, 128);

        
        if (rep.FindMember(ndDid, sTransfer))
        {
            rs_memset_s(stConsumerInfo.user_did, sizeof(stConsumerInfo.user_did), 0, sizeof(stConsumerInfo.user_did));
            rs_strcpy_s(stConsumerInfo.user_did, sizeof(stConsumerInfo.user_did), sTransfer.c_str());
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "Not found user_did data");
            return rep.SetRespond(0, "Not found user_did data", "param_error");
        }

        if (rep.FindMember(ndUid, sTransfer))
        {
            rs_memset_s(stConsumerInfo.user_uid, sizeof(stConsumerInfo.user_uid), 0, sizeof(stConsumerInfo.user_uid));
            rs_strcpy_s(stConsumerInfo.user_uid, sizeof(stConsumerInfo.user_uid), sTransfer.c_str());
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "Not found user_uid data");
            return rep.SetRespond(0, "Not found user_uid data", "param_error");
        }

        if (rep.FindMember(ndCid, sTransfer))
        {
            
			std::string sCustomer = GetCustomerCode(0);
			if(PROGRAM_SIGN_C1 == ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PROGRAM_SIGN))//GP
			{
				if((sTransfer != "a06") && (sCustomer != "a06") && (sCustomer != sTransfer))
				{
					CDEBUG(DBG_COLOR_RED, "customer_id from app not match");
					return rep.SetRespond(0, "customer_id from app not match", "customer_id not match");
				}
			}
			else if(PROGRAM_SIGN_C2 == ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PROGRAM_SIGN))//RP
			{
				if((sTransfer != "a05") && (sCustomer != "a05") && (sCustomer != sTransfer))
				{
					CDEBUG(DBG_COLOR_RED, "customer_id from app not match");
					return rep.SetRespond(0, "customer_id from app not match", "customer_id not match");
				}
			}
			else if(PROGRAM_SIGN_C3 == ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PROGRAM_SIGN))//OP
			{
				if ((sTransfer != "a07") && (sCustomer != "a07") && (sCustomer != sTransfer))
				{
					CDEBUG(DBG_COLOR_RED, "customer_id from app not match");
					return rep.SetRespond(0, "customer_id from app not match", "customer_id not match");
				}
			}
			else
			{
				CDEBUG(DBG_COLOR_RED, "customer_id from app not match");
				return rep.SetRespond(0, "customer_id from app not match", "customer_id not match");
			}
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "Not found customer_id data");
            return rep.SetRespond(0, "Not found customer_id data", "param_error");
        }

        if (rep.FindMember(ndCloudHost, sTransfer))
        {
            if (string::npos == sTransfer.find_first_of("."))
            {
                CDEBUG(DBG_COLOR_RED, "cloud_host data error");
                return rep.SetRespond(0, "Not found cloud_host data", "param_error");
            }

            rs_memset_s(stConsumerInfo.country_code, sizeof(stConsumerInfo.country_code), 0, sizeof(stConsumerInfo.country_code));
            rs_strcpy_s(stConsumerInfo.country_code, sizeof(stConsumerInfo.country_code), sTransfer.substr(0, sTransfer.find_first_of(".")).c_str());
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "Not found cloud_host data");
            return rep.SetRespond(0, "Not found cloud_host data", "param_error");
        }

        if (rep.FindMember(ndCloudPort, sTransfer))
        {
            rs_memset_s(stConsumerInfo.server_port, sizeof(stConsumerInfo.server_port), 0, sizeof(stConsumerInfo.server_port));
            rs_strcpy_s(stConsumerInfo.server_port, sizeof(stConsumerInfo.server_port), sTransfer.c_str());
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "Not found cloud_port data");
            return rep.SetRespond(0, "Not found cloud_port data", "param_error");
        }

        IpcSysJsonPara::UserParam_t stUserParam[MAX_USER_NUM], stUserParamBp[MAX_USER_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam);
        IpcSysJsonPara::RtspParam_t stRtsp, stRtspBp;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, stRtsp);
        rs_memcpy_s(stUserParamBp, sizeof(stUserParam), stUserParam, sizeof(stUserParam));
        rs_memcpy_s(&stRtspBp, sizeof(IpcSysJsonPara::RtspParam_t), &stRtsp, sizeof(IpcSysJsonPara::RtspParam_t));

        bool bFind = false;
        const hl::json::Value &objInfo = rep.FindMember(ndEncryptionPassword, bFind);
        if (bFind && objInfo.IsObject())
        {
            int s32Seq = 0;
            std::string strPeerKey, strCipher, strPassword;

            if (rep.FindMember(ndPeerKey, strPeerKey, &objInfo) &&
                rep.FindMember(ndCipher, strCipher, &objInfo) &&
                rep.FindMember(ndSeq, s32Seq, &objInfo))
            {
                if (RSKeyAgreenment::instance()->translate(strPeerKey, s32Seq, strCipher, strPassword) &&
                    (strPassword.size() >= 0) && (strPassword.size() < 128))
                {
                    if (stUserParam[0].FirstLoginFlag) 
                    {
                        rs_memcpy_s(stUserParam[0].Password, sizeof(stUserParam[0].Password), strPassword.c_str(), strPassword.size());
                        rs_memcpy_s(stRtsp.RtspPassword, sizeof(stRtsp.RtspPassword), strPassword.c_str(), strPassword.size());
                        stUserParam[0].FirstLoginFlag = 0;
                    }
                    else 
                    {
                        bool bAuthResult = strcmp(stUserParam[0].Password, strPassword.c_str()) ? false : true;
                        if (!authenticationConsumer(rep, bAuthResult, atoi(USER_CONFIG), remoteip))
                        {
                            CDEBUG(DBG_COLOR_RED, "Current cipher error!");
                            return;
                        }
                    }
                }
                else
                {
                    CDEBUG(DBG_COLOR_RED, "Translate failed");
                    return rep.SetRespond(0, "Translate failed", "operation_failed");
                }
            }
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "Not found password data");
            return rep.SetRespond(0, "Not found password data", "param_error");
        }

        
        std::string sAuthKeyData, sAuthKeyEncodeData;
        sl::crypto::ed25519_signature *pSignature = new sl::crypto::ed25519_signature;
        if (false == pSignature->gen())
        {
            delete pSignature;
            CDEBUG(DBG_COLOR_RED, "gen failed");
            return rep.SetRespond(0, "gen failed", "operation_failed");
        }
        if (false == pSignature->get_raw_private_key(sAuthKeyData))
        {
            delete pSignature;
            return rep.SetRespond(0, "get_raw_private_key failed", "operation_failed");
        }

        delete pSignature;
        if (!sl::crypto::base64::encode(sAuthKeyData, sAuthKeyEncodeData))
        {
            CDEBUG(DBG_COLOR_RED, "encode failed");
            return rep.SetRespond(0, "encode failed", "operation_failed");
        }

        rs_memset_s(stConsumerInfo.auth_key, sizeof(stConsumerInfo.auth_key), 0, sizeof(stConsumerInfo.auth_key));
        rs_strcpy_s(stConsumerInfo.auth_key, sizeof(stConsumerInfo.auth_key), sAuthKeyEncodeData.c_str());

        
        stConsumerInfo.cloud_switch = 1;
        stConsumerInfo.privacy_clause_switch = 1;

        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam, false);
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo, true);

        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_USER, &stUserParamBp, &stUserParam);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_NETWORK_RTSP, &stRtspBp, &stRtsp);

        RsCloud::Instance()->Start(true);
        return rep.SetRespond(1);
    }

    void action_CloudService(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
    	HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (((ACTION_SET == type) || (ACTION_DELETE == type)) &&
            !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        std::string sTransfer;
        int nValue = 0;

        ApiNode<bool> ndCloudSwitch("cloud_switch");
        ApiNode<bool> ndPricacyCaluseSwitch("privacy_clause_switch");
        ApiFixedNode<string, 6> ndStatus("status", list_of("NotActive")("Creating")("CreatFailed")("Effective")("Expire")("Bonud"), false, 0);
        ApiRangeNode<int> ndCodeLifespan("code_lifespan", 0, 300);
        ApiRangeNode<string> ndCodeData("code_data", 0, 256);
        ApiRangeNode<string> ndBindEmail("bind_email", 0, 256);
        ApiFixedNode<string, 2048> ndRegion("region");
		ApiObjectNode ndencPwd("base_secondary_authentication");
		ApiRangeNode<string> ndcipher("cipher", 0, 1024);
        ApiRangeNode<int> ndseq("seq", 0, 1000000);

		if (type == ACTION_DELETE)
        {
            bool bFind = false;
            const hl::json::Value &objInfo = rep.FindMember(ndencPwd, bFind);
            if (bFind && objInfo.IsObject())
            {
                if (rep.FindMember(ndcipher, sTransfer, &objInfo) && rep.FindMember(ndseq, nValue, &objInfo))
                {
                    if (!authentication(rep, nValue, sTransfer.c_str(), atoi(user_name.c_str()), remoteip))
                        return ;
                }
                else
                {
                    return rep.SetRespond(0, "The request data auth error!");
                }
            }
            else
            {
                return rep.SetRespond(0, "The request data auth error!");
            }
        }

        std::map<std::string, std::string> mapRegion = RsCloud::Instance()->GetRegionMap();
        for (auto iter = mapRegion.begin(); iter != mapRegion.end(); iter++)
        {
            ndRegion.AddValue(iter->first, nValue++);
        }

        if (type == ACTION_RANGE)
        {
            rep.AddMemberRange(ndCloudSwitch);
            rep.AddMemberRange(ndPricacyCaluseSwitch);
            rep.AddMemberRange(ndStatus);
            rep.AddMemberRange(ndCodeLifespan);
            rep.AddMemberRange(ndCodeData);
            rep.AddMemberRange(ndBindEmail);
            rep.AddMemberRange(ndRegion);
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::ConsumerInfoParam_t *pstConsumerInfo = NULL;
            GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);

            rep.AddMember(ndCloudSwitch, pstConsumerInfo->cloud_switch);
            rep.AddMember(ndPricacyCaluseSwitch, pstConsumerInfo->privacy_clause_switch);

            for (auto iter = mapRegion.begin(); iter != mapRegion.end(); iter++)
            {
                if (iter->second == std::string(pstConsumerInfo->country_code))
                {
                    sTransfer = iter->first;
                    rep.AddMember(ndRegion, sTransfer);
                    break;
                }
            }
        }
        else if (type == ACTION_SET)
        {
            ReadOnlyparam_t stReadOnlyParam{};
            pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam);
            httpoptlog::WebEventOptLog optlog(NET_CLT_CLOUDSERVICE, atoi(user_name.c_str()), remoteip,"Cloud Service Save");

            if (((0 == strlen(stReadOnlyParam.CloudId)) || IsInvalidchar(stReadOnlyParam.CloudId, sizeof(stReadOnlyParam.CloudId))) ||
                (((0 == strlen(pIpcJParmManage().getFuncSwitch()->product_code)) ||
                  IsInvalidchar((char *)pIpcJParmManage().getFuncSwitch()->product_code, sizeof(pIpcJParmManage().getFuncSwitch()->product_code))) &&
                 ((0 == strlen(stReadOnlyParam.ProductCode)) ||
                  IsInvalidchar(stReadOnlyParam.ProductCode, sizeof(stReadOnlyParam.ProductCode)))))
            {
                CDEBUG(DBG_COLOR_RED, "CloudId or ProductCode invaild");
                return rep.SetRespond(0, "CloudId or ProductCode invaild", "operation_failed");
            }

            IpcSysJsonPara::ConsumerInfoParam_t stConsumerInfo{}, stConsumerInfoBp{};
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo);
            rs_memcpy_s(&stConsumerInfoBp, sizeof(stConsumerInfoBp), &stConsumerInfo, sizeof(stConsumerInfo));

            if (rep.FindMember(ndCloudSwitch, nValue))
            {
                stConsumerInfo.cloud_switch = nValue;
            }
            else
            {
                return rep.SetRespond(0, "Not found cloud_switch data");
            }

            if (rep.FindMember(ndPricacyCaluseSwitch, nValue))
            {
                stConsumerInfo.privacy_clause_switch = nValue;
            }
            else
            {
                return rep.SetRespond(0, "Not found privacy_clause_switch data");
            }

            if (rep.FindMember(ndRegion, sTransfer))
            {
                auto iter = mapRegion.find(sTransfer);
                if (iter == mapRegion.end())
                {
                    return rep.SetRespond(0, "Region data invaild");
                }

                rs_memset_s(stConsumerInfo.country_code, sizeof(stConsumerInfo.country_code), 0, sizeof(stConsumerInfo.country_code));
                rs_strcpy_s(stConsumerInfo.country_code, sizeof(stConsumerInfo.country_code), iter->second.c_str());
            }
            /* else
            {
                return rep.SetRespond(0, "Not found region data");
            } */

            
            if (strlen(stConsumerInfo.auth_key) == 0)
            {
                std::string sAuthKeyData, sAuthKeyEncodeData;
                sl::crypto::ed25519_signature *pSignature = new sl::crypto::ed25519_signature;
                if (false == pSignature->gen())
                {
                    delete pSignature;
                    CDEBUG(DBG_COLOR_RED, "gen failed");
                    return rep.SetRespond(0, "gen failed", "operation_failed");
                }
                if (false == pSignature->get_raw_private_key(sAuthKeyData))
                {
                    delete pSignature;
                    return rep.SetRespond(0, "get_raw_private_key failed", "operation_failed");
                }

                delete pSignature;
                if (!sl::crypto::base64::encode(sAuthKeyData, sAuthKeyEncodeData))
                {
                    CDEBUG(DBG_COLOR_RED, "encode failed");
                    return rep.SetRespond(0, "encode failed", "operation_failed");
                }

                rs_memset_s(stConsumerInfo.auth_key, sizeof(stConsumerInfo.auth_key), 0, sizeof(stConsumerInfo.auth_key));
                rs_strcpy_s(stConsumerInfo.auth_key, sizeof(stConsumerInfo.auth_key), sAuthKeyEncodeData.c_str());
            }
			
			unsigned int u32CodeLifespan;
            if (memcmp(&stConsumerInfo, &stConsumerInfoBp, sizeof(stConsumerInfo)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, &stConsumerInfoBp, &stConsumerInfo);
            }
            else if (stConsumerInfo.cloud_switch && stConsumerInfo.privacy_clause_switch && RsCloud::Instance()->GetDynamicCodeStatus(u32CodeLifespan) !=RsCloud::DynamicQRCode_S::Bound_E)
            {
                
                if (false == RsCloud::Instance()->CreateDynamicCode())
                {
                    CDEBUG(DBG_COLOR_RED, "CreateDynamicCode failed");
                    return rep.SetRespond(0, "CreateDynamicCode failed", "operation_failed");
                }
            }
        }
        else if (type == ACTION_TEST) 
        {
            const IpcSysJsonPara::ConsumerInfoParam_t *pstConsumerInfo = NULL;
            GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);

            sTransfer = pstConsumerInfo->user_email;
            rep.AddMember(ndBindEmail, sTransfer);

            
            unsigned int u32CodeLifespan = 0;
            int s32CodeStatus = RsCloud::Instance()->GetDynamicCodeStatus(u32CodeLifespan);
            if ((s32CodeStatus == RsCloud::DynamicQRCode_S::Effective_E) &&
                (u32CodeLifespan == 0))
            {
                rep.AddMember(ndStatus, RsCloud::DynamicQRCode_S::Expire_E);
            }
            else
            {
                rep.AddMember(ndStatus, s32CodeStatus);
            }

            if (pstConsumerInfo->cloud_switch && pstConsumerInfo->privacy_clause_switch)
            {
                if ((s32CodeStatus != RsCloud::DynamicQRCode_S::NotActive_E) &&
                         (s32CodeStatus != RsCloud::DynamicQRCode_S::Creating_E) && 
                         (s32CodeStatus != RsCloud::DynamicQRCode_S::Creat_Failed) && s32CodeStatus != RsCloud::DynamicQRCode_S::Bound_E)
                {
                    sTransfer = RsCloud::Instance()->GetDynamicCodeData();
                    rep.AddMember(ndCodeData, sTransfer);
                    rep.AddMember(ndCodeLifespan, u32CodeLifespan);
                }
            }
        }
        else if (type == ACTION_DELETE) 
        {
            httpoptlog::WebEventOptLog optlog(NET_CLT_CLOUDSERVICE, atoi(user_name.c_str()), remoteip,"Cloud Service Unbind");
            const IpcSysJsonPara::ConsumerInfoParam_t *pstConsumerInfo = NULL;
            GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);
            if (0 == strlen(pstConsumerInfo->user_email))
            {
                return rep.SetRespond(0, "Device not bind", "operation_failed");
            }

            RsCloud::Instance()->Stop(true);
        }

        return rep.SetRespond(1);
    }

    void action_rangeCloudService(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_CloudService);
    }

    void action_getCloudService(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_CloudService);
    }

    void action_setCloudService(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_CloudService);
    }

    void action_checkCloudService(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_TEST, AST_CloudService);
    }

    void action_deleteCloudService(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_DELETE, AST_CloudService);
    }
}

#endif