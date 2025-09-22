#ifndef _NETLIB_H_
#define _NETLIB_H_
#include "commondef.h"
typedef struct sockaddr_storage SA_STORAGE;
typedef struct sockaddr_in      SA_IN;
typedef struct sockaddr         SA;


RS_S32 GetNetworkState(RS_U8* macaddr, RS_S32 *s32Mode, RS_U8 *pu8Ip, RS_U8 *pu8NetMask, RS_U8* pgateWay, const RS_S8 *peth);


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


    /**
      */
#define EUSER_NOUSER      (-1)
#define EUSER_AUTHFAILD   (-2)
#define EUSER_PERMDENY    (-3)
#define EUSER_EXIST       (-4)
#define EUSER_DISABLE     (-5)
#define EUSER_CHANGE_PWD     (-6)
#define EUSER_USER_BLOCKED (-7)
#define EUSER_USER_FORBIDIP (-8)

typedef enum
{
    ParaSetRight = 0,        
    HDDManagmentRight,  
    RemoteSetRight,      
    SystemMatainRight,  //3
    LogScanRight,        //4
    CuriseRight,         
    SEQControlRight,     
    ManualRecordRight,  
    ManualCaptureRight, 
    AudioRight,
    RetailFunktionRight,
    ZeroChannelRight, 
    DatabaseManagementRight,
    UserRightMax
} UserSetRight_E;

typedef enum tag_DEV_RES_E
{
	DEV_RES_CIF = 0,
	DEV_RES_HD1,
	DEV_RES_D1,
	DEV_RES_720P,
	DEV_RES_960P,
	DEV_RES_1080I,
	DEV_RES_1080P,
	DEV_RES_3M,
	DEV_RES_5M,
	DEV_RES_1080P_CIF,
	DEV_RES_4M,
	DEV_RES_4K,	
    DEV_RES_NULL
} DEV_RES_E;

typedef enum CustomEnumVal
{
	CUS_Normal = 0,
	CUS_Ebusiness,
	CUS_Cdoubles,
	CUS_OWL,
	CUS_URMET,
	CUS_RAYDIN,
	CUS_OPTIMUS,
	CUS_PANDA,
	CUS_HDPRO,      
    CUS_WTW,
    CUS_SECURA,
	CUS_USA_VISION,
	CUS_GEO_VISION,
	CUS_EVERFOCUS,
} CustomVal_E;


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


typedef RS_VOID *(*THREADENTRY_T)(RS_VOID *);
typedef RS_VOID  Sigfunc( RS_S32 );


typedef enum tag_STATUS
{       
	WRITE_STATUS,
	READ_STATUS,
	EXCPT_STATUS,
}IOSTATUS_E;

typedef struct _DEV_INFO_S_
{
	const RS_S8  *ps8DevID;
	const RS_S8  *ps8DevType;
	const RS_S8  *ps8DevName;
	const RS_S8  *ps8DevMac;
	const RS_S8  *ps8DevKey;
	const RS_S8  *ps8RemoteIP;
	const RS_S8  *ps8LocalIP;
	RS_U16 u16MediaPort;
	RS_U16 u16HttpPort;
	RS_U32 u32ChannelNum;
	
	RS_S8 s8UrMetDdnsFlag;
	RS_S8 s8AlphatechDdnsFlag;
    RS_S8 s8GtcDdnsFlag;       
    RS_S8 reserves;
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
    RS_S32 rawDscpLevel;
    DSCP_TYPE_E type;        
}DSCP_LEVEL_TYPE_S;

 
//RS_VOID SignalHander(RS_S32 signal);
//RS_VOID CaptureAllSignal();

extern RS_S8 *StrToLower( RS_S8 *ps8Str );
extern RS_S8 *StrToUpper( RS_S8 *ps8Str );


 
extern RS_U32 YSFPos;
extern RS_U32 YSFGas;


 
extern RS_S32 TcpConnect(const RS_S8 *host, const RS_S8 *serv, RS_S32 nsec);
extern RS_S32 ReadData( RS_S32 s32SockFd, RS_S8 *pu8Buffer, RS_S32 s32Size );             
extern RS_S32 ReadData( RS_S32 s32SockFd, RS_S8 *pu8Buffer, RS_S32 s32Size, RS_S32 s32Sec);  
extern RS_S32 WriteData( RS_S32 s32SockFd, RS_S8 *pu8Buffer, RS_S32 s32Size );             
extern RS_S32 WriteData( RS_S32 s32SockFd, RS_S8 *pu8Buffer, RS_S32 s32Size, RS_S32 s32Sec);  

extern RS_S32 GetIpAndNetMask( RS_U8 *pu8IpAddr, RS_U8 *pu8NetMask, const RS_S8 *pu8IfName = "eth0" );
extern RS_S32 GetGateWay( RS_U8 *pu8GateWay, const RS_S8 *pu8IfName = "eth0" );
extern RS_BOOL GetNetLinkState( const RS_S8 *pu8IfName = "eth0" );  
extern RS_S32 GetDnsAddr( RS_U8 *pu8Dns );


 
RS_S32 Ddns_Register(DEV_INFO_S *pstDevInfo, RS_S32 *s32Result, RS_S8 *ps8DevID, int size);
RS_S32 Ddns_Update(DEV_INFO_S *pstDevInfo, RS_S32 *s32Result, RS_S8 *ps8DevID, int size);

 
/*
 
 
 
 * */
RS_S32 base64(const void *in, unsigned int inlen, char *out);

RS_S32 GetMacAddress(const RS_S8 *ps8EthName, RS_U8 *pu8Mac);
#include <vector>
using namespace std;

#endif

