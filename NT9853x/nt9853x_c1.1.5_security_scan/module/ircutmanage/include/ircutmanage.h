#ifndef __IRCUT_MANAGE_H__
#define __IRCUT_MANAGE_H__

#include "sdkcp_enum_type.h"
#include "json_param.h"
#include <mutex>
#include <thread>

class IrCutManage
{
public:
    static IrCutManage *Instance()
    {
        static IrCutManage obj;
        return &obj;
    }

    inline SdkCp::ImgMode_E GetCurImgMode(unsigned char u8Chn)
    {
        return m_eCurImgMode[u8Chn];
    }

    inline SdkCp::IrCutState_E GetCurIrCutState(unsigned char u8Chn)
    {
        return m_eCurIrCutState[u8Chn];
    }

    void Init();
    void SetParam(unsigned char u8Chn, const IpcSysJsonPara::CameraParam_t *pstParam = NULL);
    void SmartIllumination(unsigned char u8Chn, bool bAlarmState);

    void IrCutCtrlCb(unsigned char u8Chn, SdkCp::IrCutState_E eState);
    void LightCtrlCb(unsigned char u8Chn, SdkCp::LightType_E eType, unsigned char u8Value);

private:
    IrCutManage();

    void SupplyLightScheduleThread(unsigned char u8Chn);
    void PhotoresistorThread(unsigned char u8Chn);
    void IrCutScheduleThread(unsigned char u8Chn);

    SdkCp::ImgMode_E m_eCurImgMode[MAX_CHN_NUM]{};       
    SdkCp::IrCutState_E m_eCurIrCutState[MAX_CHN_NUM]{}; 

    bool m_bSmartIllumination[MAX_CHN_NUM]{}; 

    std::mutex m_ParamLock[MAX_CHN_NUM]{};                     
    IpcSysJsonPara::CameraParam_t m_stCurParam[MAX_CHN_NUM]{}; 

    bool m_bSupplyLightScheduleThreadRun[MAX_CHN_NUM]{};       
    std::thread m_SupplyLightScheduleThreadObj[MAX_CHN_NUM]{}; 

    bool m_bPhotoresistorThreadRun[MAX_CHN_NUM]{};       
    std::thread m_PhotoresistorThreadObj[MAX_CHN_NUM]{}; 

    bool m_bIrCutScheduleThreadRun[MAX_CHN_NUM]{};       
    std::thread m_IrCutScheduleThreadObj[MAX_CHN_NUM]{}; 

    unsigned char m_u8CurSupplyLightCtrl[MAX_CHN_NUM][2]{};  
    unsigned char m_u8CurSupplyLightValue[MAX_CHN_NUM][2]{}; 
    unsigned char m_u8CurIrLightValue[MAX_CHN_NUM][2]{};     

    bool m_bSupportIrLight[2]{};        
    bool m_bSupportPwmSupplyLight[2]{}; 
};

#endif
