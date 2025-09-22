#include "platealarmmanager.h"

#ifdef _SUPPORT_INT_V3_
#include "aidbengine.h"
#include "sgdatetime.h"
#include "alarmio.h"
#ifdef _SUPPORT_CLOUDSTORAGE_
#include "cloudcontroller.h"
#include "cloudpro.h"
#endif
#ifdef _SUPPORT_FTP_
#include "ftpuploader.h"
#endif
#include "NewEventAlarm.h"
#include "intelligent.h"
#include "json_param_manage.h"
#ifdef _SUPPORT_EMAIL_
#include "emailmanage.h"
#endif


#if defined(_SDK_SC338Q_64M_) || defined(_SDK_SC30KQ_128M_) || defined(_SDK_NT98525_)
#define MAX_PLATE_COUNT 16
#else
#define MAX_PLATE_COUNT 32
#endif

static SGString fileName(const AlarmPlateInfo &plt, const record_time_t &tim)
{
    SGString fName;
    int year = tim.year + 2000;
    int month = tim.month;
    int day = tim.day;
    int hour = tim.hour;
    int minute = tim.minute;
    int sec = tim.second;

    fName.sprintf("%s(CH%d_%04d_%02d_%02d_%02d%02d%02d).jpg", plt.SnapId.constData(), plt.SnapChn + 1, year, month, day, hour, minute, sec);
    return fName;
}

PlateAlarmManager *PlateAlarmManager::m_pSelf = NULL;

void PlateAlarmManager::init()
{
    if (m_pSelf)
    {
        return;
    }

    m_pSelf = new PlateAlarmManager;
}

void PlateAlarmManager::reloadGroupInfo()
{
    if (!m_pSelf)
    {
        init();
    }

	if (!m_pSelf)
    {
    	CDEBUG(DBG_COLOR_RED, "m_pSelf is null!");
    	return;
	}
    pthread_rwlock_wrlock(&m_pSelf->mDataLocker);
    m_pSelf->m_bReloadLater = true;
    pthread_rwlock_unlock(&m_pSelf->mDataLocker);
}

PlateAlarmManager::PlateAlarmManager() : TaskQueue(MAX_PLATE_COUNT + 10), m_bReloadLater(true)
{
    pthread_rwlock_init(&mDataLocker, NULL);
    mCacheCheckTimer = SoftTimer::newTimer(this);
    mCacheCheckTimer->start(60000, std::bind(&PlateAlarmManager::validateCaches, this));
}

void PlateAlarmManager::loadGroupInfo()
{
    AIDBEngine *pDb = AIDBEngine::self();
    SGVector<SharedDLGroup> cfgs(pDb->getPlateGroupConfigs(false));
    SGVector<AIAlarmGroup *> alarmGrps;

    for (int ci = 0; ci < cfgs.size(); ci++)
    {
        if (!cfgs[ci]->GrpSwitch)
        {
            continue;
        }

        AIAlarmGroup *pGrp = new AIAlarmGroup;
        alarmGrps.append(pGrp);
        pGrp->EditDistance = 16;
        pGrp->Id = SGString();
        pGrp->GrpCfg = cfgs[ci];

        SGVector<RS_U32> grpIds;
        grpIds.append(cfgs[ci]->Id);
        SGVector<SGByteArray> plates(pDb->getDBPlatesId(grpIds));

        for (int fi = 0; fi < plates.size(); fi++)
        {
            pGrp->Plates.append(plates[fi].constData());
        }
    }

    pthread_rwlock_wrlock(&mDataLocker);
    sgSwap(mGroups, alarmGrps);
    pthread_rwlock_unlock(&mDataLocker);

    for (int i = 0; i < alarmGrps.size(); i++)
    {
        delete alarmGrps[i];
    }
}

void PlateAlarmManager::_addPlates(const SGList<SAICamSnapedInfo> &plates)
{
    if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
    {
        for (int i = 0; i < plates.size(); i++)
        {
            TaskInfo *pTask = new TaskInfo;
            pTask->Plate = plates[i];
            TaskQueue::addTask(pTask);
        }
    }
}

