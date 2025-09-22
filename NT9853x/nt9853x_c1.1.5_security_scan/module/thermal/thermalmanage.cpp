#ifdef _SUPPORT_THERMAL_

#include "thermalmanage.h"
#include "thermalfunc.h"
#include "mediamanage.h"
#include "timerpool.h"
#include "json_param_manage.h"
#include "cmder.h"
#include "flashmanage.h"
#include "alarmmanage.h"
#include <sl/crypto/base64.h>
#include <dirent.h>
#include <sys/stat.h>

#if defined(__PLATFORM_NT9852X__)
#define CFG_FILE_PATH "/mnt/ThermalCfg" 
#elif defined(__PLATFORM_MTK_SSC379G__)
#define CFG_FILE_PATH "/tmp/ThermalCfg"  
#define CALIBRATE_VERSION "Thermal_V1.0" 

/**************************************************************************************************
 
struct CalibrateHead_S | File1 Data | File2 Data | ...
***************************************************************************************************/


struct CalibrateHead_S
{
    char s8Version[16]; 
    char s8SysId[16];   
    char s8Resver1[992];

    
    struct
    {
        char s8Name[64];          
        unsigned int u32CrcValue; 
        unsigned int u32Resver1;
        unsigned long long u64Offset; 
        unsigned long long u64Size;   
        char s8Resver2[40];
    } stFileInfo[32];

    char s8Resver2[1024];
};
#endif

#ifdef __PLATFORM_MTK_SSC379G__



