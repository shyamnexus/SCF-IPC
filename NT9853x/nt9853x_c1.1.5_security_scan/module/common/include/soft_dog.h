#pragma once

#include "commondef.h"
#include <thread>
#include <map>

class SoftDog
{
public:
    enum SoftDogType_E
    {
        IRCUT_E,
        WRITEBUFFER_MAIN_E,
        WRITEBUFFER_SUB_E,
    };

    static SoftDog *Instance()
    {
        static SoftDog obj;
        return &obj;
    }

    void Init();
    void DeInit();
    void Feed(SoftDogType_E eType, int s32Chn = 0);

private:
    void Thread();

    bool m_bThreadRun{};                                                   
    std::thread m_ThreadObj{};                                             
    std::map<SoftDogType_E, unsigned int> m_mapLastFeedSec[MAX_CHN_NUM]{}; 
};
