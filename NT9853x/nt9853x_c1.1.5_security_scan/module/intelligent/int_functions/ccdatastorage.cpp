#include "ccdatastorage.h"
#include "taskqueue.h"
#include "rs_securec.h"

CcDataStorage::CcDataStorage(int chn, TaskQueue *pTQ) : StorageBase(chn, pTQ)
{
    init(true);
}

void CcDataStorage::add(const SGDateTime &dt, int objType, int inInc, int outInc)
{
    m_pTQ->asyncCall(std::bind(&CcDataStorage::_add, this, dt, objType, inInc, outInc));
}

bool CcDataStorage::getReport(const SGDateTime &dt, int reportType, int objType, CCReportInfo &info)
{
    rs_memset_s(&info, sizeof(info), 0, sizeof(info));
    info.Chn = mChn;
    info.ObjType = objType;

    if (!m_bInitOk || \
    	reportType < 0 || \
    	reportType >= CCRT_ReportCount || \
    	objType < 0 || \
    	objType >= CCOT_Count)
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
	
    SGDate dtD(dt.date());
    uint32_t year = dtD.year();

    if (reportType == CCRT_DailyReport)
    {
        SGVector<char> dat(hourInfoSize());
        int dayIdx = dtD.dayOfYear() - 1;
        uint32_t offset = hourInfoOffset() + hourInfoSize() * dayIdx;
        
        readData(fp, offset, dat.data(), dat.size());
		
        DataInfo_t *pHInfo = (DataInfo_t *)dat.data();

        info.Count = 24;
        info.ReportType = CCRT_DailyReport;

        if (pHInfo->Year[objType] == year)
        {
            for (int h = 0; h < info.Count; h++)
            {
                rs_memcpy_s(info.Num[h], sizeof(info.Num[h]), pHInfo->Dat[h].Count[objType], sizeof(info.Num[h]));
			}
        }
    }
    else if (reportType == CCRT_WeekReport)
    {
        SGDate firstDay(dtD.addDays(-dtD.dayOfWeek() + 1));
        int dayIdx = firstDay.dayOfYear() - 1;
        uint32_t offset = dayInfoOffset() + dayInfoSize() * dayIdx;
        SGVector<char> dat(dayInfoSize() * 7);
        
        readData(fp, offset, dat.data(), dat.size());
        
        DataInfo_t *pDInfo = (DataInfo_t *)dat.data();

        info.Count = 7;
        info.ReportType = CCRT_WeekReport;

        for (int d = 0; d < info.Count; d++)
        {
            if (pDInfo[d].Year[objType] != year)
            {
                continue;
			}

            rs_memcpy_s(info.Num[d], sizeof(info.Num[d]), pDInfo[d].Dat[0].Count[objType], sizeof(info.Num[d]));
        }
    }
    else if (reportType == CCRT_MonthReport)
    {
        int y, m, d;
        dtD.getDate(&y, &m, &d);
        SGDate firstD(y, m, 1);
        int dayCnt = firstD.daysInMonth();
        uint32_t offset = dayInfoOffset() + dayInfoSize() * (firstD.dayOfYear() - 1);
        SGVector<char> dat(dayInfoSize() * dayCnt);
        
        readData(fp, offset, dat.data(), dat.size());
        
        DataInfo_t *pDInfo = (DataInfo_t *)dat.data();

        info.Count = dayCnt;
        info.ReportType = CCRT_MonthReport;

        for (int d = 0; d < info.Count; d++)
        {
            if (pDInfo[d].Year[objType] != year)
            {
                continue;
			}

            rs_memcpy_s(info.Num[d], sizeof(info.Num[d]), pDInfo[d].Dat[0].Count[objType], sizeof(info.Num[d]));
        }
    }
    else if (reportType == CCRT_YearReport)
    {
        uint32_t offset = monthInfoOffset();
        SGVector<char> dat(monthInfoSize() * 12);
        
        readData(fp, offset, dat.data(), dat.size());
        
        DataInfo_t *pMInfo = (DataInfo_t *)dat.data();

        info.Count = 12;
        info.ReportType = CCRT_YearReport;

        for (int m = 0; m < info.Count; m++)
        {
            if (pMInfo[m].Year[objType] != year)
            {
                continue;
			}

            rs_memcpy_s(info.Num[m], sizeof(info.Num[m]), pMInfo[m].Dat[0].Count[objType], sizeof(info.Num[m]));
        }
    }

    fclose(fp);

    pthread_rwlock_unlock(&mLocker);

    return true;
}

