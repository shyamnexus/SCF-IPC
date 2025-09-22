#pragma once
#include "commontype.h"
#include <functional>
#include <string>

typedef enum
{
    MS41908_DEVICE_ALERT = 0,	
    MS41908_DEVICE_ANTIRIOT,   	
    MS41908_DEVICE_ILLEGAL,
} MS41908_DEVICE_E;


typedef enum
{
	DOME_IRIS_F_NO_32_0 = 0,
	DOME_IRIS_F_NO_22_0 = 1,
	DOME_IRIS_F_NO_16_0 = 2,
	DOME_IRIS_F_NO_11_0 = 3,
	DOME_IRIS_F_NO_8_0 = 4,
	DOME_IRIS_F_NO_5_6 = 5,
	DOME_IRIS_F_NO_4_0 = 6,
	DOME_IRIS_F_NO_2_8 = 7,
	DOME_IRIS_F_NO_2_0 = 8,
	DOME_IRIS_F_NO_1_4 = 9,
	DOME_IRIS_F_NO_1_0 = 10,

	DOME_IRIS_F_NO_BUTT,
} DOME_IRIS_F_NO_E;

typedef enum
{
	DOME_RSPRIVATE_CTRL_CMD_UP = 1,
	DOME_RSPRIVATE_CTRL_CMD_DOWN,
	DOME_RSPRIVATE_CTRL_CMD_LEFT,
	DOME_RSPRIVATE_CTRL_CMD_RIGHT,
	DOME_RSPRIVATE_CTRL_CMD_UPLEFT, // 5
	DOME_RSPRIVATE_CTRL_CMD_UPRIGHT,
	DOME_RSPRIVATE_CTRL_CMD_DOWNLEFT,
	DOME_RSPRIVATE_CTRL_CMD_DOWNRIGHT,
	DOME_RSPRIVATE_CTRL_CMD_ZOOMIN,
	DOME_RSPRIVATE_CTRL_CMD_ZOOMOUT, // 10
	DOME_RSPRIVATE_CTRL_CMD_FOCUSNEAR,
	DOME_RSPRIVATE_CTRL_CMD_FOCUSFAR,
	DOME_RSPRIVATE_CTRL_CMD_IRISOPEN,
	DOME_RSPRIVATE_CTRL_CMD_IRISCLOSE,
	DOME_RSPRIVATE_CTRL_CMD_AUTOSCAN, // 15
	DOME_RSPRIVATE_CTRL_CMD_CRUISE,

	DOME_RSPRIVATE_CTRL_CMD_SETPRESET,
	DOME_RSPRIVATE_CTRL_CMD_CLEARPRESET,
	DOME_RSPRIVATE_CTRL_CMD_CALLPRESET,

	DOME_RSPRIVATE_CTRL_CMD_AUXILIART_OPEN, // 20
	DOME_RSPRIVATE_CTRL_CMD_AUXILIART_CLOSE,
	DOME_RSPRIVATE_CTRL_CMD_LOCKFOCUS,
	DOME_RSPRIVATE_CTRL_CMD_LINESCANSETA,
	DOME_RSPRIVATE_CTRL_CMD_LINESCANSETB,
	DOME_RSPRIVATE_CTRL_CMD_LINESCANSETSPEED,
	/* speed >=0 && speed <=2*/				  // 25
	DOME_RSPRIVATE_CTRL_CMD_LINESCANSMALLRAD, 
	DOME_RSPRIVATE_CTRL_CMD_LINESCANBIGRAD,	  
	DOME_RSPRIVATE_CTRL_CMD_DEFAULT,
	DOME_RSPRIVATE_CTRL_ZOOM_POSITION,
	DOME_RSPRIVATE_CTRL_FOCUS_POSITION, // 30
	DOME_RSPRIVATE_CTRL_ZOOM_MOVE,
	DOME_RSPRIVATE_CTRL_FOCUS_MOVE,
	DOME_RSPRIVATE_CTRL_AUTO_FOCUS,
	DOME_RSPRIVATE_CTRL_AREA_FOCUS,
	DOME_RSPRIVATE_CTRL_REFRESH_INFOR, // 35
	DOME_RSPRIVATE_CTRL_CALIBRATION_SETTING,
	DOME_RSPRIVATE_CTRL_TOUR_START,
	DOME_RSPRIVATE_CTRL_TOUR_STOP,
	DOME_RSPRIVATE_CTRL_PATTERN_START,
	DOME_RSPRIVATE_CTRL_PATTERN_STOP, // 40
	DOME_RSPRIVATE_CTRL_PATTERN_RECORD_START,
	DOME_RSPRIVATE_CTRL_PATTERN_RECORD_STOP,
	DOME_RSPRIVATE_CTRL_NET_OSD,
	DOME_RSPRIVATE_CTRL_3D_POSITION,
	DOME_RSPRIVATE_CTRL_LIGHT, // 45
	DOME_RSPRIVATE_CTRL_RAIN,
	DOME_RSPRIVATE_CTRL_CALCPADNUM_SETTING,
	DOME_RSPRIVATE_CTRL_CMD_NEWSCENECALIB, // 48
	DOME_RSPRIVATE_CTRL_PRIVACYMODE,
	DOME_RSPRIVATE_CTRL_TRACE_MODE,			 // 50
	DOME_RSPRIVATE_CTRL_CMD_DEFCRUISE_START, // hpgmodify:__DefaultCruiseNotStop__:add3:200915
	DOME_RSPRIVATE_CTRL_CMD_DEFCRUISE_STOP,	 // hpgmodify:__DefaultCruiseNotStop__:add:200915
	DOME_RSPRIVATE_CTRL_WATCHPOINT_ADD,		 // 53  //hpgmodify:__DefaultCruiseNotStop__:add:200915
	DOME_RSPRIVATE_CTRL_CMD_CHANGECRUISETIME,
	DOME_RSPRIVATE_CTRL_PARAM_AUTOFOCUS, 
	DOME_RSPRIVATE_CTRL_PRESETPOINT_CHANGENAME,
	DOME_RSPRIVATE_CTRL_QUICKUSE_3DPOSITION,
	DOME_RSPRIVATE_CTRL_QUICKUSE_AUTOFOCUS,
	DOME_RSPRIVATE_CTRL_QUICKUSE_PTZRESET,
	DOME_RSPRIVATE_CTRL_QUICKUSE_WATCHMODESTART,
	DOME_RSPRIVATE_CTRL_QUICKUSE_WATCHMODESTOP,
	DOME_RSPRIVATE_CTRL_QUICKUSE_MANUALHUMANTRACE,
	DOME_RSPRIVATE_CTRL_WATCHMODE_CRUISESTART,
	DOME_RSPRIVATE_CTRL_WATCHMODE_CRUISESTOP,
	DOME_RSPRIVATE_CTRL_QUICKUSE_LENSRESET,
	DOME_RSPRIVATE_CTRL_Count,
} DOME_RSPRIVATE_CTRLCMD_E;

