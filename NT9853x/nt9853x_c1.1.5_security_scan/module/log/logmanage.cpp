#include <pthread.h>
#include "commondebug.h"
#include "logmanage.h"
#include "log.h"
#include "flashmanage.h"
#include "json_param.h"
#include "commonfunc.h"
#include "json_param_manage.h"

#define MAX_LOG_STRU_SIZE 128 
RS_S32 LogManage::ComparePrivi(const RS_VOID* val1, const RS_VOID* val2)
{
	IpcLog_t *pLog1 = (IpcLog_t*)val1;
	IpcLog_t *pLog2 = (IpcLog_t*)val2;
	if(pLog1->Level > pLog2->Level)
	{
		return -1;
	}
	else if(pLog1->Level == pLog2->Level)
	{
		return 0;
	}
	else
	{
		return 1;
	}
}

RS_S32 LogManage::CompareTime(const RS_VOID* val1, const RS_VOID* val2)
{
	IpcLog_t *pLog1 = (IpcLog_t*)val1;
	IpcLog_t *pLog2 = (IpcLog_t*)val2;

	RS_U64 time1 = pLog1->time.timeVal;
	RS_U64 time2 = pLog2->time.timeVal;

	if(time1 > time2)
	{
		return -1;
	}
	else if(time1 == time2)
	{
		return 0;
	}
	else
	{
		return 1;
	}
}

RS_S32 LogManage::CompareTimeSTB(const RS_VOID* val1, const RS_VOID* val2)
{
	IpcLog_t *pLog1 = (IpcLog_t*)val1;
	IpcLog_t *pLog2 = (IpcLog_t*)val2;

	RS_U64 time1 = pLog1->time.timeVal;
	RS_U64 time2 = pLog2->time.timeVal;

	if(time1 > time2)
	{
		return 1;
	}
	else if(time1 == time2)
	{
		return 0;
	}
	else
	{
		return -1;
	}
}

LogManage::LogManage():m_cacheSize(MAX_LOG_CACHE_NUM * LOG_SIZE)
{
	m_pCache = (RS_S8*)malloc(m_cacheSize);

	if(!m_pCache)
	{
		DEBUG("## bad malloc in logManage, system will exit! ##");
		exit(0);
	}
    m_allLog.clear();

	rs_memset_s(m_pCache, m_cacheSize, 0, m_cacheSize);
	pthread_mutex_init(&m_logLock, NULL);
	m_curCacheNum = 0;
#ifdef SUPPORT_LOG_JSON_FORMAT
    m_scltmpLogDom.SetArray();
#endif
}

LogManage::~LogManage()
{
	free(m_pCache);
	m_pCache = NULL;
	pthread_mutex_destroy(&m_logLock);
}

RS_VOID LogManage::chkIpcLogsize()
{
    if(sizeof(IpcLog_t) > MAX_LOG_STRU_SIZE)
    {
        for(int i = 0; i < 5; i++)
        {
            CDEBUG(DBG_COLOR_RED, "sizeof(IpcLog_t) is over 128, Illegal operation");
        }
        assert(0);
    }
}


RS_BOOL LogManage::InitLogManage(FuncSetPriv pFunc)
{
    chkIpcLogsize();

	m_pFunc = pFunc;
    IpcSysJsonPara::LogBlockHead_t pstLogBlockParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LOGBLOCK, pstLogBlockParam);	
    DEBUG("block head: blockCount =%d, blockSize =%d, blockCurrent =%d, preBlkDescSize =%d, blockCapacity =%d",
                    pstLogBlockParam.blockCount, pstLogBlockParam.blockSize, pstLogBlockParam.blockCurrent, pstLogBlockParam.preBlkDescSize, pstLogBlockParam.blockCapacity);

	if(pstLogBlockParam.blockSize <= 0)
	{
		return RS_FALSE;
	}
	RS_U32 uniBlockSize = pstLogBlockParam.blockSize;
    RS_S8* uniBlock = (RS_S8 *)malloc(uniBlockSize); 
	if(!uniBlock)
	{
		return RS_FALSE;
	}
    ReadLogFromFlash(uniBlock, pstLogBlockParam.blockSize, pstLogBlockParam.blockSize*pstLogBlockParam.blockCurrent); 
    LogHead_t* oldLogHead = (LogHead_t*)uniBlock;

     
    LogBlockDescInfo_t pstLogBlkDescInfo;
    rs_memcpy_s(pstLogBlkDescInfo.magic, sizeof(pstLogBlkDescInfo.magic), LOG_BLOCK_PRE_MAGIC, strlen(LOG_BLOCK_PRE_MAGIC));
    pstLogBlkDescInfo.log_size = LOG_SIZE;
    pstLogBlkDescInfo.log_num = 0;
    pstLogBlkDescInfo.pos = 0;
    pstLogBlkDescInfo.start_time = 0;
    pstLogBlkDescInfo.end_time = 0;

    for(RS_S32 i = 0; i < pstLogBlockParam.blockCapacity; i++)
    {        
        if(1 == pstLogBlockParam.blockFlag[i])
        {
            ReadLogFromFlash(&pstLogBlkDescInfo, pstLogBlockParam.preBlkDescSize, pstLogBlockParam.blockSize*i);  
            DEBUG("map block[%d] info: magic:%x, log_size:%d, log_num:%d, pos:%d, start_time:%lld, end_time:%lld",
                                            i, *((long long*)pstLogBlkDescInfo.magic), pstLogBlkDescInfo.log_size, pstLogBlkDescInfo.log_num, pstLogBlkDescInfo.pos, pstLogBlkDescInfo.start_time, pstLogBlkDescInfo.end_time);
            m_mlogpreblkdesc.insert(std::pair<RS_S32, LogBlockDescInfo_t>(i, pstLogBlkDescInfo));
        }
        else if(-1 == pstLogBlockParam.blockFlag[i])
        {
            DEBUG("Current block[%d] bad !!!", i);
            auto it = m_mlogpreblkdesc.find(i);
            if (it != m_mlogpreblkdesc.end())
            {
                m_mlogpreblkdesc.erase(it);
            } 
        }
    }

    if(0 == pstLogBlockParam.blockCurrent && 0 == memcmp(oldLogHead->magic, LOG_HEAD_MAGIC, strlen(LOG_HEAD_MAGIC)))
    {
        if(!CompatibleOldLog(oldLogHead, uniBlock, (int)(sizeof(LogHead_t) + oldLogHead->itemNum * LOG_SIZE), uniBlockSize))
        {
            if(uniBlock)
            {
                free(uniBlock);
                uniBlock = NULL;
            }
            return RS_FALSE;
        }
    }

    if(uniBlock)
    {
        free(uniBlock);
        uniBlock = NULL;
    }
	return RS_TRUE;   

}


