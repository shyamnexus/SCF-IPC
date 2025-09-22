#include "alarmmanage.h"
#include "alarmio.h"
#include "linkrecord.h"
#include "log.h"
#include "systimemanage.h"
#ifdef _SUPPORT_SNAP_
#include "snapmanager.h"
#endif
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
#include "pub_metadata.h"
#endif
#ifdef _SUPPORT_NETWORK_ONVIF_
#include "onvifparamadapter.h"
#endif
#include "NewEventAlarm.h"
#ifdef _SUPPORT_EMAIL_
#include "emailmanage.h"
#endif
#ifdef _SUPPORT_FTP_
#include "ftpuploader.h"
#ifdef _SUPPORT_VIDEO_UPLOAD_
#include "ftpvideomanage.h"
#endif
#endif
#ifdef _SUPPORT_CLOUDSTORAGE_
#include "cloudimagesnaper.h"
#ifdef _SUPPORT_VIDEO_UPLOAD_
#include "cloudvideomaker.h"
#endif
#endif
#ifdef _SUPPORT_RS_CLOUD_
#include "rs_msg_push.h"
#include "rs_scene_manage.h"
#endif
#include "disarmmanage.h"
#include "audioplay_user.h"
#include "mainthread.h"
#include "lightsiren_manager.h"
#include "recordthread.h"
#include "comm_def.h"
#include "RSNetProtocol.h"
#include "recordmanage.h"
#include "product_category_manage.h"
 void link_log(int s32LogMainType, int s32LogSubType, int s32LogOperation, unsigned char u8LogAlarmChn = 0, bool bLogAlarmRecord = false)
{
    if (pIpcJParmManage().getFuncSwitch()->LogEnable)
    {
        IpcLog_t stLog{};
        stLog.MainType = s32LogMainType;
        stLog.SubType = s32LogSubType;
        stLog.Operation = s32LogOperation;
        if (s32LogMainType == LOG_ALARM)
        {
            SET_BIT_UNINT(&stLog.LogInfo.AlarmLog.ChnID, u8LogAlarmChn);
            stLog.LogInfo.AlarmLog.Record = bLogAlarmRecord;
        }
        else if ((s32LogMainType == LOG_NETWORK) && (s32LogSubType == NET_UP))
        {
            std::string sIpAddr = GetDevIpAddr();
            rs_strcpy_s(stLog.LogInfo.NetworkLog.IPaddr, sizeof(stLog.LogInfo.NetworkLog.IPaddr), sIpAddr.c_str());

            const IpcSysJsonPara::UserParam_t *pstUserParam = NULL;
            GetStructPtrM(pstUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
            rs_memcpy_s(stLog.LogInfo.NetworkLog.UserName, sizeof(stLog.LogInfo.NetworkLog.UserName),
                        pstUserParam->UserName, sizeof(stLog.LogInfo.NetworkLog.UserName));
        }

        Log::Instance()->WriteLog(stLog);
    }
}
 void link_rtsp_alarm(unsigned char u8AlarmSeq, int s32RtspAlarmType, bool bLinkState, unsigned char u8SnapChn)
{
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    
    SnapManager::Image img;
    if (SnapManager::GetImage(img, u8SnapChn, 640, 480))
    {
        pub_common::cfgMeta::eventInfo stEventInfo{};

        
        const IpcSysJsonPara::DstParam_t *pstDstParam = NULL;
        GetStructPtrM(pstDstParam, IpcSysJsonPara::DstParam_t, IpcSysJsonPara::TYPE_SYSTEM_DST);

        time_t sec = time(NULL);
        if (pstDstParam->DstSwitch)
        {
            sec -= pstDstParam->OffSet ? 2 * 60 * 60 : 60 * 60;
        }
        gmtime_r(&sec, &stEventInfo.time);

        
        const IpcSysJsonPara::RtspParam_t *pstRtspParam = NULL;
        GetStructPtrM(pstRtspParam, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);
        int s32Platform = (int)pub_common::cfgMeta::platformSupport::none;
        if (pstRtspParam->MetaDataPlatform == 1)
        {
            s32Platform = (int)pub_common::cfgMeta::platformSupport::general;
        }
        else if (pstRtspParam->MetaDataPlatform == 2)
        {
            s32Platform = (int)pub_common::cfgMeta::platformSupport::milestone;
        }

        stEventInfo.sourceToken = std::string("VideoSourceToken_") + std::to_string(u8AlarmSeq + 1);
        stEventInfo.status = bLinkState;

        SharedCArray vEncodeSnapData = AiTools::base64Encode(img.Data.data(), img.Data.size());
        stEventInfo.attr.sceneImage = vEncodeSnapData.data();
        pub_common::cfgMeta::alarm_write(u8AlarmSeq, s32RtspAlarmType, stEventInfo, s32Platform);
    }
#endif
}
 void link_onvif_alarm(unsigned char u8AlarmSeq, unsigned char u8LinkChn, int s32OnvifAlarmType, bool bLinkState)
{
#ifdef _SUPPORT_NETWORK_ONVIF_
    if (pIpcJParmManage().getFuncSwitch()->OnvifEnable && OnvifParamAdpter::Instance())
    {
        OnvifParamAdpter::Instance()->SendAlarmInfo(u8LinkChn, (ONVIF_ALARM_TYPE_E)s32OnvifAlarmType,
                                                    bLinkState, (s32OnvifAlarmType == ONVIF_ALARM_IO_INPUT) ? u8AlarmSeq : 0);
    }
#endif
}
 void link_alarm_list(int s32AlarmListType, bool bLinkState, bool bRecord, unsigned char u8Chn)
{
    ALARM_INFO_S stAlarmInfo{};
    stAlarmInfo.AlarmType = (TAG_ALARM_TYPE_E)s32AlarmListType;
    stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
    stAlarmInfo.GeneralAlarm.s32Channel = u8Chn;
    stAlarmInfo.GeneralAlarm.s32Status = bLinkState;
    stAlarmInfo.GeneralAlarm.u32ChannelBit = (1 << u8Chn);
    stAlarmInfo.GeneralAlarm.s8RecState = bRecord;

    newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
}
 void link_rscloud_msgpush(unsigned char u8Chn, AlarmType_E eMainAlarmType, unsigned int u32SubAlarmType, unsigned int u32PushType, unsigned char u8AlarmSeq = 0)
{
#ifdef _SUPPORT_RS_CLOUD_
	if(ProductCategoryManage::Instance()->IsSupportCloud())
	{
	    
	    if (DisarmManage::Instance()->CheckMobilePush())
	    {
	        return;
	    }

	    const IpcSysJsonPara::MobilePush_t *pstMobilePush = NULL;
	    GetStructPtrM(pstMobilePush, IpcSysJsonPara::MobilePush_t, IpcSysJsonPara::TYPE_MOBILE_PUSH);

	    if (pstMobilePush[u8Chn].enable && CHK_BIT_UNINT(&pstMobilePush[u8Chn].subSwitch, u32PushType) &&
	        pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_MOBILEPUSH, u8Chn))
	    {
	        RsMsgPushManage::Instance()->UploadAlarmMsgAndPush(eMainAlarmType, u32SubAlarmType, SysTimeManage::GetSysTime(), u8Chn, u8AlarmSeq);
	    }
	}
#endif
}
 void link_rscloud_scene(unsigned char u8Chn, AlarmType_E eAlarmType)
{
#ifdef _SUPPORT_RS_CLOUD_
    if(ProductCategoryManage::Instance()->IsSupportCloud())
    {
        RsSceneManage::Instance()->UploadCondition(eAlarmType, u8Chn);
    }
#endif
}
 void link_dome_ptz(bool bLinkState, bool bLinkSwitch, int s32LinkName, int s32LinkNum, int s32OperateType)
{
#ifdef __RS_DOME__
    if (pIpcJParmManage().getFuncSwitch()->SupportPTZLinkage)
    {
        if (bLinkState)
        {
            if (bLinkSwitch && LightSiren_Manager::Instance()->pstManagerHandle &&
                CHK_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_u32PtzLinkage, LightSiren_Manager::LSM_MAX) &&
                !CHK_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_u32PtzLinkage, s32OperateType) &&
                (CIntfDomeManage::Instance()->GetReturnPtzLinkagePresetStatusFlag() == false))
            {
                ho::lock_guard lock(LightSiren_Manager::Instance()->pstManagerHandle->m_hmxPtzLinkageTime);

                if (LightSiren_Manager::Instance()->pstManagerHandle->m_u32PtzLinkageTime < 30)
                {
                    LightSiren_Manager::Instance()->pstManagerHandle->m_u32PtzLinkageTime = 30;
                }

                SET_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_u32PtzLinkage, s32OperateType);
                LightSiren_Manager::Instance()->processPtzLinkageOn(s32LinkName, s32LinkNum);
            }
        }
        else
        {
            if (LightSiren_Manager::Instance()->pstManagerHandle &&
                CHK_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_u32PtzLinkage, s32OperateType))
            {
                CLR_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_u32PtzLinkage, s32OperateType);
            }
        }
    }
#endif
}
 void link_email(unsigned char u8AlarmSeq, AlarmType_E eAlarmType, unsigned char u8SnapChnBit)
{
#ifdef _SUPPORT_EMAIL_
    if (pIpcJParmManage().getFuncSwitch()->EmailEnable)
    {
        
        if (DisarmManage::Instance()->CheckEmail())
        {
            return;
        }

        const IpcSysJsonPara::NewEmailParam_t *pstEmail = NULL;
        GetStructPtrM(pstEmail, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);

        if (pstEmail->EmailSwitch && u8SnapChnBit &&
            pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_ELM_NORMAL, 0))
        {
            EmailManage::AlarmInfo_S stAlarmInfo{};
            stAlarmInfo.s32Chn = u8AlarmSeq;
            stAlarmInfo.eType = eAlarmType;
            stAlarmInfo.stTime = SysTimeManage::GetSysTime();

            for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
            {
                if (CHK_BIT(&u8SnapChnBit, s32Chn))
                {
                    stAlarmInfo.AddChnSnap(s32Chn);
                }
            }

            EmailManage::Instance()->AddAlarmEmail(stAlarmInfo);
        }
    }
#endif
}
 void link_ftp(unsigned char u8AlarmSeq, AlarmType_E eAlarmType, bool bLinkState,
              unsigned char u8PicLinkChnBit, unsigned char u8VideoLinkChnBit)
{
#ifdef _SUPPORT_FTP_
    if (pIpcJParmManage().getFuncSwitch()->FtpEnable)
    {
        if (bLinkState)
        {
            const IpcSysJsonPara::NewFtpParam_t *pstFtp = NULL;
            GetStructPtrM(pstFtp, IpcSysJsonPara::NewFtpParam_t, IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);

            if (pstFtp->FtpSwitch)
            {
                // ftp pic
                if ((pstFtp->ReqTypeMask & 0x2) && u8PicLinkChnBit)
                {
                    std::vector<int> vChnLink;

                    for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
                    {
                        if (CHK_BIT(&u8PicLinkChnBit, s32Chn))
                        {
                            vChnLink.push_back(s32Chn);
                        }
                    }

                    FtpUploader::Upload(eAlarmType, vChnLink);
                }

                // ftp video
#ifdef _SUPPORT_VIDEO_UPLOAD_
                if ((pstFtp->ReqTypeMask & 0x4) && u8VideoLinkChnBit)
                {
                    FtpVideoManage::Instance()->StartFtpVideo(u8AlarmSeq, eAlarmType, u8VideoLinkChnBit);
                }
#endif
            }
        }
        else
        {
            // ftp video
#ifdef _SUPPORT_VIDEO_UPLOAD_
            FtpVideoManage::Instance()->StopFtpVideo(u8AlarmSeq, eAlarmType);
#endif
        }
    }
#endif
}
 void link_dropbox(unsigned char u8AlarmSeq, AlarmType_E eAlarmType, bool bLinkState,
                  unsigned char u8PicLinkChnBit, unsigned char u8VideoLinkChnBit)
{
#ifdef _SUPPORT_CLOUDSTORAGE_
    if (pIpcJParmManage().getFuncSwitch()->DropBoxEnable)
    {
        if (bLinkState)
        {
            const IpcSysJsonPara::NewCloudStorage_t *pstCloudStorage = NULL;
            GetStructPtrM(pstCloudStorage, IpcSysJsonPara::NewCloudStorage_t, IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW);

            if (pstCloudStorage->CloudEnable)
            {
                // dropbox pic
                if (u8PicLinkChnBit)
                {
                    std::vector<int> vChnLink;

                    for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
                    {
                        if (CHK_BIT(&u8PicLinkChnBit, s32Chn))
                        {
                            vChnLink.push_back(s32Chn);
                        }
                    }

                    CloudImageSnaper::SnapImage(vChnLink);
                }

                // dropbox video
#ifdef _SUPPORT_VIDEO_UPLOAD_
                if (u8VideoLinkChnBit)
                {
                    CloudVideoMaker::instance()->StartCloudVideo(u8AlarmSeq, eAlarmType, u8VideoLinkChnBit);
                }
#endif
            }
        }
        else
        {
            // dropbox video
#ifdef _SUPPORT_VIDEO_UPLOAD_
            CloudVideoMaker::instance()->StopCloudVideo(u8AlarmSeq, eAlarmType, u8VideoLinkChnBit);
#endif
        }
    }
#endif
}
 void link_enforcer_light(bool bLinkState, bool bLinkSwitch, int s32OperateType)
{
    if (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable)
    {
        
        if (DisarmManage::Instance()->CheckEnforcerLight())
        {
            return;
        }

        const IpcSysJsonPara::FloodLightParam_t *pstFloodLightParam = NULL;
        GetStructPtrM(pstFloodLightParam, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);

        if (bLinkState)
        {
#ifdef __PLATFORM_NT9856X__
            static unsigned long long u64LastSec = 0;
            unsigned long long u64CurSec = SysTimeManage::GetClockMonotonicSec();
            if (u64CurSec - u64LastSec < pstFloodLightParam->DeterrenceInterval)
            {
                return;
            }
            u64LastSec = u64CurSec;
#endif

            if (pstFloodLightParam[0].EnforcerLightSwitch && bLinkSwitch &&
                pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, 0) &&
                LightSiren_Manager::Instance()->pstManagerHandle)
            {
                SET_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_u32EnforcerLight, s32OperateType);

                ho::lock_guard lock(LightSiren_Manager::Instance()->pstManagerHandle->m_hmxEnforcerLightTime);

                if (pstFloodLightParam[0].EnforcerBrightTime > LightSiren_Manager::Instance()->pstManagerHandle->m_u32EnforcerLightTime)
                {
                    LightSiren_Manager::Instance()->pstManagerHandle->m_u32EnforcerLightTime = pstFloodLightParam[0].EnforcerBrightTime;
                }

                if (CHK_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_u32EnforcerLight, LightSiren_Manager::LSM_MAX))
                {
                    LightSiren_Manager::Instance()->processEnforcerLightOn();
                }
            }
        }
        else
        {
            if (LightSiren_Manager::Instance()->pstManagerHandle &&
                CHK_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_u32EnforcerLight, s32OperateType))
            {
                CLR_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_u32EnforcerLight, s32OperateType);

                ho::lock_guard lock(LightSiren_Manager::Instance()->pstManagerHandle->m_hmxEnforcerLightTime);

                if (pstFloodLightParam[0].EnforcerBrightTime > LightSiren_Manager::Instance()->pstManagerHandle->m_u32EnforcerLightTime)
                {
                    LightSiren_Manager::Instance()->pstManagerHandle->m_u32EnforcerLightTime = pstFloodLightParam[0].EnforcerBrightTime;
                }
            }
        }
    }
}
 void link_siren(bool bLinkState, unsigned char u8DeterrenceParamChn, int s32DeterrenceType, int s32OperateType)
{
    if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        
        if (DisarmManage::Instance()->CheckSiren())
        {
            return;
        }

        const IpcSysJsonPara::FloodLightParam_t *pstFloodLightParam = NULL;
        GetStructPtrM(pstFloodLightParam, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
        const IpcSysJsonPara::DeterrenceParam_t *pstDeterrenceParam = NULL;
        GetStructPtrM(pstDeterrenceParam, IpcSysJsonPara::DeterrenceParam_t, IpcSysJsonPara::TYPE_DETERRENCEPARAM);

        if (bLinkState)
        {
#ifdef __PLATFORM_NT9856X__
            static unsigned long long u64LastSec = 0;
            unsigned long long u64CurSec = SysTimeManage::GetClockMonotonicSec();
            if (u64CurSec - u64LastSec < pstFloodLightParam->DeterrenceInterval)
            {
                return;
            }
            u64LastSec = u64CurSec;
#endif

            if (AudioPlayUser::USER_DUALTALK_E != AudioPlayUser::Instance()->GetAudioPlayUser())
            {
                if (pstFloodLightParam[0].SirenSwitch &&
                    CHK_BIT_UNINT(&pstDeterrenceParam[u8DeterrenceParamChn].SirenLinkSwitch, s32DeterrenceType) &&
                    pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SRN_NORMAL, 0) &&
                    LightSiren_Manager::Instance()->pstManagerHandle)
                {
                    ho::lock_guard lock(LightSiren_Manager::Instance()->pstManagerHandle->m_hmxSirenTime);

                    if (CHK_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_u32Siren, LightSiren_Manager::LSM_MAX))
                    {
                        if (pstFloodLightParam[0].SirenTime > LightSiren_Manager::Instance()->pstManagerHandle->m_u32SirenTime)
                        {
                            LightSiren_Manager::Instance()->pstManagerHandle->m_u32SirenTime = pstFloodLightParam[0].SirenTime;
                        }

                        SET_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_u32Siren, s32OperateType);
                        LightSiren_Manager::Instance()->processSirenOn();
                    }
                }
            }
            else 
            {
                IpcSysJsonPara::PreviewCtrl_t stPreviewCtrl[MAX_CHN_NUM], stPreviewCtrlBp[MAX_CHN_NUM];
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl);
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrlBp);

                stPreviewCtrl[0].AudioAlarmSwitch = 0; 

                if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag &&
                    (stPreviewCtrl[0].AudioAlarmSwitch != stPreviewCtrlBp[0].AudioAlarmSwitch))
                {
                    LightSiren_Manager::Instance()->remote_config_siren(stPreviewCtrl[0].AudioAlarmSwitch, false);
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl, false);
                }
            }
        }
        else
        {
            if (LightSiren_Manager::Instance()->pstManagerHandle &&
                CHK_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_u32Siren, s32OperateType))
            {
                CLR_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_u32Siren, s32OperateType);

                if (pstFloodLightParam[0].SirenTime > LightSiren_Manager::Instance()->pstManagerHandle->m_u32SirenTime)
                {
                    LightSiren_Manager::Instance()->pstManagerHandle->m_u32SirenTime = pstFloodLightParam[0].SirenTime;
                }
            }
        }
    }
}
 void link_alarm_light(unsigned char u8AlarmSeq, unsigned char u8CameraChn, bool bLinkState,
                      unsigned char u8LinkIndexBit, int s32OperateType)
{
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag)
    {

        const IpcSysJsonPara::FloodLightParam_t *pstFloodLightParam = NULL;
        GetStructPtrM(pstFloodLightParam, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
        const IpcSysJsonPara::CameraParam_t *pstCamera = NULL;
        GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
#ifdef _SUPPORT_THERMAL_
        u8CameraChn = 0;
#endif
        
        if (DisarmManage::Instance()->CheckAlarmLight() && pstCamera[u8CameraChn].ImageSetting != 3)
        {
            return;
        }

        if (bLinkState && pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, 0))
        {
#ifdef __PLATFORM_NT9856X__
            static unsigned long long u64LastSec = 0;
            unsigned long long u64CurSec = SysTimeManage::GetClockMonotonicSec();
            if (u64CurSec - u64LastSec < pstFloodLightParam->DeterrenceInterval)
            {
                return;
            }
            u64LastSec = u64CurSec;
#endif
             // for (int s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->FloodLightFlag; s32Index++)
            int s32Index = u8AlarmSeq;
            {
                if (LightSiren_Manager::Instance()->pstManagerHandle &&
                    (LightSiren_Manager::Instance()->remote_check_floodlight_appliedmode(s32Index) == LightSiren_Manager::FLT_ALARM_MODE_E) &&
                    (((pstCamera[u8CameraChn].ImageSetting == 3) &&
                      (SdkCp::IR_NIGHT_STATE_E == IrCutManage::Instance()->GetCurIrCutState(u8CameraChn))) ||
                     ((pstCamera[u8CameraChn].ImageSetting != 3 && pstCamera[u8CameraChn].ImageSetting != 0) && pstFloodLightParam[0].FloodLightSwitch &&
                      CHK_BIT(&u8LinkIndexBit, s32Index))))
                {
                    SET_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_stFloodLight[s32Index]._u32AlarmChn[s32OperateType], u8AlarmSeq);

                    if (LightSiren_Manager::Instance()->pstManagerHandle->m_stFloodLight[s32Index]._bWorking == false)
                    {
                        LightSiren_Manager::Instance()->processFloodLightOn(s32Index);
                    }
                }
            }
        }
        else
        {
            for (int s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->FloodLightFlag; s32Index++)
            {
                if (LightSiren_Manager::Instance()->pstManagerHandle &&
                    (LightSiren_Manager::Instance()->remote_check_floodlight_appliedmode(s32Index) == LightSiren_Manager::FLT_ALARM_MODE_E) &&
                    CHK_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_stFloodLight[s32Index]._u32AlarmChn[s32OperateType], u8AlarmSeq))
                {
                    CLR_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_stFloodLight[s32Index]._u32AlarmChn[s32OperateType], u8AlarmSeq);

                    ho::lock_guard lock(LightSiren_Manager::Instance()->pstManagerHandle->m_hmxFloodLightTime[s32Index]);
                    if (pstCamera[u8CameraChn].ImageSetting == 3)
                    {
                        LightSiren_Manager::Instance()->pstManagerHandle->m_u32FloodLightTime[s32Index] = 0;
                    }
                    else if (LightSiren_Manager::Instance()->pstManagerHandle->m_u32FloodLightTime[s32Index] < pstFloodLightParam[0].BrightTime)
                    {
                        LightSiren_Manager::Instance()->pstManagerHandle->m_u32FloodLightTime[s32Index] = pstFloodLightParam[0].BrightTime;
                    }
                }
            }
        }
    }
}
 unsigned int AlarmOutParamToSec(unsigned char u8ParamTime)
{
    if (u8ParamTime == 0)
    {
        return 5;
    }
    else if (u8ParamTime == 1)
    {
        return 10;
    }
    else if (u8ParamTime == 2)
    {
        return 20;
    }
    else if (u8ParamTime == 3)
    {
        return 30;
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "Not match u8ParamTime = %d", u8ParamTime);
        return 0;
    }
}
 void link_alarmout(unsigned char u8AlarmSeq, AlarmType_E eAlarmType, AlarmBase::AlarmStage_E eAlarmStage,
                   AlarmBase::AlarmState_E eAlarmState, unsigned int u32LinkIndexBit)
{
    if (pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum)
    {
        std::map<int, int> mapLinkIndexDelay;
        const IpcSysJsonPara::IOParam_t *pstIOParam = NULL;
        GetStructPtrM(pstIOParam, IpcSysJsonPara::IOParam_t, IpcSysJsonPara::TYPE_ALARM_IO);

        for (int s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum; s32Index++)
        {
            
            if (CHK_BIT_UNINT(&u32LinkIndexBit, s32Index) &&
                (false == DisarmManage::Instance()->CheckAlarmOut(s32Index)) &&
                pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_OUTPUT, s32Index))
            {
                mapLinkIndexDelay[s32Index] = AlarmOutParamToSec(pstIOParam[s32Index].AlarmOutTime);
            }
        }

        AlarmIO::LinkState_E eLinkState = AlarmIO::ALARM_START_LINK_E;
        if (eAlarmStage == AlarmBase::ALARM_END_STAGE_E)
        {
            if (eAlarmState == AlarmBase::ALARM_RELEASE_STATE_E)
            {
                eLinkState = AlarmIO::ALARM_RELEASE_LINK_E;
            }
            else
            {
                eLinkState = AlarmIO::ALARM_END_LINK_E;
            }
        }
        else if (eAlarmStage == AlarmBase::ALARM_STOP_STAGE_E)
        {
            eLinkState = AlarmIO::ALARM_STOP_LINK_E;
        }
        else
        {
            AlarmIO::ALARM_START_LINK_E;
        }

        AlarmIO::Instance()->LinkAlarmOut(u8AlarmSeq, eAlarmType, eLinkState, mapLinkIndexDelay);
    }
}
 void link_record(unsigned char u8AlarmSeq, AlarmType_E eAlarmType, unsigned int u32ScheduleType,
                 unsigned long long u64RecType, AlarmBase::AlarmStage_E eAlarmStage, AlarmBase::AlarmState_E eAlarmState,
                 bool bIntRec, unsigned int u32AlarmListStartType, unsigned int u32AlarmListEndType,
                 std::map<int, int> mapLinkChnDelay)
{
    if (pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
    {
        const IpcSysJsonPara::RecGeneralParam_t *pstRecGenParam = NULL;
        GetStructPtrM(pstRecGenParam, IpcSysJsonPara::RecGeneralParam_t, IpcSysJsonPara::TYPE_RECORD_GENERAL);

        auto iter = mapLinkChnDelay.begin();
        while (1)
        {
            if (iter == mapLinkChnDelay.end())
            {
                break;
            }

            
            
            if (pstRecGenParam[iter->first].ChnSwitch &&
                ((u32ScheduleType == IpcSysJsonPara::JST_MAX) ||
                 pIpcJParmManage().GetTimeScheduleVaule(u32ScheduleType, iter->first)))
            {
                iter++;
            }
            else
            {
                iter = mapLinkChnDelay.erase(iter);
            }
        }

        LinkRecord::LinkState_E eLinkState = LinkRecord::ALARM_START_LINK_E;
        if (eAlarmStage == AlarmBase::ALARM_END_STAGE_E)
        {
            if (eAlarmState == AlarmBase::ALARM_RELEASE_STATE_E)
            {
                eLinkState = LinkRecord::ALARM_RELEASE_LINK_E;
            }
            else
            {
                eLinkState = LinkRecord::ALARM_END_LINK_E;
            }
        }
        else if (eAlarmStage == AlarmBase::ALARM_STOP_STAGE_E)
        {
            eLinkState = LinkRecord::ALARM_STOP_LINK_E;
        }
        else
        {
            LinkRecord::ALARM_START_LINK_E;
        }

        LinkRecord::Instance()->LinkRec(u8AlarmSeq, eAlarmType, u64RecType, eLinkState, bIntRec,
                                        u32AlarmListStartType, u32AlarmListEndType, mapLinkChnDelay);
    }
}
 void link_record_alarm_list(unsigned char u8AlarmSeq, AlarmType_E eAlarmType)
{
    if (pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
    {
        LinkRecord::Instance()->LinkRecAlarmList(u8AlarmSeq, eAlarmType);
    }
}
 void AlarmNormalRecord::ProcessAlarmStart()
{
    unsigned long long u64CurMsec = SysTimeManage::GetClockMonotonicMsec();

    
    if (u64CurMsec >= m_u64NextIntervalMsec)
    {
        LinkRecord();
        LinkRecordAlarmList();

        m_u64NextIntervalMsec = u64CurMsec + 60000;
    }

    
    if (m_eState == ALARM_STOP_STATE_E)
    {
        ChangeStage(ALARM_END_STAGE_E);
    }
}


void AlarmNormalRecord::ProcessAlarmEnd()
{
    if (m_eState == ALARM_START_STATE_E)
    {
        
        ChangeStage(ALARM_START_STAGE_E);
    }
    else
    {
        
        LinkRecord();
    }
}


void AlarmNormalRecord::LinkRecord()
{
    
    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_REC_NORMAL, REC_NORMAL, m_eStage, m_eState, false,
                RECORDSTATUSTYPE_NORMAL, RECORDSTATUSTYPE_NORMAL, {{m_u8Seq, 65}});
}


void AlarmNormalRecord::LinkRecordAlarmList()
{
    link_record_alarm_list(m_u8Seq, m_eMainType);
}

AlarmHdd::AlarmHdd() : AlarmBase(0, "Dev", ALARM_HDD_STATUS, "Alarm_Hdd", 0, true, false, INT_STAT_MAX)
{
    
    LinkRecord::Instance()->SetHddCanRec(false);
}



void AlarmHdd::UpdateState(AlarmState_E eNewState, unsigned int u32NewSubType)
{
    
    if (eNewState != m_eState)
    {
        m_eState = eNewState;
        LinkRecord::Instance()->SetHddCanRec((m_eState == ALARM_START_STATE_E) ? false : true);
    }
}


void AlarmHdd::ProcessAlarmStart()
{
    unsigned long long u64CurMsec = SysTimeManage::GetClockMonotonicMsec();

    
    if (u64CurMsec >= m_u64NextProcMsec)
    {
        HddAlarmLinkAlarmList(false, true);

        m_u64NextProcMsec = u64CurMsec + 10000ULL;
    }

    
    if (u64CurMsec >= m_u64NextIntervalMsec)
    {
        HddAlarmLinkAlarmList(true, true);

        m_u64NextIntervalMsec = u64CurMsec + 86400000;
    }

    
    if (m_eState == ALARM_STOP_STATE_E)
    {
        ChangeStage(ALARM_END_STAGE_E);
    }
}


void AlarmHdd::ProcessAlarmEnd()
{
    if (m_eState == ALARM_START_STATE_E)
    {
        
        ChangeStage(ALARM_START_STAGE_E);
    }
    else
    {
        HddAlarmLinkAlarmList(true, false);
        HddAlarmLinkAlarmList(false, false);

        
        LinkRecord::Instance()->SetHddCanRec(true);
    }
}
 void AlarmHdd::HddAlarmLinkAlarmList(bool bRegularAlarm, bool bLinkState)
{
    unsigned int u32HddStatus[MAX_REC_HDD_NUM]{};
    CHddManage::Instance()->GetHddState((HDD_STATE_E *)u32HddStatus);

    ALARM_INFO_S stAlarmInfo{};
    stAlarmInfo.AlarmType = bRegularAlarm ? HDDSTATUS_REGULAR_ALARM_E : HDDSTATUS_ALARM_E;
    stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
    stAlarmInfo.HddStatusAlarm.HddStatus = u32HddStatus[0];

    newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
}

AlarmNetworkBreak::AlarmNetworkBreak()
    : AlarmBase(0, "Dev", ALARM_OFFLINE, "Alarm_Network_Break", 0, true, false, INT_STAT_MAX)
{
#ifdef _SUPPORT_NETWORK_WIFI_
    MainThread::Instance()->ProcessNetBreak();
#endif
}


void AlarmNetworkBreak::ProcessAlarmEnd()
{
    if (m_eState != ALARM_START_STATE_E)
    {
#ifndef _SUPPORT_NFS_DEBUG_
        MainThread::Instance()->InitNetConnection(RS_TRUE);
#endif

        LinkRecord();
        LinkLog();
    }
}


void AlarmNetworkBreak::LinkLog()
{
    
    link_log(LOG_NETWORK, (m_eStage == ALARM_END_STAGE_E) ? NET_UP : NET_DOWN,
             (m_eStage == ALARM_END_STAGE_E) ? NETWORK_UP : NETWORK_DOWN);
}


void AlarmNetworkBreak::LinkRecord()
{
    const IpcSysJsonPara::RecGeneralParam_t *pstRecGeneral = NULL;
    GetStructPtrM(pstRecGeneral, IpcSysJsonPara::RecGeneralParam_t, IpcSysJsonPara::TYPE_RECORD_GENERAL);

    
    std::map<int, int> mapLinkChnDelay;
    for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
    {
        if (pstRecGeneral[s32Chn].OffLineRecSwitch)
        {
            mapLinkChnDelay[s32Chn] = 5;
        }
    }

    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_MAX, REC_OFFLINEALARM, m_eStage, m_eState, false,
                RECORDSTATUSTYPE_OFFLINE, RECORDSTATUSTYPE_OFFLINE_END, mapLinkChnDelay);
}


