#include "ai_func_schedule.h"
#include "mainthread.h"
#include "intelligent.h"
#include "rsapplyparams.h"
#include "json_param_manage.h"

bool AIFuncSchedule::InitAIFuncSchedule()
{
	if (CreateDetachedThread(CheckAIFuncScheduleThread, this) < 0)
	{
		CDEBUG(DBG_COLOR_RED, "create AIFuncSchedule thread failed");
		return false;
	}

    return true;
}

bool IsAiFuncScheduleOpen(int s32Chn)
{
    const IpcSysJsonPara::AIFuncSchedParam_t* pstAIFuncScheduleParam = NULL;
    GetStructPtrM(pstAIFuncScheduleParam, IpcSysJsonPara::AIFuncSchedParam_t, IpcSysJsonPara::TYPE_AIFUNC_SCHEDULE);
    return (pstAIFuncScheduleParam[s32Chn].Switch == 1) ? true : false;
}

#ifdef _SUPPORT_THERMAL_
bool IsThermalFuncScheduleOpen()
{
    const IpcSysJsonPara::AIFuncSchedParam_t* pstAIFuncScheduleParam = NULL;
    GetStructPtrM(pstAIFuncScheduleParam, IpcSysJsonPara::AIFuncSchedParam_t, IpcSysJsonPara::TYPE_AIFUNC_SCHEDULE);
	return (pstAIFuncScheduleParam[1].ThermalSwitch == 1) ? true : false;
}
#endif

/**
 
 
 
 */
