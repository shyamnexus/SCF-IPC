/********************************************************
  File name: upgrade.h
  Author:wz gx
  Date: 2014/11/28
  Description:   
********************************************************/

#ifndef __UPGRADE_H__
#define __UPGRADE_H__

#include "commondef.h"
#include "commonthread.h"
#include "online_upgrade.h"
#include "RS_Upgrade.h"
#include "comm_def.h"
#include <queue>
#include "chip_sensor_define.h"
#include "pub_device.h"

 
typedef enum _IPC_UPGRADE_PART_E
{
    IPC_UPGRADE_PART_ENVAR = 0,
    IPC_UPGRADE_PART_PARACLR,
    IPC_UPGRADE_PART_UBOOT,
    IPC_UPGRADE_PART_KERNEL,
    IPC_UPGRADE_PART_ROOTFS,
    IPC_UPGRADE_PART_APP = 5,
    IPC_UPGRADE_PART_LOGO,
    IPC_UPGRADE_PART_WWW,
    IPC_UPGRADE_PART_FPGA,
    IPC_UPGRADE_PART_LOADER,
    IPC_UPGRADE_PART_FDT = 10,
    IPC_UPGRADE_PART_SPL,
    IPC_UPGRADE_PART_DTB,
    IPC_UPGRADE_PART_ATF,
    IPC_UPGRADE_PART_ATTACH,
    IPC_UPGRADE_PART_TEEOS = 15,
    IPC_UPGRADE_PART_NEWPART = 16,
} IPC_UPGRADE_PART_E;
typedef enum _IPC_UPGRADE_STATE_E
{
    IPC_UPGRADE_OK = 0,
    IPC_UPGRADE_ROLLBACK = 1,
    IPC_UPGRADE_INVALID_PARAMETER = 2,
    IPC_UPGRADE_Parse_Head_Error = 3,
    IPC_UPGRADE_ONVIF_PARAMETER_ERROR = 4,
    IPC_UPGRADE_UNKOWN,
}IPC_UPGRADE_STATE_E;
struct PackChkRes
{
    bool _finish;
    bool _result;
    dlupgrade::ChkVerResult _errcode;
    char _newPackVer[32];
    char _packName[128];
    char _localPackVer[32];
    modCommon::Mutex _mux;
    int newGrade;
    std::map<std::string, std::string> mapLangTips;

    PackChkRes()
    {
        init();
    }

    void init()
    {
        _finish = false;
        _result = false;
        _errcode = dlupgrade::CHK_VER_RES_OK_UPGRADE;
        rs_memset_s(_newPackVer, sizeof(_newPackVer), 0, sizeof(_newPackVer));
        rs_memset_s(_packName, sizeof(_packName), 0, sizeof(_packName));
        rs_memset_s(_localPackVer, sizeof(_localPackVer), 0, sizeof(_localPackVer));
        newGrade = 1;
        mapLangTips.clear();
    }
};

struct UpgradeInfo
{
    dlupgrade::DownloadState _st;
    dlupgrade::DlUpgradeResult _result;
    unsigned int _totalSz;
    unsigned int _downloadSz;
    modCommon::Mutex _mtx;

    UpgradeInfo() { init(); }

    void init()
    {
        _st = dlupgrade::DL_ST_UNDEF;
        _result = dlupgrade::DLUPGR_RES_OK;
        _totalSz = 0;
        _downloadSz = 0;
    }
};

enum UpgrTaskType
{
    UPGR_TASK_ONLINE_CHECK,
    UPGR_TASK_ONLINE_UPGRADE
};

struct dlUpgradeTask
{
    UpgrTaskType _tyTask;

    dlUpgradeTask(UpgrTaskType ty) : _tyTask(ty) {}
};

typedef struct
{
    MainBoardSeries_E boardSeries;
    MainboardType_E boardType;
} MainBoardSeries_t;

 
const MainBoardSeries_t g_MainBoardSeries[MAX_MAINBOARD_NUM] = {
    {MB_SERIES_A, RS_CM_119A},
    {MB_SERIES_A, RS_CM_127B},
    {MB_SERIES_A, RS_CM_131B},
    {MB_SERIES_A, RS_CM_137A},
    {MB_SERIES_A, RS_CM_119B},
    {MB_SERIES_A, RS_CM_137B},
    {MB_SERIES_A, RS_CM_138C},
    {MB_SERIES_A, RS_CM_154A},
    {MB_SERIES_A, RS_CM_155A},
    {MB_SERIES_A, RS_CM_182A},
};

