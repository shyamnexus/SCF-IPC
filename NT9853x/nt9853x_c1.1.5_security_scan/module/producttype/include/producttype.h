/*************************************************************
 *   File name:producttype.h
 *   Author:
 *   Date:
 *   Description:
 *************************************************************/

#ifndef __PRODUCTTYPE_H__
#define __PRODUCTTYPE_H__
#include "commondef.h"

typedef struct _Product_Type_Param_t_
{
	RS_S32  chipType;                        
	RS_S32  sensorType[MAX_CHN_NUM];         
	RS_U8 	AudioFlag;			             
	RS_U8 	GlobalFunction;		             
	RS_U8 	AutoFocusFlag;		             
	RS_U8 	WDRFlag;			             
	RS_U8 	AFLensType; 		             
	RS_U8 	FishEye;			             
	RS_U8 	BOX485Flag;			             
	RS_U8 	AutoSensorCfg;                   
	RS_S8   SensorType[MAX_CHN_NUM][32];     
	RS_S8	ChipType[32];                    
	RS_U8   SensorIDConfirm;                 
    RS_S8   ThermalLensFocus[32];            
}ProductTypeParam_t;

 
typedef struct _Funcs_From_Param_t_
{
	RS_U32          LanguageMask;       
	RS_U32          CurLanguage;        
	RS_U32          IECustomer;         
	RS_S8           LogoVersion[24];    
	RS_S8           AppVersion[24];     
	RS_S8           IEVersion[24];      
	RS_S8           UpgradePrefix[24];  
	RS_BOOL         RecToFileEnable;    
	RS_BOOL         ReFactoryEnable;    
	RS_BOOL         WifiEnable;         
	RS_BOOL         FtpEnable;          
	RS_BOOL         RtspEnable;         
	RS_BOOL         OnvifEnable;        
	RS_BOOL         EmailEnable;        
	RS_BOOL         DdnsEnable;         
	RS_BOOL         UpnpEnable;         
	RS_BOOL         PlatformEnable;     
	RS_BOOL         DstEnable;          
	RS_BOOL			NtpEnable;		    
	RS_BOOL         DualTalkEnable;     
	RS_BOOL			IRCutEnable;        
	RS_BOOL			NetAdjustEnable;    
	RS_BOOL			FtpUpgradeEnable;   
	RS_BOOL         LogEnable;          
	RS_BOOL			AutoFocusEnable;    
	RS_BOOL			IPV6Enable;   	    
	RS_BOOL			NTSCFormat;   	    
	RS_S32          P2pType;            
	RS_S32			PushType;		    
	RS_BOOL 	    WorkModeEnalbe;     
	RS_BOOL			IRISEnable;			 
	RS_BOOL			KeyBoardEnable;		 
	RS_BOOL			JPEGEnable;   	 	 
	RS_BOOL			AreaEncodeEnable;	 
	RS_BOOL			UseRes2M;			 
	RS_U32          LanguageMaskExtend;       
	RS_BOOL			UseParamControl;	 
	RS_BOOL         UseElectricityPlateform;  
	RS_U8  			Func_Shield_H265;                        
	RS_BOOL         FishEyeEnable;       
	RS_BOOL         IPC4KEnable;         
	RS_BOOL         DoubleEyeEnable;     
	RS_BOOL			FishEyeResolutionEnable; 
	RS_BOOL 		AudioShowFlag; 
	RS_U8			u8IOAlarmInNum;				 
	RS_U8			u8IOAlarmOutNum;			 
	RS_BOOL         VirtualIFrameEnable;   
	RS_BOOL         MicInEnable;
	RS_BOOL			Box485Enable;	 
	RS_BOOL			SimulateMjpegEnable;		 
	RS_BOOL			IRCutOrder;			 
	RS_BOOL         BackwardMirror;     
	RS_BOOL			ZoomFocusEnable; 
	RS_BOOL			c32UserNameFlag; 
	RS_BOOL			c32PasswordFlag; 
	RS_BOOL			IsNewAFDriverFlag;			/*0:old,1:new*/
	RS_BOOL			NewBallEnable; /*0:old,1:new*/
	RS_BOOL 		WhiteBlackPointEnable; /*0:OFF,1:ON*/
	RS_BOOL         PirEnable;
	RS_BOOL			MotionSearchFlag;
	RS_BOOL			HkProtocolEnable;
	RS_BOOL			AGCSliderEnable;		 
	RS_BOOL			FTPVideoEnable;
	RS_BOOL			IntCrossEnable;	 
	RS_BOOL			AlarmStreamEnable;
	RS_BOOL         IPEYEEnable; 
	RS_BOOL			HkFocusMode;	 
	RS_BOOL			PTZRecoverEnable; 
	RS_BOOL			HkFocusModelSolution; 
	RS_U8 		    FloodLightFlag; 
	RS_BOOL 		AudioAlarmFlag; 
	RS_BOOL  		Ipc98CServerEnable;
	RS_BOOL         BlackWhiteColorEnable; 
	RS_BOOL         IRlightEnable;      
	RS_BOOL			SnmpEnable;		    
	RS_BOOL			HttpsEnable;	    
	RS_BOOL         IRlightTime;        
	RS_BOOL			DropBoxEnable;
	RS_BOOL			HidenGPIOAuto;
	RS_BOOL			IsChipZoomEnable;		 
	RS_BOOL			DLFdFlag;           
	RS_BOOL			IOtriggerEnable;			
	RS_BOOL			CountCCToFlash;				
	RS_BOOL         BoxBoltIpcFlag;  
	RS_BOOL			MotionHalfBlock;			//motion block short half
	RS_BOOL         UrmetHttpEnable;       
	RS_BOOL         HttpSnapCurRes;       
	RS_BOOL			IntelligentPlusPIR;		 
	RS_BOOL			SpecoEnable;
	RS_BOOL         OneIRCutGpio;                     
	RS_BOOL         IPFilterFlag;     
	RS_BOOL			SoundDetectionEnable;  
	RS_BOOL			WaterMarkEnable;	 
	RS_BOOL			BLCSliderEnable;
	RS_BOOL			KsaiIntelligentEnable;	 
	RS_BOOL         HLCEnable;  
	RS_BOOL         OpenVpnEnable; 
	RS_BOOL 		DFRestoreMaxFlag;
	RS_BOOL			SupportImageSearch;		/* support ie search image from ipc sd card */
	RS_BOOL			NasEnable;	 
	RS_BOOL         WirelessEnable;
	RS_BOOL			CheckPasswordChanging;	
	RS_BOOL			LilinEnable;
	RS_BOOL			SupportUPnPDiscover;
	RS_BOOL         MulticastEnable;  
	RS_BOOL			SupportHttpMjpeg;
	RS_BOOL			SMDFloodLightFlag;		 
	RS_BOOL			AntiFlicker;
	RS_BOOL			SupportLarga;
	RS_BOOL 		HanwhaHomeCamraPTZEnable;
	RS_BOOL 		PrivacyModeEnable;
	RS_BOOL 		AlarmAudioEnable;
	RS_BOOL 		RtlWifiDeviceEuORFuFlag;
	RS_U8 			LEDType;                 
	RS_U8 			LED1ControlType;        /*  %%SupportOrderPwmNum == RS_FALSE
 
	                                         *  %%SupportOrderPwmNum == RS_TRUE
 
 
	                                         **/
	RS_U8			LED2ControlType;        /*  %%SupportOrderPwmNum == RS_FALSE
 
	                                         *  %%SupportOrderPwmNum == RS_TRUE
 
 
	                                         **/
	RS_U8  			WarmLightEnable;         
	RS_U8  			WarmLightControlType;   /*  %%SupportOrderPwmNum == RS_FALSE
 
	                                         *  %%SupportOrderPwmNum == RS_TRUE
 
 
	                                         **/
	RS_U8  			EnforcerLightEnable;      
    RS_U8           LensType;           
    RS_BOOL         SupportAacEncoder;  
    RS_BOOL         SupportOrderPwmNum;  
	RS_U8  			WhiteLightControlType;   /*  %%SupportOrderPwmNum == RS_FALSE
 
	                                         *  %%SupportOrderPwmNum == RS_TRUE
 
 
	                                         **/
    RS_BOOL         SupportAIv2Analisys;    
	RS_BOOL         SupportAnswer; 		 
	RS_BOOL         SupportEmail; 		 
	RS_BOOL         SupportCertificate;	 
	RS_BOOL         SupportSpuerPwd;	 
	RS_BOOL			SC338GFlag;			 
	RS_BOOL			SupportPIRIS;		 
	RS_BOOL			SupportFullColorMode;	 
	RS_U8           ApertureType;        
	RS_BOOL			IsNeedFlip;			 
	RS_BOOL			SupportHDPROFlickerCtrl; 
	RS_BOOL			SupportSirenAudioType;   
	RS_BOOL			SupportNewAIDetectType;	 
	RS_BOOL			SupportRSD;			     
	RS_BOOL			SupportRSFocus;  		 
	RS_BOOL			SupportNoMcuDome;  		 
	RS_BOOL			SupportAIFuncSchedule;   
	RS_BOOL         SupportAdcPhotosensoFlag;  
	RS_BOOL         IsRsDomeProduct; 			 
	RS_BOOL         IsMcuIRlight;     			 
	RS_S32			S32rsFocusLens; 			/* RS_FOCUS_LEN_E */
	RS_S32			S32rsDomeDimensionsSize; 	/* DOME_DIMENSIONS_E */
	RS_BOOL			SupportDefogFan;  		 
	RS_BOOL			SupportMcuDome;  		 
	RS_U8  			WarmLightControlType2;   /*  %%SupportOrderPwmNum == RS_FALSE
 
	                                         *  %%SupportOrderPwmNum == RS_TRUE
 
 
	                                         **/	
	RS_U8  			RedBlueLightEnable;      	    
	RS_U8           MicAndLineEnable;         
	RS_BOOL         SupportDigitalAntiShake;         
	RS_BOOL			SwCDSProtectFlag;  		 
	RS_U8			SupportInprivateMode;        

	RS_S8 			cloud_device_customer[COMM_NAME_LENGTH];    
    RS_S8 			cloud_server_domain[COMM_NAME_LENGTH];      
    RS_S8 			product_code[COMM_NAME_LENGTH];      
	RS_S8 			cloud_ota_dirname[COMM_NAME_LENGTH];		 
    RS_U32          CGJFlag;         
	RS_U8 			LedStatuMode;            					/*        ：@0：   
                                                                        1：           (   )
                                                                        2：       ，       
                                                                        3：       ，       (   )
                                                                        4：            (   ) */
    RS_BOOL			SupportBabyMode;  		 
    RS_BOOL			SupportLullaby;  		 
    RS_BOOL			SupportPTZ;  			 
	RS_BOOL         SupportPTZLinkage;       
	RS_BOOL         SupportTracking;      	 
	RS_BOOL			SupportWifiOn56x;		 
	RS_BOOL			SupportRoi;				 
    RS_BOOL         DoorBellFlag;        	 
}FuncsFromProductType_t;

