#include "comm_dbg.h"
#include "comm_funcs.h"
#include <sys/ioctl.h>                                                                                                                         
#include <boost/asio/coroutine.hpp>
#include <boost/logic/tribool.hpp>
#include <boost/assert.hpp>
#include <string.h>
#include <string>
#include <cctype>
#include "mxml-private.h"
#include "mxml.h"

/**
 * @remark
 */

#define MYNLMSG_OK(nlh,len) ((len) >= (int)sizeof(struct nlmsghdr) && \
		(int)(nlh)->nlmsg_len >= (int)sizeof(struct nlmsghdr) && \
		(int)(nlh)->nlmsg_len <= (len))

struct route_info {
	struct in_addr dstAddr;
	struct in_addr srcAddr;
	struct in_addr gateWay;
	char   ifName[IF_NAMESIZE];
};


#define GET_IP_HOST      "checkip.dyndns.org"
#define GET_IP_HOST_URL  "/"
#define GET_IP_SERV      "80"

#define GET_IP_HTTP_FORMAT   "GET http://%s%s HTTP/1.0\r\n\r\n"

#define GET_IP_HTTP_FORMAT_F \
        "GET %s " \
        "HTTP/1.1\r\n" \
        "Host: %s\r\n" \
        "User-Agent: curl/7.22.0\r\n" \
        "Accept: */*\r\n\r\n"

  
#define URMET_DDNS_HOST        "www.urmetddns.com"
#define URMET_DDNS_SERV        "80"

#define URMET_DDNS_REG_HTTP_FORMAT \
        "GET /devregister.php?" \
		"RemoteIP=%s&" \
		"LocalIP=%s&" \
		"MediaPort=%d&" \
		"HttpPort=%d&" \
		"ChannelNum=%d&" \
		"DevType=%s&" \
		"DevName=%s&" \
		"Mac=%s&" \
		"Key=%s " \
        "HTTP/1.0\r\n" \
        "Host:" "www.urmetddns.com""\r\n\r\n"

#define URMET_DDNS_UPDATE_HTTP_FORMAT \
        "GET /devupdate.php?" \
		"DevID=%s&" \
		"RemoteIP=%s&" \
		"LocalIP=%s&" \
		"MediaPort=%d&" \
		"HttpPort=%d&" \
		"ChannelNum=%d&" \
		"DevType=%s&" \
		"DevName=%s&" \
		"Mac=%s&" \
		"Key=%s " \
        "HTTP/1.0\r\n" \
        "Host:" "www.urmetddns.com""\r\n\r\n"

//Alphatech DDNS server 
#define ALPHATECH_DDNS_HOST        "www.pdvr.co"
#define ALPHATECH_DDNS_SERV        "80"

#define ALPHATECH_DDNS_REG_HTTP_FORMAT \
        "GET /devregister.php?" \
		"RemoteIP=%s&" \
		"LocalIP=%s&" \
		"MediaPort=%d&" \
		"HttpPort=%d&" \
		"ChannelNum=%d&" \
		"DevType=%s&" \
		"DevName=%s&" \
		"Mac=%s&" \
		"Key=%s " \
        "HTTP/1.0\r\n" \
        "Host:" "www.pdvr.co""\r\n\r\n"

#define ALPHATECH_DDNS_UPDATE_HTTP_FORMAT \
        "GET /devupdate.php?" \
		"DevID=%s&" \
		"RemoteIP=%s&" \
		"LocalIP=%s&" \
		"MediaPort=%d&" \
		"HttpPort=%d&" \
		"ChannelNum=%d&" \
		"DevType=%s&" \
		"DevName=%s&" \
		"Mac=%s&" \
		"Key=%s " \
        "HTTP/1.0\r\n" \
        "Host:" "www.pdvr.co""\r\n\r\n"

  
#define GTC_DDNS_HOST       "www.eye-gtc.co"
#define GTC_DDNS_SERV        "80"

#define GTC_DDNS_REG_HTTP_FORMAT \
        "GET /devregister.php?" \
        "RemoteIP=%s&" \
        "LocalIP=%s&" \
        "MediaPort=%d&" \
        "HttpPort=%d&" \
        "ChannelNum=%d&" \
        "DevType=%s&" \
        "DevName=%s&" \
        "Mac=%s&" \
        "Key=%s" \
        "HTTP/1.0\r\n" \
        "Host:" "www.eye-gtc.co""\r\n\r\n"

#define GTC_DDNS_UPDATE_HTTP_FORMAT \
        "GET /devupdate.php?" \
        "DevID=%s&" \
        "RemoteIP=%s&" \
        "LocalIP=%s&" \
        "MediaPort=%d&" \
        "HttpPort=%d&" \
        "ChannelNum=%d&" \
        "DevType=%s&" \
        "DevName=%s&" \
        "Mac=%s&" \
        "Key=%s" \
        "HTTP/1.0\r\n" \
        "Host:" "www.eye-gtc.co""\r\n\r\n"

#define	DYNDNS_IP_SERVER_CHECK_E     0
#define	DYNDNS_IP_SERVER_DYNM_E      1 
#define	DYNDNS_IP_SERVER_3322_E      2 
#define	DYNDNS_IP_SERVER_TOOLS_E     3 
#define	DYNDNS_IP_SERVER_LOREX_E     4
#define	DYNDNS_IP_SERVER_FLIR_E      5
#define	DYNDNS_IP_SERVER_URMET_E     6
#define	DYNDNS_IP_SERVER_MAX_E       7 

typedef struct {
	int   dyndns_ip_server_id;
	const char *dyndns_ip_server_name;
	const char *dyndns_ip_server_url;
}Dyndns_IP_Server_S;

Dyndns_IP_Server_S dns_ip_server_choice[] = {

	{
		DYNDNS_IP_SERVER_CHECK_E,
		"checkip.dyndns.org",
		"/",
	},

	{
		DYNDNS_IP_SERVER_DYNM_E,
		"dynamic.zoneedit.com",
		"/checkip.html",
	},
	{
		DYNDNS_IP_SERVER_3322_E,
		"members.3322.org",
		"/dyndns/getip",
	},
	{
		DYNDNS_IP_SERVER_TOOLS_E,
		"www.networksecuritytoolkit.org",
		"/nst/tools/ip.php",
	},
	{
		DYNDNS_IP_SERVER_LOREX_E,
		"dns1.lorexddns.net",
		"/nic/ipreferrer.php",
	},
	{
		DYNDNS_IP_SERVER_FLIR_E,
		"sdn.myddns-flir.com",
		"/nic/ipreferrer.php",
	},
	{
		DYNDNS_IP_SERVER_URMET_E,
		"ddns.urmet.com",
		"/myip.php",
	},

	{
		DYNDNS_IP_SERVER_MAX_E,
		NULL,
		NULL,
	},
};

