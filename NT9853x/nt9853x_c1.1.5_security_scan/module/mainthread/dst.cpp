/********************************************************
  File name: dst.cpp
  Author:wz gx
  Date: 2014/12/08
  Description: dst
********************************************************/
#include "mainthread.h"
#include "dst.h"
#include "systimemanage.h"
#include "json_param_manage.h"

Dst* Dst::m_pInstance = NULL;
Dst *Dst::Instance()
{
    if(!m_pInstance)
    {
        m_pInstance = new Dst;
    }

    return m_pInstance;
}

Dst::Dst()
{
	m_stDstParamBp = {0};
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_DST, m_stDstParamBp);
	rs_memset_s(&m_rtcTime, sizeof(m_rtcTime), 0, sizeof(m_rtcTime));
	pthread_mutex_init(&m_dstLock, NULL);
}

Dst::~Dst()
{
	pthread_mutex_destroy(&m_dstLock);
}

RS_VOID Dst::ProcessDstTime()
{
	pthread_mutex_lock(&m_dstLock);
	
	
    m_rtcTime = SysTimeManage::GetSysTime();
	m_rtcTime.year -= 2000;
	
	IpcSysJsonPara::DstParam_t stDstParam = {0}, stDstParamBp = {0};
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_DST, stDstParam);
	rs_memcpy_s(&stDstParamBp, sizeof(IpcSysJsonPara::DstParam_t), &stDstParam, sizeof(IpcSysJsonPara::DstParam_t));

	
	CalStartAndEndTime(stDstParam);
	//DEBUG("start:%ld, end:%ld", stDstParam.StartSecond, stDstParam.EndSecond);
	
	
	DstStatus_E eRetStatus = CalRtcTimeAndDstTime(stDstParam);

	if(eRetStatus == E_IN_RANGE)
	{
		if(m_stDstParamBp.DstSwitch != stDstParam.DstSwitch)	
		{
			if(stDstParam.DstSwitch && RS_FALSE == stDstParam.HaveDstTime)	
			{
				DstModifySystemTime(RS_TRUE, stDstParam.OffSet + 1);
				stDstParam.HaveDstTime = RS_TRUE;
			}
			else if(SWITCH_OFF == stDstParam.DstSwitch && RS_TRUE == stDstParam.HaveDstTime)	
			{
				DstModifySystemTime(RS_FALSE, m_stDstParamBp.OffSet + 1);
				stDstParam.HaveDstTime = RS_FALSE;
			}
		}
		else if(m_stDstParamBp.OffSet != stDstParam.OffSet)	
		{
			if(stDstParam.DstSwitch)
			{
				RS_S32 s32OffSet = (stDstParam.OffSet + 1) - (m_stDstParamBp.OffSet + 1);	

				if(s32OffSet > 0)	//1hour -> 2hour
				{
					if(m_stDstParamBp.HaveDstTime == RS_FALSE)
						DstModifySystemTime(RS_TRUE, s32OffSet + 1);
					else
						DstModifySystemTime(RS_TRUE, s32OffSet);
				}
				else	//2hour -> 1hour
				{
					if(m_stDstParamBp.HaveDstTime == RS_FALSE)
						DstModifySystemTime(RS_TRUE, -s32OffSet);
					else
						DstModifySystemTime(RS_FALSE, -s32OffSet);
				}
				
				stDstParam.HaveDstTime = RS_TRUE;
			}
		}
		else if(m_stDstParamBp.HaveDstTime == RS_FALSE)	
		{
			if(stDstParam.DstSwitch)
			{
				DstModifySystemTime(RS_TRUE, stDstParam.OffSet + 1);
				stDstParam.HaveDstTime = RS_TRUE;
			}
		}
	}
	else if(eRetStatus == E_OUT_RANGE)
	{
		
		//DEBUG("DstModifySystemTime____[%d]",m_stDstParamBp.HaveDstTime);
		if(m_stDstParamBp.HaveDstTime)
		{
			DstModifySystemTime(RS_FALSE, m_stDstParamBp.OffSet + 1);
			stDstParam.HaveDstTime = RS_FALSE;
		}
	}

	if(memcmp(&stDstParamBp, &stDstParam, sizeof(IpcSysJsonPara::DstParam_t)))
	{
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_DST, stDstParam, true);
	}

	if(memcmp(&m_stDstParamBp, &stDstParam, sizeof(IpcSysJsonPara::DstParam_t)))
	{
		rs_memcpy_s(&m_stDstParamBp, sizeof(IpcSysJsonPara::DstParam_t), &stDstParam, sizeof(IpcSysJsonPara::DstParam_t));
	}
	
	pthread_mutex_unlock(&m_dstLock);
}

