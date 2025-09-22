#ifndef __INTERNAL_LOG_MANAGE_H__
#define __INTERNAL_LOG_MANAGE_H__
#include "rslock.h"

#define PERIOD_TIME (24*60*60)			
#define PERIOD_FLASH_WRITE_MAX_CNT 100	
#define FLASH_WRITE_MAX_LIMIT_CNT 100000	

class InternalLogManage
{
public:
	static InternalLogManage &instance();
	void Init();
	void AddFlashWriteCnt();
private:
	InternalLogManage();
	void WriteFlashAbnormalLog();
	void WriteFlashOverCntLog();
	void Write2Log(unsigned char MainType, unsigned short SubType);

	unsigned int m_periodFlashWriteCnt;
	unsigned int m_flashTotalWriteCntBp;
	unsigned int m_flashWriteAbnormalTimerId;
	unsigned int m_flashtotalWriteCntTimerId;
	RsMuteLock m_CntLock;
	bool m_isInit;
};

#endif