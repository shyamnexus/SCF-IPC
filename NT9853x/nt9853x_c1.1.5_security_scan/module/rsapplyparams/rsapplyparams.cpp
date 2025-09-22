#include "rsapplyparams.h"
#ifdef _SUPPORT_INT_V3_
#include "intelligent.h"
#endif
#include "sdkcp_manage.h"
#include "sensormanage.h"
#include "ntpclient.h"
#include "alarmmanage.h"
#include "NewEventAlarm.h"
#include "systimemanage.h"
#include "log.h"
#ifdef _SUPPORT_EMAIL_
#include "emailmanage.h"
#endif
#include "timerpool.h"
#ifdef _SUPPORT_SNMPD_
#include "snmpdparamadapter.h"
#endif
#ifdef _SUPPORT_2D_PRIVACYZONE_CHANGE_
#include "privacyzone.h"
#endif
#ifdef _SUPPORT_FTP_
#include "ftpuploader.h"
#endif
#include "upgrade.h"
#include "recordmanage.h"
#include "lightsiren_manager.h"
#include "mainthread.h"
#include "mediamanage.h"
#include "commondevfunc.h"
#ifdef _SUPPORT_THERMAL_
#include "thermalmanage.h"
#include "thermalfunc.h"
#endif
#ifdef _SUPPORT_RTMP_
#include "rtmp_ipc_av.h"
#endif
#ifdef _SUPPORT_CORELIB_RTSP_
#include <rtsp/server/server.h>
#endif
#ifdef _SUPPORT_RS_CLOUD_
#include "rs_cloud.h"
#endif
#include "json_param_manage.h"
#ifdef _SUPPORT_DEVICE_LEDSTATUS_
#include "ledmanage.h"
#endif
#ifdef _SUPPORT_DEVICE_PTZ_CONSUMER_
#include "ptzmanage_consumer.h"
#endif
#ifdef _SUPPORT_INT_V3_
#include "httpapi_session.h"
#endif
#include "led.h"
#include "audioplay_user.h"

#include "product_category_manage.h"
RsApplyParams::RsApplyParams() : TaskQueue(IpcSysJsonPara::JPT_MAX * MAX_CHN_NUM)
{
}

/**
 * @brief   ApplyParams
  * @description
 
 */
void RsApplyParams::ApplyParams(const unsigned int u32ParamType, const void *pOld, const void *pNew,
                                const unsigned int u32ChnBit, bool bAddTask, bool bForceApply)
{
    if (!pOld || !pNew)
    {
        CDEBUG(DBG_COLOR_RED, "Null point");
        return;
    }
    else if (Upgrade::Instance()->IsUpgrading())
    {
        CDEBUG(DBG_COLOR_RED, "Device is upgrading .. ");
        return;
    }

    unsigned int u32ParamChangeChnBit = 0;
    unsigned int u32ParamSize = pIpcJParmManage().getParamstructSize(u32ParamType);
    if (u32ChnBit == 0)
    {
        if ((bForceApply == false) && (0 == memcmp(pOld, pNew, u32ParamSize)))
        {
            CDEBUG(DBG_COLOR_YELLOW, "Param [%d] not change, u32ParamSize = %u, do nothing ...", u32ParamType, u32ParamSize);
            return;
        }
    }
    else
    {
        
        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
            if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
            {
                if (bForceApply || memcmp((const char *)pOld + (s32Chn * u32ParamSize / MAX_CHN_NUM),
                                          (const char *)pNew + (s32Chn * u32ParamSize / MAX_CHN_NUM), u32ParamSize / MAX_CHN_NUM))
                {
                    SET_BIT_UNINT(&u32ParamChangeChnBit, s32Chn);
                }
            }
        }

        if (u32ParamChangeChnBit == 0)
        {
            CDEBUG(DBG_COLOR_YELLOW, "ChnBit = %u, Param [%d] not change, do nothing ...", u32ChnBit, u32ParamType);
            return;
        }
    }

    if (bAddTask)
    {
        ApplyTask_S *pstTask = new ApplyTask_S;
        pstTask->u32ParamType = u32ParamType;
        pstTask->u32ChnBit = u32ParamChangeChnBit;
        pstTask->pOld = std::shared_ptr<void>(malloc(u32ParamSize), free);
        pstTask->pNew = std::shared_ptr<void>(malloc(u32ParamSize), free);
        rs_memcpy_s(pstTask->pOld.get(), u32ParamSize, pOld, u32ParamSize);
        rs_memcpy_s(pstTask->pNew.get(), u32ParamSize, pNew, u32ParamSize);

        TaskQueue::addTask(pstTask);
    }
    else
    {
        AnalysisParamType(u32ParamType, pOld, pNew, u32ParamChangeChnBit);
    }
}

void RsApplyParams::taskDroped(Task *t)
{
    ApplyTask_S *pstTask = (ApplyTask_S *)t;
    CDEBUG(DBG_COLOR_RED, "[%u]ParamTypeTask droped!!!", pstTask->u32ParamType);
}

bool RsApplyParams::isRepeatTypeTask(Task *listTask, Task *newTask)
{
    ApplyTask_S *pstListTask = (ApplyTask_S *)listTask;
    ApplyTask_S *pstNewTask = (ApplyTask_S *)newTask;
    if ((pstListTask->u32ParamType == pstNewTask->u32ParamType) && (pstListTask->u32ChnBit == pstNewTask->u32ChnBit))
    {
        CDEBUG(DBG_COLOR_RED, "RepeatTypeTask:[%u], Repeatu32ChnBit[%u]", pstNewTask->u32ParamType, pstNewTask->u32ChnBit);
        return true;
    }
    return false;
}

int RsApplyParams::processTask(Task *t)
{
    ApplyTask_S *pstTask = (ApplyTask_S *)t;
    AnalysisParamType(pstTask->u32ParamType, pstTask->pOld.get(), pstTask->pNew.get(), pstTask->u32ChnBit);
    return 0;
}

/**
 * @brief   AnalysisParamType
  * @description
 
 */
void RsApplyParams::AnalysisParamType(const unsigned int u32ParamType, const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
    DEBUG("Start apply, ParamType = %u, ChnBit = %u", u32ParamType, u32ChnBit);

    
#ifdef _SUPPORT_INT_V3_
    unsigned int u32CloseIntChnBit = 0;
    if ((pIpcJParmManage().getFuncSwitch()->FishEyeResolutionEnable == 0) &&
        ((u32ParamType == IpcSysJsonPara::TYPE_SYSTEM_CAMERA) || (u32ParamType == IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT) ||
         (u32ParamType == IpcSysJsonPara::TYPE_RECORD_COLOR) || (u32ParamType == IpcSysJsonPara::TYPE_LIVE_COVER) ||
         (u32ParamType == IpcSysJsonPara::TYPE_SYSTEM_GENERAL) || (u32ParamType == IpcSysJsonPara::TYPE_LIVE_OSD)))
    {
        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
            if ((u32ChnBit == 0) || CHK_BIT_UNINT(&u32ChnBit, s32Chn))
            {
                CIntelligent::Instance()->ControlIntForImageChange(s32Chn, E_INT_CONTROL_OD, false);
                CIntelligent::Instance()->ControlIntForImageChange(s32Chn, E_INT_CONTROL_MD, false);
                SET_BIT_UNINT(&u32CloseIntChnBit, s32Chn);
            }
        }
    }
#endif

    
#ifdef _SUPPORT_THERMAL_
    bool bStopThermal = false;
    if ((u32ParamType == IpcSysJsonPara::TYPE_SYSTEM_GENERAL) || (u32ParamType == IpcSysJsonPara::TYPE_SYSTEM_CAMERA) ||
        (u32ParamType == IpcSysJsonPara::TYPE_STREAM_MAIN) || (u32ParamType == IpcSysJsonPara::TYPE_STREAM_SUB) ||
        (u32ParamType == IpcSysJsonPara::TYPE_STREAM_MOBILE) || (u32ParamType == IpcSysJsonPara::TYPE_LIVE_OSD) ||
        (u32ParamType == IpcSysJsonPara::TYPE_LIVE_COVER))
    {
        ThermalFunc::Instance()->DeInit();
        bStopThermal = true;
    }
#endif

    unsigned int u32ApplyChnBit = u32ChnBit;
    if (u32ChnBit == 0)
    {
        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
            SET_BIT_UNINT(&u32ApplyChnBit, s32Chn);
        }
    }

    switch (u32ParamType)
    {
    case IpcSysJsonPara::TYPE_SYSTEM_GENERAL:
        ApplyGeneralParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_SYSTEM_USER:
        ApplyUserParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_SYSTEM_NTP:
        ApplyNtpParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_SYSTEM_CAMERA:
        ApplyCameraParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT:
        ApplyCameraNightParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_SYSTEM_TEMR_CAMERA:
        ApplyCameraTempParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_STREAM_MAIN:
        ApplyMainStreamParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_STREAM_SUB:
        ApplySubStreamParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_STREAM_MOBILE:
        ApplyMobileStreamParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_STREAM_FOURTH:
        ApplyFourthStreamParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_STREAM_AREA:
        ApplyAreaStreamParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_RECORD_GENERAL:
        ApplyGeneralRecordParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_RECORD_COLOR:
        ApplyColorParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_BLACKWHITE_COLOR:
        ApplyBlackWhiteColorParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_RECORD_VOLUME:
        ApplyVolumeParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_LIVE_OSD:
        ApplyOsdParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_LIVE_COVER:
        ApplyCoverParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_NETWORK_GRNERAL:
        ApplyNetworkParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW:
        ApplyEmailParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_NETWORK_SNMP:
        ApplySnmpParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_NETWORK_RTSP:
        ApplyRtspParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_NETWORK_FTP_NEW:
        ApplyFtpParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_NETWORK_IPFILTER_NEW:
        ApplyIpFilterParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE:
        ApplyFtpUpgradeParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_ALARM_IO:
        ApplyIoParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_ALARM_MOTION:
        ApplyMotionParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_ALARM_PIR_MOTION:
        ApplyPirParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_ALARM_OD:
        ApplyOdParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_ALARM_PEA_LINE:
        ApplyLcdParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER:
        ApplyPidParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_ALARM_OSC:
        ApplySodParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_ALARM_PD:
        ApplyPdParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_ALARM_MULTITYPE:
        ApplyMultiTypeParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_ALARM_FD:
        ApplyFdParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_AIFACEATT:
        ApplyFattParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_ALARM_CC:
        ApplyCcParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_ALARM_HEATMAP:
        ApplyHeatMapParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_ALARM_CROWDAREA:
        ApplyCdParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_ALARM_CROWDQUE:
        ApplyQdParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_ALARM_LPD:
        ApplyLpdParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_STORAGE_DEVICE:
        ApplyStorageParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_FISHEYE_SET:
        ApplyFisheyeParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM:
        ApplyFloodLightParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_PREVIEW_CTRL:
        ApplyPreviewCtrlParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_NETWORK_HTTPS:
        ApplyHttpsParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_SOUND_DETECTION:
        ApplySoundDetectionParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_NAS_DEVICE:
        ApplyNasParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW:
        ApplyWifiParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_ALARM_EVENT:
        ApplyEventParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_ALARM_FIRE:
        ApplyFireParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_ALARM_MEASURE:
        ApplyMeasureParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_ALARM_RSD:
        ApplyRsdParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_AIFUNC_SCHEDULE:
        ApplyAiFuncScheduleParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_ALARM_INTRUSION:
        ApplyIntrusionParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE:
        ApplyRegionEntranceParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_ALARM_REGIONEXITING:
        ApplyRegionExitingParam(pOld, pNew, u32ApplyChnBit);
        break;
    case IpcSysJsonPara::TYPE_NETWORK_MULTICAST:
        ApplyMulticastParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_IEEE8021X:
        ApplyIEEE8021XParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_NETWORK_RTMP:
        ApplyRtmpParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM:
        ApplyConsumerInfoParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_BABYMODE:
        ApplyBabyModeParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_LEDSTATUS:
        ApplyLedStatusParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_PTZ_CONSUMER:
        ApplyPTZConsumerParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_DOORLOCK:
        ApplyDoorLockParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_NETWORK_RS485:
        ApplyRS485Param(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_NETWORK_WIEGAND:
        ApplyWiegandParam(pOld, pNew);
        break;
    case IpcSysJsonPara::TYPE_NETWORK_SIP:
        ApplySIPParam(pOld, pNew);
        break;
    }

    
#ifdef _SUPPORT_INT_V3_
    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32CloseIntChnBit, s32Chn))
        {
            CIntelligent::Instance()->ControlIntForImageChange(s32Chn, E_INT_CONTROL_OD, true);
            CIntelligent::Instance()->ControlIntForImageChange(s32Chn, E_INT_CONTROL_MD, true);
        }
    }
#endif

    
#ifdef _SUPPORT_THERMAL_
    if (bStopThermal)
    {
        ThermalFunc::Instance()->Init();
    }
#endif

    DEBUG("Finish apply, ParamType = %u, u32ApplyChnBit = %u", u32ParamType, u32ApplyChnBit);
}

void RsApplyParams::ApplyGeneralParam(const void *pOld, const void *pNew)
{
    IpcSysJsonPara::SysGeneralParam_t *pstOldParam = (IpcSysJsonPara::SysGeneralParam_t *)pOld;
    IpcSysJsonPara::SysGeneralParam_t *pstNewParam = (IpcSysJsonPara::SysGeneralParam_t *)pNew;

    if ((pstNewParam->DateMode != pstOldParam->DateMode) ||
        (pstNewParam->TimeMode != pstOldParam->TimeMode))
    {
        for (unsigned char u8Chn = 0; u8Chn < MAX_CHN_NUM; u8Chn++)
        {
            SdkCpManage::Instance()->SetChnParam(u8Chn, IpcSysJsonPara::TYPE_SYSTEM_GENERAL, pNew);
        }
    }
}

void RsApplyParams::ApplyUserParam(const void *pOld, const void *pNew)
{
    IpcSysJsonPara::UserParam_t *pstOldParam = (IpcSysJsonPara::UserParam_t *)pOld;
    IpcSysJsonPara::UserParam_t *pstNewParam = (IpcSysJsonPara::UserParam_t *)pNew;

    for (int ch = 0; ch < MAX_CHN_NUM; ch++) 
    {
        ALARM_INFO_S stUserAlarmInfo{};
        stUserAlarmInfo.AlarmType = USER_INFO_CHANGE_E;
        stUserAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
        stUserAlarmInfo.GeneralAlarm.u32ChannelBit = (1 << ch);
        stUserAlarmInfo.PreviewAlarm.chn = ch;
        newEventManage::instance().WriteAlarmIntoList(stUserAlarmInfo);
    }

    for (int i = 0; i < MAX_USER_NUM; i++)
    {
        if (memcmp(&pstOldParam[i], &pstNewParam[i], sizeof(pstNewParam[i])))
        {
            MainThread::Instance()->DelayGoAwayUser(pstOldParam, pstNewParam);
            break;
        }
    }
}

