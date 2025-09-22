#ifdef _SUPPORT_2D_PRIVACYZONE_CHANGE_

#include "privacyzone.h"
#include "commonfunc.h"
#include "json_param_manage.h"
#include "operationfocus.h"
#include "systimemanage.h"
#include "sdkcp_manage.h"
#include "mediamanage.h"
#include <sys/prctl.h>

#ifndef PI
#define PI 3.1415926535898
#endif


static void CartToSph(float x, float y, float z, float &panRad, float &tiltRad, float &r)
{
    r = std::sqrt(std::pow(x, 2) + std::pow(y, 2) + std::pow(z, 2));
    panRad = std::atan2(y, x);
    tiltRad = std::asin(z / r);
}


static void SphToCart(float panRad, float tiltRad, float r, float &x, float &y, float &z)
{
    x = r * std::cos(panRad) * std::cos(tiltRad);
    y = r * std::sin(panRad) * std::cos(tiltRad);
    z = r * std::sin(tiltRad);
}


static Vector3f CoordinateTransform(Vector3f st3dPoint, const Vector3f &vec3fMove, float rotateX, float rotateY, float rotateZ)
{
    st3dPoint += vec3fMove;
    Matrix3f mat3f{};
    mat3f.InitRotateTransform(rotateX, rotateY, rotateZ);
    st3dPoint = mat3f * st3dPoint;
    return st3dPoint;
}
 static Vector3f ScreenToCart(Point_t st2dPoint, float fHAngle, float fVAngle)
{
    float fPanTmp = 0, fTiltTmp = 0, fRTmp = 0, fX = st2dPoint.x - 704 / 2, fY = st2dPoint.y - 576 / 2;
    fY *= (704 / 576) / (std::tan(fHAngle * 1.03 / 2) / std::tan(fVAngle * 1.03 / 2)); 
    float h = (704 / 2) / std::tan(fHAngle * 1.03 / 2), r = (704 / 2) / std::sin(fHAngle * 1.03 / 2);

    
    Vector3f st3dPoint = {fX, fY, -h};

    
    CartToSph(st3dPoint.x, st3dPoint.y, st3dPoint.z, fPanTmp, fTiltTmp, fRTmp); 
    fTiltTmp = -(PI / 2 - fHAngle * 1.03 * sqrt(fX * fX + fY * fY) / 704);      
    SphToCart(fPanTmp, fTiltTmp, r, st3dPoint.x, st3dPoint.y, st3dPoint.z);

    
    st3dPoint = CoordinateTransform(st3dPoint, Vector3f(0, 0, 0), -PI / 2, 0, 0);
    st3dPoint = CoordinateTransform(st3dPoint, Vector3f(0, 0, 0), 0, 0, PI / 2);

    return st3dPoint;
}
 static bool CartToScreen(unsigned char u8Chn, Vector3f st3dPoint, Point_t &st2dPoint, float fHAngle, float fVAngle)
{
    st3dPoint = CoordinateTransform(st3dPoint, Vector3f(0, 0, 0), 0, 0, 0 - PI / 2);
    st3dPoint = CoordinateTransform(st3dPoint, Vector3f(0, 0, 0), 0 + PI / 2, 0, 0);

    
    float fPanTmp = 0, fTiltTmp = 0, fRTmp = 0;
    CartToSph(st3dPoint.x, st3dPoint.y, st3dPoint.z, fPanTmp, fTiltTmp, fRTmp); 
    if (fTiltTmp < -PI / 2 || fTiltTmp > 0)
    {
        return false;
    }

    auto xyr = (fTiltTmp + PI / 2) * 704 / (fHAngle * 1.03); 
    st3dPoint.x = xyr * std::cos(fPanTmp);
    st3dPoint.y = xyr * std::sin(fPanTmp);

    
    st2dPoint.x = std::round(st3dPoint.x);
    st2dPoint.x += 704 / 2;
    auto yscale = (704 / 576) / (std::tan(fHAngle * 1.03 / 2) / std::tan(fVAngle * 1.03 / 2)); 
    st2dPoint.y = std::round(st3dPoint.y / yscale);
    st2dPoint.y += 576 / 2;

    return true;
}
 void PrivacyZone::CalcViewAngle(unsigned char u8Chn, unsigned int u32ZoomValue, float &fHAngle, float &fVAngle)
{
    float fFocus = (float)RangeMap(u32ZoomValue, 0, m_stLenParam[u8Chn].u32MaxZoomValue,
                                   m_stLenParam[u8Chn].fMinFocalLen * 1000, m_stLenParam[u8Chn].fMaxFocalLen * 1000) /
                   1000;
    fHAngle = 2 * atan(m_stSensorParam[u8Chn].fWidth / 2 / fFocus);
    fVAngle = 2 * atan(m_stSensorParam[u8Chn].fHeight / 2 / fFocus);
}
 Rect_t PrivacyZone::CalcRect(unsigned char u8Chn, unsigned char u8Index)
{
    float fHAngle = 0, fVAngle = 0;
    CalcViewAngle(u8Chn, m_u32CurZoomValue[u8Chn], fHAngle, fVAngle);

    Point_t stPoint[4]{};
    for (int i = 0; i < 4; i++)
    {
        if (false == CartToScreen(u8Chn, m_st3dPos[u8Chn][u8Index][i], stPoint[i], fHAngle, fVAngle))
        {
            rs_memset_s(stPoint, sizeof(stPoint), 0, sizeof(stPoint));
            break;
        }
    }

    int xMin = std::min(std::min(std::min(stPoint[0].x, stPoint[1].x), stPoint[2].x), stPoint[3].x),
        yMin = std::min(std::min(std::min(stPoint[0].y, stPoint[1].y), stPoint[2].y), stPoint[3].y),
        xMax = std::max(std::max(std::max(stPoint[0].x, stPoint[1].x), stPoint[2].x), stPoint[3].x),
        yMax = std::max(std::max(std::max(stPoint[0].y, stPoint[1].y), stPoint[2].y), stPoint[3].y);
    xMin = std::max(std::min(xMin, 704), 0);
    yMin = std::max(std::min(yMin, 576), 0);
    xMax = std::max(std::min(xMax, 704), 0);
    yMax = std::max(std::min(yMax, 576), 0);

    return {xMin, yMin, xMax - xMin, yMax - yMin};
}


