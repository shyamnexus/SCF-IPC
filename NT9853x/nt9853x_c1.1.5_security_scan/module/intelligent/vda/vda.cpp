#include <sys/mman.h>
#include "commondevfunc.h"
#include "commonfunc.h"
#include "mpi_sys.h"
#include "mpi_vgs.h"

#include "mainthread.h"
#include "vda.h"
#include "mpi_vpss.h"
#include "alarmlist.h"
#include "lightsiren_manager.h"

#define VDA_CHN_ID 3	
CVda* CVda::m_pInstance = NULL;

/*
vda             :
(1)     vda      ，       vda(md/od)        ，
 
(2)         ，  vpss        ，     
*/

CVda::CVda()
{
	m_pIntfVda = CIntfVda::Instance();
	m_stVdaGetImageThread.bThreadRun = RS_FALSE;

	 
	// GetImage_Thread Parameter Init
	m_stVdaGetVpssFrameParam.enVpssUseType = VPSS_TYPE_IVE;
	m_stVdaGetVpssFrameParam.enDestPicRes = RES_D1;	
	m_stVdaGetVpssFrameParam.s32Depth = 1;

	m_stVdaGetVpssFrameParam.stVpssChnAttr.bBorderEn = RS_FALSE; 
	m_stVdaGetVpssFrameParam.stVpssChnAttr.bFlip	 = RS_FALSE; 
	m_stVdaGetVpssFrameParam.stVpssChnAttr.bMirror   = RS_FALSE; 
	m_stVdaGetVpssFrameParam.stVpssChnAttr.bSpEn	 = RS_FALSE; 
	m_stVdaGetVpssFrameParam.stVpssChnAttr.enRotate  = RS_ROTATE_NONE;
	m_stVdaGetVpssFrameParam.stVpssChnAttr.s32SrcFrameRate = -1; 
	m_stVdaGetVpssFrameParam.stVpssChnAttr.s32DstFrameRate = -1; 
	
	m_stVdaGetVpssFrameParam.stVpssMode.enChnMode = RSVPSS_CHN_MODE_USER;
	m_stVdaGetVpssFrameParam.stVpssMode.bDouble = RS_FALSE;	
	m_stVdaGetVpssFrameParam.stVpssMode.enCompressMode = RS_COMPRESS_MODE_NONE;
	m_stVdaGetVpssFrameParam.stVpssMode.enPixelFormat = RSPIXEL_FORMAT_YUV_SEMIPLANAR_420;

	rs_memset_s(&m_Md_IO_Para, sizeof(MD_IO_PARAM_S), 0, sizeof(MD_IO_PARAM_S));
	rs_memset_s(&m_Pir_IO_Para, sizeof(MD_IO_PARAM_S),0, sizeof(MD_IO_PARAM_S));
	rs_memset_s(&m_Od_IO_Para, sizeof(OD_IO_PARAM_S), 0, sizeof(OD_IO_PARAM_S));
	
	pthread_mutex_init(&m_mutexGetImg,NULL);
}

CVda::~CVda()
{
	RS_U32 u32SmartFuncCode = 0;

	INT_VDA_GetImage_Thread_Destroy(u32SmartFuncCode);
	pthread_mutex_destroy(&m_mutexGetImg);	
}

CVda* CVda::Instance()
{
	pthread_mutex_t mutexInstance;	
	pthread_mutex_init(&mutexInstance,NULL);

	 
	pthread_mutex_lock(&mutexInstance);

	if(m_pInstance == NULL)
	{
		m_pInstance = new CVda;
	}

	 
	pthread_mutex_unlock(&mutexInstance);
	pthread_mutex_destroy(&mutexInstance);

	return m_pInstance;
}

