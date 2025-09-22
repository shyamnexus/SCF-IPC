#pragma once

#include "dome_common.h"
#include "dome_public.h"

namespace dome
{
	namespace domeinterface
	{

		namespace netinterface
		{
			typedef enum
			{
				PTZ_NO_CRUISE = 0,
				PTZ_MODE_WATCH_CRUISE = 1,
				PTZ_MODE_LINE_SCAN = 2,
				PTZ_MODE_TOUR = 3,
				PTZ_MODE_PATTERN_SCAN = 4,
				PTZ_MODE_AUTOSCAN = 5,
			} PTZ_CURRENT_CURISE_MODE_E;

			DOME_OPERA_CTRL_CMD_E rsprivate2Domecmd(const DOME_RSPRIVATE_CTRLCMD_E& eCmd, const DomeRsPrivateInfo_T *pstPtzInfo);
			DOME_OPERA_CTRL_CMD_E judgedetialcmd(const DOME_RSPRIVATE_CTRLCMD_E& rsCmd, const vector<DOME_OPERA_CTRL_CMD_E>& matchcmd, const DomeRsPrivateInfo_T *rsptz);
			int ctrPtzMode(const DOME_RSPRIVATE_CTRLCMD_E& eCmd, const DomeRsPrivateInfo_T *pstPtzInfo);
		}

		namespace onvifinterface
		{
			DOME_OPERA_CTRL_CMD_E onvif2Domecmd(const DOME_ONVIF_CTRLCMD_E& eCmd, const DomeRsOnvifInfo_T *pstPtzInfo);
			int ctrPtzMode(const DOME_ONVIF_CTRLCMD_E &eCmd, const DomeRsOnvifInfo_T *pstPtzInfo);
		}

		namespace httpapiinterface
		{
			DOME_OPERA_CTRL_CMD_E httpapi2Domecmd(const DOME_HTTPAPI_CTRLCMD_E& eCmd);
			int ctrPtzMode(const DOME_HTTPAPI_CTRLCMD_E &eCmd, const DomeRsHttpApiInfo_T *pstPtzInfo);
		}

		namespace irledinterface
		{
			int ctrIrledMode(int mode);
			int obtainIrledPhotoval(unsigned int& val);
		}

		namespace lensinterface
		{
			void markNotifyFunc(bool v);
			int ctrRefreshFpcus();
			float obtainCurZoomFocalLength();
			void getDisplayFactor(int &factor);
			void SetPtzStateDisplayFlag();
			int PTZ_GetCurZoomDisplayMultiple();
		}

		namespace irisinterface
		{
			int ctrPirisThread(bool bstart);
			int ctrPirisSize(DOME_IRIS_F_NO_E fno);
		}

		namespace ptztracking
		{
			void ctrUpPictureFlipStateInterface();
			void ctrSetPicInfoInterface(const int& resW, const int& resH);
			void ctrAutoTrackModeInterface(int smartType, bool needSetTrackPoint);
			void ctrManualTrackModeInterface(int x, int y, int w, int h);
			void ctrCancelTrackModeInterface();
			 
			void setSelfAdaptModeEnable(bool mode);
			 
			void setSelfAdaptMaxiMultiple(int multiple);
			 
			void setTrackingTime(unsigned int time);
			void callCatchAutoTrackObj(const CTRC_INT_TARGET_T& result_obj);
		}

		namespace maininterface
		{
			void obtainDomePosRadInfo(DomePosRadInfo_T& info);
			void obtainCurrentToOriginalRect(DomeRect_T &srcRect, DomeRect_T &dstRect);
			bool obtainIsBeltTimesCanUse();
			unsigned int obtainBeltTimesUsePercent();
			unsigned int obtainPointTimesNumUsePercent();
			void Init(const DomeInitArg_T& stDomeInitArg);
			void deInit();
			void InitTracking();
			int  startUpgradeMcu();
			void saveMcuUpgradeData(const char *updata, int dataLen);
			void controlDome(const DOME_OPERA_CTRL_CMD_E& cmd, int arg1, int arg2);
			void PTZ_NOMCU_SavePrivacyZonePara(int index, int X,int Y,int Width,int Height);
			void PTZ_NOMCU_PrivacyZoneProcess(int index, int& X, int& Y, int& Width, int& Height);
			void PTZ_Save3dintelligentZonePara(int index, Point_t *pZonePoint, int intelligentType, int ruleLine, int scene);
			void PTZ_CoverRefreshDisplayFactor();
			const std::string& getDomeMcuVesion();
			void ctrlDomeWatchMode(WatchModeCtrlFg_E value);
			void SetDigitalZoomRate(int digitalRatio);
			void SetScheduledTasksInterruptFlag(int interruptFlag);
			void OpenPtzLinkageFlag(int linkageName,int linkageNum);
			void ClosePtzLinkageFlag();
			bool GetReturnPtzLinkagePresetStatusFlag();
			void GetCurDigitalMultiple(int &multiple);
			int mcuParaImportData(const char *data, int dataLen);
			void CtrlDomePrivatePoint(DOME_PRIVATE_POINTCTRL_E type, int index);
		}
	}
}
