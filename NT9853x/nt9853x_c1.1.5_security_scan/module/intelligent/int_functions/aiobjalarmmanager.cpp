#include "aiobjalarmmanager.h"

#if defined(_SUPPORT_INT_V3_)
#include "mainthread.h"
#include "bcast_serv.h"
#include "aidbengine.h"
#include "recordmanage.h"
#include "timerpool.h"
#include "httpalarmcache.h"
#include "aidbengine.h"
#include "NewEventAlarm.h"
#include "cmder.h"

#define MAX_OBJECT_COUNT 100
#include "json_network_param.h"
using namespace IpcSysJsonPara;

static SGString fileName(const SnapedObjInfo &obj, const record_time_t &tim)
{
    SGString fName;
    int year = tim.year + 2000;
    int month = tim.month;
    int day = tim.day;
    int hour = tim.hour;
    int minute = tim.minute;
    int sec = tim.second;
    fName.sprintf("%s_%04d_%02d_%02d_%02d%02d%02d.jpg", "CH1", year, month, day, hour, minute, sec);
    return fName;
}

AIObjAlarmManager *AIObjAlarmManager::m_pSelf = NULL;

void AIObjAlarmManager::Init()
{
    if (m_pSelf)
    {
        return;
    }

    m_pSelf = new AIObjAlarmManager;
}

AIObjAlarmManager::AIObjAlarmManager() : TaskQueue(MAX_OBJECT_COUNT + 10)
{
    mCacheCheckTimer = SoftTimer::newTimer(this);
    mCacheCheckTimer->start(60000, std::bind(&AIObjAlarmManager::validateCaches, this));
}

void AIObjAlarmManager::_addObjects(const SGList<SAICamSnapedInfo> &objs)
{
    for (int i = 0; i < objs.size(); i++)
    {
        TaskInfo *pTask = new TaskInfo;
        pTask->Object = objs[i];
        TaskQueue::addTask(pTask);
    }
}

void AIObjAlarmManager::_checkOfflineStates(const SGBitArray &states)
{
    TaskInfo *pTask = new TaskInfo;
    pTask->OfflineStates = states;

    TaskQueue::addTask(pTask);
}

void AIObjAlarmManager::saveObject(const SAISnapCache &oCache)
{
    if (!oCache || !oCache->SInfo)
    {
        return;
    }

    const SAICamSnapedInfo &sInfo = oCache->SInfo;

    if (!sInfo->bDisappear)
    {
        return;
    }

    bool bBody = sInfo->PicType == ACPT_HumanBody || sInfo->PicType == ACPT_PIDHumanBody || sInfo->PicType == ACPT_LCDHumanBody ||
                 sInfo->PicType == ACPT_IntrusionHumanBody || sInfo->PicType == ACPT_RegionEntranceHumanBody ||
                 sInfo->PicType == ACPT_RegionExitingHumanBody || sInfo->PicType == ACPT_MULTITYPE;
    bool bCar = sInfo->PicType == ACPT_Vehicle || sInfo->PicType == ACPT_PIDVehicle || sInfo->PicType == ACPT_LCDVehicle ||
                sInfo->PicType == ACPT_NonVehicle || sInfo->PicType == ACPT_PIDNonVehicle || sInfo->PicType == ACPT_LCDNonVehicle ||
                sInfo->PicType == ACPT_IntrusionVehicle || sInfo->PicType == ACPT_RegionEntranceVehicle ||
                sInfo->PicType == ACPT_RegionExitingVehicle || sInfo->PicType == ACPT_IntrusionNonVehicle ||
                sInfo->PicType == ACPT_RegionEntranceNonVehicle || sInfo->PicType == ACPT_RegionExitingNonVehicle;

    if ((bBody && sInfo->BodyImg.isEmpty()) || (bCar && sInfo->CarImg.isEmpty()))
    {
        return;
    }
	#if !defined(__PLATFORM_NT9856X__)
    AIDBEngine::self()->logObject(oCache);
	#endif
}

