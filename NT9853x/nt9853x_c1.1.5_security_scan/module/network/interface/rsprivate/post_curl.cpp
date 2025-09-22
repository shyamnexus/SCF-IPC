#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <inttypes.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/time.h>
#include <pthread.h>
#include <time.h>
#include <iostream>
#include <sstream>
#include <curl/curl.h>
#include "commondebug.h"
#include "rs_securec.h"
#include "cmder.h"

#define SUCCESS 0
#define FILEERROR -1

struct c2v_info
{
	int venderid;
	long long crc;
	char hash_value[200];
};		
		
int read_c2v(char *filePath,c2v_info *param)
{
	int ret;
	long lSize;
	char str[1025];
	char *ptr = NULL;
	char *tmp = NULL;
	FILE *pFile = fopen(filePath,"r");
	if(NULL == pFile)
	{
		CDEBUG(DBG_COLOR_RED, "fopenfailed: %s", strerror(errno));
		return FILEERROR;
	}

	fseek (pFile , 0 , SEEK_END);
	lSize = ftell (pFile);
	rewind (pFile);

	ret = fread(str,1,lSize,pFile);
	if(ret <= 0)
	{
		fclose(pFile);
		return FILEERROR;
	}

	if(ret < 1024)
	{
		str[ret] = '\0';
	}
	else
	{
		str[1024] = '\0';
	}
		
	ptr = strstr(str,"vendorid=");
	while(*ptr != '\"')
		ptr++; 
	param->venderid = atoi(ptr+1);
	
	ptr = strstr(str,"crc=");
	while(*ptr != '\"')
		ptr++; 
	param->crc= atoll(ptr+1);

	ptr = strstr(str,"\">");	
	tmp = strstr(str,"</host_fingerprint>");	
	while(*ptr != '>')
		ptr++;
	rs_memset_s(param->hash_value,sizeof(param->hash_value),0,sizeof(param->hash_value));
	rs_memcpy_s(param->hash_value,sizeof(param->hash_value),ptr+1,tmp-ptr-1);
	fclose(pFile);
	if(sizeof(param->hash_value) < 10)
	{
		DEBUG("TestPost:--------------------------------- read printinger false!-----------------------------------------\n\n");
		return FILEERROR;
	}

	return 0;
}