S8 s8Buffer[2048] = {0};

S8 *StrToLower( S8 *ps8Str )
{
	ASSERT( ps8Str );

	S8 *ps8Tmp = ps8Str;

	while( *ps8Tmp != '\0')
	{
		*ps8Tmp = tolower( *ps8Tmp );
		ps8Tmp++;
	}

	return ps8Str;
}

S8 *StrToUpper( S8 *ps8Str )
{
	ASSERT( ps8Str );

	S8 *ps8Tmp = ps8Str;

	while( *ps8Tmp != '\0')
	{
		*ps8Tmp = toupper( *ps8Tmp );
		ps8Tmp++;
	}

	return ps8Str;
}
/*
 *@remark ??url?D?é?ü3???μ?????×a???a"%20"
 *@param ps8SrcStr ?-ê?×?·?′?(?é?ü′?????μ?×?·?′?)
 *@param ps8DesStr ±￡′??á1?μ?×?·?′??o3???(2?′?????μ?×?·?′?￡?????óé"%20"ì???)
 *@return ps8DesStr ?á1??o′???μ?ê×μ??·
 *@note ps8DesStrμ?′óD??′×??D??￡?ê1ó?ê±Dèòa×?1?′ó·à?1?ú′?????(×a??oóμ?×?·?′?′óóúμèóú?-ê?
 *	   ×?·?′?μ?3¤?è)
 */
static S8 *ReplaceUrlSpace(const S8 *ps8SrcStr,S8 *ps8DesStr)
{
	ASSERT(ps8SrcStr);
	ASSERT(ps8DesStr);
	
	const S8 *ps8SrcPos = ps8SrcStr;
	S8 *ps8DesPos = ps8DesStr;
	
	while(*ps8SrcPos!= '\0')
	{
		if(*ps8SrcPos == ' ')
		{
			*ps8DesPos++ = '%';
			*ps8DesPos++ = '2';
			*ps8DesPos++ = '0';
			ps8SrcPos++;
			continue;
		}
		*ps8DesPos++ = *ps8SrcPos++;
	}
	*ps8DesPos = '\0';
	return ps8DesStr;
}

S32 ReadHttpHeader( S32 s32SockFd, S8 *ps8Head, S32 *s32Code, S32 *s32CtentLen )
{
	ASSERT( ps8Head );

	S32 s32Ret = 0;
	U32 u32RecvLen = 0;
	S8 s8RecvBuf[2]   = {'\0'};
	S8 s8TmpHead[1024] = {'\0'}; 
	S8 s8Flag = 0;
	*s32Code = 0;

	while (1)
	{
		s32Ret = ReadData( s32SockFd, s8RecvBuf, 1, 5 );
		if(s32Ret < 0)
		{
			DBG_PRINT( LEVEL_DEBUG, "ReadData error!\n" );
			return -1;
		}

		DBG_PRINT(LEVEL_TRACE,"%c", s8RecvBuf[0]);
		switch(s8RecvBuf[0]) {
			case '\r':
				s8Flag++;
				break;
			case '\n':
				s8Flag++;
				break;
			default:
				s8Flag = 0;
				break;
		}

		strcat( ps8Head, s8RecvBuf );
		u32RecvLen += 1;
		if ( s8Flag >= 4 )   
		{
			break;
		}
		if(u32RecvLen >= 1023)
			break;
	}
	ps8Head[u32RecvLen] = '\0';
	strcpy( s8TmpHead, ps8Head );

	StrToLower( s8TmpHead );

	S8 *ps8Tmp  = s8TmpHead;
	S8 *ps8Code = NULL;

	ps8Tmp = strstr( s8TmpHead, "http/1.0 " );
	if ( !ps8Tmp ) {
		ps8Tmp = strstr( s8TmpHead, "http/1.1 " );
	}
	if ( !ps8Tmp ) {
		printf("<%s>:(%d), \n",__FUNCTION__,__LINE__);
		return -1;
	}

	ps8Tmp = ps8Tmp + strlen("http/1.0 ");
	ps8Code = strsep( &ps8Tmp, " " );
	*s32Code = atoi( ps8Code );

	S8 *ps8CtenLen = NULL;
	ps8Tmp = strcasestr( ps8Tmp, "content-length" );
	if ( !ps8Tmp )
	{
		DBG_PRINT( LEVEL_DEBUG, "no content length!\n" );
		return -2;
	}

	ps8CtenLen = strsep( &ps8Tmp, ":" );
	ps8CtenLen = ps8Tmp;
	*s32CtentLen = atoi( ps8CtenLen );

	return u32RecvLen;
}

static int do_parse_my_ip_address(char *rsp_data, char *ip)
{
	int ip1 = 0, ip2 = 0, ip3 = 0, ip4 = 0;
	int count;
	char *p_ip;
	char *p_current_str = rsp_data;
	int found;
	char new_ip_str[16];

	if ( rsp_data == NULL)
	{
		return  -1;
	}

	found = -1;
	do
	{
		p_ip = strpbrk(p_current_str, "0123456789");
		if (p_ip != NULL)
		{
			count = sscanf(p_ip, "%d.%d.%d.%d", &ip1, &ip2, &ip3, &ip4);
			if (count != 4 ||
					ip1 <= 0 || ip1 > 255 ||
					ip2 < 0 || ip2 > 255 ||
					ip3 < 0 || ip3 > 255 ||
					ip4 < 0 || ip4 > 255 )
			{
				p_current_str = p_ip + 1;
			}
			else
			{
				found = 1;
				break;
			}
		}
	}
	while(p_ip != NULL);

	if (found)
	{
		snprintf(new_ip_str, 16, "%d.%d.%d.%d", ip1, ip2, ip3, ip4);
		if (strcmp(new_ip_str, "0.0.0.0") == 0)
			return -1;

		if (strcmp(new_ip_str, ip) != 0)
			memcpy(ip, new_ip_str, 16);

		return 0;
	}

	return -1;
}

