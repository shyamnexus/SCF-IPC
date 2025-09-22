#include "acsalarmmanager.h"

#ifdef _SUPPORT_INT_V3_
#include "acsdbengine.h"
#include "sdkcp_api.h"
#include "featurecalculator.h"
#include "systimemanage.h"


#if defined(_SDK_SC338Q_64M_) || defined(_SDK_SC30KQ_128M_) || defined(_SDK_NT98525_)
#define MAX_FACE_COUNT 16
#else
#define MAX_FACE_COUNT 32
#endif


ACSAlarmManager *ACSAlarmManager::m_pSelf = NULL;

void ACSAlarmManager::Init()
{
    if (m_pSelf)
    {
        return;
    }

    m_pSelf = new ACSAlarmManager;
}

void ACSAlarmManager::reloadAcsUserInfo()
{
    if (!m_pSelf)
    {
        Init();
    }

    if (!m_pSelf)
    {
        CDEBUG(DBG_COLOR_RED, "m_pSelf is null!");
        return;
    }

    pthread_rwlock_wrlock(&m_pSelf->mDataLocker);
    m_pSelf->m_bReloadUsersLater = true;
    pthread_rwlock_unlock(&m_pSelf->mDataLocker);
}

ACSAlarmManager::ACSAlarmManager()
    : TaskQueue(MAX_FACE_COUNT + 10), m_bReloadUsersLater(true)
{
    FeatureCalculator::init();
    pthread_rwlock_init(&mDataLocker, NULL);
}

void ACSAlarmManager::loadAcsUserInfo()
{
    ACSDBEngine *pDb = ACSDBEngine::self();
    SGVector<AIShortFeature> sfeatures;
    SGVector<uint64_t> userIds;

    uint32_t faceVer = SdkCp::GetModelVersion(SdkCp::FR_E);
    bool bModelValid = AiTools::isValidModelVersion(faceVer);
    uint32_t invalidFtCnt = 0;

    if (bModelValid) {
        SGList<FeatureInfo> users(pDb->getUserFeatures(true));

        for (int fi = 0; fi < users.size(); fi++) {
            const FeatureInfo &ftInfo = users[fi];
            const SharedCArray &sft = ftInfo.SFeature;
            const int64_t &userId = ftInfo.Id;
            if (ftInfo.FtVersion == faceVer) {
                if (sft.size() == sizeof(AIShortFeature)) {
                    userIds.append(userId);
                    sfeatures.append(AIShortFeature(sft));
                }
            } else {
                invalidFtCnt++;
            }
        }
    }

    pthread_rwlock_wrlock(&mDataLocker);

    userIds.squeeze();
    sfeatures.squeeze();
    std::swap(mSFeatures, sfeatures);
    std::swap(mUserIds, userIds);
    mSFtValid.fill(1, mSFeatures.size());

    pthread_rwlock_unlock(&mDataLocker);

#if !defined(USE_FACE_RECOGNITION_SUITE)
    if (invalidFtCnt > 0)
    {
        CDEBUG(DBG_COLOR_RED, "need update feature, invalidftCnt:%u\n", invalidFtCnt);
    }
#endif
}

void ACSAlarmManager::_addFace(const SACSCamSnapedInfo &face, bool bCalcFeature)
{
    TaskInfo *pTask = new TaskInfo;
    pTask->Info = face;
    pTask->bNeedCalcFeature = bCalcFeature;
    TaskQueue::addTask(pTask);
}

void ACSAlarmManager::_addCard(const SGByteArray &cid)
{
    TaskInfo *pTask = new TaskInfo;
    pTask->Info = std::make_shared<ACSCamSnapedInfo>();
    pTask->Info->CardId = cid;

    DateTime_t sysDt = SysTimeManage::GetSysTime();
    TimeTypeSwitch(&sysDt, &pTask->Info->StartTime);
    pTask->Info->EndTime = pTask->Info->StartTime;

    TaskQueue::addTask(pTask);
}

void ACSAlarmManager::_addQRCode(const SGByteArray &code)
{
    TaskInfo *pTask = new TaskInfo;
    pTask->Info = std::make_shared<ACSCamSnapedInfo>();
    pTask->Info->QRCode = code;

    DateTime_t sysDt = SysTimeManage::GetSysTime();
    TimeTypeSwitch(&sysDt, &pTask->Info->StartTime);
    pTask->Info->EndTime = pTask->Info->StartTime;

    TaskQueue::addTask(pTask);
}

