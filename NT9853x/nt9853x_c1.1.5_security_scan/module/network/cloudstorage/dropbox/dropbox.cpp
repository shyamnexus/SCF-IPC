#include "dropbox.h"
#include <algorithm>
#include <stdio.h>
#include <string.h>

#include <curl/curl.h>
#include <rapidjson/document.h>
#include "commondef.h"
#include "commondebug.h"
#include "rs_securec.h"
#include "base64.h"
#include <hl/json.h>
#include <rapidjson/document.h>
#include "commonfunc.h"
#include "json_param_manage.h"

/**************************************
 
 
**************************************/
#define	DROPBOX_REQUEST_HEADER	"Authorization: OAuth oauth_version=\"1.0\", \
							oauth_signature_method=\"PLAINTEXT\", oauth_consumer_key=\"%s\", \
							oauth_signature=\"%s&\""

#define DROPBOX_ACCESS_TOKEN_HEADER	"Authorization: OAuth oauth_version=\"1.0\", \
							oauth_signature_method=\"PLAINTEXT\", oauth_consumer_key=\"%s\", \
							oauth_token=\"%s\", oauth_signature=\"%s&%s\""

#define CONTENT_TYPE	"Content-Type: application/octet-stream"
#define	DROPBOX_API_ARG	"Dropbox-API-Arg: {\"path\":\"%s\",\"mode\": \"add\",\"autorename\": true,\"mute\": false}"
#define DROPBOX_API_UPLOAD_START	"Dropbox-API-Arg: {\"close\": false}"
#define DROPBOX_API_UPLOAD_APPEND	"Dropbox-API-Arg: {\"cursor\": {\"session_id\": %s,\"offset\": %d},\"close\": false}"
#define DROPBOX_API_UPLOAD_FINISH	"Dropbox-API-Arg: {\"cursor\": {\"session_id\": %s,\"offset\": %d},\"commit\": {\"path\": \"%s\",\"mode\": \"add\",\"autorename\": true,\"mute\": false}}"

#if defined(SWANN)
	#define DROPBOX_AUTHORIZE_URL  "https://www.dropbox.com/oauth2/authorize?response_type=token&client_id=dl9gj2w7twxiaw1&redirect_uri=https://auth.swann.com"
#else
    #define DROPBOX_AUTHORIZE_URL  "https://www.dropbox.com/oauth2/authorize?client_id=dl9gj2w7twxiaw1&redirect_uri=https://cloud.cybeyepro.com/dropbox&response_type=code&token_access_type=offline"
#endif
#define DROPBOX_UPLOAD  "https://content.dropboxapi.com/2/files/upload"
#define DROPBOX_START   "https://content.dropboxapi.com/2/files/upload_session/start"
#define DROPBOX_APPEND  "https://content.dropboxapi.com/2/files/upload_session/append_v2"
#define DROPBOX_FINISH  "https://content.dropboxapi.com/2/files/upload_session/finish"
#define DROPBOX_CREAT_FOLDER  		   "https://api.dropboxapi.com/2/files/create_folder"
#define DROPBOX_GET_CAPITY   		   "https://api.dropboxapi.com/2/users/get_space_usage"
#define DROPBOX_DELET_URL_STRUCTURE    "https://api.dropboxapi.com/2/files/delete_v2"
#define DROPBOX_GET_FILE_URL_STRUCTURE "https://api.dropboxapi.com/2/files/list_folder"
#define DROPBOX_DELETE_BATCH_STRUCTURE "https://api.dropboxapi.com/2/files/delete_batch"

#define CLIENT_APP_KEY "dl9gj2w7twxiaw1"
#define CLIENT_APP_SECRET "ran58hmqrm4nkh4"
#define DROPBOX_REQUEST_NEW_TOKEN "https://api.dropbox.com/oauth2/token"
#define REDIRECT_URL "https://cloud.cybeyepro.com/dropbox"
CDropbox *CDropbox::m_pInstance = NULL;
CDropbox *CDropbox::Instance()
{
	if (NULL == m_pInstance)
	{
		m_pInstance = new CDropbox();
	}

	return m_pInstance;
}

CDropbox::CDropbox():m_appKey(CLIENT_APP_KEY),m_appSecret(CLIENT_APP_SECRET)
{
	pthread_mutex_init(&m_mtCtl, NULL);
	m_rfTmId = INVALID_TIMER;
}

CDropbox::~CDropbox()
{
	if (NULL != m_pInstance)
	{
		delete m_pInstance;
		m_pInstance = NULL;
	}
	pthread_mutex_destroy(&m_mtCtl);
}

/*
 *
 */
static size_t UploadCallBack(RS_S8 *ptr, size_t size, size_t nmemb, RS_S8 *pUserData)
{
	if ( !ptr || !pUserData)
		return size * nmemb;

	RS_S8 *str;
	RS_S32 i = 0;
	RS_S32 j = 0;
	if (ptr[0] == '{')// body  data
	{ 
		if (strstr(ptr, "session_id")) 
		{
			str = strstr(ptr, ":");
			if (str)
			{
				str++;
				while(1)
				{
					if (str[i] == 0x20)
					{
						i++;
						continue;
					}

					if (str[i] == '}')
						break;
					
					if (j >= 255)
					{
						DEBUG(" The data length exceeds the defined size!!!");
						break;
					}
					pUserData[j++] = str[i++];
				};
			}
			pUserData[j] = '\0';
		}
	}
	return size * nmemb;
}

