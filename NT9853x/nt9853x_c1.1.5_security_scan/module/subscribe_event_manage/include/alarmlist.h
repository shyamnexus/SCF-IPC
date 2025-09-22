/********************************************************
  File name: alarmlist.h
  Author:wz gx
  Date: 2014/11/28
  Description: 
********************************************************/
#ifndef __ALARM_LIST_H_
#define __ALARM_LIST_H_
#include "commontype.h"
#include "commondef.h"
#include "commondebug.h"
#include <pthread.h>
#include "rfs.h"
#include <string.h>

#define MAX_ALARMLIST_COUNT (100 * MAX_CHN_NUM)
#define ALARM_START 1
#define ALARM_STOP  0

typedef enum _RS_ALARM_TYPE_E{
	IO_ALARM_E= 0,        	
	MOTION_ALARM_E,       	
	AI_ALARM_E,  			
	AVD_ALARM_E,  		 	
	AI_RULE_E,  	 	    
	VIDEOLOSS_ALARM_E, 		
	HDD_ALARM_E,          	
	DEVSTATUS_REPORT_E = 8, 
    TELMODULE_ALARM_E,      
	MDVR_ALARM_E,     		
	ICCARD_ALARM_E,     	
	RECORDSTATUS_ALARM_E,   
	HDDSTATUS_ALARM_E,      
	FTPUPGRADE_ALARM_E,     
    VIDEO_HIDE_ALARM_E = 18,
	OSC_ALARM_E,             
    PEALINE_ALARM_E,       
    PEAAREA_ALARM_E,       
	HD_ALARM_E,		   	   
	FD_ALARM_E,		       
	CC_ALARM_E,            
    INT_MANAGE_ALARM_E,     
    FISHEYE_CONFIG_E,        
    AUTOFOCUS_INFOR_E,
    MOTION_PIR_ALARM_E,
	MOTION_SEARCH_ALARM_E,		
	PREVIEW_CONFIG_E,
    DEVPARAM_CHANGE,
    SOUND_DETECTION_E = 32, 
    DEVPASSWD_CHANGING_E,
    CLIENT_AUTO_LOGOUT_TIME_CHANGE_E, 
    USER_LOGIN_E,
    STREAM_STATUS_CHANGE,
    ADMINUSER_INFO_CHANGE_E,
    IO_OUTPUT_ALARM_E,
	ALARM_AUDIO_PLAY_E,
    PRIVACY_MODE_E,			
    PRESET_NAME_E,			
    TRACE_MODE_E,			
    HANW_HTTPUPGRADE_E,		
    HDDSTATUS_E, 
    HANW_HTTPVER_E,			
    DEVNAME_CHANGE_E,   	
	HANW_CUS_AUDIOINFO_E,	
	AD_ALARM_E, 			
    CD_ALARM_E,            
    QD_ALARM_E,            
	LPD_ALARM_E,            
    RSD_ALARM_E,            
    REPORT_HDD_STATUS,		
	IO_ALARM_STATE_CHANGE_E,             
	REPORT_MOTION,			
	LOG_COLLECTION_E,  
    FIRE_DETECTION_ALARM_E, 
	MEASURE_ALARM_E,        
	COMBINED_ALARM_E,       
	PREVIEW_CONTROL_BTN_E,
	CLOUD_CONNET_STATE,
	HDDSTATUS_REGULAR_ALARM_E, 
	FACE_GROUP_ALARM_REPORT_E, 
	PLATE_GROUP_ALARM_REPORT_E, 
	USER_INFO_CHANGE_E,         
	CHNNAME_CHANGE_E,			 
	PREVIEW_PTZ_CONTROL_BTN_E,  
	FTP_CHECK_UPDATE_E, 
	STORAGE_DISK_REFRESH_E,
	SIGN_INFO_ALARM_E,
    ALARM_TYPE_MAX,
}TAG_ALARM_TYPE_E;

typedef enum tag_REBOOT_RES_CODE
{
	REBOOT_CODE_UNDEF = 0,
	REBOOT_CODE_UPGRADE = 1,	
	REBOOT_CODE_RESUME_DEF, 	
	REBOOT_CODE_WEB_REBOOT,		
	REBOOT_CODE_SET_NETWORK,	
	REBOOT_CODE_IMPORT_PARAM,	
	REBOOT_CODE_CFG_PARAM,		
	REBOOT_CODE_MAX
}REBOOT_RES_CODE;

typedef struct tag_GENERAL_ALARM_S{
	RS_S32 s32Channel;
    RS_S32 s32Status;      
    RS_S8  s8RecState;     
    RS_S8  s8RecSchedule;  
    RS_S8  s8MDRecEnable;  
    RS_U8  u8MsgValidFlagIPCWeb;//whether the msg is valid for IPC IE, 0:valid, 1:invalid (2016.10.28 add for IPC use);
    RS_U32 u32ProtocolType;
	RS_U32 u32Abilities; 
	RS_U32 u32SmartType;
	RS_U32 u32ChannelBit;
	RS_U32 u32AbilitiesEx;
	RS_U32 ClientLogoutTime;
	RS_U8  bBoxEnable : 1; 
	RS_U8  bBoxDisplay : 1;
	RS_U8  s8Reserve1 : 6;
	RS_U8  Userlogin;
	RS_S8  Username[32];
	RS_U32 u32TriggerChn;   
	RS_S8  UserInfoChangeId;
	RS_S8  s8Reserve[28];
}GENERAL_ALARM_S;

