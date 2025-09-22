#include "doorbell_manage.h"
#include "audioplay_user.h"
#include "sdkcp_api.h"
#include "mediamanage.h"
#include "speakermanage.h"
#include "json_param_manage.h"
#include "indicator_light.h"
#include "timerpool.h"

using namespace Doorbell;


void DoorbellManage::StopPowerOnPrompt()
{
    if (AudioPlayUser::USER_POWER_ON_PROMPT_E != AudioPlayUser::Instance()->GetAudioPlayUser())
    {
        CDEBUG(DBG_COLOR_RED, "USER_POWER_ON_PROMPT_E is not working");
        return;
    }

    
    if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        SpeakerManage::Instance()->Control(false);
    }

    const IpcSysJsonPara::DoorLockParam_t *pstDoorLock = NULL;
    GetStructPtrM(pstDoorLock, IpcSysJsonPara::DoorLockParam_t, IpcSysJsonPara::TYPE_DOORLOCK);

    if ((pstDoorLock == NULL) || (pstDoorLock->LEDType != 1))
    {
        IndicatorLight::Instance()->Ctrl(Doorbell::IndicatorLight::OFF_E);
    }

    DEBUG("ok");

    
    AudioPlayUser::Instance()->EndAudioPlay(AudioPlayUser::USER_POWER_ON_PROMPT_E);

    DEBUG("ok");
}



bool DoorbellManage::PlayPowerOnPrompt()
{
    
    if (1 != AudioPlayUser::Instance()->ApplyAudioPlay(AudioPlayUser::USER_POWER_ON_PROMPT_E))
    {
        CDEBUG(DBG_COLOR_RED, "ApplyAudioPlay failed");
        return false;
    }

    
    {
        const IpcSysJsonPara::VolumeParam_t *pstVolumeParam = NULL;
        GetStructPtrM(pstVolumeParam, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);

        SdkCp::AudioOutParam_S stParam{};
        stParam.u8Volume = pstVolumeParam->LineOutVolume * 10;
        SdkCp::SetParam(0, SdkCp::AUDIO_OUT_PARAM_E, &stParam, true);
    }

    SdkCp::AudioPlayParam_S stAudioParam{};
    stAudioParam.ePlayMode = SdkCp::SINGLE_PLAY_E;
    stAudioParam.fPlayEndCb = std::bind(&DoorbellManage::StopPowerOnPrompt, this);

    if (false == MediaManage::Instance()->PlayAudioFile("/mnt/doorbell_wav/power_on.pcm", stAudioParam, -1, 16000))
    {
        CDEBUG(DBG_COLOR_RED, "PlayAudioFile failed");
        AudioPlayUser::Instance()->EndAudioPlay(AudioPlayUser::USER_POWER_ON_PROMPT_E);
        return false;
    }

    DEBUG("ok");
    return true;
}



void DoorbellManage::StopDoorbellCall(bool bTimeout)
{
    if (AudioPlayUser::USER_DOORBELL_CALL_E != AudioPlayUser::Instance()->GetAudioPlayUser())
    {
        CDEBUG(DBG_COLOR_RED, "USER_DOORBELL_CALL_E is not working");
        return;
    }

    
    const IpcSysJsonPara::DoorLockParam_t *pstDoorLock = NULL;
    GetStructPtrM(pstDoorLock, IpcSysJsonPara::DoorLockParam_t, IpcSysJsonPara::TYPE_DOORLOCK);
    if (pstDoorLock->LEDType != 1)
    {
        Doorbell::IndicatorLight::Instance()->Ctrl(Doorbell::IndicatorLight::OFF_E);
    }

    
    if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        SpeakerManage::Instance()->Control(false);
    }

    SdkCp::StopAudioPlay();

    TimerPool::killTimer(m_s32CallTimerId);
    m_s32CallTimerId = -1;

    
    AudioPlayUser::Instance()->EndAudioPlay(AudioPlayUser::USER_DOORBELL_CALL_E);

    
    if (bTimeout)
    {
        PlayDoorbellNoAnswer();
    }

    DEBUG("ok, bTimeout = %d", bTimeout);
}



