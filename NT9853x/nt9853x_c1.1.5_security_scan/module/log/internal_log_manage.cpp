#include "internal_log_manage.h"
#include "timerpool.h"
#include "log.h"
#include "mainthread.h"
#include "json_param_manage.h"

InternalLogManage::InternalLogManage()
{
	m_periodFlashWriteCnt = 0;
	m_flashTotalWriteCntBp = 0;
	m_flashWriteAbnormalTimerId = 0;
	m_flashtotalWriteCntTimerId = 0;
	m_isInit = false;
}

InternalLogManage &InternalLogManage::instance()
{
	static InternalLogManage obj;
	return obj;
}

void InternalLogManage::Init()
{
	m_flashWriteAbnormalTimerId = TimerPool::startTimer(PERIOD_TIME*1000, std::bind(&InternalLogManage::WriteFlashAbnormalLog, this));
	m_isInit = true;
}

void InternalLogManage::AddFlashWriteCnt()
{
	if(m_isInit)
	{
		m_CntLock.lock();
		IpcSysJsonPara::KeyParam_t stKeyParam;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stKeyParam);
		if(stKeyParam.FlashWriteCount == 0xffffffff)
		{
			stKeyParam.FlashWriteCount = 0;
		}
		stKeyParam.FlashWriteCount++;
		m_periodFlashWriteCnt++;
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, stKeyParam, false);
		if(stKeyParam.FlashWriteCount >= FLASH_WRITE_MAX_LIMIT_CNT)
		{
			if(m_flashtotalWriteCntTimerId == 0)
			{
				m_flashTotalWriteCntBp = stKeyParam.FlashWriteCount;
				CDEBUG(DBG_COLOR_RED, "The number of flash writes reached the limit! total_cnt:[%u]",stKeyParam.FlashWriteCount);
				TimerPool::singleShot(10, std::bind(&InternalLogManage::Write2Log, this, LOG_INTERNAL, ILT_FLASH_WRITE_OVER_CNT), TDT_NewDriver);
				m_flashtotalWriteCntTimerId = TimerPool::startTimer(PERIOD_TIME*1000, std::bind(&InternalLogManage::WriteFlashOverCntLog, this));
			}
		}
		m_CntLock.unlock();
	}
}

void InternalLogManage::WriteFlashAbnormalLog()
{
	if(m_periodFlashWriteCnt >= PERIOD_FLASH_WRITE_MAX_CNT)
	{
		const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
		GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
		CDEBUG(DBG_COLOR_RED, "The number of flash writes in a period is abnormal! cur_period_cnt:[%u]  total_cnt:[%u]",m_periodFlashWriteCnt,pstKeyParam->FlashWriteCount);
		Write2Log(LOG_INTERNAL, ILT_FLASH_WRITE_ABNORMAL);
	}

	m_CntLock.lock();
	m_periodFlashWriteCnt = 0;
	m_CntLock.unlock();
}

void InternalLogManage::WriteFlashOverCntLog()
{
	const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
	GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
	if(m_flashTotalWriteCntBp != pstKeyParam->FlashWriteCount)
	{
		CDEBUG(DBG_COLOR_RED, "The number of flash writes reached the limit! total_cnt:[%u]",pstKeyParam->FlashWriteCount);
		Write2Log(LOG_INTERNAL, ILT_FLASH_WRITE_OVER_CNT);
		m_flashTotalWriteCntBp = pstKeyParam->FlashWriteCount;
	}
}

void InternalLogManage::Write2Log(unsigned char MainType, unsigned short SubType)
{
	if(pIpcJParmManage().getFuncSwitch()->LogEnable)
	{
		IpcLog_t stLog{};
		const IpcSysJsonPara::KeyParam_t* pstKeyParam = NULL;
		GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
		
	    stLog.MainType = MainType;
	    stLog.SubType = SubType;
		stLog.LogInfo.InternalLog.FlashWriteFreqLog.CurWriteCnt = m_periodFlashWriteCnt;
		stLog.LogInfo.InternalLog.FlashWriteFreqLog.TotalWriteCnt = pstKeyParam->FlashWriteCount;
		Log::Instance()->WriteLog(stLog);
	}
}

