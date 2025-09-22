#ifdef _SUPPORT_THERMAL_

#include "thermalfunc.h"
#include "thermalmanage.h"
#include "int_thermal.h"
#include "mainthread.h"
#include "json_param_manage.h"
#include "opencv2/opencv.hpp"
#include "sgfontmetrics.h"
#include "alarmmanage.h"
 static int ExchangePseudoColorType(int s32Type)
{
    if (s32Type == 0)
        return seint::COLORMAP_whitehot;
    else if (s32Type == 1)
        return seint::COLORMAP_org_blackhot;
    else if (s32Type == 2)
        return seint::COLORMAP_org_rainbow;
    else if (s32Type == 3)
        return seint::COLORMAP_icefire;
    else if (s32Type == 4)
        return seint::COLORMAP_redhot;
    else if (s32Type == 5)
        return seint::COLORMAP_greenhot;
    else if (s32Type == 6)
        return seint::COLORMAP_fuse1;
    else if (s32Type == 7)
        return seint::COLORMAP_fuse2;
    else if (s32Type == 8)
        return seint::COLORMAP_ironred1;
    else if (s32Type == 9)
        return seint::COLORMAP_ironred2;
    else if (s32Type == 10)
        return seint::COLORMAP_deepbrown;
    else if (s32Type == 11)
        return seint::COLORMAP_org_iron;
    else if (s32Type == 12)
        return seint::COLORMAP_org_lava;
    else if (s32Type == 13)
        return seint::COLORMAP_org_rainbowHC;
    else if (s32Type == 14)
        return seint::COLORMAP_deepblue;
    else
        CDEBUG(DBG_COLOR_RED, "Not match %d", s32Type);

    return seint::COLORMAP_whitehot;
}
 static void MediaImgToIntImg(const RS_VIDEO_FRAME_INFO_S &stMediaImg, seint::IntImg &stIntImg)
{
    stIntImg.type = seint::INT_IMAGE_TYPE_YUV420SP;

#if defined(__PLATFORM_NT9852X__)
    stIntImg.width = stMediaImg.stHdFrame.pw[0];
    stIntImg.height = stMediaImg.stHdFrame.ph[0];
    stIntImg.phy[0] = stMediaImg.stHdFrame.phy_addr[0];
    stIntImg.phy[1] = stMediaImg.stHdFrame.phy_addr[1];
    stIntImg.phy[2] = stMediaImg.stHdFrame.phy_addr[2];
    stIntImg.stride[0] = stMediaImg.stHdFrame.loff[0];
    stIntImg.stride[1] = stMediaImg.stHdFrame.loff[1];
    stIntImg.stride[2] = stMediaImg.stHdFrame.loff[2];
#elif defined(__PLATFORM_MTK_SSC379G__)
    stIntImg.width = stMediaImg.stVFrame.stImg.w;
    stIntImg.height = stMediaImg.stVFrame.stImg.h;
    stIntImg.phy[0] = stMediaImg.stVFrame.stImg.phyAddr[0];
    stIntImg.phy[1] = stMediaImg.stVFrame.stImg.phyAddr[1];
    stIntImg.phy[2] = stMediaImg.stVFrame.stImg.phyAddr[2];
    stIntImg.stride[0] = stMediaImg.stVFrame.stImg.u32Stride[0];
    stIntImg.stride[1] = stMediaImg.stVFrame.stImg.u32Stride[1];
    stIntImg.stride[2] = stMediaImg.stVFrame.stImg.u32Stride[2];
#endif
}

ThermalFunc::ProcFrame::ProcFrame()
{
    u8FireDetTimes = 0;
    const float fBaseTemp[21] = {150, 145, 140, 130, 120,
                                 110, 105, 100, 95.5, 90,
                                 81, 75.5, 74, 71, 68,
                                 65, 62, 60, 55.5, 52.5,
                                 49};
    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 21; j++)
        {
            fFireAlarmTemp[i][j] = Thermal::ConvertTempUnit(fBaseTemp[j], Thermal::CELCIUS_E, (Thermal::TempUnit_E)i);
        }
    }

#ifdef __PLATFORM_MTK_SSC379G__
    bVifToNucThreadRun = true;
    VifToNucThreadObj = std::thread(&ThermalFunc::ProcFrame::VifToNucThread, this);
#endif

    bEnableOptics = false;
    bThreadRun = true;
    ThreadObj = std::thread(&ThermalFunc::ProcFrame::ProcFrameThread, this);

    CDEBUG(DBG_COLOR_GREEN, "Start ProcFrame");
}

ThermalFunc::ProcFrame::~ProcFrame()
{
    bThreadRun = false;
    ThreadObj.join();

#ifdef __PLATFORM_MTK_SSC379G__
    bVifToNucThreadRun = false;
    VifToNucThreadObj.join();
#endif

    CDEBUG(DBG_COLOR_PURPLE, "Stop ProcFrame");
}
 void ThermalFunc::ProcFrame::ImageProc(const RS_VIDEO_FRAME_INFO_S &stOpticsFrame,
                                       const RS_VIDEO_FRAME_INFO_S &stThermalFrame,
                                       const int &s32OpticsImgVirAddr, const int &s32ThermalImgVirAddr)
{
    const IpcSysJsonPara::ThermalCameraParam_t *pstTempCamera = NULL;
    GetStructPtrM(pstTempCamera, IpcSysJsonPara::ThermalCameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_TEMR_CAMERA);
    const IpcSysJsonPara::ColorParam_t *pstColorParam = NULL;
    GetStructPtrM(pstColorParam, IpcSysJsonPara::ColorParam_t, IpcSysJsonPara::TYPE_RECORD_COLOR);
    const IpcSysJsonPara::FireDetectionParam_t *pstFireParam = NULL;
    GetStructPtrM(pstFireParam, IpcSysJsonPara::FireDetectionParam_t, IpcSysJsonPara::TYPE_ALARM_FIRE);

    seint::RectRegionInfo stFireRect{};
     if (s32ThermalImgVirAddr && pstFireParam->ChnSwitch &&
        pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_FIRE, 1))
    {
        const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
        GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);

        auto iter = ThermalFunc::Instance()->m_mapMeasureResult.find(GLOBAL_MEASURERULE_ID);
        if ((iter != ThermalFunc::Instance()->m_mapMeasureResult.end()) &&
            (iter->second.fMaxValue >= fFireAlarmTemp[pstMeasureParam->TempUnit][pstFireParam->Sensitive / 5]))
        {
            
            if (++u8FireDetTimes >= 5)
            {
                AlarmManage::Instance()->UploadAlarm(ALARM_FIREDETECTION, true, 1);

                seint::FirePoint stFirePoint{};
                stFirePoint.thresh = 0.8;

                
                
#if defined(__PLATFORM_NT9852X__)
                const IpcSysJsonPara::CameraParam_t *pstCameraParam = NULL;
                GetStructPtrM(pstCameraParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
                stFirePoint.point.x = pstCameraParam[1].Mirror ? (1 - iter->second.stMaxPos.fX) : iter->second.stMaxPos.fX;
                stFirePoint.point.y = pstCameraParam[1].Flip ? (1 - iter->second.stMaxPos.fY) : iter->second.stMaxPos.fY;
#elif defined(__PLATFORM_MTK_SSC379G__)
                stFirePoint.point.x = iter->second.stMaxPos.fX;
                stFirePoint.point.y = iter->second.stMaxPos.fY;
#endif

                seint::IntImg stIntImg{};
                MediaImgToIntImg(stThermalFrame, stIntImg);
                stIntImg.vir[0] = (char *)s32ThermalImgVirAddr;

                if (0 != seint::rectPointRegion(intfbuf::to_in(std::move(stIntImg)), intfbuf::to_in(std::move(stFirePoint)), stFireRect))
                {
                    CDEBUG(DBG_COLOR_RED, "seint::rectPointRegion failed");
                }
            }
            else
            {
                AlarmManage::Instance()->UploadAlarm(ALARM_FIREDETECTION, false, 1);
            }
        }
        else
        {
            u8FireDetTimes = 0;
            AlarmManage::Instance()->UploadAlarm(ALARM_FIREDETECTION, false, 1);
        }
    }

    
    if (s32ThermalImgVirAddr && (pstTempCamera->EnhanceRegional != 8))
    {
        
        seint::IntImg stImg{};
        MediaImgToIntImg(stThermalFrame, stImg);
        stImg.vir[0] = (char *)s32ThermalImgVirAddr;

        seint::ThermRect stThermRect{};
        switch (pstTempCamera->EnhanceRegional)
        {
        case 0: 
            stThermRect = {(int)stImg.width * 3 / 8, (int)stImg.height * 3 / 8, (int)stImg.width * 5 / 8, (int)stImg.height * 5 / 8};
            break;
        case 1: 
            stThermRect = {(int)stImg.width / 4, (int)stImg.height / 4, (int)stImg.width * 3 / 4, (int)stImg.height * 3 / 4};
            break;
        case 2: 
            stThermRect = {(int)stImg.width / 8, (int)stImg.height / 8, (int)stImg.width * 7 / 8, (int)stImg.height * 7 / 8};
            break;
        case 3: 
            stThermRect = {0, (int)stImg.height * 2 / 3, (int)stImg.width, (int)stImg.height};
            break;
        case 4: 
            stThermRect = {0, (int)stImg.height / 3, (int)stImg.width, (int)stImg.height * 2 / 3};
            break;
        case 5: 
            stThermRect = {0, 0, (int)stImg.width, (int)stImg.height / 3};
            break;
        case 6: 
        {
            Size_t stOsdBaseImageSize{};
            CMediaManage::Instance()->GetOsdBaseImageSize(stOsdBaseImageSize);

            stThermRect = {(int)stImg.width * pstTempCamera->CustomEnhanceRect.X / stOsdBaseImageSize.w,
                           (int)stImg.height * pstTempCamera->CustomEnhanceRect.Y / stOsdBaseImageSize.h,
                           (int)stImg.width * (pstTempCamera->CustomEnhanceRect.X + pstTempCamera->CustomEnhanceRect.Width) / stOsdBaseImageSize.w,
                           (int)stImg.height * (pstTempCamera->CustomEnhanceRect.Y + pstTempCamera->CustomEnhanceRect.Height) / stOsdBaseImageSize.h};
        }
        break;
        case 7: 
            stThermRect = {0, 0, (int)stImg.width, (int)stImg.height};
            break;
        default:
            CDEBUG(DBG_COLOR_RED, "Not match %d", pstTempCamera->EnhanceRegional);
            break;
        }

        
        if ((stThermRect.x1 != stThermRect.x2) && (stThermRect.y1 != stThermRect.y2) &&
            (0 != seint::thermSharp(intfbuf::to_in(std::move(stImg)), intfbuf::to_in(std::move(stThermRect)))))
        {
            CDEBUG(DBG_COLOR_RED, "seint::thermSharp failed");
        }
    }

    
    if (s32ThermalImgVirAddr && (pstColorParam[1].Palette != 0))
    {
        ThermalFunc::Instance()->ExchangePseudoColor((char *)s32ThermalImgVirAddr, stThermalFrame);
    }

    
    if (s32OpticsImgVirAddr && s32ThermalImgVirAddr &&
        (pstTempCamera->Fusiontype == 1))
    {
        
        seint::IntImg stOpticsImg{};
        MediaImgToIntImg(stOpticsFrame, stOpticsImg);
        stOpticsImg.vir[0] = (char *)s32OpticsImgVirAddr;

        seint::IntImg stThermalImg{};
        MediaImgToIntImg(stThermalFrame, stThermalImg);
        stThermalImg.vir[0] = (char *)s32ThermalImgVirAddr;

        
        seint::MergeCtrl stMergParam{(float)pstTempCamera->ImageFusionRatio / 100, (float)pstTempCamera->EdgeFusionRatio / 100};
        if (0 != seint::thermMerg(intfbuf::to_in(std::move(stOpticsImg)),
                                  intfbuf::to_in(std::move(stThermalImg)),
                                  intfbuf::to_in(std::move(stMergParam))))
        {
            CDEBUG(DBG_COLOR_RED, "seint::thermMerg failed");
        }
    }

    
    if (s32ThermalImgVirAddr && stFireRect.rect.width && stFireRect.rect.height)
    {
        seint::IntImg stIntImg{};
        MediaImgToIntImg(stThermalFrame, stIntImg);
        stIntImg.vir[0] = (char *)s32ThermalImgVirAddr;

        if (0 != seint::rectPointDraw(intfbuf::to_in(std::move(stIntImg)), intfbuf::to_in(std::move(stFireRect))))
        {
            CDEBUG(DBG_COLOR_RED, "seint::rectPointDraw failed");
        }
    }
}


void ThermalFunc::ProcFrame::ProcFrameThread()
{
    prctl(PR_SET_NAME, (unsigned long)"ThermalProcFrameThread", 0, 0, 0);

    
    OsdType_E eOsdType = OSD_TYPE_MAX;
#ifdef _SUPPORT_PIC_PRIVACY_
    eOsdType = OSD_CHN_PRIVACY_PIC;
#endif
    const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
    GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);

    
    Rect_t stOpticsRect{};
    if ((pstOsdParam[0][eOsdType].OSDSwitch == 0) && (pstOsdParam[1][eOsdType].OSDSwitch == 0))
    {
        const IpcSysJsonPara::ThermalCameraParam_t *pstTempCamera = NULL;
        GetStructPtrM(pstTempCamera, IpcSysJsonPara::ThermalCameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_TEMR_CAMERA);
        if (pstTempCamera->Fusiontype == 1)
        {
            bEnableOptics = true;
            stOpticsRect = ThermalFunc::Instance()->GetImgFusionPos({1280, 960});
        }
    }

