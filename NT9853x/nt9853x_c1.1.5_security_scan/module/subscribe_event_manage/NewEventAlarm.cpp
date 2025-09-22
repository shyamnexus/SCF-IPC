#include "NewEventAlarm.h"
#include <time.h>
#include "timerpool.h"
#include "json_param_manage.h"
#include <random>

newAlarmBase::newAlarmBase(NewAlarm_type_t type) :m_type(type)
{
}

newAlarmBase::~newAlarmBase()
{
}

NewAlarm_type_t newAlarmBase::getAlarmType()
{
	return m_type;
}

newAlarmEvent::newAlarmEvent(NewAlarm_type_t type,NewEventAlarmInfo EventInfo,SnapManager::Image img) :newAlarmBase(type),m_NewEventInfo(EventInfo),m_img(img)
{
}

newAlarmEvent::newAlarmEvent(NewAlarm_type_t type,NewEventAlarmInfo EventInfo) :newAlarmBase(type),m_NewEventInfo(EventInfo)
{
}

newAlarmEvent::~newAlarmEvent()
{
}

newAlarmFaceInfo::newAlarmFaceInfo(NewAlarm_type_t type,AIAlarmFaceInfo FaceInfo):newAlarmBase(type),m_AIFaceInfo(FaceInfo)
{
}

void newAlarmFaceInfo::toJson(AiTools::SDocument &doc)
{
	rapidjson::Value faceArray(rapidjson::kArrayType);
	AiTools::toJson(*doc, faceArray, *m_AIFaceInfo);
	doc->AddMember("FaceInfo", faceArray, doc->GetAllocator());
	doc->cache(m_AIFaceInfo);
}

newAlarmObjInfo::newAlarmObjInfo(NewAlarm_type_t type,SAISnapedObjInfo ObjInfo):newAlarmBase(type),m_AIobjInfo(ObjInfo)
{

}

void newAlarmObjInfo::toJson(AiTools::SDocument &doc)
{
	rapidjson::Value objArray(rapidjson::kArrayType);
	AiTools::toJson(*doc, objArray, *m_AIobjInfo, false, true);
	doc->AddMember("SnapedObjInfo", objArray, doc->GetAllocator());
	doc->cache(m_AIobjInfo);

}

newAlarmPlateInfo::newAlarmPlateInfo(NewAlarm_type_t type,AIAlarmPlateInfo PlateInfo):newAlarmBase(type),m_AIPlateInfo(PlateInfo)
{

}

void newAlarmPlateInfo::toJson(AiTools::SDocument &doc)
{

	rapidjson::Value plateArray(rapidjson::kArrayType);
	AiTools::toJson(*doc, plateArray, *m_AIPlateInfo);
	doc->AddMember("PlateInfo", plateArray, doc->GetAllocator());
	doc->cache(m_AIPlateInfo);
}

newEventManage &newEventManage::instance()
{
	static newEventManage obj;
	return obj;
}

newEventManage::newEventManage():m_SnapWidth(640),m_SnapHeight(480)
{
	subsMap.clear();
    subsMap[INT_STAT_FD] = SUBS_FD;
   	subsMap[INT_STAT_AD] = SUBS_AD;
   	subsMap[INT_STAT_PD] = SUBS_PD;
	subsMap[INT_STAT_MULTITYPE] = SUBS_MULTITYPE;
   	subsMap[INT_STAT_PID] = SUBS_PID;
   	subsMap[INT_STAT_LCD] = SUBS_LCD;
   	subsMap[INT_STAT_OSC] = SUBS_SOD;
   	subsMap[INT_STAT_CC] = SUBS_CROSSCOUNT;
	subsMap[INT_STAT_CD] = SUBS_CD;
   	subsMap[INT_STAT_QD] = SUBS_QD;
   	subsMap[INT_STAT_LPD] = SUBS_LPD;
   	subsMap[INT_STAT_RSD] = SUBS_RSD;
   	subsMap[INT_STAT_INTRUSION] = SUBS_INSTRUSION;
   	subsMap[INT_STAT_REGIONENTRANCE] = SUBS_REGIONENTRANCE;
   	subsMap[INT_STAT_REGIONEXITING] = SUBS_REGIONEXITING;
	
	m_ReaderTimedData.SetMaxNum(20);
    m_ReaderTimedData.SetTimeoutCb(std::bind(&newEventManage::ReaderTimeout, this, std::placeholders::_1));
	m_u32ClearTimerId = TimerPool::startTimer(1000, std::bind(&newEventManage::ClearPublicAlarmEventDataCache, this));
}

