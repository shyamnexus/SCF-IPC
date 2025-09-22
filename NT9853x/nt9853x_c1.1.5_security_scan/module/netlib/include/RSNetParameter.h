/*********************************

  		RS NetParamether
		mai 20110224

*********************************/

#ifndef __RS_NETPARAMETHER_H__
#define __RS_NETPARAMETHER_H__

#include "RSNetProtocol.h"
#include <rs_common/RSFrame.h>
#define ParamToNet 1 // caiwang213 20110603
#define NetToParam 0
#define CheckParam 2
#define ParamToNetDefault 3 //default parameter 20141017
#define ParamError (-2)

#define RS_Open 1
#define RS_Close 0


/* ******************** *
   
 

* ******************** */

//TvSystem
#define RS_PAL 0
#define RS_NTSC 1
typedef struct {
	UINT StructSize; 

	
	BYTE DeviceName[MaxNameLen];
	UINT DeviceID;
    
	BYTE TvSystem;  
	
	
	BYTE DeviceType[MaxNameLen]; 
	BYTE MacAddr[MaxNameLen];    
	BYTE SoftwareVer[MaxNameLen]; 
	BYTE HardwareVer[MaxNameLen]; 
	BYTE IEVer[MaxNameLen]; 	  
	BYTE IpAddr[MaxIpLen];
	
	UINT MobilePort;
	UINT Port;
	UINT WebPort;
	
	BYTE DdnsHostStatus[MaxNameLen];	
	BYTE HddStatus[MaxNameLen];
	
	BYTE P2pKeyID[12];
    BYTE P2pUID[40];  
	BYTE Language;    
	BYTE Audio;				/*0: close; 1: open*/
	BYTE MicInVolume;	 
	BYTE LineOutVolume;  
	BYTE AdecEncoding;	 
    BYTE AgentVer[16];  
    BYTE DongleVer[32]; 
    BYTE SerialNumber[16];  
	BYTE P2pIDFlag;       /*whether if the p2p id valid, 0:valid, 1: invalid , 2016.10.21 add*/
	BYTE DdnsEabled;    
	BYTE DhcpEabled;    
	BYTE UpnpEabled;
	BYTE WifiIPAddr[MaxIpLen];
	BYTE EnableWifi;
	BYTE UseIPV6;	    
	BYTE P2PSwitchFlag;    
	BYTE DrivesNumber;	   

	BYTE DomainName[36];
	BYTE AgentType[8];
	BYTE SerialNumberEX[32];//lorex use 32 bytes sid,2016.11.10 add
	BYTE WifiVer[MaxNameLen];
	BYTE NetMask[MaxIpLen];   
	BYTE GateWay[MaxIpLen];   
	BYTE IPv6Addr[40];
    UINT ClientExtPort;   
    UINT WebExtPort;      
    UINT MobileExtPort;   
	BYTE resv[4];
    BYTE UseUPNP[16];      	
    UINT HttpsIntPort;        
    UINT HttpsExtPort;        	
}RSNet_SystemBaseInfo_t;

typedef struct
{
	UINT StructSize; 
	BYTE resv[4];
	BYTE DeviceIDEx[32]; //DeviceIDEx ipc use , 2016.12.15 add 

	BYTE AFVersion[16];// ipc auto foucs version 2016.12.15 add
	BYTE bP2pIDUsed;       /*whether if the p2p id open, 0:close, 1: open , 2016.12.21 add*/
	BYTE lorexModel[12]; // lorex model ,2017.01.13 add
	BYTE reserve[3];
	BYTE NVRVersion[64];
	BYTE INTModelVersion[64];
	U64  u64SysFeature; 
}RSNet_SysParamInfoEx_t;

typedef struct
{
    char AlarmType; 
	char PostAlarmTime;
	char IntervalTime;
	char AlarmEnable;
	char reserved[4];
	char MessageInfo[80];
}RSNet_UrmetNotificationParam_t;

typedef struct
{
     UINT StructSize; 
     char UrmetNotificationSwitch;
	 char CurAlarmType;
	 char reserved[2];
	 UINT  UrmetAlarmBitEnable;
	 char UrmetName[32];
	 char UrmetURL[128];
	 char UserName[32];
	 char Password[32];
	 RSNet_UrmetNotificationParam_t UrmetNotificationAlarmInfo[9];
 }RSNet_UrmetHttpParam_t;


/* ******************** *
   
 

* ******************** */
#if 0
//HddState
#define RS_HDDS_NONE 		0
#define RS_HDDS_UNFORMAT 	1
#define RS_HDDS_OK 	    	2
#define RS_HDDS_BAD 		3
#define RS_HDDS_RONLR 		4
#define RS_HDDS_BACKUP  	5   
#define RS_HDDS_INVALID 	6

//OverWrite
#define RS_OverWrite_Close 	0
#define RS_OverWrite_Auto 	1
#define RS_OverWrite_1Hour 	2
#define RS_OverWrite_3Hours 3
#define RS_OverWrite_1Day 	4
#define RS_OverWrite_7Days 	5
#define RS_OverWrite_30Days 6
#define RS_OverWrite_90Days 7
#endif

typedef struct{
	UINT StructSize; 
	UINT HddMask; 		 

	 
	unsigned long long HddState;  
	unsigned long long HddTotalSize; 
	unsigned long long HddFreeSize;
	unsigned long long HddFreeRecord; 
    BYTE HddType;  
	BYTE HddNo;    
	BYTE HddFreeRecord_Min;
	BYTE reserved[5];
}RSNet_SoleHddInfo_t;

typedef struct {
	UINT StructSize; 

	
	 
    BYTE  OverWrite;       
	BYTE RecordState;
	BYTE SupportOneHdd;
    BYTE ESataRecEnable;  
	
    UINT Redundancy;       
	UINT OverWritePeriod;  
	BYTE RecordChn[16][32];
	
	BYTE OverWriteList[24][16];
}RSNet_HddInfo_t;
 /* ******************** *
   
 

* ******************** */

//Protocol
#define RS_PelcoD 0
#define RS_PelcoP 1

//Baudrate
#define RS_Baudrate_1200 0
#define RS_Baudrate_2400 1
#define RS_Baudrate_4800 2
#define RS_Baudrate_9600 3

//DataBit
#define RS_DataBit_8 0
#define RS_DataBit_7 1
#define RS_DataBit_6 2
#define RS_DataBit_5 3

//StopBit
#define RS_StopBit_1 0
#define RS_StopBit_2 1

//Check
#define RS_CheckBit_None  0
#define RS_CheckBit_Odd   1
#define RS_CheckBit_Even  2
#define RS_CheckBit_Mark  3
#define RS_CheckBit_Space 4

//KbSwitch
#define RS_SerialKB  0
#define RS_SerialChn 1

typedef struct {
	UINT StructSize; 

     
    BYTE Protocol;   
     
    BYTE Baudrate;
     
    BYTE DataBit;
     
    BYTE StopBit;
     
    BYTE Check;
	 
	BYTE KbSwitch;
	BYTE FlowCtrl; 
	BYTE Address;
}RSNet_SerialInfo_t;
 #define RS_MAX_USER_NUMBER 7
//#define RS_USERRIGHT_MAX_PAGE 128
 //UserStatus
#define RS_UserLiveOff 0
#define RS_UserLiveOn  1

/*

enum RSNet_UserPageRight{
	RS_LIVE_PAGE = 0,
	RS_OUTPUT_PAGE,
	RS_RECPARA_PAGE,
	RS_SCHEDULE_PAGE,
	RS_RECSEARCH_PAGE,
	RS_NETWORK_PAGE,
	RS_DDNS_PAGE,
	RS_EMAIL_PAGE,
	RS_MOBILE_PAGE,
	RS_NTP_PAGE,
	RS_HDD_PAGE,
	RS_ALARM_PAGE,
	RS_PTZ_PAGE,
	RS_PTZ_CTRL,
	RS_SERIAL_PAGE,
	RS_GENERAL_PAGE,
	RS_MOTION_PAGE,
	RS_VERSION_PAGE,
	RS_STOP_RECORD,
	RS_MAINTAIN_PAGE,
	RS_REBOOT,
	RS_POWER_OFF,
	RS_ABNORMAL_PAGE,
	RS_LOG_PAGE,
	RS_MAINSTREAM_PAGE,
	RS_SUBSTREAM_PAGE,
	RS_START_RECORD,
	RS_VIDEOCOVER_PAGE,
	RS_BACKTOFACTORYSET_PAGE,
};
*/


typedef struct 
{
	UINT StructSize; 	
	UINT UserMask; 	

	BYTE Password[8];		
	BYTE Password2[8];		
	BYTE UserName[10];		

	BYTE HaveSwitch;	

	BYTE HaveUser;		

	BYTE UserStatus;		
	BYTE PageBit;    //control show hide	
	BYTE reservel[2];

	UserRightWrap UserRights; 
	BYTE c32Password[32];		
	BYTE c32UserName[32];		
	UINT PreviewChannel_EX[8];     
	UINT PlayBackChannel_EX[8];       
	UINT BackupChannel_EX[8];        
	UINT PtzControlChannel_EX[8];     
}RSNet_SoleUserInfo_t;

typedef struct {
	UINT StructSize; 	
	
	UINT MaxUerNum; 	
	UINT DeviceID;
	S8   DeviceName[36];
}RSNet_UserSet_t;
 //TimeMode
#define RS_TimeMode_24 0
#define RS_TimeMode_12 1

//DateMode
#define RS_DateMode_MDY 0
#define RS_DateMode_YMD 1
#define RS_DateMode_DMY 2

//Offset
#define RS_Dst1Hour 0
#define RS_Dst2Hour 1

//DstMode
#define RS_DstWeek 0
#define RS_DstDate 1


//StartMonth, EndMonth
#define RS_DstMonth_January 	0
#define RS_DstMonth_February 	1
#define RS_DstMonth_March 		2
#define RS_DstMonth_April 		3
#define RS_DstMonth_May 		4
#define RS_DstMonth_June 		5
#define RS_DstMonth_July 		6
#define RS_DstMonth_August 		7
#define RS_DstMonth_September 	8
#define RS_DstMonth_October 	9
#define RS_DstMonth_November 	10
#define RS_DstMonth_December 	11

//StartWeek, EndWeek
#define RS_DstFristWeek 	0
#define RS_DstSecondWeek 	1
#define RS_DstThirdWeek 	2
#define RS_DstFourthWeek 	3
#define RS_DstFifthWeek 	4

//StartWeekDay, EndWeekDay
#define RS_DstSunday		0
#define RS_DstMonday 		1
#define RS_DstTuesday		2
#define RS_DstWednesday 	3
#define RS_DstThursday		4
#define RS_DstFriday		5
#define RS_DstSaturday		6


typedef struct {
	UINT StructSize; 

    DateTime time; 
     
    BYTE TimeMode;
     
    BYTE DateMode;
     
    BYTE Dst;
	 
    BYTE Offset;
     
    BYTE DstMode;
	 
    BYTE StartMonth;    
     
    BYTE StartWeek;
	 
	BYTE StartWeekDay;
	 
    BYTE EndMonth;
     
    BYTE EndWeek;
	 
	BYTE EndWeekDay;

	BYTE StartSecond;
	BYTE EndSecond;
	BYTE reservel[3];

	 
    BYTE StartDate[4];
	 
    BYTE StartHour[4];
	 
    BYTE EndDate[4];
	 
    BYTE EndHour[4];
}RSNet_DSTSet_t;       
 #define RS_Ntp_windows   0
#define RS_Ntp_nist 	 1
#define RS_Ntp_ntp 		 2
#define RS_Ntp_lorexddns 3
/*      
time.windows.com
time.nist.gov
pool.ntp.org
ntp.lorexddns.net
*/

//TimeZone
//PS:b12 = GMT-12:00
//PS:f8  = GMT+8:00
//PS:b0430  = GMT-4:30
#define RS_TimeZone_GMT_b12 	0  
#define RS_TimeZone_GMT_b11 	1 
#define RS_TimeZone_GMT_b10 	2 
#define RS_TimeZone_GMT_b09 	3 
#define RS_TimeZone_GMT_b08 	4 
#define RS_TimeZone_GMT_b07 	5 
#define RS_TimeZone_GMT_b06 	6 
#define RS_TimeZone_GMT_b05 	7 
#define RS_TimeZone_GMT_b0430 	8 
#define RS_TimeZone_GMT_b04 	9 
#define RS_TimeZone_GMT_b0330 	10 
#define RS_TimeZone_GMT_b03 	11 
#define RS_TimeZone_GMT_b02 	12 
#define RS_TimeZone_GMT_b01 	13 
#define RS_TimeZone_GMT 		14
#define RS_TimeZone_GMT_f01 	15 
#define RS_TimeZone_GMT_f02 	16 
#define RS_TimeZone_GMT_f03 	17 
#define RS_TimeZone_GMT_f0330 	18 
#define RS_TimeZone_GMT_f04 	19 
#define RS_TimeZone_GMT_f0430 	20 
#define RS_TimeZone_GMT_f05 	21 
#define RS_TimeZone_GMT_f0530 	22 
#define RS_TimeZone_GMT_f0545 	23 
#define RS_TimeZone_GMT_f06 	24 
#define RS_TimeZone_GMT_f0630 	25 
#define RS_TimeZone_GMT_f07 	26 
#define RS_TimeZone_GMT_f08 	27 
#define RS_TimeZone_GMT_f09 	28 
#define RS_TimeZone_GMT_f0930 	29 
#define RS_TimeZone_GMT_f10 	30 
#define RS_TimeZone_GMT_f11 	31 
#define RS_TimeZone_GMT_f12 	32 
#define RS_TimeZone_GMT_f13 	33 



typedef struct {
	UINT StructSize; 
	UINT ChannelMask;

	    
	BYTE IPAddr[4];
	 
	UINT Port;
	 
	BYTE UserName[36];
	 
	BYTE UserPW[36];    
	 
	BYTE ChnNo;
	 
	BYTE Protocol;	
	 
	BYTE Enable;
	 
	BYTE ChnMax;
	 
	BYTE IPChnStatus;
	BYTE Version;
	BYTE switchmode;  
	BYTE reservel;

	unsigned long long u64devType;  
	BYTE macAddr[36];    
	BYTE IpcName[36];    

    S8 DevType[36];	      
    S8 Manufacturer[36];  
    S8 SoftVersion[36];   
    BYTE mask[4];		  
    S8 DevAlias[36];      
	BYTE AliasPos;        
    BYTE reserve2[3];
	BYTE sIPAddr[64];
    BYTE GateWay[4]; 	  
	BYTE dns1[4];
	BYTE dns2[4];
	UINT IEport;
    BYTE switchflag;      
	BYTE portnum;         	
    BYTE P2pUID[32];     /* IPC P2P2 ID */
	BYTE poeflag;            
	BYTE CameraType;
	BYTE poePhyMode;      	
    BYTE reserved[3];
	BYTE MulChannel[8];
	BYTE Ipv6Addr[64];
	BYTE netMode;
    BYTE reserved2[7];	
}RSNet_SoleIPCSet_t;

typedef struct {
	UINT StructSize; 


//	UINT  NtpPort;

//	UINT SyncPeriod;
	 
	BYTE NtpIPAddr[4];
	 
	BYTE UseNtp;
     
    BYTE TimeZone;
	BYTE NtpSerFlag;
	BYTE reserver;
	UINT NtpPort;
	UINT SyncPeriod;

}RSNet_NtpSet_t;  


typedef struct {
	UINT StructSize; 
	RSNet_DSTSet_t DstSet;
	RSNet_NtpSet_t NtpSet;
	UINT           LanguageMask;
	BYTE           Language;    
	BYTE           VideoFormat;
	BYTE           AutoLogout;
	BYTE           AllFlickerCtrl;
	BYTE		   DateMode;     
	BYTE           TimeMode;     
	BYTE           LastLanguage;
	BYTE           ShowWizard;
    BYTE           hybirdEnable;
	BYTE           vgaresolution; 
	BYTE		   bIEChangeTime;// indicates whether the client modifing the dev time
	BYTE           PageBit;//control show hide
	UINT           ExtendLanguageMask;  /*New 32-bit to extend Language for client*/  
    BYTE           NtpServAddr[64]; //
    WORD           TimeZone_EX;
	BYTE           WaterMark;  
	BYTE		   FishOrFace;
    UINT		    ClientAutoLogoutTime;
	U32         SiteNumber;
	S8          ServiceUrl[128];	
}RSNet_GeneralInfoSet_t;

typedef struct {
	BYTE Hour;
	BYTE Minute;
	BYTE Second;
	BYTE rev;
}RSNetTimeSet_t;


