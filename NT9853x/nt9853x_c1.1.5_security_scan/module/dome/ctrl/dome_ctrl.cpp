#include "dome_ctrl.h"


namespace dome
{
    namespace domepublic
    {
        class domectrlCore::domectrl
        {
        public:
            void _InitDome(const DomeInitArg_T &stDomeInitArg);
            void _InitDomeTracking();
            void _deInitdome();
            void _TakeDomePosRadInfo(DomePosRadInfo_T &info);
            void _TakeCurrentToOriginalRect(DomeRect_T &srcRect, DomeRect_T &dstRect);
            bool _IsBeltTimesCanUse();
            unsigned int _TakeBeltTimesUsePercent();
            unsigned int _TakePointTimesNumUsePercent();
            int _CtrPirisThread(bool bstart);
            int _CtrPirisSize(DOME_IRIS_F_NO_E fno);
            int _CtrRefreshFpcus();
            float _TakeCurZoomFocalLength();
            int _CtrIrledMode(int mode);
            int _TakeIrledPhotoval(unsigned int &val);
            int _CtrPtzMode(const DOME_RSPRIVATE_CTRLCMD_E &eCmd, const DomeRsPrivateInfo_T *pstPtzInfo);
            int _CtrPtzMode(const DOME_ONVIF_CTRLCMD_E &eCmd, const DomeRsOnvifInfo_T *pstPtzInfo);
            int _CtrPtzMode(const DOME_HTTPAPI_CTRLCMD_E &eCmd, const DomeRsHttpApiInfo_T *pstPtzInfo);
            int _CtrUpgradeMcu();
            void _TakeMcuUpgradeData(const char *updata, int dataLen);
            int _TakeMcuParaImportData(const char *data, int dataLen);
            void _resetDomeMcu();
            const std::string& _getDomeMcuVesion();
            void _callFuncCatchAutoTrackObj(const CTRC_INT_TARGET_T &result_obj);
            void _ctrUpPictureFlipState();
            void _ctrSetPicInfo(const int &resW, const int &resH);
            void _ctrAutoTrackMode(int smartType, bool needSetTrackPoint);
            void _ctrManualTrackMode(int x, int y, int w, int h);
            void _ctrCancelTrackMode();
			 
			void _setSelfAdaptModeEnable(bool mode);
			 
			void _setSelfAdaptMaxiMultiple(int multiple);
			 
			void _setTrackingTime(unsigned int time);
			void _getDisplayFactor(int &factor);
            int _PTZ_GetCurZoomDisplayMultiple();
			void _SetPtzStateDisplayFlag();
            void _PTZ_NOMCU_SavePrivacyZonePara(int index, int X,int Y,int Width,int Height);
            void _PTZ_NOMCU_PrivacyZoneProcess(int index, int& X, int& Y, int& Width, int& Height);
            void _PTZ_Save3dintelligentZonePara(int index, Point_t *pZonePoint, int intelligentType, int ruleLine, int scene);
            void _PTZ_CoverRefreshDisplayFactor();
            void _CtrlDomeWatchMode(WatchModeCtrlFg_E value);
            void _MarkNotifyFuncToRsFcus(bool v);
			void _SetDigitalZoomRate(int digitalRatio);
			void _SetScheduledTasksInterruptFlag(int interruptFlag);
            void _OpenPtzLinkageFlag(int linkageName,int linkageNum);
            void _ClosePtzLinkageFlag();
            bool _GetReturnPtzLinkagePresetStatusFlag();
            void _GetCurDigitalMultiple(int &multiple);
            void _CtrlDomePrivatePoint(DOME_PRIVATE_POINTCTRL_E type, int index);
        public:
            domectrl(/* args */):binitMode(false)
            {}
            ~domectrl()
            {}
        private:
            bool binitMode{};
        };
    }

    namespace domepublic
    {
        domectrlCore::domectrlCore():m_impl(std::make_unique<domectrl>())
        {}

        domectrlCore::~domectrlCore()
        {}

