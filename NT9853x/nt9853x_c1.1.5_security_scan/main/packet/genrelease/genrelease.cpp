#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/time.h>
#include "chip_sensor_define.h"
#include "bitoperation.h"
#include <rapidjson/document.h>
#include <rapidjson/prettywriter.h>
#include <vector>
#include <unistd.h>
#include <map>
#include <filesystem>
#include <iostream>
#include <fstream>
#include <sstream>
#include <openssl/rand.h>
#include "rs_securec.h"

#ifdef _SUPPORT_COMPONENT_UPGRADE_
#include "base64.h"
#include <hl/crypto/pwd.h>
#endif
#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
#include "cipher.h"
#endif
#include <openssl/rand.h>
#include <hl/crypto/aes_256_gcm.h>

#define DEBUG(str, ...)                                        \
    {                                                          \
        fprintf(stdout, "[genrelease.cpp] <%s>(%d) " str "\n", \
                __func__, __LINE__, ##__VA_ARGS__);            \
        fflush(stdout);                                        \
    }

#define DEBUG_ERROR(str, ...)                                                            \
    {                                                                                    \
        fprintf(stdout, "\033[1;31;40m[genrelease.cpp error] <%s>(%d) " str "\033[0m\n", \
                __func__, __LINE__, ##__VA_ARGS__);                                      \
        fflush(stdout);                                                                  \
    }

#define SOFTWARE_VERSION_LEN 7
#define MAX_DEVICENAME_LEN 128
#define ALIGN_UP(x, a) ((((x) + ((a) - 1)) / (a)) * (a))  

#define ENVAR_BUF_LEN 512 
#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
#define RSA_CIPHER_LEN 256
#define AES_GCM_BLOCK_SIZE 1024 * 1024
#define GCM_TAG_NUM 128
#endif

static unsigned int g_u32CrcTable[256] = {0x00000000L, 0x77073096L, 0xee0e612cL, 0x990951baL, 0x076dc419L,
                                          0x706af48fL, 0xe963a535L, 0x9e6495a3L, 0x0edb8832L, 0x79dcb8a4L,
                                          0xe0d5e91eL, 0x97d2d988L, 0x09b64c2bL, 0x7eb17cbdL, 0xe7b82d07L,
                                          0x90bf1d91L, 0x1db71064L, 0x6ab020f2L, 0xf3b97148L, 0x84be41deL,
                                          0x1adad47dL, 0x6ddde4ebL, 0xf4d4b551L, 0x83d385c7L, 0x136c9856L,
                                          0x646ba8c0L, 0xfd62f97aL, 0x8a65c9ecL, 0x14015c4fL, 0x63066cd9L,
                                          0xfa0f3d63L, 0x8d080df5L, 0x3b6e20c8L, 0x4c69105eL, 0xd56041e4L,
                                          0xa2677172L, 0x3c03e4d1L, 0x4b04d447L, 0xd20d85fdL, 0xa50ab56bL,
                                          0x35b5a8faL, 0x42b2986cL, 0xdbbbc9d6L, 0xacbcf940L, 0x32d86ce3L,
                                          0x45df5c75L, 0xdcd60dcfL, 0xabd13d59L, 0x26d930acL, 0x51de003aL,
                                          0xc8d75180L, 0xbfd06116L, 0x21b4f4b5L, 0x56b3c423L, 0xcfba9599L,
                                          0xb8bda50fL, 0x2802b89eL, 0x5f058808L, 0xc60cd9b2L, 0xb10be924L,
                                          0x2f6f7c87L, 0x58684c11L, 0xc1611dabL, 0xb6662d3dL, 0x76dc4190L,
                                          0x01db7106L, 0x98d220bcL, 0xefd5102aL, 0x71b18589L, 0x06b6b51fL,
                                          0x9fbfe4a5L, 0xe8b8d433L, 0x7807c9a2L, 0x0f00f934L, 0x9609a88eL,
                                          0xe10e9818L, 0x7f6a0dbbL, 0x086d3d2dL, 0x91646c97L, 0xe6635c01L,
                                          0x6b6b51f4L, 0x1c6c6162L, 0x856530d8L, 0xf262004eL, 0x6c0695edL,
                                          0x1b01a57bL, 0x8208f4c1L, 0xf50fc457L, 0x65b0d9c6L, 0x12b7e950L,
                                          0x8bbeb8eaL, 0xfcb9887cL, 0x62dd1ddfL, 0x15da2d49L, 0x8cd37cf3L,
                                          0xfbd44c65L, 0x4db26158L, 0x3ab551ceL, 0xa3bc0074L, 0xd4bb30e2L,
                                          0x4adfa541L, 0x3dd895d7L, 0xa4d1c46dL, 0xd3d6f4fbL, 0x4369e96aL,
                                          0x346ed9fcL, 0xad678846L, 0xda60b8d0L, 0x44042d73L, 0x33031de5L,
                                          0xaa0a4c5fL, 0xdd0d7cc9L, 0x5005713cL, 0x270241aaL, 0xbe0b1010L,
                                          0xc90c2086L, 0x5768b525L, 0x206f85b3L, 0xb966d409L, 0xce61e49fL,
                                          0x5edef90eL, 0x29d9c998L, 0xb0d09822L, 0xc7d7a8b4L, 0x59b33d17L,
                                          0x2eb40d81L, 0xb7bd5c3bL, 0xc0ba6cadL, 0xedb88320L, 0x9abfb3b6L,
                                          0x03b6e20cL, 0x74b1d29aL, 0xead54739L, 0x9dd277afL, 0x04db2615L,
                                          0x73dc1683L, 0xe3630b12L, 0x94643b84L, 0x0d6d6a3eL, 0x7a6a5aa8L,
                                          0xe40ecf0bL, 0x9309ff9dL, 0x0a00ae27L, 0x7d079eb1L, 0xf00f9344L,
                                          0x8708a3d2L, 0x1e01f268L, 0x6906c2feL, 0xf762575dL, 0x806567cbL,
                                          0x196c3671L, 0x6e6b06e7L, 0xfed41b76L, 0x89d32be0L, 0x10da7a5aL,
                                          0x67dd4accL, 0xf9b9df6fL, 0x8ebeeff9L, 0x17b7be43L, 0x60b08ed5L,
                                          0xd6d6a3e8L, 0xa1d1937eL, 0x38d8c2c4L, 0x4fdff252L, 0xd1bb67f1L,
                                          0xa6bc5767L, 0x3fb506ddL, 0x48b2364bL, 0xd80d2bdaL, 0xaf0a1b4cL,
                                          0x36034af6L, 0x41047a60L, 0xdf60efc3L, 0xa867df55L, 0x316e8eefL,
                                          0x4669be79L, 0xcb61b38cL, 0xbc66831aL, 0x256fd2a0L, 0x5268e236L,
                                          0xcc0c7795L, 0xbb0b4703L, 0x220216b9L, 0x5505262fL, 0xc5ba3bbeL,
                                          0xb2bd0b28L, 0x2bb45a92L, 0x5cb36a04L, 0xc2d7ffa7L, 0xb5d0cf31L,
                                          0x2cd99e8bL, 0x5bdeae1dL, 0x9b64c2b0L, 0xec63f226L, 0x756aa39cL,
                                          0x026d930aL, 0x9c0906a9L, 0xeb0e363fL, 0x72076785L, 0x05005713L,
                                          0x95bf4a82L, 0xe2b87a14L, 0x7bb12baeL, 0x0cb61b38L, 0x92d28e9bL,
                                          0xe5d5be0dL, 0x7cdcefb7L, 0x0bdbdf21L, 0x86d3d2d4L, 0xf1d4e242L,
                                          0x68ddb3f8L, 0x1fda836eL, 0x81be16cdL, 0xf6b9265bL, 0x6fb077e1L,
                                          0x18b74777L, 0x88085ae6L, 0xff0f6a70L, 0x66063bcaL, 0x11010b5cL,
                                          0x8f659effL, 0xf862ae69L, 0x616bffd3L, 0x166ccf45L, 0xa00ae278L,
                                          0xd70dd2eeL, 0x4e048354L, 0x3903b3c2L, 0xa7672661L, 0xd06016f7L,
                                          0x4969474dL, 0x3e6e77dbL, 0xaed16a4aL, 0xd9d65adcL, 0x40df0b66L,
                                          0x37d83bf0L, 0xa9bcae53L, 0xdebb9ec5L, 0x47b2cf7fL, 0x30b5ffe9L,
                                          0xbdbdf21cL, 0xcabac28aL, 0x53b39330L, 0x24b4a3a6L, 0xbad03605L,
                                          0xcdd70693L, 0x54de5729L, 0x23d967bfL, 0xb3667a2eL, 0xc4614ab8L,
                                          0x5d681b02L, 0x2a6f2b94L, 0xb40bbe37L, 0xc30c8ea1L, 0x5a05df1bL,
                                          0x2d02ef8dL};

#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
static unsigned char g_u8GcmAad[] = {0xab, 0xdf, 0x81, 0x7a, 0x7f, 0xf3, 0xf2, 0x8b, 0xd0, 0xb5, 0xef, 0x0c, 0x2e, 0xc0, 0x2c, 0xcd,
                                     0xe1, 0x79, 0x9d, 0x4d, 0xea, 0x80, 0x65, 0x80, 0x94, 0x1f, 0x63, 0xb7, 0x84, 0x0b, 0x2d, 0xee,
                                     0xdd, 0x38, 0x73, 0xad, 0x1c, 0x31, 0x86, 0xee, 0x3c, 0x6b, 0x6f, 0xa9, 0x50, 0x62, 0xfc, 0xb5,
                                     0x6e, 0x33, 0xc6, 0x73, 0x75, 0x32, 0xe7, 0xc3, 0x26, 0xe1, 0x16, 0xf2, 0xda, 0x4c, 0xc9, 0x20,
                                     0xc8, 0xbb, 0x35, 0x4e, 0x8d, 0x2e, 0x27, 0xc1, 0x92, 0x09, 0x62, 0xe1, 0x6a, 0x4c, 0x89, 0x52,
                                     0x1c, 0x4e, 0x16, 0x99, 0xf2, 0x14, 0x5f, 0x74, 0x2d, 0x36};

 
const char *UpgrateCustomStr[] =
    {
        "STANDARD", // 0
        "PINETRON",
        "SAFE-LOCK",
        "OWL",
        "COP",
        "SWANN" // 5
};
#endif

 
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

typedef struct _upgradefileheaderentry_
{
    /*                     ，
                   ，  4    */
    char version[(SOFTWARE_VERSION_LEN + 1 + 3) / 4 * 4];
    unsigned int start;      
    unsigned int len;        
    unsigned int partname;   
    unsigned int partStart;  
    unsigned int partLen;    
    unsigned int loaderStart;
    unsigned int loaderLen;
    char version_ex[24];  
    char reserve[32];     
} upgradefileheaderentry_t;

typedef struct _upgradefileheader_
{
    unsigned int upgradeTag;        
    unsigned int crc;               
    unsigned short version;         
    unsigned short Language_flag;  /*1:CHINESE ONLY, 0 MLANG*/
    int partnum;                    
    char aPacketPreFix[64];         
    unsigned char SensorID;         
    unsigned char BoardID;          
    unsigned char ChipType;         
    char ForceUpgrade;              
    unsigned int SensorTable[2];    
    unsigned int u32Customer;       
    unsigned int u32SensorList[4]; /*support sensor list, max: 128 */
    char reserver[12];              
    char ciperVer[4];
    unsigned char saltkey[16];  
} upgradefileheader_t;

typedef struct
{
    unsigned int StructSize;
    char DeviceType[MAX_DEVICENAME_LEN];
} RS_UpgradeExtInfo_t;

typedef struct
{
    upgradefileheader_t UpGradeHead;
    RS_UpgradeExtInfo_t UpgradeExtInfo;
} RS_UpgradeFileHeader_t;


typedef struct
{
    char sign[RSA_OUT_LEN];
} IMPACT_UpgradeSignInfo_t;

#ifdef _SUPPORT_COMPONENT_UPGRADE_

#define MODE_UPGRADE_DIR "Directory"
#define MODE_UPGRADE_RANDOMKEY "RandomKey"
#define MODE_UPGRADE_DETECT "ComponentDetectFile"

static std::map<IPC_UPGRADE_PART_E, std::string> g_mapComponentKeyName{};

typedef struct _componentdetectfileheader_
{
    char randkey[RSA_OUT_LEN];
    unsigned char sign[RSA_OUT_LEN];
} componentDetectFilehHeader_t;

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

#endif
 static unsigned int GenerateCrc(unsigned int u32BaseCrc, const char *ps8Data, unsigned int u32DataSize)
{
    if ((ps8Data == NULL) || (u32DataSize == 0))
    {
        DEBUG_ERROR("Data invaild");
        exit(-1);
    }

    while (u32DataSize)
    {
        u32BaseCrc = g_u32CrcTable[(u32BaseCrc ^ *ps8Data++) & 0xff] ^ (u32BaseCrc >> 8);
        u32DataSize--;
    }

    return u32BaseCrc;
}

#ifdef _SUPPORT_UPGRADE_ENCRYPTION_



static void GenerateRandomKey(unsigned char *pu8Data, int s32Size)
{
    if ((s32Size <= 0) || (pu8Data == NULL))
    {
        DEBUG_ERROR("Invaild data");
        exit(-1);
    }
    
    RAND_bytes(pu8Data, s32Size);
}
#endif
 static unsigned int GetFileSize(const std::string &sFile)
{
    struct stat st = {};
    if (stat(sFile.c_str(), &st) != 0)
    {
        DEBUG_ERROR("stat %s failed", sFile.c_str());
        exit(-1);
    }
    else if (st.st_size == 0)
    {
        DEBUG_ERROR("%s st_size = 0", sFile.c_str());
        exit(-1);
    }

    return st.st_size;
}
 static unsigned int GetUpgradePartHeadLen(const std::string &sFile)
{
    unsigned int u32Size = GetFileSize(sFile);
    u32Size = ALIGN_UP(u32Size, 128 * 1024);
    u32Size += GCM_TAG_NUM * GCM_TAG_LEN;
    return u32Size;
}
 static void GetEnvarInfo(const std::string &sFile, std::string &sEnvar)
{
    std::ifstream fs(sFile, std::ios::binary);
    if (false == fs.is_open())
    {
        DEBUG_ERROR("Open %s failed", sFile.c_str());
        exit(-1);
    }

    char s8PartIndex = 0;
    IPC_UPGRADE_PART_E ePartType = IPC_UPGRADE_PART_NEWPART;
    std::string str, sub_str;

    
    while (std::getline(fs, str))
    {
        if ((std::string::npos != str.find("UB_ENVAR_BIT")))
        {
            if (!std::getline(fs, sub_str) || (std::string::npos == sub_str.find("s")) ||
                (std::string::npos == sub_str.find(";")))
            {
                DEBUG_ERROR("Get envar failed, str = %s, sub_str = %s", str.c_str(), sub_str.c_str());
                exit(-1);
            }

            sEnvar = sub_str.substr(sub_str.find_first_of("s"), sub_str.find_last_of(";"));
            if (sEnvar.empty())
            {
                DEBUG_ERROR("Get envar failed, str = %s, sub_str = %s", str.c_str(), sub_str.c_str());
                exit(-1);
            }

            if (!std::getline(fs, sub_str) || (std::string::npos == sub_str.find("s")) ||
                (std::string::npos == sub_str.find(";")))
            {
                DEBUG_ERROR("Get envar failed, str = %s, sub_str = %s", str.c_str(), sub_str.c_str());
                exit(-1);
            }

            sEnvar += sub_str.substr(sub_str.find_first_of("s"), sub_str.find_last_of(";"));
            if (sEnvar.empty())
            {
                DEBUG_ERROR("Get envar failed, str = %s, sub_str = %s", str.c_str(), sub_str.c_str());
                exit(-1);
            }
        }
    }
}

#ifdef _SUPPORT_COMPONENT_UPGRADE_
 bool GetAesorSignKey(bool bAes, unsigned char *pu8Key, unsigned int u32KeySize)
{
    if (pu8Key == NULL)
    {
        DEBUG_ERROR("pu8Key is null");
        return false;
    }

    std::string sFile = bAes ? "generate_key.aes" : "generate_key.sign";
    std::stringstream sFileData;

    std::ifstream fs(sFile, std::ios::binary);
    if (fs.is_open())
    {
        sFileData << fs.rdbuf();
        fs.close();
    }
    else
    {
        DEBUG_ERROR("Open %s failed", sFile.c_str());
        return false;
    }

    unsigned int u32OutSize = hl::crypto::aes_256_gcm::decrypt_out_len(sFileData.str().size() - GCM_KEY_LEN);
    if (u32OutSize > u32KeySize)
    {
        DEBUG_ERROR("u32OutSize = %u > u32KeySize = %u", u32OutSize, u32KeySize);
        return false;
    }

    std::vector<unsigned char> vGcmKey(GCM_KEY_LEN, 0);
    rs_memcpy_s(vGcmKey.data(), vGcmKey.size(), sFileData.str().c_str() + sFileData.str().size() - GCM_KEY_LEN, vGcmKey.size());

    if (u32OutSize != hl::crypto::aes_256_gcm::decrypt(vGcmKey.data(), GCM_KEY_LEN, sFileData.str().c_str(),
                                                       sFileData.str().size() - GCM_KEY_LEN, pu8Key, u32OutSize))
    {
        DEBUG_ERROR("decrypt failed");
        return false;
    }

    return true;
}
 bool GenerateComponentDetectFile(const std::string &sJson, const std::string &sImageDirPath)
{
    if (sJson.empty() || sImageDirPath.empty())
    {
        DEBUG_ERROR("Invaild data");
        return false;
    }

    componentDetectFilehHeader_t stFileHead{};

    std::vector<unsigned char> vAesKey(2048, 0);
    if (false == GetAesorSignKey(true, vAesKey.data(), vAesKey.size()))
    {
        DEBUG_ERROR("GetAesorSignKey failed");
        return false;
    }

    std::vector<unsigned char> vRandByteKey(GCM_KEY_LEN, 0);
    if (RAND_bytes(vRandByteKey.data(), vRandByteKey.size()) != 1)
    {
        DEBUG_ERROR("RAND_bytes failed");
        return false;
    }

     
    if (256 != sign_rsa_private_encrypt(vRandByteKey.data(), vRandByteKey.size(),
                                        vAesKey.data(), (unsigned char *)stFileHead.randkey))
    {
        DEBUG_ERROR("sign_rsa_private_encrypt failed");
        return false;
    }

     
    std::vector<unsigned char> vEncryptData(hl::crypto::aes_256_gcm::encrypt_out_len(sJson.size()), 0);
    if (vEncryptData.size() != hl::crypto::aes_256_gcm::encrypt(vRandByteKey.data(), GCM_KEY_LEN,
                                                                sJson.c_str(), sJson.size(), vEncryptData.data(), vEncryptData.size()))
    {
        DEBUG_ERROR("encrypt failed");
        return false;
    }

    std::vector<unsigned char> vSignKey(2048, 0);
    if (false == GetAesorSignKey(false, vSignKey.data(), vSignKey.size()))
    {
        DEBUG_ERROR("GetAesorSignKey failed");
        return false;
    }

     
    std::vector<unsigned char> vMdData(32, 0);
    if (1 != EVP_Digest(vEncryptData.data(), vEncryptData.size(), vMdData.data(), NULL, EVP_sha256(), NULL))
    {
        DEBUG_ERROR("EVP_Digest failed");
        return false;
    }

    if (RSA_OUT_LEN != rsa_sign(vMdData.data(), vMdData.size(), vSignKey.data(), stFileHead.sign))
    {
        DEBUG_ERROR("rsa_sign failed");
        return false;
    }

    
    time_t rawtime{};
    time(&rawtime);
    struct tm *timeinfo = localtime(&rawtime);
    timeval tval{};
    gettimeofday(&tval, NULL);

    char s8ComponentDetectFile[128]{};
    rs_sprintf_s(s8ComponentDetectFile, sizeof(s8ComponentDetectFile), "%s/ComponentDetectFile_%04d%02d%02d_%02d%02d%02d%03d",
            sImageDirPath.c_str(),
            timeinfo->tm_year + 1900, timeinfo->tm_mon + 1, timeinfo->tm_mday,
            timeinfo->tm_hour, timeinfo->tm_min, timeinfo->tm_sec, (int)tval.tv_usec / 1000);
    DEBUG("s8ComponentDetectFile = %s", s8ComponentDetectFile);

    unlink(s8ComponentDetectFile);
    std::ofstream fs_component_detect_file(s8ComponentDetectFile, std::ios::in | std::ios::trunc | std::ios::binary);
    if (false == fs_component_detect_file.is_open())
    {
        DEBUG_ERROR("Open %s failed", s8ComponentDetectFile);
        return false;
    }

    fs_component_detect_file.write((const char *)&stFileHead, sizeof(stFileHead));
    fs_component_detect_file.write((const char *)vEncryptData.data(), vEncryptData.size());

    return true;
}
#endif
 static void ParseSWSupportSensor(unsigned char u8ChipId, unsigned int *pu32SensorList)
{
    bool bResult = false;

    if (pu32SensorList == NULL)
    {
        DEBUG_ERROR("pu32SensorList is null");
        exit(-1);
    }

    
    std::ifstream fs("./sw_support_sensor.info", std::ios::binary);
    if (false == fs.is_open())
    {
        DEBUG_ERROR("Open ./sw_support_sensor.info failed");
        exit(-1);
    }

    std::stringstream sData;
    sData << fs.rdbuf();

    
    rapidjson::Document jdDataObj;
    if (jdDataObj.Parse(sData.str().c_str()).HasParseError())
    {
        DEBUG_ERROR("Parse failed");
        exit(-1);
    }
    else if (false == jdDataObj.IsObject())
    {
        DEBUG_ERROR("jdDataObj is not object");
        exit(-1);
    }
    else if (jdDataObj.HasMember("relation") && jdDataObj["relation"].IsArray())
    {
        const rapidjson::Value &jvRelationArr = jdDataObj["relation"];

        for (unsigned int i = 0; i < jvRelationArr.Size(); ++i)
        {
            const rapidjson::Value &jvRelationItemObj = jvRelationArr[i];
            if (false == jvRelationItemObj.IsObject())
            {
                DEBUG_ERROR("jvRelationArr[%d] is not object", i);
                exit(-1);
            }

            
            if (jvRelationItemObj.HasMember("chip_type") && jvRelationItemObj["chip_type"].IsString())
            {
                std::string sChipType = jvRelationItemObj["chip_type"].GetString();
                if (u8ChipId != GetChipIndex(sChipType.c_str()))
                {
                    continue;
                }
            }
            else
            {
                DEBUG_ERROR("jvRelationItemObj chip_type data invaild");
                exit(-1);
            }

            
            if (jvRelationItemObj.HasMember("support_sensor") && jvRelationItemObj["support_sensor"].IsArray())
            {
                for (unsigned int j = 0; j < jvRelationItemObj["support_sensor"].Size(); ++j)
                {
                    std::string sSensorType = jvRelationItemObj["support_sensor"][j].GetString();

                    int s32SensorIndex = GetSensorIndex(sSensorType.c_str());
                    if (s32SensorIndex == -1)
                    {
                        DEBUG_ERROR("support_sensor data invaild, sSensorType = %s, s32SensorIndex = %d", sSensorType.c_str(), s32SensorIndex);
                        exit(-1);
                    }
                    else
                    {
                        bResult = true;
                        SET_BIT_UNINT(pu32SensorList, s32SensorIndex);
                    }
                }
            }
            else
            {
                DEBUG_ERROR("jvRelationItemObj support_sensor data invaild");
                exit(-1);
            }
        }
    }
    else
    {
        DEBUG_ERROR("jdDataObj relation data invaild");
        exit(-1);
    }

    if (bResult == false)
    {
        DEBUG_ERROR("Parse failed, u8ChipId = %d", u8ChipId);
        exit(-1);
    }
}
 static unsigned int GetUpgradeTag(std::map<std::string, std::string> &mapParam)
{
    if (mapParam["product_category"] == "GP")
    {
        if (mapParam["support_secure_boot"] == "true")
            return *(unsigned int *)"GP-S";
        else
            return *(unsigned int *)"GPup";
    }
    else if (mapParam["product_category"] == "RP")
    {
        if (mapParam["support_secure_boot"] == "true")
            return *(unsigned int *)"RP-S";
        else
            return *(unsigned int *)"RPup";
    }
    else if (mapParam["product_category"] == "OP")
    {
        if (mapParam["support_secure_boot"] == "true")
            return *(unsigned int *)"OP-S";
        else
            return *(unsigned int *)"OPup";
    }
    else
    {
        DEBUG_ERROR("Not match product_category = %s", mapParam["product_category"].c_str());
        exit(-1);
    }
}



static void IMPACT_NormalSwSign(std::ofstream &fs)
{
    if (!fs.is_open())
    {
        DEBUG_ERROR("file open failed");
        exit(-1);
    }
    // std::vector<unsigned char> vSignKey(2048, 0);
    // if (false == GetAesorSignKey(false, vSignKey.data(), vSignKey.size()))
    // {
    //     DEBUG_ERROR("GetAesorSignKey failed");
    //     exit(-1);
    // }
    
    fs.seekp(0);
    std::stringstream ss;
    ss << fs.rdbuf();

    std::vector<unsigned char> vMdData(32, 0);
    if (1 != EVP_Digest(ss.str().c_str(), ss.str().size(), vMdData.data(), NULL, EVP_sha256(), NULL))
    {
        DEBUG_ERROR("EVP_Digest failed");
        exit(-1);
    }

    IMPACT_UpgradeSignInfo_t stSignInfo{};
    
    std::string sFile = "rsa.pem";
    std::stringstream sFileData;
    std::vector<unsigned char> vRsaCipherOut(256, 0);
    std::ifstream fspem(sFile);
    if (fspem.is_open())
    {
        sFileData << fspem.rdbuf();
        fspem.close();
    }
    else
    {
        printf("Open %s failed", sFile.c_str());
        exit(-1);
    }

    if (RSA_OUT_LEN != rsa_sign(vMdData.data(), vMdData.size(), (unsigned char*)sFileData.str().c_str(), (unsigned char *)stSignInfo.sign))
    {
        DEBUG_ERROR("rsa_sign failed");
        exit(-1);
    }

    fs.seekp(0, std::ios::end);
    fs.write((char *)&stSignInfo, sizeof(IMPACT_UpgradeSignInfo_t));
}
 static void UpgradeSWHandle(std::map<std::string, std::string> &mapParam,
                            const std::map<IPC_UPGRADE_PART_E, std::string[2]> &mapImgParamKey,
                            bool bNT, bool bAX)
{
    RS_UpgradeFileHeader_t stNormalHead{};
    //Obtain the upgrade type ,RP
    stNormalHead.UpGradeHead.upgradeTag = GetUpgradeTag(mapParam);
    stNormalHead.UpGradeHead.version = 0x01;
    stNormalHead.UpGradeHead.ForceUpgrade = 1;
    stNormalHead.UpGradeHead.BoardID = 1;
    stNormalHead.UpGradeHead.SensorID = 4;
    stNormalHead.UpgradeExtInfo.StructSize = sizeof(RS_UpgradeExtInfo_t);

#ifdef _SUPPORT_COMPONENT_UPGRADE_
    rapidjson::Document jdComponentObj;
    jdComponentObj.SetObject();
    rapidjson::Document::AllocatorType &jdAllocator = jdComponentObj.GetAllocator();
    rapidjson::Value jvComponentObj(rapidjson::kObjectType);

    modeUpgradefileheader_t stComponentHead{};
    stComponentHead.upgradeTag = GetUpgradeTag(mapParam);
    stComponentHead.version = 0x01;
#endif

    
#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
    std::string input = "LMP;!";
    strcpy(stNormalHead.UpGradeHead.ciperVer, "V01");
    GenerateRandomKey(stNormalHead.UpGradeHead.saltkey, sizeof(stNormalHead.UpGradeHead.saltkey));
#ifdef _SUPPORT_COMPONENT_UPGRADE_
    rs_memcpy_s(stComponentHead.saltkey, sizeof(stComponentHead.saltkey), stNormalHead.UpGradeHead.saltkey, sizeof(stNormalHead.UpGradeHead.saltkey));
#endif

    char s8Pass[16]{};
    unsigned char u8GcmData[GCM_KEY_LEN + GCM_IV_LEN]{};
    unsigned char *pu8GcmKey = u8GcmData, *pu8GcmIv = u8GcmData + GCM_KEY_LEN;

    if (1 != PKCS5_PBKDF2_HMAC(s8Pass, 0, stNormalHead.UpGradeHead.saltkey, SALT_LEN, 100086, EVP_sha256(), sizeof(u8GcmData), u8GcmData))
    {
        DEBUG_ERROR("PKCS5_PBKDF2_HMAC failed");
        exit(-1);
    }

    unsigned char u8GcmTag[GCM_TAG_NUM][GCM_TAG_LEN]{};
    std::vector<unsigned char> vAesGcmOut(128 * AES_GCM_BLOCK_SIZE, 0);
    std::vector<unsigned char> vRsaCipherOut(RSA_CIPHER_LEN, 0);
#endif

    
    if (mapParam["upgrade_prefix"].empty())
    {
        DEBUG_ERROR("upgrade_prefix is empty");
        exit(-1);
    }
    else
    {
        stNormalHead.UpGradeHead.partnum = mapImgParamKey.size() + 1; 
        strcpy(stNormalHead.UpGradeHead.aPacketPreFix, mapParam["upgrade_prefix"].c_str());
        strcpy(stNormalHead.UpgradeExtInfo.DeviceType, mapParam["upgrade_prefix"].c_str());
    }

    
    if (mapParam["build_time"].empty())
    {
        DEBUG_ERROR("build_time is empty");
        exit(-1);
    }
    else
    {
        unsigned long long u64BuildTime = atol(mapParam["build_time"].c_str());
        stNormalHead.UpGradeHead.SensorTable[0] = u64BuildTime & 0xffffffff;
        stNormalHead.UpGradeHead.SensorTable[1] = u64BuildTime >> 32;

        
        
        stNormalHead.UpGradeHead.SensorTable[1] += (6 << 24);
        stNormalHead.UpGradeHead.SensorTable[1] += (0 << 16);
    }

    
    if (mapParam["build_time"].empty())
    {
        DEBUG_ERROR("build_time is empty");
        exit(-1);
    }
    else
    {
        stNormalHead.UpGradeHead.ChipType = atoi(mapParam["chip_type_id"].c_str());
#ifdef _SUPPORT_COMPONENT_UPGRADE_
        stComponentHead.ChipType = stNormalHead.UpGradeHead.ChipType;
#endif
    }

    
    ParseSWSupportSensor(stNormalHead.UpGradeHead.ChipType, stNormalHead.UpGradeHead.u32SensorList);

    
    if (mapParam["app_support_language"].empty())
    {
        DEBUG_ERROR("app_support_language is empty");
        exit(-1);
    }
    else if (mapParam["app_support_language"] == "C")
    {
        stNormalHead.UpGradeHead.Language_flag = 1;
    }
    else if (mapParam["app_support_language"] == "M")
    {
        stNormalHead.UpGradeHead.Language_flag = 0;
    }
    else
    {
        DEBUG_ERROR("Not match app_support_language = %s", mapParam["app_support_language"].c_str());
        exit(-1);
    }
#ifdef _SUPPORT_COMPONENT_UPGRADE_
    stComponentHead.Language_flag = stNormalHead.UpGradeHead.Language_flag;
#endif

    
    stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stNormalHead.UpGradeHead.upgradeTag, sizeof(stNormalHead.UpGradeHead.upgradeTag));
    stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stNormalHead.UpGradeHead.version, sizeof(stNormalHead.UpGradeHead.version));
    stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stNormalHead.UpGradeHead.Language_flag, sizeof(stNormalHead.UpGradeHead.Language_flag));
    stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stNormalHead.UpGradeHead.partnum, sizeof(stNormalHead.UpGradeHead.partnum));
    stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stNormalHead.UpGradeHead.aPacketPreFix, sizeof(stNormalHead.UpGradeHead.aPacketPreFix));
    stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stNormalHead.UpGradeHead.SensorID, sizeof(stNormalHead.UpGradeHead.SensorID));
    stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stNormalHead.UpGradeHead.BoardID, sizeof(stNormalHead.UpGradeHead.BoardID));
    stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stNormalHead.UpGradeHead.ChipType, sizeof(stNormalHead.UpGradeHead.ChipType));
    stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stNormalHead.UpGradeHead.ForceUpgrade, sizeof(stNormalHead.UpGradeHead.ForceUpgrade));
    stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stNormalHead.UpGradeHead.SensorTable, sizeof(stNormalHead.UpGradeHead.SensorTable));
    stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stNormalHead.UpGradeHead.u32Customer, sizeof(stNormalHead.UpGradeHead.u32Customer));
    stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stNormalHead.UpGradeHead.u32SensorList, sizeof(stNormalHead.UpGradeHead.u32SensorList));
    stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stNormalHead.UpGradeHead.reserver, sizeof(stNormalHead.UpGradeHead.reserver));
    stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stNormalHead.UpGradeHead.ciperVer, sizeof(stNormalHead.UpGradeHead.ciperVer));
    stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stNormalHead.UpGradeHead.saltkey, sizeof(stNormalHead.UpGradeHead.saltkey));
    stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stNormalHead.UpgradeExtInfo, sizeof(stNormalHead.UpgradeExtInfo));

    std::string sEnvar;

    
    if (mapParam["image_dir_path"].empty())
    {
        DEBUG_ERROR("image_dir_path is empty");
        exit(-1);
    }
    else if (bNT == false)
    {
        for (const auto &pair : std::filesystem::directory_iterator(mapParam["image_dir_path"] + "/doc/"))
        {
            if (pair.is_regular_file() && (pair.path().extension() == ".txt"))
            {
                GetEnvarInfo(pair.path(), sEnvar);
                break;
            }
        }
    }

    
    std::string sNormalUpgradeFileName = "./";
    sNormalUpgradeFileName += mapParam["upgrade_prefix"].c_str();
    sNormalUpgradeFileName += "_";
    sNormalUpgradeFileName += mapParam["app_image_version"].c_str();
    sNormalUpgradeFileName += "_Build";
    sNormalUpgradeFileName += mapParam["build_time"].c_str();
    sNormalUpgradeFileName += ".bin";
    DEBUG("sNormalUpgradeFileName = %s", sNormalUpgradeFileName.c_str());

    
    unlink(sNormalUpgradeFileName.c_str());
    std::ofstream fs_normal_upgrade_file(sNormalUpgradeFileName.c_str(), std::ios::in | std::ios::trunc | std::ios::binary);
    if (false == fs_normal_upgrade_file.is_open())
    {
        DEBUG_ERROR("Open %s failed", sNormalUpgradeFileName.c_str());
        exit(-1);
    }
