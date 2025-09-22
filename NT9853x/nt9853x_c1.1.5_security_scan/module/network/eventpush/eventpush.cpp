#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <map>
#include <string>
#include <iostream>
#include "netlib.h"
#include "eventpush.h"
#include "httpapi_session.h"
#include "httpalarmcache.h"
#include "httpapi_intf.h"
#include "timerpool.h"
#include "disarmmanage.h"
#include "httpapi_alarm.h"
#include "json_param_manage.h"

AlarmeventPush *AlarmeventPush::m_pCInstance = NULL;

AlarmeventPush *AlarmeventPush::Instance()
{
    if (!m_pCInstance)
    {
        m_pCInstance = new AlarmeventPush;
    }
    return m_pCInstance;
}

AlarmeventPush::AlarmeventPush() : _pthId(0), _fgexit(false)
{
}

AlarmeventPush::~AlarmeventPush()
{
    _fgexit = true;
}

bool AlarmeventPush::Start()
{
    int ret = 0;

    ret = pthread_create(&_pthId, NULL, thread_run_cb, (void *)this);
    if (0 != ret)
    {
        DEBUG("create_pthread() called failed!\r\n");
        return false;
    }

    return true;
}

void GetIntType(RS_U32 U32SmartType, std::string &SmartType)
{
    const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();
    std::map<int, std::string> tsubtypemap;
    std::map<int, std::string>::iterator it;
    std::string temp_str = "unknown";

     
    tsubtypemap[INT_STAT_OSC] = "SOD";
    tsubtypemap[INT_STAT_LCD] = "LCD";
    tsubtypemap[INT_STAT_PID] = "PID";
    tsubtypemap[INT_STAT_PD] = "PD_VD";
    tsubtypemap[INT_STAT_MULTITYPE] = "MULTITYPE";
    tsubtypemap[INT_STAT_FD] = "FD";
    tsubtypemap[INT_STAT_CC] = "CC";
    tsubtypemap[INT_STAT_AD] = "AD";
    tsubtypemap[INT_STAT_CD] = "CD";
    tsubtypemap[INT_STAT_QD] = "QD";
    tsubtypemap[INT_STAT_LPD] = "LPD";
    tsubtypemap[INT_STAT_RSD] = "RSD";
    tsubtypemap[INT_STAT_FIREDETECTION] = "FireDetect";
    tsubtypemap[INT_STAT_MEASURE] = "Measure";
    tsubtypemap[INT_STAT_INTRUSION] = "Intrusion";
    tsubtypemap[INT_STAT_REGIONENTRANCE] = "RegionEntrance";
    tsubtypemap[INT_STAT_REGIONEXITING] = "RegionExiting";

    if (U32SmartType != 0)
    {
        for (unsigned int j = 0; j < 32; ++j)
        {
            if (CHK_BIT_UNINT(&U32SmartType, j))
            {
                 
                it = tsubtypemap.find(j);

                if (it != tsubtypemap.end())
                {
                    temp_str = tsubtypemap[j];
                }
                SmartType = temp_str;
            }
        }
    }
}

void AlarmeventPush::GetEventType(const ALARM_INFO_S *pAlarmInfo, std::string &AlarmType)
{
    if (pAlarmInfo->AlarmType == MOTION_ALARM_E)
        AlarmType = "VideoMotion";
    else if (pAlarmInfo->AlarmType == MOTION_PIR_ALARM_E)
        AlarmType = "PIRAlarm";
    else if (pAlarmInfo->AlarmType == SOUND_DETECTION_E)
        AlarmType = "SoundDetect";
    else if (pAlarmInfo->AlarmType == IO_ALARM_E)
        AlarmType = "IOAlarm";
    else if (pAlarmInfo->AlarmType == VIDEO_HIDE_ALARM_E)
        AlarmType = "VideoTampering";
	else if (pAlarmInfo->AlarmType == COMBINED_ALARM_E)
        AlarmType = "Combination";
    else if (pAlarmInfo->AlarmType == INT_MANAGE_ALARM_E)
        GetIntType(pAlarmInfo->GeneralAlarm.u32SmartType, AlarmType);
    else
        AlarmType = "unknown";
}

void AlarmeventPush::SendKeepAlive(unsigned int tid)
{
    AlarmeventPush::Instance()->_sendkeepalive = RS_TRUE;
}

void AlarmeventPush::startTimer()
{
    const IpcSysJsonPara::EventMotionParam_t *pEventMotionParam = NULL;
    GetStructPtrM(pEventMotionParam, IpcSysJsonPara::EventMotionParam_t, IpcSysJsonPara::TYPE_ALARM_EVENT);
    if (0 == _TimerID)
        _TimerID = TimerPool::startTimer(pEventMotionParam->keepAliveInterval * 1000, SendKeepAlive, {"SendKeepAlive"});
}

void AlarmeventPush::stopTimer()
{
    if (_TimerID)
        TimerPool::killTimer(_TimerID);

    _TimerID = 0;
}

