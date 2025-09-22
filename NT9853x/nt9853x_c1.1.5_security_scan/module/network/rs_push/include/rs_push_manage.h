#ifndef __RS_PUSH_MANAGE_H__
#define __RS_PUSH_MANAGE_H__
#include <dev_cloud/dev_push_service.h>
#include "NewEventAlarm.h"
#ifdef USE_IOSERVICE_POOL
#include "ioservice_pool.h"
#else
#include <hl/net_driver.h>
#endif

class RsPushManage
{
#ifndef USE_IOSERVICE_POOL
	struct _rspush_service_;
	typedef ho::net_service2<_rspush_service_> RsPushService;
#endif

public:
	static RsPushManage *Instance() { static RsPushManage obj; return &obj; }
	RsPushManage();
	bool InitPushConfig();
	std::string GetMobilePushInfoJson();
	void SetMobilePushInfoJson(const std::string& str);

private:
	void StartUUIDService();
	void AlarmDealHandle();
	void GetJsonData();
	bool NetToParamFunc(const std::string &token);
	void GetAlarmMsg(const dev_push_service::get_push_msg_cb_type& f);
	void RefineintTypes(hl::json::document& dom, RS_S32 status, RS_U32 SmartType, bool needRead, ALARM_INFO_S *stP2PAlarmInfo);
	void GetAlarmChnInfo(hl::json::document &dom, bool &needRead, hl::json::document::AllocatorType &allocator, ALARM_INFO_S& stP2PAlarmInfo);
	void GetTimeDiff(int &timeDiff);
	void StartTimerAlarmDeal();
	void OnTimerAlarmDeal();
	void Go();

	boost::asio::steady_timer m_HandleTimer;

	bool			m_bInit;
	int				m_s32PushReadBit;
	bool			m_bcbNeedInit;
	std::string		m_MobilePushInfo_Json;   
	std::string		m_pushSessionId;   
	unsigned int 	m_u32ReadIndex;
	unsigned int 	m_u32ReadPos;
	std::bitset<SUBS_MAX_NUM>	m_subscribeType;
	dev_push_service::get_push_msg_cb_type 	m_pushCallback;
	pthread_mutex_t m_pushCallbackLock;
	pthread_mutex_t m_MobilePushInfoLock;
};

#endif

