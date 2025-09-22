#ifndef __PINTRON_HTTP_SERVER_H__
#define __PINTRON_HTTP_SERVER_H__
#include <string.h>
#include <http_server_custom/common/http_intf.h>
#define PintronMaxNameLen	36
#define PintronMaxChnnNum   32
#define MAX_ALARMOUT_NUM    16
#define MAX_DEVICENAME_LEN  128
#define PT_MAX_MONTH        12

typedef void (*pUpgradeWriteFlashFunc2)(void * pUGAttr,unsigned char percent);

typedef enum _PINTRON_HTTP_ALARM_
{
	Pintron_Http_Motion_Alarm,
	Pintron_Http_IO_Alarm, 
	Pintron_Http_Video_Loss_Alarm, 
	Pintron_Http_IPC_ONLINE, 
	Pintron_Http_IPC_OFFLINE,
	Pintron_Http_IPC_OUTLINE,
	Pintron_Http_Motion_End_Alarm,
	Pintron_Http_IO_End_Alarm,
	Pintron_Http_HDD_Error,
	Pintron_Http_AUDIO_Error,
	Pintron_Http_OD_Error,
	Pintron_Http_PID_Alarm,
	Pintron_Http_PID_End_Alarm,
	Pintron_Http_LCD_Alarm,
	Pintron_Http_LCD_End_Alarm,
	Pintron_Http_SOD_Alarm,
	Pintron_Http_SOD_End_Alarm,
	Pintron_Http_PD_Alarm,
	Pintron_Http_PD_End_Alarm,
	Pintron_Http_FD_Alarm,
	Pintron_Http_FD_End_Alarm,
	Pintron_Http_CC_Alarm,
	Pintron_Http_CC_End_Alarm,
	Pintron_Http_FaceAttr_Alarm,
	Pintron_Http_FaceAttr_End_Alarm
} Pintron_http_alarm_E;

typedef int (*pFPintronHttpAlarmCB)(int iChnn, Pintron_http_alarm_E iAlarmType, void *pvSockFd);

typedef struct _FishEyeIpc2_Cap_t_
{
	unsigned char isFishEye;
	unsigned char isSupportHard_dec;
	unsigned char curShowMode;
	unsigned char curStreamNum;
	unsigned char fishEyeflag;
	unsigned char unused[3];
} FishEyeIpc2_Cap_t;

typedef struct
{
	unsigned int mixZoomPosition;
	unsigned int maxZoomPosition;
	unsigned int mixFocusPosition;
	unsigned int maxFocusPosition;
	unsigned char PTZVersion;
	unsigned char unused[7];
} AutoFocus2_Default_t;

typedef struct _USER2_RIGHT_S_
{
	unsigned int u32UserSetRight;       /* UserSetRight_E */
	unsigned int u32PreviewChannel;         
	unsigned int u32PlayBackChannel;        
	unsigned int u32BackupChannel;          
	unsigned int u32PtzControlChannel;      
	unsigned char  u8UserPreview;            
	unsigned char  u8UserPlayBack;           
	unsigned char  u8UserBackup;             
	unsigned char  u8UserPtzControl;         
	unsigned char  u8MainStream:1;       
	unsigned char  u8SbuStream:1;
	unsigned char  u8MobileStream:1;
	unsigned char  u8UserAlarmSensorControl:1;      
	unsigned char  u8UserRtsp:1;
	unsigned char  u8Reser:3;
	unsigned char  u8Reserved[15];
} USER2_RIGHT_S;