static bool getEventpushSwitch(int index, int s32AlarmChn)
{
    if (index == SUBS_MOTION)
    {
        const IpcSysJsonPara::MotionParam_t *pstMotionParam = NULL;
        GetStructPtrM(pstMotionParam, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);
        if (pstMotionParam[s32AlarmChn].MotionSwitch)
        {
            return RS_TRUE;
        }
    }
    else if (index == SUBS_IO)
    {
        const IpcSysJsonPara::IOParam_t *pstIOParam = NULL;
        GetStructPtrM(pstIOParam, IpcSysJsonPara::IOParam_t, IpcSysJsonPara::TYPE_ALARM_IO);
        if (pstIOParam[s32AlarmChn].AlarmSetting)
        {
            return RS_TRUE;
        }
    }
    else if (index == SUBS_SOUND_DETECTION)
    {
        const IpcSysJsonPara::SoundDetectionParam_t *pstSoundDetectionParam = NULL;
        GetStructPtrM(pstSoundDetectionParam, IpcSysJsonPara::SoundDetectionParam_t, IpcSysJsonPara::TYPE_SOUND_DETECTION);
        if (pstSoundDetectionParam[s32AlarmChn].AudioAlarmSwitch)
        {
            return RS_TRUE;
        }
    }
    else if (index == SUBS_FD)
    {
        const IpcSysJsonPara::PDFDCCParam_t *pstFDParam = NULL;
        GetStructPtrM(pstFDParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);
        if (pstFDParam[s32AlarmChn].ChnSwitch)
        {
            return RS_TRUE;
        }
    }
    else if (index == SUBS_AD)
    {
        const IpcSysJsonPara::PDFDCCParam_t *pstFDParam = NULL;
        GetStructPtrM(pstFDParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);
        const IpcSysJsonPara::FaceAttribute_Param_t *pstAttributePm = NULL;
        GetStructPtrM(pstAttributePm, IpcSysJsonPara::FaceAttribute_Param_t, IpcSysJsonPara::TYPE_AIFACEATT);
        if (pstFDParam[s32AlarmChn].ChnSwitch && pstAttributePm[s32AlarmChn].AlarmType != 0)
        {
            return RS_TRUE;
        }
    }
    else if (index == SUBS_PD)
    {
        const IpcSysJsonPara::PDFDCCParam_t *pstPDParam = NULL;
        GetStructPtrM(pstPDParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD);
        if (pstPDParam[s32AlarmChn].ChnSwitch)
        {
            return RS_TRUE;
        }
    }
    else if (index == SUBS_MULTITYPE)
    {
        const IpcSysJsonPara::MultiTypeRecParam_t *pstMTRParam = NULL;
        GetStructPtrM(pstMTRParam, IpcSysJsonPara::MultiTypeRecParam_t, IpcSysJsonPara::TYPE_ALARM_MULTITYPE);
        if (pstMTRParam[s32AlarmChn].ChnSwitch)
        {
            return RS_TRUE;
        }
    }
    else if (index == SUBS_PID)
    {
        const IpcSysJsonPara::PerimeterParam_t *pstPIDParam = NULL;
        GetStructPtrM(pstPIDParam, IpcSysJsonPara::PerimeterParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER);
        if (pstPIDParam[s32AlarmChn].ChnSwitch)
        {
            return RS_TRUE;
        }
    }
    else if (index == SUBS_LCD)
    {
        const IpcSysJsonPara::PerimeterLineParam_t *pstLCDParam = NULL;
        GetStructPtrM(pstLCDParam, IpcSysJsonPara::PerimeterLineParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_LINE);
        if (pstLCDParam[s32AlarmChn].ChnSwitch)
        {
            return RS_TRUE;
        }
    }
    else if (index == SUBS_SOD)
    {
        const IpcSysJsonPara::OscParam_t *pstOSCParam = NULL;
        GetStructPtrM(pstOSCParam, IpcSysJsonPara::OscParam_t, IpcSysJsonPara::TYPE_ALARM_OSC);
        if (pstOSCParam[s32AlarmChn].ChnSwitch)
        {
            return RS_TRUE;
        }
    }
    else if (index == SUBS_CROSSCOUNT)
    {
        const IpcSysJsonPara::PDFDCCParam_t *pstCCParam = NULL;
        GetStructPtrM(pstCCParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_CC);
        if (pstCCParam[s32AlarmChn].ChnSwitch)
        {
            return RS_TRUE;
        }
    }
    else if (index == SUBS_CD)
    {
        const IpcSysJsonPara::CDQDParam_t *pstCDParam = NULL;
        GetStructPtrM(pstCDParam, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDAREA);
        if (pstCDParam[s32AlarmChn].ChnSwitch)
        {
            return RS_TRUE;
        }
    }
    else if (index == SUBS_QD)
    {
        const IpcSysJsonPara::CDQDParam_t *pstQDParam = NULL;
        GetStructPtrM(pstQDParam, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDQUE);
        if (pstQDParam[s32AlarmChn].ChnSwitch)
        {
            return RS_TRUE;
        }
    }
    else if (index == SUBS_LPD)
    {
        const IpcSysJsonPara::LPDParam_t *pstLPDParam = NULL;
        GetStructPtrM(pstLPDParam, IpcSysJsonPara::LPDParam_t, IpcSysJsonPara::TYPE_ALARM_LPD);
        if (pstLPDParam[s32AlarmChn].ChnSwitch)
        {
            return RS_TRUE;
        }
    }
    else if (index == SUBS_RSD)
    {
        const IpcSysJsonPara::RSDParam_t *pstRSDParam = NULL;
        GetStructPtrM(pstRSDParam, IpcSysJsonPara::RSDParam_t, IpcSysJsonPara::TYPE_ALARM_RSD);
        if (pstRSDParam[s32AlarmChn].ChnSwitch)
        {
            return RS_TRUE;
        }
    }
    else if (index == SUBS_MOTION_PIR)
    {
        const IpcSysJsonPara::MotionPirParam_t *pstMotionPirParam = NULL;
        GetStructPtrM(pstMotionPirParam, IpcSysJsonPara::MotionPirParam_t, IpcSysJsonPara::TYPE_ALARM_PIR_MOTION);
        if (pstMotionPirParam[s32AlarmChn].MotionPirSwitch)
        {
            return RS_TRUE;
        }
    }
    else if (index == SUBS_VIDEO_HIDE)
    {
        const IpcSysJsonPara::ODParam_t *pstODParam = NULL;
        GetStructPtrM(pstODParam, IpcSysJsonPara::ODParam_t, IpcSysJsonPara::TYPE_ALARM_OD);
        if (pstODParam[s32AlarmChn].ODSwitch)
        {
            return RS_TRUE;
        }
    }
    else if (index == SUBS_INSTRUSION)
    {
        const IpcSysJsonPara::IntrusionParam_t *pstIntrusionParam = NULL;
        GetStructPtrM(pstIntrusionParam, IpcSysJsonPara::IntrusionParam_t, IpcSysJsonPara::TYPE_ALARM_INTRUSION);
        if (pstIntrusionParam[s32AlarmChn].ChnSwitch)
        {
            return RS_TRUE;
        }
    }
    else if (index == SUBS_REGIONENTRANCE)
    {
        const IpcSysJsonPara::RegionEnterExitParam_t *pstRegionEntParam = NULL;
        GetStructPtrM(pstRegionEntParam, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE);
        if (pstRegionEntParam[s32AlarmChn].ChnSwitch)
        {
            return RS_TRUE;
        }
    }
    else if (index == SUBS_REGIONEXITING)
    {
        const IpcSysJsonPara::RegionEnterExitParam_t *pstRegionExtParam = NULL;
        GetStructPtrM(pstRegionExtParam, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONEXITING);
        if (pstRegionExtParam[s32AlarmChn].ChnSwitch)
        {
            return RS_TRUE;
        }
    }
    else if (index == SUBS_FIRE)
    {
        const IpcSysJsonPara::FireDetectionParam_t *pstFireParam = NULL;
        GetStructPtrM(pstFireParam, IpcSysJsonPara::FireDetectionParam_t, IpcSysJsonPara::TYPE_ALARM_FIRE);
        if (pstFireParam->ChnSwitch)
        {
            return RS_TRUE;
        }
    }
    else if (index == SUBS_MEASURE)
    {
        const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
        GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);
        if (pstMeasureParam->ChnSwitch)
        {
            for (int i = 0; i < MAX_MEASUREMENT_RULE_NUM; i++)
            {
                if (pstMeasureParam->RuleInfo[i].RuleSwitch == 1)
                {
                    return RS_TRUE;
                }
            }
        }
    }

    return RS_FALSE;
}