/********************************************************************
	Function Name: RS_VDA_Create_Process
	Description:   VDA          
	input  parameter:
	output parameter:
	Return: 
	author: lizhi 2016-01-15/2016-01-21/2017-08-14/11-10/12-12 
	Version:1.4
	Modification:
********************************************************************/
RS_S32 CVda::RS_VDA_Create_Process(RS_U32 u32SmartFuncCode)
{
	if (u32SmartFuncCode < 0)
	{
		return RS_FAILURE;
	}

	RS_S32 s32Ret = RS_SUCCESS;

	CIntfVda *pCIntfVda = CIntfVda::Instance();

// MD
	pCIntfVda->m_bVdaFuncCode[VDA_MD] = CHK_BIT_UNINT(&u32SmartFuncCode, 6) ? RS_FALSE : RS_TRUE;

// PIR
	if (pIpcJParmManage().getFuncSwitch()->PirEnable == RS_TRUE)
	{
		pCIntfVda->m_bVdaFuncCode[VDA_PIR] = RS_TRUE;
	}

// Flood Light
	if (pIpcJParmManage().getFuncSwitch()->FloodLightFlag || \
	pIpcJParmManage().getFuncSwitch()->SMDFloodLightFlag)
	{
		pCIntfVda->m_bVdaFuncCode[VDA_FL] = RS_TRUE;
	}
// OD   
	pCIntfVda->m_bVdaFuncCode[VDA_OD] = RS_TRUE;

// MD search
	if(pIpcJParmManage().getFuncSwitch()->MotionSearchFlag == RS_TRUE)
	{	
		pCIntfVda->m_bVdaFuncCode[VDA_MS] = RS_TRUE;
		pCIntfVda->m_bVdaProcState[VDA_MS] = RS_TRUE;
	}
	
	 
	if (pCIntfVda->m_bVdaFuncCode[VDA_MD] == RS_TRUE || pCIntfVda->m_bVdaFuncCode[VDA_MS] == RS_TRUE)
	{
		s32Ret = RS_VDA_ParaSynMd();
		if(RS_SUCCESS != s32Ret)
		{
			DEBUG("RS_VDA_ParaSynMd failed, Erro(%#x)\n",s32Ret);
			return s32Ret;
		}	
	}

	if (pCIntfVda->m_bVdaFuncCode[VDA_PIR] == RS_TRUE)
	{
		s32Ret = RS_VDA_ParaSynPir();
		if(RS_SUCCESS != s32Ret)
		{
			DEBUG("RS_VDA_ParaSynPir failed, Erro(%#x)\n",s32Ret);
			return s32Ret;
		}	
	}
	if (pCIntfVda->m_bVdaFuncCode[VDA_FL] == RS_TRUE)
	{
		s32Ret = RS_VDA_ParaSynFl();
		if(RS_SUCCESS != s32Ret)
		{
			DEBUG("RS_VDA_ParaSynFl failed, Erro(%#x)\n",s32Ret);
			return s32Ret;
		}	
	}
		
	if (pCIntfVda->m_bVdaFuncCode[VDA_OD] == RS_TRUE)
	{	
		s32Ret = RS_VDA_ParaSynOd();
		if(RS_SUCCESS != s32Ret)
		{
			DEBUG("RS_VDA_ParaSynOd failed, Erro(%#x)\n",s32Ret);
			return s32Ret;
		}
	}

	 
	s32Ret = pCIntfVda->RS_INT_VDA_Inital();
	if(RS_SUCCESS != s32Ret)
	{
		DEBUG("RS_INT_VDA_Inital failed, Erro(%#x)\n",s32Ret);
		return s32Ret;
	}

	 
	s32Ret = INT_VDA_GetImage_Thread_Create(u32SmartFuncCode);
	if(RS_SUCCESS != s32Ret)
	{
		DEBUG("RS_INT_VDA_GetImage_Inital failed, Erro(%#x)\n",s32Ret);
		return s32Ret;
	}	

	return s32Ret;
}

