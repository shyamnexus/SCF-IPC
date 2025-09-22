#include <sys/stat.h>
#include <sys/types.h>
#include <math.h>
#include <boost/shared_ptr.hpp>

#include "heatmapstorage.h"
#include "taskqueue.h"
#include "rs_securec.h"


HeatMapStorage::HeatMapStorage(int chn, TaskQueue *pTQ)
    : StorageBase(chn, pTQ)
{
    init(false);
}

void HeatMapStorage::add(const SGDateTime &dt, int objType, uint32_t objCnt, int w,
                         int h, int dataType, const SGVector<char> &spaceMap)
{
    m_pTQ->asyncCall(std::bind(&HeatMapStorage::_add, this, dt, objType,
                                 objCnt, w, h, dataType, spaceMap));
}

void HeatMapStorage::_add(const SGDateTime &dt, int objType, uint32_t objCnt, int w,
                          int h, int dataType, const SGVector<char> &spaceMap)
{
    pthread_rwlock_wrlock(&mLocker);

    if (!m_bInitOk || !exist(mFName))
    {
        init(true);
	}

    if (!m_bInitOk || objType >= HMOT_Count || w > 44 || h > 36)
    {
        pthread_rwlock_unlock(&mLocker);
        return;
    }

    FILE *fp = fopen(mFName.constData(), "rb+");
    if (!fp)
    {
        pthread_rwlock_unlock(&mLocker);
        return;
    }

    _addTimeMap(fp, dt.date(), dt.time(), objType, objCnt);
    _addSpaceMap(fp, dt, objType, dataType, spaceMap);

    fclose(fp);

    pthread_rwlock_unlock(&mLocker);
}

void HeatMapStorage::_addTimeMap(FILE *fp, const SGDate &dtD, const SGTime &dtT, int objType, int objCnt)
{
	int dayIdx = dtD.dayOfYear() - 1;
	int hour = dtT.hour();
	int year, month, day;
	dtD.getDate(&year, &month, &day);

	TimeMapGlobal_t tGlob;
	readData(fp, tMapGlobalOffset(), &tGlob, sizeof(tGlob));

	if (tGlob.Year[1][objType] != (uint32_t)year)
	{
		tGlob.Year[0][objType] = tGlob.Year[1][objType];
		tGlob.RefObjCnt[0][objType] =  tGlob.RefObjCnt[1][objType];
		tGlob.Year[1][objType] = year;
		tGlob.RefObjCnt[1][objType] = 0;
	}

	int diff = objCnt - tGlob.RefObjCnt[1][objType];
	if (diff > 0)
	{
		tGlob.RefObjCnt[1][objType] += diff * 0.1;
	}

	writeData(fp, tMapGlobalOffset(), &tGlob, sizeof(tGlob));

	uint32_t offset = tMapHourInfoOffset() + tMapHourInfoSize() * dayIdx;

	SGVector<char> dat(tMapHourInfoSize());
	readData(fp, offset, dat.data(), dat.size());

	bool bAllHourChanged = false;
	TimeMapInfo_t *pHInfo = (TimeMapInfo_t *)dat.data();
	
	if (pHInfo->Year[objType] != (uint32_t)year)
	{
		pHInfo->Year[objType] = year;
		
		for (int h = 0; h < 24; h++)
		{
			pHInfo->Map[h].ObjCnt[objType] = 0;
			bAllHourChanged = true;
		}
	}

	pHInfo->Map[hour].ObjCnt[objType] += objCnt;

	if (bAllHourChanged)
	{
		writeData(fp, offset, dat.constData(), dat.size());
	}
	else
	{
		char *pWPos = (char *)(pHInfo->Map + hour);
		uint32_t wOffset = offset + pWPos - dat.constData();
		writeData(fp, wOffset, pWPos, sizeof(TimeMap_t));
	}

	offset = tMapDayInfoOffset() + tMapDayInfoSize() * dayIdx;
	TimeMapInfo_t dayInfo;
	readData(fp, offset, &dayInfo, sizeof(dayInfo));

	if (dayInfo.Year[objType] != (uint32_t)year)
	{
		dayInfo.Year[objType] = year;
		dayInfo.Map[0].ObjCnt[objType] = 0;

		for (int h = 0; h < 24; h++)
		{
			dayInfo.Map[0].ObjCnt[objType] += pHInfo->Map[h].ObjCnt[objType];
		}
	}
	else
	{
		dayInfo.Map[0].ObjCnt[objType] += objCnt;
	}

	writeData(fp, offset, &dayInfo, sizeof(dayInfo));

	offset = tMapMonthInfoOffset() + tMapMonthInfoSize() * (month - 1);
	TimeMapInfo_t monthInfo;
	readData(fp, offset, &monthInfo, sizeof(monthInfo));

	if (monthInfo.Year[objType] != (uint32_t)year)
	{
		monthInfo.Year[objType] = year;
		monthInfo.Map[0].ObjCnt[objType] = 0;

		int y, m, d;
		dtD.getDate(&y, &m, &d);
		
		SGDate firstD(y, m, 1);
		int dayCnt = firstD.daysInMonth();
		uint32_t off = tMapDayInfoOffset() + tMapDayInfoSize() * (firstD.dayOfYear() - 1);
		dat.resize(tMapDayInfoSize() * dayCnt);
		
		readData(fp, off, dat.data(), dat.size());

		TimeMapInfo_t *pMInfo = (TimeMapInfo_t *)dat.data();
		for (int m = 0; m < dayCnt; m++)
		{
			monthInfo.Map[0].ObjCnt[objType] += pMInfo[m].Map[0].ObjCnt[objType];
		}
	}
	else
	{
		monthInfo.Map[0].ObjCnt[objType] += objCnt;
	}

	writeData(fp, offset, &monthInfo, sizeof(monthInfo));
}

