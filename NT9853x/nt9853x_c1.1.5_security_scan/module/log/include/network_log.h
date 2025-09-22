/********************************************************
  File name: log.h
  Author:wz gx
  Date: 2018/08/24
  Description:        
********************************************************/
#ifndef _NETWORK_LOG_H_
#define _NETWORK_LOG_H_
#include <string.h>
#include "commontype.h"
#include "rs_securec.h"

#define MAX_NETWORK_LOG_SEARCH_NUM 4000

typedef enum _log_type_e_
{
	LOG_SYSTEM = 0,
	LOG_CONFIG,
	LOG_ALARM,
    LOG_USER_LOCAL,
	LOG_RECORD,
	LOG_STORAGE,
	LOG_NETWORK,
	LOG_INTELLGENT,
	LOG_INTERNAL,
	LOG_MAINTYPE_MAX,
	LOG_ALL = 0xff 	 
}LogMainType_E;

typedef enum _system_log_type_e_
{
	SYS_STARTUP = 0,
	SYS_SHUTDOWN,
	SYS_REBOOT,
	SYS_MAINTAIN,
	SYS_UPGRADE,
	SYS_TIME_MODIFY,
	SYS_NTP,
	SYS_DEFAULT,
	SYS_UPS_POWER_FAILURE, 
	SYS_CPU_OVERHEATER, 
    SYS_CORRECT_PART_CRC,   

	SYS_MAX,
	SYS_ALL = 0xff
}SysLogType_E;

typedef enum _network_log_type_e_
{
	NET_DOWN = 0,	 
	NET_UP, 		 
	NET_ERROR,		 
	NET_CHANGEMODE,  

	NET_MAX,
	NET_ALL =  0xff
}NetLogType_E;

typedef enum _config_log_type_e_  
{
	CFG_LIVE = 0,
	CFG_VIDEO_SETUP,
	CFG_PRIVACY_ZONE,
	CFG_REC_PARAM,
	CFG_REC_SCHEDULE,
	CFG_MAINSTREAM,
	CFG_NET_SETTING,
	CFG_SUBSTREAM,
	CFG_EMAIL,
	CFG_EMAIL_SCHEDULE,
	CFG_DDNS,
	CFG_PLATFORM,
	CFG_COLOR,
	CFG_MOTION,
	CFG_IOALARM,
	CFG_STORAGE,
	CFG_PTZ,
	CFG_SYSTEM,
	CFG_USER,
	CFG_INFO,
	CFG_MAINTAIN,
	CFG_ABNORMAL,
	CFG_DST,
	CFG_NTP,
	CFG_IPC_ADD,		
	CFG_IPC_DELETE,
	CFG_IPC_MODIFY,
	CFG_IMAGE_CONTROL,
	CFG_MOBILESTREAM,
	CFG_FTP_UPLOAD,
	CFG_FTP_UPGRADE,
	CFG_RTSP,
	CFG_IPFILTER,
	CFG_LENS_COVER,
	CFG_LOG,
	CFG_DATE_TIME,
	CFG_UPGRADE,
	CFG_DEFAULT,
	CFG_ROI,
	CFG_AUDIO,
    CFG_CAPTRUE_MODIFY,		 
    CFG_POS_ADD,			 
    CFG_POS_DELETE,			 
    CFG_POS_MODIFY,			 
    CFG_PIRALARM,			 
	CFG_ALARM_LINKAGE_PTZ,	 
    CFG_SD_MODIFY,			 
    CFG_OD_MODIFY,			  
	CFG_ZEROCHN,			 
	CFG_FTP,				 
	CFG_INTELLIGENT,		 
	CFG_FLOODLIGHT,			 
	CFG_ALARM_SCHEDULE,		 
	CFG_SNMP,				 
	CFG_CLOUD_STORAGE,		 
	CFG_SERIAL,				 
	CFG_POS,				 
	CFG_PROTOCOL,			 
	CFG_SMARTHOME,			/* SMART HOME */
	CFG_EXPORT_PARAM,
	CFG_IMPORT_PARAM,
	CFG_EVENT_PUSH,			 
	CFG_DETERRENCE,			 
	CFG_HTTPS,
	CFG_SIREN,
	CFG_CLOUD_SERVICE,       
	CFG_DISARMING,
	CFG_ACCESSCONTROL,

	CFG_MAX,
	CFG_ALL = 0xff
}ConfigLogType_E;