/********************************************************************
	Function Name: RS_VDA_ParaSynMd
	Description:   VDA-Md       
	input  parameter:
	output parameter:
	Return: 
	author: lizhi 2016-01-15 
	Version:1.0
	Modification:
********************************************************************/
RS_S32 CVda::RS_VDA_ParaSynMd()
{
	RS_S32 s32Ret = RS_SUCCESS;
	
    //const IpcSysJsonPara::MotionParam_t* pMdPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MotionParam_t>(IpcSysJsonPara::TYPE_ALARM_MOTION);
    const IpcSysJsonPara::MotionParam_t* pMdPara = NULL;
	GetStructPtrM(pMdPara, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);

	/* 
 
 
 
	*/

	m_Md_IO_Para.u8Switch = pMdPara->MotionSwitch;
	m_Md_IO_Para.u8Sensitivity  = pMdPara->Sensitivity;
	m_Md_IO_Para.bSmartMotion = pMdPara->SMDswitch;
	rs_memcpy_s(&m_Md_IO_Para.s8RegionSetting, sizeof(pMdPara->RegionSetting), pMdPara->RegionSetting, sizeof(pMdPara->RegionSetting));

	m_pIntfVda->RS_INT_MD_SetPara(&m_Md_IO_Para);
	if(RS_SUCCESS != s32Ret)
	{
		DEBUG("RS_INT_MD_SetPara failed, Erro(%#x)\n",s32Ret);
		return s32Ret;
	}

	return s32Ret;
}

/********************************************************************
	Function Name: RS_VDA_ParaSynPir
	Description:   VDA-Pir       
	input  parameter:
	output parameter:
	Return: 
	author: lizhi 2017-08-14 
	Version:1.0
	Modification:
********************************************************************/

RS_S32 CVda::RS_VDA_ParaSynPir()
{
	RS_S32 s32Ret = RS_SUCCESS;
	
    //const IpcSysJsonPara::MotionPirParam_t* pPirPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MotionPirParam_t>(IpcSysJsonPara::TYPE_ALARM_PIR_MOTION);
    const IpcSysJsonPara::MotionPirParam_t* pPirPara = NULL;
	GetStructPtrM(pPirPara, IpcSysJsonPara::MotionPirParam_t, IpcSysJsonPara::TYPE_ALARM_PIR_MOTION);
	CIntfVda* pCIntfVda = CIntfVda::Instance();

	/* 
 
 
 
	*/
	
	m_Pir_IO_Para.u8Switch      = pPirPara->MotionPirSwitch;
	m_Pir_IO_Para.u8Sensitivity = pPirPara->Sensitivity;
	rs_memcpy_s(&m_Pir_IO_Para.s8RegionSetting, sizeof(pPirPara->RegionSetting), pPirPara->RegionSetting, sizeof(pPirPara->RegionSetting));

	pCIntfVda->RS_INT_PIR_SetPara(&m_Pir_IO_Para);
	if(RS_SUCCESS != s32Ret)
	{
		DEBUG("RS_INT_PIR_SetPara failed, Erro(%#x)\n",s32Ret);
		return s32Ret;
	}

	return s32Ret;
}

/********************************************************************
	Function Name: RS_VDA_ParaSynFl
	Description:   VDA-Fl       
	input  parameter:
	output parameter:
	Return: 
	author: lizhi 2018-04-11 
	Version:1.0
	Modification:
********************************************************************/
RS_S32 CVda::RS_VDA_ParaSynFl()
{
	RS_S32 s32Ret = RS_SUCCESS;

    //const IpcSysJsonPara::FloodLightParam_t* pFlPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::FloodLightParam_t>(IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
    const IpcSysJsonPara::FloodLightParam_t* pFlPara = NULL;
	GetStructPtrM(pFlPara, IpcSysJsonPara::FloodLightParam_t, IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM);
	
	CIntfVda* pCIntfVda = CIntfVda::Instance();

	/* 
 
 
 
	*/
	
	m_Fl_IO_Para.u8Switch      = (pFlPara->FloodLightSwitch || pFlPara->SirenSwitch);
	m_Fl_IO_Para.u8Sensitivity = 8 - pFlPara->Sensitivity;
	rs_memcpy_s(&m_Fl_IO_Para.s8RegionSetting, sizeof(pFlPara->RegionSetting), pFlPara->RegionSetting, sizeof(pFlPara->RegionSetting));
	
	pCIntfVda->RS_INT_FL_SetPara(&m_Fl_IO_Para);
	if(RS_SUCCESS != s32Ret)
	{
		DEBUG("RS_INT_FL_SetPara failed, Erro(%#x)\n",s32Ret);
		return s32Ret;
	}

	return s32Ret;
}



