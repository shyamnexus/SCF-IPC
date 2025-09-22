#include "facealarmmanager.h"

#ifdef _SUPPORT_INT_V3_
#include "bcast_serv.h"
#include "aidbengine.h"

#ifdef _SUPPORT_FTP_
#include "ftpuploader.h"
#endif
#include "alarmmanage.h"
#include "sgdatetime.h"
#ifdef _SUPPORT_CLOUDSTORAGE_
#include "cloudcontroller.h"
#include "cloudpro.h"
#endif
#include "featurecalculator.h"
#include "recordmanage.h"
#include "httpalarmcache.h"
#include "int_analyse.h"
#include "alarmio.h"
#include "log.h"
#include "rs_securec.h"
#include "NewEventAlarm.h"
#include "json_param_manage.h"
#ifdef _SUPPORT_EMAIL_
#include "emailmanage.h"
#endif
#include "disarmmanage.h"
#include "sdkcp_api.h"


#if defined(_SDK_SC338Q_64M_) || defined(_SDK_SC30KQ_128M_) || defined(_SDK_NT98525_)
#define MAX_FACE_COUNT 16
#else
#define MAX_FACE_COUNT 32
#endif

static SGString fileName(const AlarmFaceInfo &fc, const record_time_t &tim)
{
    SGString fName;

    int year = tim.year + 2000;
    int month = tim.month;
    int day = tim.day;
    int hour = tim.hour;
    int minute = tim.minute;
    int sec = tim.second;

    if (fc.Name.isEmpty())
    {
        fName.sprintf("CH%d_%04d_%02d_%02d_%02d%02d%02d.jpg", fc.SnapChn + 1, year, month, day, hour, minute, sec);
    }
    else
    {
        fName.sprintf("%s(CH%d_%04d_%02d_%02d_%02d%02d%02d).jpg", fc.Name.constData(), fc.SnapChn + 1, year, month, day, hour, minute, sec);
    }

    return fName;
}

FaceAlarmManager *FaceAlarmManager::m_pSelf = NULL;

void FaceAlarmManager::Init()
{
    if (m_pSelf)
    {
        return;
    }

    m_pSelf = new FaceAlarmManager;
}

void FaceAlarmManager::reloadGroupInfo()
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
    m_pSelf->m_bReloadLater = true;
    pthread_rwlock_unlock(&m_pSelf->mDataLocker);
}

FaceAlarmManager::FaceAlarmManager() : TaskQueue(MAX_FACE_COUNT + 10), m_bReloadLater(true)
{
    FeatureCalculator::init();

    pthread_rwlock_init(&mDataLocker, NULL);
    mCacheCheckTimer = SoftTimer::newTimer(this);
    mCacheCheckTimer->start(60000, std::bind(&FaceAlarmManager::validateCaches, this));
}

