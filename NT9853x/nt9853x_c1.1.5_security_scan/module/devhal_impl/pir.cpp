#include "pir.h"
#include "base_gpio.h"

void pir::CheckPirValue(unsigned int &val)
{
    if (!_enable)
    {
        gpio::Instance()->Init();
#if defined(GPIO_PIR_GROUP) && defined(GPIO_PIR_BIT)
        gpio::Instance()->SetDir(GPIO_PIR_GROUP, GPIO_PIR_BIT, e_gpio_input);
#endif
        _enable = true;
    }

    if (_enable)
    {
        unsigned int u32Value = 0;
#if defined(GPIO_PIR_GROUP) && defined(GPIO_PIR_BIT)
        gpio::Instance()->GetBit(GPIO_PIR_GROUP, GPIO_PIR_BIT, u32Value);
#endif
        val = u32Value;
    }
}
