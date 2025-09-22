#ifdef _SUPPORT_INT_V3_

#include "int_analyse.h"
#include "intelligent.h"
#include "statisticsmanager.h"
#include "facealarmmanager.h"
#include "aidbengine.h"
#include "acsdbengine.h"
#include "aiobjalarmmanager.h"
#include "faceattendancemanager.h"
#include "platealarmmanager.h"
#include "json_param_manage.h"
#include "RSFrame.h"
#include "comm_def.h"
#include "RSNetProtocol.h"
#include "pub_intelligent.h"

extern std::map<unsigned int, const boost::shared_ptr<rs_buffer::asyn_read>> g_syncReaderId[MAX_CHN_NUM];
extern std::map<unsigned int, const boost::shared_ptr<rs_buffer::sync_write>> g_syncWriterId[MAX_CHN_NUM];

void CIntAnalyse::StreamMsgReport(const unsigned char u8Chn, const int s32ReportType, const void *pData, const int s32DataSize)
{
    if (!pData || (s32DataSize <= 0) || (u8Chn < 0) || (u8Chn >= MAX_CHN_NUM))
    {
        CDEBUG(DBG_COLOR_RED, "Param err: [CH%d], s32DataSize = %d", u8Chn + 1, s32DataSize);
        return;
    }

    m_MsgReportLock[u8Chn].lock();

    RSFrameHead stFrameHead{};
    stFrameHead.FrameTag = RSFrameTag;
    stFrameHead.ReportHead.ReportType = s32ReportType;
    stFrameHead.Channel = u8Chn;
    stFrameHead.FrameNo = m_u32MsgReportFrameNo[u8Chn]++;
    stFrameHead.FrameType = RSIFrame;
    stFrameHead.FrameSize = s32DataSize;

    std::vector<hl::buffer_view> bv;
    bv.reserve(2);
    bv.push_back(hl::buffer_view(&stFrameHead, sizeof(RSFrameHead)));
    bv.push_back(hl::buffer_view(pData, stFrameHead.FrameSize));

    g_syncWriterId[u8Chn][MENC_TYPE_INTELLIGENT_SNAP]->write(bv.data(), bv.size());

    /*
 
 
 
     */
    stFrameHead.FrameNo = m_u32MsgReportFrameNo[u8Chn]++;
    stFrameHead.FrameType = RSPFrame;
    stFrameHead.FrameSize = 0;

    bv.clear();
    bv.push_back(hl::buffer_view(&stFrameHead, sizeof(RSFrameHead)));

    g_syncWriterId[u8Chn][MENC_TYPE_INTELLIGENT_SNAP]->write(bv.data(), bv.size());

    m_MsgReportLock[u8Chn].unlock();
}


void CIntAnalyse::HeartBeatThread()
{
    
    std::set<unsigned char> SupportChn;
    for (unsigned char u8Chn = 0; u8Chn < MAX_CHN_NUM; u8Chn++)
    {
        if (CIntelligent::Instance()->IsChnSupportIntType(u8Chn))
        {
            SupportChn.insert(u8Chn);
        }
    }

    std::vector<char> vHeartData(8, 0x0);
    prctl(PR_SET_NAME, (unsigned long)"HeartBeatThread", 0, 0, 0);

    while (m_bHeartBeatThreadRun)
    {
        for (const auto &pair : SupportChn)
        {
            CIntAnalyse::Instance()->StreamMsgReport(pair, SRT_Heart, vHeartData.data(), vHeartData.size());
        }

        sleep(3);
    }
}

CIntAnalyse::ReadIntMsgReport::ReadIntMsgReport(unsigned char u8Chn)
{
    if (g_syncReaderId[u8Chn].end() != g_syncReaderId[u8Chn].find(MENC_TYPE_INTELLIGENT_SNAP))
    {
        g_syncReaderId[u8Chn][MENC_TYPE_INTELLIGENT_SNAP]->read(std::bind(&CIntAnalyse::ReadIntMsgReport::ReadDataCb,
                                                                          this, u8Chn, std::placeholders::_1));
    }
}

