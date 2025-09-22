#ifndef SYSTEMCLOCK_H
#define SYSTEMCLOCK_H

#include <hl/mutex.h>
#include <list>
#include <vector>
#include <functional>
#include <cstdint>
#include "sgdatetime.h"

class SystemClock
{
    enum NotifyType {
        NT_Second,
        NT_Minute,
        NT_Hour,
        NT_Day,
        NT_Week,
        NT_Month,
        NT_Year,
        NT_Count
    };

public:
    typedef std::function<void(const SGDateTime &)> Notifier;

    static uint32_t addSecNotify(const Notifier &n)
    { return _self()._addNotify(n, NT_Second); }

    static uint32_t addMinuteNotify(const Notifier &n)
    { return _self()._addNotify(n, NT_Minute); }

    static uint32_t addHourNotify(const Notifier &n)
    { return _self()._addNotify(n, NT_Hour); }

    static uint32_t addDayNotify(const Notifier &n)
    { return _self()._addNotify(n, NT_Day); }

    static uint32_t addWeekNotify(const Notifier &n)
    { return _self()._addNotify(n, NT_Week); }

    static uint32_t addMonthNotify(const Notifier &n)
    { return _self()._addNotify(n, NT_Month); }

    static uint32_t addYearNotify(const Notifier &n)
    { return _self()._addNotify(n, NT_Year); }

    static void removeNotify(uint32_t uuid)
    { _self()._removeNotify(uuid); }

    static int year() { return sm_year; }
    static int month() { return sm_month; }
    static int day() { return sm_day; }
    static int hour() { return sm_hour; }
    static int minute() { return sm_minute; }
    static int second() { return sm_second; }


private:
    static SystemClock &_self();

    SystemClock();

    struct NotifierWapper {
        NotifierWapper(uint32_t id, const Notifier &n) : Id(id), Ntf(n) { }

        bool operator ==(const NotifierWapper &o)
        { return Id == o.Id; }

        uint32_t Id;
        Notifier Ntf;
    };

    void _tick();
    void _notify(const std::list<NotifierWapper> &funcs);
    uint32_t _addNotify(const Notifier &n, int type);
    void _removeNotify(uint32_t id);

    std::vector< std::list<NotifierWapper> > mNotifies;
    SGDateTime mDateTime;
    hl::mutex mGuard;

    static int sm_year;
    static int sm_month;
    static int sm_day;
    static int sm_hour;
    static int sm_minute;
    static int sm_second;
};

#endif // SYSTEMCLOCK_H
