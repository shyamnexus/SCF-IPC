/*
 * ===================================================================
 *       Filename:  RSIPCProtocol.h
 *    Description:  IPC HTTP Protocol
 *
 *        Version:  1.0.0
 *        Created:  Monday, Jun 1, 2015 9:34:27 HKT
 *       Revision:  none
 *       Compiler:  gcc
 *
 *         Author:  xu
 *        Version:  1.0.0
 *   Copyright (C), 2007-2099,Raysharp Tech. Co., Ltd.
 *
 * ===================================================================
 */
#ifndef RSIPCPROTOCOL_H
#define RSIPCPROTOCOL_H

#include <http_server_custom/common/commontype.h>

#include <string>
#include <vector>

namespace hl
{
namespace http_server_custom
{
#define WEB_MAX_CHN 96
#define WEB_MAX_HDD 32
#define HTTP_MAX_ROI 8
#define HTTP_MAX_OSD 4       //
#define HTTP_MAX_COVER 4     //
#define WEB_MAX_SSID 5      //SSID Record
#define HTTP_MAX_USER 7      //
#define HTTP_MAX_IPFILTER 16 //


#define WEB_MAX_HDD_NUM     8       /* HDD numbers */
//using namespace std;
	typedef int (*WebReqCBHandler)(char *pMsgData, char status, void *pUserData);

	typedef struct _WebThread_Args_t_
	{
		const char *path;
		WebReqCBHandler WebCBFun;
		void *pUserData;
	}WebThread_Args_t;

	typedef enum _member_type_e_
	{
		Type_Date_e,
		Type_Time_e,
		Type_Net_e,
		Type_Max_e
	}MemberType_e;

	typedef struct
	{
		RS_S32 errorCode;
		RS_U8  reserve[4];
	}Web_ErrorResp;
	typedef struct
	{
		int year;
		int month;//1-12
		int day;//1-31
		int hour;//00-23
		int min;//00-59
		int sec;//0-59
	}Web_DateTime_t;

	typedef struct
	{
		UINT StructSize;
		UINT IndexMask; 
		BYTE ChannelNo;  
		BYTE ParamNum;  
		BYTE subtype;   
		BYTE reserved[5];
	}WebParamReq_t; //sizeof(WebParamReq_t) = 16

	 
	typedef struct
	{
		BYTE Version : 2;
		BYTE ExtSize : 6;
		BYTE reserved;   //
		WORD AckFlag;    
		WORD MsgType;    
		WORD MsgSubType; 
		UINT MsgSize;    
		UINT Seq;      
		WebParamReq_t paramReq;
	}WebMsgHead; 

	typedef struct
	{
		unsigned int  MsgSize;  
		unsigned char reserved[4];
	}WebOnvifMsgHead;
   	typedef struct
	{
		int UserKey;    
		int ProcessID;  
	}WebServProcess_t;

	/* Param Sub Type */
	typedef enum _web_param_type_e_
	{
		Web_ServPID_e = 1,  //1   
		Web_Camera_e,       
		Web_Color_e,
		Web_OSD_e,
		Web_LiveGeneral_e,  //5
		Web_VideoCover_e,   
		Web_ROI_e,
		Web_MainStream_e,   
		Web_SubStream_e,
		Web_MobileStream_e, //10
		Web_Audio_e,        
		Web_NetBase_e,
		Web_Net3G_e,        
		Web_NetWifi_e,
		Web_SSID_e,         //15
		Web_DDNS_e,
		Web_Email_e,        
		Web_NetP2P_e,
		Web_RTSP_e,
		Web_FTP_e,          //20
		Web_Platform_e,
		Web_Mobile_e,       
		Web_GB28181_e,
		Web_IOAlarm_e,
		Web_Motion_e,       //25
		Web_PerimLine_e,
		Web_SODAlarm_e,     
		Web_ODAlarm_e,
		Web_GeneralRec_e,
		Web_SmartRec_e,     //30
		Web_Schedule_e,
		Web_TimingSnap_e,   
		Web_SysGeneral_e,
		Web_SysUsers_e,
		Web_NTP_e,          //35
		Web_DST_e,
		Web_CloudStorage_e, 
		Web_DevStorage_e,
		Web_IPFilter_e,
		//Web_FilterdIP_e,    
		Web_FtpUpgrade_e,   //40
		Web_Reboot_e,
		Web_LoadDefault_e,
		Web_ColorDefault_e,
		Web_ImageDefault_e,
		Web_StartEvent_e,   //45
		Web_StopEvent_e,
		Web_UpdatePwd_e,    //47
		Web_UpdatePort_e,
		Web_HttpUpgrade_e,
		Web_DeviceStatus_e,
		Web_PtzCtrl_e,
		Web_DeviceConfig_e,
		Web_ChannelConfig_e,
		Web_UpgradeFW_e,
		Web_MediaFile_e,
		Web_UserInfo_e,
		Web_SetEnv_e,
		Web_RemoteCtrl_e,
		Web_DeviceInfo_e,
		Web_SnapShot_e,
		Web_UserAuthor_e,
		Web_OnvifMsg_e,
		Web_RecordInfo_e,
		Web_AlarmState_e,
		Web_GetAlarmInfo_e,
		Web_Perimeter_e,
		Web_PDAlarm_e,
		Web_FDAlarm_e,
		Web_CCAlarm_e,

		Web_StreamUri_e,
		Web_Import_e,
		Web_Export_e,
		Web_MediaFileNums_e,
		Web_MediaFileInfo_e
	}WebParamType_e;

	/* IPC event type definition */
	typedef enum _web_event_type_e_
	{
		EV_Motion_e = 1,  
		EV_IOAlarm_e,	  
		EV_Videoloss_e,  
		EV_StorAbnormal_e,
        EV_NetAbnormal_e, 
        EV_QRCodeSubscribe_e, 
        EV_AudioAlarm_e,
        EV_ODAlarm_e
	}Web_EventType_e;



	typedef struct _motion_t_
	{
		RS_U32             smart_zones;
		RS_S8              status[16];
   		RS_U16             sensitivityLevel;
   		RS_U8           	  reserve[2];
	}Web_MotionSet_t;

	typedef struct _power_t_
	{
		BOOL	powerConnection;
		RS_U8   batteryStatus;
	}Web_Power_t;

	typedef struct _web_channels_t_
	{
		RS_S8       	 substream_channel[64];
		RS_S8            audio_switch[8];
		RS_S8       	 camera_type[32];
		RS_S8       	 channel_id[32];
		RS_S8       	 channel_name[32];
		RS_S8       	 ir_status[8];
		RS_S8			 mainstream_channel[32];
		RS_S8      	     mainstream_resolution[16];
		RS_S8      	 	 substream_resolution[16];
		RS_U32            signalLevel;
		Web_MotionSet_t  motion_settings;
		RS_U32       	 mainstream_fps;
		RS_U32      	 substream_fps;
		//RS_S32		 subscription_mode;
		RS_S32           plan_mode;
		RS_U16           sensitivity_level;
		BOOL        	 activeConnection;
		BOOL			 smart_zones;
		RS_S32           privacy_mode;
		RS_S8            camFwVer[32];
		Web_Power_t      cam_power;
		RS_U32           recording_status;
	}Web_Channels;