typedef struct {
	UINT StructSize; 
	UINT ChannelMask; 
	BYTE Chroma; 		
	BYTE Brightness; 	
	BYTE contrast; 	
	BYTE saturation; 	
	BYTE DefaultColor; 	
	BYTE Sharpness; 	  
	BYTE ColorMode:2;   /*0:0-63， 1:0-255*/
	BYTE DisplayRule:4; 
	BYTE ShowDefault:1; 
	BYTE reserved:1;
	BYTE LoadBalancing:2;  
	BYTE reserved2:6;
	BYTE Gamma;		 /* <0 - 255> */
	BYTE Chroma2; 		
	BYTE Brightness2; 	
	BYTE contrast2; 	
	BYTE saturation2; 	
	BYTE Sharpness2; 	  
	BYTE ColorTimeFlag;	
	BYTE Palette;
	BYTE reserved3[64];
	RSNetTimeSet_t SunRiseTime;	
	RSNetTimeSet_t SunSetTime;	

}RSNet_SoleColorSet_t;



#define MAX_VIDEOCOVER_NUM  32

typedef struct { 
	UINT StructSize; 

	int CoverSwitch; 
    int x, y, w, h;
}RSNet_VideoCoverArea_t;


typedef struct {
	UINT StructSize; 
	UINT ChannelMask; 		 

	BYTE VideoCoverSwitch:2; 
	BYTE ShelterMode:2;
		BYTE reserved:4;
	BYTE VideoCoverNum; 
		BYTE reservel;
		BYTE mosaicLevel;
	union{
		struct
		{
			RSNet_VideoCoverArea_t VideoCoverArea[8]; 
		};
		struct
		{
			BYTE regionSonix[48];
		};
	};
		//add 2019.02.23
	RSNet_VideoCoverArea_t VideoCoverArea2[4]; 
	UINT resWidth;
	UINT resHeight;
}RSNet_SoleVideoCover_t;
 /*      Serial  
//Protocol
#define RS_PelcoD 0
#define RS_PelcoP 1

//Baudrate
#define RS_Baudrate_1200 0
#define RS_Baudrate_2400 1
#define RS_Baudrate_4800 2
#define RS_Baudrate_9600 3

//DataBit
#define RS_DataBit_8 0
#define RS_DataBit_7 1
#define RS_DataBit_6 2
#define RS_DataBit_5 3

//StopBit
#define RS_StopBit_1 0
#define RS_StopBit_2 1

//Check
#define RS_CheckBit_None  0
#define RS_CheckBit_Odd   1
#define RS_CheckBit_Even  2
#define RS_CheckBit_Mark  3
#define RS_CheckBit_Space 4
*/
typedef struct _NET_TOUR_Point_{
	BYTE preset;/*1~255 default 1*/
	BYTE speed;/*1~100, default 30*/
	BYTE delay;/*0~120 secondm,  default 10*/
	BYTE reservel;
}NetTourPoint_t;

typedef struct _Net_PTZ_TOUR_{
	NetTourPoint_t points[32];
}NetPtzTour_t;

#define RS_MAX_CRUISE_POINT 256
typedef struct {
	UINT StructSize; 
	UINT ChannelMask; 		 

     
    BYTE Protocol;
     
    BYTE Baudrate;
     
    BYTE DataBit;
     
    BYTE StopBit;
     
    BYTE Check;
	 
	BYTE EnablePtzCruise;
	BYTE KeyboardFlag;
    BYTE reserved2:5;
	BYTE FocusMode : 1;
    BYTE SignalType:2; 
     
    UINT Number;
    
   BYTE ChnCruiseTime[RS_MAX_CRUISE_POINT];	
   NetPtzTour_t Tour[8]; 

}RSNet_SolePTZSet_t;

typedef struct {
	UINT StructSize; 

     
    UINT  EnablePtzCruise;     /*This para is reserved for another page later!*/
}RSNet_PTZSet_t;
 //Position
#define RS_PositionLeftUp 	 0
#define RS_PositionLeftDown  1
#define RS_PositionRightUp 	 2
#define RS_PositionRightDown 3

 

typedef struct {
	UINT StructSize; 
	UINT ChannelMask; 		 

     
    BYTE Position;

     
    BYTE Preview;

     
    BYTE PreviewTimeSet;

     
    BYTE RecordTimeSet;

     
    BYTE ChnName[20];

	BYTE FlickerCtrl;   
    BYTE resolution;    
    BYTE reserve[6];
    BYTE honeyChnName[64]; 
}RSNet_SoleOsdSet_t;

typedef struct {
	UINT StructSize; 

     
    BYTE PreviewTimeSet;
     
    BYTE RecordTimeSet;
	BYTE FlickerCtrl;   
    BYTE reservel;
}RSNet_OsdSet_t;
typedef struct 
{
	UINT StructSize;
	UINT ChannelMask; 		 

	UINT IntCrossSwitch;        /*      ，BIT_1          ，  1，   ，  

0   */
	BYTE PreviewAudioEnable;	 
	BYTE FloodLightMode;  
	BYTE FloodLightValue; 
	BYTE AudioAlarmSwitch; 
	BYTE FlashLight;    
	BYTE LineOutVolume;
	BYTE StrobeFrequency;  
	BYTE SirenSwitch;
    BYTE SirenValue;
    BYTE SirenTime;
	BYTE OperBtn; /* 1:Siren 2:Light*/
	BYTE SnapFlag;		//  web manual snap control 20190626	
	BYTE OnvifVersion[16];
    BYTE PageBit;  	
    BYTE RedBlueLightSwitch;	 
	BYTE reserve[22];    		 
}RSNet_SolePreviewCtrl_t;

typedef struct
{
  UINT structsize;
  UINT channelmask;
  int cx;
  int cy;
  int cRadii;
  BYTE reserved[60];
}RSNet_FishEyeCircle_t;


typedef struct {
	UINT StructSize; 	
	UINT ChannelMask; 	
	BYTE  AlarmOutScHalfHour[8][48];  
}RSNetNew_SoleAlarmOutScheduleset_t;



//NetworkMode
#define RS_DHCP   0
#define RS_PPPOE  1
#define RS_Static 2

//PPPoEState
#define PPPOE_CONNECTING   0
#define PPPOE_SUCCESS      1
#define PPPOE_FAIL         2
 
typedef struct {
	UINT StructSize; 

     
    BYTE IPAddr[4];
     
    BYTE NetMask[4];
     
    BYTE GateWay[4];
     
    UINT Port;
     
    UINT WebPort;
     
    BYTE NetworkMode;
    /* UPNP     RS_Open, RS_Close*/
    BYTE UseUPNP;
	 
	WORD MobilePort;
    /*DNS1*/
    BYTE dns1[4];
    /*DNS2*/
    BYTE dns2[4];
    
     
    BYTE PPPOEuser[MaxNameLen];
     
	BYTE Password[MaxNameLen];

    
	BYTE APN[MaxNameLen];
	BYTE DialCode[MaxNameLen];
	BYTE WirelessUser[MaxNameLen];
	BYTE WirelessPwd[MaxNameLen];
	
	BYTE EncodeFlag; //Enable:1 Disable:0
	 
	BYTE WANWkIn;
	
	/*PPPOE state  0:connecting.. 1:success 2:fail */
	BYTE PPPoEState;
	/*PPPoE IP */
	BYTE PPPoEIPaddr[4];
	BYTE BandWidth;
	BYTE  RtspAuthType;/*rtsp authority type(0:none 1:basic 2:digest)*/
	BYTE  UseVideoPwd;  
    WORD IpKBPort;        
    BYTE UPnP_TMEnable;  
	BYTE UseIPV6;	    
	BYTE EnablePPPOE;   
	BYTE Enable3G;      
	BYTE EnableDHCP;   /*UI5.0 0:static ip, 1:dhcp*/	
	BYTE DownloadSpeed;/*0-40 Mbps*/
	
	BYTE P2Pswitch;    
	BYTE Connect_Procotol; 

	BYTE WifiStation;
	BYTE EnableWifi;
	BYTE WifiIPAddr[4];    
	BYTE DnsType;
	BYTE reserve;
	BYTE User3G[MaxNameLen];
	BYTE Pwd3G[MaxNameLen];

	BYTE  switchIPAddr[4];   			 
	BYTE  switchNetMask[4];  			 
	BYTE  switchGateWay[4];  			 
	WORD  ClientAutoExtPort;	/* UPnP auto ext port */
	WORD  WebAutoExtPort;	/* UPnP auto ext port */
	BYTE  TransmissionMode[16];  
	BYTE  SwitchMode;	 		 
	
    BYTE  TOEFlag;               
	BYTE  UpnpMapingStrategy[2]; 
	
	WORD  HttpsAutoExtPort;	/* UPnP auto ext port */
	WORD  RtspAutoExtPort;	/* UPnP auto ext port */
	BYTE  Reservel[8];			 

	BYTE ExternIP[16];             
	BYTE ExternPortStatus;         
	BYTE ExternWebPortStatus;      
	BYTE ExternMobilePortStatus;   
	BYTE ExternRtspPortStatus;     
	BYTE ExternHttpsPortStatus;     
	BYTE reserve2;
	BYTE useUPnPStrategy;		 
	BYTE UPnPAutoSwitch;		 	
	UINT ClientExtPort;            
    UINT WebExtPort;               
    UINT MobileExtPort;            
    BYTE UseUPNPsingle[16];
	UINT HttpsIntPort;        
    UINT HttpsExtPort;        
}RSNet_NetworkBaseSet_t;



typedef struct 
{
	UINT StructSize;

	BYTE Identity[32]; 
	BYTE Password[32];
	BYTE EapolVersion;  /*1 or 2 */
	BYTE TrapEnable;        /* (0,disable, 1 enable) */
	BYTE HasCaCrt; 
	BYTE HasCliCrt; 
	BYTE HasCliPem; 
	BYTE DelFile; 
	BYTE UpFile;  
	BYTE reserve1; 
	UINT FileLen; 
	BYTE FileBuff[19<<10]; 
	BYTE reserve[16];    
}RSNet_IEEE_8021X_t;


//sub_bitrate, mobile_bitrate
typedef enum{
	RS_SubBitrate_8	= 0,
	RS_SubBitrate_16,
	RS_SubBitrate_24,
	RS_SubBitrate_32,
	RS_SubBitrate_48,
	RS_SubBitrate_64,
	RS_SubBitrate_80,
	RS_SubBitrate_96,
	RS_SubBitrate_128,
	RS_SubBitrate_160,
	RS_SubBitrate_192, //10
	RS_SubBitrate_224,
	RS_SubBitrate_256,	
	RS_SubBitrate_320,	
	RS_SubBitrate_384,	
	RS_SubBitrate_448,	
	RS_SubBitrate_512,	
	RS_SubBitrate_768,	
	RS_SubBitrate_1024,	
	RS_SubBitrate_1536, //19
	RS_SubBitrate_2048,
	RS_SubBitrate_3072,
	RS_SubBitrate_4096,
	RS_SubBitrate_5120,
}RS_SubBitrate_e;


typedef struct {
	UINT StructSize; 
	UINT ChannelMask; 
	
	RS_SubBitrate_e sub_bitrate;
	
	BYTE sub_video; 	  

	/*RS_Encode720P，
	  RS_EncodeD1，
	  RS_EncodeHD1,
	  RS_EncodeCIF*/
	BYTE sub_resolution; 

	/*PAL = 1~25, NTSC = 1~30 ,
 
	        ，  0 */ 
	BYTE sub_fps;  

	BYTE sub_audio; 
	
	BYTE Ipc_state; 
	BYTE ResolutionType; // 0:720p 1:D1
	BYTE VBR;
	 
	BYTE BitrateType;  
	BYTE VideoQuality;  
	BYTE IFrameInterval;  
	unsigned short CustomSubBitrate;  
	 
}RSNet_SoleSubStreamSet_t;


typedef struct {
	UINT StructSize; 
	UINT ChannelMask; 

	
	RS_SubBitrate_e mobile_bitrate;

	BYTE mobile_video; 	  

	/*RS_Encode720P，
	  RS_EncodeD1，
	  RS_EncodeHD1,
	  RS_EncodeCIF*/
	BYTE mobile_resolution; 

	/*PAL = 1~25, NTSC = 1~30 ,
 
	        ，  0 */ 
	BYTE mobile_fps;  

	BYTE mobile_audio;  

	BYTE Ipc_state; 
	 
	BYTE BitrateType;  
	BYTE VideoQuality;  
	BYTE IFrameInterval;  
	unsigned short CustomSubBitrate;  
	 
	BYTE reserve[2];
}RSNet_SoleMobileStreamSet_t;

//honeywell frame rate only
typedef enum
{
    FrameRate_4, // 0
    FrameRate_5,
    FrameRate_8,
    FrameRate_10,
    FrameRate_12,
    FrameRate_15, // 5
    FrameRate_20,
    FrameRate_25,
    FrameRate_30 // 8
} FrameRate_e;

typedef struct
{
    WORD w;
    WORD h;
}TI_IPC_SResolute;

typedef struct
{
    TI_IPC_SResolute r1;
    TI_IPC_SResolute r2;
}TI_IPC_DResolute;

typedef struct
{
    TI_IPC_SResolute r1;
    TI_IPC_SResolute r2;
    TI_IPC_SResolute r3;
}TI_IPC_TResolute;

#define MAX_RESOLUTION_NUM 8
typedef struct
{
    BYTE steamnum; 
    BYTE resindx;  
    BYTE reserve1[3];
    BYTE singleResNum;
    BYTE doubleResNum;
    BYTE triResNum;
    TI_IPC_SResolute sr[MAX_RESOLUTION_NUM]; 
    TI_IPC_DResolute dr[MAX_RESOLUTION_NUM]; 
    TI_IPC_TResolute tr[MAX_RESOLUTION_NUM]; 
}TI_IPC_Resolute;

 
typedef struct
{
    UINT StructSize;
    UINT ChannelMask;
    BYTE StreamMode;	 
    BYTE RefreshRate;	 
    BYTE Resolution;	 
    BYTE MainFps;		 
    BYTE SubFps;		 
    BYTE Audio:1;  		 
    BYTE TIFlag:1;       
    BYTE reserved:6;
    WORD MainBit;		 
    WORD SubBit;		 
    WORD FrameRange[3];	 
    TI_IPC_Resolute ResRange; 
}RSNetSZ_SoleStreamset_t;



//ServerAddr
#define RS_DDNS_MYQ_SEE     0
#define RS_DDNS_LTSCCTV     1
#define RS_DDNS_SystemPort  2
#define RS_DDNS_3322        3
#define RS_DDNS_DYNDNS      4
#define RS_DDNS_EASTERNDNS  5
#define RS_DDNS_NEWDDNS     6
#define RS_DDNS_NIGHTOWLDVR 7
#define RS_DDNS_LOREXDDNS   8

typedef struct {
	UINT StructSize; 

     
    BYTE HostName[MaxNameLen];
     
    BYTE UserName[MaxNameLen];
     
    BYTE UserPW[MaxNameLen];
	/*   bit      DDNS ,1:    ,0:      
 
 
	          DDNS  */
    UINT DDNSUseFlag;
     
    BYTE ServerAddr;
     
    BYTE UseDDNS;
    BYTE P2pState;      
    BYTE CommaxUseLoginFlag;

	BYTE DDNSID[12];
    BYTE P2pKeyID[MaxNameLen]; 
    UINT extendDDNS;    
	BYTE IpType;           
    BYTE reserved[3];
}RSNet_DDNSSet_t;



typedef struct {
	UINT StructSize; 

     
    BYTE PPPOEuser[MaxNameLen];
     
    BYTE Password[MaxNameLen];
    /*DNS1*/
    BYTE dns1[4];   
    /*DNS2*/
    BYTE dns2[4];
}RSNet_PPPoESet_t;
 //intervaltime
#define RS_IntervalTime_60  0
#define RS_IntervalTime_180 1
#define RS_IntervalTime_300 2
#define RS_IntervalTime_600 3
typedef struct {
	UINT StructSize; 

     
    BYTE SMTP[MaxNameLen];
     
    BYTE SendEmail[MaxNameLen];
     
    BYTE SendEmailPW[MaxNameLen];
     
    BYTE RecvEmail[3][MaxNameLen];
     
    UINT Port;
     
    BYTE EmailSwitch;
     
    BYTE SSLSwitch;
     
    BYTE intervaltime;
	BYTE kgCheck;
	BYTE usename[MaxNameLen];
}RSNet_EmailSet_t;
typedef struct {
	UINT StructSize; 
	BYTE EnReceivePasswd[3];  
	BYTE StreamType;//0--mainstream;1--substream

     
    BYTE SMTP[128];
     
    BYTE SendEmail[128];
     
    BYTE SendEmailPW[128];
     
    BYTE RecvEmail[3][128];
     
    UINT Port;
     
    BYTE EmailSwitch;
     
    BYTE SSLSwitch;
     
    BYTE intervaltime;
	BYTE kgCheck;
	BYTE usename[128];
}RSNet_NewEmailSet_t;

typedef struct {
	UINT StructSize; 	
	int MotionScheduleHour[16][8];
	int AlarmScheduleHour[16][8];
	int EventScheduleHour[8];
	BYTE reservel[4];
	int MotionScheduleHourEx[32][8];
	int AlarmScheduleHourEx[32][8];
}RSNet_EmailScheduleSet_t;

typedef struct {
	UINT StructSize; 	
	UINT ChannelMask; 	
	
	BYTE  EmailScHalfHour[8][48];  
}RSNetNew_SoleEmailScheduleset_t;