#if defined(__PLATFORM_NT9852X__)
    int s32GetFrameResult = 0, s32OpticsImgVirAddr = 0, s32ThermalImgVirAddr = 0;
    unsigned long long u64LastAutoGainFrameTime = 0;
    RS_VIDEO_FRAME_INFO_S stOpticsFrame{}, stThermalFrame{};

    
    if (bEnableOptics && (RS_SUCCESS != CIntfMedia::Instance()->StartImgFusion(0, MENC_TYPE_BIGSTREAM, stOpticsRect)))
    {
        CDEBUG(DBG_COLOR_RED, "[CH1] StartImgFusion failed");
    }
    if (RS_SUCCESS != CIntfMedia::Instance()->StartImgFusion(1, MENC_TYPE_BIGSTREAM, {0, 0, 256, 192}))
    {
        CDEBUG(DBG_COLOR_RED, "[CH2] StartImgFusion failed");
    }

    while (bThreadRun)
    {
        
        usleep(20 * 1000);

        s32GetFrameResult = 0;
        s32OpticsImgVirAddr = 0;
        s32ThermalImgVirAddr = 0;

        do
        {
            
            if (bEnableOptics)
            {
                if (RS_SUCCESS != CIntfMedia::Instance()->GetVpssChnFrame(0, MENC_TYPE_BIGSTREAM, stOpticsFrame, 500, RS_TRUE))
                {
                    CDEBUG(DBG_COLOR_RED, "[CH1] GetVpssChnFrame failed");
                    break;
                }
                SET_BIT_UNINT(&s32GetFrameResult, 0);

                CIntfMedia::Instance()->NtMemAddTrans(stOpticsFrame, s32OpticsImgVirAddr, RS_TRUE);
                if (s32OpticsImgVirAddr == 0)
                {
                    CDEBUG(DBG_COLOR_RED, "NtMemAddTrans failed, blk = %llx, w = %u, h = %u",
                           stOpticsFrame.stHdFrame.blk, stOpticsFrame.stHdFrame.dim.w, stOpticsFrame.stHdFrame.dim.h);
                    break;
                }
            }

            if (RS_SUCCESS != CIntfMedia::Instance()->GetVpssChnFrame(1, MENC_TYPE_SMALLSTREAM, stThermalFrame, 500, RS_TRUE))
            {
                CDEBUG(DBG_COLOR_RED, "[CH2] GetVpssChnFrame failed");
                break;
            }
            SET_BIT_UNINT(&s32GetFrameResult, 1);

            CIntfMedia::Instance()->NtMemAddTrans(stThermalFrame, s32ThermalImgVirAddr, RS_TRUE);
            if (s32ThermalImgVirAddr == 0)
            {
                CDEBUG(DBG_COLOR_RED, "NtMemAddTrans failed, blk = %llx, w = %u, h = %u",
                       stThermalFrame.stHdFrame.blk, stThermalFrame.stHdFrame.dim.w, stThermalFrame.stHdFrame.dim.h);
                break;
            }

            
            const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
            GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);
            if ((pstMeasureParam->GainMode == 2) &&
                (stThermalFrame.stHdFrame.timestamp - u64LastAutoGainFrameTime >= 3000000))
            {
                Thermal::FrameInfo_S stFrameInfo{};
                stFrameInfo.u32Width = stThermalFrame.stHdFrame.dim.w;
                stFrameInfo.u32Height = stThermalFrame.stHdFrame.dim.h;
                stFrameInfo.u32DataSize = stFrameInfo.u32Width * stFrameInfo.u32Height * 3 / 2;
                stFrameInfo.pu8Data = (unsigned char *)s32ThermalImgVirAddr;
                Thermal::SendFrame(stFrameInfo);

                u64LastAutoGainFrameTime = stThermalFrame.stHdFrame.timestamp;
            }

            
            
            ImageProc(stOpticsFrame, stThermalFrame,
                      (pstOsdParam[0][eOsdType].OSDSwitch || pstOsdParam[1][eOsdType].OSDSwitch) ? 0 : s32OpticsImgVirAddr,
                      pstOsdParam[1][eOsdType].OSDSwitch ? 0 : s32ThermalImgVirAddr);

            
            if (RS_SUCCESS != CIntfMedia::Instance()->NtMemFlush(stThermalFrame, s32ThermalImgVirAddr))
            {
                CDEBUG(DBG_COLOR_RED, "NtMemFlush failed, vir = %x, w = %u, h = %u",
                       s32ThermalImgVirAddr, stThermalFrame.stHdFrame.dim.w, stThermalFrame.stHdFrame.dim.h);
            }

            
            usleep(10 * 1000);

            
            if (RS_SUCCESS != CIntfMedia::Instance()->SendImgFusionFrame(1, stThermalFrame))
            {
                CDEBUG(DBG_COLOR_RED, "[CH2] SendImgFusionFrame failed");
            }
        } while (0);

        
        if (s32OpticsImgVirAddr)
        {
            if (RS_SUCCESS != CIntfMedia::Instance()->NtMemFreeAdd(stOpticsFrame, s32OpticsImgVirAddr))
            {
                CDEBUG(DBG_COLOR_RED, "NtMemFreeAdd failed, vir = %x, w = %u, h = %u",
                       s32OpticsImgVirAddr, stOpticsFrame.stHdFrame.dim.w, stOpticsFrame.stHdFrame.dim.h);
            }

            s32OpticsImgVirAddr = 0;
        }
        if (s32ThermalImgVirAddr)
        {
            if (RS_SUCCESS != CIntfMedia::Instance()->NtMemFreeAdd(stThermalFrame, s32ThermalImgVirAddr))
            {
                CDEBUG(DBG_COLOR_RED, "NtMemFreeAdd failed, vir = %x, w = %u, h = %u",
                       s32ThermalImgVirAddr, stThermalFrame.stHdFrame.dim.w, stThermalFrame.stHdFrame.dim.h);
            }

            s32ThermalImgVirAddr = 0;
        }

        
        if (CHK_BIT_UNINT(&s32GetFrameResult, 0) &&
            (RS_SUCCESS != CIntfMedia::Instance()->FreeVpssChnFrame(0, MENC_TYPE_BIGSTREAM, stOpticsFrame, 500, RS_TRUE)))
        {
            CDEBUG(DBG_COLOR_RED, "[CH1] FreeVpssChnFrame failed");
        }
        if (CHK_BIT_UNINT(&s32GetFrameResult, 1) &&
            (RS_SUCCESS != CIntfMedia::Instance()->FreeVpssChnFrame(1, MENC_TYPE_SMALLSTREAM, stThermalFrame, 500, RS_TRUE)))
        {
            CDEBUG(DBG_COLOR_RED, "[CH2] FreeVpssChnFrame failed");
        }
    }

    
    if (bEnableOptics && (RS_SUCCESS != CIntfMedia::Instance()->StopImgFusion(0, MENC_TYPE_BIGSTREAM)))
    {
        CDEBUG(DBG_COLOR_RED, "StopImgFusion ch0 failed");
    }
    if (RS_SUCCESS != CIntfMedia::Instance()->StopImgFusion(1, MENC_TYPE_BIGSTREAM))
    {
        CDEBUG(DBG_COLOR_RED, "StopImgFusion ch1 failed");
    }
#elif defined(__PLATFORM_MTK_SSC379G__)
    
    if (bEnableOptics && (RS_SUCCESS != CIntfMedia::Instance()->ThermalStartGetFusionFrame(stOpticsRect)))
    {
        CDEBUG(DBG_COLOR_RED, "ThermalStartGetFusionFrame failed");
    }

    RS_VIDEO_FRAME_INFO_S stThermalIspOutputFrame{}, stThermalIntFrame{},
        stThermalSclFrame{}, stOpticsFrame{};

    while (bThreadRun)
    {
        
        
        if (RS_SUCCESS != CIntfMedia::Instance()->ThermalGetIspOutputChnFrame(stThermalIspOutputFrame))
        {
            CDEBUG(DBG_COLOR_RED, "[CH2] ThermalGetIspOutputChnFrame failed");
        }
        else if (stThermalIspOutputFrame.stVFrame.stImg.pVirAddr[0] == NULL)
        {
            CDEBUG(DBG_COLOR_RED, "pVirAddr is null");
        }
        else
        {
            if (RS_SUCCESS != CIntfMedia::Instance()->ThermalGetSclInputChnFrame(stThermalIntFrame, stThermalSclFrame))
            {
                CDEBUG(DBG_COLOR_RED, "[CH2] ThermalGetSclInputChnFrame failed");
            }
            else if (stThermalSclFrame.stVFrame.stImg.pVirAddr[0] == NULL)
            {
                CDEBUG(DBG_COLOR_RED, "pVirAddr is null");
            }
            else
            {
                
                if (stThermalIntFrame.stVFrame.stImg.pVirAddr[0])
                {
                    rs_memcpy_s(stThermalIntFrame.stVFrame.stImg.pVirAddr[0], stThermalIntFrame.stVFrame.stImg.u32BufSize,
                                stThermalIspOutputFrame.stVFrame.stImg.pVirAddr[0], stThermalIspOutputFrame.stVFrame.stImg.u32BufSize);
                }

                rs_memcpy_s(stThermalSclFrame.stVFrame.stImg.pVirAddr[0], stThermalSclFrame.stVFrame.stImg.u32BufSize,
                            stThermalIspOutputFrame.stVFrame.stImg.pVirAddr[0], stThermalIspOutputFrame.stVFrame.stImg.u32BufSize);

                
                if (bEnableOptics)
                {
                    if (RS_SUCCESS != CIntfMedia::Instance()->ThermalGetFusionFrame(stOpticsFrame))
                    {
                        CDEBUG(DBG_COLOR_RED, "ThermalGetFusionFrame failed");
                    }
                    else if (stOpticsFrame.stVFrame.stImg.pVirAddr[0] == NULL)
                    {
                        CDEBUG(DBG_COLOR_RED, "pVirAddr is null");
                    }
                }

                
                ImageProc(stOpticsFrame, stThermalSclFrame,
                          (int)stOpticsFrame.stVFrame.stImg.pVirAddr[0],
                          (int)stThermalSclFrame.stVFrame.stImg.pVirAddr[0]);

                if (bEnableOptics && (RS_SUCCESS != CIntfMedia::Instance()->ThermalFreeFusionFrame()))
                {
                    CDEBUG(DBG_COLOR_RED, "ThermalFreeFusionFrame failed");
                }
            }

            if (RS_SUCCESS != CIntfMedia::Instance()->ThermalPutSclInputChnFrame(stThermalIntFrame, stThermalSclFrame))
            {
                CDEBUG(DBG_COLOR_RED, "ThermalPutSclInputChnFrame failed");
            }
        }

        if (RS_SUCCESS != CIntfMedia::Instance()->ThermalFreeIspOutputChnFrame())
        {
            CDEBUG(DBG_COLOR_RED, "[CH2] ThermalFreeIspOutputChnFrame failed");
        }
    }

    
    if (bEnableOptics && (RS_SUCCESS != CIntfMedia::Instance()->ThermalStopGetFusionFrame()))
    {
        CDEBUG(DBG_COLOR_RED, "ThermalStopGetFusionFrame failed");
    }
#endif
}

#ifdef __PLATFORM_MTK_SSC379G__

void ThermalFunc::ProcFrame::VifToNucThread()
{
    prctl(PR_SET_NAME, (unsigned long)"ThermalVifToNucThread", 0, 0, 0);

    RS_VIDEO_FRAME_INFO_S stThermalVifFrame{};
    std::vector<unsigned char> vFrameData(256 * 192 * 2, 0);

    Thermal::FrameInfo_S stFrameInfo{};
    stFrameInfo.u32Width = 256;
    stFrameInfo.u32Height = 192;
    stFrameInfo.u32DataSize = vFrameData.size();
    stFrameInfo.pu8Data = vFrameData.data();

    while (bVifToNucThreadRun)
    {
        
        if (RS_SUCCESS != CIntfMedia::Instance()->ThermalGetVifOutputChnFrame(1, u64SidebandMsg, stThermalVifFrame))
        {
            CDEBUG(DBG_COLOR_RED, "[CH2] ThermalGetVifOutputChnFrame failed");
            usleep(10 * 1000);
            continue;
        }

        if (stThermalVifFrame.stVFrame.stImg.pVirAddr[0] == NULL)
        {
            CDEBUG(DBG_COLOR_RED, "pVirAddr is null");
        }
        else
        {
            
            unsigned char *pu8VifData = (unsigned char *)stThermalVifFrame.stVFrame.stImg.pVirAddr[0];
            for (int h = 0; h < 192; h++)
            {
                for (int w = 0; w < 256; w++)
                {
                    unsigned char *pu8A = stFrameInfo.pu8Data + h * 512 + w * 2;
                    unsigned char *pu8B = pu8VifData + (h + 8) * 528 + (w + 2) * 2;
                    *pu8A = *pu8B;
                    *(pu8A + 1) = *(pu8B + 1);
                }
            }

            stFrameInfo.u32Seq = stThermalVifFrame.u64FrameNum;
            stFrameInfo.u64Pts = stThermalVifFrame.stVFrame.u64pts;
            stFrameInfo.u32VTemp = (pu8VifData[106665] << 8) & 0xFF00 | pu8VifData[106664]; // 106664 = 202 * 528 + 4 * 2

            
            Thermal::SendFrame(stFrameInfo);
        }

        
        if (RS_SUCCESS != CIntfMedia::Instance()->ThermalFreeVifOutputChnFrame(1))
        {
            CDEBUG(DBG_COLOR_RED, "[CH2] ThermalFreeVifOutputChnFrame failed");
        }
    }
}



void ThermalFunc::ProcFrame::SendFrameToIsp(const Thermal::FrameInfo_S &stFrameInfo)
{
    if ((stFrameInfo.pu8Data == NULL) || (stFrameInfo.u32DataSize == 0))
    {
        CDEBUG(DBG_COLOR_RED, "Data invaild");
        return;
    }

    
    RS_VIDEO_FRAME_INFO_S stThermalIspInputFrame{};

    if (RS_SUCCESS != CIntfMedia::Instance()->ThermalGetIspInputChnFrame(stThermalIspInputFrame))
    {
        CDEBUG(DBG_COLOR_RED, "[CH2] ThermalGetIspInputChnFrame failed");
    }
    else if (stThermalIspInputFrame.stVFrame.stImg.pVirAddr[0] == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "pVirAddr is null");
    }
    else
    {
        rs_memcpy_s(stThermalIspInputFrame.stVFrame.stImg.pVirAddr[0], stThermalIspInputFrame.stVFrame.stImg.u32BufSize,
                    stFrameInfo.pu8Data, stFrameInfo.u32DataSize);
    }

    if (RS_SUCCESS != CIntfMedia::Instance()->ThermalPutIspInputChnFrame(u64SidebandMsg, stThermalIspInputFrame))
    {
        CDEBUG(DBG_COLOR_RED, "ThermalPutIspInputChnFrame failed");
    }
}
#endif

ThermalFunc::DrawOsd::DrawOsd()
{
    ConfigOsdInfo();

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        eCurSnapRes[s32Chn] = MediaManage::MediaSnapResolutuonConfig(s32Chn, MENC_TYPE_SNAP);
    }

    bThreadRun = true;
    ThreadObj = std::thread(&ThermalFunc::DrawOsd::DrawOsdThread, this);

    CDEBUG(DBG_COLOR_GREEN, "Start DrawOsd");
}

