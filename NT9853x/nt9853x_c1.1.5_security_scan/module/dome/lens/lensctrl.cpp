#include "lensctrl.h"
#include "dfopera.h"
#include "lensdev.h"
#include "afopera.h"
#include "dome_manage.h"
namespace lensctrlpublic
{
	bool lensctrlCore::binit = false;
	std::shared_ptr<lensctrlBase> lensctrlCore::ptrObj;

	lensctrlCore &lensctrlCore::Instance()
	{
		static lensctrlCore obj;
		return obj;
	}

	lensctrlCore &lensctrlCore::Instance(LENSCTRL_CORE_E eCoreMode)
	{
		lensctrlCore &obj = lensctrlCore::Instance();
		if (!obj.binit)
		{
			try
			{
				if (eCoreMode == LENSCTRL_CORE_AF)
				{
					obj.ptrObj = std::make_shared<aflensctrl>();
				}
				else if (eCoreMode == LENSCTRL_CORE_DF)
				{
					obj.ptrObj = std::make_shared<dflensctrl>();
				}
				else
				{
					obj.ptrObj = std::make_shared<lensctrlBase>();
				}
			}
			catch (...)
			{
				DOMEDEBUG(DBG_LEVE_ERR, "use lensctrlBase-> make_shared init!!!!");
				assert(0);
			}

			if (obj.ptrObj)
			{
				obj.binit = true;
			}
		}
		return obj;
	}

	lensctrlBase *lensctrlCore::operator->()
	{
		if (binit && ptrObj)
		{
			return ptrObj.get();
		}
		DOMEDEBUG(DBG_LEVE_ERR, "use lensctrlCore-> must after Instance init!!!!");
		assert(0);
		return nullptr;
	}

}

namespace lensctrlpublic
{
	void lensctrlBase::init() { return noInitReturn(string(__FUNCTION__)); }
	void lensctrlBase::init(int &sensorType, const ParmFocusLenFg_E &eLensType, const std::function<bool(unsigned int, int, int)> &_funcSetFocusParam) { return noInitReturn(string(__FUNCTION__)); }
	void lensctrlBase::init(int &sensorType, const ParmFocusLenFg_E &eLensType, std::function<void(int, char *)> cfun) { return noInitReturn(string(__FUNCTION__)); }
	void lensctrlBase::setOperateReady(bool v) { return noInitReturn(string(__FUNCTION__)); }
	void lensctrlBase::ZoomFocusControl(DOME_OPERA_CTRL_CMD_E cmd, int pos) { return noInitReturn(string(__FUNCTION__)); }
	void lensctrlBase::ptz_GetZoomValue(int &zoom) { return noInitReturn(string(__FUNCTION__)); }
	void lensctrlBase::ptz_GetFocusValue(int &focus) { return noInitReturn(string(__FUNCTION__)); }
	void lensctrlBase::ptz_GetZoomPositionCur(unsigned int &zoomMax, unsigned int &zoom) { return noInitReturn(string(__FUNCTION__)); }
	void lensctrlBase::CalibrateCurve() { return noInitReturn(string(__FUNCTION__)); }
	void lensctrlBase::GetCurrentPirisValue() { return noInitReturn(string(__FUNCTION__)); }
	void lensctrlBase::ptz_PirisControl(int destPos) { return noInitReturn(string(__FUNCTION__)); }
	int lensctrlBase::GetCurZoomOptimalPirisValue() { return noInitReturn<int>(string(__FUNCTION__)); }
	// void lensctrlBase::SetStopAutoFocus(){ return noInitReturn(string(__FUNCTION__)); }
	// void lensctrlBase::SetStartAutoFocus(){ return noInitReturn(string(__FUNCTION__)); }
	void lensctrlBase::SetAutoFocusMode(RSFOCUS_MODE_E mode) { return noInitReturn(string(__FUNCTION__)); }
	void lensctrlBase::SetPresetNum(int num) { return noInitReturn(string(__FUNCTION__)); }
	void lensctrlBase::SetPtzStateDisplayFlag() { return noInitReturn(string(__FUNCTION__)); }
	bool lensctrlBase::GetMoveingFocus() { return noInitReturn<bool>(string(__FUNCTION__)); }

