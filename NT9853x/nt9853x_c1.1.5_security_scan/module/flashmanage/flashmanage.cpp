#include "flashmanage.h"
#include "commondebug.h"
#include "cmder.h"
#include <fstream>
#include <sstream>
#include <fcntl.h>
#include <unistd.h>
#include <vector>
 bool FlashManage::ReadFlash(DataPartType_E eType, void *pData, unsigned int u32Size, unsigned int u32Offset)
{
    auto iter = m_mapDataPartInfo.find(eType);
    if (iter == m_mapDataPartInfo.end())
    {
        CDEBUG(DBG_COLOR_RED, "Not found eType = %d", eType);
        return false;
    }
    else if (iter->second == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "eType = %d data invaild", eType);
        return false;
    }

    
    if (u32Offset + u32Size > iter->second->u32Size)
    {
        CDEBUG(DBG_COLOR_RED, "Out of range, u32Offset = 0x%X, u32Size = 0x%X, part size = 0x%X",
               u32Offset, u32Size, iter->second->u32Size);
        return false;
    }

    CDEBUG(DBG_COLOR_YELLOW, "[%s]<%s> u32Offset = 0x%X, u32Size = 0x%X, part size = 0x%X",
           iter->second->pstFlashPartInfo->sName.c_str(), iter->second->sName.c_str(),
           u32Offset, u32Size, iter->second->u32Size);

    RsMuteLock::RsObjLock Lock(iter->second->pstFlashPartInfo->Lock);

    if (m_eFlashType == NandFlash_E)
    {
        return (0 == Cmder::nandread_mtd(iter->second->pstFlashPartInfo->sPath.c_str(),
                                         iter->second->u32Offset + u32Offset, (char *)pData, u32Size))
                   ? true
                   : false;
    }
    else if ((m_eFlashType == NorFlash_E) || (m_eFlashType == EMMC_E))
    {
        int s32Fd = open(iter->second->pstFlashPartInfo->sPath.c_str(), O_RDONLY);
        if (s32Fd < 0)
        {
            CDEBUG(DBG_COLOR_RED, "open %s failed, err:%s",
                   iter->second->pstFlashPartInfo->sPath.c_str(), strerror(errno));
            return false;
        }

        int s32Ret = lseek(s32Fd, iter->second->u32Offset + u32Offset, SEEK_SET);
        if (s32Ret != iter->second->u32Offset + u32Offset)
        {
            CDEBUG(DBG_COLOR_RED, "lseek %s failed, s32Ret = %d, err:%s",
                   iter->second->pstFlashPartInfo->sPath.c_str(), s32Ret, strerror(errno));
            close(s32Fd);
            return false;
        }

		if(pData && u32Size > 0)
		{
        	s32Ret = read(s32Fd, pData, u32Size);
		}
		
        if (s32Ret != u32Size)
        {
            CDEBUG(DBG_COLOR_RED, "read %s failed, s32Ret = %d, err:%s",
                   iter->second->pstFlashPartInfo->sPath.c_str(), s32Ret, strerror(errno));
            close(s32Fd);
            return false;
        }

        close(s32Fd);
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "Flash type invailed");
        return false;
    }

    return true;
}
 bool FlashManage::WriteFlash(DataPartType_E eType, void *pData, unsigned int u32Size, unsigned int u32Offset)
{
    auto iter = m_mapDataPartInfo.find(eType);
    if (iter == m_mapDataPartInfo.end())
    {
        CDEBUG(DBG_COLOR_RED, "Not found eType = %d", eType);
        return false;
    }
    else if (iter->second == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "eType = %d data invaild", eType);
        return false;
    }

    
    if (u32Offset + u32Size > iter->second->u32Size)
    {
        CDEBUG(DBG_COLOR_RED, "Out of range, u32Offset = 0x%X, u32Size = 0x%X, part size = 0x%X",
               u32Offset, u32Size, iter->second->u32Size);
        return false;
    }

    CDEBUG(DBG_COLOR_YELLOW, "[%s]<%s> u32Offset = 0x%X, u32Size = 0x%X, part size = 0x%X",
           iter->second->pstFlashPartInfo->sName.c_str(), iter->second->sName.c_str(),
           u32Offset, u32Size, iter->second->u32Size);

    RsMuteLock::RsObjLock Lock(iter->second->pstFlashPartInfo->Lock);

    if (m_eFlashType == NandFlash_E)
    {
        return (0 == Cmder::nandwrite_mtd(iter->second->pstFlashPartInfo->sPath.c_str(),
                                          iter->second->u32Offset + u32Offset, (char *)pData, u32Size))
                   ? true
                   : false;
    }
    else if ((m_eFlashType == NorFlash_E) || (m_eFlashType == EMMC_E))
    {
        int s32Fd = open(iter->second->pstFlashPartInfo->sPath.c_str(), O_WRONLY);
        if (s32Fd < 0)
        {
            CDEBUG(DBG_COLOR_RED, "open %s failed, err:%s",
                   iter->second->pstFlashPartInfo->sPath.c_str(), strerror(errno));
            return false;
        }

        int s32Ret = lseek(s32Fd, iter->second->u32Offset + u32Offset, SEEK_SET);
        if (s32Ret != iter->second->u32Offset + u32Offset)
        {
            CDEBUG(DBG_COLOR_RED, "lseek %s failed, s32Ret = %d, err:%s",
                   iter->second->pstFlashPartInfo->sPath.c_str(), s32Ret, strerror(errno));
            close(s32Fd);
            return false;
        }

        s32Ret = write(s32Fd, pData, u32Size);
        if (s32Ret != u32Size)
        {
            CDEBUG(DBG_COLOR_RED, "write %s failed, s32Ret = %d, err:%s",
                   iter->second->pstFlashPartInfo->sPath.c_str(), s32Ret, strerror(errno));
            close(s32Fd);
            return false;
        }

        fsync(s32Fd);
        close(s32Fd);
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "Flash type invailed");
        return false;
    }

    return true;
}


