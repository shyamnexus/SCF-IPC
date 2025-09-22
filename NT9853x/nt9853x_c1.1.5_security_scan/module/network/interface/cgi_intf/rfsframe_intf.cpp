
#include "rfsframe_intf.h"
#ifdef _SUPPORT_RS_CLOUD_
#include "service.h"
#endif
#ifdef SECURE_RSBUFFER
#include "streamcipher.h"
#endif
#include "upgrade.h"
#include "json_param_manage.h"

std::vector<RfsFrameInterfaceSub*> RfsFrameInterfaceSub::g_tmpRfshandleSubptr;
modCommon::Mutex RfsFrameInterfaceSub::_vecLock;

#ifdef _SUPPORT_NOPLUGIN_
bool RfsFrameInterfaceSub::get_timeline_info(timeline_info& timeline)
{
	rec_output_event_t output;
	
	if (rfs_get_event(mHandle, mChn, &output) < 0)
	{
	    DEBUG("rfs get event failed\n");
	    return false;
	}

	if (!output.event_nums)
	{
	    DEBUG("get no event\n");
	    return false;
	}

	timeline.total_time = 0;
	
	for (int i = 0; i < output.event_nums; i++)
	{
	    event_info event_info;
	    event_info.start_time = ((recTimeToU64(output.buf[i].start_time) > recTimeToU64(mReqStartDt)) ? recTimeToU64(output.buf[i].start_time) : recTimeToU64(mReqStartDt));
	    event_info.end_time = ((recTimeToU64(output.buf[i].end_time) < recTimeToU64(mReqEndDt)) ? recTimeToU64(output.buf[i].end_time) : recTimeToU64(mReqEndDt));
	    timeline.total_time += event_info.end_time - event_info.start_time;
       
	    timeline.events.emplace_back(event_info);
	}

	if (!timeline.events.size())
	{
	    return false;
	}
	
	return true;
}

void RfsFrameInterfaceSub::seek(unsigned long long time)
{
    record_time_t rtime;
    u64ToRecTime(time, rtime);
    seek(rtime);
}
#endif


void RfsFrameInterface::printFrame(FrameS &frame)
{
    if (!frame.pFrameHead) {
        DEBUG("have no data\n");
        return;
    }

    RSFrameHead &rsHead = *(RSFrameHead *)frame.pFrameHead;
    RfsFrameInterfaceSub::printFrame(rsHead);
}

RfsFrameInterface* RfsFrameInterface::create()
{
    return new RfsFrameInterfaceSub;
}

void RfsFrameInterfaceSub::getFrameprocessStop()
{
    modCommon::AutoLock talock(_vecLock);
    int vectSize = g_tmpRfshandleSubptr.size();
    if(vectSize != 0)
    {
        for(int i = 0; i < vectSize; i++) 
        {
            g_tmpRfshandleSubptr.at(i)->setStopframeFlag(1);
        } 
    }
}

RfsFrameInterfaceSub::RfsFrameInterfaceSub():
    mHandle(-1), mFd(-1), mChn(-1), mRunProc(FrameProc_none),m_bEncryptFrame(false),
    mpDataBuf(NULL), mDataBufLen(0), mDataStart(0), mDataEnd(0), mseekPoint(true),
    mPicFlag(false), mReSearch(-1), mReadPicID(-1), mpPicBuf(NULL),mframeNO(0),
    mRecordType(0), mStreamType(0), mFileType(-1), mFirstReadData(true), mbFirstIframe(false)
{
    mSearchChn = -1;
	mFrameInterval = 0;
    mOldPicTime = 0;
	mCurFmTime = 0;
	mCurFrameNo = 0;
	mNextEventIPFrame = false;
    mIsANRDownload = false;
	mchangeEvent = false;
    m_stopgetframe = 0;

    rs_memset_s(&mPicOutputEvent, sizeof(pic_output_info_t), 0, sizeof(pic_output_info_t));
	rs_memset_s(&mSearchInfo, sizeof(SearchInfo), 0, sizeof(SearchInfo));
	rs_memset_s(&mCurEvent, sizeof(output_event_t), 0, sizeof(output_event_t));
	rs_memset_s(&mLastEvent, sizeof(output_event_t), 0, sizeof(output_event_t));
    modCommon::AutoLock talock(_vecLock);
    g_tmpRfshandleSubptr.emplace_back(this);
    DEBUG("----->creating g_tmpRfshandleSubptr.size:%d, this:%p", g_tmpRfshandleSubptr.size(), this);

}

RfsFrameInterfaceSub::~RfsFrameInterfaceSub()
{
    _vecLock.lock();
    for(int i = 0; i < g_tmpRfshandleSubptr.size(); i++)
    {
        if(this == g_tmpRfshandleSubptr[i])
        {
            g_tmpRfshandleSubptr.erase(g_tmpRfshandleSubptr.begin()+i);
        }
    }
    _vecLock.unlock();
	stop();
}

void RfsFrameInterfaceSub::enableEncryption(bool yes)
{
    m_bEncryptFrame = yes;
}

inline void RfsFrameInterfaceSub::setBit(void *addr, int nr) const
{
    char &data = *((char *)addr + (nr >> 3));
    data |= (1 << (nr & 0x7));
}

int RfsFrameInterfaceSub::start(RfsEvent event, RecordTimeS &startTime, RecordTimeS &endTime)
{
	DEBUG("\033[1;33;40m<%s>=(%d) OK \033[0m\n", __func__, __LINE__);
    if (!event)
        return -1;

    stop();
    mCurEvent = *(output_event_t *)event;
	DEBUG("===sss==mCurEvent====seekTime<%d>: %d/%d/%d_%d:%d:%d\n", __LINE__, 
			   mCurEvent.start_time.year, mCurEvent.start_time.month, mCurEvent.start_time.day,
			   mCurEvent.start_time.hour, mCurEvent.start_time.minute, mCurEvent.start_time.second);
    mFileType = 1;
    mRunProc = FrameProc_search;
    mChn = mCurEvent.chn;
#if defined(__PLATFORM_NT9852X__)
	vodTimeToRecTime(startTime, mStartTime);
	vodTimeToRecTime(endTime, mEndTime);
#else
#if 0
    if (&startTime)
    {
        vodTimeToRecTime(startTime, mStartTime);
    }
    else
	{
        mStartTime = mCurEvent.start_time;
	}
    if (&endTime)
    {
        vodTimeToRecTime(endTime, mEndTime);
    }
    else
	{
        mEndTime = mCurEvent.end_time;
	}
#else
	vodTimeToRecTime(startTime, mStartTime);
	vodTimeToRecTime(endTime, mEndTime);
#endif
#endif
    return 0;
}

int RfsFrameInterfaceSub::start(RfsEventIndexS &event, RecordTimeS &startTime, RecordTimeS &endTime)
{
	DEBUG("\033[1;33;40m<%s>=(%d) OK \033[0m\n", __func__, __LINE__);
	
    stop();
    rs_memset_s(&mFrameHead, sizeof(mFrameHead), 0, sizeof(mFrameHead));
    mChn = event.chn;
    mFileType = 3;
    mRunProc = FrameProc_search;
    mbFirstIframe = true;

#define SETCurEventIdx(CEventIdx, RfsEvent) \
	do{ \
		CEventIdx.chn = RfsEvent.chn; \
		CEventIdx.disk_event_id = RfsEvent.disk_event_id; \
		CEventIdx.record_id = RfsEvent.record_id; \
		vodTimeToRecTime(RfsEvent.start_time, CEventIdx.start_time); \
		vodTimeToRecTime(RfsEvent.end_time, CEventIdx.end_time); \
		CEventIdx.start_time.year -= 2000; \
		CEventIdx.end_time.year -= 2000; \
	}while(0);

#if defined(__PLATFORM_NT9852X__)
	vodTimeToRecTime(startTime, mStartTime);
	vodTimeToRecTime(endTime, mEndTime);

	SETCurEventIdx(mCurEventIndex, event);
#else
#if 0
	if (&startTime)
	{
		vodTimeToRecTime(startTime, mStartTime);
	}
	else
	{
		mStartTime = mCurEvent.start_time;
	}
	
	if (&endTime)
	{
		vodTimeToRecTime(endTime, mEndTime);
	}
	else
	{
		mEndTime = mCurEvent.end_time;
	}
#else
	vodTimeToRecTime(startTime, mStartTime);
	vodTimeToRecTime(endTime, mEndTime);

#endif
	SETCurEventIdx(mCurEventIndex, event);		
#endif

    mStartTime.year -= 2000;
   	mEndTime.year -= 2000;
	mCurEvent.disk_event_id = event.disk_event_id;
	mCurEvent.record_id     = event.record_id;
    return 0;
}

