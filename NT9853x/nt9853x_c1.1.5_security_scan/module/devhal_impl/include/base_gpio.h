#pragma once
#include "devhal.h"

enum e_gpio_direct_type
{
    e_gpio_input,
    e_gpio_output
};

enum e_gpio_value_type
{
    e_gpio_low,
    e_gpio_high
};

class gpio
{
public:
    static gpio *Instance()
    {
        static gpio obj;
        return &obj;
    }

    gpio() : _enable(false) {}
    ~gpio() {}

    void Init();
    void Deinit();
    void SetDir(unsigned int _g, unsigned int _b, unsigned int _d);
    void GetDir(unsigned int _g, unsigned int _b, unsigned int &_d);
    void SetBit(unsigned int _g, unsigned int _b, unsigned int _v);
    void GetBit(unsigned int _g, unsigned int _b, unsigned int &_v);

private:
    bool _enable;
};
