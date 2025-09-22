#include "dome_ptztrack.h"
#include "dome_manage.h"
#include "lensctrl.h"
#include "intelligent.h"

namespace domeptzfunc
{
	namespace intobj
	{
		void _obj_point_t_::transRes(const RESSIZE_T &res, const float &ox, const float &oy)
		{
			this->x *= static_cast<float>(res.w);
			this->y *= static_cast<float>(res.h);
			// this->dx = std::abs(ox - this->x);
			// this->dy = std::abs(oy - this->y);
			this->dx = ox;
			this->dy = oy;
		}

		void _obj_point_t_::resTransRes(const RESSIZE_T &srcres, const RESSIZE_T &dstres)
		{
			this->x = (this->x / srcres.w) * dstres.w;
			this->y = (this->y / srcres.h) * dstres.h;
		}

		void _obj_point_t_::average(const float &num)
		{
			this->x /= num;
			this->y /= num;
		}

		bool _obj_point_t_::operator<(const _obj_point_t_ &s)
		{
			// float f1 = std::sqrt(std::pow((this->dx - this->x), 2) + std::pow((this->dy - this->y), 2));
			// float f2 = std::sqrt(std::pow((this->dx - s.x), 2) + std::pow((this->dy - s.y), 2));
			// DEBUG("\033[1;33m [%s]<%d>[--d(%f,%f)--x(%f,%f)--f1=%f-f2=%f]\033[0;39m\n",__func__,__LINE__,dx,dy,x,y,f1,f2);
			return std::sqrt(std::pow((this->dx - this->x), 2) + std::pow((this->dy - this->y), 2)) < std::sqrt(std::pow((this->dx - s.x), 2) + std::pow((this->dy - s.y), 2)) ? true : false;
		}

		bool _obj_point_t_::operator==(const _obj_point_t_ &s)
		{
			return (this->x == s.x && this->y == s.y) ? true : false;
		}

		bool _obj_point_t_::operator!=(const _obj_point_t_ &s)
		{
			return (this->x == s.x && this->y == s.y) ? false : true;
		}

		void _obj_point_t_::printP(const char *func, const unsigned int line)
		{
			DOMEDEBUG(DBG_LEVE_MSG, "[%s,%d](%f,%f)", func, line, this->x, this->y);
		}
	}

	namespace intobjtrack
	{
		void ptztrack::IntelligentSceneCustomToFull()
		{
		#ifdef _SUPPORT_INT_V3_
			const IntelligentRulesInfo_S *pstIntelligentRulesInfo = CIntelligent::Instance()->GettRulesInfo();
			const IpcSysJsonPara::PDFDCCParam_t *pstPdParam = NULL;
    		GetStructPtrM(pstPdParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD);
			if(pstIntelligentRulesInfo == NULL)
			{
				DEBUG("\033[1;31;40m<%s>(%d)[ljr]pstIntelligentRulesInfo is NULL, \033[0m\n", __func__, __LINE__);
				return;
			}

			seint::TdRulesInfo stTdRulesInfo{};
			Point_t stPointZone[4*8] = {0};
			//printf("\033[1;31;47m [%s]<%d> stTdRulesInfo.enable:%d,regsuccess ok!  \033[0m\n",__FUNCTION__,__LINE__,pstIntelligentRulesInfo->stTdRulesInfo.enable);
			rs_memcpy_s(&stTdRulesInfo, sizeof(seint::TdRulesInfo), &pstIntelligentRulesInfo->stTdRulesInfo, sizeof(seint::TdRulesInfo));
			rs_memset_s(&stTdRulesInfo.rules, sizeof(stTdRulesInfo.rules),  0, sizeof(stTdRulesInfo.rules)); 

			for(int i =0 ; i < 4; i++)
			{
				if (pstPdParam[0].Scene == 0) 
				{
					if (CHK_BIT(&pstPdParam[0].pdfd.DetectType, 0))
					{
						stTdRulesInfo.rules[i].objTypes.push_back("person");
					}
					if (CHK_BIT(&pstPdParam[0].pdfd.DetectType, 1))
					{
						stTdRulesInfo.rules[i].objTypes.push_back("motor_vehicle");
					}
					if (CHK_BIT(&pstPdParam[0].pdfd.DetectType, 2))
					{
						stTdRulesInfo.rules[i].objTypes.push_back("non_motor_vehicle");
					}
				}
				else if (pstPdParam[0].Scene == 1) 
				{
					if (CHK_BIT(&pstPdParam[0].pdfd.newDetecType[i], 0))
					{
						stTdRulesInfo.rules[i].objTypes.push_back("person");
					}
					if (CHK_BIT(&pstPdParam[0].pdfd.newDetecType[i], 1))
					{
						stTdRulesInfo.rules[i].objTypes.push_back("motor_vehicle");
					}
					if (CHK_BIT(&pstPdParam[0].pdfd.newDetecType[i], 2))
					{
						stTdRulesInfo.rules[i].objTypes.push_back("non_motor_vehicle");
					}
				}
				seint::RuleInfo stRuleInfo{};
				stRuleInfo.enable = pstIntelligentRulesInfo->stTdRulesInfo.rules[i].enable;
				stRuleInfo.type = 0;

				for(int j =0 ; j < 8; j++)
				{
					seint::Pointf pos0{(float)stPointZone[i*8 + j].x / 704, (float)stPointZone[i*8 + j].y / 576};
					stRuleInfo.points.push_back(pos0);
				}
				stTdRulesInfo.rules.push_back(stRuleInfo);
			}

			seint::setObjectPara(intfbuf::to_in(std::move(stTdRulesInfo)));
			
		#endif
		}


		void ptztrack::startTask()
		{
			if (!m_Thread)
			{
				
				m_Thread = std::make_shared<std::thread>(trackingProcess, this);
			}
		}

		void ptztrack::startAdaptiveZoom()
		{
			if (!m_adaptThread)
			{
				m_adaptThread = std::make_shared<std::thread>(selfAdaptProcess, this);
			}
		}

		void ptztrack::stopAdaptiveZoom()
		{
			notifyLoss(); 
			if (m_adaptThread)
			{
				m_adaptThread->join();
			}
		}

		void ptztrack::selfAdaptProcess(void *para)
		{
			prctl(PR_SET_NAME, (unsigned long)"self-AdaptProcess", 0, 0, 0);
			ptztrack *ptzTrackThread = static_cast<ptztrack *>(para);
			ptzTrackThread->selfAdaptProcesssTask();
		}

		void ptztrack::notifystop()
		{
			std::lock_guard<std::mutex> lk(mutlock); // cvlock
			m_bstop = true;
			cvlock.notify_one();
		}

		void ptztrack::stopTask()
		{
			notifystop();
			if (m_Thread)
			{
				m_Thread->join();
				m_Thread.reset();
			}
		}

		void ptztrack::trackingProcess(void *param)
		{
			prctl(PR_SET_NAME, "dome_trackingProcess");
			ptztrack *ptzTrackThread = static_cast<ptztrack *>(param);
			ptzTrackThread->trackingProcessTask();
		}

		void ptztrack::trackingProcessTask()
		{
			DOMEDEBUG(DBG_LEVE_ALWAYS, "trackingProcessTask run !!!");
			while (!m_bstop)
			{
				
				copyPoint();
				
				m_s32LastCatchid = m_s32CurCatchid;
				
				dealPoint();
			}
			DOMEDEBUG(DBG_LEVE_ALWAYS, "return trackingProcessTask !!!");
		}

		
		void ptztrack::Init(std::function<void(const CTRC_TARGET_TRACK_T &)> funcctrTrackObj)
		{
			if (!m_binit)
			{
				ptr_ctrTrackObj = funcctrTrackObj;
				if (ptr_ctrTrackObj)
				{
					isStop = true;
					isFocus = true;

					lensctrl::Instance()->GetLensMaxFactor(m_s32ActualFactor, m_s32DisplayFactor);
					muc_Dimensions = (int)domemanage::Instance()->getMcuDimensions();

					
					Size_t resSize = {};
					const IpcSysJsonPara::PDFDCCParam_t* pstPDParam = NULL;
					GetStructPtrM(pstPDParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD); 
					if(pstPDParam->Scene == 1 && pstPDParam->ChnSwitch)
					{
						std::lock_guard<std::mutex> lkS(mutlockScene);
						TarckScene = 1;
					}
					else
					{
						std::lock_guard<std::mutex> lkS(mutlockScene);
						TarckScene = 0;
					}
                    //const IpcSysJsonPara::MainStreamParam_t* pstMainStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);
                    const IpcSysJsonPara::MainStreamParam_t* pstMainStream = NULL;
					GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);
                    resSize = GetImageSize((Resolution_E)pstMainStream->Resolution);
					
					setPicInfo(resSize.w, resSize.h);
					
					upPictureFlipState();

					m_mapAxisInfo.insert(std::make_pair(AXIS_VERTICAL, AXIS_INFO_T({})));
					m_mapAxisInfo.insert(std::make_pair(AXIS_HORIZON, AXIS_INFO_T({})));

					
					m_ptrmoveCorrectHandle = make_shared<moveCorrectHandle>(std::bind(&ptztrack::isStartFocusProcess, this, std::placeholders::_1), std::bind(&ptztrack::isMoveingFocus, this));

					
					m_ptrmoveCorrectHandle->startMoveCorrect();
					
					startTask();
					if(pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
					{
						startAdaptiveZoom();
					}

					
					m_binit = true;
				}
			}
		}