void CloseMutexFunc(unsigned int channel, unsigned int u32Type)
{
    std::map<int, int> mapMutualValue = CIntelligent::Instance()->GetMutualValue(channel, (INT_CONTROL_TYPE_E)u32Type);
	unsigned int u32ChnParamBit = 0 ;
	SET_BIT_UNINT(&u32ChnParamBit, channel);
    if(mapMutualValue.size())
    {
		IpcSysJsonPara::PerimeterParam_t stPidParam[MAX_CHN_NUM] {}, stPidParamBp[MAX_CHN_NUM] {};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPidParam);
		rs_memcpy_s(stPidParamBp, sizeof(stPidParam), stPidParam, sizeof(stPidParam));

        IpcSysJsonPara::IntrusionParam_t stIntrusionParam[MAX_CHN_NUM] {}, stIntrusionParamBp[MAX_CHN_NUM] {};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_INTRUSION, stIntrusionParam);
		rs_memcpy_s(stIntrusionParamBp, sizeof(stIntrusionParamBp), stIntrusionParam, sizeof(stIntrusionParam));

        IpcSysJsonPara::RegionEnterExitParam_t stEntranceParam[MAX_CHN_NUM] {}, stEntranceParamBp[MAX_CHN_NUM] {};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE, stEntranceParam);
		rs_memcpy_s(stEntranceParamBp, sizeof(stEntranceParamBp), stEntranceParam, sizeof(stEntranceParam));

        IpcSysJsonPara::RegionEnterExitParam_t stExitingParam[MAX_CHN_NUM] {}, stExitingParamBp[MAX_CHN_NUM] {};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_REGIONEXITING, stExitingParam);
		rs_memcpy_s(stExitingParamBp, sizeof(stExitingParamBp), stExitingParam, sizeof(stExitingParam));

		IpcSysJsonPara::PerimeterLineParam_t stLcdParam[MAX_CHN_NUM] {}, stLcdParamBp[MAX_CHN_NUM] {};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stLcdParam);
		rs_memcpy_s(stLcdParamBp, sizeof(stLcdParamBp), stLcdParam, sizeof(stLcdParam));

		IpcSysJsonPara::OscParam_t stSodParam[MAX_CHN_NUM] {}, stSodParamBp[MAX_CHN_NUM] {};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OSC, stSodParam);
		rs_memcpy_s(stSodParamBp, sizeof(stSodParam), stSodParam, sizeof(stSodParam));

		IpcSysJsonPara::PDFDCCParam_t stPdParam[MAX_CHN_NUM] {}, stPdParamBp[MAX_CHN_NUM] {};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PD, stPdParam);
		rs_memcpy_s(stPdParamBp, sizeof(stPdParam), stPdParam, sizeof(stPdParam));

		IpcSysJsonPara::MultiTypeRecParam_t stMtrParam[MAX_CHN_NUM] {}, stMtrParamBp[MAX_CHN_NUM] {};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MULTITYPE, stMtrParam);
		rs_memcpy_s(stMtrParamBp, sizeof(stMtrParam), stMtrParam, sizeof(stMtrParam));

		IpcSysJsonPara::PDFDCCParam_t stFdParam[MAX_CHN_NUM] {}, stFdParamBp[MAX_CHN_NUM] {};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFdParam);
		rs_memcpy_s(stFdParamBp, sizeof(stFdParam), stFdParam, sizeof(stFdParam));

		IpcSysJsonPara::PDFDCCParam_t stCcParam[MAX_CHN_NUM] {}, stCcParamBp[MAX_CHN_NUM] {};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, stCcParam);
		rs_memcpy_s(stCcParamBp, sizeof(stCcParam), stCcParam, sizeof(stCcParam));

		IpcSysJsonPara::CDQDParam_t stCdParam[MAX_CHN_NUM] {}, stCdParamBp[MAX_CHN_NUM] {};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDAREA, stCdParam);
        rs_memcpy_s(stCdParamBp, sizeof(stCdParam), stCdParam, sizeof(stCdParam));

        IpcSysJsonPara::CDQDParam_t stQdParam[MAX_CHN_NUM] {}, stQdParamBp[MAX_CHN_NUM] {};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDQUE, stQdParam);
        rs_memcpy_s(stQdParamBp, sizeof(stQdParam), stQdParam, sizeof(stQdParam));

        IpcSysJsonPara::LPDParam_t stLpdParam[MAX_CHN_NUM] {}, stLpdParamBp[MAX_CHN_NUM] {};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_LPD, stLpdParam);
        rs_memcpy_s(stLpdParamBp, sizeof(stLpdParam), stLpdParam, sizeof(stLpdParam));
		
        for(auto iter = mapMutualValue.begin(); iter != mapMutualValue.end(); iter++)
    	{
    	    int s32Chn = iter->first;
    	    int s32MutualValue = iter->second;
    		
    		if(CHK_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_PID) && \
                CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_PID) && \
                stPidParam[s32Chn].ChnSwitch)
    		{
    			stPidParam[s32Chn].ChnSwitch = 0;
    		}

            if(CHK_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_INTRUSION) && \
                CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_INTRUSION) && \
                stIntrusionParam[s32Chn].ChnSwitch)
    		{
    			stIntrusionParam[s32Chn].ChnSwitch = 0;
    		}

            if(CHK_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONENTRANCE) && \
                CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_REGIONENTRANCE) && \
                stEntranceParam[s32Chn].ChnSwitch)
    		{
    			stEntranceParam[s32Chn].ChnSwitch = 0;
    		}

            if(CHK_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_REGIONEXITING) && \
                CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_REGIONEXITING) && \
                stExitingParam[s32Chn].ChnSwitch)
    		{
    			stExitingParam[s32Chn].ChnSwitch = 0;
    		}
    		
    		if(CHK_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LCD) && \
                CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_LCD) && \
                stLcdParam[s32Chn].ChnSwitch)
    		{
				stLcdParam[s32Chn].ChnSwitch = 0;
    		}
    		
    		if(CHK_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_SOD) && \
                CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_SOD) && \
                stSodParam[s32Chn].ChnSwitch)
    		{
				stSodParam[s32Chn].ChnSwitch = 0;
    		}
    		
    		if(CHK_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLPD) && \
                CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_DLPD) && \
                stPdParam[s32Chn].ChnSwitch)
    		{
                stPdParam[s32Chn].ChnSwitch = 0;
    		}
						
			if(CHK_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_MULTITYPE) && \
                CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_MULTITYPE) && \
                stMtrParam[s32Chn].ChnSwitch)
    		{
                stMtrParam[s32Chn].ChnSwitch = 0;
    		}
    		
    		if(CHK_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_DLFD) && \
                CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_DLFD) && \
                stFdParam[s32Chn].ChnSwitch)
    		{
                stFdParam[s32Chn].ChnSwitch = 0;
    		}
    		
    		if(CHK_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CC) && \
                CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_CC) && \
                stCcParam[s32Chn].ChnSwitch)
    		{
                stCcParam[s32Chn].ChnSwitch = 0;
    		}
    		
    		if(CHK_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_CD) && \
                CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_CD) && \
                stCdParam[s32Chn].ChnSwitch)
    		{
                stCdParam[s32Chn].ChnSwitch = 0;
    		}
    		
    		if(CHK_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_QD) && \
                CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_QD) && \
                stQdParam[s32Chn].ChnSwitch)
    		{
                stQdParam[s32Chn].ChnSwitch = 0;
    		}

    		if(CHK_BIT_UNINT(&s32MutualValue, E_INT_CONTROL_LPD) && \
                CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_LPD) && \
                stLpdParam[s32Chn].ChnSwitch)
    		{
                stLpdParam[s32Chn].ChnSwitch = 0;
    		}
    	}

    	if(memcmp(stPidParam, stPidParamBp, sizeof(stPidParam)))
        {
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPidParam, u32ChnParamBit, false);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPidParamBp, stPidParam, u32ChnParamBit);
        }

        if(memcmp(stIntrusionParam, stIntrusionParamBp, sizeof(stIntrusionParam)))
        {
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_INTRUSION, stIntrusionParam, u32ChnParamBit, false);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_INTRUSION, stIntrusionParamBp, stIntrusionParam, u32ChnParamBit);
        }

        if(memcmp(stEntranceParam, stEntranceParamBp, sizeof(stEntranceParam)))
        {
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE, stEntranceParam, u32ChnParamBit, false);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE, stEntranceParamBp, stEntranceParam, u32ChnParamBit);
        }

        if(memcmp(stExitingParam, stExitingParamBp, sizeof(stExitingParam)))
        {
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_REGIONEXITING, stExitingParam, u32ChnParamBit, false);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_REGIONEXITING, stExitingParamBp, stExitingParam, u32ChnParamBit);
        }

        if(memcmp(stLcdParam, stLcdParamBp, sizeof(stLcdParam)))
        {
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stLcdParam, u32ChnParamBit, false);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stLcdParamBp, stLcdParam, u32ChnParamBit);
        }

        if(memcmp(stSodParam, stSodParamBp, sizeof(stSodParam)))
		{
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OSC, stSodParam, u32ChnParamBit, false);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_OSC, stSodParamBp, stSodParam, u32ChnParamBit);
		}

		if(memcmp(stPdParam, stPdParamBp, sizeof(stPdParam)))
		{
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PD, stPdParam, u32ChnParamBit, false);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PD, stPdParamBp, stPdParam, u32ChnParamBit);
		}

		if(memcmp(stMtrParam, stMtrParamBp, sizeof(stMtrParam)))
		{
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MULTITYPE, stMtrParam, u32ChnParamBit, false);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MULTITYPE, stMtrParamBp, stMtrParam, u32ChnParamBit);
		}

		if(memcmp(stFdParam, stFdParamBp, sizeof(stFdParam)))
		{
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFdParam, u32ChnParamBit, false);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_FD, stFdParamBp, stFdParam, u32ChnParamBit);
		}

		if(memcmp(stCcParam, stCcParamBp, sizeof(stCcParam)))
		{
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, stCcParam, u32ChnParamBit, false);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CC, stCcParamBp, stCcParam, u32ChnParamBit);
		}

		if(memcmp(stCdParam, stCdParamBp, sizeof(stCdParam)))
		{
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDAREA, stCdParam, u32ChnParamBit, false);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CROWDAREA, stCdParamBp, stCdParam, u32ChnParamBit);
		}

		if(memcmp(stQdParam, stQdParamBp, sizeof(stQdParam)))
		{
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDQUE, stQdParam, u32ChnParamBit, false);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CROWDQUE, stQdParamBp, stQdParam, u32ChnParamBit);
		}

		if(memcmp(stLpdParam, stLpdParamBp, sizeof(stLpdParam)))
		{
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_LPD, stLpdParam, u32ChnParamBit, false);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_LPD, stLpdParamBp, stLpdParam, u32ChnParamBit);
		}

    #ifdef _SDK_NT98529_
        if(CIntelligent::Instance()->NeedHandleIntFps(channel))
        {
            CIntelligent::Instance()->HandleIntFps(channel);
        }
    #endif
    }
}

