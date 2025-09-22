#include "cwritelog.h"
#include "mainthread.h"
#include "cauditlog.h"
#include "commondef.h"

C_WriteLog::C_WriteLog(const char* call_fun, long long int call_line, int logtype, int loglevel, std::string logstr, ...):m_loglevel(LOG_ERROR)
{
	if(loglevel <= m_loglevel)
	{
		if(logstr.size() == 0)
		{
			DEBUG("FUN = %s LINE = %d  CWriteLog msg is null!\n", __FUNCTION__, __LINE__);
		}
		
		DateTime_t stDateTime = SysTimeManage::GetSysTime();
		
		char strbuf[16000] = {0};

		rs_sprintf_s(strbuf, sizeof(strbuf), "<%s:%lld %d-%d-%d %d:%d:%d> ", call_fun, call_line, \
		             stDateTime.year - 2000, stDateTime.month, stDateTime.day,
                     stDateTime.hour, stDateTime.minute, stDateTime.second);

		va_list vArgList;
		va_start(vArgList, logstr);
		vsnprintf_s(strbuf + strlen(strbuf), sizeof(strbuf) - strlen(strbuf), sizeof(strbuf) - strlen(strbuf), logstr.c_str(), vArgList);
		va_end(vArgList);
		rs_sprintf_s(strbuf + strlen(strbuf), sizeof(strbuf) - strlen(strbuf), "\n");
		
		m_strlogData.clear();
		m_strlogData += strbuf;

		if(logtype == 1)
		{
			C_AuditLog::Instance()->add_DBG_P2P_OPT_WriteTask(C_AuditLog::DBG_LOG_ENUM, m_strlogData, false);
		}
		else if(logtype == 3)
		{
			C_AuditLog::Instance()->add_DBG_P2P_OPT_WriteTask(C_AuditLog::P2P_LOG_ENUM, m_strlogData, true);
		}
	}	
}

C_WriteLog::C_WriteLog(const char* call_fun, long long int call_line, int logtype, std::string userName, std::string logstr, ...):m_loglevel(LOG_ERROR)
{
	if(logstr.size() == 0)
	{
		DEBUG("FUN = %s LINE = %d  CWriteLog msg is null!\n", __FUNCTION__, __LINE__);
	}
	
	DateTime_t stDateTime = SysTimeManage::GetSysTime();
	
	char strbuf[2048] = {0};

	if(userName.empty())
	{
		rs_sprintf_s(strbuf, sizeof(strbuf), "[%s]:<%s:%lld %d-%d-%d %d:%d:%d> ", USER_CONFIG, call_fun, call_line, \
		             stDateTime.year - 2000, stDateTime.month, stDateTime.day, stDateTime.hour, stDateTime.minute, stDateTime.second);
	}
	else
	{
		rs_sprintf_s(strbuf, sizeof(strbuf), "[%s]:<%s:%lld %d-%d-%d %d:%d:%d> ", userName.c_str(), call_fun, call_line, \
		             stDateTime.year - 2000, stDateTime.month, stDateTime.day, stDateTime.hour, stDateTime.minute, stDateTime.second);
	}
	
	va_list vArgList;
	va_start(vArgList, logstr);
	vsnprintf_s(strbuf + strlen(strbuf), sizeof(strbuf) - strlen(strbuf), sizeof(strbuf) - strlen(strbuf), logstr.c_str(), vArgList);
	va_end(vArgList);
	rs_sprintf_s(strbuf + strlen(strbuf), sizeof(strbuf) - strlen(strbuf), "\n");
	
	m_strlogData.clear();
	m_strlogData += strbuf;

	C_AuditLog::Instance()->add_DBG_P2P_OPT_WriteTask(C_AuditLog::OPT_LOG_ENUM, m_strlogData, false);
}



C_WriteLog::~C_WriteLog()
{

}


