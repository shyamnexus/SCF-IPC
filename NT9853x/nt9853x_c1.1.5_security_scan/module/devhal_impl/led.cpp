#include "led.h"
#include <sys/wait.h>
#include "base_gpio.h"
#include "rs_securec.h"
#include "commonfunc.h"
#include "cmder.h"

void SET_PWM_INIT(unsigned int number)
{
    char s8Cmd[64]{};
#ifdef __PLATFORM_MTK_SSC379G__
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cd /sys/class/pwm/pwmchip%d;echo 0 > export", number);
#else
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cd /sys/class/pwm/pwmchip0;echo %d > export", number);
#endif
    Cmder::system(s8Cmd);

    rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
#if defined(_SDK_SC327DE_128M_) || defined(__PLATFORM_MTK_SSC339G__) || \
    defined(_SDK_SC335X_128M_) || defined(_SDK_SC335X_16M_) || defined(__PLATFORM_MTK_SSC369G__)
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cd /sys/class/pwm/pwmchip0/pwm%d;echo 20000 > period", number);
#elif defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9856X__)
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cd /sys/class/pwm/pwmchip0/pwm%d;echo 1000 > period", number);
#elif defined(__PLATFORM_AX620__)
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cd /sys/class/pwm/pwmchip0/pwm%d;echo 40000 > period", number);
#elif defined(__PLATFORM_MTK_SSC379G__)
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cd /sys/class/pwm/pwmchip%d/pwm0;echo 20000 > period", number);
#else
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cd /sys/class/pwm/pwmchip0/pwm%d;echo 50000 > period", number);
#endif
    Cmder::system(s8Cmd);
}

void PWM_Open(unsigned int number)
{
    char s8Cmd[64] = {0};
#ifdef __PLATFORM_MTK_SSC379G__
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cd /sys/class/pwm/pwmchip%d/pwm0;echo 1 > enable", number);
#else
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cd /sys/class/pwm/pwmchip0/pwm%d;echo 1 > enable", number);
#endif
    Cmder::system(s8Cmd);
}

void SET_PWM_DUTY(unsigned int number, unsigned int duty)
{
    char s8Cmd[64]{};
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9856X__)
    int i = (duty == 0) ? 0 : (int)(duty * 9) + 61;
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cd /sys/class/pwm/pwmchip0/pwm%d;echo %d > duty_cycle", number, i);
    Cmder::system(s8Cmd);
    rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cd /sys/class/pwm/pwmchip0/pwm%d;echo 1 > reload ", number);
#elif defined(__PLATFORM_AX620__)
    int i = 0;
    if (duty > 0 && duty < 6)
    {
        i = (duty - 1) * 300 + 300;
    }
    else if (duty >= 6)
    {
        i = duty * 400;
    }

    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cd /sys/class/pwm/pwmchip0/pwm%d;echo %d > duty_cycle", number, i);
#elif defined(_SDK_SC379G_128M_)
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cd /sys/class/pwm/pwmchip%d/pwm0;echo %d > duty_cycle", number, duty);
#elif defined(_SDK_SC327DE_128M_) || defined(_SDK_SC339G_128M_) || defined(_SDK_SC369G_128M_)
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cd /sys/class/pwm/pwmchip0/pwm%d;echo %d > duty_cycle",
                 number, (duty == 0) ? 0 : (int)RangeMap(duty, 1, 100, 10, 100));
#elif defined(__PLATFORM_NT9853X__)
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cd /sys/class/pwm/pwmchip0/pwm%d;echo %d > duty_cycle",
                 number, (duty == 0) ? 0 : (int)(RangeMap(duty, 1, 100, 5, 100) * 200));
    Cmder::system(s8Cmd);
    rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cd /sys/class/pwm/pwmchip0/pwm%d;echo 1 > reload ", number);
#else
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cd /sys/class/pwm/pwmchip0/pwm%d;echo %d > duty_cycle", number, duty);
#endif

    Cmder::system(s8Cmd);
}

