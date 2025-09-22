/************************************************************
	
	FileName: recordmanage.h
	Author:        Version :          Date:
	Description:    
	Version:         
	Function List:  
	1.          
	History:         
	<author>  <time>   <version >   <desc>
************************************************************/

#ifndef __RECORD_MANAGE_H__
#define __RECORD_MANAGE_H__

#include "commonfunc.h"
#include "hddmanage.h"
#include "commonthread.h"
#include "rfs.h"
#include "bitoperation.h"
#define RECORD_DO_NOTHING    0 
#define ONLY_STOP_RECORD     1 
#define ONLY_START_RECORD    2 
#define STOP_START_RECORD    3 

typedef enum _recordcontrolbitmap_{
	RCB_FIRST = 0,
	RCB_MODIFY_SYSPARA, 
	RCB_MODIFY_SYSCOLOK, 
	RCB_SOFTWARE_UPDATE, 
	RCB_FORMAT_HDD,
	RCB_ENCODER_REASON,
	RCB_RESTART_MACHINE,
	RCB_CHANGE_HDD,
	RCB_LAST
}recordcontrolbitmap_t;

typedef struct _MDStateInfo_S
{
	RS_S32 ChnId;
	RS_U32 MDState[18];
	record_time_t MDtime;
}MDStateInfo_S;
typedef struct _MDStateRngBuf_S
{
	RS_S32 WriteIndex;
	RS_S32 ReadIndex;
	RS_S32 FreeCnt;    
	RS_S32 UsedCnt;   
	MDStateInfo_S *pMDStateInfo;
}MDStateRngBuf_S;


class MainThread;
class CRecordThread;
class CHddManage;

class CRecordManage
{
public:
	static CRecordManage* Instance();
	CRecordManage();
	~CRecordManage();
	
	RS_BOOL CheckRecordCondition();
	RS_VOID CheckRecordSchedule();
	RS_VOID DisableRecord(recordcontrolbitmap_t reason);
	RS_VOID EnableRecord(recordcontrolbitmap_t reason);
	RS_S32 StartManualRecord(channelid_t chn);
	RS_S32 StopManualRecord(channelid_t chn);
	RS_S32 StartRecord(channelid_t chn, RECORD_TYPE_E type, RS_BOOL lock);
	RS_S32 OverWriteRecord(record_time_t *p_time,RS_BOOL lock);
	RS_S32 StopRecord(channelid_t chn, RS_BOOL lock);
	RS_S32 ResetRecord(channelid_t chn, RECORD_TYPE_E type, RS_BOOL lock);
	RS_S32 UpdateRecordBuffer(RS_U32 ChnFlag);
	RS_VOID ProcessAlarmEventRecord(unsigned long long *pNewRecType);
	RS_VOID ProcessRecord(const DateTime_t* pRtcTime, RS_BOOL bNewDay);
	RS_VOID GetAlarmRecScheduleState(AlarmType_E eAlarmType, RS_U8 u8AlarmRecScheduleState[BITS_TO_BYTES(MAX_CHN_NUM)]);
	RS_VOID GetCurRecordStateAndType(RS_U8 u8RecordState[BITS_TO_BYTES(MAX_CHN_NUM)], RECORD_TYPE_E eCurRecType[MAX_CHN_NUM]);
	RS_VOID ResetRecordHddFlag();
	RS_VOID ResetHdd();
	static RS_U32 GetAlarmRecordDelay(RS_U8 delay);
	RS_VOID SetHddOverWrite();
    RS_S32 CheckCaptureParam(RS_S32 chn);
    RS_VOID CheckCaptureEnable();
	RS_VOID DisableCapture();
	RS_VOID EnableCapture();
	CRecordThread * GetRecordThreadPtr() {return         m_pRecordThread;}
	RS_U8 GetRecStop() {return m_RecStop;}

	modCommon::Mutex& GetrfsWrtMutex()	{return _rfsWrtMutx;}
	
private:
	RS_S32 GetPreRecordTime(RS_S32 chn);
	RS_VOID ContralCmdRecord(int *pProcCmd, unsigned int cmdSz);

	CRecordThread *m_pRecordThread;
	MainThread *m_pMainThread;
	static CRecordManage *m_pInstance;
	pthread_mutex_t m_RecordLock[MAX_CHN_NUM];
	pthread_rwlock_t m_RecScheduleLock;	
	RS_U8 m_RecordState[BITS_TO_BYTES(MAX_CHN_NUM)];
	RS_U8 m_RecordControlBitmap[BITS_TO_BYTES(RCB_LAST)];
	RECORD_TYPE_E m_CurRecType[MAX_CHN_NUM]; 
	RS_U8 m_RecSchedule[ALARM_MAX][BITS_TO_BYTES(MAX_CHN_NUM)];
	RS_U8 m_ManualRecord[BITS_TO_BYTES(MAX_CHN_NUM)];
	RS_U8 m_ManualRecording[MAX_CHN_NUM];
	RS_U8 m_CaptureState[BITS_TO_BYTES(MAX_CHN_NUM)];
	RS_U8 m_RecStop;
	modCommon::Mutex _rfsWrtMutx;  
};
#endif/*__RECORDMANAGE_H__*/

