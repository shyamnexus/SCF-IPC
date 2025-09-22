#include "systimemanage.h"
#include "rtc.h"
#include "mainthread.h"
#include "log.h"
#include "json_param_manage.h"


void SysTimeManage::Init()
{
    bool bUseDefaultTime = false;
    DateTime_t stDateTime{};

    if (rtc::Instance()->Init())
    {
        HAL_RTC_TIME_S stHalTime{};

        
        if (rtc::Instance()->GetTime(&stHalTime))
        {
            if (!VALID_YEAR(stHalTime.year - 2000) || !VALID_MONTH(stHalTime.month) || !VALID_DAY(stHalTime.date) ||
                !VALID_HOUR(stHalTime.hour) || !VALID_MINUTE(stHalTime.minute) || !VALID_SECOND(stHalTime.second))
            {
                CDEBUG(DBG_COLOR_RED, "Hal rtc date time [%04d-%02d-%02d %02d:%02d:%02d] invaild",
                       stHalTime.year, stHalTime.month, stHalTime.date,
                       stHalTime.hour, stHalTime.minute, stHalTime.second);
                bUseDefaultTime = true;
            }
            else
            {
                stDateTime.year = stHalTime.year;
                stDateTime.month = stHalTime.month;
                stDateTime.day = stHalTime.date;
                stDateTime.hour = stHalTime.hour;
                stDateTime.minute = stHalTime.minute;
                stDateTime.second = stHalTime.second;
            }
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "rtc::Instance()->GetTime failed");
            bUseDefaultTime = true;
        }
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "rtc::Instance()->Init failed");
        bUseDefaultTime = true;
    }

    
    
    if (bUseDefaultTime)
    {
        const IpcSysJsonPara::SysGeneralParam_t *pstSysParam = NULL;
        GetStructPtrM(pstSysParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
        if (VALID_YEAR(pstSysParam->SystemDateTime[0]) &&
            VALID_MONTH(pstSysParam->SystemDateTime[1]) &&
            VALID_DAY(pstSysParam->SystemDateTime[2]) &&
            VALID_HOUR(pstSysParam->SystemDateTime[3]) &&
            VALID_MINUTE(pstSysParam->SystemDateTime[4]) &&
            VALID_SECOND(pstSysParam->SystemDateTime[5]))
        {
            stDateTime.year = pstSysParam->SystemDateTime[0] + 2000;
            stDateTime.month = pstSysParam->SystemDateTime[1];
            stDateTime.day = pstSysParam->SystemDateTime[2];
            stDateTime.hour = pstSysParam->SystemDateTime[3];
            stDateTime.minute = pstSysParam->SystemDateTime[4];
            stDateTime.second = pstSysParam->SystemDateTime[5];
        }
        else
        {
            std::string sVersionDate = pIpcJParmManage().getFuncSwitch()->AppVersion;
            sVersionDate = sVersionDate.substr(sVersionDate.find_last_of("-") + 1);
            sscanf_s(sVersionDate.c_str(), "%02d%02d%02d", (int *)&stDateTime.year,
                    (int *)&stDateTime.month, (int *)&stDateTime.day);
            stDateTime.year += 2000;
            stDateTime.hour = 9;
            stDateTime.minute = 0;
            stDateTime.second = 0;
        }
    }

    
    if (false == SetSysTime(&stDateTime, true))
    {
        CDEBUG(DBG_COLOR_RED, "SetSysTime failed, stDateTime [%04d-%02d-%02d %02d:%02d:%02d]",
               stDateTime.year, stDateTime.month, stDateTime.day,
               stDateTime.hour, stDateTime.minute, stDateTime.second);
    }

    
    TimerPool::startTimer(600000, std::bind(&SysTimeManage::SyncSysTimeToHalRtc));

    DEBUG("ok, bUseDefaultTime = %d", bUseDefaultTime);
}