RS_BOOL LogManage::LogHandle(IpcLog_t* pLog, RS_S32 logNum, RS_S8* uniBlock, LogBlockDescInfo_t* pstLogBlkDescInfo, RS_U32 pLogSize, RS_U32 uniBlockSize)
{
    IpcSysJsonPara::LogBlockHead_t pstLogBlockParam, pstLogBlockParamBp;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LOGBLOCK, pstLogBlockParam);  
    rs_memcpy_s(&pstLogBlockParamBp, sizeof(IpcSysJsonPara::LogBlockHead_t), &pstLogBlockParam, sizeof(IpcSysJsonPara::LogBlockHead_t));
    DEBUG("block head: blockCount =%d, blockSize =%d, blockCurrent =%d, preBlkDescSize =%d, blockCapacity =%d",
                    pstLogBlockParam.blockCount, pstLogBlockParam.blockSize, pstLogBlockParam.blockCurrent, pstLogBlockParam.preBlkDescSize, pstLogBlockParam.blockCapacity); 

    IpcLog_t* pNewLog = (IpcLog_t*)(uniBlock + pstLogBlockParam.preBlkDescSize); 

    if(1 == pstLogBlockParam.blockCount)
    { 
         
        for(RS_S32 i = 0; i < logNum; ++i)
        {  
            pstLogBlkDescInfo->log_num++;
            if(pstLogBlkDescInfo->log_num > BlOCK_LOG_NUM)
            {
                if(pstLogBlkDescInfo->pos == BlOCK_LOG_NUM)
                {
                    pstLogBlkDescInfo->pos = 0; 
                }
                pstLogBlkDescInfo->log_num--;
            }

            IpcLog_t* currLog = pLog + i;
			if(pstLogBlkDescInfo && uniBlock && pLog && \
				(uniBlockSize > (pstLogBlockParam.preBlkDescSize + pstLogBlkDescInfo->pos * sizeof(IpcLog_t) + pstLogBlkDescInfo->log_size)) && \
				(pLogSize > (sizeof(IpcLog_t) * i + pstLogBlkDescInfo->log_size)))
			{
            	rs_memcpy_s(pNewLog + pstLogBlkDescInfo->pos, pstLogBlkDescInfo->log_size, currLog, pstLogBlkDescInfo->log_size);       
			}
			else
			{
				printf("\n<%s>(%d)error\n", __FUNCTION__, __LINE__);
				return RS_FALSE;
			}

            if(0 == pstLogBlkDescInfo->start_time || pstLogBlkDescInfo->start_time > currLog->time.timeVal)
            {
                pstLogBlkDescInfo->start_time = currLog->time.timeVal;
            }
            if(0 == pstLogBlkDescInfo->end_time || pstLogBlkDescInfo->end_time < currLog->time.timeVal)
            {
                pstLogBlkDescInfo->end_time = currLog->time.timeVal;
            }

            pstLogBlkDescInfo->pos++;  
        }
        DEBUG("block info: magic:%s, log_size:%d, log_num:%d, pos:%d, start_time:%lld, end_time:%lld",
                    *((long long*)pstLogBlkDescInfo->magic), pstLogBlkDescInfo->log_size, pstLogBlkDescInfo->log_num, pstLogBlkDescInfo->pos, pstLogBlkDescInfo->start_time, pstLogBlkDescInfo->end_time);
        rs_memcpy_s(uniBlock, pstLogBlockParam.preBlkDescSize, pstLogBlkDescInfo, pstLogBlockParam.preBlkDescSize);  

        if(WriteLogToFlash(uniBlock, pstLogBlockParam.blockSize))
        {
            m_mlogpreblkdesc[pstLogBlockParam.blockCurrent] = *pstLogBlkDescInfo;
            if(0 == pstLogBlockParam.blockFlag[pstLogBlockParam.blockCurrent])
            {
                pstLogBlockParam.blockFlag[pstLogBlockParam.blockCurrent] = 1;
            }
        }

    }
    else
    {
        bool writeFlag = false;
        for(RS_S32 i = 0; i < logNum; ++i)
        {       
            pstLogBlkDescInfo->log_num++; 
            if(pstLogBlkDescInfo->log_num > BlOCK_LOG_NUM)
            {
                pstLogBlkDescInfo->log_num--;
                pstLogBlkDescInfo->pos = 0;
                DEBUG("pstLogBlkDescInfo: magic:%x, log_size:%d, log_num:%d, pos:%d, start_time:%lld, end_time:%lld",
                    *((long long*)pstLogBlkDescInfo->magic), pstLogBlkDescInfo->log_size, pstLogBlkDescInfo->log_num, pstLogBlkDescInfo->pos, pstLogBlkDescInfo->start_time, pstLogBlkDescInfo->end_time);
                rs_memcpy_s(uniBlock, pstLogBlockParam.preBlkDescSize, pstLogBlkDescInfo, pstLogBlockParam.preBlkDescSize);        

                RS_S32 i = 0;
                writeFlag = false;
                for(; i < (LOG_BLOCK_NUM-1); i++)
                {
                    if(-1 == pstLogBlockParam.blockFlag[pstLogBlockParam.blockCurrent]) 
                    {
                        auto it = m_mlogpreblkdesc.find(pstLogBlockParam.blockCurrent);
                        if (it != m_mlogpreblkdesc.end())
                        {
                            m_mlogpreblkdesc.erase(it);
                        } 
                        if(pstLogBlockParam.blockCurrent == (pstLogBlockParam.blockCapacity-1))
                        {
                            pstLogBlockParam.blockCurrent = 0;
                        }
                        else
                        {
                            pstLogBlockParam.blockCurrent++;      
                        }
                    }
                    else
                    {
                        if(!writeFlag)
                        {
                            WriteLogToFlash(uniBlock, pstLogBlockParam.blockSize, pstLogBlockParam.blockSize*pstLogBlockParam.blockCurrent);
                            writeFlag = true;
                        }
                         
                        RS_S8 uniBlockNext[1024];      
                        ReadLogFromFlash(uniBlockNext, 1024, pstLogBlockParam.blockSize*(pstLogBlockParam.blockCurrent+1));  
                        if(0 != memcmp(uniBlock, uniBlockNext, 1024))
                        {
                            m_mlogpreblkdesc[pstLogBlockParam.blockCurrent] = *pstLogBlkDescInfo;
                            if(0 == pstLogBlockParam.blockFlag[pstLogBlockParam.blockCurrent])
                            {
                                pstLogBlockParam.blockFlag[pstLogBlockParam.blockCurrent] = 1;
                            }
                            break;
                        }
                        else
                        {
                            DEBUG("Current block[%d] bad !!!", pstLogBlockParam.blockCurrent);
                            pstLogBlockParam.blockFlag[pstLogBlockParam.blockCurrent] = -1;
                            auto it = m_mlogpreblkdesc.find(pstLogBlockParam.blockCurrent);
                            if(it != m_mlogpreblkdesc.end())
                            {
                                m_mlogpreblkdesc.erase(it);
                            }  
                            
                            if(pstLogBlockParam.blockCapacity < (LOG_BLOCK_NUM-1))
                            {     
                                pstLogBlockParam.blockCapacity++;
                            }
                            
                            if(pstLogBlockParam.blockCurrent == (pstLogBlockParam.blockCapacity-1))
                            {
                                pstLogBlockParam.blockCurrent = 0;
                                writeFlag = false;
                            }
                            else
                            {
                                pstLogBlockParam.blockCurrent++;      
                            }
                        }
                    }
                }
                if(i == (LOG_BLOCK_NUM-1))
                {
                    if(0 != memcmp(&pstLogBlockParam, &pstLogBlockParamBp, sizeof(IpcSysJsonPara::LogBlockHead_t)))
                    {
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LOGBLOCK, pstLogBlockParam, true);           
                        DEBUG("block head: blockCount =%d, blockSize =%d, blockCurrent =%d, preBlkDescSize =%d, blockCapacity =%d",
                            pstLogBlockParam.blockCount, pstLogBlockParam.blockSize, pstLogBlockParam.blockCurrent, pstLogBlockParam.preBlkDescSize, pstLogBlockParam.blockCapacity);
                    }
                    return RS_FALSE;
                }

                if(pstLogBlockParam.blockCurrent == (pstLogBlockParam.blockCapacity-1))
                {
                    pstLogBlockParam.blockCurrent = 0;
                }
                else
                {
                    pstLogBlockParam.blockCurrent++;
                }
                pstLogBlkDescInfo->log_num = 1;
                pstLogBlkDescInfo->start_time = 0;
                pstLogBlkDescInfo->end_time = 0;

            }

            IpcLog_t* currLog = pLog + i;
			if(pstLogBlkDescInfo && uniBlock && pLog && \
				(uniBlockSize > (pstLogBlockParam.preBlkDescSize + pstLogBlkDescInfo->pos + pstLogBlkDescInfo->log_size)) && \
				(pLogSize > (sizeof(IpcLog_t) * i + pstLogBlkDescInfo->log_size)))
			{
            	rs_memcpy_s(pNewLog + pstLogBlkDescInfo->pos, pstLogBlkDescInfo->log_size, currLog, pstLogBlkDescInfo->log_size);
			}
			else
			{
				printf("\n<%s>(%d)error\n", __FUNCTION__, __LINE__);
				return RS_FALSE;
			}
            if(0 == pstLogBlkDescInfo->start_time || pstLogBlkDescInfo->start_time > currLog->time.timeVal)
            {
                pstLogBlkDescInfo->start_time = currLog->time.timeVal;
            }
            if(0 == pstLogBlkDescInfo->end_time || pstLogBlkDescInfo->end_time < currLog->time.timeVal)
            {
                pstLogBlkDescInfo->end_time = currLog->time.timeVal;
            }
            pstLogBlkDescInfo->pos++;  
        } 

        DEBUG("block info: magic:%x, log_size:%d, log_num:%d, pos:%d, start_time:%lld, end_time:%lld",
                    *((long long*)pstLogBlkDescInfo->magic), pstLogBlkDescInfo->log_size, pstLogBlkDescInfo->log_num, pstLogBlkDescInfo->pos, pstLogBlkDescInfo->start_time, pstLogBlkDescInfo->end_time);
        rs_memcpy_s(uniBlock, pstLogBlockParam.preBlkDescSize, pstLogBlkDescInfo, pstLogBlockParam.preBlkDescSize);   

        RS_S32 i = 0;
        writeFlag = false;
        for(; i < (LOG_BLOCK_NUM-1); i++)
        {
            if(-1 == pstLogBlockParam.blockFlag[pstLogBlockParam.blockCurrent]) 
            {
                auto it = m_mlogpreblkdesc.find(pstLogBlockParam.blockCurrent);
                if (it != m_mlogpreblkdesc.end())
                {
                    m_mlogpreblkdesc.erase(it);
                } 
                if(pstLogBlockParam.blockCurrent == (pstLogBlockParam.blockCapacity-1))
                {
                    pstLogBlockParam.blockCurrent = 0;
                }
                else
                {
                    pstLogBlockParam.blockCurrent++;      
                }
            }
            else
            {
                if(!writeFlag)
                {
                    WriteLogToFlash(uniBlock, pstLogBlockParam.blockSize, pstLogBlockParam.blockSize*pstLogBlockParam.blockCurrent);
                    writeFlag = true;
                }
                 
                RS_S8 uniBlockNext[1024];      
                ReadLogFromFlash(uniBlockNext, 1024, pstLogBlockParam.blockSize*(pstLogBlockParam.blockCurrent+1));  
                if(0 != memcmp(uniBlock, uniBlockNext, 1024))
                {
                    m_mlogpreblkdesc[pstLogBlockParam.blockCurrent] = *pstLogBlkDescInfo;
                    if(0 == pstLogBlockParam.blockFlag[pstLogBlockParam.blockCurrent])
                    {
                        pstLogBlockParam.blockFlag[pstLogBlockParam.blockCurrent] = 1;
                    }
                    break;
                }
                else
                {
                    DEBUG("Current block[%d] bad !!!", pstLogBlockParam.blockCurrent);
                    pstLogBlockParam.blockFlag[pstLogBlockParam.blockCurrent] = -1;
                    auto it = m_mlogpreblkdesc.find(pstLogBlockParam.blockCurrent);
                    if(it != m_mlogpreblkdesc.end())
                    {
                        m_mlogpreblkdesc.erase(it);
                    }  
                    
                    if(pstLogBlockParam.blockCapacity < (LOG_BLOCK_NUM-1))
                    {     
                        pstLogBlockParam.blockCapacity++;
                    }
                    
                    if(pstLogBlockParam.blockCurrent == (pstLogBlockParam.blockCapacity-1))
                    {
                        pstLogBlockParam.blockCurrent = 0;
                        writeFlag = false;
                    }
                    else
                    {
                        pstLogBlockParam.blockCurrent++;      
                    }
                }
            }
        }
        if(i == (LOG_BLOCK_NUM-1))
        {
            if(0 != memcmp(&pstLogBlockParam, &pstLogBlockParamBp, sizeof(IpcSysJsonPara::LogBlockHead_t)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LOGBLOCK, pstLogBlockParam, true);           
                DEBUG("block head: blockCount =%d, blockSize =%d, blockCurrent =%d, preBlkDescSize =%d, blockCapacity =%d",
                    pstLogBlockParam.blockCount, pstLogBlockParam.blockSize, pstLogBlockParam.blockCurrent, pstLogBlockParam.preBlkDescSize, pstLogBlockParam.blockCapacity);
            }
            return RS_FALSE;
        }
    }

    if(0 != memcmp(&pstLogBlockParam, &pstLogBlockParamBp, sizeof(IpcSysJsonPara::LogBlockHead_t)))
    {
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LOGBLOCK, pstLogBlockParam, true);           
        DEBUG("block head: blockCount =%d, blockSize =%d, blockCurrent =%d, preBlkDescSize =%d, blockCapacity =%d",
            pstLogBlockParam.blockCount, pstLogBlockParam.blockSize, pstLogBlockParam.blockCurrent, pstLogBlockParam.preBlkDescSize, pstLogBlockParam.blockCapacity);
    }
    return RS_TRUE;
}