RS_VOID Dst::CalStartAndEndTime(IpcSysJsonPara::DstParam_t& DstParam)
{
	struct tm CurTime, DstStartTime, DstEndTime;
	time_t CurTimeSec, DstStartSec, DstEndSec;

	if(DstParam.DstMode == 0)	//By week
	{
		 
		rs_memset_s(&CurTime, sizeof(CurTime), 0, sizeof(CurTime));
		CurTime.tm_year = m_rtcTime.year + 2000 - 1900;
		CurTime.tm_mon  = m_rtcTime.month - 1;
		CurTime.tm_mday = m_rtcTime.day;
		CurTime.tm_hour = m_rtcTime.hour;
		CurTime.tm_min  = m_rtcTime.minute;
		CurTime.tm_sec  = m_rtcTime.second;
		CurTimeSec = mktime(&CurTime);	

		if (CurTimeSec < 0)
	    {
			DEBUG("mktime error! (%ld)", CurTimeSec);
	    }

	    //if(m_stDstParamBp.HaveDstTime)
    	{
    		//CurTimeSec -= (m_stDstParamBp.OffSet + 1) * 3600;
    	}

	     
	    rs_memset_s(&DstStartTime, sizeof(DstStartTime), 0, sizeof(DstStartTime));
	    DstStartTime.tm_year = m_rtcTime.year + 2000 - 1900;
	    DstStartTime.tm_mon  = DstParam.StartMonth;
		DstStartTime.tm_mday = WhichDayOfMonth(m_rtcTime.year, DstParam.StartMonth + 1, DstParam.StartWeek + 1, DstParam.StartWeekDay);
		DstStartTime.tm_hour = DstParam.StartHour[0];
		DstStartTime.tm_min  = DstParam.StartHour[1];
		DstStartTime.tm_sec  = DstParam.StartHour[2];
		DstStartSec = mktime(&DstStartTime);	

		if (DstStartSec < 0)
	    {
			DEBUG("mktime error! (%ld)", DstStartSec);
	    }

		 
		rs_memset_s(&DstEndTime, sizeof(DstEndTime), 0, sizeof(DstEndTime));
		DstEndTime.tm_year = m_rtcTime.year + 2000 - 1900;
		DstEndTime.tm_mon  = DstParam.EndMonth;
		DstEndTime.tm_mday = WhichDayOfMonth(m_rtcTime.year, DstParam.EndMonth + 1, DstParam.EndWeek + 1, DstParam.EndWeekDay);
		DstEndTime.tm_hour = DstParam.EndHour[0];
		DstEndTime.tm_min  = DstParam.EndHour[1];
		DstEndTime.tm_sec  = DstParam.EndHour[2];
		DstEndSec = mktime(&DstEndTime);	

		if (DstEndSec < 0)
	    {
			DEBUG("mktime error! (%ld)", DstEndSec);
	    }

		if(DstParam.StartMonth < DstParam.EndMonth)	
		{
		    if(CurTimeSec >= DstEndSec)	
		    {
				 
				DstStartTime.tm_year = m_rtcTime.year + 1 + 2000 - 1900;
				DstStartTime.tm_mday = WhichDayOfMonth(m_rtcTime.year + 1, DstParam.StartMonth + 1, DstParam.StartWeek + 1, DstParam.StartWeekDay);
				DstStartSec = mktime(&DstStartTime);	

				if (DstStartSec < 0)
			    {
					DEBUG("mktime error! (%ld)", DstStartSec);
			    }

			     
				DstEndTime.tm_year = m_rtcTime.year + 1 + 2000 - 1900;
				DstEndTime.tm_mday = WhichDayOfMonth(m_rtcTime.year + 1, DstParam.EndMonth + 1, DstParam.EndWeek + 1, DstParam.EndWeekDay);
				DstEndSec = mktime(&DstEndTime);	

				if (DstEndSec < 0)
			    {
					DEBUG("mktime error! (%ld)", DstEndSec);
			    }
		    }
		}
        else if(DstParam.StartMonth == DstParam.EndMonth)
        {
            if(DstStartSec > DstEndSec) 
            {
                if(CurTimeSec < DstEndSec)
                {
                     
                    DstStartTime.tm_year = m_rtcTime.year - 1 + 2000 - 1900;
                    DstStartTime.tm_mday = WhichDayOfMonth(m_rtcTime.year - 1, DstParam.StartMonth + 1, DstParam.StartWeek + 1, DstParam.StartWeekDay);
                    DstStartSec = mktime(&DstStartTime);	

                    if (DstStartSec < 0)
                    {
                        DEBUG("mktime error! (%ld)", DstStartSec);
                    }
                }
                else
                {
                     
                    DstEndTime.tm_year = m_rtcTime.year + 1 + 2000 - 1900;
                    DstEndTime.tm_mday = WhichDayOfMonth(m_rtcTime.year + 1, DstParam.EndMonth + 1, DstParam.EndWeek + 1, DstParam.EndWeekDay);
                    DstEndSec = mktime(&DstEndTime);	

                    if (DstEndSec < 0)
                    {
                        DEBUG("mktime error! (%ld)", DstEndSec);
                    }
                }
            }
        }
		else	
		{
			if(CurTimeSec < DstEndSec)	
		    {
				 
				DstStartTime.tm_year = m_rtcTime.year - 1 + 2000 - 1900;
				DstStartTime.tm_mday = WhichDayOfMonth(m_rtcTime.year - 1, DstParam.StartMonth + 1, DstParam.StartWeek + 1, DstParam.StartWeekDay);
				DstStartSec = mktime(&DstStartTime);	

				if (DstStartSec < 0)
			    {
					DEBUG("mktime error! (%ld)", DstStartSec);
			    }
		    }
		    else	
		    {
			     
				DstEndTime.tm_year = m_rtcTime.year + 1 + 2000 - 1900;
				DstEndTime.tm_mday = WhichDayOfMonth(m_rtcTime.year + 1, DstParam.EndMonth + 1, DstParam.EndWeek + 1, DstParam.EndWeekDay);
				DstEndSec = mktime(&DstEndTime);	

				if (DstEndSec < 0)
			    {
					DEBUG("mktime error! (%ld)", DstEndSec);
			    }
		    }
		}
	}
	else	//By date
	{
		 
		rs_memset_s(&DstStartTime, sizeof(DstStartTime), 0, sizeof(DstStartTime));
		DstStartTime.tm_year = DstParam.StartDate[0] + 2000 - 1900;
		DstStartTime.tm_mon  = DstParam.StartDate[1] - 1;
		DstStartTime.tm_mday = DstParam.StartDate[2];
		DstStartTime.tm_hour = DstParam.StartHour[0];
		DstStartTime.tm_min  = DstParam.StartHour[1];
		DstStartTime.tm_sec  = DstParam.StartHour[2];
		DstStartSec = mktime(&DstStartTime);	

		if (DstStartSec < 0)
	    {
			DEBUG("mktime error! (%ld)", DstStartSec);
	    }

	     
		rs_memset_s(&DstEndTime, sizeof(DstEndTime), 0, sizeof(DstEndTime));
		DstEndTime.tm_year = DstParam.EndDate[0] + 2000 - 1900;
		DstEndTime.tm_mon  = DstParam.EndDate[1] - 1;
		DstEndTime.tm_mday = DstParam.EndDate[2];
		DstEndTime.tm_hour = DstParam.EndHour[0];
		DstEndTime.tm_min  = DstParam.EndHour[1];
		DstEndTime.tm_sec  = DstParam.EndHour[2];
		DstEndSec = mktime(&DstEndTime);	

		if (DstEndSec < 0)
	    {
			DEBUG("mktime error! (%ld)", DstEndSec);
	    }
	}

	DstParam.StartSecond = DstStartSec;
	DstParam.EndSecond = DstEndSec;
}