DateTime_t SysTimeManage::GetSysTime()
{
    DateTime_t stDateTime{};

    
    time_t sec = time(NULL);
    if (sec <= 0)
    {
        CDEBUG(DBG_COLOR_RED, "time failed");
        return stDateTime;
    }

    
    struct tm stDT = {}; 
    localtime_r(&sec, &stDT);

    
    if (!VALID_YEAR(stDT.tm_year - 100) || !VALID_MONTH(stDT.tm_mon + 1) || !VALID_DAY(stDT.tm_mday) ||
        !VALID_HOUR(stDT.tm_hour) || !VALID_MINUTE(stDT.tm_min) || !VALID_SECOND(stDT.tm_sec))
    {
        CDEBUG(DBG_COLOR_RED, "Local date time [%04d-%02d-%02d %02d:%02d:%02d] invaild",
               stDT.tm_year, stDT.tm_mon, stDT.tm_mday,
               stDT.tm_hour, stDT.tm_min, stDT.tm_sec);
        return stDateTime;
    }

    stDateTime.year = stDT.tm_year + 1900;
    stDateTime.month = stDT.tm_mon + 1;
    stDateTime.day = stDT.tm_mday;
    stDateTime.hour = stDT.tm_hour;
    stDateTime.minute = stDT.tm_min;
    stDateTime.second = stDT.tm_sec;

    
    CalculateWeek(stDateTime.year - 2000, stDateTime.month, stDateTime.day, &stDateTime.week);

    return stDateTime;
}
 bool SysTimeManage::SetSysTime(const DateTime_t *pstDateTime, bool bInitSet)
{
    if (pstDateTime == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "pstDateTime is null");
        return false;
    }

    
    if (!VALID_YEAR(pstDateTime->year - 2000) || !VALID_MONTH(pstDateTime->month) || !VALID_DAY(pstDateTime->day) ||
        !VALID_HOUR(pstDateTime->hour) || !VALID_MINUTE(pstDateTime->minute) || !VALID_SECOND(pstDateTime->second))
    {
        CDEBUG(DBG_COLOR_RED, "pstDateTime [%04d-%02d-%02d %02d:%02d:%02d] invaild",
               pstDateTime->year, pstDateTime->month, pstDateTime->day,
               pstDateTime->hour, pstDateTime->minute, pstDateTime->second);
        return false;
    }

    
    if (bInitSet == false)
    {
        MainThread::Instance()->StopMainThread();
    }

    char s8TimeZone[32]{};
    const IpcSysJsonPara::NtpParam_t *pstNtpParam = NULL;
    GetStructPtrM(pstNtpParam, IpcSysJsonPara::NtpParam_t, IpcSysJsonPara::TYPE_SYSTEM_NTP);

    
    if (GetTimeZoneStr(pstNtpParam->TimeZone - 14, s8TimeZone, sizeof(s8TimeZone)) == 0)
    {
        if (setenv("TZ", s8TimeZone, 1))
        {
            CDEBUG(DBG_COLOR_RED, "setenv failed, TimeZone = %d, s8TimeZone:%s",
                   pstNtpParam->TimeZone, s8TimeZone);
        }

        tzset();
    }

    
    struct tm stDT = {}; 
    stDT.tm_year = pstDateTime->year - 1900;
    stDT.tm_mon = pstDateTime->month - 1;
    stDT.tm_mday = pstDateTime->day;
    stDT.tm_hour = pstDateTime->hour;
    stDT.tm_min = pstDateTime->minute;
    stDT.tm_sec = pstDateTime->second;

    struct timeval stTimeVal = {};
    stTimeVal.tv_sec = mktime(&stDT);

    if (stTimeVal.tv_sec <= 0)
    {
        CDEBUG(DBG_COLOR_RED, "mktime failed, stTimeVal.tv_sec = %lld, stDT [%04d-%02d-%02d %02d:%02d:%02d]",
               stTimeVal.tv_sec, stDT.tm_year, stDT.tm_mon, stDT.tm_mday,
               stDT.tm_hour, stDT.tm_min, stDT.tm_sec);
        return false;
    }
    else if (settimeofday(&stTimeVal, NULL) < 0)
    {
        CDEBUG(DBG_COLOR_RED, "settimeofday failed, stTimeVal.tv_sec = %lld", stTimeVal.tv_sec);
        return false;
    }
     if ((bInitSet == false) &&
        pIpcJParmManage().getFuncSwitch()->LogEnable)
    {
        IpcLog_t stLog{};
        stLog.MainType = LOG_SYSTEM;
        stLog.SubType = SYS_TIME_MODIFY;
        stLog.Operation = SYSTEM_TIMEMODIFY;
        Log::Instance()->WriteLog(stLog);
    }

    
    SyncSysTimeToHalRtc();

    
    if (bInitSet == false)
    {
        MainThread::Instance()->StartMainThread();
    }

    CDEBUG(DBG_COLOR_GREEN, "Set date time [%04d-%02d-%02d %02d:%02d:%02d] ok",
           pstDateTime->year, pstDateTime->month, pstDateTime->day,
           pstDateTime->hour, pstDateTime->minute, pstDateTime->second);
    return true;
}


void SysTimeManage::SyncSysTimeToHalRtc()
{
    DateTime_t stDateTime = GetSysTime();
    HAL_RTC_TIME_S stHalTime{};

    stHalTime.year = stDateTime.year;
    stHalTime.month = stDateTime.month;
    stHalTime.date = stDateTime.day;
    stHalTime.hour = stDateTime.hour;
    stHalTime.minute = stDateTime.minute;
    stHalTime.second = stDateTime.second;
    stHalTime.weekday = (stDateTime.week == WK_SUNDAY) ? 7 : stDateTime.week;

    if (false == rtc::Instance()->SetTime(&stHalTime))
    {
        CDEBUG(DBG_COLOR_RED, "rtc::Instance()->SetTime failed, [%04d-%02d-%02d %02d:%02d:%02d]",
               stHalTime.year, stHalTime.month, stHalTime.date,
               stHalTime.hour, stHalTime.minute, stHalTime.second);

        return;
    }

    DEBUG("Sync date time [%04d-%02d-%02d %02d:%02d:%02d] ok",
          stHalTime.year, stHalTime.month, stHalTime.date,
          stHalTime.hour, stHalTime.minute, stHalTime.second);
}



unsigned int SysTimeManage::GetClockMonotonicSec()
{
    struct timespec stTimeSpec = {};
    clock_gettime(CLOCK_MONOTONIC, &stTimeSpec);
    return stTimeSpec.tv_sec;
}



unsigned long long SysTimeManage::GetClockMonotonicMsec()
{
    struct timespec stTimeSpec = {};
    clock_gettime(CLOCK_MONOTONIC, &stTimeSpec);

    unsigned long long u64Msec = (unsigned long long)stTimeSpec.tv_sec * 1000ULL;
    u64Msec += stTimeSpec.tv_nsec / 1000000;

    return u64Msec;
}



bool SysTimeManage::GetClockMonotonicSec(unsigned int &stTimeSpecSec)
{
    struct timespec stTimeSpec = {};
    int s32value = clock_gettime(CLOCK_MONOTONIC, &stTimeSpec);
    if(s32value == -1)
    {
        DEBUG("Incorrect time was obtained,stTimeSpec.tv_sec is %d",stTimeSpec.tv_sec);
        return false;
    }
    stTimeSpecSec = stTimeSpec.tv_sec;
    return true;
}

