#include "dome_manage.h"
#include "dome_globaldata.h"
#include "dome_comfunc.h"
#include "lensctrl.h"
#include "dome_ptzctrl.h"
#include "dome_ptztrack.h"
#include "iris.h"
#include "irled.h"
#include "mcuupgrade.h"
#include "mcuprotocol.h"
#include "sensormanage.h"

namespace dome
{
    namespace detail
    {
        class domemanage::impl : public std::enable_shared_from_this<domemanage::impl>
        {
        public:
            impl()
            {
                pthread_rwlock_init(&m_posRadRwLock, NULL);
            }

            ~impl()
            {
                pthread_rwlock_destroy(&m_posRadRwLock);
            }
         public:
            void init(const DomeInitArg_T& stDomeInitArg);
            void initTracking();
            void deinitPart();
            void sendCmdLine(const char* code);
            const DomeFuncSwitch_T& getSwitch() const;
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
            void ptz_SetPosVal2Parm(const int posValh, const int posValv);
            void ptz_GetPosVal2Mem(int& posValh, int& posValv);
            bool ptz_GetPosVal2Parm(int& posValh, int& posValv);
			bool GetOperationState();
			void SetOperationState(bool state);
			bool GetAutoFocusState();
			void SetAutoFocusState(bool state);
			void ptzCmdStateProcess(DOME_OPERA_CTRL_CMD_E cmd);

        public:
            void setWatchTrack(bool _b);
            void acceptMcuUpradeData(const char *updata, int dataLen);
            int  acceptStartMcuUpgrade();
            int  acceptUpgradeStmImpl(const char *stmData, int stmDataLen);
            int  acceptMcuParaImportData(const char *data, int dataLen);
        public:
            shared_ptr<DomeArgBase> controlDome(CONTROL_DOME_MODE_E mode, DOME_OPERA_CTRL_CMD_E cmd, const shared_ptr<DomeArgBase> ptrBaseArg);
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
            void ctrlWatchMode(WatchModeCtrlFg_E value);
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
            void CtrlPrivatePoint(DOME_PRIVATE_POINTCTRL_E type, int index);
        private:
            void init_map();
            void dealWatchModeoperaSet(DOME_OPERA_CTRL_CMD_E cmd, int arg1, int arg2);
            dome_ctl_callback_parm dealNetoperaSetCmd(DOME_OPERA_CTRL_CMD_E cmd,  const shared_ptr<DomeArgBase> ptrBaseArg);
            dome_ctl_callback_parm dealHttpApioperaSetCmd(DOME_OPERA_CTRL_CMD_E cmd,  const shared_ptr<DomeArgBase> ptrBaseArg);

            dome_ctl_callback_parm dealOnvifoperaSetCmd(DOME_OPERA_CTRL_CMD_E cmd,  const shared_ptr<DomeArgBase> ptrBaseArg);
            dome_ctl_callback_parm dealMcuoperaSetCmd(DOME_OPERA_CTRL_CMD_E cmd,  const shared_ptr<DomeArgBase> ptrBaseArg);
            dome_ctl_callback_parm dealIrledoperaSetCmd(DOME_OPERA_CTRL_CMD_E cmd,  const shared_ptr<DomeArgBase> ptrBaseArg);
            dome_ctl_callback_parm dealIrisoperaCmd(DOME_OPERA_CTRL_CMD_E cmd,  const shared_ptr<DomeArgBase> ptrBaseArg);
            dome_ctl_callback_parm dealMS48909operaSetGetCmd(DOME_OPERA_CTRL_CMD_E cmd,   const shared_ptr<DomeArgBase> ptrBaseArg);
            dome_ctl_callback_parm dealMcuoperaGetCmd(DOME_OPERA_CTRL_CMD_E cmd,  const shared_ptr<DomeArgBase> ptrBaseArg);
        private:
            void cfgDfLens();
            void cfgAfLens();
            void cfgSerial(const shared_ptr<McuProtocolHandle> ptrMcuProtocolHandler);
            void cfgMcuIrled();
            void waitResetWatchBreakFg(int& s32LastWatchCuris, unsigned char u8WatchModetime);
            void recoverPtzAction();
            void dealPtzStopOpera(DOME_OPERA_CTRL_CMD_E cmd);
        private:
            bool m_bIRLEDTypeSendFg{};
			bool m_bOperationstate{}; 
			bool m_bAutoFocusState{}; 
            DomeInitArg_T m_stDomeInitArg{};
            /*ptz*/
            string m_mcuVerStr{};
            string m_mcuDateStr{};
            unsigned char m_mcuAddrDial{};
            DomePosRadInfo_T m_ptzPosRadInfo{};
            DOME_MCY_TYPE_E m_eMcuType{DOME_MCY_TYPE_E::DOME_MCU_TYPE_INVALID}; 
            DOME_DIMENSIONS_E m_eMcuDimensionsType{DOME_DIMENSIONS_E::DOME_DIMENSIONS_INVALID};
            DOME_OPERA_CTRL_CMD_E m_eControlType{DOME_OPERA_PTZCTR_MAX};
            //std::mutex m_posRadlock{};
            pthread_rwlock_t m_posRadRwLock{};
            std::mutex m_zoneInfolock{};
            std::queue<std::tuple<float, float>> privateZoneRadQue{};
            std::mutex m_intelligZoneInfolock{};
            std::queue<std::tuple<float, float>> intelligZoneRadQue{};
            /*other*/
            unique_ptr<DomeComFunc> m_ptrdomecomfuncHandle{};
            std::map<CONTROL_DOME_MODE_E, dome_ctl_callback> m_funcCallMap;
        };

        void domemanage::impl::init_map()
        {
            m_funcCallMap[DOME_OPERA_MODE_NET_SET] = std::bind(&domemanage::impl ::dealNetoperaSetCmd, this, std::placeholders::_1, std::placeholders::_2);
            m_funcCallMap[DOME_OPERA_MODE_MCU_SET] = std::bind(&domemanage::impl ::dealMcuoperaSetCmd, this, std::placeholders::_1, std::placeholders::_2);
            m_funcCallMap[DOME_OPERA_MODE_IRLED_SETGET] = std::bind(&domemanage::impl ::dealIrledoperaSetCmd, this, std::placeholders::_1, std::placeholders::_2);
            m_funcCallMap[DOME_OPERA_MODE_HTTPAPI_SET] = std::bind(&domemanage::impl ::dealHttpApioperaSetCmd, this, std::placeholders::_1, std::placeholders::_2);
            m_funcCallMap[DOME_OPERA_MODE_ONVIF_SET] = std::bind(&domemanage::impl ::dealOnvifoperaSetCmd, this, std::placeholders::_1, std::placeholders::_2);
            m_funcCallMap[DOME_OPERA_MODE_IRIS_SETGET] = std::bind(&domemanage::impl::dealIrisoperaCmd, this, std::placeholders::_1, std::placeholders::_2);
            m_funcCallMap[DOME_OPERA_MODE_MCU_GET] = std::bind(&domemanage::impl ::dealMcuoperaGetCmd, this, std::placeholders::_1, std::placeholders::_2);
            m_funcCallMap[DOME_OPERA_MODE_PTZCTRL_SET] = std::bind(&ptzctrl ::dealPtzControl, ptzctrl::Instance(), std::placeholders::_1, std::placeholders::_2);
            m_funcCallMap[DOME_OPERA_MODE_MS48909_SETGET] = std::bind(&domemanage::impl ::dealMS48909operaSetGetCmd, this, std::placeholders::_1, std::placeholders::_2);
        }

        void domemanage::impl::init(const DomeInitArg_T& stDomeInitArg)
        {
            m_stDomeInitArg = stDomeInitArg;
            shared_ptr<protocolhandle>  ptrProtocolHandle{};
            const DomeFuncSwitch_T& stDomeFuncSwitch = getSwitch();
            m_eMcuDimensionsType = static_cast<DOME_DIMENSIONS_E>(m_stDomeInitArg.s8SubPtype);

            if(true)
            {
                init_map();
                datactrl::Instance()->init();
                debugTest::Instance()->start(std::bind(&datactrl::GetDomeDebugInfoMap, datactrl::Instance()));
            }

            if(stDomeFuncSwitch.bSupportMCU)
	        {
                auto ptrMcuProtocolHandler = make_shared<McuProtocolHandle>();
                cfgSerial(ptrMcuProtocolHandler);
                ptrMcuProtocolHandler->start();
                ptrProtocolHandle = std::move(ptrMcuProtocolHandler);
                DOMEDEBUG(DBG_LEVE_ALWAYS, "	init_mcu ok!!");
            }
            else if(stDomeFuncSwitch.bSupportNOMCU)
            {
                sendCmdLine("insmod /mnt/autofocus/mtr_ms41908m_novatek_ptz.ko mtr_cfg_path=/mnt/autofocus/mtr_an41908_novatek_ptz.cfg");
                auto ptrMs41908ProtocolHandler = make_shared<Ms41908ProtocolHandle>();
                int hPos(0),vPos(0);
                bool isvail = ptz_GetPosVal2Parm(hPos, vPos);
                ptrMs41908ProtocolHandler->init(m_stDomeInitArg.s32Pan4Ptype, isvail, hPos, vPos);
                ptrProtocolHandle = std::move(ptrMs41908ProtocolHandler);
                DOMEDEBUG(DBG_LEVE_ALWAYS, "	init_nomcu ok!!");
            }

            if(stDomeFuncSwitch.bSupportLENSAF)
	        {
                cfgAfLens();
                DOMEDEBUG(DBG_LEVE_ALWAYS, "	init_Aflen ok!!");
            }
            else if(stDomeFuncSwitch.bSupportLENSDF)
            {
                cfgDfLens();
                DOMEDEBUG(DBG_LEVE_ALWAYS, "	init_Dflen ok!!");
            }
            else
            {
                lensctrl::Instance(LENSCTRL_CORE_UNKONW)->init();
                DOMEDEBUG(DBG_LEVE_ERR, "	no init len !!");
            }

            if(stDomeFuncSwitch.bSupportPIRIS)
	        {
                irisctrl::Instance()->init(m_stDomeInitArg.funcGetIspIso);
                DOMEDEBUG(DBG_LEVE_ALWAYS, "	init_iris ok!!");
            }

            if(stDomeFuncSwitch.bSupportMCUIRLED)
	        {
                cfgMcuIrled();
                DOMEDEBUG(DBG_LEVE_ALWAYS, "	init_ledctrl ok!!");
            }

            if(ptrProtocolHandle)
            {
                ptzctrl::Instance()->init(std::move(ptrProtocolHandle));
                ptrProtocolHandle.reset();
                DOMEDEBUG(DBG_LEVE_ALWAYS, "	init_ptzctrl ok!!");
            }

            m_ptrdomecomfuncHandle = make_unique<DomeComFunc>();
            if(m_ptrdomecomfuncHandle)
            {
                if(stDomeFuncSwitch.bSupportMCU)
                {
                    m_ptrdomecomfuncHandle->InitBeltTimesHandle();
                    DOMEDEBUG(DBG_LEVE_ALWAYS, "	init_belttimes ok!!");
                }

                m_ptrdomecomfuncHandle->Init3DPrivateZone3dHandle(  [&](DomePosRadInfo_T &posinfo){privateZoneGetPosInfo(posinfo);},
                                                                    [&]() -> float {ptz_GetZoomScale();return 0;},
                                                                    m_stDomeInitArg.funcUPdataCoverCfgFromdome);
                if(stDomeFuncSwitch.bIsNeed3DINTELLIGENT)
                {
                    m_ptrdomecomfuncHandle->Init3DIntelligentZone3dHandle(  [&](DomePosRadInfo_T &posinfo){IntelligentZoneGetPosInfo(posinfo);},
                                                                    [&]() -> float {ptz_GetZoomScale();return 0;},
                                                                    m_stDomeInitArg.funcUPdataIntelligentZonedome);
                    DOMEDEBUG(DBG_LEVE_ALWAYS, "	init_3dintelligent ok!!");
                }

                if(stDomeFuncSwitch.bSupportMCU)
                {
                    m_ptrdomecomfuncHandle->InitWatchModeHandle(m_stDomeInitArg.funcGetWatchModeStatus,
                                                                [&](DOME_OPERA_CTRL_CMD_E cmd, int arg1, int arg2){dealWatchModeoperaSet(cmd, arg1, arg2);},
                                                                [&](int& s32LastWatchCuris, unsigned char u8WatchModetime){waitResetWatchBreakFg(s32LastWatchCuris, u8WatchModetime);});
                    DOMEDEBUG(DBG_LEVE_ALWAYS, "	init_watchmode ok!!");
                }

                if(stDomeFuncSwitch.bSupportLENSAF)
                {
                   
                    int SensorWidth  = 0;
                    int SensorHeight = 0;

                    Rect_t stCrop = SensorManage::Instance()->GetSensorCrop(0);

                    if(stCrop.Height != 0 && stCrop.Width != 0)
                    {
                        SensorWidth  = stCrop.Width;
						SensorHeight = stCrop.Height;
                    }
                    else
                    {
                        SensorWidth  = 1920;
						SensorHeight = 1080;
                        DOMEDEBUG(DBG_LEVE_ALWAYS, "	init_Sensor error!!");
                    }

					const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
					GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
                    m_ptrdomecomfuncHandle->InitDigitalZoomHandle(SensorWidth,SensorHeight,pstCamera->MaxZoomRatio);
					
                    DOMEDEBUG(DBG_LEVE_ALWAYS, "	init_digitalzoom ok!!");
                }

				if(stDomeFuncSwitch.bSupportMCU)
                {
                    m_ptrdomecomfuncHandle->InitScheduledTasksHandle();
                    DOMEDEBUG(DBG_LEVE_ALWAYS, "	init_scheduledTasks ok!!");

                    const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
			        GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
                    m_ptrdomecomfuncHandle->InitPtzLinkageHandle(pHkPtzParam->ptzLinkageCruiseOpenStatus);
                    DOMEDEBUG(DBG_LEVE_ALWAYS, "	init_PtzLinkageTasks ok!!");
                }

                m_ptrdomecomfuncHandle->InitPermanentHandle([&](){return recoverPtzAction();}, stDomeFuncSwitch.bSupportFAN);

                DOMEDEBUG(DBG_LEVE_ALWAYS, "	initdome ok!!");
            }
            else
            {
                DOMEDEBUG(DBG_LEVE_ALWAYS, "	initdome fail!!");
            }

            {
                
                

                const IpcSysJsonPara::PDFDCCParam_t* pstPDParam = NULL;
		        GetStructPtrM(pstPDParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD);

                const IpcSysJsonPara::DomeParam_t* pstDomeParam = NULL;
				GetStructPtrM(pstDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);

                const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
			    GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
                
                if((pstDomeParam->stDomeTrackParam.u8PDTrackSwitch == 1 && pstPDParam->ChnSwitch == 1) ||  pHkPtzParam->currentCruiseMode != PTZ_NO_CRUISE)
                {
                    DOMEDEBUG(DBG_LEVE_ALWAYS, "Power off memory fail!!");
                }
                else
                {
                    DOMEDEBUG(DBG_LEVE_ALWAYS, "Power off memory start!!");
                    ptzctrl::Instance()->ptzControl(DOME_OPERA_MCU_POWER_UPPRO);
                }
            }

            
            if(stDomeFuncSwitch.bSupportMCU)
            {
                ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_MCU_RADPOS_GET);
            }
        }

        void domemanage::impl::initTracking()
        {
            if(getSwitch().bSupportPTZTRACKING)
	        {
                ptztrack::Instance()->Init(m_stDomeInitArg.funcCtrCTargetTrack);
                DOMEDEBUG(DBG_LEVE_ALWAYS, "	init_ptztrack ok!!");
            }
        }

