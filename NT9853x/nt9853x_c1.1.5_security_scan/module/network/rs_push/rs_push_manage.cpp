#include <boost/typeof/typeof.hpp>
#include <boost/asio/steady_timer.hpp>
#include <rapidjson/document.h>
#include <dev_cloud/device_operate.h>
#include <vector>
#include "rs_push_manage.h"
#include "hddmanage.h"
#include "disarmmanage.h"
#ifdef _SUPPORT_INT_V3_
#include "intelligent.h"
#ifndef __PLATFORM_NT9856X__
#include "aidbengine.h"
#endif
#endif
#include "json_param_manage.h"
#include "product_category_manage.h"

using namespace std;
using namespace rapidjson;

#ifdef USE_IOSERVICE_POOL
RsPushManage::RsPushManage():m_bInit(false), m_bcbNeedInit(true), m_s32PushReadBit(MAX_CHN_NUM), 
		m_u32ReadIndex(0), m_u32ReadPos(0), m_HandleTimer(IoSThreadPool::get_io_service())
#else
RsPushManage::RsPushManage():m_bInit(false), m_bcbNeedInit(true), m_s32PushReadBit(MAX_CHN_NUM), 
		m_u32ReadIndex(0), m_u32ReadPos(0), m_HandleTimer(RsPushService::get_io_service())
#endif
{
	m_pushSessionId = newEventManage::instance().CreateSid(); 
	m_subscribeType[SUBS_MOTION] = 1;
	m_subscribeType[SUBS_IO] = 1;
	m_subscribeType[SUBS_SOUND_DETECTION] = 1;
	m_subscribeType[SUBS_MOTION_PIR] = 1;
	m_subscribeType[SUBS_VIDEO_HIDE] = 1;
	m_subscribeType[SUBS_INT_MANAGE] = 1;
	m_subscribeType[SUBS_HDDSTATUS_REGULAR] = 1;
	m_subscribeType[SUBS_FACEGROUP_REPORT] = 1;
	m_subscribeType[SUBS_PLATEGROUP_REPORT] = 1;
#if defined(_SUPPORT_THERMAL_)
	m_subscribeType[SUBS_FIRE] = 1;
	m_subscribeType[SUBS_MEASURE] = 1;
#endif
#ifdef USE_IOSERVICE_POOL
	IoSThreadPool::async_call(std::bind(&RsPushManage::Go, this));
#else
	RsPushService::async_call(std::bind(&RsPushManage::Go, this));
#endif
	pthread_mutex_init(&m_pushCallbackLock, NULL);
	pthread_mutex_init(&m_MobilePushInfoLock, NULL);

}

std::string RsPushManage::GetMobilePushInfoJson()
{
	return m_MobilePushInfo_Json;
}

void RsPushManage::SetMobilePushInfoJson(const std::string& str)
{
	pthread_mutex_lock(&m_MobilePushInfoLock);
	m_MobilePushInfo_Json = str;
	pthread_mutex_unlock(&m_MobilePushInfoLock);
}

void RsPushManage::Go()
{
	this->StartTimerAlarmDeal();
}

void RsPushManage::StartTimerAlarmDeal()
{
	m_HandleTimer.expires_after(boost::asio::chrono::seconds(4));
	m_HandleTimer.async_wait(std::bind(&RsPushManage::OnTimerAlarmDeal, this));
}

void RsPushManage::OnTimerAlarmDeal()
{
	AlarmDealHandle();
	this->StartTimerAlarmDeal();
}

void RsPushManage::StartUUIDService()
{
    ReadOnlyparam_t stReadOnlyparam;
    pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);

	std::string uuid = (char *)stReadOnlyparam.UUID;
	std::string privkey = (char *)stReadOnlyparam.PrivateKey;

#if defined(_SDK_SC335X_16M_) 
	dev_auth_service::curl_handler_setopt(CURLOPT_CAINFO, (char *)"/plugs/335_file/setting/cacert.pem");
#else
	dev_auth_service::curl_handler_setopt(CURLOPT_CAINFO, (char *)"/mnt/setting/cacert.pem");
#endif
	sleep(1);
	//dev_auth_service::curl_handler_setopt(CURLOPT_VERBOSE,1);
	//sleep(1);
	std::string strdomain;
	if(PS_STATE_MATCHED == ProductCategoryManage::Instance()->GetProductCategoryState())
	{
		if(PROGRAM_SIGN_C3 == ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PROGRAM_SIGN))
		{
			if(memcmp(uuid.c_str(), "opru", 4) == 0)
			{
				strdomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PUSH_DOMAIN_NAME);
			}
			else
			{
				strdomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_OLD_PUSH_DOMAIN_NAME);
			}
		}
		else if(PROGRAM_SIGN_C2 == ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PROGRAM_SIGN))	//RP
		{
			if(memcmp(uuid.c_str(), "scyz", 4) == 0)
			{
				strdomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PUSH_DOMAIN_NAME);
			}
			else
			{
				strdomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_OLD_PUSH_DOMAIN_NAME);
			}
		}
		else	//GP
		{
			strdomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PUSH_DOMAIN_NAME);
		}
	}
	else if(PC_STATE_UNBURNED == ProductCategoryManage::Instance()->GetProductCategoryState())
	{
		strdomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_OLD_PUSH_DOMAIN_NAME);
	}
	else if(PC_STATE_MISMATCHED == ProductCategoryManage::Instance()->GetProductCategoryState())
	{
		strdomain = " ";
		CDEBUG(DBG_COLOR_BLUE, "Product category not match :PC_STATE_MISMATCHED!!!!");
		return;
	}

	strdomain += ":443";
	dev_auth_service::init(uuid, privkey, strdomain.c_str());
	sleep(1);
    DEBUG("CheckPrivateKey, uuid[%s] strdomain[%s] PrivateKey[%s] is running.", uuid.c_str(), strdomain.c_str(), privkey.c_str());
}

