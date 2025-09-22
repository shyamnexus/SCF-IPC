#pragma once

#include "dome_common.h"
// #include "dome_interface.h"
// #include "dome_comfunc.h"
// #include "dome_public.h"

extern int g_s32debugLeve;

namespace dome
{
    namespace detail
    {
        enum parmRecoverPtzFg
        {
            parmRecDefaultCruiseFg1 = 1,
            parmRecPresetCruiseFg2 = 2,
            parmRecWatchCruiseFg3 = 3,
            parmRecLineScanFg4 = 4,
            parmRecTourFg5 = 5,
            parmRecPatternScanFg6 = 6,
            parmRecAutoScanFg7 = 7,
        };

        enum parmCameraIrLedFg
        {
            parmCameraIrOffLedFg0 = 0,
            parmCameraIrOnLedFg1 = 1,
            parmCameraIrAutoLedFg2 = 2,
        };

        class domemanage : public CDomeSingleton<domemanage>
        {
        public:
            void init(const DomeInitArg_T& stDomeInitArg);
            void initTracking();
            void deinitPart();
            void sendCmdLine(const char* code);
            const DomeFuncSwitch_T& getSwitch() const;
        public:
            domemanage();
            ~domemanage();
        public:
            void ptz_GetPosRadInfo(DomePosRadInfo_T &posinfo);
            void ptz_SetPosRad(const double posRadh, const double posRadv);
            void ptz_ExchangeRect(DomeRect_T &srcRect, DomeRect_T &dstRect);
            void ptz_GetBeltTimesUsePercent(float& panBeltTimes,float& tiltBeltTimes);
            void privateZoneGetPosInfo(DomePosRadInfo_T &posinfo);
            void IntelligentZoneGetPosInfo(DomePosRadInfo_T &posinfo);  
            bool ptz_isBeltOverTimes();
            float ptz_GetZoomScale();
            void returnFirstPreset();
            void ptz_GetPosVal2Mem(int& posValh, int& posValv);
            void ptz_SetPosVal2Parm(const int posValh, const int posValv);
            bool ptz_GetPosVal2Parm(int& posValh, int& posValv);
        public:
            void setWatchTrack(bool _b);
            void acceptMcuUpradeData(const char *updata, int dataLen);
            int  acceptStartMcuUpgrade();
            int  acceptUpgradeStmImpl(const char *stmData, int stmDataLen);
            int  acceptMcuParaImportData(const char *data, int dataLen);
        public:
            const shared_ptr<DomeArgBase> controlDome(CONTROL_DOME_MODE_E mode, DOME_OPERA_CTRL_CMD_E cmd, const shared_ptr<DomeArgBase> ptrBaseArg);
        public:
            const DOME_MCY_TYPE_E& getMcuType()const;
            const DOME_DIMENSIONS_E& getMcuDimensions()const;
            const string& getMcuVer()const;
            const string& getMcuDate()const;
            const unsigned char& getMcuAddrDial()const;
            void GetBeltTimes(unsigned int &panBeltTimes, unsigned int &tiltBeltTimes);
            void GetBeltTimesMax(unsigned int &panBeltTimesMax, unsigned int &tiltBeltTimesMax);
            void SetBeltTimes(const unsigned int panBeltTimesMax, const unsigned int tiltBeltTimesMax);
            void Save3dPrivacyZonePara(int index, int X, int Y, int Width, int Height);
            void PrivacyZoneProcess(int index, int& X, int& Y, int& Width, int& Height);
            void Save3dintelligentZonePara(int index, Point_t *pZonePoint, int intelligentType, int ruleLine, int scene);
            void CoverRefreshDisplayFactor();
			void SetDigitalZoomCmd(int digitalCmd);
			void SetOpticalZoomFlag(bool opticalZoomFlag, const DomeRsHttpApiInfo_T *pstPtzInfo_t);
            void CloseDigitalZoom();
            void SetDigitalZoomArriveaSsignRate(int digitalZoomRate_t);
            void HandleTourDigitalZoomRate(int presetNum_t);
			void SetDigitalZoomEnable(int digitalRatio);
			 int GetCurDigitalMultiple();
             int GetOpticAndDigitalZoom();
			void SetInterruptCmdFlag(int interruptFlag);
            void OpenPtzLinkage(int linkageName,int linkageNum);
            void ClosePtzLinkage();
            bool GetReturnPtzLinkagePresetStatus();
            void CtrlWatchMode(WatchModeCtrlFg_E value);
            bool GetOperationState();
            void SetOperationState(bool state);
            bool GetAutoFocusState();
            void SetAutoFocusState(bool state);
            void ptzCmdStateProcess(DOME_OPERA_CTRL_CMD_E cmd);
            void CtrlPrivatePoint(DOME_PRIVATE_POINTCTRL_E type, int index);

        private:
            class impl;
            std::unique_ptr<impl> m_impl;
        };
    }
}

typedef dome::detail::domemanage domemanage;
