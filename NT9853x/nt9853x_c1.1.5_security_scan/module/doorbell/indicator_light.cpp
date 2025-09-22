#include "indicator_light.h"
#include "base_gpio.h"
#include "commondebug.h"
#include <vector>
#include <sys/prctl.h>
#include <unistd.h>

using namespace Doorbell;


void IndicatorLight::Init()
{
    
    m_mapColorValue[RED_E] = {0x80, 0, 0};
    m_mapColorValue[GREEN_E] = {0, 0x80, 0};
    m_mapColorValue[BLUE_E] = {0, 0, 0x80};
    m_mapColorValue[PURPLE_E] = {0x80, 0, 0x80};

#ifdef __PLATFORM_NT9853X__
    m_s8Type = 1;
    m_s8GroupNum = 9;
#else
    CDEBUG(DBG_COLOR_RED, "Not match");
    return;
#endif

    IPC_HAL_LED_RGB_Open();
    IPC_HAL_LED_RGB_Set(0x58, 0xFF); 
    IPC_HAL_LED_RGB_Set(0x8B, 0);    
    IPC_HAL_LED_RGB_Set(0x61, 0x2);  

    m_bInit = true;
    DEBUG("ok");
}
 void IndicatorLight::SetColorAndBrightness(char s8GroupIndex, std::array<char, 3> aColorValue, char s8Brightness)
{
    if (m_s8Type == 0) 
    {
        IPC_HAL_LED_RGB_Set(0x21 + s8GroupIndex * 3 + 0, aColorValue[0] ? s8Brightness : 0); 
        IPC_HAL_LED_RGB_Set(0x46 + s8GroupIndex * 3 + 0, aColorValue[0]);                    
        IPC_HAL_LED_RGB_Set(0x21 + s8GroupIndex * 3 + 1, aColorValue[1] ? s8Brightness : 0); 
        IPC_HAL_LED_RGB_Set(0x46 + s8GroupIndex * 3 + 1, aColorValue[1]);                    
        IPC_HAL_LED_RGB_Set(0x21 + s8GroupIndex * 3 + 2, aColorValue[2] ? s8Brightness : 0); 
        IPC_HAL_LED_RGB_Set(0x46 + s8GroupIndex * 3 + 2, aColorValue[2]);                    
    }
    else if (m_s8Type == 1) 
    {
        IPC_HAL_LED_RGB_Set(0x21 + s8GroupIndex * 2 + 0, aColorValue[0] ? s8Brightness : 0); 
        IPC_HAL_LED_RGB_Set(0x46 + s8GroupIndex * 2 + 0, aColorValue[0]);                    
        IPC_HAL_LED_RGB_Set(0x21 + s8GroupIndex * 2 + 1, aColorValue[2] ? s8Brightness : 0); 
        IPC_HAL_LED_RGB_Set(0x46 + s8GroupIndex * 2 + 1, aColorValue[2]);                    
    }
}
 void IndicatorLight::Ctrl(LightMode_E eMode, ColorType_E eColorType)
{
    if (false == m_bInit)
    {
        CDEBUG(DBG_COLOR_RED, "Not init");
        return;
    }

    if ((m_eMode != eMode) || (m_eColorType != eColorType))
    {
        if (m_ThreadObj.joinable())
        {
            m_ThreadRun = false;
            m_ThreadObj.join();
        }

        
        for (int i = 0; i < m_s8GroupNum; i++)
            SetColorAndBrightness(i, {}, 0);

        if (eMode == OFF_E)
        {
            IPC_HAL_LED_RGB_Set(0x45, 0); 
            IPC_HAL_LED_RGB_Set(0x20, 0); 
        }
        else if (m_eMode == OFF_E)
            IPC_HAL_LED_RGB_Set(0x20, 0x1); 

        if ((eMode == BREATHING_MODE_E) || (eMode == MARQUEE_MODE_E) ||
            (eMode == FAST_FLASH_MODE) || (eMode == SLOW_FLASH_MODE))
        {
            if (false == m_ThreadObj.joinable())
            {
                m_ThreadRun = true;
                m_ThreadObj = std::thread(&IndicatorLight::Thread, this);
            }
        }
        else if (eMode == ALWAYS_ON_E)
        {
            for (int i = 0; i < m_s8GroupNum; i++)
                SetColorAndBrightness(i, m_mapColorValue[eColorType], 0x80);

            IPC_HAL_LED_RGB_Set(0x45, 0); 
        }

        m_eMode = eMode;
        m_eColorType = eColorType;
        DEBUG("m_eMode = %d, eColorType = %d", m_eMode, m_eColorType);
    }
}


