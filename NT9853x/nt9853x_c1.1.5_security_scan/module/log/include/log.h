/********************************************************
  File name: log.h
  Author:wz gx
  Date: 2015/03/10
  Description:   
********************************************************/
#ifndef _RS_LOG_H_
#define _RS_LOG_H_
#include <stdlib.h>
#include <time.h>
#include "commontype.h"
#include "network_log.h"
#include "logmanage.h"

#include "autoreply.h"
#include "network_log.h"
#include "httpapi_optlog.h"
#include "httpapi_common.h"

typedef enum
{
    E_LOGINFO_TYPE_PID = 1,
    E_LOGINFO_TYPE_LCD,
    E_LOGINFO_TYPE_SOD,
    E_LOGINFO_TYPE_PD,
    E_LOGINFO_TYPE_FD,
    E_LOGINFO_TYPE_CC = 6,
    E_LOGINFO_TYPE_HM,
    E_LOGINFO_TYPE_CD,
    E_LOGINFO_TYPE_QD,
    E_LOGINFO_TYPE_LPD,
    E_LOGINFO_TYPE_RSD = 11,
    E_LOGINFO_TYPE_WhiteLight,
    E_LOGINFO_TYPE_Siren,
    E_LOGINFO_TYPE_RedBlueLight,
    E_LOGINFO_TYPE_SNMP,
    E_LOGINFO_TYPE_PPPOE = 16,
    E_LOGINFO_TYPE_INSTRUSION,
    E_LOGINFO_TYPE_REGIONENTRANCE,
    E_LOGINFO_TYPE_REGIONEXITING,
    E_LOGINFO_TYPE_RTMP,
    E_LOGINFO_TYPE_GB28181 = 21,
    E_LOGINFO_TYPE_IEEE802_1X,
    E_LOGINFO_TYPE_Upgrade_Save,
    E_LOGINFO_TYPE_Upgrade_Detect,
    E_LOGINFO_TYPE_Developer_Save,
    E_LOGINFO_TYPE_Developer_Export_Debuginfo = 26,
    E_LOGINFO_TYPE_Developer_Export_Searchlog,
	E_LOGINFO_TYPE_VT,
	E_LOGINFO_TYPE_AISCHDULE,
	E_LOGINFO_TYPE_Face_Features,
	E_LOGINFO_TYPE_AutoReboot,
    E_LOGINFO_TYPE_CaptureParam,
    E_LOGINFO_TYPE_CaptureSchedule,
    E_LOGINFO_TYPE_AlarmInput,
    E_LOGINFO_TYPE_AlarmOutput,
    E_LOGINFO_TYPE_MD,
    E_LOGINFO_TYPE_CloudService_Save,
    E_LOGINFO_TYPE_CloudService_Unbind,
    E_LOGINFO_TYPE_MULTITYPE,
    E_LOGINFO_TYPE_MAX
}LOG_INFO_TYPE_E;

typedef enum
{
    E_SYS_LOGINFO_TYPE_MainStreamException = 0, 
    E_SYS_LOGINFO_TYPE_SubStreamException, 
    E_SYS_LOGINFO_TYPE_ConnectionCountException, 
    E_SYS_LOGINFO_TYPE_APIBlockDetection, 
    E_SYS_LOGINFO_TYPE_MAX
}SYSTEM_LOG_INFO_TYPE_E;


class Log
{
public:
    static Log* Instance();
	Log(FuncSetPriv pFunc);
	~Log();
	RS_VOID WriteLog(IpcLog_t& log);
	RS_S32 SearchLog(LogSearchPara_t *pParam);
	RS_S32 ReleaseLog(RS_S8 *pParam);
	RS_VOID ProcessLogCacheTimeOut();
	RS_BOOL ClearLog();
	
	RS_VOID WriteLogTime(LogTimeVal_t& logTime, const DateTime_t& curTime);
    RS_VOID LogStructToJson(AutoReply& rep, LogSearchPara_t& logSearchParam, RS_S32 req_pos, RS_S32 req_num, RS_BOOL ifPaging, RS_BOOL ifFirstReq);
    RS_BOOL GetAllSearchLog();
    RS_BOOL ExportSearchLog(RS_VOID* pCondition, RS_S32* req_pos, RS_S32* req_num);
    RS_VOID SetLogInfoType(RS_S32& LogInfoType, char* client_type);
    RS_VOID GetLogInfoType(RS_S32& LogInfoType, char* client_type, LogMainType_E logMainType);

private:	
    static Log *m_pInstance;
	LogManage* m_pLogManage;
	time_t     m_lastWriteTime;
};
#endif


