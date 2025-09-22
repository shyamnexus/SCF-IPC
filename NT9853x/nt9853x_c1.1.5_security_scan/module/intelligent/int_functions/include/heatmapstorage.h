#ifndef HEATMAPSTORAGE_H
#define HEATMAPSTORAGE_H

#include "storagebase.h"


enum HeatMapObjType_e {
    HMOT_Motion,
    HMOT_Face,
    HMOT_Count
};

enum HeatMapReportType_e {
    HMRT_HourReport,
    HMRT_DailyReport,
    HMRT_WeekReport,
    HMRT_MonthReport,
    HMRT_YearReport,
    HMRT_ReportCount
};

struct HeatMapReportInfo {
    uint32_t TimeHeatMap[31];
    uint32_t SpaceMapBytes;
    uint16_t MapWidth;
    uint16_t MapHeight;
    uint8_t ReportType;
    uint8_t Count;
    uint8_t ObjType;
    uint8_t bIsSpaceMap;
    uint8_t Data[4];
};

class TaskQueue;
class HeatMapStorage : public StorageBase
{
public:
    HeatMapStorage(int chn, TaskQueue *pTQ);

    void add(const SGDateTime &dt, int objType, uint32_t objCnt, int w, int h,
             int dataType, const SGVector<char> &spaceMap);
    bool getMap(const SGDate &dt, int startHour, int endHour, int reportType,
                int objType, bool bGetSpaceMap, SGVector<char> &report);

private:
    struct TimeMap_t {
        uint64_t ObjCnt[2];
    };

    struct SpaceMap_t {
        double Factor;
        uint16_t Heat[44 * 36];
    };

    struct TimeMapGlobal_t {
        uint32_t Year[2][2];
        uint32_t RefObjCnt[2][2];
    };

    struct TimeMapInfo_t {
        uint32_t Year[2];
        uint32_t unuse;
        TimeMap_t *Map;
    };

    struct SpaceMapInfo_t {
        uint32_t Year[2];
        uint32_t unuse;
        SpaceMap_t Map[2];
    };

    void _add(const SGDateTime &dt, int objType, uint32_t objCnt, int w, int h,
              int dataType, const SGVector<char> &spaceMap);
    void _addTimeMap(FILE *fp, const SGDate &dtD, const SGTime &dtT,
                     int objType, int objCnt);
    void _addSpaceMap(FILE *fp, const SGDateTime &dt, int objType, int dataType,
                      const SGVector<char> &spaceMap);
    void _addSpaceMapByOffset(FILE *fp,  int offset, int year, int objType,
                              const SGVector<double> &inc);

    bool _getTimeMap(const SGDate &dt, int reportType,int objType,
                     SGVector<char> &report);
    bool _getSpaceMap(const SGDate &dt, int startHour, int endHour, int reportType,
                      int objType, SGVector<char> &report);
    void _getSpaceMapByOffset(FILE *fp, int offset, int year, int objType,
                              HeatMapReportInfo *pReport);
    void convert(const SGVector<double> &dblMap, SpaceMap_t &map);
    void convert(const SGVector<double> &dblMap, uint8_t *pU8Map);

    int tMapGlobalSize() const
    { return sizeof(TimeMapGlobal_t); }

    int tMapMonthInfoSize() const
    { return sizeof(TimeMapInfo_t); }

    int tMapDayInfoSize() const
    { return sizeof(TimeMapInfo_t); }

    int tMapHourInfoSize() const
    { return sizeof(TimeMapInfo_t) + 23 * sizeof(TimeMap_t); }

    uint32_t sMapInfoSize() const
    { return sizeof(SpaceMapInfo_t); }

    uint32_t tMapGlobalOffset() const
    { return headerOffset() + headerSize(); }

    uint32_t tMapMonthInfoOffset() const
    { return  tMapGlobalOffset() + tMapGlobalSize(); }

    uint32_t tMapDayInfoOffset() const
    { return tMapMonthInfoOffset() + 12 * tMapMonthInfoSize(); }

    uint32_t tMapHourInfoOffset() const
    { return tMapDayInfoOffset() + 366 * tMapDayInfoSize(); }

    uint32_t sMapYearInfoOffset() const
    { return tMapHourInfoOffset() + 366 * tMapHourInfoSize(); }

    uint32_t sMapMonthInfoOffset() const
    { return sMapYearInfoOffset() + sMapInfoSize(); }

    uint32_t sMapDayInfoOffset() const
    { return sMapMonthInfoOffset() + 12 * sMapInfoSize(); }

    uint32_t sMapHourInfoOffset() const
    { return sMapDayInfoOffset() + 366 * sMapInfoSize(); }

    uint32_t storageTotalBytes() const;
    SGString fileName() const;
    const char *fileTag() const;
};

#endif // HEATMAPSTORAGE_H