void FDScheduleHandle(int s32Chn)
{
    if(false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_DLFD))
    {
        return;
    }

	IpcSysJsonPara::PDFDCCParam_t stFdParam[MAX_CHN_NUM], stFdParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFdParam);
	rs_memcpy_s(stFdParamBp, sizeof(stFdParamBp), stFdParam, sizeof(stFdParam));

    if(pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_FD, s32Chn) && \
        (stFdParam[s32Chn].PrivacyAgreement != 2))
	{
		stFdParam[s32Chn].ChnSwitch = 1;
	}
	else
	{
		stFdParam[s32Chn].ChnSwitch = 0;
	}

	if(stFdParam[s32Chn].ChnSwitch != stFdParamBp[s32Chn].ChnSwitch)
	{
        if(stFdParam[s32Chn].ChnSwitch)
        {
		    CloseMutexFunc(s32Chn, E_INT_CONTROL_DLFD);
        }

		#if defined(__RS_DOME__)
		if(pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
		{
			
			if((stFdParam[s32Chn].pdfd.RuleKind == 1) || \
                (stFdParam[s32Chn].Scene && stFdParam[s32Chn].pdfd.RuleKind == 0))
			{
				
				if(stFdParam[s32Chn].ChnSwitch)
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

	if(memcmp(stFdParam, stFdParamBp, sizeof(stFdParam)))
	{
        unsigned int u32ChnParamBit = 0;
        SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFdParam, u32ChnParamBit, false);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_FD, stFdParamBp, stFdParam, u32ChnParamBit);
	}
}

void PVDScheduleHandle(int s32Chn)
{
    if(false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_DLPD))
    {
        return;
    }

	IpcSysJsonPara::PDFDCCParam_t stPdParam[MAX_CHN_NUM], stPdParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PD, stPdParam);
	rs_memcpy_s(stPdParamBp, sizeof(stPdParamBp), stPdParam, sizeof(stPdParam));

    if(pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::TYPE_ALARM_PD, s32Chn))
	{
		stPdParam[s32Chn].ChnSwitch = 1;
	}
	else
	{
		stPdParam[s32Chn].ChnSwitch = 0;
	}

	if(stPdParam[s32Chn].ChnSwitch != stPdParamBp[s32Chn].ChnSwitch)
	{
        if(stPdParam[s32Chn].ChnSwitch)
        {
		    CloseMutexFunc(s32Chn, E_INT_CONTROL_DLPD);
        }

    #if defined(__RS_DOME__)
		if(pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
		{
            
            if(stPdParam[s32Chn].ChnSwitch)
            {
                CIntfDomeManage::Instance()->CtrlDomePrivatePoint(PTZ_PRIVATE_POINTCTRL_SET, 25);
            }
            else
            {
                CIntfDomeManage::Instance()->CtrlDomePrivatePoint(PTZ_PRIVATE_POINTCTRL_DELETE, 25);
            }

            
            if(stPdParam[s32Chn].Scene == 1)
            {
				MainThread::Instance()->IntelligentPositionRefresh(IpcSysJsonPara::TYPE_ALARM_PD, stPdParam);
			}
		
			
			MainThread::Instance()->InspectAutoTrack(true);


		}
    #endif
	}

	if(memcmp(stPdParam, stPdParamBp, sizeof(stPdParam)))
	{
        unsigned int u32ChnParamBit = 0;
        SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PD, stPdParam, u32ChnParamBit, false);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PD, stPdParamBp, stPdParam, u32ChnParamBit);
	}

	#if defined(__RS_DOME__)
		
		if(pIpcJParmManage().getFuncSwitch()->SupportTracking)
		{
			MainThread::Instance()->InspectAutoTrack(true);
		}
	#endif	
}

