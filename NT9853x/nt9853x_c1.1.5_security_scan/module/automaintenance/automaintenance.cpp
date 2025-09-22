#include "automaintenance.h"
#include "json_param.h"
#include "json_param_manage.h"
#include "systimemanage.h"
#include "NewEventAlarm.h"
#include "log.h"
#include "mainthread.h"
#include <random>

void AutoMaintenance::InitAutoMaintenance()
{
	UpdataStartSecond();
    CalculateTimeInterval();
}

void AutoMaintenance::CalculateTimeInterval()
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    
	unsigned char *ptime = (unsigned char *)&t.tv_nsec;
    int random_hour_part = ptime[0]%2;
    int random_min = ptime[1]%60;
    int random_sec = ptime[2]%60;

	const IpcSysJsonPara::SysGeneralParam_t *pSysGenParam = NULL;
    GetStructPtrM(pSysGenParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
	
	m_u32TimeInterval[0] = (((pSysGenParam->MaintainPeriod2 * 2) + (random_hour_part)) * 60 * 60) + ((random_min) * 60) + (random_sec);
	m_u32TimeInterval[1] = (pSysGenParam->MaintainPeriod2 + 1) * 2 * 60 * 60;
	m_u64TotalSecond = 24 * 60 * 60 * pSysGenParam->MaintainPeriod1;

    CDEBUG(DBG_COLOR_GREEN, "m_u32TimeInterval[0] = %u, m_u32TimeInterval[1] = %u, m_u64TotalSecond = %llu", m_u32TimeInterval[0], m_u32TimeInterval[1], m_u64TotalSecond);	
}

void AutoMaintenance::CheckAutoMaintenance()
{
	const IpcSysJsonPara::SysGeneralParam_t *pSysGenParam = NULL;
    GetStructPtrM(pSysGenParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);

    if (pSysGenParam->AutoMaintainSwitch)  
	{
		
		unsigned long long u64CurSec = SysTimeManage::GetClockMonotonicSec();
		
		if(u64CurSec - m_u64StartSecond >= m_u64TotalSecond)
		{
			
			DateTime_t stDateTime = SysTimeManage::GetSysTime();
			unsigned int u32CurTime = (stDateTime.hour * 60 * 60) + \
									(stDateTime.minute * 60) + \
									(stDateTime.second % 60);
			
			if((u32CurTime >= m_u32TimeInterval[0]) && (u32CurTime < m_u32TimeInterval[1]))
			{			
				ALARM_INFO_S alarmInfo{};
				alarmInfo.AlarmType = DEVSTATUS_REPORT_E;
				alarmInfo.GeneralAlarm.s32Status = 2;
				newEventManage::instance().WriteAlarmIntoList(alarmInfo);

				DEBUG("Maintain");
				usleep(25 * 10000);
				if (pIpcJParmManage().getFuncSwitch()->LogEnable)
				{
					IpcLog_t log{};
					log.MainType = LOG_SYSTEM;
					log.SubType = SYS_MAINTAIN;
					log.Operation = SYSTEM_MAINTANI;
					Log::Instance()->WriteLog(log);
				}

				CDEBUG(DBG_COLOR_GREEN, "CurSec = %llu, StartSec = %llu, TotalSec = %llu, u32CurTime = %u, StartTime = %u, EndTime = %u, System will auto maintance ...",
										u64CurSec, m_u64StartSecond, m_u64TotalSecond, u32CurTime, m_u32TimeInterval[0], m_u32TimeInterval[1]);

				MainThread::Instance()->RebootSystem();
			}
		}
	}
	else
    {
        return;
    }
}

void AutoMaintenance::UpdataStartSecond()
{
    m_u64StartSecond = SysTimeManage::GetClockMonotonicSec();
	CDEBUG(DBG_COLOR_GREEN, "Start Second = %llu", m_u64StartSecond);
}