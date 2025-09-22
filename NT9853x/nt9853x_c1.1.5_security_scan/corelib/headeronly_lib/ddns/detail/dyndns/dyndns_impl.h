#ifndef _DYNDNS_IMPL_H_
#define _DYNDNS_IMPL_H_

#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>      /* for nonblocking */
#include <strings.h>
#include <errno.h> 
#include <sys/types.h>  /* basic system data types */
#include <sys/socket.h> /* basic socket definitions */
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/time.h>
#include <stdint.h>
#include <sys/param.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <signal.h>
#include <linux/socket.h>
#include <sys/uio.h>
#include <sys/wait.h>
#include <sys/un.h>
#include <time.h>

#include "commondebug.h"
#include <ddns/detail/base64.h>
#include "detail/dyndns_config.h"

#include <vector>


#include <stddef.h>
#include "detail/urmet_inc/urmet_ddns_dbg.h"


#include "curl/curl.h"
#include "detail/lg_inc/lgddns_client.h"
#include "openssl/bio.h"
#include "openssl/err.h"
#include "mxml-private.h"
#include "mxml.h"
#include "cmder.h"
#define DYNDNS_UPDATE_INTERVAL             (2)
#define DDNS_SERVER_VERSION "V1.1.1-20170906"
#define DDNS_IP_MAX_LEN 16
int DDNS_GetExternIP(DDNS_SERVER_ID ddns_id, char *my_ip);
/******************************************
	dsp:regist ddns
	param: 
		@ return : 
*******************************************/
#define DYNDNS_AUTH_STR_MAX_LEN 36
static char req_buffer[DYNDNS_HTTP_REQUEST_BUFFER_SIZE];
static char resp_buffer[DYNDNS_HTTP_RESPONSE_BUFFER_SIZE];
static char my_ip_save[IP_V4_MAX_LENGTH];
static char my_ip_new[IP_V4_MAX_LENGTH] = {0};
int  ddns_id_save;
char hostname_save[DYNDNS_AUTH_STR_MAX_LEN];
char username_save[DYNDNS_AUTH_STR_MAX_LEN];
char password_save[DYNDNS_AUTH_STR_MAX_LEN];
char server_save[DYNDNS_AUTH_STR_MAX_LEN];
// ������������ʱ����
static int tcp_connect(int *sockfd,const char *host, const char *serv,int nsec)
{
	ASSERT( serv );
	ASSERT( sockfd );
	int             ret = DYNDNS_ERR_OK;
	int             n;
	struct addrinfo hints, *res, *ressave = NULL;
	int             flags = 0, error;
	int reconn_times = 0;
	socklen_t       len;
	fd_set          rset, wset;
	struct timeval  tval;

again:
	bzero(&hints, sizeof(struct addrinfo));
	//hints.ai_family = AF_UNSPEC;
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;

	if (!host)
	{
		DBG_DYNDNS_PRINT(DBG_LEVEL_INFO, "error dyndns_dns_server_name is %s\n", host);
		return DYNDNS_ERR_DNS;
	}

	if ((n = getaddrinfo(host, serv, &hints, &res)) != 0)
	{
		DBG_DYNDNS_PRINT(DBG_LEVEL_INFO, "getaddrinfo error %s, %s: %s\n", host, serv, gai_strerror(n));
		return DYNDNS_ERR_DNS;
	}

	ressave = res;
	do
	{
		*sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
		if (*sockfd < 0)
		{
			continue;
		}

		flags = fcntl(*sockfd, F_GETFL, 0);
		fcntl(*sockfd, F_SETFL, flags | O_NONBLOCK);

		if ( (n = connect(*sockfd, res->ai_addr, res->ai_addrlen)) < 0)
		{
			//DBG_DYNDNS_PRINT(DBG_LEVEL_INFO, "-------------connect %s\n", strerror(errno));
			if (errno != EINPROGRESS)
			{
				DBG_DYNDNS_PRINT(DBG_LEVEL_INFO, "jlj-------------connect %s\n", strerror(errno));
				ret = DYNDNS_ERR_CONNECT;
				close(*sockfd);
				*sockfd = -1;
				goto done;
			}
		}

		if (n == 0)
			goto done;  /* connect completed immediately */

		FD_ZERO(&rset);
		FD_SET(*sockfd, &rset);
		wset = rset;
		tval.tv_sec = nsec;
		tval.tv_usec = 0;

		if ( (n = select(*sockfd+1, &rset, &wset, NULL, nsec ? &tval : NULL)) == 0)
		{
			// ��ʱ������һ��
			close(*sockfd);
			*sockfd = -1;
			continue;
		}
		else if(n > 0)
		{
			if (FD_ISSET(*sockfd, &rset) || FD_ISSET(*sockfd, &wset))
			{
				len = sizeof(error);
				if (getsockopt(*sockfd, SOL_SOCKET, SO_ERROR, &error, &len) < 0)
				{
					ret = DYNDNS_ERR_GETSOCKOPT;
					close(*sockfd);
					*sockfd = -1;
					goto done;
				}

				if (error)
				{
					DBG_DYNDNS_PRINT(DBG_LEVEL_INFO, "select %s\n", strerror(errno));
					if (errno == EINPROGRESS)
					{
						reconn_times++;
						DBG_DYNDNS_PRINT(DBG_LEVEL_INFO, " connect times %d\n", reconn_times);
						if ( reconn_times < 5 )
						{
							close(*sockfd);
							*sockfd = -1;
							freeaddrinfo(ressave);
							sleep(2);
							goto again;
						}
						else
						{
							close(*sockfd);
							*sockfd = -1;
							ret = DYNDNS_ERR_CONNECT_TIMEOUT;
							goto done;
						}
					}
					ret = DYNDNS_ERR_SELECT;
					close(*sockfd);
					*sockfd = -1;
					goto done;
				}
				break;
			}
		}
		else 
		{
			ret = DYNDNS_ERR_SELECT;
			close(*sockfd);
			*sockfd = -1;
			goto done;
		}
		close(*sockfd); /* ignore this one */
		*sockfd = -1;
	}
	while ( (res = res->ai_next) != NULL);

done:
	if (res == NULL)
		ret = DYNDNS_ERR_CONNECT_TIMEOUT;

	fcntl(*sockfd, F_SETFL, flags); /* restore file status flags */
	freeaddrinfo(ressave);

	return ret;
}
static int generate_request_string(const DDNS_INFO_S * const pInfo, char *my_ip)
{
	int bytes_stored = 0, ddns_id;
	char tmp[100];
	char login[512];
	const char *user_name, *pass_wd, *user_id, *host_name,*serv_name;
	host_name = pInfo->host_name;
	user_name = pInfo->user_name;
	pass_wd   = pInfo->pass_wd;
	user_id   = pInfo->user_id;
	ddns_id   = pInfo->ddns_id;
	if (pInfo->serv_name != NULL && strlen(pInfo->serv_name) != 0)
		serv_name = pInfo->serv_name;
	else
		serv_name = dns_system_table[ddns_id].dyndns_dns_server_name;

	memset(req_buffer ,0,sizeof(req_buffer));

	snprintf(tmp, sizeof(tmp), "%s:%s",user_name,pass_wd);

	std::string login_s = ddns::base64_encode((unsigned char*)tmp, strlen(tmp));
	strncpy(login, login_s.c_str(), login_s.size());

	if (ddns_id == DYNDNS_DNS_SERVER_SYSTEMPORT)
	{
		bytes_stored = snprintf(req_buffer, sizeof(req_buffer), SYSTEMPORT_UPDATE_MY_IP_HTTP_REQUEST_FORMAT,
								dns_system_table[ddns_id].dyndns_dns_server_url,
								user_name,
								pass_wd,
								host_name,
								my_ip,
								serv_name
							   );
	}
	else if ( DYNDNS_DNS_SERVER_FREEDNS == ddns_id )
	{
		bytes_stored = snprintf(req_buffer, sizeof(req_buffer), FREEDNS_UPDATE_MY_IP_REQUEST_FORMAT,
								dns_system_table[ddns_id].dyndns_dns_server_url,
								"VHNuTnVhMzFVMVVBQUpndUZlUTo2NzMxOTk4", /* hash_1�ַ�����Ҫ��http://freedns.afraid.org��ȡ���� */
								my_ip,
								host_name
							   );
	}
	else if  ( DYNDNS_DNS_SERVER_DNSEXIT == ddns_id )
	{
		bytes_stored = snprintf(req_buffer, sizeof(req_buffer), DNSEXIT_UPDATE_MY_IP_REQUEST_FORMAT,
								dns_system_table[ddns_id].dyndns_dns_server_url,
								user_name,
								pass_wd,
								host_name,
								my_ip,
								serv_name
							   );
	}
	else if  ( DYNDNS_DNS_SERVER_NOIP == ddns_id || DYNDNS_DNS_SERVER_LAVIEWDDNS == ddns_id)
	{
		bytes_stored = snprintf(req_buffer, sizeof(req_buffer), GENERIC_NOIP_AUTH_MY_IP_REQUEST_FORMAT,
								dns_system_table[ddns_id].dyndns_dns_server_url,
								host_name,
								my_ip,
								login_s.c_str(),
								serv_name,
								pInfo->company_name,
								pInfo->device_name,
								pInfo->fw_version,
								user_name
							   );
		printf("--------------serurl:%s, name=%s, pwd=%s\n", dns_system_table[ddns_id].dyndns_dns_server_url,dns_system_table[ddns_id].dyndns_dns_server_name,user_name);
	}
	else if  ( DYNDNS_DNS_SERVER_HIVIEW == ddns_id )
	{
		bytes_stored = snprintf(req_buffer, sizeof(req_buffer), HIVIEW_UPDATE_MY_IP_REQUEST_FORMAT,
								dns_system_table[ddns_id].dyndns_dns_server_url,
								host_name,
								user_name,
								pass_wd,
								serv_name
							   );
	}
	else if  ( DYNDNS_DNS_SERVER_SISCQ == ddns_id )
	{
		bytes_stored = snprintf(req_buffer, sizeof(req_buffer), SISCQ_UPDATE_MY_IP_REQUEST_FORMAT,
								dns_system_table[ddns_id].dyndns_dns_server_url,
								//user_name,
								host_name,
								my_ip,
								login_s.c_str()
								//,dns_system_table[ddns_id].dyndns_dns_server_name
							   );
	}
	else if  ( DYNDNS_DNS_SERVER_EURODDNS == ddns_id )
	{
		bytes_stored = snprintf(req_buffer, sizeof(req_buffer), EURO_UPDATE_MY_IP_REQUEST_FORMAT,
								dns_system_table[ddns_id].dyndns_dns_server_url,
								user_name,
								pass_wd,
								host_name,
								user_id?user_id:"12345",
								serv_name
							   );
	}
	else if( ddns_id == DYNDNS_DNS_SERVER_LUXVISION)
	{
		bytes_stored = snprintf(req_buffer, sizeof(req_buffer), LUXVISION_UPDTE_FORMAT,
				dns_system_table[ddns_id].dyndns_dns_server_url,
				user_name,
				pass_wd,
				host_name,
				serv_name
				);
	}
	else if  ( DYNDNS_DNS_SERVER_IMAGE == ddns_id || DYNDNS_DNS_SERVER_LEGRAND  == ddns_id || DYNDNS_DNS_SERVER_416NVR == ddns_id)
	{
#if 0
		bytes_stored = snprintf(req_buffer, sizeof(req_buffer), IMAGE_UPDATE_MY_IP_REQUEST_FORMAT,
								host_name,
								pass_wd,
								dns_system_table[ddns_id].dyndns_dns_server_name,
								dns_system_table[ddns_id].dyndns_dns_server_url,
								host_name,
								my_ip
							   );
#endif
		bytes_stored = snprintf(req_buffer, sizeof(req_buffer), GENERIC_IMAGE_AUTH_MY_IP_REQUEST_FORMAT,
								dns_system_table[ddns_id].dyndns_dns_server_url,
								host_name,
								my_ip,
								login_s.c_str(),
								serv_name
							   );
	}
	else
	{
		bytes_stored = snprintf(req_buffer, sizeof(req_buffer), DYNDNS_UPDATE_MY_IP_HTTP_REQUEST_FORMAT,
								dns_system_table[ddns_id].dyndns_dns_server_url,
								"dyndns",
								host_name,
								my_ip,
								"ON" ,
								serv_name,
								login_s.c_str()
							   );
	}

	return bytes_stored;
}

