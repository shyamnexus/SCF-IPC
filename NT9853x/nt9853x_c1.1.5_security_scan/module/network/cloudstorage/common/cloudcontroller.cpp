#include "cloudcontroller.h"
#include <dirent.h>
#include <unistd.h>
#include "mainthread.h"
#include "json_param_manage.h"
#include "createthreadex.h"
#include "hddmanage.h"
#include "nullcloud.h"
#include "systimemanage.h"
#include "cmder.h"
#ifdef _SUPPORT_EMAIL_
#include "emailmanage.h"
#endif

#if defined(SUPPORT_DROPBOX)
	#include "dropboxcontroller.h"
#endif
#if defined(SUPPORT_GOOGLEDRIVE)
	#include "gdrivecontroller.h"
#endif

NullCloud* NullCloud::sInstance = NULL;
CloudController* CloudController::sCurController = NULL;
SGAtomicInt CloudController::sBlockCount;
pthread_rwlock_t CloudController::sBlockLock = PTHREAD_RWLOCK_INITIALIZER;

static char CLOUD_ROOT[64] = {0};


static bool checkFileSuffix(const char* filename, const char** suffixes)
{
	for(int i=0; suffixes[i] != NULL; i++)
	{
		if(strstr(filename, suffixes[i]) != NULL)
		{
			return true;
		}
	}
	
	return false;
}

static std::string::size_type endOfPrefix(const std::string& fileName)
{
	std::string::size_type pos;
	
	if(fileName[0] == 'i' || fileName[0] == 'W')
	{
		pos = fileName.find('_', fileName.find('_') + 1);
	}
	else
	{
		pos = fileName.find('_');
	}
	
	return (pos == std::string::npos)? 0 : pos;
}

bool sortFileNameWithoutPrefix(const std::string& a, const std::string& b)
{
	return a.compare(endOfPrefix(a), std::string::npos,
					 b, endOfPrefix(b), std::string::npos) < 0;
	
	
}

bool CloudController::isActive() const
{
	return current() == this;
}

void CloudController::resetDailyOverwriteNotify()
{
	if(mOverwriteDays == OVERWRITE_OFF || mOverwriteDays == OVERWRITE_AUTO)
	{
		return;
	}
	
	mIsNotified = false;
}

bool CloudController::canUpload() const
{
	if(status() == RS_CLOUD_FULL || status() == RS_CLOUD_UNACTIVATED || status() == RS_CLOUD_NET_BLOCKED)
	{
		return false;
	}
	
	if(pIpcJParmManage().getFuncSwitch()->RecToFileEnable && CHddManage::Instance()->GetFormatFlag())
	{
		return false;
	}
	
	return true;
}

int CloudController::initCloudControl()
{
	Cmder::system("rm " CLOUD_STORAGE_PIC_PATH "/* -rf");
#if defined(_SUPPORT_VIDEO_UPLOAD_)
	Cmder::system("rm " CLOUD_STORAGE_VIDEO_PATH "/* -rf");
#endif
	sBlockCount = 0;
	genRootDir();
	sCurController = NullCloud::instance();
	if (sCurController == NULL)
		DEBUG(" sCurController is null!");
	
	return CreateNormalThread(&CloudController::cloudControlThread, NULL);
}

CloudController *CloudController::current()
{
#if !defined(CLOUDSTORAGEV2)
	return NullCloud::instance();
#endif
	assert(sCurController != NULL);		//assert fail mean cloud not init
	return sCurController;
}

void CloudController::resetCloudStatus(int cloudType)
{
	if(getController(cloudType) == current())
	{
		getController(cloudType)->resetStatus();
	}
}

void CloudController::block()
{
#if defined(CLOUDSTORAGEV2)
	sBlockCount.ref();
    DEBUG("Block cloud start ...");
    pthread_rwlock_wrlock(&sBlockLock);	/* wait all rdlock release */
    DEBUG("Block cloud end ...");
	pthread_rwlock_unlock(&sBlockLock);	
#endif
}

void CloudController::unblock()
{
#if defined(CLOUDSTORAGEV2)
	assert(sBlockCount.value() > 0);
	sBlockCount.deref();
#endif
}

bool CloudController::isBlocked()
{
	return sBlockCount.value() > 0;
}

