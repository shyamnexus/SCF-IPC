#include <sstream>
#include <time.h>
#include "ftpuploader.h"
#include "commonfunc.h"
#include "sdkcp_api.h"
#ifdef _SUPPORT_VIDEO_UPLOAD_
#include "ftpvideocreator.h"
#endif
#include "json_param_manage.h"

struct UploadInfoBase
{
    UploadInfoBase(FtpUploader::UploadTaskType type)
        :  UploadedBytes(0), TType(type)
    {}

    virtual ~UploadInfoBase() {}

    quint64 UploadedBytes;   
    FtpUploader::UploadTaskType TType;
};

struct ComUploadInfo : public UploadInfoBase
{
    ComUploadInfo(char *pData, size_t dataSize)
        : UploadInfoBase(FtpUploader::UTT_Common), pStart(pData), pCurPos(pData),
          PreviousSize(0), DataSize(dataSize), LeftSize(dataSize),
          bGetUploadedSize(false), bGetPreviousSize(false)
    {}

    char *pStart;
    char *pCurPos;
    size_t PreviousSize;
    size_t DataSize;
    size_t LeftSize;
    bool bGetUploadedSize;
    bool bGetPreviousSize;
};

struct VideoUploadInfo : public UploadInfoBase
{
    VideoUploadInfo(const SGList<rs_buffer::weak_buffer> &frames)
        : UploadInfoBase(FtpUploader::UTT_Video), Frames(frames),
          FmIndex(0), DataOffset(0), bFixIFrame(false)
    {}

    SGList<rs_buffer::weak_buffer> Frames;
    rs_buffer::shared_buffer LastFrame;
    int FmIndex;
    size_t DataOffset;
    bool bFixIFrame;
};

static size_t ReadCallback(void *ptr, size_t size, size_t nmemb, void *pData)
{
    size_t max = size * nmemb;
    if(max < 1)
        return 0;

    UploadInfoBase *pBase = static_cast<UploadInfoBase *>(pData);
    if (pBase->TType == FtpUploader::UTT_Video) {
        VideoUploadInfo *pInfo = static_cast<VideoUploadInfo *>(pBase);
        size_t wOffset = 0;
        while (wOffset < max) {
            rs_buffer::shared_buffer &sb = pInfo->LastFrame;
            if (sb.data()) {
                size_t fmSz = ((sb.size() + 7) >> 3) << 3;
                size_t leftSz = fmSz - pInfo->DataOffset;
                size_t writeBytes = max - wOffset;
                if (writeBytes > leftSz)
                    writeBytes = leftSz;

                char *ps = (char *)sb.data() + pInfo->DataOffset;
                char *pt = (char *)sb.data() + sb.size();
                char *pe = ps + writeBytes;
                int cpSize = (pe <= pt ? pe : pt) - ps;
                if (cpSize > 0) 
                {
                    rs_memcpy_s((char *)ptr + wOffset, cpSize, ps, cpSize);
                    wOffset += cpSize;
                }

                size_t padSz = writeBytes - cpSize;
                if (padSz) {
                    rs_memset_s((char *)ptr + wOffset, padSz, 0, padSz);
                    wOffset += padSz;
                }

                pInfo->DataOffset += writeBytes;
                pBase->UploadedBytes += writeBytes;

                if (pInfo->DataOffset >= fmSz) {
                    pInfo->LastFrame = rs_buffer::shared_buffer();
                    pInfo->DataOffset = 0;
                    pInfo->FmIndex++;
                }
            }

            if (pInfo->FmIndex >= pInfo->Frames.size())
                return wOffset;

            if (!pInfo->LastFrame.data()) {
                for (int i = pInfo->FmIndex; i < pInfo->Frames.size(); i++) {
                    pInfo->LastFrame = pInfo->Frames[i];
                    if (!pInfo->LastFrame.data()) {
                        pInfo->bFixIFrame = true;
                        pInfo->FmIndex++;
                        continue;
                    }

                    if (pInfo->bFixIFrame) {
                        RSFrameHead *pHd = (RSFrameHead *)pInfo->LastFrame.data();
                        if (pHd->FrameType == RSIFrame) {
                            pInfo->bFixIFrame = false;
                            break;
                        }
                    } else {
                        break;
                    }
                }
            }

            if (pInfo->bFixIFrame) {
                pInfo->LastFrame = rs_buffer::shared_buffer();
                pInfo->DataOffset = 0;
            }
        }
        return wOffset;
    } 
    else 
    {
        ComUploadInfo *pInfo = static_cast<ComUploadInfo *>(pBase);
        if(pInfo->LeftSize)
        {
            size_t copylen = max;
            if(copylen > pInfo->LeftSize)
                copylen = pInfo->LeftSize;

            rs_memcpy_s(ptr, copylen, pInfo->pCurPos, copylen);
            pInfo->pCurPos += copylen;
            pInfo->LeftSize -= copylen;
            pBase->UploadedBytes += copylen;
            return copylen;
        }
    }

    return 0;
}

/* discard downloaded data */
static size_t WriteCallback(void *, size_t size, size_t nmemb, void *)
{
    return size * nmemb;
}

