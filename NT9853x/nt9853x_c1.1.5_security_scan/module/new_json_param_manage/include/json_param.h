#ifndef __JSON_PARAM_H__
#define __JSON_PARAM_H__
#include <string>
#include <vector>
#include <map>
#include <bitset>
#include <stdexcept>
#include <set>
#include "commontype.h"
#include "commondebug.h"
#include "commondef.h"
#include "sgvector.h"
#include "producttype.h"
#include "base64.h"
#include "rs_securec.h"
#include "bitoperation.h"
#include "chip_sensor_define.h"
#include "pub_device.h"

#ifdef _SUPPORT_CUSTOM_CONFIG_
#include "customConfig.h"
#endif
#include "logmanage.h"
#define SCHEDULE_BITS_MAX 48
#define HttpsCertInfoMax 16*1024
#define JSON_MAGIC (*(unsigned int*)"Rsjm")
#define JSON_BLK_MAGIC (*(unsigned int*)"Rsjb")
#define RSP2P_SERVER_NUM 20
#define SCHEDULE_GROUD_NUM 8
#define SCHEDULE_TEMPLATE_COUNT 16
#define MAX_COMBINEDALARM_NUM 16 
#define MAX_COMBINEDALARM_OPTION_NUM 8 
#define MAX_PTZ_KEEPWATCH_NUM   32  

namespace IpcSysJsonPara
{
	#define ONVIF_SCOPES_MAX 16
	#define LEN_128   128
	typedef FuncsFromProductType_t FuncSwitch_t;
	
	typedef enum
	{
		WK_SUN = 0,
		WK_MON,
		WK_TUE,
		WK_WED,
		WK_THU,
		WK_FRI,
		WK_SAT,
		WK_MAX
	}WeekIdx_E;
	
	 
	typedef enum
	{
		COMBINATIONALARM_MOTION,
		COMBINATIONALARM_IO,
		COMBINATIONALARM_LCD,
		COMBINATIONALARM_SOD,
		COMBINATIONALARM_PDVD,
		COMBINATIONALARM_FD,
		COMBINATIONALARM_CC,
		COMBINATIONALARM_CD,
		COMBINATIONALARM_QD,
		COMBINATIONALARM_LPD,
		COMBINATIONALARM_RSD,
		COMBINATIONALARM_SOUND,
		COMBINATIONALARM_VT,
		COMBINATIONALARM_ITS,
		COMBINATIONALARM_REN,
		COMBINATIONALARM_RET,
		COMBINATIONALARM_MULTITYPE,
		COMBINATIONALARM_MAX
	}CombinationAlarm_Type_E;
	typedef enum _json_param_type_e_
	{
		/* key param */
		TYPE_KEY,
	    TYPE_SCHEDULE_DATA,
	    
		/* system param */
		TYPE_SYSTEM_GENERAL,
		TYPE_SYSTEM_USER,
		TYPE_SYSTEM_NTP,
		TYPE_SYSTEM_DST,
		TYPE_SYSTEM_CAMERA,
		TYPE_SYSTEM_CAMERA_NIGHT,
		TYPE_AUTOFOCUS_INFO,
		
		/* network param */	
		TYPE_NETWORK_GRNERAL,
		TYPE_NETWORK_3G,//10
		TYPE_NETWORK_PLATFORM,
		TYPE_NETWORK_MOBILE,
		TYPE_NETWORK_DDNS,
		TYPE_NETWORK_RTSP,
		TYPE_NETWORK_CLOUD,
		TYPE_NETWORK_P2P,
		TYPE_NETWORK_FTPUPGRADE,
		TYPE_NETWORK_PUSH,
		TYPE_NETWORK_IPV6,
		TYPE_NETWORK_ONVIF,//20
		TYPE_NETWORK_IPEYE,
		TYPE_NETWORK_SNMP,
		TYPE_NETWORK_VVPUSH,
		TYPE_NETWORK_HTTPS,
		TYPE_NETWORK_HTTPS_FILE,
		TYPE_NETWORK_EMAIL_NEW,
		TYPE_NETWORK_FTP_NEW,
		TYPE_NETWORK_IPFILTER_NEW,
		TYPE_NETWORK_MULTICAST,
		TYPE_NETWORK_WIFI_NEW,//30

		/* record param */
		TYPE_RECORD_GENERAL		,
		TYPE_RECORD_COLOR		,
		TYPE_BLACKWHITE_COLOR	,
		TYPE_RECORD_VOLUME		,
		TYPE_RECORD_CAPTURE		,

		/*stream param*/
		TYPE_STREAM_MAIN		,
		TYPE_STREAM_SUB			,
		TYPE_STREAM_MOBILE		,
		TYPE_STREAM_AREA		,
		TYPE_STREAM_ALARM		,//40
		TYPE_STREAM_FOURTH		,

		/*event param*/
		TYPE_ALARM_IO			,
		TYPE_ALARM_MOTION	    ,
		TYPE_ALARM_OD			,
		TYPE_ALARM_NET			,
		TYPE_ALARM_PIR_MOTION   ,
		TYPE_SOUND_DETECTION	,
		TYPE_ALARM_EVENT		,
		
		/*AI param*/
		TYPE_ALARM_PEA_LINE     , 	
		TYPE_ALARM_PEA_PERIMETER,//50 	
		TYPE_ALARM_OSC  		,
		TYPE_ALARM_PD           ,
		TYPE_ALARM_FD           ,
		TYPE_ALARM_CC           ,
		TYPE_ALARM_HEATMAP		,
		TYPE_ALARM_CROWDAREA	,
		TYPE_ALARM_CROWDQUE		,
		TYPE_ALARM_LPD			,
		TYPE_ALARM_RSD			,
		TYPE_AIFUNC_SCHEDULE	,//60
		TYPE_AIFACEATD			,
		TYPE_AIFACEATT			,
		
		/*device*/
		TYPE_STORAGE_DEVICE		,
		TYPE_PTZ_SETING			,
		TYPE_PRESET_INFO_PARAM	,
		TYPE_FISHEYE_SET		,
		TYPE_FLOODLIGHT_PARAM	,
		TYPE_NETWORK_CLOUD_NEW	,
		TYPE_NETWORK_URMETHTTP	,
		TYPE_PTZ_SCHEDULE_SET	,//70
		TYPE_NAS_DEVICE			,
		TYPE_HK_PTZ_INFO		,
		TYPE_CUSTOM_RECORD		,

		/* live param */
    	TYPE_LIVE_GENERAL		,
    	TYPE_LIVE_OSD			,
    	TYPE_LIVE_COVER			,
    	TYPE_LIVE_INT_MANAGE	,
    	TYPE_PREVIEW_CTRL		,

		/*expand alarm*/
		TYPE_MOBILEINFO			,
	    TYPE_PEEKLIOCFG			,//80
		TYPE_USERLOGININFO		,
		TYPE_PUSHMSGPARAM		,
		TYPE_DETERRENCEPARAM	,
		TYPE_RECOVERPWD			,
		TYPE_VoiceAlarm_PARAM	,
		TYPE_PTZ				,

		TYPE_IEEE8021X			, 
		TYPE_NETWORK_RTMP,
        TYPE_LOGBLOCK           ,
        TYPE_GB28181            ,//90
		TYPE_NETWORK_P2PSERVER  ,
		TYPE_ALARM_INTRUSION	,
		TYPE_ALARM_REGIONENTRANCE,
		TYPE_ALARM_REGIONEXITING,
		TYPE_NETWORK_TUTK		,  
		TYPE_LOG_COLLECT        ,
		TYPE_SYSTEM_TEMR_CAMERA	,
		TYPE_ALARM_FIRE			,
		TYPE_ALARM_MEASURE		,
		TYPE_CONSUMERINFO_PARAM ,//100
	   	//JPT_OPD_SMART			,
	    //JPT_SVD_SMART			,
		//JPT_FDD_SMART			,
		//JPT_BBD_SMART			,
	    TYPE_SCHEDULE_TEMPLATE	,
	    TYPE_ALARM_COMBINED     ,
	    TYPE_MOBILE_PUSH        ,
	    TYPE_BABYMODE           ,
	    TYPE_LEDSTATUS          ,
	    TYPE_PTZ_CONSUMER       ,
		TYPE_CGJ_DSENSOR    	,
		TYPE_ALARM_DISARMING    ,
		TYPE_ALARM_MULTITYPE	,
        TYPE_DOORLOCK       	,//110
        TYPE_NETWORK_RS485  	,
        TYPE_NETWORK_WIEGAND	,
        TYPE_NETWORK_SIP	    ,
	    JPT_MAX,
	}JsonParamType_E;

	typedef enum _jparam_area_type_e_
	{
		AREA_TY_PM_SYSTEM = 0,
		AREA_TY_PM_NETWORK,
		AREA_TY_PM_RECORD,
		AREA_TY_PM_STREAM,
		AREA_TY_PM_EVENT,
		AREA_TY_PM_AI,
		AREA_TY_PM_DEVICE,
		AREA_TY_PM_LIVE,
		AREA_TY_PM_JSONEXPAND,
		/*-----schedule-------*/
		AREA_TY_PM_JSTSCH_RECCAP = 1000,	
		AREA_TY_PM_JSTSCH_EVTALM,	
		AREA_TY_PM_JSTSCH_ELMFTP,	
		AREA_TY_PM_JSTSCH_VDLCLD,	
		AREA_TY_PM_JSTSCH_CDVFLT,	
		AREA_TY_PM_JSTSCH_SRNEFT,	
		AREA_TY_PM_JSTSCH_OTHER,	
		/*-----schedule-------*/
		AREA_TY_PM_MAX,
	}JParamAreaType_E;
	
