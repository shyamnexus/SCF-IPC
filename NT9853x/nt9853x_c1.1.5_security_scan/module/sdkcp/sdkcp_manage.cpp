#include "sdkcp_manage.h"
#include "mediamanage.h"
#ifdef _SUPPORT_INT_V3_
#include "intelligent.h"
#endif
#include "mainthread.h"
#include "alarmio.h"
#include "sdkcp_api.h"
#include "sensormanage.h"
#include "json_param_manage.h"
#include "lightsiren_manager.h"
#include "speakermanage.h"
#include "pub_customer.h"
#include "audioplay_user.h"
 static Point_t FindFootPoint(const Line_t &stLine, const Point_t &stPoint)
{
    Point_t stFootPoint{};

    if (stLine.StartX == stLine.EndX)
        stFootPoint = {stLine.StartX, stPoint.y};
    else if (stLine.StartY == stLine.EndY)
        stFootPoint = {stPoint.x, stLine.StartY};
    else
    {
        float A = (stLine.EndY - stLine.StartY) * 1.0 / (float)(stLine.EndX - stLine.StartX),
              B = stLine.StartY - A * stLine.StartX;
        stFootPoint.x = (stPoint.x + A * stPoint.y - A * B) / (A * A + 1);
        stFootPoint.y = (A * A * stPoint.y + A * stPoint.x + B) / (A * A + 1);
    }

    return stFootPoint;
}
 static void SortCcQuadrangleCoord(const Line_t &stLine, std::vector<Point_t> &vPoints)
{
    if (vPoints.size() != 4)
    {
        CDEBUG(DBG_COLOR_RED, "vPoints.size() = %d invaild", vPoints.size());
        return;
    }

    DEBUG("stLine = (%d, %d), (%d, %d)", stLine.StartX, stLine.StartY, stLine.EndX, stLine.EndY);

    for (const auto &pair : vPoints)
        DEBUG("Before sort point = (%d, %d)", pair.x, pair.y);

    
    std::vector<Point_t> vLeft{}, vRight{};
    for (const auto &pair : vPoints)
    {
        if (((stLine.StartX - pair.x) * (stLine.EndY - pair.y) - (stLine.StartY - pair.y) * (stLine.EndX - pair.x)) > 0)
            vLeft.push_back(pair);
        else if (((stLine.StartX - pair.x) * (stLine.EndY - pair.y) - (stLine.StartY - pair.y) * (stLine.EndX - pair.x)) < 0)
            vRight.push_back(pair);
    }

    if ((vLeft.size() != 2) || (vRight.size() != 2))
        return;

    
    std::vector<Point_t> vLeftFootPoint{FindFootPoint(stLine, vLeft[0]), FindFootPoint(stLine, vLeft[1])};
    if ((pow((vLeftFootPoint[0].x - stLine.StartX), 2) + pow((vLeftFootPoint[0].y - stLine.StartY), 2)) <
        (pow((vLeftFootPoint[1].x - stLine.StartX), 2) + pow((vLeftFootPoint[1].y - stLine.StartY), 2)))
    {
        vPoints[2].x = vLeft[1].x;
        vPoints[2].y = -vLeft[1].y;
        vPoints[3].x = vLeft[0].x;
        vPoints[3].y = -vLeft[0].y;
    }
    else
    {
        vPoints[2].x = vLeft[0].x;
        vPoints[2].y = -vLeft[0].y;
        vPoints[3].x = vLeft[1].x;
        vPoints[3].y = -vLeft[1].y;
    }

    
    std::vector<Point_t> vRightFootPoint{FindFootPoint(stLine, vRight[0]), FindFootPoint(stLine, vRight[1])};
    if ((pow((vRightFootPoint[0].x - stLine.StartX), 2) + pow((vRightFootPoint[0].y - stLine.StartY), 2)) <
        (pow((vRightFootPoint[1].x - stLine.StartX), 2) + pow((vRightFootPoint[1].y - stLine.StartY), 2)))
    {
        vPoints[0].x = vRight[0].x;
        vPoints[0].y = -vRight[0].y;
        vPoints[1].x = vRight[1].x;
        vPoints[1].y = -vRight[1].y;
    }
    else
    {
        vPoints[0].x = vRight[1].x;
        vPoints[0].y = -vRight[1].y;
        vPoints[1].x = vRight[0].x;
        vPoints[1].y = -vRight[0].y;
    }

    for (const auto &pair : vPoints)
        DEBUG("After sort point = (%d, %d)", pair.x, pair.y);
}


