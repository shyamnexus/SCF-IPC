#include "ftpvideocreator.h"
#include "commonfunc.h"
#include "rs_securec.h"

FtpVideoCreator *FtpVideoCreator::m_pSelf = NULL;

void FtpVideoCreator::Init(uint PackSecs)
{
    if (!m_pSelf)
        m_pSelf = new FtpVideoCreator(PackSecs);
}

void FtpVideoCreator::ValidateFrames(SGList<rs_buffer::weak_buffer> &frames,
                                     bool bFixIFrame)
{
    while (!frames.isEmpty()) {
        rs_buffer::shared_buffer sb = frames.first();
        if (sb.data()) {
            if (!bFixIFrame)
                break;

            RSFrameHead *pHd = (RSFrameHead *)sb.data();
            if (pHd->FrameType == RSIFrame)
                break;
        } else {
            bFixIFrame = true;
        }

        frames.removeFirst();
    }
}

FtpVideoCreator::FtpVideoCreator(uint packSecs)
    : mIOServ(FtpVideoService::get_io_service())
{
    for (int i = 0; i < MAX_CHN_NUM; i++)
        mCreators.push_back(new Creator(i, mIOServ));

    setPackageSecs(packSecs);
}

void FtpVideoCreator::start(int chn, unsigned long long type, int streamType)
{
    mIOServ.post(std::bind(&FtpVideoCreator::_start, this, mCreators[chn], type, streamType));
}

void FtpVideoCreator::stop(int chn)
{
    mIOServ.post(std::bind(&FtpVideoCreator::_stop, this, mCreators[chn]));
}

void FtpVideoCreator::setPackageSecs(uint secs)
{
    mIOServ.post(std::bind(&FtpVideoCreator::_setPackageSecs, this, secs));
}

void FtpVideoCreator::_start(FtpVideoCreator::Creator *pCt, unsigned long long type, int streamType)
{
    pCt->start(type, streamType);
}

void FtpVideoCreator::_stop(FtpVideoCreator::Creator *pCt)
{
    pCt->stop();
}

void FtpVideoCreator::_PushListInfo(UPLOAD_VIDEO_INFO_S *info)
{
	hl::mutex::scoped_lock lm(mListLocker);
	mList.push_back(*info);	
	lm.unlock();
}

void FtpVideoCreator::_setPackageSecs(uint secs)
{
    for (size_t i = 0; i < mCreators.size(); i++)
        mCreators[i]->mPackSecs = secs;
}

void FtpVideoCreator::endNotify(void *pUserData, int rc)
{
    FtpVideoCreator::Creator *pCreator = static_cast<FtpVideoCreator::Creator *>(pUserData);
    pCreator->mIOServ.post(std::bind(&FtpVideoCreator::Creator::resultNotify, pCreator, rc));
}

void FtpVideoCreator::Creator::resultNotify(int rc)
{
    m_bSendOver = true;
    if (mUploadIds.empty())
        return;

    uint id = mUploadIds.front();
    mUploadIds.pop_front();

    if (id != mStartId || !m_bStarted)
        return;

    if (rc == FtpUploader::UR_Failed) {
    	if (mStopReason != USR_UploadFail)
    		mStopReason = USR_UploadFail;
        stop();

    } else if (rc == FtpUploader::UR_NeedFixIFrame) {
        fixIFrame();
    }
}

