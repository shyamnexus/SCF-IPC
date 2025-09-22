#include "anti_tamper.h"
#include "base_gpio.h"
#include "json_param_manage.h"
#include <sys/prctl.h>

using namespace Doorbell;


void AntiTamper::CheckThread()
{
    unsigned char u8Count = 0;
    unsigned int u32Value = 0;
    prctl(PR_SET_NAME, (unsigned long)"AntiTamperCheckThread", 0, 0, 0);

    while (m_bCheckThreadRun)
    {
        gpio::Instance()->GetBit(m_stGpio.s32Group, m_stGpio.s32Bit, u32Value);

        if (u32Value)
        {
            if (u8Count++ >= 5)
            {
            }
        }
        else
        {
            u8Count = 0;
        }

        usleep(100000);
    }
}


void AntiTamper::UpdateParam()
{
    const IpcSysJsonPara::DoorLockParam_t *pstDoorLock = NULL;
    GetStructPtrM(pstDoorLock, IpcSysJsonPara::DoorLockParam_t, IpcSysJsonPara::TYPE_DOORLOCK);

    if (pstDoorLock && pstDoorLock->TamperDetectSwitch)
    {
        m_bCheckThreadRun = true;

        if (false == m_CheckThreadObj.joinable())
            m_CheckThreadObj = std::thread(&AntiTamper::CheckThread, this);
    }
    else
    {
        m_bCheckThreadRun = false;

        if (m_CheckThreadObj.joinable())
            m_CheckThreadObj.join();
    }

    DEBUG("m_bCheckThreadRun = %d", m_bCheckThreadRun);
}


void AntiTamper::Init()
{
#if defined(__PLATFORM_NT9853X__)
    m_stGpio = {1, 22};
#endif

    if ((m_stGpio.s32Group == -1) || (m_stGpio.s32Bit == -1))
        return;

    gpio::Instance()->Init();
    gpio::Instance()->SetDir(m_stGpio.s32Group, m_stGpio.s32Bit, e_gpio_input);

    UpdateParam();

    DEBUG("ok");
}
