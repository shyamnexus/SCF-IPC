#include "cloudimagesnaper.h"
#include "snapfunctions.h"

CloudImageSnaper *CloudImageSnaper::m_pSelf = NULL;

void CloudImageSnaper::Init()
{
    if (m_pSelf)
    {
        return;
	}
	
    m_pSelf = new CloudImageSnaper;
}

CloudImageSnaper::CloudImageSnaper() : TaskQueue(MAX_CHN_NUM * 3)
{
    m_pSelf = this;
}

void CloudImageSnaper::_snapImage(int chn)
{
    SnapTask *pTask = new SnapTask;
    pTask->ChnIndex = chn;
    TaskQueue::addTask(pTask);
}

void CloudImageSnaper::_snapImage(const std::vector<int> chns)
{
    for (size_t i = 0; i < chns.size(); i++)
    {
        SnapTask *pTask = new SnapTask;
        pTask->ChnIndex = chns[i];
        TaskQueue::addTask(pTask);
    }
}

#if defined(CLOUDSTORAGEV2)
int CloudImageSnaper::processTask(TaskQueue::Task *t)
{
    SnapTask *pTask = static_cast<SnapTask *>(t);
    
    return CloudSnapJpg(pTask->ChnIndex) == 0;
}
#endif