/* parse headers for Content-Length */
static size_t HeaderParseCallback(void *ptr, size_t size, size_t nmemb, void *pData)
{
    UploadInfoBase *pBase = static_cast<UploadInfoBase *>(pData);
    if (pBase->TType == FtpUploader::UTT_Common) {
        ComUploadInfo *pInfo = static_cast<ComUploadInfo *>(pBase);
        if (pInfo->bGetPreviousSize) {
            const char *pContent = (const char *)ptr;
            if (strncmp(pContent, "Content", 7) == 0) {
                long fileSize = 0;
                if (sscanf(pContent, "Content-Length: %ld\n", &fileSize) > 0)
                    pInfo->PreviousSize = fileSize;

                pInfo->bGetPreviousSize = false;
            }
        } else if (pInfo->bGetUploadedSize) {
            const char *pContent = (const char *)ptr;
            if (strncmp(pContent, "Content", 7) == 0) {
                long fileSize = 0;
                if (sscanf(pContent, "Content-Length: %ld\n", &fileSize) > 0) {
                    size_t uploadedSize = fileSize - pInfo->PreviousSize;
                    pInfo->pCurPos = pInfo->pStart + uploadedSize;
                    pInfo->LeftSize = pInfo->DataSize - uploadedSize;
                }
            }
        }
    }

    return size * nmemb;
}

static int ProgressCallback(void *, double, double, double, double progress)
{
    static double oldProgress = 0;
    static time_t lastTick = 0;
    static int count = 0;

    time_t now = time(NULL);
    if (progress != oldProgress)
    {
        lastTick = now;
        oldProgress = progress;
        count = 0;
        return 0;
    }

    count++;
    if (count > 60)
    {
        time_t sec = labs(now - lastTick);
        if (sec > 50)
        {
            lastTick = now;
            count = 0;
            return -1;
        }
    }

    return 0;
}

FtpUploader *FtpUploader::m_pSelf = NULL;

void FtpUploader::Init(const FtpSet_t &ftpPara, int videoFormat)
{
    if (m_pSelf)
        return;

    m_pSelf = new FtpUploader;
    m_pSelf->setPara(ftpPara, videoFormat);

#if 0//defined(FTP_UPLOAD_MULTIFORMAT)
	if (access(FTP_STORAGE_PATH, F_OK) == -1)
		MakeDirectory(FTP_STORAGE_PATH);
	else
		 Cmder::system("rm " FTP_STORAGE_PATH "/* -rf");
#endif
#ifdef _SUPPORT_VIDEO_UPLOAD_
    FtpVideoCreator::Init(ftpPara.MaxPackInterval * 60);
#endif
}

int FtpUploader::Testing(const std::string &Ip,
                         u_short Port,
                         const std::string &UserName,
                         const std::string &Passwod,
                         const std::string &RootPath,
                         char *pcCertPen,
                         char *pcPrivateKey,
                         char *pcCertPwd,
                         char *pcPrivateKeyPwd,
                         char cEncMode,
                         char ftpType)
{
    CURL *pCurl = curl_easy_init();
    if (!pCurl)
    {
        return CURLE_FAILED_INIT;
	}
	
	int res = -1;
    std::ostringstream path;
    if (Encrypt_Dark == cEncMode || ftpType == TYPE_FTPS)
        path << "ftps://" << Ip << ':' << Port;
    else if(ftpType == TYPE_SFTP)
		path << "sftp://" << Ip << ':' << Port;
    else
        path << "ftp://" << Ip << ':' << Port;

    if (RootPath.empty() || *RootPath.begin() != '/')
        path << '/';

    path << RootPath;
    if (*(path.str().end() - 1) != '/')
        path << '/';

    path << "ftptest.txt";

    std::string userPwd(UserName);
    userPwd += ':' + Passwod;

    curl_easy_setopt(pCurl, CURLOPT_UPLOAD, 1);
    curl_easy_setopt(pCurl, CURLOPT_USERPWD, userPwd.c_str());
    curl_easy_setopt(pCurl, CURLOPT_URL, path.str().c_str());
	curl_easy_setopt(pCurl, CURLOPT_CONNECTTIMEOUT, 5);
    curl_easy_setopt(pCurl, CURLOPT_TIMEOUT, 30);
    curl_easy_setopt(pCurl, CURLOPT_NOSIGNAL, 1);
    curl_easy_setopt(pCurl, CURLOPT_FTP_CREATE_MISSING_DIRS, 1);
    curl_easy_setopt(pCurl, CURLOPT_READFUNCTION, ReadCallback);
    if (Encrypt_Dark == cEncMode)
    {
        if (NULL != pcCertPen)
        {
            char *pctmpCertPen = strdup(pcCertPen);
            FILE *pftmpFile = fopen("/tmp/ftps_upload_test.crt", "w");
            if(NULL == pftmpFile)
            {
				CDEBUG(DBG_COLOR_RED, "fopenfailed: %s", strerror(errno));
				free(pctmpCertPen);
				return res;
            }
            fwrite(pctmpCertPen, strlen(pctmpCertPen), 1, pftmpFile);
            fclose(pftmpFile);
            free(pctmpCertPen);
        }

        if (NULL != pcPrivateKey)
        {
            char *pctmpPrivateKey = strdup(pcPrivateKey);
            FILE *pftmpFile = fopen("/tmp/ftps_upload_test.key", "w");
            if(NULL == pftmpFile)
            {
				CDEBUG(DBG_COLOR_RED, "fopenfailed: %s", strerror(errno));
				free(pctmpPrivateKey);
				return res;
            }
            fwrite(pctmpPrivateKey, strlen(pctmpPrivateKey), 1, pftmpFile);
            fclose(pftmpFile);
            free(pctmpPrivateKey);
        }

        if (NULL != pcCertPwd && NULL != pcPrivateKeyPwd)
        {
            curl_easy_setopt(pCurl, CURLOPT_SSLCERT, "/tmp/ftps_upload_test.crt");
            curl_easy_setopt(pCurl, CURLOPT_SSLCERTPASSWD, pcCertPwd);
            curl_easy_setopt(pCurl, CURLOPT_SSLCERTTYPE, "PEM");
            curl_easy_setopt(pCurl, CURLOPT_SSLKEY, "/tmp/ftps_upload_test.key");
            curl_easy_setopt(pCurl, CURLOPT_SSLKEYPASSWD, pcPrivateKeyPwd);
            curl_easy_setopt(pCurl, CURLOPT_SSLKEYTYPE, "PEM");
            curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYPEER, 0); 
        }
    }
    else if (Encrypt_Laws == cEncMode)
    {
        curl_easy_setopt(pCurl, CURLOPT_USE_SSL, CURLUSESSL_TRY);
        curl_easy_setopt(pCurl, CURLOPT_FTPSSLAUTH, CURLFTPAUTH_SSL);
        curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYPEER, 0); 
    }
    

    std::string msg("This is the FTP test file from your device !");
    ComUploadInfo Info((char *)msg.c_str(), msg.size() + 1);
    curl_easy_setopt(pCurl, CURLOPT_READDATA, &Info);
    res = curl_easy_perform(pCurl);
    curl_easy_cleanup(pCurl);
    return res;
}

