#include "dome_comfunc.h"
#include "dome_manage.h"
#include "lensctrl.h"
#include "dome_interface.h"
#include "systimemanage.h"

namespace dome
{
    namespace detail
    {
 /**
 *
 *  scheduledTasks
 *
 **/
        struct DomeComFunc::scheduledTasks : public DomeThreadTask
        {
			bool directToLienScanFlag;    
			bool directToTourFlag;        
			bool directToPatternScanFlag; 
			
			int  previousTourNum;   	   
			int  previousPatternScanNum;   
			bool directTourNumFlag; 	   
			bool directPatternScanNumFlag; 

			int InterruptCmdFlag;
			int tasksInterruptClock;      
			bool currentTasksState;
			int  previousPresetNum;   
			bool needCallPresetTasks;  
			bool interruptEndExecuteTasks;   

			bool lineScanRecoverFlag; 
            explicit scheduledTasks():DomeThreadTask("dome_ScheduledTasksProcessTask")      
            {
				tasksInterruptClock = 0;
				InterruptCmdFlag = 0;
				
				currentTasksState = false;
				directToLienScanFlag = false;
				directToTourFlag = false;
				directToPatternScanFlag = false;
				
				previousTourNum = 0;
				previousPatternScanNum = 0;
				directTourNumFlag = false;
				directPatternScanNumFlag = false;
				previousPresetNum = 0;
				needCallPresetTasks = false;
				interruptEndExecuteTasks = false;

				lineScanRecoverFlag = true;
            }

            ~scheduledTasks() noexcept
            {
                // if(m_ThisModeDomeThread)
                // {
                //     m_ThisModeDomeThread->stopModeHandle();
                //     m_ThisModeDomeThread = nullptr;
                // }
            }

            scheduledTasks(const scheduledTasks&) = delete;
            scheduledTasks& operator=(const scheduledTasks&) = delete;

            void runTask() override
            {
				if(domemanage::Instance()->ptz_isBeltOverTimes() == false)
				{
					ScheduledTasksProcessTask();
				}
				else
				{
					
					domeglobal::msleep_for(5000);
				}
            }

			void SetInterruptCmdFlag(int interruptFlag)
			{
				InterruptCmdFlag = interruptFlag;
				if(interruptFlag == 2)
				{
					
					tasksInterruptClock = 0;
					interruptEndExecuteTasks = true;
				}
				else if(interruptFlag == 1)
				{
					currentTasksState = false;
				}
			}

			void GetTasksTimePos(int& weekIndex,int& halfHourIndex)
            {	
				const DateTime_t stCurrTime = SysTimeManage::GetSysTime();
				if((stCurrTime.week >= 0) && (stCurrTime.week < 7))
				{
				    weekIndex = stCurrTime.week;
				}

				halfHourIndex = (stCurrTime.minute / 30) ? (2 * stCurrTime.hour + 1) : (2 * stCurrTime.hour);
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
					SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);
				}
			}
			