#define RECONNTIMES          2
static int  do_update_ddns(const DDNS_INFO_S * const pInfo, char *my_ip)
{
	int sockfd = -1;
	int ret,n = 0;
	char *ptr = NULL;
	int i, ddns_id = 0;
	struct timeval send_tval,recv_tval;
	const char *ddns_host_name; //*host_name, *user_name, *pass_wd, *user_id;
	ddns_id   = pInfo->ddns_id;
	//host_name = pInfo->host_name;
	//user_name = pInfo->user_name;
	//pass_wd   = pInfo->pass_wd;
	//user_id   = pInfo->user_id;

	memset(req_buffer ,0,sizeof(req_buffer));
	memset(resp_buffer,0,sizeof(resp_buffer));

	if (pInfo->serv_name!= NULL && strlen(pInfo->serv_name) != 0)
		ddns_host_name = pInfo->serv_name;
	else
		ddns_host_name = dns_system_table[ddns_id].dyndns_dns_server_name;
	if (ddns_host_name == NULL)
		ddns_host_name = "NULL";
	DBG_DYNDNS_PRINT(DBG_LEVEL_INFO, "ddns_host_name is %s, id=%d\n", ddns_host_name, ddns_id);
	for (i = 0; i < RECONNTIMES; i++)
	{
		if(ddns_id == DYNDNS_DNS_SERVER_FLIRDDNS)
		{
			if ( (ret = tcp_connect(&sockfd, ddns_host_name,"8245",10)) != 0)
				continue;
			else
				break;
		}
		else
		{
			if ( (ret = tcp_connect(&sockfd, ddns_host_name,"80",10)) != 0)
				continue;
			else
				break;
		}

	}
	if (i >= RECONNTIMES)
	{
		if (ret == DYNDNS_ERR_CONNECT_TIMEOUT)
			ret = DYNDNS_ERR_CONNECT_DDNS_TIMEOUT;
		goto failed;
	}
	DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"connected to %s\n",ddns_host_name);

	generate_request_string(pInfo,my_ip);
	DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"send request: send %u bytes\n%s", strlen(req_buffer), req_buffer);

	// set send and receive timeout.
	send_tval.tv_sec  = 10;
	send_tval.tv_usec = 0;
	if (setsockopt(sockfd,SOL_SOCKET,SO_SNDTIMEO,(char *)&send_tval,sizeof(send_tval)) < 0)
	{
		ret = DYNDNS_ERR_SETSOCKOPT;
		goto failed;
	}

	recv_tval.tv_sec  = 40;
	recv_tval.tv_usec = 0;
	if (setsockopt(sockfd,SOL_SOCKET,SO_RCVTIMEO,(char *)&recv_tval,sizeof(recv_tval)) < 0)
	{
		ret = DYNDNS_ERR_SETSOCKOPT;
		goto failed;
	}

	if(send(sockfd,req_buffer, strlen(req_buffer),0) < 0)
	{
		perror("[do_update_ddns] send failed");
		if (errno == EAGAIN || errno == EWOULDBLOCK)
			ret = DYNDNS_ERR_SEND_TIMEOUT;
		else
			ret = DYNDNS_ERR_SEND;
		goto failed;
	}

   

	for (int recv_count = 0; recv_count < 2; ++recv_count)
	{
		int recv_ret = -1;
		if ( (recv_ret = recv(sockfd, resp_buffer + n, DYNDNS_HTTP_RESPONSE_BUFFER_SIZE - n, 0)) < 0 )
		{
			perror("[do_update_ddns] receive failed");
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				ret = DYNDNS_ERR_RECEIVE_TIMEOUT;
			else
				ret = DYNDNS_ERR_RECEIVE;
			goto failed;
		}

		n += recv_ret;
		resp_buffer[n] = '\0';

		DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"received response: received %d bytes\n%s",n,resp_buffer);

		char *p = strstr(resp_buffer, "\r\n\r\n");
		if (!p)
			break;

		if (p + sizeof("\r\n\r\n") - 1 < resp_buffer + recv_ret)
			break;
	}

	close(sockfd);
	sockfd = -1;
	resp_buffer[n] = '\0';
	DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"received response: received %d bytes\n%s",n,resp_buffer);
#if 0
	FILE *fp = NULL;
	fp = fopen("/root/ddnsresp","w+");
	if(fp == NULL)
	{
		printf("----------fopen error\n");
	}
	if(fwrite(resp_buffer,n,1,fp) != 1)
	{
		printf("----------fwrite error\n");
	}
	fclose(fp);
#endif
	if(n < 4)
	{
		DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"Invalid HTTP GET response\n");
		ret = DYNDNS_ERR_HTTPGET;
		goto failed;
	}

	for(i = n - 3; i ; i --)
	{
		if(resp_buffer[i] == '\n')
			break;
	}
	ptr = resp_buffer + i + 1;
	for(; i < n ; i ++)
	{
		if (resp_buffer[i] == ' ' || resp_buffer[i] == '\0' || resp_buffer[i] == '\n')
			break;
	}
	resp_buffer[i] = '\0';
	DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"----------found string: %s, len=%d\n",ptr,strlen(ptr));

	if      (!strncmp(ptr, "good"    , 4))  return DYNDNS_ERR_OK;
	else if (!strncmp(ptr, "nochg"   , 5))  return DYNDNS_ERR_OK;
	else if (!strncmp(ptr, "nochng"   , 6)) return DYNDNS_ERR_OK;
	else if (!strncmp(ptr, "0=Success", 9)) return DYNDNS_ERR_OK;
	else if (!strncmp(ptr, "OK", 2)) return DYNDNS_ERR_OK;
	else if (!strncmp(ptr, "4=IP not changed",16)) return DYNDNS_ERR_OK;
	else if (!strncmp(ptr, "badauth" , 7))   return DYNDNS_ERR_badauth;
	else if (!strcmp (ptr, "You do not have permission to view this directory or page.")) return DYNDNS_ERR_badauth;
	else if (!strncmp(ptr, "2=Invalid password", 18) ) return DYNDNS_ERR_badauth;
	else if (!strncmp(ptr, "3=User not found", 16) ) return DYNDNS_ERR_badauth;
	else if (!strncmp(ptr, "nohost"  , 6))   return DYNDNS_ERR_nohost;
	else if (!strncmp(ptr, "11=fail to find", 15)) return DYNDNS_ERR_nohost;
	else if (!strncmp(ptr, "badsys"  , 6))  return DYNDNS_ERR_badsys;
	else if (!strncmp(ptr, "abuse"   , 5))   return DYNDNS_ERR_abuse;
	else if (!strncmp(ptr, "4=Update too often.", 19))  return DYNDNS_ERR_abuse;
	else if (!strncmp(ptr, "badagent", 8))  return DYNDNS_ERR_badagent;
	else if (!strncmp(ptr, "!donator", 8))  return DYNDNS_ERR_not_donator;
	else if (!strncmp(ptr, "notfqdn" , 8))  return DYNDNS_ERR_not_fqdn;
	else if (!strncmp(ptr, "!yours"  , 6))  return DYNDNS_ERR_not_yours;
	else if (!strncmp(ptr, "numhost" , 7))  return DYNDNS_ERR_numhost;
	else if (!strncmp(ptr, "dnserr"  , 6))  return DYNDNS_ERR_dnserr;
	else if (!strncmp(ptr, "911"     , 3))  return DYNDNS_ERR_911;
	else if (!strncmp(ptr, "ok No Ip changed", 16))  return DYNDNS_ERR_OK;
	else if (!strncmp(ptr, "ok DDNS updated",15))   return DYNDNS_ERR_OK;
	else if (!strncmp(ptr, "ng No DDNS Account",18))    return DYNDNS_ERR_badauth;
	else if (!strncmp(ptr, "\r\n1",3))    return DYNDNS_ERR_OK;
	else
	{
		if (ddns_id == 2 )
			return DYNDNS_ERR_nohostuser;
		else
			return DYNDNS_ERR_UNKNOWN;
	}

failed:
	if(sockfd != -1)
		close(sockfd);

	return ret;
}

#define BUF_SIZE		304