typedef enum
{
	DOME_HTTPAPI_CTRL_PRESET_SET,
	//DOME_HTTPAPI_CTRL_PRESETPOINT_CHANGENAME,
	DOME_HTTPAPI_CTRL_CLEARPRESET,

	DOME_HTTPAPI_CTRL_TOUR_DELETE,
	DOME_HTTPAPI_CTRL_TOUR_ADD_PRESET,
	// DOME_HTTPAPI_CTRL_TOUR_START,
	// DOME_HTTPAPI_CTRL_TOUR_STOP,

	DOME_HTTPAPI_CTRL_AUTOSCAN,
	DOME_HTTPAPI_CTRL_CRUISE,

	DOME_HTTPAPI_CTRL_AUTOSCAN_START,
	DOME_HTTPAPI_CTRL_AUTOSCAN_STOP,

	// DOME_HTTPAPI_CTRL_PATTERN_RECORD_START,
	// DOME_HTTPAPI_CTRL_PATTERN_RECORD_STOP,
	// DOME_HTTPAPI_CTRL_PATTERN_START,
	// DOME_HTTPAPI_CTRL_PATTERN_STOP,

	DOME_HTTPAPI_CTRL_LINESCANSETA,
	DOME_HTTPAPI_CTRL_LINESCANSETB,
	DOME_HTTPAPI_CTRL_LINESCANSMALLRAD,
	DOME_HTTPAPI_CTRL_LINESCANBIGRAD,


	// DOME_HTTPAPI_CTRL_WATCHMODE_CRUISESTART,
	// DOME_HTTPAPI_CTRL_WATCHMODE_CRUISESTOP,
	// DOME_HTTPAPI_CTRL_QUICKUSE_WATCHMODESTART,
	// DOME_HTTPAPI_CTRL_QUICKUSE_WATCHMODESTOP,
	// DOME_HTTPAPI_CTRL_WATCHPOINT_ADD,

	DOME_HTTPAPI_CTRL_STOP,


	// DOME_HTTPAPI_CTRL_CMD_UP,
	// DOME_HTTPAPI_CTRL_CMD_DOWN,
	// DOME_HTTPAPI_CTRL_CMD_LEFT,
	// DOME_HTTPAPI_CTRL_CMD_RIGHT,
	// DOME_HTTPAPI_CTRL_CMD_UPLEFT,
	// DOME_HTTPAPI_CTRL_CMD_UPRIGHT,
	// DOME_HTTPAPI_CTRL_CMD_DOWNLEFT,
	// DOME_HTTPAPI_CTRL_CMD_DOWNRIGHT,


	DOME_HTTPAPI_CTRL_ZOOMIN,
	DOME_HTTPAPI_CTRL_ZOOMOUT,
	DOME_HTTPAPI_CTRL_FOCUSNEAR,
	DOME_HTTPAPI_CTRL_FOCUSFAR,

	DOME_HTTPAPI_CTRL_IRISOPEN,
	DOME_HTTPAPI_CTRL_IRISCLOSE,

	// DOME_HTTPAPI_CTRL_QUICKUSE_AUTOFOCUS,
	// DOME_HTTPAPI_CTRL_CMD_DEFAULT,

	//DOME_HTTPAPI_CTRL_Count,

	DOME_HTTPAPI_CTRL_CMD_UP,//1
	DOME_HTTPAPI_CTRL_CMD_DOWN,
	DOME_HTTPAPI_CTRL_CMD_LEFT,
	DOME_HTTPAPI_CTRL_CMD_RIGHT,
	DOME_HTTPAPI_CTRL_CMD_UPLEFT, // 5
	DOME_HTTPAPI_CTRL_CMD_UPRIGHT,
	DOME_HTTPAPI_CTRL_CMD_DOWNLEFT,
	DOME_HTTPAPI_CTRL_CMD_DOWNRIGHT,
	DOME_HTTPAPI_CTRL_CMD_ZOOMIN,
	DOME_HTTPAPI_CTRL_CMD_ZOOMOUT, // 10
	DOME_HTTPAPI_CTRL_CMD_FOCUSNEAR,
	DOME_HTTPAPI_CTRL_CMD_FOCUSFAR,
	DOME_HTTPAPI_CTRL_CMD_IRISOPEN,
	DOME_HTTPAPI_CTRL_CMD_IRISCLOSE,
	DOME_HTTPAPI_CTRL_CMD_IRISSTOP,
	DOME_HTTPAPI_CTRL_CMD_AUTOSCAN, // 15
	DOME_HTTPAPI_CTRL_CMD_CRUISE,

	DOME_HTTPAPI_CTRL_CMD_SETPRESET,
	DOME_HTTPAPI_CTRL_CMD_CLEARPRESET,
	DOME_HTTPAPI_CTRL_CMD_CALLPRESET,

	DOME_HTTPAPI_CTRL_CMD_AUXILIART_OPEN, // 20
	DOME_HTTPAPI_CTRL_CMD_AUXILIART_CLOSE,
	DOME_HTTPAPI_CTRL_CMD_LOCKFOCUS,
	DOME_HTTPAPI_CTRL_CMD_LINESCANSETA,
	DOME_HTTPAPI_CTRL_CMD_LINESCANSETB,
	DOME_HTTPAPI_CTRL_CMD_LINESCANSETSPEED,
	/* speed >=0 && speed <=2*/				  // 25
	DOME_HTTPAPI_CTRL_CMD_LINESCANSMALLRAD, 
	DOME_HTTPAPI_CTRL_CMD_LINESCANBIGRAD,	  
	DOME_HTTPAPI_CTRL_CMD_DEFAULT,
	DOME_HTTPAPI_CTRL_ZOOM_POSITION,
	DOME_HTTPAPI_CTRL_FOCUS_POSITION, // 30
	DOME_HTTPAPI_CTRL_ZOOM_MOVE,
	DOME_HTTPAPI_CTRL_FOCUS_MOVE,
	DOME_HTTPAPI_CTRL_AUTO_FOCUS,
	DOME_HTTPAPI_CTRL_AREA_FOCUS,
	DOME_HTTPAPI_CTRL_REFRESH_INFOR, // 35
	DOME_HTTPAPI_CTRL_CALIBRATION_SETTING,
	DOME_HTTPAPI_CTRL_TOUR_START,
	DOME_HTTPAPI_CTRL_TOUR_STOP,
	DOME_HTTPAPI_CTRL_PATTERN_START,
	DOME_HTTPAPI_CTRL_PATTERN_STOP, // 40
	DOME_HTTPAPI_CTRL_PATTERN_RECORD_START,
	DOME_HTTPAPI_CTRL_PATTERN_RECORD_STOP,
	DOME_HTTPAPI_CTRL_NET_OSD,
	DOME_HTTPAPI_CTRL_3D_POSITION,
	DOME_HTTPAPI_CTRL_LIGHT, // 45
	DOME_HTTPAPI_CTRL_RAIN,
	DOME_HTTPAPI_CTRL_CALCPADNUM_SETTING,
	DOME_HTTPAPI_CTRL_CMD_NEWSCENECALIB, // 48
	DOME_HTTPAPI_CTRL_PRIVACYMODE,
	DOME_HTTPAPI_CTRL_TRACE_MODE,			 // 50
	DOME_HTTPAPI_CTRL_CMD_DEFCRUISE_START, // hpgmodify:__DefaultCruiseNotStop__:add3:200915
	DOME_HTTPAPI_CTRL_CMD_DEFCRUISE_STOP,	 // hpgmodify:__DefaultCruiseNotStop__:add:200915
	DOME_HTTPAPI_CTRL_WATCHPOINT_ADD,		 // 53  //hpgmodify:__DefaultCruiseNotStop__:add:200915
	DOME_HTTPAPI_CTRL_CMD_CHANGECRUISETIME,
	DOME_HTTPAPI_CTRL_PARAM_AUTOFOCUS, 
	DOME_HTTPAPI_CTRL_PRESETPOINT_CHANGENAME,
	DOME_HTTPAPI_CTRL_QUICKUSE_3DPOSITION,
	DOME_HTTPAPI_CTRL_QUICKUSE_AUTOFOCUS,
	DOME_HTTPAPI_CTRL_QUICKUSE_PTZRESET,
	DOME_HTTPAPI_CTRL_QUICKUSE_WATCHMODESTART,
	DOME_HTTPAPI_CTRL_QUICKUSE_WATCHMODESTOP,
	DOME_HTTPAPI_CTRL_QUICKUSE_MANUALHUMANTRACE,
	DOME_HTTPAPI_CTRL_WATCHMODE_CRUISESTART,
	DOME_HTTPAPI_CTRL_WATCHMODE_CRUISESTOP,

	DOME_HTTPAPI_CTRL_CTRLENS_FOCUS_STOP,		
	DOME_HTTPAPI_CTRL_CTRLENS_FOCUS_ZOOMSTOP,	
	DOME_HTTPAPI_CTRL_CTRLENS_FOCUS_FOCUSSTOP, 

	DOME_HTTPAPI_CTRL_QUICKUSE_LENSRESET,

	DOME_HTTPAPI_CTRL_WATCHMODE_SAVE,
	DOME_HTTPAPI_CTRL_TOUR_SAVE,
	DOME_HTTPAPI_CTRL_PATTERN_DELETE,
	DOME_HTTPAPI_CTRL_PRIVATE_PRESET,
	DOME_HTTPAPI_CTRL_CTRLENS_MINFOCUS_DISTANCE,
	DOME_HTTPAPI_CTRL_NO_OPERATION,
	DOME_HTTPAPI_CTRL_LINESCAN_SAVE,
	DOME_HTTPAPI_CTRL_PARAMETER_EXPORT,

	DOME_HTTPAPI_CTRL_Count,
} DOME_HTTPAPI_CTRLCMD_E;