typedef struct _DEVINFO2_S_
{
	unsigned long long u64DevType;                  
	char s8DeviceType[PintronMaxNameLen];     
	char s8DevSwVer[PintronMaxNameLen];       
	char s8DevName[PintronMaxNameLen];        
	char s8MacAddr[PintronMaxNameLen];        
	unsigned int u32DeviceID;  	             
	unsigned int u32TotalFPS_D1;			
						            
	unsigned char u8ChannelNum;                 
	unsigned char u8VideoFormat;                
	unsigned char u8AlarmInNum;                 
	unsigned char u8AlarmOutNum;                

	unsigned char u8AIAnalyzeCap;               
	unsigned char u8AIAnalyzeChannels;          
	unsigned char u8SerialNum;	                 
	unsigned char u8AudioNum;                   

	unsigned char u8ResolutioFrameFix;          
	unsigned char u8PreviewOff;                 
	unsigned char u8VideoCoverNum;              
	unsigned char u8SupportSpot;                

	unsigned char u8SubStreamMin;               
	unsigned char u8SubStreamMax;          
									
	unsigned char u8SubStreamRestrict;
	unsigned char u8RouterShowTag;              

	unsigned int u32PlatFormShowTag;          

	USER2_RIGHT_S stUserRights;       

	unsigned char u8LanShowTag;			      
	unsigned char u8VideoActivateSwitch;     
	unsigned char u8MotionMode;             
    unsigned char u8ResolutionMode;      
                              
    unsigned char WriteFlashFlag;            
	unsigned char u8HidePhonePage;          
	unsigned char u8UpgradeType;
	unsigned char u8ElecLockFlag;            

	unsigned int u32TotalFPS_960;              

	unsigned char u8WifiStatus;             
	unsigned char u8MaxPreviewNum;           
	unsigned char u8RtspPageEnable;          
	unsigned char u8FtpPageFlag;            

	unsigned char c32PasswordFlag;           
	unsigned char u8UrmetDevStatusFlag;     
	unsigned char u8FileSystemFlag;         
	unsigned char u8KguardP2pUidFlag;        

	unsigned char u8MaxUserNum;             
	unsigned char u8EmailFlagSwitch;        
	unsigned char u8EmailScheduleFlag;       
	unsigned char u8PtzHiddenFlag;           

	char s8PlaybackMutex;           
	unsigned char u8_3GFlagSwitch;        
	unsigned char u8_3GFlag;           
	unsigned char u8RecordTypeFlag;       

	unsigned char u8SystemIDCtrl;          
	unsigned char u8FtpPcSendFlag;         
	unsigned char u8CloudeStorageFlag;         
	unsigned char u8AutoMaintenance;

	unsigned char u8CloudSGSerSwitch; 
	unsigned char u8ShieldColoSetFlag;
	unsigned char u8IntelligentAnalysis;
	unsigned char u8RemoteUpgradeMode;

	unsigned char u8CloudeSGType;
	unsigned char u8NewAdapterQTParamFlag;
	unsigned char u8CloudStorageMode;
	unsigned char u8VBRFlag;

	unsigned char u8RemoteFtpUpgradeSupport;
	unsigned char u8MainStreamMutex;
	unsigned char u8PtzSupported;
	unsigned char u8PasswordSwitch;           //First bits for this function, second for password switch

	unsigned char u8NvrFlag;                  //n1104:0,others:1
    unsigned char u8MaintainUserEnabled;      //just in compatible with former version
    unsigned char u8MaxPOENum;                    
    unsigned char u8UiType;                  //ui 1.0, 2.0, 3.0, 3.1
    unsigned int u32ProtocolType;        

    unsigned char u8ChipNum;         
    unsigned char u8MdStreamFlag;   
    unsigned char u8QueryRHMIFlag;   
    unsigned char u8MaxChFps;        
    unsigned short u16MaxTotalFPS;   
    unsigned char u8supportMutiEmail;
    unsigned char u8showVersionFlag; 
    unsigned char u8CompatUpgrade;  
    unsigned char u8honeyNewChName;  
    unsigned char u8pppoeFlag;      
    char s8P2pId[32];      
    unsigned char u8hybirdDVRFlag;   
    unsigned char u8AnalogChNum;     
    unsigned char u8BitrateMode;    
    unsigned char u8FrameAutoFlag;  
    unsigned char u8totalFrameRes;   
    unsigned char u8customProtolFlag;
    unsigned char u8devPlaybackCap;  
    unsigned char u8sgPlatformFlag; 
    unsigned char u8eSATAEnabled;   
    unsigned char u8PushEnabled;     
    unsigned char u8PushType;       
    unsigned char u8ShowSensorAlarm; 
    unsigned char u8ZeroChFlag;      
    unsigned char u8GetAlarmChns;    
    unsigned char u8RemoteSearchLogFlag;           
    unsigned char u8CoaxFlag;        
	unsigned int u32PreviewChannel_EX[8];     
	unsigned int u32PlayBackChannel_EX[8];      
	unsigned int u32BackupChannel_EX[8];        
	unsigned int u32PtzControlChannel_Ex[8];    
    unsigned char u8AIFlag;        
    unsigned int u32PageControl;  
    unsigned char NewEmailTest;
    unsigned char u8HKDemoFlag;
	FishEyeIpc2_Cap_t fishEyeIpcCap;
	unsigned short	u16CustomerVal;
	char manufacture[32];
	char s8PreviewNum;
	char DefualtStream;
	unsigned int PageControl2;
    AutoFocus2_Default_t  AutoFocusDefault;
	char  s8WizardFlag;
	char  s8UserNameFlag;
	char  s8PirAreaMode;  
	unsigned short u16rtspPort;
	char  s8TalkMode;	
	unsigned int  ControlBit;//ControlBit_E
	unsigned char s8SIAIntVersion[16];
	unsigned char s8SIAModelsVersion[16];
	unsigned char HddOverWriteMode;
    unsigned int ControlBit2;//ControlBit2_E
	char UseVVpushP2Pid;//1:use p2pid push ,other use mac push
	unsigned int SNSUsrInfoID;
	unsigned char MaxCloudVideoUploadNum;      
	unsigned int ClientAutoLogoutTime;
	unsigned int u32PreviewCovert[8];  
	unsigned int u32PushType;
	unsigned int u32ControlBitArray[8];
	char SerialNum[32];
	
	unsigned short u16DevTypeFlag;
	
	unsigned int  u32SupportEncAbility;	
	unsigned int  specoPID;
	unsigned int  modelVersion[16]; /*0:face recognition, 1:face detection, 2:pedetrain&viechle detection*/
	unsigned char MaxCloudPictureUploadNum;      
	unsigned char MaxFtpVideoUploadNum;      
	unsigned char MaxFtpPictureUploadNum;      
	unsigned int SupportedModifIpcNetmode;     
	unsigned int u32PlayBackMaxNum; 
	unsigned int SupportedModifIpcNetmodeEx;
	unsigned char devicename2[128];
	unsigned char  isFirstLogin;     //1: need update user & pwd
	unsigned char  iInPinCount;      //input pin count
	unsigned char  iOutPinCount;     //output pin count 
	unsigned char  iTwoAudio;        //1:support 2way audio   
	char http_api_version[16];
	unsigned char support_http_api_config_net;
	unsigned short https_port;
	unsigned int u32SysChannelNum;  
}DEVINFO2_S;