ThermalFunc::DrawOsd::~DrawOsd()
{
    bThreadRun = false;
    ThreadObj.join();

    CDEBUG(DBG_COLOR_PURPLE, "Stop DrawOsd");
}
 Resolution_E ThermalFunc::DrawOsd::GetStreamCurRes(int s32Chn, int s32StreamType)
{
    if (s32StreamType == MENC_TYPE_BIGSTREAM)
    {
        const IpcSysJsonPara::MainStreamParam_t *pstMainStream = NULL;
        GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);
        return (Resolution_E)pstMainStream[s32Chn].Resolution;
    }
    else if (s32StreamType == MENC_TYPE_SMALLSTREAM)
    {
        const IpcSysJsonPara::SubStreamParam_t *pstSubStream = NULL;
        GetStructPtrM(pstSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
        return (Resolution_E)pstSubStream[s32Chn].Resolution;
    }
    else if (s32StreamType == MENC_TYPE_MOBILESTREAM)
    {
        const IpcSysJsonPara::MobileStreamParam_t *pstMobileStream = NULL;
        GetStructPtrM(pstMobileStream, IpcSysJsonPara::MobileStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MOBILE);
        return pstMobileStream[1].VideoSwtich ? (Resolution_E)pstMobileStream[s32Chn].Resolution : RES_MAX;
    }
    else if (s32StreamType == MENC_TYPE_SNAP)
    {
        return eCurSnapRes[s32Chn];
    }

    return RES_MAX;
}
 void ThermalFunc::DrawOsd::HandleSnapResChange(int s32Chn, Resolution_E eRes)
{
    if (eCurSnapRes[s32Chn] != eRes)
    {
        CDEBUG(DBG_COLOR_YELLOW, "[CH%d] Resolution change %d -> %d", s32Chn + 1, eCurSnapRes[s32Chn], eRes);

        eCurSnapRes[s32Chn] = eRes;

#ifdef __PLATFORM_NT9852X__
#else
        DrawMeasureRule(s32Chn, MENC_TYPE_SNAP, eRes);
        DrawMeasureResult(s32Chn, MENC_TYPE_SNAP, eRes);

        if (s32Chn == 1)
        {
            DrawBar(MENC_TYPE_SNAP, eRes);
        }
#endif
    }
}

#ifdef __PLATFORM_NT9852X__

void ThermalFunc::DrawOsd::ConfigOsdInfo()
{
    const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
    GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);

    bool bMeasureRuleEnable = false;

    for (int i = 0; i < MAX_MEASUREMENT_RULE_NUM; i++)
    {
        if (pstMeasureParam->RuleInfo[i].RuleSwitch != 1)
        {
            continue;
        }

        if (pstMeasureParam->RuleInfo[i].RuleType == 0) 
        {
            if ((pstMeasureParam->RuleInfo[i].RulePos[0].x == -1) ||
                (pstMeasureParam->RuleInfo[i].RulePos[0].y == -1))
            {
                continue;
            }
        }
        else if (pstMeasureParam->RuleInfo[i].RuleType == 1) 
        {
            if ((pstMeasureParam->RuleInfo[i].RulePos[0].x == -1) ||
                (pstMeasureParam->RuleInfo[i].RulePos[0].y == -1) ||
                (pstMeasureParam->RuleInfo[i].RulePos[1].x == -1) ||
                (pstMeasureParam->RuleInfo[i].RulePos[1].y == -1))
            {
                continue;
            }
        }
        else if (pstMeasureParam->RuleInfo[i].RuleType == 2) 
        {
            if ((pstMeasureParam->RuleInfo[i].RulePos[0].x == -1) ||
                (pstMeasureParam->RuleInfo[i].RulePos[0].y == -1) ||
                (pstMeasureParam->RuleInfo[i].RulePos[1].x == -1) ||
                (pstMeasureParam->RuleInfo[i].RulePos[1].y == -1) ||
                (pstMeasureParam->RuleInfo[i].RulePos[2].x == -1) ||
                (pstMeasureParam->RuleInfo[i].RulePos[2].y == -1) ||
                (pstMeasureParam->RuleInfo[i].RulePos[3].x == -1) ||
                (pstMeasureParam->RuleInfo[i].RulePos[3].y == -1))
            {
                continue;
            }
        }

        bMeasureRuleEnable = true;
        break;
    }

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        
        
        if (((s32Chn == 0) && ((bMeasureRuleEnable == false) || !CHK_BIT(&pstMeasureParam->DisplayTempOnPlace, s32Chn))) ||
            ((s32Chn == 1) && ((bMeasureRuleEnable == false) || !CHK_BIT(&pstMeasureParam->DisplayTempOnPlace, s32Chn)) &&
             (0 == pstMeasureParam->ColorBarSwitch)))
        {
            continue;
        }

        for (int s32StreamType = 0; s32StreamType < MENC_TYPE_BUTT; s32StreamType++)
        {
            Resolution_E eResolution = GetStreamCurRes(s32Chn, s32StreamType);
            if (eResolution != RES_MAX)
            {
                Size_t stResSize = GetImageSize(eResolution);

                if (s32Chn == 0)
                {
                    u8MeasurePicEnable[s32Chn] = true;

                    
                    mapOsdPicInfo[s32Chn][eResolution].stOsdPicRect = ThermalFunc::Instance()->GetImgFusionPos(stResSize);
                }
                else if (s32Chn == 1)
                {
                    
                    if (bMeasureRuleEnable && CHK_BIT(&pstMeasureParam->DisplayTempOnPlace, s32Chn))
                    {
                        u8MeasurePicEnable[s32Chn] = true;
                        mapOsdPicInfo[s32Chn][eResolution].stOsdPicRect = {0, 0, (stResSize.w + 3) / 4 * 4, (stResSize.h + 3) / 4 * 4};
                    }

                    if (pstMeasureParam->ColorBarSwitch)
                    {
                        
                        
                        
                        // cv::Size stFontSize = cv::getTextSize("1032.9℉", cv::FONT_HERSHEY_SIMPLEX, 0.5, 1, nullptr);
                        // CDEBUG(DBG_COLOR_GREEN, "width = %u, height = %u", stFontSize.width, stFontSize.height);

                        u8BarPicEnable = true;
                        BarPicInfo &stBarPicInfo = mapOsdPicInfo[s32Chn][eResolution].stBarPicInfo;

                        switch (eResolution)
                        {
                        case RES_720P:
                        {
                            
                            stBarPicInfo.fFontScale = 0.5;
                            if (u8MeasurePicEnable[s32Chn])
                            {
                                stBarPicInfo.stPseudoColorPicRect = {1242, 80, 28, 560};
                            }
                            else
                            {
                                stBarPicInfo.stPseudoColorPicRect = {98, 0, 28, 560};
                                mapOsdPicInfo[s32Chn][eResolution].stOsdPicRect = {1144, 80, 126, 560};
                            }
                        }
                        break;
                        case RES_VGA:
                        {
                            
                            stBarPicInfo.fFontScale = 0.3;
                            if (u8MeasurePicEnable[s32Chn])
                            {
                                stBarPicInfo.stPseudoColorPicRect = {621, 54, 14, 372};
                            }
                            else
                            {
                                stBarPicInfo.stPseudoColorPicRect = {65, 0, 14, 372};
                                mapOsdPicInfo[s32Chn][eResolution].stOsdPicRect = {556, 54, 79, 372};
                            }
                        }
                        break;
                        case RES_QVGA:
                        {
                            
                            stBarPicInfo.fFontScale = 0.3;
                            if (u8MeasurePicEnable[s32Chn])
                            {
                                stBarPicInfo.stPseudoColorPicRect = {309, 26, 7, 188};
                            }
                            else
                            {
                                stBarPicInfo.stPseudoColorPicRect = {65, 0, 7, 188};
                                mapOsdPicInfo[s32Chn][eResolution].stOsdPicRect = {244, 26, 72, 188};
                            }
                        }
                        break;
                        case RES_256_192:
                        {
                            
                            stBarPicInfo.fFontScale = 0.2;
                            if (u8MeasurePicEnable[s32Chn])
                            {
                                stBarPicInfo.stPseudoColorPicRect = {248, 21, 6, 150};
                            }
                            else
                            {
                                stBarPicInfo.stPseudoColorPicRect = {61, 0, 6, 150};
                                mapOsdPicInfo[s32Chn][eResolution].stOsdPicRect = {187, 21, 67, 150};
                            }
                        }
                        break;
                        default:
                            CDEBUG(DBG_COLOR_RED, "Not match resolution = %d", eResolution);
                            break;
                        }

                        DEBUG("Bar Pic Info: {BarPicEnable = %d} x = %d, y = %d, w = %d, h = %d, res = (%d * %d)",
                              u8BarPicEnable, stBarPicInfo.stPseudoColorPicRect.X, stBarPicInfo.stPseudoColorPicRect.Y,
                              stBarPicInfo.stPseudoColorPicRect.Width, stBarPicInfo.stPseudoColorPicRect.Height,
                              stResSize.w, stResSize.h);
                    }
                }

                
                mapOsdPicInfo[s32Chn][eResolution].vOsdPicData.resize(mapOsdPicInfo[s32Chn][eResolution].stOsdPicRect.Width *
                                                                          mapOsdPicInfo[s32Chn][eResolution].stOsdPicRect.Height * 4,
                                                                      0);

                
                if (u8MeasurePicEnable[s32Chn])
                {
                    MeasurePicInfo &stMeasurePicInfo = mapOsdPicInfo[s32Chn][eResolution].stMeasurePicInfo;
                    stMeasurePicInfo.s32LineThick = 2;
                    switch (eResolution)
                    {
                    case RES_5M:
                    case RES_4M:
                        stMeasurePicInfo.s32FontThick = 2;
                        stMeasurePicInfo.fFontScale = 1;
                        break;
                    case RES_JUNI_3M:
                    case RES_1080P:
                        stMeasurePicInfo.s32FontThick = 2;
                        stMeasurePicInfo.fFontScale = 0.8;
                        break;
                    case RES_720P:
                        stMeasurePicInfo.s32FontThick = 1;
                        stMeasurePicInfo.fFontScale = 0.5;
                        break;
                    case RES_VGA:
                    case RES_QVGA:
                    case RES_256_192:
                        stMeasurePicInfo.s32FontThick = 1;
                        stMeasurePicInfo.fFontScale = 0.3;
                        break;
                    default:
                        CDEBUG(DBG_COLOR_RED, "Not match resolution = %d", eResolution);
                        break;
                    }
                }

                DEBUG("[CH%d] OSD Pic Info: {MeasurePicEnable = %d} x = %d, y = %d, w = %d, h = %d, res = (%d * %d)",
                      s32Chn + 1, u8MeasurePicEnable[s32Chn],
                      mapOsdPicInfo[s32Chn][eResolution].stOsdPicRect.X,
                      mapOsdPicInfo[s32Chn][eResolution].stOsdPicRect.Y,
                      mapOsdPicInfo[s32Chn][eResolution].stOsdPicRect.Width,
                      mapOsdPicInfo[s32Chn][eResolution].stOsdPicRect.Height,
                      stResSize.h, stResSize.h);
            }
        }
    }
}