void ACSAlarmManager::copyIfNeeded(const SACSCamSnapedInfo &from, SACSCamSnapedInfo &to)
{
    if (!from || !to)
        return;

    copyIfNeeded(from->StartTime, to->StartTime, true);
    copyIfNeeded(from->EndTime, to->EndTime, false);

    if (from->Id > 0)
        to->Id = from->Id;

    if (from->CardId.size() > 0)
        to->CardId = from->CardId;

    if (from->QRCode.size() > 0)
        to->QRCode = from->QRCode;

    if (from->FaceImg.size() > 0)
    {
        to->FaceImg = from->FaceImg;
        to->BgImg = from->BgImg;
        to->FtVersion = from->FtVersion;
        to->Feature = from->Feature;
        to->SFeature = from->SFeature;
    }
}

void ACSAlarmManager::copyIfNeeded(const record_time_t &from, record_time_t &to,
                                   bool bCopyMin)
{
    if (from.datetime == 0)
        return;

    if (to.datetime != 0) {
        uint64_t fdt = AiTools::recTimeToTime_t(from);
        uint64_t tdt = AiTools::recTimeToTime_t(to);

        if (bCopyMin) {
            if (fdt < tdt)
                to.datetime = from.datetime;
        } else {
            if (fdt > tdt)
                to.datetime = from.datetime;
        }
    } else {
        to.datetime = from.datetime;
    }
}

static void featureCalculated(const SACSCamSnapedInfo &info, int rc)
{
    ACSAlarmManager::addFace(info);
}

void ACSAlarmManager::saveSnapUser(const SACSSnapCache &cache)
{
    if (!cache->SInfo)
    {
        CDEBUG(DBG_COLOR_RED, "Save Face failed, face info is empty!\n");
        return;
    }

    ACSEventType_e type = ACSET_UnknownEvent;

    if (cache->bAuthPassed) {
        if (cache->AuthFlags == ACSAT_Face)
            type = ACSET_FaceAuthPassed;
        else if (cache->AuthFlags == ACSAT_Card)
            type = ACSET_CardAuthPassed;
        else if (cache->AuthFlags == ACSAT_QRCode)
            type = ACSET_QRCodeAuthPassed;
        else if (cache->AuthFlags == (ACSAT_Face | ACSAT_Card))
            type = ACSET_FaceCardAuthPassed;
    } else {
        if (cache->AuthFlags == ACSAT_Face) {
            type = ACSET_FaceAuthFailed;
        } else if (cache->AuthFlags == ACSAT_Card) {
            type = ACSET_CardAuthFailed;
        } else if (cache->AuthFlags == ACSAT_QRCode) {
            type =  ACSET_QRCodeAuthFailed;
        } else if (cache->AuthFlags == (ACSAT_Face | ACSAT_Card)) {
            if (cache->bMatched) {
                type = ACSET_FaceCardAuthFailed;
            } else {
                uint32_t authTypes = cache->AuthedTypes & cache->AuthFlags;
                if ((authTypes & ACSAT_Face) == 0)
                    type = ACSET_FaceAuthFailed;
                else if ((authTypes & ACSAT_Card) == 0)
                    type = ACSET_CardAuthFailed;
            }
        } else if (cache->AuthFlags == 0x0) {
            const SACSCamSnapedInfo &info = cache->SInfo;
            if (info->CardId.size() > 0)
                type = ACSET_CardAuthFailed;
            else if (info->QRCode.size() > 0)
                type = ACSET_QRCodeAuthFailed;
            else if (info->FaceImg.size() > 0)
                type = ACSET_FaceAuthFailed;
        }
    }

    if (type != ACSET_UnknownEvent)
        ACSDBEngine::self()->logSnapedUser(cache, type);
}

static SACSSnapCache prepareCache(SGMap<uint64_t, SACSSnapCache> &caches, uint64_t id)
{
    SACSSnapCache sc = caches.value(id, SACSSnapCache());
    if (!sc) {
        sc = std::make_shared<ACSSnapCache>();
        sc->SInfo = std::make_shared<ACSCamSnapedInfo>();
        caches.insert(id, sc);
    }

    return sc;
}

