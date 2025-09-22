#ifdef _SUPPORT_STREAM_THUMBNAIL_

#ifndef __THUMBNAILMANAGE_H__
#define __THUMBNAILMANAGE_H__

#include "RSFrame.h"
#include "commondef.h"
#include "rslock.h"
#include <memory>
#include <list>
#include <vector>


struct ThumbnailData_S
{
    RSFrameHead stFrameHead;      
    std::vector<char> vImageData; 
};

class ThumbnailManage
{
public:
    static ThumbnailManage *Instance()
    {
        static ThumbnailManage obj;
        return &obj;
    }

    void AddThumbnailData(int s32Chn, std::shared_ptr<ThumbnailData_S> pstThumbnailData);
    std::shared_ptr<ThumbnailData_S> GetThumbnailData(int s32Chn, const unsigned long long u64FrameTime, const unsigned int u32FrameNo);
    std::shared_ptr<ThumbnailData_S> GetLatestThumbnailData(int s32Chn);

private:
    std::list<std::shared_ptr<ThumbnailData_S>> m_lstThumbnailData[MAX_CHN_NUM];
    RsMuteLock m_ThumbnailDataLock[MAX_CHN_NUM];
};

#endif
#endif
