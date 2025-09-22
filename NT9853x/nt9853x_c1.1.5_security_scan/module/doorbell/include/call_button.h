#ifndef __CALL_BUTTON_H__
#define __CALL_BUTTON_H__

#include <thread>

namespace Doorbell
{
    
    class CallButton
    {
    public:
        static CallButton *Instance()
        {
            static CallButton obj;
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
};

#endif
