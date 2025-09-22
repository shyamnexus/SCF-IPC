#include "gdrivecontroller.h"
#include <time.h>

#include <boost/format.hpp>
#include <rapidjson/writer.h>

#include "commondebug.h"
#include "createthreadex.h"
#include "getfuncswitch.h"
#include "rsparammanger.h"

GDriveController* GDriveController::sInstance = NULL;
static const char* CLIENT_ID =
        "938336409286-883q63o1a252dpab9oovtmg22euot5l1.apps.googleusercontent.com";
static const char* CLIENT_SECRET =
        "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";
static const char* EMAIL_CONTENT_FORMAT =
		"<html><body>"
		"<p>Your activation code is: <b>%2%</b></p>"
		"<p>Click the following link to enter your code:<br/>"
		"<a href=\"%1%\">%1%</a></body></html></p>";
enum { MAX_AUTH_QUERY_SEC = 300 };

GDriveController::GDriveController()
	: mClient(CLIENT_ID, CLIENT_SECRET)
	, mTokenGuard(mClient), mTokenHunter(mClient, mTokenGuard)
	, mDirTree(mClient), mLastDeleteFileTime(0)
{
}

bool GDriveController::canUpload() const
{
	return CloudController::canUpload();
}

void GDriveController::startImpl()
{
	mClient.setRefreshToken(RSParamManger::paramPtr()->NewCloudStorage.GDriveRefreshToken);
	mTokenGuard.setEnable(true);
	mTokenGuard.refreshAccessToken();

	setStatus(mClient.isActivated()? RS_CLOUD_ACTIVATED :
									 RS_CLOUD_UNACTIVATED);
	mLastDeleteFileTime = 0;
}

void GDriveController::stopImpl()
{
	mTokenGuard.setEnable(false);
	mDirTree.clearCache();
}

void GDriveController::uploadFile(FILE_TYPE_E type, const std::string &filename,
								  const char *path, int fileSize)
{
	(void)fileSize;

	int ch = parseChannelFromFilename(filename.c_str(), filename.size());
	
	std::string id = mDirTree.syncDir(ch, type, getUploadDir(ch, type));
	if(id.empty())
		return;
	
	if(splitedUpload(filename, path, id) != DriveClient::FILE_NOT_FOUND)
		return;
	
	id = mDirTree.recreateDir(ch, type, getUploadDir(ch, type));
	if(id.empty())
		return;
	
	splitedUpload(filename, path, id);
}

bool GDriveController::checkUploadEnableImpl()
{
	//check tokens
	if(!mClient.isAccessTokenValid())
	{
		mTokenGuard.refreshAccessToken();
	}

	if(!mClient.isActivated())
	{
		setStatus(RS_CLOUD_UNACTIVATED);
		return false;
	}
	
	if(status() == RS_CLOUD_FULL)	
		sleep(3);

	if(!refreshStorageSpace())
	{
		setStatus(RS_CLOUD_NET_BLOCKED);
		return false;
	}

	checkOverwrite();

	return canUpload();
}

bool GDriveController::genActivateMessageImpl(char *data, int dataLen)
{
	GDrive::OAuthInfo authInfo;
	if(mClient.startAuth(authInfo) != DriveClient::SUCCESS)
		return false;

	rapidjson::StringBuffer json;
	rapidjson::Writer<rapidjson::StringBuffer> writer(json);
	writer.StartObject();
	writer.Key("url");
	writer.String(authInfo.url.c_str());
	writer.Key("code");
	writer.String(authInfo.code.c_str());
	writer.EndObject();

	if((int)json.GetSize() >= dataLen)
		return false;

	rs_strcpy_s(data, dataLen, json.GetString());
	mTokenHunter.start(MAX_AUTH_QUERY_SEC);
	return true;
}


bool GDriveController::removeOldFiles()
{
	GDrive::LockGuard<GDrive::Mutex> _guard(mRemoveFileMutex);
	const int REMOVE_QUERY_LIMIT = 300;
	
	if(!checkRemoveInterval())
		return true;
	
	std::string rootDirId;
	if(!queryIdOfDir(mClient, getRootDir(), rootDirId))
		return true;
	if(rootDirId.empty())
		return false;
	
	GDrive::ListFileOption queryOption;
	queryOption.limit = REMOVE_QUERY_LIMIT;
	queryOption.orderRule = "createdTime";
	queryOption.queryRule =
			boost::str(boost::format("'%1%' in parents and name contains '20'")
					   % rootDirId);
	std::list<GDrive::FileMeta> fileList;
	if(mClient.queryFileList(fileList, queryOption) != DriveClient::SUCCESS)
		return true;
	//delete folder
	if(fileList.empty())
		return false;

	DriveClient::ErrorCode code = DriveClient::SUCCESS;
	if(mOverwriteDays == OVERWRITE_AUTO)
	{
		code = removeWholeFolder(fileList.front().id);
	}
	else
	{
		if((int)fileList.size() <= mOverwriteDays)
			return false;
		while((int)fileList.size() > mOverwriteDays)
		{
			code = removeWholeFolder(fileList.front().id);
			if(code == DriveClient::CHILD_NOT_AUTH)
				break;
			fileList.pop_front();
		}
	}

	if(code == DriveClient::CHILD_NOT_AUTH)
		return false;		

	if(code != DriveClient::NET_ERROR)
	{
		struct timespec currentTime;
		clock_gettime(CLOCK_MONOTONIC, &currentTime);
		mLastDeleteFileTime = currentTime.tv_sec;
	}
	return true;
}