		void ptztrack::deInit()
		{
			if (m_binit)
			{
				
				stopTask();
				stopAdaptiveZoom();
				
				isStartFocusProcess(RSFOCUS_MODE_T::SECEDE);
				if (ptr_ctrTrackObj)
				{
					
					ptr_ctrTrackObj(CTRC_TARGET_TRACK_T{true, false, MODE_CLOSE_TRACK, 0, 3,CTRC_INT_TARGET_T{}});
				}
				m_binit = false;
			}
		}

		void ptztrack::recoverTrack()
		{
			if(!m_binit)
			{
				sleep(1);
			}
			if (m_binit)
			{
				//const IpcSysJsonPara::DomeParam_t *pstDomeParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::DomeParam_t>(IpcSysJsonPara::TYPE_PTZ);
				const IpcSysJsonPara::DomeParam_t* pstDomeParam = NULL;
				GetStructPtrM(pstDomeParam, IpcSysJsonPara::DomeParam_t, IpcSysJsonPara::TYPE_PTZ);	
				//const IpcSysJsonPara::PDFDCCParam_t* pstPDParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PDFDCCParam_t>(IpcSysJsonPara::TYPE_ALARM_PD);
				const IpcSysJsonPara::PDFDCCParam_t* pstPDParam = NULL;
				GetStructPtrM(pstPDParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD);	
				//const IpcSysJsonPara::PerimeterParam_t* pstPIDParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PerimeterParam_t>(IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER);
				const IpcSysJsonPara::PerimeterParam_t* pstPIDParam = NULL;
				GetStructPtrM(pstPIDParam, IpcSysJsonPara::PerimeterParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER);
				//const IpcSysJsonPara::PerimeterLineParam_t* pstLCDParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::PerimeterLineParam_t>(IpcSysJsonPara::TYPE_ALARM_PEA_LINE);
				const IpcSysJsonPara::PerimeterLineParam_t* pstLCDParam = NULL;
				GetStructPtrM(pstLCDParam, IpcSysJsonPara::PerimeterLineParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_LINE);

                if (pstPDParam->ChnSwitch)
				{
					if (pstDomeParam->stDomeTrackParam.u8AutoTrackSwitch == 1)
					{
						settTrackMode(0,MODE_CLOSE_TRACK, 0, 0, 0, 0, 0, false);
						settTrackMode(0,MODE_AUTO_TRACK, 1, 0, 0, 0, 0, false);

						 
						setSelfAdaptModeEnable(RS_TRUE);
					}
				}

				 
				setSelfAdaptMaxiMultiple(pstDomeParam->stDomeTrackParam.u8TrackingZoomRatio);
				 
				setTrackingTime(pstDomeParam->stDomeTrackParam.u8TrackingDuration);
			}
		}

		void ptztrack::settTrackMode(int smartType,TrackMode_E mode, int enWorkType, int x, int y, int w, int h, bool needSetTrackPoint)
		{
			if (m_binit)
			{
				DOMEDEBUG(DBG_LEVE_INFO, "Mode:%d enWorkType:%d x:%d y:%d w:%d h:%d, needSetTrackPoint:%d", mode, enWorkType, x, y, w, h, needSetTrackPoint);
				
				const IpcSysJsonPara::PDFDCCParam_t* pstPDParam = NULL;
				GetStructPtrM(pstPDParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD); 
				if(pstPDParam->Scene == 1 && pstPDParam->ChnSwitch)
				{
					std::lock_guard<std::mutex> lkS(mutlockScene);
					TarckScene = 1;
				}
				else
				{
					std::lock_guard<std::mutex> lkS(mutlockScene);
					TarckScene = 0;
				}

				
				if (mode == MODE_AUTO_TRACK)
				{
					// ptr_ctrTrackObj->Target_Track_SetCallFunc(boost::bind(&ptztrack::catchautoTrackobj, this, _1, _2));
					// isStartFocusProcess(false);
					if(needSetTrackPoint)
					{
						setTrackStartPreset(); 
					}
					else
					{
						
						m_ptrmoveCorrectHandle->returnStatus();
						domemanage::Instance()->setWatchTrack(false);
						domemanage::Instance()->SetInterruptCmdFlag(2);
					}

					
					ptr_ctrTrackObj(CTRC_TARGET_TRACK_T{false, true, MODE_AUTO_TRACK, enWorkType, smartType,CTRC_INT_TARGET_T{}});
				}
				else if (mode == MODE_MANUAL_TRACK)
				{
					// isStartFocusProcess(false);
					// stopFocusProcess();
					CTRC_INT_TARGET_T obj = {};
					obj.fLeft = (static_cast<float>(x) / static_cast<float>(704)) * 640;
					obj.fTop = (static_cast<float>(y) / static_cast<float>(576)) * 360;
					obj.fRight = (static_cast<float>(w) / static_cast<float>(704)) * 640;
					obj.fBottom = (static_cast<float>(h) / static_cast<float>(576)) * 360;
					ptr_ctrTrackObj(CTRC_TARGET_TRACK_T{false, true, MODE_MANUAL_TRACK, enWorkType,smartType, obj});
				}
				else if (mode == MODE_CLOSE_TRACK)
				{
					// startFocusProcess();
					ptr_ctrTrackObj(CTRC_TARGET_TRACK_T{false, false, MODE_CLOSE_TRACK, enWorkType, smartType,CTRC_INT_TARGET_T{}});
					ptr_ctrTrackObj(CTRC_TARGET_TRACK_T{false, true, MODE_CLOSE_TRACK, enWorkType, smartType,CTRC_INT_TARGET_T{}});
					clearAllObjCache();
					moveStop();
					if (m_bLastTrackMode == MODE_AUTO_TRACK || m_bLastTrackMode == MODE_MANUAL_TRACK)
					{
						m_ptrmoveCorrectHandle->returnStatus();
						domemanage::Instance()->setWatchTrack(false);
						domemanage::Instance()->SetInterruptCmdFlag(2);
					}
					isStartFocusProcess(RSFOCUS_MODE_T::SECEDE);
				}
				m_bLastTrackMode = m_bTrackMode;
				m_bTrackMode = mode;
			}
		}
		void ptztrack::setTrackStartPreset()
		{
			int i;

			IpcSysJsonPara::PTZ_INFO_S pPtzParam, pPtzParamBp;
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
			rs_memcpy_s(&pPtzParamBp, sizeof(IpcSysJsonPara::PTZ_INFO_S), &pPtzParam, sizeof(IpcSysJsonPara::PTZ_INFO_S));

			IpcSysJsonPara::PtzScheduleSet_t pPtzScheduleParam{}, pPtzScheduleParmBp{};
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET, pPtzScheduleParam);
            rs_memcpy_s(&pPtzScheduleParmBp, sizeof(IpcSysJsonPara::PtzScheduleSet_t), &pPtzScheduleParam, sizeof(IpcSysJsonPara::PtzScheduleSet_t));

			IpcSysJsonPara::DomeParam_t stDomeParam, stDomeParamBp;
			GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);
			rs_memcpy_s(&stDomeParamBp, sizeof(IpcSysJsonPara::DomeParam_t), &stDomeParam, sizeof(IpcSysJsonPara::DomeParam_t));

			stDomeParam.stDomeTrackParam.u8TrackPresetCusPos = 25; 