			void DealPztLineScanScheduledTasks()
			{

				//DEBUG("\033[1;31;47m [%s]<%d> InterruptCmdFlag:%d,123456  \033[0m\n",__FUNCTION__,__LINE__,InterruptCmdFlag);

				if(InterruptCmdFlag == 1)
				{
					
					tasksInterruptClock = 0;
				}
				else if(InterruptCmdFlag == 2)
				{
					
					++tasksInterruptClock;
					const IpcSysJsonPara::PtzScheduleSet_t* pPtzSchedule = NULL;
					GetStructPtrM(pPtzSchedule, IpcSysJsonPara::PtzScheduleSet_t, IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET);
					//DEBUG("\033[1;31;47m [%s]<%d> tasksInterruptClock:%d,Recovertime:%d,123456  \033[0m\n",__FUNCTION__,__LINE__,tasksInterruptClock,pPtzSchedule->Recovertime);
					if(tasksInterruptClock >= pPtzSchedule->Recovertime)
					{
						
						tasksInterruptClock = 0;
						InterruptCmdFlag = 0;
					}
				}
				else if(InterruptCmdFlag == 0)
				{
					const IpcSysJsonPara::DomeParam_t* stDomeParam = NULL;
					GetStructPtrM(stDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
					
					if(stDomeParam->stDomeLineScanParam.u8lineScanArea == 1)
					{
						const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
						GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
						
						
						if(pHkPtzParam->currentCruiseMode == PTZ_MODE_PATTERN_SCAN || pHkPtzParam->currentCruiseMode == PTZ_MODE_TOUR)
						{
							directToLienScanFlag = true;
							
							//ExecuteStopCmd();
						}

						
						if(pHkPtzParam->currentCruiseMode == PTZ_MODE_WATCH_CRUISE)
						{
							directToLienScanFlag = true;
						}
						
						if(pHkPtzParam->currentCruiseMode == PTZ_NO_CRUISE || directToLienScanFlag || interruptEndExecuteTasks || lineScanRecoverFlag)
						{
							directToLienScanFlag = false;
							interruptEndExecuteTasks = false;
							lineScanRecoverFlag =  false;
							
							IpcSysJsonPara::PTZ_INFO_S pPtzParam{};
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
							pPtzParam.currentCruiseMode = PTZ_MODE_LINE_SCAN;
							pPtzParam.ptzLinkageCruiseOpenStatus = 0;

							
							if(pHkPtzParam->currentCruiseMode == PTZ_MODE_WATCH_CRUISE)
							{
								if(pHkPtzParam->scheduleTasksBreakWatchFlag == 0)
								{
									pPtzParam.scheduleTasksBreakWatchFlag = 1;
								}
							}

							DomeRsHttpApiInfo_T PtzCtrlInfo = {0};
							PtzCtrlInfo.SpeedOrIndex	 = 15;
							PtzCtrlInfo.curiseMode = 3;
							PtzCtrlInfo.flag = PTZ_CTRL_START;
							PtzCtrlInfo.lineSpeed = stDomeParam->stDomeLineScanParam.u8lineScanSpeed;//0:low 1:middle 2:hight

							domeinterface::httpapiinterface::ctrPtzMode(DOME_HTTPAPI_CTRL_LINESCANSMALLRAD, &PtzCtrlInfo);
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);
							currentTasksState = true;
						}
					}
				}
				
			}

			void DealPztTourScheduledTasks(int tasksNum)
			{

				//DEBUG("\033[1;31;47m [%s]<%d> InterruptCmdFlag:%d,tasksNum:%d,123456  \033[0m\n",__FUNCTION__,__LINE__,InterruptCmdFlag,tasksNum);
				if(InterruptCmdFlag == 1)
				{
					
					tasksInterruptClock = 0;
				}
				else if(InterruptCmdFlag == 2)
				{
					
					++tasksInterruptClock;
					const IpcSysJsonPara::PtzScheduleSet_t* pPtzSchedule = NULL;
					GetStructPtrM(pPtzSchedule, IpcSysJsonPara::PtzScheduleSet_t, IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET);
					//DEBUG("\033[1;31;47m [%s]<%d> tasksInterruptClock:%d,Recovertime:%d,123456  \033[0m\n",__FUNCTION__,__LINE__,tasksInterruptClock,pPtzSchedule->Recovertime);
					if(pPtzSchedule->Recovertime == tasksInterruptClock)
					{
						
						tasksInterruptClock = 0;
						InterruptCmdFlag = 0;
					}
				}
				else if(InterruptCmdFlag == 0)
				{
					const IpcSysJsonPara::DomeParam_t* stDomeParam = NULL;
					GetStructPtrM(stDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
					
					if(stDomeParam->stDomeTourParam.u8Trace[tasksNum - 1][0] != 0)
					{
						const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
						GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
						
						
						if(pHkPtzParam->currentCruiseMode == PTZ_MODE_PATTERN_SCAN || pHkPtzParam->currentCruiseMode == PTZ_MODE_LINE_SCAN)
						{
							directToTourFlag = true;
							
							//ExecuteStopCmd();
						}

						
						if(previousTourNum != tasksNum)
						{
							previousTourNum = tasksNum;
							directTourNumFlag = true;
						}

						
						if(pHkPtzParam->currentCruiseMode == PTZ_MODE_WATCH_CRUISE)
						{
							directToTourFlag = true;
						}
						
						if(pHkPtzParam->currentCruiseMode == PTZ_NO_CRUISE || directToTourFlag || directTourNumFlag || interruptEndExecuteTasks)
						{
							directToTourFlag = false;
							directTourNumFlag = false;
							interruptEndExecuteTasks = false;
							
							IpcSysJsonPara::PTZ_INFO_S pPtzParam{};
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
							pPtzParam.currentCruiseMode = PTZ_MODE_TOUR;
							pPtzParam.ptzLinkageCruiseOpenStatus = 0;

							
							if(pHkPtzParam->currentCruiseMode == PTZ_MODE_WATCH_CRUISE)
							{
								if(pHkPtzParam->scheduleTasksBreakWatchFlag == 0)
								{
									pPtzParam.scheduleTasksBreakWatchFlag = 1;
								}
							}
							
							DomeRsHttpApiInfo_T PtzCtrlInfo = {0};
		        			PtzCtrlInfo.curiseMode = 4;
							PtzCtrlInfo.lineSpeed =  tasksNum;
							PtzCtrlInfo.SpeedOrIndex = tasksNum;
		        			PtzCtrlInfo.curiseTime = 15;

							domeinterface::httpapiinterface::ctrPtzMode(DOME_HTTPAPI_CTRL_TOUR_START, &PtzCtrlInfo);
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);
							currentTasksState = true;
						}
				  	}
					else
					{
						
						const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
						GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
						
						if(pHkPtzParam->currentCruiseMode == PTZ_MODE_TOUR)
						{
							
							ExecuteStopCmd();
						}
					}
					
				}
			}