void FaceAlarmManager::loadGroupInfo()
{
    AIDBEngine *pDb = AIDBEngine::self();

    if (!pDb)
        return ;

    SGVector<SharedDLGroup> cfgs(pDb->getFaceGroupConfigs(0x1 << DLDT_Face, false));

    SGVector<AIAlarmGroup *> alarmGrps;
    unsigned int faceVer = SdkCp::GetModelVersion(SdkCp::FR_E);

    bool bNeedUpdateFeature = false;

    for (int ci = 0; ci < cfgs.size(); ci++)
    {
        if (cfgs[ci]->Policy == DLDP_Internal || !cfgs[ci]->GrpSwitch)
        {
            continue;
        }

        AIAlarmGroup *pGrp = new AIAlarmGroup;
        alarmGrps.append(pGrp);
        pGrp->Similarity = 0;
        pGrp->FaceId = -1;
        pGrp->MD5 = SGByteArray();
        pGrp->GrpCfg = cfgs[ci];

        SGList<FeatureInfo> faces(pDb->getFaceFeatures(cfgs[ci]->Id));

        for (int fi = 0; fi < faces.size(); fi++)
        {
            IdentifyFace *pFc = new IdentifyFace;
            pGrp->Faces.append(pFc);
            pFc->Id = faces[fi].Id;
            pFc->MD5 = faces[fi].MD5;
            pFc->Feature = faces[fi].Feature;

            pFc->FtVersion = faces[fi].FtVersion;

            if (pFc->FtVersion != faceVer)
            {
                bNeedUpdateFeature = true;
            }

            SGList<FeatureInfo> &extFaces = faces[fi].ExtraInfo;

            for (int efi = 0; efi < extFaces.size(); efi++)
            {
                IdentifyFace *pEfc = new IdentifyFace;
                pFc->ExtFaces.append(pEfc);
                pEfc->Id = extFaces[efi].Id;
                pEfc->Feature = extFaces[efi].Feature;
                pEfc->FtVersion = extFaces[efi].FtVersion;

                if (pFc->FtVersion != faceVer)
                {
                    bNeedUpdateFeature = true;
                }
            }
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

void FaceAlarmManager::_addFaces(const SGList<SAICamSnapedInfo> &faces, bool bCalcFeature)
{
    for (int i = 0; i < faces.size(); i++)
    {
        TaskInfo *pTask = new TaskInfo;
        pTask->Face = faces[i];
        pTask->bNeedCalcFeature = bCalcFeature;
        TaskQueue::addTask(pTask);
    }
}

void FaceAlarmManager::_addFace(const SAICamSnapedInfo &face, bool bCalcFeature)
{
    TaskInfo *pTask = new TaskInfo;
    pTask->Face = face;
    pTask->bNeedCalcFeature = bCalcFeature;
    TaskQueue::addTask(pTask);
}

RS_FLOAT FaceAlarmManager::_FaceRecogComPare(RS_FLOAT *pfFeatA, RS_U32 u32LensA, RS_FLOAT *pfFeatB, RS_U32 u32LensB)
{
    if (!pfFeatA || !pfFeatB)
    {
        CDEBUG(DBG_COLOR_RED, "Para Error fFeatA=%p, fFeatB=%p", pfFeatA, pfFeatB);
        return -1.0;
    }

    if (u32LensA != u32LensB || u32LensA <= 0)
    {
        CDEBUG(DBG_COLOR_RED, "Input Lens Error u32LensA = %d, u32LensB = %d", u32LensA, u32LensB);
        return -1.0;
    }

    float fComPara = 0;
    for (unsigned int i = 0; i < u32LensA; i++)
    {
        fComPara += pfFeatA[i] * pfFeatB[i];
    }

    if (fComPara >= 0.8)
    {
        fComPara = 1;
    }
    else if (fComPara >= 0.45)
    {
        fComPara = fComPara + 0.2;
    }
    else if (fComPara >= 0.3)
    {
        fComPara = 7 * fComPara / 3 - 0.4;
    }
    else if (fComPara < 0)
    {
        fComPara = 0;
    }

    return fComPara * 100;
}

float FaceAlarmManager::matching(const SharedCArray &f1, const SharedCArray &f2)
{
    const int &ftVerBytes = sizeof(uint32_t);
    int ft1Bytes = f1.size() - ftVerBytes;
    int ft2Bytes = f2.size() - ftVerBytes;

    if (ft1Bytes != ft2Bytes || ft1Bytes == 0)
    {
        return 0;
    }

    int ftDim = ft1Bytes / sizeof(float);
    float *pFt1 = (float *)(f1.data() + ftVerBytes);
    float *pFt2 = (float *)(f2.data() + ftVerBytes);

    RS_FLOAT sRatio = _FaceRecogComPare(pFt1, ftDim, pFt2, ftDim);

    return sRatio;
}

static void featureCalculated(const SAICamSnapedInfo &info, int rc)
{
    FaceAlarmManager::AddFace(info);
}

void FaceAlarmManager::saveFace(const SAISnapCache &fCache)
{
    const SAICamSnapedInfo &sface = fCache->SInfo;

    if (!sface)
    {
        CDEBUG(DBG_COLOR_RED, "Save Face failed, face info is empty!");
        return;
    }

    const SharedDLGroup &grp = fCache->Grp;
    if (!sface->bDisappear || !grp || sface->FaceImg.isEmpty() || sface->Feature.isEmpty() ||
        !grp->GrpSwitch || !grp->AlarmSwitch)
    {
        return;
    }

    AIDBEngine::self()->logFace(fCache);
}

void FaceAlarmManager::processFaceReport(const SAICamSnapedInfo &faceInfo, const AIAlarmGroup &grpInfo)
{
    const AIFaceAttr &attr = faceInfo->FaceAttr;
    AlarmFaceInfo face{};
    face.Id = grpInfo.FaceId;

    if (face.Id >= 0)
    {
        if (!AIDBEngine::self()->getFace(face.Id, face, true))
        {
            return;
        }
    }
    else
    {
        face.GrpId = grpInfo.GrpCfg->Id;
        face.Age = attr.Age >= 0 ? attr.Age : 20;
        face.Sex = attr.Gender == GD_Female ? HST_Woman : HST_Man;
    }

    face.Similarity = grpInfo.Similarity;
    face.SnapChn = faceInfo->Chn;
    record_time_t &stm = faceInfo->StartTime;
    record_time_t &etm = faceInfo->EndTime;
    face.StartTime = AiTools::recTimeToTime_t(stm);
    face.EndTime = AiTools::recTimeToTime_t(etm);
    face.SnapId = faceInfo->Id;
    face.SnapScore = faceInfo->Score;
    face.SnapFaceImg = faceInfo->FaceImg;
    face.SnapBodyImg = faceInfo->BodyImg;
    face.SnapBgImg = faceInfo->BgImg;
    face.SnapFeature = faceInfo->Feature;
    face.SnapFtVersion = faceInfo->FtVersion;
    face.SnapFaceAttr = attr;
    face.SnapBgImgWidth = faceInfo->BgImgWidth;
    face.SnapBgImgHeight = faceInfo->BgImgHeight;
    face.vImageInfo = faceInfo->vImageInfo;

    AIAlarmFaceInfo faceAlarmInfo = std::make_shared<AlarmFaceInfo>(face);
    std::shared_ptr<newAlarmBase> AlarmInfo = std::make_shared<newAlarmFaceInfo>(AIFACE, faceAlarmInfo);
    newEventManage::instance().addAlarm(SUBS_AI_PUSH, AIFACE, AlarmInfo);
}

void FaceAlarmManager::processFaceReport(const SAICamSnapedInfo &faceInfo)
{
    const AIFaceAttr &attr = faceInfo->FaceAttr;
    AlarmFaceInfo face{};
    face.Age = attr.Age >= 0 ? attr.Age : 20;
    face.Sex = attr.Gender == GD_Female ? HST_Woman : HST_Man;
    face.SnapChn = faceInfo->Chn;
    record_time_t &stm = faceInfo->StartTime;
    record_time_t &etm = faceInfo->EndTime;
    face.StartTime = AiTools::recTimeToTime_t(stm);
    face.EndTime = AiTools::recTimeToTime_t(etm);
    face.SnapId = faceInfo->Id;
    face.SnapScore = faceInfo->Score;
    face.SnapFaceImg = faceInfo->FaceImg;
    face.SnapBodyImg = faceInfo->BodyImg;
    face.SnapBgImg = faceInfo->BgImg;
    face.SnapFeature = faceInfo->Feature;
    face.SnapFtVersion = faceInfo->FtVersion;
    face.SnapFaceAttr = attr;
    face.SnapBgImgWidth = faceInfo->BgImgWidth;
    face.SnapBgImgHeight = faceInfo->BgImgHeight;
    face.vImageInfo = faceInfo->vImageInfo;

    AIAlarmFaceInfo faceAlarmInfo = std::make_shared<AlarmFaceInfo>(face);
    std::shared_ptr<newAlarmBase> AlarmInfo = std::make_shared<newAlarmFaceInfo>(AIFACE, faceAlarmInfo);
    newEventManage::instance().addAlarm(SUBS_AI_PUSH, AIFACE, AlarmInfo);
}

void FaceAlarmManager::processFAATAlarm(const SAICamSnapedInfo &info)
{
    if (info->FaceImg.isEmpty() || info->Feature.isEmpty())
    {
        return;
    }

    const AIFaceAttr &attr = info->FaceAttr;

    if (attr.MouthMask >= 0)
    {
        IpcSysJsonPara::_FaceAttribute_Param_t stAttributePm[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_AIFACEATT, stAttributePm);

        if ((stAttributePm[info->Chn].AlarmType == FAAT_NoMask && attr.MouthMask == MM_None) ||
            (stAttributePm[info->Chn].AlarmType == FAAT_WearMask && attr.MouthMask == MM_MaskExist))
        {
            AlarmManage::Instance()->UploadAlarm(ALARM_FD_ATRRIBUTE, true, info->Chn);
        }
    }
}

void FaceAlarmManager::processFRAlarm(const SAICamSnapedInfo &faceInfo, const AIAlarmGroup &GrpInfo)
{
    AlarmFaceInfo face{};
    face.Id = GrpInfo.FaceId;
    if ((face.Id >= 0) && !AIDBEngine::self()->getFace(face.Id, face, true))
    {
        return;
    }

    face.SnapChn = faceInfo->Chn;
    record_time_t &stm = faceInfo->StartTime;
    record_time_t &etm = faceInfo->EndTime;
    face.StartTime = AiTools::recTimeToTime_t(stm);
    face.EndTime = AiTools::recTimeToTime_t(etm);
    face.Similarity = GrpInfo.Similarity;
    face.SnapId = faceInfo->Id;
    face.SnapScore = faceInfo->Score;
    face.SnapFaceImg = faceInfo->FaceImg;
    face.SnapBodyImg = faceInfo->BodyImg;
    face.SnapBgImg = faceInfo->BgImg;
    face.SnapFeature = faceInfo->Feature;
    face.SnapFtVersion = faceInfo->FtVersion;
    face.SnapFaceAttr = faceInfo->FaceAttr;

    if (pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum &&
        CHK_BIT(&GrpInfo.GrpCfg->AlarmOutEnable, faceInfo->Chn))
    {
        
        int s32AlarmOutTime = 10;

        switch (GrpInfo.GrpCfg->AlarmOutTime[faceInfo->Chn])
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
            if (CHK_BIT(&GrpInfo.GrpCfg->AlarmOutLink[faceInfo->Chn], s32Index))
            {
                AlarmIO::Instance()->RemoteCtrlOutput(s32Index, true, s32AlarmOutTime, ALARM_FR);
            }
        }
    }

    if ((-1 != face.Id && !alreadyMatched(face.Id)) || (-1 == face.Id && faceInfo->bDisappear))
    {
        push(face, GrpInfo.GrpCfg, etm);
    }

    if (pIpcJParmManage().getFuncSwitch()->FtpEnable &&
        CHK_BIT(&GrpInfo.GrpCfg->UploadToFtp, faceInfo->Chn))
    {
        const IpcSysJsonPara::NewFtpParam_t *pstFtp = NULL;
        GetStructPtrM(pstFtp, IpcSysJsonPara::NewFtpParam_t, IpcSysJsonPara::TYPE_NETWORK_FTP_NEW);

        if (pstFtp->FtpSwitch && (pstFtp->ReqTypeMask & 0x2) && face.SnapFaceImg.size())
        {
            SGString strPicName(GrpInfo.GrpCfg->Name);
            strPicName += "_";
            strPicName += fileName(face, etm);

			#ifdef _SUPPORT_FTP_
            FtpUploader::Upload(ALARM_FR,
                                face.SnapFaceImg.data(),
                                face.SnapFaceImg.size(),
                                strPicName.toUtf8().constData());
			#endif
        }
    }

    if (pIpcJParmManage().getFuncSwitch()->EmailEnable &&
        CHK_BIT(&GrpInfo.GrpCfg->SendEmail, faceInfo->Chn))
    {
        const IpcSysJsonPara::NewEmailParam_t *pstEmail = NULL;
        GetStructPtrM(pstEmail, IpcSysJsonPara::NewEmailParam_t, IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW);
        if (pstEmail->EmailSwitch && (false == DisarmManage::Instance()->CheckEmail()) &&
            pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_ELM_NORMAL, faceInfo->Chn))
        {
            sendEmail(face, GrpInfo.GrpCfg, etm);
        }
    }

#ifdef _SUPPORT_CLOUDSTORAGE_
    if (pIpcJParmManage().getFuncSwitch()->DropBoxEnable &&
        CHK_BIT(&GrpInfo.GrpCfg->UploadToCloud, faceInfo->Chn))
    {
        const IpcSysJsonPara::NewCloudStorage_t *pstNewCloudStorage = NULL;
        GetStructPtrM(pstNewCloudStorage, IpcSysJsonPara::NewCloudStorage_t, IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW);
        if (pstNewCloudStorage->CloudEnable &&
            CloudController::current()->canUpload() &&
            face.SnapFaceImg.size() && pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_CLD_NORMAL, faceInfo->Chn))
        {
            CloudPro::instance()->write(faceInfo->Chn, face.SnapFaceImg.data(), face.SnapFaceImg.size());
        }
    }
#endif
}

