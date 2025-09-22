#include "ircutmanage.h"
#include "led.h"
#include "photoresistor.h"
#include "ircut.h"
#include "json_param_manage.h"
#include "sdkcp_api.h"
#include "operationfocus.h"
#include "systimemanage.h"
#include "lightsiren_manager.h"
#include <sys/prctl.h>
 void IrCutManage::IrCutCtrlCb(unsigned char u8Chn, SdkCp::IrCutState_E eState)
{
    CDEBUG(DBG_COLOR_PURPLE, "[CH%d] eState = %d", u8Chn + 1, eState);

    if (eState == SdkCp::IR_DAY_STATE_E)
        IrCut::Instance()->SetToDay(u8Chn);
    else if (eState == SdkCp::IR_NIGHT_STATE_E)
        IrCut::Instance()->SetToNight(u8Chn);

    m_eCurIrCutState[u8Chn] = eState;
}
 void IrCutManage::LightCtrlCb(unsigned char u8Chn, SdkCp::LightType_E eType, unsigned char u8Value)
{
    //CDEBUG(DBG_COLOR_BLUE, "[CH%d] eType = %d, u8Value = %d", u8Chn + 1, eType, u8Value);

    m_ParamLock[u8Chn].lock();

    if (m_stCurParam[u8Chn].ImageSetting == 0)
    {
        
        if (m_stCurParam[u8Chn].WhiteLight == 0)
        {
            if ((eType == SdkCp::NEAR_SUPPLY_LIGHT_E) && m_bSupportPwmSupplyLight[0] &&
                (m_u8CurSupplyLightValue[u8Chn][0] != u8Value))
            {
                m_u8CurSupplyLightCtrl[u8Chn][0] = u8Value ? 1 : 0;
                m_u8CurSupplyLightValue[u8Chn][0] = u8Value;
                VisibleLight::Instance()->CtrlNear(u8Chn, m_u8CurSupplyLightValue[u8Chn][0]);
            }
            else if ((eType == SdkCp::FAR_SUPPLY_LIGHT_E) && m_bSupportPwmSupplyLight[1] &&
                     (m_u8CurSupplyLightValue[u8Chn][1] != u8Value))
            {
                m_u8CurSupplyLightCtrl[u8Chn][1] = u8Value ? 1 : 0;
                m_u8CurSupplyLightValue[u8Chn][1] = u8Value;
                VisibleLight::Instance()->CtrlFar(u8Chn, m_u8CurSupplyLightValue[u8Chn][1]);
            }
        }
        else if (m_stCurParam[u8Chn].WhiteLight == 1)
        {
            const IpcSysJsonPara::PreviewCtrl_t *pstPreviewCtrl = NULL;
            GetStructPtrM(pstPreviewCtrl, IpcSysJsonPara::PreviewCtrl_t, IpcSysJsonPara::TYPE_PREVIEW_CTRL);

            if ((eType == SdkCp::NEAR_SUPPLY_LIGHT_E) && m_bSupportPwmSupplyLight[0] &&
                (m_u8CurSupplyLightValue[u8Chn][0] != (u8Value ? pstPreviewCtrl[u8Chn].SupplementLightValue : 0)))
            {
                m_u8CurSupplyLightCtrl[u8Chn][0] = u8Value ? 1 : 0;
                m_u8CurSupplyLightValue[u8Chn][0] = u8Value ? pstPreviewCtrl[u8Chn].SupplementLightValue : 0;
                VisibleLight::Instance()->CtrlNear(u8Chn, u8Value ? pstPreviewCtrl[u8Chn].SupplementLightValue : 0);
            }
            else if ((eType == SdkCp::FAR_SUPPLY_LIGHT_E) && m_bSupportPwmSupplyLight[1] &&
                     (m_u8CurSupplyLightValue[u8Chn][1] != (u8Value ? pstPreviewCtrl[u8Chn].SupplementLightValue2 : 0)))
            {
                m_u8CurSupplyLightCtrl[u8Chn][1] = u8Value ? 1 : 0;
                m_u8CurSupplyLightValue[u8Chn][1] = u8Value ? pstPreviewCtrl[u8Chn].SupplementLightValue2 : 0;
                VisibleLight::Instance()->CtrlFar(u8Chn, u8Value ? pstPreviewCtrl[u8Chn].SupplementLightValue2 : 0);
            }
        }
    }
    else if ((m_stCurParam[u8Chn].ImageSetting == 1) ||
             (m_stCurParam[u8Chn].ImageSetting == 3))
    {
        
        if (m_stCurParam[u8Chn].LEDEnable == 2)
        {
            if ((eType == SdkCp::NEAR_IR_LIGHT_E) && m_bSupportIrLight[0] &&
                (m_u8CurIrLightValue[u8Chn][0] != u8Value))
            {
                m_u8CurIrLightValue[u8Chn][0] = u8Value;
                IrLight::Instance()->CtrlNear(u8Chn, m_u8CurIrLightValue[u8Chn][0]);
            }
            else if ((eType == SdkCp::FAR_IR_LIGHT_E) && m_bSupportIrLight[1] &&
                     (m_u8CurIrLightValue[u8Chn][1] != u8Value))
            {
                m_u8CurIrLightValue[u8Chn][1] = u8Value;
                IrLight::Instance()->CtrlFar(u8Chn, m_u8CurIrLightValue[u8Chn][1]);
            }
        }
        else if (m_stCurParam[u8Chn].LEDEnable == 5)
        {
            if ((eType == SdkCp::NEAR_IR_LIGHT_E) && m_bSupportIrLight[0] &&
                (m_u8CurIrLightValue[u8Chn][0] != (u8Value ? m_stCurParam[u8Chn].IRLEDStrength : 0)))
            {
                m_u8CurIrLightValue[u8Chn][0] = u8Value ? m_stCurParam[u8Chn].IRLEDStrength : 0;
                IrLight::Instance()->CtrlNear(u8Chn, m_u8CurIrLightValue[u8Chn][0]);
            }
            else if ((eType == SdkCp::FAR_IR_LIGHT_E) && m_bSupportIrLight[1] &&
                     (m_u8CurIrLightValue[u8Chn][1] != (u8Value ? m_stCurParam[u8Chn].IRLEDStrengthEx : 0)))
            {
                m_u8CurIrLightValue[u8Chn][1] = u8Value ? m_stCurParam[u8Chn].IRLEDStrengthEx : 0;
                IrLight::Instance()->CtrlFar(u8Chn, m_u8CurIrLightValue[u8Chn][1]);
            }
        }
    }

    m_ParamLock[u8Chn].unlock();
}