typedef enum
{
	PRT_COMP,		// A
	PRT_MAIN,		// B
	PRT_SPEC,		// C
	PRT_LENS,		// D
	PRT_FUNC,		// E
	PRT_CUSTOM,		// F
	PRT_BUTTON
}ProductType_E;

class ProductType
{
public:
	static ProductType* Instance() { static ProductType s_obj; return &s_obj; }

	RS_S8 ParseProductType(const RS_S8 *pProductType);
	RS_BOOL ParseHardwareFunctionParam(const RS_VOID* pFunctionParam);
    RS_BOOL GetSensorAndChipInfo(RS_S8 *pSensorType, RS_S8 *pChipType, RS_U8 u8SensorId = 0);

	const ProductTypeParam_t* GetProductTypeInfo() { return m_pstProductTypeParam; }
	const FuncsFromProductType_t* GetFuncsFormProductType() { return m_pstFuncsFromProductType; }

public:
	ProductType();
    ~ProductType();

private:
     
	RS_BOOL ParseAudioFlag(const RS_S8 *pStr);
	RS_BOOL ParseGlobalFunction(const RS_S8 *pStr);
	RS_BOOL ParseAutoFocusFlag(const RS_S8 *pStr);
	RS_BOOL ParseWDRFlag(const RS_S8 *pStr);
	RS_BOOL ParsePIRFlag(const RS_S8 *pStr);
	RS_BOOL ParseBackwardMirrorFlag(const RS_S8 *pStr);
	RS_BOOL ParseFullColorFunc(const RS_S8 *pStr_SPEC, const RS_S8 *pStr_LENS);
	RS_BOOL ParseFlootLightFlag(ProductType_E eType, const RS_S8 *pStr);
	RS_BOOL ParseWirelessFlag(const RS_S8 *pStr);
	RS_BOOL ParseZoomFocusFlag(const RS_S8 *pStr);
	RS_BOOL ParseSDCardFlag(const RS_S8 *pStr);
	RS_BOOL ParseAFLensType(const RS_S8 *pMainStr, const RS_S8 *pSubStr);
#ifdef _SUPPORT_THERMAL_
    RS_BOOL ParseThermalLensFocus(const RS_S8 * pStr);
#endif
	RS_BOOL ParseBOX485Flag(const RS_S8 *pStr);
	RS_BOOL ParseSensorAndChip(const RS_S8 *pStr);
	RS_BOOL ParseChipZoomFlag(const RS_S8 *pStr);
	RS_BOOL ParseBoxBulletFlag(const RS_S8 *pMainStr, const RS_S8 *pSubStr);
	RS_BOOL ParseApertureType(const RS_S8 *pStr_SPEC, const RS_S8 *pStr_LENS);
	RS_BOOL ParseCGJFlag(const RS_S8 *pMainStr, const RS_S8 *pSubStr);
    RS_BOOL ParseDoorBellFlag(const RS_S8 *pStr);

     
	RS_BOOL ParseLensFunc(const RS_U8 DFFunc, const RS_U8 LenFactoryFunc, const RS_U8 LenTypeFunc);
	RS_BOOL ParseLEDFunc(const RS_U8 LEDFunc, const RS_U8 LED1TypeFunc, const RS_U8 LED2TypeFunc);
	RS_BOOL ParseWhiteLightFunc(const RS_U8 WhiteLightFunc, const RS_U8 WhiteLightTypeFunc);
	RS_BOOL ParseEnforcerLightFunc(const RS_U8 EnforcerLightFunc, const RS_U8 EnforcerLightMode);
	RS_BOOL ParseSDCardFunc(const RS_U8 SDCardFunc);
	RS_BOOL ParseReSetButtonFunc(const RS_U8 ReSetButtonFunc);
	RS_BOOL ParseRockerFuncFunc(const RS_U8 RockerFunc);
	RS_BOOL ParsePirFuncFunc(const RS_U8 PirFunc);
	RS_BOOL ParseIRCutFuncFunc(const RS_U8 IRCutFunc);
	RS_BOOL ParseIRISFuncFunc(const RS_U8 IRISFunc);
	RS_BOOL ParseBox415FuncFunc(const RS_U8 Box485Func);
	RS_BOOL ParseAFFuncFunc(const RS_U8 AFFunc);
	RS_BOOL ParseDFFuncFunc(const RS_U8 DFFunc);
	RS_BOOL ParsePhotoSensoFunc(const RS_U8 PhotosensoFunc);
	RS_BOOL ParseAudioInFunc(const RS_U8 AudioInFunc);
	RS_BOOL ParseAudioOutFunc(const RS_U8 AudioOutFunc);
	RS_BOOL ParseIOAlarmInFunc(const RS_U8 IOAlarmInFunc);
	RS_BOOL ParseIOAlarmOutFunc(const RS_U8 IOAlarmOutFunc);
	RS_BOOL ParseWarmLightFunc(const RS_U8 WarmLightFunc, const RS_U8 WarmLightTypeFunc,const RS_U8 WarmLight2TypeFunc);
    RS_BOOL ParseWifiFuncFunc(const RS_U8 WifiFunc);
    RS_BOOL ParseLensModeFunc(const RS_U8 LensMode);
    RS_BOOL ParseSensorTypeFunc(const RS_U8 SensorType, const RS_U8 SensorId = 0);
	#ifdef __PLATFORM_NT9856X__
	RS_BOOL ParseIndicatorLightFunc(const RS_U8 IndicatorLightFunc);
	RS_BOOL ParsePTZFunc(const RS_U8 PTZFunc);
	#endif
private:
	ProductTypeParam_t* m_pstProductTypeParam;
	FuncsFromProductType_t *m_pstFuncsFromProductType;
};
#endif