void MTRScheduleHandle(int s32Chn)
{
    if(false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_MULTITYPE))
    {
        return;
    }

	IpcSysJsonPara::MultiTypeRecParam_t stMtrParam[MAX_CHN_NUM], stMtrParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MULTITYPE, stMtrParam);
	rs_memcpy_s(stMtrParamBp, sizeof(stMtrParamBp), stMtrParam, sizeof(stMtrParam));

    if(pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::TYPE_ALARM_MULTITYPE, s32Chn))
	{
		stMtrParam[s32Chn].ChnSwitch = 1;
	}
	else
	{
		stMtrParam[s32Chn].ChnSwitch = 0;
	}

	if(stMtrParam[s32Chn].ChnSwitch != stMtrParamBp[s32Chn].ChnSwitch)
	{
        if(stMtrParam[s32Chn].ChnSwitch)
        {
		    CloseMutexFunc(s32Chn, E_INT_CONTROL_MULTITYPE);
        }
	}

	if(memcmp(stMtrParam, stMtrParamBp, sizeof(stMtrParam)))
	{
        unsigned int u32ChnParamBit = 0;
        SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MULTITYPE, stMtrParam, u32ChnParamBit, false);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MULTITYPE, stMtrParamBp, stMtrParam, u32ChnParamBit);
	}
}

