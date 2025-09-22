#ifndef SGDATETIME_H
#define SGDATETIME_H

#include <sgnamespace.h>
#include <sgvector.h>
#include <sgstring.h>


class SGDate
{
public:
    enum MonthNameType {
        DateFormat = 0,
        StandaloneFormat
    };

public:
    SGDate() { _dv = 0; }
    SGDate(int y, int m, int d, SG::DateMode dm = SG::DM_AutoMode);

    static void setDateMode(SG::DateMode dm);

    static SG::DateMode dateMode() { return m_dm; }

    bool isNull() const { return _dv == 0; }

    bool isValid() const;

    int year(SG::DateMode dm = SG::DM_AutoMode) const;

    int month(SG::DateMode dm = SG::DM_AutoMode) const;

    int day(SG::DateMode dm = SG::DM_AutoMode) const;

    int dayOfWeek() const;

    int dayOfYear() const;

    int daysInMonth() const;

    int daysInYear() const;

    int weekNumber(int *yearNum = 0) const;

    bool setDate(int year, int month, int day, SG::DateMode dm = SG::DM_AutoMode);

    void getDate(int *year, int *month, int *day, SG::DateMode dm = SG::DM_AutoMode) const;

    SGDate addDays(int days) const;

    SGDate addMonths(int months) const;

    SGDate addYears(int years) const;

    int daysTo(const SGDate &d) const;

    SGString toString(const SGString& format) const;

    bool operator==(const SGDate &other) const { return _dv == other._dv; }

    bool operator!=(const SGDate &other) const { return _dv != other._dv; }

    bool operator<(const SGDate &other) const { return _dv < other._dv; }

    bool operator<=(const SGDate &other) const { return _dv <= other._dv; }

    bool operator>(const SGDate &other) const { return _dv > other._dv; }

    bool operator>=(const SGDate &other) const { return _dv >= other._dv; }

    static SGDate fromString(const SGString &s, const SGString &format);

    static SGDate currentDate();

    static bool isValid(int y, int m, int d);

    static bool isLeapYear(int year);

    static uint gregorianToJulian(int y, int m, int d);

    static void julianToGregorian(uint jd, int &y, int &m, int &d);

    static inline SGDate fromJulianDay(int jd) { SGDate d; d._dv = jd; return d; }

    inline int toJulianDay() const { return _dv; }

private:
    uint _dv;
    static SG::DateMode m_dm;

    friend class SGDateTime;
    friend class _SGDateTime_p;
};


class SGTime
{
public:
    SGTime(): mds(NullTime) {}

    SGTime(int h, int m, int s = 0, int ms = 0);

    bool isNull() const { return mds == NullTime; }

    bool isValid() const;

    int hour() const;

    int minute() const;

    int second() const;

    int msec() const;

    bool setHMS(int h, int m, int s, int ms = 0);

    SGTime addSecs(int secs) const;

    int secsTo(const SGTime &t) const;
    SGTime addMSecs(int ms) const;

    int msecsTo(const SGTime &) const;
    SGString toString(const SGString &format) const;

    bool operator==(const SGTime &other) const { return mds == other.mds; }

    bool operator!=(const SGTime &other) const { return mds != other.mds; }

    bool operator<(const SGTime &other) const { return mds < other.mds; }

    bool operator<=(const SGTime &other) const { return mds <= other.mds; }

    bool operator>(const SGTime &other) const { return mds > other.mds; }

    bool operator>=(const SGTime &other) const { return mds >= other.mds; }

    static SGTime fromString(const SGString &s, const SGString &format);

    static SGTime currentTime();

    static bool isValid(int h, int m, int s, int ms = 0);

    void start();

    int restart();

    int elapsed() const;

private:
    enum TimeFlag { NullTime = -1 };
    inline int ds() const { return mds == -1 ? 0 : mds; }
    int mds;

    friend class SGDateTime;
    friend class _SGDateTime_p;
};


class _SGDateTime_p;
class SGDateTime
{
public:
    SGDateTime();

    explicit SGDateTime(const SGDate &date);

    SGDateTime(const SGDate &date, const SGTime &time, SG::TimeSpec spec = SG::LocalTime);

    SGDateTime(const SGDateTime &other);

    ~SGDateTime();

    SGDateTime &operator=(const SGDateTime &other);

    bool isNull() const;