void AlarmInput::LinkLog()
{
    
    bool bRec = false;
    for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
    {
        if (LinkRecord::Instance()->GetChnHasAlarmRec(s32Chn, m_eMainType))
        {
            bRec = true;
            break;
        }
    }

    link_log(LOG_ALARM, (m_eStage == ALARM_END_STAGE_E) ? ALARM_IO_STOP : ALARM_IO_START,
             (m_eStage == ALARM_END_STAGE_E) ? IOALARM_END : IOALARM_BEGIN, 0, bRec);
}


void AlarmInput::LinkRtspAlarm()
{
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    link_rtsp_alarm(m_u8Seq, (int)pub_common::cfgMeta::eventTopic::tns1_ioInput, (m_eStage == ALARM_END_STAGE_E) ? false : true, 0);
#endif
}


void AlarmInput::LinkOnvifAlarm()
{
#ifdef _SUPPORT_NETWORK_ONVIF_
    for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        link_onvif_alarm(m_u8Seq, s32Chn, (ONVIF_ALARM_TYPE_E)ONVIF_ALARM_IO_INPUT, (m_eStage == ALARM_END_STAGE_E) ? false : true);
#endif
}


void AlarmInput::LinkAlarmList()
{
    
    for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
    {
        link_alarm_list(IO_ALARM_E, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                        LinkRecord::Instance()->GetChnHasAlarmRec(s32Chn, m_eMainType), s32Chn);
    }
}


void AlarmInput::LinkRsCloudMsgPush()
{
    for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
    {
        link_rscloud_msgpush(s32Chn, m_eMainType, m_u32SubType, IpcSysJsonPara::MOBILEPUSH_IO_E, m_u8Seq);
    }
}


void AlarmInput::LinkRsCloudScene()
{
    link_rscloud_scene(0, m_eMainType);
}


void AlarmInput::LinkEmail()
{
    const IpcSysJsonPara::IOParam_t *pstIoAlarm = NULL;
    GetStructPtrM(pstIoAlarm, IpcSysJsonPara::IOParam_t, IpcSysJsonPara::TYPE_ALARM_IO);

    
    unsigned char u8SnapChnBit = 0;
    for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
    {
        SET_BIT(&u8SnapChnBit, s32Chn);
    }

    link_email(m_u8Seq, m_eMainType, pstIoAlarm[m_u8Seq].EmailLink ? u8SnapChnBit : 0);
}


void AlarmInput::LinkFtp()
{
    const IpcSysJsonPara::IOParam_t *pstIoAlarm = NULL;
    GetStructPtrM(pstIoAlarm, IpcSysJsonPara::IOParam_t, IpcSysJsonPara::TYPE_ALARM_IO);

#if (MAX_CHN_NUM > 1)
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstIoAlarm[m_u8Seq].FtpUploadSwitch ? pstIoAlarm[m_u8Seq].FtpPicLinkChn : 0,
             pstIoAlarm[m_u8Seq].FtpVdUploadSwitch ? pstIoAlarm[m_u8Seq].FtpVideoLinkChn : 0);
#else
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstIoAlarm[m_u8Seq].FtpUploadSwitch ? 1 : 0,
             pstIoAlarm[m_u8Seq].FtpVdUploadSwitch ? 1 : 0);
#endif
}


void AlarmInput::LinkDropbox()
{
    unsigned char u8PicLinkChnBit = 0, u8VideoLinkChnBit = 0;
    const IpcSysJsonPara::IOParam_t *pstIoAlarm = NULL;
    GetStructPtrM(pstIoAlarm, IpcSysJsonPara::IOParam_t, IpcSysJsonPara::TYPE_ALARM_IO);

    SET_BIT(&u8PicLinkChnBit, m_u8Seq);
    SET_BIT(&u8VideoLinkChnBit, m_u8Seq);

    link_dropbox(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                 pstIoAlarm[m_u8Seq].CloudSwitch ? u8PicLinkChnBit : 0,
                 pstIoAlarm[m_u8Seq].CloudVdSwitch ? u8VideoLinkChnBit : 0);
}


void AlarmInput::LinkEnforcerLight()
{
    const IpcSysJsonPara::DeterrenceParam_t *pstDeterrenceParam = NULL;
    GetStructPtrM(pstDeterrenceParam, IpcSysJsonPara::DeterrenceParam_t, IpcSysJsonPara::TYPE_DETERRENCEPARAM);

    link_enforcer_light((m_eStage == ALARM_END_STAGE_E) ? false : true,
                        CHK_BIT_UNINT(&pstDeterrenceParam[0].WarningLightLinkSwitch, DETERRENCE_IO),
                        LightSiren_Manager::LSM_IO_E);
}


void AlarmInput::LinkSiren()
{
    link_siren((m_eStage == ALARM_START_STAGE_E) ? true : false, m_u8Seq, DETERRENCE_IO, LightSiren_Manager::LSM_IO_E);
}


void AlarmInput::LinkAlarmLight()
{
    unsigned char u8LinkIndexBit = 0;
    const IpcSysJsonPara::DeterrenceParam_t *pstDeterrenceParam = NULL;
    GetStructPtrM(pstDeterrenceParam, IpcSysJsonPara::DeterrenceParam_t, IpcSysJsonPara::TYPE_DETERRENCEPARAM);

    
    for (int s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->FloodLightFlag; s32Index++)
    {
        SET_BIT(&u8LinkIndexBit, s32Index);
        link_alarm_light(s32Index, s32Index, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                         CHK_BIT_UNINT(&pstDeterrenceParam[m_u8Seq].FloodLightLinkSwitch, DETERRENCE_IO) ? u8LinkIndexBit : 0,
                         LightSiren_Manager::LSM_IO_E);
    }
}


void AlarmInput::LinkAlarmOut()
{
    const IpcSysJsonPara::IOParam_t *pstIoAlarm = NULL;
    GetStructPtrM(pstIoAlarm, IpcSysJsonPara::IOParam_t, IpcSysJsonPara::TYPE_ALARM_IO);

    link_alarmout(m_u8Seq, m_eMainType, m_eStage, m_eState, pstIoAlarm[m_u8Seq].AlarmOutManager);
}


void AlarmInput::LinkRecord()
{
    
    unsigned int u32RecType = REC_IOALARM;

    
    std::map<int, int> mapLinkChnDelay;
    const IpcSysJsonPara::IOParam_t *pstIoAlarm = NULL;
    GetStructPtrM(pstIoAlarm, IpcSysJsonPara::IOParam_t, IpcSysJsonPara::TYPE_ALARM_IO);

    if (pstIoAlarm[m_u8Seq].RecordSwitch)
    {
        for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        {
#if (MAX_CHN_NUM > 1)
            if (CHK_BIT(&pstIoAlarm[m_u8Seq].RecordLink, s32Chn))
#endif
            {
                mapLinkChnDelay[s32Chn] = CRecordManage::GetAlarmRecordDelay(pstIoAlarm[m_u8Seq].RecordDelayTime);
            }
        }
    }

    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_REC_IO, u32RecType, m_eStage, m_eState, false,
                RECORDSTATUSTYPE_IO, RECORDSTATUSTYPE_IO_END, mapLinkChnDelay);
}


void AlarmInput::LinkRecordAlarmList()
{
    link_record_alarm_list(m_u8Seq, m_eMainType);
}

AlarmIntManage::AlarmIntManage(unsigned char u8AlarmSeq, unsigned int u32SubType)
    : AlarmBase(u8AlarmSeq, "CH" + std::to_string(u8AlarmSeq + 1),
                ALARM_INT_MANAGE, "Alarm_Int_Manage", u32SubType,
                true, false, INT_STAT_MAX)
{
    m_mapSmartState[u32SubType] = true;
    SET_BIT_UNINT(&m_u32ProcessedSmart, u32SubType);
}
 void AlarmIntManage::UpdateState(AlarmState_E eNewState, unsigned int u32SubType)
{
    auto iter = m_mapSmartState.find(u32SubType);

    if (iter == m_mapSmartState.end())
    {
        
        if (eNewState == ALARM_START_STATE_E)
        {
            m_mapSmartState[u32SubType] = true;
            m_mapSmartIntervalMsec[u32SubType] = 0;
            SET_BIT_UNINT(&m_u32ProcessedSmart, u32SubType);

            unsigned int u32SmartType = 0;
            SET_BIT_UNINT(&u32SmartType, u32SubType);
            IntAlarmLinkAlarmList(true, u32SmartType);
        }
    }
    else if (eNewState == ALARM_RELEASE_STATE_E)
    {
        
        m_mapSmartState.erase(u32SubType);
    }
    else
    {
        
        if (eNewState != m_mapSmartState[u32SubType])
        {
            m_mapSmartIntervalMsec[u32SubType] = 0;
        }

        
        m_mapSmartState[u32SubType] = (eNewState == ALARM_START_STATE_E) ? true : false;
    }
}


void AlarmIntManage::ProcessAlarmStart()
{
    unsigned long long u64CurMsec = SysTimeManage::GetClockMonotonicMsec();

    
    
    unsigned int u32SmartType = 0;
    for (auto iter = m_mapSmartIntervalMsec.begin(); iter != m_mapSmartIntervalMsec.end(); iter++)
    {
        auto iter_state = m_mapSmartState.find(iter->first);
        if ((iter_state != m_mapSmartState.end()) && iter_state->second &&
            (u64CurMsec >= iter->second))
        {
            SET_BIT_UNINT(&u32SmartType, iter->first);
            iter->second = u64CurMsec + 10000ULL;
        }
    }
    if (u32SmartType)
    {
        IntAlarmLinkAlarmList(true, u32SmartType);
    }

    
    if (u64CurMsec >= m_u64NextIntervalMsec)
    {
        LinkRecordAlarmList();

        m_u64NextIntervalMsec = u64CurMsec + 10000ULL;
    }

    
    if (m_mapSmartState.empty())
    {
        ChangeStage(ALARM_END_STAGE_E);
    }
}


void AlarmIntManage::ProcessAlarmEnd()
{
    if (false == m_mapSmartState.empty()) 
    {
        ChangeStage(ALARM_START_STAGE_E);
    }
    else
    {
        
        unsigned int u32SmartType = 0;

        for (int s32IntType = 0; s32IntType < INT_STAT_MAX; s32IntType++)
        {
            if (CHK_BIT_UNINT(&m_u32ProcessedSmart, s32IntType))
            {
                SET_BIT_UNINT(&u32SmartType, s32IntType);
            }
        }

        if (u32SmartType)
        {
            IntAlarmLinkAlarmList(false, u32SmartType);
        }
    }
}


void AlarmIntManage::LinkRecordAlarmList()
{
    link_record_alarm_list(m_u8Seq, m_eMainType);
}
 void AlarmIntManage::IntAlarmLinkAlarmList(bool bLinkState, unsigned int u32SmartType)
{
    ALARM_INFO_S stAlarmInfo{};
    stAlarmInfo.AlarmType = INT_MANAGE_ALARM_E;
    stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
    stAlarmInfo.GeneralAlarm.u32TriggerChn = m_u8Seq;
    stAlarmInfo.GeneralAlarm.s32Channel = m_u8Seq;
    stAlarmInfo.GeneralAlarm.s32Status = bLinkState;
    stAlarmInfo.GeneralAlarm.u32ChannelBit = (1 << m_u8Seq);
    stAlarmInfo.GeneralAlarm.s8RecState = LinkRecord::Instance()->GetChnHasAlarmRec(m_u8Seq, m_eMainType);
    stAlarmInfo.GeneralAlarm.u32SmartType = u32SmartType;

    newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
}


void AlarmMotion::LinkLog()
{
    link_log(LOG_ALARM, (m_eStage == ALARM_END_STAGE_E) ? ALARM_MOTION_STOP : ALARM_MOTION_START,
             (m_eStage == ALARM_END_STAGE_E) ? MOTION_END : MOTION_BEGIN,
             m_u8Seq, LinkRecord::Instance()->GetChnHasAlarmRec(m_u8Seq, m_eMainType));
}


void AlarmMotion::LinkRtspAlarm()
{
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    link_rtsp_alarm(m_u8Seq, (int)pub_common::cfgMeta::eventTopic::tns1_motion, (m_eStage == ALARM_END_STAGE_E) ? false : true, m_u8Seq);
#endif
}


void AlarmMotion::LinkOnvifAlarm()
{
#ifdef _SUPPORT_NETWORK_ONVIF_
    link_onvif_alarm(m_u8Seq, m_u8Seq, (ONVIF_ALARM_TYPE_E)ONVIF_ALARM_MOTION, (m_eStage == ALARM_END_STAGE_E) ? false : true);
#endif
}


void AlarmMotion::LinkAlarmList()
{
    link_alarm_list(MOTION_ALARM_E, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                    LinkRecord::Instance()->GetChnHasAlarmRec(m_u8Seq, m_eMainType), m_u8Seq);
}


void AlarmMotion::LinkRsCloudMsgPush()
{
    link_rscloud_msgpush(m_u8Seq, m_eMainType, m_u32SubType, IpcSysJsonPara::MOBILEPUSH_MOTION_E);
}


void AlarmMotion::LinkRsCloudScene()
{
    link_rscloud_scene(m_u8Seq, m_eMainType);
}


void AlarmMotion::LinkDomePtz()
{
    const IpcSysJsonPara::MotionParam_t *pstMotion = NULL;
    GetStructPtrM(pstMotion, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);

    link_dome_ptz((m_eStage == ALARM_END_STAGE_E) ? false : true, pstMotion[m_u8Seq].ptzLinkageInfo.PtzLinkageEnable,
                  pstMotion[m_u8Seq].ptzLinkageInfo.PtzLinkageName, pstMotion[m_u8Seq].ptzLinkageInfo.PtzLinkageNum,
                  LightSiren_Manager::LSM_MOTION_E);
}


void AlarmMotion::LinkEmail()
{
    const IpcSysJsonPara::MotionParam_t *pstMotion = NULL;
    GetStructPtrM(pstMotion, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);

    unsigned char u8SnapChnBit = 0;
    SET_BIT(&u8SnapChnBit, m_u8Seq);
    link_email(m_u8Seq, m_eMainType, pstMotion[m_u8Seq].EmailLink ? u8SnapChnBit : 0);
}


void AlarmMotion::LinkFtp()
{
    const IpcSysJsonPara::MotionParam_t *pstMotion = NULL;
    GetStructPtrM(pstMotion, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);

#if (MAX_CHN_NUM > 1)
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstMotion[m_u8Seq].FtpUploadSwitch ? pstMotion[m_u8Seq].FtpPicLinkChn : 0,
             pstMotion[m_u8Seq].FtpVdUploadSwitch ? pstMotion[m_u8Seq].FtpVideoLinkChn : 0);
#else
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstMotion[m_u8Seq].FtpUploadSwitch ? 1 : 0,
             pstMotion[m_u8Seq].FtpVdUploadSwitch ? 1 : 0);
#endif
}


void AlarmMotion::LinkDropbox()
{
    unsigned char u8PicLinkChnBit = 0, u8VideoLinkChnBit = 0;
    const IpcSysJsonPara::MotionParam_t *pstMotion = NULL;
    GetStructPtrM(pstMotion, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);

    SET_BIT(&u8PicLinkChnBit, m_u8Seq);
    SET_BIT(&u8VideoLinkChnBit, m_u8Seq);

    link_dropbox(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                 pstMotion[m_u8Seq].CloudSwitch ? u8PicLinkChnBit : 0,
                 pstMotion[m_u8Seq].CloudVdSwitch ? u8VideoLinkChnBit : 0);
}


void AlarmMotion::LinkEnforcerLight()
{
    const IpcSysJsonPara::MotionParam_t *pstMotion = NULL;
    GetStructPtrM(pstMotion, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);

    link_enforcer_light((m_eStage == ALARM_END_STAGE_E) ? false : true, pstMotion[m_u8Seq].DeterrenceLinkSwitch,
                        LightSiren_Manager::LSM_MOTION_E);
}


void AlarmMotion::LinkSiren()
{
    link_siren((m_eStage == ALARM_START_STAGE_E) ? true : false, m_u8Seq, DETERRENCE_MD, LightSiren_Manager::LSM_MOTION_E);
}


void AlarmMotion::LinkAlarmLight()
{
    unsigned char u8LinkIndexBit = 0;

    
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag > 1)
    {
        SET_BIT(&u8LinkIndexBit, m_u8Seq);
    }
    else
    {
        SET_BIT(&u8LinkIndexBit, 0);
    }

    const IpcSysJsonPara::MotionParam_t *pstMotion = NULL;
    GetStructPtrM(pstMotion, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);

    link_alarm_light(m_u8Seq, m_u8Seq, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                     pstMotion[m_u8Seq].DeterrenceLinkSwitch ? u8LinkIndexBit : 0,
                     LightSiren_Manager::LSM_MOTION_E);
}


void AlarmMotion::LinkAlarmOut()
{
    const IpcSysJsonPara::MotionParam_t *pstMotion = NULL;
    GetStructPtrM(pstMotion, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);

    link_alarmout(m_u8Seq, m_eMainType, m_eStage, m_eState,
                  pstMotion[m_u8Seq].IoSwitch ? pstMotion[m_u8Seq].AlarmOutManager : 0);
}


void AlarmMotion::LinkRecord()
{
    
    unsigned int u32RecType = REC_MDALARM;
    if (CHK_BIT_UNINT(&m_u32SubType, SUB_ALARM_PERSON))
    {
        u32RecType |= REC_PERSON_SUB_ALARM;
    }
    if (CHK_BIT_UNINT(&m_u32SubType, SUB_ALARM_VEHICLE))
    {
        u32RecType |= REC_VEHICLE_SUB_ALARM;
    }

    
    std::map<int, int> mapLinkChnDelay;
    const IpcSysJsonPara::MotionParam_t *pstMotion = NULL;
    GetStructPtrM(pstMotion, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);

    if (pstMotion[m_u8Seq].RecordSwitch)
    {
#if (MAX_CHN_NUM > 1)
        for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        {
            if (CHK_BIT(&pstMotion[m_u8Seq].RecordLink, s32Chn))
            {
                mapLinkChnDelay[s32Chn] = CRecordManage::GetAlarmRecordDelay(pstMotion[m_u8Seq].RecordDelayTime);
            }
        }
#else
        mapLinkChnDelay[m_u8Seq] = CRecordManage::GetAlarmRecordDelay(pstMotion[m_u8Seq].RecordDelayTime);
#endif
    }

    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_REC_MOTION, u32RecType, m_eStage, m_eState, false,
                RECORDSTATUSTYPE_MOTION, RECORDSTATUSTYPE_MOTION_END, mapLinkChnDelay);
}


void AlarmMotion::LinkRecordAlarmList()
{
    link_record_alarm_list(m_u8Seq, m_eMainType);
}


void AlarmFD::LinkLog()
{
    link_log(LOG_ALARM, (m_eStage == ALARM_END_STAGE_E) ? ALARM_FD_STOP : ALARM_FD_START,
             (m_eStage == ALARM_END_STAGE_E) ? FD_END : FD_BEGIN,
             m_u8Seq, LinkRecord::Instance()->GetChnHasAlarmRec(m_u8Seq, m_eMainType));
}


