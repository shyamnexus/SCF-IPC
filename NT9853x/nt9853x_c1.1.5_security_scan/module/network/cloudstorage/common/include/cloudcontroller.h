#ifndef _CLOUDCONTROLLER_H_
#define _CLOUDCONTROLLER_H_
#include <list>
#include <pthread.h>
#include <string>

#include "cloudcommondefine.h"
#include "commontype.h"
#include "sgatomic.h"



class CloudController
{
public:
	
	bool isActive() const;

	RS_CLOUD_STATUS_E getStatus() const { return mStatus; }
	RS_UPLOAD_STATUS_E getUploadStatus() const { return mUploadStatus; }
	RS_S64 getUsedBytes()  const { return mUsedBytes; }
	RS_S64 getTotalBytes() const { return mTotalBytes; }

	void resetDailyOverwriteNotify();

	
	virtual bool canUpload() const = 0;

	static int initCloudControl(); 
	
	static CloudController* current();

	/**
 	 * @return CLOUD_ACTIVE_STATE_E
	 */
	static int activateForRemote(char* data, int dataLen, int cloudType = 0)
	{ return getController(cloudType)->genActivateMessage(data, dataLen); }

	
	static void resetCloudStatus(int cloudType = 0);

	
	static void block();
	
	static void unblock();
	
	static bool isBlocked();
	void setStatus(RS_CLOUD_STATUS_E status);

protected:
	CloudController();
	virtual ~CloudController() {}
protected:		
	int parseChannelFromFilename(const char* filename, size_t filenameLen);
	std::string getRootDir() const;		
	std::string getUploadDir(int ch, FILE_TYPE_E type) const;	
	void checkOverwrite();				
	RS_CLOUD_STATUS_E status() const;
	bool aboutToFull() const;
protected:
	virtual void startImpl() = 0;
	virtual void stopImpl() = 0;
	
	virtual void uploadFile(FILE_TYPE_E type, const std::string& filename,
							 const char* path, int fileSize) = 0;
	
	virtual bool checkUploadEnableImpl() = 0;
	
	virtual bool genActivateMessageImpl(char *data, int dataLen) = 0;
	
	virtual bool removeOldFiles() = 0;
	
	virtual const char* getCloudTypeName() const = 0;
    
	virtual void updateToken() {}
protected:
	enum {OVERWRITE_AUTO = 0, OVERWRITE_OFF = -1};	
	int mOverwriteDays;
	long long mUsedBytes;		
	long long mTotalBytes;		
private:
	int getOverwriteDaysByIndex(int index);
	int genActivateMessage(char* data, int dataLen);

	void start();
	void stop();
	static void *imageUploadThreadEntry(void *arg);
	static void *videoUploadThreadEntry(void *arg);
	void imageUploadThread();
	void videoUploadThread();
	void resetStatus();

	bool checkOverwriteChange();  
	void notifyCloudFull();

	bool processImageUpload();
	bool putFileToCloud(FILE_TYPE_E type, const std::string& filename,
						const char* path);

	bool checkUploadEnable();
	bool checkSystemStatus();
	bool listVideoFiles(std::list<std::string>& list);

	static void genRootDir();
	static void* cloudControlThread(void*);
	static CloudController* getControllerFromSystemParam();
	static CloudController* getController(int cloudType);
	static CloudController* sCurController;
	static SGAtomicInt sBlockCount;				
	static pthread_rwlock_t sBlockLock;	

	RS_CLOUD_STATUS_E mStatus;
	bool mIsNotified;
	RS_UPLOAD_STATUS_E mUploadStatus;
	pthread_t* mImageThreadID;		
	pthread_t* mVideoThreadID;
};

#endif // _CLOUDCONTROLLER_H_