typedef enum
{
	DOME_ONVIF_PTZ_STOP = 0,				// 0
	DOME_ONVIF_PTZ_UP, 				  // 1
	DOME_ONVIF_PTZ_DOWN,					  // 2
	DOME_ONVIF_PTZ_LEFT,					  // 3
	DOME_ONVIF_PTZ_RIGHT,					  // 4
	DOME_ONVIF_PTZ_LEFT_UP,				// 5
	DOME_ONVIF_PTZ_LEFT_DOWN,				// 6
	DOME_ONVIF_PTZ_RIGHT_UP,				// 7
	DOME_ONVIF_PTZ_RIGHT_DOWN, 			// 8
	DOME_ONVIF_PTZ_ZOOM_IN,				// 9
	DOME_ONVIF_PTZ_ZOOM_OUT,				// 10
	DOME_ONVIF_PTZ_FOCUS_NEAR, 			// 11	  focus near
	DOME_ONVIF_PTZ_FOCUS_FAR,			   // 12	focus far		C
	DOME_ONVIF_PTZ_IRIS_ADD,				  // 13 	Iris open		D
	DOME_ONVIF_PTZ_IRIS_REDUCE,			 // 14		iris close		E
	DOME_ONVIF_PTZ_PERSET_POINT,			// 15
	DOME_ONVIF_PTZ_CLEAR_POINT,			// 16
	DOME_ONVIF_PTZ_GOTO_POINT, 			// 17
	DOME_ONVIF_PTZ_AUTO_RUN,				
	DOME_ONVIF_PTZ_STOP_ALL,			  
	DOME_ONVIF_PTZ_SET_PATTER = 20,	
	DOME_ONVIF_PTZ_SAVE_PATTER = 21,	 
	DOME_ONVIF_PTZ_RUN_PATTER = 22,		
	DOME_ONVIF_PTZ_SET_AREASCAN_START = 23,  
	DOME_ONVIF_PTZ_SET_AREASCAN_END = 24,	   
	DOME_ONVIF_PTZ_RUN_AREASCAN = 25,			 
	DOME_ONVIF_ONVIF_PTZ_RUN_AUTOCRUISE = 26,	  
	DOME_ONVIF_PTZ_KEEP_WATCH_ON = 27,
	DOME_ONVIF_PTZ_KEEP_WATCH_OFF = 28,
	DOME_ONVIF_PTZ_OPEN_LOW_LIGHT = 29,	  // low	 lux
	DOME_ONVIF_PTZ_OPEN_COMMON_LIGHT = 30,   // common  lux
	DOME_ONVIF_PTZ_CAMERA_RESET = 31,	   
	DOME_ONVIF_PTZ_SET_ZOOM_SPEED = 32,	
	DOME_ONVIF_PTZ_SET_FOCUS_SPEED = 33,	
	DOME_ONVIF_PTZ_AUTO_FOCUS_ON = 34, 
	DOME_ONVIF_PTZ_AUTO_FOCUS_OFF = 35,   
	DOME_ONVIF_PTZ_AUTO_IRIS_ON = 36,		
	DOME_ONVIF_PTZ_AUTO_IRIS_OFF = 37, 
	DOME_ONVIF_PTZ_BACKLIGHT_ON = 38,	  
	DOME_ONVIF_PTZ_BACKLIGHT_OFF = 39,   
	DOME_ONVIF_PTZ_SET_SHUTTER_SPEED = 40,  

	DOME_ONVIF_PTZ_DF_FOCUS_ZOOM_STOP = 41,
	DOME_ONVIF_PTZ_DF_FOCUS_FOCUS_STOP = 42,
	DOME_ONVIF_PTZ_DF_FOCUS_STOP = 43,
	DOME_ONVIF_PTZ_DF_FOCUS_ONEPUSH = 44,

	DOME_ONVIF_PTZ_CTRL_TOUR_DELETE = 45,
	DOME_ONVIF_PTZ_CTRL_TOUR_ADD_PRESET = 46,
	DOME_ONVIF_PTZ_CTRL_TOUR_START = 47,
	DOME_ONVIF_PTZ_CTRL_TOUR_STOP = 48,

	DOME_ONVIF_PTZ_COUNT,
} DOME_ONVIF_CTRLCMD_E;
/* = ONVIF_PTZ_CONTROL_CODE */