void IrCutManage::SupplyLightScheduleThread(unsigned char u8Chn)
{
    std::string sThreadName = "CH" + std::to_string(u8Chn + 1) + "_SupplyLightScheduleThread";
    prctl(PR_SET_NAME, (unsigned long)sThreadName.c_str(), 0, 0, 0);

    unsigned long long u64LastMsec = 0, u64CurMsec = 0;

    while (m_bSupplyLightScheduleThreadRun[u8Chn])
    {
        u64CurMsec = SysTimeManage::GetClockMonotonicMsec();
        if (u64CurMsec - u64LastMsec < 1000)
        {
            usleep(10000);
            continue;
        }

        
        if (false == m_ParamLock[u8Chn].try_lock())
        {
            usleep(10000);
            continue;
        }

        u64LastMsec = u64CurMsec;

        if ((m_stCurParam[u8Chn].ImageSetting == 0) &&
            (m_stCurParam[u8Chn].WhiteLight == 2))
        {
            if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FLT_NORMAL, u8Chn))
            {
                const IpcSysJsonPara::PreviewCtrl_t *pstPreviewCtrl = NULL;
                GetStructPtrM(pstPreviewCtrl, IpcSysJsonPara::PreviewCtrl_t, IpcSysJsonPara::TYPE_PREVIEW_CTRL);

                
                if (m_bSupportPwmSupplyLight[0] &&
                    (m_u8CurSupplyLightValue[u8Chn][0] != pstPreviewCtrl[u8Chn].SupplementLightValue))
                {
                    m_u8CurSupplyLightValue[u8Chn][0] = pstPreviewCtrl[u8Chn].SupplementLightValue;
                    VisibleLight::Instance()->CtrlNear(u8Chn, m_u8CurSupplyLightValue[u8Chn][0]);
                }

                if (m_bSupportPwmSupplyLight[1] &&
                    (m_u8CurSupplyLightValue[u8Chn][1] != pstPreviewCtrl[u8Chn].SupplementLightValue2))
                {
                    m_u8CurSupplyLightValue[u8Chn][1] = pstPreviewCtrl[u8Chn].SupplementLightValue2;
                    VisibleLight::Instance()->CtrlFar(u8Chn, m_u8CurSupplyLightValue[u8Chn][1]);
                }
            }
            else
            {
                
                if (m_bSupportPwmSupplyLight[0] && m_u8CurSupplyLightValue[u8Chn][0])
                {
                    m_u8CurSupplyLightValue[u8Chn][0] = 0;
                    VisibleLight::Instance()->CtrlNear(u8Chn, m_u8CurSupplyLightValue[u8Chn][0]);
                }
                if (m_bSupportPwmSupplyLight[1] && m_u8CurSupplyLightValue[u8Chn][1])
                {
                    m_u8CurSupplyLightValue[u8Chn][1] = 0;
                    VisibleLight::Instance()->CtrlFar(u8Chn, m_u8CurSupplyLightValue[u8Chn][1]);
                }
            }
        }

        m_ParamLock[u8Chn].unlock();
    }
}



