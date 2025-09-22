#include "event_func_schedule.h"
#include "mainthread.h"
#include "intelligent.h"
#include "rsapplyparams.h"
#include "json_param_manage.h"
#include "disarmmanage.h"

namespace event_func
{
    bool EventFuncSchedule::InitEventFuncSchedule()
    {
        if (CreateDetachedThread(CheckEventFuncScheduleThread, this) < 0)
        {
            CDEBUG(DBG_COLOR_RED, "create EventFuncSchedule thread failed");
            return false;
        }

        return true;
    }

    void FDScheduleHandle(int s32Chn)
    {
        static char s8Switch[MAX_CHN_NUM]{};
        if (false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_DLFD))
        {
            return;
        }

        IpcSysJsonPara::PDFDCCParam_t stFdParam[MAX_CHN_NUM], stFdParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFdParam);
        rs_memcpy_s(stFdParamBp, sizeof(stFdParamBp), stFdParam, sizeof(stFdParam));

        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_FD, s32Chn) &&
            (stFdParam[s32Chn].PrivacyAgreement != 2) && stFdParam[s32Chn].ChnSwitch)
        {
            stFdParam[s32Chn].ChnSwitch = 1;
        }
        else
        {
            stFdParam[s32Chn].ChnSwitch = 0;
        }

        if (stFdParam[s32Chn].ChnSwitch != stFdParamBp[s32Chn].ChnSwitch)
        {
#if defined(__RS_DOME__) && defined(_SDK_NT98528_)
            if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
            {
                
                if ((stFdParam[s32Chn].pdfd.RuleKind == 1) ||
                    (stFdParam[s32Chn].Scene && stFdParam[s32Chn].pdfd.RuleKind == 0))
                {
                    
                    if (stFdParam[s32Chn].ChnSwitch)
                    {
                        CIntfDomeManage::Instance()->CtrlDomePrivatePoint(PTZ_PRIVATE_POINTCTRL_SET, 21);
                    }
                    else
                    {
                        CIntfDomeManage::Instance()->CtrlDomePrivatePoint(PTZ_PRIVATE_POINTCTRL_DELETE, 21);
                    }

                    
                    MainThread::Instance()->IntelligentPositionRefresh(IpcSysJsonPara::TYPE_ALARM_FD, stFdParam);
                }
            }
#endif
        }

        if (s8Switch[s32Chn] != stFdParam[s32Chn].ChnSwitch)
        {
            stFdParamBp[s32Chn].ChnSwitch = s8Switch[s32Chn];
            s8Switch[s32Chn] = stFdParam[s32Chn].ChnSwitch;
            unsigned int u32ChnParamBit = 0;
            SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_FD, stFdParamBp, stFdParam, u32ChnParamBit);
        }
    }

    void PVDScheduleHandle(int s32Chn)
    {
        static char s8Switch[MAX_CHN_NUM]{};
        if (false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_DLPD))
        {
            return;
        }

        IpcSysJsonPara::PDFDCCParam_t stPdParam[MAX_CHN_NUM], stPdParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PD, stPdParam);
        rs_memcpy_s(stPdParamBp, sizeof(stPdParamBp), stPdParam, sizeof(stPdParam));

        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_PVD, s32Chn) && stPdParam[s32Chn].ChnSwitch)
        {
            stPdParam[s32Chn].ChnSwitch = 1;
        }
        else
        {
            stPdParam[s32Chn].ChnSwitch = 0;
        }

        if (stPdParam[s32Chn].ChnSwitch != stPdParamBp[s32Chn].ChnSwitch)
        {

#if defined(__RS_DOME__) && defined(_SDK_NT98528_)
            if (pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
            {
                
                if (stPdParam[s32Chn].ChnSwitch)
                {
                    CIntfDomeManage::Instance()->CtrlDomePrivatePoint(PTZ_PRIVATE_POINTCTRL_SET, 25);
                }
                else
                {
                    CIntfDomeManage::Instance()->CtrlDomePrivatePoint(PTZ_PRIVATE_POINTCTRL_DELETE, 25);
                }

                
                if (stPdParam[s32Chn].Scene == 1)
                {
                    MainThread::Instance()->IntelligentPositionRefresh(IpcSysJsonPara::TYPE_ALARM_PD, stPdParam);
                }

                
                MainThread::Instance()->InspectAutoTrack(true);
            }
#endif
        }

        if (s8Switch[s32Chn] != stPdParam[s32Chn].ChnSwitch)
        {
            stPdParamBp[s32Chn].ChnSwitch = s8Switch[s32Chn];
            s8Switch[s32Chn] = stPdParam[s32Chn].ChnSwitch;
            unsigned int u32ChnParamBit = 0;
            SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PD, stPdParamBp, stPdParam, u32ChnParamBit);
        }
    }
    void MULTITYPEScheduleHandle(int s32Chn)
    {
        static char s8Switch[MAX_CHN_NUM]{};
        if (false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_MULTITYPE))
        {
            return;
        }

        IpcSysJsonPara::MultiTypeRecParam_t stMtrParam[MAX_CHN_NUM], stMtrParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MULTITYPE, stMtrParam);
        rs_memcpy_s(stMtrParamBp, sizeof(stMtrParamBp), stMtrParam, sizeof(stMtrParam));

        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_MULTITYPE, s32Chn) && stMtrParam[s32Chn].ChnSwitch)
        {
            stMtrParam[s32Chn].ChnSwitch = 1;
        }
        else
        {
            stMtrParam[s32Chn].ChnSwitch = 0;
        }

        if (s8Switch[s32Chn] != stMtrParam[s32Chn].ChnSwitch)
        {
            stMtrParamBp[s32Chn].ChnSwitch = s8Switch[s32Chn];
            s8Switch[s32Chn] = stMtrParam[s32Chn].ChnSwitch;
            unsigned int u32ChnParamBit = 0;
            SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MULTITYPE, stMtrParamBp, stMtrParam, u32ChnParamBit);
        }
    }

    void PIDScheduleHandle(int s32Chn)
    {
        static char s8Switch[MAX_CHN_NUM]{};
        if (false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_PID))
        {
            return;
        }

        IpcSysJsonPara::PerimeterParam_t stPIDParam[MAX_CHN_NUM], stPIDParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPIDParam);
        rs_memcpy_s(stPIDParamBp, sizeof(stPIDParamBp), stPIDParam, sizeof(stPIDParam));

        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_PID, s32Chn) && stPIDParam[s32Chn].ChnSwitch)
        {
            stPIDParam[s32Chn].ChnSwitch = 1;
        }
        else
        {
            stPIDParam[s32Chn].ChnSwitch = 0;
        }

        if (s8Switch[s32Chn] != stPIDParam[s32Chn].ChnSwitch)
        {
            stPIDParamBp[s32Chn].ChnSwitch = s8Switch[s32Chn];
            s8Switch[s32Chn] = stPIDParam[s32Chn].ChnSwitch;
            unsigned int u32ChnParamBit = 0;
            SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPIDParamBp, stPIDParam, u32ChnParamBit);
        }
    }

    void LCDScheduleHandle(int s32Chn)
    {
        static char s8Switch[MAX_CHN_NUM]{};
        if (false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_LCD))
        {
            return;
        }

        IpcSysJsonPara::PerimeterLineParam_t stLCDParam[MAX_CHN_NUM], stLCDParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stLCDParam);
        rs_memcpy_s(stLCDParamBp, sizeof(stLCDParamBp), stLCDParam, sizeof(stLCDParam));

        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_LCD, s32Chn) && stLCDParam[s32Chn].ChnSwitch)
        {
            stLCDParam[s32Chn].ChnSwitch = 1;
        }
        else
        {
            stLCDParam[s32Chn].ChnSwitch = 0;
        }

        if (s8Switch[s32Chn] != stLCDParam[s32Chn].ChnSwitch)
        {
            stLCDParamBp[s32Chn].ChnSwitch = s8Switch[s32Chn];
            s8Switch[s32Chn] = stLCDParam[s32Chn].ChnSwitch;
            unsigned int u32ChnParamBit = 0;
            SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stLCDParamBp, stLCDParam, u32ChnParamBit);
        }
    }

    void SODScheduleHandle(int s32Chn)
    {
        static char s8Switch[MAX_CHN_NUM]{};
        if (false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_SOD))
        {
            return;
        }

        IpcSysJsonPara::OscParam_t stOSCParam[MAX_CHN_NUM], stOSCParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OSC, stOSCParam);
        rs_memcpy_s(stOSCParamBp, sizeof(stOSCParamBp), stOSCParam, sizeof(stOSCParam));

        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_SOD, s32Chn) && stOSCParam[s32Chn].ChnSwitch)
        {
            stOSCParam[s32Chn].ChnSwitch = 1;
        }
        else
        {
            stOSCParam[s32Chn].ChnSwitch = 0;
        }

        if (s8Switch[s32Chn] != stOSCParam[s32Chn].ChnSwitch)
        {
            stOSCParamBp[s32Chn].ChnSwitch = s8Switch[s32Chn];
            s8Switch[s32Chn] = stOSCParam[s32Chn].ChnSwitch;
            unsigned int u32ChnParamBit = 0;
            SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_OSC, stOSCParamBp, stOSCParam, u32ChnParamBit);
        }
    }

    void CCScheduleHandle(int s32Chn)
    {
        static char s8Switch[MAX_CHN_NUM]{};
        if (false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_CC))
        {
            return;
        }

        IpcSysJsonPara::PDFDCCParam_t stCCParam[MAX_CHN_NUM], stCCParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, stCCParam);
        rs_memcpy_s(stCCParamBp, sizeof(stCCParamBp), stCCParam, sizeof(stCCParam));

        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_CC, s32Chn) && stCCParam[s32Chn].ChnSwitch)
        {
            stCCParam[s32Chn].ChnSwitch = 1;
        }
        else
        {
            stCCParam[s32Chn].ChnSwitch = 0;
        }

        if (s8Switch[s32Chn] != stCCParam[s32Chn].ChnSwitch)
        {
            stCCParamBp[s32Chn].ChnSwitch = s8Switch[s32Chn];
            s8Switch[s32Chn] = stCCParam[s32Chn].ChnSwitch;
            unsigned int u32ChnParamBit = 0;
            SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CC, stCCParamBp, stCCParam, u32ChnParamBit);
        }
    }

    void HMScheduleHandle(int s32Chn)
    {
        static char s8Switch[MAX_CHN_NUM]{};
        if (false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_HEATMAP))
        {
            return;
        }

        IpcSysJsonPara::HeatMapParam_t stHMParam[MAX_CHN_NUM], stHMParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_HEATMAP, stHMParam);
        rs_memcpy_s(stHMParamBp, sizeof(stHMParamBp), stHMParam, sizeof(stHMParam));

        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_HM, s32Chn) && stHMParam[s32Chn].ChnSwitch)
        {
            stHMParam[s32Chn].ChnSwitch = 1;
        }
        else
        {
            stHMParam[s32Chn].ChnSwitch = 0;
        }

        if (s8Switch[s32Chn] != stHMParam[s32Chn].ChnSwitch)
        {
            stHMParamBp[s32Chn].ChnSwitch = s8Switch[s32Chn];
            s8Switch[s32Chn] = stHMParam[s32Chn].ChnSwitch;
            unsigned int u32ChnParamBit = 0;
            SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_HEATMAP, stHMParamBp, stHMParam, u32ChnParamBit);
        }
    }

    void ODScheduleHandle(int s32Chn)
    {
        static char s8Switch[MAX_CHN_NUM]{};
        if (false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_OD))
        {
            return;
        }

        IpcSysJsonPara::ODParam_t stODParam[MAX_CHN_NUM], stODParamBp[MAX_CHN_NUM];
        pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_ALARM_OD, stODParam);
        rs_memcpy_s(stODParamBp, sizeof(stODParam), stODParam, sizeof(stODParam));

        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_OD, s32Chn) && stODParam[s32Chn].ODSwitch)
        {
            stODParam[s32Chn].ODSwitch = 1;
        }
        else
        {
            stODParam[s32Chn].ODSwitch = 0;
        }

        if (s8Switch[s32Chn] != stODParam[s32Chn].ODSwitch)
        {
            stODParamBp[s32Chn].ODSwitch = s8Switch[s32Chn];
            s8Switch[s32Chn] = stODParam[s32Chn].ODSwitch;
            unsigned int u32ChnParamBit = 0;
            SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_OD, stODParamBp, stODParam, u32ChnParamBit);
        }
    }

    void CDScheduleHandle(int s32Chn)
    {
        static char s8Switch[MAX_CHN_NUM]{};
        if (false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_CD))
        {
            return;
        }

        IpcSysJsonPara::CDQDParam_t stCDParam[MAX_CHN_NUM], stCDParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDAREA, stCDParam);
        rs_memcpy_s(stCDParamBp, sizeof(stCDParamBp), stCDParam, sizeof(stCDParam));

        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_CD, s32Chn) && stCDParam[s32Chn].ChnSwitch)
        {
            stCDParam[s32Chn].ChnSwitch = 1;
        }
        else
        {
            stCDParam[s32Chn].ChnSwitch = 0;
        }

        if (s8Switch[s32Chn] != stCDParam[s32Chn].ChnSwitch)
        {
            stCDParamBp[s32Chn].ChnSwitch = s8Switch[s32Chn];
            s8Switch[s32Chn] = stCDParam[s32Chn].ChnSwitch;
            unsigned int u32ChnParamBit = 0;
            SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CROWDAREA, stCDParamBp, stCDParam, u32ChnParamBit);
        }
    }

    void QDScheduleHandle(int s32Chn)
    {
        static char s8Switch[MAX_CHN_NUM]{};
        if (false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_QD))
        {
            return;
        }

        IpcSysJsonPara::CDQDParam_t stQDParam[MAX_CHN_NUM], stQDParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDQUE, stQDParam);
        rs_memcpy_s(stQDParamBp, sizeof(stQDParamBp), stQDParam, sizeof(stQDParam));

        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_QD, s32Chn) && stQDParam[s32Chn].ChnSwitch)
        {
            stQDParam[s32Chn].ChnSwitch = 1;
        }
        else
        {
            stQDParam[s32Chn].ChnSwitch = 0;
        }

        if (s8Switch[s32Chn] != stQDParam[s32Chn].ChnSwitch)
        {
            stQDParamBp[s32Chn].ChnSwitch = s8Switch[s32Chn];
            s8Switch[s32Chn] = stQDParam[s32Chn].ChnSwitch;
            unsigned int u32ChnParamBit = 0;
            SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CROWDQUE, stQDParamBp, stQDParam, u32ChnParamBit);
        }
    }

    void LPDScheduleHandle(int s32Chn)
    {
        static char s8Switch[MAX_CHN_NUM]{};
        if (false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_LPD))
        {
            return;
        }

        IpcSysJsonPara::LPDParam_t stLPDParam[MAX_CHN_NUM], stLPDParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParam);
        rs_memcpy_s(stLPDParamBp, sizeof(stLPDParamBp), stLPDParam, sizeof(stLPDParam));

        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_LPD, s32Chn) && stLPDParam[s32Chn].ChnSwitch)
        {
            stLPDParam[s32Chn].ChnSwitch = 1;
        }
        else
        {
            stLPDParam[s32Chn].ChnSwitch = 0;
        }

        if (s8Switch[s32Chn] != stLPDParam[s32Chn].ChnSwitch)
        {
            stLPDParamBp[s32Chn].ChnSwitch = s8Switch[s32Chn];
            s8Switch[s32Chn] = stLPDParam[s32Chn].ChnSwitch;
            unsigned int u32ChnParamBit = 0;
            SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParamBp, stLPDParam, u32ChnParamBit);
        }
    }

    void RSDScheduleHandle(int s32Chn)
    {
        static char s8Switch[MAX_CHN_NUM]{};
        if (!pIpcJParmManage().getFuncSwitch()->SupportRSD || (s32Chn != 0))
        {
            return;
        }

        IpcSysJsonPara::RSDParam_t stRSDParam[MAX_CHN_NUM], stRSDParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_RSD, stRSDParam);
        rs_memcpy_s(stRSDParamBp, sizeof(stRSDParamBp), stRSDParam, sizeof(stRSDParam));

        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_RSD, s32Chn) && stRSDParam[s32Chn].ChnSwitch)
        {
            stRSDParam[s32Chn].ChnSwitch = 1;
        }
        else
        {
            stRSDParam[s32Chn].ChnSwitch = 0;
        }

        if (s8Switch[s32Chn] != stRSDParam[s32Chn].ChnSwitch)
        {
            stRSDParamBp[s32Chn].ChnSwitch = s8Switch[s32Chn];
            s8Switch[s32Chn] = stRSDParam[s32Chn].ChnSwitch;
            unsigned int u32ChnParamBit = 0;
            SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_RSD, stRSDParamBp, stRSDParam, u32ChnParamBit);
        }
    }

    void IntrusionScheduleHandle(int s32Chn)
    {
        static char s8Switch[MAX_CHN_NUM]{};
        if (false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_INTRUSION))
        {
            return;
        }

        IpcSysJsonPara::IntrusionParam_t stIntrusionParam[MAX_CHN_NUM], stIntrusionParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_INTRUSION, stIntrusionParam);
        rs_memcpy_s(stIntrusionParamBp, sizeof(stIntrusionParamBp), stIntrusionParam, sizeof(stIntrusionParam));

        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_INTRUSION, s32Chn) && stIntrusionParam[s32Chn].ChnSwitch)
        {
            stIntrusionParam[s32Chn].ChnSwitch = 1;
        }
        else
        {
            stIntrusionParam[s32Chn].ChnSwitch = 0;
        }

        if (s8Switch[s32Chn] != stIntrusionParam[s32Chn].ChnSwitch)
        {
            stIntrusionParamBp[s32Chn].ChnSwitch = s8Switch[s32Chn];
            s8Switch[s32Chn] = stIntrusionParam[s32Chn].ChnSwitch;
            unsigned int u32ChnParamBit = 0;
            SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_INTRUSION, stIntrusionParamBp, stIntrusionParam, u32ChnParamBit);
        }
    }

    void RegionEntranceScheduleHandle(int s32Chn)
    {
        static char s8Switch[MAX_CHN_NUM]{};
        if (false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_REGIONENTRANCE))
        {
            return;
        }

        IpcSysJsonPara::RegionEnterExitParam_t stRegionEntParam[MAX_CHN_NUM], stRegionEntParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE, stRegionEntParam);
        rs_memcpy_s(stRegionEntParamBp, sizeof(stRegionEntParamBp), stRegionEntParam, sizeof(stRegionEntParam));

        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_REGIONENTRANCE, s32Chn) && stRegionEntParam[s32Chn].ChnSwitch)
        {
            stRegionEntParam[s32Chn].ChnSwitch = 1;
        }
        else
        {
            stRegionEntParam[s32Chn].ChnSwitch = 0;
        }

        if (s8Switch[s32Chn] != stRegionEntParam[s32Chn].ChnSwitch)
        {
            stRegionEntParamBp[s32Chn].ChnSwitch = s8Switch[s32Chn];
            s8Switch[s32Chn] = stRegionEntParam[s32Chn].ChnSwitch;
            unsigned int u32ChnParamBit = 0;
            SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE, stRegionEntParamBp, stRegionEntParam, u32ChnParamBit);
        }
    }

    void RegionExitingScheduleHandle(int s32Chn)
    {
        static char s8Switch[MAX_CHN_NUM]{};
        if (false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_REGIONEXITING))
        {
            return;
        }

        IpcSysJsonPara::RegionEnterExitParam_t stRegionExtParam[MAX_CHN_NUM], stRegionExtParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_REGIONEXITING, stRegionExtParam);
        rs_memcpy_s(stRegionExtParamBp, sizeof(stRegionExtParamBp), stRegionExtParam, sizeof(stRegionExtParam));

        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_REGIONEXITING, s32Chn) && stRegionExtParam[s32Chn].ChnSwitch)
        {
            stRegionExtParam[s32Chn].ChnSwitch = 1;
        }
        else
        {
            stRegionExtParam[s32Chn].ChnSwitch = 0;
        }

        if (s8Switch[s32Chn] != stRegionExtParam[s32Chn].ChnSwitch)
        {
            stRegionExtParamBp[s32Chn].ChnSwitch = s8Switch[s32Chn];
            s8Switch[s32Chn] = stRegionExtParam[s32Chn].ChnSwitch;
            unsigned int u32ChnParamBit = 0;
            SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_REGIONEXITING, stRegionExtParamBp, stRegionExtParam, u32ChnParamBit);
        }
    }

    void MotionScheduleHandle(int s32Chn)
    {
        static char s8MdSwitch[MAX_CHN_NUM]{};
        static char s8SmdSwitch[MAX_CHN_NUM]{};

        if (false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_MD) &&
            false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_SMD))
        {
            return;
        }

        IpcSysJsonPara::MotionParam_t stMotionParam[MAX_CHN_NUM], stMotionParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParam);
        rs_memcpy_s(stMotionParamBp, sizeof(stMotionParam), stMotionParam, sizeof(stMotionParam));

        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_MOTION, s32Chn) && stMotionParam[s32Chn].MotionSwitch)
        {
            stMotionParam[s32Chn].MotionSwitch = 1;
        }
        else
        {
            stMotionParam[s32Chn].MotionSwitch = 0;
        }

        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_MOTION, s32Chn) && stMotionParam[s32Chn].SMDswitch)
        {
            stMotionParam[s32Chn].SMDswitch = 1;
        }
        else
        {
            stMotionParam[s32Chn].SMDswitch = 0;
        }

        if ((s8MdSwitch[s32Chn] != stMotionParam[s32Chn].MotionSwitch) || (s8SmdSwitch[s32Chn] != stMotionParam[s32Chn].SMDswitch))
        {
            stMotionParamBp[s32Chn].MotionSwitch = s8MdSwitch[s32Chn];
            s8MdSwitch[s32Chn] = stMotionParam[s32Chn].MotionSwitch;

            stMotionParamBp[s32Chn].SMDswitch = s8SmdSwitch[s32Chn];
            s8SmdSwitch[s32Chn] = stMotionParam[s32Chn].SMDswitch;

            unsigned int u32ChnParamBit = 0;
            SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParamBp, stMotionParam, u32ChnParamBit);
        }
    }

    void SoundScheduleHandle(int s32Chn)
    {
        static char s8Switch[MAX_CHN_NUM]{};
        if (!pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable || (s32Chn != 0))
        {
            return;
        }

        IpcSysJsonPara::SoundDetectionParam_t stSDParam[MAX_CHN_NUM], stSDParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SOUND_DETECTION, stSDParam);
        rs_memcpy_s(stSDParamBp, sizeof(stSDParam), stSDParam, sizeof(stSDParam));

        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_SOUND, s32Chn) && stSDParam[s32Chn].AudioAlarmSwitch)
        {
            stSDParam[s32Chn].AudioAlarmSwitch = 1;
        }
        else
        {
            stSDParam[s32Chn].AudioAlarmSwitch = 0;
        }

        if (s8Switch[s32Chn] != stSDParam[s32Chn].AudioAlarmSwitch)
        {
            stSDParamBp[s32Chn].AudioAlarmSwitch = s8Switch[s32Chn];
            s8Switch[s32Chn] = stSDParam[s32Chn].AudioAlarmSwitch;
            unsigned int u32ChnParamBit = 0;
            SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SOUND_DETECTION, stSDParamBp, stSDParam, u32ChnParamBit);
        }
    }