void CIntAnalyse::ReadIntMsgReport::ReadDataCb(unsigned char u8Chn, const rs_buffer::weak_buffer &wb)
{
    Lock.lock();

    rs_buffer::shared_buffer sb = wb;

    if (sb.data())
    {
        RSFrameHead *pstRsFrameHead = (RSFrameHead *)sb.data();

        if (pstRsFrameHead && (pstRsFrameHead->FrameType == RSIFrame) &&
            ((pstRsFrameHead->ReportHead.ReportType == SRT_AISnapPicture) ||
             (pstRsFrameHead->ReportHead.ReportType == SRT_CrossCount) ||
             (pstRsFrameHead->ReportHead.ReportType == SRT_HeatMap)))
        {
            
            
            if ((u64TotalCacheSize >= 5 * 1024 * 1024) || (lstIntMsg.size() >= 100))
            {
                CDEBUG(DBG_COLOR_YELLOW, "[CH%d] u64TotalCacheSize = %llu, lstIntMsg.size() = %d",
                       u8Chn + 1, u64TotalCacheSize, lstIntMsg.size());

                u64TotalCacheSize = 0;
                lstIntMsg.clear();
            }

            u64TotalCacheSize += (sizeof(RSFrameHead) + pstRsFrameHead->FrameSize);
            lstIntMsg.push_back(sb);
        }
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "[CH%d] Null point", u8Chn + 1);
    }

    g_syncReaderId[u8Chn][MENC_TYPE_INTELLIGENT_SNAP]->read(std::bind(&CIntAnalyse::ReadIntMsgReport::ReadDataCb,
                                                                      this, u8Chn, std::placeholders::_1));

    Lock.unlock();
}



void CIntAnalyse::AnalyseMsgThread(unsigned char u8Chn)
{
    std::string sThreadName = GetChannelStr(u8Chn) + std::string("_IntAnalyse");
    prctl(PR_SET_NAME, (unsigned long)sThreadName.c_str(), 0, 0, 0);

    ReadIntMsgReport stReadIntMsgReport(u8Chn);

    while (m_bAnalyseMsgThreadRun[u8Chn])
    {
        rs_buffer::shared_buffer sb;

        stReadIntMsgReport.Lock.lock();
        if (false == stReadIntMsgReport.lstIntMsg.empty())
        {
            sb = std::move(stReadIntMsgReport.lstIntMsg.front());
            stReadIntMsgReport.lstIntMsg.pop_front();

            if (sb.data())
            {
                RSFrameHead *pstFrameHead = (RSFrameHead *)sb.data();
                stReadIntMsgReport.u64TotalCacheSize -= (sizeof(RSFrameHead) + pstFrameHead->FrameSize);
            }
        }
        stReadIntMsgReport.Lock.unlock();

        if (sb.data())
        {
            RSFrameHead *pstFrameHead = (RSFrameHead *)sb.data();
            const void *pvData = (unsigned char *)sb.data() + sizeof(RSFrameHead);

            switch (pstFrameHead->ReportHead.ReportType)
            {
            case SRT_AISnapPicture:
                CIntAnalyse::Instance()->AnalyseAiSnapData(pvData, pstFrameHead->FrameSize, pstFrameHead->Channel);
                break;
            case SRT_CrossCount:
                CIntAnalyse::Instance()->AnalyseAiCcData(pvData, pstFrameHead->FrameSize, pstFrameHead->Channel);
                break;
            case SRT_HeatMap:
                CIntAnalyse::Instance()->AnalyseAiHmData(pvData, pstFrameHead->FrameSize, pstFrameHead->Channel);
                break;
            }
        }

        usleep(100000);
    }
}


