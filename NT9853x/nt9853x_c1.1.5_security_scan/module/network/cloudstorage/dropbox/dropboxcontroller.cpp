#include "dropboxcontroller.h"
#include "cloudcontroller.h"
#include <stdio.h>

#include <boost/format.hpp>

#include "commonfunc.h"
#include "dropbox.h"
#include "commondebug.h"
#include "rs_securec.h"
#include "json_param_manage.h"

#define URL_CONTENT "<html><body><a href=\"%1%\">%1%</a></body></html>"
DropboxController* DropboxController::sInstance = NULL;

class DropboxUploadSession
{
public:
    DropboxUploadSession(FILE_TYPE_E fileType)
		: mFileType(fileType), mLocalPath(NULL),
          mFileBuffer(NULL)
	{
	}

    ~DropboxUploadSession()
    {
        if(mFileBuffer)
        {
            delete [] mFileBuffer;
            mFileBuffer = NULL;
        }
    }

    void setFile(const RS_S8* path, RS_S32 fileSize, const std::string& remotePath)
	{
		mLocalPath = path;
		mFileSize = fileSize;
        mRemotePath = remotePath;
	}

	int upload()
	{
        assert(mLocalPath != NULL && !mRemotePath.empty() && mFileSize > 0);

        if (RS_CLOUD_NET_BLOCKED == CloudController::current()->getStatus())
            return RS_HTTP_TIME_OUT;
		FILE* fp = fopen(mLocalPath, "r");
		if (NULL == fp)
		{
			DEBUG("fopen file %s failed ...", mLocalPath);
			return -1;
		}
		
		if(mFileBuffer == NULL)
		{
			mFileBuffer = new RS_S8[MAX_UPLOAD_SIZE];
			if (NULL == mFileBuffer)
			{
				fclose(fp);
				return -1;
			}
		}
		
		
		int ret;
		if (mFileSize > MAX_UPLOAD_SIZE)
		{
			ret = splitedUpload(fp);
		}
		else
		{
			ret = singleUpload(fp);
		}
		fclose(fp);
		return ret;
	}

private:
	int splitedUpload(FILE* fp)
	{
		RS_S32 remain = mFileSize;
		UPLOAD_TYPE_E curUploadType = UPLOAD_START;
		UPLOAD_TYPE_E nextUploadType = UPLOAD_START;
		size_t offset = 0;
		size_t readLen;
		int ret = RS_HTTP_SUCCESS;
		int chunkSize = MAX_UPLOAD_SIZE / 2;
		while(curUploadType != UPLOAD_FINISH)
		{
			if(CloudController::isBlocked())
			{
				DEBUG("\033[1m\033[36;40m<%s>(%d)  ------------------stopupload----------  \033[0m\n", __func__, __LINE__);
				return RS_HTTP_TIME_OUT;
			}
			curUploadType = nextUploadType;
			if(curUploadType == UPLOAD_FINISH)
			{
				readLen = 0;
			}
			else
			{
				rs_memset_s(mFileBuffer, MAX_UPLOAD_SIZE, 0, MAX_UPLOAD_SIZE);
				readLen = remain > (size_t)MAX_UPLOAD_SIZE ? (size_t)MAX_UPLOAD_SIZE : remain;
				ret = fread(mFileBuffer, readLen, 1, fp);
				if (errno == EINTR)
				{
					DEBUG("read interrupted ...");
					mSleep(500);
					continue;
				}
				else if(ret != 1)
				{
					DEBUG("read failed ...");
					return -1;
				}
			}

			DEBUG("\033[1m\033[36;40m<%s>(%d) mFileSize:%d offset:%d,readLen:%d,curUploadType:%d,chunkSize:%d  \033[0m\n", __func__, __LINE__,mFileSize,offset,readLen,curUploadType,chunkSize);
			ret = uploadDataWithDynamicChunk(offset, readLen, curUploadType, chunkSize);
			if (RS_HTTP_SUCCESS != ret)
			{
				DEBUG("upload fail(%d)[step=%d]: %s ...",
								ret, curUploadType, mLocalPath);
				break;
			}

			remain -= readLen;
			offset += readLen;
			nextUploadType = (remain > 0)? UPLOAD_APPEND : UPLOAD_FINISH;
		}
		return ret;
	}

