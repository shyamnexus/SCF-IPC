/******************************************************************************
File Name   : ser.c
Version       : 
Author        : software group
Created       : 2015/9/28
Description   : 
History       :
Author      : pei
Modification:  
******************************************************************************/
//#include <upnpsearch_ser.h>

#pragma once

#include <iostream>
#include <sys/types.h>
#include <sys/socket.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <pthread.h>
#include<time.h>
#include <string.h>
#include <sys/prctl.h>
#include "mxml.h"
//#include "upnpdiscover.h"
#include "rs_securec.h"
#include "cmder.h"

#define MCAST_PORT 1900
#define MCAST_ADDR "239.255.255.250"
#define NOTIFY_MY_HTTP_FORMAT_C   "HTTP/1.1 200 OK\r\n"\
                        "CACHE-CONTROL: max-age=3600\r\n"\
                        "DATE: %s GMT\r\n"\
                        "EXT: \r\n"\
                        "LOCATION: %s\r\n"\
						"ST: upnp:rootdevice\r\n"\
						"USN: uuid:%s::upnp:rootdevice\r\n\r\n"
#define HTTP_FORMAT_C   "HTTP/1.1 200 OK\r\n"\
                        "CONTENT-LENGTH: %d\r\n"\
                        "CONTENT-TYPE: text/xml \r\n"\
                        "DATE: %s GMT\r\n"\
                        "LAST-MODIFIED: %s GMT\r\n"\
						"X-User-Agent: redsonic\r\n"\
						"CONNECTION: close\r\n\r\n"

#define NOTIFY_UPNP_C_1 "NOTIFY * HTTP/1.1\r\n"\
	                    "HOST: %s:1900\r\n"\
                        "CACHE-CONTROL: max-age=3600\r\n"\
                        "LOCATION: %s\r\n"\
                        "NT: %s\r\n"\
                        "NTS: ssdp:alive\r\n"\
						"USN: uuid:%s\r\n\r\n"



//static unsigned short upnpport ;
//static pthread_t gtcppid, gudppid;


//static unsigned short upnpwebport;
static unsigned short upnpwebport(unsigned short i = 0)
{
	//static unsigned short upnpwebport;
	static unsigned short port = 0;
	if(i != 0)port = i;
	
	return port;
}


//static char grunflag;
static char grunflag(char i = 0)
{
	static char time = 0;
	if(i != 0)time = i;
	return time;
}


//static const char *wday[]={"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};

