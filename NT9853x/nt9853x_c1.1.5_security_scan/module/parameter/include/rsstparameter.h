#ifndef __RS_ST_PARAMETER_H__
#define __RS_ST_PARAMETER_H__
#include "commondef.h"
#include "commonthread.h"
#include "producttype.h"
#ifdef _SUPPORT_NETWORK_ONVIF_
#include "onvifIpcLib.h"
#endif
#include "chip_sensor_define.h"
#include "json_param.h"

typedef enum _param_type_e_
{
 
	TYPE_KEY_OLD                 = 0,
 
	TYPE_SYSTEM_GENERAL_OLD 	 ,
	TYPE_SYSTEM_USER_OLD         ,
	TYPE_SYSTEM_NTP_OLD		     ,
	TYPE_SYSTEM_DST_OLD		     ,
	TYPE_SYSTEM_CAMERA_OLD		 = 5,
 
	TYPE_SCHEDULE_OLD    		 ,
 
	TYPE_STREAM_MAIN_OLD         ,
	TYPE_STREAM_SUB_OLD          ,
	TYPE_STREAM_MOBILE_OLD       ,
	TYPE_STREAM_AREA_OLD		 = 10,
 
	TYPE_RECORD_GENERAL_OLD	     ,
	TYPE_RECORD_COLOR_OLD   	 ,
	TYPE_RECORD_SMARTRECORD_OLD	 ,
	TYPE_RECORD_TIMINGSNAP_OLD   ,
	TYPE_RECORD_VOLUME_OLD       = 15,
 
	TYPE_LIVE_GENERAL_OLD		 ,
	TYPE_LIVE_OSD_OLD			 ,
	TYPE_LIVE_COVER_OLD			 ,
	TYPE_LIVE_INT_MANAGE_OLD     , 	//2016.03.09
	TYPE_PREVIEW_CTRL_OLD		 ,
 
	TYPE_NETWORK_GRNERAL_OLD     ,
	TYPE_NETWORK_3G_OLD          ,
	TYPE_NETWORK_WIFI_OLD        ,
	TYPE_NETWORK_PLATFORM_OLD	 ,
	TYPE_NETWORK_MOBILE_OLD		 ,
	TYPE_NETWORK_EMAIL_OLD       ,
	TYPE_NETWORK_DDNS_OLD		 ,
	TYPE_NETWORK_RTSP_OLD	     ,
	TYPE_NETWORK_FTP_OLD		 ,
	TYPE_NETWORK_CLOUD_OLD		 ,
	TYPE_NETWORK_P2P_OLD		 ,
	TYPE_NETWORK_IPFILTER_OLD	 ,
	TYPE_NETWORK_GB28181_OLD	 ,
	TYPE_NETWORK_FTPUPGRADE_OLD	 ,
	TYPE_NETWORK_PUSH_OLD	 	 ,
	TYPE_NETWORK_IPV6_OLD		 ,
	TYPE_NETWORK_EPLAT_OLD		 ,
	TYPE_NETWORK_ONVIF_OLD		 ,
	TYPE_NETWORK_IPEYE_OLD		 ,
	TYPE_NETWORK_VVPUSH_OLD		 ,
 
	TYPE_ALARM_IO_OLD			 ,
	TYPE_ALARM_MOTION_OLD	     ,
	TYPE_ALARM_OD_OLD			 ,
	TYPE_ALARM_NET_OLD			 ,
	TYPE_ALARM_PEA_LINE_OLD      , 	//2015.11.19
	TYPE_ALARM_PEA_PERIMETER_OLD , 	//2015.11.19
	TYPE_ALARM_OSC_OLD  		 ,
	TYPE_ALARM_PD_OLD            ,  //2016.03.09
	TYPE_ALARM_FD_OLD            ,  //2016.03.09
	TYPE_ALARM_CC_OLD            ,  //2016.03.09
	TYPE_ALARM_PIR_MOTION_OLD    ,
 
	TYPE_STORAGE_DEVICE_OLD      ,
	TYPE_PTZ_SETING_OLD          ,
	//TYPE_DOME_PTZ_INFO	 ,
	TYPE_SMART_SCHEDULE_OLD    	 ,
	TYPE_AUTOFOCUS_INFO_OLD		,
	TYPE_FISHEYE_SET_OLD,
	TYPE_STREAM_ALARM_OLD		 ,
	TYPE_HGINT_PARAM_OLD,
	TYPE_SYSTEM_USER_EX_OLD		 ,
	TYPE_BLACKWHITE_COLOR_OLD    ,

	TYPE_FLOODLIGHT_PARAM_OLD	 ,
	TYPE_MULIT_ROW_OSD_OLD		 ,
	TYPE_COUNT_CC_OLD			 ,
	TYPE_NETWORK_SNMP_OLD		 ,
	TYPE_IMPLIVE_PARAM_OLD		 = 65,
	TYPE_NETWORK_HTTPS_OLD       ,
	TYPE_NETWORK_HTTPS_FILE_OLD  ,
	TYPE_SYSTEM_CAMERA_NIGHT_OLD,
	TYPE_NETWORK_CLOUD_NEW_OLD	 ,
	TYPE_SOUND_DETECTION_OLD 	 = 70,
	TYPE_NETWORK_URMETHTTP_OLD	 ,
	TYPE_NETWORK_EMAIL_NEW_OLD	 ,
	TYPE_NETWORK_FTP_NEW_OLD	 ,
	TYPE_PTZ_SCHEDULE_SET_OLD	 ,
	TYPE_NETWORK_ONVIF_SET_OLD	 ,	//75
	TYPE_NAS_DEVICE_OLD,
	TYPE_NETWORK_OPENVPN_OLD	 ,
	TYPE_NETWORK_OPENVPN_FILE_OLD,
	TYPE_PIR_SCHEDULE_SET_OLD	 ,
	TYPE_RECORD_CAPTURE_OLD		 ,	//80
	TYPE_NETWORK_WIRELESS_OLD	 ,
	TYPE_NETWORK_IPFILTER_NEW_OLD,
	TYPE_NETWORK_MULTICAST_OLD	 ,
	TYPE_STREAM_FOURTH_OLD		 ,
	TYPE_MICROSEVEN_INFO_OLD	 ,
	TYPE_SYSTEM_NTPEX_OLD		 ,
	TYPE_LIVE_NEWOSD_OLD		 ,
	TYPE_PARAM_EXTRA_OLD		 ,
	TYPE_PRESET_INFO_PARAM_OLD	 ,
	TYPE_NETWORK_GB28181_NEW_OLD ,
	TYPE_OD_SCHEDULE_SET_OLD	 ,
	TYPE_NETWORK_WIFI_NEW_OLD	 ,
	TYPE_NETWORK_MOJING_OLD		 , 	//XING 
	TYPE_NETWORK_MOFANG_OLD		 ,
	TYPE_CUSTOM_RECORD_OLD		 ,
	TYPE_SMARTHOME_PARAM_OLD	 ,
	TYPE_ALARM_HEATMAP_OLD		 ,
	TYPE_HK_PTZ_INFO_OLD		 ,
	TYPE_NETWORK_IEEE8021X_OLD	 ,
	TYPE_ALARM_EVENT_OLD		 ,
	TYPE_ALARMFILE_PARAM_OLD	 ,
	TYPE_VoiceAlarm_PARAM_OLD    ,
	TYPE_MAX_OLD                  // 2016.03.09
}ParamTypeOld_E;

typedef enum _param_id_e_
{
	KEY_PARAM          	=0X51907001,
	SYSTEM_GENERAL     	=0X51907002,
	SYSTEM_USER        	=0X51907003,
	SYSTEM_NTP		   	=0X51907004,
	SYSTEM_DST		   	=0X51907005,
	SYSTEM_CAMERA	   	=0X51907006,
	SCHEDULE    	   	=0X51907007,
	STREAM_MAIN        	=0X51907008,
	STREAM_SUB         	=0X51907009,
	STREAM_MOBILE      	=0X51907010,
	RECORD_GENERAL	   	=0X51907011,
	RECORD_COLOR   	   	=0X51907012,
	RECORD_SMARTRECORD 	=0X51907013,
	RECORD_TIMINGSNAP  	=0X51907014,
	RECORD_VOLUME      	=0X51907015,
	LIVE_GENERAL	   	=0X51907016,
	LIVE_OSD		   	=0X51907017,
	LIVE_COVER		   	=0X51907018,
	NETWORK_GRNERAL    	=0X51907019,
	NETWORK_3G         	=0X51907020,
	NETWORK_WIFI       	=0X51907021,
	NETWORK_PLATFORM   	=0X51907022,
	NETWORK_MOBILE	   	=0X51907023,
	NETWORK_EMAIL      	=0X51907024,
	NETWORK_DDNS	   	=0X51907025,
	NETWORK_RTSP	   	=0X51907026,
	NETWORK_FTP		   	=0X51907027,
	NETWORK_CLOUD	   	=0X51907028,
	NETWORK_P2P		   	=0X51907029,
	NETWORK_IPFILTER   	=0X51907030,
	NETWORK_GB28181	   	=0X51907031,
	NETWORK_FTPUPGRADE 	=0X51907032,
	ALARM_IOALARM	   	=0X51907033,
	ALARM_MOTIONALARM  	=0X51907034,
	ALARM_PERIMETERLINE	=0X51907035,
	ALARM_OSCALARM     	=0X51907036,
	ALARM_ODALARM	   	=0X51907037,
	STORAGE_DEVICE     	=0X51907038,
	NETWORK_PUSH 	   	=0X51907039,
	NETWORK_IPV6	   	=0X51907040,
	ALARM_NETABNORMAL  	=0X51907041,
	ALARM_PERIMETER    	=0X51907042, // 2015.11.30
	STREAM_CUTAREA     	=0X51907043,
	ALARM_INT_HD       	=0X51907044, // 2016.03.09
	ALARM_INT_FD       	=0X51907045, // 2016.03.09
	ALARM_INT_CC       	=0X51907046, // 2016.03.09
	LIVE_INT_MANAGE	   	=0X51907047, // 2016.03.09
	PTZ_SETING 		   	=0X51907048,
	PTZ_DOME_INFO	   	=0X51907049,
	NETWORK_EPLAT 	   	=0X51907050,
	AUTOFOCUS_INFO     	=0x51907051,
	FISHEYE_SET        	=0X51907052,
	PREVIEW_CTRL	   	=0X51907053,
	ALARM_PIR_MOTION   	=0X51907055,
	NETWORK_ONVIF 	   	=0X51907056,
	NETWORK_IPEYE      	=0X51907057,
	RECORD_BWCOLOR     	=0X51907058,
	STREAM_ALARM	   	=0X51907059,
	NETWORK_VVPUSH     	=0X51907060,
	HG_INT_PARAM	   	=0X51907061,
	SYSTEM_USER_EX     	=0X51907062,
	MULIT_ROW_OSD      	=0X51907063,
	FLOODLIGHT_PARAM   	=0X51907064,
	NETWORK_SNMP	   	=0X51907065,
	ALARM_CC_COUNT     	=0X51907066,
	IMPLIVE_PARAM	   	=0X51907067,
	SYSTEM_CAMERA_NIGHT	=0x51907068,
	NETWORK_HTTPS      	=0X51907069,
	NETWORK_HTTPS_FILE 	=0X51907070,
	NETWORK_CLOUD_NEW  	=0X51907071,
	SOUND_DETECTION    	=0X51907072,
	NETWORK_URMETHTTP  	=0x51907073,
	NETWORK_EMAIL_NEW  	=0X51907074,
	NETWORK_FTP_NEW    	=0X51907075,
	PTZ_SCHEDULE_SET   	=0X51907076,
	NETWORK_ONVIF_SET  	=0X51907077,
	NAS_DEVICES		   	=0X51907078,
	NETWORK_OPENVPN    	=0X51907079,
	NETWORK_OPENVPN_FILE =0X51907080,
	PIR_SCHEDULE_SET   	=0X51907081,
	RECORD_CAPTURE   	=0X51907082,
	NETWORK_WIRELESS   	=0X51907083,
	NETWORK_IPFILTER_NEW =0X51907084,
	NETWORK_MULTICAST  	=0X51907085,
	STREAM_FOURTH		=0X51907086,
	MICROSEVEN_INFO    	=0X51907087,
	SYSTEM_NTPEX       	=0X51907088,
	LIVE_NEWOSD        	=0X51907089,
	EXTRA_PARAM			=0X51907090,
	PRESET_INFO_PARAM  	=0X51907091,
	NETWORK_GB28181_NEW	=0X51907092,
	OD_SCHEDULE_SET   	=0X51907093,
	NETWORK_WIFI_NEW   	=0X51907094,
	NETWORK_MOJING     	=0X51907095,
	NETWORK_MOFANG     	=0X51907096,
	CUSTOM_RECORD 		=0X51907097,
	SMARTHOME_PARAM    	=0X51907098,
	ALARM_INT_HEATMAP   =0X51907099,
	HK_PTZ_INFO			=0X51907100,
	NETWORK_IEEE8021X   =0X51907101,
	ALARM_EVENTMOTION	=0X51907102,
	ALARMFILE_PARAM		=0X51907103,
}ParamID_E; 

#define MAXID_PARAM		ALARMFILE_PARAM		 
#define VALID_PIDE(bit) ((bit >= KEY_PARAM) && (bit <= MAXID_PARAM))

typedef enum _json_param_type_e_
{
    JPT_MOBILEINFO_OLD = 0,
    JPT_PEEKLIOCFG_OLD,
    JPT_AIFACEATD_OLD,
    JPT_HEATMAP_OLD,
    JPT_SCHEDULE_OLD,
	JPT_RECOVERPWD_OLD = 5,
	JPT_AIFACEATT_OLD,
	JPT_OSD_OLD,
	JPT_AUTOTESTCFG_OLD,
	JPT_OPD_SMART_OLD,
	JPT_SVD_SMART_OLD = 10,
	JPT_FDD_SMART_OLD,
	JPT_BBD_SMART_OLD,
	JPT_CROWDAREA_OLD,		
	JPT_CROWDQUE_OLD,		
	JPT_LPD_OLD = 15,		
	JPT_RSD_OLD,			
	JPT_USERLOGININFO_OLD, 	
	JPT_AIFUNC_SCHEDULE_OLD,
	JPT_PTZ_OLD,			
	JPT_PUSHMSGPARAM_OLD,	
    JPT_EXTENDEDPARAM_OLD,	
	JPT_DETERRENCEPARAM_OLD,
	JPT_IEEE8021X_OLD, 
    JPT_MAX_OLD,
}JsonParamTypeOld_E;