static size_t GetCapacityCallBack(char *ptr, size_t size, size_t nmemb, CloudSpaceInfo *pUserData)
{
	if (!ptr || !pUserData)
		return RS_FAILURE;

	rs_memset_s(pUserData, sizeof(CloudSpaceInfo), 0, sizeof(CloudSpaceInfo));

	rapidjson::Document dom;
    dom.Parse<0>(ptr, size * nmemb);
	if (dom.HasParseError() || !dom.IsObject())
		return RS_FAILURE;

	//{"used": Integer, "allocation": {".tag": String, "allocated": Integer}}
	if(dom.HasMember("used") && dom["used"].IsInt64())
		pUserData->s64Used = dom["used"].GetInt64();

	if(dom.HasMember("allocation") && dom["allocation"].IsObject())
	{
		if(dom["allocation"].HasMember("allocated") &&
		   dom["allocation"]["allocated"].IsInt64())
			pUserData->s64Total = dom["allocation"]["allocated"].GetInt64();
	}

	pUserData->s64Used = std::min(pUserData->s64Used, pUserData->s64Total);

	return RS_SUCCESS;

}

static size_t GetFileInfoCallBack(RS_S8 *contents, size_t size, size_t nmemb, MemoryStruct *userp)
{
    if ((NULL == contents) || (NULL == userp))
		return RS_FAILURE;

	size_t realsize = size * nmemb;

	userp->memory = (char *)realloc(userp->memory, userp->size + realsize + 1);
	if(userp->memory == NULL)
	{
		DEBUG(" realloc fail!!!! out of memory!!!!!! ...");
		return 0; /* out of memory! */
	}

	rs_memcpy_s(&(userp->memory[userp->size]), realsize, contents, realsize);
	userp->size += realsize;
	userp->memory[userp->size] = 0;

	return realsize;
}

RS_S32 CDropbox::UploadFiles(const RS_S8 *pUploadData, RS_S32 s32DataSize, RS_S32 s32Offset,
		UPLOAD_TYPE_E enActionType, const RS_S8 *pDestFilePath, FILE_TYPE_E enFileType)
{
	if (!pUploadData || s32DataSize < 0 || !pDestFilePath )
		return RS_FAILURE;

	if (!m_bIsInited)
	{
		DEBUG(" Cloud Not init!!!!!! ...");
		return RS_FAILURE;
	}

	pthread_mutex_lock(&m_mtCtl);
	if (m_accessToken.empty())
	{
		DEBUG(" cloud storage is turned off.");
		pthread_mutex_unlock(&m_mtCtl);
		return RS_FAILURE;
	}

	std::string strToken = m_accessToken;
	pthread_mutex_unlock(&m_mtCtl);
	char *pTempBuf = new char[BUFF_SIZE]{};
	if (NULL == pTempBuf)
		return RS_FAILURE;
	
	CURL *pCurl;
	int ret = RS_HTTP_UNKNOW_ERR;
	long httpCode = RS_HTTP_SUCCESS;

	pCurl = curl_easy_init();
	if (pCurl) 
	{
		struct curl_slist *headers = NULL; /* init to NULL is important */
		rs_snprintf_s(pTempBuf, BUFF_SIZE, BUFF_SIZE-1, "Authorization: Bearer %s", strToken.c_str());
		headers = curl_slist_append(headers, pTempBuf);
		headers = curl_slist_append(headers, CONTENT_TYPE);
		headers = curl_slist_append(headers, "Expect:");
		switch(enActionType) {
			default:
			case UPLOAD_DEFAULT:
				rs_snprintf_s(pTempBuf, BUFF_SIZE, BUFF_SIZE-1, DROPBOX_API_ARG, pDestFilePath);
				curl_easy_setopt(pCurl, CURLOPT_URL, DROPBOX_UPLOAD);
				break;
			case UPLOAD_START:
				rs_snprintf_s(pTempBuf, BUFF_SIZE, BUFF_SIZE-1, "%s", DROPBOX_API_UPLOAD_START);
				curl_easy_setopt(pCurl, CURLOPT_URL, DROPBOX_START);
				break;
			case UPLOAD_APPEND:
				if (m_aSessionId[enFileType][0] != '\0') {
					rs_snprintf_s(pTempBuf, BUFF_SIZE, BUFF_SIZE-1, DROPBOX_API_UPLOAD_APPEND, m_aSessionId[enFileType], s32Offset);
					curl_easy_setopt(pCurl, CURLOPT_URL, DROPBOX_APPEND);
					break;
				} else {
					delete[] pTempBuf;
					pTempBuf = NULL;
					return RS_HTTP_UNKNOW_ERR;
				}
			case UPLOAD_FINISH:
				rs_snprintf_s(pTempBuf, BUFF_SIZE, BUFF_SIZE-1, DROPBOX_API_UPLOAD_FINISH, m_aSessionId[enFileType], s32Offset, pDestFilePath);
				curl_easy_setopt(pCurl, CURLOPT_URL, DROPBOX_FINISH);
				rs_memset_s(m_aSessionId[enFileType], sizeof(m_aSessionId[enFileType]), 0x00, sizeof(m_aSessionId[enFileType]));
				break;
		}

		headers = curl_slist_append(headers, pTempBuf);
		curl_easy_setopt(pCurl, CURLOPT_HTTPHEADER, headers);
		curl_easy_setopt(pCurl, CURLOPT_POSTFIELDS, pUploadData);
		curl_easy_setopt(pCurl, CURLOPT_POSTFIELDSIZE, s32DataSize);
		curl_easy_setopt(pCurl, CURLOPT_WRITEFUNCTION, UploadCallBack);
		if(UPLOAD_DEFAULT != enActionType)
		{
			curl_easy_setopt(pCurl, CURLOPT_WRITEDATA, m_aSessionId[enFileType]);
		}
		else
		{
			curl_easy_setopt(pCurl, CURLOPT_WRITEDATA, NULL);
		}
		curl_easy_setopt(pCurl, CURLOPT_NOSIGNAL, 1L); // thread safe requirement
		curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYPEER, 0L);
		curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYHOST, 0L);
		curl_easy_setopt(pCurl, CURLOPT_CONNECTTIMEOUT, 5L);
		curl_easy_setopt(pCurl, CURLOPT_TIMEOUT, 10L);