std::string FtpUploader::URLStringEscape(std::string urlStr, std::string sourceStr, std::string destStr, int len)
{
    while(std::string::npos != urlStr.find(sourceStr))
    {
        urlStr= urlStr.replace(urlStr.find(sourceStr), len, destStr);
    }
    
    return urlStr;
}

void FtpUploader::addTask(const std::string &filePath, const char *pData,
                          size_t size, bool bAppend, const TaskNotify &endNotify)
{
    if (!m_bEnabled)
        return;

    PictureTask *pTask = new PictureTask;
    pTask->Name = filePath;
    pTask->TaskType = UTT_Common;
    pTask->bAppend = bAppend;
    pTask->EndNotify = endNotify;
    pTask->Data.resize(size);
    rs_memcpy_s(pTask->Data.data(), pTask->Data.size(), pData, size);

    TaskQueue::addTask(pTask);
}

void FtpUploader::addTask(const std::string &filePath, const SnapBuffer &data,
                          bool bAppend, const TaskNotify &endNotify)
{
    if (!m_bEnabled)
        return;

    PictureTask *pTask = new PictureTask;
    pTask->Name = filePath;
    pTask->TaskType = UTT_Common;
    pTask->bAppend = bAppend;
    pTask->EndNotify = endNotify;
    pTask->Data = data;

    TaskQueue::addTask(pTask);
}

void FtpUploader::addVideo(const std::string &filePath, const SGList<rs_buffer::weak_buffer> &wbs,
                           bool bAppend, const TaskNotify &endNotify)
{
    VideoTask *pTask = new VideoTask;
    pTask->Name = filePath;
    pTask->TaskType = UTT_Video;
    pTask->bAppend = bAppend;
    pTask->EndNotify = endNotify;
    pTask->mFrames = wbs;

    TaskQueue::addTask(pTask);
}

FtpUploader::~FtpUploader()
{
    pthread_rwlock_destroy(&mParaLocker);

    if (m_pCurl)
        curl_easy_cleanup(m_pCurl);

    if (NULL != m_pcCertPen)
        free(m_pcCertPen);

    if (NULL != m_pcPrivateKey)
        free(m_pcPrivateKey);

    if (NULL != m_pcCertPwd)
        free(m_pcCertPwd);

    if (NULL != m_pcPrivateKeyPwd)
        free(m_pcPrivateKeyPwd);
}

FtpUploader::FtpUploader()
    : TaskQueue(MAX_CHN_NUM * 2),
      mSpeed(0), m_pCurl(NULL)
{
    m_pcCertPen = NULL;
    m_pcPrivateKey = NULL;
    m_pcCertPwd = NULL;
    m_pcPrivateKeyPwd = NULL;
    m_cEncMode = Encrypt_None;
    pthread_rwlock_init(&mParaLocker, NULL);        
}

void FtpUploader::addTask(AlarmType_E type, int chn)
{
    if (!m_bEnabled)
    {
        return;
	}
	
    PictureTask *pTask = new PictureTask;
    pTask->FileType = type;
    pTask->TaskType = UTT_Common;
    pTask->bAppend = false;
    pTask->Name = fileName(chn);
    SnapManager::GetImage(pTask->Data, chn, mPicRes[chn].w, mPicRes[chn].h, mPicQuality);
    TaskQueue::addTask(pTask);
}

void FtpUploader::addTask(AlarmType_E type, const std::vector<int> chns)
{
    if (!m_bEnabled)
    {
        return;
    }

    for (size_t ti = 0; ti < chns.size(); ti++)
    {
        addTask(type, chns[ti]);
    }
}

void FtpUploader::addTask(AlarmType_E type, const char *pData,
                          size_t size, int chn, const std::string &fName)
{
    if (!m_bEnabled)
        return;

    PictureTask *pTask = new PictureTask;
    pTask->Name = chn >= 0 ? fileName(chn) : fName;
    pTask->FileType = type;
    pTask->TaskType = UTT_Common;
    pTask->bAppend = false;
    pTask->Data.resize(size);
    rs_memcpy_s(pTask->Data.data(), pTask->Data.size(), pData, size);

    TaskQueue::addTask(pTask);
}