void IndicatorLight::Thread()
{
    prctl(PR_SET_NAME, (unsigned long)"IndicatorLightThread", 0, 0, 0);

    unsigned int u32Delay = 0;
    if ((m_eMode == BREATHING_MODE_E) || (m_eMode == SLOW_FLASH_MODE))
        u32Delay = 10 * 1000;
    else if ((m_eMode == MARQUEE_MODE_E) || (m_eMode == FAST_FLASH_MODE))
        u32Delay = 50 * 1000;

    
    char s8LeaderIndex = 0, s8LedIndex = 0;
    std::vector<std::array<char, 3>> vColorValue{};
    if (m_eColorType == RED_E)
        vColorValue = {{0x80, 0, 0}, {0x50, 0, 0}, {0x20, 0, 0}};
    else if (m_eColorType == GREEN_E)
        vColorValue = {{0, 0x80, 0}, {0, 0x50, 0}, {0, 0x20, 0}};
    else if (m_eColorType == BLUE_E)
        vColorValue = {{0, 0, 0x80}, {0, 0, 0x50}, {0, 0, 0x20}};
    else if (m_eColorType == PURPLE_E)
        vColorValue = {{0x80, 0, 0x80}, {0x50, 0, 0x50}, {0x20, 0, 0x20}};

    
    char s8Brightness = 0x80, sBrightnessDir = 0;

    
    bool bLightOn = true;

    while (m_ThreadRun)
    {
        if (m_eMode == BREATHING_MODE_E)
        {
            
            for (int i = 0; i < m_s8GroupNum; i++)
                SetColorAndBrightness(i, m_mapColorValue[m_eColorType], s8Brightness);

            if (sBrightnessDir == 0)
            {
                if (s8Brightness == 0)
                {
                    sBrightnessDir = 1;
                    s8Brightness += 0x2;
                }
                else
                {
                    s8Brightness -= 0x2;
                }
            }
            else
            {
                if (s8Brightness == 0x80)
                {
                    sBrightnessDir = 0;
                    s8Brightness -= 0x2;
                }
                else
                {
                    s8Brightness += 0x2;
                }
            }
        }
        else if (m_eMode == MARQUEE_MODE_E)
        {
            
            for (int i = 0; i < m_s8GroupNum; i++)
                SetColorAndBrightness(i, {}, 0);

            
            for (int i = 0; i < vColorValue.size(); i++)
            {
                s8LedIndex = (s8LeaderIndex + i) % m_s8GroupNum;
                SetColorAndBrightness(s8LedIndex, vColorValue[i], 0xFF);
            }

            if (++s8LeaderIndex >= m_s8GroupNum)
                s8LeaderIndex = 0;
        }
        else if ((m_eMode == FAST_FLASH_MODE) || (m_eMode == SLOW_FLASH_MODE))
        {
            
            for (int i = 0; i < m_s8GroupNum; i++)
                SetColorAndBrightness(i, m_mapColorValue[m_eColorType], bLightOn ? 0x80 : 0);

            bLightOn = !bLightOn;
        }

        IPC_HAL_LED_RGB_Set(0x45, 0); 
        usleep(u32Delay);
    }
}