	typedef struct firmware_t_
	{
		RS_S8       	 firmwreVersionCurrent[16];
		RS_S8       	 firmwreVersionNew[16];
		RS_U8        	 firmwareUpgrade;
		RS_U8            reserve[7];
	}Firmware_Info;

	typedef struct HD0_t_
	{
		RS_U32        	free;
		RS_U32          size;
		BOOL            status;
		RS_U8           reserve[7];

}HDD_Info;

	typedef struct Cloud_t_
	{
		RS_U32        	free;
		RS_U32          size;
		BOOL            status;
		RS_U8           reserve[7];
	}Cloud_Info;


	typedef struct hardDisks_t_
	{
		HDD_Info   hd0[WEB_MAX_HDD_NUM];
		HDD_Info   sd0;
		HDD_Info   usb0;
		Cloud_Info cloud;
	}hardDisks_Info;

	typedef struct time_t_
	{
		RS_S8       	timeStamp[32];
		RS_S8       	timeZone[32];
	}Time_Info;

	/* Device param */
	typedef struct _web_device_t_
	{
		RS_S8            agentVer[32];
		Web_Channels     channels[32];    
		RS_S8			 chipset[32];
		RS_S8      	 	 connectMode[16]; 
		RS_S8       	 ddnsHostname[32];
		RS_S8       	 deviceID[32];    
		RS_S8        	 deviceIP[16];  
		RS_S8            deviceModel[16]; 
		RS_S8       	 deviceName[32];  
		RS_S8       	 deviceType[32]; 
		RS_S8       	 environment[32];
		RS_U32     	     connectUsers;   
		RS_U32       	 factoryDefaults;
		Firmware_Info 	 firmware;
		RS_S8        	 gatewayAddr[16];
		hardDisks_Info   hardDisks;    
		RS_S8       	 hostName[32];    
		RS_S8         	 httpPort[16];    
		RS_S8       	 macAddress[32]; 
		RS_S8       	 p2pHostname[64]; 
		RS_S8        	 p2pStatus[64]; 
		RS_S8         	 rtspPort[16];   
		Time_Info    	 time;
		RS_S8       	 upTime[16];
		RS_U32       	 lastUpgradeError;
		RS_U32           ChannelNumbers;
		RS_S32        	 formatStatus;
		RS_U16           HDDNumbers;     
		RS_U8            reserve[2];
		RS_S8            rxDongle[32];
		RS_S8            rxDongleFwVer[32];
		RS_U32           wakeUpPeriod;
		RS_S8            apiVersion[16];
	}Web_DeviceStatus_t;


	/* Ptz Param*/

	typedef struct _web_Lorexptzctrl_t_
	{
		RS_S8  action[8];//"start"/"stop"
		RS_S8  name[16];//"zoomIn"/"zoomout"/"move"
		RS_S8  direction[16];//"left"/"right"/"up"/"down"... 
		RS_U32 channelId;
		RS_U8  speed;//1-8 (1 slow, 8 fast)
		RS_U8  reserve[3];
	}Web_LorexPtzCtrl_t;


	typedef struct _web_ptzctrl_t_
	{
		RS_S8  action[8];//"start"/"stop"
		RS_S8  name[16];//"zoomIn"/"zoomout"/"move"
		RS_S8  direction[16];//"left"/"right"/"up"/"down"... 
		RS_U32 channelId;
		RS_U8  speed;//1-8 (1 slow, 8 fast)
		RS_U8  reserve1[3];
		RS_U32 cmd;
		RS_U32 protocol;//PELCOL_D: 0 / PELCOL_P: 1 / COAX1: 3 / COAX2:4
		RS_U8  constancyflag;
		RS_U32 PointDuration;
		RS_U8 Point;	
	}Web_PtzCtrl_t;



	/* DeviceConfig Param*/
	typedef struct _web_dictionaryTime_t_
	{
		RS_S32    year;
		RS_S32    month;
		RS_S32    day;
		RS_S32    hour;
		RS_S32    minute;
		RS_S32    second;
		RS_S32 	  week;
		RS_U8  	  reserve[4];
	}Web_dictionaryTime_t;

	typedef struct _web_dst_t_
	{
	   Web_dictionaryTime_t start_dictionary;
	   Web_dictionaryTime_t end_dictionary;
	   RS_U32 timeOffset;
	   BOOL enabled;
	   RS_U8  reserve[3];
	}web_dst_t;

	/* DeviceConfig Param*/
	typedef struct _web_deviceconfig_t_
	{
		RS_S8 deviceName[32];
		//BOOL  netAbort; // device became offline
		RS_S8  storageNotExist;//no HDD
		RS_S8  storageFailure;// Problem with the hdd
		RS_U8  reserve[2];
		RS_U32 wakeUpPeriod;
		RS_S8  mainstream_resolution[16];
		RS_S8  substream_resolution[16];
   		web_dst_t dst;
	}Web_DeviceConfig_t;


	/* ChannelConfig Param*/
	typedef struct _web_channelconfig_t_
	{
		RS_S8   channelName[32];
		RS_U32  channelId;
		RS_S8   videoLossEnabled;
		RS_S8   motionDetectEnabled;//notify about motion event
		RS_S8   maskingEnbled;
		RS_S8   outOfFoucs;//camera out 
		RS_S8   audioInEnabled; 
		RS_U8   reserve[3];
		RS_S8   mainstream_resolution[16];
		RS_S8   substream_resolution[16];
		RS_U32  wakeUpPeriod;// only wifi free
   		RS_U32  sensitivityLevel; //1-5
	}Web_ChannelConfig_t;


	typedef struct _lorex_ChannelConfig_t_
	{
		Web_ChannelConfig_t channelConfig[32];
		RS_U32              channelNums;              
	}Lorex_ChannelConfig_t;


	/* MediaFile request param */
	typedef struct _web_mediaFileReq_t_
	{
		RS_U32  channel;
		RS_U32  count;
		RS_S8   startTime[32];//"2015-11-24T00:00:00Z"
		RS_S8   endTime[32];  //"2015-11-24T23:13:19Z"
		RS_S8   subType[8];
		RS_S8   eventType[2][8]; //["motion","manual"]
		RS_S8   fileType[2][8];  //["timing","event"]
		RS_U32  requestIndex;
		RS_U8   reserve[4];
	}Web_MediaFileReq;


