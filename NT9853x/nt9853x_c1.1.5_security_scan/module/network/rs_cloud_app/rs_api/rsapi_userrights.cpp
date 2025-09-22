#include "rsapi_userrights.h"
#include "commonfunc.h"
#include "json_param_manage.h"
#include "rs_cloud.h"
#include <sstream>

namespace rs_api
{
	bool VMSgetLoginInfo(RsApi_HandleInfo_S &stRsApiHandleInfo)
	{

		int s32Value = 0;
        hl::json::document &jdRequestBodyObj = stRsApiHandleInfo.jdRequestBodyObj;
        hl::json::document jdResponseDataObj;
        jdResponseDataObj.SetObject();
        hl::json::document::AllocatorType &jdAllocator = jdResponseDataObj.GetAllocator();

      
        RsApiStringNode ndCloudId("cloud_id", &jdAllocator);
        RsApiStringNode ndUsername("username", &jdAllocator);
        RsApiStringNode ndPasswd("password", &jdAllocator);
        ReadOnlyparam_t stReadOnlyparam;
        if (pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam) != RS_TRUE)
        {
			CDEBUG(DBG_COLOR_RED, "ReadBackupParam error");
		}

		std::string cloudId = stReadOnlyparam.CloudId;

       	ndCloudId.AddMemberToParent(cloudId, jdResponseDataObj);
	   	ndUsername.AddMemberToParent(RsCloud::Instance()->vmsTmpUsename, jdResponseDataObj);
	   	ndPasswd.AddMemberToParent(RsCloud::Instance()->vmsTmpPasswd, jdResponseDataObj);

		RsApiObjectNode ndDevInfo("dev_info", &jdAllocator);
		RsApiStringNode ndProgramVer("program_version", &jdAllocator);
		RsApiStringNode ndCustomCode("custom_code", &jdAllocator);
		RsApiStringNode ndDeviceType("device_type", &jdAllocator);
		RsApiStringNode ndWebVer("web_version", &jdAllocator);

		hl::json::Value jvDevInfoObj(hl::json::kObjectType);

		std::string strAppVersion = pIpcJParmManage().getFuncSwitch()->AppVersion;
		std::string strDate, strProgramVer;
		size_t datePos = strAppVersion.find("-");
		if(datePos != std::string::npos)
		{
			strDate = strAppVersion.substr(datePos + 1);
			std::stringstream ss;
			ss << "VC" << RSIPC_FUNCTION_VERSION << "-" << strDate;
			strProgramVer = ss.str();
		}
		ndProgramVer.AddMemberToParent(strProgramVer, jvDevInfoObj);

		ndCustomCode.AddMemberToParent(GetCustomerCode(0), jvDevInfoObj);
		ndDeviceType.AddMemberToParent("ipc", jvDevInfoObj);
		std::string strWebVer = pIpcJParmManage().getFuncSwitch()->IEVersion;
		ndWebVer.AddMemberToParent(strWebVer, jvDevInfoObj);
		ndDevInfo.AddMemberToParent(jvDevInfoObj, jdResponseDataObj);

		RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, jdResponseDataObj);
		
		return true;
	}
    void RsApiUserRights::ConfigSharedUserRights(const std::string &strUid, const int &s32UserRights, const int s32Chn)
    {
        DEBUG("strUid:%s, s32Chn :%d, s32UserRights :%d, ", strUid.c_str(), s32Chn, s32UserRights);

        const IpcSysJsonPara::ConsumerInfoParam_t* pstConsumerInfo = NULL;
		GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);
        if(0 == strcmp(strUid.c_str(), pstConsumerInfo->user_uid))
        {
            CDEBUG(DBG_COLOR_RED, "strUid:%s is primary user id", strUid.c_str());
            return;
        }
          
        std::map<std::string, std::map<int, int>>::iterator it = m_mapUserRights.find(strUid);
        if(it != m_mapUserRights.end())
        {     
            std::map<int, int>::iterator it_chn = it->second.find(s32Chn);
            if(it_chn != it->second.end())
            {   
                it_chn->second = s32UserRights;      
            }
            else
            {
                it->second.insert(std::make_pair(s32Chn, s32UserRights));
            }
        }
        else
        {
            
            std::map<int, int> tmp_right;
            tmp_right.clear();
            tmp_right.insert(std::make_pair(s32Chn, s32UserRights));

            m_mapUserRights.insert(std::make_pair(strUid, tmp_right));
        }
    }

    
    
    bool RsApiUserRights::CheckUserRights(const std::string &strUid, UserRights_E eUserRights, const int s32Chn)
    {
        CDEBUG(DBG_COLOR_GREEN,"strUid:%s, s32Chn:%d,eUserRights:%d",strUid.c_str(),s32Chn, eUserRights); 
                
        
        const IpcSysJsonPara::ConsumerInfoParam_t* pstConsumerInfo = NULL;
		GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);
        if(0 == strcmp(strUid.c_str(), pstConsumerInfo->user_uid))
        {
            return true;
        }

        std::map<std::string, std::map<int, int>>::iterator it = m_mapUserRights.find(strUid);
        if(it != m_mapUserRights.end())
        {     
            std::map<int, int>::iterator it_chn = it->second.find(s32Chn);
            if(it_chn != it->second.end())
            {  
                CDEBUG(DBG_COLOR_GREEN,"right: %d, result: %d", it_chn->second, CHK_BIT(&it_chn->second, eUserRights));   
                return CHK_BIT(&it_chn->second, eUserRights)? true : false;
            }
            else
            {
                
                CDEBUG(DBG_COLOR_GREEN,"no chn :%d", s32Chn); 
                return false;
            }
        }
        else
        {
            
            CDEBUG(DBG_COLOR_GREEN,"no uid :%s", strUid.c_str()); 
            return false;
        }
        return false;

    }

    
    bool RsApiUserRights::IsPrimaryUser(const std::string &strUid)
    {
        const IpcSysJsonPara::ConsumerInfoParam_t* pstConsumerInfo = NULL;
		GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);
        return strcmp(strUid.c_str(), pstConsumerInfo->user_uid) ? false : true; 
    }
}