#ifdef _SUPPORT_THERMAL_
    void FireDetectionScheduleHandle()
    {
        static char s8Switch = 0;

        IpcSysJsonPara::FireDetectionParam_t stFireParam, stFireParamBp;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FIRE, stFireParam);
        rs_memcpy_s(&stFireParamBp, sizeof(stFireParamBp), &stFireParam, sizeof(stFireParam));

        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_FIRE, 1) && stFireParam.ChnSwitch)
        {
            stFireParam.ChnSwitch = 1;
        }
        else
        {
            stFireParam.ChnSwitch = 0;
        }

        if (s8Switch != stFireParam.ChnSwitch)
        {
            stFireParamBp.ChnSwitch = s8Switch;
            s8Switch = stFireParam.ChnSwitch;
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_FIRE, &stFireParamBp, &stFireParam);
        }
    }

    void MeasureScheduleHandle()
    {
        static char s8Switch = 0;

        IpcSysJsonPara::MeasureParam_t stMeasureParam, stMeasureParamBp;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MEASURE, stMeasureParam);
        rs_memcpy_s(&stMeasureParamBp, sizeof(stMeasureParamBp), &stMeasureParam, sizeof(stMeasureParam));

        if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_MEASURE, 1) && stMeasureParam.ChnSwitch)
        {
            stMeasureParam.ChnSwitch = 1;
        }
        else
        {
            stMeasureParam.ChnSwitch = 0;
        }

        if (s8Switch != stMeasureParam.ChnSwitch)
        {
            stMeasureParamBp.ChnSwitch = s8Switch;
            s8Switch = stMeasureParam.ChnSwitch;
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MEASURE, &stMeasureParamBp, &stMeasureParam);
        }
    }
