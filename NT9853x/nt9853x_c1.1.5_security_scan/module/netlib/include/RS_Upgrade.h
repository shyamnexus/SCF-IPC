/********************************************************

  Remote Upgrade
  mai 20110330

********************************************************/



#ifndef __RS_UPGRADE_H__
#define __RS_UPGRADE_H__

#include<vector>
#ifdef AVENTURA
#define PARA_INDEX_MAGIC  "Aventura"
#else
#define PARA_INDEX_MAGIC  "SecurEye"
#endif

 
#define GEN_NVR1104  "NVR0411"
#define GEN_NVR1108  "NVR0811"
#define GEN_N3004    "N3004"
#define GEN_N3008    "N3008"
#define GEN_N3016    "N3016"
#define GEN_N3032    "N3032"
#define GEN_N3104    "N3104"
#define GEN_N3208    "N3208"
#define GEN_N3216    "N3216"
#define GEN_N3316    "N3316"
#define GEN_N2004    "N2004"
#define GEN_N2008    "N2008"
#define GEN_N2104    "N2104"
#define GEN_N2208    "N2208"
#define GEN_N3332    "N3332"
#define GEN_N3232    "N3232"
#define GEN_N3016P   "N3016P"
#define GEN_N3032P   "N3032P"
#define GEN_N3104E   "N3104E"
#define GEN_N2108    "N2108"
#define GEN_N3316P   "N3316P"
#define GEN_N3332P   "N3332P"
#define GEN_N3132    "N3132"
#define GEN_N4XXX    "N4XXX"
#define GEN_N45XX    "N45XX"
#define GEN_N5016    "N5016"
#define GEN_N5016N   "N5016N"
#define GEN_N5032    "N5032"
#define GEN_N5032N   "N5032N"
#define GEN_N5008    "N5008"
#define GEN_N5008N   "N5008N"
#define GEN_N5208    "N5208"
#define GEN_N5208E   "N5208E"
#define GEN_N5208N   "N5208N"
#define GEN_N5208EN   "N5208EN"
#define GEN_N5104    "N5104"
#define GEN_N5104N   "N5104N"
#define GEN_N5316    "N5316"
#define GEN_N5316N   "N5316N"
#define GEN_N5004    "N5004"
#define GEN_N5004N   "N5004N"
#define GEN_N5316P   "N5316P"
#define GEN_N5316PN  "N5316PN"
#define GEN_N5332    "N5332"
#define GEN_N5332N   "N5332N"
#define GEN_N5332P   "N5332P"
#define GEN_N5332PN  "N5332PN"
#define GEN_N5216    "N5216"
#define GEN_N5216N   "N5216N"
#define GEN_N5016P   "N5016P"
#define GEN_N5016PN  "N5016PN"
#define GEN_N5032P   "N5032P"
#define GEN_N5032PN  "N5032PN"
#define GEN_N5064N   "N5064N"
#define GEN_N5232    "N5232"
#define GEN_N5232N   "N5232N"
#define GEN_N5432P   "N5432P"
#define GEN_N5432PN  "N5432PN"
#define GEN_N5464    "N5464"
#define GEN_N5464N   "N5464N"
#define GEN_N57XX    "N57XX"
#define GEN_N57XE    "N57XE"
#define GEN_N6208    "N6208"
#define GEN_N6104    "N6104"
#define GEN_N6008    "N6008"
#define GEN_N6004    "N6004"
#define GEN_N6708    "N6708"
#define GEN_N6816    "N6816"
#define GEN_D9904    "DVR9904"
#define GEN_D1104    "D1104"
#define GEN_D1108NR  "D1108NR"
#define GEN_D9908NR  "DVR9908NR"
#define GEN_D1008	 "D1008"
#define GEN_D1008NR	 "D1008NR"
#define GEN_D1004	 "D1004"
#define GEN_D1104NR	 "D1104NR"
#define GEN_D1116NR	 "D1116NR"
#define GEN_D1032NR	 "D1032NR"
#define GEN_D970420D "TV-D1004"
#define GEN_D9708170 "TV-D1008"
#define GEN_D1016NR  "D1016NR"
#define GEN_D1004NR  "D1004NR"
#define GEN_D9916NR  "DVR9916NR"
#define GEN_D1108	 "D1108"
#define GEN_D1116	 "D1116"
#define GEN_D1124	 "D1124"
#define GEN_D1132NR	 "D1132NR"
#define GEN_D2108NR	 "D2108NR"
#define GEN_D2104NR	 "D2104NR"
#define GEN_D2116NR	 "D2116NR"
#define GEN_D2108	 "D2108"
#define GEN_D2104	 "D2104"
#define GEN_H1104W "H1104W"
#define GEN_H2106 	 "H2106"
#define GEN_D3108NR	 "D3108NR"
#define GEN_D3104NR	 "D3104NR"
#define GEN_D3116NR	 "D3116NR"
#define GEN_D4108NR	 "D4108NR"
#define GEN_D4116NR	 "D4116NR"
#define GEN_D4104NR	 "D4104NR"
#define GEN_N19AX	 "N19AX"
#define GEN_D4004NR	 "D4004NR"
#define GEN_D4008NR	 "D4008NR"
#define GEN_D4016NR	 "D4016NR"
#define GEN_D3208NR	 "D3208NR"
#define GEN_H4504NR	 "H4504NR"
#define GEN_H4508NR	 "H4508NR"
#define GEN_D3204NR	 "D3204NR"
#define GEN_H45XX    "H45XX"
#define GEN_D4132NR	 "D4132NR"
#define GEN_D4504NR	 "D4504NR"
#define GEN_D4508NR	 "D4508NR"
#define GEN_H3004    "H3004"
#define GEN_D5108NR  "D5108NR"
#define GEN_D5116NR  "D5116NR"
#define GEN_D5104NR  "D5104NR"
#define GEN_D7108NR  "D7108NR"
#define GEN_D7104NR  "D7104NR"
#define GEN_D8116NR  "D8116NR"