typedef struct
{
	unsigned short Year; //2011
	unsigned char Month; //1 ~ 12
	unsigned char Day; //1 ~ 31
	unsigned char Hour; //0 ~ 23
	unsigned char Minute; //0 ~ 59
	unsigned char Second; //0 ~ 59
	unsigned char Reserved;
}DateTime2;

    
typedef enum _SEARCH_RESULT2_E
{
	SRFS_NONE2,
	SRFS_ALARM2,
	SRFS_NORMAL2,
	SRFS_BOTH2
}SEARCH_RESULT2_E;

typedef struct _record_serch2_t
{
	unsigned int ch[8];
	unsigned int recordType;
	unsigned char  streamType;//PLAY_BACK_STREAMTYPE_E
	DateTime2 *pstart;
	DateTime2 *pend;
    unsigned int* pSmartRegion;
	int s32Direction;
    unsigned int MDAttribute;
}RecSearch2_t;

typedef struct tag_RECFILE_INFO2_S
{
	int s32ChnNO;
	unsigned int u32Type;
	unsigned int u32newType[4];
	unsigned int u32Size;
	DateTime2 stStart;
	DateTime2 stEnd;
	char       lockstat;
	/* char s8FileName[128]; */
} RECFILE_INFO2_S;

typedef struct tag_REC_TIME2_S
{
    int s32Year;                 /**<08/09/10...*/
    int s32Month;
    int s32Day;
    int s32Hour;
    int s32Min;
    int s32Sec;
}REC_TIME2_S;

typedef struct tag_REC_OUTPUT2_S
{
    REC_TIME2_S  stStart;
    REC_TIME2_S  stEnd;
    unsigned long long u64RecSize;    /**<BYTE*/
    unsigned int U32AlarmCount;
    unsigned int u32RecType;     /**<N/P*/
    unsigned int u32RecFormat;   /**<D1/HD1/CIF*/
    unsigned int u32RecAttr;         /**<REC_NORMAL/REC_ALARM/REC_MD, the top 2bit is REC_UNLOCK/REC_LOCK */
    unsigned char  u8RecDevPath[80];/**<the disk path of the disk*/
    unsigned int u32DiskGroupNum;
    unsigned int u32AlarmOffset;
    int s32ChnNO;      // the channel_id;
    unsigned int u32DiskId;
    unsigned int u32EndSector;
}REC_OUTPUT_DAY2_S;

typedef struct tag_DEVCHN_INFO2_S
{
    unsigned long long u64DevType; 			    
    char s8CurChnName[20];         			    
    unsigned char u8CurChnState;                
    unsigned char u8RecState;                   
    unsigned char u8CurRecType;                 
    unsigned char u8MDState;                    
    unsigned char u8IOState;                    
    unsigned char u8VLossState;                 
    unsigned char u8HddState;                   
    unsigned char u8MDSchedule;                 
    unsigned char u8AlarmSchedule;              
    unsigned char u8ChannelNum;			  	    
    unsigned char u8IPCDevTypeFlag;             
    char s8NewDevAbilityModeFlag;
    unsigned int u32ProtocolType;          	    
    unsigned int u32Abilities;             	    
    unsigned char  InputNum;                    
    unsigned char  OutputNum;                   
	char  		  chnMode;                      
    unsigned char	u8WirelessIpcType;
	unsigned int u32AbilitiesEx;                 
	char s8chnName_ex[128];
	unsigned int u32AbilitiesArr[8];
} DEVCHN_INFO2_S;


#define PTZ_CTRL2_START   0 
#define PTZ_CTRL2_STOP    1 

