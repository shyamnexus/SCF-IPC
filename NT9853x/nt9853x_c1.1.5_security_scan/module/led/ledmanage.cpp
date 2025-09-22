#ifdef _SUPPORT_DEVICE_LEDSTATUS_

#include "ledmanage.h"
#include "devhal_impl.h"
#include "timerpool.h"
#include "commonfunc.h"
#include "json_param_manage.h"

LedManage::LedManage()
{
    m_WorkThreadId = -1;
    m_u32LedStatus = STARTING;
    m_u32LedAfterOffStatus = LED_SWITCH_OFF;
    m_bAlarmDeterrenceWork = false;
}

void *LedManage::LedWorkThread(void * pParam)
{
    prctl(PR_SET_NAME, (unsigned long)"LedWorkThread", 0, 0, 0);

    LedManage *pManage = (LedManage *)pParam;
    
    bool bLightState = true;                
    const unsigned int u32SlowTimes = 1000; 
    const unsigned int u32FastTimes = 250;  
    unsigned int u32IntervalTime = 0;
    unsigned int u32TimeCount = 0;
    unsigned int u32LastLedStatus = pManage->m_u32LedStatus;   
    CDEBUG(DBG_COLOR_RED, "stop failed");
    while(1)
    {
        u32IntervalTime = u32SlowTimes;

        if(pManage->m_bAlarmDeterrenceWork == false)
        {
            switch(pIpcJParmManage().getFuncSwitch()->LedStatuMode)
            {
                case 1: 
                {
                    switch(pManage->m_u32LedStatus)
                    {
                        case STARTING:
                        {
							IPC_HAL_GPIO_SetBit(7, 9, 0);
                            
							IPC_HAL_GPIO_SetBit(5, 10, 1);
                        }
                            break;
                        case AP_MODE:
                        {
                            IPC_HAL_GPIO_SetBit(7, 9, 0);
                            
                            
                            if(bLightState)
                            {
                                IPC_HAL_GPIO_SetBit(5, 10, 1);
                            }
                            else
                            {
                                IPC_HAL_GPIO_SetBit(5, 10, 0);
                            }

                            bLightState = !bLightState;
                        }
                            break;
                        case WIFI_CONNECTING:
                        {
                            IPC_HAL_GPIO_SetBit(5, 10, 0);
                            
                            
                            if(bLightState)
                            {
                                IPC_HAL_GPIO_SetBit(7, 9, 1);
                            }
                            else
                            {
                                IPC_HAL_GPIO_SetBit(7, 9, 0);
                            }

                            u32IntervalTime = u32FastTimes;
                            bLightState = !bLightState;
                        }
                            break;
                        case WIFI_CONNECTED:
                        {
                            IPC_HAL_GPIO_SetBit(5, 10, 0);
                            
                            
                            IPC_HAL_GPIO_SetBit(7, 9, 1);
                            
                            
							const IpcSysJsonPara::LedStatusParam_t* pstLedParam = NULL;
							GetStructPtrM(pstLedParam, IpcSysJsonPara::LedStatusParam_t, IpcSysJsonPara::TYPE_LEDSTATUS);
                            if((pstLedParam->LedStatusSwitch == 0) && (u32TimeCount++ >= 4))
                            {
                                u32TimeCount = 0;
                                pManage->SetStatus(LED_SWITCH_OFF);
                            }
                        }
                            break;
                        case PREVIEW_OR_PLAYBACK:
                        {
                            
							const IpcSysJsonPara::LedStatusParam_t* pstLedParam = NULL;
							GetStructPtrM(pstLedParam, IpcSysJsonPara::LedStatusParam_t, IpcSysJsonPara::TYPE_LEDSTATUS);
							
                            if(pstLedParam->LedStatusSwitch)
                            {
                                IPC_HAL_GPIO_SetBit(5, 10, 0);
                                
                                if(bLightState)
                                {
                                    IPC_HAL_GPIO_SetBit(7, 9, 1);
                                }
                                else
                                {
                                    IPC_HAL_GPIO_SetBit(7, 9, 0);
                                }

                                bLightState = !bLightState;
                            }
                        }
                            break;
                        case NO_PREVIEW_AND_PLAYBACK:
                        {
                            
							const IpcSysJsonPara::LedStatusParam_t* pstLedParam = NULL;
							GetStructPtrM(pstLedParam, IpcSysJsonPara::LedStatusParam_t, IpcSysJsonPara::TYPE_LEDSTATUS);
                            if(pstLedParam->LedStatusSwitch)
                            {
                                IPC_HAL_GPIO_SetBit(5, 10, 0);
                                IPC_HAL_GPIO_SetBit(7, 9, 1);
                            }
                        }
                            break;
                        case CONNECT_BREAK:
                        {
                            
                            if(bLightState)
                            {
                                IPC_HAL_GPIO_SetBit(5, 10, 1);
                                IPC_HAL_GPIO_SetBit(7, 9, 0);
                            }
                            else
                            {
                                IPC_HAL_GPIO_SetBit(5, 10, 0);
                                IPC_HAL_GPIO_SetBit(7, 9, 1);
                            }

                            u32IntervalTime = u32FastTimes;
                            bLightState = !bLightState;
                        }
                            break;
                        case UPGRADING:
                        {
                            
							const IpcSysJsonPara::LedStatusParam_t* pstLedParam = NULL;
							GetStructPtrM(pstLedParam, IpcSysJsonPara::LedStatusParam_t, IpcSysJsonPara::TYPE_LEDSTATUS);
							
                            if(pstLedParam->LedStatusSwitch)
                            {
                                IPC_HAL_GPIO_SetBit(5, 10, 1);
                                IPC_HAL_GPIO_SetBit(7, 9, 1);
                            }
                        }
                            break;
                        case LED_SWITCH_OFF:
                        {
                            
                            IPC_HAL_GPIO_SetBit(5, 10, 0);
                            IPC_HAL_GPIO_SetBit(7, 9, 0);
                        }
                            break;
                    }
                }
                    break;
                case 2: 
                {
                    switch(pManage->m_u32LedStatus)
                    {
                        case STARTING:
                        {
                            IPC_HAL_GPIO_SetBit(7, 9, 0);
                            
                            
                            IPC_HAL_GPIO_SetBit(5, 10, 1);
                        }
                            break;
                        case AP_MODE:
                        {
                            IPC_HAL_GPIO_SetBit(7, 9, 0);
                            
                            
                            if(bLightState)
                            {
                                IPC_HAL_GPIO_SetBit(5, 10, 1);
                            }
                            else
                            {
                                IPC_HAL_GPIO_SetBit(5, 10, 0);
                            }

                            bLightState = !bLightState;
                        }
                            break;
                        case WIFI_CONNECTING:
                        {
                            IPC_HAL_GPIO_SetBit(5, 10, 0);
                            
                            
                            if(bLightState)
                            {
                                IPC_HAL_GPIO_SetBit(7, 9, 1);
                            }
                            else
                            {
                                IPC_HAL_GPIO_SetBit(7, 9, 0);
                            }

                            u32IntervalTime = u32FastTimes;
                            bLightState = !bLightState;
                        }
                            break;
                        case WIFI_CONNECTED:
                        {
                            IPC_HAL_GPIO_SetBit(5, 10, 0);
                            
                            
                            IPC_HAL_GPIO_SetBit(7, 9, 1);
                            
                            
                            if(u32TimeCount++ >= 4)
                            {
                                u32TimeCount = 0;
                                pManage->SetStatus(DETERRENCE_MODE);
                            }
                        }
                            break;
                        case DETERRENCE_MODE:
                        {
                            
                            IPC_HAL_GPIO_SetBit(5, 10, 0);
                            IPC_HAL_GPIO_SetBit(7, 9, 0);
                        }
                            break;
                        case CONNECT_BREAK:
                        {
                            IPC_HAL_GPIO_SetBit(7, 9, 0);
                            
                            
                            if(bLightState)
                            {
                                IPC_HAL_GPIO_SetBit(5, 10, 1);
                            }
                            else
                            {
                                IPC_HAL_GPIO_SetBit(5, 10, 0);
                            }

                            u32IntervalTime = u32FastTimes;
                            bLightState = !bLightState;
                        }
                            break;
                    }
                }
                    break;
                #if 0 
                case 3: 
                {
                    
                    if((u32LastLedStatus != pManage->m_u32LedStatus) && (u32LastLedStatus == AP_MODE))
                    {
                        ipccommon::devhal::led::close(ipccommon::devhal::led::IDLINL_IR_PWM);
                    }

                    switch(pManage->m_u32LedStatus)
                    {
                        case AP_MODE:
                        {
                            
                            if(bLightState)
                            {
                                ipccommon::devhal::led::open(ipccommon::devhal::led::IDLINL_IR_PWM, 100);
                            }
                            else
                            {
                                ipccommon::devhal::led::close(ipccommon::devhal::led::IDLINL_IR_PWM);
                            }

                            bLightState = !bLightState;
                        }
                            break;
                        case WIFI_CONNECTED:
                        {
                            pManage->SetStatus(DETERRENCE_MODE);
                        }
                            break;
                    }
                }
                    break;
                case 4: 
                {
                    switch(pManage->m_u32LedStatus)
                    {
                        case STARTING:
                        {
                            ipccommon::devhal::led::close(ipccommon::devhal::led::IDLIL_BLUE);
                            ipccommon::devhal::led::close(ipccommon::devhal::led::IDLIL_GREEN);
                            
                            
                            ipccommon::devhal::led::open(ipccommon::devhal::led::IDLIL_RED);
                        }
                            break;
                        case AP_MODE:
                        {
                            ipccommon::devhal::led::close(ipccommon::devhal::led::IDLIL_BLUE);
                            ipccommon::devhal::led::close(ipccommon::devhal::led::IDLIL_GREEN);
                            
                            
                            if(bLightState)
                            {
                                ipccommon::devhal::led::open(ipccommon::devhal::led::IDLIL_RED);
                            }
                            else
                            {
                                ipccommon::devhal::led::close(ipccommon::devhal::led::IDLIL_RED);
                            }

                            bLightState = !bLightState;
                        }
                            break;
                        case WIFI_CONNECTING:
                        {
                            ipccommon::devhal::led::close(ipccommon::devhal::led::IDLIL_RED);
                            ipccommon::devhal::led::close(ipccommon::devhal::led::IDLIL_GREEN);
                            
                            
                            if(bLightState)
                            {
                                ipccommon::devhal::led::open(ipccommon::devhal::led::IDLIL_BLUE);
                            }
                            else
                            {
                                ipccommon::devhal::led::close(ipccommon::devhal::led::IDLIL_BLUE);
                            }

                            u32IntervalTime = u32FastTimes;
                            bLightState = !bLightState;
                        }
                            break;
                        case WIFI_CONNECTED:
                        {
                            ipccommon::devhal::led::close(ipccommon::devhal::led::IDLIL_RED);
                            ipccommon::devhal::led::close(ipccommon::devhal::led::IDLIL_GREEN);
                            
                            
                            ipccommon::devhal::led::open(ipccommon::devhal::led::IDLIL_BLUE);
                            
                            
							const IpcSysJsonPara::LedStatusParam_t* pstLedParam = NULL;
							GetStructPtrM(pstLedParam, IpcSysJsonPara::LedStatusParam_t, IpcSysJsonPara::TYPE_LEDSTATUS);
							
                            if((pstLedParam->LedStatusSwitch == 0) && (u32TimeCount++ >= 4))
                            {
                                u32TimeCount = 0;
                                pManage->SetStatus(LED_SWITCH_OFF);
                            }
                        }
                            break;
                        case PREVIEW_OR_PLAYBACK:
                        {
                            
							const IpcSysJsonPara::LedStatusParam_t* pstLedParam = NULL;
							GetStructPtrM(pstLedParam, IpcSysJsonPara::LedStatusParam_t, IpcSysJsonPara::TYPE_LEDSTATUS);
                            if(pstLedParam->LedStatusSwitch)
                            {
                                ipccommon::devhal::led::close(ipccommon::devhal::led::IDLIL_RED);
                                ipccommon::devhal::led::close(ipccommon::devhal::led::IDLIL_GREEN);
                                
                                if(bLightState)
                                {
                                    ipccommon::devhal::led::open(ipccommon::devhal::led::IDLIL_BLUE);
                                }
                                else
                                {
                                    ipccommon::devhal::led::close(ipccommon::devhal::led::IDLIL_BLUE);
                                }

                                bLightState = !bLightState;
                            }
                        }
                            break;
                        case NO_PREVIEW_AND_PLAYBACK:
                        {
                            
							const IpcSysJsonPara::LedStatusParam_t* pstLedParam = NULL;
							GetStructPtrM(pstLedParam, IpcSysJsonPara::LedStatusParam_t, IpcSysJsonPara::TYPE_LEDSTATUS);
                            if(pstLedParam->LedStatusSwitch)
                            {
                                ipccommon::devhal::led::close(ipccommon::devhal::led::IDLIL_RED);
                                ipccommon::devhal::led::close(ipccommon::devhal::led::IDLIL_GREEN);
                                ipccommon::devhal::led::open(ipccommon::devhal::led::IDLIL_BLUE);
                            }
                        }
                            break;
                        case CONNECT_BREAK:
                        {
                            ipccommon::devhal::led::close(ipccommon::devhal::led::IDLIL_GREEN);
                            
                            
                            if(bLightState)
                            {
                                ipccommon::devhal::led::open(ipccommon::devhal::led::IDLIL_RED);
                                ipccommon::devhal::led::close(ipccommon::devhal::led::IDLIL_BLUE);
                            }
                            else
                            {
                                ipccommon::devhal::led::close(ipccommon::devhal::led::IDLIL_RED);
                                ipccommon::devhal::led::open(ipccommon::devhal::led::IDLIL_BLUE);
                            }

                            u32IntervalTime = u32FastTimes;
                            bLightState = !bLightState;
                        }
                            break;
                        case UPGRADING:
                        {
                            ipccommon::devhal::led::close(ipccommon::devhal::led::IDLIL_GREEN);
                            
                            
							const IpcSysJsonPara::LedStatusParam_t* pstLedParam = NULL;
							GetStructPtrM(pstLedParam, IpcSysJsonPara::LedStatusParam_t, IpcSysJsonPara::TYPE_LEDSTATUS);
                            if(pstLedParam->LedStatusSwitch)
                            {
                                ipccommon::devhal::led::open(ipccommon::devhal::led::IDLIL_RED);
                                ipccommon::devhal::led::open(ipccommon::devhal::led::IDLIL_BLUE);
                            }
                        }
                            break;
                        case LED_SWITCH_OFF:
                        {
                            
                            ipccommon::devhal::led::close(ipccommon::devhal::led::IDLIL_RED);
                            ipccommon::devhal::led::close(ipccommon::devhal::led::IDLIL_BLUE);
                            ipccommon::devhal::led::close(ipccommon::devhal::led::IDLIL_GREEN);
                        }
                            break;
                    }
                }
                    break;
                #endif
            }
        }

        ho::thread::sleep(u32IntervalTime);
        u32LastLedStatus = pManage->m_u32LedStatus;
    }

    return NULL;
}

