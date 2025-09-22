/********************************************************
  File name: ntpclient.cpp
  Author:wz gx
  Date: 2014/12/08
  Description:     
********************************************************/

#include "ntpclient.h"
#include "systimemanage.h"
#include "log.h"
#include "dst.h"
#include "json_param_manage.h"

#define NTP_PORT 123
#define JAN_1970 0x83aa7e80
#define NTPFRAC(x) (4294 * (x) + ((1981 * (x)) >> 11))
#define USEC(x) (((x) >> 12) - 759 * ((((x) >> 10) + 32768) >> 16))
#define SA struct sockaddr

RS_VOID *NtpThreadEntry(RS_VOID *para)
{
    prctl(PR_SET_NAME, (unsigned long)"NtpThreadEntry", 0, 0, 0);
    if (para != NULL)
    {
        ((NtpThread *)para)->NtpThreadBody();
    }
    return NULL;
}

RS_S32 NtpThread::CreateNtpClientSockfd()
{
    RS_S32 sockfd;
    RS_S32 len;
    struct sockaddr_in addr;

    len = sizeof(struct sockaddr_in);
    rs_memset_s(&addr, len, 0, len);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(0);

    if (-1 == (sockfd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)))
    {
        CDEBUG(DBG_COLOR_RED, "sockfd failed");
        return -1;
    }

    if (-1 == bind(sockfd, (SA *)&addr, len))
    {
        CDEBUG(DBG_COLOR_RED, "sockfd failed");
        close(sockfd);
        return -1;
    }
    return sockfd;
}

RS_S32 NtpThread::ConnectNtpServer(int sockfd, const char *serverAddr, int serverPort, struct sockaddr_in *ServerSocket_in)
{
    struct sockaddr_in addr_dst;
    struct hostent *host;
    RS_S32 len = sizeof(struct sockaddr_in);
    rs_memset_s(&addr_dst, len, 0, len);
    addr_dst.sin_family = AF_INET;

    struct addrinfo hints = {}, *res = nullptr;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_flags = AI_CANONNAME;

    if (getaddrinfo(serverAddr, nullptr, &hints, &res) != 0)
    {
        CDEBUG(DBG_COLOR_RED, "gethostbyname failed, err:%s", hstrerror(h_errno));
        close(sockfd);
        return -1;
    }
	
	struct sockaddr_in *addr_ptr = (struct sockaddr_in*)res->ai_addr;
	rs_memcpy_s(&(addr_dst.sin_addr.s_addr), 4, &(addr_ptr->sin_addr.s_addr), 4);
    //rs_memcpy_s(&(addr_dst.sin_addr.s_addr), 4, host->h_addr_list[0], 4);
    addr_dst.sin_port = htons(serverPort);
    rs_memcpy_s(ServerSocket_in, sizeof(struct sockaddr_in), &addr_dst, sizeof(struct sockaddr_in));

    if (-1 == connect(sockfd, (SA *)&addr_dst, len))
    {
        CDEBUG(DBG_COLOR_RED, "connect failed");
        close(sockfd);
        return -1;
    }

    return sockfd;
}

RS_VOID NtpThread::SendQueryTimePacked(RS_S32 sockfd)
{
    NTPPACKED SynNtpPacked;
    struct timeval now;
    rs_memset_s(&SynNtpPacked, sizeof(SynNtpPacked), 0, sizeof(SynNtpPacked));
    SynNtpPacked.header.local_precision = (char)-6;
    SynNtpPacked.header.Poll = 4;
    SynNtpPacked.header.stratum = 0;
    SynNtpPacked.header.Mode = 3;
    SynNtpPacked.header.VN = 3;
    SynNtpPacked.header.LI = 0;

    SynNtpPacked.root_delay = 1 << 16;      /* Root Delay (seconds) */
    SynNtpPacked.root_dispersion = 1 << 16; /* Root Dispersion (seconds) */

    SynNtpPacked.header.headData = htonl(SynNtpPacked.header.headData);
    SynNtpPacked.root_delay = htonl(SynNtpPacked.root_dispersion);
    SynNtpPacked.root_dispersion = htonl(SynNtpPacked.root_dispersion);

    gettimeofday(&now, NULL);                                    /* get current local_time*/
    SynNtpPacked.trantime.coarse = htonl(now.tv_sec + JAN_1970); /* Transmit Timestamp coarse */
    SynNtpPacked.trantime.fine = htonl(NTPFRAC(now.tv_usec));    /* Transmit Timestamp fine   */
    send(sockfd, &SynNtpPacked, sizeof(SynNtpPacked), 0);
}

