#include "speakermanage.h"
#include "devhal.h"
#include "json_param_manage.h"



void SpeakerManage::Control(bool bOpen)
{
    if (m_bEnable == false)
    {
        CDEBUG(DBG_COLOR_RED, "m_bEnable = %d", m_bEnable);
        return;
    }

    if (bOpen)
    {
        IPC_HAL_GPIO_SetBit(m_u32Group, m_u32Bit, m_bWorkValue ? 0 : 1);
    }
    else
    {
        IPC_HAL_GPIO_SetBit(m_u32Group, m_u32Bit, m_bWorkValue ? 1 : 0);
    }

    DEBUG("bOpen = %d", bOpen);
}

SpeakerManage::SpeakerManage()
{
#if defined(_SDK_SC339G_128M_)
    m_bWorkValue = false;
    m_u32Group = 9;
    m_u32Bit = 0;
#elif defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC338Q_64M_) || defined(_SDK_SC338Q_128M_)
    if (pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable)
    {
        m_bWorkValue = true;
        m_u32Group = 9;
        m_u32Bit = 0;
    }
    else
    {
        m_bWorkValue = true;
        m_u32Group = 15;
        m_u32Bit = 0;
    }
#elif defined(__PLATFORM_MTK_SSC379G__)
    m_bWorkValue = false;
    m_u32Group = 132;
    m_u32Bit = 0;
#elif defined(_SDK_SC327DE_128M_)
    m_bWorkValue = true;
    m_u32Group = 14;
    m_u32Bit = 0;
#elif defined(_SDK_SC335X_16M_)
    m_bWorkValue = true;
    m_u32Group = 15;
    m_u32Bit = 0;
#elif defined(__PLATFORM_NT9852X__)
    m_bWorkValue = true;
    m_u32Group = 4;
    m_u32Bit = 2;
#elif defined(__PLATFORM_NT9853X__)
    m_bWorkValue = false;
    m_u32Group = 3;
    m_u32Bit = 11;
#elif defined(__PLATFORM_AX620__)
    m_bWorkValue = false;
    m_u32Group = 2;
    m_u32Bit = 16;
#elif defined(__PLATFORM_NT9856X__)
    m_bWorkValue = false;
    m_u32Group = 2;
    m_u32Bit = 2;
#endif

    IPC_HAL_GPIO_Open();
    IPC_HAL_GPIO_SetDir(m_u32Group, m_u32Bit, 1);

    m_bEnable = true;
    DEBUG("m_bWorkValue = %u, m_u32Group = %u, m_u32Bit = %u", m_bWorkValue, m_u32Group, m_u32Bit);
}
