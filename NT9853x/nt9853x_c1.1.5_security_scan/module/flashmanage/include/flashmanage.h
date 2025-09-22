#pragma once

#include <string>
#include <map>
#include <memory>
#include "rslock.h"


#if defined(__PLATFORM_MTK_SSC379G__) || defined(__PLATFORM_MTK_SSC339G__) || \
    defined(__PLATFORM_MTK_SSC327DE__) || defined(_SDK_SC335X_128M_) ||       \
    defined(__PLATFORM_MTK_SSC369G__) || defined(_SDK_SC335X_16M_) ||         \
    (defined(__PLATFORM_NT9856X__) && defined(_SDK_NT98566_))
#define NORMAL_PARAM_SIZE (128 * 1024)
#elif defined(__PLATFORM_NT9856X__) && defined(_SDK_NT98566_F16M_)
#define NORMAL_PARAM_SIZE (32 * 1024)
#elif defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_AX620__) || \
    defined(__PLATFORM_NT9853X__)
#define NORMAL_PARAM_SIZE (1 * 1024 * 1024)
#endif


#if defined(__PLATFORM_MTK_SSC379G__) || defined(__PLATFORM_MTK_SSC339G__) || \
    defined(__PLATFORM_MTK_SSC327DE__) || defined(_SDK_SC335X_128M_) ||       \
    defined(__PLATFORM_MTK_SSC369G__)
#define BACKUP_NORMAL_PARAM_OFFSET (512 * 1024)
#elif defined(_SDK_SC335X_16M_)
#define BACKUP_NORMAL_PARAM_OFFSET (128 * 1024)
#elif defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
#define BACKUP_NORMAL_PARAM_OFFSET (2 * 1024 * 1024)
#elif defined(__PLATFORM_AX620__)
#define BACKUP_NORMAL_PARAM_OFFSET (3 * 1024 * 1024)
#elif defined(__PLATFORM_NT9856X__) && defined(_SDK_NT98566_)
#define BACKUP_NORMAL_PARAM_OFFSET (1 * 1024 * 1024)
#elif defined(__PLATFORM_NT9856X__) && defined(_SDK_NT98566_F16M_)
#define BACKUP_NORMAL_PARAM_OFFSET (32 * 1024)
#endif


#if defined(__PLATFORM_MTK_SSC379G__) || defined(__PLATFORM_MTK_SSC339G__) || \
    defined(__PLATFORM_MTK_SSC327DE__) || defined(_SDK_SC335X_128M_) ||       \
    defined(__PLATFORM_MTK_SSC369G__)
#define P2P_PARAM_SIZE (512 * 1024)
#elif defined(_SDK_SC335X_16M_) || (defined(__PLATFORM_NT9856X__) && defined(_SDK_NT98566_F16M_))
#define P2P_PARAM_SIZE (32 * 1024)
#elif defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_AX620__) || \
    (defined(__PLATFORM_NT9856X__) && defined(_SDK_NT98566_)) ||      \
    defined(__PLATFORM_NT9853X__)
#define P2P_PARAM_SIZE (1 * 1024 * 1024)
#endif


#if defined(__PLATFORM_MTK_SSC379G__) && defined(_SUPPORT_THERMAL_)
#define READONLY_PARAM_SIZE (512 * 1024)
#endif


#if defined(__PLATFORM_MTK_SSC379G__) && defined(_SUPPORT_THERMAL_)
#define CALIBRATE_PARAM_SIZE (1 * 1024 * 1024)
#endif


#ifdef _SDK_SC338Q_64M_
#define SIREN_DATA_SIZE (512 * 1024)
#else
#define SIREN_DATA_SIZE (1 * 1024 * 1024)
#endif

class FlashManage
{
public:
    
    enum FlashType_E
    {
        Invailed_E,
        NandFlash_E,
        NorFlash_E,
        EMMC_E,
    };

    
    enum DataPartType_E
    {
        
        MainNormalParam_E,       
        BackupNormalParam_E,     
        Old_BackupNormalParam_E, 

        
        P2PParam_E,       
        ReadOnlyParam_E,  
        CalibrateParam_E, 

        
        LogData_E,   
        SirenData_E, 

        
        UbootDrvParam_E, 
        AppDrvParam_E,   

        
        OpteeParam_E, 
    };

    static FlashManage *Instance()
    {
        static FlashManage obj;
        return &obj;
    }

    bool ReadFlash(DataPartType_E eType, void *pData, unsigned int u32Size, unsigned int u32Offset = 0);
    bool WriteFlash(DataPartType_E eType, void *pData, unsigned int u32Size, unsigned int u32Offset = 0);
    unsigned int GetDataPartSize(DataPartType_E eType);

    inline FlashType_E GetFlashType()
    {
        return m_eFlashType;
    }

private:
    
    enum FlashPartType_E
    {
        Param_E,      
        P2P_E,        
        Log_E,        
        DrvParam_E,   
        TeeosParam_E, 
    };

    
    struct FlashPartInfo_S
    {
        RsMuteLock Lock;      
        std::string sName;    
        std::string sPath;    
        unsigned int u32Size; 
    };

    
    struct DataPartInfo_S
    {
        std::shared_ptr<FlashPartInfo_S> pstFlashPartInfo; 
        std::string sName;                                 
        unsigned int u32Offset;                            
        unsigned int u32Size;                              
    };

    FlashManage();
    void InitFlashPart();
    void InitDataPart();

    FlashType_E m_eFlashType{Invailed_E};                                             
    std::map<FlashPartType_E, std::shared_ptr<FlashPartInfo_S>> m_mapFlashPartInfo{}; 
    std::map<DataPartType_E, std::shared_ptr<DataPartInfo_S>> m_mapDataPartInfo{};    
};
