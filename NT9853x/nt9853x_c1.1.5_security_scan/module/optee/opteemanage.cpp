#ifdef _SUPPORT_OPTEE_SECURE_STORAGE_

#include "opteemanage.h"
#include "commonfunc.h"
#include "cmder.h"
#include "rs_securec.h"
#include "flashmanage.h"
#include <filesystem>
#include <fstream>

#define PARAM_VERSION "OPTEE_PARAM_V1" 
#define OPTEE_FILE_PATH "/data/tee/"   

/**************************************************************************************************
optee     flash         
struct ParamHead_S | File1 Data | File2 Data | ...
***************************************************************************************************/


struct ParamHead_S
{
    char s8Version[16]; 
    char s8Resver1[1008];

    
    struct
    {
        char s8Name[16]; 
        char s8Resver2[28];
        unsigned int u32CrcValue;     
        unsigned long long u64Offset; 
        unsigned long long u64Size;   
    } stFileInfo[16];
};



static bool FlashToFile()
{
    
    std::vector<char> vFlashData(FlashManage::Instance()->GetDataPartSize(FlashManage::OpteeParam_E), 0);
    if (false == FlashManage::Instance()->ReadFlash(FlashManage::OpteeParam_E, vFlashData.data(), vFlashData.size(), 0))
    {
        CDEBUG(DBG_COLOR_RED, "ReadFlash failed");
        return false;
    }

    
    ParamHead_S *pstHead = (ParamHead_S *)vFlashData.data();

    
    if (strcmp(pstHead->s8Version, PARAM_VERSION))
    {
        CDEBUG(DBG_COLOR_RED, "s8Version = %s not match", pstHead->s8Version);
        return false;
    }

    
    for (int i = 0; i < 16; i++)
    {
        if (0 == strlen(pstHead->stFileInfo[i].s8Name))
        {
            continue;
        }

        const char *ps8FileData = vFlashData.data() + sizeof(ParamHead_S) + pstHead->stFileInfo[i].u64Offset;

        
        unsigned int u32CrcValue = GenerateCrc(0, ps8FileData, pstHead->stFileInfo[i].u64Size);
        if (pstHead->stFileInfo[i].u32CrcValue != u32CrcValue)
        {
            CDEBUG(DBG_COLOR_RED, "File %s crc not match", pstHead->stFileInfo[i].s8Name);
            continue;
        }

        std::string sFile = std::string(OPTEE_FILE_PATH) + pstHead->stFileInfo[i].s8Name;

        
        std::ofstream fs(sFile, std::ios::in | std::ios::trunc | std::ios::binary);
        if (false == fs.is_open())
        {
            CDEBUG(DBG_COLOR_RED, "Open %s failed", sFile.c_str());
            continue;
        }

        fs.write(ps8FileData, pstHead->stFileInfo[i].u64Size);

        DEBUG("Load file %s ok", sFile.c_str());
    }

    return true;
}