S32 Select( S32 sockfd, S32 sec, S16 stat )
{
	S32       n = 0; 
	S32       error = errno;
	socklen_t len;
	fd_set    fs;
	struct timeval timeout;

//	ASSERT( sockfd >= 0 );
	if ( sockfd < 0 )
		return -1;

	timeout.tv_sec  = sec;
	timeout.tv_usec = 0;
	FD_ZERO(&fs);
	FD_SET(sockfd, &fs);

	switch(stat)
	{
		case READ_STATUS:
			n = select( sockfd+1, &fs, 0, 0, &timeout );
			break;
		case WRITE_STATUS:
			n = select( sockfd+1, 0, &fs, 0, &timeout );
			break;
		case EXCPT_STATUS:
			n = select( sockfd+1, 0, 0, &fs, &timeout );
			break;
	}

	if (0 == n)
	{
		if ( READ_STATUS == stat )
		{
			DBG_PRINT(LEVEL_INFO, "IO read time out!\n");
		}
		else if ( WRITE_STATUS == stat )
		{
			DBG_PRINT(LEVEL_INFO, "IO write time out!\n");
		}
		return -1;
	}
	else if ( n > 0 )
	{
		if (FD_ISSET(sockfd, &fs))
		{
			len = sizeof(error);
			if (getsockopt(sockfd, SOL_SOCKET, SO_ERROR, &error, &len) < 0)
			{
				DBG_PRINT(LEVEL_ERR, "%s\n", strerror(error));
				return -1;
			}

			if (error)
			{
				DBG_PRINT(LEVEL_ERR, "%s\n", strerror(error));
				return -1;
			}
		}
	}
	else 
	{
		DBG_PRINT(LEVEL_ERR, "%s\n", strerror(error));
		return -1;
	}

	return n;
}


S32 SendTimeOut( S32 s32SockFd, S8 *pu8Buffer, S32 s32Size, S32 s32Sec)
{           
	S32 s32Ret;
    S16 s16Stat = WRITE_STATUS;

    if ( Select( s32SockFd, s32Sec, s16Stat) < 0 )
    {
        return -1;
    }

	s32Ret = send( s32SockFd, pu8Buffer, s32Size, 0);
	if ( s32Ret < 0 )
	{
		if( errno == EINTR )
		{
			return 0;
		}
		DBG_PRINT( LEVEL_ERR, "%s\n", strerror(errno));
		return -1;
	}

	return s32Ret;
}

S32 RecvTimeOut( S32 s32SockFd, S8 *pu8Buffer, S32 s32Size, S32 s32Sec)
{           
	S32 s32Ret;
	S16 s16Stat = READ_STATUS;

	if ( Select( s32SockFd, s32Sec, s16Stat) < 0 )
	{
		DBG_PRINT(LEVEL_ERR, "select err!\n");
		return -1;
	}

	s32Ret = recv( s32SockFd, pu8Buffer, s32Size, 0);
	if ( s32Ret <= 0 )
	{
		if ( 0 == s32Ret )
		{
			DBG_PRINT(LEVEL_ERR, "Connect rest by peer!\n");
		}
		else
		{
			DBG_PRINT(LEVEL_ERR, "%s\n", strerror(errno));
		}
		return -1;
	}
	return s32Ret;
}

S32 GetMyIpAddr(S8 *ps8MyIp, DEV_INFO_S *pDinfo)
{
	S8  s8ReqStr[128]  = {0};
    S8 s8HeaderStr[1024] = {0};
    S8  *s8RspStr = NULL;
    S8  *ptmp= NULL;
	S32 code    = 200  ; 
	S32 rsp_len = 0;

	S32 s32SockFd = -1;
	S32 i =0;
	const char *ip_server;
	const char *ip_server_url;

	for(i = 0; i < DYNDNS_IP_SERVER_MAX_E; i++)
	{
		ip_server     = dns_ip_server_choice[i].dyndns_ip_server_name;
		ip_server_url = dns_ip_server_choice[i].dyndns_ip_server_url; 
		DBG_PRINT(LEVEL_INFO,"i=%d, server:%s\n",i,ip_server);
		if(pDinfo->s8UrMetDdnsFlag == 1)
		{
			if(i == DYNDNS_IP_SERVER_URMET_E)
			{
				if ( (s32SockFd = TcpConnect( ip_server, GET_IP_SERV, 10 )) < 0 ) 
				{
					continue;
				}
				snprintf(s8ReqStr, sizeof(s8ReqStr), GET_IP_HTTP_FORMAT, 
						ip_server, ip_server_url);
			}
			else
			{
				continue;
			}
		}
		else
		{
			if(i > 3 && i != DYNDNS_IP_SERVER_URMET_E)
			{
				if ( (s32SockFd = TcpConnect( ip_server, "8245", 10 )) < 0 ) 
				{
					continue;
				}

				snprintf(s8ReqStr, sizeof(s8ReqStr), GET_IP_HTTP_FORMAT_F, 
						ip_server_url, ip_server);
			}
			else
			{
				if ( (s32SockFd = TcpConnect( ip_server, GET_IP_SERV, 10 )) < 0 ) 
				{
					continue;
				}
				snprintf(s8ReqStr, sizeof(s8ReqStr), GET_IP_HTTP_FORMAT, 
						ip_server, ip_server_url);
			}
		}
		DBG_PRINT(LEVEL_INFO,"reqmsg :%s\n",s8ReqStr);

		if ( WriteData( s32SockFd, s8ReqStr, strlen(s8ReqStr), 20 ) < 0 ) {
			close(s32SockFd);
			DBG_PRINT(LEVEL_INFO,"writeerror\n");
			continue;
		}
		memset(s8HeaderStr,0,sizeof(s8HeaderStr));
		if ( (ReadHttpHeader(s32SockFd, s8HeaderStr, &code, &rsp_len) < 0)&& (code != 200) ) {
			close(s32SockFd);
			continue;
		}
		if(rsp_len <= 0)
		{
			rsp_len = 128;
			s8RspStr = new char[rsp_len];
			memset(s8RspStr, 0, rsp_len);
			if ( (rsp_len = RecvTimeOut( s32SockFd, s8RspStr, rsp_len, 10 )) < 0 ) {
				close(s32SockFd);
				DBG_PRINT(LEVEL_INFO,"readerror\n");
				delete s8RspStr;
				s8RspStr = NULL;
				continue;
			}
		}
		else if(rsp_len < 64)
		{
			s8RspStr = new char[rsp_len];
			memset(s8RspStr, 0, rsp_len);
			if ( ReadData( s32SockFd, s8RspStr, rsp_len, 20 ) < 0 ) {
				close(s32SockFd);
				DBG_PRINT(LEVEL_INFO,"readerror\n");
				delete s8RspStr;
				s8RspStr = NULL;
				continue;
			}
		}
		else
		{
			if(rsp_len > 1024)
				rsp_len = 1024;

			s8RspStr = new char[rsp_len];
			memset(s8RspStr, 0, rsp_len);
			if ( ReadData( s32SockFd, s8RspStr, rsp_len, 20 ) < 0 ) {
				close(s32SockFd);
				DBG_PRINT(LEVEL_INFO,"readerror\n");
				delete s8RspStr;
				s8RspStr = NULL;
				continue;
			}
			DBG_PRINT(LEVEL_INFO,"recv=%s\n len=%d\n",s8RspStr, rsp_len);
			if(strlen(s8RspStr) > 32)
			{
				ptmp = strcasestr(s8RspStr, "Current IP Address");
				if(ptmp != NULL)
				{
					strcpy(s8RspStr, ptmp);
				}
				else
				{
					delete s8RspStr;
					s8RspStr = NULL;
					close(s32SockFd);
					continue;
				}
			}
		}

		close(s32SockFd);
		if(i > 3)
		{
			if ( (rsp_len < 4) || strlen(s8RspStr) > 100 ||
					(do_parse_my_ip_address(s8RspStr, ps8MyIp) < 0))
			{
				DBG_PRINT(LEVEL_INFO,"Request Ip address failed! Ip Server response error!");
				delete s8RspStr;
				s8RspStr = NULL;
				continue;
			}
		}
		else
		{
			if ( (rsp_len < 4) ||strlen(s8RspStr) > 100 ||  (do_parse_my_ip_address(s8RspStr, ps8MyIp) < 0))
			{
				DBG_PRINT(LEVEL_INFO,"Request Ip address failed! Ip Server response error!");
				delete s8RspStr;
				s8RspStr = NULL;
				continue;
			}
		}

		if(NULL != s8RspStr) {
			delete s8RspStr;
			s8RspStr = NULL;
			DBG_PRINT(LEVEL_INFO,"my wan ip:%s\n",ps8MyIp);
			return 0;
		}
	}
	return -1;
}

