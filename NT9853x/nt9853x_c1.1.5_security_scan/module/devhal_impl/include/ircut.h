#pragma once
#include <map>

class IrCut
{
public:
    static IrCut *Instance()
    {
        static IrCut obj;
        return &obj;
    }

    void Init(bool bOneGpio, bool bOrder);
    void SetToDay(unsigned char u8Index);
    void SetToNight(unsigned char u8Index);

private:
    struct Gpio_S
    {
        int group; 
        unsigned int bit1;
        unsigned int bit2;
    };

    bool m_bOneGpio{};                         
    bool m_bOrder{};                           
    std::map<unsigned char, Gpio_S> m_mapGpio; //<index, Gpio_S>
};