void PIDScheduleHandle(int s32Chn)
{
	if(false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_PID))
    {
        return;
    }

	IpcSysJsonPara::PerimeterParam_t stPIDParam[MAX_CHN_NUM], stPIDParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPIDParam);
	rs_memcpy_s(stPIDParamBp, sizeof(stPIDParamBp), stPIDParam, sizeof(stPIDParam));

    if(pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_PID, s32Chn))
	{
		stPIDParam[s32Chn].ChnSwitch = 1;
	}
	else
	{
		stPIDParam[s32Chn].ChnSwitch = 0;
	}

	if((stPIDParam[s32Chn].ChnSwitch != stPIDParamBp[s32Chn].ChnSwitch) && stPIDParam[s32Chn].ChnSwitch)
	{
        CloseMutexFunc(s32Chn, E_INT_CONTROL_PID);
	}

	if(memcmp(stPIDParam, stPIDParamBp, sizeof(stPIDParam)))
	{
        unsigned int u32ChnParamBit = 0;
        SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPIDParam, u32ChnParamBit, false);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPIDParamBp, stPIDParam, u32ChnParamBit);
	}
}

void LCDScheduleHandle(int s32Chn)
{
	if(false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_LCD))
    {
        return;
    }

	IpcSysJsonPara::PerimeterLineParam_t stLCDParam[MAX_CHN_NUM], stLCDParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stLCDParam);
	rs_memcpy_s(stLCDParamBp, sizeof(stLCDParamBp), stLCDParam, sizeof(stLCDParam));

    if(pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_LCD, s32Chn))
	{
		stLCDParam[s32Chn].ChnSwitch = 1;
	}
	else
	{
		stLCDParam[s32Chn].ChnSwitch = 0;
	}

	if((stLCDParam[s32Chn].ChnSwitch != stLCDParamBp[s32Chn].ChnSwitch) && stLCDParam[s32Chn].ChnSwitch)
	{
        CloseMutexFunc(s32Chn, E_INT_CONTROL_LCD);
	}

	if(memcmp(stLCDParam, stLCDParamBp, sizeof(stLCDParam)))
	{
        unsigned int u32ChnParamBit = 0;
        SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stLCDParam, u32ChnParamBit, false);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stLCDParamBp, stLCDParam, u32ChnParamBit);
	}
}

void SODScheduleHandle(int s32Chn)
{
    if(false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_SOD))
    {
        return;
    }

	IpcSysJsonPara::OscParam_t stOSCParam[MAX_CHN_NUM], stOSCParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OSC, stOSCParam);
	rs_memcpy_s(stOSCParamBp, sizeof(stOSCParamBp), stOSCParam, sizeof(stOSCParam));

    if(pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_SOD, s32Chn))
	{
		stOSCParam[s32Chn].ChnSwitch = 1;
	}
	else
	{
		stOSCParam[s32Chn].ChnSwitch = 0;
	}

	if((stOSCParam[s32Chn].ChnSwitch != stOSCParamBp[s32Chn].ChnSwitch) && stOSCParam[s32Chn].ChnSwitch)
	{
        CloseMutexFunc(s32Chn, E_INT_CONTROL_SOD);
	}

	if(memcmp(stOSCParam, stOSCParamBp, sizeof(stOSCParam)))
	{
        unsigned int u32ChnParamBit = 0;
        SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OSC, stOSCParam, u32ChnParamBit, false);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_OSC, stOSCParamBp, stOSCParam, u32ChnParamBit);
	}
}

void CCScheduleHandle(int s32Chn)
{
	if(false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_CC))
    {
        return;
    }

	IpcSysJsonPara::PDFDCCParam_t stCCParam[MAX_CHN_NUM], stCCParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, stCCParam);
	rs_memcpy_s(stCCParamBp, sizeof(stCCParamBp), stCCParam, sizeof(stCCParam));

    if(pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_CC, s32Chn))
	{
		stCCParam[s32Chn].ChnSwitch = 1;
	}
	else
	{
		stCCParam[s32Chn].ChnSwitch = 0;
	}

	if((stCCParam[s32Chn].ChnSwitch != stCCParamBp[s32Chn].ChnSwitch) && stCCParam[s32Chn].ChnSwitch)
	{
        CloseMutexFunc(s32Chn, E_INT_CONTROL_CC);
	}

	if(memcmp(stCCParam, stCCParamBp, sizeof(stCCParam)))
	{
        unsigned int u32ChnParamBit = 0;
        SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, stCCParam, u32ChnParamBit, false);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CC, stCCParamBp, stCCParam, u32ChnParamBit);
	}
}

