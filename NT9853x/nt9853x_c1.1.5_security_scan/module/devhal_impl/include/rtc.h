#pragma once
#include "devhal.h"

class rtc
{
public:
    static rtc *Instance()
    {
        static rtc obj;
        return &obj;
    }

    rtc() : _enable(false) {}
    ~rtc() {}

    bool Init();
    void Deinit();
    bool SetTime(HAL_RTC_TIME_S *_t);
    bool SetTime(unsigned long long &_t);
    bool GetTime(HAL_RTC_TIME_S *_t);
    bool GetTime(unsigned long long &_t);

private:
    bool _enable;
    HAL_RTC_TIME_S _curTime = {0};
};
