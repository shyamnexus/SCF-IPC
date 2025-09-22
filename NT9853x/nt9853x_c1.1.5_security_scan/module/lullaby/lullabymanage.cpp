#ifdef _SUPPORT_SYSTEM_LULLABY_

#include "lullabymanage.h"
#include <sl/crypto/base64.h>
#include "mediamanage.h"
#if 1//def _SUPPORT_DEVICE_SDCARD_
#include "hddmanage.h"
#endif
#include "timerpool.h"
#include "devhal_impl.h"
#include "commonfunc.h"
#include "rs_cloud.h"
#include "cmder.h"
#include <boost/format.hpp>
#include <sys/stat.h>
#include <zlib.h>
#include <dirent.h>
#include <stdio.h>
#include "lightsiren_manager.h"
#include "json_param_manage.h"
#include "speakermanage.h"

LullabyManage::LullabyManage()
{
    m_strPresetPath.clear();
    m_strCustomPath.clear();
    m_strCustomInfoPath.clear();
    m_mapLullabyInfo.clear();
    m_bSupportEditPresetLullaby = false;
    m_bSupportCustomLullaby = false;
    m_u32AddTimerId = 0;
    m_u8AddingIndex = 0xff;
    m_u8PlayingIndex = 0xff;
}

LullabyManage::~LullabyManage()
{
}

/**
 
 
 */