/********************************************************************
	Function Name: RS_VDA_ParaSynOd
	Description:   VDA-Od       
	input  parameter:
	output parameter:
	Return: 
	author: lizhi 2016-01-15 
	Version:1.0
	Modification:
********************************************************************/
RS_S32 CVda::RS_VDA_ParaSynOd()
{
	RS_S32 s32Ret = RS_SUCCESS;
	CIntfVda* pCIntfVda = CIntfVda::Instance();
    //const IpcSysJsonPara::ODParam_t* pOdPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::ODParam_t>(IpcSysJsonPara::TYPE_ALARM_OD);
    const IpcSysJsonPara::ODParam_t* pOdPara = NULL;
	GetStructPtrM(pOdPara, IpcSysJsonPara::ODParam_t, IpcSysJsonPara::TYPE_ALARM_OD);
       

	m_Od_IO_Para.u8Switch = pOdPara->ODSwitch;
	switch (pOdPara->Sensitivity)
	{
		case 0:
		{
			m_Od_IO_Para.u8Sensitivity = 20;
			break;
		}
		case 1:
		{
			m_Od_IO_Para.u8Sensitivity = 30;
			break;
		}
		case 2:
		{
			m_Od_IO_Para.u8Sensitivity = 40;
			break;
		}
		case 3:
		{
			m_Od_IO_Para.u8Sensitivity = 50;
			break;
		}
		case 4:
		{
			m_Od_IO_Para.u8Sensitivity = 60;
			break;
		}
		case 5:
		{
			m_Od_IO_Para.u8Sensitivity = 70;
			break;
		}
		default:
		{
			m_Od_IO_Para.u8Sensitivity = 45;
		}
	}
	
	pCIntfVda->RS_INT_OD_SetPara(&m_Od_IO_Para);
	if(RS_SUCCESS != s32Ret)
	{
		DEBUG("RS_INT_OD_SetPara failed, Erro(%#x)\n",s32Ret);
		return s32Ret;
	}

	return s32Ret;
}