			if (pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
			{
					DomePosRadInfo_T stMs41908Pos = {};
					CIntfDomeManage::Instance()->TakeDomePosRadInfo(stMs41908Pos);
					stDomeParam.stDomePrivateParam.stPrivate_point[stDomeParam.stDomeTrackParam.u8TrackPresetCusPos - 1].panPos = stMs41908Pos.panPos;
					stDomeParam.stDomePrivateParam.stPrivate_point[stDomeParam.stDomeTrackParam.u8TrackPresetCusPos - 1].tiltPos = stMs41908Pos.tiltPos;
					stDomeParam.stDomePrivateParam.stPrivate_point[stDomeParam.stDomeTrackParam.u8TrackPresetCusPos - 1].zoomPos = stMs41908Pos.zoomValue;
					stDomeParam.stDomePrivateParam.stPrivate_point[stDomeParam.stDomeTrackParam.u8TrackPresetCusPos - 1].focusPos = stMs41908Pos.focusValue;
			}
			else
			{
				
            	 unsigned char u8PresetIndex  = stDomeParam.stDomeTrackParam.u8TrackPresetCusPos ; 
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
			}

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

		}

		void ptztrack::clearAllObjCache()
		{
			std::lock_guard<std::mutex> lock(objCacheLock);
			catchObjCache.clear();
			m_s32CurCatchid = 0;
			m_s32LastCatchid = 0;
		}

		RESSIZE_T ptztrack::Size2localSize(const Resolution_E &res)
		{
			Size_t size = {};
			RESSIZE_T lsize = {};
            size = GetImageSize(res);
			lsize.w = static_cast<float>(size.w);
			lsize.h = static_cast<float>(size.h);
			return lsize;
		}

		OBJ_POINT_T ptztrack::addp(const OBJ_POINT_T &a, const OBJ_POINT_T &b)
		{
			OBJ_POINT_T p;
			p.x = a.x + b.x;
			p.y = a.y + b.y;
			p.dx = a.dx + b.dx;
			p.dy = a.dy + b.dy;
			return p;
		}

		void ptztrack::dealPoint()
		{
			
			if (!m_blostobj)
			{
				if (0 != m_stObjRectlist.size())
				{
					// std::lock_guard<std::mutex> lock(objCacheLock);
					
					AXIS_INFO_T &Horizon = m_mapAxisInfo[AXIS_HORIZON];
					AXIS_INFO_T &Vertical = m_mapAxisInfo[AXIS_VERTICAL];

					
					std::list<SIGNELAXIS_FOVL_VAL_T> curObjRectlist{};

					while (!m_stObjRectlist.empty())
					{
						
						const PIC_PARA_T &stPicInfo = getPicInfo();
						OBJ_RECT_T &o_O = m_stObjRectlist.front();
						
						o_O.leftTop.transRes(stPicInfo.picSize, 0.0, 0.0);
						o_O.rightBottom.transRes(stPicInfo.picSize, 0.0, 0.0);

						
						o_O.center.x = (o_O.leftTop.x + o_O.rightBottom.x) / 2;
						o_O.center.y = (o_O.leftTop.y + o_O.rightBottom.y) / 2;
						DOMEDEBUG(DBG_LEVE_INFO, "[---o_O.center.x:%f o_O.center.y:%f---]", o_O.center.x, o_O.center.y);
						
						o_O.area = (o_O.rightBottom.x - o_O.leftTop.x) * (o_O.rightBottom.y - o_O.leftTop.y);

						{
							
							curZoomFieldAngle(Horizon.maxFieldoV, Vertical.maxFieldoV);
							/*
								||
								\/
							*/
							
							float dfov = Horizon.maxFieldoV / stPicInfo.picSize.w;
							Horizon.curFieldoV = o_O.center.x * dfov;

							float dvfov = Vertical.maxFieldoV / stPicInfo.picSize.h;
							Vertical.curFieldoV = o_O.center.y * dvfov;

							
							float halfHm_fov = Horizon.maxFieldoV / 2;
							float halfVm_fov = Vertical.maxFieldoV / 2;

							
							Horizon.curFieldoV -= halfHm_fov;
							Vertical.curFieldoV -= halfVm_fov;

							o_O.Hdfovl = Horizon.curFieldoV;
							o_O.Vdfovl = Vertical.curFieldoV;

							
							float areaRatio = o_O.area / stPicInfo.picArea;
							float hRatio = (o_O.rightBottom.x - o_O.leftTop.x) / stPicInfo.picSize.w;
							float vRatio = (o_O.rightBottom.y - o_O.leftTop.y) / stPicInfo.picSize.h;
							float fRatio[3] = {vRatio, hRatio, areaRatio};
							SIGNELAXIS_FOVL_VAL_T stAxisfovl = {o_O.Hdfovl, o_O.Vdfovl, halfHm_fov, halfVm_fov, fRatio[0], fRatio[1], fRatio[2]};

							curObjRectlist.push_back(stAxisfovl);
							m_stObjRectlist.pop_front();
						}
					}
					/*
 
					1、    
					*/
					for (auto it : curObjRectlist)
					{
						
						float Horizonfovl = 0.0;
						float Verticalfovl = 0.0;
						float AreaRatio = 0.0;
						float HorizonRatio = 0.0;
						float VerticalRatio = 0.0;
						float lastHorizonfovl = 0.0;
						float lastVerticalfovl = 0.0;
						
						if (m_stAlwalyObjRectlist.size() != 0)
						{
							/*
							for(auto itr : m_stAlwalyObjRectlist){
								Horizonfovl += itr.Hdfovl;
								Verticalfovl += itr.Vdfovl;
							}
										||
										\/
							*/
							/*         :
								1、             ，            （  、  、  ）
							*/

							std::for_each(m_stAlwalyObjRectlist.cbegin(), m_stAlwalyObjRectlist.cend(), [&Horizonfovl, &Verticalfovl, &AreaRatio](const SIGNELAXIS_FOVL_VAL_T &r)
										  {
								Horizonfovl += r.Hdfovl;
								Verticalfovl += r.Vdfovl; 
								AreaRatio += r.fRatio[2]; });

							lastHorizonfovl = Horizonfovl / m_stAlwalyObjRectlist.size();
							lastVerticalfovl = Verticalfovl / m_stAlwalyObjRectlist.size();

							Horizonfovl += it.Hdfovl;
							Verticalfovl += it.Vdfovl;
							AreaRatio += it.fRatio[2];
							
							Horizonfovl /= (m_stAlwalyObjRectlist.size() + 1);
							Verticalfovl /= (m_stAlwalyObjRectlist.size() + 1);
							AreaRatio /= (m_stAlwalyObjRectlist.size() + 1);
							
							if (m_stAlwalyObjRectlist.size() >= 5)
							{
								m_stAlwalyObjRectlist.pop_front();
							}
						}
						else
						{
							
							Horizonfovl = it.Hdfovl;
							Verticalfovl = it.Vdfovl;
							AreaRatio = it.fRatio[2];
						}

						
						AreaRatio = it.fRatio[2];
						// setAreaRatio(AreaRatio);
						HorizonRatio = it.fRatio[1];
						VerticalRatio = it.fRatio[0];

						m_f32Ratio[2] = AreaRatio <= 0 ? 0 : AreaRatio;
						m_f32Ratio[1] = HorizonRatio <= 0 ? 0 : HorizonRatio;
						m_f32Ratio[0] = VerticalRatio <= 0 ? 0 : VerticalRatio;

						m_stAlwalyObjRectlist.push_back(it);

						// if (m_stAlwalyObjRectlist.size() >= 10)
						{
							Horizon.curFieldoV = Horizonfovl;
							Vertical.curFieldoV = Verticalfovl;

							Horizon.lastFieldoV = lastHorizonfovl;
							Vertical.lastFieldoV = lastVerticalfovl;

							 
							// m_objMaxMode = std::sqrt((std::pow(it.halfHm_fov, 2) + std::pow(it.halfVm_fov, 2)));
							// m_objMode = std::sqrt((std::pow(Horizon.curFieldoV, 2) + std::pow(Vertical.curFieldoV, 2)));
							m_objMaxHorzon = it.halfHm_fov;
							m_objMaxVertical = it.halfVm_fov;

							m_objCurHorzon = Horizon.curFieldoV;
							m_objCurVertical = Vertical.curFieldoV;
							
							m_objAngle = std::atan2(Vertical.curFieldoV, Horizon.curFieldoV) * 180 / PI;

							
							SPEED_RANGE_T Speed{};
							if (Horizon.lastSpeed != 0 && Vertical.lastSpeed != 0)
							{
								if (fabs(Horizon.lastFieldoV) * 1.2 < fabs(Horizon.curFieldoV))
								{
									
									Speed.speedUp = true;
								}
							}
							dealSpeedRange(m_f32Ratio, Speed);
							
							if (Horizon.curFieldoV > -it.halfHm_fov / 2 && Horizon.curFieldoV < it.halfHm_fov / 2)
							{
								m_panSpeed = RangeMap(Horizon.curFieldoV, -it.halfHm_fov / 2, it.halfHm_fov / 2, -(Speed.maxSpeed), Speed.maxSpeed);
							}
							else
							{
								if (Horizon.curFieldoV <= -it.halfHm_fov / 2)
								{
									m_panSpeed = RangeMap(Horizon.curFieldoV, -it.halfHm_fov, it.halfHm_fov / 2, -(Speed.maxSpeed), -(Speed.minSpeed));
								}
								else if (Horizon.curFieldoV >= it.halfHm_fov / 2)
								{
									m_panSpeed = RangeMap(Horizon.curFieldoV, it.halfHm_fov / 2, it.halfHm_fov, Speed.minSpeed, Speed.maxSpeed); // 30
								}
							}
							
							//DEBUG("\033[1;33m [%s]<%d>[---muc_Dimensions:%d--]\033[0;39m\n",__func__,__LINE__, muc_Dimensions);
							if(muc_Dimensions == 2) //DOME_DIMENSIONS_SIZE_5
							{	
							m_panSpeed /= 2;
							}
							// DEBUG("\033[1;33m [%s]<%d>[---m_panSpeed:%d--]\033[0;39m\n",__func__,__LINE__, m_panSpeed);
							if (Vertical.curFieldoV > -it.halfVm_fov / 2 && Vertical.curFieldoV < it.halfVm_fov / 2)
							{
								m_tiltSpeed = RangeMap(Vertical.curFieldoV, -it.halfVm_fov / 2, it.halfVm_fov / 2, -(Speed.maxSpeed), Speed.maxSpeed);
							}
							else
							{
								if (Vertical.curFieldoV <= -it.halfVm_fov / 2)
								{
									m_tiltSpeed = RangeMap(Vertical.curFieldoV, -it.halfVm_fov, -it.halfVm_fov / 2, -(Speed.maxSpeed), -(Speed.minSpeed));
								}
								else if (Vertical.curFieldoV >= it.halfVm_fov / 2)
								{
									m_tiltSpeed = RangeMap(Vertical.curFieldoV, it.halfVm_fov / 2, it.halfVm_fov, Speed.minSpeed, Speed.maxSpeed);
								}
							}
							// DEBUG("\033[1;33m [%s]<%d>[lwk][---m_tiltSpeed:%d---]\033[0;39m\n",__func__,__LINE__, m_tiltSpeed);
							
							m_tiltSpeed /= 2;

							// if (!isnan(m_objMaxMode) && !isnan(m_objMode) && !isnan(m_objAngle))
							if (!isnan(m_objMaxVertical) && !isnan(m_objMaxHorzon) && !isnan(m_objCurHorzon) && !isnan(m_objCurVertical) && !isnan(m_objAngle))
							{
								m_bmove = true;
							}
							else
							{
								m_bmove = false;
							}

							if (m_bmove)
							{
								if (!m_isTracked)
								{
									m_isTracked = true;
									domemanage::Instance()->setWatchTrack(m_isTracked);
									domemanage::Instance()->SetInterruptCmdFlag(1);
									m_ptrmoveCorrectHandle->setTrack(1);
								}
								dealMove();
							}
						}
					}
				}
			}
			else
			{
				
				// DEBUG("\033[1;33m [%s]<%d>[lwk][---m_tiltSpeed:%d---]\033[0;39m\n",__func__,__LINE__, m_tiltSpeed);
				moveStop();
				notifyLoss();
				//m_objMode = 0.0;
				m_objAngle = 0.0; // setAreaRatio(0.03);
				// m_areaRatio = 0.0;
				m_f32Ratio[0] = 0.0; m_f32Ratio[1] = 0.0; m_f32Ratio[2] = 0.0;
				resetAxisMap(AXIS_VERTICAL);
				resetAxisMap(AXIS_HORIZON);
				m_maxAreaRatio = 0.03;
				m_stObjRectlist.clear();
				m_stAlwalyObjRectlist.clear();
				
				isStartFocusProcess(RSFOCUS_MODE_T::SECEDE);
				
				if (MODE_MANUAL_TRACK == m_bTrackMode)
				{
					recoverTrack();
				}

				if (m_isTracked)
				{
					m_ptrmoveCorrectHandle->setTrack(-1);
				}

				m_bmove = false;
				m_isTracked = false;
				domemanage::Instance()->setWatchTrack(m_isTracked);
				domemanage::Instance()->SetInterruptCmdFlag(2);
			}
			m_blostobj = false;
		}

