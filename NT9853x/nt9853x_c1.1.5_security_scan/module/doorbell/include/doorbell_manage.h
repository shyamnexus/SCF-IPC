#ifndef __DOORBELL_MANAGE_H__
#define __DOORBELL_MANAGE_H__

namespace Doorbell
{
    
    class DoorbellManage
    {
    public:
        static DoorbellManage *Instance()
        {
            static DoorbellManage obj;
            return &obj;
        }

        void StopPowerOnPrompt();
        bool PlayPowerOnPrompt();

        void StopDoorbellCall(bool bTimeout);
        bool PlayDoorbellCall();

        void StopDoorbellNoAnswer();
        bool PlayDoorbellNoAnswer();

    private:
        int m_s32CallTimerId{-1}; 
    };
};

#endif
