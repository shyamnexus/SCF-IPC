#include "driveclient.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <iostream>

#include "detail/driveapihandlers.h"

const char* GDrive::ID_ROOTDIR = "root";

#ifdef _MSC_VER
#pragma warning(disable:4996)       //unsecure function warn
#endif

#define DRIVE_LOG(data,...)\
    do{\
        printf("[DriveAPI]<%s>: " data "\n", __FUNCTION__, ##__VA_ARGS__);\
    }while(0)

typedef GDrive::LockGuard<GDrive::ReadLock> ReadLockGuard;
typedef GDrive::LockGuard<GDrive::WriteLock> WriteLockGuard;
typedef GDrive::LockGuard<GDrive::Mutex> MutexLockGuard;

///////////////////////////////////////////////////////////////////////////////
//DriveClient::UploadHandle
bool DriveClient::UploadHandle::openFile(const char *path)
{
    closeFile();
    mFileHandle = fopen(path, "rb");
    return mFileHandle != NULL;
}

void DriveClient::UploadHandle::closeFile()
{
    if(mFileHandle == NULL)
        return;

    fclose(mFileHandle);
    mFileHandle = NULL;
}

void DriveClient::UploadHandle::setToFailed()
{
    closeFile();
    mIsFailed = true;
}

void DriveClient::UploadHandle::reset()
{
    closeFile();
    mIsFailed = false;
    std::string().swap(mUrl);
    mNextPos = 0;
    mInterrupted = false;
}

///////////////////////////////////////////////////////////////////////////////
//DriveClient
DriveClient::DriveClient(const char *clientId, const char *clientSecret)
    : mClientId(clientId)
    , mClientSecret(clientSecret)
    , mQueryIntervalSec(10)
{
}

DriveClient::ErrorCode DriveClient::startAuth(GDrive::OAuthInfo &auth)
{
    MutexLockGuard _lockAuth(mAuthMutex);
    GDrive::RequestAuthHandler handler(auth, mDeviceCode, mQueryIntervalSec);
    handler.setClientId(mClientId);
    handler.perform();

    DRIVE_LOG("#Response Code: %d\n", handler.getHttpCode());
    return handleAPIError(handler.getStatus());
}

DriveClient::ErrorCode DriveClient::queryAuthResult(int& expireInSecond)
{
    WriteLockGuard _lockRefreshWri(mRefreshTokenLock.toWriteLock());
    WriteLockGuard _lockAccessWri(mAccessTokenLock.toWriteLock());
    GDrive::QueryAuthHandler handler(mRefreshToken,
                                     mAccessToken, expireInSecond);
    handler.setClientInfo(mClientId, mClientSecret, mDeviceCode);
    handler.perform();

    DRIVE_LOG("Response Code: %d\n", handler.getHttpCode());
    return handleAPIError(handler.getStatus());
}

DriveClient::ErrorCode DriveClient::refreshCurrentToken(int& expireInSecond)
{
    WriteLockGuard _lockAccessWri(mAccessTokenLock.toWriteLock());
    ReadLockGuard  _lockRefreshRead(mRefreshTokenLock.toReadLock());
    GDrive::RenewAccessTokenHandler handler(mAccessToken, expireInSecond);
    handler.setClientAndToken(mClientId, mClientSecret, mRefreshToken);
    handler.perform();

    DRIVE_LOG("Response Code: %d\n", handler.getHttpCode());
    return handleAPIError(handler.getStatus());
}

DriveClient::ErrorCode DriveClient::queryStorageInfo(GDrive::StorageInfo &storageInfo)
{
    ReadLockGuard _lockAccessRead(mAccessTokenLock.toReadLock());
    GDrive::QueryStorageInfoHandler handler(storageInfo);
    handler.setAccessToken(mAccessToken);
    handler.perform();

    return handleAPIError(handler.getStatus());
}

DriveClient::ErrorCode DriveClient::createFile(GDrive::FileMeta &file)
{
    ReadLockGuard _lockAccessRead(mAccessTokenLock.toReadLock());
    GDrive::CreateFileHandler handler(file);
    handler.setAccessToken(mAccessToken);
    handler.perform();

    DRIVE_LOG("Response Code: %d\n", handler.getHttpCode());
    return handleAPIError(handler.getStatus());
}

DriveClient::ErrorCode DriveClient::deleteFile(const std::string& fileId)
{
	DEBUG("Delete '%s'\n", fileId.c_str());
    ReadLockGuard _lockAccessRead(mAccessTokenLock.toReadLock());
    GDrive::DeleteFileHandler handler(fileId);
    handler.setAccessToken(mAccessToken);
    handler.perform();

    DRIVE_LOG("Response Code: %d\n", handler.getHttpCode());
    return handleAPIError(handler.getStatus());
}

DriveClient::ErrorCode DriveClient::queryFileList(std::list<GDrive::FileMeta> &fileList,
                                                  const GDrive::ListFileOption &queryOption)
{
    ReadLockGuard _lockAccessRead(mAccessTokenLock.toReadLock());
    GDrive::QueryFileHandler handler(fileList);
    handler.setAccessToken(mAccessToken);
    handler.setQueryOption(queryOption);
    handler.perform();

    DRIVE_LOG("Response Code: %d\n", handler.getHttpCode());
    return handleAPIError(handler.getStatus());
}

DriveClient::ErrorCode DriveClient::importFile(GDrive::FileMeta &fileMeta,
                                               const char *localPath)
{
    ReadLockGuard _lockAccessRead(mAccessTokenLock.toReadLock());
    GDrive::MultiPartUploadHandler handler(fileMeta);
    handler.setAccessToken(mAccessToken);
    if(!handler.loadFileToPostField(localPath))
    {
        DRIVE_LOG("Load %s failed, code: %d\n", localPath, handler.getStatus());
        return OTHER_ERROR;
    }
    handler.perform();

    DRIVE_LOG("Response Code: %d\n", handler.getHttpCode());
    return handleAPIError(handler.getStatus());
}

DriveClient::ErrorCode DriveClient::prepareUpload(DriveClient::UploadHandle &uhdl,
                                                  const GDrive::FileMeta &fileMeta,
                                                  const char* localPath)
{
    ReadLockGuard _lockAccessRead(mAccessTokenLock.toReadLock());
    uhdl.reset();
    if(!uhdl.openFile(localPath))
        return OTHER_ERROR;

    GDrive::UploadRequestHandler handler(uhdl.mUrl);
    handler.setAccessToken(mAccessToken);
    handler.setFileMeta(fileMeta);
    handler.perform();

    if(handler.getStatus() != GDrive::SUCCESS)
        uhdl.closeFile();
    else
        DRIVE_LOG("URI: %s\n", uhdl.mUrl.c_str());
    return handleAPIError(handler.getStatus());
}

DriveClient::ErrorCode DriveClient::uploadNextPart(DriveClient::UploadHandle &uhdl,
                                                   GDrive::FileMeta &fileMeta)
{
    ReadLockGuard _lockAccessRead(mAccessTokenLock.toReadLock());
    if(!uhdl.isActive())
        return BAD_UPLOAD_HANDLE;
    GDrive::UploadSessionHandler handler(fileMeta, uhdl.mNextPos);
    handler.setUploadUri(uhdl.mUrl);
    if(uhdl.mInterrupted)
    {
        if(!handler.preparePerform(mAccessToken) ||
           !handler.perform())
            return handleAPIError(handler.getStatus());

        uhdl.mInterrupted = false;
    }

    handler.setFileHandle(uhdl.mFileHandle);
    if(!handler.preparePerform(mAccessToken) ||
       !handler.perform())
    {
        
        if(handler.isUploadFailed())
            uhdl.setToFailed();
        else
            uhdl.mInterrupted = true;
        return handleAPIError(handler.getStatus());
    }

    if(handler.isUploadCompleted())    //upload completed
        uhdl.closeFile();

    return SUCCESS;
}

void DriveClient::setRefreshToken(const std::string &token)
{
    WriteLockGuard _lockRefreshWri(mRefreshTokenLock.toWriteLock());
    mRefreshToken = token;
}

DriveClient::ErrorCode DriveClient::handleAPIError(int code)
{
    switch(code)
    {
    case GDrive::INVALID_ACCESS_TOKEN:
        std::string().swap(mAccessToken);   
        return INVALID_TOKEN;

    case GDrive::INVALID_REFRESH_TOKEN:
        std::string().swap(mRefreshToken);
        return INVALID_TOKEN;

    case GDrive::SUCCESS:
        return SUCCESS;
    case GDrive::NET_ERROR:
        return NET_ERROR;
    case GDrive::PARSE_ERROR:
        return PARSE_ERROR;
    case GDrive::FILE_NOT_FOUND:
        return FILE_NOT_FOUND;
    case GDrive::STORAGE_FULL:
        return STORAGE_FULL;
    case GDrive::CHILD_NOT_AUTH:
        return CHILD_NOT_AUTH;
    default:
        break;
    }
    return DriveClient::OTHER_ERROR;
}
