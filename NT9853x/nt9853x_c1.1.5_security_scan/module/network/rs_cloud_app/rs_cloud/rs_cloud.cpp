#include "rs_cloud.h"
#include "rsapi_manage.h"
#include "rsapi_userrights.h"
#include "rs_msg_push.h"
#include <sl/crypto/base64.h>
#include <src/format.cc>
#include <boost/format.hpp>
#include "timerpool.h"
#include "lightsiren_manager.h"
#include "hddmanage.h"
#ifdef SECURE_RSBUFFER
#include "streamcipher.h"
#endif
#include "mainthread.h"
#ifdef _SUPPORT_INT_V3_
#include "intelligent.h"
#endif
#include "json_param_manage.h"
#include <fstream>
#include "online_upgrade.h"
#include "upgrade.h"
#include "systimemanage.h"
#ifdef _SUPPORT_SYSTEM_LULLABY_
#include "lullabymanage.h"
#endif
#ifdef _SUPPORT_DEVICE_LEDSTATUS_
#include "ledmanage.h"
#endif
#ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_
#include "voicebroadcast.h"
#endif
#include "rs_scene_manage.h"
#include "NewEventAlarm.h"
#ifdef _SUPPORT_NETWORK_WIFI_56X_
#include "wifimanage.h"
#endif
#include "disarmmanage.h"
#include "alarmio.h"
#include "product_category_manage.h"

#include "rs_limit_info.h"
#include <random>
#include "gzipcompress.h"


int RsCloud::DynamicQRCode_S::GetCodeStatus(unsigned int &u32CodeLifespan)
{
    u32CodeLifespan = _u32CodeLifespan;
    return _eCOdeStatus;
}


std::string RsCloud::DynamicQRCode_S::GetCodeData()
{
    std::string strcode;
    if(!_mapCodeData["R"].empty())
    {
        strcode += std::string("R:") + _mapCodeData["R"].c_str();
        strcode += std::string(";");
    }
    if(!_mapCodeData["G"].empty())
    {
        strcode += std::string("G:") + _mapCodeData["G"].c_str();
        strcode += std::string(";");
    }
    if(!_mapCodeData["D"].empty())
    {
        strcode += std::string("D:") + _mapCodeData["D"].c_str();
        strcode += std::string(";");
    }
    if(!_mapCodeData["M"].empty())
    {
        strcode += std::string("M:") + _mapCodeData["M"].c_str();
        strcode += std::string(";");
    }
    if(!_mapCodeData["C"].empty())
    {
        strcode += std::string("C:") + _mapCodeData["C"].c_str();
        strcode += std::string(";");
    }
    if(!_mapCodeData["P"].empty())
    {
        strcode += std::string("P:") + _mapCodeData["P"].c_str();
        strcode += std::string(";");
    }

    return strcode;
}


std::string RsCloud::DynamicQRCode_S::GetCodeAndP2pidData()
{
    std::string strcode;
    if(!_mapCodeData["R"].empty())
    {
        strcode += std::string("R:") + _mapCodeData["R"].c_str();
        strcode += std::string(";");
    }
    if(!_mapCodeData["M"].empty())
    {
        strcode += std::string("M:") + _mapCodeData["M"].c_str();
        strcode += std::string(";");
    }
    if(!_mapCodeData["C"].empty())
    {
        strcode += std::string("C:") + _mapCodeData["C"].c_str();
        strcode += std::string(";");
    }
    if(!_mapCodeData["P"].empty())
    {
        strcode += std::string("P:") + _mapCodeData["P"].c_str();
        strcode += std::string(";");
    }

    return strcode;
}


bool RsCloud::DynamicQRCode_S::Create()
{
    if (_eCOdeStatus == Bound_E)
    {
        CDEBUG(DBG_COLOR_RED, "Device bound");
        return false;
    }
    else if (_mapCodeData["M"].empty() || _mapCodeData["C"].empty())
    {
        CDEBUG(DBG_COLOR_RED, "Param is empty, product code:%s, cloud id:%s",
               _mapCodeData["M"].c_str(), _mapCodeData["C"].c_str());
        return false;
    }

    _eCOdeStatus = Creating_E;
    _u32CodeLifespan = 0;

    char s8RandCode[8]{};
    rs_sprintf_s(s8RandCode, sizeof(s8RandCode), "%06d", dis(gen));
    _mapCodeData["D"] = s8RandCode;

    
    const IpcSysJsonPara::ConsumerInfoParam_t *pstConsumerInfo = NULL;
    GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);
    _mapCodeData["G"] = pstConsumerInfo->country_code;

    DEBUG("s8RandCode:%s, country_code:%s", s8RandCode, pstConsumerInfo->country_code);

    bool bstart = RsCloud::Instance()->Start(true, true);
    if(bstart)
    {
        RsCloud::Instance()->SetPrepareAdd(true);
        if (RsCloud::Instance()->GetTimeoutID())
            TimerPool::killTimer(RsCloud::Instance()->GetTimeoutID());

        timer_id tmp_TimeoutTimer = TimerPool::singleShot(45000, std::bind(&RsCloud::QRCodeRequestTimeout, RsCloud::Instance()));
        RsCloud::Instance()->SetTimeoutID(tmp_TimeoutTimer);
    }

    return bstart;
}


void RsCloud::DynamicQRCode_S::CreateFinish()
{
    if (_eCOdeStatus != Effective_E)
    {
        _u32CodeLifespan = 300;
        _eCOdeStatus = Effective_E;
        DEBUG("ok");
    }
}


void RsCloud::DynamicQRCode_S::Expire()
{
    _eCOdeStatus = Expire_E;
    _u32CodeLifespan = 0;
    DEBUG("ok");
}


void RsCloud::DynamicQRCode_S::Bound()
{
    _eCOdeStatus = Bound_E;
    _u32CodeLifespan = 0;
    DEBUG("ok");
}


void RsCloud::DynamicQRCode_S::UnBound()
{
    _eCOdeStatus = NotActive_E;
    DEBUG("ok");
}


void RsCloud::DynamicQRCode_S::CreateTimeOut()
{
    _eCOdeStatus = Creat_Failed;
    DEBUG("ok");
}

RsCloud::DynamicQRCode_S::DynamicQRCode_S()
{
    _u32CodeLifespan = 0;
    _u64ThreadId = 0;

    const IpcSysJsonPara::ConsumerInfoParam_t *pstConsumerInfo = NULL;
    GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);
    if (strlen(pstConsumerInfo->user_email))
    {
        _eCOdeStatus = Bound_E;
    }
    else
    {
        _eCOdeStatus = NotActive_E;
    }

    ReadOnlyparam_t stReadOnlyParam{};
    pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam);
#ifdef _SUPPORT_NETWORK_P2PPUSH_
    IpcSysJsonPara::P2PParam_t *pstP2PParam = NULL;
    GetStructPtrM(pstP2PParam, IpcSysJsonPara::P2PParam_t, IpcSysJsonPara::TYPE_NETWORK_P2P);
    std::string sP2PId = pstP2PParam->Uid;
    if (P2P_RST_TUTK == MainThread::Instance()->GetP2pType(pstP2PParam))
    {
        sP2PId = sP2PId.substr(3); 
    }
#ifdef _SUPPORT_RSP2P_
    char iotidstr[128] = {0};
    rs_strncpy_s(iotidstr, sizeof(iotidstr), (char *)stReadOnlyParam.rsIotId, sizeof(stReadOnlyParam.rsIotId));
    if (false == IsInvalidchar(iotidstr, sizeof(iotidstr)) && strlen(iotidstr) > 10)
    {
        sP2PId = (char *)stReadOnlyParam.rsIotId;
    }
#endif
#endif

    
    _mapCodeData["R"] = GetCustomerCode(2);
    _mapCodeData["G"] = "";
    _mapCodeData["D"] = "";
#ifdef _SUPPORT_NETWORK_P2PPUSH_
    _mapCodeData["P"] = sP2PId;
#endif
    _mapCodeData["C"] = IsInvalidchar(stReadOnlyParam.CloudId, sizeof(stReadOnlyParam.CloudId)) ? "" : stReadOnlyParam.CloudId;
    _mapCodeData["M"] = strlen(pIpcJParmManage().getFuncSwitch()->product_code) > 0 ? pIpcJParmManage().getFuncSwitch()->product_code : "";

    _u64ThreadId = CreateDetachedThread(&DynamicQRCodeThread, this);
    if (_u64ThreadId < 0)
    {
        CDEBUG(DBG_COLOR_RED, "Create DynamicQRCodeThread failed");
    }
}

RsCloud::DynamicQRCode_S::~DynamicQRCode_S()
{
    CancelThread(_u64ThreadId);
    Expire();
}

void *RsCloud::DynamicQRCode_S::DynamicQRCodeThread(void *p)
{
    prctl(PR_SET_NAME, (unsigned long)"DynamicQRCodeThread", 0, 0, 0);

    DynamicQRCode_S *pstDynamicQRCode = (DynamicQRCode_S *)p;

    while (1)
    {
        const IpcSysJsonPara::ConsumerInfoParam_t *pstConsumerInfo = NULL;
        GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);

        if ((pstDynamicQRCode->_eCOdeStatus != Bound_E) &&
            strlen(pstConsumerInfo->user_email))
        {
            pstDynamicQRCode->Bound();
        }
        else if ((pstDynamicQRCode->_eCOdeStatus == Effective_E) &&
                 (pstDynamicQRCode->_u32CodeLifespan > 0) &&
                 (pstDynamicQRCode->_u32CodeLifespan-- == 0))
        {
            pstDynamicQRCode->Expire();
        }

        sleep(1);
    }

    return NULL;
}

RsCloud::RsCloud()
{
    mTimeoutTimer = 0;
    m_bPrepareAdd = false;
    m_u8ConnectState = INVAILD_STATE;
    m_bFirstOnlineFlag = true;
#ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_
    m_u8OnlineVoiceBroadcast = 0;
#endif
    std::ifstream file("/mnt/cloud_region.json");
    if (file.is_open())
    {
        ostringstream os;
        char ch;
        while(os && file.get(ch))
        {
            os.put(ch);
        }

        std::string sAllData = os.str();

        hl::json::document jdRegionArr;
        jdRegionArr.Parse(sAllData.c_str());
        if (jdRegionArr.IsArray())
        {
            for (int i = 0; i < jdRegionArr.Size(); i++)
            {
                const hl::json::Value &jvRegionItemObj = jdRegionArr[i];

                if (jvRegionItemObj.HasMember("region_name") && jvRegionItemObj["region_name"].IsString() &&
                    jvRegionItemObj.HasMember("country_code") && jvRegionItemObj["country_code"].IsString())
                {
                    std::string sRegion = jvRegionItemObj["region_name"].GetString();
                    std::string sCountryCode = jvRegionItemObj["country_code"].GetString();
                    m_mapRegion[sRegion] = sCountryCode;
                }
            }

            DEBUG("m_mapRegion.size() = %d", m_mapRegion.size());
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "jdRegionArr is not array");
        }
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "Open /mnt/cloud_region.json failed");
    }
}