/**
 * @brief   ClearPublicAlarmEventDataCache
 * @description
 
 */
void newEventManage::ClearPublicAlarmEventDataCache()
{
    m_PublicAlarmEventDataLock.lock();

    struct timespec stCurTime {};
    clock_gettime(CLOCK_MONOTONIC, &stCurTime);
    unsigned long long u64CurTime = stCurTime.tv_sec;
    
    for(auto iter = m_PubliEventCache.begin(); iter != m_PubliEventCache.end();)
    {
        if(u64CurTime - (*iter)->m_u64ConstructionTime >= (*iter)->m_u32Timeout)
        {
            iter = m_PubliEventCache.erase(iter);
        }
        else
        {
            iter++;
        }
    }

    m_PublicAlarmEventDataLock.unlock();
}


/**
 * @brief   GetReaderTimedDataIndex
 
 * @description
 
 */
unsigned int newEventManage::GetReaderTimedDataIndex(const std::string stReaderId)
{
    for(auto iter_index = m_mapReaderTimedDataIndex.begin(); iter_index != m_mapReaderTimedDataIndex.end(); iter_index++)
    {
        if(iter_index->second == stReaderId)
        {
            return iter_index->first;
        }
    }

    return 0;
}

/**
 * @brief   ReaderTimeout
 
 * @description
 
 */
void newEventManage::ReaderTimeout(const std::string stReaderId)
{
	pthread_mutex_lock(&ClienListLock);
    unsigned int u32Index = GetReaderTimedDataIndex(stReaderId);
    m_mapReaderTimedDataIndex.erase(u32Index);
	
    auto iter = m_ClienList.find(stReaderId);
	std::string sid = stReaderId.substr(0,stReaderId.find("_"));
	if(m_sidMp.end() != m_sidMp.find(sid)) 
	{
		std::vector<int> &v = m_sidMp[sid];
		int index = atoi(stReaderId.substr(stReaderId.find("_") + 1).c_str());
		auto  it = v.begin() + 1;
		for(;it != v.end();)
		{
			if(*it == index )
			{
				it = v.erase(it);
				CDEBUG(DBG_COLOR_RED, "Subscription reader timeout need remove, index : %d", index);
			}
			else
			{
				it++;
			}
		}
	}
	
    if(iter != m_ClienList.end())
    {
    	newSClient_t cli = iter->second;
		cli->mReady.sendsignal();
        m_ClienList.erase(iter);	
    }
	pthread_mutex_unlock(&ClienListLock);

    CDEBUG(DBG_COLOR_RED, "Subscription reader timeout need remove, strSessionId : %s", stReaderId.c_str());
}

/**
 * @brief   addAlarm
 
 * @description
 
 
 */

