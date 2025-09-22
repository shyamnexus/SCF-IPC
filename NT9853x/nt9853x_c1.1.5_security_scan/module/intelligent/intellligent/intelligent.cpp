#ifdef _SUPPORT_INT_V3_

#include "intelligent.h"
#include "bitoperation.h"
#include "json_ai_param.h"
#include "json_param_manage.h"
#include <algorithm>
#include "httpapi_optlog.h"
#include "commonfunc.h"
#include "rsapplyparams.h"
#include "alarmmanage.h"
#include "lightsiren_manager.h"
#include "mainthread.h"
#include "sdkcp_manage.h"
#include "sdkcp_api.h"
#include "int_analyse.h"
#include "NewEventAlarm.h"
#include "comm_def.h"
#include "RSNetProtocol.h"
#include "systimemanage.h"
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
#include "pub_metadata.h"
#endif
#ifdef _SUPPORT_MOTIONSEARCH_
#include "motionsearch.h"
#endif
#include "mediamanage.h"
#ifdef _SUPPORT_IMAGES_DOUBLE_BACKUP_
#include <fstream>
#endif
#include "pub_intelligent.h"
#include "commondevfunc.h"
 void CIntelligent::ResultInfoCb(unsigned char u8Chn, SdkCp::AiFuncType_E eFuncType, const SdkCp::AiResultInfo_S &stResult)
{
#if 0
    CDEBUG(DBG_COLOR_BLUE, "[CH%d] eFuncType = %d, bResult = %d, u32ObjNum = %d",
           u8Chn + 1, eFuncType, stResult.bResult, stResult.u32ObjNum);
    for (const auto &pair : stResult.ObjTypes)
    {
        CDEBUG(DBG_COLOR_PURPLE, "ObjTypes = %d", pair);
    }
#endif

    
#ifdef _SUPPORT_PIC_PRIVACY_
    if (pIpcJParmManage().getFuncSwitch()->SupportInprivateMode)
    {
        const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
        GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);

        if (pstOsdParam[u8Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch)
            return;
    }
#endif

    if (eFuncType == SdkCp::ASD_E)
    {
        AlarmManage::Instance()->UploadAlarm(ALARM_SOUND_DETECTION, stResult.bResult, u8Chn);
    }
    else if (eFuncType == SdkCp::RSD_E)
    {
        AlarmManage::Instance()->UploadAlarm(ALARM_RSD, stResult.bResult, u8Chn);
    }
    else if (eFuncType == SdkCp::MD_E)
    {
        if (LightSiren_Manager::Instance()->is_ignore_md_alarm(u8Chn))
            AlarmManage::Instance()->UploadAlarm(ALARM_MOTION, false, u8Chn);
        else
            AlarmManage::Instance()->UploadAlarm(ALARM_MOTION, stResult.bResult, u8Chn);
    }
    else if (eFuncType == SdkCp::SMD_E)
    {
        unsigned char u8SubType = 0;

        for (const auto &pair : stResult.ObjTypes)
        {
            if (pair == SdkCp::PERSON_E)
                SET_BIT(&u8SubType, SUB_ALARM_PERSON);
            else if (pair == SdkCp::MOTOR_VEHICLE_E)
                SET_BIT(&u8SubType, SUB_ALARM_VEHICLE);
            else if (pair == SdkCp::NON_MOTOR_VEHICLE_E)
                SET_BIT(&u8SubType, SUB_ALARM_NONMOTOR);
        }

        AlarmManage::Instance()->UploadAlarm(ALARM_MOTION, stResult.bResult, u8Chn, u8SubType);
    }
    else if (eFuncType == SdkCp::VT_E)
    {
        if (MainThread::Instance()->m_focusState[u8Chn])
            AlarmManage::Instance()->UploadAlarm(ALARM_OD, false, u8Chn);
        else
            AlarmManage::Instance()->UploadAlarm(ALARM_OD, stResult.bResult, u8Chn);
    }
    else if (eFuncType == SdkCp::LCD_E)
    {
        unsigned char u8SubType = 0;

		for (const auto &pair : stResult.ObjTypes)
        {
            if (pair == SdkCp::PERSON_E)
                SET_BIT(&u8SubType, SUB_ALARM_PERSON);
            else if (pair == SdkCp::MOTOR_VEHICLE_E)
                SET_BIT(&u8SubType, SUB_ALARM_VEHICLE);
            else if (pair == SdkCp::NON_MOTOR_VEHICLE_E)
                SET_BIT(&u8SubType, SUB_ALARM_NONMOTOR);
        }
        
        AlarmManage::Instance()->UploadAlarm(ALARM_PEALINE, stResult.bResult, u8Chn, u8SubType);
    }
    else if (eFuncType == SdkCp::SOD_E)
    {
        AlarmManage::Instance()->UploadAlarm(ALARM_OSC, stResult.bResult, u8Chn);
    }
    else if (eFuncType == SdkCp::FD_E)
    {
        AlarmManage::Instance()->UploadAlarm(ALARM_FD, stResult.bResult, u8Chn);
    }
    else if (eFuncType == SdkCp::PVD_E)
    {
        unsigned char u8SubType = 0;

		for (const auto &pair : stResult.ObjTypes)
        {
            if (pair == SdkCp::PERSON_E)
                SET_BIT(&u8SubType, SUB_ALARM_PERSON);
            else if (pair == SdkCp::MOTOR_VEHICLE_E)
                SET_BIT(&u8SubType, SUB_ALARM_VEHICLE);
            else if (pair == SdkCp::NON_MOTOR_VEHICLE_E)
                SET_BIT(&u8SubType, SUB_ALARM_NONMOTOR);
        }
        AlarmManage::Instance()->UploadAlarm(ALARM_PD, stResult.bResult, u8Chn, u8SubType);
    }
    else if (eFuncType == SdkCp::CC_E)
    {
        const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
        GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
        if (pstOsdParam[u8Chn][OSD_CHN_ALARM].OSDSwitch)
        {
            char s8Text[32]{};
            rs_sprintf_s(s8Text, sizeof(s8Text), "In:%4u  Out:%4u  Total:%4u",
                         stResult.stCcInfo.u16InNum, stResult.stCcInfo.u16OutNum,
                         stResult.stCcInfo.u16InNum + stResult.stCcInfo.u16OutNum);
            SdkCp::UpdateOsdAlarmText(u8Chn, s8Text);
        }

        static std::vector<unsigned short> vLastInNum(MAX_CHN_NUM, 0xffff), vLastOutNum(MAX_CHN_NUM, 0xffff);

        if ((stResult.stCcInfo.u16InNum != vLastInNum[u8Chn]) ||
            (stResult.stCcInfo.u16OutNum != vLastOutNum[u8Chn]))
        {
            const IpcSysJsonPara::PDFDCCParam_t *pstCcParam = NULL;
            GetStructPtrM(pstCcParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_CC);

            if ((stResult.stCcInfo.u16InNum >= stResult.stCcInfo.u16OutNum) &&
                (stResult.stCcInfo.u16InNum - stResult.stCcInfo.u16OutNum >= pstCcParam[u8Chn].cc.AlarmNum))
                AlarmManage::Instance()->UploadAlarm(ALARM_CC, true, u8Chn);
            else
                AlarmManage::Instance()->UploadAlarm(ALARM_CC, false, u8Chn);

            if ((stResult.stCcInfo.u16InNum > vLastInNum[u8Chn]) ||
                (stResult.stCcInfo.u16OutNum > vLastOutNum[u8Chn]))
            {
                std::vector<char> vCcData(sizeof(rsCrossHeadInf) + sizeof(rsCrossObjInf), 0);

                rsCrossHeadInf *pstCrossHead = (rsCrossHeadInf *)vCcData.data();
                pstCrossHead->structSize = sizeof(rsCrossHeadInf);
                pstCrossHead->objNum = 1;

                rsCrossObjInf *pstCrossObj = (rsCrossObjInf *)(vCcData.data() + sizeof(rsCrossHeadInf));
                pstCrossObj->structSize = sizeof(rsCrossObjInf);
                pstCrossObj->inNum = stResult.stCcInfo.u16InNum - vLastInNum[u8Chn];
                pstCrossObj->outNum = stResult.stCcInfo.u16OutNum - vLastOutNum[u8Chn];
                pstCrossObj->inSumNum = stResult.stCcInfo.u16InNum;
                pstCrossObj->outSumNum = stResult.stCcInfo.u16OutNum;

                if (stResult.ObjTypes.end() != stResult.ObjTypes.find(SdkCp::MOTION_E))
                    pstCrossObj->objType = 0;
                else if (stResult.ObjTypes.end() != stResult.ObjTypes.find(SdkCp::PERSON_E))
                    pstCrossObj->objType = 1;
                else if (stResult.ObjTypes.end() != stResult.ObjTypes.find(SdkCp::MOTOR_VEHICLE_E))
                    pstCrossObj->objType = 2;
                else if (stResult.ObjTypes.end() != stResult.ObjTypes.find(SdkCp::NON_MOTOR_VEHICLE_E))
                    pstCrossObj->objType = 4;

                CIntAnalyse::Instance()->StreamMsgReport(u8Chn, SRT_CrossCount, vCcData.data(), vCcData.size());

                
                std::shared_ptr<newAlarmBase> AlarmInfo = std::make_shared<ccAlarmInfo>(CCALARM, std::make_shared<std::vector<char>>(vCcData));
                newEventManage::instance().addAlarm(SUBS_CC, CCALARM, AlarmInfo);
            }

            vLastInNum[u8Chn] = stResult.stCcInfo.u16InNum;
            vLastOutNum[u8Chn] = stResult.stCcInfo.u16OutNum;
        }
        else
        {
            AlarmManage::Instance()->UploadAlarm(ALARM_CC, false, u8Chn);
        }
    }
    else if (eFuncType == SdkCp::LPD_E)
    {
        AlarmManage::Instance()->UploadAlarm(ALARM_LPD, stResult.bResult, u8Chn);
    }
    else if (eFuncType == SdkCp::CD_E)
    {
        const IpcSysJsonPara::CDQDParam_t *pstCdParam = NULL;
        GetStructPtrM(pstCdParam, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDAREA);
        const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
        GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);

        if (pstOsdParam[u8Chn][OSD_CHN_ALARM].OSDSwitch)
        {
            char s8Text[32]{};
            rs_sprintf_s(s8Text, sizeof(s8Text), "Inside: %4u Available: %4u",
                         stResult.u32ObjNum, pstCdParam[u8Chn].MaxDetNum);
            SdkCp::UpdateOsdAlarmText(u8Chn, s8Text);
        }

        AlarmManage::Instance()->UploadAlarm(ALARM_CD, (stResult.u32ObjNum > pstCdParam[u8Chn].MaxDetNum) ? true : false, u8Chn);
    }
    else if (eFuncType == SdkCp::QD_E)
    {
        const IpcSysJsonPara::CDQDParam_t *pstQdParam = NULL;
        GetStructPtrM(pstQdParam, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDQUE);
        const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
        GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);

        if (pstOsdParam[u8Chn][OSD_CHN_ALARM].OSDSwitch)
        {
            char s8Text[40]{};
            rs_sprintf_s(s8Text, sizeof(s8Text), "In Queue: %4u Service time: %4u",
                         stResult.u32ObjNum, stResult.stQdInfo.u16LastProTime);
            SdkCp::UpdateOsdAlarmText(u8Chn, s8Text);
        }

        if ((stResult.u32ObjNum > pstQdParam[u8Chn].MaxDetNum) ||
            (stResult.stQdInfo.u16LastProTime > pstQdParam[u8Chn].MaxProTime) ||
            (stResult.stQdInfo.u16CurProTime > pstQdParam[u8Chn].MaxProTime))
        {
            AlarmManage::Instance()->UploadAlarm(ALARM_QD, true, u8Chn);
        }
        else
        {
            AlarmManage::Instance()->UploadAlarm(ALARM_QD, false, u8Chn);
        }
    }
    else if (eFuncType == SdkCp::INTRUSION_E)
    {
        unsigned char u8SubType = 0;

		for (const auto &pair : stResult.ObjTypes)
        {
            if (pair == SdkCp::PERSON_E)
                SET_BIT(&u8SubType, SUB_ALARM_PERSON);
            else if (pair == SdkCp::MOTOR_VEHICLE_E)
                SET_BIT(&u8SubType, SUB_ALARM_VEHICLE);
            else if (pair == SdkCp::NON_MOTOR_VEHICLE_E)
                SET_BIT(&u8SubType, SUB_ALARM_NONMOTOR);
        }
        AlarmManage::Instance()->UploadAlarm(ALARM_INTRUSION, stResult.bResult, u8Chn, u8SubType);
    }
    else if (eFuncType == SdkCp::ENTER_REGION_E)
    {
        unsigned char u8SubType = 0;

		for (const auto &pair : stResult.ObjTypes)
        {
            if (pair == SdkCp::PERSON_E)
                SET_BIT(&u8SubType, SUB_ALARM_PERSON);
            else if (pair == SdkCp::MOTOR_VEHICLE_E)
                SET_BIT(&u8SubType, SUB_ALARM_VEHICLE);
            else if (pair == SdkCp::NON_MOTOR_VEHICLE_E)
                SET_BIT(&u8SubType, SUB_ALARM_NONMOTOR);
        }
        AlarmManage::Instance()->UploadAlarm(ALARM_REGIONENTRANCE, stResult.bResult, u8Chn, u8SubType);
    }
    else if (eFuncType == SdkCp::EXIT_REGION_E)
    {
        unsigned char u8SubType = 0;

		for (const auto &pair : stResult.ObjTypes)
        {
            if (pair == SdkCp::PERSON_E)
                SET_BIT(&u8SubType, SUB_ALARM_PERSON);
            else if (pair == SdkCp::MOTOR_VEHICLE_E)
                SET_BIT(&u8SubType, SUB_ALARM_VEHICLE);
            else if (pair == SdkCp::NON_MOTOR_VEHICLE_E)
                SET_BIT(&u8SubType, SUB_ALARM_NONMOTOR);
        }
        AlarmManage::Instance()->UploadAlarm(ALARM_REGIONEXITING, stResult.bResult, u8Chn, u8SubType);
    }
    else if (eFuncType == SdkCp::MOTION_SEARCH_E)
    {
#ifdef _SUPPORT_MOTIONSEARCH_
        static unsigned int u32LastSec[MAX_CHN_NUM]{};
        unsigned int u32CurSec = SysTimeManage::GetClockMonotonicSec();

        if (u32CurSec != u32LastSec[u8Chn])
        {
            bool bFind = false;
            unsigned int u32MdResult[18]{};

            for (int i = 0; i < 30; i++)
            {
                for (int j = 0; j < 44; j++)
                {
                    if (CHK_BIT(&stResult.stMotionSearch.u8Region[(i * 44 + j) / 8], (i * 44 + j) % 8))
                    {
                        int k = i >> 1;
                        int t = j >> 1;
                        u32MdResult[k] |= (1 << t);
                        bFind = true;
                    }
                }
            }

            if (bFind)
            {
                ALARM_INFO_S stAlarmList{};
                stAlarmList.AlarmType = MOTION_SEARCH_ALARM_E;
                stAlarmList.AlarmTime = SysTimeManage::GetSysTime();
                stAlarmList.MotionSearchAlarm.s32Channel = u8Chn;
                stAlarmList.MotionSearchAlarm.s32Status = ALARM_START;
                stAlarmList.MotionSearchAlarm.u32ChannelBit |= (1 << u8Chn);
                stAlarmList.MotionSearchAlarm.ChnId = u8Chn;

                record_time_t stCurMdTime{};
                stCurMdTime.year = stAlarmList.AlarmTime.year - 2000;
                stCurMdTime.month = stAlarmList.AlarmTime.month;
                stCurMdTime.day = stAlarmList.AlarmTime.day;
                stCurMdTime.hour = stAlarmList.AlarmTime.hour;
                stCurMdTime.minute = stAlarmList.AlarmTime.minute;
                stCurMdTime.second = stAlarmList.AlarmTime.second;
                rs_memcpy_s(stAlarmList.MotionSearchAlarm.MDState, sizeof(stAlarmList.MotionSearchAlarm.MDState),
                            u32MdResult, sizeof(stAlarmList.MotionSearchAlarm.MDState));
                rs_memcpy_s(&stAlarmList.MotionSearchAlarm.MDtime, sizeof(record_time_t), &stCurMdTime, sizeof(record_time_t));

                static long long s64LastTime[MAX_CHN_NUM]{};
                long long s64CurTime = SysTimeManage::GetClockMonotonicMsec();

                if ((s64LastTime[u8Chn] + 2000) < s64CurTime)
                    MotionSearch::Instance()->WriteMDStateToMdRngBuf(&stAlarmList, RS_TRUE);
                else
                    MotionSearch::Instance()->WriteMDStateToMdRngBuf(&stAlarmList);

                s64LastTime[u8Chn] = s64CurTime;

                newEventManage::instance().WriteAlarmIntoList(stAlarmList);
            }

            u32LastSec[u8Chn] = u32CurSec;
        }
#endif
    }
    else if (eFuncType == SdkCp::ED_E)
    {
        AlarmManage::Instance()->UploadAlarm(ALARM_MULTITYPE, stResult.bResult, u8Chn);
    }
    else if (eFuncType == SdkCp::PIR_E)
    {
        if (CommonDevFuncs::Instance()->getPirValue() &&
            (false == LightSiren_Manager::Instance()->is_ignore_md_alarm(u8Chn)))
        {
            AlarmManage::Instance()->UploadAlarm(ALARM_MOTION_PIR, stResult.bResult, u8Chn);
        }
        else
        {
            AlarmManage::Instance()->UploadAlarm(ALARM_MOTION_PIR, false, u8Chn);
        }
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "[CH%d] Not match eFuncType = %d", u8Chn + 1, eFuncType);
    }
}
 void CIntelligent::ResultImgCb(unsigned char u8Chn, SdkCp::AiFuncType_E eFuncType, const SdkCp::AiResultImg_S &stResult)
{
    if (eFuncType == SdkCp::HEAT_MAP_E)
    {
        std::vector<char> vHmImgData(sizeof(rsHeatHeadInf) + sizeof(rsHeatMapInf) + stResult.u32ObjImgSize, 0);
        rsHeatHeadInf *pstHeatHead = (rsHeatHeadInf *)vHmImgData.data();
        pstHeatHead->structSize = sizeof(rsHeatHeadInf);
        pstHeatHead->mapNum = 1;

        rsHeatMapInf *pstHeatMap = (rsHeatMapInf *)(vHmImgData.data() + sizeof(rsHeatHeadInf));
        pstHeatMap->structSize = sizeof(rsHeatMapInf);
        pstHeatMap->mapSize.w = stResult.stObjImgSize.u16Width;
        pstHeatMap->mapSize.h = stResult.stObjImgSize.u16Height;
        pstHeatMap->mapLens = stResult.u32ObjImgSize;
        pstHeatMap->dataType = 3;
        pstHeatMap->objNum = stResult.stHeatMapInfo.u16ObjNum;

        if (stResult.ps8ObjImg && stResult.u32ObjImgSize)
        {
            rs_memcpy_s(vHmImgData.data() + sizeof(rsHeatHeadInf) + sizeof(rsHeatMapInf), stResult.u32ObjImgSize,
                        stResult.ps8ObjImg, stResult.u32ObjImgSize);
        }

        CIntAnalyse::Instance()->StreamMsgReport(u8Chn, SRT_HeatMap, vHmImgData.data(), vHmImgData.size());

        std::shared_ptr<newAlarmBase> AlarmInfo = std::make_shared<hmAlarmInfo>(HMALARM, std::make_shared<std::vector<char>>(vHmImgData));
        newEventManage::instance().addAlarm(SUBS_HM, HMALARM, AlarmInfo);
    }
    else
    {
        std::vector<char> vImageData(sizeof(rsPictureHeadInfo_t) + sizeof(rsPictureInfo_t) + stResult.u32ObjImgSize +
                                         stResult.u32BgImgSize + stResult.u32FeatureSize,
                                     0);

        rsPictureHeadInfo_t *pstPicHeadInfo = (rsPictureHeadInfo_t *)vImageData.data();
        pstPicHeadInfo->StructSize = sizeof(rsPictureHeadInfo_t);
        pstPicHeadInfo->version = 7;
        pstPicHeadInfo->pictureNum = 1;

        rsPictureInfo_t *pstPicInfo = (rsPictureInfo_t *)(vImageData.data() + sizeof(rsPictureHeadInfo_t));
        pstPicInfo->StructSize = sizeof(rsPictureInfo_t);
        pstPicInfo->Channel = u8Chn;
        pstPicInfo->detecState = stResult.u8DetState;
        pstPicInfo->picSize[0] = stResult.u32ObjImgSize;
        pstPicInfo->score = stResult.u8Similarity;
        pstPicInfo->Id = stResult.u32Id;
        pstPicInfo->featrueVersion = SdkCp::GetModelVersion(SdkCp::FR_E);
        pstPicInfo->startTime.year = stResult.stTime[0].tm_year - 100;
        pstPicInfo->startTime.month = stResult.stTime[0].tm_mon + 1;
        pstPicInfo->startTime.day = stResult.stTime[0].tm_mday;
        pstPicInfo->startTime.hour = stResult.stTime[0].tm_hour;
        pstPicInfo->startTime.minute = stResult.stTime[0].tm_min;
        pstPicInfo->startTime.second = stResult.stTime[0].tm_sec;
        pstPicInfo->endTime.year = stResult.stTime[1].tm_year - 100;
        pstPicInfo->endTime.month = stResult.stTime[1].tm_mon + 1;
        pstPicInfo->endTime.day = stResult.stTime[1].tm_mday;
        pstPicInfo->endTime.hour = stResult.stTime[1].tm_hour;
        pstPicInfo->endTime.minute = stResult.stTime[1].tm_min;
        pstPicInfo->endTime.second = stResult.stTime[1].tm_sec;
        pstPicInfo->backgroundBytes = stResult.u32BgImgSize;
        pstPicInfo->backgroundWidth = stResult.stBgImgSize.u16Width;
        pstPicInfo->backgroundHeight = stResult.stBgImgSize.u16Height;
        pstPicInfo->featureBytes = stResult.u32FeatureSize;

        if ((eFuncType == SdkCp::LCD_E) || (eFuncType == SdkCp::INTRUSION_E) ||
            (eFuncType == SdkCp::ENTER_REGION_E) || (eFuncType == SdkCp::EXIT_REGION_E))
        {
            if (eFuncType == SdkCp::LCD_E)
                pstPicInfo->function = 2;
            else if (eFuncType == SdkCp::INTRUSION_E)
                pstPicInfo->function = 4;
            else if (eFuncType == SdkCp::ENTER_REGION_E)
                pstPicInfo->function = 5;
            else if (eFuncType == SdkCp::EXIT_REGION_E)
                pstPicInfo->function = 6;
            else
                CDEBUG(DBG_COLOR_RED, "[CH%d] Not match eFuncType = %d", u8Chn + 1, eFuncType);

            if (stResult.u32ObjType == SdkCp::PERSON_E)
                pstPicInfo->type = 3;
            else if (stResult.u32ObjType == SdkCp::MOTOR_VEHICLE_E)
                pstPicInfo->type = 4;
            else if (stResult.u32ObjType == SdkCp::NON_MOTOR_VEHICLE_E)
                pstPicInfo->type = 5;
            else
                CDEBUG(DBG_COLOR_RED, "[CH%d] Not match u32ObjType = %d", u8Chn + 1, stResult.u32ObjType);
        }
        else if (eFuncType == SdkCp::PVD_E)
        {
            if (stResult.u32ObjType == SdkCp::PERSON_E)
                pstPicInfo->type = 1;
            else if (stResult.u32ObjType == SdkCp::MOTOR_VEHICLE_E)
                pstPicInfo->type = 2;
            else if (stResult.u32ObjType == SdkCp::NON_MOTOR_VEHICLE_E)
                pstPicInfo->type = 6;
            else
                CDEBUG(DBG_COLOR_RED, "[CH%d] Not match u32ObjType = %d", u8Chn + 1, stResult.u32ObjType);
        }
        else if (eFuncType == SdkCp::ED_E)
        {
            
            pstPicInfo->function = 7;
            pstPicInfo->type = 8;
        }
        else if (eFuncType == SdkCp::FD_E)
        {
            pstPicInfo->AttriInfo.FaceAttriInfo.age = stResult.stFaceInfo.u8Age;
            pstPicInfo->AttriInfo.FaceAttriInfo.beauty = stResult.stFaceInfo.u8Beauty;
            pstPicInfo->AttriInfo.FaceAttriInfo.express = stResult.stFaceInfo.u8Express;
            pstPicInfo->AttriInfo.FaceAttriInfo.gender = stResult.stFaceInfo.u8Gender;
            pstPicInfo->AttriInfo.FaceAttriInfo.glass = stResult.stFaceInfo.u8Glass;
            pstPicInfo->AttriInfo.FaceAttriInfo.mask = stResult.stFaceInfo.u8Mask;
            pstPicInfo->AttriInfo.FaceAttriInfo.race = stResult.stFaceInfo.u8Race;

            const IpcSysJsonPara::PDFDCCParam_t *pstFdParam = NULL;
            GetStructPtrM(pstFdParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);
            if (pstFdParam[u8Chn].pdfd.isEnableAttribute)
            {
                pstPicInfo->attrType = 1;
            }
        }
        else if (eFuncType == SdkCp::LPD_E)
        {
            pstPicInfo->type = 7;
        }

        unsigned int u32Offset = pstPicHeadInfo->StructSize + pstPicInfo->StructSize;
        if (stResult.ps8ObjImg && stResult.u32ObjImgSize)
        {
            rs_memcpy_s(vImageData.data() + u32Offset, stResult.u32ObjImgSize, stResult.ps8ObjImg, stResult.u32ObjImgSize);
            u32Offset += stResult.u32ObjImgSize;
        }
        if (stResult.ps8Feature && stResult.u32FeatureSize)
        {
            rs_memcpy_s(vImageData.data() + u32Offset, stResult.u32FeatureSize, stResult.ps8Feature, stResult.u32FeatureSize);
            u32Offset += stResult.u32FeatureSize;
        }
        if (stResult.ps8BgImg && stResult.u32BgImgSize)
        {
            rs_memcpy_s(vImageData.data() + u32Offset, stResult.u32BgImgSize, stResult.ps8BgImg, stResult.u32BgImgSize);
            u32Offset += stResult.u32BgImgSize;
        }

        CIntAnalyse::Instance()->StreamMsgReport(u8Chn, SRT_AISnapPicture, vImageData.data(), vImageData.size());

#ifdef _SUPPORT_RTSP_METADATA_STREAM_
        if (stResult.ps8ObjImg && stResult.u32ObjImgSize)
        {
            pub_common::cfgMeta::objectInfo stInfo{};
            stInfo.id = stResult.u32Id;
            stInfo.likelihood = (float)stResult.u8Similarity / 100;

            SharedCArray EncodeImg = AiTools::base64Encode(stResult.ps8ObjImg, stResult.u32ObjImgSize);
            stInfo.image = EncodeImg.data();

            time_t sec = time(NULL);
            const IpcSysJsonPara::DstParam_t *pstDstParam = NULL;
            GetStructPtrM(pstDstParam, IpcSysJsonPara::DstParam_t, IpcSysJsonPara::TYPE_SYSTEM_DST);
            if (pstDstParam->DstSwitch)
            {
                sec -= pstDstParam->OffSet ? 2 * 60 * 60 : 60 * 60;
            }
            gmtime_r(&sec, &stInfo.time);

            unsigned int u32ObjType = 0;

            if ((eFuncType == SdkCp::LCD_E) || (eFuncType == SdkCp::INTRUSION_E) ||
                (eFuncType == SdkCp::ENTER_REGION_E) || (eFuncType == SdkCp::EXIT_REGION_E) ||
                (eFuncType == SdkCp::PVD_E))
            {
                if (stResult.u32ObjType == SdkCp::PERSON_E)
                {
                    u32ObjType = (unsigned int)pub_common::cfgMeta::objectType::obj_humanBody;
                }
                else if (stResult.u32ObjType == SdkCp::MOTOR_VEHICLE_E)
                {
                    u32ObjType = (unsigned int)pub_common::cfgMeta::objectType::obj_vehicle;
                    stInfo.vehicleInfo.type.name = "Car";
                    stInfo.vehicleInfo.type.likelihood = stResult.u8Similarity;
                }
                else if (stResult.u32ObjType == SdkCp::NON_MOTOR_VEHICLE_E)
                {
                    u32ObjType = (unsigned int)pub_common::cfgMeta::objectType::obj_vehicle;
                    stInfo.vehicleInfo.type.name = "Bicycle";
                    stInfo.vehicleInfo.type.likelihood = stResult.u8Similarity;
                }
                else
                {
                    CDEBUG(DBG_COLOR_RED, "[CH%d] Not match u32ObjType = %d", u8Chn + 1, stResult.u32ObjType);
                }
            }
            else if (eFuncType == SdkCp::LPD_E)
            {
                stInfo.licensePlateInfo.plateNumber.name = stResult.ps8Feature;
                u32ObjType = (unsigned int)pub_common::cfgMeta::objectType::obj_licensePlate;
            }
            else if (eFuncType == SdkCp::FD_E)
            {
                stInfo.humanFaceInfo.age = stResult.stFaceInfo.u8Age;
                stInfo.humanFaceInfo.accessory.withOpticals = stResult.stFaceInfo.u8Glass ? 1 : 0;
                stInfo.humanFaceInfo.accessory.withMask = stResult.stFaceInfo.u8Mask ? 1 : 0;

                if (stResult.stFaceInfo.u8Express == 0)
                    stInfo.humanFaceInfo.expression = "Poker face";
                else if (stResult.stFaceInfo.u8Express == 1)
                    stInfo.humanFaceInfo.expression = "Smile";
                else if (stResult.stFaceInfo.u8Express == 2)
                    stInfo.humanFaceInfo.expression = "Guffaw";
                else
                    CDEBUG(DBG_COLOR_RED, "[CH%d] Not match u8Express = %d", u8Chn + 1, stResult.stFaceInfo.u8Express);

                if (stResult.stFaceInfo.u8Gender == 0)
                    stInfo.humanFaceInfo.gender = "Female";
                else if (stResult.stFaceInfo.u8Gender == 1)
                    stInfo.humanFaceInfo.gender = "Male";
                else
                    CDEBUG(DBG_COLOR_RED, "[CH%d] Not match u8Gender = %d", u8Chn + 1, stResult.stFaceInfo.u8Gender);

                if (stResult.stFaceInfo.u8Race == 0)
                    stInfo.humanFaceInfo.complexion = "Yellow race";
                else if (stResult.stFaceInfo.u8Race == 1)
                    stInfo.humanFaceInfo.complexion = "Caucasian";
                else if (stResult.stFaceInfo.u8Race == 2)
                    stInfo.humanFaceInfo.complexion = "Black race";
                else if (stResult.stFaceInfo.u8Race == 3)
                    stInfo.humanFaceInfo.complexion = "Arabia";
                else
                    CDEBUG(DBG_COLOR_RED, "[CH%d] Not match u8Race = %d", u8Chn + 1, stResult.stFaceInfo.u8Race);

                u32ObjType = (unsigned int)pub_common::cfgMeta::objectType::obj_humanFace;
            }

            
            const IpcSysJsonPara::RtspParam_t *pstRtspParam = NULL;
            GetStructPtrM(pstRtspParam, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);
            int s32Platform = (int)pub_common::cfgMeta::platformSupport::none;
            if (pstRtspParam->MetaDataPlatform == 1)
                s32Platform = (int)pub_common::cfgMeta::platformSupport::general;
            else if (pstRtspParam->MetaDataPlatform == 2)
                s32Platform = (int)pub_common::cfgMeta::platformSupport::milestone;

            pub_common::cfgMeta::alarm_write(u8Chn, u32ObjType, stInfo, s32Platform);
        }
#endif
    }
}