static bool FlashToFile(std::string &sFlashSysId)
{
    
    std::vector<char> vFlashData(CALIBRATE_PARAM_SIZE, 0);
    if (false == FlashManage::Instance()->ReadFlash(FlashManage::CalibrateParam_E, vFlashData.data(), vFlashData.size(), 0))
    {
        CDEBUG(DBG_COLOR_RED, "ReadFlash failed");
        return false;
    }

    
    CalibrateHead_S *pstHead = (CalibrateHead_S *)vFlashData.data();

    
    if (strcmp(pstHead->s8Version, CALIBRATE_VERSION))
    {
        CDEBUG(DBG_COLOR_RED, "s8Version = %s not match", pstHead->s8Version);
        return false;
    }

    
    std::vector<char> vDefaultData(sizeof(pstHead->s8SysId), 0xff);
    if ((0 == strlen(pstHead->s8SysId)) ||
        (0 == memcmp(pstHead->s8SysId, vDefaultData.data(), sizeof(pstHead->s8SysId))))
    {
        CDEBUG(DBG_COLOR_RED, "Sys id invaild");
        return false;
    }
    sFlashSysId = pstHead->s8SysId;

    
    for (int i = 0; i < 32; i++)
    {
        if (0 == strlen(pstHead->stFileInfo[i].s8Name))
        {
            continue;
        }

        const char *ps8FileData = vFlashData.data() + sizeof(CalibrateHead_S) + pstHead->stFileInfo[i].u64Offset;

        
        unsigned int u32CrcValue = GenerateCrc(0, ps8FileData, pstHead->stFileInfo[i].u64Size);
        if (pstHead->stFileInfo[i].u32CrcValue != u32CrcValue)
        {
            CDEBUG(DBG_COLOR_RED, "File %s crc not match", pstHead->stFileInfo[i].s8Name);
            continue;
        }

        
        std::string sFile = std::string(CFG_FILE_PATH) + "/" + pstHead->stFileInfo[i].s8Name;
        FILE *fp = fopen(sFile.c_str(), "wb");
        if (fp == NULL)
        {
            CDEBUG(DBG_COLOR_RED, "fopen %s failed", sFile.c_str());
            continue;
        }

        fwrite(ps8FileData, pstHead->stFileInfo[i].u64Size, 1, fp);
        fclose(fp);

        DEBUG("Load file %s ok", sFile.c_str());
    }

    return true;
}
 static bool FlashToMap(std::map<std::string, std::vector<char>> &mapData)
{
    
    std::vector<char> vFlashData(CALIBRATE_PARAM_SIZE, 0);
    if (false == FlashManage::Instance()->ReadFlash(FlashManage::CalibrateParam_E, vFlashData.data(), vFlashData.size(), 0))
    {
        CDEBUG(DBG_COLOR_RED, "ReadFlash failed");
        return false;
    }

    
    CalibrateHead_S *pstHead = (CalibrateHead_S *)vFlashData.data();

    
    if (strcmp(pstHead->s8Version, CALIBRATE_VERSION))
    {
        CDEBUG(DBG_COLOR_RED, "s8Version = %s not match", pstHead->s8Version);
        return false;
    }

    
    std::string sSysId = Thermal::GetSysId();
    if (strcmp(pstHead->s8SysId, sSysId.c_str()))
    {
        CDEBUG(DBG_COLOR_RED, "Sys id not match, s8SysId:%s, sSysId:%s",
               pstHead->s8SysId, sSysId.c_str());
        return false;
    }

    
    for (int i = 0; i < 32; i++)
    {
        if (0 == strlen(pstHead->stFileInfo[i].s8Name))
        {
            continue;
        }

        const char *ps8FileData = vFlashData.data() + sizeof(CalibrateHead_S) + pstHead->stFileInfo[i].u64Offset;

        
        unsigned int u32CrcValue = GenerateCrc(0, ps8FileData, pstHead->stFileInfo[i].u64Size);
        if (pstHead->stFileInfo[i].u32CrcValue != u32CrcValue)
        {
            CDEBUG(DBG_COLOR_RED, "File %s crc not match", pstHead->stFileInfo[i].s8Name);
            continue;
        }

        
        mapData[pstHead->stFileInfo[i].s8Name].resize(pstHead->stFileInfo[i].u64Size, 0);
        rs_memcpy_s(mapData[pstHead->stFileInfo[i].s8Name].data(), mapData[pstHead->stFileInfo[i].s8Name].size(),
                    ps8FileData, pstHead->stFileInfo[i].u64Size);
    }

    return true;
}
 static bool MapToFlash(const std::map<std::string, std::vector<char>> &mapData)
{
    unsigned char u8Index = 0;
    std::vector<char> vFlashData(CALIBRATE_PARAM_SIZE, 0);
    CalibrateHead_S *pstHead = (CalibrateHead_S *)vFlashData.data();
    char *ps8Data = (char *)pstHead + sizeof(CalibrateHead_S);

    rs_strcpy_s(pstHead->s8Version, sizeof(pstHead->s8Version), CALIBRATE_VERSION);
    rs_strcpy_s(pstHead->s8SysId, sizeof(pstHead->s8SysId), Thermal::GetSysId().c_str());

    for (auto iter = mapData.begin(); iter != mapData.end(); iter++)
    {
        if (iter->first.empty() || iter->second.empty())
        {
            CDEBUG(DBG_COLOR_RED, "Data invaild, name:%s, size = %d",
                   iter->first.c_str(), iter->second.size());
            return false;
        }

        
        pstHead->stFileInfo[u8Index].u32CrcValue = GenerateCrc(0, iter->second.data(), iter->second.size());
        if (pstHead->stFileInfo[u8Index].u32CrcValue == 0)
        {
            CDEBUG(DBG_COLOR_RED, "File %s generate crc failed, size = %d",
                   iter->first.c_str(), iter->second.size());
            return false;
        }

        
        if (u8Index == 0)
        {
            pstHead->stFileInfo[u8Index].u64Offset = 0;
        }
        else
        {
            pstHead->stFileInfo[u8Index].u64Offset = pstHead->stFileInfo[u8Index - 1].u64Offset +
                                                     pstHead->stFileInfo[u8Index - 1].u64Size;
        }

        pstHead->stFileInfo[u8Index].u64Size = iter->second.size();
        rs_strcpy_s(pstHead->stFileInfo[u8Index].s8Name, sizeof(pstHead->stFileInfo[u8Index].s8Name), iter->first.c_str());

        
        rs_memcpy_s(ps8Data + pstHead->stFileInfo[u8Index].u64Offset, pstHead->stFileInfo[u8Index].u64Size,
                    iter->second.data(), iter->second.size());

        u8Index++;
    }

    if (false == FlashManage::Instance()->WriteFlash(FlashManage::CalibrateParam_E, vFlashData.data(), vFlashData.size(), 0))
    {
        CDEBUG(DBG_COLOR_RED, "WriteFlash failed");
        return false;
    }

    return true;
}
 bool ThermalManage::SaveCfgFileToFlash(const std::string &sName, const std::string &sData)
{
    CDEBUG(DBG_COLOR_BLUE, "sName:%s, sData.size = %d", sName.c_str(), sData.size());

    
    
    size_t start_pos = sName.find_last_of("_");
    size_t end_pos = sName.find_first_of(".tar.gz");
    if ((start_pos == std::string::npos) || (end_pos == std::string::npos))
    {
        CDEBUG(DBG_COLOR_RED, "sName %s invaild", sName.c_str());
        return false;
    }

    std::string sModuleSysId = Thermal::GetSysId();
    std::string sFileSysId = sName.substr(start_pos + 1, end_pos - start_pos - 1);
    if (sFileSysId != sModuleSysId)
    {
        CDEBUG(DBG_COLOR_RED, "sFileSysId %s not match sModuleSysId %s", sFileSysId.c_str(), sModuleSysId.c_str());
        return false;
    }

    
    std::vector<char> vDecodeData(sl::crypto::base64::decoded_size(sData.c_str(), sData.size()), 0x0);
    if (!sl::crypto::base64::decode(sData.c_str(), sData.size(), vDecodeData.data(), vDecodeData.size()))
    {
        CDEBUG(DBG_COLOR_RED, "decode failed");
        return false;
    }

    
    std::string sTarFile = std::string(CFG_FILE_PATH) + "/" + sName;
    FILE *fp_tar = fopen(sTarFile.c_str(), "wb");
    if (fp_tar == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "fopen failed, sTarFile:%s", sTarFile.c_str());
        return false;
    }
    fwrite(vDecodeData.data(), vDecodeData.size(), 1, fp_tar);
    fclose(fp_tar);

    
    if (-1 == access(sTarFile.c_str(), 0))
    {
        CDEBUG(DBG_COLOR_RED, "File %s not found", sTarFile.c_str());
        return false;
    }

    
    char s8Cmd[128]{};
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "tar -zxvf %s -C %s", sTarFile.c_str(), CFG_FILE_PATH);
    Cmder::system(s8Cmd, true);

    
    rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "rm -rf %s", sTarFile.c_str());
    Cmder::system(s8Cmd);

    hl::json::Value jvCfgFileObj(hl::json::kObjectType);
    std::shared_ptr<hl::json::document> pJdThermalObj = std::make_shared<hl::json::document>();

    
    std::vector<std::string> vNeedFile;
    vNeedFile.push_back(sModuleSysId + ".dat");        
    vNeedFile.push_back(sModuleSysId + "#HD_K.dat");   
    vNeedFile.push_back(sModuleSysId + "#HD_K_T.dat"); 
    vNeedFile.push_back(sModuleSysId + "#HD_B_T.dat"); 
    vNeedFile.push_back(sModuleSysId + "#HD_T_T.dat"); 
    vNeedFile.push_back(sModuleSysId + "#ND_K.dat");   
    vNeedFile.push_back(sModuleSysId + "#ND_K_T.dat"); 
    vNeedFile.push_back(sModuleSysId + "#ND_B_T.dat"); 
    vNeedFile.push_back(sModuleSysId + "#ND_T_T.dat"); 

    std::map<std::string, std::vector<char>> mapData;

    
    std::string sDir = std::string(CFG_FILE_PATH) + "/" + sName.substr(0, sName.find(".tar.gz"));
    DIR *pd = opendir(sDir.c_str());
    if (pd == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "Opendir %s failed, err:%s", sDir.c_str(), strerror(errno));
        return false;
    }

    struct dirent *ptr = NULL;
    while (NULL != (ptr = readdir(pd)))
    {
        if (strstr(ptr->d_name, ".dat"))
        {
            
            char s8PnStr[32]{}, s8SnStr[32]{}, s8CheckStr[32]{};
            sscanf(ptr->d_name, "%31[^_]_%31[^_]_%31s", s8PnStr,  (RS_U32)_countof(s8PnStr) - 1, s8SnStr, (RS_U32)_countof(s8SnStr) - 1, \
				s8CheckStr, (RS_U32)_countof(s8CheckStr) - 1);

 			auto iter = std::find(vNeedFile.begin(), vNeedFile.end(), s8CheckStr);
            if (iter != vNeedFile.end())
            {
                vNeedFile.erase(iter);
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "%s file is not within the receiving range", s8CheckStr);
                closedir(pd);
                return false;
            }

            std::string sFile = sDir + "/" + ptr->d_name;

            
            struct stat stInfo;
            if (-1 == stat(sFile.c_str(), &stInfo))
            {
                CDEBUG(DBG_COLOR_RED, "stat %s failed, err:%s", sFile.c_str(), strerror(errno));
				closedir(pd);
                return false;
            }

            
            FILE *fp = fopen(sFile.c_str(), "rb");
            if (fp == NULL)
            {
                CDEBUG(DBG_COLOR_RED, "fopen %s failed, err:%s", sFile.c_str(), strerror(errno));
				closedir(pd);
                return false;
            }

            
            mapData[ptr->d_name].resize(stInfo.st_size, 0);
            fread(mapData[ptr->d_name].data(), mapData[ptr->d_name].size(), 1, fp);
            fclose(fp);

            DEBUG("Cfg file name: %s, size = %d", ptr->d_name, mapData[ptr->d_name].size());
        }
    }
    closedir(pd);

    
    rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "rm -rf %s", sDir.c_str());
    Cmder::system(s8Cmd);

    
    if (false == vNeedFile.empty())
    {
        for (auto iter = vNeedFile.begin(); iter != vNeedFile.end(); iter++)
        {
            CDEBUG(DBG_COLOR_RED, "No received file %s", iter->c_str());
        }

        return false;
    }

    
    if (false == MapToFlash(mapData))
    {
        CDEBUG(DBG_COLOR_RED, "MapToFlash failed");
        return false;
    }

    DEBUG("ok");
    return true;
}