			void DealPztPatternScanScheduledTasks(int tasksNum)
			{

				//DEBUG("\033[1;31;47m [%s]<%d> InterruptCmdFlag:%d,tasksNum:%d,123456  \033[0m\n",__FUNCTION__,__LINE__,InterruptCmdFlag,tasksNum);
				if(InterruptCmdFlag == 1)
				{
					
					tasksInterruptClock = 0;
				}
				else if(InterruptCmdFlag == 2)
				{
					
					++tasksInterruptClock;
					const IpcSysJsonPara::PtzScheduleSet_t* pPtzSchedule = NULL;
					GetStructPtrM(pPtzSchedule, IpcSysJsonPara::PtzScheduleSet_t, IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET);
					//DEBUG("\033[1;31;47m [%s]<%d> tasksInterruptClock:%d,Recovertime:%d,123456  \033[0m\n",__FUNCTION__,__LINE__,tasksInterruptClock,pPtzSchedule->Recovertime);
					if(pPtzSchedule->Recovertime == tasksInterruptClock)
					{
						
						tasksInterruptClock = 0;
						InterruptCmdFlag = 0;
					}
				}
				else if(InterruptCmdFlag == 0)
				{
					const IpcSysJsonPara::DomeParam_t* stDomeParam = NULL;
					GetStructPtrM(stDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
					
					if(stDomeParam->stDomePatternScanParam.u8PatternTrack[tasksNum - 1] == 1)
					{
						const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
						GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
						
						if(pHkPtzParam->currentCruiseMode == PTZ_MODE_TOUR || pHkPtzParam->currentCruiseMode == PTZ_MODE_LINE_SCAN)
						{
							directToPatternScanFlag = true;
							
							//ExecuteStopCmd();
						}
						
						
						if(previousPatternScanNum != tasksNum)
						{
							previousPatternScanNum = tasksNum;
							directPatternScanNumFlag = true;
						}

						
						if(pHkPtzParam->currentCruiseMode == PTZ_MODE_WATCH_CRUISE)
						{
							directToPatternScanFlag = true;
						}
						
						if(pHkPtzParam->currentCruiseMode == PTZ_NO_CRUISE || directToPatternScanFlag || directPatternScanNumFlag || interruptEndExecuteTasks)
						{
							directToPatternScanFlag = false;
							directPatternScanNumFlag = false;
							interruptEndExecuteTasks  = false;
							
							IpcSysJsonPara::PTZ_INFO_S pPtzParam{};
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
							pPtzParam.currentCruiseMode = PTZ_MODE_PATTERN_SCAN;
							pPtzParam.ptzLinkageCruiseOpenStatus = 0;

							
							if(pHkPtzParam->currentCruiseMode == PTZ_MODE_WATCH_CRUISE)
							{
								if(pHkPtzParam->scheduleTasksBreakWatchFlag == 0)
								{
									pPtzParam.scheduleTasksBreakWatchFlag = 1;
								}
							}

							DomeRsHttpApiInfo_T PtzCtrlInfo = {0};
							PtzCtrlInfo.SpeedOrIndex = tasksNum;
							
							domeinterface::httpapiinterface::ctrPtzMode(DOME_HTTPAPI_CTRL_PATTERN_START, &PtzCtrlInfo);
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);
							currentTasksState = true;
						}
					}
					else
					{
						
						const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
						GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
						
						if(pHkPtzParam->currentCruiseMode == PTZ_MODE_PATTERN_SCAN)
						{
							
							ExecuteStopCmd();
						}
					}
				}
				
			}

