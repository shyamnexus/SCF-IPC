/**
 * (C) Copyright 2011,  Co., Ltd.
 * Zhong caiwang <caiwang213@gmail.com>
 * Apr 2011-04-16
 *
 * Common functions define.
 */

#ifndef __COMM_FUNCS_H__
#define __COMM_FUNCS_H__
#include "comm_def.h"
#include "exception.h"


#define DAY_SECOND 86400ULL
#define BUFSIZE    8192

#ifndef MIN
#define MIN(x,y) ((x) < (y) ? (x) : (y))
#endif
#ifndef MAX
#define MAX(x,y) ((x) > (y) ? (x) : (y))
#endif

#define TELNET_CMD_GET       1
#define TELNET_CMD_SET       2
#define TELNET_BUF_SIZE      (512)
namespace rs_private_oldnet
{
	inline int print_set_get(int leve = 0)
	{
		static int osleve = 3;

		if (leve > 0)
		{
			osleve = leve;
		}
		return osleve;
	}
}
typedef enum
{
	THREAD_TCPLISTEN,
	THREAD_UDPLISTEN,
	THREAD_MAINMSGLOOP,
	THREAD_PREVIEW,
	THREAD_DOWNLOAD,
	THREAD_DUALTALKRECV,
	THREAD_DUALTALKDEC,
	THREAD_ALARMREPORT,
	THREAD_UPGRADE,
	THREAD_EMAILTEST,
	THREAD_DDNSTEST,
	THREAD_SNAPTREPORT,
	THREAD_LT_HEART,
	THREAD_LT_ALARM,
	THREAD_HDDFORMAT,
	THREAD_TUOBAOREPORT,
	THREAD_SEARCHREMOTE,
	THREAD_SET_REMOTENET,
	THREAD_GETHDDFORMATINFO,
	THREAD_ACTIVATECLOUD,
	THREAD_FTPWRITEFILETEST,
	THREAD_NewModeUPGRADE,
    THREAD_GETDDNSID,
    THREAD_CLOUDCHECK,
	THREAD_RemoteUpgsIPC,
	THREAD_SEARCHLOG,
    THREAD_UGFIREWARE,
    THREAD_ADDIPC,
    THREAD_REMOTECHECK,
    THREAD_REMOTEBACKUP,
    THREAD_REMOTEIMPORT,
    THREAD_NewEMAILTEST,
	THREAD_UpgradePowerSystem,
	THREAD_NewPlayBack,
}THREADFUNC_S;

typedef struct tag_ThreadArg
{
	THREADFUNC_S Func;
	VOID         *pClass;
	VOID         *pArg;
	VOID         *pUser;
}THREADARG_S;

typedef VOID *(*THREADENTRY_T)(VOID *);
typedef VOID  Sigfunc( S32 );


typedef enum tag_STATUS
{       
	WRITE_STATUS,
	READ_STATUS,
	EXCPT_STATUS,
}IOSTATUS_E;

typedef struct _DEV_INFO_S_
{
	const S8  *ps8DevID;
	const S8  *ps8DevType;
	const S8  *ps8DevName;
	const S8  *ps8DevMac;
	const S8  *ps8DevKey;
	const S8  *ps8RemoteIP;
	const S8  *ps8LocalIP;
	U16 u16MediaPort;
	U16 u16HttpPort;
	U32 u32ChannelNum;
	
	S8 s8UrMetDdnsFlag;
	S8 s8AlphatechDdnsFlag;
    S8 s8GtcDdnsFlag;         
    S8 reserves;
} DEV_INFO_S;

typedef enum{
	SELECTFD_RETURN_ERROR = -1,
	SELECTFD_RETURN_OVERTIME= 0,
	SELECTFD_RETURN_SUCCESS = 1,
}SELECTFD_RETURN_E;

typedef enum{
	SELECTFD_STAT_READ  = -1,
	SELECTFD_STAT_WRITE = 0,
	SELECTFD_STAT_EXCPT = 1,
}SELECTFD_STAT_E;

typedef enum{
    COMMAND_TYPE,
    AUDIO_VEDIO_TYPE
}DSCP_TYPE_E;

typedef struct DscpLevelAndType
{
    S32 rawDscpLevel;
    DSCP_TYPE_E type;          
}DSCP_LEVEL_TYPE_S;

extern S8 *StrToLower( S8 *ps8Str );
extern S8 *StrToUpper( S8 *ps8Str );

 
extern S32 CreateJoinableThread( THREADENTRY_T entry, VOID *param, pthread_t *pid);
extern S32 CreateDetachThread( THREADENTRY_T entry, VOID *param, pthread_t *pid );

 
extern SELECTFD_RETURN_E SelectFd(S32 s32SocketFd, SELECTFD_STAT_E enStat, S32 s32Sec, S32 s32uSec = 0);
extern S32 TcpListen(const S8 *host, const S8 *serv, socklen_t *addrlenp);
extern S32 TcpConnect(const S8 *host, const S8 *serv, S32 nsec);

extern S32 ReadData( S32 s32SockFd, S8 *pu8Buffer, S32 s32Size );             
extern S32 ReadData( S32 s32SockFd, S8 *pu8Buffer, S32 s32Size, S32 s32Sec);  
extern S32 ReadPartialData(S32 s32SockFd, S8 *pu8Buffer, S32 s32Size, S32 s32Sec); 
extern S32 WriteData( S32 s32SockFd, S8 *pu8Buffer, S32 s32Size );             
extern S32 WriteData( S32 s32SockFd, S8 *pu8Buffer, S32 s32Size, S32 s32Sec);  

extern S32 GetIpAndNetMask( U8 *pu8IpAddr, U8 *pu8NetMask, const S8 *pu8IfName = "eth0" );
extern S32 GetGateWay( U8 *pu8GateWay, const S8 *pu8IfName = "eth0" );
extern BOOL GetNetLinkState( const S8 *pu8IfName = "eth0" );  
extern S32 GetDnsAddr( U8 *pu8Dns );

 
extern S32 Ddns_Register(DEV_INFO_S *pstDevInfo, S32 *s32Result, S8 *ps8DevID);
extern S32 Ddns_Update(DEV_INFO_S *pstDevInfo, S32 *s32Result, S8 *ps8DevID);

 
/*
   
   
   
 * */
S32 base64(const void *in, unsigned int inlen, char *out);

#include <vector>
using namespace std;
/**********************
param :
s32SockFd
vMsgBody
TimeOut
return val:
0 : recv msg success;
-1: recv msg failed;
note:
   
************************/
S32 rsRecvHttpMsg( S32 s32SockFd, vector<S8> &vMsgBody, S32 TimeOut);
S32 rsRecvHttpMsgAndHead(S32 s32SockFd, vector<S8> &vMsghead, vector<S8> &vMsgBody, S32 TimeOut);

#endif
