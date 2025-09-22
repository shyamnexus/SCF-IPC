#include "rs_msg_push.h"
#include "service.h"
#include "timerpool.h"
#include "commonfunc.h"
#include <boost/format.hpp>
#include <sl/crypto/base64.h>
#include <hl/uuid_generator.h>
#ifdef _SUPPORT_STREAM_THUMBNAIL_
#include "thumbnailmanage.h"
#endif
#include "snapmanager.h"
#include "json_param_manage.h"
#include "rs_cloud.h"
#include "systimemanage.h"
#include "productonly_struct.h"
#include <sl/crypto/cloud_aes.h>
#include "streamcipher.h"
#include "rsapi_userrights.h"
#include "rs_limit_info.h"

RsMsgPushManage::RsMsgPushManage() : TaskQueue(10)
{
    m_strCloudId.clear();
    m_strUuid.clear();
    m_strDid.clear();
    m_u64Counter = 0;
    m_mapLastPushTime.clear();
    m_strPushInfo.clear();
	pthread_rwlock_init(&m_PushInfoLock, NULL);

    m_mapTimeDiff.clear();
    m_mapTimeDiff.insert(std::pair<int, std::string>(0, "-43200"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(1, "-39600"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(2, "-36000"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(3, "-32400"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(4, "-28800"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(5, "-25200"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(6, "-21600"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(7, "-18000"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(8, "-16200"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(9, "-14400"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(10, "-12600"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(11, "-10800"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(12, "-7200"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(13, "-3600"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(14, "0"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(15, "3600"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(16, "7200"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(17, "10800"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(18, "12600"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(19, "14400"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(20, "16200"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(21, "18000"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(22, "19800"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(23, "20700"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(24, "21600"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(25, "23400"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(26, "25200"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(27, "28800"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(28, "32400"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(29, "34200"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(30, "36000"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(31, "39600"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(32, "43200"));
    m_mapTimeDiff.insert(std::pair<int, std::string>(33, "46800"));
}

RsMsgPushManage::~RsMsgPushManage()
{
	pthread_rwlock_destroy(&m_PushInfoLock);
}

static std::string toString(const hl::json::Value& in)
{
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    in.Accept(writer);
    return std::string(buffer.GetString());
}

void RsMsgPushManage::SetPushInfo(const hl::json::Value &jvPushInfoArr)
{
    if(jvPushInfoArr.IsArray() && jvPushInfoArr.Size())
    {
        std::shared_ptr<hl::json::document> jd(std::make_shared<hl::json::document>());
        m_strPushInfo.clear();
        for(int i = 0; i < jvPushInfoArr.Size(); i++)
        {
            hl::json::Value jvPushInfoItemsObj(hl::json::kObjectType);
            jvPushInfoItemsObj.CopyFrom(jvPushInfoArr[i], jd->GetAllocator());
            
            bool bNotdisturb = false;
            
            if(jvPushInfoItemsObj.IsObject() && jvPushInfoItemsObj.HasMember("sub_notdisturb") && \
               jvPushInfoItemsObj["sub_notdisturb"].IsBool() && (true == jvPushInfoItemsObj["sub_notdisturb"].GetBool()))
            {
                bNotdisturb = true;
            }

            if (!jvPushInfoItemsObj.HasMember("uid") || !jvPushInfoItemsObj["uid"].IsString())
                continue;
            
             std::string uid = jvPushInfoItemsObj["uid"].GetString();
             PushParam param = std::make_shared<PushParam_S>(bNotdisturb, toString(jvPushInfoItemsObj));

             pthread_rwlock_wrlock(&m_PushInfoLock);
             m_strPushInfo.insert({uid, param});
             pthread_rwlock_unlock(&m_PushInfoLock);
        }
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "jvPushInfoArr error");
        return;
    }

    
    if(m_strCloudId.empty())
    {
    	ReadOnlyparam_t stReadOnlyparam {};
        pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
        m_strCloudId = stReadOnlyparam.CloudId;
    }

    
    if(m_strDid.empty())
    {
        const IpcSysJsonPara::ConsumerInfoParam_t* pstConsumerInfo = NULL;
		GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);
        m_strDid = pstConsumerInfo->user_did;
    }

    
    if(m_strUuid.empty())
    {
        m_strUuid = hl::uuid_generator::gen();
    }

    DEBUG("m_strCloudId:%s, m_strDid:%s, m_strUuid:%s, m_strPushInfo size:%d", m_strCloudId.c_str(), m_strDid.c_str(), m_strUuid.c_str(), m_strPushInfo.size());
    pthread_rwlock_wrlock(&m_PushInfoLock);
    for (const auto &iter : m_strPushInfo)
    {
        PushParam_S *param = iter.second.get();
        CDEBUG(DBG_COLOR_RED, "uid:%s, bNotdisturb:%d, pushInfo:[%s]\n", iter.first.c_str(), param->notdisturb, param->param.c_str());
    }
    pthread_rwlock_unlock(&m_PushInfoLock);
}

SGDateTime fromTime_t(int secs)
{
    SGDateTime dt(SGDateTime::fromTime_t(secs).toUTC());
    int y, M, d;
    dt.date().getDate(&y, &M, &d);

    SGTime tim(dt.time());
    int h = tim.hour();
    int m = tim.minute();
    int s = tim.second();

    return SGDateTime(SGDate(y, M, d), SGTime(h, m, s));
}

bool RsMsgPushManage::FormMsgAndPushBody(AlarmType_E eMainAlarmType, unsigned int u32SubAlarmType, DateTime_t stAlarmTime,
                                                  std::string &strMsgBody, std::string &strPushBody,unsigned int u32AlarmChn, unsigned char u8AlarmSeq)
{
    hl::json::document jdAlarmMsgObj;
    jdAlarmMsgObj.SetObject();
    hl::json::Value jvMsgBodyObj(hl::json::kObjectType);
    rapidjson::Value vStrData(rapidjson::kStringType);
    
    vStrData.SetString(m_strCloudId.c_str(), m_strCloudId.length(), jdAlarmMsgObj.GetAllocator());
    jvMsgBodyObj.AddMember("cloud_id", vStrData, jdAlarmMsgObj.GetAllocator());
    
    vStrData.SetString(m_strDid.c_str(), m_strDid.length(), jdAlarmMsgObj.GetAllocator());
    jvMsgBodyObj.AddMember("did", vStrData, jdAlarmMsgObj.GetAllocator());
    
	if(eMainAlarmType == ALARM_IO)
	{
		const IpcSysJsonPara::IOParam_t *pstIOParam = NULL;
		GetStructPtrM(pstIOParam, IpcSysJsonPara::IOParam_t, IpcSysJsonPara::TYPE_ALARM_IO);
        int maxChnNum = GetMaxChnNum();
        if (maxChnNum > 1)
        {
            if (CHK_BIT(&pstIOParam[u8AlarmSeq].RecordLink, u32AlarmChn))
            {
                jvMsgBodyObj.AddMember("channel", std::to_string(u32AlarmChn), jdAlarmMsgObj.GetAllocator());
            }
        }
        else
        {
            if (pstIOParam[u8AlarmSeq].RecordSwitch)
            {
                jvMsgBodyObj.AddMember("channel", std::to_string(u32AlarmChn), jdAlarmMsgObj.GetAllocator());
            }
        }
        
	}
	else
	{
		jvMsgBodyObj.AddMember("channel", std::to_string(u32AlarmChn), jdAlarmMsgObj.GetAllocator());
	}

    if(GetMaxChnNum() > 1)
    {
        std::string chn_name;
        const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
        GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
        chn_name.clear();
        chn_name = pstOsdParam[u32AlarmChn][OSD_CHN_NAME].Content;          
        jvMsgBodyObj.AddMember("channel_name", chn_name, jdAlarmMsgObj.GetAllocator());
    }
    
    switch(eMainAlarmType)
    {
		case ALARM_MOTION:				jvMsgBodyObj.AddMember("type", "Motion", jdAlarmMsgObj.GetAllocator());      break;
        case ALARM_PD:  				jvMsgBodyObj.AddMember("type", "Pedestrian Vehicle", jdAlarmMsgObj.GetAllocator()); break;
        case ALARM_INTRUSION:           jvMsgBodyObj.AddMember("type", "Intrusion", jdAlarmMsgObj.GetAllocator()); break;
        case ALARM_REGIONENTRANCE:     	jvMsgBodyObj.AddMember("type", "Region Entrance", jdAlarmMsgObj.GetAllocator()); break;
        case ALARM_REGIONEXITING:      	jvMsgBodyObj.AddMember("type", "Region Exiting", jdAlarmMsgObj.GetAllocator()); break;
        case ALARM_PEALINE:      		jvMsgBodyObj.AddMember("type", "Line Crossing", jdAlarmMsgObj.GetAllocator()); break;
        case ALARM_HDD_STATUS:			jvMsgBodyObj.AddMember("type", "Storage", jdAlarmMsgObj.GetAllocator()); break;
		case ALARM_IO:					jvMsgBodyObj.AddMember("type", "I/O", jdAlarmMsgObj.GetAllocator()); break;
		case ALARM_SOUND_DETECTION:		jvMsgBodyObj.AddMember("type", "Sound Detection", jdAlarmMsgObj.GetAllocator()); break;
		case ALARM_OSC:					jvMsgBodyObj.AddMember("type", "Object Detection", jdAlarmMsgObj.GetAllocator()); break;
		case ALARM_OD:					jvMsgBodyObj.AddMember("type", "Video Tampering", jdAlarmMsgObj.GetAllocator()); break;
		case ALARM_FD:					jvMsgBodyObj.AddMember("type", "Face Detection", jdAlarmMsgObj.GetAllocator()); break;
		case ALARM_CC:					jvMsgBodyObj.AddMember("type", "Cross Counting", jdAlarmMsgObj.GetAllocator()); break;
		case ALARM_MOTION_PIR:			jvMsgBodyObj.AddMember("type", "PIRAlarm", jdAlarmMsgObj.GetAllocator()); break;
		case ALARM_CD:					jvMsgBodyObj.AddMember("type", "Crowd Density", jdAlarmMsgObj.GetAllocator()); break;
		case ALARM_QD:					jvMsgBodyObj.AddMember("type", "Queue Length", jdAlarmMsgObj.GetAllocator()); break;
		case ALARM_LPD:					jvMsgBodyObj.AddMember("type", "License Plate", jdAlarmMsgObj.GetAllocator()); break;
		case ALARM_RSD:					jvMsgBodyObj.AddMember("type", "Rare Sound", jdAlarmMsgObj.GetAllocator()); break;
        case ALARM_FIREDETECTION:       jvMsgBodyObj.AddMember("type", "Fire Detection", jdAlarmMsgObj.GetAllocator()); break;
        case ALARM_MEASURE:             jvMsgBodyObj.AddMember("type", "TempMeas", jdAlarmMsgObj.GetAllocator()); break;
        default:
        {
            CDEBUG(DBG_COLOR_RED, "Not match type = %d", eMainAlarmType);
            return false;
        }
    }
    
    char s8Buffer[128] {};
    rs_memset_s(s8Buffer, sizeof(s8Buffer), 0, sizeof(s8Buffer));
    rs_sprintf_s(s8Buffer, sizeof(s8Buffer), "%04d-%02d-%02d %02d:%02d:%02d", \
                 stAlarmTime.year, stAlarmTime.month, stAlarmTime.day, \
                 stAlarmTime.hour, stAlarmTime.minute, stAlarmTime.second);
    vStrData.SetString(s8Buffer, strlen(s8Buffer), jdAlarmMsgObj.GetAllocator());
    jvMsgBodyObj.AddMember("time", vStrData, jdAlarmMsgObj.GetAllocator());

	const IpcSysJsonPara::NtpParam_t* pstNtpParam = NULL;
	GetStructPtrM(pstNtpParam, IpcSysJsonPara::NtpParam_t, IpcSysJsonPara::TYPE_SYSTEM_NTP);
	if(m_mapTimeDiff.end() == m_mapTimeDiff.find(pstNtpParam->TimeZone))
	{
        CDEBUG(DBG_COLOR_RED, "Not find time zone %d", pstNtpParam->TimeZone);
        return false;
	}	

    jvMsgBodyObj.AddMember("time_diff", m_mapTimeDiff[pstNtpParam->TimeZone], jdAlarmMsgObj.GetAllocator());
    jvMsgBodyObj.AddMember("enc", std::to_string(1), jdAlarmMsgObj.GetAllocator());
    jvMsgBodyObj.AddMember("retention", std::to_string(RsLimitInfoManage::Instance()->GetRetention()), jdAlarmMsgObj.GetAllocator());
	const IpcSysJsonPara::ConsumerInfoParam_t* pstConsumerInfo = NULL;
	GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);
	std::string uid(pstConsumerInfo->user_uid);
	jvMsgBodyObj.AddMember("main_uid", uid, jdAlarmMsgObj.GetAllocator());
	
    jdAlarmMsgObj.AddMember("msg", jvMsgBodyObj, jdAlarmMsgObj.GetAllocator());
    
    rapidjson::StringBuffer jdMsgBodyObjBuffer;
    rapidjson::Writer<rapidjson::StringBuffer> jdMsgBodyObjWriter(jdMsgBodyObjBuffer);
    jdAlarmMsgObj.Accept(jdMsgBodyObjWriter);
    strMsgBody = std::string(jdMsgBodyObjBuffer.GetString());
	
    pthread_rwlock_rdlock(&m_PushInfoLock);
    hl::json::Value pushTokenArray(hl::json::kArrayType);
    for (const auto &iter : m_strPushInfo)
    {
         
        //CDEBUG(DBG_COLOR_GREEN,"m_strPushInfo uid :%s, u32AlarmChn :%d", iter.first.c_str(),u32AlarmChn);
        if(rs_api::RsApiUserRights::Instance()->CheckUserRights(iter.first, rs_api::RsApiUserRights::UserRights_Message, u32AlarmChn))
        {
            PushParam_S *param = iter.second.get();
             
            if (param->notdisturb == true)
                continue;
            hl::json::document d;
            d.SetObject();
            d.Parse(param->param.c_str());
            
            hl::json::Value v(hl::json::kObjectType);
            v.CopyFrom(d, jdAlarmMsgObj.GetAllocator());
            pushTokenArray.PushBack(v.Move(), jdAlarmMsgObj.GetAllocator());
        }
    }

    jdAlarmMsgObj.AddMember("push_info", pushTokenArray, jdAlarmMsgObj.GetAllocator());
	pthread_rwlock_unlock(&m_PushInfoLock);

    rapidjson::StringBuffer jdAlarmMsgObjBuffer;
    rapidjson::Writer<rapidjson::StringBuffer> jdAlarmMsgObjWriter(jdAlarmMsgObjBuffer);
    jdAlarmMsgObj.Accept(jdAlarmMsgObjWriter);

    strPushBody = std::string(jdAlarmMsgObjBuffer.GetString());
    return true;
}

void RsMsgPushManage::UploadAlarmMsgAndPush(AlarmType_E eMainAlarmType, unsigned int u32SubAlarmType, const DateTime_t stAlarmTime,unsigned int u32AlarmChn, unsigned char u8AlarmSeq)
{
    pthread_rwlock_rdlock(&m_PushInfoLock);
    bool bInfoOk = ((m_strPushInfo.empty()) || m_strCloudId.empty() || m_strDid.empty() || m_strUuid.empty()) ? false : true;
    pthread_rwlock_unlock(&m_PushInfoLock);

    if(bInfoOk == false)
    {
        CDEBUG(DBG_COLOR_RED, "Information error");
        return;
    }

    std::string strMsgBody, strPushBody;
    if(false == FormMsgAndPushBody(eMainAlarmType, u32SubAlarmType, stAlarmTime, strMsgBody, strPushBody,u32AlarmChn, u8AlarmSeq))
    {
        CDEBUG(DBG_COLOR_RED, "FormMsgAndPushBody failed");
        return;
    }

	const IpcSysJsonPara::MobilePush_t *pstMobilePush = NULL;
    GetStructPtrM(pstMobilePush, IpcSysJsonPara::MobilePush_t, IpcSysJsonPara::TYPE_MOBILE_PUSH);
    unsigned int u32CurSec = SysTimeManage::GetClockMonotonicSec();

    std::map<int, std::map<AlarmType_E, unsigned long long>>::iterator it_chn = m_mapLastPushTime.find(u32AlarmChn);
    if(it_chn != m_mapLastPushTime.end())
    {
        std::map<AlarmType_E, unsigned long long>::iterator it_type = it_chn->second.find(eMainAlarmType);
        if(it_type != it_chn->second.end())
        { 
            if((u32CurSec - it_type->second) < (pstMobilePush[u32AlarmChn].interval * 60))
            {
                CDEBUG(DBG_COLOR_GREEN, "***not push !!!***");
                return;
            }
            CDEBUG(DBG_COLOR_GREEN, "***push !!!***");
            it_chn->second.erase(it_type);
            it_chn->second.insert({eMainAlarmType, u32CurSec});
        }
        else
        {
		     it_chn->second.insert({eMainAlarmType, u32CurSec});
			 CDEBUG(DBG_COLOR_GREEN, "***push !!!***");
        }
    }
    else
    {
        std::map<AlarmType_E, unsigned long long> map_type;
        map_type.clear();
        map_type.insert({eMainAlarmType, u32CurSec});

        m_mapLastPushTime.insert({u32AlarmChn, map_type});
        CDEBUG(DBG_COLOR_GREEN, "***push !!! u32AlarmChn:%d***", u32AlarmChn);
		//CDEBUG(DBG_COLOR_GREEN, "***insert u32AlarmChn :%d, eMainAlarmType:%d, u32CurSec:%lld***", u32AlarmChn, eMainAlarmType, u32CurSec);
    }

    RsMsgPushTask_S *pstMsgTask = new RsMsgPushTask_S;
    pstMsgTask->_s32AlarmChn = u32AlarmChn;
    pstMsgTask->_u8TaskType = 0;
    pstMsgTask->_eMainAlarmType = eMainAlarmType;
    pstMsgTask->_strId = boost::str(boost::format("%1%_%2%_%3%") % m_strUuid % m_strDid % m_u64Counter++);
    pstMsgTask->_strMsgOrPushBody = strMsgBody;
    TaskQueue::addTask(pstMsgTask);

    
    RsMsgPushTask_S *pstPushTask = new RsMsgPushTask_S;
    pstPushTask->_s32AlarmChn = u32AlarmChn;
    pstPushTask->_u8TaskType = 1;
    pstPushTask->_eMainAlarmType = eMainAlarmType;
    pstPushTask->_strId = boost::str(boost::format("%1%_%2%_%3%") % m_strUuid % m_strDid % m_u64Counter++);
    pstPushTask->_strMsgOrPushBody = strPushBody;
    addTask(pstPushTask);

    // RsCloud::Instance()->PushDevStatus();
}

void RsMsgPushManage::taskDroped(Task *t)
{
    RsMsgPushTask_S *pstTask = (RsMsgPushTask_S *)t;
    CDEBUG(DBG_COLOR_RED, "taskCount = %d, _u8TaskType = %d, _strId:%s, _strMsgOrPushBody:%s",
            TaskQueue::taskCount(), pstTask->_u8TaskType, pstTask->_strId.c_str(), pstTask->_strMsgOrPushBody.c_str());
}

int RsMsgPushManage::processTask(Task *t)
{
    if(t == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "pstTask is null");
        return -1;
    }

    RsMsgPushTask_S *pstTask = (RsMsgPushTask_S *)t;

    switch(pstTask->_u8TaskType)
    {
        case 0:
            PostAlarmMsg(pstTask);
            break;
        case 1:
            PostPushMsg(pstTask);
            break;
        default:
            CDEBUG(DBG_COLOR_RED, "Not match _u8TaskType = %d", pstTask->_u8TaskType);
            break;
    }
    
	return 1;
}

std::string RsMsgPushManage::encryptImgData(const std::vector<char> &imgdata, std::string timeStr)
{
    std::string out;
    out.resize(imgdata.size());
     
    std::vector<char> KI = StreamCipher::Instance()->GetKeyIv();
    std::string KIStr = std::string(KI.begin(), KI.end());
	
     
    std::vector<std::string> aad;
    if (sl::crypto::cloud::aes_256_gcm::encrypt(KIStr, convert_utc_to_microsecond(timeStr.c_str()),
        (unsigned char*)imgdata.data(), imgdata.size(),
        (unsigned char*)out.data(), out.size(),
        aad, false) != imgdata.size())
        std::cout << "encrypt failed" << std::endl;
    return out;
}

void RsMsgPushManage::PostAlarmMsg(RsMsgPushTask_S *pstTask)
{
    if(pstTask == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "pstTask is null");
        return;
    }
    
    char s8Buffer[128] {};
	bool bSendPic = false;
	bool bSendMsg = false;
	bool pushImg = false;
	const IpcSysJsonPara::ConsumerInfoParam_t *pstConsumerInfo = NULL;
	GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);

	
	hl::json::document MsgOrPushBodyObj;
	MsgOrPushBodyObj.Parse(pstTask->_strMsgOrPushBody.c_str());
	std::string pushtime;
	if(MsgOrPushBodyObj.IsObject())
	{
		if(MsgOrPushBodyObj.HasMember("msg") && MsgOrPushBodyObj["msg"].IsObject())
		{	
			rapidjson::Value objmsg(rapidjson::kObjectType);
			objmsg.CopyFrom(MsgOrPushBodyObj["msg"], MsgOrPushBodyObj.GetAllocator());
			if(objmsg.HasMember("time") && objmsg["time"].IsString())
			{
				pushtime = objmsg["time"].GetString();	
			}
		}
	}

    if(pushtime.length() > 1 && pushtime.length() < 128)
    {
        rs_memcpy_s(s8Buffer, sizeof(s8Buffer), pushtime.c_str(), pushtime.length());
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "get pushtime failed");
        rs_memcpy_s(s8Buffer, sizeof(s8Buffer), "2024-01-01 00:00:00", sizeof("2024-01-01 00:00:00"));
    }

	const int chn = pstTask->_s32AlarmChn;
	if (chn == -1)
	{
		 
		bSendPic = true;
        bSendMsg = true;
	}
	else
	{
        RsLimitInfoManage::RSLimitParam AlarmmgsLimit;
        RsLimitInfoManage::Instance()->GetLimiInfoParam(AlarmmgsLimit);
		if (AlarmmgsLimit.m_msgpiccount[chn] > pstConsumerInfo->sent_images_count[chn] || AlarmmgsLimit.m_msgpiccount[chn] == MaxLimitNum)
            bSendPic = true;

        if (AlarmmgsLimit.m_msgcount[chn] > pstConsumerInfo->sent_msg_count[chn] || AlarmmgsLimit.m_msgcount[chn] == MaxLimitNum)
            bSendMsg = true;
        printf("\033[1;31;40m<%s>(%d)====  bSendPic:%d,bSendMsg:%d ==== \033[0m\n", __func__, __LINE__,bSendPic,bSendMsg);
	    printf("\033[1;31;40m<%s>(%d)====  used -- sent_images_count:%d,sent_msg_count:%d ==== \033[0m\n", __func__, __LINE__,pstConsumerInfo->sent_images_count[chn],pstConsumerInfo->sent_msg_count[chn]);
	    printf("\033[1;31;40m<%s>(%d)====  max -- m_msgpiccount:%d,m_msgcount:%d ==== \033[0m\n", __func__, __LINE__,AlarmmgsLimit.m_msgpiccount[chn],AlarmmgsLimit.m_msgcount[chn]);
	}
    

#ifdef _SUPPORT_STREAM_THUMBNAIL_
    std::shared_ptr<ThumbnailData_S> pstThumbnailData = NULL;
    std::string ImgEncData;
    if(pstTask->_eMainAlarmType != ALARM_HDD_STATUS)
    {
        pstThumbnailData = ThumbnailManage::Instance()->GetLatestThumbnailData(pstTask->_s32AlarmChn);
    }
#endif
    
    std::shared_ptr<std::string> pstrMsgData(std::make_shared<std::string>());
    pstrMsgData->resize(12);
    unsigned int *pu32Size = (unsigned int *)pstrMsgData->data();
    *pu32Size = pstTask->_strMsgOrPushBody.size();
#ifdef _SUPPORT_STREAM_THUMBNAIL_
    if (pstThumbnailData && bSendPic)
    {
        ImgEncData = encryptImgData(pstThumbnailData->vImageData, std::string(s8Buffer));
        *(pu32Size + 1) = ImgEncData.size();
    }
    else
#endif
    {
        *(pu32Size + 1) = 0;
    }
    unsigned char *pu8Size = (unsigned char *)(pu32Size + 2);
    *pu8Size = (unsigned char)pstTask->_strId.size();
    pstrMsgData->append(pstTask->_strId);
    pstrMsgData->append(pstTask->_strMsgOrPushBody);

#ifdef _SUPPORT_STREAM_THUMBNAIL_
    if (pstThumbnailData && (false == ImgEncData.empty()) && bSendPic)
    {
        pstrMsgData->append(ImgEncData.data(), ImgEncData.size());
		pushImg = true;
    }
#endif

    if(bSendMsg)
	{
	    const std::function<void(bool)> cb = std::bind(&RsMsgPushManage::PostAlarmMsgResultCb, this, std::placeholders::_1,pushImg,chn);
	    cloud_pro::send_request("/se/iot/msg_center/post_alarm_msg", pstrMsgData, 15, 25, cb);
	    DEBUG("strMsgId:%s, strMsgBody:%s", pstTask->_strId.c_str(), pstTask->_strMsgOrPushBody.c_str());
	}
	else
	{
		DEBUG("abandon msg notifications!\n");
	}
}

void RsMsgPushManage::PostAlarmMsgResultCb(bool bResult, bool isSentPic, int chn)
{
    DEBUG("bResult = %d ,isSentPic=%d,chn=%d", bResult,isSentPic,chn);
	if (bResult == 1)
    {
		IpcSysJsonPara::ConsumerInfoParam_t stConsumerInfo{}, stConsumerInfoBp{};
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo);
		rs_memcpy_s(&stConsumerInfoBp, sizeof(stConsumerInfoBp), &stConsumerInfo, sizeof(stConsumerInfo));

        RsLimitInfoManage::RSLimitParam postAlarmLimit;
        RsLimitInfoManage::Instance()->GetLimiInfoParam(postAlarmLimit);

		if(isSentPic)
			stConsumerInfo.sent_images_count[chn]++;
		stConsumerInfo.sent_msg_count[chn]++;
		printf("\033[1;31;40m<%s>(%d)==== sent_images_count:%d,sent_msg_count:%d ==== \033[0m\n", __func__, __LINE__,stConsumerInfo.sent_images_count[chn],stConsumerInfo.sent_msg_count[chn]);

		if (RsLimitInfoManage::Instance()->MsgSaveFlash(stConsumerInfo.sent_msg_count[chn], chn))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo, true);
		}
        else
        {
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo, false);
        }
	}
}

void RsMsgPushManage::PostPushMsg(RsMsgPushTask_S *pstTask)
{
    if(pstTask == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "pstTask is null");
        return;
    }
    bool bPushPic = false;
    bool bPushMsg = false;
	char s8Buffer[128] {};
	const IpcSysJsonPara::ConsumerInfoParam_t *pstConsumerInfo = NULL;
	GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);

	
	
	hl::json::document MsgOrPushBodyObj;
	MsgOrPushBodyObj.Parse(pstTask->_strMsgOrPushBody.c_str());
	std::string pushtime;
	if(MsgOrPushBodyObj.IsObject())
	{
		if(MsgOrPushBodyObj.HasMember("msg") && MsgOrPushBodyObj["msg"].IsObject())
		{	
			rapidjson::Value objmsg(rapidjson::kObjectType);
			objmsg.CopyFrom(MsgOrPushBodyObj["msg"], MsgOrPushBodyObj.GetAllocator());
			if(objmsg.HasMember("time") && objmsg["time"].IsString())
			{
				pushtime = objmsg["time"].GetString();	
			}
		}
	}
    
    if(pushtime.length() > 1 && pushtime.length() < 128)
    {
        rs_memcpy_s(s8Buffer, sizeof(s8Buffer), pushtime.c_str(), pushtime.length());
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "get pushtime failed");
        rs_memcpy_s(s8Buffer, sizeof(s8Buffer), "2024-01-01 00:00:00", sizeof("2024-01-01 00:00:00"));
    }

	const int chn = pstTask->_s32AlarmChn;
	if (chn == -1)
	{
		 
		bPushPic = true;
        bPushMsg = true;
	}
	else
	{
        RsLimitInfoManage::RSLimitParam PushmsgLimit;
        RsLimitInfoManage::Instance()->GetLimiInfoParam(PushmsgLimit);
		if (PushmsgLimit.m_pushmsgpic[chn] > pstConsumerInfo->pushed_images_count[chn] || PushmsgLimit.m_pushmsgpic[chn] == MaxLimitNum)
            bPushPic = true;
        if (PushmsgLimit.m_pushmsg[chn] > pstConsumerInfo->pushed_msg_count[chn] || PushmsgLimit.m_pushmsgpic[chn] == MaxLimitNum)
            bPushMsg = true;
        printf("\033[1;31;40m<%s>(%d)==== bPushPic:%d; usd-- pushed_images_count:%d; usd-- pushed_msg_count:%d max-- m_pushmsgpic:%d max-- m_pushmsg:%d ==== \033[0m\n",\
         __func__, __LINE__,bPushPic,pstConsumerInfo->pushed_images_count[chn],pstConsumerInfo->pushed_msg_count[chn],PushmsgLimit.m_pushmsgpic[chn],PushmsgLimit.m_pushmsg[chn]);
	}

	SnapManager::Image img;
	if(pstTask->_eMainAlarmType != ALARM_HDD_STATUS)
    {
		if (!SnapManager::GetImage(img, 0, 640, 360))
		{
			CDEBUG(DBG_COLOR_RED, "Snap failed");
		}
	}
    std::vector<char> vImageData;
	vImageData.resize(img.Data.size());
	if(img.Data.size() > 0)
	{
		rs_memcpy_s(vImageData.data(), vImageData.size(), img.Data.data(), img.Data.size());
	}
	std::string ImgEncData = bPushPic ? encryptImgData(vImageData, std::string(s8Buffer)) : std::string();

    std::shared_ptr<std::string> pstrPushData(std::make_shared<std::string>());
    pstrPushData->resize(12);
    unsigned int *pu32Size = (unsigned int *)pstrPushData->data();
    *pu32Size = pstTask->_strMsgOrPushBody.size();
    *(pu32Size + 1) = ImgEncData.size();
    unsigned char *pu8Size = (unsigned char *)(pu32Size + 2);
    *pu8Size = (unsigned char)pstTask->_strId.size();
    pstrPushData->append(pstTask->_strId);
    pstrPushData->append(pstTask->_strMsgOrPushBody);
    if(ImgEncData.size() > 0)
    {
        pstrPushData->append(ImgEncData.data(), ImgEncData.size());
    }
	
	const IpcSysJsonPara::MobilePush_t *pstmobilepushParam = NULL;
    GetStructPtrM(pstmobilepushParam, IpcSysJsonPara::MobilePush_t, IpcSysJsonPara::TYPE_MOBILE_PUSH);
    
	if(bPushMsg)
	{
		const std::function<void(bool)> cb = std::bind(&RsMsgPushManage::PostPushMsgResultCb, this, std::placeholders::_1,bPushPic, chn);
		cloud_pro::send_request("/se/iot/msg_center/post_push_msg", pstrPushData, 15, 25, cb);
		DEBUG("vImageData.size() = %u, strPushId:%s, strPushBody:%s", ImgEncData.size(), pstTask->_strId.c_str(), pstTask->_strMsgOrPushBody.c_str());
	}
	else
	{
		DEBUG("abandon push_msg notifications!\n");
	}
    
}

void RsMsgPushManage::PostPushMsgResultCb(bool bResult, bool isSentPic, int chn)
{
    DEBUG("bResult = %d,isSentPic = %d,chn = %d", bResult,isSentPic,chn);
	if (bResult == 1)
    {
		IpcSysJsonPara::ConsumerInfoParam_t stConsumerInfo{}, stConsumerInfoBp{};
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo);
		rs_memcpy_s(&stConsumerInfoBp, sizeof(stConsumerInfoBp), &stConsumerInfo, sizeof(stConsumerInfo));
        if(isSentPic)
		    stConsumerInfo.pushed_images_count[chn]++;
        stConsumerInfo.pushed_msg_count[chn]++;
		printf("\033[1;31;40m<%s>(%d)==== pushed_images_count:%d pushed_msg_count:%d ==== \033[0m\n", __func__, __LINE__,stConsumerInfo.pushed_images_count[chn],stConsumerInfo.pushed_msg_count[chn]);
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo, false);
    }
}