bool RsPushManage::InitPushConfig()
{
	if(!m_bInit)
	{
		StartUUIDService();
		newEventManage::instance().subscribe(m_pushSessionId, m_u32ReadIndex, m_u32ReadPos, m_subscribeType, NO_SNAP, false, 60);
		sleep(1); 
		GetJsonData();
#if defined(_SDK_SC335X_16M_) 	
		dev_push_service::curl_handler_setopt(CURLOPT_CAINFO, (char *)"/plugs/335_file/setting/cacert.pem");
#else
		dev_push_service::curl_handler_setopt(CURLOPT_CAINFO, (char *)"/mnt/setting/cacert.pem");
#endif
		//std::string strdomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PUSH_DOMAIN_NAME);
		ReadOnlyparam_t stReadOnlyparam;
		pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);

		std::string uuid = (char *)stReadOnlyparam.UUID;
		std::string strdomain;
		if(PS_STATE_MATCHED == ProductCategoryManage::Instance()->GetProductCategoryState())
		{
			if(PROGRAM_SIGN_C3 == ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PROGRAM_SIGN))
			{
				if(memcmp(uuid.c_str(), "opru", 4) == 0)
				{
					strdomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PUSH_DOMAIN_NAME);
				}
				else
				{
					strdomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_OLD_PUSH_DOMAIN_NAME);
				}
			}
			else if(PROGRAM_SIGN_C2 == ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PROGRAM_SIGN))	//RP
			{
				if(memcmp(uuid.c_str(), "scyz", 4) == 0)
				{
					strdomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PUSH_DOMAIN_NAME);
				}
				else
				{
					strdomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_OLD_PUSH_DOMAIN_NAME);
				}
			}
			else	//GP or RP
			{
				strdomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_PUSH_DOMAIN_NAME);
			}
		}
		else if(PC_STATE_UNBURNED == ProductCategoryManage::Instance()->GetProductCategoryState())
		{
			strdomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_OLD_PUSH_DOMAIN_NAME);
		}
		else if(PC_STATE_MISMATCHED == ProductCategoryManage::Instance()->GetProductCategoryState())
		{
			strdomain = " ";
			CDEBUG(DBG_COLOR_BLUE, "Product category not match :PC_STATE_MISMATCHED!!!!");
		}
		strdomain += ":443";
		
		dev_push_service::init(std::bind(&RsPushManage::GetAlarmMsg, this, std::placeholders::_1), 
							std::bind(&RsPushManage::NetToParamFunc, this, std::placeholders::_1), 
							strdomain.c_str(), MAX_CHN_NUM, 20*MAX_CHN_NUM, 3*MAX_CHN_NUM);
	    dev_push_service::update(m_MobilePushInfo_Json,true);
		m_bInit = true;
		DEBUG("m_MobilePushInfo_Json is %s ...", m_MobilePushInfo_Json.c_str());
	}
	return true;
}

void RsPushManage::AlarmDealHandle()
{
	pthread_mutex_lock(&m_pushCallbackLock);
	if(m_bcbNeedInit)
    {
        m_pushCallback = NULL;
        m_bcbNeedInit = false;
    }
	 
    if(m_pushCallback != NULL)
    {
    	pthread_mutex_unlock(&m_pushCallbackLock);
		GetAlarmMsg(m_pushCallback);
		pthread_mutex_lock(&m_pushCallbackLock);
    }
	pthread_mutex_unlock(&m_pushCallbackLock);
}