bool LedManage::InitLedManage()
{
    if(0 == pIpcJParmManage().getFuncSwitch()->LedStatuMode)
    {
        CDEBUG(DBG_COLOR_RED, "Device not support");
        return false;
    }

    m_WorkThreadId = CreateDetachedThread(LedWorkThread, this);
	if(m_WorkThreadId < 0)
	{
        CDEBUG(DBG_COLOR_RED, "Create LedWorkThread failed");
        return false;
	}

	DEBUG("Ok");
    return true;
}

void LedManage::SetStatus(unsigned int u32Status)
{
    if(m_u32LedStatus != u32Status)
    {
        if((m_u32LedStatus == LED_SWITCH_OFF) && (u32Status != LED_SWITCH_OFF_TO_ON))
        {
            
            m_u32LedAfterOffStatus = u32Status;
        }
        else if((m_u32LedStatus != LED_SWITCH_OFF) && (u32Status == LED_SWITCH_OFF))
        {
            
            m_u32LedAfterOffStatus = m_u32LedStatus;
        }
        else if(m_u32LedStatus == UPGRADING)
        {
            
            CDEBUG(DBG_COLOR_RED, "Led Status can not change %d -> %d", m_u32LedStatus, u32Status);
            return;
        }
        
        
        switch(u32Status)
        {
            case STARTING:
            case AP_MODE:
            case WIFI_CONNECTING:
                break;      
            
            case WIFI_CONNECTED:
            case CONNECT_BREAK:
            case UPGRADING:
            {
                
                if(m_u32LedStatus == LED_SWITCH_OFF)
                {
                    CDEBUG(DBG_COLOR_RED, "Led Status can not change %d -> %d", m_u32LedStatus, u32Status);
                    return;
                }
            }
                break;
            case LED_SWITCH_OFF_TO_ON:
            {
                if(m_u32LedStatus == LED_SWITCH_OFF)
                {
                    
                    m_u32LedStatus = LED_SWITCH_OFF_TO_ON;
                    SetStatus(m_u32LedAfterOffStatus);
                    m_u32LedAfterOffStatus = LED_SWITCH_OFF;
                    return;
                }
            }
                break;
            case PREVIEW_OR_PLAYBACK:
            case NO_PREVIEW_AND_PLAYBACK:
            {
                
                if((m_u32LedStatus == LED_SWITCH_OFF) || (m_u32LedStatus == CONNECT_BREAK))
                {
                    CDEBUG(DBG_COLOR_RED, "Led Status can not change %d -> %d", m_u32LedStatus, u32Status);
                    return;
                }
            }
                break;
        }

        CDEBUG(DBG_COLOR_YELLOW, "Led Status %d --> %d", m_u32LedStatus, u32Status);
        m_u32LedStatus = u32Status;
    }
}

void LedManage::SetAlarmDeterrenceStatus(bool bWork)
{
    if((pIpcJParmManage().getFuncSwitch()->LedStatuMode == 2) || \
        (pIpcJParmManage().getFuncSwitch()->LedStatuMode == 3))
    {
        m_bAlarmDeterrenceWork = bWork;
        CDEBUG(DBG_COLOR_YELLOW, "bWork = %d", bWork);
    }
}
#endif