static uint64_t us_clock()
{
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);

    return uint64_t(ts.tv_sec) * 1000000 + ts.tv_nsec / 1000;
}

int FtpUploader::processTask(Task *t)
{
    FtpTaskInfo *pTask = static_cast<FtpTaskInfo *>(t);
    
    if (!m_bEnabled)
    {
        return true;
    }

    UploadInfoBase *pInfo = NULL;
    
    if (pTask->TaskType == UTT_Video)
    {
        VideoTask *pVideoTask = static_cast<VideoTask *>(pTask);

        if (pVideoTask->mFrames.isEmpty())
        {
            return UR_NeedFixIFrame;
		}
		
        pInfo = new VideoUploadInfo(pVideoTask->mFrames);
    }
    else
    {
        PictureTask *pPicTask = static_cast<PictureTask *>(pTask);
        
        if (pPicTask->Data.empty())
        {
            return UR_Success;
        }

        pInfo = new ComUploadInfo(pPicTask->Data.data(), pPicTask->Data.size());
    }

    if (m_pCurl)
    {
        curl_easy_setopt(m_pCurl, CURLOPT_READDATA, pInfo);
        curl_easy_setopt(m_pCurl, CURLOPT_HEADERDATA, pInfo);
    }

    int ret = CURLE_ABORTED_BY_CALLBACK;
    int tryCnt = 0;
    bool bGetPreviousSize = pInfo->TType == UTT_Common && pTask->bAppend;

    while (ret == CURLE_ABORTED_BY_CALLBACK)
    {
        pthread_rwlock_rdlock(&mParaLocker);
        std::string userPwd(mUserPasswd);
        std::string path(pTask->TaskType == UTT_Video ? pTask->Name : filePath(pTask->FileType));
        std::string rootPath(mRootPath);
        mUserPasswd.clear();        

        if (!userPwd.empty())
        {
            curlInit();
            
            if (!m_pCurl)
            {
                pthread_rwlock_unlock(&mParaLocker);
                delete pInfo;
                return UR_Failed;
            }

            curl_easy_setopt(m_pCurl, CURLOPT_READDATA, pInfo);
            curl_easy_setopt(m_pCurl, CURLOPT_HEADERDATA, pInfo);
        }
        
        pthread_rwlock_unlock(&mParaLocker);

        if (!userPwd.empty())
        {
            curl_easy_setopt(m_pCurl, CURLOPT_USERPWD, userPwd.c_str());
		}
		
        if (pTask->TaskType == UTT_Video)
        {
            std::string oldRootPath(pTask->Name, 0, rootPath.size());
            
            if (oldRootPath != rootPath)
            {
                break;
            }
        }
        else
        {
            path += '/' + pTask->Name;
        }

		
        std::string newPath = URLStringEscape(path, " ", "%20", 1);

        curl_easy_setopt(m_pCurl, CURLOPT_URL, newPath.c_str());

        if (pInfo->TType == UTT_Common)
        {
            ComUploadInfo *pCInfo = static_cast<ComUploadInfo *>(pInfo);
            
            if (tryCnt > 0 || bGetPreviousSize)
            {
                pCInfo->bGetPreviousSize = bGetPreviousSize;
                pCInfo->bGetUploadedSize = !bGetPreviousSize;

                curl_easy_setopt(m_pCurl, CURLOPT_NOBODY, 1);
                curl_easy_setopt(m_pCurl, CURLOPT_HEADER, 1);

                if (curl_easy_perform(m_pCurl) != CURLE_OK)
                {
                    tryCnt++;
                    
                    if (tryCnt > 10)
                    {
                        break;
					}
					
                    continue;
                }
            }

            pCInfo->bGetUploadedSize = false;
            int Append = pTask->bAppend || (pCInfo->pCurPos != pCInfo->pStart);
            curl_easy_setopt(m_pCurl, CURLOPT_APPEND, Append);
        }
        else
        {
            curl_easy_setopt(m_pCurl, CURLOPT_APPEND, true);
        }

        curl_easy_setopt(m_pCurl, CURLOPT_NOBODY, 0);
        curl_easy_setopt(m_pCurl, CURLOPT_HEADER, 0);

        uint64_t sUsec = us_clock();
        ret = curl_easy_perform(m_pCurl);
        
        if (ret == CURLE_OK)
        {
            updateSpeed(sUsec, pInfo->UploadedBytes);
            pInfo->UploadedBytes = 0;
        }
        else if (ret == CURLE_ABORTED_BY_CALLBACK && pTask->TaskType == UTT_Video)
        {
            break;
        }

        tryCnt++;
    }

    if (pTask->TaskType == UTT_Video)
    {
        VideoUploadInfo *pVInfo = static_cast<VideoUploadInfo *>(pInfo);
        ret = ret != CURLE_OK ? UR_Failed : (pVInfo->bFixIFrame ? UR_NeedFixIFrame
                                                                : UR_Success);
    }
    else
    {
        ret = ret == CURLE_OK ? UR_Success : UR_Failed;
    }

    delete pInfo;

    return ret;
}

void FtpUploader::taskDroped(TaskQueue::Task *t)
{
    if (t->EndNotify)
        t->EndNotify(UR_Droped);
}