void RsPushManage::GetJsonData()
{
	hl::json::document spcltmpDom;
	std::string mb_str;
	GetStrParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_MOBILEINFO, &mb_str);
	spcltmpDom.Parse(mb_str.c_str());
	if(spcltmpDom.IsObject())
	{
		BOOST_AUTO(iter_mobileInfo, spcltmpDom.FindMember("MobileInfo"));
		if(iter_mobileInfo == spcltmpDom.MemberEnd())
		{
			hl::json::Value arrPushInfo(hl::json::kArrayType);
			spcltmpDom.AddMember("MobileInfo", arrPushInfo, spcltmpDom.GetAllocator());
		}
		BOOST_AUTO(iter_notificationInfo, spcltmpDom.FindMember("Notification"));
		if(iter_notificationInfo == spcltmpDom.MemberEnd())
		{
			rapidjson::Value notificationobj(rapidjson::kObjectType);
			notificationobj.AddMember("notification_interval_switch", false, spcltmpDom.GetAllocator());
			notificationobj.AddMember("notification_interval", 1, spcltmpDom.GetAllocator());
			spcltmpDom.AddMember("Notification", notificationobj, spcltmpDom.GetAllocator());
		}
		else if(iter_notificationInfo->value.IsObject())
		{
			
			BOOST_AUTO(iter_notificationInterval, iter_notificationInfo->value.FindMember("notification_interval"));
			if(iter_notificationInterval != iter_notificationInfo->value.MemberEnd() && iter_notificationInterval->value.IsString())
			{
				iter_notificationInfo->value.RemoveMember("notification_interval");
				iter_notificationInfo->value.AddMember("notification_interval", 1, spcltmpDom.GetAllocator());
				CDEBUG(DBG_COLOR_YELLOW, "modify notification_interval type!!!");
			}
		}
		

		BOOST_AUTO(iter_filterInfo, spcltmpDom.FindMember("Filter"));
		if(iter_filterInfo == spcltmpDom.MemberEnd())
		{
			hl::json::Value key, value;
			rapidjson::Value filterobj(rapidjson::kObjectType);

			std::vector<std::string> FilterMemName;
			FilterMemName.clear();
			FilterMemName.push_back("StorageNull");
			FilterMemName.push_back("Motion");
			if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
			{
				FilterMemName.push_back("IOAlarm");
			}  
			if(pIpcJParmManage().getFuncSwitch()->PirEnable)
			{
				FilterMemName.push_back("PIRAlarm");
			}
			if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
			{
				FilterMemName.push_back("SD");
			}

    #ifdef _SUPPORT_INT_V3_
			if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
			{
				FilterMemName.push_back("FD");
			}
			if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_FR))
			{
				FilterMemName.push_back("AD");
				FilterMemName.push_back("AiFaceDetection");
			}
			if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
			{
				FilterMemName.push_back("PD&VD");
			}
			
			if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_MULTITYPE))
			{
				FilterMemName.push_back("MULTITYPE");
			}
			if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
			{
				FilterMemName.push_back("PID");
			}
			if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
			{
				FilterMemName.push_back("LCD");
			}
			if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
			{
				FilterMemName.push_back("SOD");
			}
			if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
			{
				FilterMemName.push_back("CC");
			}
			if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
			{
				FilterMemName.push_back("CD");
			}
			if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
			{
				FilterMemName.push_back("QD");
			}
			
			if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
			{
				FilterMemName.push_back("LPD");
				FilterMemName.push_back("LPR");
			}
			if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_OD))
			{
				 FilterMemName.push_back("VT");
			}
			if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_INTRUSION))
			{
				FilterMemName.push_back("Intrusion");
			}
			if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONENTRANCE))
			{
				  FilterMemName.push_back("RegionEntrance");
			}
			if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONEXITING))
			{
				FilterMemName.push_back("RegionExiting");
			}
    #endif
		#ifdef _SUPPORT_THERMAL_
			FilterMemName.push_back("FireDetection");
			FilterMemName.push_back("TempMeas");
		#endif
			if(pIpcJParmManage().getFuncSwitch()->SupportRSD)
			{
				FilterMemName.push_back("RSD");
			}

			FilterMemName.push_back("TF");
			FilterMemName.push_back("TL");
			FilterMemName.push_back("TM");
			FilterMemName.push_back("TP");
			FilterMemName.push_back("AiFace");
			FilterMemName.push_back("AiHuman");
			FilterMemName.push_back("AiFace");
			FilterMemName.push_back("AiVehicle");
			FilterMemName.push_back("LowBattery");
			FilterMemName.push_back("PD");
			FilterMemName.push_back("Person");	 
			FilterMemName.push_back("VideoLoss");

			for (int i = 0; i <FilterMemName.size(); i++)
			{
				std::string keyStr =FilterMemName.at(i);

				key.SetString(rapidjson::StringRef(keyStr.c_str()), spcltmpDom.GetAllocator());
				value.SetObject(); 
				if (keyStr == "AiFaceDetection")
				{
				#ifndef __PLATFORM_NT9856X__
					hl::json::Value faceGrps(rapidjson::kArrayType);
                    if (AIDBEngine::self())
                    {
    					SGVector<SharedDLGroup> faceGroups(AIDBEngine::self()->getFaceGroupConfigs(0x1 << DLDT_Face, false, false));
    					for (int gi = 0; gi < faceGroups.size(); gi++) 
    					{
    						hl::json::Value grp(rapidjson::kObjectType);
    						hl::json::Value ChnArray(hl::json::kArrayType);
    						for(int ch = 0; ch < MAX_CHN_NUM; ch++)
    						{
    							ChnArray.PushBack(ch, spcltmpDom.GetAllocator());
    						}
    						grp.AddMember("Channel", ChnArray, spcltmpDom.GetAllocator());
    						grp.AddMember("Name", std::string(faceGroups[gi]->Name), spcltmpDom.GetAllocator());
    						faceGrps.PushBack(grp, spcltmpDom.GetAllocator());
    					}
                    }
					value.AddMember("Group", faceGrps, spcltmpDom.GetAllocator());
				#endif
				}
				else if (keyStr == "LPR")
				{
				#ifndef __PLATFORM_NT9856X__
					hl::json::Value plateGrps(rapidjson::kArrayType);
					SGVector<SharedDLGroup> pltGroups(AIDBEngine::self()->getPlateGroupConfigs());
					for (int gi = 0; gi < pltGroups.size(); gi++) 
					{
						hl::json::Value grp(rapidjson::kObjectType);
						hl::json::Value ChnArray(hl::json::kArrayType);
						for(int ch = 0; ch < MAX_CHN_NUM; ch++)
						{
							ChnArray.PushBack(ch, spcltmpDom.GetAllocator());
						}
						grp.AddMember("Channel", ChnArray, spcltmpDom.GetAllocator());
						grp.AddMember("Name", std::string(pltGroups[gi]->Name), spcltmpDom.GetAllocator());
						plateGrps.PushBack(grp, spcltmpDom.GetAllocator());
					}
					value.AddMember("Group", plateGrps, spcltmpDom.GetAllocator());
				#endif
				}
				else if(keyStr != "StorageNull")
				{
					rapidjson::Value CHN(rapidjson::kArrayType);
					for(int ch = 0; ch < MAX_CHN_NUM; ch++)
						CHN.PushBack(ch, spcltmpDom.GetAllocator());
					value.AddMember("Channel", CHN, spcltmpDom.GetAllocator());
				}
				filterobj.AddMember(key, value, spcltmpDom.GetAllocator()); 
			}

			spcltmpDom.AddMember("Filter", filterobj, spcltmpDom.GetAllocator());
		}

		rapidjson::StringBuffer Mb_buffer;
		rapidjson::Writer<rapidjson::StringBuffer>	Mb_writer(Mb_buffer);
		spcltmpDom.Accept(Mb_writer);
		mb_str = Mb_buffer.GetString();
		pthread_mutex_lock(&m_MobilePushInfoLock);
		m_MobilePushInfo_Json = mb_str;
		pthread_mutex_unlock(&m_MobilePushInfoLock);
		SET_STR_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_MOBILEINFO, &mb_str, false);  
	}
}