#ifdef DROPBOX_DEBUG_INFO
		curl_easy_setopt(pCurl, CURLOPT_VERBOSE, 1L);
#endif

		/* Perform the request, res will get the return code */
		curl_easy_perform(pCurl);
		/* Check for errors */
		curl_easy_getinfo(pCurl, CURLINFO_RESPONSE_CODE, &httpCode);

		curl_slist_free_all(headers);
		/* always cleanup */
		curl_easy_cleanup(pCurl);
	}

	delete[] pTempBuf;
	pTempBuf = NULL;
	return (ret = (int)httpCode);
}

RS_S32 CDropbox::GetCapacity(RS_S64 &s64Used, RS_S64 &s64Allocated)
{
	if (!m_bIsInited)
	{
		DEBUG(" Cloud Not init!!!!!! ...");
		return RS_FAILURE;
	}
	
	pthread_mutex_lock(&m_mtCtl);
	if (m_accessToken.empty())
	{
		DEBUG(" cloud storage is turned off.");
		pthread_mutex_unlock(&m_mtCtl);
		return RS_FAILURE;
	}

	std::string strToken = m_accessToken;
	pthread_mutex_unlock(&m_mtCtl);
	char *pTempBuf = new char[BUFF_SIZE]{};
	if (NULL == pTempBuf)
		return RS_FAILURE;

	CURL *pcurl;
	long httpCode = RS_HTTP_SUCCESS;
	CloudSpaceInfo stSpaceInfo;
	pcurl = curl_easy_init();
	if (pcurl) 
	{
		struct curl_slist *headers = NULL; /* init to NULL is important */
		rs_snprintf_s(pTempBuf, BUFF_SIZE, BUFF_SIZE-1, "Authorization: Bearer %s", strToken.c_str());
		headers = curl_slist_append(headers, pTempBuf);
		headers = curl_slist_append(headers, "Content-Type: ");
		curl_easy_setopt(pcurl, CURLOPT_HTTPHEADER, headers);
		curl_easy_setopt(pcurl, CURLOPT_URL, DROPBOX_GET_CAPITY);
		curl_easy_setopt(pcurl, CURLOPT_WRITEFUNCTION, GetCapacityCallBack);
		curl_easy_setopt(pcurl, CURLOPT_WRITEDATA, &stSpaceInfo);
		curl_easy_setopt(pcurl, CURLOPT_POST, 1L);
		curl_easy_setopt(pcurl, CURLOPT_POSTFIELDSIZE, 0L);
		/* Perform the request, res will get the return code */
		curl_easy_setopt(pcurl, CURLOPT_NOSIGNAL, 1L); // thread safe requirement
		curl_easy_setopt(pcurl, CURLOPT_SSL_VERIFYPEER, 0L);
		curl_easy_setopt(pcurl, CURLOPT_SSL_VERIFYHOST, 0L);
		curl_easy_setopt(pcurl, CURLOPT_CONNECTTIMEOUT, 5L);
		curl_easy_setopt(pcurl, CURLOPT_TIMEOUT, 10L);

#ifdef DROPBOX_DEBUG_INFO
        curl_easy_setopt(pcurl, CURLOPT_VERBOSE, 1L);
#endif

		curl_easy_perform(pcurl);
		curl_easy_getinfo(pcurl, CURLINFO_RESPONSE_CODE, &httpCode);
		curl_slist_free_all(headers);
		curl_easy_cleanup(pcurl);
	}
	if(RS_HTTP_SUCCESS == (int)httpCode)
	{
		if (stSpaceInfo.s64Total > 0 && stSpaceInfo.s64Used >= 0 &&
			stSpaceInfo.s64Total >= stSpaceInfo.s64Used)
		{
			s64Used = stSpaceInfo.s64Used;
			s64Allocated = stSpaceInfo.s64Total;
		}
	}
	else
	{
		DEBUG("httpCode %d ...", (int)httpCode);
	}

	delete[] pTempBuf;
	pTempBuf = NULL;
	return (int)httpCode;
}

