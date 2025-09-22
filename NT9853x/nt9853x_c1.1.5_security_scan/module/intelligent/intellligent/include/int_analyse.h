#pragma once
#ifdef _SUPPORT_INT_V3_

#include "commondef.h"
#include <rs_buffer/rs_buffer.h>
#include <list>
#include <thread>
#include "pub_intelligent.h"

class CIntAnalyse
{
public:
    static CIntAnalyse *Instance()
    {
        static CIntAnalyse obj;
        return &obj;
    }

    void Init();
    void StreamMsgReport(const unsigned char u8Chn, const int s32ReportType, const void *pData, const int s32DataSize);

private:
    struct ReadIntMsgReport
    {
        ReadIntMsgReport(unsigned char u8Chn);
        void ReadDataCb(unsigned char u8Chn, const rs_buffer::weak_buffer &wb);

        std::mutex Lock;                               
        std::list<rs_buffer::shared_buffer> lstIntMsg; 
        unsigned long long u64TotalCacheSize;          
    };

    void HeartBeatThread();
    void AnalyseMsgThread(unsigned char u8Chn);

    unsigned char AnalysePicType(unsigned char u8Type, unsigned char u8Func);
    void AnalyseAiSnapData(const void *data, size_t size, int chn);
    void AnalyseAiCcData(const void *data, size_t size, int chn);
    void AnalyseAiHmData(const void *data, size_t size, int chn);

    std::mutex m_MsgReportLock[MAX_CHN_NUM];           
    unsigned int m_u32MsgReportFrameNo[MAX_CHN_NUM]{}; 

    bool m_bHeartBeatThreadRun{};       
    std::thread m_HeartBeatThreadObj{}; 

    bool m_bAnalyseMsgThreadRun[MAX_CHN_NUM]{};       
    std::thread m_AnalyseMsgThreadObj[MAX_CHN_NUM]{}; 

    bool m_bInit{}; 
};

#endif