RsCloud::~RsCloud()
{
}

unsigned char RsCloud::GetConnectState()
{
    RsMuteLock::RsObjLock lock(m_ConnectStateLock);
    return m_u8ConnectState;
}

int RsCloud::GetDynamicCodeStatus(unsigned int &u32CodeLifespan)
{
    RsMuteLock::RsObjLock lock(m_DynamicQRCodeLock);
    return m_stDynamicQRCode.GetCodeStatus(u32CodeLifespan);
}

std::string RsCloud::GetDynamicCodeData()
{
    RsMuteLock::RsObjLock lock(m_DynamicQRCodeLock);
    return m_stDynamicQRCode.GetCodeData();
}

std::string RsCloud::GetDynamicCodeAndP2pidData()
{
    RsMuteLock::RsObjLock lock(m_DynamicQRCodeLock);
    return m_stDynamicQRCode.GetCodeAndP2pidData();
}

bool RsCloud::CreateDynamicCode()
{
    RsMuteLock::RsObjLock lock(m_DynamicQRCodeLock);
    return m_stDynamicQRCode.Create();
}
 bool RsCloud::Start(bool bAuthAdd, bool bDynamicQRCodeAdd)
{
	
	if(PC_STATE_UNBURNED == ProductCategoryManage::Instance()->GetProductCategoryState())
	{
		CDEBUG(DBG_COLOR_RED, "Start cloud failed![ No customer code ]");
		return false;
	}

    m_bPrepareAdd = false;
    const IpcSysJsonPara::ConsumerInfoParam_t *pstConsumerInfo = NULL;
    GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);

    if ((pstConsumerInfo->cloud_switch == 0) || (pstConsumerInfo->privacy_clause_switch == 0))
    {
        CDEBUG(DBG_COLOR_RED, "cloud_switch = %d, privacy_clause_switch = %d",
               pstConsumerInfo->cloud_switch, pstConsumerInfo->privacy_clause_switch);
        return false;
    }

    DEBUG("bAuthAdd = %d, bDynamicQRCodeAdd = %d", bAuthAdd, bDynamicQRCodeAdd);

    ReadOnlyparam_t stReadOnlyParam{};
    pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam);

    
    cloud_pro::param_info stCloudInfo{};
    stCloudInfo.max_punch_fds_num = 1; 
    stCloudInfo.cloud_id = stReadOnlyParam.CloudId;
    stCloudInfo.cloud_id_secret = stReadOnlyParam.CloudIdSecret;
    std::string strAuthKey = pstConsumerInfo->auth_key;
    if (!sl::crypto::base64::decode(strAuthKey, stCloudInfo.key))
    {
        CDEBUG(DBG_COLOR_RED, "decode failed");
        return false;
    }

    if (bDynamicQRCodeAdd)
    {
        stCloudInfo.is_new_add = true;
        stCloudInfo.code = m_stDynamicQRCode.GetRandCode();
        stCloudInfo.new_add_timeout = 300;
        stCloudInfo.did_cb = std::bind(&RsCloud::DynamicQRCodeOnlineCb, this, std::placeholders::_1, std::placeholders::_2,
                                       std::placeholders::_3, std::placeholders::_4);
    }
    else
    {
        stCloudInfo.did = pstConsumerInfo->user_did;
        stCloudInfo.uid = bAuthAdd ? pstConsumerInfo->user_uid : "";
    }

    stCloudInfo.country_code = pstConsumerInfo->country_code;
    stCloudInfo.server_domain = std::string(".") + pIpcJParmManage().getFuncSwitch()->cloud_server_domain;
    stCloudInfo.server_port = pstConsumerInfo->server_port;
    stCloudInfo.customer_id = GetCustomerCode(0);
    stCloudInfo.info_json = pstConsumerInfo->country_code_list;
    stCloudInfo.is_nch = (GetMaxChnNum() > 1) ? true : false;

    if ((bAuthAdd == false) && (bDynamicQRCodeAdd == false))
    {
        std::vector<std::pair<std::string, unsigned short>> vIpList;
        for (int i = 0; i < 64; i++)
        {
            if (pstConsumerInfo->server_ip_addr[i][0] != 0)
            {
                vIpList.push_back(std::pair<std::string, unsigned short>(NetParamArrayToString((const unsigned char *)pstConsumerInfo->server_ip_addr[i]),
                                                                         pstConsumerInfo->server_ip_port[i]));
                DEBUG("[%d] server_ip_addr:%s, server_ip_port:%d", i, vIpList[i].first.c_str(), vIpList[i].second);
            }
        }
        stCloudInfo.ip_list = vIpList;
    }

    std::string strDevInfo = ConstructDevAndChnInfo();
    stCloudInfo.dev_info = strDevInfo;
    
    const IpcSysJsonPara::KeyParam_t *pKeyparam = NULL;
    GetStructPtrM(pKeyparam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
    if(strlen(pKeyparam->DeviceName) > 0)
    {
        stCloudInfo.name = pKeyparam->DeviceName;
    }
    else
    {
        stCloudInfo.name = "IP Camera";
    }
    
    //CDEBUG(DBG_COLOR_GREEN,"stCloudInfo.name :%s", stCloudInfo.name.c_str());
    #if 0
    if (strlen(pIpcJParmManage().getFuncSwitch()->product_code) &&
        (false == IsInvalidchar((char *)pIpcJParmManage().getFuncSwitch()->product_code, sizeof(pIpcJParmManage().getFuncSwitch()->product_code))))
    {
        stCloudInfo.name = pIpcJParmManage().getFuncSwitch()->product_code;
    }
    else if (strlen(stReadOnlyParam.ProductCode) &&
             (false == IsInvalidchar(stReadOnlyParam.ProductCode, sizeof(stReadOnlyParam.ProductCode))))
    {
        stCloudInfo.name = "IPC";
    }
    else
    {
        stCloudInfo.name = "";
    }
    #endif
    stCloudInfo.ca_path = CACERT_PATH;
    stCloudInfo.code_cb = std::bind(&RsCloud::RespondCb, this, std::placeholders::_1);
    stCloudInfo.data_cb = std::bind(&RsCloud::NormalDataCb, this, std::placeholders::_1, std::placeholders::_2,
                                    std::placeholders::_3, std::placeholders::_4);
    stCloudInfo.data2_cb = std::bind(&RsCloud::UserDataCb, this, std::placeholders::_1, std::placeholders::_2,
                                     std::placeholders::_3);
    stCloudInfo.stream_num_cb = std::bind(&RsCloud::StreamNumInfoCb, this, std::placeholders::_1);
    stCloudInfo.ip_list_cb = std::bind(&RsCloud::IpListCb, this, std::placeholders::_1);
    stCloudInfo.save_param_cb = std::bind(&RsCloud::SaveDomainListCb, this, std::placeholders::_1);
    stCloudInfo.area_code_cb = std::bind(&RsCloud::GetAreaCodeCb, this, std::placeholders::_1);
    stCloudInfo.iot_msg_cb = std::bind(&RsCloud::IotMsgCb, this, std::placeholders::_1, std::placeholders::_2);

    hl::json::document jdSubscriptionObj;
    jdSubscriptionObj.SetObject();
    jdSubscriptionObj.AddMember("sharedUser", RsLimitInfoManage::Instance()->GetSharedUser(), jdSubscriptionObj.GetAllocator());
    jdSubscriptionObj.AddMember("sessionTime", RsLimitInfoManage::Instance()->GetSessionTime(), jdSubscriptionObj.GetAllocator());

    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    jdSubscriptionObj.Accept(writer);
    stCloudInfo.app_info =  buffer.GetString();
    RsMuteLock::RsObjLock lock(m_ConnectStateLock);
    m_u8ConnectState = CONNECTTING;

	ALARM_INFO_S stAlarmInfo{};
    stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
    stAlarmInfo.AlarmType = CLOUD_CONNET_STATE;
    stAlarmInfo.GeneralAlarm.s32Status = CONNECTTING;
	newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
	
#ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_
    m_u8OnlineVoiceBroadcast = bAuthAdd ? 1 : 2;
#endif

    
    PushDevStatus();

    
    //const std::shared_ptr<std::string> pstrDevInfo = std::make_shared<std::string>(strDevInfo);
    //cloud_pro::upload_dev_info(pstrDevInfo);

    cloud_pro::start(stCloudInfo);

    TimerPool::singleShot(1 * 1000, std::bind(&RsLimitInfoManage::CheckUpdateConfig, RsLimitInfoManage::Instance()));
    return true;
}

void RsCloud::Stop(bool bDeleteDev)
{
    DEBUG("bDeleteDev = %d", bDeleteDev);
    if (RsLimitInfoManage::Instance()->m_ThreadRun && RsLimitInfoManage::Instance()->m_isThreadExist)
    {
        RsLimitInfoManage::Instance()->m_ThreadRun = false;
        WaitExitThread(RsLimitInfoManage::Instance()->GetCheckThreadId());
        RsLimitInfoManage::Instance()->SetCheckThreadId(-1);
        RsLimitInfoManage::Instance()->m_isThreadExist = false;
        RsLimitInfoManage::Instance()->m_subscrition = 0;
    }
    
    cloud_pro::stop();

    if (bDeleteDev)
    {
        IpcSysJsonPara::ConsumerInfoParam_t stConsumerInfoBp{};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfoBp);

        
        pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);

        IpcSysJsonPara::ConsumerInfoParam_t stConsumerInfo{};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo);
        stConsumerInfo.cloud_switch = stConsumerInfoBp.cloud_switch;
        stConsumerInfo.privacy_clause_switch = stConsumerInfoBp.privacy_clause_switch;
        rs_memset_s(stConsumerInfo.country_code, sizeof(stConsumerInfo.country_code), 0, sizeof(stConsumerInfo.country_code));
        rs_strcpy_s(stConsumerInfo.country_code, sizeof(stConsumerInfo.country_code), stConsumerInfoBp.country_code);
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo, true);

         
		#if 0
        IpcSysJsonPara::NewWifiParam_t stWifiParam, stWifiParamBp;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, stWifiParam);
        stWifiParam.wifiSwitch = 0;
        rs_memset_s(stWifiParam.ssid, sizeof(stWifiParam.ssid), 0, sizeof(stWifiParam.ssid));
        rs_memset_s(stWifiParam.pwd, sizeof(stWifiParam.pwd), 0, sizeof(stWifiParam.pwd));
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, stWifiParam, false);
		#endif

        
        RsMuteLock::RsObjLock lock(m_DynamicQRCodeLock);
        m_stDynamicQRCode.UnBound();

         
#ifdef SECURE_RSBUFFER
        StreamCipher::Instance()->enableIfNeeded();
