/********************************************************
  File name: commondef.h
  Author:wz gx
  Date: 2014/11/28
  Description:      
********************************************************/

#ifndef _COMMON_DEF_H_
#define _COMMON_DEF_H_
#include "commonenum.h"
#include "commontype.h"
#ifdef __cplusplus
#if __cplusplus
extern "C"{
#endif
#endif /* __cplusplus */

#define RS_SUCCESS    0
#define RS_FAILURE  (-1)

#define HTTP_API_VERSION_KEY   "http_api_version"	 
#define HTTP_API_VERSION_VALUE   "V1.0" 
#define MAX_USER_NUM           7                 

#define COMM_NAME_LENGTH 128
#ifndef SHA256_CIPHER_LEN
#define SHA256_CIPHER_LEN	(32)
#endif

#ifndef WRITE_BLOCK_SIZE
#define WRITE_BLOCK_SIZE 128*1024
#endif

#if defined(_SDK_MEM_512M_) || defined(_SDK_MEM_1024M_)
	#define NORMAL_THREAD_STACK_SIZE (1024*2048)
#else
	#define NORMAL_THREAD_STACK_SIZE (1024*1536)
#endif

#if defined(_SUPPORT_THERMAL_)
#define MAX_OPTICAL_CHN_NUM     1
#define MAX_THERMAL_CHN_NUM     1
#define MAX_CHN_NUM             (MAX_OPTICAL_CHN_NUM + MAX_THERMAL_CHN_NUM)
#elif defined(__PLATFORM_MTK_SSC369G__) || defined(_SDK_NT98539_)
#define MAX_CHN_NUM             4
#else
#define MAX_CHN_NUM             1
#endif

#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_MTK_SSC379G__)
	#if defined(_SDK_SC30KD_64M_)
		#define RS_BUFFER_INIT_SIZE 	1024*1024*3
	#elif defined(_SDK_SC339G_128M_) || defined(_SDK_SC369G_128M_) || defined(__PLATFORM_MTK_SSC379G__)
		#define RS_BUFFER_INIT_SIZE 	1024*1024*18
	#elif defined(_SDK_SC338Q_64M_)
		#define RS_BUFFER_INIT_SIZE 	1024*1024*5
	#else
		#define RS_BUFFER_INIT_SIZE 	1024*1024*7
	#endif
#elif defined(__PLATFORM_MTK_SSC327DE__)
	#define RS_BUFFER_INIT_SIZE 	(1024*1024*3+512*1024)
#elif defined(__PLATFORM_MTK_SSC335X__)
	#define RS_BUFFER_INIT_SIZE 	1024*(1024+512)
#elif defined(__PLATFORM_NT9852X__)
#ifdef _SDK_NT98525_
	#define RS_BUFFER_INIT_SIZE 	1024*1024*5
#else
	#define RS_BUFFER_INIT_SIZE 	1024*1024*7
#endif
#elif defined(__PLATFORM_X620__)
	#define RS_BUFFER_INIT_SIZE 	1024*1024*10
#elif defined(__PLATFORM_NT9856X__)
	#define RS_BUFFER_INIT_SIZE 	1024*1024*2
#elif defined(_SDK_NT98538_)
	#define RS_BUFFER_INIT_SIZE 	1024*1024*5
#elif defined(_SDK_NT98539_) || defined(_SDK_NT98539_E8G_)
	#define RS_BUFFER_INIT_SIZE 	1024*1024*18
#endif

#define CONFIG_PATH				"/mnt/config"        
#define PARAM_BLOCK				"/dev/mtdblock5"  
#define P2P_BLOCK				"/dev/mtdblock6"  
#define LOG_BLOCK				"/dev/mtdblock7"  
#define SYSTEM_PATH				""
#define SYS_SBIN_PATH			"/sbin"
#define SYS_DHV6_PATH           "/mnt/dhcpv6"
#if defined(_SDK_SC335X_16M_)
#define CACERT_PATH             "/plugs/335_file/setting/cacert.pem"
#else
#define CACERT_PATH             "/mnt/setting/cacert.pem"
#endif

#define IEEE8021x_CACERT_PATH		"/etc/ppp/ca.pem"
#define IEEE8021x_CLIENTCERT_PATH	"/etc/ppp/client.pem"
#define IEEE8021x_CLIENTKEY_PATH	"/etc/ppp/client.key"

#define MAX_OSD_NUM            	11

#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_AX620__) || defined(__PLATFORM_NT9853X__)
#define MAX_COVER_NUM          	6                 
#else
#define MAX_COVER_NUM          	4                 
#endif
#define MAX_ALARMIO_GROUPNUM    2                
#define MAX_MOSAIC_NUM			2				 
#define MAX_IPFILTER_NUM       	16                
#define MOTION_VBLOCK          	30                
#define MOTION_HBLOCK          	44                
#define MAX_PARAMETER_NUM	   	64                
#define MAX_HDD_NUM            	1                 
#define DEFAULT_FRAME_NUM      	30                
#define MAX_PARAMETER_NUM_EX   	128                
#define ONVIF_ALARM_PORT       	3702
#define MAX_FPS_ON_OV4689_4M   	15                
#define MAX_PUSH_NUM         	10                
#define MAX_FIREDETECTION_AREA_NUM 8              
#define MAX_MEASUREMENT_RULE_NUM 20               
#define MAX_IP_LIMIT_NUM  		64         		  
#define BLOCK_SIZE_4K 			4096

#define MAX_RULES_NUM 4			 
#define PEA_LINE_RULE_POINTS 8    // 2015.11.19
#define PEA_AREA_RULE_POINTS 8	  // 2015.11.24
#define OSC_RULE_POINTS 8		      // 2015.11.24
#define HD_RULE_POINTS 4		      // 2016.03.09
#define FD_RULE_POINTS 4		      	// 2016.03.09
#define CC_RULE_POINTS 8		      // 2016.03.09
#define HM_RULE_POINTS 4		 	//hzj
#define CD_RULE_POINTS 8		 	//hzj
#define QD_RULE_POINTS 8		 	//hzj
#define LPD_RULE_POINTS 8		 	//hzj
#define INTRUSION_RULE_POINTS 8	 
#define REGIONENTRANCE_RULE_POINTS 8	 
#define REGIONEXITING_RULE_POINTS 8	 

 
#define DISPLAY_TRACK_MAX  6   
#define MAX_FILE_NAME_LEN  256
#define PTZ_SCHEDULE_NUM 6

#define KEY_USED_MAGIC "USEDKEYPARA"  
#define FUNCCODE_USED_MAGIC "USEDFC"  
#define CUSTOM_USED_MAGIC "CUMTYP"  

#ifdef _SUPPORT_PARAM_ENCRYPTION_
#define EXPARA_INDEX_MAGIC  "IpcExportParam"  //PARA_INDEX_MAGIC
#define ParamEncryptType ParamType_EncryptCompress /*ParamType_e*/
#elif defined(_SUPPORT_PARAM_COMPRESS_)
#define ParamEncryptType ParamType_Compress /*ParamType_e*/
#else
#define ParamEncryptType ParamType_NO/*ParamType_e*/
#endif

#define FUNCTION_USE_MAGIC 0X52534650

#if defined(__PLATFORM_MTK_SSC379G__) && defined(_SUPPORT_THERMAL_)
#define LANGUAGE_MASK 0x1201d8d3
#else
#define LANGUAGE_MASK 0x1201dcd2
#endif
#define LANGUAGE_MASK_EX 0x1

#define KeyParamVerNo 5


#define USE_OPTIMIZED_IMAGECACHE


//#define SUPPORT_AUXILIARY_WINDOW_ENCODE

#if defined(__PLATFORM_MTK_SSC335X__)
	#define MAX_SNAP_FILE_SIZE  128*1024
	#define MAX_SNAP_DIR_SIZE   "size=512K"
#elif defined(__PLATFORM_MTK_SSC327DE__)
	#define MAX_SNAP_FILE_SIZE  512*1024
	#define MAX_SNAP_DIR_SIZE   "size=2048K"
#elif defined(__PLATFORM_MTK_SSC329Q__) || defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC369G__) || \
      defined(__PLATFORM_MTK_SSC379G__) || defined(__PLATFORM_NT9853X__)
	#if defined(_SDK_SC30KD_64M_) || defined(_SDK_SC338Q_64M_)
		#define MAX_SNAP_FILE_SIZE  512*1024
		#define MAX_SNAP_DIR_SIZE   "size=2048K"
	#else
		#define MAX_SNAP_FILE_SIZE  1024*1024
		#define MAX_SNAP_DIR_SIZE   "size=4096K"
	#endif
#else
	#define MAX_SNAP_FILE_SIZE  2*1024*1024
	#define MAX_SNAP_DIR_SIZE   "size=2048K"
#endif
    
#define PICTURE_WRITE_BUFFER    MAX_SNAP_FILE_SIZE
#define SNAP_MAX_CACHE         	3                

#ifndef __RS_DOME__
#define NOT_SUPPORT_CVBS            /* support video out, e.x.  Analog signal output */
#endif

#ifdef SUPPORT_MULITEDITABLE_OSD
#define EDITABLE_OSD_NUM	4
#else
#define EDITABLE_OSD_NUM	1
#endif

//#define SUPPORT_LOG_JSON_FORMAT       /* new log, json storage */

#if defined(_SDK_SC327DE_128M_) || defined(__PLATFORM_MTK_SSC379G__) 	|| \
    defined(__PLATFORM_MTK_SSC339G__)  || defined(_SDK_SC335X_128M_) || \
    defined(_SDK_NT98528_) || defined(_SDK_NT98529_) || defined(_SDK_NT98525_) || \
    defined(__PLATFORM_MTK_SSC369G__) || defined(_SDK_SC335X_16M_) || defined(__PLATFORM_NT9856X__)
#define SUPPORT_PWM_IRLED_CONTROL        
#endif

#define NEW_IE
#define MINI_HTTP_SERVER
#ifdef _SUPPORT_CLOUDSTORAGE_
#define CLOUDSTORAGEV2
#define SUPPORT_DROPBOX
#define DROPBOX_DEBUG_INFO
#endif

#define SEND_PACK_LEN   1008
#define ADEC_FILE_NAME  "/mnt/g711a.wav"
#define MAX_AUDIOLIST_NUM 8		 
#define USEING_SYSTEMSERVER
#define GMT_MAX 34

#ifdef _SUPPORT_NETHDD_
#define MAX_NETHDD_NR 8      
#define MAX_REC_HDD_NUM	(MAX_HDD_NUM+MAX_NETHDD_NR)
#else
#define MAX_NETHDD_NR 0
#define MAX_REC_HDD_NUM    MAX_HDD_NUM
#endif

#define MAX_NASMOUNT_GB 	(8192)
/*
 
 
  */
#define RESET_VB_BY_VI_RES_CHANGED       

#ifndef MIN
#define MIN(x,y) ((x) < (y) ? (x) : (y))
#endif
#ifndef ABS
#define ABS(x)  ((x) < 0 ? (-(x)) : (x))
#endif

 
#ifndef ALIGN
#define ALIGN(x, a)     ((a) * (((x) / (a))))
#endif

 
#ifndef ALIGN_UP
#define ALIGN_UP(x, a)      ((((x) + ((a) - 1)) / (a)) * (a))
#endif

 
#define VALID_PORT(port)    ((port > 1) && (port < 65535))

 
#define TimeTypeSwitch(pSrc, pDst) \
do {                            \
    (pDst)->year   = (pSrc)->year;    \
    (pDst)->month  = (pSrc)->month;   \
    (pDst)->day    = (pSrc)->day;     \
    (pDst)->hour   = (pSrc)->hour;    \
    (pDst)->minute = (pSrc)->minute;  \
    (pDst)->second = (pSrc)->second;  \
} while (0)

const int TimeZoneOffsetSec[GMT_MAX] = 
{
    -43200, -39600, -36000, -32400, -28800,
    -25200, -21600, -18000, -16200, -14400,
    -12600, -10800, -7200, -3600, 0,
    3600, 7200, 10800, 12600, 14400,
    16200, 18000, 19800, 20700, 21600,
    23400, 25200, 28800, 32400, 34200,
    36000, 39600, 43200, 46800,
};


 
#define RECORDTIME_TO_RECTIME( stRecTime, stRecordTime) \
	do \
	{ \
		stRecTime.s32Year	= stRecordTime.year  ; \
		stRecTime.s32Month	= stRecordTime.month ; \
		stRecTime.s32Day	= stRecordTime.day   ; \
		stRecTime.s32Hour	= stRecordTime.hour  ; \
		stRecTime.s32Min	= stRecordTime.minute; \
		stRecTime.s32Sec	= stRecordTime.second; \
	}while(0)

#define RECTIME_TO_RECORDTIME(stRecordTime, stRecTime) \
	do \
	{ \
		stRecordTime.year  	= stRecTime.s32Year	; \
		stRecordTime.month 	= stRecTime.s32Month; \
		stRecordTime.day   	= stRecTime.s32Day	; \
		stRecordTime.hour  	= stRecTime.s32Hour	; \
		stRecordTime.minute	= stRecTime.s32Min	; \
		stRecordTime.second	= stRecTime.s32Sec	; \
	}while(0)

/***********************************************************
 
 
************************************************************/
#define VALID_YEAR(year) (year <= 37)
#define VALID_MONTH(month) ((month >= 1) && (month <= 12))
#define VALID_DAY(day) ((day >= 1) && (day <= 31))
#define VALID_HOUR(hour) (hour <= 23)
#define VALID_MINUTE(minute) (minute <= 59)
#define VALID_SECOND(second) (second <= 59)

/***********************************************************
 
 
************************************************************/
#define TRY_EVALUATE_POINTER(pointer, value) do{\
			if(pointer)\
			{\
				*(pointer) = value;\
			}\
		}while(0)