static char *wday(int i)
{
	static const char *wday[]={"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
	static char day[4]={0};
	rs_strncpy_s(day, 4 ,wday[i], 4-1);
	return day;
}


//static const char *wmonth[]={"Jan","Feb","Mar","Apr","May","Jun","Jul",
//	"Aug","Sep","Oct","Nov","Dec"};

static char *wmonth(int i)
{
	static const char *wmonth[]={"Jan","Feb","Mar","Apr","May","Jun","Jul",
	"Aug","Sep","Oct","Nov","Dec"};
	static char month[4]={0};
	rs_strncpy_s(month, 4, wmonth[i], 4-1);
	return month;
}


void *udpSend(void *arg);
void *tcpConnect(void *arg);


class Sta
{
public:
	 char ip_address[64];
	 char gupnpUid[20];
	 char gUpnp_flag[64];
	 char gUpnp_name[64];
	 char gUpnp_url[64];
	 char gmanufacturer[64];

	 bool f_udprun;
	 bool f_tcprun;

	 unsigned short upnpport ;
	 pthread_t gtcppid, gudppid;
	 
	Sta()
	{
		rs_memset_s(ip_address, sizeof(ip_address), 0, sizeof(ip_address));
		rs_memset_s(gupnpUid, sizeof(gupnpUid), 0, sizeof(gupnpUid));
		rs_memset_s(gUpnp_flag, sizeof(gUpnp_flag), 0, sizeof(gUpnp_flag));
		rs_memset_s(gUpnp_name, sizeof(gUpnp_name), 0, sizeof(gUpnp_name));
		rs_memset_s(gUpnp_url, sizeof(gUpnp_url), 0, sizeof(gUpnp_url));
		rs_memset_s(gmanufacturer, sizeof(gmanufacturer), 0, sizeof(gmanufacturer));
		upnpport = 0;
		gtcppid = 0;
		gudppid = 0;
		f_tcprun = false;
		f_udprun = false;
	}
	static Sta &instance()
	{
		static Sta st;
		return st;
	}
};

//Sta::instance().gtcppid


inline void upnpNotify(char *uid)
{
	int sfd=0,rs = 0, loop = 0;
//	struct sockaddr_in client_addr;
	struct addrinfo hints, *res ;
	sfd=socket(AF_INET,SOCK_DGRAM,0);
	if(sfd<0)
	{
		perror("socket error");
	}

	struct ip_mreq mreq;
	mreq.imr_multiaddr.s_addr=inet_addr(MCAST_ADDR);
	mreq.imr_interface.s_addr=htonl(INADDR_ANY);
	if(setsockopt(sfd,IPPROTO_IP,IP_ADD_MEMBERSHIP,&mreq,sizeof(mreq))<0)
	{
		perror("upnpnotifyIP_ADD_MEMBERSHIP");
		return ;
	}
	
	if(setsockopt(sfd,IPPROTO_IP,IP_MULTICAST_LOOP,&loop,sizeof(loop))<0){
		perror("upnpnotifyIP_MULTICAST_LOOP");
		return ;
	}
	bzero(&hints, sizeof(struct addrinfo));
	hints.ai_flags = AI_PASSIVE;
	hints.ai_family = AF_INET;
	hints.ai_protocol = IPPROTO_IP;
	hints.ai_socktype = SOCK_DGRAM;
	rs = getaddrinfo(MCAST_ADDR,"1900",&hints, &res);
	if(rs != 0)
	{
		fprintf(stderr, "upnpnotify error for %s",gai_strerror(rs));
		return ;
	}

//	char buffer[1024];
	//int lent = sizeof(client_addr);

	char descUrl[100] ;
	char nt[100] ;
	char ntconst[100] ;
	char usn[100] ;
	char send_buffer[1024];
	const char *descName = "upnpdevicedesc.xml";
	rs_sprintf_s(descUrl, sizeof(descUrl), "http://%s:%d/%s",Sta::instance().ip_address,Sta::instance().upnpport,descName);
	rs_sprintf_s(nt, sizeof(nt), "%s-%s",Sta::instance().gUpnp_flag,uid);
	rs_sprintf_s(ntconst, sizeof(ntconst), "upnp:rootdevice");
	rs_sprintf_s(usn, sizeof(usn), "%s::%s",nt,ntconst);
	rs_memset_s(send_buffer,sizeof(send_buffer),0,sizeof(send_buffer));
	rs_sprintf_s(send_buffer, sizeof(send_buffer), NOTIFY_UPNP_C_1,MCAST_ADDR,descUrl,ntconst,usn);
	if(sendto(sfd,send_buffer,strlen(send_buffer),0,res->ai_addr,res->ai_addrlen)<0)
	{
		perror("upnpsearch send error\n");
	}
	usleep(1000*200);
	rs_memset_s(send_buffer,sizeof(send_buffer),0,sizeof(send_buffer));
	rs_sprintf_s(usn, sizeof(usn), "%s-%s",Sta::instance().gUpnp_flag,uid);
	rs_sprintf_s(nt, sizeof(nt), "uuid:%s-%s",Sta::instance().gUpnp_flag,uid);
	rs_sprintf_s(send_buffer, sizeof(send_buffer), NOTIFY_UPNP_C_1,MCAST_ADDR,descUrl,nt,usn);
	if( sendto(sfd,send_buffer,strlen(send_buffer),0,res->ai_addr,res->ai_addrlen)<0)
	{
		perror("upnpsearch send error\n");
	}
	usleep(1000*200);
	rs_memset_s(send_buffer,sizeof(send_buffer),0,sizeof(send_buffer));
	rs_sprintf_s(nt, sizeof(nt), "urn:schemas-upnp-org:device:DigitalSecurityCamera:1");
	rs_sprintf_s(usn, sizeof(usn), "%s-%s::%s",Sta::instance().gUpnp_flag,uid,nt);
	rs_sprintf_s(send_buffer, sizeof(send_buffer), NOTIFY_UPNP_C_1,MCAST_ADDR,descUrl,nt,usn);
	if(sendto(sfd,send_buffer,strlen(send_buffer),0,res->ai_addr,res->ai_addrlen)<0)
	{
		perror("upnpsearch send error\n");
	}
	freeaddrinfo(res);
	close(sfd);  
}
inline void* udpSend(void *arg)
{
	prctl(PR_SET_NAME, (unsigned long)"udpSend", 0,0,0);
//	int *b = (int*)arg;
	int s=0,rs = 0;
	struct sockaddr_in Multi_addr;
	struct sockaddr_in client_addr;
	s=socket(AF_INET,SOCK_DGRAM,0);
	if(s<0)
	{
		perror("socket error");
	}
	Multi_addr.sin_family=AF_INET;
	Multi_addr.sin_port=htons(MCAST_PORT);
	Multi_addr.sin_addr.s_addr=htonl(INADDR_ANY);

#if 1

	struct ip_mreq mreq;
	mreq.imr_multiaddr.s_addr=inet_addr(MCAST_ADDR);
	mreq.imr_interface.s_addr=htonl(INADDR_ANY);
	if(setsockopt(s,IPPROTO_IP,IP_ADD_MEMBERSHIP,&mreq,sizeof(mreq))<0)
	{
		perror("IP_ADD_MEMBERSHIP");
	}
#endif   
	struct timeval stRecvTimeO;
	struct timeval stSendTimeO;

	stRecvTimeO.tv_sec = 3;
	stRecvTimeO.tv_usec = 0;
	int s32Ret = setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &stRecvTimeO, sizeof(stRecvTimeO));
	if (s32Ret < 0)
	{
		return NULL;
	}

	stSendTimeO.tv_sec = 3;
	stSendTimeO.tv_usec = 0;
	s32Ret = setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &stSendTimeO, sizeof(stSendTimeO));
	char buffer[1024];
	int lent = sizeof(client_addr);
		
	char descUrl[100] ;
	char send_buffer[1024];
	const char *descName = "upnpdevicedesc.xml";
	
	time_t time1;
	struct tm p ;
	char daytime[100]; 
	
	if (bind(s,(struct sockaddr *) &Multi_addr,sizeof(Multi_addr)) < 0)
	{
	   perror("bind error");
	}
	
	//while(grunflag())
	while(Sta::instance().f_udprun)
	{
		rs_memset_s(buffer,sizeof(buffer),0,sizeof(buffer));
		int recv_size=0;
		recv_size=recvfrom(s, buffer,sizeof(buffer),0,(struct sockaddr*)&client_addr,(socklen_t*)&lent);
		if(recv_size<0)
		{
			continue;
		}
       
		
		char check[9];
		int j = 0;
		int i;
		int size = 0;
		for(i=0;i<8;i++)
		{
			check[j++]=buffer[i];
		}
		const char *search = "M-SEARCH";
		

		if (memcmp(check, search, 8) == 0)
		{
			rs=socket(AF_INET,SOCK_DGRAM,0);
			if(rs<=0)
			{
				perror("upnpsearch socket error");
				continue;
			}
			stSendTimeO.tv_sec = 3;
			stSendTimeO.tv_usec = 0;
			s32Ret = setsockopt(rs, SOL_SOCKET, SO_SNDTIMEO, &stSendTimeO, sizeof(stSendTimeO));

			time(&time1);
			gmtime_r(&time1, &p);
			rs_sprintf_s(daytime, sizeof(daytime), "%s, %d %s %d %d:%d:%d",wday(p.tm_wday), p.tm_mday,
					wmonth(p.tm_mon), (1900+p.tm_year), p.tm_hour, p.tm_min, p.tm_sec);
			rs_sprintf_s(descUrl, sizeof(descUrl), "http://%s:%d/%s",Sta::instance().ip_address,Sta::instance().upnpport,descName);
			rs_memset_s(send_buffer,sizeof(send_buffer),0,sizeof(send_buffer));
			char nt[64];
			rs_sprintf_s(nt, sizeof(nt), "%s-%s",Sta::instance().gUpnp_flag,Sta::instance().gupnpUid);
			rs_sprintf_s(send_buffer, sizeof(send_buffer), NOTIFY_MY_HTTP_FORMAT_C,daytime,descUrl,nt);
			//DEBUG("udp send:%s\n", send_buffer);
			if((size = sendto(rs,send_buffer,strlen(send_buffer),0,(struct sockaddr*)&client_addr,sizeof(client_addr)))<0)
			{
				perror("upnpsearch send error\n");
			}
			close(rs);
		}
	}
	close(s);  
	Sta::instance().gudppid = 0;
	return NULL;
}

