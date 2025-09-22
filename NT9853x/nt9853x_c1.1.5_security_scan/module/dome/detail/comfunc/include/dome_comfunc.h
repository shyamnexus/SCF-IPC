#pragma once

#include "dome_common.h"

namespace dome
{
    namespace detail
    {
        class DomeComFunc
        {
        public:
            bool IsBeltOverTimes();
            void GetBeltTimesUsePercent(float &panBeltTimesUsePercent, float &tiltBeltTimesUsePercent);
            void refreshBeltTime(unsigned int panBeltTimesIncrement, unsigned int tiltBeltTimesIncrement);
            void CurrentToOriginalRect(DomeRect_T &srcRect, DomeRect_T &dstRect);
            void GetBeltTimes(unsigned int &panBeltTimes, unsigned int &tiltBeltTimes);
            void SetBeltTimes(const unsigned int &panBeltTimesMax, const unsigned int &tiltBeltTimesMax);
            void GetBeltTimesMax(unsigned int &panBeltTimesMax, unsigned int &tiltBeltTimesMax);
            void Save3dPrivacyZonePara(int index, int X, int Y, int Width, int Height);
            void PrivacyZoneProcess(int index, int& X, int& Y, int& Width, int& Height);
            void Save3dintelligentZonePara(int index, Point_t *pZonePoint, int intelligentType, int ruleLine, int scene);
            void CoverRefreshDisplayFactor();
            void BreakWatchMode();
            void CloseWatchMode();
            void CancelbreakWatchMode();
            void ContinuebreakWatchMode();
            void NoWaitBreakWatchMode();
            void SetTrackWatch(bool _b);
			void SetDigitalZoomCmd(int digitalCmd);
			void SetOpticalZoomFlag(bool opticalZoomFlag, const DomeRsHttpApiInfo_T *pstPtzInfo_t);
            void CloseDigitalZoom();
            void SetDigitalZoomArriveaSsignRate(int digitalZoomRate_t);
            void HandleTourDigitalZoomRate(int presetNum_t);
			void SetDigitalZoomEnable(int digitalRatio);
			 int GetCurDigitalMultiple();
			void SetInterruptCmdFlag(int interruptFlag);
            void OpenPtzLinkage(int linkageName,int linkageNum);
            void ClosePtzLinkage();
            bool GetReturnPtzLinkagePresetStatus();
            void SetAddrDial(unsigned char addrDial)
            {
                IpcSysJsonPara::Ptz_Set_t stPtzSet;
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SETING, stPtzSet);
                if (stPtzSet.UnitPtz[0].Number != addrDial)
                {
                    stPtzSet.UnitPtz[0].Number = addrDial;
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SETING, stPtzSet,true); 
                }
            }
        public:
            void InitBeltTimesHandle();
            void InitPermanentHandle(const std::function<void(void)>& _funcrecoverAction, bool _bsupportFan);
            void Init3DPrivateZone3dHandle( const std::function<void(DomePosRadInfo_T&)>& _getPosRadInfo,
                                            const std::function<float()>& _getZoomValue,
                                            const std::function<void(bool,int, DomeRect_T&)>& _upCoverCfgFromdome);
            void InitWatchModeHandle(   const std::function<void(DomeWatchModeStatus_T&)>&          _funcGetWatchStatusAction,
                                        const std::function<void(DOME_OPERA_CTRL_CMD_E,int,int)>&   _funcPtzctrolAction,
                                        const std::function<void(int&, unsigned char)>&             _funcClearWatchBreakFgAction);
            void InitDigitalZoomHandle(int SensorWidth,int SensorHeight,int digitalRatio);
			void InitScheduledTasksHandle();
            void InitPtzLinkageHandle(int ptzLinkageStatus);
            void Init3DIntelligentZone3dHandle( const std::function<void(DomePosRadInfo_T&)>& _getPosRadInfo,
                                                const std::function<float()>& _getZoomValue,
                                                const std::function<void(bool,int, Point_t *, int)>& _upIntelligentZoneCfgFromdome);
        public:
            struct permanentHandle;
            struct watchmodeHandle;
            struct beltTimes;
            struct privateZone3d;
            struct digitalZoom;
			struct scheduledTasks;
            struct ptzLinkage;
            struct intelligentzone3d;
        private:
            /* data */
            std::shared_ptr<beltTimes>       m_ptrBeltTimesHandle{};
            std::shared_ptr<permanentHandle> m_ptrPermanentHandle{};
            std::shared_ptr<watchmodeHandle> m_ptrWatchModeHandle{};
            std::shared_ptr<privateZone3d>   m_ptr3DPrivateZone3dHandle{};
            std::shared_ptr<digitalZoom>     m_ptrDigitalZoomHandle{};
			std::shared_ptr<scheduledTasks>  m_ptrScheduledTasksHandle{};
            std::shared_ptr<ptzLinkage>      m_ptrPtzLinkageHandle{};
            std::shared_ptr<intelligentzone3d> m_ptr3Dintelligentzone3dHandle{};

        public:
            DomeComFunc(/* args */);
            ~DomeComFunc();
        };
    }

}