bool LullabyManage::InitLullabyManage()
{
    if(pIpcJParmManage().getFuncSwitch()->SupportLullaby == 0)
    {
        CDEBUG(DBG_COLOR_RED, "Device not support");
        return false;
    }

    RsMuteLock::RsObjLock OperateLock(m_OperateLullabyLock);
    
    m_mapLullabyInfo.clear();
    m_bSupportCustomLullaby = false;
    unsigned char u8Index = 0;    
    
    m_strPresetPath = "/mnt/lullaby";
    if(-1 != access(m_strPresetPath.c_str(), 0))
    {
        DIR *pd = opendir(m_strPresetPath.c_str());
        if(pd == NULL)
        {
            CDEBUG(DBG_COLOR_RED, "Opendir %s failed, err:%s", m_strPresetPath.c_str(), strerror(errno));
            return false;
        }

        struct dirent *ptr = NULL;
        while(NULL != (ptr = readdir(pd)))
        {
            if(m_mapLullabyInfo.size() >= MAX_LULLABY_NUM)
            {
                break;
            }
            
            if((strcmp(ptr->d_name, ".")) && (strcmp(ptr->d_name, "..")) && (8 == ptr->d_type) && strstr(ptr->d_name, "Lullaby_RsL"))
            {
                LullabyInfo_S stLullabyInfo {};

                sscanf_s(ptr->d_name, "Lullaby_RsL%u_%s", (unsigned int *)&u8Index, stLullabyInfo.s8LullabyName, (RS_U32)_countof(stLullabyInfo.s8LullabyName)-1);
                if (strlen(stLullabyInfo.s8LullabyName) == 0)
                {
                    rs_strcpy_s(stLullabyInfo.s8LullabyName, sizeof(stLullabyInfo.s8LullabyName), "Lullaby");
                }

                rs_sprintf_s(stLullabyInfo.s8FilePath, sizeof(stLullabyInfo.s8FilePath), "%s/%s", m_strPresetPath.c_str(), ptr->d_name);
                if(false == GetLullabyDataSize(stLullabyInfo.s8FilePath, stLullabyInfo.u32FileSize))
                {
                    CDEBUG(DBG_COLOR_RED, "GetLullabyDataSize failed");
                    continue;
                }
                stLullabyInfo.u8FileType = 0;
                m_mapLullabyInfo.insert(std::pair<unsigned char, LullabyInfo_S>(u8Index, stLullabyInfo));
            }
        }

        closedir(pd);
    }
    
#if 1//def _SUPPORT_DEVICE_SDCARD_
    m_strCustomPath = boost::str(boost::format("%1%/lullaby/") % EXTEND_MOUNT_DIR);
    m_strCustomInfoPath = boost::str(boost::format("%1%/lullaby/CustomLullaby.info") % EXTEND_MOUNT_DIR);
    if(pIpcJParmManage().getFuncSwitch()->RecToFileEnable && (CHddManage::Instance()->GetValidHddNum() > 0))
    {
        hddinfo_t *stHddInfo = CHddManage::Instance()->GetHddInfo();
        if(stHddInfo->exist && ((stHddInfo->status == HDDS_OK) || (stHddInfo->status == HDDS_FULL)))
        {
            m_bSupportCustomLullaby = true;

            if(-1 == access(m_strCustomPath.c_str(), 0))
            {
                
                if(false == MakeDirectory(m_strCustomPath.c_str()))
                {
                    CDEBUG(DBG_COLOR_RED, "MakeDirectory %s failed", m_strCustomPath.c_str());
                    m_bSupportCustomLullaby = false;
                }
            }
            else if(-1 != access(m_strCustomInfoPath.c_str(), 0))
            {
                
                FILE *fp = fopen(m_strCustomInfoPath.c_str(), "rb");
                if(fp == NULL)
                {
                    CDEBUG(DBG_COLOR_RED, "Open %s failed, err:%s", m_strCustomInfoPath.c_str(), strerror(errno));
                    return false;
                }

                
                u8Index++;

                while(1)
                {
                    LullabyInfo_S stLullabyInfo {};
                    int s32ReadSize = fread(&stLullabyInfo, sizeof(LullabyInfo_S), 1, fp);
                    if(s32ReadSize == 0)
                    {
                        break;
                    }
                    else if(s32ReadSize < 0)
                    {
                        CDEBUG(DBG_COLOR_RED, "fread %s failed, s32ReadSize = %d, err:%s", m_strCustomInfoPath.c_str(), s32ReadSize, strerror(errno));
                        break;
                    }
                    
                    m_mapLullabyInfo.insert(std::pair<unsigned char, LullabyInfo_S>(u8Index, stLullabyInfo));
                    u8Index++;
                }

                fclose(fp);
            }
        }
    }
#endif

    DEBUG("m_bSupportEditPresetLullaby = %d, m_bSupportCustomLullaby = %d", m_bSupportEditPresetLullaby, m_bSupportCustomLullaby);
    for(auto iter = m_mapLullabyInfo.begin(); iter != m_mapLullabyInfo.end(); iter++)
    {
        DEBUG("u8Index = %d, u8FileType = %d, u32FileSize[0] = %d, u32FileSize[1] = %d, s8LullabyName:%s, s8FilePath:%s", 
                iter->first, iter->second.u8FileType, iter->second.u32FileSize[0], iter->second.u32FileSize[1], 
                iter->second.s8LullabyName, iter->second.s8FilePath);
    }
    return true;
}

/**
  */
bool LullabyManage::GetLullabyDataSize(std::string strFileName, unsigned long int u32FileSize[2])
{
    FILE *fp = fopen(strFileName.c_str(), "rb");
    if(NULL == fp)
    {
        CDEBUG(DBG_COLOR_RED, "Open %s failed, err:%s", strFileName.c_str(), strerror(errno));
        return false;
    }
    
    struct stat stInfo {};
    stat(strFileName.c_str(), &stInfo);
    u32FileSize[0] = stInfo.st_size * 5;    
    u32FileSize[1] = stInfo.st_size;

    std::vector<unsigned char> vReadData(u32FileSize[1], 0x0);
    if(fread(vReadData.data(), u32FileSize[1], 1, fp) < 0)
    {
        CDEBUG(DBG_COLOR_RED, "fread failed");
        fclose(fp);
        return false;
    }

    fclose(fp);

    std::vector<unsigned char> vUncompressData(u32FileSize[0], 0x0);
    int ret = Z_OK;
    if(ret = uncompress(vUncompressData.data(), &u32FileSize[0], vReadData.data(), vReadData.size()))
    {
        CDEBUG(DBG_COLOR_RED, "uncompress failed, ret = %d", ret);
        return false;
    }
    
    return true;
}

/**
 
 */
