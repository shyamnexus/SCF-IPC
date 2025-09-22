#include <hl/certificate_manager.h>
#include <hl/smart_buffer.h>
#include <hl/json.h>

#include "commonfunc.h"
#include "commontype.h"
#include "usermanage.h"
#include "httpapi_session.h"
#include "limit_count_manager.h"
#include "json_param_manage.h"

#if defined(_SUPPORT_PARAM_COMPRESS_) || defined(_SUPPORT_PARAM_ENCRYPTION_)
#include "json_config_store.h"
#ifdef __cplusplus
extern "C" {
#endif
    extern int compress(unsigned char *dest, unsigned long *destLen, const unsigned char *source, unsigned long sourceLen);
    extern int uncompress(unsigned char *dest, unsigned long *destLen, const unsigned char *source, unsigned long sourceLen);
#ifdef __cplusplus
}
#endif
#endif

namespace app_interface
{
    std::vector<std::string> get_extern_net_interface()
    {
        std::vector<std::string> vstrNetInterface;
        vstrNetInterface.push_back("eth0");
        vstrNetInterface.push_back("lo");
        vstrNetInterface.push_back("ppp0");
#if defined(_SUPPORT_NETWORK_WIFI_) || defined(_SUPPORT_NETWORK_WIFI_56X_)
		#if defined(_SUPPORT_NETWORK_WIFI_56X_)
		if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
		#endif
		{
        	vstrNetInterface.push_back("wlan0");
		}
#endif
        return vstrNetInterface;
    }