void CLOSE_PWM(unsigned int number)
{
    char s8Cmd[64]{};
#ifdef __PLATFORM_MTK_SSC379G__
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cd /sys/class/pwm/pwmchip%d/pwm0;echo 0 > enable", number);
#else
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cd /sys/class/pwm/pwmchip0/pwm%d;echo 0 > enable", number);
#endif
    Cmder::system(s8Cmd);
}
 void IrLight::Init(unsigned char u8Near, unsigned char u8Far, bool bEnforcer)
{
    if (u8Near == 1) 
    {
#if defined(__PLATFORM_MTK_SSC327DE__)
        m_mapNear[0] = {0, 52, 0, 0};
#elif defined(__PLATFORM_MTK_SSC335X__)
        m_mapNear[0] = {0, 76, 0, 0};
#elif defined(__PLATFORM_MTK_SSC339G__)
        m_mapNear[0] = {0, 6, 0, 0};
#elif defined(__PLATFORM_NT9852X__)
        m_mapNear[0] = {0, 4, 3, 0};
#elif defined(__PLATFORM_NT9856X__)
        m_mapNear[0] = {0, 5, 5, 0};
        m_mapNear[1] = {0, 7, 8, 0};
#endif
    }
    else if (u8Near == 2) 
    {
#if defined(__PLATFORM_MTK_SSC327DE__) || defined(__PLATFORM_MTK_SSC379G__)
        m_mapNear[0] = {1, 0, 0, 0};
#elif defined(__PLATFORM_MTK_SSC335X__) || defined(__PLATFORM_NT9852X__)
        m_mapNear[0] = {1, 0, 0, 4};
#elif defined(__PLATFORM_MTK_SSC339G__)
        m_mapNear[0] = {1, 0, 0, 8};
#elif defined(__PLATFORM_MTK_SSC369G__)
        m_mapNear[0] = {1, 0, 0, 2};
        m_mapNear[1] = {1, 0, 0, 3};
        m_mapNear[2] = {1, 0, 0, 0};
        m_mapNear[3] = {1, 0, 0, 1};
#elif defined(__PLATFORM_NT9853X__)
        m_mapNear[0] = {1, 0, 0, 9};
#elif defined(__PLATFORM_NT9856X__)
        m_mapNear[0] = {1, 0, 0, 6};
#endif
    }

    if (u8Far == 2) 
    {
#if defined(__PLATFORM_MTK_SSC327DE__)
        m_mapFar[0] = {1, 0, 0, 1};
#elif defined(__PLATFORM_MTK_SSC335X__)
        m_mapFar[0] = {1, 0, 0, 5};
#elif defined(__PLATFORM_MTK_SSC339G__)
        
        if (bEnforcer)
            m_mapFar[0] = {1, 0, 0, 9};
        else
            m_mapFar[0] = {1, 0, 0, 1};
#elif defined(__PLATFORM_NT9852X__)
#ifdef __RS_DOME__
        m_mapFar[0] = {1, 0, 0, 6};
#else
        m_mapFar[0] = {1, 0, 0, 7};
#endif
#elif defined(__PLATFORM_NT9856X__)
        m_mapFar[0] = {1, 0, 0, 8};
#elif defined(__PLATFORM_NT9853X__)
        m_mapFar[0] = {1, 0, 0, 11};
#endif
    }

    if ((u8Near == 1) || (u8Far == 1))
    {
        gpio::Instance()->Init();
    }

    
    for (const auto &pair : m_mapNear)
    {
        if ((pair.second.u8CtrlType == 0) && (pair.second.s32GpioGroup >= 0) && (pair.second.s32GpioBit >= 0)) // gpio
        {
            gpio::Instance()->SetDir(pair.second.s32GpioGroup, pair.second.s32GpioBit, e_gpio_output);
        }
        else if ((pair.second.u8CtrlType == 1) && (pair.second.s32PwmNum >= 0)) // pwm
        {
            SET_PWM_INIT(pair.second.s32PwmNum);
        }
    }

    
    for (const auto &pair : m_mapFar)
    {
        if ((pair.second.u8CtrlType == 0) && (pair.second.s32GpioGroup >= 0) && (pair.second.s32GpioBit >= 0)) // gpio
        {
            gpio::Instance()->SetDir(pair.second.s32GpioGroup, pair.second.s32GpioBit, e_gpio_output);
        }
        else if ((pair.second.u8CtrlType == 1) && (pair.second.s32PwmNum >= 0)) // pwm
        {
            SET_PWM_INIT(pair.second.s32PwmNum);
        }
    }

    
#ifdef __PLATFORM_MTK_SSC379G__
    if (u8Near || u8Far)
    {
        GPIO_SetDir(23, 0, 1);
        GPIO_SetBit(23, 0, 1);
    }
#endif

    DEBUG("u8Near = %d, u8Far = %d, bEnforcer = %d", u8Near, u8Far, bEnforcer);
}
 void IrLight::CtrlNear(unsigned char u8Index, unsigned char u8Value)
{
    auto iter = m_mapNear.find(u8Index);
    if (iter != m_mapNear.end())
    {
        if (u8Value == 0) 
        {
            if ((iter->second.u8CtrlType == 0) && (iter->second.s32GpioGroup >= 0) && (iter->second.s32GpioBit >= 0)) // gpio
            {
                gpio::Instance()->SetBit(iter->second.s32GpioGroup, iter->second.s32GpioBit, e_gpio_low);
            }
            else if ((iter->second.u8CtrlType == 1) && (iter->second.s32PwmNum >= 0)) // pwm
            {
                CLOSE_PWM(iter->second.s32PwmNum);
            }
        }
        else 
        {
            if ((iter->second.u8CtrlType == 0) && (iter->second.s32GpioGroup >= 0) && (iter->second.s32GpioBit >= 0)) // gpio
            {
                gpio::Instance()->SetBit(iter->second.s32GpioGroup, iter->second.s32GpioBit, e_gpio_high);
            }
            else if ((iter->second.u8CtrlType == 1) && (iter->second.s32PwmNum >= 0)) // pwm
            {
                SET_PWM_DUTY(iter->second.s32PwmNum, u8Value);
                PWM_Open(iter->second.s32PwmNum);
            }
        }
    }
}
 void IrLight::CtrlFar(unsigned char u8Index, unsigned char u8Value)
{
    auto iter = m_mapFar.find(u8Index);
    if (iter != m_mapFar.end())
    {
        if (u8Value == 0) 
        {
            if ((iter->second.u8CtrlType == 0) && (iter->second.s32GpioGroup >= 0) && (iter->second.s32GpioBit >= 0)) // gpio
            {
                gpio::Instance()->SetBit(iter->second.s32GpioGroup, iter->second.s32GpioBit, e_gpio_low);
            }
            else if ((iter->second.u8CtrlType == 1) && (iter->second.s32PwmNum >= 0)) // pwm
            {
                CLOSE_PWM(iter->second.s32PwmNum);
            }
        }
        else 
        {
            if ((iter->second.u8CtrlType == 0) && (iter->second.s32GpioGroup >= 0) && (iter->second.s32GpioBit >= 0)) // gpio
            {
                gpio::Instance()->SetBit(iter->second.s32GpioGroup, iter->second.s32GpioBit, e_gpio_high);
            }
            else if ((iter->second.u8CtrlType == 1) && (iter->second.s32PwmNum >= 0)) // pwm
            {
                SET_PWM_DUTY(iter->second.s32PwmNum, u8Value);
                PWM_Open(iter->second.s32PwmNum);
            }
        }
    }
}
 void VisibleLight::Init(unsigned char u8Near, unsigned char u8Far)
{
    if (u8Near == 2) 
    {
#if defined(__PLATFORM_AX620__) || defined(__PLATFORM_MTK_SSC327DE__) || \
    defined(__PLATFORM_MTK_SSC339G__)
        m_mapNear[0] = {1, 0, 0, 1};
#elif defined(__PLATFORM_MTK_SSC369G__)
        m_mapNear[0] = {1, 0, 0, 7};
        m_mapNear[1] = {1, 0, 0, 8};
        m_mapNear[2] = {1, 0, 0, 5};
        m_mapNear[3] = {1, 0, 0, 6};
#elif defined(__PLATFORM_MTK_SSC379G__)
        m_mapNear[0] = {1, 0, 0, 2};
#elif defined(__PLATFORM_MTK_SSC335X__)
        m_mapNear[0] = {1, 0, 0, 5};
#elif defined(__PLATFORM_NT9852X__)
        m_mapNear[0] = {1, 0, 0, 6};
#elif defined(__PLATFORM_NT9853X__)
        m_mapNear[0] = {1, 0, 0, 10};
#elif defined(__PLATFORM_NT9856X__)
        m_mapNear[0] = {1, 0, 0, 7};
#endif
    }

    if (u8Far == 2) 
    {
#if defined(__PLATFORM_MTK_SSC339G__)
        m_mapFar[0] = {1, 0, 0, 4};
#elif defined(__PLATFORM_NT9852X__)
        m_mapFar[0] = {1, 0, 0, 11};
#elif defined(__PLATFORM_NT9853X__)
        m_mapFar[0] = {1, 0, 0, 8};
#elif defined(__PLATFORM_NT9856X__)
        m_mapFar[0] = {1, 0, 0, 9};
#endif
    }

    if ((u8Near == 1) || (u8Far == 1))
    {
        gpio::Instance()->Init();
    }

    
    for (const auto &pair : m_mapNear)
    {
        if ((pair.second.u8CtrlType == 0) && (pair.second.s32GpioGroup >= 0) && (pair.second.s32GpioBit >= 0)) // gpio
        {
            gpio::Instance()->SetDir(pair.second.s32GpioGroup, pair.second.s32GpioBit, e_gpio_output);
        }
        else if ((pair.second.u8CtrlType == 1) && (pair.second.s32PwmNum >= 0)) // pwm
        {
            SET_PWM_INIT(pair.second.s32PwmNum);
        }
    }

    
    for (const auto &pair : m_mapFar)
    {
        if ((pair.second.u8CtrlType == 0) && (pair.second.s32GpioGroup >= 0) && (pair.second.s32GpioBit >= 0)) // gpio
        {
            gpio::Instance()->SetDir(pair.second.s32GpioGroup, pair.second.s32GpioBit, e_gpio_output);
        }
        else if ((pair.second.u8CtrlType == 1) && (pair.second.s32PwmNum >= 0)) // pwm
        {
            SET_PWM_INIT(pair.second.s32PwmNum);
        }
    }

    
#ifdef __PLATFORM_MTK_SSC379G__
    if (u8Near || u8Far)
    {
        GPIO_SetDir(23, 0, 1);
        GPIO_SetBit(23, 0, 1);
    }
#endif

    DEBUG("u8Near = %d, u8Far = %d", u8Near, u8Far);
}
 void VisibleLight::CtrlNear(unsigned char u8Index, unsigned char u8Value)
{
    auto iter = m_mapNear.find(u8Index);
    if (iter != m_mapNear.end())
    {
        if (u8Value == 0) 
        {
            if (iter->second.u8CtrlType == 0) // gpio
            {
                gpio::Instance()->SetBit(iter->second.s32GpioGroup, iter->second.s32GpioBit, e_gpio_low);
            }
            else if ((iter->second.u8CtrlType == 1) && (iter->second.s32PwmNum >= 0)) // pwm
            {
                CLOSE_PWM(iter->second.s32PwmNum);
            }
        }
        else 
        {
            if (iter->second.u8CtrlType == 0) // gpio
            {
                gpio::Instance()->SetBit(iter->second.s32GpioGroup, iter->second.s32GpioBit, e_gpio_high);
            }
            else if ((iter->second.u8CtrlType == 1) && (iter->second.s32PwmNum >= 0)) // pwm
            {
                SET_PWM_DUTY(iter->second.s32PwmNum, u8Value);
                PWM_Open(iter->second.s32PwmNum);
            }
        }
    }
}
 void VisibleLight::CtrlFar(unsigned char u8Index, unsigned char u8Value)
{
    auto iter = m_mapFar.find(u8Index);
    if (iter != m_mapFar.end())
    {
        if (u8Value == 0) 
        {
            if (iter->second.u8CtrlType == 0) // gpio
            {
                gpio::Instance()->SetBit(iter->second.s32GpioGroup, iter->second.s32GpioBit, e_gpio_low);
            }
            else if ((iter->second.u8CtrlType == 1) && (iter->second.s32PwmNum >= 0)) // pwm
            {
                CLOSE_PWM(iter->second.s32PwmNum);
            }
        }
        else 
        {
            if (iter->second.u8CtrlType == 0) // gpio
            {
                gpio::Instance()->SetBit(iter->second.s32GpioGroup, iter->second.s32GpioBit, e_gpio_high);
            }
            else if ((iter->second.u8CtrlType == 1) && (iter->second.s32PwmNum >= 0)) // pwm
            {
                SET_PWM_DUTY(iter->second.s32PwmNum, u8Value);
                PWM_Open(iter->second.s32PwmNum);
            }
        }
    }
}