RS_BOOL LogManage::CompatibleOldLog(LogHead_t* oldLogHead, RS_S8* uniBlock, int tempSize, RS_U32 uniBlockSize)
{
	if(!oldLogHead)
	{
		CDEBUG(DBG_COLOR_RED, "oldLogHead point failed!!!");
		return RS_FALSE;
	}
    
    DEBUG("old log num:%d", oldLogHead->itemNum);
	if(tempSize <= 0)
    {			
    	CDEBUG(DBG_COLOR_RED, "tempBuffer malloc failed!!!");
		return RS_FALSE;
	}
	RS_S8* tempBuffer = (RS_S8 *)malloc(tempSize);
	if(!tempBuffer)
	{
		CDEBUG(DBG_COLOR_RED, "tempBuffer malloc failed!!!");
		return RS_FALSE;
	}
    if(RS_TRUE != ReadLogFromFlash(tempBuffer, tempSize))
    {
        return RS_FALSE;
    }
    IpcLog_t* pOldLog = (IpcLog_t*)(tempBuffer + sizeof(LogHead_t)); 

     
	LogBlockDescInfo_t pstLogBlkDescInfo;
	rs_memcpy_s(pstLogBlkDescInfo.magic, sizeof(pstLogBlkDescInfo.magic), LOG_BLOCK_PRE_MAGIC, strlen(LOG_BLOCK_PRE_MAGIC));
	pstLogBlkDescInfo.log_size = LOG_SIZE;
	pstLogBlkDescInfo.log_num = 0;
	pstLogBlkDescInfo.pos = 0;
	pstLogBlkDescInfo.start_time = 0;
	pstLogBlkDescInfo.end_time = 0;

	RS_BOOL ret =LogHandle(pOldLog, oldLogHead->itemNum, uniBlock, &pstLogBlkDescInfo, tempSize - sizeof(LogHead_t), uniBlockSize);
	free(tempBuffer);
	tempBuffer = NULL;
	if(ret)
	{
	    return RS_TRUE;
	}
	else
	{
	    return RS_FALSE;

	}
}

RS_BOOL LogManage::ClearLog()
{
	RS_BOOL ret = RS_FALSE;
	pthread_mutex_lock(&m_logLock);

    IpcSysJsonPara::LogBlockHead_t pstLogBlockParam, pstLogBlockParamBp;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LOGBLOCK, pstLogBlockParam);     
    rs_memcpy_s(&pstLogBlockParamBp, sizeof(IpcSysJsonPara::LogBlockHead_t), &pstLogBlockParam, sizeof(IpcSysJsonPara::LogBlockHead_t));

    LogBlockDescInfo_t pstLogBlkDescInfo;
    rs_memcpy_s(pstLogBlkDescInfo.magic, sizeof(pstLogBlkDescInfo.magic), LOG_BLOCK_PRE_MAGIC, strlen(LOG_BLOCK_PRE_MAGIC));
    pstLogBlkDescInfo.log_size = LOG_SIZE;
    pstLogBlkDescInfo.log_num = 0;
    pstLogBlkDescInfo.pos = 0;
    pstLogBlkDescInfo.start_time = 0;
    pstLogBlkDescInfo.end_time = 0;

    
    for(RS_U32 i = 0; i < pstLogBlockParam.blockCapacity; i++)
    {
        if(pstLogBlockParam.blockFlag[i] != 0)
        {
			WriteLogToFlash(&pstLogBlkDescInfo, pstLogBlockParam.preBlkDescSize, pstLogBlockParam.blockSize *i);
			if(1 == pstLogBlockParam.blockFlag[i])
			{
				pstLogBlockParam.blockFlag[i] = 0;
			}
        }
    }
    m_mlogpreblkdesc.clear();
    if(0 != memcmp(&pstLogBlockParam, &pstLogBlockParamBp, sizeof(IpcSysJsonPara::LogBlockHead_t)))
    {
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LOGBLOCK, pstLogBlockParam, true);
        DEBUG("block head: blockCount =%d, blockSize =%d, blockCurrent =%d, preBlkDescSize =%d, blockCapacity =%d",
            pstLogBlockParam.blockCount, pstLogBlockParam.blockSize, pstLogBlockParam.blockCurrent, pstLogBlockParam.preBlkDescSize, pstLogBlockParam.blockCapacity);
	}
    pthread_mutex_unlock(&m_logLock);
	return ret;
}

RS_BOOL LogManage::WriteLog(const RS_VOID* pLog, const RS_BOOL bForceWrite)
{	
	pthread_mutex_lock(&m_logLock);
    RS_BOOL ret = RS_TRUE;
	IpcLog_t* pstCache = (IpcLog_t*)m_pCache;

     
	if(pLog)
	{
		RS_S8* pLastLogPos = m_pCache + m_curCacheNum * LOG_SIZE;
		rs_memcpy_s(pLastLogPos, LOG_SIZE, pLog, LOG_SIZE);
		m_curCacheNum++;
	}

	if((m_curCacheNum == MAX_LOG_CACHE_NUM) || ((bForceWrite == RS_TRUE) && (m_curCacheNum != 0)))
	{
        IpcSysJsonPara::LogBlockHead_t pstLogBlockParam, pstLogBlockParamBp;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LOGBLOCK, pstLogBlockParam);		
        DEBUG("block head: blockCount =%d, blockSize =%d, blockCurrent =%d, preBlkDescSize =%d, blockCapacity =%d",
                    pstLogBlockParam.blockCount, pstLogBlockParam.blockSize, pstLogBlockParam.blockCurrent, pstLogBlockParam.preBlkDescSize, pstLogBlockParam.blockCapacity);
        rs_memcpy_s(&pstLogBlockParamBp, sizeof(IpcSysJsonPara::LogBlockHead_t), &pstLogBlockParam, sizeof(IpcSysJsonPara::LogBlockHead_t));
		
		RS_S32 uniBlockSize = pstLogBlockParam.blockSize;
		if(uniBlockSize <= 0)
		{
			return RS_FALSE;
		}
        RS_S8* uniBlock = (RS_S8 *)malloc(uniBlockSize); 
        ReadLogFromFlash(uniBlock, uniBlockSize, uniBlockSize*pstLogBlockParam.blockCurrent);  
        LogBlockDescInfo_t* pstLogBlkDescInfo = (LogBlockDescInfo_t*)uniBlock;   
        DEBUG("readonly block info: log_size:%d, log_num:%d, pos:%d, start_time:%lld, end_time:%lld",
                                pstLogBlkDescInfo->log_size, pstLogBlkDescInfo->log_num, pstLogBlkDescInfo->pos, pstLogBlkDescInfo->start_time, pstLogBlkDescInfo->end_time); 
  
        if(0 == pstLogBlkDescInfo->log_num || 0 != memcmp(pstLogBlkDescInfo->magic, LOG_BLOCK_PRE_MAGIC, strlen(LOG_BLOCK_PRE_MAGIC))) 
        {
            rs_memcpy_s(pstLogBlkDescInfo->magic, sizeof(pstLogBlkDescInfo->magic), LOG_BLOCK_PRE_MAGIC, strlen(LOG_BLOCK_PRE_MAGIC));
            pstLogBlkDescInfo->log_size = LOG_SIZE;
            pstLogBlkDescInfo->log_num = 0;
            pstLogBlkDescInfo->pos = 0;
            pstLogBlkDescInfo->start_time = 0;
            pstLogBlkDescInfo->end_time = 0;
         }

        ret = LogHandle(pstCache, (RS_S32)m_curCacheNum, uniBlock, pstLogBlkDescInfo, MAX_LOG_CACHE_NUM * LOG_SIZE, uniBlockSize);
        m_curCacheNum = 0;

        if(uniBlock)
        {
            free(uniBlock);
            uniBlock = NULL;
        }
    }
    
	pthread_mutex_unlock(&m_logLock);
	return ret;
}

