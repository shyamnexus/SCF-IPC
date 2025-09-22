#include "httpalarmcache.h"
#include "NewEventAlarm.h"

HttpAlarmCache &HttpAlarmCache::_self()
{
    static HttpAlarmCache ac;
    return ac;
}

HttpAlarmCache::HttpAlarmCache()
    : mDataLocker(PTHREAD_MUTEX_INITIALIZER), mMaxAlarmCnt(HALT_Count, 10)
{
    mMaxAlarmCnt[HALT_SnapedFaceInfo] = 10;
    mMaxAlarmCnt[HALT_SnapedObjInfo] = 10;
    mMaxAlarmCnt[HALT_SnapedPlateInfo] = 10;
}

void HttpAlarmCache::_addFaceAlarm(const AlarmFaceInfo &fc)
{
    Cache_t sc;
    sc.Face = std::make_shared<AlarmFaceInfo>(fc);
    sc.Type = HALT_SnapedFaceInfo;
    _addAlarm(sc);
}

void HttpAlarmCache::_addObjAlarm(const SnapedObjInfo &obj)
{
    Cache_t sc;
    sc.Object = std::make_shared<SnapedObjInfo>(obj);
    sc.Type = HALT_SnapedObjInfo;
    _addAlarm(sc);
}

void HttpAlarmCache::_addPlateAlarm(const AlarmPlateInfo &pl)
{
    Cache_t sc;
    sc.Plate = std::make_shared<AlarmPlateInfo>(pl);
    sc.Type = HALT_SnapedPlateInfo;
    _addAlarm(sc);
}

void HttpAlarmCache::_addAlarm(const Cache_t &sc)
{
    pthread_mutex_lock(&mDataLocker);

    SGList<std::string> uuids(mAlarmCaches.keys());
    int type = sc.Type;

    for (int i = 0; i < uuids.size(); i++)
    {
        SClient_t &cli = mAlarmCaches[uuids[i]];

        if (!cli)
        {
            continue;
        }

        cli->mReady.lock();

        bool bEmpty = cli->Caches.isEmpty();
        cli->Caches.append(sc);
        cli->AlarmCnt[type]++;

         
        if (cli->AlarmCnt[type] > mMaxAlarmCnt[type])
        {
            SGList<Cache_t> &caches = cli->Caches;

             
            for (int ci = 0; ci < caches.size(); ci++)
            {
                if (caches[ci].Type != type)
                {
                    continue;
                }

                caches.removeAt(ci);
                cli->AlarmCnt[type]--;

                if (cli->AlarmCnt[type] <= mMaxAlarmCnt[type])
                {
                    break;
                }
            }
        }

        if (bEmpty)
        {
            cli->mReady.sendsignal();
        }

        cli->mReady.unlock();
    }

    pthread_mutex_unlock(&mDataLocker);
}

void HttpAlarmCache::_release(const std::string &uuid)
{
    pthread_mutex_lock(&mDataLocker);
    mAlarmCaches.remove(uuid);
    pthread_mutex_unlock(&mDataLocker);
}

bool HttpAlarmCache::_takeAlarm(const std::string &uuid, AiTools::SDocument &doc, int timeoutMilliSecs)
{
    static unsigned int u32ReadIndex = 0, u32ReadPos = 0;
    std::string key = uuid + std::to_string(u32ReadIndex);
    bool bReady = false;
    pthread_mutex_lock(&newEventManage::instance().ClienListLock);
    newEventManage::newSClient_t &cli = newEventManage::instance().m_ClienList[key];
    pthread_mutex_unlock(&newEventManage::instance().ClienListLock);
    std::vector<std::shared_ptr<newAlarmBase>> eventV;
    if (!cli)
    {
        cli = std::make_shared<newEventManage::newClient_t>();
        cli->Id = uuid;
        std::bitset<SUBS_MAX_NUM> subscribe_type;
        subscribe_type[SUBS_AI_PUSH] = 1;
        newEventManage::instance().subscribe(uuid, u32ReadIndex, u32ReadPos, subscribe_type, NO_SNAP);
    }
    cli->mReady.lock();
    if (cli->m_NewEvenQueue.empty())
    {
        if (cli->mReady.timeWait(timeoutMilliSecs * 1000000ULL) != 0)
        {
            cli->mReady.unlock();
        }
    }
    if (!cli->m_NewEvenQueue.empty())
    {
        std::shared_ptr<newAlarmBase> AiAlarmInfo = cli->m_NewEvenQueue[0];
        cli->m_NewEvenQueue.erase(cli->m_NewEvenQueue.begin());
        AiAlarmInfo->toJson(doc);
        bReady = true;
    }
    cli->mReady.unlock();
    return bReady;
}
