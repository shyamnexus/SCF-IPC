#ifndef FTPVIDEOCREATOR_H
#define FTPVIDEOCREATOR_H

#include <boost/asio/steady_timer.hpp>
#include <vector>
#include <list>

#include <hl/net_driver.h>
#include <rs_buffer/rs_buffer.h>
#include "sglist.h"
#include "sgvector.h"
#include "ftpuploader.h"


class FtpVideoCreator
{
    typedef ho::net_service2<FtpVideoCreator> FtpVideoService;

public:
    enum UploadStopReason {
		USR_NONE,
        USR_UploadFail,
        USR_StartAnotherEvent,
        USR_ChangeEncordType,
        USR_BeyondPackSecs
    };

    static void Init(uint PackSecs);

    static void StartRecord(int chn, unsigned long long type, int streamType)
    { if (m_pSelf) m_pSelf->start(chn, type, streamType); }

    static void StopRecord(int chn)
    { if (m_pSelf) m_pSelf->stop(chn); }

    static void SetPackageSecs(uint secs)
    { if (m_pSelf) m_pSelf->setPackageSecs(secs); }

    static void ValidateFrames(SGList<rs_buffer::weak_buffer> &frames,
                               bool bFixIFrame = false);

	static void PushListInfo(UPLOAD_VIDEO_INFO_S *info)
    { if (m_pSelf) m_pSelf->_PushListInfo(info); }
	
private:
    struct Creator {
        Creator(int chn, boost::asio::io_service &ios)
            : mSReader(ios), mTimer(ios), mIOServ(ios), mSessionId(0), mStartId(0),
              mChn(chn), m_bStarted(false), m_bSendOver(true), m_bFixIFrame(false),
              mStartTime(0), mEndTime(0), mSendTime(0), mDataSize(0), mType(-1),
              mStreamType(-1), mStopReason(USR_NONE)
        { /*m_paWriter = NULL;*/ }

        void start(unsigned long long type, int streamType);
        void stop();
        void fixIFrame();
        void dataCallback(const rs_buffer::weak_buffer& wb, uint64_t sessionId);
        void resultNotify(int rc);	
        SGList<rs_buffer::weak_buffer> mFrames;
        UPLOAD_VIDEO_INFO_S mUploadInfo;
        std::string mFileName;
        std::list<uint> mUploadIds;
		//CBaseRecordFile *m_paWriter;		
		hl::mutex mWriterLocker;
        rs_buffer::asyn_read mSReader;
        boost::asio::steady_timer mTimer;
        boost::asio::io_service &mIOServ;
        uint64_t mSessionId;
        uint64_t mStartTime;
        uint64_t mEndTime;
        uint64_t mSendTime;
        uint64_t mDataSize;
        uint mPackSecs;
        uint mStartId;
        int mChn;
        unsigned long long mType;
        int mStreamType;
        bool m_bStarted;
        bool m_bSendOver;
        bool m_bFixIFrame;
        UploadStopReason mStopReason;
    };

    FtpVideoCreator(uint packSecs);
	static void *FtpUpLoadVideoEntry(void *para);
	void *FtpUpLoadVideoBody();

    void start(int chn, unsigned long long type, int streamType);
    void stop(int chn);
    void setPackageSecs(uint secs);

    void _start(Creator *pCt, unsigned long long type, int streamType);
    void _stop(Creator *pCt);
    void _setPackageSecs(uint secs);
	void _PushListInfo(UPLOAD_VIDEO_INFO_S *info);
    static void endNotify(void *pUserData, int rc);

    boost::asio::io_service &mIOServ;
    std::vector<Creator *> mCreators;
    std::list<UPLOAD_VIDEO_INFO_S> mList;
    hl::mutex mListLocker;
    static FtpVideoCreator *m_pSelf;
};

#endif // FTPVIDEOCREATOR_H