int AIObjAlarmManager::processTask(Task *t)
{
    TaskInfo *pTask = static_cast<TaskInfo *>(t);

    if (pTask->OfflineStates.size())
    {
        SGList<SAISnapCache> caches(mObjects.values());

        for (int i = 0; i < caches.size(); i++)
        {
            SAISnapCache &ch = caches[i];

            if (!ch || !ch->SInfo)
            {
                continue;
            }

            SAICamSnapedInfo &obj = ch->SInfo;

            if (pTask->OfflineStates.isSet(obj->Chn))
            {
                mObjects.remove(keyOf(obj));
                obj->bDisappear = true;

                saveObject(ch);
            }
        }
    }

    SAICamSnapedInfo &sInfo = pTask->Object;

    if (!sInfo)
    {
        return true;
    }

    DEBUG("Add object, Id = %d, type = %d", sInfo->Id, sInfo->PicType);

    RS_U64 rfId = keyOf(sInfo);
    int taskCnt = sgMax(taskCount(), mObjects.size());
    SAISnapCache oCache = mObjects.value(rfId, SAISnapCache());

    if (!oCache)
    {
        if (taskCnt > MAX_OBJECT_COUNT)
        {
            validateCaches();
            return true;
        }

        oCache = std::make_shared<AISnapCache>();
        oCache->SInfo = sInfo;

        if (!sInfo->bDisappear)
        {
            mObjects.insert(rfId, oCache);
        }
    }
    else
    {
        oCache->SInfo->bDisappear = sInfo->bDisappear;
        oCache->SInfo->Score = sInfo->Score;

        if (sInfo->bDisappear)
        {
            mObjects.remove(rfId);
        }
    }
    oCache->LastTime = time(NULL);

    SAICamSnapedInfo &sObj = oCache->SInfo;

    if (sInfo->CarImg.size())
    {
        sObj->CarImg = sInfo->CarImg;
    }

    if (sInfo->BodyImg.size())
    {
        sObj->BodyImg = sInfo->BodyImg;
    }

    if (sInfo->BgImg.size())
    {
        sObj->BgImg = sInfo->BgImg;
    }

    sObj->EndTime = sInfo->EndTime;

    saveObject(oCache);
    processAlarm(pTask);

    return true;
}

void AIObjAlarmManager::validateCaches()
{
    RS_U64 curSecs = time(NULL);
    SGList<SAISnapCache> caches(mObjects.values());

    for (int i = 0; i < caches.size(); i++)
    {
        const SAISnapCache &oCh = caches[i];
        RS_U32 elapsedSecs = sgAbs(curSecs - oCh->LastTime);

        if (elapsedSecs < 60)
        {
            continue;
        }

        mObjects.remove(keyOf(oCh->SInfo));
        oCh->SInfo->bDisappear = true;
        saveObject(oCh);

        DEBUG("ObjectId[%d-CH%02d] lost more than %us, force to end it !!!\n", oCh->SInfo->Id, oCh->SInfo->Chn + 1, elapsedSecs);
    }
}

void AIObjAlarmManager::processAlarm(TaskInfo *pTask)
{
    SAICamSnapedInfo &info = pTask->Object;

    if (info->BodyImg.isEmpty() && info->CarImg.isEmpty() && info->BgImg.isEmpty())
    {
        return;
    }

    SnapedObjInfo obj;
    obj.Chn = info->Chn;
    obj.StartTime = AiTools::recTimeToTime_t(info->StartTime);
    obj.EndTime = AiTools::recTimeToTime_t(info->EndTime);
    obj.Id = AIDiskId_t::null;
    obj.SnapId = info->Id;
    obj.Type = info->PicType;
    obj.SnapBgImgWidth = info->BgImgWidth;
    obj.SnapBgImgHeight = info->BgImgHeight;

    if (obj.Type == ACPT_HumanBody ||
        obj.Type == ACPT_PIDHumanBody ||
        obj.Type == ACPT_LCDHumanBody ||
        obj.Type == ACPT_IntrusionHumanBody ||
        obj.Type == ACPT_RegionEntranceHumanBody ||
        obj.Type == ACPT_RegionExitingHumanBody ||
        obj.Type == ACPT_MULTITYPE)
    {
        obj.ObjImg = info->BodyImg;
    }
    else
    {
        obj.ObjImg = info->CarImg;
    }

    obj.BgImg = info->BgImg;
    obj.vImageInfo = info->vImageInfo;
    report(obj);
}

void AIObjAlarmManager::report(const SnapedObjInfo &obj)
{
    SAISnapedObjInfo objInfo = std::make_shared<SnapedObjInfo>(obj);
    std::shared_ptr<newAlarmBase> AlarmInfo = std::make_shared<newAlarmObjInfo>(AIOBJ, objInfo);
    newEventManage::instance().addAlarm(SUBS_AI_PUSH, AIOBJ, AlarmInfo);
    // HttpAlarmCache::addAlarm(obj);
}

#endif