void CreateSubs(RS_U8 *tmpLinkagePushSwitch, std::bitset<SUBS_MAX_NUM> &subscribe_type, int s32AlarmChn)
{
    for (int i = 0; i < 33; i++)
    {
    	if( (i == 19) || ((20 < i) && (i < 32)))
            continue;
    	subscribe_type[i] = 1;
        /*if (tmpLinkagePushSwitch[i] && getEventpushSwitch(i, s32AlarmChn))
            subscribe_type[i] = 1;
        else
            subscribe_type[i] = 0;*/
    }

    bool AiPushFlag = false;
    for (int i = 3; i < 33; i++) 
    {
        if ((i == 14) || (i == 15) || ((18 < i) && (i < 32)))
            continue;
        if (subscribe_type[i] == 1)
        {
            subscribe_type[SUBS_AI_PUSH] = 1;
            AiPushFlag = true;
        }
    }

    if (!AiPushFlag)
        subscribe_type[SUBS_AI_PUSH] = 0;
}

void *AlarmeventPush::thread_run_cb(void *pContext)
{
    int ret = 0;
    bool StartKeepAlive = false;
	int sendFailedCnt = 0;
	bool sendToSerFlag = true; 
    AlarmeventPush *pEvent = (AlarmeventPush *)pContext;
    prctl(PR_SET_NAME, (unsigned long)"AlarmeventPushThreadRun", 0, 0, 0);
    pEvent->_TimerID = 0;
    pEvent->_sendkeepalive = 0;
    pEvent->m_u32ReadPos = 0;
    pEvent->m_u32ReadIndex = 0;

    std::bitset<SUBS_MAX_NUM> m_subscribe_type; 

    pEvent->m_sessionId = newEventManage::instance().CreateSid(); 

    const IpcSysJsonPara::EventMotionParam_t *pEventMotionParam = NULL;
    GetStructPtrM(pEventMotionParam, IpcSysJsonPara::EventMotionParam_t, IpcSysJsonPara::TYPE_ALARM_EVENT);
    rs_memcpy_s(pEvent->bpLinkagePushSwitch, sizeof(pEvent->bpLinkagePushSwitch), pEventMotionParam->LinkagePushSwitch, sizeof(pEventMotionParam->LinkagePushSwitch));

    CreateSubs(pEvent->bpLinkagePushSwitch, m_subscribe_type, 0);

    Subs_Snap_res_t SnapRes = SNAP_VGA;
    bool unsubscribeflag = false; 
    newEventManage::instance().subscribe(pEvent->m_sessionId, pEvent->m_u32ReadIndex,
                                         pEvent->m_u32ReadPos, m_subscribe_type, SnapRes, unsubscribeflag, 60); 
    newEventManage::instance().CreRecList(pEvent->m_sessionId);

    while (!pEvent->_fgexit)
    {
		CURLcode curlCode = CURLE_OK;
        hl::json::Value arrPushList(hl::json::kArrayType);
        ApiArrayNode ndpushList("dev_net_info", 0, MAX_ALARMLIST_COUNT);
        ApiObjectNode ndAlarmObj("");
        hl::json::Value objPush(hl::json::kObjectType);

        string transfer;
        ApiRangeNode<string> ndDeviceName("device_name", 0, 128);
        ApiRangeNode<string> ndMac("mac", 0, 128);
        ApiRangeNode<string> ndIp("ip", 0, 128);
        ApiRangeNode<string> ndphy("phy", 0, 128);
        ApiRangeNode<string> ChannelName("ChannelName", 0, 128);
        ApiRangeNode<unsigned int> ndSubscribeId("subscribe_id", 1, 0xFFFFFFFF);
        ApiRangeNode<unsigned int> ndDataPos("data_pos", 0, 0xFFFFFFFF);

        GetStructPtrM(pEventMotionParam, IpcSysJsonPara::EventMotionParam_t, IpcSysJsonPara::TYPE_ALARM_EVENT);
        const IpcSysJsonPara::KeyParam_t *pstKeyParam = NULL;
        GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
        const IpcSysJsonPara::NetGeneralParam_t *pstNetGenParam = NULL;
        GetStructPtrM(pstNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);

		 
		if(!sendToSerFlag && pEventMotionParam->EventEnable == RS_TRUE && (pEventMotionParam->pushWay == 0 || pEventMotionParam->pushWay == 2))
		{
			if(pEvent->DetectServer())
			{
				sendToSerFlag = true;
				CDEBUG(DBG_COLOR_YELLOW, "Switch to send data!!!");
			}
			else
			{
				usleep(5 * 1000 * 1000);
				continue;
			}
		}
		else
		{
			sendToSerFlag = true;
		}

        if (memcmp(pEvent->bpLinkagePushSwitch, pEventMotionParam->LinkagePushSwitch, sizeof(pEventMotionParam->LinkagePushSwitch)) ||
            pEvent->statusChangeFlag || (sendFailedCnt >= 5 && sendToSerFlag)) 
        {
			if(sendFailedCnt >= 5 && sendToSerFlag)
			{
				sendFailedCnt = 0;
			}
            pEvent->statusChangeFlag = false;
            rs_memcpy_s(pEvent->bpLinkagePushSwitch, sizeof(pEvent->bpLinkagePushSwitch),
                        pEventMotionParam->LinkagePushSwitch, sizeof(pEventMotionParam->LinkagePushSwitch));

            CreateSubs(pEvent->bpLinkagePushSwitch, m_subscribe_type, 0);

            if (!newEventManage::instance().subscribe(pEvent->m_sessionId, pEvent->m_u32ReadIndex, pEvent->m_u32ReadPos,
                                                      m_subscribe_type, SnapRes, unsubscribeflag, 60)) 
            {
                
                pEvent->m_u32ReadIndex = 0;
                newEventManage::instance().subscribe(pEvent->m_sessionId, pEvent->m_u32ReadIndex, pEvent->m_u32ReadPos,
                                                     m_subscribe_type, SnapRes, unsubscribeflag, 60);
            }
        }

        if (!StartKeepAlive)
        {
            StartKeepAlive = true;
            if (pEventMotionParam->keepAliveInterval)
            {
                pEvent->startTimer();
            }
        }

        do
        {
            if ((pEventMotionParam->EventEnable == RS_FALSE) ||
                DisarmManage::Instance()->CheckEventPush())
            {
                break;
            }

            int ret = 0;

            std::vector<std::shared_ptr<newAlarmBase>> eventV = newEventManage::instance().takeAlarm(pEvent->m_sessionId, pEvent->m_u32ReadIndex,
                                                                                                     pEvent->m_u32ReadPos, ret, 8000);
            if (ret == -1) 
            {
                pEvent->m_u32ReadIndex = 0;
                newEventManage::instance().subscribe(pEvent->m_sessionId, pEvent->m_u32ReadIndex, pEvent->m_u32ReadPos,
                                                     m_subscribe_type, SnapRes, unsubscribeflag, 60);
            }

            if (eventV.empty())
            {  
                break;
            }

             
            string url;
            string fmtPwd;
            string jsonbody;
            string GetUrl;
            string Alarmtype;
            string sPhy;
            string channelname;
            
            char fmtTime[64];
            char fmtAddr[64];
            char fmtMac[64];
            rs_sprintf_s(fmtMac, sizeof(fmtMac), "%02X-%02X-%02X-%02X-%02X-%02X", pstKeyParam->MacAddr[0], pstKeyParam->MacAddr[1],
                    pstKeyParam->MacAddr[2], pstKeyParam->MacAddr[3],
                    pstKeyParam->MacAddr[4], pstKeyParam->MacAddr[5]);
            rs_sprintf_s(fmtAddr, sizeof(fmtAddr), "%d.%d.%d.%d", pstNetGenParam->IPAddr[0], pstNetGenParam->IPAddr[1],
                    pstNetGenParam->IPAddr[2], pstNetGenParam->IPAddr[3]);

            if (CHK_BIT(&pstNetGenParam->NetworkMode, DHCP) || CHK_BIT(&pstNetGenParam->NetworkMode, PPPOE) ||
                CHK_BIT(&pstNetGenParam->NetworkMode, WIFI))
            {
                RS_U8 u8IpAddr[4] = {0};
                RS_U8 u8NetMask[4] = {0};
                if (-1 != GetIpAndNetMask(u8IpAddr, u8NetMask))
                {
                    rs_sprintf_s(fmtAddr, sizeof(fmtAddr), "%d.%d.%d.%d", u8IpAddr[0], u8IpAddr[1], u8IpAddr[2], u8IpAddr[3]);
                }

                if (CHK_BIT(&pstNetGenParam->NetworkMode, WIFI))
                {
                    GetIpAndNetMask(u8IpAddr, NULL, "wlan0");
                    rs_sprintf_s(fmtAddr, sizeof(fmtAddr), "%d.%d.%d.%d", u8IpAddr[0], u8IpAddr[1], u8IpAddr[2], u8IpAddr[3]);
                }

                if (CHK_BIT(&pstNetGenParam->NetworkMode, PPPOE))
                {
                    if (-1 != GetIpAndNetMask(u8IpAddr, u8NetMask, "ppp0"))
                    {
                        rs_sprintf_s(fmtAddr, sizeof(fmtAddr), "%d.%d.%d.%d", u8IpAddr[0], u8IpAddr[1], u8IpAddr[2], u8IpAddr[3]);
                    }
                }
            }

            if (CHK_BIT(&pstNetGenParam->NetworkMode, WIFI))
            {
                sPhy = "wlan0";
            }
            else if (CHK_BIT(&pstNetGenParam->NetworkMode, PPPOE))
            {
                sPhy = "ppp0";
            }
            else
            {
                sPhy = "eth0";
            }

            channelname = pEventMotionParam->name;

            pEvent->MakeHttpRequestUrl(url, pEventMotionParam->addr, pEventMotionParam->port, pEventMotionParam->url, pEventMotionParam->pushWay);
            pEvent->MakeAuthUserPwd(fmtPwd, pEventMotionParam->UserName, pEventMotionParam->password);

            if(pEventMotionParam->pushWay == 0 || pEventMotionParam->pushWay == 2)//http
            {
                if (pEventMotionParam->Method) // POST
                {
                    hl::json::Value v;
                    web::reply_handle_type handle;
                    AutoReply rep(handle, v);

                    transfer = pstKeyParam->DeviceName;
                    rep.AddMember(ndDeviceName, transfer, &objPush);
                    transfer = fmtMac;
                    rep.AddMember(ndMac, transfer, &objPush);
                    transfer = fmtAddr;
                    rep.AddMember(ndIp, transfer, &objPush);
                    rep.AddMember(ndphy, sPhy, &objPush);
                    rep.AddMember(ChannelName, channelname, &objPush);
                    rep.AddMember(ndAlarmObj, objPush, &arrPushList);
                    rep.AddMember(ndpushList, ndAlarmObj, arrPushList);

                    mini_http::action_NewEventCheck(rep, pEvent->m_sessionId, eventV); 
                    rep.AddMember(ndSubscribeId, pEvent->m_u32ReadIndex);
                    rep.AddMember(ndDataPos, pEvent->m_u32ReadPos);

                    hl::json::document doc;
                    hl::json::Value &Data = rep.GetData();
                    if (rep.EventPushNodata) 
                        break;
                    doc.AddMember("data", Data, doc.GetAllocator());
                    rapidjson::StringBuffer buffer;
                    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
                    doc.Accept(writer);

                    jsonbody = buffer.GetString();

                    pEvent->POST_PushAlarmevent4Curl(url, fmtPwd, jsonbody, curlCode);
                }
                else // GET
                {
					std::vector<ALARM_INFO_S> alarmvec;
                    while (!eventV.empty())
                    {
                        ALARM_INFO_S AlarmInfo;
                        std::shared_ptr<newAlarmBase> AlarmBase = eventV[0];
                        eventV.erase(eventV.begin());
                        if (AlarmBase->getAlarmType() != ALARMEVENT)
                        {
                            continue;
                        }
                        std::shared_ptr<newAlarmEvent> newAlarmEventInfo = std::dynamic_pointer_cast<newAlarmEvent>(AlarmBase);
                        AlarmInfo = *(newAlarmEventInfo->getEventInfo());
							alarmvec.push_back(AlarmInfo);
					
						
						if(AlarmInfo.AlarmType == COMBINED_ALARM_E)
						{
							const IpcSysJsonPara::CombinationAlarm_Param_t *pstCombinationAlarmParam = NULL;
							GetStructPtrM(pstCombinationAlarmParam, IpcSysJsonPara::CombinationAlarm_Param_t, IpcSysJsonPara::TYPE_ALARM_COMBINED);
							if(!pstCombinationAlarmParam[AlarmInfo.CombinedAlarm.groupid].EventPushSwitch)
								continue;
						}
					}

                    while(!alarmvec.empty())
				    {
				        ALARM_INFO_S AlarmInfo = alarmvec[0];
				        alarmvec.erase(alarmvec.begin());
                        pEvent->MakeEventPushTime(fmtTime, &AlarmInfo.AlarmTime, sizeof(fmtTime));
                        pEvent->GetEventType(&AlarmInfo, Alarmtype);

                        if (pEventMotionParam->AlarmPrecise  && AlarmInfo.AlarmType != COMBINED_ALARM_E)
                        {
                            pEvent->MakeGetEventPushBody(GetUrl, url, Alarmtype.c_str(), fmtTime,
                                                         (ALARM_STOP == AlarmInfo.GeneralAlarm.s32Status) ? "stop" : "start",
                                                         pEventMotionParam->name, fmtMac, AlarmInfo.GeneralAlarm.s32Channel);
                        }
                        else
                        {
                            if (ALARM_START == AlarmInfo.GeneralAlarm.s32Status || AlarmInfo.AlarmType == COMBINED_ALARM_E)
                            {
                                pEvent->MakeGetEventPushBody(GetUrl, url, Alarmtype.c_str(), fmtTime, NULL,
                                                             pEventMotionParam->name, fmtMac, AlarmInfo.GeneralAlarm.s32Channel);
                            }
                            else
                            {
                                continue;
                            }
                        }
                        pEvent->GET_PushAlarmevent4Curl(GetUrl, fmtPwd, curlCode);
                    }
                }
				CDEBUG(DBG_COLOR_PURPLE, " curlCode:[%d]  sendFailedCnt:[%d]",curlCode,sendFailedCnt);
				if(CURLE_OK != curlCode && CURLE_UNSUPPORTED_PROTOCOL != curlCode)
				{
					if(++sendFailedCnt >= 5)
					{
						newEventManage::instance().subscribe(pEvent->m_sessionId, pEvent->m_u32ReadIndex, pEvent->m_u32ReadPos,
                                                     m_subscribe_type, SnapRes, true, 60);
						sendToSerFlag = false;
						CDEBUG(DBG_COLOR_YELLOW, "Switch to detect server!!!");
					}
				}
				else
				{
					sendFailedCnt = 0;
				}
            }
            else // UDP
            {
                hl::json::Value v;
                web::reply_handle_type handle;
                AutoReply rep(handle, v);

                transfer = pstKeyParam->DeviceName;
                rep.AddMember(ndDeviceName, transfer, &objPush);
                transfer = fmtMac;
                rep.AddMember(ndMac, transfer, &objPush);
                transfer = fmtAddr;
                rep.AddMember(ndIp, transfer, &objPush);
                rep.AddMember(ndphy, sPhy, &objPush);
                rep.AddMember(ChannelName, channelname, &objPush);
                rep.AddMember(ndAlarmObj, objPush, &arrPushList);
                rep.AddMember(ndpushList, ndAlarmObj, arrPushList);

                mini_http::action_NewEventCheck(rep, pEvent->m_sessionId, eventV, false); 
                rep.AddMember(ndSubscribeId, pEvent->m_u32ReadIndex);
                rep.AddMember(ndDataPos, pEvent->m_u32ReadPos);

                hl::json::document doc;
                hl::json::Value &Data = rep.GetData();
                if (rep.EventPushNodata) 
                    break;
                doc.AddMember("data", Data, doc.GetAllocator());
                rapidjson::StringBuffer buffer;
                rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
                doc.Accept(writer);

                jsonbody = buffer.GetString();

                if (pEventMotionParam->udpMethod == 0) // Unicast
                    pEvent->UDP_UnicastPush(jsonbody, pEventMotionParam->udp_port, pEventMotionParam->addr);
                else if (pEventMotionParam->udpMethod == 1) // Multicast
                    pEvent->UDP_MulticastPush(jsonbody, pEventMotionParam->udp_port, pEventMotionParam->MulticastAddr);
                else // Broadcast
                    pEvent->UDP_BroadcastPush(jsonbody, pEventMotionParam->udp_port);
				
				sendFailedCnt = 0;
            }
        } while (0);

        
        if ((pEventMotionParam->EventEnable == RS_TRUE && pEvent->_sendkeepalive == RS_TRUE) && (pEventMotionParam->pushWay == 0 || pEventMotionParam->pushWay == 2))
        {
            string url, fmtPwd, jsonbody;
            pEvent->_sendkeepalive = false;
            pEvent->MakeHttpRequestUrl(url, pEventMotionParam->addr, pEventMotionParam->port, "API/HttpListening/KeepLive", pEventMotionParam->pushWay);
            pEvent->MakeAuthUserPwd(fmtPwd, pEventMotionParam->UserName, pEventMotionParam->password);
            pEvent->MakeKeepAliveBody(jsonbody);
            pEvent->POST_PushAlarmevent4Curl(url, fmtPwd, jsonbody, curlCode, 3);
        }

        usleep(20 * 1000);
    }

    DEBUG("AlarmeventPushThreadRun thread exit!");
    return NULL;
}