void CIntAnalyse::Init()
{
    if (m_bInit || (0 == CIntelligent::Instance()->HasChnSupportAiInt()))
    {
        return;
    }

    
    if (pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
    {
#if defined(__PLATFORM_NT9856X__)
        AIObjAlarmManager::Init();
#elif defined(__PLATFORM_NT9853X__)
        if (pIpcJParmManage().getFuncSwitch()->DoorBellFlag)
        {
            ACSDBEngine::create();
            FaceAlarmManager::Init();
            ACSDBEngine::self()->init();
        }
        else
#endif
        {
            AIDBEngine::create();
            StatisticsManager::init();
            if (!pIpcJParmManage().getFuncSwitch()->CGJFlag)
            {
                FaceAlarmManager::Init();
            }
            AIObjAlarmManager::Init();
            AIDBEngine::self()->init();
            PlateAlarmManager::init();
        }

        
        for (unsigned char u8Chn = 0; u8Chn < MAX_CHN_NUM; u8Chn++)
        {
            if (false == CIntelligent::Instance()->IsChnSupportAiInt(u8Chn))
            {
                continue;
            }

            if ((m_bAnalyseMsgThreadRun[u8Chn] == false) &&
                (false == m_AnalyseMsgThreadObj[u8Chn].joinable()))
            {
                m_bAnalyseMsgThreadRun[u8Chn] = true;
                m_AnalyseMsgThreadObj[u8Chn] = std::thread(&CIntAnalyse::AnalyseMsgThread, this, u8Chn);
                m_AnalyseMsgThreadObj[u8Chn].detach();
            }
        }
    }

    
    if ((m_bHeartBeatThreadRun == false) &&
        (false == m_HeartBeatThreadObj.joinable()))
    {
        m_bHeartBeatThreadRun = true;
        m_HeartBeatThreadObj = std::thread(&CIntAnalyse::HeartBeatThread, this);
        m_HeartBeatThreadObj.detach();
    }

    m_bInit = true;
    DEBUG("ok");
}

unsigned char CIntAnalyse::AnalysePicType(unsigned char u8Type, unsigned char u8Func)
{
    unsigned char u8PicType = ACPT_Count;

    if (u8Func == ACPT_AI) // FD、PD
    {
        if (u8Type == 6)
        {
            u8PicType = ACPT_NonVehicle;
        }
        else if (u8Type == 7)
        {
            u8PicType = ACPT_LicensePlate;
        }
        else
        {
            u8PicType = u8Type; // ACPT_Face、ACPT_HumanBody、ACPT_Vehicle
        }
    }
    else if (u8Func == ACPT_AIPID) // PID
    {
        if (u8Type == 3)
        {
            u8PicType = ACPT_PIDHumanBody;
        }
        else if (u8Type == 4)
        {
            u8PicType = ACPT_PIDVehicle;
        }
        else if (u8Type == 5)
        {
            u8PicType = ACPT_PIDNonVehicle;
        }
    }
    else if (u8Func == ACPT_AILCD) // LCD
    {
        if (u8Type == 3)
        {
            u8PicType = ACPT_LCDHumanBody;
        }
        else if (u8Type == 4)
        {
            u8PicType = ACPT_LCDVehicle;
        }
        else if (u8Type == 5)
        {
            u8PicType = ACPT_LCDNonVehicle;
        }
    }
    else if (u8Func == ACPT_AIIntrusion)
    {
        if (u8Type == 3)
        {
            u8PicType = ACPT_IntrusionHumanBody;
        }
        else if (u8Type == 4)
        {
            u8PicType = ACPT_IntrusionVehicle;
        }
        else if (u8Type == 5)
        {
            u8PicType = ACPT_IntrusionNonVehicle;
        }
    }
    else if (u8Func == ACPT_AIRegionEntrance)
    {
        if (u8Type == 3)
        {
            u8PicType = ACPT_RegionEntranceHumanBody;
        }
        else if (u8Type == 4)
        {
            u8PicType = ACPT_RegionEntranceVehicle;
        }
        else if (u8Type == 5)
        {
            u8PicType = ACPT_RegionEntranceNonVehicle;
        }
    }
    else if (u8Func == ACPT_AIRegionExiting)
    {
        if (u8Type == 3)
        {
            u8PicType = ACPT_RegionExitingHumanBody;
        }
        else if (u8Type == 4)
        {
            u8PicType = ACPT_RegionExitingVehicle;
        }
        else if (u8Type == 5)
        {
            u8PicType = ACPT_RegionExitingNonVehicle;
        }
    }
    else if (u8Func == ACPT_AIMULTITYPE)
    {
        if (u8Type == 8)
        {
            u8PicType = ACPT_MULTITYPE;
        } 
    }
    return u8PicType;
}

void CIntAnalyse::AnalyseAiSnapData(const void *data, size_t size, int chn)
{
    if ((unsigned int)sizeof(UINT) > size)
    {
        return;
    }

    rsPictureHeadInfo_t *pHead = (rsPictureHeadInfo_t *)data;
    unsigned int uitmpRdLen = pHead->StructSize;

    rsPictureHeadInfo_t *tmppHead = (rsPictureHeadInfo_t *)data; 
    tmppHead->pictureNum = 1;

    if (uitmpRdLen > size)
    {
        return;
    }
    char *pStart = (char *)data + pHead->StructSize;

     
    if (pHead->version < 2)
    {
        return;
    }

    SGList<SAICamSnapedInfo> faces;
    SGList<SAICamSnapedInfo> objects;
    SGList<SAICamSnapedInfo> plates;

    int faceCnt = pHead->background ? pHead->pictureNum - 1 : pHead->pictureNum;

    for (int i = 0; i < faceCnt; i++)
    {
        SAICamSnapedInfo info = boost::make_shared<AICamSnapedInfo>();

        if (uitmpRdLen + sizeof(UINT) > size)
        {
            return;
        }

        /*
 
 
 
         */
        UINT structSize = 0;
        rs_memcpy_s(&structSize, sizeof(structSize), pStart, sizeof(structSize));

        rsPictureInfo_t pic, tmPicInfo;
        rs_memcpy_s(&pic, sizeof(rsPictureInfo_t), pStart, sgMin((unsigned int)sizeof(pic), structSize));

        
        rs_memcpy_s(&tmPicInfo, sizeof(rsPictureInfo_t), pStart, sgMin((unsigned int)sizeof(tmPicInfo), structSize));
        tmPicInfo.picSize[0] = 0;
        tmPicInfo.picSize[1] = 0;
        tmPicInfo.backgroundBytes = 0;
        tmPicInfo.backgroundHeight = 0;
        tmPicInfo.backgroundWidth = 0;
        info->vImageInfo.resize(tmppHead->StructSize + tmPicInfo.StructSize);
        rs_memcpy_s(info->vImageInfo.data(), tmppHead->StructSize, tmppHead, tmppHead->StructSize);
        rs_memcpy_s(info->vImageInfo.data() + tmppHead->StructSize, tmPicInfo.StructSize, &tmPicInfo, tmPicInfo.StructSize);

        uitmpRdLen += pic.StructSize;

        if (uitmpRdLen > size)
        {
            return;
        }

         
        if ((pic.type == ACPT_Face) && (pic.featureBytes == 0))
        {
            continue;
        }

        pStart += pic.StructSize;

        info->Chn = chn;
        info->Id = pic.Id;
        BYTE picType = AnalysePicType(pic.type, pic.function);
        info->PicType = picType;
        info->bDisappear = pic.detecState == 2;
        info->Score = pic.score;
        TimeTypeSwitch(&pic.startTime, &info->StartTime);
        TimeTypeSwitch(&pic.endTime, &info->EndTime);
        if (pHead->version >= 7)
        {
            info->BgImgWidth = pic.backgroundWidth;
            info->BgImgHeight = pic.backgroundHeight;
        }

        if (info->EndTime.datetime == 0)
        {
            info->EndTime = info->StartTime;
        }

        bool bFaceImg = picType == ACPT_Face;
        bool bBodyImg = picType == ACPT_HumanBody || picType == ACPT_PIDHumanBody || picType == ACPT_LCDHumanBody ||
                        picType == ACPT_IntrusionHumanBody || picType == ACPT_RegionEntranceHumanBody || picType == ACPT_RegionExitingHumanBody ||
                        picType == ACPT_MULTITYPE;
        bool bCarImg = picType == ACPT_Vehicle || picType == ACPT_NonVehicle ||
                       picType == ACPT_PIDVehicle || picType == ACPT_PIDNonVehicle ||
                       picType == ACPT_LCDVehicle || picType == ACPT_LCDNonVehicle ||
                       picType == ACPT_IntrusionVehicle || picType == ACPT_IntrusionNonVehicle ||
                       picType == ACPT_RegionEntranceVehicle || picType == ACPT_RegionEntranceNonVehicle ||
                       picType == ACPT_RegionExitingVehicle || picType == ACPT_RegionExitingNonVehicle;
        bool bPlateImg = picType == ACPT_LicensePlate;

        int img0Size = pic.picSize[0];

        if (img0Size > 0)
        {
            uitmpRdLen += img0Size;

            if (uitmpRdLen > size)
            {
                return;
            }

            if (bFaceImg)
            {
                info->FaceImg.resize(img0Size);
                rs_memcpy_s(info->FaceImg.data(), info->FaceImg.size(), pStart, img0Size);
            }
            else if (bBodyImg)
            {
                info->BodyImg.resize(img0Size);
                rs_memcpy_s(info->BodyImg.data(), info->BodyImg.size(), pStart, img0Size);
            }
            else if (bCarImg)
            {
                info->CarImg.resize(img0Size);
                rs_memcpy_s(info->CarImg.data(), info->CarImg.size(), pStart, img0Size);
            }
            else if (bPlateImg)
            {
                info->PlateImg.resize(img0Size);
                rs_memcpy_s(info->PlateImg.data(), info->PlateImg.size(), pStart, img0Size);
            }

            pStart += img0Size;
        }

        int img1Size = pic.picSize[1];

        if (img1Size > 0)
        {
            uitmpRdLen += img1Size;

            if (uitmpRdLen > size)
            {
                return;
            }

            if (bFaceImg)
            {
                info->BodyImg.resize(img1Size);
                rs_memcpy_s(info->BodyImg.data(), info->BodyImg.size(), pStart, img1Size);
            }

            pStart += img1Size;
        }

        
        if ((img0Size <= 0) && (img1Size <= 0))
        {
            return;
        }

        if (pHead->version >= 3)
        {
            int ftSize = pic.featureBytes;

            if (ftSize > 0)
            {
                uitmpRdLen += ftSize;

                if (uitmpRdLen > size)
                {
                    return;
                }

                if (bFaceImg)
                {
                    info->FtVersion = pic.featrueVersion;
                    info->Feature.resize(sizeof(uint32_t) + ftSize);
                    rs_memcpy_s(info->Feature.data(), info->Feature.size(), &info->FtVersion, sizeof(uint32_t));
                    rs_memcpy_s(info->Feature.data() + sizeof(uint32_t), ftSize, pStart, ftSize);
                    info->vImageInfo.resize(tmppHead->StructSize + tmPicInfo.StructSize + ftSize);
                    rs_memcpy_s(info->vImageInfo.data() + tmppHead->StructSize + tmPicInfo.StructSize, ftSize, pStart, ftSize);
                }
                else if (bPlateImg)
                {
                    info->FtVersion = pic.featrueVersion;
                    info->Feature.resize(ftSize + 1);
                    rs_memcpy_s(info->Feature.data(), info->Feature.size(), pStart, ftSize);
                    info->vImageInfo.resize(tmppHead->StructSize + tmPicInfo.StructSize + info->Feature.size());
                    rs_memcpy_s(info->vImageInfo.data() + tmppHead->StructSize + tmPicInfo.StructSize, info->Feature.size(), pStart, ftSize);
                    info->Feature.data()[ftSize] = 0;
                }

                pStart += ftSize;
            }
        }

        if (pHead->version >= 4)
        {
            int bgSize = pic.backgroundBytes;
            if (bgSize > 0)
            {
                uitmpRdLen += bgSize;
                if (uitmpRdLen > size)
                {
                    return;
                }

                bool bIsObj = picType == ACPT_HumanBody ||
                              picType == ACPT_Vehicle ||
                              picType == ACPT_NonVehicle;

                bool bIsExObj = picType == ACPT_PIDHumanBody ||
                                picType == ACPT_PIDVehicle ||
                                picType == ACPT_PIDNonVehicle ||
                                picType == ACPT_LCDHumanBody ||
                                picType == ACPT_LCDVehicle ||
                                picType == ACPT_LCDNonVehicle ||
                                picType == ACPT_IntrusionHumanBody ||
                                picType == ACPT_IntrusionVehicle ||
                                picType == ACPT_IntrusionNonVehicle ||
                                picType == ACPT_RegionEntranceHumanBody ||
                                picType == ACPT_RegionEntranceVehicle ||
                                picType == ACPT_RegionEntranceNonVehicle ||
                                picType == ACPT_RegionExitingHumanBody ||
                                picType == ACPT_RegionExitingVehicle ||
                                picType == ACPT_RegionExitingNonVehicle ||
                                picType == ACPT_MULTITYPE;

                bool bIsPlate = picType == ACPT_LicensePlate;

                if ((picType == ACPT_Face) || bIsObj || bIsPlate)
                {
                    info->BgImg.resize(bgSize);
                    rs_memcpy_s(info->BgImg.data(), info->BgImg.size(), pStart, bgSize);
                }
                else if (bIsExObj)
                {
                    info->BgImg.resize(bgSize);
                    rs_memcpy_s(info->BgImg.data(), info->BgImg.size(), pStart, bgSize);

                     
                    if (picType == ACPT_PIDHumanBody || picType == ACPT_LCDHumanBody || picType == ACPT_IntrusionHumanBody ||
                        picType == ACPT_RegionEntranceHumanBody || picType == ACPT_RegionExitingHumanBody)
                    {
                        info->BodyImg.resize(bgSize);
                        rs_memcpy_s(info->BodyImg.data(), info->BodyImg.size(), pStart, bgSize);
                    }
                    else
                    {
                        info->CarImg.resize(bgSize);
                        rs_memcpy_s(info->CarImg.data(), info->CarImg.size(), pStart, bgSize);
                    }
                }

                pStart += bgSize;
            }
        }

        if (pHead->version >= 5 && pic.attrType == 1)
        {
            const rsPictureInfo_t::rsAttriInfo_u::rsFaceAttriInfo_t &fAttr = pic.AttriInfo.FaceAttriInfo;
            AIFaceAttr &iAttr = info->FaceAttr;
            iAttr.Age = fAttr.age;
            iAttr.Beauty = fAttr.beauty;
            iAttr.Expression = fAttr.express;
            iAttr.Gender = fAttr.gender;
            iAttr.GlassType = fAttr.glass;
            iAttr.MouthMask = fAttr.mask;
            iAttr.Race = fAttr.race;
        }

        if (picType == ACPT_Face)
        {
            if (info->Feature.size())
            {
                faces.append(info);
            }
        }
        else if (picType == ACPT_LicensePlate)
        {
            plates.append(info);
        }
        else
        {
            objects.append(info);
        }
    }

    if (pHead->background)
    {
        if (uitmpRdLen + sizeof(UINT) > size)
        {
            return;
        }

        UINT structSize = 0;
        rs_memcpy_s(&structSize, sizeof(structSize), pStart, sizeof(structSize));

        rsPictureInfo_t pic;
        rs_memcpy_s(&pic, sizeof(rsPictureInfo_t), pStart, sgMin((unsigned int)sizeof(pic), structSize));

        uitmpRdLen += pic.StructSize;

        if (uitmpRdLen > size)
        {
            return;
        }

        pStart += pic.StructSize;
        int bgImgSize = pic.picSize[0];

        if (bgImgSize > 0)
        {
            uitmpRdLen += bgImgSize;

            if (uitmpRdLen > size)
            {
                return;
            }

            SharedCArray bgImg;
            bgImg.resize(bgImgSize);
            rs_memcpy_s(bgImg.data(), bgImg.size(), pStart, bgImgSize);

            for (int i = 0; i < faces.size(); i++)
            {
                if (faces[i]->BgImg.isEmpty())
                {
                    faces[i]->BgImg = bgImg;
                }
            }

            for (int i = 0; i < objects.size(); i++)
            {
                if (objects[i]->BgImg.isEmpty())
                {
                    objects[i]->BgImg = bgImg;
                }
            }
        }
    }

    if (faces.size())
    {
        FaceAlarmManager::AddFaces(faces);
    }

    if (objects.size())
    {
        AIObjAlarmManager::AddObjects(objects);
    }

    if (plates.size())
    {
        PlateAlarmManager::AddPlates(plates);
    }
}

void CIntAnalyse::AnalyseAiCcData(const void *data, size_t size, int chn)
{
    const char *pas8Start = (char *)data;
    const char *pas8End = (char *)data + size;
    char *pas8CurPos = (char *)pas8Start;

    if (pas8CurPos + sizeof(UINT) > pas8End)
    {
        return;
    }

    rsCrossHeadInf *pstHead = (rsCrossHeadInf *)pas8CurPos;
    pas8CurPos += pstHead->structSize;

    if (pas8CurPos > pas8End)
    {
        return;
    }

    for (int i = 0; i < (int)pstHead->objNum; i++)
    {
        if (pas8CurPos + sizeof(UINT) > pas8End)
        {
            break;
        }

        rsCrossObjInf *pstCcInfo = (rsCrossObjInf *)pas8CurPos;
        pas8CurPos += pstCcInfo->structSize;

        if (pas8CurPos > pas8End)
        {
            break;
        }

        StatisticsManager::self()->addCcData(chn, SGDateTime::currentDateTime(), pstCcInfo->objType, pstCcInfo->inNum, pstCcInfo->outNum);
    }
}

void CIntAnalyse::AnalyseAiHmData(const void *data, size_t size, int chn)
{
    const char *pas8Start = (char *)data;
    const char *pas8End = (char *)data + size;

    char *pas8CurPos = (char *)pas8Start;
    if (pas8CurPos + sizeof(UINT) > pas8End)
    {
        return;
    }

    rsHeatHeadInf *pstHead = (rsHeatHeadInf *)pas8CurPos;
    pas8CurPos += pstHead->structSize;
    if (pas8CurPos > pas8End)
    {
        return;
    }

    for (int i = 0; i < (int)pstHead->mapNum; i++)
    {
        if (pas8CurPos + sizeof(UINT) > pas8End)
        {
            break;
        }

        rsHeatMapInf *pstMapInfo = (rsHeatMapInf *)pas8CurPos;
        pas8CurPos += sizeof(rsHeatMapInf);
        if (pas8CurPos > pas8End)
        {
            break;
        }

        if (pas8CurPos + pstMapInfo->mapLens > pas8End)
        {
            break;
        }

        SGVector<char> map(pstMapInfo->mapLens);
        rs_memcpy_s(map.data(), map.size(), pas8CurPos, map.size());

        StatisticsManager::self()->addHeatMap(chn, SGDateTime::currentDateTime(),
                                              pstMapInfo->objType, pstMapInfo->objNum,
                                              pstMapInfo->mapSize.w, pstMapInfo->mapSize.h,
                                              pstMapInfo->dataType, map);

        pas8CurPos += pstMapInfo->mapLens;
    }
}

#endif
