#ifdef _SUPPORT_NFC_

#ifndef __NFC_MANAGE_H__
#define __NFC_MANAGE_H__

#include <thread>

class NfcManage
{
public:
    static NfcManage *Instance()
    {
        static NfcManage obj;
        return &obj;
    }

    void Init();
    void DeInit();
    unsigned int Read(unsigned char u8TimeOutSec = 10);

private:
    ~NfcManage()
    {
        DeInit();
    }

    void Thread();

    bool m_bThreadRun{};       
    std::thread m_ThreadObj{}; 
};

#endif
#endif
