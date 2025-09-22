#include "call_button.h"
#include "base_gpio.h"
#include "commondebug.h"
#include "doorbell_manage.h"
#include <sys/prctl.h>
#include <unistd.h>

using namespace Doorbell;


void CallButton::CheckThread()
{
    unsigned char u8Count = 0;
    unsigned int u32Value = 0;
    prctl(PR_SET_NAME, (unsigned long)"CallButtonCheckThread", 0, 0, 0);

    while (m_bCheckThreadRun)
    {
        gpio::Instance()->GetBit(m_stGpio.s32Group, m_stGpio.s32Bit, u32Value);

        if (u32Value == 0)
        {
            if (u8Count >= 3)
                DoorbellManage::Instance()->PlayDoorbellCall();
            else
                u8Count++;
        }
        else
        {
            u8Count = 0;
        }

        usleep(20000);
    }
}


void CallButton::Init()
{
#if defined(__PLATFORM_NT9853X__)
    m_stGpio = {1, 21};
#endif

    if ((m_stGpio.s32Group == -1) || (m_stGpio.s32Bit == -1))
        return;

    gpio::Instance()->Init();
    gpio::Instance()->SetDir(m_stGpio.s32Group, m_stGpio.s32Bit, e_gpio_input);

    m_bCheckThreadRun = true;
    if (false == m_CheckThreadObj.joinable())
        m_CheckThreadObj = std::thread(&CallButton::CheckThread, this);

    DEBUG("ok");
}
