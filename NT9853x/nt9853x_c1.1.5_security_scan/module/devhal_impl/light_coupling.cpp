#include "light_coupling.h"
#include "base_gpio.h"

void lightcoupling::Init()
{
    gpio::Instance()->Init();
    gpio::Instance()->SetDir(VER_GPIO_LIGHTCOUPLING_GROUP, VER_GPIO_LIGHTCOUPLING_BIT, e_gpio_input);
    gpio::Instance()->SetDir(HOR_GPIO_LIGHTCOUPLING_GROUP, HOR_GPIO_LIGHTCOUPLING_BIT, e_gpio_input);
    _enable = true;
}

bool lightcoupling::CheckHor()
{
    unsigned int val = 0;
    if (_enable)
    {
        gpio::Instance()->GetBit(HOR_GPIO_LIGHTCOUPLING_GROUP, HOR_GPIO_LIGHTCOUPLING_BIT, val);
    }
    return val == 0 ? false : true;
}

bool lightcoupling::CheckVer()
{
    unsigned int val = 0;
    if (_enable)
    {
        gpio::Instance()->GetBit(VER_GPIO_LIGHTCOUPLING_GROUP, VER_GPIO_LIGHTCOUPLING_BIT, val);
    }
    return val == 0 ? false : true;
}
