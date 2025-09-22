#ifndef __ZIPDDNS_H__
#define __ZIPDDNS_H__

#include <iostream>
#include "comm_funcs.h"
namespace  DYNDNS_ERR
{
	typedef enum _E_DYNDNS_ERR_CODE_
	{
		DYNDNS_ERR_OK = 0,			/*脣炉脙脽15min潞贸脭脵脰麓脨脨赂眉脨脗拢卢(nochg 潞脥good)*/
		DYNDNS_ERR_DNS,
		DYNDNS_ERR_SOCKET,
		DYNDNS_ERR_CONNECT,
		DYNDNS_ERR_CONNECT_TIMEOUT,
		DYNDNS_ERR_CONNECT_IP_TIMEOUT = 5,
		DYNDNS_ERR_CONNECT_DDNS_TIMEOUT,
		DYNDNS_ERR_GETSOCKOPT,
		DYNDNS_ERR_SETSOCKOPT,
		DYNDNS_ERR_SELECT,
		DYNDNS_ERR_SEND = 10,
		DYNDNS_ERR_SEND_TIMEOUT,
		DYNDNS_ERR_RECEIVE,
		DYNDNS_ERR_RECEIVE_TIMEOUT,
		DYNDNS_ERR_HTTPGET,
		DYNDNS_ERR_badauth = 15,     // invalid id or pw, stop update
		DYNDNS_ERR_nohost,           // host name is not exist, stop update
		DYNDNS_ERR_nohostuser,
		DYNDNS_ERR_abuse,            // hostname exist but blocked, stop update
		DYNDNS_ERR_911,             // fatal dns service error, try 1 hour later
		DYNDNS_ERR_badsys = 20,
		DYNDNS_ERR_badagent,
		DYNDNS_ERR_not_donator,      // not donator, stop update
		DYNDNS_ERR_not_fqdn,         // not fully-qualified domain name, stop update
		DYNDNS_ERR_not_yours,        // host exist but under different account
		DYNDNS_ERR_numhost = 25,     // too many or too few hosts found, stop update
		DYNDNS_ERR_dnserr,           // dns service error, try 1 hour later
		DYNDNS_ERR_IP_RESPONSE,
		DYNDNS_ERR_UNKNOWN,
		DYNDNS_ERR_MAX,
	} E_DYNDNS_ERR_CODE_;

}
typedef enum
{
	QACT001 = 1,
	QACT002 = 2,
	QACT003 = 3,
	QACT004 = 4,
	QACT005 = 5,

	QACT020 = 20,
	QACT030 = 30,
	QACT100 = 100,
	QACT300 = 300,
	QACT301 = 301,
	QACT302 = 302,
	QACT303 = 303,
	QACT364 = 364,
	QACT390 = 390,
	QACT500 = 500,
	QACT560 = 560,
	QACT561 = 561,
	QACT562 = 562,
	QACT563 = 563
}Zip_Cmd_E;

typedef struct
{
	char serialId[16];
	char zipPwd[16];
	char emailAddr[64];
	char firmware[64];
	char zmsgId[32];	//需要保存的参数，初始化为0
	int  utime;			//需要保存的参数，初始化为30
}ZipDDNS_Param_t;

typedef struct
{
	char zresult[64];
	char zheader[128];
	char ztext[256];
	char zcmd[16];
	char zbeep;
	char zConnectFlag;//0,failed, 1,success
	char zmsgId[32];
	int  utime;
}ZipMsgHandler_t;

typedef void (*ZIPGETPARAMCB)(ZipDDNS_Param_t*, void* pUserHandler);
typedef void (*ZIPHANDLERMSGCB)(ZipMsgHandler_t* pmsg, void* pUserHandler);

typedef struct
{
	ZIPGETPARAMCB zipGetParamCB;
	ZIPHANDLERMSGCB zipHandlMsgCB;
	void* pUserHandler;
}ZipStartParam_t;