void HMScheduleHandle(int s32Chn)
{
	if(false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_HEATMAP))
    {
        return;
    }

	IpcSysJsonPara::HeatMapParam_t stHMParam[MAX_CHN_NUM], stHMParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_HEATMAP, stHMParam);
	rs_memcpy_s(stHMParamBp, sizeof(stHMParamBp), stHMParam, sizeof(stHMParam));

    if(pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_HM, s32Chn))
	{
		stHMParam[s32Chn].ChnSwitch = 1;
	}
	else
	{
		stHMParam[s32Chn].ChnSwitch = 0;
	}

	if((stHMParam[s32Chn].ChnSwitch != stHMParamBp[s32Chn].ChnSwitch) && stHMParam[s32Chn].ChnSwitch)
	{
        CloseMutexFunc(s32Chn, E_INT_CONTROL_HEATMAP);
	}

	if(memcmp(stHMParam, stHMParamBp, sizeof(stHMParam)))
	{
        unsigned int u32ChnParamBit = 0;
        SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_HEATMAP, stHMParam, u32ChnParamBit, false);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_HEATMAP, stHMParamBp, stHMParam, u32ChnParamBit);
	}
}

void CDScheduleHandle(int s32Chn)
{
    if(false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_CD))
    {
        return;
    }

	IpcSysJsonPara::CDQDParam_t stCDParam[MAX_CHN_NUM], stCDParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDAREA, stCDParam);
	rs_memcpy_s(stCDParamBp, sizeof(stCDParamBp), stCDParam, sizeof(stCDParam));

    if(pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_CD, s32Chn))
	{
		stCDParam[s32Chn].ChnSwitch = 1;
	}
	else
	{
		stCDParam[s32Chn].ChnSwitch = 0;
	}

	if((stCDParam[s32Chn].ChnSwitch != stCDParamBp[s32Chn].ChnSwitch) && stCDParam[s32Chn].ChnSwitch)
	{
        CloseMutexFunc(s32Chn, E_INT_CONTROL_CD);
	}

	if(memcmp(stCDParam, stCDParamBp, sizeof(stCDParam)))
	{
        unsigned int u32ChnParamBit = 0;
        SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDAREA, stCDParam, u32ChnParamBit, false);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CROWDAREA, stCDParamBp, stCDParam, u32ChnParamBit);
	}
}

void QDScheduleHandle(int s32Chn)
{
	if(false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_QD))
    {
        return;
    }

	IpcSysJsonPara::CDQDParam_t stQDParam[MAX_CHN_NUM], stQDParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDQUE, stQDParam);
	rs_memcpy_s(stQDParamBp, sizeof(stQDParamBp), stQDParam, sizeof(stQDParam));

    if(pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_QD, s32Chn))
	{
		stQDParam[s32Chn].ChnSwitch = 1;
	}
	else
	{
		stQDParam[s32Chn].ChnSwitch = 0;
	}

	if((stQDParam[s32Chn].ChnSwitch != stQDParamBp[s32Chn].ChnSwitch) && stQDParam[s32Chn].ChnSwitch)
	{
        CloseMutexFunc(s32Chn, E_INT_CONTROL_QD);
	}

	if(memcmp(stQDParam, stQDParamBp, sizeof(stQDParam)))
	{
        unsigned int u32ChnParamBit = 0;
        SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDQUE, stQDParam, u32ChnParamBit, false);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CROWDQUE, stQDParamBp, stQDParam, u32ChnParamBit);
	}
}

void LPDScheduleHandle(int s32Chn)
{
	if(false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_LPD))
    {
        return;
    }

	IpcSysJsonPara::LPDParam_t stLPDParam[MAX_CHN_NUM], stLPDParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParam);
	rs_memcpy_s(stLPDParamBp, sizeof(stLPDParamBp), stLPDParam, sizeof(stLPDParam));

    if(pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_LPD, s32Chn))
	{
		stLPDParam[s32Chn].ChnSwitch = 1;
	}
	else
	{
		stLPDParam[s32Chn].ChnSwitch = 0;
	}

	if((stLPDParam[s32Chn].ChnSwitch != stLPDParamBp[s32Chn].ChnSwitch) && stLPDParam[s32Chn].ChnSwitch)
	{
        CloseMutexFunc(s32Chn, E_INT_CONTROL_LPD);
	}

	if(memcmp(stLPDParam, stLPDParamBp, sizeof(stLPDParam)))
	{
        unsigned int u32ChnParamBit = 0;
        SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParam, u32ChnParamBit, false);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParamBp, stLPDParam, u32ChnParamBit);
	}
}

