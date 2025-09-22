#include "stresstest.h"
#include <sys/prctl.h>
#include <stdio.h>
#include "commonfunc.h"
#include "commondebug.h"
#include "sensormanage.h"
#include "httpapi_chnstream.h"
#include "rsstparameter.h"
#include "rsapplyparams.h"

Stresstest::Stresstest()
{
    m_Ressize = 0;
    m_ArrayResolution[16] = {0};
	m_stressflag = RS_TRUE;
    m_lastindex = 0; 
    m_defaultVtype = 0;
    m_lastvediotype = 0;  
    m_MotionTargetType = 0;
    return;
}
RS_BOOL Stresstest::StressStart() 
{
    initCustombitrate();
    initVediotype(); 
    if(CreateDetachedThread(Stresstestthread, this) < 0)
	{
		DEBUG("create Stresstest failed!\n");
        return RS_FALSE;
	}
    return RS_TRUE;
}
void Stresstest::StressStop() 
{
    m_stressflag = RS_FALSE;
	DEBUG("*************StressStop success!!!******flag=%d\n", m_stressflag);
    return;
} 
void Stresstest::initCustombitrate()
{
	
	for (const auto &pair : SensorManage::Instance()->GetResList(chn, MENC_TYPE_BIGSTREAM))
	{
		m_ArrayResolution[i] = pair;
	}
//		sleep(20);
	return;
}
void Stresstest::initVediotype()
{
	IpcSysJsonPara::MainStreamParam_t Smainstream[MAX_CHN_NUM],SmainstreamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, Smainstream); 
	
	rs_memcpy_s(SmainstreamBp, sizeof(Smainstream), Smainstream, sizeof(Smainstream)); 
	RS_U8 defaultvediotype = Smainstream[0].VideoType;
	m_defaultVtype = defaultvediotype;
	m_lastvediotype = defaultvediotype; 
	DEBUG("\033[1;31;40m<%s>(%d) initVediotype change %d !!! \033[0m\n", __func__, __LINE__,m_defaultVtype); 
