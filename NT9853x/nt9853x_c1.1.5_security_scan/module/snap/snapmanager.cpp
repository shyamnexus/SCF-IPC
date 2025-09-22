#include <sys/mount.h>
#include <sys/stat.h>
#include <hl/call_stack.h>
#include "snapmanager.h"
#include "commonfunc.h"
#include "timerpool.h"
#include "commondebug.h"

//////////////////////////////////////////////////////////////////////////////
#if defined(USE_OPTIMIZED_IMAGECACHE)
ImagesCache *ImagesCache::m_pSelf = NULL;

static void watchingImgCacheCb(quint32/*timer_id*/ iTmId, ImagesCache::CacheNode *pstNode)
{
    if (ImagesCache::TryReleaseNode(pstNode))
    {
        TimerPool::killTimer(iTmId);
	}
}

void ImagesCache::Init()
{
    if (m_pSelf)
    {
        return;
	}

    m_pSelf = new ImagesCache;
}

ImagesCache::ImagesCache()
{
    pthread_mutex_init(&mListLocker, NULL);
}

ImagesCache::~ImagesCache()
{
    pthread_mutex_lock(&mListLocker);

    for (int i = 0; i < mCacheNodes.size(); i++)
    {
        TimerPool::killTimer(mCacheNodes[i]->iTmId);
        delete mCacheNodes[i];
    }

    mCacheNodes.clear();

    pthread_mutex_unlock(&mListLocker);
}

ImagesCache::CacheNode *ImagesCache::_takeNode(int bytes)
{
    static int sTotaolCacheSize = 0;

    pthread_mutex_lock(&mListLocker);
    CacheNode *pNode = NULL;
    int curCacheSize = 0;
    int nodeCount = 0;
    int t_old_sz = 0;
    
    t_old_sz = mCacheNodes.size();
    for (int i = 0; i < mCacheNodes.size(); i++)
    {
        curCacheSize += mCacheNodes[i]->CacheData.size();
        if (mCacheNodes[i]->InUsing)
        {
            continue;
		}
		
        if (!pNode)
        {
            pNode = mCacheNodes[i];
        }
        else
        {
            int sizeB = pNode->CacheData.size();
            if (sizeB == bytes)
            {
                break;
			}
			
            int sizeN = mCacheNodes[i]->CacheData.size();
            if (sizeN >= bytes && sizeN < sizeB)
            {
                pNode = mCacheNodes[i];
			}
        }
    }

    if (pNode)
    {
        if (pNode->CacheData.size() == bytes)
        {
            resetTimer(pNode);
        }
        else if (pNode->CacheData.size() < bytes)
        {
            int oldSize = pNode->CacheData.size();
            pNode->CacheData.resize(bytes);
            curCacheSize += pNode->CacheData.size() - oldSize;
        }
    }
    else
    {
        pNode = new CacheNode;
        pNode->CacheData.resize(bytes);
        mCacheNodes.append(pNode);
        curCacheSize += pNode->CacheData.size();
        startTimer(pNode);
    }
    
    pNode->InUsing = true;
    nodeCount = mCacheNodes.size();
    pthread_mutex_unlock(&mListLocker);

    if (curCacheSize > sTotaolCacheSize)
    {
        sTotaolCacheSize = curCacheSize;
        DEBUG("[ImagesCache]: Take node, total cache size: %d(bytes), node count:%d \n", curCacheSize, nodeCount);
    }

    return pNode;
}

void ImagesCache::_releaseNode(ImagesCache::CacheNode *pNode)
{
    if (!pNode)
    {
        return;
	}

    pthread_mutex_lock(&mListLocker);
    pNode->InUsing = false;
    pthread_mutex_unlock(&mListLocker);
}

bool ImagesCache::_tryReleaseNode(CacheNode *pNode)
{
    if (NULL == pNode)
    {
        return true;
	}

    bool btmpRet = false;
    pthread_mutex_lock(&mListLocker);
    
    if (false == pNode->InUsing)
    {
	int del_sz = 0;

	del_sz = pNode->CacheData.size();
        for (int i = 0; i < mCacheNodes.size(); i++)
        {
            if (pNode == mCacheNodes[i])
            {
                mCacheNodes.removeAt(i);
                break;
            }
        }

        delete pNode;
        pNode = NULL;
        btmpRet = true;

        int itmpSize = 0;
        
        for (int i = 0; i < mCacheNodes.size(); i++)
        {
            itmpSize += mCacheNodes[i]->CacheData.size();
		}
        DEBUG("[ImagesCache]: Try release node, total cache size: %d(bytes), node count:%d \n", itmpSize, mCacheNodes.size());
    }
    pthread_mutex_unlock(&mListLocker);
    return btmpRet;
}

