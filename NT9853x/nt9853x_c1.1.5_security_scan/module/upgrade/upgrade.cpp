#include "upgrade.h"
#include "mainthread.h"
#include "NewEventAlarm.h"
#include "intf_upgrade.h"
#include "commonthread.h"
#include "online_upgrade.h"
#include "httpapi_upgrade.h"
#include "systimemanage.h"
#include "WatchDog.h"
#include "soft_dog.h"
#include "log.h"
#include "cmder.h"
#include "sdkcp_manage.h"
#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
#include <sys/mman.h>
#include "ciphermanage.h"
#endif
#ifdef _SUPPORT_THERMAL_
#include "thermalfunc.h"
#include "thermalmanage.h"
#endif
#ifdef _SUPPORT_RS_FOCUS_
#include "intf_rsfocus.h"
#endif
#include "dome_public.h"
#ifdef _SUPPORT_STRESSTEST_
#include "stresstest.h"
#endif
#if defined(__PLATFORM_AX620__)
#include "ax_sys_api.h"
#include "ax_isp.h"
#endif
#include "json_param_manage.h"
#ifdef _SUPPORT_RS_CLOUD_
#include "rs_cloud.h"
#endif
#ifdef _SUPPORT_DEVICE_LEDSTATUS_
#include "ledmanage.h"
#endif
#ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_
#include "voicebroadcast.h"
#endif
#include "sdkcp_api.h"
#include "pub_version.h"
#include "product_category_manage.h"

#ifdef _SUPPORT_INT_V3_
#include "aidbengine.h"
#include "acsdbengine.h"
#endif
#include "pub_customer.h"
#include <random>

 
#define UPGRADE_FILE_CONFIG "/tmp/upgrade/upgradeinfo"
 
#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
#if defined(__PLATFORM_MTK_SSC335X__)
#define UG_PHYADDR_PREFIX (128 * 1024)
#else
#define UG_PHYADDR_PREFIX (3 * 1024 * 1024)
#endif
#else
#define UG_PHYADDR_PREFIX (1 * 1024)
#endif

Upgrade::Upgrade() : _chkResCond(false), _cond(false), _download_tid(0), _dl_stop(false)
{
    m_upgradeBitmap = 0;
    m_serverHaveNewVersion = RS_FALSE;
    m_checkServerUpgradeTimerId = 0;
    m_newGrade = 1;
    m_curVer.clear();
    m_newVer.clear();
    m_mapLangTips.clear();
    InitDownloadUpgrade();
#if defined(_SDK_NT98525_)
    m_isCHIP98528 = isChipNT98528();
#endif
    m_UpgradeProcess = 0;
}

Upgrade::~Upgrade()
{
    StopDownloadUpgrade();
}

 
RS_BOOL Upgrade::CloseExeFunction()
{
    MainThread::Instance()->DeInitRtsp();
    MainThread::Instance()->StopMainThread();

#if defined(_SUPPORT_INT_V3_) && !defined(__PLATFORM_NT9856X__)
    if (pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
    {
        if (AIDBEngine::self() != NULL)
            AIDBEngine::self()->stop();
        if (ACSDBEngine::self() != NULL)
            ACSDBEngine::self()->stop();
    }
#endif

#if defined(_SUPPORT_RS_FOCUS_)
    CIntfDomeManage::Instance()->deInitdome();
    CIntfRSFocus::Instance()->DeInit();
#elif !defined(__PLATFORM_AX620__) && !defined(__PLATFORM_NT9856X__)
    if (pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable)
        OperationAFManager::Instance()->Get(0)->Rs_SetStopFvObtain();
#endif

#ifdef _SUPPORT_HKPROTOCOL_
    if (pIpcJParmManage().getFuncSwitch()->HkProtocolEnable)
    {
        if (MainThread::Instance()->m_HkNetParaState == RS_TRUE)
        {
            MainThread::Instance()->StopHkProtocol();
        }
    }
#endif

#ifdef _SUPPORT_THERMAL_
    ThermalFunc::Instance()->DeInit();
    ThermalManage::Instance()->DeInit();
#endif

#ifdef __PLATFORM_AX620__
    RS_S8 s8Cmd[128] = {0};
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "tinymix -D 0 set 10 0 0"); 
    Cmder::system(s8Cmd);
#endif

    SdkCpManage::Instance()->DeInit();

#ifdef __PLATFORM_AX620__
    AXIsp::Instance()->AXISP_Stop();
#endif

    SoftDog::Instance()->DeInit();
    WatchDog::Instance()->close();

#ifdef _SUPPORT_IPEYE_
    if (pIpcJParmManage().getFuncSwitch()->IPEYEEnable)
    {
        if (pIpcJParmManage().getFuncSwitch()->SupportLarga)
        {
            Cmder::system("cd /mnt;killall -9 LargaServer_dog.sh");
            Cmder::system("cd /mnt;killall -9 LargaServer");
        }
        else
        {
            Cmder::system("cd /mnt;killall -9 IpEyeServer_dog.sh");
            Cmder::system("cd /mnt;killall -9 IpEyeServer");
        }
    }
#endif

    return RS_TRUE;
}
 bool Upgrade::StartRemoteUpgrade(void **pBuf, unsigned long long u64BufSize)
{
#ifdef _SUPPORT_DEVICE_LEDSTATUS_
    if (pIpcJParmManage().getFuncSwitch()->LedStatuMode)
    {
        LedManage::Instance()->SetStatus(LedManage::UPGRADING);
    }
#endif

#ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_
    VoiceBroadcastManage::Instance()->StartBroadcast(VoiceBroadcastManage::VBT_UPGRADE, true);
#endif

    m_bUpgrading = true;

    
    CloseExeFunction();

    
    sleep(1);
#if defined(__PLATFORM_NT9852X__) && defined(__PLATFORM_NT9856X__) && defined(__PLATFORM_NT9853X__)
    Cmder::system("cat /proc/hdal/comm/info");
#elif defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_MTK_SSC379G__)
    Cmder::system("cat /proc/mi_modules/mi_sys_mma/mma_heap_name0");
#elif defined(__PLATFORM_AX620__)
    Cmder::system("cat /proc/ax_proc/mem_cmm_info");
#endif

    
#ifdef __PLATFORM_AX620__
    if (u64BufSize <= 0 || u64BufSize >= 256 * 1024 * 1024)
#else
    if (u64BufSize <= 0 || u64BufSize >= 128 * 1024 * 1024)
#endif
    {
        CDEBUG(DBG_COLOR_RED, "u64BufSize = %u invaild", u64BufSize);
        return false;
    }

    u64BufSize += UG_PHYADDR_PREFIX;
    m_u64ReqMemSize = SdkCp::RequestPhyMemory(u64BufSize, &m_pPhyAddr, &m_pVirAddr);
    if (m_u64ReqMemSize == 0)
    {
        CDEBUG(DBG_COLOR_RED, "RequestPhyMemory failed, u64BufSize = %u", u64BufSize);
        return false;
    }

    
    *pBuf = (char *)m_pVirAddr + UG_PHYADDR_PREFIX;
    return true;
}

RS_BOOL Upgrade::ValidSoftwareVersion(const RS_S8 *pVersion)
{
    if (pVersion && (strlen(pVersion) == SOFTWARE_VERSION_LEN))
    {
        if ((pVersion[0] == 'T') || (pVersion[0] == 'V'))
        {
            for (int i = 1; i < SOFTWARE_VERSION_LEN; i++)
            {
                if (!((pVersion[i] >= '0') && (pVersion[i] <= '9')))
                {
                    return RS_FALSE;
                }
            }
            return RS_TRUE;
        }
    }
    return RS_TRUE;
}

RS_S32 Upgrade::CompareVersion(const RS_S8 *pOldVer, const RS_S8 *pNewVer)
{
    if (ValidSoftwareVersion(pOldVer) && ValidSoftwareVersion(pNewVer))
    {
        if (pOldVer[0] == 'T')
        {
            if (pNewVer[0] == 'V')
            {
                 
                return 1;
            }
            else
            {
                if (strcmp(pOldVer, pNewVer) == 0)
                {
                     
                    return 0;
                }
                else
                {
                     
                    return 1;
                }
            }
        }
        else
        {
            if (pNewVer[0] == 'T')
            {
                 
                return 1;
            }
            else
            {
                if (strcmp(pOldVer, pNewVer) == 0)
                {
                     
                    return 0;
                }
                else
                {
                    return 1;  
                }
            }
        }
    }
    return -2;
}
 RS_S32 Upgrade::GetBitmapForUpgrade(RS_U32 *pBitmap, NewMode_upgradefileheaderentry_t *pUpgradePart, const std::string &sUpgradeFileName)
{
#ifdef _SUPPORT_STRESSTEST_
    Stresstest::Instance()->StressStop(); 
#endif

    if (pUpgradePart->partname == IPC_UPGRADE_PART_WWW)
    {
        
#if defined(_SDK_NT98566_F16M_) || defined(_SDK_FLASH_8M_)
        return 0;
#endif
    }
    else if ((pUpgradePart->partname == IPC_UPGRADE_PART_LOGO) ||
             (pUpgradePart->partname == IPC_UPGRADE_PART_FPGA) ||
             (pUpgradePart->partname == IPC_UPGRADE_PART_LOADER) ||
             (pUpgradePart->partname == IPC_UPGRADE_PART_FDT) ||
             (pUpgradePart->partname == IPC_UPGRADE_PART_ATF) ||
             (pUpgradePart->partname == IPC_UPGRADE_PART_TEEOS))
    {
        
        
        return 0;
    }

     
    if ((std::string::npos != sUpgradeFileName.find("_W")) || (std::string::npos != sUpgradeFileName.find("_F")))
    {
        SET_BIT_UNINT(pBitmap, pUpgradePart->partname);
        CDEBUG(DBG_COLOR_YELLOW, "All part will upgrade, include partname = %d", pUpgradePart->partname);
    }
    else
    {
         
        const IpcSysJsonPara::KeyParam_t *pstKeyParam = NULL;
        GetStructPtrM(pstKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);

        switch (pUpgradePart->partname)
        {
        case IPC_UPGRADE_PART_ENVAR: 
            CDEBUG(DBG_COLOR_YELLOW, "envar will upgrade");
            SET_BIT_UNINT(pBitmap, pUpgradePart->partname);
            break;
        case IPC_UPGRADE_PART_UBOOT:
            if (CompareVersion(pstKeyParam->BootVer, pUpgradePart->version) == 1)
            {
                CDEBUG(DBG_COLOR_YELLOW, "uboot will upgrade (Cur: %s, New: %s)", pstKeyParam->BootVer, pUpgradePart->version);
                SET_BIT_UNINT(pBitmap, pUpgradePart->partname);
            }
            break;
        case IPC_UPGRADE_PART_KERNEL:
            if (CompareVersion(pstKeyParam->KernelVer, pUpgradePart->version) == 1)
            {
                CDEBUG(DBG_COLOR_YELLOW, "kernel will upgrade (Cur: %s, New: %s)", pstKeyParam->KernelVer, pUpgradePart->version);
                SET_BIT_UNINT(pBitmap, pUpgradePart->partname);
            }
            break;
        case IPC_UPGRADE_PART_ROOTFS:
            if (CompareVersion(pstKeyParam->RootfsVer, pUpgradePart->version) == 1)
            {
                CDEBUG(DBG_COLOR_YELLOW, "rootfs will upgrade (Cur: %s, New: %s)", pstKeyParam->RootfsVer, pUpgradePart->version);
                SET_BIT_UNINT(pBitmap, pUpgradePart->partname);
            }
            break;
        case IPC_UPGRADE_PART_APP: 
            CDEBUG(DBG_COLOR_YELLOW, "app will upgrade (Cur: %s, New: %s)", pstKeyParam->AppVer, pUpgradePart->version);
            SET_BIT_UNINT(pBitmap, pUpgradePart->partname);
            break;
        case IPC_UPGRADE_PART_WWW: 
            CDEBUG(DBG_COLOR_YELLOW, "www will upgrade (Cur: %s, New: %s)", pstKeyParam->IEVer, pUpgradePart->version);
            SET_BIT_UNINT(pBitmap, pUpgradePart->partname);
            break;
        case IPC_UPGRADE_PART_SPL: 
            CDEBUG(DBG_COLOR_YELLOW, "spl will upgrade (New: %s)", pUpgradePart->version);
            SET_BIT_UNINT(pBitmap, pUpgradePart->partname);
            break;
        case IPC_UPGRADE_PART_DTB: 
            CDEBUG(DBG_COLOR_YELLOW, "dtb will upgrade (New: %s)", pUpgradePart->version);
            SET_BIT_UNINT(pBitmap, pUpgradePart->partname);
            break;
        case IPC_UPGRADE_PART_ATTACH: 
            if (strcmp(pstKeyParam->AttachVer, pUpgradePart->version))
            {
                CDEBUG(DBG_COLOR_YELLOW, "attach will upgrade (Cur: %s, New: %s)", pstKeyParam->AttachVer, pUpgradePart->version_ex);
                SET_BIT_UNINT(pBitmap, pUpgradePart->partname);
            }
            break;
        default:  
            CDEBUG(DBG_COLOR_RED, "%d is new part, need all part upgrade", pUpgradePart->partname);
            return -1;
        }
    }

    return 0;
}

