
#include "rs_cloud.h"
#include "systimemanage.h"
#include "service.h"
#include "timerpool.h"
#include "commonfunc.h"
#include "rs_limit_info.h"
#include "commondebug.h"
#include "rs_securec.h"
#include <hl/json.h>
#include "json_param_manage.h"
#include <curl/curl.h>
#include <boost/format.hpp>
#include <iostream>
#include <fstream>
#include <string>
#include <sstream>


RsLimitInfoManage::RsLimitInfoManage()
{
    m_subscrition = 0;
    mLimitParam.m_frequency = 3;
    mLimitParam.m_interval = 1;
    for(int chn=0; chn < MAX_CHN_NUM; chn++)
    {
        mLimitParam.m_msgcount[chn] = 1000;
        mLimitParam.m_pushmsg[chn] = 1000;
        mLimitParam.m_msgpiccount[chn] = 500;
        mLimitParam.m_pushmsgpic[chn] = 500;
    }
    mLimitParam.m_sharedUser = 6;
    mLimitParam.m_sessionTime = 10;
    mLimitParam.m_retention = 7;
    mfrequencyday = 0;
    m_CheckThreadId = -1;
    m_ThreadRun = false;
    m_isThreadExist = false;
}
RsLimitInfoManage::~RsLimitInfoManage()
{

}

unsigned int RsLimitInfoManage::GetInfoFileCb(char *ptr, unsigned int size, unsigned int nmemb, void *userdata)
{
    ((std::string*)userdata)->append(ptr, size * nmemb);  
    return size * nmemb;  
}

bool RsLimitInfoManage::requestLimitInfo(std::string &strInfo)
{
	std::string reqUrl;
	std::string strInfoData;

	
	std::string customerCode = GetCustomerCode(1);
    const IpcSysJsonPara::ConsumerInfoParam_t *pstConsumerInfo = NULL;
    GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);

    //reqUrl = boost::str(boost::format("https://s3.ap-northeast-1.amazonaws.com/infocs.cybeyepro.com/ipc/CloudPush/a06-normal/CH122Nx_F128M_768/CloudPushLimit.json"));
	reqUrl = boost::str(boost::format("https://info%1%.%2%/ipc/falcon-cloud/%3%/%4%/CloudConfigSync.json") \
                                %pstConsumerInfo->area_code\
                                % pIpcJParmManage().getFuncSwitch()->cloud_server_domain\
								% customerCode \
								% pIpcJParmManage().getFuncSwitch()->cloud_ota_dirname);
	CDEBUG(DBG_COLOR_RED, " reqUrl:%s ", reqUrl.c_str());

	CURL *pCurl = curl_easy_init();
	if(NULL == pCurl)
	{		
		DEBUG("curl_easy_init() called failed!\r\n");
		return false;
	}

	curl_easy_setopt(pCurl, CURLOPT_URL, reqUrl.c_str());           
	curl_easy_setopt(pCurl, CURLOPT_WRITEFUNCTION, GetInfoFileCb);  
	curl_easy_setopt(pCurl, CURLOPT_WRITEDATA, &strInfoData);       
	curl_easy_setopt(pCurl, CURLOPT_VERBOSE, 0L);
	curl_easy_setopt(pCurl, CURLOPT_NOSIGNAL, 1L);                  
	curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYPEER, 0L);            
	curl_easy_setopt(pCurl, CURLOPT_TIMEOUT, 30L);                  
	curl_easy_setopt(pCurl, CURLOPT_CONNECTTIMEOUT, 15L);           

	CURLcode CurlCode = curl_easy_perform(pCurl);
	CDEBUG(DBG_COLOR_RED, "curl_easy_perform  CurlCode = %d", CurlCode);
	if (CURLE_OK != CurlCode)
	{
		DEBUG("curl_easy_perform(%s) curlCode(%d) called failed: %s\r\n", 
					reqUrl.c_str(), (int)CurlCode, curl_easy_strerror(CurlCode));
		curl_easy_cleanup(pCurl);		
		return false;
	}

	if (strInfoData.empty())
	{
		CDEBUG(DBG_COLOR_RED, "strInfoData is empty");
		curl_easy_cleanup(pCurl);
		return false;
	}
	curl_easy_cleanup(pCurl);

	
    {
        strInfo = strInfoData;
        CDEBUG(DBG_COLOR_CYAN, "strInfoData:%s", strInfoData.c_str());
    }

	return true;
}