bool ThermalManage::SaveListFileToFlash()
{
    if (m_lstSaveFile.empty())
    {
        CDEBUG(DBG_COLOR_RED, "m_lstSaveFile is empty");
        return false;
    }

    std::map<std::string, std::vector<char>> mapData;

    
    if (false == FlashToMap(mapData))
    {
        CDEBUG(DBG_COLOR_RED, "FlashToMap failed");
        return false;
    }

    auto iter = m_lstSaveFile.begin();
    while (iter != m_lstSaveFile.end())
    {
        std::string sFile = std::string(CFG_FILE_PATH) + "/" + *iter;

        
        struct stat stInfo;
        if (-1 == stat(sFile.c_str(), &stInfo))
        {
            CDEBUG(DBG_COLOR_RED, "stat %s failed, err:%s", sFile.c_str(), strerror(errno));
            return false;
        }

        DEBUG("sFile:%s, size = %d", sFile.c_str(), stInfo.st_size);

        
        FILE *fp = fopen(sFile.c_str(), "rb");
        if (fp == NULL)
        {
            CDEBUG(DBG_COLOR_RED, "fopen %s failed, err:%s", sFile.c_str(), strerror(errno));
            return false;
        }

        
        mapData[*iter].resize(stInfo.st_size, 0);
        fread(mapData[*iter].data(), mapData[*iter].size(), 1, fp);
        fclose(fp);

        iter = m_lstSaveFile.erase(iter);
    }

    
    if (false == MapToFlash(mapData))
    {
        CDEBUG(DBG_COLOR_RED, "MapToFlash failed");
        return false;
    }

    DEBUG("ok");
    return true;
}



void ThermalManage::SaveFileCb(std::string sFileName)
{
    ThermalManage::Instance()->m_lstSaveFile.push_back(sFileName);
    CDEBUG(DBG_COLOR_BLUE, "sFileName:%s", sFileName.c_str());
}
#endif