void CIntelligent::Init()
{
    CIntAnalyse::Instance()->Init();
    DEBUG("ok");
}
 bool CIntelligent::IsAiIntType(const INT_CONTROL_TYPE_E eIntType)
{
    if ((eIntType == E_INT_CONTROL_PID) || (eIntType == E_INT_CONTROL_LCD) ||
        (eIntType == E_INT_CONTROL_SOD) || (eIntType == E_INT_CONTROL_CC) ||
        (eIntType == E_INT_CONTROL_DLPD) || (eIntType == E_INT_CONTROL_DLFD) ||
        (eIntType == E_INT_CONTROL_HEATMAP) || (eIntType == E_INT_CONTROL_CD) ||
        (eIntType == E_INT_CONTROL_QD) || (eIntType == E_INT_CONTROL_LPD) ||
        (eIntType == E_INT_CONTROL_INTRUSION) || (eIntType == E_INT_CONTROL_REGIONENTRANCE) ||
        (eIntType == E_INT_CONTROL_REGIONEXITING) || (eIntType == E_INT_CONTROL_FR) ||
        (eIntType == E_INT_CONTROL_MULTITYPE))
    {
        return true;
    }

    return false;
}
 bool CIntelligent::IsChnSupportIntType(const int s32Chn, const INT_CONTROL_TYPE_E eIntType)
{
    if (eIntType == E_INT_CONTROL_MAX)
        return m_mapSupportFuncType[s32Chn].empty() ? false : true;
    else
        return (m_mapSupportFuncType[s32Chn].end() == m_mapSupportFuncType[s32Chn].find(eIntType)) ? false : true;
}
 unsigned char CIntelligent::HasChnSupportIntType(const INT_CONTROL_TYPE_E eIntType)
{
    unsigned char u8ChnBit = 0;

    for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
    {
        if (IsChnSupportIntType(s32Chn, eIntType))
            SET_BIT(&u8ChnBit, s32Chn);
    }

    return u8ChnBit;
}
 bool CIntelligent::IsChnSupportAiInt(const int s32Chn)
{
    for (int s32Type = 0; s32Type < E_INT_CONTROL_MAX; s32Type++)
    {
        if (IsAiIntType((INT_CONTROL_TYPE_E)s32Type) && IsChnSupportIntType(s32Chn, (INT_CONTROL_TYPE_E)s32Type))
            return true;
    }

    return false;
}



