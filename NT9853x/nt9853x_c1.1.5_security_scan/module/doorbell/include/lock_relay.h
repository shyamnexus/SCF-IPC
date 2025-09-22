#ifndef __LOCK_RELAY_H__
#define __LOCK_RELAY_H__

#include <map>
#include <thread>

namespace Doorbell
{
    
    class LockRelay
    {
    public:
        static LockRelay *Instance()
        {
            static LockRelay obj;
            return &obj;
        }

        void Init();
        void OpenDoor();
        void CloseDoor();

    private:
        
        enum GpioType_E
        {
            CHECK_E = 0, 
            OPEN_E = 1,  
            CLOSE_E = 2, 
        };

        
        struct Gpio_S
        {
            unsigned int u32Group;
            unsigned int u32Bit;
        };

        void CheckThread();

        std::map<GpioType_E, Gpio_S> m_mapGpio{}; 
        bool m_bCheckThreadRun{};                 
        std::thread m_CheckThreadObj{};           
    };
};

#endif