void newEventManage::addAlarm(subscribe_type_t subsType,NewAlarm_type_t type,std::shared_ptr<newAlarmBase> AlarmInfo)
{
	 
    struct timespec stTimeSpec {};
    clock_gettime(CLOCK_MONOTONIC, &stTimeSpec);
    AlarmInfo->m_u64ConstructionTime = (unsigned long long)stTimeSpec.tv_sec;
	AlarmInfo->m_u32IndexId = m_u32CurWriteIndex++;
	switch(type)
	{
		case ALARMEVENT:
		{
			m_PublicAlarmEventDataLock.lock();
			std::shared_ptr<newAlarmEvent> newAlarmEventInfo =  std::dynamic_pointer_cast<newAlarmEvent>(AlarmInfo);
			ALARM_INFO_S tmpAlarmInfo = *(newAlarmEventInfo->getEventInfo());
			
			if(tmpAlarmInfo.AlarmType == HDDSTATUS_ALARM_E || tmpAlarmInfo.AlarmType == RECORDSTATUS_ALARM_E )
			{
				m_PubliEventCache.push_back(AlarmInfo);
			}
			m_PublicAlarmEventDataLock.unlock();
			
			pthread_mutex_lock(&ClienListLock);
			for(auto it = m_ClienList.begin();it != m_ClienList.end(); it++)
			{
				newSClient_t cli = (it->second);
				if(!(cli->subscribe_type[SUBS_ALL]) && !(cli->subscribe_type[subsType]) && !(cli->subscribe_type[SUBS_EVENT_ALL])) 
					continue;
				cli->mReady.lock();
				cli->m_NewEvenQueue.push_back(AlarmInfo);
				
				if(cli->m_NewEvenQueue.size() >= MAX_ALARMEVENT_SUBSCRIPTION_NUM)
				{
					struct timespec stCurTime {};
				    clock_gettime(CLOCK_MONOTONIC, &stCurTime);
				    unsigned long long u64CurTime = stCurTime.tv_sec;
					for(auto iter = cli->m_NewEvenQueue.begin(); iter != cli->m_NewEvenQueue.end();)
				    {
				        if(u64CurTime - (*iter)->m_u64ConstructionTime >= (*iter)->m_u32Timeout)
				        {
				            iter = cli->m_NewEvenQueue.erase(iter);
				        }
				        else
				        {
				            iter++;
				        }
				    }
				}
				cli->mReady.unlock();
				cli->mReady.sendsignal();
			}
			pthread_mutex_unlock(&ClienListLock);
		}
		break;
		case AIFACE:
		case AIOBJ:
		case AIPLATE:
		{
			pthread_mutex_lock(&ClienListLock);
			for(auto it = m_ClienList.begin();it != m_ClienList.end(); it++)
			{
				newSClient_t cli = (it->second);
				if((cli->subscribe_type[SUBS_ALL])|| (cli->subscribe_type[SUBS_AI_PUSH]))
				{
					cli->mReady.lock();
					AlarmInfo->m_u32Timeout = 10;
					cli->m_NewEvenQueue.push_back(AlarmInfo);

					
					int sum = 0;
					auto firstIt = cli->m_NewEvenQueue.begin();
					for(auto aiIt =cli->m_NewEvenQueue.begin();aiIt != cli->m_NewEvenQueue.end();aiIt++)
					{
						if((*aiIt)->getAlarmType() == AIFACE || (*aiIt)->getAlarmType() == AIOBJ || (*aiIt)->getAlarmType() == AIPLATE)
						{
							if(sum == 0)
								firstIt = aiIt;
							sum++;
						}
					}
					#if 0
					struct timespec stCurTime {};
					clock_gettime(CLOCK_MONOTONIC, &stCurTime);
					unsigned long long u64CurTime = stCurTime.tv_sec;
					for(auto iter = cli->m_NewEvenQueue.begin(); iter != cli->m_NewEvenQueue.end();)
					{
						if(u64CurTime - (*iter)->m_u64ConstructionTime >= (*iter)->m_u32Timeout)
						{
							iter = cli->m_NewEvenQueue.erase(iter);
						}
						else
						{
							iter++;
						}
					}
					#endif
					if(sum >= 10)
						cli->m_NewEvenQueue.erase(firstIt);
						
					cli->mReady.unlock();
					cli->mReady.sendsignal();
				}
			}
			pthread_mutex_unlock(&ClienListLock);
		}
		break;

		case CCALARM:
		{
			pthread_mutex_lock(&ClienListLock);
			for(auto it = m_ClienList.begin();it != m_ClienList.end(); it++)
			{
				newSClient_t cli = it->second;
				if((cli->subscribe_type[SUBS_ALL])|| (cli->subscribe_type[SUBS_CC]))
				{
					cli->mReady.lock();
					AlarmInfo->m_u32Timeout = 10;
					cli->m_NewEvenQueue.push_back(AlarmInfo);

					
					if(cli->m_NewEvenQueue.size() >= MAX_ALARMEVENT_SUBSCRIPTION_NUM)
					{
						struct timespec stCurTime {};
					    clock_gettime(CLOCK_MONOTONIC, &stCurTime);
					    unsigned long long u64CurTime = stCurTime.tv_sec;
						for(auto iter = cli->m_NewEvenQueue.begin(); iter != cli->m_NewEvenQueue.end();)
					    {
					        if(u64CurTime - (*iter)->m_u64ConstructionTime >= (*iter)->m_u32Timeout)
					        {
					            iter = cli->m_NewEvenQueue.erase(iter);
					        }
					        else
					        {
					            iter++;
					        }
					    }
					}
					cli->mReady.unlock();
					cli->mReady.sendsignal();
				}
			}
			pthread_mutex_unlock(&ClienListLock);
			
		}
		break;
		case HMALARM:
		{
			pthread_mutex_lock(&ClienListLock);
			for(auto it = m_ClienList.begin();it != m_ClienList.end(); it++)
			{
				newSClient_t cli = it->second;
				if((cli->subscribe_type[SUBS_ALL])|| (cli->subscribe_type[SUBS_HM]))
				{
					cli->mReady.lock();
					AlarmInfo->m_u32Timeout = 10;
					cli->m_NewEvenQueue.push_back(AlarmInfo);

					
					if(cli->m_NewEvenQueue.size() >= MAX_ALARMEVENT_SUBSCRIPTION_NUM)
					{
						struct timespec stCurTime {};
					    clock_gettime(CLOCK_MONOTONIC, &stCurTime);
					    unsigned long long u64CurTime = stCurTime.tv_sec;
						for(auto iter = cli->m_NewEvenQueue.begin(); iter != cli->m_NewEvenQueue.end();)
					    {
					        if(u64CurTime - (*iter)->m_u64ConstructionTime >= (*iter)->m_u32Timeout)
					        {
					            iter = cli->m_NewEvenQueue.erase(iter);
					        }
					        else
					        {
					            iter++;
					        }
					    }
					}
					cli->mReady.unlock();
					cli->mReady.sendsignal();
				}
			}
			pthread_mutex_unlock(&ClienListLock);
		}
		break;
		case PTZINFO:
		{
			pthread_mutex_lock(&ClienListLock);
			for(auto it = m_ClienList.begin();it != m_ClienList.end(); it++)
			{
				newSClient_t cli = (it->second);
				if(!(cli->subscribe_type[subsType])) 
					continue;
				cli->mReady.lock();
				cli->m_NewEvenQueue.push_back(AlarmInfo);
				
				if(cli->m_NewEvenQueue.size() >= MAX_ALARMEVENT_SUBSCRIPTION_NUM)
				{
					struct timespec stCurTime {};
				    clock_gettime(CLOCK_MONOTONIC, &stCurTime);
				    unsigned long long u64CurTime = stCurTime.tv_sec;
					for(auto iter = cli->m_NewEvenQueue.begin(); iter != cli->m_NewEvenQueue.end();)
				    {
				        if(u64CurTime - (*iter)->m_u64ConstructionTime >= (*iter)->m_u32Timeout)
				        {
				            iter = cli->m_NewEvenQueue.erase(iter);
				        }
				        else
				        {
				            iter++;
				        }
				    }
				}
				cli->mReady.unlock();
				cli->mReady.sendsignal();
			}
			pthread_mutex_unlock(&ClienListLock);
		}
		break;
	}
}