typedef enum _alarm_log_type_e_
{
	ALARM_MOTION_START = 0,
	ALARM_MOTION_STOP,
	ALARM_IO_START,
	ALARM_IO_STOP,
	ALARM_VIDEO_LOSS,
	ALARM_OD_START,
    ALARM_OD_STOP,
	ALARM_PID_START,
	ALARM_PID_STOP,
	ALARM_LCD_START,
	ALARM_LCD_STOP,//10
	ALARM_SOD_START,
	ALARM_SOD_STOP,
	ALARM_PD_START,
	ALARM_PD_STOP,
	ALARM_FD_START,
	ALARM_FD_STOP,
	ALARM_CC_START,
	ALARM_CC_STOP,
	ALARM_PIR_START,
	ALARM_PIR_STOP,//20
	ALARM_SHELL_BROKEN,  
    ALARM_SD_START,
    ALARM_SD_STOP,
	ALARM_PERSON_START,
	ALARM_PERSON_STOP,
	ALARM_BATTERY_LOWPOWER,
	ALARM_FACEATTR_START,
    ALARM_FACEATTR_END,
	ALARM_CD_START,
	ALARM_CD_STOP,//30
	ALARM_QD_START,
	ALARM_QD_STOP,
	ALARM_LPD_START,
	ALARM_LPD_STOP,
	ALARM_RSD_START,
	ALARM_RSD_STOP,
	ALARM_TFDT_START,
	ALARM_TFDT_STOP,
	ALARM_TMS_START,
	ALARM_TMS_STOP,//40
	ALARM_TMSR_START,
	ALARM_TMSR_STOP,
	ALARM_INTRUSION_START,
	ALARM_INTRUSION_STOP,
	ALARM_REGIONENTRANCE_START,
	ALARM_REGIONENTRANCE_STOP,
	ALARM_REGIONEXITING_START,
	ALARM_REGIONEXITING_STOP,
	ALARM_COMBINED_STAR,
	ALARM_COMBINED_STOP,
	ALARM_MULTITYPE_START,
	ALARM_MULTITYPE_STOP,
	ALM_MAX,
	ALARM_ALL = 0xff
}AlarmLogType_E;

typedef enum _user_log_type_e_
{
	USER_LOGIN = 0,
	USER_LOGOUT,
	USER_ADD,
	USER_DEL,
    USER_MODIFY,
    USER_LOCK,
    USER_UNLOCK,

	USER_MAX,
	USER_ALL = 0xff
}UserLogType_E;

typedef enum _rec_log_type_e_
{
	REC_START_SCHEDULE = 0,
	REC_START_MANUAL,
	REC_STOP,
	REC_SEARCH,
	REC_PLAYBACK,
	REC_BACKUP,	
    REC_PIC_SEARCH,
    REC_PIC_PLAYBACK,
    REC_PIC_BACKUP,

	REC_MAX,
	RECORD_ALL = 0xff
}RecordLogType_E;

typedef enum _storage_log_type_e_
{
	STOR_FORMAT = 0,
	STOR_NOSPACE,
	STOR_ERR,
	STOR_AUTO_COVER, 
    STOR_CHANGE_PARTITION,
    STOR_HDD_SMART,

	STOR_MAX,
	STOR_ALL = 0xff
}StorageLogType_E;

typedef enum _priority_level_e_  
{
	PRIORITY_LEVEL_NORMAL = 0,
	PRIORITY_LEVEL_MIDDLE,
	PRIORITY_LEVEL_HIGH
}PriorityLevel_E;

