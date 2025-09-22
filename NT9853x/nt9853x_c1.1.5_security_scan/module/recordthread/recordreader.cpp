#include <boost/typeof/typeof.hpp>
#include <boost/bind/bind.hpp>
#include "RSFrame.h"
#include <hl/net_driver.h>
#include "include/recordreader.h"
#include "commondebug.h"
#include "rs_securec.h"
#include "commonfunc.h"
#ifdef _SUPPORT_MOTIONSEARCH_
#include "motionsearch.h"
#endif
#ifdef SECURE_RSBUFFER
#include "streamcipher.h"
#endif
#include "json_param_manage.h"
#include <boost/function.hpp>
#include <sstream>

#define REC_CACHE_MAX_POS 256000
RecordMemCache *RecordMemCache::m_pSelf = NULL;

void RecordMemCache::Init()
{
    if (m_pSelf)
        return;

    m_pSelf = new RecordMemCache;
}

RecordMemCache::CacheNode *RecordMemCache::_takeNode(size_t bytes)
{
    hl::mutex::scoped_lock lock(mLocker);
    CacheNode *pNode = NULL;
    int curCacheSize = 0;
	unsigned char tmalloc_fg = 0;

    for (int i = 0; i < mCacheNodes.size(); i++) {
        curCacheSize += mCacheNodes[i]->Size;
        if (mCacheNodes[i]->InUsing)
            continue;

        if (!pNode) {
            pNode = mCacheNodes[i];
        } else {
            size_t sizeB = pNode->Size;
            if (sizeB == bytes)
                break;

            size_t sizeN = mCacheNodes[i]->Size;
            if (sizeN >= bytes && sizeN < sizeB)
                pNode = mCacheNodes[i];
        }
    }

    if (pNode) 
	{	
        if (pNode->Size < bytes) 
		{
			tmalloc_fg = 1;
        }
		else
		{
			if(bytes>REC_CACHE_MAX_POS && (pNode->Size-bytes)>REC_CACHE_MAX_POS)
			{
				tmalloc_fg = 1;
			}
		}

		if(1 == tmalloc_fg)
		{
			int oldSize = pNode->Size;
			
			free(pNode->pData);
            pNode->pData = allocMemory(bytes);
            pNode->Size = bytes;
            curCacheSize += pNode->Size - oldSize;
		}
    } 
	else 
	{
        pNode = new CacheNode;
        pNode->pData = allocMemory(bytes);
        pNode->Size = bytes;
        mCacheNodes.append(pNode);
        curCacheSize += pNode->Size;
    }
    pNode->InUsing = true;

    return pNode;
}

void RecordMemCache::_releaseNode(RecordMemCache::CacheNode *pNode)
{
    if (!pNode)
        return;

    hl::mutex::scoped_lock lock(mLocker);
    pNode->InUsing = false;
}


////////////////////////////////////////////////////////////////////////////////
RecordReader *RecordReader::m_pSelf = NULL;

static size_t bytesOf(const rs_buffer::shared_buffer &sb)
{
    RSFrameHead *pSeHd = (RSFrameHead *)sb.se_data();
    if (!pSeHd)
        return sb.size();

    if (pSeHd->FrameType == RSCBC256IFrame || pSeHd->FrameType == RSCBC256AFrame)
        return sb.size() + sb.se_size() - sizeof(RSFrameHead);

    return sb.size();
}

void RecordReader::Init(int maxChnCnt)
{
    if (m_pSelf)
        return;

    m_pSelf = new RecordReader(maxChnCnt);
}

RecordReader::RecordReader(int maxChnCnt)
#ifdef USE_IOSERVICE_POOL
	: mIOServ(IoSThreadPool::get_io_service())
#else
    : mIOServ(RecordService::get_io_service())
#endif
{
    RecordMemCache::Init();

    for (int i = 0; i < maxChnCnt; i++)
        mFReaders.push_back(new FReader(i, mIOServ));
}

void RecordReader::start(int chn, int streamType, int beforeSecs, uint64_t indexTime)
{
	DEBUG("chn:%d streamType=%d,beforeSecs=%d,indexTime=%lld",
			chn, streamType, beforeSecs, indexTime);
    mIOServ.post(std::bind(&RecordReader::_start, this, mFReaders[chn],
                             streamType, beforeSecs, indexTime));
}