typedef struct {
	RS_S32 s32Channel;
	RS_S32 s32Status;      
	RS_S8  s8RecState;     
	RS_S8  s8RecSchedule;  
	RS_S8  s8MDRecEnable;  
	RS_U8  u8MsgValidFlagIPCWeb;//whether the msg is valid for IPC IE, 0:valid, 1:invalid (2016.10.28 add for IPC use);	
	RS_U32 u32ProtocolType;
	RS_U32 u32Abilities; 
	RS_U32 u32SmartType;
	RS_U32 u32ChannelBit;
	RS_S32 ChnId;
	RS_U32 MDState[18];
	record_time_t MDtime;
	RS_S8  s8Reserve[72];
}MOTION_SEARCH_ALARM_S;

typedef struct
{
	UINT StructSize;
	UINT chn;
	BYTE FloodLightMode;  
	BYTE FloodLightValue; 
	BYTE AudioAlarmSwitch; 
	BYTE FlashLight;    
	BYTE LineOutVolume;   
	BYTE FlashFrequency;
	BYTE isDualtalkWorking;	
    BYTE EnforcerLightSwitch;
	BYTE PrivacyProtectionSwitch; 
	BYTE reserve[55];
}PREVIEW_ALARM_S;

typedef enum tag_HDD_ALARM_TYPE_E{
	HDDSTATUS_NULL,
	HDDSTATUS_OK,
	HDDSTATUS_UNFORMAT,
	HDDSTATUS_FERROR,
	HDDSTATUS_FULL,
	HDDSTATUS_BAD,
	HDDSTATUS_LIMIT,
}HDD_ALARM_TYPE_E;


typedef struct tag_AI_ALARM_S {
    RS_U8 u8Channel;  
    RS_U8 u8RuleNo;   
    RS_U8 u8RuleEnable;
    RS_U8 u8RuleType;
    RS_U8 u8Direction;
    RS_U16 u16aiPoints[16];
    RS_S8 u8s8Reserve[63];
}AI_ALARM_S;

 
typedef enum {
	INTELLIGENT_STATUS_NONE_E = 0,//no signal
	INTELLIGENT_STATUS_INTELLIGENT_E, //p
	INTELLIGENT_STATUS_OSC_E,//O
	INTELLIGENT_STATUS_AVD_E,//A
	INTELLIGENT_STATUS_INTELLIGENT_AND_OSC_E,//p And O
	INTELLIGENT_STATUS_INTELLIGENT_AND_AVD_E,//p And A
	INTELLIGENT_STATUS_AVD_AND_OSC_E,//A and O
	INTELLIGENT_STATUS_ALL,//P and A and O
	INTELLIGENT_STATUS_MAX_E,
}RS_INTELLIGENT_STATUS_E;

typedef struct tag_FTPUPGRADE_ALARM_S
{
	RS_S8 UpgradeProcess;  
	RS_S8 UpgradeStatus;    
	RS_S8 reserved[2];
}FTPUPGRADE_ALARM_S;

typedef struct tag_HttpUPGRADE_ALARM_S
{
	RS_S8 UpgradeProcess;  
	RS_S8 UpgradeStatus;    
	RS_S8 reserved[2];
}HTTPUPGRADE_ALARM_S;

typedef struct{
    RS_S32      s32Channel;
    RS_U8       MainAudioSwitch;
    RS_U8       SubAudioSwitch;
    RS_U8       MobAudioSwitch;
}
Stream_Audio_Change_S;

typedef struct{
	RS_S8 date[16];
	RS_S8 filename[128];
}Log_Collection_ALARM_S;

typedef struct tag_COMBINED_ALARM_S{
	RS_S32 s32Status;      
	RS_S8  groupid;        
    RS_S8  customizedAlarmName[64]; 
    
}COMBINED_ALARM_S;


typedef struct{
	RS_U32 RecordAlarmType;  
	RS_U32 ChannelNum;       
	RS_U8 RecordStatus; 	 
	RS_U8 reserved[3];
    RS_U32  AllChanRecState; 
    RS_U32  SmartType;
	RS_U8 reserved2[4];
}RECORDSTATUS_ALARM_S;

typedef struct{
	RS_U8 HddStatus; 
	RS_U8 HddSN[32]; 
}HDDSTATUS_ALARM_S;

typedef struct{
	RS_S16 x1;
	RS_S16 y1;
	RS_S16 x2;
	RS_S16 y2;
}Rule_Line_S;

