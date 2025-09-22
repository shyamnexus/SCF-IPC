/********************************************************
  File name: dst.h
  Author:wz gx
  Date: 2014/12/08
  Description: dst
********************************************************/
#ifndef _RS_DST_H_
#define _RS_DST_H_

#include "commondef.h"
#include "json_param.h"

typedef enum _dst_status_e_
{
	E_IN_RANGE,		
	E_OUT_RANGE,	
	E_NONE,
}DstStatus_E;

class Dst
{
public:
	static Dst* Instance();
	Dst();
	~Dst();
	
	 
	RS_VOID ProcessDstTime();
	 
	RS_VOID RecoverDstTime(DateTime_t *dateTime);
	 
	RS_VOID CalStartAndEndTime(IpcSysJsonPara::DstParam_t& dstParam);
private:
	DstStatus_E CalRtcTimeAndDstTime(IpcSysJsonPara::DstParam_t stNewDstParam);
	RS_VOID DstModifySystemTime(RS_BOOL bAdd, RS_S32 offset);
	RS_VOID RtcAddHour(RS_BOOL bAdd, RS_S32 offset, DateTime_t *dateTime);
	RS_S32 WhichDayOfMonth(RS_U8 year, RS_U8 month, RS_U8 whitchWeek, RS_U8 weekDay);
	RS_U8 WhichWeekOfMonth(Week_E weekday, RS_U8 month, RS_U8 year);

	static Dst *m_pInstance;
	DateTime_t          m_rtcTime;
	IpcSysJsonPara::DstParam_t			m_stDstParamBp;
	pthread_mutex_t     m_dstLock;
};

#endif