typedef struct {
	UINT StructSize; 	

	BYTE  EventScHalfHour[8][48];     // 7days and 48 halfhours
      //2016.03.09
    // 2013.03.09
	UINT  EventScHalfHourExt[8][48];  // 7days and 48 halfhours 
	 
}RSNetNew_EmailScheduleset_t;
 typedef struct {
	UINT StructSize; 
	
    BYTE MobileUserName[MaxNameLen];     
    BYTE MobileUserPwd[MaxNameLen];      
    UINT MobilePort;   
	BYTE reservel[4];
}RSNet_MobileSet_t;



typedef struct {
	UINT StructSize; 
    BYTE IPAddr[4];   
    BYTE NetMask[4];  
    BYTE SSID[MaxNameLen];       
    BYTE Passwd[MaxNameLen];      
	BYTE SecureType;         
	BYTE WiFiChannel;  //add by st 20120509
	BYTE WpaAlgorithm;
	BYTE reservel[17];
}RSNet_RouterLanSet_t;



//Sensitivity
#define RS_Sensitivity_8 0
#define RS_Sensitivity_7 1
#define RS_Sensitivity_6 2
#define RS_Sensitivity_5 3
#define RS_Sensitivity_4 4
#define RS_Sensitivity_3 5
#define RS_Sensitivity_2 6
#define RS_Sensitivity_1 7

//AlarmOutTime

#define RS_AlarmTime_10s 0
#define RS_AlarmTime_20s 1
#define RS_AlarmTime_40s 2
#define RS_AlarmTime_60s 3
#define RS_AlarmTime_30s 4
#define RS_AlarmTime_1min 5
#define RS_AlarmTime_2min 6


//BuzzerMooTime

#define RS_BuzzerTime_Off 0
#define RS_BuzzerTime_10s 1
#define RS_BuzzerTime_20s 2
#define RS_BuzzerTime_40s 3
#define RS_BuzzerTime_60s 4
 #define RS_RecordDelayTime_10   0
#define RS_RecordDelayTime_30   1
#define RS_RecordDelayTime_1Min 2
#define RS_RecordDelayTime_2Min 3
#define RS_RecordDelayTime_5Min 4

#define MAX_ALARMOUT_NUM 16

typedef struct
{
    S16 x;
    S16 y;
    S16 w;
    S16 h;
}RSNet_Rect_t;

 
typedef struct {
	UINT StructSize; 
	UINT ChannelMask; 	

	 
	BYTE Sensitivity;
	 
	BYTE ChnSwitch;
	 
	BYTE SendEmail;
	 
	BYTE BuzzerMooTime;
	 
	UINT RecordChannel;
	 
	BYTE RecordDelayTime;
	 
	BYTE Record;
	 
	BYTE ShowMessage;
	 
	BYTE FullScreen;
	 
	BYTE RegionSetting[32];	 
	 
	BYTE MbRow; 
	 
	BYTE MbCol;
	 
	BYTE AlarmOut;
	 
	BYTE AlarmOutTime;
	BYTE AlarmOutManager[MAX_ALARMOUT_NUM];
	 
    
    union {
        struct {
            BYTE RegionSetting3531[200];   
        }BlockRegion;
        struct
        {
            BYTE MotionNum[4];   
            RSNet_Rect_t Rect[4];
            BYTE Sensitivities[4];  
            UINT  RectMaxNum;    /*motion max rect num 2016.10.19 add*/			
        }RectRegion;
    };
	
    BYTE FtpPicLink;	 
	BYTE PushSwitch;     
	BYTE WirelessAlarmSensor;  
	BYTE LlluminationRing;  
	BYTE AudioAlert;  
	BYTE AudioSelect;  
	BYTE AlarmDurationTime;/*0: 10s , 1: 30s, 2: 60s*/
	BYTE CloudNotify;  
	BYTE Pirflag;   
	BYTE SensitivityExNight;

	BYTE onlySDexit;
	BYTE sendToFTP; 
	BYTE LightLinkage; 
    BYTE LoudSpeaker; 
	BYTE Distance;	 
	BYTE PageBit;//BIT_0:NVR LOREX use,...
	BYTE FtpVideoLink;	 
	BYTE CloudPicUpload;  
	BYTE CloudVideoUpload;
	
	BYTE FTPUpload; 		    
	BYTE SMDflag;
	BYTE SMDswitch;
	BYTE Snapshot;			    
	BYTE Reservel[17];
	UINT RecordChannel_EX[8];
	/* bit :3        3     ,              
	32*8= 256          */
	BYTE AlarmOutManagerEx[3][32];
}RSNet_SoleMotionSet_t;

 

typedef struct {
	UINT StructSize; 
	UINT ChannelMask; 	

	 
	BYTE Sensitivity;
	 
	BYTE ChnSwitch;
	 
	BYTE SendEmail;
	 
	BYTE BuzzerMooTime;
	 
	UINT RecordChannel;
	 
	BYTE RecordDelayTime;
	 
	BYTE Record;

	BYTE AlarmOut;	 
	

	BYTE Reservel[41];
}RSNet_OcclusionSet_t;


/*
 
0：videoloss
1:HddInvalidAlarm
2:HddNoSpaceAlarm
*/
typedef struct {
	UINT StructSize; 	
	UINT EventTypeMask; 	

	
	BYTE Enable;
	 
	BYTE BuzzerMooTime;

	 
	BYTE ShowMessage;
	 
	BYTE SendEmail;

	 
	BYTE AlarmOut;
	 
	BYTE AlarmOutTime;	
	BYTE UrmetCloudNotify;  
	BYTE reservel[1];
	 
	BYTE AlarmOutManager[MAX_ALARMOUT_NUM];
	/* bit :3        3     ,              
	32*8= 256          */
	BYTE AlarmOutManagerEx[3][32];
}RSNet_SoleAbnormalSet_t;
 //IoAlarmSet
#define RS_IOAlarm_NO    0
#define RS_IOAlarm_NC    1
#define RS_IOAlarm_Close 2

typedef struct {
	UINT StructSize; 	
	UINT ChannelMask; 	

	
	BYTE IoAlarmSet;
	 
	BYTE AlarmOut;
	 
	BYTE AlarmOutTime;
	 
	BYTE BuzzerMooTime;
	 
	UINT RecordChannel;
	 
	BYTE RecordDelayTime;
	 
	BYTE ShowMessage;
	 
	BYTE SendEmail;
	 
	BYTE FullScreen;
	 
	BYTE AlarmOutManager[MAX_ALARMOUT_NUM];
	 
	BYTE Record;
	 
	BYTE AlarmIO;
    BYTE FtpPicLink;	    
	BYTE UrmetCloudNotify;  	
	UINT RecordChannel_EX[8];
	BYTE PushSwitch;
	BYTE sendToFTP; 
    BYTE FtpVideoLink;	    
	BYTE CloudPicUpload;  
	BYTE CloudVideoUpload;
	
    BYTE FTPUpload;             
	
	BYTE Snapshot;			    
    BYTE reserved[57];
}RSNet_SoleIOAlarmSet_t;

typedef struct {
	 
	BYTE IoAlarmSet;	
	 
	BYTE AlarmOutTime;
	 
	BYTE BuzzerMooTime;
	 
	BYTE RecordDelayTime;
	 
	BYTE Record;
	 
	BYTE LinkFlag;
	BYTE reserve[2];
	 
	BYTE RecordChannel[32];
	/* bit :3        3     ,              
	32*8= 256          */
	BYTE AlarmOutManager[3][32];
	 
	BYTE AlarmOut;
	BYTE reserved2[15];
}IOAlarmSet_t;

typedef struct {
	UINT StructSize; 	
	UINT ChannelMask; 	
	IOAlarmSet_t io[3]; 
	BYTE AlarmLinkPtzEnable[3][32];        
	BYTE LinkagePtzPresetIndex[3][256];    
	BYTE LinkagePtzPatrolIndex[3][256];    
	BYTE LinkagePtzPatternIndex[3][256];   
	BYTE LinkagePtzMode[3][256];           
}RSNet_NewSoleIOAlarmSet_t;
 #define MAX_AREA_NUMBER         8
 
//ControlWay
#define RS_SCHEDULE_CONTROL   	0
#define RS_MANUAL_CONTROL	  	1

 
//ControlMode
#define RS_MANUAL_LEAVEHOME		0
#define RS_MANUAL_SLEEP			1
#define RS_MANUAL_ATHOME		2

typedef struct {
	UINT StructSize;
    BYTE ControlWay;             
    BYTE ControlMode;            
	BYTE ModeSchedule[8][24];    
	BYTE AreaSwitch[4];             	
	BYTE Reserved[6];
}RSNet_TELALARM_AreaParameter_t;

 
typedef struct {
	UINT StoreSize;
	BYTE Name[20];
	BYTE AlarmOut;				 
	BYTE AlarmOutTime[8];		 
	BYTE BuzzerMooTime[8];		 
	BYTE DialNumber[8];			 
	UINT RecordChannel[8];		 
	UINT FullScreen[8];			 
	BYTE RecordDelayTime[8];	 
	BYTE ShowMessage;			 
	BYTE SendEmail;				 
	BYTE Record;				 
	BYTE Reserved[4];
}RSNet_TELALARM_SoleAreaParameter_t;

 
#define MAX_WIRE_SENSOR_NUMBER  4        
#define MAX_WIRELESS_SENSOR_NUMBER  12   

#define RS_TRIGGLE_NC    0
#define RS_TRIGGLE_NO    1

#define RS_ALARMTYPE_DOOR   0            
#define RS_ALARMTYPE_RAY    1            
#define RS_ALARMTYPE_SILENT 2            
#define RS_ALARMTYPE_FIRE   3            
#define RS_ALARMTYPE_GAS    4            

typedef struct {
	UINT StoreSize;
    BYTE Triggle;                    
    BYTE AlarmType;                  
    BYTE Area;                       
    BYTE AlarmDisplay;               
	BYTE Reserved[4];
}RSNet_TELALARM_SoleWireSensor_t;

typedef struct {
	UINT StoreSize;
    BYTE LearnCode;                  
    BYTE AlarmType;                  
    BYTE Area;                       
    BYTE AlarmDisplay;               
	BYTE Reserved[4];
}RSNet_TELALARM_SoleWirelessSensor_t;



/****************  huoxiaolong20110512  *****************************/

typedef struct{
	UINT StructSize;
	 
	BYTE ContrailLength;
    BYTE reservel[3];
}RSNet_IntelligentSet_t;



typedef struct{
	UINT StructSize; 	
	BYTE AlarmOut;
	 
	BYTE ShowMessage;
	 
	BYTE SendEmail;
	 
	BYTE FullScreen;
	/*Record Channel*/
	BYTE Record;
	/*Record Delay Time*/
	BYTE RecordDelayTime; 
	BYTE BuzzerMooTime; 
	BYTE AlarmOutTime; 
	BYTE AlarmOutManager[MAX_ALARMOUT_NUM];
	UINT RecordChannel;
	BYTE reservel[4];

}RSNet_SoleIntAlarmSet_t;


#define RS_MAX_RULENUM  4

#define RS_Intelligent_Tripwire  0
#define RS_Intelligent_Perimeter 1
#define MAX_PERIMETER_POINT 8
#define MAX_TRIPWIRE  2
typedef struct{
	UINT StructSize; 	
	 
	BYTE RuleEnable;
	 
	BYTE RuleType;
	 
	BYTE Direction;
	 
	short Forbidden;
	BYTE reservel[3];
}RSNet_RuleNum_t;


typedef struct{
	short x;
	short y;
	short RuleNum;
	short ForbiddenDirection;
	BYTE reservel[4];
}RSNet_Point_t;

typedef struct{
	UINT StructSize; 	
	UINT ChannelMask; 	
	 
	BYTE Enable;
	BYTE reservel[3];
	RSNet_SoleIntAlarmSet_t IntAlarm;
	 
	RSNet_Point_t TriWire[2 * RS_MAX_RULENUM];//add 20110118
	 
	RSNet_Point_t Perimeter[MAX_PERIMETER_POINT * RS_MAX_RULENUM];//add 20110118
	 
	RSNet_RuleNum_t RuleNumber[RS_MAX_RULENUM];
	//RSNet_SoleIntAlarmSet_t IntAlarm;
}RSNet_SoleIntelligentSet_t;

//level
#define  RS_level_1 0
#define  RS_level_2 1
#define  RS_level_3 2
#define  RS_level_4 3
#define  RS_level_5 4

//Avdtype
#define RS_MAXAVDTYPE_NUM   8

#define RS_Avdtype_BrightAbnormal   0
#define RS_Avdtype_ClarityAbnormal  1
#define RS_Avdtype_ColorAbnormal    2
#define RS_Avdtype_NoiseAbnormal    3
#define RS_Avdtype_MenuFreeze       4
#define RS_Avdtype_Nosignal         5
#define RS_Avdtype_StageChange      6
#define RS_Avdtype_Interfere        7
#define RS_Avdtype_PtzLoseControl   8
typedef struct{
	UINT StructSize; 	
	 
	BYTE TypeEnable;
	 
	BYTE level;
	BYTE reservel[2];
}RSNet_Avdtype_t;   
 typedef struct{
	UINT StructSize; 	
	 
	BYTE AlarmOut;
	 
	BYTE ShowMessage;
	 
	BYTE SendEmail;
	 
	BYTE FullScreen;
	/*Record Channel*/
	BYTE Record;
	/*Record Delay Time*/
	BYTE RecordDelayTime; 
	BYTE AlarmOutTime; 
	BYTE BuzzerMooTime; 
	UINT RecordChannel;
	BYTE AlarmOutManager[MAX_ALARMOUT_NUM];
	BYTE reservel[4];

}RSNet_SoleAvdAlarmSet_t;



typedef struct{
	UINT StructSize; 	
	UINT ChannelMask; 	
	 
	BYTE Enable;
	BYTE reservel[3];
	 
	ULONG  RotateTime;
	RSNet_Avdtype_t Avdtype[RS_MAXAVDTYPE_NUM];
	RSNet_SoleAvdAlarmSet_t AvdAlarm;
}RSNet_SoleIntAvdSet_t;


//MediaConType
#define RSPlat_UDP 0
#define RSPlat_TCP 1
#define RSPL_MAXNAMELEN 36

#define RSPL_FORM_SHOW *(UINT*)"PLEn"
#define RSPL_FORM_HIDE 0x00000000
typedef struct{
	UINT StructSize;   		
	
	//RsPlatform
	BYTE PuID[RSPL_MAXNAMELEN];
	BYTE PlatformAddr[RSPL_MAXNAMELEN]; 
	UINT PlatformPort;     
	BYTE PlatformSelect;
	BYTE PlatformEnable;
	BYTE MediaConType;     //0(udp) 1(tcp)
	BYTE reservel[1];
	UINT PlatFormShowTag; 
}RSNet_PlatformSet_t;

//HUAWEI_Platform
#define RSPL_STATUS_OFFLINE  	0
#define RSPL_STATUS_ONLINE 		1

typedef struct{
	UINT StructSize;   		
	
	BYTE Enable;			/* RS_Open, RS_Close*/
	BYTE CenterStatus;		/*RSPL_STATUS_OFFLINE, RSPL_STATUS_ONLINE*/

	BYTE ProtocolType;		/* RSPlat_UDP, RSPlat_TCP */
	BYTE DelayTime;			 

	BYTE MainDevID[24];
	BYTE CenterIP[16];
	UINT CenterPort;
}RSNet_HuaweiPlatformSet_t;

typedef struct{
	UINT StructSize;   		
	UINT ChannelMask;		
	
	BYTE LensEnable;
	BYTE AlarmInEnable;
	BYTE AlarmOutEnable;
	BYTE SerialEnable;

	BYTE LensStatus;		/*RSPL_STATUS_OFFLINE, RSPL_STATUS_ONLINE*/
	BYTE AlarmInStatus;		/*RSPL_STATUS_OFFLINE, RSPL_STATUS_ONLINE*/
	BYTE AlarmOutStatus;	/*RSPL_STATUS_OFFLINE, RSPL_STATUS_ONLINE*/
	BYTE SerialStatus;		/*RSPL_STATUS_OFFLINE, RSPL_STATUS_ONLINE*/
	
	BYTE Reservel[8];
	
	BYTE LensID[24];
	BYTE LensName[48];

	BYTE AlarmInID[24];
	BYTE AlarmInName[48];
	
	BYTE AlarmOutID[24];
	BYTE AlarmOutName[48];
	
	BYTE SerialID[24];
	BYTE SerialName[48];
}RSNet_SoleHuaweiPlatformSet_t;



//main_resolution, sub_resolution
#define RS_EncodeD1   0
#define RS_EncodeHD1  1
#define RS_EncodeCIF  2
#define RS_Encode720P 3
#define RS_Encode960P 4

//new define of resolution mode (added 2014-05-13)
typedef enum
{
    RSMode_D1 = 0,          
    RSMode_D1_960H,         
    RSMode_CIF,             
    RSMode_CIF_DISABLE_FPS, 
    RSMode_720P,            
    RSMode_720P_960P,       
    RSMode_1080P,           
    RSMode_720P_1080P,      
    RSMode_VI_AUTO_DETECT,  
    RSMode_1080P_720P_WX,   
    RSMode_720P_WX,         
    RSMode_720P_AxB,        
    RSMode_1080PCIF_720P_WX,
    RSMode_1080P_720P_960H,  
    RSMode_3W
}ResolutionMode_e;