typedef enum _log_operation_e_ 
{
	SYSTEM_SETUP = 0,	  
	SYSTEM_SHUTDOWN,	  
	SYSTEM_REBOOT,		  
	SYSTEM_UPGRADE, 	  
	SYSTEM_DEFAULT, 	  
	SYSTEM_MAINTANI,	  
	SYSTEM_TIMEMODIFY,	  
	USER_LOGIN_SUCCESS,   
	USER_LOGIN_FAILED,	  
	USER_QUIT,			  
	USER_MODIFIED = 10,	  
	MOTION_BEGIN,		  
	MOTION_END, 		  
	IOALARM_BEGIN,		  
	IOALARM_END,		  
	LENSCOVER_BEGIN,	  
	LENSCOVER_END,		  
	LOG_SEARCH, 		  
	LOG_DELETE, 		  
	NETWORK_DOWN,		  
	NETWORK_UP = 20, 	  
	NETWORK_ERROR,		  
	NETWORK_CHANGEMODE,   
	LIVE_MODIFY,          
	IMAGE_CONTROL_MODIFY, 
	PRIVACY_ZONE_MODIFY,  
	REC_PARAM_MODIFY,     
	NET_SETTING_MODIFY,   
	SYSTEM_MODIFY,        
	EMAIL_MODIFY,         
	DDNS_MODIFY = 30,     
	FTP_UPLOAD_MODIFY,    
	FTP_UPGRADE_MODIFY,   
	RTSP_MODIFY,          
	IPFILTER_MODIFY,      
	MOTION_MODIFY,        
	IOALARM_MODIFY,       
	LENS_COVER_MODIFY,    
	LOG_MODIFY,           
	STORAGE_MODIFY,       
	DATE_TIME_MODIFY = 40,  
	USERPARA_MODIFY,      
	INFO_MODIFY,          
	MAINTAIN_MODIFY,      
	UPGRADE_MODIFY,       
	DEFAULT_MODIFY,       
	COLOR_MODIFY,         
	NTP_MODIFY,           
	DST_MODIFY,           
	MAINSTREAM_MODIFY,    
	SUBSTREAM_MODIFY = 50, 
	MOBILESTREAM_MODIFY,  
	ROI_MODIFY,           
	AUDIO_MODIFY,         
	REC_SCHEDULE_MODIDY,  
	STORAGE_FORMAT,       
	LCD_BEGIN,			  
	LCD_END,			  
	SOD_BEGIN,			  
	SOD_END,			    
	VIDEO_LOSS_BEGIN = 60, 
	VIDEO_LOSS_END,       
	SYSTEM_NTP_UPDATE,    
	VIDEO_MODIFY,         
	PLARFORM_MODIFY,	  
	PTZ_MODIFY,           
	ABNORMAL_MODIFY,      
	MANUAL_RECORD_START,  
	MANUAL_RECORD_STOP,   
	RECORD_SEARCH,        
	RECORD_PLAYBACK = 70,     
	RECORD_BACKUP,        
	STORAGE_NOSPACE,      
	STORAGE_ERR,           
	PID_BEGIN,		      
	PID_END, 		      
    PD_BEGIN,
    PD_END,
    FD_BEGIN,
    FD_END,
    CC_BEGIN = 80,
    CC_END,	
    CHN_IPC_ADD ,         
    CHN_IPC_DEL,          
    CHN_IPC_MODIFY,       
    CAPTRUE_MODIFY,       
    POS_ADD,              
    POS_DELETE,           
    POS_MODIFY,           
    USER_ACCOUNT_ADD,     
    USER_ACCOUNT_DEL = 90,     
    USER_ACCOUNT_MODIFY,  
    USER_LOCK_SCREEN,     
    USER_UNLOCK_SCREEN,   
    SCHEDULE_REC_START,   
    PIC_SEARCH,           
    PIC_PLAYBACK,         
    PIC_BACKUP,           
    STORAGE_AUTO_COVER,   
    STORAGE_CHANGE_PAR,   
    STORAGE_HDD_SMART = 100,    
    PIRALARM_MODIFY,      
    PIR_BEGIN,           
    PIR_END,             
    PTZ_LINKAGE_MODIFY,  
    SD_MODIFY,  		 
    OD_MODIFY,     		 
    SHELL_BROKEN,
    SD_BEGIN,   		 
    SD_END,     		 
    OD_BEGIN = 110,   	 
    OD_END,      		 
	ZEROCHN_SET, 		 
	UPS_POWER_FAILURE,   
	CPU_OVERHEATER, 	 
	FTP_MODIFY,			 
    FLOODLIGHT_MODIFY,	 
    ALARM_SCHEDULE_MODIFY,  
    SNMP_MODIFY,		 
    CLOUD_STORAGE_MODIFY,  
    SERIAL_MODIFY,		 
    POS_SETUP,			 
    PROTOCOL_MODIFY,	 
    INTELLIGENT_MODIFY,	 
    SMARTHOME_MODIFY,	/*SMART HOME*/
    PERSON_BEGIN,		 
	PERSON_END,		 	 
	BATTERY_LOWPOWER, 	 
	USER_LOGIN_LOCK,	 
	USER_LOGIN_UNLOCK,	 
	FACEATTR_START,	  
    FACEATTR_END,     
    FR_START,		 
    FR_END,			 
	CD_BEGIN,		 
    CD_END,			 
    QD_BEGIN,		 
    QD_END,			 
    LPD_BEGIN,		 
    LPD_END,		 
    RSD_BEGIN,		 
    RSD_END,		 
    EVENTPUSH_MODIFY,    
    DETERRENCE_MODIFY,    
    HTTPS_MODIFY,      
    SIREN_MODIFY,      
    FIRE_BEGIN,		      //chen
    FIRE_END,		     
    MEASURE_BEGIN,		 
    MEASURE_END,		 
    MEASURE_RULES_BEGIN, 
    MEASURE_RULES_END,	 
    INTRUSION_BEGIN,	 
	INTRUSION_END,		 
	REGIONENTRANCE_BEGIN,	 
	REGIONENTRANCE_END,		 
	REGIONEXITING_BEGIN,	 
	REGIONEXITING_END,		 
	COMBINED_BEGIN,          
	COMBINED_END,            
	CLOUD_SERVICE,          
	DISARMING_MODIFY,			  
	MULTITYPE_BEGIN,			 
    MULTITYPE_END,			 
	ACCESSCONTROL_MODIFY,
	LOG_OPERATION_MAX
}LogOperation_E;

