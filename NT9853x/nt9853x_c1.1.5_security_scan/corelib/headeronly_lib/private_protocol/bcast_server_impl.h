
#ifndef __BCAST_SERV_IMPL_H__
#define __BCAST_SERV_IMPL_H__
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <netdb.h>

#include <netinet/in.h>
#include <arpa/inet.h>
#include <securec/securec.h>
#include <pthread.h>
#include <private_protocol/bcast_server.h>
#include <rs_common/net_interface.h>
#include <iostream>
#include <vector>
#include "commondebug.h"

#define MsgSearchDev			  11
#define EMsgSearchDev			  618
#define CdoublesMsgSearchDev	  620
#define RaydinMsgSearchDev		  623
#define OPTIMUSMsgSearchDev		  625
#define HDPROSearchDev            628
#define WTWSearchDev              630
#define MsgSearchAllDev           631
#define MsgSearchUSA_VISION       632
#define MsgSearchGEO_VISION       634
#define MsgGEO_USA_Search         636
//#define MsgSearchEverfocus        640
#define MsgSearchAVYCON_NOBRAND   644

#define PROBE_ADDR  "255.255.255.255"
#define PROBE_PORT  9333
#define DBG_BCAST  9


#define DBG_BCAST_PRINT(u32Level, pszFmt, ...)     \
	    do  \
    {   \
		        if (DBG_BCAST >= u32Level)  \
		        {   \
					            PRINT("BCAST",pszFmt,##__VA_ARGS__);   \
					        }   \
		    }   \
    while(0)


namespace private_protocol
{
	namespace __bcast_detail
	{
		class BcastServer
		{
			typedef enum CustomEnumVal
			{
				CUS_Normal = 0,
				CUS_PANDA ,
				CUS_URMET,
				CUS_OWL,
				CUS_SECURA = 28,
				CUS_Cdoubles = 94,
				//CUS_EVERFOCUS = 142,
				CUS_RAYDIN = 144,
				CUS_OPTIMUS = 148,
				CUS_WTW = 199,
				CUS_HDPRO = 298,
				CUS_USA_VISION = 309,
				CUS_GEO_VISION = 310,
				CUS_AVYCON_NOBRAND = 440,
			} CustomVal_E;

			enum
			{
				UIPLEN = 4,
				MAX_UNAME_LEN = 10,
				MAX_PWD_LEN = 14,
				MaxIpLen = 16,
				MaxNameLen = 36,
				Max_name_len = 64,
				Max_msg_buf = 1024
			};
			typedef struct _NetMDevInfoReq_ //����
			{
				unsigned char msgid[MaxIpLen];	//message id
				unsigned char user[MAX_UNAME_LEN]; //user name (for device's authority)
				unsigned char pwd[MAX_PWD_LEN];	 //password  (for device's authority)
				unsigned char cip[UIPLEN]; 	//current device ip

				unsigned char ip[UIPLEN];	   //the device ip what the client wants to change into
				unsigned char mask[UIPLEN];   //the device net mask
				unsigned char gw[UIPLEN];		//the device default gateway
				unsigned char dns1[UIPLEN];	//DNS1
				unsigned char dns2[UIPLEN];	//DNS2
				unsigned short mport;		//media port
				unsigned short wport;		//web port
				unsigned char wMode;		//net mode 2:static
				unsigned char wNewFlag;	//1:new, 0:old
				unsigned char SonixSetMac;//1:setmac
				unsigned char reserved;
			}NetMDevInfoReq;

			  
			typedef struct _NewNetMDevInfoReq_ 
			{
				union
				{
					NetMDevInfoReq DevInfoReq;  
					unsigned char IpcName[Max_name_len];
				};
				unsigned long long  devTypeULL;
				unsigned char macAddr[MaxNameLen];	  
			}NewNetMDevInfoReq;

			struct NetMDevInfoRsp   
			{
				unsigned char msgid[MaxIpLen];    
			};

			typedef struct
			{
				unsigned char Version : 2;	  
				unsigned char ExtSize : 6;
				unsigned char Reserved;
				unsigned short AckFlag;		
				unsigned short MsgType;		
				unsigned short MsgSubType;	
				unsigned int MsgSize;		
				unsigned int Seq;			

			typedef struct _RsNetSearchReq_t 
			{
				unsigned char msgid[MaxIpLen];  //message id
				unsigned char user[Max_name_len]; //user name (for device's authority)
				unsigned char pwd[Max_name_len];	 //password  (for device's authority)
				unsigned char cip[UIPLEN];	 //current device ip

				unsigned char ip[UIPLEN]; 	//the device ip what the client wants to change into
				unsigned char mask[UIPLEN];	//the device net mask
				unsigned char gw[UIPLEN]; 	 //the device default gateway
				unsigned char dns1[UIPLEN];	 //DNS1
				unsigned char dns2[UIPLEN];	 //DNS2
				unsigned char macAddr[40];	  
				unsigned long long   devTypeULL;
				int mport;		//media port
				int wport;		//web port
				unsigned char wMode; 	 //net mode 2:static
				unsigned char wNewFlag;	 //1:new, 0:old
				unsigned char SonixSetMac;//1:setmac
				unsigned char CMSUsePoint2Point; //0:broadcast 1:udp point to point
				unsigned char reserved[516];
			}RsNetSearchDevReq_t;
			typedef struct
			{
				unsigned short Year; //2011
				unsigned char Month; //1 ~ 12
				unsigned char Day; //1 ~ 31
				unsigned char Hour; //0 ~ 23
				unsigned char Minute; //0 ~ 59
				unsigned char Second; //0 ~ 59
				unsigned char Reserved;
			}DateTime;
#pragma pack(1)

			typedef struct
			{
				char IP[MaxIpLen]; //IP
				char HostName[MaxNameLen]; 
				char NetMask[MaxIpLen]; 
				char GateWay[MaxIpLen]; 
				char DNS1[MaxIpLen]; 
				char DNS2[MaxIpLen]; 

				unsigned int Port;   
				unsigned int IEPort; 
				unsigned int NetworkMode; 

				char DevType[MaxNameLen - 8];   
				unsigned long long DevTypeULL;
				char DevVer[MaxNameLen];   
				unsigned int DeviceID;	
				char DeviceName[MaxNameLen];   
				char MacAddr[MaxNameLen];   

				unsigned int ChannelNum; 

				unsigned char Version;  
				char cNetInterface;// 0 eth0 1 eth1
				char P2pID[38];

				char manufacture[32];
				unsigned short rtspport;
				char DisplayChannelNum; 
				char res1;
				DateTime SysTime;       

				char  isFirstLogin;     //1: need update user & pwd
				unsigned char  iInPinCount;      //input pin count
				unsigned char  iOutPinCount;     //output pin count
				char  iTwoAudio;        //1:support 2way audio
				char  http_api_version[16];
				unsigned int https_Port; 
				char support_http_api_config_net;
				char res[3];
				unsigned int SystemChannelNum; 
				char SerialNum[32];
				char reserved[93-33-32];
			}SearchDevRsp;
#pragma pack()


			typedef struct BCAST_MDEV_MSG_S_Tag
			{
				MsgHead 			  stMsgHeader;
				union MyUnion
				{
					NewNetMDevInfoReq		 stMsgBody;
					RsNetSearchDevReq_t 	 stReq;
				} myu;

			}BCAST_DEVM_MSG_S;

			typedef struct tag_BCAST_DEV_RSP_S
			{
				MsgHead 	 stMsgHeader;
				SearchDevRsp stMsgBody;
			}BCAST_DEV_MSG_S;

			typedef struct tag_ThreadArg
			{
				void		 *pClass;
				void		 *pArg;
				void		 *pUser;
			}THREADARG_S;

			typedef void *(*THREADENTRY_T)(void *);

			int CreateDetachThread(THREADENTRY_T entry, void *para, pthread_t *pid)
			{
				pthread_t ThreadID;
				pthread_attr_t attr;

				pthread_attr_init(&attr);
				pthread_attr_setscope(&attr, PTHREAD_SCOPE_SYSTEM);		  
				pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED); 
				if (pthread_create(&ThreadID, &attr, entry, para) == 0)
				{
					if (pid)
						*pid = ThreadID;

					pthread_attr_destroy(&attr);
					return 0;
				}

				pthread_attr_destroy(&attr);

				return -1;
			}

			int UdpListen(const char *host, const char *serv, socklen_t *addrlenp)
			{
				int sockfd = 0, n = 0;
				struct addrinfo hints, *res = NULL, *ressave = NULL;

				bzero(&hints, sizeof(struct addrinfo));
				hints.ai_flags = AI_PASSIVE;
				hints.ai_family = AF_INET;
				hints.ai_socktype = SOCK_DGRAM;

				if ((n = getaddrinfo(host, serv, &hints, &res)) != 0)
				{
					return -1;
				}
				ressave = res;

				do {
					sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
					if (sockfd < 0)
						continue;

					if (bind(sockfd, res->ai_addr, res->ai_addrlen) == 0)
						break;

					close(sockfd);
				} while ((res = res->ai_next) != NULL);

				if (res == NULL)
				{
					freeaddrinfo(ressave);
					return -1;
				}

				if (addrlenp)
					*addrlenp = res->ai_addrlen;

				freeaddrinfo(ressave);

				return(sockfd);
			}

		public:
			BcastServer()
			{
				Start();
			}

			~BcastServer()
			{

			}
			static BcastServer &instance()
			{
				static BcastServer bs;
				return bs;
			}
		private:
			int Start()
			{
				THREADARG_S *pThreadArg = new THREADARG_S;

				pThreadArg->pClass = this;
				pThreadArg->pArg = NULL;
				if (CreateDetachThread((THREADENTRY_T)ThreadEntry, pThreadArg, NULL) < 0)
				{
					delete pThreadArg;
					return -1;
				}
				return 0;
			}
			int Listen()
			{
				int s32Flag = 1;
				char  charServ[MaxIpLen] = { 0 };

				sprintf_s(charServ, sizeof(charServ), "%d", PROBE_PORT);

				m_s32ConnSockFd = UdpListen(NULL, charServ, NULL);
				if (m_s32ConnSockFd < 0)
				{
					return -1;
				}

				if (0 != setsockopt(m_s32ConnSockFd, IPPROTO_IP, IP_PKTINFO, &s32Flag, sizeof(s32Flag)))
				{
					DBG_BCAST_PRINT(LEVEL_INFO, "failed to setsockopt(IPPROTO_IP,IP_PKTINFO) (%s)\n", strerror(errno));
				}
				AcceptProcess();

				return 0;
			}
			int AcceptProcess()
			{
				char   cmbuf[Max_msg_buf] = { 0 };

				struct msghdr   msg;
				struct cmsghdr *cmsghdr = NULL;
				struct sockaddr caddr;
				struct iovec    iov;
				unsigned int index = 0;

				int s32Ret = 0;

				BCAST_DEVM_MSG_S stBcastModifyMsg;
				BCAST_DEV_MSG_S  stBcastProbeMsg;
				struct ifreq sifreq;

				MsgHead            * ptrMsgHdr = NULL;

				memset_s(&sifreq, sizeof(sifreq), 0, sizeof(sifreq));
				memset_s(&msg, sizeof(sifreq), 0, sizeof(msg));
				msg.msg_name = &caddr;
				msg.msg_namelen = sizeof(caddr);
				msg.msg_control = cmbuf;
				msg.msg_controllen = sizeof(cmbuf);

				for (;;)
				{
					iov.iov_base = &stBcastModifyMsg;
					iov.iov_len = sizeof(stBcastModifyMsg);
					msg.msg_iov = &iov;
					msg.msg_iovlen = 1;
					s32Ret = recvmsg(m_s32ConnSockFd, &msg, 0);
					if (s32Ret <= 0)
					{
						DBG_BCAST_PRINT(LEVEL_INFO, "recvmsg failed (%s)!\n", strerror(errno));
						//deal with error
						continue;
					}

					ptrMsgHdr = &stBcastModifyMsg.stMsgHeader;
					int dev_custom_value = net_interface::getcustom();

					bool custvalue = true;
					switch (ptrMsgHdr->MsgType)
					{
					case CdoublesMsgSearchDev:
						if (dev_custom_value != CUS_Cdoubles)
						{
							custvalue = false;
							break;
						}
						else
							break;

					case RaydinMsgSearchDev:
						if (dev_custom_value != CUS_RAYDIN)
						{
							custvalue = false;
							break;
						}
						else
							break;

					case OPTIMUSMsgSearchDev:
						if (dev_custom_value != CUS_OPTIMUS)
						{
							custvalue = false;
							break;
						}
						else
							break;

					case HDPROSearchDev:
						if (dev_custom_value != CUS_HDPRO)
						{
							custvalue = false;
							break;
						}
						else
							break;

					case WTWSearchDev:
						if (dev_custom_value != CUS_WTW)
						{
							custvalue = false;
							break;
						}
						else
							break;

					case MsgSearchGEO_VISION:
							if (dev_custom_value != CUS_USA_VISION && dev_custom_value != CUS_GEO_VISION)
							{
								custvalue = false;
								break;
							}
							else
								break;

					case MsgGEO_USA_Search:
						if (dev_custom_value != CUS_USA_VISION && dev_custom_value != CUS_GEO_VISION)
						{
							custvalue = false;
							break;
						}
						else
							break;

					case MsgSearchAVYCON_NOBRAND:
						if(dev_custom_value != CUS_AVYCON_NOBRAND)
						{
							custvalue = false;
							break;
						}
						else
							break;					

					case MsgSearchDev:
					case MsgSearchAllDev:
						if (dev_custom_value == CUS_HDPRO     || dev_custom_value == CUS_GEO_VISION || dev_custom_value == CUS_USA_VISION ||
							dev_custom_value == CUS_OWL       || dev_custom_value == CUS_SECURA     || dev_custom_value == CUS_WTW        ||
							dev_custom_value == CUS_RAYDIN    || dev_custom_value == CUS_OPTIMUS    || dev_custom_value == CUS_AVYCON_NOBRAND
							)
						{
							custvalue = false;
							break;
						}
						else
							break;

					default:
						custvalue = false;
						DBG_BCAST_PRINT(LEVEL_INFO, "no find device! ptrMsgHdr->MsgType = %d\n", ptrMsgHdr->MsgType);
						break;
					}

					if (custvalue) //PROBE message.
					{
						for (cmsghdr = CMSG_FIRSTHDR(&msg);
						cmsghdr != NULL && cmsghdr->cmsg_len >= sizeof(struct cmsghdr);
							cmsghdr = CMSG_NXTHDR(&msg, cmsghdr))
						{
							if (cmsghdr->cmsg_level == IPPROTO_IP &&
								cmsghdr->cmsg_type == IP_PKTINFO)
							{
								struct in_pktinfo *pki = (struct in_pktinfo *)CMSG_DATA(cmsghdr);
								(void)pki;
								//deal with pki
								DBG_BCAST_PRINT(LEVEL_INFO, "index=%d ip_dst_addr=%s\n", pki->ipi_ifindex, inet_ntoa(pki->ipi_addr));
								index = pki->ipi_ifindex;
							}
						}
						sifreq.ifr_ifindex = index;
						if (ioctl(m_s32ConnSockFd, SIOCGIFNAME, &sifreq) == -1)
						{
							DBG_BCAST_PRINT(LEVEL_INFO, "get intfname fail\n");
							continue;
						}

						  
						net_interface::netinfo ninfo;
						memset(&ninfo, 0, sizeof(ninfo));
						net_interface::get_dev_net_interfaces(sifreq.ifr_name, &ninfo);

						if (ioctl(m_s32ConnSockFd, SIOCGIFADDR, &sifreq) == -1)
						{
							DBG_BCAST_PRINT(LEVEL_INFO, "get intfaddr fail\n");
							continue;
						}

						struct sockaddr_in *inaddr = (struct sockaddr_in*)msg.msg_name;
						if (inaddr)
						{
							std::string srcip = inet_ntoa(inaddr->sin_addr);
							char localip[MaxIpLen] = {0};
							sprintf_s(localip, MaxIpLen, "%d.%d.%d.%d", ninfo.ipaddr[0], ninfo.ipaddr[1], ninfo.ipaddr[2], ninfo.ipaddr[3]);
							std::string lip(localip,strlen(localip));
							if(lip == "0.0.0.0")
							{
								DBG_BCAST_PRINT(LEVEL_INFO, "LAN Router Mode!\n");
								continue;
							}
							if(srcip == lip)
								continue;
						}
						memset_s(&stBcastProbeMsg, sizeof(stBcastProbeMsg), 0, sizeof(stBcastProbeMsg));
						if (0 != SetBcastDevRsp(&stBcastProbeMsg.stMsgBody, ninfo))
						{
							DBG_BCAST_PRINT(LEVEL_INFO, "failed to get device info!\n");
							continue;
						}

						ptrMsgHdr->MsgSize = sizeof(stBcastProbeMsg.stMsgBody);
						memcpy_s(&stBcastProbeMsg.stMsgHeader, sizeof(MsgHead), ptrMsgHdr, sizeof(MsgHead));
						iov.iov_base = &stBcastProbeMsg;
						iov.iov_len = sizeof(stBcastProbeMsg);
						msg.msg_iov = &iov;
						msg.msg_iovlen = 1;
						sendmsg(m_s32ConnSockFd, &msg, MSG_DONTROUTE);

						sendmsg(m_s32ConnSockFd, &msg, 0);
					}
					else
					{
						continue;
					}
				}

				return 0;
			}

			int SetBcastDevRsp(SearchDevRsp *pSearchRsp, net_interface::netinfo &ninfo)
			{
				sprintf_s(pSearchRsp->IP, MaxIpLen, "%d.%d.%d.%d", ninfo.ipaddr[0], ninfo.ipaddr[1], ninfo.ipaddr[2], ninfo.ipaddr[3]);
				sprintf_s(pSearchRsp->NetMask, MaxIpLen, "%d.%d.%d.%d", ninfo.netmask[0], ninfo.netmask[1], ninfo.netmask[2], ninfo.netmask[3]);
				sprintf_s(pSearchRsp->GateWay, MaxIpLen, "%d.%d.%d.%d", ninfo.gateway[0], ninfo.gateway[1], ninfo.gateway[2], ninfo.gateway[3]);

				pSearchRsp->Port = ninfo.mediaPort;
				pSearchRsp->IEPort = ninfo.webport;
				pSearchRsp->NetworkMode = ninfo.netMode;
				pSearchRsp->DeviceID = ninfo.deviceId;
				pSearchRsp->ChannelNum  = ninfo.chnNum;
				pSearchRsp->DevTypeULL  = ninfo.devTypeULL;
				pSearchRsp->rtspport = ninfo.rtspPort;

				sprintf_s(pSearchRsp->MacAddr, sizeof(pSearchRsp->MacAddr), "%02X-%02X-%02X-%02X-%02X-%02X",
					ninfo.macaddr[0],ninfo.macaddr[1],ninfo.macaddr[2],ninfo.macaddr[3],ninfo.macaddr[4],ninfo.macaddr[5]);

				DBG_PRINT(LEVEL_INFO, "mac addr=%x-%x-%x-%x-%x-%x\n",ninfo.macaddr[0],ninfo.macaddr[1],ninfo.macaddr[2],ninfo.macaddr[3],ninfo.macaddr[4],ninfo.macaddr[5]);
                DBG_BCAST_PRINT(LEVEL_INFO, "dddmac=%s\n",pSearchRsp->MacAddr);

                strncpy(pSearchRsp->DevType, ninfo.devType, sizeof(pSearchRsp->DevType) - 1);
				strncpy(pSearchRsp->DeviceName, ninfo.devName, sizeof(pSearchRsp->DeviceName) - 1);
                strncpy(pSearchRsp->DevVer, ninfo.devVer, sizeof(pSearchRsp->DevVer) - 1);
				strncpy(pSearchRsp->HostName, ninfo.hostName, sizeof(pSearchRsp->HostName) - 1);
				strncpy(pSearchRsp->P2pID, ninfo.p2pId, sizeof(pSearchRsp->P2pID) - 1);
				strncpy(pSearchRsp->manufacture, ninfo.manufacture, sizeof(pSearchRsp->manufacture) - 1);
				pSearchRsp->SystemChannelNum = ninfo.sys_channel_num;
				pSearchRsp->Version = 1;

				pSearchRsp->isFirstLogin = ninfo.isfirstlogin;
				pSearchRsp->iInPinCount = ninfo.iInpincount;
				pSearchRsp->iOutPinCount = ninfo.iOutpincount;
				pSearchRsp->iTwoAudio = ninfo.itwoaudio;

				return 0;
			}

			static void *ThreadEntry(void *pArg)
			{
				THREADARG_S *pThreadArg = (THREADARG_S *)pArg;
				BcastServer *pBcastServ = (BcastServer *)pThreadArg->pClass;

				pBcastServ->Listen();

				delete pThreadArg;

				return NULL;
			}

		private:
			int m_s32ConnSockFd;
			std::vector<std::string> _interface_ips;
		};
	}

	void start_bcast_serv()
	{
		__bcast_detail::BcastServer::instance();
	}

}
#endif
