#include "dome_comfunc.h"
#include "dome_manage.h"
#include "lensctrl.h"
#include "dome_interface.h"
#include "dome_ptzctrl.h"

namespace dome
{
    namespace detail
    {
 /**
 *
 *  ptzLinkage
 *
 **/
        struct DomeComFunc::ptzLinkage : public DomeThreadTask
        {
			bool ptzLinkageEnable; 	
			int ptzLinkageName;    	
			int ptzLinkageNum;    	
			bool ReturnPtzLinkagePresetStatus; 
			int firstPtzLinkageCruiseStatus;   
			
            explicit ptzLinkage(int ptzLinkageStatus):DomeThreadTask("dome_ptzLinkageProcessTask"),firstPtzLinkageCruiseStatus(ptzLinkageStatus)  
            {
				ptzLinkageEnable = false;
				ptzLinkageName = 0;
				ptzLinkageNum = 1;
				ReturnPtzLinkagePresetStatus = false;
            }

            ~ptzLinkage() noexcept
            {
                // if(m_ThisModeDomeThread)
                // {
                //     m_ThisModeDomeThread->stopModeHandle();
                //     m_ThisModeDomeThread = nullptr;
                // }
            }

            ptzLinkage(const ptzLinkage&) = delete;
            ptzLinkage& operator=(const ptzLinkage&) = delete;

            void runTask() override
            {
				if(domemanage::Instance()->ptz_isBeltOverTimes() == false)
				{
					ptzLinkageProcessTask();
				}
				else
				{
					
					domeglobal::msleep_for(5000);
				}
            }

			bool getReturnPtzLinkagePresetStatus()
			{
				return ReturnPtzLinkagePresetStatus;
			}
			void setPtzLinkageStartPreset()
			{
				IpcSysJsonPara::PTZ_INFO_S pPtzParam, pPtzParamBp;
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
				rs_memcpy_s(&pPtzParamBp, sizeof(IpcSysJsonPara::PTZ_INFO_S), &pPtzParam, sizeof(IpcSysJsonPara::PTZ_INFO_S));

				IpcSysJsonPara::PtzScheduleSet_t pPtzScheduleParam{}, pPtzScheduleParmBp{};
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET, pPtzScheduleParam);
				rs_memcpy_s(&pPtzScheduleParmBp, sizeof(IpcSysJsonPara::PtzScheduleSet_t), &pPtzScheduleParam, sizeof(IpcSysJsonPara::PtzScheduleSet_t));

				IpcSysJsonPara::DomeParam_t stDomeParam, stDomeParamBp;
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);
				rs_memcpy_s(&stDomeParamBp, sizeof(IpcSysJsonPara::DomeParam_t), &stDomeParam, sizeof(IpcSysJsonPara::DomeParam_t));
				
				
				unsigned char u8PresetIndex  = 51 ; 
				unsigned char u8OperationMode =  0x01; 
				int arg1 = u8OperationMode;
				int arg2 = u8PresetIndex;

				
				int digitalZoomMultiple = 0;
				CIntfDomeManage::Instance()->GetCurDigitalMultiple(digitalZoomMultiple);
				stDomeParam.stDomePrivateParam.stPrivate_point[u8PresetIndex - 1].digitalZoomPos = digitalZoomMultiple;

				ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_PRIVATE_PRESET, arg1, arg2);

				
				if(pPtzParam.currentCruiseMode == PTZ_MODE_WATCH_CRUISE)
				{
					pPtzParam.flagWatchBreak = 1;
					domemanage::Instance()->CtrlWatchMode(break_watchmode);
				}
				else
				{
					
					pPtzParam.currentCruiseMode = PTZ_NO_CRUISE;  
					pPtzScheduleParam.RecoverPtzFlag = 0;
				}
				domemanage::Instance()->SetInterruptCmdFlag(1);

