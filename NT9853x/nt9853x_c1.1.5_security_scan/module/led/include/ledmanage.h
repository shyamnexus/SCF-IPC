#ifdef _SUPPORT_DEVICE_LEDSTATUS_

#ifndef __LEDMANAGE_H__
#define __LEDMANAGE_H__

class LedManage
{
public:
    enum LedStatus_E
    {
        STARTING = 0,               
        AP_MODE,                    
        WIFI_CONNECTING,            
        WIFI_CONNECTED,             
        LED_SWITCH_OFF,             
        LED_SWITCH_OFF_TO_ON = 5,   
        DETERRENCE_MODE,            
        PREVIEW_OR_PLAYBACK,        
        NO_PREVIEW_AND_PLAYBACK,    
        CONNECT_BREAK,              
        UPGRADING = 10,             
    };
    
    static LedManage *Instance() { static LedManage obj; return &obj; }

    bool InitLedManage();
    unsigned int GetStatus() { return m_u32LedStatus; }
    void SetStatus(unsigned int u32Status);
    void SetAlarmDeterrenceStatus(bool bWork);

private:
    LedManage();
    ~LedManage() {}

    static void *LedWorkThread(void * pParam);
    void ConfigIgnoreMdAlarm(bool bIgnore);
    
    unsigned long m_WorkThreadId;
    unsigned int m_u32LedStatus;            
    unsigned int m_u32LedAfterOffStatus;    
    bool m_bAlarmDeterrenceWork;            
};

#endif
#endif