S32 Ddns_Register(DEV_INFO_S *pstDevInfo, S32 *s32Result, S8 *ps8DevID)
{
	ASSERT(pstDevInfo);
	ASSERT(s32Result);
	ASSERT(ps8DevID);

	S32 s32SockFd = -1;
	const S8 *ps8Result = NULL;
	S8 s8MyIp[16] = {0};
	S8 s8DesStr[128] = {0};

	if (GetMyIpAddr(s8MyIp, pstDevInfo) < 0)
	{
		return 27;
	}

	DBG_PRINT(LEVEL_DEBUG, "my ip is: %s\n", s8MyIp);
  
    
	if ( pstDevInfo->s8UrMetDdnsFlag == 1)
	{
		if ( (s32SockFd = TcpConnect( URMET_DDNS_HOST, URMET_DDNS_SERV, 10 )) < 0 ) {
			return 1;

		}
		snprintf(s8Buffer, sizeof(s8Buffer), URMET_DDNS_REG_HTTP_FORMAT,
				s8MyIp, 
				pstDevInfo->ps8LocalIP, pstDevInfo->u16MediaPort, 
				pstDevInfo->u16HttpPort, pstDevInfo->u32ChannelNum,
				pstDevInfo->ps8DevType, ReplaceUrlSpace(pstDevInfo->ps8DevName,s8DesStr),
				pstDevInfo->ps8DevMac, pstDevInfo->ps8DevKey );

	}
	else if(pstDevInfo->s8AlphatechDdnsFlag == 1)
	{
		if ( (s32SockFd = TcpConnect( ALPHATECH_DDNS_HOST, ALPHATECH_DDNS_SERV, 10 )) < 0 ) {
			return 1;
		}
		snprintf(s8Buffer, sizeof(s8Buffer), ALPHATECH_DDNS_REG_HTTP_FORMAT,
				s8MyIp, 
				pstDevInfo->ps8LocalIP, pstDevInfo->u16MediaPort, 
				pstDevInfo->u16HttpPort, pstDevInfo->u32ChannelNum,
				pstDevInfo->ps8DevType, ReplaceUrlSpace(pstDevInfo->ps8DevName,s8DesStr),
				pstDevInfo->ps8DevMac, pstDevInfo->ps8DevKey );

	}
    else if(1 == pstDevInfo->s8GtcDdnsFlag) //GTC DDNS
    {
        if ((s32SockFd = TcpConnect(GTC_DDNS_HOST, GTC_DDNS_SERV, 10)) < 0 ) {
            return 1;
        }
        snprintf(s8Buffer, sizeof(s8Buffer), GTC_DDNS_REG_HTTP_FORMAT,
                s8MyIp,
                pstDevInfo->ps8LocalIP, pstDevInfo->u16MediaPort,
                pstDevInfo->u16HttpPort, pstDevInfo->u32ChannelNum,
                pstDevInfo->ps8DevType, ReplaceUrlSpace(pstDevInfo->ps8DevName,s8DesStr),
                pstDevInfo->ps8DevMac, pstDevInfo->ps8DevKey );
    }
    DBG_PRINT(LEVEL_TRACE,"request string: %s\n", s8Buffer);
    printf("send buffer = %s\n", s8Buffer);
	if ( WriteData( s32SockFd, s8Buffer, strlen(s8Buffer), 20 ) < 0 ) {
		close(s32SockFd);
		return 11;
	}

	S32 code = 0, rsp_len = 0;
	memset(s8Buffer, 0, sizeof(s8Buffer));
	if(ReadHttpHeader(s32SockFd, s8Buffer, &code, &rsp_len) < 0)
	{
		close(s32SockFd);
		return 13;
	}
	if(strcasestr(s8Buffer,"200 OK") == NULL )
	{
		close(s32SockFd);
		DBG_PRINT(LEVEL_ERR, "response string: %s\n", s8Buffer);
		return 13;
	}
	if ( ReadData( s32SockFd, s8Buffer, rsp_len, 20 ) < 0 ) {
		close(s32SockFd);
		return 13;
	}
	s8Buffer[rsp_len] = '\0';
	DBG_PRINT(LEVEL_TRACE, "response string: %s\n", s8Buffer);
    //printf("receive buffer = %s\n", s8Buffer);

	mxml_node_t *tree, *root, *node;
	tree = mxmlLoadString(NULL, s8Buffer, MXML_NO_CALLBACK);
	root = mxmlFindElement(tree, tree, "response", "command", NULL, MXML_DESCEND);
	if (!root) {
		DBG_PRINT(LEVEL_INFO, "root is NULL!\n");
		close(s32SockFd);
		return 14;
	}
	node = mxmlFindElement(root, root, "result", NULL, NULL, MXML_DESCEND);
	if (!node) {
		DBG_PRINT(LEVEL_INFO, "node is NULL!\n");
		close(s32SockFd);
		return 14;
	}

	ps8Result = mxmlElementGetAttr(node, "code");
	if (!ps8Result) {
		close(s32SockFd);
		return 14;
	}
	*s32Result = atoi(ps8Result);
	DBG_PRINT(LEVEL_DEBUG, "s32Result = %d\n", *s32Result);

	node = mxmlFindElement(root, root, "DevID", NULL, NULL, MXML_DESCEND);
	if (!node) {
		DBG_PRINT(LEVEL_INFO, "node is NULL!\n");
		close(s32SockFd);
		return 14;
	}
	strncpy(ps8DevID, node->child->value.text.string, 20);
	DBG_PRINT(LEVEL_DEBUG,"DevID = %s\n", ps8DevID);

	mxmlDelete(tree);
	close(s32SockFd);

	return 0;
}