void RSDScheduleHandle(int s32Chn)
{
	if(!pIpcJParmManage().getFuncSwitch()->SupportRSD || (s32Chn != 0))
    {
        return;
    }

	IpcSysJsonPara::RSDParam_t stRSDParam[MAX_CHN_NUM], stRSDParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_RSD, stRSDParam);
	rs_memcpy_s(stRSDParamBp, sizeof(stRSDParamBp), stRSDParam, sizeof(stRSDParam));

    if(pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_RSD, s32Chn))
	{
		stRSDParam[s32Chn].ChnSwitch = 1;
	}
	else
	{
		stRSDParam[s32Chn].ChnSwitch = 0;
	}

	if(memcmp(stRSDParam, stRSDParamBp, sizeof(stRSDParam)))
	{
        unsigned int u32ChnParamBit = 0;
        SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_RSD, stRSDParam, u32ChnParamBit, false);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_RSD, stRSDParamBp, stRSDParam, u32ChnParamBit);
	}
}

void IntrusionScheduleHandle(int s32Chn)
{
	if(false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_INTRUSION))
    {
        return;
    }

	IpcSysJsonPara::IntrusionParam_t stIntrusionParam[MAX_CHN_NUM], stIntrusionParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_INTRUSION, stIntrusionParam);
	rs_memcpy_s(stIntrusionParamBp, sizeof(stIntrusionParamBp), stIntrusionParam, sizeof(stIntrusionParam));

    if(pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_INTRUSION, s32Chn))
	{
		stIntrusionParam[s32Chn].ChnSwitch = 1;
	}
	else
	{
		stIntrusionParam[s32Chn].ChnSwitch = 0;
	}

	if((stIntrusionParam[s32Chn].ChnSwitch != stIntrusionParamBp[s32Chn].ChnSwitch) && stIntrusionParam[s32Chn].ChnSwitch)
	{
        CloseMutexFunc(s32Chn, E_INT_CONTROL_INTRUSION);
	}

	if(memcmp(stIntrusionParam, stIntrusionParamBp, sizeof(stIntrusionParam)))
	{
        unsigned int u32ChnParamBit = 0;
        SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_INTRUSION, stIntrusionParam, u32ChnParamBit, false);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_INTRUSION, stIntrusionParamBp, stIntrusionParam, u32ChnParamBit);
	}
}

void RegionEntranceScheduleHandle(int s32Chn)
{
	if(false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_REGIONENTRANCE))
    {
        return;
    }

	IpcSysJsonPara::RegionEnterExitParam_t stRegionEntParam[MAX_CHN_NUM], stRegionEntParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE, stRegionEntParam);
	rs_memcpy_s(stRegionEntParamBp, sizeof(stRegionEntParamBp), stRegionEntParam, sizeof(stRegionEntParam));

    if(pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_REGIONENTRANCE, s32Chn))
	{
		stRegionEntParam[s32Chn].ChnSwitch = 1;
	}
	else
	{
		stRegionEntParam[s32Chn].ChnSwitch = 0;
	}

	if((stRegionEntParam[s32Chn].ChnSwitch != stRegionEntParamBp[s32Chn].ChnSwitch) && stRegionEntParam[s32Chn].ChnSwitch)
	{
        CloseMutexFunc(s32Chn, E_INT_CONTROL_REGIONENTRANCE);
	}

	if(memcmp(stRegionEntParam, stRegionEntParamBp, sizeof(stRegionEntParam)))
	{
        unsigned int u32ChnParamBit = 0;
        SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE, stRegionEntParam, u32ChnParamBit, false);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE, stRegionEntParamBp, stRegionEntParam, u32ChnParamBit);
	}
}

