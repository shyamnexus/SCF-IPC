/*
 * 	
 * 	File name: recordthread.cpp
 *	Author:
 *	Date:11/23/2012 
 *	Description: 
 *	History: draft
 */
#define BOOST_BIND_GLOBAL_PLACEHOLDERS
#include <stdlib.h>
#include <malloc.h>
#include "recordthread.h"
#include "mainthread.h"
#include "alarmlist.h"
#include "recordreader.h"
#include "hddmanage.h"
#ifdef _SUPPORT_SDCAPTURE_
#include "hddCapturer.h"
#endif
#ifdef _SUPPORT_STREAM_THUMBNAIL_
#include "thumbnailmanage.h"
#endif
#ifdef SECURE_RSBUFFER
#include "streamcipher.h"
#endif
#ifdef _SUPPORT_NETHDD_
#include "nasmanage.h"
#endif
#include "json_param_manage.h"
#ifdef _SUPPORT_RS_CLOUD_
#include "rs_cloud.h"
#endif
#if defined(__PLATFORM_NT9856X__) || defined(_SDK_SC338Q_64M_) || defined(__PLATFORM_NT9853X__)
#include "recordmanage.h"
#endif
#include "cmder.h"
#include "filemanage.h"

RS_VOID *RecordThreadEntry(RS_VOID *para)
{
	prctl(PR_SET_NAME, (unsigned long)"record", 0,0,0);
	DEBUG("RecordThreadEntry pid=%d\n", getpid());

	if (para != NULL)
	{
		((CRecordThread *)para)->RecordThreadBody();
	}

	return NULL;
}

RS_S32 CRecordThread::PreRecordSecs(RS_S32 recChn)
{
    //const IpcSysJsonPara::RecGeneralParam_t* pRecGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RecGeneralParam_t>(IpcSysJsonPara::TYPE_RECORD_GENERAL);
    const IpcSysJsonPara::RecGeneralParam_t* pRecGenParam = NULL;
	GetStructPtrM(pRecGenParam, IpcSysJsonPara::RecGeneralParam_t, IpcSysJsonPara::TYPE_RECORD_GENERAL);
    
	switch (pRecGenParam[recChn].PreRecSwitch)
	{
		case 0:
		default:
			return 0;
			break;
		case 1:
			return 10;
			break;
	}

	return -1;
}

 
static RS_S32 CompareIFrameDate(record_time_t &t1, record_time_t &t2)
{
	RS_U32 time1 = 0, time2 = 0;

	time2 = (RS_U32)t2.year << 9 | t2.month << 5 | t2.day;
	if (0 == time2)
		return 0;
	time1 = (RS_U32)t1.year << 9 | t1.month << 5 | t1.day;


	if (time1 == time2)
		return 0;
	else
		return (time1 > time2) ? 1 : -1;
}

//#if !defined(SUPPORT_VE_VIRTUAL_I)

//static RS_S32 CompareIFrameSecond(record_time_t &t1, record_time_t &t2)
//{
//	t1.reserved = 0;
//	t2.reserved = 0;

//	if (t1.datetime == t2.datetime)
//		return 0;
//	else
//		return (t1.datetime > t2.datetime) ? 1 : -1;
//}
//#endif

 
static RS_S32 CompareIFrameInterval(record_time_t &t1, record_time_t &t2)
{
	RS_S32 time1 = 0, time2 = 0;
	if(!t2.datetime)
		return 1;
	time1 = t1.hour * 3600 + t1.minute * 60 + t1.second;
	time2 = t2.hour * 3600 + t2.minute * 60 + t2.second;

	return (time1 - time2);
}

#define VALID_YEAR(year) (year <= 37)
#define VALID_MONTH(month) ((month >= 1) && (month <= 12))
#define VALID_DAY(day) ((day >= 1) && (day <= 31))
#define VALID_HOUR(hour) (hour <= 23)
#define VALID_MINUTE(minute) (minute <= 59)
#define VALID_SECOND(second) (second <= 59)


CRecordThread::CRecordThread()
{
	RecordReader::Init(MAX_CHN_NUM);
	for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
	{
		m_RecordControl[i]	= RCT_IDLE;   
		m_RecordChnFd[i]	= -1;		  
        m_KeyFrameType[i] = 0;
		rs_memset_s(&m_KeyFrameTime[i], sizeof(record_time_t), 0, sizeof(record_time_t));
		m_RecStartTime[i] = 0;
		rs_memset_s(m_RecAttr, sizeof(m_RecAttr), 0, sizeof(m_RecAttr));
		m_ErrCount[i] = 0;
	}
	m_RecordThreadRun	 = RS_TRUE;
	m_HddOverwrite		 = RS_FALSE;
    //m_RecordThreadState  = RECORD_THREAD_RUNNING;
	m_HddStatus = HDD_REC_STATUS_DISKLOST;
	m_s32LastWriteHddId = -1;
    //pthread_mutex_init(&m_ThreadControlLock, NULL);
    //m_pDataBuf = NULL;
    //m_DataBufSize = 0;

	if (CreateDetachedThread(RecordThreadEntry, this) < 0)
	{
		DEBUG("create record thread failed\n");
		exit(1);
	}
}

CRecordThread::~CRecordThread()
{
#ifdef SUPPORTED_PIC	
	pthread_mutex_destroy(&m_ThreadCaptureLock);
#endif
}