RS_BOOL Upgrade::ConsolidateData(UpgradeConfigInfo *pUpgradeInfo)
{
    RS_S32 Upgrade_fd = -1;
    if (0 > (Upgrade_fd = open(UPGRADE_FILE_CONFIG, O_RDWR | O_CREAT)))
    {
        CDEBUG(DBG_COLOR_RED, "Open %s failed", UPGRADE_FILE_CONFIG);
        return RS_FALSE;
    }
    if (0 > write(Upgrade_fd, pUpgradeInfo, sizeof(UpgradeConfigInfo)))
    {
        CDEBUG(DBG_COLOR_RED, "write %s failed", UPGRADE_FILE_CONFIG);
        close(Upgrade_fd);
        return RS_FALSE;
    }
    close(Upgrade_fd);
    return RS_TRUE;
}

RS_VOID *Upgrade::GenerateCRCThread(RS_VOID *pPara)
{
    prctl(PR_SET_NAME, (unsigned long)"GenerateCRCThread", 0, 0, 0);

    GenerateCrcThreadInfo *pstGetCrcState = (GenerateCrcThreadInfo *)pPara;
    RS_U32 tsCrc = GenerateCrc(0, (char *)(pstGetCrcState->pVirtualAddress) + pstGetCrcState->upgradeAddr, pstGetCrcState->upgradeSize);
    pstGetCrcState->singleCrc = tsCrc;
    return NULL;
}
 void Upgrade::WriteUpgradeInfo(UpgradeConfigInfo *pUpgradeInfo, RS_S8 *pUpgradeDataPos, RS_U32 u32UpgradePartSize, RS_S32 s32UpgradeBit)
{
    static RS_S32 s32DataLen = 0;

     
    if (0 != u32UpgradePartSize && s32UpgradeBit != UPGRADE_PART_ENVAR)
    {
        pUpgradeInfo->pUpgradeaddr[s32UpgradeBit] = s32DataLen;
        pUpgradeInfo->pUpgradeSize[s32UpgradeBit] = u32UpgradePartSize;
        rs_memmove_s((RS_S8 *)m_pVirAddr + s32DataLen, u32UpgradePartSize, pUpgradeDataPos, u32UpgradePartSize);
        s32DataLen += u32UpgradePartSize;

        DEBUG("[%d] pUpgradeaddr = %d, pUpgradeSize = %d",
              s32UpgradeBit, pUpgradeInfo->pUpgradeaddr[s32UpgradeBit], pUpgradeInfo->pUpgradeSize[s32UpgradeBit]);
    }
}

 
/*           ：
                        1、           。
                        2、                       
                        3、        ，                  */
RS_BOOL Upgrade::ParseUpgradeData(RS_S8 *pUpgradeHeaderPos, RS_S8 *pUpgradeDataPos, RS_U32 u32UpgradeBitmap, RS_ULONG UpgradeFileSize, UpgradeConfigInfo *pUpgradeInfo)
{
    if (NULL == pUpgradeHeaderPos || UpgradeFileSize == 0)
    {
        CDEBUG(DBG_COLOR_RED, "pUpgradeHeaderPos is NULL or UpgradeFileSize = %lu", UpgradeFileSize);
        return RS_FALSE;
    }

    RS_S32 offsetSize = 0;

    static RS_BOOL bNeedBitmapFlag = RS_FALSE;
    if (RS_FALSE == u32UpgradeBitmap)
    {
        if (m_stFileName.empty())
            return RS_FALSE;

        bNeedBitmapFlag = RS_TRUE;
    }

     
    RSNewMode_UpgradeFileHeader_t *pUpgradeHeader = (RSNewMode_UpgradeFileHeader_t *)pUpgradeHeaderPos;
    NewMode_upgradefileheaderentry_t *pUpgradePart = NULL;                    
    RS_S8 *pTmp = pUpgradeHeaderPos + sizeof(RSNewMode_UpgradeFileHeader_t);  

#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9856X__) || defined(__PLATFORM_NT9853X__)
    bool bCheckUboot = false;
#endif

    for (RS_S32 i = 0; i < pUpgradeHeader->UpGradeHead.partnum; i++)
    {
        pUpgradePart = (NewMode_upgradefileheaderentry_t *)(pTmp + i * sizeof(NewMode_upgradefileheaderentry_t));

        if (bNeedBitmapFlag)
        {
            
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9856X__) || defined(__PLATFORM_NT9853X__)
            if (pUpgradePart->partname == IPC_UPGRADE_PART_UBOOT)
                bCheckUboot = true;

            if ((pUpgradePart->partname == IPC_UPGRADE_PART_LOADER) ||
                (pUpgradePart->partname == IPC_UPGRADE_PART_FDT) ||
                (pUpgradePart->partname == IPC_UPGRADE_PART_ATF) ||
                (pUpgradePart->partname == IPC_UPGRADE_PART_TEEOS))
            {
                
                if ((std::string::npos != m_stFileName.find("_W")) || (std::string::npos != m_stFileName.find("_F")))
                {
                    CDEBUG(DBG_COLOR_YELLOW, "All part will upgrade, include partname = %d", pUpgradePart->partname);
                    SET_BIT_UNINT(&u32UpgradeBitmap, pUpgradePart->partname);
                }
                else
                {
                    
                    if (bCheckUboot == false)
                    {
                        for (int j = 0; j < pUpgradeHeader->UpGradeHead.partnum; j++)
                        {
                            NewMode_upgradefileheaderentry_t *pstTmpPart = (NewMode_upgradefileheaderentry_t *)(pTmp + j * sizeof(NewMode_upgradefileheaderentry_t));
                            if (pstTmpPart->partname == IPC_UPGRADE_PART_UBOOT)
                            {
                                if (0 != GetBitmapForUpgrade(&u32UpgradeBitmap, pstTmpPart, m_stFileName))
                                    CDEBUG(DBG_COLOR_RED, "GetBitmapForUpgrade failed, partname = %d", pstTmpPart->partname);

                                break;
                            }
                        }
                    }

                    
                    if (CHK_BIT_UNINT(&u32UpgradeBitmap, IPC_UPGRADE_PART_UBOOT))
                    {
                        CDEBUG(DBG_COLOR_YELLOW, "partname = %d will upgrade because uboot will upgrade", pUpgradePart->partname);
                        SET_BIT_UNINT(&u32UpgradeBitmap, pUpgradePart->partname);
                    }
                }
            }
            else
#endif
            {
                
                if (0 != GetBitmapForUpgrade(&u32UpgradeBitmap, pUpgradePart, m_stFileName))
                {
                    CDEBUG(DBG_COLOR_RED, "GetBitmapForUpgrade failed, partname = %d", pUpgradePart->partname);
                    return RS_FALSE;
                }
            }
        }

        if (pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct &&
            (IPC_UPGRADE_PART_LOGO == pUpgradePart->partname) &&
            (pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome == RS_FALSE))
        {
            CIntfDomeManage::Instance()->TakeMcuUpgradeData(pUpgradeDataPos + offsetSize, pUpgradePart->bufLen);
        }

        
        if (CHK_BIT_UNINT(&u32UpgradeBitmap, pUpgradePart->partname))
        {
#if defined(_SDK_NT98525_)
            if (m_isCHIP98528 && (IPC_UPGRADE_PART_LOADER == pUpgradePart->partname ||
                                  IPC_UPGRADE_PART_FDT == pUpgradePart->partname))
            {
                WriteUpgradeInfo(pUpgradeInfo, pUpgradeDataPos + offsetSize, pUpgradePart->loaderLen - GCM_TOTAL_LEN, pUpgradePart->partname);
            }
            else
#endif
            {
                WriteUpgradeInfo(pUpgradeInfo, pUpgradeDataPos + offsetSize, pUpgradePart->bufLen, pUpgradePart->partname);
            }
        }

#if defined(_SDK_NT98525_)
        if (m_isCHIP98528 && (IPC_UPGRADE_PART_LOADER == pUpgradePart->partname ||
                              IPC_UPGRADE_PART_FDT == pUpgradePart->partname))
        {
            offsetSize += pUpgradePart->loaderLen - GCM_TOTAL_LEN;
        }
        else
#endif
        {
            offsetSize += pUpgradePart->bufLen;
        }
    }

    DEBUG("Start generate crc");

    
    for (int i = 0; i < IPC_UPGRADE_PART_NEWPART; i++)
    {
        if (pUpgradeInfo->pUpgradeSize[i] != 0)
        {
            m_GenerateCrcThreadInfo[i].pVirtualAddress = m_pVirAddr;
            m_GenerateCrcThreadInfo[i].upgradeAddr = pUpgradeInfo->pUpgradeaddr[i];
            m_GenerateCrcThreadInfo[i].upgradeSize = pUpgradeInfo->pUpgradeSize[i];
            m_GenerateCrcThreadInfo[i].num = (IPC_UPGRADE_PART_E)i;
            m_GenerateCrcThreadInfo[i].pthreadID = CreateNormalThread(GenerateCRCThread, &m_GenerateCrcThreadInfo[i]);
        }
    }
    for (int i = 0; i < IPC_UPGRADE_PART_NEWPART; i++)
    {
        if (m_GenerateCrcThreadInfo[i].pthreadID != -1)
        {
            WaitExitThread(m_GenerateCrcThreadInfo[i].pthreadID);
            m_GenerateCrcThreadInfo[i].pthreadID = -1;
            pUpgradeInfo->crc[i] = m_GenerateCrcThreadInfo[i].singleCrc;

            CDEBUG(DBG_COLOR_GREEN, "[%d] Generate ok, addr = 0x%x, size = 0x%x, crc = 0x%x",
                   m_GenerateCrcThreadInfo[i].num, m_GenerateCrcThreadInfo[i].upgradeAddr,
                   m_GenerateCrcThreadInfo[i].upgradeSize, m_GenerateCrcThreadInfo[i].singleCrc);
        }
    }

    DEBUG("Generate crc ok");

    pUpgradeInfo->phyAddr = (unsigned long long)m_pPhyAddr;
    pUpgradeInfo->phyAddrSize = m_u64ReqMemSize;

    return RS_TRUE;
}