unsigned char CIntelligent::HasChnSupportAiInt()
{
    unsigned char u8ChnBit = 0;

    for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
    {
        if (IsChnSupportAiInt(s32Chn))
            SET_BIT(&u8ChnBit, s32Chn);
    }

    return u8ChnBit;
}
 void CIntelligent::CloseMutualAi(INT_CONTROL_TYPE_E eIntType, int s32Chn, int s32UserId, const std::string &sRemoteIp)
{
    if (s32Chn > GetMaxChnNum())
        return;

    std::map<int, int> mapMutualType = CIntelligent::Instance()->CheckMutualType(s32Chn, eIntType);

    for (const auto &pair : mapMutualType)
    {
        unsigned char u8MutualChn = pair.first;

        for (int i = 0; i < E_INT_CONTROL_MAX; i++)
        {
            if (CHK_BIT_UNINT(&pair.second, i))
            {
                bool bClose = false;

                if (i == E_INT_CONTROL_SMD)
                {
                    IpcSysJsonPara::MotionParam_t stMotionParam[MAX_CHN_NUM]{}, stMotionParamBp[MAX_CHN_NUM]{};
                    pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParam);
                    rs_memcpy_s(stMotionParamBp, sizeof(stMotionParam), stMotionParam, sizeof(stMotionParam));

                    if (stMotionParam[u8MutualChn].MotionSwitch && stMotionParam[u8MutualChn].TargetType)
                    {
                        bClose = true;
                        stMotionParam[u8MutualChn].MotionSwitch = 0;
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParam, false);
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParamBp, stMotionParam);
                    }
                }
                else if (i == E_INT_CONTROL_PID)
                {
                    IpcSysJsonPara::PerimeterParam_t stPIDParam[MAX_CHN_NUM]{}, stPIDParamBp[MAX_CHN_NUM]{};
                    pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPIDParam);
                    rs_memcpy_s(stPIDParamBp, sizeof(stPIDParam), stPIDParam, sizeof(stPIDParam));

                    if (stPIDParam[u8MutualChn].ChnSwitch)
                    {
                        bClose = true;
                        stPIDParam[u8MutualChn].ChnSwitch = 0;
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPIDParam, false);
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPIDParamBp, stPIDParam);
                    }
                }
                else if (i == E_INT_CONTROL_LCD)
                {
                    IpcSysJsonPara::PerimeterLineParam_t stLCDParam[MAX_CHN_NUM]{}, stLCDParamBp[MAX_CHN_NUM]{};
                    pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stLCDParam);
                    rs_memcpy_s(stLCDParamBp, sizeof(stLCDParamBp), stLCDParam, sizeof(stLCDParam));

                    if (stLCDParam[u8MutualChn].ChnSwitch)
                    {
                        bClose = true;
                        stLCDParam[u8MutualChn].ChnSwitch = 0;
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stLCDParam, false);
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_LINE, &stLCDParamBp, &stLCDParam);
                    }
                }
                else if (i == E_INT_CONTROL_SOD)
                {
                    IpcSysJsonPara::OscParam_t stOSCParam[MAX_CHN_NUM]{}, stOSCParamBp[MAX_CHN_NUM]{};
                    pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_OSC, stOSCParam);
                    rs_memcpy_s(stOSCParamBp, sizeof(stOSCParam), stOSCParam, sizeof(stOSCParam));

                    if (stOSCParam[u8MutualChn].ChnSwitch)
                    {
                        bClose = true;
                        stOSCParam[u8MutualChn].ChnSwitch = RS_FALSE;
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OSC, stOSCParam, false);
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_OSC, &stOSCParamBp, &stOSCParam);
                    }
                }
                else if (i == E_INT_CONTROL_DLPD)
                {
                    IpcSysJsonPara::PDFDCCParam_t stPDParam[MAX_CHN_NUM]{}, stPDParamBp[MAX_CHN_NUM]{};
                    pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_PD, stPDParam);
                    rs_memcpy_s(stPDParamBp, sizeof(stPDParam), stPDParam, sizeof(stPDParam));

                    if (stPDParam[u8MutualChn].ChnSwitch)
                    {
                        bClose = true;
                        stPDParam[u8MutualChn].ChnSwitch = 0;
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PD, stPDParam, false);
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PD, stPDParamBp, stPDParam);
                    }
                }
                else if (i == E_INT_CONTROL_MULTITYPE)
                {
                    IpcSysJsonPara::MultiTypeRecParam_t stMtrParam[MAX_CHN_NUM]{}, stMtrParamBp[MAX_CHN_NUM]{};
                    pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_MULTITYPE, stMtrParam);
                    rs_memcpy_s(stMtrParamBp, sizeof(stMtrParam), stMtrParam, sizeof(stMtrParam));

                    if (stMtrParam[u8MutualChn].ChnSwitch)
                    {
                        bClose = true;
                        stMtrParam[u8MutualChn].ChnSwitch = 0;
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MULTITYPE, stMtrParam, false);
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MULTITYPE, stMtrParamBp, stMtrParam);
                    }
                }
                else if (i == E_INT_CONTROL_DLFD)
                {
                    IpcSysJsonPara::PDFDCCParam_t stFDParam[MAX_CHN_NUM]{}, stFDParamBp[MAX_CHN_NUM]{};
                    pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_FD, stFDParam);
                    rs_memcpy_s(stFDParamBp, sizeof(stFDParam), stFDParam, sizeof(stFDParam));

                    if (stFDParam[u8MutualChn].ChnSwitch)
                    {
                        bClose = true;
                        stFDParam[u8MutualChn].ChnSwitch = 0;
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFDParam, false);
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_FD, stFDParamBp, stFDParam);
                    }
                }
                else if (i == E_INT_CONTROL_CD)
                {
                    IpcSysJsonPara::CDQDParam_t stCDParam[MAX_CHN_NUM]{}, stCDParamBp[MAX_CHN_NUM]{};
                    pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_CROWDAREA, stCDParam);
                    rs_memcpy_s(stCDParamBp, sizeof(stCDParam), stCDParam, sizeof(stCDParam));

                    if (stCDParam[u8MutualChn].ChnSwitch)
                    {
                        bClose = true;
                        stCDParam[u8MutualChn].ChnSwitch = 0;
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDAREA, stCDParam, false);
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CROWDAREA, stCDParamBp, stCDParam);
                    }
                }
                else if (i == E_INT_CONTROL_QD)
                {
                    IpcSysJsonPara::CDQDParam_t stQDParam[MAX_CHN_NUM]{}, stQDParamBp[MAX_CHN_NUM]{};
                    pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_CROWDQUE, stQDParam);
                    rs_memcpy_s(stQDParamBp, sizeof(stQDParam), stQDParam, sizeof(stQDParam));

                    if (stQDParam[u8MutualChn].ChnSwitch)
                    {
                        bClose = true;
                        stQDParam[u8MutualChn].ChnSwitch = 0;
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDQUE, stQDParam, false);
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CROWDQUE, stQDParamBp, stQDParam);
                    }
                }
                else if (i == E_INT_CONTROL_LPD)
                {
                    IpcSysJsonPara::LPDParam_t stLPDParam[MAX_CHN_NUM]{}, stLPDParamBp[MAX_CHN_NUM]{};
                    pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParam);
                    rs_memcpy_s(stLPDParamBp, sizeof(stLPDParam), stLPDParam, sizeof(stLPDParam));

                    if (stLPDParam[u8MutualChn].ChnSwitch)
                    {
                        bClose = true;
                        stLPDParam[u8MutualChn].ChnSwitch = 0;
                        stLPDParam[u8MutualChn].LPDEnhance = 0;
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParam, false);
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParamBp, stLPDParam);
                    }
                }
                else if (i == E_INT_CONTROL_OD)
                {
                    IpcSysJsonPara::ODParam_t stODParam[MAX_CHN_NUM]{}, stODParamBp[MAX_CHN_NUM]{};
                    pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_OD, stODParam);
                    rs_memcpy_s(stODParamBp, sizeof(stODParam), stODParam, sizeof(stODParam));

                    if (stODParam[u8MutualChn].ODSwitch)
                    {
                        bClose = true;
                        stODParam[u8MutualChn].ODSwitch = 0;
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OD, stODParam, false);
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_OD, stODParamBp, stODParam);
                    }
                }
                else if (i == E_INT_CONTROL_CC)
                {
                    IpcSysJsonPara::PDFDCCParam_t stCCParam[MAX_CHN_NUM]{}, stCCParamBp[MAX_CHN_NUM]{};
                    pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_CC, stCCParam);
                    rs_memcpy_s(stCCParamBp, sizeof(stCCParam), stCCParam, sizeof(stCCParam));

                    if (stCCParam[u8MutualChn].ChnSwitch)
                    {
                        bClose = true;
                        stCCParam[u8MutualChn].ChnSwitch = 0;
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, stCCParam, false);
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CC, &stCCParamBp, &stCCParam);
                    }
                }
                else if (i == E_INT_CONTROL_HEATMAP)
                {
                    IpcSysJsonPara::HeatMapParam_t stHMParam[MAX_CHN_NUM]{}, stHMParamOld[MAX_CHN_NUM]{};
                    pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_HEATMAP, stHMParam);
                    rs_memcpy_s(stHMParamOld, sizeof(stHMParamOld), stHMParam, sizeof(stHMParam));

                    if (stHMParam[u8MutualChn].ChnSwitch)
                    {
                        bClose = true;
                        stHMParam[u8MutualChn].ChnSwitch = 0;
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_HEATMAP, stHMParam, false);
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_HEATMAP, stHMParamOld, stHMParam);
                    }
                }
                else if (i == E_INT_CONTROL_INTRUSION)
                {
                    IpcSysJsonPara::IntrusionParam_t stIntrusionParam[MAX_CHN_NUM]{}, stIntrusionParamBp[MAX_CHN_NUM]{};
                    pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_INTRUSION, stIntrusionParam);
                    rs_memcpy_s(stIntrusionParamBp, sizeof(stIntrusionParam), stIntrusionParam, sizeof(stIntrusionParam));

                    if (stIntrusionParam[u8MutualChn].ChnSwitch)
                    {
                        bClose = true;
                        stIntrusionParam[u8MutualChn].ChnSwitch = 0;
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_INTRUSION, stIntrusionParam, false);
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_INTRUSION, stIntrusionParamBp, stIntrusionParam);
                    }
                }
                else if (i == E_INT_CONTROL_REGIONENTRANCE)
                {
                    IpcSysJsonPara::RegionEnterExitParam_t stRegionEntParam[MAX_CHN_NUM]{}, stRegionEntParamBp[MAX_CHN_NUM]{};
                    pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE, stRegionEntParam);
                    rs_memcpy_s(stRegionEntParamBp, sizeof(stRegionEntParam), stRegionEntParam, sizeof(stRegionEntParam));

                    if (stRegionEntParam[u8MutualChn].ChnSwitch)
                    {
                        bClose = true;
                        stRegionEntParam[u8MutualChn].ChnSwitch = 0;
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE, stRegionEntParam, false);
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE, stRegionEntParamBp, stRegionEntParam);
                    }
                }
                else if (i == E_INT_CONTROL_REGIONEXITING)
                {
                    IpcSysJsonPara::RegionEnterExitParam_t stRegionExtParam[MAX_CHN_NUM]{}, stRegionExtParamBp[MAX_CHN_NUM]{};
                    pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_REGIONEXITING, stRegionExtParam);
                    rs_memcpy_s(stRegionExtParamBp, sizeof(stRegionExtParam), stRegionExtParam, sizeof(stRegionExtParam));

                    if (stRegionExtParam[u8MutualChn].ChnSwitch)
                    {
                        bClose = true;
                        stRegionExtParam[u8MutualChn].ChnSwitch = 0;
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_REGIONEXITING, stRegionExtParam, false);
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_REGIONEXITING, stRegionExtParamBp, stRegionExtParam);
                    }
                }

                if (bClose)
                {
                    CDEBUG(DBG_COLOR_YELLOW, "[CH%d] %d close CH%d mutual ai function %d",
                           s32Chn + 1, eIntType, u8MutualChn + 1, i);

                    if ((false == sRemoteIp.empty()) && (s32UserId > -1))
                        httpoptlog::WebEventOptLog optlog(NET_CLT_INTELLIGENT, s32UserId, sRemoteIp, intType2String(i));
                }
            }
        }
    }
}
 bool CIntelligent::NeedHandleIntFps(const int s32Chn)
{
#if defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC30KD_64M_) || defined(__PLATFORM_NT9852X__)
#if defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC30KD_64M_)
    if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_IMX307_2M) ||
        (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC2330) ||
        (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC200AI))