unsigned int FlashManage::GetDataPartSize(DataPartType_E eType)
{
    auto iter = m_mapDataPartInfo.find(eType);
    if (iter == m_mapDataPartInfo.end())
    {
        CDEBUG(DBG_COLOR_RED, "Not found eType = %d", eType);
        return 0;
    }
    else if (iter->second == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "eType = %d data invaild", eType);
        return 0;
    }

    return iter->second->u32Size;
}


void FlashManage::InitFlashPart()
{
    std::string sFlashPathPrefix, sFileName, sKeyStr;
    if (m_eFlashType == EMMC_E)
    {
        sFlashPathPrefix = "/dev/";
        sFileName = "/proc/nvt_info/emmc";
        sKeyStr = "mmcblk2p";
    }
    else
    {
        sFileName = "/proc/mtd";
        sKeyStr = "mtd";

        if (m_eFlashType == NandFlash_E)
            sFlashPathPrefix = "/dev/mtd";
        else
            sFlashPathPrefix = "/dev/mtdblock";
    }

    std::map<std::string, FlashPartType_E> mapFlashPartName{};
    mapFlashPartName["para"] = Param_E;
    mapFlashPartName["p2p"] = P2P_E;
    mapFlashPartName["log"] = Log_E;
    mapFlashPartName["drvparam"] = DrvParam_E;
    mapFlashPartName["teeosparam"] = TeeosParam_E;

    
    std::ifstream file(sFileName.c_str(), std::ios::binary | std::ios::in);
    if (false == file.is_open())
    {
        CDEBUG(DBG_COLOR_RED, "Open %s failed", sFileName.c_str());
        return;
    }

    
    std::string sLineData;
    while (std::getline(file, sLineData))
    {
        if (std::string::npos == sLineData.find(sKeyStr))
            continue;

        std::vector<std::string> vData{};
        std::istringstream iss(sLineData);
        std::string str;

        
        while (iss >> str)
        {
            if (false == str.empty())
                vData.push_back(str);
        }

        if (m_eFlashType == EMMC_E)
        {
             if (vData.size() != 6)
                continue;

            
            auto iter = mapFlashPartName.find(vData[1]);
            if (iter != mapFlashPartName.end())
            {
                
                std::shared_ptr<FlashPartInfo_S> pstFlashPartInfo = std::make_shared<FlashPartInfo_S>();
                pstFlashPartInfo->sName = iter->first;
                pstFlashPartInfo->sPath = sFlashPathPrefix + vData[5];
                pstFlashPartInfo->u32Size = std::stoi(vData[4]) * 512;
                m_mapFlashPartInfo[iter->second] = pstFlashPartInfo;
            }
        }
        else
        {
             if (vData.size() != 4)
                continue;

            
            unsigned int u32MtdNum = 0;
            sscanf(sLineData.c_str(), "mtd%u", &u32MtdNum);

            
            vData[3] = vData[3].substr(1, vData[3].size() - 2);

            
            auto iter = mapFlashPartName.find(vData[3]);
            if (iter != mapFlashPartName.end())
            {
                
                std::shared_ptr<FlashPartInfo_S> pstFlashPartInfo = std::make_shared<FlashPartInfo_S>();
                pstFlashPartInfo->sName = iter->first;
                pstFlashPartInfo->sPath = sFlashPathPrefix + std::to_string(u32MtdNum);
                pstFlashPartInfo->u32Size = std::stoi(vData[1], nullptr, 16);
                m_mapFlashPartInfo[iter->second] = pstFlashPartInfo;
            }
        }
    }

    for (const auto &pair : m_mapFlashPartInfo)
        DEBUG("[%s] path:%s, size = 0x%X", pair.second->sName.c_str(), pair.second->sPath.c_str(), pair.second->u32Size);
}