void AlarmeventPush::MakeAuthUserPwd(std::string &fmtPwd, const char *pUser, const char *pwd)
{
    std::ostringstream os;
    if ((pwd != NULL && strlen(pwd) > 0) &&
        (pUser != NULL && strlen(pUser) > 0))
    {
        os << pUser << ":" << pwd;
        fmtPwd = os.str();
    }
}

void AlarmeventPush::MakeHttpRequestUrl(std::string &fmtUrl, const char *pHost,
                                        unsigned int Port, const char *ptakeUrl, int httpType)
{
    std::ostringstream os;

    if (0 == httpType)
        os << "http://";
    else if (2 == httpType)
        os << "https://";
	os<<pHost<<":"<<Port;
	os<<"/"<<ptakeUrl;

    fmtUrl = os.str();
}

void AlarmeventPush::MakeEventPushTime(char *fmtTime, const DateTime_t *pTime, int fmtTime_size)
{
    rs_sprintf_s(fmtTime, fmtTime_size, "%d-%d-%d_%d:%d:%d", pTime->year, pTime->month, pTime->day, pTime->hour, pTime->minute, pTime->second);
}

void AlarmeventPush::MakeGetEventPushBody(std::string &fmtUrl, std::string &Url, const char *pEventType, const char *pCreatetime,
                                          const char *pEventaction, const char *pChannelName, const char *pMac, int s32LinkChn)
{
    char s8Chn[16]{};
    rs_sprintf_s(s8Chn, sizeof(s8Chn), "CH%d", s32LinkChn + 1);

    std::ostringstream os;
    std::cout << "pChannelName:" << pChannelName << "[" << strlen(pChannelName) << "]" << endl;
    if (strlen(pChannelName) > 0)
    {
		std::string ChannelName = pChannelName;
		while(std::string::npos != ChannelName.find(" "))
	    {
	        ChannelName = ChannelName.replace(ChannelName.find(" "), 1, "%20");
	    }

        if (pEventaction != NULL)
            os << Url << "?Chn[]=" << s8Chn << "&EventType=" << pEventType << "&EventTime=" << pCreatetime << "&EventAction=" << pEventaction << "&ChannelName=" << ChannelName << "&MACAddress=" << pMac;
        else
            os << Url << "?Chn[]=" << s8Chn << "&EventType=" << pEventType << "&EventTime=" << pCreatetime << "&ChannelName=" << ChannelName << "&MACAddress=" << pMac;
    }
    else
    {
        if (pEventaction != NULL)
            os << Url << "?Chn[]=" << s8Chn << "&EventType=" << pEventType << "&EventTime=" << pCreatetime << "&EventAction=" << pEventaction << "&MACAddress=" << pMac;
        else
            os << Url << "?Chn[]=" << s8Chn << "&EventType=" << pEventType << "&EventTime=" << pCreatetime << "&MACAddress=" << pMac;
    }

    fmtUrl = os.str();
}