void *CloudController::cloudControlThread(void *)
{
	prctl(PR_SET_NAME, (unsigned long)"cloudcontrol", 0, 0, 0);
	CloudController* controller;
	
	while(1)
	{
		controller = getControllerFromSystemParam();
		if(controller == sCurController)
		{
			sleep(1);
			continue;
		}

		DEBUG("Cloud type changed! ...");

		std::swap(sCurController, controller);
		if (sCurController == NULL)
		{
			DEBUG("sCurController is null!");
		}
        if (controller == NULL)
        {
			DEBUG("controller is null!");
		}
		
		if(controller != NULL && controller != NullCloud::instance())
		{
			DEBUG("Stop current cloud ...");
			controller->stop();
			DEBUG("Cloud stopped ...");
		}

		if(sCurController != NULL && sCurController != NullCloud::instance())
			sCurController->start();
		sleep(3);
	}
	return NULL;
}

CloudController *CloudController::getControllerFromSystemParam()
{
    const IpcSysJsonPara::NewCloudStorage_t* pstNewCloudStorage = NULL;
	GetStructPtrM(pstNewCloudStorage, IpcSysJsonPara::NewCloudStorage_t, IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW);

	if(pstNewCloudStorage->CloudEnable == 0)
	{
		return NullCloud::instance();
	}
	
	return getController(pstNewCloudStorage->CloudType);
}

CloudController *CloudController::getController(int cloudType)
{
	switch(cloudType)
	{
	#if defined(SUPPORT_DROPBOX)
		case 0:
		{
			return DropboxController::instance();
		}
	#endif
	#if defined(SUPPORT_GOOGLEDRIVE)
		case 1:
		{
			return GDriveController::instance();
		}
	#endif
		default:
		{
			return NullCloud::instance();
		}
	}
}

CloudController::CloudController()
	: mImageThreadID(NULL), mVideoThreadID(NULL), mUploadStatus(CLOUD_VIDEO_NONE)
{
	resetStatus();
}

int CloudController::parseChannelFromFilename(const char* filename, size_t filenameLen)
{
    if(strncmp(filename, "CH", strlen("CH")) == 0 && filenameLen > 3 && isdigit(filename[2]) && isdigit(filename[3]))
	{
		return (filename[2] - '0') * 10 + (filename[3] - '0') - 1;
	}
	DEBUG("filename is not a channel name(%s)", filename);
	return -1;
}

std::string CloudController::getRootDir() const
{
	return CLOUD_ROOT;
}

std::string CloudController::getUploadDir(int ch, FILE_TYPE_E type) const
{
    const IpcSysJsonPara::NewCloudStorage_t* pstNewCloudStorage = NULL;
	GetStructPtrM(pstNewCloudStorage, IpcSysJsonPara::NewCloudStorage_t, IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW);
	const char* channelDir = pstNewCloudStorage->DriveName[ch];

    DateTime_t stDateTime = SysTimeManage::GetSysTime();
	RS_S8 date[12] = {0};
	rs_sprintf_s(date, sizeof(date), "%04d%02d%02d", stDateTime.year, stDateTime.month, stDateTime.day);
	
	const char* fileTypeDir = (type == FILE_PICTURE)? "/picture/" : "/video/";

	if ('/' == channelDir[0] && '\0' != channelDir[1])
	{
		return getRootDir().append(date).append(channelDir).append(fileTypeDir);
	}
	else if ('\0' != channelDir[0])
	{
		return getRootDir().append(date).append("/").append(channelDir).append(fileTypeDir);
	}
	else
	{
		return getRootDir().append(date).append(fileTypeDir);
	}
}

bool CloudController::checkOverwriteChange()
{
	int lastValue = mOverwriteDays;
    const IpcSysJsonPara::NewCloudStorage_t* pstNewCloudStorage = NULL;
	GetStructPtrM(pstNewCloudStorage, IpcSysJsonPara::NewCloudStorage_t, IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW);
	mOverwriteDays = getOverwriteDaysByIndex(pstNewCloudStorage->CloudOverWrite);
	return lastValue != mOverwriteDays;
}