void IrCutManage::PhotoresistorThread(unsigned char u8Chn)
{
    std::string sThreadName = "CH" + std::to_string(u8Chn + 1) + "_PhotoresistorThread";
    prctl(PR_SET_NAME, (unsigned long)sThreadName.c_str(), 0, 0, 0);

    SdkCp::IrCutState_E eLastState = m_eCurIrCutState[u8Chn], eCurState = m_eCurIrCutState[u8Chn];
    unsigned long long u64LastMsec = 0, u64CurMsec = 0;
    SdkCp::ImgModeParam_S stParam{};

    while (m_bPhotoresistorThreadRun[u8Chn])
    {
        u64CurMsec = SysTimeManage::GetClockMonotonicMsec();
        if (u64CurMsec - u64LastMsec < 100)
        {
            usleep(10000);
            continue;
        }

        
        if (false == m_ParamLock[u8Chn].try_lock())
        {
            usleep(10000);
            continue;
        }

        u64LastMsec = u64CurMsec;

        if ((m_stCurParam[u8Chn].ImageSetting == 1) && (m_stCurParam[u8Chn].IRCutMode == IRMODE_AUTO))
        {
            eCurState = Photoresistor::Instance()->CheckValue() ? SdkCp::IR_DAY_STATE_E : SdkCp::IR_NIGHT_STATE_E;

            if (eCurState != eLastState)
            {
                stParam.eImgMode = (eCurState == SdkCp::IR_DAY_STATE_E) ? SdkCp::IR_DAY_MODE_E : SdkCp::IR_NIGHT_MODE_E;
                stParam.u8LightMode = (m_stCurParam[u8Chn].LEDEnable == 2) ? 1 : 0;
                SdkCp::SetParam(u8Chn, SdkCp::IMG_MODE_PARAM_E, &stParam);

                eLastState = eCurState;
            }
        }

        m_ParamLock[u8Chn].unlock();
    }
}