typedef enum _json_schedule_type_e_
{
    JST_REC_NORMAL_OLD, JST_REC_MOTION_OLD, JST_REC_IO_OLD, JST_REC_PIR_OLD, JST_REC_SMART_OLD, JST_REC_SD_OLD, JST_REC_VT_OLD, JST_REC_PID_OLD, JST_REC_LCD_OLD, JST_REC_SOD_OLD, JST_REC_PD_OLD, JST_REC_FD_OLD, JST_REC_CC_OLD, JST_REC_FR_OLD, JST_REC_FATT_OLD, JST_REC_CD_OLD, JST_REC_QD_OLD, JST_REC_LPD_OLD, JST_REC_LPR_OLD, JST_REC_RSD_OLD,
    JST_CAP_NORMAL_OLD, JST_CAP_MOTION_OLD, JST_CAP_IO_OLD, JST_CAP_PIR_OLD, JST_CAP_SMART_OLD, JST_CAP_SD_OLD, JST_CAP_VT_OLD, JST_CAP_PID_OLD, JST_CAP_LCD_OLD, JST_CAP_SOD_OLD, JST_CAP_PD_OLD, JST_CAP_FD_OLD, JST_CAP_CC_OLD, JST_CAP_FR_OLD, JST_CAP_FATT_OLD, JST_CAP_CD_OLD, JST_CAP_QD_OLD, JST_CAP_LPD_OLD, JST_CAP_LPR_OLD, JST_CAP_RSD_OLD,
    JST_EVT_NORMAL_OLD, JST_EVT_MOTION_OLD, JST_EVT_IO_OLD, JST_EVT_PIR_OLD, JST_EVT_SMART_OLD, JST_EVT_SD_OLD, JST_EVT_VT_OLD, JST_EVT_PID_OLD, JST_EVT_LCD_OLD, JST_EVT_SOD_OLD, JST_EVT_PD_OLD, JST_EVT_FD_OLD, JST_EVT_CC_OLD, JST_EVT_FR_OLD, JST_EVT_FATT_OLD, JST_EVT_CD_OLD, JST_EVT_QD_OLD, JST_EVT_LPD_OLD, JST_EVT_LPR_OLD, JST_EVT_RSD_OLD,
    JST_ALM_NORMAL_OLD, JST_ALM_MOTION_OLD, JST_ALM_IO_OLD, JST_ALM_PIR_OLD, JST_ALM_SMART_OLD, JST_ALM_SD_OLD, JST_ALM_VT_OLD, JST_ALM_PID_OLD, JST_ALM_LCD_OLD, JST_ALM_SOD_OLD, JST_ALM_PD_OLD, JST_ALM_FD_OLD, JST_ALM_CC_OLD, JST_ALM_FR_OLD, JST_ALM_FATT_OLD, JST_ALM_CD_OLD, JST_ALM_QD_OLD, JST_ALM_LPD_OLD, JST_ALM_LPR_OLD, JST_ALM_RSD_OLD,
    JST_ELM_NORMAL_OLD, JST_ELM_MOTION_OLD, JST_ELM_IO_OLD, JST_ELM_PIR_OLD, JST_ELM_SMART_OLD, JST_ELM_SD_OLD, JST_ELM_VT_OLD, JST_ELM_PID_OLD, JST_ELM_LCD_OLD, JST_ELM_SOD_OLD, JST_ELM_PD_OLD, JST_ELM_FD_OLD, JST_ELM_CC_OLD, JST_ELM_FR_OLD, JST_ELM_FATT_OLD, JST_ELM_CD_OLD, JST_ELM_QD_OLD, JST_ELM_LPD_OLD, JST_ELM_LPR_OLD, JST_ELM_RSD_OLD,
    JST_FTP_NORMAL_OLD, JST_FTP_MOTION_OLD, JST_FTP_IO_OLD, JST_FTP_PIR_OLD, JST_FTP_SMART_OLD, JST_FTP_SD_OLD, JST_FTP_VT_OLD, JST_FTP_PID_OLD, JST_FTP_LCD_OLD, JST_FTP_SOD_OLD, JST_FTP_PD_OLD, JST_FTP_FD_OLD, JST_FTP_CC_OLD, JST_FTP_FR_OLD, JST_FTP_FATT_OLD, JST_FTP_CD_OLD, JST_FTP_QD_OLD, JST_FTP_LPD_OLD, JST_FTP_LPR_OLD, JST_FTP_RSD_OLD,
	JST_VDL_NORMAL_OLD, JST_VDL_MOTION_OLD, JST_VDL_IO_OLD, JST_VDL_PIR_OLD, JST_VDL_SMART_OLD, JST_VDL_SD_OLD, JST_VDL_VT_OLD, JST_VDL_PID_OLD, JST_VDL_LCD_OLD, JST_VDL_SOD_OLD, JST_VDL_PD_OLD, JST_VDL_FD_OLD, JST_VDL_CC_OLD, JST_VDL_FR_OLD, JST_VDL_FATT_OLD, JST_VDL_CD_OLD, JST_VDL_QD_OLD, JST_VDL_LPD_OLD, JST_VDL_LPR_OLD, JST_VDL_RSD_OLD,
    JST_CLD_NORMAL_OLD, JST_CLD_MOTION_OLD, JST_CLD_IO_OLD, JST_CLD_PIR_OLD, JST_CLD_SMART_OLD, JST_CLD_SD_OLD, JST_CLD_VT_OLD, JST_CLD_PID_OLD, JST_CLD_LCD_OLD, JST_CLD_SOD_OLD, JST_CLD_PD_OLD, JST_CLD_FD_OLD, JST_CLD_CC_OLD, JST_CLD_FR_OLD, JST_CLD_FATT_OLD, JST_CLD_CD_OLD, JST_CLD_QD_OLD, JST_CLD_LPD_OLD, JST_CLD_LPR_OLD, JST_CLD_RSD_OLD,
	JST_CDV_NORMAL_OLD, JST_CDV_MOTION_OLD, JST_CDV_IO_OLD, JST_CDV_PIR_OLD, JST_CDV_SMART_OLD, JST_CDV_SD_OLD, JST_CDV_VT_OLD, JST_CDV_PID_OLD, JST_CDV_LCD_OLD, JST_CDV_SOD_OLD, JST_CDV_PD_OLD, JST_CDV_FD_OLD, JST_CDV_CC_OLD, JST_CDV_FR_OLD, JST_CDV_FATT_OLD, JST_CDV_CD_OLD, JST_CDV_QD_OLD, JST_CDV_LPD_OLD, JST_CDV_LPR_OLD, JST_CDV_RSD_OLD,
    JST_FLT_NORMAL_OLD, JST_FLT_MOTION_OLD, JST_FLT_IO_OLD, JST_FLT_PIR_OLD, JST_FLT_SMART_OLD, JST_FLT_SD_OLD, JST_FLT_VT_OLD, JST_FLT_PID_OLD, JST_FLT_LCD_OLD, JST_FLT_SOD_OLD, JST_FLT_PD_OLD, JST_FLT_FD_OLD, JST_FLT_CC_OLD, JST_FLT_FR_OLD, JST_FLT_FATT_OLD, JST_FLT_CD_OLD, JST_FLT_QD_OLD, JST_FLT_LPD_OLD, JST_FLT_LPR_OLD, JST_FLT_RSD_OLD,
    JST_SRN_NORMAL_OLD, JST_SRN_MOTION_OLD, JST_SRN_IO_OLD, JST_SRN_PIR_OLD, JST_SRN_SMART_OLD, JST_SRN_SD_OLD, JST_SRN_VT_OLD, JST_SRN_PID_OLD, JST_SRN_LCD_OLD, JST_SRN_SOD_OLD, JST_SRN_PD_OLD, JST_SRN_FD_OLD, JST_SRN_CC_OLD, JST_SRN_FR_OLD, JST_SRN_FATT_OLD, JST_SRN_CD_OLD, JST_SRN_QD_OLD, JST_SRN_LPD_OLD, JST_SRN_LPR_OLD, JST_SRN_RSD_OLD,
    JST_EFT_NORMAL_OLD, JST_EFT_MOTION_OLD, JST_EFT_IO_OLD, JST_EFT_PIR_OLD, JST_EFT_SMART_OLD, JST_EFT_SD_OLD, JST_EFT_VT_OLD, JST_EFT_PID_OLD, JST_EFT_LCD_OLD, JST_EFT_SOD_OLD, JST_EFT_PD_OLD, JST_EFT_FD_OLD, JST_EFT_CC_OLD, JST_EFT_FR_OLD, JST_EFT_FATT_OLD, JST_EFT_CD_OLD, JST_EFT_QD_OLD, JST_EFT_LPD_OLD, JST_EFT_LPR_OLD, JST_EFT_RSD_OLD,
	JST_IMAGE_SET_OLD,  JST_IRCUT_MODE_OLD, JST_FUN_FD_OLD, JST_FUN_PVD_OLD, JST_FUN_PID_OLD, JST_FUN_LCD_OLD, JST_FUN_SOD_OLD, JST_FUN_CC_OLD, JST_FUN_HM_OLD, JST_FUN_CD_OLD, JST_FUN_QD_OLD, JST_FUN_LPD_OLD, JST_FUN_RSD_OLD,
    JST_MAX_OLD,
}JsonScheduleTypeOld;

typedef enum _json_schedule_week_e_
{
	JSW_SUN,
	JSW_MON,
	JSW_TUE,
	JSW_WED,
	JSW_THU, 
	JSW_FRI,
	JSW_SAT,
	JSW_MAX
}JsonScheduleWeek;

typedef enum _default_schedule_type_e_
{
	TYPE_SCHEDULE_IMAGE_OLD,
	TYPE_SCHEDULE_NORMALRECORD_OLD,
	TYPE_SCHEDULE_EVENT_OLD,
	TYPE_SCHEDULE_INT_OLD,
	TYPE_SCHEDULE_CAPTURE_OLD,
	TYPE_SCHEDULE_MAX_OLD
}DefaultScheduleTypeOld;

 
typedef struct _alarm_crowdParam_old_t_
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
	RS_U8		Sensitive;			 
	RS_U16		MaxDetNum;			 
	RS_U16		MaxProTime;			 
	RS_U16		MaxPixel;			 
	RS_U16		MinPixel;			 
	RS_U8		IVALines;			 
	RS_U8		DeterrenceLinkSwitch; 
	Point_t 	RuleLine[32];		 
	RS_U8 		Scene;				 
	RS_U8		FtpVdUploadSwitch;    
	RS_U8       CloudVdSwitch;	    
	RS_U8		DrawLineEnable;		 
	RS_U8       resver2[252];
}CDQDParamOld_t;
COMPILEVERIFY(sizeof(CDQDParamOld_t));

typedef struct _alarm_LPD_Param_old_t_
{
    RS_U8  		ChnSwitch;           
	RS_S8 		AlarmOutManager[4];  
    RS_U8  		AlarmOutTime;        
	RS_U8       RecordSwitch;       /* Record  switch */
    RS_U8  		RecordDelayTime;     
	RS_U8       EmailSwitch;         
	RS_U8		FtpPicSwitch;    	 
	RS_U8		FtpVdSwitch;  		 
	RS_U8		CloudPicSwitch;      
	RS_U8       CloudVdSwitch;	     
	RS_U8		DeterrenceLinkSwitch; 
	
	RS_U8		SnapInterval;		 
	RS_U8  		RuleSwitch;          
    RS_U8  		DetectMode;          
	RS_U8		Sensitive;			 
	RS_U8		DrawLineSwitch;		 
	RS_U8		resver1[2];
	RS_U8		LPDEnhance;
	RS_U8		DayEnhanceLevel;
	RS_U8		NightEnhanceLevel;
	Point_t 	RuleLine[16];		 
	RS_U8		resver2[128];
    RS_U8		SnapModel;			 
    RS_U8		SnapFrameNum;		 
    RS_U8		resver3[4];
    RS_U16		MinPixel;            
    RS_U8		DetectRange;		 
    RS_U8 		DetectType;          
	RS_U8		resver4[2];
    RS_U16		MaxPixel;            
	RS_U8		resver5[2];
}LPDParamOld_t;
COMPILEVERIFY(sizeof(LPDParamOld_t));

typedef struct _alarm_RSD_Param_old_t_
{
    RS_U8  		ChnSwitch;           
	RS_S8 		AlarmOutManager[4];  
    RS_U8  		AlarmOutTime;        
	RS_U8       RecordSwitch;       /* Record  switch */
    RS_U8  		RecordDelayTime;     
	RS_U8       EmailSwitch;         
	RS_U8		FtpPicSwitch;    	 
	RS_U8		FtpVdSwitch;  		 
	RS_U8		CloudPicSwitch;      
	RS_U8       CloudVdSwitch;	     
	RS_U8		DeterrenceLinkSwitch; 
	RS_U8		Sensitive;			 
	RS_U8		DetectType;			 
	RS_U8		resver[8];
}RSDParamOld_t;
COMPILEVERIFY(sizeof(RSDParamOld_t));

typedef struct _user_login_info_old_t_
{
	RS_S8  LoginIPAddr[32];
	RS_S8  Time[16];
}LoginInfoOld_t;
COMPILEVERIFY(sizeof(LoginInfoOld_t));

typedef struct _user_info_old_t_
{
	RS_S8  LoginNum;
	RS_S8  reserve[7];
	LoginInfoOld_t LoginInfo[10];  
}UserInfoOld_t;
COMPILEVERIFY(sizeof(UserInfoOld_t));

typedef struct _AI_Func_Schedule_Param_old_t_
{
    RS_U8  		Switch;           
    RS_U8       ThermalSwitch;    
	RS_U8		resver[6];
}AIFuncSchedParamOld_t;
COMPILEVERIFY(sizeof(AIFuncSchedParamOld_t));