#define SERVER_PORT             9204	
int ReceiveData(int nSockHandle, void *recvbuf, size_t len, int flags)
{
RAG:
	if (recv(nSockHandle, recvbuf, len, flags) <= 0)
	{
		if(errno == EINTR)
		{
			usleep(100);
			goto RAG;				
		}
		else
		{
			return -1;
		}
	}

	return 0;
}
int SendPacket(int nSockHandle, void *pkBuffer, unsigned int pkSize, int flags)
{
SAG:	
	if ( (unsigned int)send(nSockHandle, pkBuffer, pkSize, flags) != pkSize)
	{
		if (errno == EPIPE)
		{	
			return -1;
		}
		else if(errno == EINTR)
		{		
			usleep(100);
			goto SAG;
		}
		else
		{	
			return -1;
		}
	}
	
	return 0;
}
int                     UpdateIpcctvDDNS(Ipcctv_Inof_t& ddnsinfo)
{
	unsigned char i = 0;
	int 		tcpsock;		
	//struct		hostent	*hp;
	struct 		linger   lng;
	//struct 		sigaction myAction;	
	struct 		addrinfo *paddrinfo = NULL;
	//int 		ret_time;
	//struct		sockaddr_in confirmAddr = {0};	
	unsigned char   dataBuf[BUF_SIZE] = {0};	
	char strPort[8] = {0};
	int  		end,errSend;
	int 		status, retval = RET_IPCCTV_NET;					
	int             rd_size;
	int        cmd = 0, s32Ret;
			
  if(strlen(ddnsinfo.serveraddr)==0 || strlen(ddnsinfo.domain)==0 
		  || ddnsinfo.serverport==0){
   return RET_IPCCTV_PARAM;
	
	}

	if((tcpsock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)) < 0)
	{
		printf("\n socket failed \n");
		return retval;
	}

	lng.l_onoff = 1;  
	lng.l_linger = 0;  
	s32Ret = setsockopt (tcpsock, SOL_SOCKET, SO_LINGER, (char *) &lng, sizeof(lng));
	if (s32Ret < 0)
	{
		printf("setsockopt SO_LINGER failed\n");		
		close(tcpsock);
		return retval;
	}

	struct timeval  stRecvTimeO, stSendTimeO;
	stRecvTimeO.tv_sec  = 10;
	stRecvTimeO.tv_usec = 0;
	s32Ret = setsockopt( tcpsock, SOL_SOCKET, SO_RCVTIMEO, &stRecvTimeO, sizeof(stRecvTimeO) );
	if( s32Ret < 0 )
	{
		printf("<%s>:(%d), \n",__FUNCTION__,__LINE__);
		close(tcpsock);
		return retval;
	}

	stSendTimeO.tv_sec  = 10;
	stSendTimeO.tv_usec = 0;
	s32Ret = setsockopt( tcpsock, SOL_SOCKET, SO_SNDTIMEO, &stSendTimeO, sizeof(stSendTimeO) );
	if( s32Ret < 0)
	{
		printf("<%s>:(%d), \n",__FUNCTION__,__LINE__);
		close(tcpsock);
		return retval;
	}
	struct addrinfo hint = {0};
	hint.ai_family = AF_INET;
	hint.ai_socktype = SOCK_STREAM;
	snprintf(strPort, sizeof(strPort), "%u", ddnsinfo.serverport);
	if(0 != (s32Ret= getaddrinfo(ddnsinfo.serveraddr, strPort, &hint, &paddrinfo)))
	{					
	  printf("Error : getaddrinfo(%s) , %s ", ddnsinfo.serveraddr,gai_strerror(s32Ret));
	  close(tcpsock);
	  return retval;
	}
	
	for(struct addrinfo *pos = paddrinfo; NULL != pos; pos = pos->ai_next)
	{
	  printf("the (%s)ip:%s\n",ddnsinfo.serveraddr,inet_ntoa(((struct sockaddr_in *)pos->ai_addr)->sin_addr));	
	  if((s32Ret = connect(tcpsock, (struct sockaddr *)pos->ai_addr, sizeof(struct sockaddr)))< 0)
	  {					
		printf("fail : err=%d \n", errno);
		  perror("connect:");
		  continue;
	  }
	  break;
	}
	
	freeaddrinfo(paddrinfo);
	if(s32Ret< 0)
	{
		close(tcpsock);
		return retval;
	}
	
	errSend=0;
	//ret_time=0;
	status=10;
	end=1;
	rd_size=4;
	   
	while(end)
	{
	  memset(dataBuf, 0, BUF_SIZE);
	  switch(status)
	  {
		  case 10: 
			  dataBuf[0] = 0xFA; dataBuf[1] = 0xA5; 
			  dataBuf[2] = 0x01; dataBuf[3] = 0x01; 
			  printf("[ COMM SEND ]\n");
			  for( i=0; i<4; i++ ) printf("dataBuf[%d] : 0x%02x\n",i, dataBuf[i] );
			  errSend=SendPacket(tcpsock, dataBuf, 4, 0);
			  if(errSend == -1)
			  {
				  end = 0;
				  printf("<%s>:(%d), \n",__FUNCTION__,__LINE__);
				  retval = RET_IPCCTV_NET;
			  }
			  status=11;
			  rd_size=4;
			  break;	

		  case 11: //Recv

			  if(ReceiveData(tcpsock, dataBuf, rd_size, 0) == 0)
			  {
				  printf("[ COMM RCV ]\n");
				  for( i=0; i<4; i++ ) printf("dataBuf[%d] : 0x%02x\n",i, dataBuf[i] );

				  if((dataBuf[0]==0xFA) && ((dataBuf[1]==0xA5) & (dataBuf[2]==0x01)) && (dataBuf[3]==0x02))
				  {
					  status=12;
				  } 
				  else 
				  {
					  end=0;   		         
					  retval = RET_IPCCTV_UNKOWN;
				  }
			  }
			  else
			  {
				  end =0;
				  printf("<%s>:(%d), \n",__FUNCTION__,__LINE__);
				  retval = RET_IPCCTV_NET;
			  } 

			  break; 

		  case 12: 

			  dataBuf[0] = 0xFA; dataBuf[1] = 0xA5;
			  if(cmd==1)
			  {  
				  status=20; 
				  dataBuf[2] = 0xF0; 
				  dataBuf[3] = 0x02; 
				  rd_size=4;
			  } 
			  else 
			  { 
				  status=20; 
				  dataBuf[2] = 0x02; 
				  dataBuf[3] = 0x01; 
				  rd_size=5;
			  } 
			  printf("[ COMM SEND ]\n");
			  for( i=0; i<4; i++ ) 
				  printf("ssdataBuf[%d] : 0x%02x\n",i, dataBuf[i] );
			  memcpy(dataBuf+4,(char *)(&ddnsinfo),sizeof(ddnsinfo));
			  errSend=SendPacket(tcpsock, dataBuf, 304, 0);
			  if(errSend == -1)
			  {
				  end = 0;
				  printf("<%s>:(%d), \n",__FUNCTION__,__LINE__);
				  retval = RET_IPCCTV_NET;
			  }
			  break; 
		  case 20: 
			  if (ReceiveData(tcpsock, dataBuf, rd_size, 0) == 0)
			  {
				  for( i=0; i<5; i++ )
					  printf("recv dataBuf[%d] : 0x%02x\n",i, dataBuf[i] );

				  if(dataBuf[0]==0xFA && dataBuf[1]==0xA5)
				  {
					  if(dataBuf[2]==0xFF )
					  {
						  retval = RET_IPCCTV_USED;
					  } 
					  else if(dataBuf[2]==0xF1)
					  {
						  retval = RET_IPCCTV_MAC ;
					  }
					  else if(dataBuf[2]==0x02)
					  {
						  retval = RET_IPCCTV_OK; 
						  printf("<%s>:(%d), update ok\n",__FUNCTION__,__LINE__);
					  }
					  else
					  {
						  retval = RET_IPCCTV_UNKOWN; 
					  }
					  end = 0;
				  } 
				  else
				  {
					  retval = RET_IPCCTV_UNKOWN;
					  printf("NOT  0xFA 0xA5: 0x%02x 0x%02x\n", dataBuf[0], dataBuf[1] );
					  end=0;   	            
				  }
			  }	
			  else
			  {
				  printf("<%s>:(%d), \n",__FUNCTION__,__LINE__);
				  end =0;
			  }   

			  break;
	  }	
	} 
	
	shutdown(tcpsock,2);
	close(tcpsock);	

	printf("<%s>:(%d), \n",__FUNCTION__,__LINE__);
	return retval;
}
int                     get_currnet_time( char *datetime, int size )
{
	time_t ltime;
	struct tm result;
	//char   *p_curr_time;

	if ( !datetime )
	{
		return -1;
	}

	ltime = time(NULL);
	localtime_r( &ltime, &result );
	snprintf(datetime, size, "20%02d-%02d-%02d %02d:%02d:%02d\n",
			 1900 + result.tm_year - 2000,
			 1 + result.tm_mon,
			 result.tm_mday,
			 result.tm_hour,
			 result.tm_min,
			 result.tm_sec);

	return 0;
}
int host2ip(const char *host, char *addr )
{

	if ( (!host) && (!addr) )
	{
		return -1;
	}

	struct addrinfo *paddrinfo = NULL;
	const struct addrinfo  *pos = NULL;
	int ret = getaddrinfo(host, NULL, NULL, &paddrinfo);
	if(0 != ret)
	{
		DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"getaddrinfo error:%s\n", gai_strerror(ret));
		return -1;
	}
	for(pos = paddrinfo; pos != NULL; pos = pos->ai_next)
	{
		DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"the (%s)ip:%s\n",host,inet_ntoa(((struct sockaddr_in *)pos->ai_addr)->sin_addr));
		memset(addr, 0, sizeof(char)*DDNS_IP_MAX_LEN);
		strcpy(addr, inet_ntoa(((struct sockaddr_in *)pos->ai_addr)->sin_addr));
		freeaddrinfo(paddrinfo);
		paddrinfo = NULL;
		return 0;
	}
	freeaddrinfo(paddrinfo);
	paddrinfo = NULL;
	return -1;
}
int                     update_DDNS(const DDNS_INFO_S * const pInfo)
{
	int ret = DYNDNS_ERR_OK;
	int n = 0;
	bool isupdate = false;

	ASSERT( pInfo->host_name );
	ASSERT( pInfo->user_name );
	ASSERT( pInfo->pass_wd   );

	char ip_on_serv[DDNS_IP_MAX_LEN] = {0};
	if ( (ret = DDNS_GetExternIP(pInfo->ddns_id, my_ip_new)) != 0)
	{
		DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"test error!\n");
		return ret;
	}
	DBG_DYNDNS_PRINT(DBG_LEVEL_INFO, "- ##### DDNS Version: [ %s ] ##### -\n", DDNS_SERVER_VERSION);
	DBG_DYNDNS_PRINT(DBG_LEVEL_INFO, "- ##### Compile Date:%s,Time:%s \n",__DATE__,__TIME__);
	DBG_DYNDNS_PRINT(DBG_LEVEL_INFO, "- ##### local wan ip address is: %s\n", my_ip_new);

	do
	{
		n = host2ip( pInfo->host_name, ip_on_serv);
		DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"n = %d,the ip on server is: %s\n",n, ip_on_serv);

		if ( n != 0 )
		{
			isupdate = true;
			break;
		}

		if (strcmp(my_ip_new, ip_on_serv) != 0)
		{
			isupdate = true;
			break;
		}
		if (ddns_id_save != pInfo->ddns_id ||
			strcmp(pInfo->host_name, hostname_save) != 0 ||
			strcmp(pInfo->user_name, username_save) != 0 ||
			strcmp(pInfo->pass_wd  , password_save) != 0 ||
			((pInfo->serv_name!= NULL) && strcmp(pInfo->serv_name, server_save) != 0))
		{
			isupdate = true;
			break;
		}
	}while(0);
	//isupdate = true;
	//strcpy(my_ip_new,"183.32.188.254");
	DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"isupdate:%d\n", isupdate);
	if (isupdate)
	{
		printf("<%s>:(%d), ----------ddns update start time: ",__FUNCTION__,__LINE__);
		Cmder::system("date");
		if ( (ret = do_update_ddns(pInfo,my_ip_new)) == DYNDNS_ERR_OK)
		{
			strncpy(my_ip_save,my_ip_new, IP_V4_MAX_LENGTH);
			ddns_id_save = pInfo->ddns_id;
			strncpy(hostname_save, pInfo->host_name,DYNDNS_AUTH_STR_MAX_LEN);
			strncpy(username_save, pInfo->user_name,DYNDNS_AUTH_STR_MAX_LEN);
			strncpy(password_save, pInfo->pass_wd,  DYNDNS_AUTH_STR_MAX_LEN);
			if(pInfo->serv_name != NULL && strlen(pInfo->serv_name) != 0)
				strncpy(server_save, pInfo->serv_name, DYNDNS_AUTH_STR_MAX_LEN);
		}
		else
			return ret;
	}

	return DYNDNS_ERR_OK;
}