#endif
#if defined(__PLATFORM_NT9856X__)
        //CDEBUG(DBG_COLOR_RED,"Device will reboot....");
        //MainThread::Instance()->DelayRebootSystem(3);
#endif	
    }
}


void RsCloud::RespondCb(const std::string &strResponse)
{
    CDEBUG(DBG_COLOR_BLUE, "strResponse:%s", strResponse.c_str());

    if (strResponse == "online")
    {
        RsMuteLock::RsObjLock lock(m_ConnectStateLock);
        m_u8ConnectState = ONLINE;

        if (m_bFirstOnlineFlag)
        {
#ifdef _SUPPORT_NETWORK_WIFI_56X_
        #ifdef _SUPPORT_DEVICE_LEDSTATUS_
            if(pIpcJParmManage().getFuncSwitch()->LedStatuMode)
            {
                LedManage::Instance()->SetStatus(LedManage::WIFI_CONNECTED);
            }
        #endif
            
        #if defined(_SUPPORT_SYSTEM_VOICEBROADCAST_)
            if(m_u8OnlineVoiceBroadcast == 1 && WifiManage::Instance()->IsFirstConnet())
            {
                VoiceBroadcastManage::Instance()->StartBroadcast(VoiceBroadcastManage::VBT_CONFIGURE_WIFI_SUCCESS);
            }
            else if(m_u8OnlineVoiceBroadcast == 2 &&  WifiManage::Instance()->IsFirstConnet())
            {
                VoiceBroadcastManage::Instance()->StartBroadcast(VoiceBroadcastManage::VBT_WIFI_CONNECT_SUCCESS);
            }

            m_u8OnlineVoiceBroadcast = 0;
        #endif
#endif
            
            CDEBUG(DBG_COLOR_BLUE, "m_bFirstOnlineFlag");
            std::string strDevInfo = ConstructDevAndChnInfo();
            const std::shared_ptr<std::string> pstrDevInfo = std::make_shared<std::string>(strDevInfo);
            cloud_pro::upload_dev_info(pstrDevInfo);
        }
        else
        {
#ifdef _SUPPORT_NETWORK_WIFI_56X_            
            
        #ifdef _SUPPORT_DEVICE_LEDSTATUS_
            if(pIpcJParmManage().getFuncSwitch()->LedStatuMode)
            {
                LedManage::Instance()->SetStatus(LedManage::WIFI_CONNECTED);
            }
        #endif
#endif        
        }

        m_bFirstOnlineFlag = false;
    }
    else if (strResponse == "disconnected")
    {
        RsMuteLock::RsObjLock lock(m_ConnectStateLock);
			
#ifdef _SUPPORT_DEVICE_LEDSTATUS_
		if((ONLINE == m_u8ConnectState) && pIpcJParmManage().getFuncSwitch()->LedStatuMode)
		{
			const IpcSysJsonPara::LedStatusParam_t* pstLedParam = NULL;
			GetStructPtrM(pstLedParam, IpcSysJsonPara::LedStatusParam_t, IpcSysJsonPara::TYPE_LEDSTATUS);

			FILE *fp;
			char buffer[128] = {0};
			fp = popen("cat /tmp/p2pState.dat","r");
			fgets(buffer,sizeof(buffer),fp);
			CDEBUG(DBG_COLOR_RED, "Connect cloud buffer = %s",buffer);
			pclose(fp);
			int p2pStatus = atoi(buffer);
			unsigned int u32CodeLifespan = 0;
            int s32CodeStatus = RsCloud::Instance()->GetDynamicCodeStatus(u32CodeLifespan);
			if((pstLedParam->LedStatusSwitch && s32CodeStatus == RsCloud::DynamicQRCode_S::Bound_E) || (pstLedParam->LedStatusSwitch && WifiManage::Instance()->GetWifiConnectStatus()!=1))
			{
				LedManage::Instance()->SetStatus(LedManage::CONNECT_BREAK);
			}
		}
#endif
        m_u8ConnectState = DISCONNECTED;
        if (m_bPrepareAdd) {
            QRCodeRequestTimeout();
        }
    }
    else if (strResponse == "e_did_not_exist")
    {
        
        Stop(true);

        
        RsMuteLock::RsObjLock lock(m_DynamicQRCodeLock);
        m_stDynamicQRCode.UnBound();
    }
    else if (strResponse == "code_ok")
    {
        
        RsMuteLock::RsObjLock lock(m_DynamicQRCodeLock);
        m_stDynamicQRCode.CreateFinish();
        if (m_bPrepareAdd)
        {
            if (mTimeoutTimer) 
            {
                TimerPool::killTimer(mTimeoutTimer);
                mTimeoutTimer = 0;
            }
            m_bPrepareAdd = false;
        }
        
    }
    else if (strResponse == "e_code_expire")
    {
        
        RsMuteLock::RsObjLock lock(m_DynamicQRCodeLock);
        m_stDynamicQRCode.Expire();
    }

	ALARM_INFO_S stAlarmInfo{};
    stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
    stAlarmInfo.AlarmType = CLOUD_CONNET_STATE;
    stAlarmInfo.GeneralAlarm.s32Status = m_u8ConnectState;
	newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
}

void RsCloud::HandleUserData(const std::string strMsg, const std::string strRequest)
{
    if (strMsg == "/se/dev/sub_usr_info")
    {
        IpcSysJsonPara::ConsumerInfoParam_t stConsumerInfo{}, stConsumerInfoBp{};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo);
        rs_memcpy_s(&stConsumerInfoBp, sizeof(stConsumerInfoBp), &stConsumerInfo, sizeof(stConsumerInfo));

        hl::json::document jdRequestDataObj;
        jdRequestDataObj.Parse(strRequest.c_str());

        
        if (jdRequestDataObj.HasMember("push_info") && jdRequestDataObj["push_info"].IsArray())
        {
            const hl::json::Value &jvPushInfoArr = jdRequestDataObj["push_info"];
            RsMsgPushManage::Instance()->SetPushInfo(jvPushInfoArr);
        }

        
        if (jdRequestDataObj.HasMember("friends") && jdRequestDataObj["friends"].IsArray())
        {
            const hl::json::Value &jvFriendsArr = jdRequestDataObj["friends"];
            for (int i = 0; i < jvFriendsArr.Size(); i++)
            {
                const hl::json::Value &jvFriendsInfoObj = jvFriendsArr[i];
                if (jvFriendsInfoObj.HasMember("friend_uid") && jvFriendsInfoObj["friend_uid"].IsString())
                {
                    std::string strUid = jvFriendsInfoObj["friend_uid"].GetString();
                    if (jvFriendsInfoObj.HasMember("right") && jvFriendsInfoObj["right"].IsObject())
                    {
                        const hl::json::Value &jvRightObj = jvFriendsInfoObj["right"];

                        
                        if (jvRightObj.HasMember("GroupRight") && jvRightObj["GroupRight"].IsString() &&
                            (std::string("members") == jvRightObj["GroupRight"].GetString()))
                        {
                            rs_api::RsApiUserRights::Instance()->ConfigSharedUserRights(strUid, 0xFFFFFFFF);
                        }

                        
                        if (jvRightObj.HasMember("UserRight") && jvRightObj["UserRight"].IsInt())
                        {
                            int s32UserRight = jvRightObj["UserRight"].GetInt();
                            rs_api::RsApiUserRights::Instance()->ConfigSharedUserRights(strUid, s32UserRight);
                        }
                    }
                }
            }
        }

        
        if (jdRequestDataObj.HasMember("uid") && jdRequestDataObj["uid"].IsString())
        {
            std::string sUid = jdRequestDataObj["uid"].GetString();
            if (strcmp(sUid.c_str(), stConsumerInfo.user_uid))
            {
                CDEBUG(DBG_COLOR_YELLOW, "Uid change, param save:%s, new set:%s", stConsumerInfo.user_uid, sUid.c_str());
                rs_memset_s(stConsumerInfo.user_uid, sizeof(stConsumerInfo.user_uid), 0, sizeof(stConsumerInfo.user_uid));
                rs_strcpy_s(stConsumerInfo.user_uid, sizeof(stConsumerInfo.user_uid), sUid.c_str());
            }
        }

		
        if (jdRequestDataObj.HasMember("scene_info") && jdRequestDataObj["scene_info"].IsArray())
        {
            const hl::json::Value &jvSceneInfoArr = jdRequestDataObj["scene_info"];
            RsSceneManage::Instance()->SetSceneInfo(jvSceneInfoArr);
        }
        if (jdRequestDataObj.HasMember("subscription_info") && jdRequestDataObj["subscription_info"].IsObject())
        {
            const hl::json::Value &jvSubscriptionObj = jdRequestDataObj["subscription_info"];
            
            int ischange = 0;
            RsLimitInfoManage::RSLimitParam Hlimitinfo,HlimitinfoBP;
            RsLimitInfoManage::Instance()->GetLimiInfoParam(Hlimitinfo);
            rs_memcpy_s(&HlimitinfoBP,sizeof(HlimitinfoBP), &Hlimitinfo,sizeof(Hlimitinfo));
            //app
            if (jvSubscriptionObj.HasMember("app") && jvSubscriptionObj["app"].IsObject())
            {
                const hl::json::Value &jvAppObj = jvSubscriptionObj["app"];

                if (jvAppObj.HasMember("sessionTime") && jvAppObj["sessionTime"].IsInt())
                {
                    Hlimitinfo.m_sessionTime = jvAppObj["sessionTime"].GetInt();
                    ischange = 1;
                }

                if (jvAppObj.HasMember("sharedUser") && jvAppObj["sharedUser"].IsInt())
                {
                    Hlimitinfo.m_sharedUser = jvAppObj["sharedUser"].GetInt();
                    ischange = 1;
                }
            }

            //notification
            if (jvSubscriptionObj.HasMember("notification") && jvSubscriptionObj["notification"].IsObject())
            {
                const hl::json::Value &jvNotificationObj = jvSubscriptionObj["notification"];
                if (jvNotificationObj.HasMember("interval") && jvNotificationObj["interval"].IsInt())
                {
                    Hlimitinfo.m_interval = jvNotificationObj["interval"].GetInt();
                    ischange = 1;
                }

                if (jvNotificationObj.HasMember("max") && jvNotificationObj["max"].IsInt())
                {
                    for(int chn=0; chn < GetMaxChnNum(); chn++)
                    {
                        Hlimitinfo.m_pushmsg[chn] = jvNotificationObj["max"].GetInt();
                        Hlimitinfo.m_msgcount[chn] = jvNotificationObj["max"].GetInt();
                        ischange = 1;
                    }
                }

                if (jvNotificationObj.HasMember("attachment") && jvNotificationObj["attachment"].IsObject())
                {
                    const hl::json::Value &jvAttachmentObj = jvNotificationObj["attachment"];
                    if (jvAttachmentObj.HasMember("max") && jvAttachmentObj["max"].IsInt())
                    {
                        for(int chn=0; chn < GetMaxChnNum(); chn++)
                        {  
                            Hlimitinfo.m_msgpiccount[chn] = jvAttachmentObj["max"].GetInt();
                            Hlimitinfo.m_pushmsgpic[chn] = jvAttachmentObj["max"].GetInt();
                            ischange = 1;
                        }
                    }
                }
            }

            //event
            if (jvSubscriptionObj.HasMember("event") && jvSubscriptionObj["event"].IsObject())
            {
                const hl::json::Value &jvEventObj = jvSubscriptionObj["event"];
                if (jvEventObj.HasMember("retention") && jvEventObj["retention"].IsInt())
                {
                    Hlimitinfo.m_retention = jvEventObj["retention"].GetInt();
                    ischange = 1;
                }
            }

            if(ischange)
            {
                RsLimitInfoManage::Instance()->m_subscrition = 2;
                if(memcmp(&Hlimitinfo, &HlimitinfoBP, sizeof(Hlimitinfo)))
                {
                    DEBUG("subscription model!!!");
                    RsLimitInfoManage::Instance()->SetLimitInfo(Hlimitinfo);
                    RsLimitInfoManage::Instance()->UploadDefault();
                }          
            }
            else
            {
                DEBUG("Configuration Mode!!!");
                RsLimitInfoManage::Instance()->m_subscrition = 1;
            }
        }

        
#ifdef SECURE_RSBUFFER
        if (jdRequestDataObj.HasMember("KI") && jdRequestDataObj["KI"].IsString())
        {
            std::string strKeyIvRequest = jdRequestDataObj["KI"].GetString();

            
            if (strlen(stConsumerInfo.key_iv))
            {
                if (strcmp(stConsumerInfo.key_iv, strKeyIvRequest.c_str()))
                {
                    CDEBUG(DBG_COLOR_RED, "KI not match, param save:%s", stConsumerInfo.key_iv);
                }

                return;
            }

            
            rs_memset_s(stConsumerInfo.key_iv, sizeof(stConsumerInfo.key_iv), 0, sizeof(stConsumerInfo.key_iv));
            rs_strcpy_s(stConsumerInfo.key_iv, sizeof(stConsumerInfo.key_iv), strKeyIvRequest.c_str());
        }
#endif

        if (memcmp(&stConsumerInfo, &stConsumerInfoBp, sizeof(stConsumerInfo)))
        {
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo, true);

#ifdef SECURE_RSBUFFER
            if (strcmp(stConsumerInfo.key_iv, stConsumerInfoBp.key_iv))
            {
                StreamCipher::Instance()->enableIfNeeded();
            }
#endif
        }
    }
}