void ImagesCache::startTimer(ImagesCache::CacheNode *pstNode)
{
    if (pstNode)
    {
        pstNode->iTmId = TimerPool::startTimer(/*180000*/10*1000, std::bind(watchingImgCacheCb, std::placeholders::_1, pstNode));
	}
}

void ImagesCache::resetTimer(ImagesCache::CacheNode *pstNode)
{
    if (pstNode)
    {
        TimerPool::resetTimer(pstNode->iTmId);
	}
}

//////////////////////////////////////////////////////////////////////////////
ImageBuffer::ShareData ImageBuffer::ShareData::shared_null = { Q_BASIC_ATOMIC_INITIALIZER(1), NULL, 0 };
ImageBuffer::ImageBuffer(int bufSize)
{
    createData();
    m_pD->pNode = ImagesCache::TakeNode(bufSize);
    m_pD->size = bufSize;
}

ImageBuffer::~ImageBuffer()
{
    releaseData();
}

void ImageBuffer::resize(int newSize)
{
    releaseData();
    createData();

    m_pD->pNode = ImagesCache::TakeNode(newSize);
    m_pD->size = newSize;
}

void ImageBuffer::clear()
{
    releaseData();

    m_pD = &ShareData::shared_null;
    m_pD->ref.ref();
}

ImageBuffer &ImageBuffer::operator =(const ImageBuffer &o)
{
    releaseData();

    m_pD = o.m_pD;
    m_pD->ref.ref();

    return *this;
}

void ImageBuffer::createData()
{
    m_pD = new ShareData;
    m_pD->ref = 1;
    m_pD->size = 0;
    m_pD->pNode = NULL;
}

void ImageBuffer::releaseData()
{
    if (!m_pD->ref.deref())
    {
        if (m_pD->pNode)
        {
            ImagesCache::ReleaseNode(m_pD->pNode);
		}

        delete m_pD;
        m_pD = NULL;
    }
}
#endif


////////////////////////////////////////////////////////////////////////////////
void watchingSnapCacheCb(timer_id /*iTmId*/)
{
    SnapManager::ReleaseCache();
}


SnapManager *SnapManager::m_pSelf = NULL;

void SnapManager::Init(_SnapCallBack pSnapFunc, int MaxChnCount, u_int MaxCacheSize)
{
    if (m_pSelf)
    {
        return;
	}

    MakeDirectory(TMPFS_MOUNT_DIR);
    umount(TMPFS_MOUNT_DIR);
    mount("tmpfs", TMPFS_MOUNT_DIR, "tmpfs", MS_SYNCHRONOUS, MAX_SNAP_DIR_SIZE);

#if defined(USE_OPTIMIZED_IMAGECACHE)
    ImagesCache::Init();
#endif
    m_pSelf = new SnapManager(pSnapFunc, MaxChnCount, MaxCacheSize);
}

void SnapManager::decomparessKey(quint32 key, int &w, int &h, quint8 &quality,
                                 bool &equalRatio)
{
    w = key >> 20;
    h = (key >> 8) & 0xfff;
    quality = (key >> 1) & 0x7f;
    equalRatio = key & 0x1;
}

SnapManager::~SnapManager()
{
    for (size_t ci = 0; ci < mSnapInfo.size(); ci++)
    {
        delete mSnapInfo[ci];
	}

    mSnapInfo.clear();

    pthread_mutex_destroy(&mCacheSizeLocker);
}

SnapManager::SnapManager(_SnapCallBack pSnapFunc, int MaxChnCount, u_int MaxCacheSize)
    : m_pSnapFunc(pSnapFunc), mCacheSize(0), mMaxCacheSize(MaxCacheSize)
{
    for (int ci = 0; ci < MaxChnCount; ci++)
    {
        SnapInfo *pInfo = new SnapInfo(ci);
        mSnapInfo.push_back(pInfo);
    }

    pthread_mutex_init(&mCacheSizeLocker, NULL);

    mpDelCacheTimeTask = new TaskQueue(20, "SnapDelCacheTask");
    TimerPool::startTimer(20000, watchingSnapCacheCb, mpDelCacheTimeTask);
}