S32 Ddns_Update(DEV_INFO_S *pstDevInfo, S32 *s32Result, S8 *ps8DevID)
{
	ASSERT(pstDevInfo);
	ASSERT(s32Result);
	ASSERT(ps8DevID);
	S32 s32SockFd = -1;
	const S8 *ps8Result = NULL;
	S8 s8MyIp[16] = {0};
	S8 s8DesStr[128] = {0};

	if (GetMyIpAddr(s8MyIp, pstDevInfo) < 0)
	{
		return 27;
	}

	DBG_PRINT(LEVEL_DEBUG, "my ip is: %s\n", s8MyIp);

	  
	if ( pstDevInfo->s8UrMetDdnsFlag == 1)
	{
		if ( (s32SockFd = TcpConnect( URMET_DDNS_HOST, URMET_DDNS_SERV, 10 )) < 0 ) {
			return 1;

		}
		snprintf(s8Buffer, sizeof(s8Buffer), URMET_DDNS_UPDATE_HTTP_FORMAT,
				pstDevInfo->ps8DevID, s8MyIp, 
				pstDevInfo->ps8LocalIP, pstDevInfo->u16MediaPort, 
				pstDevInfo->u16HttpPort, pstDevInfo->u32ChannelNum,
				pstDevInfo->ps8DevType, ReplaceUrlSpace(pstDevInfo->ps8DevName,s8DesStr),
				pstDevInfo->ps8DevMac, pstDevInfo->ps8DevKey );
	}
	else if ( pstDevInfo->s8AlphatechDdnsFlag == 1)
	{
		if ( (s32SockFd = TcpConnect( ALPHATECH_DDNS_HOST, ALPHATECH_DDNS_SERV, 10 )) < 0 ) {
			return 1;

		}
		snprintf(s8Buffer, sizeof(s8Buffer), ALPHATECH_DDNS_UPDATE_HTTP_FORMAT,
				pstDevInfo->ps8DevID, s8MyIp, 
				pstDevInfo->ps8LocalIP, pstDevInfo->u16MediaPort, 
				pstDevInfo->u16HttpPort, pstDevInfo->u32ChannelNum,
				pstDevInfo->ps8DevType, ReplaceUrlSpace(pstDevInfo->ps8DevName,s8DesStr),
				pstDevInfo->ps8DevMac, pstDevInfo->ps8DevKey );
	}
    else if(1 == pstDevInfo->s8GtcDdnsFlag) //GTC DDNS
    {
        if ((s32SockFd = TcpConnect( GTC_DDNS_HOST, GTC_DDNS_SERV, 10 )) < 0 ) {
            printf("Tcp connnect failed ..........\n");
            return 1;
        }
        snprintf(s8Buffer, sizeof(s8Buffer), GTC_DDNS_UPDATE_HTTP_FORMAT,
                pstDevInfo->ps8DevID, s8MyIp,
                pstDevInfo->ps8LocalIP, pstDevInfo->u16MediaPort,
                pstDevInfo->u16HttpPort, pstDevInfo->u32ChannelNum,
                pstDevInfo->ps8DevType, ReplaceUrlSpace(pstDevInfo->ps8DevName,s8DesStr),
                pstDevInfo->ps8DevMac, pstDevInfo->ps8DevKey );        
    }
	DBG_PRINT(LEVEL_TRACE,"request string: %s\n", s8Buffer);
    //printf("Send s8Buffer = %s\n", s8Buffer);
	if ( WriteData( s32SockFd, s8Buffer, strlen(s8Buffer), 20 ) < 0 ) {
		close(s32SockFd);
		return 11;
	}

	S32 code = 0, rsp_len = 0;
	memset(s8Buffer, 0, sizeof(s8Buffer));
	if(ReadHttpHeader(s32SockFd, s8Buffer, &code, &rsp_len) < 0)
	{
		close(s32SockFd);
		return 13;
	}
	
	if(strcasestr(s8Buffer,"200 OK") == NULL )
	{
		close(s32SockFd);
		DBG_PRINT(LEVEL_ERR, "response string: %s\n", s8Buffer);
		return 13;
	}
	if ( ReadData( s32SockFd, s8Buffer, rsp_len, 20 ) < 0 ) {
		close(s32SockFd);
		return 13;
	}
	s8Buffer[rsp_len] = '\0';
	DBG_PRINT(LEVEL_TRACE,"response string: %s\n", s8Buffer);
    //printf("......... Reve s8Buffer = %s\n", s8Buffer);

	mxml_node_t *tree, *root, *node;
	tree = mxmlLoadString(NULL, s8Buffer, MXML_NO_CALLBACK);
	root = mxmlFindElement(tree, tree, "response", "command", NULL, MXML_DESCEND);
	if (!root) {
		DBG_PRINT(LEVEL_INFO,"root is NULL!\n");
		close(s32SockFd);
		return 14;
	}
	node = mxmlFindElement(root, root, "result", NULL, NULL, MXML_DESCEND);
	if (!node) {
		DBG_PRINT(LEVEL_INFO,"node is NULL!\n");
		close(s32SockFd);
		return 14;
	}

	ps8Result = mxmlElementGetAttr(node, "code");
	if (!ps8Result) {
		close(s32SockFd);
		return 14;
	}
	*s32Result = atoi(ps8Result);
	DBG_PRINT(LEVEL_DEBUG,"s32Result = %d\n", *s32Result);

	node = mxmlFindElement(node, root, "DevID", NULL, NULL, MXML_DESCEND);
	if (!node || !node->child) {
		DBG_PRINT(LEVEL_DEBUG,"node is NULL!\n");
		close(s32SockFd);
		return 14;
	}
	DBG_PRINT(LEVEL_DEBUG,"--------DevID = %s\n", ps8DevID);
	strncpy(ps8DevID, node->child->value.text.string, 20);
	DBG_PRINT(LEVEL_DEBUG,"DevID = %s\n", ps8DevID);

	mxmlDelete(tree);
	close(s32SockFd);

	return 0;
}