void AlarmFD::LinkRtspAlarm()
{
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    link_rtsp_alarm(m_u8Seq, (int)pub_common::cfgMeta::eventTopic::tns1_fd, (m_eStage == ALARM_END_STAGE_E) ? false : true, m_u8Seq);
#endif
}


void AlarmFD::LinkOnvifAlarm()
{
#ifdef _SUPPORT_NETWORK_ONVIF_
    link_onvif_alarm(m_u8Seq, m_u8Seq, (ONVIF_ALARM_TYPE_E)ONVIF_ALARM_FD, (m_eStage == ALARM_END_STAGE_E) ? false : true);
#endif
}


void AlarmFD::LinkRsCloudMsgPush()
{
    link_rscloud_msgpush(m_u8Seq, m_eMainType, m_u32SubType, IpcSysJsonPara::MOBILEPUSH_FD_E);
}


void AlarmFD::LinkRsCloudScene()
{
    link_rscloud_scene(m_u8Seq, m_eMainType);
}


void AlarmFD::LinkDomePtz()
{
    const IpcSysJsonPara::PDFDCCParam_t *pstFD = NULL;
    GetStructPtrM(pstFD, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);

    link_dome_ptz((m_eStage == ALARM_END_STAGE_E) ? false : true, pstFD[m_u8Seq].ptzLinkageInfo.PtzLinkageEnable,
                  pstFD[m_u8Seq].ptzLinkageInfo.PtzLinkageName, pstFD[m_u8Seq].ptzLinkageInfo.PtzLinkageNum,
                  LightSiren_Manager::LSM_FD_E);
}


void AlarmFD::LinkEmail()
{
    const IpcSysJsonPara::PDFDCCParam_t *pstFD = NULL;
    GetStructPtrM(pstFD, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);

    unsigned char u8SnapChnBit = 0;
    SET_BIT(&u8SnapChnBit, m_u8Seq);
    link_email(m_u8Seq, m_eMainType, pstFD[m_u8Seq].EmailLink ? u8SnapChnBit : 0);
}


void AlarmFD::LinkFtp()
{
    const IpcSysJsonPara::PDFDCCParam_t *pstFD = NULL;
    GetStructPtrM(pstFD, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);

#if (MAX_CHN_NUM > 1)
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstFD[m_u8Seq].FtpUploadSwitch ? pstFD[m_u8Seq].FtpPicLinkChn : 0,
             pstFD[m_u8Seq].FtpVdUploadSwitch ? pstFD[m_u8Seq].FtpVideoLinkChn : 0);
#else
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstFD[m_u8Seq].FtpUploadSwitch ? 1 : 0,
             pstFD[m_u8Seq].FtpVdUploadSwitch ? 1 : 0);
#endif
}


void AlarmFD::LinkDropbox()
{
    unsigned char u8PicLinkChnBit = 0, u8VideoLinkChnBit = 0;
    const IpcSysJsonPara::PDFDCCParam_t *pstFD = NULL;
    GetStructPtrM(pstFD, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);

    SET_BIT(&u8PicLinkChnBit, m_u8Seq);
    SET_BIT(&u8VideoLinkChnBit, m_u8Seq);

    link_dropbox(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                 pstFD[m_u8Seq].CloudSwitch ? u8PicLinkChnBit : 0,
                 pstFD[m_u8Seq].CloudVdSwitch ? u8VideoLinkChnBit : 0);
}


void AlarmFD::LinkEnforcerLight()
{
    const IpcSysJsonPara::PDFDCCParam_t *pstFD = NULL;
    GetStructPtrM(pstFD, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);

    link_enforcer_light((m_eStage == ALARM_END_STAGE_E) ? false : true, pstFD[m_u8Seq].DeterrenceLinkSwitch,
                        LightSiren_Manager::LSM_FD_E);
}


void AlarmFD::LinkSiren()
{
    link_siren((m_eStage == ALARM_START_STAGE_E) ? true : false, m_u8Seq, DETERRENCE_FD, LightSiren_Manager::LSM_FD_E);
}


void AlarmFD::LinkAlarmLight()
{
    unsigned char u8LinkIndexBit = 0;

    
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag > 1)
    {
        SET_BIT(&u8LinkIndexBit, m_u8Seq);
    }
    else
    {
        SET_BIT(&u8LinkIndexBit, 0);
    }

    const IpcSysJsonPara::PDFDCCParam_t *pstFD = NULL;
    GetStructPtrM(pstFD, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);

    link_alarm_light(m_u8Seq, m_u8Seq, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                     pstFD[m_u8Seq].DeterrenceLinkSwitch ? u8LinkIndexBit : 0,
                     LightSiren_Manager::LSM_FD_E);
}


void AlarmFD::LinkAlarmOut()
{
    const IpcSysJsonPara::PDFDCCParam_t *pstFD = NULL;
    GetStructPtrM(pstFD, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);

    link_alarmout(m_u8Seq, m_eMainType, m_eStage, m_eState,
                  pstFD[m_u8Seq].IoSwitch ? pstFD[m_u8Seq].AlarmOutManager : 0);
}


void AlarmFD::LinkRecord()
{
    
    unsigned int u32RecType = REC_SMART_FD;

    
    std::map<int, int> mapLinkChnDelay;
    const IpcSysJsonPara::PDFDCCParam_t *pstFD = NULL;
    GetStructPtrM(pstFD, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);

    if (pstFD[m_u8Seq].RecordSwitch)
    {
#if (MAX_CHN_NUM > 1)
        for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        {
            if (CHK_BIT(&pstFD[m_u8Seq].RecordLink, s32Chn))
            {
                mapLinkChnDelay[s32Chn] = CRecordManage::GetAlarmRecordDelay(pstFD[m_u8Seq].RecordDelayTime);
            }
        }
#else
        mapLinkChnDelay[m_u8Seq] = CRecordManage::GetAlarmRecordDelay(pstFD[m_u8Seq].RecordDelayTime);
#endif
    }

    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_MAX, u32RecType, m_eStage, m_eState, true,
                RECORDSTATUSTYPE_SMART, RECORDSTATUSTYPE_SMART_END, mapLinkChnDelay);
}


void AlarmFaceAttribute::LinkRtspAlarm()
{
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    link_rtsp_alarm(m_u8Seq, (int)pub_common::cfgMeta::eventTopic::tns1_ad, (m_eStage == ALARM_END_STAGE_E) ? false : true, m_u8Seq);
#endif
}


void AlarmFaceAttribute::LinkOnvifAlarm()
{
#ifdef _SUPPORT_NETWORK_ONVIF_
    link_onvif_alarm(m_u8Seq, m_u8Seq, (ONVIF_ALARM_TYPE_E)ONVIF_ALARM_AD, (m_eStage == ALARM_END_STAGE_E) ? false : true);
#endif
}


void AlarmFaceAttribute::LinkEmail()
{
    const IpcSysJsonPara::FaceAttribute_Param_t *pstFaceAttribute = NULL;
    GetStructPtrM(pstFaceAttribute, IpcSysJsonPara::FaceAttribute_Param_t, IpcSysJsonPara::TYPE_AIFACEATT);

    unsigned char u8SnapChnBit = 0;
    SET_BIT(&u8SnapChnBit, m_u8Seq);
    link_email(m_u8Seq, m_eMainType, pstFaceAttribute[m_u8Seq].EmailSwitch ? u8SnapChnBit : 0);
}


void AlarmFaceAttribute::LinkFtp()
{
    const IpcSysJsonPara::FaceAttribute_Param_t *pstFaceAttribute = NULL;
    GetStructPtrM(pstFaceAttribute, IpcSysJsonPara::FaceAttribute_Param_t, IpcSysJsonPara::TYPE_AIFACEATT);

#if (MAX_CHN_NUM > 1)
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstFaceAttribute[m_u8Seq].FtpPicSwitch ? pstFaceAttribute[m_u8Seq].FtpPicLinkChn : 0,
             pstFaceAttribute[m_u8Seq].FtpVdSwitch ? pstFaceAttribute[m_u8Seq].FtpVideoLinkChn : 0);
#else
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstFaceAttribute[m_u8Seq].FtpPicSwitch ? 1 : 0,
             pstFaceAttribute[m_u8Seq].FtpVdSwitch ? 1 : 0);
#endif
}


void AlarmFaceAttribute::LinkDropbox()
{
    unsigned char u8PicLinkChnBit = 0, u8VideoLinkChnBit = 0;
    const IpcSysJsonPara::FaceAttribute_Param_t *pstFaceAttribute = NULL;
    GetStructPtrM(pstFaceAttribute, IpcSysJsonPara::FaceAttribute_Param_t, IpcSysJsonPara::TYPE_AIFACEATT);

    SET_BIT(&u8PicLinkChnBit, m_u8Seq);
    SET_BIT(&u8VideoLinkChnBit, m_u8Seq);

    link_dropbox(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                 pstFaceAttribute[m_u8Seq].CloudPicSwitch ? u8PicLinkChnBit : 0,
                 pstFaceAttribute[m_u8Seq].CloudVdSwitch ? u8VideoLinkChnBit : 0);
}


void AlarmFaceAttribute::LinkEnforcerLight()
{
    const IpcSysJsonPara::FaceAttribute_Param_t *pstFaceAttribute = NULL;
    GetStructPtrM(pstFaceAttribute, IpcSysJsonPara::FaceAttribute_Param_t, IpcSysJsonPara::TYPE_AIFACEATT);

    link_enforcer_light((m_eStage == ALARM_END_STAGE_E) ? false : true, false,
                        LightSiren_Manager::LSM_AD_E);
}


void AlarmFaceAttribute::LinkSiren()
{
    link_siren((m_eStage == ALARM_START_STAGE_E) ? true : false, m_u8Seq, DETERRENCE_AD, LightSiren_Manager::LSM_AD_E);
}


void AlarmFaceAttribute::LinkAlarmLight()
{
    unsigned char u8LinkIndexBit = 0;

    
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag > 1)
    {
        SET_BIT(&u8LinkIndexBit, m_u8Seq);
    }
    else
    {
        SET_BIT(&u8LinkIndexBit, 0);
    }

    const IpcSysJsonPara::FaceAttribute_Param_t *pstFaceAttribute = NULL;
    GetStructPtrM(pstFaceAttribute, IpcSysJsonPara::FaceAttribute_Param_t, IpcSysJsonPara::TYPE_AIFACEATT);

    link_alarm_light(m_u8Seq, m_u8Seq, (m_eStage == ALARM_END_STAGE_E) ? false : true, 0, LightSiren_Manager::LSM_AD_E);
}


void AlarmFaceAttribute::LinkAlarmOut()
{
    const IpcSysJsonPara::FaceAttribute_Param_t *pstFaceAttribute = NULL;
    GetStructPtrM(pstFaceAttribute, IpcSysJsonPara::FaceAttribute_Param_t, IpcSysJsonPara::TYPE_AIFACEATT);

    link_alarmout(m_u8Seq, m_eMainType, m_eStage, m_eState, pstFaceAttribute[m_u8Seq].AlarmOutManager);
}


void AlarmFaceAttribute::LinkRecord()
{
    
    unsigned int u32RecType = REC_FD_ATTRIBUTE;

    
    std::map<int, int> mapLinkChnDelay;
    const IpcSysJsonPara::FaceAttribute_Param_t *pstFaceAttribute = NULL;
    GetStructPtrM(pstFaceAttribute, IpcSysJsonPara::FaceAttribute_Param_t, IpcSysJsonPara::TYPE_AIFACEATT);

    if (pstFaceAttribute[m_u8Seq].RecordSwitch)
    {
#if (MAX_CHN_NUM > 1)
        for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        {
            if (CHK_BIT(&pstFaceAttribute[m_u8Seq].RecordLink, s32Chn))
            {
                mapLinkChnDelay[s32Chn] = CRecordManage::GetAlarmRecordDelay(pstFaceAttribute[m_u8Seq].RecordDelayTime);
            }
        }
#else
        mapLinkChnDelay[m_u8Seq] = CRecordManage::GetAlarmRecordDelay(pstFaceAttribute[m_u8Seq].RecordDelayTime);
#endif
    }

    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_MAX, u32RecType, m_eStage, m_eState, true,
                RECORDSTATUSTYPE_SMART, RECORDSTATUSTYPE_SMART_END, mapLinkChnDelay);
}


void AlarmPD::LinkLog()
{
    link_log(LOG_ALARM, (m_eStage == ALARM_END_STAGE_E) ? ALARM_PD_STOP : ALARM_PD_START,
             (m_eStage == ALARM_END_STAGE_E) ? PD_END : PD_BEGIN,
             m_u8Seq, LinkRecord::Instance()->GetChnHasAlarmRec(m_u8Seq, m_eMainType));
}


void AlarmPD::LinkRtspAlarm()
{
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    link_rtsp_alarm(m_u8Seq, (int)pub_common::cfgMeta::eventTopic::tns1_pd, (m_eStage == ALARM_END_STAGE_E) ? false : true, m_u8Seq);
#endif
}


void AlarmPD::LinkOnvifAlarm()
{
#ifdef _SUPPORT_NETWORK_ONVIF_
    link_onvif_alarm(m_u8Seq, m_u8Seq, (ONVIF_ALARM_TYPE_E)ONVIF_ALARM_PD, (m_eStage == ALARM_END_STAGE_E) ? false : true);
#endif
}


void AlarmPD::LinkRsCloudMsgPush()
{
    link_rscloud_msgpush(m_u8Seq, m_eMainType, m_u32SubType, IpcSysJsonPara::MOBILEPUSH_PD_E);
}


void AlarmPD::LinkRsCloudScene()
{
    link_rscloud_scene(m_u8Seq, m_eMainType);
}


void AlarmPD::LinkDomePtz()
{
    const IpcSysJsonPara::PDFDCCParam_t *pstPD = NULL;
    GetStructPtrM(pstPD, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD);

    link_dome_ptz((m_eStage == ALARM_END_STAGE_E) ? false : true, pstPD[m_u8Seq].ptzLinkageInfo.PtzLinkageEnable,
                  pstPD[m_u8Seq].ptzLinkageInfo.PtzLinkageName, pstPD[m_u8Seq].ptzLinkageInfo.PtzLinkageNum,
                  LightSiren_Manager::LSM_PD_E);
}


void AlarmPD::LinkEmail()
{
    const IpcSysJsonPara::PDFDCCParam_t *pstPD = NULL;
    GetStructPtrM(pstPD, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD);

    unsigned char u8SnapChnBit = 0;
    SET_BIT(&u8SnapChnBit, m_u8Seq);
    link_email(m_u8Seq, m_eMainType, pstPD[m_u8Seq].EmailLink ? u8SnapChnBit : 0);
}


void AlarmPD::LinkFtp()
{
    const IpcSysJsonPara::PDFDCCParam_t *pstPD = NULL;
    GetStructPtrM(pstPD, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD);

#if (MAX_CHN_NUM > 1)
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstPD[m_u8Seq].FtpUploadSwitch ? pstPD[m_u8Seq].FtpPicLinkChn : 0,
             pstPD[m_u8Seq].FtpVdUploadSwitch ? pstPD[m_u8Seq].FtpVideoLinkChn : 0);
#else
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstPD[m_u8Seq].FtpUploadSwitch ? 1 : 0,
             pstPD[m_u8Seq].FtpVdUploadSwitch ? 1 : 0);
#endif
}


void AlarmPD::LinkDropbox()
{
    unsigned char u8PicLinkChnBit = 0, u8VideoLinkChnBit = 0;
    const IpcSysJsonPara::PDFDCCParam_t *pstPD = NULL;
    GetStructPtrM(pstPD, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD);

    SET_BIT(&u8PicLinkChnBit, m_u8Seq);
    SET_BIT(&u8VideoLinkChnBit, m_u8Seq);

    link_dropbox(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                 pstPD[m_u8Seq].CloudSwitch ? u8PicLinkChnBit : 0,
                 pstPD[m_u8Seq].CloudVdSwitch ? u8VideoLinkChnBit : 0);
}


void AlarmPD::LinkEnforcerLight()
{
    const IpcSysJsonPara::PDFDCCParam_t *pstPD = NULL;
    GetStructPtrM(pstPD, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD);

    link_enforcer_light((m_eStage == ALARM_END_STAGE_E) ? false : true, pstPD[m_u8Seq].DeterrenceLinkSwitch,
                        LightSiren_Manager::LSM_PD_E);
}


void AlarmPD::LinkSiren()
{
    link_siren((m_eStage == ALARM_START_STAGE_E) ? true : false, m_u8Seq, DETERRENCE_PD, LightSiren_Manager::LSM_PD_E);
}


void AlarmPD::LinkAlarmLight()
{
    unsigned char u8LinkIndexBit = 0;

    
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag > 1)
    {
        SET_BIT(&u8LinkIndexBit, m_u8Seq);
    }
    else
    {
        SET_BIT(&u8LinkIndexBit, 0);
    }

    const IpcSysJsonPara::PDFDCCParam_t *pstPD = NULL;
    GetStructPtrM(pstPD, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD);

    link_alarm_light(m_u8Seq, m_u8Seq, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                     pstPD[m_u8Seq].DeterrenceLinkSwitch ? u8LinkIndexBit : 0,
                     LightSiren_Manager::LSM_PD_E);
}


void AlarmPD::LinkAlarmOut()
{
    const IpcSysJsonPara::PDFDCCParam_t *pstPD = NULL;
    GetStructPtrM(pstPD, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD);

    link_alarmout(m_u8Seq, m_eMainType, m_eStage, m_eState,
                  pstPD[m_u8Seq].IoSwitch ? pstPD[m_u8Seq].AlarmOutManager : 0);
}


void AlarmPD::LinkRecord()
{
    
    unsigned int u32RecType = REC_SMART_HD;
    if (CHK_BIT_UNINT(&m_u32SubType, SUB_ALARM_PERSON))
    {
        u32RecType |= REC_PERSON_SUB_ALARM;
    }
    if (CHK_BIT_UNINT(&m_u32SubType, SUB_ALARM_VEHICLE))
    {
        u32RecType |= REC_VEHICLE_SUB_ALARM;
    }
    if (CHK_BIT_UNINT(&m_u32SubType, SUB_ALARM_NONMOTOR))
    {
        u32RecType |= REC_NONMOTOR_SUB_ALARM;
    }

    
    std::map<int, int> mapLinkChnDelay;
    const IpcSysJsonPara::PDFDCCParam_t *pstPD = NULL;
    GetStructPtrM(pstPD, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD);

    if (pstPD[m_u8Seq].RecordSwitch)
    {
#if (MAX_CHN_NUM > 1)
        for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        {
            if (CHK_BIT(&pstPD[m_u8Seq].RecordLink, s32Chn))
            {
                mapLinkChnDelay[s32Chn] = CRecordManage::GetAlarmRecordDelay(pstPD[m_u8Seq].RecordDelayTime);
            }
        }
#else
        mapLinkChnDelay[m_u8Seq] = CRecordManage::GetAlarmRecordDelay(pstPD[m_u8Seq].RecordDelayTime);
#endif
    }

    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_MAX, u32RecType, m_eStage, m_eState, true,
                RECORDSTATUSTYPE_SMART, RECORDSTATUSTYPE_SMART_END, mapLinkChnDelay);
}


void AlarmMtr::LinkLog()
{
    link_log(LOG_ALARM, (m_eStage == ALARM_END_STAGE_E) ? ALARM_MULTITYPE_STOP : ALARM_MULTITYPE_START,
             (m_eStage == ALARM_END_STAGE_E) ? MULTITYPE_BEGIN : MULTITYPE_BEGIN,
             m_u8Seq, LinkRecord::Instance()->GetChnHasAlarmRec(m_u8Seq, m_eMainType));
}


void AlarmMtr::LinkRtspAlarm()
{
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    // link_rtsp_alarm(m_u8Seq, (int)pub_common::cfgMeta::eventTopic::tns1_pd, (m_eStage == ALARM_END_STAGE_E) ? false : true, m_u8Seq);
#endif
}


void AlarmMtr::LinkOnvifAlarm()
{
#ifdef _SUPPORT_NETWORK_ONVIF_
    // link_onvif_alarm(m_u8Seq, m_u8Seq, (ONVIF_ALARM_TYPE_E)ONVIF_ALARM_PD, (m_eStage == ALARM_END_STAGE_E) ? false : true);
#endif
}


void AlarmMtr::LinkRsCloudMsgPush()
{
    link_rscloud_msgpush(m_u8Seq, m_eMainType, m_u32SubType, IpcSysJsonPara::MOBILEPUSH_MTR_E);
}


void AlarmMtr::LinkRsCloudScene()
{
    link_rscloud_scene(m_u8Seq, m_eMainType);
}


void AlarmMtr::LinkDomePtz()
{
    const IpcSysJsonPara::MultiTypeRecParam_t *pstMTR = NULL;
    GetStructPtrM(pstMTR, IpcSysJsonPara::MultiTypeRecParam_t, IpcSysJsonPara::TYPE_ALARM_MULTITYPE);

    link_dome_ptz((m_eStage == ALARM_END_STAGE_E) ? false : true, pstMTR[m_u8Seq].ptzLinkageInfo.PtzLinkageEnable,
                  pstMTR[m_u8Seq].ptzLinkageInfo.PtzLinkageName, pstMTR[m_u8Seq].ptzLinkageInfo.PtzLinkageNum,
                  LightSiren_Manager::LSM_MULTITYPE_E);
}


void AlarmMtr::LinkEmail()
{
    const IpcSysJsonPara::MultiTypeRecParam_t *pstMTR = NULL;
    GetStructPtrM(pstMTR, IpcSysJsonPara::MultiTypeRecParam_t, IpcSysJsonPara::TYPE_ALARM_MULTITYPE);

    unsigned char u8SnapChnBit = 0;
    SET_BIT(&u8SnapChnBit, m_u8Seq);
    link_email(m_u8Seq, m_eMainType, pstMTR[m_u8Seq].EmailLink ? u8SnapChnBit : 0);
}


void AlarmMtr::LinkFtp()
{
    const IpcSysJsonPara::MultiTypeRecParam_t *pstMTR = NULL;
    GetStructPtrM(pstMTR, IpcSysJsonPara::MultiTypeRecParam_t, IpcSysJsonPara::TYPE_ALARM_MULTITYPE);

#if (MAX_CHN_NUM > 1)
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstMTR[m_u8Seq].FtpUploadSwitch ? pstMTR[m_u8Seq].FtpPicLinkChn : 0,
             pstMTR[m_u8Seq].FtpVdUploadSwitch ? pstMTR[m_u8Seq].FtpVideoLinkChn : 0);
#else
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstMTR[m_u8Seq].FtpUploadSwitch ? 1 : 0,
             pstMTR[m_u8Seq].FtpVdUploadSwitch ? 1 : 0);
#endif
}


void AlarmMtr::LinkDropbox()
{
    unsigned char u8PicLinkChnBit = 0, u8VideoLinkChnBit = 0;
    const IpcSysJsonPara::MultiTypeRecParam_t *pstMTR = NULL;
    GetStructPtrM(pstMTR, IpcSysJsonPara::MultiTypeRecParam_t, IpcSysJsonPara::TYPE_ALARM_MULTITYPE);

    SET_BIT(&u8PicLinkChnBit, m_u8Seq);
    SET_BIT(&u8VideoLinkChnBit, m_u8Seq);

    link_dropbox(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                 pstMTR[m_u8Seq].CloudSwitch ? u8PicLinkChnBit : 0,
                 pstMTR[m_u8Seq].CloudVdSwitch ? u8VideoLinkChnBit : 0);
}


void AlarmMtr::LinkEnforcerLight()
{
    const IpcSysJsonPara::MultiTypeRecParam_t *pstMTR = NULL;
    GetStructPtrM(pstMTR, IpcSysJsonPara::MultiTypeRecParam_t, IpcSysJsonPara::TYPE_ALARM_MULTITYPE);

    link_enforcer_light((m_eStage == ALARM_END_STAGE_E) ? false : true, pstMTR[m_u8Seq].DeterrenceLinkSwitch,
                        LightSiren_Manager::LSM_MULTITYPE_E);
}


void AlarmMtr::LinkSiren()
{
    link_siren((m_eStage == ALARM_START_STAGE_E) ? true : false, m_u8Seq, DETERRENCE_MULTITYPE, LightSiren_Manager::LSM_MULTITYPE_E);
}


void AlarmMtr::LinkAlarmLight()
{
    unsigned char u8LinkIndexBit = 0;

    
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag > 1)
    {
        SET_BIT(&u8LinkIndexBit, m_u8Seq);
    }
    else
    {
        SET_BIT(&u8LinkIndexBit, 0);
    }

    const IpcSysJsonPara::MultiTypeRecParam_t *pstMTR = NULL;
    GetStructPtrM(pstMTR, IpcSysJsonPara::MultiTypeRecParam_t, IpcSysJsonPara::TYPE_ALARM_MULTITYPE);

    link_alarm_light(m_u8Seq, m_u8Seq, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                     pstMTR[m_u8Seq].DeterrenceLinkSwitch ? u8LinkIndexBit : 0,
                     LightSiren_Manager::LSM_MULTITYPE_E);
}