			void DealPztPresetScheduledTasks(int tasksNum)
			{

				if(InterruptCmdFlag == 1)
				{
					
					tasksInterruptClock = 0;
				}
				else if(InterruptCmdFlag == 2)
				{
					
					++tasksInterruptClock;
					const IpcSysJsonPara::PtzScheduleSet_t* pPtzSchedule = NULL;
					GetStructPtrM(pPtzSchedule, IpcSysJsonPara::PtzScheduleSet_t, IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET);
					//DEBUG("\033[1;31;47m [%s]<%d> tasksInterruptClock:%d,Recovertime:%d,123456  \033[0m\n",__FUNCTION__,__LINE__,tasksInterruptClock,pPtzSchedule->Recovertime);
					if(pPtzSchedule->Recovertime == tasksInterruptClock)
					{
						
						tasksInterruptClock = 0;
						InterruptCmdFlag = 0;
					}
				}
				else if(InterruptCmdFlag == 0)
				{
					const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
					GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);

					
					if(pHkPtzParam->preset_point[tasksNum - 1].PresetBusy == 1)
					{
						
						if(previousPresetNum != tasksNum)
						{
							needCallPresetTasks = true;
						}
						
						if(pHkPtzParam->currentCruiseMode != PTZ_NO_CRUISE || needCallPresetTasks || interruptEndExecuteTasks)
						{
							
							DomeRsHttpApiInfo_T PtzCtrlInfo = {0};
							PtzCtrlInfo.flag = 0;
							PtzCtrlInfo.SpeedOrIndex = tasksNum;
							domeinterface::httpapiinterface::ctrPtzMode(DOME_HTTPAPI_CTRL_CMD_CALLPRESET, &PtzCtrlInfo);

							needCallPresetTasks = false;
							interruptEndExecuteTasks = false;
							previousPresetNum = tasksNum;

							if(pHkPtzParam->currentCruiseMode != PTZ_NO_CRUISE)
							{
								IpcSysJsonPara::PTZ_INFO_S pPtzParam{};
								GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
								
								if(pHkPtzParam->currentCruiseMode == PTZ_MODE_WATCH_CRUISE)
								{
									if(pHkPtzParam->scheduleTasksBreakWatchFlag == 0)
									{
										pPtzParam.scheduleTasksBreakWatchFlag = 1;
									}
								}
								pPtzParam.currentCruiseMode = PTZ_NO_CRUISE;
								SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);
							}
							currentTasksState = true;
						}
					}
				}
			}

			void ExecuteScheduledTasks(int weekIndex,int halfHourIndex)
            {
            	const IpcSysJsonPara::PtzScheduleSet_t* pPtzSchedule = NULL;
				GetStructPtrM(pPtzSchedule, IpcSysJsonPara::PtzScheduleSet_t, IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET);
				
				if(pPtzSchedule->PtzScheduleTasks[weekIndex][halfHourIndex].PtzScheduledTasksName > 1)
				{
					if(pPtzSchedule->PtzScheduleTasks[weekIndex][halfHourIndex].PtzScheduledTasksName == 2)
					{
						
						DealPztLineScanScheduledTasks();
					}
					else if(pPtzSchedule->PtzScheduleTasks[weekIndex][halfHourIndex].PtzScheduledTasksName == 3)
					{
						
						int tourTasksNum = pPtzSchedule->PtzScheduleTasks[weekIndex][halfHourIndex].PtzScheduledTasksNum;
						if(tourTasksNum >= 1)
						{
							DealPztTourScheduledTasks(tourTasksNum);
						}
					}
					else if(pPtzSchedule->PtzScheduleTasks[weekIndex][halfHourIndex].PtzScheduledTasksName == 4)
					{
						
						int patternTasksNum = pPtzSchedule->PtzScheduleTasks[weekIndex][halfHourIndex].PtzScheduledTasksNum;
						if(patternTasksNum >= 1)
						{
							DealPztPatternScanScheduledTasks(patternTasksNum);
						}
					}
					else if(pPtzSchedule->PtzScheduleTasks[weekIndex][halfHourIndex].PtzScheduledTasksName == 5)
					{
						
						int presetTasksNum = pPtzSchedule->PtzScheduleTasks[weekIndex][halfHourIndex].PtzScheduledTasksNum;
						if(presetTasksNum >= 1)
						{
							DealPztPresetScheduledTasks(presetTasksNum);
						}
					}
				}
				else
				{
					if(currentTasksState == true)
					{
						
						const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
						GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
						
						if(pHkPtzParam->currentCruiseMode == PTZ_MODE_LINE_SCAN || pHkPtzParam->currentCruiseMode == PTZ_MODE_TOUR || pHkPtzParam->currentCruiseMode == PTZ_MODE_PATTERN_SCAN)
						{
							
							ExecuteStopCmd();
							currentTasksState = false;
						}

						
						if(pHkPtzParam->scheduleTasksBreakWatchFlag == 1)
						{
							IpcSysJsonPara::PTZ_INFO_S pPtzParam{};
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
							
							pPtzParam.currentCruiseMode = PTZ_MODE_WATCH_CRUISE;
							pPtzParam.scheduleTasksBreakWatchFlag = 0;
							domemanage::Instance()->CtrlWatchMode(continue_watchmode);
							interruptEndExecuteTasks = true;  
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);
						}
					}
					
					if(InterruptCmdFlag == 2)
					{
						InterruptCmdFlag = 0;
					}
				}
			}
			void ScheduledTasksProcessTask()
            {	
            	
            	const IpcSysJsonPara::PtzScheduleSet_t* pPtzSchedule = NULL;
				GetStructPtrM(pPtzSchedule, IpcSysJsonPara::PtzScheduleSet_t, IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET);
				if(pPtzSchedule->CruiseSwhich == true)
				{
					
					int as32WeekIndex = 0;
					int u32HalfHourIndex = 0;
					GetTasksTimePos(as32WeekIndex,u32HalfHourIndex);
					
					ExecuteScheduledTasks(as32WeekIndex,u32HalfHourIndex);
				}
				else
				{

					if(currentTasksState == true)
					{
						
						const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
						GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
						
						if(pHkPtzParam->currentCruiseMode == PTZ_MODE_LINE_SCAN || pHkPtzParam->currentCruiseMode == PTZ_MODE_TOUR || pHkPtzParam->currentCruiseMode == PTZ_MODE_PATTERN_SCAN)
						{
							
							ExecuteStopCmd();
							currentTasksState = false;
						}

						
						if(pHkPtzParam->scheduleTasksBreakWatchFlag == 1)
						{
							IpcSysJsonPara::PTZ_INFO_S pPtzParam{};
							GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
							
							pPtzParam.currentCruiseMode = PTZ_MODE_WATCH_CRUISE;
							pPtzParam.scheduleTasksBreakWatchFlag = 0;
							domemanage::Instance()->CtrlWatchMode(continue_watchmode);
							interruptEndExecuteTasks = true;
							SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);
						}
					}
					
					if(InterruptCmdFlag == 2)
					{
						InterruptCmdFlag = 0;
					}
				}
				
				domeglobal::msleep_for(1000);
			}
 
		};
    }
    namespace detail
    {
    	
        void DomeComFunc::InitScheduledTasksHandle()
        {
            //return;
            if(!m_ptrScheduledTasksHandle)
            {
                m_ptrScheduledTasksHandle = make_shared<scheduledTasks>();
                DomeThreadPool::Instance()->Access().pushThread<DomeCricThread>(m_ptrScheduledTasksHandle.get());
            }
        }

		void DomeComFunc::SetInterruptCmdFlag(int interruptFlag)
		{
			if(m_ptrScheduledTasksHandle)
			{
				m_ptrScheduledTasksHandle->SetInterruptCmdFlag(interruptFlag);
			}
		}
    }

}