#define GEN_D8108NR  "D8108NR"
#define GEN_D8104NR  "D8104NR"
#define GEN_N7XXX    "N7XXX"
#define GEN_H7004    "H7004"
#define GEN_D8004NR	 "D8004NR"
#define GEN_D8008NR	 "D8008NR"
#define GEN_D8016NR	 "D8016NR"
#define GEN_N8XXX    "N8XXX"
#define GEN_D7208NR  "D7208NR"
#define GEN_D7116NR  "D7116NR"
#define GEN_N73XX  "N73XX"
#define GEN_N8708    "N8708"
#define GEN_D8X08  "D3312X"
#define GEN_N88X  "N88X"
#define GEN_N88SX    "N88SX"
#define GEN_D8132NR  "D8132NR"
#define GEN_D8216NR  "D8216NR"
#define GEN_D8708NR  "D8708NR"
#define GEN_D8716NR  "D8716NR"
#define GEN_D7708NR  "D7708NR"
#define GEN_N63XX  "N63XX"

 
#define UPGRADE_MEMORYMAP_MAGIC 0xaa5555aa
#define UMM_STRUCT_VERSION      0x00000001

 
#define SOFTWARE_VERSION_LEN        7 
#define MAX_DEVICENAME_LEN 128


 
#define UB_BOOT_BIT             (0x1<<0)
#define UB_KERNEL_BIT           (0x1<<1)
#define UB_ROOTFS_BIT           (0x1<<2)
#define UB_APP_BIT              (0x1<<3)
#define UB_BOOT_SLAVE_BIT       (0x1<<4)
#define UB_KERNEL_SLAVE_BIT     (0x1<<5)
#define UB_ROOTFS_SLAVE_BIT     (0x1<<6)
#define UB_LOGO_BIT             (0x1<<7)
#define UB_WWW_BIT              (0x1<<8)
#define UB_FPGA_BIT             (0x1<<9)