	/* MediaFile response param */
	typedef struct
	{
		RS_U32  channel;
		RS_U32  startTime;//UTC
		RS_U32  endTime;
		RS_U32  lengthSeconds;
		RS_S8   eventType[16];
		RS_S8   fileType[16];
		RS_S8   id[64];
		RS_S8   thumbnailUrl[128];/*action/getPicture/ch01/0/0/2015-11-24T00:00:00/2015-11-24T01:00:00*/
	}Web_FileListBody;

	typedef struct
	{
		RS_S8  result[64];
		RS_S32 error;
		RS_U8  reserve[4];
	}Web_FileListHead;

	typedef struct _web_mediaFileResp_t_
	{
		Web_FileListBody recordInfo[1024];
		//web_FileListHead header;
		RS_U32           recordNums;

	}Web_MediaFileResp;

	/* MediaEventFile request param */
	typedef struct _web_MediaFileNumsReq_t_
	{
		RS_S8   startTime[32];//"2015-11-24T00:00:00Z"
		RS_S8   endTime[32];  //"2015-11-24T23:13:19Z"
		RS_U32  channel_mask;
		RS_U8   reserve[4];
	}Web_MediaFileNumsReq;

	/* MediaEventFile response param */

	typedef struct 
	{
		RS_U32  channel;
		RS_U32  eventNums;
	}Web_ChannelInfo;

	typedef struct 
	{
		Web_ChannelInfo  channelInfo[32];
		RS_U32           date;
		RS_U32           channelNums;
	}Web_RecordNums;

	typedef struct
	{
		Web_RecordNums        recordInfo[31];    
		RS_U32                days;  
	}Web_MediaFileNumsResp;


	/* ChannelSetting Param*/
	typedef struct _web_channelsetting_t_
	{
		RS_U32 channel;
		BOOL   channelItem; //start up/cancel the push notification of channel
		RS_U8  reserve[3];

	}Web_ChannelSetting_t;

	typedef struct _lorex_Channelsetting_t_
	{
		Web_ChannelSetting_t channelSetting[32];
		RS_U32               channelNum; 
		RS_U8                reserve[4];
	}Lorex_ChannelSetting_t;


	/*UserManager Param */
	typedef struct
	{ 
		RS_S8 UserName[32];
		RS_S8 OldPasswd[40];
		RS_S8 NewPasswd[40];
	}Web_UserInfoReq;



	typedef struct _web_userInfo_t_
	{
		RS_S8   AuthorList[128][24];
		RS_S8   Group[32];
		RS_S8   Memo[32];
		RS_S8   UserName[32];
		RS_S8   PasswdModifyTime[32];//"2015:08:20-09:17:07"
		RS_S8   MacOnly[16];
		RS_S8   Passwd[40];
		RS_S8   Type[16];
		RS_S32  MaxMonitorChannels;
		RS_U16  Id;
		BOOL    Reserved;
		BOOL    Sharable;
	}Web_UserInfoResp;

	/*Priv Param */
	typedef struct
	{ 
		BOOL 	enabled;
		BOOL   	survive_reboot;
		RS_U8  	reserve[6];
	}Web_PrivSettings;



	/* SetEnv param */
	/*typedef struct
	  {
	  RS_S8   environment[32];
	  }Web_SetEnvReq;*/

	/* RemoteCtrl param */
	typedef struct
	{
		RS_S8   action[32];
		RS_S8   channel_mask[8];
	}Web_RemoteCtrlReq;


	/* DeviceInfo param*/

	typedef struct 
	{
		RS_S8       	 channel_name[36];
		RS_U32       	 mainstream_fps;
		RS_U32       	 mainstream_kbps;
		RS_U32      	 substream_fps;
		RS_U32      	 substream_kbps;
		RS_U16      	 mainstream_width;
		RS_U16           mainstream_height;
		RS_U16      	 substream_width;
		RS_U16           substream_height;
		BOOL        	 active_connection;
		BOOL             audio_switch;
		BOOL		     motion_status;
		BOOL		     videoloss;
		BOOL			 record_status;
		BOOL			 IO_status;
		RS_U8  			 reserve[2];
		RS_S8            terminal_mac[24];
		RS_S8            MainStreamURL[64];
		RS_S8            SubStreamURL[64];
		RS_S8            MobileStreamURL[64];
		RS_U32           channel;
	}Web_ChannelInfo_t;

	typedef struct
	{
		RS_S8  id;
		RS_S8  active;
		RS_S8  status;
		RS_S8  Reserved;
		RS_U32 TotalSize;/*MByte*/
		RS_U32 FreeSize;
		RS_U64 FreeTime;/*second*/
		RS_U32 GroupNr;
		RS_S8  model[40];
		RS_S8  fw_rev[8];
		RS_S8  serial_no[20];
		RS_S8  hddtype;
		RS_S8  reserve[3];
	}Web_HddInfo_t;

	typedef struct
	{
		RS_U32    hddNum;    
		Web_HddInfo_t hddInfo[32];

	}Web_HddInfoParam_t;


	typedef struct 
	{
		Web_ChannelInfo_t channels[WEB_MAX_CHN];   
		RS_S8      	 	  connectMode[16];
		RS_S8       	  ddnsHostname[32];
		RS_U32       	  deviceID;    
		RS_U32    	      connectUsers;   
		RS_S8        	  deviceIP[16];    
		RS_S8             deviceModel[24]; 
		RS_S8       	  deviceName[36];  
		RS_S8       	  deviceType[24];  
		RS_S8        	  gatewayAddr[16];
		RS_S8       	  hostName[32];    
		RS_S8       	  macAddress[32];  
		RS_S8       	  p2pHostname[32]; 
		Web_HddInfo_t     HddInfo[WEB_MAX_HDD];
		RS_U16         	  httpPort;        
		RS_U16         	  rtspPort;        
		RS_U32            ChannelNumbers;  
		RS_U32            HDDNum;
		BOOL        	  p2pStatus; 
		RS_S8             timeZone[32];
		BOOL              HDDStatus[8];    
		RS_U8  			  reserve[2];
	}Web_DeviceInfo_t;


	typedef struct 
	{
		RS_U32       	  deviceID;    
		RS_S8       	  deviceName[36];  
		RS_S8       	  deviceType[24];  
		RS_S8       	  macAddress[32];  
		RS_S8       	  hardVer[32];  //hardware version
		RS_S8       	  softVer[32];  //software version
		RS_S8       	  IEClientVer[32];  //IE client version
	}Web_OldDeviceInfo_t;

	/*Record Param*/
	typedef struct
	{
		WORD Year; //2011
		BYTE Month; //1 ~ 12
		BYTE Day; //1 ~ 31
		BYTE Hour; //0 ~ 23
		BYTE Minute; //0 ~ 59
		BYTE Second; //0 ~ 59
		BYTE Reserved;
	}DateTime;


	typedef struct 
	{
		RS_S32      s32ChnNO;
		RS_U32      u32Type;
		DateTime 	stStart;
		DateTime 	stEnd;
	}Web_RecordInfoReq_t;