int FaceAlarmManager::processTask(Task *t)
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

    const SAICamSnapedInfo &sInfo = pTask->Face;

    if (pTask->bNeedCalcFeature)
    {
        FeatureCalculator::calcFeature(pTask->Face, featureCalculated);
        return 1;
    }

    if (!sInfo)
    {
        return 1;
    }

    DEBUG("[CH%d] Add face, Id = %d, type = %d, bDisappear = %d",
          sInfo->Chn + 1, sInfo->Id, sInfo->PicType, sInfo->bDisappear);

    int taskCnt = sgMax(taskCount(), mFaces.size());
    RS_U64 rfId = keyOf(sInfo);
    SAISnapCache fCache = mFaces.value(rfId, SAISnapCache());

    if (sInfo->bDisappear)
    {
        mFaceEndSecs[rfId] = time(NULL);
    }

    if (!fCache)
    {
        if (taskCnt > MAX_FACE_COUNT)
        {
            validateCaches();
            CDEBUG(DBG_COLOR_YELLOW, "taskCnt = %d reach max, mFaces.size() = %d", taskCnt, mFaces.size());
            return 1;
        }

        fCache = std::make_shared<AISnapCache>();
        fCache->SInfo = sInfo;

        if (!sInfo->bDisappear)
        {
            mFaces.insert(rfId, fCache);
        }
    }
    else
    {
        SAICamSnapedInfo &fSInfo = fCache->SInfo;
        fSInfo->bDisappear = sInfo->bDisappear;
        fSInfo->Score = sInfo->Score;
        copyIfValid(sInfo->FaceAttr, fSInfo->FaceAttr);

        if (mFaceEndSecs.end() != mFaceEndSecs.find(rfId))
        {
            sInfo->bDisappear = true;
            CDEBUG(DBG_COLOR_YELLOW, "[CH%d] Add face, Id = %d, type = %d", sInfo->Chn + 1, sInfo->Id, sInfo->PicType);
        }

        if (sInfo->bDisappear)
        {
            mFaces.remove(rfId);
        }
    }

    fCache->LastTime = time(NULL);

    SAICamSnapedInfo &sface = fCache->SInfo;

    bool bNeedCompare = false;

    if (sInfo->FaceImg.size())
    {
        if (taskCnt <= MAX_FACE_COUNT)
        {
            if (sInfo->Feature.isEmpty())
            {
                FeatureCalculator::featureOfImage(sInfo->FaceImg, sInfo->Feature, sInfo->FtVersion);
            }

            if (sInfo->Feature.size() > 0)
            {
                bNeedCompare = true;
                sface->FaceImg = sInfo->FaceImg;
                sface->Feature = sInfo->Feature;
                sface->FtVersion = sInfo->FtVersion;

                if (sInfo->BodyImg.size())
                {
                    sface->BodyImg = sInfo->BodyImg;
                }

                if (sInfo->BgImg.size())
                {
                    sface->BgImg = sInfo->BgImg;
                }
            }
        }
        else
        {
            validateCaches();
        }
    }

    sface->EndTime = sInfo->EndTime;

    if (bNeedCompare)
    {
        pthread_rwlock_rdlock(&mDataLocker);

        SharedCArray &feature = sface->Feature;
        RS_U32 ftVersion = sface->FtVersion;
        SG_UNUSED(ftVersion)
        AIAlarmGroup *pAlarmGrp = NULL;
        float maxSimilarity = -1;

        for (int gi = 0; gi < mGroups.size(); gi++)
        {
             
            if (mGroups[gi]->GrpCfg->Policy == DLDP_Unknown)
            {
                pAlarmGrp = mGroups[gi];
                continue;
            }

            SGByteArray md5;
            RS_S64 fId = -1;
            float fs = -1;
            SGVector<IdentifyFace *> &fcs = mGroups[gi]->Faces;

             
            for (int fi = 0; fi < fcs.size(); fi++)
            {
                float fsRatio = 0;
                if (fcs[fi]->FtVersion == ftVersion)
                {
                    fsRatio = matching(fcs[fi]->Feature, feature);
                }

                SGVector<IdentifyFace *> &efcs = fcs[fi]->ExtFaces;

                for (int efi = 0; efi < efcs.size(); efi++)
                {
                    float efsRatio = 0;
                    if (efcs[efi]->FtVersion == ftVersion)
                    {
                        efsRatio = matching(efcs[efi]->Feature, feature);
                    }

                     
                    if (efsRatio > fsRatio)
                    {
                        fsRatio = efsRatio;
                    }
                }

                 
                if (fsRatio > fs)
                {
                    fs = fsRatio;
                    fId = fcs[fi]->Id;
                    md5 = fcs[fi]->MD5;
                }
            }

            mGroups[gi]->FaceId = fId;    
            mGroups[gi]->Similarity = fs; 
            mGroups[gi]->MD5 = md5;

            if (fs > maxSimilarity)
            {
                maxSimilarity = fs;
            }
        }

        float similarity = -1;
        int grpIdx = -1;

         
        for (int gi = 0; gi < mGroups.size(); gi++)
        {
             
            if (mGroups[gi] == pAlarmGrp)
            {
                continue;
            }

            AIAlarmGroup *pGrp = mGroups[gi];

             
            if (pGrp->Similarity < pGrp->GrpCfg->Similarity)
            {
                continue;
            }

            if (pGrp->Similarity <= similarity)
            {
                continue;
            }

            grpIdx = gi;
            similarity = pGrp->Similarity;
        }

        bool bStranger = false;
        if (grpIdx < 0)
        {
            bStranger = true;
        }

        if (bStranger)
        {
            if (!pAlarmGrp || maxSimilarity >= pAlarmGrp->GrpCfg->Similarity)
            {
                pAlarmGrp = NULL;
            }
        }
        else
        {
            pAlarmGrp = mGroups[grpIdx];
        }

        if (pAlarmGrp)
        {
            AIAlarmGroup alarmGrp(*pAlarmGrp);
            alarmGrp.Faces.clear();
            fCache->Grp = alarmGrp.GrpCfg;
            fCache->Id = alarmGrp.FaceId;
            fCache->UUId = alarmGrp.MD5;

            pthread_rwlock_unlock(&mDataLocker);

            if (pTask->Face->FaceImg.isEmpty() || pTask->Face->Feature.isEmpty())
            {
                return 1;
            }

             
            processFaceReport(pTask->Face, alarmGrp);

             
            bool bOnSchedule = pIpcJParmManage().GetTimeScheduleVaule(alarmGrp.GrpCfg->Id, IpcSysJsonPara::JST_ALM_FR, pTask->Face->Chn);
            if (bOnSchedule && alarmGrp.GrpCfg->AlarmSwitch &&
                sg_bit_isset(&alarmGrp.GrpCfg->ChnSwitch, pTask->Face->Chn))
            {
                processFRAlarm(pTask->Face, alarmGrp);
            }

            DEBUG("maxSimilarity:%f, similarity:%f, grpId:%lld, faceId:%lld",
                  maxSimilarity, similarity, alarmGrp.GrpCfg->Id, alarmGrp.FaceId);
        }
        else
        {
            pthread_rwlock_unlock(&mDataLocker);

            if (pTask->Face->FaceImg.isEmpty() || mGroups.size() != 0)
            {
                return 1;
            }

             
            processFaceReport(pTask->Face);
        }
    }

     
    const IpcSysJsonPara::PDFDCCParam_t *pstFDParam = NULL;
    GetStructPtrM(pstFDParam, IpcSysJsonPara::PDFDCCParam_t, IpcSysJsonPara::TYPE_ALARM_FD);
    IpcSysJsonPara::_FaceAttribute_Param_t *pstAttributePm = NULL;
    GetStructPtrM(pstAttributePm, IpcSysJsonPara::_FaceAttribute_Param_t, IpcSysJsonPara::TYPE_AIFACEATT);

    if (CIntelligent::Instance()->IsChnSupportIntType(sInfo->Chn, E_INT_CONTROL_FR) &&
        pstFDParam[sInfo->Chn].pdfd.isEnableAttribute && pstAttributePm[sInfo->Chn].AlarmType)
    {
        processFAATAlarm(pTask->Face);
    }

    saveFace(fCache);

    return 1;
}