RS_VOID LogManage::SearchLog(RS_VOID* pCondition)
{
	 
    if(0 != m_curCacheNum)
    {
        WriteLog(NULL, RS_TRUE);
    }	
	
	if(!pCondition)
	{
		return;
	}
	
	pthread_mutex_lock(&m_logLock);
	LogSearchPara_t* pLogSearchPara = (LogSearchPara_t*)pCondition;

	 
	IpcLog_t* pLog = (IpcLog_t*)malloc(MAX_LOG_NUM*LOG_SIZE);
	if(!pLog)
	{
		pLogSearchPara->Output.TotalNum = 0;
		pLogSearchPara->Output.pLog = NULL;
		pLogSearchPara->Result = -1;
		pthread_mutex_unlock(&m_logLock);
		return;
	}
	rs_memset_s(pLog,MAX_LOG_NUM*LOG_SIZE, 0, MAX_LOG_NUM*LOG_SIZE);

    std::deque<IpcLog_t> mLog; 
    mLog.clear();
    IpcSysJsonPara::LogBlockHead_t pstLogBlockParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LOGBLOCK, pstLogBlockParam);     
    DEBUG("block head: blockCount =%d, blockSize =%d, blockCurrent =%d, preBlkDescSize =%d, blockCapacity =%d",
                        pstLogBlockParam.blockCount, pstLogBlockParam.blockSize, pstLogBlockParam.blockCurrent, pstLogBlockParam.preBlkDescSize, pstLogBlockParam.blockCapacity);

    RS_S8* uniBlock = (RS_S8 *)malloc(pstLogBlockParam.blockSize);
    IpcLog_t* pLogBuffer = (IpcLog_t*)(uniBlock + pstLogBlockParam.preBlkDescSize); 

     
    auto iterblock = m_mlogpreblkdesc.begin();
    for(;iterblock != m_mlogpreblkdesc.end() ;iterblock++)
    {
        LogBlockDescInfo_t stLogBlkDescInfo = (LogBlockDescInfo_t)iterblock->second;
        RS_S32 curblk = (RS_S32)iterblock->first;
        DEBUG("block[%d] info:  log_size:%d, log_num:%d, pos:%d, start_time:%lld, end_time:%lld",
                        curblk, stLogBlkDescInfo.log_size, stLogBlkDescInfo.log_num, stLogBlkDescInfo.pos, stLogBlkDescInfo.start_time, stLogBlkDescInfo.end_time);
        if(0 == memcmp(stLogBlkDescInfo.magic, LOG_BLOCK_PRE_MAGIC, strlen(LOG_BLOCK_PRE_MAGIC)) && stLogBlkDescInfo.log_num != 0 && \
            ((stLogBlkDescInfo.start_time <= pLogSearchPara->Input.End.timeVal) || (stLogBlkDescInfo.end_time >= pLogSearchPara->Input.Start.timeVal)))
        {
            ReadLogFromFlash(uniBlock, pstLogBlockParam.blockSize, pstLogBlockParam.blockSize*((RS_S32)iterblock->first));

            for(RS_S32 i =0; i < stLogBlkDescInfo.log_num; i++)
            {         
                const IpcLog_t *pIpcLog = pLogBuffer+i;
                if(pLogSearchPara->Input.MainType == LOG_ALL)
                {
                    if(pIpcLog->time.timeVal >= pLogSearchPara->Input.Start.timeVal && 
        			   pIpcLog->time.timeVal < pLogSearchPara->Input.End.timeVal && 
        			   pIpcLog->MainType != LOG_INTERNAL)
        			{
                        mLog.push_back(*pIpcLog);
        			}
                }
                else if(pLogSearchPara->Input.SubType == 0xffff)  
                {
                    if(pLogSearchPara->Input.MainType == pIpcLog->MainType && \
                    pIpcLog->time.timeVal >= pLogSearchPara->Input.Start.timeVal && 
                    pIpcLog->time.timeVal < pLogSearchPara->Input.End.timeVal)
                    {
                        mLog.push_back(*pIpcLog);
                    }
                }
                else
                {
                    if(pLogSearchPara->Input.MainType == pIpcLog->MainType && \
                       pLogSearchPara->Input.SubType == pIpcLog->SubType && \
                       pIpcLog->time.timeVal >= pLogSearchPara->Input.Start.timeVal && 
                       pIpcLog->time.timeVal < pLogSearchPara->Input.End.timeVal)
                    {
                        mLog.push_back(*pIpcLog);
                    }
                }     
            }     
        }            
    }

    RS_S32 count = 0;
    for(; count < mLog.size(); count++)
    {
        if(count >= MAX_LOG_NUM)
        {
            break;
        }
        if (count < mLog.size() && LOG_SIZE <= sizeof(IpcLog_t)) 
                rs_memcpy_s(pLog+count, LOG_SIZE, &mLog[count], LOG_SIZE);
    }
    
    if(uniBlock)
    {
        free(uniBlock);
        uniBlock = NULL;
    }
    
    
	qsort(pLog, count, LOG_SIZE, CompareTime);
    
	pLogSearchPara->Output.TotalNum = count;
	pLogSearchPara->Output.pLog = pLog;
	pLogSearchPara->Result = 0;
	pthread_mutex_unlock(&m_logLock);
}

RS_BOOL LogManage::GetAllSearchLog()
{
	 
    if(0 != m_curCacheNum)
    {
	    WriteLog(NULL, RS_TRUE);   
	}
    pthread_mutex_lock(&m_logLock);
    m_allLog.clear();

    IpcSysJsonPara::LogBlockHead_t pstLogBlockParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LOGBLOCK, pstLogBlockParam);     
    CDEBUG(DBG_COLOR_RED, "block head: blockCount =%d, blockSize =%d, blockCurrent =%d, preBlkDescSize =%d, blockCapacity =%d",
                        pstLogBlockParam.blockCount, pstLogBlockParam.blockSize, pstLogBlockParam.blockCurrent, pstLogBlockParam.preBlkDescSize, pstLogBlockParam.blockCapacity);

    RS_S8* uniBlock = (RS_S8 *)malloc(pstLogBlockParam.blockSize);
    if(!uniBlock)
    {
        return RS_FALSE;
    }
    IpcLog_t* pLogBuffer = (IpcLog_t*)(uniBlock + pstLogBlockParam.preBlkDescSize); 

     
    auto iterblock = m_mlogpreblkdesc.begin();
    for(;iterblock != m_mlogpreblkdesc.end() ;iterblock++)
    {
        LogBlockDescInfo_t stLogBlkDescInfo = (LogBlockDescInfo_t)iterblock->second;
        RS_S32 curblk = (RS_S32)iterblock->first;
        DEBUG("block[%d] info: log_size:%d, log_num:%d, pos:%d, start_time:%lld, end_time:%lld", 
                        curblk, stLogBlkDescInfo.log_size, stLogBlkDescInfo.log_num, stLogBlkDescInfo.pos, stLogBlkDescInfo.start_time, stLogBlkDescInfo.end_time);

        if(0 == memcmp(stLogBlkDescInfo.magic, LOG_BLOCK_PRE_MAGIC, strlen(LOG_BLOCK_PRE_MAGIC)) && stLogBlkDescInfo.log_num != 0)
        {
            ReadLogFromFlash(uniBlock, pstLogBlockParam.blockSize, pstLogBlockParam.blockSize*((RS_S32)iterblock->first));
            RS_S32 i;
            for( i = 0; i < stLogBlkDescInfo.log_num; i++)
            {         
                const IpcLog_t *pIpcLog = pLogBuffer+i;          
                m_allLog.insert(std::pair<RS_U64, IpcLog_t>(pIpcLog->time.timeVal, *pIpcLog));
            } 
        }            
    }
    if(uniBlock)
    {
        free(uniBlock);
        uniBlock = NULL;
    }
	pthread_mutex_unlock(&m_logLock);
    return RS_TRUE;
}

RS_BOOL LogManage::ExportSearchLog(RS_VOID* pCondition, RS_S32* req_pos, RS_S32* req_num)
{
    if(!pCondition)
	{
		return RS_FALSE;
	}
    pthread_mutex_lock(&m_logLock);
	LogSearchPara_t* pLogSearchPara = (LogSearchPara_t*)pCondition;
	 
	IpcLog_t* pLog = (IpcLog_t*)malloc(MAX_LOG_NUM*LOG_SIZE);
	if(!pLog)
	{
		return RS_FALSE;
	}
	rs_memset_s(pLog,MAX_LOG_NUM*LOG_SIZE, 0, MAX_LOG_NUM*LOG_SIZE);

    auto iterlog = m_allLog.begin();
    RS_S32 num = 0,count = 0, preq_num = 0;
    for(;iterlog != m_allLog.end() ;iterlog++)
    {
        if(count >= *req_pos && num < *req_num)
        {
            rs_memcpy_s(pLog+num, LOG_SIZE, &(iterlog->second), LOG_SIZE);
            num++;
        }
        else if(count >= *req_pos && num >= *req_num)
        {
            preq_num++;
        }
        count++;
    }
    if(preq_num < *req_num)
    {
        *req_num = preq_num;
    }
    *req_pos += num; 
    
     
	// qsort(pLog, num, LOG_SIZE, CompareTime);
    
	pLogSearchPara->Output.TotalNum = num;
	pLogSearchPara->Output.pLog = pLog;
	pLogSearchPara->Result = 0;
	pthread_mutex_unlock(&m_logLock);
    return RS_TRUE;
}