void RsCloud::IotMsgCb(const std::string strMsg, const std::string body)
{
    if (strMsg == "/se/iot/get_base_info")
    {
        hl::json::document jdRequestDataObj;
        jdRequestDataObj.Parse(body.c_str());

        if (jdRequestDataObj.HasMember("dev_param") && jdRequestDataObj["dev_param"].IsObject())
        {
            int maxPushedPicNum = 0, maxSentPicNum = 0, maxSentMsgNum = 0;
            const hl::json::Value &jvPushInfoObj = jdRequestDataObj["dev_param"];
            
            if (jvPushInfoObj.HasMember("push_with_picture_per_ch_day") && jvPushInfoObj["push_with_picture_per_ch_day"].IsInt())
            {
                maxPushedPicNum = jvPushInfoObj["push_with_picture_per_ch_day"].GetInt();
            }

            if (jvPushInfoObj.HasMember("msg_with_picture_per_ch_day") && jvPushInfoObj["msg_with_picture_per_ch_day"].IsInt())
            {
                maxSentPicNum = jvPushInfoObj["msg_with_picture_per_ch_day"].GetInt();
            }

            if (jvPushInfoObj.HasMember("msg_per_ch_day") && jvPushInfoObj["msg_per_ch_day"].IsInt())
            {
                maxSentMsgNum = jvPushInfoObj["msg_per_ch_day"].GetInt();
            }
			printf("\033[1;31;40m<%s>(%d)==== maxPushedPicNum:%d,maxSentPicNum:%d,maxSentMsgNum:%d ==== \033[0m\n", __func__, __LINE__,maxPushedPicNum,maxSentPicNum,maxSentMsgNum);

            //RsMsgPushManage::Instance()->SetDefaultLimitInfo(maxPushedPicNum, maxSentPicNum, maxSentMsgNum);
        }

		CDEBUG(DBG_COLOR_BLUE, "strMsg:%s, body:%s", strMsg.c_str(), body.c_str());
    }
}


void RsCloud::UserDataCb(const std::string strMsg, const std::string strUid, const boost::string_view &strRequestData)
{
    std::string sR = std::string(strRequestData.data(), strRequestData.size());
    CDEBUG(DBG_COLOR_BLUE, "strMsg:%s, strUid:%s, strRequestData:%s", strMsg.c_str(), strUid.c_str(), sR.c_str());

    if (sR.size())
    {
        TimerPool::singleShot(10, std::bind(&RsCloud::HandleUserData, this, strMsg, sR), {"RsCloudHandleUserData"});
    }
}


bool RsCloud::DynamicQRCodeOnlineCb(const std::string &strDid, const std::string &strUserName, const std::string &strUserEmail, const std::string &strRandCode)
{
    CDEBUG(DBG_COLOR_BLUE, "strDid:%s, strUserName:%s, strUserEmail:%s, strRandCode:%s",
           strDid.c_str(), strUserName.c_str(), strUserEmail.c_str(), strRandCode.c_str());

    std::string sCurRandCode = m_stDynamicQRCode.GetRandCode();
    if (sCurRandCode != strRandCode)
    {
        CDEBUG(DBG_COLOR_RED, "strRandCode:%s not match sCurRandCode:%s", strRandCode.c_str(), sCurRandCode.c_str());
        return false;
    }

    IpcSysJsonPara::ConsumerInfoParam_t stConsumerInfo{}, stConsumerInfoBp{};
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo);
    rs_memcpy_s(&stConsumerInfoBp, sizeof(stConsumerInfoBp), &stConsumerInfo, sizeof(stConsumerInfo));

    rs_memset_s(stConsumerInfo.user_did, sizeof(stConsumerInfo.user_did), 0, sizeof(stConsumerInfo.user_did));
    rs_strcpy_s(stConsumerInfo.user_did, sizeof(stConsumerInfo.user_did), strDid.c_str());
    rs_memset_s(stConsumerInfo.user_email, sizeof(stConsumerInfo.user_email), 0, sizeof(stConsumerInfo.user_email));
    rs_strcpy_s(stConsumerInfo.user_email, sizeof(stConsumerInfo.user_email), strUserEmail.c_str());

    if (memcmp(&stConsumerInfo, &stConsumerInfoBp, sizeof(stConsumerInfo)))
    {
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo, true);
    }

    return true;
}