RS_VOID CRecordThread::SetHddOverWriteSwitch(RS_BOOL OverWrite, RS_U32 hours)
{
	rfs_attr_t rfs_attr;
	static RS_BOOL LastOverWrite = RS_FALSE;

	if (HDD_REC_STATUS_DISKLOST == m_HddStatus)
		return;

	DEBUG("OverWrite<%d> hours<%d>", OverWrite, hours);

	if (OverWrite)
	{
		rfs_get_attr(&rfs_attr);
		rfs_attr.disk_full_handle = RFS_DISK_LOOP_WRITE;
        rfs_attr.rec_del_time = hours;
        rfs_set_attr(&rfs_attr);
        m_HddOverwrite = RS_TRUE;
        if (RS_FALSE == LastOverWrite)
        {
            if (HDD_REC_STATUS_DISKLOST != m_HddStatus) 
            {
                RsCondLock::RsObjLock threadLock(m_ThreadControlLock);
                m_HddStatus = HDD_REC_STATUS_VALID;
                m_ThreadControlLock.sendsignal();
            }
            LastOverWrite = RS_TRUE;
        }
    }
	else
	{
		rfs_get_attr(&rfs_attr);
		rfs_attr.disk_full_handle = RFS_DISK_WARN_ONLY;
		rfs_attr.rec_del_time = hours;
		rfs_set_attr(&rfs_attr);
		m_HddOverwrite = RS_FALSE;
		LastOverWrite = RS_FALSE;
	}

	#ifdef _SUPPORT_RS_CLOUD_
		RsCloud::Instance()->PushDevStatus();
	#endif
}

RS_VOID CRecordThread::SetValidHddFlag(RS_BOOL valid)
{
    CObjectLock objectLock(&CFileManage::Instance()->m_aCMutLockRfs);
	if(valid)
	{
		if (rfs_work_start(DISK_GROUP_TYPE_RW, 0))
		{
			m_HddStatus = HDD_REC_STATUS_NOSPACE;
			DEBUG("rfs work start failed!\n");
		}
		else
		{
			m_HddStatus = HDD_REC_STATUS_VALID;
			DEBUG("rfs work start ok!\n");
		}
	}
	else
	{
		m_HddStatus = HDD_REC_STATUS_DISKLOST;
	}
}

RS_BOOL CRecordThread::IsHddCanBeWrite()
{
	if (HDD_REC_STATUS_VALID == m_HddStatus)
		return RS_TRUE;
	return RS_FALSE;
}

RS_S32 CRecordThread::StartRecord(channelid_t chn, rec_attr_t *pRecAttr, RS_S32 PreRecINum, MENC_STREAM_TYPE_E recMode)
{
	 
	if (pRecAttr == NULL || chn >= MAX_CHN_NUM )
	{
		DEBUG("invalid parameter\n");
		return -1;
	}

    RsMuteLock::RsObjLock lock(m_RecordChnLock[chn]);
	/*if channel is not in IDEL status ,cant start*/
	if (m_RecordControl[chn] != RCT_IDLE)
	{
        DEBUG("chn%d record condition busy!\n", chn);
		return -1;
	}

	 
	m_RecAttr[chn] = *pRecAttr;
	DEBUG("m_RecAttr[%d] norm=%d resolution=%d type=%d\n", chn, 
				m_RecAttr[chn].rec_norm, m_RecAttr[chn].rec_resolution, m_RecAttr[chn].rec_type);
	
	//stream_buffer::stream_id streamId(chn, mStreamBufStreamType[recMode]);
	//mRecordReader[chn] = stream_buffer::start_record(streamId);
    mRecMode[chn] = recMode;
	
    //m_bFirstWrite[chn] = RS_TRUE;
	/*open channel*/
	if (m_RecordChnFd[chn] < 0)
	{
		m_RecordChnFd[chn] = rfs_channel_open(chn, DISK_GROUP_TYPE_RW);
		DEBUG("rfs_channel_open chn%d fd%d\n", chn, m_RecordChnFd[chn]);
		if (m_RecordChnFd[chn] < 0)
		{
			goto OPEN_FAIELD;
		}
	}

	m_RecordControl[chn] = RCT_WRITE_STARTING;	
    RecordReader::StartRecord(chn, recMode, PreRecINum);
	return 0;

OPEN_FAIELD:
	RecordReader::StopRecord(chn);
	/*if start failed ,turn the status to idel*/
	m_RecordControl[chn] = RCT_IDLE;
	DEBUG("chn%d start record failed!\n", chn);

	return -1;
}

RS_S32 CRecordThread::StopRecord(channelid_t chn)
{
    if (chn >= MAX_CHN_NUM)
    {
        DEBUG("invalid chn%d", chn);
        return -1;
    }

    RsMuteLock::RsObjLock lock(m_RecordChnLock[chn]);
    if (m_RecordControl[chn] == RCT_IDLE)
    {
        DEBUG("chn:%d had already stopped\n ", chn);
        return 0;
    }

    if (m_RecordChnFd[chn] >= 0)
    {
        if (m_RecordControl[chn] == RCT_STARTSUCC)
        {
            if (rfs_write_stop(m_RecordChnFd[chn], &m_KeyFrameTime[chn], 0) != 0)
            {
                DEBUG("chn%d rfs_write_stop failed!\n", chn);
            }
            //m_bFirstWrite[chn] = RS_TRUE;
            //m_bFirstGet[chn] = RS_TRUE;
            //m_RecordControl[chn] = RCT_WRITE_STARTING;
            rs_memset_s(&m_KeyFrameTime[chn], sizeof(record_time_t), 0, sizeof(record_time_t));
            m_KeyFrameType[chn] = 0;
        }

        if (rfs_channel_close(m_RecordChnFd[chn], RFS_NORMAL) != 0)
        {
            DEBUG("chn%d rfs_channel_close failed!\n", chn);
        }
        else
        {
            DEBUG("chn%d rfs_channel_close ok!\n", chn);
        }
        m_RecordChnFd[chn] = -1;
    }

    RecordReader::StopRecord(chn);
    m_RecordControl[chn] = RCT_IDLE;
    return 0;
}