int write_v2c(char *filepath)
{
	int ret;
	char data[1024*3 + 1];
	int vendor;
	long long  hash;
	char v2cdata[1024*3];
	char tmp[1024*3];
	rs_memset_s(data,sizeof(data),0,sizeof(data));
	rs_memset_s(v2cdata,sizeof(v2cdata),0,sizeof(v2cdata));
	rs_memset_s(tmp,sizeof(tmp),0,sizeof(tmp));
	
	char *dataPtr = NULL;
	char *pTmp = NULL;
	long lSize;
	FILE *fp = fopen(filepath, "r");
	if(NULL == fp)
	{
		CDEBUG(DBG_COLOR_RED, "fopenfailed: %s", strerror(errno));
		return -1;
	}
	
	FILE *pfile = fopen("/face/authFile.v2c", "w+");
	if(NULL == pfile)
	{
		CDEBUG(DBG_COLOR_RED, "fopenfailed: %s", strerror(errno));
		fclose(fp);
		return -1;
	}
	
	fseek (fp , 0 , SEEK_END);
	lSize = ftell (fp);
	rewind (fp);

	ret = fread(data,1,lSize,fp);
	if(ret <= 0)
	{
		fclose(fp);
		fclose(pfile);
		return FILEERROR;
	}

	if(ret < 1024)
	{
		data[ret] = '\0';
	}
	else
	{
		data[1024*3] = '\0';
	}

	dataPtr = strstr(data,"vendor id=");
	if(dataPtr == NULL)
	{
		fclose(fp);
		fclose(pfile);
		return -1;
	}
	while(*(++dataPtr) != '\"'){}
		dataPtr++;	
	vendor = atoi(dataPtr);
	
	dataPtr = strstr(data,"<hasp id=");
	if(dataPtr == NULL)
	{
		fclose(fp);
		fclose(pfile);
		return -1;
	}
	while(*(++dataPtr) != '\"'){}
	dataPtr++;	
	hash = atoll(dataPtr);	

	
	dataPtr = strstr(data,"<v2c>");
	if(dataPtr == NULL)
	{
		fclose(fp);
		fclose(pfile);
		return -1;
	}
	while(*(++dataPtr) != 'n'){}
	pTmp = strstr(data,"</v2c>");
	*pTmp = '\0';
		dataPtr++;	
	rs_memcpy_s(v2cdata, sizeof(v2cdata), dataPtr,pTmp-dataPtr+1);
	
	
	while((dataPtr = strstr(v2cdata,"\\r\\n")) != NULL)
	{
		*dataPtr = '\0';
		rs_strcpy_s(tmp, sizeof(tmp), dataPtr+4);
		rs_sprintf_s(v2cdata, sizeof(v2cdata), "%s\r\n",v2cdata);
		strcat_s(v2cdata,sizeof(v2cdata),tmp);
	}

	rs_memset_s(data,sizeof(data),0,sizeof(data));
	rs_sprintf_s(data, sizeof(data), "<?xml version=\"1.0\" encoding=\"utf-8\"?>\r\n\r\n<hasp_info>\r\n\r\n  <haspscope>\r\n    <vendor id=\"%d\">\r\n      <hasp id=\"%lld\"/>\r\n    </vendor>\r\n  </haspscope>\r\n\r\n  <v2c>\r\n%s</v2c>\r\n\r\n</hasp_info>",\
	vendor,hash,v2cdata);	

	ret = fwrite(data,1,strlen(data),pfile);
	if(ret <= 0)
	{
		fclose(fp);
		fclose(pfile);
		return FILEERROR;
	}

	fclose(fp);
	fclose(pfile);
	return 0;
}