void HeatMapStorage::_addSpaceMap(FILE *fp, const SGDateTime &dt, int objType, int dataType, const SGVector<char> &spaceMap)
{
    SGVector<double> heatMap(44 * 36, 0);
    
    if (dataType == 3)	/* float */
    {
        float *pInc = (float *)spaceMap.constData();
        double *pHeatMap = heatMap.data();
        
        for (int i = 0; i < heatMap.size(); i++)
        {
        	pHeatMap[i] = pInc[i];
		}
    }

    SGDate dtD(dt.date());
    int dayIdx = dtD.dayOfYear() - 1;
    int hour = dt.time().hour();
    int year, month, day;
    dtD.getDate(&year, &month, &day);

    uint32_t offset = sMapHourInfoOffset() + sMapInfoSize() * (dayIdx * 24 + hour);
    _addSpaceMapByOffset(fp, offset, year, objType, heatMap);

    offset = sMapDayInfoOffset() + sMapInfoSize() * dayIdx;
    _addSpaceMapByOffset(fp, offset, year, objType, heatMap);

    offset = sMapMonthInfoOffset() + sMapInfoSize() * (month - 1);
    _addSpaceMapByOffset(fp, offset, year, objType, heatMap);

    _addSpaceMapByOffset(fp, sMapYearInfoOffset(), year, objType, heatMap);
}

void HeatMapStorage::_addSpaceMapByOffset(FILE *fp, int offset, int year, int objType, const SGVector<double> &inc)
{
    SGVector<char> dat(sMapInfoSize());
    SpaceMapInfo_t *pMapInfo = (SpaceMapInfo_t *)dat.data();

    readData(fp, offset, dat.data(), dat.size());

    SGVector<double> sum(inc);
    double *pSum = sum.data();
    SpaceMap_t &map = pMapInfo->Map[objType];

    if (pMapInfo->Year[objType] != (uint32_t)year)
    {
        pMapInfo->Year[objType] = year;
        pMapInfo->Map[objType].Factor = 0;
    }
    else
    {
        for (int i = 0; i < sum.size(); i++)
        {
            pSum[i] += map.Factor * map.Heat[i];
		}
    }

    convert(sum, map);
    writeData(fp, offset, dat.constData(), dat.size());
}