	typedef struct 
	{
		RS_S32      s32ChnNO;
		RS_U32      u32Type;
		RS_U32      u32Size;
		DateTime 	stStart;
		DateTime 	stEnd;
		RS_S8       s8FileName[128];
	}Web_RecordInfoResp_t;

	/*Alarm Param */
	typedef struct
	{ 
	   RS_S8    subScribeIP[16];    
	   RS_U32	port;
	   RS_S8   	name[16]; 
	   RS_U8    chid;
	   BOOL   	bFlag; 
	   RS_U8  	reserve[4];
	   char		customflag; 
	   BOOL		acceptjsonflag;
	   
	}Web_AlarmInfoReq_t;


	/* Authorize Type */
	typedef enum
	{
		Web_BasicAuthor_e = 1,      //basic Authorization
		Web_DigestAuthor_e
	}WebAuthoType_e;

	/*Authorize Param*/
	typedef struct 
	{
		RS_S8  UserName[32];     //userName
		RS_S8  PassWd[40];       //password
		RS_S32 MessageType;      //Request http api:Web_DeviceStatus_e, Web_PtzCtrl_e.....
  		//WebAuthoType_e AuthorType;
  		RS_U8  reserve[4];
	}Web_AuthorParam_t;

	/*import and export Param*/
	typedef struct 
	{
		RS_S8  pathName[64];     //path name
		RS_S8  fileName[32];     //file name
	}Web_ImportAndExport_t;

	/*chmask*/
	typedef struct _web_channel_t_
	{
		unsigned int chmask[8];
	}web_channel_t;

	/* timezone param*/
	typedef struct 
	{
	  	RS_S8  timeZone[32];//TimeZone "America/Toronto"
	  	RS_S8  systemTime[32];//"2015-07-09T12:53:00-00:00"
	  	RS_U8  systemNeedsRebootl;
	  	RS_U8  reserve[7];
	}Web_TimeZoneParam_t;


	/* Camera param */
	typedef struct _web_camera_t_
	{
		RS_U8       IRCutMode;		 /* 0:auto;1:day;2:night;3:*/
		RS_U8       IRCutDelay;		 /* 0~36;unit:s */
		RS_U8       IRCutSensitive;	 /* 0:Hight;1:Midd;2:Low */
		RS_U8       IRFuncType;      
		RS_U8       Mirror;        	
		RS_U8       Flip;            
		RS_U8       Rotate;			
		 
		RS_U8       BackLightMode;   /* 0:disable, 1:enable */
		RS_U8       BackLightLevel;  /* 0:low, 1:middle, 2:high */
		 
		RS_U8       R3dnrMode;       /* 0:disable, 1:auto, 2:manual */
		RS_U8       R3dnrThreshTarget;  /* the thresh value when manual [0,0xff] */
		 
		RS_U8 		DISEnable;		
		 
		RS_U8 		DefogMode;		 /* 0:disable, 1:auto, 2:manual */
		RS_U8		DefogStrength;	 
		 
		RS_U8       DwdrMode;        /* 0:disable, 1:enable */
		RS_U8       DwdrStrength;	
		RS_U8       GainControlMode; /* 0:off, 1:low, 2:middle, 3:high */
		 
		RS_U8       WBMode;          /* 0:auto, 1:manual, 2:indoor */
		RS_U8       Rgain;	        
		RS_U8       Ggain;           
		RS_U8       Bgain;           
		 
		RS_U8       ShutterMode;     /* 0 auto, 1 manual  */
		RS_U8       ShutterSpeed;    
		RS_U8       FlickerCtrl;    
		BOOL		HaveIRIS;		
		RS_U8 		IRISEnable;		/* 0:disable, 1:enable */
		RS_U32      Channel;
		RS_U8 		LEDEnable;		/* 0:disable, 1:enable */
		RS_U8       reserve[5];	
	}Web_Camera_t;

	/* Video Color */
	typedef struct _web_video_color_t_
	{
		RS_U8       Hue;         
		RS_U8       Bright;         
		RS_U8       Contrast;       
		RS_U8       Saturation;    
		RS_U8       Sharpness;	    
		RS_U32      Channel;
		RS_U8       reserve[4];
	}Web_VideoColor_t;

	/* Live OSD */
	typedef struct _web_live_osd_t
	{
		RS_U8 		OSDSwitch;      
		RS_U8		OSDType;        
		RS_U8		Alpha;	        
		RS_S16      PosX;           
		RS_S16      PosY;           
		RS_S32      OsdNo;
		RS_U8       reserve[4];
		RS_S8       Content[64];    
	}Web_LiveOSD_t;
	
	typedef struct _web_live_osds_t
	{
		RS_U8 		OSDSwitch;     
		RS_U8		OSDType;        
		RS_U8		Alpha;	       
		RS_S16      PosX;           
		RS_S16      PosY;         
		RS_S32      OsdNo;
		RS_U8       reserve[4];
		RS_S8       Content[20][64];  
	}Web_LiveOSDS_t;
	typedef struct _web_osd_t
	{
		RS_U32        Channel;
		Web_LiveOSD_t LiveOSD[HTTP_MAX_OSD];
		Web_LiveOSDS_t LiveOSDS[HTTP_MAX_OSD];
		RS_U8       reserve[4];
	}Web_OSD_t;
   	/* Live General */
	typedef struct _web_live_general_t_
	{
		RS_U8 		ShowActionSwitch;
		RS_U8		LiveStreamChoice;
		RS_U8		reserve[6];
	}Web_LiveGeneral_t;

	/* Single Video Cover */
	typedef struct _web_sole_cover_t_
	{
		RS_U8       Enabled;  
		RS_U8		reserve[3];
		RS_S32       CoReg;
		Rect_t		Rect;     
	}Web_SoleCover_t;

	/* Video Cover */
	typedef struct _web_video_cover_t_
	{
		RS_U8 		CoverSwitch;   
		RS_U8		reserve[3];
		RS_U32        Channel;
		Web_SoleCover_t SoleCover[HTTP_MAX_COVER];
	}Web_VideoCover_t;

	/* Stream ROI */
	typedef struct _web_stream_roi_t_
	{
		RS_U8 		RoiIndex;	
		RS_U8		RoiSwitch;		
		RS_U8		IsAbsQp;		
		RS_U8		ROILevel;		
		RS_U8 		ROIBgFrameRate; 
		RS_S32      RoiNo;
		RS_U8		reserve[4];
		Rect_t		Rect;		
	}Web_Roi_t;

	typedef struct _web_roi_t_
	{
		RS_U32        Channel;
		RS_U32        StreamType;
		Web_Roi_t     RoiParam[HTTP_MAX_ROI];
	}Web_ROI_t;


