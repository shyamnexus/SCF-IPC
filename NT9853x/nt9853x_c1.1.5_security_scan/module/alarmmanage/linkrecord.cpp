#include "linkrecord.h"
#include "recordmanage.h"
#include "NewEventAlarm.h"
#include "systimemanage.h"
#include "json_param_manage.h"
#include "recordthread.h"

LinkRecord::LinkRecord()
{
    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        pthread_mutex_init(&m_LinkInfoLock[s32Chn], NULL);
        pthread_mutex_init(&m_SupplyNetBreakRecLock[s32Chn], NULL);
    }

    pthread_mutex_init(&m_HddCanRecLock, NULL);

    m_bHddCanRec = true;
    m_bThreadRun = false;
}

LinkRecord::~LinkRecord()
{
    if (m_bThreadRun)
    {
        m_bThreadRun = false;
        m_ManageThread.join();
    }

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        pthread_mutex_destroy(&m_LinkInfoLock[s32Chn]);
        pthread_mutex_destroy(&m_SupplyNetBreakRecLock[s32Chn]);
    }

    pthread_mutex_destroy(&m_HddCanRecLock);
}


void LinkRecord::Init()
{
    if (pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
    {
        m_bThreadRun = true;
        m_ManageThread = std::thread(&LinkRecord::ManageThread, this);
    }

    DEBUG("m_bThreadRun = %d", m_bThreadRun);
}



void LinkRecord::SetHddCanRec(bool bCanRec)
{
    pthread_mutex_lock(&m_HddCanRecLock);
    m_bHddCanRec = bCanRec;
    pthread_mutex_unlock(&m_HddCanRecLock);

    CDEBUG(DBG_COLOR_YELLOW, "m_bHddCanRec = %d", m_bHddCanRec);
}
 bool LinkRecord::GetChnHasAlarmRec(unsigned char u8RecChn, AlarmType_E eAlarmType)
{
    bool bRec = false;

    pthread_mutex_lock(&m_LinkInfoLock[u8RecChn]);

    if (eAlarmType == ALARM_INT_MANAGE)
    {
        for (auto it = m_mapLinkInfo[u8RecChn].begin(); it != m_mapLinkInfo[u8RecChn].end(); it++)
        {
            if (it->second.bIntRec)
            {
                bRec = true;
                break;
            }
        }
    }
    else if (m_mapLinkInfo[u8RecChn].end() != m_mapLinkInfo[u8RecChn].find(eAlarmType))
    {
        bRec = true;
    }

    pthread_mutex_unlock(&m_LinkInfoLock[u8RecChn]);

    return bRec;
}
 void LinkRecord::SetSupplyNetBreakRec(int s32Chn, bool bEnable)
{
    pthread_mutex_lock(&m_SupplyNetBreakRecLock[s32Chn]);
    m_bSupplyNetBreakRec[s32Chn] = bEnable;
    pthread_mutex_unlock(&m_SupplyNetBreakRecLock[s32Chn]);
}
 void LinkRecord::WriteRecAlarmList(unsigned char u8RecChn, bool bRecState, unsigned int u32RecordAlarmType)
{
    ALARM_INFO_S stAlarmInfo{};
    stAlarmInfo.AlarmType = RECORDSTATUS_ALARM_E;
    stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
    stAlarmInfo.RecordStatusAlarm.RecordStatus = bRecState;
    stAlarmInfo.RecordStatusAlarm.ChannelNum = (1 << u8RecChn);
    stAlarmInfo.RecordStatusAlarm.RecordAlarmType = u32RecordAlarmType;
    newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
}
 void LinkRecord::LinkRec(unsigned char u8AlarmSeq, AlarmType_E eAlarmType, unsigned long long u64RecType,
                         LinkState_E eLinkState, bool bIntRec, unsigned int u32AlarmListStartType,
                         unsigned int u32AlarmListEndType, std::map<int, int> mapLinkChnDelay)
{
    if (pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
    {
        
        pthread_mutex_lock(&m_HddCanRecLock);
        if (m_bHddCanRec == false)
        {
            pthread_mutex_unlock(&m_HddCanRecLock);
            return;
        }
        pthread_mutex_unlock(&m_HddCanRecLock);

        unsigned long long u64CurMsec = SysTimeManage::GetClockMonotonicMsec();

        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
            auto iter = mapLinkChnDelay.find(s32Chn);

            pthread_mutex_lock(&m_LinkInfoLock[s32Chn]);

            
            if ((m_mapLinkInfo[s32Chn].end() == m_mapLinkInfo[s32Chn].find(eAlarmType)) ||
                (m_mapLinkInfo[s32Chn][eAlarmType].mapRecInfo.end() == m_mapLinkInfo[s32Chn][eAlarmType].mapRecInfo.find(u8AlarmSeq)))
            {
                
                if ((eLinkState == ALARM_START_LINK_E) && (iter != mapLinkChnDelay.end()))
                {
                    WriteRecAlarmList(s32Chn, true, u32AlarmListStartType);

                    m_mapLinkInfo[s32Chn][eAlarmType].bIntRec = bIntRec;
                    m_mapLinkInfo[s32Chn][eAlarmType].u32AlarmListStartType = u32AlarmListStartType;
                    m_mapLinkInfo[s32Chn][eAlarmType].u32AlarmListEndType = u32AlarmListEndType;
                    m_mapLinkInfo[s32Chn][eAlarmType].mapRecInfo[u8AlarmSeq].u64RecEndMsec = u64CurMsec + ((unsigned long long)iter->second * 1000ULL);
                    m_mapLinkInfo[s32Chn][eAlarmType].mapRecInfo[u8AlarmSeq].u64RecType = u64RecType;
                }
            }
            else
            {
                
                
                
                if ((iter == mapLinkChnDelay.end()) || (eLinkState == ALARM_RELEASE_LINK_E))
                {
                    m_mapLinkInfo[s32Chn][eAlarmType].mapRecInfo[u8AlarmSeq].u64RecEndMsec = 0;
                }
                else if (iter != mapLinkChnDelay.end())
                {
                    
                    m_mapLinkInfo[s32Chn][eAlarmType].bIntRec = bIntRec;
                    m_mapLinkInfo[s32Chn][eAlarmType].u32AlarmListStartType = u32AlarmListStartType;
                    m_mapLinkInfo[s32Chn][eAlarmType].u32AlarmListEndType = u32AlarmListEndType;
                    m_mapLinkInfo[s32Chn][eAlarmType].mapRecInfo[u8AlarmSeq].u64RecEndMsec = u64CurMsec + ((unsigned long long)iter->second * 1000ULL);
                    m_mapLinkInfo[s32Chn][eAlarmType].mapRecInfo[u8AlarmSeq].u64RecType = u64RecType;
                }
            }

            pthread_mutex_unlock(&m_LinkInfoLock[s32Chn]);
        }
    }
}
 void LinkRecord::LinkRecAlarmList(unsigned char u8AlarmSeq, AlarmType_E eAlarmType)
{
    unsigned long long u64CurMsec = SysTimeManage::GetClockMonotonicMsec();

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        pthread_mutex_lock(&m_LinkInfoLock[s32Chn]);

        if (eAlarmType == ALARM_INT_MANAGE)
        {
            
            
            for (auto iter_type = m_mapLinkInfo[s32Chn].begin();
                 iter_type != m_mapLinkInfo[s32Chn].end();
                 iter_type++)
            {
                if (iter_type->second.bIntRec)
                {
                    auto iter_seq = iter_type->second.mapRecInfo.find(u8AlarmSeq);
                    if ((iter_seq != iter_type->second.mapRecInfo.end()) &&
                        (iter_seq->second.u64RecEndMsec > u64CurMsec))
                    {
                        WriteRecAlarmList(s32Chn, true, iter_type->second.u32AlarmListStartType);
                        break;
                    }
                }
            }
        }
        else
        {
            
            auto iter_type = m_mapLinkInfo[s32Chn].find(eAlarmType);
            if (iter_type != m_mapLinkInfo[s32Chn].end())
            {
                auto iter_seq = iter_type->second.mapRecInfo.find(u8AlarmSeq);
                if ((iter_seq != iter_type->second.mapRecInfo.end()) &&
                    (iter_seq->second.u64RecEndMsec > u64CurMsec))
                {
                    WriteRecAlarmList(s32Chn, true, iter_type->second.u32AlarmListStartType);
                }
            }
        }

        pthread_mutex_unlock(&m_LinkInfoLock[s32Chn]);
    }
}

