#ifndef HTTPALARMCACHE_H
#define HTTPALARMCACHE_H

#include <stdint.h>
#include <string>
#include <hl/mutex.h>
#include <hl/json.h>
#include "sgvector.h"
#include "aitools.h"
#include "sgmap.h"
#include "rslock.h"

enum HttpAlarmType_e {
    HALT_Invalid,
    HALT_SnapedFaceInfo,
    HALT_SnapedObjInfo,
    HALT_SnapedPlateInfo,
    HALT_Count
};

class HttpAlarmCache
{
public:    
    static bool takeAlarm(const std::string &uuid, AiTools::SDocument &doc, int timeoutMilliSecs = 5000)
    { return _self()._takeAlarm(uuid, doc, timeoutMilliSecs); }

    static void addAlarm(const AlarmFaceInfo &fc)
    { _self()._addFaceAlarm(fc); }

    static void addAlarm(const SnapedObjInfo &obj)
    { _self()._addObjAlarm(obj); }

    static void addAlarm(const AlarmPlateInfo &pl)
    { _self()._addPlateAlarm(pl); }

    static void release(const std::string &uuid)
    { _self()._release(uuid); }

private:
    struct Cache_t {
        AIAlarmFaceInfo Face;
        AIAlarmPlateInfo Plate;
        SAISnapedObjInfo Object;
        int Type;
    };

    struct Client_t {
        Client_t() : AlarmCnt(HALT_Count, 0) { }

        SGList<Cache_t> Caches;
        RsCondLock mReady;
        std::string Id;
        std::vector<uint> AlarmCnt;
    };

    typedef std::shared_ptr<Client_t> SClient_t;

    static HttpAlarmCache &_self();
    HttpAlarmCache();

    void _release(const std::string &uuid);
    bool _takeAlarm(const std::string &uuid, AiTools::SDocument &doc, int timeoutMilliSecs);
    void _addAlarm(const Cache_t &sc);
    void _addFaceAlarm(const AlarmFaceInfo &fc);
    void _addObjAlarm(const SnapedObjInfo &obj);
    void _addPlateAlarm(const AlarmPlateInfo &pl);

    SGMap<std::string, SClient_t> mAlarmCaches;
    pthread_mutex_t mDataLocker;
    std::vector<uint> mMaxAlarmCnt;
};
#endif

//#endif // HTTPALARMCACHE_H