void LullabyManage::PlayLullabyEndCb(void *pPara)
{
	LullabyManage *pLullabyManage = (LullabyManage *)pPara;
    pLullabyManage->m_u8PlayingIndex = 0xff;
    RsCloud::Instance()->PushDevStatus();
    return NULL;
}

/**
  */
int LullabyManage::PlayLullaby(unsigned char u8Index)
{
    RsMuteLock::RsObjLock OperateLock(m_OperateLullabyLock);
    if (MediaManage::Instance()->IsDualTalkWorking())
    {
        CDEBUG(DBG_COLOR_RED, "DualTalk is working");
        return -2;
    }
    if(m_mapLullabyInfo.end() == m_mapLullabyInfo.find(u8Index))
    {
        CDEBUG(DBG_COLOR_RED, "Not fonud index %d", u8Index);
        return -3;
    }

    
    if((pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag) && \
	    (!CHK_BIT_UNINT(&LightSiren_Manager::Instance()->pstManagerHandle->m_u32Siren, LightSiren_Manager::LSM_MAX)))
	{
        LightSiren_Manager::Instance()->processSirenOff();
	}
    FILE *fp = fopen(m_mapLullabyInfo[u8Index].s8FilePath, "rb");
    if(NULL == fp)
    {
        CDEBUG(DBG_COLOR_RED, "Open %s failed, err:%s", m_mapLullabyInfo[u8Index].s8FilePath, strerror(errno));
        return -1;
    }
    std::vector<char> vReadData(m_mapLullabyInfo[u8Index].u32FileSize[1], 0x0);
    int s32ReadSize = fread(vReadData.data(), m_mapLullabyInfo[u8Index].u32FileSize[1], 1, fp);
    fclose(fp);
        if(s32ReadSize <= 0)
    {
        CDEBUG(DBG_COLOR_RED, "fread failed, s32ReadSize = %d", s32ReadSize);
        return -1;
    }
    unsigned long int u32FileSize = m_mapLullabyInfo[u8Index].u32FileSize[0];
    std::vector<char> vUncompressData(u32FileSize, 0x0);
    int ret = Z_OK;
    if(ret != uncompress((unsigned char *)vUncompressData.data(), &u32FileSize, (unsigned char *)vReadData.data(), vReadData.size()))
    {
        CDEBUG(DBG_COLOR_RED, "uncompress failed");
        return -1;
    }

    SdkCp::AudioPlayParam_S stAudioParam{};
    stAudioParam.ePlayMode = SdkCp::LOOP_PLAY_E;
    stAudioParam.fPlayEndCb = std::bind(&PlayLullabyEndCb, this);
    SdkCp::StartAudioPlay(pstAudioParam);
    SdkCp::AddAudioPlayData(vUncompressData.data(), vUncompressData.size(), SdkCp::PCM_E);
    
    SpeakerManage::Instance()->Control(true);
    
    m_u8PlayingIndex = u8Index;

    RsCloud::Instance()->PushDevStatus();
    
    CDEBUG(DBG_COLOR_RED, "Play u8Index = %d ok", u8Index);

    return 0;
}

/**
 
 
 
 */
bool LullabyManage::StopPlayLullaby(unsigned char u8Index)
{
    RsMuteLock::RsObjLock OperateLock(m_OperateLullabyLock);

    if(m_u8PlayingIndex != u8Index)
    {
        CDEBUG(DBG_COLOR_RED, "u8Index = %d not playing", u8Index);
        return false;
    }

	Sdkcp::Media::StopAudioPlay();
    
    m_u8PlayingIndex = 0xff;
    RsCloud::Instance()->PushDevStatus();

    CDEBUG(DBG_COLOR_RED, "Stop u8Index = %d ok", u8Index);
    return true;
}

void LullabyManage::HandleAddError()
{
    CDEBUG(DBG_COLOR_RED, "m_u8AddingIndex = %d add error", m_u8AddingIndex);
    
    
    if(m_u32AddTimerId > 0)
    {
        TimerPool::killTimer(m_u32AddTimerId);
        m_u32AddTimerId = 0;
    }

    
    DeleteLullaby(m_u8AddingIndex);
    m_u8AddingIndex = 0xff;
}

