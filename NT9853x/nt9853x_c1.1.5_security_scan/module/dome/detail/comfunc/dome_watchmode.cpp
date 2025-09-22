#include "dome_comfunc.h"

namespace dome
{
    namespace detail
    {
/**
 * watchmodeHandle
 * */
        struct DomeComFunc::watchmodeHandle : public DomeThreadTask
        {
            enum
            {
                PTZ_WATCH_DEFAULT_CRUISE = 0,
                PTZ_WATCH_POINT_SET = 1,
                PTZ_WATCH_LINE_SCAN = 2,
                PTZ_WATCH_TOUR = 3,
                PTZ_WATCH_PATTERN_SCAN = 4,
            };

            //bool                                                  m_brun;
            int     m_waitcnt;
            int                                                     m_s32LastWatchCuris;
            bool m_stop;
            bool m_bcontinue;
            bool m_break;
            bool m_bcancle;
            bool m_bwait;
            bool m_btrack;
            DomeWatchModeStatus_T m_stDomeWatchModeStatus{};
            std::mutex mutlock{};
			std::condition_variable cvlock{};
            //std::unique_ptr<DomeThread>                         m_ThisModeDomeThread;
            std::function<void(DomeWatchModeStatus_T&)>         m_funcGetWatchStatusAction;
            std::function<void(DOME_OPERA_CTRL_CMD_E,int,int)>  m_funcPtzctrolAction;
            std::function<void(int&, unsigned char)>            m_funcClearWatchBreakFgAction;

            explicit watchmodeHandle(   const std::function<void(DomeWatchModeStatus_T&)>&          _funcGetWatchStatusAction,
                                        const std::function<void(DOME_OPERA_CTRL_CMD_E,int,int)>&   _funcPtzctrolAction,
                                        const std::function<void(int&, unsigned char)>&             _funcClearWatchBreakFgAction):
            //m_brun(false),
            DomeThreadTask("dome_WatchmodeHandleProcessTask"),
            m_waitcnt(0),
            m_s32LastWatchCuris(-1),
            m_stop(false),
            m_bcontinue(false),
            m_break(false),
            m_bcancle(false),
            m_bwait(true),
            m_btrack(false),
            m_stDomeWatchModeStatus({}),
            m_funcGetWatchStatusAction(_funcGetWatchStatusAction),
            m_funcPtzctrolAction(_funcPtzctrolAction),
            m_funcClearWatchBreakFgAction(_funcClearWatchBreakFgAction)
            {
                // m_ThisModeDomeThread = std::make_unique<DomeThread>(std::bind(&watchmodeHandle::WatchmodeHandleProcessTask, this),
                //                                                     std::string("dome_WatchmodeHandleProcessTask"));
                // m_ThisModeDomeThread->startModeHandle();
            }

            ~watchmodeHandle() noexcept
            {
                // if(m_ThisModeDomeThread)
                // {
                //     m_ThisModeDomeThread->stopModeHandle();
                //     m_ThisModeDomeThread = nullptr;
                // }
            }

            watchmodeHandle(const watchmodeHandle&) = delete;
            watchmodeHandle& operator=(const watchmodeHandle&) = delete;

            void runTask() override
            {
                if(!m_stop)
                {
                    WatchmodeHandleProcessTask();
                }
                else
                {
                    DOMEDEBUG(DBG_LEVE_INFO, "watchmode stop !!!");
                    domeglobal::secsleep_for(1);
                }
            }

            void closeWatchMode() 
            {
                if(!m_stop)
                {
                    m_stop = true;
                    noWaitBreakWatchMode();
                }
            }

            void setTrackWatch(bool _b)
            {
                if(!m_stop)
                {
                    m_btrack = _b;
                }
            }

            void breakWatchMode()
            {
                DEBUG("\033[1;33m [%s]<%d>[lwk][-------]\033[0;39m\n",__func__,__LINE__);
                if(!m_stop)
                {
                    if(!m_btrack)
                    {
                        if(!m_break && (m_s32LastWatchCuris != -1))
                        {
                            DOMEDEBUG(DBG_LEVE_INFO, "breakWatchMode !!");
                            std::lock_guard<std::mutex> lk(mutlock); // cvlock
                            m_break = true;
                            cvlock.notify_one();
                        }
                        else if(m_break && (m_s32LastWatchCuris != -1))
                        {
                            m_waitcnt = m_stDomeWatchModeStatus.u8WatchModetime;
                        }
                    }
                }
            }