#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
#include <sl/crypto/aes_256_gcm.h>
#define UG_REMAIN_SIZE 28
RS_S32 Upgrade::DecrypCompHeadData(RS_S8 **pUpgradeHeadData, RS_S8 *pUpgradeData, RS_BOOL bCheckHeadFlag)
{
    if (pUpgradeData == NULL || pUpgradeHeadData == NULL)
    {
        return -1;
    }

    std::string input = "LMP;!";
    RS_S8 *pHeadBuffer = pUpgradeData;
    RSNewMode_UpgradeFileHeader_t stUpgradeFileHeader;
    rs_memset_s(&stUpgradeFileHeader, sizeof(RSNewMode_UpgradeFileHeader_t), 0, sizeof(RSNewMode_UpgradeFileHeader_t));
    unsigned char* headSalt = (unsigned char*)pHeadBuffer;
    

    std::string headKey;
    headKey.resize(32);    
    

    int ret = PKCS5_PBKDF2_HMAC(input.c_str(), input.size(), headSalt,
                                 32, 100086, EVP_sha256(),
                                 32, reinterpret_cast<unsigned char*>(const_cast<char*>(headKey.c_str())));
    if(ret != 1)
    {
        DEBUG("PKCS5_PBKDF2_HMAC failed");
        return -1;
    }

    pHeadBuffer += 32; 
    int tmpsize = sl::crypto::aes_256_gcm::decrypt(headKey.data(), headKey.size(), (unsigned char *)pHeadBuffer, 
            sizeof(stUpgradeFileHeader.UpGradeHead) + UG_REMAIN_SIZE, (RS_U8 *)(&stUpgradeFileHeader.UpGradeHead),  sizeof(stUpgradeFileHeader.UpGradeHead),
            std::vector<hl::buffer_view>());
    printf("\e[30;42m $$ <%s>(%d)\e[0m: --TTTian--  tmpsize[%d] UpGradeHead size[%d] \r\n", __func__, __LINE__, tmpsize, sizeof(stUpgradeFileHeader.UpGradeHead));
    if(sizeof(stUpgradeFileHeader.UpGradeHead) != tmpsize)
    {
        DEBUG("sl::crypto::aes_256_gcm::decrypt failed");
        return -1;
    }

    pHeadBuffer += sizeof(stUpgradeFileHeader.UpGradeHead) + UG_REMAIN_SIZE;

     
    if(sizeof(stUpgradeFileHeader.UpgradeExtInfo) != sl::crypto::aes_256_gcm::decrypt(headKey.data(), headKey.size(), (unsigned char *)pHeadBuffer, 
            sizeof(stUpgradeFileHeader.UpgradeExtInfo) + UG_REMAIN_SIZE, (RS_U8 *)(&stUpgradeFileHeader.UpgradeExtInfo),  sizeof(stUpgradeFileHeader.UpgradeExtInfo),
            std::vector<hl::buffer_view>()))
    {
        DEBUG("sl::crypto::aes_256_gcm::decrypt failed");
        return -1;
    }

    pHeadBuffer += sizeof(stUpgradeFileHeader.UpgradeExtInfo) + UG_REMAIN_SIZE;
     
    if (stUpgradeFileHeader.UpGradeHead.partnum <= 0)
    {
        CDEBUG(DBG_COLOR_RED, "partnum = %d", stUpgradeFileHeader.UpGradeHead.partnum);
        return -1;
    }

     
    int s32UpgradeFileHeadEntrySize = sizeof(NewMode_upgradefileheaderentry_t) * stUpgradeFileHeader.UpGradeHead.partnum;
    NewMode_upgradefileheaderentry_t *pstUpgradeFileHeadEntry = (NewMode_upgradefileheaderentry_t *)malloc(s32UpgradeFileHeadEntrySize);
    rs_memset_s(pstUpgradeFileHeadEntry, s32UpgradeFileHeadEntrySize, 0, s32UpgradeFileHeadEntrySize);

    *pUpgradeHeadData = (RS_S8 *)malloc(sizeof(stUpgradeFileHeader) + s32UpgradeFileHeadEntrySize);
    if (NULL == *pUpgradeHeadData)
    {
        free(pstUpgradeFileHeadEntry);
        return -1;
    }
    rs_memset_s(*pUpgradeHeadData, sizeof(stUpgradeFileHeader) + s32UpgradeFileHeadEntrySize, 0, sizeof(stUpgradeFileHeader) + s32UpgradeFileHeadEntrySize);
    rs_memcpy_s(*pUpgradeHeadData, sizeof(stUpgradeFileHeader), &stUpgradeFileHeader, sizeof(stUpgradeFileHeader));
     
    if (bCheckHeadFlag == RS_FALSE)
    {
        for (RS_S32 i = 0; i < stUpgradeFileHeader.UpGradeHead.partnum; i++)
        {
             
            if(sizeof(NewMode_upgradefileheaderentry_t) != sl::crypto::aes_256_gcm::decrypt(headKey.data(), headKey.size(), (unsigned char *)pHeadBuffer, 
                    sizeof(NewMode_upgradefileheaderentry_t) + UG_REMAIN_SIZE, (RS_U8 *)(&pstUpgradeFileHeadEntry[i]),  sizeof(NewMode_upgradefileheaderentry_t),
                    std::vector<hl::buffer_view>()))
            {
                DEBUG("sl::crypto::aes_256_gcm::decrypt failed");
                return -1;
            }

            pHeadBuffer += sizeof(NewMode_upgradefileheaderentry_t) + UG_REMAIN_SIZE;

        }

         
        rs_memcpy_s(*pUpgradeHeadData + sizeof(stUpgradeFileHeader), s32UpgradeFileHeadEntrySize, pstUpgradeFileHeadEntry, s32UpgradeFileHeadEntrySize);
    }
    free(pstUpgradeFileHeadEntry);
     
    return pHeadBuffer - pUpgradeData;
}

/******************************************************************************
 
 
 
    pUpgradeHeadData：             ，             
 
    pUpgradeData：       。
*******************************************************************************/
#if defined(_SDK_NT98525_)
RS_BOOL Upgrade::DecrypCompData(RS_S8 **pUpgradeHeadData, RS_S8 *pUpgradeData)
{
    if (pUpgradeData == NULL || pUpgradeHeadData == NULL)
    {
        return RS_FALSE;
    }
    RS_U8 u8GcmTag[GCM_TAG_NUM][GCM_TAG_LEN] = {0};
    RS_U8 u8GcmKey[MAX_GCM_KEY_LEN] = {0};
    RS_U8 u8GcmIv[GCM_IV_LEN] = {0};
    RS_S32 s32BuffLen = 0, s32Readsize = 0, s32Offset = 0, s32Index = 0, s32PtrOffset = -1, UpgradePartOffset = 0;
    if (-1 == (s32PtrOffset = DecrypCompHeadData(pUpgradeHeadData, pUpgradeData)) || NULL == *pUpgradeHeadData)
    {
        return RS_FALSE;
    }
    RSNewMode_UpgradeFileHeader_t *pUpgradeFileHeader = (RSNewMode_UpgradeFileHeader_t *)*pUpgradeHeadData;
    NewMode_upgradefileheaderentry_t *pUpgradeFileHeadEntry = NULL;
    RS_S8 *pTmp = *pUpgradeHeadData + sizeof(RSNewMode_UpgradeFileHeader_t);  
    RS_U8 *pUpgradeCipherData = (RS_U8 *)malloc(AES_GCM_BLOCK_SIZE);
    if (pUpgradeCipherData == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "new pUpgradeCipherData failed ...");
        return RS_FALSE;
    }
     
    RS_S8 *pUpgradePartData = pUpgradeData + RSA_CIPHER_LEN + s32PtrOffset;
    for (RS_S32 i = 0; i < pUpgradeFileHeader->UpGradeHead.partnum; i++)
    {
        s32Offset = 0;
        pUpgradeFileHeadEntry = (NewMode_upgradefileheaderentry_t *)(pTmp + i * sizeof(NewMode_upgradefileheaderentry_t));
        rs_memset_s(pUpgradeCipherData, AES_GCM_BLOCK_SIZE, 0, AES_GCM_BLOCK_SIZE);
         
        rs_memset_s(u8GcmTag, GCM_TOTAL_LEN, 0, GCM_TOTAL_LEN);

        if (IPC_UPGRADE_PART_LOADER == pUpgradeFileHeadEntry->partname && m_isCHIP98528)
        {
            if (0 == pUpgradeFileHeadEntry->loaderLen)
            {
                CDEBUG(DBG_COLOR_RED, "no 98528 loader!!!");
                free(pUpgradeCipherData);
                return RS_FALSE;
            }
            NewMode_upgradefileheaderentry_t *p525_LoaderFileHeadEntry = (NewMode_upgradefileheaderentry_t *)(pTmp + (i + 1) * sizeof(NewMode_upgradefileheaderentry_t));
            s32BuffLen = pUpgradeFileHeadEntry->loaderLen - GCM_TOTAL_LEN;
            s32Offset += pUpgradeFileHeadEntry->bufLen;
            s32Offset += p525_LoaderFileHeadEntry->bufLen;
        }
        else if (IPC_UPGRADE_PART_FDT == pUpgradeFileHeadEntry->partname && m_isCHIP98528)
        {
            if (0 == pUpgradeFileHeadEntry->loaderLen)
            {
                CDEBUG(DBG_COLOR_RED, "no 98528 fdt!!!");
                free(pUpgradeCipherData);
                return RS_FALSE;
            }
            NewMode_upgradefileheaderentry_t *p525_FdtFileHeadEntry = (NewMode_upgradefileheaderentry_t *)(pTmp + (i - 1) * sizeof(NewMode_upgradefileheaderentry_t));
            s32BuffLen = pUpgradeFileHeadEntry->loaderLen - GCM_TOTAL_LEN;
            s32Offset += pUpgradeFileHeadEntry->bufLen;
            s32Offset += p525_FdtFileHeadEntry->loaderLen;
        }
        else
        {
            s32BuffLen = pUpgradeFileHeadEntry->bufLen - GCM_TOTAL_LEN;
        }
        rs_memcpy_s(u8GcmTag, GCM_TOTAL_LEN, pUpgradePartData + s32Offset, GCM_TOTAL_LEN);
        s32Offset += GCM_TOTAL_LEN;
        UpgradePartOffset = s32Offset;

        for (s32Index = 1; s32Index <= u8GcmTag[0][0]; s32Index++)
        {
            s32Readsize = (s32BuffLen < AES_GCM_BLOCK_SIZE) ? s32BuffLen : AES_GCM_BLOCK_SIZE;
            rs_memcpy_s(pUpgradeCipherData, AES_GCM_BLOCK_SIZE, pUpgradePartData + s32Offset, s32Readsize);
             
            if (1 != CCipherManange::Instance()->RsCipherDecrypt(RsAES_GCM_CT, pUpgradeCipherData, (RS_U8 *)(pUpgradePartData + s32Offset), s32Readsize, u8GcmTag[s32Index], u8GcmKey, u8GcmIv, (s32Index == 1) ? pUpgradeFileHeader->UpGradeHead.saltkey : NULL, NULL, 0))
            {
                CDEBUG(DBG_COLOR_RED, "RsCipherDecrypt error ...");
                free(pUpgradeCipherData);
                return RS_FALSE;
            }
            s32BuffLen -= s32Readsize;
            s32Offset += s32Readsize;
            if (s32BuffLen <= 0)
                break;
        }
        if (s32Index != u8GcmTag[0][0])
        {
            CDEBUG(DBG_COLOR_RED, "Read s32Readsize error<%d> ...", s32Readsize);
            free(pUpgradeCipherData);
            return RS_FALSE;
        }
         
        if (m_isCHIP98528 && (IPC_UPGRADE_PART_LOADER == pUpgradeFileHeadEntry->partname ||
                              IPC_UPGRADE_PART_FDT == pUpgradeFileHeadEntry->partname))
        {
            rs_memmove_s(pUpgradeData, pUpgradeFileHeadEntry->loaderLen - GCM_TOTAL_LEN, pUpgradePartData + UpgradePartOffset, pUpgradeFileHeadEntry->loaderLen - GCM_TOTAL_LEN);
            // pUpgradeFileHeadEntry->loaderLen -= GCM_TOTAL_LEN;
            pUpgradePartData += pUpgradeFileHeadEntry->bufLen;
            pUpgradeData += pUpgradeFileHeadEntry->loaderLen - GCM_TOTAL_LEN;
        }
        else
        {
            rs_memmove_s(pUpgradeData, pUpgradeFileHeadEntry->bufLen - GCM_TOTAL_LEN, pUpgradePartData + UpgradePartOffset, pUpgradeFileHeadEntry->bufLen - GCM_TOTAL_LEN);
             
            pUpgradePartData += pUpgradeFileHeadEntry->bufLen;
            pUpgradeFileHeadEntry->bufLen -= GCM_TOTAL_LEN;
            pUpgradeData += pUpgradeFileHeadEntry->bufLen;
        }
    }
    return RS_TRUE;
}
#else
RS_BOOL Upgrade::DecrypCompData(RS_S8 **pUpgradeHeadData, RS_S8 *pUpgradeData)
{
    if (pUpgradeData == NULL || pUpgradeHeadData == NULL)
    {
        return RS_FALSE;
    }
    RS_U8 u8GcmTag[GCM_TAG_NUM][GCM_TAG_LEN] = {0};
    RS_U8 u8GcmKey[MAX_GCM_KEY_LEN] = {0};
    RS_U8 u8GcmIv[GCM_IV_LEN] = {0};
    RS_S32 s32BuffLen = 0, s32Readsize = 0, s32Offset = 0, s32Index = 0, s32PtrOffset = -1;
    if (-1 == (s32PtrOffset = DecrypCompHeadData(pUpgradeHeadData, pUpgradeData)) || NULL == *pUpgradeHeadData)
    {
        return RS_FALSE;
    }
    RSNewMode_UpgradeFileHeader_t *pUpgradeFileHeader = (RSNewMode_UpgradeFileHeader_t *)*pUpgradeHeadData;
    NewMode_upgradefileheaderentry_t *pUpgradeFileHeadEntry = NULL;
    RS_S8 *pTmp = *pUpgradeHeadData + sizeof(RSNewMode_UpgradeFileHeader_t);  
    RS_U8 *pUpgradeCipherData = (RS_U8 *)malloc(AES_GCM_BLOCK_SIZE);
    if (pUpgradeCipherData == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "new pUpgradeCipherData failed ...");
        return RS_FALSE;
    }
     
    RS_S8 *pUpgradePartData = pUpgradeData + s32PtrOffset;
    for (RS_S32 i = 0; i < pUpgradeFileHeader->UpGradeHead.partnum; i++)
    {
        pUpgradeFileHeadEntry = (NewMode_upgradefileheaderentry_t *)(pTmp + i * sizeof(NewMode_upgradefileheaderentry_t));
        rs_memset_s(pUpgradeCipherData, AES_GCM_BLOCK_SIZE, 0, AES_GCM_BLOCK_SIZE);
         
        rs_memset_s(u8GcmTag, GCM_TOTAL_LEN, 0, GCM_TOTAL_LEN);
        rs_memcpy_s(u8GcmTag, GCM_TOTAL_LEN, pUpgradePartData, GCM_TOTAL_LEN);
        s32BuffLen = pUpgradeFileHeadEntry->bufLen - GCM_TOTAL_LEN;
        s32Offset = GCM_TOTAL_LEN;
        for (s32Index = 1; s32Index <= u8GcmTag[0][0]; s32Index++)
        {
            s32Readsize = (s32BuffLen < AES_GCM_BLOCK_SIZE) ? s32BuffLen : AES_GCM_BLOCK_SIZE;
            rs_memcpy_s(pUpgradeCipherData, AES_GCM_BLOCK_SIZE, pUpgradePartData + s32Offset, s32Readsize);
             
            if (1 != CCipherManange::Instance()->RsCipherDecrypt(RsAES_GCM_CT, pUpgradeCipherData, (RS_U8 *)(pUpgradePartData + s32Offset), s32Readsize, u8GcmTag[s32Index], u8GcmKey, u8GcmIv, (s32Index == 1) ? pUpgradeFileHeader->UpGradeHead.saltkey : NULL, NULL, 0))
            {
                CDEBUG(DBG_COLOR_RED, "RsCipherDecrypt error ...");
                free(pUpgradeCipherData);
                return RS_FALSE;
            }
            s32BuffLen -= s32Readsize;
            s32Offset += s32Readsize;
            if (s32BuffLen <= 0)
                break;
        }
        if (s32Index != u8GcmTag[0][0])
        {
            CDEBUG(DBG_COLOR_RED, "Read s32Readsize error<%d> ...", s32Readsize);
            free(pUpgradeCipherData);
            return RS_FALSE;
        }
         
        rs_memmove_s(pUpgradeData, pUpgradeFileHeadEntry->bufLen - GCM_TOTAL_LEN, pUpgradePartData + GCM_TOTAL_LEN, pUpgradeFileHeadEntry->bufLen - GCM_TOTAL_LEN);
         
        pUpgradePartData += pUpgradeFileHeadEntry->bufLen;
        pUpgradeFileHeadEntry->bufLen -= GCM_TOTAL_LEN;
        pUpgradeData += pUpgradeFileHeadEntry->bufLen;
    }
    return RS_TRUE;
}
#endif
#endif