	int lensctrlBase::initLensDev(int &sensorType, const ParmFocusLenFg_E &eLensType)
	{
		if (!binitLensDev)
		{
			lensdev::init(sensorType, eLensType);
			binitLensDev = true;
		}
		return 0;
	}
	
	int lensctrlBase::GetOptimalPirisValue(int zoom)
	{
		if (!binitLensDev)
		{
			return noInitReturn<int>(string(__FUNCTION__));
		}
		return lensdev::GetFocalLenPirisValue(zoom);
	}

	float lensctrlBase::ZoomToFocalLength(int zoom)
	{
		if (!binitLensDev)
		{
			return noInitReturn<float>(string(__FUNCTION__));
		}
		return lensdev::Zoom2FocalLength(zoom);
	}

	
	float lensctrlBase::GetFieldAngleH(int zoom)
	{
		if (!binitLensDev)
		{
			return noInitReturn<float>(string(__FUNCTION__));
		}
		return lensdev::GetFieldAngleH(zoom);
	}

	
	float lensctrlBase::GetFieldAngleV(int zoom)
	{
		if (!binitLensDev)
		{
			return noInitReturn<float>(string(__FUNCTION__));
		}
		return lensdev::GetFieldAngleV(zoom);
	}

	
	float lensctrlBase::GetFnoToPirisValue(int pos)
	{
		if (!binitLensDev)
		{
			return noInitReturn<float>(string(__FUNCTION__));
		}
		return lensdev::GetFno2PirisValue(pos);
	}

	
	int lensctrlBase::GetZoomToDisplayMultiple(int zoom)
	{
		if (!binitLensDev)
		{
			return noInitReturn<int>(string(__FUNCTION__));
		}
		return lensdev::GetZoom2DisplayMultiple(zoom);
	}

	
	int lensctrlBase::GetZoomToActualMultiple(int zoom)
	{
		if (!binitLensDev)
		{
			return noInitReturn<int>(string(__FUNCTION__));
		}
		return lensdev::GetZoom2ActualMultiple(zoom);
	}

	int lensctrlBase::GetCurZoomDisplayMultiple()
	{
		if (!binitLensDev)
		{
			return noInitReturn<int>(string(__FUNCTION__));
		}
		int zoomValue = 0;
		ptz_GetZoomValue(zoomValue);
		return lensdev::GetZoom2DisplayMultiple(zoomValue);
	}

	int lensctrlBase::GetCurZoomActualMultiple()
	{
		if (!binitLensDev)
		{
			return noInitReturn<int>(string(__FUNCTION__));
		}
		int zoomValue = 0;
		ptz_GetZoomValue(zoomValue);
		// DEBUG("\e[1;34m [%s]<%d>[--zoomValue = %d---]\033[0m\n",__func__,__LINE__, zoomValue);
		return lensdev::GetZoom2ActualMultiple(zoomValue);
	}

	int lensctrlBase::GetHorizontalFieldAngleAtOne()
	{
		if (!binitLensDev)
		{
			return noInitReturn<int>(string(__FUNCTION__));
		}
		return lensdev::GetHorizontalFieldAngleAt();
	}

	int lensctrlBase::GetVerticalFieldAngleAtOne()
	{
		if (!binitLensDev)
		{
			return noInitReturn<int>(string(__FUNCTION__));
		}
		return lensdev::GetVerticalFieldAngleAt();
	}

	int lensctrlBase::GetCurFactorZoomValue(int factor)
	{
		if (!binitLensDev)
		{
			return noInitReturn<int>(string(__FUNCTION__));
		}
		return lensdev::GetCurFactorZoomValue(factor);
	}

	void lensctrlBase::GetLensMaxFactor(int &actualFactor, int &displayFactor)
	{
		lensdev::GetLensMaxFactor(actualFactor, displayFactor);
	}
}