//	sleep(20);
	return;
}
void Stresstest::resolutionchange()
{
	IpcSysJsonPara::MainStreamParam_t Smainstream[MAX_CHN_NUM],SmainstreamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, Smainstream); 
	rs_memcpy_s(SmainstreamBp, sizeof(Smainstream), Smainstream, sizeof(Smainstream));
	Smainstream[0].Resolution =  m_ArrayResolution[m_lastindex]; 
	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, Smainstream, true);
	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, SmainstreamBp, Smainstream); 
	DEBUG("\033[1;31;40m<%s>(%d) resolution change %d !!! \033[0m\n", __func__, __LINE__,m_lastindex); 
	if(++m_lastindex >= m_Ressize)
	{
		m_lastindex = 0;
	} 
	sleep(20);
	DEBUG("change resolutionchange mode\n");
	return; 
}
void Stresstest::vediotypechange()
{
	IpcSysJsonPara::MainStreamParam_t Smainstream[MAX_CHN_NUM],SmainstreamBp[MAX_CHN_NUM];
	rs_memset_s(Smainstream, sizeof(Smainstream), 0, sizeof(Smainstream));
	rs_memset_s(SmainstreamBp, sizeof(SmainstreamBp), 0, sizeof(SmainstreamBp));
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, Smainstream); 
	rs_memcpy_s(SmainstreamBp, sizeof(Smainstream), Smainstream, sizeof(Smainstream)); 
	DEBUG("\033[1;31;40m<%s>(%d) vediotypechange change %d !!! \033[0m\n", __func__, __LINE__,Smainstream[0].VideoType);
	if(Smainstream[0].VideoType == VT_H264_PLUS || Smainstream[0].VideoType ==VT_H265_PLUS)
	{
		Smainstream[0].VideoType = m_defaultVtype; 
	}
	else
	{
		if(m_lastvediotype == VT_H264_PLUS)
		{
			Smainstream[0].VideoType = VT_H265_PLUS;
			m_lastvediotype = VT_H265_PLUS; 
		}
		else
		{
			Smainstream[0].VideoType = VT_H264_PLUS;
			m_lastvediotype = VT_H264_PLUS; 
		}
	}
	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, Smainstream, true);
	
	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, SmainstreamBp, Smainstream); 
	sleep(20);
	DEBUG("change vediotypechange\n");
	return;
}
void Stresstest::DayNightchange() 
{
	IpcSysJsonPara::CameraParam_t Scamera[MAX_CHN_NUM],ScameBp[MAX_CHN_NUM]; 
	rs_memset_s(Scamera, sizeof(Scamera), 0, sizeof(Scamera));
	rs_memset_s(ScameBp, sizeof(ScameBp), 0, sizeof(ScameBp));
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, Scamera);
	rs_memcpy_s(ScameBp, sizeof(Scamera), Scamera, sizeof(Scamera));  
	if(Scamera[0].IRCutMode == 1)
	{
		Scamera[0].IRCutMode = 2;
	}
	else 
	{
		Scamera[0].IRCutMode = 1;
	}
	DEBUG("\033[1;31;40m<%s>(%d) DayNightchange change %d !!! \033[0m\n", __func__, __LINE__,Scamera[0].IRCutMode);
	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, Scamera, true);
	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, ScameBp, Scamera);
	sleep(20);
	DEBUG("change dayNight mode\n");
	return;
}
void Stresstest::WDRchange()
{
	IpcSysJsonPara::CameraParam_t Scamera[MAX_CHN_NUM],ScameBp[MAX_CHN_NUM];
	rs_memset_s(Scamera, sizeof(Scamera), 0, sizeof(Scamera));
	rs_memset_s(ScameBp, sizeof(ScameBp), 0, sizeof(ScameBp));
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, Scamera);
	DEBUG("\033[1;31;40m<%s>(%d) WDRchange change %d !!! \033[0m\n", __func__, __LINE__,Scamera[0].DwdrMode);
	rs_memcpy_s(ScameBp, sizeof(Scamera), Scamera, sizeof(Scamera)); 
	if(Scamera[0].DwdrMode == 0)
	{
		Scamera[0].DwdrMode = 1;
	}
	else
	{
		Scamera[0].DwdrMode = 0;
	}
	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, Scamera, true);
	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, ScameBp, Scamera);
	sleep(20);
	DEBUG("change WDRchange mode\n");
	return;
} 

void Stresstest::Audiochange()
{
	IpcSysJsonPara::VolumeParam_t stVolumeParam;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);	
	if(stVolumeParam.AudioSwitch ==0)
	{
		stVolumeParam.AudioSwitch = 1;
	}
	else
	{
		stVolumeParam.AudioSwitch = 0;
	}
	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
	DEBUG("\033[1;31;40m<%s>(%d) WDRchange change %d !!! \033[0m\n", __func__, __LINE__,stVolumeParam.AudioSwitch);
	sleep(20); 
	DEBUG("change Audiochange mode\n");
	return;
}

void Stresstest::FDchange()
{
	IpcSysJsonPara::PDFDCCParam_t stFDParam[MAX_CHN_NUM], stFDParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFDParam);
	DEBUG("\033[1;31;40m<%s>(%d) FDchange change %d !!! \033[0m\n", __func__, __LINE__,stFDParam[0].ChnSwitch);
	rs_memcpy_s(stFDParamBp, sizeof(stFDParam), stFDParam, sizeof(stFDParam));
	if(stFDParam[0].ChnSwitch == 0)
	{
		stFDParam[0].ChnSwitch = 1;
	}
	else
	{
		stFDParam[0].ChnSwitch = 0;
	}
	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFDParam, true);
	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_FD, stFDParamBp, stFDParam);
	sleep(20);
	DEBUG("change FDchange mode\n");
	return;
}