#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
    
    unsigned char headSalt[32] = {0};
    RAND_bytes((unsigned char *)headSalt, sizeof(headSalt));
    std::string headKey;
    headKey.resize(32);
    int ret = PKCS5_PBKDF2_HMAC(input.c_str(), input.size(), headSalt,
                                 32, 100086, EVP_sha256(),
                                 32, reinterpret_cast<unsigned char*>(const_cast<char*>(headKey.c_str())));
    if(ret != 1)
    {
        DEBUG_ERROR("PKCS5_PBKDF2_HMAC failed");
        exit(-1);
    }
    fs_normal_upgrade_file.write((const char *)headSalt, 32);
    //Each upgrade header is encrypted, the key is calculated through PBKDF2, and the calculated rand is randomly generated and stored in front of the upgrade header 
    size_t encSize = hl::crypto::aes_256_gcm::encrypt(headKey.data(), headKey.size(), (unsigned char *)&stNormalHead.UpGradeHead, 
            sizeof(stNormalHead.UpGradeHead), vRsaCipherOut.data(),  sizeof(stNormalHead.UpGradeHead) + UG_REMAIN_SIZE,
            std::vector<hl::buffer_view>());
    if (encSize != sizeof(stNormalHead.UpGradeHead) + UG_REMAIN_SIZE)
    {
        DEBUG_ERROR("aes_256_gcm::encrypt failed");
        exit(-1);
    }
    DEBUG_ERROR("aes_256_gcm::encrypt encSize = %zu", encSize);
    fs_normal_upgrade_file.write((const char *)vRsaCipherOut.data(), encSize);

    encSize = hl::crypto::aes_256_gcm::encrypt(headKey.data(), headKey.size(), (unsigned char *)&stNormalHead.UpgradeExtInfo, 
            sizeof(stNormalHead.UpgradeExtInfo), vRsaCipherOut.data(),  sizeof(stNormalHead.UpgradeExtInfo) + UG_REMAIN_SIZE,
            std::vector<hl::buffer_view>());
    if (encSize != sizeof(stNormalHead.UpgradeExtInfo) + UG_REMAIN_SIZE)
    {
        DEBUG_ERROR("aes_256_gcm::encrypt failed");
        exit(-1);
    }
    DEBUG_ERROR("aes_256_gcm::encrypt encSize = %zu", encSize);
    fs_normal_upgrade_file.write((const char *)vRsaCipherOut.data(), encSize);

