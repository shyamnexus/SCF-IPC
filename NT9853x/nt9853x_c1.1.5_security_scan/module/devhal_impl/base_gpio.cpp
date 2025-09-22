#include "base_gpio.h"

void gpio::Init()
{
    if (!_enable)
    {
        IPC_HAL_GPIO_Open();
        _enable = true;
    }
}

void gpio::Deinit()
{
    if (_enable)
    {
        IPC_HAL_GPIO_Close();
        _enable = false;
    }
}

void gpio::SetDir(unsigned int _g, unsigned int _b, unsigned int _d)
{
    if (_enable)
    {
        IPC_HAL_GPIO_SetDir(_g, _b, _d);
    }
}

void gpio::GetDir(unsigned int _g, unsigned int _b, unsigned int &_d)
{
    if (_enable)
    {
        unsigned int u32Value = 0;
        IPC_HAL_GPIO_GetDir(_g, _b, &u32Value);
        _d = u32Value;
    }
}

void gpio::SetBit(unsigned int _g, unsigned int _b, unsigned int _v)
{
    if (_enable)
    {
        IPC_HAL_GPIO_SetBit(_g, _b, _v);
    }
}

void gpio::GetBit(unsigned int _g, unsigned int _b, unsigned int &_v)
{
    if (_enable)
    {
        unsigned int u32Value = 0;
        IPC_HAL_GPIO_GetBit(_g, _b, &u32Value);
        _v = u32Value;
    }
}