void FtpUploader::dateTime(int &year, int &month, int &day, int &hour,
                          int &minute, int &second, useconds_t &usec) const
{
    time_t t;
    tm t_info;
    timeval tval;

    ::time(&t);
    ::localtime_r(&t, &t_info);
    ::gettimeofday(&tval, NULL);

    year = t_info.tm_year + 1900;
    month = t_info.tm_mon + 1;
    day = t_info.tm_mday;
    hour = t_info.tm_hour;
    minute = t_info.tm_min;
    second = t_info.tm_sec;
    usec = tval.tv_usec;
}

void FtpUploader::setPara(const FtpSet_t &ftpPara, int videoFormat)
{
    SetEnabled(ftpPara.EnableFtp);
    //FtpVideoCreator::SetPackageSecs(ftpPara.MaxPackInterval * 60);

    std::string ip = ftpPara.FtpIpAddr;
    quint16 port = ftpPara.FtpPort;
    std::string picPath = fixPath(ftpPara.PicFilePath,ip, port, ftpPara.EncMode, ftpPara.FtpType);

    std::string userPwd(ftpPara.FtpLoginName);
    userPwd += ':' + std::string(ftpPara.FtpLoginPwd);

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        Size_t stSize = GetImageSize((Resolution_E)ftpPara.PicResolution[s32Chn]);
        rs_memcpy_s(&mPicRes[s32Chn], sizeof(mPicRes[s32Chn]), &stSize, sizeof(Size_t));
    }

    mPicQuality = ftpPara.PicQulity;
    if (mPicQuality > 100 || mPicQuality < 10)
        mPicQuality = 75;

    pthread_rwlock_wrlock(&mParaLocker);
    mUserPasswd = userPwd;
    mRootPath = picPath;
	m_cEncMode = ftpPara.EncMode;

    if (NULL != m_pcCertPen)
        free(m_pcCertPen);

    m_pcCertPen = strdup(ftpPara.CertPem);

    if (NULL != m_pcPrivateKey)
        free(m_pcPrivateKey);

    m_pcPrivateKey = strdup(ftpPara.PrivateKey);

    if (NULL != m_pcCertPwd)
        free(m_pcCertPwd);

    m_pcCertPwd = strdup(ftpPara.CertPwd);

    if (NULL != m_pcPrivateKeyPwd)
        free(m_pcPrivateKeyPwd);

    m_pcPrivateKeyPwd = strdup(ftpPara.PrivateKeyPwd);
	
    pthread_rwlock_unlock(&mParaLocker);
}

std::string FtpUploader::fixPath(const std::string &path, const std::string &ip, u_short port, int encMode, int ftpType)
{
    std::ostringstream newPath;
    if (Encrypt_Dark == encMode || ftpType == TYPE_FTPS)
        newPath << "ftps://" << ip << ':' << port;
    else if(ftpType == TYPE_SFTP)
		newPath << "sftp://" << ip << ':' << port;
    else
        newPath << "ftp://" << ip << ':' << port;

    if (path.empty() || *path.begin() != '/')
        newPath << '/';

    newPath << path;
    if (*(newPath.str().end() - 1) != '/')
        newPath << '/';

    return newPath.str();
}

std::string FtpUploader::_videoPath(int chn, unsigned long long typeFlag, bool getFileName) const
{
    if (typeFlag == (unsigned long long)0x0)
        return std::string();

    std::string ts;
    if (typeFlag & ((unsigned long long)0x1 << ALARM_NORMAL_RECORD))
        ts += "Normal_";

    if (typeFlag & ((unsigned long long)0x1 << ALARM_MOTION))
        ts += "Motion_";

    if (typeFlag & ((unsigned long long)0x1 << ALARM_IO))
        ts += "IO_";

    if (typeFlag & ((unsigned long long)0x1 << ALARM_MOTION_PIR))
        ts += "PIR_";

    if (typeFlag & ((unsigned long long)0x1 << ALARM_PEAAREA))
        ts += "Perimteter%20Intrusion_";

    if (typeFlag & ((unsigned long long)0x1 << ALARM_PEALINE))
        ts += "Line%20Crossing_";

    if (typeFlag & ((unsigned long long)0x1 << ALARM_OSC))
        ts += "Object%20Detection_";

    if (typeFlag & ((unsigned long long)0x1 << ALARM_PD))
        ts += "Pedestrian%20&%20Vehicle_";

    if (typeFlag & ((unsigned long long)0x1 << ALARM_FD))
        ts += "Face%20Detection_";

    if (typeFlag & ((unsigned long long)0x1 << ALARM_CC))
        ts += "Cross%20Counting_";

    if (typeFlag & ((unsigned long long)0x1 << ALARM_SOUND_DETECTION))
        ts += "Sound%20Detection_";

    if (typeFlag & ((unsigned long long)0x1 << ALARM_OD))
        ts += "Video%20Tampering_";

    if (typeFlag & ((unsigned long long)0x1 << ALARM_FD_ATRRIBUTE))
        ts += "Face%20Features_";

    if (typeFlag & ((unsigned long long)0x1 << ALARM_FR))
        ts += "Face%20Recognition_";

    if (typeFlag & ((unsigned long long)0x1 << ALARM_CD))
        ts += "Crowd%20Density_";

    if (typeFlag & ((unsigned long long)0x1 << ALARM_QD))
        ts += "Queue%20Length_";

    if (typeFlag & ((unsigned long long)0x1 << ALARM_LPD))
        ts += "License%20Plate_";

    if (typeFlag & ((unsigned long long)0x1 << ALARM_LPR))
        ts += "License%20Plate%20Recognition_";

    if (typeFlag & ((unsigned long long)0x1 << ALARM_RSD))
        ts += "Rare%20Sound_";
	
	if (typeFlag & ((unsigned long long)0x1 << ALARM_INTRUSION))
        ts += "Intrusion_";
	
	if (typeFlag & ((unsigned long long)0x1 << ALARM_REGIONENTRANCE))
        ts += "Region%20Entrance_";

	if (typeFlag & ((unsigned long long)0x1 << ALARM_REGIONEXITING))
        ts += "Region%20Exiting_";
    
    if (typeFlag & ((unsigned long long)0x1 << ALARM_FIREDETECTION))
        ts += "Fire%20Detection_";

    if (typeFlag & ((unsigned long long)0x1 << ALARM_MEASURE))
        ts += "Measurement_";

	if (typeFlag & ((unsigned long long)0x1 << ALARM_COMBINED))
    {
        ts += "Combination_";
    }

    if (typeFlag & ((unsigned long long)0x1 << ALARM_MULTITYPE))
    {
        ts += "Multi%20Type%20Recognition_";
    }

    if (ts[ts.size() - 1] == '_')
        ts.erase(ts.size() - 1);

    char fName[200];
    int y, mt, d, h, mi, s;
    useconds_t us;
    dateTime(y, mt, d, h, mi, s, us);
    
	if(getFileName)	
	{
	    rs_sprintf_s(fName, sizeof(fName), "%04d%02d%02d/%s_%04d%02d%02d_%02d%02d%02d[%s]",
	            		y, mt, d, GetChannelStr(chn).c_str(), y, mt, d, h, mi, s, ts.c_str());

		ts = "Video/";
		ts += fName;
	    return ts;
	}	
	else
	{
         rs_sprintf_s(fName, sizeof(fName), "%04d%02d%02d/%s_%04d%02d%02d_%02d%02d%02d[%s].avf",
                        y, mt, d, GetChannelStr(chn).c_str(), y, mt, d, h, mi, s, ts.c_str());
		
	    return mRootPath + "Video/" + fName;
	}
}