		void ptztrack::curZoomFieldAngle(float &hfla, float &vfla)
		{
			int zoomValue = 0;
			lensctrl::Instance()->ptz_GetZoomValue(zoomValue);
			hfla = lensctrl::Instance()->GetFieldAngleH(zoomValue);
			
			vfla = lensctrl::Instance()->GetFieldAngleV(zoomValue);
		}

		void ptztrack::stopFocusProcess()
		{
			if (isFocus)
			{
				lensctrl::Instance()->SetAutoFocusMode(RSFOCUS_MODE_NO_FOCUS);
				isFocus = false;
			}
		}

		void ptztrack::startFocusProcess()
		{
			if (!isFocus)
			{
				lensctrl::Instance()->SetAutoFocusMode(RSFOCUS_MODE_AUTO);
				isFocus = true;
			}
		}

		void ptztrack::isStartFocusProcess(RSFOCUS_MODE_T mode)
		{
			if (mode == RSFOCUS_MODE_T::AUTO)
			{
				startFocusProcess();
			}
			else if (mode == RSFOCUS_MODE_T::NO_FOCUS)
			{
				stopFocusProcess();
			}
			else if (mode == RSFOCUS_MODE_T::SECEDE)
			{
				
				//const IpcSysJsonPara::Ptz_Set_t* pstPtzSet = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::Ptz_Set_t>(IpcSysJsonPara::TYPE_PTZ_SETING);
				const IpcSysJsonPara::Ptz_Set_t* pstPtzSet = NULL;
				GetStructPtrM(pstPtzSet, IpcSysJsonPara::Ptz_Set_t, IpcSysJsonPara::TYPE_PTZ_SETING);	
                RS_S32 FocusMode = pstPtzSet->UnitPtzFocus[0].FocusMode;

				switch(FocusMode)
			    {
					case 0:
					    lensctrl::Instance()->SetAutoFocusMode(RSFOCUS_MODE_AUTO);
					    break;
					case 1:
						lensctrl::Instance()->SetAutoFocusMode(RSFOCUS_MODE_SEMI_AUTO);
					    break;
					case 2:
						lensctrl::Instance()->SetAutoFocusMode(RSFOCUS_MODE_NO_FOCUS);
					    break;
					default:
					    DEBUG("\033[1;31;47m [%s]<%d> param error \033[0m\n",__FUNCTION__,__LINE__);
					    break;
			    }
			}
		}

		bool ptztrack::isMoveingFocus()
		{
			return lensctrl::Instance()->GetMoveingFocus();
		}