ThermalManage::ThermalManage()
{
    
    {
        std::map<int, BaseTempData_S> mapBaseData;

        mapBaseData[Thermal::HIGH_GAIN_E].fMinReflectionTemp = -20;
        mapBaseData[Thermal::HIGH_GAIN_E].fMaxReflectionTemp = 150;
        mapBaseData[Thermal::HIGH_GAIN_E].fDefReflectionTemp = 25;
        mapBaseData[Thermal::HIGH_GAIN_E].fMinMeasureAlarmTemp = -20;
        mapBaseData[Thermal::HIGH_GAIN_E].fMaxMeasureAlarmTemp = 150;
        mapBaseData[Thermal::HIGH_GAIN_E].fDefMeasureAlarmTemp = 100;

        mapBaseData[Thermal::LOW_GAIN_E].fMinReflectionTemp = 0;
        mapBaseData[Thermal::LOW_GAIN_E].fMaxReflectionTemp = 550;
        mapBaseData[Thermal::LOW_GAIN_E].fDefReflectionTemp = 25;
        mapBaseData[Thermal::LOW_GAIN_E].fMinMeasureAlarmTemp = 0;
        mapBaseData[Thermal::LOW_GAIN_E].fMaxMeasureAlarmTemp = 550;
        mapBaseData[Thermal::LOW_GAIN_E].fDefMeasureAlarmTemp = 100;

        mapBaseData[Thermal::AUTO_GAIN_E].fMinReflectionTemp = -20;
        mapBaseData[Thermal::AUTO_GAIN_E].fMaxReflectionTemp = 550;
        mapBaseData[Thermal::AUTO_GAIN_E].fDefReflectionTemp = 25;
        mapBaseData[Thermal::AUTO_GAIN_E].fMinMeasureAlarmTemp = -20;
        mapBaseData[Thermal::AUTO_GAIN_E].fMaxMeasureAlarmTemp = 550;
        mapBaseData[Thermal::AUTO_GAIN_E].fDefMeasureAlarmTemp = 100;

        for (int i = 0; i <= Thermal::AUTO_GAIN_E; i++)
        {
            
            m_mapBaseTempData[i][Thermal::CELCIUS_E] = mapBaseData[i];

            
            BaseTempData_S &stKelvin = m_mapBaseTempData[i][Thermal::KELVIN_E];
            stKelvin.fMinReflectionTemp = round(Thermal::ConvertTempUnit(mapBaseData[i].fMinReflectionTemp,
                                                                         Thermal::CELCIUS_E, Thermal::KELVIN_E));
            stKelvin.fMaxReflectionTemp = round(Thermal::ConvertTempUnit(mapBaseData[i].fMaxReflectionTemp,
                                                                         Thermal::CELCIUS_E, Thermal::KELVIN_E));
            stKelvin.fDefReflectionTemp = round(Thermal::ConvertTempUnit(mapBaseData[i].fDefReflectionTemp,
                                                                         Thermal::CELCIUS_E, Thermal::KELVIN_E));
            stKelvin.fMinMeasureAlarmTemp = round(Thermal::ConvertTempUnit(mapBaseData[i].fMinMeasureAlarmTemp,
                                                                           Thermal::CELCIUS_E, Thermal::KELVIN_E));
            stKelvin.fMaxMeasureAlarmTemp = round(Thermal::ConvertTempUnit(mapBaseData[i].fMaxMeasureAlarmTemp,
                                                                           Thermal::CELCIUS_E, Thermal::KELVIN_E));
            stKelvin.fDefMeasureAlarmTemp = round(Thermal::ConvertTempUnit(mapBaseData[i].fDefMeasureAlarmTemp,
                                                                           Thermal::CELCIUS_E, Thermal::KELVIN_E));

            
            BaseTempData_S &stFahrenheit = m_mapBaseTempData[i][Thermal::FAHRENHEIT_E];
            stFahrenheit.fMinReflectionTemp = round(Thermal::ConvertTempUnit(mapBaseData[i].fMinReflectionTemp,
                                                                             Thermal::CELCIUS_E, Thermal::FAHRENHEIT_E));
            stFahrenheit.fMaxReflectionTemp = round(Thermal::ConvertTempUnit(mapBaseData[i].fMaxReflectionTemp,
                                                                             Thermal::CELCIUS_E, Thermal::FAHRENHEIT_E));
            stFahrenheit.fDefReflectionTemp = round(Thermal::ConvertTempUnit(mapBaseData[i].fDefReflectionTemp,
                                                                             Thermal::CELCIUS_E, Thermal::FAHRENHEIT_E));
            stFahrenheit.fMinMeasureAlarmTemp = round(Thermal::ConvertTempUnit(mapBaseData[i].fMinMeasureAlarmTemp,
                                                                               Thermal::CELCIUS_E, Thermal::FAHRENHEIT_E));
            stFahrenheit.fMaxMeasureAlarmTemp = round(Thermal::ConvertTempUnit(mapBaseData[i].fMaxMeasureAlarmTemp,
                                                                               Thermal::CELCIUS_E, Thermal::FAHRENHEIT_E));
            stFahrenheit.fDefMeasureAlarmTemp = round(Thermal::ConvertTempUnit(mapBaseData[i].fDefMeasureAlarmTemp,
                                                                               Thermal::CELCIUS_E, Thermal::FAHRENHEIT_E));
        }
    }

    
    {
        BaseDistanceData_S stBaseData{};
        stBaseData.fMinMeasureDis = 0;
        stBaseData.fMaxMeasureDis = 200;
        stBaseData.fDefMeasureDis = 1;

        
        m_mapBaseDisData[Thermal::METRE_E] = stBaseData;

        
        BaseDistanceData_S &stFoot = m_mapBaseDisData[Thermal::FOOT_E];
        stFoot.fMinMeasureDis = round(Thermal::ConvertDistanceUnit(stBaseData.fMinMeasureDis,
                                                                   Thermal::METRE_E, Thermal::FOOT_E));
        stFoot.fMaxMeasureDis = round(Thermal::ConvertDistanceUnit(stBaseData.fMaxMeasureDis,
                                                                   Thermal::METRE_E, Thermal::FOOT_E));
        stFoot.fDefMeasureDis = round(Thermal::ConvertDistanceUnit(stBaseData.fDefMeasureDis,
                                                                   Thermal::METRE_E, Thermal::FOOT_E));
    }

    m_s32CalibResult = 2;
#ifdef __PLATFORM_MTK_SSC379G__
    m_bModuleOk = false;
#endif
}


