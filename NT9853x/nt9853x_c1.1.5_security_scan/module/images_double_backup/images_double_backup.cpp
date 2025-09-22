#ifdef _SUPPORT_IMAGES_DOUBLE_BACKUP_

#include "images_double_backup.h"
#include "flashmanage.h"
#include "upgrade.h"
#include "cmder.h"
#include "commonfunc.h"
#include "json_param_manage.h"
#include "log.h"
#include <set>
#include <thread>
#include <fstream>
#include <sys/prctl.h>


struct UbootDrvParam_S
{
    char s8BootPartition; 
    char s8CrcCheckA;     
    char s8CrcCheckB;     
    char s8BootAcnt;      
    char s8BootBcnt;      
};


struct AppDrvParam_S
{
    unsigned long long u64APartCrcPts; 
    unsigned int u32APartSize[32];     
    unsigned int u32APartCrc[32];      
    unsigned long long u64BPartCrcPts; 
    unsigned int u32BPartSize[32];     
    unsigned int u32BPartCrc[32];      
};


struct PartInfo_S
{
    std::string sPath;    
    unsigned int u32Size; 
};


static std::set<IPC_UPGRADE_PART_E> g_SupportDoubleBackup{IPC_UPGRADE_PART_UBOOT, IPC_UPGRADE_PART_KERNEL,
                                                          IPC_UPGRADE_PART_ROOTFS, IPC_UPGRADE_PART_APP,
                                                          IPC_UPGRADE_PART_FDT, IPC_UPGRADE_PART_ATF,
                                                          IPC_UPGRADE_PART_TEEOS};


static std::map<int, std::string> g_mapPartName[2]{};



