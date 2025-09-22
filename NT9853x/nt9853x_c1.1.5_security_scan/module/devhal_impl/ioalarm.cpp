#include "ioalarm.h"
#include "base_gpio.h"

ioalarm::ioalarm() : _enable(false)
{
#if defined(_SDK_SC338Q_64M_) || defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC30KD_64M_)
    _mapIoInput.insert(std::pair<unsigned char, Gpio_S>(0, {59, 0}));
    _mapIoOutput.insert(std::pair<unsigned char, Gpio_S>(0, {60, 0}));
#elif defined(_SDK_SC339G_128M_) || defined(_SDK_SC338G_128M_)
    _mapIoInput.insert(std::pair<unsigned char, Gpio_S>(0, {11, 0}));
    _mapIoOutput.insert(std::pair<unsigned char, Gpio_S>(0, {109, 0}));
#elif defined(__PLATFORM_MTK_SSC379G__)
    _mapIoInput.insert(std::pair<unsigned char, Gpio_S>(0, {151, 0}));
    _mapIoOutput.insert(std::pair<unsigned char, Gpio_S>(0, {6, 0}));
#elif defined(__PLATFORM_MTK_SSC369G__)
    _mapIoInput.insert(std::pair<unsigned char, Gpio_S>(0, {113, 0}));
    _mapIoOutput.insert(std::pair<unsigned char, Gpio_S>(0, {114, 0}));
    _mapIoInput.insert(std::pair<unsigned char, Gpio_S>(1, {115, 0}));
    _mapIoOutput.insert(std::pair<unsigned char, Gpio_S>(1, {116, 0}));
#elif defined(__PLATFORM_MTK_SSC327DE__)
    _mapIoInput.insert(std::pair<unsigned char, Gpio_S>(0, {64, 0}));
    _mapIoOutput.insert(std::pair<unsigned char, Gpio_S>(0, {63, 0}));
#elif defined(__PLATFORM_MTK_SSC335X__)
    _mapIoInput.insert(std::pair<unsigned char, Gpio_S>(0, {36, 0}));
    _mapIoOutput.insert(std::pair<unsigned char, Gpio_S>(0, {37, 0}));
#elif defined(__PLATFORM_NT9852X__)
    _mapIoInput.insert(std::pair<unsigned char, Gpio_S>(0, {5, 10}));
    _mapIoOutput.insert(std::pair<unsigned char, Gpio_S>(0, {1, 13}));
#elif defined(__PLATFORM_NT9853X__)
    _mapIoInput.insert(std::pair<unsigned char, Gpio_S>(0, {3, 22}));
    _mapIoOutput.insert(std::pair<unsigned char, Gpio_S>(0, {3, 14}));
#elif defined(__PLATFORM_AX620__)
    _mapIoInput.insert(std::pair<unsigned char, Gpio_S>(0, {5, 10}));
    _mapIoOutput.insert(std::pair<unsigned char, Gpio_S>(0, {1, 13}));
#elif defined(__PLATFORM_NT9856X__)
    _mapIoInput.insert(std::pair<unsigned char, Gpio_S>(0, {7, 8}));
    _mapIoOutput.insert(std::pair<unsigned char, Gpio_S>(0, {2, 3}));
#endif
}

void ioalarm::Init()
{
    if (!_enable)
    {
        for (auto iter = _mapIoInput.begin(); iter != _mapIoInput.end(); iter++)
            gpio::Instance()->SetDir(iter->second.group, iter->second.bit, e_gpio_input);

        for (auto iter = _mapIoOutput.begin(); iter != _mapIoOutput.end(); iter++)
            gpio::Instance()->SetDir(iter->second.group, iter->second.bit, e_gpio_output);

        _enable = true;
    }
}

void ioalarm::Deinit()
{
    _enable = false;
}

void ioalarm::CheckInputStatus(int _index, int &_s)
{
    if (_enable)
    {
        auto iter = _mapIoInput.find(_index);
        if (iter != _mapIoInput.end())
        {
            unsigned int u32StatusValue = 0;
            gpio::Instance()->GetBit(iter->second.group, iter->second.bit, u32StatusValue);
            _s = u32StatusValue;
        }
    }
}

void ioalarm::ConfigOutputStatus(int _index, int _s)
{
    if (_enable)
    {
        auto iter = _mapIoOutput.find(_index);
        if (iter != _mapIoOutput.end())
            gpio::Instance()->SetBit(iter->second.group, iter->second.bit, _s);
    }
}