#elif defined(__PLATFORM_NT9852X__)
    if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC200AI) ||
        (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC4210) ||
        (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_IMX415) ||
        (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC850SL) ||
        (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_OS08C10))
#endif
    {
        return true;
    }
#endif

    return false;
}



void CIntelligent::HandleIntFps(const int s32Chn)
{
    if (false == NeedHandleIntFps(s32Chn))
        return;

    bool bForce25Fps = false;
    unsigned int u32ChnParamBit = 0;
    SET_BIT_UNINT(&u32ChnParamBit, s32Chn);

#if defined(__PLATFORM_NT9852X__)
    if (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_IMX415 ||
        ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC850SL)
    {
        bForce25Fps = true;
    }
#endif

    const IpcSysJsonPara::CameraParam_t *pstCamera = NULL;
    GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

    IpcSysJsonPara::MainStreamParam_t stMainStreamParam[MAX_CHN_NUM], stMainStreamParamBp[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamParam);
    rs_memcpy_s(stMainStreamParamBp, sizeof(stMainStreamParamBp), stMainStreamParam, sizeof(stMainStreamParam));

    if (((pstCamera[s32Chn].FlickerCtrl == 1) &&
         (stMainStreamParam[s32Chn].Fps > 30 ||
          (stMainStreamParam[s32Chn].Fps > 25 && bForce25Fps))) ||
        (pstCamera[s32Chn].FlickerCtrl == 0 && stMainStreamParam[s32Chn].Fps > 25))
    {
        stMainStreamParam[s32Chn].Fps = (pstCamera[s32Chn].FlickerCtrl && !bForce25Fps) ? 30 : 25;
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamParam, u32ChnParamBit, false);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamParamBp, stMainStreamParam, u32ChnParamBit);
    }

    IpcSysJsonPara::SubStreamParam_t stSubStreamParam[MAX_CHN_NUM], stSubStreamParamBp[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStreamParam);
    rs_memcpy_s(stSubStreamParamBp, sizeof(stSubStreamParamBp), stSubStreamParam, sizeof(stSubStreamParam));

    if ((pstCamera[s32Chn].FlickerCtrl == 1 && (stSubStreamParam[s32Chn].Fps > 30 || (stSubStreamParam[s32Chn].Fps > 25 && bForce25Fps))) || (pstCamera[s32Chn].FlickerCtrl == 0 && stSubStreamParam[s32Chn].Fps > 25))
    {
        stSubStreamParam[s32Chn].Fps = (pstCamera[s32Chn].FlickerCtrl && !bForce25Fps) ? 30 : 25;
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStreamParam, u32ChnParamBit, false);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, stSubStreamParamBp, stSubStreamParam, u32ChnParamBit);
    }

    if (MediaManage::IsChnSupportMobileStream(s32Chn))
    {
        IpcSysJsonPara::MobileStreamParam_t stMobileStreamParam[MAX_CHN_NUM], stMobileStreamParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, stMobileStreamParam);
        rs_memcpy_s(stMobileStreamParamBp, sizeof(stMobileStreamParamBp), stMobileStreamParam, sizeof(stMobileStreamParam));

        if ((pstCamera[s32Chn].FlickerCtrl == 1 && (stMobileStreamParam[s32Chn].Fps > 30 || (stMobileStreamParam[s32Chn].Fps > 25 && bForce25Fps))) || (pstCamera[s32Chn].FlickerCtrl == 0 && stMobileStreamParam[s32Chn].Fps > 25))
        {
            stMobileStreamParam[s32Chn].Fps = (pstCamera[s32Chn].FlickerCtrl && !bForce25Fps) ? 30 : 25;
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, stMobileStreamParam, u32ChnParamBit, false);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, stMobileStreamParamBp, stMobileStreamParam, u32ChnParamBit);
        }
    }
}