#else
    fs_normal_upgrade_file.write(&stNormalHead, sizeof(stNormalHead));
#endif

    unsigned int u32EncryStart = 0, u32EncrySize = 0;
    unsigned long long u64PartEntryTotalSize = 0, u64EncryTotalSize = 0;
    upgradefileheaderentry_t stPartEntry[IPC_UPGRADE_PART_NEWPART]{};

    
    
    if (bNT || (false == sEnvar.empty()))
    {
        
        stPartEntry[IPC_UPGRADE_PART_ENVAR].partname = IPC_UPGRADE_PART_ENVAR;
        stPartEntry[IPC_UPGRADE_PART_ENVAR].partStart = 0;
        stPartEntry[IPC_UPGRADE_PART_ENVAR].partLen = 0;

#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
        stPartEntry[IPC_UPGRADE_PART_ENVAR].start = RSA_CIPHER_LEN * 2 + stNormalHead.UpGradeHead.partnum * RSA_CIPHER_LEN;
        stPartEntry[IPC_UPGRADE_PART_ENVAR].len = ENVAR_BUF_LEN + GCM_TAG_NUM * GCM_TAG_LEN;

        u32EncryStart = sizeof(RS_UpgradeFileHeader_t) + stNormalHead.UpGradeHead.partnum * sizeof(upgradefileheaderentry_t);
        u32EncrySize = ENVAR_BUF_LEN;
        u64EncryTotalSize = u32EncryStart + u32EncrySize;
#else
        stPartEntry[IPC_UPGRADE_PART_ENVAR].start = sizeof(RS_UpgradeFileHeader_t) + stNormalHead.UpGradeHead.partnum * sizeof(upgradefileheaderentry_t);
        stPartEntry[IPC_UPGRADE_PART_ENVAR].len = ENVAR_BUF_LEN;
#endif

        u64PartEntryTotalSize = stPartEntry[IPC_UPGRADE_PART_ENVAR].start + stPartEntry[IPC_UPGRADE_PART_ENVAR].len;

        
#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
        encSize = hl::crypto::aes_256_gcm::encrypt(headKey.data(), headKey.size(), (unsigned char *)&stPartEntry[IPC_UPGRADE_PART_ENVAR],
                 sizeof(stPartEntry[IPC_UPGRADE_PART_ENVAR]), vRsaCipherOut.data(),  sizeof(stPartEntry[IPC_UPGRADE_PART_ENVAR]) + UG_REMAIN_SIZE,
                std::vector<hl::buffer_view>());
        if (encSize != sizeof(stPartEntry[IPC_UPGRADE_PART_ENVAR]) + UG_REMAIN_SIZE)
        {
            DEBUG_ERROR("aes_256_gcm::encrypt failed");
            exit(-1);
        }
        DEBUG_ERROR("aes_256_gcm::encrypt encSize = %zu", encSize);
        fs_normal_upgrade_file.write((const char *)vRsaCipherOut.data(), encSize);

#else
        fs_normal_upgrade_file.write(&stPartEntry[IPC_UPGRADE_PART_ENVAR], sizeof(stPartEntry[IPC_UPGRADE_PART_ENVAR]));
#endif

        
        stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stPartEntry[IPC_UPGRADE_PART_ENVAR].version, sizeof(stPartEntry[IPC_UPGRADE_PART_ENVAR].version));