    void get_mode(bool& is_regular, bool& is_need_extern_ip, std::string& tls_file_path, std::string& pwd, long& time_offset)
	{
		is_regular = false;			//�Ƿ����ù̶�ca֤��
		tls_file_path = "";			//Ĭ��֤��·��
		is_need_extern_ip = false;	//�Ƿ���Ҫ��ȡ�ⲿip
		pwd = "";					//֤�����룬Ĭ��������
		time_offset = 0;			//Dstʵ��ƫ��ʱ����sΪ��λ
		#if 0 // �������Ҫ����ƫ��������������
		IpcSysJsonPara::DstParam_t stDstParam = {0};
		pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_SYSTEM_DST, &stDstParam);
		if (stDstParam.DstSwitch == 1)
				time_offset = (stDstParam.OffSet + 1) * 3600;
		#endif
	}

	void get_param(param &p)
	{
		HTTP_API_CALL_DBG
		param tpm;		
		IpcSysJsonPara::HttpsFileParam_t stHttpsFileParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS_FILE, stHttpsFileParam);

		if(0 != stHttpsFileParam.bcompress)
		{
			DEBUG("stHttpsFileParam.bcompress(%d) != 1\r\n", stHttpsFileParam.bcompress);
			return;
		}

		DEBUG("https certificate info buffer size: %d", stHttpsFileParam.HttpsFileSize[0]);

		do
		{
			rapidjson::Document tdoc;
			if(tdoc.Parse(stHttpsFileParam.HttpsFile).HasParseError())
			{
				DEBUG("document parse error: %s", stHttpsFileParam.HttpsFile);
				break;
			}

			if(tdoc.HasMember("is_self_signed"))	tpm.is_default = tdoc["is_self_signed"].GetBool();
			if(tdoc.HasMember("ca_key"))	tpm.default_cakey = tdoc["ca_key"].GetString();
			if(tdoc.HasMember("ca_cert"))	tpm.default_cacert = tdoc["ca_cert"].GetString();
			if(tdoc.HasMember("ca_pwd"))	tpm.default_capwd = tdoc["ca_pwd"].GetString();
			if(tdoc.HasMember("selfsign_key"))	tpm.default_key = tdoc["selfsign_key"].GetString();
			if(tdoc.HasMember("selfsign_cert"))	tpm.default_cert = tdoc["selfsign_cert"].GetString();
			if(tdoc.HasMember("selfsign_pwd"))	tpm.default_pwd = tdoc["selfsign_pwd"].GetString();
			if(tdoc.HasMember("user_key"))	tpm.user_key = tdoc["user_key"].GetString();
			if(tdoc.HasMember("user_cert"))	tpm.user_cert = tdoc["user_cert"].GetString();
			if(tdoc.HasMember("user_pwd"))	tpm.user_pwd = tdoc["user_pwd"].GetString();
		}while(0);

		p = tpm;		
	}

	void set_param(const param &p)
	{
		HTTP_API_CALL_DBG
		hl::json::document tdoc;
		rapidjson::Value tval;
		RS_U8 *pParamBuf = NULL;
		int tlen = 0;		

		tval.SetBool(p.is_default);
		tdoc.AddMember("is_self_signed", tval, tdoc.GetAllocator());
		tdoc.AddMember("ca_key", p.default_cakey, tdoc.GetAllocator());
		tdoc.AddMember("ca_cert", p.default_cacert, tdoc.GetAllocator());
		tdoc.AddMember("ca_pwd", p.default_capwd, tdoc.GetAllocator());
		tdoc.AddMember("selfsign_key", p.default_key, tdoc.GetAllocator());
		tdoc.AddMember("selfsign_cert", p.default_cert, tdoc.GetAllocator());
		tdoc.AddMember("selfsign_pwd", p.default_pwd, tdoc.GetAllocator());
		tdoc.AddMember("user_key", p.user_key, tdoc.GetAllocator());
		tdoc.AddMember("user_cert", p.user_cert, tdoc.GetAllocator());
		tdoc.AddMember("user_pwd", p.user_pwd, tdoc.GetAllocator());

		rapidjson::StringBuffer sb;
		rapidjson::Writer<rapidjson::StringBuffer> writer(sb);
		tdoc.Accept(writer);

		tlen = strlen(sb.GetString());		
		do
		{
			DEBUG("https certificate info : %d !", tlen);	
		    if(tlen>= HttpsCertInfoMax)
		    {
		    	DEBUG("https certificate handle failure: tlen(%d)>=HttpsCertInfoMax(%d)!!!",
						(int)tlen, HttpsCertInfoMax);
		    	break;
		    }

			IpcSysJsonPara::HttpsFileParam_t stHttpsFileParam;
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS_FILE, stHttpsFileParam);

			stHttpsFileParam.bcompress = 0;
			stHttpsFileParam.HttpsFileSize[0] = (RS_S32)tlen;
			stHttpsFileParam.HttpsFileSize[1] = (RS_S32)tlen; 
			rs_memcpy_s(stHttpsFileParam.HttpsFile, sizeof(stHttpsFileParam.HttpsFile), (RS_S8 *)sb.GetString(), sizeof(stHttpsFileParam.HttpsFile));
					
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS_FILE, stHttpsFileParam, true);	
		}while(0);

		delete []pParamBuf;
	}

	void session_login(const std::string &user_id, const std::string &session_id)
	{
		DEBUG("user_id=%s, session_id=%s\r\n", user_id.c_str(), session_id.c_str());
	}

	void session_login(const web::login::user_info& uinfo)
	{
		HTTP_API_CALL_DBG
		DEBUG("user_id(%s), peer_ip(%s), session_id(%s), token(%s), is_https(%s),register_uid(%s)", 
				uinfo.user_id.c_str(), uinfo.peer_ip.c_str(),
				uinfo.sesseion_id.c_str(), uinfo.token.c_str(), 
				uinfo.is_https?"true":"false",uinfo.register_uid.c_str());
		if(!uinfo.sesseion_id.empty())
        {
            SessionInfo_t tmpssInfo;
			tmpssInfo.f_nvrdev = LoginUserInfo::instance().ChkDevicetype(uinfo.body) ? true : false;
	        pSessionManage()->sessionLogin(atoi(uinfo.user_id.c_str()), uinfo.sesseion_id, &tmpssInfo);
        }
		LoginUserInfo::instance().AddUserInfo(uinfo);
	}

	namespace upgrade
    {
        void* begin(const std::string& token, size_t size, const std::string& user_id, const std::string& remote_ip, std::string& error_code)
        {
            return HttpUpgrade::instance().begin(token, size, user_id, remote_ip, error_code);
        }

		void* begin_onvif(const std::string& token, size_t size, const std::string& user_id, const std::string& remote_ip, std::string& error_code)
		{
			return HttpUpgrade::instance().begin_onvif(token, size, user_id, remote_ip, error_code);
		}

        void end(void* p, const std::string& user_id, const std::string& remote_ip, std::string& error_code)
        {
            HttpUpgrade::instance().end(p, user_id, remote_ip, error_code);
        }
		
		void end_onvif(void* p, const std::string& user_id, const std::string& remote_ip, std::string& error_code)
        {
            HttpUpgrade::instance().end_onvif(p, user_id, remote_ip, error_code);
        }

	#ifdef _SUPPORT_COMPONENT_UPGRADE_
		void* begin_component(const std::string& token, size_t size, const std::string& user_id, const std::string& remote_ip, std::string& error_code)
		{
			return HttpUpgrade::instance().begin_component(token, size, user_id, remote_ip, error_code);
		}
		
		void end_component(void* p, const std::string& user_id, const std::string& remote_ip, std::string& error_code)
		{
			HttpUpgrade::instance().end_component(p, user_id, remote_ip, error_code);
		}
	#endif
    }
} 

