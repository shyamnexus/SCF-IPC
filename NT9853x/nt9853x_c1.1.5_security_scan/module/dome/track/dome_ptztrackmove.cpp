#include "dome_ptztrack.h"
#include "dome_manage.h"
#include "lensctrl.h"
#define MAX_LAST_TRACKING_TIME 300
#define MAX_LOST_TRACKING_TIME 20

namespace domeptzfunc
{
    namespace intobjtrack
    {
        void ptztrack::moveCorrectHandle::resetCnt()
        {
            // DEBUG("\e[1;35m [%s]<%d>[lwk][----resetCnt---]\033[0m\n",__func__,__LINE__);
            // std::lock_guard<std::mutex> lk(mutlock);
            //cancelReturn();
            cancelTrack();
            u32Cnt = 0;
        }

        void ptztrack::moveCorrectHandle::startMoveCorrect()
        {
            if (!m_MoveCorrectThread)
            {
                bstopThread = false;
                m_MoveCorrectThread = std::make_shared<std::thread>(MoveCorrectProcessThread, this);
            }
        }

        void ptztrack::moveCorrectHandle::stopMoveCorrect()
        {
            if (m_MoveCorrectThread)
            {
                bstopThread = true;
                m_MoveCorrectThread->join();
            }
            return;
        }

        void ptztrack::moveCorrectHandle::MoveCorrectProcessThread(void *para)
        {
            prctl(PR_SET_NAME, (unsigned long)"dome_CorrectProcess", 0, 0, 0);
            moveCorrectHandle *pMoveCorrectHandleThread = static_cast<moveCorrectHandle *>(para);
            pMoveCorrectHandleThread->MoveCorrectProcessTask();
        }

         
        void ptztrack::moveCorrectHandle::MoveCorrectProcessTask()
        {
            int trackTime = 0;
            while (!bstopThread)
            {
                if (s32Tracking == 1)
                {
                    trackTime = u32LastTrackTime;
                    while (s32Tracking == 1 && --trackTime)
                    {
                        domeglobal::secsleep_for(1);
                    }

                    if(trackTime == 0)
                    {
                        lastTrackTimeFlag = true;
                        
                        domeglobal::msleep_for(100);
                    }
                }
                else if (s32Tracking == -1)
                {
                    trackTime = u32LostTrackTime;
                    while (s32Tracking == -1 && --trackTime)
                    {
                        domeglobal::secsleep_for(1);
                    }
                }
                else
                {
                    domeglobal::secsleep_for(1);
                    continue;
                }

                if (s32Tracking != 0 && trackTime == 0)
                {
                    m_isStartAFfunc(RSFOCUS_MODE_T::SECEDE);
                    cancelTrack();
                    returnStatus();
                    if(lastTrackTimeFlag == true)
                    {
                        
                        domeglobal::msleep_for(1200);
                        lastTrackTimeFlag = false;
                    }
                }
            }
        }

        void ptztrack::moveCorrectHandle::setTrack(int trackState)
        {
            s32Tracking = trackState;
        }

        void ptztrack::moveCorrectHandle::cancelTrack()
        {
            s32Tracking = 0;
        }

        // void ptztrack::moveCorrectHandle::presetReturn()
        // {
        //     breturn = true;
        // }

        // void ptztrack::moveCorrectHandle::cancelReturn()
        // {
        //     breturn = false;
        // }

        void ptztrack::moveCorrectHandle::returnStatus()
        {
            domemanage::Instance()->returnFirstPreset();
        }

        void ptztrack::moveCorrectHandle::setTrackTime(unsigned int lastTrackTime, unsigned int lostTrackTime)
        {
            u32LastTrackTime = MIN((lastTrackTime < 1 ? 1 : lastTrackTime), MAX_LAST_TRACKING_TIME);
            u32LostTrackTime = MIN((lostTrackTime < 1 ? 1 : lostTrackTime), MAX_LOST_TRACKING_TIME);
        }

        void ptztrack::moveCorrectHandle::move(DOME_OPERA_CTRL_CMD_E cmd, unsigned int panSpeed, unsigned int tiltSpeed)
        {
            
            // if(m_isMoveingFocusfunc() && cmd != DOME_OPERA_PTZCTR_STOP)
            // {
            //     DEBUG("\033[1;32;40m<%s>(%d)[---Autofocus in progress !!!---]\033[0m\n", __func__, __LINE__);
            //     return;
            // }

            
            if (domemanage::Instance()->GetOperationState())
            {
                if(domemanage::Instance()->getSwitch().bSupportLENSAF)
                {
                    if (domemanage::Instance()->GetAutoFocusState())
                    {
                        domemanage::Instance()->SetOperationState(false);
                        domemanage::Instance()->SetAutoFocusState(false);
                    }
                     
                    m_isStartAFfunc(RSFOCUS_MODE_T::AUTO);
                    bstart = false;
                }
                else if(domemanage::Instance()->getSwitch().bSupportLENSDF)
                {
                    
                   if (domemanage::Instance()->GetAutoFocusState())
                    {
                        domemanage::Instance()->SetOperationState(false);
                        domemanage::Instance()->SetAutoFocusState(false);
                    } 
                }
                DOMEDEBUG(DBG_LEVE_INFO, "Highest manual priority !!!");
                return;
            }

            
            if(lastTrackTimeFlag == true)
            {
                return;
            }

            if(domemanage::Instance()->getSwitch().bSupportLENSAF)
            {
                if (cmd == DOME_OPERA_PTZCTR_STOP)
                {
                    bstart = false;
                    m_isStartAFfunc(RSFOCUS_MODE_T::SECEDE); 
                }
                else
                {
                    
                    if(bAutoIsMultiple)
                    {
                        DOMEDEBUG(DBG_LEVE_INFO, "bAutoIsMultiple=%d!!!", bAutoIsMultiple);
                    }
                    
                    if (!bstart && !bAutoIsMultiple)
                    {
                        m_isStartAFfunc(RSFOCUS_MODE_T::NO_FOCUS);
                        bstart = true;
                    }
                }
            }

            ptzctrl::Instance()->ptzControl(cmd, panSpeed, tiltSpeed);
        }
    }
}