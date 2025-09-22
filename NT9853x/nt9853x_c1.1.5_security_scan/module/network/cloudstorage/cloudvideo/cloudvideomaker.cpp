#include <sys/statfs.h>
#ifdef _SUPPORT_CLOUDSTORAGE_
#include "cloudvideomaker.h"
#include "cloudcontroller.h"
#include "createthreadex.h"
#endif
#include "mainthread.h"
#include "videowriter.h"
#include "systimemanage.h"
#include "json_param_manage.h"
#include "recordmanage.h"
#include "previewreader.h"
#include <time.h>

#if defined(_SUPPORT_VIDEO_UPLOAD_)
CloudVideoMaker* CloudVideoMaker::sInstance = NULL;

CloudVideoMaker *CloudVideoMaker::instance()
{
	if(!sInstance)
	{
		sInstance = new CloudVideoMaker;
	}
	
	return sInstance;
}

void CloudVideoMaker::start()
{
    PreviewReader::Init(MAX_CHN_NUM);

	if (CreateDetachedThread(CloudVideoMaker::workThreadEntry, this) < 0)
	{
		DEBUG("create cloud video thread failed");
	}
}

void CloudVideoMaker::waitForBlocked() const
{
	DEBUG("Waiting video write block...\n");
	while(!mIsBlocked)
	{
		mSleep(500);
	}

	mSleep(1000);
	DEBUG("Video write blocked\n");
}

void *CloudVideoMaker::workThreadEntry(void *arg)
{
	prctl(PR_SET_NAME, "CloudVideoWri", 0,0,0);
	if (arg != NULL)
	{
		((CloudVideoMaker *)arg)->workThread();
	}
	return NULL;
}

void CloudVideoMaker::workThread()
{
	while(1)
	{
		if(CloudController::isBlocked())
		{
			DEBUG("isBlocked");
			mIsBlocked = true;
			mSleep(5000);
			continue;
		}
		mIsBlocked = false;

		if(!CloudController::current()->canUpload())
		{
			mSleep(1000);
			//DEBUG("can not Upload");
			continue;
		}

		if(CHddManage::Instance()->CheckSdCard() == RS_FALSE)
		{
			DEBUG("none vaild Hdd Number");
			mSleep(5000);
			continue;
		}

		if(checkFreeSpaceTimes >= 10)
		{
			if(!checkFreeSpace())
			{
				DEBUG("no free space");
				mSleep(5000);
				continue;
			}
			checkFreeSpaceTimes = 0;
		}
		
		for(int i=0; i<MAX_CHN_NUM; i++)
		{
			if(needRecord(i))
			{
				DEBUG("[CH%d] createVideo", i + 1);
				createVideo(i);
				mLastVideoBeginSec[i] = SysTimeManage::GetClockMonotonicSec();
			}
		}
		mSleep(1000);
		checkFreeSpaceTimes++;
	}
}

bool CloudVideoMaker::checkFreeSpace() const
{
	struct statfs info;
	if(statfs(CLOUD_STORAGE_VIDEO_PATH, &info) != 0)
	{
		return true;
	}
	unsigned long long blocksize = info.f_bsize;	
	unsigned long long totalsize = blocksize * info.f_blocks;	
	DEBUG("Total_size = %llu B = %llu KB = %llu MB = %llu GB\n",	
		totalsize, totalsize>>10, totalsize>>20, totalsize>>30);  
		  
	unsigned long long freeDisk = info.f_bfree * blocksize; 
	unsigned long long availableDisk = info.f_bavail * blocksize;	
	DEBUG("Disk_free = %llu MB = %llu GB\nDisk_available = %llu MB = %llu GB\n",	
		freeDisk>>20, freeDisk>>30, availableDisk>>20, availableDisk>>30);

	return (unsigned long long)info.f_bsize * info.f_bfree > (1 << 18);//256MB
}

bool CloudVideoMaker::checkSystemStatus() const
{
	return true;
}