RS_S32 CDropbox::GetAuthRrl(RS_S8 *pUrl, RS_U32 u32UrlBufLen)
{
	if (!pUrl || u32UrlBufLen < strlen(DROPBOX_AUTHORIZE_URL))
	{
		DEBUG("buffer is Null or size(%d < %d) too small ...", u32UrlBufLen, strlen(DROPBOX_AUTHORIZE_URL));
		return RS_FAILURE;
	}

	rs_memcpy_s(pUrl, strlen(DROPBOX_AUTHORIZE_URL), DROPBOX_AUTHORIZE_URL, strlen(DROPBOX_AUTHORIZE_URL));
	return RS_SUCCESS;
}

RS_S32 CDropbox::DeleteFiles(const RS_S8 *pDirPath)
{
	if(!pDirPath)
		return RS_FAILURE;

	if (!m_bIsInited)
	{
		DEBUG(" Cloud Not init!!!!!! ...");
		return RS_FAILURE;
	}

	pthread_mutex_lock(&m_mtCtl);
	if (m_accessToken.empty())
	{
		DEBUG(" cloud storage is turned off.");
		pthread_mutex_unlock(&m_mtCtl);
		return RS_FAILURE;
	}

	std::string strToken = m_accessToken;
	pthread_mutex_unlock(&m_mtCtl);
	char *pTempBuf = new char[BUFF_SIZE]{};
	if (NULL == pTempBuf)
		return RS_FAILURE;
	
	CURL *pCurl;
	long httpCode = RS_HTTP_SUCCESS;
	/* get a curl handle */
	pCurl = curl_easy_init();
	if (pCurl)
	{
		struct curl_slist *headers = NULL; /* init to NULL is important */
		rs_snprintf_s(pTempBuf, BUFF_SIZE, BUFF_SIZE-1, "Authorization: Bearer %s", strToken.c_str());
		headers = curl_slist_append(headers, pTempBuf);
		headers = curl_slist_append(headers, "Content-Type: application/json");
		rs_memset_s(pTempBuf, BUFF_SIZE, 0x00, BUFF_SIZE);
		rs_snprintf_s(pTempBuf, BUFF_SIZE, BUFF_SIZE-1, "{\"path\": \"%s\"}", pDirPath);
		/* set options for a curl easy handle */
		//curl_easy_setopt(pCurl, CURLOPT_VERBOSE, 1L); /* show info for debug */
		curl_easy_setopt(pCurl, CURLOPT_HTTPHEADER, headers);
		curl_easy_setopt(pCurl, CURLOPT_POSTFIELDSIZE, strlen(pTempBuf));
		curl_easy_setopt(pCurl, CURLOPT_URL, DROPBOX_DELET_URL_STRUCTURE);
		curl_easy_setopt(pCurl, CURLOPT_POSTFIELDS, pTempBuf);
		/* Perform the request, res will get the return code */
		curl_easy_setopt(pCurl, CURLOPT_NOSIGNAL, 1L); // thread safe requirement
		curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYPEER, 0L);
		curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYHOST, 0L);
		curl_easy_setopt(pCurl, CURLOPT_CONNECTTIMEOUT, 5L);
		curl_easy_setopt(pCurl, CURLOPT_TIMEOUT, 10L);

#ifdef DROPBOX_DEBUG_INFO
        curl_easy_setopt(pCurl, CURLOPT_VERBOSE, 1L);
#endif

		/* perform a file transfer synchronously */
		curl_easy_perform(pCurl);
		curl_easy_getinfo(pCurl, CURLINFO_RESPONSE_CODE, &httpCode);

		curl_slist_free_all(headers);
		/* always cleanup */
		curl_easy_cleanup(pCurl);
	}

	delete[] pTempBuf;
	pTempBuf = NULL;
	return httpCode;
}