/**
  */
int LullabyManage::AddLullabyInfo(LullabyInfo_S stLullabyInfo)
{
    RsMuteLock::RsObjLock OperateLock(m_OperateLullabyLock);

    if((m_bSupportEditPresetLullaby == false) && (m_bSupportCustomLullaby == false))
    {
        CDEBUG(DBG_COLOR_RED, "Not support custom lullaby currently");
        return -1;
    }
    
    if(m_u8AddingIndex != 0xff)
    {
        CDEBUG(DBG_COLOR_RED, "Adding another lullaby");
        return -1;
    }

    if(m_mapLullabyInfo.size() >= MAX_LULLABY_NUM)
    {
        CDEBUG(DBG_COLOR_RED, "Has reached the maximum");
        return -1;
    }

    int s32Index = 0;

    for(unsigned int i = 0; i < MAX_LULLABY_NUM; i++)
    {
        if(m_mapLullabyInfo.end() != m_mapLullabyInfo.find(i))
        {
            continue;
        }
        else
        {
            s32Index = i;
            rs_sprintf_s(stLullabyInfo.s8FilePath, sizeof(stLullabyInfo.s8FilePath), "%s/Lullaby_RsL%d", m_strCustomPath.c_str(), s32Index);
            m_mapLullabyInfo.insert(std::pair<unsigned char, LullabyInfo_S>(i, stLullabyInfo));
        }
    }

    
    m_u8AddingIndex = s32Index;
    if(m_u32AddTimerId == 0)
    {
        m_u32AddTimerId = TimerPool::startTimer(10*1000, std::bind(&LullabyManage::HandleAddError, this), TimerDriverType("7HandleAddError"), 0);
    }
    
    DEBUG("Add info ok, s32Index = %d, u8FileType = %d, s8LullabyName:%s, s8FilePath:%s", 
            s32Index, stLullabyInfo.u8FileType, stLullabyInfo.s8LullabyName, stLullabyInfo.s8FilePath);
    return s32Index;
}

/**
  */
