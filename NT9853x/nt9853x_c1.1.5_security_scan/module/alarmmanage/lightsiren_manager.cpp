#ifndef __PLATFORM_NT9856X__
#include "bcast_serv.h"
#endif
#include "lightsiren_manager.h"
#include "mainthread.h"
#include "led.h"
#include "speakermanage.h"
#ifdef _SUPPORT_INT_V3_
#include "intelligent.h"
#endif
#include "rsapplyparams.h"
#include "httpapi_session.h"
#if defined(_SUPPORT_PARAM_COMPRESS_) || defined(_SUPPORT_PARAM_ENCRYPTION_)
#include "json_config_store.h"
#ifdef __cplusplus
extern "C"
{
#endif
    extern int compress(unsigned char *dest, unsigned long *destLen, const unsigned char *source, unsigned long sourceLen);
    extern int uncompress(unsigned char *dest, unsigned long *destLen, const unsigned char *source, unsigned long sourceLen);
#ifdef __cplusplus
}
#endif
#endif
#include "audioplay_user.h"
#include "cmder.h"
#include "flashmanage.h"
#include <sl/crypto/exchange.h>
#include <sl/crypto/aes_gcm.h>
#include "json_param_manage.h"
#ifdef _SUPPORT_DEVICE_LEDSTATUS_
#include "ledmanage.h"
#endif
#include "led.h"
#include "RSFrame.h"
#include "sdkcp_api.h"
#include "mediamanage.h"

LightSiren_Manager::LightSiren_Manager()
{
    file_path = ADEC_FILE_NAME;
}

LightSiren_Manager::~LightSiren_Manager()
{
    if (pstManagerHandle)
    {
        delete pstManagerHandle;
        pstManagerHandle = NULL;
    }
}

LightSiren_Manager *LightSiren_Manager::Instance()
{
    static LightSiren_Manager s_obj;
    return &s_obj;
}

void LightSiren_Manager::Init()
{
    if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        const IpcSysJsonPara::FloodLightParam_t *pstFloodLightParam = NULL;
        GetStructPtrM(pstFloodLightParam, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
        openSirenFile(pstFloodLightParam->SirenType);
    }

    if (pstManagerHandle == NULL)
    {
#ifdef USE_IOSERVICE_POOL
        pstManagerHandle = new manager_handle(IoSThreadPool::get_io_service(), this);
#else
        pstManagerHandle = new manager_handle(ManagerHandleService::get_io_service(), this);
#endif
    }
}

LightSiren_Manager::manager_handle::manager_handle(boost::asio::io_service &_ios, LightSiren_Manager *_cb) : m_pLightSiren(_cb), handle_timer(_ios), m_u8NetBreak(0), m_u8IpPusable(0), m_u8Wlan0IpPusable(0)
{
    for (int i = 0; i < pIpcJParmManage().getFuncSwitch()->FloodLightFlag; i++)
    {
        if (pIpcJParmManage().getFuncSwitch()->SupportFullColorMode)
        {
            m_u8FloodLightAppliedMode[i] = (IrCutManage::Instance()->GetCurImgMode(i) == 0) ? FLT_SUPPLEMENT_MODE_E : FLT_ALARM_MODE_E;
        }
        else
        {
            m_u8FloodLightAppliedMode[i] = FLT_ALARM_MODE_E;
        }

        m_u32FloodLightTime[i] = 0;
        m_u8FLTIgnoreMDCount[i] = 0;
        m_u8FLTProcessStatus[i] = 0;
    }

    m_u32EnforcerLightTime = 0;
    m_u32EnforcerLight = 0;
    m_u8EFTIgnoreMDCount = 0;
    m_u8EFTProcessStatus = 0;

    m_u32SirenTime = 0;
    m_u32Siren = 0;

#ifdef __RS_DOME__
    if (pIpcJParmManage().getFuncSwitch()->SupportPTZLinkage)
    {
        m_u32PtzLinkageTime = 0;
        m_u32PtzLinkage = 0;
    }
#endif

     
    IpcSysJsonPara::PreviewCtrl_t stPreviewCtrl[MAX_CHN_NUM]{};
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl);
    for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
    {
        stPreviewCtrl[i].FloodLightMode = SWITCH_OFF;
        stPreviewCtrl[i].EnforcerLightSwitch = SWITCH_OFF;
        stPreviewCtrl[i].AudioAlarmSwitch = SWITCH_OFF;
    }
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl, false);

#ifdef USE_IOSERVICE_POOL
    IoSThreadPool::async_call(std::bind(&manager_handle::go, this));
#else
    ManagerHandleService::async_call(std::bind(&manager_handle::go, this));
#endif
}

LightSiren_Manager::manager_handle::~manager_handle()
{
}

void LightSiren_Manager::manager_handle::go()
{
    this->m_stFloodLight.clear();
    SET_BIT_UNINT(&this->m_u32EnforcerLight, LSM_MAX);
    SET_BIT_UNINT(&this->m_u32Siren, LSM_MAX);
#ifdef __RS_DOME__
    if (pIpcJParmManage().getFuncSwitch()->SupportPTZLinkage)
    {
        SET_BIT_UNINT(&this->m_u32PtzLinkage, LSM_MAX);
    }
#endif

    this->start_timer();
}

void LightSiren_Manager::manager_handle::start_timer()
{
    handle_timer.async_wait(std::bind(&manager_handle::on_timer, this));
}

void LightSiren_Manager::manager_handle::on_timer()
{
    /* Flood Light */
    for (int i = 0; i < pIpcJParmManage().getFuncSwitch()->FloodLightFlag; i++)
    {
        unsigned int u32NoLinkValue[LSM_MAX]{};
        if (this->m_stFloodLight[i]._bWorking &&
            (0 == memcmp(this->m_stFloodLight[i]._u32AlarmChn, u32NoLinkValue, sizeof(u32NoLinkValue))))
        {
            
            ho::lock_guard lock(this->m_hmxFloodLightTime[i]);
            if ((this->m_u32FloodLightTime[i] == 0) ||
                (--this->m_u32FloodLightTime[i] == 0))
            {
                this->m_pLightSiren->processFloodLightOff(i);
                auto it = ApiSessionManage::instanc()->m_ManualFlag.find("floodlight");
                if (it->second)
                {
                    it->second = 0;
                }
            }
        }
        else if (this->m_u8FLTIgnoreMDCount[i] > 0)
        {
            this->m_u8FLTIgnoreMDCount[i]--;
        }
    }

    /* Enforcer Light */
    if (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable)
    {
        const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
        GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

        if (!CHK_BIT_UNINT(&this->m_u32EnforcerLight, LSM_MAX))
        {
            ho::lock_guard lock(this->m_hmxEnforcerLightTime);

            if (this->m_u32EnforcerLightTime == 0)
            {
                this->m_pLightSiren->processEnforcerLightOff();
                auto it = ApiSessionManage::instanc()->m_ManualFlag.find("enforcerlight");
                if (it->second)
                {
                    it->second = 0;
                }
            }
            else
            {
                this->m_u32EnforcerLightTime--;
            }
        }
        else if (this->m_u8EFTIgnoreMDCount > 0)
        {
            this->m_u8EFTIgnoreMDCount--;
        }
    }

    /* Siren */
    if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        if (!CHK_BIT_UNINT(&this->m_u32Siren, LSM_MAX))
        {
            ho::lock_guard lock(this->m_hmxSirenTime);

            if (this->m_u32SirenTime == 0)
            {
                this->m_pLightSiren->processSirenOff();
                auto it = ApiSessionManage::instanc()->m_ManualFlag.find("siren");
                if (it->second)
                {
                    it->second = 0;
                }
            }
            else
            {
                this->m_u32SirenTime--;
            }
        }
    }

#ifdef __RS_DOME__
    /*PTZ Linkage*/
    if (pIpcJParmManage().getFuncSwitch()->SupportPTZLinkage)
    {
        if (!CHK_BIT_UNINT(&this->m_u32PtzLinkage, LSM_MAX))
        {
            ho::lock_guard lock(this->m_hmxPtzLinkageTime);

            if (this->m_u32PtzLinkageTime == 0)
            {
                
                this->m_pLightSiren->processPtzLinkageOff();
            }
            else
            {
                this->m_u32PtzLinkageTime--;
            }
        }
    }
#endif
    handle_timer.expires_after(boost::asio::chrono::seconds(1));

    this->start_timer();
}

bool LightSiren_Manager::is_ignore_md_alarm(int s32Chn)
{
    bool bFltIgnore = false, bEftIgnore = false;
    const IpcSysJsonPara::FuncSwitch_t *pstFuncSwitch = pIpcJParmManage().getFuncSwitch();

    if (pstFuncSwitch->FloodLightFlag)
    {
        
        if (1 == remote_check_floodlight_status(s32Chn))
        {
            bFltIgnore = true;
        }

        if (pstManagerHandle && (pstManagerHandle->m_u8FLTIgnoreMDCount[s32Chn] > 0))
        {
            bFltIgnore = true;
        }
    }

    if (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable)
    {
        int s32EnforcerLightStatus = remote_check_enforcerlight_status();

        
        if ((s32EnforcerLightStatus != -1) && !(CHK_BIT_UNINT(&s32EnforcerLightStatus, LSM_MAX)))
        {
            bEftIgnore = true;
        }

        if (pstManagerHandle && (pstManagerHandle->m_u8EFTIgnoreMDCount > 0))
        {
            bEftIgnore = true;
        }
    }

    if (bFltIgnore || bEftIgnore)
    {
        return true;
    }
    else
    {
        return false;
    }
}