void IrCutManage::IrCutScheduleThread(unsigned char u8Chn)
{
    std::string sThreadName = "CH" + std::to_string(u8Chn + 1) + "_IrCutScheduleThread";
    prctl(PR_SET_NAME, (unsigned long)sThreadName.c_str(), 0, 0, 0);

    SdkCp::IrCutState_E eLastState = m_eCurIrCutState[u8Chn];
    unsigned int u32ScheduleType = pIpcJParmManage().getFuncSwitch()->SupportFullColorMode ? IpcSysJsonPara::JST_IRCUT_MODE : IpcSysJsonPara::JST_IMG_SCH;
    unsigned long long u64LastMsec = 0, u64CurMsec = 0;
    SdkCp::ImgModeParam_S stParam{};

    while (m_bIrCutScheduleThreadRun[u8Chn])
    {
        u64CurMsec = SysTimeManage::GetClockMonotonicMsec();
        if (u64CurMsec - u64LastMsec < 1000)
        {
            usleep(10000);
            continue;
        }

        
        if (false == m_ParamLock[u8Chn].try_lock())
        {
            usleep(10000);
            continue;
        }

        u64LastMsec = u64CurMsec;

        if ((m_stCurParam[u8Chn].ImageSetting == 1) &&
            (m_stCurParam[u8Chn].IRCutMode == IRMODE_TIMER))
        {
            if (pIpcJParmManage().GetTimeScheduleVaule(u32ScheduleType, u8Chn)) 
            {
                if (eLastState != SdkCp::IR_NIGHT_STATE_E)
                {
                    stParam.eImgMode = SdkCp::IR_NIGHT_MODE_E;
                    stParam.u8LightMode = (m_stCurParam[u8Chn].LEDEnable == 2) ? 1 : 0;

                    SdkCp::SetParam(u8Chn, SdkCp::IMG_MODE_PARAM_E, &stParam);

                    eLastState = SdkCp::IR_NIGHT_STATE_E;
                }
            }
            else 
            {
                if (eLastState != SdkCp::IR_DAY_STATE_E)
                {
                    stParam.eImgMode = SdkCp::IR_DAY_MODE_E;
                    SdkCp::SetParam(u8Chn, SdkCp::IMG_MODE_PARAM_E, &stParam);

                    eLastState = SdkCp::IR_DAY_STATE_E;
                }
            }
        }

        m_ParamLock[u8Chn].unlock();
    }
}
 void IrCutManage::SetParam(unsigned char u8Chn, const IpcSysJsonPara::CameraParam_t *pstParam)
{
    m_ParamLock[u8Chn].lock();

    const IpcSysJsonPara::CameraParam_t *pstCamera = NULL;
    GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
    if (pstParam)
    {
        pstCamera = (const IpcSysJsonPara::CameraParam_t *)pstParam;
    }

    
    if ((pstCamera[u8Chn].ImageSetting == 0) && (pstCamera[u8Chn].WhiteLight == 2))
    {
        m_bSupplyLightScheduleThreadRun[u8Chn] = true;
        if (false == m_SupplyLightScheduleThreadObj[u8Chn].joinable())
        {
            m_SupplyLightScheduleThreadObj[u8Chn] = std::thread(&IrCutManage::SupplyLightScheduleThread, this, u8Chn);
        }
    }
    else
    {
        m_bSupplyLightScheduleThreadRun[u8Chn] = false;
        if (m_SupplyLightScheduleThreadObj[u8Chn].joinable())
        {
            m_SupplyLightScheduleThreadObj[u8Chn].join();
        }
    }

    
    if ((pstCamera[u8Chn].ImageSetting == 1) && (pstCamera[u8Chn].IRCutMode == IRMODE_AUTO))
    {
        m_bPhotoresistorThreadRun[u8Chn] = true;
        if (false == m_PhotoresistorThreadObj[u8Chn].joinable())
        {
            m_PhotoresistorThreadObj[u8Chn] = std::thread(&IrCutManage::PhotoresistorThread, this, u8Chn);
        }
    }
    else
    {
        m_bPhotoresistorThreadRun[u8Chn] = false;
        if (m_PhotoresistorThreadObj[u8Chn].joinable())
        {
            m_PhotoresistorThreadObj[u8Chn].join();
        }
    }

    
    if ((pstCamera[u8Chn].ImageSetting == 1) && (pstCamera[u8Chn].IRCutMode == IRMODE_TIMER))
    {
        m_bIrCutScheduleThreadRun[u8Chn] = true;
        if (false == m_IrCutScheduleThreadObj[u8Chn].joinable())
        {
            m_IrCutScheduleThreadObj[u8Chn] = std::thread(&IrCutManage::IrCutScheduleThread, this, u8Chn);
        }
    }
    else
    {
        m_bIrCutScheduleThreadRun[u8Chn] = false;
        if (m_IrCutScheduleThreadObj[u8Chn].joinable())
        {
            m_IrCutScheduleThreadObj[u8Chn].join();
        }
    }

    
    if (pstCamera[u8Chn].ImageSetting == 0)
    {
        
        if (LightSiren_Manager::Instance()->pstManagerHandle)
        {
            LightSiren_Manager::Instance()->pstManagerHandle->m_u8FloodLightAppliedMode[u8Chn] = LightSiren_Manager::FLT_SUPPLEMENT_MODE_E;
        }

        if ((pstCamera[u8Chn].ImageSetting != m_stCurParam[u8Chn].ImageSetting) ||
            (pstCamera[u8Chn].WhiteLight != m_stCurParam[u8Chn].WhiteLight))
        {
            
            if (pstCamera[u8Chn].ImageSetting != m_stCurParam[u8Chn].ImageSetting)
            {
                if (m_bSupportIrLight[0] && m_u8CurIrLightValue[u8Chn][0])
                {
                    m_u8CurIrLightValue[u8Chn][0] = 0;
                    IrLight::Instance()->CtrlNear(u8Chn, m_u8CurIrLightValue[u8Chn][0]);
                }

                if (m_bSupportIrLight[1] && m_u8CurIrLightValue[u8Chn][1])
                {
                    m_u8CurIrLightValue[u8Chn][1] = 0;
                    IrLight::Instance()->CtrlFar(u8Chn, m_u8CurIrLightValue[u8Chn][1]);
                }
            }

            
            if (m_bSupportPwmSupplyLight[0])
            {
                if (m_u8CurSupplyLightValue[u8Chn][0])
                {
                    m_u8CurSupplyLightValue[u8Chn][0] = 0;
                    VisibleLight::Instance()->CtrlNear(u8Chn, m_u8CurSupplyLightValue[u8Chn][0]);
                }

                
                if ((pstCamera[u8Chn].WhiteLight == 0) || (pstCamera[u8Chn].WhiteLight == 1))
                {
                    m_u8CurSupplyLightCtrl[u8Chn][0] = 0;
                }
                else
                {
                    m_u8CurSupplyLightCtrl[u8Chn][0] = 0xFF;
                }
            }
            if (m_bSupportPwmSupplyLight[1])
            {
                if (m_u8CurSupplyLightValue[u8Chn][1])
                {
                    m_u8CurSupplyLightValue[u8Chn][1] = 0;
                    VisibleLight::Instance()->CtrlFar(u8Chn, m_u8CurSupplyLightValue[u8Chn][1]);
                }

                
                if ((pstCamera[u8Chn].WhiteLight == 0) || (pstCamera[u8Chn].WhiteLight == 1))
                {
                    m_u8CurSupplyLightCtrl[u8Chn][1] = 0;
                }
                else
                {
                    m_u8CurSupplyLightCtrl[u8Chn][1] = 0xFF;
                }
            }
        }

        
        if (pstCamera[u8Chn].WhiteLight == 1)
        {
            const IpcSysJsonPara::PreviewCtrl_t *pstPreviewCtrl = NULL;
            GetStructPtrM(pstPreviewCtrl, IpcSysJsonPara::PreviewCtrl_t, IpcSysJsonPara::TYPE_PREVIEW_CTRL);

            if (m_bSupportPwmSupplyLight[0] && (m_u8CurSupplyLightCtrl[u8Chn][0] == 1) &&
                (pstPreviewCtrl[u8Chn].SupplementLightValue != m_u8CurSupplyLightValue[u8Chn][0]))
            {
                m_u8CurSupplyLightValue[u8Chn][0] = pstPreviewCtrl[u8Chn].SupplementLightValue;
                VisibleLight::Instance()->CtrlNear(u8Chn, m_u8CurSupplyLightValue[u8Chn][0]);
            }

            if (m_bSupportPwmSupplyLight[1] && (m_u8CurSupplyLightCtrl[u8Chn][1] == 1) &&
                (pstPreviewCtrl[u8Chn].SupplementLightValue2 != m_u8CurSupplyLightValue[u8Chn][1]))
            {
                m_u8CurSupplyLightValue[u8Chn][1] = pstPreviewCtrl[u8Chn].SupplementLightValue2;
                VisibleLight::Instance()->CtrlFar(u8Chn, m_u8CurSupplyLightValue[u8Chn][1]);
            }
        }
    }
    else
    {
        if ((pstCamera[u8Chn].ImageSetting != m_stCurParam[u8Chn].ImageSetting) ||
            (pstCamera[u8Chn].LEDEnable != m_stCurParam[u8Chn].LEDEnable))
        {
            
            if ((pstCamera[u8Chn].ImageSetting != m_stCurParam[u8Chn].ImageSetting) &&
                (m_stCurParam[u8Chn].ImageSetting == 0))
            {
                if (m_bSupportPwmSupplyLight[0])
                {
                    if (m_u8CurSupplyLightValue[u8Chn][0])
                    {
                        m_u8CurSupplyLightValue[u8Chn][0] = 0;
                        VisibleLight::Instance()->CtrlNear(u8Chn, m_u8CurSupplyLightValue[u8Chn][0]);
                    }

                    m_u8CurSupplyLightCtrl[u8Chn][0] = 0xFF;
                }

                if (m_bSupportPwmSupplyLight[1])
                {
                    if (m_u8CurSupplyLightValue[u8Chn][1])
                    {
                        m_u8CurSupplyLightValue[u8Chn][1] = 0;
                        VisibleLight::Instance()->CtrlFar(u8Chn, m_u8CurSupplyLightValue[u8Chn][1]);
                    }

                    m_u8CurSupplyLightCtrl[u8Chn][1] = 0xFF;
                }
            }

            
            if (m_bSupportIrLight[0] && m_u8CurIrLightValue[u8Chn][0])
            {
                m_u8CurIrLightValue[u8Chn][0] = 0;
                IrLight::Instance()->CtrlNear(u8Chn, m_u8CurIrLightValue[u8Chn][0]);
            }
            if (m_bSupportIrLight[1] && m_u8CurIrLightValue[u8Chn][1])
            {
                m_u8CurIrLightValue[u8Chn][1] = 0;
                IrLight::Instance()->CtrlFar(u8Chn, m_u8CurIrLightValue[u8Chn][1]);
            }
        }

        
        if ((pstCamera[u8Chn].LEDEnable == 5) && (m_eCurIrCutState[u8Chn] == SdkCp::IR_NIGHT_STATE_E))
        {
            if (m_bSupportIrLight[0] && (m_u8CurIrLightValue[u8Chn][0] != pstCamera[u8Chn].IRLEDStrength))
            {
                m_u8CurIrLightValue[u8Chn][0] = pstCamera[u8Chn].IRLEDStrength;
                IrLight::Instance()->CtrlNear(u8Chn, m_u8CurIrLightValue[u8Chn][0]);
            }

            if (m_bSupportIrLight[1] && (m_u8CurIrLightValue[u8Chn][1] != pstCamera[u8Chn].IRLEDStrengthEx))
            {
                m_u8CurIrLightValue[u8Chn][1] = pstCamera[u8Chn].IRLEDStrengthEx;
                IrLight::Instance()->CtrlFar(u8Chn, m_u8CurIrLightValue[u8Chn][1]);
            }
        }

        
        if (LightSiren_Manager::Instance()->pstManagerHandle)
        {
            LightSiren_Manager::Instance()->pstManagerHandle->m_u8FloodLightAppliedMode[u8Chn] = LightSiren_Manager::FLT_ALARM_MODE_E;
        }
    }

    
    if (pstCamera[u8Chn].ImageSetting != 3)
    {
        m_bSmartIllumination[u8Chn] = false;
    }

    
    do
    {
        SdkCp::ImgModeParam_S stParam{};

        if (pstCamera[u8Chn].ImageSetting == 0) 
        {
            stParam.eImgMode = SdkCp::FULL_COLOR_MODE_E;
            stParam.u8Sensitivity = pstCamera[u8Chn].WarmLightLevel;
            stParam.u8LightMode = (pstCamera[u8Chn].WhiteLight == 0) ? 1 : 0;
        }
        else if (pstCamera[u8Chn].ImageSetting == 1) 
        {
            if ((pstCamera[u8Chn].IRCutMode == IRMODE_AUTO) || (pstCamera[u8Chn].IRCutMode == IRMODE_TIMER))
            {
                
                stParam.eImgMode = (m_eCurIrCutState[u8Chn] == SdkCp::IR_DAY_STATE_E) ? SdkCp::IR_DAY_MODE_E : SdkCp::IR_NIGHT_MODE_E;
                stParam.u8LightMode = (pstCamera[u8Chn].LEDEnable == 2) ? 1 : 0;
            }
            else if (pstCamera[u8Chn].IRCutMode == IRMODE_DAY) 
            {
                stParam.eImgMode = SdkCp::IR_DAY_MODE_E;
            }
            else if (pstCamera[u8Chn].IRCutMode == IRMODE_NIGHT) 
            {
                stParam.eImgMode = SdkCp::IR_NIGHT_MODE_E;
                stParam.u8LightMode = (pstCamera[u8Chn].LEDEnable == 2) ? 1 : 0;
            }
            else if (pstCamera[u8Chn].IRCutMode == IRMODE_VIDEO) 
            {
                stParam.eImgMode = SdkCp::IR_IMAGE_MODE_E;
                stParam.u8Sensitivity = pstCamera[u8Chn].ImageSensitivity;
                stParam.u8LightMode = (pstCamera[u8Chn].LEDEnable == 2) ? 1 : 0;
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "[CH%d] Not match IRCutMode = %d", u8Chn + 1, pstCamera[u8Chn].IRCutMode);
                break;
            }
        }
        else if (pstCamera[u8Chn].ImageSetting == 3) 
        {
            stParam.eImgMode = SdkCp::IR_IMAGE_MODE_E;
            stParam.u8Sensitivity = pstCamera[u8Chn].ImageSensitivity;
            stParam.u8LightMode = (pstCamera[u8Chn].LEDEnable == 2) ? 1 : 0;
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "[CH%d] Not match ImageSetting = %d", u8Chn + 1, pstCamera[u8Chn].ImageSetting);
            break;
        }

        SdkCp::SetParam(u8Chn, SdkCp::IMG_MODE_PARAM_E, &stParam);

        m_eCurImgMode[u8Chn] = stParam.eImgMode;
    } while (0);

    m_stCurParam[u8Chn] = *pstCamera;

    m_ParamLock[u8Chn].unlock();

    DEBUG("[CH%d] ok", u8Chn + 1);
}
 void IrCutManage::SmartIllumination(unsigned char u8Chn, bool bAlarmState)
{
    m_ParamLock[u8Chn].lock();

    if (m_stCurParam[u8Chn].ImageSetting == 3)
    {
        if (bAlarmState && (false == m_bSmartIllumination[u8Chn]))
        {
            
            if (SdkCp::IR_NIGHT_STATE_E == m_eCurIrCutState[u8Chn])
            {
                m_bSmartIllumination[u8Chn] = true;

                
                SdkCp::ImgModeParam_S stParam{};
                stParam.eImgMode = SdkCp::IR_DAY_MODE_E;
                SdkCp::SetParam(u8Chn, SdkCp::IMG_MODE_PARAM_E, &stParam);
            }
        }
        else if ((false == bAlarmState) && m_bSmartIllumination[u8Chn])
        {
            
            SdkCp::ImgModeParam_S stParam{};
            stParam.eImgMode = SdkCp::IR_IMAGE_MODE_E;
            stParam.u8Sensitivity = m_stCurParam[u8Chn].ImageSensitivity;

            if (m_stCurParam[u8Chn].LEDEnable == 2)
            {
                stParam.u8LightMode = 1;
            }

            SdkCp::SetParam(u8Chn, SdkCp::IMG_MODE_PARAM_E, &stParam);
        }
    }

    m_ParamLock[u8Chn].unlock();

    DEBUG("[CH%d] bAlarmState = %d", u8Chn + 1, bAlarmState);
}