void ThermalFunc::DrawOsd::DrawMeasure(int s32Chn)
{
    const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
    GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);
    const IpcSysJsonPara::CameraParam_t *pstCameraParam = NULL;
    GetStructPtrM(pstCameraParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

    std::string strUnit;
    switch (pstMeasureParam->TempUnit)
    {
    case 0:
        strUnit = "C";
        break;
    case 1:
        strUnit = "F";
        break;
    case 2:
        strUnit = "K";
        break;
    }

    for (auto iter = mapOsdPicInfo[s32Chn].begin(); iter != mapOsdPicInfo[s32Chn].end(); iter++)
    {
        seint::IntImg stIntImg{};
        stIntImg.width = iter->second.stOsdPicRect.Width;
        stIntImg.height = iter->second.stOsdPicRect.Height;
        stIntImg.type = seint::INT_IMAGE_TYPE_U8C1;
        stIntImg.vir[0] = (char *)iter->second.vOsdPicData.data();

        seint::ThermDrawMul stThermDrawMul;
        stThermDrawMul.thermSideType = pstMeasureParam->DisplayPos;

        for (unsigned int u32RuleId = 0; u32RuleId < MAX_MEASUREMENT_RULE_NUM; u32RuleId++)
        {
            auto iter_temp = ThermalFunc::Instance()->m_mapMeasureResult.find(u32RuleId);

            if ((pstMeasureParam->RuleInfo[u32RuleId].RuleSwitch != 1) ||
                (iter_temp == ThermalFunc::Instance()->m_mapMeasureResult.end()))
            {
                continue;
            }

            const Thermal::MeasureResult_S &stResult = iter_temp->second;
            const IpcSysJsonPara::MeasureRuleInfo_t &stRuleInfo = pstMeasureParam->RuleInfo[u32RuleId];

            
            {
                seint::ThermDraw stThermDraw{};
                stThermDraw.index = u32RuleId + 1;
                stThermDraw.lineInfo.thick = iter->second.stMeasurePicInfo.s32LineThick;

                if (stRuleInfo.RuleType == 0) 
                {
                    if ((stRuleInfo.RulePos[0].x == -1) || (stRuleInfo.RulePos[0].y == -1))
                    {
                        continue;
                    }

                    stThermDraw.type = seint::THERM_DRAW_POINT;
                    stThermDraw.lineInfo.points.push_back({stRuleInfo.RulePos[0].x * iter->second.stOsdPicRect.Width / 704,
                                                           stRuleInfo.RulePos[0].y * iter->second.stOsdPicRect.Height / 576});
                }
                else if (stRuleInfo.RuleType == 1) 
                {
                    if ((stRuleInfo.RulePos[0].x == -1) || (stRuleInfo.RulePos[0].y == -1) ||
                        (stRuleInfo.RulePos[1].x == -1) || (stRuleInfo.RulePos[1].y == -1))
                    {
                        continue;
                    }

                    stThermDraw.type = seint::THERM_DRAW_LINE;
                    for (int j = 0; j < 2; j++)
                    {
                        stThermDraw.lineInfo.points.push_back({stRuleInfo.RulePos[j].x * iter->second.stOsdPicRect.Width / 704,
                                                               stRuleInfo.RulePos[j].y * iter->second.stOsdPicRect.Height / 576});
                    }
                }
                else if (stRuleInfo.RuleType == 2) 
                {
                    if ((stRuleInfo.RulePos[0].x == -1) || (stRuleInfo.RulePos[0].y == -1) ||
                        (stRuleInfo.RulePos[1].x == -1) || (stRuleInfo.RulePos[1].y == -1) ||
                        (stRuleInfo.RulePos[2].x == -1) || (stRuleInfo.RulePos[2].y == -1) ||
                        (stRuleInfo.RulePos[3].x == -1) || (stRuleInfo.RulePos[3].y == -1))
                    {
                        continue;
                    }

                    stThermDraw.type = seint::THERM_DRAW_RECT;
                    stThermDraw.lineInfo.points.push_back({stRuleInfo.RulePos[0].x * iter->second.stOsdPicRect.Width / 704,
                                                           stRuleInfo.RulePos[0].y * iter->second.stOsdPicRect.Height / 576});
                    stThermDraw.lineInfo.points.push_back({stRuleInfo.RulePos[2].x * iter->second.stOsdPicRect.Width / 704,
                                                           stRuleInfo.RulePos[2].y * iter->second.stOsdPicRect.Height / 576});
                }

                
                if ((pstCameraParam[s32Chn].Rotate == 2) || pstCameraParam[s32Chn].Mirror || pstCameraParam[s32Chn].Flip)
                {
                    for (auto iter_point = stThermDraw.lineInfo.points.begin(); iter_point != stThermDraw.lineInfo.points.end(); iter_point++)
                    {
                        if (pstCameraParam[s32Chn].Rotate == 2)
                        {
                            iter_point->x = iter->second.stOsdPicRect.Width - iter_point->x;
                            iter_point->y = iter->second.stOsdPicRect.Height - iter_point->y;
                        }
                        if (pstCameraParam[s32Chn].Mirror)
                        {
                            iter_point->x = iter->second.stOsdPicRect.Width - iter_point->x;
                        }
                        if (pstCameraParam[s32Chn].Flip)
                        {
                            iter_point->y = iter->second.stOsdPicRect.Height - iter_point->y;
                        }
                    }
                }

                
                if (pstMeasureParam->DisplayMinTemp && (stRuleInfo.RuleType != 0))
                {
                    stThermDraw.txtInfo.therm.insert(std::pair<std::string, float>("MIN", stResult.fMinValue));
                }
                if (pstMeasureParam->DisplayMaxTemp && (stRuleInfo.RuleType != 0))
                {
                    stThermDraw.txtInfo.therm.insert(std::pair<std::string, float>("MAX", stResult.fMaxValue));
                }
                if (pstMeasureParam->DisplayAverageTemp)
                {
                    stThermDraw.txtInfo.therm.insert(std::pair<std::string, float>("AVG", stResult.fAverValue));
                }

                stThermDraw.txtInfo.unit = strUnit;
                stThermDraw.txtInfo.fontFace = 2;
                stThermDraw.txtInfo.fontScale = iter->second.stMeasurePicInfo.fFontScale;
                stThermDraw.txtInfo.thick = iter->second.stMeasurePicInfo.s32FontThick;

                stThermDrawMul.drawInfo.push_back(stThermDraw);
            }

            
            if (stRuleInfo.RuleType != 0)
            {
                
                Thermal::Pos_S stMinPos = stResult.stMinPos, stMaxPos = stResult.stMaxPos;

                if (pstCameraParam[s32Chn].Rotate == 2)
                {
                    stMinPos.fX = 1 - stMinPos.fX;
                    stMinPos.fY = 1 - stMinPos.fY;
                    stMaxPos.fX = 1 - stMaxPos.fX;
                    stMaxPos.fY = 1 - stMaxPos.fY;
                }
                if (pstCameraParam[s32Chn].Mirror)
                {
                    stMinPos.fX = 1 - stMinPos.fX;
                    stMaxPos.fX = 1 - stMaxPos.fX;
                }
                if (pstCameraParam[s32Chn].Flip)
                {
                    stMinPos.fY = 1 - stMinPos.fY;
                    stMaxPos.fY = 1 - stMaxPos.fY;
                }

                if (pstMeasureParam->DisplayMinTemp)
                {
                    seint::ThermDraw stThermDraw{};
                    stThermDraw.type = seint::THERM_DRAW_TRIANGLE;
                    stThermDraw.lineInfo.color = 1;
                    stThermDraw.lineInfo.points.push_back({(int)round(stMinPos.fX * iter->second.stOsdPicRect.Width),
                                                           (int)round(stMinPos.fY * iter->second.stOsdPicRect.Height)});
                    stThermDrawMul.drawInfo.push_back(stThermDraw);
                }

                if (pstMeasureParam->DisplayMaxTemp)
                {
                    seint::ThermDraw stThermDraw{};
                    stThermDraw.type = seint::THERM_DRAW_TRIANGLE;
                    stThermDraw.lineInfo.color = 0;
                    stThermDraw.lineInfo.points.push_back({(int)round(stMaxPos.fX * iter->second.stOsdPicRect.Width),
                                                           (int)round(stMaxPos.fY * iter->second.stOsdPicRect.Height)});
                    stThermDrawMul.drawInfo.push_back(stThermDraw);
                }
            }
        }

        if (0 != seint::thermDraw(intfbuf::to_in(std::move(stIntImg)), intfbuf::to_in(std::move(stThermDrawMul))))
        {
            CDEBUG(DBG_COLOR_RED, "[CH%d] seint::thermDraw failed", s32Chn + 1);
        }
    }
}


void ThermalFunc::DrawOsd::DrawBar()
{
    bool bShowTemp = false;
    const IpcSysJsonPara::ColorParam_t *pstColorParam = NULL;
    GetStructPtrM(pstColorParam, IpcSysJsonPara::ColorParam_t, IpcSysJsonPara::TYPE_RECORD_COLOR);
    const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
    GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);

    auto iter_temp = ThermalFunc::Instance()->m_mapMeasureResult.find(GLOBAL_MEASURERULE_ID);
    if (iter_temp != ThermalFunc::Instance()->m_mapMeasureResult.end())
    {
        bShowTemp = true;
    }

    
    std::string strUnit;
    switch (pstMeasureParam->TempUnit)
    {
    case 0:
        strUnit = "C";
        break;
    case 1:
        strUnit = "F";
        break;
    case 2:
        strUnit = "K";
        break;
    }

    
    for (auto iter = mapOsdPicInfo[1].begin(); iter != mapOsdPicInfo[1].end(); iter++)
    {
        BarPicInfo &stBarPicInfo = iter->second.stBarPicInfo;
        Rect_t &stPseudoColorPicRect = stBarPicInfo.stPseudoColorPicRect;

        seint::IntImg stImg{};
        stImg.width = iter->second.stOsdPicRect.Width;
        stImg.height = iter->second.stOsdPicRect.Height;
        stImg.vir[0] = (char *)iter->second.vOsdPicData.data();

        seint::ThermRectColorBar stThermRectColorBar{};
        stThermRectColorBar.showbar = true;
        stThermRectColorBar.x1 = stPseudoColorPicRect.X;
        stThermRectColorBar.y1 = stPseudoColorPicRect.Y;
        stThermRectColorBar.x2 = stPseudoColorPicRect.X + stPseudoColorPicRect.Width;
        stThermRectColorBar.y2 = stPseudoColorPicRect.Y + stPseudoColorPicRect.Height;

        if (bShowTemp)
        {
            stThermRectColorBar.showdeg = bShowTemp;
            stThermRectColorBar.low = iter_temp->second.fMinValue;
            stThermRectColorBar.high = iter_temp->second.fMaxValue;
            stThermRectColorBar.fontScale = stBarPicInfo.fFontScale;
            stThermRectColorBar.unit = strUnit;
        }

        if (0 != seint::thermColormapbar(intfbuf::to_in(std::move(stImg)),
                                         (seint::ColormapTypes)ExchangePseudoColorType(pstColorParam[1].Palette),
                                         intfbuf::to_in(std::move(stThermRectColorBar))))
        {
            CDEBUG(DBG_COLOR_RED, "seint::thermColormapbar failed");
        }
    }
}


void ThermalFunc::DrawOsd::DrawOsdThread()
{
    prctl(PR_SET_NAME, (unsigned long)"ThermalDrawOsdThread", 0, 0, 0);

    
    std::map<unsigned int, OSD_PIC_PARAM_S[MENC_TYPE_BUTT]> mapOsdPicParam; 

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (mapOsdPicInfo[s32Chn].empty())
        {
            continue;
        }

        for (int s32StreamType = 0; s32StreamType < MENC_TYPE_BUTT; s32StreamType++)
        {
            Resolution_E eResolution = GetStreamCurRes(s32Chn, s32StreamType);

            auto iter = mapOsdPicInfo[s32Chn].find(eResolution);
            if (iter != mapOsdPicInfo[s32Chn].end())
            {
                mapOsdPicParam[s32Chn][s32StreamType].u32X = iter->second.stOsdPicRect.X;
                mapOsdPicParam[s32Chn][s32StreamType].u32Y = iter->second.stOsdPicRect.Y;
                mapOsdPicParam[s32Chn][s32StreamType].u32Width = iter->second.stOsdPicRect.Width;
                mapOsdPicParam[s32Chn][s32StreamType].u32Height = iter->second.stOsdPicRect.Height;
                mapOsdPicParam[s32Chn][s32StreamType].uPicData = iter->second.vOsdPicData.data();
            }
        }

        
        if (RS_SUCCESS != CIntfMedia::Instance()->StartExPicOsd(s32Chn, OSD_CHN_PIC1, mapOsdPicParam[s32Chn]))
        {
            CDEBUG(DBG_COLOR_RED, "[CH%d] StartExPicOsd failed", s32Chn + 1);
        }
    }

    
    while (bThreadRun)
    {
        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
            if (mapOsdPicInfo[s32Chn].empty())
            {
                continue;
            }

            
            for (auto iter = mapOsdPicInfo[s32Chn].begin(); iter != mapOsdPicInfo[s32Chn].end(); iter++)
            {
                rs_memset_s(iter->second.vOsdPicData.data(), iter->second.vOsdPicData.size(), 0, iter->second.vOsdPicData.size());
            }

            
            if (u8MeasurePicEnable[s32Chn])
            {
                DrawMeasure(s32Chn);
            }

            
            if ((s32Chn == 1) && u8BarPicEnable)
            {
                DrawBar();
            }

            
            for (auto iter = mapOsdPicInfo[s32Chn].begin(); iter != mapOsdPicInfo[s32Chn].end(); iter++)
            {
                cv::Mat CvSrcMat = cv::Mat(cv::Size(iter->second.stOsdPicRect.Height, iter->second.stOsdPicRect.Width),
                                           CV_8UC4, iter->second.vOsdPicData.data());
                cv::Mat CvDstMat = cv::Mat(cv::Size(iter->second.stOsdPicRect.Height, iter->second.stOsdPicRect.Width),
                                           CV_8UC2, iter->second.vOsdPicData.data());
                cv::cvtColor(CvSrcMat, CvDstMat, cv::COLOR_RGBA2BGR555);
            }

            
            if (RS_SUCCESS != CIntfMedia::Instance()->UpdateExPicOsd(s32Chn, OSD_CHN_PIC1, mapOsdPicParam[s32Chn]))
            {
                CDEBUG(DBG_COLOR_RED, "[CH%d] UpdateExPicOsd failed", s32Chn + 1);
            }
        }

        usleep(500 * 1000);
    }

    
    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (mapOsdPicParam.end() == mapOsdPicParam.find(s32Chn))
        {
            continue;
        }

        if (RS_SUCCESS != CIntfMedia::Instance()->StopExPicOsd(s32Chn, OSD_CHN_PIC1))
        {
            CDEBUG(DBG_COLOR_RED, "[CH%d] StopExPicOsd failed", s32Chn + 1);
        }
    }
}
#else
 void ThermalFunc::DrawOsd::GetTextParam(Resolution_E eRes, int &s32TextPixelSize, int &s32RowSpacing)
{
    if (eRes == RES_5M)
    {
        s32TextPixelSize = 58;
        s32RowSpacing = 8;
    }
    else if (eRes == RES_4M)
    {
        s32TextPixelSize = 52;
        s32RowSpacing = 6;
    }
    else if (eRes == RES_3M)
    {
        s32TextPixelSize = 45;
        s32RowSpacing = 5;
    }
    else if (eRes == RES_JUNI_3M)
    {
        s32TextPixelSize = 45;
        s32RowSpacing = 5;
    }
    else if (eRes == RES_1080P)
    {
        s32TextPixelSize = 38;
        s32RowSpacing = 4;
    }
    else if (eRes == RES_960P)
    {
        s32TextPixelSize = 25;
        s32RowSpacing = 4;
    }
    else if (eRes == RES_720P)
    {
        s32TextPixelSize = 25;
        s32RowSpacing = 3;
    }
    else if (eRes == RES_VGA)
    {
        s32TextPixelSize = 15;
        s32RowSpacing = 2;
    }
    else if ((eRes == RES_QVGA) || (eRes == RES_256_192))
    {
        s32TextPixelSize = 11;
        s32RowSpacing = 1;
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "Not match eRes = %d", eRes);
    }
}
 void ThermalFunc::DrawOsd::GetTextParam(Resolution_E eRes, std::string sText, int &s32Width, int &s32Height)
{
    int s32TextPixelSize = 0, s32RowSpacing = 0;
    GetTextParam(eRes, s32TextPixelSize, s32RowSpacing);

    int s32MaxUpper = 0, s32MaxLower = 0, s32TotalAdvance = 0;
    RSFontMetrics TextInfo(sText.c_str(), s32TextPixelSize);
    const SGVector<const GlyphBitmap *> vGlyphBitmap = TextInfo.glyphBitmap();

    
    for (int s32WordIndex = 0; s32WordIndex < vGlyphBitmap.size(); s32WordIndex++)
    {
        s32MaxUpper = rsMax((int)vGlyphBitmap[s32WordIndex]->sizeInfo.yUpper, s32MaxUpper);
        s32MaxLower = rsMax((int)vGlyphBitmap[s32WordIndex]->sizeInfo.yLower, s32MaxLower);
        s32TotalAdvance += vGlyphBitmap[s32WordIndex]->sizeInfo.advance;
    }

    s32Width = s32TotalAdvance;
    s32Height = s32MaxUpper + s32MaxLower;

    // DEBUG("eRes = %d, s32RowSpacing = %d, s32Width = %d, s32Height = %d",
    //      eRes, s32RowSpacing, s32Width, s32Height);
}
 int ThermalFunc::DrawOsd::GetRuleBorderWidth(Resolution_E eRes)
{
    if ((eRes == RES_5M) || (eRes == RES_4M))
    {
        return 6;
    }
    else if ((eRes == RES_JUNI_3M) || (eRes == RES_3M) || (eRes == RES_1080P))
    {
        return 4;
    }
    else if ((eRes == RES_960P) || (eRes == RES_720P))
    {
        return 2;
    }
    else if ((eRes == RES_VGA) || (eRes == RES_QVGA) || (eRes == RES_256_192))
    {
        return 1;
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "Not match eRes = %d", eRes);
        return 0;
    }
}
 int ThermalFunc::DrawOsd::GetResultBorderWidth(Resolution_E eRes)
{
    if ((eRes == RES_5M) || (eRes == RES_4M))
    {
        return 6;
    }
    else if ((eRes == RES_JUNI_3M) || (eRes == RES_3M) || (eRes == RES_1080P))
    {
        return 4;
    }
    else if ((eRes == RES_960P) || (eRes == RES_720P))
    {
        return 2;
    }
    else if ((eRes == RES_VGA) || (eRes == RES_QVGA) || (eRes == RES_256_192))
    {
        return 1;
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "Not match eRes = %d", eRes);
        return 0;
    }
}