void PlateAlarmManager::_addPlate(const SAICamSnapedInfo &plate)
{
    if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
    {
        TaskInfo *pTask = new TaskInfo;
        pTask->Plate = plate;
        TaskQueue::addTask(pTask);
    }
}

void PlateAlarmManager::savePlate(const SAISnapCache &cache)
{
    const SAICamSnapedInfo &splate = cache->SInfo;

    if (!splate)
    {
        return;
    }

    const SharedDLGroup &grp = cache->Grp;

    if (!splate->bDisappear)
    {
        CDEBUG(DBG_COLOR_RED, "splate->bDisappear is Null!");
        return;
    }

    if (!grp)
    {
        CDEBUG(DBG_COLOR_RED, "grp is Null!");
        return;
    }

    if (splate->PlateImg.isEmpty())
    {
        CDEBUG(DBG_COLOR_RED, "PlateImg is Null!");
        return;
    }

    if (splate->Feature.isEmpty())
    {
        CDEBUG(DBG_COLOR_RED, "Feature is Null!");
        return;
    }

    if (!grp->GrpSwitch || !grp->AlarmSwitch)
    {
        CDEBUG(DBG_COLOR_BLUE, "Switch not turned on!");
        return;
    }

    AIDBEngine::self()->logObject(cache);
}