void Stresstest::PVchange()
{
	IpcSysJsonPara::PDFDCCParam_t stPDParam[MAX_CHN_NUM], stPDParamBp[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PD, stPDParam);
	rs_memcpy_s(stPDParamBp, sizeof(stPDParam), stPDParam, sizeof(stPDParam));
	DEBUG("\033[1;31;40m<%s>(%d) PVchange change %d !!! \033[0m\n", __func__, __LINE__,stPDParam[0].ChnSwitch);
	rs_memcpy_s(stPDParamBp, sizeof(stPDParam), stPDParam, sizeof(stPDParam));
	if(stPDParam[0].ChnSwitch == 0)
	{
		stPDParam[0].ChnSwitch = 1;
	}
	else
	{
		stPDParam[0].ChnSwitch = 0;
	}
	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PD, stPDParam, true);
	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PD, stPDParamBp, stPDParam);
	sleep(20);
	DEBUG("change PVchange mode\n");
	return;
}

void Stresstest::HearMapchange()
{
	IpcSysJsonPara::HeatMapParam_t stHMParam[MAX_CHN_NUM], stHMParamOld[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_HEATMAP, stHMParam);
	rs_memcpy_s(stHMParamOld, MAX_CHN_NUM*sizeof(IpcSysJsonPara::HeatMapParam_t), stHMParam, MAX_CHN_NUM*sizeof(IpcSysJsonPara::HeatMapParam_t));
	if(stHMParam[0].ChnSwitch == 0)
	{
		stHMParam[0].ChnSwitch = 1;
	}
	else
	{
		stHMParam[0].ChnSwitch = 0;
	}
	DEBUG("\033[1;31;40m<%s>(%d) HearMapchange change %d !!! \033[0m\n", __func__, __LINE__,stHMParam[0].ChnSwitch);
	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_HEATMAP, stHMParam, true);
	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_HEATMAP, stHMParamOld, stHMParam);
	sleep(20);
	DEBUG("change HearMapchange mode\n");
	return;
}

void Stresstest::Anglechange()
{
	IpcSysJsonPara::CameraParam_t Scamera[MAX_CHN_NUM],ScameBp[MAX_CHN_NUM]; 
	rs_memset_s(Scamera, sizeof(Scamera), 0, sizeof(Scamera));
	rs_memset_s(ScameBp, sizeof(ScameBp), 0, sizeof(ScameBp));
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, Scamera);
	rs_memcpy_s(ScameBp, sizeof(Scamera), Scamera, sizeof(Scamera)); 
	DEBUG("\033[1;31;40m<%s>(%d) Anglechange change %d !!! \033[0m\n", __func__, __LINE__,Scamera[0].Rotate);
	if(Scamera[0].Rotate == 0)
	{
		Scamera[0].Rotate = 2;
	}
	else
	{
		Scamera[0].Rotate = 0;
	}
	
	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, Scamera, true);
	RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, ScameBp, Scamera);
	sleep(20);
	DEBUG("change Anglechange mode\n");
	return;
}

void Stresstest::CCchange()
{
    IpcSysJsonPara::PDFDCCParam_t stCCParam[MAX_CHN_NUM], stCCParamBp[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, stCCParam);
    rs_memcpy_s(stCCParamBp, sizeof(stCCParam), stCCParam, sizeof(stCCParam));
    if(stCCParam[0].ChnSwitch == 0)
    {
    	stCCParam[0].ChnSwitch = 1;
    }
    else
    {
        stCCParam[0].ChnSwitch = 0;
    }
    DEBUG("\033[1;31;40m<%s>(%d) CrossCounting change %d !!! \033[0m\n", __func__, __LINE__,stCCParam[0].ChnSwitch);
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, stCCParam, true);    
    RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CC, stCCParamBp, stCCParam);
	sleep(20);
	DEBUG("change CrossCounting mode\n");
}