typedef struct {
	RS_U8 ChnSwitch;           
    RS_U8 RuleSwitch;          
    RS_U8 RuleType;            
    RS_U8 LineTwoWay;          
    RS_U8 reserver[4];
    Rule_Line_S RuleLine[32];	/*      64    , 32  ，          1  ，
								         8               */
	RS_U8 status;
	RS_U8 reserv[3];
}INTELLIGENNT_PEA_S;

typedef struct {
	RS_U8 ChnSwitch;         		  
    RS_U8 RuleSwitch;        	      
    RS_U8 reserve[6];
    RS_U8 RuleRectEnable[8];  	    
    Rule_Line_S RuleRect[32];	    
	RS_U8 status;
	RS_U8 reserv[3];
}INTELLIGENT_OSC_S;

typedef struct{
	INTELLIGENNT_PEA_S IntelligentPeaAlarm[32];
}INTELLIGENT_ALARM_S;

typedef struct{
	INTELLIGENT_OSC_S IntelligentOscAlarm[32];
}OSC_ALARM_S;


typedef struct
{
	BYTE code_mode;
	BYTE curShowMode;
	BYTE curStreamNum;
	BYTE unused[13];
}FISHEYE_ALARM_S;

typedef struct 
{
 	UINT StructSize; 
 	UINT ChannelMask;
    UINT curZoomValue;
    UINT zoomStep;
    UINT curFocusValue;
    UINT focusStep;
    BYTE autoFocusState;
    BYTE ShiftRange;
    BYTE unused[30];
}AUTOFOCUS_CONTROL;

typedef enum tag_SET_PARAMTYPE_E{
	SET_IMAGE_SETTING,
	SET_TYPE_MAX
}SET_PARAMTYPE_E;

typedef struct
{
	UINT StructSize;
	UINT chn;
	UINT pageType;
	UINT paramType;
	char reser[127];
}DEVPARAM_CHANGE_S;

typedef enum tag_TimeZone_E
{
	GMT_N_12_00,
	GMT_N_11_00,
	GMT_N_10_00,
	GMT_N_9_00,
	GMT_N_8_00,
	GMT_N_7_00,
	GMT_N_6_00,
	GMT_N_5_00,
	GMT_N_4_30,
	GMT_N_4_00,
	GMT_N_3_30,
	GMT_N_3_00,
	GMT_N_2_00,
	GMT_N_1_00,
	GMT,
	GMT_P_1_00,
	GMT_P_2_00,
	GMT_P_3_00,
	GMT_P_3_30,
	GMT_P_4_00,
	GMT_P_4_30,
	GMT_P_5_00,
	GMT_P_5_30,
	GMT_P_5_45,
	GMT_P_6_00,
	GMT_P_6_30,
	GMT_P_7_00,
	GMT_P_8_00,
	GMT_P_9_00,
	GMT_P_9_30,
	GMT_P_10_00,
	GMT_P_11_00,
	GMT_P_12_00,
	GMT_P_13_00,

}TimeZone_E;
	
typedef struct tag_FACE_GROUP_ALARM_S{
	unsigned int u32ChannelBit;
	char faceName[128];
	char grpName[128];
}FACE_GROUP_ALARM_S;

typedef struct tag_PLATE_GROUP_ALARM_S{
	unsigned int u32ChannelBit;
	unsigned char matched;
	char plateId[128];
	char grpName[128];
}FPLATE_GROUP_ALARM_S;

typedef struct  
{
	UINT chn;
	char ChnName[128];
}CHNNAME_CHANGE_S;

typedef struct tag_ALARM_INFO_S{
	TAG_ALARM_TYPE_E AlarmType;
	DateTime_t AlarmTime;
	TimeZone_E AlarmTimeZone;

	union
	{
		GENERAL_ALARM_S      GeneralAlarm;
		RECORDSTATUS_ALARM_S RecordStatusAlarm;
		HDDSTATUS_ALARM_S    HddStatusAlarm;
		FTPUPGRADE_ALARM_S   FtpUpgradeAlarm;
		
		
		AI_ALARM_S           AIAlarm;
		FISHEYE_ALARM_S      FishEyeAlarm;
		AUTOFOCUS_CONTROL  AutoFocusAlarm;
		MOTION_SEARCH_ALARM_S MotionSearchAlarm;
		PREVIEW_ALARM_S      PreviewAlarm; 
		DEVPARAM_CHANGE_S  DecParamChange;
		REBOOT_RES_CODE		RebootResCode;
		HTTPUPGRADE_ALARM_S  HttpUpgradeAlarm;
        Stream_Audio_Change_S StreamAudioChange;
		Log_Collection_ALARM_S LogCollectionAlarm;
		COMBINED_ALARM_S CombinedAlarm;
		FACE_GROUP_ALARM_S FaceGrpAlarm;
		FPLATE_GROUP_ALARM_S PlateGrpAlarm;
		CHNNAME_CHANGE_S ChnNameChangeAlarm;
	};
}ALARM_INFO_S;
#endif