//main_bitrate
typedef enum{
	RS_MainBitrate_32    =	0,
	RS_MainBitrate_48,	
	RS_MainBitrate_64,	
	RS_MainBitrate_80,	
	RS_MainBitrate_96,	
	RS_MainBitrate_128,	
	RS_MainBitrate_160,	
	RS_MainBitrate_192,	
	RS_MainBitrate_224,	
	RS_MainBitrate_256,	
	RS_MainBitrate_320,	
	RS_MainBitrate_384,	
	RS_MainBitrate_448,	
	RS_MainBitrate_512,	
	RS_MainBitrate_640,	
	RS_MainBitrate_768,	
	RS_MainBitrate_896,	
	RS_MainBitrate_1024 = 17,	
	RS_MainBitrate_1280,	
	RS_MainBitrate_1536,	
	RS_MainBitrate_1792,	
	RS_MainBitrate_2048 = 21,	
	RS_MainBitrate_4096 = 22,	//4M
	RS_MainBitrate_5120 = 23,	//5M
	RS_MainBitrate_6144 = 24,	//6M
	RS_MainBitrate_8192 = 25,	//8M
	RS_MainBitrate_10240 = 26,	//10M
	RS_MainBitrate_12288 = 27,	//12M
	RS_MainBitrate_3072 = 28,   //3M
	RS_MainBitrate_16384= 29,   //16M
	RS_MainBitrate_7168,
}RS_MainBitrate_e;
#define MAX_BITRATE_INDEX 31

 
typedef enum
{
    BIT_INVALID = 0,
    BIT_1_2_4,        //1M、2M、4M
    BIT_1_2_4_6,      //1M、2M、4M、6M
    BIT_1_2_4_6_8    //1M、2M、4M、6M、8M
}D9X_Bitrate_Mode_E;


#define RS_MainBitrate_Normal	RS_MainBitrate_4096;
#define RS_MainBitrate_Good		RS_MainBitrate_5120;
#define RS_MainBitrate_Better	RS_MainBitrate_6144;
#define RS_MainBitrate_Best		RS_MainBitrate_8192;

 

typedef struct
{
	UINT StructSize; 

	BYTE ResolutionMode; /*0-D1, 1-960*/
	
	BYTE StreamType;   // 0 main 1 sub
	BYTE reservel[2];
}RSNet_MainStreamSet_t;

typedef struct{
	UINT StructSize; 
	UINT ChannelMask; 

	 
	RS_MainBitrate_e main_bitrate;
	
	/*
	  RS_Encode720P-720P，
	  RS_EncodeD1-  ，
	  RS_EncodeHD1-  ，
	  RS_EncodeCIF-  */
	BYTE main_resolution;
	
	/* 	       :
		PAL:1~25 NTSC:30 
		      ，  0  
		PAL    ＝400，NTSC    ＝480*/
	BYTE main_fps;	
	
	BYTE main_audio; 	
	BYTE main_resolution960; 

	BYTE ResolutionType; // 0:720p 1:D1
	BYTE VBR; 
	 
	BYTE BitrateType;  
	BYTE VideoQuality;  
	unsigned short CustomMainBitrate;  
	BYTE IFrameInterval;  
	 
	BYTE AMRSwitch;  
}RSNet_SoleMainStreamSet_t;



//RecordMood
 //PackTime
#define RS_PackTime_15Min 0
#define RS_PackTime_30Min 1
#define RS_PackTime_45Min 2
#define RS_PackTime_60Min 3

//PreRecordTime
#define RS_PreRecordTime_0s  0
#define RS_PreRecordTime_10s 1

/* stream */
typedef struct
{
	BYTE FrameRateMin; 
	BYTE FrameRateMax; 
	WORD DefBitrate; /*save default bitrate*/
	WORD ResolutionWidth; 
	WORD ResolutionHight; 
	UINT BitrateRange;    
}RSNetNew_ResolutionRateRange_t;

typedef struct {
	UINT StructSize; 	
	UINT ChannelMask; 	

	 
    BYTE ChnCloseOrOpen;    
	BYTE RecordStreamMode;  // main,sub    
    BYTE PreRecSwitch;      
	BYTE RecordAudioEnable; //0:close 1:open
	RSNetNew_ResolutionRateRange_t Range[8];	 
	BYTE Num; 
	BYTE ResolutionIndex; /* whice one resolution index has been choose to set */
	BYTE ManualRecSwitch; /* Manual_Record */
	BYTE OffLineRecSwitch;	 

	BYTE Reserved;
	BYTE EncTypeList;
	BYTE EncTypeVal;
	BYTE pageBit;//bit_0:preRecord,bit_1:resolution,bit_2:encType
}RSNet_SoleRecordSet_t;

typedef struct {
	UINT StructSize; 	

    BYTE RecordMode; 
    BYTE PackTime;     
    BYTE PreRecordTime; 
	BYTE RedundanceRec;      
}RSNet_RecordSet_t;
 //hour
 
#define RS_NoRecord     0
#define RS_AlarmRecord  1
#define RS_NormalRecord 2

#define RS_NormalScheduleMode 0
#define RS_SmartScheduleMode 1

#define RS_ScheduleResolution_720P	0
#define RS_ScheduleResolution_D1   1
#define RS_ScheduleResolution_CIF  2
typedef struct {
	UINT StructSize; 	
	UINT ChannelMask; 	
	
	//MainStream, For MainStream Record Schedule
	int NormalHour[8]; 
	int MotionHour[8];
	int AlarmHour[8];
	int IntelligentHour[8];
	
	
	BYTE SmartScheduleEnable; 
	BYTE ScheduleMode; 
	BYTE onlySDexit;
	BYTE PageBit;
	BYTE SmartNormalResolution[8];
	BYTE SmartAlarmResolution[8]; 
	int SmartNormalHour[8]; 
	int SmartAlarmHour[8];
	
	//SubStream, For SubStream Record Schedule
	int SubNormalHour[8]; 
	int SubMotionHour[8];
	int SubAlarmHour[8];
	int SubIntelligentHour[8];
	
	BYTE HalfHour[8][48]; // 7 days and 48 halfhours	
	/* bit 0      ，bit 1      ，bit 2      ，
 
 
 
	 */
	//2016.03.09
	UINT HalfHourExt[8][48]; // 7 days and 48 halfhours
	/* bit 0 HD，bit 1 FD，bit 2 PCC ,bit 3 Sound Alarm
 
 
	 */		 
	
}RSNet_SoleScheduleSet_t;


typedef struct
{
    UINT StructSize; 	
    UINT ChannelMask; 	

    BYTE HalfHour[8][48]; // 7days and 48 halfhours
    /* bit 1 PEA  , bit 2  AVD  , bit 3  OSC  
 
     */
}RSNet_SoleIntelliRecSchedule_t;



//maintainperiod1
#define RS_EveryDay 0
#define RS_EveryWeek 1
#define RS_EveryMonth 2

//maintainperiod2
#define RS_Monday 		0
#define RS_Tuesday		1
#define RS_Wednesday 	2
#define RS_Thursday		3
#define RS_Friday		4
#define RS_Saturday		5
#define RS_Sunday		6

typedef struct {
	UINT StructSize; 	

	
     
    BYTE time[4];
    
    BYTE automaintain;  

	/*    
	  RS_EveryDay
	  RS_EveryWeek
	  RS_EveryMonth
	 */
	BYTE maintainperiod1; 
	/*     ，0--6     ，7--37     
	  RS_Monday 		
	  RS_Tuesday		
	  RS_Wednesday 	
	  RS_Thursday		
	  RS_Friday		
	  RS_Saturday		
	  RS_Sunday		
	 */
    BYTE maintainperiod2; 
	
	/*          
	255:        
	0-off; 1-admin, 2~7  6     
	 */
	BYTE defaultuserid;
	BYTE EnabledUserList; 
	BYTE EnableUser; 
    BYTE TimeFormat;  
    BYTE P2PSwitch;
    BYTE UserName[8][32];
	BYTE IRLed;	 
	BYTE resver[127];
}RSNet_MaintainSet_t;

//3G
typedef struct {
	UINT StructSize;
	UINT SignalLevel;
	BYTE SignalType[32];
	BYTE IpAddr[16];
}RSNet_SystemBase3GInfo_t;
 typedef struct {
	UINT StructSize;
	BYTE DevicePuid[64];
	UINT Result;
}RSNet_TuobaoInfo_t;


typedef struct {
	UINT StructSize; 	

	BYTE DisplaySet_flag;
	BYTE RecordSet_flag;
	BYTE NetworkSet_flag;
	BYTE AlarmSet_flag;
	BYTE DeviceSet_flag;
	BYTE SystemSet_flag;
	BYTE AdvanceSet_flag;
	BYTE IntelligentSet_flag;
	BYTE Pairing_flag;
	BYTE Ptz_flag;
	BYTE resver[10];
}RSNet_DefaultSet_t;


typedef struct
{
	UINT StructSize; 	

	BYTE Switch;         	
	BYTE EncryptType;		
	BYTE AuthMode;			

	BYTE Reserve1[1];
 	BYTE Pwd[32];
	BYTE SSID[32];
}RSNet_WifiSet_t;



typedef struct
{
	UINT StructSize; 	
	UINT ChannelMask;
	
	BYTE MacAddr[6];	
	BYTE reserve1[2];

	BYTE SSID[32];
	BYTE Protocol[16];	  	
	
	BYTE EncryptType;		
	BYTE AuthMode;			
	
	BYTE SignalQuality;   	
	BYTE Frequency;       	

}RSNet_SoleWifiSet_t;



typedef struct {
	UINT StructSize; 
	 
	BYTE RecordCarNumber;
	 
	BYTE PreviewCarNumber;
	 
	BYTE RecordGps;
	 
	BYTE SpeedSource;
	 
	BYTE CarNumber[MaxNameLen];
	 
	UINT Pulse;
	 
	BYTE DelayTime;
	BYTE Reserved[11];	
}RSNet_VehicleMng_t;


#define RSNet_OD_NUM 3
//StaticOrDynamic
#define RS_ViewMode_Static	0
#define RS_ViewMode_Dynamic	1
//OutputMode
#define RS_OutputMode_Single	0
#define RS_OutputMode_Quarter	1
#define RS_OutputMode_Ninth		2
#define RS_OutputMode_Sixth		3
#define RS_OutputMode_Thirtysecond		4

//IsVoutOrSpot
#define RS_Output_Vout   0
#define RS_Output_Spot	 1
//Resolution
#define RS_Resolution_800_600		0
#define RS_Resolution_1024_768		1
#define RS_Resolution_1280_1024		2
#define RS_Resolution_1440_900		3
#define RS_Resolution_HDMI			4
//InitGuiDev
#define RS_InitGuiDev_VOUT		0
#define RS_InitGuiDev_VGA		1
#define RS_InitGuiDev_AUTO		2

typedef struct{
	struct tag_ChannelSelect{
		unsigned char twentychn[20]; 
		unsigned char sixteenchn[16]; 
		unsigned char eightchn[8]; 
		unsigned char sixchn[6]; 
		unsigned char fourchn[4]; 
		unsigned char ninechn[9]; 
		unsigned char onechn;    
		unsigned char thirtysixchn[36];
		unsigned char reserve[28];
	}ChannelSelect; 
	unsigned char Margin[4];   
	unsigned char PollingTime; 
	unsigned char StaticOrDynamic; 
	unsigned char OutputMode; 
	unsigned char spotAudio; 
	unsigned char reserve[24]; 
}RSNet_OutputAttr_t;

typedef struct{
	UINT StructSize; 
	
	RSNet_OutputAttr_t OutputAttr[RSNet_OD_NUM]; /*voattr[0]-OD_VOUT, voattr[1]-OD_VSPOT, voattr[2]-OD_VGA*/
	unsigned char Transparency; 
	unsigned char IsVoutOrSpot;/*0-Vout,1-Spot*/
	unsigned char Resolution; 
	unsigned char InitGuiDev; 
	unsigned char OutputDev; 
	unsigned char reserve1[15]; 
}RSNet_OutputSet_t;

//IRCutMode
#define IRCUTMODE_AUTO   0
#define IRCUTMODE_DAY    1
#define IRCUTMODE_NIGHT  2

//IRCutSensitive
#define SENSITIVE_LENGTH_HIGHT 0
#define SENSITIVE_LENGTH_MIDD  1
#define SENSITIVE_LENGTH_LOW   2

//Flip
#define FLIP_CLOSE 0
#define FLIP_OPEN  1

//Mirror
#define MIRROR_CLOSE  0
#define MIRROR_OPEN   1

typedef struct {
	UINT StoreSize;
	UINT ChannelMask;

	BYTE IRCutMode;             
	BYTE IRCutDelay;           //0~30;unit:s 
	BYTE IRCutSensitive;       //0:Hight;1:Midd;2:Low 
	
	BYTE Mirror;        	
	
	BYTE Flip;           	

	BYTE Rotate;     

	BYTE reservel[2];
}RSNet_SoleCameraSet_t;

//shenzhen ipc image control
/* ShutterSpeed */
typedef enum
{
	RS_Shutter_Speed_1_5 = 0,
	RS_Shutter_Speed_1_8,
	RS_Shutter_Speed_1_15,
    RS_Shutter_Speed_1_25 = 3,
    RS_Shutter_Speed_1_30,
    RS_Shutter_Speed_1_50,
    RS_Shutter_Speed_1_60,
    RS_Shutter_Speed_1_100,
    RS_Shutter_Speed_1_120 = 8,
    RS_Shutter_Speed_1_150,
    RS_Shutter_Speed_1_180,
    RS_Shutter_Speed_1_200,
    RS_Shutter_Speed_1_240,
    RS_Shutter_Speed_1_250 = 13,
    RS_Shutter_Speed_1_300,
    RS_Shutter_Speed_1_360,
    RS_Shutter_Speed_1_480,
    RS_Shutter_Speed_1_500,
    RS_Shutter_Speed_1_600 = 18,
    RS_Shutter_Speed_1_700,
    RS_Shutter_Speed_1_1000,
    RS_Shutter_Speed_1_1500,
    RS_Shutter_Speed_1_2500,
    RS_Shutter_Speed_1_5000 = 23,
    RS_Shutter_Speed_1_10000,
    RS_Shutter_Speed_1_12000,
    RS_Shutter_Speed_1_20000,
	RS_Shutter_Speed_None1,
	RS_Shutter_Speed_None2,
    RS_Shutter_Speed_Flickerless
}NET_SHUTTER_SPEED_E;
 typedef struct
{
    UINT StructSize;
    UINT ChannelMask;

    BYTE IRCutMode;			 
    BYTE IRCutDelay;		/* 1~36;unit:s */
    BYTE IRCutSensitive;	/* 0:Hight;1:Midd;2:Low */
    BYTE Mirror;        	 

    BYTE Flip;           	 
    BYTE Rotate;			 

     
    BYTE BackLightMode; /* 0:disable, 1:enable */
    BYTE BackLightLevel; /* 0:low, 1:middle, 2:high */

     
    BYTE R3dnrMode; /* 0:disable, 1:auto, 2:manual */
    BYTE R3dnrThreshTarget; /* the thresh value when manual [1,0xff] */

     
    BYTE DwdrMode;  /* 0:disable, 1:enable */
    BYTE DwdrStrength;	 

     
    BYTE GainControlMode; /* 0:off, 1:low, 2:middle, 3:high */

     
    BYTE WBMode; /* 0:auto, 1:manual, 2:indoor */
    BYTE Rgain;	 
    BYTE Ggain;  

    BYTE Bgain;  

     
    BYTE ShutterMode; /* 0 auto, 1 manual  */
	BYTE IRFuncType;        
	BYTE AgcMode;          /*1:GainControlMode new mode (0~128),0:GainControlMode old mode (0:off, 1:low, 2:middle, 3:high)*/
    S32  eShutterSpeed; /* the ShutterUsecs value when manual
                                            50HZ    1/25
                                            60HZ, disable    1/30
                                        */
    BYTE FlickerCtrl;    
	BYTE DefogMode;/* 0:disable, 1:auto, 2:manual */
	BYTE DefogStrength; 
	BYTE IRISMode;/* 0:disable, 1:auto */
	BYTE autofocus;/* 0:disable, 1:enable(2016.11.24 add for ipc NOVUS)*/
    BYTE LEDEnable;/*0:OFF; 1:ON;2:auto,3:manual,Novus IR LED Light*/	
	RSNetTimeSet_t StartTime;
	RSNetTimeSet_t EndTime;
	BYTE HideRotate; 
	BYTE GainSwitch; /*Gain switch,0:OFF,1:ON*/
	BYTE ColorGain;	/* Color Gain,[1-0xff]*/
	BYTE BrightGain;/* Bright Gain, [1-0xff]*/
	BYTE R2dnrMode;  
	BYTE DefogFakeLottery; 
	BYTE FloodLightMode;  
	BYTE FloodLightValue; 
	BYTE BackLightZone;		 
	BYTE AntiShakeEnable;  	 
	BYTE AntiShakeLevel;	 
	BYTE AntiShakeLevelFlag; 		
	BYTE BackLightLevelCheck;	 
	BYTE WDRFlag; 
    BYTE HLCSwitch;  	
	BYTE HLCStrength;  
	BYTE IRLEDBrightness;/*0:off, 1:auto, 2:low, 3:middle, 4:high*/
	BYTE IRLEDStrength; 
	BYTE IRLEDStrengthEx; 
	BYTE IRLEDNum; 
	BYTE ShutterSpeedMax;  	 
	BYTE ShutterSpeedMin;  	 
	BYTE IrisValue;  	     
	BYTE IrisMax;            
	BYTE IrisMin;            
	BYTE reverser2[33];
}RSNetNew_CameraSet_t;

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////
typedef struct {
    UINT StructSize;
    UINT ChannelMask;
    BYTE mode;// 0:normal,1:daylight,2:night
    BYTE reverser[15];
    RSNetNew_CameraSet_t cameraSet[3];
}RSNetNew_CameraModeSet_t;