/******************************************************************************
 
 
 
    pUpgradeHeadData：             。
    pUpgradeData：     。
    ulUpgadeSize：     。
*******************************************************************************/
RS_BOOL Upgrade::ParseData(RS_S8 **pUpgradeHeadData, RS_S8 *pUpgradeData, RS_U32 &u32UpgadeSize)
{
     
    if (pUpgradeData == NULL || pUpgradeHeadData == NULL || u32UpgadeSize == 0)
    {
        CDEBUG(DBG_COLOR_RED, "Invalid Parameter\n");
        UpgradeLog(IPC_UPGRADE_INVALID_PARAMETER);
        #endif
        return RS_FALSE;
    }
    
    IMPACT_UpgradeSignInfo_t *pstSignInfo = (IMPACT_UpgradeSignInfo_t *)(pUpgradeData + (u32UpgadeSize - sizeof(IMPACT_UpgradeSignInfo_t)));
    if (!CCipherManange::Instance()->SignVerify((unsigned char *)pUpgradeData, (unsigned char *)pstSignInfo->sign,
                                                (u32UpgadeSize - sizeof(IMPACT_UpgradeSignInfo_t))))
    {
        CDEBUG(DBG_COLOR_RED, "SignVerify failed");
        UpgradeLog(IPC_UPGRADE_Parse_Head_Error);
        ALARM_INFO_S stAlarmInfo;
        rs_memset_s(&stAlarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
        stAlarmInfo.AlarmType = SIGN_INFO_ALARM_E;
        newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
        #if !defined(__PLATFORM_MTK_SSC339G__) && !defined(__PLATFORM_NT9852X__) && !defined(__PLATFORM_MTK_SSC379G__) && !defined(__PLATFORM_MTK_SSC369G__)
            sleep(2);
            Cmder::system("reboot -f");
        #else
            Cmder::system("reboot");
        #endif
        return RS_FALSE;
    }
    #endif
    RS_BOOL bEncrypComp = RS_FALSE;                                                                
    RSNewMode_UpgradeFileHeader_t *pUpgradeHeader = (RSNewMode_UpgradeFileHeader_t *)pUpgradeData;  
                                                                                                   /*           ：1、         ，                
                                                                                                                           2、              ，       */

    DEBUG("pUpgradeHeader->UpGradeHead.upgradeTag = %x\n", pUpgradeHeader->UpGradeHead.upgradeTag);
    if (pUpgradeHeader->UpGradeHead.upgradeTag != ProductCategoryManage::Instance()->GetUpgradeTag() && pUpgradeHeader->UpGradeHead.privateTag != 'A')  
    {
        bEncrypComp = RS_TRUE;
    }

     
    if (bEncrypComp == RS_TRUE)
    {
#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
        if (RS_FALSE == DecrypCompData(pUpgradeHeadData, pUpgradeData))
        {
            UpgradeLog(IPC_UPGRADE_INVALID_PARAMETER);
            return RS_FALSE;
        }
#else
        UpgradeLog(IPC_UPGRADE_INVALID_PARAMETER);
        return RS_FALSE;
#endif
    }
    else
    {
         
        RS_U32 u32UpgradeHeadSize = sizeof(RSNewMode_UpgradeFileHeader_t) + pUpgradeHeader->UpGradeHead.partnum * sizeof(NewMode_upgradefileheaderentry_t);
        *pUpgradeHeadData = (RS_S8 *)malloc(u32UpgradeHeadSize);
        if (*pUpgradeHeadData == NULL)
        {
            UpgradeLog(IPC_UPGRADE_INVALID_PARAMETER);
            return RS_FALSE;
        }
        rs_memset_s(*pUpgradeHeadData, u32UpgradeHeadSize, 0, u32UpgradeHeadSize);
        rs_memcpy_s(*pUpgradeHeadData, u32UpgradeHeadSize, pUpgradeData, u32UpgradeHeadSize);
        rs_memmove_s(pUpgradeData, u32UpgadeSize - u32UpgradeHeadSize, pUpgradeData + u32UpgradeHeadSize, u32UpgadeSize - u32UpgradeHeadSize);
        rs_memset_s(pUpgradeData + u32UpgadeSize - u32UpgradeHeadSize, u32UpgradeHeadSize, 0, u32UpgradeHeadSize);
        u32UpgadeSize -= u32UpgradeHeadSize;
    }
    return RS_TRUE;
}

/******************************************************************************
 
 
*******************************************************************************/
RS_VOID Upgrade::UpgradeLog(IPC_UPGRADE_STATE_E state)
{
    if (pIpcJParmManage().getFuncSwitch()->LogEnable)
    {
        IpcLog_t log{};
        log.MainType = LOG_SYSTEM;
        log.SubType = SYS_UPGRADE;
        log.Operation = SYSTEM_UPGRADE;
        log.LogInfo.Upgradelog.UpgradeState = state;
        Log::Instance()->WriteLog(log);
    }
}

/******************************************************************************
 
 
*******************************************************************************/
RS_VOID Upgrade::FailedReboot()
{
    CDEBUG(DBG_COLOR_RED, "Upgrade failed and will restart soon\n");
    mSleep(5 * 1000);
    MainThread::Instance()->RebootSystem();
}

/******************************************************************************
 
 
*******************************************************************************/
RS_VOID Upgrade::UpgradeReboot()
{
    
    ALARM_INFO_S stAlarmInfo;
    rs_memset_s(&stAlarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
    stAlarmInfo.AlarmType = DEVSTATUS_REPORT_E;
    stAlarmInfo.RebootResCode = REBOOT_CODE_UPGRADE;
    newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);

#if defined(_SDK_SC335X_16M_)
    Cmder::system("cp ./app.sh /tmp/upgrade/ -rf && cp /plugs/335_file/app /tmp/upgrade/ -rf ");
    Cmder::system("chmod 777 /tmp/upgrade/app");
#else
    Cmder::system("cp /mnt/app.sh /tmp/upgrade/ -rf && cp /mnt/app /tmp/upgrade/ -rf ");
#endif
    Cmder::system("killall -9 apiBlockDetect_dog.sh;killall -9 blockDetect");
#ifdef _SUPPORT_IMAGES_DOUBLE_BACKUP_
    Cmder::system("sh /tmp/upgrade/app.sh true &");
#else
    Cmder::system("sh /tmp/upgrade/app.sh &");
#endif
    Cmder::system("killall app_dog.sh");
    sleep(1);
    Cmder::system("cd /mnt/ && killall -9 device-app");
}

/******************************************************************************
 
 
 
    pUpgradeData:          ，       。
    ulUpgradeBitmap:        ，               。
*******************************************************************************/
RS_VOID Upgrade::RemoteUpgrade_onvif(RS_U32 u32UpgadeSize, const RS_S8 *pUpgadeName, RS_S8 *pUpgradeData)
{
    if (pUpgadeName == NULL && !m_stFileName.empty())
    {
        CDEBUG(DBG_COLOR_RED, "pUpgadeName is NULL or m_stFileName is not empty");
        UpgradeLog(IPC_UPGRADE_ONVIF_PARAMETER_ERROR);
        FailedReboot();
        return;
    }

    DEBUG("pUpgadeName = %s, u32UpgadeSize = %u", pUpgadeName, u32UpgadeSize);

    m_stFileName = pUpgadeName;
    RS_S8 *pUpgradeHeader = NULL;

     
    if (RS_FALSE == ParseData(&pUpgradeHeader, pUpgradeData, u32UpgadeSize))
    {
         
        std::string resBody = "{\"version\":\"1.0\",\"result\":\"invalid firmware file\"}";
        web::http_upgrade::instance().sendResponse_415(resBody, false); 

        CDEBUG(DBG_COLOR_RED, "ParseData is False");
#if !defined(__PLATFORM_MTK_SSC339G__) && !defined(__PLATFORM_NT9852X__) && !defined(__PLATFORM_MTK_SSC379G__) && !defined(__PLATFORM_MTK_SSC369G__)
        sleep(1);
        Cmder::system("reboot -f");
#else
        Cmder::system("reboot");
#endif
        return;
    }

     
    RemoteUpgrade(pUpgradeHeader, pUpgradeData, 0, u32UpgadeSize);
}

RS_VOID Upgrade::RemoteUpgrade(RS_S8 *pUpgradeData, RS_ULONG ulUpgradeBitmap, RS_U32 u32UpgadeSize)
{
    RS_S8 *pUpgradeHeader = NULL;
     
    if (RS_FALSE == ParseData(&pUpgradeHeader, pUpgradeData, u32UpgadeSize))
    {
         
        CDEBUG(DBG_COLOR_RED, "ParseData is False");
        FailedReboot();
        return;
    }
     
    RemoteUpgrade(pUpgradeHeader, pUpgradeData, ulUpgradeBitmap, u32UpgadeSize);
}

/******************************************************************************
 
 
 
    u32UpgadeSize:        。
    pUpgadeName:      。
    pUpgradeData:          ，       。
*******************************************************************************/
RS_VOID Upgrade::RemoteUpgrade(RS_U32 u32UpgadeSize, const RS_S8 *pUpgadeName, RS_S8 *pUpgradeData)
{
    if (pUpgadeName == NULL && !m_stFileName.empty())
    {
        CDEBUG(DBG_COLOR_RED, "pUpgadeName is NULL or m_stFileName is not empty");
        UpgradeLog(IPC_UPGRADE_INVALID_PARAMETER);
        FailedReboot();
        return;
    }

    DEBUG("pUpgadeName = %s, u32UpgadeSize = %u", pUpgadeName, u32UpgadeSize);

    m_stFileName = pUpgadeName;
    RS_S8 *pUpgradeHeader = NULL;

     
    if (RS_FALSE == ParseData(&pUpgradeHeader, pUpgradeData, u32UpgadeSize))
    {
         
        CDEBUG(DBG_COLOR_RED, "ParseData is False");
        FailedReboot();
        return;
    }

     
    RemoteUpgrade(pUpgradeHeader, pUpgradeData, 0, u32UpgadeSize);
}

/******************************************************************************
 
 
 
    pUpgradeHeaderPoswe:           。
    pUpgradeData:          ，          ，       UpgradeBitmap
 
    ulUpgradeBitmap:        ，               。
    ulUpgradeSize:        ，               
*******************************************************************************/
RS_VOID Upgrade::RemoteUpgrade(RS_S8 *pUpgradeHeader, RS_S8 *pUpgradeData, RS_ULONG ulUpgradeBitmap, RS_ULONG ulUpgradeSize)
{
     
    if (NULL == pUpgradeHeader || NULL == pUpgradeData || ulUpgradeSize <= 0)
    {
        CDEBUG(DBG_COLOR_RED, "Invalid Parameter");
        UpgradeLog(IPC_UPGRADE_INVALID_PARAMETER);
        FailedReboot();
        return;
    }

    UpgradeConfigInfo pUpgradeInfo = {0};
     
    if (RS_FALSE == ParseUpgradeData(pUpgradeHeader, pUpgradeData, ulUpgradeBitmap, ulUpgradeSize, &pUpgradeInfo))
    {
         
        CDEBUG(DBG_COLOR_RED, "Failed To Parse Data !");
        UpgradeLog(IPC_UPGRADE_Parse_Head_Error);
        FailedReboot();
        return;
    }

     
    ConsolidateData(&pUpgradeInfo);
    UpgradeLog(IPC_UPGRADE_OK);

    std::string resBody = "{\"version\":\"1.0\",\"result\":\"Upgrade Success\"}";
    web::http_upgrade::instance().sendResponse(resBody, true);

    if (pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
    {
        if (pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome == RS_FALSE)
        {
            CIntfDomeManage::Instance()->CtrUpgradeMcu(); 
            sleep(15);
            CDEBUG(DBG_COLOR_RED, "\n\n********************Muc Upgrade end***************************\n");
        }
    }

     
    UpgradeReboot();
    return;
}

#ifdef _SUPPORT_COMPONENT_UPGRADE_
bool Upgrade::UpgradeComponentHeadCheck(RS_U8 *pHeadBuf, unsigned char *saltKey)
{
    if (pHeadBuf == NULL || saltKey == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "HeadBuf or SaltKey null ...");
        return false;
    }

    modeUpgradefileheader_t stUpgradeFileHeader{};
    modeUpgradefileheader_t *pUpgradeHeader = NULL;
    pUpgradeHeader = (modeUpgradefileheader_t *)(pHeadBuf);
     
    if (-1 == CCipherManange::Instance()->RsCipherDecrypt(RsRSA_PUB_CT, (RS_U8 *)pUpgradeHeader, (RS_U8 *)(&stUpgradeFileHeader), RSA_CIPHER_LEN))
    {
        CDEBUG(DBG_COLOR_RED, "RsCipherDecrypt UpGradeHead failed ...");
        return false;
    }

    if (stUpgradeFileHeader.upgradeTag != ProductCategoryManage::Instance()->GetUpgradeTag())
    {
        CDEBUG(DBG_COLOR_RED, "Upgrade Tag error ...");
        return false;
    }

    if (stUpgradeFileHeader.fileSize == 0)
    {
        CDEBUG(DBG_COLOR_RED, "Upgrade File Size error ...");
        return false;
    }

    if (ProductType::Instance()->GetProductTypeInfo()->chipType != stUpgradeFileHeader.ChipType)
    {
        CDEBUG(DBG_COLOR_RED, "Chip Type is Different ...");
        return false;
    }

    if (0 != memcmp(saltKey, stUpgradeFileHeader.saltkey, sizeof(stUpgradeFileHeader.saltkey)))
    {
        CDEBUG(DBG_COLOR_RED, "Saltkey error ...");
        return false;
    }
    return true;
}

RS_BOOL Upgrade::ParseComponentData(RS_S8 *pUpgradeData, RS_U32 &u32UpgadeSize, unsigned char *saltKey, UpgradeConfigInfo *pUpgradeInfo)
{
     
    if (pUpgradeData == NULL || u32UpgadeSize == 0)
    {
        CDEBUG(DBG_COLOR_RED, "Invalid Parameter");
        return RS_FALSE;
    }
    RS_S32 comptoffset = 0, s32Offset = 0, s32Index = 0, s32BuffLen = 0, s32Readsize = 0, s32dataOffset = 0;
    modeUpgradefileheader_t *pUpgradeHeader = NULL;
    RS_S8 **pUpgradeHeadData = NULL;
    RS_S8 *pUpgradePartData = NULL;
    RS_U8 u8GcmKey[MAX_GCM_KEY_LEN] = {0};
    RS_U8 u8GcmIv[GCM_IV_LEN] = {0};
    RS_U8 u8GcmTag[GCM_TAG_NUM][GCM_TAG_LEN] = {0};
    RS_U8 *pUpgradeCipherData = (RS_U8 *)malloc(AES_GCM_BLOCK_SIZE);
    if (pUpgradeCipherData == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "new pUpgradeCipherData failed ...");
        return RS_FALSE;
    }

    modeUpgradefileheader_t stUpgradeFileHeader{};
    RS_BOOL bEncrypComp = RS_FALSE; 
     
    while (comptoffset < u32UpgadeSize)
    {
        DEBUG("u32UpgadeSize:%d, comptoffset:%u", u32UpgadeSize, comptoffset);

        bEncrypComp = RS_FALSE;
        pUpgradeHeader = (modeUpgradefileheader_t *)(pUpgradeData + comptoffset);  

        DEBUG("pUpgradeHeader->upgradeTag = %x\n", pUpgradeHeader->upgradeTag);
        if (pUpgradeHeader->upgradeTag != ProductCategoryManage::Instance()->GetUpgradeTag())  
        {
            bEncrypComp = RS_TRUE;
        }

         
        if (bEncrypComp == RS_TRUE)
        {
#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
            
            rs_memset_s(&stUpgradeFileHeader, sizeof(modeUpgradefileheader_t), 0, sizeof(modeUpgradefileheader_t));

             
            if (-1 == CCipherManange::Instance()->RsCipherDecrypt(RsRSA_PUB_CT, (RS_U8 *)pUpgradeHeader, (RS_U8 *)(&stUpgradeFileHeader), RSA_CIPHER_LEN))
            {
                CDEBUG(DBG_COLOR_RED, "RsCipherDecrypt UpGradeHead failed ...");
                free(pUpgradeCipherData);
                return RS_FALSE;
            }

            if (stUpgradeFileHeader.upgradeTag != ProductCategoryManage::Instance()->GetUpgradeTag() || stUpgradeFileHeader.fileSize == 0 ||
                ProductType::Instance()->GetProductTypeInfo()->chipType != stUpgradeFileHeader.ChipType ||
                0 != memcmp(saltKey, stUpgradeFileHeader.saltkey, sizeof(stUpgradeFileHeader.saltkey)))
            {
                free(pUpgradeCipherData);
                return RS_FALSE;
            }

            comptoffset += RSA_CIPHER_LEN;
             
            pUpgradePartData = pUpgradeData + comptoffset;
            rs_memset_s(pUpgradeCipherData, AES_GCM_BLOCK_SIZE, 0, AES_GCM_BLOCK_SIZE);
             
            rs_memset_s(u8GcmTag, GCM_TOTAL_LEN, 0, GCM_TOTAL_LEN);
            rs_memcpy_s(u8GcmTag, GCM_TOTAL_LEN, pUpgradePartData, GCM_TOTAL_LEN);
            s32BuffLen = stUpgradeFileHeader.fileSize - GCM_TOTAL_LEN;
            s32Offset = GCM_TOTAL_LEN;
            for (s32Index = 1; s32Index <= u8GcmTag[0][0]; s32Index++)
            {
                s32Readsize = (s32BuffLen < AES_GCM_BLOCK_SIZE) ? s32BuffLen : AES_GCM_BLOCK_SIZE;
                rs_memcpy_s(pUpgradeCipherData, AES_GCM_BLOCK_SIZE, pUpgradePartData + s32Offset, s32Readsize);
                 
                if (1 != CCipherManange::Instance()->RsCipherDecrypt(RsAES_GCM_CT, pUpgradeCipherData, (RS_U8 *)(pUpgradePartData + s32Offset), s32Readsize, u8GcmTag[s32Index], u8GcmKey, u8GcmIv, (s32Index == 1) ? stUpgradeFileHeader.saltkey : NULL, NULL, 0))
                {
                    CDEBUG(DBG_COLOR_RED, "RsCipherDecrypt error ...");
                    free(pUpgradeCipherData);
                    return RS_FALSE;
                }
                s32BuffLen -= s32Readsize;
                s32Offset += s32Readsize;
                if (s32BuffLen <= 0)
                    break;
            }
            if (s32Index != u8GcmTag[0][0])
            {
                CDEBUG(DBG_COLOR_RED, "Read s32Readsize error<%d> ...", s32Readsize);
                free(pUpgradeCipherData);
                return RS_FALSE;
            }
             
            DEBUG("fileName:%s, s32dataOffset:%d", stUpgradeFileHeader.fileName, s32dataOffset);
            // rs_memmove_s(pUpgradeData + s32dataOffset, stUpgradeFileHeader.fileSize - GCM_TOTAL_LEN, pUpgradePartData + GCM_TOTAL_LEN, stUpgradeFileHeader.fileSize - GCM_TOTAL_LEN);
            rs_memmove_s((RS_S8 *)m_pVirAddr + s32dataOffset, stUpgradeFileHeader.fileSize - GCM_TOTAL_LEN, pUpgradePartData + GCM_TOTAL_LEN, stUpgradeFileHeader.fileSize - GCM_TOTAL_LEN);

             
            comptoffset += stUpgradeFileHeader.fileSize;
            stUpgradeFileHeader.fileSize -= GCM_TOTAL_LEN;

            if (strstr((const char *)stUpgradeFileHeader.fileName, "uboot") != NULL)
            {
                pUpgradeInfo->pUpgradeaddr[IPC_UPGRADE_PART_UBOOT] = s32dataOffset;
                pUpgradeInfo->pUpgradeSize[IPC_UPGRADE_PART_UBOOT] = stUpgradeFileHeader.fileSize;
            }
            else if (strstr((const char *)stUpgradeFileHeader.fileName, "kernel") != NULL)
            {
                pUpgradeInfo->pUpgradeaddr[IPC_UPGRADE_PART_KERNEL] = s32dataOffset;
                pUpgradeInfo->pUpgradeSize[IPC_UPGRADE_PART_KERNEL] = stUpgradeFileHeader.fileSize;
            }
            else if (strstr((const char *)stUpgradeFileHeader.fileName, "rootfs") != NULL)
            {
                pUpgradeInfo->pUpgradeaddr[IPC_UPGRADE_PART_ROOTFS] = s32dataOffset;
                pUpgradeInfo->pUpgradeSize[IPC_UPGRADE_PART_ROOTFS] = stUpgradeFileHeader.fileSize;
            }
            else if (strstr((const char *)stUpgradeFileHeader.fileName, "app") != NULL)
            {
                pUpgradeInfo->pUpgradeaddr[IPC_UPGRADE_PART_APP] = s32dataOffset;
                pUpgradeInfo->pUpgradeSize[IPC_UPGRADE_PART_APP] = stUpgradeFileHeader.fileSize;
            }
            else if (strstr((const char *)stUpgradeFileHeader.fileName, "www") != NULL)
            {
                pUpgradeInfo->pUpgradeaddr[IPC_UPGRADE_PART_WWW] = s32dataOffset;
                pUpgradeInfo->pUpgradeSize[IPC_UPGRADE_PART_WWW] = stUpgradeFileHeader.fileSize;
            }
            else if (strstr((const char *)stUpgradeFileHeader.fileName, "fdt") != NULL)
            {
                pUpgradeInfo->pUpgradeaddr[IPC_UPGRADE_PART_FDT] = s32dataOffset;
                pUpgradeInfo->pUpgradeSize[IPC_UPGRADE_PART_FDT] = stUpgradeFileHeader.fileSize;
            }
            else if (strstr((const char *)stUpgradeFileHeader.fileName, "loader") != NULL)
            {
                pUpgradeInfo->pUpgradeaddr[IPC_UPGRADE_PART_LOADER] = s32dataOffset;
                pUpgradeInfo->pUpgradeSize[IPC_UPGRADE_PART_LOADER] = stUpgradeFileHeader.fileSize;
            }
            else if (strstr((const char *)stUpgradeFileHeader.fileName, "atf") != NULL)
            {
                pUpgradeInfo->pUpgradeaddr[IPC_UPGRADE_PART_ATF] = s32dataOffset;
                pUpgradeInfo->pUpgradeSize[IPC_UPGRADE_PART_ATF] = stUpgradeFileHeader.fileSize;
            }
            else if (strstr((const char *)stUpgradeFileHeader.fileName, "teeos") != NULL)
            {
                pUpgradeInfo->pUpgradeaddr[IPC_UPGRADE_PART_TEEOS] = s32dataOffset;
                pUpgradeInfo->pUpgradeSize[IPC_UPGRADE_PART_TEEOS] = stUpgradeFileHeader.fileSize;
            }

            s32dataOffset += stUpgradeFileHeader.fileSize; 
            DEBUG("end comptoffset:%d, stUpgradeFileHeader.fileName:%s", comptoffset, stUpgradeFileHeader.fileName);
#else
            free(pUpgradeCipherData);
            return RS_FALSE;
#endif
        }
        else
        {
            free(pUpgradeCipherData);
            return RS_FALSE;
        }
    }

    free(pUpgradeCipherData);
    return RS_TRUE;
}

 
RS_VOID Upgrade::RemoteComponentUpgrade(RS_S8 *pUpgradeData, RS_U32 u32pgradeSize, unsigned char *saltKey)
{
     
    if (NULL == pUpgradeData || u32pgradeSize <= 0 || NULL == saltKey)
    {
        CDEBUG(DBG_COLOR_RED, "Invalid Parameter");
        UpgradeLog(IPC_UPGRADE_INVALID_PARAMETER);
        FailedReboot();
        return;
    }

    UpgradeConfigInfo pUpgradeInfo{};
    if (RS_TRUE != ParseComponentData(pUpgradeData, u32pgradeSize, saltKey, &pUpgradeInfo))
    {
        CDEBUG(DBG_COLOR_RED, "ParseComponentData failed");
        UpgradeLog(IPC_UPGRADE_Parse_Head_Error);
        FailedReboot();
        return;
    }

    DEBUG("==== GenerateCRC ====");
    for (int i = 0; i < IPC_UPGRADE_PART_NEWPART; i++)
    {
        if (pUpgradeInfo.pUpgradeSize[i] != 0)
        {
            m_GenerateCrcThreadInfo[i].pVirtualAddress = m_pVirAddr;
            m_GenerateCrcThreadInfo[i].upgradeAddr = pUpgradeInfo.pUpgradeaddr[i];
            m_GenerateCrcThreadInfo[i].upgradeSize = pUpgradeInfo.pUpgradeSize[i];
            m_GenerateCrcThreadInfo[i].num = (IPC_UPGRADE_PART_E)i;
            m_GenerateCrcThreadInfo[i].pthreadID = CreateNormalThread(GenerateCRCThread, &m_GenerateCrcThreadInfo[i]);
        }
    }

    for (int i = 0; i < IPC_UPGRADE_PART_NEWPART; i++)
    {
        if (m_GenerateCrcThreadInfo[i].pthreadID != -1)
        {
            WaitExitThread(m_GenerateCrcThreadInfo[i].pthreadID);
            m_GenerateCrcThreadInfo[i].pthreadID = -1;
        }
    }
    DEBUG("==== GenerateCRC Finish!!! ====");
    pUpgradeInfo.phyAddr = (unsigned long long)m_pPhyAddr;
    pUpgradeInfo.phyAddrSize = m_u64ReqMemSize;

    for (int i = 0; i < IPC_UPGRADE_PART_NEWPART; i++)
    {
        if (pUpgradeInfo.pUpgradeSize[i] != 0)
        {
            pUpgradeInfo.crc[i] = m_GenerateCrcThreadInfo[i].singleCrc;
        }
    }

     
    ConsolidateData(&pUpgradeInfo);
    UpgradeLog(IPC_UPGRADE_OK);

    std::string resBody = "{\"version\":\"1.0\",\"result\":\"Upgrade Success\"}";
    web::http_upgrade::instance().sendResponse(resBody, true);

    if (pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
    {
        if (pIpcJParmManage().getFuncSwitch()->SupportNoMcuDome == RS_FALSE)
        {
            CIntfDomeManage::Instance()->CtrUpgradeMcu(); 
            sleep(15);
            CDEBUG(DBG_COLOR_RED, "\n\n********************Muc Upgrade end***************************\n");
        }
    }

     
    UpgradeReboot();
    return;
}
#endif

RS_S32 Upgrade::GetCurMainBoardSeries()
{
    MainBoardSeries_E series = MB_SERIES_A;
    MainboardType_E boardType = MainThread::Instance()->GetMainBoardType();
    DEBUG("board type:%d", boardType);
    for (RS_S32 i = 0; i < MAX_MAINBOARD_NUM; i++)
    {
        if (g_MainBoardSeries[i].boardType == boardType)
        {
            series = g_MainBoardSeries[i].boardSeries;
            DEBUG("current series:%d", series);
            return series;
        }
    }
    return -1;
}

bool Upgrade::UpgradeHeadCheck(RS_U8 *pHeadBuf, RS_U32 hbuf_sz, const char *pUpgrPackname,
                               std::string &errStr, std::string &errReason)
{
    RS_S8 *pUpgradeHeadData = NULL;
    RS_S32 currentSeries = 0;
    RS_S8 packinvalid[32] = "file_invalid";
    RS_S8 *pTailStr = NULL;

#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
    RS_S8 packerror[32] = "file_error";
    if (0 > DecrypCompHeadData(&pUpgradeHeadData, (RS_S8 *)pHeadBuf, RS_TRUE))
    {
        errStr = packerror;
        errReason = "RsCipherDecrypt UpGradeHead error!";
        CDEBUG(DBG_COLOR_RED, "RsCipherDecrypt UpGradeHead error");
        return false;
    }
    RSNewMode_UpgradeFileHeader_t *pUpgradeFileHeader = (RSNewMode_UpgradeFileHeader_t *)pUpgradeHeadData;
#else
    RSNewMode_UpgradeFileHeader_t *pUpgradeFileHeader = (RSNewMode_UpgradeFileHeader_t *)pHeadBuf;
#endif
    if (NULL == pUpgradeFileHeader)
    {
        CDEBUG(DBG_COLOR_RED, "pUpgradeFileHeader is NULL");
        goto FAILED;
    }

    if (pUpgradeFileHeader->UpGradeHead.upgradeTag != ProductCategoryManage::Instance()->GetUpgradeTag() &&
        (pUpgradeFileHeader->UpGradeHead.privateTag != 'A'))
    {
        CDEBUG(DBG_COLOR_RED, "UpgradeTag not match, %x, %x",
               pUpgradeFileHeader->UpGradeHead.upgradeTag, ProductCategoryManage::Instance()->GetUpgradeTag());
        errStr = packinvalid;
        errReason = "upgradeTag invalid!";
        goto FAILED;
    }
    currentSeries = GetCurMainBoardSeries();
    if (pUpgradeFileHeader->UpGradeHead.BoardID != currentSeries)
    {
        CDEBUG(DBG_COLOR_RED, "UpGradeHead BoardSeries = %d", pUpgradeFileHeader->UpGradeHead.BoardID);
        errStr = packinvalid;
        errReason = "Check MainBoard Series error!";
        goto FAILED;
    }

    if (NULL == (pTailStr = strchr(const_cast<char *>(pUpgrPackname), '_')))
    {
        CDEBUG(DBG_COLOR_RED, "Packet name invailed, pUpgrPackname = %s", pUpgrPackname);
        goto FAILED;
    }

    if ((NULL == strstr(pTailStr, "A")) && (NULL == strstr(pTailStr, "AW")) && (NULL == strstr(pTailStr, "WA")) &&
        (NULL == strstr(pTailStr, "AFW")) && (NULL == strstr(pTailStr, "FWA")))
    {
#ifdef __BUILDTIME__
        RS_U64 u64BuildTime = pUpgradeFileHeader->UpGradeHead.SensorTable[0] +
                              (((RS_U64)pUpgradeFileHeader->UpGradeHead.SensorTable[1] & 0xffff) << 32);
        RS_U64 u64SysBuildTime = __BUILDTIME__;
        if (u64BuildTime <= u64SysBuildTime)
        {
            CDEBUG(DBG_COLOR_RED, "This packet is not new, cur = %llu, packet = %llu",
                   u64SysBuildTime, u64BuildTime);
            errStr = packinvalid;
            errReason = "This upgrade package is older!";
            goto FAILED;
        }
#endif
    }

#ifndef __TRANSITION_UPGRADE__  
    if (strcmp(pUpgradeFileHeader->UpGradeHead.aPacketPreFix,
               pIpcJParmManage().getFuncSwitch()->UpgradePrefix) != 0)
    {
        CDEBUG(DBG_COLOR_RED, "Upgrade Prefix not match, cur = %llu, packet = %llu",
               pIpcJParmManage().getFuncSwitch()->UpgradePrefix, pUpgradeFileHeader->UpGradeHead.aPacketPreFix);
        errStr = packinvalid;
        errReason = "Upgrade Prefix match error!";
        goto FAILED;
    }
#endif

     
    if (NULL == strstr(pTailStr, "FW"))
    {
        if (ProductType::Instance()->GetProductTypeInfo()->chipType != pUpgradeFileHeader->UpGradeHead.ChipType)
        {
            errStr = packinvalid;
            errReason = "Chip Type is Different!";
            goto FAILED;
        }

        if (!CHK_BIT_UNINT(&pUpgradeFileHeader->UpGradeHead.u32SensorList[0], ProductType::Instance()->GetProductTypeInfo()->sensorType[0]))
        {
            RS_S8 s8SensorStr[64] = {0};
            GetSensorStr(s8SensorStr, ProductType::Instance()->GetProductTypeInfo()->sensorType[0]);
            CDEBUG(DBG_COLOR_RED, "This packet is not support sensor id<%d> name is %s ...",
                   ProductType::Instance()->GetProductTypeInfo()->sensorType[0], s8SensorStr);
            errStr = packinvalid;
            errReason = "Sensor type is not supported!";
            goto FAILED;
        }
    #ifdef _SUPPOR_CERTIFICATIONS_ 
        RS_U64 u64BuildTime = pUpgradeFileHeader->UpGradeHead.SensorTable[0] +
                            (((RS_U64)pUpgradeFileHeader->UpGradeHead.SensorTable[1] & 0xffff) << 32);
        RS_U64 u64SysBuildTime = __BUILDTIME__;
        if (u64BuildTime <= u64SysBuildTime)
        {
            CDEBUG(DBG_COLOR_RED, "This packet is not new, cur = %llu, packet = %llu",
                u64SysBuildTime, u64BuildTime);
            errStr = packinvalid;
            errReason = "This upgrade package is older!";
            UpgradeLog(IPC_UPGRADE_ROLLBACK);
            goto FAILED;
        }
    #endif   
    }

    if (NULL != pUpgradeHeadData)
    {
        free(pUpgradeHeadData);
    }

    return true;
FAILED:
    if (NULL != pUpgradeHeadData)
    {
        free(pUpgradeHeadData);
    }
    return false;
}

void Upgrade::StartCheckServerFirmwareVersion()
{
    if (m_checkServerUpgradeTimerId == 0)
    {
         

        unsigned int checkServerUpgradeInterval = 123; 
        CDEBUG(DBG_COLOR_GREEN, "***checkServerUpgradeInterval :%d***", checkServerUpgradeInterval);
        m_checkServerUpgradeTimerId = TimerPool::startTimer(checkServerUpgradeInterval * 1000, std::bind(&CheckServerFirmwareVersion), {"CheckServerUpgradeInterval"});
        // m_checkServerUpgradeTimerId = TimerPool::startTimer(CheckServerUpgradeInterval, std::bind(&CheckServerFirmwareVersion), {"CheckServerUpgradeInterval"});
    }
    TimerPool::singleShot(10, std::bind(&CheckServerFirmwareVersion), {"CheckServerUpgradeInterval"});
}

void Upgrade::CheckServerFirmwareVersion()
{
    bool bret = false;

    dlupgrade::ChkVerResult chkRes;
    std::string curVer, newVer, packName;
    std::map<std::string, std::string> mapLangTips;

    int newGrade = 1;
    if (!Upgrade::Instance()->OnlineCheckFirewareVersion(chkRes, curVer, newVer, packName, newGrade, mapLangTips))
    {
        CDEBUG(DBG_COLOR_RED, "check server firmware version error, don't upgrade");
        return;
    }

	#ifdef _SUPPORT_RS_CLOUD_
	if(Upgrade::Instance()->m_serverHaveNewVersion && ProductCategoryManage::Instance()->IsSupportCloud())
		RsCloud::Instance()->PushDevStatus();
	#endif
}

void Upgrade::UpdateVersionDetectRes(bool haveNewVersion, std::string curVer, std::string newVer, int Grade, std::map<std::string, std::string> mapLangTips)
{
    if (haveNewVersion)
    {
        Upgrade::Instance()->m_serverHaveNewVersion = RS_TRUE;
        Upgrade::Instance()->m_newGrade = Grade;
        Upgrade::Instance()->m_curVer = curVer;
        Upgrade::Instance()->m_newVer = newVer;
        Upgrade::Instance()->m_mapLangTips = mapLangTips;
    }
    else
    {
        Upgrade::Instance()->m_serverHaveNewVersion = RS_FALSE;
        Upgrade::Instance()->m_newGrade = 1;
        Upgrade::Instance()->m_curVer.clear();
        Upgrade::Instance()->m_newVer.clear();
        Upgrade::Instance()->m_mapLangTips.clear();
    }
}

RS_VOID *Upgrade::DlUpgradeRun(RS_VOID *pContext)
{
    Upgrade *pUpgrade = (Upgrade *)pContext;
    ;
    boost::shared_ptr<dlUpgradeTask> t_task;
    prctl(PR_SET_NAME, (unsigned long)"Upgrade DownloadRun", 0, 0, 0);
    while (!pUpgrade->_dl_stop)
    {
        pUpgrade->_queueMtx.lock();
        if (pUpgrade->_dlUpgrQueue.empty())
        {
            pUpgrade->_queueMtx.unlock();
            pUpgrade->_cond.cond_timedwait(500); 
            continue;
        }

        t_task = pUpgrade->_dlUpgrQueue.front();
        pUpgrade->_dlUpgrQueue.pop();
        pUpgrade->_queueMtx.unlock();

        DEBUG("DlUpgrRun Get task: [%d]", t_task->_tyTask);
        switch (t_task->_tyTask)
        {
        case UPGR_TASK_ONLINE_CHECK:
            pUpgrade->OnlineUpdateFirewareVersion();
            break;
        case UPGR_TASK_ONLINE_UPGRADE:
            pUpgrade->OnlineDownloadUpgrade();
            break;
        default:
            CDEBUG(DBG_COLOR_RED, "DlUpgrRun unknow task: [%d]", t_task->_tyTask);
            break;
        }

        t_task.reset();
        pUpgrade->_cond.set(false);
    }
    pthread_exit(NULL);
    return NULL;
}

bool Upgrade::InitDownloadUpgrade()
{
    _download_tid = CreateNormalThread(DlUpgradeRun, (RS_VOID *)this);
    if (_download_tid < 0)
    {
        CDEBUG(DBG_COLOR_RED, "CreateNormalThread Download thread failed!");
        return false;
    }

    DEBUG("Download thread create success!");
    return true;
}

RS_VOID Upgrade::StopDownloadUpgrade()
{
    if (!_dl_stop)
    {
        _dl_stop = true;
        WaitExitThread(_download_tid);
    }

    DEBUG("Download thread exit!");
}

bool Upgrade::PushToQueue(boost::shared_ptr<dlUpgradeTask> &dltask)
{
    modCommon::AutoLock alock(_queueMtx);

    _dlUpgrQueue.push(dltask);
    _cond.set(true);

    return true;
}

bool Upgrade::OnlineUpdateFirewareVersion()
{
    std::string userName, userPwd, url;
    GetOnlineUpgradeUserNamePwd(userName, userPwd);
    url = GetOnlineUpgradeURL();

    boost::shared_ptr<dlupgrade::UpgradeBase> ftpUpgrconn = boost::make_shared<dlupgrade::OnlineUpgrade>(userName, userPwd, url);
    return UpdateFirewareVersion(ftpUpgrconn);
}

bool Upgrade::UpdateFirewareVersion(boost::shared_ptr<dlupgrade::UpgradeBase> &upgrConnect)
{
    std::string tNewVer, tNewPack;
    std::map<std::string, std::string> modeUpgrade, mapLangTips;
    tNewVer.clear();
    tNewPack.clear();
    int tNewGrade = 1;
    bool res = false;
    const char *plocalVer = NULL;
    dlupgrade::ChkVerResult tchkRes = dlupgrade::CHK_VER_RES_OK_UPGRADE;

    do
    {
        res = upgrConnect->GetNewFirewareVerinfo(tchkRes, tNewVer, tNewPack, tNewGrade, modeUpgrade, mapLangTips);
        DEBUG("tchkRes=%d tNewPack=%s, tNewVer=%s, Grade=%d", tchkRes, tNewPack.c_str(), tNewVer.c_str(), tNewGrade);

        modCommon::AutoLock alock(_chkRes._mux);

        if (strlen(tNewVer.c_str()) == 0 || strstr(tNewPack.c_str(), tNewVer.c_str()) == NULL)
        {
            tchkRes = dlupgrade::CHK_VER_RES_VERINFOERROR;
            _chkRes._result = false;
            _chkRes._errcode = tchkRes;
            break;
        }

        if (!res)
        {
            _chkRes._finish = true;
            _chkRes._result = false;
            _chkRes._errcode = tchkRes;
            break;
        }

        _chkRes._finish = true;
        plocalVer = dlupgrade::GetLocalAppVerison();
        DEBUG("App loacl current version: %s", plocalVer);
        if (modeUpgrade.empty()) 
        {
            res = dlupgrade::CompareFirewareVersion(tchkRes, plocalVer, tNewVer.c_str());
        }
#ifdef _SUPPORT_COMPONENT_UPGRADE_
        else 
        {
            std::map<std::string, std::string> newVerComponent;
            res = dlupgrade::CompareComponentVersion(modeUpgrade, newVerComponent);
            if (!res)
            {
                tchkRes = dlupgrade::CHK_VER_RES_NO_NEWVER;
                ;
            }
            auto iter_app = newVerComponent.find(MODE_UPGRADE_APP);
            if (iter_app != newVerComponent.end())
            {
                std::string newVerDate = dlupgrade::SubStrVersionDate(iter_app->second, "V", 6);
                std::ostringstream osVerstr;
                osVerstr << RSIPC_MACHINE_VERSION << "." << RSIPC_FUNCTION_VERSION << "_" << newVerDate;
                tNewVer = osVerstr.str();
            }
        }
#endif

        if (res)
        {
            _chkRes._result = true;
            _chkRes._errcode = dlupgrade::CHK_VER_RES_OK_UPGRADE;
            rs_strncpy_s(_chkRes._packName, sizeof(_chkRes._packName), tNewPack.c_str(), sizeof(_chkRes._packName) - 1);
            rs_strncpy_s(_chkRes._newPackVer, sizeof(_chkRes._newPackVer), tNewVer.c_str(), sizeof(_chkRes._newPackVer) - 1);
            rs_strncpy_s(_chkRes._localPackVer, sizeof(_chkRes._localPackVer), plocalVer, sizeof(_chkRes._localPackVer) - 1);
            _chkRes.newGrade = tNewGrade;
            _chkRes.mapLangTips = mapLangTips;
        }
        else
        {
            _chkRes._result = false;
            _chkRes._errcode = tchkRes;
        }
    } while (0);

    _chkResCond.set(true);
    return true;
}

bool Upgrade::OnlineDownloadUpgrade()
{
    std::string userName, userPwd, url;
    GetOnlineUpgradeUserNamePwd(userName, userPwd);
    url = GetOnlineUpgradeURL();

    boost::shared_ptr<dlupgrade::UpgradeBase> tftpConn = boost::make_shared<dlupgrade::OnlineUpgrade>(userName, userPwd, url);
    return DownloadUpgrade(tftpConn);
}

bool Upgrade::DownloadUpgrade(boost::shared_ptr<dlupgrade::UpgradeBase> &upgrConnect)
{
#ifdef _SUPPORT_STRESSTEST_
    Stresstest::Instance()->StressStop(); 
#endif

    std::string tNewVer, tNewPack;
    std::map<std::string, std::string> modeUpgrade, mapLangTips;
    tNewVer.clear();
    tNewPack.clear();
    int tNewGrade = 1;
    bool res = false;
    dlupgrade::ChkVerResult tchkRes = dlupgrade::CHK_VER_RES_OK_UPGRADE;
    unsigned int newPackSize = 0;
    char *pBuf = NULL;
    char tempPackName[128] = {0};

    if (CreateDetachedThread(OnlineUpgradeProgressThread, this) < 0)
    {
        CDEBUG(DBG_COLOR_RED, "Create UpgradeProgressThread failed!!");
        return false;
    }

    UpdateDlState(dlupgrade::DL_ST_VERCHK);
    res = upgrConnect->GetNewFirewareVerinfo(tchkRes, tNewVer, tNewPack, tNewGrade, modeUpgrade, mapLangTips);
    DEBUG("tchkRes=%d tNewPack=%s, tNewVer=%s, Grade=%d",
          tchkRes, tNewPack.c_str(), tNewVer.c_str(), tNewGrade);

    if (!res)
    {
        UpdateDlResult(dlupgrade::DLUPGR_RES_VERCHK_FAILED);
        return false;
    }

    if (modeUpgrade.empty()) 
    {
        res = dlupgrade::CompareFirewareVersion(tchkRes, dlupgrade::GetLocalAppVerison(), tNewVer.c_str());
        if (!res)
        {
            UpdateDlResult(dlupgrade::DLUPGR_RES_VERCHK_FAILED);
            return false;
        }

        // start download upgrade pack
        // UpdateDlState(dlupgrade::DL_ST_DL_START);
        UpdateDlState(dlupgrade::DL_ST_DL_PREPARE);
        res = upgrConnect->GetNewFirewarePackSize(tNewPack, newPackSize);
        if (!res)
        {
            UpdateDlResult(dlupgrade::DLUPGR_RES_PACKSIZE_FAILED);
            return false;
        }

        if (newPackSize > (unsigned int)UPGRADE_PHYADDR_PREFIX)
        {
            UpdateDlResult(dlupgrade::DLUPGR_RES_PACKSZ_TOOLARGE);
            return false;
        }

        if (false == StartRemoteUpgrade((void **)&pBuf, newPackSize))
        {
            UpdateDlResult(dlupgrade::DLUPGD_RES_MALLOC_MEM_ERROR);
            return false;
        }

        UpdateDlState(dlupgrade::DL_ST_DL_START);
        upgrConnect->SetHandle(this);
        unsigned char upgradeHead[UPGRADE_HEAD_SIZE + 1] = {0};
        upgrConnect->SetDownloadCbinfo((char *)upgradeHead, UPGRADE_HEAD_SIZE + 1);
        res = upgrConnect->GetDownloadHeadData(tNewPack, upgradeHead, UPGRADE_HEAD_SIZE + 1);
        if (!res)
        {
            CDEBUG(DBG_COLOR_RED, "Download UpgradeFileHeadInfo retry timeout");
            MainThread::Instance()->RebootSystem(REBOOT_CODE_UPGRADE);
            return false;
        }

        std::string errCode, errReason;
        res = this->UpgradeHeadCheck(upgradeHead, sizeof(upgradeHead), tNewPack.c_str(), errCode, errReason);
        if (!res)
        {
            CDEBUG(DBG_COLOR_RED, "UpgradeHeadCheck CHK error:<%s>,<%s>", errCode.c_str(), errReason.c_str());
            MainThread::Instance()->RebootSystem(REBOOT_CODE_UPGRADE);
            return false;
        }

        upgrConnect->SetDownloadCbinfo(pBuf, newPackSize + UG_PHYADDR_PREFIX);
        DEBUG("UPGRADE", "SetDownloadCbinfo out  tNewPack:[%s]", tNewPack.c_str());
        res = upgrConnect->DownloadNewUpgrPack(tNewPack, newPackSize);
        if (!res)
        {
            MainThread::Instance()->RebootSystem(REBOOT_CODE_UPGRADE);
            return false;
        }
        sleep(2);

        UpdateDlState(dlupgrade::DL_ST_UPGRADING);
        sleep(2);
        rs_strncpy_s(tempPackName, sizeof(tempPackName), tNewPack.c_str(), sizeof(tempPackName) - 1);
        RemoteUpgrade(_dlInfo._totalSz, tempPackName, pBuf);
        UpdateDlState(dlupgrade::DL_ST_UPGR_FINISH);
    }
#ifdef _SUPPORT_COMPONENT_UPGRADE_
    else 
    {
        std::string tCompt, tPath;
        unsigned int comptPackSize = 0, offSet = 0;
        unsigned char saltKey[16] = {0};
        std::map<std::string, std::string> newVerComponent;
        std::map<std::string, unsigned int> newVerComptSize;
        res = dlupgrade::CompareComponentVersion(modeUpgrade, newVerComponent);
        if (!res)
        {
            UpdateDlResult(dlupgrade::DLUPGR_RES_VERCHK_FAILED);
            return false;
        }

        auto it_randkey = modeUpgrade.find(MODE_UPGRADE_RANDOMKEY);
        if (it_randkey != modeUpgrade.end())
        {
             
            if (0 == base64_64_to_bits((char *)saltKey, it_randkey->second.c_str()))
                return false;
        }

        auto iter = newVerComponent.find(MODE_UPGRADE_DIR);
        if (iter != newVerComponent.end())
        {
            tPath += iter->second; 
            tPath += "/";
        }
        DEBUG("tPath.c_str():%s", tPath.c_str());
        // start download upgrade pack
        // UpdateDlState(dlupgrade::DL_ST_DL_START);
        UpdateDlState(dlupgrade::DL_ST_DL_PREPARE);
         
        for (auto it = newVerComponent.begin(); it != newVerComponent.end(); it++)
        {
            if (it->first == MODE_UPGRADE_DIR)
                continue;

            tCompt.clear();
            comptPackSize = 0;
            tCompt += tPath;
            tCompt += it->second;
            DEBUG("tCompt.c_str():%s", tCompt.c_str());
            res = upgrConnect->GetNewFirewarePackSize(tCompt, comptPackSize);
            if (!res)
            {
                UpdateDlResult(dlupgrade::DLUPGR_RES_PACKSIZE_FAILED);
                return false;
            }
            newVerComptSize[it->first] = comptPackSize;
            newPackSize += comptPackSize;
        }

        if (newPackSize > (unsigned int)UPGRADE_PHYADDR_PREFIX)
        {
            UpdateDlResult(dlupgrade::DLUPGR_RES_PACKSZ_TOOLARGE);
            return false;
        }

        if (false == StartRemoteUpgrade((void **)&pBuf, newPackSize))
        {
            UpdateDlResult(dlupgrade::DLUPGD_RES_MALLOC_MEM_ERROR);
            return false;
        }

        UpdateDlState(dlupgrade::DL_ST_DL_START);
        upgrConnect->SetHandle(this);
        for (auto it = newVerComponent.begin(); it != newVerComponent.end(); it++)
        {
            if (it->first == MODE_UPGRADE_DIR)
                continue;
            tCompt.clear();
            tCompt += tPath;
            tCompt += it->second;

             
            unsigned char upgradeComptHead[UPGRADE_HEAD_SIZE + 1] = {0};
            upgrConnect->SetDownloadCbinfo((char *)upgradeComptHead, UPGRADE_HEAD_SIZE + 1);
            res = upgrConnect->GetDownloadHeadData(tCompt, upgradeComptHead, UPGRADE_HEAD_SIZE + 1);
            if (!res)
            {
                CDEBUG(DBG_COLOR_RED, "Download UpgradeFileHeadInfo retry timeout:<%s>", it->second.c_str());
                MainThread::Instance()->RebootSystem(REBOOT_CODE_UPGRADE);
                return false;
            }

            res = this->UpgradeComponentHeadCheck(upgradeComptHead, saltKey);
            if (!res)
            {
                CDEBUG(DBG_COLOR_RED, "UpgradeHeadCheck CHK error:<%s>", it->second.c_str());
                MainThread::Instance()->RebootSystem(REBOOT_CODE_UPGRADE);
                return false;
            }

             
            auto it_size = newVerComptSize.find(it->first);
            if (it_size != newVerComptSize.end())
            {
                upgrConnect->SetDownloadCbinfo(pBuf + offSet, newPackSize + UG_PHYADDR_PREFIX - offSet);
                res = upgrConnect->DownloadNewUpgrPack(tCompt, it_size->second);
                if (!res)
                {
                    MainThread::Instance()->RebootSystem(REBOOT_CODE_UPGRADE);
                    return false;
                }
                offSet += it_size->second;
            }
            else
            {
                MainThread::Instance()->RebootSystem(REBOOT_CODE_UPGRADE);
                return false;
            }
        }

         
        UpdateDlState(dlupgrade::DL_ST_UPGRADING);
        sleep(2);
        RemoteComponentUpgrade(pBuf, newPackSize, saltKey);
        UpdateDlState(dlupgrade::DL_ST_UPGR_FINISH);
    }
#endif

    return true;
}

bool Upgrade::OnlineCheckFirewareVersion(dlupgrade::ChkVerResult &chkRes, std::string &localVersion,
                                         std::string &packNewVersion, std::string &packName, int &newGrade, std::map<std::string, std::string> &mapLangTips)
{
#ifdef _SUPPORT_RS_CLOUD_
if(ProductCategoryManage::Instance()->IsSupportCloud())
{
	const IpcSysJsonPara::FtpUpgradeParam_t* pFtpUpgrade = NULL;
	GetStructPtrM(pFtpUpgrade, IpcSysJsonPara::FtpUpgradeParam_t, IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE);
	const IpcSysJsonPara::ConsumerInfoParam_t *pstConsumerInfo = NULL;
    GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);
	 
	unsigned int u32CodeLifespan = 0;
	int s32CodeStatus = RsCloud::Instance()->GetDynamicCodeStatus(u32CodeLifespan);
	if(	(0 == strlen(pFtpUpgrade->FtpPath)) && \
		(!pstConsumerInfo->cloud_switch || (RsCloud::DISCONNECTED == RsCloud::Instance()->GetConnectState()) || \
		(RsCloud::DynamicQRCode_S::Bound_E != s32CodeStatus)))
	{
		CDEBUG(DBG_COLOR_RED, "The cloud server is not bound!");
		UpdateVersionDetectRes(false, localVersion, packNewVersion, newGrade, mapLangTips);
		return false;
	}
}
#endif
    bool res = CheckFirewareVersion(UPGR_TASK_ONLINE_CHECK, chkRes, localVersion, packNewVersion, packName, newGrade, mapLangTips);
    UpdateVersionDetectRes(res, localVersion, packNewVersion, newGrade, mapLangTips);
    return res;
}