#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
        stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&u32EncryStart, sizeof(stPartEntry[IPC_UPGRADE_PART_ENVAR].start));
        stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&u32EncrySize, sizeof(stPartEntry[IPC_UPGRADE_PART_ENVAR].len));
#else
        stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stPartEntry[IPC_UPGRADE_PART_ENVAR].start, sizeof(stPartEntry[IPC_UPGRADE_PART_ENVAR].start));
        stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stPartEntry[IPC_UPGRADE_PART_ENVAR].len, sizeof(stPartEntry[IPC_UPGRADE_PART_ENVAR].len));
#endif
        stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stPartEntry[IPC_UPGRADE_PART_ENVAR].partname, sizeof(stPartEntry[IPC_UPGRADE_PART_ENVAR].partname));
        stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stPartEntry[IPC_UPGRADE_PART_ENVAR].partStart, sizeof(stPartEntry[IPC_UPGRADE_PART_ENVAR].partStart));
        stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stPartEntry[IPC_UPGRADE_PART_ENVAR].partLen, sizeof(stPartEntry[IPC_UPGRADE_PART_ENVAR].partLen));
        stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stPartEntry[IPC_UPGRADE_PART_ENVAR].reserve, sizeof(stPartEntry[IPC_UPGRADE_PART_ENVAR].reserve));
    }
    else
    {
        DEBUG_ERROR("sEnvar is empty");
        exit(-1);
    }

    
    for (const auto &pair : mapImgParamKey)
    {
        auto iter_img_ver = mapParam.find(pair.second[0]);
        if (iter_img_ver == mapParam.end())
        {
            DEBUG_ERROR("[%d] Not found %s", pair.first, pair.second[0].c_str());
            exit(-1);
        }

        auto iter_img_path = mapParam.find(pair.second[1]);
        if (iter_img_path == mapParam.end())
        {
            DEBUG_ERROR("[%d] Not found %s", pair.first, pair.second[1].c_str());
            exit(-1);
        }

        
        stPartEntry[pair.first].partname = pair.first;
        if (pair.first == IPC_UPGRADE_PART_ATTACH) 
            strcpy(stPartEntry[pair.first].version_ex, iter_img_ver->second.c_str());
        else
            strcpy(stPartEntry[pair.first].version, iter_img_ver->second.c_str());

        
        unsigned int u32ImgSize = GetFileSize(iter_img_path->second);
#ifdef _FLASH_TYPE_NAND_
        u32ImgSize = ALIGN_UP(u32ImgSize, 128 * 1024);
#endif
        stPartEntry[pair.first].len = u32ImgSize;
#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
        u32EncrySize += u32ImgSize;
#endif

#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
        stPartEntry[pair.first].len += GCM_TAG_NUM * GCM_TAG_LEN;
        u32EncryStart = u64EncryTotalSize;
        u64EncryTotalSize += u32EncrySize;
#endif
#ifdef _SUPPORT_COMPONENT_UPGRADE_
        stComponentHead.fileSize = stPartEntry[pair.first].len;
#endif
        stPartEntry[pair.first].start = u64PartEntryTotalSize;
        u64PartEntryTotalSize += stPartEntry[pair.first].len;

        
        if (std::string::npos != mapParam["upgrade_prefix"].find("IPCNT98525"))
        {
            if (pair.first == IPC_UPGRADE_PART_LOADER)
            {
                stPartEntry[pair.first].loaderStart = u64PartEntryTotalSize;
                stPartEntry[pair.first].loaderStart += GetUpgradePartHeadLen(mapParam["fdt_image_path"]);
                stPartEntry[pair.first].loaderLen = GetUpgradePartHeadLen(mapParam["nt98528_for_nt98525_loader_image_path"]);
            }
            else if (pair.first == IPC_UPGRADE_PART_FDT)
            {
                stPartEntry[pair.first].loaderStart = u64PartEntryTotalSize;
                stPartEntry[pair.first].loaderStart += GetUpgradePartHeadLen(mapParam["nt98528_for_nt98525_loader_image_path"]);
                stPartEntry[pair.first].loaderLen = GetUpgradePartHeadLen(mapParam["nt98528_for_nt98525_fdt_image_path"]);
            }
        }

        
#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
        encSize = hl::crypto::aes_256_gcm::encrypt(headKey.data(), headKey.size(), (unsigned char *)&stPartEntry[pair.first], 
                sizeof(stPartEntry[pair.first]), vRsaCipherOut.data(),  sizeof(stPartEntry[pair.first]) + UG_REMAIN_SIZE,
                std::vector<hl::buffer_view>());
        if (encSize != sizeof(stPartEntry[pair.first]) + UG_REMAIN_SIZE)
        {
            DEBUG_ERROR("aes_256_gcm::encrypt failed");
            exit(-1);
        }
        DEBUG_ERROR("aes_256_gcm::encrypt encSize = %zu", encSize);
        fs_normal_upgrade_file.write((const char *)vRsaCipherOut.data(), encSize);

#else
        fs_normal_upgrade_file.write(&stPartEntry[pair.first], sizeof(stPartEntry[pair.first]));
#endif

        
        stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stPartEntry[pair.first].version, sizeof(stPartEntry[pair.first].version));