#if 0
RS_S32 LogManage::HandleOverWrite()
{
	static const RS_S32 tmpLogCacheSize = (MAX_LOG_NUM + MAX_LOG_CACHE_NUM)*LOG_SIZE;
	static IpcLog_t* pTmpLogCache = (IpcLog_t*)malloc(tmpLogCacheSize);
	if(!pTmpLogCache)
	{
		return -1;
	}
	rs_memset_s(pTmpLogCache, tmpLogCacheSize, 0, tmpLogCacheSize);
	
	LogHead_t* pstLogHead = (LogHead_t*)m_pCache;
	RS_S32 totalNum = pstLogHead->itemNum + m_curCacheNum;
	RS_S32 overWriteNum = totalNum - MAX_LOG_NUM;
	IpcLog_t* pBuffer = (IpcLog_t*)(m_pCache+sizeof(LogHead_t));
	
	 
	qsort(pBuffer, totalNum, LOG_SIZE, ComparePrivi);
	
	RS_S32 normal = 0,	middle= 0, high = 0;
	for(RS_S32 i = 0; i < totalNum; i++)
	{
		IpcLog_t *pLog = pBuffer + i;
		
		if(pLog->Level == PRIORITY_LEVEL_NORMAL)
		{
			normal++;
		}
		else if(pLog->Level == PRIORITY_LEVEL_MIDDLE)
		{
			middle++;
		}
		else
		{
			high++;
		}
	}

	IpcLog_t* pHigh = pBuffer;
	IpcLog_t* pMiddle = pHigh + high;
	IpcLog_t* pNormal = pMiddle + middle;
	if(normal != 0)
	{
		qsort(pNormal, normal, LOG_SIZE, CompareTime);
	}

	if(middle != 0)
	{
		qsort(pMiddle, middle, LOG_SIZE, CompareTime);
	}

	if(high != 0)
	{
		qsort(pHigh,  high, LOG_SIZE, CompareTime);
	}
	
	 
	/*-------------------------------------
	  |    3	 |	   2	 |		1	  | 
	 <-------------------------------------*/
	 
	RS_S32 priv[3][2];  
	priv[0][0] = normal - NORMAL_PRIV_NUM;
	priv[1][0] = middle - MIDDLE_PRIV_NUM;
	priv[2][0] = high	- HIGH_PRIV_NUM ;

	for(RS_S32 i = 0; i < 3; i++)
	{
		if(priv[i][0] > 0)
		{
			if(priv[i][0] >= overWriteNum)
			{
				priv[i][1] = overWriteNum;
			}
			else
			{
				priv[i][1] = priv[i][0];
			}
		}
		else 
		{
			priv[i][1] = 0;
		}
	}

	if(priv[0][1] == overWriteNum)
	{
		priv[1][1] = 0;
		priv[2][1] = 0;
	}
	else if(priv[1][1] == overWriteNum)
	{
		priv[0][1] = 0;
		priv[2][1] = 0;
	}
	else if(priv[2][1] == overWriteNum)
	{
		priv[0][1] = 0;
		priv[1][1] = 0;
	}

	 
	if(priv[1][1]+priv[0][1] > overWriteNum) 
	{
		priv[2][1] = 0;
		priv[1][1] -= priv[1][1]+priv[0][1] - overWriteNum;
	}
	else if(priv[2][1]+priv[1][1] > overWriteNum) 
	{
		priv[2][1] -= priv[2][1]+priv[1][1] - overWriteNum;
	}
	else if(priv[2][1]+priv[0][1] > overWriteNum) 
	{
		priv[2][1] -= priv[2][1]+priv[0][1] - overWriteNum;
	}
	
	high   -= priv[2][1]; 
	middle -= priv[1][1];
	normal -= priv[0][1];

	IpcLog_t* pStart = pTmpLogCache;
	if(high != 0) 
	{
		rs_memcpy_s(pStart, high*LOG_SIZE, pHigh, high*LOG_SIZE);
		pStart += high;
	}
	
	if(middle != 0)
	{
		rs_memcpy_s(pStart, middle*LOG_SIZE, pMiddle, middle*LOG_SIZE);
		pStart += middle;
	}

	if(normal != 0)
	{
		rs_memcpy_s(pStart, normal*LOG_SIZE, pNormal, normal*LOG_SIZE);
	}

	rs_memcpy_s(m_pCache+sizeof(LogHead_t), MAX_LOG_NUM*LOG_SIZE, pTmpLogCache, MAX_LOG_NUM*LOG_SIZE);

	RS_BOOL ret = WriteLogToFlash(m_pCache, sizeof(LogHead_t) + MAX_LOG_NUM*LOG_SIZE);
	return (ret == RS_TRUE) ? 0 : -1;
}

RS_BOOL LogManage::RemoveInvalidLog(RS_S8* pCache, RS_S32* pSize)
{
	RS_S32 logSize = (*pSize - sizeof(LogHead_t))/LOG_SIZE;
	if(logSize > 0)
	{
		IpcLog_t* pTmpBuffer = (IpcLog_t*)(pCache + sizeof(LogHead_t));
		qsort(pTmpBuffer, logSize, LOG_SIZE, CompareTimeSTB);
		RS_S32 i = 0;
		for(i = 0; i < logSize; i++)
		{
			const IpcLog_t *pIpcLog = pTmpBuffer + i;
			if(pIpcLog->time.time.year > 2200)
			{
				break;
			}
		}
		logSize = i;
	}
	LogHead_t* logHead = (LogHead_t*)pCache;
	logHead->itemNum = logSize;
	DEBUG("itemNum<%d>", logHead->itemNum);
	*pSize = sizeof(LogHead_t) + logSize*LOG_SIZE;
	return RS_TRUE;
}

RS_VOID LogManage::HandleStructSizeChanged()
{
	LogHead_t *pstLogHead = (LogHead_t*)m_pCache;
	RS_S32 oldSize = pstLogHead->structSize;
	
	RS_S8 * pNewLogCache = (RS_S8*)malloc(m_cacheSize);
	if(!pNewLogCache)
	{
		DEBUG("bad malloc ...");
		exit(0);
	}
	
	rs_memset_s(pNewLogCache, m_cacheSize, 0, m_cacheSize);

	pstLogHead->structSize = LOG_SIZE;
	rs_memcpy_s(pNewLogCache, m_cacheSize, pstLogHead, sizeof(LogHead_t));

	IpcLog_t* pNewLog = (IpcLog_t*)(pNewLogCache + sizeof(LogHead_t));
	RS_S8* pOldLog = m_pCache + sizeof(LogHead_t);
	
	for(RS_S32 i = 0; i < pstLogHead->itemNum; i++)
	{
		rs_memcpy_s(pNewLog + i, oldSize, pOldLog + oldSize * i, oldSize);
	}

	free(m_pCache);
	m_pCache = pNewLogCache;
	
	WriteLogToFlash(m_pCache, sizeof(LogHead_t) + pstLogHead->itemNum * LOG_SIZE);
}
#endif

RS_BOOL LogManage::ReadLogFromFlash(RS_VOID* pBuffer, const RS_S32 size, off_t offset)
{
	if(!pBuffer)
	{
		return RS_FALSE;
	}
	
	if(!FlashManage::Instance()->ReadFlash(FlashManage::LogData_E, pBuffer, static_cast<unsigned int>(size), static_cast<unsigned int>(offset)))
	{
		DEBUG("read log failed ...");
		return RS_FALSE;
	}
	return RS_TRUE;
}

RS_BOOL LogManage::WriteLogToFlash(RS_VOID* pBuffer, const RS_S32 len, off_t offset)
{
	if(!pBuffer)
	{
		return RS_FALSE;
	}

	RS_S32 tmpLen = len;
	//RemoveInvalidLog((RS_S8*)pBuffer, &tmpLen);
	
	if(!FlashManage::Instance()->WriteFlash(FlashManage::LogData_E, pBuffer, tmpLen, offset))
	{
		DEBUG("write log failed ...");
		return RS_FALSE;
	}
	
	return RS_TRUE;
}

#ifdef SUPPORT_LOG_JSON_FORMAT
#ifdef __cplusplus
extern "C" {
#endif
    extern int compress(unsigned char *dest, unsigned long *destLen, const unsigned char *source, unsigned long sourceLen);
    extern int uncompress(unsigned char *dest, unsigned long *destLen, const unsigned char *source, unsigned long sourceLen);
#ifdef __cplusplus
}
#endif

static RS_VOID jsonStringExchange(hl::json::document &js, std::string &ss, RS_BOOL bj2s)
{
	if(bj2s)
	{
		StringBuffer buffer;
		Writer<StringBuffer> writer(buffer);
		js.Accept(writer);
		ss = buffer.GetString();
	}
	else
	{
		if(ss.empty())
		{
			ss = "{}";
		}
		js.Parse(ss.c_str());
	}
	
	return;
}

#if 0
static bool sort_json_array(hl::json::Value a, hl::json::Value b)
{
    return a["timeVal"].GetInt() > b["timeVal"].GetInt();
}
#endif