	/* Main Stream */
	typedef struct _web_stream_main_t_
	{
		RS_U8		VideoType;		
		RS_U8       BitrateType;    
		RS_U8		BitrateMode;    
		RS_U8       Fps;            /*1~25(PAL), 1~30(NTSC)*/
		RS_U32     	CustomBitrate; 
		RS_U8      	Bitrate;         
		RS_U8       Resolution;     /*300W/1080P/960P/720P*/
		RS_U8       VideoQuality;   
		RS_U8       IFrameInterval; 
		RS_U8       LoadBalancing;  
		RS_U8       AudioSwitch;   
		//RS_U8       Audiotype;      /*0:G711A,1:G711U,2:ADPCM,3:G726_16K,4:G726_24K,5:G726_32K,6:G726_40K*/	
		//RS_U8       AudioBitRate;  
		RS_U8       ProfileLevel;   
		RS_U32      Channel;
		RS_U8       reserve[4];
		//Web_Roi_t	RoiParam[8];	
	}Web_MainStream_t;

	/* Sub Stream */
	typedef struct _web_stream_sub_t_
	{
		RS_U8		VideoType;		
		RS_U8       BitrateType;    
		RS_U8		BitrateMode;    
		RS_U8       Fps;            /*1~25(PAL), 1~30(NTSC)*/
		RS_U32      CustomBitrate; 
		RS_U8      	Bitrate;        
		RS_U8       Resolution;    
		RS_U8       VideoQuality;   
		RS_U8       IFrameInterval;
		RS_U8       LoadBalancing;  
		RS_U8       AudioSwitch;    
		//RS_U8       Audiotype;      /*0:G711A,1:G711U,2:G726,3:ADPCM*/	
		//RS_U8       AudioBitRate;  
		RS_U8       ProfileLevel;  
		RS_U32      Channel;
		RS_U8       reserve[4];
		//Web_Roi_t	RoiParam[8];	
	}Web_SubStream_t;

	/* Mobile Stream */
	typedef struct _web_stream_mobile_t_
	{
		RS_U8       VideoSwitch;	
		RS_U8		VideoType;		
		RS_U8       BitrateType;  
		RS_U8		BitrateMode;   
		RS_U32      CustomBitrate;
		RS_U8       Fps;            /*1~25(PAL), 1~30(NTSC)*/
		RS_U8      	Bitrate;      
		RS_U8       Resolution;     /*QVGA*/
		RS_U8       VideoQuality;   
		RS_U8       IFrameInterval; 
		RS_U8       LoadBalancing;  
		RS_U8       AudioSwitch;    
		//RS_U8       Audiotype;      /*0:G711A,1:G711U,2:G726,3:ADPCM*/
		//RS_U8       AudioBitRate;   
		RS_U8       ProfileLevel;  
		RS_U8       reserve[4];
		RS_U32      Channel;
		//Web_Roi_t	RoiParam[8];	
	}Web_MobileStream_t;

	/* Audio */
	typedef struct _web_audio_t_
	{
		RS_U8   AudioSwitch;		
		RS_U8   Audiotype;       
		RS_U8   AudioBitRate;   
		RS_U8   MicInVolume;	    
		RS_U8   LineOutVolume;   
		RS_U32  Channel;
		RS_U8   reserve[4];
	}Web_Audio_t;

	/* Audio */
	typedef struct _web_stream_t_
	{
		RS_U32   channel;	
		RS_U8    streamType;   // 0:main stream, 1:sub stream,2:mobile stream
		RS_U8    reserve[3];
		RS_S8    StreamUrl[64];
	}Web_StreamUri_t;


	/* Network General */
	typedef struct _web_net_base_t_
	{
		RS_S8       IPAddr[32];      
		RS_S8       Netmask[4];     
		RS_S8       Gateway[4];       
		RS_S8       Dns1[4];          /*DNS1*/
		RS_S8       Dns2[4];          /*DNS2*/
		RS_S8       PPPOEuser[32];    
		RS_S8       Password[32];      
		RS_S8       NetworkMode;   
		RS_U16      ClientPort;        
		RS_U16      WebPort;          
		RS_U16      MobilePort;        
		RS_U8       UseUPNP;          
		RS_U8       reserve[5];
	}Web_NetBase_t;

	/* Network 3G */
	typedef struct _web_network_3g_t_
	{
		RS_S8		Apn[24];		   
		RS_S8	    DataServer[24];    
		RS_S8		UserName[16];	  
		RS_S8		Password[16];	  
		RS_U8       NetworkType;      /*1 WCDMA, 2 EVD0 3...*/
		RS_U8       reserve[7];
	}Web_Net3G_t;

	/* Wifi SSID */
	typedef struct _web_wifi_ssid_t_
	{
		RS_S8       SSID[32];
		RS_S8       Protocol[16];      
		RS_U8       EncryptType;       
		RS_U8       AuthMode;          
		RS_U8       SignalQuality;     
		RS_U8       Frequency;         
		RS_S8       MacAddr[6];        
		RS_U8       reserve[6];
	}Web_SSID_t;

	/* Network WIFI */
	typedef struct _web_net_wifi_t_
	{
		RS_S8       SSID[32];          
		RS_S8       Pwd[32];           
		RS_S8       Ip[32];           /*IP*/
		RS_U8       Gateway[4];        
		RS_U8       Netmask[4];        
		RS_U8       Dns[4];           /*DNS*/
		RS_U8       EncryptType;	   
		RS_U8       AuthMode;		   
		RS_U8       WifiSwitch;	       
		RS_U8       reserve;
		//Web_SSID_t  SSIDRecord[WEB_MAX_SSID];  
	}Web_NetWifi_t;

	/* Network DDNS */
	typedef struct _web_network_ddns_t_
	{
		RS_S8       HostName[32];      
		RS_S8       ServerAddr[32];    
		RS_S8       UserName[32];      
		RS_S8       Password[32];      
		RS_U32      DDNSUseFlag;       
		RS_U8       DdnsSwitch;        
		RS_U8       UpdateInterval;    
		RS_U8       reserve[2];
	}Web_DDNS_t;

	/* Network Email */
	typedef struct _web_net_email_t_
	{
		RS_S8       SMTP[32];          
		RS_S8       From[32];          
		RS_S8       Password[32];      
		RS_S8       To[3][32];         
		RS_U16      Port;              
		RS_U8       SSLSwitch;         
		RS_U8       EmailSwitch;       
		RS_U16      Intervaltime;      
		RS_U8       reserve[2];
	}Web_Email_t;

	/* Network P2P */
	typedef struct _web_network_P2P_t_
	{
		RS_S8       Uid[32];          /*P2P id*/
		RS_S8       UserName[32];      
		RS_S8       Password[32];      
		RS_U8       P2PState;          
		RS_U8       reserve[7];
	}Web_NetP2P_t;

