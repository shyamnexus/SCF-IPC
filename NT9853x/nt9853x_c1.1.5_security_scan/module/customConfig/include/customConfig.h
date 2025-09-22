/*************************************************************
 *   File name:customConfig.h
 *   Author:
 *   Date:
 *   Description:
 *************************************************************/

#ifndef __CUSTOMCONFIG_H__
#define __CUSTOMCONFIG_H__
#include "commontype.h"
#include <map>

typedef struct _Custom_Def_Param_t_
{	
	RS_S8   ReadOnlyparam_t_CustomType[32];              
	
	RS_U8 	CameraParam_t_WdrMode;              		 
	RS_U8  	CameraParam_t_FlickerCtrl;               
	RS_U8  	CameraParam_t_GainControlMode;		    
	RS_U8  	CameraParam_t_ShutterMode;			    
	RS_U8  	CameraParam_t_ShutterSpeed;              
	RS_U8  	CameraParam_t_DefogMode;              
	RS_U8  	AudioParam_t_LineOutVolume; 
	RS_U8  	AudioParam_t_MicInVolume; 
	RS_U8   AudioParam_t_Audiotype;               
	RS_U8  	CloudStorageParam_t_CloudSwitch;          
	RS_U8  	CloudStorageParam_t_CloudType;

	RS_U8	ColorParam_t_Hue;			 
	RS_U8	ColorParam_t_Bright; 		 
	RS_U8	ColorParam_t_Contrast;		 
	RS_U8	ColorParam_t_Saturation; 	 
	RS_U8	ColorParam_t_Sharpness;		 
	RS_U8	ColorParam_t_Palette;		 

	RS_SLONG	DstParam_t_StartSecond;      
	RS_SLONG    DstParam_t_EndSecond;        
    RS_U8       DstParam_t_StartHour[4];     
    RS_U8       DstParam_t_EndHour[4];       
    RS_U8       DstParam_t_StartDate[4];     
    RS_U8       DstParam_t_EndDate[4];       
    RS_U8       DstParam_t_StartMonth;           
    RS_U8       DstParam_t_EndMonth;         
    RS_U8       DstParam_t_StartWeek;        
    RS_U8       DstParam_t_EndWeek;          
	RS_U8       DstParam_t_StartWeekDay;     
	RS_U8       DstParam_t_EndWeekDay;       
    RS_U8       DstParam_t_DstSwitch;        
    RS_U8       DstParam_t_DstMode;          
	RS_U8		DstParam_t_HaveDstTime;      
    RS_U8       DstParam_t_OffSet;           

	RS_S8  	DdnsParam_t_ServerAddr;        
	RS_U8  	Func_Shield_H265;                        
		
	RS_U8  	MotionParam_t_MotionSwitch;              
	RS_U8  	MotionParam_t_Sensitivity;
	RS_U8  	MotionParam_t_RegionSetting;
	RS_U8   MotionParam_t_EmailLink;          
	RS_U8 	MotionParam_t_SensitivityEXNight;
	
	RS_U8  	MainStreamParam_t_Fps;					/*1~25(PAL), 1~30(NTSC)*/
	RS_U8  	MainStreamParam_t_VideoType;              
	RS_U8  	MainStreamParam_t_BitrateType;           
	RS_U8 	MainStreamParam_t_Bitrate;
	RS_U32  MainStreamParam_t_CustomBitrate;   
	RS_U8   MainStreamParam_t_ProfileLevel;
	RS_U8   MainStreamParam_t_VideoQuality;    
	RS_U8 	MainStreamParam_t_IFrameInterval;  
	RS_U8   MainStreamParam_t_Resolution;     /*300W/1080P/960P/720P/VGA/QVGA, Set by ImgRes_E*/
	RS_U8   MainStreamParam_t_AudioSwitch;     	
	RS_U8 	MainStreamParam_t_BitrateMode;		 

	RS_U8  	AlarmStreamParam_t_Fps;					/*1~25(PAL), 1~30(NTSC)*/
	RS_U8  	AlarmStreamParam_t_VideoType;              
	RS_U8  	AlarmStreamParam_t_BitrateType;           
	RS_U8 	AlarmStreamParam_t_Bitrate;
	RS_U32  AlarmStreamParam_t_CustomBitrate;   
	RS_U8   AlarmStreamParam_t_ProfileLevel;
	RS_U8   AlarmStreamParam_t_VideoQuality;    
	RS_U8 	AlarmStreamParam_t_IFrameInterval;  
	RS_U8   AlarmStreamParam_t_Resolution;     /*300W/1080P/960P/720P/VGA/QVGA, Set by ImgRes_E*/
	RS_U8   AlarmStreamParam_t_AudioSwitch;     	
	
	RS_U8  	MobileStreamParam_t_Resolution;          
	RS_U8  	MobileStreamParam_t_Fps;
	RS_U8  	MobileStreamParam_t_VideoType;
	RS_U8  	MobileStreamParam_t_VideoSwtich;
	RS_U8  	MobileStreamParam_t_BitrateType;
	RS_U8 	MobileStreamParam_t_Bitrate;
	RS_U8 	MobileStreamParam_t_ProfileLevel;
	RS_U8 	MobileStreamParam_t_IFrameInterval;
	RS_U32  MobileStreamParam_t_CustomBitrate;   
	RS_U8   MobileStreamParam_t_VideoQuality;    
	RS_U8   MobileStreamParam_t_AudioSwitch;     	
	RS_U8 	MobileStreamParam_t_BitrateMode;

	RS_U8  	SubStreamParam_t_Resolution;
	RS_U8  	SubStreamParam_t_Fps;	/*1~25(PAL), 1~30(NTSC)*/
	RS_U8  	SubStreamParam_t_VideoType;
	RS_U8  	SubStreamParam_t_BitrateType; 
	RS_U8 	SubStreamParam_t_Bitrate;
	RS_U8 	SubStreamParam_t_ProfileLevel;
	RS_U8	SubStreamParam_t_IFrameInterval;
	RS_U32  SubStreamParam_t_CustomBitrate;   
	RS_U8   SubStreamParam_t_VideoQuality;    
	RS_U8   SubStreamParam_t_AudioSwitch;     	
	
	RS_U8  	SysGeneralParam_t_VideoFormat;                
	RS_U8  	SysGeneralParam_t_DateMode;               
	RS_U8  	SysGeneralParam_t_TimeMode;               
	RS_U8  	SysGeneralParam_t_P2PSwitch;			 
	RS_U8	SysGeneralParam_t_AutoMaintainSwitch;	 
	
	RS_U8  	OSDParam_t_OSDSwitch;                    
	RS_U8	OSDParam_t_OSDTimeSwitch;
	RS_S8  	OSDParam_t_Content[64];

	RS_U8   ODParam_t_ODSwitch;           
	
	RS_U8   NetGeneralParam_t_NetworkMode;
	RS_U16  NetGeneralParam_t_ClientPort;
	RS_U8  	NetGeneralParam_t_IPAddr[4];
	RS_U8  	NetGeneralParam_t_Netmask[4];
	RS_U8  	NetGeneralParam_t_Gateway[4];
	RS_U8   NetGeneralParam_t_DNS1[4];
	RS_U8   NetGeneralParam_t_DNS2[4];
	RS_U8  	NetGeneralParam_t_UPNP;					 

	RS_U8 	NtpParam_t_Switch;        
	RS_U8   NtpParam_t_Server;        
	RS_U8  	NtpParam_t_Port;          
	RS_U16  NtpParam_t_SyncPeriod;    
	RS_U8   NtpParam_t_TimeZone;      

	RS_S8  	UserParam_t_UserName[32];                
	RS_S8  	UserParam_t_Password[32];                
	RS_S8	UserParam_t_FirstLogin;
	RS_S8	UserParam_t_SuperPwd;   
	RS_U8   IOParam_t_IoAlarmSet; 
	RS_S32  PreviewCtrl_t_IntCrossSwitch; 
    RS_U64  FactoryConfigMask;               
}CustomDefParam_t;