RS_S32 CRecordThread::ResetRecord(channelid_t chn, rec_attr_t *pRecAttr, RS_S32 PreRecINum, MENC_STREAM_TYPE_E recMode)
{
     
    if (pRecAttr == NULL || chn >= MAX_CHN_NUM )
    {
        DEBUG("chn%d invalid parameter\n", chn);
        return -1;
    }

    if (recMode >= MENC_TYPE_BUTT)
    {
        DEBUG("chn[%d]-rec mode err, mode:%d\n", chn, recMode);
        return -1;
    }

    RsMuteLock::RsObjLock lock(m_RecordChnLock[chn]);
     
    m_RecAttr[chn] = *pRecAttr;
    DEBUG("chn%d norm=%d resolution=%d type=%d\n", chn,
          m_RecAttr[chn].rec_norm, m_RecAttr[chn].rec_resolution, m_RecAttr[chn].rec_type);

    if (mRecMode[chn] != recMode)
    {
        if (m_RecordControl[chn] == RCT_STARTSUCC)
        {
            DEBUG("chn%d changed record buffer!\n", chn);
            if (rfs_write_stop(m_RecordChnFd[chn], &m_KeyFrameTime[chn], 0) != 0)
            {
                DEBUG("chn%d rd%d rfs_write_stop failed!\n", chn, m_RecordChnFd[chn]);
            }
        }

        m_RecordControl[chn] = RCT_WRITE_STARTING;
        mRecMode[chn] = recMode;
        RecordReader::StartRecord(chn, recMode, 0);
    }
    else
    {
        if (m_RecordControl[chn] == RCT_STARTSUCC)
        {
             
            struct timeval tv;
            gettimeofday(&tv, NULL);
            if (tv.tv_sec < m_RecStartTime[chn] + MIN_PACKET_TIME)
            {
                DEBUG("chn%d rd%d only set current rec_attr\n", chn, m_RecordChnFd[chn]);
                struct tm tm;
                localtime_r(&tv.tv_sec, &tm);
                rfs_setcurrec_attr(m_RecordChnFd[chn], &m_RecAttr[chn], tm.tm_mday, 1);
            }
            else
            {
                if (rfs_write_stop(m_RecordChnFd[chn], &m_KeyFrameTime[chn], 0) != 0)
                {
                    DEBUG("chn%d rd%d rfs_write_stop failed!\n", chn, m_RecordChnFd[chn]);
                }
                RecordReader::StopRecord(chn);
                RecordReader::StartRecord(chn, recMode, PreRecINum);
                m_RecordControl[chn] = RCT_WRITE_STARTING;
            }
        }
    }

    return 0;
}

RS_S32 CRecordThread::OverWriteRecord(record_time_t *pTime)
{
	RS_S32 chn;

	if (pTime == NULL)
	{
		return -1;
	}

	for (chn = 0; chn < MAX_CHN_NUM; chn++)
	{
        m_RecordChnLock[chn].lock();
	}

	if (0 == rfs_delete_record(pTime, 0))
	{
		DEBUG("rfs_del_recorder(%02d-%02d-%02d %02d:%02d:%02d) ok!\n", 
			pTime->year,pTime->month,pTime->day,pTime->hour,pTime->minute,pTime->second);
	}
	else
	{
		DEBUG("rfs_del_recorder(%02d-%02d-%02d %02d:%02d:%02d) failed!\n", 
			pTime->year,pTime->month,pTime->day,pTime->hour,pTime->minute,pTime->second);
	}

	for (chn = MAX_CHN_NUM - 1; chn >= 0; chn--)
	{
        m_RecordChnLock[chn].unlock();
	}

	return 0;
}

int CRecordThread::u64ToRecTime(RS_U64 u64Time, record_time_t &time)
{
    struct tm trueTime = {0};
    long tmpTvSecc = 0;

    tmpTvSecc = u64Time/1000000;
    gmtime_r(&tmpTvSecc, &trueTime);
    time.year   = trueTime.tm_year - 100;/*means  +1900-2000*/
    time.month  = trueTime.tm_mon + 1;
    time.day    = trueTime.tm_mday;
    time.hour   = trueTime.tm_hour;
    time.minute = trueTime.tm_min;
    time.second = trueTime.tm_sec;
    return 0;
}