void RsApplyParams::ApplyNtpParam(const void *pOld, const void *pNew)
{
    IpcSysJsonPara::NtpParam_t *pstOldParam = (IpcSysJsonPara::NtpParam_t *)pOld;
    IpcSysJsonPara::NtpParam_t *pstNewParam = (IpcSysJsonPara::NtpParam_t *)pNew;

    if (pstOldParam->TimeZone != pstNewParam->TimeZone)
    {
        char s8TimeZone[32]{};
        if (GetTimeZoneStr(pstNewParam->TimeZone - 14, s8TimeZone, sizeof(s8TimeZone)) == 0)
        {
            if (setenv("TZ", s8TimeZone, 1))
            {
                CDEBUG(DBG_COLOR_RED, "setenv failed, s8TimeZone:%s", s8TimeZone);
            }

            tzset();
        }
    }

    if (pIpcJParmManage().getFuncSwitch()->NtpEnable && pstNewParam->NtpSwitch)
    {
        
        if (pstNewParam->NtpServer != 255)
        {
            if ((pstNewParam->NtpSwitch != pstOldParam->NtpSwitch) || (pstNewParam->NtpServer != pstOldParam->NtpServer) ||
                (pstNewParam->SyncPeriod != pstOldParam->SyncPeriod) || (pstNewParam->TimeZone != pstOldParam->TimeZone) ||
                (pstNewParam->NtpPort != pstOldParam->NtpPort))
            {
                
                NtpThread::Instance()->NtpDelayUpdateTime(1500, NULL, NULL);
            }
        }
        else 
        {
            if (memcmp(pstNewParam->NtpServAddr, pstOldParam->NtpServAddr, sizeof(pstNewParam->NtpServAddr)) ||
                (pstNewParam->NtpSwitch != pstOldParam->NtpSwitch) || (pstNewParam->NtpServer != pstOldParam->NtpServer) ||
                (pstNewParam->SyncPeriod != pstOldParam->SyncPeriod) || (pstNewParam->TimeZone != pstOldParam->TimeZone) ||
                (pstNewParam->NtpPort != pstOldParam->NtpPort))
            {
                
                NtpThread::Instance()->NtpDelayUpdateTime(1500, NULL, NULL);
            }
        }
    }
}

void RsApplyParams::ApplyCameraParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
    IpcSysJsonPara::CameraParam_t *pstOldParam = (IpcSysJsonPara::CameraParam_t *)pOld;
    IpcSysJsonPara::CameraParam_t *pstNewParam = (IpcSysJsonPara::CameraParam_t *)pNew;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            IpcSysJsonPara::CameraParam_t CameraParam[MAX_CHN_NUM]{}, CameraParamBp[MAX_CHN_NUM]{};
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, CameraParam);
            rs_memcpy_s(CameraParamBp, sizeof(CameraParamBp), CameraParam, sizeof(CameraParam));

            if (pIpcJParmManage().getFuncSwitch()->SupportHDPROFlickerCtrl)
            {
                if (((pstOldParam[s32Chn].FlickerCtrl == 3) || (pstOldParam[s32Chn].FlickerCtrl == 0)) &&
                    ((pstNewParam[s32Chn].FlickerCtrl == 1) || (pstNewParam[s32Chn].FlickerCtrl == 4)))
                {
                    if ((pstOldParam[s32Chn].ShutterSpeed == 3) || (pstOldParam[s32Chn].ShutterSpeed == 5) || (pstOldParam[s32Chn].ShutterSpeed == 7))
                    {
                        CameraParam[s32Chn].ShutterSpeed++; 
                    }

                    if (pIpcJParmManage().getFuncSwitch()->SupportPIRIS)
                    {
                        if (pstOldParam[s32Chn].ShutterSpeedMax == 3 || pstOldParam[s32Chn].ShutterSpeedMax == 5 || pstOldParam[s32Chn].ShutterSpeedMax == 7)
                        {
                            CameraParam[s32Chn].ShutterSpeedMax++;
                        }
                        if (pstOldParam[s32Chn].ShutterSpeedMin == 3 || pstOldParam[s32Chn].ShutterSpeedMin == 5 || pstOldParam[s32Chn].ShutterSpeedMin == 7)
                        {
                            CameraParam[s32Chn].ShutterSpeedMin++;
                        }
                    }
                }

                if (((pstOldParam[s32Chn].FlickerCtrl == 4) || (pstOldParam[s32Chn].FlickerCtrl == 1)) &&
                    ((pstNewParam[s32Chn].FlickerCtrl == 0) || (pstNewParam[s32Chn].FlickerCtrl == 3)))
                {
                    if (pstOldParam[s32Chn].ShutterSpeed == 2)
                    {
                        CameraParam[s32Chn].ShutterSpeed = 3; 
                    }

                    if ((pstOldParam[s32Chn].ShutterSpeed == 4) || (pstOldParam[s32Chn].ShutterSpeed == 6) || (pstOldParam[s32Chn].ShutterSpeed == 8))
                    {
                        CameraParam[s32Chn].ShutterSpeed--; 
                    }

                    if (pIpcJParmManage().getFuncSwitch()->SupportPIRIS)
                    {
                        if (pstOldParam[s32Chn].ShutterSpeedMax == 4 || pstOldParam[s32Chn].ShutterSpeedMax == 6 || pstOldParam[s32Chn].ShutterSpeedMax == 8)
                        {
                            CameraParam[s32Chn].ShutterSpeedMax--;
                        }
                        if (pstOldParam[s32Chn].ShutterSpeedMin == 4 || pstOldParam[s32Chn].ShutterSpeedMin == 6 || pstOldParam[s32Chn].ShutterSpeedMin == 8)
                        {
                            CameraParam[s32Chn].ShutterSpeedMin--;
                        }
                    }
                }

                if ((pstOldParam[s32Chn].FlickerCtrl == 2) && ((pstNewParam[s32Chn].FlickerCtrl == 0) || (pstNewParam[s32Chn].FlickerCtrl == 3)))
                {
                    if ((pstOldParam[s32Chn].ShutterSpeed != 3) && (pstOldParam[s32Chn].ShutterSpeed != 5) && (pstOldParam[s32Chn].ShutterSpeed != 7))
                    {
                        CameraParam[s32Chn].ShutterSpeed = 3;
                    }

                    if (pIpcJParmManage().getFuncSwitch()->SupportPIRIS)
                    {
                        if (pstOldParam[s32Chn].ShutterSpeedMax == 4 || pstOldParam[s32Chn].ShutterSpeedMax == 6 || pstOldParam[s32Chn].ShutterSpeedMax == 8)
                        {
                            CameraParam[s32Chn].ShutterSpeedMax--;
                        }
                        if (pstOldParam[s32Chn].ShutterSpeedMin == 4 || pstOldParam[s32Chn].ShutterSpeedMin == 6 || pstOldParam[s32Chn].ShutterSpeedMin == 8)
                        {
                            CameraParam[s32Chn].ShutterSpeedMin--;
                        }
                    }
                }

                if ((pstOldParam[s32Chn].FlickerCtrl == 2) && ((pstNewParam[s32Chn].FlickerCtrl == 4) || (pstNewParam[s32Chn].FlickerCtrl == 1)))
                {
                    if ((pstOldParam[s32Chn].ShutterSpeed != 4) && (pstOldParam[s32Chn].ShutterSpeed != 6) && (pstOldParam[s32Chn].ShutterSpeed != 8))
                    {
                        CameraParam[s32Chn].ShutterSpeed = 4;
                    }

                    if (pIpcJParmManage().getFuncSwitch()->SupportPIRIS)
                    {
                        if (pstOldParam[s32Chn].ShutterSpeedMax == 3 || pstOldParam[s32Chn].ShutterSpeedMax == 5 || pstOldParam[s32Chn].ShutterSpeedMax == 7)
                        {
                            CameraParam[s32Chn].ShutterSpeedMax++;
                        }
                        if (pstOldParam[s32Chn].ShutterSpeedMin == 3 || pstOldParam[s32Chn].ShutterSpeedMin == 5 || pstOldParam[s32Chn].ShutterSpeedMin == 7)
                        {
                            CameraParam[s32Chn].ShutterSpeedMin++;
                        }
                    }
                }
            }
            else
            {
                if ((pstOldParam[s32Chn].FlickerCtrl == 0) && (pstNewParam[s32Chn].FlickerCtrl == 1))
                {
                    if ((pstOldParam[s32Chn].ShutterSpeed == 3) || (pstOldParam[s32Chn].ShutterSpeed == 5) || (pstOldParam[s32Chn].ShutterSpeed == 7))
                    {
                        CameraParam[s32Chn].ShutterSpeed++; 
                    }

                    if (pIpcJParmManage().getFuncSwitch()->SupportPIRIS)
                    {
                        if (pstOldParam[s32Chn].ShutterSpeedMax == 3 || pstOldParam[s32Chn].ShutterSpeedMax == 5 || pstOldParam[s32Chn].ShutterSpeedMax == 7)
                        {
                            CameraParam[s32Chn].ShutterSpeedMax++;
                        }
                        if (pstOldParam[s32Chn].ShutterSpeedMin == 3 || pstOldParam[s32Chn].ShutterSpeedMin == 5 || pstOldParam[s32Chn].ShutterSpeedMin == 7)
                        {
                            CameraParam[s32Chn].ShutterSpeedMin++;
                        }
                    }
                }

                if ((pstOldParam[s32Chn].FlickerCtrl == 1) && (pstNewParam[s32Chn].FlickerCtrl == 0))
                {
                    if ((pstOldParam[s32Chn].ShutterSpeed == 4) || (pstOldParam[s32Chn].ShutterSpeed == 6) || (pstOldParam[s32Chn].ShutterSpeed == 8))
                    {
                        CameraParam[s32Chn].ShutterSpeed--; 
                    }

                    if (pIpcJParmManage().getFuncSwitch()->SupportPIRIS)
                    {
                        if (pstOldParam[s32Chn].ShutterSpeedMax == 4 || pstOldParam[s32Chn].ShutterSpeedMax == 6 || pstOldParam[s32Chn].ShutterSpeedMax == 8)
                        {
                            CameraParam[s32Chn].ShutterSpeedMax--;
                        }
                        if (pstOldParam[s32Chn].ShutterSpeedMin == 4 || pstOldParam[s32Chn].ShutterSpeedMin == 6 || pstOldParam[s32Chn].ShutterSpeedMin == 8)
                        {
                            CameraParam[s32Chn].ShutterSpeedMin--;
                        }
                    }
                }
            }

            if (memcmp(CameraParam, CameraParamBp, sizeof(CameraParam)))
            {
                unsigned int u32BitValue = 0;
                SET_BIT_UNINT(&u32BitValue, s32Chn);
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, CameraParam, u32BitValue, false);
            }

#if !defined(NOT_SUPPORT_CVBS) && defined(_SDK_NT98525_) || defined(_SDK_NT98528_) || defined(_SDK_NT98529_)
            if (pstNewParam[s32Chn].FlickerCtrl)
            {
                CommonDevFuncs::Instance()->configTP2802Device(true); 
            }
            else
            {
                CommonDevFuncs::Instance()->configTP2802Device(false);
            }
#endif

            
            if (pIpcJParmManage().getFuncSwitch()->SupportFullColorMode &&
                (pstOldParam[s32Chn].ImageSetting != pstNewParam[s32Chn].ImageSetting))
            {
                ALARM_INFO_S stAlarmInfo{};
                stAlarmInfo.AlarmType = STREAM_STATUS_CHANGE;
                stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
                stAlarmInfo.GeneralAlarm.s32Channel = s32Chn;
#if defined(_SUPPORT_THERMAL_)
                stAlarmInfo.GeneralAlarm.u32ChannelBit = (1 << s32Chn) + (1 << MAX_OPTICAL_CHN_NUM);
#else
                stAlarmInfo.GeneralAlarm.u32ChannelBit = (1 << s32Chn);
#endif
                newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
            }

#ifdef __PLATFORM_AX620__
            if ((SdkCp::WDR_E == SensorManage::Instance()->GetHdrType(s32Chn)) &&
                pstOldParam[s32Chn].DwdrMode != pstNewParam[s32Chn].DwdrMode)
            {
                AXIsp::Instance()->AX_COMMON_CHANGE_SNSMODE(pstNewParam[s32Chn].DwdrMode ? true : false);
            }

            if (pstOldParam[s32Chn].FlickerCtrl != pstNewParam[s32Chn].FlickerCtrl)
            {
                AXIsp::Instance()->ResetFPS((pstNewParam[s32Chn].FlickerCtrl == 1) ? 30 : 25);
            }
#endif

            if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
            {
                CIntfDomeManage::Instance()->CtrUpPictureFlipState();

                if (((pstNewParam[s32Chn].ShutterMode == 1) || (pstNewParam[s32Chn].ShutterMode == 3)) &&
                    (pstOldParam[s32Chn].IrisValue != pstNewParam[s32Chn].IrisValue))
                {
                    CIntfDomeManage::Instance()->CtrPirisSize(static_cast<DOME_IRIS_F_NO_E>(pstNewParam[s32Chn].IrisValue));
                }

                if (pstOldParam[s32Chn].MaxZoomRatio != pstNewParam[s32Chn].MaxZoomRatio)
                {
                    CIntfDomeManage::Instance()->SetDigitalZoomRate(pstNewParam[s32Chn].MaxZoomRatio);
                }
            }

            IrCutManage::Instance()->SetParam(s32Chn, pstNewParam);
        }
    }

    SdkCpManage::Instance()->SetParam(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, u32ChnBit, pNew);
    ApiSessionManage::instanc()->setImageoperation(false);
}

void RsApplyParams::ApplyCameraNightParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
    IpcSysJsonPara::CameraParam_t *pstOldParam = (IpcSysJsonPara::CameraParam_t *)pOld;
    IpcSysJsonPara::CameraParam_t *pstNewParam = (IpcSysJsonPara::CameraParam_t *)pNew;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            IpcSysJsonPara::CameraParam_t CameraParam[MAX_CHN_NUM]{}, CameraParamBp[MAX_CHN_NUM]{};
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, CameraParam);
            rs_memcpy_s(CameraParamBp, sizeof(CameraParamBp), CameraParam, sizeof(CameraParam));

            if ((pstOldParam[s32Chn].FlickerCtrl == 0) && (pstNewParam[s32Chn].FlickerCtrl == 1) &&
                ((pstNewParam[s32Chn].ShutterSpeed == 3) || (pstNewParam[s32Chn].ShutterSpeed == 5) || (pstNewParam[s32Chn].ShutterSpeed == 7)))
            {
                CameraParam[s32Chn].ShutterSpeed++; 
            }
            else if ((pstOldParam[s32Chn].FlickerCtrl == 1) && (pstNewParam[s32Chn].FlickerCtrl == 0) &&
                     ((pstNewParam[s32Chn].ShutterSpeed == 4) || (pstNewParam[s32Chn].ShutterSpeed == 6) || (pstNewParam[s32Chn].ShutterSpeed == 8)))
            {
                CameraParam[s32Chn].ShutterSpeed--; 
            }

            if (memcmp(CameraParam, CameraParamBp, sizeof(CameraParam)))
            {
                unsigned int u32BitValue = 0;
                SET_BIT_UNINT(&u32BitValue, s32Chn);
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, CameraParam, u32BitValue, false);
            }
        }
    }
}