bool DoorbellManage::PlayDoorbellCall()
{
    
    int s32Ret = AudioPlayUser::Instance()->ApplyAudioPlay(AudioPlayUser::USER_DOORBELL_CALL_E);
    if (-1 == s32Ret)
    {
        CDEBUG(DBG_COLOR_RED, "ApplyAudioPlay failed");
        return false;
    }

    const IpcSysJsonPara::DoorLockParam_t *pstDoorLock = NULL;
    GetStructPtrM(pstDoorLock, IpcSysJsonPara::DoorLockParam_t, IpcSysJsonPara::TYPE_DOORLOCK);

    
    if (s32Ret == 1)
    {
        
        {
            const IpcSysJsonPara::VolumeParam_t *pstVolumeParam = NULL;
            GetStructPtrM(pstVolumeParam, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);

            SdkCp::AudioOutParam_S stParam{};
            stParam.u8Volume = pstVolumeParam->LineOutVolume * 10;
            SdkCp::SetParam(0, SdkCp::AUDIO_OUT_PARAM_E, &stParam, true);
        }

        SdkCp::AudioPlayParam_S stAudioParam{};
        stAudioParam.ePlayMode = SdkCp::LOOP_PLAY_E;
        if (false == MediaManage::Instance()->PlayAudioFile("/mnt/doorbell_wav/calling.pcm", stAudioParam, -1, 16000))
        {
            CDEBUG(DBG_COLOR_RED, "PlayAudioFile failed");
            AudioPlayUser::Instance()->EndAudioPlay(AudioPlayUser::USER_DOORBELL_CALL_E);
            return false;
        }

        
        unsigned int u32Msec = 1000 * pstDoorLock->RingTime;
        m_s32CallTimerId = TimerPool::singleShot(u32Msec, std::bind(&DoorbellManage::StopDoorbellCall, this, true));

        DEBUG("m_s32CallTimerId = %d, u32Msec = %d", m_s32CallTimerId, u32Msec);
    }

    
    if (pstDoorLock->LEDType != 2)
    {
        Doorbell::IndicatorLight::Instance()->Ctrl(Doorbell::IndicatorLight::MARQUEE_MODE_E, Doorbell::IndicatorLight::BLUE_E);
    }

    return true;
}


void DoorbellManage::StopDoorbellNoAnswer()
{
    if (AudioPlayUser::USER_DOORBELL_NO_ANSWER_E != AudioPlayUser::Instance()->GetAudioPlayUser())
    {
        CDEBUG(DBG_COLOR_RED, "USER_DOORBELL_NO_ANSWER_E is not working");
        return;
    }

    
    if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        SpeakerManage::Instance()->Control(false);
    }

    SdkCp::StopAudioPlay();

    
    AudioPlayUser::Instance()->EndAudioPlay(AudioPlayUser::USER_DOORBELL_NO_ANSWER_E);

    DEBUG("ok");
}



bool DoorbellManage::PlayDoorbellNoAnswer()
{
    
    if (1 != AudioPlayUser::Instance()->ApplyAudioPlay(AudioPlayUser::USER_DOORBELL_NO_ANSWER_E))
    {
        CDEBUG(DBG_COLOR_RED, "ApplyAudioPlay failed");
        return false;
    }

    
    {
        const IpcSysJsonPara::VolumeParam_t *pstVolumeParam = NULL;
        GetStructPtrM(pstVolumeParam, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);

        SdkCp::AudioOutParam_S stParam{};
        stParam.u8Volume = pstVolumeParam->LineOutVolume * 10;
        SdkCp::SetParam(0, SdkCp::AUDIO_OUT_PARAM_E, &stParam, true);
    }

    SdkCp::AudioPlayParam_S stAudioParam{};
    stAudioParam.ePlayMode = SdkCp::SINGLE_PLAY_E;
    stAudioParam.fPlayEndCb = std::bind(&DoorbellManage::StopDoorbellNoAnswer, this);

    if (false == MediaManage::Instance()->PlayAudioFile("/mnt/doorbell_wav/no_answer.pcm", stAudioParam, -1, 16000))
    {
        CDEBUG(DBG_COLOR_RED, "PlayAudioFile failed");
        AudioPlayUser::Instance()->EndAudioPlay(AudioPlayUser::USER_DOORBELL_NO_ANSWER_E);
        return false;
    }

    DEBUG("ok");
    return true;
}
