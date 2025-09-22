/************************************************************

    FileName: hddmanage.h
    Author:        Version :          Date:
    yunhongyang yyhfly2008@126.com
    Description:
    Version:
    Function List:
    1.  、U 、eSATA、SD           
    History:
    <author>  <time>   <version >   <desc>
************************************************************/

#ifndef __HDDMANAGE_H__
#define __HDDMANAGE_H__

#include <sys/vfs.h>
#include "rslock.h"
#include <list>
#include "commonfunc.h"
#ifndef USE_IOSERVICE_POOL
#include <hl/net_driver.h>
#endif
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/io_service.hpp>

#define EXT4_PARTITION_SIZE (1 * 1024 * 1024 * 1024LL)     
#define EXT4_PARTITION_MAX_SIZE (4 * 1024 * 1024 * 1024LL) 

#define MAX_USBHDD_SIZE (900 * 1024LL)
#define MAX_HDDDEVNAME_LEN 80  

#define HDD_FORMAT_STATE_IDLE 0
#define HDD_FORMAT_STATE_FORMATTING 1
#define HDD_FORMAT_STATE_COMPLETED 2

#if defined(__PLATFORM_MTK_SSC327DE__) || defined(__PLATFORM_MTK_SSC335X__) || \
    defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_AX620__) || \
    defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_MTK_SSC379G__) || \
    defined(__PLATFORM_NT9856X__) || defined(__PLATFORM_NT9853X__)
#define DEVICE_SDCARD_PATH "/dev/mmcblk0"
#define DEVICE_SDCARD_NAME "/dev/mmcblk0p1"
#else
#define DEVICE_SDCARD_PATH "/dev/mmcblk1"
#define DEVICE_SDCARD_NAME "/dev/mmcblk1p1"
#endif

typedef struct _Format_Hdd_Type_Num_S
{
    int hdd_typed;
    int hdd_id;
} Hdd_Type_Num_S;

typedef enum _HDD_FORMAT_REASON_E
{
    HFRS_NORMAL,
    HFRS_SIZECHANGE,
    HFRS_SIZEBIG,   
    HFRS_SIZESMALL, 
    HFRS_REASON_ALL
} HDD_FORMAT_REASON_E;

typedef enum _HDD_STATE_E
{
    HDDS_NONE = 0,
    HDDS_UNFORMAT,
    HDDS_OK,
    HDDS_FULL,
    HDDS_RDONLY,
    HDDS_BAD,
    HDDS_CONNECTING,
    HDDS_OFFLINE,
    HDDS_MULTIDEV,
    HDDS_OVERSIZE,
    HDDS_DBUPGRADE = 15, 
    HDDS_FORMATTING,
} HDD_STATE_E;

typedef enum _HDD_FORMAT_RESULT_E
{
    HFR_OK,           
    HFR_INVALIDPARA,  
    HFR_NOEXIST,      
    HFR_HWERROR,      
    HFR_FAILED        
} HDD_FORMAT_RESULT_E;

typedef struct _hddinfo_
{
    RS_S8 DevName[MAX_HDDDEVNAME_LEN];  
    RS_S8 Ext2PartitionDevName[MAX_HDDDEVNAME_LEN];
    RS_S8 RawPartitionDevName[MAX_HDDDEVNAME_LEN];
    RS_S8 Ext2MountDir[MAX_HDDDEVNAME_LEN];
    RS_S8 model[40];
    RS_S8 fw_rev[8];
    RS_S8 serial_no[20];
    RS_U32 TotalSize; /*MByte*/
    RS_U32 FreeSize;
    RS_U32 GroupNr;
    HDD_STATE_E status;
    RS_BOOL exist;
    RS_BOOL active;
} hddinfo_t;

typedef struct _HDD_FORMAT_PARAM_S
{
    RS_U32 HddBitmap;                
    HDD_FORMAT_RESULT_E Result[32];  
    void *UserInfo;
    void *data;
    RS_U8 ActiveHdd;  
    RS_U8 State;      
    RS_U8 Percent;    
    RS_U8 HddType;
} HDD_FORMAT_PARAM_S;

typedef struct _hddmanage_
{
    unsigned int Redundancy;         
    unsigned char OverWriteMode;     
    unsigned char OverWrite;         
    unsigned short OverWritePeriod;  
    unsigned char reserve1[8];
} hddmanage_t;
#define EXTEND_HDD_PARTITION
#define USB_DEV_NAME "/dev/udisksd"
#define ESATA_DEV_NAME "/dev/sd"
#define USB_MOUNT_DIR "/dev/rsdev/usb"
#define ESATA_MOUNT_DIR "/dev/rsdev/esata"

#define DEV_NAME(type) \
    ((type) == 0) ? USB_DEV_NAME : ESATA_DEV_NAME

#define MOUNT_DIR(type) \
    ((type) == 0) ? USB_MOUNT_DIR : ESATA_MOUNT_DIR

#define MAX_PART_NR 10

#define PRINT_NR 4
#define MOUNT_DIR_NR (PRINT_NR + 1)


#define MAX_USB_NR 4