	/* Network RTSP */
	typedef struct _web_net_rtsp_t_
	{
		RS_S8       RtspUserName[32];  
		RS_S8       RtspPassword[32];  
		RS_U16      RtspPort;          
		RS_U8       CheckFlag;        /*1 true, 0 false*/
		RS_U8       RtspSwitch;       /*1 true, 0 false*/
		RS_U8       RTSPAuthType;     /*rtsp authority type(0:none 1:basic 2:digest)*/
		RS_U8       reserve[3];
	}Web_NetRtsp_t;

	/* Network FTP */
	typedef struct _web_net_ftp_t_
	{
		RS_S8       FtpIpAddr[32];     
		RS_S8       FtpLoginName[32];  
		RS_S8       FtpLoginPwd[32];   
		RS_U32      FtpPort;           
		RS_U8       FtpSwitch;         
		RS_U8       TimeInterval;              
		RS_U8       ReqTypeMask;      /*                                                   ��                                                                        ��                                                      
										0                        2                           3                           */
		RS_U8       RecType;               
		RS_S8 		FilePath[96];
	}Web_NetFtp_t;

	/* Network Platform */
	typedef struct _web_net_platform_t_
	{
		RS_S8       PuID[32];
		RS_S8       IPAddr[32];
		RS_U32      PlatformShowTag;
		RS_U16      PlatformPort;
		RS_U8       PlatformSelect;
		RS_U8       PlatformSwitch;
		RS_U8       MediaConType;   
		RS_U8       reserve[7];
	}Web_Platform_t;

	/* Network Mobile */
	typedef struct _web_net_mobile_t_
	{
		RS_S8       UserName[32];      
		RS_S8       UserPwd[32];       
		RS_S8       IPAddr[32];        
		RS_U8       NetType;           
		RS_U8       reserve[7];
	}Web_NetMobile_t;

	/* Network GB28181 */
	typedef struct _web_net_gb28181_t
	{
		RS_S8       DeviceId[64];
		RS_S8       AlarmId[64];
		RS_S8       SipSrvId[32];
		RS_S8       SipSrvIp[32];
		RS_S8       SipSrvPwd[64];
		RS_U16      SipSrvPort;
		RS_U8       GB28181Switch;
		RS_U8       reserve[5];
	}Web_NetGB28181_t;

	/* IO Alarm */
	typedef struct _web_alarm_io_t_
	{
		RS_U8       IoAlarmSet;         
		RS_U8       AlarmOutTime;       
		RS_U8       RecordDelayTime;    
		RS_S8       AlarmOutManager[4]; 
		RS_U8       EmailLink;          
		RS_U8       RecordSwitch;      /*Record  switch*/
		RS_U8		FtpUploadSwitch;    
		RS_U8		CloudSwitch;        
		RS_U8		PushSwitch;		    
		RS_U32      Channel;
	}Web_IOAlarm_t;

	/* Motion Alarm */
	typedef struct _web_alarm_motion_t_
	{
		RS_U8       MotionSwitch;       
		RS_U8       Sensitivity;        
		RS_S8       RegionSetting[200]; 
		RS_U8       AlarmOutTime;       
		RS_U8       RecordDelayTime;    
		RS_S8       AlarmOutManager[4]; 
		RS_U8       EmailLink;          
		RS_U8       RecordSwitch;      /*Record  switch*/
		RS_U8		FtpUploadSwitch;    
		RS_U8		CloudSwitch;        
		RS_U8		PushSwitch;		    
		RS_U32      Channel;
		RS_U8       reserve[3];
		RS_U8 		BuzzerMooTime;
	}Web_Motion_t;

	  
	/* Perimeter Line */
	typedef struct _web_alarm_perimLine_t_
	{
		RS_U8  		ChnSwitch;           
		RS_U8  		AlarmOutTime;        
		RS_U8  		RecordDelayTime;     
		RS_S8 		AlarmOutManager[4];  
		RS_U8       EmailLink;           
		RS_U8       RecordSwitch;       /*Record  switch*/
		RS_U8		FtpUploadSwitch;     
		RS_U8		CloudSwitch;         
		RS_U8		PushSwitch;		     

		RS_U8  		RuleSwitch;          
		RS_U8  		RuleType;            
		RS_U8  		LineTwoWay;          
		RS_U8 		Scene;				 
		RS_U8		Sensitive;			 
		RS_U8  		reserve[7];
		RS_U32      Channel;
		RS_U32      LineNO;
		Line_t 		RuleLine[32];       /*                                    ?64                                    ,         32               ��                                                               ?1               ��   
										                                                     ?8                                                                                                      ? */									  	
	}Web_PerimLine_t;

	/* Perimeter */ // 2015.11.23
	typedef struct _web_alarm_perimeter_t_
	{
		RS_U8  		ChnSwitch;           
		RS_U8  		AlarmOutTime;        
		RS_U8  		RecordDelayTime;     
		RS_S8 		AlarmOutManager[4];  
		RS_U8       EmailLink;           
		RS_U8       RecordSwitch;       /*Record  switch*/
		RS_U8		FtpUploadSwitch;     
		RS_U8		CloudSwitch;         
		RS_U8		PushSwitch;		     

		RS_U8  		RuleSwitch;          
		RS_U8  		RuleType;            
		RS_U8  		LineTwoWay;          
		RS_U8 		Scene;				 
		RS_U8		Sensitive;			 
		RS_U8  		reserve[7];
		RS_U32      Channel;
		RS_U32      LineNO;
		Line_t 		RuleLine[32];        
	}Web_Perimeter_t;

	/* OSC Alarm */ // 2015.11.23
	typedef struct _web_alarm_osc_t_
	{
		RS_U8  		ChnSwitch;           
		RS_U8  		AlarmOutTime;        
		RS_U8  		RecordDelayTime;     
		RS_S8 		AlarmOutManager[4];  
		RS_U8       EmailLink;           
		RS_U8       RecordSwitch;       /*Record  switch*/
		RS_U8		FtpUploadSwitch;     
		RS_U8		CloudSwitch;         
		RS_U8		PushSwitch;		     
		RS_U8  		RuleSwitch;          
		RS_U8  		RuleType;            
		RS_S8  		RuleRectEnable[4];   
		RS_U8 		Scene;				 
		RS_U8		Sensitive;			 
		RS_U32      Channel;
		RS_U32      RectNo;
		Line_t 		RuleRect[32];		  // 2015.11.23
	}Web_Osc_t;