bool RsPushManage::NetToParamFunc(const std::string &token)
{
	std::string invalidToken;
	std::string invalidUuid;
	std::string tokenFormFlash;
	std::string uuidFormFlash;
	int saveFlashflag = 0;
	
	Document documentInvalid;
	documentInvalid.Parse(token.c_str());
	DEBUG("net_to_param  ok ...token:%s",token.c_str());
	Document documentAll;
	documentAll.Parse(m_MobilePushInfo_Json.c_str());
	if(documentInvalid.IsObject() && documentAll.IsObject())
	{
		BOOST_AUTO(iter_mobileinfo, documentAll.FindMember("MobileInfo"));
		if(iter_mobileinfo != documentAll.MemberEnd() && iter_mobileinfo->value.IsArray())
		{
			//do nothing
		}
		else
		{
			return true;
		}
		
		BOOST_AUTO(iter_errmobile, documentInvalid.FindMember("InvalidMobileTokens"));
		if(iter_errmobile != documentInvalid.MemberEnd() && iter_errmobile->value.IsArray())
		{
			BOOST_AUTO(iter_errarray_begin, iter_errmobile->value.Begin());
			for(; iter_errarray_begin != iter_errmobile->value.End(); iter_errarray_begin++)
			{
				BOOST_AUTO(iter_errtoken, iter_errarray_begin->FindMember("Token"));
				if(iter_errtoken != iter_errarray_begin->MemberEnd() && iter_errtoken->value.IsString())
				{
					invalidToken = iter_errtoken->value.GetString();
				}
				else
				{
					continue;
				}

				BOOST_AUTO(iter_erruuid, iter_errarray_begin->FindMember("UUID"));
				if(iter_erruuid != iter_errarray_begin->MemberEnd() && iter_erruuid->value.IsString())
				{
					invalidUuid= iter_erruuid->value.GetString();
				}
				else
				{
					continue;
				}

				BOOST_AUTO(iter_array_begin, iter_mobileinfo->value.Begin());
				for(; iter_array_begin != iter_mobileinfo->value.End(); iter_array_begin++)
				{
					BOOST_AUTO(iter_mobile, iter_array_begin->FindMember("Mobile"));
					if(iter_mobile != iter_array_begin->MemberEnd() && iter_mobile->value.IsObject())
					{
						BOOST_AUTO(iter_flashtoken, iter_mobile->value.FindMember("Token"));
						if(iter_flashtoken != iter_mobile->value.MemberEnd() && iter_flashtoken->value.IsString())
						{
							tokenFormFlash = iter_flashtoken->value.GetString();
						}
						else
						{
							continue;
						}

						BOOST_AUTO(iter_flashuuid, iter_mobile->value.FindMember("UUID"));
						if(iter_flashuuid != iter_mobile->value.MemberEnd() && iter_flashuuid->value.IsString())
						{
							uuidFormFlash = iter_flashuuid->value.GetString();
						}
						else
						{
							continue;
						}
						
						if(tokenFormFlash == invalidToken && uuidFormFlash == invalidUuid)
						{
							iter_array_begin = iter_mobileinfo->value.Erase(iter_array_begin);
							saveFlashflag = 1;
							break;
						}
					}
					else
					{
						continue;
					}
				}
			}
		}
		else
		{
			return true;
		}
	}
	else
	{
		if(documentInvalid.IsObject())
			return true;
		else
			return false;
	}

	if(saveFlashflag == 0)
	{
		DEBUG("token mismatching! do not save flash!");
		return false;
	}

	hl::json::document spcltmpDom;	//transfer mb_str
	std::string mb_str;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_MOBILEINFO, mb_str);
	spcltmpDom.Parse(mb_str.c_str());
	BOOST_AUTO(iter_mobileinfotmp, documentAll.FindMember("MobileInfo"));
	if(iter_mobileinfotmp != documentAll.MemberEnd() && iter_mobileinfotmp->value.IsArray())
	{
		Value mobileInfoValue;
		mobileInfoValue.SetArray();
		mobileInfoValue.CopyFrom(iter_mobileinfotmp->value, spcltmpDom.GetAllocator());
		BOOST_AUTO(iter_flashmobileinfo, spcltmpDom.FindMember("MobileInfo"));
		if(iter_flashmobileinfo != spcltmpDom.MemberEnd() && iter_flashmobileinfo->value.IsArray())
		{
			spcltmpDom.RemoveMember("MobileInfo");
			spcltmpDom.AddMember("MobileInfo", mobileInfoValue, spcltmpDom.GetAllocator());
		}
		else
		{
			spcltmpDom.AddMember("MobileInfo", mobileInfoValue, spcltmpDom.GetAllocator());
		}
	}
	else
	{
		return true;
	}

	rapidjson::StringBuffer Mb_buffer;
	rapidjson::Writer<rapidjson::StringBuffer>	Mb_writer(Mb_buffer);
	spcltmpDom.Accept(Mb_writer);
	mb_str = Mb_buffer.GetString();
	pthread_mutex_lock(&m_MobilePushInfoLock);
	m_MobilePushInfo_Json = mb_str;
	dev_push_service::update(m_MobilePushInfo_Json,true);
	pthread_mutex_unlock(&m_MobilePushInfoLock);
					
	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_MOBILEINFO, mb_str, true);	
	return true;
}

