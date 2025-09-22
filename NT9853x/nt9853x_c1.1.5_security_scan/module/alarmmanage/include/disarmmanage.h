#ifndef __DISARM_MANAGE_H__
#define __DISARM_MANAGE_H__

#include "rslock.h"

class DisarmManage
{
public:
    struct DisarmParam_S
    {
        char s8Mode; 

        
        union
        {
            
            struct
            {
                bool bEnable;             
                bool bSiren;              
                bool bAlarmLight;         
                bool bEnforcerLight;      
                bool bMobilePush;         
                bool bEmail;              
                char s8AlarmOutBit;       
                char s8PrivacyModeChnBit; 
            } stIpcDisarm;

            
            struct
            {
                bool bEnable;           
                bool bAlarmOut;         
                bool bEmail;            
                bool bEventPush;        
                bool bMobilePush;       
                char s8Schedule[7][48]; 
            } st824NvrDisarm;

            
            struct
            {
                bool bEnable;        
                bool bSiren;         
                bool bAlarmLight;    
                bool bEnforcerLight; 
                bool bAlarmOut;      
                bool bMobilePush;    
            } stCloudNvrDisarm;
        } ModeParam;
    };

    static DisarmManage *Instance()
    {
        static DisarmManage obj;
        return &obj;
    }

    void Init();
    void SwitchToIpcDisarm();
    void SetDisarmParam(const DisarmParam_S &stParam);

    bool CheckNvrDisarm();
    bool CheckSiren();
    bool CheckAlarmLight();
    bool CheckEnforcerLight();
    bool CheckAlarmOut(char s8Index);
    bool CheckMobilePush();
    bool CheckEventPush();
    bool CheckEmail();
    bool CheckPrivacyMode(char s8Chn);

private:
    RsMuteLock m_DisarmParamLock{};  
    DisarmParam_S m_stDisarmParam{}; 
};

#endif
