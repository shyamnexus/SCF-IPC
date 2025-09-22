#pragma once
#include <map>

class ioalarm
{
public:
    static ioalarm *Instance()
    {
        static ioalarm obj;
        return &obj;
    }

    ioalarm();
    ~ioalarm() {}

    void Init();
    void Deinit();
    void CheckInputStatus(int _index, int &_s);
    void ConfigOutputStatus(int _index, int _s);

private:
    struct Gpio_S
    {
        unsigned int group;
        unsigned int bit;
    };

    bool _enable;
    std::map<unsigned char, Gpio_S> _mapIoInput;  //<index, Gpio_S>
    std::map<unsigned char, Gpio_S> _mapIoOutput; //<index, Gpio_S>
};