S32 base64(const void *in, unsigned int inlen, char *out)
{
	static char _base64[] = 
		"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+ /";
	char *p;
	unsigned int  c, i;
	unsigned char *q;
	p = out;
	q = (unsigned char *)in;
	
	if(!in || !out) return -1;

	for(i = 0; i < inlen;) {
		c = q[i ++];
		c *= 256;
		if(i < inlen) c += q[i];
		i ++;
		c *= 256;
		if(i < inlen) c += q[i];
		i ++;
		p[0] = _base64[(c & 0x00fc0000) >> 18];
		p[1] = _base64[(c & 0x0003f000) >> 12];
		p[2] = _base64[(c & 0x00000fc0) >> 6];
		p[3] = _base64[(c & 0x0000003f) >> 0];
		if(i > inlen) p[3] = '=';
		if(i > inlen + 1) p[2] = '=';
		p += 4;
	}
	*p = 0;
	return strlen(out);
}

S32 GetIpAndNetMask( U8 *pu8IpAddr, U8 *pu8NetMask, const S8 *ps8IfName )
{
    S32 s32SockFd = -1;
    S32 s32Num    = 0;
    S32 i = 0;
    S8  s8Buff[BUFSIZ];
    struct ifconf conf;
    struct ifreq *ifr;
    struct sockaddr_in *sin;

    ASSERT( pu8IpAddr && ps8IfName);
    //printf("<%s>:(%d), intfname:%s\n",__FUNCTION__,__LINE__,ps8IfName);

    if ( ( s32SockFd = socket(PF_INET, SOCK_DGRAM, 0) ) < 0)
    {
        DBG_PRINT( LEVEL_INFO,"socket: %s\n", strerror(errno) );
        return -1;
    }
    memset(&conf, 0, sizeof(conf));
    conf.ifc_len = BUFSIZ;
    conf.ifc_buf = s8Buff;
    if( ioctl( s32SockFd, SIOCGIFCONF, &conf) == -1 )
    {
        DBG_PRINT( LEVEL_INFO,"ioctl: %s\n", strerror(errno) );
        close( s32SockFd );
        s32SockFd = -1;
        return -1;
    }

    s32Num = conf.ifc_len / sizeof(struct ifreq);
    ifr = conf.ifc_req;
     
    for (i = 0; i < s32Num; i++ )
    {
        sin = (struct sockaddr_in *)(&ifr->ifr_addr );
        if ( ioctl( s32SockFd, SIOCGIFFLAGS, ifr) == -1 )
        {
            DBG_PRINT( LEVEL_INFO,"ioctl get ip address: %s\n", strerror(errno) );
            close( s32SockFd );
            s32SockFd = -1;
            return -1;
        }

        if ( ((ifr->ifr_flags & IFF_LOOPBACK) == 0) && 
                (ifr->ifr_flags & IFF_UP) && 
                (strcmp(ifr->ifr_name, ps8IfName) == 0) )
        {
            pu8IpAddr[0] = (sin->sin_addr.s_addr)       & 0xFF;
            pu8IpAddr[1] = (sin->sin_addr.s_addr) >> 8  & 0xFF;
            pu8IpAddr[2] = (sin->sin_addr.s_addr) >> 16 & 0xFF;
            pu8IpAddr[3] = (sin->sin_addr.s_addr) >> 24 & 0xFF;
        }
        ifr++;
    }

    //DBG_PRINT( LEVEL_DEBUG, "IpAddress = %03d.%03d.%03d.%03d\n", pu8IpAddr[0], pu8IpAddr[1], pu8IpAddr[2], pu8IpAddr[3]);

     
    if ( pu8NetMask )
    {
        sin = (struct sockaddr_in *)(&ifr->ifr_addr);
        strcpy(ifr->ifr_name, ps8IfName);
        if ( ioctl( s32SockFd, SIOCGIFNETMASK, ifr ) == -1 )
        {
            DBG_PRINT( LEVEL_INFO,"ioctl get netmask: %s\n", strerror(errno) );
            close( s32SockFd );
            s32SockFd = -1;
            return -1;
        }

        pu8NetMask[0] = (sin->sin_addr.s_addr)       & 0xFF;
        pu8NetMask[1] = (sin->sin_addr.s_addr) >> 8  & 0xFF;
        pu8NetMask[2] = (sin->sin_addr.s_addr) >> 16 & 0xFF;
        pu8NetMask[3] = (sin->sin_addr.s_addr) >> 24 & 0xFF;

//      DBG_PRINT( LEVEL_DEBUG, "pu8NetMask = %03d.%03d.%03d.%03d\n", pu8NetMask[0], pu8NetMask[1], pu8NetMask[2], pu8NetMask[3]);
    }
    close( s32SockFd );
    s32SockFd = -1;
    return 0;
}


S32 ReadNlSock( S32 sockFd, S8 *bufPtr, S32 seqNum, S32 pId)
{
    struct nlmsghdr *nlHdr;
    S32 readLen = 0, msgLen = 0;
    do
    {
        if( ( readLen = recv(sockFd, bufPtr, BUFSIZE - msgLen, 0) ) < 0 )
        {
            DBG_PRINT(LEVEL_ERR, "socket read: %s\n", strerror(errno));
            return -1;
        }

        nlHdr = (struct nlmsghdr *)bufPtr;
        if ( (MYNLMSG_OK(nlHdr, readLen) == 0) || (nlHdr->nlmsg_type == NLMSG_ERROR))
        {
            DBG_PRINT(LEVEL_ERR, "Error in recieved packet: %s\n", strerror(errno));
            return -1;
        }

        if ( nlHdr->nlmsg_type == NLMSG_DONE )
        {
            break;
        }
        else
        {
            bufPtr += readLen;
            msgLen += readLen;
        }
        if ( (nlHdr->nlmsg_flags & NLM_F_MULTI) == 0)
        {
            break;
        }
    } while((nlHdr->nlmsg_seq != (U32)seqNum) || (nlHdr->nlmsg_pid != (U32)pId));

    return msgLen;
}