	int singleUpload(FILE* fp)
	{
        size_t readLen = mFileSize > (size_t)MAX_UPLOAD_SIZE ? (size_t)MAX_UPLOAD_SIZE : mFileSize;
		rs_memset_s(mFileBuffer, MAX_UPLOAD_SIZE, 0, MAX_UPLOAD_SIZE);
        if (fread(mFileBuffer, readLen, 1, fp) != 1)
		{
			DEBUG("read failed ...");
			return -1;
		}

		return uploadData(0, readLen, UPLOAD_DEFAULT);
	}

	int uploadData(int fileOffset, int dataSize, UPLOAD_TYPE_E uploadType)
	{
		int ret = RS_HTTP_SUCCESS;
		for(int retryTimes = 0; retryTimes < MAX_RETRY_TIMES; retryTimes++)
		{
			ret = CDropbox::Instance()->UploadFiles(mFileBuffer, dataSize, fileOffset,
							  uploadType, mRemotePath.c_str(), mFileType);

			if (RS_HTTP_TIME_OUT != ret)
				return ret;

			DEBUG("upload timeout(retry %d): %s ...",
							retryTimes, mLocalPath);
			mSleep(1000);
		}
		return ret;
	}

	int uploadDataWithDynamicChunk(int fileOffset, int dataSize,
								   UPLOAD_TYPE_E uploadType, int& chunkSize)
	{
		if(uploadType == UPLOAD_FINISH)
			return uploadData(fileOffset, dataSize, uploadType);
		int ret = RS_HTTP_SUCCESS;
		
		assert(chunkSize > 0);
		int dataOffset = 0;
		while(dataOffset < dataSize)
		{
			for(int retryTimes = 0; retryTimes < MAX_RETRY_TIMES*2; retryTimes++)
			{
				ret = CDropbox::Instance()->UploadFiles(mFileBuffer + dataOffset,\
										std::min(chunkSize, dataSize - dataOffset),\
                                        fileOffset + dataOffset,\
                                        uploadType, mRemotePath.c_str(), mFileType);
				if(RS_HTTP_TIME_OUT != ret)
					break;
				
				chunkSize = std::max(1, chunkSize / 2);
				DEBUG("upload timeout(retry %d): %s ...",
								retryTimes, mLocalPath);
				mSleep(1000);
			}

			if(RS_HTTP_SUCCESS != ret)
				return ret;

			dataOffset += chunkSize;
			
			chunkSize = std::min((int)MAX_UPLOAD_SIZE, chunkSize + 64*1024);
			
			if(uploadType == UPLOAD_START)
				uploadType = UPLOAD_APPEND;
		}
		return ret;
	}
	#if defined(__PLATFORM_MTK_SSC335X__)
	enum {MAX_RETRY_TIMES = 5, MAX_UPLOAD_SIZE = 128*1024};
	#else
	enum {MAX_RETRY_TIMES = 5, MAX_UPLOAD_SIZE = 1024*1024};
	#endif
	FILE_TYPE_E mFileType;
	const RS_S8* mLocalPath;
	RS_S8* mFileBuffer;
	std::string mRemotePath;
	RS_S32 mFileSize;
};

DropboxController::DropboxController()
{
	const IpcSysJsonPara::NewCloudStorage_t* pstNewCloudStorage = NULL;
	GetStructPtrM(pstNewCloudStorage, IpcSysJsonPara::NewCloudStorage_t, IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW);
	if(strlen(pstNewCloudStorage->DropboxRefreshToken))
	{
		CDropbox::Instance()->setAppKeySecretAndRefreshToken(pstNewCloudStorage->AppKey, \
													pstNewCloudStorage->AppSecret, \
													pstNewCloudStorage->DropboxRefreshToken);
		CDropbox::Instance()->timeToRefreshAccToken(3);
	}
	else
	{
		CDropbox::Instance()->setAccessToken(pstNewCloudStorage->Dropboxtoken);
	}

	for(int i = 0; i<FILE_BUTT; i++)
	{
		mSession[i] = NULL;
	}
}

DropboxController::~DropboxController()
{
    for(int i = 0; i<FILE_BUTT; i++)
    {
        if(mSession[i])
        {
            delete mSession[i];
            mSession[i] = NULL;
        }
    }
}

bool DropboxController::canUpload() const
{
	return CloudController::canUpload();
}