#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
        stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&u32EncryStart, sizeof(stPartEntry[pair.first].start));
        stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&u32EncrySize, sizeof(stPartEntry[pair.first].len));
#else
        stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stPartEntry[pair.first].start, sizeof(stPartEntry[pair.first].start));
        stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stPartEntry[pair.first].len, sizeof(stPartEntry[pair.first].len));
#endif
        stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stPartEntry[pair.first].partname, sizeof(stPartEntry[pair.first].partname));
        stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stPartEntry[pair.first].partStart, sizeof(stPartEntry[pair.first].partStart));
        stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stPartEntry[pair.first].partLen, sizeof(stPartEntry[pair.first].partLen));
        stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, (const char *)&stPartEntry[pair.first].reserve, sizeof(stPartEntry[pair.first].reserve));

        
#ifdef _SUPPORT_COMPONENT_UPGRADE_
        std::string sComponentImagePath = iter_img_path->second + "_OTA";
        std::string sComponentImageName = sComponentImagePath.substr(sComponentImagePath.find_last_of("/") + 1);
        memset(stComponentHead.fileName, 0, sizeof(stComponentHead.fileName));
        strcpy((char *)stComponentHead.fileName, sComponentImageName.c_str());

        if (g_mapComponentKeyName.end() != g_mapComponentKeyName.find(pair.first))
        {
            rapidjson::Value NameKey(rapidjson::kStringType);
            NameKey.SetString(g_mapComponentKeyName[pair.first], jdAllocator);
            rapidjson::Value NameValue(rapidjson::kStringType);
            NameValue.SetString(sComponentImageName, jdAllocator);
            jvComponentObj.AddMember(NameKey, NameValue, jdAllocator);
        }

        std::ofstream fs_component_image_file(sComponentImagePath.c_str(), std::ios::in | std::ios::trunc | std::ios::binary);
        if (false == fs_component_image_file.is_open())
        {
            DEBUG_ERROR("Open %s failed", sComponentImagePath.c_str());
            exit(-1);
        }

        if (-1 == rsa_private_encrypt((unsigned char *)&stComponentHead, sizeof(stComponentHead),
                                      g_u8PrivateKeyV1, vRsaCipherOut.data()))
        {
            DEBUG_ERROR("[%d] rsa_private_encrypt failed", pair.first);
            exit(-1);
        }

        fs_component_image_file.write((const char *)vRsaCipherOut.data(), RSA_CIPHER_LEN);