int postUrl(char *authPath,c2v_info *postParam)
{  
	CURLcode ret;
	CURL *hnd;
	long lSize;
	struct curl_httppost *post1;
	struct curl_httppost *postend;

	char param[1024];
	rs_sprintf_s(param, sizeof(param), "{\"AuthType\": 1, \"Product_id\": \"1\", \"Feature_id\": \"1\", \"Expire_time\": \"0\", \"Concurrent_proc_num\": 0, \"Custom_memory\": \"\", \"AuthFiles\": [{\"FileNo\": 1, \"File\": \"<?xml version=\\\"1.0\\\" encoding=\\\"UTF-8\\\" ?><hasp_info><host_fingerprint type=\\\"SL-UserMode\\\" vendorid=\\\"%d\\\" crc=\\\"%lld\\\">%s</host_fingerprint></hasp_info>\"}]}",\
	postParam->venderid,postParam->crc,postParam->hash_value);
	DEBUG("\033[0;31m	 -------------[%s, %d]------param = %s--------  \033[0;39m \n",__func__, __LINE__,param);

	FILE *fp;
	if ((fp = fopen(authPath, "w")) == NULL)
		return false;

	post1 = NULL;
	postend = NULL;
	curl_formadd(&post1, &postend,
				 CURLFORM_COPYNAME, "api_key",
				 CURLFORM_COPYCONTENTS, "5kubVu_WeWFnkLWGof6VBxEpK5bHGOSb",
				 CURLFORM_END);
	curl_formadd(&post1, &postend,
				 CURLFORM_COPYNAME, "api_secret",
				 CURLFORM_COPYCONTENTS, "ZRWu2k1GiUEDX17Bb6C7Q-Tti42hcMMk",
				 CURLFORM_END);
	curl_formadd(&post1, &postend,
				 CURLFORM_COPYNAME, "key",
				 CURLFORM_COPYCONTENTS, "zM4cOIezOm-HlA2OaGUdY8MNeaLOMVfW",
				 CURLFORM_END);
	curl_formadd(&post1, &postend,
				 CURLFORM_COPYNAME, "sdk_type",
				 CURLFORM_COPYCONTENTS, "CBG_Hi3519V101_Face_Capture",
				 CURLFORM_END);
	curl_formadd(&post1, &postend,
				 CURLFORM_COPYNAME, "auth_duration",
				 CURLFORM_COPYCONTENTS, "36500",
				 CURLFORM_END);
	curl_formadd(&post1, &postend,
				 CURLFORM_COPYNAME, "platform",
				 CURLFORM_COPYCONTENTS, "test_platform",
				 CURLFORM_END);
	curl_formadd(&post1, &postend,
				 CURLFORM_COPYNAME, "params",
				 CURLFORM_COPYCONTENTS, param,
				 CURLFORM_END);
	
	hnd = curl_easy_init();
	
	curl_easy_setopt(hnd, CURLOPT_URL, "https://api-cn.faceplusplus.com/sdk/v4/auth");
	curl_easy_setopt(hnd, CURLOPT_NOPROGRESS, 1L);
	curl_easy_setopt(hnd, CURLOPT_HTTPPOST, post1);
	curl_easy_setopt(hnd, CURLOPT_USERAGENT, "curl/7.35.0");
	curl_easy_setopt(hnd, CURLOPT_MAXREDIRS, 50L);
	curl_easy_setopt(hnd, CURLOPT_CUSTOMREQUEST, "POST");
	curl_easy_setopt(hnd, CURLOPT_TCP_KEEPALIVE, 1L);
	curl_easy_setopt(hnd, CURLOPT_SSL_VERIFYPEER, false);
	curl_easy_setopt(hnd, CURLOPT_WRITEDATA, fp);
	//mSleep(20);
	curl_easy_setopt(hnd, CURLOPT_VERBOSE, 1);  
	ret = curl_easy_perform(hnd);
	if(ret == 0)
	{
		DEBUG("TestPost: post success!\n");
	}
	else
	{
		DEBUG("\033[0;31m	 -------------[%s, %d]------%d--------	\033[0;39m \n",__func__, __LINE__,ret);
		DEBUG("TestPost: post false!\n");
		return ret;
	}
	
	curl_easy_cleanup(hnd);
	hnd = NULL;
	curl_formfree(post1);
	post1 = NULL;

	fseek (fp , 0 , SEEK_END);
	lSize = ftell (fp);
	if(lSize < 2000)
	{
		DEBUG("TestPost: write authFile false!\n");
		return FILEERROR;
	}

    	fclose(fp);
	return (int)ret;
}

int get_auth_file()
{
	 int ret;
	 c2v_info c2vParam;
	
	 
	 Cmder::system( "mount -t tmpfs -o size=5M tmpfs /face");
	 Cmder::system( "cp auth/tmp.c2v /face;cp auth/hasp_update-uclibcnew-35226 /face");
	 
	 
	 Cmder::system("cd /face;export HASPUSER_PREFIX=/face;export HASPUSER_CLUSTERS=1000;./hasp_update-uclibcnew-35226 f  printfinger.c2v");

	
	char authpath[20] = "/face/tmp.c2v";
	char filepath[30] = "/face/printfinger.c2v";

	ret = read_c2v(filepath,&c2vParam);
	if(ret == 0)
	{
		DEBUG("read printfinger.c2v success!\n");
	}
	else
	{
		DEBUG("read printfinger.c2v fail!\n");
		return -1;
	}

	
	 ret = postUrl(authpath,&c2vParam);
	 if(ret == 0)
	 {
		 DEBUG("postUrl and get authFile.v2c success!!!\n");
	 }
	 else
	 {
		 DEBUG("postUrl and get authFile.v2c fail!!!\n");
		 return -1;
	 }
	 
	 
	write_v2c(authpath);

	return ret;
}