/*
 @return     
*/
std::vector<std::shared_ptr<newAlarmBase>> newEventManage::takeAlarm(const std::string &sid,unsigned int &u32ReadIndex,unsigned int &u32ReadPos,int &ret, int timeoutMilliSecs, bool takeSingleEvent)
{
	std::vector<std::shared_ptr<newAlarmBase>> eventV;

	pthread_mutex_lock(&ClienListLock);
	if(m_sidMp.end() == m_sidMp.find(sid)) 
	{
		ret = -1;
		pthread_mutex_unlock(&ClienListLock);
		CDEBUG(DBG_COLOR_RED, "sid %s no subscri",sid.c_str());
		return eventV;
	}

	std::string key = sid + "_" +std::to_string(u32ReadIndex);
	if(m_ClienList.find(key) == m_ClienList.end())
	{
		pthread_mutex_unlock(&ClienListLock);
		ret = -1;
		CDEBUG(DBG_COLOR_RED, "sid %s no subscri",key.c_str());
		return eventV;
	}

	int waitret = 0;
	newSClient_t cli = m_ClienList[key];
	
    unsigned int u32Index = GetReaderTimedDataIndex(key);
    m_ReaderTimedData.ResetDataTimer(u32Index);
	pthread_mutex_unlock(&ClienListLock);
	cli->mReady.lock();
	
	do{
	    if (cli->m_NewEvenQueue.empty())
	    {
	    	if(0 == timeoutMilliSecs)
	    	{
	    		ret = 0;
				cli->mReady.unlock();
				return eventV;
	    	}
			else
			{
		    	waitret = cli->mReady.timeWait(timeoutMilliSecs * 1000000ULL); 
		        if ( ETIMEDOUT == waitret)
		        {
					m_ReaderTimedData.ResetDataTimer(u32Index);
		        }
				else if ( 0 == waitret)
		        {
		        	break;
				}
				else
				{
					CDEBUG(DBG_COLOR_RED, "timeWait error waitret:%d ",waitret);
					ret = 0;
					cli->mReady.unlock();
					return eventV;
				}
			}
	    }

		if (cli->m_NewEvenQueue.empty()) 
		{
			ret = 0;
			cli->mReady.unlock();
			return eventV;
		}

		 
		
	    bool bNewLapEv = false;
	    if(cli->m_NewEvenQueue.size() >=2)
	    {
	        bNewLapEv = (cli->m_NewEvenQueue.front()->m_u32IndexId < cli->m_NewEvenQueue.back()->m_u32IndexId) ? false : true;
	    }
		
		for(auto eviter = cli->m_NewEvenQueue.begin();eviter !=cli->m_NewEvenQueue.end();)
		{
			unsigned int u32CurIndexId = (*eviter)->m_u32IndexId;
			if((u32CurIndexId < u32ReadPos) || ((u32CurIndexId > u32ReadPos) && bNewLapEv))
	        {
	             
	            
	            
				eviter = cli->m_NewEvenQueue.erase(eviter);
	        }
			else
			{
				eviter++;
			}
		}
	}while(cli->m_NewEvenQueue.empty());

	
    bool bNewLap = false;
    if(cli->m_NewEvenQueue.size() >=2)
    {
        bNewLap = (cli->m_NewEvenQueue.front()->m_u32IndexId < cli->m_NewEvenQueue.back()->m_u32IndexId) ? false : true;
    }
	
	
	bool aiFlag =false; 
    unsigned int u32LastIndexId = u32ReadPos;
	for(auto iter = cli->m_NewEvenQueue.begin();iter !=cli->m_NewEvenQueue.end();)
	{
		unsigned int u32CurIndexId = (*iter)->m_u32IndexId;
		u32LastIndexId = u32CurIndexId;   
		if((u32CurIndexId < u32ReadPos) || ((u32CurIndexId > u32ReadPos) && bNewLap))
        {
             
            
            
			iter = cli->m_NewEvenQueue.erase(iter);
			continue;
        }
		else
        {
            
            if(u32CurIndexId >= u32ReadPos)
            {
                eventV.push_back(*iter);
				if(takeSingleEvent)
				{
					break;
				}
            }

        }

		
        
        if(u32CurIndexId == u32ReadPos)
        {
            bNewLap = false;
        }
		aiFlag = ((*iter)->getAlarmType() == ALARMEVENT || (*iter)->getAlarmType() == PTZINFO)?false:true;
		if(aiFlag)
			break;
		
		iter++;
	}
	cli->mReady.unlock();
	
    u32ReadPos = u32LastIndexId + 1;
	ret = 0;
	return eventV;
}