bool SnapManager::imageData(SnapBuffer &buf, RSFrameHead &head, int chn, int w,
                            int h, int quality, bool equalRatio)
{
    if (!m_pSnapFunc)
    {
        return false;
	}

    if (chn < 0 || chn >= (int)mSnapInfo.size())
    {
        return false;
	}

    pthread_mutex_lock(&mCacheSizeLocker);
    bool bCacheFull = mCacheSize >= mMaxCacheSize;
    pthread_mutex_unlock(&mCacheSizeLocker);

    if (bCacheFull)
    {
        _releaseCache();
        pthread_mutex_lock(&mCacheSizeLocker);
        bCacheFull = mCacheSize >= mMaxCacheSize;
        pthread_mutex_unlock(&mCacheSizeLocker);
    }

    quint32 key = makeKey(w, h, quality, equalRatio);

    if (bCacheFull)
    {
        if (m_pSnapFunc(buf, head, chn, key))
        {
            return true;
		}
		
        return false;
    }

    SnapInfo *pInfo = mSnapInfo[chn];
    int tryCnt = 0;
    while (1)
    {
        pInfo->lockForRead();
        SnapData *pSData = pInfo->mCaches.value(key, NULL);
        if (pSData)
        {
            if (!pSData->Data.empty() && !imageOutOfDate(pSData))
            {
                buf = pSData->Data;
                head = pSData->FrameHead;
                pInfo->unlock();
                return true;
            }
        }
        pInfo->unlock();

        if (tryCnt >= 2)
        {
            break;
		}

        tryCnt++;
        updateImage(pInfo, key);
    }

    return false;
}

void SnapManager::updateImage(SnapManager::SnapInfo *pInfo, quint32 key)
{
    pInfo->lockForWrite();

    SnapData *pSData = pInfo->mCaches.value(key, NULL);
    if (pSData)
    {
        if (!pSData->Data.empty() && !imageOutOfDate(pSData))
        {
            pInfo->unlock();
            return;
        }
    }
    else
    {
        pSData = new SnapData;
        pSData->Key = key;
        pInfo->mCaches.insert(key, pSData);
    }

    uint oldDataSize = pSData->Data.size();
    uint newDataSize = 0;
    bool bSnapOk = m_pSnapFunc(pSData->Data, pSData->FrameHead, pInfo->ChnIndex, key);
    gettimeofday(&pSData->SnapTime, NULL);
    
    if (bSnapOk)
    {
        newDataSize = pSData->Data.size();
    }
    else
    {
        pSData->Data.clear();
    }

    pInfo->unlock();


    pthread_mutex_lock(&mCacheSizeLocker);

    if (bSnapOk)
    {
        mCacheSize = mCacheSize - oldDataSize + newDataSize;
	}
    else
	{
        mCacheSize -= oldDataSize;
	}
	
    pthread_mutex_unlock(&mCacheSizeLocker);
}

void SnapManager::_releaseCache()
{
    uint cacheSize = 0;
    
    for (size_t si = 0; si < mSnapInfo.size(); si++)
    {
        SnapInfo *pInfo = mSnapInfo[si];
        pInfo->lockForWrite();
        SGList<SnapData *> snapData(pInfo->mCaches.values());
        
        for (int di = 0; di < snapData.size(); di++)
        {
            SnapData *pSData = snapData[di];
            int64_t elapsedUsecs = 0;
            if (imageOutOfDate(pSData, &elapsedUsecs))
            {
                if (elapsedUsecs > /*180000000*/15000000)
                {  
                    pInfo->mCaches.remove(pSData->Key);
                    delete pSData;
                }
                else
                {
                    pSData->Data.clear();
                }
                continue;
            }

            cacheSize += pSData->Data.size();
        }
        pInfo->unlock();
    }

    pthread_mutex_lock(&mCacheSizeLocker);
    uint oldCacheSize = mCacheSize;
    mCacheSize = cacheSize;
    pthread_mutex_unlock(&mCacheSizeLocker);

    DEBUG("[SnapManager]: release cache, old:%u(bytes), remain:%u(bytes)\n", oldCacheSize, cacheSize);
}

bool SnapManager::imageOutOfDate(SnapManager::SnapData *pSData,
                                 int64_t *pElapsedUsecs) const
{
    timeval now;
    gettimeofday(&now, NULL);
    const timeval &old = pSData->SnapTime;
    int64_t nowUsec = now.tv_sec * 1000000 + now.tv_usec;
    int64_t oldUsec = old.tv_sec * 1000000 + old.tv_usec;
    int64_t elapsedUsecs = llabs(nowUsec - oldUsec);
    
    if (pElapsedUsecs)
    {
        *pElapsedUsecs = elapsedUsecs;
	}
	
    if (elapsedUsecs > 1000000)
    {
    	return true;
	}
	
    return false;
}
