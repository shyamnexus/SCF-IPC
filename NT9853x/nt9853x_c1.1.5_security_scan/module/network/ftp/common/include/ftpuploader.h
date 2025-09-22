#ifndef FTPUPLOADER_H
#define FTPUPLOADER_H

#include <sglist.h>
#include <hl/mutex.h>
#include <curl/curl.h>
#include <rs_buffer/rs_buffer.h>
#include "taskqueue.h"
#include "snapmanager.h"
#include "bitoperation.h"

#define FTP_STORAGE_PATH  "/log/0/ftpapp"

struct UPLOAD_VIDEO_INFO_S
{
	std::string uploadPath;
	std::string localPath;
};

 
typedef struct _ftpSet_t
{
    RS_U32 SendFileSize;  
    RS_U32 FtpPort;
    RS_S8 FtpLoginName[64];
    RS_S8 FtpLoginPwd[64];
    RS_S8 PicFilePath[96];
    RS_S8 FtpIpAddr[64];
    RS_S8 EnableFtp;
    RS_S8 EncMode;
    RS_S8 Reserved[6];
    RS_S8 CertPem[1024 * 4];    // cert pem
    RS_S8 CertPwd[64];          
    RS_S8 PrivateKey[1024 * 4]; // private key
    RS_S8 PrivateKeyPwd[64];    
    RS_U8 PicResolution[MAX_CHN_NUM];
    RS_U8 PicQulity;
    RS_U8 VideoStreamType;
    RS_U8 EnNormalVideo;
    RS_U8 MaxPackInterval; /* unit: min */
    RS_S8 Reserved2[3];
    RS_S8 VideoFilePath[96];
    RS_U8 NormalVideoSwitch[BITS_TO_BYTES(MAX_CHN_NUM)];
    RS_U8 VideoBKFormat;
    RS_U8 FtpType;
    RS_S8 Reserved3[6];
}FtpSet_t;

typedef enum _ftp_encryption_mode_ {
    Encrypt_None,
    Encrypt_Laws,
    Encrypt_Dark
} FtpEnctyptionMode_E;

typedef enum 
{
	RSFTP_PARAM_ILLEGAL_E     = -6,      
	RSFTP_CONNECT_FAILED_E    = -5,      
	RSFTP_LOGINED_FAILED_E    = -4,      
	RSFTP_WRITEFILE_FAILED_E  = -3,      
	RSFTP_CREATDIR_FAILED_E   = -2,      
	RSFTP_FTPCLOSE_FAILED_E   = -1,      
    RSFTP_WRITEFILE_SUCCESS_E =  0      
}RSFTP_FTP_WRITEFILE_RETURN_E;

class FtpUploader : public TaskQueue
{
public:
    enum UploadTaskType {
        UTT_Common,
        UTT_Video
    };

    enum UploadResult {
        UR_Failed,
        UR_Success,
        UR_NeedFixIFrame,
        UR_Droped,
        UR_Max
    };

    enum FtpType_E {
        TYPE_FTP = 0,
        TYPE_FTPS,
        TYPE_SFTP,
    };

    static FtpUploader *self() { return m_pSelf; }

    static void Init(const FtpSet_t &ftpPara, int videoFormat);

     
    static int Testing(const std::string &Ip,
                       u_short Port,
                       const std::string &UserName,
                       const std::string &Passwod,
                       const std::string &RootPath,
                       char *pcCertPen,
                       char *pcPrivateKey,
                       char *pcCertPwd,
                       char *pcPrivateKeyPwd,
                       char cEncMode,
                       char ftpType);

	static std::string URLStringEscape(std::string urlStr, std::string sourceStr, std::string destStr, int len);

    static void Upload(AlarmType_E type, const std::vector<int> chns)
    { if (m_pSelf) m_pSelf->addTask(type, chns); }

    /*
 
     */
    static void Upload(AlarmType_E type, const char *pData,
                       size_t size, int chn = -1)
    { if (m_pSelf) m_pSelf->addTask(type, pData, size, chn, std::string()); }