void ThermalManage::Init()
{
    Thermal::InitAttr_S stInitAttr{};
    stInitAttr.u32ImageWidth = 256;
    stInitAttr.u32ImageHeight = 192;
    stInitAttr.u32TempRefreshFreq = 500;
    stInitAttr.sCfgFilePath = CFG_FILE_PATH;
    stInitAttr.sI2CFileName = "/dev/i2c-2";
    stInitAttr.pMeasureResultCb = std::bind(&ThermalManage::MeasureResultCb, this, std::placeholders::_1);

#ifdef __PLATFORM_MTK_SSC379G__
    stInitAttr.u32RtdType = 0;
    stInitAttr.u32ResetGpio[0] = 55;
    stInitAttr.u32ShutterP1Gpio[0] = 120;
    stInitAttr.u32ShutterN1Gpio[0] = 119;
    stInitAttr.pSaveFileCb = std::bind(&ThermalManage::SaveFileCb, std::placeholders::_1);
    stInitAttr.pGetNucFrameCb = std::bind(&ThermalFunc::GetNucFrameCb, ThermalFunc::Instance(), std::placeholders::_1);

    std::string sFlashSysId;

    
    do
    {
        if ((-1 == access(CFG_FILE_PATH, 0)) &&
            (false == MakeDirectory(CFG_FILE_PATH)))
        {
            CDEBUG(DBG_COLOR_RED, "MakeDirectory %s failed", CFG_FILE_PATH);
            break;
        }

        
        if (false == FlashToFile(sFlashSysId))
        {
            CDEBUG(DBG_COLOR_RED, "FlashToFile failed");
            break;
        }

        
        if (-1 != access("/mnt/ThermalCfg", 0))
        {
            char s8Cmd[128]{};
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "cp /mnt/ThermalCfg/* %s", CFG_FILE_PATH);
            Cmder::system(s8Cmd);
        }
    } while (0);
#endif

    
    Thermal::InitModule(stInitAttr);

    
#ifdef __PLATFORM_MTK_SSC379G__
    std::string sModuleSysId = Thermal::GetSysId();
    if (sFlashSysId == sModuleSysId)
    {
        m_bModuleOk = true;
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "Sys id not match, sFlashSysId:%s, sModuleSysId:%s",
               sFlashSysId.c_str(), sModuleSysId.c_str());
    }
#endif

    
    Thermal::SetAutoShutter(1, 3);

    
    SetGainMode();

    
    SetIspParam();

    
    SetGlobalMeasureEnvParam();

    
    SetMeasureRuleParam();
}


void ThermalManage::DeInit()
{
    Thermal::DeInitModule();
}


void ThermalManage::SetGainMode()
{
    const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
    GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);

    if (pstMeasureParam->GainMode == 0)
    {
        Thermal::SetGainMode(Thermal::HIGH_GAIN_E);
    }
    else if (pstMeasureParam->GainMode == 1)
    {
        Thermal::SetGainMode(Thermal::LOW_GAIN_E);
    }
    else if (pstMeasureParam->GainMode == 2)
    {
        Thermal::SetGainMode(Thermal::AUTO_GAIN_E);
    }
}


void ThermalManage::SetIspParam()
{
    const IpcSysJsonPara::ColorParam_t *pstColorParam = NULL;
    GetStructPtrM(pstColorParam, IpcSysJsonPara::ColorParam_t, IpcSysJsonPara::TYPE_RECORD_COLOR);
    const IpcSysJsonPara::ThermalCameraParam_t *pstTempCamera = NULL;
    GetStructPtrM(pstTempCamera, IpcSysJsonPara::ThermalCameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_TEMR_CAMERA);

    
#if defined(__PLATFORM_NT9852X__)
    
    Thermal::SetIspPicColor(pstColorParam[1].Bright, pstColorParam[1].Contrast);

    
    Thermal::SetIspDeNoise(pstTempCamera->R2dNoiseReduction, pstTempCamera->R3dNoiseReduction);

    
    Thermal::SetIspDDE(pstTempCamera->DetailEnhancement);
#elif defined(__PLATFORM_MTK_SSC379G__)
    
    SensorConfig::Instance()->configImageColor(1, pstColorParam[1].Hue * 100 / 255,
                                               pstColorParam[1].Bright * 100 / 255,
                                               100 - (pstColorParam[1].Contrast * 100 / 255),
                                               pstColorParam[1].Saturation * 100 / 255);

    
    SensorConfig::Instance()->configNR2D(1, (pstTempCamera->R2dNoiseReduction == 0) ? 0 : 2,
                                         pstTempCamera->R2dNoiseReduction * 256 / 100);
    SensorConfig::Instance()->configNR3D(1, (pstTempCamera->R3dNoiseReduction == 0) ? 0 : 2,
                                         pstTempCamera->R3dNoiseReduction * 127 / 100);

    
    SensorConfig::Instance()->configSharpness(1, pstTempCamera->DetailEnhancement * 1023 / 100);
#endif
}


