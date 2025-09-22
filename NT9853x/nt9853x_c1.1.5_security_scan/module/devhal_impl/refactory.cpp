#include "refactory.h"
#include "mainthread.h"
#include "base_gpio.h"


void ReFactory::CheckThread()
{
    unsigned char u8Count = 0;
    unsigned int u32Value = 0;
    prctl(PR_SET_NAME, (unsigned long)"ReFactoryCheckThread", 0, 0, 0);

    while (m_bCheckThreadRun)
    {
#ifdef __PLATFORM_NT9852X__
        IPC_HAL_DETECT_RESET_GetState(0, (int *)&u32Value);
#else
        gpio::Instance()->GetBit(m_stGpio.s32Group, m_stGpio.s32Bit, u32Value);
#endif

        if (u32Value == 0)
        {
            
            if (u8Count++ >= 3)
            {
                CDEBUG(DBG_COLOR_RED, "System will reset in 2 seconds ...");

#ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_
                VoiceBroadcastManage::Instance()->StartBroadcast(VoiceBroadcastManage::VBT_RESET, true);
#endif

                MainThread::Instance()->RestoreFactory();
                m_bCheckThreadRun = false;
            }
        }
        else
        {
            u8Count = 0;
        }

        sleep(1);
    }
}


void ReFactory::Init()
{
#ifdef __PLATFORM_NT9852X__
    IPC_HAL_DETECT_RESET_Open();
#else
#if defined(__PLATFORM_MTK_SSC327DE__) || defined(__PLATFORM_MTK_SSC335X__)
    m_stGpio = {66, 0};
#elif defined(__PLATFORM_MTK_SSC339G__)
    m_stGpio = {10, 0};
#elif defined(__PLATFORM_MTK_SSC369G__)
    m_stGpio = {120, 0};
#elif defined(__PLATFORM_MTK_SSC379G__)
    m_stGpio = {157, 0};
#elif defined(__PLATFORM_AX620__)
    m_stGpio = {2, 21};
#elif defined(__PLATFORM_NT9856X__)
    m_stGpio = {5, 11};
#elif defined(__PLATFORM_NT9853X__)
    m_stGpio = {1, 12};
#endif

    if ((m_stGpio.s32Group != -1) && (m_stGpio.s32Bit != -1))
    {
        gpio::Instance()->Init();
        gpio::Instance()->SetDir(m_stGpio.s32Group, m_stGpio.s32Bit, e_gpio_input);
    }
#endif

    if ((m_bCheckThreadRun == false) && (false == m_CheckThreadObj.joinable()))
    {
        m_bCheckThreadRun = true;
        m_CheckThreadObj = std::thread(&ReFactory::CheckThread, this);
        m_CheckThreadObj.detach();
    }

    DEBUG("ok");
}