    bool isValid() const;

    SGDate date() const;

    SGTime time() const;

    SG::TimeSpec timeSpec() const;

    qint64 toMSecsSinceEpoch() const;

    uint toTime_t() const;

    void setDate(const SGDate &date);

    void setTime(const SGTime &time);

    void setTimeSpec(SG::TimeSpec spec);

    void setMSecsSinceEpoch(qint64 msecs);

    void setTime_t(uint secsSince1Jan1970UTC);

    SGDateTime addDays(int days) const;

    SGDateTime addMonths(int months) const;

    SGDateTime addYears(int years) const;

    SGDateTime addSecs(int secs) const;

    SGDateTime addMSecs(qint64 msecs) const;

    SGDateTime toTimeSpec(SG::TimeSpec spec) const;

    inline SGDateTime toLocalTime() const { return toTimeSpec(SG::LocalTime); }

    inline SGDateTime toUTC() const { return toTimeSpec(SG::UTC); }

    int daysTo(const SGDateTime &other) const;

    int secsTo(const SGDateTime &other) const;

    qint64 msecsTo(const SGDateTime &other) const;

    SGString toString(const SGString &format) const;

    bool operator==(const SGDateTime &other) const;

    inline bool operator!=(const SGDateTime &other) const { return !(*this == other); }

    bool operator<(const SGDateTime &other) const;

    inline bool operator<=(const SGDateTime &other) const { return !(other < *this); }

    inline bool operator>(const SGDateTime &other) const { return other < *this; }

    inline bool operator>=(const SGDateTime &other) const { return !(*this < other); }

    void setUtcOffset(int seconds);

    int utcOffset() const;

    static SGDateTime fromString(const SGString &s, const SGString &format);

    static SGDateTime currentDateTime();

    static SGDateTime currentDateTimeUtc();

    static SGDateTime fromTime_t(uint secsSince1Jan1970UTC);

    static SGDateTime fromMSecsSinceEpoch(qint64 msecs);

    static qint64 currentMSecsSinceEpoch();

private:
    friend class _SGDateTime_p;
    _SGDateTime_p *d;
};


/******************************************************************************/
#define SGDATETIMEEDIT_TIME_MIN SGTime(0, 0, 0, 0)
#define SGDATETIMEEDIT_TIME_MAX SGTime(23, 59, 59, 999)
#define SGDATETIMEEDIT_DATE_MIN SGDate(100, 1, 1, SG::DM_Miladi)
#define SGDATETIMEEDIT_COMPAT_DATE_MIN SGDate(1752, 9, 14, SG::DM_Miladi)
#define SGDATETIMEEDIT_DATE_MAX SGDate(7999, 12, 31, SG::DM_Miladi)
#define SGDATETIMEEDIT_DATETIME_MIN SGDateTime(SGDATETIMEEDIT_DATE_MIN, SGDATETIMEEDIT_TIME_MIN)
#define SGDATETIMEEDIT_COMPAT_DATETIME_MIN SGDateTime(SGDATETIMEEDIT_COMPAT_DATE_MIN, SGDATETIMEEDIT_TIME_MIN)
#define SGDATETIMEEDIT_DATETIME_MAX SGDateTime(SGDATETIMEEDIT_DATE_MAX, SGDATETIMEEDIT_TIME_MAX)
#define SGDATETIMEEDIT_DATE_INITIAL SGDate(2000, 1, 1, SG::DM_Miladi)


class _SGDateTime_p
{
public:
    enum Spec { LocalUnknown = -1, LocalStandard = 0, LocalDST = 1, UTC = 2, OffsetFromUTC = 3};

    _SGDateTime_p() : spec(LocalUnknown), utcOffset(0) {}
    _SGDateTime_p(const _SGDateTime_p &other)
        : date(other.date), time(other.time),
          spec(other.spec), utcOffset(other.utcOffset)
    {}

    SGDate date;
    SGTime time;
    Spec spec;
    int utcOffset;

    Spec getLocal(SGDate &outDate, SGTime &outTime) const;
    void getUTC(SGDate &outDate, SGTime &outTime) const;
    static SGDateTime addMSecs(const SGDateTime &dt, qint64 msecs);
    static void addMSecs(SGDate &utcDate, SGTime &utcTime, qint64 msecs);
};

#endif // SGDATETIME_H