void FtpVideoCreator::Creator::start(unsigned long long type, int streamType)
{
    if (m_bStarted) {
        if (type == mType && streamType == mStreamType)
            return;
            
    	if (mStopReason != USR_StartAnotherEvent)
    		mStopReason = USR_StartAnotherEvent;
        stop();
    }

    if (type == 0x0)
        return;

    hl::json::document doc;
    doc.AddMember("type", "av", doc.GetAllocator());
    rapidjson::Value object_node_id(rapidjson::kObjectType);
    object_node_id.AddMember("channel", mChn, doc.GetAllocator());
    object_node_id.AddMember("type", streamType, doc.GetAllocator());
    doc.AddMember("id", object_node_id, doc.GetAllocator());

    rapidjson::Value object_node_info(rapidjson::kObjectType);
    object_node_info.AddMember("reader", "ftp", doc.GetAllocator());
    object_node_info.AddMember("before_time", 2, doc.GetAllocator());
    doc.AddMember("info", object_node_info, doc.GetAllocator());

    mSReader.start(doc);

    mType = type;
    mStreamType = streamType;
    m_bStarted = true;
    m_bFixIFrame = false;
    mStartTime = 0;
    mEndTime = 0;
    mSendTime = 0;
    mDataSize = 0;
    mStartId++;
    mFrames.clear();
    mFileName = FtpUploader::videoPath(mChn, mType);
    mSReader.read(std::bind(&Creator::dataCallback, this, std::placeholders::_1, ++mSessionId));
}

void FtpVideoCreator::Creator::stop()
{
	if (!m_bStarted)
        return;

    m_bStarted = false;
    mFrames.clear();
    mSReader.stop();
}

void FtpVideoCreator::Creator::fixIFrame()
{
    while (!mFrames.isEmpty()) {
        rs_buffer::shared_buffer sb = mFrames.first();
        if (!sb.data()) {
            mFrames.removeFirst();
            continue;
        }

        RSFrameHead *pHd = (RSFrameHead *)sb.data();
        if (pHd->FrameType == RSIFrame)
            break;

        mFrames.removeFirst();
        mDataSize -= sb.size();
    }

    if (mFrames.isEmpty()) {
        mDataSize = 0;
        m_bFixIFrame = true;
    }
}

void FtpVideoCreator::Creator::dataCallback(const rs_buffer::weak_buffer& wb, uint64_t sessionId)
{
    if (!m_bStarted || sessionId != mSessionId)
        return;

    rs_buffer::shared_buffer sb = wb;
    RSFrameHead *pHd = (RSFrameHead *)sb.data();
    bool bValid = false;

    if (m_bFixIFrame) {
        if (pHd && pHd->FrameType == RSIFrame) {
			if(1/*!m_paWriter*/)
            	mFrames.append(wb);
            m_bFixIFrame = false;
            bValid = true;
        }
    } else {
		if(1/*!m_paWriter*/)
			mFrames.append(wb);
        if (pHd)
            bValid = true;
    }

    if (bValid) {
        if (mStartTime == 0 || pHd->Time < mStartTime) {
            mStartTime = pHd->Time;
            mSendTime = mStartTime;
        }

        if (pHd->Time > mEndTime)
            mEndTime = pHd->Time;

        mDataSize += sb.size();
    }

    static const uint maxVideoCaches = 4 * 1024 * 1024;
    uint speed = FtpUploader::Speed();
    if (speed == 0)
        speed = 50 * 1024;

    uint maxCacheBytes = speed;
    maxCacheBytes = maxCacheBytes < maxVideoCaches ? maxCacheBytes : maxVideoCaches;

    if (m_bSendOver && mFrames.size() >= 1) {
        if ((mDataSize > maxCacheBytes || mEndTime - mSendTime > 2000000)) {
            m_bSendOver = false;
            mUploadIds.push_back(mStartId);
            FtpUploader::UploadVideo(mFileName, mFrames, true, std::bind(FtpVideoCreator::endNotify, this, std::placeholders::_1));

            mFrames.clear();
            mSendTime = mEndTime;
            mDataSize = 0;
        }
    }

     
    if (mDataSize > maxVideoCaches && mFrames.size() > 1) {
        rs_buffer::shared_buffer sb = mFrames.takeFirst();
        if (sb.data())
            mDataSize -= sb.size();

        fixIFrame();
    }

     
    uint64_t spanSecs = (mEndTime - mStartTime) / 1000000;
    if (spanSecs > mPackSecs) {
	    if (mStopReason != USR_BeyondPackSecs)
			mStopReason = USR_BeyondPackSecs;
        stop();
        start(mType, mStreamType);
        return;
    }

    mSReader.read(std::bind(&Creator::dataCallback, this, std::placeholders::_1, ++mSessionId));
}