int                     DDNS_Init();
int              		DDNS_test(const DDNS_INFO_S * const pInfo)
{
	int ret = DYNDNS_ERR_OK;
	char my_ip_tmp[IP_V4_MAX_LENGTH] = {0};

	if ( (ret = DDNS_GetExternIP(pInfo->ddns_id, my_ip_tmp)) != 0)
	{
		DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"test error!\n");
		return ret;
	}
	DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"my ip address is: %s\n",my_ip_tmp);

	return  do_update_ddns(pInfo,my_ip_tmp);
}

static int do_parse_my_ip_address(char *rsp_data,char *ip)
{
	int ip1 = 0, ip2 = 0, ip3 = 0, ip4 = 0;
	int count;
	char *p_ip;
	char *p_current_str = rsp_data;
	int found;
	char new_ip_str[IP_V4_MAX_LENGTH];

	if ( rsp_data == NULL)
	{
		return  -1;
	}

	found = -1;
	do
	{
		p_ip = strpbrk(p_current_str, DYNDNS_ALL_DIGITS);
		if (p_ip != NULL)
		{
			count = sscanf(p_ip, DYNDNS_IP_ADDR_FORMAT, &ip1, &ip2, &ip3, &ip4);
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
		snprintf(new_ip_str, IP_V4_MAX_LENGTH, DYNDNS_IP_ADDR_FORMAT, ip1, ip2, ip3, ip4);
		if (strcmp(new_ip_str, "0.0.0.0") == 0)
			return -1;

		if (strcmp(new_ip_str, ip) != 0)
			strncpy(ip, new_ip_str,IP_V4_MAX_LENGTH );

		return 1;
	}
	else
	{
		return -1;
	}
}
static int ReadHttpHeader( int s32SockFd, char *ps8Head, int *s32Code, int *s32CtentLen )
{
	int s32Ret = 0;
	unsigned int u32RecvLen = 0;
	char s8RecvBuf[2]   = {'\0'};
	char s8TmpHead[1024] = {'\0'};
	char s8Flag = 0;
	*s32Code = 0;
	*s32CtentLen = 0;

	while (1)
	{
		s32Ret = recv( s32SockFd, s8RecvBuf, 1, 0);
		if ( s32Ret <= 0 )
		{
			if ( 0 == s32Ret )
			{
				DBG_DYNDNS_PRINT(DBG_LEVEL_ERR, "Connect rest by peer!\n");
			}
			else
			{
				DBG_DYNDNS_PRINT(DBG_LEVEL_ERR, "%s\n", strerror(errno));
			}
			return -1;
		}

		switch(s8RecvBuf[0])
		{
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
		if ( s8Flag >= 4 ) //\r\n\r\n��4��flag
		{
			break;
		}
		if(u32RecvLen >= 1023)
			break;
	}
	ps8Head[u32RecvLen] = '\0';
	strcpy( s8TmpHead, ps8Head );


	char *ps8Tmp  = s8TmpHead;
	char *ps8Code = NULL;

	ps8Tmp = strcasestr( s8TmpHead, "http/1.0" );
	if ( !ps8Tmp )
	{
		ps8Tmp = strcasestr( s8TmpHead, "http/1.1" );
	}
	if ( !ps8Tmp )
	{
		printf("<%s>:(%d), \n",__FUNCTION__,__LINE__);
		return -1;
	}

	ps8Tmp = ps8Tmp + strlen("http/1.0 ");
	ps8Code = strsep( &ps8Tmp, " " );
	*s32Code = atoi( ps8Code );

	char *ps8CtenLen = NULL;

	printf("<%s>:(%d), ps8Head :%s\n",__FUNCTION__,__LINE__,ps8Head);
	ps8Tmp = strcasestr( ps8Tmp, "content-length" );
	if ( !ps8Tmp )
	{
		DBG_DYNDNS_PRINT( DBG_LEVEL_ERR, "no content length!\n" );
		return -2;
	}

	ps8CtenLen = strsep( &ps8Tmp, ":" );
	ps8CtenLen = ps8Tmp;
	*s32CtentLen = atoi( ps8CtenLen );

	return u32RecvLen;
}

static int SendGetIpMsg(int sockfd, const char *ip_server, const char * ip_server_url )
{
	int ret = DYNDNS_ERR_OK,n = 0;
	struct timeval send_tval,recv_tval;

	memset(req_buffer ,0,sizeof(req_buffer));
	memset(resp_buffer,0,sizeof(resp_buffer));
	snprintf( req_buffer, DYNDNS_HTTP_REQUEST_BUFFER_SIZE,
			  DYNDNS_GET_MY_IP_HTTP_REQUEST_FORMAT_F,ip_server_url,ip_server);
	DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"send reques ipaddr msg: %s\n",req_buffer);

	// set send and receive timeout.
	send_tval.tv_sec  = 10;
	send_tval.tv_usec = 0;
	if (setsockopt(sockfd,SOL_SOCKET,SO_SNDTIMEO,(char *)&send_tval,sizeof(send_tval)) < 0)
	{
		ret = DYNDNS_ERR_SETSOCKOPT;
		close(sockfd);
		sockfd = -1;
		return ret;
	}

	recv_tval.tv_sec  = 10;
	recv_tval.tv_usec = 0;
	if (setsockopt(sockfd,SOL_SOCKET,SO_RCVTIMEO,(char *)&recv_tval,sizeof(recv_tval)) < 0)
	{
		ret = DYNDNS_ERR_SETSOCKOPT;
		close(sockfd);
		sockfd = -1;
		return ret;
	}

	if (send(sockfd,req_buffer, strlen(req_buffer),0) < 0)
	{
		if (errno == EAGAIN || errno == EWOULDBLOCK)
			ret = DYNDNS_ERR_SEND_TIMEOUT;
		else
			ret = DYNDNS_ERR_SEND;
		close(sockfd);
		sockfd = -1;
		return ret;
	}
	char s8HeaderStr[1024] = {0};
	int code = 200;
	int rsp_len;

	if ( (ReadHttpHeader(sockfd, s8HeaderStr, &code, &rsp_len) < 0)&& (code != 200) )
	{
		DBG_DYNDNS_PRINT(DBG_LEVEL_INFO, "resp code :%d\n", code);
		ret = DYNDNS_ERR_RECEIVE;
		close(sockfd);
		sockfd = -1;
		return ret;
	}
	
	bzero(resp_buffer, DYNDNS_HTTP_RESPONSE_BUFFER_SIZE);
	if ( (n = recv(sockfd, resp_buffer, DYNDNS_HTTP_RESPONSE_BUFFER_SIZE, 0)) < 0 )
	{
		if (errno == EAGAIN || errno == EWOULDBLOCK)
			ret = DYNDNS_ERR_RECEIVE_TIMEOUT;
		else
			ret = DYNDNS_ERR_RECEIVE;
		close(sockfd);
		sockfd = -1;
		return ret;
	}

	DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"recived string(%d): %s\n", n,resp_buffer);
	if(n  < 4)
	{
		ret = DYNDNS_ERR_HTTPGET;
		close(sockfd);
		sockfd = -1;
		return ret;
	}
	return 0;
}
#define IP183_HEAD \
	"GET %s HTTP/1.0\r\n" \
	"User-Agent: Fiddler\r\n" \
	"Host: %s\r\n\r\n" 