void ThermalManage::SetGlobalMeasureEnvParam()
{
    const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
    GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);

    Thermal::MeasureEnvParam_S stMeasureEnvParam{};
    stMeasureEnvParam.fReflectionTemp = Thermal::ConvertTempUnit((float)pstMeasureParam->ReflectiveTemp / 100,
                                                                 (Thermal::TempUnit_E)pstMeasureParam->TempUnit,
                                                                 Thermal::KELVIN_E);
    stMeasureEnvParam.fAtmosphericTemp = Thermal::ConvertTempUnit(25, Thermal::CELCIUS_E, Thermal::KELVIN_E);
    stMeasureEnvParam.fAtmosphericTransmittance = 1;
    stMeasureEnvParam.fEmissivity = (float)pstMeasureParam->Emissivity / 100;
    stMeasureEnvParam.fMeasureDistance = Thermal::ConvertDistanceUnit((float)pstMeasureParam->Distance / 100,
                                                                      (Thermal::DistanceUnit_E)pstMeasureParam->DistanceUnit,
                                                                      Thermal::METRE_E);
    
    if (stMeasureEnvParam.fMeasureDistance == 0)
    {
#if defined(__PLATFORM_NT9852X__)
        stMeasureEnvParam.fMeasureDistance = 0.25;
#elif defined(__PLATFORM_MTK_SSC379G__)
        stMeasureEnvParam.fMeasureDistance = 0.5;
#endif
    }

    Thermal::SetGlobalMeasureEnvParam(stMeasureEnvParam);
}