uint FtpUploader::speed()
{
    hl::mutex::scoped_lock lm(mStatLocker);
    return mSpeed;
}

void FtpUploader::updateSpeed(uint64_t startUsecs, uint uploadBytes)
{
    hl::mutex::scoped_lock lm(mStatLocker);

    uint64_t elapsedUsecs = us_clock() - startUsecs;
    
    if (elapsedUsecs > 0)
    {
        mSpeedList.push_back(uploadBytes * (1000000.0 / elapsedUsecs));
        
        if (mSpeedList.size() > 10)
        {
            mSpeedList.pop_front();
		}
		
        uint speeds = 0;

        for (std::list<uint>::iterator it = mSpeedList.begin(); it != mSpeedList.end(); ++it)
        {
        	speeds += *it;
        }

        mSpeed = speeds / mSpeedList.size();
    }
}

std::string FtpUploader::filePath(AlarmType_E type)
{
    std::string picDir("Picture/");
    
    switch (type)
    {
	    case ALARM_MOTION:
	        return mRootPath + picDir + "Motion";
	    case ALARM_IO:
	        return mRootPath + picDir + "IO";
	    case ALARM_MOTION_PIR:
	        return mRootPath + picDir + "PIR";
	    case ALARM_PEAAREA:
	        return mRootPath + picDir + "Perimteter%20Intrusion";
	    case ALARM_PEALINE:
	        return mRootPath + picDir + "Line%20Crossing";
	    case ALARM_OSC:
	        return mRootPath + picDir + "Object%20Detection";
	    case ALARM_PD:
	        return mRootPath + picDir + "Pedestrian%20&%20Vehicle";
        case ALARM_MULTITYPE:
	        return mRootPath + picDir + "Multi%20Type%20Recognition";
	    case ALARM_FD:
	        return mRootPath + picDir + "Face%20Detection";
	    case ALARM_CC:
	        return mRootPath + picDir + "Cross%20Counting";
		case ALARM_SOUND_DETECTION:
	        return mRootPath + picDir + "Sound%20Detection";
		case ALARM_OD:
	        return mRootPath + picDir + "Video%20Tampering";
		case ALARM_FD_ATRRIBUTE:
	        return mRootPath + picDir + "Face%20Features";
	    case ALARM_FR:
	    	return mRootPath + picDir + "Face%20Recognition";
		case ALARM_CD:
	        return mRootPath + picDir + "Crowd%20Density";
	    case ALARM_QD:
	        return mRootPath + picDir + "Queue%20Length";
	    case ALARM_LPD:
	        return mRootPath + picDir + "License%20Plate";
	    case ALARM_LPR:
	        return mRootPath + picDir + "License%20Plate%20Recognition";
	    case ALARM_RSD:
	        return mRootPath + picDir + "Rare%20Sound";
		case ALARM_INTRUSION:
	        return mRootPath + picDir + "Intrusion";
		case ALARM_REGIONENTRANCE:
	        return mRootPath + picDir + "Region%20Entrance";
		case ALARM_REGIONEXITING:
	        return mRootPath + picDir + "Region%20Exiting";
        case ALARM_FIREDETECTION:
	        return mRootPath + picDir + "Fire%20Detection";
        case ALARM_MEASURE:
	        return mRootPath + picDir + "Measurement";
		case ALARM_COMBINED:
	        return mRootPath + picDir + "Combination";
	    default:
	        return mRootPath;
    }

    return mRootPath;
}

