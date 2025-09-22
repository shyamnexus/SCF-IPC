#include "statisticsmanager.h"
#include "timerpool.h"
#include "mainthread.h"

StatisticsManager *StatisticsManager::m_pSelf = NULL;

void StatisticsManager::init()
{
    if (m_pSelf)
    {
        return;
	}
	
    m_pSelf = new StatisticsManager;
}

void StatisticsManager::addCcData(int chn, const SGDateTime &dt, int objType, int inInc, int outInc)
{
    asyncCall(std::bind(&StatisticsManager::_addCcData, this, chn, dt, objType, inInc, outInc));
}

void StatisticsManager::_addCcData(int chn, const SGDateTime &dt, int objType, int inInc, int outInc)
{
    if (chn < 0 || chn >= (int)mCcWriter.size())
    {
    	return;
	}

	mCcWriter[chn]->add(dt, objType, inInc, outInc);
		
	SGMutexLocker locker(&mParaLocker);

	SGTime ct(dt.time());

	CCRealTimeInfo *pCcRt = mCcChnInfo[chn];
	
	if (!pCcRt->bEnabled || pCcRt->ObjType != objType || ct < pCcRt->StartTime || ct > pCcRt->EndTime)
	{
		return;
	}

	_addCcRTInfo(pCcRt, inInc, outInc);
}

void StatisticsManager::_addCcRTInfo(CCRealTimeInfo *pCcRt, int &inInc, int &outInc)
{
    pCcRt->EnterCnt += inInc;
    pCcRt->ExitCnt += outInc;
    
    if (pCcRt->ExitCnt > pCcRt->EnterCnt)
    {
        int exceedCnt = pCcRt->ExitCnt - pCcRt->EnterCnt;
        outInc -= exceedCnt;
        pCcRt->ExitCnt = pCcRt->EnterCnt;
    }
    
    pCcRt->StayCnt = pCcRt->EnterCnt - pCcRt->ExitCnt;
    
    RS_S32 available = pCcRt->Capacity - RS_S32(pCcRt->StayCnt);
    
    pCcRt->AvailableCnt = available >= 0 ? available : 0;
}

bool StatisticsManager::getCcReport(int chn, const SGDateTime &dt, int reportType, int objType, CCReportInfo &info)
{
    if (chn < 0 || chn >= (int)mCcWriter.size())
    {
        return false;
	}

    return mCcWriter[chn]->getReport(dt, reportType, objType, info);
}

void StatisticsManager::addHeatMap(int chn, const SGDateTime &dt, int objType,uint32_t objCnt, int w, int h,
										int dataType, const SGVector<char> &spaceMap)
{
	if (chn < 0 || chn >= (int)mHMWriter.size())
	{
		return;
	}

	mHMWriter[chn]->add(dt, objType, objCnt, w, h, dataType, spaceMap);
}

bool StatisticsManager::getHeatMapReport(int chn, const SGDate &dt, int startHour, int endHour, int reportType, int objType,
                                         		bool bGetSpaceMap, SGVector<char> &report)
{
    if (chn < 0 || chn >= (int)mHMWriter.size())
    {
        return false;
	}

    return mHMWriter[chn]->getMap(dt, startHour, endHour, reportType, objType, bGetSpaceMap, report);
}

StatisticsManager::StatisticsManager()
    : TaskQueue(), mCcWriter(MAX_CHN_NUM, NULL), mHMWriter(MAX_CHN_NUM, NULL), mCcChnInfo(MAX_CHN_NUM, NULL)
{
    for (size_t i = 0; i < mCcWriter.size(); i++)
    {
        mCcWriter[i] = new CcDataStorage(i, this);
	}

    for (size_t i = 0; i < mHMWriter.size(); i++)
    {
        mHMWriter[i] = new HeatMapStorage(i, this);
	}

	for (size_t i = 0; i < mCcChnInfo.size(); i++)
	{
        mCcChnInfo[i] = new CCRealTimeInfo(i);
        mCcChnInfo[i]->Chns.append(i);
    }
}