S32 ParseRoutes(struct nlmsghdr *nlHdr, struct route_info *rtInfo, U8 *pu8GateWay, const S8 *ps8IfName)
{
    struct rtmsg *rtMsg;
    struct rtattr *rtAttr;
    S32 rtLen;
    bool bHasGateWay = false;

    rtMsg = (struct rtmsg *)NLMSG_DATA(nlHdr);
    if((rtMsg->rtm_family != AF_INET) || (rtMsg->rtm_table != RT_TABLE_MAIN))
    {
        return -1;
    }

    rtAttr = (struct rtattr *)RTM_RTA(rtMsg);
    rtLen = RTM_PAYLOAD(nlHdr);

    memset(rtInfo, 0, sizeof(struct route_info));

    //we care about only output interface & gateway
    for(;RTA_OK(rtAttr,rtLen);rtAttr = RTA_NEXT(rtAttr,rtLen)){
        switch(rtAttr->rta_type) {
            case RTA_OIF:
                if_indextoname(*(S32 *)RTA_DATA(rtAttr), rtInfo->ifName);
                break;
            case RTA_GATEWAY:
                rtInfo->gateWay = *(struct in_addr *)RTA_DATA(rtAttr);
                bHasGateWay = true;
                break;
#if 0 
            case RTA_PREFSRC:
                rtInfo->srcAddr = *(struct in_addr *)RTA_DATA(rtAttr);
                break;
            case RTA_DST:
                rtInfo->dstAddr = *(struct in_addr *)RTA_DATA(rtAttr);
                break;
#endif
        }
    }
#if 0
    if ( strstr((S8 *)inet_ntoa(rtInfo->dstAddr), "0.0.0.0") )
#endif
    if( bHasGateWay )
    {
        pu8GateWay[0] = rtInfo->gateWay.s_addr       & 0xFF;
        pu8GateWay[1] = rtInfo->gateWay.s_addr >> 8  & 0xFF,
            pu8GateWay[2] = rtInfo->gateWay.s_addr >> 16 & 0xFF,
            pu8GateWay[3] = rtInfo->gateWay.s_addr >> 24 & 0xFF;

        if(0 == strcmp(rtInfo->ifName, ps8IfName)) return 0;
    }   

    return -1;
}

S32 GetGateWay( U8 *pu8GateWay, const S8 *ps8IfName )
{
    ASSERT( pu8GateWay );

    struct nlmsghdr *nlMsg;
    struct rtmsg *__attribute__((unused))rtMsg;
    struct route_info *rtInfo;
    S8     s8MsgBuf[BUFSIZE] = {0};
    S32    s32SockFd = -1;
    S32    s32MsgSeq = 0;
    S32    s32Len    = 0;

    if ( ( s32SockFd = socket( PF_NETLINK, SOCK_DGRAM, NETLINK_ROUTE )) < 0 )
    {
        DBG_PRINT(LEVEL_ERR, "socket: %s\n", strerror(errno));
        return -1;
    }

    nlMsg = (struct nlmsghdr *)s8MsgBuf;
    rtMsg = (struct rtmsg *)NLMSG_DATA(nlMsg);

    nlMsg->nlmsg_len = NLMSG_LENGTH(sizeof(struct rtmsg));
    nlMsg->nlmsg_type = RTM_GETROUTE;

    nlMsg->nlmsg_flags = NLM_F_DUMP | NLM_F_REQUEST;
    nlMsg->nlmsg_seq = s32MsgSeq++;
    nlMsg->nlmsg_pid = getpid();

    if ( send( s32SockFd, nlMsg, nlMsg->nlmsg_len, 0) < 0 )
    {
        DBG_PRINT(LEVEL_ERR, "Send: %s\n", strerror(errno));
        close( s32SockFd );
        return -1;
    }

    if (( s32Len = ReadNlSock( s32SockFd, s8MsgBuf, s32MsgSeq, getpid()) ) < 0) 
    {
        DBG_PRINT( LEVEL_ERR, "Read From Socket Failed\n");
        close( s32SockFd );
        return -1;
    }

    rtInfo = (struct route_info *)malloc(sizeof(struct route_info));
    for ( ; MYNLMSG_OK(nlMsg, s32Len); nlMsg = NLMSG_NEXT( nlMsg, s32Len ))
    {
        memset(rtInfo, 0, sizeof(struct route_info));
        if( 0 == ParseRoutes( nlMsg, rtInfo, pu8GateWay, ps8IfName ) ) break;
    }

    close( s32SockFd );
    s32SockFd = -1;
    free(rtInfo);

//  DBG_PRINT( LEVEL_DEBUG, "pu8GateWay = %03d.%03d.%03d.%03d\n", pu8GateWay[0], pu8GateWay[1], pu8GateWay[2], pu8GateWay[3]);

    return 0;
}

S32 GetDnsAddr( U8 *pu8Dns )
{
    S32 s32Fd,n;
    S8 s8TmpBuff[100] = {0};
    S8 s8Dns[25]      = {0};
    
    U32 u32Dns = 0;
    S8 *ps8Dns = s8Dns;
    
    //DBG_PRINT( LEVEL_DEBUG, "GetDnsAddr...\n");

    if ( (s32Fd = open("/etc/resolv.conf", O_RDONLY)) < 0)
    {
        DBG_PRINT( LEVEL_ERR, "open failed:%s\n", strerror(errno) );
        return -1;
    }
    if ((n = read(s32Fd ,s8TmpBuff,100)) < 0)
    {
        DBG_PRINT( LEVEL_ERR, "read file error: %s\n", strerror(errno) );
        close(s32Fd);
        return -1;
    }
    close(s32Fd);

    S8 *pStr1 = NULL;
    S8 *pStr2 = NULL;

    if ( !( pStr1 = strstr(s8TmpBuff ,"nameserver ")))
    {
        DBG_PRINT( LEVEL_ERR, "do not find nameserver \n" );
        close( s32Fd );
        return -1;
    }
    //DBG_PRINT( LEVEL_DEBUG, "%s\n", pStr1 );

    pStr2 = strstr( pStr1, " " );
    pStr2++;
    while( (*pStr2 != '\n' ) && (*pStr2 != ' ' ) && (*pStr2 != '\0') )
    {
        *(ps8Dns++) = *(pStr2 ++);
    }
    DBG_PRINT( LEVEL_TRACE,"%s\n", s8Dns );

    u32Dns = inet_addr( s8Dns );

    pu8Dns[0] = u32Dns & 0xFF;
    pu8Dns[1] = (u32Dns >> 8 ) & 0xFF;
    pu8Dns[2] = (u32Dns >> 16) & 0xFF;
    pu8Dns[3] = (u32Dns >> 24) & 0xFF;

    DBG_PRINT( LEVEL_DEBUG, "DnsAddress = %03d.%03d.%03d.%03d\n", pu8Dns[0], pu8Dns[1], pu8Dns[2], pu8Dns[3]);

    return 0;
}