static bool send_request( const char *ip_server, const char *ip_server_url, std::vector<char> &buf)
{
	bool ret        = false;
	int  s32SockFd  = -1;
	char head_buf[256] = {'\0'};
	char *recv_buf = NULL;

	struct timeval tmout;
	tmout.tv_sec  = 10;
	tmout.tv_usec = 0;

	do
	{
		sprintf(head_buf, IP183_HEAD, ip_server_url, ip_server);
		if (tcp_connect(&s32SockFd, ip_server, "80", 5) != 0)
			break;

		DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"head_buf: %s\n", head_buf);
		if (setsockopt(s32SockFd, SOL_SOCKET, SO_SNDTIMEO, (char *)&tmout, sizeof(tmout)) < 0)
			break;

		if (setsockopt(s32SockFd, SOL_SOCKET, SO_RCVTIMEO, (char *)&tmout, sizeof(tmout)) < 0)
			break;

		if (send(s32SockFd, head_buf, strlen(head_buf), 0) < 0)
			break;

		int  code    = 200;
		int  rsp_len = 0;
		char s8HeaderStr[1024] = {0};
		memset(s8HeaderStr,0,sizeof(s8HeaderStr));
		if ( (ReadHttpHeader(s32SockFd, s8HeaderStr, &code, &rsp_len) < 0) && (code != 200) )
			break;

		if (rsp_len <= 0)
			break;
		
		recv_buf = (char *)malloc(rsp_len);
		memset(recv_buf, '\0', rsp_len);
		int recv_len = 0;
		int offset = 0;
		while(1)
		{
			offset += recv_len;
			if (offset >= rsp_len)
				break;

			recv_len = recv( s32SockFd, recv_buf + offset, rsp_len - offset, 0);
			if (recv_len <= 0)
				break;
		}

		if (offset != rsp_len)
			break;

		buf.reserve(rsp_len + 1);
		buf.insert(buf.end(), recv_buf, recv_buf + rsp_len);
		buf.push_back('\0');

		ret = true;
	}while(false);

	if (s32SockFd > 0)
	{
		close(s32SockFd);
		s32SockFd = -1;
	}
	
	if (recv_buf != NULL)
	{
		free(recv_buf);
		recv_buf = NULL;
	}

	return ret;

}	
static bool get_baidu_query_ip_api(char *api)
{
	std::vector<char> buf;
	const char *ip_server;
	const char *ip_server_url;
 
	ip_server     = dns_ip_server_table[0].dyndns_ip_server_name;
	ip_server_url = dns_ip_server_table[0].dyndns_ip_server_url;

	if (!send_request(ip_server, ip_server_url, buf))
		return false;
	
	char *p = strstr((char *)&buf.front(), "<iframe src=\"");
	if (p == NULL)
	{
		DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"api: no find baidu api\n");
		return false;
	}

	char *tp = NULL;
	for(unsigned int i = 0; ; i++)
	{
		if (i > 128)
			return false;

		tp = p + sizeof("<iframe src=\"http://") + i -1;
		if (*tp == '\"')
		{
			*(api + i) = '\0';
			break;
		}

		*(api + i) = *(tp);
	}

	return true;
}

static bool get_extIP_by_baidu_api(const char *api, char *ps8MyIp)
{
	if (api == NULL)
		return false;

	std::vector<char> buf;
	char ip_server[32] = {'\0'};
	char ip_server_url[32] = {'\0'};

	for (unsigned int i = 0; ; i++)
	{
		if (i > 128)
			return false;

		if (*(api + i) == '/')
		{
			 ip_server[i] = '\0';
			 break;
		}

		ip_server[i] = *(api + i);
	}

	const char *p = strstr(api, "/");
	if (p == NULL)
	{
		return false;
	}
	
	for (unsigned int i = 0; i < 1024; i++)
	{
		if (i > 128)
			return false;

		if (*(p + i) == '\0')
		{
			ip_server_url[i] = '\0';
			break;
		}

		ip_server_url[i] = *(p + i);
	}

	 if (!send_request(ip_server, ip_server_url, buf))
		return false;

	char *pb = strstr((char *)&buf.front(), "<body");
	if (pb == NULL)
	{
		DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"no find extIP\n");
		return false;
	}

	pb = strstr(pb, "<center>");
	if (pb == NULL)
	{
		DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"no find extIP\n");
		return false;
	}

	pb = strstr(pb, "[");
	if (pb == NULL)
	{
		DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"no find extIP\n");
		return false;
	}

	pb += 1;
	for(unsigned int i = 0;;i++)
	{
		if (i > 128)
			return false;
 
		if (*(pb + i) == ']')
		{
			*(ps8MyIp + i) = '\0';
			break;
		}

		*(ps8MyIp + i) = *(pb + i);
	}

	return true;
}

static bool get_extIP_by_baidu(char *ps8MyIp)
{
	char api[256] = {'\0'};
   
	if (!get_baidu_query_ip_api(api))
		return false;

   if (!get_extIP_by_baidu_api(api, ps8MyIp))
		return false;

	return true;
}

int GetMyIpAddr(char *ps8MyIp)
{
	char  s8ReqStr[256]  = {0};
	char s8HeaderStr[1024] = {0};
	char  *s8RspStr = NULL, *ptmp =NULL;
	int code    = 200  ;
	int rsp_len = 0;

	int s32SockFd = -1;
	int i =0, ret = -1;
	const char *ip_server;
	const char *ip_server_url;
	struct timeval tmout;
	tmout.tv_sec  = 5;
	tmout.tv_usec = 0;

	for(i = 0; i < DYNDNS_IP_SERVER_LOREX; i++)
	{
		if (i == 0)
		{
			if (!get_extIP_by_baidu(ps8MyIp))
				continue;
			return 0;
		}

		ip_server     = dns_ip_server_table[i].dyndns_ip_server_name;
		ip_server_url = dns_ip_server_table[i].dyndns_ip_server_url;
		DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"i=%d, server:  %s\n",i,ip_server);
		if (tcp_connect(&s32SockFd, ip_server, "80", 5) != 0)
		{
			continue;
		}

		snprintf( s8ReqStr, sizeof(s8ReqStr),
				  DYNDNS_GET_MY_IP_HTTP_REQUEST_FORMAT,ip_server,ip_server_url);

		DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"req: %s\n",s8ReqStr);
		if (setsockopt(s32SockFd,SOL_SOCKET,SO_SNDTIMEO,(char *)&tmout,sizeof(tmout)) < 0)
		{
			ret = DYNDNS_ERR_SETSOCKOPT;
			close(s32SockFd);
			s32SockFd = -1;
			continue;
		}

		if (setsockopt(s32SockFd,SOL_SOCKET,SO_RCVTIMEO,(char *)&tmout,sizeof(tmout)) < 0)
		{
			ret = DYNDNS_ERR_SETSOCKOPT;
			close(s32SockFd);
			s32SockFd = -1;
			continue;
		}

		if (send(s32SockFd,s8ReqStr, strlen(s8ReqStr),0) < 0)
		{
			perror(" Dyndnssend failed");
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				ret = DYNDNS_ERR_SEND_TIMEOUT;
			else
				ret = DYNDNS_ERR_SEND;
			close(s32SockFd);
			s32SockFd = -1;
			return -1;
		}
		memset(s8HeaderStr,0,sizeof(s8HeaderStr));

		if ( (ReadHttpHeader(s32SockFd, s8HeaderStr, &code, &rsp_len) < 0)&& (code != 200) )
		{
			close(s32SockFd);
			s32SockFd = -1;
			continue;
		}
		printf("<%s>:(%d), code=%d\n",__FUNCTION__,__LINE__, code);
		if(rsp_len <= 0)
		{
			rsp_len = 128;
			s8RspStr = (char*)malloc(rsp_len);
			memset(s8RspStr, 0, rsp_len);
			if ( (rsp_len = recv( s32SockFd, s8RspStr, rsp_len, 0 )) <= 0 )
			{
				close(s32SockFd);
				DBG_DYNDNS_PRINT(DBG_LEVEL_ERR,"readerror\n");
				free(s8RspStr);
				s8RspStr = NULL;
				continue;
			}
		}
		else if(rsp_len < 64)
		{
			s8RspStr = (char*)malloc(rsp_len);
			memset(s8RspStr, 0, rsp_len);
			if ( recv( s32SockFd, s8RspStr, rsp_len, 0 ) <= 0 )
			{
				close(s32SockFd);
				DBG_DYNDNS_PRINT(DBG_LEVEL_ERR,"readerror\n");
				free (s8RspStr);
				s8RspStr = NULL;
				continue;
			}
		}
		else
		{
			if(rsp_len > 1024)
				rsp_len = 1024;
			s8RspStr = (char*)malloc(rsp_len);
			memset(s8RspStr, 0, rsp_len);
			if ( recv( s32SockFd, s8RspStr, rsp_len, 0 ) <= 0 )
			{
				close(s32SockFd);
				DBG_DYNDNS_PRINT(DBG_LEVEL_ERR,"readerror\n");
				free (s8RspStr);
				s8RspStr = NULL;
				continue;
			}
			printf("<%s>:(%d), recvbody=%s, len=%d\n",__FUNCTION__,__LINE__,s8RspStr,rsp_len);
			if(strlen(s8RspStr) > 32)
			{
				ptmp = strcasestr(s8RspStr, "Current IP Address");
				if(ptmp != NULL)
				{
					strcpy(s8RspStr,ptmp);
				}
				else
				{
					free(s8RspStr);
					s8RspStr = NULL;
					close(s32SockFd);
					s32SockFd = -1;
					continue;
				}
			}
		}

		printf("<%s>:(%d), body:\n%s\n",__FUNCTION__,__LINE__,s8RspStr);
		close(s32SockFd);
		if(i <= 2)
		{
			if ( (rsp_len < 4) || strlen(s8RspStr) > 100||
				 (do_parse_my_ip_address(s8RspStr, ps8MyIp) < 0))
			{
				DBG_DYNDNS_PRINT(DBG_LEVEL_ERR,"Request Ip address failed! Ip Server response error!");
				free(s8RspStr);
				s8RspStr = NULL;
				continue;
			}
		}
		else
		{

			if ( (rsp_len < 4) ||  strlen(s8RspStr) > 100 ||
				 (do_parse_my_ip_address(s8RspStr, ps8MyIp) < 0))
			{
				DBG_DYNDNS_PRINT(DBG_LEVEL_ERR,"Request Ip address failed! Ip Server response error!");
				free(s8RspStr);
				s8RspStr = NULL;
				continue;
			}
		}
		if(NULL != s8RspStr)
		{
			free(s8RspStr);
			s8RspStr = NULL;
			DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"my wan ip:%s\n",ps8MyIp);
			return 0;
		}
	}
	printf("<%s>:(%d), ret =%d\n",__FUNCTION__,__LINE__,ret);
	return ret;
}