RS_S32 NtpThread::RecvNtpPacked(RS_S32 sockfd, PNTPPACKED pSynNtpPacked, struct sockaddr_in *ServerSocket_in)
{
    RS_S32 len = sizeof(struct sockaddr_in);
    RS_S32 recvbytes = recvfrom(sockfd, pSynNtpPacked, sizeof(NTPPACKED), 0, (SA *)ServerSocket_in, (socklen_t *)&len);
    if (-1 == recvbytes)
    {
        CDEBUG(DBG_COLOR_RED, "recvfrom failed");
        close(sockfd);
        return -1;
    }
    return recvbytes;
}

RS_VOID NtpThread::ModifySystemTime(PNTPPACKED pSynNtpPacked)
{
    NTPTIME trantime;
    struct timeval newtime;
    trantime.coarse = ntohl(pSynNtpPacked->trantime.coarse);
    trantime.fine = ntohl(pSynNtpPacked->trantime.fine);
    newtime.tv_sec = trantime.coarse - JAN_1970;
    newtime.tv_usec = USEC(trantime.fine);

    struct tm ptm;
    DateTime_t datetime;
    localtime_r(&newtime.tv_sec,&ptm);

    datetime.year = (RS_U8)(ptm.tm_year - 2000 + 1900);
    datetime.month = (RS_U8)ptm.tm_mon + 1;
    datetime.day = (RS_U8)ptm.tm_mday;
    datetime.hour = (RS_U8)ptm.tm_hour;
    datetime.minute = (RS_U8)ptm.tm_min;
    datetime.second = (RS_U8)ptm.tm_sec;

    DEBUG("Local time is :20%02d-%02d-%02d %02d:%02d:%02d",
          (1900 + ptm.tm_year - 2000), (1 + ptm.tm_mon),
          ptm.tm_mday, ptm.tm_hour, ptm.tm_min, ptm.tm_sec);

    if (pIpcJParmManage().getFuncSwitch()->DstEnable)
    {
        Dst::Instance()->RecoverDstTime(&datetime);
    }

    datetime.year += 2000;
    SysTimeManage::SetSysTime(&datetime);
}