		DOME_OPERA_CTRL_CMD_E ptztrack::direction(float angle)
		{
			DOMEDEBUG(DBG_LEVE_INFO, "[---angle:%f---]", angle);
			if ((angle >= 0 && angle <= 30) || angle > -30 && angle <= 0)
			{
				DOMEDEBUG(DBG_LEVE_INFO, "[---1---]");
				return DOME_OPERA_PTZCTR_RIGHT; // DOME_OPERA_PTZCTR_LEFT;
			}
			else if (angle > 30 && angle <= 60)
			{
				DOMEDEBUG(DBG_LEVE_INFO, "[---2---]");
				return DOME_OPERA_PTZCTR_RIGHTDOWN; // DOME_OPERA_PTZCTR_LEFTDOWN;
			}
			else if (angle > 60 && angle <= 120)
			{
				DOMEDEBUG(DBG_LEVE_INFO, "[---3---]");
				return DOME_OPERA_PTZCTR_DOWN;
			}
			else if (angle > 120 && angle <= 150)
			{
				DOMEDEBUG(DBG_LEVE_INFO, "[---4---]");
				return DOME_OPERA_PTZCTR_LEFTDOWN; // DOME_OPERA_PTZCTR_RIGHTDOWN;
			}
			else if ((angle > 150 && angle <= 180) || (angle >= -180 && angle < -150))
			{
				DOMEDEBUG(DBG_LEVE_INFO, "[---5---]");
				return DOME_OPERA_PTZCTR_LEFT; // DOME_OPERA_PTZCTR_RIGHT;
			}
			else if (angle < -30 && angle >= -60)
			{
				DOMEDEBUG(DBG_LEVE_INFO, "[---6---]");
				return DOME_OPERA_PTZCTR_RIGHTUP; // DOME_OPERA_PTZCTR_LEFTUP;
			}
			else if (angle < -60 && angle >= -120)
			{
				DOMEDEBUG(DBG_LEVE_INFO, "[---7---]");
				return DOME_OPERA_PTZCTR_UP;
			}
			else if (angle < -120 && angle >= -150)
			{
				DOMEDEBUG(DBG_LEVE_INFO, "[---8---]");
				return DOME_OPERA_PTZCTR_LEFTUP; // DOME_OPERA_PTZCTR_RIGHTUP;
			}

			// float d = (m_objMode / m_objMaxMode) * 100;
			//  if (d > 50 && d <= 100)
			//  {
			//  	if ((angle >= 0 && angle <= 4) || angle > -4 && angle <= 0)
			//  	{
			//  		return DOME_OPERA_PTZCTR_RIGHT; // DOME_OPERA_PTZCTR_LEFT;
			//  	}
			//  	else if (angle > 4 && angle <= 86)
			//  	{
			//  		return DOME_OPERA_PTZCTR_RIGHTDOWN; // DOME_OPERA_PTZCTR_LEFTDOWN;
			//  	}
			//  	else if (angle > 86 && angle <= 94)
			//  	{
			//  		return DOME_OPERA_PTZCTR_DOWN;
			//  	}
			//  	else if (angle > 94 && angle <= 176)
			//  	{
			//  		return DOME_OPERA_PTZCTR_LEFTDOWN; // DOME_OPERA_PTZCTR_RIGHTDOWN;
			//  	}
			//  	else if ((angle > 176 && angle <= 180) || (angle >= -180 && angle < -176))
			//  	{
			//  		return DOME_OPERA_PTZCTR_LEFT; // DOME_OPERA_PTZCTR_RIGHT;
			//  	}
			//  	else if (angle < -4 && angle >= -86)
			//  	{
			//  		return DOME_OPERA_PTZCTR_RIGHTUP; // DOME_OPERA_PTZCTR_LEFTUP;
			//  	}
			//  	else if (angle < -86 && angle >= -94)
			//  	{
			//  		return DOME_OPERA_PTZCTR_UP;
			//  	}
			//  	else if (angle < -94 && angle >= -176)
			//  	{
			//  		return DOME_OPERA_PTZCTR_LEFTUP; // DOME_OPERA_PTZCTR_RIGHTUP;
			//  	}
			//  }
			//  else if (d >= 0 && d <= 50)
			//  {
			//  	if ((angle >= 0 && angle <= 20) || angle > -20 && angle <= 0)
			//  	{
			//  		return DOME_OPERA_PTZCTR_RIGHT; // DOME_OPERA_PTZCTR_LEFT;
			//  	}
			//  	else if (angle > 20 && angle <= 70)
			//  	{
			//  		return DOME_OPERA_PTZCTR_RIGHTDOWN; // DOME_OPERA_PTZCTR_LEFTDOWN;
			//  	}
			//  	else if (angle > 70 && angle <= 110)
			//  	{
			//  		return DOME_OPERA_PTZCTR_DOWN;
			//  	}
			//  	else if (angle > 110 && angle <= 160)
			//  	{
			//  		return DOME_OPERA_PTZCTR_LEFTDOWN; // DOME_OPERA_PTZCTR_RIGHTDOWN;
			//  	}
			//  	else if ((angle > 160 && angle <= 180) || (angle >= -180 && angle < -160))
			//  	{
			//  		return DOME_OPERA_PTZCTR_LEFT; // DOME_OPERA_PTZCTR_RIGHT;
			//  	}
			//  	else if (angle < -20 && angle >= -70)
			//  	{
			//  		return DOME_OPERA_PTZCTR_RIGHTUP; // DOME_OPERA_PTZCTR_LEFTUP;
			//  	}
			//  	else if (angle < -70 && angle >= -110)
			//  	{
			//  		return DOME_OPERA_PTZCTR_UP;
			//  	}
			//  	else if (angle < -110 && angle >= -160)
			//  	{
			//  		return DOME_OPERA_PTZCTR_LEFTUP; // DOME_OPERA_PTZCTR_RIGHTUP;
			//  	}
			//  }

			// DEBUG("\033[1;33m [%s]<%d>[--aaa--aaas---]\033[0;39m\n",__func__,__LINE__);
			return DOME_OPERA_PTZCTR_STOP;
		}

		void ptztrack::upPictureFlipState()
		{
			int s32mode = 0;
			//const IpcSysJsonPara::CameraParam_t* pstCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
			const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
			GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

            switch (pstCamera->Rotate)
			{
			case 3: /* 270° */
				break;
			case 2: /* 180° */
			{
				if (0 == pstCamera->Mirror && 0 == pstCamera->Flip)
				{
					s32mode = 3;
				}
				else if (1 == pstCamera->Mirror && 0 == pstCamera->Flip)
				{
					s32mode = 2;
				}
				else if (0 == pstCamera->Mirror && 1 == pstCamera->Flip)
				{
					s32mode = 1;
				}
				else if (1 == pstCamera->Mirror && 1 == pstCamera->Flip)
				{
					s32mode = 0;
				}
			}
			break;
			case 1: /* 90° */
				break;
			case 0: /* 0° */
			default:
			{
				if (0 == pstCamera->Mirror && 0 == pstCamera->Flip)
				{
					s32mode = 0;
				}
				else if (1 == pstCamera->Mirror && 0 == pstCamera->Flip)
				{
					s32mode = 1;
				}
				else if (0 == pstCamera->Mirror && 1 == pstCamera->Flip)
				{
					s32mode = 2;
				}
				else if (1 == pstCamera->Mirror && 1 == pstCamera->Flip)
				{
					s32mode = 3;
				}
			}
			break;
			}
			if (s32mode <= 3)
			{
				s32mode = pIpcJParmManage().getFuncSwitch()->IsNeedFlip == RS_TRUE ? 3 - s32mode : s32mode;
			}

			switch (s32mode)
			{
			case 0:
				m_eCmdDirFlip = FLIP_NONE;
				break;
			case 1:
				m_eCmdDirFlip = FLIP_HOR;
				break;
			case 2:
				m_eCmdDirFlip = FLIP_VER;
				break;
			case 3:
				m_eCmdDirFlip = FLIP_ALL;
				break;
			default:
				m_eCmdDirFlip = FLIP_NONE;
				break;
			}
			// DEBUG("\033[1;31;40m<%s>(%d)[--m_eCmdDirFlip=%d--s32mode=%d---]\033[0m\n", __func__, __LINE__,m_eCmdDirFlip,s32mode);
			return;
		}

		void ptztrack::setPicInfo(const int &resW, const int &resH)
		{
			std::lock_guard<std::mutex> lock(m_picInfoLock);
			m_stPicinfo.picSize.h = resH;
			m_stPicinfo.picSize.w = resW;
			m_stPicinfo.picCenXp = m_stPicinfo.picSize.w / 2;
			m_stPicinfo.picCenYp = m_stPicinfo.picSize.h / 2;
			m_stPicinfo.picArea = m_stPicinfo.picSize.w * m_stPicinfo.picSize.h;
		}

		const PIC_PARA_T &ptztrack::getPicInfo()
		{
			std::lock_guard<std::mutex> lock(m_picInfoLock);
			return m_stPicinfo;
		}

		void ptztrack::resetAxisMap(const AXIS_TYPE_E type)
		{
			try
			{
				m_mapAxisInfo.erase(type);
			}
			catch (...)
			{
				DOMEDEBUG(DBG_LEVE_ERR, "resetAxisMap err!!");
				return;
			}
			m_mapAxisInfo.insert(std::make_pair(type, AXIS_INFO_T({})));
		}