bool Upgrade::CheckFirewareVersion(UpgrTaskType taskTy,
                                   dlupgrade::ChkVerResult &chkRes, std::string &localVersion,
                                   std::string &packNewVersion, std::string &packName, int &newGrade,
                                   std::map<std::string, std::string> &mapLangTips)
{
    bool ret = false;
    modCommon::AutoLock alock(_chkMtx);

    _chkRes.init();
    boost::shared_ptr<dlUpgradeTask> s_task = boost::make_shared<dlUpgradeTask>(taskTy);
    PushToQueue(s_task);

    _chkResCond.set(false);
    ret = _chkResCond.cond_timedwait(12 * 1000);
    modCommon::AutoLock chkRes_alock(_chkRes._mux);
    if (!ret)
    {
        chkRes = dlupgrade::CHK_VER_RES_TIMEOUT;
        _chkResCond.set(false);
        return false;
    }

    if (_chkRes._finish && _chkRes._result)
    {
        chkRes = dlupgrade::CHK_VER_RES_OK_UPGRADE;

        packNewVersion = _chkRes._newPackVer;
        localVersion = _chkRes._localPackVer;
        packName = _chkRes._packName;
        newGrade = _chkRes.newGrade;
        mapLangTips = _chkRes.mapLangTips;

        _chkResCond.set(false);
        return true;
    }

    chkRes = _chkRes._errcode;
    _chkResCond.set(false);
    return false;
}

