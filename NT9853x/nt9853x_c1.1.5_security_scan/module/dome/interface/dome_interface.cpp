#include "dome_interface.h"
#include "dome_manage.h"
#include "dome_ptzctrl.h"
#include "dome_ptztrack.h"
#include "dome_managetask.h"
#include "dome_globaldata.h"
#include "lensctrl.h"
#include "iris.h"
#include "irled.h"

namespace dome
{
	namespace domeinterface
	{
		
		namespace netinterface
		{
			DOME_OPERA_CTRL_CMD_E rsprivate2Domecmd(const DOME_RSPRIVATE_CTRLCMD_E &eCmd, const DomeRsPrivateInfo_T *pstPtzInfo)
			{
				if (pstPtzInfo == nullptr || eCmd == DOME_RSPRIVATE_CTRL_Count)
				{
					DOMEDEBUG(DBG_LEVE_ERR, "cmg arg fail !!!");
					return DOME_OPERA_PTZCTR_MAX;
				}

				DOME_OPERA_CTRL_CMD_E localCmd = DOME_OPERA_PTZCTR_MAX;
				auto member_num = datactrl::Instance()->GetRsprivOperaDomeMap().count(eCmd);
				if (0 != member_num)
				{
					auto range = datactrl::Instance()->GetRsprivOperaDomeMap().equal_range(eCmd);
					if (1 == member_num)
					{
						auto it = range.first;
						localCmd = it->second;
					}
					else
					{
						vector<DOME_OPERA_CTRL_CMD_E> matchcmd;
						for (auto i = range.first; i != range.second; ++i)
						{
							std::cout << i->first << ": " << i->second << '\n';
							matchcmd.push_back(i->second);
						}
						localCmd = judgedetialcmd(eCmd, matchcmd, pstPtzInfo);
					}
				}

				//const IpcSysJsonPara::DomeParam_t* pstDomeParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::DomeParam_t>(IpcSysJsonPara::TYPE_PTZ);
				const IpcSysJsonPara::DomeParam_t* pstDomeParam = NULL;
				GetStructPtrM(pstDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
				if(pstDomeParam->stDomeTrackParam.u8AutoTrackSwitch)
				{
					domemanage::Instance()->ptzCmdStateProcess(localCmd);
				}

				if (localCmd != DOME_OPERA_PTZCTR_MAX)
				{
					shared_ptr<DomeArgDerive<Net2DomeManageArg_T>> netarg = make_shared<DomeArgDerive<Net2DomeManageArg_T>>();
					*netarg << pstPtzInfo;
					DOMEDEBUG(DBG_LEVE_INFO, "localCmd:%d-", localCmd);
					DomeTaskQueue<DomeTaskInfo>::Instance()->pushTask(std::move(make_unique<DomeTaskInfo>(DomeTaskType::Dome_Task_Type_RsprivateCtr, localCmd, netarg)));
				}
				else
				{
					DOMEDEBUG(DBG_LEVE_WRN, "rsprivate eCmd:%d", eCmd);
				}
				return localCmd;
			}

			DOME_OPERA_CTRL_CMD_E judgedetialcmd(const DOME_RSPRIVATE_CTRLCMD_E &rsCmd, const vector<DOME_OPERA_CTRL_CMD_E> &matchcmd, const DomeRsPrivateInfo_T *rsptz)
			{
				DOME_OPERA_CTRL_CMD_E retunCmd = DOME_OPERA_PTZCTR_MAX;
				if (2 == matchcmd.size())
				{
					auto cmd1 = matchcmd[0];
					auto cmd2 = matchcmd[1];
					switch (rsCmd)
					{
					case DOME_RSPRIVATE_CTRL_CMD_UP:
					case DOME_RSPRIVATE_CTRL_CMD_DOWN:
					case DOME_RSPRIVATE_CTRL_CMD_LEFT:
					case DOME_RSPRIVATE_CTRL_CMD_RIGHT:
					case DOME_RSPRIVATE_CTRL_CMD_UPLEFT:
					case DOME_RSPRIVATE_CTRL_CMD_UPRIGHT:
					case DOME_RSPRIVATE_CTRL_CMD_DOWNLEFT:
					case DOME_RSPRIVATE_CTRL_CMD_DOWNRIGHT:
					case DOME_RSPRIVATE_CTRL_CMD_AUTOSCAN:
					{
						if (rsptz->flag == PTZ_CTRL_START)
						{
							retunCmd = cmd1 == DOME_OPERA_PTZCTR_STOP ? cmd2 : cmd1;
						}
						else
						{
							retunCmd = DOME_OPERA_PTZCTR_STOP;
						}
					}
					break;
					case DOME_RSPRIVATE_CTRL_CMD_ZOOMIN:
					case DOME_RSPRIVATE_CTRL_CMD_ZOOMOUT:
					case DOME_RSPRIVATE_CTRL_CMD_FOCUSNEAR:
					case DOME_RSPRIVATE_CTRL_CMD_FOCUSFAR:
					{
						if (rsptz->flag == PTZ_CTRL_START)
						{
							retunCmd = cmd1 == DOME_OPERA_PTZCTR_FOCUS_STOP ? cmd2 : cmd1;
						}
						else
						{
							if (0)
							{
								retunCmd = DOME_OPERA_PTZCTR_FOCUS_STOP;
							}
							else
							{
								if (rsCmd == DOME_RSPRIVATE_CTRL_CMD_ZOOMIN || rsCmd == DOME_RSPRIVATE_CTRL_CMD_ZOOMOUT)
								{
									retunCmd = DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP;
											   
								}
								else
								{
									retunCmd = DOME_OPERA_CTRLENS_FOCUS_FOCUSSTOP;
								}
							}
						}
					}
					break;
					case DOME_RSPRIVATE_CTRL_CMD_IRISOPEN:
					case DOME_RSPRIVATE_CTRL_CMD_IRISCLOSE:
					{
						if (rsptz->flag == PTZ_CTRL_START)
						{
							retunCmd = cmd1 == DOME_OPERA_CTRPIRIS_PIRIS_STOP ? cmd2 : cmd1;
						}
						else
						{
							retunCmd = DOME_OPERA_CTRPIRIS_PIRIS_STOP;
						}
					}
					break;
					default:
						break;
					}
				}
				else if (3 == matchcmd.size())
				{
					auto cmd1 = matchcmd[0];
					auto cmd2 = matchcmd[1];
					auto cmd3 = matchcmd[2];

					if (cmd1 == DOME_OPERA_PTZCTR_FOCUS_ZOOMSTOP || cmd2 == DOME_OPERA_PTZCTR_FOCUS_ZOOMSTOP || cmd3 == DOME_OPERA_PTZCTR_FOCUS_ZOOMSTOP)
					{
						if (rsptz->flag == 0)
						{
							retunCmd = DOME_OPERA_PTZCTR_ZOOM_OUT;
						}
						else if (rsptz->flag == 1)
						{
							retunCmd = DOME_OPERA_PTZCTR_ZOOM_IN;
						}
						else
						{
							if (1)
							{
								retunCmd = DOME_OPERA_PTZCTR_STOP;
							}
							else
							{
								retunCmd = DOME_OPERA_PTZCTR_FOCUS_ZOOMSTOP;
							}
						}
					}
					else if (cmd1 == DOME_OPERA_PTZCTR_FOCUS_FOCUSSTOP || cmd2 == DOME_OPERA_PTZCTR_FOCUS_FOCUSSTOP || cmd3 == DOME_OPERA_PTZCTR_FOCUS_FOCUSSTOP)
					{
						if (rsptz->flag == 0)
						{
							retunCmd = DOME_OPERA_PTZCTR_FOCUS_NEAR;
						}
						else if (rsptz->flag == 1)
						{
							retunCmd = DOME_OPERA_PTZCTR_FOCUS_FAR;
						}
						else
						{
							if (1)
							{
								retunCmd = DOME_OPERA_PTZCTR_STOP;
							}
							else
							{
								retunCmd = DOME_OPERA_PTZCTR_FOCUS_FOCUSSTOP;
							}
						}
					}
				}
				else if (4 == matchcmd.size())
				{
					if (rsCmd == DOME_RSPRIVATE_CTRL_CMD_CRUISE)
					{
						enum curiseMode_E
						{
							CURISE_MODE_PRESETCRUISE = 1,
							CURISE_MODE_LINESCANSMALLRAD = 3,
							CURISE_MODE_LINESCANBIGRAD = 4,
							CURISE_MODE_DEFAUTCRUISESTART = 0,
						};

						if (rsptz->flag == PTZ_CTRL_START)
						{
							if (static_cast<curiseMode_E>(rsptz->curiseMode) == CURISE_MODE_PRESETCRUISE)
							{
								retunCmd = DOME_OPERA_PTZCTR_RECALL;
							}
							else if (rsptz->curiseMode == CURISE_MODE_LINESCANSMALLRAD)
							{
								retunCmd = DOME_OPERA_PTZCTR_LINE_SCAN_START;
							}
							else if (rsptz->curiseMode == CURISE_MODE_LINESCANBIGRAD)
							{
								/*if((s32LineSpeed >=0) && (s32LineSpeed <= 2) )
								{
									retunCmd = DOME_OPERA_PTZCTR_RECALL;
									pPtzManager->ptzControl(DOME_OPERA_PTZCTR_RECALL, 223 + s32LineSpeed);
								}*/
								retunCmd = DOME_OPERA_PTZCTR_RECALL;
								// pPtzManager->ptzControl(DOME_OPERA_PTZCTR_RECALL,226);
							}
							else
							{
								retunCmd = DOME_OPERA_PTZCTR_AUTOPAN_START;
								// pPtzManager->ptzControl(DOME_OPERA_PTZCTR_AUTOPAN_START, 2);/*default cruise*/
							}
						}
						else
						{
							retunCmd = DOME_OPERA_PTZCTR_STOP;
						}
					}
					else if (rsCmd == DOME_RSPRIVATE_CTRL_CMD_SETPRESET)
					{
						enum presetMode_E
						{
							PRESET_MODE_SetWatchPoint = 3,
							PRESET_MODE_SetPreset = 1,
							PRESET_MODE_SetPresetElse = 0,
							PRESET_MODE_SetOrClearTour = 4,
						};

						if (static_cast<presetMode_E>(rsptz->curiseMode) == PRESET_MODE_SetWatchPoint)
						{
							retunCmd = DOME_OPERA_PTZCTR_WATCH_POINT_SET;
						}
						else if (static_cast<presetMode_E>(rsptz->curiseMode) == PRESET_MODE_SetPreset || static_cast<presetMode_E>(rsptz->curiseMode) == PRESET_MODE_SetPresetElse)
						{
							retunCmd = DOME_OPERA_PTZCTR_PRESET_SET;
						}
						else if (static_cast<presetMode_E>(rsptz->curiseMode) == PRESET_MODE_SetOrClearTour)
						{
							DEBUG("MsgPTZ SetOrClearTour!");
							if (rsptz->SpeedOrIndex == 0)
							{
								retunCmd = DOME_OPERA_PTZCTR_TOUR_DELETE;
							}
							else
							{
								retunCmd = DOME_OPERA_PTZCTR_TOUR_ADD_PRESET;
							}
						}
						else
						{
							if (rsptz->SpeedOrIndex > 0)
							{
								retunCmd = DOME_OPERA_PTZCTR_PRESET_SET;
							}
						}
					}
				}
				return retunCmd;
			}

			int ctrPtzMode(const DOME_RSPRIVATE_CTRLCMD_E &eCmd, const DomeRsPrivateInfo_T *pstPtzInfo)
			{
				static_assert(sizeof(DomeRsPrivateInfo_T) == sizeof(Net2DomeManageArg_T), "DomeMode::DomeRsPrivateInfo_T && Net2DomeManageArg_T no equel!!!");
				if (pstPtzInfo == nullptr || eCmd >= DOME_RSPRIVATE_CTRL_Count)
				{
					DOMEDEBUG(DBG_LEVE_ERR, "cmg arg fail !!!");
					return -1;
				}

				int s32Index = pstPtzInfo->SpeedOrIndex;
				int s32Speed = pstPtzInfo->SpeedOrIndex;
				int s32Param2 = pstPtzInfo->flag;
				bool bPressing = pstPtzInfo->flag ? false : true;
				int s32Mode = pstPtzInfo->curiseMode; 
				int s32Time = pstPtzInfo->curiseTime;

				bool bPtzCtrlStop = false;
				const char *pPresetPointname = pstPtzInfo->username;

				static char g_PtzConveryFlag = 0; // 1---criuse,2--line ,3--pattern
				static char g_PtzConveryNum = 0;

				IpcSysJsonPara::PtzScheduleSet_t pPtzScheduleParam, pPtzScheduleParmBp;
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET, pPtzScheduleParam);

                rs_memcpy_s(&pPtzScheduleParmBp, sizeof(IpcSysJsonPara::PtzScheduleSet_t), &pPtzScheduleParam, sizeof(IpcSysJsonPara::PtzScheduleSet_t));

				IpcSysJsonPara::PTZ_INFO_S pPtzParam, pPtzParamBp;
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
                
                rs_memcpy_s(&pPtzParamBp, sizeof(IpcSysJsonPara::PTZ_INFO_S), &pPtzParam, sizeof(IpcSysJsonPara::PTZ_INFO_S));

				IpcSysJsonPara::Ptz_Set_t ptzset, ptzsetBp;
				GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SETING, ptzset);