/********************************************************************
	Function Name: RS_VDA_AlarmState
	Description:   VDA       
	input  parameter:
	output parameter:
	Return: 
	author: lizhi 2016-01-15/2017-08-14 
	Version:1.1
	Modification:
********************************************************************/
RS_S32 CVda::RS_VDA_AlarmState()
{
	RS_S32 s32Ret = RS_SUCCESS;
	MainThread* pMainThread = MainThread::Instance();
	CIntfVda* pCIntfVda = CIntfVda::Instance();
	static RS_S8 s8PirCount = 0;

	 
	if (pCIntfVda->m_bVdaProcState[VDA_MD] == RS_TRUE)
	{
		RS_BOOL bFloodLightOn = RS_FALSE;
		RS_BOOL bIgnoreAlarm = RS_FALSE;
	
		if (pCIntfVda->m_bVdaProcState[VDA_FL] == RS_TRUE)
		{	
			RS_S32 s32FloodLightStatus = 0;		
			s32FloodLightStatus = LightSiren_Manager::Instance()->remote_check_floodlight_status(0);
			
			if((s32FloodLightStatus != -1) && !(CHK_BIT_UNINT(&s32FloodLightStatus, LightSiren_Manager::LSM_MAX)))
			{
				bFloodLightOn = RS_TRUE;
			}
			
			if(LightSiren_Manager::Instance()->check_flt_ignore_motion_count() > 0)
			{
				bIgnoreAlarm = RS_TRUE;
			}
		}

        //const IpcSysJsonPara::MotionParam_t* pMotionParam = pIpcJParmManage().GetStructPtr<MotionParam_t>(TYPE_ALARM_MOTION);
        const IpcSysJsonPara::MotionParam_t* pMotionParam = NULL;
		GetStructPtrM(pMotionParam, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);

        if(pMotionParam->MotionSwitch == 2)
		{
			if(CommonDevFuncs::Instance()->getPirValue() == 1)
			{
				if(s8PirCount > 3)
				{
					s8PirCount = 0;
					pCIntfVda->RS_INT_MD_GetPara(m_Md_IO_Para);
                    AlarmManage::Instance()->UploadAlarm(ALARM_MOTION, m_Md_IO_Para.u8Alarm);
				}
				else
				{
					s8PirCount++;
				}
			}
		}
		else
		{
			#ifdef __RS_HOMECAMERA__
            //const IpcSysJsonPara::PresetInfoParam_t* pstPresetInfoParam = pIpcJParmManage().GetStructPtr<PresetInfoParam_t>(TYPE_PRESET_INFO_PARAM);
            const IpcSysJsonPara::PresetInfoParam_t* PresetInfoParam_t = NULL;
			GetStructPtrM(PresetInfoParam_t, IpcSysJsonPara::PresetInfoParam_t, IpcSysJsonPara::TYPE_PRESET_INFO_PARAM);

            if(0 == pstPresetInfoParam->PrivacyModeSwitch)
			#endif
			{
				pCIntfVda->RS_INT_MD_GetPara(m_Md_IO_Para);
				if (pCIntfVda->m_bVdaProcState[VDA_FL] == RS_TRUE)
				{
					if((m_Md_IO_Para.u8Alarm != 0) && (!bFloodLightOn) && (!bIgnoreAlarm))
					{
                        AlarmManage::Instance()->UploadAlarm(ALARM_MOTION, true);
				    }
				    else
				    {
						AlarmManage::Instance()->UploadAlarm(ALARM_MOTION, false);
				    }
				}
				else
				{
					AlarmManage::Instance()->UploadAlarm(ALARM_MOTION, m_Md_IO_Para.u8Alarm);
				}
			}
		}
	}

	 
	if (pCIntfVda->m_bVdaProcState[VDA_PIR] == RS_TRUE)
	{
		pCIntfVda->RS_INT_PIR_GetPara(m_Pir_IO_Para);
        AlarmManage::Instance()->UploadAlarm(ALARM_MOTION_PIR, m_Pir_IO_Para.u8Alarm);
	}
#if 0
	 
	if (pCIntfVda->m_bVdaProcState[VDA_FL] == RS_TRUE)
	{	
		pCIntfVda->RS_INT_FL_GetPara(m_Fl_IO_Para);
        Intf_Alarm::Instance()->upload_alarm(ALARM_FLOOD_LIGHT, m_Fl_IO_Para.u8Alarm);
	}
#endif
	 
	if (pCIntfVda->m_bVdaProcState[VDA_OD] == RS_TRUE)
	{
		pCIntfVda->RS_INT_OD_GetPara(m_Od_IO_Para);
        AlarmManage::Instance()->UploadAlarm(ALARM_OD, m_Od_IO_Para.u8Alarm);
	}

	 
	if (pCIntfVda->m_bVdaProcState[VDA_MS] == RS_TRUE)	
	{
		pCIntfVda->RS_INT_MS_GetPara(m_Ms_IO_Para);
		if (m_Ms_IO_Para.u8Alarm == 1)
		{
			RS_S32 chn = 0; 
			ALARM_INFO_S alarmInfo;
			rs_memset_s(&alarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));

			alarmInfo.AlarmType = MOTION_SEARCH_ALARM_E;
			
			record_time_t CurTime;
			struct timeval realtime;
			if (gettimeofday(&realtime, NULL) == 0)
			{
				struct tm ptmpTime = {0};
				localtime_r(&realtime.tv_sec, &ptmpTime);
				CurTime.year        = ptmpTime.tm_year - 100;
				CurTime.month		= ptmpTime.tm_mon + 1;
				CurTime.day         = ptmpTime.tm_mday;
				CurTime.hour        = ptmpTime.tm_hour;
				CurTime.minute		= ptmpTime.tm_min;
				CurTime.second      = ptmpTime.tm_sec;
			}
			alarmInfo.AlarmTime.year  = CurTime.year+2000;
			alarmInfo.AlarmTime.month = CurTime.month;
			alarmInfo.AlarmTime.day   = CurTime.day;
			alarmInfo.AlarmTime.hour  = CurTime.hour;
			alarmInfo.AlarmTime.minute= CurTime.minute;
			alarmInfo.AlarmTime.second= CurTime.second;

			alarmInfo.MotionSearchAlarm.s32Channel	 = chn;
			alarmInfo.MotionSearchAlarm.s32Status	 = ALARM_START;
			alarmInfo.MotionSearchAlarm.u32ChannelBit |= (1<<0);
			alarmInfo.MotionSearchAlarm.ChnId = chn;
			rs_memset_s(alarmInfo.MotionSearchAlarm.MDState, sizeof(alarmInfo.MotionSearchAlarm.MDState), 0, sizeof(alarmInfo.MotionSearchAlarm.MDState));
			rs_memcpy_s(alarmInfo.MotionSearchAlarm.MDState, sizeof(alarmInfo.MotionSearchAlarm.MDState), m_Ms_IO_Para.u32MDState, sizeof(m_Ms_IO_Para.u32MDState));
			rs_memcpy_s(&alarmInfo.MotionSearchAlarm.MDtime, sizeof(record_time_t), &CurTime,sizeof(record_time_t));
			static RS_U32 u32MSDelayTime = 0;
			RS_U32 u32CurrTime = clock()/CLOCKS_PER_SEC;
			if(abs(u32CurrTime - u32MSDelayTime) > 0)
			{
				newEventManage::instance().WriteAlarmIntoList(alarmInfo);
				u32MSDelayTime = u32CurrTime;
			}
		}
	}

	return s32Ret;
}

