#include "ircut.h"
#include "base_gpio.h"
#include "commondebug.h"
#include <unistd.h>
 void IrCut::Init(bool bOneGpio, bool bOrder)
{
#if defined(__PLATFORM_MTK_SSC327DE__)
    m_mapGpio[0] = {-1, 78, 79};
#elif defined(__PLATFORM_MTK_SSC335X__)
    m_mapGpio[0] = {-1, 78, 0};
#elif defined(__PLATFORM_MTK_SSC339G__)
    m_mapGpio[0] = {-1, 23, 24};
#elif defined(__PLATFORM_MTK_SSC369G__)
    m_mapGpio[0] = {-1, 106, 105};
    m_mapGpio[1] = {-1, 109, 108};
    m_mapGpio[2] = {-1, 117, 123};
    m_mapGpio[3] = {-1, 112, 111};
#elif defined(__PLATFORM_MTK_SSC379G__)
    m_mapGpio[0] = {-1, 156, 150};
#elif defined(__PLATFORM_NT9852X__)
    m_mapGpio[0] = {1, 21, 22};
#elif defined(__PLATFORM_NT9853X__)
    m_mapGpio[0] = {3, 18, 19};
#elif defined(__PLATFORM_NT9856X__)
    m_mapGpio[0] = {4, 3, 4};
#endif

    gpio::Instance()->Init();
    m_bOneGpio = bOneGpio;
    m_bOrder = bOrder;

    for (const auto &pair : m_mapGpio)
    {
        if (pair.second.group == -1)
        {
            gpio::Instance()->SetDir(pair.second.bit1, 0, e_gpio_output);
            if (false == m_bOneGpio)
            {
                gpio::Instance()->SetDir(pair.second.bit2, 0, e_gpio_output);
            }
        }
        else
        {
            gpio::Instance()->SetDir(pair.second.group, pair.second.bit1, e_gpio_output);
            if (false == m_bOneGpio)
            {
                gpio::Instance()->SetDir(pair.second.group, pair.second.bit2, e_gpio_output);
            }
        }
    }

    DEBUG("bOneGpio = %d, bOrder = %d", bOneGpio, bOrder);
}

void IrCut::SetToDay(unsigned char u8Index)
{
    auto iter = m_mapGpio.find(u8Index);
    if (iter != m_mapGpio.end())
    {
        if (m_bOneGpio)
        {
            if (iter->second.group == -1)
            {
#ifdef __PLATFORM_MTK_SSC335X__
                gpio::Instance()->SetBit(iter->second.bit1, 0, m_bOrder ? e_gpio_high : e_gpio_low);
#else
                gpio::Instance()->SetBit(iter->second.bit1, 0, m_bOrder ? e_gpio_low : e_gpio_high);
#endif
            }
            else
            {
                gpio::Instance()->SetBit(iter->second.group, iter->second.bit1, m_bOrder ? e_gpio_low : e_gpio_high);
            }
        }
        else
        {
            if (iter->second.group == -1)
            {
                gpio::Instance()->SetBit(m_bOrder ? iter->second.bit2 : iter->second.bit1, 0, e_gpio_low);
                gpio::Instance()->SetBit(m_bOrder ? iter->second.bit1 : iter->second.bit2, 0, e_gpio_high);
                usleep(180000);
                gpio::Instance()->SetBit(m_bOrder ? iter->second.bit1 : iter->second.bit2, 0, e_gpio_low);
            }
            else
            {
                gpio::Instance()->SetBit(iter->second.group, m_bOrder ? iter->second.bit2 : iter->second.bit1, e_gpio_low);
                gpio::Instance()->SetBit(iter->second.group, m_bOrder ? iter->second.bit1 : iter->second.bit2, e_gpio_high);
                usleep(180000);
                gpio::Instance()->SetBit(iter->second.group, m_bOrder ? iter->second.bit1 : iter->second.bit2, e_gpio_low);
            }
        }
    }
}

void IrCut::SetToNight(unsigned char u8Index)
{
    auto iter = m_mapGpio.find(u8Index);
    if (iter != m_mapGpio.end())
    {
        if (m_bOneGpio)
        {
            if (iter->second.group == -1)
            {
#ifdef __PLATFORM_MTK_SSC335X__
                gpio::Instance()->SetBit(iter->second.bit1, 0, m_bOrder ? e_gpio_low : e_gpio_high);
#else
                gpio::Instance()->SetBit(iter->second.bit1, 0, m_bOrder ? e_gpio_high : e_gpio_low);
#endif
            }
            else
            {
                gpio::Instance()->SetBit(iter->second.group, iter->second.bit1, m_bOrder ? e_gpio_high : e_gpio_low);
            }
        }
        else
        {
            if (iter->second.group == -1)
            {
                gpio::Instance()->SetBit(m_bOrder ? iter->second.bit1 : iter->second.bit2, 0, e_gpio_low);
                gpio::Instance()->SetBit(m_bOrder ? iter->second.bit2 : iter->second.bit1, 0, e_gpio_high);
                usleep(180000);
                gpio::Instance()->SetBit(m_bOrder ? iter->second.bit2 : iter->second.bit1, 0, e_gpio_low);
            }
            else
            {
                gpio::Instance()->SetBit(iter->second.group, m_bOrder ? iter->second.bit1 : iter->second.bit2, e_gpio_low);
                gpio::Instance()->SetBit(iter->second.group, m_bOrder ? iter->second.bit2 : iter->second.bit1, e_gpio_high);
                usleep(180000);
                gpio::Instance()->SetBit(iter->second.group, m_bOrder ? iter->second.bit2 : iter->second.bit1, e_gpio_low);
            }
        }
    }
}