void RsApplyParams::ApplyCameraTempParam(const void *pOld, const void *pNew)
{
#ifdef _SUPPORT_THERMAL_
    IpcSysJsonPara::ThermalCameraParam_t *pstOldParam = (IpcSysJsonPara::ThermalCameraParam_t *)pOld;
    IpcSysJsonPara::ThermalCameraParam_t *pstNewParam = (IpcSysJsonPara::ThermalCameraParam_t *)pNew;

    if ((pstOldParam->R2dNoiseReduction != pstNewParam->R2dNoiseReduction) ||
        (pstOldParam->R3dNoiseReduction != pstNewParam->R3dNoiseReduction) ||
        (pstOldParam->DetailEnhancement != pstNewParam->DetailEnhancement))
    {
        ThermalManage::Instance()->SetIspParam();
    }

    
    if ((pstOldParam->Fusiontype != pstNewParam->Fusiontype) ||
        (pstOldParam->HorizontalTrim != pstNewParam->HorizontalTrim) ||
        (pstOldParam->VerticalTrim != pstNewParam->VerticalTrim) ||
        (pstOldParam->FusionDistance != pstNewParam->FusionDistance))
    {
        ThermalFunc::Instance()->DeInit();
        ThermalFunc::Instance()->Init();
    }
#endif
}

void RsApplyParams::ApplyMainStreamParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
    IpcSysJsonPara::MainStreamParam_t *pstOldParam = (IpcSysJsonPara::MainStreamParam_t *)pOld;
    IpcSysJsonPara::MainStreamParam_t *pstNewParam = (IpcSysJsonPara::MainStreamParam_t *)pNew;

    IpcSysJsonPara::SubStreamParam_t stSubStreamParam[MAX_CHN_NUM]{};
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStreamParam);
    IpcSysJsonPara::MobileStreamParam_t stMobileStreamParam[MAX_CHN_NUM]{};
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, stMobileStreamParam);
#ifdef _SUPPORT_STREAM_FOURTH_
    IpcSysJsonPara::MobileStreamParam_t stFourthStreamParam[MAX_CHN_NUM]{};
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, stFourthStreamParam);
#endif

    const IpcSysJsonPara::CameraParam_t *pstCamera = NULL;
    GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            unsigned int u32SetChnBit = 0;
            SET_BIT_UNINT(&u32SetChnBit, s32Chn);

            unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(s32Chn, (tvsystem_t)pstCamera[s32Chn].FlickerCtrl,
                                                                         (Resolution_E)pstNewParam[s32Chn].Resolution);

            if (stSubStreamParam[s32Chn].Fps > u8MaxFps)
            {
                stSubStreamParam[s32Chn].Fps = u8MaxFps;
            }

            if (MediaManage::IsChnSupportMobileStream(s32Chn) && (stMobileStreamParam[s32Chn].Fps > u8MaxFps))
            {
                stMobileStreamParam[s32Chn].Fps = u8MaxFps;
            }

#ifdef _SUPPORT_STREAM_FOURTH_
            if (stFourthStreamParam[s32Chn].Fps > u8MaxFps)
            {
                stFourthStreamParam[s32Chn].Fps = u8MaxFps;
            }
#endif

            if (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_OV12895_9M)
            {
                if (pstNewParam[s32Chn].Resolution == RES_3840_3000)
                {
                    if ((stSubStreamParam[s32Chn].Resolution != RES_960P) && (stSubStreamParam[s32Chn].Resolution != RES_VGA))
                    {
                        stSubStreamParam[s32Chn].Resolution = RES_960P;
                    }

                    if (MediaManage::IsChnSupportMobileStream(s32Chn))
                        stMobileStreamParam[s32Chn].Resolution = RES_VGA;
                }
                else
                {
                    if ((stSubStreamParam[s32Chn].Resolution == RES_960P) || (stSubStreamParam[s32Chn].Resolution == RES_VGA))
                    {
                        stSubStreamParam[s32Chn].Resolution = RES_FE_1080;
                    }

                    if (MediaManage::IsChnSupportMobileStream(s32Chn) &&
                        (stMobileStreamParam[s32Chn].Resolution == RES_VGA))
                    {
                        stMobileStreamParam[s32Chn].Resolution = RES_FE_480;
                    }
                }
            }

            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStreamParam, u32SetChnBit, false);
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, stMobileStreamParam, u32SetChnBit, false);
#ifdef _SUPPORT_STREAM_FOURTH_
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, stFourthStreamParam, u32SetChnBit, false);
#endif

#ifdef __USE_FOCUS_AUTOFOCUS__
            if (pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
            {
                PTZ_FOCUS_AUTOFOCUS::Instance()->Focus_SetAFImage();
            }
#endif

            if (pstOldParam[s32Chn].Resolution != pstNewParam[s32Chn].Resolution)
            {
                Size_t resSize = GetImageSize(static_cast<Resolution_E>(pstNewParam[s32Chn].Resolution));
                CIntfDomeManage::Instance()->CtrSetPicInfo(resSize.w, resSize.h);
            }

#ifdef _SUPPORT_RTMP_
            if ((pstOldParam[s32Chn].Resolution != pstNewParam[s32Chn].Resolution) ||
                ((pstOldParam[s32Chn].VideoType != pstNewParam[s32Chn].VideoType) && pstNewParam[s32Chn].VideoType))
            {
                const IpcSysJsonPara::Rtmp_t *stRtmpParam = NULL;
                GetStructPtrM(stRtmpParam, IpcSysJsonPara::Rtmp_t, IpcSysJsonPara::TYPE_NETWORK_RTMP);
                if (stRtmpParam->rtmp_switch && stRtmpParam->stream_type == 0)
                {
                    Rtmp_push_av::Instance()->m_refreshRtmp = 1;
                }
            }
#endif

            if (pstOldParam[s32Chn].AudioSwitch != pstNewParam[s32Chn].AudioSwitch)
            {
                ALARM_INFO_S stAlarmInfo{};
                stAlarmInfo.AlarmType = ALARM_AUDIO_PLAY_E;
                stAlarmInfo.StreamAudioChange.s32Channel = s32Chn;
                stAlarmInfo.StreamAudioChange.MainAudioSwitch = pstNewParam[s32Chn].AudioSwitch;
                stAlarmInfo.StreamAudioChange.SubAudioSwitch = stSubStreamParam[s32Chn].AudioSwitch;

                if (MediaManage::IsChnSupportMobileStream(s32Chn))
                {
                    stAlarmInfo.StreamAudioChange.MobAudioSwitch = stMobileStreamParam[s32Chn].AudioSwitch;
                }

                newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
            }
        }
    }

    MainThread::Instance()->StopRecordThread();

    SdkCpManage::Instance()->SetParam(IpcSysJsonPara::TYPE_STREAM_MAIN, u32ChnBit, pNew);

    MainThread::Instance()->StartRecordThread();
}

void RsApplyParams::ApplySubStreamParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
    IpcSysJsonPara::SubStreamParam_t *pstOldParam = (IpcSysJsonPara::SubStreamParam_t *)pOld;
    IpcSysJsonPara::SubStreamParam_t *pstNewParam = (IpcSysJsonPara::SubStreamParam_t *)pNew;

    MainThread::Instance()->StopRecordThread();

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
#ifdef _SUPPORT_RTMP_
            if ((pstOldParam[s32Chn].Resolution != pstNewParam[s32Chn].Resolution) ||
                ((pstOldParam[s32Chn].VideoType != pstNewParam[s32Chn].VideoType) && pstNewParam[s32Chn].VideoType))
            {
                const IpcSysJsonPara::Rtmp_t *stRtmpParam = NULL;
                GetStructPtrM(stRtmpParam, IpcSysJsonPara::Rtmp_t, IpcSysJsonPara::TYPE_NETWORK_RTMP);
                if (stRtmpParam->rtmp_switch && stRtmpParam->stream_type == 1)
                {
                    Rtmp_push_av::Instance()->m_refreshRtmp = 1;
                }
            }
#endif

            if (pstOldParam[s32Chn].AudioSwitch != pstNewParam[s32Chn].AudioSwitch)
            {
                ALARM_INFO_S stAlarmInfo{};
                stAlarmInfo.AlarmType = ALARM_AUDIO_PLAY_E;

                const IpcSysJsonPara::MainStreamParam_t *pstMainStreamEffect = NULL;
                GetStructPtrM(pstMainStreamEffect, IpcSysJsonPara::MainStreamParam_t,
                              MediaManage::Instance()->GetAlarmStreamState() ? IpcSysJsonPara::TYPE_STREAM_ALARM
                                                                             : IpcSysJsonPara::TYPE_STREAM_MAIN);

                stAlarmInfo.StreamAudioChange.s32Channel = s32Chn;
                stAlarmInfo.StreamAudioChange.MainAudioSwitch = pstMainStreamEffect[s32Chn].AudioSwitch;
                stAlarmInfo.StreamAudioChange.SubAudioSwitch = pstNewParam[s32Chn].AudioSwitch;

                if (MediaManage::IsChnSupportMobileStream(s32Chn))
                {
                    const IpcSysJsonPara::MobileStreamParam_t *pstMobileStream = NULL;
                    GetStructPtrM(pstMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);
                    stAlarmInfo.StreamAudioChange.MobAudioSwitch = pstMobileStream[s32Chn].AudioSwitch;
                }

                newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
            }
        }
    }

    SdkCpManage::Instance()->SetParam(IpcSysJsonPara::TYPE_STREAM_SUB, u32ChnBit, pNew);

    MainThread::Instance()->StartRecordThread();
}

void RsApplyParams::ApplyMobileStreamParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
    IpcSysJsonPara::MobileStreamParam_t *pstOldParam = (IpcSysJsonPara::MobileStreamParam_t *)pOld;
    IpcSysJsonPara::MobileStreamParam_t *pstNewParam = (IpcSysJsonPara::MobileStreamParam_t *)pNew;

    MainThread::Instance()->StopRecordThread();

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (false == MediaManage::IsChnSupportMobileStream(s32Chn))
        {
            continue;
        }

        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            if (pstOldParam[s32Chn].AudioSwitch != pstNewParam[s32Chn].AudioSwitch)
            {
                ALARM_INFO_S stAlarmInfo{};
                stAlarmInfo.AlarmType = ALARM_AUDIO_PLAY_E;

                const IpcSysJsonPara::MainStreamParam_t *pstMainStreamEffect = NULL;
                GetStructPtrM(pstMainStreamEffect, IpcSysJsonPara::MainStreamParam_t,
                              MediaManage::Instance()->GetAlarmStreamState() ? IpcSysJsonPara::TYPE_STREAM_ALARM
                                                                             : IpcSysJsonPara::TYPE_STREAM_MAIN);

                stAlarmInfo.StreamAudioChange.s32Channel = s32Chn;
                stAlarmInfo.StreamAudioChange.MainAudioSwitch = pstMainStreamEffect[s32Chn].AudioSwitch;
                const IpcSysJsonPara::SubStreamParam_t *pstSubStream = NULL;
                GetStructPtrM(pstSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
                stAlarmInfo.StreamAudioChange.SubAudioSwitch = pstSubStream[s32Chn].AudioSwitch;
                stAlarmInfo.StreamAudioChange.MobAudioSwitch = pstNewParam[s32Chn].AudioSwitch;
                newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
            }
        }
    }

    SdkCpManage::Instance()->SetParam(IpcSysJsonPara::TYPE_STREAM_MOBILE, u32ChnBit, pNew);

    MainThread::Instance()->StartRecordThread();
}

void RsApplyParams::ApplyFourthStreamParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
#ifdef _SUPPORT_STREAM_FOURTH_
    MainThread::Instance()->StopRecordThread();

    SdkCpManage::Instance()->SetParam(IpcSysJsonPara::TYPE_STREAM_FOUR, u32ChnBit, pNew);

    MainThread::Instance()->StartRecordThread();
#endif
}

void RsApplyParams::ApplyAreaStreamParam(const void *pOld, const void *pNew)
{
}

void RsApplyParams::ApplyGeneralRecordParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
    IpcSysJsonPara::RecGeneralParam_t *pstOldParam = (IpcSysJsonPara::RecGeneralParam_t *)pOld;
    IpcSysJsonPara::RecGeneralParam_t *pstNewParam = (IpcSysJsonPara::RecGeneralParam_t *)pNew;

    bool bReStartRecord = false;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            if (pstNewParam[s32Chn].RecStreamMode != pstOldParam[s32Chn].RecStreamMode)
            {
                
#ifdef _SUPPORT_STREAM_THUMBNAIL_
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_STREAM_MAIN);
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_STREAM_SUB);
#endif

                if (pstNewParam[s32Chn].ChnSwitch == SWITCH_ON)
                {
                    bReStartRecord = true;
                }
            }
        }
    }

    if (bReStartRecord)
    {
        MainThread::Instance()->StopRecordThread();
        MainThread::Instance()->StartRecordThread();
    }
}

void RsApplyParams::ApplyColorParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
    IpcSysJsonPara::ColorParam_t *pstOldParam = (IpcSysJsonPara::ColorParam_t *)pOld;
    IpcSysJsonPara::ColorParam_t *pstNewParam = (IpcSysJsonPara::ColorParam_t *)pNew;

#ifdef _SUPPORT_THERMAL_
    if (CHK_BIT_UNINT(&u32ChnBit, 1))
    {
        ThermalManage::Instance()->SetIspParam();

        if (pstNewParam[s32Chn].Palette != pstOldParam[s32Chn].Palette)
        {
            ThermalFunc::Instance()->UpdateDrawOsd(true);
            ThermalFunc::Instance()->UpdateDrawOsd();
        }
    }
#endif

    SdkCpManage::Instance()->SetParam(IpcSysJsonPara::TYPE_RECORD_COLOR, u32ChnBit, pNew);
}

void RsApplyParams::ApplyBlackWhiteColorParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
}