RS_S32 CRecordThread::DoWriteStream(channelid_t chn, const RecordReader::RecDataInfo &dataInfo, RS_U32 &iframeNr)
{
    data_info_t stDataInfo{};
    RS_S32 retval = 0, bChangeEvent = 0, IFramePos = -1, secVal = 0, dataOffset = 0,
           iframeNum = dataInfo.IVFrames.size() - iframeNr, ReadBlockSize = dataInfo.Data.size();

    if (iframeNr)
    {
        dataOffset = (dataInfo.IVFrames[iframeNr].pPos - dataInfo.Data.constData()) / 4096 * 4096;
        ReadBlockSize = ReadBlockSize - dataOffset;
    }

    if (m_RecordControl[chn] == RCT_WRITE_STARTING && iframeNum <= 0)
    {
         
        if (0 == m_ErrCount[chn]++ % 100)
            DEBUG("chn%d write_start block have no i-frame,reget\n", chn);
        return 2;
    }

     
    rs_memset_s(&stDataInfo, sizeof(stDataInfo), 0, sizeof(stDataInfo));

#ifdef _SUPPORT_STREAM_THUMBNAIL_
    data_info_t stThumbnailInfo{};
    unsigned long long u64ThumbnailTotalSize = 0;
    std::vector<std::shared_ptr<ThumbnailData_S>> vThumbnailDataPtr;
#endif

    if (iframeNum > 0)
    {
        stDataInfo.kframe = new kframe_info_t[iframeNum];
        if (stDataInfo.kframe == NULL)
        {
            return 1;
        }

        rs_memset_s(stDataInfo.kframe, iframeNum * sizeof(kframe_info_t), 0, iframeNum * sizeof(kframe_info_t));

#ifdef _SUPPORT_STREAM_THUMBNAIL_
        stThumbnailInfo.kframe = new kframe_info_t[iframeNum];
        if (stThumbnailInfo.kframe == NULL)
        {
            return 1;
        }

        rs_memset_s(stThumbnailInfo.kframe, iframeNum * sizeof(kframe_info_t), 0, iframeNum * sizeof(kframe_info_t));
#endif
    }

    record_time_t time{};
    RS_S32 frameLen = 0;

    for (RS_U32 i = iframeNr; i < iframeNr + iframeNum; i++)
    {
        u64ToRecTime(((RSFrameHead *)dataInfo.IVFrames[i].pPos)->Time, time);

        if (!(m_RecordControl[chn] == RCT_WRITE_STARTING && stDataInfo.kframe_count == 0))
        {
            /*change event when Not the same day of the two I frames */
            if (CompareIFrameDate(time, m_KeyFrameTime[chn]))
            {
                bChangeEvent = 1;
                IFramePos = i;

                RSFrameHead &frameHead = *(RSFrameHead *)dataInfo.IVFrames[i].pPos;
                kframe_info_t &kframe = stDataInfo.kframe[stDataInfo.kframe_count++];
                frameLen = (frameHead.FrameSize + sizeof(RSFrameHead) + 7) / 8 * 8;
                kframe.time = time;
                kframe.offset = (char *)dataInfo.IVFrames[i].pPos - dataInfo.Data.constData() - dataOffset;
                kframe.length = frameLen;

                if (dataInfo.IVFrames[i].bIsRef)
                {
                    kframe.frameType = 'H';
                }
                else
                {
                    kframe.frameType = frameHead.FrameType;
                }

                kframe.frameNo = frameHead.FrameNo;
#if defined(SUPPORT_AVBR)
                kframe.refFrameNo = kframe.frameNo;
#else
                kframe.refFrameNo = frameHead.FrameNo - frameHead.VideoHead.IFrameNoOffset;
#endif
                break;
            }

            /*calculate the different seconds of the current i iframe with last i iframe.if equal, ignore it,
             *and if less or more half mininute, change event, or use it*/

            if (dataInfo.IVFrames[i].bIsRef)
            {
                RSFrameHead *pHd = (RSFrameHead *)dataInfo.IVFrames[i].pPos;
                pHd->FrameType = 'H';
            }
            else
            {
                secVal = CompareIFrameInterval(time, m_KeyFrameTime[chn]);
                if (!secVal)
                {
                    if (!(m_KeyFrameType[chn] == 'V' &&
                        (((RSFrameHead *)dataInfo.IVFrames[i].pPos)->FrameType == 'I' || ((RSFrameHead *)dataInfo.IVFrames[i].pPos)->FrameType == 'K')))
                        continue;
                }
                else if (secVal < 0 || secVal >= TIMEINTERVAL)
                {
                    bChangeEvent = 2;
                    IFramePos = i;
                    break;
                }

#if defined(MODIFY_END_TIME)
                if (m_ReadEndFlag[chn] == 1)
                {
                    retval = CompareIFrameSecond(time, m_ReadEndTime[chn]);
                    if (retval >= 0)
                    {
                        ReadBlockSize = (dataInfo.IVFrames[i].pPos - dataInfo.Data.constData() + BLOCK_SIZE_4K - 1) / BLOCK_SIZE_4K * BLOCK_SIZE_4K;
                        m_ReadEndFlag[chn] = 2;
                        bChangeEvent = 3;
                        IFramePos = i;
                        break;
                    }
                }
#endif
            }
        }
        else
        {
            rs_memset_s(&m_KeyFrameTime[chn], sizeof(record_time_t), 0, sizeof(record_time_t));
            m_KeyFrameType[chn] = 0;

            /*the first i iframe's time of event must be valid*/
            if (!(VALID_YEAR(time.year) && VALID_MONTH(time.month) && VALID_DAY(time.day) &&
                  VALID_HOUR(time.hour) && VALID_MINUTE(time.minute) && VALID_SECOND(time.second)))
            {
                DEBUG("chn%d write start invalided time, 20%02d-%02d-%02d %02d:%02d:%02d\n",
                      chn, time.year, time.month, time.day, time.hour, time.minute, time.second);
                continue;
            }
        }

        RSFrameHead &frameHead = *(RSFrameHead *)dataInfo.IVFrames[i].pPos;
        kframe_info_t &kframe = stDataInfo.kframe[stDataInfo.kframe_count++];
        frameLen = (frameHead.FrameSize + sizeof(RSFrameHead) + 7) / 8 * 8;
        kframe.time = time;
        kframe.offset = (char *)dataInfo.IVFrames[i].pPos - dataInfo.Data.constData() - dataOffset;
        kframe.length = frameLen;

        if (dataInfo.IVFrames[i].bIsRef)
        {
            kframe.frameType = 'H';
        }
        else
        {
            kframe.frameType = frameHead.FrameType;
            m_KeyFrameTime[chn] = time;
            m_KeyFrameType[chn] = frameHead.FrameType;
        }

        kframe.frameNo = frameHead.FrameNo;
#if defined(SUPPORT_AVBR)
        kframe.refFrameNo = kframe.frameNo;
#else
        kframe.refFrameNo = frameHead.FrameNo - frameHead.VideoHead.IFrameNoOffset;
#endif

#ifdef _SUPPORT_STREAM_THUMBNAIL_
        std::shared_ptr<ThumbnailData_S> pstThumbnailData = NULL;

        
        if (m_RecordControl[chn] == RCT_WRITE_STARTING)
        {
            pstThumbnailData = ThumbnailManage::Instance()->GetLatestThumbnailData(chn);
        }
        else
        {
            pstThumbnailData = ThumbnailManage::Instance()->GetThumbnailData(chn, ((RSFrameHead *)dataInfo.IVFrames[i].pPos)->Time,
                                                                             ((RSFrameHead *)dataInfo.IVFrames[i].pPos)->FrameNo);
        }

        if (pstThumbnailData)
        {
            vThumbnailDataPtr.push_back(pstThumbnailData);
            u64ThumbnailTotalSize += (sizeof(pstThumbnailData->stFrameHead) + pstThumbnailData->vImageData.size() + 7) / 8 * 8;
        }
#endif
        IFramePos = i;
    }

    if (m_RecordControl[chn] == RCT_WRITE_STARTING)
    {
#ifdef SECURE_RSBUFFER
        if ((stDataInfo.kframe_count <= 0) ||
            (StreamCipher::Instance()->needEncrypt() &&
             stDataInfo.kframe_count &&
             (stDataInfo.kframe[0].frameType != RSCBC256IFrame) &&
             (stDataInfo.kframe[0].frameType != 'H')) ||
            (!StreamCipher::Instance()->needEncrypt() &&
             stDataInfo.kframe_count &&
             (stDataInfo.kframe[0].frameType != 'I') &&
             (stDataInfo.kframe[0].frameType != 'H')))

#else
        if ((stDataInfo.kframe_count <= 0) ||
            (stDataInfo.kframe_count &&
             (stDataInfo.kframe[0].frameType != 'I') &&
             (stDataInfo.kframe[0].frameType != 'H')))
#endif
        {
            if (stDataInfo.kframe)
            {
                delete[] stDataInfo.kframe;
                stDataInfo.kframe = NULL;
            }

            DEBUG("chn%d write start invalided iframe\n", chn);
            return 3;
        }
    }

#ifdef _SUPPORT_STREAM_THUMBNAIL_
    unsigned long long u64ThumbnailOffset = 0;
    std::vector<char> vThumbnailData(u64ThumbnailTotalSize, 0);

    for (auto iter = vThumbnailDataPtr.begin(); iter != vThumbnailDataPtr.end(); iter++)
    {
        std::shared_ptr<ThumbnailData_S> pstThumbnailData = *iter;

        rs_memcpy_s(vThumbnailData.data() + u64ThumbnailOffset, vThumbnailData.size(),
                    &pstThumbnailData->stFrameHead, sizeof(pstThumbnailData->stFrameHead));
        rs_memcpy_s(vThumbnailData.data() + u64ThumbnailOffset + sizeof(pstThumbnailData->stFrameHead), vThumbnailData.size(),
                    pstThumbnailData->vImageData.data(), pstThumbnailData->vImageData.size());

        u64ToRecTime(pstThumbnailData->stFrameHead.Time, stThumbnailInfo.kframe[stThumbnailInfo.kframe_count].time);
        stThumbnailInfo.kframe[stThumbnailInfo.kframe_count].length = (sizeof(pstThumbnailData->stFrameHead) + pstThumbnailData->vImageData.size() + 7) / 8 * 8;
        stThumbnailInfo.kframe[stThumbnailInfo.kframe_count].offset = u64ThumbnailOffset;

        u64ThumbnailOffset += stThumbnailInfo.kframe[stThumbnailInfo.kframe_count].length;
        stThumbnailInfo.kframe_count++;
    }

    if ((m_RecordControl[chn] == RCT_WRITE_STARTING) && (stThumbnailInfo.kframe_count <= 0))
    {
        if (stThumbnailInfo.kframe)
        {
            delete[] stThumbnailInfo.kframe;
            stThumbnailInfo.kframe = NULL;
        }

        DEBUG("write start invalided iframe");
        return 3;
    }
#endif

    ReadBlockSize = (ReadBlockSize + BLOCK_SIZE_4K - 1) / BLOCK_SIZE_4K * BLOCK_SIZE_4K;

    if (m_RecordControl[chn] == RCT_WRITE_STARTING)
    {
        DEBUG("chn%d rec start time:20%02d-%02d-%02d %02d:%02d:%02d\n", chn,
              stDataInfo.kframe[0].time.year, stDataInfo.kframe[0].time.month, stDataInfo.kframe[0].time.day,
              stDataInfo.kframe[0].time.hour, stDataInfo.kframe[0].time.minute, stDataInfo.kframe[0].time.second);

        if (bChangeEvent == 2 && stDataInfo.kframe_count <= 1)
        {
            retval = ReadBlockSize;
        }
        else
        {
#if !defined(_SDK_SC335X_16M_) && !defined(__PLATFORM_NT9856X__)
            if (stDataInfo.kframe[0].frameType == 'H' && stDataInfo.kframe_count >= 2 &&
                CompareIFrameDate(stDataInfo.kframe[0].time, stDataInfo.kframe[1].time))
            {
                stDataInfo.kframe[0].time = stDataInfo.kframe[1].time;
            }
#endif

            const char *pUid = NULL;
            const IpcSysJsonPara::ConsumerInfoParam_t* pstConsumerInfo = NULL;
            GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);
            std::string uid(pstConsumerInfo->user_uid);
            if (uid.size() > 0)
            {
                if (uid.size() > 55)
                    uid.resize(55);

                pUid = uid.c_str();
                CDEBUG(DBG_COLOR_GREEN, "***pUid =%s", pUid);
            }

#ifdef _SUPPORT_STREAM_THUMBNAIL_
            retval = rfs_write_start(m_RecordChnFd[chn], (unsigned char *)dataInfo.Data.constData() + dataOffset, ReadBlockSize,
                                     &stDataInfo, &m_RecAttr[chn], (unsigned char *)vThumbnailData.data(), vThumbnailData.size(), &stThumbnailInfo, pUid);
#else
            retval = rfs_write_start(m_RecordChnFd[chn], (unsigned char *)dataInfo.Data.constData() + dataOffset, ReadBlockSize,
                                     &stDataInfo, &m_RecAttr[chn], NULL, 0, NULL, pUid);
#endif
        }

        if ((RS_S32)ReadBlockSize == retval)
        {
            m_RecordControl[chn] = RCT_STARTSUCC;  

            struct timeval tv;
            gettimeofday(&tv, NULL);
            m_RecStartTime[chn] = tv.tv_sec;
        }
        else
        {
            DEBUG("chn%d rfs_write_start failed retval=%d\n", chn, retval);
        }
    }
    else
    {
#ifdef _SUPPORT_STREAM_THUMBNAIL_
        retval = rfs_write(m_RecordChnFd[chn], (unsigned char *)dataInfo.Data.constData() + dataOffset, ReadBlockSize,
                           &stDataInfo, (unsigned char *)vThumbnailData.data(), vThumbnailData.size(), &stThumbnailInfo);
#else
        retval = rfs_write(m_RecordChnFd[chn], (unsigned char *)dataInfo.Data.constData() + dataOffset, ReadBlockSize,
                           &stDataInfo);
#endif
    }

    if ((RS_S32)ReadBlockSize == retval)
    {
         
        if (bChangeEvent)
        {
            if (bChangeEvent == 1)
            {
                DEBUG("chn%d rfs_write_stop for day-stride!\n", chn);
            }
            else if (bChangeEvent == 2)
            {
                DEBUG("chn%d rfs_write_stop for time abnormal!\n", chn);
            }
            else
            {
                DEBUG("chn%d rfs_write_stop for nothing!\n", chn);
            }

            if (rfs_write_stop(m_RecordChnFd[chn], &m_KeyFrameTime[chn], 0) != 0)
            {
                DEBUG("chn%d rfs_write_stop for event change failed!\n", chn);
            }
            else
            {
                DEBUG("chn%d rfs_write_stop for event change sucessful !\n", chn);
            }

            u64ToRecTime(((RSFrameHead *)dataInfo.IVFrames[IFramePos].pPos)->Time, time);

            rs_memset_s(&m_KeyFrameTime[chn], sizeof(record_time_t), 0, sizeof(record_time_t));
            m_KeyFrameType[chn] = 0;
            m_RecordControl[chn] = RCT_WRITE_STARTING;
            iframeNr = IFramePos;
        }

        iframeNr = dataInfo.IVFrames.size();
        if (IFramePos >= 0 && IFramePos < dataInfo.IVFrames.size())
        {
            if (bChangeEvent)
            {
                RecordReader::StopRecord(chn);
                RecordReader::StartRecord(chn, mRecMode[chn], dataInfo.IVFrames[IFramePos].IndexTime);
            }
        }
    }
    else if (EFS_PARTITION_FULL == retval)
    {
        DEBUG("chn%d rfs current disk full!\n", chn);
    }
    else
    {
        DEBUG("chn%d write err!\n", chn);
    }

    if (stDataInfo.kframe)
    {
        delete[] stDataInfo.kframe;
        stDataInfo.kframe = NULL;
    }

