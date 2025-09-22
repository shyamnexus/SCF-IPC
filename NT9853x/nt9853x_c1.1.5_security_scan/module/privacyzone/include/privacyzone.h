#ifdef _SUPPORT_2D_PRIVACYZONE_CHANGE_

#ifndef __PRIVACY_ZONE_H__
#define __PRIVACY_ZONE_H__

#include "commondef.h"
#include "rslock.h"
#include "math_3d.h"
#include <thread>

class PrivacyZone
{
public:
    static PrivacyZone *Instance()
    {
        static PrivacyZone obj;
        return &obj;
    }

    unsigned int GetCurZoomValue(unsigned char u8Chn)
    {
        return m_u32CurZoomValue[u8Chn];
    }

    Rect_t GetCurCoverRect(unsigned char u8Chn, unsigned char u8Index)
    {
        return m_stCoverParam[u8Chn][u8Index].stRect;
    }

    void NotifyZoomChange(unsigned char u8Chn)
    {
        RsCondLock::RsObjLock lock(m_CondLock[u8Chn]);
        m_CondLock[u8Chn].sendsignal();
    }

    void Init();
    void SavePrivacyZoneParam(unsigned char u8Chn, unsigned char u8IndexBit = 0xff);

private:
    PrivacyZone();

    void CalcViewAngle(unsigned char u8Chn, unsigned int u32ZoomValue, float &fHAngle, float &fVAngle);
    Rect_t CalcRect(unsigned char u8Chn, unsigned char u8Index);
    void Thread(unsigned char u8Chn);

    
    struct
    {
        float fWidth;  
        float fHeight; 
    } m_stSensorParam[MAX_CHN_NUM]{};

    
    struct
    {
        float fMaxFocalLen;           
        float fMinFocalLen;           
        unsigned int u32MaxZoomValue; 
    } m_stLenParam[MAX_CHN_NUM]{};

    
    struct
    {
        bool bEnable;
        Rect_t stRect;
    } m_stCoverParam[MAX_CHN_NUM][MAX_COVER_NUM]{};

    bool m_bThreadRun[MAX_CHN_NUM]{};       
    std::thread m_ThreadObj[MAX_CHN_NUM]{}; 

    unsigned int m_u32CurZoomValue[MAX_CHN_NUM]{};       
    Vector3f m_st3dPos[MAX_CHN_NUM][MAX_COVER_NUM][4]{}; 

    RsCondLock m_CondLock[MAX_CHN_NUM]{}; 
};

#endif
#endif