typedef enum _internal_log_type_e_
{
    ILT_FLASH_WRITE_ABNORMAL,
    ILT_FLASH_WRITE_OVER_CNT,
    ILT_MAX,
	ILT_ALL = 0xff
} InternalLogType_E;

typedef struct _log_time_val_t_
{
	RS_U8  week; 
	RS_U8  second; 
	RS_U8  minute; 
	RS_U8  hour; 
	RS_U8  day; 
	RS_U8  month; 
	RS_U16 year; 
}LogTimeVal_t;

typedef union _log_time_t_
{
	LogTimeVal_t time;
	RS_U64	     timeVal;
}LogTime_t;

typedef struct _log_system_t_
{
	RS_S8           UserName[12];		 
	LogTimeVal_t    TimeSrc;
	LogTimeVal_t    TimeDst;
	RS_S8           IPaddr[16]; 		 
	RS_S8          	LogInfoType;		 
    RS_S8           ImagePart;           
	RS_S8           reserve[2];
}SystemLog_t;

typedef struct _log_config_t_
{
	RS_S8			UserName[12];		 
	RS_U32			ChnID;				 
	RS_S8			IPaddr[16]; 		 
	RS_S8			result;
	RS_S8			userID;	
	RS_S8			reserve1[2];
    RS_S32          LogInfoType;		 
	RS_S8			reserve2[8]; 	
}ConfigLog_t;

typedef struct _log_alarm_t_
{
	RS_U32			ChnID;				 
	RS_U8			Record; 			 
	RS_S8			reserve[43]; 	
}AlarmLog_t;

typedef struct _log_user_t_
{
	RS_S8			UserName[12];		 
	RS_S8			DstUser[12]; 	     
	RS_S8			IPaddr[16]; 		 
	RS_S8			result;
	RS_S8			userID;		
	RS_S8           reserve[6];       
}UserLog_t;

typedef struct _log_record_t_
{
	RS_S8			UserName[12];		 
	RS_U32			ChnID;				 
	LogTimeVal_t    StartTime;           
	RS_S8           EndTime[6];          
	RS_U16          RecordSize;                    
	RS_S8			IPaddr[16]; 		 
}RecordLog_t;

typedef struct _log_storage_t_
{
	RS_S8			UserName[12];		 
	RS_U32			HddID;				 
    RS_S8			SeriorNo[15];        
    RS_S8			Result;              
	RS_S8			IPaddr[16]; 		 
    RS_S8			SeriorNo2[20];        
    RS_S8           Res[44];
}StorageLog_t;

typedef struct _log_network_t_
{
	RS_S8			UserName[12];		 
	RS_U32			ChnID;				 	
	RS_U8			Record; 			 	
	RS_S8			reserve[15];
	RS_S8			IPaddr[16]; 		 
}NetworkLog_t;

typedef struct _flash_write_freq_log_t_
{
   RS_U32 			CurWriteCnt;     	 
   RS_U32 			TotalWriteCnt;   	 
   RS_S8			reserve[104];
}FlashWriteFreqLog_t;