typedef struct {
	UINT StructSize; 	
	
	BYTE Mac[6];
	BYTE reservel[2];
	BYTE model[32];
	BYTE serialNum[32];
	BYTE reservel2[2];
	BYTE WifiMac[6];	
	BYTE SnNum[32];
}RSNet_KeyConf_t;

//////////////////////////////////////

#define MAX_IPFILTER_NUM 16

#define FILTERSWITCH_OPEN  0
#define FILTERSWITCH_RELYON_ENABLE 1
#define FILTERSWITCH_CLOSE   2

typedef struct {
	UINT StructSize;
	
	BYTE FilterSwitch; 

	BYTE reserve[3];
}RSNet_IPFilter_t;

typedef struct {
	UINT StructSize;
	UINT ChannelMask;
	
	BYTE IPAddr[4];
	BYTE Enable;

	BYTE reservel[3];
}RSNet_SoleIPFilter_t;

//////////////////////////////////////

//////////////////////////////////////

//enAuthMode
#define RTSP_HTTP_AUTH_NONE   0
#define RTSP_HTTP_AUTH_BASIC  1
#define RTSP_HTTP_AUTH_DIGEST 2

typedef struct {
	UINT StructSize;

	UINT RtspPort;
	UINT enAuthMode;
	UINT RtspEnable;
	char  RtspUserName[32];
	char  RtspPassword[32];
	
	BYTE Checkflag;  /*1 = true, 0 = false */
	BYTE anonymousLogin; /*1 = true, 0 = false */
	BYTE IpEyeEnable;
	BYTE resever;
	UINT RtspExtPort;
}RSNet_Rtsp_t;


//////////////////////////////////////

//////////////////////////////////////
#define    FTP_RECTYP_NORMAL  1                                           
#define    FTP_RECTYP_ALARM   2                                                 
#define    FTP_RECTYP_ALL     3     

#define    FTP_LAST_ONE_H   0                                           
#define    FTP_LAST_TWO_H   1                                                 
#define    FTP_LAST_FOUR_H  2 
#define    FTP_LAST_ONE_D   3            
typedef struct
{
	UINT StructSize;
	UINT ChannelMask;
	BYTE TimeMode;     
	BYTE ReqTypeMask;  
	BYTE RecType;      
	BYTE Reserve;
}RSNet_SoleFtpSet_t;

typedef struct
{
	UINT StructSize;
	BYTE FtpIpAddr[16];
	BYTE FtpLoginName[64];
	BYTE FtpLoginPwd[64];
	UINT FtpPort;	
	BYTE UseFtp;
	BYTE VideoSwitch;
	BYTE Reserved;
	BYTE useFtpIpAddr2;
	UINT SendFileSize;   
	BYTE FilePath[96];   
    BYTE FtpServer[32];  
    BYTE FtpServer2[64];
	BYTE FtpIpAddr2[64]; //2018.2.6
	BYTE CertPem[1024 * 4];    // cert pem
	BYTE CertPwd[64];          
	BYTE PrivateKey[1024 * 4]; // private key
	BYTE PrivateKeyPwd[64];   
	BYTE EncMode;
    BYTE PicResolution;     
    BYTE PicQulity;         
    BYTE VideoStreamType;   
    BYTE EnNormalVideo;     
    BYTE MaxPackInterval;   //unit: Min 10 20 30 45 60
    BYTE NormalVideoSwitch[32]; 
    BYTE VideoFormat; //0:p, 1:N
    BYTE FileMode;           
	BYTE FileName[16];       
	BYTE PhotoSize;          
    BYTE VideoBKFormat;	
    BYTE resever[6];
}RSNet_FtpSet_t;

#define LOCKNUM_MAX      12
#define NET_LOCKID_LEN   16
//LockFlag
#define LOCKSTATE_LOCK   1
#define LOCKSTATE_UNLCOK 0

typedef struct{
	UINT StructSize;
	UINT ChannelMask;
	
	BYTE LockFlag;
	BYTE Reservel[3];
	
	BYTE LockId[NET_LOCKID_LEN];	
}RSNet_SoleElecLockSet_t;


typedef struct
{
	UINT StructSize;
	UINT ChannelMask;
	BYTE DriveName[16];
	BYTE TimeTrigger;	
	BYTE Enable;		
	BYTE MotionEnable;	
	BYTE CloudType;		
	BYTE Reserved[4];
	BYTE RecvEmail[3][36];  
}RSNet_CloudStorageSet_t;

typedef struct {
	UINT StructSize;
     
    BYTE SMTP[36];

     
    BYTE SendEmail[36];

     
    BYTE SendEmailPW[36];

     
    BYTE RecvEmail[3][36];

     
    UINT Port;

     
    BYTE SSLSwitch;

     
    BYTE EmailSwitch;

     
    BYTE intervaltime;/*0:60,1:180,2:300,3:600s*/
    BYTE reserve[1];
} RSNet_cloudemailsetting_t;

//typedef struct 
//{
//	UINT StructSize;
//	BYTE p2pUid[36];
//	BYTE p2pUser[36];
//	BYTE p2pPwd[36];
//	BYTE resev[4];
//} RSNet_P2pMobileSet_t;


typedef struct 
{
	UINT StructSize;

	BYTE QrCodeID[48];
	BYTE reserved[24];
}RSNet_P2pQrCodeIdSet_t;

typedef struct{
	UINT StructSize;
	UINT ChannelMask;
	
	BYTE RecordEnable;
	BYTE MotionEnable;
	BYTE IoAlarmEnable;
	BYTE Reservel[9];
}RSNet_SoleDevAllStatusSet_t;

typedef struct {
	UINT StructSize;
	
	BYTE IDNumber[24];
	BYTE KeyContent[2048];     
    BYTE reserver[4];
}RSNet_LorexP2pParamSet_t;

typedef struct {
	UINT StructSize;

	BYTE AutoUpgradeEnable; 
	BYTE AutoUpgradePrompt; 
    BYTE Reserve[10];
    BYTE DeviceType[MaxNameLen]; 
    BYTE SoftwareVer[MaxNameLen]; 
}RSNet_FtpAutoUpgrade_t;

// MasterSwitch 
#define MASTER_SWITCH_OFF     0
#define MASTER_SWITCH_ON      1
#define MASTER_SWITCH_FORBID  2
typedef struct {
	UINT StructSize;

	BYTE MasterSwitch;   
	BYTE Reserve[3];   
	UINT ChannelEx[8];
	BYTE reserve2[256];
}RSNet_ManualRecordSet_t;
#define LOGNUM_MAX  15*20
typedef enum{
		SYSTEM_LOG = 0,
		PARAMETER_LOG,
		/*PTZ_LOG,*/
		ALARM_LOG,
		STORAGE_LOG,
		ALLTYPE_LOG,
}LogType_E;

typedef struct {
	char  event[32];		///< event description
	char time[32];
}RSNet_Log_t;

typedef struct {
	UINT StructSize;
	UINT begintime[6];
	UINT endtime[6];
	UINT logtype;
}RSNet_LimitLogSet_t;

typedef struct {
	UINT StructSize;
	UINT lognum;
	RSNet_Log_t  Loglist[LOGNUM_MAX];
}RSNet_QureyLogSet_t;

typedef struct {
	UINT StructSize;
	BYTE Audio;			/*0: close; 1: open */
	BYTE MicInVolume;	 
	BYTE LineOutVolume;  
	BYTE AdecEncoding;	 
	BYTE InputMode;		/* 0: line in  1:mic */
	BYTE Bitrate; 
	BYTE AudioSampleRate; 
	U8 AudioSampleEnable;  
	
	U8 AdecEncodingSupport; 
	BYTE Reserve[11];
}RSNet_VoiceSet_t;

// MsgParamSystemIDCtrl
typedef struct {
	UINT StructSize;

	UINT SystemID;
	BYTE Reserve[16];
}RSNet_SystemIDCtrl_t;

//IPCFRAMEINFO_S
typedef struct {
	UINT FrameRate;   
	UINT BitRate;     // Bit rate

	U64 FrameSelect;  
}IPCFRAMEINFO_S;

typedef struct {
	UINT StructSize;
	UINT ChannelMask;

	BYTE OsdMask;   	
	BYTE TimeMask;  	
	BYTE Frequency;     
	BYTE StreamType;    

	BYTE EncodeType;   
	BYTE Reserve[3];

	IPCFRAMEINFO_S FrameInfo;     
	IPCFRAMEINFO_S FrameInfoExt;  //when is sigle streame ,it is no vaild
}RSNet_SoleIPCFrameSet_t;

typedef struct
{
	UINT StructSize;
	
	BYTE DriveName[16];
    BYTE RecvEmail[3][36];
    BYTE Account[3][64];
    BYTE AccountPW[3][64];
	BYTE Enable;
	BYTE ServerType;
	BYTE SnapEnable;
	BYTE VideoEnable;
}RSNet_NewCloudStorageSet_t;

typedef struct
{
	UINT StructSize;

	UINT ChnNoChoice; 
	BYTE TimeTrigger;
	BYTE MotionSnapEnable;
	BYTE Reserved[2];
}RSNet_UploadPhotoSet_t;

typedef struct
{
	UINT StructSize;
	
    UINT MotionScheduleHour[32][8];
    BYTE MotionVideoChannel;
	BYTE Reserved[3];
}RSNet_UploadVideoSet_t;

typedef struct
{
    UINT StructSize;
    UINT ChannelMask;       
    BYTE HalfHour[8][48];   // 7days and 48 halfhours
    BYTE Reserved[16];
}RSNet_SoleUploadVideoSet_t;

typedef struct 
{    
	UINT StructSize;

	BYTE key[3][64];       
    BYTE secret[3][64];    
    BYTE Enable;
    BYTE CloudType;        
    BYTE TimeTrigger;
    BYTE MotionEnable;
    BYTE DriveName[32];    
    UINT Channel;
    BYTE FTPPATH[36];          
    UINT Channel_EX[8];
}RSNet_NormalCloudStorageInfo_t;

typedef struct 
{
	UINT StructSize;

	BYTE SMTP[36];         
    BYTE SendEmail[36];    
    BYTE SendEmailPW[36];  
    BYTE RecvEmail[3][36]; 
    UINT Port;            
    BYTE SSLSwitch;    
    BYTE EmailSwitch;  
    BYTE intervaltime;  
	BYTE reserve[11];
}RSNet_NormalCloudStorageEmail_t; 

typedef struct{
	UINT StructSize;

	BYTE FtpIpAddr[16];
	BYTE FtpLoginName[32];
	BYTE FtpLoginPwd[32];
	UINT FtpPort;
	BYTE FilePath[64]; 
	BYTE Reserved[64];
}RSNet_NomalCloudStorageFtp_t;

/*********************************************************************
 * Description: Intelligent Param Adapter 
 * 8 Bytes Alignment， 9*32 = 288 bytes 
 * start
 * ******************************************************************/

typedef struct{
    U16 x1;
    U16 y1;
    U16 x2;
    U16 y2;
}Net_Line_S;

 
typedef struct {
	UINT StructSize;
	UINT ChannelMask;

    BYTE ChnSwitch;           
    BYTE BuzzerMooTime;       
    BYTE AlarmOutTime;        
    BYTE RecordDelayTime;     
    BYTE AlarmOutManager[4];    
    UINT RecordChannel;
    BYTE Record;               /*Record channel switch*/
    BYTE ShowMessage;           
    BYTE SendEmail;             
    BYTE FullScreen;            
    BYTE RuleSwitch;         
    BYTE RuleType;           
    BYTE LineTwoWay;         
    BYTE RuleScene;	   		 
    BYTE Sensitive;	         
    BYTE NewRuleType;  		  //2015.11.12
    
    S8   AIChannel;          
    BYTE IsSpot;             
    Net_Line_S RuleLine[32];	/*      64    , 32  ，          1  ，
                                          8               */
	UINT RecordChannel_EX[8];
	BYTE DrawLineEnable;//	whether enable preview draw line;
    BYTE FtpPicLink;     
	BYTE sendToFTP; 
	BYTE IVALines; 
	BYTE PushSwitch;            
    BYTE FtpVideoLink;          
	BYTE CloudPicUpload; 
	BYTE CloudVideoUpload;  
	/* bit :3        3     ,              
	32*8= 256          */
	BYTE AlarmOutManagerEx[3][32];
}RSNet_SolePerimeterLine_t;

 
typedef struct{
	UINT StructSize;
	UINT ChannelMask;

    BYTE ChnSwitch;                    
    BYTE ChnCruiseTime;                
    BYTE BuzzerMooTime;                
    BYTE AlarmOutTime;                 
    UINT CheckTypeSwitch;              
    BYTE AlarmOutManager[4];             
    UINT RecordChannel;
    BYTE Record;                        /*Record channel switch*/
    BYTE RecordDelayTime;              
    BYTE ShowMessage;                    
    BYTE SendEmail;                      
    BYTE FullScreen;                     
	BYTE CheckType;                    
    BYTE IsSpot;             
    BYTE reserve[9];
}RSNet_SoleVideoDiagnostics_t;

 
typedef struct{
	UINT StructSize;
	UINT ChannelMask;

    BYTE ChnSwitch;           
    BYTE BuzzerMooTime;       
    BYTE AlarmOutTime;        
    BYTE RecordDelayTime;     
    BYTE AlarmOutManager[4];    
    UINT RecordChannel;
    BYTE Record;               /*Record channel switch*/
    BYTE ShowMessage;           
    BYTE SendEmail;             
    BYTE FullScreen;            

    BYTE RuleSwitch;         
    BYTE RuleType;           
    BYTE RuleScene;          
    BYTE Sensitive;			 
    BYTE NewRuleType;         //2015.11.12	
    S8   AIChannel;          
	BYTE IsSpot;             
	BYTE DrawLineEnable;     //whether enable preview draw line;
    BYTE RuleRectEnable[8];   
    Net_Line_S RuleRect[32];	 
	UINT RecordChannel_EX[8];
	/* bit :3        3     ,              
	32*8= 256          */
	BYTE AlarmOutManagerEx[3][32];
    BYTE FtpPicLink;            
	BYTE sendToFTP; 
	BYTE IVALines; 
	BYTE PushSwitch;
	BYTE DetonateTime;	 
    BYTE FtpVideoLink;          
	BYTE CloudPicUpload; 
	BYTE CloudVideoUpload;  
}RSNet_SoleGoodsLostLegacy_t;

 
typedef struct {
	UINT StructSize;
	UINT ChannelMask;

    BYTE ChnSwitch;          	 
    BYTE BuzzerMooTime;      	 
    BYTE AlarmOutTime;       	 
    BYTE RecordDelayTime;    	 
    BYTE AlarmOutManager[4]; 	 
    UINT RecordChannel;
    BYTE Record;                /*Record channel switch*/
    BYTE ShowMessage;            
    BYTE SendEmail;              
    BYTE FullScreen;             

    BYTE RuleSwitch;             					  	
    BYTE RuleScene;	   		     
    BYTE Sensitive;	             
    BYTE RuleType;       		/*             8 -    ，
    						  		0-  、  -    ，    -  ，1-    
    						  		       ，0：    ，1：     */	
	BYTE RuleTypeAdd;       	 	
    BYTE DrawLineEnable; 
	BYTE sendToFTP; 
	BYTE FtpLink;
    Net_Line_S RuleLine[32];	/*      64    , 32  ，      1   /1  ，
 
										*******************************************************************
										20181024 add
 
										16-31       （  4   ， 16-19   1,20-23   2......，  Net_Line_S   ，      ，
 
										*******************************************************************
										*/
	UINT RecordChannel_EX[8];
	/* bit :3        3     ,              
	32*8= 256          */
	BYTE AlarmOutManagerEx[3][32];
	BYTE IVALines; 
	BYTE PushSwitch;
    BYTE FtpVideoLink;             
	BYTE SnapInterval;		 
	BYTE CloudPicUpload; 
	BYTE CloudVideoUpload;  	
	BYTE SnapModel;			 
	BYTE FaceType;			 
	BYTE RollRange;			 
	BYTE PitchRange;		 
	BYTE YawRange;			 
	BYTE BlurStage;			 
	WORD MinPixel;          
	BYTE RuleKind;         
	BYTE SnapNum;			 
	BYTE DetectType;		 
    BYTE MotionDet;			 
	BYTE FaceEnhance;		/* face mode isp control  1:on 0:off*/
	BYTE reserved[5];
}RSNet_SoleIntHumanFace_t; 
 typedef struct {
	UINT StructSize;           
	UINT ChannelMask;          

    UINT FunSwitchDisplay;     
	UINT RecordDisplay;		   

	UINT EmailDisplay;		   
	UINT AlarmOutDisplay;	   

	UINT AlramDisplay;                  
	UINT InCountDisplay;	   

	UINT OutCountDisplay;	   

	BYTE SceneDisplay;	       
    BYTE CloudVideoIsUsed;	 
    BYTE CloudPictureIsUsed;	 
    BYTE FtpVideoIsUsed;	 
    BYTE FtpPictureIsUsed;	 
    BYTE reserved[247];
}RSNet_SoleIntManage_t; 