void newEventManage::getResolution(RS_S32 &width,RS_S32& height)
{
	width = m_SnapWidth;
	height = m_SnapHeight;
}

void newEventManage::release(const std::string &sid)
{
	pthread_mutex_lock(&ClienListLock);
	if(m_sidMp.end() != m_sidMp.find(sid)) 
	{
		for(int i = 1;i<m_sidMp[sid].size();i++)
		{
			std::string key = sid + "_" + std::to_string(m_sidMp[sid].at(i));
			if(m_ClienList.end()!=m_ClienList.find(key))
			{	
				newSClient_t cli = m_ClienList[key];
				cli->mReady.lock();
				unsigned int u32Index = GetReaderTimedDataIndex(key);
		        m_ReaderTimedData.RemoveData(u32Index);
		        m_mapReaderTimedDataIndex.erase(u32Index);
				cli->mReady.unlock();
				cli->mReady.sendsignal();  
				m_ClienList.erase(key);
				CDEBUG(DBG_COLOR_RED, "Subscription reader timeout need remove, strSessionId : %s", key.c_str());
			}
		}
		m_sidMp.erase(sid);
	}
	
	pthread_mutex_unlock(&ClienListLock);

	pthread_mutex_lock(&mRecLocker);
	if(m_Reclist.end()!=m_Reclist.find(sid))
	{
		m_Reclist.erase(sid);
	}
	pthread_mutex_unlock(&mRecLocker);
}