RS_S32 CDropbox::GetFileInfo(const RS_S8 *pDirPath, RS_BOOL bNeedRecursive,
							std::vector<CLOUD_FILE_INFO_S> &astCloudFileInfo)
{
	if(!pDirPath)
		return -1;

	if (!m_bIsInited)
	{
		DEBUG(" Cloud Not init!!!!!! ...");
		return RS_FAILURE;
	}

	pthread_mutex_lock(&m_mtCtl);
	if (m_accessToken.empty())
	{
		DEBUG(" cloud storage is turned off.");
		pthread_mutex_unlock(&m_mtCtl);
		return -1;
	}

	std::string strToken = m_accessToken;
	pthread_mutex_unlock(&m_mtCtl);
	char *pTempBuf = new char[BUFF_SIZE]{};
	if (NULL == pTempBuf)
		return RS_FAILURE;

	CURL *pCurl;
	long httpCode = RS_HTTP_SUCCESS;
	RS_S8 recursive[8] = {0};
	if(bNeedRecursive)
	{
		rs_strcpy_s(recursive, sizeof(recursive), "true");
	}
	else
	{
		rs_strcpy_s(recursive, sizeof(recursive), "false");
	}
	
	struct MemoryStruct stChunk;
	stChunk.memory = (char *)malloc(1);  /* will be grown as needed by the realloc above */
	stChunk.size = 0; 				   /* no data at this point */
	pCurl = curl_easy_init();
	if (pCurl)
	{
		struct curl_slist *headers = NULL; /* init to NULL is important */
		rs_snprintf_s(pTempBuf, BUFF_SIZE, BUFF_SIZE-1, "Authorization: Bearer %s", strToken.c_str());
		headers = curl_slist_append(headers, pTempBuf);
		headers = curl_slist_append(headers, "Content-Type: application/json");

		rs_memset_s(pTempBuf, BUFF_SIZE, 0x00, BUFF_SIZE);
		rs_snprintf_s(pTempBuf, BUFF_SIZE, BUFF_SIZE-1, "{\"path\": \"%s\",\"recursive\": %s,\"include_media_info\": false,\"include_deleted\": false,\"include_has_explicit_shared_members\": false,\"include_mounted_folders\": true,\"limit\": 1000}", pDirPath, recursive);
		//curl_easy_setopt(pCurl, CURLOPT_VERBOSE, 1L); /* show info for debug */
		curl_easy_setopt(pCurl, CURLOPT_HTTPHEADER, headers);
		curl_easy_setopt(pCurl, CURLOPT_POSTFIELDSIZE, strlen(pTempBuf));
		curl_easy_setopt(pCurl, CURLOPT_POSTFIELDS, pTempBuf);
		curl_easy_setopt(pCurl, CURLOPT_URL, DROPBOX_GET_FILE_URL_STRUCTURE);
		curl_easy_setopt(pCurl, CURLOPT_WRITEFUNCTION, GetFileInfoCallBack);
		curl_easy_setopt(pCurl, CURLOPT_WRITEDATA, &stChunk);
		//curl_easy_setopt(pCurl, CURLOPT_POST, 1L);
		/* Perform the request, res will get the return code */
		curl_easy_setopt(pCurl, CURLOPT_NOSIGNAL, 1L); // thread safe requirement
		curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYPEER, 0L);
		curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYHOST, 0L);
		curl_easy_setopt(pCurl, CURLOPT_CONNECTTIMEOUT, 5L);
		curl_easy_setopt(pCurl, CURLOPT_TIMEOUT, 10L);
#ifdef DROPBOX_DEBUG_INFO
        curl_easy_setopt(pCurl, CURLOPT_VERBOSE, 1L);
#endif

		curl_easy_perform(pCurl);
		curl_easy_getinfo(pCurl, CURLINFO_RESPONSE_CODE, &httpCode);

		curl_slist_free_all(headers);
		curl_easy_cleanup(pCurl);
	}

    if (RS_HTTP_SUCCESS == httpCode && stChunk.size > 0)
		ParseFileInfo(stChunk, astCloudFileInfo);

    if (stChunk.memory)
	{
		free(stChunk.memory);
		stChunk.memory = NULL;
	}

	delete[] pTempBuf;
	pTempBuf = NULL;
	return (int)httpCode;
}

RS_S32 CDropbox::ParseFileInfo(MemoryStruct userp, std::vector<CLOUD_FILE_INFO_S> &astCloudFileInfo)
{
	RS_S8 *str = userp.memory;
	RS_S8 name[128] = {0};
	RS_S8 fileType[36] = {0};
	//char filesize[36] = {0};
	RS_S32 i = 0,j = 0, count = 0;
	CLOUD_FILE_INFO_S stFileInfoTmp;
	/*
	  {".tag": "folder", "name": "video", "path_lower": "/dvr8-4980/ch1/video",
		"path_display": "/DVR8-4980/CH1/video", "id": "id:C4cOI7IKMTAAAAAAAAAXEA"}
	*/
    if (strstr(str, "error_summary"))
        return RS_FAILURE;

    while(strstr(str, ".tag") != NULL)
	{
		rs_memset_s(&stFileInfoTmp, sizeof(CLOUD_FILE_INFO_S), 0, sizeof(CLOUD_FILE_INFO_S));
		str = strstr(str, ".tag");
		 
		i = 0;
		j = 0;
		while(str[i++])
		{
			if (str[i] == ':')  
				break;
		}
		while(str[i])
		{

			if (str[i] == ',')
				break;

			if(str[i]>= 'a' && str[i] <= 'z')
			{
				fileType[j++] = str[i];
			}
			i++;
		}
		fileType[j] = '\0';
		if (strcmp(fileType, "folder") == 0)
		{
			stFileInfoTmp.isFolder = true;
		}
		else if(strcmp(fileType, "file") == 0)
		{
			stFileInfoTmp.isFolder = false;
		}

		//DEBUG("\033[0;33m  fileType=%s \033[0;39m ",fileType);
		str = str + i;
		rs_memset_s(fileType, sizeof(fileType), 0 ,sizeof(fileType));
		while((strstr(str, "name") != NULL))
		{
			str = strstr(str, "name");
			i = 0;
			j = 0;
			while(str[i++])
			{
				if (str[i] == ':')  
					break;
			}

			while (str[i])
			{
				if (i > 128)
					break;

				if (str[i] == ',')
					break;

				if(str[i]>= '0' && str[i] <= '9')
				{
					name[j++] = str[i];
				}
				i++;
			}
			name[j] = '\0';
			str = str + i;
			if (atol(name))
				stFileInfoTmp.time = atol(name);

			if(j < 64)
			{
				rs_memcpy_s(stFileInfoTmp.FileName, sizeof(stFileInfoTmp.FileName), name, strlen(name));
			}
			
			//DEBUG("\n name=%s atol=%d \n\n", name, atol(name));
			rs_memset_s(name, sizeof(name), 0, sizeof(name));
			break;
		}
		 
		while((strstr(str, "path_display") != NULL))
		{
			str = strstr(str, "path_display");
			i = 0;
			j = 0;
			while (str[i++])
			{
				if (i > 128)
				{
					break;
				}

				if (str[i] != '/')  
					continue;

				j = 0;
				while(str[i++] != '"')  
				{
					name[j++] = str[i-1];
				}
				name[j] = '\0';
				str = str + i - 1;
				count++;
				rs_memcpy_s(stFileInfoTmp.absFileName, sizeof(stFileInfoTmp.absFileName), name, sizeof(stFileInfoTmp.absFileName));
				//DEBUG("\n i=%d abs path=%s count=%d 1111 \n\n",i, stFileInfoTmp.absFileName, count);
				rs_memset_s(name, sizeof(name), 0, sizeof(name));
				break;
			}

			astCloudFileInfo.push_back(stFileInfoTmp);
			break;
		}
		 
	}

	return RS_SUCCESS;
}

