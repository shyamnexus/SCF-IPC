#ifndef __ANTI_TAMPER_H__
#define __ANTI_TAMPER_H__

#include <thread>

namespace Doorbell
{
    
    class AntiTamper
    {
    public:
        static AntiTamper *Instance()
        {
            static AntiTamper obj;
            return &obj;
        }

        void Init();
        void UpdateParam();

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