static void SetAttrParam()
{
    SdkCp::AttrParam_S stAttrParam{};

    
    {
        
        stAttrParam.u8StreamChnNum = GetMaxChnNum();

        
        stAttrParam.bSupportMic = pIpcJParmManage().getFuncSwitch()->MicInEnable ? true : false;

        
        stAttrParam.bMicAndLineIn = pIpcJParmManage().getFuncSwitch()->MicAndLineEnable ? true : false;

        
        stAttrParam.bSupportSpeaker = pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag ? true : false;

        
#ifdef __PLATFORM_NT9853X__
        stAttrParam.u8SensorChnNum = 1;
#else
        stAttrParam.u8SensorChnNum = MAX_CHN_NUM;
#endif

        
#if defined(__RS_DOME__)
        stAttrParam.eDeviceType = SdkCp::DOME_DEVICE_E;
#elif defined(_SUPPORT_DSENSOR_)
        stAttrParam.eDeviceType = SdkCp::DOUBLE_SENSORS_DEVICE_E;
#else
        if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable)
            stAttrParam.eDeviceType = SdkCp::FISH_EYE_DEVICE_E;
        else if (pIpcJParmManage().getFuncSwitch()->CGJFlag)
            stAttrParam.eDeviceType = SdkCp::WIDE_ANGLE_DEVICE_E;
#ifdef __PLATFORM_NT9853X__
        else if (pIpcJParmManage().getFuncSwitch()->DoorBellFlag)
            stAttrParam.eDeviceType = SdkCp::DOORBELL_FISHEYE_DEVICE_E;
#endif
        else
            stAttrParam.eDeviceType = SdkCp::NORMAL_DEVICE_E;
#endif

        
#ifdef SUPPORT_VE_VIRTUAL_I
        stAttrParam.bSupportVFrame = true;
#endif

        
#ifdef _SUPPORT_STREAM_THUMBNAIL_
        stAttrParam.bSupportThumbnail = true;
#endif

        
#ifdef _SUPPORT_IMAGES_DOUBLE_BACKUP_
        stAttrParam.sFontPath = "/attach/font/yahei_arial_gothic_unicode.ttf";
        stAttrParam.sAiModelPath = "/attach/intelligent_file/";
#else
        stAttrParam.sFontPath = "/mnt/font/yahei_arial_gothic_unicode.ttf";
        stAttrParam.sAiModelPath = "/mnt/intelligent_file/";
#endif

        
#ifdef _SUPPORT_PIC_PRIVACY_
        stAttrParam.sPrivacyPicPath = pIpcJParmManage().getFuncSwitch()->SupportInprivateMode ? "/mnt/privacy_mode_open.bmp" : "";
#endif
    }

    
    for (unsigned char u8Chn = 0; u8Chn < GetMaxChnNum(); u8Chn++)
    {
        
        {
#ifdef __PLATFORM_NT9853X__
            SensorType_E eType = (SensorType_E)ProductType::Instance()->GetProductTypeInfo()->sensorType[0];
#else
            SensorType_E eType = (SensorType_E)ProductType::Instance()->GetProductTypeInfo()->sensorType[u8Chn];
#endif

            if (eType == SENSOR_IMX307_2M)
                stAttrParam.mapChnAttr[u8Chn].eSensorType = SdkCp::IMX307_E;
            else if (eType == SENSOR_IMX335)
                stAttrParam.mapChnAttr[u8Chn].eSensorType = SdkCp::IMX335_E;
            else if (eType == SENSOR_IMX415)
                stAttrParam.mapChnAttr[u8Chn].eSensorType = SdkCp::IMX415_E;
            else if (eType == SENSOR_IMX676)
                stAttrParam.mapChnAttr[u8Chn].eSensorType = SdkCp::IMX676_E;
            else if (eType == SENSOR_OS04A10)
                stAttrParam.mapChnAttr[u8Chn].eSensorType = SdkCp::OS04A10_E;
            else if (eType == SENSOR_OS05A20)
                stAttrParam.mapChnAttr[u8Chn].eSensorType = SdkCp::OS05A20_E;
            else if (eType == SENSOR_OS08C10)
                stAttrParam.mapChnAttr[u8Chn].eSensorType = SdkCp::OS08C10_E;
            else if (eType == SENSOR_SC200AI)
                stAttrParam.mapChnAttr[u8Chn].eSensorType = SdkCp::SC200AI_E;
            else if (eType == SENSOR_SC2315_2M)
                stAttrParam.mapChnAttr[u8Chn].eSensorType = SdkCp::SC2315_E;
            else if (eType == SENSOR_SC2336)
                stAttrParam.mapChnAttr[u8Chn].eSensorType = SdkCp::SC2336_E;
            else if (eType == SENSOR_SC401AI)
                stAttrParam.mapChnAttr[u8Chn].eSensorType = SdkCp::SC401AI_E;
            else if (eType == SENSOR_SC4210)
                stAttrParam.mapChnAttr[u8Chn].eSensorType = SdkCp::SC4210_E;
            else if (eType == SENSOR_SC4336P)
                stAttrParam.mapChnAttr[u8Chn].eSensorType = SdkCp::SC4336P_E;
            else if (eType == SENSOR_SC500AI)
                stAttrParam.mapChnAttr[u8Chn].eSensorType = SdkCp::SC500AI_E;
            else if (eType == SENSOR_SC500AI_SLAVE)
                stAttrParam.mapChnAttr[u8Chn].eSensorType = SdkCp::SC500AI_SLAVE_E;
            else if (eType == SENSOR_SC5338)
                stAttrParam.mapChnAttr[u8Chn].eSensorType = SdkCp::SC5338_E;
            else if (eType == SENSOR_SC8238_4K)
                stAttrParam.mapChnAttr[u8Chn].eSensorType = SdkCp::SC8238_E;
            else if (eType == SENSOR_SC850SL)
                stAttrParam.mapChnAttr[u8Chn].eSensorType = SdkCp::SC850SL_E;
            else if (eType == SENSOR_SP2305_2M)
                stAttrParam.mapChnAttr[u8Chn].eSensorType = SdkCp::SP2305_E;
            else if (eType == SENSOR_SP8235)
                stAttrParam.mapChnAttr[u8Chn].eSensorType = SdkCp::SP8235_E;
            else if ((eType == SENSOR_OV12895_8M) || (eType == SENSOR_OV12895_9M) || (eType == SENSOR_OV12895_12M))
                stAttrParam.mapChnAttr[u8Chn].eSensorType = SdkCp::OV12895_E;
            else if (eType == SENSOR_SC835HAI)
                stAttrParam.mapChnAttr[u8Chn].eSensorType = SdkCp::SC835HAI_E;
            else
                CDEBUG(DBG_COLOR_RED, "[CH%d] Not match eType = %d", u8Chn + 1, eType);
        }

        
#if defined(_SDK_NT98539_) || defined(_SDK_NT98539_E8G_)
        if ((stAttrParam.mapChnAttr[u8Chn].eSensorType == SdkCp::OS08C10_E) ||
            (stAttrParam.mapChnAttr[u8Chn].eSensorType == SdkCp::SC850SL_E) ||
            (stAttrParam.mapChnAttr[u8Chn].eSensorType == SdkCp::SC500AI_E))
        {
            stAttrParam.mapChnAttr[u8Chn].bSupportAiIsp = true;
        }
#endif

        
        stAttrParam.mapChnAttr[u8Chn].sBinPath = "/mnt/sensor_configs";

        
        stAttrParam.mapChnAttr[u8Chn].eHdrType = SensorManage::Instance()->GetHdrType(u8Chn);

        
        if (pIpcJParmManage().getFuncSwitch()->LensType == 0)
            stAttrParam.mapChnAttr[u8Chn].eLensType = SdkCp::FIXED_FOCUS_LENS;
        else if (pIpcJParmManage().getFuncSwitch()->LensType == 1)
            stAttrParam.mapChnAttr[u8Chn].eLensType = SdkCp::AUTO_FOCUS_LENS;
        else if (pIpcJParmManage().getFuncSwitch()->LensType == 2)
            stAttrParam.mapChnAttr[u8Chn].eLensType = SdkCp::MANUAL_FOCUS_LENS;
        else
            CDEBUG(DBG_COLOR_RED, "[CH%d] Not match LensType = %d",
                   u8Chn + 1, pIpcJParmManage().getFuncSwitch()->LensType);

        
        if (pIpcJParmManage().getFuncSwitch()->ApertureType == 0)
            stAttrParam.mapChnAttr[u8Chn].eLensAperature = SdkCp::F10_LENS_E;
        else if (pIpcJParmManage().getFuncSwitch()->ApertureType == 1)
            stAttrParam.mapChnAttr[u8Chn].eLensAperature = SdkCp::F12_LENS_E;
        else if (pIpcJParmManage().getFuncSwitch()->ApertureType == 2)
            stAttrParam.mapChnAttr[u8Chn].eLensAperature = SdkCp::F16_LENS_E;
        else if (pIpcJParmManage().getFuncSwitch()->ApertureType == 3)
            stAttrParam.mapChnAttr[u8Chn].eLensAperature = SdkCp::F20_LENS_E;
        else
            CDEBUG(DBG_COLOR_RED, "[CH%d] Not match ApertureType = %d",
                   u8Chn + 1, pIpcJParmManage().getFuncSwitch()->ApertureType);

        
        stAttrParam.mapChnAttr[u8Chn].bSupportMobileStream = MediaManage::IsChnSupportMobileStream(u8Chn);

        
        {
#ifdef _SUPPORT_INT_V3_
            
            if (u8Chn == 0)
            {
                if (pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
                    stAttrParam.mapChnAttr[u8Chn].SupportAiSet.insert(SdkCp::ASD_E);
                if (pIpcJParmManage().getFuncSwitch()->SupportRSD)
                    stAttrParam.mapChnAttr[u8Chn].SupportAiSet.insert(SdkCp::RSD_E);
            }

            if (pIpcJParmManage().getFuncSwitch()->PirEnable)
                stAttrParam.mapChnAttr[u8Chn].SupportAiSet.insert(SdkCp::PIR_E);

            std::set<INT_CONTROL_TYPE_E> SupportTypeSet = CIntelligent::Instance()->GetSupportFuncType(u8Chn);
            for (const auto &pair : SupportTypeSet)
            {
                if (pair == E_INT_CONTROL_MD)
                {
                    stAttrParam.mapChnAttr[u8Chn].SupportAiSet.insert(SdkCp::MD_E);

                    if (pIpcJParmManage().getFuncSwitch()->MotionSearchFlag)
                        stAttrParam.mapChnAttr[u8Chn].SupportAiSet.insert(SdkCp::MOTION_SEARCH_E);
                }
                else if (pair == E_INT_CONTROL_LCD)
                    stAttrParam.mapChnAttr[u8Chn].SupportAiSet.insert(SdkCp::LCD_E);
                else if (pair == E_INT_CONTROL_SOD)
                    stAttrParam.mapChnAttr[u8Chn].SupportAiSet.insert(SdkCp::SOD_E);
                else if (pair == E_INT_CONTROL_CC)
                    stAttrParam.mapChnAttr[u8Chn].SupportAiSet.insert(SdkCp::CC_E);
                else if (pair == E_INT_CONTROL_SMD)
                    stAttrParam.mapChnAttr[u8Chn].SupportAiSet.insert(SdkCp::SMD_E);
                else if (pair == E_INT_CONTROL_DLPD)
                    stAttrParam.mapChnAttr[u8Chn].SupportAiSet.insert(SdkCp::PVD_E);
                else if (pair == E_INT_CONTROL_DLFD)
                    stAttrParam.mapChnAttr[u8Chn].SupportAiSet.insert(SdkCp::FD_E);
                else if (pair == E_INT_CONTROL_HEATMAP)
                    stAttrParam.mapChnAttr[u8Chn].SupportAiSet.insert(SdkCp::HEAT_MAP_E);
                else if (pair == E_INT_CONTROL_CD)
                    stAttrParam.mapChnAttr[u8Chn].SupportAiSet.insert(SdkCp::CD_E);
                else if (pair == E_INT_CONTROL_QD)
                    stAttrParam.mapChnAttr[u8Chn].SupportAiSet.insert(SdkCp::QD_E);
                else if (pair == E_INT_CONTROL_LPD)
                    stAttrParam.mapChnAttr[u8Chn].SupportAiSet.insert(SdkCp::LPD_E);
                else if (pair == E_INT_CONTROL_FR)
                    stAttrParam.mapChnAttr[u8Chn].SupportAiSet.insert(SdkCp::FR_E);
                else if (pair == E_INT_CONTROL_OD)
                    stAttrParam.mapChnAttr[u8Chn].SupportAiSet.insert(SdkCp::VT_E);
                else if (pair == E_INT_CONTROL_INTRUSION)
                    stAttrParam.mapChnAttr[u8Chn].SupportAiSet.insert(SdkCp::INTRUSION_E);
                else if (pair == E_INT_CONTROL_REGIONENTRANCE)
                    stAttrParam.mapChnAttr[u8Chn].SupportAiSet.insert(SdkCp::ENTER_REGION_E);
                else if (pair == E_INT_CONTROL_REGIONEXITING)
                    stAttrParam.mapChnAttr[u8Chn].SupportAiSet.insert(SdkCp::EXIT_REGION_E);
                else if (pair == E_INT_CONTROL_MULTITYPE)
                    stAttrParam.mapChnAttr[u8Chn].SupportAiSet.insert(SdkCp::ED_E);
                else
                    CDEBUG(DBG_COLOR_RED, "[CH%d] Not match type = %d", u8Chn + 1, pair);
            }
#endif
        }
    }

    
    {
        
        stAttrParam.fIrCutCtrlCb = std::bind(&IrCutManage::IrCutCtrlCb, IrCutManage::Instance(),
                                             std::placeholders::_1, std::placeholders::_2);

        
        if ((pIpcJParmManage().getFuncSwitch()->FloodLightFlag && pIpcJParmManage().getFuncSwitch()->WhiteLightControlType) ||
#if defined(__PLATFORM_AX620__) || defined(__PLATFORM_MTK_SSC379G__)
            (pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable && (pIpcJParmManage().getFuncSwitch()->WarmLightControlType2 >= 1)) ||
#else
            (pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable || (pIpcJParmManage().getFuncSwitch()->WarmLightControlType2 >= 1)) ||
#endif
            (pIpcJParmManage().getFuncSwitch()->IRlightEnable && pIpcJParmManage().getFuncSwitch()->LEDType))
        {
            stAttrParam.fLightCtrlCb = std::bind(&IrCutManage::LightCtrlCb, IrCutManage::Instance(),
                                                 std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
        }

        
        if ((pIpcJParmManage().getFuncSwitch()->LensType != 0) && stAttrParam.fLightCtrlCb)
        {
            stAttrParam.fGetZoomCb = std::bind(&MainThread::GetZoomPozition, MainThread::Instance(),
                                               std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
        }

        
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__) || defined(__PLATFORM_NT9856X__)
        stAttrParam.fCtrlSpeakerCb = std::bind(&SpeakerManage::Control, SpeakerManage::Instance(), std::placeholders::_1);
#endif

        
        stAttrParam.fVencCb = std::bind(&MediaManage::VencCb,
                                        std::placeholders::_1, std::placeholders::_2,
                                        std::placeholders::_3, std::placeholders::_4);

        
        stAttrParam.fThumbnailCb = std::bind(&MediaManage::ThumbnailCb,
                                             std::placeholders::_1, std::placeholders::_2,
                                             std::placeholders::_3);

        
        stAttrParam.fAencCb = std::bind(&MediaManage::AencCb,
                                        std::placeholders::_1, std::placeholders::_2,
                                        std::placeholders::_3, std::placeholders::_4);

        
        stAttrParam.fAiResultInfoCb = std::bind(&CIntelligent::ResultInfoCb,
                                                std::placeholders::_1, std::placeholders::_2,
                                                std::placeholders::_3);

        
        stAttrParam.fAiResultImgCb = std::bind(&CIntelligent::ResultImgCb,
                                               std::placeholders::_1, std::placeholders::_2,
                                               std::placeholders::_3);
    }

    SdkCp::SetParam(0, SdkCp::ATTR_PARAM_E, &stAttrParam);
}


void SdkCpManage::Init()
{
    
    SetAttrParam();

    unsigned char u8ChnBit = 0;
    for (unsigned char u8Chn = 0; u8Chn < GetMaxChnNum(); u8Chn++)
    {
        SET_BIT(&u8ChnBit, u8Chn);
    }

    
    {
        SetParam(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, u8ChnBit);
        SetParam(IpcSysJsonPara::TYPE_RECORD_COLOR, u8ChnBit);
    }

    
    {
#ifdef __PLATFORM_NT9853X__
        SetParam(IpcSysJsonPara::TYPE_FISHEYE_SET, 1);
#endif
        SetParam(IpcSysJsonPara::TYPE_STREAM_MAIN, u8ChnBit);
        SetParam(IpcSysJsonPara::TYPE_STREAM_SUB, u8ChnBit);
        SetParam(IpcSysJsonPara::TYPE_STREAM_MOBILE, u8ChnBit);
        SetParam(IpcSysJsonPara::TYPE_LIVE_OSD, u8ChnBit);
        SetParam(IpcSysJsonPara::TYPE_LIVE_COVER, u8ChnBit);
        SetParam(IpcSysJsonPara::TYPE_RECORD_VOLUME, 1);
    }

    
    {
#ifdef _SUPPORT_AUDIODETECTION_
        SetParam(IpcSysJsonPara::TYPE_SOUND_DETECTION, 1);
        SetParam(IpcSysJsonPara::TYPE_ALARM_RSD, 1);
#endif
#ifdef _SUPPORT_INT_V3_
        SetParam(IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, u8ChnBit);
        SetParam(IpcSysJsonPara::TYPE_ALARM_MOTION, u8ChnBit);
        SetParam(IpcSysJsonPara::TYPE_ALARM_OD, u8ChnBit);
        SetParam(IpcSysJsonPara::TYPE_ALARM_PEA_LINE, u8ChnBit);
        SetParam(IpcSysJsonPara::TYPE_ALARM_OSC, u8ChnBit);
        SetParam(IpcSysJsonPara::TYPE_ALARM_FD, u8ChnBit);
        SetParam(IpcSysJsonPara::TYPE_ALARM_PD, u8ChnBit);
        SetParam(IpcSysJsonPara::TYPE_ALARM_CC, u8ChnBit);
        SetParam(IpcSysJsonPara::TYPE_ALARM_HEATMAP, u8ChnBit);
        SetParam(IpcSysJsonPara::TYPE_ALARM_LPD, u8ChnBit);
        SetParam(IpcSysJsonPara::TYPE_ALARM_CROWDAREA, u8ChnBit);
        SetParam(IpcSysJsonPara::TYPE_ALARM_CROWDQUE, u8ChnBit);
        SetParam(IpcSysJsonPara::TYPE_ALARM_INTRUSION, u8ChnBit);
        SetParam(IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE, u8ChnBit);
        SetParam(IpcSysJsonPara::TYPE_ALARM_REGIONEXITING, u8ChnBit);
        SetParam(IpcSysJsonPara::TYPE_ALARM_MULTITYPE, u8ChnBit);

        
        if (pIpcJParmManage().getFuncSwitch()->MotionSearchFlag)
        {
            for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
            {
                SdkCp::MotionSearchParam_S stParam{};
                stParam.bEnable = true;
                SdkCp::SetParam(s32Chn, SdkCp::MOTION_SEARCH_PARAM_E, &stParam);
            }
        }
#endif
    }

    
    IrCutManage::Instance()->Init();

    
    SdkCp::Init();

    
    MediaManage::Instance()->Init();

    
#ifdef _SUPPORT_INT_V3_
    CIntelligent::Instance()->Init();
#endif

    DEBUG("ok");
}


void SdkCpManage::DeInit()
{
    
    MediaManage::Instance()->DeInit();

    
    SdkCp::DeInit();

    DEBUG("ok");
}
 void SdkCpManage::SetChnParam(unsigned char u8Chn, unsigned int u32Type, const void *pParam, bool bBlockWait)
{
    if (u8Chn >= GetMaxChnNum())
    {
        return;
    }

    DEBUG("[CH%d] u32Type = %d, bBlockWait = %d", u8Chn + 1, u32Type, bBlockWait);

    if (u32Type == IpcSysJsonPara::TYPE_SYSTEM_GENERAL)
    {
        const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
        GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
        const IpcSysJsonPara::SysGeneralParam_t *pstSysGenParam = NULL;
        GetStructPtrM(pstSysGenParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
        if (pParam)
        {
            pstSysGenParam = (const IpcSysJsonPara::SysGeneralParam_t *)pParam;
        }

        SdkCp::OsdTimeParam_S stParam{};

        stParam.bEnable = pstOsdParam[u8Chn][OSD_PREVIEW_TIME].OSDSwitch;
        stParam.stPos.u16X = pstOsdParam[u8Chn][OSD_PREVIEW_TIME].Rect.X * 10000 / 704;
        stParam.stPos.u16Y = pstOsdParam[u8Chn][OSD_PREVIEW_TIME].Rect.Y * 10000 / 576;

        if (CHK_BIT(&pstOsdParam[u8Chn][OSD_PREVIEW_TIME].OSDEdge, 0))
            stParam.EdgeSet.insert(SdkCp::CLOSE_LEFT_E);
        if (CHK_BIT(&pstOsdParam[u8Chn][OSD_PREVIEW_TIME].OSDEdge, 1))
            stParam.EdgeSet.insert(SdkCp::CLOSE_TOP_E);
        if (CHK_BIT(&pstOsdParam[u8Chn][OSD_PREVIEW_TIME].OSDEdge, 2))
            stParam.EdgeSet.insert(SdkCp::CLOSE_RIGHT_E);
        if (CHK_BIT(&pstOsdParam[u8Chn][OSD_PREVIEW_TIME].OSDEdge, 3))
            stParam.EdgeSet.insert(SdkCp::CLOSE_BOTTOM_E);

        if (TIME_MODE_24_HHMMSS == pstSysGenParam->TimeMode)
            stParam.eTimeFormat = SdkCp::HOUR_24_E;
        else if (TIME_MODE_12_HHMMSS == pstSysGenParam->TimeMode)
            stParam.eTimeFormat = SdkCp::HOUR_12_E;
        else
            CDEBUG(DBG_COLOR_RED, "[CH%d] Not match TimeMode = %d", u8Chn + 1, pstSysGenParam->TimeMode);

        if (0 == pstSysGenParam->DateMode)
            stParam.eDateFormat = SdkCp::MONTH_DAY_YEAR_E;
        else if (1 == pstSysGenParam->DateMode)
            stParam.eDateFormat = SdkCp::YEAR_MONTH_DAY_E;
        else if (2 == pstSysGenParam->DateMode)
            stParam.eDateFormat = SdkCp::DAY_MONTH_YEAR_E;
        else
            CDEBUG(DBG_COLOR_RED, "[CH%d] Not match DateMode = %d", u8Chn + 1, pstSysGenParam->DateMode);

        SdkCp::SetParam(u8Chn, SdkCp::OSD_TIME_PARAM_E, &stParam, bBlockWait);
    }
    else if (u32Type == IpcSysJsonPara::TYPE_RECORD_COLOR)
    {
        const IpcSysJsonPara::ColorParam_t *pstColor = NULL;
        GetStructPtrM(pstColor, IpcSysJsonPara::ColorParam_t, IpcSysJsonPara::TYPE_RECORD_COLOR);
        if (pParam)
        {
            pstColor = (const IpcSysJsonPara::ColorParam_t *)pParam;
        }

#ifdef __PLATFORM_NT9853X__
        if (u8Chn == 0)
#endif
        {
            SdkCp::ImgColorParam_S stParam{};

            stParam.u8Hue = pstColor[u8Chn].Hue;
            stParam.u8Brightness = pstColor[u8Chn].Bright;
            stParam.u8Contrast = pstColor[u8Chn].Contrast;
            stParam.u8Saturation = pstColor[u8Chn].Saturation;
            stParam.u8Sharpness = pstColor[u8Chn].Sharpness;

            SdkCp::SetParam(u8Chn, SdkCp::IMG_COLOR_PARAM_E, &stParam);
        }
    }
    else if (u32Type == IpcSysJsonPara::TYPE_SYSTEM_CAMERA)
    {
        const IpcSysJsonPara::MainStreamParam_t *pstMainStreamEffect = NULL;
        GetStructPtrM(pstMainStreamEffect, IpcSysJsonPara::MainStreamParam_t,
                      MediaManage::Instance()->GetAlarmStreamState() ? IpcSysJsonPara::TYPE_STREAM_ALARM
                                                                     : IpcSysJsonPara::TYPE_STREAM_MAIN);
        const IpcSysJsonPara::CameraParam_t *pstCamera = NULL;
        GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
        if (pParam)
        {
            pstCamera = (const IpcSysJsonPara::CameraParam_t *)pParam;
        }

        
#ifdef __PLATFORM_NT9853X__
        if (u8Chn == 0)
#endif
        {
            Size_t stSensorSize = SensorManage::Instance()->GetSensorSize(u8Chn);
            Rect_t stSensorCrop = SensorManage::Instance()->GetSensorCrop(u8Chn);

            SdkCp::MediaInputParam_S stParam{};

            stParam.stSensorSize.u16Width = stSensorSize.w;
            stParam.stSensorSize.u16Height = stSensorSize.h;

            stParam.stCrop.u16X = stSensorCrop.X;
            stParam.stCrop.u16Y = stSensorCrop.Y;
            stParam.stCrop.u16Width = stSensorCrop.Width;
            stParam.stCrop.u16Height = stSensorCrop.Height;

#ifdef __PLATFORM_NT9853X__
            
            if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable)
            {
                stParam.stFishEyeCrop.bEnable = true;
                stParam.stFishEyeCrop.u16X = 1767;
                stParam.stFishEyeCrop.u16Y = 1767;
                stParam.stFishEyeCrop.u16Radius = 1640;
            }
            else if (pIpcJParmManage().getFuncSwitch()->DoorBellFlag)
            {
                stParam.stFishEyeCrop.bEnable = true;
                stParam.stFishEyeCrop.u16X = 1919;
                stParam.stFishEyeCrop.u16Y = 1079;
                stParam.stFishEyeCrop.u16Radius = 1600;
            }
#endif

            tvsystem_t eFormat = TS_PAL;
            if ((pstCamera[u8Chn].FlickerCtrl == 1) ||
                (((pstCamera[u8Chn].FlickerCtrl == 2) || (pstCamera[u8Chn].FlickerCtrl == 4)) &&
                 ((pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_HD_PRO_NORMAL) ||
                  (pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_BNI))))
            {
                eFormat = TS_NTSC;
            }

            stParam.u8SensorFps = MediaManage::GetStreamMaxFps(u8Chn, MENC_TYPE_BIGSTREAM, eFormat,
                                                               (Resolution_E)pstMainStreamEffect[u8Chn].Resolution);

            SdkCp::SetParam(u8Chn, SdkCp::MEDIA_INPUT_PARAM_E, &stParam);
        }

        
#ifdef __PLATFORM_NT9853X__
        if (u8Chn == 0)
#endif
        {
            SdkCp::EvParam_S stParam{};

            stParam.bHdrEnable = pstCamera[u8Chn].DwdrMode;
            stParam.u8HdrLevel = pstCamera[u8Chn].DwdrStrength;
            stParam.bHlcEnable = pstCamera[u8Chn].HLCSwitch;
            stParam.u8HlcLevel = pstCamera[u8Chn].HLCStrength;
            stParam.bBlcEnable = pstCamera[u8Chn].BackLightSwitch;
            stParam.u8BlcLevel = pstCamera[u8Chn].BackLightLevelBp;

            if (pstCamera[u8Chn].BackLightZone == 0)
                stParam.u8BlcArea = 0;
            else if (pstCamera[u8Chn].BackLightZone == 1)
                stParam.u8BlcArea = 2;
            else if (pstCamera[u8Chn].BackLightZone == 2)
                stParam.u8BlcArea = 1;
            else if (pstCamera[u8Chn].BackLightZone == 3)
                stParam.u8BlcArea = 3;
            else if (pstCamera[u8Chn].BackLightZone == 4)
                stParam.u8BlcArea = 4;

            SdkCp::SetParam(u8Chn, SdkCp::EV_PARAM_E, &stParam);
        }

        
#ifdef __PLATFORM_NT9853X__
        if (u8Chn == 0)
#endif
        {
            SdkCp::WbParam_S stParam{};

            stParam.u8Mode = pstCamera[u8Chn].WBMode;
            stParam.u8Red = pstCamera[u8Chn].Rgain;
            stParam.u8Green = pstCamera[u8Chn].Ggain;
            stParam.u8Blue = pstCamera[u8Chn].Bgain;

            SdkCp::SetParam(u8Chn, SdkCp::WB_PARAM_E, &stParam);
        }

        
#ifdef __PLATFORM_NT9853X__
        if (u8Chn == 0)
#endif
        {
            SdkCp::Denoise3Param_S stParam{};

            stParam.u8Mode = pstCamera[u8Chn].R3dnrMode;

            if (pstCamera[u8Chn].R3dnrMode == 2)
                stParam.u8Level = pstCamera[u8Chn].R3dnrThreshTarget;

            SdkCp::SetParam(u8Chn, SdkCp::DENOISE3_PARAM_E, &stParam);
        }

        
#ifdef __PLATFORM_NT9853X__
        if (u8Chn == 0)
#endif
        {
            SdkCp::ShutterParam_S stParam{};
            stParam.bPreventOverExposure = pstCamera[u8Chn].AntiOverEXPEnable;
            stParam.u8Mode = pstCamera[u8Chn].ShutterMode;

            if (pIpcJParmManage().getFuncSwitch()->SupportPIRIS &&
                ((pstCamera[u8Chn].ShutterMode == 0) || (pstCamera[u8Chn].ShutterMode == 3)))
            {
                stParam.u32MinExposureTime = ExposureTime[pstCamera[u8Chn].ShutterSpeedMin];
                stParam.u32MaxExposureTime = ExposureTime[pstCamera[u8Chn].ShutterSpeedMax];
            }
            else
            {
                stParam.u32MinExposureTime = ExposureTime[pstCamera[u8Chn].ShutterSpeed];
                stParam.u32MaxExposureTime = ExposureTime[pstCamera[u8Chn].ShutterSpeed];
            }

            SdkCp::SetParam(u8Chn, SdkCp::SHUTTER_PARAM_E, &stParam);
        }

        
#ifdef __PLATFORM_NT9853X__
        if (u8Chn == 0)
#endif
        {
            SdkCp::DefogParam_S stParam{};
            stParam.u8Mode = pstCamera[u8Chn].DefogMode;
            stParam.u8Level = pstCamera[u8Chn].DefogStrength;
            SdkCp::SetParam(u8Chn, SdkCp::DEFOG_PARAM_E, &stParam);
        }

        
#ifdef __PLATFORM_NT9853X__
        if (u8Chn == 0)
#endif
        {
            SdkCp::FrequencyParam_S stParam{};
            stParam.bFlickerEnable = (pstCamera[u8Chn].ShutterSpeed == Shutter_Speed_flickerless) ? true : false;

            if ((pstCamera[u8Chn].FlickerCtrl == 1) ||
                (((pstCamera[u8Chn].FlickerCtrl == 2) || (pstCamera[u8Chn].FlickerCtrl == 4)) &&
                 ((pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_HD_PRO_NORMAL) ||
                  (pIpcJParmManage().getFuncSwitch()->IECustomer == CUSTOMER_BNI))))
            {
                stParam.eVideoFormat = SdkCp::NTSC_E;
            }
            else
            {
                stParam.eVideoFormat = SdkCp::PAL_E;
            }

            SdkCp::SetParam(u8Chn, SdkCp::FREQUENCY_PARAM_E, &stParam);
        }

        
        {
            SdkCp::RotateParam_S stParam{};

            stParam.bHorizontalFlip = pstCamera[u8Chn].Mirror;
            stParam.bVerticalFlip = pstCamera[u8Chn].Flip;

            if (pstCamera[u8Chn].Rotate == 0)
                stParam.eRotate = SdkCp::ROTATE_0_E;
            else if (pstCamera[u8Chn].Rotate == 1)
                stParam.eRotate = SdkCp::ROTATE_90_E;
            else if (pstCamera[u8Chn].Rotate == 2)
                stParam.eRotate = SdkCp::ROTATE_180_E;
            else if (pstCamera[u8Chn].Rotate == 3)
                stParam.eRotate = SdkCp::ROTATE_270_E;
            else
                CDEBUG(DBG_COLOR_RED, "[CH%d] Not match Rotate = %d", u8Chn + 1, pstCamera[u8Chn].Rotate);

            SdkCp::SetParam(u8Chn, SdkCp::ROTATE_PARAM_E, &stParam, bBlockWait);
        }
    }
#ifdef __PLATFORM_NT9853X__
    else if (u32Type == IpcSysJsonPara::TYPE_FISHEYE_SET)
    {
        
        if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable ||
            pIpcJParmManage().getFuncSwitch()->DoorBellFlag)
        {
            const IpcSysJsonPara::FishEyeParam_t *pstFishEyeParam = NULL;
            GetStructPtrM(pstFishEyeParam, IpcSysJsonPara::FishEyeParam_t, IpcSysJsonPara::TYPE_FISHEYE_SET);
            if (pParam)
            {
                pstFishEyeParam = (const IpcSysJsonPara::FishEyeParam_t *)pParam;
            }

            SdkCp::FishEyeHwDecodeParam_S stParam{};
            stParam.bEnable = (pstFishEyeParam->HwDecodeEnable && pstFishEyeParam->DisplayMode) ? true : false;
            stParam.eMountType = (SdkCp::FishEyeMountType_E)pstFishEyeParam->MountType;

            if (pstFishEyeParam->DisplayMode)
                stParam.eDisplayMode = (SdkCp::FishEyeDisplayMode_E)(pstFishEyeParam->DisplayMode - 1);
            else
                stParam.eDisplayMode = (SdkCp::FishEyeDisplayMode_E)pstFishEyeParam->DisplayMode;

            SdkCp::SetParam(u8Chn, SdkCp::FISHEYE_HWDECODE_PARAM_E, &stParam, bBlockWait);
        }
    }
#endif
    else if (u32Type == IpcSysJsonPara::TYPE_STREAM_MAIN)
    {
        const IpcSysJsonPara::MainStreamParam_t *pstMainStream = NULL;
        GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);
        if (pParam)
        {
            pstMainStream = (const IpcSysJsonPara::MainStreamParam_t *)pParam;
        }

#ifdef _SUPPORT_STREAM_THUMBNAIL_
        const IpcSysJsonPara::RecGeneralParam_t *pstRecGenParam = NULL;
        GetStructPtrM(pstRecGenParam, IpcSysJsonPara::RecGeneralParam_t, IpcSysJsonPara::TYPE_RECORD_GENERAL);
#endif

        Size_t stRes = GetImageSize((Resolution_E)pstMainStream[u8Chn].Resolution);

        SdkCp::StreamParam_S stParam{};

        stParam.bEnable = true;
        stParam.stResSize = SdkCp::ImgSize_S{(unsigned short)stRes.w, (unsigned short)stRes.h};
        stParam.u8Fps = pstMainStream[u8Chn].Fps;
        stParam.u8Gop = pstMainStream[u8Chn].IFrameInterval;
        stParam.u16Bitrate = pstMainStream[u8Chn].BitrateMode ? pstMainStream[u8Chn].CustomBitrate : MediaManage::GetMainStreamBitrate((MAIN_BitrateMode_E)pstMainStream[u8Chn].Bitrate);
        stParam.bAudio = pstMainStream[u8Chn].AudioSwitch;
#ifdef _SUPPORT_STREAM_THUMBNAIL_
        stParam.bThumbnail = (pstRecGenParam[u8Chn].RecStreamMode == 0) ? true : false;
#endif

        if (pstMainStream[u8Chn].BitrateType == 0)
            stParam.eBitrateType = SdkCp::CBR_E;
        else if (pstMainStream[u8Chn].BitrateType == 1)
        {
            stParam.eBitrateType = SdkCp::VBR_E;

            if (pstMainStream[u8Chn].VideoQuality == 0)
                stParam.eVideoQuality = SdkCp::LOWEST_QUALITY_E;
            else if (pstMainStream[u8Chn].VideoQuality == 1)
                stParam.eVideoQuality = SdkCp::LOWER_QUALITY_E;
            else if (pstMainStream[u8Chn].VideoQuality == 2)
                stParam.eVideoQuality = SdkCp::LOW_QUALITY_E;
            else if (pstMainStream[u8Chn].VideoQuality == 3)
                stParam.eVideoQuality = SdkCp::MEDIUM_QUALITY_E;
            else if (pstMainStream[u8Chn].VideoQuality == 4)
                stParam.eVideoQuality = SdkCp::HIGHER_QUALITY_E;
            else if (pstMainStream[u8Chn].VideoQuality == 5)
                stParam.eVideoQuality = SdkCp::HIGHEST_QUALITY_E;
            else
                CDEBUG(DBG_COLOR_RED, "[CH%d] Not match VideoQuality = %d", u8Chn + 1, pstMainStream[u8Chn].VideoQuality);
        }
        else
            CDEBUG(DBG_COLOR_RED, "[CH%d] Not match BitrateType = %d", u8Chn + 1, pstMainStream[u8Chn].BitrateType);

        if (pstMainStream[u8Chn].ProfileLevel == 0)
            stParam.eVideoCodeLevel = SdkCp::BASELINE_E;
        else if (pstMainStream[u8Chn].ProfileLevel == 1)
            stParam.eVideoCodeLevel = SdkCp::MAIN_PROFILE_E;
        else if (pstMainStream[u8Chn].ProfileLevel == 2)
            stParam.eVideoCodeLevel = SdkCp::HIGH_PROFILE_E;
        else
            CDEBUG(DBG_COLOR_RED, "[CH%d] Not match ProfileLevel = %d", u8Chn + 1, pstMainStream[u8Chn].ProfileLevel);

        if (pstMainStream[u8Chn].VideoType == VT_H264)
        {
            if (pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable && (pstMainStream[u8Chn].UseVideoTypePlus == 1))
                stParam.eVideoCodeType = SdkCp::H264_PLUS_E;
            else
                stParam.eVideoCodeType = SdkCp::H264_E;
        }
        else if (pstMainStream[u8Chn].VideoType == VT_H265)
        {
            if (pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable && (pstMainStream[u8Chn].UseVideoTypePlus == 1))
                stParam.eVideoCodeType = SdkCp::H265_PLUS_E;
            else
                stParam.eVideoCodeType = SdkCp::H265_E;
        }
        else if (pstMainStream[u8Chn].VideoType == VT_MJPEG)
            stParam.eVideoCodeType = SdkCp::MJPEG_E;
        else
            CDEBUG(DBG_COLOR_RED, "[CH%d] Not match VideoType = %d", u8Chn + 1, pstMainStream[u8Chn].VideoType);

        
        for (unsigned char u8Index = 0; u8Index < 8; u8Index++)
        {
            if (pstMainStream[u8Chn].RoiParam[u8Index].RoiSwitch == 0)
                continue;

            SdkCp::StreamParam_S::RoiParam_S stRoi{};
            stRoi.u8Level = pstMainStream[u8Chn].RoiParam[u8Index].ROILevel - 1;
            stRoi.u8NonFps = pstMainStream[u8Chn].RoiParam[u8Index].ROIBgFrameRate;
            stRoi.stRect = {(unsigned short)(pstMainStream[u8Chn].RoiParam[u8Index].Rect.X * 10000 / 704),
                            (unsigned short)(pstMainStream[u8Chn].RoiParam[u8Index].Rect.Y * 10000 / 576),
                            (unsigned short)(pstMainStream[u8Chn].RoiParam[u8Index].Rect.Width * 10000 / 704),
                            (unsigned short)(pstMainStream[u8Chn].RoiParam[u8Index].Rect.Height * 10000 / 576)};
            stParam.vRoiParam.push_back(stRoi);
        }

        SdkCp::SetParam(u8Chn, SdkCp::MAIN_STREAM_PARAM_E, &stParam, bBlockWait);
    }
    else if (u32Type == IpcSysJsonPara::TYPE_STREAM_SUB)
    {
        const IpcSysJsonPara::SubStreamParam_t *pstSubStream = NULL;
        GetStructPtrM(pstSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
        if (pParam)
        {
            pstSubStream = (const IpcSysJsonPara::SubStreamParam_t *)pParam;
        }

#ifdef _SUPPORT_STREAM_THUMBNAIL_
        const IpcSysJsonPara::RecGeneralParam_t *pstRecGenParam = NULL;
        GetStructPtrM(pstRecGenParam, IpcSysJsonPara::RecGeneralParam_t, IpcSysJsonPara::TYPE_RECORD_GENERAL);
#endif

        Size_t stRes = GetImageSize((Resolution_E)pstSubStream[u8Chn].Resolution);

        SdkCp::StreamParam_S stParam{};
        stParam.bEnable = true;
        stParam.stResSize = SdkCp::ImgSize_S{(unsigned short)stRes.w, (unsigned short)stRes.h};
        stParam.u8Fps = pstSubStream[u8Chn].Fps;
        stParam.u8Gop = pstSubStream[u8Chn].IFrameInterval;
        stParam.u16Bitrate = pstSubStream[u8Chn].BitrateMode ? pstSubStream[u8Chn].CustomBitrate : MediaManage::GetSubStreamBitrate((SUB_BitrateMode_E)pstSubStream[u8Chn].Bitrate);
        stParam.bAudio = pstSubStream[u8Chn].AudioSwitch;
#ifdef _SUPPORT_STREAM_THUMBNAIL_
        stParam.bThumbnail = (pstRecGenParam[u8Chn].RecStreamMode == 1) ? true : false;
#endif

        if (pstSubStream[u8Chn].BitrateType == 0)
            stParam.eBitrateType = SdkCp::CBR_E;
        else if (pstSubStream[u8Chn].BitrateType == 1)
        {
            stParam.eBitrateType = SdkCp::VBR_E;

            if (pstSubStream[u8Chn].VideoQuality == 0)
                stParam.eVideoQuality = SdkCp::LOWEST_QUALITY_E;
            else if (pstSubStream[u8Chn].VideoQuality == 1)
                stParam.eVideoQuality = SdkCp::LOWER_QUALITY_E;
            else if (pstSubStream[u8Chn].VideoQuality == 2)
                stParam.eVideoQuality = SdkCp::LOW_QUALITY_E;
            else if (pstSubStream[u8Chn].VideoQuality == 3)
                stParam.eVideoQuality = SdkCp::MEDIUM_QUALITY_E;
            else if (pstSubStream[u8Chn].VideoQuality == 4)
                stParam.eVideoQuality = SdkCp::HIGHER_QUALITY_E;
            else if (pstSubStream[u8Chn].VideoQuality == 5)
                stParam.eVideoQuality = SdkCp::HIGHEST_QUALITY_E;
            else
                CDEBUG(DBG_COLOR_RED, "[CH%d] Not match VideoQuality = %d", u8Chn + 1, pstSubStream[u8Chn].VideoQuality);
        }
        else
            CDEBUG(DBG_COLOR_RED, "[CH%d] Not match BitrateType = %d", u8Chn + 1, pstSubStream[u8Chn].BitrateType);

        if (pstSubStream[u8Chn].ProfileLevel == 0)
            stParam.eVideoCodeLevel = SdkCp::BASELINE_E;
        else if (pstSubStream[u8Chn].ProfileLevel == 1)
            stParam.eVideoCodeLevel = SdkCp::MAIN_PROFILE_E;
        else if (pstSubStream[u8Chn].ProfileLevel == 2)
            stParam.eVideoCodeLevel = SdkCp::HIGH_PROFILE_E;
        else
            CDEBUG(DBG_COLOR_RED, "[CH%d] Not match ProfileLevel = %d", u8Chn + 1, pstSubStream[u8Chn].ProfileLevel);

        if (pstSubStream[u8Chn].VideoType == VT_H264)
        {
            if (pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable && (pstSubStream[u8Chn].UseVideoTypePlus == 1))
                stParam.eVideoCodeType = SdkCp::H264_PLUS_E;
            else
                stParam.eVideoCodeType = SdkCp::H264_E;
        }
        else if (pstSubStream[u8Chn].VideoType == VT_H265)
        {
            if (pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable && (pstSubStream[u8Chn].UseVideoTypePlus == 1))
                stParam.eVideoCodeType = SdkCp::H265_PLUS_E;
            else
                stParam.eVideoCodeType = SdkCp::H265_E;
        }
        else if (pstSubStream[u8Chn].VideoType == VT_MJPEG)
            stParam.eVideoCodeType = SdkCp::MJPEG_E;
        else
            CDEBUG(DBG_COLOR_RED, "[CH%d] Not match VideoType = %d", u8Chn + 1, pstSubStream[u8Chn].VideoType);

        
        for (unsigned char u8Index = 0; u8Index < 8; u8Index++)
        {
            if (pstSubStream[u8Chn].RoiParam[u8Index].RoiSwitch == 0)
                continue;

            SdkCp::StreamParam_S::RoiParam_S stRoi{};
            stRoi.u8Level = pstSubStream[u8Chn].RoiParam[u8Index].ROILevel - 1;
            stRoi.u8NonFps = pstSubStream[u8Chn].RoiParam[u8Index].ROIBgFrameRate;
            stRoi.stRect = {(unsigned short)(pstSubStream[u8Chn].RoiParam[u8Index].Rect.X * 10000 / 704),
                            (unsigned short)(pstSubStream[u8Chn].RoiParam[u8Index].Rect.Y * 10000 / 576),
                            (unsigned short)(pstSubStream[u8Chn].RoiParam[u8Index].Rect.Width * 10000 / 704),
                            (unsigned short)(pstSubStream[u8Chn].RoiParam[u8Index].Rect.Height * 10000 / 576)};
            stParam.vRoiParam.push_back(stRoi);
        }

        SdkCp::SetParam(u8Chn, SdkCp::SUB_STREAM_PARAM_E, &stParam, bBlockWait);
    }
    else if (u32Type == IpcSysJsonPara::TYPE_STREAM_MOBILE)
    {
        if (false == MediaManage::IsChnSupportMobileStream(u8Chn))
            return;

        const IpcSysJsonPara::MobileStreamParam_t *pstMobileStream = NULL;
        GetStructPtrM(pstMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);
        if (pParam)
        {
            pstMobileStream = (const IpcSysJsonPara::MobileStreamParam_t *)pParam;
        }

        Size_t stRes = GetImageSize((Resolution_E)pstMobileStream[u8Chn].Resolution);

        SdkCp::StreamParam_S stParam{};
        stParam.bEnable = pstMobileStream[u8Chn].VideoSwtich;
        stParam.stResSize = SdkCp::ImgSize_S{(unsigned short)stRes.w, (unsigned short)stRes.h};
        stParam.u8Fps = pstMobileStream[u8Chn].Fps;
        stParam.u8Gop = pstMobileStream[u8Chn].IFrameInterval;
        stParam.u16Bitrate = pstMobileStream[u8Chn].BitrateMode ? pstMobileStream[u8Chn].CustomBitrate : MediaManage::GetSubStreamBitrate((SUB_BitrateMode_E)pstMobileStream[u8Chn].Bitrate);
        stParam.bAudio = pstMobileStream[u8Chn].AudioSwitch;

        if (pstMobileStream[u8Chn].BitrateType == 0)
            stParam.eBitrateType = SdkCp::CBR_E;
        else if (pstMobileStream[u8Chn].BitrateType == 1)
        {
            stParam.eBitrateType = SdkCp::VBR_E;

            if (pstMobileStream[u8Chn].VideoQuality == 0)
                stParam.eVideoQuality = SdkCp::LOWEST_QUALITY_E;
            else if (pstMobileStream[u8Chn].VideoQuality == 1)
                stParam.eVideoQuality = SdkCp::LOWER_QUALITY_E;
            else if (pstMobileStream[u8Chn].VideoQuality == 2)
                stParam.eVideoQuality = SdkCp::LOW_QUALITY_E;
            else if (pstMobileStream[u8Chn].VideoQuality == 3)
                stParam.eVideoQuality = SdkCp::MEDIUM_QUALITY_E;
            else if (pstMobileStream[u8Chn].VideoQuality == 4)
                stParam.eVideoQuality = SdkCp::HIGHER_QUALITY_E;
            else if (pstMobileStream[u8Chn].VideoQuality == 5)
                stParam.eVideoQuality = SdkCp::HIGHEST_QUALITY_E;
            else
                CDEBUG(DBG_COLOR_RED, "[CH%d] Not match VideoQuality = %d", u8Chn + 1, pstMobileStream[u8Chn].VideoQuality);
        }
        else
            CDEBUG(DBG_COLOR_RED, "[CH%d] Not match BitrateType = %d", u8Chn + 1, pstMobileStream[u8Chn].BitrateType);

        if (pstMobileStream[u8Chn].ProfileLevel == 0)
            stParam.eVideoCodeLevel = SdkCp::BASELINE_E;
        else if (pstMobileStream[u8Chn].ProfileLevel == 1)
            stParam.eVideoCodeLevel = SdkCp::MAIN_PROFILE_E;
        else if (pstMobileStream[u8Chn].ProfileLevel == 2)
            stParam.eVideoCodeLevel = SdkCp::HIGH_PROFILE_E;
        else
            CDEBUG(DBG_COLOR_RED, "[CH%d] Not match ProfileLevel = %d", u8Chn + 1, pstMobileStream[u8Chn].ProfileLevel);

        if (pstMobileStream[u8Chn].VideoType == VT_H264)
        {
            if (pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable && (pstMobileStream[u8Chn].UseVideoTypePlus == 1))
                stParam.eVideoCodeType = SdkCp::H264_PLUS_E;
            else
                stParam.eVideoCodeType = SdkCp::H264_E;
        }
        else if (pstMobileStream[u8Chn].VideoType == VT_H265)
        {
            if (pIpcJParmManage().getFuncSwitch()->VirtualIFrameEnable && (pstMobileStream[u8Chn].UseVideoTypePlus == 1))
                stParam.eVideoCodeType = SdkCp::H265_PLUS_E;
            else
                stParam.eVideoCodeType = SdkCp::H265_E;
        }
        else if (pstMobileStream[u8Chn].VideoType == VT_MJPEG)
            stParam.eVideoCodeType = SdkCp::MJPEG_E;
        else
            CDEBUG(DBG_COLOR_RED, "[CH%d] Not match VideoType = %d", u8Chn + 1, pstMobileStream[u8Chn].VideoType);

        
        for (unsigned char u8Index = 0; u8Index < 8; u8Index++)
        {
            if (pstMobileStream[u8Chn].RoiParam[u8Index].RoiSwitch == 0)
                continue;

            SdkCp::StreamParam_S::RoiParam_S stRoi{};
            stRoi.u8Level = pstMobileStream[u8Chn].RoiParam[u8Index].ROILevel - 1;
            stRoi.u8NonFps = pstMobileStream[u8Chn].RoiParam[u8Index].ROIBgFrameRate;
            stRoi.stRect = {(unsigned short)(pstMobileStream[u8Chn].RoiParam[u8Index].Rect.X * 10000 / 704),
                            (unsigned short)(pstMobileStream[u8Chn].RoiParam[u8Index].Rect.Y * 10000 / 576),
                            (unsigned short)(pstMobileStream[u8Chn].RoiParam[u8Index].Rect.Width * 10000 / 704),
                            (unsigned short)(pstMobileStream[u8Chn].RoiParam[u8Index].Rect.Height * 10000 / 576)};
            stParam.vRoiParam.push_back(stRoi);
        }

        SdkCp::SetParam(u8Chn, SdkCp::MOBILE_STREAM_PARAM_E, &stParam, bBlockWait);
    }
    else if (u32Type == IpcSysJsonPara::TYPE_LIVE_OSD)
    {
        const IpcSysJsonPara::SysGeneralParam_t *pstSysGenParam = NULL;
        GetStructPtrM(pstSysGenParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
        const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
        GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
        if (pParam)
        {
            pstOsdParam = (const IpcSysJsonPara::OSDParam_t(*)[MAX_OSD_NUM])pParam;
        }

        
        {
            SdkCp::OsdTimeParam_S stParam{};

            stParam.bEnable = pstOsdParam[u8Chn][OSD_PREVIEW_TIME].OSDSwitch;
            stParam.stPos.u16X = pstOsdParam[u8Chn][OSD_PREVIEW_TIME].Rect.X * 10000 / 704;
            stParam.stPos.u16Y = pstOsdParam[u8Chn][OSD_PREVIEW_TIME].Rect.Y * 10000 / 576;

            if (CHK_BIT(&pstOsdParam[u8Chn][OSD_PREVIEW_TIME].OSDEdge, 0))
                stParam.EdgeSet.insert(SdkCp::CLOSE_LEFT_E);
            if (CHK_BIT(&pstOsdParam[u8Chn][OSD_PREVIEW_TIME].OSDEdge, 1))
                stParam.EdgeSet.insert(SdkCp::CLOSE_TOP_E);
            if (CHK_BIT(&pstOsdParam[u8Chn][OSD_PREVIEW_TIME].OSDEdge, 2))
                stParam.EdgeSet.insert(SdkCp::CLOSE_RIGHT_E);
            if (CHK_BIT(&pstOsdParam[u8Chn][OSD_PREVIEW_TIME].OSDEdge, 3))
                stParam.EdgeSet.insert(SdkCp::CLOSE_BOTTOM_E);

            if (0 == pstSysGenParam->TimeMode)
                stParam.eTimeFormat = SdkCp::HOUR_24_E;
            else if (1 == pstSysGenParam->TimeMode)
                stParam.eTimeFormat = SdkCp::HOUR_12_E;
            else
                CDEBUG(DBG_COLOR_RED, "[CH%d] Not match TimeMode = %d", u8Chn + 1, pstSysGenParam->TimeMode);

            if (0 == pstSysGenParam->DateMode)
                stParam.eDateFormat = SdkCp::MONTH_DAY_YEAR_E;
            else if (1 == pstSysGenParam->DateMode)
                stParam.eDateFormat = SdkCp::YEAR_MONTH_DAY_E;
            else if (2 == pstSysGenParam->DateMode)
                stParam.eDateFormat = SdkCp::DAY_MONTH_YEAR_E;
            else
                CDEBUG(DBG_COLOR_RED, "[CH%d] Not match DateMode = %d", u8Chn + 1, pstSysGenParam->DateMode);

            SdkCp::SetParam(u8Chn, SdkCp::OSD_TIME_PARAM_E, &stParam, bBlockWait);
        }

        
        {
            SdkCp::OsdChnNameParam_S stParam{};

            stParam.bEnable = pstOsdParam[u8Chn][OSD_CHN_NAME].OSDSwitch;
            stParam.stPos.u16X = pstOsdParam[u8Chn][OSD_CHN_NAME].Rect.X * 10000 / 704;
            stParam.stPos.u16Y = pstOsdParam[u8Chn][OSD_CHN_NAME].Rect.Y * 10000 / 576;
            stParam.sName = pstOsdParam[u8Chn][OSD_CHN_NAME].Content;

            if (CHK_BIT(&pstOsdParam[u8Chn][OSD_CHN_NAME].OSDEdge, 0))
                stParam.EdgeSet.insert(SdkCp::CLOSE_LEFT_E);
            if (CHK_BIT(&pstOsdParam[u8Chn][OSD_CHN_NAME].OSDEdge, 1))
                stParam.EdgeSet.insert(SdkCp::CLOSE_TOP_E);
            if (CHK_BIT(&pstOsdParam[u8Chn][OSD_CHN_NAME].OSDEdge, 2))
                stParam.EdgeSet.insert(SdkCp::CLOSE_RIGHT_E);
            if (CHK_BIT(&pstOsdParam[u8Chn][OSD_CHN_NAME].OSDEdge, 3))
                stParam.EdgeSet.insert(SdkCp::CLOSE_BOTTOM_E);

            SdkCp::SetParam(u8Chn, SdkCp::OSD_CHNNAME_PARAM_E, &stParam, bBlockWait);
        }

        
#ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_CC) ||
            CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_CD) ||
            CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_QD))
        {
            SdkCp::OsdAlarmParam_S stParam{};

            
#ifdef _SUPPORT_PIC_PRIVACY_
            if (pIpcJParmManage().getFuncSwitch()->SupportInprivateMode && pstOsdParam[u8Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch)
            {
                stParam.bEnable = false;
            }
            else
#endif
            {
                stParam.bEnable = pstOsdParam[u8Chn][OSD_CHN_ALARM].OSDSwitch;
            }

            stParam.stPos.u16X = pstOsdParam[u8Chn][OSD_CHN_ALARM].Rect.X * 10000 / 704;
            stParam.stPos.u16Y = pstOsdParam[u8Chn][OSD_CHN_ALARM].Rect.Y * 10000 / 576;

            if (CHK_BIT(&pstOsdParam[u8Chn][OSD_CHN_ALARM].OSDEdge, 0))
                stParam.EdgeSet.insert(SdkCp::CLOSE_LEFT_E);
            if (CHK_BIT(&pstOsdParam[u8Chn][OSD_CHN_ALARM].OSDEdge, 1))
                stParam.EdgeSet.insert(SdkCp::CLOSE_TOP_E);
            if (CHK_BIT(&pstOsdParam[u8Chn][OSD_CHN_ALARM].OSDEdge, 2))
                stParam.EdgeSet.insert(SdkCp::CLOSE_RIGHT_E);
            if (CHK_BIT(&pstOsdParam[u8Chn][OSD_CHN_ALARM].OSDEdge, 3))
                stParam.EdgeSet.insert(SdkCp::CLOSE_BOTTOM_E);

            if (stParam.bEnable)
            {
                if (stParam.sMaxLenText.empty() && CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_QD))
                {
                    const IpcSysJsonPara::CDQDParam_t *pstQdParam = NULL;
                    GetStructPtrM(pstQdParam, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDQUE);

                    if (pstQdParam[u8Chn].ChnSwitch && pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_QD, u8Chn))
                        stParam.sMaxLenText = "In Queue: 0000 Service time: 0000";
                }
                if (stParam.sMaxLenText.empty() && CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_CC))
                {
                    const IpcSysJsonPara::PDFDCCParam_t *pstCcParam = NULL;
                    GetStructPtrM(pstCcParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_CC);

                    if (pstCcParam[u8Chn].ChnSwitch && pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_CC, u8Chn))
                        stParam.sMaxLenText = "In:0000 Out:0000 Total:0000";
                }
                if (stParam.sMaxLenText.empty() && CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_CD))
                {
                    const IpcSysJsonPara::CDQDParam_t *pstCdParam = NULL;
                    GetStructPtrM(pstCdParam, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDAREA);

                    if (pstCdParam[u8Chn].ChnSwitch && pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_CD, u8Chn))
                        stParam.sMaxLenText = "Inside: 0000 Available: 0000";
                }
            }

            SdkCp::SetParam(u8Chn, SdkCp::OSD_ALARM_PARAM_E, &stParam, bBlockWait);
        }