void RsApplyParams::ApplyVolumeParam(const void *pOld, const void *pNew)
{
    IpcSysJsonPara::VolumeParam_t *pstOldParam = (IpcSysJsonPara::VolumeParam_t *)pOld;
    IpcSysJsonPara::VolumeParam_t *pstNewParam = (IpcSysJsonPara::VolumeParam_t *)pNew;

    SdkCpManage::Instance()->SetChnParam(0, IpcSysJsonPara::TYPE_RECORD_VOLUME, pNew);

#if defined(__PLATFORM_AX620__)
    if (pIpcJParmManage().getFuncSwitch()->MicAndLineEnable &&
        pstNewParam->AudioIn != pstOldParam->AudioIn)
    {
        Cmder::system("/usr/local/bin/tinymix -D 0 set 0 0 0");
        Cmder::system("/usr/local/bin/tinymix -D 0 set 10 0 0");
        Cmder::system("/usr/local/bin/tinymix -D 0 set 9 0 0");
        Cmder::system("/usr/local/bin/tinymix -D 0 set 8 0 0");
        Cmder::system("/usr/local/bin/tinymix -D 0 set 11 0 0");
        if (pstNew->AudioIn)
        {
            Cmder::system("/usr/local/bin/tinymix set 15 0;/usr/local/bin/tinymix set 14 0"); // Line In
        }
        else
        {
            Cmder::system("/usr/local/bin/tinymix set 15 1;/usr/local/bin/tinymix set 14 1"); // Mic In
        }
    }
#endif

    const IpcSysJsonPara::RtspParam_t *pstRtsp = NULL;
    GetStructPtrM(pstRtsp, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);
    if ((pstNewParam->Audiotype != pstOldParam->Audiotype) && pIpcJParmManage().getFuncSwitch()->RtspEnable && pstRtsp->RtspSwitch)
    {
        MainThread::Instance()->InitRtsp(RS_TRUE);
    }

    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag || pIpcJParmManage().getFuncSwitch()->SMDFloodLightFlag ||
        pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        const IpcSysJsonPara::PreviewCtrl_t *pstPreviewCtrl = NULL;
        GetStructPtrM(pstPreviewCtrl, IpcSysJsonPara::PreviewCtrl_t, IpcSysJsonPara::TYPE_PREVIEW_CTRL);

        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
            ALARM_INFO_S stAlarmInfo{};
            stAlarmInfo.AlarmType = PREVIEW_CONFIG_E;
            stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
            stAlarmInfo.PreviewAlarm.StructSize = sizeof(IpcSysJsonPara::PreviewCtrl_t);
            stAlarmInfo.PreviewAlarm.chn = s32Chn;
            stAlarmInfo.GeneralAlarm.u32ChannelBit = (1 << s32Chn);
            stAlarmInfo.PreviewAlarm.FlashLight = pstPreviewCtrl[0].FlashLight;
            stAlarmInfo.PreviewAlarm.AudioAlarmSwitch = pstPreviewCtrl[0].AudioAlarmSwitch;
            stAlarmInfo.PreviewAlarm.FloodLightMode = pstPreviewCtrl[0].FloodLightMode;
            stAlarmInfo.PreviewAlarm.FloodLightValue = pstPreviewCtrl[0].FloodLightValue;
            stAlarmInfo.PreviewAlarm.LineOutVolume = pstNewParam->SirenVolume;
            stAlarmInfo.PreviewAlarm.EnforcerLightSwitch = pstPreviewCtrl[0].EnforcerLightSwitch;
            newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
        }
    }
}

#ifdef _SUPPORT_PIC_PRIVACY_
 static void PrivacyModeWriteList(unsigned char u8Chn, const IpcSysJsonPara::OSDParam_t *pstOldParam, const IpcSysJsonPara::OSDParam_t *pstNewParam)
{
    if (pIpcJParmManage().getFuncSwitch()->SupportInprivateMode &&
        (pstOldParam->OSDSwitch != pstNewParam->OSDSwitch))
    {
        ALARM_INFO_S stPreviewAlarmInfo{}, stLiveStatAlarmInfo{};
        stPreviewAlarmInfo.AlarmType = PREVIEW_CONTROL_BTN_E;
        stPreviewAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
        stPreviewAlarmInfo.GeneralAlarm.u32ChannelBit = (1 << u8Chn);
        stPreviewAlarmInfo.PreviewAlarm.chn = u8Chn;
        stPreviewAlarmInfo.PreviewAlarm.PrivacyProtectionSwitch = pstNewParam->OSDSwitch;
        newEventManage::instance().WriteAlarmIntoList(stPreviewAlarmInfo);

        stLiveStatAlarmInfo.AlarmType = STREAM_STATUS_CHANGE;
        stLiveStatAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
        stLiveStatAlarmInfo.RebootResCode = REBOOT_CODE_UNDEF;
        newEventManage::instance().WriteAlarmIntoList(stLiveStatAlarmInfo);
#ifdef _SUPPORT_RS_CLOUD_
        RsCloud::Instance()->PushDevStatus(); 
#endif

#ifdef _SUPPORT_DEVICE_PTZ_CONSUMER_
        ReadOnlyparam_t stReadOnly;
        pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnly);

        
        if (pstOldParam->OSDSwitch)
        {
            if (0 == strcmp(stReadOnly.ProductCode, "RPW1B"))
            {
                PtzManage_Consumer::Instance()->HandlePrivacyMode();
            }
            RsCloud::Instance()->PushDevStatus();
        }
        else
        {
            RsCloud::Instance()->PushDevStatus();

            if (0 == strcmp(stReadOnly.ProductCode, "RPW1B"))
            {
                PtzManage_Consumer::Instance()->HandlePrivacyMode();
            }
        }
#endif
    }
}
#endif

void RsApplyParams::ApplyOsdParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
    IpcSysJsonPara::OSDParam_t(*pstOldParam)[MAX_OSD_NUM] = (IpcSysJsonPara::OSDParam_t(*)[MAX_OSD_NUM])pOld;
    IpcSysJsonPara::OSDParam_t(*pstNewParam)[MAX_OSD_NUM] = (IpcSysJsonPara::OSDParam_t(*)[MAX_OSD_NUM])pNew;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
#ifdef _SUPPORT_PIC_PRIVACY_
            if (pIpcJParmManage().getFuncSwitch()->SupportInprivateMode &&
                (pstOldParam[s32Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch != pstNewParam[s32Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch))
            {
                
                SdkCpManage::Instance()->SetChnParam(0, IpcSysJsonPara::TYPE_SOUND_DETECTION, NULL,
                                                     pstNewParam[s32Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch ? false : true);
                SdkCpManage::Instance()->SetChnParam(0, IpcSysJsonPara::TYPE_ALARM_RSD, NULL,
                                                     pstNewParam[s32Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch ? false : true);
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_OD, NULL,
                                                     pstNewParam[s32Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch ? false : true);
                if (pstNewParam[s32Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch == 0)
                {
                    AlarmManage::Instance()->ReleaseAlarm(ALARM_SOUND_DETECTION);
                    AlarmManage::Instance()->ReleaseAlarm(ALARM_RSD);
                    AlarmManage::Instance()->ReleaseAlarm(ALARM_OD, s32Chn);
                }
                 if (pstNewParam[s32Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch)
                {
                    PrivacyModeWriteList(s32Chn, &pstOldParam[s32Chn][OSD_CHN_PRIVACY_PIC], &pstNewParam[s32Chn][OSD_CHN_PRIVACY_PIC]);
                    SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_LIVE_COVER);
                    SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_LIVE_OSD, pNew);
                }
                else
                {
                    SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_LIVE_OSD, pNew, true);
                    SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_LIVE_COVER, NULL, true);
                    MediaManage::StreamForceIFrame(s32Chn, MENC_TYPE_BIGSTREAM);
                    MediaManage::StreamForceIFrame(s32Chn, MENC_TYPE_SMALLSTREAM);
                    MediaManage::StreamForceIFrame(s32Chn, MENC_TYPE_MOBILESTREAM);
                    PrivacyModeWriteList(s32Chn, &pstOldParam[s32Chn][OSD_CHN_PRIVACY_PIC], &pstNewParam[s32Chn][OSD_CHN_PRIVACY_PIC]);
                }
            }
            else
#endif
            {
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_LIVE_COVER);
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_LIVE_OSD, pNew);
            }

            if (memcmp((void *)pstOldParam[s32Chn][OSD_CHN_NAME].Content,
                       (void *)pstNewParam[s32Chn][OSD_CHN_NAME].Content,
                       sizeof(pstOldParam[s32Chn][OSD_CHN_NAME].Content)))
            {
                #ifdef _SUPPORT_RS_CLOUD_
                if(ProductCategoryManage::Instance()->IsSupportCloud())
                {
                    RsCloud::Instance()->changeDevInfo();
                }
                #endif
                 
                ALARM_INFO_S stAlarmInfo{};
                stAlarmInfo.AlarmType = CHNNAME_CHANGE_E;
                stAlarmInfo.ChnNameChangeAlarm.chn = s32Chn;
                rs_memcpy_s(stAlarmInfo.ChnNameChangeAlarm.ChnName, sizeof(pstNewParam[s32Chn][OSD_CHN_NAME].Content),
                            pstNewParam[s32Chn][OSD_CHN_NAME].Content, sizeof(pstNewParam[s32Chn][OSD_CHN_NAME].Content));
                newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
            }
        }
    }
}

void RsApplyParams::ApplyCoverParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
#ifdef _SUPPORT_2D_PRIVACYZONE_CHANGE_
    if (pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable)
    {
        const IpcSysJsonPara::CoverParam_t(*pstOld)[MAX_COVER_NUM] = (const IpcSysJsonPara::CoverParam_t(*)[MAX_COVER_NUM])pOld;
        const IpcSysJsonPara::CoverParam_t(*pstNew)[MAX_COVER_NUM] = (const IpcSysJsonPara::CoverParam_t(*)[MAX_COVER_NUM])pNew;

        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
            if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
            {
                unsigned char u8IndexBit = 0;
                for (unsigned char u8Index = 0; u8Index < MAX_COVER_NUM; u8Index++)
                {
                    if (memcmp(&pstNew[s32Chn][u8Index].Rect, &pstOld[s32Chn][u8Index].Rect, sizeof(pstNew[s32Chn][u8Index].Rect)) ||
                        (pstNew[s32Chn][u8Index].BallZoom != pstOld[s32Chn][u8Index].BallZoom))
                    {
                        SET_BIT(&u8IndexBit, u8Index);
                    }
                }

                PrivacyZone::Instance()->SavePrivacyZoneParam(s32Chn, u8IndexBit);
            }
        }
    }
    else
#endif
    {
        SdkCpManage::Instance()->SetParam(IpcSysJsonPara::TYPE_LIVE_COVER, u32ChnBit, pNew);
    }
}

void RsApplyParams::ApplyNetworkParam(const void *pOld, const void *pNew)
{
    IpcSysJsonPara::NetGeneralParam_t *pstOldParam = (IpcSysJsonPara::NetGeneralParam_t *)pOld;
    IpcSysJsonPara::NetGeneralParam_t *pstNewParam = (IpcSysJsonPara::NetGeneralParam_t *)pNew;

    if ((pstOldParam->NetworkMode != pstNewParam->NetworkMode) &&
        pIpcJParmManage().getFuncSwitch()->LogEnable)
    {
        IpcLog_t stLog{};
        stLog.MainType = LOG_NETWORK;
        stLog.SubType = NET_CHANGEMODE;
        stLog.Operation = NETWORK_CHANGEMODE;
        Log::Instance()->WriteLog(stLog);
    }
    if(pstOldParam->httpEnable != pstNewParam->httpEnable)
    {
        MainThread::Instance()->StopHttp();
    }
}

void RsApplyParams::ApplyEmailParam(const void *pOld, const void *pNew)
{
#ifdef _SUPPORT_EMAIL_
    IpcSysJsonPara::NewEmailParam_t *pstOldParam = (IpcSysJsonPara::NewEmailParam_t *)pOld;
    IpcSysJsonPara::NewEmailParam_t *pstNewParam = (IpcSysJsonPara::NewEmailParam_t *)pNew;
    EmailManage::Instance()->UpdateEmailParam();
#ifdef _SUPPORT_OUTLOOK_EMAIL_
    if ((pstOldParam->EmailSwitch != pstNewParam->EmailSwitch) || (pstOldParam->EmailType != pstNewParam->EmailType))
    {
        if (pstNewParam->EmailSwitch && pstNewParam->EmailType == 0)
            EmailManage::Instance()->m_pstOutlookEmail->enableOutlookEmail();
        else
            EmailManage::Instance()->m_pstOutlookEmail->disableOutlookEmail();
    }
#endif
#endif
}

void RsApplyParams::ApplySnmpParam(const void *pOld, const void *pNew)
{
#ifdef _SUPPORT_SNMPD_
    SnmpdParamAdapter::Instance()->Snmpdconfig(pNew);
#endif
}

void RsApplyParams::ApplyRtspParam(const void *pOld, const void *pNew)
{
    IpcSysJsonPara::RtspParam_t *pstNewParam = (IpcSysJsonPara::RtspParam_t *)pNew;
    if (pstNewParam->RtspSwitch)
    {
        MainThread::Instance()->InitRtsp(RS_TRUE);
    }
    else
    {
        MainThread::Instance()->DeInitRtsp();
    }

#ifdef _SUPPORT_IPEYE_
    if (pIpcJParmManage().getFuncSwitch()->IPEYEEnable)
    {
        MainThread::Instance()->SetIPEyeStatus(pstNewParam);
    }
#endif
}

void RsApplyParams::ApplyFtpParam(const void *pOld, const void *pNew)
{
#ifdef _SUPPORT_FTP_
    IpcSysJsonPara::NewFtpParam_t *pstNewParam = (IpcSysJsonPara::NewFtpParam_t *)pNew;

    FtpSet_t stFtpParam{};
    rs_memcpy_s(stFtpParam.FtpLoginName, sizeof(stFtpParam.FtpLoginName), pstNewParam->FtpLoginName, sizeof(pstNewParam->FtpLoginName));
    rs_memcpy_s(stFtpParam.FtpLoginPwd, sizeof(stFtpParam.FtpLoginPwd), pstNewParam->FtpLoginPwd, sizeof(pstNewParam->FtpLoginPwd));
    rs_memcpy_s(stFtpParam.FtpIpAddr, sizeof(stFtpParam.FtpIpAddr), pstNewParam->FtpServer, sizeof(pstNewParam->FtpServer));
    rs_memcpy_s(stFtpParam.PicFilePath, sizeof(stFtpParam.PicFilePath), pstNewParam->FilePath, sizeof(pstNewParam->FilePath));
    stFtpParam.EnableFtp = pstNewParam->FtpSwitch;
    stFtpParam.FtpPort = pstNewParam->FtpPort;
    stFtpParam.FtpType = pstNewParam->FtpMode;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        
#ifdef _SUPPORT_THERMAL_
        if (s32Chn == 1)
        {
            stFtpParam.PicResolution[s32Chn] = RES_720P;
        }
        else
#endif
        {
#if defined(_SDK_SC327DE_128M_) || defined(__PLATFORM_MTK_SSC335X__) || defined(_SDK_SC338Q_64M_)
            stFtpParam.PicResolution[s32Chn] = RES_720P;
#else
            stFtpParam.PicResolution[s32Chn] = RES_1080P;
#endif
        }
    }

    FtpUploader::SetParam(stFtpParam, pIpcJParmManage().getFuncSwitch()->NTSCFormat);
#endif
}

void RsApplyParams::ApplyIpFilterParam(const void *pOld, const void *pNew)
{
#if !defined(__PLATFORM_MTK_SSC335X__) && !defined(_SDK_FLASH_8M_)
    IpcSysJsonPara::NewIPFilterParam_t *pstNewParam = (IpcSysJsonPara::NewIPFilterParam_t *)pNew;
    MainThread::Instance()->NewIPFilterSet(pstNewParam);
#endif
}

void RsApplyParams::ApplyFtpUpgradeParam(const void *pOld, const void *pNew)
{
#ifdef _SUPPORT_FTPUPGRADE_
    IpcSysJsonPara::FtpUpgradeParam_t *pstOldParam = (IpcSysJsonPara::FtpUpgradeParam_t *)pOld;
    IpcSysJsonPara::FtpUpgradeParam_t *pstNewParam = (IpcSysJsonPara::FtpUpgradeParam_t *)pNew;

    if (pstOldParam->FtpAutoTestSwitch == 0 && pstNewParam->FtpAutoTestSwitch)
    {
        Upgrade::Instance()->StartCheckServerFirmwareVersion();
    }
    else if (pstOldParam->FtpAutoTestSwitch && pstNewParam->FtpAutoTestSwitch == 0 &&
             Upgrade::Instance()->m_checkServerUpgradeTimerId != 0)
    {
        TimerPool::killTimer(Upgrade::Instance()->m_checkServerUpgradeTimerId);
        Upgrade::Instance()->m_checkServerUpgradeTimerId = 0;
        Upgrade::Instance()->m_serverHaveNewVersion = RS_FALSE;
    }
    #ifdef _SUPPORT_RS_CLOUD_
	if(pstOldParam->FtpAutoTestSwitch != pstNewParam->FtpAutoTestSwitch && ProductCategoryManage::Instance()->IsSupportCloud())
		RsCloud::Instance()->PushDevStatus();
	#endif
#endif
}

