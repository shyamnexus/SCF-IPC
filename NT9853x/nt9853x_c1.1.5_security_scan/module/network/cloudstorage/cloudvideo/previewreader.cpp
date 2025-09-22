#include <sstream>
#include <boost/typeof/typeof.hpp>
#include <boost/bind/bind.hpp>
#include <functional>

#include "include/previewreader.h"
//#include "getfuncswitch.h"
#include "RSFrame.h"
#if defined(KEEP_LAST_IFRAME) && defined(SUPPORT_VE_VIRTUAL_I)
#include "ipcmanage.h"
#endif

static inline void notify(int fd)
{
    if (fd)
        write(fd, "ok", 2);
}


////////////////////////////////////////////////////////////////////////////////

PreviewReader *PreviewReader::m_pSelf = NULL;


void PreviewReader::Init(int maxChnCnt)
{
    if (m_pSelf)
        return;

    m_pSelf = new PreviewReader(maxChnCnt);
}

PreviewReader::PreviewReader(int maxChnCnt)
    : mIOServ(PreviewService::get_io_service()), mCommRdCount(0)
{
    pthread_rwlock_init(&mCommRdsLocker, NULL);

    for (int i = 0; i < maxChnCnt; i++)
        mFReaders.append(new FReader(i, mIOServ, true));
}

void PreviewReader::start(int chn, int streamType, int notifyFd)
{
    mIOServ.post(std::bind(&PreviewReader::_start, this, mFReaders[chn], streamType, notifyFd));
}

void PreviewReader::stop(int chn)
{
    mIOServ.post(std::bind(&PreviewReader::_stop, this, mFReaders[chn]));
}

int PreviewReader::startComReader(int chn, int streamType, CommonNotifyCB cb, void *cbDat)
{
    pthread_rwlock_wrlock(&mCommRdsLocker);

    SharedReader rd = boost::make_shared<FReader>(chn, boost::ref(mIOServ), false);
    int id = -1;
    if (mCommReaders.size() > mCommRdCount) {
        for (int i = 0; i < mCommReaders.size(); i++) {
            if (!mCommReaders[i]) {
                mCommReaders[i] = rd;
                id = i;
                break;
            }
        }
    } else {
        id = mCommReaders.size();
        mCommReaders.append(rd);
    }
    mCommRdCount++;
    pthread_rwlock_unlock(&mCommRdsLocker);

    mIOServ.post(boost::bind(&PreviewReader::FReader::start, rd, streamType, cb, cbDat));

    return id;
}

void PreviewReader::stopComReader(int id)
{
    pthread_rwlock_wrlock(&mCommRdsLocker);

    SharedReader rd;
    if (id >= 0 && id < mCommReaders.size()) {
        rd = mCommReaders[id];
        mCommReaders[id] = SharedReader();
        mCommRdCount--;

        while (!mCommReaders.isEmpty() && !mCommReaders.last())
            mCommReaders.removeLast();
    }

    pthread_rwlock_unlock(&mCommRdsLocker);

    if (rd)
        mIOServ.post(std::bind(&PreviewReader::FReader::stop, rd));
}

rs_buffer::shared_buffer PreviewReader::takeComFrame(int id)
{
    pthread_rwlock_rdlock(&m_pSelf->mCommRdsLocker);
    SharedReader rd;
    if (id >= 0 && id < m_pSelf->mCommReaders.size())
        rd = m_pSelf->mCommReaders[id];

    pthread_rwlock_unlock(&m_pSelf->mCommRdsLocker);

    if (rd)
        return rd->takeFrame();

    return rs_buffer::shared_buffer();
}

rs_buffer::shared_buffer PreviewReader::latestComFrame(int id)
{
    pthread_rwlock_rdlock(&m_pSelf->mCommRdsLocker);
    SharedReader rd;
    if (id >= 0 && id < m_pSelf->mCommReaders.size())
        rd = m_pSelf->mCommReaders[id];

    pthread_rwlock_unlock(&m_pSelf->mCommRdsLocker);

    if (rd)
        return rd->latestFrame();

    return rs_buffer::shared_buffer();
}

void PreviewReader::enableComNotify(int id, bool yes)
{
    pthread_rwlock_rdlock(&m_pSelf->mCommRdsLocker);
    SharedReader rd;
    if (id >= 0 && id < m_pSelf->mCommReaders.size())
        rd = m_pSelf->mCommReaders[id];

    pthread_rwlock_unlock(&m_pSelf->mCommRdsLocker);

    if (rd)
        rd->enableNotify(yes);
}

void PreviewReader::_start(PreviewReader::FReader *pCt, int streamType, int notifyFd)
{
    if (pCt->m_bStarted) {
        if (streamType == pCt->mStreamType) {
            pCt->mNotifyFd = notifyFd;
            return;
        }

        pCt->stop();
    }

    pCt->start(streamType, notifyFd);
}

void PreviewReader::_stop(PreviewReader::FReader *pCt)
{
    pCt->stop();
}

void PreviewReader::FReader::start(int streamType, int notifyFd)
{
    hl::json::document doc;
    doc.AddMember("type", "av", doc.GetAllocator());
    rapidjson::Value object_node_id(rapidjson::kObjectType);
    object_node_id.AddMember("channel", mChn, doc.GetAllocator());
    object_node_id.AddMember("streamType", streamType, doc.GetAllocator());
    doc.AddMember("id", object_node_id, doc.GetAllocator());

    rapidjson::Value object_node_info(rapidjson::kObjectType);

    if (m_bIsPreview) {
        object_node_info.AddMember("reader", "l_preview", doc.GetAllocator());
    } else {
        std::ostringstream os;
        os << "comreader_" << this;
        object_node_info.AddMember("reader", os.str(), doc.GetAllocator());
    }

    object_node_info.AddMember("before_time", 0, doc.GetAllocator());

    doc.AddMember("info", object_node_info, doc.GetAllocator());

    hl::mutex::scoped_lock lock(mLocker);

    mSReader.start(doc);

    mStreamType = streamType;
    mNotifyFd = notifyFd;
    m_bStarted = true;
    m_bEnNotify = true;
    m_bPending = false;
    mFrames.clear();
    lock.unlock();

    enableReader(true);
}