void CcDataStorage::_add(const SGDateTime &dt, int objType, int inInc, int outInc)
{
    pthread_rwlock_wrlock(&mLocker);

    if (!m_bInitOk || !exist(mFName))
    {
        init(true);
	}

    if (!m_bInitOk || objType >= CCOT_Count || inInc < 0 || outInc < 0)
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
	
    SGDate dtD(dt.date());
    SGTime dtT(dt.time());
    int dayIdx = dtD.dayOfYear() - 1;
    uint32_t year = dtD.year();
    int month = dtD.month();
    int hour = dtT.hour();

    uint32_t offset = hourInfoOffset() + hourInfoSize() * dayIdx;

    SGVector<char> dat(hourInfoSize());
    
    readData(fp, offset, dat.data(), dat.size());

    bool bAllHourChanged = false;
    DataInfo_t *pHInfo = (DataInfo_t *)dat.data();
    
    if (pHInfo->Year[objType] != year)
    {
        pHInfo->Year[objType] = year;
        
        for (int h = 0; h < 24; h++)
        {
            pHInfo->Dat[h].Count[objType][CCCT_CrossIn] = 0;
            pHInfo->Dat[h].Count[objType][CCCT_CrossOut] = 0;
            bAllHourChanged = true;
        }
    }

    pHInfo->Dat[hour].Count[objType][CCCT_CrossIn] += inInc;
    pHInfo->Dat[hour].Count[objType][CCCT_CrossOut] += outInc;

    if (bAllHourChanged)
    {
        writeData(fp, offset, dat.constData(), dat.size());
    }
    else
    {
        char *pWPos = (char *)(pHInfo->Dat + hour);
        uint32_t wOffset = offset + pWPos - dat.constData();
        writeData(fp, wOffset, pWPos, sizeof(Data_t));
        
    }

    offset = dayInfoOffset() + dayInfoSize() * dayIdx;
    DataInfo_t dayInfo;
    
    readData(fp, offset, &dayInfo, sizeof(dayInfo));

    if (dayInfo.Year[objType] != year)
    {
        dayInfo.Year[objType] = year;
        dayInfo.Dat[0].Count[objType][CCCT_CrossIn] = 0;
        dayInfo.Dat[0].Count[objType][CCCT_CrossOut] = 0;

        for (int h = 0; h < 24; h++)
        {
            const Data_t &hd = pHInfo->Dat[h];
            dayInfo.Dat[0].Count[objType][CCCT_CrossIn] += hd.Count[objType][CCCT_CrossIn];
            dayInfo.Dat[0].Count[objType][CCCT_CrossOut] += hd.Count[objType][CCCT_CrossOut];
        }
    }
    else
    {
        dayInfo.Dat[0].Count[objType][CCCT_CrossIn] += inInc;
        dayInfo.Dat[0].Count[objType][CCCT_CrossOut] += outInc;
    }

    writeData(fp, offset, &dayInfo, sizeof(dayInfo));

    offset = monthInfoOffset() + monthInfoSize() * (month - 1);
    DataInfo_t monthInfo;
    
    readData(fp, offset, &monthInfo, sizeof(monthInfo));

    if (monthInfo.Year[objType] != year)
    {
        monthInfo.Year[objType] = year;
        monthInfo.Dat[0].Count[objType][CCCT_CrossIn] = 0;
        monthInfo.Dat[0].Count[objType][CCCT_CrossOut] = 0;

        int y, m, d;
        dtD.getDate(&y, &m, &d);
        SGDate firstD(y, m, 1);
        int dayCnt = firstD.daysInMonth();
        uint32_t off = dayInfoOffset() + dayInfoSize() * (firstD.dayOfYear() - 1);
        dat.resize(dayInfoSize() * dayCnt);
        
        readData(fp, off, dat.data(), dat.size());

        DataInfo_t *pMInfo = (DataInfo_t *)dat.data();
        
        for (int m = 0; m < dayCnt; m++)
        {
            const Data_t &md = pMInfo[m].Dat[0];
            monthInfo.Dat[0].Count[objType][CCCT_CrossIn] += md.Count[objType][CCCT_CrossIn];
            monthInfo.Dat[0].Count[objType][CCCT_CrossOut] += md.Count[objType][CCCT_CrossOut];
        }
    }
    else
    {
        monthInfo.Dat[0].Count[objType][CCCT_CrossIn] += inInc;
        monthInfo.Dat[0].Count[objType][CCCT_CrossOut] += outInc;
    }

    writeData(fp, offset, &monthInfo, sizeof(monthInfo));

    fclose(fp);

    pthread_rwlock_unlock(&mLocker);
}

uint32_t CcDataStorage::storageTotalBytes() const
{
    return hourInfoOffset() + 366 * hourInfoSize();
}

SGString CcDataStorage::fileName() const
{
	RS_S8 filename[50] = {0};

	rs_sprintf_s(filename, sizeof(filename), "%s/cross-count-data/ch%d.dat", EXTEND_MOUNT_DIR, mChn+1);
	
    return SGString(filename);
}

const char *CcDataStorage::fileTag() const
{
    return "cross-counting-data";
}