	typedef enum _json_schedule_type_e_
	{
	    JST_REC_NORMAL, JST_REC_MOTION, JST_REC_IO, JST_REC_PIR, JST_REC_SMART, JST_REC_SD, JST_REC_VT, JST_REC_PID, JST_REC_LCD, JST_REC_SOD, JST_REC_PD, JST_REC_FD, JST_REC_CC, JST_REC_FR, JST_REC_FATT, JST_REC_CD, JST_REC_QD, JST_REC_LPD, JST_REC_LPR, JST_REC_RSD, JST_REC_INTRUSION, JST_REC_REGIONENTRANCE, JST_REC_REGIONEXITING, JST_REC_MEASURE, JST_REC_FIRE, JST_REC_MULTITYPE,
	    JST_CAP_NORMAL, JST_CAP_MOTION, JST_CAP_IO, JST_CAP_PIR, JST_CAP_SMART, JST_CAP_SD, JST_CAP_VT, JST_CAP_PID, JST_CAP_LCD, JST_CAP_SOD, JST_CAP_PD, JST_CAP_FD, JST_CAP_CC, JST_CAP_FR, JST_CAP_FATT, JST_CAP_CD, JST_CAP_QD, JST_CAP_LPD, JST_CAP_LPR, JST_CAP_RSD,	JST_CAP_INTRUSION, JST_CAP_REGIONENTRANCE, JST_CAP_REGIONEXITING, JST_CAP_MEASURE, JST_CAP_FIRE, JST_CAP_MULTITYPE,
	    JST_EVT_NORMAL, JST_EVT_MOTION, JST_EVT_IO, JST_EVT_PIR, JST_EVT_SMART, JST_EVT_SD, JST_EVT_VT, JST_EVT_PID, JST_EVT_LCD, JST_EVT_SOD, JST_EVT_PD, JST_EVT_FD, JST_EVT_CC, JST_EVT_FR, JST_EVT_FATT, JST_EVT_CD, JST_EVT_QD, JST_EVT_LPD, JST_EVT_LPR, JST_EVT_RSD, JST_EVT_INTRUSION, JST_EVT_REGIONENTRANCE, JST_EVT_REGIONEXITING, JST_EVT_MEASURE, JST_EVT_FIRE, JST_EVT_MULTITYPE,
	    JST_ALM_NORMAL, JST_ALM_MOTION, JST_ALM_IO, JST_ALM_PIR, JST_ALM_SMART, JST_ALM_SD, JST_ALM_VT, JST_ALM_PID, JST_ALM_LCD, JST_ALM_SOD, JST_ALM_PD, JST_ALM_FD, JST_ALM_CC, JST_ALM_FR, JST_ALM_FATT, JST_ALM_CD, JST_ALM_QD, JST_ALM_LPD, JST_ALM_LPR, JST_ALM_RSD, JST_ALM_INTRUSION, JST_ALM_REGIONENTRANCE, JST_ALM_REGIONEXITING, JST_ALM_MEASURE, JST_ALM_FIRE, JST_ALM_MULTITYPE,
	    JST_ELM_NORMAL, JST_ELM_MOTION, JST_ELM_IO, JST_ELM_PIR, JST_ELM_SMART, JST_ELM_SD, JST_ELM_VT, JST_ELM_PID, JST_ELM_LCD, JST_ELM_SOD, JST_ELM_PD, JST_ELM_FD, JST_ELM_CC, JST_ELM_FR, JST_ELM_FATT, JST_ELM_CD, JST_ELM_QD, JST_ELM_LPD, JST_ELM_LPR, JST_ELM_RSD, JST_ELM_INTRUSION, JST_ELM_REGIONENTRANCE, JST_ELM_REGIONEXITING, JST_ELM_MEASURE, JST_ELM_FIRE, JST_ELM_MULTITYPE,
	    JST_FTP_NORMAL, JST_FTP_MOTION, JST_FTP_IO, JST_FTP_PIR, JST_FTP_SMART, JST_FTP_SD, JST_FTP_VT, JST_FTP_PID, JST_FTP_LCD, JST_FTP_SOD, JST_FTP_PD, JST_FTP_FD, JST_FTP_CC, JST_FTP_FR, JST_FTP_FATT, JST_FTP_CD, JST_FTP_QD, JST_FTP_LPD, JST_FTP_LPR, JST_FTP_RSD, JST_FTP_INTRUSION, JST_FTP_REGIONENTRANCE, JST_FTP_REGIONEXITING, JST_FTP_MEASURE, JST_FTP_FIRE, JST_FTP_MULTITYPE,
		JST_VDL_NORMAL, JST_VDL_MOTION, JST_VDL_IO, JST_VDL_PIR, JST_VDL_SMART, JST_VDL_SD, JST_VDL_VT, JST_VDL_PID, JST_VDL_LCD, JST_VDL_SOD, JST_VDL_PD, JST_VDL_FD, JST_VDL_CC, JST_VDL_FR, JST_VDL_FATT, JST_VDL_CD, JST_VDL_QD, JST_VDL_LPD, JST_VDL_LPR, JST_VDL_RSD, JST_VDL_INTRUSION, JST_VDL_REGIONENTRANCE, JST_VDL_REGIONEXITING, JST_VDL_MEASURE, JST_VDL_FIRE, JST_VDL_MULTITYPE,
	    JST_CLD_NORMAL, JST_CLD_MOTION, JST_CLD_IO, JST_CLD_PIR, JST_CLD_SMART, JST_CLD_SD, JST_CLD_VT, JST_CLD_PID, JST_CLD_LCD, JST_CLD_SOD, JST_CLD_PD, JST_CLD_FD, JST_CLD_CC, JST_CLD_FR, JST_CLD_FATT, JST_CLD_CD, JST_CLD_QD, JST_CLD_LPD, JST_CLD_LPR, JST_CLD_RSD, JST_CLD_INTRUSION, JST_CLD_REGIONENTRANCE, JST_CLD_REGIONEXITING, JST_CLD_MEASURE, JST_CLD_FIRE, JST_CLD_MULTITYPE,
		JST_CDV_NORMAL, JST_CDV_MOTION, JST_CDV_IO, JST_CDV_PIR, JST_CDV_SMART, JST_CDV_SD, JST_CDV_VT, JST_CDV_PID, JST_CDV_LCD, JST_CDV_SOD, JST_CDV_PD, JST_CDV_FD, JST_CDV_CC, JST_CDV_FR, JST_CDV_FATT, JST_CDV_CD, JST_CDV_QD, JST_CDV_LPD, JST_CDV_LPR, JST_CDV_RSD,	JST_CDV_INTRUSION, JST_CDV_REGIONENTRANCE, JST_CDV_REGIONEXITING, JST_CDV_MEASURE, JST_CDV_FIRE, JST_CDV_MULTITYPE,
	    JST_FLT_NORMAL, JST_FLT_MOTION, JST_FLT_IO, JST_FLT_PIR, JST_FLT_SMART, JST_FLT_SD, JST_FLT_VT, JST_FLT_PID, JST_FLT_LCD, JST_FLT_SOD, JST_FLT_PD, JST_FLT_FD, JST_FLT_CC, JST_FLT_FR, JST_FLT_FATT, JST_FLT_CD, JST_FLT_QD, JST_FLT_LPD, JST_FLT_LPR, JST_FLT_RSD, JST_FLT_INTRUSION, JST_FLT_REGIONENTRANCE, JST_FLT_REGIONEXITING, JST_FLT_MEASURE, JST_FLT_FIRE, JST_FLT_MULTITYPE,
	    JST_SRN_NORMAL, JST_SRN_MOTION, JST_SRN_IO, JST_SRN_PIR, JST_SRN_SMART, JST_SRN_SD, JST_SRN_VT, JST_SRN_PID, JST_SRN_LCD, JST_SRN_SOD, JST_SRN_PD, JST_SRN_FD, JST_SRN_CC, JST_SRN_FR, JST_SRN_FATT, JST_SRN_CD, JST_SRN_QD, JST_SRN_LPD, JST_SRN_LPR, JST_SRN_RSD, JST_SRN_INTRUSION, JST_SRN_REGIONENTRANCE, JST_SRN_REGIONEXITING, JST_SRN_MEASURE, JST_SRN_FIRE, JST_SRN_MULTITYPE,
	    JST_EFT_NORMAL, JST_EFT_MOTION, JST_EFT_IO, JST_EFT_PIR, JST_EFT_SMART, JST_EFT_SD, JST_EFT_VT, JST_EFT_PID, JST_EFT_LCD, JST_EFT_SOD, JST_EFT_PD, JST_EFT_FD, JST_EFT_CC, JST_EFT_FR, JST_EFT_FATT, JST_EFT_CD, JST_EFT_QD, JST_EFT_LPD, JST_EFT_LPR, JST_EFT_RSD, JST_EFT_INTRUSION, JST_EFT_REGIONENTRANCE, JST_EFT_REGIONEXITING, JST_EFT_MEASURE, JST_EFT_FIRE, JST_EFT_MULTITYPE,
		JST_IMAGE_SET,  JST_IRCUT_MODE, JST_FUN_FD, JST_FUN_PVD, JST_FUN_PID, JST_FUN_LCD, JST_FUN_SOD, JST_FUN_CC, JST_FUN_HM, JST_FUN_CD, JST_FUN_QD, JST_FUN_LPD, JST_FUN_RSD, JST_FUN_INTRUSION, JST_FUN_REGIONENTRANCE, JST_FUN_REGIONEXITING, JST_FUN_FIRE, JST_FUN_MEASURE, JST_FUN_MULTITYPE,
		JST_TRACK_PD,JST_FUN_DETERRENCE,JST_FUN_IO, JST_FUN_MOTION,JST_FUN_OD, JST_FUN_SOUND,JST_IMG_SCH,JST_FUN_MOBILEPUSH,JST_FUN_OUTPUT,JST_FUM_DISARMING,JST_SCENARIOIZATION,JST_FUN_PIR,
		JST_MAX,
	}JsonScheduleType;

	typedef enum _default_schedule_type_e_
	{
		TYPE_SCHEDULE_IMAGE,
		TYPE_SCHEDULE_NORMALRECORD,
		TYPE_SCHEDULE_EVENT,
		TYPE_SCHEDULE_INT,
        TYPE_SCHEDULE_THERMAL,
		TYPE_SCHEDULE_CAPTURE,
		TYPE_SCHEDULE_NETWORK,
		TYPE_SCHEDULE_DEVICE,
		TYPE_SCHEDULE_MAX
	}DefaultScheduleType;
	/****************************Key Param***************************************/
	typedef struct _key_param_t_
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
		RS_U8			reserve11[2];
		RS_U32			FlashWriteCount;
        RS_S8			AtfVer[24];
        RS_S8			AttachVer[24];
		RS_U8			reserve[100];
#endif
	}KeyParam_t;
	COMPILEVERIFY(sizeof(KeyParam_t));

	typedef struct _rs_ipcdevice_param_t_
	{
		RS_U8				u8AsyncFlag[64];
		RS_U8				u8JsonParmVer;		
		RS_U8				u8ParmEncryptVer;	
		RS_U8 ssid_after_autotest[COMM_NAME_LENGTH];     
    	RS_U8 psk_after_autotest[COMM_NAME_LENGTH];      
    	RS_U8 pki_after_autotest[COMM_NAME_LENGTH];      
    	RS_U8 pki_id_after_autotest;                     
    
		RS_U8				resver[325];
		KeyParam_t			KeyParam;	
	}RsIpcDeviceParam_t;
	COMPILEVERIFY(sizeof(RsIpcDeviceParam_t));
	/****************************Key Param***************************************/
	
	/****************************System Param***************************************/
	typedef struct _sys_general_param_t_
	{
		RS_U32	  	LangUseFlag;		 
		RS_U8 	 	CurrentLang;		 
		RS_U8		VideoFormat;		 
		RS_U8		DateMode;			 
		RS_U8		TimeMode;			 
		RS_U8		AutoMaintainSwitch;  
		RS_U8		MaintainPeriod1;	 
		RS_U8		MaintainPeriod2;	 
		RS_U8		Time[4]; 
		RS_U8		P2PSwitch;			/* ON:0/1,OFF:2*/
		RS_U8		WatermarkSwitch;
		RS_U8 	  	SystremLightSwitch;	 
		RS_U8		FanSwitch;	 
		RS_U32		ClientAutoLogoutTime;
		RS_U8		FlickerLessSwitch;		 
        RS_U8       SystemDateTime[6];       
	}SysGeneralParam_t;

	typedef struct _sys_ntp_param_t_
	{
		RS_U8       NtpSwitch;        
		RS_U8       NtpServer;        
		RS_U16      NtpPort;          
		RS_U16      SyncPeriod;       
		RS_U8       TimeZone;         
		RS_U8       NtpServAddr[64]; //
		RS_U8       IsGmtCstFlag;
		RS_U8		UTCZoneName[128];
	}NtpParam_t;
	
	typedef struct _sys_dst_param_{
		RS_SLONG	StartSecond;	  
		RS_SLONG	EndSecond;		  
		RS_S8		StartHour[4];	  
		RS_S8		EndHour[4]; 	  
		RS_S8		StartDate[4];	  
		RS_S8		EndDate[4]; 	  
		RS_U8		StartMonth; 	  
		RS_U8		EndMonth;		  
		RS_U8		StartWeek;		  
		RS_U8		EndWeek;		  
		RS_U8		StartWeekDay;	  
		RS_U8		EndWeekDay; 	  
		RS_U8		DstSwitch;		  
		RS_U8		DstMode;		  
		RS_BOOL 	HaveDstTime;	  
		RS_U8		OffSet; 		  
	}DstParam_t;

	typedef struct _sys_camera_param_t_
	{
		RS_U8		IRCutMode;		    
		RS_U8		IRCutDelay; 	 /* 0~36;unit:s */  
		RS_U8 	  	IRCutSensitive;	 /* 0:Hight;1:Midd;2:Low */
		RS_U8 	 	IRFuncType;	  
		RS_U8		Mirror; 		  
		RS_U8		Flip;			  
		RS_U8		Rotate; 		  
		 
		RS_U8		BackLightMode;	 /* 0:disable, 1:enable default:0 //2：UP	3:DOWN	4: LEFT 5: RIGHT 6:GLOBAL */
		RS_U8		BackLightLevel;  /* 0:low, 1:middle, 2:high default: 1	//if mode>=2  level：1~15	default：2 */
		 
		RS_U8		R3dnrMode;		 /* 0:disable, 1:auto, 2:manual */
		RS_U8		R3dnrThreshTarget;	/* the thresh value when manual [0,0xff] */
		 
		RS_U8		DefogMode;		 /* 0:disable, 1:auto, 2:manual */
		RS_U8		DefogStrength;	  
		 
		RS_U8		DwdrMode;		 /* 0:disable, 1:enable */
		RS_U8		DwdrStrength;	  
		 
		RS_U8		GainControlMode; /* 0:off, 1:low, 2:middle, 3:high */
		 
		RS_U8		WBMode; 		 /* 0:auto, 1:manual, 2:indoor */
		RS_U8		Rgain;			  
		RS_U8		Ggain;			  
		RS_U8		Bgain;			  
		 
		RS_U8		ShutterMode;	  
		RS_U8		ShutterSpeed;	  
		RS_U8		FlickerCtrl;	  
		RS_U8 		IRISEnable; 	  
		RS_U8 		AutoFocusSwitch;  
		RS_U8		LEDEnable;			/*0/1/3:ON;4:OFF,2:auto,5:manual IR LED Light*/  
		RS_U8		BackLightZone;		 
		RS_U8		BackLightSwitch;	/* blcklight really on or off ??  0 is real off, 1 is real on  */
		RS_U8		BackLightLevelBp;	/* 0x1 -- 0xf */
		RS_U8		NewParamUsedCheck;	/*  bit   ，  1                ，  0         
											bit 0  --> BLC level ##     0/1/2         ，    1-15      
											bit 1  --> AGC level ##     0/1/2/3  off/low/middle/high，     IPC   AgcMode    
											....*/
		RS_U8		IRLEDStrength;		   
		TimeSet_t	StartTime;			 
		TimeSet_t	EndTime;			 
		RS_U8		CameraParamMode;	 
		RS_U8 		AntiShakeEnable;	 
		RS_U8 		AntiShakeLevel; 	 
		RS_U8		HLCSwitch;			 
		RS_U8		HLCStrength;		 
		RS_U8		IRLEDStrengthEx;	   
		RS_U8		ShutterSpeedMax;	 
		RS_U8		ShutterSpeedMin;	 
		RS_U8		IrisValue;			 
		RS_U8		IrisMax;			 
		RS_U8		IrisMin;			 
		RS_U8		ImageSetting;		 
		RS_U8		WhiteLight; 		 
		RS_U8		ImageSensitivity;	 
		RS_U8		WarmLightLevel; 	 
		 
		RS_U8 		DISEnable;		     
		 
		RS_U8      	AntiOverEXPEnable;       
		 
		RS_U8 		MaxZoomRatio;       
		RS_U8 		fiewangle_enable;	 
		RS_U8 		fiewangle_level;	 
		
		RS_U8 		InfraredLed;        
		
		RS_U8		ShutterModeBP;	  
		RS_U8		ShutterSpeedBP;	  
		RS_U8		BackLightSwitchBP;	/* blcklight really on or off ??  0 is real off, 1 is real on  */
		RS_U8		DwdrModeBP;		 /* 0:disable, 1:enable */
		RS_U8		HLCSwitchBP;			 
		RS_U8		BackLightModeBP;	 /* 0:disable, 1:enable default:0 //2：UP	3:DOWN	4: LEFT 5: RIGHT 6:GLOBAL */
		RS_U8		ImageSettingBP;		 
		RS_U8		IRCutModeBP;		    
		 
		RS_U8		DwdrModeFDBP;		 /* 0:disable, 1:enable */
		RS_U8		BackLightSwitchFDBP;	/* blcklight really on or off ??  0 is real off, 1 is real on  */
		RS_U8		HLCSwitchFDBP;			 
		RS_U8		BackLightModeFDBP;	 /* 0:disable, 1:enable default:0 //2：UP	3:DOWN	4: LEFT 5: RIGHT 6:GLOBAL */
		RS_U8		ShutterModeFDBP;	  
		RS_U8		ShutterSpeedFDBP;	  
	}CameraParam_t;

	typedef struct _sys_user_param_t_
	{
		RS_S8		UserName[32];		 
		RS_S8		Password[32];		 
		RS_S8		PwdConfirm[32]; 	 

		RS_U32		UserSetRight;		 
		RS_U32		PreviewChannel; 	 
		RS_U32		PlayBackChannel;	 
		RS_U32		BackupChannel;		 
		RS_U8		UserPlayBack;		 
		RS_U8		UserBackup; 		 
		RS_U8		UserPreview;		 

		RS_U8		UserSwitch; 		 
		RS_U8		PwdSwitch;			 
		RS_U8 	  	IsLive;			 
		
		RS_U8		FirstLoginFlag;
		RS_U8		RtspRight;
		RS_U8		OnvifRight; 		
		DateTime_t	stLastModifyPasswd; 
		RS_U8		RecoverPasswordFlag; 
	}UserParam_t;