void RsCloud::NormalDataCb(const std::string strMsg, const std::string strUid, const boost::string_view &strRequestData, cloud_pro::response_type &&cbResponseFunc)
{
    std::string sR = std::string(strRequestData.data(), strRequestData.size());
    CDEBUG(DBG_COLOR_PURPLE, "strMsg:%s, sR:%s", strMsg.c_str(), sR.c_str());

    if (strMsg == "/se/dev/normal") 
    {
        rs_api::RsApiManage::Instance()->AddTask(strUid, sR, std::move(cbResponseFunc));
    }
    else if (strMsg == "/se/dev/auth_add") 
    {
        hl::json::document jdInfoObj;
        jdInfoObj.SetObject();
        jdInfoObj.Parse(sR.data());
        if (jdInfoObj.IsObject() && jdInfoObj.HasMember("email") && jdInfoObj["email"].IsString())
        {
            std::string sEmail = jdInfoObj["email"].GetString();

            IpcSysJsonPara::ConsumerInfoParam_t stConsumerInfo{};
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo);

            if (strcmp(stConsumerInfo.user_email, sEmail.c_str()))
            {
                rs_memset_s(stConsumerInfo.user_email, sizeof(stConsumerInfo.user_email), 0, sizeof(stConsumerInfo.user_email));
                rs_strcpy_s(stConsumerInfo.user_email, sizeof(stConsumerInfo.user_email), sEmail.c_str());

                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo, true);
            }
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "Data error");
        }
    }
	else if (strMsg == "/se/dev/notify/scene_instruction") 
    {
		RsSceneManage::Instance()->AddActionTask(sR);
	}
	else if (strMsg == "/se/dev/notify/batch_instruction") 
    {
    	DEBUG(" sr:[%s]",sR.c_str());
    	hl::json::document jdInfoObj;
        jdInfoObj.SetObject();
        jdInfoObj.Parse(sR.data());
		
        if (jdInfoObj.IsObject() && jdInfoObj.HasMember("instruction") && jdInfoObj["instruction"].IsObject())
        {
        	const hl::json::Value &jvInstructObj = jdInfoObj["instruction"];

			int chn = 0;
			if(jvInstructObj.HasMember("channel") && jvInstructObj["channel"].IsInt())
	        {
	        	chn = jvInstructObj["channel"].GetInt();
			}
		
			if(jvInstructObj.HasMember("actions") && jvInstructObj["actions"].IsArray())
			{
				const hl::json::Value &jvInArray = jvInstructObj["actions"];
				std::string tmp;
				for (auto &v : jvInArray.GetArray())
				{
					tmp = v.GetString();
					if(tmp == "Arm")
					{
						IpcSysJsonPara::AlarmDisarming_Param_t stdisarmingParam;
           				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_DISARMING, stdisarmingParam);
						stdisarmingParam.Enable = 0;
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_DISARMING, stdisarmingParam, true);
                        DisarmManage::Instance()->SwitchToIpcDisarm();
					}
					else if(tmp == "Disarm")
					{
						IpcSysJsonPara::AlarmDisarming_Param_t stdisarmingParam;
           				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_DISARMING, stdisarmingParam);
						stdisarmingParam.Enable = 1;
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_DISARMING, stdisarmingParam, true);
                        DisarmManage::Instance()->SwitchToIpcDisarm();
					}
					else if(tmp == "Spotlight")
					{
					    LightSiren_Manager::Instance()->remote_config_floodlight(chn, SWITCH_ON, false);
					}
					else if(tmp == "Red Blue Light")
					{
						LightSiren_Manager::Instance()->remote_config_enforcerlight(SWITCH_ON, false);
					}
					else if(tmp == "Siren")
					{
						LightSiren_Manager::Instance()->remote_config_siren(SWITCH_ON, false);
					}
					else if(std::string::npos != tmp.find("IO_"))
		        	{
						std::string strnum = tmp.substr(tmp.find("_") + 1);
						int num = stoi(strnum) - 1;
						if(num < pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum)
						{
							const IpcSysJsonPara::IOParam_t *pstIOParam = NULL;
							GetStructPtrM(pstIOParam, IpcSysJsonPara::IOParam_t, IpcSysJsonPara::TYPE_ALARM_IO);
							int s32AlarmOutTime = 5;
							switch(pstIOParam[num].AlarmOutTime)
							{
								case 0:
									s32AlarmOutTime = 5;
									break;
								case 1:
									s32AlarmOutTime = 10;
									break;
								case 2:
									s32AlarmOutTime = 20;
									break;
								case 3:
									s32AlarmOutTime = 30;
									break;
								default:
									break;
							}
							CDEBUG(DBG_COLOR_RED, "RemoteCtrlOutput s32AlarmOutTime:[%d]!!!!",s32AlarmOutTime);
							AlarmIO::Instance()->RemoteCtrlOutput(num, SWITCH_ON, s32AlarmOutTime);
						}
					}
				}
			}
        }
	}
    else if (strMsg == "/se/dev/passthrough")
    {
        #if 1
         
        
        
        std::string sR = std::string(strRequestData.data(), strRequestData.size());
        size_t pos = sR.find("\r\n\r\n", pos);
        std::string head = sR.substr(0, pos);
        std::string body = sR.substr(pos + strlen("\r\n\r\n"), sR.size());
        CDEBUG(DBG_COLOR_RED, "head:%s", head.c_str());
        CDEBUG(DBG_COLOR_RED, "body:%s", body.c_str());

        
        pos = head.find("/API/");
        std::string url;
        if (std::string::npos != pos)
        {
            size_t eol = head.find("?", pos);
            url = head.substr(pos, eol - pos);
        }
        
        bool isGzipData = false;
        pos = head.find("Content-Encoding:");
        if (std::string::npos != pos)
        {
            size_t eol = head.find("\r\n", pos);
            pos += strlen("Content-Encoding:") + 1;
            std::string EnType = head.substr(pos, eol - pos);
            if (EnType.find("gzip") != std::string::npos)
                isGzipData = true;
        }

        std::string IpStr;
        pos = head.find("Host:");
        if (std::string::npos != pos)
        {
            size_t eol = head.find("\r\n", pos);
            pos += strlen("Host:") + 1;
            IpStr = head.substr(pos, eol - pos);
        }

        
        if (isGzipData)
        {
            std::shared_ptr<std::vector<char>> sRDataPtr = std_gzipCompress::gzipDecompress(body.data(), body.size());

            if (!sRDataPtr || sRDataPtr->size() <= 0)
            {
                DEBUG("Gzip decompress fail.");
                hl::json::document jdResponseDataObj;
                jdResponseDataObj.SetObject();
                hl::json::Value jvBodyObj(hl::json::kObjectType);
                jvBodyObj.AddMember("result", "parameter_error", jdResponseDataObj.GetAllocator());
                jvBodyObj.AddMember("reason", "Gzip decompress fail.", jdResponseDataObj.GetAllocator());
                std::shared_ptr<std::string> sResopnseData = std::make_shared<std::string>();
                rapidjson::StringBuffer buffer;
                rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
                jdResponseDataObj.Accept(writer);
                *sResopnseData = buffer.GetString();
                cbResponseFunc("failed", sResopnseData);
                return;
            }

            body = std::string(sRDataPtr->data(), sRDataPtr->size());
            CDEBUG(DBG_COLOR_RED, "=========================body:%s", body.c_str());
        }

        
        hl::json::document jdRequestDataObj;
        jdRequestDataObj.SetObject();
        hl::json::Value jvBodyObj(hl::json::kObjectType);
        jvBodyObj.AddMember("url", url, jdRequestDataObj.GetAllocator()); 
        hl::json::document bodyDoc;
        rs_api::StringToJson(body, bodyDoc);
        jvBodyObj.AddMember("body", bodyDoc, jdRequestDataObj.GetAllocator()); 
        jvBodyObj.AddMember("version", "1.0", jdRequestDataObj.GetAllocator()); 
        jvBodyObj.AddMember("ip_addr", IpStr, jdRequestDataObj.GetAllocator());

        jdRequestDataObj.AddMember("body", jvBodyObj, jdRequestDataObj.GetAllocator()); 
        jdRequestDataObj.AddMember("url", "/API/Http/PassThrough", jdRequestDataObj.GetAllocator()); 
            
        jdRequestDataObj.AddMember("msg_id", "vms=cloud1.0", jdRequestDataObj.GetAllocator()); 
        
        std::string strData = rs_api::JsonToString(jdRequestDataObj);

        CDEBUG(DBG_COLOR_RED, "strData:%s", strData.c_str());
        rs_api::RsApiManage::Instance()->AddTask(strUid, strData, std::move(cbResponseFunc));
        #endif
    }

}


std::string RsCloud::StreamNumInfoCb(const cloud_pro::stream_num_info &stStreamNumInfo)
{
    CDEBUG(DBG_COLOR_BLUE, "preview_num = %u, playback_num = %u, download_num = %u, dualtalk_num = %u",
           stStreamNumInfo.preview_num, stStreamNumInfo.playback_num,
           stStreamNumInfo.download_num, stStreamNumInfo.dualtalk_num);
           
#ifdef _SUPPORT_DEVICE_LEDSTATUS_
	const IpcSysJsonPara::LedStatusParam_t* pstLedParam = NULL;
	GetStructPtrM(pstLedParam, IpcSysJsonPara::LedStatusParam_t, IpcSysJsonPara::TYPE_LEDSTATUS);

	if(((pIpcJParmManage().getFuncSwitch()->LedStatuMode == 1) || \
			(pIpcJParmManage().getFuncSwitch()->LedStatuMode == 4)) && \
		(pstLedParam->LedStatusSwitch))
	{
		if((stStreamNumInfo.preview_num > 0) || (stStreamNumInfo.playback_num > 0) || (stStreamNumInfo.download_num > 0))
		{
			LedManage::Instance()->SetStatus(LedManage::PREVIEW_OR_PLAYBACK);
		}
		else
		{
			LedManage::Instance()->SetStatus(LedManage::NO_PREVIEW_AND_PLAYBACK);
		}
	}
#endif

    std::string strResponse = "ok";
    return strResponse;
}


void RsCloud::IpListCb(const std::vector<std::pair<std::string, unsigned short>> &vIpList)
{
    IpcSysJsonPara::ConsumerInfoParam_t stConsumerInfo, stConsumerInfoBp;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo);
    rs_memcpy_s(&stConsumerInfoBp, sizeof(IpcSysJsonPara::ConsumerInfoParam_t), &stConsumerInfo, sizeof(IpcSysJsonPara::ConsumerInfoParam_t));

    
    rs_memset_s(stConsumerInfo.server_ip_addr, sizeof(stConsumerInfo.server_ip_addr), 0, sizeof(stConsumerInfo.server_ip_addr));
    rs_memset_s(stConsumerInfo.server_ip_port, sizeof(stConsumerInfo.server_ip_port), 0, sizeof(stConsumerInfo.server_ip_port));

    for (int i = 0; i < vIpList.size(); i++)
    {
        // DEBUG("[%d] IpAddr:%s, IpPort:%d", i, vIpList[i].first.c_str(), vIpList[i].second);
        NetParamStringToArray(vIpList[i].first, (unsigned char *)stConsumerInfo.server_ip_addr[i]);
        stConsumerInfo.server_ip_port[i] = vIpList[i].second;
    }

    if (memcmp(&stConsumerInfo, &stConsumerInfoBp, sizeof(IpcSysJsonPara::ConsumerInfoParam_t)))
    {
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo, true);
    }
}


void RsCloud::SaveDomainListCb(const std::string &infoJson)
{
    // DEBUG("infoJson = %s", infoJson.c_str());

    IpcSysJsonPara::ConsumerInfoParam_t stConsumerInfo, stConsumerInfoBp;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo);
    rs_memcpy_s(&stConsumerInfoBp, sizeof(IpcSysJsonPara::ConsumerInfoParam_t), &stConsumerInfo, sizeof(IpcSysJsonPara::ConsumerInfoParam_t));

    
    rs_memset_s(stConsumerInfo.country_code_list, sizeof(stConsumerInfo.country_code_list), 0, sizeof(stConsumerInfo.country_code_list));
    rs_strcpy_s(stConsumerInfo.country_code_list, sizeof(stConsumerInfo.country_code_list), infoJson.c_str());

    if (memcmp(&stConsumerInfo, &stConsumerInfoBp, sizeof(IpcSysJsonPara::ConsumerInfoParam_t)))
    {
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo, true);
    }
}


void RsCloud::GetAreaCodeCb(const std::string &areaCode)
{
    // DEBUG("areaCode = %s", areaCode.c_str());

    IpcSysJsonPara::ConsumerInfoParam_t stConsumerInfo, stConsumerInfoBp;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo);
    rs_memcpy_s(&stConsumerInfoBp, sizeof(IpcSysJsonPara::ConsumerInfoParam_t), &stConsumerInfo, sizeof(IpcSysJsonPara::ConsumerInfoParam_t));

    
    rs_memset_s(stConsumerInfo.area_code, sizeof(stConsumerInfo.area_code), 0, sizeof(stConsumerInfo.area_code));
    rs_strcpy_s(stConsumerInfo.area_code, sizeof(stConsumerInfo.area_code), areaCode.c_str());

    if (memcmp(&stConsumerInfo, &stConsumerInfoBp, sizeof(IpcSysJsonPara::ConsumerInfoParam_t)))
    {
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo, true);
    }
}