void RegionExitingScheduleHandle(int s32Chn)
{
	if(false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_REGIONEXITING))
    {
        return;
    }

	IpcSysJsonPara::RegionEnterExitParam_t stRegionExtParam[MAX_CHN_NUM], stRegionExtParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_REGIONEXITING, stRegionExtParam);
	rs_memcpy_s(stRegionExtParamBp, sizeof(stRegionExtParamBp), stRegionExtParam, sizeof(stRegionExtParam));

    if(pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_REGIONEXITING, s32Chn))
	{
		stRegionExtParam[s32Chn].ChnSwitch = 1;
	}
	else
	{
		stRegionExtParam[s32Chn].ChnSwitch = 0;
	}

	if((stRegionExtParam[s32Chn].ChnSwitch != stRegionExtParamBp[s32Chn].ChnSwitch) && stRegionExtParam[s32Chn].ChnSwitch)
	{
        CloseMutexFunc(s32Chn, E_INT_CONTROL_REGIONEXITING);
	}

	if(memcmp(stRegionExtParam, stRegionExtParamBp, sizeof(stRegionExtParam)))
	{
        unsigned int u32ChnParamBit = 0;
        SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_REGIONEXITING, stRegionExtParam, u32ChnParamBit, false);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_REGIONEXITING, stRegionExtParamBp, stRegionExtParam, u32ChnParamBit);
	}
}

#ifdef _SUPPORT_THERMAL_
void FireDetectionScheduleHandle()
{
    IpcSysJsonPara::FireDetectionParam_t stFireParam, stFireParamBp;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FIRE, stFireParam);
	rs_memcpy_s(&stFireParamBp, sizeof(stFireParamBp), &stFireParam, sizeof(stFireParam));

	if(pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_FIRE, 1))
	{
		stFireParam.ChnSwitch = 1;
	}
	else
	{
		stFireParam.ChnSwitch = 0;
	}

	if(memcmp(&stFireParam, &stFireParamBp, sizeof(stFireParam)))
	{
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FIRE, stFireParam, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_FIRE, &stFireParamBp, &stFireParam);
	}
}

void MeasureScheduleHandle()
{
	IpcSysJsonPara::MeasureParam_t stMeasureParam, stMeasureParamBp;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MEASURE, stMeasureParam);
	rs_memcpy_s(&stMeasureParamBp, sizeof(stMeasureParamBp), &stMeasureParam, sizeof(stMeasureParam));

	if(pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_MEASURE, 1))
	{
		stMeasureParam.ChnSwitch = 1;
	}
	else
	{
		stMeasureParam.ChnSwitch = 0;
	}
	
	if(memcmp(&stMeasureParam, &stMeasureParamBp, sizeof(stMeasureParam)))
	{
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MEASURE, stMeasureParam, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MEASURE, &stMeasureParamBp, &stMeasureParam);
	}
}
#endif

void DealAiFuncSwitch(int s32Chn)
{
	if(!pIpcJParmManage().getFuncSwitch()->CGJFlag)
	{
		FDScheduleHandle(s32Chn);
	}
	PVDScheduleHandle(s32Chn);
	PIDScheduleHandle(s32Chn);
	LCDScheduleHandle(s32Chn);
	SODScheduleHandle(s32Chn);
	CCScheduleHandle(s32Chn);
	HMScheduleHandle(s32Chn);
	CDScheduleHandle(s32Chn);
	QDScheduleHandle(s32Chn);
	if(!pIpcJParmManage().getFuncSwitch()->CGJFlag)
	{
		LPDScheduleHandle(s32Chn);
	}
	IntrusionScheduleHandle(s32Chn);
	RegionEntranceScheduleHandle(s32Chn);
	RegionExitingScheduleHandle(s32Chn);

    
    if(s32Chn == 0)
    {
	    RSDScheduleHandle(s32Chn);
	}
}

#ifdef _SUPPORT_THERMAL_
void DealThermalFuncSwitch()
{
    FireDetectionScheduleHandle();
    MeasureScheduleHandle();
}
#endif

void *AIFuncSchedule::CheckAIFuncScheduleThread(void *para)
{
	prctl(PR_SET_NAME, (unsigned long)"CheckAIFuncScheduleThread", 0,0,0);

	while(1)
	{
        for(int s32Chn = 0; s32Chn < MAX_CHN_NUM; ++s32Chn)
        {
    		if(IsAiFuncScheduleOpen(s32Chn))
    		{
    			DealAiFuncSwitch(s32Chn);
    		}
        }

    #ifdef _SUPPORT_THERMAL_
        if(IsThermalFuncScheduleOpen())
        {
            DealThermalFuncSwitch();
        }
    #endif

		sleep(1);
	}

	return NULL;
}