typedef enum
{
    PTZ_COVER_CMD_GET = 0,
    PTZ_COVER_CMD_ADD = 1,
    PTZ_COVER_CMD_DELETE = 2,
} DOME_PTZ_COVERCMD_E;

typedef enum _parm_focus_len_Fg_
{
	parmfocusHKqiurlenFg_0 = 0,
	parmfocusF028WlenFg_1 = 1,
	parmfocusF162ZlenFg_2 = 2,
	parmfocusF027ZlenFg_3 = 3,

	parmdfYt30028FblenFg_4 = 4,
	parmdfYt30033FblenFg_5 = 5,

	parmfocusGdT5097NlenFg_6 = 6,
	parmfocusYT50020lenFg_7 = 7,
	parmfocusF143TlenFg_8 = 8,
}ParmFocusLenFg_E;

typedef enum _watch_mode_ctrl_fg_
{
	continue_watchmode,
	break_watchmode,
	cancle_break_watchmode,
	break_not_wait_watchmode,
}WatchModeCtrlFg_E;

typedef struct _dome_rs_private_info_t_
{
	int chNo;
	int SpeedOrIndex;
	int flag;
	const char *username;
	int curiseTime; 
	int lineSpeed;
	int curiseMode;
	int x;
	int y;
	int w;
	int h;
} DomeRsPrivateInfo_T;

