/************************************************************
	
	FileName: recordmanage.cpp
	Author:        Version :          Date:
	Description:    
	Version:         
	Function List:  
	1.          
	History:         
	<author>  <time>   <version >   <desc>
************************************************************/
#include <malloc.h>
#include "mainthread.h"
#include "recordmanage.h"
#include "recordthread.h"
#include "hddmanage.h"
#ifdef _SUPPORT_INT_V3_
#include "intelligent.h"
#endif
#include "json_param_manage.h"

static RS_VOID GetBeforeDay(record_time_t *time, RS_S32 hours)
{
	struct tm tm = {0}, tm1;
	time_t timep;

	DEBUG("GetBeforeDay:20%02d-%02d-%02d %02d:%02d:%02d\n", 
				time->year,time->month,time->day,time->hour,time->minute,time->second);

	tm.tm_sec  = time->second;	 /* seconds */
	tm.tm_min  = time->minute;	 /* minutes */
	tm.tm_hour = time->hour;	 /* hours */
	tm.tm_mday = time->day; 	 /* day of the month */
	tm.tm_mon  = time->month - 1;/* month */
	tm.tm_year = time->year + 2000 - 1900;/* year */

	timep = mktime(&tm);

	DEBUG(" tm_year:%d,timep:%lu,hours:%d\n", tm.tm_year, timep, hours);
	timep -= hours*60*60;

	localtime_r(&timep,&tm1);
	time->year	= tm1.tm_year + 1900 - 2000;
	time->month = tm1.tm_mon + 1;
	time->day	= tm1.tm_mday;
	time->hour	= tm1.tm_hour;
	time->minute= tm1.tm_min;
	time->second= tm1.tm_sec;
	DEBUG("tm1_year:%d,timep:%lu,hours:%d\n", tm1.tm_year, timep, hours);

	if(time->year > 38)
	{
		time->year	= 0;
		time->month = 1;
		time->day	= 1;
		time->hour	= 0;
		time->minute= 0;
		time->second= 0;
	}
	DEBUG("(%d)hours ago is:20%02d-%02d-%02d %02d:%02d:%02d\n", 
				hours,time->year,time->month,time->day,time->hour,time->minute,time->second);
}

CRecordManage* CRecordManage::m_pInstance = NULL;
CRecordManage *CRecordManage::Instance()
{
    if(!m_pInstance)
    {
        m_pInstance = new CRecordManage;
    }

    return m_pInstance;
}

CRecordManage::CRecordManage()
{
	m_pRecordThread = new CRecordThread();

    for(int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        pthread_mutex_init(&m_RecordLock[s32Chn], NULL);
    }
    pthread_rwlock_init(&m_RecScheduleLock, NULL);
	rs_memset_s(m_RecordState, BITS_TO_BYTES(MAX_CHN_NUM), 0, BITS_TO_BYTES(MAX_CHN_NUM));
	rs_memset_s(m_RecordControlBitmap, sizeof(m_RecordControlBitmap), 0, sizeof(m_RecordControlBitmap));
	rs_memset_s(m_CurRecType, sizeof(m_CurRecType), 0, sizeof(m_CurRecType));
	rs_memset_s(m_RecSchedule, sizeof(m_RecSchedule), 0, sizeof(m_RecSchedule));
	rs_memset_s(m_ManualRecording, sizeof(m_ManualRecording), 0, sizeof(m_ManualRecording));	
	rs_memset_s(m_ManualRecord, BITS_TO_BYTES(MAX_CHN_NUM), 0, BITS_TO_BYTES(MAX_CHN_NUM));
	rs_memset_s(m_CaptureState, BITS_TO_BYTES(MAX_CHN_NUM), 0, BITS_TO_BYTES(MAX_CHN_NUM));
	m_RecStop = 0;
}

CRecordManage::~CRecordManage()
{
    for(int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        pthread_mutex_destroy(&m_RecordLock[s32Chn]);
    }
	pthread_rwlock_destroy(&m_RecScheduleLock);
	delete m_pInstance;
}