namespace zipddns
{
#define ZIP_HTTP_FORMAT \
        "GET /update2/?" \
        "serial=%s&" \
        "password=%s&" \
        "email=%s&" \
        "firmware=%s&" \
        "msgid=%s " \
        "HTTP/1.0\r\n" \
        "Accept: */*\r\n" \
        "Accept-Language: zh-cn\r\n" \
        "Host: %s\r\n" \
        "Connection: Keep-Alive\r\n\r\n" 

inline char& sleepflag()
{
	static char sleepflag = 1;
	return sleepflag;
}

inline char& gZipUpdateFlag()
{
	static char gZipUpdateFlag = 1;
	return gZipUpdateFlag;
}

inline int ZipRecvHttpMsg(int zfd,char *recbuf)
{
	char httptmp[1024] = {0};
	int offset = 0, headlen = 0, bodylen = 0, tmplen= 0, ret;
	char *tmp,*end ;
	while(1)
	{
		ret = ReadPartialData(zfd, &httptmp[offset], 100, 20);/*����ʱ�������� */
		if(ret <= 0)
		{
			if(errno == EINTR)
				continue;

			printf("<%s>:(%d)\n",__FUNCTION__,__LINE__);
			break;
		}

		printf("<%s>:(%d),head:%s \n",__FUNCTION__,__LINE__, httptmp);

		offset += ret;
		tmp = strcasestr(httptmp, "\r\n\r\n") ;
		if(tmp == NULL)
		{
			if(offset  > 900)
			{
				printf("<%s>:(%d), recv httphead error, offset=%d\n",__FUNCTION__,__LINE__,offset);
				printf("<%s>:(%d),head:%s \n",__FUNCTION__,__LINE__, httptmp);
				break;
			}
			continue;
		}
		else
		{
			end = tmp+4;
		}
		// printf("httptmp1 : %s\n", httptmp);
		headlen = end - httptmp ; 
		tmp = strcasestr(httptmp,"Content-Length:");
		if(tmp != NULL)
		{
			bodylen = atoi(tmp + strlen("Content-Length: "));
		}
		else
			bodylen = 512;
		
		strncpy(recbuf, end , offset-headlen);
		tmplen =  bodylen - (offset-headlen) ;
		memset(httptmp,0,sizeof(httptmp));
		if(tmplen > 0 && tmplen < 1024 - tmplen)
		{
RECAG:
			ret = ReadPartialData(zfd, httptmp, tmplen, 20);/*����ʱ�������� */
			printf("httptmp : %s\n", httptmp);
			if(ret <= 0)
			{
				if(errno == EINTR)
					goto RECAG;
				break;
			}
		}
		strcat(recbuf,httptmp);
		return 0;
	}
	return -1;
}

inline int GetSpecStr(const char *spec, const char *strbuf, char *destbuf, int destlen)
{
	char *st = NULL,*et = NULL;
	int  speclen = strlen(spec) ;
	int  len = 0;
	st = strcasestr((char*)strbuf, spec);
	if(st != NULL)
	{
		st += speclen + 1;
		et = strcasestr(st, spec);
		if(et == NULL)
		{
			printf("<%s>:(%d), \n",__FUNCTION__,__LINE__);
			return -1;
		}
		len = et - st - 2;
		if(len < destlen && len > 0)
			strncpy(destbuf, st, len);
		else
		{
			printf("<%s>:(%d), msglen=%d\n",__FUNCTION__,__LINE__,len);
			return -1;
		}
	}
	else
	{
		printf("<%s>:(%d), \n",__FUNCTION__,__LINE__);
		return -1;
	}
	return 0;
}

inline int MsgHandlerZip(char *pmsg, ZipStartParam_t *pst)
{
	ZipMsgHandler_t zipmsg = {0};
	char result[64]   = {0};
	char serialNo[32] = {0};
	char zbeep[4]     = {0};
	char zupTime[4]   = {0};
	int val = 0,  ret = 1  ;
	zipmsg.zConnectFlag = 1;

	val = GetSpecStr("dnsresult", (const char *)pmsg, result, sizeof(result));
	if(val == 0)
	{
		if(strcmp(result,"Record Created") == 0 || strcmp(result,"Password Required") == 0
		   || strcmp(result,"Registration Expired") == 0 || strcmp(result,"Invalid Password") == 0
		   || strcmp(result,"Invalid Parameters") == 0)
			ret = 0;
		strcpy(zipmsg.zresult, result);
		GetSpecStr("header", (const char *)pmsg, zipmsg.zheader, sizeof(zipmsg.zheader));

		GetSpecStr("text", (const char *)pmsg, zipmsg.ztext, sizeof(zipmsg.ztext));

		GetSpecStr("cmd", (const char *)pmsg, zipmsg.zcmd, sizeof(zipmsg.zcmd));
		GetSpecStr("msgid", (const char *)pmsg, zipmsg.zmsgId, 32);
		val = GetSpecStr("utime", (const char *)pmsg, zupTime, 4);
		if(val == 0)
		{
			zipmsg.utime = atoi((const char*)zupTime);
		}

		val = GetSpecStr("beep", (const char *)pmsg, zbeep, sizeof(zbeep));
		if(val == 0)
		{
			zipmsg.zbeep = atoi((const char*)zbeep);
		}
		// pst->zipHandlMsgCB(&zipmsg, pst->pUserHandler);
	}
	else
	{
		printf("<%s>:(%d), \n",__FUNCTION__,__LINE__);
		zipmsg.zConnectFlag = 2;
	}
	pst->zipHandlMsgCB(&zipmsg, pst->pUserHandler);

	printf("<%s>:(%d), dnsresult:  %s\n",__FUNCTION__,__LINE__, result);
	return ret;
}
}