void RsPushManage::GetAlarmMsg(const dev_push_service::get_push_msg_cb_type& f)
{	
	hl::json::document dom;
	std::string pushInfo;
	bool needRead = false;
	ALARM_INFO_S m_stP2PAlarmInfo;
	rs_memset_s(&m_stP2PAlarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
	const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
	GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);

	hl::json::document::AllocatorType &allocator = dom.GetAllocator();
	do
	{
		if(m_s32PushReadBit >= MAX_CHN_NUM)
		{
			int ret = 0;
			std::vector<std::shared_ptr<newAlarmBase>> eventV = newEventManage::instance().takeAlarm(m_pushSessionId, m_u32ReadIndex, m_u32ReadPos, ret, 2000, true);
			if(ret == -1) 
			{
				m_u32ReadIndex = 0;
				newEventManage::instance().subscribe(m_pushSessionId, m_u32ReadIndex, m_u32ReadPos, m_subscribeType, NO_SNAP, false, 60);
			}

			if(eventV.empty()) 
			{
				pthread_mutex_lock(&m_pushCallbackLock);
				m_pushCallback = f;
				m_bcbNeedInit = RS_FALSE;
				pthread_mutex_unlock(&m_pushCallbackLock);
				return;
			}
			else
			{
				/*if (DisarmManage::Instance()->CheckMobilePush())
                {
                    pthread_mutex_lock(&m_pushCallbackLock);
                    m_pushCallback = f;
                    m_bcbNeedInit = RS_FALSE;
                    pthread_mutex_unlock(&m_pushCallbackLock);
                    return;
                }*/
                if (DisarmManage::Instance()->CheckNvrDisarm())
                {
                    if (DisarmManage::Instance()->CheckMobilePush())
                    {
                        pthread_mutex_lock(&m_pushCallbackLock);
						m_pushCallback = f;
						m_bcbNeedInit = RS_FALSE;
						pthread_mutex_unlock(&m_pushCallbackLock);
				        return;
                    }
                }
                else
                {
                    if (DisarmManage::Instance()->CheckMobilePush() && pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUM_DISARMING, 0))
				    {
				    	pthread_mutex_lock(&m_pushCallbackLock);
						m_pushCallback = f;
						m_bcbNeedInit = RS_FALSE;
						pthread_mutex_unlock(&m_pushCallbackLock);
				        return;
				    }
                }

				if(!eventV.empty())
				{
			        std::shared_ptr<newAlarmBase> AlarmBase = eventV[0];
					if (AlarmBase->getAlarmType() != ALARMEVENT)
					{
						pthread_mutex_lock(&m_pushCallbackLock);
						m_pushCallback = f;
						m_bcbNeedInit = RS_FALSE;
						pthread_mutex_unlock(&m_pushCallbackLock);
						return;
					}
			        eventV.erase(eventV.begin());
					std::shared_ptr<newAlarmEvent> newAlarmEventInfo =  std::dynamic_pointer_cast<newAlarmEvent>(AlarmBase);
	            	m_stP2PAlarmInfo = *(newAlarmEventInfo->getEventInfo());
				}
				
				m_bcbNeedInit = RS_TRUE;
				needRead = false;
			}

			BOOST_AUTO(iter_type, dom.FindMember("Type"));
			
			if(iter_type != dom.MemberEnd() && iter_type->value.IsString())
			{
				dom.RemoveMember("Type");
			}

			m_s32PushReadBit = 0;
		}

		switch(m_stP2PAlarmInfo.AlarmType)
		{
			case MOTION_PIR_ALARM_E:
			{
				if(m_stP2PAlarmInfo.GeneralAlarm.s32Status)
				{
					dom.AddMember("Type", "PIRAlarm", allocator);
					GetAlarmChnInfo(dom, needRead, allocator, m_stP2PAlarmInfo);
				}
				else
				{
					dom.AddMember("Type", "NULL", allocator);
					m_s32PushReadBit = MAX_CHN_NUM;
					needRead = true;
				}

				break;
			}
			case IO_ALARM_E:
			{
				if(m_stP2PAlarmInfo.GeneralAlarm.s32Status)
				{
					dom.AddMember("Type", "IOAlarm", allocator);
					GetAlarmChnInfo(dom, needRead, allocator, m_stP2PAlarmInfo);
				}
				else
				{
					dom.AddMember("Type", "NULL", allocator);
					m_s32PushReadBit = MAX_CHN_NUM;
					needRead = true;
				}

				break;
			}
			case MOTION_ALARM_E:
			{
				if(m_stP2PAlarmInfo.GeneralAlarm.s32Status)
				{
					dom.AddMember("Type", "Motion", allocator);
					GetAlarmChnInfo(dom, needRead, allocator, m_stP2PAlarmInfo);
				}
				else
				{
					dom.AddMember("Type", "NULL", allocator);
					m_s32PushReadBit = MAX_CHN_NUM;
					needRead = true;
				}
				
				break;
			}
			case SOUND_DETECTION_E: 
			{
				if(m_stP2PAlarmInfo.GeneralAlarm.s32Status)
				{
					dom.AddMember("Type", "SD", allocator);
					GetAlarmChnInfo(dom, needRead, allocator, m_stP2PAlarmInfo);
				}
				else
				{
					dom.AddMember("Type", "NULL", allocator);
					m_s32PushReadBit = MAX_CHN_NUM;
					needRead = true;
				}

				break;
			}
			case VIDEO_HIDE_ALARM_E:
			{
				if(m_stP2PAlarmInfo.GeneralAlarm.s32Status)
				{
					dom.AddMember("Type", "VT", allocator);
					GetAlarmChnInfo(dom, needRead, allocator, m_stP2PAlarmInfo);
				}
				else
				{
					dom.AddMember("Type", "NULL", allocator);
					m_s32PushReadBit = MAX_CHN_NUM;
					needRead = true;
				}

				break;
			}
			case HDDSTATUS_REGULAR_ALARM_E:
			{
				std::string hddSn;
				hddSn = (char *)m_stP2PAlarmInfo.HddStatusAlarm.HddSN;
				if(m_stP2PAlarmInfo.HddStatusAlarm.HddStatus == HDDS_OK)
				{
					dom.AddMember("Type", "StorageOk", allocator);
					dom.AddMember("HDDSN", hddSn, allocator);
				}
				else if (m_stP2PAlarmInfo.HddStatusAlarm.HddStatus == HDDSTATUS_LIMIT)
				{
					dom.AddMember("Type", "StorageLimit", allocator);
					dom.AddMember("HDDSN", hddSn, allocator);
				}
				else
				{
					dom.AddMember("Type", "StorageNull", allocator);
					dom.AddMember("HDDSN", hddSn, allocator);
				}
				dom.AddMember("MaxForcePush", 1, allocator);
				m_s32PushReadBit = MAX_CHN_NUM;
				break;
			}
	#if defined(_SUPPORT_INT_V3_)
			case INT_MANAGE_ALARM_E:
			{
				RefineintTypes(dom, m_stP2PAlarmInfo.GeneralAlarm.s32Status, m_stP2PAlarmInfo.GeneralAlarm.u32SmartType, needRead, &m_stP2PAlarmInfo);
				break;
			}
			case FACE_GROUP_ALARM_REPORT_E:
            {
            	dom.AddMember("Type", "AiFaceDetection", allocator);
				GetAlarmChnInfo(dom, needRead, allocator, m_stP2PAlarmInfo);
            	break;
			}
			case PLATE_GROUP_ALARM_REPORT_E:
            {
            	dom.AddMember("Type", "LPR", allocator);
				GetAlarmChnInfo(dom, needRead, allocator, m_stP2PAlarmInfo);
            	break;
			}
	#endif
			default:
			{
				dom.AddMember("Type", "NULL", allocator);
				m_s32PushReadBit = MAX_CHN_NUM;
				needRead = true;
				break;
			}
		}
	}while(needRead);

	RS_S8 time[64] = {0};
	RS_S8 mac[32] = {0};
	rs_sprintf_s(time, sizeof(time), "%04d-%02d-%02d %02d:%02d:%02d", m_stP2PAlarmInfo.AlarmTime.year, m_stP2PAlarmInfo.AlarmTime.month, m_stP2PAlarmInfo.AlarmTime.day, \
		m_stP2PAlarmInfo.AlarmTime.hour, m_stP2PAlarmInfo.AlarmTime.minute, m_stP2PAlarmInfo.AlarmTime.second);
	std::string timeString = time;
	dom.AddMember("Time", timeString, allocator);
	
	std::string deviceNameString = pstKeyParam->DeviceName;
	dom.AddMember("DeviceName", deviceNameString, allocator);

