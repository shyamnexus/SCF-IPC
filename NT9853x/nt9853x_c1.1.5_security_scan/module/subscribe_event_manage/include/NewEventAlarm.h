#ifndef __NEW_EVENT_ALARM_H__
#define __NEW_EVENT_ALARM_H__
#include "aitools.h"
#include <hl/json.h>
#include "alarmlist.h"
#include "snapmanager.h"
#include "rslock.h"
#include <bitset>
#include "timeddata.h"

typedef std::shared_ptr<ALARM_INFO_S> NewEventAlarmInfo;
typedef std::shared_ptr<std::vector<char>> s_Vptr;
#define SUBS_MAX_NUM 64
#define MAX_ALARMEVENT_SUBSCRIPTION_NUM 20 

typedef enum
{
	ALARMEVENT=0,
	AIFACE = 1,
	AIOBJ = 2,
	AIPLATE = 3,
	CCALARM = 4,
	HMALARM = 5,
	PTZINFO = 6
}NewAlarm_type_t;

typedef enum
{
	NO_SNAP = 0,
	SNAP_VGA = 1, //640*480
	SNAP_720P = 2,//1280*720
}Subs_Snap_res_t;

typedef struct _AlarmEvent_
{
	NewEventAlarmInfo newEventInfo;
}newEventInfo_t;

typedef struct _subscribe_info_
{
	RS_S32 width;
	RS_S32 height;
	bool AiPushFlag;
}subscribe_info_t;

/*************************** alarm report record info start**********************/
enum RecordFlag_E{
	NONE_RECORD_FG_E = 0,
	PLAN_NORMAL_RECORD_FG_E,
	MANUAL_NORMAL_RECORD_FG_E,
	MOTION_RECORD_FG_E,
	IO_RECORD_FG_E,
	MOTION_PIR_RECORD_FG_E,//5
	INT_RECORD_FG_E,	
	HARD_DOSK_RECORD_FG_E,	
	MAX_RECORD_FG_E
};

struct AlarmUpRecordInfo
{
	RecordFlag_E recordFg;
	RS_S32	channel;
	RS_BOOL isRecord; 
	
	bool operator == (const AlarmUpRecordInfo &st)
	{
		return (this->recordFg == st.recordFg) && (this->recordFg == st.recordFg);
	}

	bool operator == (const RecordFlag_E &recordFg)
	{
		return (this->recordFg == recordFg);
	}
};	


class newAlarmBase
{
public:
	newAlarmBase(NewAlarm_type_t type);
	virtual ~newAlarmBase();
	virtual void addAlarm(void *AlarmInfo){}
	virtual void toJson(AiTools::SDocument &doc){}
	NewAlarm_type_t getAlarmType();

	unsigned long long m_u64ConstructionTime {};    
    unsigned int m_u32Timeout{};                    
    unsigned int m_u32IndexId;                      

	NewAlarm_type_t m_type;
};

class newAlarmEvent : public newAlarmBase
{
public:
	newAlarmEvent(NewAlarm_type_t type,NewEventAlarmInfo EventInfo,SnapManager::Image img);
	newAlarmEvent(NewAlarm_type_t type,NewEventAlarmInfo EventInfo);
	virtual ~newAlarmEvent();
	virtual void addAlarm(void * AlarmInfo){}
	virtual void toJson(AiTools::SDocument &doc){}

	SnapManager::Image &getSnapImg(){return m_img;}
	NewEventAlarmInfo  getEventInfo() {return m_NewEventInfo;}
		
	SnapManager::Image m_img;
	NewEventAlarmInfo m_NewEventInfo;
};

class newAlarmFaceInfo : public newAlarmBase
{
public:
	newAlarmFaceInfo(NewAlarm_type_t type,AIAlarmFaceInfo FaceInfo);
	virtual ~newAlarmFaceInfo(){}
	virtual void addAlarm(void * AlarmInfo){}
	virtual void toJson(AiTools::SDocument &doc);

	AIAlarmFaceInfo getFaceInfo(){return m_AIFaceInfo;}

	AIAlarmFaceInfo m_AIFaceInfo;
};

class newAlarmObjInfo : public newAlarmBase
{
public:
	newAlarmObjInfo(NewAlarm_type_t type,SAISnapedObjInfo ObjInfo);
	virtual ~newAlarmObjInfo(){};
	virtual void addAlarm(void * AlarmInfo){}
	virtual void toJson(AiTools::SDocument &doc);

