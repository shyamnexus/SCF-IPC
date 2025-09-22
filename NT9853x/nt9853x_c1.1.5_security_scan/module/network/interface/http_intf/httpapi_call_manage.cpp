#include "httpapi_call_manage.h"
#include "commondebug.h"

HttpApiCallInfo::HttpApiCallInfo(std::string func, unsigned int line)
{
	_id = 0;
	_line = line;
	_func = func;
	clock_gettime(CLOCK_MONOTONIC, &_callTime);
}

HttpApiCallInfo::~HttpApiCallInfo()
{
}

void HttpApiCallInfo::printCallInfo(struct timespec curTime)
{
	CDEBUG(DBG_COLOR_RED, "id:[%u] line:[%u] func:[%s] callTime:[%ld]", _id, _line, _func.c_str(), curTime.tv_sec - _callTime.tv_sec);
}

HttpApiCall::HttpApiCall(std::string func, unsigned int line)
{ 
	info = std::make_shared<HttpApiCallInfo>(func, line);
	m_Lock.lock();
	info.get()->setId(_mapId++);
	_apiCallMap.insert(std::make_pair(info.get()->getId(), info));
	m_Lock.unlock();
}

HttpApiCall::~HttpApiCall()
{
	m_Lock.lock();
	auto iter = _apiCallMap.find(info.get()->getId());
	if(iter != _apiCallMap.end())
	{
		_apiCallMap.erase(iter);
	}
	m_Lock.unlock();
}

void printCurApiCallMap(unsigned int tid)
{
	struct timespec curTime{};
	clock_gettime(CLOCK_MONOTONIC, &curTime);
	
	m_Lock.lock();
	for(auto iter = _apiCallMap.begin(); iter != _apiCallMap.end(); iter++)
	{
		iter->second.get()->printCallInfo(curTime);
	}
	m_Lock.unlock();
}