#ifdef _SUPPORT_STREAM_THUMBNAIL_
    if (stThumbnailInfo.kframe)
    {
        delete[] stThumbnailInfo.kframe;
        stThumbnailInfo.kframe = NULL;
    }
#endif

    return (retval == (RS_S32)ReadBlockSize) ? 0 : retval;
}

RS_VOID CRecordThread::ManualCapture(RS_S32 chn)
{
#ifdef _SUPPORT_SDCAPTURE_
	if(pIpcJParmManage().getFuncSwitch()->SupportImageSearch)
	{
		SdCapturer::Instance()->ManualCapture(chn);
	}
#endif	
}

RS_S32 CRecordThread::StartCaptureThread()
{
#ifdef _SUPPORT_SDCAPTURE_
	if(pIpcJParmManage().getFuncSwitch()->SupportImageSearch)
	{
		SdCapturer::Instance()->EnableAutoCapture();
	}
#endif	
	return 0;
}

RS_S32 CRecordThread::StopCaptureThread()
{
#ifdef _SUPPORT_SDCAPTURE_
	if(pIpcJParmManage().getFuncSwitch()->SupportImageSearch)
	{
		SdCapturer::Instance()->DisableAutoCaptureSync();
	}	
#endif	
	return 0;
}


RS_S32 CRecordThread::WriteStreamToFile()
{
	modCommon::AutoLock talock(CRecordManage::Instance()->GetrfsWrtMutex());
    RS_S32 retval = 0, chn, Fcount = 0, Dcount = 0, fsleep = 0;
	
    for (chn = 0; chn < MAX_CHN_NUM; chn++)
	{
        RsMuteLock::RsObjLock lock(m_RecordChnLock[chn]);

		 
		if (m_RecordControl[chn] == RCT_IDLE)
			continue;

        retval = 0;
        while (1)
        {
			RecordReader::RecDataInfo dataInfo = RecordReader::TakeData(chn);
			if (dataInfo.Data.isEmpty())
			{
				if (m_RecordControl[chn] == RCT_WRITE_STARTING)
				{
					mSleep(100);
					if(++Dcount >= 20)
					{
						fsleep = 1;
						break;
					}
					
					continue;
				}
				else
				{
                	break;
				}
			}

            Fcount++;

            RS_U32 iframeNr = 0;
			do {
                 
				if ((retval = DoWriteStream(chn, dataInfo, iframeNr)))
                {
                    break;
                }
			}while (iframeNr < (RS_U32)dataInfo.IVFrames.size());

			if (retval || Fcount >= 10) 
			{
                break;
            }
        }

		if (retval > 0) {
           DEBUG("chn%d DoWriteStream error. retval=%d\n", chn, retval);
        }
		else if (retval < 0) {
            break;
        }
	}

    if (retval < 0) 
    {
         
        DEBUG("chn%d hdd exception. retval=%d\n", chn, retval);
        DiskExceptionHandler(retval);
#if 1//defined(SUPPORT_VE_VIRTUAL_I)
	  return 0;
#endif
	}

	if(fsleep)
		mSleep(100);

	return retval;
}

