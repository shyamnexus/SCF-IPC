#ifndef _CLOUDVIDEOMAKER_H_
#define _CLOUDVIDEOMAKER_H_
#include <string>
#include "commondef.h"

class CloudVideoMaker
{
public:
    static CloudVideoMaker *instance();
    void start();
    void waitForBlocked() const;
    std::string genFilePath(int ch);
    void StartCloudVideo(unsigned char u8AlarmSeq, AlarmType_E eAlarmType, unsigned int u32LinkChnBit);
    void StopCloudVideo(unsigned char u8AlarmSeq, AlarmType_E eAlarmType, unsigned int u32LinkChnBit);

private:
    static void *workThreadEntry(void *arg);
    void workThread();

    bool checkFreeSpace() const;
    bool checkSystemStatus() const;

    bool needRecord(int ch) const;
    bool checkInterval(int ch) const;

    void createVideo(int ch);
    int getRecordTime(int ch) const;

    CloudVideoMaker();
    ~CloudVideoMaker();

    unsigned long long mLastVideoBeginSec[MAX_CHN_NUM];
    bool mIsBlocked;
    static CloudVideoMaker *sInstance;
    unsigned int checkFreeSpaceTimes;

    mutable pthread_mutex_t m_AlarmSeqBitLock[MAX_CHN_NUM];
    unsigned char m_u8AlarmSeqBit[MAX_CHN_NUM][ALARM_MAX]{}; 
                                                             
};

#endif // _CLOUDVIDEOMAKER_H_