const char *GDriveController::getCloudTypeName() const
{
	return "Google Drive";
}

bool GDriveController::refreshStorageSpace()
{
	GDrive::StorageInfo storageInfo;
	if(mClient.queryStorageInfo(storageInfo) != DriveClient::SUCCESS)
		return false;

	mUsedBytes = storageInfo.usedBytes;
	mTotalBytes = storageInfo.totalBytes;

	if(mTotalBytes > 0)
		mUsedBytes = std::min(mUsedBytes, mTotalBytes);

	if(status() == RS_CLOUD_UNACTIVATED || !aboutToFull())
		setStatus(RS_CLOUD_ACTIVATED);

	return true;
}

bool GDriveController::checkRemoveInterval() const
{
	const time_t REMOVE_INTERVAL_SECOND = 300;
	struct timespec currentTime;
	clock_gettime(CLOCK_MONOTONIC, &currentTime);
	if(currentTime.tv_sec - mLastDeleteFileTime < REMOVE_INTERVAL_SECOND)
	{
		DEBUG("remove after %ld sec", REMOVE_INTERVAL_SECOND - (currentTime.tv_sec - mLastDeleteFileTime));
		return false;
	}
	return true;
}

DriveClient::ErrorCode
GDriveController::splitedUpload(const std::string& filename, const char *path,
								const std::string& parentId)
{
	
	GDrive::FileMeta fileMeta;
	fileMeta.name = filename;
	fileMeta.parents.push_back(parentId);
	fileMeta.appProperties["root"] = getRootDir();	
#if defined(ZIP)
	if(fileMeta.name.find(".Qzip") != std::string::npos)
#else
	if(fileMeta.name.find(".avf") != std::string::npos)
#endif
		fileMeta.mimeType = "video/h264";
	
	DriveClient::UploadHandle uh;
	DriveClient::ErrorCode ret = mClient.prepareUpload(uh, fileMeta, path);
	if(ret != DriveClient::SUCCESS)
	{
		DEBUG("upload failed: %s, %d", path, ret);
		return ret;
	}
	
	int failCount = 0;
	const int MAX_FAIL_COUNT = 5;
	while(uh.isActive() && failCount < MAX_FAIL_COUNT)
	{
		if(CloudController::isBlocked())
		{
			failCount = MAX_FAIL_COUNT;
			continue;
		}

		ret = mClient.uploadNextPart(uh, fileMeta);
		if(ret == DriveClient::SUCCESS)
			failCount = 0;
		else
			failCount++;
		
		if(ret == DriveClient::STORAGE_FULL)
			setStatus(RS_CLOUD_FULL);
	}

	if(uh.isFailed() || failCount >= MAX_FAIL_COUNT)
	{
		DEBUG("upload failed: %s", path);
		return DriveClient::NET_ERROR;
	}

	return DriveClient::SUCCESS;
}

DriveClient::ErrorCode
GDriveController::clearFolder(const std::string &parentId)
{
	
	std::list<GDrive::FileMeta> fileList;
	if(!querySubFolders(parentId, fileList))
		return DriveClient::NET_ERROR;
	
	if(fileList.size() <= 1)
	{
		return mClient.deleteFile(parentId);
	}
	else
	{
		DriveClient::ErrorCode ret = mClient.deleteFile(fileList.front().id);
		if(ret != DriveClient::FILE_NOT_FOUND)
			return ret;
		return DriveClient::SUCCESS;
	}
}

DriveClient::ErrorCode GDriveController::removeWholeFolder(const std::string &id)
{
	const int MAX_LOOP_COUNT = 20;
	for(int k=0; k<MAX_LOOP_COUNT; k++)
	{
		std::list<GDrive::FileMeta> fileList;
		if(!querySubFolders(id, fileList))
			return DriveClient::NET_ERROR;

		if(fileList.size() < 5)
		{
			return mClient.deleteFile(id);
		}

		while(!fileList.empty())
		{
			DriveClient::ErrorCode ret = mClient.deleteFile(fileList.front().id);
			if(ret != DriveClient::FILE_NOT_FOUND &&
			   ret != DriveClient::SUCCESS)
				return ret;
			fileList.pop_front();
		}
	}
	return DriveClient::NET_ERROR;
}

bool GDriveController::querySubFolders(const std::string &parentId,
									   std::list<GDrive::FileMeta> &fileList,
									   int limit)
{
	GDrive::ListFileOption queryOption;
	queryOption.limit = limit;
	queryOption.orderRule = "createdTime";
	queryOption.queryRule =
			boost::str(boost::format("'%1%' in parents and mimeType = '"
									 GDRIVE_MIMETYPE_FOLDER"'") % parentId);
	return mClient.queryFileList(fileList, queryOption) == DriveClient::SUCCESS;
}