void ThermalFunc::DrawOsd::ConfigOsdInfo()
{
    std::vector<Resolution_E> vSupportRes[MAX_CHN_NUM]{{RES_5M, RES_4M, RES_3M, RES_JUNI_3M, 
                                                        RES_1080P, RES_960P, RES_720P, RES_VGA, RES_QVGA},
                                                       {RES_720P, RES_VGA, RES_QVGA, RES_256_192}};

    
    for (auto iter = vSupportRes[0].begin(); iter != vSupportRes[0].end(); iter++)
    {
        Size_t stSize = GetImageSize(*iter);
        mapFusionPos[*iter] = ThermalFunc::Instance()->GetImgFusionPos(stSize);
    }

    const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
    GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);

    char s8BarText[MEDIA_MAX_OSD_TEXT_LEN]{}, s8ResultText[MEDIA_MAX_OSD_TEXT_LEN]{};
    const BaseTempData_S &stBaseTempData = ThermalManage::Instance()->GetBaseTempData((Thermal::TempUnit_E)pstMeasureParam->TempUnit,
                                                                                      (Thermal::GainMode_E)pstMeasureParam->GainMode);
    if (pstMeasureParam->TempUnit == 0)
    {
        rs_sprintf_s(s8BarText, sizeof(s8BarText), "%.1f°C", stBaseTempData.fMaxMeasureAlarmTemp);
        rs_sprintf_s(s8ResultText, sizeof(s8ResultText), "MAX: %.1f°C", stBaseTempData.fMaxMeasureAlarmTemp);
    }
    else if (pstMeasureParam->TempUnit == 1)
    {
        rs_sprintf_s(s8BarText, sizeof(s8BarText), "%.1f°F", stBaseTempData.fMaxMeasureAlarmTemp);
        rs_sprintf_s(s8ResultText, sizeof(s8ResultText), "MAX: %.1f°F", stBaseTempData.fMaxMeasureAlarmTemp);
    }
    else if (pstMeasureParam->TempUnit == 2)
    {
        rs_sprintf_s(s8BarText, sizeof(s8BarText), "%.1fK", stBaseTempData.fMaxMeasureAlarmTemp);
        rs_sprintf_s(s8ResultText, sizeof(s8ResultText), "MAX: %.1fK", stBaseTempData.fMaxMeasureAlarmTemp);
    }

    
    {
        int s32TextPixelSize = 0, s32RowSpacing = 0, s32TextWidth = 0, s32TextHeight = 0;

        GetTextParam(RES_720P, s32TextPixelSize, s32RowSpacing);
        GetTextParam(RES_720P, s8BarText, s32TextWidth, s32TextHeight);
        mapBarTextInfo[RES_720P][0] = {1280 - s32TextWidth, 640 + 3 * s32RowSpacing, s32TextWidth, s32TextHeight};
        mapBarTextInfo[RES_720P][1] = {1280 - s32TextWidth, 80 - 3 * s32RowSpacing - s32TextHeight, s32TextWidth, s32TextHeight};

        GetTextParam(RES_VGA, s32TextPixelSize, s32RowSpacing);
        GetTextParam(RES_VGA, s8BarText, s32TextWidth, s32TextHeight);
        mapBarTextInfo[RES_VGA][0] = {640 - s32TextWidth, 426 + 3 * s32RowSpacing, s32TextWidth, s32TextHeight};
        mapBarTextInfo[RES_VGA][1] = {640 - s32TextWidth, 54 - 3 * s32RowSpacing - s32TextHeight, s32TextWidth, s32TextHeight};

        GetTextParam(RES_QVGA, s32TextPixelSize, s32RowSpacing);
        GetTextParam(RES_QVGA, s8BarText, s32TextWidth, s32TextHeight);
        mapBarTextInfo[RES_QVGA][0] = {320 - s32TextWidth, 214 + 3 * s32RowSpacing, s32TextWidth, s32TextHeight};
        mapBarTextInfo[RES_QVGA][1] = {320 - s32TextWidth, 26 - 3 * s32RowSpacing - s32TextHeight, s32TextWidth, s32TextHeight};

        GetTextParam(RES_256_192, s32TextPixelSize, s32RowSpacing);
        GetTextParam(RES_256_192, s8BarText, s32TextWidth, s32TextHeight);
        mapBarTextInfo[RES_256_192][0] = {256 - s32TextWidth, 640 + 3 * s32RowSpacing, s32TextWidth, s32TextHeight};
        mapBarTextInfo[RES_256_192][1] = {256 - s32TextWidth, 171 - 3 * s32RowSpacing - s32TextHeight, s32TextWidth, s32TextHeight};
    }

    
    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        for (auto iter = vSupportRes[s32Chn].begin(); iter != vSupportRes[s32Chn].end(); iter++)
        {
            Resolution_E eRes = *iter;
            Size_t stResSize = GetImageSize(eRes);

            std::map<int, std::vector<Line_t>> mapRuleLine = RulePointToLine(s32Chn, eRes);

            int s32TextPixelSize = 0, s32RowSpacing = 0, s32TextWidth = 0, s32TextHeight = 0, s32TotalTextHeight = 0;
            GetTextParam(eRes, s32TextPixelSize, s32RowSpacing);
            GetTextParam(eRes, s8ResultText, s32TextWidth, s32TextHeight);

            
            int s32MaxInterval = s32RowSpacing * 3;

            for (auto iter_rule = mapRuleLine.begin(); iter_rule != mapRuleLine.end(); iter_rule++)
            {
                
                s32TotalTextHeight = s32TextHeight;
                if (pstMeasureParam->DisplayPos == 0) // Near Target
                {
                    if (pstMeasureParam->RuleInfo[iter_rule->first].RuleType == 0) 
                    {
                        if (pstMeasureParam->DisplayAverageTemp)
                        {
                            s32TotalTextHeight += (s32RowSpacing + s32TextHeight);
                        }
                    }
                    else 
                    {
                        if (pstMeasureParam->DisplayMaxTemp)
                        {
                            s32TotalTextHeight += (s32RowSpacing + s32TextHeight);
                        }
                        if (pstMeasureParam->DisplayAverageTemp)
                        {
                            s32TotalTextHeight += (s32RowSpacing + s32TextHeight);
                        }
                        if (pstMeasureParam->DisplayMinTemp)
                        {
                            s32TotalTextHeight += (s32RowSpacing + s32TextHeight);
                        }
                    }
                }

                mapResultTextInfo[s32Chn][eRes][iter_rule->first].Width = s32TextWidth;
                mapResultTextInfo[s32Chn][eRes][iter_rule->first].Height = s32TotalTextHeight;

                
                int s32XMin = stResSize.w, s32XMax = 0, s32YMin = stResSize.h, s32YMax = 0;
                for (auto iter_line = iter_rule->second.begin(); iter_line != iter_rule->second.end(); iter_line++)
                {
                    s32XMin = rsMin(s32XMin, (int)rsMin(iter_line->StartX, iter_line->EndX));
                    s32XMax = rsMax(s32XMax, (int)rsMax(iter_line->StartX, iter_line->EndX));
                    s32YMin = rsMin(s32YMin, (int)rsMin(iter_line->StartY, iter_line->EndY));
                    s32YMax = rsMax(s32YMax, (int)rsMax(iter_line->StartY, iter_line->EndY));
                }

                
                
                if ((pstMeasureParam->RuleInfo[iter_rule->first].RuleType == 0) ||
                    (pstMeasureParam->RuleInfo[iter_rule->first].RuleType == 2))
                {
                    
                    Point_t stRulePoint{};
                    if (pstMeasureParam->RuleInfo[iter_rule->first].RuleType == 0)
                    {
                        stRulePoint.x = s32XMin + (s32XMax - s32XMin) / 2;
                        stRulePoint.y = s32YMin + (s32YMax - s32YMin) / 2;
                    }
                    else if (pstMeasureParam->RuleInfo[iter_rule->first].RuleType == 2)
                    {
                        stRulePoint.x = s32XMin;
                        stRulePoint.y = s32YMin;
                    }

                    
                    if (s32YMin - s32MaxInterval - s32TotalTextHeight >= 0) 
                    {
                        mapResultTextInfo[s32Chn][eRes][iter_rule->first].Y = s32YMin - s32MaxInterval - s32TotalTextHeight;

                        
                        if (stRulePoint.x + s32TextWidth < stResSize.w)
                        {
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = stRulePoint.x;
                        }
                        else
                        {
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = stResSize.w - 1 - s32TextWidth;
                        }
                    }
                    else if (s32XMax + s32MaxInterval + s32TextWidth < stResSize.w) 
                    {
                        mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = s32XMax + s32MaxInterval;

                        
                        if (stRulePoint.y + s32TotalTextHeight < stResSize.h)
                        {
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].Y = stRulePoint.y;
                        }
                        else
                        {
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].Y = stResSize.h - 1 - s32TotalTextHeight;
                        }
                    }
                    else if (s32XMin - s32MaxInterval - s32TextWidth >= 0) 
                    {
                        mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = s32XMin - s32MaxInterval - s32TextWidth;

                        
                        if (stRulePoint.y + s32TotalTextHeight < stResSize.h)
                        {
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].Y = stRulePoint.y;
                        }
                        else
                        {
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].Y = stResSize.h - 1 - s32TotalTextHeight;
                        }
                    }
                    else if (s32YMax + s32MaxInterval + s32TotalTextHeight < stResSize.h) 
                    {
                        mapResultTextInfo[s32Chn][eRes][iter_rule->first].Y = s32YMax + s32MaxInterval;

                        
                        if (stRulePoint.x + s32TextWidth < stResSize.w)
                        {
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = stRulePoint.x;
                        }
                        else
                        {
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = stResSize.w - 1 - s32TextWidth;
                        }
                    }
                }
                else if (pstMeasureParam->RuleInfo[iter_rule->first].RuleType == 1)
                {
                    
                    Point_t stRulePoint{};
                    stRulePoint.x = s32XMin + (s32XMax - s32XMin) / 2;
                    stRulePoint.y = s32YMin + (s32YMax - s32YMin) / 2;

                    if (s32YMin == s32YMax) 
                    {
                        if (stRulePoint.y - s32MaxInterval - s32TotalTextHeight >= 0) 
                        {
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].Y = stRulePoint.y - s32MaxInterval - s32TotalTextHeight;

                            
                            if (stRulePoint.x + s32TextWidth < stResSize.w)
                            {
                                mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = stRulePoint.x;
                            }
                            else
                            {
                                mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = stResSize.w - 1 - s32TextWidth;
                            }
                        }
                        else if (stRulePoint.y + s32MaxInterval + s32TotalTextHeight < stResSize.h) 
                        {
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].Y = stRulePoint.y + s32MaxInterval;

                            
                            if (stRulePoint.x + s32TextWidth < stResSize.w)
                            {
                                mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = stRulePoint.x;
                            }
                            else
                            {
                                mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = stResSize.w - 1 - s32TextWidth;
                            }
                        }
                    }
                    else if (s32XMin == s32XMax) 
                    {
                        if (stRulePoint.x + s32MaxInterval + s32TextWidth < stResSize.w) 
                        {
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = stRulePoint.x + s32MaxInterval;

                            
                            if (stRulePoint.y + s32TotalTextHeight < stResSize.h)
                            {
                                mapResultTextInfo[s32Chn][eRes][iter_rule->first].Y = stRulePoint.y;
                            }
                            else
                            {
                                mapResultTextInfo[s32Chn][eRes][iter_rule->first].Y = stResSize.h - 1 - s32TotalTextHeight;
                            }
                        }
                        else if (stRulePoint.x - s32MaxInterval - s32TextWidth >= 0) 
                        {
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = stRulePoint.x - s32MaxInterval - s32TextWidth;

                            
                            if (stRulePoint.y + s32TotalTextHeight < stResSize.h)
                            {
                                mapResultTextInfo[s32Chn][eRes][iter_rule->first].Y = stRulePoint.y;
                            }
                            else
                            {
                                mapResultTextInfo[s32Chn][eRes][iter_rule->first].Y = stResSize.h - 1 - s32TotalTextHeight;
                            }
                        }
                    }
                    else if (((iter_rule->second[0].StartX > iter_rule->second[0].EndX) &&
                              (iter_rule->second[0].StartY > iter_rule->second[0].EndY)) ||
                             ((iter_rule->second[0].StartX < iter_rule->second[0].EndX) &&
                              (iter_rule->second[0].StartY < iter_rule->second[0].EndY))) 
                    {
                        if ((stRulePoint.x + s32TextWidth < stResSize.w) &&
                            (stRulePoint.y - s32MaxInterval - s32TotalTextHeight >= 0)) 
                        {
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = stRulePoint.x;
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].Y = stRulePoint.y - s32MaxInterval - s32TotalTextHeight;
                        }
                        else if ((stRulePoint.x - s32TextWidth >= 0) &&
                                 (stRulePoint.y + s32MaxInterval + s32TotalTextHeight < stResSize.h)) 
                        {
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = stRulePoint.x - s32TextWidth;
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].Y = stRulePoint.y + s32MaxInterval;
                        }
                        else if (s32YMin - s32MaxInterval - s32TotalTextHeight >= 0) 
                        {
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].Y = s32YMin - s32MaxInterval - s32TotalTextHeight;

                            
                            if (s32XMin + s32TextWidth < stResSize.w)
                            {
                                mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = s32XMin;
                            }
                            else
                            {
                                mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = stResSize.w - 1 - s32TextWidth;
                            }
                        }
                        else if (s32YMax + s32MaxInterval + s32TotalTextHeight < stResSize.h) 
                        {
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].Y = s32YMax + s32MaxInterval;

                            
                            if (s32XMax + s32TextWidth < stResSize.w)
                            {
                                mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = s32XMax;
                            }
                            else
                            {
                                mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = stResSize.w - 1 - s32TextWidth;
                            }
                        }
                    }
                    else 
                    {
                        if ((stRulePoint.x + s32TextWidth < stResSize.w) &&
                            (stRulePoint.y + s32MaxInterval + s32TotalTextHeight < stResSize.h)) 
                        {
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = stRulePoint.x;
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].Y = stRulePoint.y + s32MaxInterval;
                        }
                        else if ((stRulePoint.x - s32TextWidth >= 0) &&
                                 (stRulePoint.y - s32MaxInterval - s32TotalTextHeight >= 0)) 
                        {
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = stRulePoint.x - s32TextWidth;
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].Y = stRulePoint.y - s32MaxInterval - s32TotalTextHeight;
                        }
                        else if (s32YMin - s32MaxInterval - s32TotalTextHeight >= 0) 
                        {
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].Y = s32YMin - s32MaxInterval - s32TotalTextHeight;

                            
                            if (s32XMax + s32TextWidth < stResSize.w)
                            {
                                mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = s32XMax;
                            }
                            else
                            {
                                mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = stResSize.w - 1 - s32TextWidth;
                            }
                        }
                        else if (s32YMax + s32MaxInterval + s32TotalTextHeight < stResSize.h) 
                        {
                            mapResultTextInfo[s32Chn][eRes][iter_rule->first].Y = s32YMax + s32MaxInterval;

                            
                            if (s32XMin + s32TextWidth < stResSize.w)
                            {
                                mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = s32XMin;
                            }
                            else
                            {
                                mapResultTextInfo[s32Chn][eRes][iter_rule->first].X = stResSize.w - 1 - s32TextWidth;
                            }
                        }
                    }
                }
            }
        }
    }
}
 std::map<int, std::vector<Line_t>> ThermalFunc::DrawOsd::RulePointToLine(int s32Chn, Resolution_E eRes)
{
    std::map<int, std::vector<Line_t>> mapLine;
    const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
    GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);
    const IpcSysJsonPara::CameraParam_t *pstCameraParam = NULL;
    GetStructPtrM(pstCameraParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

    if (CHK_BIT(&pstMeasureParam->DisplayTempOnPlace, s32Chn))
    {
        Size_t stSize = GetImageSize(eRes);
        int s32BorderWidth = GetRuleBorderWidth(eRes);

        for (int s32RuleId = 0; s32RuleId < MAX_MEASUREMENT_RULE_NUM; s32RuleId++)
        {
            const IpcSysJsonPara::MeasureRuleInfo_t &stRuleInfo = pstMeasureParam->RuleInfo[s32RuleId];
            if (stRuleInfo.RuleSwitch != 1)
            {
                continue;
            }

            
            if (stRuleInfo.RuleType == 0) 
            {
                if ((stRuleInfo.RulePos[0].x == -1) || (stRuleInfo.RulePos[0].y == -1))
                {
                    continue;
                }

                int s32Interval = 2, s32HLineLen = 10, s32VLineLen = 8;
                Point_t stPoint{};

                
                if (s32Chn == 0)
                {
                    s32Interval = rsMax(1, (int)round((float)mapFusionPos[eRes].Height * s32Interval / 1280));
                    s32HLineLen = rsMax(1, (int)round((float)mapFusionPos[eRes].Height * s32HLineLen / 1280));
                    s32VLineLen = rsMax(1, (int)round((float)mapFusionPos[eRes].Height * s32VLineLen / 720));

                    stPoint.x = round((float)stRuleInfo.RulePos[0].x * mapFusionPos[eRes].Width / 704) +
                                mapFusionPos[eRes].X;
                    stPoint.y = round((float)stRuleInfo.RulePos[0].y * mapFusionPos[eRes].Height / 576) +
                                mapFusionPos[eRes].Y;
                }
                else
                {
                    s32Interval = rsMax(1, (int)round((float)stSize.w * s32Interval / 1280));
                    s32HLineLen = rsMax(1, (int)round((float)stSize.w * s32HLineLen / 1280));
                    s32VLineLen = rsMax(1, (int)round((float)stSize.h * s32VLineLen / 720));

                    stPoint.x = round((float)stRuleInfo.RulePos[0].x * stSize.w / 704);
                    stPoint.y = round((float)stRuleInfo.RulePos[0].y * stSize.h / 576);
                }

                Line_t stLine{};
                stLine.StartX = rsMax(0, stPoint.x - s32Interval - s32HLineLen);
                stLine.StartY = stPoint.y;
                stLine.EndX = rsMax(0, stPoint.x - s32Interval);
                stLine.EndY = stPoint.y;
                mapLine[s32RuleId].push_back(stLine);

                stLine.StartX = rsMin(stSize.w - 1, (int)(stPoint.x + s32BorderWidth + s32Interval));
                stLine.StartY = stPoint.y;
                stLine.EndX = rsMin(stSize.w - 1, (int)(stPoint.x + s32BorderWidth + s32Interval + s32HLineLen));
                stLine.EndY = stPoint.y;
                mapLine[s32RuleId].push_back(stLine);

                stLine.StartX = stPoint.x;
                stLine.StartY = rsMax(0, stPoint.y - s32Interval - s32VLineLen);
                stLine.EndX = stPoint.x;
                stLine.EndY = rsMax(0, stPoint.y - s32Interval);
                mapLine[s32RuleId].push_back(stLine);

                stLine.StartX = stPoint.x;
                stLine.StartY = rsMin(stSize.h - 1,
                                      (int)(stPoint.y + s32BorderWidth + s32Interval));
                stLine.EndX = stPoint.x;
                stLine.EndY = rsMin(stSize.h - 1,
                                    (int)(stPoint.y + s32BorderWidth + s32Interval + s32VLineLen));
                mapLine[s32RuleId].push_back(stLine);
            }
            else if (stRuleInfo.RuleType == 1) 
            {
                if ((stRuleInfo.RulePos[0].x == -1) || (stRuleInfo.RulePos[0].y == -1) ||
                    (stRuleInfo.RulePos[1].x == -1) || (stRuleInfo.RulePos[1].y == -1))
                {
                    continue;
                }

                Line_t stLine{};

                
                if (s32Chn == 0)
                {
                    stLine.StartX = round((float)stRuleInfo.RulePos[0].x * mapFusionPos[eRes].Width / 704) + mapFusionPos[eRes].X;
                    stLine.StartY = round((float)stRuleInfo.RulePos[0].y * mapFusionPos[eRes].Height / 576) + mapFusionPos[eRes].Y;
                    stLine.EndX = round((float)stRuleInfo.RulePos[1].x * mapFusionPos[eRes].Width / 704) + mapFusionPos[eRes].X;
                    stLine.EndY = round((float)stRuleInfo.RulePos[1].y * mapFusionPos[eRes].Height / 576) + mapFusionPos[eRes].Y;
                }
                else
                {
                    stLine.StartX = round((float)stRuleInfo.RulePos[0].x * stSize.w / 704);
                    stLine.StartY = round((float)stRuleInfo.RulePos[0].y * stSize.h / 576);
                    stLine.EndX = round((float)stRuleInfo.RulePos[1].x * stSize.w / 704);
                    stLine.EndY = round((float)stRuleInfo.RulePos[1].y * stSize.h / 576);
                }

                mapLine[s32RuleId].push_back(stLine);
            }
            else if (stRuleInfo.RuleType == 2) 
            {
                if ((stRuleInfo.RulePos[0].x == -1) || (stRuleInfo.RulePos[0].y == -1) ||
                    (stRuleInfo.RulePos[1].x == -1) || (stRuleInfo.RulePos[1].y == -1) ||
                    (stRuleInfo.RulePos[2].x == -1) || (stRuleInfo.RulePos[2].y == -1) ||
                    (stRuleInfo.RulePos[3].x == -1) || (stRuleInfo.RulePos[3].y == -1))
                {
                    continue;
                }

                for (int i = 0; i < 4; i++)
                {
                    Line_t stLine{};

                    
                    if (s32Chn == 0)
                    {
                        if (i == 3)
                        {
                            stLine.StartX = round((float)stRuleInfo.RulePos[i].x * mapFusionPos[eRes].Width / 704) + mapFusionPos[eRes].X;
                            stLine.StartY = round((float)stRuleInfo.RulePos[i].y * mapFusionPos[eRes].Height / 576) + mapFusionPos[eRes].Y;
                            stLine.EndX = round((float)stRuleInfo.RulePos[0].x * mapFusionPos[eRes].Width / 704) + mapFusionPos[eRes].X;
                            stLine.EndY = round((float)stRuleInfo.RulePos[0].y * mapFusionPos[eRes].Height / 576) + mapFusionPos[eRes].Y;
                        }
                        else
                        {
                            stLine.StartX = round((float)stRuleInfo.RulePos[i].x * mapFusionPos[eRes].Width / 704) + mapFusionPos[eRes].X;
                            stLine.StartY = round((float)stRuleInfo.RulePos[i].y * mapFusionPos[eRes].Height / 576) + mapFusionPos[eRes].Y;
                            stLine.EndX = round((float)stRuleInfo.RulePos[i + 1].x * mapFusionPos[eRes].Width / 704) + mapFusionPos[eRes].X;
                            stLine.EndY = round((float)stRuleInfo.RulePos[i + 1].y * mapFusionPos[eRes].Height / 576) + mapFusionPos[eRes].Y;
                        }
                    }
                    else
                    {
                        if (i == 3)
                        {
                            stLine.StartX = round((float)stRuleInfo.RulePos[i].x * stSize.w / 704);
                            stLine.StartY = round((float)stRuleInfo.RulePos[i].y * stSize.h / 576);
                            stLine.EndX = round((float)stRuleInfo.RulePos[0].x * stSize.w / 704);
                            stLine.EndY = round((float)stRuleInfo.RulePos[0].y * stSize.h / 576);
                        }
                        else
                        {
                            stLine.StartX = round((float)stRuleInfo.RulePos[i].x * stSize.w / 704);
                            stLine.StartY = round((float)stRuleInfo.RulePos[i].y * stSize.h / 576);
                            stLine.EndX = round((float)stRuleInfo.RulePos[i + 1].x * stSize.w / 704);
                            stLine.EndY = round((float)stRuleInfo.RulePos[i + 1].y * stSize.h / 576);
                        }
                    }

                    mapLine[s32RuleId].push_back(stLine);
                }
            }

            
            if ((pstCameraParam[s32Chn].Rotate == 2) || pstCameraParam[s32Chn].Mirror || pstCameraParam[s32Chn].Flip)
            {
                for (auto iter = mapLine[s32RuleId].begin(); iter != mapLine[s32RuleId].end(); iter++)
                {
                    if (pstCameraParam[s32Chn].Rotate == 2)
                    {
                        iter->StartX = stSize.w - iter->StartX;
                        iter->StartY = stSize.h - iter->StartY;
                        iter->EndX = stSize.w - iter->EndX;
                        iter->EndY = stSize.h - iter->EndY;
                    }
                    if (pstCameraParam[s32Chn].Mirror)
                    {
                        iter->StartX = stSize.w - iter->StartX;
                        iter->EndX = stSize.w - iter->EndX;
                    }
                    if (pstCameraParam[s32Chn].Flip)
                    {
                        iter->StartY = stSize.h - iter->StartY;
                        iter->EndY = stSize.h - iter->EndY;
                    }
                }
            }
        }
    }

    return mapLine;
}
 void ThermalFunc::DrawOsd::DrawMeasureRule(int s32Chn, MENC_STREAM_TYPE_E eStreamType, Resolution_E eRes)
{
    if ((eStreamType != MENC_TYPE_BIGSTREAM) &&
        (eStreamType != MENC_TYPE_SMALLSTREAM) &&
        (eStreamType != MENC_TYPE_MOBILESTREAM) &&
        (eStreamType != MENC_TYPE_SNAP))
    {
        CDEBUG(DBG_COLOR_RED, "[CH%d] eStreamType = %d not support", s32Chn + 1, eStreamType);
        return;
    }

    const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
    GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
#ifdef _SUPPORT_PIC_PRIVACY_
    if (pstOsdParam[s32Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch)
#endif
    {
        return;
    }

    const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
    GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);

    std::vector<RS_DrawLineInfo_T> vDrawLineInfo;
    std::map<int, std::vector<Line_t>> mapLine = RulePointToLine(s32Chn, eRes);
    int s32BorderWidth = GetRuleBorderWidth(eRes);

    for (auto iter = mapLine.begin(); iter != mapLine.end(); iter++)
    {
        RS_DrawLineInfo_T stDrawLineInfo{};
        stDrawLineInfo.u32AreaId = iter->first;
        stDrawLineInfo.u32BorderWidth = s32BorderWidth;
        stDrawLineInfo.veLine = iter->second;
        if (pstMeasureParam->DisaplyColor == 0)
        {
            stDrawLineInfo.u32Color = RS_OSD_COLOR_WHITE;
        }
        else if (pstMeasureParam->DisaplyColor == 1)
        {
            stDrawLineInfo.u32Color = RS_OSD_COLOR_BLACK;
        }
        else if (pstMeasureParam->DisaplyColor == 2)
        {
            stDrawLineInfo.u32Color = RS_OSD_COLOR_RED;
        }
        else if (pstMeasureParam->DisaplyColor == 3)
        {
            stDrawLineInfo.u32Color = RS_OSD_COLOR_GREEN;
        }
        else if (pstMeasureParam->DisaplyColor == 4)
        {
            stDrawLineInfo.u32Color = RS_OSD_COLOR_BLUE;
        }

        vDrawLineInfo.push_back(stDrawLineInfo);
    }

    if ((false == vDrawLineInfo.empty()) &&
        (RS_SUCCESS != CIntfMedia::Instance()->DrawMeasureRule(s32Chn, eStreamType, vDrawLineInfo)))
    {
        CDEBUG(DBG_COLOR_RED, "[CH%d] DrawMeasureRule failed, eStreamType = %d", s32Chn + 1, eStreamType);
    }
}
 void ThermalFunc::DrawOsd::DrawBar(MENC_STREAM_TYPE_E eStreamType, Resolution_E eRes)
{
    if ((eStreamType != MENC_TYPE_BIGSTREAM) &&
        (eStreamType != MENC_TYPE_SMALLSTREAM) &&
        (eStreamType != MENC_TYPE_MOBILESTREAM) &&
        (eStreamType != MENC_TYPE_SNAP))
    {
        CDEBUG(DBG_COLOR_RED, "eStreamType = %d not support", eStreamType);
        return;
    }

    const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
    GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
#ifdef _SUPPORT_PIC_PRIVACY_
    if (pstOsdParam[1][OSD_CHN_PRIVACY_PIC].OSDSwitch)
#endif
    {
        return;
    }

    const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
    GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);
    if (pstMeasureParam->ColorBarSwitch == 0)
    {
        return;
    }

    OSD_PIC_PARAM_S stOsdPicParam{};

    if (eRes == RES_720P)
    {
        
        stOsdPicParam.u32X = 1242;
        stOsdPicParam.u32Y = 80;
        stOsdPicParam.u32Width = 28;
        stOsdPicParam.u32Height = 560;
    }
    else if (eRes == RES_VGA)
    {
        
        stOsdPicParam.u32X = 621;
        stOsdPicParam.u32Y = 54;
        stOsdPicParam.u32Width = 14;
        stOsdPicParam.u32Height = 372;
    }
    else if (eRes == RES_QVGA)
    {
        
        stOsdPicParam.u32X = 309;
        stOsdPicParam.u32Y = 26;
        stOsdPicParam.u32Width = 7;
        stOsdPicParam.u32Height = 188;
    }
    else if (eRes == RES_256_192)
    {
        
        stOsdPicParam.u32X = 248;
        stOsdPicParam.u32Y = 21;
        stOsdPicParam.u32Width = 6;
        stOsdPicParam.u32Height = 150;
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "eRes = %d not match, eStreamType = %d", eRes, eStreamType);
        return;
    }

    std::vector<char> vData(stOsdPicParam.u32Width * stOsdPicParam.u32Height * 4, 0);
    stOsdPicParam.uPicData = (unsigned char *)vData.data();

    
    seint::IntImg stImg{};
    stImg.width = stOsdPicParam.u32Width;
    stImg.height = stOsdPicParam.u32Height;
    stImg.vir[0] = vData.data();

    seint::ThermRectColorBar stThermRectColorBar{};
    stThermRectColorBar.showbar = true;
    stThermRectColorBar.x1 = 0;
    stThermRectColorBar.y1 = 0;
    stThermRectColorBar.x2 = stOsdPicParam.u32Width;
    stThermRectColorBar.y2 = stOsdPicParam.u32Height;

    const IpcSysJsonPara::ColorParam_t *pstColorParam = NULL;
    GetStructPtrM(pstColorParam, IpcSysJsonPara::ColorParam_t, IpcSysJsonPara::TYPE_RECORD_COLOR);

    if (0 != seint::thermColormapbar(intfbuf::to_in(std::move(stImg)),
                                     (seint::ColormapTypes)ExchangePseudoColorType(pstColorParam[1].Palette),
                                     intfbuf::to_in(std::move(stThermRectColorBar))))
    {
        CDEBUG(DBG_COLOR_RED, "seint::thermColormapbar failed, eStreamType = %d", eStreamType);
        return;
    }

    
    cv::Mat CvSrcMat = cv::Mat(cv::Size(stOsdPicParam.u32Height, stOsdPicParam.u32Width), CV_8UC4, vData.data());
    cv::Mat CvDstMat = cv::Mat(cv::Size(stOsdPicParam.u32Height, stOsdPicParam.u32Width), CV_8UC2, vData.data());
    cv::cvtColor(CvSrcMat, CvDstMat, cv::COLOR_RGBA2BGR555);

    if (RS_SUCCESS != CIntfMedia::Instance()->DrawThermalOsdPic(1, eStreamType, stOsdPicParam))
    {
        CDEBUG(DBG_COLOR_RED, "DrawThermalOsdPic failed, eStreamType = %d", eStreamType);
        return;
    }
}
 void ThermalFunc::DrawOsd::GetResultLineInfo(int s32Chn, Resolution_E eRes, std::vector<RS_DrawLineInfo_T> &vLineInfo)
{
    const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
    GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);
    const IpcSysJsonPara::CameraParam_t *pstCameraParam = NULL;
    GetStructPtrM(pstCameraParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

    if (!CHK_BIT(&pstMeasureParam->DisplayTempOnPlace, s32Chn))
    {
        return;
    }

    Size_t stResSize = GetImageSize(eRes);

    
    int s32HLineLen = 10, s32VLineLen = 8;
    s32HLineLen = rsMax(1, (int)round((float)stResSize.w * s32HLineLen / 1280));
    s32VLineLen = rsMax(1, (int)round((float)stResSize.h * s32VLineLen / 720));

    for (int s32RuleId = 0; s32RuleId < MAX_MEASUREMENT_RULE_NUM; s32RuleId++)
    {
        
        if (pstMeasureParam->RuleInfo[s32RuleId].RuleType == 0)
        {
            continue;
        }

        auto iter_temp = ThermalFunc::Instance()->m_mapMeasureResult.find(s32RuleId);
        if (iter_temp == ThermalFunc::Instance()->m_mapMeasureResult.end())
        {
            continue;
        }

        if (pstMeasureParam->RuleInfo[s32RuleId].RuleType != 0)
        {
            int s32ResultBorderWidth = GetResultBorderWidth(eRes);

            RS_DrawLineInfo_T stDrawLineInfo{};
            stDrawLineInfo.u32AreaId = s32RuleId;
            stDrawLineInfo.u32BorderWidth = s32ResultBorderWidth;

            
            if (pstMeasureParam->DisplayMinTemp)
            {
                stDrawLineInfo.veLine.clear();
                stDrawLineInfo.u32Color = RS_OSD_COLOR_GREEN;

                
                Point_t stPoint{};

                
                if (s32Chn == 0)
                {
                    stPoint.x = round(iter_temp->second.stMinPos.fX * mapFusionPos[eRes].Width) + mapFusionPos[eRes].X;
                    stPoint.y = round(iter_temp->second.stMinPos.fY * mapFusionPos[eRes].Height) + mapFusionPos[eRes].Y;
                }
                else
                {
                    stPoint.x = round(iter_temp->second.stMinPos.fX * stResSize.w);
                    stPoint.y = round(iter_temp->second.stMinPos.fY * stResSize.h);
                }

                
                if ((pstCameraParam[s32Chn].Rotate == 2) || pstCameraParam[s32Chn].Mirror || pstCameraParam[s32Chn].Flip)
                {
                    if (pstCameraParam[s32Chn].Rotate == 2)
                    {
                        stPoint.x = stResSize.w - stPoint.x;
                        stPoint.y = stResSize.h - stPoint.y;
                    }
                    if (pstCameraParam[s32Chn].Mirror)
                    {
                        stPoint.x = stResSize.w - stPoint.x;
                    }
                    if (pstCameraParam[s32Chn].Flip)
                    {
                        stPoint.y = stResSize.h - stPoint.y;
                    }
                }

                Line_t stLine{};
                stLine.StartX = rsMax(0, stPoint.x - s32HLineLen);
                stLine.StartY = stPoint.y;
                stLine.EndX = rsMin(stResSize.w - 1, (int)(stPoint.x + s32HLineLen + s32ResultBorderWidth));
                stLine.EndY = stPoint.y;
                stDrawLineInfo.veLine.push_back(stLine);

                stLine.StartX = stPoint.x;
                stLine.StartY = rsMax(0, stPoint.y - s32VLineLen);
                stLine.EndX = stPoint.x;
                stLine.EndY = rsMin(stResSize.h - 1, (int)(stPoint.y + s32VLineLen + s32ResultBorderWidth));
                stDrawLineInfo.veLine.push_back(stLine);

                vLineInfo.push_back(stDrawLineInfo);
            }

            
            if (pstMeasureParam->DisplayMaxTemp)
            {
                stDrawLineInfo.veLine.clear();
                stDrawLineInfo.u32Color = RS_OSD_COLOR_RED;

                
                Point_t stPoint{};

                
                if (s32Chn == 0)
                {
                    stPoint.x = round(iter_temp->second.stMaxPos.fX * mapFusionPos[eRes].Width) + mapFusionPos[eRes].X;
                    stPoint.y = round(iter_temp->second.stMaxPos.fY * mapFusionPos[eRes].Height) + mapFusionPos[eRes].Y;
                }
                else
                {
                    stPoint.x = round(iter_temp->second.stMaxPos.fX * stResSize.w);
                    stPoint.y = round(iter_temp->second.stMaxPos.fY * stResSize.h);
                }

                
                if ((pstCameraParam[s32Chn].Rotate == 2) || pstCameraParam[s32Chn].Mirror || pstCameraParam[s32Chn].Flip)
                {
                    if (pstCameraParam[s32Chn].Rotate == 2)
                    {
                        stPoint.x = stResSize.w - stPoint.x;
                        stPoint.y = stResSize.h - stPoint.y;
                    }
                    if (pstCameraParam[s32Chn].Mirror)
                    {
                        stPoint.x = stResSize.w - stPoint.x;
                    }
                    if (pstCameraParam[s32Chn].Flip)
                    {
                        stPoint.y = stResSize.h - stPoint.y;
                    }
                }

                Line_t stLine{};
                stLine.StartX = rsMax(0, stPoint.x - s32HLineLen);
                stLine.StartY = stPoint.y;
                stLine.EndX = rsMin(stResSize.w - 1, (int)(stPoint.x + stDrawLineInfo.u32BorderWidth + s32HLineLen + s32ResultBorderWidth));
                stLine.EndY = stPoint.y;
                stDrawLineInfo.veLine.push_back(stLine);

                stLine.StartX = stPoint.x;
                stLine.StartY = rsMax(0, stPoint.y - s32VLineLen);
                stLine.EndX = stPoint.x;
                stLine.EndY = rsMin(stResSize.h - 1, (int)(stPoint.y + stDrawLineInfo.u32BorderWidth + s32VLineLen + s32ResultBorderWidth));
                stDrawLineInfo.veLine.push_back(stLine);

                vLineInfo.push_back(stDrawLineInfo);
            }
        }
    }
}
 void ThermalFunc::DrawOsd::GetResultTextInfo(int s32Chn, Resolution_E eRes, std::vector<RS_DrawTextInfo_T> &vTextInfo)
{
    const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
    GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);

    std::string sUnitName;
    if (pstMeasureParam->TempUnit == 0)
    {
        sUnitName = "°C";
    }
    else if (pstMeasureParam->TempUnit == 1)
    {
        sUnitName = "°F";
    }
    else if (pstMeasureParam->TempUnit == 2)
    {
        sUnitName = "K";
    }

    int s32TextPixelSize = 0, s32RowSpacing = 0;
    GetTextParam(eRes, s32TextPixelSize, s32RowSpacing);

    RS_DrawTextInfo_T stDrawTextInfo{};
    stDrawTextInfo.u32PixelSize = s32TextPixelSize;
    stDrawTextInfo.u32RowSpacing = s32RowSpacing;

    if (pstMeasureParam->DisaplyColor == 0)
    {
        stDrawTextInfo.u32Color = RS_OSD_COLOR_WHITE;
    }
    else if (pstMeasureParam->DisaplyColor == 1)
    {
        stDrawTextInfo.u32Color = RS_OSD_COLOR_BLACK;
    }
    else if (pstMeasureParam->DisaplyColor == 2)
    {
        stDrawTextInfo.u32Color = RS_OSD_COLOR_RED;
    }
    else if (pstMeasureParam->DisaplyColor == 3)
    {
        stDrawTextInfo.u32Color = RS_OSD_COLOR_GREEN;
    }
    else if (pstMeasureParam->DisaplyColor == 4)
    {
        stDrawTextInfo.u32Color = RS_OSD_COLOR_BLUE;
    }

    
    if (CHK_BIT(&pstMeasureParam->DisplayTempOnPlace, s32Chn))
    {
        std::map<int, std::vector<std::string>> mapText;
        for (int s32RuleId = 0; s32RuleId < MAX_MEASUREMENT_RULE_NUM; s32RuleId++)
        {
            auto iter_temp = ThermalFunc::Instance()->m_mapMeasureResult.find(s32RuleId);
            if (iter_temp != ThermalFunc::Instance()->m_mapMeasureResult.end())
            {
                char s8Text[MEDIA_MAX_OSD_TEXT_LEN]{};
                rs_sprintf_s(s8Text, sizeof(s8Text), "ID: %d", s32RuleId + 1);
                mapText[s32RuleId].push_back(s8Text);

                if (pstMeasureParam->DisplayMaxTemp && (pstMeasureParam->RuleInfo[s32RuleId].RuleType != 0))
                {
                    rs_memset_s(s8Text, sizeof(s8Text), 0, sizeof(s8Text));
                    rs_sprintf_s(s8Text, sizeof(s8Text), "MAX: %.1f%s", iter_temp->second.fMaxValue, sUnitName.c_str());
                    mapText[s32RuleId].push_back(s8Text);
                }

                if (pstMeasureParam->DisplayAverageTemp)
                {
                    rs_memset_s(s8Text, sizeof(s8Text), 0, sizeof(s8Text));
                    rs_sprintf_s(s8Text, sizeof(s8Text), "AVG: %.1f%s", iter_temp->second.fAverValue, sUnitName.c_str());
                    mapText[s32RuleId].push_back(s8Text);
                }

                if (pstMeasureParam->DisplayMinTemp && (pstMeasureParam->RuleInfo[s32RuleId].RuleType != 0))
                {
                    rs_memset_s(s8Text, sizeof(s8Text), 0, sizeof(s8Text));
                    rs_sprintf_s(s8Text, sizeof(s8Text), "MIN: %.1f%s", iter_temp->second.fMinValue, sUnitName.c_str());
                    mapText[s32RuleId].push_back(s8Text);
                }
            }
        }

        
        if (pstMeasureParam->DisplayPos == 0) // Near Target
        {
            for (auto iter_text = mapText.begin(); iter_text != mapText.end(); iter_text++)
            {
                auto iter_pos = mapResultTextInfo[s32Chn][eRes].find(iter_text->first);
                if (iter_pos == mapResultTextInfo[s32Chn][eRes].end())
                {
                    continue;
                }

                stDrawTextInfo.vText = iter_text->second;
                stDrawTextInfo.stPoint.x = iter_pos->second.X;
                stDrawTextInfo.stPoint.y = iter_pos->second.Y;
                vTextInfo.push_back(stDrawTextInfo);
            }
        }
        else if (pstMeasureParam->DisplayPos == 1) // Top Left
        {
            
            stDrawTextInfo.vText.clear();
            for (auto iter_text = mapText.begin(); iter_text != mapText.end(); iter_text++)
            {
                for (auto iter = iter_text->second.begin(); iter != iter_text->second.end(); iter++)
                {
                    stDrawTextInfo.vText.push_back(*iter);
                }
            }

            stDrawTextInfo.stPoint = {0, 0};
            vTextInfo.push_back(stDrawTextInfo);

            
            for (auto iter_text = mapText.begin(); iter_text != mapText.end(); iter_text++)
            {
                auto iter_pos = mapResultTextInfo[s32Chn][eRes].find(iter_text->first);
                if (iter_pos == mapResultTextInfo[s32Chn][eRes].end())
                {
                    continue;
                }

                stDrawTextInfo.vText.clear();
                stDrawTextInfo.vText.push_back(iter_text->second[0]);
                stDrawTextInfo.stPoint.x = iter_pos->second.X;
                stDrawTextInfo.stPoint.y = iter_pos->second.Y;
                vTextInfo.push_back(stDrawTextInfo);
            }
        }
    }

    
    if (pstMeasureParam->ColorBarSwitch && (s32Chn == 1))
    {
        auto iter_temp = ThermalFunc::Instance()->m_mapMeasureResult.find(GLOBAL_MEASURERULE_ID);
        if (iter_temp != ThermalFunc::Instance()->m_mapMeasureResult.end())
        {
            
            {
                
                char s8Text[MEDIA_MAX_OSD_TEXT_LEN]{};
                rs_sprintf_s(s8Text, sizeof(s8Text), "%.1f%s", iter_temp->second.fMinValue, sUnitName.c_str());
                stDrawTextInfo.vText.clear();
                stDrawTextInfo.vText.push_back(s8Text);
                stDrawTextInfo.stPoint.x = mapBarTextInfo[eRes][0].X;
                stDrawTextInfo.stPoint.y = mapBarTextInfo[eRes][0].Y;
                vTextInfo.push_back(stDrawTextInfo);
            }

            
            {
                
                char s8Text[MEDIA_MAX_OSD_TEXT_LEN]{};
                rs_sprintf_s(s8Text, sizeof(s8Text), "%.1f%s", iter_temp->second.fMaxValue, sUnitName.c_str());
                stDrawTextInfo.vText.clear();
                stDrawTextInfo.vText.push_back(s8Text);
                stDrawTextInfo.stPoint.x = mapBarTextInfo[eRes][1].X;
                stDrawTextInfo.stPoint.y = mapBarTextInfo[eRes][1].Y;
                vTextInfo.push_back(stDrawTextInfo);
            }
        }
    }
}
 void ThermalFunc::DrawOsd::DrawMeasureResult(int s32Chn, MENC_STREAM_TYPE_E eStreamType, Resolution_E eRes)
{
    if ((eStreamType != MENC_TYPE_BIGSTREAM) &&
        (eStreamType != MENC_TYPE_SMALLSTREAM) &&
        (eStreamType != MENC_TYPE_MOBILESTREAM) &&
        (eStreamType != MENC_TYPE_SNAP))
    {
        CDEBUG(DBG_COLOR_RED, "[CH%d] eStreamType = %d not support", s32Chn + 1, eStreamType);
        return;
    }

    const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
    GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
#ifdef _SUPPORT_PIC_PRIVACY_
    if (pstOsdParam[s32Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch)
#endif
    {
        return;
    }

    std::vector<RS_DrawLineInfo_T> vLineInfo;
    std::vector<RS_DrawTextInfo_T> vTextInfo;

    GetResultLineInfo(s32Chn, eRes, vLineInfo);
    GetResultTextInfo(s32Chn, eRes, vTextInfo);

    
    if (RS_SUCCESS != CIntfMedia::Instance()->DrawMeasureResult(s32Chn, eStreamType, vLineInfo, vTextInfo))
    {
        CDEBUG(DBG_COLOR_RED, "[CH%d] DrawMeasureResult failed, eStreamType = %d", s32Chn + 1, eStreamType);
    }
}


void ThermalFunc::DrawOsd::DrawOsdThread()
{
    prctl(PR_SET_NAME, (unsigned long)"ThermalDrawOsdThread", 0, 0, 0);

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        for (int s32StreamType = 0; s32StreamType < MENC_TYPE_BUTT; s32StreamType++)
        {
            Resolution_E eRes = GetStreamCurRes(s32Chn, s32StreamType);
            if (eRes == RES_MAX)
            {
                continue;
            }

            
            DrawMeasureRule(s32Chn, (MENC_STREAM_TYPE_E)s32StreamType, eRes);

            
            if (s32Chn == 1)
            {
                DrawBar((MENC_STREAM_TYPE_E)s32StreamType, eRes);
            }
        }
    }

    while (bThreadRun)
    {
        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
            for (int s32StreamType = 0; s32StreamType < MENC_TYPE_BUTT; s32StreamType++)
            {
                Resolution_E eRes = GetStreamCurRes(s32Chn, s32StreamType);
                if (eRes == RES_MAX)
                {
                    continue;
                }

                DrawMeasureResult(s32Chn, (MENC_STREAM_TYPE_E)s32StreamType, eRes);
            }
        }

        usleep(500 * 1000);
    }

    
    for (int s32StreamType = 0; s32StreamType < MENC_TYPE_BUTT; s32StreamType++)
    {
        if (RS_SUCCESS != CIntfMedia::Instance()->DisableThermalOsdPic(1, (MENC_STREAM_TYPE_E)s32StreamType))
        {
            CDEBUG(DBG_COLOR_RED, "DisableThermalOsdPic failed, s32StreamType = %d", s32StreamType);
        }

        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
            if (RS_SUCCESS != CIntfMedia::Instance()->DisableMeasureResult(s32Chn, (MENC_STREAM_TYPE_E)s32StreamType))
            {
                CDEBUG(DBG_COLOR_RED, "[CH%d] DisableMeasureResult failed, s32StreamType = %d", s32Chn + 1, s32StreamType);
            }

            if (RS_SUCCESS != CIntfMedia::Instance()->DisableMeasureRule(s32Chn, (MENC_STREAM_TYPE_E)s32StreamType))
            {
                CDEBUG(DBG_COLOR_RED, "[CH%d] DisableMeasureRule failed, s32StreamType = %d", s32Chn + 1, s32StreamType);
            }
        }
    }
}
#endif