int RfsFrameInterfaceSub::start(const SearchInfo &info)
{
	DEBUG("\033[1;33;40m<%s>=(%d) OK \033[0m\n", __func__, __LINE__);
    mFileType = 0;

    if (info.chn < 0 || info.chn > (unsigned int)MAX_CHN_NUM)
        return -1;

    stop();

    vodTimeToRecTime(info.startTime, mStartTime);
    vodTimeToRecTime(info.endTime, mEndTime);
    mStartTime.year -= 2000;
    mEndTime.year -= 2000;
#ifdef _SUPPORT_NOPLUGIN_
    mReqStartDt = mStartTime;
    mReqEndDt = mEndTime;
#endif
    mPicFlag = info.picflag;
    RecInputS input;
    unsigned int u32Type = info.recordType;
    unsigned int u32newType[4] = {0};

    
    RS_U64 u64newType = 0x0;
    u64newType = ((((RS_U64)info.newRecordType[0] & 0xffffffff) << 16 )<< 16)  | ((RS_U64)info.recordType & 0xffffffff);

    if(info.record_type_arry.size() != 0)
    {
        input.input.record_type = 0x0;
        for (int i = 0; i < (int)info.record_type_arry.size(); i++)
        {
            if (info.record_type_arry[i] == "all")
            {
                input.input.record_type = REC_ALL;
                DEBUG("\033[1;31;40m<%s>(%d) REC_ALL \033[0m\n", __func__, __LINE__);
            }
			else if(info.record_type_arry[i] == "others")
			{
				input.input.record_type = REC_OTHERS;
                DEBUG("\033[1;31;40m<%s>(%d) REC_OTHERS \033[0m\n", __func__, __LINE__);
			}
            else
            { 
				if(info.record_type_arry[i] == "nor" || info.record_type_arry[i] == "Normal")    //NormalRec
					input.input.record_type |= REC_NORMAL;
				if(info.record_type_arry[i] == "md" || info.record_type_arry[i] == "Motion")        //MotionRec
					input.input.record_type |= REC_MDALARM;
				if(info.record_type_arry[i] == "io" || info.record_type_arry[i] == "I/O")        //IORec
					input.input.record_type |= REC_IOALARM;
				if(info.record_type_arry[i] == "lcd" || info.record_type_arry[i] == "LineCrossing")       //LCD
					input.input.record_type |= REC_SMART_PEALINE;
				if(info.record_type_arry[i] == "sod" || info.record_type_arry[i] == "ObjectDetection")       //SOD
					input.input.record_type |= REC_SMART_OSC;
				if(info.record_type_arry[i] == "pid")       //PID
					input.input.record_type |= REC_SMART_PEAAREA;
				if(info.record_type_arry[i] == "pdvd" || info.record_type_arry[i] == "PedestrianVehicle")      //PD&VD
					input.input.record_type |= REC_SMART_HD;
                if(info.record_type_arry[i] == "multitype")  //MULTITYPE
					input.input.record_type |= REC_SMART_MULTITYPE;
				if(info.record_type_arry[i] == "fd" || info.record_type_arry[i] == "FaceDetection")        //FD
					input.input.record_type |= REC_SMART_FD;
				if(info.record_type_arry[i] == "cc" || info.record_type_arry[i] == "CrossCounting")        //CC
					input.input.record_type |= REC_SMART_CC;
				if(info.record_type_arry[i] == "netbreak")  //NetbreakRec
					input.input.record_type |= REC_OFFLINEALARM;
				if(info.record_type_arry[i] == "sd")        //SoundAlarmRecord
					input.input.record_type |= REC_SOUND_ALARM;
				if(info.record_type_arry[i] == "attr")      //FDAttributeAlarmRecord
					input.input.record_type |= REC_FD_ATTRIBUTE;
				if(info.record_type_arry[i] == "cd" || info.record_type_arry[i] == "CrowdDensity")        //CD
					input.input.record_type |= REC_SMART_CD;
				if(info.record_type_arry[i] == "qd" || info.record_type_arry[i] == "QueueLength")        //QD
					input.input.record_type |= REC_SMART_QD;
				if(info.record_type_arry[i] == "lpd" || info.record_type_arry[i] == "LicensePlate")       //LPD
					input.input.record_type |= REC_SMART_LPD;
				if(info.record_type_arry[i] == "rsd" || info.record_type_arry[i] == "RareSound")       //RSD
					input.input.record_type |= REC_SMART_RSD;
				if(info.record_type_arry[i] == "fire" || info.record_type_arry[i] == "FireDetection")      //Fire Detection
					input.input.record_type |= REC_THERMAL_FIREDET;
				if(info.record_type_arry[i] == "temp_measure" || info.record_type_arry[i] == "TempMeas")//Measurement
					input.input.record_type |= REC_THERMAL_MEASURE;
				if(info.record_type_arry[i] == "intrusion" || info.record_type_arry[i] == "Intrusion")  //Intrusion
					input.input.record_type |= REC_INTRUSION;
				if(info.record_type_arry[i] == "enter" || info.record_type_arry[i] == "RegionEntrance")      //RegionEntrance
					input.input.record_type |= REC_REGION_ENTRANCE;
				if(info.record_type_arry[i] == "exit" || info.record_type_arry[i] == "RegionExiting")       //RegionExiting
					input.input.record_type |= REC_REGION_EXITING;
				
				if(info.record_type_arry[i] == "person") //PersonRec
					input.input.record_type |= REC_PERSON_SUB_ALARM;
				if(info.record_type_arry[i] == "vehicle")    //VehicleRec
					input.input.record_type |= REC_VEHICLE_SUB_ALARM;
				if(info.record_type_arry[i] == "nonvehicle") //NonmotorRec
					input.input.record_type |= REC_NONMOTOR_SUB_ALARM;
				if(info.record_type_arry[i] == "od" || info.record_type_arry[i] == "Video Tampering")       //Video Tampering
					input.input.record_type |= REC_VTALARM;
            }
        }
    }
    else
    {       
        #if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_AX620__) || defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_MTK_SSC379G__)
            if(u64newType == REC_ALL_NEW)
        #else
            if(u32Type == REC_ALL)
        #endif
            {
                input.input.record_type = REC_ALL;
                DEBUG("\033[1;31;40m<%s>(%d) REC_ALL \033[0m\n", __func__, __LINE__);
            }
			else if((u64newType == REC_OTHERS) || (u32Type == REC_OTHERS))
			{
                input.input.record_type = REC_OTHERS;
                DEBUG("\033[1;31;40m<%s>(%d) REC_OTHERS \033[0m\n", __func__, __LINE__);
			}
            else
            {
                input.input.record_type = 0x0;
                for (unsigned char i = 0; i < sizeof(RS_U64)*8; i++)
                {
                    if (!(u64newType & (static_cast<RS_U64>(0x1) << i)))
                    {
                        continue;
                    }
                    if(info.recordId >= 0 && info.diskEventId >= 0)
                    {
                        switch(i)
                        {
                            case 0://NormalRec
                                input.input.record_type |= REC_NORMAL;
                                break;
                            case 2://MotionRec
                                input.input.record_type |= REC_MDALARM;
                                break;
                            case 3://IORec
                                input.input.record_type |= REC_IOALARM;
                                break;
                            case 7://AllIntelliRec
                                input.input.record_type |= REC_SMART;
                                break;
                            case 16://PIRRec
                                input.input.record_type |= REC_PIRALARM;
                                break;	
                            case 11://NetbreakRec
                                input.input.record_type |= REC_OFFLINEALARM;
                                break;
                            case 17://SoundAlarmRecord
                                input.input.record_type |= REC_SOUND_ALARM;
                                break;
                            case 22://FDAttributeAlarmRecord
                                input.input.record_type |= REC_FD_ATTRIBUTE;
                                break;
                            case 32://Fire Detection
                                input.input.record_type |= REC_THERMAL_FIREDET;
                                break;
                            case 33://Measurement
                                input.input.record_type |= REC_THERMAL_MEASURE;
                                break;
                            case 34://Intrusion
                                input.input.record_type |= REC_INTRUSION;
                                break;
                            case 35://RegionEntrance
                                input.input.record_type |= REC_REGION_ENTRANCE;
                                break;
                            case 36://RegionExiting
                                input.input.record_type |= REC_REGION_EXITING;
                                break;
                            default:
                                break;
                        }
                    }
                    else
                    {
                        switch(i)
                        {
                            case 0://NormalRec
                                input.input.record_type |= REC_NORMAL;
                                break;
                            case 1://MotionRec
                                input.input.record_type |= REC_MDALARM;
                                break;
                            case 2://IORec
                                input.input.record_type |= REC_IOALARM;
                                break;
                            case 3://PEALineRec
                                input.input.record_type |= REC_SMART_PEALINE;
                                break;
                            case 5://OSCRec
                                input.input.record_type |= REC_SMART_OSC;
                                break;
                            case 6://PEAAreaRec
                                input.input.record_type |= REC_SMART_PEAAREA;
                                break;
                            case 7://HDRec
                                input.input.record_type |= REC_SMART_HD;
                                break;
                            case 8://FDRec
                                input.input.record_type |= REC_SMART_FD;
                                break;
                            case 9://PCCRec
                                input.input.record_type |= REC_SMART_CC;
                                break;
                            case 10://PIRRec
                                input.input.record_type |= REC_PIRALARM;
                                break;	
                            case 11://NetbreakRec
                                input.input.record_type |= REC_OFFLINEALARM;
                                break;		
                            case 12://SoundAlarmRecord
                                input.input.record_type |= REC_SOUND_ALARM;
                                break;
                            case 14://FDAttributeAlarmRecord
                                input.input.record_type |= REC_FD_ATTRIBUTE;
                                break;
                            case 15://CDRec
                                input.input.record_type |= REC_SMART_CD;
                                break;
                            case 16://QDRec
                                input.input.record_type |= REC_SMART_QD;
                                break;
                            case 17://LPDRec
                                input.input.record_type |= REC_SMART_LPD;
                                break;
                            case 18://LPDRec
                                input.input.record_type |= REC_SMART_RSD;
                                break;
                            case 32://Fire Detection
                                input.input.record_type |= REC_THERMAL_FIREDET;
                                break;
                            case 33://Measurement
                                input.input.record_type |= REC_THERMAL_MEASURE;
                                break;
							case 23://VTRec
                                input.input.record_type |= REC_VTALARM;
                                break;
                            case 34://Intrusion
                                input.input.record_type |= REC_INTRUSION;
                                break;
                            case 35://RegionEntrance
                                input.input.record_type |= REC_REGION_ENTRANCE;
                                break;
                            case 36://RegionExiting
                                input.input.record_type |= REC_REGION_EXITING;
                                break;
                            case 41://PersonRec
                                input.input.record_type |= REC_PERSON_SUB_ALARM;
                                break;
                            case 42://VehicleRec
                                input.input.record_type |= REC_VEHICLE_SUB_ALARM;
                                break;
                            case 43://NonmotorRec
                                input.input.record_type |= REC_NONMOTOR_SUB_ALARM;
                                break;
                            default:
                                break;
                        }
                    }
                }
            }
    }

    input.input.data_type = mPicFlag ? 1 : 0;
    input.input.search_type = RFS_FIND_BY_TIMEPOINT;
    input.input.start_time = mStartTime;
    input.input.end_time = mEndTime;
	setBit(input.input.chnbitaddr, info.chn );
    mChn = info.chn;
    mRecordType = input.input.record_type;
    mStreamType = info.streamType;
    mSearchChn = info.chn;
    mOldPicTime = 0;
    if(mPicFlag && mpPicBuf == NULL){
        mpPicBuf = (char *)memalign(512, PICTURE_WRITE_BUFFER);
        if (!mpPicBuf)
        {
            return -1;
        }
        mReSearch = -1;
    }
    #ifndef __PLATFORM_NT9856X__ 
    char uid[56]{};
	if (m_bEncryptFrame)
	{
	    const IpcSysJsonPara::ConsumerInfoParam_t* pstConsumerInfo = NULL;
	    GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);
	    rs_strncpy_s(uid, sizeof(uid), pstConsumerInfo->user_uid, sizeof(uid) - 1);
	    input.input.device = uid;
	}
	#endif
	
    int handle = rfs_find_start(&(input.input), NULL);
    if (handle < 0) {
        DEBUG("search event err\n");
        return -1;
    }