void AlarmMtr::LinkAlarmOut()
{
    const IpcSysJsonPara::MultiTypeRecParam_t *pstMTR = NULL;
    GetStructPtrM(pstMTR, IpcSysJsonPara::MultiTypeRecParam_t, IpcSysJsonPara::TYPE_ALARM_MULTITYPE);

    link_alarmout(m_u8Seq, m_eMainType, m_eStage, m_eState,
                  pstMTR[m_u8Seq].IoSwitch ? pstMTR[m_u8Seq].AlarmOutManager : 0);
}


void AlarmMtr::LinkRecord()
{
    
    unsigned long long u64RecType = REC_SMART_MULTITYPE;

    
    std::map<int, int> mapLinkChnDelay;
    const IpcSysJsonPara::MultiTypeRecParam_t *pstMTR = NULL;
    GetStructPtrM(pstMTR, IpcSysJsonPara::MultiTypeRecParam_t, IpcSysJsonPara::TYPE_ALARM_MULTITYPE);

    if (pstMTR[m_u8Seq].RecordSwitch)
    {
#if (MAX_CHN_NUM > 1)
        for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        {
            if (CHK_BIT(&pstMTR[m_u8Seq].RecordLink, s32Chn))
            {
                mapLinkChnDelay[s32Chn] = CRecordManage::GetAlarmRecordDelay(pstMTR[m_u8Seq].RecordDelayTime);
            }
        }
#else
        mapLinkChnDelay[m_u8Seq] = CRecordManage::GetAlarmRecordDelay(pstMTR[m_u8Seq].RecordDelayTime);
#endif
    }

    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_MAX, u64RecType, m_eStage, m_eState, true,
                RECORDSTATUSTYPE_SMART, RECORDSTATUSTYPE_SMART_END, mapLinkChnDelay);
}


void AlarmLCD::LinkLog()
{
    link_log(LOG_ALARM, (m_eStage == ALARM_END_STAGE_E) ? ALARM_LCD_STOP : ALARM_LCD_START,
             (m_eStage == ALARM_END_STAGE_E) ? LCD_END : LCD_BEGIN,
             m_u8Seq, LinkRecord::Instance()->GetChnHasAlarmRec(m_u8Seq, m_eMainType));
}


void AlarmLCD::LinkRtspAlarm()
{
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    link_rtsp_alarm(m_u8Seq, (int)pub_common::cfgMeta::eventTopic::tns1_perimeterLine, (m_eStage == ALARM_END_STAGE_E) ? false : true, m_u8Seq);
#endif
}


void AlarmLCD::LinkOnvifAlarm()
{
#ifdef _SUPPORT_NETWORK_ONVIF_
    link_onvif_alarm(m_u8Seq, m_u8Seq, (ONVIF_ALARM_TYPE_E)ONVIF_ALARM_PERIMETER_LINE, (m_eStage == ALARM_END_STAGE_E) ? false : true);
#endif
}


void AlarmLCD::LinkRsCloudMsgPush()
{
    link_rscloud_msgpush(m_u8Seq, m_eMainType, m_u32SubType, IpcSysJsonPara::MOBILEPUSH_LCD_E);
}


void AlarmLCD::LinkRsCloudScene()
{
    link_rscloud_scene(m_u8Seq, m_eMainType);
}


void AlarmLCD::LinkDomePtz()
{
    const IpcSysJsonPara::PerimeterLineParam_t *pstLcd = NULL;
    GetStructPtrM(pstLcd, IpcSysJsonPara::PerimeterLineParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_LINE);

    link_dome_ptz((m_eStage == ALARM_END_STAGE_E) ? false : true, pstLcd[m_u8Seq].ptzLinkageInfo.PtzLinkageEnable,
                  pstLcd[m_u8Seq].ptzLinkageInfo.PtzLinkageName, pstLcd[m_u8Seq].ptzLinkageInfo.PtzLinkageNum,
                  LightSiren_Manager::LSM_LCD_E);
}


void AlarmLCD::LinkEmail()
{
    const IpcSysJsonPara::PerimeterLineParam_t *pstLcd = NULL;
    GetStructPtrM(pstLcd, IpcSysJsonPara::PerimeterLineParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_LINE);

    unsigned char u8SnapChnBit = 0;
    SET_BIT(&u8SnapChnBit, m_u8Seq);
    link_email(m_u8Seq, m_eMainType, pstLcd[m_u8Seq].EmailLink ? u8SnapChnBit : 0);
}


void AlarmLCD::LinkFtp()
{
    const IpcSysJsonPara::PerimeterLineParam_t *pstLcd = NULL;
    GetStructPtrM(pstLcd, IpcSysJsonPara::PerimeterLineParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_LINE);

#if (MAX_CHN_NUM > 1)
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstLcd[m_u8Seq].FtpUploadSwitch ? pstLcd[m_u8Seq].FtpPicLinkChn : 0,
             pstLcd[m_u8Seq].FtpVdUploadSwitch ? pstLcd[m_u8Seq].FtpVideoLinkChn : 0);
#else
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstLcd[m_u8Seq].FtpUploadSwitch ? 1 : 0,
             pstLcd[m_u8Seq].FtpVdUploadSwitch ? 1 : 0);
#endif
}


void AlarmLCD::LinkDropbox()
{
    unsigned char u8PicLinkChnBit = 0, u8VideoLinkChnBit = 0;
    const IpcSysJsonPara::PerimeterLineParam_t *pstLcd = NULL;
    GetStructPtrM(pstLcd, IpcSysJsonPara::PerimeterLineParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_LINE);

    SET_BIT(&u8PicLinkChnBit, m_u8Seq);
    SET_BIT(&u8VideoLinkChnBit, m_u8Seq);

    link_dropbox(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                 pstLcd[m_u8Seq].CloudSwitch ? u8PicLinkChnBit : 0,
                 pstLcd[m_u8Seq].CloudVdSwitch ? u8VideoLinkChnBit : 0);
}


void AlarmLCD::LinkEnforcerLight()
{
    const IpcSysJsonPara::PerimeterLineParam_t *pstLcd = NULL;
    GetStructPtrM(pstLcd, IpcSysJsonPara::PerimeterLineParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_LINE);

    link_enforcer_light((m_eStage == ALARM_END_STAGE_E) ? false : true, pstLcd[m_u8Seq].DeterrenceLinkSwitch,
                        LightSiren_Manager::LSM_LCD_E);
}


void AlarmLCD::LinkSiren()
{
    link_siren((m_eStage == ALARM_START_STAGE_E) ? true : false, m_u8Seq, DETERRENCE_LCD, LightSiren_Manager::LSM_LCD_E);
}


void AlarmLCD::LinkAlarmLight()
{
    unsigned char u8LinkIndexBit = 0;

    
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag > 1)
    {
        SET_BIT(&u8LinkIndexBit, m_u8Seq);
    }
    else
    {
        SET_BIT(&u8LinkIndexBit, 0);
    }

    const IpcSysJsonPara::PerimeterLineParam_t *pstLcd = NULL;
    GetStructPtrM(pstLcd, IpcSysJsonPara::PerimeterLineParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_LINE);

    link_alarm_light(m_u8Seq, m_u8Seq, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                     pstLcd[m_u8Seq].DeterrenceLinkSwitch ? u8LinkIndexBit : 0,
                     LightSiren_Manager::LSM_LCD_E);
}


void AlarmLCD::LinkAlarmOut()
{
    const IpcSysJsonPara::PerimeterLineParam_t *pstLcd = NULL;
    GetStructPtrM(pstLcd, IpcSysJsonPara::PerimeterLineParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_LINE);

    link_alarmout(m_u8Seq, m_eMainType, m_eStage, m_eState,
                  pstLcd[m_u8Seq].IoSwitch ? pstLcd[m_u8Seq].AlarmOutManager : 0);
}


void AlarmLCD::LinkRecord()
{
    
    unsigned int u32RecType = REC_SMART_PEALINE;
    if (CHK_BIT_UNINT(&m_u32SubType, SUB_ALARM_PERSON))
    {
        u32RecType |= REC_PERSON_SUB_ALARM;
    }
    if (CHK_BIT_UNINT(&m_u32SubType, SUB_ALARM_VEHICLE))
    {
        u32RecType |= REC_VEHICLE_SUB_ALARM;
    }
    if (CHK_BIT_UNINT(&m_u32SubType, SUB_ALARM_NONMOTOR))
    {
        u32RecType |= REC_NONMOTOR_SUB_ALARM;
    }

    
    std::map<int, int> mapLinkChnDelay;
    const IpcSysJsonPara::PerimeterLineParam_t *pstLcd = NULL;
    GetStructPtrM(pstLcd, IpcSysJsonPara::PerimeterLineParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_LINE);

    if (pstLcd[m_u8Seq].RecordSwitch)
    {
#if (MAX_CHN_NUM > 1)
        for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        {
            if (CHK_BIT(&pstLcd[m_u8Seq].RecordLink, s32Chn))
            {
                mapLinkChnDelay[s32Chn] = CRecordManage::GetAlarmRecordDelay(pstLcd[m_u8Seq].RecordDelayTime);
            }
        }
#else
        mapLinkChnDelay[m_u8Seq] = CRecordManage::GetAlarmRecordDelay(pstLcd[m_u8Seq].RecordDelayTime);
#endif
    }

    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_MAX, u32RecType, m_eStage, m_eState, true,
                RECORDSTATUSTYPE_SMART, RECORDSTATUSTYPE_SMART_END, mapLinkChnDelay);
}


void AlarmIntrusion::LinkLog()
{
    link_log(LOG_ALARM, (m_eStage == ALARM_END_STAGE_E) ? ALARM_INTRUSION_STOP : ALARM_INTRUSION_START,
             (m_eStage == ALARM_END_STAGE_E) ? INTRUSION_END : INTRUSION_BEGIN,
             m_u8Seq, LinkRecord::Instance()->GetChnHasAlarmRec(m_u8Seq, m_eMainType));
}


void AlarmIntrusion::LinkRtspAlarm()
{
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    link_rtsp_alarm(m_u8Seq, (int)pub_common::cfgMeta::eventTopic::tns1_intrusion, (m_eStage == ALARM_END_STAGE_E) ? false : true, m_u8Seq);
#endif
}


void AlarmIntrusion::LinkOnvifAlarm()
{
#ifdef _SUPPORT_NETWORK_ONVIF_
    link_onvif_alarm(m_u8Seq, m_u8Seq, (ONVIF_ALARM_TYPE_E)ONVIF_ALARM_INTRUSION, (m_eStage == ALARM_END_STAGE_E) ? false : true);
#endif
}


void AlarmIntrusion::LinkRsCloudMsgPush()
{
    link_rscloud_msgpush(m_u8Seq, m_eMainType, m_u32SubType, IpcSysJsonPara::MOBILEPUSH_INTRUSION_E);
}


void AlarmIntrusion::LinkRsCloudScene()
{
    link_rscloud_scene(m_u8Seq, m_eMainType);
}


void AlarmIntrusion::LinkDomePtz()
{
    const IpcSysJsonPara::IntrusionParam_t *pstIntrusion = NULL;
    GetStructPtrM(pstIntrusion, IpcSysJsonPara::IntrusionParam_t, IpcSysJsonPara::TYPE_ALARM_INTRUSION);

    link_dome_ptz((m_eStage == ALARM_END_STAGE_E) ? false : true, pstIntrusion[m_u8Seq].ptzLinkageInfo.PtzLinkageEnable,
                  pstIntrusion[m_u8Seq].ptzLinkageInfo.PtzLinkageName, pstIntrusion[m_u8Seq].ptzLinkageInfo.PtzLinkageNum,
                  LightSiren_Manager::LSM_INTRUSION_E);
}


void AlarmIntrusion::LinkEmail()
{
    const IpcSysJsonPara::IntrusionParam_t *pstIntrusion = NULL;
    GetStructPtrM(pstIntrusion, IpcSysJsonPara::IntrusionParam_t, IpcSysJsonPara::TYPE_ALARM_INTRUSION);

    unsigned char u8SnapChnBit = 0;
    SET_BIT(&u8SnapChnBit, m_u8Seq);
    link_email(m_u8Seq, m_eMainType, pstIntrusion[m_u8Seq].EmailLink ? u8SnapChnBit : 0);
}


void AlarmIntrusion::LinkFtp()
{
    const IpcSysJsonPara::IntrusionParam_t *pstIntrusion = NULL;
    GetStructPtrM(pstIntrusion, IpcSysJsonPara::IntrusionParam_t, IpcSysJsonPara::TYPE_ALARM_INTRUSION);

#if (MAX_CHN_NUM > 1)
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstIntrusion[m_u8Seq].FtpUploadSwitch ? pstIntrusion[m_u8Seq].FtpPicLinkChn : 0,
             pstIntrusion[m_u8Seq].FtpVdUploadSwitch ? pstIntrusion[m_u8Seq].FtpVideoLinkChn : 0);
#else
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstIntrusion[m_u8Seq].FtpUploadSwitch ? 1 : 0,
             pstIntrusion[m_u8Seq].FtpVdUploadSwitch ? 1 : 0);
#endif
}


void AlarmIntrusion::LinkDropbox()
{
    unsigned char u8PicLinkChnBit = 0, u8VideoLinkChnBit = 0;
    const IpcSysJsonPara::IntrusionParam_t *pstIntrusion = NULL;
    GetStructPtrM(pstIntrusion, IpcSysJsonPara::IntrusionParam_t, IpcSysJsonPara::TYPE_ALARM_INTRUSION);

    SET_BIT(&u8PicLinkChnBit, m_u8Seq);
    SET_BIT(&u8VideoLinkChnBit, m_u8Seq);

    link_dropbox(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                 pstIntrusion[m_u8Seq].CloudSwitch ? u8PicLinkChnBit : 0,
                 pstIntrusion[m_u8Seq].CloudVdSwitch ? u8VideoLinkChnBit : 0);
}


void AlarmIntrusion::LinkEnforcerLight()
{
    const IpcSysJsonPara::IntrusionParam_t *pstIntrusion = NULL;
    GetStructPtrM(pstIntrusion, IpcSysJsonPara::IntrusionParam_t, IpcSysJsonPara::TYPE_ALARM_INTRUSION);

    link_enforcer_light((m_eStage == ALARM_END_STAGE_E) ? false : true, pstIntrusion[m_u8Seq].DeterrenceLinkSwitch,
                        LightSiren_Manager::LSM_INTRUSION_E);
}


void AlarmIntrusion::LinkSiren()
{
    link_siren((m_eStage == ALARM_START_STAGE_E) ? true : false, m_u8Seq, DETERRENCE_INTRUSION, LightSiren_Manager::LSM_INTRUSION_E);
}


void AlarmIntrusion::LinkAlarmLight()
{
    unsigned char u8LinkIndexBit = 0;

    
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag > 1)
    {
        SET_BIT(&u8LinkIndexBit, m_u8Seq);
    }
    else
    {
        SET_BIT(&u8LinkIndexBit, 0);
    }

    const IpcSysJsonPara::IntrusionParam_t *pstIntrusion = NULL;
    GetStructPtrM(pstIntrusion, IpcSysJsonPara::IntrusionParam_t, IpcSysJsonPara::TYPE_ALARM_INTRUSION);

    link_alarm_light(m_u8Seq, m_u8Seq, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                     pstIntrusion[m_u8Seq].DeterrenceLinkSwitch ? u8LinkIndexBit : 0,
                     LightSiren_Manager::LSM_INTRUSION_E);
}


void AlarmIntrusion::LinkAlarmOut()
{
    const IpcSysJsonPara::IntrusionParam_t *pstIntrusion = NULL;
    GetStructPtrM(pstIntrusion, IpcSysJsonPara::IntrusionParam_t, IpcSysJsonPara::TYPE_ALARM_INTRUSION);

    link_alarmout(m_u8Seq, m_eMainType, m_eStage, m_eState,
                  pstIntrusion[m_u8Seq].IoSwitch ? pstIntrusion[m_u8Seq].AlarmOutManager : 0);
}


void AlarmIntrusion::LinkRecord()
{
    
    unsigned int u32RecType = REC_INTRUSION;
    if (CHK_BIT_UNINT(&m_u32SubType, SUB_ALARM_PERSON))
    {
        u32RecType |= REC_PERSON_SUB_ALARM;
    }
    if (CHK_BIT_UNINT(&m_u32SubType, SUB_ALARM_VEHICLE))
    {
        u32RecType |= REC_VEHICLE_SUB_ALARM;
    }
    if (CHK_BIT_UNINT(&m_u32SubType, SUB_ALARM_NONMOTOR))
    {
        u32RecType |= REC_NONMOTOR_SUB_ALARM;
    }

    
    std::map<int, int> mapLinkChnDelay;
    const IpcSysJsonPara::IntrusionParam_t *pstIntrusion = NULL;
    GetStructPtrM(pstIntrusion, IpcSysJsonPara::IntrusionParam_t, IpcSysJsonPara::TYPE_ALARM_INTRUSION);

    if (pstIntrusion[m_u8Seq].RecordSwitch)
    {
#if (MAX_CHN_NUM > 1)
        for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        {
            if (CHK_BIT(&pstIntrusion[m_u8Seq].RecordLink, s32Chn))
            {
                mapLinkChnDelay[s32Chn] = CRecordManage::GetAlarmRecordDelay(pstIntrusion[m_u8Seq].RecordDelayTime);
            }
        }
#else
        mapLinkChnDelay[m_u8Seq] = CRecordManage::GetAlarmRecordDelay(pstIntrusion[m_u8Seq].RecordDelayTime);
#endif
    }

    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_MAX, u32RecType, m_eStage, m_eState, true,
                RECORDSTATUSTYPE_SMART, RECORDSTATUSTYPE_SMART_END, mapLinkChnDelay);
}


void AlarmRegionEntrance::LinkLog()
{
    link_log(LOG_ALARM, (m_eStage == ALARM_END_STAGE_E) ? ALARM_REGIONENTRANCE_STOP : ALARM_REGIONENTRANCE_START,
             (m_eStage == ALARM_END_STAGE_E) ? REGIONENTRANCE_END : REGIONENTRANCE_BEGIN,
             m_u8Seq, LinkRecord::Instance()->GetChnHasAlarmRec(m_u8Seq, m_eMainType));
}


void AlarmRegionEntrance::LinkRtspAlarm()
{
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    link_rtsp_alarm(m_u8Seq, (int)pub_common::cfgMeta::eventTopic::tns1_regionEntrance, (m_eStage == ALARM_END_STAGE_E) ? false : true, m_u8Seq);
#endif
}


void AlarmRegionEntrance::LinkOnvifAlarm()
{
#ifdef _SUPPORT_NETWORK_ONVIF_
    link_onvif_alarm(m_u8Seq, m_u8Seq, (ONVIF_ALARM_TYPE_E)ONVIF_ALARM_REGION_ENTRANCE, (m_eStage == ALARM_END_STAGE_E) ? false : true);
#endif
}


void AlarmRegionEntrance::LinkRsCloudMsgPush()
{
    link_rscloud_msgpush(m_u8Seq, m_eMainType, m_u32SubType, IpcSysJsonPara::MOBILEPUSH_REGION_EN_E);
}


void AlarmRegionEntrance::LinkRsCloudScene()
{
    link_rscloud_scene(m_u8Seq, m_eMainType);
}


void AlarmRegionEntrance::LinkDomePtz()
{
    const IpcSysJsonPara::RegionEnterExitParam_t *pstEntrance = NULL;
    GetStructPtrM(pstEntrance, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE);

    link_dome_ptz((m_eStage == ALARM_END_STAGE_E) ? false : true, pstEntrance[m_u8Seq].ptzLinkageInfo.PtzLinkageEnable,
                  pstEntrance[m_u8Seq].ptzLinkageInfo.PtzLinkageName, pstEntrance[m_u8Seq].ptzLinkageInfo.PtzLinkageNum,
                  LightSiren_Manager::LSM_REGIONENTRANCE_E);
}


void AlarmRegionEntrance::LinkEmail()
{
    const IpcSysJsonPara::RegionEnterExitParam_t *pstEntrance = NULL;
    GetStructPtrM(pstEntrance, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE);

    unsigned char u8SnapChnBit = 0;
    SET_BIT(&u8SnapChnBit, m_u8Seq);
    link_email(m_u8Seq, m_eMainType, pstEntrance[m_u8Seq].EmailLink ? u8SnapChnBit : 0);
}


void AlarmRegionEntrance::LinkFtp()
{
    const IpcSysJsonPara::RegionEnterExitParam_t *pstEntrance = NULL;
    GetStructPtrM(pstEntrance, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE);

#if (MAX_CHN_NUM > 1)
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstEntrance[m_u8Seq].FtpUploadSwitch ? pstEntrance[m_u8Seq].FtpPicLinkChn : 0,
             pstEntrance[m_u8Seq].FtpVdUploadSwitch ? pstEntrance[m_u8Seq].FtpVideoLinkChn : 0);
#else
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstEntrance[m_u8Seq].FtpUploadSwitch ? 1 : 0,
             pstEntrance[m_u8Seq].FtpVdUploadSwitch ? 1 : 0);
#endif
}


void AlarmRegionEntrance::LinkDropbox()
{
    unsigned char u8PicLinkChnBit = 0, u8VideoLinkChnBit = 0;
    const IpcSysJsonPara::RegionEnterExitParam_t *pstEntrance = NULL;
    GetStructPtrM(pstEntrance, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE);

    SET_BIT(&u8PicLinkChnBit, m_u8Seq);
    SET_BIT(&u8VideoLinkChnBit, m_u8Seq);

    link_dropbox(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                 pstEntrance[m_u8Seq].CloudSwitch ? u8PicLinkChnBit : 0,
                 pstEntrance[m_u8Seq].CloudVdSwitch ? u8VideoLinkChnBit : 0);
}


void AlarmRegionEntrance::LinkEnforcerLight()
{
    const IpcSysJsonPara::RegionEnterExitParam_t *pstEntrance = NULL;
    GetStructPtrM(pstEntrance, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE);

    link_enforcer_light((m_eStage == ALARM_END_STAGE_E) ? false : true, pstEntrance[m_u8Seq].DeterrenceLinkSwitch,
                        LightSiren_Manager::LSM_REGIONENTRANCE_E);
}


void AlarmRegionEntrance::LinkSiren()
{
    link_siren((m_eStage == ALARM_START_STAGE_E) ? true : false, m_u8Seq, DETERRENCE_REGIONENTRANCE, LightSiren_Manager::LSM_REGIONENTRANCE_E);
}


void AlarmRegionEntrance::LinkAlarmLight()
{
    unsigned char u8LinkIndexBit = 0;

    
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag > 1)
    {
        SET_BIT(&u8LinkIndexBit, m_u8Seq);
    }
    else
    {
        SET_BIT(&u8LinkIndexBit, 0);
    }

    const IpcSysJsonPara::RegionEnterExitParam_t *pstEntrance = NULL;
    GetStructPtrM(pstEntrance, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE);

    link_alarm_light(m_u8Seq, m_u8Seq, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                     pstEntrance[m_u8Seq].DeterrenceLinkSwitch ? u8LinkIndexBit : 0,
                     LightSiren_Manager::LSM_REGIONENTRANCE_E);
}


void AlarmRegionEntrance::LinkAlarmOut()
{
    const IpcSysJsonPara::RegionEnterExitParam_t *pstEntrance = NULL;
    GetStructPtrM(pstEntrance, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE);

    link_alarmout(m_u8Seq, m_eMainType, m_eStage, m_eState,
                  pstEntrance[m_u8Seq].IoSwitch ? pstEntrance[m_u8Seq].AlarmOutManager : 0);
}


void AlarmRegionEntrance::LinkRecord()
{
    
    unsigned int u32RecType = REC_REGION_ENTRANCE;
    if (CHK_BIT_UNINT(&m_u32SubType, SUB_ALARM_PERSON))
    {
        u32RecType |= REC_PERSON_SUB_ALARM;
    }
    if (CHK_BIT_UNINT(&m_u32SubType, SUB_ALARM_VEHICLE))
    {
        u32RecType |= REC_VEHICLE_SUB_ALARM;
    }
    if (CHK_BIT_UNINT(&m_u32SubType, SUB_ALARM_NONMOTOR))
    {
        u32RecType |= REC_NONMOTOR_SUB_ALARM;
    }

    
    std::map<int, int> mapLinkChnDelay;
    const IpcSysJsonPara::RegionEnterExitParam_t *pstEntrance = NULL;
    GetStructPtrM(pstEntrance, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE);

    if (pstEntrance[m_u8Seq].RecordSwitch)
    {
#if (MAX_CHN_NUM > 1)
        for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        {
            if (CHK_BIT(&pstEntrance[m_u8Seq].RecordLink, s32Chn))
            {
                mapLinkChnDelay[s32Chn] = CRecordManage::GetAlarmRecordDelay(pstEntrance[m_u8Seq].RecordDelayTime);
            }
        }
#else
        mapLinkChnDelay[m_u8Seq] = CRecordManage::GetAlarmRecordDelay(pstEntrance[m_u8Seq].RecordDelayTime);
#endif
    }

    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_MAX, u32RecType, m_eStage, m_eState, true,
                RECORDSTATUSTYPE_SMART, RECORDSTATUSTYPE_SMART_END, mapLinkChnDelay);
}


void AlarmRegionExiting::LinkLog()
{
    link_log(LOG_ALARM, (m_eStage == ALARM_END_STAGE_E) ? ALARM_REGIONEXITING_STOP : ALARM_REGIONEXITING_START,
             (m_eStage == ALARM_END_STAGE_E) ? REGIONEXITING_END : REGIONEXITING_BEGIN,
             m_u8Seq, LinkRecord::Instance()->GetChnHasAlarmRec(m_u8Seq, m_eMainType));
}