namespace lensctrlpublic
{
	void dflensctrl::init(int &sensorType, const ParmFocusLenFg_E &eLensType, const std::function<bool(unsigned int, int, int)> &_funcSetFocusParam)
	{
		initLensDev(sensorType, eLensType);
		dfopera::init(_funcSetFocusParam);
	}
	
	void dflensctrl::ZoomFocusControl(DOME_OPERA_CTRL_CMD_E cmd, int pos)
	{
		dfopera::SetZoomAndFocus(cmd, pos);
	}
	
	void dflensctrl::ptz_GetZoomValue(int &zoom)
	{
		dfopera::GetZoomValue(zoom);
	}
	
	void dflensctrl::ptz_GetFocusValue(int &focus)
	{
		dfopera::GetFocusValue(focus);
	}

	void dflensctrl::ptz_GetZoomPositionCur(unsigned int &zoomMax, unsigned int &zoom)
	{
		dfopera::GetZoomPositionCur(zoomMax, zoom);
	}

	
	void dflensctrl::CalibrateCurve()
	{
		dfopera::SetZoomAndFocus(DOME_OPERA_CTRLENS_FOCUS_LOCK, 0);
	}

	int dflensctrl::GetCurZoomOptimalPirisValue()
	{
		int curzoom = 0;
		ptz_GetZoomValue(curzoom);
		return GetOptimalPirisValue(curzoom);
	}

	bool dflensctrl::GetMoveingFocus()
	{
		return false;
	}

	void dflensctrl::SetAutoFocusMode(RSFOCUS_MODE_E mode)
	{
		return;
	}
}

namespace lensctrlpublic
{
	void aflensctrl::init(int &sensorType, const ParmFocusLenFg_E &eLensType, std::function<void(int, char *)> cfun)
	{
		initLensDev(sensorType, eLensType);
		afopera::init();
		m_ctrOsdStatus = cfun;
		startZoomOsd();
	}

	void aflensctrl::setOperateReady(bool v)
	{
		afopera::setOperateReady(v);
	}

	void aflensctrl::setZoomOsdState(PTZ_OSD_DISPLAY_E state)
	{
		if (m_eZoomOsdState != state)
		{
			m_eZoomOsdState = state;
		}
	}

	PTZ_OSD_DISPLAY_E aflensctrl::getZoomOsdState() const
	{
		return m_eZoomOsdState;
	}

	void aflensctrl::zoomOsdProcess(void *param)
	{
		prctl(PR_SET_NAME, "dome_zoomOsdProcess");
		aflensctrl *zoomOsdThread = static_cast<aflensctrl *>(param);
		zoomOsdThread->pztOsdProcessTask();
		return;
	}
	void aflensctrl::SetPresetNum(int num)
	{
		presetStatusValue = num;
		presetCallFlag = true;
	}
	
