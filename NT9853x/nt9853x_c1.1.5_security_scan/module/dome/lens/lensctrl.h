#pragma once

#include "dome_common.h"
#include "intf_rsfocus.h"
/* typedef enum _ptz_zoom_focus_control_e_
{
	PTZ_FOCUS_ZOOMIN = 0,
	PTZ_FOCUS_ZOOMOUT = 1,
	PTZ_FOCUS_NEAR = 2,
	PTZ_FOCUS_FAR = 3,
	PTZ_FOCUS_ZOOMPOSITION = 4,
	PTZ_FOCUS_FOCUSPOSITION = 5,
	PTZ_FOCUS_ONEPUSH = 6,			
	PTZ_FOCUS_STOP = 7,				
	PTZ_FOCUS_ZOOMSTOP = 8,			
	PTZ_FOCUS_FOCUSSTOP = 9,		
} PTZ_ZOOM_FOCUS_CONTROL_E; */

typedef enum _zoom_osd_display_e_
{
	ZOOM_OSD_DISPLAY_ONCE,
	ZOOM_OSD_DISPLAY_START,
	ZOOM_OSD_DISPLAY_STOP,
} PTZ_OSD_DISPLAY_E;

enum mediazoomosdstatus
{
	mediaStartZoomOsdFg_0 = 0,
	mediaUpTextZoomOsdFg_1 = 1,
	mediaStopZoomOsdFg_2 = 2,
};

typedef enum _lensctrl_core_e_
{
    LENSCTRL_CORE_UNKONW,
    LENSCTRL_CORE_AF,
    LENSCTRL_CORE_DF,
}LENSCTRL_CORE_E;

namespace lensctrlpublic
{
    class lensctrlBase
    {
    public:
        void init();
        virtual void init(int &sensorType, const ParmFocusLenFg_E &eLensType,const std::function<bool(unsigned int, int, int)>& _funcSetFocusParam);
        virtual void init(int& sensorType, const ParmFocusLenFg_E& eLensType, std::function<void(int, char*)> cfun);
        virtual void setOperateReady(bool v);
        
        virtual void ZoomFocusControl(DOME_OPERA_CTRL_CMD_E cmd, int pos);
        
        virtual void ptz_GetZoomValue(int &zoom);
        
        virtual void ptz_GetFocusValue(int &focus);
        virtual void ptz_GetZoomPositionCur(unsigned int &zoomMax, unsigned int &zoom);
        
        virtual void CalibrateCurve();
        
        virtual void GetCurrentPirisValue();
        
        virtual void ptz_PirisControl(int destPos);
        
        virtual int GetCurZoomOptimalPirisValue();

        //virtual void SetStopAutoFocus();

        //virtual void SetStartAutoFocus();
        virtual void SetAutoFocusMode(RSFOCUS_MODE_E mode);
		virtual void SetPresetNum(int num);
		virtual void SetPtzStateDisplayFlag();
        
        virtual bool GetMoveingFocus();
    public:
        int initLensDev(int& sensorType, const ParmFocusLenFg_E& eLensType);
        
        int GetOptimalPirisValue(int zoom);
        
        float ZoomToFocalLength(int zoom);
        
        float GetFieldAngleH(int zoom);
        
        float GetFieldAngleV(int zoom);
        
        float GetFnoToPirisValue(int pos);
        
        int GetZoomToDisplayMultiple(int zoom);
        int GetZoomToActualMultiple(int zoom);
        
        int GetHorizontalFieldAngleAtOne();
        int GetCurZoomDisplayMultiple();
        int GetCurZoomActualMultiple();
        int GetVerticalFieldAngleAtOne();
        
        int GetCurFactorZoomValue(int factor);
        void GetLensMaxFactor(int &actualFactor, int &displayFactor);
    public:
        lensctrlBase() : binitMode(false),binitLensDev(false)
        {
        }
        ~lensctrlBase()
        {
        }

    protected:
        bool binitMode;
    private:
        bool binitLensDev;
    };

    class aflensctrl : public lensctrlBase
    {
    public:
        aflensctrl():m_eZoomOsdState(ZOOM_OSD_DISPLAY_STOP)
        {
            m_zoomOsdThread.reset();
			presetStatusValue = 0;
			presetCallFlag = false;
			mediaCutOsdCount = 0;
        }
        ~aflensctrl()
        {
        }

    public:
        void init(int& sensorType, const ParmFocusLenFg_E& eLensType, std::function<void(int, char*)> cfun);
        void setOperateReady(bool v);
        
        void ZoomFocusControl(DOME_OPERA_CTRL_CMD_E cmd, int pos);
        
        void ptz_GetZoomValue(int &zoom);
        
        void ptz_GetFocusValue(int &focus);
        
        void CalibrateCurve();
        
        void GetCurrentPirisValue();
        
        void ptz_PirisControl(int destPos);
        int GetCurZoomOptimalPirisValue();
        //void SetStopAutoFocus();
        //void SetStartAutoFocus();
        
        void SetAutoFocusMode(RSFOCUS_MODE_E mode);
        
        bool GetMoveingFocus();
		void SetPresetNum(int num);
		
		void SetPtzStateDisplayFlag();
    private:
        void setZoomOsdState(PTZ_OSD_DISPLAY_E state);
        void startZoomOsd();
        void stopZoomOsd();
        PTZ_OSD_DISPLAY_E getZoomOsdState() const;
        static void zoomOsdProcess(void *param);
		void pztOsdProcessTask();
		void judgeOsdDisplayState(int status ,bool ValueFlag ,bool &DisplayFlag ,int &DisplayCount,bool presetFlag = false);
    private:
        /* data */
        PTZ_OSD_DISPLAY_E               m_eZoomOsdState;
        std::shared_ptr<std::thread>    m_zoomOsdThread;
        std::function<void(int, char*)> m_ctrOsdStatus;
		int presetStatusValue;
		bool presetCallFlag;
		int mediaCutOsdCount;
    };

    class dflensctrl : public lensctrlBase
    {
    public:
        dflensctrl()
        {}
        ~dflensctrl()
        {}

    public:
        void init(int& sensorType, const ParmFocusLenFg_E& eLensType,const std::function<bool(unsigned int, int, int)>& _funcSetFocusParam);
        
        void ZoomFocusControl(DOME_OPERA_CTRL_CMD_E cmd, int pos);
        
        void ptz_GetZoomValue(int &zoom);
        
        void ptz_GetFocusValue(int &focus);
        void ptz_GetZoomPositionCur(unsigned int &zoomMax, unsigned int &zoom);
        void CalibrateCurve();
        bool GetMoveingFocus();
        int GetCurZoomOptimalPirisValue();
        void SetAutoFocusMode(RSFOCUS_MODE_E mode);
    };

    class lensctrlCore
    {
        lensctrlCore()
        {
        }
        ~lensctrlCore()
        {
        }

    public:
        static lensctrlCore &Instance();
        static lensctrlCore &Instance(LENSCTRL_CORE_E eCoreMode);
        lensctrlBase *operator->();

    private:
        static bool binit;
        static std::shared_ptr<lensctrlBase> ptrObj;
    };
}


typedef lensctrlpublic::lensctrlCore lensctrl;