void RsCloud::PushDevStatus()
{
     

    hl::json::document jdDevStatusObj;
    jdDevStatusObj.SetObject();
	hl::json::Value jvStatusObj(hl::json::kObjectType);

    
    hl::json::Value jvChannelStatus(hl::json::kArrayType);
    for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
    {
        jvChannelStatus.PushBack(1, jdDevStatusObj.GetAllocator());
    }
    jdDevStatusObj.AddMember("channel_status", jvChannelStatus, jdDevStatusObj.GetAllocator());

    
    
    /*#ifdef _SUPPORT_SYSTEM_NTP_
        const RS_NTP_PARAM_S *pstNtpParam = RSParamManger::Instance()->GetStructPtr<RS_NTP_PARAM_S>(RSPT_NTP);
        if(0 == strlen(pstNtpParam->city_name))
        {
            jdDevStatusObj.AddMember("timezone", false, jdDevStatusObj.GetAllocator());
        }
    #endif*/


    
    if(pIpcJParmManage().getFuncSwitch()->SupportInprivateMode)
    {
        bool needPush = false;
        hl::json::Value jvChannelArr(hl::json::kArrayType);
       
        const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
        GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
        for (int ch = 0; ch < GetMaxChnNum(); ch++)
        {
#ifdef _SUPPORT_PIC_PRIVACY_
            if(pstOsdParam[ch][OSD_CHN_PRIVACY_PIC].OSDSwitch)
#endif
            {
                jvChannelArr.PushBack(ch, jdDevStatusObj.GetAllocator());
                needPush = true;
            }
        }

        if (needPush)
            jdDevStatusObj.AddMember("privacy", jvChannelArr, jdDevStatusObj.GetAllocator());
    }


	
    if(pIpcJParmManage().getFuncSwitch()->SupportBabyMode)
    {
		const IpcSysJsonPara::BabyModeParam_t *pstBabyModeParam = NULL;
		GetStructPtrM(pstBabyModeParam, IpcSysJsonPara::BabyModeParam_t, IpcSysJsonPara::TYPE_BABYMODE);
        if(pstBabyModeParam->swtich)
        {
            hl::json::Value jvChannelArr(hl::json::kArrayType);
            jvChannelArr.PushBack(0, jdDevStatusObj.GetAllocator());
            jdDevStatusObj.AddMember("baby_mode", jvChannelArr, jdDevStatusObj.GetAllocator());
        }
    }

    
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag &&
        (1 == LightSiren_Manager::Instance()->remote_check_floodlight_status(0)))
    {
		hl::json::Value jvChannelArr(hl::json::kArrayType);
		jvChannelArr.PushBack(0, jdDevStatusObj.GetAllocator());
		jdDevStatusObj.AddMember("spotlight", jvChannelArr, jdDevStatusObj.GetAllocator());
    }

    
    if (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable)
    {
        RS_S32 s32EnforcerLightStatus = LightSiren_Manager::Instance()->remote_check_enforcerlight_status();
        
        if ((s32EnforcerLightStatus != -1) && !(CHK_BIT_UNINT(&s32EnforcerLightStatus, LightSiren_Manager::LSM_MAX)))
        {
            hl::json::Value jvChannelArr(hl::json::kArrayType);
            for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
            {
                jvChannelArr.PushBack(s32Chn, jdDevStatusObj.GetAllocator());
            }
            jdDevStatusObj.AddMember("redblue_light", jvChannelArr, jdDevStatusObj.GetAllocator());
        }
    }

    
    if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        bool needPush = false;
        static std::map<int, std::string> mapAudioAlarmName;
        hl::json::Value jvSirenArr(hl::json::kArrayType);
        if(mapAudioAlarmName.empty()) {
            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_MOTION_E, "Motion"));
            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_IO_E, "IO"));              
            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_LCD_E, "LineCrossing"));                
            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_SOD_E, "ObjectDetection"));          
            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_PD_E, "PedestrianVehicle"));
            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_FD_E, "FaceDetection"));
            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_CC_E, "CrossCounting"));
            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_CD_E, "CrowdDensity"));
            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_QD_E, "QueueLength"));
            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_LPD_E, "LicensePlate"));
            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_RSD_E, "RareSound"));
            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_VT_E, "VideoTamping"));
            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_INTRUSION_E, "Intrusion"));
            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_REGIONENTRANCE_E, "RegionEntrance"));
            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_REGIONEXITING_E, "RegionExiting"));
            #ifdef _SUPPORT_THERMAL_
            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_FIRE_E, "FireDetection"));
            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_MEASURE_E, "TempMeas"));
            #endif
            mapAudioAlarmName.insert(std::pair<int, std::string>((int)LightSiren_Manager::LSM_PIR_E, "PIRAlarm"));
        }

        for (int ch = 0; ch < GetMaxChnNum(); ch++)
        {
            hl::json::Value jvSirenItemsObj(hl::json::kObjectType);
            jvSirenItemsObj.AddMember("channel", ch, jdDevStatusObj.GetAllocator());

            RS_S32 s32SirenStatus = LightSiren_Manager::Instance()->remote_check_siren_status(); 
            hl::json::Value jvAlarmTypeArr(hl::json::kArrayType);
            if(!(CHK_BIT_UNINT(&s32SirenStatus, LightSiren_Manager::LSM_MAX)))
            {
                if (s32SirenStatus == 0)
                {
                    jvAlarmTypeArr.PushBack("Manual", jdDevStatusObj.GetAllocator()); 
                }
                else
                {
                    
                    for (int i = (int)LightSiren_Manager::LSM_MOTION_E; i < (int)LightSiren_Manager::LSM_MAX; i++)
                    {
                        if (CHK_BIT_UNINT(&s32SirenStatus, i) && (mapAudioAlarmName.end() != mapAudioAlarmName.find(i)))
                        {
                            rapidjson::Value vData(rapidjson::kStringType);
                            vData.SetString(mapAudioAlarmName[i].c_str(), mapAudioAlarmName[i].length(), jdDevStatusObj.GetAllocator());
                            jvAlarmTypeArr.PushBack(vData, jdDevStatusObj.GetAllocator());
                        }
                    }
                }
                jvSirenItemsObj.AddMember("type", jvAlarmTypeArr, jdDevStatusObj.GetAllocator());
                jvSirenArr.PushBack(jvSirenItemsObj, jdDevStatusObj.GetAllocator());
                needPush = true;
            }
        }
        if (needPush)
        {
            jdDevStatusObj.AddMember("siren", jvSirenArr, jdDevStatusObj.GetAllocator());
        }
    }

		
#ifdef _SUPPORT_SYSTEM_LULLABY_
		if((pIpcJParmManage().getFuncSwitch()->SupportLullaby) && \
			(0xff != LullabyManage::Instance()->GetPlayingIndex()))
		{
			hl::json::Value jvLullabyArr(hl::json::kArrayType);
			hl::json::Value jvLullabyObj(hl::json::kObjectType);
			jvLullabyObj.AddMember("channel", 0, jdDevStatusObj.GetAllocator());
			jvLullabyObj.AddMember("index", LullabyManage::Instance()->GetPlayingIndex(), jdDevStatusObj.GetAllocator());
			jvLullabyArr.PushBack(jvLullabyObj, jdDevStatusObj.GetAllocator());
			jdDevStatusObj.AddMember("lullaby", jvLullabyArr, jdDevStatusObj.GetAllocator());
		}
#endif

    
    if (pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
    {
        HDD_STATE_E enState = HDDS_NONE;
        RS_S32 active = 0;
        RS_U64 u64TotalSize = 0, u64TotalTime = 0, u64FreeSpace = 0, u64FreeTime = 0;
        hl::json::Value jvDiskArr(hl::json::kArrayType);

        for (int i = 0; i < MAX_HDD_NUM; i++)
        {
            if (NULL != CHddManage::Instance())
            {
                CHddManage::Instance()->GetHddStateInfo(i, &enState, &u64TotalSize, &u64TotalTime, &u64FreeSpace, &u64FreeTime, &active);
            }
             
            if (enState == HDDS_DBUPGRADE)
            {
                enState = HDDS_UNFORMAT;
            }

            hl::json::Value jvDiskInfoObj(hl::json::kObjectType);
            jvDiskInfoObj.AddMember("id", i, jdDevStatusObj.GetAllocator());
            const char s8Status[][128] = {"NoHdd", "Unformat", "Normal", "Full","ReadOnly","HddError","Connecting","Offline","Occupied","Oversized", "Broken", "Degrade", "Rebuilding", "Backup", "RaidHdd", "Repair", "Formatting"};
            rapidjson::Value vStatus(rapidjson::kStringType);
            if(enState == HDDS_FULL)
            {
                const IpcSysJsonPara::StorageDevParam_t *pstStorageDev = NULL;
                GetStructPtrM(pstStorageDev, IpcSysJsonPara::StorageDevParam_t, IpcSysJsonPara::TYPE_STORAGE_DEVICE);
                if(pstStorageDev->OverWriteSwitch) 
                {
                    vStatus.SetString("Overwrite", strlen("Overwrite"), jdDevStatusObj.GetAllocator());
                }
                else 
                {
                    vStatus.SetString(s8Status[enState], strlen(s8Status[enState]), jdDevStatusObj.GetAllocator());
                }
            }
            else if(enState == HDDS_DBUPGRADE)
            {
                vStatus.SetString(s8Status[1], strlen(s8Status[1]), jdDevStatusObj.GetAllocator());
            }
            else
            {
                vStatus.SetString(s8Status[enState], strlen(s8Status[enState]), jdDevStatusObj.GetAllocator());
            }
            jvDiskInfoObj.AddMember("status", vStatus, jdDevStatusObj.GetAllocator());
            jvDiskArr.PushBack(jvDiskInfoObj, jdDevStatusObj.GetAllocator());
        }

        jdDevStatusObj.AddMember("disk", jvDiskArr, jdDevStatusObj.GetAllocator());
    }

    
    {
        const IpcSysJsonPara::FtpUpgradeParam_t *pstFtpUpgradeParam = NULL;
        GetStructPtrM(pstFtpUpgradeParam, IpcSysJsonPara::FtpUpgradeParam_t, IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE);
        
        int upgradeProcess = Upgrade::Instance()->GetOnlieUpgradeProcess();
        if(upgradeProcess != 0)
        {
            jdDevStatusObj.AddMember("upgrade_grade", 3, jdDevStatusObj.GetAllocator());
            jdDevStatusObj.AddMember("upgrade_progress", upgradeProcess, jdDevStatusObj.GetAllocator());
        }
        else if((Upgrade::Instance()->m_serverHaveNewVersion == RS_TRUE) && (pstFtpUpgradeParam->FtpAutoTestSwitch))
        {
            /*               ,      :
			           0:   0 app          ; 
			           1:   1 app        ; 
			           2:   2 app               */
            jdDevStatusObj.AddMember("upgrade_grade", Upgrade::Instance()->m_newGrade, jdDevStatusObj.GetAllocator());
        }
        else
        {
			
            jdDevStatusObj.AddMember("upgrade_grade", 0, jdDevStatusObj.GetAllocator());
        }
    }

    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    jdDevStatusObj.Accept(writer);

    std::shared_ptr<std::string> sDevStatus = std::make_shared<std::string>(buffer.GetString());
    *sDevStatus = buffer.GetString();
    cloud_pro::push_dev_status(sDevStatus);

    CDEBUG(DBG_COLOR_PURPLE, "%s", (*sDevStatus).c_str());
}