void ThermalManage::SetMeasureRuleParam()
{
    std::map<unsigned int, Thermal::MeasureRuleParam_S> mapRuleParam;
    const IpcSysJsonPara::FireDetectionParam_t *pstFireParam = NULL;
    GetStructPtrM(pstFireParam, IpcSysJsonPara::FireDetectionParam_t, IpcSysJsonPara::TYPE_ALARM_FIRE);
    const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
    GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);

    
    if ((pstMeasureParam->ChnSwitch && pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_MEASURE, 1)) ||
        (pstFireParam->ChnSwitch && pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_FIRE, 1)))
    {
        Thermal::MeasureRuleParam_S stRuleParam{};
        stRuleParam.eMeasureType = Thermal::FULL_SCREEN_E;
        stRuleParam.eResultTempUnit = (Thermal::TempUnit_E)pstMeasureParam->TempUnit;
        stRuleParam.stMeasureEnvParam.fReflectionTemp = Thermal::ConvertTempUnit((float)pstMeasureParam->ReflectiveTemp / 100,
                                                                                 (Thermal::TempUnit_E)pstMeasureParam->TempUnit,
                                                                                 Thermal::KELVIN_E);
        stRuleParam.stMeasureEnvParam.fAtmosphericTemp = Thermal::ConvertTempUnit(25, Thermal::CELCIUS_E, Thermal::KELVIN_E);
        stRuleParam.stMeasureEnvParam.fAtmosphericTransmittance = 1;
        stRuleParam.stMeasureEnvParam.fEmissivity = (float)pstMeasureParam->Emissivity / 100;
        stRuleParam.stMeasureEnvParam.fMeasureDistance = Thermal::ConvertDistanceUnit((float)pstMeasureParam->Distance / 100,
                                                                                      (Thermal::DistanceUnit_E)pstMeasureParam->DistanceUnit,
                                                                                      Thermal::METRE_E);

        
        if (stRuleParam.stMeasureEnvParam.fMeasureDistance == 0)
        {
#if defined(__PLATFORM_NT9852X__)
            stRuleParam.stMeasureEnvParam.fMeasureDistance = 0.25;
#elif defined(__PLATFORM_MTK_SSC379G__)
            stRuleParam.stMeasureEnvParam.fMeasureDistance = 0.5;
#endif
        }

        mapRuleParam.insert(std::pair<unsigned int, Thermal::MeasureRuleParam_S>(GLOBAL_MEASURERULE_ID, stRuleParam));
    }

    
    bool bOpenMeasureRule = false;
    if (pstMeasureParam->ChnSwitch && pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_MEASURE, 1))
    {
        Size_t stOsdBaseImageSize{};
        CMediaManage::Instance()->GetOsdBaseImageSize(stOsdBaseImageSize);

        for (int i = 0; i < MAX_MEASUREMENT_RULE_NUM; i++)
        {
            if (pstMeasureParam->RuleInfo[i].RuleSwitch != 1)
            {
                continue;
            }

            Thermal::MeasureRuleParam_S stRuleParam{};
            stRuleParam.eResultTempUnit = (Thermal::TempUnit_E)pstMeasureParam->TempUnit;

            if (pstMeasureParam->RuleInfo[i].RuleType == 0) 
            {
                if ((pstMeasureParam->RuleInfo[i].RulePos[0].x == -1) ||
                    (pstMeasureParam->RuleInfo[i].RulePos[0].y == -1))
                {
                    continue;
                }

                stRuleParam.eMeasureType = Thermal::CUSTOM_POINT_E;
                stRuleParam.vPos.push_back({(float)pstMeasureParam->RuleInfo[i].RulePos[0].x / stOsdBaseImageSize.w,
                                            (float)pstMeasureParam->RuleInfo[i].RulePos[0].y / stOsdBaseImageSize.h});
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

                stRuleParam.eMeasureType = Thermal::CUSTOM_LINE_E;
                stRuleParam.vPos.push_back({(float)pstMeasureParam->RuleInfo[i].RulePos[0].x / stOsdBaseImageSize.w,
                                            (float)pstMeasureParam->RuleInfo[i].RulePos[0].y / stOsdBaseImageSize.h});
                stRuleParam.vPos.push_back({(float)pstMeasureParam->RuleInfo[i].RulePos[1].x / stOsdBaseImageSize.w,
                                            (float)pstMeasureParam->RuleInfo[i].RulePos[1].y / stOsdBaseImageSize.h});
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

                stRuleParam.eMeasureType = Thermal::CUSTOM_RECT_E;
                stRuleParam.vPos.push_back({(float)pstMeasureParam->RuleInfo[i].RulePos[0].x / stOsdBaseImageSize.w,
                                            (float)pstMeasureParam->RuleInfo[i].RulePos[0].y / stOsdBaseImageSize.h});
                stRuleParam.vPos.push_back({(float)pstMeasureParam->RuleInfo[i].RulePos[2].x / stOsdBaseImageSize.w,
                                            (float)pstMeasureParam->RuleInfo[i].RulePos[2].y / stOsdBaseImageSize.h});
            }

            stRuleParam.stMeasureEnvParam.fReflectionTemp = Thermal::ConvertTempUnit((float)pstMeasureParam->RuleInfo[i].ReflectiveTemp / 100,
                                                                                     (Thermal::TempUnit_E)pstMeasureParam->TempUnit, Thermal::KELVIN_E);
            stRuleParam.stMeasureEnvParam.fAtmosphericTemp = Thermal::ConvertTempUnit(25, Thermal::CELCIUS_E, Thermal::KELVIN_E);
            stRuleParam.stMeasureEnvParam.fAtmosphericTransmittance = 1;
            stRuleParam.stMeasureEnvParam.fEmissivity = (float)pstMeasureParam->RuleInfo[i].Emissivity / 100;
            stRuleParam.stMeasureEnvParam.fMeasureDistance = Thermal::ConvertDistanceUnit((float)pstMeasureParam->RuleInfo[i].Distance / 100,
                                                                                          (Thermal::DistanceUnit_E)pstMeasureParam->DistanceUnit,
                                                                                          Thermal::METRE_E);

            
            if (stRuleParam.stMeasureEnvParam.fMeasureDistance == 0)
            {
#if defined(__PLATFORM_NT9852X__)
                stRuleParam.stMeasureEnvParam.fMeasureDistance = 0.25;
#elif defined(__PLATFORM_MTK_SSC379G__)
                stRuleParam.stMeasureEnvParam.fMeasureDistance = 0.5;
#endif
            }

            mapRuleParam.insert(std::pair<unsigned int, Thermal::MeasureRuleParam_S>(i, stRuleParam));
            bOpenMeasureRule = true;
        }
    }

    Thermal::SetMeasureRuleParam(mapRuleParam);

    
    if (bOpenMeasureRule == false && m_pstMeasureRulesAlarm)
    {
        delete m_pstMeasureRulesAlarm;
        m_pstMeasureRulesAlarm = NULL;
    }
    else if (bOpenMeasureRule && !m_pstMeasureRulesAlarm)
    {
        m_pstMeasureRulesAlarm = new MeasureRulesAlarm_S;
    }
}
 float ThermalManage::GetSpotMeasureTemp(float fXPos, float fYPos)
{
    const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
    GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);

    Thermal::MeasureRuleParam_S stRuleParam{};
    stRuleParam.eMeasureType = Thermal::GLOBAL_POINT_E;
    stRuleParam.eResultTempUnit = (Thermal::TempUnit_E)pstMeasureParam->TempUnit;
    stRuleParam.stMeasureEnvParam.fReflectionTemp = Thermal::ConvertTempUnit((float)pstMeasureParam->ReflectiveTemp / 100,
                                                                             (Thermal::TempUnit_E)pstMeasureParam->TempUnit,
                                                                             Thermal::KELVIN_E);
    stRuleParam.stMeasureEnvParam.fAtmosphericTemp = Thermal::ConvertTempUnit(25, Thermal::CELCIUS_E, Thermal::KELVIN_E);
    stRuleParam.stMeasureEnvParam.fAtmosphericTransmittance = 1;
    stRuleParam.stMeasureEnvParam.fEmissivity = (float)pstMeasureParam->Emissivity / 100;
    stRuleParam.stMeasureEnvParam.fMeasureDistance = Thermal::ConvertDistanceUnit((float)pstMeasureParam->Distance / 100,
                                                                                  (Thermal::DistanceUnit_E)pstMeasureParam->DistanceUnit,
                                                                                  Thermal::METRE_E);

    
    if (stRuleParam.stMeasureEnvParam.fMeasureDistance == 0)
    {
#if defined(__PLATFORM_NT9852X__)
        stRuleParam.stMeasureEnvParam.fMeasureDistance = 0.25;
#elif defined(__PLATFORM_MTK_SSC379G__)
        stRuleParam.stMeasureEnvParam.fMeasureDistance = 0.5;
#endif
    }

    stRuleParam.vPos.push_back({fXPos, fYPos});

    Thermal::MeasureResult_S stResult{};
    Thermal::GetRealTimeTemp(SPOT_MEASURERULE_ID, stRuleParam, stResult);

    return stResult.fAverValue;
}



void ThermalManage::CalibrateResultCb(int s32Result)
{
    
#ifdef __PLATFORM_MTK_SSC379G__
    if ((s32Result == 2) && (false == SaveListFileToFlash()))
    {
        CDEBUG(DBG_COLOR_RED, "SaveListFileToFlash failed");
        m_s32CalibResult = -1;
        return;
    }
#endif

    m_s32CalibResult = s32Result;
}