RS_VOID CRecordManage::CheckRecordSchedule()
{
	RS_U8 u8RecSchedule[ALARM_MAX][BITS_TO_BYTES(MAX_CHN_NUM)];
    rs_memset_s(u8RecSchedule, sizeof(u8RecSchedule), 0, sizeof(u8RecSchedule));

    for(int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if(pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_REC_NORMAL, s32Chn))
        {
            SET_BIT(u8RecSchedule[ALARM_NORMAL_RECORD], s32Chn);
        }

        if(pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_REC_MOTION, s32Chn))
        {
            SET_BIT(u8RecSchedule[ALARM_MOTION], s32Chn);
        }

        if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
        {
            if(pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_REC_IO, s32Chn))
            {
                SET_BIT(u8RecSchedule[ALARM_IO], s32Chn);
            }
        }
              
        SET_BIT(u8RecSchedule[ALARM_OD], s32Chn);
        
        if(pIpcJParmManage().getFuncSwitch()->PirEnable)
        {  
            SET_BIT(u8RecSchedule[ALARM_MOTION_PIR], s32Chn);
        }

    #if defined(_SUPPORT_INT_V3_)
        if(CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_PID))
        {
            SET_BIT(u8RecSchedule[ALARM_PEAAREA], s32Chn);
        }

        if(CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_LCD))
        {
            SET_BIT(u8RecSchedule[ALARM_PEALINE], s32Chn);
        }

        if(CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_SOD))
        {
            SET_BIT(u8RecSchedule[ALARM_OSC], s32Chn);
        }

        if(CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_DLPD))
        {
        	SET_BIT(u8RecSchedule[ALARM_PD], s32Chn);
        }
		
		if(CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_MULTITYPE))
        {
        	SET_BIT(u8RecSchedule[ALARM_MULTITYPE], s32Chn);
        }

        if(CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_DLFD))
        {
            SET_BIT(u8RecSchedule[ALARM_FD], s32Chn);
            SET_BIT(u8RecSchedule[ALARM_FD_ATRRIBUTE], s32Chn);
        }
        
        if(CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_CC))
        {
            SET_BIT(u8RecSchedule[ALARM_CC], s32Chn);
            
        }

        if(CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_CD))
        {
            SET_BIT(u8RecSchedule[ALARM_CD], s32Chn);
        }

        if(CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_QD))
        {
			SET_BIT(u8RecSchedule[ALARM_QD], s32Chn);
        }

        if(CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_LPD))
        {
            SET_BIT(u8RecSchedule[ALARM_LPD], s32Chn);
        }

        if(CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_INTRUSION))
        {
            SET_BIT(u8RecSchedule[ALARM_INTRUSION], s32Chn);
        }

        if(CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_REGIONENTRANCE))
        {
            SET_BIT(u8RecSchedule[ALARM_REGIONENTRANCE], s32Chn);
        }

        if(CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_REGIONEXITING))
        {
            SET_BIT(u8RecSchedule[ALARM_REGIONEXITING], s32Chn);
        }
    #endif

        if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
        {
            SET_BIT(u8RecSchedule[ALARM_SOUND_DETECTION], s32Chn); 
        }

        if(pIpcJParmManage().getFuncSwitch()->SupportRSD)
        {
            SET_BIT(u8RecSchedule[ALARM_RSD], s32Chn);
        }

    #ifdef _SUPPORT_THERMAL_
        SET_BIT(u8RecSchedule[ALARM_FIREDETECTION], s32Chn);
        SET_BIT(u8RecSchedule[ALARM_MEASURE], s32Chn);
    #endif
    }

	pthread_rwlock_wrlock(&m_RecScheduleLock);
	rs_memcpy_s(m_RecSchedule, sizeof(m_RecSchedule), u8RecSchedule, sizeof(u8RecSchedule));
	pthread_rwlock_unlock(&m_RecScheduleLock);
}

RS_BOOL CRecordManage::CheckRecordCondition()
{
	for (RS_S32 i = 0; i < BITS_TO_BYTES(RCB_LAST); i++)
	{
		 
		if(m_RecordControlBitmap[i])
		{
			return RS_FALSE;
		}
	}

	return RS_TRUE; 
}

RS_VOID CRecordManage::DisableCapture()
{
	m_pRecordThread->StopCaptureThread();
}