bool Upgrade::StartOnlineUpgrade()
{
    return StartUpgrade(UPGR_TASK_ONLINE_UPGRADE);
}

bool Upgrade::StartUpgrade(UpgrTaskType taskTy)
{
    if (dlupgrade::DL_ST_UNDEF != _dlInfo._st)
    {
        CDEBUG(DBG_COLOR_RED, "StartUpgrade called failure: DL_ST_UNDEF!=_dlInfo._st(%d)!", _dlInfo._st);
        return false;
    }

    _dlInfo.init();

    boost::shared_ptr<dlUpgradeTask> s_task = boost::make_shared<dlUpgradeTask>(taskTy);
    PushToQueue(s_task);

    UpdateDlState(dlupgrade::DL_ST_START);
    return true;
}

bool Upgrade::GetUpgradeStateInfo(int &precent, dlupgrade::DownloadState &upgrState,
                                  dlupgrade::DlUpgradeResult &upgrRes)
{
    double temp = 0.0;
    modCommon::AutoLock alock(_dlInfo._mtx);

    upgrState = _dlInfo._st;
    upgrRes = _dlInfo._result;
    precent = 0;
    if (_dlInfo._totalSz > 0)
    {
        temp = (double)_dlInfo._downloadSz / (double)_dlInfo._totalSz;
        precent = (int)(temp * 100);
    }

    if (dlupgrade::DLUPGR_RES_OK == _dlInfo._result)
    {
        return true;
    }

    return false;
}