void RsApplyParams::ApplyIoParam(const void *pOld, const void *pNew)
{
    IpcSysJsonPara::IOParam_t *pstOldParam = (IpcSysJsonPara::IOParam_t *)pOld;
    IpcSysJsonPara::IOParam_t *pstNewParam = (IpcSysJsonPara::IOParam_t *)pNew;

    for (int s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum; s32Index++)
    {
        if ((pstOldParam[s32Index].IoAlarmSet != pstNewParam[s32Index].IoAlarmSet) &&
            (2 == pstNewParam[s32Index].IoAlarmSet))
        {
            AlarmManage::Instance()->ReleaseAlarm(ALARM_IO, s32Index);
        }
    }
}

void RsApplyParams::ApplyMotionParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
    IpcSysJsonPara::MotionParam_t *pstOldParam = (IpcSysJsonPara::MotionParam_t *)pOld;
    IpcSysJsonPara::MotionParam_t *pstNewParam = (IpcSysJsonPara::MotionParam_t *)pNew;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
#ifdef _SUPPORT_INT_V3_
            
            if (((pstNewParam[s32Chn].TargetType != pstOldParam[s32Chn].TargetType) ||
                 (pstNewParam[s32Chn].MotionSwitch != pstOldParam[s32Chn].MotionSwitch)) &&
                CIntelligent::Instance()->NeedHandleIntFps(s32Chn))
            {
                CIntelligent::Instance()->HandleIntFps(s32Chn);
            }
#endif

            char s8EmptyRegion[200]{};
            if (((pstNewParam[s32Chn].MotionSwitch != pstOldParam[s32Chn].MotionSwitch) &&
                 (0 == pstNewParam[s32Chn].MotionSwitch)) ||
                (0 == memcmp(s8EmptyRegion, pstNewParam[s32Chn].RegionSetting, sizeof(pstNewParam[s32Chn].RegionSetting))))
            {
                
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_MOTION, pNew, true);
                AlarmManage::Instance()->ReleaseAlarm(ALARM_MOTION, s32Chn);
            }
            else
            {
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_MOTION, pNew);
            }
        }
    }
}

void RsApplyParams::ApplyPirParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
    IpcSysJsonPara::MotionPirParam_t *pstOldParam = (IpcSysJsonPara::MotionPirParam_t *)pOld;
    IpcSysJsonPara::MotionPirParam_t *pstNewParam = (IpcSysJsonPara::MotionPirParam_t *)pNew;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            char s8EmptyRegion[200]{};
            if (((pstNewParam[s32Chn].MotionPirSwitch != pstOldParam[s32Chn].MotionPirSwitch) &&
                 (0 == pstNewParam[s32Chn].MotionPirSwitch)) ||
                (0 == memcmp(s8EmptyRegion, pstNewParam[s32Chn].RegionSetting, sizeof(pstNewParam[s32Chn].RegionSetting))))
            {
                
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, pNew, true);
                AlarmManage::Instance()->ReleaseAlarm(ALARM_MOTION_PIR, s32Chn);
            }
            else
            {
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, pNew);
            }
        }
    }
}

void RsApplyParams::ApplyOdParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
    IpcSysJsonPara::ODParam_t *pstOldParam = (IpcSysJsonPara::ODParam_t *)pOld;
    IpcSysJsonPara::ODParam_t *pstNewParam = (IpcSysJsonPara::ODParam_t *)pNew;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            
            if ((pstNewParam[s32Chn].ODSwitch != pstOldParam[s32Chn].ODSwitch) && CIntelligent::Instance()->NeedHandleIntFps(s32Chn))
            {
                CIntelligent::Instance()->HandleIntFps(s32Chn);
            }

            if ((pstNewParam[s32Chn].ODSwitch != pstOldParam[s32Chn].ODSwitch) && (0 == pstNewParam[s32Chn].ODSwitch))
            {
                
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_OD, pNew, true);
                AlarmManage::Instance()->ReleaseAlarm(ALARM_OD, s32Chn);
            }
            else
            {
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_OD, pNew);
            }
        }
    }
}

void RsApplyParams::ApplyLcdParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
#ifdef _SUPPORT_INT_V3_
    IpcSysJsonPara::PerimeterLineParam_t *pstOldParam = (IpcSysJsonPara::PerimeterLineParam_t *)pOld;
    IpcSysJsonPara::PerimeterLineParam_t *pstNewParam = (IpcSysJsonPara::PerimeterLineParam_t *)pNew;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            
            if ((pstNewParam[s32Chn].ChnSwitch != pstOldParam[s32Chn].ChnSwitch) && CIntelligent::Instance()->NeedHandleIntFps(s32Chn))
            {
                CIntelligent::Instance()->HandleIntFps(s32Chn);
            }

            Line_t stEmptyRegion[32]{};
            if (((pstOldParam[s32Chn].ChnSwitch != pstNewParam[s32Chn].ChnSwitch) &&
                 (0 == pstNewParam[s32Chn].ChnSwitch)) ||
                (pstNewParam[s32Chn].RuleSwitch == 0) ||
                (0 == memcmp(stEmptyRegion, pstNewParam[s32Chn].RuleLine, sizeof(pstNewParam[s32Chn].RuleLine))))
            {
                
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_PEA_LINE, pNew, true);
                AlarmManage::Instance()->ReleaseAlarm(ALARM_PEALINE, s32Chn);
            }
            else
            {
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_PEA_LINE, pNew);
            }
        }
    }
#endif
}

void RsApplyParams::ApplyPidParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
#ifdef _SUPPORT_INT_V3_
    IpcSysJsonPara::PerimeterParam_t *pstOldParam = (IpcSysJsonPara::PerimeterParam_t *)pOld;
    IpcSysJsonPara::PerimeterParam_t *pstNewParam = (IpcSysJsonPara::PerimeterParam_t *)pNew;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            
            if ((pstNewParam[s32Chn].ChnSwitch != pstOldParam[s32Chn].ChnSwitch) && CIntelligent::Instance()->NeedHandleIntFps(s32Chn))
            {
                CIntelligent::Instance()->HandleIntFps(s32Chn);
            }

            Line_t stEmptyRegion[32]{};
            if (((pstOldParam[s32Chn].ChnSwitch != pstNewParam[s32Chn].ChnSwitch) &&
                 (0 == pstNewParam[s32Chn].ChnSwitch)) ||
                (pstNewParam[s32Chn].RuleSwitch == 0) || (0 == memcmp(stEmptyRegion, pstNewParam[s32Chn].RuleLine, sizeof(pstNewParam[s32Chn].RuleLine))))
            {
                AlarmManage::Instance()->ReleaseAlarm(ALARM_PEAAREA, s32Chn);
            }
        }
    }
#endif
}

void RsApplyParams::ApplySodParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
#ifdef _SUPPORT_INT_V3_
    IpcSysJsonPara::OscParam_t *pstOldParam = (IpcSysJsonPara::OscParam_t *)pOld;
    IpcSysJsonPara::OscParam_t *pstNewParam = (IpcSysJsonPara::OscParam_t *)pNew;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            
            if ((pstNewParam[s32Chn].ChnSwitch != pstOldParam[s32Chn].ChnSwitch) && CIntelligent::Instance()->NeedHandleIntFps(s32Chn))
            {
                CIntelligent::Instance()->HandleIntFps(s32Chn);
            }

            Line_t stEmptyRegion[32]{};
            if (((pstOldParam[s32Chn].ChnSwitch != pstNewParam[s32Chn].ChnSwitch) &&
                 (0 == pstNewParam[s32Chn].ChnSwitch)) ||
                (pstNewParam[s32Chn].RuleSwitch == 0) ||
                (0 == memcmp(stEmptyRegion, pstNewParam[s32Chn].RuleRect, sizeof(pstNewParam[s32Chn].RuleRect))))
            {
                
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_OSC, pNew, true);
                AlarmManage::Instance()->ReleaseAlarm(ALARM_OSC, s32Chn);
            }
            else
            {
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_OSC, pNew);
            }
        }
    }
#endif
}

void RsApplyParams::ApplyPdParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
#ifdef _SUPPORT_INT_V3_
    IpcSysJsonPara::PDFDCCParam_t *pstOldParam = (IpcSysJsonPara::PDFDCCParam_t *)pOld;
    IpcSysJsonPara::PDFDCCParam_t *pstNewParam = (IpcSysJsonPara::PDFDCCParam_t *)pNew;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            
            if ((pstNewParam[s32Chn].ChnSwitch != pstOldParam[s32Chn].ChnSwitch) && CIntelligent::Instance()->NeedHandleIntFps(s32Chn))
            {
                CIntelligent::Instance()->HandleIntFps(s32Chn);
            }

            if (((pstOldParam[s32Chn].ChnSwitch != pstNewParam[s32Chn].ChnSwitch) &&
                 (0 == pstNewParam[s32Chn].ChnSwitch)) ||
                (pstNewParam[s32Chn].RuleSwitch == 0))
            {
                
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_PD, pNew, true);
                AlarmManage::Instance()->ReleaseAlarm(ALARM_PD, s32Chn);
            }
            else
            {
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_PD, pNew);
            }
        }
    }
#endif
}

void RsApplyParams::ApplyMultiTypeParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
#ifdef _SUPPORT_INT_V3_
    IpcSysJsonPara::MultiTypeRecParam_t *pstOldParam = (IpcSysJsonPara::MultiTypeRecParam_t *)pOld;
    IpcSysJsonPara::MultiTypeRecParam_t *pstNewParam = (IpcSysJsonPara::MultiTypeRecParam_t *)pNew;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            
            if ((pstNewParam[s32Chn].ChnSwitch != pstOldParam[s32Chn].ChnSwitch) && CIntelligent::Instance()->NeedHandleIntFps(s32Chn))
            {
                CIntelligent::Instance()->HandleIntFps(s32Chn);
            }

            if (((pstOldParam[s32Chn].ChnSwitch != pstNewParam[s32Chn].ChnSwitch) &&
                 (0 == pstNewParam[s32Chn].ChnSwitch)) ||
                (pstNewParam[s32Chn].RuleSwitch == 0))
            {
                
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_MULTITYPE, pNew, true);
                AlarmManage::Instance()->ReleaseAlarm(ALARM_MULTITYPE, s32Chn);
            }
            else
            {
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_MULTITYPE, pNew);
            }
        }
    }
#endif
}

void RsApplyParams::ApplyFdParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
#ifdef _SUPPORT_INT_V3_
    IpcSysJsonPara::PDFDCCParam_t *pstOldParam = (IpcSysJsonPara::PDFDCCParam_t *)pOld;
    IpcSysJsonPara::PDFDCCParam_t *pstNewParam = (IpcSysJsonPara::PDFDCCParam_t *)pNew;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            
            if ((pstNewParam[s32Chn].ChnSwitch != pstOldParam[s32Chn].ChnSwitch) && CIntelligent::Instance()->NeedHandleIntFps(s32Chn))
            {
                CIntelligent::Instance()->HandleIntFps(s32Chn);
            }

            if (((pstOldParam[s32Chn].ChnSwitch != pstNewParam[s32Chn].ChnSwitch) &&
                 (0 == pstNewParam[s32Chn].ChnSwitch)) ||
                (pstNewParam[s32Chn].RuleSwitch == 0))
            {
                
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_FD, pNew, true);
                AlarmManage::Instance()->ReleaseAlarm(ALARM_FD, s32Chn);
            }
            else
            {
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_FD, pNew);
            }

            if (pstNewParam[s32Chn].ChnSwitch == 0 || pstNewParam[s32Chn].pdfd.isEnableAttribute == 0)
            {
                AlarmManage::Instance()->UploadAlarm(ALARM_FD_ATRRIBUTE, false, s32Chn);
            }

#if !defined(__PLATFORM_NT9852X__)
            IpcSysJsonPara::CameraParam_t Camera[MAX_CHN_NUM], CameraBp[MAX_CHN_NUM];
            pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, Camera);
            rs_memcpy_s(CameraBp, sizeof(CameraBp), Camera, sizeof(Camera));
            const IpcSysJsonPara::FuncSwitch_t *pstFuncSwitch = pIpcJParmManage().getFuncSwitch();
            if ((pstNewParam[s32Chn].ChnSwitch != pstOldParam[s32Chn].ChnSwitch || pstNewParam[s32Chn].FaceEnhance != pstOldParam[s32Chn].FaceEnhance) &&
                (pstNewParam[s32Chn].FaceEnhance && pstNewParam[s32Chn].ChnSwitch))
            {
                
                Camera[s32Chn].DwdrModeFDBP = Camera[s32Chn].DwdrMode;
                Camera[s32Chn].BackLightSwitchFDBP = Camera[s32Chn].BackLightSwitch;
                Camera[s32Chn].HLCSwitchFDBP = Camera[s32Chn].HLCSwitch;
                Camera[s32Chn].BackLightModeFDBP = Camera[s32Chn].BackLightMode;
                Camera[s32Chn].ShutterSpeedFDBP = Camera[s32Chn].ShutterSpeed;
                Camera[s32Chn].ShutterModeFDBP = Camera[s32Chn].ShutterMode;

                Camera[s32Chn].DwdrMode = 0;
                Camera[s32Chn].BackLightSwitch = 0;
                Camera[s32Chn].HLCSwitch = 0;
                Camera[s32Chn].BackLightMode = 0;
                Camera[s32Chn].ShutterMode = 0;
                Camera[s32Chn].ShutterSpeed = 1;
            }
            else if ((pstNewParam[s32Chn].ChnSwitch != pstOldParam[s32Chn].ChnSwitch || pstNewParam[s32Chn].FaceEnhance != pstOldParam[s32Chn].FaceEnhance) &&
                     (pstNewParam[s32Chn].ChnSwitch == 0 && pstNewParam[s32Chn].FaceEnhance == 0)) 
            {
                Camera[s32Chn].DwdrMode = Camera[s32Chn].DwdrModeFDBP;
                Camera[s32Chn].BackLightSwitch = Camera[s32Chn].BackLightSwitchFDBP;
                Camera[s32Chn].HLCSwitch = Camera[s32Chn].HLCSwitchFDBP;
                Camera[s32Chn].BackLightMode = Camera[s32Chn].BackLightModeFDBP;
                Camera[s32Chn].ShutterSpeed = Camera[s32Chn].ShutterSpeedFDBP;
                Camera[s32Chn].ShutterMode = Camera[s32Chn].ShutterModeFDBP;
                if (pstFuncSwitch->SupportFullColorMode)
                {
                    if ((Camera[s32Chn].ImageSetting == 0 || Camera[s32Chn].ImageSetting == 1 || Camera[s32Chn].ImageSetting == 3) &&
                        (Camera[s32Chn].DwdrMode == 1) &&
                        ((Camera[s32Chn].WhiteLight == 1) || (Camera[s32Chn].WhiteLight == 2)))
                    {
                         
                        Camera[s32Chn].WhiteLight = 0;
                    }
                }
            }
            else if ((pstNewParam[s32Chn].FaceEnhance != pstOldParam[s32Chn].FaceEnhance) && (pstNewParam[s32Chn].ChnSwitch == 1) && (pstNewParam[s32Chn].FaceEnhance == 0))
            {
                Camera[s32Chn].DwdrMode = Camera[s32Chn].DwdrModeFDBP;
                Camera[s32Chn].BackLightSwitch = Camera[s32Chn].BackLightSwitchFDBP;
                Camera[s32Chn].HLCSwitch = Camera[s32Chn].HLCSwitchFDBP;
                Camera[s32Chn].BackLightMode = Camera[s32Chn].BackLightModeFDBP;
                Camera[s32Chn].ShutterSpeed = Camera[s32Chn].ShutterSpeedFDBP;
                Camera[s32Chn].ShutterMode = Camera[s32Chn].ShutterModeFDBP;
                if (pstFuncSwitch->SupportFullColorMode)
                {
                    if ((Camera[s32Chn].ImageSetting == 0 || Camera[s32Chn].ImageSetting == 1 || Camera[s32Chn].ImageSetting == 3) &&
                        (Camera[s32Chn].DwdrMode == 1) &&
                        ((Camera[s32Chn].WhiteLight == 1) || (Camera[s32Chn].WhiteLight == 2)))
                    {
                         
                        Camera[s32Chn].WhiteLight = 0;
                    }
                }
            }

            if (memcmp(Camera, CameraBp, sizeof(Camera)) != 0)
            {
                // Intf_Isp::Instance()->IspInit(s32Chn);
                MainThread::Instance()->DealWithCameraParam(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, CameraBp, Camera, u32ChnBit);
                // ApiSessionManage::instanc()->writeSubscriptionAlarmIntoList(vesubsUrl);
            }