bool HeatMapStorage::getMap(const SGDate &dt, int startHour, int endHour,
				  				int reportType, int objType, bool bGetSpaceMap,
				  				SGVector<char> &report)
{
	if (bGetSpaceMap)
	{
		return _getSpaceMap(dt, startHour, endHour, reportType, objType, report);
	}

	return _getTimeMap(dt, reportType, objType, report);
}


bool HeatMapStorage::_getTimeMap(const SGDate &dt, int reportType, int objType, SGVector<char> &report)
{
    report.fill(0, sizeof(HeatMapReportInfo));

    HeatMapReportInfo *pReport = (HeatMapReportInfo *)report.data();
    pReport->ReportType = reportType;
    pReport->ObjType = objType;

    if (!m_bInitOk || \
    	reportType < 0 || \
    	reportType >= HMRT_ReportCount || \
    	objType < 0 || \
    	objType >= HMOT_Count)
    {
        return false;
	}

    pthread_rwlock_rdlock(&mLocker);

    FILE *fp = fopen(mFName.constData(), "rb");
    if (!fp)
    {
        pthread_rwlock_unlock(&mLocker);
        return false;
    }

    uint32_t year = dt.year();

    uint64_t timeHeatMap[31];
    rs_memset_s(timeHeatMap, sizeof(timeHeatMap), 0, sizeof(timeHeatMap));
	
    if (reportType == HMRT_DailyReport)
    {
        SGVector<char> dat(tMapHourInfoSize());
        int dayIdx = dt.dayOfYear() - 1;
        uint32_t offset = tMapHourInfoOffset() + tMapHourInfoSize() * dayIdx;
        readData(fp, offset, dat.data(), dat.size());
        TimeMapInfo_t *pHInfo = (TimeMapInfo_t *)dat.data();

        pReport->Count = 24;
        if (pHInfo->Year[objType] == year)
        {
            for (int h = 0; h < pReport->Count; h++)
            {
                timeHeatMap[h] = pHInfo->Map[h].ObjCnt[objType];
			}
        }
    }
    else if (reportType == HMRT_WeekReport)
    {
        SGDate firstDay(dt.addDays(-dt.dayOfWeek() + 1));
        int dayIdx = firstDay.dayOfYear() - 1;
        uint32_t offset = tMapDayInfoOffset() + tMapDayInfoSize() * dayIdx;
        SGVector<char> dat(tMapDayInfoSize() * 7);
        readData(fp, offset, dat.data(), dat.size());
        TimeMapInfo_t *pDInfo = (TimeMapInfo_t *)dat.data();

        pReport->Count = 7;
		
        for (int d = 0; d < pReport->Count; d++)
        {
            const TimeMapInfo_t &dayInfo = pDInfo[d];
            if (dayInfo.Year[objType] != year)
            {
                continue;
			}

            timeHeatMap[d] = dayInfo.Map[0].ObjCnt[objType];
        }
    }
    else if (reportType == HMRT_MonthReport)
    {
        int y, m, d;
        dt.getDate(&y, &m, &d);
        SGDate firstD(y, m, 1);
        
        int dayCnt = firstD.daysInMonth();
        uint32_t offset = tMapDayInfoOffset() + tMapDayInfoSize() * (firstD.dayOfYear() - 1);
        SGVector<char> dat(tMapDayInfoSize() * dayCnt);
        
        readData(fp, offset, dat.data(), dat.size());
        
        TimeMapInfo_t *pDInfo = (TimeMapInfo_t *)dat.data();

        pReport->Count = dayCnt;
		
        for (int d = 0; d < pReport->Count; d++)
        {
            const TimeMapInfo_t &dayInfo = pDInfo[d];
            if (dayInfo.Year[objType] != year)
            {
                continue;
			}

            timeHeatMap[d] = dayInfo.Map[0].ObjCnt[objType];
        }
    }
    else if (reportType == HMRT_YearReport)
    {
        uint32_t offset = tMapMonthInfoOffset();
        SGVector<char> dat(tMapMonthInfoSize() * 12);
        
        readData(fp, offset, dat.data(), dat.size());
        
        TimeMapInfo_t *pMInfo = (TimeMapInfo_t *)dat.data();

        pReport->Count = 12;
        
        for (int m = 0; m < pReport->Count; m++)
        {
            const TimeMapInfo_t &monthInfo = pMInfo[m];
            if (monthInfo.Year[objType] != year)
            {
                continue;
			}

            timeHeatMap[m] = monthInfo.Map[0].ObjCnt[objType];
        }
    }

    TimeMapGlobal_t tGlob;
    readData(fp, tMapGlobalOffset(), &tGlob, sizeof(tGlob));

    fclose(fp);

    pthread_rwlock_unlock(&mLocker);

    uint32_t refObjCnt = 0;
    for (int i = 0; i < 2; i++)
    {
        if (tGlob.Year[i][objType] == (uint32_t)year)
        {
            refObjCnt = tGlob.RefObjCnt[i][objType];
            break;
        }
    }

    uint64_t maxVal = 0;
    for (uint8_t i = 0; i < pReport->Count; i++)
    {
        if (timeHeatMap[i] > maxVal)
        {
            maxVal = timeHeatMap[i];
		}
    }

    float factor = float(refObjCnt) / maxVal;
    for (uint8_t i = 0; i < pReport->Count; i++)
    {
        pReport->TimeHeatMap[i] = timeHeatMap[i] * factor;
    }

    return true;
}