bool AlarmeventPush::MakeKeepAliveBody(std::string &jsonbody)
{
    hl::json::document doc;
    doc.AddMember("result", "success", doc.GetAllocator());
    rapidjson::Value Data(rapidjson::kObjectType);

    doc.AddMember("data", Data, doc.GetAllocator());

    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    doc.Accept(writer);

    jsonbody = buffer.GetString();
    return true;
}

bool AlarmeventPush::POST_PushAlarmevent4Curl(const std::string& reqUrl, const std::string& userIdPwd, const std::string& jsonbody, CURLcode &curlCode, int timeout)
{
    curl_slist *pheaders = NULL;
    CURL *pCurl = NULL;
    std::ostringstream os;
    long httpCode = 0;
    
    pCurl = curl_easy_init();
    if (NULL == pCurl)
    {
        DEBUG("curl_easy_init() called failed!\r\n");
        return false;
    }

    os << "Content-Type"
       << ": "
       << "application/json;charset=UTF-8";
    pheaders = curl_slist_append(pheaders, os.str().c_str());
    os.str("");

    os << "Content-Length"
       << ": " << jsonbody.size();
    pheaders = curl_slist_append(pheaders, os.str().c_str());
    os.str("");

    curl_easy_setopt(pCurl, CURLOPT_HTTPHEADER, pheaders); // set HTTP Header

    if (0 == strncmp(reqUrl.c_str(), "https://", 8))
    {
        curl_easy_setopt(pCurl, CURLOPT_CAINFO, CACERT_PATH);
    }

    if (userIdPwd.size() > 0)
    {
        curl_easy_setopt(pCurl, CURLOPT_USERPWD, userIdPwd.c_str());
    }

    curl_easy_setopt(pCurl, CURLOPT_URL, reqUrl.c_str()); // set HTTP Url
    curl_easy_setopt(pCurl, CURLOPT_CUSTOMREQUEST, "POST");
    curl_easy_setopt(pCurl, CURLOPT_POSTFIELDS, jsonbody.c_str());
    curl_easy_setopt(pCurl, CURLOPT_POSTFIELDSIZE, jsonbody.size());
    curl_easy_setopt(pCurl, CURLOPT_MAXREDIRS, 50L);
    curl_easy_setopt(pCurl, CURLOPT_NOPROGRESS, 1L);
    curl_easy_setopt(pCurl, CURLOPT_HTTPAUTH, (long)CURLAUTH_DIGEST);
    curl_easy_setopt(pCurl, CURLOPT_TCP_KEEPALIVE, 1L);
    curl_easy_setopt(pCurl, CURLOPT_VERBOSE, 1L);
    curl_easy_setopt(pCurl, CURLOPT_NOSIGNAL, 1L);
    
    if (0 == strncmp(reqUrl.c_str(), "https://", 8))
    {
        curl_easy_setopt(pCurl, CURLOPT_SSLVERSION, CURL_SSLVERSION_TLSv1_2);
        
        curl_easy_setopt(pCurl, CURLOPT_SSL_CIPHER_LIST, "ECDHE-ECDSA-AES256-GCM-SHA384:ECDHE-RSA-AES256-GCM-SHA384:ECDHE-ECDSA-CHACHA20-POLY1305:ECDHE-RSA-CHACHA20-POLY1305");
        
        curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYPEER, 1L);
        curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYHOST, 2L);
    }
    else
    {
        curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYPEER, 0L);
    }
    curl_easy_setopt(pCurl, CURLOPT_TIMEOUT, timeout);
    curl_easy_setopt(pCurl, CURLOPT_CONNECTTIMEOUT, timeout);

    curlCode = curl_easy_perform(pCurl);
    if (CURLE_OK != curlCode)
    {
        DEBUG("curl_easy_perform(%s) called failed: %s curlCode: %d", reqUrl.c_str(), curl_easy_strerror(curlCode), curlCode);
        curl_slist_free_all(pheaders);
        curl_easy_cleanup(pCurl);
        return false;
    }

    curl_easy_getinfo(pCurl, CURLINFO_RESPONSE_CODE, &httpCode);
    curl_slist_free_all(pheaders);
    curl_easy_cleanup(pCurl);
    if (200 == httpCode)
    {
        DEBUG("POST_PushAlarmevent4Curl push success!!!");
        return true;
    }
    else
    {
        DEBUG("POST_PushAlarmevent4Curl push failure!!!");
        return false;
    }
}