void PrivacyZone::Init()
{
    int chnNum = GetMaxChnNum();
    if(chnNum > MAX_CHN_NUM)
    {
        chnNum = MAX_CHN_NUM;
    }
    for (unsigned char u8Chn = 0; u8Chn < chnNum; u8Chn++)
    {
        if (false == MediaManage::IsChnSupportCover(u8Chn))
        {
            continue;
        }

        SavePrivacyZoneParam(u8Chn);

        m_bThreadRun[u8Chn] = true;
        m_ThreadObj[u8Chn] = std::thread(&PrivacyZone::Thread, this, u8Chn);
        m_ThreadObj[u8Chn].detach();
    }

    DEBUG("ok");
}
 void PrivacyZone::SavePrivacyZoneParam(unsigned char u8Chn, unsigned char u8IndexBit)
{
    if (false == MediaManage::IsChnSupportCover(u8Chn))
    {
        return;
    }

    IpcSysJsonPara::CoverParam_t stCover[MAX_CHN_NUM][MAX_COVER_NUM]{};
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_COVER, stCover);

    for (unsigned char u8Index = 0; u8Index < MAX_COVER_NUM; u8Index++)
    {
        
        if (CHK_BIT(&u8IndexBit, u8Index))
        {
            float fHAngle = 0, fVAngle = 0;
            CalcViewAngle(u8Chn, stCover[u8Chn][u8Index].BallZoom, fHAngle, fVAngle);

            Rect_t stRect = stCover[u8Chn][u8Index].Rect;

            if (IpcSysJsonPara::IpcJParmManage::Instance().getFuncSwitch()->IsNeedFlip)
            {
                RotateRect(&stRect, 2, &stRect);
            }

            Point_t stPoint[4]{{stRect.X, stRect.Y},
                               {stRect.X + stRect.Width, stRect.Y},
                               {stRect.X, stRect.Y + stRect.Height},
                               {stRect.X + stRect.Width, stRect.Y + stRect.Height}};

            
            for (int i = 0; i < 4; i++)
            {
                m_st3dPos[u8Chn][u8Index][i] = ScreenToCart(stPoint[i], fHAngle, fVAngle);
            }

            m_stCoverParam[u8Chn][u8Index].stRect = stRect;
        }

        stCover[u8Chn][u8Index].Rect = m_stCoverParam[u8Chn][u8Index].stRect;
    }

    SdkCpManage::Instance()->SetChnParam(u8Chn, IpcSysJsonPara::TYPE_LIVE_COVER, stCover);
}