#define ISP_MIPI_DEV_PATH			"/dev/hi_mipi"
#define ISP_SENSOR_INI_FILE_PATH	"./configs/"

#define MAX_DUALTALK_BUF_NUM        3
#define AUDIO_AI_DEV				0
#define AUDIO_AI_DEV_TALK           0
#define AUDIO_AO_DEV_TALK		    0
#define INNER_ACODEC_FILE_PATH		"/dev/acodec"

#define MAX_AUDIO_NUM				1
#define BIG_DVRFS_BLOCK_SIZE		(512*1024)
#define SMALL_DVRFS_BLOCK_SIZE		(128*1024)
#define TALK_DVRFS_ENC_BLOCK_SIZE	(128*1024)       
#define DUAL_TALK_FRAME_POOL        1024
#define MAX_AUDIO_BUFFER_SIZE         90
#define MAX_MAINBOARD_NUM            256
#define PARAMTER_PAGE_NAME           "ipcParamPage"

#define CONFIG_CTRL_IFACE_DIR "/var/run/wpa_supplicant"
#define CONFIG_CTRL_IFACE_CLIENT_DIR "/tmp"
#define CONFIG_CTRL_IFACE_CLIENT_PREFIX "wpa_ctrl_"

#if defined(__PLATFORM_MTK_SSC379G__) || defined(__PLATFORM_MTK_SSC327DE__) || \
	defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC335X__)  || \
	defined(__PLATFORM_AX620__) || defined(__PLATFORM_MTK_SSC369G__) || \
    defined(__PLATFORM_NT9856X__) || defined(__PLATFORM_NT9853X__)
	#define EXTEND_MOUNT_DIR "/tmp/share"