RS_S32 CDropbox::CreateFolder(const RS_S8 *pDirPath)
{
	if(!pDirPath)
		return RS_FAILURE;

	if (!m_bIsInited)
	{
		DEBUG(" Cloud Not init!!!!!! ...");
		return RS_FAILURE;
	}
	
	pthread_mutex_lock(&m_mtCtl);
	if (m_accessToken.empty())
	{
		DEBUG(" cloud storage is turned off.");
		pthread_mutex_unlock(&m_mtCtl);
		return RS_FAILURE;
	}

	std::string strToken = m_accessToken;
	pthread_mutex_unlock(&m_mtCtl);
	
	CURL *pCurl;
	RS_S8 *pTempBuf = new RS_S8[BUFF_SIZE];
	long httpCode = RS_HTTP_SUCCESS;

	pCurl = curl_easy_init();
	if (pCurl)
	{
		struct curl_slist *headers = NULL; /* init to NULL is important */

		rs_snprintf_s(pTempBuf, BUFF_SIZE, BUFF_SIZE-1, "Authorization: Bearer %s", strToken.c_str());
		headers = curl_slist_append(headers, pTempBuf);
		headers = curl_slist_append(headers, "Content-Type: application/json");

		rs_memset_s(pTempBuf, BUFF_SIZE, 0x00, BUFF_SIZE);
		rs_snprintf_s(pTempBuf, BUFF_SIZE, BUFF_SIZE-1, "{\"path\": \"%s\",\"autorename\": false}", pDirPath);
		
		//curl_easy_setopt(pCurl,CURLOPT_VERBOSE,1);
		//curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYPEER, 0);
		//DEBUG("v100	set timeout 10s seconds\n");

		curl_easy_setopt(pCurl, CURLOPT_HTTPHEADER, headers);
		curl_easy_setopt(pCurl, CURLOPT_POSTFIELDSIZE, strlen(pTempBuf));
		curl_easy_setopt(pCurl, CURLOPT_URL, DROPBOX_CREAT_FOLDER);
		curl_easy_setopt(pCurl, CURLOPT_POSTFIELDS, pTempBuf);
		/* Perform the request, res will get the return code */
		curl_easy_setopt(pCurl, CURLOPT_NOSIGNAL, 1L); // thread safe requirement
		curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYPEER, 0L);
		curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYHOST, 0L);
		curl_easy_setopt(pCurl, CURLOPT_CONNECTTIMEOUT, 5L);
		curl_easy_setopt(pCurl, CURLOPT_TIMEOUT, 10L);
#ifdef DROPBOX_DEBUG_INFO
        curl_easy_setopt(pCurl, CURLOPT_VERBOSE, 1L);
#endif

		curl_easy_perform(pCurl);
		curl_easy_getinfo(pCurl, CURLINFO_RESPONSE_CODE, &httpCode);

		curl_slist_free_all(headers);
		curl_easy_cleanup(pCurl);
	}

	delete[] pTempBuf;
	pTempBuf = NULL;
	return (int)httpCode;
}

static size_t curlAuthWtCb(void *pvPtr, size_t uiSz, size_t uiNum, void *pvDt)
{
	size_t _uiSz = uiSz * uiNum;
	if (pvDt && _uiSz)
	{
		std::string *_psrDt = (std::string *)pvDt;
		*_psrDt = (char *)pvPtr;
	}
	return _uiSz;
}