ThermalFunc::ThermalFunc()
{
    m_pstProcFrame = NULL;
    m_pstDrawOsd = NULL;
}

ThermalFunc::~ThermalFunc()
{
    if (m_pstProcFrame)
    {
        delete m_pstProcFrame;
        m_pstProcFrame = NULL;
    }

    if (m_pstDrawOsd)
    {
        delete m_pstDrawOsd;
        m_pstDrawOsd = NULL;
    }
}
 void ThermalFunc::RestartThermalOsdCb(int s32Chn, Resolution_E eRes)
{
    RsMuteLock::RsObjLock Lock(m_DrawOsdLock);
    if (m_pstDrawOsd)
    {
        m_pstDrawOsd->HandleSnapResChange(s32Chn, eRes);
    }
}


void ThermalFunc::Init()
{
#ifdef __PLATFORM_MTK_SSC379G__
    
    

    std::string sBinPath = "/mnt/sensor_configs/rtd2121w/rtd2121w.bin";
    if (-1 != access(sBinPath.c_str(), 0))
    {
        SensorConfig::Instance()->dateLoad(1, (char *)sBinPath.c_str());
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "File does not exist, sBinPath:%s", sBinPath.c_str());
    }

    ThermalManage::Instance()->SetIspParam();

    CIntfMedia::Instance()->SetRestartThermalOsdCb(std::bind(&ThermalFunc::RestartThermalOsdCb, this, std::placeholders::_1, std::placeholders::_2));