typedef struct
{
    unsigned long long phyAddr;
    unsigned int phyAddrSize;
    unsigned int crc[IPC_UPGRADE_PART_NEWPART];
    unsigned int pUpgradeaddr[IPC_UPGRADE_PART_NEWPART];
    unsigned int pUpgradeSize[IPC_UPGRADE_PART_NEWPART];
    char time_s[32];
} UpgradeConfigInfo;

#ifdef _SUPPORT_COMPONENT_UPGRADE_
typedef struct _modeupgradefileheader_
{
    unsigned int upgradeTag;       
    unsigned char saltkey[16];     
    unsigned short version;        
    unsigned short Language_flag; /*1:CHINESE ONLY, 0 MLANG*/
    unsigned char ChipType;        
    char reserver[3];              
    unsigned int u32Customer;      
    unsigned char fileName[64];    
    unsigned int fileSize;         
    unsigned char reserver1[28];
} modeUpgradefileheader_t; 

typedef struct _componentdetectfileheader_
{
    char randkey[RSA_OUT_LEN];
    unsigned char sign[RSA_OUT_LEN];
} componentDetectFilehHeader_t;
#endif


typedef struct
{
    char sign[RSA_OUT_LEN];
} IMPACT_UpgradeSignInfo_t;

struct GenerateCrcThreadInfo
{
    RS_VOID *pVirtualAddress;
    unsigned int upgradeAddr;
    unsigned int upgradeSize;
    pthread_t pthreadID;
    IPC_UPGRADE_PART_E num;
    RS_U32 singleCrc;

    GenerateCrcThreadInfo()
    {
        pVirtualAddress = NULL;
        upgradeAddr = 0;
        upgradeSize = 0;
        pthreadID = -1;
        num = IPC_UPGRADE_PART_NEWPART;
        singleCrc = 0;
    }
};

class Upgrade : public dlupgrade::DownloadHandle
{
public:
    static Upgrade *Instance()
    {
        static Upgrade obj;
        return &obj;
    }

    bool IsUpgrading()
    {
        return m_bUpgrading;
    }

     
    RS_S32 CompareVersion(const RS_S8 *pOldVer, const RS_S8 *pNewVer);
     
    RS_BOOL ValidSoftwareVersion(const RS_S8 *pVersion);

#ifdef _SUPPORT_FTPUPGRADE_
     
    RS_VOID SetFtpUpgradeParam(RS_VOID *pParam);
#endif
     
    RS_VOID SetHttpUpgradeParam(RS_VOID *pstParam, RS_VOID *pstParamObj);

     
    RS_S32 GetCurMainBoardSeries();

     
    int GetOnlieUpgradeProcess() { return m_UpgradeProcess; }

     
    bool InitDownloadUpgrade();
    void StopDownloadUpgrade();

    virtual bool UpdateDlState(dlupgrade::DownloadState dl_st);
    virtual bool UpdateDlResult(dlupgrade::DlUpgradeResult res);
    virtual bool UpdateDlTotalSize(unsigned int total_sz);
    virtual bool UpdateDlNowSize(unsigned int download_nowsz);

    bool OnlineUpdateFirewareVersion();
    bool OnlineCheckFirewareVersion(dlupgrade::ChkVerResult &chkRes, std::string &localVersion,
                                    std::string &packNewVersion, std::string &packName,
                                    int &newGrade, std::map<std::string, std::string> &mapLangTips);

    bool OnlineDownloadUpgrade();
    bool StartOnlineUpgrade();
    bool GetUpgradeStateInfo(int &precent, dlupgrade::DownloadState &upgrState, dlupgrade::DlUpgradeResult &upgrRes);
    bool UpgradeHeadCheck(RS_U8 *pHeadBuf, RS_U32 hbuf_sz, const char *pUpgrPackname, std::string &errStr, std::string &errReason);
#ifdef _SUPPORT_COMPONENT_UPGRADE_
    bool UpgradeComponentHeadCheck(RS_U8 *pHeadBuf, unsigned char *saltKey);
#endif
    void StartCheckServerFirmwareVersion();
    static void CheckServerFirmwareVersion();