void CDropbox::startRequestAuth(std::string code)
{
     
    struct curl_slist *_pstHd = NULL;
    {
        std::vector<char> vtBuf1(64, 0);
		rs_snprintf_s(vtBuf1.data(), vtBuf1.size(), vtBuf1.size()-1, "%s:%s", CLIENT_APP_KEY, CLIENT_APP_SECRET);

        std::vector<char> vtBuf2(128, 0);
        base64_bits_to_64((unsigned char*)vtBuf2.data(), (unsigned char*)vtBuf1.data(), strlen(vtBuf1.data()));

        std::vector<char> vtBuf3(128, 0);
		rs_snprintf_s(vtBuf3.data(), vtBuf3.size(), vtBuf3.size()-1, "Authorization: Basic %s", vtBuf2.data());
        _pstHd = curl_slist_append(_pstHd, vtBuf3.data());
    }

     
    std::string postField;
    std::string grantType = "authorization_code";
    postField.reserve(1024);
    postField.append("code=").append(escape(code));
    postField.append("&grant_type=").append(grantType);
    postField.append("&redirect_uri=").append(REDIRECT_URL);

     
    std::string _srRsp;
    std::string _srUrl = DROPBOX_REQUEST_NEW_TOKEN;
    if (1 == sendDataToDropboxServer("POST", _srUrl, _pstHd, postField.c_str(), postField.size(), &_srRsp))
    {
         
        hl::json::document _clDoc;
        if (_clDoc.Parse(_srRsp.c_str()).HasParseError())
        {
        	DEBUG(" The json format is wrong!");
        }
        else
        {
            if (_clDoc.HasMember("access_token") && _clDoc["access_token"].IsString())
            {
                pthread_mutex_lock(&m_mtCtl);
                m_accessToken = _clDoc["access_token"].GetString();
                pthread_mutex_unlock(&m_mtCtl);

				IpcSysJsonPara::NewCloudStorage_t stNewCloudStorage;
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW, stNewCloudStorage);
				rs_snprintf_s(stNewCloudStorage.Dropboxtoken, sizeof(stNewCloudStorage.Dropboxtoken),\
							sizeof(stNewCloudStorage.Dropboxtoken)-1, "%s", m_accessToken.c_str());
				
                if (_clDoc.HasMember("refresh_token") && _clDoc["refresh_token"].IsString())
                {
                    setAppKeySecretAndRefreshToken(CLIENT_APP_KEY, CLIENT_APP_SECRET,
                                                   _clDoc["refresh_token"].GetString());
					rs_snprintf_s(stNewCloudStorage.DropboxRefreshToken, sizeof(stNewCloudStorage.DropboxRefreshToken), \
										sizeof(stNewCloudStorage.DropboxRefreshToken)-1, "%s", _clDoc["refresh_token"].GetString());
					rs_snprintf_s(stNewCloudStorage.AppKey, sizeof(stNewCloudStorage.AppKey), \
										sizeof(stNewCloudStorage.AppKey)-1, "%s", CLIENT_APP_KEY);
                    rs_snprintf_s(stNewCloudStorage.AppSecret, sizeof(stNewCloudStorage.AppSecret), \
										sizeof(stNewCloudStorage.AppSecret)-1, "%s", CLIENT_APP_SECRET);
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW, stNewCloudStorage, true);
                }

                if (_clDoc.HasMember("expires_in") && _clDoc["expires_in"].IsInt())
                    timeToRefreshAccToken(_clDoc["expires_in"].GetInt() - 5 * 60);
            }
            else
            {
            	DEBUG(" The json format is wrong!");
            }
        }
    }
    else
    {
    	DEBUG(" code has expired (within the last hour)!");
    }
}

void CDropbox::refreshAccToken()
{
     
    pthread_mutex_lock(&m_mtCtl);
    if (m_appKey.empty() || m_appSecret.empty() || m_refreToken.empty())
    {
    	DEBUG(" cloud storage is turned off.");
        pthread_mutex_unlock(&m_mtCtl);
        return;
    }

    std::string postField;
    postField.reserve(512);
    postField.append("client_id=").append(m_appKey);
    postField.append("&client_secret=").append(m_appSecret);
    postField.append("&grant_type=").append("refresh_token");
    postField.append("&refresh_token=").append(m_refreToken);
    pthread_mutex_unlock(&m_mtCtl);

     
    std::string _srRsp;
    std::string _srUrl = DROPBOX_REQUEST_NEW_TOKEN;
    if (1 == sendDataToDropboxServer("POST", _srUrl, NULL, postField.c_str(), postField.size(), &_srRsp))
    {
         
        hl::json::document _clDoc;
        if (_clDoc.Parse(_srRsp.c_str()).HasParseError())
        {
            DEBUG(" The json format is wrong!");
        }
        else
        {
            if (_clDoc.HasMember("access_token") && _clDoc["access_token"].IsString())
            {
                pthread_mutex_lock(&m_mtCtl);
                m_accessToken = _clDoc["access_token"].GetString();
                pthread_mutex_unlock(&m_mtCtl);
				
				IpcSysJsonPara::NewCloudStorage_t stNewCloudStorage;
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW, stNewCloudStorage);
				rs_snprintf_s(stNewCloudStorage.Dropboxtoken, sizeof(stNewCloudStorage.Dropboxtoken),\
							sizeof(stNewCloudStorage.Dropboxtoken)-1, "%s", m_accessToken.c_str());
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW, stNewCloudStorage, false);
                if (_clDoc.HasMember("expires_in") && _clDoc["expires_in"].IsInt())
                     timeToRefreshAccToken(_clDoc["expires_in"].GetInt() - 5 * 60);
            }
            else
            {
				DEBUG(" The json format is wrong!");
                timeToRefreshAccToken(10);
            }
        }
    }
    else
    {	
		DEBUG(" code has expired (within the last hour)!");
		timeToRefreshAccToken(10);
    }
}

