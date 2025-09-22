#ifndef __UPGRADE_COMMON_H__
#define __UPGRADE_COMMON_H__

#define FW_VER_FILE "OTAUpgradeBootFile.json"
#define UPGRADE_SOFTWARE_NUM 6
#define SOFTWARE_VERSION_LEN 7
#define UPGRADE_HEAD_SIZE 3 * 1024

#define GCM_TAG_NUM 128
#define RSA_CIPHER_LEN 256
#define AES_GCM_BLOCK_SIZE (1024 * 1024)
#define GCM_TOTAL_LEN (GCM_TAG_LEN * GCM_TAG_NUM)
#define RSA_OUT_LEN 256

#ifdef _SDK_FLASH_NAND_
#ifdef __PLATFORM_AX620__
#define UPGRADE_PHYADDR_PREFIX (256 << 20)
#else
#define UPGRADE_PHYADDR_PREFIX (128 << 20)
#endif
#else
#ifdef _SDK_NT98539_E8G_ 
#define UPGRADE_PHYADDR_PREFIX (128 << 20)
#else
#define UPGRADE_PHYADDR_PREFIX (18 << 20)
#endif
#endif

#endif