void Stresstest::TargetTypechange()
{
    IpcSysJsonPara::MotionParam_t stMotionParam[MAX_CHN_NUM], stMotionParamBp[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParam);
    rs_memcpy_s(stMotionParamBp, sizeof(stMotionParam), stMotionParam, sizeof(stMotionParam));
  
    switch(m_MotionTargetType)
    {
        case 0:
        {
            stMotionParam[0].SMDswitch = 0;
            CLR_BIT_BYTE(&stMotionParam[0].TargetType, 0);
            CLR_BIT_BYTE(&stMotionParam[0].TargetType, 1);
            DEBUG("\033[1;31;40m<%s>(%d) TargetTypechange change Motion!!! \033[0m\n", __func__, __LINE__);
            break;
        }
        case 1:
        {
            stMotionParam[0].SMDswitch = 1;
            SET_BIT_BYTE(&stMotionParam[0].TargetType, 0);
            CLR_BIT_BYTE(&stMotionParam[0].TargetType, 1);
            DEBUG("\033[1;31;40m<%s>(%d) TargetTypechange change Pedestrian !!! \033[0m\n", __func__, __LINE__);
            break;
        }
        case 2:
        {
            stMotionParam[0].SMDswitch = 1;
            CLR_BIT_BYTE(&stMotionParam[0].TargetType, 0);
            SET_BIT_BYTE(&stMotionParam[0].TargetType, 1);
            DEBUG("\033[1;31;40m<%s>(%d) TargetTypechange change Vehicle !!! \033[0m\n", __func__, __LINE__);
            break;
        }
        case 3:
        {
            stMotionParam[0].SMDswitch = 1;
            SET_BIT_BYTE(&stMotionParam[0].TargetType, 0);
            SET_BIT_BYTE(&stMotionParam[0].TargetType, 1);
            DEBUG("\033[1;31;40m<%s>(%d) TargetTypechange change Pedestrian & Vehicle !!! \033[0m\n", __func__, __LINE__);
            break;
        }
        default:
        {
            stMotionParam[0].SMDswitch = 0;
            CLR_BIT_BYTE(&stMotionParam[0].TargetType, 0);
            CLR_BIT_BYTE(&stMotionParam[0].TargetType, 1);
            DEBUG("\033[1;31;40m<%s>(%d) TargetTypechange change Motion !!! \033[0m\n", __func__, __LINE__);
            break;
        }
    }
    m_MotionTargetType++;
    if(m_MotionTargetType == 4)
    {
        m_MotionTargetType = 0;
    }   
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParam, true);
    RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MOTION, stMotionParamBp, stMotionParam);
    sleep(120);
    DEBUG("change TargetTypechange mode\n");
}

RS_VOID* Stresstest::Stresstestthread(RS_VOID* para) 
{
    prctl(PR_SET_NAME,(unsigned long)"Stresstestthread",0,0,0);
	DEBUG("\033[1;31;40m<%s>(%d) start to PressureTest!!! \033[0m\n", __func__, __LINE__);
	Stresstest* pStress = (Stresstest*)para;
    int index=0;
    while(pStress->m_stressflag)
    {
    	switch(index)
        {
            case 0:
				pStress->resolutionchange(); 
                break;
            case 1:
				pStress->vediotypechange(); 
                break;
			case 2:
				pStress->DayNightchange(); 
				break;
			case 3:
				pStress->WDRchange(); 
				break;
			case 4:
				pStress->Audiochange(); 
				break;
			case 5:
				pStress->FDchange(); 
				break;
			case 6:
				pStress->PVchange(); 
				break;
			case 7:
				pStress->HearMapchange(); 
				break;
			case 8:
 				pStress->Anglechange(); 
 				break;
            case 9:
 				pStress->CCchange(); 
 				break;
            case 10:
 				pStress->TargetTypechange(); 
 				break;
 			default:
				index=-1;
                break;
    	} 
        sleep(2);
		index++;
    }
	DEBUG("*************Stresstestthread break*****flag=%d\n", pStress->m_stressflag);
}