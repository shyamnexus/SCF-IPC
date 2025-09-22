#include "rtc.h"
#include <time.h>
#include "rs_securec.h"

bool rtc::Init()
{
    if (!_enable)
    {
        if (0 == IPC_HAL_RTC_Open())
        {
            _enable = true;
        }

        return _enable;
    }
    else
    {
        return false;
    }
}

void rtc::Deinit()
{
    if (_enable)
    {
        IPC_HAL_RTC_Close();
        _enable = false;
    }
}

bool rtc::SetTime(HAL_RTC_TIME_S *_t)
{
    return ((_enable && (0 == IPC_HAL_RTC_SetTime(_t))) ? true : false);
}

bool rtc::SetTime(unsigned long long &_t)
{
    if (_enable)
    {
        long _sltmp = 0;
        struct tm _stmp = {0};

        _sltmp = _t / 1000000;
        gmtime_r(&_sltmp, &_stmp);
        _curTime.year = _stmp.tm_year + 1900;
        _curTime.month = _stmp.tm_mon + 1;
        _curTime.date = _stmp.tm_mday;
        _curTime.hour = _stmp.tm_hour;
        _curTime.minute = _stmp.tm_min;
        _curTime.second = _stmp.tm_sec;

        return ((0 == IPC_HAL_RTC_SetTime(&_curTime)) ? true : false);
    }

    return false;
}

bool rtc::GetTime(HAL_RTC_TIME_S *_t)
{
    return ((_enable && (0 == IPC_HAL_RTC_GetTime(_t))) ? true : false);
}

bool rtc::GetTime(unsigned long long &_t)
{
    if (_enable)
    {
        rs_memset_s(&_curTime, sizeof(_curTime), 0, sizeof(_curTime));
        if (0 == IPC_HAL_RTC_GetTime(&_curTime))
        {
            struct tm _stmp = {0};
            struct tm _stmpt = {0};
            struct timeval _stmvp = {0, 0};
            time_t _stmtp = 0;

            _stmp.tm_sec = _curTime.second;
            _stmp.tm_min = _curTime.minute;
            _stmp.tm_hour = _curTime.hour;
            _stmp.tm_mday = _curTime.date;
            _stmp.tm_mon = _curTime.month - 1;
            _stmp.tm_year = _curTime.year - 1900;

            _stmvp.tv_sec = mktime(&_stmp);
            gmtime_r(&_stmvp.tv_sec, &_stmpt);
            _stmtp = mktime(&_stmpt);

            _t = _stmvp.tv_sec;
            _t = _t + _stmvp.tv_sec - _stmtp;
            _t = _t * 1000000 + _stmvp.tv_usec;

            return true;
        }
    }

    return false;
}