void DropboxController::uploadFile(FILE_TYPE_E type, const std::string &filename,
								   const char *path, int fileSize)
{
	int ch = parseChannelFromFilename(filename.c_str(), filename.size());
	if(mSession[type] == NULL)
	{
		mSession[type] = new DropboxUploadSession(type);
		if(mSession[type] == NULL)
			return;
	}

	mSession[type]->setFile(path, fileSize, getUploadDir(ch, type).append(filename));
	mSession[type]->upload();
}

bool DropboxController::checkUploadEnableImpl()
{
	refreshCloud();
	return canUpload();
}

bool DropboxController::genActivateMessageImpl(char *data, int dataLen)
{
	return (CDropbox::Instance()->GetAuthRrl(data, dataLen) == 0);
}

void DropboxController::refreshCloud()
{
	RS_S32 ret = CDropbox::Instance()->GetCapacity(mUsedBytes, mTotalBytes);
	if (RS_HTTP_INVALID_TOKEN == ret || -1 == ret)
	{
		setStatus(RS_CLOUD_UNACTIVATED);
		return;
	}

	if (ret != RS_HTTP_SUCCESS)
	{
		setStatus(RS_CLOUD_NET_BLOCKED);
		return;
	}

	if (aboutToFull())
		setStatus(RS_CLOUD_FULL);
	else
		setStatus(RS_CLOUD_ACTIVATED);

	checkOverwrite();
}

bool DropboxController::removeFolder(const char *path)
{
	std::vector<CLOUD_FILE_INFO_S> files;
	int ret = CDropbox::Instance()->GetFileInfo(path, RS_FALSE, files);
	if(ret != RS_HTTP_SUCCESS)
		return false;
	for(int i=0; i<(int)files.size(); i++)
	{
		CDropbox::Instance()->DeleteFiles(files[i].absFileName);
	}
	CDropbox::Instance()->DeleteFiles(path);
	return true;
}

static bool CloudDateSortRule(CLOUD_FILE_INFO_S a, CLOUD_FILE_INFO_S b)
{
	
	return a.time < b.time;		
}

bool DropboxController::removeOldFiles()
{
	 
	std::vector<CLOUD_FILE_INFO_S> files;
	int ret = CDropbox::Instance()->GetFileInfo(getRootDir().c_str(), RS_FALSE, files);
	if (ret != RS_HTTP_SUCCESS && ret != RS_HTTP_CONFLICT)
	{
		return true;
	}

	if (files.empty())
		return false;
	 
	std::sort(files.begin(), files.end(), CloudDateSortRule);
#if 0
	for (RS_U32 i = 0 ; i < files.size(); i++)
	{
		DEBUG("\033[0;31m [%s][%d] i=%d  is folder(%d), name=%s time=%lld path=%s \033[0;39m \n", __func__, __LINE__,i,
			files[i].isFolder,files[i].FileName, files[i].time, files[i].absFileName);
	}
#endif
	 
	if(mOverwriteDays == OVERWRITE_AUTO)
	{
		RS_S64 used = 0;
		RS_S64 total = 0;
		removeFolder(files[0].absFileName);
		CDropbox::Instance()->GetCapacity(used, total);
		if (total > 0 && CLOUD_MIN_FREE_SPACE + used >= total)
		{
			 
			if (1 == files.size())
				return false;
		}
		return true;
	}

	if (mOverwriteDays < (RS_S32)files.size())
	{
		RS_S32 removeCount = files.size() - mOverwriteDays;
		for (int i = 0; i < removeCount; i++)
		{
			removeFolder(files[i].absFileName);
		}
	}
	else
	{
		RS_S64 used = 0;
		RS_S64 total = 0;
		CDropbox::Instance()->GetCapacity(used, total);
		if (total > 0 && CLOUD_MIN_FREE_SPACE + used >= total)
		{
			return false;
		}
	}
	return true;
}

const char *DropboxController::getCloudTypeName() const
{
	return "Dropbox";
}

void DropboxController::startImpl()
{
	CDropbox::Instance()->SetInitState(RS_TRUE);
	CDropbox::Instance()->timeToRefreshAccToken(3);
}

void DropboxController::stopImpl()
{
	CDropbox::Instance()->SetInitState(RS_FALSE);
}