typedef struct _dome_rs_httpapi_info_t_
{
	int chNo;
	int SpeedOrIndex;
	int flag;
	const char *username;
	int curiseTime; 
	int lineSpeed;
	int curiseMode;
	int x;
	int y;
	int w;
	int h;
	int panPos;
	int tiltPos;
	int zoomPos;
	int focusPos;
} DomeRsHttpApiInfo_T;

typedef struct _dome_rs_onvif_info_t_
{
	int chNo;
	int SpeedOrIndex;
	int point;
	int flag;
	const char *username;
	int  curiseTime;
	int  lineSpeed;
	int  curiseMode;
	int  x;
	int  y;
	int  w;
	int  h;
	int panPos;
	int tiltPos;
	int zoomPos;
	int focusPos;
}DomeRsOnvifInfo_T; 
/*Track*/
typedef struct _ctrc_int_target_t_
{
	float fLeft;
	float fTop;
	float fRight;
	float fBottom;
	int s32Id;
	int flag;
} CTRC_INT_TARGET_T;

typedef struct _ctrc_target_track_t_
{
	bool isdeinitThread;
	bool isRunTrack;
	int s32SetTrackMode;
	int s32SetTrackObjMode;
	int s32SmartType;         
	CTRC_INT_TARGET_T stTarget;
} CTRC_TARGET_TRACK_T;