	void aflensctrl::SetPtzStateDisplayFlag()
	{
		mediaCutOsdCount = 30;
	}
	void aflensctrl::judgeOsdDisplayState(int status ,bool ValueFlag ,bool &DisplayFlag ,int &DisplayCount,bool presetFlag)
	{
		if(ValueFlag == true)
		{
			if(status == 4)
			{
				DisplayFlag = false;
			}
			else
			{
				DisplayFlag = true;
			}
			DisplayCount = 0;
		}
		else
		{
			if(status == 0)//2s
			{
				
				if(DisplayCount >= 20)
				{
					DisplayCount = 20;
					DisplayFlag = false;
				}
				else
				{
					DisplayFlag = true;
				}
			}
			if(status == 1)//5s
			{
				
				if(DisplayCount >= 50)
				{
					DisplayCount = 50;
					DisplayFlag = false;
				}
				else
				{
					DisplayFlag = true;
				}
			}
			if(status == 2)//2s,5s,10s
			{
				
				if(DisplayCount >= 100)
				{
					DisplayCount = 100;
					DisplayFlag = false;
				}
				else
				{
					DisplayFlag = true;
				}
			}
			if(status == 3)
			{
				DisplayFlag = true;
			}
			if(status == 4)
			{
				DisplayFlag = false;
			}
			
			if(presetFlag == true)
			{
				if(presetStatusValue == 0)
				{
					DisplayFlag = false;
				}
				else if(presetStatusValue > 0)
				{
					IpcSysJsonPara::PTZ_INFO_S pPtzParam{};
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
					
					if(pPtzParam.preset_point[presetStatusValue - 1].PresetBusy == 0)
					{
						DisplayFlag = false;
					}
				}
			}
			
		}
	}
	void aflensctrl::pztOsdProcessTask()
	{
		int displayFactor = -1;
		int displayPosAngleH = -1;	
		int displayPosAngleV = -1;	
		
		int  zoomDisplayCount = 0; 
		int  panTiltDisplayCount = 0; 
		int  presetDisplayCount = 0; 
		
		bool pztOsdZoomDisplayFlag = false; 
		bool pztOsdPanTiltDisplayFlag = false; 
		bool pztOsdPresetDisplayFlag = false; 
		
		bool zoomValueFlag = false; 
		bool panTiltValueFlag = false; 
		bool presetValueFlag = false; 
		
		bool zoomDisplayFlag = false; 
		bool panTiltDisplayFlag = false; 
		bool presetDisplayFlag = false; 

		int previousZoomStatus = -1;
		int previousPanTiltStatus = -1;
		int previousPresetStatus = -1;
		bool otherStatusToAlwaysOpen = false; 

		m_ctrOsdStatus(mediaStartZoomOsdFg_0, nullptr);
		while (1)
		{
			int factor = 0;
			int posAngleH = 0;	
			int posAngleV = 0;	
			int presetNum = 0;

			
			DomePosRadInfo_T stPosInfo;
			CIntfDomeManage::Instance()->TakeDomePosRadInfo(stPosInfo);

			posAngleH = (int)(stPosInfo.posRadh * 180/3.14);
			posAngleV = (int)(stPosInfo.posRadv * 180/3.14);
			factor    = domemanage::Instance()->GetOpticAndDigitalZoom();
			presetNum = presetStatusValue ;

			
			if(displayPosAngleH != posAngleH || displayPosAngleV != posAngleV)
			{
				panTiltValueFlag = true;
			}
			else
			{
				panTiltValueFlag = false;
			}
			
			if(presetCallFlag == true)
			{
				presetCallFlag = false;
				presetValueFlag = true;
			}
			else
			{
				presetValueFlag = false;
			}
			
			if(factor != displayFactor || m_eZoomOsdState == ZOOM_OSD_DISPLAY_START)
			{
				zoomValueFlag = true;
			}
			else
			{
				zoomValueFlag = false;
			}
			
			const IpcSysJsonPara::Ptz_Set_t* pstPtzSet = NULL;
			GetStructPtrM(pstPtzSet, IpcSysJsonPara::Ptz_Set_t, IpcSysJsonPara::TYPE_PTZ_SETING);
			
			judgeOsdDisplayState(pstPtzSet->ZoomStatus ,zoomValueFlag ,zoomDisplayFlag ,zoomDisplayCount);
			
			judgeOsdDisplayState(pstPtzSet->PanTiltStatus ,panTiltValueFlag ,panTiltDisplayFlag ,panTiltDisplayCount);
			
			judgeOsdDisplayState(pstPtzSet->PresetStatus ,presetValueFlag ,presetDisplayFlag ,presetDisplayCount,true);

			if((pstPtzSet->ZoomStatus == 3 && previousZoomStatus != 3) || (pstPtzSet->PanTiltStatus == 3 && previousPanTiltStatus != 3) || \
				(pstPtzSet->PresetStatus == 3 && previousPresetStatus != 3))
			{
				otherStatusToAlwaysOpen = true;
			}
			else
			{
				otherStatusToAlwaysOpen = false;
			}
			previousZoomStatus = pstPtzSet->ZoomStatus;
			previousPanTiltStatus = pstPtzSet->PanTiltStatus;
			previousPresetStatus = pstPtzSet->PresetStatus;

			
			char display[56] = {0};

			if(zoomDisplayFlag == true && panTiltDisplayFlag == false && presetDisplayFlag == false)
			{
				rs_sprintf_s(display, sizeof(display), "                Z%03d        ",factor);
			}
			else if(zoomDisplayFlag == false && panTiltDisplayFlag == true && presetDisplayFlag == false)
			{
				rs_sprintf_s(display, sizeof(display), "P%03d:T%03d                ",posAngleH,posAngleV);
			}
			else if(zoomDisplayFlag == false && panTiltDisplayFlag == false && presetDisplayFlag == true)
			{
				rs_sprintf_s(display, sizeof(display), "                        PRESET:%d",presetNum);
			}
			else if(zoomDisplayFlag == true && panTiltDisplayFlag == true && presetDisplayFlag == false)
			{
				rs_sprintf_s(display, sizeof(display), "P%03d:T%03d  Z%03d        ",posAngleH,posAngleV,factor);
			}
			else if(zoomDisplayFlag == true && panTiltDisplayFlag == false && presetDisplayFlag == true)
			{
				rs_sprintf_s(display, sizeof(display), "                Z%03d  PRESET:%d",factor,presetNum);
			}
			else if(zoomDisplayFlag == false && panTiltDisplayFlag == true && presetDisplayFlag == true)
			{
				rs_sprintf_s(display, sizeof(display), "P%03d:T%03d        PRESET:%d",posAngleH,posAngleV,presetNum);
			}
			else if(zoomDisplayFlag == true && panTiltDisplayFlag == true && presetDisplayFlag == true)
			{
				rs_sprintf_s(display, sizeof(display), "P%03d:T%03d  Z%03d  PRESET:%d",posAngleH,posAngleV,factor,presetNum);
			}
			else if(zoomDisplayFlag == false && panTiltDisplayFlag == false && presetDisplayFlag == false)
			{
				rs_sprintf_s(display, sizeof(display), "                                                     ");
			}

			if((zoomValueFlag || panTiltValueFlag || presetValueFlag) || (pztOsdZoomDisplayFlag && zoomDisplayFlag == false) || \
				(pztOsdPanTiltDisplayFlag && panTiltDisplayFlag == false) || (pztOsdPresetDisplayFlag && presetDisplayFlag == false) || (otherStatusToAlwaysOpen == true))
			{
				m_ctrOsdStatus(mediaUpTextZoomOsdFg_1, display);
			}

			
			if(mediaCutOsdCount > 0)
			{
				if(mediaCutOsdCount == 1)
				{
					m_ctrOsdStatus(mediaUpTextZoomOsdFg_1, display);
				}
				--mediaCutOsdCount;
			}

			if(zoomDisplayFlag == true)
			{
				pztOsdZoomDisplayFlag = true;
			}
			else
			{
				pztOsdZoomDisplayFlag = false;
			}
			
			if(panTiltDisplayFlag == true)
			{
				pztOsdPanTiltDisplayFlag = true;
			}
			else
			{
				pztOsdPanTiltDisplayFlag = false;
			}
			
			if(presetDisplayFlag == true)
			{
				pztOsdPresetDisplayFlag = true;
			}
			else
			{
				pztOsdPresetDisplayFlag = false;
			}

			
			{
				displayFactor = factor;
				displayPosAngleH = posAngleH;
				displayPosAngleV = posAngleV;
			}

			
			
			if(zoomValueFlag == false && pztOsdZoomDisplayFlag == true)
			{
				const IpcSysJsonPara::Ptz_Set_t* pstPtzSet = NULL;
				GetStructPtrM(pstPtzSet, IpcSysJsonPara::Ptz_Set_t, IpcSysJsonPara::TYPE_PTZ_SETING);
				if(pstPtzSet->ZoomStatus == 0 || pstPtzSet->ZoomStatus == 1 || pstPtzSet->ZoomStatus == 2)//2s
				{
					++zoomDisplayCount;
				}
			}

			
			if(panTiltValueFlag == false && pztOsdPanTiltDisplayFlag == true)
			{
				const IpcSysJsonPara::Ptz_Set_t* pstPtzSet = NULL;
				GetStructPtrM(pstPtzSet, IpcSysJsonPara::Ptz_Set_t, IpcSysJsonPara::TYPE_PTZ_SETING);
				if(pstPtzSet->PanTiltStatus == 0 || pstPtzSet->PanTiltStatus == 1 || pstPtzSet->PanTiltStatus == 2)//2s
				{
					++panTiltDisplayCount;
				}
			}

			
			if(presetValueFlag == false && pztOsdPresetDisplayFlag == true)
			{
				const IpcSysJsonPara::Ptz_Set_t* pstPtzSet = NULL;
				GetStructPtrM(pstPtzSet, IpcSysJsonPara::Ptz_Set_t, IpcSysJsonPara::TYPE_PTZ_SETING);
				if(pstPtzSet->PresetStatus == 0 || pstPtzSet->PresetStatus == 1 || pstPtzSet->PresetStatus == 2)//2s
				{
					++presetDisplayCount;
				}
			}
			
			domeglobal::msleep_for(100);
		}
	}