/*
 @param u32Timeout   ，                
 
*/

bool newEventManage::subscribe(const std::string &sid,unsigned int &u32ReadIndex,unsigned int &u32ReadPos,std::bitset<SUBS_MAX_NUM> subscribe_type,Subs_Snap_res_t SnapRes,bool IsUnSubscribe,unsigned int u32Timeout)
{
	std::string key;
	newSClient_t cli;
	pthread_mutex_lock(&ClienListLock);
	if(u32ReadIndex == 0) 
	{
		if(m_sidMp.end() == m_sidMp.find(sid)) 
		{
			m_sidMp[sid].push_back(1); 
			u32ReadIndex = m_sidMp[sid][0];
			CDEBUG(DBG_COLOR_RED, "u32ReadIndex = %d",u32ReadIndex);
			m_sidMp[sid].push_back(u32ReadIndex);
		}
		else 
		{
			m_sidMp[sid][0]++;
			u32ReadIndex =m_sidMp[sid][0];
			CDEBUG(DBG_COLOR_RED, "u32ReadIndex = %d",u32ReadIndex);
			m_sidMp[sid].push_back(u32ReadIndex);
			for(int i = 0;i<m_sidMp[sid].size();i++)
			{
				CDEBUG(DBG_COLOR_RED,"sid:%s_%d",sid.c_str(),m_sidMp[sid][i]);
			}
		}
		
	}
	else
	{
		key = sid + "_" + std::to_string(u32ReadIndex);
		if(m_ClienList.end() == m_ClienList.find(key))
		{
			pthread_mutex_unlock(&ClienListLock);
			return false;
		}
	}

	key = sid + "_" + std::to_string(u32ReadIndex);
	
	if(m_ClienList.end() == m_ClienList.find(key))
	{
		cli = std::make_shared<newEventManage::newClient_t>();
		cli->Id = sid;
		m_ClienList[key] = cli;
		if(subscribe_type[SUBS_OTHERS] || subscribe_type[SUBS_EVENT_ALL] || subscribe_type[SUBS_ALL])
		{
			cli->m_NewEvenQueue = m_PubliEventCache;

		}

		
    	
		if(cli->m_NewEvenQueue.empty())
		{
			u32ReadPos = m_u32CurWriteIndex;
		}
		else
		{
			u32ReadPos = cli->m_NewEvenQueue.front()->m_u32IndexId;
		}

		
        unsigned int u32ReaderIndex = m_ReaderTimedData.AddData(key, u32Timeout);
		m_mapReaderTimedDataIndex[u32ReaderIndex] = key;
	}
	else
	{
		cli = m_ClienList[key];
	}
	pthread_mutex_unlock(&ClienListLock);

	if(subscribe_type[SUBS_INT_MANAGE] == 1 || subscribe_type[SUBS_EVENT_ALL] || subscribe_type[SUBS_ALL]) 
	{
		subscribe_type[SUBS_FD] = 1;
		subscribe_type[SUBS_AD] = 1;
		subscribe_type[SUBS_PD] = 1;
		subscribe_type[SUBS_MULTITYPE] = 1;
		subscribe_type[SUBS_PID] = 1;
		subscribe_type[SUBS_LCD] = 1;
		subscribe_type[SUBS_SOD] = 1;
		subscribe_type[SUBS_CROSSCOUNT] = 1;
		subscribe_type[SUBS_CD] = 1;
		subscribe_type[SUBS_QD] = 1;
		subscribe_type[SUBS_LPD] = 1;
		subscribe_type[SUBS_RSD] = 1;
		subscribe_type[SUBS_MOTION_PIR] = 1;
		subscribe_type[SUBS_VIDEO_HIDE] = 1;
		subscribe_type[SUBS_INSTRUSION] = 1;
		subscribe_type[SUBS_REGIONENTRANCE] = 1;
		subscribe_type[SUBS_REGIONEXITING] = 1;
		subscribe_type[SUBS_CC] = 1;
		subscribe_type[SUBS_HM] = 1;
	}
	
	if(!IsUnSubscribe)
	{
		cli->subscribe_type = subscribe_type;
	}
	else 
	{
		for(int i = 0;i<cli->subscribe_type.size();i++)
		{
			if(cli->subscribe_type[i] == subscribe_type[i])
			{
				cli->subscribe_type[i] = 0;
			}
		}

		cli->mReady.lock();
		for(auto iter = cli->m_NewEvenQueue.begin(); iter != cli->m_NewEvenQueue.end();)
	    {
	        iter = cli->m_NewEvenQueue.erase(iter);
	    }
		cli->mReady.unlock();
		cli->mReady.sendsignal();
	}

	
	switch(SnapRes)
	{
		case SNAP_VGA:
		{
			m_SnapHeight = 480;
			m_SnapWidth = 640;
		}
			break;
		case SNAP_720P:
		{
			m_SnapHeight = 720;
			m_SnapWidth = 1280;
		}
			break;		
	}
	return true;
}
static int seesionid = 1;
std::string newEventManage::CreateSid()
{
	std::string dest = std::to_string(seesionid);
	seesionid++;
	return dest;
}