/**
   
 * @param1 
   
 */
S32 ReadData( S32 s32SockFd, S8 *pu8Buffer, S32 s32Size)
{
	S32 s32LeftSize = s32Size;
	S32 s32ReadSize = 0;
	S32 s32Ret      = 0;

	ASSERT( pu8Buffer );

	while(s32LeftSize > 0)
	{
		s32Ret = recv( s32SockFd, pu8Buffer + s32ReadSize, s32LeftSize, 0);
		if ( s32Ret <= 0)
		{
			DBG_PRINT(LEVEL_ERR, "%s,ret=%d\n", strerror(errno),s32Ret);
			break;
		}

		s32LeftSize -= s32Ret;
		s32ReadSize += s32Ret;
	}

	if ( s32ReadSize != s32Size )
		return -1;

	return 0;
}

/**
   
 * @param1 
   
   
 */
S32 ReadData( S32 s32SockFd, S8 *pu8Buffer, S32 s32Size, S32 s32Sec )
{
	S32 s32LeftSize = s32Size;
	S32 s32ReadSize = 0;
	S32 s32Ret      = 0;

	while(s32LeftSize > 0)
	{
		s32Ret = RecvTimeOut( s32SockFd, pu8Buffer + s32ReadSize, s32LeftSize, s32Sec );
		if ( s32Ret < 0)
		{
			break;
		}

		s32LeftSize -= s32Ret;
		s32ReadSize += s32Ret;
	}

	if ( s32ReadSize != s32Size )
	{
		DBG_PRINT(LEVEL_ERR,"<%s>:(%d), ss32Size=%d,s32ReadSize = %d\n",__FUNCTION__,__LINE__,s32Size,s32ReadSize);
        return -1;
	}

	return 0;
}

/**
   
 * @param1 
   
 */
S32 WriteData( S32 s32SockFd, S8 *pu8Buffer, S32 s32Size)
{
	S32 s32LeftSize = s32Size;
	S32 s32ReadSize = 0;
	S32 s32Ret      = 0;

	while( s32LeftSize > 0)
	{
		s32Ret = send( s32SockFd, pu8Buffer + s32ReadSize, s32LeftSize, 0);
		if ( s32Ret < 0)
		{
			DBG_PRINT(LEVEL_ERR, "%s\n", strerror(errno));
			break;
		}

		s32LeftSize -= s32Ret;
		s32ReadSize += s32Ret;
	}

	if ( s32ReadSize != s32Size )
		return -1;

	return 0;
}

/**
   
 * @param1 
   
   
 */
S32 WriteData( S32 s32SockFd, S8 *pu8Buffer, S32 s32Size, S32 s32Sec )
{
	S32 s32LeftSize = s32Size;
	S32 s32WriteSize = 0;
	S32 s32Ret      = 0;

	while(s32LeftSize > 0)
	{
		s32Ret = SendTimeOut( s32SockFd, pu8Buffer + s32WriteSize, s32LeftSize, s32Sec );
		if ( s32Ret < 0)
		{
			return -1;
		}

		s32LeftSize -= s32Ret;
		s32WriteSize += s32Ret;
	}

	if ( s32WriteSize != s32Size )
	{
		DBG_PRINT(LEVEL_INFO, "s32WriteSize != s32Size !\n");
		return -1;
	}

	return 0;
}

S32 TcpConnect(const S8 *host, const S8 *serv, S32 nsec)
{
    S32             sockfd = -1;
    S32             n;
    struct addrinfo hints, *res, *ressave = NULL;
    S32             flags = 0, error;
    socklen_t       len;
    fd_set          rset, wset;
    struct timeval  tval;

    bzero(&hints, sizeof(struct addrinfo));
//  hints.ai_family = AF_UNSPEC;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    if ((n = getaddrinfo(host, serv, &hints, &res)) != 0)
    {
        DBG_PRINT( LEVEL_INFO, "getaddrinfo error %s, %s: %s\n", host, serv, gai_strerror(n));
        return -1;
    }

    ressave = res;
    do 
    {
        sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
        if (sockfd < 0)
            continue;

        flags = fcntl(sockfd, F_GETFL, 0);
        fcntl(sockfd, F_SETFL, flags | O_NONBLOCK);

        if ( (n = connect(sockfd, res->ai_addr, res->ai_addrlen)) < 0) {
            if (errno != EINPROGRESS)
            {
                DBG_PRINT(LEVEL_INFO, "Connect error: %s, %s, %s\n", host, serv, strerror(errno));
                close(sockfd);
                sockfd = -1;
                goto done;
            }
        }

        if (n == 0)
            goto done;  /* connect completed immediately */

        FD_ZERO(&rset);
        FD_SET(sockfd, &rset);
        wset = rset;
        tval.tv_sec = nsec;
        tval.tv_usec = 0;

        if ( (n = select(sockfd + 1, &rset, &wset, NULL, nsec ? &tval : NULL)) == 0) 
        {
             
            close(sockfd);
            continue;
        }
        else if (n > 0)
        {
            if (FD_ISSET(sockfd, &rset) || FD_ISSET(sockfd, &wset)) {
                len = sizeof(error);
                if (getsockopt(sockfd, SOL_SOCKET, SO_ERROR, &error, &len) < 0) {
                    close(sockfd);
                    sockfd = -1;
                    goto done;
                }
                if (error) {
                    DBG_PRINT(LEVEL_INFO, "Select error: %s, %s, %s\n", host, serv, strerror(error));
                    close(sockfd);
                    sockfd = -1;
                    goto done;
                }
            }

            break;
        }
        else 
        {   
            close(sockfd);
            sockfd = -1;
            goto done;
        }
        close(sockfd);  /* ignore this one */
    } while ( (res = res->ai_next) != NULL);

done:
    if (res == NULL)
    {
        DBG_PRINT(LEVEL_INFO, "Connect error: %s, %s, %s\n", host, serv, strerror(errno));
        sockfd = -1;
    }

    fcntl(sockfd, F_SETFL, flags);
    freeaddrinfo(ressave);

    return sockfd;
}