std::string FtpUploader::fileName(int chn)
{
    char fName[60];
    int y, mt, d, h, mi, s;
    useconds_t us;
    dateTime(y, mt, d, h, mi, s, us);
    rs_sprintf_s(fName, sizeof(fName), "%04d%02d%02d/%s_%04d%02d%02d_%02d%02d%02d_%06d.jpg",
                                        y, mt, d, GetChannelStr(chn).c_str(), y, mt, d, h, mi, s, us);
    return std::string(fName);
}

int FtpTestResultOfCurl(int curlResult)
{    
    switch (curlResult)
    {
	    case CURLE_OK:
	        curlResult = RSFTP_WRITEFILE_SUCCESS_E;
	        break;
	    case CURLE_COULDNT_RESOLVE_PROXY:
	    case CURLE_COULDNT_RESOLVE_HOST:
	    case CURLE_COULDNT_CONNECT:
	        curlResult = RSFTP_CONNECT_FAILED_E;
	        break;
	    case CURLE_LOGIN_DENIED:
	        curlResult = RSFTP_LOGINED_FAILED_E;
	        break;
	    case CURLE_UPLOAD_FAILED:
	        curlResult = RSFTP_WRITEFILE_FAILED_E;
	        break;
	    default:
	        curlResult = RSFTP_PARAM_ILLEGAL_E;
    }

    return curlResult;
}