int                     DDNS_reset_ip()
{
	memset(my_ip_save, 0, sizeof(my_ip_save));
	return 0;
}
int                     IUEYE_UPDATE(IUEYE_S *piu)
{
	struct timeval send_tval,recv_tval;
	int ret = -1, sockfd = -1;
	char sendbuf[1024]= {0};
	char recvbuf[2500]= {0};
	char outdp[128]= {0};
	char outup[128]= {0};
	char outrp[128]= {0};
	std::string outdp_s;
	std::string outup_s;
	std::string outrp_s;
	if ( (ret = tcp_connect(&sockfd, "user.iu-eye.com","80",10)) != 0)
	{
		ret = DYNDNS_ERR_SETSOCKOPT;
		goto failed;
	}

	outdp_s = ddns::base64_encode((unsigned char*)piu->dev_userpwd, strlen(piu->dev_userpwd));
	outup_s = ddns::base64_encode((unsigned char*)piu->iueye_userpwd, strlen(piu->iueye_userpwd));
	outrp_s = ddns::base64_encode((unsigned char*)piu->rtsp_userpwd, strlen(piu->iueye_userpwd));

	strncpy(outdp, outdp_s.c_str(), outdp_s.size());
	strncpy(outup, outup_s.c_str(), outup_s.size());
	strncpy(outrp, outrp_s.c_str(), outrp_s.size());

//  snprintf(sendbuf,sizeof(sendbuf),IUEYE_UPDATE_FORMAT,
//          piu->iueye_username,piu->iueye_userpwd,
//          piu->dev_username,piu->dev_userpwd,piu->rtsp_username,piu->rtsp_userpwd,
//          piu->dev_ipaddr,piu->dev_webport,piu->rtsp_port,"user.iu-eye.com");
//
	snprintf(sendbuf,sizeof(sendbuf),IUEYE_UPDATE_FORMAT,
			 piu->iueye_username,outup,
			 piu->dev_username,outdp,piu->rtsp_username,outrp,
			 piu->dev_ipaddr,piu->dev_webport,piu->rtsp_port,"user.iu-eye.com");
//  printf("-----sendreq:%s, len =%d\n",sendbuf,strlen(sendbuf));
	send_tval.tv_sec  = 10;
	send_tval.tv_usec = 0;
	if (setsockopt(sockfd,SOL_SOCKET,SO_SNDTIMEO,(char *)&send_tval,sizeof(send_tval)) < 0)
	{
		ret = DYNDNS_ERR_SETSOCKOPT;
		goto failed;
	}

	recv_tval.tv_sec  = 10;
	recv_tval.tv_usec = 0;
	if (setsockopt(sockfd,SOL_SOCKET,SO_RCVTIMEO,(char *)&recv_tval,sizeof(recv_tval)) < 0)
	{
		ret = DYNDNS_ERR_SETSOCKOPT;
		goto failed;
	}

	if (send(sockfd,sendbuf, strlen(sendbuf),0) < 0)
	{
		perror("send failed");
		if (errno == EAGAIN || errno == EWOULDBLOCK)
			ret = DYNDNS_ERR_SEND_TIMEOUT;
		else
			ret = DYNDNS_ERR_SEND;
		goto failed;
	}

	if ( (ret = recv(sockfd, recvbuf, DYNDNS_HTTP_RESPONSE_BUFFER_SIZE, 0) )< 0 )
	{
		perror("receive failed");
		if (errno == EAGAIN || errno == EWOULDBLOCK)
			ret = DYNDNS_ERR_RECEIVE_TIMEOUT;
		else
			ret = DYNDNS_ERR_RECEIVE;
		goto failed;
	}
	if(strstr(recvbuf,"Update-OK") != NULL)
		ret = DYNDNS_ERR_OK;
	else if(strstr(recvbuf,"ERRIDS_SERVER_NOAUTH") != NULL)
		ret = DYNDNS_ERR_badauth;
	else if(strstr(recvbuf,"ERRIDS_SERVER_NOID") != NULL)
		ret = DYNDNS_ERR_badauth;
	else if(strstr(recvbuf,"ERRIDS_SERVER_OVER") != NULL)
		ret = DYNDNS_ERR_abuse;
	else if(strstr(recvbuf,"ERRIDS_SERVER_ERR_IDDISABLE") != NULL)
		ret = DYNDNS_ERR_abuse;
	else if(strstr(recvbuf,"ERRIDS_SERVER_ERR_PARAM") != NULL)
		ret = DYNDNS_ERR_nohostuser;
	else
		ret = DYNDNS_ERR_UNKNOWN;

//  printf("<%s>:(%d), retc=%s, ret=%d\n",__FUNCTION__,__LINE__,recvbuf,ret);
	close(sockfd);
	sockfd = -1;

	return ret;

failed:
	if (sockfd != -1)
		close(sockfd);

	return ret;
}

extern int              dyndns_update_flag;
extern char             dyndns_feedback_info[][DYNDNS_FEEDBACK_INFO_BUFFER_SIZE];

extern const char		*dyndns_param_chk_err_en[];
extern const char		*dyndns_feedback_info_list_en[];
extern const char		*dyndns_param_chk_err_ch[];
extern const char		*dyndns_feedback_info_list_ch[];


/**********************************************************
	Just	For Urmet DDNS API and  Urment Upload Event API
***********************************************************/

#define URMET_DDNS_HOST        "ddns.urmet.com"
#define URMET_NOTIFY_HOST      "www.cloud.urmet.com"
#define URMET_DDNS_SERV        "8080"

#define URMET_DDNS_REG_HTTP_FORMAT \
	"http://" URMET_DDNS_HOST "/generate_id/?" \
	"local_ip=%s&" \
	"media_port=%u&" \
	"http_port=%u&" \
	"ch_number=%u&" \
	"dev_type=%s&" \
	"dev_name=%s&" \
	"dev_mac=%s&" \
	"hash=%s" /*<sha1(dev_mac+'06888290019 '+dev_type)>*/

//http://www.ddns.urmet.com/ddns/update_info/

#define URMET_DDNS_UPDATE_HTTP_FORMAT \
	"http://" URMET_DDNS_HOST "/update_info/?" \
	"local_ip=%s&" \
	"dev_id=%s&" \
	"dev_mac=%s&" \
	"media_port=%u&" \
	"http_port=%u&" \
	"dev_name=%s&" \
	"dev_type=%s&" \
	"hash=%s" 	/*<sha1(dev_mac+'06888290019 '+dev_type)>*/


#define URMET_DDNS_UPLOAD_EVENT_FORMAT \
		"http://" URMET_NOTIFY_HOST "/tool/webapi/public/pn_raise_event_nvr/?uid=%s&event_id=%s&channel_id=%s&channel_name=%s&desc=%s"
#ifdef _MXML_4_0_4_
#define MXML_DESC MXML_DESCEND_ALL
#else
#define MXML_DESC MXML_DESCEND
#endif
#define URMET_FNDXMLTXT(node, top, name, des, ret, jump)\
	do{\
		if((top) && ((node) = mxmlFindElement(node, top, name, NULL, NULL, MXML_DESC))){\
			const char *txt = NULL;\
			if(txt == mxmlGetOpaque(node)){\
				for (unsigned int i = 0; i < sizeof(des); i++){\
					des[i] = '\0';\
				}\
			}else{\
			}\
		}else{\
			printf("[xml]error:\"%s\" can not find!\n", name);\
			ret = -1;\
			goto jump;\
		}\
	}while(0)

#define URMET_FNDXMLINT(node, top, name, des, ret, jump)\
do{\
if((top) && ((node) = mxmlFindElement(node, top, name, NULL, NULL, MXML_DESC))){\
	(des) = mxmlGetInteger(node);\
}else{\
	ret = -1;\
	goto jump;\
}\
}while(0)

