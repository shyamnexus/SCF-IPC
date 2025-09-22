#ifdef _SUPPORT_THERMAL_

#ifndef __THERMALMANAGE_H__
#define __THERMALMANAGE_H__

#include "thermal.h"
#include <list>
#include <pthread.h>

#define GLOBAL_MEASURERULE_ID 32 
#define SPOT_MEASURERULE_ID 33   


struct BaseTempData_S
{
    float fMinReflectionTemp;   
    float fMaxReflectionTemp;   
    float fDefReflectionTemp;   
    float fMinMeasureAlarmTemp; 
    float fMaxMeasureAlarmTemp; 
    float fDefMeasureAlarmTemp; 
};


struct BaseDistanceData_S
{
    float fMinMeasureDis; 
    float fMaxMeasureDis; 
    float fDefMeasureDis; 
};

class ThermalManage
{
public:
    static ThermalManage *Instance()
    {
        static ThermalManage obj;
        return &obj;
    }

    const BaseTempData_S &GetBaseTempData(Thermal::TempUnit_E eUnit, Thermal::GainMode_E eGainMode)
    {
        return m_mapBaseTempData[eGainMode][eUnit];
    }

    const BaseDistanceData_S &GetBaseDistanceData(Thermal::DistanceUnit_E eUnit)
    {
        return m_mapBaseDisData[eUnit];
    }

    int GetCalibResult()
    {
        return m_s32CalibResult;
    }

    static float ConvertTempUnit(float fSrcValue, Thermal::TempUnit_E eSrcUnit, Thermal::TempUnit_E eDestUnit)
    {
        return Thermal::ConvertTempUnit(fSrcValue, eSrcUnit, eDestUnit);
    }

    static float ConvertDistanceUnit(float fSrcValue, Thermal::DistanceUnit_E eSrcUnit, Thermal::DistanceUnit_E eDestUnit)
    {
        return Thermal::ConvertDistanceUnit(fSrcValue, eSrcUnit, eDestUnit);
    }

    static void BackdropCorrection()
    {
        Thermal::BackdropCorrection();
    }

    static void ShutterCorrection()
    {
        Thermal::ShutterCorrection();
    }

    void Init();
    void DeInit();
    void SetGainMode();
    void SetIspParam();
    void SetGlobalMeasureEnvParam();
    void SetMeasureRuleParam();
    float GetSpotMeasureTemp(float fXPos, float fYPos);
    bool CalibrateGG();
    bool MeasureCalibration(Thermal::GainMode_E eGainMode, float fLowTemp, float fHighTemp);
#ifdef __PLATFORM_MTK_SSC379G__
    bool IsModuleOk() { return m_bModuleOk; }
    bool SaveCfgFileToFlash(const std::string &sName, const std::string &sData);
#endif

private:
    struct MeasureRulesAlarm_S
    {
        MeasureRulesAlarm_S();
        ~MeasureRulesAlarm_S();

        void UpdateResultData(const std::map<unsigned int, Thermal::MeasureResult_S> &mapResult)
        {
            mapResultData = mapResult;
        }

        void CheckAlarm();

        int s32TimerId;                                                 
        std::map<unsigned int, Thermal::MeasureResult_S> mapResultData; 
        std::map<unsigned int, unsigned int> mapAlarmTime;              
    };

    ThermalManage();
    ~ThermalManage() {}
    void CalibrateResultCb(int s32Result);
    void MeasureResultCb(std::map<unsigned int, Thermal::MeasureResult_S> mapResult);
#ifdef __PLATFORM_MTK_SSC379G__
    bool SaveListFileToFlash();
    static void SaveFileCb(std::string sCfgFilePath);

    std::list<std::string> m_lstSaveFile; 
    bool m_bModuleOk;                     
#endif

    MeasureRulesAlarm_S *m_pstMeasureRulesAlarm;                            
    int m_s32CalibResult;                                                   
    std::map<Thermal::TempUnit_E, BaseTempData_S> m_mapBaseTempData[3];     
    std::map<Thermal::DistanceUnit_E, BaseDistanceData_S> m_mapBaseDisData; 
};

#endif
#endif