    static void Upload(AlarmType_E type, const char *pData,
                       size_t size, const std::string &fName)
    { if (m_pSelf) m_pSelf->addTask(type, pData, size, -1, fName); }
    /*
 
 
     */
    static void Upload(const std::string &filePath, const char *pData, size_t size,
                       bool bAppend = false, const TaskNotify &endNotify = TaskNotify())
    { if (m_pSelf) m_pSelf->addTask(filePath, pData, size, bAppend, endNotify); }
    /*
 
 
     */
    static void Upload(const std::string &filePath, const SnapBuffer &data,
                       bool bAppend = false, const TaskNotify &endNotify = TaskNotify())
    { if (m_pSelf) m_pSelf->addTask(filePath, data, bAppend, endNotify); }

    static void UploadVideo(const std::string &filePath, const SGList<rs_buffer::weak_buffer> &wbs,
                            bool bAppend, const TaskNotify &endNotify = TaskNotify())
    { if (m_pSelf) m_pSelf->addVideo(filePath, wbs, bAppend, endNotify); }

	static RS_S32 CurlUpLoad(CURL *curlhandle, char *remotepath, char *localpath);

    static void SetParam(const FtpSet_t &ftpPara, int videoFormat)
    { if (m_pSelf) m_pSelf->setPara(ftpPara, videoFormat); }

    static void SetEnabled(bool yes)
    { if (m_pSelf) m_pSelf->m_bEnabled = yes; }

    static std::string videoPath(int chn, unsigned long long typeFlag)
    { return m_pSelf->_videoPath(chn, typeFlag, false); }

    static uint Speed()
    { if (m_pSelf) return m_pSelf->speed(); return 0; }

    static bool IsEnabled()
    { if (m_pSelf) return m_pSelf->m_bEnabled; return false; }

    virtual ~FtpUploader();

private:
    struct FtpTaskInfo : public Task {
        std::string Name;
        UploadTaskType TaskType;
        AlarmType_E FileType;
        bool bAppend;
    };

    struct PictureTask : public FtpTaskInfo {
        SnapBuffer Data;
    };

    struct VideoTask : public FtpTaskInfo {
        SGList<rs_buffer::weak_buffer> mFrames;
    };

    FtpUploader();

    int processTask(Task *t);
    void taskDroped(Task *t);
    const char *threadName() const { return "FtpUploader"; }

    void addTask(AlarmType_E type, int chn);
    void addTask(AlarmType_E type, const std::vector<int> chns);
    void addTask(AlarmType_E type, const char *pData,
                 size_t size, int chn, const std::string &fName);
    void addTask(const std::string &filePath, const char *pData, size_t size,
                 bool bAppend, const TaskNotify &endNotify);
    void addTask(const std::string &filePath, const SnapBuffer &data,
                 bool bAppend, const TaskNotify &endNotify);
    void addVideo(const std::string &filePath, const SGList<rs_buffer::weak_buffer> &wbs,
                  bool bAppend, const TaskNotify &endNotify);
    void dateTime(int &year, int &month, int &day, int &hour, int &minute,
                  int &second, useconds_t &usec) const;
    void setPara(const FtpSet_t &ftpPara, int videoFormat);
    std::string fixPath(const std::string &path, const std::string &ip, u_short port, int encMode, int ftpType);
    std::string filePath(AlarmType_E type);
    std::string fileName(int chn = -1);
    std::string _videoPath(int chn, unsigned long long typeFlag, bool getFileName=false) const;

    uint speed();
    void updateSpeed(uint64_t startUsecs, uint uploadBytes);
    void curlInit();


    pthread_rwlock_t mParaLocker;
    std::string mUserPasswd;
    std::string mRootPath;
    std::list<uint> mSpeedList;
    Size_t mPicRes[MAX_CHN_NUM];
    uint mSpeed;
    hl::mutex mStatLocker;
    CURL *m_pCurl;
    char *m_pcCertPen;
    char *m_pcPrivateKey;
    char *m_pcCertPwd;
    char *m_pcPrivateKeyPwd;
    char m_cEncMode;
    quint8 mPicQuality;
    bool m_bEnabled;

    static FtpUploader *m_pSelf;
};

int FtpTestResultOfCurl(int curlResult);

#endif // FTPUPLOADER_H
