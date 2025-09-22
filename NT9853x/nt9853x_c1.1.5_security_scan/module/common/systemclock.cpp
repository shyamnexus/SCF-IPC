#include "systemclock.h"
#include "timerpool.h"

int SystemClock::sm_year = 2022;
int SystemClock::sm_month = 1;
int SystemClock::sm_day = 1;
int SystemClock::sm_hour = 0;
int SystemClock::sm_minute = 0;
int SystemClock::sm_second = 0;

SystemClock::SystemClock()
    : mNotifies(NT_Count)
{
    TimerPool::startTimer(1000, std::bind(&SystemClock::_tick, this));
}

void SystemClock::_tick()
{
    hl::mutex::scoped_lock lm(mGuard);

    SGDateTime now(SGDateTime::currentDateTime());
    if (now == mDateTime)
        return;

    SGDateTime oldDt(mDateTime);
    mDateTime = now;

    SGTime oldTime(oldDt.time());
    SGTime nowTime(now.time());
    int oh = oldTime.hour();
    int om = oldTime.minute();
    int os = oldTime.second();
    sm_hour = nowTime.hour();
    sm_minute = nowTime.minute();
    sm_second = nowTime.second();

    if (os != sm_second)
        _notify(mNotifies[NT_Second]);

    if (om != sm_minute)
        _notify(mNotifies[NT_Minute]);

    if (oh != sm_hour)
        _notify(mNotifies[NT_Hour]);

    if (oldDt.date() != now.date()) {
        int oy, oM, od;
        oldDt.date().getDate(&oy, &oM, &od);
        now.date().getDate(&sm_year, &sm_month, &sm_day);

        if (od != sm_day)
            _notify(mNotifies[NT_Day]);

        if (oM != sm_month)
            _notify(mNotifies[NT_Month]);

        if (oy != sm_year)
            _notify(mNotifies[NT_Year]);
    }
}

SystemClock &SystemClock::_self()
{
    static SystemClock sc;
    return sc;
}

void SystemClock::_notify(const std::list<NotifierWapper> &funcs)
{
    for (auto &fw : funcs) {
        if (fw.Ntf)
            fw.Ntf(mDateTime);
    }
}

uint32_t SystemClock::_addNotify(const SystemClock::Notifier &n, int type)
{
    if (type < 0 || type >= NT_Count)
        return 0;

    hl::mutex::scoped_lock lm(mGuard);

    static uint32_t uuid = 0;
    uuid++;
    if (uuid == 0)
        uuid = 1;

    mNotifies[type].push_back(NotifierWapper(uuid, n));

    return uuid;
}

void SystemClock::_removeNotify(uint32_t id)
{
    hl::mutex::scoped_lock lm(mGuard);

    NotifierWapper nw(id, Notifier());
    for (size_t i = 0; i < mNotifies.size(); i++)
        mNotifies[i].remove(nw);
}

