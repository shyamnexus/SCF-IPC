#pragma once
#include <stdio.h>

class Photoresistor
{
public:
    static Photoresistor *Instance()
    {
        static Photoresistor obj;
        return &obj;
    }

    void Init(unsigned int u32AdcValue = 0);
    bool CheckValue();

private:
    struct HalInfo_S
    {
        
        int s32GpioGroup{-1};
        int s32GpioBit{-1};
    };

    unsigned int m_u32AdcValue{}; 
    FILE *m_pAdc{};               
    HalInfo_S m_stHal{};          
};