        void domectrlCore::InitDome(const DomeInitArg_T &stDomeInitArg) { return m_impl->_InitDome(stDomeInitArg); }
        void domectrlCore::InitDomeTracking() { return m_impl->_InitDomeTracking(); }
        void domectrlCore::deInitdome() { return m_impl->_deInitdome(); }
        void domectrlCore::TakeDomePosRadInfo(DomePosRadInfo_T &info) { return m_impl->_TakeDomePosRadInfo(info); }
        void domectrlCore::TakeCurrentToOriginalRect(DomeRect_T &srcRect, DomeRect_T &dstRect) { return m_impl->_TakeCurrentToOriginalRect(srcRect, dstRect); }
        void domectrlCore::TakeMcuUpgradeData(const char *updata, int dataLen) { return m_impl->_TakeMcuUpgradeData(updata, dataLen); }
        int domectrlCore::TakeMcuParaImportData(const char *data, int dataLen) { return m_impl->_TakeMcuParaImportData(data, dataLen); }
        void domectrlCore::resetDomeMcu() { return m_impl->_resetDomeMcu(); }
        const std::string& domectrlCore::getDomeMcuVesion() { return m_impl->_getDomeMcuVesion(); }
        void domectrlCore::callFuncCatchAutoTrackObj(const CTRC_INT_TARGET_T &result_obj) { return m_impl->_callFuncCatchAutoTrackObj(result_obj); }
        void domectrlCore::ctrUpPictureFlipState() { return m_impl->_ctrUpPictureFlipState(); };
        void domectrlCore::ctrSetPicInfo(const int &resW, const int &resH) { return m_impl->_ctrSetPicInfo(resW, resH); }
        void domectrlCore::ctrAutoTrackMode(int smartType, bool needSetTrackPoint) { return m_impl->_ctrAutoTrackMode(smartType, needSetTrackPoint); }
        void domectrlCore::ctrManualTrackMode(int x, int y, int w, int h) { return m_impl->_ctrManualTrackMode(x, y, w, h); }
        void domectrlCore::ctrCancelTrackMode() { return m_impl->_ctrCancelTrackMode(); }
		void domectrlCore::setSelfAdaptModeEnable(bool mode) { return m_impl->_setSelfAdaptModeEnable(mode); }
		void domectrlCore::setSelfAdaptMaxiMultiple(int multiple) { return m_impl->_setSelfAdaptMaxiMultiple(multiple); }
		void domectrlCore::setTrackingTime(unsigned int time) { return m_impl->_setTrackingTime(time); }
		void domectrlCore::getDisplayFactor(int &factor) { return m_impl->_getDisplayFactor(factor); }
        int domectrlCore::PTZ_GetCurZoomDisplayMultiple(){return m_impl->_PTZ_GetCurZoomDisplayMultiple();}
		void domectrlCore::SetPtzStateDisplayFlag() { return m_impl->_SetPtzStateDisplayFlag(); }
		void domectrlCore::SetDigitalZoomRate(int digitalRatio) {return m_impl->_SetDigitalZoomRate(digitalRatio);}
		void domectrlCore::SetScheduledTasksInterruptFlag(int interruptFlag) {return m_impl->_SetScheduledTasksInterruptFlag(interruptFlag);}
        void domectrlCore::OpenPtzLinkageFlag(int linkageName,int linkageNum) {return m_impl->_OpenPtzLinkageFlag(linkageName,linkageNum);}
        void domectrlCore::ClosePtzLinkageFlag() {return m_impl->_ClosePtzLinkageFlag();}
        bool domectrlCore::GetReturnPtzLinkagePresetStatusFlag() {return m_impl->_GetReturnPtzLinkagePresetStatusFlag();}
        void domectrlCore::GetCurDigitalMultiple(int &multiple) {return m_impl->_GetCurDigitalMultiple(multiple);}
        void domectrlCore::PTZ_NOMCU_SavePrivacyZonePara(int index, int X, int Y, int Width, int Height) { return m_impl->_PTZ_NOMCU_SavePrivacyZonePara(index, X, Y, Width, Height); }
        void domectrlCore::PTZ_NOMCU_PrivacyZoneProcess(int index, int& X, int& Y, int& Width, int& Height) { return m_impl->_PTZ_NOMCU_PrivacyZoneProcess(index, X, Y, Width, Height); }
        void domectrlCore::PTZ_Save3dintelligentZonePara(int index, Point_t *pZonePoint, int intelligentType, int ruleLine, int scene) { return m_impl->_PTZ_Save3dintelligentZonePara(index, pZonePoint, intelligentType, ruleLine, scene); }
        void domectrlCore::PTZ_CoverRefreshDisplayFactor() { return m_impl->_PTZ_CoverRefreshDisplayFactor(); }
        void domectrlCore::CtrlDomeWatchMode(WatchModeCtrlFg_E value) {m_impl->_CtrlDomeWatchMode(value);}
        int domectrlCore::CtrPirisThread(bool bstart) { return m_impl->_CtrPirisThread(bstart); }
        int domectrlCore::CtrPirisSize(DOME_IRIS_F_NO_E fno) { return m_impl->_CtrPirisSize(fno); }
        int domectrlCore::CtrRefreshFpcus() { return m_impl->_CtrRefreshFpcus(); }
        int domectrlCore::CtrIrledMode(int mode) { return m_impl->_CtrIrledMode(mode); }
        int domectrlCore::TakeIrledPhotoval(unsigned int &val) { return m_impl->_TakeIrledPhotoval(val); }
        int domectrlCore::CtrPtzMode(const DOME_RSPRIVATE_CTRLCMD_E &eCmd, const DomeRsPrivateInfo_T *pstPtzInfo) { return m_impl->_CtrPtzMode(eCmd, pstPtzInfo); }
        int domectrlCore::CtrPtzMode(const DOME_ONVIF_CTRLCMD_E &eCmd, const DomeRsOnvifInfo_T *pstPtzInfo) { return m_impl->_CtrPtzMode(eCmd, pstPtzInfo); }
        int domectrlCore::CtrPtzMode(const DOME_HTTPAPI_CTRLCMD_E &eCmd, const DomeRsHttpApiInfo_T *pstPtzInfo) { return m_impl->_CtrPtzMode(eCmd, pstPtzInfo); }
        int domectrlCore::CtrUpgradeMcu() { return m_impl->_CtrUpgradeMcu(); }
        bool domectrlCore::IsBeltTimesCanUse() { return m_impl->_IsBeltTimesCanUse(); }
        unsigned int domectrlCore::TakeBeltTimesUsePercent() { return m_impl->_TakeBeltTimesUsePercent(); }
        unsigned int domectrlCore::TakePointTimesNumUsePercent() { return m_impl->_TakePointTimesNumUsePercent(); }
        void domectrlCore::markNotifyFuncToRsFcus(bool v){return domectrlCore::Instance()->m_impl->_MarkNotifyFuncToRsFcus(v);}
        void domectrlCore::CtrlDomePrivatePoint(DOME_PRIVATE_POINTCTRL_E type, int index) { return m_impl->_CtrlDomePrivatePoint(type, index); }

