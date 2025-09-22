#ifndef _GDRIVEUTIL_H_
#define _GDRIVEUTIL_H_
#include <pthread.h>
#include "driveclient.h"


class GDriveAccessTokenGuard
{
public:
	GDriveAccessTokenGuard(DriveClient& client);
	~GDriveAccessTokenGuard();
	void refreshAccessToken();		
	void setRemainTime(int time);
	void setEnable(bool enable);
private:
	void watchTokenThread();
	bool checkThreadNeedExit();
	bool canRefresh() const;

	enum
	{
		WATCH_INTERVAL_SEC = 5,
		MAX_REFRESH_PERIOD = 1000
	};
	DriveClient& mClient;
	int mRemainSec;
	pthread_t* mThreadId;
	GDrive::Mutex mThreadStatusLock;
	bool mIsEnable;
};


class GDriveTokenHunter
{
public:
	GDriveTokenHunter(DriveClient& client, GDriveAccessTokenGuard& tokenGuard);
	~GDriveTokenHunter();
	void start(int timeout);
private:
	void queryTokenThread();
	bool checkThreadNeedExit(bool forceExit);

	DriveClient& mClient;
	int mRemainSec;
	pthread_t* mThreadId;		
	GDrive::Mutex mThreadStatusLock;
	GDriveAccessTokenGuard& mTokenGuard;
};

#endif // _GDRIVEUTIL_H_
