#pragma once

#include <thread>

class ReFactory
{
public:
    static ReFactory *Instance()
    {
        static ReFactory obj;
        return &obj;
    }

    void Init();

private:
    void CheckThread();

    struct
    {
        int s32Group{-1};
        int s32Bit{-1};
    } m_stGpio; 

    bool m_bCheckThreadRun{};       
    std::thread m_CheckThreadObj{}; 
};