typedef struct _Push_Msg_Param_old_t_
{
	RS_U32		hddPushSub;		  
    RS_U8  		hddPush;           
	RS_U8		motionAlarm;
	RS_U8		ioAlarm;
	RS_U8		smartAlarm;
	RS_U8		pirAlarm;
	RS_U8		resver[7];
}PushMsgParamOld_t;
COMPILEVERIFY(sizeof(PushMsgParamOld_t));

 
typedef struct _Dome_Track_Param_old_t_
{
	RS_U8		u8AutoTrackSwitch;		 
	RS_U8		u8TrackPresetCusPos;		 
	RS_U32		u8TrackingZoomRatio;	 
	RS_U32		u8TrackingDuration;		 
	RS_U8		u8PDTrackSwitch;		 
	
	
}DomeTrackParamOld_t;

typedef struct _Dome_WatchMode_Param_old_t_
{
	RS_U8		u8WatchModeTime;		 
	RS_U8		u8WatchModeMode;		 
	RS_U8		u8WatchModeNum;		 
}DomeWatchModeParamOld_t;

typedef struct _Dome_Tour_Param_old_t_
{
	RS_U8		u8Trace[4][32];  
	RS_U8		u8TraceInterval; 
	RS_U8		u8TraceState; 
}DomeTourParamOld_t;

typedef struct _Dome_LineScan_Param_old_t_
{
	RS_U8		u8lineScanArea;		 
	RS_U8		u8lineScanSpeed;	 
}DomeLineScanParamOld_t;

typedef struct _Dome_PatternScan_Param_old_t_
{
	RS_U8		u8PatternTrack[4];		 
	RS_U8		u8PatternState;		 
}DomePatternScanParamOld_t;

typedef struct _Dome_Ptz_Pan_Tilt_Param_old_t
{
	RS_S32		s32IsSetPos;
	RS_S32		s32SavePanStep;		 
	RS_S32		s32SaveTiltStep;		 
}DomePtzPanTiltParamOld_t;

typedef struct _Dome_Point_Param_old_t
{
	RS_U32		u32PointTimesNum;  

}DomePointParamOld_t;


typedef struct _Dome_Ptz_Param_old_t_
{
	DomeTrackParamOld_t stDomeTrackParam;
	DomeWatchModeParamOld_t stDomeWatchModeParam;
	DomeTourParamOld_t stDomeTourParam;
	DomeLineScanParamOld_t stDomeLineScanParam;
	DomePatternScanParamOld_t stDomePatternScanParam;
	DomePtzPanTiltParamOld_t stDomePtzPanTiltParam;
	DomePointParamOld_t stDomePointParam;
}DomeParamOld_t;
COMPILEVERIFY(sizeof(PushMsgParamOld_t));

typedef struct _Extended_Param_old_t_
{
	RS_S8		DropboxtokenEx[128];		  
}ExtendedParamOld_t;
COMPILEVERIFY(sizeof(ExtendedParamOld_t));

typedef struct _Deterrence_Param_old_t_
{
	RS_S32		FloodLightLinkSwitch;		  
	RS_S32		WarningLightLinkSwitch;		 
	RS_S32		SirenLinkSwitch;			 
}DeterrenceParamOld_t;

typedef struct _HttpsCustomCertificate_Param_t_
{
    RS_S32 https_custom_size[2];                      
    RS_S8 https_custom_integrality[SHA256_CIPHER_LEN];   
    RS_S8 https_custom_certificate[COMM_NAME_LENGTH * 64 * 2];    
}HttpsCustomCertificateParamOld_t;

typedef struct _New_network_IEEE8021X_Param_t_
{
    RS_S8 user_name[COMM_NAME_LENGTH];                
    RS_S8 password[COMM_NAME_LENGTH];                 

    HttpsCustomCertificateParamOld_t ca_cert;                  
    HttpsCustomCertificateParamOld_t client_cert;              
    HttpsCustomCertificateParamOld_t private_key;              
    char private_key_password[COMM_NAME_LENGTH];     

    RS_S32 ieee8021x_switch;                  
    RS_S32 auth_methods;                      
}NEW_IEEE8021XParamOld_t;

/*********************************************  Key param  ****************************************************/
typedef struct _key_param_old_t_
{
	SensorType_E    SensorType;      	 
	MainboardType_E MainBoardType;   	 
	ChipType_E    	ChipType;        	 
	RS_U32     		LanguageMask;
	RS_U32    		IECustom;        	 
	RS_U32      	UpgradeAddr;     	 
	RS_U64      	DeviceTypeCode;  	 
    RS_S8 			LogoVer[24];
    RS_S8 			BootVer[24];
    RS_S8 			KernelVer[24];
    RS_S8 			RootfsVer[24];
    RS_S8			AppVer[24];
    RS_S8 			IEVer[24];
	RS_S8       	MacAddr[6];
	RS_S8       	ServiceID[32];
	RS_S8       	DeviceName[32];
	RS_U8       	TvSystem;        	 
	RS_U8    		CurLanguage;
	RS_U8    		SupportSdCard; 	 	 
	RS_S8			DeviceType[32];	 	 
	RS_S8       	ProductType[64]; 	 
	RS_U16      	ClientPort;      	 
    RS_U16      	WebPort;         	 
	RS_S8       	KeyUsedMagic[16];	 
	RS_S8       	MainBoard[16];   	 
	RS_S8			hostName[32];	 	 
	RS_U32      	ExtendIELangMask;
	RS_U8 			AFVersion[16];
	RS_U32 			KeyParamSwitch;		 
	RS_S8 			KeyParamFlag[2];	 
	RS_U16			KeyParamVer;
	RS_U32			IpcParamSize;
	RS_U8			ParamType;			 
	RS_S8       	ServiceIDEx[32];
	RS_U8			MainStreamRes;
#if defined(_SUPPORT_PARAM_COMPRESS_) || defined(_SUPPORT_PARAM_ENCRYPTION_)
	RS_U32			IpcParamComprSize;
    RS_U8 			GcmTag[16];
    RS_U8 			GcmSalt[16];
    RS_U8			LilinFuncsFeature;		/****************************************************
    										*	lilin funcs feature:
    										*			bit0 IE Feature -- 1 Complete 0 Simple
    										*			bit1 IE Connect -- 1 yes 0 no
    										*			bit2 Rtsp Connect -- 1 yes 0 no
    										*			bit3 Lilin Funcs applay -- 1 yes 0 no
    										*****************************************************/
	RS_U32          u32JsonParamSize[2];     
	RS_U8			u8JsonParamMask[8];     /* json param mask: must be PARAM_JSON_MAGIC */
	RS_S8			KeyResetUnbindFlag; 	 

	RS_S8			LoaderVer[24];
	RS_S8			FdtVer[24];
	RS_U8			reserve[154];
	//RS_U8			reserve[202];
#endif
}KeyParamOld_t;
COMPILEVERIFY(sizeof(KeyParamOld_t));

/*********************************************  System Param  *************************************************/
typedef struct _sys_general_param_old_t_
{
	RS_U32      LangUseFlag;     	 
	RS_U8       CurrentLang;     	 
	RS_U8       VideoFormat;     	 
    RS_U8       DateMode;        	 
    RS_U8       TimeMode;        	 
    RS_U8       AutoMaintainSwitch;	 
    RS_U8       MaintainPeriod1; 	 
    RS_U8       MaintainPeriod2; 	 
    RS_U8       Time[4];         	 
	RS_U8       P2PSwitch;       	/* ON:0/1,OFF:2*/
	RS_U8       WatermarkSwitch;
	RS_U8       SystremLightSwitch;	 
	RS_U8  		FanSwitch:1;	 
    RS_U8  		reserve1:7;		 
	RS_U8       reserve[1];
	RS_U32     	ClientAutoLogoutTime;
}SysGeneralParamOld_t;
COMPILEVERIFY(sizeof(SysGeneralParamOld_t));

typedef struct _sys_user_param_old_t_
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
	RS_U8       OnvifUserType;   	 
	RS_U8  		FirstLoginFlag;
}UserParamOld_t;
COMPILEVERIFY(sizeof(UserParamOld_t));

typedef struct _sys_user_param_ex_old_t_
{
	RS_U8  		RtspRight;
	RS_U8		OnvifRight; 		
	DateTime_t	stLastModifyPasswd;	
	RS_U8  		reserve[6];
}UserParamExOld_t;
COMPILEVERIFY(sizeof(UserParamExOld_t));

typedef struct _sys_ntp_param_old_t_
{
	RS_U8       NtpSwitch;        
	RS_U8       NtpServer;        
	RS_U16      NtpPort;          
	RS_U16      SyncPeriod;       
	RS_U8       TimeZone;         
	RS_U8       NtpServAddr[64]; //
	RS_U8       IsGmtCstFlag;
	RS_U8		UTCZoneName[128];
}NtpParamOld_t;
COMPILEVERIFY(sizeof(NtpParamOld_t));

typedef struct _sys_ntp_paramex_old_t_
{
	RS_S8       NtpServAddrbackup[64];
}
NtpParamExOld_t;
COMPILEVERIFY(sizeof(NtpParamExOld_t));

typedef struct _sys_dst_param_old_t_
{
	RS_SLONG    StartSecond;      
	RS_SLONG    EndSecond;        
    RS_S8       StartHour[4];     
    RS_S8       EndHour[4];       
    RS_S8       StartDate[4];     
    RS_S8       EndDate[4];       
    RS_U8       StartMonth;       
    RS_U8       EndMonth;         
    RS_U8       StartWeek;        
    RS_U8       EndWeek;          
	RS_U8       StartWeekDay;     
	RS_U8       EndWeekDay;       
    RS_U8       DstSwitch;        
    RS_U8       DstMode;          
	RS_BOOL     HaveDstTime;      
    RS_U8       OffSet;           
	RS_U8       reserve[3];
}DstParamOld_t;
COMPILEVERIFY(sizeof(DstParamOld_t));

/*typedef struct{
	BYTE Hour;
	BYTE Minute;
	BYTE Second;
	BYTE rev;
}TimeSet_t;*/

typedef struct _sys_camera_param_old_t_
{
	RS_U8       IRCutMode;		    
	RS_U8       IRCutDelay;		 /* 0~36;unit:s */  
	RS_U8       IRCutSensitive;	 /* 0:Hight;1:Midd;2:Low */
	RS_U8       IRFuncType;  	  
	RS_U8       Mirror;        	  
 	RS_U8       Flip;             
	RS_U8       Rotate;			  
	 
	RS_U8       BackLightMode;   /* 0:disable, 1:enable default:0 //2：UP  3:DOWN  4: LEFT 5: RIGHT 6:GLOBAL */
	RS_U8       BackLightLevel;  /* 0:low, 1:middle, 2:high default: 1  //if mode>=2  level：1~15  default：2 */
	 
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
	 
	RS_U8       ShutterMode;      
	RS_U8       ShutterSpeed;     
	RS_U8       FlickerCtrl;      
	RS_U8 		IRISEnable;		  
	RS_U8   	AutoFocusSwitch;  
	RS_U8		LEDEnable;          /*0/1/3:ON;4:OFF,2:auto,5:manual IR LED Light*/  
	RS_U8		BackLightZone;		 
	RS_U8		BackLightSwitch;	/* blcklight really on or off ??  0 is real off, 1 is real on  */
	RS_U8		BackLightLevelBp;	/* 0x1 -- 0xf */
	RS_U8       NewParamUsedCheck;	/*  bit   ，  1                ，  0         
										bit 0  --> BLC level ##     0/1/2         ，    1-15      
										bit 1  --> AGC level ##     0/1/2/3  off/low/middle/high，     IPC   AgcMode    
										....
									*/
	RS_U8       IRLEDStrength;		   
	TimeSet_t 	StartTime;			 
	TimeSet_t 	EndTime;			 
	RS_U8   	CameraParamMode; 	 
	RS_U8 		AntiShakeEnable;  	 
	RS_U8 		AntiShakeLevel;		 
	RS_U8       HLCSwitch; 			 
	RS_U8       HLCStrength;		 
	RS_U8       IRLEDStrengthEx;	   
	RS_U8       ShutterSpeedMax;  	 
	RS_U8       ShutterSpeedMin;  	 
	RS_U8       IrisValue;  	     
	RS_U8       IrisMax;             
	RS_U8       IrisMin;             
	RS_U8		ImageSetting;		 
	RS_U8		WhiteLight;			 
	RS_U8       ImageSensitivity;	 
	RS_U8       WarmLightLevel;		 
	RS_U8       reserve1[1];
}CameraParamOld_t;
COMPILEVERIFY(sizeof(CameraParamOld_t));

#ifdef _SUPPORT_URMETFOCUS_
typedef struct _AUTO_FOCUS_INFO_OLD_T_
{
	RS_U32 channel;
	RS_U32 structsize;
	RS_U8  AFMode;
	RS_U8  PowerMode;
	RS_U8  TDNAFSwitch;					
	RS_U8  LensInitSwitch;
	RS_U16 ZoomPos;	
	RS_U16 FocusPos;	
	RS_U16 ZoomStep;	
	RS_U16 FocusStep;		
	RS_U16 ZoomFocusShift;
	RS_U16 UrmetZoomPos; 	
	RS_U8  bResetFlag; 
	RS_U8  UrmetWIDEModeFlag; 
	RS_U16  CalibShiftPostion;		
	RS_U16  NewZoomFocusShift;	
	RS_U8  UrmetSaveFlag;
	RS_U8  Reserved[1];
}AUTO_FOCUS_INFO_OLD_T;
COMPILEVERIFY(sizeof(AUTO_FOCUS_INFO_OLD_T));
#else
typedef struct _AUTO_FOCUS_INFO_OLD_T_
{
	RS_U32 channel;
	RS_U32 structsize;
	RS_U8  AFMode;
	RS_U8  PowerMode;
	RS_U8  TDNAFSwitch;
	RS_U8  LensInitSwitch;
	RS_U16	ZoomPos;	
	RS_U16	FocusPos;	
	RS_U16 ZoomStep;	
	RS_U16 FocusStep;		
	RS_U16 ZoomFocusShift;
	RS_U8  bResetFlag;  
	RS_U8  PosiModeSaveFlag;	
	RS_U16 PosiModeZoomPos; 	
	RS_U16  CalibShiftPostion;		
	RS_U16  NewZoomFocusShift;
	RS_U8  Reserved[2];
}AUTO_FOCUS_INFO_OLD_T;
COMPILEVERIFY(sizeof(AUTO_FOCUS_INFO_OLD_T));
#endif

