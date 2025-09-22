#ifndef CCDATASTORAGE_H
#define CCDATASTORAGE_H

#include "storagebase.h"


enum CCObjectType_e {
    CCOT_Motion = 0,
    CCOT_Human = 1,
    CCOT_Vehicle = 2,
    CCOT_NonVehicle = 4,
    CCOT_Count
};

enum CCReportType_e {
    CCRT_DailyReport,
    CCRT_WeekReport,
    CCRT_MonthReport,
    CCRT_YearReport,
    CCRT_ReportCount
};

enum CCCrossType_e {
    CCCT_CrossIn,
    CCCT_CrossOut,
    CCCT_Stay,
    CCCT_Count
};

struct CCReportInfo {
    uint8_t Chn;
    uint8_t Count;
    uint8_t ReportType;
    uint8_t ObjType;
    uint32_t Num[31][3];
};

struct CCReportInfoList_t {
    uint32_t Count;
    CCReportInfo Info[1];
};

class TaskQueue;
class CcDataStorage : public StorageBase
{
public:
    CcDataStorage(int chn, TaskQueue *pTQ);

    void add(const SGDateTime &dt, int objType, int inInc, int outInc);
    bool getReport(const SGDateTime &dt, int reportType, int objType,
                   CCReportInfo &info);

private:
    struct Data_t {
        uint32_t Count[8][3];
    };

    struct DataInfo_t {
        uint32_t Year[8];
        Data_t* Dat;
    };


    void _add(const SGDateTime &dt, int objType, int inInc, int outInc);

    int monthInfoSize() const
    { return sizeof(DataInfo_t); }

    int dayInfoSize() const
    { return sizeof(DataInfo_t); }

    int hourInfoSize() const
    { return sizeof(DataInfo_t) + 23 * sizeof(Data_t); }

    uint32_t monthInfoOffset() const
    { return headerOffset() + headerSize(); }

    uint32_t dayInfoOffset() const
    { return monthInfoOffset() + 12 * monthInfoSize(); }

    uint32_t hourInfoOffset() const
    { return dayInfoOffset() + 366 * dayInfoSize(); }

    uint32_t storageTotalBytes() const;
    SGString fileName() const;
    const char *fileTag() const;
};

#endif // CCDATASTORAGE_H