#ifdef RFS_FRAME_DEBUG
    if (!mPicFlag){
    rec_output_event_t output;
    if (!rfs_get_event(handle, mChn, &output)) {
        DEBUG("=========chn:%d, eventNr:%d\n", mChn, output.event_nums);
        for (int i = 0; i < 20 && i < output.event_nums; i++) {
            DEBUG("event[%d]time:%d/%d/%d_%d:%d:%d-%d/%d/%d_%d:%d:%d\n", i,
                   output.buf[i].start_time.year, output.buf[i].start_time.month,output.buf[i].start_time.day,
                   output.buf[i].start_time.hour, output.buf[i].start_time.minute, output.buf[i].start_time.second,
                   output.buf[i].end_time.year, output.buf[i].end_time.month, output.buf[i].end_time.day,
                   output.buf[i].end_time.hour, output.buf[i].end_time.minute, output.buf[i].end_time.second);
        }
    }
    }
#endif
    mHandle = handle;
    mRunProc = FrameProc_search;
    mFrameHead.Time = recTimeToU64(mStartTime);
    if (info.recordId > 0 && info.diskEventId >0){
        if (!mPicFlag){
            rec_output_event_t Output;
            if(rfs_get_event(handle, info.chn, &Output) < 0){
                DEBUG("rfs get event failed\n");
                return -1;
            }
            for (int i = 0; i < Output.event_nums; i++)
            {
                if ((unsigned int)info.recordId == Output.buf[i].record_id
                        && info.diskEventId == Output.buf[i].disk_event_id){
                    mFileType = 1;
                    mCurEvent = Output.buf[i];
                    mChn = Output.buf[i].chn;
                    mStartTime = mCurEvent.start_time;
                    mEndTime = mCurEvent.end_time;
                    break;
                }
            }
			DEBUG("===aaaaa==mCurEvent====seekTime<%d>: %d/%d/%d_%d:%d:%d\n", __LINE__, 
			   mCurEvent.start_time.year, mCurEvent.start_time.month, mCurEvent.start_time.day,
			   mCurEvent.start_time.hour, mCurEvent.start_time.minute, mCurEvent.start_time.second);
            if (mFileType != 1){
                DEBUG("line:%d find event err\n", __LINE__);
                return -1;
            }
        }
    }
    return 0;
}

int RfsFrameInterfaceSub::start(int handle, const SearchInfo &info)
{
	DEBUG("\033[1;33;40m<%s>=(%d) OK \033[0m\n", __func__, __LINE__);
	return -1;
}

int RfsFrameInterfaceSub::start(const SearchPeriodInfo &info)
{
	DEBUG("\033[1m\033[31;43m<%s>(%d)  start       SearchPeriodInfo ==========info.chn:%d    info.streamType:%d    \033[0m\n", __func__, __LINE__,info.chn,info.streamType);
    mFileType = 0;
    if (info.chn < 0 || info.chn > (unsigned int)MAX_CHN_NUM)
        return -1;
    stop();
    RecInputS input;
    vodTimeToRecTime(info.startTime, mStartTime);
    vodTimeToRecTime(info.endTime, mEndTime);
    mStartTime.year -= 2000;
    mEndTime.year -= 2000;
    unsigned int u32Type = info.recordType;
    input.input.record_type = REC_ALL;
    input.input.data_type =  0;
    input.input.search_type = RFS_FIND_BY_TIMEPOINT;
    input.input.start_time = mStartTime;
    input.input.end_time = mEndTime;
	setBit(input.input.chnbitaddr, info.chn );
    mChn = info.chn;
    mRecordType = info.recordType;
    mStreamType = info.streamType;
    mSearchChn = info.chn;
    mOldPicTime = 0;
    int handle = rfs_find_start(&(input.input), NULL);

    mHandle = handle;
    mRunProc = FrameProc_search;
    mFrameHead.Time = recTimeToU64(mStartTime);
    return 0;
}

void RfsFrameInterfaceSub::release()
{
    delete this;
}