static inline RS_U64 getKey(DateTime_t& stCurTime)
{
    /* Key is from current time <year, month, day, hour is vaild>, aka one package per hour */
    stCurTime.minute = 0;
    stCurTime.second = 0;
    stCurTime.week = 0;

    return DateTimeToU64(stCurTime);
}

static RS_BOOL checkLog(const hl::json::Value &in)
{
    if(in.IsObject())
    {
        if(in.HasMember("timeVal") && in.HasMember("time") && in.HasMember("MainType") && \
            in.HasMember("SubType") && in.HasMember("Operation") && in.HasMember("SubInfo") && \
            in.HasMember("Level"))
            {
                return RS_TRUE;
            }
    }

    return RS_FALSE;
}

RS_BOOL LogManage::packLog()
{
    RS_U64 u64key = getKey(m_u64CurrLogTimeVal);

    std::map<RS_U64, hl::json::Value>::iterator iter = m_mlog.find(u64key);
    if(iter != m_mlog.end())
        m_mlog.erase(iter);

    /* Change m_scltmpLogDom(array) to srting, to compress */
    hl::json::document cltmpLogDom1;
    cltmpLogDom1.SetObject();
    cltmpLogDom1.AddMember("Total", m_scltmpLogDom.Size(), cltmpLogDom1.GetAllocator());
    cltmpLogDom1.AddMember("logInfo", m_scltmpLogDom, cltmpLogDom1.GetAllocator());

    std::string sltmpVal1;
    jsonStringExchange(cltmpLogDom1, sltmpVal1, RS_TRUE);

    RS_U32 u32ComprSize;
    RS_S8 *ps8tmpLogCompr = new RS_S8[sltmpVal1.size() + 1];
    rs_memset_s(ps8tmpLogCompr, sltmpVal1.size() + 1, 0, sltmpVal1.size() + 1);

    if(compress((RS_U8 *)ps8tmpLogCompr, &u32ComprSize, (const RS_U8 *)sltmpVal1.c_str(), sltmpVal1.size()))
    {
        DEBUG("log compress error ...");
        delete []ps8tmpLogCompr;
        return RS_FALSE;
    }

    /* Change compressed string data to json, to insert the map */
    hl::json::document cltmpLogDom2;
    cltmpLogDom2.SetObject();
    cltmpLogDom2.AddMember("TimeVal", u64key, cltmpLogDom2.GetAllocator());
    cltmpLogDom2.AddMember("UnComprSize", sltmpVal1.size(), cltmpLogDom2.GetAllocator());
    cltmpLogDom2.AddMember("ComprSize", u32ComprSize, cltmpLogDom2.GetAllocator());
    cltmpLogDom2.AddMember("Total", cltmpLogDom1["Total"].GetInt(), cltmpLogDom2.GetAllocator());
    cltmpLogDom2.AddMember("LogInfo", std::string(ps8tmpLogCompr), cltmpLogDom2.GetAllocator());

    m_mlog.insert(std::make_pair(u64key, cltmpLogDom2));

    delete []ps8tmpLogCompr;
    ps8tmpLogCompr = NULL;

    return RS_TRUE;
}

RS_BOOL LogManage::unpackLog(RS_U64 u64key, hl::json::Value &js)
{
    std::map<RS_U64, hl::json::Value>::iterator iter = m_mlog.find(u64key);
    if(iter == m_mlog.end())
    {
        DEBUG("find error ...");
        return RS_FALSE
    }

    const hl::json::Value &cltmpVal = iter->second;

    RS_S32 s32UncomprSize = 0;
    RS_S32 s32ComprSize = 0;
    
    if(cltmpVal.HasMember("UnComprSize") && cltmpVal["UnComprSize"].IsInt())
        s32UncomprSize = cltmpVal["UnComprSize"].GetInt();

    s32UncomprSize = ALIGN_UP(s32UncomprSize, 64);
    if(cltmpVal.HasMember("ComprSize") && cltmpVal["ComprSize"].IsInt())
        s32ComprSize = cltmpVal["ComprSize"].GetInt();

    if(!cltmpVal.HasMember("LogInfo"))
    {
        DEBUG("data error ...");
        return RS_FALSE
    }

    hl::json::document cltmpLogDom;
    cltmpLogDom.SetObject();
    cltmpLogDom.CopyFrom(cltmpVal["LogInfo"], cltmpLogDom.GetAllocator());

    std::string sltmpVal1;
    jsonStringExchange(cltmpLogDom, sltmpVal1, RS_TRUE);

    RS_S8 *ps8tmpLogUnCompr = new RS_S8[s32UncomprSize];
    rs_memset_s(ps8tmpLogUnCompr, s32UncomprSize, 0, s32UncomprSize);

    if(uncompress((RS_U8 *)ps8tmpLogUnCompr, &s32UncomprSize, (const RS_U8 *)sltmpVal1.c_str(), s32ComprSize))
    {
        DEBUG("log uncompress error ...");
        delete []ps8tmpLogUnCompr;
        return RS_FALSE;
    }

    jsonStringExchange(js, sltmpVal1, RS_FALSE);

    delete []ps8tmpLogUnCompr;
    ps8tmpLogUnCompr = NULL;

    return RS_TRUE;
}

RS_VOID LogManage::DealwithSysTimeChanges(const DateTime_t& stCurTime)
{
    DEBUG("OK");

    DateTime_t sttmpCurTime = {0};
    rs_memcpy_s(&sttmpCurTime, sizeof(DateTime_t), &stCurTime, sizeof(DateTime_t));
    RS_U64 u64tmpKey = getKey(sttmpCurTime);

    if(m_u64CurrLogTimeVal == u64tmpKey)
        return;

    CObjectLock ObjLock(&m_lock);
    packLog();
    m_u64CurrLogTimeVal = u64tmpKey;    // new time
    m_scltmpLogDom.Clear();

    return;
}

RS_U32 LogManage::SearchLog(LogSearchInput_t &in, std::map<RS_U64, hl::json::Value> &out)
{
    DEBUG("OK");

    DateTime_t stStartTime = {0}, stEndTime = {0};
    TimeTypeSwitch(&in.Start.time, &stStartTime);
    TimeTypeSwitch(&in.End.time, &stEndTime);

    RS_U64 u64StartKey = getKey(stStartTime);
    RS_U64 u64EndKey = getKey(stEndTime);

    RS_U64 u64StartTimeVal = DateTimeToU64(stStartTime);
    RS_U64 u64EndTimeVal = DateTimeToU64(stEndTime);

    out.clear();

    if(u64StartKey == m_u64CurrLogTimeVal)
    {
        RS_U64 u64tmpVal = 0;
        RS_S32 s32MainType = 0;
        RS_S32 s32SubType = 0;

        for(RS_U32 i = 0; i < m_scltmpLogDom.Size(); ++i)
        {
            const hl::json::Value &cltmpVal = m_scltmpLogDom[i];
            if(cltmpVal.HasMember("timeVal") && cltmpVal["timeVal"].IsInt())
                u64tmpVal = cltmpVal["timeVal"].GetInt();

            if(cltmpVal.HasMember("MainType") && cltmpVal["MainType"].IsInt())
                s32MainType = cltmpVal["MainType"].GetInt();

            if(cltmpVal.HasMember("SubType") && cltmpVal["SubType"].IsInt())
                s32SubType = cltmpVal["SubType"].GetInt();

            if((u64tmpVal >= u64StartTimeVal && u64tmpVal < u64EndTimeVal) && \
                ((LOG_ALL == in.MainType) || ((0xff == in.SubType) && (in.MainType == s32MainType)) || \
                ((in.MainType == s32MainType) && (in.SubType == s32SubType))))
                {
                    out.insert(std::make_pair(u64tmpVal, cltmpVal));
                }
        }
    }
    else
    {
        std::map<RS_U64, hl::json::Value>::iterator iter = m_mlog.begin();
        do
        {
            if(iter->first >= u64StartKey && iter->first <= u64EndKey)
            {
                hl::json::Value cltmpVal(hl::json::kObjectType);

                unpackLog(iter->first, cltmpVal);

                if(in.HasMember("logInfo"))
                {
                    hl::json::document cltmpDomSplit;
                    cltmpDomSplit.SetArray();
                    cltmpDomSplit.CopyFrom(in["logInfo"], cltmpDomSplit.GetAllocator());

                    RS_U64 u64tmpVal = 0;
                    RS_S32 s32MainType = 0;
                    RS_S32 s32SubType = 0;

                    for (RS_U32 i = 0; i < cltmpDomSplit.Size(); ++i)
                    {
                        const hl::json::Value &cltmpVal = cltmpDomSplit[i];
                        if(cltmpVal.HasMember("timeVal") && cltmpVal["timeVal"].IsInt())
                            u64tmpVal = cltmpVal["timeVal"].GetInt();
                    
                        if(cltmpVal.HasMember("MainType") && cltmpVal["MainType"].IsInt())
                            s32MainType = cltmpVal["MainType"].GetInt();
                    
                        if(cltmpVal.HasMember("SubType") && cltmpVal["SubType"].IsInt())
                            s32SubType = cltmpVal["SubType"].GetInt();
                    
                        if((u64tmpVal >= u64StartTimeVal && u64tmpVal < u64EndTimeVal) && \
                            ((LOG_ALL == in.MainType) || ((0xff == in.SubType) && (in.MainType == s32MainType)) || \
                            ((in.MainType == s32MainType) && (in.SubType == s32SubType))))
                            {
                                out.insert(std::make_pair(u64tmpVal, cltmpVal));
                            }
                    }
                }
            }
            iter++;
        }
        while(iter != m_mlog.end());

        if(u64EndKey == m_u64CurrLogTimeVal)
        {
            RS_U64 u64tmpVal = 0;
            RS_S32 s32MainType = 0;
            RS_S32 s32SubType = 0;

            for(RS_U32 i = 0; i < m_scltmpLogDom.Size(); ++i)
            {
                const hl::json::Value &cltmpVal = m_scltmpLogDom[i];
                if(cltmpVal.HasMember("timeVal") && cltmpVal["timeVal"].IsInt())
                    u64tmpVal = cltmpVal["timeVal"].GetInt();

                if(cltmpVal.HasMember("MainType") && cltmpVal["MainType"].IsInt())
                    s32MainType = cltmpVal["MainType"].GetInt();

                if(cltmpVal.HasMember("SubType") && cltmpVal["SubType"].IsInt())
                    s32SubType = cltmpVal["SubType"].GetInt();

                if((u64tmpVal >= u64StartTimeVal && u64tmpVal < u64EndTimeVal) && \
                    ((LOG_ALL == in.MainType) || ((0xff == in.SubType) && (in.MainType == s32MainType)) || \
                    ((in.MainType == s32MainType) && (in.SubType == s32SubType))))
                    {
                        out.insert(std::make_pair(u64tmpVal, cltmpVal));
                    }
            }
        }
    }

    return (RS_U32)out.size();
}