void CloudController::notifyCloudFull()
{
    if (mIsNotified)
    {
        return;
    }

#ifdef _SUPPORT_EMAIL_
    const IpcSysJsonPara::NewEmailParam_t *pstEmail = NULL;
    GetStructPtrM(pstEmail, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
    if (pstEmail->EmailSwitch == 1)
    {
        DEBUG("Send email because of %s cloud full", getCloudTypeName());

        EmailManage::EmailData_S stEmailData{};
        stEmailData.AddNetInfoText();

        DateTime_t stDateTime = SysTimeManage::GetSysTime();
        char s8Text[128]{};
        rs_sprintf_s(s8Text, sizeof(s8Text),
                     "<p>%s Storage Full:<br/>1. %s %04d/%02d/%02d %02d:%02d:%02d</p>",
                     getCloudTypeName(), getCloudTypeName(),
                     stDateTime.year, stDateTime.month, stDateTime.day,
                     stDateTime.hour, stDateTime.minute, stDateTime.second);
        stEmailData.AddText(s8Text);

        EmailManage::Instance()->SendEmail(stEmailData);
    }
#endif

    mIsNotified = true;
}

void CloudController::checkOverwrite()
{
	if(checkOverwriteChange() || !aboutToFull())
	{
		mIsNotified = false;
	}
	
	
	if(mOverwriteDays == OVERWRITE_OFF)
	{
		if(aboutToFull())
		{
			notifyCloudFull();
		}

		return;
	}

	
	if((aboutToFull() && !mIsNotified) || mStatus == RS_CLOUD_FULL)
	{
		if(!removeOldFiles())
		{
			notifyCloudFull();
		}
	}
}

RS_CLOUD_STATUS_E CloudController::status() const
{
	return mStatus;
}

void CloudController::setStatus(RS_CLOUD_STATUS_E status)
{
	if(status == RS_CLOUD_UNACTIVATED)
	{
		resetStatus();
	}
	else
	{
		mStatus = status;
	}
}

bool CloudController::aboutToFull() const
{
	return mTotalBytes > 0 &&
			mUsedBytes + CLOUD_MIN_FREE_SPACE >= mTotalBytes;
}

int CloudController::getOverwriteDaysByIndex(int index)
{
	const int OVERWRITE_DAYS[] = {
		7,									   //size
		OVERWRITE_AUTO, 1, 3, 7, 14, 30, 90};  //days[1..size]
		
	if(index <= 0 || index > OVERWRITE_DAYS[0])
	{
		return OVERWRITE_OFF;
	}
	
	return OVERWRITE_DAYS[index];
}

int CloudController::genActivateMessage(char *data, int dataLen)
{
	return genActivateMessageImpl(data, dataLen)? CLOUD_ACTIVE_SUCCESS :
												  CLOUD_ACTIVE_FAILED;
}

void CloudController::start()
{
	assert(this != NullCloud::instance());
	startImpl();
	mImageThreadID = new pthread_t;
	if (CreateThread(imageUploadThreadEntry, this, mImageThreadID) < 0)
	{
		DEBUG("create image upload thread failed");
	}
	/* createBindedThread(this, &CloudController::imageUploadThread,
					   NULLARG, mImageThreadID, PTHREAD_CREATE_JOINABLE); */
#if defined(_SUPPORT_VIDEO_UPLOAD_)
	mVideoThreadID = new pthread_t;
	/* createBindedThread(this, &CloudController::videoUploadThread,
					   NULLARG, mVideoThreadID, PTHREAD_CREATE_JOINABLE); */
	if (CreateThread(videoUploadThreadEntry, this, mVideoThreadID) < 0)
	{
		DEBUG("create video upload thread failed");
	}
#endif
}

void CloudController::stop()
{
	assert(this != NullCloud::instance());
	stopImpl();
	if(mImageThreadID)
	{
		pthread_join(*mImageThreadID, NULL);
		delete mImageThreadID;
		mImageThreadID = NULL;
	}
#if defined(_SUPPORT_VIDEO_UPLOAD_)
	if(mVideoThreadID)
	{
		pthread_join(*mVideoThreadID, NULL);
		delete mVideoThreadID;
		mVideoThreadID = NULL;
	}
#endif
	resetStatus();
}

void *CloudController::imageUploadThreadEntry(void *arg)
{
	prctl(PR_SET_NAME, (unsigned long)"cloudimage", 0,0,0);
	if (arg != NULL)
	{
		((CloudController *)arg)->imageUploadThread();
	}
	return NULL;
}

void *CloudController::videoUploadThreadEntry(void *arg)
{
    prctl(PR_SET_NAME, (unsigned long)"CldUpld", 0,0,0);
	if (arg != NULL)
	{
		((CloudController *)arg)->videoUploadThread();
	}
	return NULL;
}

void CloudController::imageUploadThread()
{
	while(isActive())
	{
		pthread_rwlock_rdlock(&sBlockLock);
		if(!checkUploadEnable())
		{
			pthread_rwlock_unlock(&sBlockLock);
			mSleep(5000);
			continue;
		}

		bool hasImage = processImageUpload();

		pthread_rwlock_unlock(&sBlockLock);
		mSleep(hasImage? 2000 : 5000);
	}

	DEBUG("Image upload thread stop ...");
}

void CloudController::videoUploadThread()
{
	mSleep(1000);
	while(isActive())
	{
		if(!checkSystemStatus())
		{
			DEBUG("\033[1m\033[31;43m<%s>(%d)  -------videoUploadThread-isBlocked-------  \033[0m\n", __func__, __LINE__);
			mSleep(5000);
			continue;
		}

		pthread_rwlock_rdlock(&sBlockLock);
		std::list<std::string> videoFiles;
		if(isBlocked() || !listVideoFiles(videoFiles) || videoFiles.empty())
		{
			mUploadStatus = CLOUD_VIDEO_NONE;
			pthread_rwlock_unlock(&sBlockLock);
			mSleep(5000);
			continue;
		}

		
		videoFiles.sort(sortFileNameWithoutPrefix);
		char filePath[128];
		while (videoFiles.size() > MAX_CLOUD_VIDEO_NUM)
		{
			rs_sprintf_s(filePath, sizeof(filePath), "%s/%s", CLOUD_STORAGE_VIDEO_PATH, videoFiles.front().c_str());
			remove(filePath);
			DEBUG("remove file %s ...", filePath);
			videoFiles.pop_front();
		}
		pthread_rwlock_unlock(&sBlockLock);

		if(!checkUploadEnable())
		{
			mSleep(5000);
			continue;
		}

		for (std::list<std::string>::const_iterator itr = videoFiles.begin();
			 itr != videoFiles.end(); ++itr)
		{
			pthread_rwlock_rdlock(&sBlockLock);
			if (isBlocked() || !canUpload())
			{
				pthread_rwlock_unlock(&sBlockLock);
				break;
			}
			mUploadStatus = CLOUD_VIDEO_UPLOADING;
			rs_sprintf_s(filePath, sizeof(filePath), "%s/%s", CLOUD_STORAGE_VIDEO_PATH, itr->c_str());
			putFileToCloud(FILE_VIDEO, *itr, filePath);
			pthread_rwlock_unlock(&sBlockLock);
			mSleep(50);
		}
		mSleep(2000);
	}	// while(1)
	
	std::list<std::string> videoFiles;
	char filePath[128];
	if(!listVideoFiles(videoFiles) || videoFiles.empty())
	{
		mUploadStatus = CLOUD_VIDEO_NONE;
	}
	else
	{
		while(videoFiles.size() > 0)
		{
			rs_sprintf_s(filePath, sizeof(filePath), "%s/%s", CLOUD_STORAGE_VIDEO_PATH, videoFiles.front().c_str());
			remove(filePath);
			DEBUG("remove file %s ...", filePath);
			videoFiles.pop_front();
		}
		mUploadStatus = CLOUD_VIDEO_NONE;
		DEBUG("clean up the path before Video upload thread stop");
	}
		
	DEBUG("Video upload thread stop ...");
}

void CloudController::resetStatus()
{
	mOverwriteDays = OVERWRITE_OFF;
	mStatus = RS_CLOUD_UNACTIVATED;
	mUsedBytes = 0;
	mTotalBytes = 0;
	mIsNotified = false;
}

bool CloudController::processImageUpload()
{
	DIR* dir = opendir(CLOUD_STORAGE_PIC_PATH);
	if(dir == NULL)
	{
		perror("Opendir CLOUD_STORAGE_PIC_PATH failed!");
		return false;
	}

	RS_S32 channel = 0;
	RS_S8 filePath[128];
	struct dirent *dirEntry = NULL;
	const char* fileSuffixes[] = {".jpg", NULL};
	bool hasFile = false;
	while ((dirEntry = readdir(dir)) != NULL)
    {
		if(!checkFileSuffix(dirEntry->d_name, fileSuffixes) ||
		   (channel = parseChannelFromFilename(dirEntry->d_name, strlen(dirEntry->d_name))) < 0)
		{
			continue;
		}

		hasFile = true;
		rs_sprintf_s(filePath, sizeof(filePath), "%s/%s", CLOUD_STORAGE_PIC_PATH, dirEntry->d_name);
		if(putFileToCloud(FILE_PICTURE, dirEntry->d_name, filePath))
		{
			break;
		}
    }
	closedir(dir);
	return hasFile;
}

bool CloudController::putFileToCloud(FILE_TYPE_E type, const std::string &filename,
									 const char *path)
{
	
	struct stat fileStat;
	if (stat(path, &fileStat) != 0)
	{
		perror("cloud file stat");
		return false;
	}
	
	if(fileStat.st_size <= 0)
	{
		DEBUG("file is empty: %s ...", path);
	}
	else
	{
		uploadFile(type, filename, path, fileStat.st_size);
	}
	
#if defined(SWANN)
	if (remove(path))
#else
	//if (canUpload() && remove(path))
	if (canUpload())
#endif
	{
		if(remove(path))
		{
			DEBUG("remove %s fail ...", path);
		}
		else
		{
			DEBUG("remove %s success ...", path);
		}
	}

	return true;
}

bool CloudController::checkUploadEnable()
{
	if(!checkSystemStatus())
	{
		setStatus(RS_CLOUD_DISABLED);
		return false;
	}

	return checkUploadEnableImpl();
}

bool CloudController::checkSystemStatus()
{
	if(isBlocked())
	{
		return false;
	}
	return true;
}

bool CloudController::listVideoFiles(std::list<std::string> &files)
{
	if (access(CLOUD_STORAGE_VIDEO_PATH, F_OK) == -1)
	{
		MakeDirectory(CLOUD_STORAGE_VIDEO_PATH);
	}

	DIR* dir = opendir(CLOUD_STORAGE_VIDEO_PATH);
	struct dirent *dirEntry = NULL;

	if(dir == NULL)
	{
		return false;
	}
		
	const char* fileSuffixes[] = {"_cloud.avi", "_cloud.mp4", "_cloud.avf", NULL};

	char filePath[128];
	while ((dirEntry = readdir(dir)) != NULL)
	{
		if (!checkFileSuffix(dirEntry->d_name, fileSuffixes))
		{
			continue;
		}

		//get channel
		int chn = parseChannelFromFilename(dirEntry->d_name,strlen(dirEntry->d_name));
		
		if(chn < 0 || chn > MAX_CHN_NUM)
		{
			DEBUG("Invalid filename: %s ...", dirEntry->d_name);
			rs_sprintf_s(filePath, sizeof(filePath), "%s/%s", CLOUD_STORAGE_VIDEO_PATH, dirEntry->d_name);
			remove(filePath);
			continue;
		}
		files.push_back(dirEntry->d_name);
	}
	closedir(dir);
	return true;
}

void CloudController::genRootDir()
{
	char tdevtype[256] = {0};
    const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
	GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
	rs_strncpy_s(tdevtype, sizeof(tdevtype), pstKeyParam->DeviceType, sizeof(pstKeyParam->DeviceType));
	StripInvalidchar(tdevtype, sizeof(tdevtype)); 

	rs_sprintf_s(CLOUD_ROOT, sizeof(CLOUD_ROOT), "/%s-%02X-%02X-%02X-%02X-%02X-%02X/", tdevtype, \
                        			(pstKeyParam->MacAddr[0] & 0xFF), (pstKeyParam->MacAddr[1] & 0xFF), \
                        			(pstKeyParam->MacAddr[2] & 0xFF), (pstKeyParam->MacAddr[3] & 0xFF), \
                        			(pstKeyParam->MacAddr[4] & 0xFF), (pstKeyParam->MacAddr[5] & 0xFF));
}
