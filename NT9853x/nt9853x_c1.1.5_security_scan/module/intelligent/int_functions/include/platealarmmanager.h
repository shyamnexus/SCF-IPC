#ifndef PLATEALARMMANAGER_H
#define PLATEALARMMANAGER_H

#include <sgvector.h>
#include <sglist.h>
#include <sgmap.h>
#include <sgbitarray.h>
#include <sgstringlist.h>
#include "taskqueue.h"
#include "aitools.h"
#include "softtimer.h"

class PlateAlarmManager : public TaskQueue
{
public:
    static void init();
    static PlateAlarmManager *self() { return m_pSelf; }

    static void AddPlates(const SGList<SAICamSnapedInfo> &plates)
    {
        if (m_pSelf)
            m_pSelf->_addPlates(plates);
    }

    static void AddPlate(const SAICamSnapedInfo &plate)
    {
        if (m_pSelf)
            m_pSelf->_addPlate(plate);
    }

    static void reloadGroupInfo();

private:
    PlateAlarmManager();

    struct AIAlarmGroup
    {
    	AIAlarmGroup(){}
		
        SGStringList Plates;
        SharedDLGroup GrpCfg;
        SGByteArray cId;   
        SGString Id;       
        int EditDistance;  
    };

    struct TaskInfo : public Task
    {
        TaskInfo() : bWithAlarmGrp(false) {}

        bool bWithAlarmGrp;
        SAICamSnapedInfo Plate;
        AIAlarmGroup alarmGrp;
    };

    void loadGroupInfo();
    void _addPlates(const SGList<SAICamSnapedInfo> &plate);
    void _addPlate(const SAICamSnapedInfo &plate);
    void savePlate(const SAISnapCache &cache);
    void validateCaches();
    inline RS_U64 keyOf(const SAICamSnapedInfo &info) const
    {
        return (RS_U64(info->Chn) << 32) | info->Id;
    }

    void processPlateReport(const SAICamSnapedInfo &info, const AIAlarmGroup &grpInfo);
    void processPlateReport(const SAICamSnapedInfo &info);
    void processLPRAlarm(const SAICamSnapedInfo &TaskPlateInfo, const AIAlarmGroup &TaskGrpInfo);
    int processTask(Task *t);
    void taskDroped(Task *t);
    void sendEmail(const AlarmPlateInfo &plt, const SharedDLGroup &grpCfg, const record_time_t &tim);
	void push(const AlarmPlateInfo &plt, const SharedDLGroup &grpCfg, const record_time_t &tim);
    const char *threadName() const { return "PlateAlarmManager"; }
	bool alreadyMatched(const SGByteArray &plateId);
	
    pthread_rwlock_t mDataLocker;
    SGVector<AIAlarmGroup *> mGroups;
    SGMap<RS_U64, SAISnapCache> mPlates;
	SGMap<SGByteArray, RS_U64> mMatchedPlates;
    std::vector<int> mCmpCache;
    SharedTimer mCacheCheckTimer;
    bool m_bReloadLater;

    static PlateAlarmManager *m_pSelf;
};

#endif // PLATEALARMMANAGER_H