RS_VOID LogManage::WriteLog(const hl::json::Value &jbody, DateTime_t &stTime, LogMainType_E enMainType, RS_U16 u16SubType, LogOperation_E enOpt, RS_BOOL bSaveToFlash)
{
    hl::json::document cltmpLogDom;
    cltmpLogDom.SetObject();

    cltmpLogDom.AddMember("timeVal", DateTimeToU64(stTime), cltmpLogDom.GetAllocator());

    hl::json::Value cltmpVal1(hl::json::kObjectType);
    cltmpVal1.AddMember("year", stTime.year, cltmpLogDom.GetAllocator());
    cltmpVal1.AddMember("month", stTime.month, cltmpLogDom.GetAllocator());
    cltmpVal1.AddMember("day", stTime.day, cltmpLogDom.GetAllocator());
    cltmpVal1.AddMember("minute", stTime.minute, cltmpLogDom.GetAllocator());
    cltmpVal1.AddMember("second", stTime.second, cltmpLogDom.GetAllocator());
    cltmpVal1.AddMember("week", stTime.week, cltmpLogDom.GetAllocator());
    cltmpLogDom.AddMember("time", cltmpVal1, cltmpLogDom.GetAllocator());

    cltmpLogDom.AddMember("Level", 0, cltmpLogDom.GetAllocator());
    cltmpLogDom.AddMember("MainType", enMainType, cltmpLogDom.GetAllocator());
    cltmpLogDom.AddMember("SubType", u16SubType, cltmpLogDom.GetAllocator());
    cltmpLogDom.AddMember("Operation", enOpt, cltmpLogDom.GetAllocator());
    cltmpLogDom.AddMember("SubInfo", jbody, cltmpLogDom.GetAllocator());

    WriteLog(cltmpLogDom, bSaveToFlash);

    return;
}

RS_BOOL LogManage::WriteLog(const hl::json::Value &jlog, RS_BOOL bSaveToFlash)
{
    if(RS_FALSE == checkLog(jlog))
    {
        DEBUG("format error ...");
        return RS_FALSE;
    }

    DEBUG("OK");
    DateTime_t sttmpTimeVal = {0};

    const hl::json::Value &cltmpVal = jlog["time"];

    if(!cltmpVal.IsObject())
    {
        DEBUG("time missing ...");
        return RS_FALSE;
    }

    if (cltmpVal.HasMember("year") && cltmpVal["year"].IsInt())
       sttmpTimeVal.year = cltmpVal["year"].GetInt();
    if (cltmpVal.HasMember("month") && cltmpVal["month"].IsInt())
       sttmpTimeVal.month = cltmpVal["month"].GetInt();
    if (cltmpVal.HasMember("day") && cltmpVal["day"].IsInt())
       sttmpTimeVal.day = cltmpVal["day"].GetInt();
    if (cltmpVal.HasMember("hour") && cltmpVal["hour"].IsInt())
       sttmpTimeVal.hour = cltmpVal["hour"].GetInt();
    if (cltmpVal.HasMember("minute") && cltmpVal["minute"].IsInt())
       sttmpTimeVal.minute = cltmpVal["minute"].GetInt();
    if (cltmpVal.HasMember("second") && cltmpVal["second"].IsInt())
       sttmpTimeVal.second = cltmpVal["second"].GetInt();
    if (cltmpVal.HasMember("week") && cltmpVal["week"].IsInt())
       sttmpTimeVal.week = cltmpVal["week"].GetInt();

    DEBUG("Log time: %04d-%02d-%02d %02d:%02d:02d", sttmpTimeVal.year, sttmpTimeVal.month, sttmpTimeVal.day, \
                sttmpTimeVal.hour, sttmpTimeVal.minute, sttmpTimeVal.second);

    DealwithSysTimeChanges(sttmpTimeVal);

    m_scltmpLogDom.PushBack(jlog, m_scltmpLogDom.GetAllocator());
    //std::sort(m_scltmpLogDom.begin(), m_scltmpLogDom.end(), sort_json_array);
    if(bSaveToFlash)    SaveLog();

    return RS_TRUE;
}

RS_BOOL LogManage::SaveLog()
{
    DEBUG("OK");

    CObjectLock ObjLock(&m_lock);

    packLog();

    /* Change map to json */
    hl::json::document cltmpLogDom3;
    cltmpLogDom3.SetArray();

	std::map<RS_U64, hl::json::Value>::iterator iter = m_mlog.begin();
	do
	{
        cltmpLogDom3.PushBack(iter->second, cltmpLogDom3.GetAllocator());
		iter++;
	}
	while(iter != m_mlog.end());

    /* Change json to string, filled the head for save */
    std::string sltmpVal2;
    jsonStringExchange(cltmpLogDom3, sltmpVal2, RS_TRUE);

    NewLogHead_t stLogHead = {0};
    stLogHead.size = sltmpVal2.size();

    stLogHead.crc = GenerateCrc(0, (const RS_S8 *)sltmpVal2.c_str(), sltmpVal2.size());
    rs_memcpy_s(stLogHead.magic, sizeof(stLogHead.magic),  NEWLOG_HAND_MAGIC, strlen(NEWLOG_HAND_MAGIC));

    RS_S8 *ps8tmpLog = new RS_S8[stLogHead.size + sizeof(NewLogHead_t) + 1];
    rs_memset_s(ps8tmpLog, stLogHead.size + sizeof(NewLogHead_t) + 1, 0, stLogHead.size + sizeof(NewLogHead_t) + 1);
    rs_memcpy_s(ps8tmpLog, stLogHead.size + sizeof(NewLogHead_t) + 1, &stLogHead, sizeof(NewLogHead_t));
    rs_sprintf_s(ps8tmpLog + sizeof(NewLogHead_t), sizeof(ps8tmpLog)-sizeof(NewLogHead_t) , "%s", sltmpVal2.c_str());

	if(!FlashManage::Instance()->WriteFlash(FlashManage::LogData_E, ps8tmpLog, stLogHead.size + sizeof(NewLogHead_t) + 1))
	{
		DEBUG("write log failed ...");
		return RS_FALSE;
	}
	//sync();

    delete ps8tmpLog;
    ps8tmpLog = NULL;

    return RS_TRUE;
}

RS_BOOL LogManage::ReadLog()
{
    DEBUG("OK");

    CObjectLock ObjLock(&m_lock);
    NewLogHead_t sttmpHead = {0};

	if(!FlashManage::Instance()->ReadFlash(FlashManage::LogData_E, (RS_VOID *)&sttmpHead, sizeof(NewLogHead_t)))
	{
		DEBUG("read log failed ...");
		ClearLog();
		return RS_FALSE;
	}

    RS_S8 *ps8tmpLog = new RS_S8[sttmpHead.size + sizeof(NewLogHead_t) + 1];
    rs_memset_s(ps8tmpLog, sttmpHead.size + sizeof(NewLogHead_t) + 1, 0, sttmpHead.size + sizeof(NewLogHead_t) + 1);

	if(!FlashManage::Instance()->ReadFlash(FlashManage::LogData_E, (RS_VOID *)ps8tmpLog, sttmpHead.size + sizeof(NewLogHead_t) + 1))
	{
		DEBUG("read log failed ...");
		ClearLog();
		return RS_FALSE;
	}

    NewLogHead_t *pstLogHead = (NewLogHead_t *)ps8tmpLog;
    RS_U32 u32Crc = GenerateCrc(0, ps8tmpLog + sizeof(NewLogHead_t), pstLogHead->size);
    if(u32Crc != pstLogHead->crc)
    {
		DEBUG("check log crc error ...");
		ClearLog();
		return RS_FALSE;
    }

    hl::json::document cltmpLogDom;
    cltmpLogDom.SetArray();
	cltmpLogDom.Parse(ps8tmpLog + sizeof(NewLogHead_t));

    delete ps8tmpLog;
    ps8tmpLog = NULL;

    m_mlog.clear();

    for(RS_U32 i = 0; i < cltmpLogDom.Size(); ++i)
    {
        const hl::json::Value &cltmpVal = cltmpLogDom[i];
        if((cltmpVal.HasMember("TimeVal") && cltmpVal["TimeVal"].IsInt()))
        {
            RS_U64 u64Key = cltmpVal["TimeVal"].GetInt();
            std::map<RS_U64, hl::json::Value>::iterator iter = m_mlog.find(u64Key);
            if(iter != m_mlog.end())    continue;
            m_mlog.insert(std::make_pair(u64Key, cltmpVal));
        }
    }

	return RS_TRUE;
}