#endif
    }

    
    
    {
#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
        GenerateRandomKey((unsigned char *)u8GcmTag, sizeof(u8GcmTag));
#endif

        stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, sEnvar.c_str(), ENVAR_BUF_LEN);

#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
        if (1 != aes_gcm_encrypt((unsigned char *)sEnvar.c_str(), ENVAR_BUF_LEN, pu8GcmKey, pu8GcmIv,
                                 g_u8GcmAad, vAesGcmOut.data(), u8GcmTag[1]))
        {
            DEBUG_ERROR("aes_gcm_encrypt failed");
            exit(-1);
        }

        u8GcmTag[0][0] = 1;

        fs_normal_upgrade_file.write((const char *)u8GcmTag, sizeof(u8GcmTag));
        fs_normal_upgrade_file.write((const char *)vAesGcmOut.data(), ENVAR_BUF_LEN);
#else
        fs_normal_upgrade_file.write(sEnvar.c_str(), ENVAR_BUF_LEN);
#endif
    }

    
    for (const auto &pair : mapImgParamKey)
    {
        auto iter_img_path = mapParam.find(pair.second[1]);
        if (iter_img_path == mapParam.end())
        {
            DEBUG_ERROR("[%d] Not found %s", pair.first, pair.second[1].c_str());
            exit(-1);
        }

        std::ifstream fs_image(iter_img_path->second, std::ios::binary);
        if (false == fs_image.is_open())
        {
            DEBUG_ERROR("[%d] Open %s failed", pair.first, iter_img_path->second.c_str());
            exit(-1);
        }

#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
        unsigned int u32GcmTagNum = 0, u32CipherOffset = 0;
        GenerateRandomKey((unsigned char *)u8GcmTag, sizeof(u8GcmTag));
#endif

        
        while (1)
        {
#if defined(_SUPPORT_UPGRADE_ENCRYPTION_)
            std::vector<char> vImgData(AES_GCM_BLOCK_SIZE, 0);
#elif defined(_FLASH_TYPE_NAND_)
            std::vector<char> vImgData(128 * 1024, 0);
#else
            std::vector<char> vImgData(64 * 1024, 0);
#endif

            
            fs_image.read(vImgData.data(), vImgData.size());
            unsigned int u32ReadSize = fs_image.gcount();
            if (u32ReadSize == 0)
            {
                break;
            }

#ifdef _FLASH_TYPE_NAND_
            u32ReadSize = ALIGN_UP(u32ReadSize, 128 * 1024);
#endif
            stNormalHead.UpGradeHead.crc = GenerateCrc(stNormalHead.UpGradeHead.crc, vImgData.data(), u32ReadSize);

#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
            if (u32CipherOffset >= vAesGcmOut.size())
            {
                DEBUG_ERROR("[%d] u32CipherOffset = %d, vAesGcmOut.size() = %d",
                            pair.first, u32CipherOffset, vAesGcmOut.size());
                exit(-1);
            }
            else if (1 != aes_gcm_encrypt((unsigned char *)vImgData.data(), u32ReadSize, pu8GcmKey, pu8GcmIv,
                                          g_u8GcmAad, vAesGcmOut.data() + u32CipherOffset, u8GcmTag[++u32GcmTagNum]))
            {
                DEBUG_ERROR("[%d] aes_gcm_encrypt failed", pair.first);
                exit(-1);
            }

            u32CipherOffset += u32ReadSize;
#else
            fs_normal_upgrade_file.write(vImgData.data(), u32ReadSize);
#endif
        }

        
#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
        
        if (u32CipherOffset + GCM_TAG_NUM * GCM_TAG_LEN != stPartEntry[pair.first].len)
        {
            DEBUG_ERROR("[%d] Data not match (%d, %d)",
                        pair.first, u32CipherOffset + GCM_TAG_NUM * GCM_TAG_LEN, stPartEntry[pair.first].len);
            exit(-1);
        }

        u8GcmTag[0][0] = u32GcmTagNum;

        fs_normal_upgrade_file.write((const char *)u8GcmTag, sizeof(u8GcmTag));
        fs_normal_upgrade_file.write((const char *)vAesGcmOut.data(), u32CipherOffset);

        
#ifdef _SUPPORT_COMPONENT_UPGRADE_
        std::string sComponentImagePath = iter_img_path->second + "_OTA";

        std::ofstream fs_component_image_file(sComponentImagePath.c_str(), std::ios::in | std::ios::ate | std::ios::binary);
        if (false == fs_component_image_file.is_open())
        {
            DEBUG_ERROR("Open %s failed", sComponentImagePath.c_str());
            exit(-1);
        }

        fs_component_image_file.write((const char *)u8GcmTag, sizeof(u8GcmTag));
        fs_component_image_file.write((const char *)vAesGcmOut.data(), u32CipherOffset);
#endif
#endif
    }

    
    if (std::string::npos != mapParam["upgrade_prefix"].find("IPCNT98525"))
    {
#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
        for (int i = 0; i < 2; i++)
        {
            auto iter_img_path = mapParam.find((i == 0) ? "nt98528_for_nt98525_loader_image_path" : "nt98528_for_nt98525_fdt_image_path");
            if (iter_img_path == mapParam.end())
            {
                DEBUG_ERROR("[%d] Not found %s", i, (i == 0) ? "nt98528_for_nt98525_loader_image_path" : "nt98528_for_nt98525_fdt_image_path");
                exit(-1);
            }

            std::ifstream fs_image(iter_img_path->second, std::ios::binary);
            if (false == fs_image.is_open())
            {
                DEBUG_ERROR("[%d] Open %s failed", i, iter_img_path->second.c_str());
                exit(-1);
            }

            unsigned int u32GcmTagNum = 0, u32CipherOffset = 0;
            GenerateRandomKey((unsigned char *)u8GcmTag, sizeof(u8GcmTag));

            
            while (1)
            {
                std::vector<char> vImgData(AES_GCM_BLOCK_SIZE, 0);

                
                fs_image.read(vImgData.data(), vImgData.size());
                unsigned int u32ReadSize = fs_image.gcount();
                if (u32ReadSize == 0)
                {
                    break;
                }

                u32ReadSize = ALIGN_UP(u32ReadSize, 128 * 1024);

                if (u32CipherOffset >= vAesGcmOut.size())
                {
                    DEBUG_ERROR("[%d] u32CipherOffset = %d, vAesGcmOut.size() = %d",
                                i, u32CipherOffset, vAesGcmOut.size());
                    exit(-1);
                }
                else if (1 != aes_gcm_encrypt((unsigned char *)vImgData.data(), u32ReadSize, pu8GcmKey, pu8GcmIv,
                                              g_u8GcmAad, vAesGcmOut.data() + u32CipherOffset, u8GcmTag[++u32GcmTagNum]))
                {
                    DEBUG_ERROR("[%d] aes_gcm_encrypt failed", i);
                    exit(-1);
                }

                u32CipherOffset += u32ReadSize;
            }

            
            unsigned int u32LoaderLen = (i == 0) ? stPartEntry[IPC_UPGRADE_PART_LOADER].loaderLen : stPartEntry[IPC_UPGRADE_PART_FDT].loaderLen;
            if (u32CipherOffset + GCM_TAG_NUM * GCM_TAG_LEN != u32LoaderLen)
            {
                DEBUG_ERROR("[%d] Data not match (%d, %d)", i, u32CipherOffset, u32LoaderLen);
                exit(-1);
            }

            u8GcmTag[0][0] = u32GcmTagNum;
            fs_normal_upgrade_file.write((const char *)u8GcmTag, sizeof(u8GcmTag));
            fs_normal_upgrade_file.write((const char *)vAesGcmOut.data(), u32CipherOffset);

            
#ifdef _SUPPORT_COMPONENT_UPGRADE_
            std::string sComponentImagePath = iter_img_path->second + "_OTA";
            std::string sComponentImageName = sComponentImagePath.substr(sComponentImagePath.find_last_of("/") + 1);

            rapidjson::Value NameValue(rapidjson::kStringType);
            NameValue.SetString(sComponentImageName, jdAllocator);

            if (i == 0)
                jvComponentObj.AddMember("Loader_528", NameValue, jdAllocator);
            else
                jvComponentObj.AddMember("Fdt_528", NameValue, jdAllocator);

            std::ofstream fs_component_image_file(sComponentImagePath.c_str(), std::ios::in | std::ios::trunc | std::ios::binary);
            if (false == fs_component_image_file.is_open())
            {
                DEBUG_ERROR("Open %s failed", sComponentImagePath.c_str());
                exit(-1);
            }

            stComponentHead.fileSize = GetUpgradePartHeadLen(iter_img_path->second);
            memset(stComponentHead.fileName, 0, sizeof(stComponentHead.fileName));
            strcpy((char *)stComponentHead.fileName, sComponentImageName.c_str());

            if (-1 == rsa_private_encrypt((unsigned char *)&stComponentHead, sizeof(stComponentHead),
                                          g_u8PrivateKeyV1, vRsaCipherOut.data()))
            {
                DEBUG_ERROR("[%d] rsa_private_encrypt failed", i);
                exit(-1);
            }

            fs_component_image_file.write((const char *)vRsaCipherOut.data(), RSA_CIPHER_LEN);
            fs_component_image_file.write((const char *)u8GcmTag, sizeof(u8GcmTag));
            fs_component_image_file.write((const char *)vAesGcmOut.data(), u32CipherOffset);
#endif
        }
#endif
    }

    
    fs_normal_upgrade_file.seekp(32);