/*********************************************************************
 * Description: Intelligent Param Adapter 
 * 8 Bytes Alignment， 9*32 = 288 bytes 
 * end
 * ******************************************************************/

 
typedef struct 
{
	UINT StructSize;

	UINT KeyID;
	BYTE BoardID[16];
    BYTE DeviceType;
    BYTE reserved[7];
}RSNet_IDset_t;

/*********************************************************************
 
 
 * #define MsgFtpUpgradeSearchFile    324  //get ftp server newversion info 
*********************************************************************/
//ftp server upgradfile version info
typedef struct
{
	int  NewVersion;	//0:no ,1: yes，-1，errno
	int  Filesize;
	char Versioninfo[128];	//version name
}FtpUpgradFileVersionRsp;

/*********************************************************************
 * Description:New NVR Device Param Adapter 
 * 8 Bytes Alignment 
 * add by zy 20140213
 * ******************************************************************/

typedef struct 
{
	UINT StructSize;
	UINT ChannelMask;
	
	BYTE BitRateMode;    
	BYTE Bitrate;        
	WORD CustomBitrate;   

	BYTE BitrateType;  
	BYTE VideoQuality;  
	BYTE AudioSwitch;    
	BYTE Num; 
	
	BYTE IFrameInterval;  
	BYTE Fps;      
	BYTE ResolutionsetIndex; /* whice one resolution index has been choose to set */
	BYTE HaveAudio; 
	RSNetNew_ResolutionRateRange_t Range[8];
	BYTE VideoSwitch;  
	BYTE AudioEncType;
	BYTE VideoEncType;
	BYTE ProfileLevel; 
	BYTE UsedEncType;  
	
	BYTE AMRSwitch;  
	BYTE SoleResolutionMode;
	
	BYTE UseJPEG:1;	    
	BYTE HideEncType:1; 
	BYTE unused:6;
	
	BYTE CameraMaxRes; 
	BYTE reserver[7];
}RSNetNew_SoleStreamset_t;

typedef struct 
{
	UINT StructSize;
	UINT ChannelMask;
	
	S16 res_w;			
	S16 res_h;			
	RSNet_Rect_t rect;
	RSNetNew_SoleStreamset_t rsAreaStreamSet;
	BYTE areaSwitch;	
	BYTE reserver[7];
}RSNetNew_AreaStreamset_t;

 
typedef enum
{
    RSOSD_HideFliker = 0,	
    RSOSD_HideFormat,		
    RSOSD_HidePosition,		
    RSOSD_hideShowName,		
    RSOSD_HideShowTime,		
    RSOSD_SupportUpper		
}RSOSD_DispRule_e;

/* preview  */
#define NET_STD_RES_X 704
#define NET_STD_RES_Y 576
typedef struct 
{
	UINT StructSize;
	UINT ChannelMask;
    
	 
	U16 ChnNamePosX; 
	U16 ChnNamePosY; 
	 
    U16 DateTimePosX;
    U16 DateTimePosY;
	
	char   ChnName[40];         
    BYTE ShowChnNameFlag;     
    BYTE ShowDateTimeFlag;    
    BYTE TimeMode:4;  
    BYTE DateMode:4;  
                                                            
	BYTE FlickerCtrl;  
    BYTE DisplayRule;   
	BYTE Covert;          
	BYTE fgAlpha;	 
    BYTE RecTimeFlag; 
    BYTE AHD_QESwitch;
    BYTE  NewNameFlag;
    BYTE  ChnName2Enable;
	BYTE  NewOsdLenEnable;
	BYTE  NewChNameStrlen;
	BYTE Protocol;  
	BYTE ShowLiveFpsFlag; 
	
    BYTE signalStrength;     
	BYTE  NewChName[128];//
		 
	U16 ChnNamePosX2; 
	U16 ChnNamePosY2; 

	U16 WaterMaskPosX; 
	U16 WaterMaskPosY;
    BYTE ShowChnNameFlag2;       
	BYTE ShowCarNumFlag;		 
	BYTE ShowGPSFlag;			 
	BYTE ShowSpeedFlag;			 
    U16 ChnAlarmPosX;            
    U16 ChnAlarmPosY;            
	char ChnName2[40];         


	UINT MulitRowOsdPosX;
	UINT MulitRowOsdPosY;
	char MulitRowOsdContent[11][64];
	BYTE ShowMulitRowOsdEnable;
	BYTE ShowMulitRowOsdFlag;	 
	BYTE TypeAlignment;			 
	BYTE WaterMark;  
	BYTE FontSize;
	
    BYTE ShowChnAlarmFlag;       
	BYTE SupportChnAlarmFlag;       
	
	BYTE reser3;
	char MulitRowOsdContent2[9][64];
	BYTE ColorArr[4][4];/*rgba, 0:DateTimeColor, 1:ChnNameColor, 2:ChName2Color, 3:MulitRowOsdColor*/
	BYTE reser4[128];

}RSNetNew_SoleLivingset_t;

/* output */

typedef struct 
{
    BYTE VideoIndex[32];  
    BYTE StreamType[32];  

    UINT Margin[4];
    UINT AutoSEQTime;  
    BYTE PreviewMode;  
	BYTE SplitMode;    
	BYTE CurrentPage;  
	BYTE SeletedVideo;  
	BYTE IsEnlarged;    
	BYTE SpotAudio;
    BYTE reserve[14];
}Net_voattr_t; 

typedef struct 
{
	UINT StructSize;

	Net_voattr_t voattr[4];     /*voattr[0]-HDMI, voattr[1]-VGA, voattr[2]-VOUT, voattr[3]-VSPOT*/ 
	UINT transparency;       
	BYTE IsVoutOrSpot;    /*0-Vout,1-Spot*/
	BYTE vgaresolution;    
	BYTE initGuiDev;       
	BYTE ChangeResolutionFlag; 
	BYTE oldvgaresolution;     
	BYTE AutoSEQFlag;      
	BYTE OutputDev;        
	BYTE voice;
	BYTE EnablePreview[32];         
	BYTE reserve[16];     
}RSNetNew_Outputset_t;

/* KB setting */
typedef struct 
{
	UINT StructSize;

	BYTE Protocol;  
	BYTE Baudrate;  
	BYTE DataBit;   
	BYTE StopBit;   
	BYTE Check;     
	BYTE reserver[7];
}RSNetNew_KBset_t;

/* Ftp upgrade */
typedef struct 
{
	UINT StructSize;

	BYTE FtpAddr[16];
	BYTE UserName[32];
	BYTE UserPwd[32];
	BYTE FtpPath[64];
	BYTE ProductName[32];
	UINT FtpPort;
	BYTE FtpUpgradeEnableFlag;/*0==false,  1 == true*/
	BYTE FtpUpgradeTips;      /*0 == false,  1 == true*/
	BYTE resev[6];
}RSNetNew_FtpUpgradset_t;

/* Version info */
typedef struct 
{
	UINT StructSize;
	BYTE reverser[4];

	S8 DeviceType[24];
	S8 AppVer[24]; 
	S8 UbootVer[24];
	S8 KernelVer[24];
	S8 RootfsVer[24];
	S8 SlaveUbootVer[24];
	S8 SlaveKernelVer[24];
	S8 SlaveRootfsVer[24];
	S8 LogoVer[24];
	S8 MacAddr[24];
	S8 SerialNum[24];
	S8 SWVertion[24]; 
	S8 IEVertion[24];
	S8 HWVertion[24];
	S8 KBVertion[24];
}RSNetNew_StateParamset_t;



#define MAX_CUSTOMPROTO_NUM 16
 
typedef struct
{
    UINT Port;
    BYTE Type;            
    BYTE Transmisson ;	  
    BYTE reserve[2];
    BYTE SourcePath[120]; 
}Net_CustomStream_t;

 
typedef struct 
{
	UINT StructSize;
	BYTE bIsUsed;
	BYTE szDevId[64];
	BYTE szAlarmId[64];
	BYTE szSipSrvId[64];
	BYTE szSipSrvIp[64];
	UINT nSipSrvPort;
	BYTE szSipSrvPwd[64];
	BYTE reverser[63];
}RSNetNew_Gb28181_t;

 
typedef struct
{
    UINT StructSize;
    UINT ProtocolMask; 		 
    BYTE EnableSubStream;    
    BYTE reserved[3];
    BYTE ProcotolName[16];   
    Net_CustomStream_t MainStream;
    Net_CustomStream_t SubStream;
}RSNetNew_SoleCustomProtocol_t;

 
typedef struct
{
    UINT StructSize;          

    BYTE HostName[MaxNameLen];//Url
    UINT Port;                
    BYTE AgentId[16];         
    BYTE Enabled;             
    BYTE BeforeTrigger;       
    BYTE AfterTrigger;        
    BYTE ImgInterval;         
    BYTE reserved[8];
}RSNet_SGPlatform_t;
typedef struct
{
    UINT StructSize;          
    UINT ChannelMask;         
    BYTE UploadTime1[4];      
    BYTE UploadTime2[4];      
    BYTE Time1Enable;         
    BYTE Time2Enable;         
    BYTE reserved[6];
}RSNet_SoleSGPlat_t;

typedef struct
{
	BYTE 	RoiIndex; 
	BYTE    RoiSwitch; 
	BYTE    IsAbsQp; 
	BYTE    ROILevel; 
	BYTE 	ROIBgFrameRate;  
	BYTE    reserve[3];
	UINT    Rect_x; 
	UINT    Rect_y; 
	UINT    Rect_w; 
	UINT    Rect_h; 
}RSNet_Roi_t;
typedef struct
{
    UINT    StructSize;          
	UINT    StreamType;          /*1:main 2:sub 4:mobile*/
	RSNet_Roi_t roi[8];
	BYTE	Maxfps;
	BYTE    reserve[7];
}RSNet_SoleRoiParam_t;


typedef struct 
{
    UINT    StructSize;          
	UINT    ChannelMask; 
	BYTE    ODSwitch;           
	BYTE    Sensitivity;        
	BYTE    EmailLink;          
	BYTE    FtpLink;			 
	BYTE    Alarmout;         /*alarm switc , use for ipc 2016.11.24*/
	BYTE    LatchTime;			/*delay time ,use for ipc 2016.11.24*/
	
	BYTE    sendToFTP; 
	BYTE    RecordDelayTime;     /*post recording*/  
	BYTE    ShowMessage;       
	BYTE    FullScreen;        
	BYTE	RecordSwitch;
	BYTE    BuzzerMooTime;
	BYTE	res[4];

	UINT    RecordChannel[8];
	BYTE    AlarmOutManager[MAX_ALARMOUT_NUM];
    BYTE    res1;
    BYTE    FtpVideoLink;	 
    BYTE    CloudPicUpload;  
    BYTE    CloudVideoUpload;
    BYTE    reserve[12];
	/* bit :3        3     ,              
	32*8= 256          */
	BYTE AlarmOutManagerEx[3][32];
}RSNet_SoleODParam_t;

 
typedef struct
{
    UINT  StructSize;     
    UINT  ChannelMask;    
    BYTE  SubstreamBrite; 
    BYTE  Bright;         
    BYTE  ChannelEnable;  
    BYTE  MotionEnable;   
    BYTE  TVSystem;       /*0-PAL; 1-NTSC*/
    BYTE  reserve[3];
}RSNet_SoleIpcWireless_t;

/* Kguard (DVR) P2P ID Used ShangYun */
typedef struct
{
BYTE QrcordWhetherFill;
BYTE reserved[7];
BYTE QrcordSY[128]; //sensor qrcord

}SENSORQRCORD;

/* Kguard (DVR) P2P ID Used ShangYun */
typedef struct
{
    UINT StructSize;

    BYTE P2pIdSY[128]; //
    BYTE reserve[4];
	
	BYTE RFIdSY[128]; //RF did
	SENSORQRCORD QrcordSY[8];
	BYTE reserved[8];
}RSNet_KguardP2pParam_t;

 

typedef struct Eplateform_s
{	
	UINT StructSize;			

	char device_name[128];		
	char device_ip[32];			
	char passwd[64];			
	char device_id[32];			
	char channel_id[64][32]; 	
	char platform_ip[16];		
	char platform_id[32];		
	char scenes_id[32];			
	int  sip_port;				
	int  rtsp_port;				

	BYTE expire;				
	BYTE reserve;			
	short remotePort;			
}Eplateform_t;

 

typedef struct
{
    BYTE schedule[8][48];      
}SirenSetup_t;
typedef struct
{    
    WORD DurationTime;     
    BYTE RecDelayTime;     
    BYTE SirenEnable;      
    UINT RecChannel;       
    BYTE ShowMessage;      
    BYTE SendEmail;        
    BYTE Record;           
    BYTE PushEnable;       
    UINT SirenIdSel;       
    
    BYTE SendFTP;          
    BYTE IlluminationRing; 
    BYTE AudioAlert;       
    BYTE AudioSelect;      
    BYTE AlarmDurationTime; 
    BYTE reserved1[3];  
}SensorActionSetup_t;

typedef struct
{
    UINT StructSize;
    BYTE SensorName[24];
    BYTE SensorState; 
    BYTE SensorOutTime;    
    BYTE SensorNo;		   
    BYTE SensorRuleEnable;  
    UINT NodeId;      	   
    BYTE AlarmType;        
    BYTE SensorNum;        
    BYTE reserved[2];
    union
    {
        SirenSetup_t Siren;
        SensorActionSetup_t  SensorAction;
    };
}RSNet_SoleKGSensorParam_t;

 
typedef struct {
	UINT StructSize;  
	UINT ChannelMask; 	
	BYTE ChnSwitch; 
	BYTE SendEmail;
	BYTE BuzzerMooTime;
	BYTE Reservel[5];
	UINT RecordChannel;
	BYTE RecordDelayTime;  
	BYTE Record;  
	BYTE AlarmOut;
	BYTE IPPushableSwitch;
	BYTE IPPushableAlarmOut;
	BYTE Reservel2[39];
}RSNet_NetBreakSet_t;

typedef struct  
{
	UINT StructSize;  
	int	msg_type;				/* push message type 0-3, default 0(message) */
	int device_type;			/* device tpye 1-5, 3->android 4->IOS */
	int	push_flag;				/* 1->push  other->not push */	
	int push_type;				/* BAIDU_ANDROID, and so on */
	int status;					/* only IOS , Android default 0
									baidu:  1---> Develop status
											2---> Produce status
									QQ   :  1---> Produce status
									        2---> Develop status
								*/
	unsigned int access_id;	    /* qq xg: access ID */
	int resev;
	char device_token[256];		/* device token 
								   */
	char channel_id[256];		/* baidu: channelID
								*/
	char api_key[256];			/* baidu or qq  app apiky */
	char secret_key[256];		/* baidu or qq  app  secretkey */
	char deviece_name[256];		//device alias in phone
	char phone_name[256];
	char phone_type[256];
}RSNet_PushInfo_t;

