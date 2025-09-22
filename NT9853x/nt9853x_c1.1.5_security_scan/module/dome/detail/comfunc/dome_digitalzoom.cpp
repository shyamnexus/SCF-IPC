#include "dome_comfunc.h"
#include "dome_manage.h"
#include "lensctrl.h"
#include "dome_interface.h"

#define MAX_DIGITAL_SENSOR_NUM    96           

namespace dome
{
    namespace detail
    {
 /**
 *
 *  digitalZoom
 *
 **/
        struct DomeComFunc::digitalZoom : public DomeThreadTask
        {
            int curOpticsZoomValue;
            Rect_t stDigitalZoomRect;
            int sensorWidth;
            int sensorHeight;
            int digitalZoomOperateCmd;
            int curDigitalMultiple;
            bool stopZoomOutCmdFlag;
			DomeRsHttpApiInfo_T pstPtzInfo{};
            bool digitalZoomCutInFlag;
            int digitalZoomOutMaxMultiple;
			int digitalZoomRatio;
			bool setDigitalZoomRateFlag; 
			int  setDigitalZoomRate; 
            explicit digitalZoom(int Width,int Height,int digitalRatio):DomeThreadTask("dome_DigitalZoomProcessTask"),
                                    sensorWidth(Width),
                                    sensorHeight(Height),
                                    digitalZoomRatio(digitalRatio),
                                    digitalZoomOperateCmd(0),
                                    curDigitalMultiple(0),
									pstPtzInfo({})
                    
            {
   				stDigitalZoomRect.X = 0;
				stDigitalZoomRect.Y = 0;
				stDigitalZoomRect.Width = 0;
				stDigitalZoomRect.Height = 0;
				stopZoomOutCmdFlag = true;
				curOpticsZoomValue = 0;
				digitalZoomCutInFlag = false;
				digitalZoomOutMaxMultiple = 0;
				setDigitalZoomRateFlag = false;
				setDigitalZoomRate = 0;

            }

            ~digitalZoom() noexcept
            {
                // if(m_ThisModeDomeThread)
                // {
                //     m_ThisModeDomeThread->stopModeHandle();
                //     m_ThisModeDomeThread = nullptr;
                // }
            }

            digitalZoom(const digitalZoom&) = delete;
            digitalZoom& operator=(const digitalZoom&) = delete;

            void runTask() override
            {
                DigitalZoomProcessTask();
            }
			void SetDigitalZoomCmd(int digitalCmd)
			{
				digitalZoomOperateCmd = digitalCmd;
			}
			void SetOpticalZoomFlag(bool opticalZoomFlag ,const DomeRsHttpApiInfo_T *pstPtzInfo_t)
			{
				stopZoomOutCmdFlag = opticalZoomFlag;
				rs_memcpy_s(&pstPtzInfo, sizeof(DomeRsHttpApiInfo_T), pstPtzInfo_t, sizeof(DomeRsHttpApiInfo_T));
			}

			void CloseDigitalZoom()
			{
				while(curDigitalMultiple > 0 && curDigitalMultiple <= 85)
				{
					curDigitalMultiple = curDigitalMultiple - 1;
					SetDigitalZoomRectSize(curDigitalMultiple);
					
					if(curDigitalMultiple == 0)
					{
						digitalZoomCutInFlag = false;
						break;
					}
					domeglobal::msleep_for(30);
				}
			}

			void SetDigitalZoomArriveaSsignRate(int digitalZoomRate_t)
			{
				setDigitalZoomRate = digitalZoomRate_t;
				setDigitalZoomRateFlag = true;
			}

			void HandleTourDigitalZoomRate(int presetNum_t)
			{
				const IpcSysJsonPara::PTZ_INFO_S* pHkPtzParam = NULL;
			    GetStructPtrM(pHkPtzParam, IpcSysJsonPara::PTZ_INFO_S, IpcSysJsonPara::TYPE_HK_PTZ_INFO);
				if(pHkPtzParam->currentCruiseMode == PTZ_MODE_TOUR)
				{
					int digitalZoomRate = pHkPtzParam->preset_point[presetNum_t - 1].digitalZoomPos;
					SetDigitalZoomArriveaSsignRate(digitalZoomRate);
				}
			}

			void SetDigitalZoomEnable(int digitalRatio)
			{
				if(digitalZoomRatio > digitalRatio)
				{
					digitalZoomCutInFlag = true;
				}
				digitalZoomRatio = digitalRatio;
				
			}

