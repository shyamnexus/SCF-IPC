#ifndef _LIMIT_COUNT_MANAGER_H_
#define _LIMIT_COUNT_MANAGER_H_

#include <string>
#include <map>
#include "commonthread.h"

class LimitCountManager
{
public:
    static LimitCountManager *Instance()
    {
        static LimitCountManager s_obj;
        return &s_obj;
    }

    bool CheckLogin();
    void AddLoginCount();
    void SubLoginCount();
    void SetSameClient();

    int AddStream(int s32Chn, int s32StreamType, std::string &sStreamId);
    void SubStream(std::string &sStreamId);

private:
    LimitCountManager();

    unsigned char m_u8LoginCount;                          
    unsigned int m_u32BandWidthCount;                      
    std::map<std::string, unsigned int> m_mapClientStream; 

    unsigned char m_u8MaxLoginNum;  
    unsigned char m_u8MaxStreamNum; 
    unsigned int m_u32MaxBandWidth; 

    bool m_bSameClientCtrl; 
    modCommon::Mutex m_lock;
};

#endif
