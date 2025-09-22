#ifndef PREVIEWREADER_H
#define PREVIEWREADER_H

#include <list>
#include <sglist.h>
#include <boost/enable_shared_from_this.hpp>

//#include "config.h"
#include <hl/net_driver.h>
#include "hl/mutex.h"
#include <rs_buffer/rs_buffer.h>

typedef void (*CommonNotifyCB)(void */*pData*/);

class PreviewReader
{
    typedef ho::net_service2<PreviewReader> PreviewService;

public:
	static PreviewReader *self() { return m_pSelf; }
	
    static void Init(int maxChnCnt);

    static void StartPreview(int chn, int streamType, int notifyId)
    { m_pSelf->start(chn, streamType, notifyId); }

    static void StopPreview(int chn)
    { m_pSelf->stop(chn); }

    static void EnableNotify(int chn, bool yes)
    { m_pSelf->mFReaders[chn]->enableNotify(yes); }

    static rs_buffer::shared_buffer TakeFrame(int chn)
    { return m_pSelf->mFReaders[chn]->takeFrame(); }

    static rs_buffer::shared_buffer LatestFrame(int chn)
    { return m_pSelf->mFReaders[chn]->latestFrame(); }

    static rs_buffer::shared_buffer LastIFrame(int chn)
    { return m_pSelf->mFReaders[chn]->lastIFrame(); }

    static int StartCommonReader(int chn, int streamType, CommonNotifyCB cb = NULL,
                                  void *cbDat = NULL)
    { return m_pSelf->startComReader(chn, streamType, cb, cbDat); }

    static void StopCommonReader(int id)
    { m_pSelf->stopComReader(id); }

    static rs_buffer::shared_buffer TakeCommonFrame(int id)
    { return m_pSelf->takeComFrame(id); }

    static rs_buffer::shared_buffer LatestCommonFrame(int id)
    { return m_pSelf->latestComFrame(id); }

    static void EnableCommonNotify(int id, bool yes)
    { m_pSelf->enableComNotify(id, yes); }


    static boost::asio::io_service &Service()
    { return PreviewService::get_io_service(); }

private:
    struct FReader : boost::enable_shared_from_this<FReader> {
        FReader(int chn, boost::asio::io_service &ios, bool bIsPreview)
            : mSReader(ios), mIOServ(ios), mSessionId(0), mNotifyCb(NULL),
              m_pNotifyData(NULL), mChn(chn), m_bStarted(false),
              m_bEnReader(false), m_bPending(false), m_bEnNotify(true),
              m_bIsPreview(bIsPreview), mStreamType(-1), mNotifyFd(-1)
        { }

        void start(int streamType, int notifyFd);
        void start(int streamType, CommonNotifyCB cb, void *cbDat);
        void stop();
        void enableReader(bool yes);
        void enableNotify(bool yes);

        rs_buffer::shared_buffer takeFrame();
        rs_buffer::shared_buffer latestFrame();
	 	rs_buffer::shared_buffer lastIFrame();

        void dataCallback(const rs_buffer::weak_buffer& wb, uint64_t sessionId);

        std::list<rs_buffer::weak_buffer> mFrames;
        hl::mutex mLocker;
        rs_buffer::asyn_read mSReader;
        boost::asio::io_service &mIOServ;
	 	rs_buffer::shared_buffer mLastIFrame;	
        uint64_t mSessionId;
        CommonNotifyCB mNotifyCb;
        void *m_pNotifyData;
        int mStreamType;
        int mChn;
        int mNotifyFd;
        bool m_bStarted;
        bool m_bEnReader;
        bool m_bPending;
        bool m_bEnNotify;
        bool m_bIsPreview;
    };

    typedef boost::shared_ptr<FReader> SharedReader;

    PreviewReader(int maxChnCnt);

    void start(int chn, int streamType, int notifyFd);
    void stop(int chn);

    int startComReader(int chn, int streamType, CommonNotifyCB cb, void *cbDat);
    void stopComReader(int id);
    rs_buffer::shared_buffer takeComFrame(int id);
    rs_buffer::shared_buffer latestComFrame(int id);
    void enableComNotify(int id, bool yes);

    void _start(FReader *pCt, int streamType, int notifyFd);
    void _stop(FReader *pCt);


    boost::asio::io_service &mIOServ;
    SGList<FReader *> mFReaders;
    SGList<SharedReader> mCommReaders;
    pthread_rwlock_t mCommRdsLocker;
    int mCommRdCount;

    static PreviewReader *m_pSelf;
};

#endif // PREVIEWREADER_H