inline void *zipHandlerBody(void *pzip)
{
	ZipStartParam_t *pst = (ZipStartParam_t*)pzip;
	int  sfd = 0;
	int ret = 0;
	char sendbuf[256]  = {0};
	char recvbuf[1024] = {0};
	char count = 0;  	//zipddns::sleepflag() = 0;
	ZipDDNS_Param_t pm = {0};
	ZipMsgHandler_t zipmsg = {0};
	while(1)
	{
		if( zipddns::gZipUpdateFlag() == 0)
		{
		    sleep(3);
			continue;
        }
		if(zipddns::sleepflag())
		{
			count++;
			sleep(60);
			if(count >= pm.utime)
			{
				count = 0;
				zipddns::sleepflag() = 0;
			}
			else
			{
				continue;
			}
		}
		if(sfd <= 0)
		{
			sfd = TcpConnect("ippostcode.com", "80", 15);
			// sfd = TcpConnect("192.168.1.109", "9002", 5);
		}
		if(sfd <= 0)
		{
		    sleep(3);
			zipmsg.zConnectFlag = 0;
			pst->zipHandlMsgCB(&zipmsg, pst->pUserHandler);
			continue;
		}
		pst->zipGetParamCB(&pm,pst->pUserHandler);
		sprintf(sendbuf, ZIP_HTTP_FORMAT, pm.serialId, pm.zipPwd, pm.emailAddr,pm.firmware, pm.zmsgId, "ippostcode.com");
		printf("<%s>:(%d), send :%s\n",__FUNCTION__,__LINE__,sendbuf);
		std::cout << "in8 zipHandlerBody" << std::endl;
		ret = WriteData( sfd, sendbuf, strlen(sendbuf)+1, 20); /* ����ʱ��֤������ */
		if(ret < 0)
		{
			close(sfd);
			sfd = 0;
			continue;
		}

		memset(recvbuf, 0, 1024);
		ret = zipddns::ZipRecvHttpMsg(sfd,recvbuf);
		if(ret < 0)
		{
			close(sfd);
			sfd = 0;
			continue;
		}
        close(sfd);
		sfd = 0;
		printf("<%s>:(%d), rec=%s\n",__FUNCTION__,__LINE__, recvbuf);
		zipddns::gZipUpdateFlag() = zipddns::MsgHandlerZip(recvbuf, pst);
		if (zipddns::gZipUpdateFlag())
		{
			zipddns::sleepflag() = 1;
		}
	}
	free(pzip);
	return NULL;
}

inline void ZipDdnsStart(ZipStartParam_t *psm)
{
	ZipStartParam_t *pst = (ZipStartParam_t*)malloc(sizeof(ZipStartParam_t));
	memcpy(pst, psm, sizeof(ZipStartParam_t));
	pthread_t zid;
	CreateDetachThread(zipHandlerBody, (void*)pst, &zid);
}

inline void ZipDdnsUpdateCtrl(char flag)
{
	if (flag)
	{
		zipddns::sleepflag() = 0;
		std::cout << "sleepflag == 0 zipHandlerBody" << std::endl;
	}
	zipddns::gZipUpdateFlag() = flag;
}

inline int ZipDdnsDoUpdate(ZipDDNS_Param_t *zipDDNSInfo, ZipStartParam_t *pst)
{
	if (zipDDNSInfo == NULL || pst == NULL)
	{
		return DYNDNS_ERR::DYNDNS_ERR_UNKNOWN;
	}

	int  ret = DYNDNS_ERR::DYNDNS_ERR_OK;
	char sendbuf[256]  = {0};
	char recvbuf[1024] = {0};
	ZipDDNS_Param_t pm = {0};
	ZipMsgHandler_t zipmsg = {0};

	strcpy(pm.serialId,  zipDDNSInfo->serialId);
	strcpy(pm.zipPwd,    zipDDNSInfo->zipPwd);
	strcpy(pm.emailAddr, zipDDNSInfo->emailAddr);
	strcpy(pm.firmware,  zipDDNSInfo->firmware);
	strcpy(pm.zmsgId,    zipDDNSInfo->zmsgId);
	sprintf(sendbuf, ZIP_HTTP_FORMAT, pm.serialId, pm.zipPwd, pm.emailAddr,pm.firmware, pm.zmsgId, "ippostcode.com");
	
	int sfd = TcpConnect("ippostcode.com", "80", 15);
	// int sfd = TcpConnect("192.168.1.109", "9002", 5);
	if(sfd <= 0)
	{
		pst->zipHandlMsgCB(&zipmsg, pst->pUserHandler);
		return DYNDNS_ERR::DYNDNS_ERR_CONNECT;
	}

	do{
		printf("<%s>:(%d), send :%s\n",__FUNCTION__,__LINE__,sendbuf);
		ret = WriteData( sfd, sendbuf, strlen(sendbuf)+1, 20);
		if(ret < 0)
		{
			printf("<%s>:(%d)\n",__FUNCTION__,__LINE__);
			ret = DYNDNS_ERR::DYNDNS_ERR_SEND;
			break;
		}

		ret = zipddns::ZipRecvHttpMsg(sfd,recvbuf);
		if(ret < 0)
		{
			printf("<%s>:(%d)\n",__FUNCTION__,__LINE__);
			ret = DYNDNS_ERR::DYNDNS_ERR_RECEIVE;
			break;
		}

		printf("<%s>:(%d), rec : %s\n",__FUNCTION__,__LINE__, recvbuf);
		zipddns::MsgHandlerZip(recvbuf, pst);
	}while(0);

	if (sfd > 0)
		close(sfd);
	return DYNDNS_ERR::DYNDNS_ERR_OK;
}

#endif