        float domectrlCore::TakeCurZoomFocalLength() { return m_impl->_TakeCurZoomFocalLength(); }
        //std::shared_ptr<domectrlBase> domectrlCore::ptrObj;

        void swap(domectrlCore& dst_ref, domectrlCore& srcr_ef)
        {
            dst_ref.swap(srcr_ef);
        }
    }
#ifdef __RS_DOME__
    namespace domepublic
    {
        void domectrlCore::domectrl::_InitDome(const DomeInitArg_T &stDomeInitArg)
        {
            domeinterface::maininterface::Init(stDomeInitArg);
            binitMode = true;
        }

        void domectrlCore::domectrl::_InitDomeTracking()
        {
            domeinterface::maininterface::InitTracking();
        }

        void domectrlCore::domectrl::_deInitdome()
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return;
            }
            DOMEDEBUG(DBG_LEVE_INFO, "OK!");
            domeinterface::maininterface::deInit();
        }

        void domectrlCore::domectrl::_TakeDomePosRadInfo(DomePosRadInfo_T &info)
        {
            if (!binitMode)
            {
                //DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return;
            }
            domeinterface::maininterface::obtainDomePosRadInfo(info);
        }

        void domectrlCore::domectrl::_TakeCurrentToOriginalRect(DomeRect_T &srcRect, DomeRect_T &dstRect)
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return;
            }
            domeinterface::maininterface::obtainCurrentToOriginalRect(srcRect, dstRect);
        }

        bool domectrlCore::domectrl::_IsBeltTimesCanUse()
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return 0;
            }
            return domeinterface::maininterface::obtainIsBeltTimesCanUse();
        }

        unsigned int domectrlCore::domectrl::_TakeBeltTimesUsePercent()
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return 0;
            }
            return domeinterface::maininterface::obtainBeltTimesUsePercent();
        }
        unsigned int domectrlCore::domectrl::_TakePointTimesNumUsePercent()
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return 0;
            }
            return domeinterface::maininterface::obtainPointTimesNumUsePercent();
        }
        

        int domectrlCore::domectrl::_CtrPirisThread(bool bstart)
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return 0;
            }
            return domeinterface::irisinterface::ctrPirisThread(bstart);
        }

        int domectrlCore::domectrl::_CtrPirisSize(DOME_IRIS_F_NO_E fno)
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return 0;
            }
            return domeinterface::irisinterface::ctrPirisSize(fno);
        }

        int domectrlCore::domectrl::_CtrRefreshFpcus()
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return 0;
            }
            return domeinterface::lensinterface::ctrRefreshFpcus();
        }

        float domectrlCore::domectrl::_TakeCurZoomFocalLength()
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return 0.0;
            }
            return domeinterface::lensinterface::obtainCurZoomFocalLength();
        }

        int domectrlCore::domectrl::_CtrIrledMode(int mode)
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return 0;
            }
            return domeinterface::irledinterface::ctrIrledMode(mode);
        }

        int domectrlCore::domectrl::_TakeIrledPhotoval(unsigned int &val)
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return 0;
            }
            return domeinterface::irledinterface::obtainIrledPhotoval(val);
        }

        int domectrlCore::domectrl::_CtrPtzMode(const DOME_RSPRIVATE_CTRLCMD_E &eCmd, const DomeRsPrivateInfo_T *pstPtzInfo)
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return 0;
            }
            return domeinterface::netinterface::ctrPtzMode(eCmd, pstPtzInfo);
        }

        int domectrlCore::domectrl::_CtrPtzMode(const DOME_ONVIF_CTRLCMD_E &eCmd, const DomeRsOnvifInfo_T *pstPtzInfo)
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return 0;
            }
            return domeinterface::onvifinterface::ctrPtzMode(eCmd, pstPtzInfo);
        }

        int domectrlCore::domectrl::_CtrPtzMode(const DOME_HTTPAPI_CTRLCMD_E &eCmd, const DomeRsHttpApiInfo_T *pstPtzInfo)
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return 0;
            }
            DOMEDEBUG(DBG_LEVE_ALWAYS, "eCmd=%d",eCmd);
            return domeinterface::httpapiinterface::ctrPtzMode(eCmd, pstPtzInfo);
        }

        int domectrlCore::domectrl::_CtrUpgradeMcu()
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return 0;
            }
            return domeinterface::maininterface::startUpgradeMcu();
        }

        void domectrlCore::domectrl::_TakeMcuUpgradeData(const char *updata, int dataLen)
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return;
            }
            domeinterface::maininterface::saveMcuUpgradeData(updata, dataLen);
        }

        int domectrlCore::domectrl::_TakeMcuParaImportData(const char *data, int dataLen)
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return -1;
            }
            return domeinterface::maininterface::mcuParaImportData(data, dataLen);
        }

        void domectrlCore::domectrl::_resetDomeMcu()
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return;
            }
            domeinterface::maininterface::controlDome(DOME_OPERA_PTZCTR_RESET, 0, 0);
        }

        const std::string& domectrlCore::domectrl::_getDomeMcuVesion()
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
            }
            return domeinterface::maininterface::getDomeMcuVesion();
        }

        void domectrlCore::domectrl::_callFuncCatchAutoTrackObj(const CTRC_INT_TARGET_T &result_obj)
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return;
            }
            domeinterface::ptztracking::callCatchAutoTrackObj(result_obj);
        }

        void domectrlCore::domectrl::_ctrUpPictureFlipState()
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return;
            }
            domeinterface::ptztracking::ctrUpPictureFlipStateInterface();
        }

        void domectrlCore::domectrl::_ctrSetPicInfo(const int &resW, const int &resH)
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return;
            }
            domeinterface::ptztracking::ctrSetPicInfoInterface(resW, resH);
        }

        void domectrlCore::domectrl::_ctrAutoTrackMode(int smartType, bool needSetTrackPoint)
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return;
            }
            domeinterface::ptztracking::ctrAutoTrackModeInterface(smartType, needSetTrackPoint);
        }

        void domectrlCore::domectrl::_ctrManualTrackMode(int x, int y, int w, int h)
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return;
            }
            domeinterface::ptztracking::ctrManualTrackModeInterface(x, y, w, h);
        }

        void domectrlCore::domectrl::_ctrCancelTrackMode()
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return;
            }
            domeinterface::ptztracking::ctrCancelTrackModeInterface();
        }

		void domectrlCore::domectrl::_setSelfAdaptModeEnable(bool mode)
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return;
            }
            domeinterface::ptztracking::setSelfAdaptModeEnable(mode);
        }

		void domectrlCore::domectrl::_setSelfAdaptMaxiMultiple(int multiple)
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return;
            }
            domeinterface::ptztracking::setSelfAdaptMaxiMultiple(multiple);
        }

		void domectrlCore::domectrl::_setTrackingTime(unsigned int time)
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return;
            }
            domeinterface::ptztracking::setTrackingTime(time);
        }

		void domectrlCore::domectrl::_getDisplayFactor(int &factor)
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return;
            }
            domeinterface::lensinterface::getDisplayFactor(factor);
        }

        int domectrlCore::domectrl::_PTZ_GetCurZoomDisplayMultiple()
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return -1;
            }
            return domeinterface::lensinterface::PTZ_GetCurZoomDisplayMultiple();
        }

		void domectrlCore::domectrl::_SetPtzStateDisplayFlag()
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return;
            }
            domeinterface::lensinterface::SetPtzStateDisplayFlag();
        }

		void domectrlCore::domectrl::_SetDigitalZoomRate(int digitalRatio)
        {
            domeinterface::maininterface::SetDigitalZoomRate(digitalRatio);
        }

		void domectrlCore::domectrl::_SetScheduledTasksInterruptFlag(int interruptFlag)
        {
            domeinterface::maininterface::SetScheduledTasksInterruptFlag(interruptFlag);
        }

        void domectrlCore::domectrl::_OpenPtzLinkageFlag(int linkageName,int linkageNum)
        {
            domeinterface::maininterface::OpenPtzLinkageFlag(linkageName,linkageNum);
        }

        void domectrlCore::domectrl::_ClosePtzLinkageFlag()
        {
            domeinterface::maininterface::ClosePtzLinkageFlag();
        }

        bool domectrlCore::domectrl::_GetReturnPtzLinkagePresetStatusFlag()
        {
            return domeinterface::maininterface::GetReturnPtzLinkagePresetStatusFlag();
        }

        void domectrlCore::domectrl::_GetCurDigitalMultiple(int &multiple)
        {
            domeinterface::maininterface::GetCurDigitalMultiple(multiple);
        }

        void domectrlCore::domectrl::_PTZ_NOMCU_SavePrivacyZonePara(int index, int X,int Y,int Width,int Height)
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return;
            }
            domeinterface::maininterface::PTZ_NOMCU_SavePrivacyZonePara(index, X, Y, Width, Height);
        }

        void domectrlCore::domectrl::_PTZ_NOMCU_PrivacyZoneProcess(int index, int& X, int& Y, int& Width, int& Height)
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return;
            }
            domeinterface::maininterface::PTZ_NOMCU_PrivacyZoneProcess(index, X, Y, Width, Height);
        }

        void domectrlCore::domectrl::_PTZ_Save3dintelligentZonePara(int index, Point_t *pZonePoint, int intelligentType, int ruleLine, int scene)
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return;
            }
            domeinterface::maininterface::PTZ_Save3dintelligentZonePara(index, pZonePoint, intelligentType, ruleLine, scene);
        }
        

        void domectrlCore::domectrl::_PTZ_CoverRefreshDisplayFactor()
        {
            if (!binitMode)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "interface no init!!!");
                return;
            }
            domeinterface::maininterface::PTZ_CoverRefreshDisplayFactor();
        }
        void domectrlCore::domectrl::_CtrlDomeWatchMode(WatchModeCtrlFg_E value)
        {
            domeinterface::maininterface::ctrlDomeWatchMode(value);
        }

        void domectrlCore::domectrl::_MarkNotifyFuncToRsFcus(bool v)
        {
            domeinterface::lensinterface::markNotifyFunc(v);
        }

        void domectrlCore::domectrl::_CtrlDomePrivatePoint(DOME_PRIVATE_POINTCTRL_E type, int index)
        {
            domeinterface::maininterface::CtrlDomePrivatePoint(type, index);
        }

    }