bool HeatMapStorage::_getSpaceMap(const SGDate &dt, int startHour, int endHour,
                                  int reportType, int objType,
                                  SGVector<char> &report)
{
    int mapBytes = 44 * 36;
    report.fill(0, sizeof(HeatMapReportInfo) + mapBytes);

    HeatMapReportInfo *pReport = (HeatMapReportInfo *)report.data();
    pReport->ReportType = reportType;
    pReport->ObjType = objType;
    pReport->MapWidth = 44;
    pReport->MapHeight = 36;
    pReport->SpaceMapBytes = mapBytes;
    pReport->bIsSpaceMap = true;

    if (!m_bInitOk || \
    	reportType < 0 || \
    	reportType >= HMRT_ReportCount || \
    	objType < 0 || \
    	objType >= HMOT_Count || \
    	startHour < 0 || \
    	endHour < 0 || \
    	startHour > endHour || \
    	endHour > 23)
    {
        return false;
	}

    pthread_rwlock_rdlock(&mLocker);

    FILE *fp = fopen(mFName.constData(), "rb");
    if (!fp)
    {
        pthread_rwlock_unlock(&mLocker);
        return false;
    }

    if (reportType == HMRT_DailyReport && (startHour != 0 || endHour != 23))
    {
        reportType = HMRT_HourReport;
	}

    uint32_t year = dt.year();

    if (reportType == HMRT_HourReport)
    {
        int dayIdx = dt.dayOfYear() - 1;
        int hourCnt = endHour - startHour + 1;
        SGVector<char> dat(sMapInfoSize() * hourCnt);
        uint32_t offset = sMapHourInfoOffset() + sMapInfoSize() * (dayIdx * 24 + startHour);
        
        readData(fp, offset, dat.data(), dat.size());
        
        SpaceMapInfo_t *pHInfo = (SpaceMapInfo_t *)dat.data();

        SGVector<double> hourSum(mapBytes, 0);
        double *pHSum = hourSum.data();
        
        for (int h = 0; h < hourCnt; h++)
        {
            bool bValid = pHInfo[h].Year[objType] == year;
            const SpaceMap_t &map = pHInfo[h].Map[objType];
            
            for (int c = 0; c < hourSum.size(); c++)
            {
                pHSum[c] += bValid ? map.Heat[c] * map.Factor : 0;
			}
        }
        
        convert(hourSum, pReport->Data);
    }
    else if (reportType == HMRT_DailyReport)
    {
        uint32_t offset = sMapDayInfoOffset() + sMapInfoSize() * (dt.dayOfYear() - 1);
        _getSpaceMapByOffset(fp, offset, year, objType, pReport);
    }
    else if (reportType == HMRT_WeekReport)
    {
        SGDate firstD(dt.addDays(-dt.dayOfWeek()));
        int dayIdx = firstD.dayOfYear() - 1;
        SGVector<char> dat(sMapInfoSize() * 7);
        uint32_t offset = sMapDayInfoOffset() + sMapInfoSize() * dayIdx;
        
        readData(fp, offset, dat.data(), dat.size());
        
        SpaceMapInfo_t *pDInfo = (SpaceMapInfo_t *)dat.data();

        SGVector<double> weekSum(mapBytes, 0);
        double *pWSum = weekSum.data();
        
        for (int d = 0; d < 7; d++)
        {
            bool bValid = pDInfo[d].Year[objType] == year;
            const SpaceMap_t &map = pDInfo[d].Map[objType];
            
            for (int i = 0; i < weekSum.size(); i++)
            {
                pWSum[i] += bValid ? map.Heat[i] * map.Factor : 0;
			}
        }
        
        convert(weekSum, pReport->Data);
    }
    else if (reportType == HMRT_MonthReport)
    {
        uint32_t offset = sMapMonthInfoOffset() + sMapInfoSize() * (dt.month() - 1);
        _getSpaceMapByOffset(fp, offset, year, objType, pReport);
    }
    else if (reportType == HMRT_YearReport)
    {
        _getSpaceMapByOffset(fp, sMapYearInfoOffset(), year, objType, pReport);
    }

    fclose(fp);

    pthread_rwlock_unlock(&mLocker);

    return true;
}