bool Upgrade::UpdateDlState(dlupgrade::DownloadState dl_st)
{
    {
        modCommon::AutoLock alock(_dlInfo._mtx);

        _dlInfo._st = dl_st;
    }
#ifdef _SUPPORT_FTPUPGRADE_
    {
        ALARM_INFO_S stAlarmInfo;
        int t_precent = 0;
        dlupgrade::DownloadState t_st;
        dlupgrade::DlUpgradeResult t_res;
        Upgrade::Instance()->GetUpgradeStateInfo(t_precent, t_st, t_res);
        stAlarmInfo.AlarmType = FTPUPGRADE_ALARM_E;
        stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
        stAlarmInfo.FtpUpgradeAlarm.UpgradeProcess = t_precent;
        stAlarmInfo.FtpUpgradeAlarm.UpgradeStatus = t_st;
        newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
    }
#endif
    return true;
}

bool Upgrade::UpdateDlResult(dlupgrade::DlUpgradeResult res)
{
    modCommon::AutoLock alock(_dlInfo._mtx);

    _dlInfo._result = res;
    return true;
}

bool Upgrade::UpdateDlTotalSize(unsigned int total_sz)
{
    modCommon::AutoLock alock(_dlInfo._mtx);

    _dlInfo._totalSz = total_sz;
    return true;
}