void FaceAlarmManager::taskDroped(Task *t)
{
    TaskInfo *pTask = static_cast<TaskInfo *>(t);

    if (pTask->bNeedCalcFeature)
    {
        CDEBUG(DBG_COLOR_RED, "pTask->bNeedCalcFeature droped!");
        return;
    }

    SAICamSnapedInfo &info = pTask->Face;

    if (!info)
    {
        return;
    }

    DEBUG("chn%d, Id:%u, FaceImg:%d, Feature:%d, FtVersion:%#x droped!",
          info->Chn, info->Id, info->FaceImg.size(), info->Feature.size(), info->FtVersion);
}

void FaceAlarmManager::copyIfValid(const AIFaceAttr &from, AIFaceAttr &to)
{
    if (from.Gender >= 0)
    {
        to.Gender = from.Gender;
    }

    if (from.Age >= 0)
    {
        to.Age = from.Age;
    }

    if (from.Expression >= 0)
    {
        to.Expression = from.Expression;
    }

    if (from.Beauty >= 0)
    {
        to.Beauty = from.Beauty;
    }

    if (from.Race >= 0)
    {
        to.Race = from.Race;
    }

    if (from.GlassType >= 0)
    {
        to.GlassType = from.GlassType;
    }

    if (from.MouthMask >= 0)
    {
        to.MouthMask = from.MouthMask;
    }
}