int PlateAlarmManager::processTask(Task *t)
{
    TaskInfo *pTask = static_cast<TaskInfo *>(t);

    pthread_rwlock_rdlock(&mDataLocker);
    bool bReloadGrps = m_bReloadLater;
    m_bReloadLater = false;
    pthread_rwlock_unlock(&mDataLocker);

    if (bReloadGrps)
    {
        loadGroupInfo();
    }

    SAICamSnapedInfo &sInfo = pTask->Plate;

    if (!sInfo)
    {
        CDEBUG(DBG_COLOR_RED, "sInfo is Null!");
        return 1;
    }

    int taskCnt = sgMax(taskCount(), mPlates.size());
    RS_U64 rfId = keyOf(sInfo);
    SAISnapCache sCache = mPlates.value(rfId, SAISnapCache());

    if (!sCache)
    {
        if (taskCnt > MAX_PLATE_COUNT)
        {
            CDEBUG(DBG_COLOR_RED, "taskCnt > MAX_PLATE_COUNT");
            validateCaches();
            return 1;
        }

        sCache = std::make_shared<AISnapCache>();
        sCache->SInfo = sInfo;

        if (!sInfo->bDisappear)
        {
            mPlates.insert(rfId, sCache);
        }
    }
    else
    {
        SAICamSnapedInfo &fSInfo = sCache->SInfo;
        fSInfo->bDisappear = sInfo->bDisappear;

        if (sInfo->bDisappear)
        {
            mPlates.remove(rfId);
        }
    }

    sCache->LastTime = time(NULL);
    SAICamSnapedInfo &spl = sCache->SInfo;
    bool bNeedCompare = false;

    if (sInfo->PlateImg.size())
    {
        if (taskCnt <= MAX_PLATE_COUNT)
        {
            if (sInfo->Feature.size() >= 2)
            {
                bNeedCompare = true;
				if (sInfo->Feature.size() == 2)
	            {
					spl->PlateImg = sInfo->PlateImg;
	                spl->Feature = sInfo->Feature;

	                if (sInfo->BodyImg.size())
	                {
	                    spl->BodyImg = sInfo->BodyImg;
	                }

	                if (sInfo->BgImg.size())
	                {
	                    spl->BgImg = sInfo->BgImg;
	                }
				}
			}
        }
        else
        {
            validateCaches();
        }
    }

    spl->EndTime = sInfo->EndTime;

    if (bNeedCompare)
    {
        pthread_rwlock_rdlock(&mDataLocker);

        SGString snapPlt(sInfo->Feature.constData());
        AIAlarmGroup *pAlarmGrp = NULL;
        int minEditDist = 16;
        int matchedGrpIdx = -1;

        for (int gi = 0; gi < mGroups.size(); gi++)
        {
            if (mGroups[gi]->GrpCfg->Policy == DLDP_Unknown)
            {
                pAlarmGrp = mGroups[gi];
                continue;
            }

            SGString plateid;
            int editDist = 16;
            SGStringList &plts = mGroups[gi]->Plates;

            for (int fi = 0; fi < plts.size(); fi++)
            {
                int dist = AiTools::editDistanceOf(plts[fi], snapPlt, mCmpCache);

                if (dist < editDist)
                {
                    editDist = dist;
                    plateid = plts[fi];
                }
            }

            mGroups[gi]->EditDistance = editDist;
            mGroups[gi]->Id = plateid;

            if (editDist < minEditDist)
            {
                minEditDist = editDist;
                matchedGrpIdx = gi;
            }
        }

        bool bStranger = false;

        if (matchedGrpIdx >= 0)
        {
            AIAlarmGroup *pGrp = mGroups[matchedGrpIdx];

            if (pGrp->EditDistance <= pGrp->GrpCfg->Similarity)
            {
                pAlarmGrp = pGrp;
            }
            else
            {
                bStranger = true;
            }
        }
        else
        {
            bStranger = true;
        }

        if (bStranger && pAlarmGrp && minEditDist <= pAlarmGrp->GrpCfg->Similarity)
        {
            pAlarmGrp = NULL;
        }

        if (pAlarmGrp)
        {
            AIAlarmGroup alarmGrp(*pAlarmGrp);
            alarmGrp.Plates.clear();
            alarmGrp.cId = alarmGrp.Id.toUtf8();
			if (sCache->Grp == NULL || sCache->Grp->Policy == DLDP_Unknown)
			{
				spl->PlateImg = sInfo->PlateImg;
                spl->Feature = sInfo->Feature;

                if (sInfo->BodyImg.size())
                {
                    spl->BodyImg = sInfo->BodyImg;
                }

                if (sInfo->BgImg.size())
                {
                    spl->BgImg = sInfo->BgImg;
                }
			}

            sCache->Grp = alarmGrp.GrpCfg;
            sCache->UUId = alarmGrp.cId;

            pthread_rwlock_unlock(&mDataLocker);

            if (pTask->Plate->PlateImg.isEmpty() || pTask->Plate->Feature.isEmpty())
            {
                return 1;
            }

             
            processPlateReport(pTask->Plate, alarmGrp);

             
            bool bOnSchedule = pIpcJParmManage().GetTimeScheduleVaule(alarmGrp.GrpCfg->Id, IpcSysJsonPara::JST_ALM_LPR, pTask->Plate->Chn);
            if (bOnSchedule && alarmGrp.GrpCfg->AlarmSwitch &&
                sg_bit_isset(&alarmGrp.GrpCfg->ChnSwitch, pTask->Plate->Chn))
            {
                processLPRAlarm(pTask->Plate, alarmGrp);
            }
        }
        else
        {
            pthread_rwlock_unlock(&mDataLocker);

            if (pTask->Plate->PlateImg.isEmpty())
            {
                return 1;
            }

             
            processPlateReport(pTask->Plate);
        }
    }

    savePlate(sCache);
    return 1;
}

void PlateAlarmManager::processPlateReport(const SAICamSnapedInfo &info, const AIAlarmGroup &grpInfo)
{
    int chn = info->Chn;

    if (info->PlateImg.isEmpty() || info->Feature.isEmpty())
    {
        return;
    }

    AlarmPlateInfo plate{};
    plate.Id = grpInfo.cId;

    if (plate.Id.size() > 0)
    {
        if (!AIDBEngine::self()->getPlateInfo(plate.Id, plate))
        {
            return;
        }
    }
    else
    {
        plate.GrpId = grpInfo.GrpCfg->Id;
        plate.PlateColor = 0; 
        plate.Sex = 0;
    }

    plate.SnapChn = chn;
    record_time_t &stm = info->StartTime;
    record_time_t &etm = info->EndTime;
    plate.StartTime = AiTools::recTimeToTime_t(stm);
    plate.EndTime = AiTools::recTimeToTime_t(etm);
    plate.SnapId.fromRawBytes(info->Feature.data());
    plate.PlateImg = info->PlateImg;
    plate.BgImg = info->BgImg;
    plate.SnapBgImgWidth = info->BgImgWidth;
    plate.SnapBgImgHeight = info->BgImgHeight;
    plate.vImageInfo = info->vImageInfo;

    AIAlarmPlateInfo plateInfo = std::make_shared<AlarmPlateInfo>(plate);
    std::shared_ptr<newAlarmBase> AlarmInfo = std::make_shared<newAlarmPlateInfo>(AIPLATE, plateInfo);
    newEventManage::instance().addAlarm(SUBS_AI_PUSH, AIPLATE, AlarmInfo);
}