#endif
        }
    }
#endif
}

void RsApplyParams::ApplyFattParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
#ifdef _SUPPORT_INT_V3_
    IpcSysJsonPara::FaceAttribute_Param_t *pstOldParam = (IpcSysJsonPara::FaceAttribute_Param_t *)pOld;
    IpcSysJsonPara::FaceAttribute_Param_t *pstNewParam = (IpcSysJsonPara::FaceAttribute_Param_t *)pNew;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            if ((pstOldParam[s32Chn].AlarmType != pstNewParam[s32Chn].AlarmType) &&
                (pstNewParam[s32Chn].AlarmType == 0))
            {
                AlarmManage::Instance()->ReleaseAlarm(ALARM_FD_ATRRIBUTE, s32Chn);
            }
        }
    }
#endif
}

void RsApplyParams::ApplyCcParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
#ifdef _SUPPORT_INT_V3_
    IpcSysJsonPara::PDFDCCParam_t *pstOldParam = (IpcSysJsonPara::PDFDCCParam_t *)pOld;
    IpcSysJsonPara::PDFDCCParam_t *pstNewParam = (IpcSysJsonPara::PDFDCCParam_t *)pNew;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            
            if ((pstNewParam[s32Chn].ChnSwitch != pstOldParam[s32Chn].ChnSwitch) && CIntelligent::Instance()->NeedHandleIntFps(s32Chn))
            {
                CIntelligent::Instance()->HandleIntFps(s32Chn);
            }

            if (pstOldParam[s32Chn].ChnSwitch != pstNewParam[s32Chn].ChnSwitch)
            {
                CIntelligent::Instance()->HandleAlarmOsdSwitch(s32Chn);
            }

            Line_t stEmptyRegion[32]{};
            if (((pstOldParam[s32Chn].ChnSwitch != pstNewParam[s32Chn].ChnSwitch) &&
                 (0 == pstNewParam[s32Chn].ChnSwitch)) ||
                (pstNewParam[s32Chn].RuleSwitch == 0) ||
                (0 == memcmp(stEmptyRegion, pstNewParam[s32Chn].RuleLine, sizeof(pstNewParam[s32Chn].RuleLine))))
            {
                
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_CC, pNew, true);
                AlarmManage::Instance()->ReleaseAlarm(ALARM_CC, s32Chn);
            }
            else
            {
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_CC, pNew, true);
            }
        }
    }
#endif
}

void RsApplyParams::ApplyHeatMapParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
#ifdef _SUPPORT_INT_V3_
    IpcSysJsonPara::HeatMapParam_t *pstOldParam = (IpcSysJsonPara::HeatMapParam_t *)pOld;
    IpcSysJsonPara::HeatMapParam_t *pstNewParam = (IpcSysJsonPara::HeatMapParam_t *)pNew;

    SdkCpManage::Instance()->SetParam(IpcSysJsonPara::TYPE_ALARM_HEATMAP, u32ChnBit, pNew);

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            
            if ((pstNewParam[s32Chn].ChnSwitch != pstOldParam[s32Chn].ChnSwitch) && CIntelligent::Instance()->NeedHandleIntFps(s32Chn))
            {
                CIntelligent::Instance()->HandleIntFps(s32Chn);
            }
        }
    }
#endif
}

void RsApplyParams::ApplyCdParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
#ifdef _SUPPORT_INT_V3_
    IpcSysJsonPara::CDQDParam_t *pstOldParam = (IpcSysJsonPara::CDQDParam_t *)pOld;
    IpcSysJsonPara::CDQDParam_t *pstNewParam = (IpcSysJsonPara::CDQDParam_t *)pNew;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            
            if ((pstNewParam[s32Chn].ChnSwitch != pstOldParam[s32Chn].ChnSwitch) && CIntelligent::Instance()->NeedHandleIntFps(s32Chn))
            {
                CIntelligent::Instance()->HandleIntFps(s32Chn);
            }

            if (pstOldParam[s32Chn].ChnSwitch != pstNewParam[s32Chn].ChnSwitch)
            {
                CIntelligent::Instance()->HandleAlarmOsdSwitch(s32Chn);
            }

            Line_t stEmptyRegion[32]{};
            if (((pstOldParam[s32Chn].ChnSwitch != pstNewParam[s32Chn].ChnSwitch) &&
                 (0 == pstNewParam[s32Chn].ChnSwitch)) ||
                (pstNewParam[s32Chn].RuleSwitch == 0) ||
                (0 == memcmp(stEmptyRegion, pstNewParam[s32Chn].RuleLine, sizeof(pstNewParam[s32Chn].RuleLine))))
            {
                
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_CROWDAREA, pNew, true);
                AlarmManage::Instance()->ReleaseAlarm(ALARM_CD, s32Chn);
            }
            else
            {
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_CROWDAREA, pNew);
            }
        }
    }
#endif
}

void RsApplyParams::ApplyQdParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
#ifdef _SUPPORT_INT_V3_
    IpcSysJsonPara::CDQDParam_t *pstOldParam = (IpcSysJsonPara::CDQDParam_t *)pOld;
    IpcSysJsonPara::CDQDParam_t *pstNewParam = (IpcSysJsonPara::CDQDParam_t *)pNew;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            
            if ((pstNewParam[s32Chn].ChnSwitch != pstOldParam[s32Chn].ChnSwitch) && CIntelligent::Instance()->NeedHandleIntFps(s32Chn))
            {
                CIntelligent::Instance()->HandleIntFps(s32Chn);
            }

            if (pstOldParam[s32Chn].ChnSwitch != pstNewParam[s32Chn].ChnSwitch)
            {
                CIntelligent::Instance()->HandleAlarmOsdSwitch(s32Chn);
            }

            Line_t stEmptyRegion[32]{};
            if (((pstOldParam[s32Chn].ChnSwitch != pstNewParam[s32Chn].ChnSwitch) &&
                 (0 == pstNewParam[s32Chn].ChnSwitch)) ||
                (pstNewParam[s32Chn].RuleSwitch == 0) ||
                (0 == memcmp(stEmptyRegion, pstNewParam[s32Chn].RuleLine, sizeof(pstNewParam[s32Chn].RuleLine))))
            {
                
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_CROWDQUE, pNew, true);
                AlarmManage::Instance()->ReleaseAlarm(ALARM_QD, s32Chn);
            }
            else
            {
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_CROWDQUE, pNew);
            }
        }
    }
#endif
}
 void LpdEnhanceCameraParam(unsigned char u8Chn, IpcSysJsonPara::LPDParam_t *pstOldParam, IpcSysJsonPara::LPDParam_t *pstNewParam)
{
    bool bEnhanceOld = (pstOldParam[u8Chn].ChnSwitch && pstOldParam[u8Chn].LPDEnhance) ? true : false,
         bEnhanceNew = (pstNewParam[u8Chn].ChnSwitch && pstNewParam[u8Chn].LPDEnhance) ? true : false;

    if (bEnhanceOld != bEnhanceNew)
    {
        IpcSysJsonPara::CameraParam_t stCamera[MAX_CHN_NUM]{}, stCameraBp[MAX_CHN_NUM]{};
        pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera);
        rs_memcpy_s(stCameraBp, sizeof(stCameraBp), stCamera, sizeof(stCamera));

        if (bEnhanceNew) 
        {
            stCamera[u8Chn].ShutterModeBP = stCamera[u8Chn].ShutterMode;
            stCamera[u8Chn].ShutterMode = 0;

            stCamera[u8Chn].ShutterSpeedBP = stCamera[u8Chn].ShutterSpeed;
            stCamera[u8Chn].ShutterSpeed = 20;

            stCamera[u8Chn].BackLightSwitchBP = stCamera[u8Chn].BackLightSwitch;
            stCamera[u8Chn].BackLightSwitch = 0;

            stCamera[u8Chn].DwdrModeBP = stCamera[u8Chn].DwdrMode;
            stCamera[u8Chn].DwdrMode = 0;

            stCamera[u8Chn].HLCSwitchBP = stCamera[u8Chn].HLCSwitch;
            stCamera[u8Chn].HLCSwitch = 0;

            stCamera[u8Chn].BackLightModeBP = stCamera[u8Chn].BackLightMode;
            stCamera[u8Chn].BackLightMode = 0;

#ifdef __PLATFORM_AX620__
            stCamera[u8Chn].ShutterSpeedMaxLPDBP = stCamera[u8Chn].ShutterSpeedMax;
            stCamera[u8Chn].ShutterSpeedMax = 0;

            stCamera[u8Chn].ShutterSpeedMinLPDBP = stCamera[u8Chn].ShutterSpeedMin;
            stCamera[u8Chn].ShutterSpeedMin = 26;

            stCamera[u8Chn].IrisValueLPDBP = stCamera[u8Chn].IrisValue;
            stCamera[u8Chn].IrisValue = IRIS_F_NO_1_0;

            stCamera[u8Chn].IrisMaxLPDBP = stCamera[u8Chn].IrisMax;
            stCamera[u8Chn].IrisMax = 100;

            stCamera[u8Chn].IrisMinLPDBP = stCamera[u8Chn].IrisMin;
            stCamera[u8Chn].IrisMin = 0;

            stCamera[u8Chn].WhiteLightBP = stCamera[u8Chn].WhiteLight;
            stCamera[u8Chn].WhiteLight = 0;
#else
            if (pIpcJParmManage().getFuncSwitch()->SupportFullColorMode)
            {
                stCamera[u8Chn].ImageSettingBP = stCamera[u8Chn].ImageSetting;
                stCamera[u8Chn].ImageSetting = 1;

                stCamera[u8Chn].IRCutModeBP = stCamera[u8Chn].IRCutMode;
                stCamera[u8Chn].IRCutMode = 3;
            }
            else
            {
                stCamera[u8Chn].IRCutModeBP = stCamera[u8Chn].IRCutMode;
                stCamera[u8Chn].IRCutMode = 3;
            }
#endif
        }
        else 
        {
            stCamera[u8Chn].ShutterMode = stCamera[u8Chn].ShutterModeBP;
            stCamera[u8Chn].ShutterSpeed = stCamera[u8Chn].ShutterSpeedBP;
            stCamera[u8Chn].BackLightSwitch = stCamera[u8Chn].BackLightSwitchBP;
            stCamera[u8Chn].DwdrMode = stCamera[u8Chn].DwdrModeBP;
            stCamera[u8Chn].HLCSwitch = stCamera[u8Chn].HLCSwitchBP;
            stCamera[u8Chn].BackLightMode = stCamera[u8Chn].BackLightModeBP;

#ifdef __PLATFORM_AX620__
            stCamera[u8Chn].ShutterSpeedMax = stCamera[u8Chn].ShutterSpeedMaxLPDBP;
            stCamera[u8Chn].ShutterSpeedMin = stCamera[u8Chn].ShutterSpeedMinLPDBP;
            stCamera[u8Chn].IrisValue = stCamera[u8Chn].IrisValueLPDBP;
            stCamera[u8Chn].IrisMax = stCamera[u8Chn].IrisMaxLPDBP;
            stCamera[u8Chn].IrisMin = stCamera[u8Chn].IrisMinLPDBP;
            stCamera[u8Chn].WhiteLight = stCamera[u8Chn].WhiteLightBP;
#else
            if (pIpcJParmManage().getFuncSwitch()->SupportFullColorMode)
            {
                stCamera[u8Chn].ImageSetting = stCamera[u8Chn].ImageSettingBP;
                stCamera[u8Chn].IRCutMode = stCamera[u8Chn].IRCutModeBP;
            }
            else
            {
                stCamera[u8Chn].IRCutMode = stCamera[u8Chn].IRCutModeBP;
            }
#endif

            
            if (pIpcJParmManage().getFuncSwitch()->SupportFullColorMode &&
                ((stCamera[u8Chn].ImageSetting == 0) || (stCamera[u8Chn].ImageSetting == 1) || (stCamera[u8Chn].ImageSetting == 3)) &&
                (stCamera[u8Chn].DwdrMode == 1) &&
                ((stCamera[u8Chn].WhiteLight == 1) || (stCamera[u8Chn].WhiteLight == 2)))
            {
                stCamera[u8Chn].WhiteLight = 0;
            }
        }

        if (memcmp(stCamera, stCameraBp, sizeof(stCameraBp)))
        {
            unsigned int u32ChnParamBit = 0;
            SET_BIT_UNINT(&u32ChnParamBit, u8Chn);
            MainThread::Instance()->DealWithCameraParam(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCameraBp, stCamera, u32ChnParamBit);
        }
    }

    if (pstNewParam[u8Chn].LPDEnhance &&
        (pstNewParam[u8Chn].LPDEnhance != pstOldParam[u8Chn].LPDEnhance))
    {
        std::vector<std::string> vUrl{"ChannelConfig/ImageControl/Get"};
        ApiSessionManage::instanc()->writeSubscriptionAlarmIntoList(vUrl);
    }
}

void RsApplyParams::ApplyLpdParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
#ifdef _SUPPORT_INT_V3_
    IpcSysJsonPara::LPDParam_t *pstOldParam = (IpcSysJsonPara::LPDParam_t *)pOld;
    IpcSysJsonPara::LPDParam_t *pstNewParam = (IpcSysJsonPara::LPDParam_t *)pNew;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            
            if ((pstNewParam[s32Chn].ChnSwitch != pstOldParam[s32Chn].ChnSwitch) && CIntelligent::Instance()->NeedHandleIntFps(s32Chn))
            {
                CIntelligent::Instance()->HandleIntFps(s32Chn);
            }

            if (((pstOldParam[s32Chn].ChnSwitch != pstNewParam[s32Chn].ChnSwitch) &&
                 (0 == pstNewParam[s32Chn].ChnSwitch)) ||
                (pstNewParam[s32Chn].RuleSwitch == 0))
            {
                
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_LPD, pNew, true);
                AlarmManage::Instance()->ReleaseAlarm(ALARM_LPD, s32Chn);
            }
            else
            {
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_LPD, pNew);
            }

            LpdEnhanceCameraParam(s32Chn, pstOldParam, pstNewParam);
        }
    }