#ifdef _SUPPORT_NETWORK_WIFI_
	RS_U8 tMacAddr[6],tIPAddr[4],tNetMask[4];
	if(-1 == GetNetworkState(NULL, NULL, tIPAddr, tNetMask, NULL, "eth0"))
	{		
		GetNetworkState(tMacAddr, NULL, tIPAddr, NULL, NULL, "wlan0");
		rs_sprintf_s(mac, sizeof(mac), "%02X-%02X-%02X-%02X-%02X-%02X", \
								(tMacAddr[0] & 0xFF), (tMacAddr[1] & 0xFF), \
								(tMacAddr[2] & 0xFF), (tMacAddr[3] & 0xFF), \
								(tMacAddr[4] & 0xFF), (tMacAddr[5] & 0xFF));
	}
	else
#endif
	{			
		rs_sprintf_s(mac, sizeof(mac), "%02X-%02X-%02X-%02X-%02X-%02X", \
			(pstKeyParam->MacAddr[0] & 0xFF), (pstKeyParam->MacAddr[1] & 0xFF), \
			(pstKeyParam->MacAddr[2] & 0xFF), (pstKeyParam->MacAddr[3] & 0xFF), \
			(pstKeyParam->MacAddr[4] & 0xFF), (pstKeyParam->MacAddr[5] & 0xFF));
	}
	std::string macString = mac;
	dom.AddMember("PushID", macString, allocator);

	int timeDiff = 0;
	GetTimeDiff(timeDiff);
	dom.AddMember("TimeDiff", timeDiff, allocator);

	StringBuffer buffer;
	Writer<StringBuffer>  writer(buffer);
	dom.Accept(writer);
	pushInfo = buffer.GetString();
	if(f)
	{
		CDEBUG(DBG_COLOR_PURPLE, "   pushInfo:%s ", pushInfo.c_str());
		f(pushInfo);
	}

	return ;
}