RS_S32 CRecordThread::DiskExceptionHandler(RS_S32 exp)
{
	RS_S32 ret;

	switch(exp)
	{
		case EFS_WRITE_ABNORMAL:
		case EFS_PARTITION_FULL:  
			StopAllRecord();
			ret = rfs_change_working_partition(DISK_GROUP_TYPE_RW, 0);
			if (ret == EFS_NO_WORK_DISK)
			{
				m_HddStatus = HDD_REC_STATUS_NOSPACE;
			}
			else if (ret)
			{
				m_HddStatus = HDD_REC_STATUS_WRITE_ERROR;
			}
			if(ret == EFS_SUCESS && m_HddStatus == HDD_REC_STATUS_WRITE_ERROR)
			{
				m_HddStatus = HDD_REC_STATUS_VALID;
				DEBUG("Change work partition success,but hdd status is wrong,fix it! \n");
			}
			DEBUG("Change work partition ret=%d, hddstatus=%d\n", ret, m_HddStatus);
			break;
			
		case EFS_STOP_OVERWRITE:
			StopAllRecord();
			m_HddStatus = HDD_REC_STATUS_NOSPACE;
			break;
			
		case EFS_WRITE_ERROR:
			StopAllRecord();
			break;
		case EFS_NAS_OFFLINE:
			StopAllRecord();
			ret = rfs_change_working_partition(DISK_GROUP_TYPE_RW, 0);
			if (ret == EFS_NO_WORK_DISK)
			{
				m_HddStatus = HDD_REC_STATUS_NOSPACE;
				#ifdef _SUPPORT_NETHDD_
				NasManage::Instance()->setNasWritableState(RS_FALSE);
				#endif
			}
			else if (ret)
			{
				m_HddStatus = HDD_REC_STATUS_WRITE_ERROR;
				#ifdef _SUPPORT_NETHDD_
				NasManage::Instance()->setNasWritableState(RS_FALSE);
				#endif
			}
			break;
		case EFS_WRITE_MULTIPLE_FAILURES:
		{
		    mSleep(100);
			if(CHddManage::Instance()->CheckSdCard())
			{
				
				DEBUG("write multiple failures,reboot now...\n");
				Cmder::system("reboot");
			}
			else
			{
				DEBUG("no sd card\n");
				StopAllRecord();
				CloseAllRecord();
				m_HddStatus = HDD_REC_STATUS_WRITE_ERROR;
			}
		}
		break;
		default:
			StopAllRecord();
			CloseAllRecord();
			m_HddStatus = HDD_REC_STATUS_WRITE_ERROR;
			break; 
	}

	return 0;
}