typedef union _internal_log_t_
{
	FlashWriteFreqLog_t FlashWriteFreqLog;
	RS_S8        		MaxSize[112];        
}InternalLog_t;

typedef struct _intelligent_face_t_
{
    LogTimeVal_t StartTime;
    LogTimeVal_t EndTime;
    RS_U32 FaceId;
    RS_U32 GrpId;
    RS_U8 bInGrp;
    RS_U8 bStranger;
    char unuse[6];
	char Name[128];
} intelligent_face_t;

typedef struct _intelligent_obj_t_
{
    LogTimeVal_t StartTime;
    LogTimeVal_t EndTime;
	int type;
} intelligent_obj_t;

typedef struct _IntelligentLog_t_
{
    RS_U8 chn;
    RS_U8 record;
	RS_U8 unuse[2];
	RS_S32 type;
    union {
        intelligent_face_t Face;
		intelligent_obj_t Obj;
    };
} IntelligentLog_t;

typedef struct _log_upgradelog_t_
{
		
	RS_U8			UpgradeState; 			 	
	RS_S8			reserve[15];
}UpgradeLog_t;

typedef struct _ipc_log_t_
{
	LogTime_t		time;				 
	RS_U8			Level;				 
	RS_U8			MainType;			 
	RS_U16			SubType;			 
	RS_U16			Operation;			 
	RS_U16			StructSize;          
	union
	{
		SystemLog_t  SystemLog;
		NetworkLog_t NetworkLog;
		ConfigLog_t  ConfigLog;
		AlarmLog_t	 AlarmLog;
		UserLog_t	 UserLog;
		RecordLog_t  RecordLog;
		StorageLog_t StorageLog;
		InternalLog_t InternalLog;
		UpgradeLog_t  Upgradelog;
		RS_S8        MaxSize[64+48];        
	}LogInfo;
	
	_ipc_log_t_()
	{
		rs_memset_s(&LogInfo, sizeof(LogInfo), 0, sizeof(LogInfo));
	}
}IpcLog_t;

typedef union _SUBTYPE_LOG_CHANGE_S_
{
	SysLogType_E SystemType;
	ConfigLogType_E ConfigType;
	AlarmLogType_E AlarmType;
	UserLogType_E AccountType;
	RecordLogType_E RecordType;
	StorageLogType_E StorageType;
}SUBTYPE_LOG_CHANGE_S;

typedef struct _log_search_input_t_
{
	LogTime_t	   Start;
	LogTime_t	   End;
	LogMainType_E  MainType;    
	RS_U16		   SubType;     
	RS_U8          reserve[2];
}LogSearchInput_t;

typedef struct _log_search_output_t_
{
	RS_S32	   TotalNum;	    
	RS_U32	   StructSize;	   /*sizeof(IpcLog_t)*/
	IpcLog_t   *pLog;
}LogSearchOutput_t;

typedef struct _log_search_para_t_
{
	LogSearchInput_t  Input;    
	LogSearchOutput_t Output;   
	RS_S32			  Result;   
}LogSearchPara_t;

typedef struct 
{
	RS_S32 UserKey;
	RS_S32 Reserve;
	LogSearchInput_t inputinfo;
}SearchLogReq_t;

#if 0
	 
	{
		logInfo:[
		time:{
			time:{
				week:2,
				second:32,
				minute:56,
				hour:6,
				day:16,
				month:9,
				year:2019,
			},
			timeVal:654518156851891545168498168465,		//RS_U64
		},											
		Level:0,			
		MainType:0,			
		SubType:0,			
		Operation:0,		
		SubInfo:{
			UserName:"admin",		
			IPaddr:"192.168.1.168",	
			OptResult:"Success",	
			... 
		},
		],
		Total:1000,
	}

	 
	{
		time:{
			time:{
				week:2,
				second:32,
				minute:56,
				hour:6,
				day:16,
				month:9,
				year:2019,
			},
			timeVal:654518156851891545168498168465,		//RS_U64
		},											
		MainType:0,			
		SubType:0,			
		Operation:0,		
		logInfo:[
			SubInfo:{
				UserName:"admin",		
				IPaddr:"192.168.1.168",	
				OptResult:"Success",	
				... 
			},
		],
		Total:1000,
	}
#endif
#endif