void FlashManage::InitDataPart()
{
    
    {
        // MainNormalParam_E
        m_mapDataPartInfo[MainNormalParam_E] = std::make_shared<DataPartInfo_S>();
        m_mapDataPartInfo[MainNormalParam_E]->sName = "MainNormalParam";
        m_mapDataPartInfo[MainNormalParam_E]->pstFlashPartInfo = m_mapFlashPartInfo[Param_E];
        m_mapDataPartInfo[MainNormalParam_E]->u32Offset = 0;
        m_mapDataPartInfo[MainNormalParam_E]->u32Size = NORMAL_PARAM_SIZE;

        // BackupNormalParam_E
        m_mapDataPartInfo[BackupNormalParam_E] = std::make_shared<DataPartInfo_S>();
        m_mapDataPartInfo[BackupNormalParam_E]->pstFlashPartInfo = m_mapFlashPartInfo[Param_E];
        m_mapDataPartInfo[BackupNormalParam_E]->sName = "BackupNormalParam";
        m_mapDataPartInfo[BackupNormalParam_E]->u32Offset = BACKUP_NORMAL_PARAM_OFFSET;
        m_mapDataPartInfo[BackupNormalParam_E]->u32Size = NORMAL_PARAM_SIZE;

        // Old_BackupNormalParam_E
        m_mapDataPartInfo[Old_BackupNormalParam_E] = std::make_shared<DataPartInfo_S>();
        m_mapDataPartInfo[Old_BackupNormalParam_E]->sName = "OldBackupNormalParam";
        m_mapDataPartInfo[Old_BackupNormalParam_E]->pstFlashPartInfo = m_mapFlashPartInfo[Param_E];
        m_mapDataPartInfo[Old_BackupNormalParam_E]->u32Offset = NORMAL_PARAM_SIZE;
        m_mapDataPartInfo[Old_BackupNormalParam_E]->u32Size = NORMAL_PARAM_SIZE;
    }

    
    {
        // P2PParam_E
        m_mapDataPartInfo[P2PParam_E] = std::make_shared<DataPartInfo_S>();
        m_mapDataPartInfo[P2PParam_E]->sName = "P2PParam";
        m_mapDataPartInfo[P2PParam_E]->pstFlashPartInfo = m_mapFlashPartInfo[P2P_E];
        m_mapDataPartInfo[P2PParam_E]->u32Offset = 0;
        m_mapDataPartInfo[P2PParam_E]->u32Size = P2P_PARAM_SIZE;

        // ReadOnlyParam_E
        m_mapDataPartInfo[ReadOnlyParam_E] = std::make_shared<DataPartInfo_S>();
        m_mapDataPartInfo[ReadOnlyParam_E]->sName = "ReadOnlyParam";
        m_mapDataPartInfo[ReadOnlyParam_E]->pstFlashPartInfo = m_mapFlashPartInfo[P2P_E];
        m_mapDataPartInfo[ReadOnlyParam_E]->u32Offset = P2P_PARAM_SIZE;
#ifdef READONLY_PARAM_SIZE
        m_mapDataPartInfo[ReadOnlyParam_E]->u32Size = READONLY_PARAM_SIZE;
#else
        m_mapDataPartInfo[ReadOnlyParam_E]->u32Size = m_mapFlashPartInfo[P2P_E]->u32Size -
                                                      m_mapDataPartInfo[ReadOnlyParam_E]->u32Offset;
#endif

        // CalibrateParam_E
#ifdef CALIBRATE_PARAM_SIZE
        m_mapDataPartInfo[CalibrateParam_E] = std::make_shared<DataPartInfo_S>();
        m_mapDataPartInfo[CalibrateParam_E]->sName = "CalibrateParam";
        m_mapDataPartInfo[CalibrateParam_E]->pstFlashPartInfo = m_mapFlashPartInfo[P2P_E];
        m_mapDataPartInfo[CalibrateParam_E]->u32Offset = m_mapDataPartInfo[ReadOnlyParam_E]->u32Offset +
                                                         m_mapDataPartInfo[ReadOnlyParam_E]->u32Size;
        m_mapDataPartInfo[CalibrateParam_E]->u32Size = CALIBRATE_PARAM_SIZE;
#endif
    }

    
    {
        // LogData_E
        m_mapDataPartInfo[LogData_E] = std::make_shared<DataPartInfo_S>();
        m_mapDataPartInfo[LogData_E]->sName = "LogData";
        m_mapDataPartInfo[LogData_E]->pstFlashPartInfo = m_mapFlashPartInfo[Log_E];
        m_mapDataPartInfo[LogData_E]->u32Offset = 0;
#ifdef SIREN_DATA_SIZE
        if ((m_eFlashType == NandFlash_E) || (m_eFlashType == EMMC_E))
        {
            m_mapDataPartInfo[LogData_E]->u32Size = m_mapFlashPartInfo[Log_E]->u32Size - SIREN_DATA_SIZE;
        }
        else
#endif
        {
            m_mapDataPartInfo[LogData_E]->u32Size = m_mapFlashPartInfo[Log_E]->u32Size;
        }

        // SirenData_E
#ifdef SIREN_DATA_SIZE
        m_mapDataPartInfo[SirenData_E] = std::make_shared<DataPartInfo_S>();
        m_mapDataPartInfo[SirenData_E]->sName = "SirenData";
        m_mapDataPartInfo[SirenData_E]->pstFlashPartInfo = m_mapFlashPartInfo[Log_E];
        m_mapDataPartInfo[SirenData_E]->u32Offset = m_mapDataPartInfo[LogData_E]->u32Size;
        m_mapDataPartInfo[SirenData_E]->u32Size = SIREN_DATA_SIZE;
#endif
    }

    
#ifdef _SUPPORT_IMAGES_DOUBLE_BACKUP_
    {
        // UbootDrvParam_E
        m_mapDataPartInfo[UbootDrvParam_E] = std::make_shared<DataPartInfo_S>();
        m_mapDataPartInfo[UbootDrvParam_E]->sName = "UbootDrvParam";
        m_mapDataPartInfo[UbootDrvParam_E]->pstFlashPartInfo = m_mapFlashPartInfo[DrvParam_E];
        m_mapDataPartInfo[UbootDrvParam_E]->u32Offset = 0;
        m_mapDataPartInfo[UbootDrvParam_E]->u32Size = m_mapFlashPartInfo[DrvParam_E]->u32Size / 2;

        // AppDrvParam_E
        m_mapDataPartInfo[AppDrvParam_E] = std::make_shared<DataPartInfo_S>();
        m_mapDataPartInfo[AppDrvParam_E]->sName = "AppDrvParam";
        m_mapDataPartInfo[AppDrvParam_E]->pstFlashPartInfo = m_mapFlashPartInfo[DrvParam_E];
        m_mapDataPartInfo[AppDrvParam_E]->u32Offset = m_mapDataPartInfo[UbootDrvParam_E]->u32Size;
        m_mapDataPartInfo[AppDrvParam_E]->u32Size = m_mapFlashPartInfo[DrvParam_E]->u32Size / 2;
    }
#endif

    
#ifdef _SUPPORT_OPTEE_SECURE_STORAGE_
    {
        // TeeosParam_E
        m_mapDataPartInfo[OpteeParam_E] = std::make_shared<DataPartInfo_S>();
        m_mapDataPartInfo[OpteeParam_E]->sName = "TeeosParam";
        m_mapDataPartInfo[OpteeParam_E]->pstFlashPartInfo = m_mapFlashPartInfo[TeeosParam_E];
        m_mapDataPartInfo[OpteeParam_E]->u32Offset = 0;
        m_mapDataPartInfo[OpteeParam_E]->u32Size = m_mapFlashPartInfo[TeeosParam_E]->u32Size;
    }
#endif

    for (const auto &pair : m_mapDataPartInfo)
    {
        DEBUG("[%s]<%s> offset = 0x%X, size = 0x%X",
              pair.second->pstFlashPartInfo->sName.c_str(), pair.second->sName.c_str(),
              pair.second->u32Offset, pair.second->u32Size);
    }
}