void EnforcerLight::Init()
{
#if defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC338Q_64M_)
    m_stRed = {44, 0};
    m_stBlue = {45, 0};
#elif defined(__PLATFORM_NT9852X__)
#if defined(__RS_DOME__)
    m_stRed = {1, 11};
#else
    m_stRed = {3, 12};
    m_stBlue = {3, 13};
#endif
#elif defined(__PLATFORM_AX620__)
    m_stRed = {2, 22};
    m_stBlue = {2, 23};
#elif defined(__PLATFORM_NT9856X__)
    m_stRed = {7, 9};
    m_stBlue = {5, 10};
#elif defined(__PLATFORM_NT9853X__)
    m_stRed = {3, 12};
    m_stBlue = {3, 13};
#elif defined(__PLATFORM_MTK_SSC379G__)
    m_stRed = {149, 0};
    m_stBlue = {147, 0};
#endif

    if (((m_stRed.s32GpioGroup >= 0) && (m_stRed.s32GpioBit >= 0)) ||
        ((m_stBlue.s32GpioGroup >= 0) && (m_stBlue.s32GpioBit >= 0)))
    {
        gpio::Instance()->Init();
    }

    
    if ((m_stRed.s32GpioGroup >= 0) && (m_stRed.s32GpioBit >= 0))
    {
        gpio::Instance()->SetDir(m_stRed.s32GpioGroup, m_stRed.s32GpioBit, e_gpio_output);
    }

    
    if ((m_stBlue.s32GpioGroup >= 0) && (m_stBlue.s32GpioBit >= 0))
    {
        gpio::Instance()->SetDir(m_stBlue.s32GpioGroup, m_stBlue.s32GpioBit, e_gpio_output);
    }

    
#ifdef __PLATFORM_MTK_SSC379G__
    if (((m_stRed.s32GpioGroup >= 0) && (m_stRed.s32GpioBit >= 0)) ||
        ((m_stBlue.s32GpioGroup >= 0) && (m_stBlue.s32GpioBit >= 0)))
    {
        GPIO_SetDir(23, 0, 1);
        GPIO_SetBit(23, 0, 1);
    }
#endif

    DEBUG("ok");
}



void EnforcerLight::CtrlRed(bool bEnable)
{
    if ((m_stRed.s32GpioGroup >= 0) && (m_stRed.s32GpioBit >= 0))
    {
        gpio::Instance()->SetBit(m_stRed.s32GpioGroup, m_stRed.s32GpioBit, bEnable ? e_gpio_high : e_gpio_low);
    }
}



void EnforcerLight::CtrlBlue(bool bEnable)
{
    if ((m_stBlue.s32GpioGroup >= 0) && (m_stBlue.s32GpioBit >= 0))
    {
        gpio::Instance()->SetBit(m_stBlue.s32GpioGroup, m_stBlue.s32GpioBit, bEnable ? e_gpio_high : e_gpio_low);
    }
}