void IrCutManage::Init()
{
#ifdef __PLATFORM_NT9853X__
    for (unsigned char u8Chn = 0; u8Chn < 1; u8Chn++)
#else
    for (unsigned char u8Chn = 0; u8Chn < MAX_CHN_NUM; u8Chn++)
#endif
    {
        SetParam(u8Chn);
    }

    DEBUG("ok");
}

IrCutManage::IrCutManage()
{
    
    if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag &&
        pIpcJParmManage().getFuncSwitch()->WhiteLightControlType)
    {
        m_bSupportPwmSupplyLight[0] = true;
    }

    
#if defined(__PLATFORM_AX620__) || defined(__PLATFORM_MTK_SSC379G__)
    if (pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable &&
        (pIpcJParmManage().getFuncSwitch()->WarmLightControlType2 >= 1))
#else
    if (pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable ||
        (pIpcJParmManage().getFuncSwitch()->WarmLightControlType2 >= 1))
#endif
    {
        m_bSupportPwmSupplyLight[1] = true;
    }

    if (pIpcJParmManage().getFuncSwitch()->IRlightEnable &&
        pIpcJParmManage().getFuncSwitch()->LEDType)
    {
        
        m_bSupportIrLight[0] = true;

        
        if (pIpcJParmManage().getFuncSwitch()->LEDType == 2)
        {
            m_bSupportIrLight[1] = true;
        }
    }

    DEBUG("m_bSupportIrLight = (%d, %d), m_bSupportPwmSupplyLight = (%d, %d)",
          m_bSupportIrLight[0], m_bSupportIrLight[1], m_bSupportPwmSupplyLight[0], m_bSupportPwmSupplyLight[1]);
}