bool CloudVideoMaker::needRecord(int ch) const
{
    bool bRec = false;
    pthread_mutex_lock(&m_AlarmSeqBitLock[ch]);
    for (int s32Type = 0; s32Type < ALARM_MAX; s32Type++)
    {
        if (m_u8AlarmSeqBit[ch][s32Type])
        {
            bRec = true;
            break;
        }
    }
    pthread_mutex_unlock(&m_AlarmSeqBitLock[ch]);
    
    if (bRec == false)
    {
        return false;
    }

	if(CVideowriter::Instance()->IsWriting(ch, VWT_MOTION))
	{
		return false;
	}
	
	return checkInterval(ch);
}

bool CloudVideoMaker::checkInterval(int ch) const
{
    const IpcSysJsonPara::NewCloudStorage_t* pstNewCloudStorage = NULL;
	GetStructPtrM(pstNewCloudStorage, IpcSysJsonPara::NewCloudStorage_t, IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW);
	int intv = (pstNewCloudStorage->IntervalTime + 1) * 60;
	return SysTimeManage::GetClockMonotonicSec() >= mLastVideoBeginSec[ch] + intv;
}

void CloudVideoMaker::createVideo(int ch)
{
	const IpcSysJsonPara::NewCloudStorage_t* pstNewCloudStorage = NULL;
	GetStructPtrM(pstNewCloudStorage, IpcSysJsonPara::NewCloudStorage_t, IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW);
	CVideowriter::Instance()->CreateVideo(ch, MENC_TYPE_BIGSTREAM, getRecordTime(ch), \
	                                     (RS_VIDEO_TYPE_E)pstNewCloudStorage->VideoBKFormat, VWT_MOTION, genFilePath(ch).c_str());
}

int CloudVideoMaker::getRecordTime(int ch) const
{
	(void)ch;
	return 30;
}

std::string CloudVideoMaker::genFilePath(int ch)
{
    time_t t;
    tm t_info;
    timeval tval;

    ::time(&t);
    ::localtime_r(&t, &t_info);
    ::gettimeofday(&tval, NULL);

	RS_S8 filePath[50] = {0};
	rs_sprintf_s(filePath, sizeof(filePath), "CH%02d_%02d_%02d_%02d_%02d_%02d_%02d", ch+1,
			t_info.tm_year + 1900, t_info.tm_mon + 1, t_info.tm_mday,
			t_info.tm_hour, t_info.tm_min, t_info.tm_sec);
	return std::string(CLOUD_STORAGE_VIDEO_PATH"/").append(filePath);
}

CloudVideoMaker::CloudVideoMaker()
	: mIsBlocked(false)
{
	rs_memset_s(mLastVideoBeginSec, sizeof(mLastVideoBeginSec), 0, sizeof(mLastVideoBeginSec));
	checkFreeSpaceTimes = 0;

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        pthread_mutex_init(&m_AlarmSeqBitLock[s32Chn], NULL);
    }
}

CloudVideoMaker::~CloudVideoMaker()
{
    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        pthread_mutex_destroy(&m_AlarmSeqBitLock[s32Chn]);
    }
}
 void CloudVideoMaker::StartCloudVideo(unsigned char u8AlarmSeq, AlarmType_E eAlarmType, unsigned int u32LinkChnBit)
{
    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (CHK_BIT_UNINT(&u32LinkChnBit, s32Chn))
        {
            pthread_mutex_lock(&m_AlarmSeqBitLock[s32Chn]);
            SET_BIT(&m_u8AlarmSeqBit[s32Chn][eAlarmType], u8AlarmSeq);
            pthread_mutex_unlock(&m_AlarmSeqBitLock[s32Chn]);
        }
    }
}
 void CloudVideoMaker::StopCloudVideo(unsigned char u8AlarmSeq, AlarmType_E eAlarmType, unsigned int u32LinkChnBit)
{
    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
		if(CHK_BIT_UNINT(&u32LinkChnBit, s32Chn))
		{
			pthread_mutex_lock(&m_AlarmSeqBitLock[s32Chn]);
			CLR_BIT(&m_u8AlarmSeqBit[s32Chn][eAlarmType], u8AlarmSeq);
			pthread_mutex_unlock(&m_AlarmSeqBitLock[s32Chn]);
		}
    }
}

#endif  // defined(_SUPPORT_VIDEO_UPLOAD_)