int RfsFrameInterfaceSub::seek(record_time_t &time)
{
    if (mRunProc <= FrameProc_none)
        return -1;
    mRunProc = FrameProc_seek - 1;
    mDataStart = mDataEnd = 0;
    mFirstReadData = true;
    DEBUG("=========seekTime<%d>: %d/%d/%d_%d:%d:%d\n", __LINE__, 
           time.year, time.month, time.day,
           time.hour, time.minute, time.second);

	DEBUG("=====mCurEvent====seekTime<%d>: %d/%d/%d_%d:%d:%d\n", __LINE__, 
			   mCurEvent.start_time.year, mCurEvent.start_time.month, mCurEvent.start_time.day,
			   mCurEvent.start_time.hour, mCurEvent.start_time.minute, mCurEvent.start_time.second);

		DEBUG("=====mCurEvent=end_time===seekTime<%d>: %d/%d/%d_%d:%d:%d\n", __LINE__, 
			   mCurEvent.end_time.year, mCurEvent.end_time.month, mCurEvent.end_time.day,
			   mCurEvent.end_time.hour, mCurEvent.end_time.minute, mCurEvent.end_time.second);

    if (compareRecordTime(time, mEndTime) > 0)
    {
        DEBUG("\033[1;33m [%s]<%d>[-------]\033[0;39m\n",__func__,__LINE__);
        return -1;
    }

    if (mFd < 0) 
	{
      	mFd = rfs_read_start(mChn);
        if (mFd < 0) 
		{
			DEBUG("\033[1;33m [%s]<%d>[-------]\033[0;39m\n",__func__,__LINE__);
            return -1;
        }
    }

    s32_t ret = 0;
    do 
	{
        if (!mFileType) 
		{
            if ((ret = rfs_event_seek(mHandle, mChn, &time, &mEndTime, 0)) < 0)
            {DEBUG("\033[1;33m [%s]<%d>[-------]\033[0;39m\n",__func__,__LINE__);
                break;
            }
            if ((ret = rfs_get_current_event(mHandle, mChn, &mCurEvent)) < 0)
            {DEBUG("\033[1;33m [%s]<%d>[-------]\033[0;39m\n",__func__,__LINE__);
                break;
            }
        }

		record_time_t seekTime;
		int derection = mFrameInterval >= 0?0:1;
		if(3 == mFileType)
		{DEBUG("\033[1;33m [%s]<%d>[-------]\033[0;39m\n",__func__,__LINE__);
			seekTime = compareRecordTime(time, mCurEventIndex.start_time) > 0?time
						:mCurEventIndex.start_time;
            ret = rfs_tseek_for_index(mFd, &seekTime, derection, 5, mCurEventIndex);
		}
		else
		{DEBUG("\033[1;33m [%s]<%d>[-------]\033[0;39m\n",__func__,__LINE__);
        	seekTime = compareRecordTime(time, mCurEvent.start_time) > 0?time
						:mCurEvent.start_time;	
			DEBUG("=========trueseekTime<%d>: %d/%d/%d_%d:%d:%d\n", __LINE__, 
           seekTime.year, seekTime.month, seekTime.day,
           seekTime.hour, seekTime.minute, seekTime.second);

           if (mIsANRDownload)
               derection = 1;
#if defined(SUPPORT_VE_VIRTUAL_I)
	        ret = rfs_tseek(mFd, &seekTime, derection, 5, &mCurEvent, true);
#else
	        ret = rfs_tseek(mFd, &seekTime, derection, 5, &mCurEvent);
#endif
		}
		
        if(ret<0)
        {DEBUG("\033[1;33m [%s]<%d>[-rfs_tseek-fail-ret=%d----]\033[0;39m\n",__func__,__LINE__,ret);
			break;
        }
	} while (0);
		
#ifdef RFS_FRAME_DEBUG
    if (ret < 0) {
        DEBUG("funs:%s, line:%d, mChn:%d.rfs_tseek err\n", __func__, __LINE__, mChn);
    } else {
        record_time_t seekTime = compareRecordTime(time, mCurEvent.start_time) > 0?time:mCurEvent.start_time;
		DEBUG("[%s:%d]mFileType:%d, seekTime:%d/%d/%d_%d:%d:%d, event:%d/%d/%d_%d:%d:%d-%d/%d/%d_%d:%d:%d\n",
				   __func__, __LINE__, mFileType, seekTime.year, seekTime.month, seekTime.day,
				   seekTime.hour, seekTime.minute, seekTime.second,
				   mCurEvent.start_time.year, mCurEvent.start_time.month, mCurEvent.start_time.day,
				   mCurEvent.start_time.hour, mCurEvent.start_time.minute, mCurEvent.start_time.second,
				   mCurEvent.end_time.year, mCurEvent.end_time.month, mCurEvent.end_time.day,
				   mCurEvent.end_time.hour, mCurEvent.end_time.minute, mCurEvent.end_time.second);
    }
#endif

    if (EFS_TIME_NO_EVENT == ret || EFS_NO_EVENT == ret)
        mRunProc = FrameProc_end;
    else if (ret == 0)
        mRunProc = FrameProc_seek;	

	DEBUG("\033[1;33m [%s]<%d>[----mRunProc=%d---]\033[0;39m\n",__func__,__LINE__,mRunProc);

    return ret;
}

int RfsFrameInterfaceSub::seek(RecordTimeS &_time)
{
	DEBUG("\033[1;33;40m<%s>=(%d) OK \033[0m\n", __func__, __LINE__);

    if (mPicFlag)
        return 0;
    record_time_t time;
    vodTimeToRecTime(_time, time);
    time.year = time.year - 2000;
    mFrameHead.Time = recTimeToU64(time);
    mseekPoint = true;
    int ret = seek(time);
    return mRunProc == FrameProc_end?0:ret;
}

void RfsFrameInterfaceSub::printFrame(RSFrameHead &rsHead)
{	
    record_time_t t;
    u64ToRecTime(rsHead.Time, t);
    uint frameLen = (rsHead.FrameSize + 7) / 8 * 8 + rsHead.Reserved * sizeof(u64_t) + sizeof(rsHead);
	
    DEBUG("[chn%d]frametype=%c, headlen=%02d, framesize=%08d, frameLen:%d, frameNo:%d, ",
           rsHead.Channel, rsHead.FrameType, sizeof(rsHead), rsHead.FrameSize, frameLen, rsHead.FrameNo);
    DEBUG("20%02d/%02d/%02d %02d:%02d:%02d\n", t.year, t.month, t.day, t.hour, t.minute, t.second);
}

int RfsFrameInterfaceSub::getFrame(FrameS &frame, bool lastIFrame, bool needRSOFrame)
{
	int ret = -1;
	
    if(m_stopgetframe)
    {
        CDEBUG(DBG_COLOR_BLUE, "stop getFrame:%p", this);
        return ret;
    }

    mIsANRDownload = lastIFrame;
	bzero(&frame, sizeof(FrameS));
    if (!mPicFlag)
	{
	    do 
		{
	        if (mRunProc < FrameProc_search || mRunProc > FrameProc_seek)	break;

	        if (mRunProc == FrameProc_search) 
			{
				record_time_t t;
				if(0==mFrameHead.Time)
				{
					t=mStartTime;
				}
				else
				{
					u64ToRecTime(mFrameHead.Time, t);
				}
				
				if ((ret = seek(t)) < 0)	break;
	        }

			if ((ret = getNextFrame(frame)) < 0)	break;
	        ret = 0;
			
            RSFrameHead *pHd = (RSFrameHead *)frame.pFrameHead;
            if(NULL!=pHd) 
			{
                mCurFmTime = pHd->Time;
                mCurFrameNo = pHd->FrameNo;
            }

        #if defined(SUPPORT_VE_VIRTUAL_I)
            if(mFileType == 3 && pHd && mbFirstIframe && (RSIFrame == pHd->FrameType || RSCBC256IFrame == pHd->FrameType))
            {
            	record_time_t recTime{};
                u64ToRecTime(pHd->Time, recTime);
                if(mStartTime.datetime > recTime.datetime)
                {
                    uint64_t newTm = recTimeToU64(mStartTime);
                    //DEBUG("***** pHd->Time:%llu, recTimeToU64(mStartTime):%llu", pHd->Time, newTm);
                    pHd->VideoHead.bRefFrame = 1;
                    pHd->bHide = 1;
                    if(newTm != pHd->Time)
                    {
                        pHd->Time = newTm;
                        if(pHd->FrameType == RSCBC256IFrame)
                        {
                            if(StreamCipher::Instance()->encrypt((char *)frame.pData + pHd->FrameSize, (char *)frame.pData, 256, pHd->Time) != true)
                            {
                                CDEBUG(DBG_COLOR_RED, "encrypt fail");
                            }
                        }
                    }
                }
                mbFirstIframe = false;
            }
        #endif
        } while (0);
    }
	else
	{
        do
		{
            if (mRunProc < FrameProc_search || mRunProc > FrameProc_seek) 	break;
            if ((ret = getNextPic(frame)) < 0)	break;
        	ret = 0;
   		} while (0);
    }
#ifdef RFS_FRAME_DEBUG
    if (!ret) printFrame(mFrameHead);
#endif

    return mRunProc == FrameProc_end ? 0 : ret;
}