            void cancelbreakWatchActMode()
            {DEBUG("\033[1;33m [%s]<%d>[lwk][-------]\033[0;39m\n",__func__,__LINE__);
                if(!m_stop)
                {
                    if(!m_bcancle)
                    {DEBUG("\e[1;35m [%s]<%d>[lwk][-------]\033[0m\n",__func__,__LINE__);
                        DOMEDEBUG(DBG_LEVE_INFO, "cancelbreakWatchMode !!");
                        m_bcancle = true;
                    }
                }
            }

            void continuebreakWatchMode()
            {DEBUG("\e[1;35m [%s]<%d>[lwk][-------]\033[0m\n",__func__,__LINE__);
                if(!m_stop)
                {
                    if(!m_btrack)
                    {
                        if(!m_bcontinue && (m_s32LastWatchCuris != -1))
                        {DEBUG("\e[1;35m [%s]<%d>[lwk][-------]\033[0m\n",__func__,__LINE__);
                            DOMEDEBUG(DBG_LEVE_INFO, "continueWatchMode !!");
                            m_bwait = false; 
                            std::lock_guard<std::mutex> lk(mutlock); // cvlock
                            m_bcontinue = true;
                            cvlock.notify_one();
                        }
                    }
                }
            }

            void noWaitBreakWatchMode()
            {
                if(!m_break && (m_s32LastWatchCuris != -1))
                {
                    DOMEDEBUG(DBG_LEVE_INFO, "breakWatchMode !!");
                    std::lock_guard<std::mutex> lk(mutlock); // cvlock
                    m_break = true;
                    m_bwait = false;
                    cvlock.notify_one();
                }
            }