inline void* tcpConnect(void *arg)
{
	prctl(PR_SET_NAME, (unsigned long)"tcpConnect", 0,0,0);
	struct sockaddr_in client_addr;
	int lent = sizeof(client_addr);
	char buffer[1024];
	struct sockaddr_in hostaddr; 
	rs_memset_s((void *)&hostaddr, sizeof(hostaddr), 0, sizeof(hostaddr)); 
	hostaddr.sin_family = AF_INET;  

	
	hostaddr.sin_port = htons(Sta::instance().upnpport);  
	hostaddr.sin_addr.s_addr = htonl(INADDR_ANY); 

	
	int st=socket(AF_INET,SOCK_STREAM,0);
	int on = 1;
	int ret = setsockopt(st, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on) );
	if(ret !=0)
	{
		perror("enable address\n");
	}
	int b= bind(st,(struct sockaddr *)&hostaddr, sizeof(hostaddr));
	int app_sock=0;
	if(b != 0)
	{
		perror("bind error\n");
	}

	
	if(listen(st,1024)<0)
	{
		perror("listen error\n");
	}
	
	char nt[64];
	
	char xmlbuffer[2048];
	rs_memset_s(xmlbuffer,sizeof(xmlbuffer),0,sizeof(xmlbuffer));
	char head[64] = "<?xml version=\"1.0\" encoding=\"gbk\"?>";
	rs_memcpy_s(xmlbuffer, sizeof(xmlbuffer), head, strlen(head));
	char *tmpbuf = xmlbuffer + strlen(head);
	mxml_node_t *xml;
	xml = mxmlNewXML("1.0");
	mxml_node_t *root;
	mxml_node_t *version,*device;
	mxml_node_t *node;
	root = mxmlNewElement(xml,"root");
	mxmlElementSetAttr(root, "xmlns","urn:schemas-upnp-org:device-1-0");
	version = mxmlNewElement(root,"specVersion");
	node = mxmlNewElement(version,"major");
	mxmlNewText(node,0,"1");
	node = mxmlNewElement(version,"minor");
	mxmlNewText(node,0,"0");
	device = mxmlNewElement(root,"device");
	node = mxmlNewElement(device,"deviceType");
	mxmlNewText(node,0,"urn:schemas-upnp-org:device:DigitalSecurityCamera:1");
	node = mxmlNewElement(device,"friendlyName");
	rs_sprintf_s(nt, sizeof(nt), "%s %s - %s",Sta::instance().gmanufacturer,Sta::instance().gUpnp_name,Sta::instance().gupnpUid);
	mxmlNewText(node,0,nt);
	node = mxmlNewElement(device,"manufacturer");
	//const char* gmanufacturer_1=reinpreter_cast<gmanufacturer>(const char* )
	mxmlNewText(node,0,Sta::instance().gmanufacturer);
	node = mxmlNewElement(device,"manufacturerURL");
	mxmlNewText(node,0,Sta::instance().gUpnp_url);
	node = mxmlNewElement(device,"modelDescription");
	mxmlNewText(node,0,"IP Camera");
	node = mxmlNewElement(device,"modelName");
	rs_sprintf_s(nt, sizeof(nt), "%s %s",Sta::instance().gmanufacturer, Sta::instance().gUpnp_name);
	mxmlNewText(node,0,nt);
	node = mxmlNewElement(device,"modelNumber");
	mxmlNewText(node,0,Sta::instance().gUpnp_name);
	node = mxmlNewElement(device,"modelURL");
	mxmlNewText(node,0,Sta::instance().gUpnp_url);
