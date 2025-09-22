#ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_

#ifndef __VOICEBROADCAST_H__
#define __VOICEBROADCAST_H__

#include <string>

class VoiceBroadcastManage
{
public:
    enum VoiceBroadcast_Type_E
    {
        VBT_PLEASE_CONFIGURE_WIFI,  
        VBT_WIFI_CONNECTING,        
        VBT_CONFIGURE_WIFI_SUCCESS, 
        VBT_CONFIGURE_WIFI_FAILED,  
        
        VBT_RESET,                  
        VBT_WIFI_CONNECT_SUCCESS,   
        VBT_UPGRADE,                
    };

    static VoiceBroadcastManage *Instance() { static VoiceBroadcastManage obj; return &obj; }

    bool StartBroadcast(unsigned char u8VoiceType, bool bWaitEnd = false);
    //void ConfigVolume(bool bWork);
    void BroadcastEnd();
	bool GetBroadcastStatus(){return m_bBroadcastWork;};
private:
    VoiceBroadcastManage() : m_bBroadcastWork(false) {}
    ~VoiceBroadcastManage() {}
    void BroadcastEndCb();

    bool m_bBroadcastWork;
    std::string m_strBroadcastFilePath;
};

#endif
#endif