bool AlarmeventPush::GET_PushAlarmevent4Curl(const std::string &reqUrl, const std::string &userIdPwd, CURLcode &curlCode)
{
    struct curl_slist *pheaders = NULL;
    
    CURL *pCurl = NULL;
    std::ostringstream os;
    long httpCode = 0;

    pCurl = curl_easy_init();
    if (NULL == pCurl)
    {
        DEBUG("curl_easy_init() called failed!\r\n");
        return false;
    }

    os << "Content-Type"
       << ": "
       << "application/json;charset=UTF-8";
    pheaders = curl_slist_append(pheaders, os.str().c_str());
    os.str("");

    curl_easy_setopt(pCurl, CURLOPT_HTTPHEADER, pheaders); // set HTTP Header

    if (userIdPwd.size() > 0)
    {
        curl_easy_setopt(pCurl, CURLOPT_USERPWD, userIdPwd.c_str());
    }

    curl_easy_setopt(pCurl, CURLOPT_URL, reqUrl.c_str()); // set HTTP Url
    curl_easy_setopt(pCurl, CURLOPT_CUSTOMREQUEST, "GET");
    curl_easy_setopt(pCurl, CURLOPT_MAXREDIRS, 50L);
    curl_easy_setopt(pCurl, CURLOPT_NOPROGRESS, 1L);
    curl_easy_setopt(pCurl, CURLOPT_HTTPAUTH, (long)CURLAUTH_DIGEST);
    curl_easy_setopt(pCurl, CURLOPT_TCP_KEEPALIVE, 1L);
    curl_easy_setopt(pCurl, CURLOPT_VERBOSE, 1L);
    curl_easy_setopt(pCurl, CURLOPT_NOSIGNAL, 1L); // thread safe requirement
    curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(pCurl, CURLOPT_TIMEOUT, 10L);        //
    curl_easy_setopt(pCurl, CURLOPT_CONNECTTIMEOUT, 10L); //

    curlCode = curl_easy_perform(pCurl);
    if (CURLE_OK != curlCode)
    {
        DEBUG("curl_easy_perform(%s) called failed: %s\r\n",
              reqUrl.c_str(), curl_easy_strerror(curlCode));
        curl_slist_free_all(pheaders);
        curl_easy_cleanup(pCurl);
        return false;
    }

    curl_easy_getinfo(pCurl, CURLINFO_RESPONSE_CODE, &httpCode);
    curl_slist_free_all(pheaders);
    curl_easy_cleanup(pCurl);
    if (200 == httpCode)
    {
        DEBUG("GET_PushAlarmevent4Curl push success!!!");
        return true;
    }
    else
    {
        DEBUG("GET_PushAlarmevent4Curl push failure!!!");
        return false;
    }
}

