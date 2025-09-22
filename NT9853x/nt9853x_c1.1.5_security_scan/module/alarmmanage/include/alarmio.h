#ifndef __ALARMIO_H__
#define __ALARMIO_H__

#include "commondef.h"
#include <map>
#include <thread>

class AlarmIO
{
public:
    
    enum LinkState_E
    {
        ALARM_START_LINK_E,   
        ALARM_STOP_LINK_E,    
        ALARM_END_LINK_E,     
        ALARM_RELEASE_LINK_E, 
    };

    static AlarmIO *Instance()
    {
        static AlarmIO obj;
        return &obj;
    }

    void Init();
    void RemoteCtrlOutput(int s32Index, bool bState, unsigned int u32WorkSec = 0, AlarmType_E eAlarmType = ALARM_MAX);
    bool GetCurInputAlarm(int s32Index = -1);
    bool GetCurOutputState(int s32Index = -1);
    void LinkAlarmOut(unsigned char u8AlarmSeq, AlarmType_E eAlarmType, LinkState_E eLinkState, std::map<int, int> mapLinkIndexDelay);

private:
    AlarmIO();
    ~AlarmIO();

    void ManageThread();
    void ProcessOutputOn(int s32Index);
    void ProcessOutputOff(int s32Index);

    bool m_bThreadRun;                             
    std::thread m_ManageThread;                    
    bool m_bCurInputAlarm[MAX_ALARMIO_GROUPNUM]{}; 
    pthread_mutex_t m_OutputInfoLock[MAX_ALARMIO_GROUPNUM];
    std::map<AlarmType_E, std::map<unsigned char, unsigned int>> m_mapOutputInfo[MAX_ALARMIO_GROUPNUM]{}; 
                                                                                                          
};

#endif
