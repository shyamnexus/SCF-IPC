#include "dome_comfunc.h"
#include "irled.h"
#include "fan.h"
#include "dome_manage.h"
#include "dome_ptzctrl.h"

namespace dome
{
    namespace detail
    {
 /*
    permanentHandle
 */
        struct DomeComFunc::permanentHandle : public DomeThreadTask, public std::enable_shared_from_this<DomeComFunc::permanentHandle>
        {
            int                          m_s32Cunt{};
            int                          m_s32FanCunt{};
            int                          m_s32PosCunt{};
            const bool                   m_bsupportFan;
            bool                         m_isFanAct{};
            bool                         m_isRebootAct{};
            bool                         m_isRecordAct{};
            std::function<void(void)>    m_funcrecoverAction{};
            //std::unique_ptr<DomeThread>  m_ThisModeDomeThread;
            permanentHandle(const std::function<void(void)>& _funcrecoverAction, bool _bsupportFan):DomeThreadTask("dome_PermanentHandleProcessTask"),m_s32Cunt(0),m_s32FanCunt(0),m_bsupportFan(_bsupportFan),
            m_isFanAct(false),m_isRebootAct(true),m_isRecordAct(false),
            m_funcrecoverAction(_funcrecoverAction)
            {
                // m_ThisModeDomeThread = std::make_unique<DomeThread>(std::bind(&permanentHandle::PermanentHandleProcessTask, this),
                //                                                     std::string("dome_PermanentHandleProcessTask"));
                // m_ThisModeDomeThread->startModeHandle();
            }

            ~permanentHandle() noexcept
            {
                // if(m_ThisModeDomeThread)
                // {
                //     m_ThisModeDomeThread->stopModeHandle();
                //     m_ThisModeDomeThread = nullptr;
                // }
            }

            permanentHandle(const permanentHandle&) = delete;
            permanentHandle& operator=(const permanentHandle&) = delete;

            std::shared_ptr<DomeComFunc::permanentHandle> GetThisSharedObject(){return shared_from_this();}

            void runTask() override
            {
                PermanentHandleProcessTask();
            }

            void PermanentHandleProcessTask()
            {
                //const IpcSysJsonPara::CameraParam_t* pstCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
                const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
				GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
                static int s32HeartCunt = 0;

                if(!m_isRecordAct)
                {
                    if(m_bsupportFan)
                    {
                        defogfan::Instance()->Open();
                    }
                    m_funcrecoverAction();
                    m_isRecordAct = true;
                }

                if(m_bsupportFan)
                {
                    constexpr int sec = 1*60*60;
                    if(m_s32Cunt >= sec)
                    {
                        if(m_isRebootAct)
                        {
                            defogfan::Instance()->Close();
                            m_isRebootAct = false;
                        }
                        else
                        {
                            defogfan::Instance()->Open();
                            m_isFanAct = true;
                        }
                        m_s32Cunt = 0;
                    }


                    if(m_isFanAct)
                    {
                        if(m_s32FanCunt >= 10 * 60)
                        {
                            defogfan::Instance()->Close();
                            m_isFanAct = false;
                            m_s32FanCunt = 0;
                        }
                        m_s32FanCunt++;
                    }
                    m_s32Cunt++;
                }

                if(!domemanage::Instance()->getSwitch().bSupportMCU)
                {
                    m_s32PosCunt++;
                    if(m_s32PosCunt >= 10 * 60) 
                    {
                        int panPos(0),tiltPos(0);
                        domemanage::Instance()->ptz_GetPosVal2Mem(panPos, tiltPos);
                        domemanage::Instance()->ptz_SetPosVal2Parm(panPos, tiltPos);
                        m_s32PosCunt = 0;
                    }
                }

                if(domemanage::Instance()->getSwitch().bSupportMCU && s32HeartCunt == 30)
                {
                    
                    if(!debugTest::Instance()->getDebugHeartbeatStop())
                    {
                        DOMEDEBUG(DBG_LEVE_INFO, "Heartbeat sending to MCU !!!");
                        ptzctrl::Instance()->ptzControl(DOME_OPERA_MCU_HEARTBEAT_SEMD);
                    }
                    else
                    {
                        DOMEDEBUG(DBG_LEVE_ERR, "debug Mode not sending Heartbeat  to MCU !!!");
                    }
                    s32HeartCunt = 0;
                }

                if(!MainThread::Instance()->GetMTStatus())
                {
                    if(0 == pstCamera->IRCutMode)
					{
                        irledctr::Instance()->irLedStatusSetControl(DPME_IRLED_CTRL_E::DOME_IRLED_AUTO);
					}
					else if(1 == pstCamera->IRCutMode)
					{
                        irledctr::Instance()->irLedStatusSetControl(DPME_IRLED_CTRL_E::DOME_IRLED_OFF);
					}
					else if(2 == pstCamera->IRCutMode)
					{
                        irledctr::Instance()->irLedStatusSetControl(DPME_IRLED_CTRL_E::DOME_IRLED_ON);
					}
                }

                domeglobal::secsleep_for(1);
                s32HeartCunt++;
                DOMEDEBUG(DBG_LEVE_INFO, "Domemanage:i am alive!!!");
                return;
            }
        };
    }

    namespace detail
    {
        void DomeComFunc::InitPermanentHandle(const std::function<void(void)>& _funcrecoverAction, bool _bsupportFan)
        {
            m_ptrPermanentHandle = make_shared<permanentHandle>(_funcrecoverAction, _bsupportFan);
            DomeThreadPool::Instance()->Access().pushThread<DomeCricThread>(m_ptrPermanentHandle.get());
        }
    }
    // time is god
}