static bool FileToFlash()
{
    unsigned char u8FileIndex = 0;
    std::vector<char> vFlashData(FlashManage::Instance()->GetDataPartSize(FlashManage::OpteeParam_E), 0);

    ParamHead_S *pstHead = (ParamHead_S *)vFlashData.data();
    char *ps8Data = (char *)pstHead + sizeof(ParamHead_S);

    rs_strcpy_s(pstHead->s8Version, sizeof(pstHead->s8Version), PARAM_VERSION);

    
    for (const auto &pair : std::filesystem::directory_iterator(OPTEE_FILE_PATH))
    {
        if (pair.is_regular_file())
        {
            
            std::ifstream fs(pair.path(), std::ios::binary);
            if (false == fs.is_open())
            {
                CDEBUG(DBG_COLOR_RED, "Open %s failed", pair.path().c_str());
                return false;
            }

            std::stringstream sData;
            sData << fs.rdbuf();

            
            pstHead->stFileInfo[u8FileIndex].u32CrcValue = GenerateCrc(0, sData.str().c_str(), sData.str().size());
            if (pstHead->stFileInfo[u8FileIndex].u32CrcValue == 0)
            {
                CDEBUG(DBG_COLOR_RED, "File %s GenerateCrc failed, size = %d",
                       pair.path().c_str(), sData.str().size());
                return false;
            }

            
            if (u8FileIndex == 0)
            {
                pstHead->stFileInfo[u8FileIndex].u64Offset = 0;
            }
            else
            {
                pstHead->stFileInfo[u8FileIndex].u64Offset = pstHead->stFileInfo[u8FileIndex - 1].u64Offset +
                                                             pstHead->stFileInfo[u8FileIndex - 1].u64Size;
            }

            pstHead->stFileInfo[u8FileIndex].u64Size = sData.str().size();
            rs_strcpy_s(pstHead->stFileInfo[u8FileIndex].s8Name, sizeof(pstHead->stFileInfo[u8FileIndex].s8Name),
                        pair.path().filename().c_str());

            
            rs_memcpy_s(ps8Data + pstHead->stFileInfo[u8FileIndex].u64Offset, pstHead->stFileInfo[u8FileIndex].u64Size,
                        sData.str().data(), sData.str().size());

            DEBUG("s8Name = %s, u64Size = %llu", pstHead->stFileInfo[u8FileIndex].s8Name, pstHead->stFileInfo[u8FileIndex].u64Size);
            u8FileIndex++;
        }
    }

    
    if (false == FlashManage::Instance()->WriteFlash(FlashManage::OpteeParam_E, vFlashData.data(), vFlashData.size(), 0))
    {
        CDEBUG(DBG_COLOR_RED, "WriteFlash failed");
        return false;
    }

    return true;
}
bool OpteeManage::CheckWriteDataOk()
{
    std::string sCmd = std::string("rm -rf ") + OPTEE_FILE_PATH + "*";
    Cmder::system(sCmd.c_str());

    if (false == FlashToFile())
    {
        CDEBUG(DBG_COLOR_RED, "FlashToFile failed");
        return false;
    }

    EnableOptee();

    bool bCheckOk = true;
    
    for (const auto &pair : m_mapParamObjName)
    {
        if (m_mapParamRawData[pair.first].empty())
        {
            CDEBUG(DBG_COLOR_RED, "m_mapParamRawData[%d] is empty", pair.first);
            bCheckOk = false;
            break;
        }

        std::vector<char> vReadData(m_mapParamRawData[pair.first].size());

        int s32Ret = read_secure_object(&m_stOpteeInfo, (char *)pair.second.c_str(),
                                        vReadData.data(),
                                        vReadData.size());
        if (s32Ret != 0)
        {
            CDEBUG(DBG_COLOR_RED, "read_secure_object %s failed, s32Ret = %d", pair.second.c_str(), s32Ret);
            bCheckOk = false;
            break;
        }
        else if (vReadData != m_mapParamRawData[pair.first])
        {
            CDEBUG(DBG_COLOR_RED, "read_secure_object %s failed, data not match", pair.second.c_str());
            bCheckOk = false;
            break;
        }
        // DEBUG("[%d] %s", pair.first, vReadData.data());
    }

    DisableOptee();
    return bCheckOk;
}
 bool OpteeManage::WriteData(ParamType_E eParamType, const char *ps8Data, unsigned int u32Size)
{
    if ((ps8Data == NULL) || (u32Size == 0))
    {
        CDEBUG(DBG_COLOR_RED, "Invaild data, u32Size = %u", u32Size);
        return false;
    }
    else if (m_mapParamObjName[eParamType].empty())
    {
        CDEBUG(DBG_COLOR_RED, "m_mapParamObjName[%d] is empty", eParamType);
        return false;
    }

    
    EnableOptee();

    
    int s32Ret = write_secure_object(&m_stOpteeInfo, (char *)m_mapParamObjName[eParamType].c_str(), (char *)ps8Data, u32Size);
    if (s32Ret != 0)
    {
        CDEBUG(DBG_COLOR_RED, "write_secure_object %s failed, s32Ret = %d", m_mapParamObjName[eParamType].c_str(), s32Ret);
        DisableOptee();
        return false;
    }

    
    if (false == FileToFlash())
    {
        CDEBUG(DBG_COLOR_RED, "FileToFlash failed");
        DisableOptee();
        return false;
    }

    
    DisableOptee();

    
    m_mapParamRawData[eParamType].assign(ps8Data, ps8Data + u32Size);

    DEBUG("eParamType = %d", eParamType);
    return true;
}


void OpteeManage::EnableOptee()
{
    if (m_bOpteeEnable)
        return;

    Cmder::system("tee-supplicant &");

    
    prepare_tee_session(&m_stOpteeInfo);

    m_bOpteeEnable = true;
    DEBUG("ok");
}


void OpteeManage::DisableOptee()
{
    if (false == m_bOpteeEnable)
        return;

    terminate_tee_session(&m_stOpteeInfo);

    
    Cmder::system("killall tee-supplicant");

    m_bOpteeEnable = false;
    DEBUG("ok");
}


void OpteeManage::Init()
{
    
    m_mapParamObjName[RSA_PUBLIC_KEY_E] = "#rsa_public_key#";
    m_mapParamObjName[DATABASE_KEY_E] = "#database_key#";
    m_mapParamObjName[OPENSSH_PRIVATE_KEY_E] = "#openssh_private_key#";
    m_mapParamObjName[BURN_VERIFY_KEY_E] = "#burn_verify_key#";

    
    m_mapParamRawData[RSA_PUBLIC_KEY_E].resize(512, 0);
    m_mapParamRawData[DATABASE_KEY_E].resize(128, 0);
    m_mapParamRawData[OPENSSH_PRIVATE_KEY_E].resize(512, 0);
    m_mapParamRawData[BURN_VERIFY_KEY_E].resize(512,0);

    
    if (false == FlashToFile())
    {
        CDEBUG(DBG_COLOR_RED, "FlashToFile failed");
        return;
    }
    
    
    EnableOptee();

    
    for (const auto &pair : m_mapParamObjName)
    {
        if (m_mapParamRawData[pair.first].empty())
        {
            CDEBUG(DBG_COLOR_RED, "m_mapParamRawData[%d] is empty", pair.first);
            continue;
        }

        int s32Ret = read_secure_object(&m_stOpteeInfo, (char *)pair.second.c_str(),
                                        m_mapParamRawData[pair.first].data(),
                                        m_mapParamRawData[pair.first].size());
        if (s32Ret != 0)
        {
            CDEBUG(DBG_COLOR_RED, "read_secure_object %s failed, s32Ret = %d", pair.second.c_str(), s32Ret);
            continue;
        }

        // DEBUG("[%d] %s", pair.first, m_mapParamRawData[pair.first].data());
    }

    
    DisableOptee();

    DEBUG("ok");
}

#endif