void FaceAlarmManager::sendEmail(const AlarmFaceInfo &fc, const SharedDLGroup &grpCfg, const record_time_t &tim)
{
#ifdef _SUPPORT_EMAIL_
    SGByteArray fName(fileName(fc, tim).toUtf8());

    EmailManage::AlarmInfo_S stAlarmInfo{};
    stAlarmInfo.s32Chn = fc.SnapChn;
    stAlarmInfo.eType = ALARM_FR;
    stAlarmInfo.stTime.year = tim.year + 2000;
    stAlarmInfo.stTime.month = tim.month;
    stAlarmInfo.stTime.day = tim.day;
    stAlarmInfo.stTime.hour = tim.hour;
    stAlarmInfo.stTime.minute = tim.minute;
    stAlarmInfo.stTime.second = tim.second;
    stAlarmInfo.sObjName = fc.Name.isEmpty() ? "" : fc.Name.constData();
    stAlarmInfo.sGrpName = grpCfg ? grpCfg->Name : "";
    stAlarmInfo.stGrpImgInfo.sName = fName.constData();
    stAlarmInfo.stGrpImgInfo.vData.resize(fc.SnapFaceImg.size(), 0);
    rs_memcpy_s(stAlarmInfo.stGrpImgInfo.vData.data(), stAlarmInfo.stGrpImgInfo.vData.size(),
                fc.SnapFaceImg.data(), fc.SnapFaceImg.size());

    EmailManage::Instance()->AddAlarmEmail(stAlarmInfo);
#endif
}