s32_t RfsFrameInterfaceSub::printraw(s32_t chn, char *buf, s32_t len, s32_t offset)
{
    if (len <= 0)
        return 0;
    s32_t u32BufIndex = offset;
    s32_t u32SdFrmLen = 0;
    RSFrameHead rsHead;

    while(u32BufIndex + (s32_t)sizeof(rsHead) < len)
    {
        rsHead = *(RSFrameHead *)(buf + u32BufIndex);
        if (rsHead.FrameTag != RSFrameTag) {
            u32BufIndex++;
            continue;
        }

        switch(rsHead.FrameType)
        {
	#ifdef SECURE_RSBUFFER
        case RSCBC256AFrame:
        case RSCBC256IFrame:
    #endif
        case RSIFrame:
        case RSPFrame:
        case RSAFrame:
            u32SdFrmLen = rsHead.FrameSize;
            u32SdFrmLen = (u32SdFrmLen + 7) / 8 * 8;
            u32SdFrmLen += rsHead.Reserved * sizeof(u64_t);
            u32SdFrmLen += sizeof(rsHead);
            break;
        default:
            u32BufIndex ++;
            continue;
        }

        record_time_t t;
        u64ToRecTime(rsHead.Time, t);
        DEBUG("[chn%d]offset=%08d, frametype=%c, headlen=%02d, framesize=%08d, framelen=%08d, frameNo:%d, ",
               rsHead.Channel, u32BufIndex, rsHead.FrameType, sizeof(rsHead), rsHead.FrameSize, u32SdFrmLen, rsHead.FrameNo);
        DEBUG("20%02d/%02d/%02d %02d:%02d:%02d\n", t.year, t.month, t.day, t.hour, t.minute, t.second);
        u32BufIndex += u32SdFrmLen;
    }

    DEBUG("\n");
    return 0;
}


int RfsFrameInterfaceSub::readData(uint readLen)
{
    if (mDataStart < mDataEnd) {
        int len = mDataEnd - mDataStart;
        int offset = ((len + ALIGN_SIZE - 1) & ~(ALIGN_SIZE - 1)) - len;
        rs_memmove_s(mpDataBuf + offset, len, mpDataBuf + mDataStart, len);
        mDataStart = offset;
        mDataEnd = offset + len;
    } else {
        mDataStart = mDataEnd = 0;
    }

    int offset, ret = 0;
#if defined(SUPPORT_VE_VIRTUAL_I)
    record_time_t time;
	RSFrameHead *frameHead = NULL;
#endif
    while (1) {
#if defined(SUPPORT_VE_VIRTUAL_I)
		rs_memset_s(&time, sizeof(time), 0, sizeof(time));
#endif
        if (readLen)
		{
#if defined(SUPPORT_VE_VIRTUAL_I)
			ret = rfs_read(mFd, mpDataBuf + mDataEnd, readLen, &offset, &time);
#else
            ret = rfs_read(mFd, mpDataBuf + mDataEnd, readLen, &offset);
#endif
        }
        else if (!mFrameInterval)
        {
#if defined(SUPPORT_VE_VIRTUAL_I)
			ret = rfs_read(mFd, mpDataBuf + mDataEnd, mDataBufLen - mDataEnd, &offset,&time);
#else
            ret = rfs_read(mFd, mpDataBuf + mDataEnd, mDataBufLen - mDataEnd, &offset);
#endif
        }
        else if (mFirstReadData)
#if defined(SUPPORT_VE_VIRTUAL_I)
			ret = rfs_get_current_kframe(mFd, mpDataBuf, mDataBufLen, &offset, &time);
#else
            ret = rfs_get_current_kframe(mFd, mpDataBuf, mDataBufLen, &offset);
#endif
        else if (mFrameInterval > 0)
#if defined(SUPPORT_VE_VIRTUAL_I)
			ret = rfs_get_next_kframe(mFd, mpDataBuf, mDataBufLen, &offset, mFrameInterval, &time);
#else
            ret = rfs_get_next_kframe(mFd, mpDataBuf, mDataBufLen, &offset, mFrameInterval);
#endif
        else if (mFrameInterval < 0)
#if defined(SUPPORT_VE_VIRTUAL_I)
			ret = rfs_get_prev_kframe(mFd, mpDataBuf, mDataBufLen, &offset, -mFrameInterval, &time);
#else
            ret = rfs_get_prev_kframe(mFd, mpDataBuf, mDataBufLen, &offset, -mFrameInterval);
#endif
        mFirstReadData = false;

        if (ret > 0) {
            if (!mDataStart) mDataStart = offset;
#if !defined(SUPPORT_VE_VIRTUAL_I)
            if (mFrameInterval)
                mDataEnd = ret + mDataEnd + offset;
            else
                mDataEnd = ret + mDataEnd;
#else
            mDataEnd = ret + mDataEnd;
			frameHead = (RSFrameHead *)(mpDataBuf + mDataStart);
			if((time.year!=0 || time.month!=0 || time.day!=0 || time.hour!=0 || time.minute!=0 || time.second!=0)
					&& (frameHead->FrameType == RSIFrame || frameHead->FrameType == RSCBC256IFrame) && (frameHead->FrameTag == RSFrameTag))
			{
                frameHead->bHide=true;
                uint64_t newTm = recTimeToU64(time);
                //DEBUG("******** frameHead->Time:%llu, recTimeToU64(time):%llu", frameHead->Time, newTm);
                if(frameHead->Time != newTm)
                {
                    frameHead->Time = newTm;
                    if(frameHead->FrameType == RSCBC256IFrame)
                    {
                        if(StreamCipher::Instance()->encrypt((char *)mpDataBuf + mDataStart + sizeof(RSFrameHead) + frameHead->FrameSize-256 ,\
                            (char *)mpDataBuf + mDataStart + sizeof(RSFrameHead), 256, frameHead->Time) != true)
                        {
                            CDEBUG(DBG_COLOR_RED, "encrypt fail");
                        }
                    }
                }
			}
#endif

            break;
        } else if (readLen > 0)
            return ret;
        else if(ret == EFS_LEN_ERR && mFrameInterval)
        {
            int frameLen = (mDataBufLen + ALIGN_SIZE*25 + 7)&~7;
            int ret1 = expendBuf(frameLen);
            if (ret1 == 0)
                continue;
        }

        mDataStart = mDataEnd = 0;
        if ((ret = changeToNextEvent()) < 0)
            break;
    }

    return ret;
}

int RfsFrameInterfaceSub::changeToNextEvent()
{
	DEBUG("\033[1;33;40m<%s>=(%d) OK mFileType=%d \033[0m\n", __func__, __LINE__, mFileType);
    if (mFileType == 1 || 3 == mFileType) 
	{
        mRunProc = FrameProc_end;
        return EFS_EVENT_TAIL;
    }

    int ret = 0;
    int derection;
    output_event_t event;
    //record_time_t time;
    record_time_t seekTime;
    u64ToRecTime(mFrameHead.Time, seekTime);

#ifdef RFS_FRAME_DEBUG
    {
        record_time_t t = {0};
        if (mFrameHead.Time) {
            u64ToRecTime(mFrameHead.Time, t);
        }

        DEBUG("mFrameHead.Time:%lld, preFrame:%d/%d/%d_%d:%d:%d, seekTime:%d/%d/%d_%d:%d:%d\n",
               mFrameHead.Time, t.year, t.month, t.day, t.hour, t.minute, t.second,
               seekTime.year, seekTime.month, seekTime.day, seekTime.hour, seekTime.minute, seekTime.second);
	}
#endif

    while (1) 
	{		
        if (mFrameInterval >= 0) 
		{
            if ((ret = rfs_get_next_event(mHandle, mChn, &event)) < 0)
            {
                break;
            }
            if (compareRecordTime(seekTime, event.end_time) > 0)
            {
                continue;
            }
            seekTime = compareRecordTime(seekTime, event.start_time) > 0?seekTime:event.start_time;
            derection = 1;
        }
		else
		{
            if ((ret = rfs_get_pre_event(mHandle, mChn, &event)) < 0)
            {
                break;
            }
            seekTime = compareRecordTime(seekTime, event.end_time) < 0?seekTime:event.end_time;
            derection = 0;
        }

#ifdef RFS_FRAME_DEBUG
        {
            DEBUG("======next_event-time<%d>:%d/%d/%d_%d:%d:%d-%d/%d/%d_%d:%d:%d, seekTime:%d/%d/%d_%d:%d:%d, derection:%d\n",
				   __LINE__,				
                   event.start_time.year, event.start_time.month,event.start_time.day,
                   event.start_time.hour, event.start_time.minute, event.start_time.second,
                   event.end_time.year, event.end_time.month, event.end_time.day,
                   event.end_time.hour, event.end_time.minute, event.end_time.second,
                   seekTime.year, seekTime.month, seekTime.day, seekTime.hour, seekTime.minute, seekTime.second,
                   derection);
        }
#endif

		#if defined(SUPPORT_VE_VIRTUAL_I)
		ret = rfs_tseek(mFd, &seekTime, derection, 5, &event, true);
		#else
		ret = rfs_tseek(mFd, &seekTime, derection, 5, &event);
		#endif
        if (ret < 0)
            continue;
        mFirstReadData = true;
        mNextEventIPFrame = true;
		mchangeEvent = true;
        break;
    }

    if (ret < 0) mRunProc = (ret == EFS_EVENT_TAIL)?FrameProc_end:FramePro_err;
    if (!ret) 
	{
        mCurEvent = event;
		DEBUG("===qqqq==mCurEvent====seekTime<%d>: %d/%d/%d_%d:%d:%d\n", __LINE__, 
			   mCurEvent.start_time.year, mCurEvent.start_time.month, mCurEvent.start_time.day,
			   mCurEvent.start_time.hour, mCurEvent.start_time.minute, mCurEvent.start_time.second);
#ifdef RFS_FRAME_DEBUG
        DEBUG("======get_event-time<%d>:%d/%d/%d_%d:%d:%d-%d/%d/%d_%d:%d:%d, seekTime:%d/%d/%d_%d:%d:%d, derection:%d\n",
      		   __LINE__,  
               mCurEvent.start_time.year, mCurEvent.start_time.month,mCurEvent.start_time.day,
               mCurEvent.start_time.hour, mCurEvent.start_time.minute, mCurEvent.start_time.second,
               mCurEvent.end_time.year, mCurEvent.end_time.month, mCurEvent.end_time.day,
               mCurEvent.end_time.hour, mCurEvent.end_time.minute, mCurEvent.end_time.second,
               seekTime.year, seekTime.month, seekTime.day, seekTime.hour, seekTime.minute, seekTime.second,
               derection);
#endif
    }

    return ret;
}