//	node = mxmlNewElement(device,"modelName");
	node = mxmlNewElement(device,"serialNumber");
	mxmlNewText(node,0,Sta::instance().gupnpUid);
	rs_sprintf_s(nt, sizeof(nt), "uuid:%s-%s",Sta::instance().gUpnp_flag,Sta::instance().gupnpUid);
	node = mxmlNewElement(device,"UDN");
	mxmlNewText(node,0,nt);
	mxml_node_t *serviceList, *service, *presentation;
	serviceList = mxmlNewElement(device,"serviceList");
	service = mxmlNewElement(serviceList,"service");
	node = mxmlNewElement(service,"serviceType");
	mxmlNewText(node,0,"urn:schemas-upnp-org:service:EmbeddedNetDeviceControl:1");
	node = mxmlNewElement(service,"serviceId");
	mxmlNewText(node,0,"urn:upnp-org:serviceId:EmbeddedNetDeviceControl");
	node = mxmlNewElement(service,"controlURL");
	mxmlNewText(node,0,"/");
	node = mxmlNewElement(service,"eventSubURL");
	mxmlNewText(node,0,"/");
	node = mxmlNewElement(service,"SCPDURL");
	mxmlNewText(node,0,"/");
	char presentUrl[30] ;
	rs_sprintf_s(presentUrl, sizeof(presentUrl), "http://%s:%d",Sta::instance().ip_address,upnpwebport());
	presentation = mxmlNewElement(device,"presentationURL");
	mxmlNewText(presentation,0,presentUrl);
	mxmlSaveString(root, NULL, tmpbuf,sizeof(xmlbuffer)- strlen(head));
	int xml_size = strlen(xmlbuffer);
	fd_set    fs;
	struct timeval timeout;
	
	//while(grunflag())
	while(Sta::instance().f_tcprun)
	{
	
		timeout.tv_sec = 3;
		timeout.tv_usec = 0;
		FD_ZERO(&fs);
		FD_SET(st, &fs);
		int s32SelectRet = select(st + 1, &fs, 0, 0, &timeout);
		if (s32SelectRet <= 0)
		{
			continue;
		}
		if (FD_ISSET(st, &fs))
		{

			rs_memset_s(&client_addr, sizeof(client_addr), 0, sizeof(client_addr));
			app_sock = accept(st, (struct sockaddr *) &client_addr, (socklen_t*)&lent);
			if (app_sock < 0)
			{
				perror("accept error %d \n");
			}
			//DEBUG("welcome %s:%d here!\n", inet_ntoa(client_addr.sin_addr), client_addr.sin_port);
			
			rs_memset_s(buffer, sizeof(buffer), 0, sizeof(buffer));
			int size = 0;
			if ((size = recv(app_sock, buffer, 1024, 0)) < 0)
			{
				perror("recv error\n");
			}
		}
		else
			continue;
		
		time_t time1;
		struct tm p ;
		time(&time1);
		gmtime_r(&time1, &p);
		char daytime[100]; 
		rs_sprintf_s(daytime, sizeof(daytime), "%s, %d %s %d %d:%d:%d",wday(p.tm_wday), p.tm_mday,
			wmonth(p.tm_mon), (1900+p.tm_year), p.tm_hour, p.tm_min, p.tm_sec);
		rs_sprintf_s(buffer, sizeof(buffer), HTTP_FORMAT_C,xml_size,daytime,daytime);
		int size = 0;
		buffer[1023] = '\0';
		if((size = send(app_sock,buffer,strlen(buffer),0))<0)
		{
			perror("send error\n");
		}

		if((size = send(app_sock,xmlbuffer,strlen(xmlbuffer),0))<0)
		{
			perror("send error\n");
		}
		close(app_sock);
		//DEBUG("send xml message :%s\n",xmlbuffer);
	}
	if(root)
	{
		mxmlDelete(root);
	}
	close(st);  
	Sta::instance().gtcppid = 0;
	pthread_exit(NULL);  
}