void RsPushManage::RefineintTypes(hl::json::document& dom, RS_S32 status, RS_U32 SmartType, bool needRead, ALARM_INFO_S *stP2PAlarmInfo)
{
	hl::json::document::AllocatorType &allocator = dom.GetAllocator();
	DEBUG("SmartType:%d", SmartType);
	switch(SmartType)
	{
		case (1 << INT_STAT_LCD):
		{		
			if(status)
			{
				dom.AddMember("Type", "LCD", allocator);
				GetAlarmChnInfo(dom, needRead, allocator, *stP2PAlarmInfo);
			}
			else
			{
				dom.AddMember("Type", "NULL", allocator);
				m_s32PushReadBit = MAX_CHN_NUM;
				needRead = true;
			}
			
			break;
		}
		case (1 << INT_STAT_PID):
		{					
			if(status)
			{
				dom.AddMember("Type", "PID", allocator);
				GetAlarmChnInfo(dom, needRead, allocator, *stP2PAlarmInfo);
			}
			else
			{
				dom.AddMember("Type", "NULL", allocator);
				m_s32PushReadBit = MAX_CHN_NUM;
				needRead = true;
			}
			
			break;
		}
		case (1 << INT_STAT_PD):
		{					
			if(status)
			{
				dom.AddMember("Type", "PD&VD", allocator);
				GetAlarmChnInfo(dom, needRead, allocator, *stP2PAlarmInfo);
			}
			else
			{
				dom.AddMember("Type", "NULL", allocator);
				m_s32PushReadBit = MAX_CHN_NUM;
				needRead = true;
			}
			
			break;
		}
		case (1 << INT_STAT_MULTITYPE):
		{			
			if(status)
			{
				dom.AddMember("Type", "MULTITYPE", allocator);
				GetAlarmChnInfo(dom, needRead, allocator, *stP2PAlarmInfo);
			}
			else
			{
				dom.AddMember("Type", "NULL", allocator);
				m_s32PushReadBit = MAX_CHN_NUM;
				needRead = true;
			}
			
			break;
		}
		case (1 << INT_STAT_FD):
		{					
			if(status)
			{
				dom.AddMember("Type", "FD", allocator);
				GetAlarmChnInfo(dom, needRead, allocator, *stP2PAlarmInfo);
			}
			else
			{
				dom.AddMember("Type", "NULL", allocator);
				m_s32PushReadBit = MAX_CHN_NUM;
				needRead = true;
			}
			
			break;
		}
		case (1 << INT_STAT_AD):
		{					
			if(status)
			{
				dom.AddMember("Type", "AD", allocator);
				GetAlarmChnInfo(dom, needRead, allocator, *stP2PAlarmInfo);
			}
			else
			{
				dom.AddMember("Type", "NULL", allocator);
				m_s32PushReadBit = MAX_CHN_NUM;
				needRead = true;
			}
			
			break;
		}
		case (1 << INT_STAT_CC):
		{					
			if(status)
			{
				dom.AddMember("Type", "CC", allocator);
				GetAlarmChnInfo(dom, needRead, allocator, *stP2PAlarmInfo);
			}
			else
			{
				dom.AddMember("Type", "NULL", allocator);
				m_s32PushReadBit = MAX_CHN_NUM;
				needRead = true;
			}
			
			break;
		}
		case (1 << INT_STAT_CD):
		{					
			if(status)
			{
				dom.AddMember("Type", "CD", allocator);
				GetAlarmChnInfo(dom, needRead, allocator, *stP2PAlarmInfo);
			}
			else
			{
				dom.AddMember("Type", "NULL", allocator);
				m_s32PushReadBit = MAX_CHN_NUM;
				needRead = true;
			}
			
			break;
		}
		case (1 << INT_STAT_QD):
		{					
			if(status)
			{
				dom.AddMember("Type", "QD", allocator);
				GetAlarmChnInfo(dom, needRead, allocator, *stP2PAlarmInfo);
			}
			else
			{
				dom.AddMember("Type", "NULL", allocator);
				m_s32PushReadBit = MAX_CHN_NUM;
				needRead = true;
			}
			
			break;
		}
		case (1 << INT_STAT_RSD):
		{					
			if(status)
			{
				dom.AddMember("Type", "RSD", allocator);
				GetAlarmChnInfo(dom, needRead, allocator, *stP2PAlarmInfo);
			}
			else
			{
				dom.AddMember("Type", "NULL", allocator);
				m_s32PushReadBit = MAX_CHN_NUM;
				needRead = true;
			}
			
			break;
		}
		case (1 << INT_STAT_LPD):
		{					
			if(status)
			{
				dom.AddMember("Type", "LPD", allocator);
				GetAlarmChnInfo(dom, needRead, allocator, *stP2PAlarmInfo);
			}
			else
			{
				dom.AddMember("Type", "NULL", allocator);
				m_s32PushReadBit = MAX_CHN_NUM;
				needRead = true;
			}
			
			break;
		}
		case (1 << INT_STAT_OSC):
		{					
			if(status)
			{
				dom.AddMember("Type", "SOD", allocator);
				GetAlarmChnInfo(dom, needRead, allocator, *stP2PAlarmInfo);
			}
			else
			{
				dom.AddMember("Type", "NULL", allocator);
				m_s32PushReadBit = MAX_CHN_NUM;
				needRead = true;
			}
			
			break;
		}
		case (1 << INT_STAT_INTRUSION):
		{					
			if(status)
			{
				dom.AddMember("Type", "Intrusion", allocator);
				GetAlarmChnInfo(dom, needRead, allocator, *stP2PAlarmInfo);
			}
			else
			{
				dom.AddMember("Type", "NULL", allocator);
				m_s32PushReadBit = MAX_CHN_NUM;
				needRead = true;
			}
			
			break;
		}
		case (1 << INT_STAT_REGIONENTRANCE):
		{					
			if(status)
			{
				dom.AddMember("Type", "RegionEntrance", allocator);
				GetAlarmChnInfo(dom, needRead, allocator, *stP2PAlarmInfo);
			}
			else
			{
				dom.AddMember("Type", "NULL", allocator);
				m_s32PushReadBit = MAX_CHN_NUM;
				needRead = true;
			}
			
			break;
		}
		case (1 << INT_STAT_REGIONEXITING):
		{					
			if(status)
			{
				dom.AddMember("Type", "RegionExiting", allocator);
				GetAlarmChnInfo(dom, needRead, allocator, *stP2PAlarmInfo);
			}
			else
			{
				dom.AddMember("Type", "NULL", allocator);
				m_s32PushReadBit = MAX_CHN_NUM;
				needRead = true;
			}
			
			break;
		}
#if defined(_SUPPORT_THERMAL_)
		case (1 << INT_STAT_FIREDETECTION):
		{					
			if(status)
			{
				dom.AddMember("Type", "FireDetection", allocator);
				GetAlarmChnInfo(dom, needRead, allocator, *stP2PAlarmInfo);
			}
			else
			{
				dom.AddMember("Type", "NULL", allocator);
				m_s32PushReadBit = MAX_CHN_NUM;
				needRead = true;
			}
			
			break;
		}
		case (1 << INT_STAT_MEASURE):
		{					
			if(status)
			{
				dom.AddMember("Type", "TempMeas", allocator);
				GetAlarmChnInfo(dom, needRead, allocator, *stP2PAlarmInfo);
			}
			else
			{
				dom.AddMember("Type", "NULL", allocator);
				m_s32PushReadBit = MAX_CHN_NUM;
				needRead = true;
			}
			
			break;
		}
#endif
		default:
		{
			DEBUG("SmartType:%d", SmartType);
			if(status)
			{
				dom.AddMember("Type", "Intellect", allocator);
				GetAlarmChnInfo(dom, needRead, allocator, *stP2PAlarmInfo);
			}
			else
			{
				dom.AddMember("Type", "NULL", allocator);
				m_s32PushReadBit = MAX_CHN_NUM;
				needRead = true;
			}
			break;
		}
	}

}

