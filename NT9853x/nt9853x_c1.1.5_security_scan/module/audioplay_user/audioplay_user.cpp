#include "audioplay_user.h"
#include "mediamanage.h"
#include "doorbell_manage.h"
#include "commondebug.h"
#include "lightsiren_manager.h"



AudioPlayUser::AudioPlayUser_E AudioPlayUser::GetAudioPlayUser()
{
    m_AudioPlayUserLock.lock();
    AudioPlayUser_E eUser = m_eAudioPlayUser;
    m_AudioPlayUserLock.unlock();

    return eUser;
}



void AudioPlayUser::EndAudioPlay(AudioPlayUser_E eUser)
{
    m_AudioPlayUserLock.lock();

    if (m_eAudioPlayUser == eUser)
    {
        m_eAudioPlayUser = NO_USER_E;
        DEBUG("eUser = %d", eUser);
    }

    m_AudioPlayUserLock.unlock();
}



void AudioPlayUser::TakeOver(AudioPlayUser_E eDeprivedUser)
{
    if (eDeprivedUser == USER_DUALTALK_E)
        MediaManage::Instance()->StopDualTalk();
    else if (eDeprivedUser == USER_VOICE_PROMPTS_E)
        MediaManage::Instance()->StopVoicePrompts();
    else if (eDeprivedUser == USER_SIREN_ALARM_E)
        LightSiren_Manager::Instance()->remote_config_siren(0, false);
    else if (eDeprivedUser == USER_POWER_ON_PROMPT_E)
        Doorbell::DoorbellManage::Instance()->StopPowerOnPrompt();
    else if (eDeprivedUser == USER_DOORBELL_CALL_E)
        Doorbell::DoorbellManage::Instance()->StopDoorbellCall(false);
    else if (eDeprivedUser == USER_DOORBELL_NO_ANSWER_E)
        Doorbell::DoorbellManage::Instance()->StopDoorbellNoAnswer();

    DEBUG("eDeprivedUser = %d", eDeprivedUser);
}
 int AudioPlayUser::ApplyAudioPlay(AudioPlayUser_E eUser)
{
    m_AudioPlayUserLock.lock();

    
    
    if (eUser == m_eAudioPlayUser)
    {
        CDEBUG(DBG_COLOR_YELLOW, "eUser = %d is using now", eUser);
        m_AudioPlayUserLock.unlock();
        return 0;
    }
    else if ((m_eAudioPlayUser != NO_USER_E) && (eUser != NO_USER_E))
    {
        bool bCanTakeOver = false;

        
        if (eUser == USER_DUALTALK_E)
        {
            bCanTakeOver = ((m_eAudioPlayUser == USER_UPGRADE_PROMPT_E) ||
                            (m_eAudioPlayUser == USER_DOORBELL_CALL_E))
                               ? false
                               : true;
        }
        else if (eUser == USER_SIREN_ALARM_E)
        {
            bCanTakeOver = ((m_eAudioPlayUser == USER_DUALTALK_E) ||
                            (m_eAudioPlayUser == USER_UPGRADE_PROMPT_E) ||
                            (m_eAudioPlayUser == USER_DOORBELL_CALL_E))
                               ? false
                               : true;
        }
        else if ((eUser == USER_VOICE_PROMPTS_E) || (eUser == USER_POWER_ON_PROMPT_E) ||
                 (eUser == USER_DOORBELL_NO_ANSWER_E))
        {
            bCanTakeOver = false;
        }
        else if (eUser == USER_UPGRADE_PROMPT_E)
            bCanTakeOver = true;
        else if (eUser == USER_DOORBELL_CALL_E)
            bCanTakeOver = (m_eAudioPlayUser == USER_UPGRADE_PROMPT_E) ? false : true;

        if (bCanTakeOver)
        {
            CDEBUG(DBG_COLOR_YELLOW, "eUser = %d will take over m_eAudioPlayUser = %d", eUser, m_eAudioPlayUser);

            m_AudioPlayUserLock.unlock();

            TakeOver(m_eAudioPlayUser);

            m_AudioPlayUserLock.lock();
            m_eAudioPlayUser = eUser;
            m_AudioPlayUserLock.unlock();
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "Priority not allowed, eUser = %d, m_eAudioPlayUser = %d", eUser, m_eAudioPlayUser);
            m_AudioPlayUserLock.unlock();
            return -1;
        }
    }
    else
    {
        m_eAudioPlayUser = eUser;
        m_AudioPlayUserLock.unlock();
    }

    DEBUG("eUser = %d", eUser);
    return 1;
}