typedef struct _dome_pos_rad_info_t_
{
	double posRadh;	
	double posRadv;	
	int zoomFactor; 
	int zoomValue;	
	int focusValue;	
	int panPos;
	int tiltPos;
	bool isValid;	
} DomePosRadInfo_T;

typedef struct
{
	unsigned char u8WatchModetime;	
	unsigned char u8WatchModeMode;	
	unsigned char u8LineScanArea;	
	unsigned char u8Trace_Interval; 
	unsigned int u32Watch_Mode_Num;
	bool restLastWatchCuris; 
} DomeWatchModeStatus_T;

typedef struct
{
	bool bSupportPIRIS;
	bool bSupportMCU;
	bool bSupportNOMCU;
	bool bSupportLENSAF;
	bool bSupportLENSDF;
	bool bSupportMCUIRLED;
	bool bSupportMCUPHOTO;
	bool bSupportPTZTRACKING;
	bool bSupportFAN;
	bool bIsNeedFlip;
	bool bIsNeed3DINTELLIGENT;
} DomeFuncSwitch_T;

typedef struct _dome_rect_t_
{
	int left;
	int right;
	int bottom;
	int top;
} DomeRect_T;

typedef struct _MCU_PARA_DATA_HEAD
{
    int lenth;
    char Mcu_Type[16];
    char Mcu_Version[4];
    unsigned char SarPresetCount;
    unsigned char SarInterPresetCount;
    char reserve[38];
} MCU_PARA_DATA_HEAD;