void FtpUploader::curlInit()
{
    if(m_pCurl)
        curl_easy_cleanup(m_pCurl);

    m_pCurl = curl_easy_init();
    if (m_pCurl)
    {
        curl_easy_setopt(m_pCurl, CURLOPT_UPLOAD, 1);
        curl_easy_setopt(m_pCurl, CURLOPT_FTP_CREATE_MISSING_DIRS, 1);
        curl_easy_setopt(m_pCurl, CURLOPT_NOSIGNAL, 1);
        curl_easy_setopt(m_pCurl, CURLOPT_HEADERFUNCTION, HeaderParseCallback);
        curl_easy_setopt(m_pCurl, CURLOPT_READFUNCTION, ReadCallback);
        curl_easy_setopt(m_pCurl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(m_pCurl, CURLOPT_NOPROGRESS, 0);
        curl_easy_setopt(m_pCurl, CURLOPT_PROGRESSFUNCTION, ProgressCallback);
		curl_easy_setopt(m_pCurl, CURLOPT_CONNECTTIMEOUT, 5);

#if defined(FTP_USE_SSL_ENCRYPTION)
        if (Encrypt_Dark == m_cEncMode)
        {
            if (NULL != m_pcCertPen)
            {
                FILE *pftmpFile = fopen("/tmp/ftps_upload.crt", "w");
				if(NULL == pftmpFile)
				{
					CDEBUG(DBG_COLOR_RED, "fopenfailed: %s", strerror(errno));
					free(m_pcCertPen);
					return ;
				} 
                fwrite(m_pcCertPen, strlen(m_pcCertPen), 1, pftmpFile);
                fclose(pftmpFile);
                free(m_pcCertPen);
                m_pcCertPen = NULL;
            }

            if (NULL != m_pcPrivateKey)
            {
                FILE *pftmpFile = fopen("/tmp/ftps_upload.key", "w");
                if(NULL == pftmpFile)
				{
					CDEBUG(DBG_COLOR_RED, "fopenfailed: %s", strerror(errno));
					free(m_pcPrivateKey);
					return ;
				}
                fwrite(m_pcPrivateKey, strlen(m_pcPrivateKey), 1, pftmpFile);
                fclose(pftmpFile);
                free(m_pcPrivateKey);
                m_pcPrivateKey = NULL;
            }

            if (NULL != m_pcCertPwd && NULL != m_pcPrivateKeyPwd)
            {
                curl_easy_setopt(m_pCurl, CURLOPT_SSLCERT, "/tmp/ftps_upload.crt");
                curl_easy_setopt(m_pCurl, CURLOPT_SSLCERTPASSWD, m_pcCertPwd);
                curl_easy_setopt(m_pCurl, CURLOPT_SSLCERTTYPE, "PEM");
                curl_easy_setopt(m_pCurl, CURLOPT_SSLKEY, "/tmp/ftps_upload.key");
                curl_easy_setopt(m_pCurl, CURLOPT_SSLKEYPASSWD, m_pcPrivateKeyPwd);
                curl_easy_setopt(m_pCurl, CURLOPT_SSLKEYTYPE, "PEM");
                curl_easy_setopt(m_pCurl, CURLOPT_SSL_VERIFYPEER, 0); 
                free(m_pcCertPwd);
                m_pcCertPwd = NULL;
                free(m_pcPrivateKeyPwd);
                m_pcPrivateKeyPwd = NULL;
            }
        }
        else if (Encrypt_Laws == m_cEncMode)
        {
            curl_easy_setopt(m_pCurl, CURLOPT_USE_SSL, CURLUSESSL_TRY);
            curl_easy_setopt(m_pCurl, CURLOPT_FTPSSLAUTH, CURLFTPAUTH_SSL);
            curl_easy_setopt(m_pCurl, CURLOPT_SSL_VERIFYPEER, 0); 
        }
#endif
        
    }
}

/* parse headers for Content-Length */ 
static size_t getcontentlengthfunc(void *ptr, size_t size, size_t nmemb, void *stream)
{
	int r;
	long len = 0;
 	r = sscanf((char *)ptr, "Content-Length: %ld\n", &len);

	if(r)
		*((long *) stream) = len;
 
	return size * nmemb;
}
 
/* discard downloaded data */ 
static size_t discardfunc(void *ptr, size_t size, size_t nmemb, void *stream)
{
    (void)ptr;
    (void)stream;
    return size * nmemb;
}
 
/* read data to upload */ 
static size_t readfunc(void *ptr, size_t size, size_t nmemb, void *stream)
{
    FILE *f = (FILE *)stream;
    size_t n;
 
    if(ferror(f))
        return CURL_READFUNC_ABORT;
 
    n = fread(ptr, size, nmemb, f) * size;
 
    return n;
}

static int uploadFile(CURL *curlhandle, const char *UserPwd, const char *remotepath,
                  const char *localpath, long timeout, long tries)
{
    FILE *f;
    long uploaded_len = 0;
    CURLcode r = CURLE_GOT_NOTHING;
    int c;
 
    f = fopen(localpath, "rb");
    if(!f) {
        perror(NULL);
        return -1;
    }

    curl_easy_setopt(curlhandle, CURLOPT_UPLOAD, 1L);
    curl_easy_setopt(curlhandle, CURLOPT_USERPWD, UserPwd);
    curl_easy_setopt(curlhandle, CURLOPT_URL, remotepath);
 
    if(timeout)
        curl_easy_setopt(curlhandle, CURLOPT_FTP_RESPONSE_TIMEOUT, timeout);
 
    curl_easy_setopt(curlhandle, CURLOPT_HEADERFUNCTION, getcontentlengthfunc);
    curl_easy_setopt(curlhandle, CURLOPT_HEADERDATA, &uploaded_len);
 
    curl_easy_setopt(curlhandle, CURLOPT_WRITEFUNCTION, discardfunc);
 
    curl_easy_setopt(curlhandle, CURLOPT_READFUNCTION, readfunc);
    curl_easy_setopt(curlhandle, CURLOPT_READDATA, f);
 
    /* disable passive mode */
    //curl_easy_setopt(curlhandle, CURLOPT_FTPPORT, "-");
    curl_easy_setopt(curlhandle, CURLOPT_FTP_CREATE_MISSING_DIRS, 1L);
 
    curl_easy_setopt(curlhandle, CURLOPT_VERBOSE, 1L);
 
    for(c = 0; (r != CURLE_OK) && (c < tries); c++) {
        /* are we resuming? */
        if(c) { /* yes */
            /* determine the length of the file already written */
 
            /*
             * With NOBODY and NOHEADER, libcurl will issue a SIZE
             * command, but the only way to retrieve the result is
             * to parse the returned Content-Length header. Thus,
             * getcontentlengthfunc(). We need discardfunc() above
             * because HEADER will dump the headers to stdout
             * without it.
             */
            curl_easy_setopt(curlhandle, CURLOPT_NOBODY, 1L);
            curl_easy_setopt(curlhandle, CURLOPT_HEADER, 1L);
	  
            r = curl_easy_perform(curlhandle);
            if(r != CURLE_OK)
                continue;
 
            curl_easy_setopt(curlhandle, CURLOPT_NOBODY, 0L);
            curl_easy_setopt(curlhandle, CURLOPT_HEADER, 0L);
 
            fseek(f, uploaded_len, SEEK_SET);
 
            curl_easy_setopt(curlhandle, CURLOPT_APPEND, 1L);
            DEBUG("\033[0;31m =============[%s]<%d> send pic again(%d)===========\033[0;39m\n", __func__,__LINE__, (c+1));
        } else { /* no */
            curl_easy_setopt(curlhandle, CURLOPT_APPEND, 0L);
        }
 
        r = curl_easy_perform(curlhandle);
	}	
		
    fclose(f);
 
    if(r == CURLE_OK|| r==21)//21 quote command reterun error
        return 0;
    else {
        DEBUG("\033[0;31m =============[%s]<%d> upload error===========\033[0;39m\n", __func__,__LINE__);
        fprintf(stderr, "%s\n", curl_easy_strerror(r));
        return -1;
    }
}

RS_S32 FtpUploader::CurlUpLoad(CURL *curlhandle, char *remotepath, char *localpath)
{
	const IpcSysJsonPara::NewFtpParam_t* pstFtp = NULL;
	GetStructPtrM(pstFtp, IpcSysJsonPara::NewFtpParam_t, IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);

	char path[128];
	char userPwd[128];

	//char *ptr=NULL;
	rs_sprintf_s(userPwd,sizeof(userPwd), "%s:%s", pstFtp->FtpLoginName, pstFtp->FtpLoginPwd);
	rs_sprintf_s(path, sizeof(path), "ftp://%s:%d/%s", pstFtp->FtpServer, pstFtp->FtpPort, pstFtp->FilePath);

#if 0
	for(int i=0; i<(int)strlen(localpath); i++)
	{
		if(localpath[i] == '/')
		{
			ptr = localpath + i + 1;
		}
	}
#endif
	
	if(remotepath[0] == '/')
	{
		rs_sprintf_s(path, sizeof(path), "%s/%s", path, remotepath+1);
	}
	else
	{
		rs_sprintf_s(path, sizeof(path), "%s/%s", path, remotepath);
	}

	return uploadFile(curlhandle, userPwd, path, localpath, 12, 5);
}