void newEventManage::CreRecList(const std::string &sid)
{
	pthread_mutex_lock(&mRecLocker);
	if(m_Reclist.end()==m_Reclist.find(sid))
	{
		m_Reclist[sid] = std::make_shared<AlarmRecList>();
	}
	
	pthread_mutex_unlock(&mRecLocker);
}

bool newEventManage::GetRecList(const std::string& sid, std::shared_ptr<AlarmRecList>& reclist)
{
	pthread_mutex_lock(&mRecLocker);
	if(m_Reclist.end()!=m_Reclist.find(sid))
	{
		reclist = m_Reclist[sid];
	}
	else
	{
		pthread_mutex_unlock(&mRecLocker);
		return false;
	}
	
	pthread_mutex_unlock(&mRecLocker);
	return true;
}
void newEventManage::GetSubscribeType(const std::string &sid,unsigned int &u32ReadIndex, std::bitset<SUBS_MAX_NUM> subscribe_type)
{
	pthread_mutex_lock(&ClienListLock);
	std::string key = sid + std::to_string(u32ReadIndex);
	if(m_ClienList.end()!=m_ClienList.find(key))
	{
		subscribe_type = m_ClienList[key]->subscribe_type;
	}
	pthread_mutex_unlock(&ClienListLock);
}