void RfsFrameInterfaceSub::setStat(int interval)
{
	DEBUG("\033[1;33;40m<%s>=(%d) OK interval=%d\033[0m\n", __func__, __LINE__, interval);

    mFrameInterval = interval;
    if (mRunProc == FrameProc_seek)
        mRunProc = FrameProc_search;
    mDataStart = mDataEnd = 0;
}

void RfsFrameInterfaceSub::DecryptFrame(RSFrameHead *pHd)
{
    char *pData = (char *)pHd + sizeof(RSFrameHead);

    if (pHd->FrameType == RSCBC256IFrame) {
        uint32_t frameSize = pHd->FrameSize - 256;
        rs_memcpy_s(pData, sizeof(RSFrameHead), pData + frameSize, 256);
        pHd->FrameType = RSIFrame;
        pHd->FrameSize = frameSize;
    } else if (pHd->FrameType == RSCBC256AFrame) {
        uint32_t frameSize = pHd->FrameSize >> 1;
        rs_memcpy_s(pData, sizeof(RSFrameHead), pData + frameSize, frameSize);
        pHd->FrameType = RSAFrame;
        pHd->FrameSize = frameSize;
    }
}

void RfsFrameInterfaceSub::FixFrameHeadSize(RSFrameHead *pHd)
{
    char *pData = (char *)pHd + sizeof(RSFrameHead);

    if (pHd->FrameType == RSCBC256IFrame)
        pHd->FrameSize = pHd->FrameSize - 256;
    else if (pHd->FrameType == RSCBC256AFrame)
        pHd->FrameSize = pHd->FrameSize >> 1;
}


#include <assert.h>
int RfsFrameInterfaceSub::getNextFrame(FrameS &frame)
{
    if (!creatBuf()) {
        DEBUG("============getNextFrame err\n");
        return -1;
    }
	
    int ret = 0;
    while (ret >= 0) 
	{
        if (mFrameInterval) 	mDataStart = mDataEnd = 0;
        if (mDataStart + sizeof(RSFrameHead) > mDataEnd) 
		{
            if ((ret = readData()) < 0) break;
			if (!mFrameInterval || mDataStart + sizeof(RSFrameHead) > mDataEnd) continue;
        }
		
		
        RSFrameHead frameHead = *(RSFrameHead *)(mpDataBuf + mDataStart);
		if (frameHead.FrameTag != RSFrameTag || !validFrame(&frameHead)) 
		{
			mDataStart++;
            continue;
        }

		int frameLen = (frameHead.FrameSize + sizeof(RSFrameHead) + 7)&~7;
        ret = expendBuf(frameLen);
        if (ret < 0)
            break;
        else if (ret > 0)//?a?¨²????¡ê???3¡è?¨¨
        {
            mDataStart++;
            continue;
        }

        if (frameLen + mDataStart > mDataEnd) 
		{            
            uint readLen = mFrameInterval?((frameLen + mDataStart - mDataEnd + ALIGN_SIZE - 1) & ~(ALIGN_SIZE - 1)):0;
            if ((ret = readData(readLen)) < 0) 
			{                
                if (!mFrameInterval)
                    break;
                else
                    continue;
            }
			if (!mFrameInterval || frameLen + mDataStart > mDataEnd) continue;
        }
        if (!mFrameInterval && (frameHead.FrameType != RSAFrame
                                && frameHead.FrameType != RSCBC256AFrame
                                && frameHead.FrameType != RSCBC256IFrame
                                && (frameHead.Time < mFrameHead.Time
                                    || (frameHead.Time == mFrameHead.Time
                                        &&frameHead.FrameNo <= mFrameHead.FrameNo))
                                && !(frameHead.FrameType == RSIFrame) && (frameHead.VideoHead.Width != mFrameHead.VideoHead.Width
                                    || frameHead.VideoHead.Height != mFrameHead.VideoHead.Height
                                    || frameHead.VideoHead.FrameRate != mFrameHead.VideoHead.FrameRate))) {
			#ifdef _SUPPORT_NOPLUGIN_
			if (mseekPoint)
			{
				mseekPoint = false;
            }
			if (mchangeEvent)
            {
                mDataStart += frameLen;
                continue;
            }
			#elif !defined(SUPPORT_VE_VIRTUAL_I)
			mDataStart += frameLen;
			continue;
            #else
			if (!mseekPoint)
			{
				mDataStart += frameLen;
				continue;
			}
			else
				mseekPoint = false;
            #endif
        }
		mchangeEvent = false;

	#ifdef SECURE_RSBUFFER
        if ((mNextEventIPFrame && frameHead.FrameType == RSCBC256AFrame) ||\
			    (mNextEventIPFrame && frameHead.FrameType == RSAFrame))
    #else
        if (mNextEventIPFrame && frameHead.FrameType == RSAFrame)
	#endif	
		{
            mDataStart += frameLen;
            continue;
        }

	#ifdef SECURE_RSBUFFER
	    if (frameHead.FrameType != RSAFrame && frameHead.FrameType != RSCBC256AFrame)
    #else
        if (frameHead.FrameType != RSAFrame)
	#endif
        {
            mNextEventIPFrame = false;
        }
        record_time_t curFrameTime, *pEnd = NULL, curmFrameTme;
        u64ToRecTime(frameHead.Time, curFrameTime);
        u64ToRecTime(mFrameHead.Time, curmFrameTme);

		pEnd = 3==mFileType?&mCurEventIndex.end_time:&mCurEvent.end_time;
        if (mIsANRDownload == false && compareRecordTime(curFrameTime, *pEnd) > 0 && !(pEnd->hour == 23 && pEnd->minute == 59 && pEnd->second > 50))
		{
            mDataStart += frameLen;
            continue;
        }

         if (mIsANRDownload == false || (mIsANRDownload == true && frameHead.FrameType == RSIFrame))
        { 
                if ((mFrameInterval >= 0 && compareRecordTime(curFrameTime, mEndTime) > 0 && !(mEndTime.hour == 23 && mEndTime.minute == 59 && mEndTime.second > 50))
                || (mFrameInterval < 0 && compareRecordTime(curFrameTime, mStartTime) < 0))     
	        {
	            ret = -1;
	            mRunProc = FrameProc_end;
	            break;
	        }
         }
		
        frame.pData = mpDataBuf + mDataStart + sizeof(RSFrameHead);
        frame.pFrameHead = mpDataBuf + mDataStart;

        if(m_bEncryptFrame)
        {  
            static size_t frameTypePos = (char*)&frameHead.FrameType - (char*)&frameHead;
            if(frameHead.FrameType == RSIFrame)
            {
                frameHead.FrameType = RSCBC256IFrame;
                rs_memcpy_s((char*)frame.pFrameHead + frameTypePos, sizeof(frameHead.FrameType), &frameHead.FrameType, sizeof(frameHead.FrameType));
                
                if(!StreamCipher::Instance()->encrypt(frame.pData, frame.pData, 256, frameHead.Time))
                {
                    DEBUG("playback encrypt I frame 256 bytes failed!!");
                }
            }
            else if(frameHead.FrameType == RSAFrame)
            {
                frameHead.FrameType = RSCBC256AFrame;
                rs_memcpy_s((char*)frame.pFrameHead + frameTypePos, sizeof(frameHead.FrameType), &frameHead.FrameType, sizeof(frameHead.FrameType));
                
                unsigned char u8Offset = frameHead.FrameSize % 16;
                if(!StreamCipher::Instance()->encrypt(frame.pData + u8Offset, frame.pData + u8Offset, frameHead.FrameSize - u8Offset, frameHead.Time))
                {
                    DEBUG("playback encrypt A frame %d bytes failed!!", frameHead.FrameSize - u8Offset);
                }
            }
            else
            {
                FixFrameHeadSize((RSFrameHead *)frame.pFrameHead);
            }
        }
        else
        {
            DecryptFrame((RSFrameHead *)frame.pFrameHead);
        }
        
        if (frameHead.FrameType != RSAFrame && frameHead.FrameType != RSCBC256AFrame)
            mFrameHead = *(RSFrameHead *)frame.pFrameHead;

        mDataStart += frameLen;
        break;
    }

    return ret >= 0?0:ret;
}