std::string RsCloud::ConstructDevAndChnInfo()
{
     
    hl::json::document jdInfoObj;
    jdInfoObj.SetObject();

     
    {
        hl::json::Value jvDeviceInfoObj(hl::json::kObjectType);

        
        {
            ReadOnlyparam_t stReadOnlyParam{};
            pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam);
            std::string strProductCode = "0000";
            if (strlen(pIpcJParmManage().getFuncSwitch()->product_code) &&
                (false == IsInvalidchar((char *)pIpcJParmManage().getFuncSwitch()->product_code, sizeof(pIpcJParmManage().getFuncSwitch()->product_code))))
            {
                strProductCode = pIpcJParmManage().getFuncSwitch()->product_code;
            }
            else if (strlen(stReadOnlyParam.ProductCode) &&
                     (false == IsInvalidchar(stReadOnlyParam.ProductCode, sizeof(stReadOnlyParam.ProductCode))))
            {
                strProductCode = stReadOnlyParam.ProductCode;
            }
            jvDeviceInfoObj.AddMember("product_code", strProductCode, jdInfoObj.GetAllocator());

			jvDeviceInfoObj.AddMember("dev_type", (uint64_t)RSIPC_DEVICE_CODE, jdInfoObj.GetAllocator());
        }

        
        {
            jvDeviceInfoObj.AddMember("max_channel_num", GetMaxChnNum(), jdInfoObj.GetAllocator());
        }
		
        {
            std::string p2p_id;
            p2p_id.clear();
			IpcSysJsonPara::P2PParam_t stP2pParam;
        	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_P2P, stP2pParam);
        #ifdef _SUPPORT_NETWORK_P2PPUSH_
            if (P2P_RST_TUTK == MainThread::Instance()->GetP2pType())
            {
                RS_S8 TempP2pUID[32] = {0};
                rs_memcpy_s(&TempP2pUID, sizeof(TempP2pUID), stP2pParam.Uid + 3, sizeof(stP2pParam.Uid) - 3);
                p2p_id = TempP2pUID;
            }
            else
            {
                p2p_id = stP2pParam.Uid;
            }
        #ifdef _SUPPORT_RSP2P_
            ReadOnlyparam_t stReadOnlyParam{};
            pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam);
            char iotidstr[128] = {0};
            rs_strncpy_s(iotidstr, sizeof(iotidstr), (char *)stReadOnlyParam.rsIotId, sizeof(stReadOnlyParam.rsIotId));
            if (strlen(iotidstr) > 10 && !IsInvalidchar(iotidstr, sizeof(iotidstr)))
            {
                p2p_id.clear();
                p2p_id = iotidstr;
            }
        #endif
        #endif
			jvDeviceInfoObj.AddMember("p2p_id", p2p_id, jdInfoObj.GetAllocator());
			
			jvDeviceInfoObj.AddMember("vms", "cloud1.0", jdInfoObj.GetAllocator());
        }
		
        {
			std::string appVersion = pIpcJParmManage().getFuncSwitch()->AppVersion;
			jvDeviceInfoObj.AddMember("software_version", appVersion, jdInfoObj.GetAllocator());
		}

        {
			IpcSysJsonPara::NetGeneralParam_t netParam;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, netParam);
			int webport = netParam.WebPort;
			jvDeviceInfoObj.AddMember("web_port", webport, jdInfoObj.GetAllocator());
		}
		
        if (pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
        {
            
            hl::json::Value jvPlaybackStreamArr(hl::json::kArrayType);
            jvPlaybackStreamArr.PushBack("Main", jdInfoObj.GetAllocator());
            jvDeviceInfoObj.AddMember("playback_stream", jvPlaybackStreamArr, jdInfoObj.GetAllocator());

            
            hl::json::Value jvRecSortAllArr(hl::json::kArrayType);
            jvRecSortAllArr.PushBack("All", jdInfoObj.GetAllocator());

            hl::json::Value jvRecSortTargetArr(hl::json::kArrayType);
            jvRecSortTargetArr.PushBack("Person", jdInfoObj.GetAllocator());
            jvRecSortTargetArr.PushBack("Vehicle", jdInfoObj.GetAllocator());
            //jvRecSortTargetArr.PushBack("NonMotorizedVehicle", jdInfoObj.GetAllocator());

            hl::json::Value jvRecSortTypeArr(hl::json::kArrayType);
            jvRecSortTypeArr.PushBack("Normal", jdInfoObj.GetAllocator());
            jvRecSortTypeArr.PushBack("Motion", jdInfoObj.GetAllocator());
			
			if (pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
	        {
	        	jvRecSortTypeArr.PushBack("I/O", jdInfoObj.GetAllocator());
		    }
	        
	        #ifdef _SUPPORT_INT_V3_
	        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
	        {
	        	jvRecSortTypeArr.PushBack("FaceDetection", jdInfoObj.GetAllocator());
			}

	        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
	        {
	        	jvRecSortTypeArr.PushBack("PedestrianVehicle", jdInfoObj.GetAllocator());
			}
	        
	        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
	        {
	           jvRecSortTypeArr.PushBack("LicensePlate", jdInfoObj.GetAllocator());
		  	}

	        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_INTRUSION))
	        {
	        	jvRecSortTypeArr.PushBack("Intrusion", jdInfoObj.GetAllocator());
			}

	        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONENTRANCE))
	        {
	           jvRecSortTypeArr.PushBack("RegionEntrance", jdInfoObj.GetAllocator());
			}

	        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONEXITING))
	        {
	        	jvRecSortTypeArr.PushBack("RegionExiting", jdInfoObj.GetAllocator());
			}
            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
            {
                jvRecSortTypeArr.PushBack("LineCrossing", jdInfoObj.GetAllocator());
            }

            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
            {
                jvRecSortTypeArr.PushBack("CrossCounting", jdInfoObj.GetAllocator());
            }

            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
            {
                jvRecSortTypeArr.PushBack("ObjectDetection", jdInfoObj.GetAllocator());
            }

            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
            {
                jvRecSortTypeArr.PushBack("QueueLength", jdInfoObj.GetAllocator());
            }

            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
            {
                jvRecSortTypeArr.PushBack("CrowdDensity", jdInfoObj.GetAllocator());
            }

            /*
            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_FR))
            {
                jvRecSortTypeArr.PushBack("FaceAttributes", jdInfoObj.GetAllocator());
            }*/

            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_OD))
            {
                jvRecSortTypeArr.PushBack("VideoTamping", jdInfoObj.GetAllocator());
            }
			if (pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
			{
	        	jvRecSortTypeArr.PushBack("Sound", jdInfoObj.GetAllocator());
			}
			#endif
            if (pIpcJParmManage().getFuncSwitch()->SupportRSD)
            {
                jvRecSortTypeArr.PushBack("RareSound", jdInfoObj.GetAllocator());
            }
            #ifdef _SUPPORT_THERMAL_
            jvRecSortTypeArr.PushBack("FireDetection", jdInfoObj.GetAllocator());
            jvRecSortTypeArr.PushBack("TempMeas", jdInfoObj.GetAllocator());
            #endif
			//jvRecSortTypeArr.PushBack("Others", jdInfoObj.GetAllocator());

            hl::json::Value jvPlaybackRecTypeSortObj(hl::json::kObjectType);
            jvPlaybackRecTypeSortObj.AddMember("all", jvRecSortAllArr, jdInfoObj.GetAllocator());
            jvPlaybackRecTypeSortObj.AddMember("sort_target", jvRecSortTargetArr, jdInfoObj.GetAllocator());
            jvPlaybackRecTypeSortObj.AddMember("sort_type", jvRecSortTypeArr, jdInfoObj.GetAllocator());

            jvDeviceInfoObj.AddMember("playback_rec_type_sort", jvPlaybackRecTypeSortObj, jdInfoObj.GetAllocator());

            
            hl::json::Value jvSpeedPlaybackArr(hl::json::kArrayType);
            hl::json::Value jvSpeedPlaybackArr1(hl::json::kArrayType);
            jvSpeedPlaybackArr1.PushBack("normal", jdInfoObj.GetAllocator());
            jvSpeedPlaybackArr1.PushBack("fast2", jdInfoObj.GetAllocator());
            jvSpeedPlaybackArr1.PushBack("fast4", jdInfoObj.GetAllocator());
            jvSpeedPlaybackArr.PushBack(jvSpeedPlaybackArr1, jdInfoObj.GetAllocator());
            hl::json::Value jvSpeedPlaybackArr2(hl::json::kArrayType);
            jvSpeedPlaybackArr2.PushBack("fast8", jdInfoObj.GetAllocator());
            jvSpeedPlaybackArr.PushBack(jvSpeedPlaybackArr2, jdInfoObj.GetAllocator());
            hl::json::Value jvSpeedPlaybackArr3(hl::json::kArrayType);
            jvSpeedPlaybackArr3.PushBack("fast16", jdInfoObj.GetAllocator());
            jvSpeedPlaybackArr.PushBack(jvSpeedPlaybackArr3, jdInfoObj.GetAllocator());
            jvDeviceInfoObj.AddMember("speed_playback", jvSpeedPlaybackArr, jdInfoObj.GetAllocator());
        }

        
#ifdef SECURE_RSBUFFER
        hl::json::Value jvStreamEncryptionArr(hl::json::kArrayType);
        jvStreamEncryptionArr.PushBack("AES-256-CBC", jdInfoObj.GetAllocator());
        jvDeviceInfoObj.AddMember("stream_encryption", jvStreamEncryptionArr, jdInfoObj.GetAllocator());
#endif

		
		hl::json::Value jvCompressEncodingArr(hl::json::kArrayType);
		jvCompressEncodingArr.PushBack("gzip", jdInfoObj.GetAllocator());
		jvDeviceInfoObj.AddMember("accepted_compress_encoding", jvCompressEncodingArr, jdInfoObj.GetAllocator());

        
        hl::json::Value jvSupportArr(hl::json::kArrayType);

#ifdef _SUPPORT_NETWORK_WIFI_56X_
        if (pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
        {
            jvSupportArr.PushBack("wifi", jdInfoObj.GetAllocator());
			hl::json::Value jvWifiTypeArr(hl::json::kArrayType);
			ReadOnlyparam_t stReadOnly{};
			pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnly);
            switch (stReadOnly.FunctionParam.WifiType)
            {
                case RSWT_RTL8192FU:
                case RSWT_RTL8188FU:
                    jvWifiTypeArr.PushBack("2.4G", jdInfoObj.GetAllocator());
                    break;
                case RSWT_RTL8731BU:
					jvWifiTypeArr.PushBack("2.4G", jdInfoObj.GetAllocator());
					jvWifiTypeArr.PushBack("5G", jdInfoObj.GetAllocator());
					break;
            }
	        
            jvDeviceInfoObj.AddMember("support_wifi_type", jvWifiTypeArr, jdInfoObj.GetAllocator());
        }
#endif

#if !defined(_SDK_SC338Q_64M_)
        if (pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
        {
            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD) &&
                CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_FR))
            {
                jvSupportArr.PushBack("face_management", jdInfoObj.GetAllocator());
            }
            if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
            {
                jvSupportArr.PushBack("license_plate_management", jdInfoObj.GetAllocator());
            }
        }