void PrivacyZone::Thread(unsigned char u8Chn)
{
    std::string sThreadName = "CH" + std::to_string(u8Chn + 1) + "_PrivacyZoneThread";
    prctl(PR_SET_NAME, (unsigned long)sThreadName.c_str(), 0, 0, 0);

    bool bCoverEnable = false;
    unsigned int u32LastZoomValue = 0, u32MaxValue = 0, u32LastSec = 0, u32CurSec = 0;
    OperationAF *pOperationAF = OperationAFManager::Instance()->Get(u8Chn);

    IpcSysJsonPara::CoverParam_t stCover[MAX_CHN_NUM][MAX_COVER_NUM]{};

    while (m_bThreadRun[u8Chn])
    {
        bCoverEnable = false;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_COVER, stCover);

        for (unsigned char u8Index = 0; u8Index < MAX_COVER_NUM; u8Index++)
        {
            if (stCover[u8Chn][u8Index].CoverEnable && stCover[u8Chn][u8Index].CoverSwitch)
            {
                bCoverEnable = true;
                break;
            }
        }

        
        
        pOperationAF->Rs_GetAutoFocusValue(AF_GET_ZOOM_VALUE, &u32MaxValue, &m_u32CurZoomValue[u8Chn]);

        
        if (bCoverEnable == false)
        {
            usleep(100000);
            continue;
        }

        u32CurSec = SysTimeManage::GetClockMonotonicSec();
        if (u32LastSec == 0)
        {
            u32LastSec = u32CurSec;
        }

        if (u32LastZoomValue != m_u32CurZoomValue[u8Chn])
        {
            u32LastZoomValue = m_u32CurZoomValue[u8Chn];
            u32LastSec = u32CurSec;

            for (unsigned char u8Index = 0; u8Index < MAX_COVER_NUM; u8Index++)
            {
                if (stCover[u8Chn][u8Index].CoverEnable && stCover[u8Chn][u8Index].CoverSwitch)
                {
                    m_stCoverParam[u8Chn][u8Index].stRect = CalcRect(u8Chn, u8Index);

                    if ((m_stCoverParam[u8Chn][u8Index].stRect.Width <= 0) ||
                        (m_stCoverParam[u8Chn][u8Index].stRect.Height <= 0))
                    {
                        
                        
                        m_stCoverParam[u8Chn][u8Index].bEnable = false;
                        m_stCoverParam[u8Chn][u8Index].stRect = {0, 0, 4, 4};
                    }
                    else
                    {
                        m_stCoverParam[u8Chn][u8Index].bEnable = true;
                    }
                }
                else
                {
                    m_stCoverParam[u8Chn][u8Index].bEnable = false;
                    m_stCoverParam[u8Chn][u8Index].stRect = {0, 0, 4, 4};
                }

                stCover[u8Chn][u8Index].CoverEnable = m_stCoverParam[u8Chn][u8Index].bEnable;
                stCover[u8Chn][u8Index].CoverSwitch = m_stCoverParam[u8Chn][u8Index].bEnable;
                stCover[u8Chn][u8Index].Rect = m_stCoverParam[u8Chn][u8Index].stRect;
            }

            SdkCpManage::Instance()->SetChnParam(u8Chn, IpcSysJsonPara::TYPE_LIVE_COVER, stCover, true);
        }
        else if (u32CurSec - u32LastSec >= 20)
        {
            
            RsCondLock::RsObjLock lock(m_CondLock[u8Chn]);
            m_CondLock[u8Chn].wait();
            u32LastSec = 0;
        }

        usleep(10000);
    }
}