                rs_memcpy_s(&ptzsetBp, sizeof(IpcSysJsonPara::Ptz_Set_t), &ptzset, sizeof(IpcSysJsonPara::Ptz_Set_t));

                if (pIpcJParmManage().getFuncSwitch()->PTZRecoverEnable)
				{
					if ((1 == g_PtzConveryFlag) || (3 == g_PtzConveryFlag))
					{
						if ((eCmd == DOME_RSPRIVATE_CTRL_CMD_CALLPRESET) && (1 <= s32Speed && 4 >= s32Speed))
						{
							g_PtzConveryNum = s32Speed;
						}
						else
						{
							g_PtzConveryFlag = 0;
							g_PtzConveryNum = 0;
							if ((ptzset.UnitPtz[0].reserve & 0xf0) != 0)
							{
								ptzset.UnitPtz[0].reserve &= 0x0f;
								ptzset.UnitPtz[0].reserve &= 0xf0;
                                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SETING, ptzset, true);
								rs_memset_s(&ptzset, sizeof(IpcSysJsonPara::Ptz_Set_t), 0, sizeof(IpcSysJsonPara::Ptz_Set_t));
                                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SETING, ptzset);
                                
								rs_memcpy_s(&ptzsetBp, sizeof(IpcSysJsonPara::Ptz_Set_t), &ptzset, sizeof(IpcSysJsonPara::Ptz_Set_t));
							}
						}
					}
					else
					{
						if ((ptzset.UnitPtz[0].reserve & 0xf0) != 0)
						{
							if ((eCmd == DOME_RSPRIVATE_CTRL_CMD_CALLPRESET) && ((s32Speed == 92) || (s32Speed == 93)))
							{
								;
							}
							else
							{
								g_PtzConveryFlag = 0;
								g_PtzConveryNum = 0;
								ptzset.UnitPtz[0].reserve &= 0x0f;
								ptzset.UnitPtz[0].reserve &= 0xf0;
                                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SETING, ptzset,  true);
								rs_memset_s(&ptzset, sizeof(IpcSysJsonPara::Ptz_Set_t), 0, sizeof(IpcSysJsonPara::Ptz_Set_t));
                                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SETING, ptzset);
                                
								rs_memcpy_s(&ptzsetBp, sizeof(IpcSysJsonPara::Ptz_Set_t), &ptzset, sizeof(IpcSysJsonPara::Ptz_Set_t));
							}
						}
					}
				}

				DEBUG("s32Cmd=%d chNo=%d s32Mode=%d s32Speed=%d s32Index=%d s32Param2=%d", eCmd, pstPtzInfo->chNo, s32Mode, s32Speed, s32Index, s32Param2);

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

				enum curiseMode_E
				{
					CURISE_MODE_PRESETCRUISE = 1,
					CURISE_MODE_LINESCANSMALLRAD = 3,
					CURISE_MODE_LINESCANBIGRAD = 4,
					CURISE_MODE_DEFAUTCRUISESTART = 0,
				};

				switch (eCmd)
				{
				case DOME_RSPRIVATE_CTRL_CMD_AUTOSCAN:
					if (s32Param2 == PTZ_CTRL_START)
					{
						pPtzScheduleParam.RecoverPtzFlag = 7;
					}
					else
					{
						pPtzScheduleParam.RecoverPtzFlag = 0;
					}
					break;
				case DOME_RSPRIVATE_CTRL_CMD_CRUISE:
					if (s32Mode == CURISE_MODE_PRESETCRUISE)
					{
						if (s32Param2 == PTZ_CTRL_START)
						{
							pPtzScheduleParam.RecoverPtzFlag = parmRecPresetCruiseFg2;
						}
					}
					else if (s32Mode == CURISE_MODE_LINESCANSMALLRAD)
					{
						if (s32Param2 == PTZ_CTRL_START)
						{
							if (pIpcJParmManage().getFuncSwitch()->PTZRecoverEnable)
							{
								g_PtzConveryFlag = 2;
								ptzset.UnitPtz[0].reserve = (ptzset.UnitPtz[0].reserve & 0x0f) | (2 << 4);
								ptzset.UnitPtz[0].reserve &= 0xf0;
							}
							/*if (pPTZCtrl->IsBeltOverTimes() != RS_TRUE)
							{
								dealNetoperaSetCmd(DOME_OPERA_PTZCTR_LINE_SCAN_START, s32LineSpeed);
							}*/

							pPtzParam.currentCruiseMode = PTZ_MODE_LINE_SCAN;
							pPtzScheduleParam.RecoverPtzFlag = CURISE_MODE_LINESCANBIGRAD;
						}
						else
						{
							pPtzScheduleParam.RecoverPtzFlag = 0;
						}
					}
					else if (s32Mode == CURISE_MODE_LINESCANBIGRAD)
					{
						if (s32Param2 == PTZ_CTRL_START)
						{
							if (pIpcJParmManage().getFuncSwitch()->PTZRecoverEnable)
							{
								g_PtzConveryFlag = 2;
								ptzset.UnitPtz[0].reserve = (ptzset.UnitPtz[0].reserve & 0x0f) | (2 << 4);
								ptzset.UnitPtz[0].reserve = (ptzset.UnitPtz[0].reserve & 0xf0) | 0x01;
							}
						}
					}
					else
					{
						if (s32Param2 == PTZ_CTRL_START)
						{
							pPtzScheduleParam.RecoverPtzFlag = parmRecDefaultCruiseFg1;
						}
					}
					break;
				case DOME_RSPRIVATE_CTRL_CMD_SETPRESET:
				{
					if (s32Mode == 3)
					{
						if (s32Speed >= 1 && s32Speed <= 255)
						{
							pPtzScheduleParam.RecoverPtzFlag = 3;
						}
					}
					else if (s32Mode == 1 || 0 == s32Mode)
					{
						rs_sprintf_s(pPtzParam.preset_point[s32Index - 1].token, sizeof(pPtzParam.preset_point[s32Index - 1].token), "%d", s32Index);
						pPtzParam.preset_point[s32Index - 1].PresetBusy = 1;
						pPtzParam.preset_point[s32Index - 1].time_interval = 3;//s32Time;
					
						if(pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
						{
							DomePosRadInfo_T stMs41908Pos = {};
							CIntfDomeManage::Instance()->TakeDomePosRadInfo(stMs41908Pos);
							pPtzParam.preset_point[s32Index - 1].panPos = stMs41908Pos.panPos;
							pPtzParam.preset_point[s32Index - 1].tiltPos = stMs41908Pos.tiltPos;
							pPtzParam.preset_point[s32Index - 1].zoomPos = stMs41908Pos.zoomValue;
							pPtzParam.preset_point[s32Index - 1].focusPos = stMs41908Pos.focusValue;
						}

						if (pPresetPointname != NULL)
						{
							if (strlen(pPresetPointname) != 0)
							{
								rs_memset_s(pPtzParam.preset_point[s32Index-1].name, sizeof(pPtzParam.preset_point[s32Index-1].name), 0, sizeof(pPtzParam.preset_point[s32Index-1].name));
								rs_memcpy_s(pPtzParam.preset_point[s32Index-1].name, sizeof(pPtzParam.preset_point[s32Index-1].name), pPresetPointname, sizeof(pPtzParam.preset_point[s32Index-1].name));
							}
						}
					}

					break;
				}
				case DOME_RSPRIVATE_CTRL_CMD_CLEARPRESET:
				{
					pPtzParam.preset_point[s32Index - 1].PresetBusy = 0;
					pPtzParam.preset_point[s32Index - 1].time_interval = 0;
				}
					break;
				case DOME_RSPRIVATE_CTRL_CMD_CALLPRESET:
					if (pIpcJParmManage().getFuncSwitch()->PTZRecoverEnable)
					{
						if (92 == s32Speed)
						{
							g_PtzConveryFlag = 1;
						}
						else if (93 == s32Speed)
						{
							g_PtzConveryFlag = 3;
						}
						if ((1 == g_PtzConveryFlag || 3 == g_PtzConveryFlag) && g_PtzConveryNum != 0)
						{
							ptzset.UnitPtz[0].reserve = (ptzset.UnitPtz[0].reserve & 0x0f) | (g_PtzConveryFlag << 4);
							ptzset.UnitPtz[0].reserve = (ptzset.UnitPtz[0].reserve & 0xf0) | g_PtzConveryNum;
						}
					}
					break;
				case DOME_RSPRIVATE_CTRL_TOUR_START:
					if (domemanage::Instance()->ptz_isBeltOverTimes() != true)
					{
						pPtzParam.currentCruiseMode = PTZ_MODE_TOUR;
					}

					pPtzScheduleParam.TourRecoverflag = s32Speed;
					pPtzScheduleParam.ScheduleTourWayFlag = s32Speed;
					pPtzScheduleParam.Interval_time[s32Speed - 1] = (BYTE)s32Time;
					pPtzScheduleParam.RecoverPtzFlag = 5;
					break;
				case DOME_RSPRIVATE_CTRL_TOUR_STOP:
					pPtzParam.currentCruiseMode = PTZ_NO_CRUISE;
                    pPtzScheduleParam.RecoverPtzFlag = 0;
					break;
				case DOME_RSPRIVATE_CTRL_PATTERN_START:
					if (domemanage::Instance()->ptz_isBeltOverTimes() != true)
					{
						pPtzParam.currentCruiseMode = PTZ_MODE_PATTERN_SCAN;
					}

					pPtzScheduleParam.RecoverPtzFlag = 6;
					break;
				case DOME_RSPRIVATE_CTRL_PRESETPOINT_CHANGENAME:
				{
					DEBUG("MsgPTZ Change name!");
					if (pPresetPointname != NULL)
					{
						if (strlen(pPresetPointname) != 0)
						{
							rs_memset_s(pPtzParam.preset_point[s32Index-1].name, sizeof(pPtzParam.preset_point[s32Index-1].name), 0, sizeof(pPtzParam.preset_point[s32Index-1].name));
							rs_memcpy_s(pPtzParam.preset_point[s32Index-1].name, sizeof(pPtzParam.preset_point[s32Index-1].name), pPresetPointname, sizeof(pPtzParam.preset_point[s32Index-1].name));
						}
					}
				}
					break;
				case DOME_RSPRIVATE_CTRL_WATCHMODE_CRUISESTART:
					{
						DEBUG("MsgPTZ Watch Start!");
						pPtzScheduleParam.RecoverPtzFlag = 0;
						pPtzScheduleParam.TourRecoverflag = 0;
						pPtzParam.currentCruiseMode = PTZ_MODE_WATCH_CRUISE;
					}
					break;
				case DOME_RSPRIVATE_CTRL_WATCHMODE_CRUISESTOP:
					{
						DEBUG("MsgPTZ Watch Stop!");
						pPtzParam.currentCruiseMode = PTZ_NO_CRUISE;
					}
					break;
				case DOME_RSPRIVATE_CTRL_QUICKUSE_WATCHMODESTART:
					{
						DEBUG("MsgPTZ Quickuse Watch Start!");
						pPtzScheduleParam.RecoverPtzFlag = 0;
						pPtzScheduleParam.TourRecoverflag = 0;
						pPtzParam.currentCruiseMode = PTZ_MODE_WATCH_CRUISE;
					}
					break;
				case DOME_RSPRIVATE_CTRL_QUICKUSE_WATCHMODESTOP:
					{
						DEBUG("MsgPtz Quick Watch STOP!");
						pPtzParam.currentCruiseMode = PTZ_NO_CRUISE;
					}
					break;
				case DOME_RSPRIVATE_CTRL_CMD_DEFAULT:
					for (int i = 0; i < 256; ++i)
					{
						pPtzScheduleParam.RecoverPtzFlag = 0;
						pPtzScheduleParam.TourRecoverflag = 0;
						pPtzParam.preset_point[i].time_interval = 0;
						pPtzParam.preset_point[i].PresetBusy = 0;
						rs_memset_s(pPtzParam.preset_point[i].name, sizeof(pPtzParam.preset_point[i].name), 0, sizeof(pPtzParam.preset_point[i].name));
						rs_memset_s(pPtzParam.preset_point[i].token, sizeof(pPtzParam.preset_point[i].token), 0, sizeof(pPtzParam.preset_point[i].token));
						rs_sprintf_s(pPtzParam.preset_point[i].token,  sizeof(pPtzParam.preset_point[i].token), "%d", i+1);
					}
					pPtzParam.currentCruiseMode = PTZ_NO_CRUISE;
					// dealNetoperaSetCmd(PTZ_LOAD_DEFAULT_DATA, 221);

					break;
				default:
					break;
				}
				DEBUG("pPtzParam.currentCruiseMode = %d", pPtzParam.currentCruiseMode);
				auto localcmd = rsprivate2Domecmd(eCmd, pstPtzInfo);
				if(localcmd == DOME_OPERA_PTZCTR_STOP || localcmd == DOME_OPERA_PTZCTR_PRESET_GO || localcmd == DOME_OPERA_PTZCTR_CLEARPRESET)
				{
					bPtzCtrlStop = true;
				}
				if(bPtzCtrlStop)
				{

					if(pPtzParam.currentCruiseMode == PTZ_MODE_WATCH_CRUISE)
					{
						pPtzParam.flagWatchBreak = 1;
						domeinterface::maininterface::ctrlDomeWatchMode(break_watchmode);
					}
					else
					{
						
						pPtzParam.currentCruiseMode = PTZ_NO_CRUISE;
						pPtzScheduleParam.RecoverPtzFlag = 0;
					}
				}


				DEBUG("pPtzParam.currentCruiseMode = %d", pPtzParam.currentCruiseMode);
				if (memcmp(&pPtzScheduleParam, &pPtzScheduleParmBp, sizeof(IpcSysJsonPara::PtzScheduleSet_t)) != 0)
				{
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET, pPtzScheduleParam,  true);
				}

				if (memcmp(&pPtzParam, &pPtzParamBp, sizeof(IpcSysJsonPara::PTZ_INFO_S)) != 0)
				{
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam,  true);
				}

				if (memcmp(&ptzset, &ptzsetBp, sizeof(IpcSysJsonPara::Ptz_Set_t)) != 0)
				{
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SETING, ptzset,  true);
				}

				return 0;
			}
		}

		namespace onvifinterface
		{
			DOME_OPERA_CTRL_CMD_E onvif2Domecmd(const DOME_ONVIF_CTRLCMD_E& eCmd)
			{
				DOME_OPERA_CTRL_CMD_E ret = DOME_OPERA_PTZCTR_MAX;
				auto member_num = datactrl::Instance()->GetOnvifOperaDomeMap().count(eCmd);
				if (0 != member_num)
				{
					auto range = datactrl::Instance()->GetOnvifOperaDomeMap().equal_range(eCmd);
					if (1 == member_num)
					{
						auto it = range.first;
						ret = it->second;
					}
				}
				return ret;
			}

			int ctrPtzMode(const DOME_ONVIF_CTRLCMD_E &eCmd, const DomeRsOnvifInfo_T *pstPtzInfo)
			{
				static_assert(sizeof(DomeRsOnvifInfo_T) == sizeof(Onvif2DomeManageArg_T), "DomeMode::DomeRsOnvifInfo_T && Onvif2DomeManageArg_T no equel!!!");
				if (pstPtzInfo == nullptr || eCmd >= DOME_ONVIF_PTZ_COUNT)
				{
					DOMEDEBUG(DBG_LEVE_ERR, "cmg arg fail !!!");
					return -1;
				}

				DOME_OPERA_CTRL_CMD_E operacmd = onvif2Domecmd(eCmd);

				//const IpcSysJsonPara::DomeParam_t* pstDomeParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::DomeParam_t>(IpcSysJsonPara::TYPE_PTZ);
				const IpcSysJsonPara::DomeParam_t* pstDomeParam = NULL;
				GetStructPtrM(pstDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
				if(pstDomeParam->stDomeTrackParam.u8AutoTrackSwitch)
				{
					domemanage::Instance()->ptzCmdStateProcess(operacmd);
				}

				if(operacmd != DOME_OPERA_PTZCTR_MAX)
				{
					shared_ptr<DomeArgDerive<Onvif2DomeManageArg_T>> netarg = make_shared<DomeArgDerive<Onvif2DomeManageArg_T>>();
					*netarg << pstPtzInfo;
					DOMEDEBUG(DBG_LEVE_INFO, "operacmd:%d-", operacmd);
					DomeTaskQueue<DomeTaskInfo>::Instance()->pushTask(std::move(make_unique<DomeTaskInfo>(DomeTaskType::Dome_Task_Type_OnvifCtr, operacmd, netarg)));
				}
				else
				{
					DOMEDEBUG(DBG_LEVE_ERR, "onvif operacmd is max,eCmd:%d!!!", eCmd);
					return -1;
				}
				return 0;
			}
		}

		namespace httpapiinterface
		{
			DOME_OPERA_CTRL_CMD_E httpapi2Domecmd(const DOME_HTTPAPI_CTRLCMD_E& eCmd)
			{
				auto httpapimap = datactrl::Instance()->GetHttpApiOperaDomeMap();
				auto keypair = httpapimap.find(eCmd);
				if(keypair != httpapimap.end())
				{
					return keypair->second;
				}
				return DOME_OPERA_PTZCTR_MAX;
			}

			int ctrPtzMode(const DOME_HTTPAPI_CTRLCMD_E &eCmd, const DomeRsHttpApiInfo_T *pstPtzInfo)
			{
				static_assert(sizeof(DomeRsHttpApiInfo_T) == sizeof(HttpApi2DomeManageArg_T), "DomeMode::DomeRsHttpApiInfo_T && HttpApi2DomeManageArg_T no equel!!!");
				if (pstPtzInfo == nullptr || eCmd >= DOME_HTTPAPI_CTRL_Count)
				{
					DOMEDEBUG(DBG_LEVE_ERR, "cmg arg fail !!!");
					return -1;
				}


				DOME_OPERA_CTRL_CMD_E operacmd = httpapi2Domecmd(eCmd);

				//const IpcSysJsonPara::DomeParam_t* pstDomeParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::DomeParam_t>(IpcSysJsonPara::TYPE_PTZ);
				const IpcSysJsonPara::DomeParam_t* pstDomeParam = NULL;
				GetStructPtrM(pstDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
				if(pstDomeParam->stDomeTrackParam.u8AutoTrackSwitch)
				{
					DEBUG("\e[1;35m [%s]<%d>operacmd:%d-\033[0m\n",__func__,__LINE__, operacmd);
					domemanage::Instance()->ptzCmdStateProcess(operacmd);
				}

				
				{
					const std::set<DOME_OPERA_CTRL_CMD_E> CmdState = {
											DOME_OPERA_PTZCTR_UP, DOME_OPERA_PTZCTR_DOWN, 
											DOME_OPERA_PTZCTR_LEFT,DOME_OPERA_PTZCTR_RIGHT, 
											DOME_OPERA_PTZCTR_LEFTUP,DOME_OPERA_PTZCTR_LEFTDOWN, 
											DOME_OPERA_PTZCTR_RIGHTUP, DOME_OPERA_PTZCTR_RIGHTDOWN};
					
					struct timeval t_start, t_end;
					static long start,end;
					auto searchCmdState = CmdState.find(operacmd);
					if (searchCmdState != CmdState.end())
					{
						
						gettimeofday(&t_start, NULL);
						start = ((long)t_start.tv_sec)*1000+(long)t_start.tv_usec/1000; 

					}
					else if(operacmd == DOME_OPERA_PTZCTR_STOP && start)
					{
						
						gettimeofday(&t_end, NULL);
						end = ((long)t_end.tv_sec)*1000+(long)t_end.tv_usec/1000;
						if((end-start) < 300 && (end-start) >= 0)
						{
							usleep((300-(end-start)) * 1000);
						}
						start = 0;
						end = 0;		
					}
				}
				
				
				if(pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
				{
					if(operacmd == DOME_OPERA_PTZCTR_ZOOM_OUT || operacmd == DOME_OPERA_PTZCTR_ZOOM_IN || operacmd == DOME_OPERA_PTZCTR_STOP)
					{
						
						{
							int digitalZoomCmd = 0;
							if(operacmd == DOME_OPERA_PTZCTR_ZOOM_IN)
							{
								digitalZoomCmd = 1;
							}
							else if(operacmd == DOME_OPERA_PTZCTR_ZOOM_OUT)
							{
								digitalZoomCmd = 2;
							}
							else
							{
								digitalZoomCmd = 0;
							}
							domemanage::Instance()->SetDigitalZoomCmd(digitalZoomCmd);
						}
						
						{
							if(operacmd == DOME_OPERA_PTZCTR_ZOOM_OUT || operacmd == DOME_OPERA_PTZCTR_STOP)
							{
								bool opticalZoomFlag_t = false;
								if(operacmd == DOME_OPERA_PTZCTR_ZOOM_OUT)
								{
									
									int curZoomValue = 0;
									lensctrl::Instance()->ptz_GetZoomValue(curZoomValue);
									if(curZoomValue >= 16384 && domemanage::Instance()->GetCurDigitalMultiple() > 3)
									{
										operacmd = DOME_OPERA_PTZCTR_STOP;
										opticalZoomFlag_t = true;
									}
									
								}
								domemanage::Instance()->SetOpticalZoomFlag(opticalZoomFlag_t, pstPtzInfo);
							}
						}
					}
					
					if(operacmd == DOME_OPERA_PTZCTR_PRESET_GO || operacmd == DOME_OPERA_PTZCTR_LINE_SCAN_START || operacmd == DOME_OPERA_PTZCTR_PATTERN_START)
					{
						if(operacmd == DOME_OPERA_PTZCTR_PRESET_GO)
						{
							const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
			    			GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
							
							int digitalZoomRate = pHkPtzParam->preset_point[pstPtzInfo->SpeedOrIndex - 1].digitalZoomPos;
							domemanage::Instance()->SetDigitalZoomArriveaSsignRate(digitalZoomRate);
						}
						else if(operacmd == DOME_OPERA_PTZCTR_LINE_SCAN_START)
						{
							const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
			    			GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
							
							int digitalZoomRate = pHkPtzParam->lineScanDigitalZoomPos;
							domemanage::Instance()->SetDigitalZoomArriveaSsignRate(digitalZoomRate);
						}
						else if(operacmd == DOME_OPERA_PTZCTR_PATTERN_START)
						{
							
							int curZoomValue = 0;
							lensctrl::Instance()->ptz_GetZoomValue(curZoomValue);
							if(curZoomValue >= 16384 && domemanage::Instance()->GetCurDigitalMultiple() >= 1)
							{
								domemanage::Instance()->CloseDigitalZoom();
							}
						}
					}
					
					if(operacmd == DOME_OPERA_PTZCTR_PRIVATE_PRESET)
					{
						const IpcSysJsonPara::DomeParam_t* stDomeParam = NULL;
					    GetStructPtrM(stDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
						int digitalZoomRate =stDomeParam->stDomePrivateParam.stPrivate_point[pstPtzInfo->SpeedOrIndex - 1].digitalZoomPos;
						domemanage::Instance()->SetDigitalZoomArriveaSsignRate(digitalZoomRate);
					}
				}
				
				if(operacmd != DOME_OPERA_PTZCTR_MAX)
				{
					shared_ptr<DomeArgDerive<HttpApi2DomeManageArg_T>> netarg = make_shared<DomeArgDerive<HttpApi2DomeManageArg_T>>();
					*netarg << pstPtzInfo;
					DOMEDEBUG(DBG_LEVE_INFO, "operacmd:%d-", operacmd);
					DomeTaskQueue<DomeTaskInfo>::Instance()->pushTask(std::move(make_unique<DomeTaskInfo>(DomeTaskType::Dome_Task_Type_RshttpApiCtr, operacmd, netarg)));
				}
				else
				{
					DOMEDEBUG(DBG_LEVE_ERR, "rshttpapi operacmd is max,eCmd:%d!!!", eCmd);
					return -1;
				}
				return 0;
			}
		}

		namespace irledinterface
		{

			int ctrIrledMode(int mode)
			{
				int ret = 0;
				if (dome::detail::parmCameraIrLedFg::parmCameraIrAutoLedFg2 == mode)
				{
					ret = irledctr::Instance()->irLedStatusSetControl(DPME_IRLED_CTRL_E::DOME_IRLED_AUTO); // auto
				}
				else if (dome::detail::parmCameraIrLedFg::parmCameraIrOffLedFg0 == mode)
				{
					ret = irledctr::Instance()->irLedStatusSetControl(DPME_IRLED_CTRL_E::DOME_IRLED_OFF); // off
				}
				else if (dome::detail::parmCameraIrLedFg::parmCameraIrOnLedFg1 == mode)
				{
					ret = irledctr::Instance()->irLedStatusSetControl(DPME_IRLED_CTRL_E::DOME_IRLED_ON); // on
				}
				return ret;
			}

			int obtainIrledPhotoval(unsigned int &val)
			{
				DPME_PHOTOSENSITIVE_STATUS_E status = irledctr::Instance()->irPhotosensitiveGetControl();
				if (status == DPME_PHOTOSENSITIVE_STATUS_E::DOME_PHOTOSENSITIVE_DAY)
				{
					val = 0;
				}
				else if (status == DPME_PHOTOSENSITIVE_STATUS_E::DOME_PHOTOSENSITIVE_NIGHT)
				{
					val = 1;
				}
				return val;
			}
		}

		namespace lensinterface
		{
			void markNotifyFunc(bool v)
			{
				lensctrl::Instance()->setOperateReady(v);
			}

			int ctrRefreshFpcus()
			{
				lensctrl::Instance()->ZoomFocusControl(DOME_OPERA_CTRLENS_FOCUS_ONEPUSH, 0);
				return 0;
			}

			float obtainCurZoomFocalLength()
			{
				int zoom = 0;
				lensctrl::Instance()->ptz_GetZoomValue(zoom);
				return lensctrl::Instance()->ZoomToFocalLength(zoom);
			}

			void getDisplayFactor(int &factor)
			{
				int actualFactor = 0;
				lensctrl::Instance()->GetLensMaxFactor(actualFactor, factor);
				DEBUG("\033[1;31;47m [%s]<%d> actualFactor:%d, m_s32DisplayFactor:%d\033[0m\n",__FUNCTION__,__LINE__,actualFactor,factor);
			}

			void SetPtzStateDisplayFlag()
			{
				lensctrl::Instance()->SetPtzStateDisplayFlag();
			}
			int PTZ_GetCurZoomDisplayMultiple()
			{
				return lensctrl::Instance()->GetCurZoomDisplayMultiple();
			}
		}

		namespace irisinterface
		{
			int ctrPirisThread(bool bstart)
			{
				if (bstart)
				{
					irisctrl::Instance()->startPirisThread();
				}
				else
				{
					irisctrl::Instance()->stopPirisThread();
				}
				return 0;
			}

			int ctrPirisSize(DOME_IRIS_F_NO_E fno)
			{
				irisctrl::Instance()->ctrPirisFoSize(fno);
				return 0;
			}
		}

		namespace ptztracking
		{
			void ctrUpPictureFlipStateInterface()
			{
				ptztrack::Instance()->upPictureFlipState();
			}

			void ctrSetPicInfoInterface(const int& resW, const int& resH)
			{
				ptztrack::Instance()->setPicInfo(resW, resH);
			}

			void ctrAutoTrackModeInterface(int smartType, bool needSetTrackPoint)
			{
				ptztrack::Instance()->settTrackMode(smartType,MODE_AUTO_TRACK, 1, 0, 0, 0, 0, needSetTrackPoint);
			}

			void ctrManualTrackModeInterface(int x, int y, int w, int h)
			{
				ptztrack::Instance()->settTrackMode(0,MODE_MANUAL_TRACK, 1, x, y, w, h);
			}

			void ctrCancelTrackModeInterface()
			{
				ptztrack::Instance()->settTrackMode(0,MODE_CLOSE_TRACK, 0);
			}

			void setSelfAdaptModeEnable(bool mode)
			{
				ptztrack::Instance()->setSelfAdaptModeEnable(mode);
			}
			
			void setSelfAdaptMaxiMultiple(int multiple)
			{
				ptztrack::Instance()->setSelfAdaptMaxiMultiple(multiple);
			}
			
			void setTrackingTime(unsigned int time)
			{
				ptztrack::Instance()->setTrackingTime(time);
			}

			void callCatchAutoTrackObj(const CTRC_INT_TARGET_T& result_obj)
			{
				ptztrack::Instance()->catchautoTrackobj(result_obj);
			}
		}

		namespace maininterface
		{
			void obtainDomePosRadInfo(DomePosRadInfo_T &info)
			{
				domemanage::Instance()->ptz_GetPosRadInfo(info);
			}

			void obtainCurrentToOriginalRect(DomeRect_T &srcRect, DomeRect_T &dstRect)
			{
				domemanage::Instance()->ptz_ExchangeRect(srcRect, dstRect);
			}

			bool obtainIsBeltTimesCanUse()
			{
				return domemanage::Instance()->ptz_isBeltOverTimes();
			}

			unsigned int obtainBeltTimesUsePercent()
			{
				float panBeltTimesUsePercent = 0;
				float tiltBeltTimesUsePercent = 0;
				unsigned int beltTimesUsePercent = 0;
				domemanage::Instance()->ptz_GetBeltTimesUsePercent(panBeltTimesUsePercent, tiltBeltTimesUsePercent);
				beltTimesUsePercent = max(panBeltTimesUsePercent, tiltBeltTimesUsePercent);
				return beltTimesUsePercent;
			}

			unsigned int obtainPointTimesNumUsePercent()
			{
				//const IpcSysJsonPara::DomeParam_t* pstDomeParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::DomeParam_t>(IpcSysJsonPara::TYPE_PTZ);
				const IpcSysJsonPara::DomeParam_t* pstDomeParam = NULL;
				GetStructPtrM(pstDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);
				unsigned int ponitTimesNumUsePercent = 0;
				ponitTimesNumUsePercent = max(min(static_cast<double>(pstDomeParam->stDomePointParam.u32PointTimesNum) / static_cast<double>(DF_DOME_POINT_TIMES_NUM_MAX)*100.0, 100.0), 0.0);
				return ponitTimesNumUsePercent;
			}

			void Init(const DomeInitArg_T &stDomeInitArg)
			{
				domemanage::Instance()->init(stDomeInitArg);
			}

			void deInit()
			{
				domemanage::Instance()->deinitPart();
			}

			void InitTracking()
			{
				domemanage::Instance()->initTracking();
			}

			int startUpgradeMcu()
			{
				return domemanage::Instance()->acceptStartMcuUpgrade();
			}

			void saveMcuUpgradeData(const char *updata, int dataLen)
			{
				domemanage::Instance()->acceptMcuUpradeData(updata, dataLen);
			}

			int mcuParaImportData(const char *data, int dataLen)
			{
				return domemanage::Instance()->acceptMcuParaImportData(data, dataLen);
			}

			void controlDome(const DOME_OPERA_CTRL_CMD_E &cmd, int arg1, int arg2)
			{
				shared_ptr<DomeArgDerive<App2DomeManageArg_T>> apparg = make_shared<DomeArgDerive<App2DomeManageArg_T>>();
				DomeArgDerive<App2DomeManageArg_T> &arg = *apparg;
				arg->arg1 = arg1;
				arg->arg2 = arg2;
				DomeTaskQueue<DomeTaskInfo>::Instance()->pushTask(std::move(make_unique<DomeTaskInfo>(DomeTaskType::Dome_Task_Type_AppCtr, cmd, apparg)));
			}

			void PTZ_NOMCU_SavePrivacyZonePara(int index, int X,int Y,int Width,int Height)
			{
				domemanage::Instance()->Save3dPrivacyZonePara(index, X, Y, Width, Height);
			}

			void PTZ_NOMCU_PrivacyZoneProcess(int index, int& X, int& Y, int& Width, int& Height)
			{
				domemanage::Instance()->PrivacyZoneProcess(index, X, Y, Width, Height);
			}

			void PTZ_Save3dintelligentZonePara(int index, Point_t *pZonePoint, int intelligentType, int ruleLine, int scene)
			{
				domemanage::Instance()->Save3dintelligentZonePara(index, pZonePoint, intelligentType, ruleLine, scene);
			}

			void PTZ_CoverRefreshDisplayFactor()
			{
				domemanage::Instance()->CoverRefreshDisplayFactor();
			}

			const std::string& getDomeMcuVesion()
			{
				static std::string std;
				if(std.length() == 0)
				{
					std.append("V");
					std.append(domemanage::Instance()->getMcuVer());
					//std.append("_");
					//std += domemanage::Instance()->getMcuDate();
				}
				return std;
			}

			void ctrlDomeWatchMode(WatchModeCtrlFg_E value)
			{
				domemanage::Instance()->CtrlWatchMode(value);
			}

			void SetDigitalZoomRate(int digitalRatio)
			{
				domemanage::Instance()->SetDigitalZoomEnable(digitalRatio);
			}

			void SetScheduledTasksInterruptFlag(int interruptFlag)
			{
				domemanage::Instance()->SetInterruptCmdFlag(interruptFlag);
			}

			void OpenPtzLinkageFlag(int linkageName,int linkageNum)
			{
				domemanage::Instance()->OpenPtzLinkage(linkageName,linkageNum);
			}

			void ClosePtzLinkageFlag()
			{
				domemanage::Instance()->ClosePtzLinkage();
			}

			bool GetReturnPtzLinkagePresetStatusFlag()
			{
				return domemanage::Instance()->GetReturnPtzLinkagePresetStatus();
			}

			void GetCurDigitalMultiple(int &multiple)
			{
				multiple = domemanage::Instance()->GetCurDigitalMultiple();
			}

			void CtrlDomePrivatePoint(DOME_PRIVATE_POINTCTRL_E type, int index)
			{
				domemanage::Instance()->CtrlPrivatePoint(type, index);
			}
		}
	}
}