int GetCurPart()
{
    int s32PartIndex = 0;

    UbootDrvParam_S stUbootDrvParam{};
    if (FlashManage::Instance()->ReadFlash(FlashManage::UbootDrvParam_E, &stUbootDrvParam, sizeof(stUbootDrvParam)))
    {
        if (stUbootDrvParam.s8BootPartition == 0x11) 
            s32PartIndex = 0;
        else if (stUbootDrvParam.s8BootPartition == 0x22) 
            s32PartIndex = 1;
        else 
            CDEBUG(DBG_COLOR_RED, "Not match s8BootPartition = 0x%x", stUbootDrvParam.s8BootPartition);
    }
    else 
    {
        CDEBUG(DBG_COLOR_RED, "ReadFlash failed");
    }

    return s32PartIndex;
}
 bool GetPartInfo(int s32PartIndex, std::map<int, PartInfo_S> &mapInfo)
{
    FlashManage::FlashType_E eFlashType = FlashManage::Instance()->GetFlashType();

    std::string sFlashPathPrefix, sFileName, sKeyStr;
    if (eFlashType == FlashManage::EMMC_E)
    {
        sFlashPathPrefix = "/dev/";
        sFileName = "/proc/nvt_info/emmc";
        sKeyStr = "mmcblk2p";
    }
    else
    {
        sFileName = "/proc/mtd";
        sKeyStr = "mtd";

        if (eFlashType == FlashManage::NandFlash_E)
            sFlashPathPrefix = "/dev/mtd";
        else
            sFlashPathPrefix = "/dev/mtdblock";
    }

    
    std::ifstream file(sFileName.c_str(), std::ios::binary | std::ios::in);
    if (false == file.is_open())
    {
        CDEBUG(DBG_COLOR_RED, "Open %s failed", sFileName.c_str());
        return false;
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

        if (eFlashType == FlashManage::EMMC_E)
        {
             if (vData.size() != 6)
                continue;

            for (int j = 0; j < IPC_UPGRADE_PART_NEWPART; j++)
            {
                if (vData[1] == g_mapPartName[s32PartIndex][j])
                {
                    mapInfo[j].sPath = sFlashPathPrefix + vData[5];
                    mapInfo[j].u32Size = std::stoi(vData[4]) * 512;
                    break;
                }
            }
        }
        else
        {
             if (vData.size() != 4)
                continue;

            
            unsigned int u32MtdNum = 0;
            sscanf(sLineData.c_str(), "mtd%u", &u32MtdNum);

            
            vData[3] = vData[3].substr(1, vData[3].size() - 2);

            for (int j = 0; j < IPC_UPGRADE_PART_NEWPART; j++)
            {
                if (vData[3] == g_mapPartName[s32PartIndex][j])
                {
                    mapInfo[j].sPath = sFlashPathPrefix + std::to_string(u32MtdNum);
                    mapInfo[j].u32Size = std::stoi(vData[1], nullptr, 16);
                    break;
                }
            }
        }
    }

    for (const auto &pair : mapInfo)
    {
        DEBUG("[%s %d] path:%s, size = 0x%X",
              g_mapPartName[s32PartIndex][pair.first].c_str(), pair.first,
              pair.second.sPath.c_str(), pair.second.u32Size);
    }

    return true;
}
 void PrintDrvParam(const UbootDrvParam_S *pstUbootDrvParam, const AppDrvParam_S *pstAppDrvParam)
{
    DEBUG("############################## Print drvparam ##############################");
    if (pstUbootDrvParam)
    {
        DEBUG("s8BootPartition = 0x%x", pstUbootDrvParam->s8BootPartition);
        DEBUG("s8CrcCheckA = 0x%x, s8CrcCheckB = 0x%x", pstUbootDrvParam->s8CrcCheckA, pstUbootDrvParam->s8CrcCheckB);
    }
    if (pstAppDrvParam)
    {
        DEBUG("u64APartCrcPts = %llu, u64BPartCrcPts = %llu",
              pstAppDrvParam->u64APartCrcPts, pstAppDrvParam->u64BPartCrcPts);

        for (int i = 0; i < IPC_UPGRADE_PART_NEWPART; i++)
        {
            if (g_SupportDoubleBackup.end() != g_SupportDoubleBackup.find((IPC_UPGRADE_PART_E)i))
            {
                DEBUG("[%s %d] u32APartSize = 0x%x, u32APartCrc = 0x%x",
                      g_mapPartName[0][i].c_str(), i,
                      pstAppDrvParam->u32APartSize[i], pstAppDrvParam->u32APartCrc[i]);
                DEBUG("[%s %d] u32BPartSize = 0x%x, u32BPartCrc = 0x%x",
                      g_mapPartName[1][i].c_str(), i,
                      pstAppDrvParam->u32BPartSize[i], pstAppDrvParam->u32BPartCrc[i]);
            }
        }
    }
    DEBUG("############################################################################");
}
 void CorrectCrcThread(UbootDrvParam_S stUbootDrvParam, AppDrvParam_S stAppDrvParam)
{
    prctl(PR_SET_NAME, (unsigned long)"CorrectCrcThread", 0, 0, 0);

    
    sleep(60);

    CDEBUG(DBG_COLOR_PURPLE, "Start correct crc");

    bool bWriteFlash = false;
    int s32PartIndex = 0;
    std::map<int, PartInfo_S> mapInfo{};

    if (stUbootDrvParam.s8BootPartition == 0x11) 
        s32PartIndex = 0;
    else if (stUbootDrvParam.s8BootPartition == 0x22) 
        s32PartIndex = 1;
    else
        CDEBUG(DBG_COLOR_RED, "Not match s8BootPartition = 0x%x", stUbootDrvParam.s8BootPartition);

    
    if (false == GetPartInfo(s32PartIndex, mapInfo))
    {
        CDEBUG(DBG_COLOR_RED, "GetPartInfo failed, s32PartIndex = %d", s32PartIndex);
        return;
    }

    
    FlashManage::FlashType_E eFlashType = FlashManage::Instance()->GetFlashType();

    
    for (const auto &pair : mapInfo)
    {
        if (pair.second.sPath.empty() || (pair.second.u32Size == 0))
        {
            CDEBUG(DBG_COLOR_RED, "[%s %d] Part info invaild, sPath = %s, u32Size = 0x%x",
                   g_mapPartName[s32PartIndex][pair.first].c_str(), pair.first,
                   mapInfo[pair.first].sPath.c_str(), mapInfo[pair.first].u32Size);
            continue;
        }

        unsigned int u32CrcValue = 0;

        
        if (eFlashType == FlashManage::NandFlash_E)
        {
            if (0 != Cmder::nandcrc_mtd(pair.second.sPath.c_str(), 0, &u32CrcValue, pair.second.u32Size))
            {
                CDEBUG(DBG_COLOR_RED, "[%s %d] nandcrc_mtd failed, u32Size = %d",
                       g_mapPartName[s32PartIndex][pair.first].c_str(), pair.first, pair.second.u32Size);
                continue;
            }
        }
        else if (eFlashType == FlashManage::EMMC_E)
        {
            std::vector<char> vData(128 * 1024, 0);

            
            int s32Fd = open(pair.second.sPath.c_str(), O_RDONLY);
            if (s32Fd < 0)
            {
                CDEBUG(DBG_COLOR_RED, "open %s failed, err:%s", pair.second.sPath.c_str(), strerror(errno));
                continue;
            }

            
            while (1)
            {
                int s32Ret = read(s32Fd, vData.data(), vData.size());
                if (s32Ret < 0)
                {
                    CDEBUG(DBG_COLOR_RED, "read %s failed, s32Ret = %d, err:%s",
                           pair.second.sPath.c_str(), s32Ret, strerror(errno));
                    u32CrcValue = 0;
                    break;
                }
                else if (s32Ret == 0)
                    break;

                u32CrcValue = GenerateCrc(u32CrcValue, vData.data(), s32Ret);
            }

            close(s32Fd);

            if (u32CrcValue == 0)
            {
                CDEBUG(DBG_COLOR_RED, "%s u32CrcValue = %d", pair.second.sPath.c_str(), u32CrcValue);
                continue;
            }
        }

        if (s32PartIndex == 0)
        {
            bWriteFlash = ((stAppDrvParam.u32APartSize[pair.first] != pair.second.u32Size) ||
                           (stAppDrvParam.u32APartCrc[pair.first] != u32CrcValue))
                              ? true
                              : bWriteFlash;

            stAppDrvParam.u32APartSize[pair.first] = pair.second.u32Size;
            stAppDrvParam.u32APartCrc[pair.first] = u32CrcValue;
        }
        else if (s32PartIndex == 1)
        {
            bWriteFlash = ((stAppDrvParam.u32BPartSize[pair.first] != pair.second.u32Size) ||
                           (stAppDrvParam.u32BPartCrc[pair.first] != u32CrcValue))
                              ? true
                              : bWriteFlash;

            stAppDrvParam.u32BPartSize[pair.first] = pair.second.u32Size;
            stAppDrvParam.u32BPartCrc[pair.first] = u32CrcValue;
        }
    }

    if (bWriteFlash)
    {
        
        if (s32PartIndex == 0)
            stAppDrvParam.u64APartCrcPts = time(NULL);
        else
            stAppDrvParam.u64BPartCrcPts = time(NULL);

        
        if (false == FlashManage::Instance()->WriteFlash(FlashManage::AppDrvParam_E, &stAppDrvParam, sizeof(stAppDrvParam)))
        {
            CDEBUG(DBG_COLOR_RED, "WriteFlash failed");
            return;
        }

        
        PrintDrvParam(NULL, &stAppDrvParam);

        
        if (pIpcJParmManage().getFuncSwitch()->LogEnable)
        {
            IpcLog_t stLog{};
            stLog.MainType = LOG_SYSTEM;
            stLog.SubType = SYS_CORRECT_PART_CRC;
            stLog.LogInfo.SystemLog.ImagePart = s32PartIndex;
            Log::Instance()->WriteLog(stLog);
        }
    }

    CDEBUG(DBG_COLOR_PURPLE, "Finsh correct crc, bWriteFlash = %d", bWriteFlash);
}