int ACSAlarmManager::processTask(Task *t)
{
    pthread_rwlock_rdlock(&mDataLocker);
    bool bReloadUsers = m_bReloadUsersLater;
    m_bReloadUsersLater = false;
    pthread_rwlock_unlock(&mDataLocker);

    if (bReloadUsers)
        loadAcsUserInfo();

    TaskInfo *pTask = static_cast<TaskInfo *>(t);
    if (pTask->bNeedCalcFeature) {
        FeatureCalculator::calcFeature(pTask->Info, featureCalculated);
        return true;
    }

    SACSCamSnapedInfo &sInfo = pTask->Info;

    if (!sInfo)
        return true;

    if (sInfo->QRCode.size() > 0)
    {
        mQRCodeCache.reset();

        SGByteArray uuid(uuidOfQRcode(sInfo->QRCode));
        if (uuid.size() > 0)
        {
            ACSUserInfo user;
            if (ACSDBEngine::self()->getUser(uuid, user))
            {
                if (user.QRCode == sInfo->QRCode)
                {
                    mQRCodeCache = std::make_shared<ACSSnapCache>();
                    mQRCodeCache->SInfo = sInfo;
                    mQRCodeCache->Id = user.Id;
                    mQRCodeCache->AuthFlags = user.AuthFlags;
                    mQRCodeCache->bMatched = true;
                }
                else
                {
                    printf("QR Code (%s) lose efficacy, acess denied!!!\n", sInfo->QRCode.constData());
                }
            }
        }
        else
        {
            printf("invalid QR Code (%s), acess denied!!!\n", sInfo->QRCode.constData());
        }
    }
    else if (sInfo->CardId.size() > 0)
    {
        mCardCache.reset();

        ACSCardInfo card;
        if (ACSDBEngine::self()->getCardInfo(sInfo->CardId, card))
        {
            ACSUserInfo user;
            if (ACSDBEngine::self()->getUser(card.UserId, user))
            {
                mCardCache = std::make_shared<ACSSnapCache>();
                mCardCache->SInfo = sInfo;
                mCardCache->Id = user.Id;
                mCardCache->AuthFlags = user.AuthFlags;
                mCardCache->bMatched = true;
            }
        }
        else
        {
            printf("unregister card (%s), acess denied!!!\n", sInfo->CardId.constData());
        }
    }
    else
    {
        int taskCnt = taskCount();
        if (!mFaceCache) {
            if (taskCnt > MAX_FACE_COUNT) {
                DEBUG("task count over max, taskCnt=%d!\n", taskCnt);
                return true;
            }

            mFaceCache = std::make_shared<ACSSnapCache>();
            mFaceCache->SInfo = sInfo;
            singleShot(5000, std::bind(&ACSAlarmManager::clearFaceCache, this));
        }

        SACSCamSnapedInfo &sUser = mFaceCache->SInfo;

        bool bNeedCompare = false;

        if (sInfo->FaceImg.size()) {
            if (sInfo->Feature.size() > sizeof(uint32_t)) {
                bNeedCompare = true;

                if (sInfo->SFeature.isEmpty())
                    FeatureCalculator::calcShortFeature(sInfo->Feature, sInfo->SFeature);
            }
        }

        sUser->EndTime = sInfo->EndTime;

        bool bUpdateCache = false;
        float maxSimilarity = -1;

        pthread_rwlock_rdlock(&mDataLocker);

        if (bNeedCompare)
        {
            SharedCArray &lft = sInfo->Feature;
            SharedCArray &sft = sInfo->SFeature;
            RS_U32 ftVersion = sInfo->FtVersion;

            const int authSimilarity = 70;
            RS_S64 matchedUserId = -1;
            uint32_t authFlags = 0x0;
            float matchedSimilarity = -1;
            bool bMatched = false;

            if (mSFeatures.size())
            {
                SGVector<MCS_SEARCH_RESULT_S> out;
                if (AiTools::compareFace(sft, mSFeatures, mUserIds, mSFtValid, out, 5))
                {
                    SGList<ExtFeatureInfo> features;
                    const MCS_SEARCH_RESULT_S *pResult = out.constData();

                    for (int i = 0; i < out.size(); i++)
                    {
                        const MCS_SEARCH_RESULT_S &result = pResult[i];

                        ExtFeatureInfo info;
                        info.bIsExtra = false;
                        info.FaceId = result.uiPrivateVar;  /* UserId */
                        info.ExtId = -1;

                        features.append(info);
                    }

                    if (ACSDBEngine::self()->getUserFeatures(features))
                    {
                        int pos = -1;
                        for (int i = 0; i < features.size(); i++)
                        {
                            const ExtFeatureInfo &efi = features[i];

                            float fsRatio = 0;
                            if (efi.FtVersion == ftVersion)
                                fsRatio = AiTools::matching(efi.Feature, lft);

                            if (fsRatio > maxSimilarity) {
                                maxSimilarity = fsRatio;
                                pos = i;
                            }
                        }

                        if (pos >= 0 && maxSimilarity > mFaceCache->Similarity)
                        {
                            const ExtFeatureInfo &mfi = features[pos];
                            if (mfi.FaceId != mFaceCache->Id)
                            {
                                ACSUserInfo user;
                                if (ACSDBEngine::self()->getUser(mfi.FaceId, user))
                                {
                                    if (maxSimilarity >= authSimilarity)
                                    {
                                        bMatched = true;
                                        matchedUserId = user.Id;
                                        matchedSimilarity = maxSimilarity;
                                        authFlags = user.AuthFlags;
                                    }
                                }
                            }
                        }
                    }
                }
            }

            if (!mFaceCache->bMatched || bMatched)
                bUpdateCache = true;

            if (bUpdateCache && bMatched)
            {
                if (mFaceCache->Id != matchedUserId)
                    mFaceCache->bAuthPassed = false;

                mFaceCache->Id = matchedUserId;
                mFaceCache->Similarity = matchedSimilarity;
                mFaceCache->AuthFlags = authFlags;
                mFaceCache->bMatched = true;
            }
        }
        else
        {
            if (taskCnt <= MAX_FACE_COUNT)
                bUpdateCache = !mFaceCache->bMatched;
        }

        pthread_rwlock_unlock(&mDataLocker);

        if (bUpdateCache)
        {
            sUser->FaceImg = sInfo->FaceImg;
            sUser->Feature = sInfo->Feature;
            sUser->FtVersion = sInfo->FtVersion;
            sUser->SFeature = sInfo->SFeature;

            if (sInfo->BgImg.size())
                sUser->BgImg = sInfo->BgImg;
        }
    }

     
    SGMap<uint64_t, SACSSnapCache> snapUsers;

    if (mQRCodeCache && mQRCodeCache->bMatched)
    {
        SACSSnapCache sCache = prepareCache(snapUsers, mQRCodeCache->Id);
        copyIfNeeded(mQRCodeCache->SInfo, sCache->SInfo);
        sCache->Id = mQRCodeCache->Id;
        sCache->AuthFlags |= mQRCodeCache->AuthFlags;
        sCache->AuthedTypes |= ACSAT_QRCode;
    }

    if (mCardCache && mCardCache->bMatched)
    {
        SACSSnapCache sCache = prepareCache(snapUsers, mCardCache->Id);
        copyIfNeeded(mCardCache->SInfo, sCache->SInfo);
        sCache->Id = mCardCache->Id;
        sCache->AuthFlags |= mCardCache->AuthFlags;
        sCache->AuthedTypes |= ACSAT_Card;
    }

    if (mFaceCache && mFaceCache->bMatched) {
        SACSSnapCache sCache = prepareCache(snapUsers, mFaceCache->Id);
        copyIfNeeded(mFaceCache->SInfo, sCache->SInfo);
        sCache->Id = mFaceCache->Id;
        sCache->Similarity = mFaceCache->Similarity;
        sCache->AuthFlags |= mFaceCache->AuthFlags;
        sCache->AuthedTypes |= ACSAT_Face;
    }

    for (auto it = snapUsers.begin(); it != snapUsers.end(); ++it) {
        SACSSnapCache &sCache = it.value();

        authenticate(sCache);

        if (!sCache->bAuthPassed)
            continue;

        saveSnapUser(sCache);

        if (mQRCodeCache && mQRCodeCache->Id == sCache->Id)
            mQRCodeCache.reset();

        if (mCardCache && mCardCache->Id == sCache->Id)
            mCardCache.reset();

        if (mFaceCache && mFaceCache->Id == sCache->Id)
            mFaceCache.reset();
    }

    return true;
}