static mxml_type_t type_cb(mxml_node_t *node)
{
	if(!strcmp(node->value.element.name, "MediaPort")
	||!strcmp(node->value.element.name, "HttpPort") 
	||!strcmp(node->value.element.name, "ChannelNum"))
		return MXML_TYPE_INTEGER;
	else 
		return MXML_TYPE_OPAQUE;
}
int urmet_parse_devinfo(const char *rec ,URMET_DevInfo_t *devinfo)
{
	int ret = 0;	
	char result[64] = {0};	
	mxml_node_t *pos = NULL;
#ifdef _MXML_4_0_4_
	mxml_node_t* tree = mxmlLoadString(NULL, NULL, rec);
#else
	mxml_node_t* tree = mxmlLoadString(NULL, rec, type_cb);
#endif
	
	if(NULL == tree)
	{
		URMET_DBG_PRINT("mxmlLoadString error return NULL\n");
		return -1;
	}	
	mxml_node_t* top = mxmlFindElement(tree, tree, "response", NULL, NULL, MXML_DESC);
	if(NULL == top){
		URMET_DBG_PRINT("mxmlFindElement error!\n");
		ret = -1;
		goto FAIL;
	}
	pos = top;
	URMET_FNDXMLTXT(pos, top, "result", result, ret, FAIL);
	if(!strncmp(result, "Success!", 8)){
		URMET_FNDXMLTXT(pos, top, "DeviceID", devinfo->s8DevID, ret, FAIL);
		URMET_FNDXMLTXT(pos, top, "RemoteIP", devinfo->s8RemoteIP, ret, FAIL);
		URMET_FNDXMLTXT(pos, top, "LocalIP", devinfo->s8LocalIP, ret, FAIL);
		URMET_FNDXMLINT(pos, top, "MediaPort", devinfo->u16MediaPort, ret, FAIL);
		URMET_FNDXMLINT(pos, top, "HttpPort", devinfo->u16HttpPort, ret, FAIL);
		URMET_FNDXMLINT(pos, top, "ChannelNum", devinfo->u32ChannelNum, ret, FAIL);
		URMET_FNDXMLTXT(pos, top, "DevType", devinfo->s8DevType, ret, FAIL);
		URMET_FNDXMLTXT(pos, top, "DevName", devinfo->s8DevName, ret, FAIL);
		URMET_FNDXMLTXT(pos, top, "Mac", devinfo->s8DevMac, ret, FAIL);
	}else{
		ret = -1;
	}
	FAIL:
		mxmlDelete(tree);
		return ret;
}	
static size_t callback_write_file(void *ptr, size_t size, size_t nmemb, void *userp)  
{	
	if(ptr)
	{
		memcpy(userp, ptr, size * nmemb); 		
	}
	return size * nmemb;	 //????????????��, ???????????, ?????????.  
}	
static int urmet_curl_do(const char *msg, char *recv, int reclen)
{
	CURL *curl = NULL;  
	CURLcode res = CURL_LAST;  
	//curl_global_init(CURL_GLOBAL_DEFAULT);  
	curl = curl_easy_init(); 
	if(curl)
	{
		curl_easy_setopt(curl, CURLOPT_URL, msg);			//?????????URI  
		curl_easy_setopt(curl, CURLOPT_TIMEOUT, 20);        //???��??  
		//curl_easy_setopt(curl, CURLOPT_HEADER, 1);
		curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1);        //???????????  
		curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L); 
		curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L); 
		curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, callback_write_file); //???????????????????  
		curl_easy_setopt(curl, CURLOPT_WRITEDATA, recv);  
  
		res = curl_easy_perform(curl);  
		if(res != CURLE_OK)  
		{  
			fprintf(stdout,"curl execute fail,%d:\n%s\n", res,
				curl_easy_strerror(res));
			fflush(stdout);
		}
	}
	curl_easy_cleanup(curl); 
	 //curl_global_cleanup(); 
	return res;
}
static  int urmet_parse_ip(const char *rec, char *ip)
{
	const char *pos = strstr(rec, ":");
	if(pos != NULL)
	{
		strcpy(ip, pos + strcspn(pos, "0123456789"));
	}
	else
	{
		return -1;
	}
	return 0;
}
static int urmet_curl_escape(const char* src, char* des)
{
	CURL *curl = curl_easy_init();

	char *p = curl_easy_escape(curl, src, strlen(src));

	strcpy(des, p);

	if (p)
	{
		free(p);
		p = NULL;
	}

	curl_easy_cleanup(curl);
	return strlen(des);
}
static int SHA2Str(URMET_DevInfo_t *devInfo, char * hasstr)
{
	char* pos = NULL;
	//int i = 0;
	char hassrc[128] = {0};
	unsigned char hasout[64] = {0};
	sprintf(hassrc,"%s06888290019%s",devInfo->s8DevMac,devInfo->s8DevType);
	//printf("src str:%s\n", hassrc);
	SHA1((unsigned char *)hassrc,strlen(hassrc), hasout);
	pos = hasstr;
	for(int i = 0; i < 20; i++)
	{
		pos += sprintf(pos, "%02x", hasout[i]);
	}
	//printf("des str:%s\n", hasstr);
	return 0;
}
int URMET_UpdateDDNS(URMET_DevInfo_t *pup)
{
	char msg[1024] = {0};
	char rec[1024] = {0};
	char hasstr[64] = {0};
	//char hassrc[256] = {0};

	SHA2Str(pup, hasstr);	
	urmet_curl_escape(pup->s8LocalIP, pup->s8LocalIP);
	urmet_curl_escape(pup->s8DevID, pup->s8DevID);
	urmet_curl_escape(pup->s8DevMac, pup->s8DevMac);
	urmet_curl_escape(pup->s8DevName, pup->s8DevName);
	urmet_curl_escape(pup->s8DevType, pup->s8DevType);

	sprintf(msg,URMET_DDNS_UPDATE_HTTP_FORMAT, pup->s8LocalIP, pup->s8DevID,
		pup->s8DevMac, pup->u16MediaPort, pup->u16HttpPort,
		pup->s8DevName, pup->s8DevType, hasstr);

	URMET_DBG_PRINT("\n%s\n",msg);
	if(urmet_curl_do(msg, rec, sizeof(rec)))
	{
		return DYNDNS_ERR_CONNECT;
	}
	URMET_DBG_PRINT("\n%s\n",rec);
	return 0;
}
int URMET_GetMyIPAddr(char *ip)
{
	char msg[128] = {0};
	char rec[1024] = {0};
	sprintf(msg,"http://%s/myip.php",URMET_DDNS_HOST);
	
	URMET_DBG_PRINT("\n%s\n",msg);
	if(urmet_curl_do(msg, rec, sizeof(rec)))
	{
		return DYNDNS_ERR_CONNECT;
	}
	URMET_DBG_PRINT("\n%s\n",rec);
	
	urmet_parse_ip(rec, ip);
	URMET_DBG_PRINT("parse_ip:%s\n", ip);
	return 0;
}
int URMET_GenerateDDNSId(URMET_DevInfo_t *pgen, char* ddnsID)
{
	char msg[1024] = {0};
	char rec[4096] = {0};
	char hasstr[64] = {0};
	//char s8DevName[64] = {0};
	URMET_DevInfo_t info = {0};
	//int i = 0;
	SHA2Str(pgen, hasstr);

	urmet_curl_escape(pgen->s8LocalIP, pgen->s8LocalIP);
		urmet_curl_escape(pgen->s8DevID, pgen->s8DevID);
		urmet_curl_escape(pgen->s8DevMac, pgen->s8DevMac);
		urmet_curl_escape(pgen->s8DevName, pgen->s8DevName);
		urmet_curl_escape(pgen->s8DevType, pgen->s8DevType);
	
	sprintf(msg,URMET_DDNS_REG_HTTP_FORMAT,pgen->s8LocalIP,pgen->u16MediaPort,
		pgen->u16HttpPort,pgen->u32ChannelNum,
		pgen->s8DevType,pgen->s8DevName,pgen->s8DevMac,hasstr);

	URMET_DBG_PRINT("\n%s\n", msg);

	if(urmet_curl_do(msg, rec, sizeof(rec)))
	{	
		return DYNDNS_ERR_CONNECT;
	}
	
	URMET_DBG_PRINT("\n%s\n",rec);
	if(-1 == urmet_parse_devinfo(rec,&info))
	{
		URMET_DBG_PRINT("parse devinfo error!\n");
		return -1;
	}
	strcpy(ddnsID, info.s8DevID);
	return 0;
}
int URMET_GetInfoByDDNSId(URMET_DevInfo_t *devinfo, const char* dev_id)
{
	char msg[128] = {0};
	char rec[1024 * 4] = {0};
#if 0
	sprintf(msg,"http://%s/get_info/?dev_id=%s", URMET_DDNS_HOST,dev_id);
#else
	sprintf(msg,"http://%s/get_info?dev_id=%s", URMET_DDNS_HOST,dev_id);
#endif
	URMET_DBG_PRINT("\n%s\n",msg);
	if(urmet_curl_do(msg, rec, sizeof(rec)))
	{
		return DYNDNS_ERR_CONNECT;
	}
	URMET_DBG_PRINT("\n%s\n",rec);

	return urmet_parse_devinfo(rec, devinfo);
}
int URMET_UploadEvent(const URMET_Event_t *event)
{
	/*
	http://www.ddns.urmet.com/tool/webapi/public/pn_raise_event_nvr/?uid=<uid_device>&event_id=<event_id>&channel_id=<channel_id>&channel_name=<channel_label>&desc=<description>
	*/
	int ret = 0;
	std::string msg;
	char rec[1024] = {0};

	CURL *curl = curl_easy_init();

	char *des = curl_easy_escape(curl, event->desc.c_str(), strlen(event->desc.c_str()));
	curl_easy_cleanup(curl);
	std::string desc(des);

	if(!des)
	{
		free(des);
		des = NULL;
	}

	msg.reserve(1024);
	msg.append("http://").append(URMET_NOTIFY_HOST).append("/tool/webapi/public/pn_raise_event_nvr/?");
	msg.append("uid=").append(event->uuid);
	msg.append("&event_id=").append(event->event_id);
	msg.append("&channel_id=").append(event->channel_id);
	msg.append("&channel_name=").append(event->channel_name);
	msg.append("&desc=").append(event->desc);

	// http://"URMET_NOTIFY_HOST"/tool/webapi/public/pn_raise_event_nvr/?uid=%s&event_id=%s&channel_id=%s&channel_name=%s&desc=%s

	// sprintf(msg.c_str(), URMET_DDNS_UPLOAD_EVENT_FORMAT,
	// 	event->s8Uid,
	// 	event->s8EventId,
	// 	event->s8ChnId,
	// 	event->s8ChnName,
	// 	desc);

	URMET_DBG_PRINT("\n%s\n",msg.c_str());
	if(urmet_curl_do(msg.c_str(), rec, sizeof(rec)))
	{
		return DYNDNS_ERR_CONNECT;
	}
	URMET_DBG_PRINT("\n%s\n",rec);

	//char *str = strstr(rec, "200");
	//if(!str)ret = -1;	
	return ret;
}

/**********************************************************
			Just	For LG DDNS API 
***********************************************************/



/*************************************
 * Description: all of the LGDDNS api
 * @param
 * ip [in]: the ddns service ip,or domain;
 * port [out]: the ddns service port
 * 
*************************************/

//static int GetMyIPAndMac(const char *dnsserv, const int port,char *myIp, char* myMac)
//{
	//DDNSClient *ins = DDNSClient::getInstance();
	//const char * mac = ins->GetMac("eth0");
	//if(NULL == mac)
	//{
		//return -1;
	//}	
	//memcpy(myMac, mac, LG_MAX_MAC_LENGTH);
	//REP_NOTIFIER notReply = {0};

	/*??????????y????????????IP,????????DDNS???????????????????IP,
	???web??????????????????��????IP????????UI????????*/
	/*
	if(LGDDNS_IPNotifier(dnsserv, port, &notReply) < 0)
	{
		LGDDNS_DBG_PRINT(LGDDNS_ERR, "LGDDNS_IPNotifier() err!\n");
		return -1;
	}
	strncpy(myIp , notReply.ipaddr, LG_MAX_IP_ADDRESS);
	*/
	//return 0;
//}

/*Encription = 0, false��?Encription = 1 ,true*/
/*
 *Description: get device wan ip��?domain name resolution
 *argv2 [Encription] [in]: if encrypt
 *argv3 [notReply] [out]
 */
int LGDDNS_IPNotifier(const char* ip, const int port, const char Encription,REP_NOTIFIER *notReply)
{
	DDNSClient *ins = DDNSClient::getInstance();
	char desIP[LG_MAX_IP_ADDRESS] = {0};
	if(NULL == ins)
	{
		LGDDNS_DBG_PRINT(LGDDNS_ERR,"DDNSClient::getInstance() err!\n");
		return -1;
	}
	ipNorifier ipn = {0};
	ipn.flg = Encription;
	ipn.tot = sizeof(struct ipNorifier) - sizeof(int);
	memcpy(ipn.command, IP_NOTIF_REQ, 3);
	
	int ret = ins->GetIPAddr(ip, desIP);
	if(ret < 0)
		return ret;
	
	const ipNotifierReply* pReply = ins->IPNotifier(desIP, port, &ipn);
	if(NULL == pReply)
	{
		return -1;
	}
	memcpy(notReply, pReply, sizeof(REP_NOTIFIER));	
	delete pReply;
	return 0;
}
/*
 * Description: if ip changed ,do update ip and the related parameter.
 * @param
 * hostUpdate [in]: the latest ip and the related parameter	
 * statReply [out]: response
 * 
 * @return -1 : error; 0 : success 
 */