void AlarmRegionExiting::LinkRtspAlarm()
{
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    link_rtsp_alarm(m_u8Seq, (int)pub_common::cfgMeta::eventTopic::tns1_regionExiting, (m_eStage == ALARM_END_STAGE_E) ? false : true, m_u8Seq);
#endif
}


void AlarmRegionExiting::LinkOnvifAlarm()
{
#ifdef _SUPPORT_NETWORK_ONVIF_
    link_onvif_alarm(m_u8Seq, m_u8Seq, (ONVIF_ALARM_TYPE_E)ONVIF_ALARM_REGION_EXITING, (m_eStage == ALARM_END_STAGE_E) ? false : true);
#endif
}


void AlarmRegionExiting::LinkRsCloudMsgPush()
{
    link_rscloud_msgpush(m_u8Seq, m_eMainType, m_u32SubType, IpcSysJsonPara::MOBILEPUSH_REGION_EX_E);
}


void AlarmRegionExiting::LinkRsCloudScene()
{
    link_rscloud_scene(m_u8Seq, m_eMainType);
}


void AlarmRegionExiting::LinkDomePtz()
{
    const IpcSysJsonPara::RegionEnterExitParam_t *pstExiting = NULL;
    GetStructPtrM(pstExiting, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONEXITING);

    link_dome_ptz((m_eStage == ALARM_END_STAGE_E) ? false : true, pstExiting[m_u8Seq].ptzLinkageInfo.PtzLinkageEnable,
                  pstExiting[m_u8Seq].ptzLinkageInfo.PtzLinkageName, pstExiting[m_u8Seq].ptzLinkageInfo.PtzLinkageNum,
                  LightSiren_Manager::LSM_REGIONEXITING_E);
}


void AlarmRegionExiting::LinkEmail()
{
    const IpcSysJsonPara::RegionEnterExitParam_t *pstExiting = NULL;
    GetStructPtrM(pstExiting, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONEXITING);

    unsigned char u8SnapChnBit = 0;
    SET_BIT(&u8SnapChnBit, m_u8Seq);
    link_email(m_u8Seq, m_eMainType, pstExiting[m_u8Seq].EmailLink ? u8SnapChnBit : 0);
}


void AlarmRegionExiting::LinkFtp()
{
    const IpcSysJsonPara::RegionEnterExitParam_t *pstExiting = NULL;
    GetStructPtrM(pstExiting, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONEXITING);

#if (MAX_CHN_NUM > 1)
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstExiting[m_u8Seq].FtpUploadSwitch ? pstExiting[m_u8Seq].FtpPicLinkChn : 0,
             pstExiting[m_u8Seq].FtpVdUploadSwitch ? pstExiting[m_u8Seq].FtpVideoLinkChn : 0);
#else
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstExiting[m_u8Seq].FtpUploadSwitch ? 1 : 0,
             pstExiting[m_u8Seq].FtpVdUploadSwitch ? 1 : 0);
#endif
}


void AlarmRegionExiting::LinkDropbox()
{
    unsigned char u8PicLinkChnBit = 0, u8VideoLinkChnBit = 0;
    const IpcSysJsonPara::RegionEnterExitParam_t *pstExiting = NULL;
    GetStructPtrM(pstExiting, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONEXITING);

    SET_BIT(&u8PicLinkChnBit, m_u8Seq);
    SET_BIT(&u8VideoLinkChnBit, m_u8Seq);

    link_dropbox(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                 pstExiting[m_u8Seq].CloudSwitch ? u8PicLinkChnBit : 0,
                 pstExiting[m_u8Seq].CloudVdSwitch ? u8VideoLinkChnBit : 0);
}


void AlarmRegionExiting::LinkEnforcerLight()
{
    const IpcSysJsonPara::RegionEnterExitParam_t *pstExiting = NULL;
    GetStructPtrM(pstExiting, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONEXITING);

    link_enforcer_light((m_eStage == ALARM_END_STAGE_E) ? false : true, pstExiting[m_u8Seq].DeterrenceLinkSwitch,
                        LightSiren_Manager::LSM_REGIONEXITING_E);
}


void AlarmRegionExiting::LinkSiren()
{
    link_siren((m_eStage == ALARM_START_STAGE_E) ? true : false, m_u8Seq, DETERRENCE_REGIONEXITING, LightSiren_Manager::LSM_REGIONEXITING_E);
}


void AlarmRegionExiting::LinkAlarmLight()
{
    unsigned char u8LinkIndexBit = 0;

    
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag > 1)
    {
        SET_BIT(&u8LinkIndexBit, m_u8Seq);
    }
    else
    {
        SET_BIT(&u8LinkIndexBit, 0);
    }

    const IpcSysJsonPara::RegionEnterExitParam_t *pstExiting = NULL;
    GetStructPtrM(pstExiting, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONEXITING);

    link_alarm_light(m_u8Seq, m_u8Seq, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                     pstExiting[m_u8Seq].DeterrenceLinkSwitch ? u8LinkIndexBit : 0,
                     LightSiren_Manager::LSM_REGIONEXITING_E);
}


void AlarmRegionExiting::LinkAlarmOut()
{
    const IpcSysJsonPara::RegionEnterExitParam_t *pstExiting = NULL;
    GetStructPtrM(pstExiting, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONEXITING);

    link_alarmout(m_u8Seq, m_eMainType, m_eStage, m_eState,
                  pstExiting[m_u8Seq].IoSwitch ? pstExiting[m_u8Seq].AlarmOutManager : 0);
}


void AlarmRegionExiting::LinkRecord()
{
    
    unsigned int u32RecType = REC_REGION_EXITING;
    if (CHK_BIT_UNINT(&m_u32SubType, SUB_ALARM_PERSON))
    {
        u32RecType |= REC_PERSON_SUB_ALARM;
    }
    if (CHK_BIT_UNINT(&m_u32SubType, SUB_ALARM_VEHICLE))
    {
        u32RecType |= REC_VEHICLE_SUB_ALARM;
    }
    if (CHK_BIT_UNINT(&m_u32SubType, SUB_ALARM_NONMOTOR))
    {
        u32RecType |= REC_NONMOTOR_SUB_ALARM;
    }

    
    std::map<int, int> mapLinkChnDelay;
    const IpcSysJsonPara::RegionEnterExitParam_t *pstExiting = NULL;
    GetStructPtrM(pstExiting, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONEXITING);

    if (pstExiting[m_u8Seq].RecordSwitch)
    {
#if (MAX_CHN_NUM > 1)
        for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        {
            if (CHK_BIT(&pstExiting[m_u8Seq].RecordLink, s32Chn))
            {
                mapLinkChnDelay[s32Chn] = CRecordManage::GetAlarmRecordDelay(pstExiting[m_u8Seq].RecordDelayTime);
            }
        }
#else
        mapLinkChnDelay[m_u8Seq] = CRecordManage::GetAlarmRecordDelay(pstExiting[m_u8Seq].RecordDelayTime);
#endif
    }

    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_MAX, u32RecType, m_eStage, m_eState, true,
                RECORDSTATUSTYPE_SMART, RECORDSTATUSTYPE_SMART_END, mapLinkChnDelay);
}


void AlarmSOD::LinkLog()
{
    link_log(LOG_ALARM, (m_eStage == ALARM_END_STAGE_E) ? ALARM_SOD_STOP : ALARM_SOD_START,
             (m_eStage == ALARM_END_STAGE_E) ? SOD_END : SOD_BEGIN,
             m_u8Seq, LinkRecord::Instance()->GetChnHasAlarmRec(m_u8Seq, m_eMainType));
}


void AlarmSOD::LinkRtspAlarm()
{
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    link_rtsp_alarm(m_u8Seq, (int)pub_common::cfgMeta::eventTopic::tns1_osc, (m_eStage == ALARM_END_STAGE_E) ? false : true, m_u8Seq);
#endif
}


void AlarmSOD::LinkOnvifAlarm()
{
#ifdef _SUPPORT_NETWORK_ONVIF_
    link_onvif_alarm(m_u8Seq, m_u8Seq, (ONVIF_ALARM_TYPE_E)ONVIF_ALARM_OSC, (m_eStage == ALARM_END_STAGE_E) ? false : true);
#endif
}


void AlarmSOD::LinkRsCloudMsgPush()
{
    link_rscloud_msgpush(m_u8Seq, m_eMainType, m_u32SubType, IpcSysJsonPara::MOBILEPUSH_SOD_E);
}


void AlarmSOD::LinkRsCloudScene()
{
    link_rscloud_scene(m_u8Seq, m_eMainType);
}


void AlarmSOD::LinkDomePtz()
{
    const IpcSysJsonPara::OscParam_t *pstSod = NULL;
    GetStructPtrM(pstSod, IpcSysJsonPara::OscParam_t, IpcSysJsonPara::TYPE_ALARM_OSC);

    link_dome_ptz((m_eStage == ALARM_END_STAGE_E) ? false : true, pstSod[m_u8Seq].ptzLinkageInfo.PtzLinkageEnable,
                  pstSod[m_u8Seq].ptzLinkageInfo.PtzLinkageName, pstSod[m_u8Seq].ptzLinkageInfo.PtzLinkageNum,
                  LightSiren_Manager::LSM_SOD_E);
}


void AlarmSOD::LinkEmail()
{
    const IpcSysJsonPara::OscParam_t *pstSod = NULL;
    GetStructPtrM(pstSod, IpcSysJsonPara::OscParam_t, IpcSysJsonPara::TYPE_ALARM_OSC);

    unsigned char u8SnapChnBit = 0;
    SET_BIT(&u8SnapChnBit, m_u8Seq);
    link_email(m_u8Seq, m_eMainType, pstSod[m_u8Seq].EmailLink ? u8SnapChnBit : 0);
}


void AlarmSOD::LinkFtp()
{
    const IpcSysJsonPara::OscParam_t *pstSod = NULL;
    GetStructPtrM(pstSod, IpcSysJsonPara::OscParam_t, IpcSysJsonPara::TYPE_ALARM_OSC);

#if (MAX_CHN_NUM > 1)
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstSod[m_u8Seq].FtpUploadSwitch ? pstSod[m_u8Seq].FtpPicLinkChn : 0,
             pstSod[m_u8Seq].FtpVdUploadSwitch ? pstSod[m_u8Seq].FtpVideoLinkChn : 0);
#else
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstSod[m_u8Seq].FtpUploadSwitch ? 1 : 0,
             pstSod[m_u8Seq].FtpVdUploadSwitch ? 1 : 0);
#endif
}


void AlarmSOD::LinkDropbox()
{
    unsigned char u8PicLinkChnBit = 0, u8VideoLinkChnBit = 0;
    const IpcSysJsonPara::OscParam_t *pstSod = NULL;
    GetStructPtrM(pstSod, IpcSysJsonPara::OscParam_t, IpcSysJsonPara::TYPE_ALARM_OSC);

    SET_BIT(&u8PicLinkChnBit, m_u8Seq);
    SET_BIT(&u8VideoLinkChnBit, m_u8Seq);

    link_dropbox(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                 pstSod[m_u8Seq].CloudSwitch ? u8PicLinkChnBit : 0,
                 pstSod[m_u8Seq].CloudVdSwitch ? u8VideoLinkChnBit : 0);
}


void AlarmSOD::LinkEnforcerLight()
{
    const IpcSysJsonPara::OscParam_t *pstSod = NULL;
    GetStructPtrM(pstSod, IpcSysJsonPara::OscParam_t, IpcSysJsonPara::TYPE_ALARM_OSC);

    link_enforcer_light((m_eStage == ALARM_END_STAGE_E) ? false : true, pstSod[m_u8Seq].DeterrenceLinkSwitch,
                        LightSiren_Manager::LSM_SOD_E);
}


void AlarmSOD::LinkSiren()
{
    link_siren((m_eStage == ALARM_START_STAGE_E) ? true : false, m_u8Seq, DETERRENCE_SOD, LightSiren_Manager::LSM_SOD_E);
}


void AlarmSOD::LinkAlarmLight()
{
    unsigned char u8LinkIndexBit = 0;

    
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag > 1)
    {
        SET_BIT(&u8LinkIndexBit, m_u8Seq);
    }
    else
    {
        SET_BIT(&u8LinkIndexBit, 0);
    }

    const IpcSysJsonPara::OscParam_t *pstSod = NULL;
    GetStructPtrM(pstSod, IpcSysJsonPara::OscParam_t, IpcSysJsonPara::TYPE_ALARM_OSC);

    link_alarm_light(m_u8Seq, m_u8Seq, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                     pstSod[m_u8Seq].DeterrenceLinkSwitch ? u8LinkIndexBit : 0,
                     LightSiren_Manager::LSM_SOD_E);
}


void AlarmSOD::LinkAlarmOut()
{
    const IpcSysJsonPara::OscParam_t *pstSod = NULL;
    GetStructPtrM(pstSod, IpcSysJsonPara::OscParam_t, IpcSysJsonPara::TYPE_ALARM_OSC);

    link_alarmout(m_u8Seq, m_eMainType, m_eStage, m_eState,
                  pstSod[m_u8Seq].IoSwitch ? pstSod[m_u8Seq].AlarmOutManager : 0);
}


void AlarmSOD::LinkRecord()
{
    
    unsigned int u32RecType = REC_SMART_OSC;

    
    std::map<int, int> mapLinkChnDelay;
    const IpcSysJsonPara::OscParam_t *pstSod = NULL;
    GetStructPtrM(pstSod, IpcSysJsonPara::OscParam_t, IpcSysJsonPara::TYPE_ALARM_OSC);

    if (pstSod[m_u8Seq].RecordSwitch)
    {
#if (MAX_CHN_NUM > 1)
        for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        {
            if (CHK_BIT(&pstSod[m_u8Seq].RecordLink, s32Chn))
            {
                mapLinkChnDelay[s32Chn] = CRecordManage::GetAlarmRecordDelay(pstSod[m_u8Seq].RecordDelayTime);
            }
        }
#else
        mapLinkChnDelay[m_u8Seq] = CRecordManage::GetAlarmRecordDelay(pstSod[m_u8Seq].RecordDelayTime);
#endif
    }

    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_MAX, u32RecType, m_eStage, m_eState, true,
                RECORDSTATUSTYPE_SMART, RECORDSTATUSTYPE_SMART_END, mapLinkChnDelay);
}


void AlarmCC::LinkLog()
{
    link_log(LOG_ALARM, (m_eStage == ALARM_END_STAGE_E) ? ALARM_CC_STOP : ALARM_CC_START,
             (m_eStage == ALARM_END_STAGE_E) ? CC_END : CC_BEGIN,
             m_u8Seq, LinkRecord::Instance()->GetChnHasAlarmRec(m_u8Seq, m_eMainType));
}


void AlarmCC::LinkRtspAlarm()
{
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    link_rtsp_alarm(m_u8Seq, (int)pub_common::cfgMeta::eventTopic::tns1_cc, (m_eStage == ALARM_END_STAGE_E) ? false : true, m_u8Seq);
#endif
}


void AlarmCC::LinkOnvifAlarm()
{
#ifdef _SUPPORT_NETWORK_ONVIF_
    link_onvif_alarm(m_u8Seq, m_u8Seq, (ONVIF_ALARM_TYPE_E)ONVIF_ALARM_CC, (m_eStage == ALARM_END_STAGE_E) ? false : true);
#endif
}


void AlarmCC::LinkRsCloudMsgPush()
{
    link_rscloud_msgpush(m_u8Seq, m_eMainType, m_u32SubType, IpcSysJsonPara::MOBILEPUSH_CC_E);
}


void AlarmCC::LinkRsCloudScene()
{
    link_rscloud_scene(m_u8Seq, m_eMainType);
}


void AlarmCC::LinkDomePtz()
{
    const IpcSysJsonPara::PDFDCCParam_t *pstCC = NULL;
    GetStructPtrM(pstCC, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_CC);

    link_dome_ptz((m_eStage == ALARM_END_STAGE_E) ? false : true, pstCC[m_u8Seq].ptzLinkageInfo.PtzLinkageEnable,
                  pstCC[m_u8Seq].ptzLinkageInfo.PtzLinkageName, pstCC[m_u8Seq].ptzLinkageInfo.PtzLinkageNum,
                  LightSiren_Manager::LSM_CC_E);
}


void AlarmCC::LinkEmail()
{
    const IpcSysJsonPara::PDFDCCParam_t *pstCC = NULL;
    GetStructPtrM(pstCC, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_CC);

    unsigned char u8SnapChnBit = 0;
    SET_BIT(&u8SnapChnBit, m_u8Seq);
    link_email(m_u8Seq, m_eMainType, pstCC[m_u8Seq].EmailLink ? u8SnapChnBit : 0);
}


void AlarmCC::LinkFtp()
{
    const IpcSysJsonPara::PDFDCCParam_t *pstCC = NULL;
    GetStructPtrM(pstCC, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_CC);

#if (MAX_CHN_NUM > 1)
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstCC[m_u8Seq].FtpUploadSwitch ? pstCC[m_u8Seq].FtpPicLinkChn : 0,
             pstCC[m_u8Seq].FtpVdUploadSwitch ? pstCC[m_u8Seq].FtpVideoLinkChn : 0);
#else
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstCC[m_u8Seq].FtpUploadSwitch ? 1 : 0,
             pstCC[m_u8Seq].FtpVdUploadSwitch ? 1 : 0);
#endif
}


void AlarmCC::LinkDropbox()
{
    unsigned char u8PicLinkChnBit = 0, u8VideoLinkChnBit = 0;
    const IpcSysJsonPara::PDFDCCParam_t *pstCC = NULL;
    GetStructPtrM(pstCC, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_CC);

    SET_BIT(&u8PicLinkChnBit, m_u8Seq);
    SET_BIT(&u8VideoLinkChnBit, m_u8Seq);

    link_dropbox(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                 pstCC[m_u8Seq].CloudSwitch ? u8PicLinkChnBit : 0,
                 pstCC[m_u8Seq].CloudVdSwitch ? u8VideoLinkChnBit : 0);
}


void AlarmCC::LinkEnforcerLight()
{
    const IpcSysJsonPara::PDFDCCParam_t *pstCC = NULL;
    GetStructPtrM(pstCC, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_CC);

    link_enforcer_light((m_eStage == ALARM_END_STAGE_E) ? false : true, pstCC[m_u8Seq].DeterrenceLinkSwitch,
                        LightSiren_Manager::LSM_CC_E);
}


void AlarmCC::LinkSiren()
{
    link_siren((m_eStage == ALARM_START_STAGE_E) ? true : false, m_u8Seq, DETERRENCE_CC, LightSiren_Manager::LSM_CC_E);
}


void AlarmCC::LinkAlarmLight()
{
    unsigned char u8LinkIndexBit = 0;

    
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag > 1)
    {
        SET_BIT(&u8LinkIndexBit, m_u8Seq);
    }
    else
    {
        SET_BIT(&u8LinkIndexBit, 0);
    }

    const IpcSysJsonPara::PDFDCCParam_t *pstCC = NULL;
    GetStructPtrM(pstCC, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_CC);

    link_alarm_light(m_u8Seq, m_u8Seq, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                     pstCC[m_u8Seq].DeterrenceLinkSwitch ? u8LinkIndexBit : 0,
                     LightSiren_Manager::LSM_CC_E);
}


void AlarmCC::LinkAlarmOut()
{
    const IpcSysJsonPara::PDFDCCParam_t *pstCC = NULL;
    GetStructPtrM(pstCC, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_CC);

    link_alarmout(m_u8Seq, m_eMainType, m_eStage, m_eState,
                  pstCC[m_u8Seq].IoSwitch ? pstCC[m_u8Seq].AlarmOutManager : 0);
}


void AlarmCC::LinkRecord()
{
    
    unsigned int u32RecType = REC_SMART_CC;

    
    std::map<int, int> mapLinkChnDelay;
    const IpcSysJsonPara::PDFDCCParam_t *pstCC = NULL;
    GetStructPtrM(pstCC, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_CC);

    if (pstCC[m_u8Seq].RecordSwitch)
    {
#if (MAX_CHN_NUM > 1)
        for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        {
            if (CHK_BIT(&pstCC[m_u8Seq].RecordLink, s32Chn))
            {
                mapLinkChnDelay[s32Chn] = CRecordManage::GetAlarmRecordDelay(pstCC[m_u8Seq].RecordDelayTime);
            }
        }
#else
        mapLinkChnDelay[m_u8Seq] = CRecordManage::GetAlarmRecordDelay(pstCC[m_u8Seq].RecordDelayTime);
#endif
    }

    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_MAX, u32RecType, m_eStage, m_eState, true,
                RECORDSTATUSTYPE_SMART, RECORDSTATUSTYPE_SMART_END, mapLinkChnDelay);
}


void AlarmCD::LinkLog()
{
    link_log(LOG_ALARM, (m_eStage == ALARM_END_STAGE_E) ? ALARM_CD_STOP : ALARM_CD_START,
             (m_eStage == ALARM_END_STAGE_E) ? CD_END : CD_BEGIN,
             m_u8Seq, LinkRecord::Instance()->GetChnHasAlarmRec(m_u8Seq, m_eMainType));
}


void AlarmCD::LinkRtspAlarm()
{
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    link_rtsp_alarm(m_u8Seq, (int)pub_common::cfgMeta::eventTopic::tns1_cd, (m_eStage == ALARM_END_STAGE_E) ? false : true, m_u8Seq);
#endif
}


void AlarmCD::LinkOnvifAlarm()
{
#ifdef _SUPPORT_NETWORK_ONVIF_
    link_onvif_alarm(m_u8Seq, m_u8Seq, (ONVIF_ALARM_TYPE_E)ONVIF_ALARM_CD, (m_eStage == ALARM_END_STAGE_E) ? false : true);
#endif
}


void AlarmCD::LinkRsCloudMsgPush()
{
    link_rscloud_msgpush(m_u8Seq, m_eMainType, m_u32SubType, IpcSysJsonPara::MOBILEPUSH_CD_E);
}


void AlarmCD::LinkRsCloudScene()
{
    link_rscloud_scene(m_u8Seq, m_eMainType);
}


void AlarmCD::LinkDomePtz()
{
    const IpcSysJsonPara::CDQDParam_t *pstCD = NULL;
    GetStructPtrM(pstCD, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDAREA);

    link_dome_ptz((m_eStage == ALARM_END_STAGE_E) ? false : true, pstCD[m_u8Seq].ptzLinkageInfo.PtzLinkageEnable,
                  pstCD[m_u8Seq].ptzLinkageInfo.PtzLinkageName, pstCD[m_u8Seq].ptzLinkageInfo.PtzLinkageNum,
                  LightSiren_Manager::LSM_CD_E);
}


void AlarmCD::LinkEmail()
{
    const IpcSysJsonPara::CDQDParam_t *pstCD = NULL;
    GetStructPtrM(pstCD, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDAREA);

    unsigned char u8SnapChnBit = 0;
    SET_BIT(&u8SnapChnBit, m_u8Seq);
    link_email(m_u8Seq, m_eMainType, pstCD[m_u8Seq].EmailLink ? u8SnapChnBit : 0);
}


void AlarmCD::LinkFtp()
{
    const IpcSysJsonPara::CDQDParam_t *pstCD = NULL;
    GetStructPtrM(pstCD, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDAREA);

#if (MAX_CHN_NUM > 1)
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstCD[m_u8Seq].FtpUploadSwitch ? pstCD[m_u8Seq].FtpPicLinkChn : 0,
             pstCD[m_u8Seq].FtpVdUploadSwitch ? pstCD[m_u8Seq].FtpVideoLinkChn : 0);
#else
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstCD[m_u8Seq].FtpUploadSwitch ? 1 : 0,
             pstCD[m_u8Seq].FtpVdUploadSwitch ? 1 : 0);
#endif
}


void AlarmCD::LinkDropbox()
{
    unsigned char u8PicLinkChnBit = 0, u8VideoLinkChnBit = 0;
    const IpcSysJsonPara::CDQDParam_t *pstCD = NULL;
    GetStructPtrM(pstCD, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDAREA);

    SET_BIT(&u8PicLinkChnBit, m_u8Seq);
    SET_BIT(&u8VideoLinkChnBit, m_u8Seq);

    link_dropbox(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                 pstCD[m_u8Seq].CloudSwitch ? u8PicLinkChnBit : 0,
                 pstCD[m_u8Seq].CloudVdSwitch ? u8VideoLinkChnBit : 0);
}


void AlarmCD::LinkEnforcerLight()
{
    const IpcSysJsonPara::CDQDParam_t *pstCD = NULL;
    GetStructPtrM(pstCD, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDAREA);

    link_enforcer_light((m_eStage == ALARM_END_STAGE_E) ? false : true, pstCD[m_u8Seq].DeterrenceLinkSwitch,
                        LightSiren_Manager::LSM_CD_E);
}


void AlarmCD::LinkSiren()
{
    link_siren((m_eStage == ALARM_START_STAGE_E) ? true : false, m_u8Seq, DETERRENCE_CD, LightSiren_Manager::LSM_CD_E);
}


void AlarmCD::LinkAlarmLight()
{
    unsigned char u8LinkIndexBit = 0;

    
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag > 1)
    {
        SET_BIT(&u8LinkIndexBit, m_u8Seq);
    }
    else
    {
        SET_BIT(&u8LinkIndexBit, 0);
    }

    const IpcSysJsonPara::CDQDParam_t *pstCD = NULL;
    GetStructPtrM(pstCD, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDAREA);

    link_alarm_light(m_u8Seq, m_u8Seq, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                     pstCD[m_u8Seq].DeterrenceLinkSwitch ? u8LinkIndexBit : 0,
                     LightSiren_Manager::LSM_CD_E);
}