FlashManage::FlashManage()
{
    
    std::ifstream fs("/sys/class/mtd/mtd0/type", std::ios::binary | std::ios::in);
    if (fs.is_open())
    {
        std::stringstream sData;
        sData << fs.rdbuf();

        if (std::string::npos != sData.str().find("nand"))
            m_eFlashType = NandFlash_E;
        else if (std::string::npos != sData.str().find("nor"))
            m_eFlashType = NorFlash_E;
        else
            CDEBUG(DBG_COLOR_RED, "Not match flash type %s", sData.str().c_str());
    }
    else
    {
        fs.open("/sys/class/mmc_host/mmc2/mmc2:0001/type", std::ios::binary | std::ios::in);
        if (fs.is_open())
        {
            std::stringstream sData;
            sData << fs.rdbuf();

            if (std::string::npos != sData.str().find("MMC"))
                m_eFlashType = EMMC_E;
            else
                CDEBUG(DBG_COLOR_RED, "Not match flash type %s", sData.str().c_str());
        }
    }

    if (m_eFlashType == Invailed_E)
    {
        CDEBUG(DBG_COLOR_RED, "Unrecognized flash type");
        return;
    }

    DEBUG("m_eFlashType = %d", m_eFlashType);

    InitFlashPart();
    InitDataPart();
}