#ifdef _SUPPORT_URMETFOCUS_
	typedef struct _AUTO_FOCUS_INFO_T_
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
	}AUTO_FOCUS_INFO_T;
#else
	typedef struct _AUTO_FOCUS_INFO_T_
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
	}AUTO_FOCUS_INFO_T;
#endif
	typedef struct _sys_thermal_camera_param_t_
	{
		RS_U8       R2dNoiseReduction;	 
		RS_U8       R3dNoiseReduction;   
		RS_U8       DetailEnhancement; 	 
		RS_U8       EnhanceRegional;  	/*        ：0：  25%（Center 25%），1：  50%（Center 50%），2：  75% （Center 75%），3：  (Bottom)，
															4：  (Middle)，5：  (Top)，6：   (Custom)，7：  （Full Screen），8：  （Disable)
															         ，          ，          */
		RS_U8       Fusiontype;		 	 
		RS_U8       ImageFusionRatio;	 
		RS_U8       EdgeFusionRatio;	 
		RS_S32      HorizontalTrim;	 	 
		RS_S32      VerticalTrim;		 
		RS_S32      FusionDistance;		 
		Rect_t 		CustomEnhanceRect;   
	}ThermalCameraParam_t;

	typedef struct _CONSUMERINFO_PARAM_T_
	{
        unsigned char cloud_switch; 
        unsigned char privacy_clause_switch;    
		char user_uid[128];
	    char user_did[128];
	    char auth_key[128];
	    char country_code[128];	   
	    char server_port[128];     
	    char key_iv[128];
	    char server_ip_addr[64][4];
	    unsigned short server_ip_port[64];   
	    char country_code_list[2048];	
	    char area_code[128];   
        char user_email[128];   
		RS_U16 pushed_images_count[MAX_CHN_NUM]; 
    	RS_U16 sent_images_count[MAX_CHN_NUM];   
    	RS_U16 sent_msg_count[MAX_CHN_NUM];      
		RS_U16 pushed_msg_count[MAX_CHN_NUM]; 
	}ConsumerInfoParam_t;
	/****************************System Param***************************************/
	/****************************Network Param***************************************/
	typedef struct _network_general_param_t_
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
		RS_U8       AudioPwdTransfer;  
	}NetGeneralParam_t;
	typedef struct _HttpsCustomCertificate_Param_t_
	{
		RS_S32 https_custom_size[2];					  
		RS_S8 https_custom_integrality[SHA256_CIPHER_LEN];	 
		RS_S8 https_custom_certificate[COMM_NAME_LENGTH * 64 * 2];	  
	}HttpsCustomCertificateParam_t;
	
	typedef struct _New_network_IEEE8021X_Param_t_
	{
		RS_S8 user_name[COMM_NAME_LENGTH];				  
		RS_S8 password[COMM_NAME_LENGTH];				  
	
		HttpsCustomCertificateParam_t ca_cert;				    
		HttpsCustomCertificateParam_t client_cert;			    
		HttpsCustomCertificateParam_t private_key;			    
		char private_key_password[COMM_NAME_LENGTH];	 
	
		RS_S32 ieee8021x_switch;				  
		RS_S32 auth_methods;					  
		RS_S32 eapol_version;                     
	}NEW_IEEE8021XParam_t;

    typedef struct _GB28181_Param_t_
    {
        RS_S32  server_port;
        RS_S32  local_port;
        RS_S8   server_ip[32];
        RS_S8   server_id[64];
        RS_S8   device_id[64];
        RS_S8   channel_nvr_id[64][64];
        RS_S8   pwd[32];
        RS_S8   alarm_id[64][64];
        RS_S32  enableflag;     // 1:Enable , 0:Disable   
        RS_S32  stream_port;
        RS_S32  md5Enable;       
        RS_S32  maxtimeouts; 
        RS_S32  streamtype;
        RS_S32  heartbeatTime; 
        RS_S8   dev_name[32];
        RS_S8   server_domain[12];
        RS_S32  expires;  
        RS_S32  support_broadcasttalk;      
    }GB28181JsonParam_t;

	typedef struct _network_3G_param_t_
	{
		RS_S8		Apn[24];		   
		RS_S8	    DataServer[24];    
		RS_S8		UserName[16];	   
		RS_S8		Password[16];	   
		RS_U8       NetworkType;      /*1 WCDMA, 2 EVD0 3...*/
		RS_U8       ConnectProcotol;   
	}Net3GParam_t;

	typedef struct _network_ddns_param_t_
	{
	    RS_S8       HostName[32];      
	    RS_S8       ServerAddr[32];        		
	    RS_S8       UserName[32];      
	    RS_S8       Password[32];      
	    RS_U32      DDNSUseFlag;       
	    RS_U8       DdnsSwitch;        
		RS_U8       UpdateInterval;    
	    
	    RS_U8 		CommaxUseLoginFlag;
	    //RS_U8 		DDNSID[12];
	    
	    RS_U32 		extendDDNS;    
	}DdnsParam_t;

	typedef struct _network_rtsp_param_t_
	{
		RS_S8       RtspUserName[32];  
		RS_S8       RtspPassword[32];  
		RS_U16      RtspPort;          
		RS_U8       CheckFlag;        /*1 true, 0 false*/
		RS_U8       RtspSwitch;       /*1 true, 0 false*/
		RS_U8       RTSPAuthType;     /*rtsp authority type(0:none 1:basic 2:digest)*/
		RS_U8       AnonymousLogin;
		RS_U8       IPEYEEnable;
		RS_U8		MetaDataPlatform; 
	}RtspParam_t;

	typedef struct _network_P2P_Param_t_
	{
		RS_S8       Uid[32];          /*P2P id*/
		RS_S8       UserName[32];      
		RS_S8       Password[32];      
		RS_U8       P2PState;          
		RS_U8       reserve[7];
	}P2PParam_t;
	COMPILEVERIFY(sizeof(P2PParam_t));

    typedef struct _network_P2P_ServerParam_t
    {
        RS_S8 ip[RSP2P_SERVER_NUM][4];
        RS_S32 port[RSP2P_SERVER_NUM];
		RS_S8 device_status_switch;
    }P2P_ServerParam_t;

	typedef struct _network_TUTK_param_t_
	{
		RS_S8		alarmlink_enable;	
		RS_S8		pushnotification_enable;
		RS_S8		motion_enable;
		RS_S8		pir_enable;
		RS_S8		input_enable;	
		RS_S8		perimeterIntrusion_enable;
		RS_S8		lineCrossing_enable;
		RS_S8		stationaryObject_enable;

		RS_S8		human_enable;
		RS_S8		vehicle_enable;	
		RS_S8		attributeDetection_enable;
		RS_S8		face_enable;
		RS_S8		crossCounting_enable;
		RS_S8		crowdDensity_enable;
		RS_S8		queueLength_enable;	
		RS_S8		licensePlate_enable;
		
		RS_S8		rareSound_enable;
		RS_S8		sound_enable;
		RS_S8		videoTampering_enable;
		RS_S8		automaticNetworkReplenishment_enable;	

		RS_S8		device_setting[4096];
		RS_S8	    cammeta[4096];   
	}NetTUTKParam_t;
    
	typedef struct _network_FtpUpgrade_Param_t_
	{
		RS_S8  		FtpAddr[32];
		RS_S8  		UserName[32];
		RS_S8  		UserPwd[32];
		RS_S8  		FtpPath[96];
		RS_U16 		FtpPort;
		RS_U8  		FtpUpgradeSwitch;  /*0==false,  1 == true*/
		RS_U8  		FtpUpgradeTips;    /*0 == false,  1 == true*/
		RS_U8  		FtpAutoTestSwitch;     
	}FtpUpgradeParam_t;

	typedef struct _PushInfo_ 
	{
		
		//int msg_type;               /* push message type 0-3, default 0(message) */
		//int device_type;            /* device tpye 1-5, 3->android 4->IOS */
		int push_flag;              /* 1->push  other->not push */
		//int push_type;              /* BAIDU_ANDROID, and so on */
		//int status;
		//unsigned int access_id;      /* baidu: push channeld identification, baidu only
		//									   2902                                    qq xg: access ID
		//									   2903                                     */
		bool pushswitch;
		char device_token[256];     /*device token */
		char channel_id[256];       /* baidu*/
		char api_key[256];          /* baidu or qq  app apiky */
		//char secret_key[256];       /* baidu or qq  app  secretkey */
		char deviece_name[256];
		//char phone_name[256];
		//char phone_type[256];
	}PushInfoParam_t;
	
	typedef struct _Ipv6setting_{
		//unsigned int	 StoreSize;
		int prefixlen;
		char Local_ipv6_addr[40];
		char Global_ipv6_addr[40];
		char ipv6_dns1_addr[40];	
		char ipv6_dns2_addr[40];
	}Ipv6setting_t;

	typedef struct _onvif_discovey_mode_t_//ONVIF_DISCOVERY_MODE_TYPE
	{
		int discoveryMode;    
	}OnvifDiscoveryMode_t;//ONVIF_DISCOVERY_MODE

	typedef struct _onvif_device_scope_t_//ONVIF_DEVICE_SCOPE
	{
		char onvifScopes[ONVIF_SCOPES_MAX][LEN_128];  
	}OnvifDeviceScope_t;//ONVIF_DEVICE_SCOPE

	typedef struct _onvif_relay_output_t_//ONVIF_RELAY_OUTPUT_TYPE
	{
		int		idleState;    //  0: CLOSE  1:OPEN
		int		relayMode;
		long	delayTime;    
		int		logicalState;   /*  0    –     ，        。
	                                1    –     ，                  */
	}OnvifRelayOutput_t;//ONVIF_RELAY_OUTPUT_TYPE
	
	typedef struct _onvif_param_t_
	{
		OnvifDiscoveryMode_t DiscoveryMode;
		OnvifDeviceScope_t DeviceScope;
		OnvifRelayOutput_t RelayOutput;
		unsigned char OnvifcellBits[64];
		char OnvifRuleName[32];
		RS_S8       OnvifSwitch; 
	}OnvifParam_t;

	typedef struct _network_ipeye_Param_t_
	{
	    RS_S8	CloudId[64];      	 
		RS_S8	CloudIdEnable;	 
	}IpeyeParam_t;

	typedef struct _snmp_encryption_param_t_{
		RS_U8 Authentication;  
		RS_S8 EncryptedType;    
		RS_S8 Username[16];
		RS_S8 AuthenticationPassword[16];
		RS_S8 EncryptedPassword[16];
	}PEncryptionParam_t;
	
	typedef struct _snmp_param_t_
	{
		RS_U8  SnmpVersions;   
		RS_U8  SecurityLevel;       /*0:NoAuth,NoPriv 1:Auth,NoPriv 2:Auth,Priv */
		RS_U8  SnmpEnable;	/* 1 enable, 0 disable */
		UINT   SnmpPort;/*snmp port ;The default value is 161*/
		UINT   Trapport;						  
		RS_S8  readcommunity[16];		 
		RS_S8  writecommunity[16];	  
		RS_S8  TrapIPAddr[32];		    
		PEncryptionParam_t Authentication[2];  
	}SnmpParam_t;

	typedef struct  _network_VVPush_Subscrip_Param_t_
	{
		RS_U8  intellect;
		//RS_U8  hddPush;
		
		RS_S32 motionAlarm[8];
		RS_S32 pirAlarm[8];
		//RS_S32 videoLoss[8];
		RS_S32 ioAlarm[8];
		//RS_S32 lowPower[8];
	}VVPushSubscripParam_t;

	typedef struct _network_https_param_t_
	{
		RS_U8  HttpsSwitch;
		RS_U8  fileExist; 
		RS_S32 HttpsType;   
		RS_U32 HttpsPort;
	}HttpsParam_t;

	typedef struct _network_https_file_param_t
	{
		RS_S32 HttpsFileSize[HTTPS_MAX];
		RS_S8  HttpsFile[HttpsCertInfoMax];
		RS_U8  bcompress;	   
	}HttpsFileParam_t;

	typedef struct _network_newemail_param_t_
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
		RS_S8       usename[128];
		RS_U8		kgCheck;
		RS_U8		EmailType;			/*0: outlook  1:other*/
		RS_S8		OutlookAcount[128];	 
		RS_S8		RefreshToken[1024];
	}NewEmailParam_t;

	typedef struct _network_newftp_param_t_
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
		RS_U8		FtpMode;			/*0:FTP 1:SFTP*/
	}NewFtpParam_t;

	typedef struct _network_cloudstorage_Param_t_
	{
	    
	    
	    RS_S8 		DirName[32];   	   
	    
		RS_U8 		CloudSwitch;       
	    RS_U8 		CloudType;         
	    RS_U8 		TimeTrigger;
	    
	    RS_S8 		MotionSwitch;	   
		NewEmailParam_t CloudEmail;	   
		NewFtpParam_t  CloudFtp;          
	}CloudStorageParam_t;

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
	}MulticastParam_t;

	typedef struct _network_wireless_t_
	{
	    RS_S8 	ssid[36]; 
	    //RS_S8 	mac[32];
	    
	    
	    RS_S8 	pskValue[36];
	}Wireless_t;

	typedef struct _network_newwifi_t_
	{
	    RS_S8 	ssid[128];
	    RS_S8 	pwd[128];

	    RS_U8 	ip[4];   
	    RS_U8 	netmask[4];    
	    RS_U8 	gateway[4];
	    RS_U8 	dns[4];

	    //RS_U8 	mac[6];
		RS_U8   encryptType;     
		

	    RS_U8   wifiSwitch; /* 1 on; 0 off */
	    RS_U8   authMode;    
		RS_U8   netMode;     

		RS_U8   isOnlineAPconnect;	 
	}NewWifiParam_t;

	typedef struct _network_platform_param_t_
	{
	    RS_S8       PuID[32];
	    RS_S8       PlatformIPAddr[32];
	    RS_U32      PlatformShowTag;
	    RS_U16      PlatformPort;
	    RS_U8       PlatformSelect;
	    RS_U8       PlatformSwitch;
	    RS_U8       MediaConType;   
	}PlatformParam_t;

	typedef struct _network_mobile_param_t_
	{
	    RS_S8       UserName[32];      
	    RS_S8       UserPwd[32];       
	    
	    
	}MobileParam_t;

	typedef struct
	{
		RS_U8 StartIPAddress[64];	 
		RS_U8 EndIPAddress[64]; 	 
		RS_U8 IPType;				   
	}NewFilterIPAddress_t;
	
	typedef struct
	{
		//RS_U32 StructSize;
		RS_U8 EnableIPFilter;	 
		RS_U8 ChooseIPFilter;	 
		RS_U8 RestrictedType;      	 
		RS_U32 BlacklistCount;      	 
		RS_U32 WhitelistCount;      	 
		NewFilterIPAddress_t Blacklist[64];   
		NewFilterIPAddress_t Whitelist[64];   
	}NewIPFilterParam_t;
	
	typedef struct _network_Rtmp_t_
	{
		RS_U8  rtmp_switch;
		RS_S8   server_address[128];
		RS_U8   stream_type;
		RS_U8   rtmp_channel;          
	}Rtmp_t;

    typedef struct _network_RS_485_param_t_
	{
		unsigned char Enable;       
		unsigned char Protocol;     
        unsigned int Baudrate;    
        unsigned char DataBit;      
        unsigned char StopBit;      
        unsigned char Parity;       
        unsigned char Address;      
	}RS485Param_t;

    typedef struct _network_Wiegand_param_t_
	{
		unsigned char Enable;       
		unsigned char Direction;    
	}WiegandParam_t;

    typedef struct _network_SIP_Account_param_t_
	{
		unsigned char ActiveSwitch;     
		char Name[64];                  
		char UserID[64];                
        char SIPAddress[64];            
        unsigned char TransportMode;    // 0-UDP; 1-TCP; 2-TLS
        unsigned char status;           // 0-Unavailable; 1-Avaliable
        char Domain[64];                
        char Password[64];              
        char AuthenticationID[64];      
        char CallerID[64];
	}SIPAccountParam_t;

    typedef struct _SIP_Recipient_Schedule_Data_t_
    {
        bool _enable;
        int _start_time;
        int _end_time;
        int _weekday;
    }RecipientScheduleData_t;

    typedef struct _network_SIP_Recipient_param_t_
	{
		unsigned char SelectSwitch;     
		char Name[64];                  
        char SIPAddress[64];            
        RecipientScheduleData_t AlarmSchedule[8]; 
	}SIPRecipientParam_t;

    typedef struct _network_SIP_param_t_
	{
		unsigned char Enable;           
		unsigned char SIPCallSwitch;    
		unsigned char VOIPStreamType;   
		unsigned int  SIPPort;          
		unsigned int  SIPTLSPort;       
		unsigned int  RTPPort;          
        unsigned char ICESwitch;        
		unsigned char TURNSwitch;       
        char TURNServerAddress[64];     
        char UserName[64];              
        char password[64];              
		unsigned char STUNSwitch;       
        char STUNServerAddress[64];     
        SIPAccountParam_t SipAccountArr[8];         
        SIPRecipientParam_t SipRecipientArr[16];    
	}SIPParam_t;
	/****************************Network Param***************************************/

	/****************************Record Param***************************************/
	typedef struct _rec_general_param_t_
	{
		RS_U8		ChnSwitch;		 
		RS_U8		PreRecSwitch;	 
		
		
		RS_U8		RecStreamMode;	 
		RS_U8		OffLineRecSwitch;	 
	}RecGeneralParam_t;

	typedef struct _rec_color_param_t_
	{
	    RS_U8       Hue;             
	    RS_U8       Bright;          
	    RS_U8       Contrast;        
	    RS_U8       Saturation;      
		RS_U8       Sharpness;	     
		RS_U8		Palette;		 
	}ColorParam_t;

	typedef struct _rec_volume_param_t_
	{
		RS_U8 AudioSwitch;		/*0: close; 1: open */
		RS_U8 Audiotype;         
		RS_U8 AudioBitRate;    
		RS_U8 MicInVolume;	     
		RS_U8 LineOutVolume;     
		RS_U8 SirenVolume;       
		RS_U8 AudioIn;          
	}VolumeParam_t;

	typedef struct _captureparam_{
	    RS_U8 ChnSwitch;				 
	    RS_U8 ManualSwitch;				 
	    RS_U8 StreamType;				 
	    RS_U8 NormalCapInterval;        
	    RS_U8 AlarmCapInterval;		 
	}CaptureParam_t;
	/****************************Record Param***************************************/

	/****************************Stream Param***************************************/
	typedef struct _stream_roi_param_t_
	{
		RS_U8 		RoiIndex;		 
		RS_U8		RoiSwitch;		 
		RS_U8		IsAbsQp;		 
		RS_U8		ROILevel;		 
		RS_U8 		ROIBgFrameRate;  
		Rect_t		Rect;			 
	}RoiParam_t;
	
	typedef struct _stream_main_Param_t_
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
		
		RS_U8       AudioSwitch;     
		RS_U8       Audiotype;      /*0:G711A,1:G711U,2:ADPCM,3:G726_16K,4:G726_24K,5:G726_32K,6:G726_40K*/
		RS_U8       AudioBitRate;    
		RS_U8       ProfileLevel;;   
		RS_U8       govLenght;		
		RS_U8       UseVideoTypePlus;  
		RS_U8		ETRSwitch;		 
		RoiParam_t	RoiParam[8];	 
	}MainStreamParam_t;

	
	typedef struct _stream_sub_Param_t_
	{
		RS_U8		VideoType;		 
		RS_U8		BitrateType;	 
		RS_U8		BitrateMode;	 
		RS_U8		Fps;			/*1~25(PAL), 1~30(NTSC)*/
		RS_U32		CustomBitrate;	 
		RS_U8		Bitrate;		 
		RS_U8		Resolution; 	/*300W/1080P/960P/720P/VGA/QVGA*/
		RS_U8		VideoQuality;	 
		RS_U8		IFrameInterval;  
		
		RS_U8		AudioSwitch;	 
		RS_U8		Audiotype;		/*0:G711A,1:G711U,2:G726,3:ADPCM*/
		RS_U8		AudioBitRate;	 
		RS_U8		ProfileLevel;   
		RS_U8		govLenght;		
		RS_U8		UseVideoTypePlus;  
		RS_U8		VideoSwitch;	 
		RoiParam_t	RoiParam[8];	 
	}SubStreamParam_t;

	typedef struct _stream_mobile_Param_t_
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
		
		RS_U8       AudioSwitch;     
		RS_U8       Audiotype;      /*0:G711A,1:G711U,2:G726,3:ADPCM*/
		RS_U8       AudioBitRate;    
		RS_U8       ProfileLevel;   
		RS_U8       govLenght;		
		RS_U8       UseVideoTypePlus;  
		RoiParam_t	RoiParam[8];	 
	}MobileStreamParam_t;

	typedef struct _cut_area_stream_t_
	{
	    RS_S16 x;			
	    RS_S16 y;			
	    RS_S16 w;			
	    RS_S16 h;			
		RS_S8 areaSwitch;	
	}CutAreaStream_t;
	/****************************Stream Param***************************************/

	/************************************************AlarmParam**********************************************/
	typedef struct _Ptz_Linkage_t_
	{
		BYTE PtzLinkageName;
		BYTE PtzLinkageNum; 
		BYTE PtzLinkageEnable; 
	}PtzLinkage_t;
	typedef struct _alarm_io_param_t_
	{
		RS_U8       IoAlarmSet;          
		RS_U8		AlarmSetting;	     
		RS_U8       AlarmOutTime;        
		RS_U8       RecordDelayTime;     
		RS_S8       AlarmOutManager;	 
		RS_U8       EmailLink;           
		RS_U8       RecordSwitch;        
		RS_U8       RecordLink;          
		RS_U8		FtpUploadSwitch;     
        RS_U8       FtpPicLinkChn;       
		RS_U8		CloudSwitch;         
		RS_U8		PushSwitch;		     
		RS_U8		FtpVdUploadSwitch;   
        RS_U8       FtpVideoLinkChn;     
		RS_U8       LightLinkage;
		RS_U8		FlameDetection;      
		RS_U8       CloudVdSwitch;	     
	}IOParam_t;

	typedef struct _alarm_event_param_t_
	{
		RS_S8		name[128];
		RS_S8		UserName[64];
		RS_S8		password[64];
		RS_S8		addr[32];
		RS_S8		MulticastAddr[32];
		RS_S8		url[64];
		RS_U16		udp_port;
		RS_U16		port;
		RS_U16		keepAliveInterval;
		RS_U8		EventEnable;
		RS_U8		AlarmPrecise;
		RS_U8		Method; //0:GET 1:POST
		RS_U8		udpMethod; //0:Unicast 1:Multicast 2:Broadcast
		RS_U8		pushWay; //0:HTTP 1:UDP 2:THHPS
		//0:motion 1:IO 2:sound 3:FD 4:AD 5:PD 6:PID 7:LCD 8:SOD 9:CC
        //10:CD 11:QD 12:LPD 13:RSD 14:PIR 15:OD 16:Intrusion 17:RegionEntrance 18:RegionExiting 19:FireDetection
        //20:Measure
		RS_U8 		LinkagePushSwitch[21];
	}EventMotionParam_t;

	typedef struct _alarm_motion_param_t_
	{
		RS_U8       MotionSwitch;            
		RS_U8       Sensitivity;             
		RS_S8       RegionSetting[200];      
		RS_U8       AlarmOutTime;            
		RS_U8       RecordDelayTime;         
		RS_S8       AlarmOutManager; 	     
		RS_U8       EmailLink;               
		RS_U8       RecordSwitch;            
		RS_U8       RecordLink;              
		RS_U8		FtpUploadSwitch;         
        RS_U8       FtpPicLinkChn;           
		RS_U8		FtpVdUploadSwitch;       
        RS_U8       FtpVideoLinkChn;         
		RS_U8		CloudSwitch;             
		RS_U8       CloudVdSwitch;	         
		RS_U8		PushSwitch;		         
		RS_U8		OnvifSensitivity;
		RS_U8       SensitivityExNight;      
		RS_U8       LightLinkage;
		//RS_U8       loudAlarmLink;
		RS_U8		SMDswitch;

		RS_U8 		MotionZoneMode;
		RS_U8 		MotionZoneWidth;
		RS_U8	 	MotionZoneHeight;
		RS_U8		MotionZoneMaxRegionNum;
		RS_U32		MotionZoneCoordinates[3][4];//0:X 1:Y 2:W 3:H
		RS_U8		TargetType;			     
		RS_U8		DeterrenceLinkSwitch;    	
		RS_U8		IoSwitch;                
		RS_U8		human_tracking_enable;   
		RS_S8 		MotionRulename[64];
		RS_S8 		AnalyticsModuleName[64];
		PtzLinkage_t ptzLinkageInfo;         
	}MotionParam_t;

	typedef struct _alarm_OD_param_t_
	{
		RS_U8		ODSwitch;		    	 
		RS_U8		Sensitivity;	    	 
		RS_U8		AlarmOutTime;	    	 
		RS_U8		RecordDelayTime;    	 
		RS_S8		AlarmOutManager;    	 
		RS_U8		EmailLink;		    	 
		RS_U8       RecordSwitch;       	 
		RS_U8       RecordLink;         	 
		RS_U8		FtpUploadSwitch;    	 		
        RS_U8       FtpPicLinkChn;			 
        RS_U8		FtpVdUploadSwitch;  	 
        RS_U8       FtpVideoLinkChn;    	 
		RS_U8		CloudSwitch;	    	 
		RS_U8		CloudVdSwitch;	    	 
		RS_U8		PushSwitch; 	    	 
		RS_U8		DeterrenceLinkSwitch;	 
		RS_U8		IoSwitch;				 
		PtzLinkage_t ptzLinkageInfo;         
	}ODParam_t;

	typedef struct _alarm_net_abnormal_param_t_
	{
		RS_S8 netBreakSwitch;		 
		RS_S8 ipPusableSwitch;		 
		RS_S8 netBreakAlarmOut[4];	 
		RS_S8 ipPusableAlarmOut[4];	 
	}NetAbnormalParam_t;

	
	typedef struct _alarm_perimeterLine_Param_t_
	{
	    RS_U8  		ChnSwitch;           
	    RS_U8  		AlarmOutTime;        
	    RS_U8  		RecordDelayTime;     
	    RS_S8 		AlarmOutManager; 	 
		RS_U8       EmailLink;           
		RS_U8       RecordSwitch;        
		RS_U8       RecordLink;          
		RS_U8		FtpUploadSwitch;     
        RS_U8       FtpPicLinkChn;       
		RS_U8		FtpVdUploadSwitch;   
        RS_U8       FtpVideoLinkChn;     
		RS_U8		CloudSwitch;         
		RS_U8       CloudVdSwitch;	     
		

	    RS_U8  		RuleSwitch;          
	    RS_U8  		RuleType;              //2015.12.10
	    RS_U8  		LineTwoWay;           //2015.12.10
		RS_U8 		Scene;				 

		RS_U8		Sensitive;			 
		RS_U8		TargetValidity;		/*       ，  ：1 - 4，         
 
										*/
		RS_U16		MinPixel;			 
		RS_U16		MaxPixel;			 
		RS_U8		IVALines;
		RS_U8		DrawLineEnable;
		RS_U8		CheckPdVd;			/*     ：
 
 
	    								*/
		
	   	Line_t 		RuleLine[32];		 
		RS_U8		DeterrenceLinkSwitch;  
		RS_U8		IoSwitch;       	 
		PtzLinkage_t ptzLinkageInfo;         
	}PerimeterLineParam_t;

	
	typedef struct _alarm_perimeter_Param_t_
	{
	    RS_U8  		ChnSwitch;               
	    RS_U8  		AlarmOutTime;            
	    RS_U8  		RecordDelayTime;         
	    RS_S8 		AlarmOutManager; 	     
		RS_U8       EmailLink;               
		RS_U8       RecordSwitch;            
		RS_U8       RecordLink;              
		RS_U8		FtpUploadSwitch;         
        RS_U8       FtpPicLinkChn;           
		RS_U8		FtpVdUploadSwitch;       
        RS_U8       FtpVideoLinkChn;         
		RS_U8		CloudSwitch;             
		RS_U8       CloudVdSwitch;	         
		

	    RS_U8  		RuleSwitch;              
	    RS_U8  		RuleType;                  //2015.12.10
	    
		RS_U8 		Scene;				     

		RS_U8		Sensitive;			     
		RS_U8		IVALines;
		RS_U8		DrawLineEnable;
		RS_U8		CheckPdVd;			    /*     ：
 
 
	    								    */
		
		Line_t 		RuleLine[32];		     
		RS_U8		DeterrenceLinkSwitch;    
		RS_U8		IoSwitch;                
	    RS_S8		RuleName[MAX_RULES_NUM][64];
	    RS_S8 		AnalyticsModuleName[MAX_RULES_NUM][64];
	}PerimeterParam_t;

	typedef struct _alarm_osc_Param_t_
	{
	    RS_U8  		ChnSwitch;           
	    RS_U8  		AlarmOutTime;        
	    RS_U8  		RecordDelayTime;     
	    RS_S8 		AlarmOutManager;     
		RS_U8       EmailLink;           
		RS_U8       RecordSwitch;        
		RS_U8       RecordLink;          
		RS_U8		FtpUploadSwitch;     
        RS_U8       FtpPicLinkChn;       
		RS_U8		FtpVdUploadSwitch;   
        RS_U8       FtpVideoLinkChn;     
		RS_U8		CloudSwitch;         
		RS_U8       CloudVdSwitch;	     
		

		RS_U8  		RuleSwitch;          
	    RS_U8  		RuleType;             //2015.12.10
	    RS_S8  		RuleRectEnable[4];   
		RS_U8 		Scene;				 

		RS_U8		Sensitive;			 
		RS_U8		IVALines;
		RS_U8		DrawLineEnable;
		
		Line_t 		RuleRect[32];		  // 2015.11.23
		RS_U8		DeterrenceLinkSwitch;  
		RS_U8		IoSwitch;             
		PtzLinkage_t ptzLinkageInfo;         
	}OscParam_t;
	
	typedef struct _alarm_PD_FD_Advanced_Param_t_
	{
	    RS_U8		SnapModel;			/*        FD  ，0-    ，2-    ，4-    ；
												 	  PD  ，0-    ，1-    ，2-    */
	    RS_U8		SnapFrameNum;		 
	    RS_U8		RollRange;			 
	    RS_U8		PitchRange;			 

	    RS_U8		YawRange;			 
	    RS_U8		BlurStage;			 
	    RS_U16		MinPixel;            

	    RS_U8		RuleKind;			 
	    RS_U8 		FaceType;			 
	    RS_U8 		DetectType;         /*     ：PD   ，       
 
 
	    								*/
		RS_U8		newDetecType[MAX_RULES_NUM];	/*	       ，         ,PD  
 
 
														*/
	    RS_U8 		MotionDet;
		RS_U8 		newMotionDet[MAX_RULES_NUM];	 

	    RS_U16		MaxPixel;            
	    RS_U8       isEnableAttribute;   
	    
	}PDFD_Advanced_t;

	typedef struct _alarm_CC_Advanced_Param_t_
	{
	    TimeSet_t stStart;               
	    TimeSet_t stEnd;                 

	    RS_U16    AlarmNum;              
	    RS_U8     CCRuleType;           /*     ：
 
 
	    								*/
	}CC_Advanced_t;
										   
	typedef struct _alarm_PD_FD_CC_Param_t_
	{
	    RS_U8  		ChnSwitch;           
	    RS_U8  		AlarmOutTime;        
	    RS_U8  		RecordDelayTime;     
	    RS_S8 		AlarmOutManager;  	 
		RS_U8       RecordSwitch;        
		RS_U8       RecordLink;          

		RS_U8       EmailLink;           
		RS_U8		FtpUploadSwitch;     
        RS_U8       FtpPicLinkChn;       
		RS_U8		FtpVdUploadSwitch;   
        RS_U8       FtpVideoLinkChn;     
		RS_U8		CloudSwitch;         
		RS_U8       CloudVdSwitch;	     
		RS_U8		PushSwitch;		     

		RS_U8  		RuleSwitch;          
	    RS_U8  		RuleType;            
		RS_U8 		Scene;				 
		RS_U8		Sensitive;			 

		RS_U8		newSensitive[MAX_RULES_NUM];			 
		RS_U8		IVALines;
		RS_U8       RuleTypeAdd;       	 
		RS_U8		DrawLineEnable;		 
		RS_U8		SnapInterval;		 
		RS_U8		FaceEnhance;		/* face mode isp control */
		RS_U8       SmartMosaic;         

		Line_t 		RuleLine[32];		 
		RS_U8		PrivacyAgreement;	   
		RS_U8		DeterrenceLinkSwitch; 
		RS_U8		IoSwitch; 
	    RS_S8		RuleName[MAX_RULES_NUM][64];
	    RS_S8 		AnalyticsModuleName[MAX_RULES_NUM][64];
		PtzLinkage_t ptzLinkageInfo;         
		union
	    {
	        PDFD_Advanced_t pdfd;
	        CC_Advanced_t cc;
	    };
	}PDFDCCParam_t;

	typedef struct _alarm_Multi_Target_Type_Recognition_Param_t_
	{
		RS_U8 ChnSwitch;		  
		RS_U8 AlarmOutTime;		  
		RS_U8 RecordDelayTime;	  
		RS_S8 AlarmOutManager;	  
		RS_U8 RecordSwitch;		  
		RS_U8 RecordLink;		  
		RS_U8 EmailLink;		  
		RS_U8 FtpUploadSwitch;	  
		RS_U8 FtpPicLinkChn;	  
		RS_U8 FtpVdUploadSwitch;  
		RS_U8 FtpVideoLinkChn;	  
		RS_U8 CloudSwitch;		  
		RS_U8 CloudVdSwitch;	  
		RS_U8 PushSwitch;		  

		RS_U8 RuleSwitch;					    
		RS_U8 Scene;						    
		RS_U8 Sensitive;					    
		RS_U8 newSensitive[MAX_RULES_NUM];	    
		RS_U8 DetectType[10];				   
		RS_U8 newDetecType[MAX_RULES_NUM][10];  
		RS_U8 MotionDet;					    
		RS_U8 newMotionDet[MAX_RULES_NUM];	    
		RS_U8 SnapModel;					    
		RS_U8 SnapFrameNum;
		RS_U8 SnapInterval;    
		RS_U16 MinPixel;										    
		RS_U16 MaxPixel;										    
		RS_U8 IVALines;
		RS_U8 DrawLineEnable;		 
		Line_t RuleLine[32];		 
		RS_U8 DeterrenceLinkSwitch;  
		RS_U8 IoSwitch;				 
		RS_S8 RuleName[MAX_RULES_NUM][64];
		RS_S8 AnalyticsModuleName[MAX_RULES_NUM][64];
		PtzLinkage_t ptzLinkageInfo;  
	} MultiTypeRecParam_t;

	typedef struct _alarm_motion_pir_param_t_
	{
		RS_U8		MotionPirSwitch;	     
		RS_U8		Sensitivity;	         
		RS_S8		RegionSetting[200];      
		RS_U8		AlarmOutTime;	         
		RS_U8		RecordDelayTime;         
		RS_S8		AlarmOutManager;	     
		RS_U8		EmailLink;		         
		RS_U8       RecordSwitch;            
		RS_U8       RecordLink;              
		RS_U8		FtpUploadSwitch;	     
        RS_U8       FtpPicLinkChn;           
		RS_U8		CloudSwitch;	         
		RS_U8 		PushSwitch; 	         
		RS_U8		OnvifSensitivity;
		RS_U8		LightLinkage;
		//RS_U8 	  loudAlarmLink;
		RS_U8		FtpVdUploadSwitch;	     
        RS_U8       FtpVideoLinkChn;         
		RS_U8		CloudVdSwitch;		     
		RS_U8		DeterrenceLinkSwitch;    
		RS_U8		IoSwitch;                
	}MotionPirParam_t;

	typedef struct _sound_detection_param_t_
	{
		RS_U8       AudioAlarmSwitch;        
		RS_U8       RiseSwitch;              
		RS_U8 		SoundIntensity;		     
		RS_U8       RiseSensitivity;         
		RS_U8       DeclineSensitivity;      
		RS_U8       DeclineSwitch;           
		RS_U8       AlarmOut;    	         
		RS_U8       AlarmOutTime;            
		RS_U8       RecordSwitch;            
		RS_U8       RecordLink;              
		RS_U8       RecordDelayTime;         
		RS_U8       EmailLink;               
		RS_U8		FtpUploadSwitch;         
        RS_U8       FtpPicLinkChn;           
        RS_U8		FtpVdUploadSwitch;       
        RS_U8       FtpVideoLinkChn;         
		RS_U8       CloudVdSwitch;	         
		RS_U8       AudioInputEnable;        
		RS_U8       AlarmAudioLink;		     
		RS_U8	    TimeSchedule[MAX_CHN_NUM][8][48];	
		RS_U8		CloudSwitch;			 
		RS_S8		AlarmAudioName[32];		 
		RS_U8		DeterrenceLinkSwitch;    
		RS_U8		IoSwitch;                
	}SoundDetectionParam_t;

	typedef struct _alarm_Fire_Detection_Param_t_
	{
		RS_U8  		ChnSwitch;           
		RS_U8       Sensitive;           

		RS_U8  		AlarmOutTime;        
		RS_U8  		RecordDelayTime;     
		RS_U8       RecordSwitch;        
		RS_U8       RecordLink;          
		RS_U8       AlarmOutLinkChn;     
		RS_U8       EmailLink;           
		RS_U8		FtpUploadSwitch;     
        RS_U8       FtpPicLinkChn;       
		RS_U8		CloudSwitch;         
		RS_U8		PushSwitch;		     
		RS_U8		FtpVdUploadSwitch;   
        RS_U8       FtpVideoLinkChn;     
		RS_U8       CloudVdSwitch;	     
		RS_U8		DeterrenceLinkSwitch; 
		RS_U8		IoSwitch;			 
	}FireDetectionParam_t;

	typedef struct _alarm_Measure_Rule_Info_t_
	{
		RS_U8       RuleSwitch;          
		RS_U8       RuleType;            
		RS_U8       AlarmRule;          /*    ：0-"Above Max Temp",1-"Below Max Temp",
													2-"Above Min Temp",3-"Below Min Temp",
													4-"Above Average Temp",
													5-"Below Average Temp",
													6-"Above Temp Diff",
													7-"Below Temp Diff"*/
		RS_U8       DurationTime;        
		RS_S32      Emissivity;          
		
		RS_S32      Distance;            	
		RS_S32      ReflectiveTemp;      

		RS_S8       RuleName[128];       

		RS_S32      AlarmTemp;           
		RS_S32      ToleranceTemp;       

		Point_t 	RulePos[8];          
	}MeasureRuleInfo_t;

	typedef struct _alarm_Measure_Param_t_
	{
		RS_U8       ChnSwitch;                   
		RS_U8       ColorBarSwitch;              
		RS_U8       DisplayTempOnPlace;          
		RS_U8       DisplayMaxTemp;              
		RS_U8       DisplayMinTemp;              
		RS_U8       DisplayAverageTemp;          
		RS_U8       DisplayPos;                  
		RS_U8       SpotMeasurementSwitch;       
		RS_U8       DistanceUnit;                
		RS_U8       TempUnit;                    
        RS_U8       GainMode;                    
		RS_S32      Distance;                    
		RS_S32      ReflectiveTemp;              
		RS_S32      Emissivity;                  
        RS_U8       DisaplyColor;                

		RS_U8       AlarmOutLinkChn;             
		RS_U8  		AlarmOutTime;                
		RS_U8  		RecordDelayTime;             
		RS_U8       RecordSwitch;                
		RS_U8       RecordLink;                  
		RS_U8       EmailLink;                   
		RS_U8		FtpUploadSwitch;             
        RS_U8       FtpPicLinkChn;               
		RS_U8		CloudSwitch;                 
		RS_U8		FtpVdUploadSwitch;           
        RS_U8       FtpVideoLinkChn;             
		RS_U8       CloudVdSwitch;	             
		RS_U8		DeterrenceLinkSwitch;		 
		RS_U8		IoSwitch;					 

		MeasureRuleInfo_t RuleInfo[MAX_MEASUREMENT_RULE_NUM];    
	}MeasureParam_t;

	typedef struct _alarm_heatmap_Param_t_
	{
	    RS_U8  		ChnSwitch;           
		RS_U8  		RuleSwitch;          
	    RS_U32  	RuleType;            

		Line_t 		RuleLine[32];        

	}HeatMapParam_t;

	typedef struct _alarm_intrusion_Param_t_
	{
		RS_U8  		ChnSwitch;               
		RS_U8		CheckPdVd;			    /*     ：
 
 
										    */
		RS_U8		TimeThreshold;		     
		RS_U8		Sensitive;			     
		RS_U8		TargetValidity;		     
		RS_U16		MinPixel;			     
		RS_U16		MaxPixel;			     

		RS_U8  		AlarmOutTime;            
		RS_U8  		RecordDelayTime;         
		RS_S8 		AlarmOutManager;         
		RS_U8       EmailLink;               
		RS_U8       RecordSwitch;            
		RS_U8       RecordLink;              
		RS_U8		FtpUploadSwitch;         
        RS_U8       FtpPicLinkChn;           
		RS_U8		FtpVdUploadSwitch;       
        RS_U8       FtpVideoLinkChn;         
		RS_U8		CloudSwitch;             
		RS_U8       CloudVdSwitch;	         
		RS_U8  		RuleSwitch;              
		RS_U8		IVALines;
		RS_U8		DrawLineEnable;
		Line_t 		RuleLine[32];		     
		RS_U8       DeterrenceLinkSwitch;    
		RS_U8       IoSwitch;                
		PtzLinkage_t ptzLinkageInfo;         
	}IntrusionParam_t;

	typedef struct _alarm_region_entrance_exiting__Param_t_
	{
		RS_U8  		ChnSwitch;           
		RS_U8		CheckPdVd;			/*     ：
 
 
										*/
		RS_U8		Sensitive;			 
		RS_U8		TargetValidity;		 
		RS_U16		MinPixel;			 
		RS_U16		MaxPixel;			 

		RS_U8  		AlarmOutTime;        
		RS_U8  		RecordDelayTime;     
		RS_S8 		AlarmOutManager;     
		RS_U8       EmailLink;           
		RS_U8       RecordSwitch;        
		RS_U8       RecordLink;          
		RS_U8		FtpUploadSwitch;     
        RS_U8       FtpPicLinkChn;       
        RS_U8		FtpVdUploadSwitch;   
        RS_U8       FtpVideoLinkChn;     
		RS_U8		CloudSwitch;         
		RS_U8       CloudVdSwitch;	     
		RS_U8  		RuleSwitch;          
		RS_U8		IVALines;
		RS_U8		DrawLineEnable;

		Line_t 		RuleLine[32];		 
		RS_U8       DeterrenceLinkSwitch; 
		RS_U8       IoSwitch; 
		PtzLinkage_t ptzLinkageInfo;         
	}RegionEnterExitParam_t;

	typedef struct _CombinationAlarm_Param_t
	{
		RS_S8		CustomizedName[64]; 								 
		RS_U8		AlarmSwitch;										 
		RS_U8		AlarmOutTime;										 
		RS_U16		AlarmType[MAX_COMBINEDALARM_OPTION_NUM];			 
		RS_U8		AlarmSource[MAX_COMBINEDALARM_OPTION_NUM];
		RS_U8		ConfigureState[MAX_COMBINEDALARM_OPTION_NUM];       
		RS_U8		AlarmOutManager;
		RS_U8		RecordSwitch;									     	
		RS_U8       RecordLink;                                          
		RS_U8		RecordDelayTime;								     
		RS_U8		EmailLink;											 
		RS_U8		FtpUploadSwitch;									 
        RS_U8       FtpPicLinkChn;                                       
		RS_U8		CloudSwitch;										 
		RS_U8		FtpVdUploadSwitch;									 
        RS_U8       FtpVideoLinkChn;                                     
		RS_U8		CloudVdSwitch;										 
		RS_U8		EventPushSwitch;									 
		RS_U8		StatusFlag;											 
		RS_U8		DeterrenSwitch;										 
	}CombinationAlarm_Param_t;

	typedef struct _AlarmDisarming_Param_t
	{
		RS_U8 			Enable;        
		RS_U8 	        PrivacyMode;	
	    RS_U8 			Siren;         
	    RS_U8 			AlarmLight;    
	    RS_U8 			EnforcerLight; 
	    RS_U8 			AlarmOut;      
	    RS_U8 			Email;   
	    RS_U8 			MobilePush;    
		RS_U8           Alarmoutchannel;
        RS_U8           PrivacyModechannel;
	}AlarmDisarming_Param_t;
	/************************************************AlarmParam**********************************************/

	/***************************************Device Param*********************************************/
	typedef struct _device_memdev_param_t_
	{
		RS_U32		Redundancy; 	    
		RS_U32		OverWritePeriod;    
		
		RS_U8		OverWriteSwitch;    
	}StorageDevParam_t;

	typedef struct _PtzSetting_t_
	{
	     
	    unsigned char Protocol;
	     
	    unsigned char Baudrate;
	     
	    unsigned char DataBit;
	     
	    unsigned char StopBit;
	     
	    unsigned char Check;
	     
	    unsigned char Number;
	    unsigned char EnablePtzCruise;
	    unsigned char reserve;//the byte by use control recovery ptz status and  0xf0 to be Enable//0 --free,1--cruise,2--line,3--pattern;0x0f use // 1~4 number
	}PtzSetting_t;
	
	typedef struct _PtzFocus_t_
	{
	     
	    BYTE FocusMode;
		BYTE reserve[7];
	}PtzFocus_t;

	typedef struct Ptz_Set_t
	{
	    PtzSetting_t UnitPtz[MAX_CHN_NUM];
		PtzFocus_t UnitPtzFocus[MAX_CHN_NUM];
		BYTE ZoomStatus;
		BYTE PanTiltStatus;
		BYTE PresetStatus;
		BYTE MinFocusDistance;
		BYTE reserve[4];
	}Ptz_Set_t;

	typedef struct _presetinfoparam_t_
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
		//RS_U8  isAutoMaintain;			

		RS_S32 s32MaxVerticalPos;		
		RS_S32 s32MaxHorizonPos;
		
		
	}PresetInfoParam_t;

    typedef struct
    {
        
        char HwDecodeEnable; 
        char MountType;      
        char DisplayMode;    
         short HorizontalPos; 
        short VerticalPos;   
    } FishEyeParam_t;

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
	}SirenDataInfo_t;

	typedef struct
	{
		//UINT StructSize;
		BYTE BrightTime;	
		BYTE FloodLightMode;	
		BYTE FloodLightSwitch;	
		BYTE StrobeFrequency;	
		BYTE RegionSetting[200]; 
		
		
		
		BYTE Sensitivity;		 
		BYTE AlarmOutTime;		 
		BYTE RecordDelayTime;	 
		BYTE EmailLink; 		 
		BYTE AlarmOutManager;	 
		BYTE RecordSwitch;		/*Record  switch*/
		
		
		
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
		UINT DeterrenceZoneCoordinates[3][4];		 
		RS_U32 DeterrenceInterval;
	}FloodLightParam_t;

	typedef struct
	{
		RS_S8 Dropboxtoken[2048];	
		RS_S8 DriveName[MAX_CHN_NUM][64];    
		//RS_U8 TimeTrigger;
		RS_U8 AlarmEnable;
		RS_U8 CloudType;	    
		RS_U8 CloudEnable;
		RS_U8 CloudOverWrite;   
		RS_U8 IntervalTime;     
		RS_U8 VideoBKFormat;    
		RS_S8 DropboxRefreshToken[512];
	    RS_S8 AppKey[32];
	    RS_S8 AppSecret[32];
	}NewCloudStorage_t;

	typedef struct _network_UrmetNotification_Param_t_
	{
	    char AlarmType;
		char PostAlarmTime;
		char IntervalTime;
		char AlarmEnable;
		char MessageInfo[80];
	}UrmetNotificationParam_t;
	
	typedef struct _network_URMETHTTP_Param_t_
	{
	     char UrmetNotificationSwitch;
		 char CurAlarmType;
		 RS_U32  UrmetAlarmBitEnable;
		 char UrmetName[32];
		 char UrmetURL[128];
		 char UserName[32];
		 char Password[32];
		 UrmetNotificationParam_t UrmetNotificationAlarmInfo[9];
	}UrmetHttpParam_t;

	typedef struct _Ptz_Schedule_Tasks_t_ {
		BYTE PtzScheduledTasksName;
		BYTE PtzScheduledTasksNum; 
		
	}PtzScheduleTasks_t;

	typedef struct _Ptz_Schedule_Set_t_ {
		
		UINT Recovertime;			
		BYTE CruiseSwhich;      	
	    BYTE RecoverPtzFlag; 		 
		BYTE TourRecoverflag;		 
		BYTE ScheduleTourWayFlag; 	 
		BYTE Interval_time[4];		
		PtzScheduleTasks_t PtzScheduleTasks[8][48];
	}PtzScheduleSet_t;

	typedef struct _networkhddinfo_{
	    RS_U8 Enable;		
	    RS_U8 MountType;	
	    
	    RS_S8 UserName[64];
	    RS_S8 Password[64];
	    RS_S8 MountIP[32];
	    RS_S8 MountDir[96];
	    RS_U32 MountSize;
	}NetworkHddInfo_t;
	
	typedef struct _nasdevices_param_t_
	{
		NetworkHddInfo_t NetHddInfo[8];
	}NASDeviceInfo_t;

	typedef struct _PRIVATE_PTZ_POINT_T_
	{
	    RS_S8 name[64];
		RS_S32 panPos;
		RS_S32 tiltPos;
		RS_U16 zoomPos;			
		RS_U16 focusPos;		
		RS_S8 PresetBusy;       
		RS_U16 digitalZoomPos;	
	} PRIVATE_PTZ_POINT_T;

	typedef struct _PTZ_POINT_T_
	{
	    RS_S8 name[64];
	    RS_S8 token[64];
	    //RS_S8 auto_start;
	    //RS_S8 ptzPresetTourState;
		RS_S32 panPos;
		RS_S32 tiltPos;
		RS_S8 PresetBusy; 
	    //ONVIF_PTZ_SPEED_TYPE speed;
		RS_S32 time_interval; 	    
		RS_U16 zoomPos;			    
		RS_U16 focusPos;		    
		RS_U16 digitalZoomPos;	    

	}PTZ_POINT_T;
	
	typedef struct _PTZ_INFO_S_
	{
		RS_S32 currentCruiseMode;           
		RS_U32 panBeltTimes;				 
		RS_U32 tiltBeltTimes;				 
		RS_U8 flagWatchBreak;				 
		RS_U8 scheduleTasksBreakWatchFlag;	 
		RS_S8 isUsed;                        
		
		RS_U32 lineScanDigitalZoomPos;		 
		RS_U32 ptzLinkageCruiseOpenStatus;   
		PTZ_POINT_T preset_point[256];   	 
	}PTZ_INFO_S;

	typedef struct _customrecordparm_
	{
		RS_S32 LinkAlarmid;					//useid
		RS_S32 CurMaxConfigAudioid;			//config max id
		RS_S32 MaxConfigAudioNum;			//config max id
		RS_S32 MaxSolidAudioNum;			//config max id
		RS_S32 AudioListIndex[8];  // id arry
		RS_S8  AudioName[8][128];

		RS_S32 Playlist[8];
	}CustomRecordParm_t;

	typedef enum _mobile_push_e_
	{
		MOBILEPUSH_NULL_E = 0,
		MOBILEPUSH_MOTION_E,
		MOBILEPUSH_IO_E,
		MOBILEPUSH_PIR_E,
		MOBILEPUSH_SD_E,
		MOBILEPUSH_FD_E,
		MOBILEPUSH_PD_E,
		MOBILEPUSH_LCD_E,
		MOBILEPUSH_SOD_E,
		MOBILEPUSH_CC_E,
		MOBILEPUSH_CD_E,
		MOBILEPUSH_QD_E,
		MOBILEPUSH_RSD_E,
		MOBILEPUSH_LPD_E,
		MOBILEPUSH_VT_E,
		MOBILEPUSH_INTRUSION_E,
		MOBILEPUSH_REGION_EN_E,
		MOBILEPUSH_REGION_EX_E,
		MOBILEPUSH_FIRE_EX_E,
		MOBILEPUSH_MEASURE_EX_E,
		MOBILEPUSH_MTR_E,
		MOBILEPUSH_MAX
	}Moblie_Push_E;

	typedef struct _mobilepush_
	{
		RS_S8 enable;	
		RS_S8 interval;
		RS_U32 subSwitch;
		RS_S8 doNotDisturb;  
	}MobilePush_t;

    typedef struct _doorlock_param_
	{
	    char DoorName[COMM_NAME_LENGTH];            
        unsigned char DurationTime;                 
        unsigned char DisabilityDurationTime;       
        unsigned char TimeoutAlarm;                 
        unsigned char MagneticSensorType;           
        unsigned char ExitButtonType;               
        unsigned char LockStatus;                   

        unsigned char RecognitionInterval;          
        unsigned short AuthenticationInterval;      
        unsigned char FailedAlarmSwitch;            
        unsigned char FailedCounts;                 
        unsigned char TamperDetectSwitch;           

        unsigned char RingType;                     
        unsigned char RingTime;                     
        unsigned char TouchlessCallSwitch;          
        unsigned char LEDType;                      

        unsigned char NFCCardSwitch;                
        unsigned char MifareCardSwitch;             
        unsigned char DesfireCardSwitch;            
        unsigned char FM1208CardSwitch;             
        unsigned char AuthenticationMode;           
	}DoorLockParam_t;
	/***************************************Device Param*********************************************/
	
	/****************************** Live Param****************************/
	typedef struct _live_general_param_t_
	{
		RS_U8		ShowActionSwitch; 
		RS_U8		LiveStreamChoice;  
	}LiveGeneralParam_t;

	typedef struct _Live_OSD_Param_t
    {
        RS_U8       OSDSwitch;       
        RS_U8       OSDType;         
        RS_U8       Alpha;           
        RS_U8       ShowCarNumFlag;  
        RS_U8       ShowGPSFlag;     
        RS_U8       ShowSpeedFlag;   
        RS_U8       OSDInvertSwitch; 
        RS_S8       Content[64];     
        Rect_t      Rect;            
		RS_U8 		OSDEdge;		 
    }OSDParam_t;

	typedef struct _Live_Cover_Param_t_
    {
        RS_U8       CoverEnable;     
        RS_U8       CoverSwitch;     
        RS_U16      posh;
        RS_U16      posv;
        RS_U16      zoom;
        Rect_t      Rect;            
        RS_DOUBLE    BallPosh;
        RS_DOUBLE    BallPosv;
        RS_S32      BallZoom;
        Rect_t      CurrentRect;
		RS_U8 		DisplayFactor;
    }CoverParam_t;

	typedef struct _rec_IntManage_Param_t_
    {
       RS_U32 FunSwitchDisplay; 
       RS_U32 RecordDisplay;    
       RS_U32 EmailDisplay;     
       RS_U32 AlarmOutDisplay;  
       RS_U32 AlramDisplay;     
       RS_U32 InCountDisplay;   
       RS_U32 OutCountDisplay;  
       RS_U8 SceneDisplay;      
    }IntManageParam_t;

	typedef struct _preview_ctrl_t_
    {
        RS_U32 IntCrossSwitch;           
        RS_U8 FloodLightMode;            
        RS_U8 FloodLightValue;           
        RS_U8 AudioAlarmSwitch;          
        RS_U8 FlashLight;                
        RS_U8 FlashFrequency;
        RS_U8 SupplementLightValue;      
        RS_U8 EnforcerLightSwitch;       
        RS_U8 SupplementLightValue2;     
    }PreviewCtrl_t;
	/****************************** Live Param****************************/
	
	/***************************************Expand Param*********************************************/
	typedef struct _alarm_crowdParam_t_
	{
	    RS_U8  		ChnSwitch;           
	    RS_U8  		AlarmOutTime;        
	    RS_U8  		RecordDelayTime;     
	    RS_S8 		AlarmOutManager;     
		RS_U8       EmailLink;           
		RS_U8       RecordSwitch;        
		RS_U8       RecordLink;          
		RS_U8		FtpUploadSwitch;     
        RS_U8       FtpPicLinkChn;       
		RS_U8		FtpVdUploadSwitch;   
        RS_U8       FtpVideoLinkChn;     
		RS_U8		CloudSwitch;         
		RS_U8       CloudVdSwitch;	     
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
		RS_U8		DrawLineEnable;		 
		RS_U8		IoSwitch;			 
		PtzLinkage_t ptzLinkageInfo;     
	}CDQDParam_t;

	typedef struct _alarm_LPD_Param_t_
	{
	    RS_U8  		ChnSwitch;           
		RS_S8 		AlarmOutManager; 	 
	    RS_U8  		AlarmOutTime;        
		RS_U8       RecordSwitch;        
		RS_U8       RecordLink;          
	    RS_U8  		RecordDelayTime;     
		RS_U8       EmailSwitch;         
		RS_U8		FtpPicSwitch;    	 
        RS_U8       FtpPicLinkChn;       
		RS_U8		FtpVdSwitch;  		 
        RS_U8       FtpVideoLinkChn;     
		RS_U8		CloudPicSwitch;      
		RS_U8       CloudVdSwitch;	     
		RS_U8		DeterrenceLinkSwitch; 
		
		RS_U8		SnapInterval;		 
		RS_U8  		RuleSwitch;          
		RS_U8  		SelectMode;          
		RS_U8  		DetectionMode;          
		RS_U8		DrawLineSwitch;		 
		
		RS_U8		LPDEnhance;
		RS_U8		DayEnhanceLevel;
		RS_U8		NightEnhanceLevel;
		Point_t 	RuleLine[32];		 
	    RS_U16		MinPixel;            
	    RS_U8		DetectRange;		 
	    RS_U8 		DetectType;          
	    RS_U16		MaxPixel;            
		RS_U8       IoSwitch;            
		RS_U8       TriggerlineEnable;   
		Line_t 		Triggerline[32];	 
		RS_S8		RuleName[MAX_RULES_NUM][64];
		RS_S8 		AnalyticsModuleName[MAX_RULES_NUM][64];
		PtzLinkage_t ptzLinkageInfo;     
	}LPDParam_t;

	typedef struct _alarm_RSD_Param_t_
	{
	    RS_U8  		ChnSwitch;               
		RS_S8 		AlarmOutManager;         
	    RS_U8  		AlarmOutTime;            
		RS_U8       RecordSwitch;            
		RS_U8       RecordLink;              
	    RS_U8  		RecordDelayTime;         
		RS_U8       EmailSwitch;             
		RS_U8		FtpPicSwitch;    	     
        RS_U8       FtpPicLinkChn;           
		RS_U8		FtpVdSwitch;  		     	
	    RS_U8       FtpVideoLinkChn;         
		RS_U8		CloudPicSwitch;          
		RS_U8       CloudVdSwitch;	         
		RS_U8		DeterrenceLinkSwitch;    
		RS_U8		Sensitive;			     
		RS_U8		DetectType;			     
		RS_U8		IoSwitch;                
		PtzLinkage_t ptzLinkageInfo;    	 
	}RSDParam_t;

	typedef struct _user_login_info_t_
	{
		RS_S8  LoginIPAddr[64];
		RS_S8  Time[16];
	}LoginInfo_t;
	
	typedef struct _user_info_t_
	{
		RS_S8  LoginNum;
		LoginInfo_t LoginInfo[10];  
	}UserInfo_t;

	typedef struct _AI_Func_Schedule_Param_t_
	{
	    RS_U8  		Switch;           
		RS_U8       ThermalSwitch;    
	}AIFuncSchedParam_t;

	typedef struct _Push_Msg_Param_t_
	{
		RS_U32		hddPushSub;		  
	    RS_U8  		hddPush;          
		RS_U8		motionAlarm;
		RS_U8		ioAlarm;
		RS_U8		smartAlarm;
		RS_U8		pirAlarm;
		RS_U8       pushNotification;
		bool  		pushNotificationSwitch;  
	}PushMsgParam_t;

	typedef struct _log_collect_Param_t
	{
		RS_S8 logcollectenable;
		RS_S8 logcollectmode; // 0:NVR 1:SD_Card 2:ftp
		RS_S8 username[64];
		RS_S8 password[64];
		RS_S8 server_address[128];	
	}LogCollectParam_t;
	
	typedef struct _Dome_Track_Param_t_
	{
		RS_U8		u8AutoTrackSwitch;		 
		RS_U8		u8TrackPresetCusPos;	 
		RS_U32		u8TrackingZoomRatio;	 
		RS_U32		u8TrackingDuration;		 
		RS_U8		u8PDTrackSwitch;		 
		
		
	}DomeTrackParam_t;

	typedef struct _Dome_WatchMode_Param_t_
	{
		RS_U8		u8WatchModeTime;		 
		RS_U8		u8WatchModeMode;		 
		RS_U8		u8WatchModeNum;		     
	}DomeWatchModeParam_t;

	typedef struct _Dome_Tour_Param_t_
	{
		RS_U8		u8Trace[4][32];                  
		RS_U8		u8TraceInterval;                 
		RS_U8		u8TraceState;                    
		RS_U8		u8TracePointInterval[4][32];      
		RS_U8		u8TraceSpeed[4][32];             
	}DomeTourParam_t;

	typedef struct _Dome_LineScan_Param_t_
	{
		RS_U8		u8lineScanArea;		 
		RS_U8		u8lineScanSpeed;	 
	}DomeLineScanParam_t;

	typedef struct _Dome_PatternScan_Param_t_
	{
		RS_U8		u8PatternTrack[4];	 
		RS_U8		u8PatternState;		 
	}DomePatternScanParam_t;

	typedef struct _Dome_Ptz_Pan_Tilt_Param_t
	{
		RS_S32		s32IsSetPos;
		RS_S32		s32SavePanStep;		 
		RS_S32		s32SaveTiltStep;	 
	}DomePtzPanTiltParam_t;

	typedef struct _Dome_Point_Param_t
	{
		RS_U32		u32PointTimesNum;  

	}DomePointParam_t;
	
	typedef struct _Dome_Private_Param_t
	{
		/*
		1 - 20 3d    
		21 - 50    (21 -24 fd) (25 -28 pd) (29 - 32 pid) (33 - 36 lcd) ..
		*/
		PRIVATE_PTZ_POINT_T stPrivate_point[255]; 

	}DomePrivateParam_t;

	typedef struct _Dome_Intelligent_Param_t
	{	
		RS_U8		u8CurIntProcZone;   
		Point_t 	RuleLine[32];		 
		RS_DOUBLE    BallPosh[4];
        RS_DOUBLE    BallPosv[4];
        RS_S32       BallZoom[4];
	}DomeIntelligentParam_t;

	typedef struct _Dome_Ptz_Param_t_
	{
		DomeTrackParam_t stDomeTrackParam;
		DomeWatchModeParam_t stDomeWatchModeParam;
		DomeTourParam_t stDomeTourParam;
		DomeLineScanParam_t stDomeLineScanParam;
		DomePatternScanParam_t stDomePatternScanParam;
		DomePtzPanTiltParam_t stDomePtzPanTiltParam;
		DomePointParam_t stDomePointParam;
		DomePrivateParam_t stDomePrivateParam;
		DomeIntelligentParam_t stDomeIntelligentParam;
	}DomeParam_t;

	typedef struct _Deterrence_Param_t_
	{
		RS_S32		FloodLightLinkSwitch;		 
		RS_S32		WarningLightLinkSwitch;		 
		RS_S32		SirenLinkSwitch;			 
	}DeterrenceParam_t;

	typedef struct _RecoverPwd_Param_t_
	{
		RS_U8 _useAnswer;		 
		RS_U8 _useEmail;		 
		RS_U8 _useCertificate;	 
		RS_U8 _useSuperPwd;		 
		RS_U8 _question[3];     /*	[1,2,3]	*/
		RS_S8 _answer[3][256];	/*	["","",""]	*/
		RS_S8 _email[64];
		RS_S8 _emailCode[32];	 
		RS_S8 _certificate[32];	 
		RS_U8 _salt[32];		 
		
	}RecoverPwd_Param_t;

	typedef struct _Aifaceatd_Param_t
	{          
		RS_U8  	ChnSwitch;    		 
		RS_U8 	Enable;				 
		RS_U8 	SendMode;			
		RS_U8 	SendWkOrDay;		
		RS_U8 	WorkDay;			
		RS_U32 	GroupId;			//grops max 16
		RS_S8 	SendTime[64];		//send time "%02d:%02d:%02d"
		RS_S8 	OnDutyTime[64];		//begin time "%02d:%02d:%02d"
		RS_S8 	OffDutyTime[64];	//end time "%02d:%02d:%02d"
	}Aifaceatd_Param_t;

	typedef struct _FaceAttribute_Param_t
	{
		RS_U8 AlarmType;		 
		RS_U8 AlarmOutManager;   
		RS_U8 AlarmOutTime;		 
		RS_U8 RecordSwitch;      
		RS_U8 RecordLink;        
		RS_U8 RecordDelayTime;	 
		RS_U8 EmailSwitch;		 
		
		RS_U8 FtpPicSwitch;		 
        RS_U8 FtpPicLinkChn;     
		RS_U8 FtpVdSwitch;		 
        RS_U8 FtpVideoLinkChn;   
		RS_U8 CloudPicSwitch;	 
		RS_U8 CloudVdSwitch;	 
	}FaceAttribute_Param_t;

    typedef struct logblock_head_t_
    {
	    RS_S32 blockCount;           
	    RS_S32 blockSize;            
	    RS_S32 blockCurrent;         
	    RS_S32 preBlkDescSize;       
        RS_S32 blockCapacity;        
        RS_S32 blockFlag[LOG_BLOCK_NUM];            
	    RS_U8  reserve[172];
    }LogBlockHead_t;                    

    
	/***************************************Expand Param*********************************************/

	 
	typedef struct _rsp2p_enc_param_
	{
	    RS_U8	rsIotPrivateKey[128];
		RS_U8	rsIotCert[128];
		RS_U32	RSIotPrivateKeySize;
		RS_U32	RSIotCertSize;
		RS_U8	reserve[760];
	}Rsp2pEncParam_t;
	COMPILEVERIFY(sizeof(Rsp2pEncParam_t));
	
	typedef struct _rsp2p_iot_param_
	{
		RS_U8 key[GCM_KEY_LEN];
		union
		{
			Rsp2pEncParam_t param;
			RS_U8 databuf[2048];
		};
	}Rsp2pIotParam_t;
	COMPILEVERIFY(sizeof(Rsp2pIotParam_t));
	
	 
	typedef struct _rsp2p_flash_param_
	{
		P2PParam_t P2PParamSet;
		Rsp2pIotParam_t Rsp2pIotParamSet;
	}
	Rsp2pFlashParam_t;
	COMPILEVERIFY(sizeof(Rsp2pFlashParam_t));
	 
	
	typedef struct _baby_mode_param_
	{
		RS_U8 swtich;					 
		RS_U8 infraredLedBp;			 
		RS_U8 imageSettingBp; 		 
		RS_U8 ledStatusSwitchBp; 	 
		RS_U8 mdEnableBp; 			 
		RS_U8 smdEnableBp;			 
		RS_U8 mdRecBp;				 
		RS_U8 alarmLightSwitchBp;	 
										 
		RS_U8 sirenSwitchBp;			 
		RS_U8 alarmEnforcerSwitchBp;  
		RS_U8 sounddetectionEnableBp;  
		RS_U8 sounddetectionFuncBp;	 
									
		RS_U8 sounddetectionRecBp;	 
		RS_U8 audioInputSwitchBp;	 
		RS_U8 reserved[2];
	}BabyModeParam_t;
	COMPILEVERIFY(sizeof(BabyModeParam_t));
	
	
	typedef struct _led_status_param_
	{
		RS_U8 LedStatusSwitch;					 
		RS_U8 reserved[7];
	}LedStatusParam_t;
	COMPILEVERIFY(sizeof(LedStatusParam_t));

	typedef struct _keep_watch_info_
	{
		unsigned char enable;		 
		unsigned char reserved[7];
		int horizontal_pos; 		 
		int vertical_pos;			 
	}KeepWatchInfo_t;
	COMPILEVERIFY(sizeof(KeepWatchInfo_t));

	typedef struct _PTZ_param_
	{
		int HorizontalPos; 	 
		int VerticalPos;		 
		KeepWatchInfo_t KeepWatchInfo[MAX_PTZ_KEEPWATCH_NUM];	
	}PTZConsumerParam_t;
	COMPILEVERIFY(sizeof(PTZConsumerParam_t));
}
#endif