void AlarmCD::LinkAlarmOut()
{
    const IpcSysJsonPara::CDQDParam_t *pstCD = NULL;
    GetStructPtrM(pstCD, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDAREA);

    link_alarmout(m_u8Seq, m_eMainType, m_eStage, m_eState,
                  pstCD[m_u8Seq].IoSwitch ? pstCD[m_u8Seq].AlarmOutManager : 0);
}


void AlarmCD::LinkRecord()
{
    
    unsigned int u32RecType = REC_SMART_CD;

    
    std::map<int, int> mapLinkChnDelay;
    const IpcSysJsonPara::CDQDParam_t *pstCD = NULL;
    GetStructPtrM(pstCD, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDAREA);

    if (pstCD[m_u8Seq].RecordSwitch)
    {
#if (MAX_CHN_NUM > 1)
        for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        {
            if (CHK_BIT(&pstCD[m_u8Seq].RecordLink, s32Chn))
            {
                mapLinkChnDelay[s32Chn] = CRecordManage::GetAlarmRecordDelay(pstCD[m_u8Seq].RecordDelayTime);
            }
        }
#else
        mapLinkChnDelay[m_u8Seq] = CRecordManage::GetAlarmRecordDelay(pstCD[m_u8Seq].RecordDelayTime);
#endif
    }

    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_MAX, u32RecType, m_eStage, m_eState, true,
                RECORDSTATUSTYPE_SMART, RECORDSTATUSTYPE_SMART_END, mapLinkChnDelay);
}


void AlarmQD::LinkLog()
{
    link_log(LOG_ALARM, (m_eStage == ALARM_END_STAGE_E) ? ALARM_QD_STOP : ALARM_QD_START,
             (m_eStage == ALARM_END_STAGE_E) ? QD_END : QD_BEGIN,
             m_u8Seq, LinkRecord::Instance()->GetChnHasAlarmRec(m_u8Seq, m_eMainType));
}


void AlarmQD::LinkRtspAlarm()
{
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    link_rtsp_alarm(m_u8Seq, (int)pub_common::cfgMeta::eventTopic::tns1_qd, (m_eStage == ALARM_END_STAGE_E) ? false : true, m_u8Seq);
#endif
}


void AlarmQD::LinkOnvifAlarm()
{
#ifdef _SUPPORT_NETWORK_ONVIF_
    link_onvif_alarm(m_u8Seq, m_u8Seq, (ONVIF_ALARM_TYPE_E)ONVIF_ALARM_QD, (m_eStage == ALARM_END_STAGE_E) ? false : true);
#endif
}


void AlarmQD::LinkRsCloudMsgPush()
{
    link_rscloud_msgpush(m_u8Seq, m_eMainType, m_u32SubType, IpcSysJsonPara::MOBILEPUSH_QD_E);
}


void AlarmQD::LinkRsCloudScene()
{
    link_rscloud_scene(m_u8Seq, m_eMainType);
}


void AlarmQD::LinkDomePtz()
{
    const IpcSysJsonPara::CDQDParam_t *pstQD = NULL;
    GetStructPtrM(pstQD, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDQUE);

    link_dome_ptz((m_eStage == ALARM_END_STAGE_E) ? false : true, pstQD[m_u8Seq].ptzLinkageInfo.PtzLinkageEnable,
                  pstQD[m_u8Seq].ptzLinkageInfo.PtzLinkageName, pstQD[m_u8Seq].ptzLinkageInfo.PtzLinkageNum,
                  LightSiren_Manager::LSM_QD_E);
}


void AlarmQD::LinkEmail()
{
    const IpcSysJsonPara::CDQDParam_t *pstQD = NULL;
    GetStructPtrM(pstQD, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDQUE);

    unsigned char u8SnapChnBit = 0;
    SET_BIT(&u8SnapChnBit, m_u8Seq);
    link_email(m_u8Seq, m_eMainType, pstQD[m_u8Seq].EmailLink ? u8SnapChnBit : 0);
}


void AlarmQD::LinkFtp()
{
    const IpcSysJsonPara::CDQDParam_t *pstQD = NULL;
    GetStructPtrM(pstQD, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDQUE);

#if (MAX_CHN_NUM > 1)
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstQD[m_u8Seq].FtpUploadSwitch ? pstQD[m_u8Seq].FtpPicLinkChn : 0,
             pstQD[m_u8Seq].FtpVdUploadSwitch ? pstQD[m_u8Seq].FtpVideoLinkChn : 0);
#else
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstQD[m_u8Seq].FtpUploadSwitch ? 1 : 0,
             pstQD[m_u8Seq].FtpVdUploadSwitch ? 1 : 0);
#endif
}


void AlarmQD::LinkDropbox()
{
    unsigned char u8PicLinkChnBit = 0, u8VideoLinkChnBit = 0;
    const IpcSysJsonPara::CDQDParam_t *pstQD = NULL;
    GetStructPtrM(pstQD, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDQUE);

    SET_BIT(&u8PicLinkChnBit, m_u8Seq);
    SET_BIT(&u8VideoLinkChnBit, m_u8Seq);

    link_dropbox(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                 pstQD[m_u8Seq].CloudSwitch ? u8PicLinkChnBit : 0,
                 pstQD[m_u8Seq].CloudVdSwitch ? u8VideoLinkChnBit : 0);
}


void AlarmQD::LinkEnforcerLight()
{
    const IpcSysJsonPara::CDQDParam_t *pstQD = NULL;
    GetStructPtrM(pstQD, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDQUE);

    link_enforcer_light((m_eStage == ALARM_END_STAGE_E) ? false : true, pstQD[m_u8Seq].DeterrenceLinkSwitch,
                        LightSiren_Manager::LSM_QD_E);
}


void AlarmQD::LinkSiren()
{
    link_siren((m_eStage == ALARM_START_STAGE_E) ? true : false, m_u8Seq, DETERRENCE_QD, LightSiren_Manager::LSM_QD_E);
}


void AlarmQD::LinkAlarmLight()
{
    unsigned char u8LinkIndexBit = 0;

    
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag > 1)
    {
        SET_BIT(&u8LinkIndexBit, m_u8Seq);
    }
    else
    {
        SET_BIT(&u8LinkIndexBit, 0);
    }

    const IpcSysJsonPara::CDQDParam_t *pstQD = NULL;
    GetStructPtrM(pstQD, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDQUE);

    link_alarm_light(m_u8Seq, m_u8Seq, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                     pstQD[m_u8Seq].DeterrenceLinkSwitch ? u8LinkIndexBit : 0,
                     LightSiren_Manager::LSM_QD_E);
}


void AlarmQD::LinkAlarmOut()
{
    const IpcSysJsonPara::CDQDParam_t *pstQD = NULL;
    GetStructPtrM(pstQD, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDQUE);

    link_alarmout(m_u8Seq, m_eMainType, m_eStage, m_eState,
                  pstQD[m_u8Seq].IoSwitch ? pstQD[m_u8Seq].AlarmOutManager : 0);
}


void AlarmQD::LinkRecord()
{
    
    unsigned int u32RecType = REC_SMART_QD;

    
    std::map<int, int> mapLinkChnDelay;
    const IpcSysJsonPara::CDQDParam_t *pstQD = NULL;
    GetStructPtrM(pstQD, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDQUE);

    if (pstQD[m_u8Seq].RecordSwitch)
    {
#if (MAX_CHN_NUM > 1)
        for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        {
            if (CHK_BIT(&pstQD[m_u8Seq].RecordLink, s32Chn))
            {
                mapLinkChnDelay[s32Chn] = CRecordManage::GetAlarmRecordDelay(pstQD[m_u8Seq].RecordDelayTime);
            }
        }
#else
        mapLinkChnDelay[m_u8Seq] = CRecordManage::GetAlarmRecordDelay(pstQD[m_u8Seq].RecordDelayTime);
#endif
    }

    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_MAX, u32RecType, m_eStage, m_eState, true,
                RECORDSTATUSTYPE_SMART, RECORDSTATUSTYPE_SMART_END, mapLinkChnDelay);
}


void AlarmLPD::LinkLog()
{
    link_log(LOG_ALARM, (m_eStage == ALARM_END_STAGE_E) ? ALARM_LPD_STOP : ALARM_LPD_START,
             (m_eStage == ALARM_END_STAGE_E) ? LPD_END : LPD_BEGIN,
             m_u8Seq, LinkRecord::Instance()->GetChnHasAlarmRec(m_u8Seq, m_eMainType));
}


void AlarmLPD::LinkRtspAlarm()
{
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    link_rtsp_alarm(m_u8Seq, (int)pub_common::cfgMeta::eventTopic::tns1_lpd, (m_eStage == ALARM_END_STAGE_E) ? false : true, m_u8Seq);
#endif
}


void AlarmLPD::LinkOnvifAlarm()
{
#ifdef _SUPPORT_NETWORK_ONVIF_
    link_onvif_alarm(m_u8Seq, m_u8Seq, (ONVIF_ALARM_TYPE_E)ONVIF_ALARM_LPD, (m_eStage == ALARM_END_STAGE_E) ? false : true);
#endif
}


void AlarmLPD::LinkRsCloudMsgPush()
{
    link_rscloud_msgpush(m_u8Seq, m_eMainType, m_u32SubType, IpcSysJsonPara::MOBILEPUSH_LPD_E);
}


void AlarmLPD::LinkRsCloudScene()
{
    link_rscloud_scene(m_u8Seq, m_eMainType);
}


void AlarmLPD::LinkDomePtz()
{
    const IpcSysJsonPara::LPDParam_t *pstLPD = NULL;
    GetStructPtrM(pstLPD, IpcSysJsonPara::LPDParam_t, IpcSysJsonPara::TYPE_ALARM_LPD);

    link_dome_ptz((m_eStage == ALARM_END_STAGE_E) ? false : true, pstLPD[m_u8Seq].ptzLinkageInfo.PtzLinkageEnable,
                  pstLPD[m_u8Seq].ptzLinkageInfo.PtzLinkageName, pstLPD[m_u8Seq].ptzLinkageInfo.PtzLinkageNum,
                  LightSiren_Manager::LSM_LPD_E);
}


void AlarmLPD::LinkEmail()
{
    const IpcSysJsonPara::LPDParam_t *pstLPD = NULL;
    GetStructPtrM(pstLPD, IpcSysJsonPara::LPDParam_t, IpcSysJsonPara::TYPE_ALARM_LPD);

    unsigned char u8SnapChnBit = 0;
    SET_BIT(&u8SnapChnBit, m_u8Seq);
    link_email(m_u8Seq, m_eMainType, pstLPD[m_u8Seq].EmailSwitch ? u8SnapChnBit : 0);
}


void AlarmLPD::LinkFtp()
{
    const IpcSysJsonPara::LPDParam_t *pstLPD = NULL;
    GetStructPtrM(pstLPD, IpcSysJsonPara::LPDParam_t, IpcSysJsonPara::TYPE_ALARM_LPD);

#if (MAX_CHN_NUM > 1)
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstLPD[m_u8Seq].FtpPicSwitch ? pstLPD[m_u8Seq].FtpPicLinkChn : 0,
             pstLPD[m_u8Seq].FtpVdSwitch ? pstLPD[m_u8Seq].FtpVideoLinkChn : 0);
#else
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstLPD[m_u8Seq].FtpPicSwitch ? 1 : 0,
             pstLPD[m_u8Seq].FtpVdSwitch ? 1 : 0);
#endif
}


void AlarmLPD::LinkDropbox()
{
    unsigned char u8PicLinkChnBit = 0, u8VideoLinkChnBit = 0;
    const IpcSysJsonPara::LPDParam_t *pstLPD = NULL;
    GetStructPtrM(pstLPD, IpcSysJsonPara::LPDParam_t, IpcSysJsonPara::TYPE_ALARM_LPD);

    SET_BIT(&u8PicLinkChnBit, m_u8Seq);
    SET_BIT(&u8VideoLinkChnBit, m_u8Seq);

    link_dropbox(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                 pstLPD[m_u8Seq].CloudPicSwitch ? u8PicLinkChnBit : 0,
                 pstLPD[m_u8Seq].CloudVdSwitch ? u8VideoLinkChnBit : 0);
}


void AlarmLPD::LinkEnforcerLight()
{
    const IpcSysJsonPara::LPDParam_t *pstLPD = NULL;
    GetStructPtrM(pstLPD, IpcSysJsonPara::LPDParam_t, IpcSysJsonPara::TYPE_ALARM_LPD);

    link_enforcer_light((m_eStage == ALARM_END_STAGE_E) ? false : true, pstLPD[m_u8Seq].DeterrenceLinkSwitch,
                        LightSiren_Manager::LSM_LPD_E);
}


void AlarmLPD::LinkSiren()
{
    link_siren((m_eStage == ALARM_START_STAGE_E) ? true : false, m_u8Seq, DETERRENCE_LPD, LightSiren_Manager::LSM_LPD_E);
}


void AlarmLPD::LinkAlarmLight()
{
    unsigned char u8LinkIndexBit = 0;

    
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag > 1)
    {
        SET_BIT(&u8LinkIndexBit, m_u8Seq);
    }
    else
    {
        SET_BIT(&u8LinkIndexBit, 0);
    }

    const IpcSysJsonPara::LPDParam_t *pstLPD = NULL;
    GetStructPtrM(pstLPD, IpcSysJsonPara::LPDParam_t, IpcSysJsonPara::TYPE_ALARM_LPD);

    link_alarm_light(m_u8Seq, m_u8Seq, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                     pstLPD[m_u8Seq].DeterrenceLinkSwitch ? u8LinkIndexBit : 0,
                     LightSiren_Manager::LSM_LPD_E);
}


void AlarmLPD::LinkAlarmOut()
{
    const IpcSysJsonPara::LPDParam_t *pstLPD = NULL;
    GetStructPtrM(pstLPD, IpcSysJsonPara::LPDParam_t, IpcSysJsonPara::TYPE_ALARM_LPD);

    link_alarmout(m_u8Seq, m_eMainType, m_eStage, m_eState,
                  pstLPD[m_u8Seq].IoSwitch ? pstLPD[m_u8Seq].AlarmOutManager : 0);
}


void AlarmLPD::LinkRecord()
{
    
    unsigned int u32RecType = REC_SMART_LPD;

    
    std::map<int, int> mapLinkChnDelay;
    const IpcSysJsonPara::LPDParam_t *pstLPD = NULL;
    GetStructPtrM(pstLPD, IpcSysJsonPara::LPDParam_t, IpcSysJsonPara::TYPE_ALARM_LPD);

    if (pstLPD[m_u8Seq].RecordSwitch)
    {
#if (MAX_CHN_NUM > 1)
        for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        {
            if (CHK_BIT(&pstLPD[m_u8Seq].RecordLink, s32Chn))
            {
                mapLinkChnDelay[s32Chn] = CRecordManage::GetAlarmRecordDelay(pstLPD[m_u8Seq].RecordDelayTime);
            }
        }
#else
        mapLinkChnDelay[m_u8Seq] = CRecordManage::GetAlarmRecordDelay(pstLPD[m_u8Seq].RecordDelayTime);
#endif
    }

    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_MAX, u32RecType, m_eStage, m_eState, true,
                RECORDSTATUSTYPE_SMART, RECORDSTATUSTYPE_SMART_END, mapLinkChnDelay);
}


void AlarmVideoTampering::LinkLog()
{
    link_log(LOG_ALARM, (m_eStage == ALARM_END_STAGE_E) ? ALARM_OD_STOP : ALARM_OD_START,
             (m_eStage == ALARM_END_STAGE_E) ? LENSCOVER_END : LENSCOVER_BEGIN,
             m_u8Seq, LinkRecord::Instance()->GetChnHasAlarmRec(m_u8Seq, m_eMainType));
}


void AlarmVideoTampering::LinkRtspAlarm()
{
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    link_rtsp_alarm(m_u8Seq, (int)pub_common::cfgMeta::eventTopic::tns1_od, (m_eStage == ALARM_END_STAGE_E) ? false : true, m_u8Seq);
#endif
}


void AlarmVideoTampering::LinkOnvifAlarm()
{
#ifdef _SUPPORT_NETWORK_ONVIF_
    link_onvif_alarm(m_u8Seq, m_u8Seq, (ONVIF_ALARM_TYPE_E)ONVIF_ALARM_OD, (m_eStage == ALARM_END_STAGE_E) ? false : true);
#endif
}


void AlarmVideoTampering::LinkAlarmList()
{
    link_alarm_list(VIDEO_HIDE_ALARM_E, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                    LinkRecord::Instance()->GetChnHasAlarmRec(m_u8Seq, m_eMainType), m_u8Seq);
}


void AlarmVideoTampering::LinkRsCloudMsgPush()
{
    link_rscloud_msgpush(m_u8Seq, m_eMainType, m_u32SubType, IpcSysJsonPara::MOBILEPUSH_VT_E);
}


void AlarmVideoTampering::LinkRsCloudScene()
{
    link_rscloud_scene(m_u8Seq, m_eMainType);
}


void AlarmVideoTampering::LinkDomePtz()
{
    const IpcSysJsonPara::ODParam_t *pstVT = NULL;
    GetStructPtrM(pstVT, IpcSysJsonPara::ODParam_t, IpcSysJsonPara::TYPE_ALARM_OD);

    link_dome_ptz((m_eStage == ALARM_END_STAGE_E) ? false : true, pstVT[m_u8Seq].ptzLinkageInfo.PtzLinkageEnable,
                  pstVT[m_u8Seq].ptzLinkageInfo.PtzLinkageName, pstVT[m_u8Seq].ptzLinkageInfo.PtzLinkageNum,
                  LightSiren_Manager::LSM_VT_E);
}


void AlarmVideoTampering::LinkEmail()
{
    const IpcSysJsonPara::ODParam_t *pstVT = NULL;
    GetStructPtrM(pstVT, IpcSysJsonPara::ODParam_t, IpcSysJsonPara::TYPE_ALARM_OD);

    unsigned char u8SnapChnBit = 0;
    SET_BIT(&u8SnapChnBit, m_u8Seq);
    link_email(m_u8Seq, m_eMainType, pstVT[m_u8Seq].EmailLink ? u8SnapChnBit : 0);
}


void AlarmVideoTampering::LinkFtp()
{
    const IpcSysJsonPara::ODParam_t *pstVT = NULL;
    GetStructPtrM(pstVT, IpcSysJsonPara::ODParam_t, IpcSysJsonPara::TYPE_ALARM_OD);

#if (MAX_CHN_NUM > 1)
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstVT[m_u8Seq].FtpUploadSwitch ? pstVT[m_u8Seq].FtpPicLinkChn : 0,
             pstVT[m_u8Seq].FtpVdUploadSwitch ? pstVT[m_u8Seq].FtpVideoLinkChn : 0);
#else
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstVT[m_u8Seq].FtpUploadSwitch ? 1 : 0,
             pstVT[m_u8Seq].FtpVdUploadSwitch ? 1 : 0);
#endif
}


void AlarmVideoTampering::LinkDropbox()
{
    unsigned char u8PicLinkChnBit = 0, u8VideoLinkChnBit = 0;
    const IpcSysJsonPara::ODParam_t *pstVT = NULL;
    GetStructPtrM(pstVT, IpcSysJsonPara::ODParam_t, IpcSysJsonPara::TYPE_ALARM_OD);

    SET_BIT(&u8PicLinkChnBit, m_u8Seq);
    SET_BIT(&u8VideoLinkChnBit, m_u8Seq);

    link_dropbox(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                 pstVT[m_u8Seq].CloudSwitch ? u8PicLinkChnBit : 0,
                 pstVT[m_u8Seq].CloudVdSwitch ? u8VideoLinkChnBit : 0);
}


void AlarmVideoTampering::LinkEnforcerLight()
{
    const IpcSysJsonPara::ODParam_t *pstVT = NULL;
    GetStructPtrM(pstVT, IpcSysJsonPara::ODParam_t, IpcSysJsonPara::TYPE_ALARM_OD);

    link_enforcer_light((m_eStage == ALARM_END_STAGE_E) ? false : true, pstVT[m_u8Seq].DeterrenceLinkSwitch,
                        LightSiren_Manager::LSM_VT_E);
}


void AlarmVideoTampering::LinkSiren()
{
    link_siren((m_eStage == ALARM_START_STAGE_E) ? true : false, m_u8Seq, DETERRENCE_VT, LightSiren_Manager::LSM_VT_E);
}


void AlarmVideoTampering::LinkAlarmLight()
{
    unsigned char u8LinkIndexBit = 0;

    
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag > 1)
    {
        SET_BIT(&u8LinkIndexBit, m_u8Seq);
    }
    else
    {
        SET_BIT(&u8LinkIndexBit, 0);
    }

    const IpcSysJsonPara::ODParam_t *pstVT = NULL;
    GetStructPtrM(pstVT, IpcSysJsonPara::ODParam_t, IpcSysJsonPara::TYPE_ALARM_OD);

    link_alarm_light(m_u8Seq, m_u8Seq, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                     pstVT[m_u8Seq].DeterrenceLinkSwitch ? u8LinkIndexBit : 0,
                     LightSiren_Manager::LSM_VT_E);
}


void AlarmVideoTampering::LinkAlarmOut()
{
    const IpcSysJsonPara::ODParam_t *pstVT = NULL;
    GetStructPtrM(pstVT, IpcSysJsonPara::ODParam_t, IpcSysJsonPara::TYPE_ALARM_OD);

    link_alarmout(m_u8Seq, m_eMainType, m_eStage, m_eState,
                  pstVT[m_u8Seq].IoSwitch ? pstVT[m_u8Seq].AlarmOutManager : 0);
}


void AlarmVideoTampering::LinkRecord()
{
    
    unsigned int u32RecType = REC_VTALARM;

    
    std::map<int, int> mapLinkChnDelay;
    const IpcSysJsonPara::ODParam_t *pstVT = NULL;
    GetStructPtrM(pstVT, IpcSysJsonPara::ODParam_t, IpcSysJsonPara::TYPE_ALARM_OD);

    if (pstVT[m_u8Seq].RecordSwitch)
    {
#if (MAX_CHN_NUM > 1)
        for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        {
            if (CHK_BIT(&pstVT[m_u8Seq].RecordLink, s32Chn))
            {
                mapLinkChnDelay[s32Chn] = CRecordManage::GetAlarmRecordDelay(pstVT[m_u8Seq].RecordDelayTime);
            }
        }
#else
        mapLinkChnDelay[m_u8Seq] = CRecordManage::GetAlarmRecordDelay(pstVT[m_u8Seq].RecordDelayTime);
#endif
    }

    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_MAX, u32RecType, m_eStage, m_eState, true,
                RECORDSTATUSTYPE_SMART, RECORDSTATUSTYPE_SMART_END, mapLinkChnDelay);
}


void AlarmVideoTampering::LinkRecordAlarmList()
{
    link_record_alarm_list(m_u8Seq, m_eMainType);
}


void AlarmAsd::LinkLog()
{
    
    bool bRec = false;
    for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
    {
        if (LinkRecord::Instance()->GetChnHasAlarmRec(s32Chn, m_eMainType))
        {
            bRec = true;
            break;
        }
    }

    link_log(LOG_ALARM, (m_eStage == ALARM_END_STAGE_E) ? ALARM_SD_STOP : ALARM_SD_START,
             (m_eStage == ALARM_END_STAGE_E) ? SD_END : SD_BEGIN, 0, bRec);
}


void AlarmAsd::LinkRtspAlarm()
{
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    link_rtsp_alarm(m_u8Seq, (int)pub_common::cfgMeta::eventTopic::tns1_soundDetection, (m_eStage == ALARM_END_STAGE_E) ? false : true, 0);
#endif
}


void AlarmAsd::LinkOnvifAlarm()
{
#ifdef _SUPPORT_NETWORK_ONVIF_
    link_onvif_alarm(m_u8Seq, m_u8Seq, (ONVIF_ALARM_TYPE_E)ONVIF_ALARM_SOUND_DETECTION, (m_eStage == ALARM_END_STAGE_E) ? false : true);
#endif
}


void AlarmAsd::LinkAlarmList()
{
    
    for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
    {
        link_alarm_list(SOUND_DETECTION_E, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                        LinkRecord::Instance()->GetChnHasAlarmRec(s32Chn, m_eMainType), s32Chn);
    }
}


void AlarmAsd::LinkRsCloudMsgPush()
{
    link_rscloud_msgpush(0, m_eMainType, m_u32SubType, IpcSysJsonPara::MOBILEPUSH_SD_E);
}


void AlarmAsd::LinkRsCloudScene()
{
    link_rscloud_scene(0, m_eMainType);
}


void AlarmAsd::LinkEmail()
{
    const IpcSysJsonPara::SoundDetectionParam_t *pstAsd = NULL;
    GetStructPtrM(pstAsd, IpcSysJsonPara::SoundDetectionParam_t, IpcSysJsonPara::TYPE_SOUND_DETECTION);

    
    unsigned char u8SnapChnBit = 0;
    for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
    {
        SET_BIT(&u8SnapChnBit, s32Chn);
    }

    link_email(m_u8Seq, m_eMainType, pstAsd->EmailLink ? u8SnapChnBit : 0);
}