bool Upgrade::UpdateDlNowSize(unsigned int download_nowsz)
{
    {
        modCommon::AutoLock alock(_dlInfo._mtx);

        _dlInfo._downloadSz = download_nowsz;
    }
#ifdef _SUPPORT_FTPUPGRADE_
    {
        ALARM_INFO_S stAlarmInfo;
        int t_precent = 0;
        dlupgrade::DownloadState t_st;
        dlupgrade::DlUpgradeResult t_res;
        Upgrade::Instance()->GetUpgradeStateInfo(t_precent, t_st, t_res);
        stAlarmInfo.AlarmType = FTPUPGRADE_ALARM_E;
        stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
        stAlarmInfo.FtpUpgradeAlarm.UpgradeProcess = t_precent;
        stAlarmInfo.FtpUpgradeAlarm.UpgradeStatus = t_st;
        newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
    }
#endif
    return true;
}

#if defined(_SDK_NT98525_)
bool Upgrade::isChipNT98528()
{
    FILE *pfDocFd = NULL;
    char s8Cmd[128] = {0};
    int processorNums = 0;
    rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s", "cat /proc/cpuinfo | grep processor | wc -l");
    pfDocFd = popen(s8Cmd, "r");
    if (pfDocFd == NULL)
        return false;

    fscanf(pfDocFd, "%d", &processorNums);
    pclose(pfDocFd);
    printf("\033[1m\033[36;40m<%s>(%d) processorNums:%d    \033[0m\n", __func__, __LINE__, processorNums);
    if (processorNums == 2)
    {
        return true;
    }
    else
    {
        return false;
    }
}
#endif

void *Upgrade::OnlineUpgradeProgressThread(void *pParam)
{
    prctl(PR_SET_NAME, (unsigned long)"OnlineUpgradeProgressThread", 0, 0, 0);
    Upgrade *pUpgrade = (Upgrade *)pParam;
    dlupgrade::DownloadState lastState = dlupgrade::DL_ST_UNDEF;
    int lastProcess = 0, count = 0;
    pUpgrade->m_UpgradeProcess = 0;
    while (1)
    {
        if (dlupgrade::DLUPGR_RES_OK != pUpgrade->_dlInfo._result)
        {
            
            break;
        }
        else if (dlupgrade::DL_ST_DL_PREPARE >= pUpgrade->_dlInfo._st)
        {
            
            if (lastState != pUpgrade->_dlInfo._st)
            {
                switch (pUpgrade->_dlInfo._st)
                {
                case dlupgrade::DL_ST_START:
                    pUpgrade->m_UpgradeProcess = 1;
                    break;
                case dlupgrade::DL_ST_VERCHK:
                    pUpgrade->m_UpgradeProcess = 3;
                    break;
                case dlupgrade::DL_ST_DL_PREPARE:
                    pUpgrade->m_UpgradeProcess = 5;
                    break;
                default:
                    break;
                }

			#ifdef _SUPPORT_RS_CLOUD_
			if(ProductCategoryManage::Instance()->IsSupportCloud())
			{
                RsCloud::Instance()->PushDevStatus();
			}
			#endif
				lastState = pUpgrade->_dlInfo._st;
            }
			else if(dlupgrade::DL_ST_DL_PREPARE == pUpgrade->_dlInfo._st && pUpgrade->m_UpgradeProcess < 40)
			{
				pUpgrade->m_UpgradeProcess += 5;
			#ifdef _SUPPORT_RS_CLOUD_
			if(ProductCategoryManage::Instance()->IsSupportCloud())
			{
            	RsCloud::Instance()->PushDevStatus();
			}
			#endif
			}
        }
        else
        {
             pUpgrade->m_UpgradeProcess = 40 + (double)pUpgrade->_dlInfo._downloadSz / (double)pUpgrade->_dlInfo._totalSz * 60;
            if ((pUpgrade->m_UpgradeProcess == 100) ||
                (pUpgrade->m_UpgradeProcess - lastProcess >= 5) ||
                ((count >= 10) && (pUpgrade->m_UpgradeProcess != lastProcess)))
            {
            #ifdef _SUPPORT_RS_CLOUD_
			if(ProductCategoryManage::Instance()->IsSupportCloud())
			{
                RsCloud::Instance()->PushDevStatus();
			}
			#endif
                lastProcess = pUpgrade->m_UpgradeProcess;
                count = 0;
            }

            if (pUpgrade->m_UpgradeProcess == 100)
            {
                break;
            }
            else
            {
                count++;
            }
        }

        mSleep(500);
    }

    return NULL;
}
