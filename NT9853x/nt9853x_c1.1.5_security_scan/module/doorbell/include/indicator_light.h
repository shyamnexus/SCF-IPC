#ifndef __INDICATOR_LIGHT_H__
#define __INDICATOR_LIGHT_H__

#include <map>
#include <thread>

namespace Doorbell
{
    
    class IndicatorLight
    {
    public:
        
        enum LightMode_E
        {
            OFF_E = 0,            
            BREATHING_MODE_E = 1, 
            MARQUEE_MODE_E = 2,   
            FAST_FLASH_MODE = 3,  
            SLOW_FLASH_MODE = 4,  
            ALWAYS_ON_E = 5,      
        };

        
        enum ColorType_E
        {
            NO_COLOR_E = 0, 
            RED_E = 1,      
            GREEN_E = 2,    
            BLUE_E = 3,     
            PURPLE_E = 4,   
        };

        static IndicatorLight *Instance()
        {
            static IndicatorLight obj;
            return &obj;
        }

        void Init();
        void Ctrl(LightMode_E eMode, ColorType_E eColorType = NO_COLOR_E);

    private:
        void SetColorAndBrightness(char s8GroupIndex, std::array<char, 3> aColorValue, char s8Brightness);
        void Thread();

        bool m_bInit{};                                               
        LightMode_E m_eMode{};                                        
        ColorType_E m_eColorType{};                                   
        bool m_ThreadRun{};                                           
        std::thread m_ThreadObj{};                                    
        char m_s8Type{};                                              
        char m_s8GroupNum{};                                          
        std::map<ColorType_E, std::array<char, 3>> m_mapColorValue{}; 
    };
};

#endif