void AlarmAsd::LinkFtp()
{
    const IpcSysJsonPara::SoundDetectionParam_t *pstAsd = NULL;
    GetStructPtrM(pstAsd, IpcSysJsonPara::SoundDetectionParam_t, IpcSysJsonPara::TYPE_SOUND_DETECTION);

#if (MAX_CHN_NUM > 1)
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstAsd->FtpUploadSwitch ? pstAsd->FtpPicLinkChn : 0,
             pstAsd->FtpVdUploadSwitch ? pstAsd->FtpVideoLinkChn : 0);
#else
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstAsd->FtpUploadSwitch ? 1 : 0,
             pstAsd->FtpVdUploadSwitch ? 1 : 0);
#endif
}


void AlarmAsd::LinkDropbox()
{
    unsigned char u8PicLinkChnBit = 0, u8VideoLinkChnBit = 0;
    const IpcSysJsonPara::SoundDetectionParam_t *pstAsd = NULL;
    GetStructPtrM(pstAsd, IpcSysJsonPara::SoundDetectionParam_t, IpcSysJsonPara::TYPE_SOUND_DETECTION);

    SET_BIT(&u8PicLinkChnBit, m_u8Seq);
    SET_BIT(&u8VideoLinkChnBit, m_u8Seq);

    link_dropbox(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                 pstAsd->CloudSwitch ? u8PicLinkChnBit : 0,
                 pstAsd->CloudVdSwitch ? u8VideoLinkChnBit : 0);
}


void AlarmAsd::LinkAlarmOut()
{
    const IpcSysJsonPara::SoundDetectionParam_t *pstAsd = NULL;
    GetStructPtrM(pstAsd, IpcSysJsonPara::SoundDetectionParam_t, IpcSysJsonPara::TYPE_SOUND_DETECTION);

    link_alarmout(0, m_eMainType, m_eStage, m_eState, pstAsd->AlarmOut);
}


void AlarmAsd::LinkRecord()
{
    
    unsigned int u32RecType = REC_SOUND_ALARM;

    
    std::map<int, int> mapLinkChnDelay;
    const IpcSysJsonPara::SoundDetectionParam_t *pstAsd = NULL;
    GetStructPtrM(pstAsd, IpcSysJsonPara::SoundDetectionParam_t, IpcSysJsonPara::TYPE_SOUND_DETECTION);

    if (pstAsd->RecordSwitch)
    {
#if (MAX_CHN_NUM > 1)
        for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        {
            if (CHK_BIT(&pstAsd->RecordLink, s32Chn))
            {
                mapLinkChnDelay[s32Chn] = CRecordManage::GetAlarmRecordDelay(pstAsd->RecordDelayTime);
            }
        }
#else
        mapLinkChnDelay[0] = CRecordManage::GetAlarmRecordDelay(pstAsd->RecordDelayTime);
#endif
    }

    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_MAX, u32RecType, m_eStage, m_eState, false,
                RECORDSTATUSTYPE_SOUND, RECORDSTATUSTYPE_SOUND_END, mapLinkChnDelay);
}


void AlarmAsd::LinkRecordAlarmList()
{
    link_record_alarm_list(m_u8Seq, m_eMainType);
}


void AlarmRsd::LinkLog()
{
    
    bool bRec = false;
    for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
    {
        if (LinkRecord::Instance()->GetChnHasAlarmRec(s32Chn, m_eMainType))
        {
            bRec = true;
            break;
        }
    }

    link_log(LOG_ALARM, (m_eStage == ALARM_END_STAGE_E) ? ALARM_RSD_STOP : ALARM_RSD_START,
             (m_eStage == ALARM_END_STAGE_E) ? RSD_END : RSD_BEGIN, 0, bRec);
}


void AlarmRsd::LinkRtspAlarm()
{
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    link_rtsp_alarm(m_u8Seq, (int)pub_common::cfgMeta::eventTopic::tns1_rsd, (m_eStage == ALARM_END_STAGE_E) ? false : true, 0);
#endif
}


void AlarmRsd::LinkOnvifAlarm()
{
#ifdef _SUPPORT_NETWORK_ONVIF_
    link_onvif_alarm(m_u8Seq, m_u8Seq, (ONVIF_ALARM_TYPE_E)ONVIF_ALARM_RSD, (m_eStage == ALARM_END_STAGE_E) ? false : true);
#endif
}


void AlarmRsd::LinkRsCloudMsgPush()
{
    link_rscloud_msgpush(0, m_eMainType, m_u32SubType, IpcSysJsonPara::MOBILEPUSH_RSD_E);
}


void AlarmRsd::LinkRsCloudScene()
{
    link_rscloud_scene(0, m_eMainType);
}


void AlarmRsd::LinkDomePtz()
{
    const IpcSysJsonPara::RSDParam_t *pstRsd = NULL;
    GetStructPtrM(pstRsd, IpcSysJsonPara::RSDParam_t, IpcSysJsonPara::TYPE_ALARM_RSD);

    link_dome_ptz((m_eStage == ALARM_END_STAGE_E) ? false : true, pstRsd->ptzLinkageInfo.PtzLinkageEnable,
                  pstRsd->ptzLinkageInfo.PtzLinkageName, pstRsd->ptzLinkageInfo.PtzLinkageNum,
                  LightSiren_Manager::LSM_RSD_E);
}


void AlarmRsd::LinkEmail()
{
    const IpcSysJsonPara::RSDParam_t *pstRsd = NULL;
    GetStructPtrM(pstRsd, IpcSysJsonPara::RSDParam_t, IpcSysJsonPara::TYPE_ALARM_RSD);

    
    unsigned char u8SnapChnBit = 0;
    for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
    {
        SET_BIT(&u8SnapChnBit, s32Chn);
    }

    link_email(m_u8Seq, m_eMainType, pstRsd->EmailSwitch ? u8SnapChnBit : 0);
}


void AlarmRsd::LinkFtp()
{
    const IpcSysJsonPara::RSDParam_t *pstRsd = NULL;
    GetStructPtrM(pstRsd, IpcSysJsonPara::RSDParam_t, IpcSysJsonPara::TYPE_ALARM_RSD);

#if (MAX_CHN_NUM > 1)
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstRsd->FtpPicSwitch ? pstRsd->FtpPicLinkChn : 0,
             pstRsd->FtpVdSwitch ? pstRsd->FtpVideoLinkChn : 0);
#else
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstRsd->FtpPicSwitch ? 1 : 0,
             pstRsd->FtpVdSwitch ? 1 : 0);
#endif
}


void AlarmRsd::LinkDropbox()
{
    unsigned char u8PicLinkChnBit = 0, u8VideoLinkChnBit = 0;
    const IpcSysJsonPara::RSDParam_t *pstRsd = NULL;
    GetStructPtrM(pstRsd, IpcSysJsonPara::RSDParam_t, IpcSysJsonPara::TYPE_ALARM_RSD);

    SET_BIT(&u8PicLinkChnBit, m_u8Seq);
    SET_BIT(&u8VideoLinkChnBit, m_u8Seq);

    link_dropbox(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                 pstRsd->CloudPicSwitch ? u8PicLinkChnBit : 0,
                 pstRsd->CloudVdSwitch ? u8VideoLinkChnBit : 0);
}


void AlarmRsd::LinkEnforcerLight()
{
    const IpcSysJsonPara::RSDParam_t *pstRsd = NULL;
    GetStructPtrM(pstRsd, IpcSysJsonPara::RSDParam_t, IpcSysJsonPara::TYPE_ALARM_RSD);

    link_enforcer_light((m_eStage == ALARM_END_STAGE_E) ? false : true, pstRsd->DeterrenceLinkSwitch,
                        LightSiren_Manager::LSM_RSD_E);
}


void AlarmRsd::LinkSiren()
{
    link_siren((m_eStage == ALARM_START_STAGE_E) ? true : false, 0, DETERRENCE_RSD, LightSiren_Manager::LSM_RSD_E);
}


void AlarmRsd::LinkAlarmLight()
{
    unsigned char u8LinkIndexBit = 0;

    
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag > 1)
    {
        SET_BIT(&u8LinkIndexBit, m_u8Seq);
    }
    else
    {
        SET_BIT(&u8LinkIndexBit, 0);
    }

    const IpcSysJsonPara::RSDParam_t *pstRsd = NULL;
    GetStructPtrM(pstRsd, IpcSysJsonPara::RSDParam_t, IpcSysJsonPara::TYPE_ALARM_RSD);

    link_alarm_light(m_u8Seq, m_u8Seq, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                     pstRsd->DeterrenceLinkSwitch ? u8LinkIndexBit : 0,
                     LightSiren_Manager::LSM_RSD_E);
}


void AlarmRsd::LinkAlarmOut()
{
    const IpcSysJsonPara::RSDParam_t *pstRsd = NULL;
    GetStructPtrM(pstRsd, IpcSysJsonPara::RSDParam_t, IpcSysJsonPara::TYPE_ALARM_RSD);

    link_alarmout(0, m_eMainType, m_eStage, m_eState,
                  pstRsd->IoSwitch ? pstRsd->AlarmOutManager : 0);
}


void AlarmRsd::LinkRecord()
{
    
    unsigned int u32RecType = REC_SMART_RSD;

    
    std::map<int, int> mapLinkChnDelay;
    const IpcSysJsonPara::RSDParam_t *pstRsd = NULL;
    GetStructPtrM(pstRsd, IpcSysJsonPara::RSDParam_t, IpcSysJsonPara::TYPE_ALARM_RSD);

    if (pstRsd->RecordSwitch)
    {
#if (MAX_CHN_NUM > 1)
        for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        {
            if (CHK_BIT(&pstRsd->RecordLink, s32Chn))
            {
                mapLinkChnDelay[s32Chn] = CRecordManage::GetAlarmRecordDelay(pstRsd->RecordDelayTime);
            }
        }
#else
        mapLinkChnDelay[0] = CRecordManage::GetAlarmRecordDelay(pstRsd->RecordDelayTime);
#endif
    }

    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_MAX, u32RecType, m_eStage, m_eState, true,
                RECORDSTATUSTYPE_SMART, RECORDSTATUSTYPE_SMART_END, mapLinkChnDelay);
}


void AlarmFire::LinkLog()
{
    link_log(LOG_ALARM, (m_eStage == ALARM_END_STAGE_E) ? ALARM_TFDT_STOP : ALARM_TFDT_START,
             (m_eStage == ALARM_END_STAGE_E) ? FIRE_END : FIRE_BEGIN,
             m_u8Seq, LinkRecord::Instance()->GetChnHasAlarmRec(m_u8Seq, m_eMainType));
}


void AlarmFire::LinkRtspAlarm()
{
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    link_rtsp_alarm(m_u8Seq, (int)pub_common::cfgMeta::eventTopic::tns1_fireDetector, (m_eStage == ALARM_END_STAGE_E) ? false : true, m_u8Seq);
#endif
}


void AlarmFire::LinkOnvifAlarm()
{
#ifdef _SUPPORT_NETWORK_ONVIF_
    link_onvif_alarm(m_u8Seq, m_u8Seq, (ONVIF_ALARM_TYPE_E)ONVIF_ALARM_FIRE, (m_eStage == ALARM_END_STAGE_E) ? false : true);
#endif
}


void AlarmFire::LinkRsCloudMsgPush()
{
    link_rscloud_msgpush(m_u8Seq, m_eMainType, m_u32SubType, IpcSysJsonPara::MOBILEPUSH_FIRE_EX_E);
}


void AlarmFire::LinkRsCloudScene()
{
    link_rscloud_scene(m_u8Seq, m_eMainType);
}


void AlarmFire::LinkEmail()
{
    const IpcSysJsonPara::FireDetectionParam_t *pstFire = NULL;
    GetStructPtrM(pstFire, IpcSysJsonPara::FireDetectionParam_t, IpcSysJsonPara::TYPE_ALARM_FIRE);

    unsigned char u8SnapChnBit = 0;
    SET_BIT(&u8SnapChnBit, m_u8Seq);
    link_email(m_u8Seq, m_eMainType, pstFire->EmailLink ? u8SnapChnBit : 0);
}


void AlarmFire::LinkFtp()
{
    const IpcSysJsonPara::FireDetectionParam_t *pstFire = NULL;
    GetStructPtrM(pstFire, IpcSysJsonPara::FireDetectionParam_t, IpcSysJsonPara::TYPE_ALARM_FIRE);

    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstFire->FtpUploadSwitch ? pstFire->FtpPicLinkChn : 0,
             pstFire->FtpVdUploadSwitch ? pstFire->FtpVideoLinkChn : 0);
}


void AlarmFire::LinkDropbox()
{
    unsigned char u8PicLinkChnBit = 0, u8VideoLinkChnBit = 0;
    const IpcSysJsonPara::FireDetectionParam_t *pstFire = NULL;
    GetStructPtrM(pstFire, IpcSysJsonPara::FireDetectionParam_t, IpcSysJsonPara::TYPE_ALARM_FIRE);

    SET_BIT(&u8PicLinkChnBit, m_u8Seq);
    SET_BIT(&u8VideoLinkChnBit, m_u8Seq);

    link_dropbox(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                 pstFire->CloudSwitch ? u8PicLinkChnBit : 0,
                 pstFire->CloudVdSwitch ? u8VideoLinkChnBit : 0);
}


void AlarmFire::LinkEnforcerLight()
{
    const IpcSysJsonPara::FireDetectionParam_t *pstFire = NULL;
    GetStructPtrM(pstFire, IpcSysJsonPara::FireDetectionParam_t, IpcSysJsonPara::TYPE_ALARM_FIRE);

    link_enforcer_light((m_eStage == ALARM_END_STAGE_E) ? false : true, pstFire->DeterrenceLinkSwitch,
                        LightSiren_Manager::LSM_FIRE_E);
}


void AlarmFire::LinkSiren()
{
    link_siren((m_eStage == ALARM_START_STAGE_E) ? true : false, m_u8Seq, DETERRENCE_FIRE, LightSiren_Manager::LSM_FIRE_E);
}


void AlarmFire::LinkAlarmLight()
{
    unsigned char u8LinkIndexBit = 0;

    
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag > 1)
    {
        SET_BIT(&u8LinkIndexBit, m_u8Seq);
    }
    else
    {
        SET_BIT(&u8LinkIndexBit, 0);
    }

    const IpcSysJsonPara::FireDetectionParam_t *pstFire = NULL;
    GetStructPtrM(pstFire, IpcSysJsonPara::FireDetectionParam_t, IpcSysJsonPara::TYPE_ALARM_FIRE);

    link_alarm_light(m_u8Seq, m_u8Seq, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                     pstFire->DeterrenceLinkSwitch ? u8LinkIndexBit : 0,
                     LightSiren_Manager::LSM_FIRE_E);
}


void AlarmFire::LinkAlarmOut()
{
    const IpcSysJsonPara::FireDetectionParam_t *pstFire = NULL;
    GetStructPtrM(pstFire, IpcSysJsonPara::FireDetectionParam_t, IpcSysJsonPara::TYPE_ALARM_FIRE);

    link_alarmout(m_u8Seq, m_eMainType, m_eStage, m_eState,
                  pstFire->IoSwitch ? pstFire->AlarmOutLinkChn : 0);
}


void AlarmFire::LinkRecord()
{
    
    unsigned int u32RecType = REC_THERMAL_FIREDET;

    
    std::map<int, int> mapLinkChnDelay;
    const IpcSysJsonPara::FireDetectionParam_t *pstFire = NULL;
    GetStructPtrM(pstFire, IpcSysJsonPara::FireDetectionParam_t, IpcSysJsonPara::TYPE_ALARM_FIRE);

    if (pstFire->RecordSwitch)
    {
        for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        {
            if (CHK_BIT(&pstFire->RecordLink, s32Chn))
            {
                mapLinkChnDelay[s32Chn] = CRecordManage::GetAlarmRecordDelay(pstFire->RecordDelayTime);
            }
        }
    }

    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_MAX, u32RecType, m_eStage, m_eState, true,
                RECORDSTATUSTYPE_SMART, RECORDSTATUSTYPE_SMART_END, mapLinkChnDelay);
}


void AlarmMeasure::LinkLog()
{
    link_log(LOG_ALARM, (m_eStage == ALARM_END_STAGE_E) ? ALARM_TMS_STOP : ALARM_TMS_START,
             (m_eStage == ALARM_END_STAGE_E) ? MEASURE_END : MEASURE_BEGIN,
             m_u8Seq, LinkRecord::Instance()->GetChnHasAlarmRec(m_u8Seq, m_eMainType));
}


void AlarmMeasure::LinkRtspAlarm()
{
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    link_rtsp_alarm(m_u8Seq, (int)pub_common::cfgMeta::eventTopic::tns1_temperatureMeasurementAlarm, (m_eStage == ALARM_END_STAGE_E) ? false : true, m_u8Seq);
#endif
}


void AlarmMeasure::LinkOnvifAlarm()
{
#ifdef _SUPPORT_NETWORK_ONVIF_
    link_onvif_alarm(m_u8Seq, m_u8Seq, (ONVIF_ALARM_TYPE_E)ONVIF_ALARM_MEASURE, (m_eStage == ALARM_END_STAGE_E) ? false : true);
#endif
}


void AlarmMeasure::LinkRsCloudMsgPush()
{
    link_rscloud_msgpush(m_u8Seq, m_eMainType, m_u32SubType, IpcSysJsonPara::MOBILEPUSH_MEASURE_EX_E);
}


void AlarmMeasure::LinkRsCloudScene()
{
    link_rscloud_scene(m_u8Seq, m_eMainType);
}


void AlarmMeasure::LinkEmail()
{
    const IpcSysJsonPara::MeasureParam_t *pstMeasure = NULL;
    GetStructPtrM(pstMeasure, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);

    unsigned char u8SnapChnBit = 0;
    SET_BIT(&u8SnapChnBit, m_u8Seq);
    link_email(m_u8Seq, m_eMainType, pstMeasure->EmailLink ? u8SnapChnBit : 0);
}


void AlarmMeasure::LinkFtp()
{
    const IpcSysJsonPara::MeasureParam_t *pstMeasure = NULL;
    GetStructPtrM(pstMeasure, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);

    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstMeasure->FtpUploadSwitch ? pstMeasure->FtpPicLinkChn : 0,
             pstMeasure->FtpVdUploadSwitch ? pstMeasure->FtpVideoLinkChn : 0);
}


void AlarmMeasure::LinkDropbox()
{
    unsigned char u8PicLinkChnBit = 0, u8VideoLinkChnBit = 0;
    const IpcSysJsonPara::MeasureParam_t *pstMeasure = NULL;
    GetStructPtrM(pstMeasure, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);

    SET_BIT(&u8PicLinkChnBit, m_u8Seq);
    SET_BIT(&u8VideoLinkChnBit, m_u8Seq);

    link_dropbox(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                 pstMeasure->CloudSwitch ? u8PicLinkChnBit : 0,
                 pstMeasure->CloudVdSwitch ? u8VideoLinkChnBit : 0);
}


void AlarmMeasure::LinkEnforcerLight()
{
    const IpcSysJsonPara::MeasureParam_t *pstMeasure = NULL;
    GetStructPtrM(pstMeasure, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);

    link_enforcer_light((m_eStage == ALARM_END_STAGE_E) ? false : true, pstMeasure->DeterrenceLinkSwitch,
                        LightSiren_Manager::LSM_MEASURE_E);
}


void AlarmMeasure::LinkSiren()
{
    link_siren((m_eStage == ALARM_START_STAGE_E) ? true : false, m_u8Seq, DETERRENCE_MEASURE, LightSiren_Manager::LSM_MEASURE_E);
}


void AlarmMeasure::LinkAlarmLight()
{
    unsigned char u8LinkIndexBit = 0;

    
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag > 1)
    {
        SET_BIT(&u8LinkIndexBit, m_u8Seq);
    }
    else
    {
        SET_BIT(&u8LinkIndexBit, 0);
    }

    const IpcSysJsonPara::MeasureParam_t *pstMeasure = NULL;
    GetStructPtrM(pstMeasure, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);

    link_alarm_light(m_u8Seq, m_u8Seq, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                     pstMeasure->DeterrenceLinkSwitch ? u8LinkIndexBit : 0,
                     LightSiren_Manager::LSM_MEASURE_E);
}


void AlarmMeasure::LinkAlarmOut()
{
    const IpcSysJsonPara::MeasureParam_t *pstMeasure = NULL;
    GetStructPtrM(pstMeasure, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);

    link_alarmout(m_u8Seq, m_eMainType, m_eStage, m_eState,
                  pstMeasure->IoSwitch ? pstMeasure->AlarmOutLinkChn : 0);
}


void AlarmMeasure::LinkRecord()
{
    
    unsigned int u32RecType = REC_THERMAL_MEASURE;

    
    std::map<int, int> mapLinkChnDelay;
    const IpcSysJsonPara::MeasureParam_t *pstMeasure = NULL;
    GetStructPtrM(pstMeasure, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);

    if (pstMeasure->RecordSwitch)
    {
        for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        {
            if (CHK_BIT(&pstMeasure->RecordLink, s32Chn))
            {
                mapLinkChnDelay[s32Chn] = CRecordManage::GetAlarmRecordDelay(pstMeasure->RecordDelayTime);
            }
        }
    }

    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_MAX, u32RecType, m_eStage, m_eState, true,
                RECORDSTATUSTYPE_SMART, RECORDSTATUSTYPE_SMART_END, mapLinkChnDelay);
}


void AlarmPir::LinkLog()
{
    link_log(LOG_ALARM, (m_eStage == ALARM_END_STAGE_E) ? ALARM_PIR_STOP : ALARM_PIR_START,
             (m_eStage == ALARM_END_STAGE_E) ? PIR_END : PIR_BEGIN,
             m_u8Seq, LinkRecord::Instance()->GetChnHasAlarmRec(m_u8Seq, m_eMainType));
}


void AlarmPir::LinkRtspAlarm()
{
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    link_rtsp_alarm(m_u8Seq, (int)pub_common::cfgMeta::eventTopic::tns1_pir, (m_eStage == ALARM_END_STAGE_E) ? false : true, m_u8Seq);
#endif
}


void AlarmPir::LinkOnvifAlarm()
{
#ifdef _SUPPORT_NETWORK_ONVIF_
    link_onvif_alarm(m_u8Seq, m_u8Seq, (ONVIF_ALARM_TYPE_E)ONVIF_ALARM_PIR, (m_eStage == ALARM_END_STAGE_E) ? false : true);
#endif
}


void AlarmPir::LinkAlarmList()
{
    link_alarm_list(MOTION_PIR_ALARM_E, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                    LinkRecord::Instance()->GetChnHasAlarmRec(m_u8Seq, m_eMainType), m_u8Seq);
}


void AlarmPir::LinkRsCloudMsgPush()
{
    link_rscloud_msgpush(m_u8Seq, m_eMainType, m_u32SubType, IpcSysJsonPara::MOBILEPUSH_PIR_E);
}


void AlarmPir::LinkRsCloudScene()
{
    link_rscloud_scene(m_u8Seq, m_eMainType);
}


void AlarmPir::LinkDomePtz()
{
#if 0
    const IpcSysJsonPara::MotionPirParam_t *pstMotionPir = NULL;
    GetStructPtrM(pstMotionPir, IpcSysJsonPara::MotionPirParam_t, IpcSysJsonPara::TYPE_ALARM_PIR_MOTION);
    
    if(pstMotionPir[m_u8Seq].ptzLinkageInfo.PtzLinkageName == 0)
    {
        return;
    }

    int linktime = 0;
	if(pstMotionPir[m_u8Seq].ptzLinkageInfo.PtzLinkageName == 1)
	{
		linktime = pstMotionPir[m_u8Seq].ptzLinkageInfo.PtzLinkagePresetDwellTime;
	}
	else
	{
		const IpcSysJsonPara::DomeParam_t* stDomeParam = NULL;
		GetStructPtrM(stDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
		int tasksNum = pstMotionPir[m_u8Seq].ptzLinkageInfo.PtzLinkageNum;
		if(pstMotionPir[m_u8Seq].ptzLinkageInfo.PtzLinkageName == 2)
		{
			linktime = stDomeParam->stDomeTourParam.u8TraceExecutionTime[tasksNum - 1];
		}
		else if(pstMotionPir[m_u8Seq].ptzLinkageInfo.PtzLinkageName == 3)
		{
			linktime = stDomeParam->stDomePatternScanParam.u8PatternExecutionTime[tasksNum - 1];
		}
	}

	if(m_eStage == ALARM_START_STAGE_E)
	{
		link_dome_ptz_a(m_u8Seq, LP_PIR_E, true, pstMotionPir[m_u8Seq].ptzLinkageInfo.PtzLinkageEnable,
					 pstMotionPir[m_u8Seq].ptzLinkageInfo.PtzLinkageName, pstMotionPir[m_u8Seq].ptzLinkageInfo.PtzLinkageNum,linktime);
	}
	else if(m_eStage == ALARM_END_STAGE_E)
	{
		link_dome_ptz_a(m_u8Seq, LP_PIR_E, false, pstMotionPir[m_u8Seq].ptzLinkageInfo.PtzLinkageEnable,
					 pstMotionPir[m_u8Seq].ptzLinkageInfo.PtzLinkageName, pstMotionPir[m_u8Seq].ptzLinkageInfo.PtzLinkageNum,linktime);
	}
#endif
}


void AlarmPir::LinkEmail()
{
    const IpcSysJsonPara::MotionPirParam_t *pstMotionPir = NULL;
    GetStructPtrM(pstMotionPir, IpcSysJsonPara::MotionPirParam_t, IpcSysJsonPara::TYPE_ALARM_PIR_MOTION);

    unsigned char u8SnapChnBit = 0;
    SET_BIT(&u8SnapChnBit, m_u8Seq);
    link_email(m_u8Seq, m_eMainType, pstMotionPir[m_u8Seq].EmailLink ? u8SnapChnBit : 0);
}


void AlarmPir::LinkFtp()
{
    const IpcSysJsonPara::MotionPirParam_t *pstMotionPir = NULL;
    GetStructPtrM(pstMotionPir, IpcSysJsonPara::MotionPirParam_t, IpcSysJsonPara::TYPE_ALARM_PIR_MOTION);

#if (MAX_CHN_NUM > 1)
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstMotionPir[m_u8Seq].FtpUploadSwitch ? pstMotionPir[m_u8Seq].FtpPicLinkChn : 0,
             pstMotionPir[m_u8Seq].FtpVdUploadSwitch ? pstMotionPir[m_u8Seq].FtpVideoLinkChn : 0);
#else
    link_ftp(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
             pstMotionPir[m_u8Seq].FtpUploadSwitch ? 1 : 0,
             pstMotionPir[m_u8Seq].FtpVdUploadSwitch ? 1 : 0);
#endif
}