#endif

    UpdateProcFrame();
    UpdateDrawOsd();
}


void ThermalFunc::DeInit()
{
    UpdateProcFrame(true);
    UpdateDrawOsd(true);
}

#ifdef __PLATFORM_MTK_SSC379G__


void ThermalFunc::GetNucFrameCb(const Thermal::FrameInfo_S &stFrameInfo)
{
    if (m_pstProcFrame)
    {
        m_pstProcFrame->SendFrameToIsp(stFrameInfo);
    }
}
#endif
 void ThermalFunc::ExchangePseudoColor(char *ps8Data, const RS_VIDEO_FRAME_INFO_S &stThermalFrame)
{
    if (ps8Data == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "ps8Data is null");
        return;
    }

    const IpcSysJsonPara::ColorParam_t *pstColorParam = NULL;
    GetStructPtrM(pstColorParam, IpcSysJsonPara::ColorParam_t, IpcSysJsonPara::TYPE_RECORD_COLOR);

    if (pstColorParam[1].Palette != 0) 
    {
        
        seint::IntImg stImg{};
        MediaImgToIntImg(stThermalFrame, stImg);
        stImg.vir[0] = ps8Data;

        
        if (0 != seint::thermColormap(intfbuf::to_in(std::move(stImg)),
                                      (seint::ColormapTypes)ExchangePseudoColorType(pstColorParam[1].Palette)))
        {
            CDEBUG(DBG_COLOR_RED, "seint::thermColormap failed");
        }
    }
}
 Rect_t ThermalFunc::GetImgFusionPos(Size_t stOpticsRes)
{
    const IpcSysJsonPara::ThermalCameraParam_t *pstTempCamera = NULL;
    GetStructPtrM(pstTempCamera, IpcSysJsonPara::ThermalCameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_TEMR_CAMERA);

    
    
    double dOptics_Sensor_H = 2688 * 0.002, dOptics_Sensor_V = 1944 * 0.002,
           dThermal_Sensor_H = 256 * 0.012, dThermal_Sensor_V = 192 * 0.012;

    
    double dOptics_Focus = 0, dThermal_Focus = 0;
    std::string sLensFocus = ProductType::Instance()->GetProductTypeInfo()->ThermalLensFocus;
    if (sLensFocus == "3236")
    {
        dOptics_Focus = 4.0;
        dThermal_Focus = 3.2;
    }
    else if (sLensFocus == "0736")
    {
        dOptics_Focus = 4.0;
        dThermal_Focus = 7.0;
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "Not match sLensFocus = %s", sLensFocus.c_str());
        return {0, 0, stOpticsRes.w, stOpticsRes.h};
    }

    
    double dFocus_Distance_H = 40;