typedef enum
{
    PTZ_PRIVATE_POINTCTRL_SET = 1,
    PTZ_PRIVATE_POINTCTRL_GET = 2,
    PTZ_PRIVATE_POINTCTRL_DELETE = 3,
} DOME_PRIVATE_POINTCTRL_E;

typedef struct
{
	 
	int s8MainPtype;
	 
	int s8SubPtype;
	 
	int s32Sensortype;
	/**/
	int s32Pan4Ptype;
	 
	DomeFuncSwitch_T stDomeFuncSwitch;
	/**
 
	 *
	 */
	std::function<unsigned int(void)> funcGetIspIso;
	/**
 
	 *
	 */
	std::function<void(int, char *)> funcSetOsdStatus;
	/**
 
	 *
	 */
	std::function<void(const CTRC_TARGET_TRACK_T &stCtrcTargetTrack)> funcCtrCTargetTrack;
	/**
 
	 *
	 */
	std::function<void(DomeWatchModeStatus_T &)> funcGetWatchModeStatus;
	/**
 
	 *
	 */
	std::function<void(bool, int, DomeRect_T &)> funcUPdataCoverCfgFromdome;
	/**
 
	 *
	 */
	std::function<void()> funcUPSavedataCoverParm;
	/**
 
	 *
	 */
	std::function<void(const char*)> funcUPShellCodeToCmdLine;
	/**
	 * @brief
	 *
	 */
	std::function<bool(unsigned int, int, int)> funcSetDfFocusParam;
	/**
	 * @brief
	 *
	 */
	std::function<void(void)> funcFeedWatchDog;
	/**
 
	 *
	 */
	std::function<void(bool, int, Point_t *, int)> funcUPdataIntelligentZonedome;
	/**
 
	 *
	 */
	std::function<void(const char*)> funcUPMcuExportParamToWeb;
} DomeInitArg_T;

template<typename T>
class CDomeSingleton
{
public:
	static T* Instance(){static T obj;return &obj;}
protected:
	explicit CDomeSingleton() = default;
	CDomeSingleton(const CDomeSingleton&) = delete;
	CDomeSingleton& operator=(const CDomeSingleton&) = delete;
};

class CIntfDomeManage : public CDomeSingleton<CIntfDomeManage>
{
public:
	static void MarkNotifyFuncToRsFcus(bool v);
public:
	explicit CIntfDomeManage() = default;
	CIntfDomeManage(CIntfDomeManage&& c) = delete;
	CIntfDomeManage(const CIntfDomeManage& c) = delete;
	CIntfDomeManage& operator=(const CIntfDomeManage& other) = delete;
	CIntfDomeManage& operator=(CIntfDomeManage&& other) = delete;
	~CIntfDomeManage() = default;
public:
	/**
 
	 *
 
	 */
	void InitDome(const DomeInitArg_T &stDomeInitArg);
	/**
 
	 *
	 */
	void InitDomeTracking();
	/**
 
	 *
	 */
	void deInitdome();
	/**
 
	 *
	 */
	void ResetDomeMcu();
	const std::string& GetDomeMcuVesion();
	 