            void WatchmodeHandleProcessTask()
            {
                if(m_stop)
                {DEBUG("\033[1;33m [%s]<%d>[lwk][-------]\033[0;39m\n",__func__,__LINE__);
                    return;
                }


                rs_memset_s(&m_stDomeWatchModeStatus, sizeof(DomeWatchModeStatus_T), 0, sizeof(DomeWatchModeStatus_T));
                m_stDomeWatchModeStatus.u8Trace_Interval = 20;
                m_funcGetWatchStatusAction(m_stDomeWatchModeStatus);
                if(m_stDomeWatchModeStatus.restLastWatchCuris)
                {
                    DOMEDEBUG(DBG_LEVE_INFO, "restLastWatchCuris !!!");
                    m_s32LastWatchCuris = -1;
                    m_bwait = true;
                    m_bcontinue = false;
                    m_break = false;
                    m_bcancle = false;
                    domeglobal::secsleep_for(1);
                    return;
                }

                if(!m_bcancle)
                {
                    //DEBUG("\033[1;33m [%s]<%d>[lwk][--record--cancle---]\033[0;39m\n",__func__,__LINE__);
                    DEBUG("WatchModeMode:%d,m_s32LastWatchCuris:%d,u32Watch_Mode_Num:%d\n",m_stDomeWatchModeStatus.u8WatchModeMode, m_s32LastWatchCuris, m_stDomeWatchModeStatus.u32Watch_Mode_Num);

                    if(m_stDomeWatchModeStatus.u8WatchModeMode == PTZ_WATCH_DEFAULT_CRUISE)
                    {
                        if(m_s32LastWatchCuris != PTZ_WATCH_DEFAULT_CRUISE)
                        {
                            
                            m_s32LastWatchCuris = PTZ_WATCH_DEFAULT_CRUISE;
                            m_funcPtzctrolAction(DOME_OPERA_PTZCTR_STOP, 0, 0);
                            
                            domeglobal::msleep_for(500);
                            m_funcPtzctrolAction(DOME_OPERA_PTZCTR_AUTOPAN_START, 2, 0);/*default cruise*/
                        }

                    }
                    else if(m_stDomeWatchModeStatus.u8WatchModeMode == PTZ_WATCH_POINT_SET)
                    {
                        if (m_stDomeWatchModeStatus.u32Watch_Mode_Num >=1 && m_stDomeWatchModeStatus.u32Watch_Mode_Num <= 255  && (m_s32LastWatchCuris != PTZ_WATCH_POINT_SET))
                        {
                            m_s32LastWatchCuris = PTZ_WATCH_POINT_SET;
                            m_funcPtzctrolAction(DOME_OPERA_PTZCTR_STOP, 0, 0);
                            
                            domeglobal::msleep_for(500);
                            m_funcPtzctrolAction(DOME_OPERA_PTZCTR_PRESET_GO, m_stDomeWatchModeStatus.u32Watch_Mode_Num, 0);
                        }
                    }
                    else if(m_stDomeWatchModeStatus.u8WatchModeMode == PTZ_WATCH_LINE_SCAN)
                    {
                        if((m_stDomeWatchModeStatus.u32Watch_Mode_Num >= 0) && (m_stDomeWatchModeStatus.u32Watch_Mode_Num <= 2) && (m_s32LastWatchCuris != PTZ_WATCH_LINE_SCAN))
                        {
                            
                            m_s32LastWatchCuris = PTZ_WATCH_LINE_SCAN;
                            m_funcPtzctrolAction(DOME_OPERA_PTZCTR_STOP, 0, 0);
                            
                            domeglobal::msleep_for(500);
                            m_funcPtzctrolAction(DOME_OPERA_PTZCTR_LINE_SCAN_START, m_stDomeWatchModeStatus.u32Watch_Mode_Num, 0);
                        }
                    }
                    else if(m_stDomeWatchModeStatus.u8WatchModeMode == PTZ_WATCH_TOUR)
                    {
                        if((m_stDomeWatchModeStatus.u32Watch_Mode_Num > 0) && (m_stDomeWatchModeStatus.u32Watch_Mode_Num < 5) && (m_s32LastWatchCuris != PTZ_WATCH_TOUR))
                        {
                            
                            m_s32LastWatchCuris = PTZ_WATCH_TOUR;
                            m_funcPtzctrolAction(DOME_OPERA_PTZCTR_STOP, 0, 0);
                            
                            domeglobal::msleep_for(500);
                            m_funcPtzctrolAction(DOME_OPERA_PTZCTR_TOUR_START, m_stDomeWatchModeStatus.u32Watch_Mode_Num, m_stDomeWatchModeStatus.u8Trace_Interval);//tour
                        }

                    }
                    else if(m_stDomeWatchModeStatus.u8WatchModeMode == PTZ_WATCH_PATTERN_SCAN)
                    {
                        if((m_stDomeWatchModeStatus.u32Watch_Mode_Num > 0) && (m_stDomeWatchModeStatus.u32Watch_Mode_Num < 5) && (m_s32LastWatchCuris != PTZ_WATCH_PATTERN_SCAN) )
                        {
                            
                            m_s32LastWatchCuris = PTZ_WATCH_PATTERN_SCAN;
                            m_funcPtzctrolAction(DOME_OPERA_PTZCTR_STOP, 0, 0);
                            
                            domeglobal::msleep_for(500);
                            m_funcPtzctrolAction(DOME_OPERA_PTZCTR_PATTERN_START, m_stDomeWatchModeStatus.u32Watch_Mode_Num, 0);
                        }
                    }
                    else
                    {DEBUG("\033[1;33m [%s]<%d>[lwk][---m_stDomeWatchModeStatus.u8WatchModeMode=%d---err-]\033[0;39m\n",__func__,__LINE__,m_stDomeWatchModeStatus.u8WatchModeMode);
                        m_s32LastWatchCuris = -1;
                        m_funcPtzctrolAction(DOME_OPERA_PTZCTR_STOP, 0, 0);
                    }
                }

DEBUG("\033[1;33m [%s]<%d>[lwk][---m_bcancle=%d----]\033[0;39m\n",__func__,__LINE__,m_bcancle);
                m_bcancle = false;

                DOMEDEBUG(DBG_LEVE_INFO, "startWaitWatchMode !!");
                std::unique_lock<std::mutex> lk(mutlock); // cvlock
                cvlock.wait(lk, [this](){
                    return (m_break || m_bcontinue);
                });


                if(m_break)
                {DEBUG("\033[1;33m [%s]<%d>[lwk][-------]\033[0;39m\n",__func__,__LINE__);
                    m_funcGetWatchStatusAction(m_stDomeWatchModeStatus);
                    DOMEDEBUG(DBG_LEVE_INFO, "WatchModetime:%d", m_stDomeWatchModeStatus.u8WatchModetime);
                    if(m_bwait && !m_stDomeWatchModeStatus.restLastWatchCuris)
                    {
                        if(m_stDomeWatchModeStatus.u8WatchModetime > 0)
                        {
                            m_waitcnt = m_stDomeWatchModeStatus.u8WatchModetime;
                            do
                            {
                                if(!m_bwait)
                                {
                                    
                    				DEBUG("\033[1;33m [%s]<%d>[lwk][-------]\033[0;39m\n",__func__,__LINE__);
                                    break;
                                }
                                domeglobal::secsleep_for(1);
                            } while (m_waitcnt--);
                            m_waitcnt = 0;                         
                        }
                    }
                    m_s32LastWatchCuris = -1;
                    m_break = false;
                }
                else if(m_bcontinue)
                {
DEBUG("\033[1;33m [%s]<%d>[lwk][-------]\033[0;39m\n",__func__,__LINE__);
                    m_bcontinue = false;
                    m_s32LastWatchCuris = -1;
                }
                m_bwait = true;
                DOMEDEBUG(DBG_LEVE_INFO, "endWaitWatchMode !!");

                //m_funcClearWatchBreakFgAction(m_s32LastWatchCuris, m_stDomeWatchModeStatus.u8WatchModetime);
            }
        };
    }