void HeatMapStorage::_getSpaceMapByOffset(FILE *fp, int offset, int year, int objType,
                                          HeatMapReportInfo *pReport)
{
    SGVector<char> dat(sMapInfoSize());
    const SpaceMapInfo_t *pInfo = (SpaceMapInfo_t *)dat.constData();
    
    readData(fp, offset, dat.data(), dat.size());

    if (pInfo->Year[objType] == (uint32_t)year)
    {
        const SpaceMap_t &map = pInfo->Map[objType];
        int cellCnt = pReport->MapWidth * pReport->MapHeight;
        
        for (int c = 0; c < cellCnt; c++)
        {
            pReport->Data[c] = (map.Heat[c] >> 8) & 0xff;
		}
    }
}

void HeatMapStorage::convert(const SGVector<double> &dblMap, SpaceMap_t &map)
{
    const double *pDblMap = dblMap.constData();
    double maxVal = 0;
    
    for (int i = 0; i < dblMap.size(); i++)
    {
        if (pDblMap[i] > maxVal)
        {
            maxVal = pDblMap[i];
		}
    }

    map.Factor = maxVal / 65535.0;
    
    for (int i = 0; i < dblMap.size(); i++)
    {
        map.Heat[i] = ::round(pDblMap[i] / map.Factor);
	}
}

void HeatMapStorage::convert(const SGVector<double> &dblMap, uint8_t *pU8Map)
{
    const double *pDblMap = dblMap.constData();
    double maxVal = 0;
    
    for (int i = 0; i < dblMap.size(); i++)
    {
        if (pDblMap[i] > maxVal)
        {
            maxVal = pDblMap[i];
		}
    }

    double factor = maxVal / 255.0;
    
    for (int i = 0; i < dblMap.size(); i++)
    {
        pU8Map[i] = ::round(pDblMap[i] / factor);
	}
}

uint32_t HeatMapStorage::storageTotalBytes() const
{
    return sMapHourInfoOffset() + 366 * 24 * sMapInfoSize();
}

SGString HeatMapStorage::fileName() const
{
    RS_S8 filename[50] = {0};

	rs_sprintf_s(filename, sizeof(filename), "%s/heatmap-data/ch%d.dat", EXTEND_MOUNT_DIR, mChn+1);
	
    return SGString(filename);
}

const char *HeatMapStorage::fileTag() const
{
    return "heatmap-data";
}