int RfsFrameInterfaceSub::getNextPic(FrameS &frame)
{
    int ret = 0;
    if (mReSearch == 1)
    {
        if (mHandle >= 0) {
            rfs_find_stop(mHandle);
            mHandle = -1;
        }
        if (mFd >= 0) {
            rfs_read_stop(mFd);
            mFd = -1;
        }
        RecInputS input;
        input.input.data_type = 1;
        input.input.search_type = 3;
        input.input.record_type = mRecordType;
        input.input.start_time = mLastTime;
        input.input.end_time = mEndTime;
        #ifndef __PLATFORM_NT9856X__ 
        char uid[56]{};
		if (m_bEncryptFrame) {
            const IpcSysJsonPara::ConsumerInfoParam_t* pstConsumerInfo = NULL;
            GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);
	        rs_strncpy_s(uid, sizeof(uid), pstConsumerInfo->user_uid, sizeof(uid) - 1);
	        input.input.device = uid;
		}
		#endif
        setBit(input.input.chnbitaddr, mSearchChn);
        int handle = rfs_find_start(&(input.input), NULL);
        if (handle < 0) {
            DEBUG("search event err\n");
            return -1;
        }
        mHandle = handle;
        mReSearch = 0;
    }
    if (mFd < 0) {
        mFd = rfs_read_start(mChn);
        if (mFd < 0) {
            return -1;
        }
        rs_memset_s(&mPicOutputEvent, sizeof(mPicOutputEvent), 0, sizeof(mPicOutputEvent));
    }
    if (mPicOutputEvent.pic_buf == NULL) {
        if (rfs_get_pic(mHandle, 0, &mPicOutputEvent) < 0)
            return -1;
        mReadPicID = -1;
        if(mReSearch == -1 && mPicOutputEvent.pic_nums == 0)
            return -1;
    }
    RS_S32 offset;
    for (int i = mReadPicID + 1; i != mPicOutputEvent.pic_nums; ++i) {
        if (mPicOutputEvent.pic_nums == 5000 && i == 4998) {
            mReSearch = 1;
            mLastTime = mPicOutputEvent.pic_buf[4999].time;
        }
        output_pic_t newPic = mPicOutputEvent.pic_buf[i];
        if (recTimeToU64(newPic.time) > recTimeToU64(mEndTime))
            continue;
        if (mFrameInterval != 0 && mOldPicTime != 0 && recTimeToU64(newPic.time) / 1000000 < mOldPicTime + mFrameInterval)
            continue;
        mReadPicID = i;
        mOldPicTime = recTimeToU64(newPic.time) / 1000000;
        ret = rfs_read_pic(mFd, &newPic, mpPicBuf, PICTURE_WRITE_BUFFER, &offset);
        if (ret <= 0)
        {
            DEBUG("read pic err\n");
            break;
        }
        RSFrameHead &frameHead = *(RSFrameHead *)(mpPicBuf + offset);
        if (frameHead.FrameTag != RSFrameTag || newPic.file_size < frameHead.FrameSize + sizeof(RSFrameHead))
        {
            DEBUG("pic err, frameHead.FrameTag %c= RSFrameTag, fileSize:%d, frameSize:%d\n",
                frameHead.FrameTag == RSFrameTag ? '=' : '!', newPic.file_size, frameHead.FrameSize);
            break;
        }
        frame.pFrameHead = mpPicBuf + offset;
        frame.pData = mpPicBuf + offset + sizeof(RSFrameHead); 
        break;
    }
    return ret;
}
int RfsFrameInterfaceSub::expendBuf(uint frameLen)
{
    if (frameLen > MAX_FRAME_SIZE)
        return 1;

    uint len = mDataEnd - mDataStart;
    uint offset = ((len + ALIGN_SIZE - 1) & ~(ALIGN_SIZE - 1)) - len;
    if (frameLen + offset > mDataBufLen) {
        int dataBufLen = (frameLen + offset + ALIGN_SIZE - 1) & ~(ALIGN_SIZE - 1);
        char *pDataBuf = (char *)memalign(ALIGN_SIZE, dataBufLen);
        if (!pDataBuf) {
            return 1;
        }

        if (memcpy_s(pDataBuf, dataBufLen, mpDataBuf, mDataBufLen) != 0) {
            free(pDataBuf);
            return 1;
        }

        free(mpDataBuf);
        mpDataBuf = pDataBuf;
        mDataBufLen = dataBufLen;
    }

    return 0;
}

bool RfsFrameInterfaceSub::validFrame(void *pFrameHead) const
{
    RSFrameHead &frameHead = *(RSFrameHead *)pFrameHead;
    if ((frameHead.Channel < 0) || (frameHead.Channel > MAX_CHN_NUM))
    {
        return false;
    }
#ifdef SECURE_RSBUFFER
    return (frameHead.FrameType == RSCBC256IFrame || frameHead.FrameType == RSCBC256AFrame ||
            frameHead.FrameType == RSIFrame || frameHead.FrameType == RSAFrame ||
            frameHead.FrameType == RSPFrame || frameHead.FrameType == RSVirIFrame)
               ? true
               : false;
#else
    return (frameHead.FrameType == RSIFrame || frameHead.FrameType == RSPFrame ||
            frameHead.FrameType == RSAFrame || frameHead.FrameType == RSVirIFrame)
               ? true
               : false;
#endif
}

bool RfsFrameInterfaceSub::creatBuf()
{
    if (mpDataBuf)
        return true;

    uint len = INITIAL_BUF_SIZE;
    if (!(mpDataBuf = (char *)memalign(ALIGN_SIZE, len)))
        return false;
    mDataBufLen = len;
    return true;
}

void RfsFrameInterfaceSub::stop()
{
    if (mHandle >= 0) {		
        rfs_find_stop(mHandle);
        mHandle = -1;
    }

    if (mFd >= 0) {
        rfs_read_stop(mFd);
        mFd = -1;
    }

    if (mpDataBuf) {
        free(mpDataBuf);
        mpDataBuf = NULL;
        mDataBufLen = 0;
    }

    mDataStart = mDataEnd = 0;
    mRunProc = FrameProc_none;  
    mPicFlag = false;
    mReadPicID = -1;
    if (mpPicBuf) {
        free(mpPicBuf);
        mpPicBuf = NULL;
    }
    rs_memset_s(&mPicOutputEvent, sizeof(mPicOutputEvent), 0, sizeof(mPicOutputEvent));
}


void RfsFrameInterfaceSub::u64ToRecTime(uint64 _time, record_time_t &time) {
    struct tm trueTime;
    long tmpTvSecc = _time/1000000;
    gmtime_r(&tmpTvSecc, &trueTime);
    time.year = trueTime.tm_year - 100;
    time.month = trueTime.tm_mon + 1;
    time.day = trueTime.tm_mday;
    time.hour = trueTime.tm_hour;
    time.minute = trueTime.tm_min;
    time.second = trueTime.tm_sec;
}