bool ThermalManage::CalibrateGG()
{
    if ((m_s32CalibResult == 0) || (m_s32CalibResult == 1))
    {
        CDEBUG(DBG_COLOR_RED, "Calibration in progress");
        return false;
    }

    m_s32CalibResult = 0;
    std::function<void(int)> pResultCb = std::bind(&ThermalManage::CalibrateResultCb, this, std::placeholders::_1);
    TimerPool::singleShot(10, std::bind(&Thermal::CalibrateGG, pResultCb), {"ThermalCalibrateGG"});
    return true;
}
 bool ThermalManage::MeasureCalibration(Thermal::GainMode_E eGainMode, float fLowTemp, float fHighTemp)
{
    if ((m_s32CalibResult == 0) || (m_s32CalibResult == 1))
    {
        CDEBUG(DBG_COLOR_RED, "Calibration in progress");
        return false;
    }

    m_s32CalibResult = 0;
    std::function<void(int)> pResultCb = std::bind(&ThermalManage::CalibrateResultCb, this, std::placeholders::_1);
    TimerPool::singleShot(10, std::bind(&Thermal::MeasureCalibration, eGainMode, fLowTemp, fHighTemp, pResultCb),
                          {"ThermalMeasureCalibration"});
    return true;
}



void ThermalManage::MeasureResultCb(std::map<unsigned int, Thermal::MeasureResult_S> mapResult)
{
    
    ThermalFunc::Instance()->UpdateTempData(mapResult);

    
    if (m_pstMeasureRulesAlarm)
    {
        m_pstMeasureRulesAlarm->UpdateResultData(mapResult);
    }
}


ThermalManage::MeasureRulesAlarm_S::MeasureRulesAlarm_S()
{
    s32TimerId = TimerPool::startTimer(500, std::bind(&ThermalManage::MeasureRulesAlarm_S::CheckAlarm, this), {"CheckMeasureRulesAlarm"});
}


ThermalManage::MeasureRulesAlarm_S::~MeasureRulesAlarm_S()
{
    TimerPool::killTimer(s32TimerId);
    AlarmManage::Instance()->ReleaseAlarm(ALARM_FIREDETECTION, 1);
}


void ThermalManage::MeasureRulesAlarm_S::CheckAlarm()
{
    struct timespec stCurTime = {};
    clock_gettime(CLOCK_MONOTONIC, &stCurTime);

    unsigned int u32AlarmRuleIdBit = 0;
    const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
    GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);

    for (unsigned int u32RuleId = 0; u32RuleId < MAX_MEASUREMENT_RULE_NUM; u32RuleId++)
    {
        if (pstMeasureParam->RuleInfo[u32RuleId].RuleSwitch != 1)
        {
            continue;
        }

        const Thermal::MeasureResult_S &stResult = mapResultData[u32RuleId];
        float fAlarmTemp = (float)pstMeasureParam->RuleInfo[u32RuleId].AlarmTemp / 100;
        float fToleranceTemp = (float)pstMeasureParam->RuleInfo[u32RuleId].ToleranceTemp / 100;

        if (((pstMeasureParam->RuleInfo[u32RuleId].AlarmRule == 0) && (stResult.fMaxValue > (fAlarmTemp + fToleranceTemp))) ||
            ((pstMeasureParam->RuleInfo[u32RuleId].AlarmRule == 1) && (stResult.fMaxValue < (fAlarmTemp - fToleranceTemp))) ||
            ((pstMeasureParam->RuleInfo[u32RuleId].AlarmRule == 2) && (stResult.fMinValue > (fAlarmTemp + fToleranceTemp))) ||
            ((pstMeasureParam->RuleInfo[u32RuleId].AlarmRule == 3) && (stResult.fMinValue < (fAlarmTemp - fToleranceTemp))) ||
            ((pstMeasureParam->RuleInfo[u32RuleId].AlarmRule == 4) && (stResult.fAverValue > (fAlarmTemp + fToleranceTemp))) ||
            ((pstMeasureParam->RuleInfo[u32RuleId].AlarmRule == 5) && (stResult.fAverValue < (fAlarmTemp - fToleranceTemp))) ||
            ((pstMeasureParam->RuleInfo[u32RuleId].AlarmRule == 6) && ((stResult.fMaxValue - stResult.fMinValue) > (fAlarmTemp + fToleranceTemp))) ||
            ((pstMeasureParam->RuleInfo[u32RuleId].AlarmRule == 7) && ((stResult.fMaxValue - stResult.fMinValue) < (fAlarmTemp - fToleranceTemp))))
        {
            if (mapAlarmTime[u32RuleId] == 0)
            {
                mapAlarmTime[u32RuleId] = stCurTime.tv_sec;
            }
            else if (stCurTime.tv_sec - mapAlarmTime[u32RuleId] >= pstMeasureParam->RuleInfo[u32RuleId].DurationTime)
            {
                SET_BIT_UNINT(&u32AlarmRuleIdBit, u32RuleId);
            }
        }
        else
        {
            mapAlarmTime[u32RuleId] = 0;
        }
    }

    if (u32AlarmRuleIdBit == 0)
    {
        AlarmManage::Instance()->UploadAlarm(ALARM_MEASURE, false, 1);
    }
    else
    {
        AlarmManage::Instance()->UploadAlarm(ALARM_MEASURE, true, 1);
    }
}

#endif
