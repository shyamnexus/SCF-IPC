/*!
 * \file    dropbox.h
 * \brief   upload locale file to the dropbox.
 * \author  13054641
 * \version 1.0
 * \date    2017/03/15
*/


#ifndef __DROPBOX_H__
#define __DROPBOX_H__
#include <stddef.h>
#include <vector>
#include "cloudcommondefine.h"
#include "commontype.h"
#include "timerpool.h"

#define BUFF_SIZE	(512 * 4)

struct MemoryStruct {
  RS_S8 *memory;
  size_t size;
};

struct CloudSpaceInfo {
	RS_S64 s64Used;
	RS_S64 s64Total;
};

typedef struct _CLOUD_FILE_INFO_S_
{
	bool isFolder;
	RS_S16 chnID;
	RS_S8  FileName[64];
	RS_S8  absFileName[128];	/* ��������·�����ļ��� */
	RS_S32 fileSize;			/* �ļ��Ĵ�С */
	RS_S64 time;				/* ���ļ����ϻ�ȡ��ʱ��,��180101063059��ʾ18-01-01 06:30:59 */
}CLOUD_FILE_INFO_S;

enum HTTP_RET_CODE_E{
	RS_HTTP_TIME_OUT        = 0,	 // TIME OUT
	RS_HTTP_SUCCESS 		= 200,	 // SUCCESS
	RS_HTTP_TOKEN_MALFORMED = 400, 	 // Error in call to API function "files/upload": The given OAuth 2 access token is malformed
	RS_HTTP_INVALID_TOKEN   = 401,	 // invalid access token
	RS_HTTP_CONFLICT		= 409,	 // conflict
	RS_HTTP_UNKNOW_ERR		= 1000   // UNKNOW ERR
};

typedef enum _UPLOAD_ACTION_TYPE_E{
	UPLOAD_DEFAULT,	/* upload whole file at one time */
	UPLOAD_START,
	UPLOAD_APPEND,
	UPLOAD_FINISH
}UPLOAD_TYPE_E;

class CDropbox
{
private:
	CDropbox();
	~CDropbox();
	RS_S32 ParseFileInfo(MemoryStruct userp, std::vector<CLOUD_FILE_INFO_S> &astCloudFileInfo);
	static CDropbox *m_pInstance;
    RS_S8 m_aSessionId[FILE_BUTT][256];
    pthread_mutex_t m_mtCtl;
    timer_id m_rfTmId;

	unsigned int sendDataToDropboxServer(std::string srMtd, std::string &srUrl,
        struct curl_slist *pstHd, const char *pcDt, unsigned int uiSz,
        std::string *psrRsp = NULL);
    std::string escape(std::string srSrc);
	bool needToRefresh() const;

    std::string m_accessToken;
	std::string m_refreToken;
	std::string m_appKey;
	std::string m_appSecret;
public:
	static CDropbox *Instance();
	RS_VOID SetInitState(RS_BOOL bState){m_bIsInited = bState;}
    RS_S32 UploadFiles(const RS_S8 *pUploadData, RS_S32 s32DataSize, RS_S32 s32Offset,
                       UPLOAD_TYPE_E enActionType, const RS_S8 *pDestFilePath, FILE_TYPE_E enFileType);
    RS_S32 CreateFolder(const RS_S8 *pDirPath);
    RS_S32 DeleteFiles(const RS_S8 *pDirPath);

	RS_S32 GetAuthRrl(RS_S8 *pUrl, RS_U32 u32UrlBufLen);
    RS_S32 GetCapacity(RS_S64 &s64Used, RS_S64 &s64Allocated);
    RS_S32 GetFileInfo(const RS_S8 *pDirPath, RS_BOOL bNeedRecursive,
                       std::vector<CLOUD_FILE_INFO_S> &astCloudFileInfo);
	RS_BOOL m_bIsInited;

    void startRequestAuth(std::string code);
	void TestPostOfRestfulInterfaceByUrlEncode(std::string code);
	void refreshAccToken();
	void timeToRefreshAccToken(int expireIn);
	void setAppKeySecretAndRefreshToken(std::string appKey = "", std::string appSecret = "", std::string refreshToken = "");
    void setAccessToken(std::string accessToken);
};

#endif