typedef struct
{
	int chNo;
	int SpeedOrIndex;
	int flag;
	char *username;
	int  curiseTime;
	int  lineSpeed;
	int  curiseMode;
	int  x;
	int  y;
	int  w;
	int  h;
}rsPtzCrlInfo2_t;

    
typedef enum 
{
	PTZ_CMD2_UP = 1,
	PTZ_CMD2_DOWN,
	PTZ_CMD2_LEFT,
	PTZ_CMD2_RIGHT,
	PTZ_CMD2_UPLEFT,
	PTZ_CMD2_UPRIGHT,
	PTZ_CMD2_DOWNLEFT,
	PTZ_CMD2_DOWNRIGHT,
	PTZ_CMD2_ZOOMIN,	
	PTZ_CMD2_ZOOMOUT,
	PTZ_CMD2_FOCUSNEAR,
	PTZ_CMD2_FOCUSFAR,
	PTZ_CMD2_IRISOPEN,
	PTZ_CMD2_IRISCLOSE,	
	PTZ_CMD2_AUTOSCAN,		
	PTZ_CMD2_CRUISE,

	PTZ_CMD2_SETPRESET,	//17
	PTZ_CMD2_CLEARPRESET,
	PTZ_CMD2_CALLPRESET,
	
	PTZ_CMD2_AUXILIART_OPEN,	
	PTZ_CMD2_AUXILIART_CLOSE,
	PTZ_CMD2_LOCKFOCUS,
	PTZ_CMD2_LINESCANSETA,
	PTZ_CMD2_LINESCANSETB,
	PTZ_CMD2_LINESCANSETSPEED, 	/* speed >=0 && speed <=2*/
	PTZ_CMD2_LINESCANSMALLRAD, 	//?
	PTZ_CMD2_LINESCANBIGRAD, 		//?
	PTZ_CMD2_DEFAULT,
	PTZ_ZOOM2_POSITION,
	PTZ_FOCUS2_POSITION,
	PTZ_ZOOM2_MOVE,
	PTZ_FOCUS2_MOVE,	
	PTZ_AUTO2_FOCUS,
	PTZ_AREA2_FOCUS,
	PTZ_REFRESH2_INFOR,
	PTZ_CALIBRATION2_SETTING,
	PTZ_TOUR2_START,
	PTZ_TOUR2_STOP,
	PTZ_PATTERN2_START,
	PTZ_PATTERN2_STOP,
	PTZ_PATTERN2_RECORD_START,
	PTZ_PATTERN2_RECORD_STOP,
	PTZ_NET2_OSD,
	PTZ_3D2_POSITION,
	PTZ_LIGHT2,
	PTZ_RAIN2,
	PTZ_CALCPADNUM_SETTING2,
	PTZ_CMD_NEWSCENECALIB2
}PTZ_CTRL_CMD2_E;

typedef struct tag_REC_CALENDAR2_S
{
	bool bHasRec[31];        
	unsigned int  u32Type[31];        
} REC_CALENDAR2_S;

    
typedef struct tag_REC_CALENDARYEAR2_S
{
	int bHasRec[12];        
	unsigned int  u32Type[12];        
} REC_CALENDARYEAR2_S;

    
typedef struct tag_REC_DAY_HALFHOUR2_S
{
	bool bHasRec[48];       
	unsigned int  u32Type[48];       
} REC_DAY_HALFHOUR2_S;

typedef struct _RSNET_HDDINFO2_
{
	unsigned int StructSize; 		    
    unsigned char OverWrite;		    
	unsigned char RecordState;		    
	unsigned char SupportOneHdd;	/**/
    unsigned char ESataRecEnable;  	    
    unsigned int Redundancy;      	    
	unsigned int OverWritePeriod; 	    
	unsigned char RecordChn[16][32];    
	unsigned char OverWriteList[24][16];
}RSNet_HddInfo2_t;

typedef struct _RSNET_SOLE_HDD_INFO2_
{
	unsigned int StructSize; 
	unsigned int HddMask; 		 

	    
	unsigned long long HddState;
	unsigned long long HddTotalSize;    
	unsigned long long HddFreeSize;
	unsigned long long HddFreeRecord; 
    unsigned char HddType;  
    unsigned char HddNo;   
	unsigned char HddFreeRecord_Min;
    unsigned char reserved[5];
}RSNet_SoleHddInfo2_t;

typedef struct _RSNET_SOLESCHEDULE_SET2_
{
	unsigned int StructSize; 	
	unsigned int ChannelMask; 	

	//MainStream, For MainStream Record Schedule
	int NormalHour[8];
	int MotionHour[8];
	int AlarmHour[8];
	int IntelligentHour[8];
    
    //Smart版本
	unsigned char SmartScheduleEnable; 
	unsigned char ScheduleMode; 
	unsigned char onlySDexit;
	unsigned char PageBit;
	unsigned char SmartNormalResolution[8];
	unsigned char SmartAlarmResolution[8]; 
	int SmartNormalHour[8]; 
	int SmartAlarmHour[8];

	//SubStream, For SubStream Record Schedule
	int SubNormalHour[8];
	int SubMotionHour[8];
	int SubAlarmHour[8];
	int SubIntelligentHour[8];

	unsigned char HalfHour[8][48]; 
	unsigned int HalfHourExt[8][48]; 
}RSNet_SoleScheduleSet2_t;

/* stream */
typedef struct
{
	unsigned char FrameRateMin;    
	unsigned char FrameRateMax;    
	unsigned short DefBitrate; /*save default bitrate*/
	unsigned short ResolutionWidth;    
	unsigned short ResolutionHight;    
	unsigned int BitrateRange;	     
}RSNetNew_ResolutionRateRange2_t;

typedef struct _RSNET_SOLE_RECORD_SET2_
{
	unsigned int StructSize; 	
	unsigned int ChannelMask; 

	    
    unsigned char ChnCloseOrOpen;    
	unsigned char RecordStreamMode; 
    unsigned char PreRecSwitch;      
    unsigned char RecordAudioEnable; //0:close 1:open
	RSNetNew_ResolutionRateRange2_t Range[8];	    
	unsigned char Num;    
	unsigned char ResolutionIndex; /* whice one resolution index has been choose to set */
    unsigned char ManualRecSwitch; /* Manual_Record */
	unsigned char OffLineRecSwitch;	    
    unsigned char Reserved[4];
}RSNet_SoleRecordSet2_t;

typedef struct _RSNET_RECORD_SET2_
{
	unsigned int StructSize; 	
    unsigned char RecordMode;    
    unsigned char PackTime;    
    unsigned char PreRecordTime;    
	unsigned char RedundanceRec;      
}RSNet_RecordSet2_t;