#endif
}

void RsApplyParams::ApplyStorageParam(const void *pOld, const void *pNew)
{
    if (NULL != CRecordManage::Instance())
    {
        CRecordManage::Instance()->SetHddOverWrite();
    }
}

void RsApplyParams::ApplyFisheyeParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
    IpcSysJsonPara::FishEyeParam_t *pstOld = (IpcSysJsonPara::FishEyeParam_t *)pOld;
    IpcSysJsonPara::FishEyeParam_t *pstNew = (IpcSysJsonPara::FishEyeParam_t *)pNew;
     if (((pstNew->HwDecodeEnable != pstOld->HwDecodeEnable) &&
         ((pstNew->HwDecodeEnable && pstNew->DisplayMode) ||
          (pstOld->HwDecodeEnable && pstOld->DisplayMode))) ||
        (pstNew->HwDecodeEnable && (pstNew->DisplayMode != pstOld->DisplayMode)))
    {
        IpcSysJsonPara::FishEyeParam_t stFishEyeParam[MAX_CHN_NUM]{};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FISHEYE_SET, stFishEyeParam);

        
        if (pstNew->HwDecodeEnable != pstOld->HwDecodeEnable)
        {
            stFishEyeParam[0].DisplayMode = 0;
        }

        
        if ((pstNew->HwDecodeEnable != pstOld->HwDecodeEnable) ||
            (pstNew->DisplayMode != pstOld->DisplayMode))
        {
            for (unsigned char u8Chn = 0; u8Chn < MAX_CHN_NUM; u8Chn++)
            {
                stFishEyeParam[u8Chn].HorizontalPos = 0;
                if (pstNew->MountType == 0)
                    stFishEyeParam[u8Chn].VerticalPos = -50;
                else if (pstNew->MountType == 2)
                    stFishEyeParam[u8Chn].VerticalPos = 50;
                else
                    stFishEyeParam[u8Chn].VerticalPos = 0;
            }
        }

        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FISHEYE_SET, stFishEyeParam, false);

        
        SensorManage::Instance()->ConfigSensor();

        IpcSysJsonPara::MainStreamParam_t stMainStream[MAX_CHN_NUM]{};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStream);
        IpcSysJsonPara::MainStreamParam_t stSubStream[MAX_CHN_NUM]{};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStream);
        const IpcSysJsonPara::CameraParam_t *pstCamera = NULL;
        GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

        for (unsigned char u8Chn = 0; u8Chn < GetMaxChnNum(); u8Chn++)
        {
            std::vector<Resolution_E> vMainResList = SensorManage::Instance()->GetResList(u8Chn, MENC_TYPE_BIGSTREAM);
            std::vector<Resolution_E> vSubResList = SensorManage::Instance()->GetResList(u8Chn, MENC_TYPE_SMALLSTREAM);
            if (u8Chn < MAX_CHN_NUM)
            {
                if ((false == vMainResList.empty()) &&
                    (vMainResList.end() == std::find(vMainResList.begin(), vMainResList.end(), (Resolution_E)stMainStream[u8Chn].Resolution)))
                {
                        stMainStream[u8Chn].Resolution = vMainResList.back();
                }
                if ((false == vSubResList.empty()) &&
                    (vSubResList.end() == std::find(vSubResList.begin(), vSubResList.end(), (Resolution_E)stSubStream[u8Chn].Resolution)))
                {
                        stSubStream[u8Chn].Resolution = vSubResList.back();
                }
                unsigned char u8MainMaxFps = MediaManage::Instance()->GetStreamMaxFps(u8Chn, MENC_TYPE_BIGSTREAM,
                                                                                    pstCamera[u8Chn].FlickerCtrl ? TS_NTSC : TS_PAL,
                                                                                    (Resolution_E)stMainStream[u8Chn].Resolution);
                unsigned char u8SubMaxFps = MediaManage::Instance()->GetStreamMaxFps(u8Chn, MENC_TYPE_SMALLSTREAM,
                                                                                 pstCamera[u8Chn].FlickerCtrl ? TS_NTSC : TS_PAL,
                                                                                 (Resolution_E)stSubStream[u8Chn].Resolution);
                if (stMainStream[u8Chn].Fps > u8MainMaxFps)
                    stMainStream[u8Chn].Fps = u8MainMaxFps;
                if (stSubStream[u8Chn].Fps > u8SubMaxFps)
                    stSubStream[u8Chn].Fps = u8SubMaxFps;
            }
        }

        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStream, false);
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStream, false);

        MainThread::Instance()->RebootSystem();
    }
    else
    {
        SdkCpManage::Instance()->SetParam(IpcSysJsonPara::TYPE_FISHEYE_SET, u32ChnBit, pNew);
    }
}

void RsApplyParams::ApplyFloodLightParam(const void *pOld, const void *pNew)
{
    IpcSysJsonPara::FloodLightParam_t *pstOldParam = (IpcSysJsonPara::FloodLightParam_t *)pOld;
    IpcSysJsonPara::FloodLightParam_t *pstNewParam = (IpcSysJsonPara::FloodLightParam_t *)pNew;

    if (pstNewParam->SirenType != pstOldParam->SirenType)
    {
        LightSiren_Manager::Instance()->openSirenFile(pstNewParam->SirenType);
    }
}

void RsApplyParams::ApplyPreviewCtrlParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
    IpcSysJsonPara::PreviewCtrl_t *pstOldParam = (IpcSysJsonPara::PreviewCtrl_t *)pOld;
    IpcSysJsonPara::PreviewCtrl_t *pstNewParam = (IpcSysJsonPara::PreviewCtrl_t *)pNew;

    const IpcSysJsonPara::VolumeParam_t *pstVolume = NULL;
    GetStructPtrM(pstVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
    const IpcSysJsonPara::CameraParam_t *pstCamera = NULL;
    GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

    for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag || pIpcJParmManage().getFuncSwitch()->SMDFloodLightFlag ||
                pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag || pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable)
            {
                ALARM_INFO_S stAlarmInfo{};
                stAlarmInfo.AlarmType = PREVIEW_CONFIG_E;
                stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
                stAlarmInfo.PreviewAlarm.StructSize = sizeof(IpcSysJsonPara::PreviewCtrl_t);
                stAlarmInfo.PreviewAlarm.chn = s32Chn;
                stAlarmInfo.GeneralAlarm.u32ChannelBit = (1 << s32Chn);
                stAlarmInfo.PreviewAlarm.FlashLight = pstNewParam[0].FlashLight;
                stAlarmInfo.PreviewAlarm.AudioAlarmSwitch = pstNewParam[0].AudioAlarmSwitch;
                stAlarmInfo.PreviewAlarm.FloodLightMode = pstNewParam[s32Chn].FloodLightMode;
                stAlarmInfo.PreviewAlarm.FloodLightValue = pstNewParam[s32Chn].FloodLightValue;
                stAlarmInfo.PreviewAlarm.LineOutVolume = pstVolume->SirenVolume;
                stAlarmInfo.PreviewAlarm.FlashFrequency = pstNewParam[0].FlashFrequency;
                stAlarmInfo.PreviewAlarm.EnforcerLightSwitch = pstNewParam[0].EnforcerLightSwitch;
                if (!pstOldParam->AudioAlarmSwitch && pstNewParam[0].AudioAlarmSwitch)
                {
                    stAlarmInfo.PreviewAlarm.isDualtalkWorking = (AudioPlayUser::USER_DUALTALK_E == AudioPlayUser::Instance()->GetAudioPlayUser()) ? true : false;
                }

                newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);

                #ifdef _SUPPORT_RS_CLOUD_
                if(ProductCategoryManage::Instance()->IsSupportCloud())
                {
                    RsCloud::Instance()->PushDevStatus();
                }
                #endif
                if (((pstOldParam[s32Chn].SupplementLightValue2 != pstNewParam[s32Chn].SupplementLightValue2) ||
                     (pstOldParam[s32Chn].SupplementLightValue != pstNewParam[s32Chn].SupplementLightValue)) &&
                    (pstCamera[s32Chn].ImageSetting != 3))
                {
#ifdef __PLATFORM_MTK_SSC369G__
                    IrCutEngine::Instance()->ModifySupplementLightValue(s32Chn);
#else
                    IrCutManage::Instance()->SetParam(s32Chn);
#endif
                }
            }
        }
    }
}

void RsApplyParams::ApplyHttpsParam(const void *pOld, const void *pNew)
{
#ifndef _SDK_FLASH_8M_
    IpcSysJsonPara::HttpsParam_t *pstNewParam = (IpcSysJsonPara::HttpsParam_t *)pNew;

    // MainThread::Instance()->DeInitHttps();
    MainThread::Instance()->StopHttps();
    mSleep(50);

    if (pstNewParam->HttpsSwitch)
    {
        // MainThread::Instance()->InitHttp();
        MainThread::Instance()->StartHttps();
    }
#endif
}

void RsApplyParams::ApplySoundDetectionParam(const void *pOld, const void *pNew)
{
#ifdef _SUPPORT_AUDIODETECTION_
    IpcSysJsonPara::SoundDetectionParam_t *pstOldParam = (IpcSysJsonPara::SoundDetectionParam_t *)pOld;
    IpcSysJsonPara::SoundDetectionParam_t *pstNewParam = (IpcSysJsonPara::SoundDetectionParam_t *)pNew;

    if ((pstNewParam->AudioAlarmSwitch != pstOldParam->AudioAlarmSwitch) &&
        (pstNewParam->AudioAlarmSwitch == 0))
    {
        
        SdkCpManage::Instance()->SetChnParam(0, IpcSysJsonPara::TYPE_SOUND_DETECTION, pNew, true);
        AlarmManage::Instance()->ReleaseAlarm(ALARM_SOUND_DETECTION);
    }
    else
    {
        SdkCpManage::Instance()->SetChnParam(0, IpcSysJsonPara::TYPE_SOUND_DETECTION, pNew);
    }
#endif
}

void RsApplyParams::ApplyNasParam(const void *pOld, const void *pNew)
{
#ifdef _SUPPORT_NETHDD_
    void *pstParam = new IpcSysJsonPara::NASDeviceInfo_t[2];
    rs_memset_s(pstParam, sizeof(IpcSysJsonPara::NASDeviceInfo_t) * 2, 0, sizeof(IpcSysJsonPara::NASDeviceInfo_t) * 2);
    rs_memcpy_s(pstParam, sizeof(IpcSysJsonPara::NASDeviceInfo_t), pOld, sizeof(IpcSysJsonPara::NASDeviceInfo_t));
    rs_memcpy_s((char *)pstParam + sizeof(IpcSysJsonPara::NASDeviceInfo_t), sizeof(IpcSysJsonPara::NASDeviceInfo_t),
                pNew, sizeof(IpcSysJsonPara::NASDeviceInfo_t));
    CreateDetachedThread(MainThread::HandleNASDeviceParamThread, pstParam);
#endif
}

void RsApplyParams::ApplyWifiParam(const void *pOld, const void *pNew)
{
#ifdef _SUPPORT_NETWORK_WIFI_
    IpcSysJsonPara::NewWifiParam_t *pstNewParam = (IpcSysJsonPara::NewWifiParam_t *)pNew;

    char s8Cmd[128]{};
    if (pstNewParam->wifiSwitch == 0)
    {
        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig wlan0 down", SYS_SBIN_PATH);
        Cmder::system(s8Cmd);
    }
    else
    {
        if (pstNewParam->netMode == WIRELESS_STATIC)
        {
            Cmder::system("killall -9 udhcpc");
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig wlan0 %d.%d.%d.%d netmask %d.%d.%d.%d",
                         SYS_SBIN_PATH, pstNewParam->ip[0], pstNewParam->ip[1], pstNewParam->ip[2], pstNewParam->ip[3],
                         pstNewParam->netmask[0], pstNewParam->netmask[1], pstNewParam->netmask[2], pstNewParam->netmask[3]);
            Cmder::system(s8Cmd);
        }
        else
        {
            Routpeat_t stRoutpeat{};
            rs_strcpy_s(stRoutpeat.ssid, sizeof(stRoutpeat.ssid), pstNewParam->ssid);
            rs_strcpy_s(stRoutpeat.pskValue, sizeof(stRoutpeat.pskValue), pstNewParam->pwd);
            if (MainThread::Instance()->m_pCRsWpaCtrlAdapter->GetWpaCtrlPtr() != NULL)
            {
                if (MainThread::Instance()->m_pCRsWpaCtrlAdapter->InitWifiRouterStation(&stRoutpeat) > 0)
                {
                    DEBUG("wlan0: switch dhcp success");
                }
            }
        }
    }
#endif
}

void RsApplyParams::ApplyEventParam(const void *pOld, const void *pNew)
{
#ifdef _SUPPORT_EVENTPUSH_
    IpcSysJsonPara::EventMotionParam_t *pstOldParam = (IpcSysJsonPara::EventMotionParam_t *)pOld;
    IpcSysJsonPara::EventMotionParam_t *pstNewParam = (IpcSysJsonPara::EventMotionParam_t *)pNew;

    if (pstOldParam->keepAliveInterval != pstNewParam->keepAliveInterval)
    {
        if (pstOldParam->keepAliveInterval == 0)
        {
            AlarmeventPush::Instance()->startTimer();
        }

        if (pstNewParam->keepAliveInterval == 0)
        {
            AlarmeventPush::Instance()->stopTimer();
        }

        if (pstOldParam->keepAliveInterval && pstNewParam->keepAliveInterval)
        {
            AlarmeventPush::Instance()->stopTimer();
            AlarmeventPush::Instance()->startTimer();
        }
    }
#endif
}

void RsApplyParams::ApplyFireParam(const void *pOld, const void *pNew)
{
#ifdef _SUPPORT_THERMAL_
    IpcSysJsonPara::FireDetectionParam_t *pstOldParam = (IpcSysJsonPara::FireDetectionParam_t *)pOld;
    IpcSysJsonPara::FireDetectionParam_t *pstNewParam = (IpcSysJsonPara::FireDetectionParam_t *)pNew;

    if (pstNewParam->ChnSwitch != pstOldParam->ChnSwitch)
    {
        ThermalManage::Instance()->SetMeasureRuleParam();
    }

    
    if ((pstNewParam->ChnSwitch != pstOldParam->ChnSwitch) && (pstNewParam->ChnSwitch == 0))
    {
        AlarmManage::Instance()->ReleaseAlarm(ALARM_FIREDETECTION, 1);
    }
#endif
}

