#ifndef __LINKRECORD_H__
#define __LINKRECORD_H__

#include "commondef.h"
#include <thread>
#include <map>

class LinkRecord
{
public:
    
    enum LinkState_E
    {
        ALARM_START_LINK_E,   
        ALARM_STOP_LINK_E,    
        ALARM_END_LINK_E,     
        ALARM_RELEASE_LINK_E, 
    };

    static LinkRecord *Instance()
    {
        static LinkRecord obj;
        return &obj;
    }

    void Init();
    void SetHddCanRec(bool bCanRec);
    bool GetChnHasAlarmRec(unsigned char u8RecChn, AlarmType_E eAlarmType);
    void LinkRec(unsigned char u8AlarmSeq, AlarmType_E eAlarmType, unsigned long long u64RecType, LinkState_E eLinkState, bool bIntRec,
                 unsigned int u32AlarmListStartType, unsigned int u32AlarmListEndType, std::map<int, int> mapLinkChnDelay);
    void LinkRecAlarmList(unsigned char u8AlarmSeq, AlarmType_E eAlarmType);
    void SetSupplyNetBreakRec(int s32Chn, bool bEnable);

private:
    
    struct RecInfo_S
    {
        unsigned long long u64RecEndMsec; 
        unsigned long long u64RecType;    
    };

    
    struct AlarmInfo_S
    {
        bool bIntRec;                                  
        unsigned int u32AlarmListStartType;            
        unsigned int u32AlarmListEndType;              
        std::map<unsigned char, RecInfo_S> mapRecInfo; 
                                                       
    };

    LinkRecord();
    ~LinkRecord();

    void ManageThread();
    void WriteRecAlarmList(unsigned char u8RecChn, bool bRecState, unsigned int u32RecordAlarmType);

    
    pthread_mutex_t m_LinkInfoLock[MAX_CHN_NUM];
    std::map<AlarmType_E, AlarmInfo_S> m_mapLinkInfo[MAX_CHN_NUM]{}; 

    bool m_bThreadRun;          
    std::thread m_ManageThread; 

    pthread_mutex_t m_HddCanRecLock;
    bool m_bHddCanRec{}; 

    pthread_mutex_t m_SupplyNetBreakRecLock[MAX_CHN_NUM];
    bool m_bSupplyNetBreakRec[MAX_CHN_NUM]{}; 
};

#endif