int LGDDNS_IPUpdate(const char* ip, const int port, LG_Host_Update *hostUpdate, LG_DDNS_Status *statReply)
{
	DDNSClient *ins = DDNSClient::getInstance();
	char desIP[LG_MAX_IP_ADDRESS] = {0};
	
	if(NULL == ins)
	{
		LGDDNS_DBG_PRINT(LGDDNS_ERR, "DDNSClient::getInstance() err!\n");
		return -1;
	}

	ipUpdate ipu = {0};
	const char *pmac = ins->GetMac("eth0");
	if(NULL == pmac)
	{
		LGDDNS_DBG_PRINT(LGDDNS_ERR, "ins->GetMac() err!\n");
		return -1;
	}

	strncpy(ipu.mac, pmac, LG_MAX_MAC_LENGTH);
	ipu.tot = sizeof(struct ipUpdate) - sizeof(int);
	ipu.flg = hostUpdate->flg;
	memcpy(ipu.command, HOST_UPDATE_REQ, 3);
	ipu.http_port = hostUpdate->http_port;
	memcpy(ipu.model, hostUpdate->model, LG_MAX_MODEL_LENGTH);
	ipu.modelType = hostUpdate->modelType;
	memcpy(ipu.version, hostUpdate->version, LG_MAX_VERSION_SIZE);
	memcpy(ipu.etc, hostUpdate->etc, LG_MAX_ETC_LENGTH);

	int ret = ins->GetIPAddr(ip, desIP);
	if(ret <0)
		return ret;
	const LG_DDNS_Status* pReply = ins->IPUpdate(desIP, port, &ipu);
	if(NULL == pReply)
	{
		return -1;
	}
	memcpy(statReply, pReply, sizeof(LG_DDNS_Status));
	delete pReply;
	return 0;
}
/*
 * regisger new domain 
 * @param 
 * hostModify :[in]the register info
 * statReply  :[out]response 
 * 
 * @return -1 : error; 0 : success 
 */
int LGDDNS_HostUpdate(const char* ip, const int port, LG_Host_Modify *hostModify, LG_DDNS_Status *statReply)
{
	DDNSClient *ins = DDNSClient::getInstance();
	char desIP[LG_MAX_IP_ADDRESS] = {0};
	if(NULL == ins)
	{
		LGDDNS_DBG_PRINT(LGDDNS_ERR, "DDNSClient::getInstance() err!\n");
		return -1;
	}

	addHost ahu = {0};
	const char *pmac = ins->GetMac("eth0");
	if(NULL == pmac)
	{
		LGDDNS_DBG_PRINT(LGDDNS_ERR, "ins->GetMac() err!\n");
		return -1;
	}
	strncpy(ahu.mac, pmac, LG_MAX_MAC_LENGTH);

	ahu.tot = sizeof(addHost) - sizeof(int);
	memcpy(ahu.command, HOST_ADD_REQ, 3);
	ahu.flg = hostModify->flg;

	ahu.http_port = hostModify->http_port;
	memcpy(ahu.hostName, hostModify->hostName, LG_MAX_HOST_NAME);
	memcpy(ahu.modelName, hostModify->modelName, LG_MAX_MODEL_LENGTH);
	ahu.modelType = hostModify->modelType;
	memcpy(ahu.version, hostModify->version, LG_MAX_VERSION_SIZE);
	memcpy(ahu.etc, hostModify->etc, LG_MAX_ETC_LENGTH);

	int ret = ins->GetIPAddr(ip, desIP);
	if(ret <0)return ret;

	const LG_DDNS_Status* pReply = ins->HostUpdate(desIP, port, &ahu);
	if(NULL == pReply)
	{
		return -1;
	}
	memcpy(statReply, pReply, sizeof(LG_DDNS_Status));
	delete pReply;

	return 0;
}
/*
 * Description: From the server to delete the domain name
 * @param: 
 * hostDel   :[in]
 * statReply :[out]
 * 
 * @return -1 : error; 0 : success 
 */
int LGDDNS_DeleteUpdate(const char* ip, const int port, const LG_Host_Del *hostDel, LG_DDNS_Status *statReply)
{
	DDNSClient *ins = DDNSClient::getInstance();
	const char *pmac = NULL;
	deleteHost dhu = {0};
	char desIP[LG_MAX_IP_ADDRESS] = {0};

	if(NULL == ins)
	{
		LGDDNS_DBG_PRINT(LGDDNS_ERR, "DDNSClient::getInstance() err!\n");
		return -1;
	}
	
	pmac = ins->GetMac("eth0");
	if(NULL == pmac )
	{
		LGDDNS_DBG_PRINT(LGDDNS_ERR, "ins->GetMac() err!\n");
		return -1;
	}
	strncpy(dhu.mac, pmac, LG_MAX_MAC_LENGTH);
	dhu.tot = sizeof(deleteHost) - sizeof(int);
	dhu.flg = hostDel->flg;
	
	strncpy(dhu.ip, hostDel->ip, LG_MAX_IP_ADDRESS);
	strncpy(dhu.hostName, hostDel->hostName, LG_MAX_HOST_NAME);
	memcpy(dhu.command, HOST_DEL_REQ, 3);

	if(ins->GetIPAddr(ip, desIP) < 0)
		return -1;
	LG_DDNS_Status* pReply = ins->DeleteUpdate(desIP, port, &dhu);
	if(NULL == pReply)
	{
		return -1;
	}
	memcpy(statReply, pReply, sizeof(LG_DDNS_Status));
	delete pReply;
	return 0;
}
/*
 * Description: register the host domain, automic delete the old domain automatically   
 * Note: you can just call LGDDNS_Update, need not call LGDDNS_HostUpdate or LGDDNS_DeleteUpdate
 * @param 
 * hostModify :[in]
 *
 * @return 
 *  0  : success
 * -1  : Error; 
 * -11 : same host name already exist
 */
int LGDDNS_Update(const char* ip, const int port, const LG_Host_Modify* hostModify)
{
	DDNSClient *ins = DDNSClient::getInstance();
	char desIP[LG_MAX_IP_ADDRESS] = {0};
	if(NULL == ins)
	{
		LGDDNS_DBG_PRINT(LGDDNS_ERR, "DDNSClient::getInstance() err!\n");
		return -1;
	}

	addHost ahu = {0}; 
	const char *pmac = ins->GetMac("eth0");
	if(NULL == pmac)
	{
		LGDDNS_DBG_PRINT(LGDDNS_ERR, "ins->GetMac() err!\n");
		return -1;
	}

	strncpy(ahu.mac, pmac, LG_MAX_MAC_LENGTH);

	ahu.tot = sizeof(addHost) - sizeof(int);
	memcpy(ahu.command, HOST_ADD_REQ, 3);
	ahu.flg = hostModify->flg;
	strncpy(ahu.ip, hostModify->ip, LG_MAX_IP_ADDRESS);
	ahu.http_port = hostModify->http_port;
	strncpy(ahu.hostName, hostModify->hostName, LG_MAX_HOST_NAME);
	strncpy(ahu.modelName, hostModify->modelName, LG_MAX_MODEL_LENGTH);
	ahu.modelType = hostModify->modelType;
	strncpy(ahu.version, hostModify->version, LG_MAX_VERSION_SIZE);
	memcpy(ahu.etc, hostModify->etc, LG_MAX_ETC_LENGTH);
	/*get the remote ddns server ip*/
	int ret = ins->GetIPAddr(ip, desIP);
	if(ret <0)return ret;

	return ins->DoUpdate(desIP, port, &ahu);
}
/*
 * Description: �ӷ�������ȡ����ip   
 * Note: ���޷��Ӵ����ddns_id�ķ�������ȡip����ddns_id��Ϊ����ֵ�����Զ���������������ȡ
 *		 ddns_idֵ�� DYNDNS_DNS_SERVER_LOREXDDNS��DYNDNS_DNS_SERVER_FLIRDDNS��
 *				    DYNDNS_DNS_SERVER_NIGHTOWLDVR��DYNDNS_DNS_SERVER_NOIP
 * @param 
 * ddns_id :[DDNS_SERVER_ID]
 * my_ip   �����ص�����ip
 * @return 
 *  E_DYNDNS_ERR_CODE
 */
int DDNS_GetExternIP(DDNS_SERVER_ID ddns_id, char *my_ip)
{
	int ret; //n, i ;
	int sockfd = -1;
	//struct timeval send_tval,recv_tval;
	const char *ip_server, *ip_server_url, *ip_server_port;
	int dns_ip_server_table_index = DYNDNS_IP_SERVER_MAX;
	//ddns_id = DYNDNS_DNS_SERVER_LOREXDDNS;
	switch(ddns_id)
	{
		case DYNDNS_DNS_SERVER_LOREXDDNS:
			dns_ip_server_table_index = DYNDNS_IP_SERVER_LOREX;
			ip_server_port = "8245";
			break;
		case DYNDNS_DNS_SERVER_FLIRDDNS:			
			dns_ip_server_table_index = DYNDNS_IP_SERVER_FLIR;
			ip_server_port = "8245";
			break;
		case DYNDNS_DNS_SERVER_NIGHTOWLDVR:				
			dns_ip_server_table_index = DYNDNS_IP_SERVER_OWL;
			ip_server_port = "80";
			break;
		case DYNDNS_DNS_SERVER_NOIP:				
			dns_ip_server_table_index = DYNDNS_IP_SERVER_NOIP;
			ip_server_port = "80";
			break;
		default:
			dns_ip_server_table_index = DYNDNS_IP_SERVER_MAX;
			ip_server_port = NULL;
			break;
	}
	
	ip_server	  = dns_ip_server_table[dns_ip_server_table_index].dyndns_ip_server_name;
	ip_server_url = dns_ip_server_table[dns_ip_server_table_index].dyndns_ip_server_url;

	if(ip_server && ip_server_url && ip_server_port)
	{
		DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"ip_server:%s,ip_server_url:%s,ip_server_port=%s\n",
			ip_server, ip_server_url, ip_server_port);
		if ((ret = tcp_connect(&sockfd, ip_server, ip_server_port, 10)) > 0)
		{
			if (ret == DYNDNS_ERR_CONNECT_TIMEOUT)
				ret = DYNDNS_ERR_CONNECT_IP_TIMEOUT;
			goto failed;
		}
		ret = SendGetIpMsg(sockfd, ip_server, ip_server_url);
		if(ret != 0)
			goto failed;

		if ((ret = do_parse_my_ip_address(resp_buffer,my_ip)) < 0)
		{
			DBG_DYNDNS_PRINT(DBG_LEVEL_INFO,"Request Ip address failed! Ip Server response error!");
			ret = DYNDNS_ERR_IP_RESPONSE;
			goto failed;
		}
	}
	else
	{
		if (GetMyIpAddr(my_ip) < 0)
		{
			ret = DYNDNS_ERR_IP_RESPONSE;
				goto failed;
		}
	}

	if (sockfd != -1)
		close(sockfd);
	sockfd = -1;

	return DYNDNS_ERR_OK;

failed:
	if (sockfd != -1)
		close(sockfd);

	return ret;
}
#endif