#if defined(CHIP_PLATFORM_NT9863X)
#define MAX_FDT_NUMBER 20
#else
#define MAX_FDT_NUMBER 10
#endif

 
typedef enum _UPGRADE_PART_E
{
	UPGRADE_PART_ENVAR = 0,
	UPGRADE_PART_PARACLR,
	UPGRADE_PART_UBOOT,
	UPGRADE_PART_KERNEL,
	UPGRADE_PART_ROOTFS,
	UPGRADE_PART_APP,// 5
	UPGRADE_PART_LOGO,
	UPGRADE_PART_WWW,
	UPGRADE_PART_FPGA,
    UPGRADE_PART_AGENT,
    UPGRADE_PART_ROUTER,// 10
    UPGRADE_PART_LOADER,
    UPGRADE_PART_FDT,
    UPGRADE_PART_ATF,
	UPGRADE_PART_GPT,
    UPGRADE_PART_IDBLOCK,
    UPGRADE_PART_TRUST,
    UPGRADE_PART_IDBLOCK_BACK,
    UPGRADE_PART_UBOOT_BACK,
    UPGRADE_PART_EPROOTFS,
	UPGRADE_PART_NEWPART
}UPGRADE_PART_E;


typedef struct _upgradefileheaderentry_{
    /*                     ，              ，
        4    */
    char version[(SOFTWARE_VERSION_LEN + 1 + 3) / 4 * 4];
    unsigned long start; 
    unsigned long len; 
}upgradefileheaderentry_t;

typedef struct _upgradefileheader_{
    unsigned long magic; 
    unsigned long crc; 
    unsigned long version; 
    upgradefileheaderentry_t boot;
    upgradefileheaderentry_t kernel;
    upgradefileheaderentry_t rootfs;
    upgradefileheaderentry_t app;
    upgradefileheaderentry_t slave_boot;
    upgradefileheaderentry_t slave_kernel;
    upgradefileheaderentry_t slave_rootfs;
    upgradefileheaderentry_t logo;
}upgradefileheader_t;

typedef struct _Newupgradefileheader_{
    unsigned long magic; 
    unsigned long crc; 
	unsigned short version; 
	unsigned short Language_flag; /*1:CHINESE ONLY 0:MLANG */ 
    upgradefileheaderentry_t boot;
    upgradefileheaderentry_t kernel;
    upgradefileheaderentry_t rootfs;
    upgradefileheaderentry_t app;
    upgradefileheaderentry_t slave_boot;
    upgradefileheaderentry_t slave_kernel;
    upgradefileheaderentry_t slave_rootfs;
    upgradefileheaderentry_t logo;
    upgradefileheaderentry_t www;
}Newupgradefileheader_t;


typedef struct _FpgaNewupgradefileheader_{
    unsigned long magic; 
    unsigned long crc; 
	unsigned short version; 
	unsigned short Language_flag; /*1:CHINESE ONLY 0:MLANG */ 
    upgradefileheaderentry_t boot;
    upgradefileheaderentry_t kernel;
    upgradefileheaderentry_t rootfs;
    upgradefileheaderentry_t app;
    upgradefileheaderentry_t slave_boot;
    upgradefileheaderentry_t slave_kernel;
    upgradefileheaderentry_t slave_rootfs;
    upgradefileheaderentry_t logo;
    upgradefileheaderentry_t www;
    upgradefileheaderentry_t fpga; 
}FpgaNewupgradefileheader_t;

typedef struct {
	unsigned int StructSize;
	char DeviceType[MAX_DEVICENAME_LEN];
}RS_UpgradeExtInfo_t;

typedef struct {
	upgradefileheader_t UpGradeHead;
	RS_UpgradeExtInfo_t UpgradeExtInfo;
}RS_UpgradeFileHeader_t;