#endif

        
#ifdef _SUPPORT_PIC_PRIVACY_
        if (pIpcJParmManage().getFuncSwitch()->SupportInprivateMode)
        {
            SdkCp::OsdPrivacyParam_S stParam{};
            stParam.bEnable = pstOsdParam[u8Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch;
            SdkCp::SetParam(u8Chn, SdkCp::OSD_PRIVACY_PARAM_E, &stParam, bBlockWait);
        }
#endif
    }
    else if (u32Type == IpcSysJsonPara::TYPE_LIVE_COVER)
    {
        
#ifdef _SUPPORT_PIC_PRIVACY_
        if (pIpcJParmManage().getFuncSwitch()->SupportInprivateMode)
        {
            const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
            GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
            if (pstOsdParam[u8Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch)
            {
                SdkCp::OsdCoverParam_S stParam{};
                stParam.vRect.push_back({0, 0, 10000, 10000});
                SdkCp::SetParam(u8Chn, SdkCp::OSD_COVER_PARAM_E, &stParam, bBlockWait);

                return;
            }
            else if (false == MediaManage::IsChnSupportCover(u8Chn))
            {
                
                SdkCp::OsdCoverParam_S stParam{};
                SdkCp::SetParam(u8Chn, SdkCp::OSD_COVER_PARAM_E, &stParam, bBlockWait);
            }
        }
#endif

        if (false == MediaManage::IsChnSupportCover(u8Chn))
        {
            return;
        }

        const IpcSysJsonPara::CoverParam_t(*pstCover)[MAX_COVER_NUM] = NULL;
        GetStructPtrArrayM(pstCover, IpcSysJsonPara::CoverParam_t, IpcSysJsonPara::TYPE_LIVE_COVER, MAX_COVER_NUM);
        if (pParam)
        {
            pstCover = (const IpcSysJsonPara::CoverParam_t(*)[MAX_COVER_NUM])pParam;
        }

        SdkCp::OsdCoverParam_S stParam{};

        for (unsigned char u8Index = 0; u8Index < MAX_COVER_NUM; u8Index++)
        {
            if (pstCover[u8Chn][u8Index].CoverEnable && pstCover[u8Chn][u8Index].CoverSwitch)
            {
                stParam.vRect.push_back({(unsigned short)(pstCover[u8Chn][u8Index].Rect.X * 10000 / 704),
                                         (unsigned short)(pstCover[u8Chn][u8Index].Rect.Y * 10000 / 576),
                                         (unsigned short)(pstCover[u8Chn][u8Index].Rect.Width * 10000 / 704),
                                         (unsigned short)(pstCover[u8Chn][u8Index].Rect.Height * 10000 / 576)});
            }
        }

        SdkCp::SetParam(u8Chn, SdkCp::OSD_COVER_PARAM_E, &stParam, bBlockWait);
    }
    else if (u32Type == IpcSysJsonPara::TYPE_RECORD_VOLUME)
    {
        const IpcSysJsonPara::VolumeParam_t *pstVolumeParam = NULL;
        GetStructPtrM(pstVolumeParam, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
        if (pParam)
        {
            pstVolumeParam = (const IpcSysJsonPara::VolumeParam_t *)pParam;
        }

        
        {
            SdkCp::AudioInParam_S stParam{};

            stParam.u8Volume = pstVolumeParam->MicInVolume * 10;
            stParam.bMicIn = pstVolumeParam->AudioIn ? false : true;

            if (pstVolumeParam->Audiotype == AT_G711A)
                stParam.eEncodeType = SdkCp::G711A_E;
            else if (pstVolumeParam->Audiotype == AT_G711U)
                stParam.eEncodeType = SdkCp::G711U_E;
            else if (pstVolumeParam->Audiotype == AT_ADPCM)
                stParam.eEncodeType = SdkCp::PCM_E;
            else
                CDEBUG(DBG_COLOR_RED, "Not match Audiotype = %d", pstVolumeParam->Audiotype);

            SdkCp::SetParam(0, SdkCp::AUDIO_IN_PARAM_E, &stParam, bBlockWait);
        }

        
        
        if (AudioPlayUser::USER_VOICE_PROMPTS_E != AudioPlayUser::Instance()->GetAudioPlayUser())
        {
            SdkCp::AudioOutParam_S stParam{};

            int s32SirenStatus = LightSiren_Manager::Instance()->remote_check_siren_status();
            if (CHK_BIT_UNINT(&s32SirenStatus, LightSiren_Manager::LSM_MAX))
                stParam.u8Volume = pstVolumeParam->LineOutVolume * 10;
            else
                stParam.u8Volume = pstVolumeParam->SirenVolume * 10;

            SdkCp::SetParam(0, SdkCp::AUDIO_OUT_PARAM_E, &stParam, bBlockWait);
        }
    }
#ifdef _SUPPORT_AUDIODETECTION_
    else if (u32Type == IpcSysJsonPara::TYPE_SOUND_DETECTION)
    {
        if (pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
        {
            const IpcSysJsonPara::SoundDetectionParam_t *pstAsdParam = NULL;
            GetStructPtrM(pstAsdParam, IpcSysJsonPara::SoundDetectionParam_t, IpcSysJsonPara::TYPE_SOUND_DETECTION);
            if (pParam)
            {
                pstAsdParam = (const IpcSysJsonPara::SoundDetectionParam_t *)pParam;
            }

            SdkCp::AsdParam_S stParam{};

            stParam.bEnable = pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_SOUND, 0) ? pstAsdParam->AudioAlarmSwitch : false;
            stParam.stRise.bEnable = pstAsdParam->RiseSwitch;
            stParam.stRise.u8Intensity = pstAsdParam->SoundIntensity;
            stParam.stRise.u8Sensitivity = pstAsdParam->RiseSensitivity;
            stParam.stDecline.bEnable = pstAsdParam->DeclineSwitch;
            stParam.stDecline.u8Sensitivity = pstAsdParam->DeclineSensitivity;

            
#ifdef _SUPPORT_PIC_PRIVACY_
            if (pIpcJParmManage().getFuncSwitch()->SupportInprivateMode)
            {
                const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
                GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
                if (pstOsdParam[u8Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch)
                    stParam.bEnable = false;
            }
#endif

            SdkCp::SetParam(0, SdkCp::ASD_PARAM_E, &stParam, bBlockWait);
        }
    }
    else if (u32Type == IpcSysJsonPara::TYPE_ALARM_RSD)
    {
        if (pIpcJParmManage().getFuncSwitch()->SupportRSD)
        {
            const IpcSysJsonPara::RSDParam_t *pstRsdParam = NULL;
            GetStructPtrM(pstRsdParam, IpcSysJsonPara::RSDParam_t, IpcSysJsonPara::TYPE_ALARM_RSD);
            if (pParam)
            {
                pstRsdParam = (const IpcSysJsonPara::RSDParam_t *)pParam;
            }

            SdkCp::RsdParam_S stParam{};
            stParam.u8Sensitivity = pstRsdParam->Sensitive;
            stParam.bEnable = pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_RSD, 0) ? pstRsdParam->ChnSwitch : false;

            
#ifdef _SUPPORT_PIC_PRIVACY_
            if (pIpcJParmManage().getFuncSwitch()->SupportInprivateMode)
            {
                const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
                GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
                if (pstOsdParam[u8Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch)
                    stParam.bEnable = false;
            }
#endif

            if (CHK_BIT(&pstRsdParam->DetectType, 0))
                stParam.ObjTypes.insert(SdkCp::BABY_CRYING_E);
            if (CHK_BIT(&pstRsdParam->DetectType, 1))
                stParam.ObjTypes.insert(SdkCp::DOG_BARKING_E);
            if (CHK_BIT(&pstRsdParam->DetectType, 2))
                stParam.ObjTypes.insert(SdkCp::GUNSHOT_E);

            SdkCp::SetParam(0, SdkCp::RSD_PARAM_E, &stParam, bBlockWait);
        }
    }
#endif
#ifdef _SUPPORT_INT_V3_
    else if (u32Type == IpcSysJsonPara::TYPE_ALARM_PIR_MOTION)
    {
        if (pIpcJParmManage().getFuncSwitch()->PirEnable)
        {
            const IpcSysJsonPara::MotionPirParam_t *pstPirParam = NULL;
            GetStructPtrM(pstPirParam, IpcSysJsonPara::MotionPirParam_t, IpcSysJsonPara::TYPE_ALARM_PIR_MOTION);
            if (pParam)
            {
                pstPirParam = (const IpcSysJsonPara::MotionPirParam_t *)pParam;
            }

            SdkCp::PirParam_S stParam{};
            stParam.bEnable = pstPirParam[u8Chn].MotionPirSwitch;
            stParam.u8Sensitivity = 7 - pstPirParam[u8Chn].Sensitivity;
            rs_memcpy_s(stParam.u8Region, sizeof(stParam.u8Region),
                        pstPirParam[u8Chn].RegionSetting, sizeof(pstPirParam[u8Chn].RegionSetting));

            SdkCp::SetParam(u8Chn, SdkCp::PIR_PARAM_E, &stParam, bBlockWait);
        }
    }
    else if (u32Type == IpcSysJsonPara::TYPE_ALARM_MOTION)
    {
        const IpcSysJsonPara::MotionParam_t *pstMdParam = NULL;
        GetStructPtrM(pstMdParam, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);
        if (pParam)
        {
            pstMdParam = (const IpcSysJsonPara::MotionParam_t *)pParam;
        }

        // motion
        if (CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_MD))
        {
            SdkCp::MdParam_S stParam{};
            stParam.u8Sensitivity = 7 - pstMdParam[u8Chn].Sensitivity;
            rs_memcpy_s(stParam.u8Region, sizeof(stParam.u8Region),
                        pstMdParam[u8Chn].RegionSetting, sizeof(pstMdParam[u8Chn].RegionSetting));
            stParam.bEnable = (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_MOTION, u8Chn) &&
                               pstMdParam[u8Chn].MotionSwitch &&
                               ((false == CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_SMD)) ||
                                (pstMdParam[u8Chn].SMDswitch == 0)))
                                  ? true
                                  : false;

            SdkCp::SetParam(u8Chn, SdkCp::MD_PARAM_E, &stParam, bBlockWait);
        }

        // smd
        if (CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_SMD))
        {
            SdkCp::SmdParam_S stParam{};

            stParam.u8Sensitivity = 7 - pstMdParam[u8Chn].Sensitivity;
            rs_memcpy_s(stParam.u8Region, sizeof(stParam.u8Region),
                        pstMdParam[u8Chn].RegionSetting, sizeof(pstMdParam[u8Chn].RegionSetting));
            stParam.bEnable = (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_MOTION, u8Chn) &&
                               pstMdParam[u8Chn].MotionSwitch && pstMdParam[u8Chn].SMDswitch)
                                  ? true
                                  : false;

            if (CHK_BIT(&pstMdParam[u8Chn].TargetType, 0))
                stParam.ObjTypes.insert(SdkCp::PERSON_E);
            if (CHK_BIT(&pstMdParam[u8Chn].TargetType, 1))
                stParam.ObjTypes.insert(SdkCp::VEHICLE_E);

            SdkCp::SetParam(u8Chn, SdkCp::SMD_PARAM_E, &stParam, bBlockWait);
        }
    }
    else if (u32Type == IpcSysJsonPara::TYPE_ALARM_OD)
    {
        if (CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_OD))
        {
            const IpcSysJsonPara::ODParam_t *pstVtParam = NULL;
            GetStructPtrM(pstVtParam, IpcSysJsonPara::ODParam_t, IpcSysJsonPara::TYPE_ALARM_OD);
            if (pParam)
            {
                pstVtParam = (const IpcSysJsonPara::ODParam_t *)pParam;
            }

            SdkCp::VtParam_S stParam{};
            stParam.bEnable = pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_OD, u8Chn) ? pstVtParam[u8Chn].ODSwitch : false;
            stParam.u8Sensitivity = pstVtParam[u8Chn].Sensitivity;

            
