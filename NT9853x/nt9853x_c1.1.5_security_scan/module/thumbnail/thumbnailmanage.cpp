#ifdef _SUPPORT_STREAM_THUMBNAIL_

#include "thumbnailmanage.h"
#include "RSFrame.h"
#include "rs_securec.h"

#define MAX_THUMBNAIL_NUM 15 

void ThumbnailManage::AddThumbnailData(int s32Chn, std::shared_ptr<ThumbnailData_S> pstThumbnailData)
{
    RsMuteLock::RsObjLock Lock(m_ThumbnailDataLock[s32Chn]);

    
    if (m_lstThumbnailData[s32Chn].size() >= MAX_THUMBNAIL_NUM)
    {
        m_lstThumbnailData[s32Chn].pop_front();
    }

    m_lstThumbnailData[s32Chn].push_back(pstThumbnailData);
}

std::shared_ptr<ThumbnailData_S> ThumbnailManage::GetThumbnailData(int s32Chn, const unsigned long long u64FrameTime, const unsigned int u32FrameNo)
{
    RsMuteLock::RsObjLock Lock(m_ThumbnailDataLock[s32Chn]);

    for (auto iter = m_lstThumbnailData[s32Chn].begin(); iter != m_lstThumbnailData[s32Chn].end(); iter++)
    {
        std::shared_ptr<ThumbnailData_S> pstThumbnailData = *iter;

        if ((u64FrameTime == pstThumbnailData->stFrameHead.Time) ||
            (u32FrameNo == pstThumbnailData->stFrameHead.FrameNo))
        {
            return pstThumbnailData;
        }
    }

    CDEBUG(DBG_COLOR_RED, "[CH%d] Not match thumbnail data, u64FrameTime = %llu, u32FrameNo = %u",
           s32Chn + 1, u64FrameTime, u32FrameNo);

    return NULL;
}

std::shared_ptr<ThumbnailData_S> ThumbnailManage::GetLatestThumbnailData(int s32Chn)
{
    RsMuteLock::RsObjLock Lock(m_ThumbnailDataLock[s32Chn]);

    auto iter = m_lstThumbnailData[s32Chn].cbegin();
    if (iter == m_lstThumbnailData[s32Chn].end())
    {
        CDEBUG(DBG_COLOR_RED, "[CH%d] No thumbnail data");
        return NULL;
    }

    return *iter;
}
#endif