#if defined(__PLATFORM_NT9852X__)
    double dFocus_Distance_A = 13.895;
#elif defined(__PLATFORM_MTK_SSC379G__)
    double dFocus_Distance_A = 8.985;
#endif

    
    double dOptics_ActualWidth_H = (pstTempCamera->FusionDistance * 10.0 + dThermal_Focus + dFocus_Distance_A) *
                                   dOptics_Sensor_H / dOptics_Focus,
           dOptics_ActualWidth_V = (pstTempCamera->FusionDistance * 10.0 + dThermal_Focus + dFocus_Distance_A) *
                                   dOptics_Sensor_V / dOptics_Focus,
           dThermal_ActualWidth_H = pstTempCamera->FusionDistance * 10.0 * dThermal_Sensor_H / dThermal_Focus,
           dThermal_ActualWidth_V = pstTempCamera->FusionDistance * 10.0 * dThermal_Sensor_V / dThermal_Focus;

    
    
    Rect_t stRect{};
    stRect.X = (dOptics_ActualWidth_H / 2 - dFocus_Distance_H - dThermal_ActualWidth_H / 2) *
               stOpticsRes.w / dOptics_ActualWidth_H;
    stRect.Y = (dOptics_ActualWidth_V / 2 - dThermal_ActualWidth_V / 2) * stOpticsRes.h / dOptics_ActualWidth_V;
    stRect.Width = dThermal_ActualWidth_H * stOpticsRes.w / dOptics_ActualWidth_H;
    stRect.Height = (float)stRect.Width * stOpticsRes.h / stOpticsRes.w;

    
    if (pstTempCamera->HorizontalTrim)
    {
        stRect.X += pstTempCamera->HorizontalTrim * stOpticsRes.w / 640;
    }
    if (pstTempCamera->VerticalTrim)
    {
        stRect.Y += pstTempCamera->VerticalTrim * stOpticsRes.h / 480;
    }

    
    if (stRect.Width > stOpticsRes.w)
    {
        CDEBUG(DBG_COLOR_YELLOW, "stRect.Width = %d > stOpticsRes.w = %d", stRect.Width, stOpticsRes.w);
        stRect.X = 0;
        stRect.Width = stOpticsRes.w;
    }
    if (stRect.Height > stOpticsRes.h)
    {
        CDEBUG(DBG_COLOR_YELLOW, "stRect.Height = %d > stOpticsRes.h = %d", stRect.Height, stOpticsRes.h);
        stRect.Y = 0;
        stRect.Height = stOpticsRes.h;
    }
    if (stRect.X < 0)
    {
        CDEBUG(DBG_COLOR_YELLOW, "stRect.X = %d < 0", stRect.X);
        stRect.X = 0;
    }
    else if (stRect.X + stRect.Width > stOpticsRes.w)
    {
        CDEBUG(DBG_COLOR_YELLOW, "stRect.X = %d + stRect.Width = %d > stOpticsRes.w = %d",
               stRect.X, stRect.Width, stOpticsRes.w);
        stRect.X = stOpticsRes.w - stRect.Width;
    }
    if (stRect.Y < 0)
    {
        CDEBUG(DBG_COLOR_YELLOW, "stRect.Y = %d < 0", stRect.Y);
        stRect.Y = 0;
    }
    else if (stRect.Y + stRect.Height > stOpticsRes.h)
    {
        CDEBUG(DBG_COLOR_YELLOW, "stRect.Y = %d + stRect.Height = %d > stOpticsRes.h = %d",
               stRect.Y, stRect.Height, stOpticsRes.h);
        stRect.Y = stOpticsRes.h - stRect.Height;
    }

    DEBUG("[%d * %d] X = %d, Y = %d, W = %d, H = %d",
          stOpticsRes.w, stOpticsRes.h, stRect.X, stRect.Y, stRect.Width, stRect.Height);
    return stRect;
}



void ThermalFunc::UpdateProcFrame(bool bForceStop)
{
    CDEBUG(DBG_COLOR_BLUE, "bForceStop = %d", bForceStop);

    RsMuteLock::RsObjLock Lock(m_ProcFrameLock);
    if (bForceStop && m_pstProcFrame)
    {
        delete m_pstProcFrame;
        m_pstProcFrame = NULL;
    }
    else if ((bForceStop == false) && (m_pstProcFrame == NULL))
    {
        m_pstProcFrame = new ProcFrame;
    }
}



void ThermalFunc::UpdateDrawOsd(bool bForceStop)
{
    CDEBUG(DBG_COLOR_BLUE, "bForceStop = %d", bForceStop);

    RsMuteLock::RsObjLock Lock(m_DrawOsdLock);
    if (bForceStop && m_pstDrawOsd)
    {
        delete m_pstDrawOsd;
        m_pstDrawOsd = NULL;
    }
    else if (bForceStop == false)
    {
        OsdType_E eOsdType = OSD_TYPE_MAX;
#ifdef _SUPPORT_PIC_PRIVACY_
        eOsdType = OSD_CHN_PRIVACY_PIC;
#endif
        const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
        GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);

        
        if (pstOsdParam[0][eOsdType].OSDSwitch && pstOsdParam[1][eOsdType].OSDSwitch)
        {
            if (m_pstDrawOsd)
            {
                delete m_pstDrawOsd;
                m_pstDrawOsd = NULL;
            }
        }
        else
        {
            const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
            GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);

            if (pstMeasureParam->ChnSwitch && pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_MEASURE, 1))
            {
                bool bNeedDraw = false;
                if (pstMeasureParam->ColorBarSwitch)
                {
                    bNeedDraw = true;
                }
                else
                {
                    for (int i = 0; i < MAX_MEASUREMENT_RULE_NUM; i++)
                    {
                        if (pstMeasureParam->RuleInfo[i].RuleSwitch == 1)
                        {
                            bNeedDraw = true;
                            break;
                        }
                    }
                }

                if (bNeedDraw && (m_pstDrawOsd == NULL))
                {
                    m_pstDrawOsd = new DrawOsd;
                }
                else if ((bNeedDraw == false) && m_pstDrawOsd)
                {
                    delete m_pstDrawOsd;
                    m_pstDrawOsd = NULL;
                }
#ifdef __PLATFORM_MTK_SSC379G__ 
                else if (bNeedDraw && m_pstDrawOsd)
                {
                    delete m_pstDrawOsd;
                    m_pstDrawOsd = new DrawOsd;
                }
#endif
            }
            else if (m_pstDrawOsd)
            {
                delete m_pstDrawOsd;
                m_pstDrawOsd = NULL;
            }
        }
    }
}



void ThermalFunc::UpdateTempData(const std::map<unsigned int, Thermal::MeasureResult_S> &mapResult)
{
    m_mapMeasureResult = mapResult;
}
#endif