RS_VOID CVda::RS_VDA_VideoConvert(RS_VIDEO_FRAME_INFO_S *pRsVideoFrame, Int_VIDEO_FRAME_S *pIntVideoFrame)
{
	pIntVideoFrame->u32Width 	 = pRsVideoFrame->stVFrame.u32Width;
	pIntVideoFrame->u32Height 	 = pRsVideoFrame->stVFrame.u32Height;
	pIntVideoFrame->u32PhyAddr[0]= pRsVideoFrame->stVFrame.u32PhyAddr[0];
	pIntVideoFrame->u32PhyAddr[1]= pRsVideoFrame->stVFrame.u32PhyAddr[1];
	pIntVideoFrame->u32PhyAddr[2]= pRsVideoFrame->stVFrame.u32PhyAddr[2];
	pIntVideoFrame->pVirAddr[0]  = pRsVideoFrame->stVFrame.pVirAddr[0];
	pIntVideoFrame->pVirAddr[1]  = pRsVideoFrame->stVFrame.pVirAddr[1];
	pIntVideoFrame->pVirAddr[2]  = pRsVideoFrame->stVFrame.pVirAddr[2];
	pIntVideoFrame->u32Stride[0] = pRsVideoFrame->stVFrame.u32Stride[0];
	pIntVideoFrame->u32Stride[1] = pRsVideoFrame->stVFrame.u32Stride[1];
	pIntVideoFrame->u32Stride[2] = pRsVideoFrame->stVFrame.u32Stride[2];
}