std::string RsLimitInfoManage::GetDefaultconfigfile()
{
    std::string sdefaultdata;
    std::ifstream file("/mnt/CloudConfigSync.json");
    if (file.is_open())
    {
        std::ostringstream os;
        char ch;
        while(os && file.get(ch))
        {
            os.put(ch);
        }

        sdefaultdata = os.str();
        CDEBUG(DBG_COLOR_RED, "CloudConfigSync.json data:[%s]",sdefaultdata.c_str());
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "Open /mnt/CloudConfigSync.json failed");
    }
    return sdefaultdata;
}
void RsLimitInfoManage::GetLimitInfoFromServer()
{
	std::string strLimitInfo;
    RSLimitParam Glimitparam,GlimitparamBP;
    GetLimiInfoParam(Glimitparam );
    rs_memcpy_s(&GlimitparamBP,sizeof(GlimitparamBP), &Glimitparam,sizeof(Glimitparam));
    if(requestLimitInfo(strLimitInfo))
    {
        Glimitparam = AnalysisLimitInfo(strLimitInfo);
        if(memcmp(&Glimitparam,&GlimitparamBP,sizeof(Glimitparam)))
        {
            SetLimitInfo(Glimitparam);
            UploadDefault();
        }
    }
	else
    {
        for(int i=0;i <3;i++) 
        {
            sleep(1);
            if(requestLimitInfo(strLimitInfo))
            {
                Glimitparam = AnalysisLimitInfo(strLimitInfo);
                if(memcmp(&Glimitparam,&GlimitparamBP,sizeof(Glimitparam)))
                {
                    SetLimitInfo(Glimitparam);
                    UploadDefault();
                }
                break;
            }
            else
            {
                DEBUG("Failed to get configuration file!!!!");
                if(i==2) 
                {
                    Glimitparam = AnalysisLimitInfo(strLimitInfo);
                    if(memcmp(&Glimitparam,&GlimitparamBP,sizeof(Glimitparam)))
                    {
                        SetLimitInfo(Glimitparam);
                        UploadDefault();
                    }
                }
            } 
        }
    }
}