unsigned long long RfsFrameInterfaceSub::recTimeToU64(const record_time_t &time)
{
    uint64 s32Time = 0;
    struct tm tmTime = {0};
    struct timeval tvTime = {0, 0};
    time_t secTime = 0;
    struct tm ptmpTime = {0};

    tmTime.tm_year = time.year + 100;
    tmTime.tm_mon  = time.month - 1;
    tmTime.tm_mday = time.day;
    tmTime.tm_hour = time.hour;
    tmTime.tm_min  = time.minute;
    tmTime.tm_sec  = time.second;

    tvTime.tv_sec = mktime(&tmTime);

     
    gmtime_r(&tvTime.tv_sec, &ptmpTime);
    secTime = mktime(&ptmpTime);
    s32Time = tvTime.tv_sec;
    s32Time = s32Time + tvTime.tv_sec - secTime;
    s32Time = s32Time * 1000000 + tvTime.tv_usec;

    return s32Time;
}

void RfsFrameInterfaceSub::vodTimeToRecTime(const RecordTimeS &vodTime, record_time_t &recTime)
{
    recTime.year = vodTime.year;
    recTime.month = vodTime.month;
    recTime.day = vodTime.day;
    recTime.hour = vodTime.hour;
    recTime.minute = vodTime.minute;
    recTime.second = vodTime.second;
}

int RfsFrameInterfaceSub::continueSearch()
{
	DEBUG("\033[1;33;40m<%s>=(%d) OK \033[0m\n", __func__, __LINE__);
    record_time_t dt;
    u64ToRecTime(mCurFmTime - 1000000, dt);
    if (dt.datetime < mStartTime.datetime || dt.datetime >= mEndTime.datetime)
        return -1;

    if (start(mSearchInfo) < 0)
        return -1;

    if (seek(dt) < 0)
        return -1;


    while (1) {
        FrameS fm;
        if (getNextFrame(fm) < 0)
            return -1;

        if (!fm.pFrameHead || !fm.pData)
            return -1;

        RSFrameHead *pHd = (RSFrameHead *)fm.pFrameHead;
        if (pHd->Time == mCurFmTime && pHd->FrameNo == mCurFrameNo)
            return 0;
    }

    return 0;

}

int RfsFrameInterfaceSub::aveBitrate()
{
	return 0;
}

bool RfsFrameInterfaceSub::readEventChang()
{
    if(mLastEvent.event_id != mCurEvent.event_id)
    {
        mLastEvent = mCurEvent;
        return true;
    }
    else
    {
        return false;
    }
}

#ifdef _SUPPORT_RS_CLOUD_
namespace cloud_pro
{
    bool rfs_playback::start(const request_message &req)
    {
        if(pIpcJParmManage().getFuncSwitch()->RecToFileEnable == RS_FALSE)
        {
            CDEBUG(DBG_COLOR_RED, "Device not support");
            return false;
        }

        if(Upgrade::Instance()->IsUpgrading())
        {
            CDEBUG(DBG_COLOR_RED, "Device upgrading");
            return false;
        }
        
        if(_rfi == NULL)
        {
            _rfi = RfsFrameInterface::create();
            static_cast<RfsFrameInterfaceSub *>(_rfi)->enableEncryption(true);
        }

        RfsFrameInterface::SearchInfo stSearchInfo {};
        stSearchInfo.chn = req.channel;
        stSearchInfo.recordId = req.pb_info->record_id;
        stSearchInfo.diskEventId = req.pb_info->disk_event_id;

        if(req.stream_type == "main stream")
        {
            stSearchInfo.streamType = 0;
        }
        else if(req.stream_type == "sub stream")
        {
            stSearchInfo.streamType = 1;
        }
        else if(req.stream_type == "mobile stream")
        {
            stSearchInfo.streamType = 2;
        }

        int s32Year = 0, s32Month = 0, s32Day = 0, s32Hour = 0, s32Minute = 0, s32Second = 0;
        sscanf(req.pb_info->start_time.c_str(), "%04d-%02d-%02d %02d:%02d:%02d", 
               &s32Year, &s32Month, &s32Day, &s32Hour, &s32Minute, &s32Second);
        stSearchInfo.startTime.year = s32Year;
        stSearchInfo.startTime.month = s32Month;
        stSearchInfo.startTime.day = s32Day;
        stSearchInfo.startTime.hour = s32Hour;
        stSearchInfo.startTime.minute = s32Minute;
        stSearchInfo.startTime.second = s32Second;
        sscanf(req.pb_info->end_time.c_str(), "%04d-%02d-%02d %02d:%02d:%02d", 
               &s32Year, &s32Month, &s32Day, &s32Hour, &s32Minute, &s32Second);
        stSearchInfo.endTime.year = s32Year;
        stSearchInfo.endTime.month = s32Month;
        stSearchInfo.endTime.day = s32Day;
        stSearchInfo.endTime.hour = s32Hour;
        stSearchInfo.endTime.minute = s32Minute;
        stSearchInfo.endTime.second = s32Second;
        
        
        for(auto iter = req.pb_info->record_type.begin(); iter != req.pb_info->record_type.end(); iter++)
        {
			if((*iter) == "All")
			{
				stSearchInfo.record_type_arry.push_back("all");
			}
			else if((*iter) == "Others")
			{
				stSearchInfo.record_type_arry.push_back("others");
			}
			else
			{
				if((*iter) == "Normal")
                {
					stSearchInfo.record_type_arry.push_back("nor");
                    stSearchInfo.record_type_arry.push_back("netbreak");
                }
				else if((*iter) == "Motion")
					stSearchInfo.record_type_arry.push_back("md");
				else if((*iter) == "I/O")
					stSearchInfo.record_type_arry.push_back("io");
				else if((*iter) == "FaceDetection")
					stSearchInfo.record_type_arry.push_back("fd");
				else if((*iter) == "PedestrianVehicle")
					stSearchInfo.record_type_arry.push_back("pdvd");
				else if((*iter) == "LicensePlate")
					stSearchInfo.record_type_arry.push_back("lpd");
				else if((*iter) == "Intrusion")
					stSearchInfo.record_type_arry.push_back("intrusion");
				else if((*iter) == "RegionEntrance")
					stSearchInfo.record_type_arry.push_back("enter");
				else if((*iter) == "RegionExiting")
					stSearchInfo.record_type_arry.push_back("exit");
				else if((*iter) == "Person")
					stSearchInfo.record_type_arry.push_back("person");
				else if((*iter) == "Vehicle")
				{
					stSearchInfo.record_type_arry.push_back("vehicle");
					stSearchInfo.record_type_arry.push_back("nonvehicle");
				}
				else if((*iter) == "NonVehicle")
					stSearchInfo.record_type_arry.push_back("nonvehicle");
				else if((*iter) == "FireDetection")
					stSearchInfo.record_type_arry.push_back("fire");
	            else if((*iter) == "TempMeas")
					stSearchInfo.record_type_arry.push_back("temp_measure");
                else if((*iter) == "Sound")
					stSearchInfo.record_type_arry.push_back("sd");
                else if((*iter) == "VideoTamping")
					stSearchInfo.record_type_arry.push_back("od");
                else if((*iter) == "LineCrossing")
					stSearchInfo.record_type_arry.push_back("lcd");
                else if((*iter) == "ObjectDetection")
					stSearchInfo.record_type_arry.push_back("sod");
                else if((*iter) == "CrossCounting")
					stSearchInfo.record_type_arry.push_back("cc");
                else if((*iter) == "FaceAttributes")
					stSearchInfo.record_type_arry.push_back("attr");
                else if((*iter) == "CrowdDensity")
					stSearchInfo.record_type_arry.push_back("cd");
                else if((*iter) == "QueueLength")
					stSearchInfo.record_type_arry.push_back("qd");
                else if((*iter) == "RareSound")
					stSearchInfo.record_type_arry.push_back("rsd");
            }
        }

        if(0 != _rfi->start(stSearchInfo))
        {
            return false;
        }

        if(req.pb_info->play_speed == "fast8")
        {
            _rfi->setStat(1);
        }
        else if(req.pb_info->play_speed == "fast16")
        {
            _rfi->setStat(2);
        }
        
        return true;
    }
    
    void rfs_playback::get_frame(RfsFrameInterface::FrameS &frame)
    {
        if(pIpcJParmManage().getFuncSwitch()->RecToFileEnable == RS_FALSE)
        {
            return;
        }
        
        if(_rfi)
        {
            _rfi->getFrame(frame);
            //_rfi->printFrame(frame);
        }
    }

    void rfs_playback::stop()
    {
        if(pIpcJParmManage().getFuncSwitch()->RecToFileEnable == RS_FALSE)
        {
            return;
        }
        
        if(_rfi)
        {
            _rfi->release();
            _rfi = NULL;
        }
    }
}
#endif

