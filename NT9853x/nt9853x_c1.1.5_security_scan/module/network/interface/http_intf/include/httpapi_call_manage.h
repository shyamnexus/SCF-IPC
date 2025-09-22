#ifndef __HTTPAPI_CALL_MANAGE_H__
#define __HTTPAPI_CALL_MANAGE_H__
#include <time.h>
#include <string.h>
#include <map>
#include "rslock.h"
#include <memory>
#include <string>

class HttpApiCallInfo;
static std::map<unsigned int, std::shared_ptr<HttpApiCallInfo>> _apiCallMap;
static unsigned int _mapId = 0;
static RsMuteLock m_Lock;

void printCurApiCallMap(unsigned int tid);

class HttpApiCallInfo
{
public:
	void setId(unsigned int id){ _id = id; }
	unsigned int getId(){ return _id; }
	void printCallInfo(struct timespec curTime);
	HttpApiCallInfo(std::string func, unsigned int line);
	~HttpApiCallInfo();

private:
	unsigned int _id;
	unsigned int _line;
	std::string _func;
	struct timespec _callTime;
};

class HttpApiCall
{
public:
	HttpApiCall(std::string func, unsigned int line);
	~HttpApiCall();

private:
	std::shared_ptr<HttpApiCallInfo> info;
};

#endif