	// PD FD CC 2016.03.09
	typedef struct _web_alarm_PD_FD_CC_t_
	{
		RS_U8  		ChnSwitch;           
		RS_U8  		AlarmOutTime;        
		RS_U8  		RecordDelayTime;     
		RS_S8 		AlarmOutManager[4];  
		RS_U8       RecordSwitch;       /*Record  switch*/

		RS_U8       EmailLink;           	
		RS_U8		FtpUploadSwitch;     
		RS_U8		CloudSwitch;         
		RS_U8		PushSwitch;		     

		RS_U8  		RuleSwitch;          
		RS_U8  		RuleType;             
		RS_U8 		Scene;				 
		RS_U8		Sensitive;			 
		RS_U32      Channel;
		RS_U32      LineNO;
		Line_t 		RuleLine[32];		   
		RS_S32	RecordChannel;
		RS_U8 	BuzzerMooTime;      	 
		RS_U8 	ShowMessage;		 
		RS_U8 	FullScreen;            	 
		RS_U8 	RuleTypeAdd;
		RS_U8 	DrawLineEnable;		 
		RS_U8 	sendToFTP;		 
		RS_U8 	FtpLink;
		RS_U8 	IVALines; 
		RS_U8 	FtpVideoLink;             
		RS_U8 	SnapInterval;		 
		RS_U8 	CloudPicUpload;
		RS_U8 	CloudVideoUpload;  
		RS_U32 	RecordChannel_EX[8]; 
		RS_U8 AlarmOutManagerEx[3][32];
		RS_U8 SnapModel;			 
		RS_U8 FaceType;			 
		RS_U8 RollRange;			 
		RS_U8 PitchRange;		 
		RS_U8 YawRange;			 
		RS_U8 BlurStage;			 
		WORD MinPixel;          
		RS_U8 RuleKind;         
		RS_U8 SnapNum;			 
		RS_U8 DetectType;		 
		RS_U8 MotionDet;
	}Web_PDFDCC_t;
   	typedef struct _web_alarm_od_t_
	{
		RS_U8       ODSwitch;           
		RS_U8       Sensitivity;        
		RS_U8       AlarmOutTime;       
		RS_U8       RecordDelayTime;    
		RS_S8       AlarmOutManager[4]; 
		RS_U8       EmailLink;          
		RS_U8       RecordSwitch;      /*Record  switch*/
		RS_U8		FtpUploadSwitch;    
		RS_U8		CloudSwitch;        
		RS_U8		PushSwitch;		    
		RS_U32      Channel;
		RS_U8       reserve[4];
	}Web_ODAlarm_t;

	/* General Record */
	typedef struct _web_rec_general_t_
	{
		RS_U8       ChnSwitch;       
		RS_U8		PreRecSwitch;	 
		RS_U8       RecordState;     
		RS_U8       RecordMode;      
		RS_U8       RecStreamMode;   
		RS_U32      Channel;
		RS_U8       reserve[4];
	}Web_RecGeneral_t;

	/* Smart Record */
	typedef struct _web_rec_smart_t_
	{
		RS_U8		SmartType;       
		RS_U8		reserve[3];
		RS_U32      Channel;
	}Web_RecSmart_t;

	/* Record Schedule */
	typedef struct _web_schedule_t_
	{
		RS_U32 Schedule[1][8][48];  
		/*
   
   
   
		   Schedule[MAX_CHN_NUM][8]                        ��               ~                  : 0~6                  7                            
		 */	
		//2016.03.09
		RS_U32 ScheduleExt[1][8][48];  
		/*
   
   
		   ScheduleExt[MAX_CHN_NUM][8]                        ��               ~                  : 0~6                  7                            
		 */	
		RS_U32 EmailScheduleExt[1][8][48]; 
		/*
   
   
		   ScheduleExt[MAX_CHN_NUM][8]                        ��               ~                  : 0~6                  7                            
		 */
		RS_U32 Channel;
		RS_U8  reserve[4];
	}Web_Schedule_t;

	/* Snapshot */
	typedef struct _web_timingsnap_t_
	{
		RS_U8 		SnapSwitch;		 
		RS_U8 		SnapType;		 
		RS_U8		SnapInterval;	 
		RS_U8		SnapQua;		 
		RS_U32      Channel;
	}Web_TimingSnap_t;

	/* System Param */
	typedef struct _web_sys_general_t_
	{
		RS_U32      LangUseFlag;      
		RS_U8       CurrentLang;      
		RS_U8       VideoFormat;      
		RS_U8       DateMode;         
		RS_U8       TimeMode;         
		RS_U8       AutoMaintainSwitch;  
		RS_U8       MaintainPeriod1;  
		RS_U8       MaintainPeriod2;  
		DateTime_t  SysDateTime;      
		RS_U8       Time[4];          
		RS_U8       reserve;
	}Web_SysGeneral_t;

	/* System User(s) */
	typedef struct _web_sys_user_t_
	{
		RS_S8       UserName[32];     
		RS_S8       Password[32];     
		RS_S8       PwdConfirm[32];   

		RS_U32      UserSetRight;     
		RS_U32      PreviewChannel;   
		RS_U32      PlayBackChannel;  
		RS_U32      BackupChannel;    
		RS_U8       UserPlayBack;     
		RS_U8       UserBackup;       
		RS_U8       UserPreview;      

		RS_U8       UserSwitch;       
		RS_U8       PwdSwitch;        
		RS_U8       IsLive;           
		RS_U32      UserNo;
		RS_U8       reserve[4];

	}Web_Users_t;

	/* NTP */
	typedef struct _web_sys_ntp_t_
	{
		RS_U8       NtpSwitch;        
		RS_U8       NtpServer;        
		RS_U16      NtpPort;          
		RS_U16      SyncPeriod;       
		RS_U8       TimeZone;         
		RS_U8       reserve;
	}Web_SysNtp_t;

	/* DST */
	typedef struct _web_sys_dst_t_
	{
		RS_SLONG    StartSecond;      
		RS_SLONG    EndSecond;        
		RS_S8       StartHour[4];     
		RS_S8       EndHour[4];       
		RS_U8       StartDate[4];     
		RS_U8       EndDate[4];       
		RS_U8       StartMonth;       
		RS_U8       EndMonth;         
		RS_U8       StartWeek;        
		RS_U8       EndWeek;          
		RS_U8       StartWeekDay;     
		RS_U8       EndWeekDay;       
		RS_U8       DstSwitch;        
		RS_U8       DstMode;          
		BOOL        HaveDstTime;      
		RS_U8       OffSet;           
		RS_U8       reserve[3];
	}Web_SysDst_t;

	/* CloudStorage */
	typedef struct _web_cloudstorage_t_
	{
		RS_S8 		Key[3][128];       
		RS_S8 		Secret[3][128];    
		RS_S8 		DirName[32];   	   
		RS_S8 		FTPPATH[96];       
		RS_U8 		CloudSwitch;       
		RS_U8 		CloudType;         
		RS_U8 		TimeTrigger;
		RS_S8 		CloudVer[8];	   
		RS_U8 		reserve[5];
		//EmailParam_t CloudEmail;	   
		//FtpParam_t  CloudFtp;          
	}Web_CloudStorage_t;