void CIntelligent::HandleAlarmOsdSwitch(const int s32Chn)
{
    
#ifdef _SUPPORT_PIC_PRIVACY_
    if (pIpcJParmManage().getFuncSwitch()->SupportInprivateMode)
    {
        const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
        GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);

        if (pstOsdParam[s32Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch)
            return;
    }
#endif

    IpcSysJsonPara::OSDParam_t stOsdParam[MAX_CHN_NUM][MAX_OSD_NUM]{}, stOsdParamBp[MAX_CHN_NUM][MAX_OSD_NUM]{};
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, stOsdParam);
    rs_memcpy_s(stOsdParamBp, sizeof(stOsdParamBp), stOsdParam, sizeof(stOsdParam));

    stOsdParam[s32Chn][OSD_CHN_ALARM].OSDSwitch = 0;

    
    if ((stOsdParam[s32Chn][OSD_CHN_ALARM].OSDSwitch == 0) && IsChnSupportIntType(s32Chn, E_INT_CONTROL_CC))
    {
        const IpcSysJsonPara::PDFDCCParam_t *pstCcParam = NULL;
        GetStructPtrM(pstCcParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_CC);

        if (pstCcParam[s32Chn].ChnSwitch && pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_CC, s32Chn))
            stOsdParam[s32Chn][OSD_CHN_ALARM].OSDSwitch = 1;
    }
    if ((stOsdParam[s32Chn][OSD_CHN_ALARM].OSDSwitch == 0) && IsChnSupportIntType(s32Chn, E_INT_CONTROL_CD))
    {
        const IpcSysJsonPara::CDQDParam_t *pstCdParam = NULL;
        GetStructPtrM(pstCdParam, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDAREA);

        if (pstCdParam[s32Chn].ChnSwitch && pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_CD, s32Chn))
            stOsdParam[s32Chn][OSD_CHN_ALARM].OSDSwitch = 1;
    }
    if ((stOsdParam[s32Chn][OSD_CHN_ALARM].OSDSwitch == 0) && IsChnSupportIntType(s32Chn, E_INT_CONTROL_QD))
    {
        const IpcSysJsonPara::CDQDParam_t *pstQdParam = NULL;
        GetStructPtrM(pstQdParam, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDQUE);

        if (pstQdParam[s32Chn].ChnSwitch && pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_QD, s32Chn))
            stOsdParam[s32Chn][OSD_CHN_ALARM].OSDSwitch = 1;
    }

    if (memcmp(stOsdParam, stOsdParamBp, sizeof(stOsdParam)))
    {
        unsigned int u32ChnParamBit = 0;
        SET_BIT_UNINT(&u32ChnParamBit, s32Chn);

        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, stOsdParam, u32ChnParamBit, true);

        
        SdkCpManage::Instance()->SetParam(IpcSysJsonPara::TYPE_LIVE_OSD, u32ChnParamBit, stOsdParam,
                                          stOsdParam[s32Chn][OSD_CHN_ALARM].OSDSwitch ? true : false);
    }

    DEBUG("[CH%d] Switch = %d", s32Chn + 1, stOsdParam[s32Chn][OSD_CHN_ALARM].OSDSwitch);
}
 void CIntelligent::ControlIntForImageChange(int s32Chn, INT_CONTROL_TYPE_E eIntType, bool bStatus)
{
    if (false == IsChnSupportIntType(s32Chn, eIntType))
        return;

    DEBUG("[CH%d] eIntType = %d, bStatus = %d", s32Chn + 1, eIntType, bStatus);

    unsigned char u8ChnBit = 0;
    SET_BIT(&u8ChnBit, s32Chn);

    if (eIntType == E_INT_CONTROL_OD)
    {
        IpcSysJsonPara::ODParam_t stODParam[MAX_CHN_NUM]{};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OD, stODParam);
        if (stODParam[s32Chn].ODSwitch)
        {
            stODParam[s32Chn].ODSwitch = bStatus;

            SdkCpManage::Instance()->SetParam(IpcSysJsonPara::TYPE_ALARM_OD, u8ChnBit, stODParam, true);

            
            if (bStatus == false)
                AlarmManage::Instance()->UploadAlarm(ALARM_OD, false, s32Chn);
        }
    }
    else if (eIntType == E_INT_CONTROL_MD)
    {
        IpcSysJsonPara::MotionParam_t stMotionParam[MAX_CHN_NUM]{};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParam);
        if ((stMotionParam[s32Chn].SMDswitch == 0) && stMotionParam[s32Chn].MotionSwitch)
        {
            stMotionParam[s32Chn].MotionSwitch = bStatus;

            SdkCpManage::Instance()->SetParam(IpcSysJsonPara::TYPE_ALARM_MOTION, u8ChnBit, stMotionParam, true);

            
            if (bStatus == false)
                AlarmManage::Instance()->UploadAlarm(ALARM_MOTION, false, s32Chn);
        }
    }
    else if (eIntType == E_INT_CONTROL_SOD)
    {
        IpcSysJsonPara::OscParam_t stSODParam[MAX_CHN_NUM]{};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OSC, stSODParam);
        if (stSODParam[s32Chn].ChnSwitch)
        {
            stSODParam[s32Chn].ChnSwitch = bStatus;

            SdkCpManage::Instance()->SetParam(IpcSysJsonPara::TYPE_ALARM_OSC, u8ChnBit, stSODParam, true);

            
            if (bStatus == false)
                AlarmManage::Instance()->UploadAlarm(ALARM_OSC, false, s32Chn);
        }
    }
}
 std::map<int, int> CIntelligent::GetMutualValue(const int s32Chn, const INT_CONTROL_TYPE_E eIntType)
{
    int s32MutualValue = 0;
    std::map<int, int> mapMutualValue;

    
    switch (eIntType)
    {
    case E_INT_CONTROL_PID:
    {
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLFD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CC);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SOD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_QD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SMD);
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LCD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_HEATMAP);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_MULTITYPE);
#elif defined(_SDK_SC30KQ_128M_)
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LCD);
#endif
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_INTRUSION);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONENTRANCE);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONEXITING);
    }
    break;
    case E_INT_CONTROL_INTRUSION:
    case E_INT_CONTROL_REGIONENTRANCE:
    case E_INT_CONTROL_REGIONEXITING:
    {
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLFD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CC);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SOD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_QD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SMD);
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_HEATMAP);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_MULTITYPE);
#endif
    }
    break;
    case E_INT_CONTROL_LCD:
    {
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLFD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CC);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SOD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_QD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SMD);
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_PID);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_HEATMAP);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_MULTITYPE);
#elif defined(_SDK_SC30KQ_128M_)
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_PID);
#endif
    }
    break;
    case E_INT_CONTROL_SOD:
    {
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLFD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CC);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LCD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_PID);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_INTRUSION);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONENTRANCE);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONEXITING);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_QD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SMD);
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_HEATMAP);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_MULTITYPE);
#endif
    }
    break;
    case E_INT_CONTROL_DLPD:
    {
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_PID);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_INTRUSION);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONENTRANCE);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONEXITING);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LCD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SOD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLFD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CC);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_QD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SMD);
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_HEATMAP);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_MULTITYPE);
#endif
    }
    break;
    case E_INT_CONTROL_MULTITYPE:
    {
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_PID);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_INTRUSION);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONENTRANCE);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONEXITING);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LCD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SOD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLFD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CC);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_QD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SMD);
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_HEATMAP);
#endif
    }
    break;
    case E_INT_CONTROL_DLFD:
    {
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_PID);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_INTRUSION);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONENTRANCE);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONEXITING);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LCD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SOD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CC);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_QD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SMD);
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_HEATMAP);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_MULTITYPE);
#endif
    }
    break;
    case E_INT_CONTROL_CC:
    {
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_PID);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_INTRUSION);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONENTRANCE);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONEXITING);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LCD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SOD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLFD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_QD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SMD);
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_HEATMAP);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_MULTITYPE);
#endif
    }
    break;
    case E_INT_CONTROL_HEATMAP:
    {
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLFD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_MULTITYPE);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CC);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LCD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SOD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_PID);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_INTRUSION);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONENTRANCE);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONEXITING);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_QD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SMD);
#endif
    }
    break;
    case E_INT_CONTROL_CD:
    {
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_PID);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_INTRUSION);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONENTRANCE);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONEXITING);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LCD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SOD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLFD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CC);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_QD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SMD);
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_HEATMAP);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_MULTITYPE);
#endif
    }
    break;
    case E_INT_CONTROL_QD:
    {
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_PID);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_INTRUSION);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONENTRANCE);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONEXITING);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LCD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SOD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLFD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CC);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SMD);
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_HEATMAP);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_MULTITYPE);
#endif
    }
    break;
    case E_INT_CONTROL_LPD:
    {
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_PID);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_INTRUSION);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONENTRANCE);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONEXITING);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LCD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SOD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLFD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CC);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_QD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SMD);
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_HEATMAP);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_MULTITYPE);
#endif
    }
    break;
    case E_INT_CONTROL_MD:
        break;
    case E_INT_CONTROL_SMD:
    {
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_PID);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_INTRUSION);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONENTRANCE);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONEXITING);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LCD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SOD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLFD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CC);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_QD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LPD);
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_HEATMAP);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_MULTITYPE);
#endif
    }
    break;