typedef struct _VERTICA_HORIZON_INFO_OLD_T_
{
	RS_U32 channel;
	RS_U32 structsize;
	RS_U16 VerticalPos;			
	RS_U16 HorizonPos;			
	RS_U16 VerticalStagesCounter;
	RS_U16 HorizonStagesCounter;
	RS_U8  Reserved[48];
}Vertica_Horizon_Info_Old_T;
COMPILEVERIFY(sizeof(Vertica_Horizon_Info_Old_T));

typedef struct _sys_param_old_t_
{
	SysGeneralParamOld_t General;
	UserParamOld_t       User[MAX_USER_NUM];  
	NtpParamOld_t        Ntp;
	DstParamOld_t        Dst;
	CameraParamOld_t     Camera[MAX_CHN_NUM];
	AUTO_FOCUS_INFO_OLD_T AutoFocus;
	UserParamExOld_t     UserEx[MAX_USER_NUM];  
	CameraParamOld_t	  CameraNight[MAX_CHN_NUM];
	NtpParamExOld_t	  NtpEx;
}SysParamSetOld_t;
COMPILEVERIFY(sizeof(SysParamSetOld_t));

/*********************************************  Schedule Param **************************************************/
typedef struct _schedule_param_old_t_
{
	/********************************************************
	*Type	|<-Record->|<- Email ->|<- Event ->|<-Capture->|
	*		------------------------------------------------
	*Bit	 0248  0248  0248  0248  0248 0248   0248 0248
	*		------------------------------------------------
	*Index	 0123  4567  8901  2345  6789 0123   4567 8901
	*		------------------------------------------------
	*
	*N  	 1000  0000  0000  0000  0000 0000   1000 0000
	*M  	 0100  0000  0000  0000  0100 0000   0100 0000
	*I   	 0010  0000  0000  0000  0010 0000   0010 0000
	*P		 0000  0001  0000  0000  0000 0000   0000 0001
	*
	*Ex ----------------------------------------------------
	*
	*SM		 1000  0000  0000  0000  0000 0000   1000 0000
	*SO		 0000  0010  0000  0000  0000 0000   0000 0010
	*
 	*
	*********************************************************/
    RS_U32 Schedule[MAX_CHN_NUM][8][48];  
	/*
 	  Schedule[MAX_CHN_NUM][8]，  ，  ~  : 0~6， 7     
	*/
	//2016.03.09
	/*	20181024        bit           
	*
	*	bit 0 --> normal;  bit 1 --> motion; bit 2 --> io alarm; bit 7 --> pir;;;  other --> resvered
	*
	*
	**/
	RS_U32 ScheduleExt[MAX_CHN_NUM][8][48];  
	/*
 
 
	  ScheduleExt[MAX_CHN_NUM][8]，  ，  ~  : 0~6， 7     
	*/
	/*	20181024        bit           
	*
	*	bit 0 --> smart;  bit 1 --> fd; bit 2 --> pvd; bit 3 --> pid/lcd; bit 4 --> sod; bit 5 --> cc; bit 6 --> sound;;;  other --> resvered
	*
	*
	**/
	RS_U32 EmailScheduleExt[MAX_CHN_NUM][8][48]; 
	/*
 
 
	  ScheduleExt[MAX_CHN_NUM][8]，  ，  ~  : 0~6， 7     
	*/
}ScheduleParamOld_t;
COMPILEVERIFY(sizeof(ScheduleParamOld_t));

/*********************************************  Stream Param ****************************************************/
typedef struct _stream_roi_param_old_t_
{
	RS_U8 		RoiIndex;		 
	RS_U8		RoiSwitch;		 
	RS_U8		IsAbsQp;		 
	RS_U8		ROILevel;		 
	RS_U8 		ROIBgFrameRate;  
	RS_U8       reserve[3];
	Rect_t		Rect;			 
}RoiParamOld_t;
COMPILEVERIFY(sizeof(RoiParamOld_t));

typedef struct _stream_main_Param_old_t_
{
	RS_U8		VideoType;		 
	RS_U8       BitrateType;     
	RS_U8		BitrateMode;     
	RS_U8       Fps;            /*1~25(PAL), 1~30(NTSC)*/
	RS_U32     	CustomBitrate;   
	RS_U8      	Bitrate;         
	RS_U8       Resolution;     /*300W/1080P/960P/720P/VGA/QVGA*/
	RS_U8       VideoQuality;    
	RS_U8       IFrameInterval;  
	RS_U8       LoadBalancing;   
	RS_U8       AudioSwitch;     
	RS_U8       Audiotype;      /*0:G711A,1:G711U,2:ADPCM,3:G726_16K,4:G726_24K,5:G726_32K,6:G726_40K*/
	RS_U8       AudioBitRate;    
	RS_U8       ProfileLevel;;   
	RS_U8       govLenght;		
	RS_U8       UseVideoTypePlus;  
	RS_U8		ETRSwitch;		 
	RS_U8       reserve[4];
	RoiParamOld_t	RoiParam[8];	 
}MainStreamParamOld_t;
COMPILEVERIFY(sizeof(MainStreamParamOld_t));

typedef struct _stream_sub_Param_old_t_
{
	RS_U8		VideoType;		 
	RS_U8       BitrateType;     
	RS_U8		BitrateMode;     
	RS_U8       Fps;            /*1~25(PAL), 1~30(NTSC)*/
	RS_U32      CustomBitrate;   
	RS_U8      	Bitrate;         
	RS_U8       Resolution;     /*300W/1080P/960P/720P/VGA/QVGA*/
	RS_U8       VideoQuality;    
	RS_U8       IFrameInterval;  
	RS_U8       LoadBalancing;   
	RS_U8       AudioSwitch;     
	RS_U8       Audiotype;      /*0:G711A,1:G711U,2:G726,3:ADPCM*/
	RS_U8       AudioBitRate;    
	RS_U8       ProfileLevel;   
	RS_U8       govLenght;		
	RS_U8       UseVideoTypePlus;  
	RS_U8       VideoSwitch;	 
	RS_U8       reserve[4];
	RoiParamOld_t	RoiParam[8];	 
}SubStreamParamOld_t;
COMPILEVERIFY(sizeof(SubStreamParamOld_t));

typedef struct _stream_mobile_Param_old_t_
{
	RS_U8       VideoSwtich;	 
	RS_U8		VideoType;		 
	RS_U8       BitrateType;     
	RS_U8		BitrateMode;     
	RS_U32      CustomBitrate;   
	RS_U8       Fps;            /*1~25(PAL), 1~30(NTSC)*/
	RS_U8      	Bitrate;         
	RS_U8       Resolution;     /*300W/1080P/960P/720P/VGA/QVGA*/
	RS_U8       VideoQuality;    
	RS_U8       IFrameInterval;  
	RS_U8       LoadBalancing;   
	RS_U8       AudioSwitch;     
	RS_U8       Audiotype;      /*0:G711A,1:G711U,2:G726,3:ADPCM*/
	RS_U8       AudioBitRate;    
	RS_U8       ProfileLevel;   
	RS_U8       govLenght;		
	RS_U8       UseVideoTypePlus;  
	RS_U8       reserve[4];
	RoiParamOld_t	RoiParam[8];	 
}MobileStreamParamOld_t;
COMPILEVERIFY(sizeof(MobileStreamParamOld_t));

typedef struct _cut_area_stream_old_t_
{
    RS_S16 x;			
    RS_S16 y;			
    RS_S16 w;			
    RS_S16 h;			
	RS_S8 areaSwitch;	
	RS_S8 reserve[7];
}CutAreaStreamOld_t;
COMPILEVERIFY(sizeof(CutAreaStreamOld_t));

typedef struct _stream_param_old_t_
{
	MainStreamParamOld_t   MainStream[MAX_CHN_NUM];    
	SubStreamParamOld_t    SubStream[MAX_CHN_NUM];     
	MobileStreamParamOld_t MobileStream[MAX_CHN_NUM];  
	CutAreaStreamOld_t     CutAreaStream[MAX_CHN_NUM]; 
	MainStreamParamOld_t   AlarmStream[MAX_CHN_NUM];  
	MobileStreamParamOld_t FourthStream[MAX_CHN_NUM];
}StreamParamOld_t;
COMPILEVERIFY(sizeof(StreamParamOld_t));

/*********************************************  Record Param *****************************************************/
typedef struct _rec_general_param_old_t_
{
	RS_U8       ChnSwitch;       
	RS_U8		PreRecSwitch;	 
	RS_U8       RecordState;     
	RS_U8       RecordMode;      
	RS_U8       RecStreamMode;   
	RS_U8		OffLineRecSwitch;	 
	RS_U8       reserve[2];
}RecGeneralParamOld_t;
COMPILEVERIFY(sizeof(RecGeneralParamOld_t));

typedef struct _captureparam_{
    RS_U8 ChnSwitch;				 
    RS_U8 ManualSwitch;				 
    RS_U8 StreamType;				 
    RS_U8 NormalCapInterval;        
    RS_U8 AlarmCapInterval;		 
    RS_U8 reserve[27];
}CaptureParamOld_t;
COMPILEVERIFY(sizeof(CaptureParamOld_t));

typedef struct _rec_color_param_old_t_
{
    RS_U8       Hue;             
    RS_U8       Bright;          
    RS_U8       Contrast;        
    RS_U8       Saturation;      
	RS_U8       Sharpness;	     
	RS_U8       reserve[3];
}ColorParamOld_t;
COMPILEVERIFY(sizeof(ColorParamOld_t));

typedef struct _rec_blackwhitecolor_param_old_t_
{
    RS_U8       Hue;             
    RS_U8       Bright;          
    RS_U8       Contrast;        
    RS_U8       Saturation;      
	RS_U8       Sharpness;	     
	RS_U8       reserve[3];
}BlackWhiteColorParamOld_t;
COMPILEVERIFY(sizeof(BlackWhiteColorParamOld_t));

typedef struct _rec_smartrecord_param_old_t_
{
	RS_U8		SmartType;       
	RS_U8		reserve[7];
}SmartRecordParamOld_t;
COMPILEVERIFY(sizeof(SmartRecordParamOld_t));

typedef struct _rec_timingsnap_param_old_t_
{
	RS_U8 		SnapSwitch;		 
	RS_U8 		SnapType;		 
	RS_U8		SnapInterval;	 
	RS_U8		SnapQua;		 
	RS_U8		reserve[4];
}TimingSnapParamOld_t;
COMPILEVERIFY(sizeof(TimingSnapParamOld_t));

typedef struct _rec_volume_param_old_t_
{
	RS_U8 AudioSwitch;		/*0: close; 1: open */
	RS_U8 Audiotype;         
	RS_U8 AudioBitRate;    
	RS_U8 MicInVolume;	     
	RS_U8 LineOutVolume;     
	RS_U8 SirenVolume;       
	RS_U8 reserve[2];
}VolumeParamOld_t;
COMPILEVERIFY(sizeof(VolumeParamOld_t));

// Int Manage 2016.03.09/05.12
typedef struct _rec_IntManage_Param_old_t_
{
	RS_U32 FunSwitchDisplay; 
	RS_U32 RecordDisplay;    

	RS_U32 EmailDisplay;     
	RS_U32 AlarmOutDisplay;  

	RS_U32 AlramDisplay;     
	RS_U32 InCountDisplay;	 

	RS_U32 OutCountDisplay;	 

	RS_U8 SceneDisplay;	 	 
	RS_U8 reserve[3];
}IntManageParamOld_t;
COMPILEVERIFY(sizeof(IntManageParamOld_t));

typedef struct _record_param_old_t_
{
	RecGeneralParamOld_t   General[MAX_CHN_NUM];
	ColorParamOld_t        Color[MAX_CHN_NUM];
	BlackWhiteColorParamOld_t BlackWhiteColor[MAX_CHN_NUM];
	SmartRecordParamOld_t  SmartRecordPara[MAX_CHN_NUM];
	TimingSnapParamOld_t	TimingSnapPara[MAX_CHN_NUM];
	VolumeParamOld_t       VolumePara;
	CaptureParamOld_t		CapturePara[MAX_CHN_NUM];
}RecordParamSetOld_t;
COMPILEVERIFY(sizeof(RecordParamSetOld_t));

/***************************************************** Live Param ***************************************************/
typedef struct _Live_OSD_Param_old_t
{
	RS_U8 		OSDSwitch;       
	RS_U8		OSDType;         
	RS_U8		Alpha;	         
	RS_U8 		ShowCarNumFlag;		 
	RS_U8 		ShowGPSFlag;			 
	RS_U8 		ShowSpeedFlag;			 
	RS_U8		OSDInvertSwitch;		 
	RS_U8		reserve[1];
	RS_S8       Content[64];     
	Rect_t		Rect;	         
}OSDParamOld_t;
COMPILEVERIFY(sizeof(OSDParamOld_t));

typedef struct _Live_OSD_NewParam_old_t
{
	RS_U8 		OSDSwitch;       
	RS_U8		OSDType;         
	RS_U8		Alpha;	         
	RS_U8 		ShowCarNumFlag;		 
	RS_U8 		ShowGPSFlag;			 
	RS_U8 		ShowSpeedFlag;			 
	RS_U8		reserve[2];
	RS_S8       Content[128];     
	Rect_t		Rect;	         
}NewOSDParamOld_t;
COMPILEVERIFY(sizeof(NewOSDParamOld_t));

typedef struct _MULIT_ROW_OSD_Param_old_t
{
	RS_U8 		OSDSwitch;       
	RS_U8		OSDType;         
	RS_U8		Alpha;	         
	RS_U8		TypeAlignment;	 
	RS_U8		reserve[4];
	RS_S8       Content[20][64]; 
	Rect_t		Rect;	         
}MULIT_ROW_OSDParamOld_t;
COMPILEVERIFY(sizeof(MULIT_ROW_OSDParamOld_t));