RS_VOID CRecordManage::EnableCapture()
{
	m_pRecordThread->StartCaptureThread();	
}

RS_VOID CRecordManage::DisableRecord(recordcontrolbitmap_t reason)
{
    for(int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
	    pthread_mutex_lock(&m_RecordLock[s32Chn]);

	m_RecStop = 1;	
	if ((reason > RCB_FIRST) && (reason < RCB_LAST))
	{
		DEBUG("DisableRecord StopRecord start:");
		
		for (channelid_t i = 0; i < MAX_CHN_NUM; i++)
		{
			if (CHK_BIT(m_RecordState, i)) 
			{
				StopRecord(i, RS_FALSE);
				CLR_BIT(m_RecordState, i);
				m_CurRecType[i] = 0;
				m_ManualRecording[i] = RS_FALSE;
			}
		}
		
		DEBUG("DisableRecord StopRecord succ!:");
		SET_BIT(m_RecordControlBitmap, reason);
	}
	
	m_pRecordThread->StopRecordThread();
	m_RecStop = 0;

    for(int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
	    pthread_mutex_unlock(&m_RecordLock[s32Chn]);
}

RS_VOID CRecordManage::EnableRecord(recordcontrolbitmap_t reason)
{
    for(int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
	    pthread_mutex_lock(&m_RecordLock[s32Chn]);
	
	if((reason > RCB_FIRST) && (reason < RCB_LAST))
	{
		CLR_BIT(m_RecordControlBitmap, reason);
	}
	
	m_pRecordThread->StartRecordThread();

    for(int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
	    pthread_mutex_unlock(&m_RecordLock[s32Chn]);
}

RS_S32 CRecordManage::StartManualRecord(channelid_t chn)
{
	pthread_mutex_lock(&m_RecordLock[chn]);

    //const IpcSysJsonPara::RecGeneralParam_t* pRecGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RecGeneralParam_t>(IpcSysJsonPara::TYPE_RECORD_GENERAL);
    const IpcSysJsonPara::RecGeneralParam_t* pRecGenParam = NULL;
	GetStructPtrM(pRecGenParam, IpcSysJsonPara::RecGeneralParam_t, IpcSysJsonPara::TYPE_RECORD_GENERAL);
	
	if (pRecGenParam[chn].ChnSwitch == SWITCH_OFF)
	{
		DEBUG("chn%d invalid param\n", chn);
		goto FAILED;
	}

	if(!m_pRecordThread->IsHddCanBeWrite())
	{
		DEBUG("chn%d Hdd Error Or NoSpace\n", chn);
		goto FAILED;
	}

	DEBUG("StartManualRecord(%d) ok\n", chn);

	SET_BIT(m_ManualRecord, chn);
	pthread_mutex_unlock(&m_RecordLock[chn]);
	return 0;

FAILED:
	pthread_mutex_unlock(&m_RecordLock[chn]);
	return -1;
}

RS_S32 CRecordManage::StopManualRecord(channelid_t chn)
{
	pthread_mutex_lock(&m_RecordLock[chn]);
	CLR_BIT(m_ManualRecord, chn); 
	
	if((CHK_BIT(m_RecordState, chn)) && m_ManualRecording[chn] == RS_TRUE)
	{
		 
		if (StopRecord(chn, RS_FALSE) != 0)
		{
			DEBUG("chn%d Stop Manual Record failed!\n", chn);
		}
		
		m_ManualRecording[chn] = RS_FALSE;
		CLR_BIT(m_RecordState, chn); 
		m_CurRecType[chn] = 0;
		pthread_mutex_unlock(&m_RecordLock[chn]);
		DEBUG("chn%d Stop Manual Record success!\n", chn);

		return 0;
	}
	pthread_mutex_unlock(&m_RecordLock[chn]);

	return -1;
}

RS_S32 CRecordManage::StartRecord(channelid_t chn, RECORD_TYPE_E type, RS_BOOL lock)
{
	if (lock)
	{
		pthread_mutex_lock(&m_RecordLock[chn]);
	}

	MENC_STREAM_TYPE_E streamType = MENC_TYPE_BIGSTREAM;
    //const IpcSysJsonPara::RecGeneralParam_t* pRecGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RecGeneralParam_t>(IpcSysJsonPara::TYPE_RECORD_GENERAL);
    const IpcSysJsonPara::RecGeneralParam_t* pRecGenParam = NULL;
	GetStructPtrM(pRecGenParam, IpcSysJsonPara::RecGeneralParam_t, IpcSysJsonPara::TYPE_RECORD_GENERAL);
    //const IpcSysJsonPara::CameraParam_t* pCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
    const IpcSysJsonPara::CameraParam_t* pCamera = NULL;
	GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
	rec_attr_t RecAttr;
	
	if (pRecGenParam[chn].ChnSwitch == SWITCH_OFF)
	{
		goto FAILED;
	}

	if ((chn >= MAX_CHN_NUM) || type == RCT_IDLE)
	{
		DEBUG("invalid parameter:%d, %d\n", chn, type);
		goto FAILED;
	}
	
	if (CHK_BIT(m_RecordState, chn))
	{
		DEBUG( "chn%d is recording now\n", chn);
		goto FAILED;
	}

	if (!CheckRecordCondition())
	{
		DEBUG("chn%d Record Condition is not enougth\n", chn);
		goto FAILED;
	}

	if (!m_pRecordThread->IsHddCanBeWrite())
	{
		DEBUG("chn%d Hdd Lost , NoSpace ,or read only\n", chn);
		goto FAILED;
	}

	switch (pCamera[chn].FlickerCtrl)
	{
		case 0:
		default:
			RecAttr.rec_norm = REC_PAL;
			break;
		case 1:
			RecAttr.rec_norm = REC_NTSC;
			break;
	}
	
	RecAttr.rec_resolution = REC_D1;
	RecAttr.rec_type = type;

	if(pRecGenParam[chn].RecStreamMode == 1)
	{
		streamType = MENC_TYPE_SMALLSTREAM;
	}
	
    if (m_pRecordThread->StartRecord(chn, &RecAttr, GetPreRecordTime(chn), streamType))
	{
		goto FAILED;
	}
	
	if (lock)
	{
		pthread_mutex_unlock(&m_RecordLock[chn]);
	}
	return 0;

FAILED:
	if (lock)
	{
		pthread_mutex_unlock(&m_RecordLock[chn]);
	}
	
	return -1;
}

RS_S32 CRecordManage::OverWriteRecord(record_time_t *p_time,RS_BOOL lock)
{
	if(lock)
	{
        for(int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
		    pthread_mutex_lock(&m_RecordLock[s32Chn]);
	}

	if(m_pRecordThread->OverWriteRecord(p_time))
	{
		goto FAILED;
	}
	if(lock)
	{
        for(int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
		    pthread_mutex_unlock(&m_RecordLock[s32Chn]);
	}
	return 0;

FAILED:
	if(lock)
	{
		for(int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
		    pthread_mutex_unlock(&m_RecordLock[s32Chn]);
	}
	return -1;
}

RS_S32 CRecordManage::StopRecord(channelid_t chn, RS_BOOL lock)
{
	if(lock)
	{
		pthread_mutex_lock(&m_RecordLock[chn]);
	}
	if(chn >= MAX_CHN_NUM)
	{
		goto FAILED;
	}
	if(CHK_BIT(m_RecordState, chn) == 0)
	{
		goto FAILED;
	}
	m_pRecordThread->StopRecord(chn);
	if(lock)
	{
		pthread_mutex_unlock(&m_RecordLock[chn]);
	}
	return 0;
FAILED:
	if(lock)
	{
		pthread_mutex_unlock(&m_RecordLock[chn]);
	}

	return -1;
}

RS_S32 CRecordManage::ResetRecord(channelid_t chn, RECORD_TYPE_E type, RS_BOOL lock)
{
	if (lock)
	{
		pthread_mutex_lock(&m_RecordLock[chn]);
	}

	MENC_STREAM_TYPE_E streamType = MENC_TYPE_BIGSTREAM;
    //const IpcSysJsonPara::RecGeneralParam_t* pRecGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RecGeneralParam_t>(IpcSysJsonPara::TYPE_RECORD_GENERAL);
	const IpcSysJsonPara::RecGeneralParam_t* pRecGenParam = NULL;
	GetStructPtrM(pRecGenParam, IpcSysJsonPara::RecGeneralParam_t, IpcSysJsonPara::TYPE_RECORD_GENERAL);
    //const IpcSysJsonPara::CameraParam_t* pCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
    const IpcSysJsonPara::CameraParam_t* pCamera = NULL;
	GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
	rec_attr_t RecAttr;

	if (pRecGenParam[chn].ChnSwitch == SWITCH_OFF)
	{
		goto FAILED;
	}
		
	if ((chn >= MAX_CHN_NUM) || type == RCT_IDLE)
	{
		DEBUG("invalid parameter:%d, %d\n", chn, type);
		goto FAILED;
	}

	if (!CheckRecordCondition())
	{
		DEBUG("chn%d Record Condition is not enougth\n", chn);
		goto FAILED;
	}

	if (!m_pRecordThread->IsHddCanBeWrite())
	{
		DEBUG("chn%d Hdd Lost , NoSpace ,or read only\n", chn);
		goto FAILED;
	}	

	switch (pCamera[chn].FlickerCtrl)
	{
		case 0:
		default:
			RecAttr.rec_norm = REC_PAL;
			break;
		case 1:
			RecAttr.rec_norm = REC_NTSC;
			break;
	}
	
	RecAttr.rec_resolution = REC_D1;
	RecAttr.rec_type = type;
	
	if(pRecGenParam[chn].RecStreamMode == 1)
	{
		streamType = MENC_TYPE_SMALLSTREAM;
	}

    if (m_pRecordThread->ResetRecord(chn, &RecAttr, GetPreRecordTime(chn), streamType))
	{
		goto FAILED;
	}
	
	if(lock)
	{
		pthread_mutex_unlock(&m_RecordLock[chn]);
	}
	
	return 0;

FAILED:
	if(lock)
	{
		pthread_mutex_unlock(&m_RecordLock[chn]);
	}
	
	return -1;
}

RS_S32 CRecordManage::UpdateRecordBuffer(RS_U32 ChnFlag)
{
	RS_S32 ret = 0;

	for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
	{
	    pthread_mutex_lock(&m_RecordLock[i]);
		if (CHK_BIT_BYTE(m_RecordState, i) && CHK_BIT_UNINT(&ChnFlag, i))
		{
			ret += ResetRecord(i, m_CurRecType[i], RS_FALSE);
		}
        pthread_mutex_unlock(&m_RecordLock[i]);
	}

	return ret;
}

RS_VOID CRecordManage::ContralCmdRecord(int *pProcCmd, unsigned int cmdSz)
{
	int i = 0;

	for(i=0;i<cmdSz;i++)
	{
		switch (pProcCmd[i])
		{
			case STOP_START_RECORD:
				if (0 == ResetRecord(i, m_CurRecType[i], RS_FALSE))
				{
					if (CHK_BIT(m_ManualRecord, i))
					{
						m_ManualRecording[i] = RS_TRUE;
					}
				}
				else
				{
					CLR_BIT(m_RecordState, i);
				}
				break;
			case ONLY_START_RECORD: 
				if (0 == StartRecord(i, m_CurRecType[i], RS_FALSE))
				{
					SET_BIT(m_RecordState, i);
					if (CHK_BIT(m_ManualRecord, i))
					{
						m_ManualRecording[i] = RS_TRUE;
					}
				}
				break;
			case ONLY_STOP_RECORD: 
				StopRecord(i, RS_FALSE);
				CLR_BIT(m_RecordState, i);
				m_CurRecType[i] = 0;
				m_ManualRecording[i] = RS_FALSE;				
				break;
			default:
				break;
		}
	}
}

RS_VOID CRecordManage::ProcessAlarmEventRecord(unsigned long long *pNewRecType)
{
	int i = 0;
	RS_S32 process[MAX_CHN_NUM] = {0};
    //const IpcSysJsonPara::RecGeneralParam_t* pRecGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RecGeneralParam_t>(IpcSysJsonPara::TYPE_RECORD_GENERAL);
    const IpcSysJsonPara::RecGeneralParam_t* pRecGenParam = NULL;
	GetStructPtrM(pRecGenParam, IpcSysJsonPara::RecGeneralParam_t, IpcSysJsonPara::TYPE_RECORD_GENERAL);

    for(int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
	    pthread_mutex_lock(&m_RecordLock[s32Chn]);

	 
	if (!m_pRecordThread->IsHddCanBeWrite() || !CheckRecordCondition())
	{
		for (i = 0; i < MAX_CHN_NUM; i++)
		{
			if (CHK_BIT(m_RecordState, i)) 
			{
				DEBUG("chn%d not enough hdd free space\n", i);
				process[i] = ONLY_STOP_RECORD;
			}
			else
			{
				 
				process[i] = RECORD_DO_NOTHING;
			}
		}

		ContralCmdRecord(process, MAX_CHN_NUM);

        for(int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
		    pthread_mutex_unlock(&m_RecordLock[s32Chn]);

        return;
	}
	
	for (i = 0; i < MAX_CHN_NUM; i++) 
	{
		unsigned long long tRecType = pNewRecType[i];
		process[i] = RECORD_DO_NOTHING; 
		
		 
		if (pRecGenParam[i].ChnSwitch == SWITCH_OFF)
		{
			if (CHK_BIT(m_RecordState, i) 
				|| (CHK_BIT(m_ManualRecord, i) && m_ManualRecording[i] == RS_TRUE)) 
			{
				DEBUG("chn%d is Closed\n", i);
				process[i] = ONLY_STOP_RECORD;
			}
			continue;
		}

		/*       ，                 
 
		 */
		if (CHK_BIT(m_ManualRecord, i) && m_ManualRecording[i] == RS_FALSE)
		{
			unsigned long long tempRecType = m_CurRecType[i];
			
			if(RS_TRUE == m_ManualRecording[i])	
			{	 
				continue;
			}
			
			tempRecType = tempRecType & (~REC_NORMAL);
			if (CHK_BIT(m_RecordState, i))
			{
				if(0 == tempRecType)
				{
					m_CurRecType[i] = REC_NORMAL;
					process[i] = STOP_START_RECORD;
				}
				else
				{	 
					continue;
				}
			}
			else
			{
				m_CurRecType[i] = REC_NORMAL;
				process[i] = ONLY_START_RECORD;
			}

			continue;
		}

		if (CHK_BIT(m_RecordState, i))
		{
			if (tRecType == 0)
			{
				process[i] = ONLY_STOP_RECORD;
			}
			else if (m_CurRecType[i] != tRecType)
			{
				process[i] = STOP_START_RECORD;
			}
			else
			{
				process[i] = RECORD_DO_NOTHING;
			}
		}
		else
		{
			if(tRecType)
			{
				process[i] = ONLY_START_RECORD;
			}
		}

		if(RECORD_DO_NOTHING != process[i])
		{
			CDEBUG(DBG_COLOR_YELLOW, "[CH%d] process = %d, RecType: %u -> %u!", i + 1, process[i], m_CurRecType[i], tRecType);
		}
		m_CurRecType[i] = tRecType;
	}

	ContralCmdRecord(process, MAX_CHN_NUM);

    for(int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
	    pthread_mutex_unlock(&m_RecordLock[s32Chn]);
}

RS_VOID CRecordManage::ProcessRecord(const DateTime_t* pRtcTime, RS_BOOL bNewDay)
{
	if (bNewDay == RS_TRUE)
	{
        const IpcSysJsonPara::StorageDevParam_t* pStorageParam = NULL;
		GetStructPtrM(pStorageParam, IpcSysJsonPara::StorageDevParam_t, IpcSysJsonPara::TYPE_STORAGE_DEVICE);
		int Readex = 0;
		record_time_t tTime;

		DEBUG("new day:%04d-%02d-%02d %02d:%02d:%02d\n", pRtcTime->year, pRtcTime->month,
				pRtcTime->day, pRtcTime->hour, pRtcTime->minute, pRtcTime->second);

		if (0 < pStorageParam->OverWriteSwitch && 0 < pStorageParam->OverWritePeriod)
		{
			record_time_t time{};
            time.year   = pRtcTime->year - 2000;
            time.month  = pRtcTime->month;
            time.day    = pRtcTime->day;
            time.hour   = pRtcTime->hour;
            time.minute = pRtcTime->minute;
            time.second = pRtcTime->second;
			GetBeforeDay(&time, pStorageParam->OverWritePeriod);

			 
			OverWriteRecord(&time, RS_TRUE);
		}
	}
}

RS_S32 CRecordManage::GetPreRecordTime(RS_S32 chn)
{
    //const IpcSysJsonPara::RecGeneralParam_t* pRecGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::RecGeneralParam_t>(IpcSysJsonPara::TYPE_RECORD_GENERAL);
    const IpcSysJsonPara::RecGeneralParam_t* pRecGenParam = NULL;
	GetStructPtrM(pRecGenParam, IpcSysJsonPara::RecGeneralParam_t, IpcSysJsonPara::TYPE_RECORD_GENERAL);
	switch (pRecGenParam[chn].PreRecSwitch)
	{
	#ifdef __PLATFORM_MTK_SSC327DE__
		case 0:
		default:
			return 4;
			break;
	#else
		case 0:
		default:
			return 3;
			break;
	#endif
		case 1:
			return 10;
			break;
	}

	return -1;
}

RS_VOID CRecordManage::GetAlarmRecScheduleState(AlarmType_E eAlarmType, RS_U8 u8AlarmRecScheduleState[BITS_TO_BYTES(MAX_CHN_NUM)])
{
	if (!u8AlarmRecScheduleState)
	{
		return;
	}

	pthread_rwlock_rdlock(&m_RecScheduleLock);
	rs_memcpy_s(u8AlarmRecScheduleState, BITS_TO_BYTES(MAX_CHN_NUM), m_RecSchedule[eAlarmType], BITS_TO_BYTES(MAX_CHN_NUM));
	pthread_rwlock_unlock(&m_RecScheduleLock);
}

RS_VOID CRecordManage::GetCurRecordStateAndType(RS_U8 u8RecordState[BITS_TO_BYTES(MAX_CHN_NUM)], RECORD_TYPE_E eCurRecType[MAX_CHN_NUM])
{
	if (u8RecordState)
	{
		rs_memcpy_s(u8RecordState, BITS_TO_BYTES(MAX_CHN_NUM), m_RecordState, BITS_TO_BYTES(MAX_CHN_NUM));
	}

	if (eCurRecType)
	{
		rs_memcpy_s(eCurRecType, sizeof(m_CurRecType), m_CurRecType, sizeof(m_CurRecType));
	}
}

RS_VOID CRecordManage::ResetRecordHddFlag()
{
	m_pRecordThread->SetValidHddFlag((CHddManage::Instance()->GetValidHddNum() > 0) ? RS_TRUE : RS_FALSE);
}

RS_VOID CRecordManage::SetHddOverWrite()
{
    //const IpcSysJsonPara::StorageDevParam_t* pstStorageParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::StorageDevParam_t>(IpcSysJsonPara::TYPE_STORAGE_DEVICE);
    const IpcSysJsonPara::StorageDevParam_t* pstStorageParam = NULL;
	GetStructPtrM(pstStorageParam, IpcSysJsonPara::StorageDevParam_t, IpcSysJsonPara::TYPE_STORAGE_DEVICE);
	m_pRecordThread->SetHddOverWriteSwitch(pstStorageParam->OverWriteSwitch ? RS_TRUE : RS_FALSE, pstStorageParam->OverWritePeriod);
}

RS_VOID CRecordManage::ResetHdd()
{
	ResetRecordHddFlag();
	SetHddOverWrite();
}

RS_U32 CRecordManage::GetAlarmRecordDelay(RS_U8 delay)
{
	RS_U32 recDelayTime = 0;
	switch(delay)
	{
		case 0:
			recDelayTime = 5;
			break;
		case 1:
			recDelayTime = 10;
			break;
		case 2:
			recDelayTime = 20;
			break;
		case 3:
			recDelayTime = 30;
			break;
		case 254:
			recDelayTime = 2;
			break;		
		default:
			recDelayTime = 10;
			break;
	}
	return recDelayTime;
}
