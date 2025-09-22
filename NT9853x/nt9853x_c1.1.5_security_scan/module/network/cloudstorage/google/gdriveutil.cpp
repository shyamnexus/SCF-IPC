#include "gdriveutil.h"

#include "cloudcontroller.h"
#include "createthreadex.h"
#include "rsparammanger.h"
#inlcude "rs_securec.h"

typedef GDrive::LockGuard<GDrive::Mutex> MutexLockGuard;

GDriveTokenHunter::GDriveTokenHunter(DriveClient &client,
									 GDriveAccessTokenGuard &tokenGuard)
	: mClient(client), mRemainSec(0), mThreadId(NULL)
	, mTokenGuard(tokenGuard)
{}

GDriveTokenHunter::~GDriveTokenHunter()
{
	assert(false);		//should never be destructed
}

void GDriveTokenHunter::start(int timeout)
{
	MutexLockGuard _lock(mThreadStatusLock);
	mRemainSec = timeout;
	if(mThreadId != NULL)
		return;

	mThreadId = new pthread_t;
	/* if(createBindedThread(std::bind(&GDriveTokenHunter::queryTokenThread, this),
						  NULLARG, mThreadId) != 0) */
	if (CreateDetachedThread(queryTokenThreadEntry, this) < 0)
	{
		DEBUG("create thread failed!\n");
		delete mThreadId;
		mThreadId = NULL;
	}
}

void *GDriveTokenHunter::queryTokenThreadEntry(void *arg)
{
	prctl(PR_SET_NAME, (unsigned long)"querygtoken", 0,0,0);
    if (arg != NULL)
	{
		((GDriveTokenHunter *)arg)->queryTokenThread();
	}
	return NULL;
}

void GDriveTokenHunter::queryTokenThread()
{
	int expireSec;
	bool needExit = false;
	while(!checkThreadNeedExit(needExit))
	{
		if(mClient.queryAuthResult(expireSec) == DriveClient::SUCCESS)
		{
			rs_strncpy_s(RSParamManger::paramPtr()->NewCloudStorage.GDriveRefreshToken, sizeof(RSParamManger::paramPtr()->NewCloudStorage.GDriveRefreshToken), 
					mClient.getRefreshToken().c_str(),
					sizeof(RSParamManger::paramPtr()->NewCloudStorage.GDriveRefreshToken) - 1);
			RSParamManger::self()->writeSetupParamToFlash(RSParamManger::paramPtr());
			mTokenGuard.setRemainTime(expireSec);
			needExit = true;
			CloudController::resetCloudStatus(1);
			continue;
		}
		mRemainSec -= mClient.getPollInterval();
		sleep(mClient.getPollInterval());
	}
}

bool GDriveTokenHunter::checkThreadNeedExit(bool forceExit)
{
	MutexLockGuard _lock(mThreadStatusLock);
	if(forceExit || mRemainSec <= 0)
	{
		delete mThreadId;
		mThreadId = NULL;
		return true;
	}
	return false;
}


GDriveAccessTokenGuard::GDriveAccessTokenGuard(DriveClient &client)
	: mClient(client), mRemainSec(0), mThreadId(NULL), mIsEnable(false)
{
}

GDriveAccessTokenGuard::~GDriveAccessTokenGuard()
{
	assert(false);		//should never be destructed
}

void GDriveAccessTokenGuard::refreshAccessToken()
{
	if(!canRefresh())
		return;

	int expireSec = -1;
	mClient.refreshCurrentToken(expireSec);
	setRemainTime(std::min(expireSec, (int)MAX_REFRESH_PERIOD));
}

void GDriveAccessTokenGuard::setRemainTime(int time)
{
	if(!canRefresh())
		return;

	MutexLockGuard _lock(mThreadStatusLock);
	mRemainSec = time;
	if(mThreadId != NULL)
		return;

	mThreadId = new pthread_t;
	/* if(createBindedThread(std::bind(&GDriveAccessTokenGuard::watchTokenThread, this),
						  NULLARG, mThreadId) != 0) */
	if (CreateDetachedThread(watchTokenThreadEntry, this) < 0)
	{
		DEBUG("create thread failed!\n");
		delete mThreadId;
		mThreadId = NULL;
	}
}

void GDriveAccessTokenGuard::setEnable(bool enable)
{
	mIsEnable = enable;
}

void *GDriveAccessTokenGuard::watchTokenThreadEntry(void *arg)
{
	prctl(PR_SET_NAME, (unsigned long)"gtokenguard", 0,0,0);
	if (arg != NULL)
	{
		((GDriveAccessTokenGuard *)arg)->watchTokenThread();
	}
	return NULL;
}

void GDriveAccessTokenGuard::watchTokenThread()
{
	while(!checkThreadNeedExit())
	{
		if(mRemainSec <= 0)
			refreshAccessToken();
		
		if(mRemainSec > 0)
			mRemainSec -= WATCH_INTERVAL_SEC;
		sleep(WATCH_INTERVAL_SEC);
	}
}

bool GDriveAccessTokenGuard::checkThreadNeedExit()
{
	MutexLockGuard _lock(mThreadStatusLock);
	if(!canRefresh())
	{
		delete mThreadId;
		mThreadId = NULL;
		return true;
	}
	return false;
}

bool GDriveAccessTokenGuard::canRefresh() const
{
	return mIsEnable && mClient.isActivated();
}