#ifdef _SDK_SC338Q_64M_ 
    case E_INT_CONTROL_MAX:
    {
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_PID);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_INTRUSION);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONENTRANCE);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONEXITING);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LCD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SOD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLFD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CC);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_QD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LPD);
        SET_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SMD);
    }
#endif
    break;
    default:
        break;
    }

    mapMutualValue.insert(std::pair<int, int>(s32Chn, s32MutualValue));

    
#ifdef _SUPPORT_THERMAL_
    for (int ch = 0; ch < GetMaxChnNum(); ch++)
    {
        if ((s32Chn == ch) || (ch == 1 && eIntType == E_INT_CONTROL_MD))
            continue;

        s32MutualValue = 0;

        for (int s32Type = 0; s32Type < E_INT_CONTROL_MAX; s32Type++)
        {
            if (IsAiIntType(s32Type))
                SET_BIT_UNINT(&s32MutualValue, s32Type);
        }

        mapMutualValue.insert(std::pair<int, int>(ch, s32MutualValue));
    }
#endif

    
    for (auto iter = mapMutualValue.begin(); iter != mapMutualValue.end(); iter++)
    {
        for (int s32Type = 0; s32Type < E_INT_CONTROL_MAX; s32Type++)
        {
            if (false == IsChnSupportIntType(iter->first, (INT_CONTROL_TYPE_E)s32Type))
                CLR_BIT_UNINT(&(iter->second), s32Type);
        }
    }

    return mapMutualValue;
}
 int CIntelligent::CheckIntSwitchValue(const int s32Chn)
{
    int s32SwitchValue = 0;

    if (IsChnSupportIntType(s32Chn, E_INT_CONTROL_OD))
    {
        const IpcSysJsonPara::ODParam_t *pstOdParam = NULL;
        GetStructPtrM(pstOdParam, IpcSysJsonPara::ODParam_t, IpcSysJsonPara::TYPE_ALARM_OD);
        if (pstOdParam && pstOdParam[s32Chn].ODSwitch)
        {
            SET_BIT_UNINT(&s32SwitchValue, E_INT_CONTROL_OD);
        }
    }

    if (IsChnSupportIntType(s32Chn, E_INT_CONTROL_MD) || IsChnSupportIntType(s32Chn, E_INT_CONTROL_SMD))
    {
        const IpcSysJsonPara::MotionParam_t *pstMotionParam = NULL;
        GetStructPtrM(pstMotionParam, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);
        if (pstMotionParam && pstMotionParam[s32Chn].MotionSwitch)
        {
            if (pstMotionParam[s32Chn].SMDswitch)
                SET_BIT_UNINT(&s32SwitchValue, E_INT_CONTROL_SMD);
            else
                SET_BIT_UNINT(&s32SwitchValue, E_INT_CONTROL_MD);
        }
    }

    if (IsChnSupportIntType(s32Chn, E_INT_CONTROL_PID))
    {
        const IpcSysJsonPara::PerimeterParam_t *pstPidParam = NULL;
        GetStructPtrM(pstPidParam, IpcSysJsonPara::PerimeterParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER);
        if (pstPidParam && pstPidParam[s32Chn].ChnSwitch)
        {
            SET_BIT_UNINT(&s32SwitchValue, E_INT_CONTROL_PID);
        }
    }

    if (IsChnSupportIntType(s32Chn, E_INT_CONTROL_INTRUSION))
    {
        const IpcSysJsonPara::IntrusionParam_t *pstIntrusion = NULL;
        GetStructPtrM(pstIntrusion, IpcSysJsonPara::IntrusionParam_t, IpcSysJsonPara::TYPE_ALARM_INTRUSION);
        if (pstIntrusion && pstIntrusion[s32Chn].ChnSwitch)
        {
            SET_BIT_UNINT(&s32SwitchValue, E_INT_CONTROL_INTRUSION);
        }
    }

    if (IsChnSupportIntType(s32Chn, E_INT_CONTROL_REGIONENTRANCE))
    {
        const IpcSysJsonPara::RegionEnterExitParam_t *pstEntrance = NULL;
        GetStructPtrM(pstEntrance, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE);
        if (pstEntrance && pstEntrance[s32Chn].ChnSwitch)
        {
            SET_BIT_UNINT(&s32SwitchValue, E_INT_CONTROL_REGIONENTRANCE);
        }
    }

    if (IsChnSupportIntType(s32Chn, E_INT_CONTROL_REGIONEXITING))
    {
        const IpcSysJsonPara::RegionEnterExitParam_t *pstExiting = NULL;
        GetStructPtrM(pstExiting, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONEXITING);
        if (pstExiting && pstExiting[s32Chn].ChnSwitch)
        {
            SET_BIT_UNINT(&s32SwitchValue, E_INT_CONTROL_REGIONEXITING);
        }
    }

    if (IsChnSupportIntType(s32Chn, E_INT_CONTROL_LCD))
    {
        const IpcSysJsonPara::PerimeterLineParam_t *pstLcdParam = NULL;
        GetStructPtrM(pstLcdParam, IpcSysJsonPara::PerimeterLineParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_LINE);
        if (pstLcdParam && pstLcdParam[s32Chn].ChnSwitch)
        {
            SET_BIT_UNINT(&s32SwitchValue, E_INT_CONTROL_LCD);
        }
    }

    if (IsChnSupportIntType(s32Chn, E_INT_CONTROL_SOD))
    {
        const IpcSysJsonPara::OscParam_t *pstSodParam = NULL;
        GetStructPtrM(pstSodParam, IpcSysJsonPara::OscParam_t, IpcSysJsonPara::TYPE_ALARM_OSC);
        if (pstSodParam && pstSodParam[s32Chn].ChnSwitch)
        {
            SET_BIT_UNINT(&s32SwitchValue, E_INT_CONTROL_SOD);
        }
    }

    if (IsChnSupportIntType(s32Chn, E_INT_CONTROL_DLFD))
    {
        const IpcSysJsonPara::PDFDCCParam_t *pstFdParam = NULL;
        GetStructPtrM(pstFdParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);
        if (pstFdParam && pstFdParam[s32Chn].ChnSwitch)
        {
            SET_BIT_UNINT(&s32SwitchValue, E_INT_CONTROL_DLFD);
        }
    }

    if (IsChnSupportIntType(s32Chn, E_INT_CONTROL_DLPD))
    {
        const IpcSysJsonPara::PDFDCCParam_t *pstPdParam = NULL;
        GetStructPtrM(pstPdParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD);
        if (pstPdParam && pstPdParam[s32Chn].ChnSwitch)
        {
            SET_BIT_UNINT(&s32SwitchValue, E_INT_CONTROL_DLPD);
        }
    }

    if (IsChnSupportIntType(s32Chn, E_INT_CONTROL_MULTITYPE))
    {
        const IpcSysJsonPara::MultiTypeRecParam_t *pstMtrParam = NULL;
        GetStructPtrM(pstMtrParam, IpcSysJsonPara::MultiTypeRecParam_t, IpcSysJsonPara::TYPE_ALARM_MULTITYPE);
        if (pstMtrParam && pstMtrParam[s32Chn].ChnSwitch)
        {
            SET_BIT_UNINT(&s32SwitchValue, E_INT_CONTROL_MULTITYPE);
        }
    }

    if (IsChnSupportIntType(s32Chn, E_INT_CONTROL_CC))
    {
        const IpcSysJsonPara::PDFDCCParam_t *pstCcParam = NULL;
        GetStructPtrM(pstCcParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_CC);
        if (pstCcParam && pstCcParam[s32Chn].ChnSwitch)
        {
            SET_BIT_UNINT(&s32SwitchValue, E_INT_CONTROL_CC);
        }
    }

    if (IsChnSupportIntType(s32Chn, E_INT_CONTROL_HEATMAP))
    {
        const IpcSysJsonPara::HeatMapParam_t *pstHmParam = NULL;
        GetStructPtrM(pstHmParam, IpcSysJsonPara::HeatMapParam_t, IpcSysJsonPara::TYPE_ALARM_HEATMAP);
        if (pstHmParam && pstHmParam[s32Chn].ChnSwitch)
        {
            SET_BIT_UNINT(&s32SwitchValue, E_INT_CONTROL_HEATMAP);
        }
    }

    if (IsChnSupportIntType(s32Chn, E_INT_CONTROL_LPD))
    {
        const IpcSysJsonPara::LPDParam_t *pstLpdParam = NULL;
        GetStructPtrM(pstLpdParam, IpcSysJsonPara::LPDParam_t, IpcSysJsonPara::TYPE_ALARM_LPD);
        if (pstLpdParam && pstLpdParam[s32Chn].ChnSwitch)
        {
            SET_BIT_UNINT(&s32SwitchValue, E_INT_CONTROL_LPD);
        }
    }

    if (IsChnSupportIntType(s32Chn, E_INT_CONTROL_CD))
    {
        const IpcSysJsonPara::CDQDParam_t *pstCdParam = NULL;
        GetStructPtrM(pstCdParam, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDAREA);
        if (pstCdParam && pstCdParam[s32Chn].ChnSwitch)
        {
            SET_BIT_UNINT(&s32SwitchValue, E_INT_CONTROL_CD);
        }
    }

    if (IsChnSupportIntType(s32Chn, E_INT_CONTROL_QD))
    {
        const IpcSysJsonPara::CDQDParam_t *pstQdParam = NULL;
        GetStructPtrM(pstQdParam, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDQUE);
        if (pstQdParam && pstQdParam[s32Chn].ChnSwitch)
        {
            SET_BIT_UNINT(&s32SwitchValue, E_INT_CONTROL_QD);
        }
    }

    return s32SwitchValue;
}
 int CIntelligent::CheckAiSwitchValue(const int s32Chn)
{
    int s32SwitchValue = CheckIntSwitchValue(s32Chn);

    for (int s32Type = 0; s32Type < E_INT_CONTROL_MAX; s32Type++)
    {
        if (false == IsAiIntType((INT_CONTROL_TYPE_E)s32Type))
            CLR_BIT_UNINT(&s32SwitchValue, s32Type);
    }

    return s32SwitchValue;
}
 std::map<int, int> CIntelligent::CheckMutualType(const int s32Chn, const INT_CONTROL_TYPE_E eIntType)
{
    std::map<int, int> mapMutualType;

    std::map<int, int> mapMutualValue = GetMutualValue(s32Chn, eIntType);
    for (const auto &pair : mapMutualValue)
    {
        int s32MutualType = CheckIntSwitchValue(pair.first) & pair.second;
        if (s32MutualType)
            mapMutualType.insert(std::pair<int, int>(pair.first, s32MutualType));
    }

    return mapMutualType;
}
 std::map<int, int> CIntelligent::CheckMutualType(const int s32Chn, const INT_CONTROL_TYPE_E eIntType,
                                                 std::map<int, std::vector<std::string>> &mapMutualTypeStr)
{
    mapMutualTypeStr.clear();

    std::map<int, int> mapMutualType = CheckMutualType(s32Chn, eIntType);
    for (const auto &pair : mapMutualType)
    {
        int s32MutualType = pair.second;
        std::vector<std::string> vMutualType;

        if (CHK_BIT_UNINT(&s32MutualType, E_INT_CONTROL_PID))
            vMutualType.push_back("PID");
        if (CHK_BIT_UNINT(&s32MutualType, E_INT_CONTROL_LCD))
            vMutualType.push_back("LCD");
        if (CHK_BIT_UNINT(&s32MutualType, E_INT_CONTROL_SOD))
            vMutualType.push_back("SOD");
        if (CHK_BIT_UNINT(&s32MutualType, E_INT_CONTROL_DLPD))
            vMutualType.push_back("PD");
        if (CHK_BIT_UNINT(&s32MutualType, E_INT_CONTROL_DLFD))
            vMutualType.push_back("FD");
        if (CHK_BIT_UNINT(&s32MutualType, E_INT_CONTROL_CC))
            vMutualType.push_back("CC");
        if (CHK_BIT_UNINT(&s32MutualType, E_INT_CONTROL_CD))
            vMutualType.push_back("CD");
        if (CHK_BIT_UNINT(&s32MutualType, E_INT_CONTROL_QD))
            vMutualType.push_back("QD");
        if (CHK_BIT_UNINT(&s32MutualType, E_INT_CONTROL_LPD))
            vMutualType.push_back("LPD");
        if (CHK_BIT_UNINT(&s32MutualType, E_INT_CONTROL_MULTITYPE))
            vMutualType.push_back("MULTITYPE");
        mapMutualTypeStr.insert(std::pair<int, std::vector<std::string>>(pair.first, vMutualType));
    }

    return mapMutualType;
}