typedef struct _live_general_param_old_t_
{
	RS_U8 		ShowActionSwitch; 
	RS_U8		LiveStreamChoice;  //////////////////////////
	RS_U8		reserve[6];
}LiveGeneralParamOld_t;
COMPILEVERIFY(sizeof(LiveGeneralParamOld_t));

typedef struct _Live_Cover_Param_old_t_
{
	RS_U8 		CoverEnable;	 
	RS_U8 		CoverSwitch;	 
	RS_U16 		posh;
	RS_U16 		posv;
	RS_U16 		zoom;
	Rect_t		Rect;			 
	RS_FLOAT    BallPosh;
	RS_FLOAT    BallPosv;
	RS_S32      BallZoom;
	Rect_t      CurrentRect;
	RS_S8       reserve[4];
}CoverParamOld_t;
COMPILEVERIFY(sizeof(CoverParamOld_t));

typedef struct _preview_ctrl_old_t_
{
	RS_U32 StructSize;
	RS_U32 ChannelMask; 		
	RS_U32 IntCrossSwitch;		 
	RS_U8 FloodLightMode; 		 
	RS_U8 FloodLightValue;		 
	RS_U8 AudioAlarmSwitch;		 
	RS_U8 FlashLight;   		 
	RS_U8 FlashFrequency;
	RS_U8 SupplementLightValue;	 
	RS_U8 EnforcerLightSwitch;	 
	RS_U8 SupplementLightValue2;	 
	RS_U8 fiewangle_enable;			 
	RS_U8 fiewangle_level;			 

	RS_U8 reserve[42];    		 
}PreviewCtrlOld_t;
COMPILEVERIFY(sizeof(PreviewCtrlOld_t));

typedef struct _Live_Param_old_t_
{
	LiveGeneralParamOld_t LiveGeneralPara;
#ifdef _SUPPORT_THERMAL_
	OSDParamOld_t		   OSDSetting[MAX_CHN_NUM][MAX_OSD_NUM];
	NewOSDParamOld_t	   NewOSDSetting[MAX_CHN_NUM][MAX_OSD_NUM];
#else
	OSDParamOld_t		   OSDSetting[MAX_CHN_NUM][8];
	NewOSDParamOld_t	   NewOSDSetting[MAX_CHN_NUM][8];
#endif
	CoverParamOld_t       CoverPara[MAX_CHN_NUM][4]; 
	IntManageParamOld_t   IntManage[MAX_CHN_NUM]; // 2016.03.09
	PreviewCtrlOld_t	   PreviewCtrl;
	MULIT_ROW_OSDParamOld_t MROSDSetting;
}LiveParamSetOld_t;
COMPILEVERIFY(sizeof(LiveParamSetOld_t));

/*********************************************  Network Param  ****************************************************/
typedef struct _network_general_param_old_t_
{
    RS_U8       IPAddr[32];        
    RS_U8       Netmask[4];        
    RS_U8       Gateway[4];        
    RS_U8       Dns1[4];          /*DNS1*/
    RS_U8       Dns2[4];          /*DNS2*/
    RS_S8       PPPOEuser[32];     
    RS_S8       Password[32];      
    RS_U32      NetworkMode;       
    RS_U16      ClientPort;        
    RS_U16      WebPort;           
    RS_U16      MobilePort;       /*hkprotocol port*/
    RS_U8       UseUPNP;           
	RS_U8       UPnP_TMEnable;     

	
    RS_U16      httpsPort;
	RS_U8    	httpEnable;
	RS_U8    	httpsEnable;

	RS_U16		u16ClientPortEx;	/* when u8UPnPAuto manual setting upnp maps */
	RS_U16		u16WebPortEx;	/* when u8UPnPAuto manual setting upnp maps */

	RS_U16		u16httpsPortEx;	/* when u8UPnPAuto manual setting upnp maps */
	RS_U16		u16RtspPortEx;	/* when u8UPnPAuto manual setting upnp maps */

	RS_U8		u8UPnPAuto;		/* UPNP maps port according to route */
	RS_U8		DnsType;
	
	RS_U8       NewUseUPNP[8];   	
	RS_U8		NewUPnPAuto[8];	/*FOR API - UPNP maps port according to route */
	RS_U8       VideoPwdTransfer;  
	RS_U8		u8Reserve[37];  //54
}NetGeneralParamOld_t;
COMPILEVERIFY(sizeof(NetGeneralParamOld_t));

typedef struct _Ipv6setting_old{
	unsigned int   StoreSize;
	int prefixlen;
	char Local_ipv6_addr[40];
	char Global_ipv6_addr[40];
	char ipv6_dns1_addr[40];	
	char ipv6_dns2_addr[40];
	char Reserve[8];
}Ipv6settingOld_t;
COMPILEVERIFY(sizeof(Ipv6settingOld_t));

typedef struct _snmp_encryption_param_old_t_{
	RS_U8 Authentication;  
	RS_S8 EncryptedType;    
	RS_U8 reserve[6];
	RS_S8 Username[16];
	RS_S8 AuthenticationPassword[16];
	RS_S8 EncryptedPassword[16];
}PEncryptionParamOld_t;
COMPILEVERIFY(sizeof(PEncryptionParamOld_t));

typedef struct _snmp_param_old_t_{
	RS_U8  SnmpVersions;   
	RS_U8  SnmpEnable;  /* 1 enable, 0 disable */
	RS_U8  SecurityLevel;  /*0:NoAuth,NoPriv 1:Auth,NoPriv 2:Auth,Priv */
	RS_U8  reserve[5];
	UINT   SnmpPort;/*snmp port ;The default value is 161*/
	UINT   Trapport;                          
	RS_S8  readcommunity[16];		 
	RS_S8  writecommunity[16];	  
	RS_S8  TrapIPAddr[32];	        
	PEncryptionParamOld_t Authentication[2];  
}SnmpParamOld_t;
COMPILEVERIFY(sizeof(SnmpParamOld_t));

typedef struct _network_3G_param_old_t_
{
	RS_S8		Apn[24];		   
	RS_S8	    DataServer[24];    
	RS_S8		UserName[16];	   
	RS_S8		Password[16];	   
	RS_U8       NetworkType;      /*1 WCDMA, 2 EVD0 3...*/
	RS_U8       ConnectProcotol;   
	RS_U8       reserve[6];
}Net3GParamOld_t;
COMPILEVERIFY(sizeof(Net3GParamOld_t));

typedef struct _wifi_ssid_old_t_
{
	RS_S8       SSID[32];
	RS_S8       Protocol[16];      
	RS_U8       EncryptType;       
	RS_U8       AuthMode;          
	RS_U8       SignalQuality;     
	RS_U8       Frequency;         
	RS_S8       MacAddr[6];        
	RS_U8       reserve[6];
}WifiSSIDOld_t;
COMPILEVERIFY(sizeof(WifiSSIDOld_t));

typedef struct _network_wifi_param_old_t_
{
	RS_S8       SSID[32];          
	RS_S8       Pwd[32];           
	RS_S8       Ip[32];           /*IP*/
	RS_S8       Gateway[4];        
	RS_S8       Netmask[4];        
	RS_S8       Dns[4];           /*DNS*/
	RS_U8       EncryptType;	   
	RS_U8       AuthMode;		   
	RS_U8       WifiSwitch;	       
	RS_U8       reserve;
	WifiSSIDOld_t  SSIDRecord[5];     
	RS_S8       SSIDEx[128];
}WifiParamOld_t;
COMPILEVERIFY(sizeof(WifiParamOld_t));

typedef struct _network_wireless_old_t_
{
    RS_S8 	ssid[36];
    RS_S8 	reserve[4];
    RS_S8 	mac[32];
    RS_S8 	security[128]; 
    RS_S32  rssi; 
    RS_S8 	reserve1[4];
    RS_S8 	pskValue[36];
    RS_S8 	reserve2[4];
}WirelessOld_t;
COMPILEVERIFY(sizeof(WirelessOld_t));

typedef struct _network_newwifi_old_t_
{
    RS_S8 	ssid[128];
    RS_S8 	pwd[128];

    RS_U8 	ip[4];   
    RS_U8 	netmask[4];    
    RS_U8 	gateway[4];
    RS_U8 	dns[4];

    RS_U8 	mac[6];
	RS_U8   encryptType;     
	RS_U8   signalQuality;     

    RS_U8   wifiSwitch; /* 1 on; 0 off */
    RS_U8   authMode;    
	RS_U8   netMode;     

	RS_U8   isOnlineAPconnect;	 
    RS_U8   reserve[252];
}NewWifiParamOld_t;
COMPILEVERIFY(sizeof(NewWifiParamOld_t));

typedef struct _network_platform_param_old_t_
{
    RS_S8       PuID[32];
    RS_S8       PlatformIPAddr[32];
    RS_U32      PlatformShowTag;
    RS_U16      PlatformPort;
    RS_U8       PlatformSelect;
    RS_U8       PlatformSwitch;
    RS_U8       MediaConType;   
	RS_U8       reserve[7];
}PlatformParamOld_t;
COMPILEVERIFY(sizeof(PlatformParamOld_t));

typedef struct _network_mobile_param_old_t_
{
    RS_S8       UserName[32];      
    RS_S8       UserPwd[32];       
    RS_S8       IPAddr[32];        
    RS_U8       NetType;           
    RS_U8       reserve[7];
}MobileParamOld_t;
COMPILEVERIFY(sizeof(MobileParamOld_t));

typedef struct _network_email_param_old_t_
{
    RS_S8       SMTP[32];          
    RS_S8       From[32];          
    RS_S8       Password[32];      
    RS_S8       To[3][32];         
    RS_U16      Port;              
    RS_U8       SSLSwitch;         
    RS_U8       EmailSwitch;       
    RS_U16      Intervaltime;      
    RS_U8		EmailSwitchCheck;	// for lorex
	RS_U8       reserve1;
	RS_U8       usename[36];
	RS_U8		kgCheck;
	RS_U8   	reserve2[3];
}EmailParamOld_t;
COMPILEVERIFY(sizeof(EmailParamOld_t));

typedef struct _network_newemail_param_old_t_
{
    RS_S8       SMTP[128];          
    RS_S8       From[128];          
    RS_S8       Password[128];      
    RS_S8       To[3][128];         
    RS_U16      Port;              
    RS_U8       SSLSwitch;         
    RS_U8       EmailSwitch;       
    RS_U16      Intervaltime;      
    RS_U8		EmailSwitchCheck;	// for lorex
	RS_U8       reserve1;
	RS_S8       usename[128];
	RS_U8		kgCheck;
	RS_U8   	reserve2[15];
}NewEmailParamOld_t;
COMPILEVERIFY(sizeof(NewEmailParamOld_t));

typedef struct _network_ddns_param_old_t_
{
    RS_S8       HostName[32];      
    RS_S8       ServerAddr[32];    
    RS_S8       UserName[32];      
    RS_S8       Password[32];      
    RS_U32      DDNSUseFlag;       
    RS_U8       DdnsSwitch;        
	RS_U8       UpdateInterval;    
    RS_U8 		P2pState;      
    RS_U8 		CommaxUseLoginFlag;
    RS_U8 		DDNSID[12];
    RS_U8 		P2pKeyID[36]; 
    RS_U32 		extendDDNS;    
    RS_U8       Reserved[12];
}DdnsParamOld_t;
COMPILEVERIFY(sizeof(DdnsParamOld_t));

typedef struct _network_rtsp_param_old_t_
{
	RS_S8       RtspUserName[32];  
	RS_S8       RtspPassword[32];  
	RS_U16      RtspPort;          
	RS_U8       CheckFlag;        /*1 true, 0 false*/
	RS_U8       RtspSwitch;       /*1 true, 0 false*/
	RS_U8       RTSPAuthType;     /*rtsp authority type(0:none 1:basic 2:digest)*/
	RS_U8       AnonymousLogin;
	RS_U8       IPEYEEnable;
	RS_U8       reserve[1];
}RtspParamOld_t;
COMPILEVERIFY(sizeof(RtspParamOld_t));

typedef struct _network_ftp_param_old_t_
{
	RS_S8       FtpIpAddr[32];     
	RS_S8       FtpLoginName[32];  
	RS_S8       FtpLoginPwd[32];   
	RS_U32      FtpPort;           
	RS_U8       FtpSwitch;         
	RS_U8       TimeInterval;              
	RS_U8       ReqTypeMask;       
	RS_U8       RecType;               
	RS_S8 		FilePath[96];
	RS_S8       VideoSwitch;	   
	RS_S8		reserve[7];
	RS_S8		FtpServer[64]; //20171023
}FtpParamOld_t;
COMPILEVERIFY(sizeof(FtpParamOld_t));

typedef struct _network_newftp_param_old_t_
{
	RS_S8       FtpServer[64];     
	RS_S8       FtpLoginName[64];  
	RS_S8       FtpLoginPwd[64];   
	RS_U32      FtpPort;           
	RS_U8       FtpSwitch;         
	RS_U8       TimeInterval;              
	RS_U8       ReqTypeMask;       
	RS_U8       RecType;               
	RS_S8 		FilePath[96];
	RS_S8       VideoSwitch;	   
    RS_U8 		VideoStreamType;   
	RS_S8		reserve[6];
}NewFtpParamOld_t;
COMPILEVERIFY(sizeof(NewFtpParamOld_t));

typedef struct _network_onvif_param_set_old_t_
{
	RS_S8       OnvifSwitch;     
	RS_S8		reserve[127];
}OnvifParamSetOld_t;
COMPILEVERIFY(sizeof(OnvifParamSetOld_t));

typedef struct _network_cloudstorage_Param_old_t_
{
    RS_S8 		Key[3][128];       
    RS_S8 		Secret[3][128];    
    RS_S8 		DirName[32];   	   
    RS_S8 		FTPPATH[96];       
	RS_U8 		CloudSwitch;       
    RS_U8 		CloudType;         
    RS_U8 		TimeTrigger;
    RS_S8 		CloudVer[8];	   
    RS_S8 		MotionSwitch;	   
	RS_U8 		reserve[4];
	NewEmailParamOld_t CloudEmail;	   
	NewFtpParamOld_t  CloudFtp;          
}CloudStorageParamOld_t;
COMPILEVERIFY(sizeof(CloudStorageParamOld_t));