#else
	#define EXTEND_MOUNT_DIR "/share"
#endif

#ifdef _SUPPORT_HLS_STREAM_
#define HLS_RS_BUFFER 1
#endif

#define GCM_KEY_LEN 32

/* device code */
#define RSIPC_DEVICE_CODE   0x52530406000D0000LLU

 
#define RSIPC_FUNCTION_VERSION   "1.2.1"

#if !defined(_SDK_SC339G_128M_) && !defined(_SDK_SC30KQ_128M_) && !defined(__PLATFORM_NT9852X__) && \
    !defined(__PLATFORM_NT9856X__) && !defined(__PLATFORM_MTK_SSC369G__) && \
    !(defined(_SDK_SC379G_128M_) && defined(__RS_DOME__)) && !defined(__PLATFORM_NT9853X__)
#define NOT_SUPPORT_LPD_ENHANCE  
#endif

#ifdef _SUPPORT_RSP2P_
#define RSP2P_LOG_PATH "/tmp/rsp2p_agent"
#endif

#ifndef _SUPPORT_CORELIB_RTSP_
#define ONVIF_OVER_HTTP
#endif

#define SUPPORT_FACTORYCONFIG_TOKEN 

#if defined(__PLATFORM_NT9852X__)
	#define LOREX_SOFTWARE_VISION "00007"
#elif defined(_SDK_SC338Q_64M_)
	#define LOREX_SOFTWARE_VISION "00005"
#endif

#define PASSTHOUGH_SID "passthough_sid_0xfea0"
#define MULTICASTADDR "239.255.255.255"
#define USER_CONFIG "admin"
#define DDNS_ADDR "125.89.62.181"
#define EASYSTRING_6 "123456"
#define EASYSTRING_8 "12345678"
// #define
// #define

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif

#endif