	SAISnapedObjInfo getObjInfo(){return m_AIobjInfo;}
	SAISnapedObjInfo m_AIobjInfo;
};

class newAlarmPlateInfo : public newAlarmBase
{
public:
	newAlarmPlateInfo(NewAlarm_type_t type,AIAlarmPlateInfo PlateInfo);
	virtual ~newAlarmPlateInfo(){}
	virtual void addAlarm(void * AlarmInfo){}
	virtual void toJson(AiTools::SDocument &doc);

	AIAlarmPlateInfo getPlateInfo(){return m_AIPlateInfo;}
	AIAlarmPlateInfo m_AIPlateInfo;
};

class ccAlarmInfo :public newAlarmBase
{
public:
	ccAlarmInfo(NewAlarm_type_t type,s_Vptr ccInfo) :newAlarmBase(type),m_ccInfo(ccInfo){}
	virtual ~ccAlarmInfo(){}
	virtual void addAlarm(void * AlarmInfo){}
	virtual void toJson(AiTools::SDocument &doc){}
	s_Vptr getData(){return m_ccInfo;}
	
	s_Vptr m_ccInfo;
	
};

class hmAlarmInfo :public newAlarmBase
{
public:
	hmAlarmInfo(NewAlarm_type_t type,s_Vptr hmInfo) :newAlarmBase(type),m_hmInfo(hmInfo){}
	virtual ~hmAlarmInfo(){}
	virtual void addAlarm(void * AlarmInfo){}
	virtual void toJson(AiTools::SDocument &doc){}
	s_Vptr getData(){return m_hmInfo;}
	
	s_Vptr m_hmInfo;
	
};


typedef std::list<AlarmUpRecordInfo> AlarmRecList;

class newEventManage
{
public:
	static newEventManage &instance();
	void addAlarm(subscribe_type_t subsType,NewAlarm_type_t type,std::shared_ptr<newAlarmBase> AlarmInfo);
	std::vector<std::shared_ptr<newAlarmBase>> takeAlarm(const std::string &sid,unsigned int &u32ReadIndex,unsigned int &u32ReadPos,int &ret, int timeoutMilliSecs, bool takeSingleEvent = false);
	void release(const std::string &sid);
	bool subscribe(const std::string &sid,unsigned int &u32ReadIndex,unsigned int &u32ReadPos,std::bitset<SUBS_MAX_NUM> subscribe_type,Subs_Snap_res_t SnapRes,bool IsUnSubscribe = false,unsigned int u32Timeout = 20);
	std::string CreateSid();
    void getResolution(RS_S32 &width,RS_S32& height);
	void CreRecList(const std::string &sid);
	bool GetRecList(const std::string& sid, std::shared_ptr<AlarmRecList>& reclist);
	void ReaderTimeout(const std::string stReaderId);
	unsigned int GetReaderTimedDataIndex(const std::string stReaderId);
	void GetSubscribeType(const std::string &sid,unsigned int &u32ReadIndex, std::bitset<SUBS_MAX_NUM> subscribe_type);
	void WriteAlarmIntoList(ALARM_INFO_S &stAlarmInfo);
	struct newClient_t
	{
		newClient_t(){}
		RsCondLock mReady;
        std::string Id;
        unsigned int AlarmAiCnt;
		std::bitset<SUBS_MAX_NUM> subscribe_type;
		bool Aiflag;
		std::vector<std::shared_ptr<newAlarmBase>> m_NewEvenQueue;

	};

	typedef std::shared_ptr<newClient_t> newSClient_t;          
	pthread_mutex_t ClienListLock;                             


	RS_S32 m_SnapWidth;
	RS_S32 m_SnapHeight;
	std::map<std::string ,newSClient_t> m_ClienList;            
	
	std::vector<std::shared_ptr<newAlarmBase>> m_PubliEventCache;				
	RsMuteLock m_PublicAlarmEventDataLock;									
	unsigned int m_u32ClearTimerId;                                         
	
	std::map<std::string ,std::shared_ptr<AlarmRecList>> m_Reclist;							
	pthread_mutex_t mRecLocker;												
	
	unsigned int m_u32CurWriteIndex;											
	std::map<std::string,std::vector<int>> m_sidMp;                           

	TimedData<std::string> m_ReaderTimedData; 
	std::map<unsigned int, std::string> m_mapReaderTimedDataIndex;  

private:
	newEventManage();
	void ClearPublicAlarmEventDataCache();
	std::map<int, subscribe_type_t> subsMap;
};
#endif