class CustomConfig
{
	typedef std::map<CustomDefParam_E, unsigned int> CustomPmMap;
public:
	static CustomConfig* Instance() { static CustomConfig s_obj; return &s_obj; }

	RS_VOID setCustom(RS_U32 custom) { m_u32Custom = custom; }
	RS_VOID setLanguage(RS_U32 curLang, RS_U32 langMask, RS_U32 langMaskEx) { m_u32CurLanguage = curLang; m_u32LanguageMask = langMask; m_u32LanguageMaskExtend = langMaskEx; }
	const CustomDefParam_t* getCustomDefParam() { return m_pstCustomDefparam; }

	RS_VOID parseCustomConfig();
	bool chkCustomparamMap(const CustomDefParam_E in);
	#if 0
	RS_VOID modifyDefaultParam(const RS_U32 ParamType, RS_VOID* pRsIpcParam);
	RS_VOID modifyCheckParameter(const RS_U32 type, RS_VOID* pParam, RS_BOOL bModify,RS_VOID * pRsIpcParam);
	#endif
public:
    CustomConfig();
    ~CustomConfig();

private:
	RS_U32  m_u32Custom;			  
	RS_U32  m_u32CurLanguage;        
	RS_U32  m_u32LanguageMask;       
	RS_U32  m_u32LanguageMaskExtend; 	  
    bool    m_isParsed;

	CustomDefParam_t* m_pstCustomDefparam; 
	
	CustomPmMap _CustomPmMap;
};

#endif