unsigned int CDropbox::sendDataToDropboxServer(std::string srMtd, std::string &srUrl,
                struct curl_slist *pstHd, const char *pcDt, unsigned int uiSz,
                std::string *psrRsp)
{
    if (srMtd.empty() || srUrl.empty() || NULL == pcDt || 0 == uiSz)
    {
    	DEBUG(" Incorrect input parameters!");
        return 0;
    }

     
    CURL *pCurl = curl_easy_init();
    if (NULL == pCurl)
    {
    	DEBUG(" Failed to initialize curl!");
        return 0;
    }

     
    curl_easy_setopt(pCurl, CURLOPT_CONNECTTIMEOUT, 5L);  
    curl_easy_setopt(pCurl, CURLOPT_TIMEOUT, 10L);  
    curl_easy_setopt(pCurl, CURLOPT_NOSIGNAL, 1L);  
    curl_easy_setopt(pCurl, CURLOPT_WRITEFUNCTION, curlAuthWtCb);  
    curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYHOST, 0L);  
    curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYPEER, 0L);  
#ifdef DROPBOX_DEBUG_INFO
	curl_easy_setopt(pCurl, CURLOPT_VERBOSE, 1L); 
#endif

    curl_easy_setopt(pCurl, CURLOPT_URL, srUrl.c_str());  
    curl_easy_setopt(pCurl, CURLOPT_WRITEDATA, psrRsp);  
    curl_easy_setopt(pCurl, CURLOPT_CUSTOMREQUEST, srMtd.c_str());  

     
    if (pstHd)
        curl_easy_setopt(pCurl, CURLOPT_HTTPHEADER, pstHd);

     
    curl_easy_setopt(pCurl, CURLOPT_POSTFIELDS, pcDt);  
    curl_easy_setopt(pCurl, CURLOPT_POSTFIELDSIZE, uiSz);  

     
    unsigned int _uiRet = curl_easy_perform(pCurl);
    if (CURLE_OK == _uiRet)
    {
         
        long _lRet = 0;
        curl_easy_getinfo(pCurl, CURLINFO_RESPONSE_CODE, &_lRet);
        if (200 != _lRet)
        {
             
			DEBUG(" The sending data is wrong, please check!");
            _uiRet = _lRet;
        }
        else
        {
             
            _uiRet = 1;
        }
    }
    else
    {
         
		DEBUG(" Failed to send, please check the network!");
        _uiRet = 0;
    }

    curl_easy_cleanup(pCurl);
    if (pstHd)
        curl_slist_free_all(pstHd);  

    return _uiRet;
}


std::string CDropbox::escape(std::string srSrc)
{
    std::string _srTg = " ";
    std::string _srRpl = "%20";
    std::string::size_type _uiPrePos = 0;
    std::string::size_type _uiCurPos = 0;
    while (std::string::npos != (_uiCurPos = srSrc.find(_srTg, _uiPrePos)))
    {
        srSrc.replace(_uiCurPos, _srTg.size(), _srRpl);
        _uiPrePos = _uiCurPos + _srRpl.size();
    }
    return srSrc;
}

void CDropbox::timeToRefreshAccToken(int expireIn)
{
    if (!needToRefresh())
    {
        if (m_rfTmId != INVALID_TIMER)
        {
            TimerPool::killTimer(m_rfTmId);
            m_rfTmId = INVALID_TIMER;
        }
    }
    else
    {
        if (m_rfTmId != INVALID_TIMER)
        {
            TimerPool::resetTimer(m_rfTmId, expireIn * 1000);
        }
        else
        {
            m_rfTmId = TimerPool::startTimer(expireIn * 1000, std::bind(&CDropbox::refreshAccToken, this), -1, TimerDriverType("9refreshAccToken"));
        }
    }
}

bool CDropbox::needToRefresh() const
{
    return (false == m_refreToken.empty()) && m_bIsInited;
}

void CDropbox::setAppKeySecretAndRefreshToken(std::string appKey, std::string appSecret, std::string refreshToken)
{
    pthread_mutex_lock(&m_mtCtl);
    m_appKey = appKey;
    m_appSecret = appSecret;
    m_refreToken = refreshToken;
    pthread_mutex_unlock(&m_mtCtl);
}

void CDropbox::setAccessToken(std::string accessToken)
{
    pthread_mutex_lock(&m_mtCtl);
    m_accessToken = accessToken;
    pthread_mutex_unlock(&m_mtCtl);
}

