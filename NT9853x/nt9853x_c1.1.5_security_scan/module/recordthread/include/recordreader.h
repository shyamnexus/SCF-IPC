#ifndef RECORDREADER_H
#define RECORDREADER_H

#include <vector>
#include <malloc.h>
#include "sglist.h"
#include "sgvector.h"
#include <hl/mutex.h>
#include <rs_buffer/rs_buffer.h>
#ifdef USE_IOSERVICE_POOL
#include "ioservice_pool.h"
#else
#include <hl/net_driver.h>
#endif

class RecordMemCache
{
public:
    struct CacheNode {
        char *pData;
        size_t Size;
        bool InUsing;
    };

    struct RecordBlock {
        RecordBlock() : _p(), _size(0) {}

        char *data() { return _data(); }
        const char *constData() const { return _data(); }
        size_t size() const { return _size; }
        bool isEmpty() const { return _size == 0; }

        void resize(size_t sz)
        {
            if (sz == 0)
                return;

            _p = boost::shared_ptr<void>(RecordMemCache::TakeNode(sz), _release);
            _size = sz;
        }

        char *_data() const
        {
            CacheNode *pNode = static_cast<CacheNode *>(_p.get());
            if (pNode)
                return pNode->pData;

            return NULL;
        }

        static void _release(void *p)
        {
            RecordMemCache::ReleaseNode(static_cast<CacheNode *>(p));
        }

        boost::shared_ptr<void> _p;
        size_t _size;
    };

    static void Init();
    static CacheNode *TakeNode(size_t bytes) { return m_pSelf->_takeNode(bytes); }
    static void ReleaseNode(CacheNode *pNode) { m_pSelf->_releaseNode(pNode); }

private:
    RecordMemCache() {}

    CacheNode *_takeNode(size_t bytes);
    void _releaseNode(CacheNode *pNode);
    char *allocMemory(size_t sz) const { return (char *)memalign(4096, sz); }

    SGList<CacheNode *> mCacheNodes;
    hl::mutex mLocker;

    static RecordMemCache *m_pSelf;
};

////////////////////////////////////////////////////////////////////////////////
class RecordReader
{
#ifndef USE_IOSERVICE_POOL
    typedef ho::net_service2<RecordReader> RecordService;
#endif
    typedef RecordMemCache::CacheNode Node;

public:
    struct FrameInfo {
        uint64_t IndexTime;
        uint64_t Time;
        char *pPos;
        uint32_t FrameSize;
        uint32_t FrameNo;
        uint16_t IFrameNoOffset;
        uint8_t FrameType;
        bool bIsRef;
    };

    struct RecDataInfo {
        RecordMemCache::RecordBlock Data;
        SGVector<FrameInfo> IVFrames;
        rs_buffer::shared_buffer EndFrame;
    };

    static void Init(int maxChnCnt);

    static void StartRecord(int chn, int streamType, int beforeSecs)
    { m_pSelf->start(chn, streamType, beforeSecs, 0); }

    static void StartRecord(int chn, int streamType, uint64_t indexTime)
    { m_pSelf->start(chn, streamType, -1, indexTime); }

    static void StopRecord(int chn)
    { m_pSelf->stop(chn); }

    static RecDataInfo TakeData(int chn)
    { return m_pSelf->mFReaders[chn]->takeData(); }

private:
    struct FReader {
        FReader(int chn, boost::asio::io_service &ios)
        	#ifdef USE_IOSERVICE_POOL
				: mSReader(),
			#else
            	: mSReader(ios),
        	#endif
              	mIOServ(ios), mSessionId(0), mDataSize(0),
             	mChn(chn), m_bStarted(false), m_bEnReader(true),
              	m_bPending(false), m_bStoping(false),m_bLastStarted(false),
              	mLastOffset(0), mStreamType(-1), m_bFixIFrame(false), m_bFirstCall(true)
        { }

        void start(int streamType, int beforeSecs, uint64_t indexTime);
        void stop();
        RecDataInfo takeData();
        void enableReader(bool yes);
        void dataCallback(const rs_buffer::weak_buffer& wb, uint64_t sessionId);

        SGList<rs_buffer::weak_buffer> mFrames;
        rs_buffer::shared_buffer mLastFrame;
        std::vector<char> mEncryptBuf;
        hl::mutex mLocker;
        rs_buffer::asyn_read mSReader;
        boost::asio::io_service &mIOServ;
        uint64_t mSessionId;
        size_t mDataSize;
        size_t mLastOffset;
        int mStreamType;
        int mChn;
        bool m_bStarted;
        bool m_bEnReader;
        bool m_bPending;
        bool m_bStoping;
		bool m_bLastStarted;
        bool m_bFixIFrame;
        bool m_bFirstCall;
    };

    RecordReader(int maxChnCnt);

    void start(int chn, int streamType, int beforeSecs, uint64_t indexTime);
    void stop(int chn);

    void _start(FReader *pCt, int streamType, int beforeSecs, uint64_t indexTime);
    void _stop(FReader *pCt);

    boost::asio::io_service &mIOServ;
    std::vector<FReader *> mFReaders;
    static RecordReader *m_pSelf;
};

#endif // RECORDREADER_H