				if (memcmp(&pPtzParam, &pPtzParamBp, sizeof(IpcSysJsonPara::PTZ_INFO_S)) != 0)
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam,  true);
				}
				if (memcmp(&pPtzScheduleParam, &pPtzScheduleParmBp, sizeof(IpcSysJsonPara::PtzScheduleSet_t)) != 0)
				{
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET, pPtzScheduleParam,  true);
				}
				if (memcmp(&stDomeParam, &stDomeParamBp, sizeof(IpcSysJsonPara::DomeParam_t)) != 0)
				{
					SET_JSON_PARAME(pIpcJParmManage(),  IpcSysJsonPara::TYPE_PTZ, stDomeParam, true);
				}
				domeglobal::msleep_for(1000);
			}

			void returnPtzLinkageStartPreset()
			{
				unsigned char u8PresetIndex  = 51 ; 
				unsigned char u8OperationMode =  0x02; 
				int arg1 = u8OperationMode;
				int arg2 = u8PresetIndex;

				const IpcSysJsonPara::DomeParam_t* stDomeParam = NULL;
				GetStructPtrM(stDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
				
				int digitalZoomRate = stDomeParam->stDomePrivateParam.stPrivate_point[u8PresetIndex - 1].digitalZoomPos;
				domemanage::Instance()->SetDigitalZoomArriveaSsignRate(digitalZoomRate);
				ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_PRIVATE_PRESET, arg1, arg2);
				
                domeglobal::msleep_for(3000);
			}

			void OpenPtzLinkage(int linkageName,int linkageNum)
			{
				
				setPtzLinkageStartPreset();
				ptzLinkageEnable = true;
				ptzLinkageName = linkageName;
				ptzLinkageNum = linkageNum;
			}

			void ClosePtzLinkage()
			{
				ReturnPtzLinkagePresetStatus = true;
			}

			bool GetReturnPtzLinkagePresetStatus()
			{
				return ReturnPtzLinkagePresetStatus;
			}

			void ExecuteStopCmd()
            {	
				IpcSysJsonPara::PTZ_INFO_S pPtzParam{};
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);

				DomeRsHttpApiInfo_T PtzCtrlInfo = {0};
				domeinterface::httpapiinterface::ctrPtzMode(DOME_HTTPAPI_CTRL_STOP, &PtzCtrlInfo);
				
				if(pPtzParam.currentCruiseMode != PTZ_NO_CRUISE)
				{
					pPtzParam.currentCruiseMode = PTZ_NO_CRUISE;
					pPtzParam.ptzLinkageCruiseOpenStatus = 0;
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);
				}
			}

			void DealPztTourScheduledTasks(int tasksNum)
			{
				const IpcSysJsonPara::DomeParam_t* stDomeParam = NULL;
				GetStructPtrM(stDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
				
				if(stDomeParam->stDomeTourParam.u8Trace[tasksNum - 1][0] != 0)
				{
					
					IpcSysJsonPara::PTZ_INFO_S pPtzParam{};
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
					pPtzParam.currentCruiseMode = PTZ_MODE_TOUR;
					pPtzParam.ptzLinkageCruiseOpenStatus = 1;
					
					DomeRsHttpApiInfo_T PtzCtrlInfo = {0};
					PtzCtrlInfo.curiseMode = 4;
					PtzCtrlInfo.lineSpeed =  tasksNum;
					PtzCtrlInfo.SpeedOrIndex = tasksNum;
					PtzCtrlInfo.curiseTime = 15;

					domeinterface::httpapiinterface::ctrPtzMode(DOME_HTTPAPI_CTRL_TOUR_START, &PtzCtrlInfo);
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);
				}
			}

			void DealPztPatternScanScheduledTasks(int tasksNum)
			{
				const IpcSysJsonPara::DomeParam_t* stDomeParam = NULL;
				GetStructPtrM(stDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
				
				if(stDomeParam->stDomePatternScanParam.u8PatternTrack[tasksNum - 1] == 1)
				{
					
					IpcSysJsonPara::PTZ_INFO_S pPtzParam{};
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
					pPtzParam.currentCruiseMode = PTZ_MODE_PATTERN_SCAN;
					pPtzParam.ptzLinkageCruiseOpenStatus = 1;

					DomeRsHttpApiInfo_T PtzCtrlInfo = {0};
					PtzCtrlInfo.SpeedOrIndex = tasksNum;
					
					domeinterface::httpapiinterface::ctrPtzMode(DOME_HTTPAPI_CTRL_PATTERN_START, &PtzCtrlInfo);
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);
				}
			}

			void DealPztPresetScheduledTasks(int tasksNum)
			{
				const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
				GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);

				
				if(pHkPtzParam->preset_point[tasksNum - 1].PresetBusy == 1)
				{
					
					DomeRsHttpApiInfo_T PtzCtrlInfo = {0};
					PtzCtrlInfo.flag = 0;
					PtzCtrlInfo.SpeedOrIndex = tasksNum;
					domeinterface::httpapiinterface::ctrPtzMode(DOME_HTTPAPI_CTRL_CMD_CALLPRESET, &PtzCtrlInfo);

					IpcSysJsonPara::PTZ_INFO_S pPtzParam{};
					GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
					pPtzParam.currentCruiseMode = PTZ_NO_CRUISE;
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);
				}
			}

			void ExecuteScheduledTasks(int linkageName,int linkageNum)
            {
				if(linkageName == 0)
				{
					
					if(linkageNum >= 1)
					{
						DealPztPresetScheduledTasks(linkageNum);
					}
				}
				else if(linkageName == 1)
				{
					
					if(linkageNum >= 1)
					{
						DealPztTourScheduledTasks(linkageNum);
					}

				}
				else if(linkageName == 2)
				{
					
					if(linkageNum >= 1)
					{
						DealPztPatternScanScheduledTasks(linkageNum);
					}
				}
				
				ptzLinkageEnable = false;
				ptzLinkageName = 0;
				ptzLinkageNum = 0;
			}

			void ptzLinkageProcessTask()
            {	
				if(ptzLinkageEnable == true)
				{
					
					ExecuteScheduledTasks(ptzLinkageName,ptzLinkageNum);
				}
				else
				{
					if(ReturnPtzLinkagePresetStatus == true)
					{
						
						ExecuteStopCmd();
						domeglobal::msleep_for(200);
						returnPtzLinkageStartPreset();
						ReturnPtzLinkagePresetStatus = false;

						
						const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
						GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
						if(pHkPtzParam->flagWatchBreak == 1)
						{
							IpcSysJsonPara::PTZ_INFO_S pPtzParam{};
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
							
							pPtzParam.currentCruiseMode = PTZ_MODE_WATCH_CRUISE;
							pPtzParam.flagWatchBreak = 0;
							domemanage::Instance()->CtrlWatchMode(continue_watchmode);
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);
						}
						domemanage::Instance()->SetInterruptCmdFlag(2);
					}
					
					
					if(firstPtzLinkageCruiseStatus == 1)
					{
						IpcSysJsonPara::PTZ_INFO_S pPtzParam{};
						GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
						
						pPtzParam.currentCruiseMode = PTZ_NO_CRUISE;
						pPtzParam.ptzLinkageCruiseOpenStatus = 0;
						firstPtzLinkageCruiseStatus = 0;
						SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);
					}
					
					domeglobal::msleep_for(1000);
				}
			}
 
		};
    }
    namespace detail
    {
    	
        void DomeComFunc::InitPtzLinkageHandle(int ptzLinkageStatus)
        {
            //return;
            if(!m_ptrPtzLinkageHandle)
            {
                m_ptrPtzLinkageHandle = make_shared<ptzLinkage>(ptzLinkageStatus);
                DomeThreadPool::Instance()->Access().pushThread<DomeCricThread>(m_ptrPtzLinkageHandle.get());
            }
        }

		void DomeComFunc::OpenPtzLinkage(int linkageName,int linkageNum)
		{
			if(m_ptrPtzLinkageHandle)
			{
				m_ptrPtzLinkageHandle->OpenPtzLinkage(linkageName,linkageNum);
			}
		}

		void DomeComFunc::ClosePtzLinkage()
		{
			if(m_ptrPtzLinkageHandle)
			{
				m_ptrPtzLinkageHandle->ClosePtzLinkage();
			}
		}

		bool DomeComFunc::GetReturnPtzLinkagePresetStatus()
		{
			if(m_ptrPtzLinkageHandle)
			{
				return m_ptrPtzLinkageHandle->GetReturnPtzLinkagePresetStatus();
			}
			return false;
		}
    }

}