bool LullabyManage::AddLullabyData(unsigned char u8Index, const std::string &strData, bool bLastPacket)
{
    RsMuteLock::RsObjLock OperateLock(m_OperateLullabyLock);

    if((m_bSupportEditPresetLullaby == false) && (m_bSupportCustomLullaby == false))
    {
        CDEBUG(DBG_COLOR_RED, "Not support custom lullaby currently");
        return false;
    }
    
    DEBUG("Index = %d, Data size = %d, bLastPacket = %d", u8Index, strData.size(), bLastPacket);

    do
    {
        if((u8Index != m_u8AddingIndex) || (m_mapLullabyInfo.end() == m_mapLullabyInfo.find(u8Index)))
        {
            CDEBUG(DBG_COLOR_RED, "Please add lullaby info first");
            break;
        }

        
        if(m_u32AddTimerId > 0)
        {
            TimerPool::killTimer(m_u32AddTimerId);
            m_u32AddTimerId = 0;
        }

        
        std::string strTmpFileName = m_mapLullabyInfo[u8Index].s8FilePath;
        strTmpFileName += "_Tmp";
        FILE *fp = fopen(strTmpFileName.c_str(), "a");
        if(NULL == fp)
        {
            CDEBUG(DBG_COLOR_RED, "Open %s failed, err:%s", strTmpFileName.c_str(), strerror(errno));
            break;
        }
        
        if(fwrite(strData.c_str(), strData.size(), 1, fp) <= 0)
        {
            fclose(fp);
            CDEBUG(DBG_COLOR_RED, "fwrite failed");
            break;
        }
        
        fclose(fp);

        if(bLastPacket)
        {
            m_u8AddingIndex = 0xff;

            
            FILE *fp_tmp = fopen(strTmpFileName.c_str(), "rb");
            if(NULL == fp_tmp)
            {
                CDEBUG(DBG_COLOR_RED, "Open %s failed, err:%s", strTmpFileName.c_str(), strerror(errno));
                break;
            }

            struct stat stInfo {};
            stat(strTmpFileName.c_str(), &stInfo);
            
            unsigned long int u32Size = stInfo.st_size;
            std::vector<char> vReadData(u32Size, 0x0);
            if(fread(vReadData.data(), u32Size, 1, fp_tmp) <= 0)
            {
                CDEBUG(DBG_COLOR_RED, "fread failed");
                fclose(fp_tmp);
                break;
            }
            
            fclose(fp_tmp);
            
            std::vector<char> vDecodeData(sl::crypto::base64::decoded_size(vReadData.data(), vReadData.size()), 0x0);
            if(!sl::crypto::base64::decode(vReadData.data(), vReadData.size(), vDecodeData.data(), vDecodeData.size()))
            {
                CDEBUG(DBG_COLOR_RED, "decode failed");
                break;
            }
            
            
            std::vector<char> vCompressData(u32Size, 0x0);
            if(Z_OK != compress((unsigned char *)vCompressData.data(), &u32Size, (unsigned char *)vDecodeData.data(), vDecodeData.size()))
            {
                CDEBUG(DBG_COLOR_RED, "compress failed");
                break;
            }

            FILE *fp_data = fopen(m_mapLullabyInfo[u8Index].s8FilePath, "wb");
            if(NULL == fp_data)
            {
                CDEBUG(DBG_COLOR_RED, "Open %s failed, err:%s", m_mapLullabyInfo[u8Index].s8FilePath, strerror(errno));
                break;
            }

            if(fwrite(vCompressData.data(), u32Size, 1, fp_data) <= 0)
            {
                CDEBUG(DBG_COLOR_RED, "fwrite failed");
                fclose(fp_data);
                break;
            }
            
            fclose(fp_data);
            m_mapLullabyInfo[u8Index].u32FileSize[0] = vDecodeData.size();
            m_mapLullabyInfo[u8Index].u32FileSize[1] = u32Size;

            
            if(false == UpdateCustomInfo())
            {
                CDEBUG(DBG_COLOR_RED, "UpdateCustomInfo failed");
                break;
            }

            
            if(-1 == remove(strTmpFileName.c_str()))
            {
                CDEBUG(DBG_COLOR_RED, "remove %s failed, err:%s", strTmpFileName.c_str(), strerror(errno));
                break;
            }

            
            Cmder::system("sync");
            return true;
        }
        else
        {
            
            if(m_u32AddTimerId == 0)
            {
                m_u32AddTimerId = TimerPool::startTimer(10*1000, std::bind(&LullabyManage::HandleAddError, this), TimerDriverType("8HandleAddError", 0);
            }
            
            return true;
        }
    }while(0);

    
    TimerPool::singleShot(10, std::bind(&LullabyManage::HandleAddError, this));
    return false;
}

/**
 
 
 
 */
bool LullabyManage::DeleteLullaby(unsigned char u8Index)
{
    RsMuteLock::RsObjLock OperateLock(m_OperateLullabyLock);
    
    DEBUG("u8Index = %d", u8Index);

    
    if(m_u8PlayingIndex == u8Index)
    {
        CDEBUG(DBG_COLOR_YELLOW, "Lullaby is playing, stop first");

        Sdkcp::Media::StopAudioPlay();

        m_u8PlayingIndex = 0xff;
        RsCloud::Instance()->PushDevStatus();
    }

    auto iter = m_mapLullabyInfo.find(u8Index);
    if(iter == m_mapLullabyInfo.end())
    {
        CDEBUG(DBG_COLOR_RED, "Not found index %d", u8Index);
        return false;
    }
    else if((m_bSupportEditPresetLullaby == false) && (m_mapLullabyInfo[u8Index].u8FileType == 0))
    {
        CDEBUG(DBG_COLOR_RED, "Can not delete preset lullaby");
        return false;
    }
    else
    {
        std::string strTmpFileName = m_mapLullabyInfo[u8Index].s8FilePath;
        strTmpFileName += "_Tmp";
        if((-1 != access(strTmpFileName.c_str(), 0)) && (-1 == remove(strTmpFileName.c_str())))
        {
            CDEBUG(DBG_COLOR_RED, "remove %s failed, err:%s", strTmpFileName.c_str() ,strerror(errno));
            return false;
        }

        if((-1 != access(m_mapLullabyInfo[u8Index].s8FilePath, 0)) && \
            (-1 == remove(m_mapLullabyInfo[u8Index].s8FilePath)))
        {
            CDEBUG(DBG_COLOR_RED, "remove %s failed, err:%s", m_mapLullabyInfo[u8Index].s8FilePath ,strerror(errno));
            return false;
        }
        
        m_mapLullabyInfo.erase(iter);
    }

    
    if(false == UpdateCustomInfo())
    {
        CDEBUG(DBG_COLOR_RED, "UpdateCustomInfo failed");
        return false;
    }

    
    Cmder::system("sync");
    return true;
}

/**
  */
bool LullabyManage::EditLullabyInfo(unsigned char u8Index, LullabyInfo_S &stLullabyInfo)
{
    RsMuteLock::RsObjLock OperateLock(m_OperateLullabyLock);
    
    DEBUG("u8Index = %d", u8Index);

    
    if(m_u8PlayingIndex == u8Index)
    {
        CDEBUG(DBG_COLOR_YELLOW, "Lullaby is playing, stop first");
        
        Sdkcp::Media::StopAudioPlay();
        
        m_u8PlayingIndex = 0xff;
        RsCloud::Instance()->PushDevStatus();
    }

    if(m_mapLullabyInfo.end() != m_mapLullabyInfo.find(u8Index))
    {
        if((m_bSupportEditPresetLullaby == false) && (m_mapLullabyInfo[u8Index].u8FileType == 0))
        {
            CDEBUG(DBG_COLOR_RED, "Can not edit preset lullaby");
            return false;
        }
        else if(strcmp(m_mapLullabyInfo[u8Index].s8LullabyName, stLullabyInfo.s8LullabyName))
        {
            CDEBUG(DBG_COLOR_YELLOW, "Change lullaby[%d] name : %s -> %s", u8Index, m_mapLullabyInfo[u8Index].s8LullabyName, stLullabyInfo.s8LullabyName);

            rs_memset_s(m_mapLullabyInfo[u8Index].s8LullabyName, sizeof(m_mapLullabyInfo[u8Index].s8LullabyName), 0, sizeof(m_mapLullabyInfo[u8Index].s8LullabyName));
            rs_strcpy_s(m_mapLullabyInfo[u8Index].s8LullabyName, sizeof(m_mapLullabyInfo[u8Index].s8LullabyName), stLullabyInfo.s8LullabyName);

            
            if(false == UpdateCustomInfo())
            {
                CDEBUG(DBG_COLOR_RED, "UpdateCustomInfo failed");
                return false;
            }
        }
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "Not found index %d", u8Index);
        return false;
    }
    
    
    Cmder::system("sync");
    return true;
}

/**
 
 
 */
bool LullabyManage::UpdateCustomInfo()
{
    if(m_bSupportCustomLullaby == false)
    {
        CDEBUG(DBG_COLOR_RED, "Not support custom lullaby currently");
        return false;
    }
    
    FILE *fp = fopen(m_strCustomInfoPath.c_str(), "wb");
    if(fp == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "Open %s failed, err:%s", m_strCustomInfoPath.c_str(), strerror(errno));
        return false;
    }
    
    for(auto iter = m_mapLullabyInfo.begin(); iter != m_mapLullabyInfo.end(); iter++)
    {
        if(iter->second.u8FileType == 1)
        {
            if(fwrite(&(iter->second), sizeof(LullabyInfo_S), 1, fp) <= 0)
            {
                CDEBUG(DBG_COLOR_RED, "fwrite failed, err:%s, s8LullabyName:%s", strerror(errno), iter->second.s8LullabyName);
            }
        }
    }

    fclose(fp);
    
    DEBUG("Ok");
    return true;
}
#endif