	void aflensctrl::ZoomFocusControl(DOME_OPERA_CTRL_CMD_E cmd, int pos)
	{
		afopera::SetZoomAndFocus(cmd, pos);

		if (cmd == DOME_OPERA_CTRLENS_FOCUS_ZOOMIN || cmd == DOME_OPERA_CTRLENS_FOCUS_ZOOMOUT)
		{
			setZoomOsdState(ZOOM_OSD_DISPLAY_START);
		}
		else if (cmd == DOME_OPERA_CTRLENS_FOCUS_ZOOMPOSITION)
		{
			setZoomOsdState(ZOOM_OSD_DISPLAY_ONCE);
		}
		else if (cmd == DOME_OPERA_CTRLENS_FOCUS_STOP || cmd == DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP || cmd == DOME_OPERA_CTRLENS_FOCUS_FOCUSSTOP)
		{
			setZoomOsdState(ZOOM_OSD_DISPLAY_STOP);
		}
	}

	void aflensctrl::ptz_GetZoomValue(int &zoom)
	{
		afopera::GetZoomValue(zoom);
	}

	
	void aflensctrl::CalibrateCurve()
	{
		afopera::CheckCalibrateCurve();
	}

	void aflensctrl::ptz_GetFocusValue(int &focus)
	{
		afopera::GetFocusValue(focus);
	}

	
	void aflensctrl::GetCurrentPirisValue()
	{
		afopera::GetCurPirisValue();
	}

	void aflensctrl::ptz_PirisControl(int destPos)
	{
		afopera::SetPirisValue(destPos);
	}

	int aflensctrl::GetCurZoomOptimalPirisValue()
	{
		int curzoom = 0;
		ptz_GetZoomValue(curzoom);
		return GetOptimalPirisValue(curzoom);
	}

	// void aflensctrl::SetStopAutoFocus()
	// {
	// 	afopera::SetStopAutoFocus();
	// }

	// void aflensctrl::SetStartAutoFocus()
	// {
	// 	afopera::SetStartAutoFocus();
	// }

	void aflensctrl::SetAutoFocusMode(RSFOCUS_MODE_E mode)
	{
		afopera::SetAutoFocusMode(mode);
	}

	bool aflensctrl::GetMoveingFocus()
	{
		return afopera::checkMoveingFocus();
	}

	void aflensctrl::startZoomOsd()
	{
		if (!m_zoomOsdThread)
		{
			m_zoomOsdThread = std::make_shared<std::thread>(zoomOsdProcess, this);
		}
	}

	void aflensctrl::stopZoomOsd()
	{
		if (m_zoomOsdThread)
		{
			m_zoomOsdThread->join();
		}
		return;
	}
}