void RsPushManage::GetAlarmChnInfo(hl::json::document &dom, bool &needRead, hl::json::document::AllocatorType &allocator, ALARM_INFO_S& stP2PAlarmInfo)
{
	const IpcSysJsonPara::OSDParam_t (*pOsdParam)[MAX_OSD_NUM] = NULL;
	GetStructPtrArrayM(pOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
	for(;m_s32PushReadBit < MAX_CHN_NUM; m_s32PushReadBit++)
	{
		if(FACE_GROUP_ALARM_REPORT_E == stP2PAlarmInfo.AlarmType)
		{
			if(CHK_BIT_UNINT(&stP2PAlarmInfo.FaceGrpAlarm.u32ChannelBit, m_s32PushReadBit))
			{
	            dom.AddMember("Channel", m_s32PushReadBit, allocator);
				int chn = m_s32PushReadBit > MAX_CHN_NUM ? MAX_CHN_NUM : m_s32PushReadBit;
				std::string chnNameString;
				chnNameString = pOsdParam[chn][OSD_CHN_NAME].Content;
				dom.AddMember("ChannelName", chnNameString, allocator);

				std::string grpName = stP2PAlarmInfo.FaceGrpAlarm.grpName;
				dom.AddMember("groupName", grpName, allocator);

				std::string faceName = stP2PAlarmInfo.FaceGrpAlarm.faceName;
				dom.AddMember("faceName", faceName, allocator);
				if(!faceName.empty())
				{
					dom.AddMember("ForcePush", 1, allocator);
				}

	            m_s32PushReadBit++;
	            break;
	        }
		}
		else if(PLATE_GROUP_ALARM_REPORT_E == stP2PAlarmInfo.AlarmType)
		{
			if(CHK_BIT_UNINT(&stP2PAlarmInfo.PlateGrpAlarm.u32ChannelBit, m_s32PushReadBit))
			{
	            dom.AddMember("Channel", m_s32PushReadBit, allocator);
				int chn = m_s32PushReadBit > MAX_CHN_NUM ? MAX_CHN_NUM : m_s32PushReadBit;
				std::string chnNameString;
				chnNameString = pOsdParam[chn][OSD_CHN_NAME].Content;
				dom.AddMember("ChannelName", chnNameString, allocator);

				std::string grpName = stP2PAlarmInfo.PlateGrpAlarm.grpName;
				dom.AddMember("groupName", grpName, allocator);

				std::string plate = stP2PAlarmInfo.PlateGrpAlarm.plateId;
				dom.AddMember("plate", plate, allocator);
				if(stP2PAlarmInfo.PlateGrpAlarm.matched)
				{
					dom.AddMember("ForcePush", 1, allocator);
				}

	            m_s32PushReadBit++;
	            break;
	        }
		}
		else
		{
			if(CHK_BIT(&stP2PAlarmInfo.GeneralAlarm.u32ChannelBit, m_s32PushReadBit))
			{
	            dom.AddMember("Channel", m_s32PushReadBit, allocator);
				int chn = m_s32PushReadBit > MAX_CHN_NUM ? MAX_CHN_NUM : m_s32PushReadBit;
				std::string chnNameString;
				chnNameString = pOsdParam[chn][OSD_CHN_NAME].Content;
				dom.AddMember("ChannelName", chnNameString, allocator);

	            m_s32PushReadBit++;
	            break;
	        }
		}

        if((m_s32PushReadBit + 1) >= MAX_CHN_NUM)
        {
        	needRead = true;
        }
	}
}

void RsPushManage::GetTimeDiff(int &timeDiff)
{
	float clock[64] = {-12, -11, -10, -9, -8, -7, -6, -5, -4.5, -4, -3.5, -3, -2, -1, 0, \
						1, 2, 3, 3.5, 4, 4.5, 5, 5.5, 5.75, 6, 6.5, 7, 8, 9, 9.5, 10, 11, 12, 13};
	const IpcSysJsonPara::NtpParam_t* pstNtpParam = NULL;
	GetStructPtrM(pstNtpParam, IpcSysJsonPara::NtpParam_t, IpcSysJsonPara::TYPE_SYSTEM_NTP);
	timeDiff = clock[pstNtpParam->TimeZone] * 3600;
}