void AlarmPir::LinkDropbox()
{
    unsigned char u8PicLinkChnBit = 0, u8VideoLinkChnBit = 0;
    const IpcSysJsonPara::MotionPirParam_t *pstMotionPir = NULL;
    GetStructPtrM(pstMotionPir, IpcSysJsonPara::MotionPirParam_t, IpcSysJsonPara::TYPE_ALARM_PIR_MOTION);

    SET_BIT(&u8PicLinkChnBit, m_u8Seq);
    SET_BIT(&u8VideoLinkChnBit, m_u8Seq);

    link_dropbox(m_u8Seq, m_eMainType, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                 pstMotionPir[m_u8Seq].CloudSwitch ? u8PicLinkChnBit : 0,
                 pstMotionPir[m_u8Seq].CloudVdSwitch ? u8VideoLinkChnBit : 0);
}


void AlarmPir::LinkEnforcerLight()
{
    const IpcSysJsonPara::MotionPirParam_t *pstMotionPir = NULL;
    GetStructPtrM(pstMotionPir, IpcSysJsonPara::MotionPirParam_t, IpcSysJsonPara::TYPE_ALARM_PIR_MOTION);

    link_enforcer_light((m_eStage == ALARM_END_STAGE_E) ? false : true, pstMotionPir[m_u8Seq].DeterrenceLinkSwitch,
                        LightSiren_Manager::LSM_PIR_E);
}


void AlarmPir::LinkSiren()
{
    link_siren((m_eStage == ALARM_START_STAGE_E) ? true : false, m_u8Seq, DETERRENCE_PIR, LightSiren_Manager::LSM_PIR_E);
}


void AlarmPir::LinkAlarmLight()
{
    unsigned char u8LinkIndexBit = 0;

    
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag > 1)
    {
        SET_BIT(&u8LinkIndexBit, m_u8Seq);
    }
    else
    {
        SET_BIT(&u8LinkIndexBit, 0);
    }

    const IpcSysJsonPara::MotionPirParam_t *pstMotionPir = NULL;
    GetStructPtrM(pstMotionPir, IpcSysJsonPara::MotionPirParam_t, IpcSysJsonPara::TYPE_ALARM_PIR_MOTION);

    link_alarm_light(m_u8Seq, m_u8Seq, (m_eStage == ALARM_END_STAGE_E) ? false : true,
                     pstMotionPir[m_u8Seq].DeterrenceLinkSwitch ? u8LinkIndexBit : 0,
                     LightSiren_Manager::LSM_PIR_E);
}


void AlarmPir::LinkAlarmOut()
{
    const IpcSysJsonPara::MotionPirParam_t *pstMotionPir = NULL;
    GetStructPtrM(pstMotionPir, IpcSysJsonPara::MotionPirParam_t, IpcSysJsonPara::TYPE_ALARM_PIR_MOTION);

    link_alarmout(m_u8Seq, m_eMainType, m_eStage, m_eState,
                  pstMotionPir[m_u8Seq].IoSwitch ? pstMotionPir[m_u8Seq].AlarmOutManager : 0);
}


void AlarmPir::LinkRecord()
{
    
    unsigned int u32RecType = REC_MDALARM; 

    
    std::map<int, int> mapLinkChnDelay;
    const IpcSysJsonPara::MotionPirParam_t *pstMotionPir = NULL;
    GetStructPtrM(pstMotionPir, IpcSysJsonPara::MotionPirParam_t, IpcSysJsonPara::TYPE_ALARM_PIR_MOTION);

    if (pstMotionPir[m_u8Seq].RecordSwitch)
    {
#if (MAX_CHN_NUM > 1)
        for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
        {
            if (CHK_BIT(&pstMotionPir[m_u8Seq].RecordLink, s32Chn))
            {
                mapLinkChnDelay[s32Chn] = CRecordManage::GetAlarmRecordDelay(pstMotionPir[m_u8Seq].RecordDelayTime);
            }
        }
#else
        mapLinkChnDelay[m_u8Seq] = CRecordManage::GetAlarmRecordDelay(pstMotionPir[m_u8Seq].RecordDelayTime);
#endif
    }

    link_record(m_u8Seq, m_eMainType, IpcSysJsonPara::JST_REC_MOTION, u32RecType, m_eStage, m_eState, false,
                RECORDSTATUSTYPE_PIR, RECORDSTATUSTYPE_PIR_END, mapLinkChnDelay); 
}


void AlarmPir::LinkRecordAlarmList()
{
    link_record_alarm_list(m_u8Seq, m_eMainType);
}

 

AlarmBase::AlarmBase(unsigned char u8Seq, std::string sSeqName,
                     AlarmType_E eMainType, std::string sMainTypeName, unsigned int u32SubType,
                     bool bStopInstantlyEnd, bool bAutoStop, INT_STATUS_TYPE_E eIntType)
{
    m_u8Seq = u8Seq;
    m_sSeqName = sSeqName;
    m_eState = ALARM_START_STATE_E;
    m_eStage = ALARM_START_STAGE_E;
    m_eMainType = eMainType;
    m_sMainTypeName = sMainTypeName;
    m_u32SubType = u32SubType;
    m_bStopInstantlyEnd = bStopInstantlyEnd;
    m_bAutoStop = bAutoStop;
    m_u64NextProcMsec = 0;
    m_u64NextIntervalMsec = 0;
    m_eIntType = eIntType;

    CDEBUG(DBG_COLOR_RED, "******************** [%s] %s Start ********************", m_sSeqName.c_str(), m_sMainTypeName.c_str());
}

AlarmBase::~AlarmBase()
{
    CDEBUG(DBG_COLOR_GREEN, "******************** [%s] %s End ********************", m_sSeqName.c_str(), m_sMainTypeName.c_str());
}
 void AlarmBase::UpdateState(AlarmState_E eNewState, unsigned int u32NewSubType)
{
    m_eState = eNewState;

    
    unsigned int u32SubType = u32NewSubType | m_u32SubType;
    if (u32SubType != m_u32SubType)
    {
        CDEBUG(DBG_COLOR_YELLOW, "[%s] %s update sub type : %d -> %d",
               m_sSeqName.c_str(), m_sMainTypeName.c_str(), m_u32SubType, u32SubType);

        m_u32SubType = u32SubType;
    }
}



void AlarmBase::ChangeStage(AlarmStage_E eNewStage)
{
    static const char s8StageName[][16] = {"Start", "Continue", "Stop", "End"};

    if (eNewStage != m_eStage)
    {
        CDEBUG(DBG_COLOR_YELLOW, "[%s] %s : %s -> %s",
               m_sSeqName.c_str(), m_sMainTypeName.c_str(), s8StageName[m_eStage], s8StageName[eNewStage]);

        m_eStage = eNewStage;

        
        m_u64NextProcMsec = 0;
        m_u64NextIntervalMsec = 0;
    }
}


void AlarmBase::ProcessAlarmStart()
{
    
    if (m_eIntType != INT_STAT_MAX)
    {
        AlarmManage::Instance()->UploadIntManageAlarm(m_u8Seq, ALARM_START_STATE_E, m_eIntType);
    }

    
    LinkRecord();
    LinkLog();
    LinkRsCloudMsgPush();
    LinkRsCloudScene();
    LinkSiren();

    
    if (m_eState == ALARM_RELEASE_STATE_E)
    {
        ChangeStage(ALARM_END_STAGE_E);
    }
    else
    {
        ChangeStage(ALARM_CONTINUE_STAGE_E);
    }
}


void AlarmBase::ProcessAlarmContinue()
{
    unsigned long long u64CurMsec = SysTimeManage::GetClockMonotonicMsec();

    
    if (u64CurMsec >= m_u64NextProcMsec)
    {
        LinkRecord();
        LinkDomePtz();
        LinkAlarmLight();
        LinkAlarmOut();
        LinkEnforcerLight();

        m_u64NextProcMsec = u64CurMsec + 1000ULL;
    }

    
    if (u64CurMsec >= m_u64NextIntervalMsec)
    {
        
        
        if (m_eIntType == INT_STAT_MAX)
        {
            LinkRecordAlarmList();
        }
        else
        {
            AlarmManage::Instance()->UploadIntManageAlarm(m_u8Seq, ALARM_START_STATE_E, m_eIntType);
        }

        if (m_u64NextProcMsec == 0)
        {
            LinkSiren();
        }

        LinkAlarmList();
        LinkFtp();
        LinkEmail();
        LinkDropbox();
        LinkRtspAlarm();
        LinkOnvifAlarm();
        LinkRsCloudMsgPush();

        m_u64NextIntervalMsec = u64CurMsec + 10000ULL;
    }

    if (m_eState == ALARM_RELEASE_STATE_E)
    {
        
        ChangeStage(ALARM_END_STAGE_E);
    }
    else if (m_bAutoStop)
    {
        
        m_eState = ALARM_STOP_STATE_E;
        ChangeStage(ALARM_STOP_STAGE_E);
    }
    else if (m_eState == ALARM_STOP_STATE_E)
    {
        
        ChangeStage(ALARM_STOP_STAGE_E);
    }
}


void AlarmBase::ProcessAlarmStop()
{
    unsigned long long u64CurMsec = SysTimeManage::GetClockMonotonicMsec();

    if (m_eState == ALARM_START_STATE_E)
    {
        
        ChangeStage(ALARM_CONTINUE_STAGE_E);
    }
    else if (m_eState == ALARM_RELEASE_STATE_E)
    {
        
        ChangeStage(ALARM_END_STAGE_E);
    }
    else
    {
        
        if (m_eIntType != INT_STAT_MAX)
        {
            AlarmManage::Instance()->UploadIntManageAlarm(m_u8Seq, ALARM_STOP_STATE_E, m_eIntType);
        }

        
        if (u64CurMsec >= m_u64NextProcMsec)
        {
            LinkRecord();
            LinkAlarmOut();

            
            if (m_u64NextProcMsec == 0)
            {
                LinkEnforcerLight();

                
                m_u64NextIntervalMsec = u64CurMsec + 10000ULL;
            }

            m_u64NextProcMsec = u64CurMsec + 1000ULL;
        }

        
        
        if (m_bStopInstantlyEnd || (u64CurMsec >= m_u64NextIntervalMsec))
        {
            ChangeStage(ALARM_END_STAGE_E);
        }
    }
}


void AlarmBase::ProcessAlarmEnd()
{
    if (m_eState == ALARM_START_STATE_E)
    {
        
        ChangeStage(ALARM_CONTINUE_STAGE_E);
    }
    else
    {
        
        if (m_eIntType != INT_STAT_MAX)
        {
            AlarmManage::Instance()->UploadIntManageAlarm(m_u8Seq, ALARM_RELEASE_STATE_E, m_eIntType);
        }

        LinkFtp();
        LinkDropbox();
        LinkDomePtz();
        LinkAlarmLight();
        LinkAlarmOut();
        LinkRecord();
        LinkRtspAlarm();
        LinkOnvifAlarm();
        LinkLog();
        LinkAlarmList();
    }
}

 

AlarmManage::AlarmManage()
{
    pthread_mutex_init(&m_AlarmLock, NULL);
    m_bThreadRun = false;
}

AlarmManage::~AlarmManage()
{
    m_bThreadRun = false;
    m_ManageThread.join();

    pthread_mutex_destroy(&m_AlarmLock);
}


void AlarmManage::Init()
{
    
    LinkRecord::Instance()->Init();

    
    AlarmIO::Instance()->Init();

    
    m_bThreadRun = true;
    m_ManageThread = std::thread(&AlarmManage::ManageThread, this);

    DEBUG("ok");
}


void AlarmManage::ManageThread()
{
    prctl(PR_SET_NAME, (unsigned long)"AlarmManageThread", 0, 0, 0);

    std::map<AlarmType_E, std::map<unsigned char, AlarmBase *>> mapAlarm{};

    while (m_bThreadRun)
    {
        
        pthread_mutex_lock(&m_AlarmLock);
        mapAlarm = m_mapAlarm;
        pthread_mutex_unlock(&m_AlarmLock);

        for (auto iter_type = mapAlarm.begin(); iter_type != mapAlarm.end(); iter_type++)
        {
            for (auto iter_seq = iter_type->second.begin(); iter_seq != iter_type->second.end(); iter_seq++)
            {
                AlarmBase *pAlarm = iter_seq->second;

                
                AlarmBase::AlarmStage_E eStage = pAlarm->GetStage();
                if (eStage == AlarmBase::ALARM_START_STAGE_E)
                {
                    pAlarm->ProcessAlarmStart();
                }
                else if (eStage == AlarmBase::ALARM_CONTINUE_STAGE_E)
                {
                    pAlarm->ProcessAlarmContinue();
                }
                else if (eStage == AlarmBase::ALARM_STOP_STAGE_E)
                {
                    pAlarm->ProcessAlarmStop();
                }
                else if (eStage == AlarmBase::ALARM_END_STAGE_E)
                {
                    pAlarm->ProcessAlarmEnd();

                    
                    pthread_mutex_lock(&m_AlarmLock);
                    m_mapAlarm[iter_type->first].erase(iter_seq->first);
                    if (m_mapAlarm[iter_type->first].empty())
                    {
                        m_mapAlarm.erase(iter_type->first);
                    }
                    pthread_mutex_unlock(&m_AlarmLock);

                    delete pAlarm;
                    pAlarm = NULL;
                }
            }
        }

        
        usleep(10000);
    }
}
 unsigned int AlarmManage::GetCurAlarmSubType(AlarmType_E eMainType, unsigned char u8AlarmSeq)
{
    unsigned int u32SubType = 0;

    pthread_mutex_lock(&m_AlarmLock);

    if ((m_mapAlarm.end() != m_mapAlarm.find(eMainType)) &&
        (m_mapAlarm[eMainType].end() != m_mapAlarm[eMainType].find(u8AlarmSeq)) &&
        (NULL != m_mapAlarm[eMainType][u8AlarmSeq]))
    {
        u32SubType = m_mapAlarm[eMainType][u8AlarmSeq]->GetSubType();
    }

    pthread_mutex_unlock(&m_AlarmLock);

    return u32SubType;
}
 bool AlarmManage::CheckInAlarm(AlarmType_E eMainType, unsigned char u8AlarmSeq)
{
    bool bInAlarm = false;

    pthread_mutex_lock(&m_AlarmLock);

    if ((m_mapAlarm.end() != m_mapAlarm.find(eMainType)) &&
        (m_mapAlarm[eMainType].end() != m_mapAlarm[eMainType].find(u8AlarmSeq)) &&
        (NULL != m_mapAlarm[eMainType][u8AlarmSeq]))
    {
        bInAlarm = true;
    }

    pthread_mutex_unlock(&m_AlarmLock);

    return bInAlarm;
}
 void AlarmManage::UploadAlarm(AlarmType_E eMainType, bool bAlarmState, unsigned char u8AlarmSeq, unsigned int u32SubType)
{
    
    if (false == m_bThreadRun)
    {
        return;
    }

    bool bHandleAlarm = false;
    static std::map<AlarmType_E, std::map<unsigned char, bool>> mapState{};          
    static std::map<AlarmType_E, std::map<unsigned char, unsigned char>> mapCount{}; 

    if (mapState[eMainType][u8AlarmSeq] != bAlarmState)
    {
        mapState[eMainType][u8AlarmSeq] = bAlarmState;
        mapCount[eMainType][u8AlarmSeq] = 0;
    }

    if ((eMainType == ALARM_IO) || (eMainType == ALARM_NORMAL_RECORD) ||
        (eMainType == ALARM_OFFLINE) || (eMainType == ALARM_HDD_STATUS) ||
        (eMainType == ALARM_INT_MANAGE) || (eMainType == ALARM_FD_ATRRIBUTE) ||
        (eMainType == ALARM_PEAAREA) || (eMainType == ALARM_PEALINE) ||
        (eMainType == ALARM_CC) || (eMainType == ALARM_OSC) ||
        (eMainType == ALARM_PD) || (eMainType == ALARM_CD) ||
        (eMainType == ALARM_QD) || (eMainType == ALARM_LPD) ||
        (eMainType == ALARM_LPR) || (eMainType == ALARM_SOUND_DETECTION) ||
        (eMainType == ALARM_RSD) || (eMainType == ALARM_FIREDETECTION) ||
        (eMainType == ALARM_MEASURE) || (eMainType == ALARM_INTRUSION) ||
#ifdef __PLATFORM_AX620__
        (eMainType == ALARM_OD) ||
#endif
        (eMainType == ALARM_REGIONENTRANCE) || (eMainType == ALARM_REGIONEXITING) ||
        (eMainType == ALARM_FD) || (eMainType == ALARM_MULTITYPE))
    {
        
        bHandleAlarm = true;
    }
    else if ((eMainType == ALARM_MOTION) || (eMainType == ALARM_REPORT_MOTION))
    {
        
        if (bAlarmState)
        {
            bHandleAlarm = true;
        }
#if defined(_SDK_SC327DE_128M_) || defined(_SDK_SC335X_16M_)
        else if (MainThread::Instance()->m_mdControlByRemote)
        {
            bHandleAlarm = true;
        }
#endif
        else
        {
            mapCount[eMainType][u8AlarmSeq]++;

            if ((mapCount[eMainType][u8AlarmSeq] == 5) ||
                (mapCount[eMainType][u8AlarmSeq] == 10))
            {
                bHandleAlarm = true;
            }
        }
    }
    else
    {
        
        mapCount[eMainType][u8AlarmSeq]++;

        if ((mapCount[eMainType][u8AlarmSeq] == 5) ||
            (mapCount[eMainType][u8AlarmSeq] == 10))
        {
            bHandleAlarm = true;
        }
    }

    if (bHandleAlarm)
    {
        pthread_mutex_lock(&m_AlarmLock);

        if ((m_mapAlarm.end() != m_mapAlarm.find(eMainType)) &&
            (m_mapAlarm[eMainType].end() != m_mapAlarm[eMainType].find(u8AlarmSeq)) &&
            (NULL != m_mapAlarm[eMainType][u8AlarmSeq]))
        {
            
            m_mapAlarm[eMainType][u8AlarmSeq]->UpdateState(bAlarmState ? AlarmBase::ALARM_START_STATE_E : AlarmBase::ALARM_STOP_STATE_E,
                                                           u32SubType);
        }
        else if (bAlarmState)
        {
            
            AlarmBase *pAlarm = NewAlarmBase(eMainType, u32SubType, u8AlarmSeq);
            if (pAlarm == NULL)
            {
                CDEBUG(DBG_COLOR_RED, "NewAlarmBase failed, u8AlarmSeq = %d, bAlarmState = %d, eMainType = %d, u32SubType = %d",
                       u8AlarmSeq, bAlarmState, eMainType, u32SubType);
            }
            else
            {
                m_mapAlarm[eMainType][u8AlarmSeq] = pAlarm;
            }
        }

        pthread_mutex_unlock(&m_AlarmLock);
    }
}
 void AlarmManage::UploadIntManageAlarm(unsigned char u8AlarmSeq, AlarmBase::AlarmState_E eAlarmState, INT_STATUS_TYPE_E eSmartType)
{
    pthread_mutex_lock(&m_AlarmLock);

    if ((m_mapAlarm.end() != m_mapAlarm.find(ALARM_INT_MANAGE)) &&
        (m_mapAlarm[ALARM_INT_MANAGE].end() != m_mapAlarm[ALARM_INT_MANAGE].find(u8AlarmSeq)) &&
        (NULL != m_mapAlarm[ALARM_INT_MANAGE][u8AlarmSeq]))
    {
        
        m_mapAlarm[ALARM_INT_MANAGE][u8AlarmSeq]->UpdateState(eAlarmState, eSmartType);
    }
    else if (eAlarmState == AlarmBase::ALARM_START_STATE_E)
    {
        
        AlarmBase *pAlarm = (AlarmBase *)new AlarmIntManage(u8AlarmSeq, eSmartType);
        if (pAlarm == NULL)
        {
            CDEBUG(DBG_COLOR_RED, "NewAlarmBase failed, u8AlarmSeq = %d, eSmartType = %d", u8AlarmSeq, eSmartType);
        }
        else
        {
            m_mapAlarm[ALARM_INT_MANAGE][u8AlarmSeq] = pAlarm;
        }
    }

    pthread_mutex_unlock(&m_AlarmLock);
}
 void AlarmManage::ReleaseAlarm(AlarmType_E eMainType, unsigned char u8AlarmSeq)
{
    
    if (false == m_bThreadRun)
    {
        return;
    }

    pthread_mutex_lock(&m_AlarmLock);

    
    if ((m_mapAlarm.end() != m_mapAlarm.find(eMainType)) &&
        (m_mapAlarm[eMainType].end() != m_mapAlarm[eMainType].find(u8AlarmSeq)) &&
        (NULL != m_mapAlarm[eMainType][u8AlarmSeq]))
    {
        m_mapAlarm[eMainType][u8AlarmSeq]->UpdateState(AlarmBase::ALARM_RELEASE_STATE_E);
    }

    pthread_mutex_unlock(&m_AlarmLock);
}
 AlarmBase *AlarmManage::NewAlarmBase(AlarmType_E eMainType, unsigned int u32SubType, unsigned char u8AlarmSeq)
{
    if (eMainType == ALARM_MOTION)
    {
        return (AlarmBase *)new AlarmMotion(u8AlarmSeq, u32SubType);
    }
    else if (eMainType == ALARM_NORMAL_RECORD)
    {
        return (AlarmBase *)new AlarmNormalRecord(u8AlarmSeq);
    }
    else if (eMainType == ALARM_HDD_STATUS)
    {
        return (AlarmBase *)new AlarmHdd();
    }
    else if (eMainType == ALARM_OFFLINE)
    {
        return (AlarmBase *)new AlarmNetworkBreak();
    }
    else if (eMainType == ALARM_PD)
    {
        return (AlarmBase *)new AlarmPD(u8AlarmSeq, u32SubType);
    }
    else if (eMainType == ALARM_IO)
    {
        return (AlarmBase *)new AlarmInput(u8AlarmSeq);
    }
    else if (eMainType == ALARM_FD)
    {
        return (AlarmBase *)new AlarmFD(u8AlarmSeq);
    }
    else if (eMainType == ALARM_PEALINE)
    {
        return (AlarmBase *)new AlarmLCD(u8AlarmSeq, u32SubType);
    }
    else if (eMainType == ALARM_INTRUSION)
    {
        return (AlarmBase *)new AlarmIntrusion(u8AlarmSeq, u32SubType);
    }
    else if (eMainType == ALARM_REGIONENTRANCE)
    {
        return (AlarmBase *)new AlarmRegionEntrance(u8AlarmSeq, u32SubType);
    }
    else if (eMainType == ALARM_REGIONEXITING)
    {
        return (AlarmBase *)new AlarmRegionExiting(u8AlarmSeq, u32SubType);
    }
    else if (eMainType == ALARM_OSC)
    {
        return (AlarmBase *)new AlarmSOD(u8AlarmSeq);
    }
    else if (eMainType == ALARM_CC)
    {
        return (AlarmBase *)new AlarmCC(u8AlarmSeq);
    }
    else if (eMainType == ALARM_CD)
    {
        return (AlarmBase *)new AlarmCD(u8AlarmSeq);
    }
    else if (eMainType == ALARM_QD)
    {
        return (AlarmBase *)new AlarmQD(u8AlarmSeq);
    }
    else if (eMainType == ALARM_SOUND_DETECTION)
    {
        return (AlarmBase *)new AlarmAsd();
    }
    else if (eMainType == ALARM_RSD)
    {
        return (AlarmBase *)new AlarmRsd();
    }
    else if (eMainType == ALARM_OD)
    {
        return (AlarmBase *)new AlarmVideoTampering(u8AlarmSeq);
    }
    else if (eMainType == ALARM_FIREDETECTION)
    {
        return (AlarmBase *)new AlarmFire();
    }
    else if (eMainType == ALARM_MEASURE)
    {
        return (AlarmBase *)new AlarmMeasure();
    }
    else if (eMainType == ALARM_LPD)
    {
        return (AlarmBase *)new AlarmLPD(u8AlarmSeq);
    }
    else if (eMainType == ALARM_MOTION_PIR)
    {
        return (AlarmBase *)new AlarmPir(u8AlarmSeq);
    }
    else if (eMainType == ALARM_MULTITYPE)
    {
        return (AlarmBase *)new AlarmMtr(u8AlarmSeq, u32SubType);
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "Not match, u8AlarmSeq = %d, eMainType = %d, u32SubType = %d",
               u8AlarmSeq, eMainType, u32SubType);
        return NULL;
    }
}