    RS_BOOL CloseExeFunction();
    bool StartRemoteUpgrade(void **pBuf, unsigned long long u64BufSize);
    RS_S32 GetBitmapForUpgrade(RS_U32 *pBitmap, NewMode_upgradefileheaderentry_t *pUpgradePart, const std::string &sUpgradeFileName);
    RS_BOOL ConsolidateData(UpgradeConfigInfo *pUpgradeInfo);
    void WriteUpgradeInfo(UpgradeConfigInfo *pUpgradeInfo, RS_S8 *pUpgradeDataPos, RS_U32 u32UpgradePartSize, RS_S32 s32UpgradeBit);
    RS_BOOL ParseUpgradeData(RS_S8 *pUpgradeHeaderPos, RS_S8 *pUpgradeDataPos, RS_U32 u32UpgradeBitmap, RS_ULONG UpgradeFileSize,
                             UpgradeConfigInfo *pUpgradeInfo);
    RS_S32 DecrypCompHeadData(RS_S8 **pUpgradeHeadData, RS_S8 *pUpgradeData, RS_BOOL bCheckHeadFlag = RS_FALSE);
    RS_BOOL DecrypCompData(RS_S8 **pUpgradeHeadData, RS_S8 *pUpgradeData);
    RS_BOOL ParseData(RS_S8 **pUpgradeHeadData, RS_S8 *pUpgradeData, RS_U32 &ulUpgadeSize);
    RS_VOID UpgradeLog(IPC_UPGRADE_STATE_E state);
    RS_VOID FailedReboot();
    RS_VOID UpgradeReboot();
    RS_VOID RemoteUpgrade(RS_S8 *pUpgradeData, RS_ULONG ulUpgradeBitmap, RS_U32 u32UpgadeSize);
    RS_VOID RemoteUpgrade_onvif(RS_U32 u32UpgadeSize, const RS_S8 *pUpgadeName, RS_S8 *pUpgradeData);
    RS_VOID RemoteUpgrade(RS_U32 u32UpgadeSize, const RS_S8 *pUpgadeName, RS_S8 *pUpgradeData);
    RS_VOID RemoteUpgrade(RS_S8 *pUpgradeHeader, RS_S8 *pUpgradeData, RS_ULONG ulUpgradeBitmap, RS_ULONG ulUpgradeSize);
#ifdef _SUPPORT_COMPONENT_UPGRADE_
    RS_BOOL ParseComponentData(RS_S8 *pUpgradeData, RS_U32 &u32UpgadeSize, unsigned char *saltKey, UpgradeConfigInfo *pUpgradeInfo);
    RS_VOID RemoteComponentUpgrade(RS_S8 *pUpgradeData, RS_U32 u32pgradeSize, unsigned char *saltKey);
#endif
    static RS_VOID *GenerateCRCThread(RS_VOID *pPara);
    static void *OnlineUpgradeProgressThread(void *pParam);

    PackChkRes _chkRes;
    UpgradeInfo _dlInfo;

    RS_U8 m_upgradeBitmap;
    RS_BOOL m_serverHaveNewVersion;
    RS_U32 m_checkServerUpgradeTimerId;
    int m_newGrade;
    std::string m_curVer;
    std::string m_newVer;
    std::map<std::string, std::string> m_mapLangTips;
#if defined(_SDK_NT98525_)
    bool m_isCHIP98528; 
#endif

private:
    Upgrade();
    ~Upgrade();

    static void *DlUpgradeRun(void *pContext);
    bool UpdateFirewareVersion(boost::shared_ptr<dlupgrade::UpgradeBase> &upgrConnect);
    bool DownloadUpgrade(boost::shared_ptr<dlupgrade::UpgradeBase> &upgrConnect);
    bool PushToQueue(boost::shared_ptr<dlUpgradeTask> &dltask);
    bool StartUpgrade(UpgrTaskType taskTy);
    bool CheckFirewareVersion(UpgrTaskType taskTy, dlupgrade::ChkVerResult &chkRes, std::string &localVersion,
                              std::string &packNewVersion, std::string &packName, int &newGrade,
                              std::map<std::string, std::string> &mapLangTips);
    static void UpdateVersionDetectRes(bool haveNewVersion, std::string curVer, std::string newVer, int Grade,
                                       std::map<std::string, std::string> mapLangTips);
#if defined(_SDK_NT98525_)
    bool isChipNT98528();
#endif
    modCommon::Mutex _chkMtx;
    modCommon::Condition<bool> _chkResCond;
    modCommon::Condition<bool> _cond;
    pthread_t _download_tid;
    bool _dl_stop;

    std::queue<boost::shared_ptr<dlUpgradeTask>> _dlUpgrQueue;
    modCommon::Mutex _queueMtx;

    std::string m_stFileName;
    GenerateCrcThreadInfo m_GenerateCrcThreadInfo[IPC_UPGRADE_PART_NEWPART];
    int m_UpgradeProcess; 

    unsigned long long m_u64ReqMemSize{};   
    void *m_pPhyAddr{}; 
    void *m_pVirAddr{}; 
    bool m_bUpgrading{}; 
};

#endif