/********************************************************************
	Function Name: RS_VDA_Result
	Description:   VDA       
	input  parameter:
	output parameter:
	Return: 
	author: lizhi 2016-01-15 
	Version:1.0
	Modification:
********************************************************************/
RS_S32 CVda::RS_VDA_Result()
{
	RS_S32 s32Ret = RS_SUCCESS;
    //const IpcSysJsonPara::MotionParam_t* pMdPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MotionParam_t>(IpcSysJsonPara::TYPE_ALARM_MOTION);
    const IpcSysJsonPara::MotionParam_t* pMdPara = NULL;
	GetStructPtrM(pMdPara, IpcSysJsonPara::MotionParam_t, IpcSysJsonPara::TYPE_ALARM_MOTION);
    //const IpcSysJsonPara::ODParam_t* pOdPara = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::ODParam_t>(IpcSysJsonPara::TYPE_ALARM_OD);
    const IpcSysJsonPara::ODParam_t* pOdPara = NULL;
	GetStructPtrM(pOdPara, IpcSysJsonPara::ODParam_t, IpcSysJsonPara::TYPE_ALARM_OD);
     
//	CIntfVda* pCIntfVda = CIntfVda::Instance();

	 
	if(pMdPara->MotionSwitch != 0)
	{

	}
	
	 	
	if(pOdPara->ODSwitch != 0)
	{

	}

	return s32Ret;

}

/********************************************************************
	Function Name: RS_VDA_Release
	Description:   VDA       
	input  parameter:
	output parameter:
	Return: 
	author: lizhi 2016-01-15/2017-08-14 
	Version:1.1
	Modification:
********************************************************************/
RS_S32 CVda::RS_VDA_Release(RS_U32 u32SmartFuncCode)
{
	if (u32SmartFuncCode < 0 || u32SmartFuncCode >= (1 << E_INT_CONTROL_MAX))
	{
		DEBUG("RS_VDA_Release no suppport \n");		
		return RS_SUCCESS;
	}

	RS_S32 s32Ret = RS_SUCCESS;
	
	if(m_pIntfVda)
	{
		delete m_pIntfVda;
		m_pIntfVda = NULL;
	}

	return s32Ret;
}

// create a normal thread of getting thread
RS_S32 CVda::INT_VDA_GetImage_Thread_Create(RS_U32 u32SmartFuncCode)
{
	if (u32SmartFuncCode < 0 || u32SmartFuncCode >= (1 << E_INT_CONTROL_MAX))
	{
		DEBUG("INT_VDA_GetImage_Thread_Create no suppport \n");		
		return RS_SUCCESS;
	}

	if(m_stVdaGetImageThread.bThreadRun == RS_FALSE)
	{
		m_stVdaGetImageThread.bThreadRun = RS_TRUE;
		m_stVdaGetImageThread.pCVda      = this;
		m_stVdaGetImageThread.pthreadID  = CreateNormalThread(INT_VDA_GetImage_Thread_Process, &m_stVdaGetImageThread);

		if (m_stVdaGetImageThread.pthreadID < 0)
		{
			DEBUG("INT_VDA_GetImage_Thread_Create failed!");
			return RS_FAILURE;
		}
		else
		{
			DEBUG("INT_VDA_GetImage_Thread_Create success!");
			return RS_SUCCESS;
		}
	}

	return RS_FAILURE;
}

// destroy a thread
RS_S32 CVda::INT_VDA_GetImage_Thread_Destroy(RS_U32 u32SmartFuncCode)
{
	if (u32SmartFuncCode < 0 || u32SmartFuncCode >= (1 << E_INT_CONTROL_MAX))
	{
		DEBUG("INT_VDA_GetImage_Thread_Destroy no suppport \n");		
		return RS_SUCCESS;
	}

	if(m_stVdaGetImageThread.bThreadRun == RS_TRUE)
	{
		m_stVdaGetImageThread.bThreadRun = RS_FALSE;
		WaitExitThread(m_stVdaGetImageThread.pthreadID);
		DEBUG("INT_VDA_GetImage_Thread_Destroy success!");		
		return RS_SUCCESS;		
	}
	else
	{
		DEBUG("INT_VDA_GetImage_Thread_Destroy failed!");
		return RS_FAILURE;
	}
}