RS_S32 CRecordThread::StopAllRecord()
{
	for (RS_S32 chn = 0; chn < MAX_CHN_NUM; chn++)
	{
        RsMuteLock::RsObjLock lock(m_RecordChnLock[chn]);
		if(m_RecordControl[chn] == RCT_STARTSUCC)
		{
			record_time_t end = m_KeyFrameTime[chn];
			DEBUG("chn%d rfs_write_stop for HddException(time:20%02d-%02d-%02d %02d:%02d:%02d)\n",chn,
						end.year,end.month,end.day,end.hour,end.minute,end.second);

			if (rfs_write_stop(m_RecordChnFd[chn], &m_KeyFrameTime[chn], 0) != 0)
			{
				DEBUG("chn%d rfs_write_stop for HddException failed!\n", chn);
			}

			m_RecordControl[chn] = RCT_WRITE_STARTING;

			RecordReader::StopRecord(chn);
			RecordReader::StartRecord(chn, mRecMode[chn], PreRecordSecs(chn));
		}
	}

	return 0;
}

RS_S32 CRecordThread::CloseAllRecord()
{
	RS_S32 chn;

	for (chn = 0; chn < MAX_CHN_NUM; chn++)
	{
        RsMuteLock::RsObjLock lock(m_RecordChnLock[chn]);

		if(m_RecordChnFd[chn] >= 0)
		{
			if (rfs_channel_close(m_RecordChnFd[chn], RFS_NORMAL) != 0)
			{
				DEBUG("chn%d rfs_channel_close failed!\n", chn);
			}
			else
			{
				DEBUG("chn%d rfs_channel_close ok!\n", chn);
			}
			m_RecordChnFd[chn] = -1;
		}

	}
	return 0;
}