void PlateAlarmManager::processPlateReport(const SAICamSnapedInfo &info)
{
    int chn = info->Chn;

    if (info->PlateImg.isEmpty() || info->Feature.isEmpty())
    {
        return;
    }

    AlarmPlateInfo plate{};
    plate.SnapChn = chn;
    record_time_t &stm = info->StartTime;
    record_time_t &etm = info->EndTime;
    plate.StartTime = AiTools::recTimeToTime_t(stm);
    plate.EndTime = AiTools::recTimeToTime_t(etm);
    plate.SnapId.fromRawBytes(info->Feature.data());
    plate.PlateImg = info->PlateImg;
    plate.BgImg = info->BgImg;
    plate.SnapBgImgWidth = info->BgImgWidth;
    plate.SnapBgImgHeight = info->BgImgHeight;
    plate.vImageInfo = info->vImageInfo;

    AIAlarmPlateInfo plateInfo = std::make_shared<AlarmPlateInfo>(plate);
    std::shared_ptr<newAlarmBase> AlarmInfo = std::make_shared<newAlarmPlateInfo>(AIPLATE, plateInfo);
    newEventManage::instance().addAlarm(SUBS_AI_PUSH, AIPLATE, AlarmInfo);
}

void PlateAlarmManager::processLPRAlarm(const SAICamSnapedInfo &TaskPlateInfo, const AIAlarmGroup &TaskGrpInfo)
{
    AlarmPlateInfo plate{};
    plate.Id = TaskGrpInfo.cId;
    if (plate.Id.size() > 0)
    {
        if (!AIDBEngine::self()->getPlateInfo(plate.Id, plate))
        {
            return;
        }
    }
    else
    {
        plate.GrpId = TaskGrpInfo.GrpCfg->Id;
        plate.Sex = 0;
    }

    plate.SnapChn = TaskPlateInfo->Chn;
    record_time_t &stm = TaskPlateInfo->StartTime;
    record_time_t &etm = TaskPlateInfo->EndTime;
    plate.StartTime = AiTools::recTimeToTime_t(stm);
    plate.EndTime = AiTools::recTimeToTime_t(etm);
    plate.SnapId.fromRawBytes(TaskPlateInfo->Feature.data());
    plate.PlateImg = TaskPlateInfo->PlateImg;
    plate.BgImg = TaskPlateInfo->BgImg;

    if (pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum &&
        CHK_BIT(&TaskGrpInfo.GrpCfg->AlarmOutEnable, TaskPlateInfo->Chn) &&
        TaskGrpInfo.GrpCfg->AlarmOutLink[TaskPlateInfo->Chn])
    {
        
        int s32AlarmOutTime = 10;

        switch (TaskGrpInfo.GrpCfg->AlarmOutTime[TaskPlateInfo->Chn])
        {
        case 1:
            s32AlarmOutTime += 1;
            break;
        case 2:
            s32AlarmOutTime += 2;
            break;
        case 3:
            s32AlarmOutTime += 3;
            break;
        case 4:
            s32AlarmOutTime += 5;
            break;
        case 5:
            s32AlarmOutTime += 10;
            break;
        case 6:
            s32AlarmOutTime += 20;
            break;
        case 7:
            s32AlarmOutTime += 40;
            break;
        case 8:
            s32AlarmOutTime += 60;
            break;
        default:
            break;
        }

        
        for (int s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum; s32Index++)
        {
            if (CHK_BIT(&TaskGrpInfo.GrpCfg->AlarmOutLink[TaskPlateInfo->Chn], s32Index))
            {
                AlarmIO::Instance()->RemoteCtrlOutput(s32Index, true, s32AlarmOutTime, ALARM_LPR);
            }
        }
    }

	if((plate.Id.size() && !alreadyMatched(plate.Id)) || (0 == plate.Id.size() && 0 != plate.SnapId.size()))
	{
		push(plate, TaskGrpInfo.GrpCfg, etm);
	}

    if (pIpcJParmManage().getFuncSwitch()->FtpEnable &&
        CHK_BIT(&TaskGrpInfo.GrpCfg->UploadToFtp, TaskPlateInfo->Chn))
    {
        const IpcSysJsonPara::NewFtpParam_t *pstFtp = NULL;
        GetStructPtrM(pstFtp, IpcSysJsonPara::NewFtpParam_t, IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);
        if (pstFtp->FtpSwitch && (pstFtp->ReqTypeMask & 0x2) && plate.PlateImg.size())
        {
            SGString strPicName(TaskGrpInfo.GrpCfg->Name);
            strPicName += "_";
            strPicName += fileName(plate, etm);
			#ifdef _SUPPORT_FTP_
            FtpUploader::Upload(ALARM_LPR,
                                plate.PlateImg.data(),
                                plate.PlateImg.size(),
                                strPicName.toUtf8().constData());
			#endif
        }
    }

    if (pIpcJParmManage().getFuncSwitch()->EmailEnable &&
        CHK_BIT(&TaskGrpInfo.GrpCfg->SendEmail, TaskPlateInfo->Chn))
    {
        const IpcSysJsonPara::NewEmailParam_t *pstEmail = NULL;
        GetStructPtrM(pstEmail, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
        if (pstEmail->EmailSwitch)
        {
            sendEmail(plate, TaskGrpInfo.GrpCfg, etm);
        }
    }

#ifdef _SUPPORT_CLOUDSTORAGE_
    if (pIpcJParmManage().getFuncSwitch()->DropBoxEnable &&
        CHK_BIT(&TaskGrpInfo.GrpCfg->UploadToCloud, TaskPlateInfo->Chn))
    {
        const IpcSysJsonPara::NewCloudStorage_t *pstNewCloudStorage = NULL;
        GetStructPtrM(pstNewCloudStorage, IpcSysJsonPara::NewCloudStorage_t, IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW);
        if (pstNewCloudStorage->CloudEnable &&
            CloudController::current()->canUpload() &&
            plate.PlateImg.size())
        {
            CloudPro::instance()->write(TaskPlateInfo->Chn, plate.PlateImg.data(), plate.PlateImg.size());
        }
    }
#endif
}

void PlateAlarmManager::sendEmail(const AlarmPlateInfo &pl, const SharedDLGroup &grpCfg, const record_time_t &tim)
{
#ifdef _SUPPORT_EMAIL_
    SGByteArray fName(fileName(pl, tim).toUtf8());

    EmailManage::AlarmInfo_S stAlarmInfo{};
    stAlarmInfo.s32Chn = pl.SnapChn;
    stAlarmInfo.eType = ALARM_LPR;
    stAlarmInfo.stTime.year = tim.year + 2000;
    stAlarmInfo.stTime.month = tim.month;
    stAlarmInfo.stTime.day = tim.day;
    stAlarmInfo.stTime.hour = tim.hour;
    stAlarmInfo.stTime.minute = tim.minute;
    stAlarmInfo.stTime.second = tim.second;
    stAlarmInfo.sObjName = pl.Id.isEmpty() ? pl.SnapId.constData() : pl.Id.constData();
    stAlarmInfo.sGrpName = grpCfg ? grpCfg->Name : "";
    stAlarmInfo.stGrpImgInfo.sName = fName.constData();
    stAlarmInfo.stGrpImgInfo.vData.resize(pl.PlateImg.size(), 0);
    rs_memcpy_s(stAlarmInfo.stGrpImgInfo.vData.data(), stAlarmInfo.stGrpImgInfo.vData.size(),
                pl.PlateImg.data(), pl.PlateImg.size());
    
    EmailManage::Instance()->AddAlarmEmail(stAlarmInfo);
#endif
}

void PlateAlarmManager::push(const AlarmPlateInfo &plt, const SharedDLGroup &grpCfg, const record_time_t &tim)
{
	ALARM_INFO_S stPlateGrpAlarmInfo{};
	stPlateGrpAlarmInfo.AlarmType = PLATE_GROUP_ALARM_REPORT_E;
	stPlateGrpAlarmInfo.AlarmTime.year = tim.year + 2000;;
	stPlateGrpAlarmInfo.AlarmTime.month = tim.month;
	stPlateGrpAlarmInfo.AlarmTime.day = tim.day;
	stPlateGrpAlarmInfo.AlarmTime.hour = tim.hour;
	stPlateGrpAlarmInfo.AlarmTime.minute = tim.minute;
	stPlateGrpAlarmInfo.AlarmTime.second = tim.second;
	stPlateGrpAlarmInfo.PlateGrpAlarm.u32ChannelBit = (1 << plt.SnapChn);
	rs_memcpy_s(stPlateGrpAlarmInfo.PlateGrpAlarm.grpName, sizeof(stPlateGrpAlarmInfo.PlateGrpAlarm.grpName), 
				grpCfg->Name, sizeof(stPlateGrpAlarmInfo.PlateGrpAlarm.grpName));
	if(plt.SnapId.size())
	{
		rs_memcpy_s(stPlateGrpAlarmInfo.PlateGrpAlarm.plateId, sizeof(stPlateGrpAlarmInfo.PlateGrpAlarm.plateId), 
					plt.SnapId.constData(), (plt.SnapId.size() > sizeof(stPlateGrpAlarmInfo.PlateGrpAlarm.plateId)) ? sizeof(stPlateGrpAlarmInfo.PlateGrpAlarm.plateId) : plt.SnapId.size());
	}
	if(plt.Id.size())
	{
		stPlateGrpAlarmInfo.PlateGrpAlarm.matched = 1;
	}
	newEventManage::instance().WriteAlarmIntoList(stPlateGrpAlarmInfo);
}

void PlateAlarmManager::taskDroped(Task *t)
{
    TaskInfo *pTask = static_cast<TaskInfo *>(t);

    SAICamSnapedInfo &info = pTask->Plate;

    if (!info)
    {
        return;
    }

    DEBUG("chn%d, Id:%u, FaceImg.size():%d, Plate:%s droped!", info->Chn, info->Id, info->PlateImg.size(), info->Feature.data());
}

void PlateAlarmManager::validateCaches()
{
    RS_U64 curSecs = time(NULL);
    SGList<SAISnapCache> caches(mPlates.values());

    for (int i = 0; i < caches.size(); i++)
    {
        const SAISnapCache &spl = caches[i];
        RS_U32 elapsedSecs = sgAbs(curSecs - spl->LastTime);

        if (elapsedSecs < 60)
        {
            continue;
        }

        mPlates.remove(keyOf(spl->SInfo));
        spl->SInfo->bDisappear = true;
        savePlate(spl);

        CDEBUG(DBG_COLOR_RED, "PlateId[%u-CH%02d] lost more than %us, force to end it !!!",
               spl->SInfo->Id, spl->SInfo->Chn + 1, elapsedSecs);
    }

	if(mMatchedPlates.size() > 0)
	{
		for(auto it = mMatchedPlates.begin(); it != mMatchedPlates.end();)
		{
			RS_U64 elapsedSecs = sgAbs(curSecs - it.value());
			if(elapsedSecs < 60)
			{
				++it;
				continue;
			}

			it = mMatchedPlates.erase(it);
		}
		DEBUG("  mMatchedPlates.size():%d  ", mMatchedPlates.size());
	}
}

bool PlateAlarmManager::alreadyMatched(const SGByteArray &plateId)
{
	auto it = mMatchedPlates.find(plateId);
	if(it == mMatchedPlates.end())
	{
		mMatchedPlates.insert(plateId, time(NULL));
		return false;
	}
	
	RS_U64 curSecs = time(NULL);
	if(sgAbs(curSecs - it.value()) >= 60)
	{
		*it = curSecs;
		return false;
	}
	return true;
}


#endif