// process a thread of getting image
RS_VOID* CVda::INT_VDA_GetImage_Thread_Process(RS_VOID* pAgr)
{
	RS_S32 s32Result = RS_SUCCESS;
	RS_U32 u32FrmNum = 0;

	RS_S32 s32MilliSec = -1;
	CVda *pCVda = CVda::Instance();
	CIntfVda *pCIntfVda = CIntfVda::Instance();

	prctl(PR_SET_NAME, (unsigned long)"CVda INT_VDA_GetImage_Process", 0,0,0);
	pCIntfVda->m_bGetImageState = RS_TRUE; 

	RS_S32 ChnID = 0;
	CIntfMedia *pCIntfMedia = CIntfMedia::Instance();
	s32Result = pCIntfMedia->VdaStartGetVpssChnFrame(ChnID, pCVda->m_stVdaGetVpssFrameParam);
	if (s32Result != RS_SUCCESS)
	{
		pCIntfVda->m_bGetImageState = RS_FALSE;
		DEBUG("VdaStartGetVpssChnFrame failed, Error(%#x)\n", s32Result);
		return NULL;
	}

	while(pCVda->m_stVdaGetImageThread.bThreadRun == RS_TRUE)
	{	
		 
		pthread_mutex_lock(&pCVda->m_mutexGetImg);
	
		 
		s32Result = pCVda->RS_VDA_AlarmState();
		if (s32Result != RS_SUCCESS)
		{
			DEBUG("RS_VDA_AlarmState failed, Error(%#x)\n", s32Result);
		}
		mSleep(5);
		if (pCIntfVda->m_bVdaProcState[VDA_MD] == RS_FALSE && 
			pCIntfVda->m_bVdaProcState[VDA_PIR] == RS_FALSE && 
			pCIntfVda->m_bVdaProcState[VDA_OD] == RS_FALSE && 
			pCIntfVda->m_bVdaProcState[VDA_FL] == RS_FALSE &&
			pCIntfVda->m_bVdaProcState[VDA_MS] == RS_FALSE)
		{
			 
			pthread_mutex_unlock(&pCVda->m_mutexGetImg);		
			mSleep(5);
			continue;			
		}

		s32Result = pCIntfMedia->VdaGetVpssChnFrame(ChnID, pCVda->m_stFrameInfo, s32MilliSec);
		if (s32Result != RS_SUCCESS)
		{
			pCIntfVda->m_bGetImageState = RS_FALSE;
			DEBUG("VdaGetVpssChnFrame failed, Error(%#x)\n", s32Result);
		}

		if (pCIntfVda->m_bGetImageState == RS_TRUE && (u32FrmNum % VDA_INTERVAL_FRAME == 0) && u32FrmNum >= 5)
		{
			pCVda->RS_VDA_VideoConvert(&pCVda->m_stFrameInfo, &pCVda->m_stIntVideoFrame);
			s32Result = pCIntfVda->RS_INT_VDA_GetImg(&pCVda->m_stIntVideoFrame);
			if (s32Result != RS_SUCCESS)
			{
				DEBUG("RS_INT_VDA_GetImg failed, Error(%#x)\n", s32Result);
				pCIntfVda->RS_INT_NoticeVda(RS_TRUE);
			}
			else
			{
				pCIntfVda->RS_INT_NoticeVda(RS_FALSE);
			}
		}
		u32FrmNum++;
		s32Result = pCIntfMedia->VdaFreeVpssChnFrame(ChnID, pCVda->m_stFrameInfo, s32MilliSec);
		if (s32Result != RS_SUCCESS)
		{
			pCIntfVda->m_bGetImageState = RS_FALSE;
			DEBUG("VdaFreeVpssChnFrame failed, Error(%#x)\n", s32Result);
		}
		 
		pthread_mutex_unlock(&pCVda->m_mutexGetImg);

		mSleep(5);
	}

	pCIntfVda->m_bGetImageState = RS_FALSE;	
	s32Result = pCIntfMedia->VdaStopGetVpssChnFrame(ChnID);
	if (s32Result != RS_SUCCESS)
	{
		DEBUG("VdaStopGetVpssChnFrame failed, Error(%#x)\n", s32Result);
		return NULL;
	}
	mSleep(5);
	
	return NULL;
}