RS_S32 CRecordThread::StopRecordThread()
{
	RsCondLock::RsObjLock lock(m_ThreadControlLock);
	if(m_RecordThreadRun)
	{
		m_RecordThreadRun = RS_FALSE;
	}

	return 0;
}

RS_S32 CRecordThread::StartRecordThread()
{
	RsCondLock::RsObjLock lock(m_ThreadControlLock);
	m_RecordThreadRun = RS_TRUE; 
	m_ThreadControlLock.sendsignal();
	return 0;
}

RS_VOID CRecordThread::RecordThreadBody()
{
	DEBUG("pid=%d\n", getpid());

#if 0
	struct sched_param param;
	RS_S32 policy = SCHED_RR;
	pthread_t thread_id = pthread_self();
	param.sched_priority = 1;
	if(0 != pthread_setschedparam(thread_id, policy, &param))
	{
		perror("pthread_setschedparam");
	}
#endif
	
    DEBUG("RecordThreadEntry pid=%d\n", getpid());
	RS_S8 str[24];
    rs_sprintf_s(str, sizeof(str), "rec tid");
	prctl(PR_SET_NAME, (unsigned long)str, 0,0,0);
    RS_U64 startSecs = 0;
    struct timespec tv;
    RS_S32 ret;
    uint writeFrequency = 1000000000;
	
    while (1)
    {
        RsCondLock::RsObjLock lock(m_ThreadControlLock);
        if (HDD_REC_STATUS_VALID != m_HddStatus ||
                !m_RecordThreadRun) {
            m_ThreadControlLock.wait();
            continue;
        }

		if(MainThread::Instance()->RecordGetRecStop())
		{
			CDEBUG(DBG_COLOR_RED, "Record is stopping(need mSleep)!!!");
			mSleep(10);
		}

        ret = WriteStreamToFile();

        clock_gettime(CLOCK_MONOTONIC, &tv);
        RS_U64 curSecs = (unsigned long long)tv.tv_sec * 1000000000 + tv.tv_nsec;
        if (ret == 0 && startSecs < curSecs && curSecs - startSecs < writeFrequency - 10000000)
        {
            m_ThreadControlLock.timeWait(writeFrequency - 10000000 - (curSecs - startSecs));
            clock_gettime(CLOCK_MONOTONIC, &tv);
            curSecs = (unsigned long long)tv.tv_sec * 1000000000 + tv.tv_nsec;
        }
        startSecs = curSecs;
	}

	
}

RS_S32 CRecordThread::UpdateCurrentHddId()
{
	RS_S32 s32HddId = -1;
	RS_S32 s32Rtn = -1;

	s32Rtn = rfs_get_curworking_diskid(&s32HddId, DISK_GROUP_TYPE_RW, 0);
	if(0 == s32Rtn)
	{
		if(s32HddId < CHddManage::Instance()->GetMaxHddNum())
		{
			m_s32LastWriteHddId = s32HddId;
		}
	}
	else
	{
		if(m_s32LastWriteHddId < 0)
		{
			return -1;
		}
		else
		{
			return 0;
		}
	}
	
	return 0;
}

RS_S32 CRecordThread::GetCurrentHddId()
{
	return m_s32LastWriteHddId;
}

HddRecStatus_e CRecordThread::GetHddRecStatus()
{
	return m_HddStatus;
}

RS_S32 CRecordThread::GetCurChRecordStatus(RS_S32 Chn)
{
	return m_RecordControl[Chn];
}

RS_S32 CRecordThread::WriteMoBit(RS_S32 chn, record_time_t *time, RS_U32 *pStateBuf)
{
	RS_S32 ret = 0;
    RsMuteLock::RsObjLock lock(m_RecordChnLock[chn]);
	if (RCT_STARTSUCC != m_RecordControl[chn] || m_RecordChnFd[chn] < 0)
	{
		return 0;
	}
#if 0
    DEBUG("\033[0;34;47m<%s>(%d) chn:%d, time:%d-%d-%d %d:%d:%d, pStateBuf:%p \033[0m\n", __func__, __LINE__, chn, time->year, time->month, time->day, time->hour, time->minute, time->second, pStateBuf);
#endif
	ret = rfs_write_moarea(m_RecordChnFd[chn], time, pStateBuf);
	return ret;

}


