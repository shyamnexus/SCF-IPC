/********************************************************
  File name: ntpclient.h
  Author:wz gx
  Date: 2014/12/08
  Description:        
********************************************************/

#ifndef _H_NTPCLIENTFUNC_
#define _H_NTPCLIENTFUNC_

#include "commonfunc.h"

typedef struct NtpTime
{
    RS_U32 coarse;
    RS_U32 fine;
} NTPTIME;

typedef struct ntpheader
{
    union
    {
        struct
        {
            RS_S8 local_precision;
            RS_S8 Poll;
            RS_U8 stratum;
            RS_U8 Mode : 3;
            RS_U8 VN : 3;
            RS_U8 LI : 2;
        };
        RS_U32 headData;
    };
} NTPHEADER;


typedef struct
{
    NTPHEADER header;
    RS_U32 root_delay;
    RS_U32 root_dispersion;
    RS_U32 refid;
    NTPTIME reftime;
    NTPTIME orgtime;
    NTPTIME rectime;
    NTPTIME trantime;
} NTPPACKED, *PNTPPACKED;

class NtpThread
{
public:
    static NtpThread *Instance()
    {
        static NtpThread obj;
        return &obj;
    }

     
    void NtpDelayUpdateTime(int s32Time, ThreadRetValuePtr pFunc, RS_VOID *param);
    RS_VOID NtpUpdateTime(ThreadRetValuePtr pFunc, RS_VOID *param);
    void Init();

private:
    NtpThread();
    ~NtpThread();

    friend RS_VOID *NtpThreadEntry(RS_VOID *para);
     
    RS_VOID *NtpThreadBody();
     
    RS_S32 CreateNtpClientSockfd();
     
    RS_S32 ConnectNtpServer(RS_S32 sockfd, const char *serverAddr, RS_S32 serverPort, struct sockaddr_in *ServerSocket_in);
     
    RS_S32 RecvNtpPacked(RS_S32 sockfd, PNTPPACKED pSynNtpPacked, struct sockaddr_in *ServerSocket_in);
     
    RS_VOID SendQueryTimePacked(RS_S32 sockfd);
     
    RS_VOID ModifySystemTime(PNTPPACKED pSynNtpPacked);
    pthread_mutex_t m_ntpLock;
    pthread_cond_t m_ntpCond;
    RS_BOOL m_bUpdate;
    ThreadRetValuePtr m_pCallBack;  
    RS_VOID *m_pCallBackParam;      
};

#endif