void InitImagesDoubleBackup()
{
    
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_AX620__) || defined(__PLATFORM_NT9856X__) || defined(__PLATFORM_NT9853X__)
    g_mapPartName[0][IPC_UPGRADE_PART_UBOOT] = "uboot";
    g_mapPartName[1][IPC_UPGRADE_PART_UBOOT] = "uboot_s";
#else
    g_mapPartName[0][IPC_UPGRADE_PART_UBOOT] = "boot";
    g_mapPartName[1][IPC_UPGRADE_PART_UBOOT] = "boot_s";
#endif
    g_mapPartName[0][IPC_UPGRADE_PART_KERNEL] = "kernel";
    g_mapPartName[1][IPC_UPGRADE_PART_KERNEL] = "kernel_s";
    g_mapPartName[0][IPC_UPGRADE_PART_ROOTFS] = "rootfs";
    g_mapPartName[1][IPC_UPGRADE_PART_ROOTFS] = "rootfs_s";
    g_mapPartName[0][IPC_UPGRADE_PART_APP] = "app";
    g_mapPartName[1][IPC_UPGRADE_PART_APP] = "app_s";
    g_mapPartName[0][IPC_UPGRADE_PART_FDT] = "fdt";
    g_mapPartName[1][IPC_UPGRADE_PART_FDT] = "fdt_s";
    g_mapPartName[0][IPC_UPGRADE_PART_ATF] = "atf";
    g_mapPartName[1][IPC_UPGRADE_PART_ATF] = "atf_s";
    g_mapPartName[0][IPC_UPGRADE_PART_TEEOS] = "teeos";
    g_mapPartName[1][IPC_UPGRADE_PART_TEEOS] = "teeos_s";

    UbootDrvParam_S stUbootDrvParam{};
    if (false == FlashManage::Instance()->ReadFlash(FlashManage::UbootDrvParam_E, &stUbootDrvParam, sizeof(stUbootDrvParam)))
    {
        CDEBUG(DBG_COLOR_RED, "ReadFlash failed");
        return;
    }

    AppDrvParam_S stAppDrvParam{};
    if (false == FlashManage::Instance()->ReadFlash(FlashManage::AppDrvParam_E, &stAppDrvParam, sizeof(stAppDrvParam)))
    {
        CDEBUG(DBG_COLOR_RED, "ReadFlash failed");
        return;
    }

    
    PrintDrvParam(&stUbootDrvParam, &stAppDrvParam);

    
    if (((stUbootDrvParam.s8BootPartition == 0x11) && (stUbootDrvParam.s8CrcCheckA != 0xaa)) ||
        ((stUbootDrvParam.s8BootPartition == 0x22) && (stUbootDrvParam.s8CrcCheckB != 0xaa)))
    {
        std::thread CorrectCrcThreadObj(&CorrectCrcThread, stUbootDrvParam, stAppDrvParam);
        CorrectCrcThreadObj.detach();
    }
}

#endif