void LinkRecord::ManageThread()
{
    prctl(PR_SET_NAME, (unsigned long)"LinkRecManageThread", 0, 0, 0);

    unsigned long long u64RecType[MAX_CHN_NUM]{};
    unsigned long long u64CurMsec = 0;
    bool bHddCanRec = false;
    std::map<AlarmType_E, AlarmInfo_S> mapLinkInfo[MAX_CHN_NUM]{};

    while (m_bThreadRun)
    {
        u64CurMsec = SysTimeManage::GetClockMonotonicMsec();

        
        pthread_mutex_lock(&m_HddCanRecLock);
        bHddCanRec = m_bHddCanRec;
        pthread_mutex_unlock(&m_HddCanRecLock);

        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
            u64RecType[s32Chn] = 0;

            
            pthread_mutex_lock(&m_LinkInfoLock[s32Chn]);
            mapLinkInfo[s32Chn] = m_mapLinkInfo[s32Chn];
            pthread_mutex_unlock(&m_LinkInfoLock[s32Chn]);

            if (bHddCanRec)
            {
                
                for (auto iter1 = mapLinkInfo[s32Chn].begin();
                     iter1 != mapLinkInfo[s32Chn].end();
                     iter1++)
                {
                    
                    for (auto iter2 = iter1->second.mapRecInfo.begin();
                         iter2 != iter1->second.mapRecInfo.end();
                         iter2++)
                    {
                        if (u64CurMsec >= iter2->second.u64RecEndMsec)
                        {
                            
                            pthread_mutex_lock(&m_LinkInfoLock[s32Chn]);
                            m_mapLinkInfo[s32Chn][iter1->first].mapRecInfo.erase(iter2->first);
                            pthread_mutex_unlock(&m_LinkInfoLock[s32Chn]);
                        }
                        else
                        {
                            
                            u64RecType[s32Chn] |= iter2->second.u64RecType;
                        }
                    }

                    
                    pthread_mutex_lock(&m_LinkInfoLock[s32Chn]);
                    if (m_mapLinkInfo[s32Chn][iter1->first].mapRecInfo.empty())
                    {
                        m_mapLinkInfo[s32Chn].erase(iter1->first);

                        
                        
                        if (iter1->second.bIntRec)
                        {
                            bool bHaveIntRec = false;

                            for (auto it = m_mapLinkInfo[s32Chn].begin(); it != m_mapLinkInfo[s32Chn].end(); it++)
                            {
                                if (it->second.bIntRec)
                                {
                                    bHaveIntRec = true;
                                    break;
                                }
                            }

                            if (bHaveIntRec == false)
                            {
                                WriteRecAlarmList(s32Chn, false, iter1->second.u32AlarmListEndType);
                            }
                        }
                        else
                        {
                            WriteRecAlarmList(s32Chn, false, iter1->second.u32AlarmListEndType);
                        }
                    }
                    pthread_mutex_unlock(&m_LinkInfoLock[s32Chn]);
                }
            }
            else
            {
                
                
                pthread_mutex_lock(&m_LinkInfoLock[s32Chn]);
                m_mapLinkInfo[s32Chn].clear();
                pthread_mutex_unlock(&m_LinkInfoLock[s32Chn]);

                bool bWriteInt = false;

                for (auto iter1 = mapLinkInfo[s32Chn].begin();
                     iter1 != mapLinkInfo[s32Chn].end();
                     iter1++)
                {
                    if (iter1->second.bIntRec == false)
                    {
                        WriteRecAlarmList(s32Chn, false, iter1->second.u32AlarmListEndType);
                    }
                    else if (bWriteInt == false)
                    {
                        WriteRecAlarmList(s32Chn, false, iter1->second.u32AlarmListEndType);
                        bWriteInt = true;
                    }
                }
            }

            
            pthread_mutex_lock(&m_SupplyNetBreakRecLock[s32Chn]);
            if (m_bSupplyNetBreakRec[s32Chn])
            {
                u64RecType[s32Chn] |= REC_ANR;
            }
            pthread_mutex_unlock(&m_SupplyNetBreakRecLock[s32Chn]);
        }

        CRecordManage::Instance()->ProcessAlarmEventRecord(u64RecType);

        usleep(10000);
    }
}
