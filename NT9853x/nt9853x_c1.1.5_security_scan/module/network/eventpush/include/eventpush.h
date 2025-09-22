#ifndef __EVENT_PUSH__H__
#define __EVENT_PUSH__H__
#include "alarmlist.h"
#include <curl/curl.h>

typedef void* HandleAlarmList;


class EventValue {
public:
EventValue(std::string key, std::string value) {
mKey = key;
mValue = value;
}
public:
std::string mKey;
std::string mValue;
};


class MainThread;
class AlarmeventPush
{
public:
	static AlarmeventPush* Instance();
	//typedef std::map<std::string, std::string> BODY_MAP;	
	typedef std::vector<EventValue> BODY_VECTOR;

	AlarmeventPush();
	~AlarmeventPush();

	bool Start();
	bool MakeEventPushBody(std::string& jsonbody,const char *pDeviceName,
                        	const char *pIpaddr, const char *pMac, const char *pChannelName, 
                        	const char *pEventType, const char *pEventaction, 
                        	const char *pCreatetime, bool IsInt, int s32LinkChn);
	
	bool MakeEventPushBody(std::string& jsonbody, BODY_VECTOR& bodyvector, bool IsInt, int s32LinkChn);
	bool MakeKeepAliveBody(std::string& jsonbody);

	bool POST_PushAlarmevent4Curl(const std::string& reqUrl, const std::string& userIdPwd, const std::string& jsonbody, CURLcode &curlCode, int timeout = 10);
	bool GET_PushAlarmevent4Curl(const std::string& reqUrl, const std::string& userIdPwd, CURLcode &curlCode);
	bool UDP_UnicastPush(const std::string reqUrl,int port,const char* pHost);
	bool UDP_MulticastPush(const std::string reqUrl,int port, const char* pHost);
	bool UDP_BroadcastPush(const std::string reqUrl,int port);

	void GetEventType(const ALARM_INFO_S *pAlarmInfo,std::string& AlarmType);
	static void SendKeepAlive(unsigned int tid);

	void startTimer();	 
	void stopTimer();	 
private:
	static void* thread_run_cb(void* pContext);

	void MakeAuthUserPwd(std::string& fmtPwd, const char *pUser, 
				const char *pwd);
	void MakeHttpRequestUrl(std::string& fmtUrl, const char* pHost,
			unsigned int Port, const char *ptakeUrl,int httpType);
	void MakeEventPushTime(char* fmtTime, const DateTime_t* pTime, int fmtTime_size);
	void MakeGetEventPushBody(std::string& fmtUrl, std::string& Url, const char *pEventType, const char *pCreatetime,
                              const char *pEventaction, const char *pChannelName, const char *pMac, int s32LinkChn);
	bool DetectServer();

private:
	static AlarmeventPush* m_pCInstance;

	pthread_t 	_pthId;	
	bool _fgexit;
	bool _sendkeepalive;
	unsigned int _TimerID;  
	
public:
	std::string m_sessionId;
	RS_U8 bpLinkagePushSwitch[32]; 
	unsigned int m_u32ReadIndex;
	unsigned int m_u32ReadPos;
	bool statusChangeFlag;
};

#endif 