void newEventManage::WriteAlarmIntoList(ALARM_INFO_S &stAlarmInfo)
{
	const IpcSysJsonPara::NtpParam_t *pstNtpParam = NULL;
	GetStructPtrM(pstNtpParam, IpcSysJsonPara::NtpParam_t, IpcSysJsonPara::TYPE_SYSTEM_NTP);
	stAlarmInfo.AlarmTimeZone = (TimeZone_E)pstNtpParam->TimeZone;
	subscribe_type_t subsType = SUBS_MAX;
	if (MOTION_ALARM_E == stAlarmInfo.AlarmType)
	{
		subsType = SUBS_MOTION;
	}
	else if (IO_ALARM_E == stAlarmInfo.AlarmType)
	{
		subsType = SUBS_IO;
	}
	else if (MOTION_PIR_ALARM_E == stAlarmInfo.AlarmType)
	{
		subsType = SUBS_MOTION_PIR;
	}
	else if (VIDEO_HIDE_ALARM_E == stAlarmInfo.AlarmType)
	{
		subsType = SUBS_VIDEO_HIDE;
	}
	else if (SOUND_DETECTION_E == stAlarmInfo.AlarmType)
	{
		subsType = SUBS_SOUND_DETECTION;
	}
	else if (REPORT_MOTION == stAlarmInfo.AlarmType)
	{
		subsType = SUBS_REPORTMOTION;
	}
	else if (HDDSTATUS_REGULAR_ALARM_E == stAlarmInfo.AlarmType)
	{
		subsType = SUBS_HDDSTATUS_REGULAR;
	}
	else if (FACE_GROUP_ALARM_REPORT_E == stAlarmInfo.AlarmType)
	{
		subsType = SUBS_FACEGROUP_REPORT;
	}
	else if (PLATE_GROUP_ALARM_REPORT_E == stAlarmInfo.AlarmType)
	{
		subsType = SUBS_PLATEGROUP_REPORT;
	}
	else if (INT_MANAGE_ALARM_E == stAlarmInfo.AlarmType)
	{
		if (stAlarmInfo.GeneralAlarm.u32SmartType != 0)
		{
			for (unsigned int j = 0; j < 32; ++j)
			{
				if (CHK_BIT_UNINT(&stAlarmInfo.GeneralAlarm.u32SmartType, j))
				{
					subsType = subsMap[j];
				}
			}
		}
	}
	else
	{
		subsType = SUBS_OTHERS;
	}

	if(SUBS_MAX == subsType)
	{
		DEBUG("No substype found!!!");
		return;
	}

	
	if (((MOTION_ALARM_E == stAlarmInfo.AlarmType) || (IO_ALARM_E == stAlarmInfo.AlarmType) || (MOTION_PIR_ALARM_E == stAlarmInfo.AlarmType) ||
		 (VIDEO_HIDE_ALARM_E == stAlarmInfo.AlarmType) || (SOUND_DETECTION_E == stAlarmInfo.AlarmType) ||
		 (INT_MANAGE_ALARM_E == stAlarmInfo.AlarmType) || (REPORT_MOTION == stAlarmInfo.AlarmType)) &&
		stAlarmInfo.GeneralAlarm.s32Status == ALARM_START)
	{
		RS_S32 imgWidth = 0;
		RS_S32 imgHeight = 0;
		newEventManage::instance().getResolution(imgWidth, imgHeight);

        SnapManager::Image img;
        if (!SnapManager::GetImage(img, stAlarmInfo.GeneralAlarm.s32Channel, imgWidth, imgHeight))
        {
            DEBUG("get ch%d image failed, retry one time...", (stAlarmInfo.GeneralAlarm.s32Channel + 1));
        }
        std::shared_ptr<newAlarmBase> AlarmInfo = std::make_shared<newAlarmEvent>(ALARMEVENT, std::make_shared<ALARM_INFO_S>(stAlarmInfo), img);
		AlarmInfo->m_u32Timeout = 13;
		newEventManage::instance().addAlarm(subsType, ALARMEVENT, AlarmInfo);
	}
	else
	{
		std::shared_ptr<newAlarmBase> AlarmInfo = std::make_shared<newAlarmEvent>(ALARMEVENT, std::make_shared<ALARM_INFO_S>(stAlarmInfo));
		if ((stAlarmInfo.AlarmType == RECORDSTATUS_ALARM_E) && (stAlarmInfo.RecordStatusAlarm.RecordAlarmType == 0))
		{
			
			AlarmInfo->m_u32Timeout = 63;
		}
		else
		{
			AlarmInfo->m_u32Timeout = 13;
		}
		this->addAlarm(subsType, ALARMEVENT, AlarmInfo);
	}
}