			void SetDigitalZoomOutMaxMultiple()
			{
				if(digitalZoomRatio == 0)
				{
					digitalZoomOutMaxMultiple = 0;
				}
				else if(digitalZoomRatio == 1)
				{
					digitalZoomOutMaxMultiple = MAX_DIGITAL_SENSOR_NUM/8;
				}
				else if(digitalZoomRatio == 2)
				{
					digitalZoomOutMaxMultiple = MAX_DIGITAL_SENSOR_NUM/4;
				}
				else if(digitalZoomRatio == 3)
				{
					digitalZoomOutMaxMultiple = MAX_DIGITAL_SENSOR_NUM/2;
				}
				else if(digitalZoomRatio == 4)
				{
					digitalZoomOutMaxMultiple = 85;
				}
				
			}
			
			int GetCurDigitalMultiple()
			{
				int curDigitalMultiple_t = 0;
				curDigitalMultiple_t = curDigitalMultiple;
				return curDigitalMultiple_t;
			}
			void SetDigitalZoomRectSize(int curMultiple)
			{
				int zoomWidth = 0;
				int zoomHeight = 0;
				zoomWidth  = RangeMap(curMultiple, 0, MAX_DIGITAL_SENSOR_NUM, 0, sensorWidth/2);
				zoomHeight = RangeMap(curMultiple, 0, MAX_DIGITAL_SENSOR_NUM, 0, sensorHeight/2);

				
				if(zoomWidth%4 != 0)
				{   
					zoomWidth = zoomWidth - (zoomWidth%4) + 4;
				}
				if(zoomHeight%4 != 0)
				{
					zoomHeight = zoomHeight - (zoomHeight%4) + 4;
				}

				stDigitalZoomRect.X = zoomWidth;
				stDigitalZoomRect.Y = zoomHeight;
				stDigitalZoomRect.Width = sensorWidth - zoomWidth * 2;
				stDigitalZoomRect.Height = sensorHeight - zoomHeight * 2;

			}
			void DigitalZoomProcessTask()
            {
               	if(digitalZoomRatio > 0)
               	{
					lensctrl::Instance()->ptz_GetZoomValue(curOpticsZoomValue);
					
					 if(curOpticsZoomValue > 16384)
					 {
					 	printf("\033[1;31;40m<%s>(%d) error!! curOpticsZoomValue=%d\033[0m\n", __func__, __LINE__, curOpticsZoomValue);		
					 }
					if(curOpticsZoomValue >= 16384)
					{
						
						if(setDigitalZoomRateFlag == true)
						{
							SetDigitalZoomOutMaxMultiple();
							
							if(setDigitalZoomRate >= digitalZoomOutMaxMultiple)
							{
								setDigitalZoomRate = digitalZoomOutMaxMultiple;
							}

							if(curDigitalMultiple < setDigitalZoomRate)
							{
								
								while(curDigitalMultiple >= 0 && curDigitalMultiple <= 85)
								{
									curDigitalMultiple = curDigitalMultiple + 1;
									SetDigitalZoomRectSize(curDigitalMultiple);
									
									if(curDigitalMultiple == setDigitalZoomRate)
									{
										break;
									}
									domeglobal::msleep_for(30);
								}
							}
							else if(curDigitalMultiple > setDigitalZoomRate)
							{
								
								while(curDigitalMultiple > 0 && curDigitalMultiple <= 85)
								{
									curDigitalMultiple = curDigitalMultiple - 1;
									SetDigitalZoomRectSize(curDigitalMultiple);

									if(curDigitalMultiple == setDigitalZoomRate)
									{
										break;
									}
									domeglobal::msleep_for(30);
								}
							}
						   	setDigitalZoomRateFlag = false;
						}
						else
						{
							if(digitalZoomOperateCmd == 1)
							{
								SetDigitalZoomOutMaxMultiple();
								while(curDigitalMultiple >= 0 && curDigitalMultiple < digitalZoomOutMaxMultiple)
								{
									curDigitalMultiple = curDigitalMultiple + 1;
									SetDigitalZoomRectSize(curDigitalMultiple);
									
									if(digitalZoomOperateCmd == 0 || curDigitalMultiple == digitalZoomOutMaxMultiple)
									{
										break;
									}
									domeglobal::msleep_for(30);
								}
							}
					
							if(digitalZoomOperateCmd == 2)
							{
								while(curDigitalMultiple > 0 && curDigitalMultiple <= 85)
								{
									curDigitalMultiple = curDigitalMultiple - 1;
									SetDigitalZoomRectSize(curDigitalMultiple);

									if(digitalZoomOperateCmd == 0 || curDigitalMultiple == 0)
									{
										break;
									}

									if(stopZoomOutCmdFlag == true && curDigitalMultiple <= 3)
									{
										domeinterface::httpapiinterface::ctrPtzMode(DOME_HTTPAPI_CTRL_ZOOMOUT, &pstPtzInfo);
									}
									domeglobal::msleep_for(30);
								}
								
							}

							
							if(digitalZoomCutInFlag == true)
							{
								SetDigitalZoomOutMaxMultiple();
								
								if(curDigitalMultiple > digitalZoomOutMaxMultiple)
								{
									
									while(curDigitalMultiple > 0 && curDigitalMultiple <= 85)
									{
										curDigitalMultiple = curDigitalMultiple - 1;
										SetDigitalZoomRectSize(curDigitalMultiple);
										
										if(curDigitalMultiple == digitalZoomOutMaxMultiple)
										{
											digitalZoomCutInFlag = false;
											break;
										}
										domeglobal::msleep_for(30);
									}
								}
							}
						}
					}

					domeglobal::msleep_for(200);
			   }
			   else if(digitalZoomRatio == 0)
			   {
				   if(digitalZoomCutInFlag == true)
				   {
				   		while(curDigitalMultiple > 0 && curDigitalMultiple <= 85)
					   {
					   		curDigitalMultiple = curDigitalMultiple - 1;
							SetDigitalZoomRectSize(curDigitalMultiple);
							
							if(curDigitalMultiple == 0)
							{
								digitalZoomCutInFlag = false;
								break;
							}
							domeglobal::msleep_for(30);
					   }
				   		
				   }

				   if(setDigitalZoomRateFlag == true)
				   {
						setDigitalZoomRateFlag = false;
				   }
				   domeglobal::msleep_for(1000);
			   }
			}
			void TestDigitalZoomfun()
			{
				#if 0
					
					static int stS32curDigitalMultiple = 0;
					if(digitalZoomOperateCmd == 1)
					{
						SetDigitalZoomOutMaxMultiple();
						while(stS32curDigitalMultiple >= 0 && stS32curDigitalMultiple <= 85)
						{
							stS32curDigitalMultiple = stS32curDigitalMultiple + 1;
							SetDigitalZoomRectSize(stS32curDigitalMultiple);
						
							if(digitalZoomOperateCmd == 0 || stS32curDigitalMultiple >= 85)
							{
								break;
							}
							domeglobal::msleep_for(30);
						}
					}
					
					if(digitalZoomOperateCmd == 2)
					{
						while(stS32curDigitalMultiple > 0 && stS32curDigitalMultiple <= 85)
						{
							stS32curDigitalMultiple = stS32curDigitalMultiple - 1;
							SetDigitalZoomRectSize(stS32curDigitalMultiple);

							if(digitalZoomOperateCmd == 0 || stS32curDigitalMultiple == 0)
							{
								break;
							}

							domeglobal::msleep_for(30);
						}
					
					}

				#endif
			}
 
        };
    }
    namespace detail
    {
    	
