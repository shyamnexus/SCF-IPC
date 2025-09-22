/**
 * Zhong caiwang <caiwang213@gmail.com>
 * Apr 2011-04-16
 *
 * Ptz control relevant interface defines.
 */

#ifndef __INTF_PTZCONTROL_H__
#define __INTF_PTZCONTROL_H__

#define PTZ_CTRL_START   0 
#define PTZ_CTRL_STOP    1 
typedef enum 
{
	PTZ_CMD_UP = 1,
	PTZ_CMD_DOWN,
	PTZ_CMD_LEFT,
	PTZ_CMD_RIGHT,
	PTZ_CMD_UPLEFT,
	PTZ_CMD_UPRIGHT,
	PTZ_CMD_DOWNLEFT,
	PTZ_CMD_DOWNRIGHT,
	PTZ_CMD_ZOOMIN,	
	PTZ_CMD_ZOOMOUT,
	PTZ_CMD_FOCUSNEAR,
	PTZ_CMD_FOCUSFAR,
	PTZ_CMD_IRISOPEN,
	PTZ_CMD_IRISCLOSE,	
	PTZ_CMD_AUTOSCAN,		
	PTZ_CMD_CRUISE,

	PTZ_CMD_SETPRESET,	//17
	PTZ_CMD_CLEARPRESET,
	PTZ_CMD_CALLPRESET,
	
	PTZ_CMD_AUXILIART_OPEN,	
	PTZ_CMD_AUXILIART_CLOSE,
	PTZ_CMD_LOCKFOCUS,
	PTZ_CMD_LINESCANSETA,
	PTZ_CMD_LINESCANSETB,
	PTZ_CMD_LINESCANSETSPEED, 	/* speed >=0 && speed <=2*/
	PTZ_CMD_LINESCANSMALLRAD, 	
	PTZ_CMD_LINESCANBIGRAD, 		
	PTZ_CMD_DEFAULT,
	PTZ_ZOOM_POSITION,
	PTZ_FOCUS_POSITION,
	PTZ_ZOOM_MOVE,
	PTZ_FOCUS_MOVE,	
	PTZ_AUTO_FOCUS,
	PTZ_AREA_FOCUS,
	PTZ_REFRESH_INFOR,
	PTZ_CALIBRATION_SETTING,
	PTZ_TOUR_START,
	PTZ_TOUR_STOP,
	PTZ_PATTERN_START,
	PTZ_PATTERN_STOP,
	PTZ_PATTERN_RECORD_START,
	PTZ_PATTERN_RECORD_STOP,
	PTZ_NET_OSD,
	PTZ_3D_POSITION,
	PTZ_LIGHT,
	PTZ_RAIN,
	PTZ_CALCPADNUM_SETTING,  
	PTZ_CMD_NEWSCENECALIB,  //48   
	PTZ_PRIVACYMODE,  
	PTZ_TRACE_MODE,	//50  
	PTZ_CMD_DEFCRUISE_START,  //hpgmodify:__DefaultCruiseNotStop__:add3:200915
	PTZ_CMD_DEFCRUISE_STOP,  //hpgmodify:__DefaultCruiseNotStop__:add:200915
	PTZ_WATCHPOINT_ADD,  //53  //hpgmodify:__DefaultCruiseNotStop__:add:200915
	PTZ_CMD_CHANGECRUISETIME,
	PTZ_PARAM_AUTOFOCUS,
	PTZ_PRESETPOINT_CHANGENAME,
	PTZ_QUICKUSE_3DPOSITION, 
	PTZ_QUICKUSE_AUTOFOCUS,
	PTZ_QUICKUSE_PTZRESET,
	PTZ_QUICKUSE_WATCHMODESTART,	// 60
	PTZ_QUICKUSE_WATCHMODESTOP,
	PTZ_QUICKUSE_MANUALHUMANTRACE,
	PTZ_WATCHMODE_CRUISESTART,
	PTZ_WATCHMODE_CRUISESTOP,
	PTZ_QUICKUSE_LENSRESET,
	PTZ_Count
}PTZ_CTRL_CMD_E;
typedef struct 
{
	S32 chNo;
	S32 SpeedOrIndex;
	S32 flag;
	char *username;
	S32  curiseTime;
	S32  lineSpeed; 
	S32  curiseMode;  
	S32  x;
	S32  y;
	S32  w;
	S32  h;
}rsPtzCrlInfo_t;

class IPTZControl
{
	public:
		IPTZControl() { }
		virtual ~IPTZControl() { }

	public: 
		/** 
		 * @remarks     
 
		 */
	    virtual S32 PtzCtrl( S32 s32Cmd, rsPtzCrlInfo_t *rsptz)
		{
			SHOW_NOT_IMPLE_FUNC;
			return -1;
		}

		/** 
		 * @remarks     
 
		 */
	    virtual BOOL IsGuiPtzAutoScan()
		{
			SHOW_NOT_IMPLE_FUNC;
			return 0;
		}

		/** 
 
 
		 */
	    virtual S32 PtzBindProtocol()
		{
			SHOW_NOT_IMPLE_FUNC;
			return -1;
		}
		
		/** 
		 * @return faile :-1, success :0;
		 */
		virtual S32 GetSensorPresetInfo(void *pset)
		{
			SHOW_NOT_IMPLE_FUNC;
			return -1;
		}

		/** 
		 * @return faile :-1, success :0;
		 */
		virtual S32 SetSensorPresetInfo(void *pset)
		{
			SHOW_NOT_IMPLE_FUNC;
			return -1;
		}
		/** 
		 * @return faile :-1, success :0;
		 */
		virtual S32 GetPresetNum(int ch,int *presetNum)
		{
			SHOW_NOT_IMPLE_FUNC;
			return 0;
		}

		/**
		* @return faile :-1, success :0;
		*/
		virtual S8 NewPtzCtrl(void *p, int cmd)
		{
			SHOW_NOT_IMPLE_FUNC;
			return 0;
		}
};

#endif