#ifdef _SUPPORT_PIC_PRIVACY_
            if (pIpcJParmManage().getFuncSwitch()->SupportInprivateMode)
            {
                const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
                GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
                if (pstOsdParam[u8Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch)
                    stParam.bEnable = false;
            }
#endif

            SdkCp::SetParam(u8Chn, SdkCp::VT_PARAM_E, &stParam, bBlockWait);
        }
    }
    else if (u32Type == IpcSysJsonPara::TYPE_ALARM_PEA_LINE)
    {
        if (CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_LCD))
        {
            const IpcSysJsonPara::PerimeterLineParam_t *pstLcdParam = NULL;
            GetStructPtrM(pstLcdParam, IpcSysJsonPara::PerimeterLineParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_LINE);
            if (pParam)
            {
                pstLcdParam = (const IpcSysJsonPara::PerimeterLineParam_t *)pParam;
            }

            SdkCp::LcdParam_S stParam{};

            stParam.bEnable = pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_LCD, u8Chn) ? pstLcdParam[u8Chn].ChnSwitch : false;
            stParam.u8Sensitivity = pstLcdParam[u8Chn].Sensitive;
            stParam.u8Validity = pstLcdParam[u8Chn].TargetValidity;
            stParam.u16MinPixels = pstLcdParam[u8Chn].MinPixel;
            stParam.u16MaxPixels = pstLcdParam[u8Chn].MaxPixel;
            stParam.bRuleDraw = pstLcdParam[u8Chn].DrawLineEnable;
            stParam.bResultDraw = pstLcdParam[u8Chn].IVALines;

            if (pstLcdParam[u8Chn].CheckPdVd == 0)
            {
                stParam.ObjTypes.insert(SdkCp::MOTION_E);
            }
            else
            {
                if (CHK_BIT(&pstLcdParam[u8Chn].CheckPdVd, 0))
                    stParam.ObjTypes.insert(SdkCp::PERSON_E);
                if (CHK_BIT(&pstLcdParam[u8Chn].CheckPdVd, 1))
                    stParam.ObjTypes.insert(SdkCp::MOTOR_VEHICLE_E);
                if (CHK_BIT(&pstLcdParam[u8Chn].CheckPdVd, 2))
                    stParam.ObjTypes.insert(SdkCp::NON_MOTOR_VEHICLE_E);
            }

            for (int i = 0; i < 4; i++)
            {
                if (!CHK_BIT(&pstLcdParam[u8Chn].RuleSwitch, i))
                    continue;

                SdkCp::LcdParam_S::RuleParam_S stRule;

                if (!CHK_BIT(&pstLcdParam[u8Chn].RuleType, i * 2) && CHK_BIT(&pstLcdParam[u8Chn].RuleType, i * 2 + 1))
                    stRule.eDirectionType = SdkCp::TWO_WAY_E;
                else if (CHK_BIT(&pstLcdParam[u8Chn].RuleType, i * 2) && !CHK_BIT(&pstLcdParam[u8Chn].RuleType, i * 2 + 1))
                    stRule.eDirectionType = SdkCp::B_TO_A_E;
                else
                    stRule.eDirectionType = SdkCp::A_TO_B_E;

                stRule.stLine.stStartPos.u16X = pstLcdParam[u8Chn].RuleLine[i * 4].StartX * 10000 / 704;
                stRule.stLine.stStartPos.u16Y = pstLcdParam[u8Chn].RuleLine[i * 4].StartY * 10000 / 576;
                stRule.stLine.stEndPos.u16X = pstLcdParam[u8Chn].RuleLine[i * 4].EndX * 10000 / 704;
                stRule.stLine.stEndPos.u16Y = pstLcdParam[u8Chn].RuleLine[i * 4].EndY * 10000 / 576;

                stParam.vRuleParam.push_back(stRule);
            }

            SdkCp::SetParam(u8Chn, SdkCp::LCD_PARAM_E, &stParam, bBlockWait);
        }
    }
    else if (u32Type == IpcSysJsonPara::TYPE_ALARM_OSC)
    {
        if (CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_SOD))
        {
            const IpcSysJsonPara::OscParam_t *pstSodParam = NULL;
            GetStructPtrM(pstSodParam, IpcSysJsonPara::OscParam_t, IpcSysJsonPara::TYPE_ALARM_OSC);
            if (pParam)
            {
                pstSodParam = (const IpcSysJsonPara::OscParam_t *)pParam;
            }

            SdkCp::SodParam_S stParam{};

            stParam.bEnable = pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_SOD, u8Chn) ? pstSodParam[u8Chn].ChnSwitch : false;
            stParam.u8Sensitivity = pstSodParam[u8Chn].Sensitive + 1;
            stParam.bRuleDraw = pstSodParam[u8Chn].DrawLineEnable;
            stParam.bResultDraw = pstSodParam[u8Chn].IVALines;

            for (int i = 0; i < 4; i++)
            {
                if (!CHK_BIT(&pstSodParam[u8Chn].RuleSwitch, i))
                    continue;

                SdkCp::SodParam_S::RuleParam_S stRule;

                if (!CHK_BIT(&pstSodParam[u8Chn].RuleType, i * 2) && CHK_BIT(&pstSodParam[u8Chn].RuleType, i * 2 + 1))
                    stRule.eRuleType = SdkCp::LEGACY_LOST_E;
                else if (CHK_BIT(&pstSodParam[u8Chn].RuleType, i * 2) && !CHK_BIT(&pstSodParam[u8Chn].RuleType, i * 2 + 1))
                    stRule.eRuleType = SdkCp::LOST_E;
                else
                    stRule.eRuleType = SdkCp::LEGACY_E;

                for (int j = 0; j < 4; j++)
                {
                    stRule.vPoints.push_back({(unsigned short)(pstSodParam[u8Chn].RuleRect[i * 4 + j].StartX * 10000 / 704),
                                              (unsigned short)(pstSodParam[u8Chn].RuleRect[i * 4 + j].StartY * 10000 / 576)});
                    stRule.vPoints.push_back({(unsigned short)(pstSodParam[u8Chn].RuleRect[i * 4 + j].EndX * 10000 / 704),
                                              (unsigned short)(pstSodParam[u8Chn].RuleRect[i * 4 + j].EndY * 10000 / 576)});
                }

                stParam.vRuleParam.push_back(stRule);
            }

            SdkCp::SetParam(u8Chn, SdkCp::SOD_PARAM_E, &stParam, bBlockWait);
        }
    }
    else if (u32Type == IpcSysJsonPara::TYPE_ALARM_FD)
    {
        if (CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_DLFD))
        {
            const IpcSysJsonPara::PDFDCCParam_t *pstFdParam = NULL;
            GetStructPtrM(pstFdParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);
            if (pParam)
            {
                pstFdParam = (const IpcSysJsonPara::PDFDCCParam_t *)pParam;
            }

            SdkCp::FdParam_S stParam{};

            stParam.bEnable = pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_FD, u8Chn) ? pstFdParam[u8Chn].ChnSwitch : false;
            stParam.bAttributeEnable = pstFdParam[u8Chn].pdfd.isEnableAttribute;
            stParam.bSmartMosaic = pstFdParam[u8Chn].SmartMosaic;
            stParam.bEnhance = pstFdParam[u8Chn].FaceEnhance;
            stParam.bRuleDraw = pstFdParam[u8Chn].DrawLineEnable;
            stParam.bResultDraw = pstFdParam[u8Chn].IVALines;

            if (pstFdParam[u8Chn].pdfd.SnapModel == 2)
            {
                stParam.eCaptureMode = SdkCp::OPTIMAL_E;
            }
            else if (pstFdParam[u8Chn].pdfd.SnapModel == 0)
            {
                stParam.eCaptureMode = SdkCp::REALTIME_E;
            }
            else if (pstFdParam[u8Chn].pdfd.SnapModel == 4)
            {
                stParam.eCaptureMode = SdkCp::INTERVAL_E;
                stParam.u8CaptureInterval = pstFdParam[u8Chn].SnapInterval;
                if (pstFdParam[u8Chn].pdfd.SnapFrameNum == 255)
                {
                    stParam.u8CaptureNum = 0;
                }
                else
                {
                    stParam.u8CaptureNum = pstFdParam[u8Chn].pdfd.SnapFrameNum;
                }
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "[CH%d] Not match SnapModel = %d", pstFdParam[u8Chn].pdfd.SnapModel);
            }

            stParam.u8Sensitivity = pstFdParam[u8Chn].Sensitive;
            stParam.u16MinPixels = pstFdParam[u8Chn].pdfd.MinPixel;
            stParam.u16MaxPixels = pstFdParam[u8Chn].pdfd.MaxPixel;

            if (pstFdParam[u8Chn].pdfd.FaceType == 0)
            {
                stParam.eAngleType = SdkCp::FRONTAL_E;
            }
            else if (pstFdParam[u8Chn].pdfd.FaceType == 1)
            {
                stParam.eAngleType = SdkCp::MULTI_ANGLE_E;
            }
            else if (pstFdParam[u8Chn].pdfd.FaceType == 2)
            {
                stParam.eAngleType = SdkCp::USER_DEFINED_E;
                stParam.u8Roll = pstFdParam[u8Chn].pdfd.RollRange;
                stParam.u8Yaw = pstFdParam[u8Chn].pdfd.YawRange;
                stParam.u8Pitch = pstFdParam[u8Chn].pdfd.PitchRange;
                stParam.u8BlurStage = pstFdParam[u8Chn].pdfd.BlurStage;
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "[CH%d] Not match FaceType = %d", pstFdParam[u8Chn].pdfd.FaceType);
            }

            if (pstFdParam[u8Chn].pdfd.MotionDet)
                stParam.eDetMode = SdkCp::MOTION_MODE_E;
            else
                stParam.eDetMode = SdkCp::HYBRID_MODE_E;

            if (pstFdParam[u8Chn].pdfd.RuleKind == 1)
            {
                stParam.eAreaType = SdkCp::LINE_E;

                
                SdkCp::FdParam_S::RuleParam_S stRule;
                stRule.vPoints.push_back({(unsigned short)(pstFdParam[u8Chn].RuleLine[16].StartX * 10000 / 704),
                                          (unsigned short)(pstFdParam[u8Chn].RuleLine[16].StartY * 10000 / 576)});
                stRule.vPoints.push_back({(unsigned short)(pstFdParam[u8Chn].RuleLine[16].EndX * 10000 / 704),
                                          (unsigned short)(pstFdParam[u8Chn].RuleLine[16].EndY * 10000 / 576)});

                if (pstFdParam[u8Chn].RuleTypeAdd)
                    stRule.eDirectionType = SdkCp::B_TO_A_E;
                else
                    stRule.eDirectionType = SdkCp::A_TO_B_E;

                stParam.vRuleParam.push_back(stRule);
            }
            else if (pstFdParam[u8Chn].pdfd.RuleKind == 0)
            {
                
                if (pstFdParam[u8Chn].Scene == 0)
                {
                    stParam.eAreaType = SdkCp::FULL_SCREEN_E;
                }
                else
                {
                    stParam.eAreaType = SdkCp::POLYGON_E;

                    for (int i = 0; i < 4; i++)
                    {
                        if (!CHK_BIT(&pstFdParam[u8Chn].RuleSwitch, i))
                            continue;

                        SdkCp::FdParam_S::RuleParam_S stRule;

                        for (int j = 0; j < 4; j++)
                        {
                            stRule.vPoints.push_back({(unsigned short)(pstFdParam[u8Chn].RuleLine[i * 4 + j].StartX * 10000 / 704),
                                                      (unsigned short)(pstFdParam[u8Chn].RuleLine[i * 4 + j].StartY * 10000 / 576)});
                            stRule.vPoints.push_back({(unsigned short)(pstFdParam[u8Chn].RuleLine[i * 4 + j].EndX * 10000 / 704),
                                                      (unsigned short)(pstFdParam[u8Chn].RuleLine[i * 4 + j].EndY * 10000 / 576)});
                        }

                        stParam.vRuleParam.push_back(stRule);
                    }
                }
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "[CH%d] Not match RuleKind = %d", pstFdParam[u8Chn].pdfd.RuleKind);
            }

            SdkCp::SetParam(u8Chn, SdkCp::FD_PARAM_E, &stParam, bBlockWait);
        }
    }
    else if (u32Type == IpcSysJsonPara::TYPE_ALARM_PD)
    {
        if (CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_DLPD))
        {
            const IpcSysJsonPara::PDFDCCParam_t *pstPvdParam = NULL;
            GetStructPtrM(pstPvdParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD);
            if (pParam)
            {
                pstPvdParam = (const IpcSysJsonPara::PDFDCCParam_t *)pParam;
            }

            SdkCp::PvdParam_S stParam{};

            stParam.bEnable = pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_PVD, u8Chn) ? pstPvdParam[u8Chn].ChnSwitch : false;
            stParam.bRuleDraw = pstPvdParam[u8Chn].DrawLineEnable;
            stParam.bResultDraw = pstPvdParam[u8Chn].IVALines;

            if (pstPvdParam[u8Chn].pdfd.SnapModel == 0)
            {
                stParam.eCaptureMode = SdkCp::OPTIMAL_E;
            }
            else if (pstPvdParam[u8Chn].pdfd.SnapModel == 1)
            {
                stParam.eCaptureMode = SdkCp::REALTIME_E;
            }
            else if (pstPvdParam[u8Chn].pdfd.SnapModel == 2)
            {
                stParam.eCaptureMode = SdkCp::INTERVAL_E;
                stParam.u8CaptureInterval = pstPvdParam[u8Chn].SnapInterval;

                if (pstPvdParam[u8Chn].pdfd.SnapFrameNum == 255)
                    stParam.u8CaptureNum = 0;
                else
                    stParam.u8CaptureNum = pstPvdParam[u8Chn].pdfd.SnapFrameNum;
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "[CH%d] Not match SnapModel = %d", pstPvdParam[u8Chn].pdfd.SnapModel);
            }

            stParam.u16MinPixels = pstPvdParam[u8Chn].pdfd.MinPixel;
            stParam.u16MaxPixels = pstPvdParam[u8Chn].pdfd.MaxPixel;

            if (pstPvdParam[u8Chn].Scene)
            {
                stParam.eAreaType = SdkCp::POLYGON_E;

                for (int i = 0; i < 4; i++)
                {
                    if (!CHK_BIT(&pstPvdParam[u8Chn].RuleSwitch, i))
                        continue;

                    SdkCp::PvdParam_S::RuleParam_S stRule{};
                    stRule.u8Sensitivity = pstPvdParam[u8Chn].newSensitive[i];

                    if (pstPvdParam[u8Chn].pdfd.newMotionDet[i])
                        stRule.eDetMode = SdkCp::MOTION_MODE_E;
                    else
                        stRule.eDetMode = SdkCp::HYBRID_MODE_E;

                    if (pstPvdParam[u8Chn].pdfd.newDetecType[i] == 0)
                    {
                        stRule.ObjTypes.insert(SdkCp::MOTION_E);
                    }
                    else
                    {
                        if (CHK_BIT(&pstPvdParam[u8Chn].pdfd.newDetecType[i], 0))
                            stRule.ObjTypes.insert(SdkCp::PERSON_E);
                        if (CHK_BIT(&pstPvdParam[u8Chn].pdfd.newDetecType[i], 1))
                            stRule.ObjTypes.insert(SdkCp::MOTOR_VEHICLE_E);
                        if (CHK_BIT(&pstPvdParam[u8Chn].pdfd.newDetecType[i], 2))
                            stRule.ObjTypes.insert(SdkCp::NON_MOTOR_VEHICLE_E);
                    }

                    for (int j = 0; j < 4; j++)
                    {
                        stRule.vPoints.push_back({(unsigned short)(pstPvdParam[u8Chn].RuleLine[i * 4 + j].StartX * 10000 / 704),
                                                  (unsigned short)(pstPvdParam[u8Chn].RuleLine[i * 4 + j].StartY * 10000 / 576)});
                        stRule.vPoints.push_back({(unsigned short)(pstPvdParam[u8Chn].RuleLine[i * 4 + j].EndX * 10000 / 704),
                                                  (unsigned short)(pstPvdParam[u8Chn].RuleLine[i * 4 + j].EndY * 10000 / 576)});
                    }

                    stParam.vRuleParam.push_back(stRule);
                }
            }
            else
            {
                stParam.eAreaType = SdkCp::FULL_SCREEN_E;

                SdkCp::PvdParam_S::RuleParam_S stRule{};
                stRule.u8Sensitivity = pstPvdParam[u8Chn].Sensitive;

                if (pstPvdParam[u8Chn].pdfd.MotionDet)
                    stRule.eDetMode = SdkCp::MOTION_MODE_E;
                else
                    stRule.eDetMode = SdkCp::HYBRID_MODE_E;

                if (pstPvdParam[u8Chn].pdfd.DetectType == 0)
                {
                    stRule.ObjTypes.insert(SdkCp::MOTION_E);
                }
                else
                {
                    if (CHK_BIT(&pstPvdParam[u8Chn].pdfd.DetectType, 0))
                        stRule.ObjTypes.insert(SdkCp::PERSON_E);
                    if (CHK_BIT(&pstPvdParam[u8Chn].pdfd.DetectType, 1))
                        stRule.ObjTypes.insert(SdkCp::MOTOR_VEHICLE_E);
                    if (CHK_BIT(&pstPvdParam[u8Chn].pdfd.DetectType, 2))
                        stRule.ObjTypes.insert(SdkCp::NON_MOTOR_VEHICLE_E);
                }

                stParam.vRuleParam.push_back(stRule);
            }

            SdkCp::SetParam(u8Chn, SdkCp::PVD_PARAM_E, &stParam, bBlockWait);
        }
    }
    else if (u32Type == IpcSysJsonPara::TYPE_ALARM_MULTITYPE)
    {
        if (CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_MULTITYPE))
        {
            const IpcSysJsonPara::MultiTypeRecParam_t *pstMtrParam = NULL;
            GetStructPtrM(pstMtrParam, IpcSysJsonPara::MultiTypeRecParam_t, IpcSysJsonPara::TYPE_ALARM_MULTITYPE);
            if (pParam)
            {
                pstMtrParam = (const IpcSysJsonPara::MultiTypeRecParam_t *)pParam;
            }

            SdkCp::EdParam_S stParam{};

            stParam.bEnable = pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_MULTITYPE, u8Chn) ? pstMtrParam[u8Chn].ChnSwitch : false;
            stParam.bRuleDraw = pstMtrParam[u8Chn].DrawLineEnable;
            stParam.bResultDraw = pstMtrParam[u8Chn].IVALines;

            if (pstMtrParam[u8Chn].SnapModel == 0)
            {
                stParam.eCaptureMode = SdkCp::OPTIMAL_E;
            }
            else if (pstMtrParam[u8Chn].SnapModel == 1)
            {
                stParam.eCaptureMode = SdkCp::REALTIME_E;
            }
            else if (pstMtrParam[u8Chn].SnapModel == 2)
            {
                stParam.eCaptureMode = SdkCp::INTERVAL_E;
                stParam.u8CaptureInterval = pstMtrParam[u8Chn].SnapInterval;

                if (pstMtrParam[u8Chn].SnapFrameNum == 255)
                    stParam.u8CaptureNum = 0;
                else
                    stParam.u8CaptureNum = pstMtrParam[u8Chn].SnapFrameNum;
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "[CH%d] Not match SnapModel = %d", pstMtrParam[u8Chn].SnapModel);
            }

            stParam.u16MinPixels = pstMtrParam[u8Chn].MinPixel;
            stParam.u16MaxPixels = pstMtrParam[u8Chn].MaxPixel;

            if (pstMtrParam[u8Chn].Scene)
            {
                stParam.eAreaType = SdkCp::POLYGON_E;

                for (int i = 0; i < 4; i++)
                {
                    if (!CHK_BIT(&pstMtrParam[u8Chn].RuleSwitch, i))
                        continue;

                    SdkCp::EdParam_S::RuleParam_S stRule{};
                    stRule.u8Sensitivity = pstMtrParam[u8Chn].newSensitive[i];

                    if (pstMtrParam[u8Chn].newMotionDet[i])
                        stRule.eDetMode = SdkCp::MOTION_MODE_E;
                    else
                        stRule.eDetMode = SdkCp::HYBRID_MODE_E;

                    for (int index = 0; index < 80; index++)
                    {
                        if (CHK_BIT(&(pstMtrParam[u8Chn].newDetecType[i][0]), index))
                        {
                            stRule.ObjTypes.insert(static_cast<SdkCp::EdObjType_E>(index));
                        }
                    }

                    for (int j = 0; j < 4; j++)
                    {
                        stRule.vPoints.push_back({(unsigned short)(pstMtrParam[u8Chn].RuleLine[i * 4 + j].StartX * 10000 / 704),
                                                  (unsigned short)(pstMtrParam[u8Chn].RuleLine[i * 4 + j].StartY * 10000 / 576)});
                        stRule.vPoints.push_back({(unsigned short)(pstMtrParam[u8Chn].RuleLine[i * 4 + j].EndX * 10000 / 704),
                                                  (unsigned short)(pstMtrParam[u8Chn].RuleLine[i * 4 + j].EndY * 10000 / 576)});
                    }

                    stParam.vRuleParam.push_back(stRule);
                }
            }
            else
            {
                stParam.eAreaType = SdkCp::FULL_SCREEN_E;

                SdkCp::EdParam_S::RuleParam_S stRule{};
                stRule.u8Sensitivity = pstMtrParam[u8Chn].Sensitive;

                if (pstMtrParam[u8Chn].MotionDet)
                    stRule.eDetMode = SdkCp::MOTION_MODE_E;
                else
                    stRule.eDetMode = SdkCp::HYBRID_MODE_E;

                for (int index = 0; index < 80; index++)
                {
                    if (CHK_BIT(&(pstMtrParam[u8Chn].DetectType[0]), index))
                    {
                        stRule.ObjTypes.insert(static_cast<SdkCp::EdObjType_E>(index));
                    }
                }

                stParam.vRuleParam.push_back(stRule);
            }

            SdkCp::SetParam(u8Chn, SdkCp::ED_PARAM_E, &stParam, bBlockWait);
        }
    }
    else if (u32Type == IpcSysJsonPara::TYPE_ALARM_CC)
    {
        if (CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_CC))
        {
            const IpcSysJsonPara::PDFDCCParam_t *pstCcParam = NULL;
            GetStructPtrM(pstCcParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_CC);
            if (pParam)
            {
                pstCcParam = (const IpcSysJsonPara::PDFDCCParam_t *)pParam;
            }

            SdkCp::CcParam_S stParam{};

            stParam.bEnable = pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_CC, u8Chn) ? pstCcParam[u8Chn].ChnSwitch : false;
            stParam.u8Sensitivity = pstCcParam[u8Chn].Sensitive + 1;
            stParam.u8AlarmNum = pstCcParam[u8Chn].cc.AlarmNum;
            stParam.bRuleDraw = pstCcParam[u8Chn].DrawLineEnable;
            stParam.bResultDraw = pstCcParam[u8Chn].IVALines;

            if (pstCcParam[u8Chn].cc.CCRuleType == 0)
                stParam.eObjType = SdkCp::MOTION_E;
            else if (CHK_BIT(&pstCcParam[u8Chn].cc.CCRuleType, 0))
                stParam.eObjType = SdkCp::PERSON_E;
            else if (CHK_BIT(&pstCcParam[u8Chn].cc.CCRuleType, 1))
                stParam.eObjType = SdkCp::MOTOR_VEHICLE_E;
            else if (CHK_BIT(&pstCcParam[u8Chn].cc.CCRuleType, 2))
                stParam.eObjType = SdkCp::NON_MOTOR_VEHICLE_E;
            else
                CDEBUG(DBG_COLOR_RED, "[CH%d] Not match CCRuleType = %d", u8Chn + 1, pstCcParam[u8Chn].cc.CCRuleType);

            
            Line_t stLine{pstCcParam[u8Chn].RuleLine[0].StartX, (short)-pstCcParam[u8Chn].RuleLine[0].StartY,
                          pstCcParam[u8Chn].RuleLine[0].EndX, (short)-pstCcParam[u8Chn].RuleLine[0].EndY};
            std::vector<Point_t> vPoints{{pstCcParam[u8Chn].RuleLine[16].StartX, -pstCcParam[u8Chn].RuleLine[16].StartY},
                                         {pstCcParam[u8Chn].RuleLine[16].EndX, -pstCcParam[u8Chn].RuleLine[16].EndY},
                                         {pstCcParam[u8Chn].RuleLine[18].StartX, -pstCcParam[u8Chn].RuleLine[18].StartY},
                                         {pstCcParam[u8Chn].RuleLine[18].EndX, -pstCcParam[u8Chn].RuleLine[18].EndY}};
            SortCcQuadrangleCoord(stLine, vPoints);

            if (pstCcParam[u8Chn].RuleSwitch)
            {
                SdkCp::CcParam_S::RuleParam_S stRule{};

                if (pstCcParam[u8Chn].RuleTypeAdd)
                    stRule.eDirectionType = SdkCp::B_TO_A_E;
                else
                    stRule.eDirectionType = SdkCp::A_TO_B_E;

                
                for (const auto &pair : vPoints)
                {
                    stRule.vPoints.push_back({(unsigned short)(pair.x * 10000 / 704),
                                              (unsigned short)(pair.y * 10000 / 576)});
                }

                
                stRule.vPoints.push_back({(unsigned short)(pstCcParam[u8Chn].RuleLine[0].StartX * 10000 / 704),
                                          (unsigned short)(pstCcParam[u8Chn].RuleLine[0].StartY * 10000 / 576)});
                stRule.vPoints.push_back({(unsigned short)(pstCcParam[u8Chn].RuleLine[0].EndX * 10000 / 704),
                                          (unsigned short)(pstCcParam[u8Chn].RuleLine[0].EndY * 10000 / 576)});

                stParam.vRuleParam.push_back(stRule);
            }

            SdkCp::SetParam(u8Chn, SdkCp::CC_PARAM_E, &stParam, bBlockWait);
        }
    }
    else if (u32Type == IpcSysJsonPara::TYPE_ALARM_HEATMAP)
    {
        if (CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_HEATMAP))
        {
            const IpcSysJsonPara::HeatMapParam_t *pstHmParam = NULL;
            GetStructPtrM(pstHmParam, IpcSysJsonPara::HeatMapParam_t, IpcSysJsonPara::TYPE_ALARM_HEATMAP);
            if (pParam)
            {
                pstHmParam = (const IpcSysJsonPara::HeatMapParam_t *)pParam;
            }

            SdkCp::HeatMapParam_S stParam{};
            stParam.bEnable = pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_HM, u8Chn) ? pstHmParam[u8Chn].ChnSwitch : false;

            if (CHK_BIT(&pstHmParam[u8Chn].RuleSwitch, 0))
            {
                SdkCp::HeatMapParam_S::RuleParam_S stRule{};

                for (int i = 0; i < 4; i++)
                {
                    stRule.vPoints.push_back({(unsigned short)(pstHmParam[u8Chn].RuleLine[i].StartX * 10000 / 704),
                                              (unsigned short)(pstHmParam[u8Chn].RuleLine[i].StartY * 10000 / 576)});
                    stRule.vPoints.push_back({(unsigned short)(pstHmParam[u8Chn].RuleLine[i].EndX * 10000 / 704),
                                              (unsigned short)(pstHmParam[u8Chn].RuleLine[i].EndY * 10000 / 576)});
                }

                stParam.vRuleParam.push_back(stRule);
            }

            SdkCp::SetParam(u8Chn, SdkCp::HEAT_MAP_PARAM_E, &stParam, bBlockWait);
        }
    }
    else if (u32Type == IpcSysJsonPara::TYPE_ALARM_LPD)
    {
        if (CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_LPD))
        {
            const IpcSysJsonPara::LPDParam_t *pstLpdParam = NULL;
            GetStructPtrM(pstLpdParam, IpcSysJsonPara::LPDParam_t, IpcSysJsonPara::TYPE_ALARM_LPD);
            if (pParam)
            {
                pstLpdParam = (const IpcSysJsonPara::LPDParam_t *)pParam;
            }

            SdkCp::LpdParam_S stParam{};

            stParam.bEnable = pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_LPD, u8Chn) ? pstLpdParam[u8Chn].ChnSwitch : false;
            stParam.bNightView = (SdkCp::IR_NIGHT_STATE_E == IrCutManage::Instance()->GetCurIrCutState(u8Chn)) ? true : false;
            stParam.bEnhance = pstLpdParam[u8Chn].LPDEnhance;
            stParam.u16MinPixels = pstLpdParam[u8Chn].MinPixel;
            stParam.u16MaxPixels = pstLpdParam[u8Chn].MaxPixel;
            stParam.bRuleDraw = pstLpdParam[u8Chn].DrawLineSwitch;
            stParam.bResultDraw = pstLpdParam[u8Chn].DrawLineSwitch;

            if (pstLpdParam[u8Chn].DetectType)
                stParam.eTargetType = SdkCp::AMERICAN_PLATE_E;
            else
                stParam.eTargetType = SdkCp::EUROPEAN_PLATE_E;

            if (pstLpdParam[u8Chn].DetectionMode)
                stParam.eDetMode = SdkCp::PLATE_OR_VEHICLE_E;
            else
                stParam.eDetMode = SdkCp::VEHICLE_PRIORITY_E;

            if (pstLpdParam[u8Chn].SelectMode == 2)
            {
                stParam.bTriggerSnap = AlarmIO::Instance()->GetCurInputAlarm();
                stParam.eScene = SdkCp::TRIGGER_E;
            }
            else
            {
                stParam.stSnapLine.stStartPos = {(unsigned short)(pstLpdParam[u8Chn].Triggerline[0].StartX * 10000 / 704),
                                                 (unsigned short)(pstLpdParam[u8Chn].Triggerline[0].StartY * 10000 / 576)};
                stParam.stSnapLine.stEndPos = {(unsigned short)(pstLpdParam[u8Chn].Triggerline[0].EndX * 10000 / 704),
                                               (unsigned short)(pstLpdParam[u8Chn].Triggerline[0].EndY * 10000 / 576)};

                if (pstLpdParam[u8Chn].SelectMode == 0)
                    stParam.eScene = SdkCp::GATE_E;
                else if (pstLpdParam[u8Chn].SelectMode == 1)
                    stParam.eScene = SdkCp::STREET_E;
            }

            if (pstLpdParam[u8Chn].DetectRange)
            {
                stParam.eAreaType = SdkCp::POLYGON_E;

                for (int j = 0; j < 8; j++)
                {
                    stParam.vDetArea.push_back({(unsigned short)(pstLpdParam[u8Chn].RuleLine[j].x * 10000 / 704),
                                                (unsigned short)(pstLpdParam[u8Chn].RuleLine[j].y * 10000 / 576)});
                }
            }
            else
            {
                stParam.eAreaType = SdkCp::FULL_SCREEN_E;
            }

            SdkCp::SetParam(u8Chn, SdkCp::LPD_PARAM_E, &stParam, bBlockWait);
        }
    }
    else if (u32Type == IpcSysJsonPara::TYPE_ALARM_CROWDAREA)
    {
        if (CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_CD))
        {
            const IpcSysJsonPara::CDQDParam_t *pstCdParam = NULL;
            GetStructPtrM(pstCdParam, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDAREA);
            if (pParam)
            {
                pstCdParam = (const IpcSysJsonPara::CDQDParam_t *)pParam;
            }

            SdkCp::CdParam_S stParam{};

            stParam.bEnable = pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_CD, u8Chn) ? pstCdParam[u8Chn].ChnSwitch : false;
            stParam.u16MaxDetNum = pstCdParam[u8Chn].MaxDetNum;
            stParam.u8Sensitivity = pstCdParam[u8Chn].Sensitive + 1;
            stParam.u16MinPixels = pstCdParam[u8Chn].MinPixel;
            stParam.u16MaxPixels = pstCdParam[u8Chn].MaxPixel;
            stParam.bRuleDraw = pstCdParam[u8Chn].DrawLineEnable;
            stParam.bResultDraw = pstCdParam[u8Chn].IVALines;
             if (pstCdParam[u8Chn].Scene)
            {
                stParam.eAreaType = SdkCp::POLYGON_E;

                if (CHK_BIT(&pstCdParam[u8Chn].RuleSwitch, 0))
                {
                    SdkCp::CdParam_S::RuleParam_S stRule{};

                    for (int j = 0; j < 8; j++)
                    {
                        stRule.vPoints.push_back({(unsigned short)(pstCdParam[u8Chn].RuleLine[j].x * 10000 / 704),
                                                  (unsigned short)(pstCdParam[u8Chn].RuleLine[j].y * 10000 / 576)});
                    }

                    stParam.vRuleParam.push_back(stRule);
                }
            }
            else
            {
                stParam.eAreaType = SdkCp::FULL_SCREEN_E;
            }

            SdkCp::SetParam(u8Chn, SdkCp::CD_PARAM_E, &stParam, bBlockWait);
        }
    }
    else if (u32Type == IpcSysJsonPara::TYPE_ALARM_CROWDQUE)
    {
        if (CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_QD))
        {
            const IpcSysJsonPara::CDQDParam_t *pstQdParam = NULL;
            GetStructPtrM(pstQdParam, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDQUE);
            if (pParam)
            {
                pstQdParam = (const IpcSysJsonPara::CDQDParam_t *)pParam;
            }

            SdkCp::QdParam_S stParam{};

            stParam.bEnable = pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_QD, u8Chn) ? pstQdParam[u8Chn].ChnSwitch : false;
            stParam.u8MaxDetNum = pstQdParam[u8Chn].MaxDetNum;
            stParam.u16MaxStayTime = pstQdParam[u8Chn].MaxProTime;
            stParam.u8Sensitivity = pstQdParam[u8Chn].Sensitive + 1;
            stParam.u16MinPixels = pstQdParam[u8Chn].MinPixel;
            stParam.u16MaxPixels = pstQdParam[u8Chn].MaxPixel;
            stParam.bRuleDraw = pstQdParam[u8Chn].DrawLineEnable;
            stParam.bResultDraw = pstQdParam[u8Chn].IVALines;

            if (pstQdParam[u8Chn].Scene)
            {
                stParam.eAreaType = SdkCp::POLYGON_E;

                if (CHK_BIT(&pstQdParam[u8Chn].RuleSwitch, 0))
                {
                    SdkCp::QdParam_S::RuleParam_S stRule{};

                    for (int j = 0; j < 8; j++)
                    {
                        stRule.vPoints.push_back({(unsigned short)(pstQdParam[u8Chn].RuleLine[j].x * 10000 / 704),
                                                  (unsigned short)(pstQdParam[u8Chn].RuleLine[j].y * 10000 / 576)});
                    }

                    stParam.vRuleParam.push_back(stRule);
                }
            }
            else
            {
                stParam.eAreaType = SdkCp::FULL_SCREEN_E;
            }

            SdkCp::SetParam(u8Chn, SdkCp::QD_PARAM_E, &stParam, bBlockWait);
        }
    }
    else if (u32Type == IpcSysJsonPara::TYPE_ALARM_INTRUSION)
    {
        if (CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_INTRUSION))
        {
            const IpcSysJsonPara::IntrusionParam_t *pstIntrusion = NULL;
            GetStructPtrM(pstIntrusion, IpcSysJsonPara::IntrusionParam_t, IpcSysJsonPara::TYPE_ALARM_INTRUSION);
            if (pParam)
            {
                pstIntrusion = (const IpcSysJsonPara::IntrusionParam_t *)pParam;
            }

            SdkCp::IntrusionParam_S stParam{};

            stParam.bEnable = pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_INTRUSION, u8Chn) ? pstIntrusion[u8Chn].ChnSwitch : false;
            stParam.u8StayTime = pstIntrusion[u8Chn].TimeThreshold;
            stParam.u8Validity = pstIntrusion[u8Chn].TargetValidity;
            stParam.u8Sensitivity = pstIntrusion[u8Chn].Sensitive;
            stParam.u16MinPixels = pstIntrusion[u8Chn].MinPixel;
            stParam.u16MaxPixels = pstIntrusion[u8Chn].MaxPixel;
            stParam.bRuleDraw = pstIntrusion[u8Chn].DrawLineEnable;
            stParam.bResultDraw = pstIntrusion[u8Chn].IVALines;

            if (pstIntrusion[u8Chn].CheckPdVd == 0)
            {
                stParam.ObjTypes.insert(SdkCp::MOTION_E);
            }
            else
            {
                if (CHK_BIT(&pstIntrusion[u8Chn].CheckPdVd, 0))
                    stParam.ObjTypes.insert(SdkCp::PERSON_E);
                if (CHK_BIT(&pstIntrusion[u8Chn].CheckPdVd, 1))
                    stParam.ObjTypes.insert(SdkCp::MOTOR_VEHICLE_E);
                if (CHK_BIT(&pstIntrusion[u8Chn].CheckPdVd, 2))
                    stParam.ObjTypes.insert(SdkCp::NON_MOTOR_VEHICLE_E);
            }

            for (int i = 0; i < 4; i++)
            {
                if (!CHK_BIT(&pstIntrusion[u8Chn].RuleSwitch, i))
                    continue;

                SdkCp::IntrusionParam_S::RuleParam_S stRule;

                for (int j = 0; j < 4; j++)
                {
                    stRule.vPoints.push_back({(unsigned short)(pstIntrusion[u8Chn].RuleLine[i * 4 + j].StartX * 10000 / 704),
                                              (unsigned short)(pstIntrusion[u8Chn].RuleLine[i * 4 + j].StartY * 10000 / 576)});
                    stRule.vPoints.push_back({(unsigned short)(pstIntrusion[u8Chn].RuleLine[i * 4 + j].EndX * 10000 / 704),
                                              (unsigned short)(pstIntrusion[u8Chn].RuleLine[i * 4 + j].EndY * 10000 / 576)});
                }

                stParam.vRuleParam.push_back(stRule);
            }

            SdkCp::SetParam(u8Chn, SdkCp::INTRUSION_PARAM_E, &stParam, bBlockWait);
        }
    }
    else if (u32Type == IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE)
    {
        if (CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_REGIONENTRANCE))
        {
            const IpcSysJsonPara::RegionEnterExitParam_t *pstEntrance = NULL;
            GetStructPtrM(pstEntrance, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE);
            if (pParam)
            {
                pstEntrance = (const IpcSysJsonPara::RegionEnterExitParam_t *)pParam;
            }

            SdkCp::EnterRegionParam_S stParam{};

            stParam.bEnable = pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_REGIONENTRANCE, u8Chn) ? pstEntrance[u8Chn].ChnSwitch : false;
            stParam.u8Validity = pstEntrance[u8Chn].TargetValidity;
            stParam.u8Sensitivity = pstEntrance[u8Chn].Sensitive;
            stParam.u16MinPixels = pstEntrance[u8Chn].MinPixel;
            stParam.u16MaxPixels = pstEntrance[u8Chn].MaxPixel;
            stParam.bRuleDraw = pstEntrance[u8Chn].DrawLineEnable;
            stParam.bResultDraw = pstEntrance[u8Chn].IVALines;

            if (pstEntrance[u8Chn].CheckPdVd == 0)
            {
                stParam.ObjTypes.insert(SdkCp::MOTION_E);
            }
            else
            {
                if (CHK_BIT(&pstEntrance[u8Chn].CheckPdVd, 0))
                    stParam.ObjTypes.insert(SdkCp::PERSON_E);
                if (CHK_BIT(&pstEntrance[u8Chn].CheckPdVd, 1))
                    stParam.ObjTypes.insert(SdkCp::MOTOR_VEHICLE_E);
                if (CHK_BIT(&pstEntrance[u8Chn].CheckPdVd, 2))
                    stParam.ObjTypes.insert(SdkCp::NON_MOTOR_VEHICLE_E);
            }

            for (int i = 0; i < 4; i++)
            {
                if (!CHK_BIT(&pstEntrance[u8Chn].RuleSwitch, i))
                    continue;

                SdkCp::EnterRegionParam_S::RuleParam_S stRule;

                for (int j = 0; j < 4; j++)
                {
                    stRule.vPoints.push_back({(unsigned short)(pstEntrance[u8Chn].RuleLine[i * 4 + j].StartX * 10000 / 704),
                                              (unsigned short)(pstEntrance[u8Chn].RuleLine[i * 4 + j].StartY * 10000 / 576)});
                    stRule.vPoints.push_back({(unsigned short)(pstEntrance[u8Chn].RuleLine[i * 4 + j].EndX * 10000 / 704),
                                              (unsigned short)(pstEntrance[u8Chn].RuleLine[i * 4 + j].EndY * 10000 / 576)});
                }

                stParam.vRuleParam.push_back(stRule);
            }

            SdkCp::SetParam(u8Chn, SdkCp::ENTER_REGION_PARAM_E, &stParam, bBlockWait);
        }
    }
    else if (u32Type == IpcSysJsonPara::TYPE_ALARM_REGIONEXITING)
    {
        if (CIntelligent::Instance()->IsChnSupportIntType(u8Chn, E_INT_CONTROL_REGIONEXITING))
        {
            const IpcSysJsonPara::RegionEnterExitParam_t *pstExiting = NULL;
            GetStructPtrM(pstExiting, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONEXITING);
            if (pParam)
            {
                pstExiting = (const IpcSysJsonPara::RegionEnterExitParam_t *)pParam;
            }

            SdkCp::ExitRegionParam_S stParam{};

            stParam.bEnable = pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_REGIONEXITING, u8Chn) ? pstExiting[u8Chn].ChnSwitch : false;
            stParam.u8Validity = pstExiting[u8Chn].TargetValidity;
            stParam.u8Sensitivity = pstExiting[u8Chn].Sensitive;
            stParam.u16MinPixels = pstExiting[u8Chn].MinPixel;
            stParam.u16MaxPixels = pstExiting[u8Chn].MaxPixel;
            stParam.bRuleDraw = pstExiting[u8Chn].DrawLineEnable;
            stParam.bResultDraw = pstExiting[u8Chn].IVALines;

            if (pstExiting[u8Chn].CheckPdVd == 0)
            {
                stParam.ObjTypes.insert(SdkCp::MOTION_E);
            }
            else
            {
                if (CHK_BIT(&pstExiting[u8Chn].CheckPdVd, 0))
                    stParam.ObjTypes.insert(SdkCp::PERSON_E);
                if (CHK_BIT(&pstExiting[u8Chn].CheckPdVd, 1))
                    stParam.ObjTypes.insert(SdkCp::MOTOR_VEHICLE_E);
                if (CHK_BIT(&pstExiting[u8Chn].CheckPdVd, 2))
                    stParam.ObjTypes.insert(SdkCp::NON_MOTOR_VEHICLE_E);
            }

            for (int i = 0; i < 4; i++)
            {
                if (!CHK_BIT(&pstExiting[u8Chn].RuleSwitch, i))
                    continue;

                SdkCp::ExitRegionParam_S::RuleParam_S stRule;

                for (int j = 0; j < 4; j++)
                {
                    stRule.vPoints.push_back({(unsigned short)(pstExiting[u8Chn].RuleLine[i * 4 + j].StartX * 10000 / 704),
                                              (unsigned short)(pstExiting[u8Chn].RuleLine[i * 4 + j].StartY * 10000 / 576)});
                    stRule.vPoints.push_back({(unsigned short)(pstExiting[u8Chn].RuleLine[i * 4 + j].EndX * 10000 / 704),
                                              (unsigned short)(pstExiting[u8Chn].RuleLine[i * 4 + j].EndY * 10000 / 576)});
                }

                stParam.vRuleParam.push_back(stRule);
            }

            SdkCp::SetParam(u8Chn, SdkCp::EXIT_REGION_PARAM_E, &stParam, bBlockWait);
        }
    }
#endif
}
 void SdkCpManage::SetParam(unsigned int u32Type, unsigned char u8ChnBit, const void *pParam, bool bBlockWait)
{
    for (unsigned char u8Chn = 0; u8Chn < GetMaxChnNum(); u8Chn++)
    {
        if (CHK_BIT(&u8ChnBit, u8Chn))
        {
            SetChnParam(u8Chn, u32Type, pParam, bBlockWait);
        }
    }
}
