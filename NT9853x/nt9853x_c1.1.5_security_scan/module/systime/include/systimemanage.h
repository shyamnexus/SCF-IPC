#ifndef __SYSTIMEMANAGE_H__
#define __SYSTIMEMANAGE_H__

#include "commontype.h"

class SysTimeManage
{
public:
    static void Init();
    static DateTime_t GetSysTime();
    static bool SetSysTime(const DateTime_t *pstDateTime, bool bInitSet = false);
    static unsigned int GetClockMonotonicSec();
    static unsigned long long GetClockMonotonicMsec();
    static bool GetClockMonotonicSec(unsigned int &stTimeSpecSec);

private:
    static void SyncSysTimeToHalRtc();
};

#endif