bool AlarmeventPush::UDP_UnicastPush(const std::string reqUrl, int port, const char *pHost) 
{
    
    int udp_socket = socket(AF_INET, SOCK_DGRAM, 0);
    if (-1 == udp_socket)
    {
        DEBUG("create socket error");
        return -1;
    }

    
    struct sockaddr_in sockaddr_i;
    memset(&sockaddr_i, 0, sizeof(sockaddr_i));
    sockaddr_i.sin_family = AF_INET;
    sockaddr_i.sin_port = htons(port);
    sockaddr_i.sin_addr.s_addr = inet_addr(pHost);

    int ret = sendto(udp_socket, reqUrl.c_str(), reqUrl.size(), 0, (struct sockaddr *)&sockaddr_i, sizeof(sockaddr_i));
    if (ret < 0)
    {
        DEBUG("sendto error");
    }

    
    close(udp_socket);
    return 0;
}

bool AlarmeventPush::UDP_MulticastPush(const std::string reqUrl, int port, const char *pHost)
{
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
    {
        DEBUG("create socket error");
        return -1;
    }

    struct sockaddr_in mcast_addr;
    memset(&mcast_addr, 0, sizeof(mcast_addr));
    mcast_addr.sin_family = AF_INET;
    mcast_addr.sin_addr.s_addr = inet_addr(pHost);
    mcast_addr.sin_port = htons(port);

    
    int ret = sendto(sockfd, reqUrl.c_str(), reqUrl.size(), 0, (struct sockaddr *)&mcast_addr, sizeof(struct sockaddr_in));
    if (ret < 0)
    {
        DEBUG("sendto error");
    }

    close(sockfd);
    return 0;
}