RS_VOID *NtpThread::NtpThreadBody()
{
    RS_S32 sockfd;
    RS_S32 ret;
    fd_set set;
    struct sockaddr_in ServerAddr;
    struct timeval timeout;
    RS_S32 i = 0;
    NTPPACKED SynNtpPacked;
    unsigned char fg_first = 60; 

    while (1)
    {
        if (!fg_first)
        {
            pthread_mutex_lock(&m_ntpLock);

            while (RS_FALSE == m_bUpdate)
            {
                pthread_cond_wait(&m_ntpCond, &m_ntpLock);
            }

            m_bUpdate = RS_FALSE;
            pthread_mutex_unlock(&m_ntpLock);
        }

        
        const IpcSysJsonPara::NtpParam_t *pNtp = NULL;
        GetStructPtrM(pNtp, IpcSysJsonPara::NtpParam_t, IpcSysJsonPara::TYPE_SYSTEM_NTP);

        if (pNtp->NtpSwitch == 0)
        {
            sleep(1);
            continue;
        }

        DEBUG("NTP update start");

        sockfd = CreateNtpClientSockfd();
        if (-1 == sockfd)
        {
            if (m_pCallBack)
            {
                m_pCallBack(-1, m_pCallBackParam);
            }

            CDEBUG(DBG_COLOR_RED, "CreateNtpClientSockfd failed");
            continue;
        }

        std::string sNtpServer;
        if (pNtp->NtpServer == 0)
        {
            sNtpServer = "time.windows.com";
        }
        else if (pNtp->NtpServer == 1)
        {
            sNtpServer = "time.nist.gov";
        }
        else if (pNtp->NtpServer == 2)
        {
            sNtpServer = "pool.ntp.org";
        }
        else if (pNtp->NtpServer == 3)
        {
            sNtpServer = "ntp.lorexddns.net";
        }
        else if (pNtp->NtpServer == 0xFF)
        {
            sNtpServer = (char *)pNtp->NtpServAddr;
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "pNtp->NtpServer = %d not match", pNtp->NtpServer);
        }
        DEBUG("sNtpServer : %s", sNtpServer.c_str());

        ret = ConnectNtpServer(sockfd, sNtpServer.c_str(), NTP_PORT, &ServerAddr);
        if (-1 == ret)
        {
            CDEBUG(DBG_COLOR_RED, "ConnectNtpServer failed");
            if (m_pCallBack)
            {
                m_pCallBack(-1, m_pCallBackParam);
            }
            if (fg_first)
            {
                fg_first--;
                sleep(1);
            }
            continue;
        }

        for (i = 0; i < 3; i++)
        {
            DEBUG("i = %d", i);

            SendQueryTimePacked(sockfd);
            FD_ZERO(&set);
            FD_SET(sockfd, &set);

            timeout.tv_sec = 20;
            timeout.tv_usec = 0;
            ret = select(sockfd + 1, &set, NULL, NULL, &timeout);
            if (0 == ret || !FD_ISSET(sockfd, &set))
            {
                continue;
            }

            if (-1 != RecvNtpPacked(sockfd, &SynNtpPacked, &ServerAddr))
            {
                ModifySystemTime(&SynNtpPacked);
                if (m_pCallBack)
                {
                    m_pCallBack(0, m_pCallBackParam);
                }
                break;
            }
        }

        close(sockfd);
        if (i >= 3)
        {
            CDEBUG(DBG_COLOR_RED, "Update failed, server response timeout");
            if (m_pCallBack)
            {
                m_pCallBack(-1, m_pCallBackParam);
            }
        }
        else
        {
            if (pIpcJParmManage().getFuncSwitch()->LogEnable)
            {
                IpcLog_t log{};
                log.MainType = LOG_SYSTEM;
                log.SubType = SYS_NTP;
                log.Operation = SYSTEM_NTP_UPDATE;
                Log::Instance()->WriteLog(log);
                fg_first = 0;
            }
        }

        if (fg_first)
        {
            fg_first--;
            sleep(1);
        }
    }

    return NULL;
}

void NtpThread::NtpDelayUpdateTime(int s32Time, ThreadRetValuePtr pFunc, RS_VOID *param)
{
    TimerPool::singleShot(s32Time, std::bind(&NtpThread::NtpUpdateTime, this, pFunc, param), {"NtpUpdateTime"});
}

RS_VOID NtpThread::NtpUpdateTime(ThreadRetValuePtr pFunc, RS_VOID *param)
{
    pthread_mutex_lock(&m_ntpLock);
    m_bUpdate = RS_TRUE;
    m_pCallBack = pFunc;
    m_pCallBackParam = param;
    pthread_mutex_unlock(&m_ntpLock);
    pthread_cond_signal(&m_ntpCond);
}

void NtpThread::Init()
{
    m_bUpdate = RS_FALSE;
    m_pCallBack = NULL;
    m_pCallBackParam = NULL;
    if (CreateDetachedThread(NtpThreadEntry, this) < 0)
    {
        CDEBUG(DBG_COLOR_RED, "CreateDetachedThread NtpThreadEntry failed");
        exit(0);
    }
}

NtpThread::NtpThread()
{
    pthread_mutex_init(&m_ntpLock, NULL);
    pthread_cond_init(&m_ntpCond, NULL);
}

NtpThread::~NtpThread()
{
    pthread_mutex_destroy(&m_ntpLock);
    pthread_cond_destroy(&m_ntpCond);
}