void FaceAlarmManager::push(const AlarmFaceInfo &fc, const SharedDLGroup &grpCfg, const record_time_t &tim)
{
    ALARM_INFO_S stFaceGrpAlarmInfo{};
    stFaceGrpAlarmInfo.AlarmType = FACE_GROUP_ALARM_REPORT_E;
    stFaceGrpAlarmInfo.AlarmTime.year = tim.year + 2000;
    stFaceGrpAlarmInfo.AlarmTime.month = tim.month;
    stFaceGrpAlarmInfo.AlarmTime.day = tim.day;
    stFaceGrpAlarmInfo.AlarmTime.hour = tim.hour;
    stFaceGrpAlarmInfo.AlarmTime.minute = tim.minute;
    stFaceGrpAlarmInfo.AlarmTime.second = tim.second;
    stFaceGrpAlarmInfo.FaceGrpAlarm.u32ChannelBit = (1 << fc.SnapChn);
    rs_memcpy_s(stFaceGrpAlarmInfo.FaceGrpAlarm.grpName, sizeof(stFaceGrpAlarmInfo.FaceGrpAlarm.grpName),
                grpCfg->Name, sizeof(stFaceGrpAlarmInfo.FaceGrpAlarm.grpName));
    if (fc.Name.size())
    {
        rs_memcpy_s(stFaceGrpAlarmInfo.FaceGrpAlarm.faceName, sizeof(stFaceGrpAlarmInfo.FaceGrpAlarm.faceName),
                    fc.Name.constData(), (fc.Name.size() > sizeof(stFaceGrpAlarmInfo.FaceGrpAlarm.faceName)) ? sizeof(stFaceGrpAlarmInfo.FaceGrpAlarm.faceName) : fc.Name.size());
        printf("\033[1m\033[36;40m<%s>(%d)  grpCfg->Name:%s fc.Name.constData():%s  fc.Name.size():%d \033[0m\n", __func__, __LINE__, grpCfg->Name, fc.Name.constData(), fc.Name.size());
    }
    newEventManage::instance().WriteAlarmIntoList(stFaceGrpAlarmInfo);
}

