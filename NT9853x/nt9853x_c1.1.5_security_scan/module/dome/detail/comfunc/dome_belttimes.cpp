#include "dome_comfunc.h"
#include "dome_ptzctrl.h"

namespace dome
{
    namespace detail
    {
/**
 *
 *  beltTimes
 *
 **/
        struct DomeComFunc::beltTimes : public std::enable_shared_from_this<DomeComFunc::beltTimes>
        {
            #define PANBELTTIMESMAXMUN  (2000 * 1000)
            #define TILTBELTTIMESMAXNUM (2000 * 1000)

            unsigned int m_u32PanBeltTimesMax = PANBELTTIMESMAXMUN;  
            unsigned int m_u32TiltBeltTimesMax = TILTBELTTIMESMAXNUM; 

            unsigned int m_beltTimesUsePercent = 0;		
            unsigned int m_lastBeltTimesUsePercent = 0;	

            std::shared_ptr<DomeComFunc::beltTimes> GetThisSharedObject(){return shared_from_this();}

            void refreshBeltTime(unsigned int panBeltTimesIncrement, unsigned int tiltBeltTimesIncrement)
            {
                float panBeltTimesUsePercent = 0;
                float tiltBeltTimesUsePercent = 0;
                IpcSysJsonPara::PTZ_INFO_S pPtzParam = {0};
                IpcSysJsonPara::PtzScheduleSet_t pstPtzschedule = {0};
                if(panBeltTimesIncrement > 0 || tiltBeltTimesIncrement > 0)
                {
                    
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
                    GetBeltTimes(pPtzParam.panBeltTimes, pPtzParam.tiltBeltTimes);
                    pPtzParam.panBeltTimes += panBeltTimesIncrement;
                    pPtzParam.tiltBeltTimes += tiltBeltTimesIncrement;
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, false);

                    GetBeltTimesUsePercent(panBeltTimesUsePercent, tiltBeltTimesUsePercent);
                    m_beltTimesUsePercent = max(panBeltTimesUsePercent, tiltBeltTimesUsePercent);
                    if(m_beltTimesUsePercent >= 90 && m_lastBeltTimesUsePercent < 90)
                    {
                        
                        ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_STOP, 0);
                    }

                    if(m_beltTimesUsePercent >= 100 && m_lastBeltTimesUsePercent < 100)
                    {
                        
                        ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_STOP, 0);
                        
                        pPtzParam.currentCruiseMode = PTZ_NO_CRUISE;

                    }