typedef struct {
	Newupgradefileheader_t NewUpGradeHead;
	RS_UpgradeExtInfo_t UpgradeExtInfo;
}RS_NewUpgradeFileHeader_t;


typedef struct {
	FpgaNewupgradefileheader_t FpgaNewUpGradeHead;
	RS_UpgradeExtInfo_t UpgradeExtInfo;
	char reserver[48];
}RS_FpgaNewUpgradeFileHeader_t;

typedef struct {
    unsigned char flag;                  
    unsigned char charpercent;            
    unsigned char charfinishflg;          
}UG_WriteFlashProgress_s;

/***************************************
 * new upgrade mode 
 * add by zy 20140214
 * *************************************/

typedef struct _NewMode_upgradefileheaderentry_{
    /*                     ，              ，
        4    */
    char version[(SOFTWARE_VERSION_LEN + 1 + 3) / 4 * 4];
    unsigned int bufStart; 
    unsigned int bufLen; 
	unsigned int partname;  
	unsigned int partStart;  
	unsigned int partLen;  
    unsigned int loaderStart;
    unsigned int loaderLen;
	char version_ex[24];  
    char reserve[32];  
}NewMode_upgradefileheaderentry_t;

typedef struct _NewMode_upgradefileheader_{
	unsigned int upgradeTag;  
    unsigned int crc; 
    unsigned short version; 
	unsigned short Language_flag; /*1:CHINESE ONLY 0:MLANG */ 
	int partnum;   
	char aPacketPreFix[64];  
	unsigned char SensorID; 
	unsigned char BoardID; 
	unsigned char ChipType; 
    char ForceUpgrade;   
    unsigned int SensorTable[2]; 
	unsigned int  u32Customer;   
	
	unsigned int u32SensorList[4];/*support sensor list, max: 128 */ 
	char privateTag;
    char reserver[11];  
    char ciperVer[4];
    unsigned char saltkey[16];
}NewMode_upgradefileheader_t;

typedef struct _KeyParamSet_
{
    unsigned int ParamTypes;     
    char MainBoardName[16];		 
	char ProductType[64];		 
	char DeviceType[32];    	 
	char DeviceName[32];    	 
	char CustomType[32];		 
	char FunctionCode[8];		 
    char KeyParams[556];    
}KeyParamSet_t;

typedef struct {
	NewMode_upgradefileheader_t UpGradeHead;
	RS_UpgradeExtInfo_t UpgradeExtInfo;
}RSNewMode_UpgradeFileHeader_t;


typedef struct
{
    char version[16];       
    char type[16];          
    char source[16];        
    unsigned int fileSize;  
    char upgradeName[256];   
    char downUrl[256];      
    char *message;          
    std::vector<char *> vec_p2p_id;
    char *source_condition; 
	char reserved[4];
}Lorex_HttpUpgrade_Args;


typedef struct _fdt_t
{
	unsigned int number;     
	unsigned int start[MAX_FDT_NUMBER];  
	unsigned int len[MAX_FDT_NUMBER];    
	char boardid[MAX_FDT_NUMBER][20];    
}fdt_t;

 
typedef struct
{
    int structsize; 
    int channelNo;  
    char status;    
    char progress;  
    char reserved[6];
}RS_UGIpcRsp_t;

 
typedef enum
{
    Stat_VerErr     = -3, 
    Stat_CheckErr   = -2, 
    Stat_Failed     = -1, 
    Stat_Inprogress = 0,
    Stat_Success    = 1 
}RS_UGIpcStatus_e;

typedef enum _upgrade_fw_e_
{
	FW_DONOT_NEED       = -1,
	FW_DISCONNECTED     = 0, 
	FW_DOWNLOADING      = 1, 
	FW_MD5_NOT_MATCHED  = 2, 
	FW_DEV_REBOOT       = 3  
}RS_UGFireware_E;

#endif