typedef struct _network_P2P_Param_old_t_
{
	RS_S8       Uid[32];          /*P2P id*/
	RS_S8       UserName[32];      
	RS_S8       Password[32];      
	RS_U8       P2PState;          
	RS_U8       reserve[7];
}P2PParamOld_t;
COMPILEVERIFY(sizeof(P2PParamOld_t));

typedef struct _PushInfo_old 
{
	unsigned int resolve;        
	int msg_type;               /* push message type 0-3, default 0(message) */
	int device_type;            /* device tpye 1-5, 3->android 4->IOS */
	int push_flag;              /* 1->push  other->not push */
	int push_type;              /* BAIDU_ANDROID, and so on */
	int status;
	unsigned int access_id;      /* baidu: push channeld identification, baidu only
										   2902                                    qq xg: access ID
										   2903                                     */
	bool pushswitch;
	char Reserved[3];
	char device_token[256];     /*device token */
	char channel_id[256];       /* baidu*/
	char api_key[256];          /* baidu or qq  app apiky */
	char secret_key[256];       /* baidu or qq  app  secretkey */
	char deviece_name[256];
	char phone_name[256];
	char phone_type[256];
}PushInfoParamOld_t;
COMPILEVERIFY(sizeof(PushInfoParamOld_t));

typedef struct _network_FtpUpgrade_Param_old_t_
{
	RS_S8  		FtpAddr[32];
	RS_S8  		UserName[32];
	RS_S8  		UserPwd[32];
	RS_S8  		FtpPath[96];
	RS_U16 		FtpPort;
	RS_U8  		FtpUpgradeSwitch;  /*0==false,  1 == true*/
	RS_U8  		FtpUpgradeTips;    /*0 == false,  1 == true*/
	RS_U8  		FtpAutoTestSwitch;     
	RS_U8  		reserve[3];
}FtpUpgradeParamOld_t;
COMPILEVERIFY(sizeof(FtpUpgradeParamOld_t));

typedef struct _network_HttpUpgrade_Param_old_t_
{
	RS_U32 	StoreSize;
	RS_U32 	HttpPort;
	RS_S8 	HttpAddr[64];
	RS_S8 	HttpPath[128];
	RS_S8 	resev[8];
}HttpUpgradeParamOld_t;
COMPILEVERIFY(sizeof(HttpUpgradeParamOld_t));

typedef struct	_network_filter_IPAddress_old_t_
{
    RS_S8       IPAddr[32];     

    /*      IP                IP     
 
     **/
    RS_U8       IPFilterEnable;
    RS_S8       reserve[7];
}FilterIPAddressOld_t;
COMPILEVERIFY(sizeof(FilterIPAddressOld_t));

typedef struct _network_IPfilter_Param_old_t_
{
    /*          
 
 
 
     * */
    RS_U8       FilterSwitch;
    RS_S8       reserve[7];
    FilterIPAddressOld_t FilterIPAddress[MAX_IPFILTER_NUM];     
}IPFilterParamOld_t;
COMPILEVERIFY(sizeof(IPFilterParamOld_t));

typedef struct
{
	RS_U8 StartIPAddress[64]; 	 
	RS_U8 EndIPAddress[64];   	 
	RS_U8 IPType;                  
	RS_U8 reserve[7];
}NewFilterIPAddressOld_t;
COMPILEVERIFY(sizeof(NewFilterIPAddressOld_t));

typedef struct
{
	RS_U32 StructSize;
	RS_U8 EnableIPFilter;	 
	RS_U8 ChooseIPFilter;	 
	RS_U8 RestrictedType;      	 
	RS_U8 reserve[1];
	RS_U32 BlacklistCount;      	 
	RS_U32 WhitelistCount;      	 
	NewFilterIPAddressOld_t Blacklist[64];   
	NewFilterIPAddressOld_t Whitelist[64];   
}NewIPFilterParamOld_t;
COMPILEVERIFY(sizeof(NewIPFilterParamOld_t));

typedef struct  {
	RS_S8       MainMulticastAddr[32];     
	RS_S8       SubMulticastAddr[32];     
	RS_S8       MobileMulticastAddr[32];     
	RS_S8       AudioMulticastAddr[32];     
	RS_S8       MetadataMulticastAddr[32];     
	RS_U32		MainMulticastPort;      
	RS_U32		SubMulticastPort;		 
	RS_U32		MobileMulticastPort;	 
	RS_U32		AudioMulticastPort;		 
	RS_U32		MetadataMulticastPort;	 
	RS_S8       MulticastSwitch;
	RS_S8		SubMulticastwitch;
	RS_U8       reserve[218];
}MulticastParamOld_t;
COMPILEVERIFY(sizeof(MulticastParamOld_t));

typedef struct _network_NewGB28181_Param_old_t_
{
	RS_S32	server_port;	
	RS_S32	local_port; 	
	RS_S32	heartbeatTime;	
	RS_S8	server_ip[32];	
	RS_S8	server_id[64];	
	RS_S8	device_id[64];	
	RS_S8	channel_nvr_id[64][64];
	RS_S8	pwd[32];		
	RS_S8	alarm_id[32];
	RS_S8	enableflag; 	
	RS_S8	transprotocol;	
	RS_S8	reserved[10];
}NewGB28181ParamOld_t;
COMPILEVERIFY(sizeof(NewGB28181ParamOld_t));

typedef struct _network_GB28181_Param_old_t_
{
	RS_S8       DeviceId[64];
	RS_S8       AlarmId[64];
	RS_S8       SipSrvId[32];
	RS_S8       SipSrvIp[32];
	RS_S8       SipSrvPwd[64];
	RS_U16      SipSrvPort;
	RS_U8       GB28181Switch;
	RS_U8       reserve[5];
}GB28181ParamOld_t;
COMPILEVERIFY(sizeof(GB28181ParamOld_t));

typedef struct _eplateform_info_old_t_
{
	char device_name[32];		
	char device_ip[32];			
	char passwd[32];			
	char device_id[32];			
	char channel_id[3][32]; 	

	char platform_ip[32];		
	char platform_id[32];		
	char scenes_id[32];			
	int  sip_port;				
	int  rtsp_port;				
	char expire;				
	RS_U8 reserved1;
	short remotePort;			
	RS_U8 reserved2[12];			
}Eplateform_info_Old_t;
COMPILEVERIFY(sizeof(Eplateform_info_Old_t));

typedef struct _network_UrmetNotification_Param_old_t_
{
    char AlarmType;
	char PostAlarmTime;
	char IntervalTime;
	char AlarmEnable;
	char reserved[4];
	char MessageInfo[80];
}UrmetNotificationParamOld_t;
COMPILEVERIFY(sizeof(UrmetNotificationParamOld_t));
typedef struct _network_URMETHTTP_Param_old_t_
{
     char UrmetNotificationSwitch;
	 char CurAlarmType;
	 char reserved[2];
	 RS_U32  UrmetAlarmBitEnable;
	 char UrmetName[32];
	 char UrmetURL[128];
	 char UserName[32];
	 char Password[32];
	 UrmetNotificationParamOld_t UrmetNotificationAlarmInfo[9];
 }UrmetHttpParamOld_t;
COMPILEVERIFY(sizeof(UrmetHttpParamOld_t));
typedef struct _onvif_discovey_mode_old_t_//ONVIF_DISCOVERY_MODE_TYPE
{
	int discoveryMode;    
	RS_U8 reserved[28];
}OnvifDiscoveryModeOld_t;//ONVIF_DISCOVERY_MODE
COMPILEVERIFY(sizeof(OnvifDiscoveryModeOld_t));

typedef struct _onvif_device_scope_old_t_//ONVIF_DEVICE_SCOPE
{
	char onvifScopes[ONVIF_SCOPES_MAX][LEN_128];  
	RS_U8 reserved[128];
}OnvifDeviceScopeOld_t;//ONVIF_DEVICE_SCOPE
COMPILEVERIFY(sizeof(OnvifDeviceScopeOld_t));

typedef struct _onvif_relay_output_old_t_//ONVIF_RELAY_OUTPUT_TYPE
{
	int		idleState;    //  0: CLOSE  1:OPEN
	int		relayMode;
	long	delayTime;    
	int		logicalState;   /*  0    –     ，        。
                                1    –     ，                  */
	RS_U8 	reserved[16];
}OnvifRelayOutputOld_t;//ONVIF_RELAY_OUTPUT_TYPE
COMPILEVERIFY(sizeof(OnvifRelayOutputOld_t));

typedef struct _onvif_param_old_t_
{
	OnvifDiscoveryModeOld_t DiscoveryMode;
	OnvifDeviceScopeOld_t DeviceScope;
	OnvifRelayOutputOld_t RelayOutput;
	unsigned char OnvifcellBits[64];
	char OnvifRuleName[32];
}OnvifParamOld_t;
COMPILEVERIFY(sizeof(OnvifParamOld_t));

typedef struct _network_ipeye_Param_old_t_
{
    RS_S8	CloudId[64];      	 
	RS_S8	CloudIdEnable;	 
	RS_U8	reserve[127];
}IpeyeParamOld_t;
COMPILEVERIFY(sizeof(IpeyeParamOld_t));

typedef struct  _network_VVPush_Subscrip_Param_old_t_
{
	RS_U8  reserved[6];
	RS_U8  intellect;
	RS_U8  hddPush;
	RS_U32 hddPushSub; 
	RS_U32 resv[15];
	RS_S32 motionAlarm[8];
	RS_S32 pirAlarm[8];
	RS_S32 videoLoss[8];
	RS_S32 ioAlarm[8];
	RS_S32 lowPower[8];
	RS_S32 reser[12][8];
}VVPushSubscripParamOld_t;
COMPILEVERIFY(sizeof(VVPushSubscripParamOld_t));

typedef struct _network_https_param_old_t_
{
	RS_U8  HttpsSwitch;
	RS_U8  fileExist; 
	RS_S8  reserve1[2];
    RS_S32 HttpsType;   
	RS_U32 HttpsPort;
	RS_U8  reserve[4];     
}HttpsParamOld_t;
COMPILEVERIFY(sizeof(HttpsParamOld_t));

typedef struct _network_https_file_param_old_t
{
	RS_S32 HttpsFileSize[HTTPS_MAX];
	RS_S8  HttpsFile[8 * 1024];
	RS_U8  bcompress;	   
	RS_U8  reserve[7];     
}HttpsFileParamOld_t;
COMPILEVERIFY(sizeof(HttpsFileParamOld_t));

typedef struct _network_mojing_param_old_t
{
	RS_S8 	firmwareVer[48];
	RS_S8 	firmwareMD5[64];
	RS_S8 	softwareVer[48];
	RS_S8 	softwareMD5[64];
	RS_S8 	host[32];
	RS_U32	port;
	RS_U8 	sslEnable;
	RS_S8	reserve[123];
}MojingParamOld_t;
COMPILEVERIFY(sizeof(MojingParamOld_t));

typedef struct _network_mofang_param_old_t
{
	RS_S8	pin[48];
	RS_S8 	key[48];
	RS_S8 	sn[48];
	RS_S8 	version[48];
	RS_S8	host[32];
	RS_U32  port;
	RS_S8	reserve[92];
}MofangParamOld_t;
COMPILEVERIFY(sizeof(MofangParamOld_t));

typedef struct _network_ieee8021x_param_old_t_
{
    RS_U8 Enable;  
    RS_U8 Protocol;  
    RS_U8 Res[6];  
    RS_S8 User[36];  
    RS_S8 Pwd[36];  
}IEEE8021XParamOld_t;
COMPILEVERIFY(sizeof(IEEE8021XParamOld_t));

typedef struct _network_param_old_t_
{
	NetGeneralParamOld_t General;
	Net3GParamOld_t      Net3G;
	WifiParamOld_t       Wifi;
	PlatformParamOld_t   Platform;
	MobileParamOld_t     Mobile;
	EmailParamOld_t      Email;
	DdnsParamOld_t       Ddns;
	RtspParamOld_t       Rtsp;
	FtpParamOld_t        Ftp;
	CloudStorageParamOld_t	  ClouldStorage;
	P2PParamOld_t		  P2P;
	IPFilterParamOld_t	  IPFilter;		 
	GB28181ParamOld_t	  GB28181;
	NewGB28181ParamOld_t NewGB28181;
	FtpUpgradeParamOld_t FtpUpgrade;	 
	PushInfoParamOld_t   PushInfo[MAX_PUSH_NUM];  
	Ipv6settingOld_t 	  Ipv6ParamSet;			  	  
	Eplateform_info_Old_t EplateformInfo; 
	OnvifParamOld_t OnvifParam;
	IpeyeParamOld_t Ipeye;
	SnmpParamOld_t  SnmpParam;
	VVPushSubscripParamOld_t VVPushSubscrip;
	HttpsParamOld_t  HttpsParam;
	HttpsFileParamOld_t HttpsFileParam;
	NewEmailParamOld_t NewEmail;
	NewFtpParamOld_t  NewFtp;
	OnvifParamSetOld_t OnvifParamSet;
	WirelessOld_t     Wireless;
	NewIPFilterParamOld_t NewIPFilter;
	MulticastParamOld_t Multicast;
	NewWifiParamOld_t NewWifiParam;
	MojingParamOld_t MoJing;
	MofangParamOld_t MoFang;
}NetworkParamSetOld_t;
COMPILEVERIFY(sizeof(NetworkParamSetOld_t));

/*********************************************  Alarm Param  *****************************************************/
typedef struct _alarm_io_param_old_t_
{
	RS_U8       IoAlarmSet;         
	RS_U8		AlarmSetting;		 
	RS_U8       AlarmOutTime;       
	RS_U8       RecordDelayTime;    
	RS_S8       AlarmOutManager[4]; 
	RS_U8       EmailLink;          
	RS_U8       RecordSwitch;      /*Record  switch*/
	RS_U8		FtpUploadSwitch;    
	RS_U8		CloudSwitch;        
	RS_U8		PushSwitch;		    
	RS_U8		FtpVdUploadSwitch;    
	RS_U8       LightLinkage;
	RS_U8		FlameDetection;     
	RS_U8       CloudVdSwitch;	    
	RS_U8		reserve[7];
}IOParamOld_t;
COMPILEVERIFY(sizeof(IOParamOld_t));