RsLimitInfoManage::RSLimitParam RsLimitInfoManage::AnalysisLimitInfo(const std::string serverbody)
{
    RSLimitParam Alimitparam;
    GetLimiInfoParam(Alimitparam);
    hl::json::document jdRequestDataObj;
    jdRequestDataObj.Parse(serverbody.c_str());

    if(jdRequestDataObj.HasMember("frequency") && jdRequestDataObj.HasMember("defaults")) 
    {
        DEBUG("The configuration file on the server!!!!");
        
        if(jdRequestDataObj.HasMember("frequency") && jdRequestDataObj["frequency"].IsInt())
        {
            Alimitparam.m_frequency = jdRequestDataObj["frequency"].GetInt();
        }

        if (jdRequestDataObj.HasMember("defaults") && jdRequestDataObj["defaults"].IsObject())
        {
            const hl::json::Value &jvdefaultsobj = jdRequestDataObj["defaults"];

            if (jvdefaultsobj.HasMember("app") && jvdefaultsobj["app"].IsObject())
            {
                const hl::json::Value &jvAppObj = jvdefaultsobj["app"];
                if (jvAppObj.HasMember("sharedUser") && jvAppObj["sharedUser"].IsInt())
                {
                    Alimitparam.m_sharedUser = jvAppObj["sharedUser"].GetInt();
                }
                
                if (jvAppObj.HasMember("sessionTime") && jvAppObj["sessionTime"].IsInt())
                {
                    Alimitparam.m_sessionTime = jvAppObj["sessionTime"].GetInt();
                }
            }

            if(jvdefaultsobj.HasMember("notification") && jvdefaultsobj["notification"].IsObject())
            {
                const hl::json::Value &jvnotificationobj = jvdefaultsobj["notification"];

                if(jvnotificationobj.HasMember("interval") && jvnotificationobj["interval"].IsInt())
                {
                    Alimitparam.m_interval = jvnotificationobj["interval"].GetInt();
                }
                if(jvnotificationobj.HasMember("max") && jvnotificationobj["interval"].IsInt())
                {
                    for(int chn=0; chn < MAX_CHN_NUM; chn++)
                    {
                        Alimitparam.m_msgcount[chn] = jvnotificationobj["max"].GetInt();
                        Alimitparam.m_pushmsg[chn] = jvnotificationobj["max"].GetInt();
                    }
                }
                if(jvnotificationobj.HasMember("attachment") && jvnotificationobj["attachment"].IsObject())
                {
                    const hl::json::Value &jvattachmentobj = jvnotificationobj["attachment"];

                    if(jvattachmentobj.HasMember("max") && jvattachmentobj["max"].IsInt())
                    {
                        for(int chn=0; chn < MAX_CHN_NUM; chn++)
                        {
                            Alimitparam.m_msgpiccount[chn] = jvattachmentobj["max"].GetInt();
                            Alimitparam.m_pushmsgpic[chn] = jvattachmentobj["max"].GetInt();
                        }
                    }
                }                    
            } 

            if(jvdefaultsobj.HasMember("event") && jvdefaultsobj["event"].IsObject())      
            {
                const hl::json::Value &jvEventObj = jvdefaultsobj["event"];
                if (jvEventObj.HasMember("retention") && jvEventObj["retention"].IsInt())
                {
                    Alimitparam.m_retention = jvEventObj["retention"].GetInt();
                }
            }
        }
    }
    else 
    {
        DEBUG("The configuration file on the local!!!!");
        std::string strdefaultparam;
        strdefaultparam = GetDefaultconfigfile();
        hl::json::document jdDefaultObj;
        jdDefaultObj.Parse(strdefaultparam.c_str());
        
        if(jdDefaultObj.HasMember("frequency") && jdDefaultObj["frequency"].IsInt())
        {
            Alimitparam.m_frequency = jdDefaultObj["frequency"].GetInt();
        }

        if (jdDefaultObj.HasMember("defaults") && jdDefaultObj["defaults"].IsObject())
        {
            const hl::json::Value &jvdefaultsobj = jdDefaultObj["defaults"];

            if (jvdefaultsobj.HasMember("app") && jvdefaultsobj["app"].IsObject())
            {
                const hl::json::Value &jvAppObj = jvdefaultsobj["app"];
                if (jvAppObj.HasMember("sharedUser") && jvAppObj["sharedUser"].IsInt())
                {
                    Alimitparam.m_sharedUser = jvAppObj["sharedUser"].GetInt();
                }
                
                if (jvAppObj.HasMember("sessionTime") && jvAppObj["sessionTime"].IsInt())
                {
                    Alimitparam.m_sessionTime = jvAppObj["sessionTime"].GetInt();
                }
            }

            if(jvdefaultsobj.HasMember("notification") && jvdefaultsobj["notification"].IsObject())
            {
                const hl::json::Value &jvnotificationobj = jvdefaultsobj["notification"];

                if(jvnotificationobj.HasMember("interval") && jvnotificationobj["interval"].IsInt())
                {
                    Alimitparam.m_interval = jvnotificationobj["interval"].GetInt();
                }
                if(jvnotificationobj.HasMember("max") && jvnotificationobj["interval"].IsInt())
                {
                    for(int chn=0; chn < MAX_CHN_NUM; chn++)
                    {
                        Alimitparam.m_msgcount[chn] = jvnotificationobj["max"].GetInt();
                        Alimitparam.m_pushmsg[chn] = jvnotificationobj["max"].GetInt();
                    }
                }
                if(jvnotificationobj.HasMember("attachment") && jvnotificationobj["attachment"].IsObject())
                {
                    const hl::json::Value &jvattachmentobj = jvnotificationobj["attachment"];

                    if(jvattachmentobj.HasMember("max") && jvattachmentobj["max"].IsInt())
                    {
                        for(int chn=0; chn < MAX_CHN_NUM; chn++)
                        {
                            Alimitparam.m_msgpiccount[chn] = jvattachmentobj["max"].GetInt();
                            Alimitparam.m_pushmsgpic[chn] = jvattachmentobj["max"].GetInt();
                        }
                    }
                }                    
            } 

            if(jvdefaultsobj.HasMember("event") && jvdefaultsobj["event"].IsObject())      
            {
                const hl::json::Value &jvEventObj = jvdefaultsobj["event"];
                if (jvEventObj.HasMember("retention") && jvEventObj["retention"].IsInt())
                {
                    Alimitparam.m_retention = jvEventObj["retention"].GetInt();
                }
            }
        }
    }
    return Alimitparam;
}

void RsLimitInfoManage::SetLimitInfo(const RsLimitInfoManage::RSLimitParam& slimitinfo)
{
    modCommon::AutoLock aclok(_LimitMutx);
    rs_memcpy_s(&mLimitParam,sizeof(mLimitParam), &slimitinfo,sizeof(slimitinfo));
}

void RsLimitInfoManage::GetLimiInfoParam(RsLimitInfoManage::RSLimitParam& glimitinfo)
{
    modCommon::AutoLock aclok(_LimitMutx);
    rs_memcpy_s(&glimitinfo,sizeof(glimitinfo), &mLimitParam,sizeof(mLimitParam));
}

int RsLimitInfoManage::GetSessionTime()
{
    modCommon::AutoLock aclok(_LimitMutx);
    return mLimitParam.m_sessionTime;
}