        void domemanage::impl::deinitPart()
        {
            DOMEDEBUG(DBG_LEVE_ALWAYS, "	deinitPart ok!!");
            m_ptrdomecomfuncHandle->CloseWatchMode();
            ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_STOP);
	        sleep(1); 
            irisctrl::Instance()->stopPirisThread();
            DOMEDEBUG(DBG_LEVE_ALWAYS, "	deinitPart stop stopPirisThread ok !!");
            if(getSwitch().bSupportPTZTRACKING)
            {
                ptztrack::Instance()->deInit();
                DOMEDEBUG(DBG_LEVE_ALWAYS, "	deinit_ptztrack ok!!");
            }
        }

        void domemanage::impl::sendCmdLine(const char* code)
        {
            if(!m_stDomeInitArg.funcUPShellCodeToCmdLine)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "can't handle code !!!");
            }
            m_stDomeInitArg.funcUPShellCodeToCmdLine(code);
        }

        const DomeFuncSwitch_T& domemanage::impl::getSwitch() const
        {
            return m_stDomeInitArg.stDomeFuncSwitch;
        }

        const DOME_MCY_TYPE_E& domemanage::impl::getMcuType()const
        {
            return m_eMcuType;
        }
        const DOME_DIMENSIONS_E& domemanage::impl::getMcuDimensions()const
        {
            return m_eMcuDimensionsType;
        }
        const string& domemanage::impl::getMcuVer()const
         {
            return m_mcuVerStr;
        }
        const string& domemanage::impl::getMcuDate()const
         {
            return m_mcuDateStr;
        }
        const unsigned char& domemanage::impl::getMcuAddrDial()const
        {
            return m_mcuAddrDial;
        }

        void domemanage::impl::GetBeltTimes(unsigned int &panBeltTimes, unsigned int &tiltBeltTimes)
        {
            return m_ptrdomecomfuncHandle->GetBeltTimes(panBeltTimes, tiltBeltTimes);
        }

        void domemanage::impl::GetBeltTimesMax(unsigned int &panBeltTimesMax, unsigned int &tiltBeltTimesMax)
        {
            return m_ptrdomecomfuncHandle->GetBeltTimesMax(panBeltTimesMax, tiltBeltTimesMax);
        }

        void domemanage::impl::SetBeltTimes(const unsigned int panBeltTimesMax, const unsigned int tiltBeltTimesMax)
        {
            return m_ptrdomecomfuncHandle->SetBeltTimes(panBeltTimesMax, tiltBeltTimesMax);
        }

        void domemanage::impl::Save3dPrivacyZonePara(int index, int X, int Y, int Width, int Height)
        {
            return m_ptrdomecomfuncHandle->Save3dPrivacyZonePara(index, X, Y, Width, Height);
        }

        void domemanage::impl::PrivacyZoneProcess(int index, int& X, int& Y, int& Width, int& Height)
        {
            return m_ptrdomecomfuncHandle->PrivacyZoneProcess(index, X, Y, Width, Height);
        }

        void domemanage::impl::Save3dintelligentZonePara(int index, Point_t *pZonePoint, int intelligentType, int ruleLine, int scene)
        {
            return m_ptrdomecomfuncHandle->Save3dintelligentZonePara(index, pZonePoint, intelligentType, ruleLine, scene);
        }

        void domemanage::impl::CoverRefreshDisplayFactor()
        {
            return m_ptrdomecomfuncHandle->CoverRefreshDisplayFactor();
        }
		
		void domemanage::impl::SetDigitalZoomCmd(int digitalCmd)
		{
			return m_ptrdomecomfuncHandle->SetDigitalZoomCmd(digitalCmd);
		}

		void domemanage::impl::SetOpticalZoomFlag(bool opticalZoomFlag, const DomeRsHttpApiInfo_T *pstPtzInfo_t)
		{
			return m_ptrdomecomfuncHandle->SetOpticalZoomFlag(opticalZoomFlag, pstPtzInfo_t);
		}

        void domemanage::impl::CloseDigitalZoom()
		{
			return m_ptrdomecomfuncHandle->CloseDigitalZoom();
		}

        void domemanage::impl::SetDigitalZoomArriveaSsignRate(int digitalZoomRate_t)
		{
			return m_ptrdomecomfuncHandle->SetDigitalZoomArriveaSsignRate(digitalZoomRate_t);
		}

        void domemanage::impl::HandleTourDigitalZoomRate(int presetNum_t)
		{
			return m_ptrdomecomfuncHandle->HandleTourDigitalZoomRate(presetNum_t);
		}

		void domemanage::impl::SetDigitalZoomEnable(int digitalRatio)
		{
			return m_ptrdomecomfuncHandle->SetDigitalZoomEnable(digitalRatio);
		}

		int domemanage::impl::GetCurDigitalMultiple()
		{
			return m_ptrdomecomfuncHandle->GetCurDigitalMultiple();
		}

        int domemanage::impl::GetOpticAndDigitalZoom()
		{
            int Multiple = lensctrl::Instance()->GetCurZoomDisplayMultiple();
		
		    int curZoomValue = 0;
		    lensctrl::Instance()->ptz_GetZoomValue(curZoomValue);
            
		    if(curZoomValue >= 16384)
		    {
                int curDigitalMultiple =  m_ptrdomecomfuncHandle->GetCurDigitalMultiple();
                if(curDigitalMultiple > 0)
                {
                    
                    int curMultipleMap = 0;

                    if(curDigitalMultiple <= 12)
                    {
                        curMultipleMap  = RangeMap(curDigitalMultiple, 1, 12, 1, Multiple);
                        Multiple  = Multiple + curMultipleMap;
                    }
                    else if(curDigitalMultiple > 12 && curDigitalMultiple <= 24)
                    {
                       curMultipleMap  = RangeMap(curDigitalMultiple - 12, 1, 12, 1, Multiple * 2);
                        Multiple  = Multiple * 2 + curMultipleMap;
                    }
                    else if(curDigitalMultiple > 24 && curDigitalMultiple <= 48)
                    {
                        curMultipleMap  = RangeMap(curDigitalMultiple - 24, 1, 24, 1, Multiple * 4);
                        Multiple  = Multiple * 4 + curMultipleMap;
                    }
                    else if(curDigitalMultiple > 48 && curDigitalMultiple <= 85)
                    {
                        curMultipleMap  = RangeMap(curDigitalMultiple - 48, 1, 37, 1, Multiple * 8);
                        Multiple  = Multiple * 8 + curMultipleMap;
                    }
                }
		    }
			return Multiple;
		}

		void domemanage::impl::SetInterruptCmdFlag(int interruptFlag)
		{
			return m_ptrdomecomfuncHandle->SetInterruptCmdFlag(interruptFlag);
		}

        void domemanage::impl::OpenPtzLinkage(int linkageName,int linkageNum)
		{
			return m_ptrdomecomfuncHandle->OpenPtzLinkage(linkageName,linkageNum);
		}

        void domemanage::impl::ClosePtzLinkage()
		{
			return m_ptrdomecomfuncHandle->ClosePtzLinkage();
		}

        bool domemanage::impl::GetReturnPtzLinkagePresetStatus()
		{
			return m_ptrdomecomfuncHandle->GetReturnPtzLinkagePresetStatus();
		}
		
        void domemanage::impl::cfgSerial(const shared_ptr<McuProtocolHandle> ptrMcuProtocolHandler)
        {
            //const IpcSysJsonPara::Ptz_Set_t* pstPtzSet = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::Ptz_Set_t>(IpcSysJsonPara::TYPE_PTZ_SETING);
            const IpcSysJsonPara::Ptz_Set_t* pstPtzSet = NULL;
			GetStructPtrM(pstPtzSet, IpcSysJsonPara::Ptz_Set_t, IpcSysJsonPara::TYPE_PTZ_SETING);

            DomeSerialCfg_T stDomeSerialCfg = {8, 'N', 1, 0};
            if( pstPtzSet->UnitPtz[0].Baudrate == 0)
            {
                stDomeSerialCfg.baudrate = 1200;
            }
            else if (pstPtzSet->UnitPtz[0].Baudrate == 1)
            {
                stDomeSerialCfg.baudrate = 2400;
            }
            else if (pstPtzSet->UnitPtz[0].Baudrate == 2)
            {
                stDomeSerialCfg.baudrate = 4800;
            }
            else
            {
                stDomeSerialCfg.baudrate = 9600;
            }
            DOMEDEBUG(DBG_LEVE_ALWAYS, "	pstPtzSet->UnitPtz[0].Baudrate=%d!!", pstPtzSet->UnitPtz[0].Baudrate);
            stDomeSerialCfg.baudrate = 9600;
            ptrMcuProtocolHandler->init(stDomeSerialCfg);
        }

        void domemanage::impl::cfgDfLens()
        {
            ParmFocusLenFg_E eLensType;
            if(m_stDomeInitArg.s8MainPtype == parmdfYt30028FblenFg_4)
            {
                eLensType = parmdfYt30028FblenFg_4;
            }
            else if(m_stDomeInitArg.s8MainPtype == parmdfYt30033FblenFg_5)
            {
                eLensType = parmdfYt30033FblenFg_5;
            }
            else
            {
                DOMEDEBUG(DBG_LEVE_ERR, "invalid Lens type");
                return ;
            }
            lensctrl::Instance(LENSCTRL_CORE_DF)->init(m_stDomeInitArg.s32Sensortype, eLensType, m_stDomeInitArg.funcSetDfFocusParam);
        }

        void domemanage::impl::cfgAfLens()
        {
            ParmFocusLenFg_E eLensType;
            if(m_stDomeInitArg.s8MainPtype == parmfocusF027ZlenFg_3)
            {
                eLensType = parmfocusF027ZlenFg_3;
            }
            else if(m_stDomeInitArg.s8MainPtype == parmfocusF028WlenFg_1)
            {
                eLensType = parmfocusF028WlenFg_1;
            }
            else if(m_stDomeInitArg.s8MainPtype == parmfocusF162ZlenFg_2)
            {
                eLensType = parmfocusF162ZlenFg_2;
            }
            else if(m_stDomeInitArg.s8MainPtype == parmfocusGdT5097NlenFg_6)
            {
                eLensType = parmfocusGdT5097NlenFg_6;
            }
            else if(m_stDomeInitArg.s8MainPtype == parmfocusF143TlenFg_8)
            {
                eLensType = parmfocusF143TlenFg_8;
            }
            else
            {
                DOMEDEBUG(DBG_LEVE_ERR, "invalid Lens type");
                return ;
            }
            DOMEDEBUG(DBG_LEVE_ALWAYS, "eLensType = %d",eLensType);
            lensctrl::Instance(LENSCTRL_CORE_AF)->init(m_stDomeInitArg.s32Sensortype, eLensType, m_stDomeInitArg.funcSetOsdStatus);
        }

        void domemanage::impl::cfgMcuIrled()
        {
            irledctr::Instance()->init(getSwitch().bSupportMCUIRLED, getSwitch().bSupportMCUPHOTO);
        }


        void domemanage::impl::waitResetWatchBreakFg(int& s32LastWatchCuris, unsigned char u8WatchModetime)
        {
          /*int cnt = u8WatchModetime;  
            DOMEDEBUG(DBG_LEVE_INFO, "WatchModetime:%d", cnt);
            const IpcSysJsonPara::PTZ_INFO_S *pHkPtzParam =  pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PTZ_INFO_S>(IpcSysJsonPara::TYPE_HK_PTZ_INFO);
            while((pHkPtzParam->currentCruiseMode == 1) && (cnt != 0))
            {
                if(pHkPtzParam->flagWatchBreak == 1)
                {
                    
                    DOMEDEBUG(DBG_LEVE_INFO, "resetWatchBreak!!");
                    cnt = u8WatchModetime;
                    IpcSysJsonPara::PTZ_INFO_S pPtzParam{};
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
                    pPtzParam.flagWatchBreak = 0;
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);
                    
                    s32LastWatchCuris = -1;
                }
                cnt--;
                mSleep(1000);
            }
            DOMEDEBUG(DBG_LEVE_INFO, "endWaitWatchMode !!"); */
        }

        void domemanage::impl::recoverPtzAction()
        {
            //const IpcSysJsonPara::DomeParam_t* pstDomeParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::DomeParam_t>(IpcSysJsonPara::TYPE_PTZ);
            const IpcSysJsonPara::DomeParam_t* pstDomeParam = NULL;
			GetStructPtrM(pstDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
            //const IpcSysJsonPara::PtzScheduleSet_t* pstPtzschedule = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PtzScheduleSet_t>(IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET);
			const IpcSysJsonPara::PtzScheduleSet_t* pstPtzschedule = NULL;
			GetStructPtrM(pstPtzschedule, IpcSysJsonPara::PtzScheduleSet_t, IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET);

            unsigned char u8WatchModetime = pstDomeParam->stDomeWatchModeParam.u8WatchModeTime;
            unsigned char u8WatchModeMode = pstDomeParam->stDomeWatchModeParam.u8WatchModeMode;
            unsigned int u32Watch_Mode_Num = pstDomeParam->stDomeWatchModeParam.u8WatchModeNum;
            unsigned char u8LineScanArea = pstDomeParam->stDomeLineScanParam.u8lineScanArea;
            unsigned char u8LineScanSpeed = pstDomeParam->stDomeLineScanParam.u8lineScanSpeed;
            unsigned char u8Trace_Interval = pstDomeParam->stDomeTourParam.u8TraceInterval;
            unsigned char u8Trace_State = pstDomeParam->stDomeTourParam.u8TraceState;
            unsigned char u8Pattern_State = pstDomeParam->stDomePatternScanParam.u8PatternState;


            DOMEDEBUG(DBG_LEVE_ALWAYS, "RecoverPtzFlag=%u TourRecoverflag=%u", pstPtzschedule->RecoverPtzFlag, pstPtzschedule->TourRecoverflag);
            if(m_ptrdomecomfuncHandle->IsBeltOverTimes() != true)
            {
                if(pstPtzschedule->RecoverPtzFlag == parmRecDefaultCruiseFg1)
                {
                    ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_AUTOPAN_START, 2);/*default cruise*/
                }
                else if(pstPtzschedule->RecoverPtzFlag == parmRecPresetCruiseFg2)
                {
                    ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_RECALL, 5, 0x17);//preset cruise
                }
                else if(pstPtzschedule->RecoverPtzFlag == parmRecLineScanFg4)
                {
                    ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_LINE_SCAN_START, u8LineScanSpeed);//linescan
                }
                else if(pstPtzschedule->RecoverPtzFlag == parmRecTourFg5)
                {
                    if(pstPtzschedule->TourRecoverflag == 1)
                    {
                        ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_TOUR_START, 1, (int)pstPtzschedule->Interval_time[0]);	//tour1
                    }
                    else if(pstPtzschedule->TourRecoverflag == 2)
                    {
                        ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_TOUR_START, 2, (int)pstPtzschedule->Interval_time[1]);	//tour2
                    }
                    else if(pstPtzschedule->TourRecoverflag == 3)
                    {
                        ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_TOUR_START, 3, (int)pstPtzschedule->Interval_time[2]);	//tour3
                    }
                    else if(pstPtzschedule->TourRecoverflag == 4)
                    {
                        ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_TOUR_START, 4, (int)pstPtzschedule->Interval_time[3]);	//tour4
                    }
                }
                else if(pstPtzschedule->RecoverPtzFlag == parmRecPatternScanFg6)
                {
                    
                    ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_PATTERN_START, u8Pattern_State+1);//pattern scan
                }
                else if(pstPtzschedule->RecoverPtzFlag == parmRecAutoScanFg7)
                {
                    ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_AUTOPAN_START,14,0);//auto scan
                }
            }
            /*if(pstPtzschedule->RecoverPtzFlag == parmRecWatchCruiseFg3)
            {
                ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_WATCH_POINT_SET, 2);
                ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_PRESET_GO, 2);
            }*/
            if(getSwitch().bSupportPTZTRACKING)
            {
                ptztrack::Instance()->recoverTrack();
            }

            return ;
        }

        void domemanage::impl::ptz_GetPosRadInfo(DomePosRadInfo_T &posinfo)
        {
            pthread_rwlock_wrlock(&m_posRadRwLock);
            posinfo.posRadh = m_ptzPosRadInfo.posRadh;
            posinfo.posRadv = m_ptzPosRadInfo.posRadv;
            posinfo.panPos = m_ptzPosRadInfo.panPos;
            posinfo.tiltPos = m_ptzPosRadInfo.tiltPos;
            lensctrl::Instance()->ptz_GetZoomValue(posinfo.zoomValue);
            lensctrl::Instance()->ptz_GetFocusValue(posinfo.focusValue);
            m_ptzPosRadInfo.zoomFactor = lensctrl::Instance()->GetZoomToDisplayMultiple(posinfo.zoomValue);
            posinfo.zoomFactor = m_ptzPosRadInfo.zoomFactor;
            posinfo.isValid = m_ptzPosRadInfo.isValid;
            pthread_rwlock_unlock(&m_posRadRwLock);
        }

        void domemanage::impl::ptz_SetPosRad(const double posRadh, const double posRadv)
        {
            pthread_rwlock_rdlock(&m_posRadRwLock);
            DOMEDEBUG(DBG_LEVE_INFO, "posRadh:%f posRadv:%f !", posRadh, posRadv);
            m_ptzPosRadInfo.posRadh = posRadh;
            m_ptzPosRadInfo.posRadv = posRadv;
            m_ptzPosRadInfo.isValid = true;
            {
                std::lock_guard<std::mutex> lock(m_zoneInfolock);
                privateZoneRadQue.push(std::tuple<float, float>(posRadh, posRadv));
            }
            {
                std::lock_guard<std::mutex> lock(m_intelligZoneInfolock);
                while(!intelligZoneRadQue.empty())
                {
                    intelligZoneRadQue.pop(); 
                }
                intelligZoneRadQue.push(std::tuple<float, float>(posRadh, posRadv));
            }
            pthread_rwlock_unlock(&m_posRadRwLock);
        }

        void domemanage::impl::ptz_SetPosVal2Parm(const int posValh, const int posValv)
        {
            IpcSysJsonPara::DomeParam_t stDomeParam;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);
            if(stDomeParam.stDomePtzPanTiltParam.s32SavePanStep == posValh && stDomeParam.stDomePtzPanTiltParam.s32SaveTiltStep == posValv)
            {
                return;
            }
            stDomeParam.stDomePtzPanTiltParam.s32SavePanStep = posValh;
            stDomeParam.stDomePtzPanTiltParam.s32SaveTiltStep = posValv;
            stDomeParam.stDomePtzPanTiltParam.s32IsSetPos = 1;
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, true);
        }

        void domemanage::impl::ptz_GetPosVal2Mem(int& posValh, int& posValv)
        {
            posValh = m_ptzPosRadInfo.panPos;
            posValv = m_ptzPosRadInfo.tiltPos;
        }

        bool domemanage::impl::ptz_GetPosVal2Parm(int& posValh, int& posValv)
        {
            //const IpcSysJsonPara::DomeParam_t* pstDomeParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::DomeParam_t>(IpcSysJsonPara::TYPE_PTZ);
            const IpcSysJsonPara::DomeParam_t* pstDomeParam = NULL;
			GetStructPtrM(pstDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
            posValh = pstDomeParam->stDomePtzPanTiltParam.s32SavePanStep;
            posValv = pstDomeParam->stDomePtzPanTiltParam.s32SaveTiltStep;
            return pstDomeParam->stDomePtzPanTiltParam.s32IsSetPos == 0 ? true:false;
        }

        void domemanage::impl::privateZoneGetPosInfo(DomePosRadInfo_T &posinfo)
        {
            if(!privateZoneRadQue.empty())
            {
                std::lock_guard<std::mutex> lock(m_zoneInfolock);
                auto radtuple = privateZoneRadQue.front();
                posinfo.posRadh = std::get<0>(radtuple);
                posinfo.posRadv = std::get<1>(radtuple);
                posinfo.isValid = true;
                privateZoneRadQue.pop();
            }
            else
            {
                posinfo.isValid = false;
            }
            lensctrl::Instance()->ptz_GetZoomValue(posinfo.zoomValue);
            posinfo.zoomFactor = lensctrl::Instance()->GetZoomToDisplayMultiple(posinfo.zoomValue);
        }

        void domemanage::impl::IntelligentZoneGetPosInfo(DomePosRadInfo_T &posinfo)
        {
            if(!intelligZoneRadQue.empty())
            {
                std::lock_guard<std::mutex> lock(m_intelligZoneInfolock);
                auto radtuple = intelligZoneRadQue.front();
                posinfo.posRadh = std::get<0>(radtuple);
                posinfo.posRadv = std::get<1>(radtuple);
                posinfo.isValid = true;
                intelligZoneRadQue.pop();
            }
            else
            {
                posinfo.isValid = false;
            }
            lensctrl::Instance()->ptz_GetZoomValue(posinfo.zoomValue);
            posinfo.zoomFactor = lensctrl::Instance()->GetZoomToDisplayMultiple(posinfo.zoomValue);
        }


        void domemanage::impl::ptz_ExchangeRect(DomeRect_T &srcRect, DomeRect_T &dstRect)
        {
            m_ptrdomecomfuncHandle->CurrentToOriginalRect(srcRect, dstRect);
        }

        void domemanage::impl::ptz_GetBeltTimesUsePercent(float& panBeltTimes,float& tiltBeltTimes)
        {
            m_ptrdomecomfuncHandle->GetBeltTimesUsePercent(panBeltTimes, tiltBeltTimes);
        }

        bool domemanage::impl::ptz_isBeltOverTimes()
        {
            return m_ptrdomecomfuncHandle->IsBeltOverTimes();
        }

        float domemanage::impl::ptz_GetZoomScale()
        {
            int zoom = 0;
            float zoomScale = 0.0;
            lensctrl::Instance()->ptz_GetZoomValue(zoom);
            zoomScale = lensctrl::Instance()->ZoomToFocalLength(zoom) / lensctrl::Instance()->ZoomToFocalLength(0);	
            return zoomScale;
        }

        void domemanage::impl::setWatchTrack(bool _b)
        {
            m_ptrdomecomfuncHandle->SetTrackWatch(_b);
        }

        void domemanage::impl::CtrlPrivatePoint(DOME_PRIVATE_POINTCTRL_E type, int index)
        {
            if(index <= 0)
            {
                return;
            }
            DOMEDEBUG(DBG_LEVE_INFO, "type:%d, index:%d", type, index);

            const DomeFuncSwitch_T& stDomeFuncSwitch = getSwitch();
            IpcSysJsonPara::DomeParam_t stDomeParam, stDomeParamBp;
       		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);
        	rs_memcpy_s(&stDomeParamBp, sizeof(IpcSysJsonPara::DomeParam_t),&stDomeParam, sizeof(IpcSysJsonPara::DomeParam_t));
            switch (type)
            {
                case PTZ_PRIVATE_POINTCTRL_SET :
                {
                    stDomeParam.stDomePrivateParam.stPrivate_point[index-1].PresetBusy = 1; 
                    if(stDomeFuncSwitch.bSupportMCU)
                    {
                        
                        int digitalZoomMultiple = 0;
                        CIntfDomeManage::Instance()->GetCurDigitalMultiple(digitalZoomMultiple);
                        stDomeParam.stDomePrivateParam.stPrivate_point[index-1].digitalZoomPos = digitalZoomMultiple;
                
                        DomeRsHttpApiInfo_T ptzCrl = {0};
                        ptzCrl.SpeedOrIndex = index;
                        ptzCrl.curiseMode = PTZ_PRIVATE_POINTCTRL_SET;
                        CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_PRIVATE_PRESET, &ptzCrl);

                    }
                    else
                    {
                        DomePosRadInfo_T stMs41908Pos = {};
                        CIntfDomeManage::Instance()->TakeDomePosRadInfo(stMs41908Pos);
                        stDomeParam.stDomePrivateParam.stPrivate_point[index - 1].panPos = stMs41908Pos.panPos;
                        stDomeParam.stDomePrivateParam.stPrivate_point[index - 1].tiltPos = stMs41908Pos.tiltPos;
                        stDomeParam.stDomePrivateParam.stPrivate_point[index - 1].zoomPos = stMs41908Pos.zoomValue;
                        stDomeParam.stDomePrivateParam.stPrivate_point[index - 1].focusPos = stMs41908Pos.focusValue;
                    }
                }
                break;
                case PTZ_PRIVATE_POINTCTRL_GET :
                {
                    if(stDomeParam.stDomePrivateParam.stPrivate_point[index - 1].PresetBusy)
					{
                        DomeRsHttpApiInfo_T ptzCrl = {0};
                        ptzCrl.curiseMode = PTZ_PRIVATE_POINTCTRL_GET;
						if(stDomeFuncSwitch.bSupportMCU)
						{
							ptzCrl.SpeedOrIndex = index; 
						}
						else
						{
							ptzCrl.panPos = stDomeParam.stDomePrivateParam.stPrivate_point[index-1].panPos;
							ptzCrl.tiltPos = stDomeParam.stDomePrivateParam.stPrivate_point[index-1].tiltPos;
							ptzCrl.zoomPos = stDomeParam.stDomePrivateParam.stPrivate_point[index-1].zoomPos;
							ptzCrl.focusPos = stDomeParam.stDomePrivateParam.stPrivate_point[index-1].focusPos;
						}
                        CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_PRIVATE_PRESET, &ptzCrl);
					}

                }
                break;
                case PTZ_PRIVATE_POINTCTRL_DELETE :
                {
                    stDomeParam.stDomePrivateParam.stPrivate_point[index-1].PresetBusy = 0; 
                    if(stDomeFuncSwitch.bSupportMCU)
                    {
                        //DEBUG("set delete  pos\n");
                        DomeRsHttpApiInfo_T ptzCrl = {0};
                        ptzCrl.SpeedOrIndex = index;
                        ptzCrl.curiseMode = PTZ_PRIVATE_POINTCTRL_DELETE;
                        CIntfDomeManage::Instance()->CtrPtzMode(DOME_HTTPAPI_CTRL_PRIVATE_PRESET, &ptzCrl);

                    }
                }
                break;
                default:
                    break;
            }

            if(0 != memcmp(&stDomeParam, &stDomeParamBp, sizeof(IpcSysJsonPara::DomeParam_t)))
			{
				SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, true);
			}

        }

         void domemanage::impl::acceptMcuUpradeData(const char *updata, int dataLen)
        {
            if(m_eMcuType != DOME_MCY_TYPE_E::DOME_MCU_TYPE_INVALID)
            {
                mcuupgrade::Instance()->SaveMcuUpradeData(updata, dataLen);
            }
        }

        int domemanage::impl::acceptStartMcuUpgrade()
        {
            if(m_eMcuType == DOME_MCY_TYPE_E::DOME_MCU_TYPE_INVALID)
            {
                DOMEDEBUG(DBG_LEVE_ALWAYS, "Upgrade MCU Failed, invalid MCU type");
                return -1;
            }
            return mcuupgrade::Instance()->StartMcuUpgrade(m_eMcuType, m_eMcuDimensionsType);
        }

        int domemanage::impl::acceptUpgradeStmImpl(const char *stmData, int stmDataLen)
        {
            return ptzctrl::Instance()->mcuUpgradeControl(stmData, stmDataLen);
        }

        int domemanage::impl::acceptMcuParaImportData(const char *data, int dataLen)
        {
            DOMEDEBUG(DBG_LEVE_INFO, "OK");

            // for(int i=0; i < dataLen; i++)
            // {
            //     if((i % 27) == 0)
            //     {
            //         DEBUG("\n");
            //     }
            //     DEBUG(" [0x%x]", data[i]);
            // }
                
            int ret = -1;
            const char *pImportData = data;
            int ImportLen = dataLen;
            DOME_MCY_TYPE_E eImportMcuType = m_eMcuType;
            if(ImportLen <= 0)
            {
                DOMEDEBUG(DBG_LEVE_INFO, "dataLen is invalid, dataLen=%d", dataLen);
                return -1;
            }

            
            MCU_PARA_DATA_HEAD *pMcuHead = NULL;
            pMcuHead = (MCU_PARA_DATA_HEAD *)pImportData;

            DOMEDEBUG(DBG_LEVE_INFO, "Import para MCU, pMcuHead->lenth:%d, ImportLen:%d", pMcuHead->lenth, ImportLen);
            if(pMcuHead->lenth != ImportLen)
            {
                DOMEDEBUG(DBG_LEVE_INFO, "Import para MCU Failed, pMcuHead->lenth:%d, ImportLen:%d", pMcuHead->lenth, ImportLen);
                return -1;
            }
            
            if((eImportMcuType == DOME_MCY_TYPE_E::DOME_MCU_TYPE_STM32 && strcmp(pMcuHead->Mcu_Type, "stm32f103vct6") == 0) ||
                eImportMcuType == DOME_MCY_TYPE_E::DOME_MCU_TYPE_N32 && strcmp(pMcuHead->Mcu_Type, "n32g452vel7") == 0)
            {
                DOMEDEBUG(DBG_LEVE_INFO, "pMcuHead->Mcu_Type=%s", pMcuHead->Mcu_Type);
                DOMEDEBUG(DBG_LEVE_INFO, "Send MCU header, Mcu_Type=%s, Mcu_Version=%s, lenth=%d", pMcuHead->Mcu_Type, pMcuHead->Mcu_Version, pMcuHead->lenth);
            }
            else
            {
                DOMEDEBUG(DBG_LEVE_INFO, "mcu type error mismatching:%s ", pMcuHead->Mcu_Type);
                return -1;
            }

            DOMEDEBUG(DBG_LEVE_INFO, "Start MCU Import, m_eupMcuType=%d", ImportLen);
            return ptzctrl::Instance()->mcuImportControl(pImportData, ImportLen);
            if(0 != ret)
            {
                DOMEDEBUG(DBG_LEVE_INFO, "Import MCU unsuccess");
                return -1;
            }
            
        }

        dome_ctl_callback_parm domemanage::impl::dealNetoperaSetCmd(DOME_OPERA_CTRL_CMD_E cmd, const shared_ptr<DomeArgBase> ptrBaseArg)
        {
            shared_ptr<DomeArgDerive<Net2DomeManageArg_T>> ptrSonArg;
            try
            {
                /* code */
                ptrSonArg = dynamic_pointer_cast<DomeArgDerive<Net2DomeManageArg_T>>(ptrBaseArg);
            }
            catch(const std::exception& e)
            {
                std::cerr << e.what() << '\n';
                return dome_ctl_callback_parm();
            }

            if(!ptrSonArg)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "dynamic_pointer_cast fail");
                return dome_ctl_callback_parm();
            }
            const Net2DomeManageArg_T& stNet2DomeManageArg = ptrSonArg->getArg();
            switch (cmd)
            {
            case DOME_OPERA_PTZCTR_STOP:
            case DOME_OPERA_CTRLENS_FOCUS_STOP:
            case DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP:
            case DOME_OPERA_CTRLENS_FOCUS_FOCUSSTOP:
            case DOME_OPERA_PTZCTR_LINE_SCAN_SET_A:
            case DOME_OPERA_PTZCTR_LINE_SCAN_SET_B:
            {
                ptzctrl::Instance()->ptzControl(cmd);
            }
            break;
            case DOME_OPERA_CTRPIRIS_PIRIS_INCREASE:
            case DOME_OPERA_CTRPIRIS_PIRIS_REDUCE:
            case DOME_OPERA_CTRPIRIS_PIRIS_STOP:
            {
                irisctrl::Instance()->pirisControl(cmd);
            }
            break;
            case DOME_OPERA_PTZCTR_UP:
            case DOME_OPERA_PTZCTR_DOWN:
            case DOME_OPERA_PTZCTR_LEFT:
            case DOME_OPERA_PTZCTR_RIGHT:
            case DOME_OPERA_PTZCTR_ZOOM_IN:
            case DOME_OPERA_PTZCTR_ZOOM_OUT:
            case DOME_OPERA_PTZCTR_FOCUS_NEAR:
            case DOME_OPERA_PTZCTR_FOCUS_FAR:
            case DOME_OPERA_PTZCTR_AUTOPAN_START:
            case DOME_OPERA_PTZCTR_PRESET_SET:
            case DOME_OPERA_PTZCTR_PRESET_DELETE:
            case DOME_OPERA_PTZCTR_PATTERN_RECORD_START:
            case DOME_OPERA_PTZCTR_PATTERN_RECORD_STOP:
            {
                ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_STOP);
                domeglobal::msleep_for(100);
                ptzctrl::Instance()->ptzControl(cmd, stNet2DomeManageArg.SpeedOrIndex); 
            }
            break;
            case DOME_OPERA_PTZCTR_PRESET_GO:
            {
                if(getSwitch().bSupportMCU)
                {
                    ptzctrl::Instance()->ptzControl(cmd, stNet2DomeManageArg.SpeedOrIndex, 0);
                }
                else
                {
                    //const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PTZ_INFO_S>(IpcSysJsonPara::TYPE_HK_PTZ_INFO);
                    const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
					GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
                    RS_S8 presetBusy = pHkPtzParam->preset_point[stNet2DomeManageArg.SpeedOrIndex - 1].PresetBusy;
                    RS_U32 PointTimesNimUsePercent = CIntfDomeManage::Instance()->TakePointTimesNumUsePercent();
                    if(PointTimesNimUsePercent < 100)
                    {
                        if(presetBusy)
                        {
                            
                            lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_ZOOMPOSITION, pHkPtzParam->preset_point[stNet2DomeManageArg.SpeedOrIndex - 1].zoomPos);
                            DEBUG("\033[1;31;40m<%s>(%d)[lwk][---preset_point[%d].zoomPos=%d----]\033[0m\n", __func__, __LINE__, stNet2DomeManageArg.SpeedOrIndex - 1, pHkPtzParam->preset_point[stNet2DomeManageArg.SpeedOrIndex - 1].zoomPos);
                            //lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_FOCUSPOSITION, stHttpApi2DomeManageArg.focusPos);
                            ptzctrl::Instance()->ptzControl(cmd, pHkPtzParam->preset_point[stNet2DomeManageArg.SpeedOrIndex - 1].panPos, pHkPtzParam->preset_point[stNet2DomeManageArg.SpeedOrIndex - 1].tiltPos);  
                            IpcSysJsonPara::DomeParam_t stDomeParam;
                            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);
                            stDomeParam.stDomePointParam.u32PointTimesNum++;
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, true);
                        }
                        else
                        {
                            DOMEDEBUG(DBG_LEVE_ERR, "PRESET point not set; idex:%d !!!", stNet2DomeManageArg.SpeedOrIndex);
                        }
                    }
                    else
                    {
                        DOMEDEBUG(DBG_LEVE_ALWAYS, "The number of the preset point calls has reached the limit. This function is no longer unavailable. !!!");
                    }
                }
            }
            break;
            case DOME_OPERA_PTZCTR_LEFTUP:
            case DOME_OPERA_PTZCTR_RIGHTUP:
            case DOME_OPERA_PTZCTR_LEFTDOWN:
            case DOME_OPERA_PTZCTR_RIGHTDOWN:
            {
                ptzctrl::Instance()->ptzControl(cmd, stNet2DomeManageArg.SpeedOrIndex, stNet2DomeManageArg.SpeedOrIndex);
            }
            break;
            case DOME_OPERA_PTZCTR_RECALL:
            {
                if(stNet2DomeManageArg.curiseMode == 1)
                {
                    int s32Speed = 0;
                    if (stNet2DomeManageArg.curiseTime == 0)
                    {
                        s32Speed = 5;
                    }
                    else if (stNet2DomeManageArg.curiseTime == 1)
                    {
                        s32Speed = 10;
                    }
                    else
                    {
                        s32Speed = 15;
                    }
                    ptzctrl::Instance()->ptzControl(cmd, s32Speed, 0x17); // preset cruise
                }
                else if(stNet2DomeManageArg.curiseMode == 4)
                {
                    if ((stNet2DomeManageArg.s32LineSpeed >= 0) && (stNet2DomeManageArg.s32LineSpeed <= 2))
                    {
                        ptzctrl::Instance()->ptzControl(cmd, 223 + stNet2DomeManageArg.s32LineSpeed);
                    }
                    ptzctrl::Instance()->ptzControl(cmd, 226);
                }
                else
                {
                    ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_AUTOPAN_START, 2);
                }
            }
            break;
            case DOME_OPERA_PTZCTR_LINE_SCAN_START:
            {
                ptzctrl::Instance()->ptzControl(cmd, stNet2DomeManageArg.s32LineSpeed);
            }
            break;
            case DOME_OPERA_PTZCTR_WATCH_POINT_SET:
            {
                ptzctrl::Instance()->ptzControl(cmd, stNet2DomeManageArg.SpeedOrIndex);
                ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_PRESET_GO, stNet2DomeManageArg.SpeedOrIndex);
            }
            break;
            case DOME_OPERA_PTZCTR_TOUR_DELETE:
            {
                if (stNet2DomeManageArg.s32LineSpeed >= 1 && stNet2DomeManageArg.s32LineSpeed <= 4)
                {
                    domeglobal::msleep_for(200);
                    ptzctrl::Instance()->ptzControl(cmd, stNet2DomeManageArg.s32LineSpeed);
                }
                else
                {
                    DOMEDEBUG(DBG_LEVE_WRN, "TOUR_ADD_PRESET add range out idex:%d !!!", stNet2DomeManageArg.s32LineSpeed);
                }
            }
            break;
            case DOME_OPERA_PTZCTR_TOUR_ADD_PRESET:
            {
                if (stNet2DomeManageArg.s32LineSpeed >= 1 && stNet2DomeManageArg.s32LineSpeed <= 4)
                {
                    ptzctrl::Instance()->ptzControl(cmd, stNet2DomeManageArg.s32LineSpeed, stNet2DomeManageArg.SpeedOrIndex);
                    domeglobal::msleep_for(200);
                }
                else
                {
                    DOMEDEBUG(DBG_LEVE_WRN, "TOUR_ADD_PRESET add range out idex:%d !!!", stNet2DomeManageArg.s32LineSpeed);
                }
            }
            break;
            case DOME_OPERA_PTZCTR_TOUR_START:
            {
                if (stNet2DomeManageArg.SpeedOrIndex >= 1 && stNet2DomeManageArg.SpeedOrIndex <= 4)
                {
                    if (m_ptrdomecomfuncHandle && m_ptrdomecomfuncHandle->IsBeltOverTimes() != true)
                    {
                        domeglobal::msleep_for(200);
                        ptzctrl::Instance()->ptzControl(cmd, stNet2DomeManageArg.SpeedOrIndex, stNet2DomeManageArg.curiseTime); // tour
                    }
                }
                else
                {
                    DOMEDEBUG(DBG_LEVE_WRN, "TOUR_ADD_PRESET add range out idex:%d !!!", stNet2DomeManageArg.SpeedOrIndex);
                }
            }
            break;
            case DOME_OPERA_PTZCTR_PATTERN_START:
            {
                if (m_ptrdomecomfuncHandle && m_ptrdomecomfuncHandle->IsBeltOverTimes() != true)
                {
                   ptzctrl::Instance()->ptzControl(cmd, stNet2DomeManageArg.SpeedOrIndex);
                }
            }
            break;
            case DOME_OPERA_PTZCTR_LOAD_DEFAULT_DATA:
            {
                ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_STOP);
                domeglobal::msleep_for(100);
                ptzctrl::Instance()->ptzControl(cmd, 221);
            }
            break;
            case DOME_OPERA_CTRLENS_FOCUS_LOCK:
            {
                //DOMEDEBUG("MsgPTZ LockFocus!");
                lensctrl::Instance()->CalibrateCurve();
            }
            break;
            case DOME_OPERA_PTZCTR_3D_POSITION:
            {
                //DOMEDEBUG("3D_POSITION Default!");
                ptzctrl::Instance()->ptzControl(cmd, stNet2DomeManageArg.x, stNet2DomeManageArg.y, stNet2DomeManageArg.w, stNet2DomeManageArg.h);
            }
            break;
            case DOME_OPERA_CTRLENS_FOCUS_ONEPUSH:
            {
                lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_ONEPUSH, 0);
            }
            break;
            case DOME_OPERA_PTZCTR_FOCUS_STOP:
            case DOME_OPERA_PTZCTR_FOCUS_ZOOMSTOP:
	        case DOME_OPERA_PTZCTR_FOCUS_FOCUSSTOP:
            {
                ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_STOP, 0, 0);
            }
            break;
            default:
            {
                DOMEDEBUG(DBG_LEVE_WRN, "cmd:%d, %s", cmd, debugTest::Instance()->operactrlcmd2str(cmd));
            }
            break;
            }

            // if(cmd == DOME_OPERA_PTZCTR_STOP && (m_eControlType == DOME_OPERA_PTZCTR_UP || m_eControlType == DOME_OPERA_PTZCTR_DOWN ||
			//  m_eControlType == DOME_OPERA_PTZCTR_LEFT || m_eControlType == DOME_OPERA_PTZCTR_RIGHT || m_eControlType == DOME_OPERA_PTZCTR_LEFTUP ||
			//   m_eControlType == DOME_OPERA_PTZCTR_LEFTDOWN || m_eControlType == DOME_OPERA_PTZCTR_RIGHTUP || m_eControlType == DOME_OPERA_PTZCTR_RIGHTDOWN))
            // {
            //     DOMEDEBUG(DBG_LEVE_INFO, "One push focus, m_eControlType=%d", m_eControlType);
            
            // }
            dealPtzStopOpera(cmd);

            DOMEDEBUG(DBG_LEVE_INFO, "cmd:%d m_eControlType:%d", cmd, m_eControlType);
            m_eControlType = cmd;

            return dome_ctl_callback_parm();
        }

        dome_ctl_callback_parm domemanage::impl::dealHttpApioperaSetCmd(DOME_OPERA_CTRL_CMD_E cmd, const shared_ptr<DomeArgBase> ptrBaseArg)
        {
            shared_ptr<DomeArgDerive<HttpApi2DomeManageArg_T>> ptrSonArg;
            try
            {
                /* code */
                ptrSonArg = dynamic_pointer_cast<DomeArgDerive<HttpApi2DomeManageArg_T>>(ptrBaseArg);
            }
            catch(const std::exception& e)
            {
                std::cerr << e.what() << '\n';
                return dome_ctl_callback_parm();
            }

            if(!ptrSonArg)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "dynamic_pointer_cast fail");
                return dome_ctl_callback_parm();
            }

            const HttpApi2DomeManageArg_T& stHttpApi2DomeManageArg = ptrSonArg->getArg();
            switch (cmd)
            {
            case DOME_OPERA_PTZCTR_STOP:
            case DOME_OPERA_CTRLENS_FOCUS_STOP:
            case DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP:
            case DOME_OPERA_CTRLENS_FOCUS_FOCUSSTOP:
            case DOME_OPERA_PTZCTR_LINE_SCAN_SET_A:
            case DOME_OPERA_PTZCTR_LINE_SCAN_SET_B:
            {
                ptzctrl::Instance()->ptzControl(cmd);
            }
            break;
            case DOME_OPERA_CTRPIRIS_PIRIS_INCREASE:
            case DOME_OPERA_CTRPIRIS_PIRIS_REDUCE:
            case DOME_OPERA_CTRPIRIS_PIRIS_STOP:
            {
                irisctrl::Instance()->pirisControl(cmd);
            }
            break;
            case DOME_OPERA_PTZCTR_UP:
            case DOME_OPERA_PTZCTR_DOWN:
            case DOME_OPERA_PTZCTR_LEFT:
            case DOME_OPERA_PTZCTR_RIGHT:
            case DOME_OPERA_PTZCTR_ZOOM_IN:
            case DOME_OPERA_PTZCTR_ZOOM_OUT:
            case DOME_OPERA_PTZCTR_FOCUS_NEAR:
            case DOME_OPERA_PTZCTR_FOCUS_FAR:
            case DOME_OPERA_PTZCTR_AUTOPAN_START:
            case DOME_OPERA_PTZCTR_PRESET_SET:
            case DOME_OPERA_PTZCTR_PRESET_DELETE:
            case DOME_OPERA_PTZCTR_PATTERN_RECORD_START:
            case DOME_OPERA_PTZCTR_PATTERN_RECORD_STOP:
            {
                ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_STOP);
                domeglobal::msleep_for(100);
                ptzctrl::Instance()->ptzControl(cmd, stHttpApi2DomeManageArg.SpeedOrIndex);
            }
            break;
            case DOME_OPERA_PTZCTR_PRESET_GO:
            {
                if(getSwitch().bSupportMCU)
                {
                    ptzctrl::Instance()->ptzControl(cmd, stHttpApi2DomeManageArg.SpeedOrIndex, 0);
                }
                else
                {
                    RS_U32 PointTimesNimUsePercent = CIntfDomeManage::Instance()->TakePointTimesNumUsePercent();
                    if(PointTimesNimUsePercent < 100)
                    {
                        lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_ZOOMPOSITION, stHttpApi2DomeManageArg.zoomPos);
                        DEBUG("\033[1;31;40m<%s>(%d)[lwk][---stHttpApi2DomeManageArg.zoomPos=%d----]\033[0m\n", __func__, __LINE__,stHttpApi2DomeManageArg.zoomPos);
                        //lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_FOCUSPOSITION, stHttpApi2DomeManageArg.focusPos);
                        ptzctrl::Instance()->ptzControl(cmd, stHttpApi2DomeManageArg.panPos, stHttpApi2DomeManageArg.tiltPos);
                        IpcSysJsonPara::DomeParam_t stDomeParam;
                        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);
                        stDomeParam.stDomePointParam.u32PointTimesNum++;
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, true);
                    }
                    else
                    {
                        DOMEDEBUG(DBG_LEVE_ALWAYS, "The number of the preset point calls has reached the limit. This function is no longer unavailable. !!!");
                    }
                }
            }
            break;
            case DOME_OPERA_PTZCTR_LEFTUP:
            case DOME_OPERA_PTZCTR_RIGHTUP:
            case DOME_OPERA_PTZCTR_LEFTDOWN:
            case DOME_OPERA_PTZCTR_RIGHTDOWN:
            {
                ptzctrl::Instance()->ptzControl(cmd, stHttpApi2DomeManageArg.SpeedOrIndex, stHttpApi2DomeManageArg.SpeedOrIndex);
            }
            break;
            case DOME_OPERA_PTZCTR_RECALL:
            {
                if(stHttpApi2DomeManageArg.curiseMode == 1)
                {
                    int s32Speed = 0;
                    if (stHttpApi2DomeManageArg.curiseTime == 0)
                    {
                        s32Speed = 5;
                    }
                    else if (stHttpApi2DomeManageArg.curiseTime == 1)
                    {
                        s32Speed = 10;
                    }
                    else
                    {
                        s32Speed = 15;
                    }
                    ptzctrl::Instance()->ptzControl(cmd, s32Speed, 0x17); // preset cruise
                }
                else if(stHttpApi2DomeManageArg.curiseMode == 4)
                {
                    if ((stHttpApi2DomeManageArg.s32LineSpeed >= 0) && (stHttpApi2DomeManageArg.s32LineSpeed <= 2))
                    {
                        ptzctrl::Instance()->ptzControl(cmd, 223 + stHttpApi2DomeManageArg.s32LineSpeed);
                    }
                    ptzctrl::Instance()->ptzControl(cmd, 226);
                }
                else
                {
                    ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_AUTOPAN_START, 2);
                }
            }
            break;
            case DOME_OPERA_PTZCTR_LINE_SCAN_START:
            {
                ptzctrl::Instance()->ptzControl(cmd, stHttpApi2DomeManageArg.s32LineSpeed);
            }
            break;
            case DOME_OPERA_PTZCTR_WATCH_POINT_SET:
            {
                ptzctrl::Instance()->ptzControl(cmd, stHttpApi2DomeManageArg.SpeedOrIndex);
                ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_PRESET_GO, stHttpApi2DomeManageArg.SpeedOrIndex);
            }
            break;
            case DOME_OPERA_PTZCTR_TOUR_DELETE:
            {
                if (stHttpApi2DomeManageArg.s32LineSpeed >= 1 && stHttpApi2DomeManageArg.s32LineSpeed <= 4)
                {
                    ptzctrl::Instance()->ptzControl(cmd, stHttpApi2DomeManageArg.s32LineSpeed);
                }
                else
                {
                    DOMEDEBUG(DBG_LEVE_WRN, "TOUR_ADD_PRESET add range out idex:%d !!!", stHttpApi2DomeManageArg.s32LineSpeed);
                }
            }
            break;
            case DOME_OPERA_PTZCTR_TOUR_ADD_PRESET:
            {

                unsigned char u8PresetIndex  = stHttpApi2DomeManageArg.SpeedOrIndex ; 
                unsigned char u8ResidenceTime = stHttpApi2DomeManageArg.curiseTime; 
                unsigned char u8ScanSpeed = stHttpApi2DomeManageArg.curiseMode - 1 ; 
                unsigned char u8CruiseNum = stHttpApi2DomeManageArg.s32LineSpeed; 
                unsigned char u8EndFlag = stHttpApi2DomeManageArg.flag; 
                
                short u32InspectionAnd = u8CruiseNum + u8PresetIndex;
                int arg1 = 0;
                int arg2 = 0;
                arg1 = arg1 | ((u32InspectionAnd & 0x00FF) << 0x02);
                arg1 = arg1 | u8ScanSpeed;

                arg2 = arg2 | (u8EndFlag << 0X07);
                arg2 = arg2 | u8ResidenceTime;

                DOMEDEBUG(DBG_LEVE_INFO, "u8PresetIndex:%d,u8CruiseNum:%d u8ResidenceTime:%d u8ScanSpeed:%d", u8PresetIndex, u8CruiseNum, u8ResidenceTime, u8ScanSpeed);
                DOMEDEBUG(DBG_LEVE_INFO, "u8EndFlag:%d", u8EndFlag);

                if (stHttpApi2DomeManageArg.s32LineSpeed >= 1 && stHttpApi2DomeManageArg.s32LineSpeed <= 4)
                {
                    ptzctrl::Instance()->ptzControl(cmd, stHttpApi2DomeManageArg.s32LineSpeed, stHttpApi2DomeManageArg.SpeedOrIndex);
                    domeglobal::msleep_for(100);
                    ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_TOUR_ADD_SPEED_TIME, arg1, arg2);
                    
                }
                else
                {
                    DOMEDEBUG(DBG_LEVE_WRN, "TOUR_ADD_PRESET add range out idex:%d !!!", stHttpApi2DomeManageArg.s32LineSpeed);
                }
            }
            break;
            case DOME_OPERA_PTZCTR_TOUR_START:
            {
                if (stHttpApi2DomeManageArg.SpeedOrIndex >= 1 && stHttpApi2DomeManageArg.SpeedOrIndex <= 4)
                {
                    if (m_ptrdomecomfuncHandle && m_ptrdomecomfuncHandle->IsBeltOverTimes() != true)
                    {
                        ptzctrl::Instance()->ptzControl(cmd, stHttpApi2DomeManageArg.SpeedOrIndex, stHttpApi2DomeManageArg.curiseTime); // tour
                    }
                }
                 else
                {
                    DOMEDEBUG(DBG_LEVE_WRN, "TOUR_ADD_PRESET add range out idex:%d !!!", stHttpApi2DomeManageArg.SpeedOrIndex);
                }
            }
            break;
            case DOME_OPERA_PTZCTR_PATTERN_START:
            {
                if (m_ptrdomecomfuncHandle && m_ptrdomecomfuncHandle->IsBeltOverTimes() != true)
                {
                   ptzctrl::Instance()->ptzControl(cmd, stHttpApi2DomeManageArg.SpeedOrIndex);
                }
            }
            break;
            case DOME_OPERA_PTZCTR_LOAD_DEFAULT_DATA:
            {
                ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_STOP);
                domeglobal::msleep_for(100);
                ptzctrl::Instance()->ptzControl(cmd, 221);
            }
            break;
            case DOME_OPERA_CTRLENS_FOCUS_LOCK:
            {
                //DOMEDEBUG("MsgPTZ LockFocus!");
                lensctrl::Instance()->CalibrateCurve();
            }
            break;
            case DOME_OPERA_PTZCTR_3D_POSITION:
            {
                //DOMEDEBUG("3D_POSITION Default!");
                // if(getSwitch().bSupportNOMCU)
                // {
                //     constexpr float wf = 704;
                //     constexpr float hf = 574;
                //     constexpr float areaf = wf * hf;
                //     float setareaf = stHttpApi2DomeManageArg.w * stHttpApi2DomeManageArg.h;
                //     float f = setareaf / areaf;
                //     DEBUG("\033[1;31;40m<%s>(%d)[lwk][---f=%f----]\033[0m\n", __func__, __LINE__,f);
                //     float tf = 1.0/f;
                //     DEBUG("\033[1;31;40m<%s>(%d)[lwk][---tf=%f----]\033[0m\n", __func__, __LINE__,tf);
                //     int tmpcurZoomPosition = 0, tmpcurZoomMaxPosition = 0;
                //     lensctrl::Instance()->ptz_GetZoomPositionCur(tmpcurZoomPosition);
                //     float curZoomPosition = tmpcurZoomPosition;
                //     DEBUG("\033[1;31;40m<%s>(%d)[lwk][---curZoomPosition=%f--f=%f-setareaf=%f-tmpcurZoomPosition=%d-]\033[0m\n", __func__, __LINE__,curZoomPosition,f,setareaf,tmpcurZoomPosition);
                //     curZoomPosition *= tf;
                //     DEBUG("\033[1;31;40m<%s>(%d)[lwk][---curZoomPosition=%f----]\033[0m\n", __func__, __LINE__,curZoomPosition);
                //     lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_ZOOMPOSITION, curZoomPosition);
                // }
                ptzctrl::Instance()->ptzControl(cmd, stHttpApi2DomeManageArg.x, stHttpApi2DomeManageArg.y, stHttpApi2DomeManageArg.w, stHttpApi2DomeManageArg.h);
            }
            break;
            case DOME_OPERA_CTRLENS_FOCUS_ONEPUSH:
            {
                lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_ONEPUSH, 0);
            }
            break;
            case DOME_OPERA_PTZCTR_FOCUS_STOP:
            case DOME_OPERA_PTZCTR_FOCUS_ZOOMSTOP:
	        case DOME_OPERA_PTZCTR_FOCUS_FOCUSSTOP:
            {
                ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_STOP, 0, 0);
            }
            break;
            case DOME_OPERA_CTRLENS_FOCUS_LENSRESET:
            {
                lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_LENSRESET, 0);
            }
            break;
            case DOME_OPERA_PTZCTR_PRIVATE_PRESET:
            {
                
                unsigned char u8PresetIndex  = stHttpApi2DomeManageArg.SpeedOrIndex ; 
                unsigned char u8OperationMode = stHttpApi2DomeManageArg.curiseMode; 
                int arg1 = u8OperationMode;
                int arg2 = u8PresetIndex;

                if(getSwitch().bSupportMCU)
                {
                    ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_PRIVATE_PRESET, arg1, arg2);
                }
                else
                {
                    if(u8OperationMode == PTZ_PRIVATE_POINTCTRL_GET)
                    {
                        DOMEDEBUG(DBG_LEVE_INFO, "stHttpApi2DomeManageArg.zoomPos=%d-----start", stHttpApi2DomeManageArg.zoomPos);
                        lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_ZOOMPOSITION, stHttpApi2DomeManageArg.zoomPos);
                        DOMEDEBUG(DBG_LEVE_INFO, "stHttpApi2DomeManageArg.zoomPos=%d-----end", stHttpApi2DomeManageArg.zoomPos);
                        //lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_FOCUSPOSITION, stHttpApi2DomeManageArg.focusPos);
                        ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_PRESET_GO, stHttpApi2DomeManageArg.panPos, stHttpApi2DomeManageArg.tiltPos);

                    }
                }

            }
			break;
            case DOME_OPERA_CTRLENS_MINFOCUS_DISTANCE:
            {
                unsigned int u32MinFocusdis = stHttpApi2DomeManageArg.SpeedOrIndex;
                DOMEDEBUG(DBG_LEVE_INFO, "u32MinFocusdis:%d", u32MinFocusdis);
                lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_MINFOCUS_DISTANCE, u32MinFocusdis);
            }
			break;
            case DOME_OPERA_PTZCTR_PARAMETER_EXPORT :
            {
                ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_PARAMETER_EXPORT);
            }
            break;
            default:
            {
                DOMEDEBUG(DBG_LEVE_WRN, "cmd:%d, %s", cmd, debugTest::Instance()->operactrlcmd2str(cmd));
            }
            break;
            }

            // if(getSwitch().bSupportMCU)
            // {
            //     if(cmd == DOME_OPERA_PTZCTR_STOP && (m_eControlType == DOME_OPERA_PTZCTR_UP || m_eControlType == DOME_OPERA_PTZCTR_DOWN ||
            //     m_eControlType == DOME_OPERA_PTZCTR_LEFT || m_eControlType == DOME_OPERA_PTZCTR_RIGHT || m_eControlType == DOME_OPERA_PTZCTR_LEFTUP ||
            //     m_eControlType == DOME_OPERA_PTZCTR_LEFTDOWN || m_eControlType == DOME_OPERA_PTZCTR_RIGHTUP || m_eControlType == DOME_OPERA_PTZCTR_RIGHTDOWN))
            //     {
            //         DOMEDEBUG(DBG_LEVE_INFO, "One push focus, m_eControlType=%d", m_eControlType);
            
            //         domemanage::Instance()->CtrlWatchMode(break_watchmode);
            //     }
            // }
            dealPtzStopOpera(cmd);

            DOMEDEBUG(DBG_LEVE_INFO, "cmd:%d m_eControlType:%d", cmd, m_eControlType);
            m_eControlType = cmd;

            return dome_ctl_callback_parm();
        }

        void domemanage::impl::dealPtzStopOpera(DOME_OPERA_CTRL_CMD_E cmd)
        {
            if(getSwitch().bSupportMCU)
            {
                if(cmd == DOME_OPERA_PTZCTR_STOP && (m_eControlType == DOME_OPERA_PTZCTR_UP || m_eControlType == DOME_OPERA_PTZCTR_DOWN ||
                m_eControlType == DOME_OPERA_PTZCTR_LEFT || m_eControlType == DOME_OPERA_PTZCTR_RIGHT || m_eControlType == DOME_OPERA_PTZCTR_LEFTUP ||
                m_eControlType == DOME_OPERA_PTZCTR_LEFTDOWN || m_eControlType == DOME_OPERA_PTZCTR_RIGHTUP || m_eControlType == DOME_OPERA_PTZCTR_RIGHTDOWN))
                {
                    DOMEDEBUG(DBG_LEVE_INFO, "One push focus, m_eControlType=%d", m_eControlType);
                    lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_ONEPUSH, 0);	
                    ctrlWatchMode(break_watchmode);
                }
            }
        }

        dome_ctl_callback_parm domemanage::impl::dealOnvifoperaSetCmd(DOME_OPERA_CTRL_CMD_E cmd, const shared_ptr<DomeArgBase> ptrBaseArg)
        {
            shared_ptr<DomeArgDerive<Onvif2DomeManageArg_T>> ptrSonArg;
            try
            {
                /* code */
                ptrSonArg = dynamic_pointer_cast<DomeArgDerive<Onvif2DomeManageArg_T>>(ptrBaseArg);
            }
            catch(const std::exception& e)
            {
                std::cerr << e.what() << '\n';
                return dome_ctl_callback_parm();
            }

            if(!ptrSonArg)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "dynamic_pointer_cast fail");
                return dome_ctl_callback_parm();
            }

            const Onvif2DomeManageArg_T& stOnvif2DomeManageArg = ptrSonArg->getArg();
            switch (cmd)
            {
                case DOME_OPERA_PTZCTR_STOP:
                {
                    ptzctrl::Instance()->ptzControl(cmd, 0, 0);
                    break;
                }
                case DOME_OPERA_PTZCTR_UP:
                case DOME_OPERA_PTZCTR_DOWN:
                case DOME_OPERA_PTZCTR_LEFT:
                case DOME_OPERA_PTZCTR_RIGHT:
                {
                    ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_STOP);
                    domeglobal::msleep_for(100);
                    ptzctrl::Instance()->ptzControl(cmd, stOnvif2DomeManageArg.SpeedOrIndex, 0);
                    break;
                }
                case DOME_OPERA_PTZCTR_LEFTUP:
                case DOME_OPERA_PTZCTR_LEFTDOWN:
                case DOME_OPERA_PTZCTR_RIGHTUP:
                case DOME_OPERA_PTZCTR_RIGHTDOWN:
                {
                    ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_STOP);
                    domeglobal::msleep_for(100);
                    ptzctrl::Instance()->ptzControl(cmd, stOnvif2DomeManageArg.SpeedOrIndex, stOnvif2DomeManageArg.SpeedOrIndex);

                    break;
                }
                case DOME_OPERA_PTZCTR_ZOOM_IN:
                case DOME_OPERA_PTZCTR_ZOOM_OUT:
                case DOME_OPERA_PTZCTR_FOCUS_NEAR:
                case DOME_OPERA_PTZCTR_FOCUS_FAR:
                {
                    ptzctrl::Instance()->ptzControl(cmd, 64, 0);
                    break;
                }
                case DOME_OPERA_PTZCTR_IRIS_OPEN:
                case DOME_OPERA_PTZCTR_IRIS_CLOSE:
                {
                    ptzctrl::Instance()->ptzControl(cmd, 50, 0);
                    break;
                }
                case DOME_OPERA_PTZCTR_PRESET_SET:
                case DOME_OPERA_PTZCTR_PRESET_GO:
                case DOME_OPERA_PTZCTR_PRESET_DELETE:
                {
                    if(getSwitch().bSupportMCU)
                    {
                        ptzctrl::Instance()->ptzControl(cmd, stOnvif2DomeManageArg.point, 0);
                    }
                    else
                    {
                        RS_U32 PointTimesNimUsePercent = CIntfDomeManage::Instance()->TakePointTimesNumUsePercent();
                        if(PointTimesNimUsePercent < 100 && (cmd == DOME_OPERA_PTZCTR_PRESET_GO))
                        {
                            lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_ZOOMPOSITION, stOnvif2DomeManageArg.zoomPos);
                            //lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_FOCUSPOSITION, stHttpApi2DomeManageArg.focusPos);
                            ptzctrl::Instance()->ptzControl(cmd, stOnvif2DomeManageArg.panPos, stOnvif2DomeManageArg.tiltPos);
                            IpcSysJsonPara::DomeParam_t stDomeParam;
                            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);
                            stDomeParam.stDomePointParam.u32PointTimesNum++;
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, true);
                        }
                        else
                        {
                            DOMEDEBUG(DBG_LEVE_ALWAYS, "The number of the preset point calls has reached the limit. This function is no longer unavailable. !!!");
                        }
                    }
                    break;
                }
                case DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP:
                case DOME_OPERA_CTRLENS_FOCUS_STOP:
                case DOME_OPERA_CTRLENS_FOCUS_FOCUSSTOP:
                {
                    lensctrl::Instance()->ZoomFocusControl(cmd, 0);
                   break;
                }
                case DOME_OPERA_PTZCTR_TOUR_DELETE:
                {
                    if (stOnvif2DomeManageArg.s32LineSpeed >= 1 && stOnvif2DomeManageArg.s32LineSpeed <= 4)
                    {
                        ptzctrl::Instance()->ptzControl(cmd, stOnvif2DomeManageArg.s32LineSpeed);
                    }
                    else
                    {
                        DOMEDEBUG(DBG_LEVE_WRN, "stOnvif2DomeManageArg.s32LineSpeed:%d err", stOnvif2DomeManageArg.s32LineSpeed);
                    }
                    break;
                }
                case DOME_OPERA_PTZCTR_TOUR_ADD_PRESET:
                {
                    if (stOnvif2DomeManageArg.s32LineSpeed >= 1 && stOnvif2DomeManageArg.s32LineSpeed <= 4)
                    {
                        ptzctrl::Instance()->ptzControl(cmd, stOnvif2DomeManageArg.s32LineSpeed, stOnvif2DomeManageArg.SpeedOrIndex);
                    }
                    else
                    {
                        DOMEDEBUG(DBG_LEVE_WRN, "stOnvif2DomeManageArg.s32LineSpeed:%d err", stOnvif2DomeManageArg.s32LineSpeed);
                    }
                    break;
                }
                case DOME_OPERA_PTZCTR_TOUR_START:
                {
                    if (stOnvif2DomeManageArg.SpeedOrIndex >= 1 && stOnvif2DomeManageArg.SpeedOrIndex <= 4)
                    {
                        if (m_ptrdomecomfuncHandle && m_ptrdomecomfuncHandle->IsBeltOverTimes() != true)
                        {
                            ptzctrl::Instance()->ptzControl(cmd, stOnvif2DomeManageArg.SpeedOrIndex, stOnvif2DomeManageArg.curiseTime); // tour
                        }
                    }
                    else
                    {
                        DOMEDEBUG(DBG_LEVE_WRN, "stOnvif2DomeManageArg.s32LineSpeed:%d err", stOnvif2DomeManageArg.s32LineSpeed);
                    }
                    break;
                }
                default:
                {
                    DOMEDEBUG(DBG_LEVE_WRN, "cmd:%d, %s", cmd, debugTest::Instance()->operactrlcmd2str(cmd));
                    break;
                }
            }

            dealPtzStopOpera(cmd);

            DOMEDEBUG(DBG_LEVE_INFO, "cmd:%d m_eControlType:%d", cmd, m_eControlType);
            m_eControlType = cmd;
            return dome_ctl_callback_parm();
        }

        dome_ctl_callback_parm domemanage::impl::dealIrledoperaSetCmd(DOME_OPERA_CTRL_CMD_E cmd, const shared_ptr<DomeArgBase> ptrBaseArg)
        {
            shared_ptr<DomeArgDerive<IrLed2DomeManageArg_T>> ptrSonArg;
            try
            {
                /* code */
                ptrSonArg = dynamic_pointer_cast<DomeArgDerive<IrLed2DomeManageArg_T>>(ptrBaseArg);
            }
            catch(const std::exception& e)
            {
                std::cerr << e.what() << '\n';
                return dome_ctl_callback_parm();
            }

            if(!ptrSonArg)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "dynamic_pointer_cast fail");
                return dome_ctl_callback_parm();
            }

            const IrLed2DomeManageArg_T& stIrLed2DomeManageArg = ptrSonArg->getArg();
            if(cmd == DOME_OPERA_PTZCTR_IRLEDTYPE)
            {
                if(m_eControlType == DOME_OPERA_PTZCTR_ZOOM_IN || m_eControlType == DOME_OPERA_PTZCTR_ZOOM_OUT || m_eControlType == DOME_OPERA_PTZCTR_FOCUS_NEAR || m_eControlType == DOME_OPERA_PTZCTR_FOCUS_FAR)
                {
                    m_bIRLEDTypeSendFg = false;	
                }
                else if(m_eControlType == DOME_OPERA_PTZCTR_STOP)
                {
                    m_bIRLEDTypeSendFg = true;			
                }
                if(m_bIRLEDTypeSendFg == false && m_eControlType == DOME_OPERA_PTZCTR_IRLEDTYPE)
                {
                    return dome_ctl_callback_parm();
                }
                ptzctrl::Instance()->ptzControl(cmd, stIrLed2DomeManageArg.ledtype);
            }
            else if(cmd == DOME_OPERA_PTZCTR_IRLED)
            {
                ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_IRLED, stIrLed2DomeManageArg.ledstatus, 0);
            }
            return dome_ctl_callback_parm();
        }

        dome_ctl_callback_parm domemanage::impl::dealIrisoperaCmd(DOME_OPERA_CTRL_CMD_E cmd, const shared_ptr<DomeArgBase> ptrBaseArg)
        {
            shared_ptr<DomeArgDerive<Iris2DomeManageArg_T>> ptrSonArg;
            try
            {
                /* code */
                ptrSonArg = dynamic_pointer_cast<DomeArgDerive<Iris2DomeManageArg_T>>(ptrBaseArg);
            }
            catch(const std::exception& e)
            {
                std::cerr << e.what() << '\n';
                return dome_ctl_callback_parm();
            }

            if(!ptrSonArg)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "dynamic_pointer_cast fail");
                return dome_ctl_callback_parm();
            }

            Iris2DomeManageArg_T& stIris2DomeManageArg = ptrSonArg->getArg();
            switch (cmd)
            {
            case DOME_OPERA_CTRLENS_PIRIS_OPTIMALVAL_GET:
            {
                stIris2DomeManageArg.curOptimalPirisVal = lensctrl::Instance()->GetCurZoomOptimalPirisValue();
            }
            break;
            case DOME_OPERA_CTRLENS_PIRIS_POS_GET:
            {
                stIris2DomeManageArg.destPos = static_cast<int>(lensctrl::Instance()->GetFnoToPirisValue(stIris2DomeManageArg.ispirisfno));
            }
            break;
            case DOME_OPERA_CTRLENS_PIRIS_POS_SET:
            {
                lensctrl::Instance()->ptz_PirisControl(stIris2DomeManageArg.destPos);
            }
            break;
            default:
            break;
            }
            return dome_ctl_callback_parm();
        }

        void domemanage::impl::dealWatchModeoperaSet(DOME_OPERA_CTRL_CMD_E cmd, int arg1, int arg2)
        {
            if(cmd == DOME_OPERA_PTZCTR_LINE_SCAN_START || cmd == DOME_OPERA_PTZCTR_TOUR_START || cmd == DOME_OPERA_PTZCTR_PATTERN_START)
            {
                if(m_ptrdomecomfuncHandle && m_ptrdomecomfuncHandle->IsBeltOverTimes())
                {
                    return ;
                }
            }
            ptzctrl::Instance()->ptzControl(cmd, arg1, arg2);
        }

        shared_ptr<DomeArgBase> domemanage::impl::controlDome(CONTROL_DOME_MODE_E mode, DOME_OPERA_CTRL_CMD_E cmd, const shared_ptr<DomeArgBase> ptrBaseArg)
        {
            auto it = m_funcCallMap.find(mode);
            if(it != m_funcCallMap.end())
            {
                auto req = it->second(cmd, ptrBaseArg);
                if(req.parm)
                {
                    return req.parm;
                }
            }
            return shared_ptr<DomeArgBase>();
        }

        dome_ctl_callback_parm domemanage::impl::dealMcuoperaGetCmd(DOME_OPERA_CTRL_CMD_E cmd, const shared_ptr<DomeArgBase> ptrBaseArg)
        {
            shared_ptr<DomeArgDerive<McuVisca2DomeManageArg_T>> ptrSonArg;
            try
            {
                /* code */
                ptrSonArg = dynamic_pointer_cast<DomeArgDerive<McuVisca2DomeManageArg_T>>(ptrBaseArg);
            }
            catch(const std::exception& e)
            {
                std::cerr << e.what() << '\n';
                return dome_ctl_callback_parm();
            }

            if(!ptrSonArg)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "dynamic_pointer_cast fail");
                return dome_ctl_callback_parm();
            }

            const McuVisca2DomeManageArg_T& stNet2DomeManageArg = ptrSonArg->getArg();

            DomeManage2ViscaMcuArg_T stDomeManage2ViscaMcuArg = {0};
            shared_ptr<DomeArgDerive<DomeManage2ViscaMcuArg_T>> ptr = make_shared<DomeArgDerive<DomeManage2ViscaMcuArg_T>>();
            switch(stNet2DomeManageArg.tag)
            {
                case DOME_OPERA_PTZCTR_SONYRESPOND_ZOOM_POS_INQ:	
                {
                    int zoomValue = 0;
                    lensctrl::Instance()->ptz_GetZoomValue(zoomValue);
                    stDomeManage2ViscaMcuArg.tag = DOME_OPERA_PTZCTR_SONYRESPOND_ZOOM_POS_INQ;
                    stDomeManage2ViscaMcuArg.zoomValue = zoomValue;
                }
                break;
                case DOME_OPERA_PTZCTR_SONYRESPOND_FOCUS_POS_INQ:	
                {
                    int focusValue = 0;
                    lensctrl::Instance()->ptz_GetFocusValue(focusValue);
                    stDomeManage2ViscaMcuArg.tag = DOME_OPERA_PTZCTR_SONYRESPOND_FOCUS_POS_INQ;
                    stDomeManage2ViscaMcuArg.focusValue = focusValue;
                }
                break;

                 case DOME_OPERA_PTZCTR_IRLEDTYPE:
                 {
                    stDomeManage2ViscaMcuArg.tag = DOME_OPERA_PTZCTR_IRLEDTYPE;
                    if(m_stDomeInitArg.stDomeFuncSwitch.bSupportMCUIRLED)
                    {
                        stDomeManage2ViscaMcuArg.ledtype = DPME_IRLED_TYPE_E::DOME_IRLED_TWOGROP;//DOME_IRLED_TWOGROP
                    }
                    else
                    {
                        stDomeManage2ViscaMcuArg.ledtype = DPME_IRLED_TYPE_E::DOME_IRLED_NONE;
                    }
                 }
                break;
                case DOME_OPERA_PTZCTR_LENS_TYPE:
                {
                    stDomeManage2ViscaMcuArg.tag = DOME_OPERA_PTZCTR_LENS_TYPE;
                    stDomeManage2ViscaMcuArg.lenstype = m_stDomeInitArg.s8MainPtype;
                }
                break;
                default:
                {
                    DOMEDEBUG(DBG_LEVE_WRN, "cmd:%d", stNet2DomeManageArg.tag);
                }
                break;
            }
            ptr->setArg(stDomeManage2ViscaMcuArg);
            dome_ctl_callback_parm req;
            req.parm = ptr;
            return req;
        }

        dome_ctl_callback_parm domemanage::impl::dealMS48909operaSetGetCmd(DOME_OPERA_CTRL_CMD_E cmd,  const shared_ptr<DomeArgBase> ptrBaseArg)
        {
            shared_ptr<DomeArgDerive<MS41908DomeManageArg_T>> ptrSonArg;
            try
            {
                /* code */
                ptrSonArg = dynamic_pointer_cast<DomeArgDerive<MS41908DomeManageArg_T>>(ptrBaseArg);
            }
            catch(const std::exception& e)
            {
                std::cerr << e.what() << '\n';
                return dome_ctl_callback_parm();
            }

            if(!ptrSonArg)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "dynamic_pointer_cast fail");
                return dome_ctl_callback_parm();
            }

            const MS41908DomeManageArg_T& stMS41908DomeManageArg = ptrSonArg->getArg();

            shared_ptr<DomeArgDerive<MS41908DomeManageArg_T>> ptr = make_shared<DomeArgDerive<MS41908DomeManageArg_T>>();
            MS41908DomeManageArg_T& stRepMS41908DomeManageArg = ptr->getArg();
            switch(cmd)
            {
                case DOME_OPERA_CTRLENS_FOCUS_ZOOMIN:
				case DOME_OPERA_CTRLENS_FOCUS_ZOOMOUT:
				case DOME_OPERA_CTRLENS_FOCUS_NEAR:
                case DOME_OPERA_CTRLENS_FOCUS_FAR:
                case DOME_OPERA_CTRLENS_FOCUS_STOP:
                case DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP:
                case DOME_OPERA_CTRLENS_FOCUS_FOCUSSTOP:
                {
                    lensctrl::Instance()->ZoomFocusControl(cmd, 0);
                    break;
                }
                case DOME_OPERA_CTRMS41908_SET_ONEPUSH:
                {
                    lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_ONEPUSH, 0);
                    break;
                }
				case DOME_OPERA_CTRLENS_FOCUS_ZOOMPOSITION:
				{
                //     int curZoomPosition = 0;
                //     lensctrl::Instance()->ptz_GetZoomPositionCur(curZoomPosition);
                //     curZoomPosition *= stRepMS41908DomeManageArg.zoom3dptzVal;
				    lensctrl::Instance()->ZoomFocusControl(cmd, stRepMS41908DomeManageArg.zoomVal);
				    break;
				}
                case DOME_OPERA_CTRMS41908_SET_RADPOS:
                {
                    m_ptzPosRadInfo.panPos = stMS41908DomeManageArg.panPos;
                    m_ptzPosRadInfo.tiltPos = stMS41908DomeManageArg.tiltPos;
                    ptz_SetPosRad(stMS41908DomeManageArg.panRad, stMS41908DomeManageArg.TiltRad);
                    break;
                }
                case DOME_OPERA_CTRMS41908_GET_RADPOS:
                {
                    //std::lock_guard<std::mutex> lock(m_posRadlock);
                    pthread_rwlock_rdlock(&m_posRadRwLock);
                    stRepMS41908DomeManageArg.panRad = m_ptzPosRadInfo.posRadh;
                    stRepMS41908DomeManageArg.TiltRad = m_ptzPosRadInfo.posRadv;
                    pthread_rwlock_unlock(&m_posRadRwLock);
                    break;
                }
                case DOME_OPERA_CTRMS41908_GET_ZOOM_VALUE:
                {
                    int zoomval = 0;
                    lensctrl::Instance()->ptz_GetZoomValue(zoomval);
                    stRepMS41908DomeManageArg.zoomVal = zoomval;
                    break;
                }
                case DOME_OPERA_CTRMS41908_GET_FIELD_ANGLEH:
                {
                    int zoomval = 0;
                    lensctrl::Instance()->ptz_GetZoomValue(zoomval);
                    float fieldval = lensctrl::Instance()->GetFieldAngleH(zoomval);
                    stRepMS41908DomeManageArg.fieldangleh = fieldval;
                    break;
                }
                case DOME_OPERA_CTRMS41908_GET_FIELD_ANGLEV:
                {
                    int zoomval = 0;
                    lensctrl::Instance()->ptz_GetZoomValue(zoomval);
                    float fieldval = lensctrl::Instance()->GetFieldAngleV(zoomval);
                    stRepMS41908DomeManageArg.fieldanglev = fieldval;
                    break;
                }
                case DOME_OPERA_CTRLENS_FOCUS_LENSRESET:
                {
                    lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_LENSRESET, 0);
                    break;
                }
                case DOME_OPERA_CTRMS41908_GET_ALLNEED_VAL:
                {
                    int zoomval = 0;
                    float fieldval = 0.0;
                    lensctrl::Instance()->ptz_GetZoomValue(zoomval);
                    stRepMS41908DomeManageArg.zoomVal = zoomval;

                    fieldval = lensctrl::Instance()->GetFieldAngleH(zoomval);
                    stRepMS41908DomeManageArg.fieldangleh = fieldval;
                    fieldval = lensctrl::Instance()->GetFieldAngleV(zoomval);
                    stRepMS41908DomeManageArg.fieldanglev = fieldval;

                    //std::lock_guard<std::mutex> lock(m_posRadlock);
                    pthread_rwlock_wrlock(&m_posRadRwLock);
                    stRepMS41908DomeManageArg.panRad = m_ptzPosRadInfo.posRadh;
                    stRepMS41908DomeManageArg.TiltRad = m_ptzPosRadInfo.posRadv;
                    stRepMS41908DomeManageArg.panPos = m_ptzPosRadInfo.panPos;
                    stRepMS41908DomeManageArg.tiltPos = m_ptzPosRadInfo.tiltPos;
                    pthread_rwlock_unlock(&m_posRadRwLock);
                    break;
                }
                default:
                {
                    DOMEDEBUG(DBG_LEVE_WRN, "cmd:%d", cmd);
                    break;
                }
            }
            MS41908DomeManageArg_T& tmpRepMS41908DomeManageArg = ptr->getArg();
            dome_ctl_callback_parm req;
            req.parm = ptr;
            return req;
        }

        dome_ctl_callback_parm domemanage::impl::dealMcuoperaSetCmd(DOME_OPERA_CTRL_CMD_E cmd,  const shared_ptr<DomeArgBase> ptrBaseArg)
        {
            shared_ptr<DomeArgDerive<McuVisca2DomeManageArg_T>> ptrSonArg;
            try
            {
                /* code */
                ptrSonArg = dynamic_pointer_cast<DomeArgDerive<McuVisca2DomeManageArg_T>>(ptrBaseArg);
            }
            catch(const std::exception& e)
            {
                std::cerr << e.what() << '\n';
                return dome_ctl_callback_parm();
            }

            if(!ptrSonArg)
            {
                DOMEDEBUG(DBG_LEVE_ERR, "dynamic_pointer_cast fail");
                return dome_ctl_callback_parm();
            }

            const McuVisca2DomeManageArg_T& stNet2DomeManageArg = ptrSonArg->getArg();
            switch(stNet2DomeManageArg.tag)
            {
                case DOME_OPERA_CTRLENS_FOCUS_ZOOMIN:
                {
                    DEBUG("\033[1;31;47m [%s]<%d>  DOME_OPERA_CTRLENS_FOCUS_ZOOMIN start \033[0m\n",__FUNCTION__,__LINE__);
                    lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_ZOOMIN, 0);
                    DEBUG("\033[1;31;47m [%s]<%d>  DOME_OPERA_CTRLENS_FOCUS_ZOOMIN end \033[0m\n",__FUNCTION__,__LINE__);
                }
                break;
                case DOME_OPERA_CTRLENS_FOCUS_ZOOMOUT:
                {
                    lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_ZOOMOUT, 0);
                }
                break;
                case DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP:
                {
                     DEBUG("\033[1;31;47m [%s]<%d>  DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP start \033[0m\n",__FUNCTION__,__LINE__);
                    lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP, 0);
                    DEBUG("\033[1;31;47m [%s]<%d>  DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP end \033[0m\n",__FUNCTION__,__LINE__);
                }
                break;
                case DOME_OPERA_CTRLENS_FOCUS_ZOOMPOSITION:
                {
                    DEBUG("\033[1;31;47m [%s]<%d> cmd:%d,stNet2DomeManageArg.focusPos=%d \033[0m\n",__FUNCTION__,__LINE__, cmd, stNet2DomeManageArg.focusPos);
					DEBUG("\033[1;31;47m [%s]<%d> cmd:%d,stNet2DomeManageArg.zoomPos=%d \033[0m\n",__FUNCTION__,__LINE__, cmd, stNet2DomeManageArg.zoomPos);
                    lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_ZOOMPOSITION, stNet2DomeManageArg.zoomPos);
                    
                    if(stNet2DomeManageArg.mucSetOpera)
                    {
                        DEBUG("\033[1;31;47m [%s]<%d> stNet2DomeManageArg.mucSetOpera=%d \033[0m\n",__FUNCTION__,__LINE__, stNet2DomeManageArg.mucSetOpera);
                        
                        ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_REPORT_ZOOM_COMPLETE);     
                    }
				#ifdef _SUPPORT_RS_FOCUS_
                    const DomeFuncSwitch_T& stDomeFuncSwitch = getSwitch();
                    if(stDomeFuncSwitch.bSupportLENSAF)
                    {
                        
                        //const IpcSysJsonPara::Ptz_Set_t* pstPtzSet = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::Ptz_Set_t>(IpcSysJsonPara::TYPE_PTZ_SETING);
                        const IpcSysJsonPara::Ptz_Set_t* pstPtzSet = NULL;
						GetStructPtrM(pstPtzSet, IpcSysJsonPara::Ptz_Set_t, IpcSysJsonPara::TYPE_PTZ_SETING);
                        RS_S32 FocusMode = pstPtzSet->UnitPtzFocus[0].FocusMode;
				
                        if(FocusMode == 2)
                        {	
                        	//const IpcSysJsonPara::DomeParam_t* pstDomeParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::DomeParam_t>(IpcSysJsonPara::TYPE_PTZ);
                        	const IpcSysJsonPara::DomeParam_t* pstDomeParam = NULL;
							GetStructPtrM(pstDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
                        	
                        	if(m_eControlType != 78 && pstDomeParam->stDomeTrackParam.u8AutoTrackSwitch != 1)
                        	{
                        		
								lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_FOCUSPOSITION, stNet2DomeManageArg.focusPos);
                        	}
                        }
                    }
				#endif
                }
                break;
                case DOME_OPERA_CTRLENS_FOCUS_FAR:
                {
                    lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_FAR, 0);
                }
                break;
                case DOME_OPERA_CTRLENS_FOCUS_NEAR:
                {
                    lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_NEAR, 0);
                }
                break;
                case DOME_OPERA_CTRLENS_FOCUS_FOCUSSTOP:
                {
                    lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_FOCUSSTOP, 0);
                }
                break;
                case DOME_OPERA_CTRLENS_FOCUS_FOCUSPOSITION:
                {
                    lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_FOCUSPOSITION, stNet2DomeManageArg.focusPos);
                }
                break;
                case DOME_OPERA_CTRLENS_FOCUS_ONEPUSH:
                {
                    lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_ONEPUSH, 0);
                }
                break;
                case DOME_OPERA_CTRDOME_UP_ICR:	
                {
                    if(stNet2DomeManageArg.photValue == 0)
                    {
                        irledctr::Instance()->irPhotosensitiveSetControl(DPME_PHOTOSENSITIVE_STATUS_E::DOME_PHOTOSENSITIVE_DAY);
                    }
                    else if(stNet2DomeManageArg.photValue == 1)
                    {
                        irledctr::Instance()->irPhotosensitiveSetControl(DPME_PHOTOSENSITIVE_STATUS_E::DOME_PHOTOSENSITIVE_NIGHT);
                    }
                }
                break;
                case DOME_OPERA_CTRDOME_UP_FIRMWARE_VERSION:
                {
                    if(m_eMcuType != stNet2DomeManageArg.mcuType)
                    {
                        m_eMcuType = stNet2DomeManageArg.mcuType;
                    }

                    if(m_mcuVerStr != stNet2DomeManageArg.mcuVersion)
                    {
                        m_mcuVerStr = stNet2DomeManageArg.mcuVersion;
                    }

                    if(m_mcuDateStr != stNet2DomeManageArg.mcuDateTime)
                    {
                        m_mcuDateStr = stNet2DomeManageArg.mcuDateTime;
                    }

					//const IpcSysJsonPara::Ptz_Set_t* pstPtzSet = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::Ptz_Set_t>(IpcSysJsonPara::TYPE_PTZ_SETING);
					const IpcSysJsonPara::Ptz_Set_t* pstPtzSet = NULL;
					GetStructPtrM(pstPtzSet, IpcSysJsonPara::Ptz_Set_t, IpcSysJsonPara::TYPE_PTZ_SETING);
                        
                    if(m_mcuAddrDial != stNet2DomeManageArg.addrDialing || pstPtzSet->UnitPtz[0].Number == 0)
                    {
                        m_mcuAddrDial = stNet2DomeManageArg.addrDialing;
                        if(m_ptrdomecomfuncHandle)
                        {
                            DOMEDEBUG(DBG_LEVE_ALWAYS, "Addr Dial:%d", m_mcuAddrDial);
                            m_ptrdomecomfuncHandle->SetAddrDial(m_mcuAddrDial);
                        }
                    }
                }
                break;
                case DOME_OPERA_CTRDOME_UP_POS_RAD:
                {
                    ptz_SetPosRad(stNet2DomeManageArg.posRadh, stNet2DomeManageArg.posRadv);
                }
                break;
                case DOME_OPERA_CTRDOME_UP_UPGRADE_STATE:		
                {
                    m_stDomeInitArg.funcFeedWatchDog();
                    DOMEDEBUG(DBG_LEVE_ALWAYS, "Mcu upgrade: [%d]", stNet2DomeManageArg.upgradeFg);
                }
                break;
                case DOME_OPERA_CTRDOME_UP_REPORT_CRUISE_TIME:	
                {
                    DOMEDEBUG(DBG_LEVE_INFO, "Mcu panBeltTimesIncrement=%u tiltBeltTimesIncrement=%u", stNet2DomeManageArg.panBeltTimesIncrement, stNet2DomeManageArg.tiltBeltTimesIncrement);
                    if(m_ptrdomecomfuncHandle)
                    {
                        m_ptrdomecomfuncHandle->refreshBeltTime(stNet2DomeManageArg.panBeltTimesIncrement , stNet2DomeManageArg.tiltBeltTimesIncrement);
                    }
                }
                break;
				case DOME_OPERA_CTRDOME_UP_PRESET_STATUS_DOME:
                {
                	int presetNum = stNet2DomeManageArg.presetPos;
					lensctrl::Instance()->SetPresetNum(presetNum);
                    domemanage::Instance()->HandleTourDigitalZoomRate(presetNum);
                }
                break;
                case DOME_OPERA_CTRDOME_UP_MCU_EXPORT_DATA:
                {
                   m_stDomeInitArg.funcUPMcuExportParamToWeb((const char *)stNet2DomeManageArg.mcuDateParameter); 
                }
                break;
                default:
                {
                    DOMEDEBUG(DBG_LEVE_WRN, "cmd:%d", stNet2DomeManageArg.tag);
                }
                break;
            }
            return dome_ctl_callback_parm();
        }

        void domemanage::impl::returnFirstPreset()
        {
            //const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PTZ_INFO_S>(IpcSysJsonPara::TYPE_HK_PTZ_INFO);
            const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
			GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
            if(pHkPtzParam->currentCruiseMode != PTZ_MODE_WATCH_CRUISE)
            {
                //const IpcSysJsonPara::DomeParam_t* pstDomeParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::DomeParam_t>(IpcSysJsonPara::TYPE_PTZ);
                const IpcSysJsonPara::DomeParam_t* pstDomeParam = NULL;
				GetStructPtrM(pstDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
                //const IpcSysJsonPara::PtzScheduleSet_t* pstPtzschedule = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PtzScheduleSet_t>(IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET);
                const IpcSysJsonPara::PtzScheduleSet_t* pstPtzschedule = NULL;
				GetStructPtrM(pstPtzschedule, IpcSysJsonPara::PtzScheduleSet_t, IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET);
                unsigned char u8WatchModetime = pstDomeParam->stDomeWatchModeParam.u8WatchModeTime;
                unsigned char u8WatchModeMode = pstDomeParam->stDomeWatchModeParam.u8WatchModeMode;
                unsigned int u32Watch_Mode_Num = pstDomeParam->stDomeWatchModeParam.u8WatchModeNum;
                unsigned char u8LineScanArea = pstDomeParam->stDomeLineScanParam.u8lineScanArea;
                unsigned char u8LineScanSpeed = pstDomeParam->stDomeLineScanParam.u8lineScanSpeed;
                unsigned char u8Trace_Interval = pstDomeParam->stDomeTourParam.u8TraceInterval;
                unsigned char u8Trace_State = pstDomeParam->stDomeTourParam.u8TraceState;
                unsigned char u8Pattern_State = pstDomeParam->stDomePatternScanParam.u8PatternState;
                unsigned char u8TrackPreset_CusPos = pstDomeParam->stDomeTrackParam.u8TrackPresetCusPos;
                unsigned char u8AutoTrack_Switch = pstDomeParam->stDomeTrackParam.u8AutoTrackSwitch;


                DOMEDEBUG(DBG_LEVE_ALWAYS, "RecoverPtzFlag=%u TourRecoverflag=%u", pstPtzschedule->RecoverPtzFlag, pstPtzschedule->TourRecoverflag);
                if(m_ptrdomecomfuncHandle->IsBeltOverTimes() != true)
                {
                    if(pstPtzschedule->RecoverPtzFlag == parmRecDefaultCruiseFg1)
                    {
                        ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_AUTOPAN_START, 2);/*default cruise*/
                    }
                    else if(pstPtzschedule->RecoverPtzFlag == parmRecPresetCruiseFg2)
                    {
                        ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_RECALL, 5, 0x17);//preset cruise
                    }
                    else if(pstPtzschedule->RecoverPtzFlag == parmRecLineScanFg4)
                    {
                        ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_LINE_SCAN_START, u8LineScanSpeed);//linescan
                    }
                    else if(pstPtzschedule->RecoverPtzFlag == parmRecTourFg5)
                    {
                        if(pstPtzschedule->TourRecoverflag == 1)
                        {
                            ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_TOUR_START, 1, (int)pstPtzschedule->Interval_time[0]);	//tour1
                        }
                        else if(pstPtzschedule->TourRecoverflag == 2)
                        {
                            ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_TOUR_START, 2, (int)pstPtzschedule->Interval_time[1]);	//tour2
                        }
                        else if(pstPtzschedule->TourRecoverflag == 3)
                        {
                            ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_TOUR_START, 3, (int)pstPtzschedule->Interval_time[2]);	//tour3
                        }
                        else if(pstPtzschedule->TourRecoverflag == 4)
                        {
                            ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_TOUR_START, 4, (int)pstPtzschedule->Interval_time[3]);	//tour4
                        }
                    }
                    else if(pstPtzschedule->RecoverPtzFlag == parmRecPatternScanFg6)
                    {
                        
                        ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_PATTERN_START, u8Pattern_State+1);//pattern scan
                    }
                    else if(pstPtzschedule->RecoverPtzFlag == parmRecAutoScanFg7)
                    {
                        ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_AUTOPAN_START,14,0);//auto scan
                    }
                    else
                    {   
                        DEBUG("\e[1;35m [%s]<%d>[lwk][---flagWatchBreak--go--]\033[0m\n",__func__,__LINE__);
                        if(u8AutoTrack_Switch)
                        {
                            unsigned char u8PresetIndex  = u8TrackPreset_CusPos ; 
                            unsigned char u8OperationMode =  0x02; 
                            int arg1 = u8OperationMode;
                            int arg2 = u8PresetIndex;
                            if(getSwitch().bSupportMCU)
                            {
                                const IpcSysJsonPara::DomeParam_t* stDomeParam = NULL;
					            GetStructPtrM(stDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
							    
							    int digitalZoomRate = stDomeParam->stDomePrivateParam.stPrivate_point[u8PresetIndex - 1].digitalZoomPos;
							    domemanage::Instance()->SetDigitalZoomArriveaSsignRate(digitalZoomRate);

                                ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_PRIVATE_PRESET, arg1, arg2);
                            }
                            else
                            {
                                DOMEDEBUG(DBG_LEVE_INFO, "stHttpApi2DomeManageArg.zoomPos");
                                
                                //lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_ZOOMPOSITION, pstDomeParam->stDomePrivateParam.stPrivate_point[u8TrackPreset_CusPos-1].zoomPos);
                                //lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_FOCUSPOSITION, stHttpApi2DomeManageArg.focusPos);
                                ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_PRESET_GO, pstDomeParam->stDomePrivateParam.stPrivate_point[u8TrackPreset_CusPos-1].panPos, pstDomeParam->stDomePrivateParam.stPrivate_point[u8TrackPreset_CusPos-1].tiltPos);
                            }
                        }
                    }
                }
                else
                {
                    DEBUG("\e[1;35m [%s]<%d>[lwk][---flagWatchBreak--go--]\033[0m\n",__func__,__LINE__);
                    if(u8AutoTrack_Switch)
                    {
                        
                        unsigned char u8PresetIndex  = u8TrackPreset_CusPos ; 
                        unsigned char u8OperationMode =  0x02; 
                        int arg1 = u8OperationMode;
                        int arg2 = u8PresetIndex;

                        if(getSwitch().bSupportMCU)
                        {
                            ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_PRIVATE_PRESET, arg1, arg2);
                        }
                        else
                        {
                            DOMEDEBUG(DBG_LEVE_INFO, "stHttpApi2DomeManageArg.zoomPos");
                            
                            //lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_ZOOMPOSITION, pstDomeParam->stDomePrivateParam.stPrivate_point[u8TrackPreset_CusPos-1].zoomPos);
                            //lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_FOCUSPOSITION, stHttpApi2DomeManageArg.focusPos);
                            ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_PRESET_GO, pstDomeParam->stDomePrivateParam.stPrivate_point[u8TrackPreset_CusPos-1].panPos, pstDomeParam->stDomePrivateParam.stPrivate_point[u8TrackPreset_CusPos-1].tiltPos);
                        }
                    }
                }
            }
            else
            {
                DEBUG("\e[1;35m [%s]<%d>[lwk][---flagWatchBreak----]\033[0m\n",__func__,__LINE__);
                ctrlWatchMode(break_not_wait_watchmode);
            }
        }

        void domemanage::impl::ctrlWatchMode(WatchModeCtrlFg_E value)
        {DEBUG("\e[1;35m [%s]<%d>[lwk][-------]\033[0m\n",__func__,__LINE__);
            if(value == break_watchmode)
            {DEBUG("\e[1;35m [%s]<%d>[lwk][-------]\033[0m\n",__func__,__LINE__);
                m_ptrdomecomfuncHandle->BreakWatchMode();
            }
            else if(value == cancle_break_watchmode)
            {DEBUG("\e[1;35m [%s]<%d>[lwk][-------]\033[0m\n",__func__,__LINE__);
                m_ptrdomecomfuncHandle->CancelbreakWatchMode();
            }
            else if(value == continue_watchmode)
            {DEBUG("\e[1;35m [%s]<%d>[lwk][-------]\033[0m\n",__func__,__LINE__);
                m_ptrdomecomfuncHandle->ContinuebreakWatchMode();
            }
            else if(value == break_not_wait_watchmode)
            {
                m_ptrdomecomfuncHandle->NoWaitBreakWatchMode();
            }
        }

		bool domemanage::impl::GetOperationState()
        {
			return m_bOperationstate;
        }
		void domemanage::impl::SetOperationState(bool state)
        { 
			m_bOperationstate = state;
        }
		bool domemanage::impl::GetAutoFocusState(){
			return m_bAutoFocusState;
		}
		void domemanage::impl::SetAutoFocusState(bool state)
		{ 
			m_bAutoFocusState = state;
		}
		void domemanage::impl::ptzCmdStateProcess(DOME_OPERA_CTRL_CMD_E cmd)
        {
			const std::set<DOME_OPERA_CTRL_CMD_E> CmdState = {
										DOME_OPERA_PTZCTR_UP, DOME_OPERA_PTZCTR_DOWN, 
										DOME_OPERA_PTZCTR_LEFT,DOME_OPERA_PTZCTR_RIGHT, 
										DOME_OPERA_PTZCTR_LEFTUP,DOME_OPERA_PTZCTR_LEFTDOWN, 
										DOME_OPERA_PTZCTR_RIGHTUP, DOME_OPERA_PTZCTR_RIGHTDOWN,
										DOME_OPERA_PTZCTR_ZOOM_IN, DOME_OPERA_PTZCTR_ZOOM_OUT, 
										DOME_OPERA_PTZCTR_FOCUS_NEAR,DOME_OPERA_PTZCTR_FOCUS_FAR, 
										DOME_OPERA_PTZCTR_AUTOPAN_START, DOME_OPERA_CTRLENS_FOCUS_ONEPUSH};
			
			
			
			auto searchCmdState = CmdState.find(cmd);
			if (searchCmdState != CmdState.end())
            {
				m_bOperationstate = true;
				if(cmd == DOME_OPERA_CTRLENS_FOCUS_ONEPUSH){
					m_bAutoFocusState = true;
				}
            }
            else if(cmd == DOME_OPERA_PTZCTR_STOP || cmd == DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP || DOME_OPERA_CTRLENS_FOCUS_FOCUSSTOP)
            {
				m_bOperationstate = false;
            }
            
        }

    }

    namespace detail
    {

        domemanage::domemanage():m_impl(std::make_unique<impl>())
        {}
        domemanage::~domemanage()
        {}

        void domemanage::init(const DomeInitArg_T& stDomeInitArg)
        {
            return m_impl->init(stDomeInitArg);
        }
        void domemanage::initTracking()
        {
            return m_impl->initTracking();
        }
        void domemanage::deinitPart()
        {
            return m_impl->deinitPart();
        }
        void domemanage::sendCmdLine(const char* code)
        {
            return m_impl->sendCmdLine(code);
        }
        const DomeFuncSwitch_T& domemanage::getSwitch() const
        {
            return m_impl->getSwitch();
        }
        void domemanage::ptz_GetPosRadInfo(DomePosRadInfo_T &posinfo)
        {
            return m_impl->ptz_GetPosRadInfo(posinfo);
        }
        void domemanage::ptz_SetPosRad(const double posRadh, const double posRadv)
        {
            return m_impl->ptz_SetPosRad(posRadh, posRadv);
        }
        void domemanage::ptz_ExchangeRect(DomeRect_T &srcRect, DomeRect_T &dstRect)
        {
            return m_impl->ptz_ExchangeRect(srcRect, dstRect);
        }
        void domemanage::ptz_GetBeltTimesUsePercent(float& panBeltTimes,float& tiltBeltTimes)
        {
            return m_impl->ptz_GetBeltTimesUsePercent(panBeltTimes, tiltBeltTimes);
        }
        void domemanage::privateZoneGetPosInfo(DomePosRadInfo_T &posinfo)
        {
            return m_impl->privateZoneGetPosInfo(posinfo);
        }
        void domemanage::IntelligentZoneGetPosInfo(DomePosRadInfo_T &posinfo)
        {
            return m_impl->IntelligentZoneGetPosInfo(posinfo);
        }   
        bool domemanage::ptz_isBeltOverTimes()
        {
            return m_impl->ptz_isBeltOverTimes();
        }
        float domemanage::ptz_GetZoomScale()
        {
            return m_impl->ptz_GetZoomScale();
        }
        void domemanage::returnFirstPreset()
        {
            return m_impl->returnFirstPreset();
        }
        void domemanage::setWatchTrack(bool _b)
        {
            return m_impl->setWatchTrack(_b);
        }
        void domemanage::acceptMcuUpradeData(const char *updata, int dataLen)
        {
            return m_impl->acceptMcuUpradeData(updata, dataLen);
        }
        int domemanage::acceptMcuParaImportData(const char *data, int dataLen)
        {
            return m_impl->acceptMcuParaImportData(data, dataLen);
        }
        int  domemanage::acceptStartMcuUpgrade()
        {
            return m_impl->acceptStartMcuUpgrade();
        }
        int  domemanage::acceptUpgradeStmImpl(const char *stmData, int stmDataLen)
        {
            return m_impl->acceptUpgradeStmImpl(stmData, stmDataLen);
        }
        const shared_ptr<DomeArgBase> domemanage::controlDome(CONTROL_DOME_MODE_E mode, DOME_OPERA_CTRL_CMD_E cmd, const shared_ptr<DomeArgBase> ptrBaseArg)
        {
            return m_impl->controlDome(mode, cmd, ptrBaseArg);
        }
        const DOME_MCY_TYPE_E& domemanage::getMcuType()const
        {
            return m_impl->getMcuType();
        }
        const DOME_DIMENSIONS_E& domemanage::getMcuDimensions()const
        {
            return m_impl->getMcuDimensions();
        }
        const string& domemanage::getMcuVer()const
        {
            return m_impl->getMcuVer();
        }
        const string& domemanage::getMcuDate()const
        {
            return m_impl->getMcuDate();
        }

        const unsigned char& domemanage::getMcuAddrDial()const
        {
            return m_impl->getMcuAddrDial();
        }

        void domemanage::GetBeltTimes(unsigned int &panBeltTimes, unsigned int &tiltBeltTimes)
        {
            return m_impl->GetBeltTimes(panBeltTimes, tiltBeltTimes);
        }

        void domemanage::GetBeltTimesMax(unsigned int &panBeltTimesMax, unsigned int &tiltBeltTimesMax)
        {
            return m_impl->GetBeltTimesMax(panBeltTimesMax, tiltBeltTimesMax);
        }

        void domemanage::SetBeltTimes(const unsigned int panBeltTimesMax, const unsigned int tiltBeltTimesMax)
        {
            return m_impl->SetBeltTimes(panBeltTimesMax, tiltBeltTimesMax);
        }

        void domemanage::Save3dPrivacyZonePara(int index, int X, int Y, int Width, int Height)
        {
            return m_impl->Save3dPrivacyZonePara(index, X, Y, Width, Height);
        }

        void domemanage::PrivacyZoneProcess(int index, int& X, int& Y, int& Width, int& Height)
        {
            return m_impl->PrivacyZoneProcess(index, X, Y, Width, Height);
        }

        void domemanage::Save3dintelligentZonePara(int index, Point_t *pZonePoint, int intelligentType, int ruleLine, int scene)
        {
            return m_impl->Save3dintelligentZonePara(index, pZonePoint, intelligentType, ruleLine, scene);
        }

        void domemanage::CoverRefreshDisplayFactor()
        {
            return m_impl->CoverRefreshDisplayFactor();
        }

		void domemanage::SetDigitalZoomCmd(int digitalCmd)
		{
			return m_impl->SetDigitalZoomCmd(digitalCmd);
		}

		void domemanage::SetOpticalZoomFlag(bool opticalZoomFlag, const DomeRsHttpApiInfo_T *pstPtzInfo_t)
		{
			return m_impl->SetOpticalZoomFlag(opticalZoomFlag, pstPtzInfo_t);
		}

        void domemanage::CloseDigitalZoom()
		{
			return m_impl->CloseDigitalZoom();
		}

        void domemanage::SetDigitalZoomArriveaSsignRate(int digitalZoomRate_t)
		{
			return m_impl->SetDigitalZoomArriveaSsignRate(digitalZoomRate_t);
		}

        void domemanage::HandleTourDigitalZoomRate(int presetNum_t)
		{
			return m_impl->HandleTourDigitalZoomRate(presetNum_t);
		}

		void domemanage::SetDigitalZoomEnable(int digitalRatio)
		{
			return m_impl->SetDigitalZoomEnable(digitalRatio);
		}

		int domemanage::GetCurDigitalMultiple()
		{
			return m_impl->GetCurDigitalMultiple();
		}

        int domemanage::GetOpticAndDigitalZoom()
		{
			return m_impl->GetOpticAndDigitalZoom();
		}

		void domemanage::SetInterruptCmdFlag(int interruptFlag)
		{
			return m_impl->SetInterruptCmdFlag(interruptFlag);
		}

        void domemanage::OpenPtzLinkage(int linkageName,int linkageNum)
		{
			return m_impl->OpenPtzLinkage(linkageName,linkageNum);
		}

        void domemanage::ClosePtzLinkage()
		{
			return m_impl->ClosePtzLinkage();
		}

        bool domemanage::GetReturnPtzLinkagePresetStatus()
		{
			return m_impl->GetReturnPtzLinkagePresetStatus();
		}

        void domemanage::ptz_GetPosVal2Mem(int& posValh, int& posValv)
        {
            return m_impl->ptz_GetPosVal2Mem(posValh, posValv);
        }

        void domemanage::ptz_SetPosVal2Parm(const int posValh, const int posValv)
        {
            return m_impl->ptz_SetPosVal2Parm(posValh, posValv);
        }

        bool domemanage::ptz_GetPosVal2Parm(int& posValh, int& posValv)
        {
            return m_impl->ptz_GetPosVal2Parm(posValh, posValv);
        }

        void domemanage::CtrlWatchMode(WatchModeCtrlFg_E value)
		{
			DEBUG("\e[1;35m [%s]<%d>[lwk][-------]\033[0m\n",__func__,__LINE__);
            return m_impl->ctrlWatchMode(value);
        }
		bool domemanage::GetOperationState( )
        {
			return m_impl->GetOperationState();
        }
		void domemanage::SetOperationState(bool state)
        { 
			return m_impl->SetOperationState(state);
        }
		bool domemanage::GetAutoFocusState(){
			return m_impl->GetAutoFocusState();
		}
		void domemanage::SetAutoFocusState(bool state){
			return m_impl->SetAutoFocusState(state);
		}
		void domemanage::ptzCmdStateProcess(DOME_OPERA_CTRL_CMD_E cmd)
        {
			return m_impl->ptzCmdStateProcess(cmd);
        }
        void domemanage::CtrlPrivatePoint(DOME_PRIVATE_POINTCTRL_E type, int index)
        {
			return m_impl->CtrlPrivatePoint(type, index);
        }

    }
}