PrivacyZone::PrivacyZone()
{
    ReadOnlyparam_t stReadOnlyparam{};
    if (RS_FALSE == pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam))
    {
        CDEBUG(DBG_COLOR_RED, "ReadBackupParam failed");
    }

    for (unsigned char u8Chn = 0; u8Chn < GetMaxChnNum(); u8Chn++)
    {
        
        {
            float fMaxHPixel = 0, fMaxVPixel = 0, fUnitPixel = 0;
            if (u8Chn < MAX_CHN_NUM)
            {
                SensorType_E eSensorType = (SensorType_E)ProductType::Instance()->GetProductTypeInfo()->sensorType[u8Chn];

                if (eSensorType == SENSOR_SC8238_4K)
                {
                    fMaxHPixel = 3840;
                    fMaxVPixel = 2160;
                    fUnitPixel = 1.5;
                }
                else if (eSensorType == SENSOR_SC500AI)
                {
                    fMaxHPixel = 2880;
                    fMaxVPixel = 1620;
                    fUnitPixel = 2.0;
                }
                else if (eSensorType == SENSOR_IMX307_2M)
                {
                    fMaxHPixel = 1920;
                    fMaxVPixel = 1080;
                    fUnitPixel = 2.9;
                }
                else if (eSensorType == SENSOR_IMX415)
                {
                    fMaxHPixel = 3840;
                    fMaxVPixel = 2160;
                    fUnitPixel = 1.45;
                }
                else if (eSensorType == SENSOR_SC200AI)
                {
                    fMaxHPixel = 1920;
                    fMaxVPixel = 1080;
                    fUnitPixel = 2.9;
                }
                else if (eSensorType == SENSOR_SC5238)
                {
                    fMaxHPixel = 2560;
                    fMaxVPixel = 1920;
                    fUnitPixel = 1.998;
                }
                else if (eSensorType == SENSOR_SC2336)
                {
                    fMaxHPixel = 1920;
                    fMaxVPixel = 1080;
                    fUnitPixel = 2.65;
                }
                else if (eSensorType == SENSOR_SP2305_2M)
                {
                    fMaxHPixel = 1920;
                    fMaxVPixel = 1080;
                    fUnitPixel = 3.0;
                }
                else if (eSensorType == SENSOR_OV2735)
                {
                    fMaxHPixel = 1920;
                    fMaxVPixel = 1080;
                    fUnitPixel = 3.0;
                }
                else if (eSensorType == SENSOR_OS05A20)
                {
                    fMaxHPixel = 2592;
                    fMaxVPixel = 1944;
                    fUnitPixel = 2.02;
                }
                else if (eSensorType == SENSOR_OV12895_9M)
                {
                    fMaxHPixel = 4096;
                    fMaxVPixel = 3072;
                    fUnitPixel = 1.4;
                }
                else if (eSensorType == SENSOR_SC850SL)
                {
                    fMaxHPixel = 3840;
                    fMaxVPixel = 2160;
                    fUnitPixel = 2.0;
                }
                else if (eSensorType == SENSOR_SC401AI)
                {
                    fMaxHPixel = 2560;
                    fMaxVPixel = 1440;
                    fUnitPixel = 2.0;
                }
                else if (eSensorType == SENSOR_SC2330)
                {
                    fMaxHPixel = 1920;
                    fMaxVPixel = 1080;
                    fUnitPixel = 2.9;
                }
                else if (eSensorType == SENSOR_SC4210)
                {
                    fMaxHPixel = 2560;
                    fMaxVPixel = 1440;
                    fUnitPixel = 3.0;
                }
                else if (eSensorType == SENSOR_OS08C10)
                {
                    fMaxHPixel = 3840;
                    fMaxVPixel = 2160;
                    fUnitPixel = 1.5;
                }
                else
                {
                    CDEBUG(DBG_COLOR_RED, "[CH%d] Not match eSensorType = %d", u8Chn + 1, eSensorType);
                }
            }
            m_stSensorParam[u8Chn] = {fMaxHPixel * fUnitPixel / 1000, fMaxVPixel * fUnitPixel / 1000};
        }

        
        {
            LEN_TYPE_E eLenType = (LEN_TYPE_E)stReadOnlyparam.FunctionParam.LenTypeFunc;

            if (eLenType == LEN_YT30028FB)
            {
                m_stLenParam[u8Chn].fMaxFocalLen = 10.513;
                m_stLenParam[u8Chn].fMinFocalLen = 3.269;
                m_stLenParam[u8Chn].u32MaxZoomValue = 2342;
            }
            else if (eLenType == LEN_YT30031FB)
            {
                m_stLenParam[u8Chn].fMaxFocalLen = 9.521;
                m_stLenParam[u8Chn].fMinFocalLen = 3.498;
                m_stLenParam[u8Chn].u32MaxZoomValue = 2342;
            }
            else if (eLenType == LEN_YT_3017FB)
            {
                m_stLenParam[u8Chn].fMaxFocalLen = 6.768;
                m_stLenParam[u8Chn].fMinFocalLen = 42.402;
                m_stLenParam[u8Chn].u32MaxZoomValue = 2342;
            }
            else if (eLenType == LEN_YT30035FB)
            {
                m_stLenParam[u8Chn].fMaxFocalLen = 9.292;
                m_stLenParam[u8Chn].fMinFocalLen = 3.251;
                m_stLenParam[u8Chn].u32MaxZoomValue = 2469;
            }
            else if (eLenType == LEN_YT30033FB)
            {
                m_stLenParam[u8Chn].fMaxFocalLen = 9.33;
                m_stLenParam[u8Chn].fMinFocalLen = 4.38;
                m_stLenParam[u8Chn].u32MaxZoomValue = 2478;
            }
            else if (eLenType == LEN_HD027135FB)
            {
                m_stLenParam[u8Chn].fMaxFocalLen = 9.85;
                m_stLenParam[u8Chn].fMinFocalLen = 3.22;
                m_stLenParam[u8Chn].u32MaxZoomValue = 1371;
            }
            else if (eLenType == LEN_HD03135FB)
            {
                m_stLenParam[u8Chn].fMaxFocalLen = 9.85;
                m_stLenParam[u8Chn].fMinFocalLen = 3.53;
                m_stLenParam[u8Chn].u32MaxZoomValue = 1307;
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "[CH%d] Not match eLenType = %d", u8Chn + 1, eLenType);
            }
        }
    }
}

#endif