void RsApplyParams::ApplyMeasureParam(const void *pOld, const void *pNew)
{
#ifdef _SUPPORT_THERMAL_
    IpcSysJsonPara::MeasureParam_t *pstOldParam = (IpcSysJsonPara::MeasureParam_t *)pOld;
    IpcSysJsonPara::MeasureParam_t *pstNewParam = (IpcSysJsonPara::MeasureParam_t *)pNew;

    if (pstNewParam->GainMode != pstOldParam->GainMode)
    {
        ThermalManage::Instance()->SetGainMode();
    }

    ThermalManage::Instance()->SetGlobalMeasureEnvParam();
    ThermalManage::Instance()->SetMeasureRuleParam();

    bool bRuleEnableNew = false, bRuleEnableOld = false;
    for (int i = 0; i < MAX_MEASUREMENT_RULE_NUM; i++)
    {
        if (pstOldParam->RuleInfo[i].RuleSwitch == 1)
        {
            bRuleEnableOld = true;
        }

        if (pstNewParam->RuleInfo[i].RuleSwitch == 1)
        {
            bRuleEnableNew = true;
        }
    }

    if ((pstNewParam->DisplayTempOnPlace != pstOldParam->DisplayTempOnPlace) ||
        (pstNewParam->ColorBarSwitch != pstOldParam->ColorBarSwitch) ||
        (bRuleEnableNew != bRuleEnableOld))
    {
        ThermalFunc::Instance()->UpdateDrawOsd(true);
        ThermalFunc::Instance()->UpdateDrawOsd();
    }
    else
    {
        ThermalFunc::Instance()->UpdateDrawOsd();
    }

    
    if ((pstNewParam->ChnSwitch != pstOldParam->ChnSwitch) ||
        (pstOldParam->SpotMeasurementSwitch != pstNewParam->SpotMeasurementSwitch))
    {
        ALARM_INFO_S stAlarmInfo{};
        stAlarmInfo.AlarmType = STREAM_STATUS_CHANGE;
        stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
        stAlarmInfo.GeneralAlarm.s32Channel = 1;
        stAlarmInfo.GeneralAlarm.u32ChannelBit = (1 << 1);
        newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
    }

    
    if ((pstNewParam->ChnSwitch != pstOldParam->ChnSwitch) && (pstNewParam->ChnSwitch == 0))
    {
        AlarmManage::Instance()->ReleaseAlarm(ALARM_MEASURE, 1);
    }
    else
    {
        unsigned int u32IndexBit = 0;
        for (int s32Index = 0; s32Index < MAX_MEASUREMENT_RULE_NUM; s32Index++)
        {
            if ((pstNewParam->RuleInfo[s32Index].RuleSwitch != pstOldParam->RuleInfo[s32Index].RuleSwitch) &&
                (pstNewParam->RuleInfo[s32Index].RuleSwitch != 1))
            {
                SET_BIT_UNINT(&u32IndexBit, s32Index);
            }
        }
        if (u32IndexBit)
        {
            AlarmManage::Instance()->ReleaseAlarm(ALARM_MEASURE, 1);
        }
    }
#endif
}

void RsApplyParams::ApplyRsdParam(const void *pOld, const void *pNew)
{
#ifdef _SUPPORT_AUDIODETECTION_
    IpcSysJsonPara::RSDParam_t *pstOldParam = (IpcSysJsonPara::RSDParam_t *)pOld;
    IpcSysJsonPara::RSDParam_t *pstNewParam = (IpcSysJsonPara::RSDParam_t *)pNew;

    if ((pstNewParam->ChnSwitch != pstOldParam->ChnSwitch) && (pstNewParam->ChnSwitch == 0))
    {
        
        SdkCpManage::Instance()->SetChnParam(0, IpcSysJsonPara::TYPE_ALARM_RSD, pNew, true);
        AlarmManage::Instance()->ReleaseAlarm(ALARM_RSD);
    }
    else
    {
        SdkCpManage::Instance()->SetChnParam(0, IpcSysJsonPara::TYPE_ALARM_RSD, pNew);
    }
#endif
}

void RsApplyParams::ApplyAiFuncScheduleParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
    IpcSysJsonPara::AIFuncSchedParam_t *pstOldParam = (IpcSysJsonPara::AIFuncSchedParam_t *)pOld;
    IpcSysJsonPara::AIFuncSchedParam_t *pstNewParam = (IpcSysJsonPara::AIFuncSchedParam_t *)pNew;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            if ((pstOldParam[s32Chn].Switch != pstNewParam[s32Chn].Switch) && (0 == pstNewParam[s32Chn].Switch))
            {
                MainThread::Instance()->CloseAllAiFunc(s32Chn);
            }

#ifdef _SUPPORT_THERMAL_
            if ((pstOldParam[s32Chn].ThermalSwitch != pstNewParam[s32Chn].ThermalSwitch) && (0 == pstNewParam[s32Chn].ThermalSwitch))
            {
                MainThread::Instance()->CloseAllThermalFunc();
            }
#endif
        }
    }
}

void RsApplyParams::ApplyIntrusionParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
#ifdef _SUPPORT_INT_V3_
    IpcSysJsonPara::PerimeterParam_t *pstOldParam = (IpcSysJsonPara::PerimeterParam_t *)pOld;
    IpcSysJsonPara::PerimeterParam_t *pstNewParam = (IpcSysJsonPara::PerimeterParam_t *)pNew;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            
            if ((pstNewParam[s32Chn].ChnSwitch != pstOldParam[s32Chn].ChnSwitch) &&
                CIntelligent::Instance()->NeedHandleIntFps(s32Chn))
            {
                CIntelligent::Instance()->HandleIntFps(s32Chn);
            }

            Line_t stEmptyRegion[32]{};
            if (((pstOldParam[s32Chn].ChnSwitch != pstNewParam[s32Chn].ChnSwitch) &&
                 (0 == pstNewParam[s32Chn].ChnSwitch)) ||
                (pstNewParam[s32Chn].RuleSwitch == 0) ||
                (0 == memcmp(stEmptyRegion, pstNewParam[s32Chn].RuleLine, sizeof(pstNewParam[s32Chn].RuleLine))))
            {
                
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_INTRUSION, pNew, true);
                AlarmManage::Instance()->ReleaseAlarm(ALARM_INTRUSION, s32Chn);
            }
            else
            {
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_INTRUSION, pNew);
            }
        }
    }
#endif
}

void RsApplyParams::ApplyRegionEntranceParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
#ifdef _SUPPORT_INT_V3_
    IpcSysJsonPara::PerimeterParam_t *pstOldParam = (IpcSysJsonPara::PerimeterParam_t *)pOld;
    IpcSysJsonPara::PerimeterParam_t *pstNewParam = (IpcSysJsonPara::PerimeterParam_t *)pNew;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            
            if ((pstNewParam[s32Chn].ChnSwitch != pstOldParam[s32Chn].ChnSwitch) && CIntelligent::Instance()->NeedHandleIntFps(s32Chn))
            {
                CIntelligent::Instance()->HandleIntFps(s32Chn);
            }

            Line_t stEmptyRegion[32]{};
            if (((pstOldParam[s32Chn].ChnSwitch != pstNewParam[s32Chn].ChnSwitch) &&
                 (0 == pstNewParam[s32Chn].ChnSwitch)) ||
                (pstNewParam[s32Chn].RuleSwitch == 0) ||
                (0 == memcmp(stEmptyRegion, pstNewParam[s32Chn].RuleLine, sizeof(pstNewParam[s32Chn].RuleLine))))
            {
                
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE, pNew, true);
                AlarmManage::Instance()->ReleaseAlarm(ALARM_REGIONENTRANCE, s32Chn);
            }
            else
            {
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE, pNew);
            }
        }
    }
#endif
}

void RsApplyParams::ApplyRegionExitingParam(const void *pOld, const void *pNew, const unsigned int u32ChnBit)
{
#ifdef _SUPPORT_INT_V3_
    IpcSysJsonPara::PerimeterParam_t *pstOldParam = (IpcSysJsonPara::PerimeterParam_t *)pOld;
    IpcSysJsonPara::PerimeterParam_t *pstNewParam = (IpcSysJsonPara::PerimeterParam_t *)pNew;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32ChnBit, s32Chn))
        {
            
            if ((pstNewParam[s32Chn].ChnSwitch != pstOldParam[s32Chn].ChnSwitch) && CIntelligent::Instance()->NeedHandleIntFps(s32Chn))
            {
                CIntelligent::Instance()->HandleIntFps(s32Chn);
            }

            Line_t stEmptyRegion[32]{};
            if (((pstOldParam[s32Chn].ChnSwitch != pstNewParam[s32Chn].ChnSwitch) &&
                 (0 == pstNewParam[s32Chn].ChnSwitch)) ||
                (pstNewParam[s32Chn].RuleSwitch == 0) ||
                (0 == memcmp(stEmptyRegion, pstNewParam[s32Chn].RuleLine, sizeof(pstNewParam[s32Chn].RuleLine))))
            {
                
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_REGIONEXITING, pNew, true);
                AlarmManage::Instance()->ReleaseAlarm(ALARM_REGIONEXITING, s32Chn);
            }
            else
            {
                SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_REGIONEXITING, pNew);
            }
        }
    }
#endif
}

void RsApplyParams::ApplyMulticastParam(const void *pOld, const void *pNew)
{
#ifdef _SUPPORT_CORELIB_RTSP_
    IpcSysJsonPara::MulticastParam_t *pstOldParam = (IpcSysJsonPara::MulticastParam_t *)pOld;
    IpcSysJsonPara::MulticastParam_t *pstNewParam = (IpcSysJsonPara::MulticastParam_t *)pNew;

    if ((pstNewParam->MulticastSwitch != pstOldParam->MulticastSwitch) && (pstNewParam->MulticastSwitch == 0))
    {
        rtsp::server::stop_multicast();
    }
#endif
}

void RsApplyParams::ApplyIEEE8021XParam(const void *pOld, const void *pNew)
{
#ifdef _SUPPORT_NETWORK_IEEE8021X_
    IpcSysJsonPara::NEW_IEEE8021XParam_t *pstOldParam = (IpcSysJsonPara::NEW_IEEE8021XParam_t *)pOld;
    IpcSysJsonPara::NEW_IEEE8021XParam_t *pstNewParam = (IpcSysJsonPara::NEW_IEEE8021XParam_t *)pNew;

    if ((pstNewParam->ieee8021x_switch != pstOldParam->ieee8021x_switch) ||
        (pstNewParam->auth_methods != pstOldParam->auth_methods) ||
        (pstNewParam->user_name != pstOldParam->user_name) ||
        (pstNewParam->password != pstOldParam->password))
    {
        MainThread::Instance()->Ieee8021xCtl(RS_TRUE);
    }
#endif
}

void RsApplyParams::ApplyRtmpParam(const void *pOld, const void *pNew)
{
#ifdef _SUPPORT_RTMP_
    Rtmp_push_av::Instance()->m_refreshRtmp = 1;

#if (MAX_CHN_NUM > 1)
    IpcSysJsonPara::Rtmp_t *pstOldParam = (IpcSysJsonPara::Rtmp_t *)pOld;
    int j = 0;
    for (; j < MAX_CHN_NUM; j++)
    {
        if (CHK_BIT(&pstOldParam->rtmp_channel, j))
            break;
    }
    Rtmp_push_av::Instance()->m_stopstream = j;
#endif

#endif
}

void RsApplyParams::ApplyConsumerInfoParam(const void *pOld, const void *pNew)
{
#ifdef _SUPPORT_RS_CLOUD_
if(ProductCategoryManage::Instance()->IsSupportCloud())
{
    IpcSysJsonPara::ConsumerInfoParam_t *pstOldParam = (IpcSysJsonPara::ConsumerInfoParam_t *)pOld;
    IpcSysJsonPara::ConsumerInfoParam_t *pstNewParam = (IpcSysJsonPara::ConsumerInfoParam_t *)pNew;

    if ((pstNewParam->cloud_switch != pstOldParam->cloud_switch) ||
        (pstNewParam->privacy_clause_switch != pstOldParam->privacy_clause_switch) ||
        (pstNewParam->country_code != pstOldParam->country_code))
    {
    	unsigned int u32CodeLifespan;
		if(RsCloud::Instance()->GetDynamicCodeStatus(u32CodeLifespan) !=RsCloud::DynamicQRCode_S::Bound_E)
		{
	        if (pstNewParam->cloud_switch && pstNewParam->privacy_clause_switch)
	        {
	            RsCloud::Instance()->CreateDynamicCode();
	        }
	        else
	        {
	            RsCloud::Instance()->Stop(true);
	        }
		}
		else
		{
			if(pstNewParam->cloud_switch)
				RsCloud::Instance()->Start();
			else
				RsCloud::Instance()->Stop(false);
		}
    }
}
#endif
}

void RsApplyParams::ApplyBabyModeParam(const void *pOld, const void *pNew)
{
    IpcSysJsonPara::BabyModeParam_t *pstOldParam = (IpcSysJsonPara::BabyModeParam_t *)pOld;
    IpcSysJsonPara::BabyModeParam_t *pstNewParam = (IpcSysJsonPara::BabyModeParam_t *)pNew;
	#ifdef _SUPPORT_RS_CLOUD_
    if(ProductCategoryManage::Instance()->IsSupportCloud())
    {
	    RsCloud::Instance()->PushDevStatus();
    }
	#endif
	if((pstNewParam->swtich != pstOldParam->swtich) && pstNewParam->swtich)
	{
		for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
		{
			if(pIpcJParmManage().getFuncSwitch()->FloodLightFlag)
			{
				for (int i = 0; i < pIpcJParmManage().getFuncSwitch()->FloodLightFlag; i++)
				{
					if (LightSiren_Manager::Instance()->pstManagerHandle->m_stFloodLight[i]._bWorking == true)
					{
						LightSiren_Manager::Instance()->processFloodLightOff(i);
					}
				}
			}
		}

		if(pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag && \
			!CHK_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_u32Siren, LightSiren_Manager::LSM_MAX))
		{
			LightSiren_Manager::Instance()->processSirenOff();
		}

		if(pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable && \
			!CHK_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_u32EnforcerLight, LightSiren_Manager::LSM_MAX))
		{
			LightSiren_Manager::Instance()->processEnforcerLightOff();
		}
	}
}

void RsApplyParams::ApplyLedStatusParam(const void *pOld, const void *pNew)
{
#ifdef _SUPPORT_DEVICE_LEDSTATUS_
    if ((pIpcJParmManage().getFuncSwitch()->LedStatuMode == 1) ||
        (pIpcJParmManage().getFuncSwitch()->LedStatuMode == 4))
    {
        IpcSysJsonPara::LedStatusParam_t *pstOldParam = (IpcSysJsonPara::LedStatusParam_t *)pOld;
        IpcSysJsonPara::LedStatusParam_t *pstNewParam = (IpcSysJsonPara::LedStatusParam_t *)pNew;

        if (pstNewParam->LedStatusSwitch != pstOldParam->LedStatusSwitch)
        {
            if (pstNewParam->LedStatusSwitch == 0)
            {
                LedManage::Instance()->SetStatus(LedManage::LED_SWITCH_OFF);
            }
            else
            {
                LedManage::Instance()->SetStatus(LedManage::LED_SWITCH_OFF_TO_ON);
            }
        }
    }
#endif
}

void RsApplyParams::ApplyPTZConsumerParam(const void *pOld, const void *pNew)
{
}

void RsApplyParams::ApplyDoorLockParam(const void *pOld, const void *pNew)
{
}

void RsApplyParams::ApplyRS485Param(const void *pOld, const void *pNew)
{
}

void RsApplyParams::ApplyWiegandParam(const void *pOld, const void *pNew)
{
}

void RsApplyParams::ApplySIPParam(const void *pOld, const void *pNew)
{
}