//IO报警配置

//IoAlarmSet
#define RS_IOAlarm_NO    0
#define RS_IOAlarm_NC    1
#define RS_IOAlarm_Close 2

typedef struct {
	unsigned int StructSize; 	
	unsigned int ChannelMask; 	

	//IO口报警状怄1�7
	unsigned char IoAlarmSet;
	    
	unsigned char AlarmOut;
	    
	unsigned char AlarmOutTime;
	    
	unsigned char BuzzerMooTime;
	    
	unsigned int  RecordChannel;
	    
	unsigned char RecordDelayTime;
	    
	unsigned char ShowMessage;
	    
	unsigned char SendEmail;
	    
	unsigned char FullScreen;
	    
	unsigned char AlarmOutManager[MAX_ALARMOUT_NUM];
	    
	unsigned char Record;
	    
	unsigned char AlarmIO;
	unsigned char FtpPicLink;	       
	unsigned char UrmetCloudNotify;     
	unsigned int RecordChannel_EX[8];
	unsigned char PushSwitch;
	unsigned char sendToFTP;    
	unsigned char FtpVideoLink;	       
	unsigned char CloudPicUpload;     
	unsigned char CloudVideoUpload;	
    unsigned char FTPUpload;                
    unsigned char reserved[58];
}RSNet_SoleIOAlarmSet2_t; 

typedef enum tag_SAVE_FLASH_OPT2_E
{
	SAVE_OPT_STOP_NONE2 = 0,
	SAVE_OPT_STOP_ENC2,  
	SAVE_OPT_STOP_REC2,
    SAVE_OPT_STOP_ERC2
} SAVE_FLASH_OPT2_E;

typedef union _record_time2_{
	struct {
#if __BYTE_ORDER == __BIG_ENDIAN
		unsigned short year;        
		unsigned char month;
		unsigned char day;
		unsigned char hour;
		unsigned char minute;
		unsigned char second;
		unsigned char reserved;
#else
		unsigned char reserved;
		unsigned char second;
		unsigned char minute;
		unsigned char hour;
		unsigned char day;
		unsigned char month;
		unsigned short year;
#endif
	};
	unsigned long long datetime;
}record_time2_t;

typedef enum{
    DEVALLSTATUS2           = 0,
    REMOTEDEVSTATUS2        = 1,
    PEA_ALARM_STATUS2       = 2,
    GOODSLEFT_ALRAM_STATUS2 = 3,
    DEVSTATUSONLY2          = 4
}INTF_REQSUBMSG2_E;

typedef struct
{
	DateTime2 AlarmTime;
	
	unsigned int RecordEnable;	
	unsigned int RecordStatus;

	unsigned int MotionEnable;	
	unsigned int MotionStatus;	
	
	unsigned int IOEnable;		
	unsigned int IOStatus;		
	
	unsigned int VLossStatus;	
	
	unsigned char HddStatus[8];	
	unsigned char HddSN[8][32];
	
	
	unsigned char RecordAllStatus[32]; 
    unsigned char FtpNewVersFlag;   
                            
	unsigned char reserve2[2];
	unsigned char zeroChSwitch;
    unsigned char AudioStatus;   
    unsigned int  PageIntelligent; 	 //ipc intelligent analysis capability sets (see PageIntelligent_E) add 2016.10.27
	unsigned int IntelligentChnStatus;	
	unsigned int IntelligentChnStatusExt[6];
	unsigned int IntelligentStatus;/*only for ipc used , bit value*/
	/*0:NORMAL;1:MDALARM;2:IOALARM;3:SMART_PEALINE;4:SMART_AVD;5:SMART_OSC;
	  6:SMART_PEAAREA;7:SMART_HD;8:SMART_FD;9:SMART_CC;*/
	unsigned int CameraCoverSwitch;
	unsigned int CameraCoverState;
	unsigned int MotionStatusExt[8];  
	unsigned int IOStatusExt[8];     
	unsigned char RecordAllStatusExt[8][32];
	unsigned int PIRStatusExt[8];
	unsigned int SmokeStatusExt[8];
	unsigned char PageIntelligentChn[128];
	
	unsigned char  InputNum[256];                     
	unsigned char  OutputNum[256];                    

	unsigned int PirEnable;		
	unsigned int PirStatus;     
	unsigned char PowerStateChange[256];
	unsigned char PowerChargeState[256];
    unsigned int AudioStatusExt[8];      
    unsigned char PlaybackState;   
	
	unsigned char HddStatus_ex[32];	
	unsigned char PageIntelligentChnExt[128];
	unsigned int AlarmSwitch;
	unsigned char res[91];
}DevAllStatusRpt2;

