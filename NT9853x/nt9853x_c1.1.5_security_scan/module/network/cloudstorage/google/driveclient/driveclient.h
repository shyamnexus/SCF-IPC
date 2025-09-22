#ifndef _DRIVECLIENT_H_
#define _DRIVECLIENT_H_
#include <cctype>
#include <cstdio>
#include "drivetypes.h"
#include "detail/locks.h"

#define GDRIVE_MIMETYPE_FOLDER "application/vnd.google-apps.folder"


class DriveClient
{
public:
    enum ErrorCode
    {
        SUCCESS = 0,        
        NET_ERROR,          
        PARSE_ERROR,        
        INVALID_TOKEN,      
        OTHER_ERROR,        
        BAD_UPLOAD_HANDLE,  
        FILE_NOT_FOUND,     
        STORAGE_FULL,       
        CHILD_NOT_AUTH      
    };

    class UploadHandle
    {
    public:
        friend class DriveClient;
        UploadHandle(): mFileHandle(NULL), mNextPos(0), mInterrupted(false), mIsFailed(false)
		{}
        ~UploadHandle() { closeFile(); }
        
        bool isActive() const { return mFileHandle != NULL; }
        
        bool isFailed() const { return mIsFailed; }
        
        long getBytesDone() const { return mNextPos; }
    private:
        bool openFile(const char* path);
        void closeFile();
        void setToFailed();
        void reset();
        std::string mUrl;       
        FILE* mFileHandle;
        long mNextPos;
        bool mInterrupted;      
        bool mIsFailed;         
    };

public:
    DriveClient(const char* clientId, const char* clientSecret);
    
    /**
 
 
     * @return SUCCESS, NET_ERROR, PARSE_ERROR
     */
    ErrorCode startAuth(GDrive::OAuthInfo& auth);

    /**
 
 
     * @return SUCCESS, NET_ERROR, PARSE_ERROR
     */
    ErrorCode queryAuthResult(int& expireInSecond);

    /**
 
 
     * @return SUCCESS, NET_ERROR, PARSE_ERROR INVALID_TOKEN
     */
    ErrorCode refreshCurrentToken(int& expireInSecond);

     
    ErrorCode revokeToken();
    
    /**
 
 
     * @return SUCCESS, NET_ERROR, PARSE_ERROR, INVALID_TOKEN
     */
    ErrorCode queryStorageInfo(GDrive::StorageInfo& storageInfo);

    
    /**
      */
    ErrorCode createFile(GDrive::FileMeta& file);

    /**
      */
    ErrorCode createFolder(GDrive::FileMeta& folder)
    {
        folder.mimeType = GDRIVE_MIMETYPE_FOLDER;
        return createFile(folder);
    }

    /**
 
 
     */
    ErrorCode deleteFile(const std::string &fileId);

    /**
 
 
 
     */
    ErrorCode queryFileList(std::list<GDrive::FileMeta>& fileList,
                            const GDrive::ListFileOption& queryOption
                            = GDrive::ListFileOption());
    
    /**
      */
    ErrorCode importFile(GDrive::FileMeta& fileMeta, const char* localPath);

    /**
      */
    ErrorCode prepareUpload(UploadHandle& uhdl, const GDrive::FileMeta& fileMeta,
                            const char *localPath);

    /**
 
 
 
     */
    ErrorCode uploadNextPart(UploadHandle& uhdl, GDrive::FileMeta& fileMeta);

    
     
    int getPollInterval() const { return mQueryIntervalSec; }

     
    void setRefreshToken(const std::string& token);

     
    std::string getRefreshToken() const { return mRefreshToken; }

     
    std::string getAccessToken() const { return mAccessToken; }

     
    bool isActivated() const { return !mRefreshToken.empty(); }

     
    bool isAccessTokenValid() const { return !mAccessToken.empty(); }

private:
    ErrorCode handleAPIError(int code);

    const std::string mClientId;
    const std::string mClientSecret;
    std::string mDeviceCode;        
    std::string mAccessToken;
    std::string mRefreshToken;      
    int mQueryIntervalSec;
    GDrive::RwLock mAccessTokenLock;  
                                      
    GDrive::RwLock mRefreshTokenLock;
    GDrive::Mutex mAuthMutex;
};

#endif // _DRIVECLIENT_H_