typedef struct 
{
	UINT StructSize;
	int prefixlen;
	char Local_ipv6_addr[40];
	char Global_ipv6_addr[40];
	char ipv6_dns_addr[40];
	char relsove[8];
}RSNet_IPV6_t;

 
typedef struct
{
    UINT StructSize;  
	UINT ChannelMask;     
    BYTE ChnName[20]; 
    BYTE Status;      
    BYTE reserved[2];
	BYTE NewNameFlag; 
	BYTE ExtendChnNameMask[64]; 
}RSNet_SoleAnalogCam_t;

 
typedef struct
{
    UINT StructSize;      
	UINT ChannelMask;     
    BYTE ChnEnable;       
    BYTE ManualEnable;    
    BYTE StreamType;      
    BYTE NormalCapInterv; 
    BYTE AlarmCapInterv;  
	BYTE HideStreamType;   
	BYTE AlarmCapEncType; 
	BYTE AlarmCapQuality; 
	RSNetNew_ResolutionRateRange_t BigRange[3]; 
	RSNetNew_ResolutionRateRange_t LittleRange[3]; 
	BYTE FileName[64];    
	BYTE FileMode;        
	BYTE PhotoSize;       
	BYTE EmailCapEnable;  
	BYTE FTPCapEnable;    
	BYTE reser1[4];
	UINT EmailCapInterv;  
	UINT FTPCapInterv;    
	BYTE reser[176];

}RSNet_SoleCaptureSet_t;

 
typedef struct
{
    UINT StructSize; 	
    UINT ChannelMask; 	

    /* bit 1 Normal  , bit 2  Motion  , bit 3  IO  , bit 6  Sensor  
 
     */
    BYTE HalfHour[8][48]; //7days, 48 halfhours  
	
    /* bit 1 Normal  , bit 2  Motion  , bit 3  IO  , bit 6  Sensor  
 
     */
    BYTE PageBit;
    BYTE rev[63];
}RSNet_SoleCapSchedule_t;

 
typedef enum 
{
    ZeroCh_One,
    ZeroCh_Four,
    ZeroCh_Six,
    ZeroCh_Eight,
    ZeroCh_Nine,
    ZeroCh_Sixteen
}ZeroChSplitMode_e;

 
typedef struct 
{
    UINT  StructSize;    
    BYTE  ChnName[64];   
    BYTE  Position;      
    BYTE  fps; 	         
    BYTE  resolution;    
    BYTE  zeroChnSwitch; 
    BYTE  bitrate;       
    BYTE  SplitMode;         
    BYTE  DwellTime;     
    BYTE  reserved[5];
    BYTE  ChnList[256];  /*      , 0xff-     ,      0  
                                                 <      */
    BYTE  reserved2[16];
}RSNet_ZeroChnSet_t;

 
typedef struct 
{
	UINT StructSize;

    UINT ParamTypes;     
    UINT reserve;
	UINT AngleRotation;		 
    BYTE MainBoardName[16]; 
    BYTE Password[24];  
    BYTE SerialNumber[16];  
	BYTE ProductType[64];	 
	BYTE DeviceType[32];     
	BYTE DeviceName[32];     
	BYTE CustomType[32];	 
	U64 FunctionCode;	 
	BYTE SupportFourHddDisk; 
	BYTE languageConfig; 
	BYTE language; 
	BYTE SerialNumberEX[32];  
	BYTE ProductCode;  
	BYTE Videoformat; 
	BYTE reservedl[1];
	BYTE EnableEsata;
	BYTE EnableHddGroup;
	BYTE AlarmOutputNum;
	BYTE AlarmInputNum;
	BYTE AudioNum;
	BYTE reserved;
	BYTE PoePowerFlag;   
	BYTE MinFoaclLength;	 
	BYTE MaxFoaclLength;	 
	BYTE KsaiIntelligentFlag;	 
	WORD PoePower;       
	BYTE KeyParams[742];   
}RSNet_KeyBackupSet_t;

 
typedef struct
{
    UINT StructSize;     
	UINT ChannelMask;    
    
    BYTE ChnStatus;      
    BYTE ConfigStatus;   
    BYTE SupportTypes;  /*       .    ,bit1:main, bit2:sub, bit3:moile
                          ,bit4~bit8    , 0-disable, 1-enable*/
    BYTE reserved;
    BYTE ChnAlias[36];   
    
    WORD ResWidth[4];    
    WORD ResHeight[4];           
    UINT Bitrate[4];     
    BYTE Fps[4];         
    BYTE reserved1[11];
	BYTE NewChnAliasFlag; 
	BYTE ExtendChnAliasMask[64]; 
}RSNet_SoleChnInfo_t;

 
typedef struct
{
    UINT StructSize;     
	UINT ChannelMask;    
    
    BYTE RecStatus;      
    BYTE RecType;        
    BYTE Fps;            
    BYTE reserved;
    UINT Bitrate;        
    WORD ResWidth;       
    WORD ResHeight;      
	BYTE RecStreamMode;
	BYTE RecordSwitch;
    BYTE reserved1[10];
}RSNet_SoleRecInfo_t;

typedef struct {
	UINT StructSize;  
	UINT ChannelMask;  

	/* event */

	BYTE WirelessAlarmSensor;  

	/* actions */
	BYTE Record; 			   
	BYTE RecordDelayTime; 
	BYTE SendEmail;  
	BYTE FtpLink; 
	BYTE PushSwitch;   		 

	/* away */
	BYTE IlluminationRing;  
	BYTE AudioAlert;  
	BYTE AudioSelect;  
	BYTE AlarmDurationTime;  

	BYTE RecordTime;  

	BYTE SensorOutTime;    

	BYTE Reservel[36];

}RSNet_SoleSensorSet_t;

typedef struct 
{
	BYTE mount_mode;
	BYTE show_mode;
	BYTE Reservel[2];
	float init_angle; 
	BYTE unused[8];
}FishEyeMode_t;

typedef struct
{
	short x;
	short y;
	short w;
	short h;
}PtzPos_t;

typedef struct
{ 
	UINT StructSize;
	BYTE code_mode;
    BYTE cur_pos;
    BYTE bsave_pos;//	
	BYTE unused[9];
	FishEyeMode_t mode[2];
    PtzPos_t	pos[4];
}RSNet_FishEye_t;

 
typedef struct{
    UINT StructSize;    		 	
	
	BYTE  IPAddr[4];   			 
	BYTE  NetMask[4];  			 
	BYTE  GateWay[4];  			 
	BYTE  TransmissionMode[16];  	
	BYTE  SwitchMode;	 		 
	BYTE  Reservel[15];			 
}RSNet_SwitchSet_t;

 
typedef struct {
	UINT StructSize; 	
	UINT ChannelMask; 	
	BYTE SensorType;   
	BYTE ChnSwitch;  
	BYTE SendEmail;  
	BYTE BuzzerMooTime;  
	UINT RecordChannel;  
	BYTE SirenTime;  
	BYTE RecordDelayTime;  
	BYTE Record;  
	BYTE ShowMessage;  
	BYTE FullScreen;  
	BYTE PushSwitch;     
	BYTE Reservel[2];
	UINT RecordChannel_EX[8];
}RSNet_SoleSensorCtrlSet_t;

typedef struct 
{
	UINT  structsize;    
	UINT  channel;		
	BYTE  AFMode;		
	BYTE PowerMode;   
	BYTE TDNAFSwitch; 
	BYTE LensInitSwitch;
	BYTE Reserved[20];
}RSNet_IPCAutoFocusInfo_t;

typedef struct _newcloudstorage_t
{
	UINT  structsize;    
	BYTE CloudType;        

	BYTE Dropboxtoken[128];
	BYTE cloudEnable;
	BYTE HttpsEnable;
	BYTE SupportVideo;			 
	BYTE MaxChnRecNum;			 
	BYTE CloudOverwrite;		 
	BYTE CloudStatus;			 
	BYTE IntervalTime;     
	BYTE VideoType; 		 
	
	BYTE reserve[23];
	UINT RecordEnable[8];		  

}RSNet_NewCloudStorage_t;

typedef struct _clodusole_t
{
	UINT  structsize;    
	UINT  ChannelMask[8]; 	

	BYTE DriveName[64];    
	BYTE MotionEnable;
	BYTE VideoBKFormat;	 
	BYTE StreamType;	 
	BYTE RecordTime; 	 
	BYTE MotionRecordEnable;   
	BYTE IoAlamRecordEnable;  
	BYTE PirRecordEnable;     
	BYTE IntelRecordEnable;   
    BYTE reserve[56];
}RSNet_soleNewCloudStorage_t;

#if defined(HDMI_AUTHENTICATE)
typedef enum _FB_RESOLUTION_E
{
    FB_RES_800X600 = 0,
    FB_RES_1024X768,
    FB_RES_1280X1024,
    FB_RES_1440X900,
    FB_RES_1280X720,
    FB_RES_1920X1080 = 5,
    FB_RES_1680X1050,
    FB_RES_1600X1200,
    FB_RES_1900X1200,
    FB_RES_2560X1440,
    FB_RES_3840X2160 = 10,
		FB_RES_720X480,
		FB_RES_3840X2160_60 = 13,
		FB_RES_720X576,
		FB_RES_1280X720P50,
} FB_RESOLUTION_E;
#else
	typedef enum _FB_RESOLUTION_E
	{
		FB_RES_800X600 = 0,
		FB_RES_1024X768,
		FB_RES_1280X1024,
		FB_RES_1440X900,
		FB_RES_1280X720,
		FB_RES_1920X1080 = 5,
		FB_RES_1680X1050,
		FB_RES_1600X1200,
		FB_RES_1900X1200,
		FB_RES_2560X1440,
		FB_RES_3840X2160 = 10,
		FB_RES_3840X2160_60 = 13,
		FB_RES_7680X4320,
		FB_RES_7680X4320_60 = 15
	} FB_RESOLUTION_E;
#endif

typedef struct {
    UINT StructSize;      
    UINT UseMask[4];       
    UINT ResolutionMask[4];  
    UINT SplitModeMask[4];  
    UINT OutputDevFlag;    
    UINT AutoSEQTime[4];   
    BYTE SeqSplitMode[4];  
    BYTE resolution[4];   /*FB_RESOLUTION_E*/
    BYTE transparency[4];  
	BYTE HDMIOverscan;	   
	BYTE HideNCD;
	BYTE res[2];
    BYTE IsStaticMode[4]; /*0-dynamic, 1-static*/
    BYTE IsEnFullScreen[4];/*0-Disable, 1-Enable*/
    UINT SpotPollFlag[8];  
    BYTE VideoIndex[4][256]; 
    BYTE reserve2[64];
}RSNet_Output_t;


typedef struct 
{   
	UINT  StructSize;
	UINT  channel;
	UINT  county;
	UINT  reg;
	BYTE  region;
	BYTE  wifiVersion[32];
	BYTE  reserve[7];
}RSNet_CountryCode_t;
typedef struct 
{
	char ssid[32];
	char pwd[32];
	char bssid[32];
}RSNet_Repeat_t;

typedef struct 
{
	char mac[32];   
	char ssid[32];  
	char psw[32];   
}RSNet_RouterMacSSIDPSW_t;


typedef struct 
{   
	UINT  StructSize;   
	UINT  ChannelMask; 	
    RSNet_Repeat_t  Sr[5];
    RSNet_Repeat_t  Sc[3];
	RSNet_RouterMacSSIDPSW_t RouterInfo;
	UINT  signalIntensity;
	BYTE  reserve[164];
}RSNet_SoleIpcRepeat_t;

typedef struct 
{     
	UINT  StructSize;     
	BYTE  reser[4];
    BYTE  ssid[32];      
	BYTE  pskValue[32]; 
	BYTE  security[48];  
	BYTE  reserve[80];
}RSNet_RouterRepeat_t;


typedef struct 
{     
	UINT  StructSize;     
    BYTE  ssid[32];      
	BYTE  mac[32];      
	BYTE  security[48];  
	UINT  rssi;         
	BYTE  reserve[80];
}RSNet_SoleRouterRepeat_t;
typedef struct 
{
    int   structsize;
	UINT RuleCnt;				 

	BYTE RuleAddr[16][16];		 
	BYTE RuleMode[16];			 
	BYTE FilterEnable;			 
	BYTE FilterMode;			 
	BYTE reversed[22];
}RSNet_NetFilter_t;
typedef struct 
{
	int   structsize;
	char  ReportIpAddr1[64];    
    char  ReportIpAddr2[64];    
    UINT Port1;                
    UINT Port2;                
    UINT ReportTypeMask;         
    UINT ReportType;           
    BYTE  ReportPeriod;         
    char  EnableReport;         
    BYTE  reserve[10];
}RSNet_ALTEReport_t;
typedef struct 
{
	UINT StructSize; 			
	BYTE Reserve1[4];			
	DateTime time; 				
	unsigned long long LanguageMask;		
	unsigned long long AreaMask;			
	BYTE selLanguage;			
	BYTE selArea;               
    BYTE TimeMode;				
	BYTE TimeDisplayMode;       
	BYTE DateMode;				
    BYTE TimeZone;				
	BYTE Frequency;             
	BYTE NetworkTimeCheck;		
	BYTE Reserve2[16];
	BYTE cityName[128];
}RSNet_WizardInfo_t;


 
typedef struct 
{
	UINT	StructSize; 			
	UINT	server_port;		
	BYTE	server_ip[32];   
    BYTE	server_id[64];
    BYTE	device_id[64];
    BYTE	channel_nvr_id[64][64];
    BYTE	pwd[32];
    BYTE 	alarm_id[32];
    BYTE    enableflag;     // 1:Enable , 0:Disable
    BYTE    transprotocol;  // 1:UDP , 0:TCP
    UINT    local_port;
    BYTE    reserved2[10];
}RSNet_GB28181Param_t;
typedef struct _solealarmlinkageptz_t{
	UINT StructSize;
	UINT chanmask;
	BYTE ChnSwitch;
	BYTE MotionLinkage;
	BYTE IOLinkage;
	BYTE PIRLinkage;
	BYTE IntelliLinkage;
	BYTE  reserve[3];
	BYTE AlarmLinkagePtzChn[32];
	BYTE LinkagePtzPointIndex[32];
	BYTE AlarmLinkPtzEnable[32];
}RSNet_SoleAlarmLinkagePtz_t;

typedef struct _alarmlinkageptz_t{
	UINT StructSize;
	BYTE reserve[4];
	BYTE ChnCruiseTime[256][256];
}RSNet_AlarmLinkagePtz_t;
typedef struct  {
	unsigned short x;
	unsigned short y;
} RSNet_POINT_t;
typedef struct {
	UINT StructSize; 
	UINT ChannelMask; 	

	 
	BYTE Sensitivity;
	 
	BYTE ChnSwitch;
	 
	BYTE SendEmail;
	 
	BYTE BuzzerMooTime;
	 
	UINT RecordChannel;
	 
	BYTE RecordDelayTime;
	 
	BYTE Record;
	 
	BYTE ShowMessage;
	 
	BYTE FullScreen;
	 
	BYTE RegionSetting[32];	 
	 
	BYTE MbRow;
	 
	BYTE MbCol;
	 
	BYTE AlarmOut;
	 
	BYTE AlarmOutTime;
	BYTE AlarmOutManager[MAX_ALARMOUT_NUM];
	 
    
    union {
        struct {
            BYTE RegionSetting3531[200];   
        }BlockRegion;
        struct
        {
            BYTE MotionNum[4];   
            RSNet_Rect_t Rect[4];
            BYTE Sensitivities[4];  
            UINT  RectMaxNum;    /*motion max rect num 2016.10.19 add*/
        }RectRegion;
    };

    BYTE FtpPicLink;			 
	BYTE PushSwitch;     
	BYTE WirelessAlarmSensor;  
	BYTE LlluminationRing;  
	BYTE AudioAlert;  
	BYTE AudioSelect;  
	BYTE AlarmDurationTime;/*0: 10s , 1: 30s, 2: 60s*/
	BYTE CloudNotify;  
	BYTE PIRFlag;
	BYTE SensitivityMode;
	BYTE PIRTestEnable;	
	BYTE LightLinkage; 
	BYTE LoudSpeaker; 
    BYTE FtpVideoLink;          
	BYTE CloudPicUpload;  
	BYTE CloudVideoUpload;
	BYTE sendToFTP; 
	BYTE Snapshot;			    	
    BYTE Reservel[22];
	UINT RecordChannel_EX[8];
	/* bit :3        3     ,              
	32*8= 256          */
	BYTE AlarmOutManagerEx[3][32];
	RSNet_POINT_t DetectArea[8];   
}RSNet_SolePirMotionSet_t;



typedef enum 
{
	JD_VAC_TYPE_OBJECT_ABANDONED_DETECTION = 0, 
	JD_VAC_TYPE_OBJECT_REMOVED_DETECTION = 1, 
	JD_VAC_TYPE_TRIPWIRE_DETECTION = 2, 
	JD_VAC_TYPE_INTRUSION_DETECTION = 3, 
	JD_VAC_TYPE_RETROGRADE_DETECTION = 4, 
	JD_VAC_TYPE_LOITERING_DETECTION = 5, 
	JD_VAC_TYPE_LICENSE_PLATE_RECOGNITION = 6, 
	JD_VAC_TYPE_METER_RECOGNITION = 7, 
	JD_VAC_TYPE_SWITCH_RECOGNITION = 8, 
	JD_VAC_TYPE_BREAKER_RECOGNITION = 9, 
	JD_VAC_TYPE_HELMET_RECOGNITION = 10, 
	JD_VAC_TYPE_SMOKE_FIRE_RECOGNITION = 11, 
	JD_VAC_TYPE_METAL_CORROSION_DETECTION = 12, 
	JD_VAC_TYPE_BIRD_NEST_DETECTION = 13, 
	JD_VAC_TYPE_LEAVE_OFFICE_CHECK = 14, 
	JD_VAC_TYPE_OBJECT_CLASSIFICATION = 15, 
	JD_VAC_TYPE_VIDEO_DIAGNOSIS = 16, 
	JD_VCA_RED_MANTLE_DETECTION = 101 
}JD_VCA_TYPE_ENUM;