#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
    encSize = hl::crypto::aes_256_gcm::encrypt(headKey.data(), headKey.size(), (unsigned char *)&stNormalHead.UpGradeHead, 
                sizeof(stNormalHead.UpGradeHead), vRsaCipherOut.data(),  sizeof(stNormalHead.UpGradeHead) + UG_REMAIN_SIZE,
                std::vector<hl::buffer_view>());
    if (encSize != sizeof(stNormalHead.UpGradeHead) + UG_REMAIN_SIZE)
    {
        DEBUG_ERROR("aes_256_gcm::encrypt failed");
        exit(-1);
    }
    DEBUG_ERROR("aes_256_gcm::encrypt encSize = %zu", encSize);
    fs_normal_upgrade_file.write((const char *)vRsaCipherOut.data(), encSize);

#else
    fs_normal_upgrade_file.write(&stNormalHead, sizeof(stNormalHead));
#endif

    //Signature upgrade package 
    IMPACT_NormalSwSign(fs_normal_upgrade_file);

    
#ifdef _SUPPORT_COMPONENT_UPGRADE_
    std::vector<unsigned char> vBase64Data((sizeof(stComponentHead.saltkey) / 3 + 3) * 4, 0);
    base64_bits_to_64(vBase64Data.data(), stComponentHead.saltkey, sizeof(stComponentHead.saltkey));

    rapidjson::Value RandomKeyValue(rapidjson::kStringType);
    RandomKeyValue.SetString((const char *)vBase64Data.data(), jdAllocator);
    jvComponentObj.AddMember("RandomKey", RandomKeyValue, jdAllocator);
    jdComponentObj.AddMember("ModeUpgrade", jvComponentObj, jdAllocator);

    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    jdComponentObj.Accept(writer);

    if (false == GenerateComponentDetectFile(buffer.GetString(), mapParam["image_dir_path"]))
    {
        DEBUG_ERROR("GenerateComponentDetectFile failed");
        exit(-1);
    }