#define MAX_ESATA_NR 0
#define ESATA_INIT \
    {              \
    }

#define MAX_DEV_NR (MAX_USB_NR > MAX_ESATA_NR ? MAX_USB_NR : MAX_ESATA_NR)

typedef std::list<Hdd_Type_Num_S> hddlist;

typedef enum _MOBLIEDEV_TYPE_E
{
    USB_MOBILE_DEV,
    ESATA_MOBILE_DEV,
    INVALID_MOBILE_DEV
} MOBIEDEV_TYPE_E;

typedef struct _mobiledev_name_t
{
    RS_S8 type;
    RS_S8 major;
    RS_S8 minor;
    RS_S8 Name;
} mobiledev_name_t;

typedef struct _mobiledev_info_t
{
    RS_U64 TotalSize; /*MByte*/
    RS_U64 FreeSize;
    RS_S32 FsType;
    RS_S8 Formatted;
} mobiledev_info_t;

typedef struct _UI_MOBILEDEV_PART_S
{
    mobiledev_name_t MainInx;
    mobiledev_info_t Info;
} UI_MOBILEDEV_PART_S;

#ifndef USE_IOSERVICE_POOL
	struct _ipc_update_hdd_service_;
	typedef ho::net_service2<_ipc_update_hdd_service_> updateHddService;
#endif

class CHddManage
{
private:
    static void *HddManageThread(void *p);

    static CHddManage *m_pInstance;
    pthread_mutex_t m_HddLock;
    pthread_mutex_t m_HddInfoLock;
    pthread_mutex_t m_HddFormatFlagLock;
    hddinfo_t m_HddInfo[MAX_REC_HDD_NUM];
    RS_S32 m_ValidHdd;  
    RS_S8 m_aMountStat[(MAX_USB_NR + MAX_ESATA_NR) * MOUNT_DIR_NR];
    RS_BOOL m_bHddFormat;
    RS_BOOL m_bRfsInit;
    RS_S32 m_s32EncoderBytesPerSec;

public:
    static CHddManage* Instance();
    CHddManage();
    ~CHddManage();

    RS_U8 m_HDDFormatPercent; 
    RS_BOOL m_HDDSFreeSizeLimits;

    RS_BOOL ProbeHardDiskForUdev(RS_S32 HddId, char *ps8DevName = NULL, char *ps8Ext2Name = NULL);
    void GetPartitionDevName(const RS_S8 *hdddev, RS_S8 *ext2, int ext2_sz);
    void GetRawPartitionDevName(const RS_S8 *hdddev, RS_S8 *ext2, int ext2_sz);
    void SetHddLocked(bool b);
    RS_S32 UpdateHddStatus();
    RS_BOOL GetHddStateInfo(RS_S32 HddId, HDD_STATE_E *pState,
                            RS_U64 *pTotalSize, RS_U64 *pTotalTime, RS_U64 *pFreeSpace, RS_U64 *pFreeTime, RS_S32 *pactive = NULL);
    RS_VOID SetSDStatus(HDD_STATE_E enStatus); 
    RS_S32 GetValidHddNum();
    RS_S32 GetDiskIdentity(RS_S32 HddId, RS_S8 model[40], RS_S8 fw_rev[8], RS_S8 serial_no[20]);
    RS_S32 FormatHddThreadBody(RS_VOID *para);
    RS_BOOL CheckSdCard();
    RS_S32 RemoveHdd();
    RS_S32 RemoveAllDisk();
    RS_S32 CheckDiskPart(char *partname, char *mountdir, int length);
    RS_S32 InitHddManage();
    void InitHddManageThread();
    RS_BOOL GetHddState(HDD_STATE_E *pState);

    RS_BOOL ProbeDVDDisk();
    RS_S32 MobileDevFormatBody(mobiledev_name_t *pName);
    RS_S32 GetMobileDevInfo(UI_MOBILEDEV_PART_S *pPartInfo);
    RS_BOOL ProbeUsbDiskForUdev(RS_S8 (*pDev)[MAX_PART_NR], RS_S32 *pDevNr);
    RS_BOOL ProbeeSATADiskForUdev(RS_S8 (*pDev)[MAX_PART_NR], RS_S32 *pDevNr);
    RS_S32 getMobileDevPartInfo(mobiledev_name_t *pName, mobiledev_info_t *pInfo);
    RS_S32 UmountAllMobileDev();
    RS_S32 UmountMobileDev(mobiledev_name_t *pName);
    RS_VOID SetFormatFlag(RS_BOOL bFormating);
    RS_BOOL GetFormatFlag();
    RS_U64 GetHddSize(RS_S32 s32HddId);
    hddinfo_t *GetHddInfo() { return m_HddInfo; }
    RS_S32 GetMaxHddNum();
    // RS_S32 getEncoderPerSec()const {return m_s32EncoderBytesPerSec;}
    RS_BOOL IsDiskRecording(const RS_U8 &u8HddId);
    hddinfo_t &getHddinfoSt(RS_S32 hddidex)
    {
        return m_HddInfo[hddidex];
    }
};

#endif /*__HDDMANAGE_H__*/
