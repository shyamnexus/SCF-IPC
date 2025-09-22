#ifndef SNAPMANAGER_H
#define SNAPMANAGER_H

#include <pthread.h>
#include <sys/time.h>
#include <string>
#include <vector>
#include <sgvector.h>
#include <sglist.h>
#include <sgatomic.h>

#include "RSFrame.h"
#include "commondef.h"
#include "sgmap.h"
#include "taskqueue.h"

#define TMPFS_MOUNT_DIR     "/tmp/tmpfs"

#if defined(USE_OPTIMIZED_IMAGECACHE)
class ImagesCache
{
    friend class ImageBuffer;

public:
    struct CacheNode {
        SGVector<char> CacheData;
        bool InUsing;
        timer_id iTmId;
    };

    static void Init();
    static CacheNode *TakeNode(int bytes) { return m_pSelf->_takeNode(bytes); }
    static void ReleaseNode(CacheNode *pNode) { m_pSelf->_releaseNode(pNode); }
    static bool TryReleaseNode(CacheNode *pNode) { return m_pSelf->_tryReleaseNode(pNode); }

private:
    ImagesCache();
    virtual ~ImagesCache();

    CacheNode *_takeNode(int bytes);
    void _releaseNode(CacheNode *pNode);
    bool _tryReleaseNode(CacheNode *pNode);

    void startTimer(CacheNode *pstNode);
    void resetTimer(CacheNode *pstNode);

    SGList<CacheNode *> mCacheNodes;
    pthread_mutex_t mListLocker;

    static ImagesCache *m_pSelf;
};

class ImageBuffer
{
public:
    ImageBuffer() : m_pD(&ShareData::shared_null) { m_pD->ref.ref(); }
    ImageBuffer(const ImageBuffer &o) : m_pD(o.m_pD) { m_pD->ref.ref(); }
    ImageBuffer(int bufSize);
    virtual ~ImageBuffer();

    void resize(int newSize);
    void clear();

    bool isNull() const
    { return !m_pD->pNode; }

    bool isEmpty() const
    { return m_pD->size == 0; }

    bool empty() const { return isEmpty(); }

    int size() const
    { return m_pD->size; }

    char *data()
    { return m_pD->pNode ? m_pD->pNode->CacheData.data() : NULL; }

    const char *constData() const
    { return m_pD->pNode ? m_pD->pNode->CacheData.constData() : NULL; }

    ImageBuffer &operator=(const ImageBuffer &o);

private:
    struct ShareData {
        SGAtomicInt ref;
        ImagesCache::CacheNode *pNode;
        int size;

        static ShareData shared_null;
    };

    void createData();
    void releaseData();

    ShareData *m_pD;
};

typedef ImageBuffer SnapBuffer;

#else

typedef SGVector<char> SnapBuffer;

#endif

typedef bool (*_SnapCallBack)(SnapBuffer & /* buf */,
                              RSFrameHead & /*frameHead*/,
                              int /* ChnIndex */,
                              quint32 /* key */);


////////////////////////////////////////////////////////////////////////////////
class SnapManager
{
public:
    struct Image {
        SnapBuffer Data;
        RSFrameHead FrameHead;
    };

    static void Init(_SnapCallBack pSnapFunc, int MaxChnCount,
                     u_int MaxCacheSize = 20 * 1024 * 1024);

    static bool GetImage(SnapManager::Image &img, int chn, int w, int h, int quality = 75,
                         bool bEqualRatio = false)
    { return m_pSelf->imageData(img.Data, img.FrameHead, chn, w, h, quality, bEqualRatio); }

    static bool GetImage(SnapBuffer &buf, RSFrameHead &head, int chn, int w, int h,
                         int quality = 75, bool bEqualRatio = false)
    { return m_pSelf->imageData(buf, head, chn, w, h, quality, bEqualRatio); }

    static bool GetImage(SnapBuffer &buf, int chn, int w, int h, int quality = 75,
                         bool bEqualRatio = false)
    { RSFrameHead hd; return m_pSelf->imageData(buf, hd, chn, w, h, quality, bEqualRatio); }

    static void decomparessKey(quint32 key, int &w, int &h, quint8 &quality, bool &equalRatio);

    static void ReleaseCache() { m_pSelf->_releaseCache(); }

    virtual ~SnapManager();

private:
    struct SnapData {
        SnapData()
        {
            timeval tv;
            gettimeofday(&tv, NULL);
            SnapTime = tv;
            Time = 0;
        }

        SnapBuffer Data;
        RSFrameHead FrameHead;
        timeval SnapTime;
        RS_U64 Time;
        quint32 Key;
    };

    struct SnapInfo {
        SnapInfo(int Chn) : ChnIndex(Chn)
        { pthread_rwlock_init(&mLocker, NULL); }

        virtual ~SnapInfo()
        { pthread_rwlock_destroy(&mLocker); }

        void lockForRead() { pthread_rwlock_rdlock(&mLocker); }
        void lockForWrite() { pthread_rwlock_wrlock(&mLocker); }
        void unlock() { pthread_rwlock_unlock(&mLocker); }

        SGMap<quint32, SnapData *> mCaches;
        pthread_rwlock_t mLocker;
        int ChnIndex;
    };

    SnapManager(_SnapCallBack pSnapFunc, int MaxChnCount, u_int MaxCacheSize);

    bool imageData(SnapBuffer &buf, RSFrameHead &head, int chn, int w, int h,
                   int quality, bool equalRatio);
    void updateImage(SnapInfo *pInfo, quint32 key);
    void _releaseCache();
    bool imageOutOfDate(SnapData *pSData, int64_t *pElapsedUsecs = NULL) const;

    static inline quint32 makeKey(int w, int h, quint8 quality, bool equalRatio)
    { return (w << 20) | (h << 8) | (quality << 1) | equalRatio; }

    TaskQueue *mpDelCacheTimeTask;
    std::vector<SnapInfo *> mSnapInfo;
    pthread_mutex_t mCacheSizeLocker;
    _SnapCallBack m_pSnapFunc;
    uint mCacheSize;          /* bytes */
    const uint mMaxCacheSize; /* bytes */
    static SnapManager *m_pSelf;
};

#endif // SNAPMANAGER_H