typedef struct
{	
	UINT StructSize; 
	UINT ChannelMask; 	
	int left;		
	int top;		
	int width;		
	int height;		
	int begangle;	
	int anglescale;	
	int initv;		
	int valuescale;	
	char Enable;
	char reserve[7];
}RSNet_SoleJDVCAMeterRecongitionConfig_t;
 typedef struct
{
	int x;
	int y;
}JD_VCA_Point;

#define MAX_VCA_POINTS  16		


typedef struct
{
	UINT StructSize; 
	UINT ChannelMask; 	
	int totalPoints;						
	JD_VCA_Point points[MAX_VCA_POINTS]; 	
	float imgResizeFactor;					
	float minPersonConf;					
	int skipFrameNum;						
	int bgsUpdataFactor;					
	int BBSInRoiThr;						
	int fgInRoiThr;							
	int fgPesBBThr;							
	float minOverlapRatio;					
	float pesRectRatio;						
	float pesRectMaxRatio;					
	float footRectRatioFrom;				
	float footRectRatioTo;					
	char Enable;
	char reserve[11];
}RSNet_SoleJDVCAIntrusionDetectionConfig_t;
 typedef struct
{
	UINT StructSize; 
	UINT ChannelMask; 	
	float fImgResizeFactor;			
	float minCircleConf;			
	float filterSeconds;			
	int minFilterSize;				
	int nSkipFrames;				
	float bgsUpdateSecondsSlow;		
	float bgsUpdateSecondsFast;		
	float fDetectRatioFixed;		
	float fDetectRatioLosted;		
	float fDetectRatioOcclusion;	
	float fDetectRatioNonOcclusion;	
	float vanishKeepSeconds;		
	float toFixKeepSeconds;			
	float occlusionKeepSeconds;		
	float toMonitorWaitSeconds;		
	float reinitWaitSeconds;		
	char Enable;
	char reserve[7];
}RSNet_SoleJDVCARedMantleDetectionConfig_t;


typedef struct 
{	
	UINT StructSize; 
	UINT ChannelMask; 	
	char carNum[32]; 
	char gpsInfo[32]; 
	char speed[16];
	
	float carSpeed;		
	double latitude; 	
	double longitude;	
	char NS;			
	char EW;			
	BYTE ShowCarNumFlag;		 
	BYTE ShowGPSFlag;			 
	BYTE ShowSpeedFlag;			 
    BYTE reserved[39];
}RSNet_SolePreviewInfo_t;

typedef struct{
	UINT structsize;
	UINT code;
	BYTE reserve[8];
}RSNet_AlarmState_t;

typedef struct  
{
	UINT StructSize; 
	BYTE reserved[6];
	BYTE intellect;
	BYTE hddPush;
	UINT hddPushSub; 
	UINT resv[15];
	int motionAlarm[8];
	int pirAlarm[8];
	int videoLoss[8];
	int ioAlarm[8];
	int lowPower[8];
	int smartAlarm[8];
	int personAlarm[8];
	int reser[10][8];
}RSNet_Push_Subscrip;


typedef enum SIA_ImageType
{
	RSNet_SIA_ImageType_YUV420sp=1,
	RSNet_SIA_ImageType_YUV420p,
	RSNet_SIA_ImageType_YUV420p_Y,
	RSNet_SIA_ImageType_RGB,
	RSNet_SIA_ImageType_BMP,
	RSNet_SIA_ImageType_JPG,
	RSNet_SIA_ImageType_PNG,
	RSNet_SIA_ImageType_GIF
}RSNet_SIA_ImageType_e;
typedef struct _sia_int_param_t_
{
	UINT 	StructSize;
	UINT 	ChannelMask;
	UINT  	faceSensitivity;			 
	UINT	faceQualityEnhancement;		 
	UINT	picQuality ;			 
	UINT 	ploy; 
	UINT	bigSourceImageWidth; 
	UINT 	bigSourceImageHeight; 
	UINT 	smallSourceImageWidth; 
	UINT 	smallSourceImageHeight; 
	UINT 	sceneNumber; 
	UINT 	minFaceWidth; 
	UINT 	maxFaceWidth;  
	UINT 	minFaceHeight; 
	UINT 	maxFaceHeight; 
	UINT 	isSendFullImage; 
	UINT 	isPreviewFaceInfo; 
	RSNet_SIA_ImageType_e faceImageType; 
	RSNet_SIA_ImageType_e fullImageType; 
	RSNet_SIA_ImageType_e  bigSourceImageType; 
	RSNet_SIA_ImageType_e  smallSourceImageType; 
	BYTE  	SiaIntSwitch;          	 
	BYTE	reserve[11];
}RSNet_SoleSiaIntParam_t;
#define MAX_IO_INPUT_NUM 16
typedef struct _ioalarmmanage_
{
	UINT Structsize;
    UINT DispatchedFlag;    
	UINT DispatchedDelayTime;   
	BYTE  reserve[4];
	BYTE  ChangeDispatched[MAX_IO_INPUT_NUM];  
    BYTE  SensorName[MAX_IO_INPUT_NUM][64];   
}RSNet_IOAlarmManage_t;

typedef struct
{
	UINT Structsize;
	BYTE  Ieee8021xSwitch;
	BYTE  reserve[31];
	UINT EapolVersion;
	BYTE  EapId[32];
	BYTE  Password[32];
}RSNet_Ieee8021xParam_t;

typedef enum
{
	CA_Certificates = 0,
	Client_Certificates,
	Private_Key,
	HTTPs_Certificate,
	HTTps_Key
}RSNet_Certificates_e;

typedef struct
{
	UINT Structsize;
	RSNet_Certificates_e Certype;
	BYTE Cerbuf[5*1024];
	UINT CerLen;
	BYTE reserve [12];
}RSNet_CertificatesParam_t;

typedef struct
{
	UINT Structsize;
	BYTE reserve[12];
	BYTE EndPoint[64];  // iot endPoint
	BYTE CertPem[1024 * 4]; //  cert pem
	BYTE PrivateKey[1024 * 4]; // private key
	BYTE ThingName[32];       // thing name
}RSNet_iot_cert_t;

typedef struct
{
	UINT Structsize;
	UINT channelmask;
	BYTE curtime;
	BYTE rectimecout;	
	BYTE cursolu;
	BYTE soluCount;
	BYTE reserve1[4];
	UINT recortime[10];
	WORD solution[2][10]; 
	BYTE ChName[128];
	BYTE enAudio;
	BYTE enWhiteLight;
	BYTE enSiren;
	BYTE enLowBatteryEmail;
	BYTE reserve[1020];
}RSNet_SoleChannel_t;

typedef struct
{
	UINT Structsize;
	BYTE reserve[4];
	BYTE Devname[128];
	BYTE reserve1[1024];
}RSNet_Device_t;

typedef struct
{
	UINT Structsize;
	UINT HttpsType;   
	BYTE  HttpsSwitch;
	BYTE  reserve[3];
	UINT  HttpsPort;
}RSNet_HttpsParam_t;

typedef struct 
{
	UINT StructSize;
	BYTE reserve[4];
	ULONGLONG TotalBandWidth;
	ULONGLONG UsedBandWidth;
}RSNetNew_Streamset_t;

typedef struct
{
	BYTE Authentication;  
	CHAR EncryptedType;    
	BYTE reserve[6];
	CHAR Username[16];
	CHAR AuthenticationPassword[16];
	CHAR EncryptedPassword[16];
}EncryptionParam_t;

typedef struct
{
	UINT  StructSize;
	UINT  SnmpPort;/*snmp port ;The default value is 161*/
	UINT  Trapport;
    BYTE  snmpEnable; /*0:disable  1:enable*/
    BYTE  reserve[68];
	BYTE  SnmpVersions; 
	BYTE  SecurityLevel;  /*0:NoAuth,NoPriv 1:Auth,NoPriv 2:Auth,Priv */
	BYTE  Mac[6];
	CHAR  readcommunity[16];		 
	CHAR  writecommunity[16];	  
	BYTE  TrapIPAddr[32]; 	   
	BYTE  IpcIp[32];
	EncryptionParam_t Authentication[2];  
}RSNet_Snmp_t;


typedef struct
{
	UINT StructSize;
	UINT ChannelMask;
	UINT delaycount; 
	UINT misscount;	
	UINT rminsize_w; 
	UINT rminsize_h; 
	UINT rmaxsize_w; 
	UINT rmaxsize_h;	
	UINT pminsize;   
	UINT pmaxsize;	
	UINT cropused;	
	UINT tframeNum;       
	RSNet_Rect_t croproi;	
	BYTE HGIntSwitch;
	BYTE Reservel[7];

	UINT SnapShotMode;
	UINT SnapShotFrame[2];
	UINT SavePic;
	BYTE Reservel1[128];
}RSNet_SoleHGIntParam_t;


typedef struct
{
	UINT StructSize;
	UINT reserver;

	BYTE token[256];
	BYTE reserver1[512];
}RSNet_DorpBoxParam_t;
typedef struct
{
	UINT StructSize;
	BYTE  HttpsEnable;
	BYTE  FileType;
	BYTE  FileExist;
	BYTE  reserve[9];
	UINT FileSize[10];
	BYTE  Filebuff[10 * 1024];
}RSNet_HttpsFileParam_t;

typedef struct {
	UINT  StructSize; 	
	UINT  ChannelMask; 	
	BYTE  BrightTime;	
	BYTE  FloodLightMode;	
	BYTE  FloodLightValue;	
	BYTE  FloodLightSwitch;	
	BYTE  StrobeFrequency;	
	BYTE  MbRow;
	BYTE  MbCol;
	BYTE Sensitivity;        
	BYTE  TimeSchedule[8][48];	
	union {
		struct {
			BYTE RegionSetting3531[200];
		}BlockRegion;
		struct
		{
			BYTE MotionNum[4];
			RSNet_Rect_t Rect[4];
			BYTE Sensitivities[4];
			UINT  RectMaxNum;
		}RectRegion;
	};
	BYTE AlarmOutTime;       
	BYTE RecordDelayTime;    
	BYTE EmailLink;			 
	BYTE RecordSwitch;		/*Record  switch*/
	BYTE AlarmOut;			 
	BYTE SensitivityExNight;
	BYTE loudAlarmLink;
	BYTE SirenSwitch;
	BYTE SirenValue;
	BYTE SirenTime;
	BYTE DualTalkVolume; 
	
	BYTE ColorImageCtrl;
	
	BYTE SirenType;
	BYTE PageBit;            
							 
							 
	BYTE WirelessLightMode;
	BYTE RedBlueLightSwitch;
	BYTE RedBlueLightTime;
    BYTE HideBit;            
	BYTE reserved[6];
}RSNet_SoleFloodLightSet_t;

typedef struct {
	UINT StructSize;
	UINT ChannelMask;
	ULONGLONG DevTypeULL;
	UINT httpPort;
	UINT mediaPort;
	UINT Protocol;  
	BYTE Version;
	BYTE netMode;
	BYTE res[30];
	BYTE DevType[64]; 
	BYTE Manufacturer[64]; 
	BYTE DevVersion[64]; 
	BYTE oldIPAddr[64];
	BYTE ipaddr[64];
	BYTE submask[64];
	BYTE gateway[64];
	BYTE macaddr[64];
	BYTE dns1[64];
	BYTE dns2[64];
	BYTE UserName[32];
	BYTE Password[32];
	BYTE Ipv6Addr[64];
    CHAR isActiveSign;   
    CHAR MultiDevid[64];   
    bool isModifyDHCP;
    bool isModifyIP;
    bool isModifyPort;
}RSNet_SoleIPCNetInfo_t;

typedef struct
{
	UINT	    StructSize;
	UINT        ChannelMask; 	

	BYTE       AudioAlarmSwitch;       
	BYTE       RiseSwitch;       
	BYTE 	   SoundIntensity;		  
	BYTE       RiseSensitivity;        
	BYTE       DeclineSensitivity;        
	BYTE       DeclineSwitch;   

	BYTE       AlarmOut;    
	BYTE       AlarmOutTime;       
	BYTE       RecordSwitch;      /*Record  switch*/
	BYTE       RecordDelayTime;    

	BYTE       EmailLink;          
    BYTE FtpUploadSwitch;    
	BYTE       AudioInputEnable;
	BYTE       BuzzerMooTime;
	BYTE       sendToFTP; 
	BYTE       Snapshot;			    
	BYTE	   TimeSchedule[8][48];	
	UINT       RecordChannel[8];
	BYTE       ShowMessage;       
	BYTE       FullScreen;        
    BYTE AlarmOutManager[MAX_ALARMOUT_NUM];
    BYTE res;
    BYTE FtpVideoLink;	 
    BYTE CloudPicUpload;  
    BYTE CloudVideoUpload;
	/* bit :3        3     ,              
	32*8= 256          */
	BYTE AlarmOutManagerEx[3][32];
    BYTE reserve2[106];
}RSNet_SoleSoundDetectionParam_t;

typedef struct {
	BYTE StratIPAddress[16]; 	 
	BYTE EndIPAddress[16];   	 
	BYTE IPType;                  
	BYTE reserve[7];
}RSNet_NetworkIPAddress_t;
typedef struct {
	UINT StructSize;
	BYTE EnableIPFilter;	 
	BYTE ChooseIPFilter;	 
	BYTE RestrictedType;      	 
	BYTE reserve[1];
	UINT BlacklistCount;      	 
	UINT WhitelistCount;      	 
	RSNet_NetworkIPAddress_t Blacklist[64];   
	RSNet_NetworkIPAddress_t Whitelist[64];   
}RSNet_NetworkIPFilter_t;

typedef struct {
    UINT StructSize; 	
    UINT ChannelMask; 	

    BYTE  FtpScHalfHour[8][48];  // 7 days and 48 halfhours
    /* bit 0    ftp  ，bit 1      ，bit 2    ftp  ，
 
 
    //*2018.05.25
    BYTE PageBit;
    BYTE rev[63];
}RSNet_SoleFtpScheduleset_t;


typedef struct {
	UINT StructSize; 	
	UINT ChannelMask; 
	UINT EventScHalfHour[8][48];     // 7days and 48 halfhours
	/*
 
 
	  EventScHalfHour[8]，  ，  ~  : 0~6， 7      
	*/	
	UINT Recovertime;		
	BYTE  CruiseSwhich;      
	BYTE   reserve[11];
}RSNet_SolePTZScheduleSet_t;

typedef struct{
	int    structSize;
	int    channelmask;
    BYTE  EnableFaceIdentify;		 
    BYTE  EnableStrangerAlarm;		 
    BYTE  EnableAppearAlarm;		 
    BYTE  EnableDisappearAlarm;	 
    int   AlarmInterval; 		     
    WORD  DisappearThreshold;       
    BYTE  BuzzerMooTime;  		     
    BYTE  AlarmOutTime;			 			
    BYTE  AlarmOutManager[4];		 
    BYTE  ShowMessage;				 
    BYTE  SendEmail;				 
    BYTE  EnFtpUpload;				 
    BYTE  StrangerAlarmSimilar;     
    BYTE  AppearAlarmSimilar;       
    BYTE  reserve[11];
}RSNet_FaceIdentify_t;

typedef struct
{
	int StructSize;
	BYTE res[4];
	UINT focus[20][4];
}RSNet_FocusPointSet_t;

typedef struct{
	int StructSize;
	int ID;
	char aws_access_key_id[64];
	char aws_secret_access_key[64];
	char url[64];
	char resever1[24];
}RSNet_AmazonAccountInfo_t;

typedef struct {
	int StructSize;
	char reserve[4];
	char mobile_id[128];//rasharp_gen_uuid
	char end_point[128];
	char cloudplatform[16];
	char device_name[128];
	char enable;
	char reserve1[15];
}RSNet_AmazonPushConfig_t;

#include <map>

struct cldplat_devname
{

	std::string cloudplatform;
	std::string device_name;
};

typedef struct  
{
	std::map<std::string/*endpointarn*/, cldplat_devname> mapEndpointarns;
	std::string url;
	std::string aws_access_key_id;
	std::string  aws_secret_access_key;
}RSNet_AmazonPushInfo_t;
typedef struct   
{
	char mac[36];	// mac address	88-B6-00-46-A3-5A
	DateTime time;
	char alarm[48];
	unsigned int alarmtype;
	unsigned int chn[8];
	unsigned char hddstatus;//
	char hddsn[32];
	char hddmodel[40];
	char channel[512];
}aws_msg_info_t;

typedef struct
{
	UINT  StructSize;
	BYTE  VpnSwitch;
	BYTE  VpnTlsKeySwitch;	
	BYTE  VpnNetDev;	
	BYTE  VpnProtocol; 
	UINT  VpnPort; 	
	BYTE  reserve[4];
	BYTE  VpnServerIP[32];		
	BYTE  VpnUserName[32]; 	
	BYTE  VpnPassword[32]; 
	BYTE  VpnCipher[16];	
	BYTE  VpnAddOptions[256];	
	BYTE  VpnCompLzo;	
	BYTE  reserve1[7];     
}RSNet_OpenVpnParam_t;

typedef struct {
	UINT StructSize; 	
	BYTE type[64];
	BYTE reservel[256];
}RSNet_ClientType_t;

#endif