#endif

	void DisarmingScheduleHandle(int s32Chn)
	{
		static char s8Switch[MAX_CHN_NUM]{};
		const IpcSysJsonPara::FuncSwitch_t *cpstFuncSwitch = pIpcJParmManage().getFuncSwitch();
		
		IpcSysJsonPara::OSDParam_t OsdPram[MAX_CHN_NUM][MAX_OSD_NUM], OsdPramBp[MAX_CHN_NUM][MAX_OSD_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, OsdPram);
		rs_memcpy_s(OsdPramBp, sizeof(OsdPram), OsdPram, sizeof(OsdPram));

		if (DisarmManage::Instance()->CheckPrivacyMode(s32Chn))
		{
			OsdPram[s32Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch = true;
		}
        else if (false == DisarmManage::Instance()->CheckNvrDisarm())
        {
            OsdPram[s32Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch = false;
        }

		if (s8Switch[s32Chn] != OsdPram[s32Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch && false == DisarmManage::Instance()->CheckNvrDisarm())
		{
#if defined(__PLATFORM_NT9852X__)//chao guang jiao:98529
			if(pIpcJParmManage().getFuncSwitch()->CGJFlag && cpstFuncSwitch->SupportInprivateMode)
			{
	            bool isopen = false;
#ifdef _SUPPORT_PIC_PRIVACY_
				if(OsdPram[0][OSD_CHN_PRIVACY_PIC].OSDSwitch !=OsdPramBp[0][OSD_CHN_PRIVACY_PIC].OSDSwitch)
				{
					isopen = true;
				}
#endif
	            MainThread::Instance()->DillwithCGJCOVER(isopen);
			}
#endif

			OsdPramBp[s32Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch = s8Switch[s32Chn];
			s8Switch[s32Chn] = OsdPram[s32Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch;
			
			unsigned int u32ChnParamBit = 0;
			SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
			SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, OsdPram, u32ChnParamBit, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_LIVE_OSD, OsdPramBp, OsdPram, u32ChnParamBit, false);
		}
	}

	void PirScheduleHandle(int s32Chn)
	{
		static char s8Switch[MAX_CHN_NUM]{};
		if (!pIpcJParmManage().getFuncSwitch()->PirEnable)
		{
			return;
		}

		IpcSysJsonPara::MotionPirParam_t stPirParam[MAX_CHN_NUM], stPirParamBp[MAX_CHN_NUM];
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, stPirParam);
		rs_memcpy_s(stPirParamBp, sizeof(stPirParam), stPirParam, sizeof(stPirParam));

		if (pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_PIR, s32Chn) && stPirParam[s32Chn].MotionPirSwitch)
		{
			stPirParam[s32Chn].MotionPirSwitch = 1;
		}
		else
		{
			stPirParam[s32Chn].MotionPirSwitch = 0;
		}

		if (s8Switch[s32Chn] != stPirParam[s32Chn].MotionPirSwitch)
		{
			stPirParamBp[s32Chn].MotionPirSwitch = s8Switch[s32Chn];
			s8Switch[s32Chn] = stPirParam[s32Chn].MotionPirSwitch;
			unsigned int u32ChnParamBit = 0;
			SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, stPirParamBp, stPirParam, u32ChnParamBit);
		}
	}

    void DealEventFuncSwitch(int s32Chn)
    {
        FDScheduleHandle(s32Chn);
        PVDScheduleHandle(s32Chn);
        MULTITYPEScheduleHandle(s32Chn);
        PIDScheduleHandle(s32Chn);
        LCDScheduleHandle(s32Chn);
        SODScheduleHandle(s32Chn);
        CCScheduleHandle(s32Chn);
        ODScheduleHandle(s32Chn);
        CDScheduleHandle(s32Chn);
        QDScheduleHandle(s32Chn);
        LPDScheduleHandle(s32Chn);
        IntrusionScheduleHandle(s32Chn);
        RegionEntranceScheduleHandle(s32Chn);
        RegionExitingScheduleHandle(s32Chn);
        MotionScheduleHandle(s32Chn);
        SoundScheduleHandle(s32Chn);
        DisarmingScheduleHandle(s32Chn);
        PirScheduleHandle(s32Chn);

        
        if (s32Chn == 0)
        {
            RSDScheduleHandle(s32Chn);
        }

#ifdef _SUPPORT_THERMAL_
        if (s32Chn == 1)
        {
            FireDetectionScheduleHandle();
            MeasureScheduleHandle();
        }
#endif
    }

    void *EventFuncSchedule::CheckEventFuncScheduleThread(void *para)
    {
        prctl(PR_SET_NAME, (unsigned long)"CheckEventFuncScheduleThread", 0, 0, 0);

        while (1)
        {
            for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; ++s32Chn)
            {
                DealEventFuncSwitch(s32Chn);
            }

            sleep(1);
        }

        return NULL;
    }
}