		DOME_OPERA_CTRL_CMD_E ptztrack::cmdExchange(DOME_OPERA_CTRL_CMD_E srcCmd)
		{
			// DEBUG("\e[1;35m [%s]<%d>[--m_eCmdDirFlip:[%d]--srcCmd[%d]---]\033[0m\n",__func__,__LINE__,m_eCmdDirFlip,srcCmd);
			switch (m_eCmdDirFlip)
			{
			case FLIP_HOR:
			{
				if (srcCmd != DOME_OPERA_PTZCTR_RIGHT && srcCmd != DOME_OPERA_PTZCTR_LEFT)
				{
					if (srcCmd >= DOME_OPERA_PTZCTR_LEFTUP && srcCmd <= DOME_OPERA_PTZCTR_RIGHTDOWN)
					{
						if (srcCmd == DOME_OPERA_PTZCTR_LEFTUP)
						{
							srcCmd = DOME_OPERA_PTZCTR_RIGHTUP;
						}
						else if (srcCmd == DOME_OPERA_PTZCTR_LEFTDOWN)
						{
							srcCmd = DOME_OPERA_PTZCTR_RIGHTDOWN;
						}
						else if (srcCmd == DOME_OPERA_PTZCTR_RIGHTUP)
						{
							srcCmd = DOME_OPERA_PTZCTR_LEFTUP;
						}
						else if (srcCmd == DOME_OPERA_PTZCTR_RIGHTDOWN)
						{
							srcCmd = DOME_OPERA_PTZCTR_LEFTDOWN;
						}
					}
					return srcCmd;
				}
				else
				{
					return srcCmd == DOME_OPERA_PTZCTR_RIGHT ? DOME_OPERA_PTZCTR_LEFT : DOME_OPERA_PTZCTR_RIGHT;
				}
			}
			break;
			case FLIP_VER:
			{
				if (srcCmd != DOME_OPERA_PTZCTR_UP && srcCmd != DOME_OPERA_PTZCTR_DOWN)
				{
					if (srcCmd >= DOME_OPERA_PTZCTR_LEFTUP && srcCmd <= DOME_OPERA_PTZCTR_RIGHTDOWN)
					{
						if (srcCmd == DOME_OPERA_PTZCTR_LEFTUP)
						{
							srcCmd = DOME_OPERA_PTZCTR_LEFTDOWN;
						}
						else if (srcCmd == DOME_OPERA_PTZCTR_LEFTDOWN)
						{
							srcCmd = DOME_OPERA_PTZCTR_LEFTUP;
						}
						else if (srcCmd == DOME_OPERA_PTZCTR_RIGHTUP)
						{
							srcCmd = DOME_OPERA_PTZCTR_RIGHTDOWN;
						}
						else if (srcCmd == DOME_OPERA_PTZCTR_RIGHTDOWN)
						{
							srcCmd = DOME_OPERA_PTZCTR_RIGHTUP;
						}
					}
					return srcCmd;
				}
				else
				{
					return srcCmd == DOME_OPERA_PTZCTR_UP ? DOME_OPERA_PTZCTR_DOWN : DOME_OPERA_PTZCTR_UP;
				}
			}
			break;
			case FLIP_ALL:
			{
				if (srcCmd == DOME_OPERA_PTZCTR_UP || srcCmd == DOME_OPERA_PTZCTR_DOWN || srcCmd == DOME_OPERA_PTZCTR_RIGHT || srcCmd == DOME_OPERA_PTZCTR_LEFT)
				{
					if (srcCmd == DOME_OPERA_PTZCTR_UP || srcCmd == DOME_OPERA_PTZCTR_DOWN)
					{
						return srcCmd == DOME_OPERA_PTZCTR_UP ? DOME_OPERA_PTZCTR_DOWN : DOME_OPERA_PTZCTR_UP;
					}
					else if (srcCmd == DOME_OPERA_PTZCTR_RIGHT || srcCmd == DOME_OPERA_PTZCTR_LEFT)
					{
						return srcCmd == DOME_OPERA_PTZCTR_RIGHT ? DOME_OPERA_PTZCTR_LEFT : DOME_OPERA_PTZCTR_RIGHT;
					}
				}

				if (srcCmd >= DOME_OPERA_PTZCTR_LEFTUP && srcCmd <= DOME_OPERA_PTZCTR_RIGHTDOWN)
				{
					if (srcCmd == DOME_OPERA_PTZCTR_LEFTUP || srcCmd == DOME_OPERA_PTZCTR_LEFTDOWN)
					{
						return srcCmd == DOME_OPERA_PTZCTR_LEFTUP ? DOME_OPERA_PTZCTR_RIGHTDOWN : DOME_OPERA_PTZCTR_RIGHTUP;
					}
					else if (srcCmd == DOME_OPERA_PTZCTR_RIGHTUP || srcCmd == DOME_OPERA_PTZCTR_RIGHTDOWN)
					{
						return srcCmd == DOME_OPERA_PTZCTR_RIGHTUP ? DOME_OPERA_PTZCTR_LEFTDOWN : DOME_OPERA_PTZCTR_LEFTUP;
					}
				}
			}
			break;
			default:
				break;
			}
			return srcCmd;
		}

		void ptztrack::moveStop()
		{
			if (!isStop)
			{
				DOMEDEBUG(DBG_LEVE_INFO, "moveStop !!");
				isStop = true;
				lastcmd = DOME_OPERA_PTZCTR_STOP;
				resetAxisMap(AXIS_VERTICAL);
				resetAxisMap(AXIS_HORIZON);
				m_ptrmoveCorrectHandle->move(DOME_OPERA_PTZCTR_STOP, 0, 0);
			}
		}

		 
		void ptztrack::setSelfAdaptModeEnable(bool mode)
		{
			m_bSelfAdaptModeEnble = mode;
		}

		void ptztrack::setSelfAdaptMaxiMultiple(int multiple)
		{
			m_s32SetMaxMultiple = RangeMap(multiple, 1, m_s32DisplayFactor, 1, m_s32ActualFactor);
		}