typedef struct _alarm_event_param_old_t_
{
	RS_S8		name[128];
	RS_S8		UserName[64];
	RS_S8		password[64];
	RS_S8		addr[32];
	RS_S8		MulticastAddr[32];
	RS_S8		url[64];
	RS_U8		reserve[62];
	RS_U16		udp_port;
	RS_U16		port;
	RS_U16		keepAliveInterval;
	RS_U8		EventEnable;
	RS_U8		Method; //0:GET 1:POST
	RS_U8		udpMethod; //0:Unicast 1:Multicast 2:Broadcast
	RS_U8		pushWay; //0:HTTP 1:UDP
	//0:motion 1:IO 2:sound 3:FD 4:AD 5:PD 6:PID 7:LCD 8:SOD 9:CC 10:CD 11:QD 12:LPD 13:RSD 14:PIR
	RS_U8 		LinkagePushSwitch[16];
}EventMotionParamOld_t;
COMPILEVERIFY(sizeof(EventMotionParamOld_t));

typedef struct _alarm_net_abnormal_param_old_t_
{
	RS_S8 netBreakSwitch;		 
	RS_S8 ipPusableSwitch;		 
	RS_S8 netBreakAlarmOut[4];	 
	RS_S8 ipPusableAlarmOut[4];	 
	RS_U8 reserve[14];
}NetAbnormalParamOld_t;
COMPILEVERIFY(sizeof(NetAbnormalParamOld_t));

typedef struct _alarm_motion_param_old_t_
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
	RS_U8		OnvifSensitivity;
	RS_U8       SensitivityExNight;        
	RS_U8       LightLinkage;
	RS_U8       loudAlarmLink;
	RS_U8		FtpVdUploadSwitch;    
	RS_U8		SMDswitch;
	RS_U8       CloudVdSwitch;	    
	RS_U8       reserve[4];

	RS_U8 		MotionZoneMode;
	RS_U8 		MotionZoneWidth;
	RS_U8	 	MotionZoneHeight;
	RS_U8		MotionZoneMaxRegionNum;
	RS_U8		reserve1[4];
	RS_U32		MotionZoneCoordinates[3][4];//0:X 1:Y 2:W 3:H
}MotionParamOld_t;
COMPILEVERIFY(sizeof(MotionParamOld_t));

typedef struct _alarm_OD_param_old_t_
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
	RS_U8		FtpVdUploadSwitch;  
	RS_U8       CloudVdSwitch;	    
	RS_U8       reserve[1];
}ODParamOld_t;
COMPILEVERIFY(sizeof(ODParamOld_t));


typedef struct _alarm_perimeterLine_Param_old_t_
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
    RS_U8  		RuleType;              //2015.12.10
    RS_U8  		LineTwoWay;           //2015.12.10
	RS_U8 		Scene;				 

	RS_U8		Sensitive;			 
	RS_U8		IVALines;
	RS_U8		DrawLineEnable;
	RS_U8		FtpVdUploadSwitch;   
	RS_U8		CheckPdVd;			/*     ：
 
 
    								*/
	RS_U8		DeterrenceLinkSwitch; 
	RS_U8       CloudVdSwitch;	     
	RS_U8  		reserve[1];
   Line_t 		RuleLine[32];		 
}PerimeterLineParamOld_t;
COMPILEVERIFY(sizeof(PerimeterLineParamOld_t));


typedef struct _alarm_perimeter_Param_old_t_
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
    RS_U8  		RuleType;              //2015.12.10
    RS_U8  		LineTwoWay;           //2015.12.10
	RS_U8 		Scene;				 

	RS_U8		Sensitive;			 
	RS_U8		IVALines;
	RS_U8		DrawLineEnable;
	RS_U8		FtpVdUploadSwitch;    
	RS_U8		CheckPdVd;			/*     ：
 
 
    								*/
	RS_U8		DeterrenceLinkSwitch; 
	RS_U8       CloudVdSwitch;	     
	RS_U8  		reserve[1];
	Line_t 		RuleLine[32];		/*[0]-[15]        ，      4  (8  )，
 
                                        [1] StartX,StartY          ，[1] EndX,EndY          */
}PerimeterParamOld_t;
COMPILEVERIFY(sizeof(PerimeterParamOld_t));

// OSC 2015.11.24
typedef struct _alarm_osc_Param_old_t_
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
    RS_U8  		RuleType;             //2015.12.10
    RS_S8  		RuleRectEnable[4];   
	RS_U8 		Scene;				 

	RS_U8		Sensitive;			 
	RS_U8		IVALines;
	RS_U8		DrawLineEnable;
	RS_U8		FtpVdUploadSwitch;    
	RS_U8		DeterrenceLinkSwitch; 
	Line_t 		RuleRect[32];		  // 2015.11.23
	RS_U8       CloudVdSwitch;	     
	RS_U8       reserve[7];	     
}OscParamOld_t;
COMPILEVERIFY(sizeof(OscParamOld_t));

// PD FD CC 2016.03.09
typedef struct _alarm_PD_FD_Advanced_Param_old_t_
{
    RS_U8		SnapModel;			 
									/* SnapModel   FD  ，0-    ，2-    ，4-    ；
												   PD  ，0-    ，1-    ，2-    */
    RS_U8		SnapFrameNum;		 
    RS_U8		RollRange;			 
    RS_U8		PitchRange;			 

    RS_U8		YawRange;			 
    RS_U8		BlurStage;			 
    RS_U16		MinPixel;            

    RS_U8		RuleKind;			 
    RS_U8 		FaceType;			 
    RS_U8 		DetectType;         /*     ：
 
 
    								*/
    RS_U8 		MotionDet;

    RS_U16		MaxPixel;            
    RS_U8       isEnableAttribute;   
    RS_U8		AlarmType;			 
}PDFD_Advanced_Old_t;
COMPILEVERIFY(sizeof(PDFD_Advanced_Old_t));

typedef struct _alarm_CC_Advanced_Param_old_t_
{
    TimeSet_t stStart;               
    TimeSet_t stEnd;                 

    RS_U16    AlarmNum;              
    RS_U8     CCRuleType;           /*     ：
 
 
    								*/
    RS_S8     resver[5];
}CC_Advanced_Old_t;
COMPILEVERIFY(sizeof(CC_Advanced_Old_t));

typedef struct _alarm_PD_FD_CC_Param_old_t_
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

	RS_U8		IVALines;
	RS_U8       RuleTypeAdd;       	 
	RS_U8		DrawLineEnable;		 
	RS_U8		FtpVdUploadSwitch;    
	RS_U8		SnapInterval;		 
	RS_U8		FaceEnhance;		/* face mode isp control */
	RS_U8		DeterrenceLinkSwitch; 
	RS_U8       CloudVdSwitch;	     

    /*FD  RuleLine  ：
        [0]-[15]        ，      4  (8  )， [0] StartX,StartY          ，[0] EndX,EndY          ，
                                                              [1] StartX,StartY          ，[1] EndX,EndY          
        [16]-[31]        ，      4  (8  )， [16]            */
    /*PD  RuleLine  ：
        [0]-[15]        ，      4  (8  )， [0] StartX,StartY          ，[0] EndX,EndY          ，
                                                              [1] StartX,StartY          ，[1] EndX,EndY          */
	/*CC  RuleLine  ：
        [0]-[15]        ，      4  (8  )， [0]            
        [16]-[31]           ，      4  (8  )， [16] StartX,StartY          ，[16] EndX,EndY          ，
                                                                     [17] StartX,StartY=[16] EndX,EndY          ，[17] EndX,EndY          */
	Line_t 		RuleLine[32];

    union
    {
        PDFD_Advanced_Old_t pdfd;
        CC_Advanced_Old_t cc;
    };
}PDFDCCParamOld_t;
COMPILEVERIFY(sizeof(PDFDCCParamOld_t));

typedef struct _alarm_heatmap_Param_old_t_
{
    RS_U8  		ChnSwitch;           
	RS_U8  		RuleSwitch;          
    RS_U8       resver[2];
    RS_U32  	RuleType;            

	Line_t 		RuleLine[32];       /* [0]-[15]        ，      4  (8  )，
 
                                          [1] StartX,StartY          ，[1] EndX,EndY           */

    RS_U8       resver2[256];
}HeatMapParamOld_t;
COMPILEVERIFY(sizeof(HeatMapParamOld_t));


typedef struct _alarm_motion_pir_param_old_t_
{
	RS_U8       MotionPirSwitch;       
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
	RS_U8		OnvifSensitivity;
	RS_U8       LightLinkage;
	RS_U8       loudAlarmLink;
	RS_U8		FtpVdUploadSwitch;    
	RS_U8       CloudVdSwitch;	     
	RS_U8       reserve[6];
}MotionPirParamOld_t;
COMPILEVERIFY(sizeof(MotionPirParamOld_t));

typedef struct _sound_detection_param_old_t_
{
	RS_U16	    StructSize;
	RS_U8       AudioAlarmSwitch;       
	RS_U8       RiseSwitch;       
	RS_U8 		SoundIntensity;		  
	RS_U8       RiseSensitivity;        
	RS_U8       DeclineSensitivity;        
	RS_U8       DeclineSwitch;   
	RS_U8       AlarmOut;    
	RS_U8       AlarmOutTime;       
	RS_U8       RecordSwitch;      /*Record  switch*/
	RS_U8       RecordDelayTime;    
	RS_U8       EmailLink;          
	RS_U8		FtpUploadSwitch;     
	RS_U8       AudioInputEnable;  
	RS_U8       AlarmAudioLink;		 
	RS_U8	    TimeSchedule[MAX_CHN_NUM][8][48];	
	RS_U8		CloudSwitch;
	RS_S8		AlarmAudioName[32];		 
	RS_U8		FtpVdUploadSwitch;    
	RS_U8       CloudVdSwitch;	     
	RS_U8       reserve2[221];
}SoundDetectionParamOld_t;
COMPILEVERIFY(sizeof(SoundDetectionParamOld_t));

typedef struct _pir_schedule_param_old_t_
{
	RS_U8	    TimeSchedule[MAX_CHN_NUM][8][48];	
	RS_U8       reserve[256];
}PirScheduleParamOld_t;
COMPILEVERIFY(sizeof(PirScheduleParamOld_t));


typedef struct _hg_int_param_old_t_
{
	RS_U32 delaycount; 
	RS_U32 misscount;	
	RS_U32 rminsize_w; 
	RS_U32 rminsize_h; 
	RS_U32 rmaxsize_w; 
	RS_U32 rmaxsize_h;	
	RS_U32 pminsize;   
	RS_U32 pmaxsize;	
	RS_U32 cropused;	
	RS_U32 tframeNum;       
	Rect_t croproi;	
	RS_U8  HGIntSwitch;
	RS_U8  Reservel[7];
	RS_U32 SnapShotMode;
	RS_U32 SnapShotFrame[2];
	RS_U32 SavePic;
	RS_U8 Reserved[128];
}HGIntParamOld_t;

 
#define MaxYear 3 
typedef struct _alarmcc_count_old_t_
{
	RS_U32 InCountHour[31][24];  
	RS_U32 OutCountHour[31][24]; //31 days 24 hours
	RS_U32 InCountDay[12][31];   
	RS_U32 OutCountDay[12][31];  //12 months 31 days
	RS_U32 InCountMonth[MaxYear][12];  
	RS_U32 OutCountMonth[MaxYear][12]; //3 years 12 months
	RS_U8 Year[MaxYear];               
	RS_U8 YearIndex;             
	RS_U8 reserve[4];
	DateTime_t Time;             
}AlarmCC_Count_Old_t;

typedef struct _alarm_param_old_t_
{
	IOParamOld_t            IoAlarm[MAX_CHN_NUM];             
#ifdef _SUPPORT_EVENTPUSH_
	EventMotionParamOld_t	 EventMotionParam[MAX_CHN_NUM];	 
#endif
	MotionParamOld_t        Motion[MAX_CHN_NUM];              
	ODParamOld_t            OdAlarm[MAX_CHN_NUM];             
	NetAbnormalParamOld_t	 NetAbnormal;					   
	PerimeterLineParamOld_t PEALineSetting[MAX_CHN_NUM];       // 2015.11.19
	PerimeterParamOld_t     PEAPerimeterSetting[MAX_CHN_NUM];  // 2015.11.19
	OscParamOld_t	         OscSetting[MAX_CHN_NUM];		   
	PDFDCCParamOld_t       PDSetting[MAX_CHN_NUM];  		    // 2016.03.09
	PDFDCCParamOld_t       FDSetting[MAX_CHN_NUM];  		    // 2016.03.09
	PDFDCCParamOld_t       CCSetting[MAX_CHN_NUM]; 		    // 2016.03.09
	MotionPirParamOld_t    PirMotion[MAX_CHN_NUM];          
	HGIntParamOld_t 		HGIntParam[MAX_CHN_NUM];
	AlarmCC_Count_Old_t     CountCCinfo[MAX_CHN_NUM];
	SoundDetectionParamOld_t   SoundDetection[MAX_CHN_NUM];
	PirScheduleParamOld_t  PirSchedule;  
	HeatMapParamOld_t		HeatMapSetting[MAX_CHN_NUM];
}AlarmParamSetOld_t;
COMPILEVERIFY(sizeof(AlarmParamSetOld_t));

/*********************************************  Device Param  *****************************************************/
typedef struct _PtzSetting_old_t_
{
     
    unsigned char Protocol;
     
    unsigned char Baudrate;
     
    unsigned char DataBit;
     
    unsigned char StopBit;
     
    unsigned char Check;
     
    unsigned char Number;
    unsigned char EnablePtzCruise;
    unsigned char reserve;//the byte by use control recovery ptz status and  0xf0 to be Enable//0 --free,1--cruise,2--line,3--pattern;0x0f use // 1~4 number
}PtzSettingOld_t;
#ifdef __RS_DOME__
typedef struct _PtzFocus_old_t_
{
     
    BYTE FocusMode;
	BYTE reserve[7];
}PtzFocusOld_t;
#endif
typedef struct _Ptz_Schedule_Set_old_t_ {
	UINT EventScHalfHour[8][48];// 7days and 48 halfhours
	UINT Recovertime;			
	BYTE CruiseSwhich;      	
    BYTE RecoverPtzFlag; 		 
	BYTE TourRecoverflag;		 
	BYTE ScheduleTourWayFlag; 	 
	BYTE Interval_time[4];		
	BYTE reserve[4];
}PtzScheduleSetOld_t;

