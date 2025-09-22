#pragma once

#include "dome_public.h"
#ifdef __RS_DOME__
#include "dome_manage.h"
#include "dome_interface.h"
#endif

#include <memory>
#include <assert.h>


namespace dome
{
    namespace domepublic
    {
        class domectrlCore : public CDomeSingleton<domectrlCore>
        {
        public:
            static void markNotifyFuncToRsFcus(bool v);
        public:
            void InitDome(const DomeInitArg_T &stDomeInitArg);
            void InitDomeTracking();
            void deInitdome();
            void TakeDomePosRadInfo(DomePosRadInfo_T &info);
            void TakeCurrentToOriginalRect(DomeRect_T &srcRect, DomeRect_T &dstRect);
            bool IsBeltTimesCanUse();
            unsigned int TakeBeltTimesUsePercent();
            unsigned int TakePointTimesNumUsePercent();
            int CtrPirisThread(bool bstart);
            int CtrPirisSize(DOME_IRIS_F_NO_E fno);
            int CtrRefreshFpcus();
            float TakeCurZoomFocalLength();
            int CtrIrledMode(int mode);
            int TakeIrledPhotoval(unsigned int &val);
            int CtrPtzMode(const DOME_RSPRIVATE_CTRLCMD_E &eCmd, const DomeRsPrivateInfo_T *pstPtzInfo);
            int CtrPtzMode(const DOME_ONVIF_CTRLCMD_E &eCmd, const DomeRsOnvifInfo_T *pstPtzInfo);
            int CtrPtzMode(const DOME_HTTPAPI_CTRLCMD_E &eCmd, const DomeRsHttpApiInfo_T *pstPtzInfo);
            int CtrUpgradeMcu();
            void TakeMcuUpgradeData(const char *updata, int dataLen);
            int TakeMcuParaImportData(const char *data, int dataLen);
            void resetDomeMcu();
            const std::string& getDomeMcuVesion();
            void callFuncCatchAutoTrackObj(const CTRC_INT_TARGET_T &result_obj);
            void ctrUpPictureFlipState();
            void ctrSetPicInfo(const int &resW, const int &resH);
            void ctrAutoTrackMode(int smartType, bool needSetTrackPoint);
            void ctrManualTrackMode(int x, int y, int w, int h);
            void ctrCancelTrackMode();
			 
			void setSelfAdaptModeEnable(bool mode);
			 
			void setSelfAdaptMaxiMultiple(int multiple);
			 
			void setTrackingTime(unsigned int time);
			 
			void getDisplayFactor(int &factor);
             
            int PTZ_GetCurZoomDisplayMultiple();
			 
			void SetPtzStateDisplayFlag();
			void SetDigitalZoomRate(int digitalRatio);
			void SetScheduledTasksInterruptFlag(int interruptFlag);
            void OpenPtzLinkageFlag(int linkageName,int linkageNum);
	        void ClosePtzLinkageFlag();
            bool GetReturnPtzLinkagePresetStatusFlag();
            void GetCurDigitalMultiple(int &multiple);
            void PTZ_NOMCU_SavePrivacyZonePara(int index, int X,int Y,int Width,int Height);
            void PTZ_NOMCU_PrivacyZoneProcess(int index, int& X, int& Y, int& Width, int& Height);
            void PTZ_Save3dintelligentZonePara(int index, Point_t *pZonePoint, int intelligentType, int ruleLine, int scene);
            void PTZ_CoverRefreshDisplayFactor();
            void CtrlDomeWatchMode(WatchModeCtrlFg_E value);
            void CtrlDomePrivatePoint(DOME_PRIVATE_POINTCTRL_E type, int index);
            explicit domectrlCore();
            domectrlCore(const domectrlCore&c) = delete;
            explicit domectrlCore(domectrlCore&&c) = default;
            domectrlCore& operator=(const domectrlCore&c) = delete;
            domectrlCore& operator=(domectrlCore&&c) = default;
            ~domectrlCore();
        private:
            class domectrl;
            std::unique_ptr<domectrl> m_impl;
        public:
            void swap(domectrlCore& srcr_ef)
            {
                // std::unique_ptr<domectrl> tmp_ptr = std::move(dst_ref);
                // dst_ref = std::move(srcr_ef);
                // srcr_ef = std::move(tmp_ptr);
                std::swap(this->m_impl, srcr_ef.m_impl);
            }
        };

        void swap(domectrlCore& dst_ref, domectrlCore& srcr_ef);

    }
}