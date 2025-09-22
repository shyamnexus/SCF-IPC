#ifndef AIOBJALARMMANAGER_H
#define AIOBJALARMMANAGER_H

#ifdef _SUPPORT_INT_V3_

#include "taskqueue.h"
#include "aitools.h"
#include "softtimer.h"
#include "sgmap.h"
#include "rs_securec.h"

class AIObjAlarmManager : public TaskQueue
{
public:
    static void Init();

    static void AddObjects(const SGList<SAICamSnapedInfo> &objs)
    { if (m_pSelf) m_pSelf->_addObjects(objs); }

    static void CheckOfflineStates(const SGBitArray &states)
    { if (m_pSelf) m_pSelf->_checkOfflineStates(states); }


private:
    AIObjAlarmManager();

    struct TaskInfo : public Task {
        SAICamSnapedInfo Object;
        SGBitArray OfflineStates;
    };

    void processAlarm(TaskInfo *pTask);
    void report(const SnapedObjInfo &obj);
    void _addObjects(const SGList<SAICamSnapedInfo> &objs);
    void _checkOfflineStates(const SGBitArray &states);
    void saveObject(const SAISnapCache &oCache);
    void validateCaches();
    inline RS_U64 keyOf(const SAICamSnapedInfo &info) const
    { return (RS_U64(info->PicType) << 40) | (RS_U64(info->Chn) << 32) | info->Id; }

    int processTask(Task *t);
    const char *threadName() const { return "AIObjAlarmManager"; }

    SGMap<RS_U64, SAISnapCache> mObjects;
    SharedTimer mCacheCheckTimer;

    static AIObjAlarmManager *m_pSelf;
};
#endif
#endif // AIOBJALARMMANAGER_H

