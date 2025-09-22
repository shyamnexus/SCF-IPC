#include "photoresistor.h"
#include "base_gpio.h"
#include "commondebug.h"



void Photoresistor::Init(unsigned int u32AdcValue)
{
    m_u32AdcValue = u32AdcValue;
	FILE *pfDocFd;

    if (m_u32AdcValue && (m_pAdc == NULL)) // ADC
    {
        pfDocFd = popen("cat /sys/bus/iio/devices/iio\\:device0/in_voltage1_raw", "r");
		m_pAdc = pfDocFd;
        if (m_pAdc == NULL)
        {
            CDEBUG(DBG_COLOR_RED, "popen failed");
        }
    }
    else if (m_u32AdcValue == 0) // GPIO
    {
#if defined(__PLATFORM_MTK_SSC327DE__)
        m_stHal = {61, 0};
#elif defined(__PLATFORM_MTK_SSC335X__)
        m_stHal = {80, 0};
#elif defined(__PLATFORM_MTK_SSC339G__)
        m_stHal = {25, 0};
#elif defined(__PLATFORM_NT9852X__)
#ifdef __RS_DOME__
        m_stHal = {1, 1};
#else
        m_stHal = {6, 1};
#endif
#endif

        if ((m_stHal.s32GpioGroup >= 0) && (m_stHal.s32GpioBit >= 0))
        {
            gpio::Instance()->Init();
            gpio::Instance()->SetDir(m_stHal.s32GpioGroup, m_stHal.s32GpioBit, e_gpio_input);
        }
    }
}



bool Photoresistor::CheckValue()
{
    unsigned int u32Value = 0;

    if (m_u32AdcValue && m_pAdc) // ADC
    {
        fscanf(m_pAdc, "%u", &u32Value);
        return (u32Value >= m_u32AdcValue) ? true : false;
    }
    else if ((m_u32AdcValue == 0) && (m_stHal.s32GpioGroup >= 0) && (m_stHal.s32GpioBit >= 0))
    {
        gpio::Instance()->GetBit(m_stHal.s32GpioGroup, m_stHal.s32GpioBit, u32Value);
        return u32Value ? true : false;
    }

    return true;
}