void RecordReader::stop(int chn)
{
	DEBUG("chn:%d", chn);
    mFReaders[chn]->mLocker.lock();
    mFReaders[chn]->m_bStoping = true;
    mFReaders[chn]->mLocker.unlock();

	#ifdef USE_IOSERVICE_POOL
		IoSThreadPool::sync_call(std::bind(&RecordReader::_stop, this, mFReaders[chn]));
	#else
    	mIOServ.post(std::bind(&RecordReader::_stop, this, mFReaders[chn]));
    #endif    
}

void RecordReader::_start(RecordReader::FReader *pCt, int streamType, int beforeSecs,
                          uint64_t indexTime)
{
    if (pCt->m_bStarted) {
        if (streamType == pCt->mStreamType)
            return;

        pCt->stop();
    }

    pCt->start(streamType, beforeSecs, indexTime);
}

void RecordReader::_stop(RecordReader::FReader *pCt)
{
    pCt->stop();
}

void RecordReader::FReader::start(int streamType, int beforeSecs, uint64_t indexTime)
{
    hl::json::document doc;
    doc.AddMember("type", "av", doc.GetAllocator());
    rapidjson::Value object_node_id(rapidjson::kObjectType);
    object_node_id.AddMember("channel", mChn, doc.GetAllocator());
    object_node_id.AddMember("streamType", streamType, doc.GetAllocator());
    doc.AddMember("id", object_node_id, doc.GetAllocator());

    rapidjson::Value object_node_info(rapidjson::kObjectType);
    std::ostringstream os;
    os << "record_" << mChn;
    object_node_info.AddMember("reader", os.str(), doc.GetAllocator());
    if (beforeSecs >= 0)
        object_node_info.AddMember("before_time", beforeSecs, doc.GetAllocator());
    else
        object_node_info.AddMember("index_time", indexTime, doc.GetAllocator());

    doc.AddMember("info", object_node_info, doc.GetAllocator());

    mSReader.start(doc);

    mStreamType = streamType;
    m_bStarted = true;
    m_bPending = false;

    mLocker.lock();
    mFrames.clear();
    mDataSize = 0;
    m_bStoping = false;
    m_bFixIFrame = false;
    m_bFirstCall = true;
    mLocker.unlock();

    enableReader(true);
}

void RecordReader::FReader::stop()
{
    if (!m_bStarted)
        return;
    hl::mutex::scoped_lock lock(mLocker);
    m_bStarted = false;
    mFrames.clear();
    mDataSize = 0;
    m_bStoping = false;
    mSReader.stop();
    mLastFrame = rs_buffer::shared_buffer();
    mLastOffset = 0;
}