void PreviewReader::FReader::start(int streamType, CommonNotifyCB cb, void *cbDat)
{
    mNotifyCb = cb;
    m_pNotifyData = cbDat;

    start(streamType, 0);
}

void PreviewReader::FReader::stop()
{
    hl::mutex::scoped_lock lock(mLocker);

    if (!m_bStarted)
        return;

    m_bStarted = false;
    mFrames.clear();
    mSReader.stop();
}

void PreviewReader::FReader::enableReader(bool yes)
{
    hl::mutex::scoped_lock lock(mLocker);

    m_bEnReader = yes;
    if (!m_bEnReader || m_bPending)
        return;

    m_bPending = true;

    if (m_bIsPreview)
        mSReader.read(std::bind(&FReader::dataCallback, this, std::placeholders::_1, ++mSessionId));
    else
        mSReader.read(std::bind(&FReader::dataCallback, shared_from_this(), std::placeholders::_1, ++mSessionId));
}

void PreviewReader::FReader::enableNotify(bool yes)
{
    hl::mutex::scoped_lock lock(mLocker);

    if (!m_bStarted)
        return;

    m_bEnNotify = yes;
    if (m_bEnNotify && !mFrames.empty()) {
        notify(mNotifyFd);

        if (mNotifyCb)
            mNotifyCb(m_pNotifyData);
    }
}

rs_buffer::shared_buffer PreviewReader::FReader::takeFrame()
{
    hl::mutex::scoped_lock lock(mLocker);

    if (mFrames.empty())
        return rs_buffer::shared_buffer();

    rs_buffer::shared_buffer sb = mFrames.front();
    mFrames.pop_front();

    if (!sb.data()) {
        printf("[PreviewReader]: CH%d, Buffer overwrited, relocating I frame !\n", mChn + 1);

        while (!mFrames.empty()) {
            sb = mFrames.front();
            mFrames.pop_front();
            if (sb.data()) {
                RSFrameHead *pHd = (RSFrameHead *)sb.data();
                if (pHd->FrameType == RSIFrame)
                    break;
            }
        }
    }

    if (!m_bEnReader && mFrames.size() < 60)
        mIOServ.post(std::bind(&PreviewReader::FReader::enableReader, this, true));

    return sb;
}

rs_buffer::shared_buffer PreviewReader::FReader::latestFrame()
{
    hl::mutex::scoped_lock lock(mLocker);

    if (!m_bStarted)
        return rs_buffer::weak_buffer();

    return mSReader.read_latest_frame();
}

rs_buffer::shared_buffer PreviewReader::FReader::lastIFrame()
{
    hl::mutex::scoped_lock lock(mLocker);
#if defined(KEEP_LAST_IFRAME) && defined(SUPPORT_VE_VIRTUAL_I)
    RSFrameHead *pHd = (RSFrameHead *)mLastIFrame.data();
    BOOST_AUTO(const &fi, mLastIFrame.frame_info.access());
	if (fi.IsObject()) {
		BOOST_AUTO(it, fi.FindMember("bHide"));
		if (it != fi.MemberEnd())
			pHd->bHide = 0;
	}
#endif

    return mLastIFrame;
}

void PreviewReader::FReader::dataCallback(const rs_buffer::weak_buffer& wb, uint64_t sessionId)
{
    m_bPending = false;

    if (!m_bStarted || sessionId != mSessionId)
        return;

    mLocker.lock();

    rs_buffer::shared_buffer sb = wb;
    if (sb.data()) {
        RSFrameHead *pHd = (RSFrameHead *)sb.data();
        if (pHd->FrameType == RSIFrame) {
            BOOST_AUTO(const &fi, sb.frame_info.access());
            if (fi.IsObject()) {
                BOOST_AUTO(it, fi.FindMember("bHide"));
                if (it != fi.MemberEnd() && it->value.IsBool())
                {
                    pHd->bHide = it->value.GetBool();
                #if defined(KEEP_LAST_IFRAME) && defined(SUPPORT_VE_VIRTUAL_I)
	                ChnStatus_e etmpStatus = CHN_BOTTOM;
	                CIpcManage::Instance()->GetIpcConnectStatus(pHd->Channel, &etmpStatus, NULL, true);
	                if (CHN_ONLINE != etmpStatus)
	                	pHd->bHide = 0;
                #endif
                }
            }
            mLastIFrame = sb;
        }
    }
	
    bool bNeedNotify = mFrames.empty() && m_bEnNotify;
    mFrames.push_back(wb);
    bool bDisableReader = mFrames.size() > 200;
    mLocker.unlock();

    if (bNeedNotify) {
        notify(mNotifyFd);

        if (mNotifyCb)
            mNotifyCb(m_pNotifyData);
    }

    if (bDisableReader)
        enableReader(false);

    if (m_bEnReader && !m_bPending) {
        m_bPending = true;
        if (m_bIsPreview)
            mSReader.read(std::bind(&FReader::dataCallback, this, std::placeholders::_1, ++mSessionId));
        else
            mSReader.read(std::bind(&FReader::dataCallback, shared_from_this(), std::placeholders::_1, ++mSessionId));
    }
}