                    m_lastBeltTimesUsePercent = m_beltTimesUsePercent;
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);
                }

                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET, pstPtzschedule);

                if((pstPtzschedule.RecoverPtzFlag != 0 && pstPtzschedule.RecoverPtzFlag != 1 && pstPtzschedule.RecoverPtzFlag != 7) && IsBeltOverTimes() == RS_TRUE)
                {
                    //DOMEDEBUG("Over BeltTimesMax, stop! RecoverPtzFlag=%u", pstPtzschedule.RecoverPtzFlag);
                    ptzctrl::Instance()->ptzControl(DOME_OPERA_PTZCTR_STOP, 0);
                    pstPtzschedule.RecoverPtzFlag = 0;
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET, pstPtzschedule, true);
                }

            }

            void GetBeltTimes(unsigned int &panBeltTimes, unsigned int &tiltBeltTimes)
            {
                IpcSysJsonPara::PTZ_INFO_S pPtzParam = {0};
                unsigned int panBeltTimesMax = 0;
                unsigned int tiltBeltTimesMax = 0;
                GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam);
                GetBeltTimesMax(panBeltTimesMax, tiltBeltTimesMax);
                if(pPtzParam.isUsed == PTZ_FACTORY_MAGIC_V1)
                {
                    
                    //DOMEDEBUG("PTZ_FACTORY_MAGIC_V1, reset param");
                    pPtzParam.panBeltTimes = (pPtzParam.panBeltTimes / 60.0 / 60.0 / 800.0) * panBeltTimesMax;	
                    pPtzParam.panBeltTimes = max(min(pPtzParam.panBeltTimes, panBeltTimesMax), 0U);
                    pPtzParam.tiltBeltTimes = max(min(pPtzParam.panBeltTimes, tiltBeltTimesMax), 0U);
                    pPtzParam.isUsed = PTZ_FACTORY_MAGIC_CURRENT;
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);
                }
                else if(pPtzParam.isUsed == PTZ_FACTORY_MAGIC_CURRENT)
                {

                }
                else
                {
                    
                    // DOMEDEBUG("First time used!");
                    pPtzParam.panBeltTimes = 0;
                    pPtzParam.tiltBeltTimes = 0;
                    pPtzParam.isUsed = PTZ_FACTORY_MAGIC_CURRENT;
                    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, pPtzParam, true);
                }
                panBeltTimes = pPtzParam.panBeltTimes;
                tiltBeltTimes = pPtzParam.tiltBeltTimes;
            }

            void SetBeltTimes(const unsigned int &panBeltTimesMax, const unsigned int &tiltBeltTimesMax)
            {
                m_u32PanBeltTimesMax = panBeltTimesMax;
                m_u32TiltBeltTimesMax = tiltBeltTimesMax;
            }

            void GetBeltTimesMax(unsigned int &panBeltTimesMax, unsigned int &tiltBeltTimesMax)
            {
                panBeltTimesMax = m_u32PanBeltTimesMax;
                tiltBeltTimesMax = m_u32TiltBeltTimesMax;
            }

            bool IsBeltOverTimes()
            {
                unsigned int panBeltTimes = 0;
                unsigned int tiltBeltTimes = 0;
                unsigned int panBeltTimesMax = 0;
                unsigned int tiltBeltTimesMax = 0;
                bool ret = false;

                GetBeltTimes(panBeltTimes, tiltBeltTimes);
                GetBeltTimesMax(panBeltTimesMax, tiltBeltTimesMax);
                DOMEDEBUG(DBG_LEVE_INFO, "panBeltTimes=%u tiltBeltTimes=%u panBeltTimesMax=%u tiltBeltTimesMax=%u", panBeltTimes, tiltBeltTimes, panBeltTimesMax, tiltBeltTimesMax);

                if(panBeltTimes >= panBeltTimesMax || tiltBeltTimes >= tiltBeltTimesMax)
                {
                    DOMEDEBUG(DBG_LEVE_INFO, "Over BeltTimesMax");
                    ret = true;
                }
                return ret;
            }

            void GetBeltTimesUsePercent(float &panBeltTimesUsePercent, float &tiltBeltTimesUsePercent)
            {
                unsigned int panBeltTimes = 0;
                unsigned int tiltBeltTimes = 0;
                unsigned int panBeltTimesMax = 0;
                unsigned int tiltBeltTimesMax = 0;
                GetBeltTimes(panBeltTimes, tiltBeltTimes);
                GetBeltTimesMax(panBeltTimesMax, tiltBeltTimesMax);

                panBeltTimesUsePercent = max(min(static_cast<double>(panBeltTimes) / static_cast<double>(panBeltTimesMax)*100.0, 100.0), 0.0);
                tiltBeltTimesUsePercent = max(min(static_cast<double>(tiltBeltTimes) / static_cast<double>(tiltBeltTimesMax)*100.0, 100.0), 0.0);
                DOMEDEBUG(DBG_LEVE_INFO, "panBeltTimes=%u panBeltTimesMax=%u", panBeltTimes, panBeltTimesMax);
                DOMEDEBUG(DBG_LEVE_INFO, "tiltBeltTimes=%u tiltBeltTimesMax=%u", tiltBeltTimes, tiltBeltTimesMax);
                DOMEDEBUG(DBG_LEVE_INFO, "panBeltTimesUsePercent=%.2f tiltBeltTimesUsePercent=%.2f", panBeltTimesUsePercent, tiltBeltTimesUsePercent);
            }
        };
    }

    namespace detail
    {
        void DomeComFunc::InitBeltTimesHandle()
        {
            if(!m_ptrBeltTimesHandle)
            {
                m_ptrBeltTimesHandle = make_unique<beltTimes>();
            }
        }

        bool DomeComFunc::IsBeltOverTimes()
        {
            if (m_ptrBeltTimesHandle)
            {
                return m_ptrBeltTimesHandle->IsBeltOverTimes();
            }
            else
            {
                DOMEDEBUG(DBG_LEVE_ERR, "BeltTimes mode no init !!!");
            }
            return false;
        }

        void DomeComFunc::GetBeltTimesUsePercent(float &panBeltTimesUsePercent, float &tiltBeltTimesUsePercent)
        {

            if (m_ptrBeltTimesHandle)
            {
                m_ptrBeltTimesHandle->GetBeltTimesUsePercent(panBeltTimesUsePercent, tiltBeltTimesUsePercent);
            }
            else
            {
                DOMEDEBUG(DBG_LEVE_ERR, "BeltTimes mode no init !!!");
                return;
            }
        }

        void DomeComFunc::refreshBeltTime(unsigned int panBeltTimesIncrement, unsigned int tiltBeltTimesIncrement)
        {
            if (m_ptrBeltTimesHandle)
            {
                m_ptrBeltTimesHandle->refreshBeltTime(panBeltTimesIncrement, tiltBeltTimesIncrement);
            }
            else
            {
                DOMEDEBUG(DBG_LEVE_ERR, "BeltTimes mode no init !!!");
                return;
            }
        }

        void DomeComFunc::GetBeltTimes(unsigned int &panBeltTimes, unsigned int &tiltBeltTimes)
        {
            if (m_ptrBeltTimesHandle)
            {
                m_ptrBeltTimesHandle->GetBeltTimes(panBeltTimes, tiltBeltTimes);
            }
            else
            {
                DOMEDEBUG(DBG_LEVE_ERR, "BeltTimes mode no init !!!");
                return;
            }
        }

        void DomeComFunc::SetBeltTimes(const unsigned int &panBeltTimesMax, const unsigned int &tiltBeltTimesMax)
        {
            if (m_ptrBeltTimesHandle)
            {
                m_ptrBeltTimesHandle->SetBeltTimes(panBeltTimesMax, tiltBeltTimesMax);
            }
            else
            {
                DOMEDEBUG(DBG_LEVE_ERR, "BeltTimes mode no init !!!");
                return;
            }
        }

        void DomeComFunc::GetBeltTimesMax(unsigned int &panBeltTimesMax, unsigned int &tiltBeltTimesMax)
        {
            if (m_ptrBeltTimesHandle)
            {

                m_ptrBeltTimesHandle->GetBeltTimesMax(panBeltTimesMax, tiltBeltTimesMax);
            }
            else
            {
                DOMEDEBUG(DBG_LEVE_ERR, "BeltTimes mode no init !!!");
                return;
            }
        }
    }
}