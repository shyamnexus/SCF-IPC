#ifndef _RS_LOG_MANAGE_H_
#define _RS_LOG_MANAGE_H_
//#include <fcntl.h>
//#include <cstdio>
//#include <cstdlib>
//#include <cstring>
#include <sys/types.h>
//#include <unistd.h>
#include "commontype.h"
#ifdef SUPPORT_LOG_JSON_FORMAT
#include <hl/json.h>
#include "commonfunc.h"
#endif
#include <string>
#include <map>
#include "network_log.h"

#if defined(_SDK_SC335X_16M_)
#define MAX_LOG_NUM       500            
#define LOG_BLOCK_NUM     1              
#define LOG_BLOCK_SIZE    64 * 1024     /*64k*/
#define MAX_LOG_CACHE_NUM 32             
#define BlOCK_LOG_NUM     500            
#define BlOCK_CAPACITY    1               
#else
#if defined(_SDK_SC338Q_64M_)
#define LOG_BLOCK_NUM     4              
#define BlOCK_CAPACITY    2               
#else
#define LOG_BLOCK_NUM     16             
#define BlOCK_CAPACITY    8              
#endif
#define MAX_LOG_NUM       1000           
#define LOG_BLOCK_SIZE    128 * 1024    /*128k*/
#define MAX_LOG_CACHE_NUM 64             
#define BlOCK_LOG_NUM     1000           
#endif
#define LOGBLOCK_DESC_SIZE  128           
#define LOG_SIZE          ((RS_S32)sizeof(IpcLog_t))  

#define LOG_CACHE_TIME_OUT 900   

#if defined(_SDK_SC335X_16M_)
#define HIGH_PRIV_NUM     1000  
#else
#define HIGH_PRIV_NUM     3000  
#endif
#define MIDDLE_PRIV_NUM   0     
#define NORMAL_PRIV_NUM   0     

#define LOG_HEAD_MAGIC "SECUREYE"
#define NEWLOG_HAND_MAGIC  "#NEWRAY#SHARP#LOGCONFIG#"
#define LOG_BLOCK_PRE_MAGIC "RRWebLog"

typedef struct _log_head_t_
{
	RS_S8   magic[8];    
	RS_S32  itemNum;     
	RS_S32  structSize;  
	RS_U8   reserve[48];
}LogHead_t;

typedef struct _newlog_head_t_
{
	RS_U8	magic[24];
	RS_U32	crc;
	RS_U32	size;
    RS_U8	reserve[96];
}NewLogHead_t;

 
typedef struct log_block_describe_Info
{ 
    RS_S8  magic[8];          
    RS_S32 log_size;     
    RS_S32 log_num;      
    RS_S32 pos;          
    RS_U64 start_time;   
    RS_U64 end_time;     
    RS_U8  reserve[88];
} LogBlockDescInfo_t; 

typedef RS_VOID (*FuncSetPriv)(RS_VOID* pLog);

class LogManage
{
public:
	LogManage();
	~LogManage();

	RS_BOOL InitLogManage(FuncSetPriv pFunc);
    RS_BOOL CompatibleOldLog(LogHead_t* oldLogHead, RS_S8* uniBlock, int tempSize, RS_U32 uniBlockSize);
	RS_BOOL LogHandle(IpcLog_t* pLog, RS_S32 logNum, RS_S8* uniBlock, LogBlockDescInfo_t* pstLogBlkDescInfo, RS_U32 pLogSize, RS_U32 uniBlockSize);
	RS_BOOL WriteLog(const RS_VOID* pLog, const RS_BOOL bForceWrite = RS_FALSE);
	RS_VOID SearchLog(RS_VOID* pCondition);
    RS_BOOL GetAllSearchLog();
    RS_BOOL ExportSearchLog(RS_VOID* pCondition, RS_S32* req_pos, RS_S32* req_num);
	RS_BOOL ClearLog();

#ifdef SUPPORT_LOG_JSON_FORMAT
    RS_VOID Init();
    RS_BOOL WriteLog(const hl::json::Value &jbody, DateTime_t &stTime, LogMainType_E enMainType, RS_U16 u16SubType, LogOperation_E enOpt, RS_BOOL bSaveToFlash = RS_FALSE);
    RS_U32 SearchLog(LogSearchInput_t &in, std::map<RS_U64, hl::json::Value> &out);
    RS_BOOL ClearLog(RS_BOOL bSaveToFlash);
    RS_VOID DealwithSysTimeChanges(const DateTime_t& stCurTime);
#endif

private:
    RS_VOID chkIpcLogsize();
	static RS_S32 CompareTime(const RS_VOID* val1, const RS_VOID* val2);
	static RS_S32 CompareTimeSTB(const RS_VOID* val1, const RS_VOID* val2); 
	static RS_S32 ComparePrivi(const RS_VOID* val1, const RS_VOID* val2);

	//RS_S32 HandleOverWrite();
	//RS_VOID HandleStructSizeChanged();
	RS_BOOL ReadLogFromFlash(RS_VOID* pBuffer, const RS_S32 size, off_t offset = 0);
	RS_BOOL WriteLogToFlash(RS_VOID* pBuffer, const RS_S32 len, off_t offset = 0);
	//RS_BOOL RemoveInvalidLog(RS_S8* pCache, RS_S32* pSize);

#ifdef SUPPORT_LOG_JSON_FORMAT
    RS_BOOL ReadLog();
    RS_BOOL SaveLog();
    RS_BOOL CheckLog();
    RS_BOOL SyncOldLog(RS_S8 *pstLog);
    RS_BOOL packOldLog(IpcLog_t& log);
    RS_VOID DealwithOldLogStructSizeChanged(RS_S8 *pstLog);
    RS_BOOL WriteLog(const hl::json::Value &jlog, RS_BOOL bSaveToFlash = RS_FALSE);
    RS_BOOL packLog();
    RS_BOOL unpackLog(RS_U64 u64key, hl::json::Value &js);
#endif

private:
	RS_S8*          m_pCache;           
	const RS_S32    m_cacheSize;        
	RS_U32          m_curCacheNum;      
	FuncSetPriv     m_pFunc;            
    std::map<RS_S32, LogBlockDescInfo_t> m_mlogpreblkdesc; 
	pthread_mutex_t m_logLock;          

    std::map<RS_U64, IpcLog_t> m_allLog; 

#ifdef SUPPORT_LOG_JSON_FORMAT
    std::map<RS_U64, hl::json::Value> m_mlog;    /* key is timeval, value is compressed json data */
    hl::json::document m_scltmpLogDom;      /* write or read this day for log */
    RS_U64 m_u64CurrLogTimeVal;              /* current writing log 's timeval */
    CMutLock m_lock;
#endif
};

#endif