DstStatus_E Dst::CalRtcTimeAndDstTime(IpcSysJsonPara::DstParam_t stNewDstParam)
{
	DstStatus_E eRetStatus = E_NONE;

	struct tm CurTime = {0};
	CurTime.tm_year = m_rtcTime.year + 2000 - 1900;
	CurTime.tm_mon = m_rtcTime.month - 1;
	CurTime.tm_mday = m_rtcTime.day;
	CurTime.tm_hour = m_rtcTime.hour;
	CurTime.tm_min = m_rtcTime.minute;
	CurTime.tm_sec = m_rtcTime.second;	
	time_t CurSec = mktime(&CurTime);	
	time_t CurSecNoDst = CurSec;	
	
	RS_SLONG s64DstStartSec = stNewDstParam.StartSecond;	
	RS_SLONG s64DstEndSec = stNewDstParam.EndSecond;		
	static RS_SLONG lastDstStartSec = s64DstStartSec;

	if (CurSec < 0)
	{
		DEBUG("mktime error! (%ld)", CurSec);
		return E_NONE;	//do nothing
	}
	
	if(!m_stDstParamBp.HaveDstTime) 
	{
		
		CurSecNoDst += (m_stDstParamBp.OffSet + 1) * 3600;
	}
	//DEBUG("CurSec[%ld] CurSecNoDst[%ld] s64DstStartSec[%ld] s64DstEndSec[%ld]\n",
	//			CurSec, CurSecNoDst, s64DstStartSec, s64DstEndSec);

	
	
	if((CurSec < s64DstStartSec) || (CurSecNoDst >= s64DstEndSec))
	{
		eRetStatus = E_OUT_RANGE;		 
	}
	else if((CurSec >= s64DstStartSec) && (CurSecNoDst < s64DstEndSec))
	{
		eRetStatus = E_IN_RANGE;		 
	}

	
	if(stNewDstParam.StartSecond != lastDstStartSec)
	{
		eRetStatus = E_OUT_RANGE;
		lastDstStartSec = stNewDstParam.StartSecond;
	}	

	return eRetStatus;
}