void FaceAlarmManager::validateCaches()
{
    RS_U64 curSecs = time(NULL);

    for (auto fcIter = mFaces.begin(); fcIter != mFaces.end(); ++fcIter)
    {
        const SAISnapCache &sfc = fcIter.value();
        RS_U64 key = keyOf(sfc->SInfo);

        auto endIter = mFaceEndSecs.find(key);
        if (endIter == mFaceEndSecs.end())
        {
            RS_S64 elapsedSecs = sgAbs(curSecs - sfc->LastTime);
            if (elapsedSecs < 60)
            {
                continue;
            }

            CDEBUG(DBG_COLOR_RED, "[CH%d] Face[%d] lost more than %lld seconds, force to end it",
                   sfc->SInfo->Chn + 1, sfc->SInfo->Id, elapsedSecs);
        }

        sfc->SInfo->bDisappear = true;
        saveFace(sfc);
        fcIter = mFaces.erase(fcIter);
    }

    if (mFaceEndSecs.size() > 2 * MAX_FACE_COUNT)
    {
        for (auto iter = mFaceEndSecs.begin(); iter != mFaceEndSecs.end(); ++iter)
        {
            RS_U64 elapsedSecs = sgAbs(curSecs - iter.value());
            if (elapsedSecs < 60)
            {
                continue;
            }

            iter = mFaceEndSecs.erase(iter);
        }

        DEBUG("mFaceEndSecs.size() = %d", mFaceEndSecs.size());
    }

    if (mMatchedFaces.size() > 0)
    {
        for (auto it = mMatchedFaces.begin(); it != mMatchedFaces.end(); it++)
        {
            RS_U64 elapsedSecs = sgAbs(curSecs - it.value());
            if (elapsedSecs < 60)
            {
                continue;
            }

            it = mMatchedFaces.erase(it);
        }

        DEBUG("mMatchedFaces.size() = %d", mMatchedFaces.size());
    }
}

bool FaceAlarmManager::alreadyMatched(RS_U64 faceId)
{
    auto it = mMatchedFaces.find(faceId);
    if (it == mMatchedFaces.end())
    {
        mMatchedFaces.insert(faceId, time(NULL));
        return false;
    }

    RS_U64 curSecs = time(NULL);
    if (sgAbs(curSecs - it.value()) >= 60)
    {
        *it = curSecs;
        return false;
    }
    return true;
}

#endif