void CIntelligent::ConfigSupportFuncType()
{
    m_mapSupportFuncType.clear();

    
    
#ifdef _SUPPORT_IMAGES_DOUBLE_BACKUP_
    if (m_bCheckAttachCrcOk == false)
        return;
#endif

    for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
    {
#if defined(__PLATFORM_MTK_SSC339G__)
#if defined(_SUPPORT_BEIJING_SMART_)
        m_mapSupportFuncType[s32Chn] = {E_INT_CONTROL_DLPD, E_INT_CONTROL_LCD, E_INT_CONTROL_SOD, E_INT_CONTROL_DLFD,
                                        E_INT_CONTROL_FR};
#elif defined(_SDK_SC30KD_64M_)
        if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] != SENSOR_SC500AI) &&
            (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] != SENSOR_SC5235))
        {
            m_mapSupportFuncType[s32Chn] = {E_INT_CONTROL_LCD, E_INT_CONTROL_SOD, E_INT_CONTROL_CC, E_INT_CONTROL_DLPD,
                                            E_INT_CONTROL_HEATMAP, E_INT_CONTROL_CD, E_INT_CONTROL_QD, E_INT_CONTROL_MD, E_INT_CONTROL_SMD,
                                            E_INT_CONTROL_OD};
        }
#elif defined(_SDK_SC338Q_64M_)
        m_mapSupportFuncType[s32Chn] = {E_INT_CONTROL_LCD, E_INT_CONTROL_SOD, E_INT_CONTROL_CC, E_INT_CONTROL_DLPD,
                                        E_INT_CONTROL_HEATMAP, E_INT_CONTROL_CD, E_INT_CONTROL_QD, E_INT_CONTROL_MD, E_INT_CONTROL_SMD,
                                        E_INT_CONTROL_OD, E_INT_CONTROL_DLFD, E_INT_CONTROL_INTRUSION, E_INT_CONTROL_REGIONENTRANCE,
                                        E_INT_CONTROL_REGIONEXITING};
#elif defined(_SDK_SC30KQ_128M_)
        if (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC500AI)
        {
            m_mapSupportFuncType[s32Chn] = {E_INT_CONTROL_LCD, E_INT_CONTROL_SOD, E_INT_CONTROL_CC, E_INT_CONTROL_DLPD,
                                            E_INT_CONTROL_HEATMAP, E_INT_CONTROL_CD, E_INT_CONTROL_QD, E_INT_CONTROL_MD, E_INT_CONTROL_SMD,
                                            E_INT_CONTROL_OD, E_INT_CONTROL_DLFD, E_INT_CONTROL_INTRUSION, E_INT_CONTROL_REGIONENTRANCE,
                                            E_INT_CONTROL_REGIONEXITING, E_INT_CONTROL_LPD};
        }
        else
        {
            m_mapSupportFuncType[s32Chn] = {E_INT_CONTROL_LCD, E_INT_CONTROL_SOD, E_INT_CONTROL_CC, E_INT_CONTROL_DLPD,
                                            E_INT_CONTROL_HEATMAP, E_INT_CONTROL_CD, E_INT_CONTROL_QD, E_INT_CONTROL_MD, E_INT_CONTROL_SMD,
                                            E_INT_CONTROL_OD, E_INT_CONTROL_DLFD, E_INT_CONTROL_INTRUSION, E_INT_CONTROL_REGIONENTRANCE,
                                            E_INT_CONTROL_REGIONEXITING, E_INT_CONTROL_LPD, E_INT_CONTROL_FR};
        }
#else
        m_mapSupportFuncType[s32Chn] = {E_INT_CONTROL_LCD, E_INT_CONTROL_SOD, E_INT_CONTROL_CC, E_INT_CONTROL_DLPD,
                                        E_INT_CONTROL_HEATMAP, E_INT_CONTROL_CD, E_INT_CONTROL_QD, E_INT_CONTROL_MD, E_INT_CONTROL_SMD,
                                        E_INT_CONTROL_OD, E_INT_CONTROL_DLFD, E_INT_CONTROL_INTRUSION, E_INT_CONTROL_REGIONENTRANCE,
                                        E_INT_CONTROL_REGIONEXITING, E_INT_CONTROL_LPD, E_INT_CONTROL_FR};
#endif
#elif defined(__PLATFORM_MTK_SSC369G__)
        m_mapSupportFuncType[s32Chn] = {E_INT_CONTROL_MD, E_INT_CONTROL_LCD, E_INT_CONTROL_SOD, E_INT_CONTROL_CC,
                                        E_INT_CONTROL_DLPD, E_INT_CONTROL_DLFD, E_INT_CONTROL_HEATMAP, E_INT_CONTROL_FR, E_INT_CONTROL_SMD,
                                        E_INT_CONTROL_CD, E_INT_CONTROL_QD, E_INT_CONTROL_LPD, E_INT_CONTROL_INTRUSION,
                                        E_INT_CONTROL_REGIONENTRANCE, E_INT_CONTROL_REGIONEXITING};