RS_VOID Dst::RecoverDstTime(DateTime_t *dateTime)
{
	pthread_mutex_lock(&m_dstLock);
	IpcSysJsonPara::DstParam_t stDstParam;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_DST, stDstParam);

	if(stDstParam.HaveDstTime == RS_TRUE)
	{
		RtcAddHour(RS_TRUE, stDstParam.OffSet + 1, dateTime);
	}

	pthread_mutex_unlock(&m_dstLock);	
}

RS_VOID Dst::DstModifySystemTime(RS_BOOL bAdd, RS_S32 offset)
{
	if (offset < 0)
	{
		bAdd = bAdd ? RS_FALSE : RS_TRUE;
		offset = -offset;
	}

	RtcAddHour(bAdd, offset, &m_rtcTime);

	m_rtcTime.year += 2000;
    SysTimeManage::SetSysTime(&m_rtcTime);
}

RS_VOID Dst::RtcAddHour(RS_BOOL bAdd, RS_S32 offset, DateTime_t *dateTime)
{
	RS_U8 maxdays = 0;
	RS_S32 hour = -1;
	
	if (RS_TRUE == bAdd)
	{
		dateTime->hour = dateTime->hour + offset;
		if (dateTime->hour > 23)
		{
			dateTime->hour = dateTime->hour - 24;
			dateTime->day = dateTime->day + 1;
			GetMaxDayOfMonth(dateTime->year, dateTime->month, &maxdays);
			if (dateTime->day > maxdays)
			{
				if (dateTime->month < 12)
				{
					dateTime->day = 1;
					dateTime->month = dateTime->month + 1;
				}
				else if (dateTime->month == 12)
				{
					dateTime->day = 1;
					dateTime->month = 1;
					dateTime->year = dateTime->year + 1;
				}
			}
		}
	}
	else
	{
		hour = dateTime->hour - offset;
		if (hour < (RS_S8)0)
		{
			dateTime->hour = 24 + hour;
			dateTime->day = dateTime->day - 1;
			if (dateTime->day < 1)
			{
				if (dateTime->month > 1)
				{
					dateTime->month = dateTime->month - 1;
					GetMaxDayOfMonth(dateTime->year, dateTime->month, &maxdays);
					dateTime->day = maxdays;
				}
				else if (dateTime->month == 1)
				{
					dateTime->month = 12;
					dateTime->year = dateTime->year - 1;
					dateTime->day = 31;
				}
			}
		}
		else
		{
			dateTime->hour = hour;
		}
	}

}

RS_S32 Dst::WhichDayOfMonth(RS_U8 year, RS_U8 month, RS_U8 whitchWeek, RS_U8 weekDay)
{
	RS_U8 whitchweekday = 0;
	RS_S32 day = 1;
	RS_U8 WeekTable;
	RS_U8 weekmun;
	if (whitchWeek == 5)
	{
		weekmun = WhichWeekOfMonth((Week_E)weekDay,month,year);
		if (weekmun != 5)
		{
			whitchWeek = 4;
		}
	}
	for (day = 1; day <= 31; day++)
	{
		CalculateWeek(year,month,day,&WeekTable);
		if (WeekTable == (Week_E)weekDay)
		{
			whitchweekday ++;
		}
		if (whitchweekday == whitchWeek)
		{
			break;
		}
	}
	return day;

}

RS_U8 Dst::WhichWeekOfMonth(Week_E weekday, RS_U8 month, RS_U8 year)
{
	RS_U8 whitchweekday = 0;
	RS_U8 i = 0;
	RS_U8 WeekTable;

	for (i = 1;i <= 31; i++)
	{
		CalculateWeek(year,month,i,&WeekTable);
		if (WeekTable == weekday)
		{
			whitchweekday ++;
		}
		WeekTable = 7;
	}

	return whitchweekday;
}
