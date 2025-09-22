#ifdef _SUPPORT_ZBAR_QRCODE_

#ifndef __QRCODE_DETECT_H__
#define __QRCODE_DETECT_H__
#include <thread>

class QrcodeDetect
{
public:
    static QrcodeDetect *Instance()
    {
        static QrcodeDetect obj;
        return &obj;
    }

    void Init();
    void DeInit();

private:
    void Thread();

    bool m_bThreadRun{};                                                   
    std::thread m_ThreadObj{};                                             
};

#endif
#endif