#endif
}
 static void LoadAndCheckParam(const std::string &sFile, std::map<std::string, std::string> &mapParam,
                              std::map<IPC_UPGRADE_PART_E, std::string[2]> &mapImgParamKey,
                              bool &bNT, bool &bAX)
{
    std::ifstream fs(sFile, std::ios::binary);
    if (false == fs.is_open())
    {
        DEBUG_ERROR("Open %s failed", sFile.c_str());
        exit(-1);
    }

    std::string str, sub_str;

    
    while (std::getline(fs, str))
    {
        if (str.empty())
            continue;

        if (std::string::npos != str.find("uboot_image_version=")) 
            mapParam["uboot_image_version"] = str.substr(strlen("uboot_image_version="));
        else if (std::string::npos != str.find("uboot_image_path=")) 
            mapParam["uboot_image_path"] = str.substr(strlen("uboot_image_path="));
        else if (std::string::npos != str.find("kernel_image_version=")) 
            mapParam["kernel_image_version"] = str.substr(strlen("kernel_image_version="));
        else if (std::string::npos != str.find("kernel_image_path=")) 
            mapParam["kernel_image_path"] = str.substr(strlen("kernel_image_path="));
        else if (std::string::npos != str.find("rootfs_image_version=")) 
            mapParam["rootfs_image_version"] = str.substr(strlen("rootfs_image_version="));
        else if (std::string::npos != str.find("rootfs_image_path=")) 
            mapParam["rootfs_image_path"] = str.substr(strlen("rootfs_image_path="));
        else if (std::string::npos != str.find("app_image_version=")) 
            mapParam["app_image_version"] = str.substr(strlen("app_image_version="));
        else if (std::string::npos != str.find("app_image_path=")) 
            mapParam["app_image_path"] = str.substr(strlen("app_image_path="));
        else if (std::string::npos != str.find("logo_image_version=")) 
            mapParam["logo_image_version"] = str.substr(strlen("logo_image_version="));
        else if (std::string::npos != str.find("logo_image_path=")) 
            mapParam["logo_image_path"] = str.substr(strlen("logo_image_path="));
        else if (std::string::npos != str.find("www_image_version=")) 
            mapParam["www_image_version"] = str.substr(strlen("www_image_version="));
        else if (std::string::npos != str.find("www_image_path=")) 
            mapParam["www_image_path"] = str.substr(strlen("www_image_path="));
        else if (std::string::npos != str.find("loader_image_version=")) 
            mapParam["loader_image_version"] = str.substr(strlen("loader_image_version="));
        else if (std::string::npos != str.find("loader_image_path=")) 
            mapParam["loader_image_path"] = str.substr(strlen("loader_image_path="));
        else if (std::string::npos != str.find("fdt_image_version=")) 
            mapParam["fdt_image_version"] = str.substr(strlen("fdt_image_version="));
        else if (std::string::npos != str.find("fdt_image_path=")) 
            mapParam["fdt_image_path"] = str.substr(strlen("fdt_image_path="));
        else if (std::string::npos != str.find("aft_image_version=")) 
            mapParam["aft_image_version"] = str.substr(strlen("aft_image_version="));
        else if (std::string::npos != str.find("aft_image_path=")) 
            mapParam["aft_image_path"] = str.substr(strlen("aft_image_path="));
        else if (std::string::npos != str.find("spl_image_version=")) 
            mapParam["spl_image_version"] = str.substr(strlen("spl_image_version="));
        else if (std::string::npos != str.find("spl_image_path=")) 
            mapParam["spl_image_path"] = str.substr(strlen("spl_image_path="));
        else if (std::string::npos != str.find("dtb_image_version=")) 
            mapParam["dtb_image_version"] = str.substr(strlen("dtb_image_version="));
        else if (std::string::npos != str.find("dtb_image_path=")) 
            mapParam["dtb_image_path"] = str.substr(strlen("dtb_image_path="));
        else if (std::string::npos != str.find("attach_image_version=")) 
            mapParam["attach_image_version"] = str.substr(strlen("attach_image_version="));
        else if (std::string::npos != str.find("attach_image_path=")) 
            mapParam["attach_image_path"] = str.substr(strlen("attach_image_path="));
        else if (std::string::npos != str.find("teeos_image_version=")) 
            mapParam["teeos_image_version"] = str.substr(strlen("teeos_image_version="));
        else if (std::string::npos != str.find("teeos_image_path=")) 
            mapParam["teeos_image_path"] = str.substr(strlen("teeos_image_path="));
        else if (std::string::npos != str.find("app_support_language=")) 
            mapParam["app_support_language"] = str.substr(strlen("app_support_language="));
        else if (std::string::npos != str.find("image_dir_path=")) 
            mapParam["image_dir_path"] = str.substr(strlen("image_dir_path="));
        else if (std::string::npos != str.find("upgrade_prefix=")) 
            mapParam["upgrade_prefix"] = str.substr(strlen("upgrade_prefix="));
        else if (std::string::npos != str.find("build_time=")) 
            mapParam["build_time"] = str.substr(strlen("build_time="));
        else if (std::string::npos != str.find("chip_type_id=")) 
            mapParam["chip_type_id"] = str.substr(strlen("chip_type_id="));
        else if (std::string::npos != str.find("nt98528_for_nt98525_fdt_image_path=")) 
            mapParam["nt98528_for_nt98525_fdt_image_path"] = str.substr(strlen("nt98528_for_nt98525_fdt_image_path="));
        else if (std::string::npos != str.find("nt98528_for_nt98525_loader_image_path=")) 
            mapParam["nt98528_for_nt98525_loader_image_path"] = str.substr(strlen("nt98528_for_nt98525_loader_image_path="));
        else if (std::string::npos != str.find("support_images_double_backup=")) 
            mapParam["support_images_double_backup"] = str.substr(strlen("support_images_double_backup="));
        else if (std::string::npos != str.find("support_secure_boot=")) 
            mapParam["support_secure_boot"] = str.substr(strlen("support_secure_boot="));
        else if (std::string::npos != str.find("product_category=")) 
            mapParam["product_category"] = str.substr(strlen("product_category="));
    }

    
    if (mapParam["upgrade_prefix"].empty())
    {
        DEBUG_ERROR("upgrade_prefix is empty");
        exit(-1);
    }
    else if ((mapParam["upgrade_prefix"] == "IPCNT98528") || (mapParam["upgrade_prefix"] == "IPCNT98528_THERMAL") ||
             (mapParam["upgrade_prefix"] == "IPCNT98529") || (mapParam["upgrade_prefix"] == "IPCNT98525") ||
             (mapParam["upgrade_prefix"] == "IPCNT98525_DOME") || (mapParam["upgrade_prefix"] == "IPCNT98528_DOME") ||
             (mapParam["upgrade_prefix"] == "IPCNT98529_DOME") || (mapParam["upgrade_prefix"] == "IPCNT98529_M512M_DOME") ||
             (mapParam["upgrade_prefix"] == "IPCNT9856XF16M") || (mapParam["upgrade_prefix"] == "IPCNT9856XF64M") ||
             (mapParam["upgrade_prefix"] == "IPCNT98538") || (mapParam["upgrade_prefix"] == "IPCNT98539") ||
             (mapParam["upgrade_prefix"] == "IPCNT98539_E8G"))
    {
        bNT = true;
    }
    else if (mapParam["upgrade_prefix"] == "IPCAX620")
    {
        bAX = true;
    }

    
    mapImgParamKey[IPC_UPGRADE_PART_UBOOT][0] = "uboot_image_version";
    mapImgParamKey[IPC_UPGRADE_PART_UBOOT][1] = "uboot_image_path";
    mapImgParamKey[IPC_UPGRADE_PART_KERNEL][0] = "kernel_image_version";
    mapImgParamKey[IPC_UPGRADE_PART_KERNEL][1] = "kernel_image_path";
    mapImgParamKey[IPC_UPGRADE_PART_ROOTFS][0] = "rootfs_image_version";
    mapImgParamKey[IPC_UPGRADE_PART_ROOTFS][1] = "rootfs_image_path";
    mapImgParamKey[IPC_UPGRADE_PART_APP][0] = "app_image_version";
    mapImgParamKey[IPC_UPGRADE_PART_APP][1] = "app_image_path";
    mapImgParamKey[IPC_UPGRADE_PART_LOGO][0] = "logo_image_version";
    mapImgParamKey[IPC_UPGRADE_PART_LOGO][1] = "logo_image_path";
    mapImgParamKey[IPC_UPGRADE_PART_WWW][0] = "www_image_version";
    mapImgParamKey[IPC_UPGRADE_PART_WWW][1] = "www_image_path";

    if (bNT)
    {
        mapImgParamKey[IPC_UPGRADE_PART_LOADER][0] = "loader_image_version";
        mapImgParamKey[IPC_UPGRADE_PART_LOADER][1] = "loader_image_path";
        mapImgParamKey[IPC_UPGRADE_PART_FDT][0] = "fdt_image_version";
        mapImgParamKey[IPC_UPGRADE_PART_FDT][1] = "fdt_image_path";

        if ((mapParam["upgrade_prefix"] == "IPCNT98538") || (mapParam["upgrade_prefix"] == "IPCNT98539") ||
            (mapParam["upgrade_prefix"] == "IPCNT98539_E8G"))
        {
            mapImgParamKey[IPC_UPGRADE_PART_ATF][0] = "aft_image_version";
            mapImgParamKey[IPC_UPGRADE_PART_ATF][1] = "aft_image_path";
            mapImgParamKey[IPC_UPGRADE_PART_TEEOS][0] = "teeos_image_version";
            mapImgParamKey[IPC_UPGRADE_PART_TEEOS][1] = "teeos_image_path";
        }
    }
    else if (bAX)
    {
        mapImgParamKey[IPC_UPGRADE_PART_SPL][0] = "spl_image_version";
        mapImgParamKey[IPC_UPGRADE_PART_SPL][1] = "spl_image_path";
        mapImgParamKey[IPC_UPGRADE_PART_DTB][0] = "dtb_image_version";
        mapImgParamKey[IPC_UPGRADE_PART_DTB][1] = "dtb_image_path";
    }

    if (mapParam["support_images_double_backup"] == "true")
    {
        mapImgParamKey[IPC_UPGRADE_PART_ATTACH][0] = "attach_image_version";
        mapImgParamKey[IPC_UPGRADE_PART_ATTACH][1] = "attach_image_path";
    }

#ifdef _SUPPORT_COMPONENT_UPGRADE_
    g_mapComponentKeyName[IPC_UPGRADE_PART_UBOOT] = "Uboot";
    g_mapComponentKeyName[IPC_UPGRADE_PART_KERNEL] = "Kernel";
    g_mapComponentKeyName[IPC_UPGRADE_PART_ROOTFS] = "Rootfs";
    g_mapComponentKeyName[IPC_UPGRADE_PART_APP] = "Application";
    g_mapComponentKeyName[IPC_UPGRADE_PART_WWW] = "WWW";
    g_mapComponentKeyName[IPC_UPGRADE_PART_LOADER] = "Loader";
    g_mapComponentKeyName[IPC_UPGRADE_PART_FDT] = "Fdt";
    g_mapComponentKeyName[IPC_UPGRADE_PART_ATF] = "Atf";
    g_mapComponentKeyName[IPC_UPGRADE_PART_ATTACH] = "Attach";
    g_mapComponentKeyName[IPC_UPGRADE_PART_TEEOS] = "Teeos";
#endif

    //Verify the obtained information content in sequence  version
    for (const auto &pair : mapImgParamKey)
    {
        auto iter = mapParam.find(pair.second[0]);
        if (iter == mapParam.end())
        {
            DEBUG_ERROR("mapParam not found %s", pair.second[0].c_str());
            exit(-1);
        }

        if (pair.first == IPC_UPGRADE_PART_ATTACH)
        {
            char s8CrcValue[16]{};
            sscanf(iter->second.c_str(), "V%[0-9]", s8CrcValue);
            if (strlen(s8CrcValue) == 0)
            {
                DEBUG_ERROR("%s = %s invaild", iter->first.c_str(), iter->second.c_str());
                exit(-1);
            }
        }
        else
        {
            char s8VerDate[16]{};
            sscanf(iter->second.c_str(), "V%[0-9]", s8VerDate);
            if ((iter->second.size() != 7) || (strlen(s8VerDate) != 6))
            {
                DEBUG_ERROR("%s = %s invaild", iter->first.c_str(), iter->second.c_str());
                exit(-1);
            }
        }
    }
}
 int main(int argc, char **argv)
{
/*
 
    v1.1：  
    v1.2：        
    v1.3：        128   
*/
#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
    DEBUG("********** RS_genelease Version:1.3");
#else
    DEBUG("********** RS_genelease Version:1.1");
#endif

    if ((argc != 2) || (argv[1] == NULL))
    {
        DEBUG_ERROR("Invaild param");
        exit(-1);
    }

    bool bNT = false, bAX = false;
    std::map<std::string, std::string> mapParam{};
    //Store the names of the underlying information that needs to be detected 
    std::map<IPC_UPGRADE_PART_E, std::string[2]> mapImgParamKey{};

    //Check and verify whether there are any omissions in the underlying file information of the package compilation and whether the file names contain illegal characters 
    LoadAndCheckParam(argv[1], mapParam, mapImgParamKey, bNT, bAX);

    
    for (const auto &pair : mapParam)
        DEBUG("********** [%s] : %s", pair.first.c_str(), pair.second.c_str());

    
    UpgradeSWHandle(mapParam, mapImgParamKey, bNT, bAX);

    return 0;
}