bool AlarmeventPush::UDP_BroadcastPush(const std::string reqUrl, int port)
{
    
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
    {
        DEBUG("create socket error");
        return -1;
    }
    
    int on = 1;
    int ret = setsockopt(sockfd, SOL_SOCKET, SO_BROADCAST, &on, sizeof(on));
    if (ret < 0)
    {
        DEBUG("setsockopt error");
        goto err;
    }

    
    struct sockaddr_in dest_addr;
    memset(&dest_addr, 0, sizeof(dest_addr));
    dest_addr.sin_family = AF_INET;                           
    dest_addr.sin_port = htons(port);                         
    dest_addr.sin_addr.s_addr = inet_addr(MULTICASTADDR); 

    
    ret = sendto(sockfd, reqUrl.c_str(), reqUrl.size(), 0, (struct sockaddr *)&dest_addr, sizeof(struct sockaddr_in));
    if (ret < 0)
    {
        DEBUG("sendto error");
        goto err;
    }
err:
    
    close(sockfd);
    return 0;
}

 
bool AlarmeventPush::DetectServer()
{
    string url, fmtPwd;
	CURLcode curlCode;
	const IpcSysJsonPara::EventMotionParam_t *pEventMotionParam = NULL;
	GetStructPtrM(pEventMotionParam, IpcSysJsonPara::EventMotionParam_t, IpcSysJsonPara::TYPE_ALARM_EVENT);
	MakeHttpRequestUrl(url, pEventMotionParam->addr, pEventMotionParam->port, "API/DetectServer", pEventMotionParam->pushWay);
    MakeAuthUserPwd(fmtPwd, pEventMotionParam->UserName, pEventMotionParam->password);
	POST_PushAlarmevent4Curl(url, fmtPwd, "{}", curlCode, 3);

	if(CURLE_OK == curlCode || CURLE_UNSUPPORTED_PROTOCOL == curlCode)
	{
		return true;
	}
	return false;
}