typedef struct _Ptz_Set_Old_t_
{
    PtzSettingOld_t UnitPtz[MAX_CHN_NUM];
#ifdef __RS_DOME__
	PtzFocusOld_t UnitPtzFocus[MAX_CHN_NUM];
#endif
}Ptz_Set_Old_t;
COMPILEVERIFY(sizeof(Ptz_Set_Old_t));

typedef struct _networkhddinfo_old{
    RS_U8 Enable;		
    RS_U8 MountType;	
    RS_U8 Reachable;	
    RS_U8 reserver[1];
    RS_S8 UserName[64];
    RS_S8 Password[64];
    RS_S8 MountIP[32];
    RS_S8 MountDir[96];
    RS_U32 MountSize;
}NetworkHddInfoOld_t;
COMPILEVERIFY(sizeof(NetworkHddInfoOld_t));

typedef struct _nasdevices_param_old_t_
{
	NetworkHddInfoOld_t NetHddInfo[8];
	RS_U8 resver[64];
}NASDeviceInfoOld_t;
COMPILEVERIFY(sizeof(NASDeviceInfoOld_t));

typedef struct _device_memdev_param_old_t_
{
	RS_U32      Redundancy;         
	RS_U32      OverWritePeriod;    
	RS_U8       OverWriteMode;      
	RS_U8       OverWriteSwitch;    
	RS_U8       reserve[6];
}StorageDevParamOld_t;
COMPILEVERIFY(sizeof(StorageDevParamOld_t));


typedef struct _DOME_PTZ_POINT_OLD_T_
{
	RS_U16 StuSize;         //Total Struct Size
	RS_U16 UnitStuSize;     //Unit Part Struct Size
	RS_S8 Num; 				
	RS_S8 GuardEnable; 		
	RS_S8 PresetEnable; 	
	RS_S8 Preset;
	RS_S8 reserved[16];
}DOME_PTZ_POINT_OLD_T;
COMPILEVERIFY(sizeof(DOME_PTZ_POINT_OLD_T));

typedef struct _DOME_PTZ_INFO_OLD_S_
{
	RS_U16 StuSize;         //Total Struct Size
	RS_U16 UnitStuSize;     //Unit Part Struct Size
	RS_S8  reserved[4];
	RS_S32 time;
	RS_S32 count;
	DOME_PTZ_POINT_OLD_T ptzpoint[256];
}DOME_PTZ_INFO_OLD_S;
COMPILEVERIFY(sizeof(DOME_PTZ_INFO_OLD_S));

// typedef struct ONVIF_PTZ_SPEED_TYPE
// {
// 	float pantilt_x;
// 	float pantilt_y;
// 	float zoom_x;
// 	float focus_x;
// }ONVIF_PTZ_SPEED_TYPE;

typedef struct _PTZ_POINT_OLD_T_
{
    RS_S8 name[64];
    RS_S8 token[64];
    RS_S8 auto_start;
    RS_S8 ptzPresetTourState;
	RS_S8 reserved1[2];
	RS_S32 panPos;
	RS_S32 tiltPos;
	RS_S8 reserved2[11];
	RS_S8 PresetBusy; 
    //ONVIF_PTZ_SPEED_TYPE speed;
	RS_S32 time_interval; 				
	RS_U16 zoomPos;			
	RS_U16 focusPos;		
	RS_S8  reserved3[16];
}PTZ_POINT_OLD_T;
COMPILEVERIFY(sizeof(PTZ_POINT_OLD_T));

typedef struct _PTZ_INFO_OLD_S_
{
	RS_S32 currentCruiseMode;            
	RS_U32 panBeltTimes;				 
	RS_U32 tiltBeltTimes;				 
	RS_U8 flagWatchBreak;				 
	RS_S8 reserved[1];
	RS_S8 isUsed;                        
	RS_U8 setting_num;                   
	PTZ_POINT_OLD_T preset_point[256];   	 
}PTZ_INFO_OLD_S;
COMPILEVERIFY(sizeof(PTZ_INFO_OLD_S));

#if 0
typedef struct _FishEye_Mode_old_t_
{
	BYTE mount_mode; 
	BYTE show_mode; 
	BYTE unused[14];
}FishEyeNewMode_t;
COMPILEVERIFY(sizeof(FishEyeNewModeOld_t));

typedef struct _RSNet_FishEye_old_t_
{
	UINT StructSize;
    BYTE code_mode;
	BYTE unused[11];
	FishEyeNewMode_t mode[2];
}FishEyeParamOld_t;
COMPILEVERIFY(sizeof(FishEyeParamOld_t));
#else
typedef struct
{
    BYTE mount_mode;
    BYTE show_mode;
	BYTE reserved[2]; 
	float init_angle;  
	BYTE unused[8];
}FishEyeNewModeOld_t;
COMPILEVERIFY(sizeof(FishEyeNewModeOld_t));
typedef struct
{
    short x;
    short y;
    BYTE unused[4];
}PtzNewPosOld_t;
COMPILEVERIFY(sizeof(PtzNewPosOld_t));
typedef struct
{
    UINT StructSize;
    BYTE code_mode;
    BYTE cur_pos;
    BYTE bsave_pos;
    BYTE unused[9];
    FishEyeNewModeOld_t mode[2];
    PtzNewPosOld_t mode1_pos[2][4];
    PtzNewPosOld_t mode2_pos[2][4];
    PtzNewPosOld_t mode3_pos[2][4];
}FishEyeParamOld_t;
COMPILEVERIFY(sizeof(FishEyeParamOld_t));
#endif

typedef struct
{
	UINT StructSize;
	BYTE BrightTime;	
	BYTE FloodLightMode;	
	BYTE FloodLightSwitch;	
	BYTE StrobeFrequency;	
	BYTE RegionSetting[200]; 
	BYTE TimeSchedule[MAX_CHN_NUM][8][48];	
	BYTE Sensitivity;        
	BYTE AlarmOutTime;       
	BYTE RecordDelayTime;    
	BYTE EmailLink;			 
	BYTE AlarmOutManager[4]; 
	BYTE RecordSwitch;		/*Record  switch*/
	BYTE FtpUploadSwitch;	 
	BYTE CloudSwitch;		 
	BYTE PushSwitch;		 
	BYTE OnvifSensitivity;
	BYTE SensitivityExNight;
	BYTE loudAlarmLink;
	BYTE SirenSwitch;	 
	BYTE SirenTime;
	BYTE ColorImageCtrl;
	BYTE DeterrenceSwitch;			 
	BYTE DeterrenceZoneMode;		 
	BYTE DeterrenceZoneMaxRegionNum; 
	BYTE EnforcerLightSwitch;	
	BYTE EnforcerBrightTime;	
	BYTE SirenType;			
	BYTE reserved[8];
	UINT DeterrenceZoneCoordinates[3][4];		 
}FloodLightParamOld_t;
COMPILEVERIFY(sizeof(FloodLightParamOld_t));
 typedef struct
{
	RS_S8 Dropboxtoken[128];
	RS_S8 DriveName[64];    
    RS_U8 TimeTrigger;
    RS_U8 AlarmEnable;
	RS_U8 CloudType;        
	RS_U8 CloudEnable;
    RS_U8 CloudOverWrite;   
    RS_U8 IntervalTime;     
    RS_U8 VideoBKFormat;    
    RS_U8 reserve[9];
}NewCloudStorageOld_t;
COMPILEVERIFY(sizeof(NewCloudStorageOld_t));

typedef struct _presetinfoparam_old_t_
{
	RS_BOOL m_isSetpre[4]; 
	RS_S8 	m_SetpreName[4][64];	
	RS_S16 	m_VerticalSetprePostion[4]; 
	RS_S16 	m_HorizonSetprePostion[4];  

	RS_U16 VerticalPos; 		
	RS_U16 HorizonPos;			
	RS_U16 VerticalStagesCounter;
	RS_U16 HorizonStagesCounter;
	RS_U8  PrivacyModeSwitch;		
	RS_U8  TraceModeSwitch;			
	RS_S8  isSavePos; 				
	RS_U8  isAutoMaintain;			
	RS_U8  Reserved[52];

	RS_S32 s32MaxVerticalPos;		
	RS_S32 s32MaxHorizonPos;
	RS_S32 s32PrivacyModeVerPos;	
	RS_S32 s32PrivacyModeHorPos;	

}PresetInfoParamOld_t;
COMPILEVERIFY(sizeof(PresetInfoParamOld_t));

typedef struct _customrecordparm_old{

	RS_S32 LinkAlarmid;					//useid
	RS_S32 CurMaxConfigAudioid;			//config max id
	
	RS_S32 MaxConfigAudioNum;			//config max id
	RS_S32 MaxSolidAudioNum;			//config max id
	
	RS_S32 AudioListIndex[8];  // id arry
	RS_S8  AudioName[8][128];

	RS_S32 Playlist[8];
}CustomRecordParmOld_t;
COMPILEVERIFY(sizeof(CustomRecordParmOld_t));


typedef struct
{
    unsigned char num;
    unsigned char reserved[7];
    struct
    {
        char name[128];
        unsigned int pos;
        unsigned char reserved[4];
        unsigned long int size[2];                      /* 0: uncompressed; 1: compressed */
        unsigned char integrality[32];    
    }data[8];
}SirenDataInfoOld_t;
COMPILEVERIFY(sizeof(SirenDataInfoOld_t));

typedef struct _device_param_old_t_
{
	StorageDevParamOld_t   StorageDevice;
	Ptz_Set_Old_t           ptzSet;		
	PresetInfoParamOld_t   PresetInfo;
	FishEyeParamOld_t      FishEye;    
	FloodLightParamOld_t 	floodLight;
	NewCloudStorageOld_t   newCloudStorage;
	UrmetHttpParamOld_t 	UrmetHttp;
	PtzScheduleSetOld_t    PTZScheduleSet;
	NASDeviceInfoOld_t		NASDevice;
	PTZ_INFO_OLD_S          ptzInfo;     
	CustomRecordParmOld_t 	CustomRecordParm;
}DeviceParamSetOld_t;
COMPILEVERIFY(sizeof(DeviceParamSetOld_t));

 
typedef struct _rs_ipc_param_old_t_
{
	RS_U32               	Size;                       /*Size == TYPE_MAX*/
	RS_U32               	keyParamCrc;                 
 	RS_U32               	Parameter[MAX_PARAMETER_NUM][3]; 
	KeyParamOld_t        	KeyParam;                    
	RS_U32				 	ParameterEx[MAX_PARAMETER_NUM_EX][3]; 
	SysParamSetOld_t     	SysParamSet;                 
	ScheduleParamOld_t   	SchedulePara;                
	StreamParamOld_t     	StreamParam;                 
	RecordParamSetOld_t     RecParamSet;                 
	LiveParamSetOld_t	    LiveParamSet;                
	NetworkParamSetOld_t    NetParamSet;                 
	AlarmParamSetOld_t      AlarmParamSet;               
	DeviceParamSetOld_t     	DeviceParamSet;              
}RsIpcParamOld_t;
COMPILEVERIFY(sizeof(RsIpcParamOld_t));

typedef struct _rs_ipcdevice_param_old_t_
{
	RS_U8				u8AsyncFlag[64];
	RS_U8				resver[712];
	KeyParamOld_t			KeyParam;	
}RsIpcDeviceParamOld_t;
COMPILEVERIFY(sizeof(RsIpcDeviceParamOld_t));

/*  :           ，   InitParamIndex      ，   
 
       2016.03.09*/

 
typedef struct _rspush_mobile_old
{
	RS_U8   AppID[64];
	RS_U8   Language[32];
	RS_U8   PushChannel[32];
	RS_U8   UUID[256];
	RS_U8   Token[1024*5];
}RsPushMobileOld_t;
COMPILEVERIFY(sizeof(RsPushMobileOld_t));

typedef struct _rspush_fliter_old
{
	RS_U8   IOAlarm[MAX_CHN_NUM];
	RS_U8   Intellect[MAX_CHN_NUM];
	RS_U8   LowBattery[MAX_CHN_NUM];
	RS_U8   Motion[MAX_CHN_NUM];
	RS_U8   PIRAlarm[MAX_CHN_NUM];
	RS_U8   StorageError[MAX_CHN_NUM];
	RS_U8   StorageFull[MAX_CHN_NUM];
	RS_U8   StorageNull[MAX_CHN_NUM];
	RS_U8   StorageReadOnly[MAX_CHN_NUM];
	RS_U8   StorageUnformatted[MAX_CHN_NUM];
	RS_U8   VideoLoss[MAX_CHN_NUM];
	RS_U8   resever[MAX_CHN_NUM][5];
}RsPushFilterOld_t;
COMPILEVERIFY(sizeof(RsPushMobileOld_t));

typedef struct _rspush_mobileinfo_old
{
    RsPushMobileOld_t stMobile;
    RsPushFilterOld_t stFilter;
}RsPushMobileInfoOld_t;
COMPILEVERIFY(sizeof(RsPushMobileInfoOld_t));

 
typedef struct _rscipher_param_old
{
    RS_U8 GcmTag[16];
    RS_U8 GcmSalt[16];
}RsCipherParamOld_t;

typedef struct _rsp2p_enc_param_old
{
    RS_U8	rsIotPrivateKey[128];
	RS_U8	rsIotCert[128];
	RS_U32	RSIotPrivateKeySize;
	RS_U32	RSIotCertSize;
	RS_U8	reserve[760];
}Rsp2pEncParamOld_t;

typedef struct _rsp2p_iot_param_old
{
	RS_U8 key[GCM_KEY_LEN];
	union
	{
		Rsp2pEncParamOld_t param;
		RS_U8 databuf[2048];
	};
}Rsp2pIotParamOld_t;

 
typedef struct _rsp2p_flash_param_old
{
	P2PParamOld_t P2PParamSet;
	Rsp2pIotParamOld_t Rsp2pIotParamSet;
}
Rsp2pFlashParamOld_t;

#endif
