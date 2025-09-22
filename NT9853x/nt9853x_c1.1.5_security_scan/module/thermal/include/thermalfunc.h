#ifdef _SUPPORT_THERMAL_

#ifndef __THERMALFUNC_H__
#define __THERMALFUNC_H__

#include "rslock.h"
#include "commondef.h"
#include "thermal_type.h"
#include <thread>
#include <list>

class ThermalFunc
{
public:
    static ThermalFunc *Instance()
    {
        static ThermalFunc obj;
        return &obj;
    }

    void Init();
    void DeInit();
#ifdef __PLATFORM_MTK_SSC379G__
    void GetNucFrameCb(const Thermal::FrameInfo_S &stFrameInfo);
#endif
    void ExchangePseudoColor(char *ps8Data, const RS_VIDEO_FRAME_INFO_S &stThermalFrame);
    void UpdateProcFrame(bool bForceStop = false);
    void UpdateDrawOsd(bool bForceStop = false);
    void UpdateTempData(const std::map<unsigned int, Thermal::MeasureResult_S> &mapResult);

private:
    ThermalFunc();
    ~ThermalFunc();

    void RestartThermalOsdCb(int s32Chn, Resolution_E eRes);

#ifdef __PLATFORM_MTK_SSC379G__
    void DrawMeausureResult();
#endif
    Rect_t GetImgFusionPos(Size_t stOpticsRes);

    struct ProcFrame
    {
        ProcFrame();
        ~ProcFrame();

        void ImageProc(const RS_VIDEO_FRAME_INFO_S &stOpticsFrame, const RS_VIDEO_FRAME_INFO_S &stThermalFrame,
                       const int &s32OpticsImgVirAddr, const int &s32ThermalImgVirAddr);
        void ProcFrameThread();
#ifdef __PLATFORM_MTK_SSC379G__
        void VifToNucThread();
        void SendFrameToIsp(const Thermal::FrameInfo_S &stFrameInfo);
#endif

        float fFireAlarmTemp[3][21];  
        unsigned char u8FireDetTimes; 
        bool bEnableOptics;           

        
        bool bThreadRun;       
        std::thread ThreadObj; 

        
#ifdef __PLATFORM_MTK_SSC379G__
        bool bVifToNucThreadRun;           
        std::thread VifToNucThreadObj;     
        unsigned long long u64SidebandMsg; 
#endif
    };

    struct DrawOsd
    {
#ifdef __PLATFORM_NT9852X__
        struct MeasurePicInfo
        {
            int s32LineThick; 
            int s32FontThick; 
            float fFontScale; 
        };

        struct BarPicInfo
        {
            Rect_t stPseudoColorPicRect; 
            float fFontScale;            
        };

        struct OsdPicInfo
        {
            Rect_t stOsdPicRect;                    
            MeasurePicInfo stMeasurePicInfo;        
            BarPicInfo stBarPicInfo;                
            std::vector<unsigned char> vOsdPicData; 
        };

        void DrawBar();
        void DrawMeasure(int s32Chn);
#else
        static void GetTextParam(Resolution_E eRes, int &s32TextPixelSize, int &s32RowSpacing);
        static void GetTextParam(Resolution_E eRes, std::string sText, int &s32Width, int &s32Height);
        static int GetRuleBorderWidth(Resolution_E eRes);
        static int GetResultBorderWidth(Resolution_E eRes);
        std::map<int, std::vector<Line_t>> RulePointToLine(int s32Chn, Resolution_E eRes);
        void DrawBar(MENC_STREAM_TYPE_E eStreamType, Resolution_E eRes);
        void DrawMeasureRule(int s32Chn, MENC_STREAM_TYPE_E eStreamType, Resolution_E eRes);
        void GetResultLineInfo(int s32Chn, Resolution_E eRes, std::vector<RS_DrawLineInfo_T> &vLineInfo);
        void GetResultTextInfo(int s32Chn, Resolution_E eRes, std::vector<RS_DrawTextInfo_T> &vTextInfo);
        void DrawMeasureResult(int s32Chn, MENC_STREAM_TYPE_E eStreamType, Resolution_E eRes);
#endif

        DrawOsd();
        ~DrawOsd();

        Resolution_E GetStreamCurRes(int s32Chn, int s32StreamType);
        void HandleSnapResChange(int s32Chn, Resolution_E eRes);
        void ConfigOsdInfo();
        void DrawOsdThread();

        std::thread ThreadObj;                 
        bool bThreadRun;                       
        Resolution_E eCurSnapRes[MAX_CHN_NUM]; 

#ifdef __PLATFORM_NT9852X__
        std::map<unsigned int, OsdPicInfo> mapOsdPicInfo[MAX_CHN_NUM]; 
        bool u8MeasurePicEnable[MAX_CHN_NUM]{};                        
        bool u8BarPicEnable{};                                         
#else
        std::map<Resolution_E, Rect_t> mapFusionPos;                                  
        std::map<Resolution_E, Rect_t[2]> mapBarTextInfo;                             
        std::map<Resolution_E, std::map<int, Rect_t>> mapResultTextInfo[MAX_CHN_NUM]; 
#endif
    };

    ProcFrame *m_pstProcFrame{}; 
    RsMuteLock m_ProcFrameLock;  

    DrawOsd *m_pstDrawOsd{};  
    RsMuteLock m_DrawOsdLock; 

    std::map<unsigned int, Thermal::MeasureResult_S> m_mapMeasureResult; 
};

#endif
#endif