inline  void Discovery_Ser(UpnpDiscovParam_t &upt)
{
	Cmder::system("route add -net 224.0.0.0 netmask 224.0.0.0 eth0");
	if(upt.device_ip != NULL)
	{
		rs_strcpy_s(Sta::instance().ip_address , sizeof(Sta::instance().ip_address), upt.device_ip);
	}
	//grunflag(1);
	upnpwebport(upt.web_port);
	Sta::instance().upnpport = upt.port;
	rs_strncpy_s(Sta::instance().gupnpUid, 20, upt.sn, 20-1);
	rs_strncpy_s(Sta::instance().gUpnp_name, 64, upt.name, 64-1);
	rs_strncpy_s(Sta::instance().gUpnp_flag, 64, upt.flag, 64-1);
	rs_strncpy_s(Sta::instance().gUpnp_url, 64, upt.url, 64-1);
	rs_strncpy_s(Sta::instance().gmanufacturer, 64, upt.manufacturer, 64-1);
	upnpNotify(Sta::instance().gupnpUid);
	if(pthread_create(&Sta::instance().gudppid,NULL,udpSend,NULL)!=0) 
	{
		perror("pthread_create udp\n");  
	}
	Sta::instance().f_udprun = true;
	//DEBUG("Sta::instance().gudppid[%lu]", Sta::instance().gudppid);
		
	if(pthread_create(&Sta::instance().gtcppid,NULL,tcpConnect,NULL)!=0)
	{
		perror("pthread_create tcp\n");  
	}
	Sta::instance().f_tcprun = true;
	//DEBUG("Sta::instance().gtcppid[%lu]", Sta::instance().gtcppid);

}

inline void Stop_Discovery_Ser()
{
	DEBUG("stop start\n");
	
	Sta::instance().f_udprun = false;
	Sta::instance().f_tcprun = false;

	if (Sta::instance().gudppid != 0)
	{
		pthread_join(Sta::instance().gudppid, NULL);
	}

	if (Sta::instance().gtcppid != 0)
	{
		pthread_join(Sta::instance().gtcppid, NULL);
	}
	DEBUG("stop ok\n");

}
                           