typedef enum {
	RECORD_STATUS_STOP2_E = 0,
	RECORD_STATUS_NORMAL2_E,
	RECORD_STATUS_MANUAL2_E,   
	RECORD_STATUS_MOTION2_E,
	RECORD_STATUS_IOALARM2_E,
	RECORD_STATUS_MOTION_IO2_E,
	RECORD_STATUS_INTELLIGENTALL2_E,
	RECORD_STATUS_PIR2_E,
	RECORD_STATUS_MOTION_PIR2_E,
	RECORD_STATUS_PIR_IO2_E,
	RECORD_STATUS_MOTION_PIR_IO2_E,
	RECORD_STATUS_IO_INTELLIGENTALL2_E,//I S
	RECORD_STATUS_MOTION_INTELLIGENTALLE2_E,//M S
	RECORD_STATUS_MOTION_IO_INTELLIGENTALLE2_E,//M I S
	RECORD_STATUS_PIR_INTELLIGENTALL2_E,//P S
	RECORD_STATUS_MOTION_PIR_INTELLIGENTALL2_E,//M P S
	RECORD_STATUS_PIR_IO_INTELLIGENTALL2_E,//P I S
	RECORD_STATUS_MOTION_PIR_IO_INTELLIGENTALL2_E,//M P I S
    RECORD_STATUS_MAX2_E  
}RS_RECORD_STATUS2_E;

typedef struct _log_time_val2_t_
{
	unsigned char  week; 
	unsigned char  second; 
	unsigned char  minute; 
	unsigned char  hour; 
	unsigned char  day; 
	unsigned char  month; 
	unsigned short year; 
}LogTimeVal2_t;
typedef union _log_time2_t_
{
	LogTimeVal2_t time;
	unsigned long long timeVal;
}LogTime2_t;

typedef enum _log_type2_e_
{
	LOG_SYSTEM2 = 0,
	LOG_CONFIG2,
	LOG_ALARM2,
	LOG_USER2,
	LOG_RECORD2,
	LOG_STORAGE2,
	LOG_NETWORK2,
	LOG_INTELLGENT2,

	LOG_MAINTYPE_MAX2,
	LOG_ALL2 = 0xff 	    
}LogMainType2_E;
typedef struct _log_search_input2_t_
{
	LogTime2_t	   Start;
	LogTime2_t	   End;
	LogMainType2_E  MainType;       
	unsigned short	   SubType;        
	unsigned char       reserve[2];
}LogSearchInput2_t;

typedef struct _log_system2_t_
{
	char                    UserName[12];		    
	LogTimeVal2_t    TimeSrc;
	LogTimeVal2_t    TimeDst;
	char                    IPaddr[16]; 		    
	char                    reserve[4];
}SystemLog2_t;

typedef struct _log_network2_t_
{
	char			UserName[12];		    
	char			reserve[20];
	char			IPaddr[16]; 		    
}NetworkLog2_t;

typedef struct _log_config2_t_
{
	char			UserName[12];		    
	unsigned int	ChnID;				    
	char			IPaddr[16]; 		    
	char			reserve[16]; 	
}ConfigLog2_t;

typedef struct _log_alarm2_t_
{
	unsigned int			ChnID;				    
	unsigned char			Record; 			    
	unsigned char			reserve[43]; 	
}AlarmLog2_t;

typedef enum _alarm_log_type2_e_
{
	ALARM_MOTION2_START = 0,
	ALARM_MOTION2_STOP,
	ALARM_IO2_START,
	ALARM_IO2_STOP,
	ALARM_VIDEO2_LOSS,
	ALARM_OD2_START,
    ALARM_OD2_STOP,
	ALARM_PID2_START,
	ALARM_PID2_STOP,
	ALARM_LCD2_START,
	ALARM_LCD2_STOP,
	ALARM_SOD2_START,
	ALARM_SOD2_STOP,
	ALARM_PD2_START,
	ALARM_PD2_STOP,
	ALARM_FD2_START,
	ALARM_FD2_STOP,
	ALARM_CC2_START,
	ALARM_CC2_STOP,
	ALARM_PIR2_START,
	ALARM_PIR2_STOP,
	ALARM_SHELL2_BROKEN,     
    ALARM_SD2_START,
    ALARM_SD2_STOP,
	ALM_MAX2,
	ALARM_ALL2 = 0xff
}AlarmLogType2_E;


typedef struct _log_user2_t_
{
	char		UserName[12];		    
	char		DstUser[12]; 	        
	char		IPaddr[16]; 		    
	char          reserve[8];         
}UserLog2_t;

typedef struct _log_record2_t_
{
	char			  UserName[12];		    
	unsigned int	  ChnID;				    
	LogTimeVal2_t    StartTime;              
	char                    EndTime[6];             
	unsigned short    RecordSize;                       
	char			  IPaddr[16]; 		    
}RecordLog2_t;

typedef struct _log_storage2_t_
{
	char			UserName[12];		    
	unsigned int	HddID;				    
	char			SeriorNo[15];           	
	char			Result;                 	
	char			IPaddr[16]; 		    
	char            SeriorNo2[20];          
	char            Res[44];
}StorageLog2_t;
typedef struct _ipc_log2_t_
{
	LogTime2_t		time;				    
	unsigned char		Level;				    
	unsigned char		MainType;			    
	unsigned short		SubType;			    
	unsigned short		Operation;			    
	unsigned short		StructSize;             
	union
	{
		SystemLog2_t  SystemLog;
		NetworkLog2_t NetworkLog;
		ConfigLog2_t  ConfigLog;
		AlarmLog2_t	 AlarmLog;
		UserLog2_t	 UserLog;
		RecordLog2_t  RecordLog;
		StorageLog2_t StorageLog;
		char                 MaxSize[48];           
	}LogInfo;
	
	_ipc_log2_t_()
	{
		memset(LogInfo.MaxSize, 0, sizeof(LogInfo.MaxSize));
	}
}IpcLog2_t;

