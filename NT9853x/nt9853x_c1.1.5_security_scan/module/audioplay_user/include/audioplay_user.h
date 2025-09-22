#ifndef __AUDIOPLAY_USER_H__
#define __AUDIOPLAY_USER_H__

#include <mutex>

class AudioPlayUser
{
public:
    
    enum AudioPlayUser_E
    {
        NO_USER_E = 0,                 
        USER_DUALTALK_E = 1,           
        USER_VOICE_PROMPTS_E = 2,      
        USER_SIREN_ALARM_E = 3,        
        USER_POWER_ON_PROMPT_E = 4,    
        USER_UPGRADE_PROMPT_E = 5,     
        USER_DOORBELL_CALL_E = 6,      
        USER_DOORBELL_NO_ANSWER_E = 7, 
    };

    static AudioPlayUser *Instance()
    {
        static AudioPlayUser obj;
        return &obj;
    }

    AudioPlayUser_E GetAudioPlayUser();
    void EndAudioPlay(AudioPlayUser_E eUser);
    int ApplyAudioPlay(AudioPlayUser_E eUser);

private:
    void TakeOver(AudioPlayUser_E eDeprivedUser);

    std::mutex m_AudioPlayUserLock{};   
    AudioPlayUser_E m_eAudioPlayUser{}; 
};

#endif