    namespace detail
    {
        void DomeComFunc::InitWatchModeHandle(  const std::function<void(DomeWatchModeStatus_T&)>&          _funcGetWatchStatusAction,
                                                const std::function<void(DOME_OPERA_CTRL_CMD_E,int,int)>&   _funcPtzctrolAction,
                                                const std::function<void(int&, unsigned char)>&             _funcClearWatchBreakFgAction)
        {
            if(!m_ptrWatchModeHandle)
            {
                m_ptrWatchModeHandle = make_shared<watchmodeHandle>(_funcGetWatchStatusAction, _funcPtzctrolAction, _funcClearWatchBreakFgAction);
                DomeThreadPool::Instance()->Access().pushThread<DomeCricThread>(m_ptrWatchModeHandle.get());
            }
        }

        void DomeComFunc::BreakWatchMode()
        {DEBUG("\e[1;35m [%s]<%d>[lwk][-------]\033[0m\n",__func__,__LINE__);
            if(m_ptrWatchModeHandle)
            {DEBUG("\e[1;35m [%s]<%d>[lwk][-------]\033[0m\n",__func__,__LINE__);
                return m_ptrWatchModeHandle->breakWatchMode();
            }
        }

        void DomeComFunc::CloseWatchMode()
        {
            if(m_ptrWatchModeHandle)
            {DEBUG("\e[1;35m [%s]<%d>[lwk][-------]\033[0m\n",__func__,__LINE__);
                m_ptrWatchModeHandle->closeWatchMode();
            }
        }

        void DomeComFunc::CancelbreakWatchMode()
        {DEBUG("\e[1;35m [%s]<%d>[lwk][-------]\033[0m\n",__func__,__LINE__);
            if(m_ptrWatchModeHandle)
            {DEBUG("\e[1;35m [%s]<%d>[lwk][-------]\033[0m\n",__func__,__LINE__);
                return m_ptrWatchModeHandle->cancelbreakWatchActMode();
            }
        }

        void DomeComFunc::ContinuebreakWatchMode()
        {DEBUG("\e[1;35m [%s]<%d>[lwk][-------]\033[0m\n",__func__,__LINE__);
            if(m_ptrWatchModeHandle)
            {DEBUG("\e[1;35m [%s]<%d>[lwk][-------]\033[0m\n",__func__,__LINE__);
                return m_ptrWatchModeHandle->continuebreakWatchMode();
            }
        }

        void DomeComFunc::NoWaitBreakWatchMode()
        {DEBUG("\e[1;35m [%s]<%d>[lwk][-------]\033[0m\n",__func__,__LINE__);
            if(m_ptrWatchModeHandle)
            {DEBUG("\e[1;35m [%s]<%d>[lwk][-------]\033[0m\n",__func__,__LINE__);
                return m_ptrWatchModeHandle->noWaitBreakWatchMode();
            }
        }

        void DomeComFunc::SetTrackWatch(bool _b)
        {
            if(m_ptrWatchModeHandle)
            {
                return m_ptrWatchModeHandle->setTrackWatch(_b);
            }
        }
    }
}