#endif
		jvSupportArr.PushBack("disarm", jdInfoObj.GetAllocator());
        if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum)
        {
            jvSupportArr.PushBack("manual_alarmout", jdInfoObj.GetAllocator());
        } 
		
        jvDeviceInfoObj.AddMember("support", jvSupportArr, jdInfoObj.GetAllocator());

		
		hl::json::Value jvDevScenesObj(hl::json::kObjectType);
		RsSceneManage::Instance()->GetDevScenesAbility(jvDevScenesObj, jdInfoObj);
		jvDeviceInfoObj.AddMember("scenes", jvDevScenesObj, jdInfoObj.GetAllocator());

        
        hl::json::Value jvMessageTypeArr(hl::json::kArrayType);
        jvMessageTypeArr.PushBack("Motion", jdInfoObj.GetAllocator());
        if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
        {
            jvMessageTypeArr.PushBack("I/O", jdInfoObj.GetAllocator());
        }  
        if (pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
        {
            jvMessageTypeArr.PushBack("Sound", jdInfoObj.GetAllocator());
        }
#ifdef _SUPPORT_INT_V3_
        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
        {
            jvMessageTypeArr.PushBack("Face Detection", jdInfoObj.GetAllocator());
        }
        /*if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_FR))
        {
            jvMessageTypeArr.PushBack("Face Attributes", jdInfoObj.GetAllocator());
        }*/
        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
        {
            jvMessageTypeArr.PushBack("Pedestrian Vehicle", jdInfoObj.GetAllocator());
        }
        
        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
        {
            jvMessageTypeArr.PushBack("Line Crossing", jdInfoObj.GetAllocator());
        }
        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
        {
            jvMessageTypeArr.PushBack("Object Detection", jdInfoObj.GetAllocator());
        }
        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
        {
            jvMessageTypeArr.PushBack("Cross Counting", jdInfoObj.GetAllocator());
        }
        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
        {
            jvMessageTypeArr.PushBack("Crowd Density", jdInfoObj.GetAllocator());
        }
        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
        {
            jvMessageTypeArr.PushBack("Queue Length", jdInfoObj.GetAllocator());
        }
        
        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
        {
            jvMessageTypeArr.PushBack("License Plate", jdInfoObj.GetAllocator());
        }
        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_OD))
        {
            jvMessageTypeArr.PushBack("Video Tampering", jdInfoObj.GetAllocator());
        }
        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_INTRUSION))
        {
            jvMessageTypeArr.PushBack("Intrusion", jdInfoObj.GetAllocator());
        }
        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONENTRANCE))
        {
            jvMessageTypeArr.PushBack("Region Entrance", jdInfoObj.GetAllocator());
        }
        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONEXITING))
        {
            jvMessageTypeArr.PushBack("Region Exiting", jdInfoObj.GetAllocator());
        }
        /*if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
        {
            jvMessageTypeArr.PushBack("", jdInfoObj.GetAllocator());
        }*/
        if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
        {
            jvMessageTypeArr.PushBack("Sound", jdInfoObj.GetAllocator());
        }
#endif
        if(pIpcJParmManage().getFuncSwitch()->SupportRSD)
        {
            jvMessageTypeArr.PushBack("Rare Sound", jdInfoObj.GetAllocator());
        }
        #ifdef _SUPPORT_THERMAL_
            jvMessageTypeArr.PushBack("Fire Detection", jdInfoObj.GetAllocator());
            jvMessageTypeArr.PushBack("TempMeas", jdInfoObj.GetAllocator());
        #endif
        
        if(pIpcJParmManage().getFuncSwitch()->PirEnable)
        {
            jvMessageTypeArr.PushBack("PIRAlarm", jdInfoObj.GetAllocator());
        }
        /*jvMessageTypeArr.PushBack("Storage", jdInfoObj.GetAllocator());
        jvMessageTypeArr.PushBack("Low Battery", jdInfoObj.GetAllocator());
        jvMessageTypeArr.PushBack("Video Loss", jdInfoObj.GetAllocator());
        */
        
        jvDeviceInfoObj.AddMember("alert_message_type", jvMessageTypeArr, jdInfoObj.GetAllocator());

        jdInfoObj.AddMember("device_info", jvDeviceInfoObj, jdInfoObj.GetAllocator());
    }

     
    {
    	hl::json::Value jvChannelInfoArr(hl::json::kArrayType);
		for (int ch = 0; ch < GetMaxChnNum(); ch++)
	    {
	        
	        hl::json::Value jvChannelInfoObj(hl::json::kObjectType);

			const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
			GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);


	        jvChannelInfoObj.AddMember("channel", std::string("CH") + std::to_string(ch + 1), jdInfoObj.GetAllocator());

			std::string chnName(pstOsdParam[ch][OSD_CHN_NAME].Content);
	        if (chnName.empty())
	            chnName = std::string("CH") + std::to_string(ch + 1);

	        jvChannelInfoObj.AddMember("channel_name", chnName, jdInfoObj.GetAllocator());

	        
	        {
	            hl::json::Value jvPreviewStreamArr(hl::json::kArrayType);
	            jvPreviewStreamArr.PushBack("Main", jdInfoObj.GetAllocator());
	            jvPreviewStreamArr.PushBack("Sub", jdInfoObj.GetAllocator());

	            jvChannelInfoObj.AddMember("preview_stream", jvPreviewStreamArr, jdInfoObj.GetAllocator());
	        }

	        
#ifdef SECURE_RSBUFFER
	        hl::json::Value jvStreamEncryptionArr(hl::json::kArrayType);
	        jvStreamEncryptionArr.PushBack("AES-256-CBC", jdInfoObj.GetAllocator());
	        jvChannelInfoObj.AddMember("stream_encryption", jvStreamEncryptionArr, jdInfoObj.GetAllocator());
#endif

	        
	        if (pIpcJParmManage().getFuncSwitch()->DualTalkEnable)
	        {
#if defined(_SDK_SC327DE_128M_) || defined(_SDK_SC335X_16M_)
	            jvChannelInfoObj.AddMember("speak_mode", "Half", jdInfoObj.GetAllocator());
#else
	            jvChannelInfoObj.AddMember("speak_mode", "Full", jdInfoObj.GetAllocator());
#endif
	        }

	        
	        {
	            hl::json::Value jvMirrorArr(hl::json::kArrayType);
	            jvMirrorArr.PushBack("Horizontal", jdInfoObj.GetAllocator());
	            jvMirrorArr.PushBack("Vertical", jdInfoObj.GetAllocator());
	            jvChannelInfoObj.AddMember("mirror_mode", jvMirrorArr, jdInfoObj.GetAllocator());
	        }

	        
#ifdef _SUPPORT_DEVICE_PTZ_CONSUMER_
	        if(pIpcJParmManage().getFuncSwitch()->SupportPTZ)
	        {
	            hl::json::Value jvPtzArr(hl::json::kArrayType);
	            jvPtzArr.PushBack("PTZ Control", jdInfoObj.GetAllocator());
	            jvPtzArr.PushBack("Keep Watch", jdInfoObj.GetAllocator());
	            jvChannelInfoObj.AddMember("ptz_mode", jvPtzArr, jdInfoObj.GetAllocator());

	            
	            jvChannelInfoObj.AddMember("panorama_angle", 20, jdInfoObj.GetAllocator());
	        }
#else
            if (pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable || pIpcJParmManage().getFuncSwitch()->SupportRSFocus || pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
            {
            	hl::json::Value jvPtzArr(hl::json::kArrayType);
	            jvPtzArr.PushBack("PTZ Control", jdInfoObj.GetAllocator());
                jvChannelInfoObj.AddMember("ptz_version", "ptz2.0", jdInfoObj.GetAllocator());
				jvChannelInfoObj.AddMember("ptz_mode", jvPtzArr, jdInfoObj.GetAllocator());
            }
#endif

	        
	        {
	            hl::json::Value jvSupportArr(hl::json::kArrayType);

	            if (pIpcJParmManage().getFuncSwitch()->AudioShowFlag)
	            {
	                jvSupportArr.PushBack("audio_in", jdInfoObj.GetAllocator());
	            }
                
#ifdef _SUPPORT_THERMAL_
                if(ch == 0 && (pIpcJParmManage().getFuncSwitch()->FloodLightFlag))
#else
	            if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag)
#endif
	            {
	                jvSupportArr.PushBack("spotlight", jdInfoObj.GetAllocator());
	            }

	            if (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable)
	            {
	                jvSupportArr.PushBack("redblue_light", jdInfoObj.GetAllocator());
	            }

	            if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
	            {
	                jvSupportArr.PushBack("siren", jdInfoObj.GetAllocator());
	            }

#ifdef _SUPPORT_DEVICE_PTZ_CONSUMER_
	            if(pIpcJParmManage().getFuncSwitch()->SupportPTZ)
	            {
	                jvSupportArr.PushBack("panorama", jdInfoObj.GetAllocator());
	            }
#endif

#ifdef _SUPPORT_SYSTEM_LULLABY_
	            if(pIpcJParmManage().getFuncSwitch()->SupportLullaby)
	            {
	                jvSupportArr.PushBack("lullaby", jdInfoObj.GetAllocator());
	            }
#endif
	            if(pIpcJParmManage().getFuncSwitch()->SupportInprivateMode)
	            {
	                jvSupportArr.PushBack("privacy", jdInfoObj.GetAllocator());
	            }

				if(pIpcJParmManage().getFuncSwitch()->SupportBabyMode)
	            {
	                jvSupportArr.PushBack("baby_mode", jdInfoObj.GetAllocator());
	            }

                if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_CC))
                {
                    jvSupportArr.PushBack("cross_counting", jdInfoObj.GetAllocator());
                }

                if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_CC))
                {
                    jvSupportArr.PushBack("heat_map", jdInfoObj.GetAllocator());
                }

				if (pIpcJParmManage().getFuncSwitch()->FishEyeResolutionEnable)
				{
				   jvSupportArr.PushBack("fisheye", jdInfoObj.GetAllocator());
				}

	            jvChannelInfoObj.AddMember("support", jvSupportArr, jdInfoObj.GetAllocator());
	        }

			
			if(GetMaxChnNum() > 1)
	        {
				hl::json::Value jvChnScenesObj(hl::json::kObjectType);
				RsSceneManage::Instance()->GetChnScenesAbility(jvChnScenesObj, jdInfoObj, ch);
				jvChannelInfoObj.AddMember("scenes", jvChnScenesObj, jdInfoObj.GetAllocator());
			}
	        jvChannelInfoArr.PushBack(jvChannelInfoObj, jdInfoObj.GetAllocator());
		}
		jdInfoObj.AddMember("channel_info", jvChannelInfoArr, jdInfoObj.GetAllocator());
    }

    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    jdInfoObj.Accept(writer);

    CDEBUG(DBG_COLOR_PURPLE, "%s", buffer.GetString());

    return buffer.GetString();
}

void RsCloud::QRCodeRequestTimeout()
{
    if (!m_bPrepareAdd)
        return;
    m_bPrepareAdd = false;
    Stop(false);
    m_stDynamicQRCode.CreateTimeOut();
    CDEBUG(DBG_COLOR_PURPLE, "prepare dynamic add timeout!\n");
}

void RsCloud::changeDevInfo()
{
	std::string strDevInfo = ConstructDevAndChnInfo();
	const std::shared_ptr<std::string> pstrDevInfo = std::make_shared<std::string>(strDevInfo);
    cloud_pro::upload_dev_info(pstrDevInfo);
}