RecordReader::RecDataInfo RecordReader::FReader::takeData()
{
    hl::mutex::scoped_lock lock(mLocker);

    if (m_bStoping)
        return RecDataInfo();

    std::vector<rs_buffer::shared_buffer> shbs;
    size_t bytes = 0;

     
    size_t lastRemain = 0;
    size_t lastPadSz = 0;
    if (mLastFrame.data()) {
        lastRemain = bytesOf(mLastFrame) - mLastOffset;
        lastPadSz = (((lastRemain + 7) >> 3) << 3) - lastRemain;
        bytes = lastRemain + lastPadSz;
    }

     
    bool bDropFrame = false;
    for (int i = 0; i < mFrames.size(); i++) {
        rs_buffer::shared_buffer sb = mFrames[i];
        if (!sb.data()) {
            if (!m_bFixIFrame) {
            	m_bFixIFrame = true;
                bDropFrame = true;
                DEBUG("[RecordReader]: CH%d, frame overwrited, relocating I frame !\n", mChn + 1);
            }
        } else {
            if (m_bFixIFrame) {
                RSFrameHead *pHd = (RSFrameHead *)sb.data();
                if (pHd->FrameType != RSIFrame)
                    continue;

                m_bFixIFrame = false;

                if (m_bFirstCall && bDropFrame) {
                    shbs.clear();
                    bytes = 0;
                }
            }
			
            shbs.push_back(sb);
            bytes += ((bytesOf(sb) + 7) >> 3) << 3;
        }
    }

    if (m_bFirstCall && m_bFixIFrame) {
        shbs.clear();
        bytes = 0;
    }

     m_bFirstCall = false;

	if(0 == shbs.size() && mFrames.size()>0)
	{
		DEBUG("clear all mFrames data: size=%d, mLastFrame data: size=%d", 
				(int)mFrames.size(), (int)mLastFrame.size());
		mLastFrame = rs_buffer::shared_buffer();

		mFrames.clear();
        mDataSize = 0;
	}
		
    RecDataInfo info;
    size_t bufferSize = bytes / 4096 * 4096;

    if (bufferSize > 0) {
        mFrames.clear();
        mDataSize = 0;

        if (!shbs.empty()) {
             
            int extSize = bytes - bufferSize;
            while (extSize > 0 && !shbs.empty()) {
                rs_buffer::shared_buffer sb = shbs.back();
                size_t sbBytes = bytesOf(sb);
                size_t sizepd = ((sbBytes + 7) >> 3) << 3;
                extSize -= sizepd;
                if (extSize >= 0) {
                    bytes -= sizepd;
                    shbs.pop_back();
                    mFrames.prepend(sb);
                    mDataSize += sbBytes;
                }
            }

            info.Data.resize(bufferSize);
            char *pData = info.Data.data();
            char *pEnd = pData + bufferSize;

             
             
            rs_buffer::shared_buffer lastFm = mLastFrame;
            if (mLastFrame.data()) {
                size_t lastRealBytes = lastRemain + lastPadSz;
                if (lastRealBytes > info.Data.size()) {
                    DEBUG("chn%d, lastRealBytes:(%u) > info.Data.size():(%u), write next time!\n",
                                  mChn, lastRealBytes, info.Data.size());
                    mLocker.unlock();
                    return RecDataInfo();
                }

                RSFrameHead *pSeHd = (RSFrameHead *)mLastFrame.se_data();
                if (pSeHd && (pSeHd->FrameType == RSCBC256IFrame || pSeHd->FrameType == RSCBC256AFrame)) {
                    if (mLastOffset < mLastFrame.se_size()) {
                        size_t dstPos = 0;
                        size_t part1Bytes = mLastFrame.se_size() - mLastOffset;
                        size_t part2Bytes = mLastFrame.size() - mLastFrame.se_size();
						const void *pSeData = mEncryptBuf.empty() ? mLastFrame.se_data() : mEncryptBuf.data();
                        rs_memcpy_s(pData, info.Data.size(), (char *)pSeData + mLastOffset, part1Bytes);
                        dstPos += part1Bytes;
                        rs_memcpy_s(pData + dstPos, info.Data.size() - dstPos, (char *)mLastFrame.data() + mLastFrame.se_size(), part2Bytes);
                        dstPos += part2Bytes;
                        rs_memcpy_s(pData + dstPos, info.Data.size() - dstPos, (char *)mLastFrame.data() + sizeof(RSFrameHead),
                               mLastFrame.se_size() - sizeof(RSFrameHead));
                    } else if (mLastOffset < mLastFrame.size()) {
                        size_t dstPos = 0;
                        size_t partBytes2 = mLastFrame.size() - mLastOffset;
                        rs_memcpy_s(pData, info.Data.size(), (char *)mLastFrame.data() + mLastOffset, partBytes2);
                        dstPos += partBytes2;
                        rs_memcpy_s(pData + dstPos, info.Data.size() - dstPos, (char *)mLastFrame.data() + sizeof(RSFrameHead),
                               mLastFrame.se_size() - sizeof(RSFrameHead));
                    } else {
                        if (lastRemain > 0) {
                            size_t srcOffset = mLastOffset - mLastFrame.size() + sizeof(RSFrameHead);
                            rs_memcpy_s(pData, info.Data.size(), (char *)mLastFrame.data() + srcOffset, lastRemain);
                        }
                    }
                } else {
                    if (lastRemain > 0)
                        rs_memcpy_s(pData, info.Data.size(), (char *)mLastFrame.data() + mLastOffset, lastRemain);
                }

                if (lastPadSz)
					memset(pData + lastRemain, 0, lastPadSz);

                pData += lastRemain + lastPadSz;
                mLastFrame = rs_buffer::shared_buffer();
                mLastOffset = 0;
                mEncryptBuf.clear();
            }

            for (size_t i = 0; i < shbs.size(); i++) {
                const rs_buffer::shared_buffer &sb = shbs[i];
                RSFrameHead *pHd = (RSFrameHead *)sb.data();
                RSFrameHead *pSeHd = (RSFrameHead *)sb.se_data();
                bool bKeyFrame = false;
                bool bHide = false;
                uint64_t keyFmTime = 0;
                mEncryptBuf.clear();

                if (pHd->FrameType == RSIFrame || pHd->FrameType == RSVirIFrame) {
                    bKeyFrame = true;
                    keyFmTime = pHd->Time;
                    if (pHd->FrameType == RSIFrame) {
                        #ifdef _SUPPORT_MOTIONSEARCH_
						    MotionSearch::Instance()->GetrecIframeTime(pHd->Time);
                        #endif
                        BOOST_AUTO(const &fi, sb.frame_info.access());
                        if (fi.IsObject()) {
                            BOOST_AUTO(it_hide, fi.FindMember("bHide"));
                            if (it_hide != fi.MemberEnd() && it_hide->value.IsBool()) {
                                bHide = it_hide->value.GetBool();
                                if (bHide) {
                                    BOOST_AUTO(it_time, fi.FindMember("time"));
                                    if (it_time != fi.MemberEnd() && it_time->value.IsUint64()) {
                                        //DEBUG("************ keyFmTime:%llu, it_time->value.GetUint64():%llu", keyFmTime, it_time->value.GetUint64());
                                        keyFmTime = it_time->value.GetUint64();

                                        if (pSeHd && pSeHd->FrameType == RSCBC256IFrame) {
                                            const size_t hdBytes = sizeof(RSFrameHead);
                                            mEncryptBuf.resize(hdBytes + 256);
                                            rs_memcpy_s(mEncryptBuf.data(), mEncryptBuf.size(), pSeHd, hdBytes);
                                            StreamCipher::Instance()->encrypt((char *)sb.data() + hdBytes, mEncryptBuf.data() + hdBytes,
                                                                         mEncryptBuf.size() - hdBytes, keyFmTime);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                char *pFmPos = pData;
                size_t sbBytes = bytesOf(sb);
                if (size_t(pEnd - pData) >= sbBytes) {
                    if (pSeHd && (pSeHd->FrameType == RSCBC256IFrame || pSeHd->FrameType == RSCBC256AFrame)) {
						const void *pSeData = mEncryptBuf.empty() ? sb.se_data() : mEncryptBuf.data();
                        rs_memcpy_s(pData, info.Data.size(), pSeData, sb.se_size());
                        rs_memcpy_s(pData + sb.se_size(), info.Data.size() - sb.se_size(), (char *)sb.data() + sb.se_size(),
                               sb.size() - sb.se_size());
                        rs_memcpy_s(pData + sb.size(), info.Data.size() - sb.se_size(), (char *)sb.data() + sizeof(RSFrameHead),
                               sb.se_size() - sizeof(RSFrameHead));
                    } else {
                        rs_memcpy_s(pData, info.Data.size(), sb.data(), sb.size());
                    }

                    RSFrameHead *pBufHd = (RSFrameHead *)pData;
                    pBufHd->FrameSize = sbBytes - sizeof(RSFrameHead);
                    if (bHide) {
                        pBufHd->bHide = true;
                        pBufHd->Time = keyFmTime;
                    }

                    size_t pdSz = (((sbBytes + 7) >> 3) << 3) - sbBytes;
                    if (pdSz)
                        memset(pData + sbBytes, 0, pdSz);

                    pData += sbBytes + pdSz;
                } else {
                     
                    size_t cpBtyes = pEnd - pData;
                    if (cpBtyes >= sizeof(RSFrameHead)) {
                        mLastFrame = sb;
                        mLastOffset = cpBtyes;
                        if (pSeHd && (pSeHd->FrameType == RSCBC256IFrame || pSeHd->FrameType == RSCBC256AFrame)) {
                            const void *pSeData = mEncryptBuf.empty() ? sb.se_data() : mEncryptBuf.data();
                            if (cpBtyes >= sb.se_size()) {
								rs_memcpy_s(pData, info.Data.size(), pSeData, sb.se_size());
                                if (cpBtyes >= sb.size()) {
                                    rs_memcpy_s(pData + sb.se_size(), info.Data.size() - sb.se_size(), (char *)sb.data() + sb.se_size(),
                                           sb.size() - sb.se_size());
                                    if (cpBtyes > sb.size()) {
                                        rs_memcpy_s(pData + sb.size(), info.Data.size() - sb.se_size(), (char *)sb.data() + sizeof(RSFrameHead),
                                               cpBtyes - sb.size());
                                    }
                                } else {
                                    rs_memcpy_s(pData + sb.se_size(), info.Data.size() - sb.se_size(), (char *)sb.data() + sb.se_size(),
                                           cpBtyes - sb.se_size());
                                }
                            } else {
								rs_memcpy_s(pData, info.Data.size(), pSeData, cpBtyes);
                            }
                        } else {
                            rs_memcpy_s(pData, info.Data.size(), (char *)sb.data(), cpBtyes);
                        }

                        RSFrameHead *pBufHd = (RSFrameHead *)pData;
                        pBufHd->FrameSize = sbBytes - sizeof(RSFrameHead);
                        if (bHide) {
                            pBufHd->bHide = true;
                            pBufHd->Time = keyFmTime;
                        }

                        pData += cpBtyes;
                    } else {
                        memset(pData, 0, cpBtyes);
                        pData += cpBtyes;
                        mFrames.push_front(sb);
                        mDataSize += sbBytes;
                        shbs.pop_back();
                        i--;
                        break;
                    }
                }

                if (bKeyFrame) {
                    FrameInfo fInfo;
                    fInfo.IndexTime = sb.index_time;
                    fInfo.pPos = pFmPos;
                    fInfo.FrameType = pHd->FrameType;
                    fInfo.FrameSize = sbBytes - sizeof(RSFrameHead);
                    fInfo.FrameNo = pHd->FrameNo;
                    fInfo.Time = keyFmTime;
                    fInfo.IFrameNoOffset = pHd->VideoHead.IFrameNoOffset;
                    fInfo.bIsRef = bHide;
                    info.IVFrames.push_back(fInfo);
                }
            }

            info.EndFrame = shbs.empty() ? lastFm : shbs.back();
        }
    }

    if (!m_bEnReader)
        mIOServ.post(std::bind(&RecordReader::FReader::enableReader, this, true));

    return info;
}

void RecordReader::FReader::enableReader(bool yes)
{
    hl::mutex::scoped_lock lock(mLocker);

    m_bEnReader = yes;
    if (!m_bEnReader || m_bPending)
        return;

    m_bPending = true;
	 
	if(!(m_bStarted == false && m_bLastStarted == true))
	{
		mSReader.read(std::bind(&FReader::dataCallback, this, std::placeholders::_1, ++mSessionId));
	}
	m_bLastStarted = m_bStarted;
}

void RecordReader::FReader::dataCallback(const rs_buffer::weak_buffer& wb, uint64_t sessionId)
{
    m_bPending = false;

	mLocker.lock();
    if(!m_bStarted || sessionId != mSessionId)
    {
    	mLocker.unlock();
    	return;
    }
     
    rs_buffer::shared_buffer sb = wb;
    if (sb.data())
    {
    	mFrames.push_back(wb);
        mDataSize += sb.size();
    }

	#if defined(_SDK_SC335X_16M_) || defined(_SDK_SC30KQ_128M_)
    static size_t maxDataSize = 1 * 1024 * 1024;
	#else
    static size_t maxDataSize = 3 * 1024 * 1024;
    #endif
    bool bDisableReader =  mDataSize > maxDataSize;
    mLocker.unlock();

    if (bDisableReader)
    {
        enableReader(false);
    }
	
	 
	mLocker.lock();
    if (m_bEnReader && !m_bPending) {
        m_bPending = true;
		if(m_bLastStarted == m_bStarted)
		{
        	mSReader.read(std::bind(&FReader::dataCallback, this, std::placeholders::_1, ++mSessionId));
		}
    }
	mLocker.unlock();
	return;
}