#elif defined(__PLATFORM_MTK_SSC379G__)
#if defined(_SUPPORT_THERMAL_)
        if (s32Chn == 1)
        {
            m_mapSupportFuncType[s32Chn] = {E_INT_CONTROL_DLPD, E_INT_CONTROL_INTRUSION, E_INT_CONTROL_REGIONENTRANCE,
                                            E_INT_CONTROL_REGIONEXITING, E_INT_CONTROL_LCD};
        }
        else
        {
            m_mapSupportFuncType[s32Chn] = {E_INT_CONTROL_MD, E_INT_CONTROL_LCD, E_INT_CONTROL_SOD, E_INT_CONTROL_CC,
                                            E_INT_CONTROL_DLPD, E_INT_CONTROL_DLFD, E_INT_CONTROL_HEATMAP,
                                            E_INT_CONTROL_CD, E_INT_CONTROL_QD, E_INT_CONTROL_INTRUSION,
                                            E_INT_CONTROL_REGIONENTRANCE, E_INT_CONTROL_REGIONEXITING};
        }
#else
        m_mapSupportFuncType[s32Chn] = {E_INT_CONTROL_MD, E_INT_CONTROL_OD, E_INT_CONTROL_LCD, E_INT_CONTROL_SOD, E_INT_CONTROL_CC,
                                        E_INT_CONTROL_DLPD, E_INT_CONTROL_DLFD, E_INT_CONTROL_HEATMAP, E_INT_CONTROL_FR, E_INT_CONTROL_SMD,
                                        E_INT_CONTROL_CD, E_INT_CONTROL_QD, E_INT_CONTROL_LPD, E_INT_CONTROL_INTRUSION,
                                        E_INT_CONTROL_REGIONENTRANCE, E_INT_CONTROL_REGIONEXITING};
#endif
#elif defined(__PLATFORM_NT9852X__)
#if defined(_SUPPORT_THERMAL_)
        if (s32Chn == 1)
        {
            m_mapSupportFuncType[s32Chn] = {E_INT_CONTROL_DLPD, E_INT_CONTROL_INTRUSION, E_INT_CONTROL_REGIONENTRANCE,
                                            E_INT_CONTROL_REGIONEXITING, E_INT_CONTROL_LCD};
        }
        else
        {
            m_mapSupportFuncType[s32Chn] = {E_INT_CONTROL_MD, E_INT_CONTROL_LCD, E_INT_CONTROL_SOD, E_INT_CONTROL_CC,
                                            E_INT_CONTROL_DLPD, E_INT_CONTROL_DLFD, E_INT_CONTROL_HEATMAP,
                                            E_INT_CONTROL_CD, E_INT_CONTROL_QD, E_INT_CONTROL_INTRUSION,
                                            E_INT_CONTROL_REGIONENTRANCE, E_INT_CONTROL_REGIONEXITING};
        }
#else
        if (pIpcJParmManage().getFuncSwitch()->CGJFlag)
        {
            m_mapSupportFuncType[s32Chn] = {E_INT_CONTROL_LCD, E_INT_CONTROL_SOD, E_INT_CONTROL_CC, E_INT_CONTROL_DLPD,
                                            E_INT_CONTROL_HEATMAP, E_INT_CONTROL_CD, E_INT_CONTROL_QD,
                                            E_INT_CONTROL_SMD, E_INT_CONTROL_MD, E_INT_CONTROL_OD, E_INT_CONTROL_INTRUSION,
                                            E_INT_CONTROL_REGIONENTRANCE, E_INT_CONTROL_REGIONEXITING};
        }
        else
        {
            m_mapSupportFuncType[s32Chn] = {E_INT_CONTROL_LCD, E_INT_CONTROL_SOD, E_INT_CONTROL_CC, E_INT_CONTROL_DLPD,
                                            E_INT_CONTROL_DLFD, E_INT_CONTROL_FR, E_INT_CONTROL_HEATMAP, E_INT_CONTROL_CD, E_INT_CONTROL_QD,
                                            E_INT_CONTROL_LPD, E_INT_CONTROL_SMD, E_INT_CONTROL_MD, E_INT_CONTROL_OD, E_INT_CONTROL_INTRUSION,
                                            E_INT_CONTROL_REGIONENTRANCE, E_INT_CONTROL_REGIONEXITING};
        }
#endif
#elif defined(__PLATFORM_AX620__)
        m_mapSupportFuncType[s32Chn] = {E_INT_CONTROL_DLPD, E_INT_CONTROL_DLFD, E_INT_CONTROL_FR, E_INT_CONTROL_LCD,
                                        E_INT_CONTROL_SOD, E_INT_CONTROL_CC, E_INT_CONTROL_HEATMAP, E_INT_CONTROL_LPD, E_INT_CONTROL_CD,
                                        E_INT_CONTROL_QD};
#elif defined(__PLATFORM_NT9856X__)
        m_mapSupportFuncType[s32Chn] = {E_INT_CONTROL_MD, E_INT_CONTROL_SMD, E_INT_CONTROL_DLPD};
#elif defined(__PLATFORM_NT9853X__)
        if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable)
        {
            const IpcSysJsonPara::FishEyeParam_t *pstFishEyeParam = NULL;
            GetStructPtrM(pstFishEyeParam, IpcSysJsonPara::FishEyeParam_t, IpcSysJsonPara::TYPE_FISHEYE_SET);
            if (pstFishEyeParam && pstFishEyeParam->HwDecodeEnable)
            {
                if ((pstFishEyeParam->DisplayMode == 0) ||
                    ((pstFishEyeParam->DisplayMode == 6) && (s32Chn == 0)))
                {
                    m_mapSupportFuncType[s32Chn] = {E_INT_CONTROL_MD, E_INT_CONTROL_SMD, E_INT_CONTROL_LCD, E_INT_CONTROL_CC,
                                                    E_INT_CONTROL_HEATMAP, E_INT_CONTROL_INTRUSION, E_INT_CONTROL_REGIONENTRANCE,
                                                    E_INT_CONTROL_REGIONEXITING, E_INT_CONTROL_CD, E_INT_CONTROL_QD};
                }
                else if (pstFishEyeParam->DisplayMode == 5)
                {
                    m_mapSupportFuncType[s32Chn] = {E_INT_CONTROL_MD};
                }
            }
            else
            {
                m_mapSupportFuncType[s32Chn] = {E_INT_CONTROL_MD, E_INT_CONTROL_SMD, E_INT_CONTROL_LCD, E_INT_CONTROL_CC,
                                                E_INT_CONTROL_HEATMAP, E_INT_CONTROL_INTRUSION, E_INT_CONTROL_REGIONENTRANCE,
                                                E_INT_CONTROL_REGIONEXITING, E_INT_CONTROL_CD, E_INT_CONTROL_QD};
            }
        }
        else if (pIpcJParmManage().getFuncSwitch()->DoorBellFlag)
        {
            m_mapSupportFuncType[s32Chn] = {E_INT_CONTROL_MD, E_INT_CONTROL_DLFD, E_INT_CONTROL_FR, E_INT_CONTROL_SMD};
        }
        else
        {
#if defined(_SDK_NT98538_)
            m_mapSupportFuncType[s32Chn] = {E_INT_CONTROL_MD, E_INT_CONTROL_LCD, E_INT_CONTROL_SOD, E_INT_CONTROL_CC,
                                            E_INT_CONTROL_DLFD, E_INT_CONTROL_HEATMAP, E_INT_CONTROL_FR, E_INT_CONTROL_SMD,
                                            E_INT_CONTROL_CD, E_INT_CONTROL_QD, E_INT_CONTROL_LPD, E_INT_CONTROL_INTRUSION,
                                            E_INT_CONTROL_REGIONENTRANCE, E_INT_CONTROL_REGIONEXITING, E_INT_CONTROL_DLPD,
                                            E_INT_CONTROL_OD};
#elif defined(_SDK_NT98539_)
            m_mapSupportFuncType[s32Chn] = {E_INT_CONTROL_MD, E_INT_CONTROL_LCD, E_INT_CONTROL_SOD, E_INT_CONTROL_CC,
                                            E_INT_CONTROL_DLFD, E_INT_CONTROL_HEATMAP, E_INT_CONTROL_FR, E_INT_CONTROL_SMD,
                                            E_INT_CONTROL_CD, E_INT_CONTROL_QD, E_INT_CONTROL_LPD, E_INT_CONTROL_INTRUSION,
                                            E_INT_CONTROL_REGIONENTRANCE, E_INT_CONTROL_REGIONEXITING, E_INT_CONTROL_DLPD,
                                            E_INT_CONTROL_OD, E_INT_CONTROL_MULTITYPE};
#endif
        }
#endif
    }
}


CIntelligent::CIntelligent()
{
    
#ifdef _SUPPORT_IMAGES_DOUBLE_BACKUP_
    do
    {
        
        std::ifstream fs_cur("/mnt/attach_info.json", std::ios::binary);
        if (false == fs_cur.is_open())
        {
            CDEBUG(DBG_COLOR_RED, "Open /mnt/attach_info.json failed");
            break;
        }

        std::ifstream fs_attach("/attach/attach_info.json", std::ios::binary);
        if (false == fs_attach.is_open())
        {
            CDEBUG(DBG_COLOR_RED, "Open /attach/attach_info.json failed");
            break;
        }

        
        std::stringstream sCurData, sAttachData;
        sCurData << fs_cur.rdbuf();
        sAttachData << fs_attach.rdbuf();

        DEBUG("sCurData = %s", sCurData.str().c_str());
        DEBUG("sAttachData = %s", sAttachData.str().c_str());

        
        hl::json::document jdCurDataObj, jdAttachDataObj;
        jdCurDataObj.Parse(sCurData.str().c_str());
        jdAttachDataObj.Parse(sAttachData.str().c_str());
        if ((false == jdCurDataObj.IsObject()) || (false == jdCurDataObj.HasMember("crc")) || (false == jdCurDataObj["crc"].IsObject()) ||
            (false == jdCurDataObj["crc"].HasMember("intelligent_file")) || (false == jdCurDataObj["crc"]["intelligent_file"].IsObject()) ||
            (false == jdAttachDataObj.IsObject()) || (false == jdAttachDataObj.HasMember("crc")) || (false == jdAttachDataObj["crc"].IsObject()) ||
            (false == jdAttachDataObj["crc"].HasMember("intelligent_file")) || (false == jdAttachDataObj["crc"]["intelligent_file"].IsObject()))
        {
            CDEBUG(DBG_COLOR_RED, "jdCurDataObj or jdAttachDataObj invaild");
            break;
        }

        
        for (auto iter = jdCurDataObj["crc"]["intelligent_file"].MemberBegin();
             iter != jdCurDataObj["crc"]["intelligent_file"].MemberEnd();
             iter++)
        {
            if ((false == jdAttachDataObj["crc"]["intelligent_file"].HasMember(iter->name)) ||
                (iter->value != jdAttachDataObj["crc"]["intelligent_file"][iter->name]))
            {
                CDEBUG(DBG_COLOR_RED, "%s value not match", iter->name.GetString());
                break;
            }
        }

        m_bCheckAttachCrcOk = true;
    } while (0);
#endif
}

#endif