RS_BOOL LogManage::ClearLog()
{
    DEBUG("OK");
    CObjectLock ObjLock(&m_lock);

    DateTime_t stCurTime = SysTimeManage::GetSysTime();
    stCurTime.year -= 2000;

    m_u64CurrLogTimeVal = 0;
    DealwithSysTimeChanges(stCurTime);
    m_mlog.clear();

    std::string sltmpVal = "{}";

    NewLogHead_t stLogHead = {0};
    stLogHead.size = sltmpVal.size();

    stLogHead.crc = GenerateCrc(0, (const RS_S8 *)sltmpVal.c_str(), sltmpVal.size());
    rs_memcpy_s(stLogHead.magic, sizeof(stLogHead.magic), NEWLOG_HAND_MAGIC, strlen(NEWLOG_HAND_MAGIC));

    RS_S8 *ps8tmpLog = new RS_S8[stLogHead.size + sizeof(NewLogHead_t) + 1];
    rs_memset_s(ps8tmpLog, stLogHead.size + sizeof(NewLogHead_t) + 1, 0, stLogHead.size + sizeof(NewLogHead_t) + 1);
    rs_memcpy_s(ps8tmpLog, stLogHead.size + sizeof(NewLogHead_t) + 1, &stLogHead, sizeof(NewLogHead_t));
    rs_sprintf_s(ps8tmpLog + sizeof(NewLogHead_t), sizeof(ps8tmpLog)-sizeof(NewLogHead_t), "%s", sltmpVal.c_str());

	if(!FlashManage::Instance()->WriteFlash(FlashManage::LogData_E, ps8tmpLog, stLogHead.size + sizeof(NewLogHead_t) + 1))
	{
		DEBUG("write log failed ...");
		return RS_FALSE;
	}
	//sync();

    delete ps8tmpLog;
    ps8tmpLog = NULL;

    return RS_TRUE;
}

RS_VOID LogManage::DealwithOldLogStructSizeChanged(RS_S8 *pstLog)
{
	LogHead_t *pstLogHead = (LogHead_t*)pstLog;
	RS_S32 s32OldSize = pstLogHead->structSize;
	
	RS_S8 * pstNewLogCache = (RS_S8*)malloc(sizeof(LogHead_t) + MAX_LOG_NUM * LOG_SIZE + 1);
	if(!pstNewLogCache)
	{
		DEBUG("bad malloc ...");
		exit(0);
	}

	rs_memset_s(pstNewLogCache, sizeof(LogHead_t) + MAX_LOG_NUM * LOG_SIZE + 1, 0, sizeof(LogHead_t) + MAX_LOG_NUM * LOG_SIZE + 1);

	pstLogHead->structSize = LOG_SIZE;
	rs_memcpy_s(pstNewLogCache, sizeof(LogHead_t), pstLogHead, sizeof(LogHead_t));

	IpcLog_t* pstNewLog = (IpcLog_t*)(pstNewLogCache + sizeof(LogHead_t));
	RS_S8* pstOldLog = pstLog + sizeof(LogHead_t);
	
	for(RS_S32 i = 0; i < pstLogHead->itemNum; i++)
	{
		rs_memcpy_s(pstNewLog + i, s32OldSize, pstOldLog + s32OldSize * i, s32OldSize);
	}

	free(pstLog);
	pstLog = pstNewLogCache;
	
    return;
}

RS_BOOL LogManage::packOldLog(IpcLog_t& log, RS_S32 index)
{
    DateTime_t stTime = {0};
    TimeTypeSwitch(&log.time.time, &stTime);

    if(0 == index)
    {
        DateTime_t sttmpTime = {0};
        rs_memcpy_s(&sttmpTime, sizeof(DateTime_t), &stTime, sizeof(DateTime_t));
        m_u64CurrLogTimeVal = getKey(sttmpTime);
        m_scltmpLogDom.Clear();
    }

    hl::json::document cltmpLogDom;
    cltmpLogDom.SetObject();

    switch(log.MainType)
    {
        case LOG_CONFIG:
        {
            cltmpLogDom.AddMember("IPaddr", std::string(log.LogInfo.ConfigLog.IPaddr), cltmpLogDom.GetAllocator());
            cltmpLogDom.AddMember("ChnID", log.LogInfo.ConfigLog.ChnID, cltmpLogDom.GetAllocator());
        }
            break;
        case LOG_ALARM:
        {
            cltmpLogDom.AddMember("ChnID", log.LogInfo.AlarmLog.ChnID, cltmpLogDom.GetAllocator());
            cltmpLogDom.AddMember("Record", log.LogInfo.AlarmLog.Record, cltmpLogDom.GetAllocator());
        }
            break;
        case LOG_USER_LOCAL:
        {
            cltmpLogDom.AddMember("IPaddr", std::string(log.LogInfo.UserLog.IPaddr), cltmpLogDom.GetAllocator());
            cltmpLogDom.AddMember("UserName", std::string(log.LogInfo.UserLog.UserName), cltmpLogDom.GetAllocator());
        }
            break;
        case LOG_STORAGE:
        {
            cltmpLogDom.AddMember("HddID", std::string(diskIDToString(log.LogInfo.StorageLog.HddID).toUtf8().data()), cltmpLogDom.GetAllocator());
            cltmpLogDom.AddMember("IPaddr", std::string(log.LogInfo.StorageLog.IPaddr), cltmpLogDom.GetAllocator());
            cltmpLogDom.AddMember("Result", std::string(log.LogInfo.StorageLog.Result), cltmpLogDom.GetAllocator());
        }
            break;
        case LOG_NETWORK:
        {
            cltmpLogDom.AddMember("IPaddr", std::string(log.LogInfo.NetworkLog.IPaddr), cltmpLogDom.GetAllocator());
            cltmpLogDom.AddMember("UserName", std::string(log.LogInfo.NetworkLog.UserName), cltmpLogDom.GetAllocator());
            cltmpLogDom.AddMember("ChnID", log.LogInfo.NetworkLog.ChnID, cltmpLogDom.GetAllocator());
            cltmpLogDom.AddMember("Record", log.LogInfo.NetworkLog.Record, cltmpLogDom.GetAllocator());
        }
            break;
        default:
            break;
    }

    WriteLog(cltmpLogDom, stTime, log.MainType, log.SubType, log.Operation);
    return RS_TRUE;
}

RS_BOOL LogManage::SyncOldLog(RS_S8 *pstLog)
{
	LogHead_t *pstOldLogHead = (LogHead_t*)pstLog;

    if(pstOldLogHead->structSize != LOG_SIZE)
    {
        DEBUG("## log struct size changed, system will sync log struct! ##");
        DealwithOldLogStructSizeChanged(pstLog);
    }

	for(RS_S32 i = 0; i < pstOldLogHead->itemNum; i++)
	{
	    packOldLog(pstLog + sizeof(LogHead_t) + LOG_SIZE * i, i);
	}

    return RS_TRUE;   
}

RS_BOOL LogManage::CheckLog()
{
    RS_S8 *ps8OldLog = new RS_S8[sizeof(LogHead_t) + MAX_LOG_NUM * LOG_SIZE + 1];
    rs_memset_s(ps8OldLog, sizeof(LogHead_t) + MAX_LOG_NUM * LOG_SIZE + 1, 0, sizeof(LogHead_t) + MAX_LOG_NUM * LOG_SIZE + 1);

	if(!FlashManage::Instance()->ReadFlash(FlashManage::LogData_E, ps8OldLog, sizeof(LogHead_t) + MAX_LOG_NUM * LOG_SIZE))
	{
		DEBUG("read log failed ...");
		return RS_FALSE;
	}

	LogHead_t *pstOldLogHead = (LogHead_t*)ps8OldLog;
	NewLogHead_t *pstNewLogHead = (NewLogHead_t*)ps8OldLog;

    if((0 != memcmp(pstNewLogHead->magic, NEWLOG_HAND_MAGIC, strlen(NEWLOG_HAND_MAGIC))) && \
        (0 != memcmp(pstOldLogHead->magic, LOG_HEAD_MAGIC, strlen(LOG_HEAD_MAGIC))))
    {
		DEBUG("## log head magic error, system will write log from the beginning! ##");
        delete []ps8OldLog;
        ClearLog();
        return RS_FALSE;
	}

    if(0 == memcmp(pstOldLogHead->magic, LOG_HEAD_MAGIC, strlen(LOG_HEAD_MAGIC)))
    {
        if(RS_TRUE != SyncOldLog(ps8OldLog))
        {
    		DEBUG("## SyncOldLog error, system will write log from the beginning! ##");
            delete []ps8OldLog;
            ClearLog();
            return RS_FALSE;
    	}
    }

    delete []ps8OldLog;
    return RS_TRUE;    
}

RS_VOID LogManage::Init()
{
    DEBUG("OK");

    if(RS_TRUE == CheckLog())
        ReadLog();

    return;    
}
#endif

