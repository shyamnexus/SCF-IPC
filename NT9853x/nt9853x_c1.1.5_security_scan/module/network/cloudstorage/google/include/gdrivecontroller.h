#ifndef _GDRIVECONTROLLER_H_
#define _GDRIVECONTROLLER_H_
#include "cloudcontroller.h"
#include "driveclient.h"
#include "gdrivedircache.h"
#include "gdriveutil.h"

class GDriveController : public CloudController
{
public:
	static GDriveController* instance()
	{
		if(sInstance == NULL)
		{
			sInstance = new GDriveController();
		}
		return sInstance;
	}
	bool canUpload() const;
protected:
	void startImpl();
	void stopImpl();
	void uploadFile(FILE_TYPE_E type, const std::string &filename,
					const char *path, int fileSize);
	bool checkUploadEnableImpl();
	bool genActivateMessageImpl(char *data, int dataLen);
	bool removeOldFiles();
	const char* getCloudTypeName() const;
private:
	bool refreshStorageSpace();
	bool checkRemoveInterval() const;

	DriveClient::ErrorCode splitedUpload(const std::string& filename,
										 const char *path,
										 const std::string& parentId);

	DriveClient::ErrorCode clearFolder(const std::string& parentId);
	DriveClient::ErrorCode removeWholeFolder(const std::string& id);

	bool querySubFolders(const std::string& parentId,
						 std::list<GDrive::FileMeta>& fileList,
						 int limit = 5);

	GDriveController();
	DriveClient mClient;
	GDriveAccessTokenGuard mTokenGuard;
	GDriveTokenHunter mTokenHunter;
	GDriveDirCache mDirTree;
	GDrive::Mutex mRemoveFileMutex;
	time_t mLastDeleteFileTime;

	static GDriveController* sInstance;
};

#endif // _GDRIVECONTROLLER_H_