typedef struct _log_search_output2_t_
{
	int	           TotalNum;	       
	unsigned int  StructSize;	   /*sizeof(IpcLog_t)*/
	IpcLog2_t  *pLog;
}LogSearchOutput2_t;

/*----------------------------------------------------------*/
    
typedef enum tag_StateBitmap2_E
{
	SB_UPGRADE_DOING2 = 0,
	SB_UPGRADE_SUCC2,
	SB_IN_USERINTERFACE2

}StateBitmap2_E;

typedef struct _NewMode_upgradefileheader2_
{
    unsigned int upgradeTag; 
    unsigned int crc;
    unsigned short version;
    unsigned short Language_flag; 
    int partnum;
    char aPacketPreFix[64]; 
    unsigned char SensorID;
    unsigned char BoardID;
    unsigned char ChipType;
    char ForceUpgrade;  
    unsigned int SensorTable[2];
	unsigned int  u32Customer;      
    char reserver[28];     
    char ciperVer[4];
    unsigned char saltkey[16];
}NewMode_upgradefileheader2_t;

typedef struct
{
	unsigned int StructSize;
	char DeviceType[MAX_DEVICENAME_LEN];
}RS_UpgradeExtInfo2_t;

typedef struct 
{
	NewMode_upgradefileheader2_t UpGradeHead;
	RS_UpgradeExtInfo2_t UpgradeExtInfo;
}RSNewMode_UpgradeFileHeader2_t;

typedef enum _log_operation2_e_    
{
	SYSTEM_SETUP2 = 0,	     
	SYSTEM_SHUTDOWN2,	     
	SYSTEM_REBOOT2,		     
	SYSTEM_UPGRADE2, 	     
	SYSTEM_DEFAULT2, 	     
	SYSTEM_MAINTANI2,	     
	SYSTEM_TIMEMODIFY2,	     
	USER_LOGIN_SUCCESS2,      
	USER_LOGIN_FAILED2,	     
	USER_QUIT2,			     
	USER_MODIFIED2 = 10,	     
	MOTION_BEGIN2,		     
	MOTION_END2, 		     
	IOALARM_BEGIN2,		     
	IOALARM_END2,		     
	LENSCOVER_BEGIN2,	     
	LENSCOVER_END2,		     
	LOG_SEARCH2, 		     
	LOG_DELETE2, 		     
	NETWORK_DOWN2,		     
	NETWORK_UP2 = 20, 	     
	NETWORK_ERROR2,		     
	NETWORK_CHANGEMODE2,      
	LIVE_MODIFY2,             
	IMAGE_CONTROL_MODIFY2,    
	PRIVACY_ZONE_MODIFY2,     
	REC_PARAM_MODIFY2,        
	NET_SETTING_MODIFY2,      
	SYSTEM_MODIFY2,           
	EMAIL_MODIFY2,            
	DDNS_MODIFY2 = 30,        
	FTP_UPLOAD_MODIFY2,       
	FTP_UPGRADE_MODIFY2,      
	RTSP_MODIFY2,             
	IPFILTER_MODIFY2,         
	MOTION_MODIFY2,           
	IOALARM_MODIFY2,          
	LENS_COVER_MODIFY2,       
	LOG_MODIFY2,              
	STORAGE_MODIFY2,          
	DATE_TIME_MODIFY2 = 40,     
	USERPARA_MODIFY2,         
	INFO_MODIFY2,             
	MAINTAIN_MODIFY2,         
	UPGRADE_MODIFY2,          
	DEFAULT_MODIFY2,          
	COLOR_MODIFY2,            
	NTP_MODIFY2,              
	DST_MODIFY2,              
	MAINSTREAM_MODIFY2,       
	SUBSTREAM_MODIFY2 = 50,    
	MOBILESTREAM_MODIFY2,     
	ROI_MODIFY2,              
	AUDIO_MODIFY2,            
	REC_SCHEDULE_MODIDY2,     
	STORAGE_FORMAT2,          
	LCD_BEGIN2,			     
	LCD_END2,			     
	SOD_BEGIN2,			     
	SOD_END2,			      
	VIDEO_LOSS_BEGIN2 = 60,    
	VIDEO_LOSS_END2,          
	SYSTEM_NTP_UPDATE2,       
	VIDEO_MODIFY2,            
	PLARFORM_MODIFY2,	     
	PTZ_MODIFY2,              
	ABNORMAL_MODIFY2,         
	MANUAL_RECORD_START2,     
	MANUAL_RECORD_STOP2,      
	RECORD_SEARCH2,           
	RECORD_PLAYBACK2,         
	RECORD_BACKUP2,           
	STORAGE_NOSPACE2,         
	STORAGE_ERR2,              
    PID_BEGIN2,		         
	PID_END2, 		         
    PD_BEGIN2,
    PD_END2,
    FD_BEGIN2,
    FD_END2,
    CC_BEGIN2,
    CC_END2,
    CHN_IPC_ADD2,        
    CHN_IPC_DEL2,             
  	CHN_IPC_MODIFY2,          
	CAPTRUE_MODIFY2, 	     
	POS_ADD2,			     
	POS_DELETE2, 		     
	POS_MODIFY2, 		     
	USER_ACCOUNT_ADD2,	     
	USER_ACCOUNT_DEL2,	     
	USER_ACCOUNT_MODIFY2,     
	USER_LOCK_SCREEN2,	     
	USER_UNLOCK_SCREEN2,      
	SCHEDULE_REC_START2,      
	PIC_SEARCH2, 		     
	PIC_PLAYBACK2,		     
	PIC_BACKUP2, 		     
	STORAGE_AUTO_COVER2,      
	STORAGE_CHANGE_PAR2,      
	STORAGE_HDD_SMART2,	     
	PIRALARM_MODIFY2,	      
	PIR_BEGIN2,		     
	PIR_END2,		     
	PTZ_LINKAGE_MODIFY2,      
	SD_MODIFY2,  		    
    OD_MODIFY2,     		    
    SHELL_BROKEN2,
    SD_BEGIN2,   		    
    SD_END2,     		    
    OD_BEGIN2,   		    
    OD_END2,      		    
	ZEROCHN_SET2, 		    
}LogOperation2_E;

