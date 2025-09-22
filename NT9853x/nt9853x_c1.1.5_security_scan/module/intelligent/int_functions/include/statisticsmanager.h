#ifndef STATISTICSMANAGER_H
#define STATISTICSMANAGER_H

#include <vector>
#include "taskqueue.h"
#include "ccdatastorage.h"
#include "heatmapstorage.h"
#include "sgmutex.h"

class StatisticsManager : public TaskQueue
{
public:
    static StatisticsManager *self() { return m_pSelf; }
    static void init();

    void addCcData(int chn, const SGDateTime &dt, int objType, int inInc, int outInc);
    bool getCcReport(int chn, const SGDateTime &dt, int reportType, int objType, CCReportInfo &info);
   	void addHeatMap(int chn, const SGDateTime &dt, int objType, uint32_t objCnt, int w, int h, int dataType, const SGVector<char> &spaceMap);
    bool getHeatMapReport(int chn, const SGDate &dt, int startHour, int endHour, int reportType, int objType, bool bGetSpaceMap, SGVector<char> &report);

private:
	struct CCRealTimeInfo
    {
        CCRealTimeInfo(int id) : StartTime(0, 0, 0), EndTime(0, 0, 0),
            EnterCnt(0), ExitCnt(0), StayCnt(0), LastEnterCnt(0),
            AvailableCnt(0), Capacity(0), Id(id), ObjType(0), bEnabled(0)
        { }

        SGVector<int> Chns;
        SGTime StartTime;
        SGTime EndTime;
        uint32_t EnterCnt;
        uint32_t ExitCnt;
        uint32_t StayCnt;
        uint32_t LastEnterCnt;
        uint32_t AvailableCnt;
        uint32_t Capacity;
        uint8_t Id;
        uint8_t ObjType;
        bool bEnabled;
    };

    StatisticsManager();

    void _addCcData(int chn, const SGDateTime &dt, int objType, int inInc, int outInc);
    void _addCcRTInfo(CCRealTimeInfo *pCcRt, int &inInc, int &outInc);

    std::vector<CcDataStorage *> mCcWriter;
    std::vector<HeatMapStorage *> mHMWriter;
    std::vector<CCRealTimeInfo *> mCcChnInfo;
    SGMutex mParaLocker;

    static StatisticsManager *m_pSelf;
};

#endif // STATISTICSMANAGER_H