        void DomeComFunc::InitDigitalZoomHandle(int SensorWidth,int SensorHeight,int digitalRatio)
        {
            //return;
            if(!m_ptrDigitalZoomHandle)
            {
                m_ptrDigitalZoomHandle = make_shared<digitalZoom>(SensorWidth,SensorHeight,digitalRatio);
                DomeThreadPool::Instance()->Access().pushThread<DomeCricThread>(m_ptrDigitalZoomHandle.get());
            }
        }
		
		void DomeComFunc::SetDigitalZoomCmd(int digitalCmd)
		{
			if(m_ptrDigitalZoomHandle)
			{
				m_ptrDigitalZoomHandle->SetDigitalZoomCmd(digitalCmd);
			}
		}

		int DomeComFunc::GetCurDigitalMultiple()
		{
			if(m_ptrDigitalZoomHandle)
			{
				return m_ptrDigitalZoomHandle->GetCurDigitalMultiple();
			}
			return 0;
		}

		void DomeComFunc::SetOpticalZoomFlag(bool opticalZoomFlag, const DomeRsHttpApiInfo_T *pstPtzInfo_t)
		{
			if(m_ptrDigitalZoomHandle)
			{
				m_ptrDigitalZoomHandle->SetOpticalZoomFlag(opticalZoomFlag, pstPtzInfo_t);
			}
		}

		void DomeComFunc::CloseDigitalZoom()
		{
			if(m_ptrDigitalZoomHandle)
			{
				m_ptrDigitalZoomHandle->CloseDigitalZoom();
			}
		}

		void DomeComFunc::SetDigitalZoomArriveaSsignRate(int digitalZoomRate_t)
		{
			if(m_ptrDigitalZoomHandle)
			{
				m_ptrDigitalZoomHandle->SetDigitalZoomArriveaSsignRate(digitalZoomRate_t);
			}
		}

		void DomeComFunc::HandleTourDigitalZoomRate(int presetNum_t)
		{
			if(m_ptrDigitalZoomHandle)
			{
				m_ptrDigitalZoomHandle->HandleTourDigitalZoomRate(presetNum_t);
			}
		}

		void DomeComFunc::SetDigitalZoomEnable(int digitalRatio)
		{
			if(m_ptrDigitalZoomHandle)
			{
				m_ptrDigitalZoomHandle->SetDigitalZoomEnable(digitalRatio);
			}
		}

    }

}