namespace pintron_http_service
{
	int iFGetUserInfo(const char *pcUserName, char *pcPassword);
	int iFGetDevInfo(DEVINFO2_S *pstDevInfo, int iLocalUserID);
	int iFRecFileNum(RecSearch2_t *pstRec, int *piFsmFd);
	int iFDevFsReadData(int iFsFd, char *pcReadBuff, int iReadLen, int *piOffset, int iSkipNum);
	int iFGetRecFileList(int iFsmFd, RECFILE_INFO2_S *pstRecList);
	int iFDevFsSeek(int iFsFd, REC_TIME2_S *pstTimePoint, int iOffset, REC_OUTPUT_DAY2_S *pstRecOutPut);
	int iFGetSysTime(DateTime2 *pstDateTime, char *pcTzone, int iZoneLen);
	int iFDevFsOpen(RecSearch2_t *pstRec);
	int iFDevFsClose(int iFsFd);
	int iFGetDevChnInfo(DEVCHN_INFO2_S *pstDevChnInfo, int iChnn);
	int iFHddParamAdapter(RSNet_HddInfo2_t *pstHddSet, RSNet_SoleHddInfo2_t *pstSoleHddSet, int iChnn, int iDirection, unsigned int uiParseSize);
	int iFPtzCtrl(int iCmd, rsPtzCrlInfo2_t *pstRsPtz);
	int iFScheduleParamAdapter(RSNet_SoleScheduleSet2_t *pstSoleScheduledSet, int iChnn, int iDirection, unsigned int uiParseSize);
	int iFRecordParamAdapter(RSNet_RecordSet2_t *pstRecSchedSet, RSNet_SoleRecordSet2_t *pstSoleRecSchedSet, int iChnn, int iDirection, unsigned int uiParseSize);
	int iFGetRecFileCalendar(RecSearch2_t *pstRec, REC_CALENDAR2_S *pstCalendar);
	int iFGetRecFileCalendarYear(RecSearch2_t *pstRec, REC_CALENDARYEAR2_S *pstCalendar);
	int iFGetRecFileDayHalfHour(RecSearch2_t *pstRec, REC_DAY_HALFHOUR2_S *pstDayHalfHour);
	void vFSetAlarmFunCallBack(pFPintronHttpAlarmCB pFPintronHttpAlarmCB, void *pvSockFd);
    int iFIOAlarmParamAdapter(RSNet_SoleIOAlarmSet2_t *pstSoleIOSet, int iChnn, int iDirection, unsigned int uiParseSize );
	int iFDevFsFindStart( int iFsFd, unsigned int RecType, DateTime2 *pStart, DateTime2 *pEnd,  REC_OUTPUT_DAY2_S *pstRecOutPut );
	int iFDevFsGetNextFile( int iFsFd, REC_OUTPUT_DAY2_S *pstRecOutPut );
	int iFGetDevHddNum();
	int iFDevFsFindEnd( int s32FsFd );
    int iFRemoteSearchLog(LogSearchInput2_t *searchInfo, LogSearchOutput2_t* searchOut);
	int iFSearchLogRelease(LogSearchOutput2_t *SearchOut);
	int iFCheckStateBitmap(StateBitmap2_E state);
	int iFCheckFilePartsToUpgrade(const char *pUpgradeInfo, unsigned long* UpgradeBitmap, unsigned long* UpgradeFileSize);
	int iFStartRemoteUpgrade(char **pBuf, unsigned long pBufSize);
	int iFCheckCRC(unsigned long stdCRC,const char* pBuffer,unsigned long len);
	int iFNewModeRemoteUpgradeHandle(char* pUpgradeHeaderPos, char* pDataBuffer, unsigned long upgradeBitmap, 
	unsigned long UpgradeFileSize, pUpgradeWriteFlashFunc2 UpgradeFunc ,void *UGWriteFlashParam);
	int iFSaveFlash(SAVE_FLASH_OPT2_E enOpt, unsigned short u16MsgType, unsigned short u16MsgSubType);
	int iFGetChannelVideoInfo(int *pInfo);
	int iFRequestDevStatus(INTF_REQSUBMSG2_E ReqSubMsgType ,DevAllStatusRpt2 *ReqDevStatusInfo);
	int iFGetWebPort();
	int iFGetDevChnNum();
	void iFUpdateSysParam();
}
#endif