#else
    namespace domepublic
    {
        void domectrlCore::domectrl::_InitDome(const DomeInitArg_T &stDomeInitArg) { ; }
        void domectrlCore::domectrl::_InitDomeTracking() { ; }
        void domectrlCore::domectrl::_deInitdome() { ; }
        void domectrlCore::domectrl::_TakeDomePosRadInfo(DomePosRadInfo_T &info) { ; }
        void domectrlCore::domectrl::_TakeCurrentToOriginalRect(DomeRect_T &srcRect, DomeRect_T &dstRect) { ; }
        void domectrlCore::domectrl::_TakeMcuUpgradeData(const char *updata, int dataLen) { ; }
        int domectrlCore::domectrl::_TakeMcuParaImportData(const char *data, int dataLen) { return 0; }
        void domectrlCore::domectrl::_resetDomeMcu() { ; }
        void domectrlCore::domectrl::_callFuncCatchAutoTrackObj(const CTRC_INT_TARGET_T &result_obj) { ; }
        void domectrlCore::domectrl::_ctrUpPictureFlipState() { ; };
        void domectrlCore::domectrl::_ctrSetPicInfo(const int &resW, const int &resH) { ; }
        void domectrlCore::domectrl::_ctrAutoTrackMode(int smartType, bool needSetTrackPoint) { ; }
        void domectrlCore::domectrl::_ctrManualTrackMode(int x, int y, int w, int h) { ; }
        void domectrlCore::domectrl::_ctrCancelTrackMode() { ; }
		void domectrlCore::domectrl::_setSelfAdaptModeEnable(bool mode) { ; }
		void domectrlCore::domectrl::_setSelfAdaptMaxiMultiple(int multiple) { ; }
		void domectrlCore::domectrl::_setTrackingTime(unsigned int time) { ; }
		void domectrlCore::domectrl::_getDisplayFactor(int &factor) { ; }
        int domectrlCore::domectrl::_PTZ_GetCurZoomDisplayMultiple(){ return 0; }
		void domectrlCore::domectrl::_SetPtzStateDisplayFlag() { ; }
        void domectrlCore::domectrl::_PTZ_NOMCU_SavePrivacyZonePara(int index, int X,int Y,int Width,int Height) { ; }
        void domectrlCore::domectrl::_PTZ_NOMCU_PrivacyZoneProcess(int index, int& X, int& Y, int& Width, int& Height) { ; }
        void domectrlCore::domectrl::_PTZ_Save3dintelligentZonePara(int index, Point_t *pZonePoint, int intelligentType, int ruleLine, int scene) { ; }
        void domectrlCore::domectrl::_PTZ_CoverRefreshDisplayFactor(){ ; };
        int domectrlCore::domectrl::_CtrPirisThread(bool bstart) { return 0; }
        int domectrlCore::domectrl::_CtrPirisSize(DOME_IRIS_F_NO_E fno) { return 0; }
        int domectrlCore::domectrl::_CtrRefreshFpcus() { return 0; }
        int domectrlCore::domectrl::_CtrIrledMode(int mode) { return 0; }
        int domectrlCore::domectrl::_TakeIrledPhotoval(unsigned int &val) { return 0; }
        int domectrlCore::domectrl::_CtrPtzMode(const DOME_RSPRIVATE_CTRLCMD_E &eCmd, const DomeRsPrivateInfo_T *pstPtzInfo) { return 0; }
        int domectrlCore::domectrl::_CtrPtzMode(const DOME_ONVIF_CTRLCMD_E &eCmd, const DomeRsOnvifInfo_T *pstPtzInfo) { return 0; }
        int domectrlCore::domectrl::_CtrPtzMode(const DOME_HTTPAPI_CTRLCMD_E &eCmd, const DomeRsHttpApiInfo_T *pstPtzInfo) { return 0; }
        int domectrlCore::domectrl::_CtrUpgradeMcu() { return 0; }
        bool domectrlCore::domectrl::_IsBeltTimesCanUse() { return false; }
        unsigned int domectrlCore::domectrl::_TakeBeltTimesUsePercent() { return 0; }
        unsigned int domectrlCore::domectrl::_TakePointTimesNumUsePercent() { return 0; }
        float domectrlCore::domectrl::_TakeCurZoomFocalLength() { return 0; }
        const std::string& domectrlCore::domectrl::_getDomeMcuVesion() { static std::string std;return std; }
        void domectrlCore::domectrl::_CtrlDomeWatchMode(WatchModeCtrlFg_E value) {return;}
        void domectrlCore::domectrl::_MarkNotifyFuncToRsFcus(bool v) {return;}
		void domectrlCore::domectrl::_SetDigitalZoomRate(int digitalRatio) {return;}
		void domectrlCore::domectrl::_SetScheduledTasksInterruptFlag(int interruptFlag) {return;}
        void domectrlCore::domectrl::_OpenPtzLinkageFlag(int linkageName,int linkageNum) {return;}
        void domectrlCore::domectrl::_ClosePtzLinkageFlag() {return;}
        bool domectrlCore::domectrl::_GetReturnPtzLinkagePresetStatusFlag() {return false;}
        void domectrlCore::domectrl::_GetCurDigitalMultiple(int &multiple) {return;}
        void domectrlCore::domectrl::_CtrlDomePrivatePoint(DOME_PRIVATE_POINTCTRL_E type, int index) { ; }
        
    }
#endif
};