	/* Device Storage */
	typedef struct _web_device_storage_t_
	{
		RS_U32      Redundancy;         
		RS_U32      OverWritePeriod;        
		RS_U8       OverWriteMode;      
		RS_U8       OverWriteSwitch;    
		RS_U8       reserve[6];
	}Web_DeviceStorage_t;

	/* Filter IP Address */
	typedef struct	_web_filteredip_t_
	{
		RS_S8       IPAddr[32];     

		/*                       IP                                                                                                         IP                               
   
		 **/
		RS_U8       Enabled;
		RS_S8       reserve[3];
		RS_U32      FilterNo;
	}Web_FilteredIP_t;

	/* IP Filter param */
	typedef struct _web_net_ipfilter_t_
	{
		RS_U8       FilterSwitch;
		RS_S8       reserve[7];
		Web_FilteredIP_t FilterAddr[HTTP_MAX_IPFILTER];
	}Web_IPFilter_t;

	/* FTP Upgrade */
	typedef struct _web_ftpupgrade_t_
	{
		RS_S8  		FtpAddr[32];
		RS_S8  		UserName[32];
		RS_S8  		UserPwd[32];
		RS_S8  		FtpPath[64];
		RS_S8  		ProductName[32];
		RS_U16 		FtpPort;
		RS_U8  		Switch;         /*0==false,  1 == true*/
		RS_U8  		FtpUpgradeTips; /*0 == false,  1 == true*/
		RS_U8  		reserve[4];
	}Web_FtpUpgrade_t;

	/* Http Upgrade */
	typedef struct _web_http_upgrade_t_
	{
		RS_U32 	StoreSize;
		RS_U32 	HttpPort;
		RS_S8 	HttpAddr[64];
		RS_S8 	HttpPath[128];
		RS_S8 	resev[8];
	}Web_HttpUpgrade_t;

	/* Load Default */
	typedef struct _web_default_set_t_
	{
		RS_U8   Display_flag;
		RS_U8   Record_flag;
		RS_U8   Network_flag; //0, 1, 2
		RS_U8   Alarm_flag;
		RS_U8   Device_flag;
		RS_U8   System_flag;
		RS_U8   Advance_flag;
		RS_U8   Intelligent_flag;
	}Web_LoadDefault_t;

	/* Push Info */
	typedef struct _web_push_info_t_                                                                            
	{   
		int msg_type;               /* push message type 0-3, default 0(message) */                             
		int device_type;            /* device tpye 1-5, 3->android 4->IOS */                                    
		int push_flag;              /* 1->push  other->not push */                                              
		int push_type;              /* BAIDU_ANDROID, and so on */
		int status;
		unsigned int access_id;     /* baidu: push channeld identification, baidu only                  
									   2902 qq xg: access ID 2903 */  
		std::string device_token;     /*device token */
		std::string channel_id;       /* baidu*/
		std::string api_key;          /* baidu or qq  app apiky */
		std::string secret_key;       /* baidu or qq  app  secretkey */ 
		std::string device_name;
		std::string phone_name;
		std::string phone_type;
	}Web_PushInfo_t; 

	typedef struct  Web_Pair_t_
	{
		int  ch;
		char pairFlag; //0:pair , 1:stopPairing , 2:unpair , 3: pairStatus
		char result;//0:success, 1:inProgress , 2:failed, 3 :non-wirefree/wireless recorder
		char resv[2];
	}Web_Pair_t;

	typedef struct Web_RecordingReq_t_
	{
		RS_S8  action[16];
		RS_S8  type[8];
		RS_S32 ch;
		RS_S8  reserved[4];
	}Web_RecordingReq_t;


	typedef struct Web_RecordingBody_t_
	{
		RS_S8  status[16];
		RS_S32 ch;
		RS_S8  reserved[4];
	}Web_RecordingBody_t;

	typedef struct Web_pic_t_
	{
		RS_S8   thumbnailUrl[128];/*action/getPicture/ch01/0/0/2015-11-24T00:00:00/2015-11-24T01:00:00*/
	}Web_GetPicture_t;

	typedef struct Web_OutputResolution_t_
	{
	    RS_S8 current_resolution[16];
		RS_S8 best_resolution[16];
		BOOL  higher_resolution_supported;
		RS_S8  reserved[7];
	}Web_OutputResolution_t;


	typedef struct Web_CheckTimezone_t_
	{
	    RS_S8 timezoneToCheck[32];
		BOOL  timezoneSupported;
		BOOL  videoSystemWillChange;
		RS_S8  reserved[2];
	}Web_CheckTimezone_t;

	typedef struct _digest_auth_t_
	{            
		char username[32];
		const char *password;
		//char authtype;
		//char reserved[3];
		unsigned int nc; 
		char cnonce[32];
		char realm[64];
		char nonce[64];
		char qop[16];
		char uri[64];
		char response[64];    
	}Digest_Auth_t;
	typedef struct
	{
		std::vector<int> channelmsk;
		Web_DateTime_t startTime;
		Web_DateTime_t endTime;
		unsigned int recordtype;
		char streamtype;
		int  maxList;
	}Web_GetRecordReq_t;
	typedef struct
	{
		int channel;
		Web_DateTime_t startTime;
		Web_DateTime_t endTime;
		char recordType;
		char streamType;
		int  recordSize;
	}Web_RecordList_t;
	typedef struct
	{
		int channel;
		int streamType; //RTSTREAM_TYPE_E
	}Web_preview_t;
	

	typedef struct _web_search_log_t_
	{
	   RS_U8   mainType;
	   Web_DateTime_t  startTime;
	   Web_DateTime_t  endTime;
	   RS_U32  logMax;
	}Web_Search_Log_t;


	typedef struct _web_log_t_
	{
	   RS_U8   mainType;
	   RS_U8   subType;
	   RS_S8   channel;
	   RS_S8   Time[24];
	   RS_S8   logDsp[256];
	}Web_Log_t;

	typedef struct _web_tokeninfo_t_
	{
	   RS_S8   accesstoken[128];
	}Web_TokenInfo_t;

	typedef struct _web_snapinfo_t_
	{	
	   unsigned int snapsize;
       unsigned char streamtype;
	   char snaptime[32];
	}Web_SnapInfo_t;

	typedef struct _web_alarmout_t_
	{
		RS_S8  action[8];//"start"/"stop".. 
		RS_U32 channel;
	}Web_AlarmOut_t;

	typedef struct _web_searchsmartcountreq_t_
	{
		Web_DateTime_t  startTime;
	    Web_DateTime_t  endTime;
		RS_U8   alarmType;
	}Web_SearchSmartCountReq_t;

	typedef struct _web_searchSmartcountresp_t_
	{
		RS_U8   alarmType;
		RS_U32  times;
	}Web_SearchSmartCountResp_t;
	
	
	typedef struct
	{
		std::string paramKey;
		std::string value;
	}ParamPair_t;
}

}
#endif // RSIPCPROTOCOL_H