void ACSAlarmManager::taskDroped(Task *t)
{
    TaskInfo *pTask = static_cast<TaskInfo *>(t);

    if (pTask->bNeedCalcFeature)
    {
        CDEBUG(DBG_COLOR_RED, "pTask->bNeedCalcFeature droped!");
        return;
    }

    SACSCamSnapedInfo &info = pTask->Info;
    if (!info)
        return;

    DEBUG("Id:%u, FaceImg:%d, Feature:%d, FtVersion:%#x droped!", info->Id,
          info->FaceImg.size(), info->Feature.size(), info->FtVersion);
}

void ACSAlarmManager::push(const AlarmAcsUserInfo &info)
{
    DEBUG(" @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@");
//    ALARM_INFO_S alarm {};
//    alarm.AlarmType = FACE_GROUP_ALARM_REPORT_E;
//    alarm.AlarmTime.year = tim.year + 2000;
//    alarm.AlarmTime.month = tim.month;
//    alarm.AlarmTime.day = tim.day;
//    alarm.AlarmTime.hour = tim.hour;
//    alarm.AlarmTime.minute = tim.minute;
//    alarm.AlarmTime.second = tim.second;
//    alarm.FaceGrpAlarm.u32ChannelBit = (1 << info.SnapChn);

//    if (info.Name.size())
//    {
//        rs_memcpy_s(alarm.FaceGrpAlarm.faceName, sizeof(alarm.FaceGrpAlarm.faceName),
//                    info.Name.constData(), (info.Name.size() > sizeof(alarm.FaceGrpAlarm.faceName)) ? sizeof(alarm.FaceGrpAlarm.faceName)
//                                                                                                    : info.Name.size());
//    }
//    newEventManage::instance().WriteAlarmIntoList(alarm);
}