void LightSiren_Manager::update_deterrence_status(LSM_Type_E eLSMType)
{
    if ((pIpcJParmManage().getFuncSwitch()->FloodLightFlag == RS_FALSE) &&
        (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable == RS_FALSE) &&
        (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag == RS_FALSE))
    {
        return;
    }

     
    if (eLSMType == LSM_MAX)
    {
        const IpcSysJsonPara::FloodLightParam_t *pstFloodLightParam = NULL;
        GetStructPtrM(pstFloodLightParam, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
        unsigned int u32EnforcerLightSwitch = 0, u32SirenSwitch = 0;

        for (int ch = 0; ch < MAX_CHN_NUM; ++ch)
        {
            if (pstFloodLightParam[0].FloodLightSwitch == 0)
            {
                for (int s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->FloodLightFlag; s32Index++)
                {
                    if (pstManagerHandle->m_stFloodLight[s32Index]._bWorking)
                    {
                        
                        
                        bool bLinkWork = false;
                        for (int s32AlarmType = 0; s32AlarmType < LSM_MAX; s32AlarmType++)
                        {
                            CLR_BIT_UNINT(&pstManagerHandle->m_stFloodLight[s32Index]._u32AlarmChn[s32AlarmType], ch);

                            if (pstManagerHandle->m_stFloodLight[s32Index]._u32AlarmChn[s32AlarmType])
                            {
                                bLinkWork = true;
                                break;
                            }
                        }
                        if (bLinkWork == false)
                        {
                            this->processFloodLightOff(s32Index);
                        }
                    }
                }
            }

            if (pstFloodLightParam[0].EnforcerLightSwitch)
                SET_BIT_UNINT(&u32EnforcerLightSwitch, ch);
            if (pstFloodLightParam[0].SirenSwitch)
                SET_BIT_UNINT(&u32SirenSwitch, ch);
        }

        if ((pstFloodLightParam->EnforcerLightSwitch == RS_FALSE) &&
            (!CHK_BIT_UNINT(&pstManagerHandle->m_u32EnforcerLight, LSM_MAX)))
        {
            this->processEnforcerLightOff();
        }

        if ((pstFloodLightParam->SirenSwitch == RS_FALSE) &&
            (!CHK_BIT_UNINT(&pstManagerHandle->m_u32Siren, LSM_MAX)))
        {
            this->processSirenOff();
        }
    }
    else
    {
        for (int ch = 0; ch < MAX_CHN_NUM; ++ch)
        {
            RS_U8 u8FloodLightSwitch = 0, u8EnforcerLightSwitch = 0, u8SirenSwitch = 0, u8DeterrenceSwitch = 1;
            RS_U32 u32FLTScheduleValue = 0, u32EFTScheduleValue = 0, u32SRNScheduleValue = 0;
            const IpcSysJsonPara::DeterrenceParam_t *pstDeterrenceParam = NULL;
            GetStructPtrM(pstDeterrenceParam, IpcSysJsonPara::DeterrenceParam_t, IpcSysJsonPara::TYPE_DETERRENCEPARAM);
            switch (eLSMType)
            {
            case LSM_MOTION_E:
            {
                IpcSysJsonPara::MotionParam_t *pMotionParam = NULL;
                GetStructPtrM(pMotionParam, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);
                u8DeterrenceSwitch = pMotionParam->DeterrenceLinkSwitch;
                u8SirenSwitch = CHK_BIT_UNINT(&pstDeterrenceParam->SirenLinkSwitch, DETERRENCE_MD);
                u32FLTScheduleValue = (pIpcJParmManage().getFuncSwitch()->FloodLightFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32EFTScheduleValue = (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32SRNScheduleValue = (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SRN_NORMAL, ch) : 0;
            }
            break;
            case LSM_IO_E:
            {
                if(ch < pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
                {
	                u8FloodLightSwitch = CHK_BIT_UNINT(&pstDeterrenceParam[ch].FloodLightLinkSwitch, DETERRENCE_IO);
	                u8EnforcerLightSwitch = CHK_BIT_UNINT(&pstDeterrenceParam[ch].WarningLightLinkSwitch, DETERRENCE_IO);
	                u8SirenSwitch = CHK_BIT_UNINT(&pstDeterrenceParam[ch].SirenLinkSwitch, DETERRENCE_IO); 
	                u32FLTScheduleValue = (pIpcJParmManage().getFuncSwitch()->FloodLightFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
	                u32EFTScheduleValue = (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
	                u32SRNScheduleValue = (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SRN_NORMAL, ch) : 0;
                }      
            }
            break;
            case LSM_PIR_E:
            {
                u8SirenSwitch = CHK_BIT_UNINT(&pstDeterrenceParam->SirenLinkSwitch, DETERRENCE_PIR);
                u32FLTScheduleValue = (pIpcJParmManage().getFuncSwitch()->FloodLightFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32EFTScheduleValue = (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32SRNScheduleValue = (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SRN_NORMAL, ch) : 0;
            }
            break;
#if defined(_SUPPORT_INT_V3_)
            case LSM_LCD_E:
            {
                IpcSysJsonPara::PerimeterLineParam_t *pLCDParam = NULL;
                GetStructPtrM(pLCDParam, IpcSysJsonPara::PerimeterLineParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_LINE);
                u8DeterrenceSwitch = pLCDParam->DeterrenceLinkSwitch;
                u8SirenSwitch = CHK_BIT_UNINT(&pstDeterrenceParam->SirenLinkSwitch, DETERRENCE_LCD);
                u32FLTScheduleValue = (pIpcJParmManage().getFuncSwitch()->FloodLightFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32EFTScheduleValue = (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32SRNScheduleValue = (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SRN_NORMAL, ch) : 0;
            }
            break;
            case LSM_SOD_E:
            {
                IpcSysJsonPara::OscParam_t *pOSCParam = NULL;
                GetStructPtrM(pOSCParam, IpcSysJsonPara::OscParam_t, IpcSysJsonPara::TYPE_ALARM_OSC);
                u8DeterrenceSwitch = pOSCParam->DeterrenceLinkSwitch;
                u8SirenSwitch = CHK_BIT_UNINT(&pstDeterrenceParam->SirenLinkSwitch, DETERRENCE_SOD);
                u32FLTScheduleValue = (pIpcJParmManage().getFuncSwitch()->FloodLightFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32EFTScheduleValue = (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32SRNScheduleValue = (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SRN_NORMAL, ch) : 0;
            }
            break;
            case LSM_PID_E:
            {
                IpcSysJsonPara::PerimeterParam_t *pPIDParam = NULL;
                GetStructPtrM(pPIDParam, IpcSysJsonPara::PerimeterParam_t, IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER);
                u8DeterrenceSwitch = pPIDParam->DeterrenceLinkSwitch;
                u8SirenSwitch = CHK_BIT_UNINT(&pstDeterrenceParam->SirenLinkSwitch, DETERRENCE_PID);
                u32FLTScheduleValue = (pIpcJParmManage().getFuncSwitch()->FloodLightFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32EFTScheduleValue = (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32SRNScheduleValue = (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SRN_NORMAL, ch) : 0;
            }
            break;
            case LSM_PD_E:
            {
                IpcSysJsonPara::PDFDCCParam_t *pPDParam = NULL;
                GetStructPtrM(pPDParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_PD);
                u8DeterrenceSwitch = pPDParam->DeterrenceLinkSwitch;
                u8SirenSwitch = CHK_BIT_UNINT(&pstDeterrenceParam->SirenLinkSwitch, DETERRENCE_PD);
                u32FLTScheduleValue = (pIpcJParmManage().getFuncSwitch()->FloodLightFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32EFTScheduleValue = (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32SRNScheduleValue = (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SRN_NORMAL, ch) : 0;
            }
            break;
            case LSM_MULTITYPE_E:
            {
                IpcSysJsonPara::MultiTypeRecParam_t *pMTRParam = NULL;
                GetStructPtrM(pMTRParam, IpcSysJsonPara::MultiTypeRecParam_t, IpcSysJsonPara::TYPE_ALARM_MULTITYPE);
                u8DeterrenceSwitch = pMTRParam->DeterrenceLinkSwitch;
                u8FloodLightSwitch = CHK_BIT_UNINT(&pstDeterrenceParam->FloodLightLinkSwitch, DETERRENCE_MULTITYPE);
                u8EnforcerLightSwitch = CHK_BIT_UNINT(&pstDeterrenceParam->WarningLightLinkSwitch, DETERRENCE_MULTITYPE);
                u8SirenSwitch = CHK_BIT_UNINT(&pstDeterrenceParam->SirenLinkSwitch, DETERRENCE_MULTITYPE);
                u32FLTScheduleValue = (pIpcJParmManage().getFuncSwitch()->FloodLightFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32EFTScheduleValue = (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32SRNScheduleValue = (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SRN_NORMAL, ch) : 0;
            }
            break;
            case LSM_FD_E:
            {
                IpcSysJsonPara::PDFDCCParam_t *pFDParam = NULL;
                GetStructPtrM(pFDParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);
                u8DeterrenceSwitch = pFDParam->DeterrenceLinkSwitch;
                u8SirenSwitch = CHK_BIT_UNINT(&pstDeterrenceParam->SirenLinkSwitch, DETERRENCE_FD);
                u32FLTScheduleValue = (pIpcJParmManage().getFuncSwitch()->FloodLightFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32EFTScheduleValue = (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32SRNScheduleValue = (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SRN_NORMAL, ch) : 0;
            }
            break;
            case LSM_CC_E:
            {
                IpcSysJsonPara::PDFDCCParam_t *pCCParam = NULL;
                GetStructPtrM(pCCParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_CC);
                u8DeterrenceSwitch = pCCParam->DeterrenceLinkSwitch;
                u8SirenSwitch = CHK_BIT_UNINT(&pstDeterrenceParam->SirenLinkSwitch, DETERRENCE_CC);
                u32FLTScheduleValue = (pIpcJParmManage().getFuncSwitch()->FloodLightFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32EFTScheduleValue = (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32SRNScheduleValue = (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SRN_NORMAL, ch) : 0;
            }
            break;
            case LSM_AD_E:
            {
                u8SirenSwitch = CHK_BIT_UNINT(&pstDeterrenceParam->SirenLinkSwitch, DETERRENCE_AD);

                u32FLTScheduleValue = (pIpcJParmManage().getFuncSwitch()->FloodLightFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32EFTScheduleValue = (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32SRNScheduleValue = (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SRN_NORMAL, ch) : 0;
            }
            break;
            case LSM_CD_E:
            {
                IpcSysJsonPara::CDQDParam_t *pCDParam = NULL;
                GetStructPtrM(pCDParam, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDAREA);
                u8DeterrenceSwitch = pCDParam->DeterrenceLinkSwitch;
                u8SirenSwitch = CHK_BIT_UNINT(&pstDeterrenceParam->SirenLinkSwitch, DETERRENCE_CD);
                u32FLTScheduleValue = (pIpcJParmManage().getFuncSwitch()->FloodLightFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32EFTScheduleValue = (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32SRNScheduleValue = (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SRN_NORMAL, ch) : 0;
            }
            break;
            case LSM_QD_E:
            {
                IpcSysJsonPara::CDQDParam_t *pQDParam = NULL;
                GetStructPtrM(pQDParam, IpcSysJsonPara::CDQDParam_t, IpcSysJsonPara::TYPE_ALARM_CROWDQUE);
                u8DeterrenceSwitch = pQDParam->DeterrenceLinkSwitch;
                u8SirenSwitch = CHK_BIT_UNINT(&pstDeterrenceParam->SirenLinkSwitch, DETERRENCE_QD);
                u32FLTScheduleValue = (pIpcJParmManage().getFuncSwitch()->FloodLightFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32EFTScheduleValue = (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32SRNScheduleValue = (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SRN_NORMAL, ch) : 0;
            }
            break;
            case LSM_LPD_E:
            {
                IpcSysJsonPara::LPDParam_t *pLPDParam = NULL;
                GetStructPtrM(pLPDParam, IpcSysJsonPara::LPDParam_t, IpcSysJsonPara::TYPE_ALARM_LPD);
                u8DeterrenceSwitch = pLPDParam->DeterrenceLinkSwitch;
                u8SirenSwitch = CHK_BIT_UNINT(&pstDeterrenceParam->SirenLinkSwitch, DETERRENCE_LPD);
                u32FLTScheduleValue = (pIpcJParmManage().getFuncSwitch()->FloodLightFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32EFTScheduleValue = (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32SRNScheduleValue = (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SRN_NORMAL, ch) : 0;
            }
            break;
            case LSM_RSD_E:
            {
                IpcSysJsonPara::RSDParam_t *pRSDParam = NULL;
                GetStructPtrM(pRSDParam, IpcSysJsonPara::RSDParam_t, IpcSysJsonPara::TYPE_ALARM_RSD);
                u8DeterrenceSwitch = pRSDParam->DeterrenceLinkSwitch;
                u8SirenSwitch = CHK_BIT_UNINT(&pstDeterrenceParam->SirenLinkSwitch, DETERRENCE_RSD);
                u32FLTScheduleValue = (pIpcJParmManage().getFuncSwitch()->FloodLightFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32EFTScheduleValue = (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32SRNScheduleValue = (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SRN_NORMAL, ch) : 0;
            }
            break;
            case LSM_VT_E:
            {
                IpcSysJsonPara::ODParam_t *pODParam = NULL;
                GetStructPtrM(pODParam, IpcSysJsonPara::ODParam_t, IpcSysJsonPara::TYPE_ALARM_OD);
                u8DeterrenceSwitch = pODParam->DeterrenceLinkSwitch;
                u8SirenSwitch = CHK_BIT_UNINT(&pstDeterrenceParam->SirenLinkSwitch, DETERRENCE_VT);
                u32FLTScheduleValue = (pIpcJParmManage().getFuncSwitch()->FloodLightFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32EFTScheduleValue = (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32SRNScheduleValue = (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SRN_NORMAL, ch) : 0;
            }
            break;
            case LSM_INTRUSION_E:
            {
                IpcSysJsonPara::IntrusionParam_t *pIntrusionParam = NULL;
                GetStructPtrM(pIntrusionParam, IpcSysJsonPara::IntrusionParam_t, IpcSysJsonPara::TYPE_ALARM_INTRUSION);
                u8DeterrenceSwitch = pIntrusionParam->DeterrenceLinkSwitch;
                u8SirenSwitch = CHK_BIT_UNINT(&pstDeterrenceParam->SirenLinkSwitch, DETERRENCE_INTRUSION);
                u32FLTScheduleValue = (pIpcJParmManage().getFuncSwitch()->FloodLightFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32EFTScheduleValue = (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32SRNScheduleValue = (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SRN_NORMAL, ch) : 0;
            }
            break;
            case LSM_REGIONENTRANCE_E:
            {
                IpcSysJsonPara::RegionEnterExitParam_t *pRegionEntParam = NULL;
                GetStructPtrM(pRegionEntParam, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE);
                u8DeterrenceSwitch = pRegionEntParam->DeterrenceLinkSwitch;
                u8SirenSwitch = CHK_BIT_UNINT(&pstDeterrenceParam->SirenLinkSwitch, DETERRENCE_REGIONENTRANCE);
                u32FLTScheduleValue = (pIpcJParmManage().getFuncSwitch()->FloodLightFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32EFTScheduleValue = (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32SRNScheduleValue = (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SRN_NORMAL, ch) : 0;
            }
            break;
            case LSM_REGIONEXITING_E:
            {
                IpcSysJsonPara::RegionEnterExitParam_t *pRegionExtParam = NULL;
                GetStructPtrM(pRegionExtParam, IpcSysJsonPara::RegionEnterExitParam_t, IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE);
                u8DeterrenceSwitch = pRegionExtParam->DeterrenceLinkSwitch;
                u8SirenSwitch = CHK_BIT_UNINT(&pstDeterrenceParam->SirenLinkSwitch, DETERRENCE_REGIONEXITING);
                u32FLTScheduleValue = (pIpcJParmManage().getFuncSwitch()->FloodLightFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32EFTScheduleValue = (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32SRNScheduleValue = (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SRN_NORMAL, ch) : 0;
            }
            break;
#endif
#ifdef _SUPPORT_THERMAL_
            case LSM_FIRE_E:
            {
                IpcSysJsonPara::FireDetectionParam_t *pstfireParam = NULL;
                GetStructPtrM(pstfireParam, IpcSysJsonPara::FireDetectionParam_t, IpcSysJsonPara::TYPE_ALARM_FIRE);
                u8DeterrenceSwitch = pstfireParam->DeterrenceLinkSwitch;
                u8SirenSwitch = CHK_BIT_UNINT(&pstDeterrenceParam->SirenLinkSwitch, DETERRENCE_FIRE);
                u32FLTScheduleValue = (pIpcJParmManage().getFuncSwitch()->FloodLightFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32EFTScheduleValue = (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32SRNScheduleValue = (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SRN_NORMAL, ch) : 0;
            }
            break;
            case LSM_MEASURE_E:
            {
                IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
                GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);
                u8DeterrenceSwitch = pstMeasureParam->DeterrenceLinkSwitch;
                u8SirenSwitch = CHK_BIT_UNINT(&pstDeterrenceParam->SirenLinkSwitch, DETERRENCE_MEASURE);
                u32FLTScheduleValue = (pIpcJParmManage().getFuncSwitch()->FloodLightFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32EFTScheduleValue = (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_DETERRENCE, ch) : 0;
                u32SRNScheduleValue = (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) ? pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SRN_NORMAL, ch) : 0;
            }
            break;
#endif
            default:
                return;
            }

			if(eLSMType == LSM_IO_E)
			{
				u8DeterrenceSwitch = u8FloodLightSwitch;
			}

            if ((pIpcJParmManage().getFuncSwitch()->FloodLightFlag) &&
                ((u32FLTScheduleValue == 0) || (u8DeterrenceSwitch == 0)))
            {
                for (int s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->FloodLightFlag; s32Index++)
                {
                    CLR_BIT_UNINT(&pstManagerHandle->m_stFloodLight[s32Index]._u32AlarmChn[eLSMType], ch);

                    
                    
                    if (pstManagerHandle->m_stFloodLight[s32Index]._bWorking)
                    {
                        bool bLinkWork = false;
                        for (int s32AlarmType = 0; s32AlarmType < LSM_MAX; s32AlarmType++)
                        {
                            if (pstManagerHandle->m_stFloodLight[s32Index]._u32AlarmChn[s32AlarmType])
                            {
                                bLinkWork = true;
                                break;
                            }
                        }

                        if (bLinkWork == false)
                        {
                            this->processFloodLightOff(s32Index);
                        }
                    }
                }
            }
				
			if(eLSMType == LSM_IO_E)
			{
				u8DeterrenceSwitch = u8EnforcerLightSwitch;
			}

            if ((pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable) &&
                ((u32EFTScheduleValue == 0) || (u8DeterrenceSwitch == 0)))
            {
                CLR_BIT_UNINT(&pstManagerHandle->m_u32EnforcerLight, eLSMType);

                 
                if (pstManagerHandle->m_u32EnforcerLight == 0)
                {
                    this->processEnforcerLightOff();
                }
            }

            if ((pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) &&
                ((u8SirenSwitch == 0) || (u32SRNScheduleValue == 0) ))
            {
                CLR_BIT_UNINT(&pstManagerHandle->m_u32Siren, eLSMType);

                 
                if (pstManagerHandle->m_u32Siren == 0)
                {
                    this->processSirenOff();
                }
            }
        }
    }
}

unsigned int LightSiren_Manager::check_flt_ignore_motion_count(unsigned int u32Index)
{
    return pstManagerHandle ? pstManagerHandle->m_u8FLTIgnoreMDCount[u32Index] : 0;
}

unsigned int LightSiren_Manager::remote_check_floodlight_appliedmode(unsigned int u32Index)
{
    return pstManagerHandle ? pstManagerHandle->m_u8FloodLightAppliedMode[u32Index] : FLT_MODE_MAX;
}

int LightSiren_Manager::remote_check_floodlight_status(unsigned int u32Index)
{
    if (pstManagerHandle)
    {
        return pstManagerHandle->m_stFloodLight[u32Index]._bWorking ? 1 : 0;
    }

    return -1;
}

void LightSiren_Manager::remote_config_floodlight(unsigned int u32Index, unsigned char u8Status, bool isAutonomousControl, bool bUseSetTime, unsigned int u32SetTime)
{
    const IpcSysJsonPara::FloodLightParam_t *pstFloodLightParam = NULL;
    GetStructPtrM(pstFloodLightParam, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
    if (isAutonomousControl)
    {
        switch (u8Status)
        {
        case SWITCH_ON:
        {
            processFloodLightOn(u32Index);
            break;
        }
        case SWITCH_OFF:
        {
            processFloodLightOff(u32Index);
            break;
        }
        default:
            break;
        }
    }
    else
    {
        switch (u8Status)
        {
        case SWITCH_ON:
        {
            if (pstManagerHandle)
            {
                ho::lock_guard lock(pstManagerHandle->m_hmxFloodLightTime[u32Index]);

                if (bUseSetTime)
                {
                    pstManagerHandle->m_u32FloodLightTime[u32Index] = (pstManagerHandle->m_u32FloodLightTime[u32Index] > u32SetTime) ? pstManagerHandle->m_u32FloodLightTime[u32Index] : u32SetTime;
                }
                else
                {
                    pstManagerHandle->m_u32FloodLightTime[u32Index] = (pstManagerHandle->m_u32FloodLightTime[u32Index] > pstFloodLightParam[0].BrightTime) ? pstManagerHandle->m_u32FloodLightTime[u32Index] : pstFloodLightParam[0].BrightTime;
                }

                if (pstManagerHandle->m_stFloodLight[u32Index]._bWorking == false)
                {
                    processFloodLightOn(u32Index);
                }
            }
        }
        break;
        case SWITCH_OFF:
        {
            if (pstManagerHandle)
            {
                if (pstManagerHandle->m_stFloodLight[u32Index]._bWorking)
                {
                    processFloodLightOff(u32Index);
                }
            }
        }
        break;
        default:
            break;
        }
    }
}

void LightSiren_Manager::processFloodLightOn(unsigned int u32Index)
{
    if ((u32Index < 0) || (u32Index > pIpcJParmManage().getFuncSwitch()->FloodLightFlag))
    {
        CDEBUG(DBG_COLOR_RED, "u32Index = %d invaild", u32Index);
        return;
    }

    std::lock_guard<std::mutex> lock2(m_mutexFloodlight);

    CDEBUG(DBG_COLOR_RED, "*************** flood light [%u] on ***************", u32Index);

    
#ifdef _SUPPORT_INT_V3_
    CIntelligent::Instance()->ControlIntForImageChange(u32Index, E_INT_CONTROL_SOD, 0);
#endif

    if (pstManagerHandle->m_u8FloodLightAppliedMode[u32Index] == FLT_SUPPLEMENT_MODE_E)
    {
        CDEBUG(DBG_COLOR_RED, "m_u8FloodLightAppliedMode[%d] = %d", u32Index, pstManagerHandle->m_u8FloodLightAppliedMode[u32Index]);

        IpcSysJsonPara::PreviewCtrl_t stPreviewCtrl[MAX_CHN_NUM], stPreviewCtrlBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl);
        rs_memcpy_s(stPreviewCtrlBp, sizeof(stPreviewCtrlBp), stPreviewCtrl, sizeof(stPreviewCtrl));
        stPreviewCtrlBp[u32Index].FloodLightMode = SWITCH_ON;
        stPreviewCtrl[u32Index].FloodLightMode = SWITCH_OFF;
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl, false);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrlBp, stPreviewCtrl);
        return;
    }

     
    while (mapFloodLightHandle[u32Index] != NULL)
    {
        CDEBUG(DBG_COLOR_RED, "*************** [%u] waitting handle to delete ***************", u32Index);
        ho::thread::sleep(100);
    }

    pstManagerHandle->m_stFloodLight[u32Index]._bWorking = true;

#ifdef USE_IOSERVICE_POOL
    mapFloodLightHandle[u32Index] = new floodlight_process_handle(IoSThreadPool::get_io_service(), this, u32Index);
#else
    mapFloodLightHandle[u32Index] = new floodlight_process_handle(FloodLightPorcessService::get_io_service(), this, u32Index);
#endif

    const IpcSysJsonPara::FloodLightParam_t *pstFloodLightParam = NULL;
    GetStructPtrM(pstFloodLightParam, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
    const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
    GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

    IpcSysJsonPara::PreviewCtrl_t stPreviewCtrl[MAX_CHN_NUM], stPreviewCtrlBp[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl);
    rs_memcpy_s(stPreviewCtrlBp, sizeof(stPreviewCtrlBp), stPreviewCtrl, sizeof(stPreviewCtrl));
    stPreviewCtrl[u32Index].FloodLightMode = SWITCH_ON;
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl, false);
    RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrlBp, stPreviewCtrl);

    if ((SdkCp::IR_NIGHT_STATE_E == IrCutManage::Instance()->GetCurIrCutState(u32Index)) &&
        ((pIpcJParmManage().getFuncSwitch()->SupportFullColorMode &&
          (((pstFloodLightParam[u32Index].FloodLightMode == 0) && (pCamera[u32Index].ImageSetting == 1)) || (pCamera[u32Index].ImageSetting == 3))) ||
         ((pIpcJParmManage().getFuncSwitch()->SupportFullColorMode == RS_FALSE) && (pstFloodLightParam[u32Index].FloodLightMode == 0))))
    {
        mapFloodLightHandle[u32Index]->m_bColorImageCtrl = RS_TRUE;

        if (pCamera[u32Index].ImageSetting == 3)
        {
            IrCutManage::Instance()->SmartIllumination(u32Index, true);
        }
    }
}

void LightSiren_Manager::processFloodLightOff(unsigned int u32Index)
{
    if ((u32Index < 0) || (u32Index > pIpcJParmManage().getFuncSwitch()->FloodLightFlag))
    {
        CDEBUG(DBG_COLOR_RED, "u32Index = %d invaild", u32Index);
        return;
    }

    std::lock_guard<std::mutex> lock2(m_mutexFloodlight);

    if (mapFloodLightHandle[u32Index] != NULL)
    {
        pstManagerHandle->m_u8FLTProcessStatus[u32Index] = 2;
        pstManagerHandle->m_u32FloodLightTime[u32Index] = 0;

        while (pstManagerHandle->m_u8FLTProcessStatus[u32Index] != 0)
        {
            mSleep(100);
        }

        const IpcSysJsonPara::MotionParam_t *pstMotionParam = NULL;
        GetStructPtrM(pstMotionParam, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);
        const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
        GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
        bool isNeed2night = false;
        if (mapFloodLightHandle[u32Index]->m_bColorImageCtrl)
        {
             
            if ((pIpcJParmManage().getFuncSwitch()->SupportFullColorMode == RS_FALSE) ||
                ((IrCutManage::Instance()->GetCurImgMode(u32Index) != SdkCp::FULL_COLOR_MODE_E) && (pCamera[u32Index].ImageSetting != 3)))
            {
                
#if defined(_SDK_SC327DE_128M_) || defined(_SDK_NT98525_)
                pstManagerHandle->m_u8FLTIgnoreMDCount[u32Index] = pstManagerHandle->m_u8FLTIgnoreMDCount[u32Index] > 15 ? pstManagerHandle->m_u8FLTIgnoreMDCount[u32Index] : 15;
#else
                pstManagerHandle->m_u8FLTIgnoreMDCount[u32Index] = pstManagerHandle->m_u8FLTIgnoreMDCount[u32Index] > 10 ? pstManagerHandle->m_u8FLTIgnoreMDCount[u32Index] : 10;
#endif
            }
            else
            {
                 

#if defined(_SDK_SC335X_128M_) || defined(_SDK_SC335X_16M_)
                pstManagerHandle->m_u8FLTIgnoreMDCount[u32Index] = pstManagerHandle->m_u8FLTIgnoreMDCount[u32Index] > 6 ? pstManagerHandle->m_u8FLTIgnoreMDCount[u32Index] : 6;
#else
                pstManagerHandle->m_u8FLTIgnoreMDCount[u32Index] = pstManagerHandle->m_u8FLTIgnoreMDCount[u32Index] > 10 ? pstManagerHandle->m_u8FLTIgnoreMDCount[u32Index] : 10;
#endif
            }

            if (pCamera[u32Index].ImageSetting == 3)
            {
                IrCutManage::Instance()->SmartIllumination(u32Index, false);
            }

            mapFloodLightHandle[u32Index]->m_bColorImageCtrl = RS_FALSE;
        }
        else
        {

#if defined(_SDK_SC335X_128M_) || defined(_SDK_SC335X_16M_)
            pstManagerHandle->m_u8FLTIgnoreMDCount[u32Index] = pstManagerHandle->m_u8FLTIgnoreMDCount[u32Index] > 6 ? pstManagerHandle->m_u8FLTIgnoreMDCount[u32Index] : 6;
#else
            pstManagerHandle->m_u8FLTIgnoreMDCount[u32Index] = pstManagerHandle->m_u8FLTIgnoreMDCount[u32Index] > 10 ? pstManagerHandle->m_u8FLTIgnoreMDCount[u32Index] : 10;
#endif
        }

        rs_memset_s(&pstManagerHandle->m_stFloodLight[u32Index], sizeof(pstManagerHandle->m_stFloodLight[u32Index]), 0, sizeof(pstManagerHandle->m_stFloodLight[u32Index]));

        delete mapFloodLightHandle[u32Index];
        mapFloodLightHandle[u32Index] = NULL;

        pstManagerHandle->m_stFloodLight[u32Index]._bWorking = false;

        IpcSysJsonPara::PreviewCtrl_t stPreviewCtrl[MAX_CHN_NUM], stPreviewCtrlBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl);
        rs_memcpy_s(stPreviewCtrlBp, sizeof(stPreviewCtrlBp), stPreviewCtrl, sizeof(stPreviewCtrl));
        stPreviewCtrl[u32Index].FloodLightMode = SWITCH_OFF;
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl, false);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrlBp, stPreviewCtrl);

        CDEBUG(DBG_COLOR_GREEN, "*************** flood light [%u] off ***************", u32Index);

        
#ifdef _SUPPORT_INT_V3_
        CIntelligent::Instance()->ControlIntForImageChange(u32Index, E_INT_CONTROL_SOD, 1);
#endif
    }
}

bool LightSiren_Manager::IsColorImageControl(unsigned int u32Index)
{
    if (mapFloodLightHandle[u32Index] != NULL && mapFloodLightHandle[u32Index]->m_bColorImageCtrl == RS_TRUE)
    {
        return true;
    }
    return false;
}

LightSiren_Manager::floodlight_process_handle::floodlight_process_handle(boost::asio::io_service &_ios, LightSiren_Manager *_cb, unsigned int _u32Index) : m_pLightSiren(_cb), handle_timer(_ios), m_u8NetBreak(0), m_u8IpPusable(0), m_u8Wlan0IpPusable(0), m_u32Index(_u32Index)
{
    m_u8FloodLightMode = 0;
    m_u8FloodLightFrq = 20;
    m_u8FloodLightValue = 1;
    m_u8FloodLightValue2 = 1;
    m_bColorImageCtrl = RS_FALSE;
    LightSiren_Manager::Instance()->pstManagerHandle->m_u8FLTProcessStatus[m_u32Index] = 1;

#ifdef USE_IOSERVICE_POOL
    IoSThreadPool::async_call(std::bind(&floodlight_process_handle::go, this));
#else
    FloodLightPorcessService::async_call(std::bind(&floodlight_process_handle::go, this));
#endif
}

LightSiren_Manager::floodlight_process_handle::~floodlight_process_handle()
{
#ifdef __PLATFORM_MTK_SSC369G__
    IrCutEngine::Instance()->ControlAlarmLightToSupplementLight(m_u32Index);
#else
    VisibleLight::Instance()->CtrlNear(m_u32Index, 0);
    if (pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable || (pIpcJParmManage().getFuncSwitch()->WarmLightControlType2 >= 1))
    {
        VisibleLight::Instance()->CtrlFar(m_u32Index, 0);
    }
#endif
    handle_timer.cancel();
}

void LightSiren_Manager::floodlight_process_handle::go()
{
    this->start_timer(RS_TRUE);
}

void LightSiren_Manager::floodlight_process_handle::start_timer(RS_BOOL bStatus)
{
    if (LightSiren_Manager::Instance()->pstManagerHandle->m_u8FLTProcessStatus[m_u32Index] == 1)
    {
        processFloodLight();

        handle_timer.async_wait(std::bind(&floodlight_process_handle::on_timer, this, bStatus));
    }
    else if (LightSiren_Manager::Instance()->pstManagerHandle->m_u8FLTProcessStatus[m_u32Index] == 2)
    {
        LightSiren_Manager::Instance()->pstManagerHandle->m_u8FLTProcessStatus[m_u32Index] = 0;
    }
}

void LightSiren_Manager::floodlight_process_handle::on_timer(RS_BOOL bStatus)
{
    if (LightSiren_Manager::Instance()->pstManagerHandle->m_u8FLTProcessStatus[m_u32Index] == 1)
    {
        if (bStatus)
        {
            bStatus = m_u8FloodLightMode ? RS_FALSE : RS_TRUE;
            VisibleLight::Instance()->CtrlNear(m_u32Index, m_u8FloodLightValue);

#if defined(__PLATFORM_AX620__) || defined(__PLATFORM_MTK_SSC379G__)
            if (pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable && (pIpcJParmManage().getFuncSwitch()->WarmLightControlType2 >= 1))
#else
            if (pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable || (pIpcJParmManage().getFuncSwitch()->WarmLightControlType2 >= 1))
#endif
            {
                VisibleLight::Instance()->CtrlFar(m_u32Index, m_u8FloodLightValue2);
            }
        }
        else
        {
            // bStatus = this->m_u8FloodLightMode ? RS_TRUE : RS_FALSE;
            
            bStatus = RS_TRUE;
            VisibleLight::Instance()->CtrlNear(m_u32Index, 0);
            if (pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable || (pIpcJParmManage().getFuncSwitch()->WarmLightControlType2 >= 1))
            {
                VisibleLight::Instance()->CtrlFar(m_u32Index, 0);
            }
        }

        handle_timer.expires_after(boost::asio::chrono::milliseconds(50 * this->m_u8FloodLightFrq));

        this->start_timer(bStatus);
    }
    else if (LightSiren_Manager::Instance()->pstManagerHandle->m_u8FLTProcessStatus[m_u32Index] == 2)
    {
        LightSiren_Manager::Instance()->pstManagerHandle->m_u8FLTProcessStatus[m_u32Index] = 0;
    }
}

void LightSiren_Manager::floodlight_process_handle::processFloodLight()
{
    const IpcSysJsonPara::FloodLightParam_t *pstFloodLightParam = NULL;
    GetStructPtrM(pstFloodLightParam, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
    const IpcSysJsonPara::PreviewCtrl_t *pstPreviewCtrl = NULL;
    GetStructPtrM(pstPreviewCtrl, IpcSysJsonPara::PreviewCtrl_t, IpcSysJsonPara::TYPE_PREVIEW_CTRL);
    const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
    GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

    RS_U8 setFloodLightMode = ((pCamera->ImageSetting == 3) && (pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable)) ? 0 : pstFloodLightParam->FloodLightMode;

    if (setFloodLightMode != this->m_u8FloodLightMode || pCamera->ImageSetting == 3)
    {
        this->m_u8FloodLightMode = setFloodLightMode;

        if (setFloodLightMode == 0)
        {
            this->m_u8FloodLightFrq = 20;
        }
        else if (setFloodLightMode == 1)
        {
            switch (pstFloodLightParam->StrobeFrequency)
            {
            case 0:
                this->m_u8FloodLightFrq = 6;
                break;
            case 1:
                this->m_u8FloodLightFrq = 4;
                break;
            case 2:
                this->m_u8FloodLightFrq = 2;
                break;
            default:
                this->m_u8FloodLightFrq = 20;
                break;
            }
        }
    }

    if ((this->m_u8FloodLightMode) && (pstFloodLightParam->StrobeFrequency != this->m_u8FloodLightFrq))
    {
        switch (pstFloodLightParam->StrobeFrequency)
        {
        case 0:
            this->m_u8FloodLightFrq = 6;
            break;
        case 1:
            this->m_u8FloodLightFrq = 4;
            break;
        case 2:
            this->m_u8FloodLightFrq = 2;
            break;
        default:
            this->m_u8FloodLightFrq = 20;
            break;
        }
    }

    if (pCamera->ImageSetting == 3)
    {
        if (100 != this->m_u8FloodLightValue)
        {
            this->m_u8FloodLightValue = 100;
        }

        if (100 != this->m_u8FloodLightValue2)
        {
            this->m_u8FloodLightValue2 = 100;
        }
    }
    else
    {
        if (pstPreviewCtrl->FloodLightValue != this->m_u8FloodLightValue)
        {
            this->m_u8FloodLightValue = pstPreviewCtrl->FloodLightValue;
        }

        if (pstPreviewCtrl->FloodLightValue != this->m_u8FloodLightValue2)
        {
            this->m_u8FloodLightValue2 = pstPreviewCtrl->FloodLightValue;
        }
    }
}

LightSiren_Manager::enforcerlight_process_handle::enforcerlight_process_handle(boost::asio::io_service &_ios, LightSiren_Manager *_cb) : m_pLightSiren(_cb), enforcer_timer(_ios)
{
    m_u8EnforcerLightMode = 1;
    LightSiren_Manager::Instance()->pstManagerHandle->m_u8EFTProcessStatus = 1;

#ifdef USE_IOSERVICE_POOL
    IoSThreadPool::async_call(std::bind(&enforcerlight_process_handle::go, this));
#else
    FloodLightPorcessService::async_call(std::bind(&enforcerlight_process_handle::go, this));
#endif
}

LightSiren_Manager::enforcerlight_process_handle::~enforcerlight_process_handle()
{
    EnforcerLight::Instance()->CtrlRed(0);
    EnforcerLight::Instance()->CtrlBlue(0);
    enforcer_timer.cancel();
}

void LightSiren_Manager::enforcerlight_process_handle::go()
{
    this->start_timer(true);
}

void LightSiren_Manager::enforcerlight_process_handle::start_timer(bool bStatus)
{
    if (LightSiren_Manager::Instance()->pstManagerHandle->m_u8EFTProcessStatus == 1)
    {
        enforcer_timer.async_wait(std::bind(&enforcerlight_process_handle::on_timer, this, bStatus));
    }
    else if (LightSiren_Manager::Instance()->pstManagerHandle->m_u8EFTProcessStatus == 2)
    {
        LightSiren_Manager::Instance()->pstManagerHandle->m_u8EFTProcessStatus = 0;
    }
}

void LightSiren_Manager::enforcerlight_process_handle::on_timer(bool bStatus)
{
    if (LightSiren_Manager::Instance()->pstManagerHandle->m_u8EFTProcessStatus == 1)
    {
        if (bStatus)
        {
            EnforcerLight::Instance()->CtrlBlue(false);
            EnforcerLight::Instance()->CtrlRed(true);
        }
        else
        {
            EnforcerLight::Instance()->CtrlRed(false);
            EnforcerLight::Instance()->CtrlBlue(true);
        }

        enforcer_timer.expires_after(boost::asio::chrono::milliseconds(50 * 4));
        start_timer(m_u8EnforcerLightMode ? !bStatus : bStatus);
    }
    else if (LightSiren_Manager::Instance()->pstManagerHandle->m_u8EFTProcessStatus == 2)
    {
        LightSiren_Manager::Instance()->pstManagerHandle->m_u8EFTProcessStatus = 0;
    }
}

unsigned int LightSiren_Manager::check_eft_ignore_motion_count()
{
    return pstManagerHandle ? pstManagerHandle->m_u8EFTIgnoreMDCount : 0;
}

int LightSiren_Manager::remote_check_enforcerlight_status()
{
    return pstManagerHandle ? pstManagerHandle->m_u32EnforcerLight : -1;
}

void LightSiren_Manager::remote_config_enforcerlight(unsigned char u8Status, bool isAutonomousControl, bool bUseSetTime, unsigned int u32SetTime)
{
    const IpcSysJsonPara::FloodLightParam_t *pstFloodLightParam = NULL;
    GetStructPtrM(pstFloodLightParam, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);

    if (isAutonomousControl)
    {
        switch (u8Status)
        {
        case SWITCH_ON:
        {
            processEnforcerLightOn();
            break;
        }
        case SWITCH_OFF:
        {
            processEnforcerLightOff();
            break;
        }
        default:
            break;
        }
    }
    else
    {
        switch (u8Status)
        {
        case SWITCH_ON:
        {
            if (pstManagerHandle)
            {
                ho::lock_guard lock(pstManagerHandle->m_hmxEnforcerLightTime);

                if (bUseSetTime)
                {
                    pstManagerHandle->m_u32EnforcerLightTime = (pstManagerHandle->m_u32EnforcerLightTime > u32SetTime) ? pstManagerHandle->m_u32EnforcerLightTime : u32SetTime;
                }
                else
                {
                    pstManagerHandle->m_u32EnforcerLightTime = (pstManagerHandle->m_u32EnforcerLightTime > pstFloodLightParam->EnforcerBrightTime) ? pstManagerHandle->m_u32EnforcerLightTime : pstFloodLightParam->EnforcerBrightTime;
                }

                if (CHK_BIT_UNINT(&pstManagerHandle->m_u32EnforcerLight, LSM_MAX))
                {
                    processEnforcerLightOn();
                }
            }
        }
        break;
        case SWITCH_OFF:
        {
            if (pstManagerHandle)
            {
                if (!CHK_BIT_UNINT(&pstManagerHandle->m_u32EnforcerLight, LSM_MAX))
                {
                    processEnforcerLightOff();
                }
            }
        }
        break;
        default:
            break;
        }
    }
}

void LightSiren_Manager::processEnforcerLightOn()
{
     
    std::lock_guard<std::mutex> lock2(m_mutexEnforcer);
    while (pstEnforcerLightHandle != NULL)
    {
        ho::thread::sleep(100);
    }

#ifdef _SUPPORT_DEVICE_LEDSTATUS_
    if ((pIpcJParmManage().getFuncSwitch()->LedStatuMode == 2) ||
        (pIpcJParmManage().getFuncSwitch()->LedStatuMode == 3))
    {
        LedManage::Instance()->SetAlarmDeterrenceStatus(true);
    }
#endif

    CLR_BIT_UNINT(&pstManagerHandle->m_u32EnforcerLight, LSM_MAX);

    
#ifdef _SUPPORT_INT_V3_
    CIntelligent::Instance()->ControlIntForImageChange(0, E_INT_CONTROL_SOD, 0);
#endif

#ifdef USE_IOSERVICE_POOL
    pstEnforcerLightHandle = new enforcerlight_process_handle(IoSThreadPool::get_io_service(), this);
#else
    pstEnforcerLightHandle = new enforcerlight_process_handle(EnforcerlightPorcessService::get_io_service(), this);
#endif

    IpcSysJsonPara::PreviewCtrl_t stPreviewCtrl[MAX_CHN_NUM], stPreviewCtrlBp[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl);
    rs_memcpy_s(stPreviewCtrlBp, sizeof(stPreviewCtrlBp), stPreviewCtrl, sizeof(stPreviewCtrl));
    stPreviewCtrl[0].EnforcerLightSwitch = SWITCH_ON;
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl, false);
    RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrlBp, stPreviewCtrl);

    CDEBUG(DBG_COLOR_RED, "*************** enforcer light on ***************");
}

void LightSiren_Manager::processEnforcerLightOff()
{
    std::lock_guard<std::mutex> lock2(m_mutexEnforcer);

    if (pstEnforcerLightHandle != NULL)
    {
        pstManagerHandle->m_u8EFTProcessStatus = 2;
        pstManagerHandle->m_u32EnforcerLightTime = 0;

        while (pstManagerHandle->m_u8EFTProcessStatus != 0)
        {
            mSleep(100);
        }

        pstManagerHandle->m_u8EFTIgnoreMDCount = pstManagerHandle->m_u8EFTIgnoreMDCount > 6 ? pstManagerHandle->m_u8EFTIgnoreMDCount : 6;

        pstManagerHandle->m_u32EnforcerLight = 0;
        SET_BIT_UNINT(&pstManagerHandle->m_u32EnforcerLight, LSM_MAX);

        delete pstEnforcerLightHandle;
        pstEnforcerLightHandle = NULL;

        IpcSysJsonPara::PreviewCtrl_t stPreviewCtrl[MAX_CHN_NUM], stPreviewCtrlBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl);
        rs_memcpy_s(stPreviewCtrlBp, sizeof(stPreviewCtrlBp), stPreviewCtrl, sizeof(stPreviewCtrl));
        stPreviewCtrl[0].EnforcerLightSwitch = SWITCH_OFF;
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl, false);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrlBp, stPreviewCtrl);

        CDEBUG(DBG_COLOR_GREEN, "*************** enforcer light off ***************");

        
#ifdef _SUPPORT_INT_V3_
        CIntelligent::Instance()->ControlIntForImageChange(0, E_INT_CONTROL_SOD, 1);
#endif

#ifdef _SUPPORT_DEVICE_LEDSTATUS_
        if ((pIpcJParmManage().getFuncSwitch()->LedStatuMode == 2) ||
            (pIpcJParmManage().getFuncSwitch()->LedStatuMode == 3))
        {
            LedManage::Instance()->SetAlarmDeterrenceStatus(false);
        }
#endif
    }
}

int LightSiren_Manager::remote_check_siren_status()
{
    return pstManagerHandle ? pstManagerHandle->m_u32Siren : -1;
}

void LightSiren_Manager::remote_config_siren(unsigned char u8Status, bool isAutonomousControl, bool bUseSetTime, unsigned int u32SetTime)
{
    const IpcSysJsonPara::FloodLightParam_t *pstFloodLightParam = NULL;
    GetStructPtrM(pstFloodLightParam, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);

    if (isAutonomousControl)
    {
        switch (u8Status)
        {
        case SWITCH_ON:
        {
            processSirenOn();
            break;
        }
        case SWITCH_OFF:
        {
            processSirenOff();
            break;
        }
        default:
            break;
        }
    }
    else
    {
        switch (u8Status)
        {
        case SWITCH_ON:
        {
            if (pstManagerHandle)
            {
                ho::lock_guard lock(pstManagerHandle->m_hmxSirenTime);

                if (bUseSetTime)
                {
                    pstManagerHandle->m_u32SirenTime = (pstManagerHandle->m_u32SirenTime > u32SetTime) ? pstManagerHandle->m_u32SirenTime : u32SetTime;
                }
                else
                {
                    pstManagerHandle->m_u32SirenTime = (pstManagerHandle->m_u32SirenTime > pstFloodLightParam->SirenTime) ? pstManagerHandle->m_u32SirenTime : pstFloodLightParam->SirenTime;
                }

                if (CHK_BIT_UNINT(&pstManagerHandle->m_u32Siren, LSM_MAX))
                {
                    processSirenOn();
                }
            }
        }
        break;
        case SWITCH_OFF:
        {
            if (pstManagerHandle)
            {
                if (!CHK_BIT_UNINT(&pstManagerHandle->m_u32Siren, LSM_MAX))
                {
                    processSirenOff();
                }
            }
        }
        break;
        default:
            break;
        }
    }
}

bool LightSiren_Manager::AdaptaudioHead(std::shared_ptr<IpcSysJsonPara::SirenDataInfo_t> newSirenHead, unsigned char filePathIndex)
{
    
    std::vector<char> vHeadWrite(WRITE_BLOCK_SIZE, 0x0);
    if (!FlashManage::Instance()->ReadFlash(FlashManage::SirenData_E, vHeadWrite.data(), WRITE_BLOCK_SIZE, 0))
    {
        CDEBUG(DBG_COLOR_RED, "Audio data read failed ...");
        return -1;
    }

    const tmpSirenDataInfo_t *poldSiren_HeadInfo = (tmpSirenDataInfo_t *)vHeadWrite.data();
    if (poldSiren_HeadInfo->data[filePathIndex - 2].size[1] == (unsigned long int)-1)
    {
        CDEBUG(DBG_COLOR_RED, "curent index of siren is empty:%d", filePathIndex);
        return false;
    }

    std::vector<char> vReadData(poldSiren_HeadInfo->data[filePathIndex - 2].size[1], 0x0);
    if (!FlashManage::Instance()->ReadFlash(FlashManage::SirenData_E, vReadData.data(), vReadData.size(), poldSiren_HeadInfo->data[filePathIndex - 2].pos))
    {
        CDEBUG(DBG_COLOR_RED, "Audio data read log failed ...");
        return false;
    }

    
    unsigned char param_integrality[SHA256_CIPHER_LEN] = {};
    rs_memcpy_s(param_integrality, SHA256_CIPHER_LEN, poldSiren_HeadInfo->data[filePathIndex - 2].integrality, SHA256_CIPHER_LEN);
    unsigned char calculate_integrality[SHA256_CIPHER_LEN] = {};
    
    if ((1 != EVP_Digest(vReadData.data(), vReadData.size(), calculate_integrality, NULL, EVP_sha256(), NULL)) ||
        (0 != memcmp(param_integrality, calculate_integrality, SHA256_CIPHER_LEN)))
    {
        CDEBUG(DBG_COLOR_RED, "EVP_Digest  failed [%d]-[%s]-[%s]...", filePathIndex, param_integrality, calculate_integrality);
        pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_VoiceAlarm_PARAM); 
        return false;
    }
    else
    {
        CDEBUG(DBG_COLOR_PURPLE, "num [%d]...", poldSiren_HeadInfo->num);
        newSirenHead.get()->num = poldSiren_HeadInfo->num;
        rs_memcpy_s(newSirenHead.get()->data, sizeof(newSirenHead.get()->data),
                    poldSiren_HeadInfo->data, sizeof(poldSiren_HeadInfo->data));
        // old2new
    }

    rs_memcpy_s(vHeadWrite.data(), vHeadWrite.size(), newSirenHead.get(), sizeof(IpcSysJsonPara::SirenDataInfo_t));
    if (!WriteVoiceToFlash(vHeadWrite, 0))
    {
        CDEBUG(DBG_COLOR_RED, "WriteVoiceToFlash failed");
        return false;
    }

    return true;
}

bool LightSiren_Manager::CheckaudioHead(std::shared_ptr<IpcSysJsonPara::SirenDataInfo_t> ptrHeadInfo, unsigned char fIndex)
{
    DEBUG("ptrHeadInfo.get()->num:%d, fIndex:%d", ptrHeadInfo.get()->num, fIndex);

    if (ptrHeadInfo.get()->num == 0) 
    {
        if (strncmp(ptrHeadInfo.get()->data[0].name, "User-defined1", strlen("User-defined1")) == 0)
        {
            return true;
        }
        else
        {
            std::shared_ptr<IpcSysJsonPara::SirenDataInfo_t> Siren_HeadInfo = std::make_shared<IpcSysJsonPara::SirenDataInfo_t>();
            Siren_HeadInfo.get()->num = 0;
            std::vector<char> vHeadWrite(WRITE_BLOCK_SIZE, 0x0);

            for (int i = 0; i < 3; i++) 
            {
                Siren_HeadInfo.get()->data[i].size[0] = (unsigned long int)-1;
                Siren_HeadInfo.get()->data[i].size[1] = (unsigned long int)-1;
                Siren_HeadInfo.get()->data[i].pos = 0xffffffff;
                rs_sprintf_s(Siren_HeadInfo.get()->data[i].name, sizeof(Siren_HeadInfo.get()->data[i].name), "User-defined%d", i + 1);
                rs_memset_s(Siren_HeadInfo.get()->data[i].integrality, sizeof(Siren_HeadInfo.get()->data[i].integrality), 0, sizeof(Siren_HeadInfo.get()->data[i].integrality));
            }

            rs_memcpy_s(vHeadWrite.data(), vHeadWrite.size(), Siren_HeadInfo.get(), sizeof(IpcSysJsonPara::SirenDataInfo_t));
            LightSiren_Manager::Instance()->WriteVoiceToFlash(vHeadWrite, 0);
        }
    }
    else
    { 
        if (fIndex > 1 && fIndex < 5)
        {
            if (ptrHeadInfo.get()->data[fIndex - 2].size[0] > 256 * 1024 || ptrHeadInfo.get()->data[fIndex - 2].size[0] <= 0 ||
                ptrHeadInfo.get()->data[fIndex - 2].size[1] > 256 * 1024 || ptrHeadInfo.get()->data[fIndex - 2].size[1] <= 0)
            {
                
                if (!AdaptaudioHead(ptrHeadInfo, fIndex))
                {
                    CDEBUG(DBG_COLOR_RED, "adapter fail");
                    return false;
                }
            }
        }
        else
        { 
            for (int i = 0; i < 3; i++)
            {
                if (ptrHeadInfo.get()->data[i].size[0] > 256 * 1024 || ptrHeadInfo.get()->data[i].size[0] <= 0 ||
                    ptrHeadInfo.get()->data[i].size[1] > 256 * 1024 || ptrHeadInfo.get()->data[i].size[1] <= 0)
                {
                    
                    if (AdaptaudioHead(ptrHeadInfo, i + 2))
                    {
                        CDEBUG(DBG_COLOR_RED, "adapter success");
                        return true;
                    }
                }
            }
        }
    }

    return true;
}

void LightSiren_Manager::openSirenFile(unsigned char filePathIndex)
{
    std::lock_guard<std::mutex> lock(m_mutexDecData);
    std::lock_guard<std::mutex> lock2(m_mutexSirenFd);

    do
    {
        char str[128]{};
        rs_sprintf_s(str, sizeof(str), "rm -rf /tmp/Audio0*");

        Cmder::system(str);
        std::shared_ptr<IpcSysJsonPara::SirenDataInfo_t> Siren_HeadInfo = std::make_shared<IpcSysJsonPara::SirenDataInfo_t>();
        if (!FlashManage::Instance()->ReadFlash(FlashManage::SirenData_E, Siren_HeadInfo.get(), sizeof(IpcSysJsonPara::SirenDataInfo_t), 0))
        {
            break;
        }

        CheckaudioHead(Siren_HeadInfo, filePathIndex);

        if (filePathIndex > 1 && filePathIndex < 5)
        {
            if (Siren_HeadInfo.get()->data[filePathIndex - 2].size[1] == (unsigned long int)-1)
            {
                break;
            }

            std::vector<char> vReadData(Siren_HeadInfo.get()->data[filePathIndex - 2].size[1], 0x0);

            if (!FlashManage::Instance()->ReadFlash(FlashManage::SirenData_E, vReadData.data(), vReadData.size(), Siren_HeadInfo.get()->data[filePathIndex - 2].pos))
            {
                CDEBUG(DBG_COLOR_RED, "Audio data read log failed ...");
                break;
            }

            
            unsigned char param_integrality[SHA256_CIPHER_LEN] = {};
            rs_memcpy_s(param_integrality, SHA256_CIPHER_LEN, Siren_HeadInfo.get()->data[filePathIndex - 2].integrality, SHA256_CIPHER_LEN);
            unsigned char calculate_integrality[SHA256_CIPHER_LEN] = {};

            if ((1 != EVP_Digest(vReadData.data(), vReadData.size(), calculate_integrality, NULL, EVP_sha256(), NULL)) ||
                (0 != memcmp(param_integrality, calculate_integrality, SHA256_CIPHER_LEN)))
            {
                CDEBUG(DBG_COLOR_RED, "EVP_Digest  failed [%d]-[%s]-[%s]...", filePathIndex, param_integrality, calculate_integrality);
                break;
            }

            unsigned long int u32Size = Siren_HeadInfo.get()->data[filePathIndex - 2].size[0];
            std::vector<char> vUnCompress(u32Size, 0x0);
            if (uncompress((unsigned char *)vUnCompress.data(), &u32Size, (unsigned char *)vReadData.data(), vReadData.size()))
            {
                CDEBUG(DBG_COLOR_RED, "uncompress failed");
                break;
            }

            rs_memset_s(str, sizeof(str), 0, sizeof(str));
            rs_sprintf_s(str, sizeof(str), "/tmp/Audio0%d.wav", filePathIndex - 1);
            if (0 > Write_File(str, vUnCompress.data(), vUnCompress.size()))
            {
                CDEBUG(DBG_COLOR_RED, "Write_File failed ...");
            }
        }
    } while (0);

#if defined(_SUPPORT_COLLECTVOICE_)
    static const std::string filePath[] = {"/mnt/alarm_siren_RSL0",
                                           "/mnt/alarm_siren_RSL1",
                                           "/tmp/voice.pcm",
                                           "/tmp/voice.pcm",
                                           "/tmp/voice.pcm",
                                           "/tmp/voice.pcm"};
#elif defined(_SDK_SC335X_16M_)
    static const std::string filePath[] = {"/plugs/335_file/alarm_siren_RSL0",
                                           "/plugs/335_file/alarm_siren_RSL1",
                                           "/tmp/Audio01.wav",
                                           "/tmp/Audio02.wav",
                                           "/tmp/Audio03.wav",
                                           "/plugs/335_file/g711a.wav"};
#else
    static const std::string filePath[] = {"/mnt/alarm_siren_RSL0",
                                           "/mnt/alarm_siren_RSL1",
                                           "/tmp/Audio01.wav",
                                           "/tmp/Audio02.wav",
                                           "/tmp/Audio03.wav",
                                           "/mnt/g711a.wav"};
#endif

    file_path = filePath[filePathIndex];
}

bool LightSiren_Manager::DeleteUserVoice(const int DeleteNum)
{
    std::shared_ptr<IpcSysJsonPara::SirenDataInfo_t> Siren_HeadInfo = std::make_shared<IpcSysJsonPara::SirenDataInfo_t>();
    if (!FlashManage::Instance()->ReadFlash(FlashManage::SirenData_E, Siren_HeadInfo.get(), sizeof(IpcSysJsonPara::SirenDataInfo_t), 0))
    {
        CDEBUG(DBG_COLOR_RED, "read fail=========");
        return false;
    }
    unsigned char last_num = 0;
    CheckLastUserVoice(&last_num);

    int i = 0;
    if (Siren_HeadInfo.get()->num == 0 || Siren_HeadInfo.get()->data[DeleteNum].size[1] == (unsigned long int)-1)
    {
        return true;
    }

    CDEBUG(DBG_COLOR_RED, "DeleteUserVoice[%d]--last_num[%d]--", DeleteNum, last_num);

    if (Siren_HeadInfo.get()->num == 1) 
    {
        std::vector<char> vHeadWrite(WRITE_BLOCK_SIZE, 0x0);
        Siren_HeadInfo.get()->data[DeleteNum].size[0] = (unsigned long int)-1;
        Siren_HeadInfo.get()->data[DeleteNum].size[1] = (unsigned long int)-1;
        Siren_HeadInfo.get()->data[DeleteNum].pos = 0xffffffff;
        rs_sprintf_s(Siren_HeadInfo.get()->data[DeleteNum].name, sizeof(Siren_HeadInfo.get()->data[DeleteNum].name), "User-defined%d", DeleteNum + 1);
        rs_memset_s(Siren_HeadInfo.get()->data[DeleteNum].integrality, sizeof(Siren_HeadInfo.get()->data[DeleteNum].integrality), 0, sizeof(Siren_HeadInfo.get()->data[DeleteNum].integrality));
        Siren_HeadInfo.get()->num = 0;

        rs_memcpy_s(vHeadWrite.data(), vHeadWrite.size(), Siren_HeadInfo.get(), sizeof(IpcSysJsonPara::SirenDataInfo_t));
        return WriteVoiceToFlash(vHeadWrite, 0);
    }

    if (DeleteNum == last_num) 
    {
        std::vector<char> vHeadWrite(WRITE_BLOCK_SIZE, 0x0);
        Siren_HeadInfo.get()->data[DeleteNum].size[0] = (unsigned long int)-1;
        Siren_HeadInfo.get()->data[DeleteNum].size[1] = (unsigned long int)-1;
        Siren_HeadInfo.get()->data[DeleteNum].pos = 0xffffffff;
        rs_sprintf_s(Siren_HeadInfo.get()->data[DeleteNum].name, sizeof(Siren_HeadInfo.get()->data[DeleteNum].name), "User-defined%d", DeleteNum + 1);
        rs_memset_s(Siren_HeadInfo.get()->data[DeleteNum].integrality, sizeof(Siren_HeadInfo.get()->data[DeleteNum].integrality), 0, sizeof(Siren_HeadInfo.get()->data[DeleteNum].integrality));
        Siren_HeadInfo.get()->num--;

        if (!FlashManage::Instance()->ReadFlash(FlashManage::SirenData_E, vHeadWrite.data(), WRITE_BLOCK_SIZE, 0))
        {
            return false;
        }
        rs_memcpy_s(vHeadWrite.data(), vHeadWrite.size(), Siren_HeadInfo.get(), sizeof(IpcSysJsonPara::SirenDataInfo_t));
        return WriteVoiceToFlash(vHeadWrite, 0);
    }
    else
    {
        unsigned int StartPos = Siren_HeadInfo.get()->data[DeleteNum].pos;
        unsigned int EndPos = Siren_HeadInfo.get()->data[DeleteNum].pos + Siren_HeadInfo.get()->data[DeleteNum].size[1];
        unsigned int vWriteDataSize = 0; 
        unsigned int ReadDataPos;
        unsigned int ReadDataSize;
        unsigned int aftersize;

        aftersize = Siren_HeadInfo.get()->data[last_num].pos + Siren_HeadInfo.get()->data[last_num].size[1] - EndPos; 
        if ((StartPos % (WRITE_BLOCK_SIZE) + aftersize) % (WRITE_BLOCK_SIZE))
            vWriteDataSize = ((StartPos % (WRITE_BLOCK_SIZE) + aftersize) / (WRITE_BLOCK_SIZE) + 1) * WRITE_BLOCK_SIZE;
        else
            vWriteDataSize = StartPos % (WRITE_BLOCK_SIZE) + aftersize;
         
        ReadDataSize = StartPos % (WRITE_BLOCK_SIZE);
        ReadDataPos = (StartPos / (WRITE_BLOCK_SIZE)) * WRITE_BLOCK_SIZE;
        CDEBUG(DBG_COLOR_RED, "vWriteDataSize[%d], ReadDataSize[%d] ReadDataPos[%d]", vWriteDataSize, ReadDataSize, ReadDataPos);

        std::vector<char> vWriteData(vWriteDataSize, 0x0);
        if (!FlashManage::Instance()->ReadFlash(FlashManage::SirenData_E, vWriteData.data(), ReadDataSize, ReadDataPos))
        {
            CDEBUG(DBG_COLOR_RED, "read fail=========");
            return false;
        }

        if (!FlashManage::Instance()->ReadFlash(FlashManage::SirenData_E, vWriteData.data() + ReadDataSize, aftersize, EndPos)) 
        {
            CDEBUG(DBG_COLOR_RED, "read fail=========");
            return false;
        }

         
        if (!WriteVoiceToFlash(vWriteData, ReadDataPos))
        {
            CDEBUG(DBG_COLOR_RED, "WriteVoiceToFlash fail");
            return false;
        }

        unsigned char next = DeleteNum;
        unsigned int CurvePos = StartPos;
        int i = 0;
         
        while (1)
        {
            if (CurvePos == Siren_HeadInfo.get()->data[i].pos - Siren_HeadInfo.get()->data[next].size[1])
            {
                CurvePos = Siren_HeadInfo.get()->data[i].pos;
                next = i;
                Siren_HeadInfo.get()->data[i].pos -= Siren_HeadInfo.get()->data[DeleteNum].size[1];
                if (i == last_num)
                    break;
            }

            if (i == 3)
                i = 0;
            else
                i++;
        }
        Siren_HeadInfo.get()->num--;
        char str[128];
        rs_sprintf_s(str, sizeof(str), "User-defined%d", DeleteNum + 1);
        rs_memcpy_s(Siren_HeadInfo.get()->data[DeleteNum].name, sizeof(Siren_HeadInfo.get()->data[DeleteNum].name), str, sizeof(str));
        rs_memset_s(Siren_HeadInfo.get()->data[DeleteNum].integrality, SHA256_CIPHER_LEN, 0, SHA256_CIPHER_LEN);
        Siren_HeadInfo.get()->data[DeleteNum].size[0] = (unsigned long int)-1;
        Siren_HeadInfo.get()->data[DeleteNum].size[1] = (unsigned long int)-1;
        Siren_HeadInfo.get()->data[DeleteNum].pos = 0xffffffff;

        std::vector<char> vHeadWrite(WRITE_BLOCK_SIZE, 0x0);
        if (!FlashManage::Instance()->ReadFlash(FlashManage::SirenData_E, vHeadWrite.data(), WRITE_BLOCK_SIZE, 0))
        {
            CDEBUG(DBG_COLOR_RED, "read fail=========");
            return false;
        }
        rs_memcpy_s(vHeadWrite.data(), vHeadWrite.size(), Siren_HeadInfo.get(), sizeof(IpcSysJsonPara::SirenDataInfo_t));
        return WriteVoiceToFlash(vHeadWrite, 0);
    }
}

void LightSiren_Manager::CheckLastUserVoice(unsigned char *last_num)
{
    std::shared_ptr<IpcSysJsonPara::SirenDataInfo_t> Siren_HeadInfo = std::make_shared<IpcSysJsonPara::SirenDataInfo_t>();
    if (!FlashManage::Instance()->ReadFlash(FlashManage::SirenData_E, Siren_HeadInfo.get(), sizeof(IpcSysJsonPara::SirenDataInfo_t), 0))
    {
        CDEBUG(DBG_COLOR_RED, "read fail=========");
        return;
    }

    unsigned int last_offset = 0;
    for (int i = 0; i < 3; i++)
    {
        if (Siren_HeadInfo.get()->data[i].pos == 0xffffffff)
            continue;
        last_offset = (last_offset > Siren_HeadInfo.get()->data[i].pos) ? last_offset : Siren_HeadInfo.get()->data[i].pos;
    }

    for (int i = 0; i < 3; i++)
    {
        if (last_offset == Siren_HeadInfo.get()->data[i].pos)
        {
            *last_num = i;
            break;
        }
    }
    return;
}

int LightSiren_Manager::WriteUserVoice(std::string &file_type, std::string &file_name, const std::string &Data, const int num)
{
    
    if (Data.size() > 350 * 1024)
    {
        return false;
    }

    
    std::vector<char> vRawData(Data.size(), 0x0);
    rs_memcpy_s(vRawData.data(), vRawData.size(), Data.c_str(), Data.size());

    std::vector<char> vDecodeData(sl::crypto::base64::decoded_size(Data.c_str(), Data.size()), 0x0);
    
    if (!sl::crypto::base64::decode(vRawData.data(), vRawData.size(), vDecodeData.data(), vDecodeData.size()))
    {
        return -1;
    }

    unsigned long int u32Size = vDecodeData.size();

    std::shared_ptr<IpcSysJsonPara::SirenDataInfo_t> Siren_HeadInfo = std::make_shared<IpcSysJsonPara::SirenDataInfo_t>();
    if (!FlashManage::Instance()->ReadFlash(FlashManage::SirenData_E, Siren_HeadInfo.get(), sizeof(IpcSysJsonPara::SirenDataInfo_t), 0))
    {
        return -1;
    }

    
    if (strncmp(file_type.c_str(), ".pcm", strlen(".pcm")))
    {
        if (strncmp(file_type.c_str(), ".wav", strlen(".wav")) == 0) //.wav
        {
            if (strncmp(vDecodeData.data(), "RIFF", 4))
            {
                CDEBUG(DBG_COLOR_RED, "not .pcm or .wav format !\n");
                return -1;
            }
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "not .pcm or .wav format !\n");
            return -1;
        }
    }

    
    std::vector<char> vCompressData(u32Size, 0x0);
    if (compress((unsigned char *)vCompressData.data(), &u32Size, (unsigned char *)vDecodeData.data(), vDecodeData.size()))
    {
        CDEBUG(DBG_COLOR_RED, "compress failed");
        return -1;
    }

    
    unsigned char calculate_integrality[SHA256_CIPHER_LEN] = {};
    if (1 != EVP_Digest(vCompressData.data(), u32Size, calculate_integrality, NULL, EVP_sha256(), NULL))
    {
        CDEBUG(DBG_COLOR_RED, "EVP_Digest failed");
        return -1;
    }

    unsigned int v128pos = 0;
    unsigned int v128data_size = 0;
    unsigned char last_num = 0;
    CheckLastUserVoice(&last_num);

    
#ifdef _SDK_FLASH_NAND_
    if (((Siren_HeadInfo.get()->data[last_num].pos == 0xffffffff) &&
         (2 * 1024 + u32Size > SIREN_DATA_SIZE)) ||
        ((Siren_HeadInfo.get()->data[last_num].pos != 0xffffffff) &&
         (Siren_HeadInfo.get()->data[last_num].pos + Siren_HeadInfo.get()->data[last_num].size[1] + u32Size > SIREN_DATA_SIZE)))
    {
        CDEBUG(DBG_COLOR_RED, "input alarm file size over than the max audio size");
        return Siren_HeadInfo.get()->data[last_num].pos + Siren_HeadInfo.get()->data[last_num].size[1] + u32Size - SIREN_DATA_SIZE;
    }
#endif

    if (Siren_HeadInfo.get()->data[last_num].pos == 0xffffffff) 
    {
        unsigned int vsize = (u32Size + 2048 > WRITE_BLOCK_SIZE) ? 256 * 1024 : WRITE_BLOCK_SIZE;

        std::vector<char> vWrite(vsize, 0x0);

        Siren_HeadInfo.get()->data[num].size[0] = vDecodeData.size();
        Siren_HeadInfo.get()->data[num].size[1] = u32Size;
        Siren_HeadInfo.get()->data[num].pos = 2 * 1024;

        rs_memset_s(Siren_HeadInfo.get()->data[num].name, sizeof(Siren_HeadInfo.get()->data[num].name), 0, sizeof(Siren_HeadInfo.get()->data[num].name));
        rs_strcpy_s(Siren_HeadInfo.get()->data[num].name, sizeof(Siren_HeadInfo.get()->data[num].name), file_name.c_str());

        rs_memset_s(Siren_HeadInfo.get()->data[num].integrality, sizeof(Siren_HeadInfo.get()->data[num].integrality), 0, sizeof(Siren_HeadInfo.get()->data[num].integrality));
        rs_memcpy_s(Siren_HeadInfo.get()->data[num].integrality, sizeof(Siren_HeadInfo.get()->data[num].integrality), calculate_integrality, sizeof(calculate_integrality));

        Siren_HeadInfo.get()->num = 1;
        rs_memcpy_s(vWrite.data(), vWrite.size(), Siren_HeadInfo.get(), sizeof(IpcSysJsonPara::SirenDataInfo_t));
        rs_memcpy_s(vWrite.data() + Siren_HeadInfo.get()->data[num].pos, vWrite.size(), vCompressData.data(), u32Size);

        if (!WriteVoiceToFlash(vWrite, 0))
        {
            CDEBUG(DBG_COLOR_RED, "WriteVoiceToFlash failed");
            return -1;
        }
        return 0;
    }
    else
    {
        bool ret = false;
        v128data_size = (Siren_HeadInfo.get()->data[last_num].pos + Siren_HeadInfo.get()->data[last_num].size[1]) % (WRITE_BLOCK_SIZE);

        if (v128data_size)
        {
            unsigned int vsize = ((u32Size + v128data_size) / (WRITE_BLOCK_SIZE) + 1) * WRITE_BLOCK_SIZE;

            v128pos = (Siren_HeadInfo.get()->data[last_num].pos + Siren_HeadInfo.get()->data[last_num].size[1]) / (WRITE_BLOCK_SIZE);

            std::vector<char> vWrite(vsize, 0x0);
            if (!FlashManage::Instance()->ReadFlash(FlashManage::SirenData_E, vWrite.data(), v128data_size, v128pos * WRITE_BLOCK_SIZE))
            {
                return -1;
            }

            rs_memcpy_s(vWrite.data() + v128data_size, vWrite.size(), vCompressData.data(), u32Size);
            ret = WriteVoiceToFlash(vWrite, v128pos * WRITE_BLOCK_SIZE);
        }
        else
        {
            unsigned char vsize = (u32Size > WRITE_BLOCK_SIZE) ? 256 * 1024 : WRITE_BLOCK_SIZE;
            v128pos = Siren_HeadInfo.get()->data[last_num].pos + Siren_HeadInfo.get()->data[last_num].size[1];
            std::vector<char> vWrite(vsize, 0x0);
            rs_memcpy_s(vWrite.data(), vWrite.size(), vCompressData.data(), u32Size);
            ret = WriteVoiceToFlash(vWrite, v128pos);
        }

        if (ret == false)
        {
            return -1;
        }

        
        std::vector<char> vHeadWrite(WRITE_BLOCK_SIZE, 0x0);
        if (!FlashManage::Instance()->ReadFlash(FlashManage::SirenData_E, vHeadWrite.data(), WRITE_BLOCK_SIZE, 0))
        {
            return -1;
        }

        Siren_HeadInfo.get()->data[num].size[0] = vDecodeData.size();
        Siren_HeadInfo.get()->data[num].size[1] = u32Size;
        Siren_HeadInfo.get()->data[num].pos = Siren_HeadInfo.get()->data[last_num].pos + Siren_HeadInfo.get()->data[last_num].size[1];

        rs_memset_s(Siren_HeadInfo.get()->data[num].name, sizeof(Siren_HeadInfo.get()->data[num].name), 0, sizeof(Siren_HeadInfo.get()->data[num].name));
        rs_strcpy_s(Siren_HeadInfo.get()->data[num].name, sizeof(Siren_HeadInfo.get()->data[num].name), file_name.c_str());

        rs_memset_s(Siren_HeadInfo.get()->data[num].integrality, sizeof(Siren_HeadInfo.get()->data[num].integrality), 0, sizeof(Siren_HeadInfo.get()->data[num].integrality));
        rs_memcpy_s(Siren_HeadInfo.get()->data[num].integrality, sizeof(Siren_HeadInfo.get()->data[num].integrality), calculate_integrality, sizeof(calculate_integrality));

        Siren_HeadInfo.get()->num++;
        rs_memcpy_s(vHeadWrite.data(), vHeadWrite.size(), Siren_HeadInfo.get(), sizeof(IpcSysJsonPara::SirenDataInfo_t));

        if (!WriteVoiceToFlash(vHeadWrite, 0))
        {
            CDEBUG(DBG_COLOR_RED, "WriteVoiceToFlash failed");
            return -1;
        }
        return 0;
    }

    return 0;
}

bool LightSiren_Manager::WriteVoiceToFlash(std::vector<char> &vData, const unsigned int first_pos)
{
    int num = vData.size() / (WRITE_BLOCK_SIZE);
    int pos = first_pos;
    int vdatapos = 0;

    while (num)
    {
        if (!FlashManage::Instance()->WriteFlash(FlashManage::SirenData_E, vData.data() + vdatapos, WRITE_BLOCK_SIZE, pos))
        {
            CDEBUG(DBG_COLOR_RED, "Audio data write log failed ...");
            return false;
        }
        num--;
        vdatapos += (WRITE_BLOCK_SIZE);
        pos += (WRITE_BLOCK_SIZE);
    }
    MainThread::Instance()->Update_SirenData();
    return true;
}

void LightSiren_Manager::processSirenOn()
{
    
    if (1 != AudioPlayUser::Instance()->ApplyAudioPlay(AudioPlayUser::USER_SIREN_ALARM_E))
    {
        CDEBUG(DBG_COLOR_RED, "ApplyAudioPlay failed");
        return;
    }

    CLR_BIT_UNINT(&pstManagerHandle->m_u32Siren, LSM_MAX);

    const IpcSysJsonPara::VolumeParam_t *pstVolumeParam = NULL;
    GetStructPtrM(pstVolumeParam, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
    const IpcSysJsonPara::FloodLightParam_t *pstFloodLightParam = NULL;
    GetStructPtrM(pstFloodLightParam, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);

    
    SdkCp::AudioOutParam_S stParam{};
    stParam.u8Volume = pstVolumeParam->SirenVolume * 10;
    SdkCp::SetParam(0, SdkCp::AUDIO_OUT_PARAM_E, &stParam, true);

    
    SdkCp::AudioPlayParam_S stAudioParam{};
    stAudioParam.ePlayMode = SdkCp::LOOP_PLAY_E;
    if (false == MediaManage::Instance()->PlayAudioFile(file_path, stAudioParam,
                                                        (pstFloodLightParam->SirenType == 1) ? SdkCp::PCM_E : -1))
    {
        CDEBUG(DBG_COLOR_RED, "PlayAudioFile failed");
        AudioPlayUser::Instance()->EndAudioPlay(AudioPlayUser::USER_SIREN_ALARM_E);
        return;
    }

    IpcSysJsonPara::PreviewCtrl_t stPreviewCtrl[MAX_CHN_NUM], stPreviewCtrlBp[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl);
    rs_memcpy_s(stPreviewCtrlBp, sizeof(stPreviewCtrlBp), stPreviewCtrl, sizeof(stPreviewCtrl));
    stPreviewCtrl[0].AudioAlarmSwitch = SWITCH_ON;
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl, false);
    RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrlBp, stPreviewCtrl);

    MainThread::Instance()->m_bAudioWorking = RS_TRUE;

    CDEBUG(DBG_COLOR_RED, "*************** siren on ***************");
}

void LightSiren_Manager::processSirenOff()
{
    SET_BIT_UNINT(&pstManagerHandle->m_u32Siren, LSM_MAX);
    pstManagerHandle->m_u32SirenTime = 0;

    SpeakerManage::Instance()->Control(false);

    IpcSysJsonPara::PreviewCtrl_t stPreviewCtrl[MAX_CHN_NUM], stPreviewCtrlBp[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl);
    rs_memcpy_s(stPreviewCtrlBp, sizeof(stPreviewCtrlBp), stPreviewCtrl, sizeof(stPreviewCtrl));
    stPreviewCtrl[0].AudioAlarmSwitch = SWITCH_OFF;
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl, false);
    RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrlBp, stPreviewCtrl);

    SdkCp::StopAudioPlay();

    MainThread::Instance()->m_bAudioWorking = RS_FALSE;

    
    AudioPlayUser::Instance()->EndAudioPlay(AudioPlayUser::USER_SIREN_ALARM_E);

    CDEBUG(DBG_COLOR_GREEN, "*************** siren off ***************");
}
#ifdef __RS_DOME__
void LightSiren_Manager::processPtzLinkageOn(int ptzlinkagename, int ptzlinkagenum)
{
    CLR_BIT_UNINT(&pstManagerHandle->m_u32PtzLinkage, LSM_MAX);

    CIntfDomeManage::Instance()->OpenPtzLinkageFlag(ptzlinkagename, ptzlinkagenum);
    CDEBUG(DBG_COLOR_RED, "*************** PtzLinkage on ***************");
}

void LightSiren_Manager::processPtzLinkageOff()
{
    SET_BIT_UNINT(&pstManagerHandle->m_u32PtzLinkage, LSM_MAX);
    pstManagerHandle->m_u32PtzLinkageTime = 0;

    CIntfDomeManage::Instance()->ClosePtzLinkageFlag();
    CDEBUG(DBG_COLOR_GREEN, "*************** PtzLinkage off ***************");
}

void LightSiren_Manager::remote_config_PtzLinkage(int ptzlinkagename, int ptzlinkagenum, int ptzlinkagetime)
{
    if (pIpcJParmManage().getFuncSwitch()->SupportPTZLinkage)
    {
        if (pstManagerHandle)
        {
            ho::lock_guard lock(pstManagerHandle->m_hmxPtzLinkageTime);

            if (CHK_BIT_UNINT(&pstManagerHandle->m_u32PtzLinkage, LightSiren_Manager::LSM_MAX)) 
            {
                printf("\033[1;31;47m [%s]<%d> aaa, \033[0m\n", __FUNCTION__, __LINE__);
                
                if (CIntfDomeManage::Instance()->GetReturnPtzLinkagePresetStatusFlag() == false)
                {
                    pstManagerHandle->m_u32PtzLinkageTime =
                        LightSiren_Manager::Instance()->pstManagerHandle->m_u32PtzLinkageTime > ptzlinkagetime ? LightSiren_Manager::Instance()->pstManagerHandle->m_u32PtzLinkageTime : ptzlinkagetime;
                    LightSiren_Manager::Instance()->processPtzLinkageOn(ptzlinkagename, ptzlinkagenum);
                }
            }
        }
    }
}
#endif
