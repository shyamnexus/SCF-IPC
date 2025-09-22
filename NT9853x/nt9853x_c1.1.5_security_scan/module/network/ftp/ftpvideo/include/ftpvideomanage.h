#ifndef __FTPVIDEO_MANAGE_H__
#define __FTPVIDEO_MANAGE_H__

#include "commondef.h"

class FtpVideoManage
{
public:
    static FtpVideoManage *Instance()
    {
        static FtpVideoManage obj;
        return &obj;
    }

    void StartFtpVideo(unsigned char u8AlarmSeq, AlarmType_E eAlarmType, unsigned int u32LinkChnBit);
    void StopFtpVideo(unsigned char u8AlarmSeq, AlarmType_E eAlarmType);

private:
    FtpVideoManage();
    ~FtpVideoManage();

    pthread_mutex_t m_ControlLock[MAX_CHN_NUM];              
    unsigned char m_u8StreamType[MAX_CHN_NUM]{};             
    unsigned char m_u8AlarmSeqBit[MAX_CHN_NUM][ALARM_MAX]{}; 
                                                             
};

#endif