void ACSAlarmManager::clearFaceCache()
{
    if (!mFaceCache)
        return;


    if (!mFaceCache->bMatched)
        printf("face recognition failed, acess denied!!!\n");

    if (!mFaceCache->SInfo->FaceImg.isEmpty())
        saveSnapUser(mFaceCache);

    mFaceCache.reset();
}

SGByteArray ACSAlarmManager::uuidOfQRcode(const SGByteArray &qs)
{
    // ZSNLJXHWC6Q3Z1103|739176352|ekvx3znj

    char *p = strchr(qs.constData(), '|');
    if (!p)
        return SGByteArray();

    return SGByteArray(qs.constData(), p - qs.constData());
}

void ACSAlarmManager::authenticate(const SACSSnapCache &cache)
{
    if (!cache || !cache->SInfo)
        return;

    const SACSCamSnapedInfo &snap = cache->SInfo;
    RS_S64 userId = cache->Id;

    if (userId <= 0)
        return;

    if (cache->AuthFlags && (cache->AuthedTypes & cache->AuthFlags) == cache->AuthFlags)
    {
        cache->bMatched = true;
    }
    else
    {
        printf("%s, %d, Id(%lld) need further auth! needed AuthFlags=%#x, current AuthedTypes=%#x\n",
               __FUNCTION__, __LINE__, userId, cache->AuthFlags, cache->AuthedTypes);
        return;
    }

    AlarmAcsUserInfo user;
    if (!ACSDBEngine::self()->getUser(userId, user, true))
        return;

    record_time_t &stm = snap->StartTime;
    record_time_t &etm = snap->EndTime;
    user.StartTime = AiTools::recTimeToTime_t(stm);
    user.EndTime = AiTools::recTimeToTime_t(etm);

    bool bPassed = true;
    if (user.ValidSdt > 0 && user.ValidEdt > 0)
    {
        if (user.StartTime < user.ValidSdt || user.EndTime > user.ValidEdt)
        {
            bPassed = false;
            DEBUG("auth failed, time out of range!");
        }
    }

    if (bPassed)
    {
        if (user.SchedId >= 0)
        {
            /* check schedule if valid */
        }
    }

    if (bPassed)
    {
        if (user.ValidCount == 0)
        {
            bPassed = false;
            DEBUG("auth failed, remain count not enough!");
        }
    }

    cache->bAuthPassed = bPassed;

    if (cache->bAuthPassed)
    {
        DEBUG("auth passed!");
        if (user.ValidCount > 0)
        {
            int rc = ACSDBEngine::self()->modifyValidCount(user.Id, user.ValidCount - 1);
            DEBUG("decrease user.ValidCount");
        }

        if (user.Notify)
        {
            user.Similarity = cache->Similarity;
            user.SnapId = snap->Id;
            user.SnapFaceImg = snap->FaceImg;
            user.SnapBgImg = snap->BgImg;
            user.SnapFeature = snap->Feature;
            user.SnapFtVersion = snap->FtVersion;
            user.SnapSFeature = snap->SFeature;

            push(user);
        }
    }
}

#endif
