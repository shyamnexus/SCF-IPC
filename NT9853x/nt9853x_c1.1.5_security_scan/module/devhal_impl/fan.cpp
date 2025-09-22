#include "fan.h"
#include "base_gpio.h"

void defogfan::Init()
{
    gpio::Instance()->Init();
    gpio::Instance()->SetDir(GPIO_FAN_GROUP, GPIO_FAN_BIT, e_gpio_output);
    _enable = true;
}
void defogfan::Open()
{
    if (_enable)
    {
        gpio::Instance()->SetBit(GPIO_FAN_GROUP, GPIO_FAN_BIT, e_gpio_high);
    }
}
void defogfan::Close()
{
    if (_enable)
    {
        gpio::Instance()->SetBit(GPIO_FAN_GROUP, GPIO_FAN_BIT, e_gpio_low);
    }
}