	void TakeDomePosRadInfo(DomePosRadInfo_T &info);
	 
	void TakeCurrentToOriginalRect(DomeRect_T &srcRect, DomeRect_T &dstRect);
	 
	bool IsBeltTimesCanUse();
	 
	unsigned int TakeBeltTimesUsePercent();
	 
	unsigned int TakePointTimesNumUsePercent();
	 
	int CtrPirisThread(bool bstart);
	 
	int CtrPirisSize(DOME_IRIS_F_NO_E fno);
	 
	/**
 
	 *
 
	 */
	int CtrRefreshFpcus();
	 
	float TakeCurZoomFocalLength();
	 
	int CtrIrledMode(int mode);				  /*0:off 1:on 2:auto*/
											   
	void TakeIrledPhotoval(unsigned int &val); /*0: day 1:night*/
	/**
 
	 *
 
 
 
	 */
	int CtrPtzMode(const DOME_RSPRIVATE_CTRLCMD_E &eCmd, const DomeRsPrivateInfo_T *pstPtzInfo);
	/**
 
	 *
 
 
 
	 */
	int CtrPtzMode(const DOME_ONVIF_CTRLCMD_E &eCmd, const DomeRsOnvifInfo_T *pstPtzInfo);
	/**
 
	 *
 
 
 
	 */
	int CtrPtzMode(const DOME_HTTPAPI_CTRLCMD_E &eCmd, const DomeRsHttpApiInfo_T *pstPtzInfo);
	 
	int CtrUpgradeMcu();
	 
	void TakeMcuUpgradeData(const char *updata, int dataLen);
	 
	//void CtrDomeMcu(const DOME_OPERA_CTRL_CMD_E &cmd, int arg1, int arg2);
	 
	void CallFuncCatchAutoTrackObj(const CTRC_INT_TARGET_T &result_obj);
	 
	void CtrUpPictureFlipState();
	 
	void CtrSetPicInfo(const int &resW, const int &resH);
	 
	void CtrAutoTrackMode(int smartType, bool needSetTrackPoint);
	 
	void CtrManualTrackMode(int x, int y, int w, int h);
	 
	void CtrCancelTrackMode();
	 
	void SetSelfAdaptModeEnable(bool mode);
	 
	void SetSelfAdaptMaxiMultiple(int multiple);
	 
	void SetTrackingTime(unsigned int time);
	 
	void GetDisplayFactor(int &factor);
	 
	void SetPtzStateDisplayFlag();
	 
	void SetDigitalZoomRate(int digitalRatio);
	 
	void SetScheduledTasksInterruptFlag(int interruptFlag);
	void OpenPtzLinkageFlag(int linkageName,int linkageNum);
	void ClosePtzLinkageFlag();
	bool GetReturnPtzLinkagePresetStatusFlag();
	void GetCurDigitalMultiple(int &multiple);
	/**
 
	 *
 	 */
	void PTZ_NOMCU_SavePrivacyZonePara(int index, int X, int Y, int Width, int Height);
	/**
 
	 *
 	 */
	void PTZ_NOMCU_PrivacyZoneProcess(int index, int& X, int& Y, int& Width, int& Height);
	void CtrlDomeWatchMode(WatchModeCtrlFg_E value);
	void PTZ_CoverRefreshDisplayFactor(); 
	void PTZ_Save3dintelligentZonePara(int index, Point_t *pZonePoint, int intelligentType, int ruleLine, int scene);
	int PTZ_GetCurZoomDisplayMultiple(); 
	int TakeMcuParaImportData(const char *data, int dataLen);
	void CtrlDomePrivatePoint(DOME_PRIVATE_POINTCTRL_E type, int index);
	
};