		void ptztrack::setTrackingTime(unsigned int time)
		{
			m_ptrmoveCorrectHandle->setTrackTime(time);
		}
		void ptztrack::notifyLoss()
		{
			
			if(m_bZoomInIsMultiple)
			{
				std::unique_lock<std::mutex> lk(mutxLock);
				m_bDotifyLoss = true;
				cvtlock.notify_one();
			}
		}

		 
		void ptztrack::selfAdaptProcesssTask()
		{
			int lastIsMultiple = 0; 
			int s32FlagCount = 0;
			int zoomMin = -1;
			int zoomMax = -1;
			while (!m_bstop)
			{
				 
				if (m_bSelfAdaptModeEnble == false)
				{
					domeglobal::msleep_for(500);
					continue;
				}
				 
				if (domemanage::Instance()->GetOperationState())
				{
					if (domemanage::Instance()->GetAutoFocusState())
					{
						domemanage::Instance()->SetOperationState(false);
						domemanage::Instance()->SetAutoFocusState(false);
					}
					 
					isStartFocusProcess(RSFOCUS_MODE_T::AUTO);

					domeglobal::msleep_for(500);
					continue;
				}
				{ 
					if(abs(m_f32Ratio[0]) <= 1e-6)
					{
						domeglobal::msleep_for(500);
						continue;
					}
				
					if (lastIsMultiple == 1)
					{
						m_maxAreaRatio = m_f32Ratio[2] > m_maxAreaRatio ? m_f32Ratio[2] : m_maxAreaRatio;
					}
					else if (lastIsMultiple == -1)
					{
						m_maxAreaRatio = m_f32Ratio[2] > m_maxAreaRatio ? m_maxAreaRatio : m_f32Ratio[2];
						if (m_maxAreaRatio < 0.03)
						{
							m_maxAreaRatio = 0.03;
						}
					}
					lastIsMultiple = 0;
					int zoomValue = -1;
					int zoomCur = -1;
					int zoomBisection = 0; 
					int checkZoomCur = -1;
					
					int curMultiple = lensctrl::Instance()->GetCurZoomActualMultiple();
					lensctrl::Instance()->ptz_GetZoomValue(zoomCur);
					DOMEDEBUG(DBG_LEVE_INFO, "m_maxAreaRatio:%f,m_f32Ratio[0]:%f m_f32Ratio[1]:%f m_f32Ratio[2]:%f", m_maxAreaRatio, m_f32Ratio[0], m_f32Ratio[1], m_f32Ratio[2]);
					
					float areaMultiple = m_maxAreaRatio / m_f32Ratio[2];
					DOMEDEBUG(DBG_LEVE_INFO, "areaMultiple:%f!!!", areaMultiple);
					DOMEDEBUG(DBG_LEVE_INFO, "[--curMultiple :%d---]!!!", curMultiple);

					//if (areaMultiple >= 1.5 && curMultiple <= m_s32SetMaxMultiple)
					if (areaMultiple >= 1.5 && curMultiple < m_s32SetMaxMultiple)
					{
						
						//if (s32FlagCount == 0)
						//{
						
							zoomMin = lensctrl::Instance()->GetCurFactorZoomValue(curMultiple);
							zoomMax = lensctrl::Instance()->GetCurFactorZoomValue(curMultiple+1);
						//}

						
						if(curMultiple < 5)
						{
							zoomBisection = (zoomMax - zoomMin) / 1000;
							zoomBisection = (zoomBisection < 2) ? 2 : zoomBisection;
						}
						else
						{
							zoomBisection = 2;
						}
						 
			
						s32FlagCount = RangeMap(zoomCur, zoomMin, zoomMax, 1, zoomBisection);
						s32FlagCount = (s32FlagCount < zoomBisection)? s32FlagCount+1 : zoomBisection;

						zoomValue = RangeMap(s32FlagCount, 1, zoomBisection, zoomMin, zoomMax);
						DOMEDEBUG(DBG_LEVE_INFO, "s32FlagCount:%d,zoomBisection:%d zoomMin:%d zoomMax:%d, zoomValue=%d, zoomCur=%d", s32FlagCount, zoomBisection, zoomMin, zoomMax, zoomValue, zoomCur);
						// if (zoomValue == zoomMax)
						// {
						// 	s32FlagCount = 0;
						// 	zoomMin = -1;
						// 	zoomMax = -1;
						// }
						lastIsMultiple = 1;
						m_bZoomInIsMultiple = true;
						std::unique_lock<std::mutex> lk(mutxLock);
						cvtlock.wait(lk, [this]()
						{
							return m_bRegionEntry || m_bDotifyLoss;
						});

						if(m_bDotifyLoss)
						{
							
							m_bDotifyLoss = false;
							m_bRegionEntry = false;
							m_bZoomInIsMultiple = false;
							lastIsMultiple = 0;
							DOMEDEBUG(DBG_LEVE_INFO, "[]");
							continue;
						}
						else if(m_bRegionEntry)
						{
							
							lensctrl::Instance()->ptz_GetZoomValue(checkZoomCur);
							if(checkZoomCur != zoomCur)
							{
								m_bRegionEntry = false;
								m_bZoomInIsMultiple = false;
								lastIsMultiple = 0;
								DOMEDEBUG(DBG_LEVE_INFO, "zoomCur, checkZoomCur:[%d, %d]", zoomCur, checkZoomCur);
								continue;
							}
						}
					}
					
					else if (areaMultiple <= 0.5 && (curMultiple > 1 || zoomCur > 0))
					{
						if(curMultiple > 1)
						{
							zoomValue = lensctrl::Instance()->GetCurFactorZoomValue(--curMultiple);
						}
						else
						{
							zoomValue = 0;
						}
						lastIsMultiple = -1;

					}
					else
					{
						zoomValue = -1;
					}

					
					DOMEDEBUG(DBG_LEVE_INFO, "zoomValue=%d, lastIsMultiple=%d, m_bRegionEntry=%d!!!", zoomValue, lastIsMultiple, m_bRegionEntry);
					if (zoomValue != -1 && (lastIsMultiple == -1 || (lastIsMultiple == 1 && m_bRegionEntry == true)))
					{
						
						m_ptrmoveCorrectHandle->bAutoIsMultiple = true;
						isStartFocusProcess(RSFOCUS_MODE_T::AUTO); 
						McuVisca2DomeManageArg_T stMcuVisca2DomeManageArg;
						stMcuVisca2DomeManageArg.tag = DOME_OPERA_CTRLENS_FOCUS_ZOOMPOSITION;
						stMcuVisca2DomeManageArg.cmdtype = mcuprotocol::viscapack::mcuup_command_no_1;
						stMcuVisca2DomeManageArg.zoomPos = zoomValue;
						
						ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_STOP);
                		domeglobal::msleep_for(100);
						ptzctrl::Instance()->domeControl(stMcuVisca2DomeManageArg);
						m_bRegionEntry = false;
						m_bZoomInIsMultiple = false;
						isStop = false;
						DOMEDEBUG(DBG_LEVE_INFO, "[]");
					}
					domeglobal::secsleep_for(2);
					m_ptrmoveCorrectHandle->bAutoIsMultiple = false;
				}
			}
		}

		float g_baseRatio = 0.015;
		void ptztrack::dealSpeedRange(float *pRatio, SPEED_RANGE_T &Speed)
		{
			int SpeedGear = SPEED_MIN_GEAR;
			if (pRatio == nullptr)
			{
				DOMEDEBUG(DBG_LEVE_INFO, "pRatio is nullptr"); 
			}
			else
			{
				if (pRatio[0] > 0.25 && pRatio[1] > 0.6)
				{
				SpeedGear = SPEED_MAX_GEAR;
			}
			else
			{
					SpeedGear = (SPEED_GEAR_E)RangeMap(pRatio[2], 0.0, 10 * g_baseRatio, SPEED_FIRST_GEAR, SPEED_FIFTH_GEAR);
			}
			if (Speed.speedUp == true && SpeedGear < SPEED_MAX_GEAR)
			{
				SpeedGear++;
				}
			}
			getSpeedRange((SPEED_GEAR_E)SpeedGear, Speed.minSpeed, Speed.maxSpeed);
		}

		void ptztrack::getSpeedRange(SPEED_GEAR_E SpeedGear, float &minSpeed, float &maxSpeed)
		{
			switch (SpeedGear)
			{
			case SPEED_FIRST_GEAR:
			case SPEED_SECOND_GEAR:
			case SPEED_THIRD_GEAR:
			case SPEED_FOURTH_GEAR:
			case SPEED_FIFTH_GEAR:
			case SPEED_MAX_GEAR:
				if(muc_Dimensions == 2) //DOME_DIMENSIONS_SIZE_5
				{
					
					if(SpeedGear == 1)
					{
						minSpeed = 8;
						maxSpeed = 12;
					}
					else
					{
						minSpeed = 5 * SpeedGear + 5; //7
						maxSpeed = 12 * SpeedGear + 10; //14, *10
					}
					
					// if(SpeedGear > 1)
					// {
					// 	int zoomCur;
					// 	int zoomGear;
					// 	lensctrl::Instance()->ptz_GetZoomValue(zoomCur);
					// 	zoomGear = RangeMap(zoomCur, 0, 16384, 1, 18);
					// 	minSpeed -= (zoomGear/2);
					// 	maxSpeed -= zoomGear;
					// }
				}
				else if(muc_Dimensions == 1)
				{
					
					if(SpeedGear == 1)
					{
						minSpeed = 22;
						maxSpeed = 26;
					}
					else
					{
						minSpeed = 14 * SpeedGear;
						maxSpeed = 17 * SpeedGear;
					}
					DOMEDEBUG(DBG_LEVE_INFO, "SpeedGear, maxSpeed:[%d, %f]", SpeedGear, maxSpeed);
				}
				else 
				{
					
					minSpeed = 10 * SpeedGear;
					maxSpeed = 13 * SpeedGear;
				}



				if(pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome)
				{
					
					if(SpeedGear < SPEED_MAX_GEAR)
					{
						minSpeed = 13 * (SpeedGear+1);
						maxSpeed = 16 * (SpeedGear+1);
					}
					else
					{
						minSpeed = 85;
						maxSpeed = 100;
					}

				}
				break;
			default:
				minSpeed = 10;
				maxSpeed = 13;
				break;
			}
		}

		void ptztrack::dealMove()
		{
			if(m_bRegionEntry)
			{
				
				DOMEDEBUG(DBG_LEVE_INFO, "[================]");
				return;
			}
			// float modePercent = (m_objMode / m_objMaxMode) * 100;
			
			
			float curHRatio = (m_objCurHorzon / m_objMaxHorzon) * 100;
			float cutVRatio = (m_objCurVertical / m_objMaxVertical) * 100;
			static bool bLastRatioStop = false;
			 
			// if (static_cast<int>(modePercent) > 2 && static_cast<int>(modePercent) <= 40 && pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
			// {
			// 	m_bRegionEntry = true;
			// }
			// else
			// {
			// 	m_bRegionEntry = false;
			// }
			// if(pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
			if (m_bZoomInIsMultiple)
			{
				DOMEDEBUG(DBG_LEVE_INFO, "[--curHRatio,cutVRatio :[%f, %f]---]!!!", curHRatio, cutVRatio);
				if (abs(curHRatio) >= 2 && abs(curHRatio) < 19 && 
					abs(cutVRatio) >= 2 && abs(cutVRatio) < 19)
				{
					std::unique_lock<std::mutex> lk(mutxLock);
					m_bRegionEntry = true;
					moveStop();
					cvtlock.notify_one();
					return;
				}
			}
			else
			{
				m_bRegionEntry = false;
				if(abs(curHRatio) < 30 && abs(cutVRatio) < 30)
				{
					moveStop();
					domemanage::Instance()->setWatchTrack(true);
					domemanage::Instance()->SetInterruptCmdFlag(1);
					bLastRatioStop = true;
					return;
				}
				if(bLastRatioStop)
				{
					
					if(abs(curHRatio) < 34 && abs(cutVRatio) < 36)
					{
						return;
					}
					else
					{
						bLastRatioStop = false;
						m_panSpeed = m_panSpeed * 1.3;
						m_tiltSpeed = m_tiltSpeed * 1.3;

					}			
				}
			}


			// DEBUG("\e[1;35m [%s]<%d>[----modePercent = :%f m_objMode = %f m_objMaxMode : %f m_objAngle = %f---]\033[0m\n",__func__,__LINE__, modePercent, m_objMode, m_objMaxMode, m_objAngle);
			DOME_OPERA_CTRL_CMD_E cmd = DOME_OPERA_PTZCTR_STOP;
			cmd = direction(m_objAngle);
			cmd = cmdExchange(cmd);
			DOMEDEBUG(DBG_LEVE_INFO, "[---cmd = %d---]", cmd);
			isStop = false;

			if(pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
			{
				#if defined(_SDK_NT98529_)
				
				if(muc_Dimensions ==2)
				{
					m_panSpeed = m_panSpeed * 0.7;
					m_tiltSpeed = m_tiltSpeed * 0.7;
				}
				#endif
				
				switch (cmd)
				{
				case DOME_OPERA_PTZCTR_RIGHTDOWN:
				case DOME_OPERA_PTZCTR_LEFTDOWN:
				case DOME_OPERA_PTZCTR_RIGHTUP:
				case DOME_OPERA_PTZCTR_LEFTUP:
					if(muc_Dimensions ==2)
					{
						
						#if !defined(_SDK_NT98529_)
						m_panSpeed = m_panSpeed * 0.7;
						m_tiltSpeed = m_tiltSpeed * 0.7;
						#else
						m_panSpeed = m_panSpeed * 0.6;
						m_tiltSpeed = m_tiltSpeed * 0.6;
						#endif
					}
					else if(muc_Dimensions == 1)
					{
						
						m_panSpeed = m_panSpeed * 1.3;
						m_tiltSpeed = m_tiltSpeed * 1.3;
					}

				break;
			  case DOME_OPERA_PTZCTR_UP:
			  case DOME_OPERA_PTZCTR_DOWN:
			  		if(muc_Dimensions == 1)
					{
						
						m_panSpeed = m_panSpeed * 1.3;
						m_tiltSpeed = m_tiltSpeed * 1.3;
					}
				break;
			default:
				break;
				}
			}

			DOMEDEBUG(DBG_LEVE_INFO, "[---cmd = %d--- m_panSpeed,m_panSpeed:[%d, %d]]", cmd, m_panSpeed, m_tiltSpeed);
			m_ptrmoveCorrectHandle->move(cmd, std::abs(m_panSpeed), std::abs(m_tiltSpeed));
			
			lastcmd = cmd;
			m_mapAxisInfo[AXIS_HORIZON].lastSpeed = m_panSpeed;
			m_mapAxisInfo[AXIS_VERTICAL].lastSpeed = m_tiltSpeed;
		}

		void ptztrack::copyPoint()
		{
			
			std::unique_lock<std::mutex> lk(mutlock); // cvlock
			
			DOMEDEBUG(DBG_LEVE_INFO, "");
			cvlock.wait(lk, [this]()
			{
				if (this->m_bstop)
				{
					// startFocusProcess();
					DOMEDEBUG(DBG_LEVE_INFO, "");
					return true;
				}
				DOMEDEBUG(DBG_LEVE_INFO, "");
				return !this->catchObjCache.empty(); 
			});

			if (!m_bstop)
			{
				for (auto item : catchObjCache)
				{
					
					if (0 == std::get<0>(item))
					{
						m_blostobj = true;
						m_s32CurCatchid = 0;
						DOMEDEBUG(DBG_LEVE_INFO, "");
						break;
					}
					else
					{
						OBJ_POINT_T emptyPon = {};
						
						OBJ_POINT_T &leftTop = std::get<2>(lastObjCache);
						OBJ_POINT_T &rightBottom = std::get<3>(lastObjCache);

						
						if (emptyPon != std::get<2>(item) && emptyPon != std::get<3>(item))
						{
							if (!(leftTop == std::get<2>(item)) || !(rightBottom == std::get<3>(item)))
							{
								// stopFocusProcess();
								
								lastObjCache = item;
								OBJ_RECT_T rect = {std::get<2>(item), std::get<3>(item), {}};
								
								m_s32CurCatchid = m_s32CurCatchid == 0 ? std::get<1>(item) : m_s32CurCatchid;
								m_blostobj = false;
								
								m_stObjRectlist.push_back(std::move(rect));
							}
							else
							{
								moveStop();
								DOMEDEBUG(DBG_LEVE_INFO, "leftTop.x, leftTop.y, rightBottom.x, rightBottom.y:[%f, %f, %f, %f]", leftTop.x, leftTop.y, rightBottom.x, rightBottom.y);
								//DOMEDEBUG(DBG_LEVE_INFO, "std::get<2>(item).x, std::get<2>(item).y, std::get<3>(item).x, std::get<3>(item).y:[%f, %f, %f, %f]", std::get<2>(item).x, std::get<2>(item).y, std::get<3>(item).x, std::get<3>(item).y);
							}

						}
						else
						{
							moveStop();
							DOMEDEBUG(DBG_LEVE_INFO, "leftTop.x, leftTop.y, rightBottom.x, rightBottom.y:[%f, %f, %f, %f]", leftTop.x, leftTop.y, rightBottom.x, rightBottom.y);
							//DOMEDEBUG(DBG_LEVE_INFO, "std::get<2>(item).x, std::get<2>(item).y, std::get<3>(item).x, std::get<3>(item).y:[%f, %f, %f, %f]", std::get<2>(item).x, std::get<2>(item).y, std::get<3>(item).x, std::get<3>(item).y);
						}

					}
				}
				
				catchObjCache.clear();
			}
			lk.unlock();
		}

		
		void ptztrack::catchautoTrackobj(const CTRC_INT_TARGET_T &result_obj)
		{
				OBJ_POINT_T leftTop = {result_obj.fLeft, result_obj.fTop, 0.0, 0.0}, rightBottom = {result_obj.fRight, result_obj.fBottom, 0.0, 0.0};
				std::lock_guard<std::mutex> lk(mutlock); // cvlock
				catchObjCache.push_back(std::move(std::make_tuple(result_obj.flag, result_obj.s32Id, leftTop, rightBottom)));

				if(domemanage::Instance()->getSwitch().bIsNeed3DINTELLIGENT)
				{
					if(TarckScene == 1 && result_obj.flag && m_s32LastId != result_obj.s32Id) 
					{
						DOMEDEBUG(DBG_LEVE_INFO, "11111111111111[%d,%d,%d]", result_obj.flag, result_obj.s32Id, m_s32LastId);
						
						std::lock_guard<std::mutex> lkS(mutlockScene);
						TarckScene = 2;
						m_s32LastId = result_obj.s32Id;
						IntelligentSceneCustomToFull();	
					}
					else if(TarckScene == 2 && (result_obj.flag == 0 || m_s32LastId != result_obj.s32Id))
					{
						DOMEDEBUG(DBG_LEVE_INFO, "22222222222[%d,%d,%d]", result_obj.flag, result_obj.s32Id, m_s32LastId);
						
						std::lock_guard<std::mutex> lkS(mutlockScene);
						TarckScene = 1;
						m_s32LastId = result_obj.s32Id;
						moveStop();
						domeglobal::msleep_for(1000);
					}
					DOMEDEBUG(DBG_LEVE_INFO, "[%d,%d] [%f, %f, %f, %f]", result_obj.flag, result_obj.s32Id, result_obj.fLeft, result_obj.fTop, result_obj.fRight, result_obj.fBottom);
				}

				cvlock.notify_one();
		}
	}
}
