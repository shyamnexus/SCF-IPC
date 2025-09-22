#ifndef __CWRITELOG_H__
#define __CWRITELOG_H__

#include <hl/json.h>
#include <boost/lexical_cast.hpp>
#include "log_def.h"

class C_WriteLog {
public:

	enum LOG_LEVEL_ENUM
	{
		LOG_ERROR,
	    LOG_WARNING,
	   	LOG_DEBUG,
	};

	C_WriteLog(const char* call_fun, long long int call_line, int logtype, int loglevel, std::string logstr, ...);
	C_WriteLog(const char* call_fun, long long int call_line, int logtype, std::string userName, std::string logstr, ...);
	~C_WriteLog();

	int Getloglevel(){return m_loglevel;}
	int Setloglevel(LOG_LEVEL_ENUM loglevel)
	{
		m_loglevel = loglevel;
		return m_loglevel;
	}

private:

    LOG_LEVEL_ENUM m_loglevel;
	std::string m_strlogData;
	std::string m_MEMlogPath;

	
};

#define WRITE_DBG_LOG(loglevel, str, ...) \
	do{\
		C_WriteLog(__FUNCTION__, __LINE__, 1, loglevel, str, ##__VA_ARGS__);\
	}while(0);

#define WRITE_P2P_LOG(loglevel, str, ...) \
	do{\
		C_WriteLog(__FUNCTION__, __LINE__, 3, loglevel, str, ##__VA_ARGS__);\
	}while(0);

#define WRITE_OPT_LOG(userName, str, ...) \
	do{\
		C_WriteLog(__FUNCTION__, __LINE__, 2, userName, str, ##__VA_ARGS__);\
	}while(0);

#endif/*__CWRITELOG_H__*/