int RsLimitInfoManage::GetSharedUser()
{
    modCommon::AutoLock aclok(_LimitMutx);
    return mLimitParam.m_sharedUser;
}

int RsLimitInfoManage::GetRetention()
{
    modCommon::AutoLock aclok(_LimitMutx);
    return mLimitParam.m_retention;
}

int RsLimitInfoManage::GetFrequency()
{
    modCommon::AutoLock aclok(_LimitMutx);
    return mLimitParam.m_frequency;
}

int RsLimitInfoManage::GetInterval()
{
    modCommon::AutoLock aclok(_LimitMutx);
    return mLimitParam.m_interval;
}
void RsLimitInfoManage::UpdatePicCount()
{
    IpcSysJsonPara::ConsumerInfoParam_t stConsumerInfo{};
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stConsumerInfo.pushed_images_count[chn] = 0;
        stConsumerInfo.sent_images_count[chn] = 0;
        stConsumerInfo.sent_msg_count[chn] = 0;
        stConsumerInfo.pushed_msg_count[chn] = 0;
    }
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo, true);
}

void RsLimitInfoManage::UploadDefault()
{
    std::shared_ptr<std::string> pstrMsgData(std::make_shared<std::string>());
    hl::json::document jdSubscriptionObj;
    jdSubscriptionObj.SetObject();
    jdSubscriptionObj.AddMember("sharedUser", RsLimitInfoManage::Instance()->GetSharedUser(), jdSubscriptionObj.GetAllocator());
    jdSubscriptionObj.AddMember("sessionTime", RsLimitInfoManage::Instance()->GetSessionTime(), jdSubscriptionObj.GetAllocator());
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    jdSubscriptionObj.Accept(writer);
    pstrMsgData->append(buffer.GetString(), buffer.GetSize());
    std::string tmp = buffer.GetString();
    const std::function<void(bool)> cb = std::bind(&RsLimitInfoManage::PushSubMsgResultCb, this, std::placeholders::_1);
    cloud_pro::send_request("/dev/upload_dev_default_value", pstrMsgData, 15, 25, cb);
}

void RsLimitInfoManage::PushSubMsgResultCb(bool bResult)
{
    DEBUG("bResult = %d", bResult);
}

void RsLimitInfoManage::CheckUpdateConfig()
{
    if (m_isThreadExist)
    {
        
        CDEBUG(DBG_COLOR_RED, "The detection thread already exists");
        return ;
    }

    m_ThreadRun = true;
    m_CheckThreadId = CreateNormalThread(CheckThread, this);
    CDEBUG(DBG_COLOR_RED, "Thread created successfully:[%d]",m_CheckThreadId);
    if (m_CheckThreadId < 0)
    {
        CDEBUG(DBG_COLOR_RED, "CreateDetachedThread CheckThread failed");
        return ;
    }
    m_isThreadExist = true;
}

void *RsLimitInfoManage::CheckThread(void *pParam)
{
    RsLimitInfoManage*pManage = (RsLimitInfoManage*)pParam;
    int sleeptime = 0;
    int firstFrequency = 1;
    while(pManage->m_ThreadRun)
    {
        if(pManage->m_subscrition == 1)
        {
            if((pManage->GetFrequencyDay() > pManage->GetFrequency()) || (firstFrequency == 1)) 
            {
                pManage->GetLimitInfoFromServer();
                pManage->SetFrequencyDay(0); 
                firstFrequency = 0;
            }
        }
        sleep(1);
    }
    return NULL;
}

bool RsLimitInfoManage::MsgSaveFlash(int Msgnum,int chn)
{
    modCommon::AutoLock aclok(_LimitMutx);
    if(mLimitParam.m_msgcount[chn] != MaxLimitNum && mLimitParam.m_msgpiccount[chn] != MaxLimitNum)
    {
        if((Msgnum <= mLimitParam.m_msgcount[chn]) && (Msgnum%200 == 0))
            return true;
    }
    else if(mLimitParam.m_msgcount[chn] != MaxLimitNum && mLimitParam.m_msgpiccount[chn] == MaxLimitNum)
    {
        if((Msgnum <= mLimitParam.m_msgcount[chn]) && (Msgnum%200 == 0))
            return true;
    }
    else if(mLimitParam.m_msgcount[chn] == MaxLimitNum && mLimitParam.m_msgpiccount[chn] != MaxLimitNum)
    {
        if((Msgnum <= mLimitParam.m_msgpiccount[chn]) && (Msgnum%200 == 0))
            return true;
    }
    return false;
}