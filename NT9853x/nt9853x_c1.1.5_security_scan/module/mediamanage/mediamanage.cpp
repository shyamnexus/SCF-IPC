#include "mediamanage.h"
#include "json_param_manage.h"
#include "mainthread.h"
#include "lightsiren_manager.h"
#include "speakermanage.h"
#include "RSFrame.h"
#include <rs_buffer/rs_buffer.h>
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
#include "pub_metadata.h"
#endif
#ifdef _SUPPORT_STREAM_THUMBNAIL_
#include "thumbnailmanage.h"
#endif
#include "soft_dog.h"
#ifdef SECURE_RSBUFFER
#include "streamcipher.h"
#endif
#ifdef _SUPPORT_INT_V3_
#include "intelligent.h"
#endif
#include "sensormanage.h"
#include "sdkcp_api.h"
#include "systimemanage.h"
#include "rsapplyparams.h"
#include "product_category_manage.h"
#include "audioplay_user.h"
#include <fstream>
#include <sstream>

extern std::map<unsigned int, const boost::shared_ptr<rs_buffer::sync_write>> g_syncWriterId[MAX_CHN_NUM];
 void MediaManage::VencCb(unsigned char u8Chn, SdkCp::StreamType_E eStreamType, const void *pRsFrameHead,
                         const std::vector<const void *> &vData)
{
    MENC_STREAM_TYPE_E eType = MENC_TYPE_BUTT;

    if (eStreamType == SdkCp::MAIN_STREAM_E)
        eType = MENC_TYPE_BIGSTREAM;
    else if (eStreamType == SdkCp::SUB_STREAM_E)
        eType = MENC_TYPE_SMALLSTREAM;
    else if ((eStreamType == SdkCp::MOBILE_STREAM_E) && IsChnSupportMobileStream(u8Chn))
        eType = MENC_TYPE_MOBILESTREAM;
    else
    {
        CDEBUG(DBG_COLOR_RED, "[CH%d] Not match eStreamType = %d", u8Chn + 1, eStreamType);
        return;
    }

    if (g_syncWriterId[u8Chn][eType] == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "[CH%d] g_syncWriterId is null, eType = %d", u8Chn + 1, eType);
        return;
    }

    const RSFrameHead *pstFrameHead = (const RSFrameHead *)pRsFrameHead;

    
    if (PC_STATE_MISMATCHED == ProductCategoryManage::Instance()->GetProductCategoryState())
    {
        if ((eType == MENC_TYPE_BIGSTREAM) && (pstFrameHead->FrameType == RSIFrame))
            CDEBUG(DBG_COLOR_RED, "Product category not match");

        return;
    }

    std::vector<hl::buffer_view> vBuffer{}, vEncryptBuffer{}, vMetadataBuffer{};

    
    vBuffer.push_back(hl::buffer_view(pstFrameHead, sizeof(RSFrameHead)));
    for (const auto &pair : vData)
    {
        const iovec *pstIovec = (const iovec *)pair;
        vBuffer.push_back(hl::buffer_view(pstIovec->iov_base, pstIovec->iov_len));
    }

    
#ifdef SECURE_RSBUFFER
    std::vector<char> vEncryptHead{};
    std::vector<char> vEncryptData{};

    if ((pstFrameHead->FrameType == RSIFrame) && StreamCipher::Instance()->needEncrypt())
    {
        
        vEncryptHead.assign((char *)pstFrameHead, (char *)pstFrameHead + sizeof(RSFrameHead));
        RSFrameHead *pstEncryptHead = (RSFrameHead *)vEncryptHead.data();
        pstEncryptHead->FrameType = RSCBC256IFrame;

        
        unsigned short u16DataSize = 0;
        std::vector<char> vSrcData(256, 0);

        for (const auto &pair : vData)
        {
            const iovec *pstIovec = (const iovec *)pair;

            if (u16DataSize + pstIovec->iov_len < 256)
            {
                rs_memcpy_s(vSrcData.data() + u16DataSize, vSrcData.size() - u16DataSize,
                            pstIovec->iov_base, pstIovec->iov_len);
                u16DataSize += pstIovec->iov_len;
            }
            else
            {
                rs_memcpy_s(vSrcData.data() + u16DataSize, vSrcData.size() - u16DataSize,
                            pstIovec->iov_base, 256 - u16DataSize);
                u16DataSize = 256;
                break;
            }
        }

        
        if (u16DataSize == 256)
        {
            vEncryptData.resize(256, 0);

            if (StreamCipher::Instance()->encrypt(vSrcData.data(), vEncryptData.data(),
                                                  vSrcData.size(), pstEncryptHead->Time))
            {
                vEncryptBuffer.push_back(hl::buffer_view(pstEncryptHead, sizeof(RSFrameHead)));
                vEncryptBuffer.push_back(hl::buffer_view(vEncryptData.data(), vEncryptData.size()));
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "[CH%d] encrypt failed, eStreamType = %d, FrameSize = %d",
                       u8Chn + 1, eStreamType, pstEncryptHead->FrameSize);
            }
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "[CH%d] Data invaild, eStreamType = %d, u16DataSize = %d",
                   u8Chn + 1, eStreamType, u16DataSize);
        }
    }
#endif

    
#ifdef _SUPPORT_RTSP_METADATA_STREAM_
    std::queue<std::vector<char>> qFrame = pub_common::cfgMeta::alarm_read(u8Chn, eType);
    if (false == qFrame.empty())
    {
        vMetadataBuffer.push_back(hl::buffer_view(qFrame.front().data(), qFrame.front().size()));
        vMetadataBuffer.push_back(hl::buffer_view(qFrame.back().data(), qFrame.back().size()));
    }
#endif

    g_syncWriterId[u8Chn][eType]->write(vBuffer.data(), vBuffer.size(),
                                        vEncryptBuffer.data(), vEncryptBuffer.size(),
                                        vMetadataBuffer.data(), vMetadataBuffer.size());

    if (false == vData.empty())
    {
        if (eStreamType == SdkCp::MAIN_STREAM_E)
            SoftDog::Instance()->Feed(SoftDog::WRITEBUFFER_MAIN_E, u8Chn);
        else if (eStreamType == SdkCp::SUB_STREAM_E)
            SoftDog::Instance()->Feed(SoftDog::WRITEBUFFER_SUB_E, u8Chn);
    }
}
 void MediaManage::ThumbnailCb(unsigned char u8Chn, const void *pRsFrameHead, const std::vector<const void *> &vData)
{
#ifdef _SUPPORT_STREAM_THUMBNAIL_
    const RSFrameHead *pstFrameHead = (const RSFrameHead *)pRsFrameHead;

    std::shared_ptr<ThumbnailData_S> pstThumbnailData = std::make_shared<ThumbnailData_S>();
    rs_memcpy_s(&pstThumbnailData->stFrameHead, sizeof(pstThumbnailData->stFrameHead), pstFrameHead, sizeof(RSFrameHead));

    pstThumbnailData->vImageData.resize(pstFrameHead->FrameSize, 0);
    unsigned int u32Offset = 0;

    for (const auto &pair : vData)
    {
        const iovec *pstIovec = (const iovec *)pair;
        rs_memcpy_s(pstThumbnailData->vImageData.data() + u32Offset, pstThumbnailData->vImageData.size() - u32Offset,
                    pstIovec->iov_base, pstIovec->iov_len);
        u32Offset += pstIovec->iov_len;
    }

    ThumbnailManage::Instance()->AddThumbnailData(u8Chn, pstThumbnailData);
#endif
}
 void MediaManage::AencCb(unsigned char u8Chn, SdkCp::StreamType_E eStreamType, const void *pRsFrameHead,
                         const void *pData)
{
    MENC_STREAM_TYPE_E eType = MENC_TYPE_BUTT;

    if (eStreamType == SdkCp::MAIN_STREAM_E)
        eType = MENC_TYPE_BIGSTREAM;
    else if (eStreamType == SdkCp::SUB_STREAM_E)
        eType = MENC_TYPE_SMALLSTREAM;
    else if ((eStreamType == SdkCp::MOBILE_STREAM_E) && IsChnSupportMobileStream(u8Chn))
        eType = MENC_TYPE_MOBILESTREAM;
    else if (eStreamType == SdkCp::DUALTALK_STREAM_E)
        eType = MENC_TYPE_TALK;
    else
    {
        CDEBUG(DBG_COLOR_RED, "[CH%d] Not match eStreamType = %d", u8Chn + 1, eStreamType);
        return;
    }

    if (g_syncWriterId[u8Chn][eType] == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "[CH%d] g_syncWriterId is null, eType = %d", u8Chn + 1, eType);
        return;
    }

    const iovec *pstIovec = (const iovec *)pData;

    
    
    std::vector<char> vPrivacyAudio{};
#ifdef _SUPPORT_PIC_PRIVACY_
    if (pIpcJParmManage().getFuncSwitch()->SupportInprivateMode)
    {
        const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
        GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);

        if (pstOsdParam[u8Chn][OSD_CHN_PRIVACY_PIC].OSDSwitch)
            vPrivacyAudio.resize(pstIovec->iov_len, 0xD5);
    }
#endif

    const RSFrameHead *pstFrameHead = (const RSFrameHead *)pRsFrameHead;
    std::vector<hl::buffer_view> vEncryptBuffer{};

    
    std::vector<hl::buffer_view> vBuffer{hl::buffer_view(pstFrameHead, sizeof(RSFrameHead)),
                                         hl::buffer_view(vPrivacyAudio.empty() ? pstIovec->iov_base : vPrivacyAudio.data(), pstIovec->iov_len)};

    
#ifdef SECURE_RSBUFFER
    std::vector<char> vEncryptHead{};
    std::vector<char> vEncryptData{};

    if (StreamCipher::Instance()->needEncrypt())
    {
        
        vEncryptHead.assign((char *)pstFrameHead, (char *)pstFrameHead + sizeof(RSFrameHead));
        RSFrameHead *pstEncryptHead = (RSFrameHead *)vEncryptHead.data();
        pstEncryptHead->FrameType = RSCBC256AFrame;

        
        if (vPrivacyAudio.empty())
            vEncryptData.assign((char *)pstIovec->iov_base, (char *)pstIovec->iov_base + pstIovec->iov_len);
        else
            vEncryptData = vPrivacyAudio;

        unsigned char u8Offset = pstEncryptHead->FrameSize % 16;
        std::vector<char> vOutData(pstEncryptHead->FrameSize - u8Offset, 0);

        if (StreamCipher::Instance()->encrypt(vEncryptData.data() + u8Offset, vOutData.data(),
                                              pstIovec->iov_len - u8Offset, pstEncryptHead->Time))
        {
            rs_memcpy_s(vEncryptData.data() + u8Offset, pstIovec->iov_len - u8Offset,
                        vOutData.data(), vOutData.size());

            vEncryptBuffer = {hl::buffer_view(pstEncryptHead, sizeof(RSFrameHead)),
                              hl::buffer_view(vEncryptData.data(), pstIovec->iov_len)};
        }
        else
        {
            CDEBUG(DBG_COLOR_RED, "[CH%d] encrypt failed, eStreamType = %d, FrameSize = %d",
                   u8Chn + 1, eStreamType, pstEncryptHead->FrameSize);
        }
    }
#endif

    g_syncWriterId[u8Chn][eType]->write(vBuffer.data(), vBuffer.size(),
                                        vEncryptBuffer.data(), vEncryptBuffer.size(),
                                        NULL, 0);
}


void MediaManage::Init()
{
    
#ifdef __PLATFORM_NT9853X__
    if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable)
    {
        const IpcSysJsonPara::FishEyeParam_t *pstFisheyeParam = NULL;
        GetStructPtrM(pstFisheyeParam, IpcSysJsonPara::FishEyeParam_t, IpcSysJsonPara::TYPE_FISHEYE_SET);
        int chnNum = GetMaxChnNum();
        if(chnNum > MAX_CHN_NUM)
        {
            chnNum = MAX_CHN_NUM;
        }
        for (unsigned char u8Chn = 0; u8Chn < chnNum; u8Chn++)
        {
            if (pstFisheyeParam->HwDecodeEnable && (m_pstFishEyePtz[u8Chn] == NULL) &&
                ((pstFisheyeParam->DisplayMode == 5) || ((pstFisheyeParam->DisplayMode == 6) && (u8Chn != 0))))
            {
                m_pstFishEyePtz[u8Chn] = new FishEyePtz(u8Chn);
            }
        }
    }
#endif

    
    for (unsigned char u8Chn = 0; u8Chn < GetMaxChnNum(); u8Chn++)
    {
        SoftDog::Instance()->Feed(SoftDog::WRITEBUFFER_MAIN_E, u8Chn);
        SoftDog::Instance()->Feed(SoftDog::WRITEBUFFER_SUB_E, u8Chn);
    }

    DEBUG("ok");
}


void MediaManage::DeInit()
{
    
#ifdef __PLATFORM_NT9853X__
    if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable)
    {
        int chnNum = GetMaxChnNum();
        if(chnNum > MAX_CHN_NUM)
        {
            chnNum = MAX_CHN_NUM;
        }
        for (unsigned char u8Chn = 0; u8Chn < chnNum; u8Chn++)
        {
            if (m_pstFishEyePtz[u8Chn] == NULL)
            {
                delete m_pstFishEyePtz[u8Chn];
                m_pstFishEyePtz[u8Chn] = NULL;
            }
        }
    }
#endif

    DEBUG("ok");
}
 bool MediaManage::StreamForceIFrame(unsigned char u8Chn, MENC_STREAM_TYPE_E eType)
{
    if ((eType == MENC_TYPE_MOBILESTREAM) && (false == IsChnSupportMobileStream(u8Chn)))
        return false;

    if (eType == MENC_TYPE_BIGSTREAM)
        return SdkCp::StreamForceIFrame(u8Chn, SdkCp::MAIN_STREAM_E);
    else if (eType == MENC_TYPE_SMALLSTREAM)
        return SdkCp::StreamForceIFrame(u8Chn, SdkCp::SUB_STREAM_E);
    else if (eType == MENC_TYPE_MOBILESTREAM)
        return SdkCp::StreamForceIFrame(u8Chn, SdkCp::MOBILE_STREAM_E);
    else
        CDEBUG(DBG_COLOR_RED, "[CH%d] Not match eType = %d", u8Chn + 1, eType);

    return false;
}



bool MediaManage::StartDualTalk()
{
    
    if (false == pIpcJParmManage().getFuncSwitch()->DualTalkEnable)
    {
        CDEBUG(DBG_COLOR_RED, "Not support dualtalk");
        return false;
    }

    
    if (1 != AudioPlayUser::Instance()->ApplyAudioPlay(AudioPlayUser::USER_DUALTALK_E))
    {
        CDEBUG(DBG_COLOR_RED, "ApplyAudioPlay failed");
        return false;
    }

    
    {
        const IpcSysJsonPara::VolumeParam_t *pstVolumeParam = NULL;
        GetStructPtrM(pstVolumeParam, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);

        SdkCp::AudioOutParam_S stParam{};
        stParam.u8Volume = pstVolumeParam->LineOutVolume * 10;
        SdkCp::SetParam(0, SdkCp::AUDIO_OUT_PARAM_E, &stParam, true);
    }

    
    SdkCp::AudioPlayParam_S stParam{};
    stParam.ePlayMode = SdkCp::REAL_PLAY_E;
    stParam.bDualTalk = true;
    if (false == SdkCp::StartAudioPlay(&stParam))
    {
        CDEBUG(DBG_COLOR_RED, "StartAudioPlay failed");
        AudioPlayUser::Instance()->EndAudioPlay(AudioPlayUser::USER_DUALTALK_E);
        return false;
    }

    
    if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        SpeakerManage::Instance()->Control(true);
    }

    DEBUG("ok");
    return true;
}



bool MediaManage::StopDualTalk()
{
    if (AudioPlayUser::USER_DUALTALK_E != AudioPlayUser::Instance()->GetAudioPlayUser())
    {
        CDEBUG(DBG_COLOR_RED, "USER_DUALTALK_E not working");
        return false;
    }

    
    if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        SpeakerManage::Instance()->Control(false);
    }

    
    SdkCp::StopAudioPlay();

    
    AudioPlayUser::Instance()->EndAudioPlay(AudioPlayUser::USER_DUALTALK_E);

    DEBUG("ok");
    return true;
}
 bool MediaManage::SendDualTalkData(const char *pu8Data, unsigned int u32Size, unsigned int u32AudioType)
{
    if (AudioPlayUser::USER_DUALTALK_E != AudioPlayUser::Instance()->GetAudioPlayUser())
    {
        CDEBUG(DBG_COLOR_RED, "USER_DUALTALK_E is not working");
        return false;
    }

    if (u32AudioType == RSAudioEncodeG711A)
        SdkCp::AddAudioPlayData(pu8Data, u32Size, SdkCp::G711A_E);
    else if (u32AudioType == RSAudioEncodeG711U)
        SdkCp::AddAudioPlayData(pu8Data, u32Size, SdkCp::G711U_E);
    else if (u32AudioType == RSAudioEncodePCM)
        SdkCp::AddAudioPlayData(pu8Data, u32Size, SdkCp::PCM_E);
    else
        SdkCp::AddAudioPlayData(pu8Data, u32Size);

    return true;
}


void MediaManage::StopVoicePrompts()
{
    if (AudioPlayUser::USER_VOICE_PROMPTS_E != AudioPlayUser::Instance()->GetAudioPlayUser())
    {
        CDEBUG(DBG_COLOR_RED, "USER_VOICE_PROMPTS_E is not working");
        return;
    }

    TimerPool::killTimer(m_s32VoicePromptsTimerId);

    if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        SpeakerManage::Instance()->Control(false);
    }

    SdkCp::StopAudioPlay();

    m_u8VoicePromptsVolume = 0xff;
    m_s32VoicePromptsTimerId = -1;

    
    AudioPlayUser::Instance()->EndAudioPlay(AudioPlayUser::USER_VOICE_PROMPTS_E);

    DEBUG("ok");
}
 void MediaManage::PlayVoicePrompts(const char *ps8Data, unsigned int u32Size, unsigned char u8Volume)
{
    
    if (AudioPlayUser::USER_VOICE_PROMPTS_E != AudioPlayUser::Instance()->GetAudioPlayUser())
    {
        
        if (1 != AudioPlayUser::Instance()->ApplyAudioPlay(AudioPlayUser::USER_VOICE_PROMPTS_E))
        {
            CDEBUG(DBG_COLOR_RED, "ApplyAudioPlay failed");
            return;
        }

        
        SdkCp::AudioPlayParam_S stAudioParam{};
        stAudioParam.ePlayMode = SdkCp::REAL_PLAY_E;
        if (false == SdkCp::StartAudioPlay(&stAudioParam))
        {
            CDEBUG(DBG_COLOR_RED, "StartAudioPlay failed, u32Size = %d", u32Size);
            AudioPlayUser::Instance()->EndAudioPlay(AudioPlayUser::USER_DUALTALK_E);
            return;
        }

        
        if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
        {
            SpeakerManage::Instance()->Control(true);
        }

        
        m_s32VoicePromptsTimerId = TimerPool::singleShot(10000, std::bind(&MediaManage::StopVoicePrompts, this));

        DEBUG("m_s32VoicePromptsTimerId = %d", m_s32VoicePromptsTimerId);
    }
    else
    {
        TimerPool::resetTimer(m_s32VoicePromptsTimerId);
    }

    
    if (u8Volume != m_u8VoicePromptsVolume)
    {
        DEBUG("m_u8VoicePromptsVolume = %d, u8Volume = %d", m_u8VoicePromptsVolume, u8Volume);

        SdkCp::AudioOutParam_S stParam{};
        stParam.u8Volume = u8Volume;
        SdkCp::SetParam(0, SdkCp::AUDIO_OUT_PARAM_E, &stParam, true);

        m_u8VoicePromptsVolume = u8Volume;
    }

    
    unsigned int u32PacketNum = 0, u32Sec = SysTimeManage::GetClockMonotonicSec();
    while (1)
    {
        SdkCp::GetAudioPlayPacketNumAndTime(&u32PacketNum);

        if (u32PacketNum < 100)
            break;

        if (SysTimeManage::GetClockMonotonicSec() - u32Sec >= 3)
        {
            CDEBUG(DBG_COLOR_RED, "Cache exceeds 100 packets for more than 3 seconds");
            return;
        }

        usleep(150000);
    }

    u32PacketNum = 0;
    ps8Data += sizeof(RSFrameHead);
    unsigned int u32RemainSize = u32Size - sizeof(RSFrameHead);

    
    while (u32RemainSize)
    {
        SdkCp::AddAudioPlayData(ps8Data + 4, 480, SdkCp::G711A_E, 16000);
        ps8Data += 484;
        u32RemainSize -= 484;
    }
}
 bool MediaManage::PlayAudioFile(const std::string sFile, SdkCp::AudioPlayParam_S &stAudioParam, int s32AudioType, unsigned int u32SampleRate)
{
    std::stringstream sFileData;

    
    std::ifstream fs(sFile.c_str(), std::ifstream::binary);
    if (fs.is_open())
    {
        sFileData << fs.rdbuf();
        fs.close();
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "Open %s failed", sFile.c_str());
        return false;
    }

    if (sFileData.str().empty())
    {
        CDEBUG(DBG_COLOR_RED, "%s is empty", sFile.c_str());
        return false;
    }
     if (s32AudioType == -1)
    {
        if ((sFileData.str().size() >= 4) && (0 == strncmp(sFileData.str().c_str(), "RIFF", strlen("RIFF"))))
        {
            
            u32SampleRate = *((int *)(sFileData.str().c_str() + 24));
            if ((u32SampleRate != 8000) && (u32SampleRate != 16000))
            {
                CDEBUG(DBG_COLOR_RED, "%s u32SampleRate = %d not match", sFile.c_str(), u32SampleRate);
                return false;
            }

            
            short s16FormatValue = *((short *)(sFileData.str().c_str() + 20));
            if (s16FormatValue == 0x1)
            {
                SdkCp::AddAudioPlayData(sFileData.str().c_str() + 44, sFileData.str().size() - 44, SdkCp::PCM_E, u32SampleRate);
            }
            else if (s16FormatValue == 0x06)
            {
                SdkCp::AddAudioPlayData(sFileData.str().c_str() + 44, sFileData.str().size() - 44, SdkCp::G711A_E, u32SampleRate);
            }
            else if (s16FormatValue == 0x07)
            {
                SdkCp::AddAudioPlayData(sFileData.str().c_str() + 44, sFileData.str().size() - 44, SdkCp::G711U_E, u32SampleRate);
            }
            else
            {
                CDEBUG(DBG_COLOR_RED, "%s s16FormatValue = %d not match", sFile.c_str(), s16FormatValue);
                return false;
            }
        }
        else if ((sFileData.str().size() >= 4) && (*((unsigned int *)sFileData.str().c_str()) == RSFrameTag))
        {
            
            SdkCp::AddAudioPlayData(sFileData.str().c_str(), sFileData.str().size());
        }
        else if (0 == sFile.compare(sFile.size() - strlen(".g711a"), std::string::npos, ".g711a"))
        {
            SdkCp::AddAudioPlayData(sFileData.str().c_str(), sFileData.str().size(), SdkCp::G711A_E, u32SampleRate);
        }
        else if (0 == sFile.compare(sFile.size() - strlen(".g711u"), std::string::npos, ".g711u"))
        {
            SdkCp::AddAudioPlayData(sFileData.str().c_str(), sFileData.str().size(), SdkCp::G711U_E, u32SampleRate);
        }
        else if (0 == sFile.compare(sFile.size() - strlen(".pcm"), std::string::npos, ".pcm"))
        {
            SdkCp::AddAudioPlayData(sFileData.str().c_str(), sFileData.str().size(), SdkCp::PCM_E, u32SampleRate);
        }
        else
        {
            CDEBUG(DBG_COLOR_YELLOW, "%s will be played in pcm", sFile.c_str());
            SdkCp::AddAudioPlayData(sFileData.str().c_str(), sFileData.str().size(), SdkCp::PCM_E, u32SampleRate);
        }
    }
    else
    {
        SdkCp::AddAudioPlayData(sFileData.str().c_str(), sFileData.str().size(), (SdkCp::AudioCodeType_E)s32AudioType, u32SampleRate);
    }

    
    if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        SpeakerManage::Instance()->Control(true);
    }

    if (false == SdkCp::StartAudioPlay(&stAudioParam))
    {
        DEBUG("StartAudioPlay failed, sFile:%s, s32AudioType = %d, sFileData.size = %d",
              sFile.c_str(), s32AudioType, sFileData.str().size());

        if (pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
        {
            SpeakerManage::Instance()->Control(false);
        }

        return false;
    }

    DEBUG("Start play %s ok, s32AudioType = %d, u32SampleRate = %d, sFileData.size = %d",
          sFile.c_str(), s32AudioType, u32SampleRate, sFileData.str().size());
    return true;
}



void MediaManage::SetAlarmStreamState(bool bEnable)
{
    if (pIpcJParmManage().getFuncSwitch()->AlarmStreamEnable)
    {
        RsMuteLock::RsObjLock Lock(m_AlarmStreamStateLock);
        m_bAlarmStreamState = bEnable;
    }
}



bool MediaManage::GetAlarmStreamState()
{
    if (pIpcJParmManage().getFuncSwitch()->AlarmStreamEnable)
    {
        RsMuteLock::RsObjLock Lock(m_AlarmStreamStateLock);
        return m_bAlarmStreamState;
    }
    else
    {
        return false;
    }
}
 unsigned char MediaManage::GetStreamMaxFps(unsigned char u8Chn, MENC_STREAM_TYPE_E eStreamType,
                                           tvsystem_t eFormat, Resolution_E eRes)
{
    unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(u8Chn, eFormat, eRes);

    bool bWdrEnable = false;
    const IpcSysJsonPara::CameraParam_t *pstCameraParam = NULL;
    GetStructPtrM(pstCameraParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
    bWdrEnable = pstCameraParam && pstCameraParam[u8Chn].DwdrMode ? true : false;

    
#ifdef _SUPPORT_INT_V3_
    int s32Value = CIntelligent::Instance()->CheckIntSwitchValue(u8Chn);
    CLR_BIT_UNINT(&s32Value, E_INT_CONTROL_MD);
    bool bOtherIntEnable = s32Value ? true : false;
#else
    bool bOtherIntEnable = false;
#endif

    
#if defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC30KD_64M_)
    if ((eStreamType == MENC_TYPE_BIGSTREAM) && (bOtherIntEnable || bWdrEnable) &&
        ((ProductType::Instance()->GetProductTypeInfo()->sensorType[u8Chn] == SENSOR_IMX307_2M) ||
         (ProductType::Instance()->GetProductTypeInfo()->sensorType[u8Chn] == SENSOR_SC2330) ||
         (ProductType::Instance()->GetProductTypeInfo()->sensorType[u8Chn] == SENSOR_SC200AI)))
    {
        u8MaxFps = (eFormat == TS_NTSC) ? 30 : 25;
    }
#elif defined(_SDK_NT98525_)
    if ((eStreamType == MENC_TYPE_BIGSTREAM) && (bOtherIntEnable || bWdrEnable) &&
        (ProductType::Instance()->GetProductTypeInfo()->sensorType[u8Chn] == SENSOR_SC200AI))
    {
        u8MaxFps = (eFormat == TS_NTSC) ? 30 : 25;
    }
#elif defined(_SDK_NT98529_)
    if ((eStreamType == MENC_TYPE_BIGSTREAM) && (bOtherIntEnable || bWdrEnable) &&
        (ProductType::Instance()->GetProductTypeInfo()->sensorType[u8Chn] == SENSOR_SC4210))
    {
        u8MaxFps = (eFormat == TS_NTSC) ? 30 : 25;
    }
    else if (bOtherIntEnable &&
             ((ProductType::Instance()->GetProductTypeInfo()->sensorType[u8Chn] == SENSOR_IMX415) ||
              (ProductType::Instance()->GetProductTypeInfo()->sensorType[u8Chn] == SENSOR_SC850SL)))
    {
        u8MaxFps = 25;
    }
#elif defined(_SDK_NT98539_E8G_)
    if ((eStreamType == MENC_TYPE_BIGSTREAM) && bWdrEnable &&
        (ProductType::Instance()->GetProductTypeInfo()->sensorType[u8Chn] == SENSOR_SC835HAI))
    {
        u8MaxFps = 20;
    }
#endif

    
    if ((eStreamType == MENC_TYPE_SMALLSTREAM) || (eStreamType == MENC_TYPE_MOBILESTREAM))
    {
        const IpcSysJsonPara::MainStreamParam_t *pstMainStream = NULL;
        GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);
        if (pstMainStream && (u8MaxFps > SensorManage::Instance()->GetMaxFps(u8Chn, eFormat, eRes)))
        {
#ifdef __PLATFORM_NT9852X__
            if (pstMainStream[u8Chn].Resolution == RES_4M || pstMainStream[u8Chn].Resolution == RES_5M ||
                pstMainStream[u8Chn].Resolution == RES_FE_2048 || pstMainStream[u8Chn].Resolution == RES_FE_1944 ||
                pstMainStream[u8Chn].Resolution == RES_4K || pstMainStream[u8Chn].Resolution == RES_FE_2160 ||
                pstMainStream[u8Chn].Resolution == RES_FE_2128 || pstMainStream[u8Chn].Resolution == RES_JUNI_5M ||
                pstMainStream[u8Chn].Resolution == RES_JUNI_4K || pstMainStream[u8Chn].Resolution == RES_JUNI_4M ||
                pstMainStream[u8Chn].Resolution == RES_12M || pstMainStream[u8Chn].Resolution == RES_3840_3000 ||
                pstMainStream[u8Chn].Resolution == RES_4512_2512)
#else
            if (pstMainStream[u8Chn].Resolution == RES_4M || pstMainStream[u8Chn].Resolution == RES_5M ||
                pstMainStream[u8Chn].Resolution == RES_FE_2048 || pstMainStream[u8Chn].Resolution == RES_FE_1944 ||
                pstMainStream[u8Chn].Resolution == RES_4K || pstMainStream[u8Chn].Resolution == RES_FE_2160 ||
                pstMainStream[u8Chn].Resolution == RES_FE_2128 || pstMainStream[u8Chn].Resolution == RES_JUNI_5M ||
                pstMainStream[u8Chn].Resolution == RES_JUNI_4K || pstMainStream[u8Chn].Resolution == RES_JUNI_4M ||
                pstMainStream[u8Chn].Resolution == RES_12M || pstMainStream[u8Chn].Resolution == RES_3840_3000)
#endif
            {
                u8MaxFps = SensorManage::Instance()->GetMaxFps(u8Chn, eFormat, eRes);
            }
        }
    }

    
#if defined(__PLATFORM_NT9856X__)
    const IpcSysJsonPara::SysGeneralParam_t *pstSysGenParam = NULL;
    GetStructPtrM(pstSysGenParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
    if (pstSysGenParam && pstSysGenParam->FlickerLessSwitch)
    {
        if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[u8Chn] == SENSOR_SC401AI) ||
            (ProductType::Instance()->GetProductTypeInfo()->sensorType[u8Chn] == SENSOR_SC2336) ||
            (ProductType::Instance()->GetProductTypeInfo()->sensorType[u8Chn] == SENSOR_SC4336P))
        {
            u8MaxFps = 20;
        }
        else if (ProductType::Instance()->GetProductTypeInfo()->sensorType[u8Chn] == SENSOR_SC8238_4K)
        {
            u8MaxFps = 12;
        }
    }
#elif defined(__PLATFORM_NT9852X__)
    if (pIpcJParmManage().getFuncSwitch()->CGJFlag)
    {
        IpcSysJsonPara::CoverParam_t(*pstCover)[MAX_COVER_NUM] = NULL;
        GetStructPtrArrayM(pstCover, IpcSysJsonPara::CoverParam_t, IpcSysJsonPara::TYPE_LIVE_COVER, MAX_COVER_NUM);
        const IpcSysJsonPara::MainStreamParam_t *pstMainStream = NULL;
        GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);

        if (pstCover && pstMainStream)
        {
            int s32MaxMainFps = 0;
            if (pstCover[u8Chn][0].CoverEnable)
            {
                if (pstMainStream[u8Chn].Resolution == RES_4K ||
                    pstMainStream[u8Chn].Resolution == RES_JUNI_5M ||
                    pstMainStream[u8Chn].Resolution == RES_5M)
                {
                    s32MaxMainFps = 15;
                }
                else if (pstMainStream[u8Chn].Resolution == RES_4M ||
                         pstMainStream[u8Chn].Resolution == RES_JUNI_3M)
                {
                    s32MaxMainFps = 20;
                }
                else
                {
                    s32MaxMainFps = 25;
                }

                if (eStreamType == MENC_TYPE_BIGSTREAM)
                {
                    if (eRes == RES_4K ||
                        eRes == RES_JUNI_5M ||
                        eRes == RES_5M)
                    {
                        u8MaxFps = 15;
                    }
                    else if (eRes == RES_4M ||
                             eRes == RES_JUNI_3M)
                    {
                        u8MaxFps = 20;
                    }
                    else
                    {
                        u8MaxFps = 25;
                    }
                }
                else if (eStreamType == MENC_TYPE_SMALLSTREAM || eStreamType == MENC_TYPE_MOBILESTREAM)
                {
                    if (u8MaxFps > s32MaxMainFps)
                    {
                        u8MaxFps = s32MaxMainFps;
                    }
                }
            }
            else
            {
                if (pstMainStream[u8Chn].Resolution == RES_4K ||
                    pstMainStream[u8Chn].Resolution == RES_JUNI_5M ||
                    pstMainStream[u8Chn].Resolution == RES_5M)
                {
                    s32MaxMainFps = 20;
                }
                else
                {
                    s32MaxMainFps = 25;
                }

                if (eStreamType == MENC_TYPE_BIGSTREAM)
                {
                    if (eRes == RES_4K ||
                        eRes == RES_JUNI_5M ||
                        eRes == RES_5M)
                    {
                        u8MaxFps = 20;
                    }
                    else
                    {
                        u8MaxFps = 25;
                    }
                }
                else if (eStreamType == MENC_TYPE_SMALLSTREAM || eStreamType == MENC_TYPE_MOBILESTREAM)
                {
                    if (u8MaxFps > s32MaxMainFps)
                    {
                        u8MaxFps = s32MaxMainFps;
                    }
                }
            }
        }
    }
#endif

    return u8MaxFps;
}
 unsigned int MediaManage::GetMainStreamBitrate(MAIN_BitrateMode_E eMode)
{
    if (eMode == MAIN_BITRATE_256k)
        return 256;
    else if (eMode == MAIN_BITRATE_384k)
        return 384;
    else if (eMode == MAIN_BITRATE_512k)
        return 512;
    else if (eMode == MAIN_BITRATE_768k)
        return 768;
    else if (eMode == MAIN_BITRATE_1024k)
        return 1024;
    else if (eMode == MAIN_BITRATE_1280k)
        return 1280;
    else if (eMode == MAIN_BITRATE_1536k)
        return 1536;
    else if (eMode == MAIN_BITRATE_1792k)
        return 1792;
    else if (eMode == MAIN_BITRATE_2048k)
        return 2048;
    else if (eMode == MAIN_BITRATE_3072k)
        return 3072;
    else if (eMode == MAIN_BITRATE_4096k)
        return 4096;
    else if (eMode == MAIN_BITRATE_5120k)
        return 5120;
    else if (eMode == MAIN_BITRATE_6144k)
        return 6144;
    else if (eMode == MAIN_BITRATE_8192k)
        return 8192;
    else if (eMode == MAIN_BITRATE_10240k)
        return 10240;
    else if (eMode == MAIN_BITRATE_12288k)
        return 12288;
#ifdef _SUPPORT_URMET_BITRATE_
    else if (eMode == MAIN_BITRATE_1664k)
        return 1664;
    else if (eMode == MAIN_BITRATE_2304k)
        return 2304;
    else if (eMode == MAIN_BITRATE_2560k)
        return 2560;
    else if (eMode == MAIN_BITRATE_3328k)
        return 3328;
    else if (eMode == MAIN_BITRATE_3584k)
        return 3584;
    else if (eMode == MAIN_BITRATE_3840k)
        return 3840;
    else if (eMode == MAIN_BITRATE_4480k)
        return 4480;
    else if (eMode == MAIN_BITRATE_4680k)
        return 4680;
    else if (eMode == MAIN_BITRATE_5376k)
        return 5376;
    else if (eMode == MAIN_BITRATE_7168k)
        return 7168;
#else
    else if (eMode == MAIN_BITRATE_32k)
        return 32;
    else if (eMode == MAIN_BITRATE_48k)
        return 48;
    else if (eMode == MAIN_BITRATE_64k)
        return 64;
    else if (eMode == MAIN_BITRATE_80k)
        return 80;
    else if (eMode == MAIN_BITRATE_96k)
        return 96;
    else if (eMode == MAIN_BITRATE_128k)
        return 128;
    else if (eMode == MAIN_BITRATE_160k)
        return 160;
    else if (eMode == MAIN_BITRATE_192k)
        return 192;
    else if (eMode == MAIN_BITRATE_224k)
        return 224;
    else if (eMode == MAIN_BITRATE_256k)
        return 256;
    else if (eMode == MAIN_BITRATE_320k)
        return 320;
    else if (eMode == MAIN_BITRATE_448k)
        return 448;
    else if (eMode == MAIN_BITRATE_640k)
        return 640;
    else if (eMode == MAIN_BITRATE_896k)
        return 896;
    else if (eMode == MAIN_BITRATE_16384k)
        return 16384;
#endif
    else
        CDEBUG(DBG_COLOR_RED, "Not match eMode = %d", eMode);

    return 4096;
}
 unsigned int MediaManage::GetSubStreamBitrate(SUB_BitrateMode_E eMode)
{
    if (eMode == SUB_BITRATE_64k)
        return 64;
    else if (eMode == SUB_BITRATE_96k)
        return 96;
    else if (eMode == SUB_BITRATE_128k)
        return 128;
    else if (eMode == SUB_BITRATE_256k)
        return 256;
    else if (eMode == SUB_BITRATE_384k)
        return 384;
    else if (eMode == SUB_BITRATE_512k)
        return 512;
    else if (eMode == SUB_BITRATE_768k)
        return 768;
    else if (eMode == SUB_BITRATE_1024k)
        return 1024;
    else if (eMode == SUB_BITRATE_1536k)
        return 1536;
    else if (eMode == SUB_BITRATE_2048k)
        return 2048;
#ifdef _SUPPORT_URMET_BITRATE_
    else if (eMode == SUB_BITRATE_640k)
        return 640;
    else if (eMode == SUB_BITRATE_896k)
        return 896;
    else if (eMode == SUB_BITRATE_1280k)
        return 1280;
    else if (eMode == SUB_BITRATE_1792k)
        return 1792;
#else
    else if (eMode == SUB_BITRATE_8k)
        return 8;
    else if (eMode == SUB_BITRATE_16k)
        return 16;
    else if (eMode == SUB_BITRATE_24k)
        return 24;
    else if (eMode == SUB_BITRATE_32k)
        return 32;
    else if (eMode == SUB_BITRATE_48k)
        return 48;
    else if (eMode == SUB_BITRATE_80k)
        return 80;
    else if (eMode == SUB_BITRATE_160k)
        return 160;
    else if (eMode == SUB_BITRATE_192k)
        return 192;
    else if (eMode == SUB_BITRATE_224k)
        return 224;
    else if (eMode == SUB_BITRATE_320k)
        return 320;
    else if (eMode == SUB_BITRATE_448k)
        return 448;
    else if (eMode == SUB_BITRATE_3072k)
        return 3072;
    else if (eMode == SUB_BITRATE_4096k)
        return 4096;
    else if (eMode == SUB_BITRATE_5120k)
        return 5120;
#endif
    else
        CDEBUG(DBG_COLOR_RED, "Not match eMode = %d", eMode);

    return 2048;
}
 Resolution_E MediaManage::MediaSnapResolutuonConfig(int s32Chn)
{
#if defined(__PLATFORM_MTK_SSC327DE__) || defined(__PLATFORM_MTK_SSC335X__) || \
    defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC369G__) ||  \
    defined(__PLATFORM_MTK_SSC379G__) || defined(__PLATFORM_NT9852X__) ||      \
    defined(__PLATFORM_NT9856X__) || defined(__PLATFORM_NT9853X__)
    return RES_VGA;
#else
    if (pIpcJParmManage().getFuncSwitch()->HttpSnapCurRes)
    {
        const IpcSysJsonPara::MainStreamParam_t *pstMainStream = NULL;
        GetStructPtrM(pstMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);

        if ((pstMainStream[s32Chn].Resolution == RES_5M ||
             (pstMainStream[s32Chn].Resolution == RES_4K)))
        {
            return RES_720P;
        }

        return (Resolution_E)pstMainStream[s32Chn].Resolution;
    }
    else if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable)
    {
        return RES_FE_720;
    }

    return RES_VGA;
#endif
}
 bool MediaManage::IsChnSupportMobileStream(unsigned char u8Chn)
{
#if defined(__PLATFORM_NT9856X__) || defined(__PLATFORM_MTK_SSC335X__) || \
    defined(_SDK_SC30KD_64M_) || defined(_SUPPORT_DSENSOR_)
    return false;
#elif defined(_SUPPORT_THERMAL_) && defined(__PLATFORM_NT9852X__)
    return (u8Chn == 0) ? true : false; 
#elif defined(__PLATFORM_NT9853X__)
    return pIpcJParmManage().getFuncSwitch()->FishEyeEnable ? false : true;
#else
    return true;
#endif
}



unsigned char MediaManage::HasChnSupportMobileStream()
{
    unsigned char u8ChnBit = 0;
    for (unsigned char u8Chn = 0; u8Chn < GetMaxChnNum(); u8Chn++)
    {
        if (IsChnSupportMobileStream(u8Chn))
            SET_BIT(&u8ChnBit, u8Chn);
    }

    return u8ChnBit;
}
 bool MediaManage::IsChnSupportCover(unsigned char u8Chn)
{
#if defined(__PLATFORM_NT9853X__)
    if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable || pIpcJParmManage().getFuncSwitch()->DoorBellFlag)
    {
        const IpcSysJsonPara::FishEyeParam_t *pstFisheyeParam = NULL;
        GetStructPtrM(pstFisheyeParam, IpcSysJsonPara::FishEyeParam_t, IpcSysJsonPara::TYPE_FISHEYE_SET);
        if (pstFisheyeParam->HwDecodeEnable &&
            (pstFisheyeParam->DisplayMode != 0) &&
            ((pstFisheyeParam->DisplayMode != 6) || (u8Chn != 0)))
        {
            return false;
        }
    }
#elif defined(__PLATFORM_NT9856X__)
    return false;
#endif

    return true;
}



unsigned char MediaManage::HasChnSupportCover()
{
    unsigned char u8ChnBit = 0;
    for (unsigned char u8Chn = 0; u8Chn < GetMaxChnNum(); u8Chn++)
    {
        if (IsChnSupportCover(u8Chn))
            SET_BIT(&u8ChnBit, u8Chn);
    }

    return u8ChnBit;
}

#ifdef __PLATFORM_NT9853X__


MediaManage::FishEyePtz::FishEyePtz(int s32Chn)
{
    u8Chn = s32Chn;

    const IpcSysJsonPara::FishEyeParam_t *pstFisheyeParam = NULL;
    GetStructPtrM(pstFisheyeParam, IpcSysJsonPara::FishEyeParam_t, IpcSysJsonPara::TYPE_FISHEYE_SET);
    SdkCp::UpdateFishEyePtz(u8Chn, pstFisheyeParam[u8Chn].HorizontalPos, pstFisheyeParam[u8Chn].VerticalPos);
}
 void MediaManage::FishEyePtz::Thread(unsigned char u8Dir, unsigned char u8Step)
{
    IpcSysJsonPara::FishEyeParam_t stFishEyeParam[MAX_CHN_NUM]{};
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FISHEYE_SET, stFishEyeParam);
    short s16HorizontalPos = stFishEyeParam[u8Chn].HorizontalPos,
          s16VerticalPos = stFishEyeParam[u8Chn].VerticalPos;

    DEBUG("[CH%d] Start s16HorizontalPos = %d, s16VerticalPos = %d",
          u8Chn + 1, s16HorizontalPos, s16VerticalPos);

    while (bThreadRun)
    {
        if ((u8Dir == 0) || (u8Dir == 4) || (u8Dir == 5))
            s16VerticalPos += u8Step;
        if ((u8Dir == 1) || (u8Dir == 6) || (u8Dir == 7))
            s16VerticalPos -= u8Step;
        if ((u8Dir == 2) || (u8Dir == 4) || (u8Dir == 6))
            s16HorizontalPos -= u8Step;
        if ((u8Dir == 3) || (u8Dir == 5) || (u8Dir == 7))
            s16HorizontalPos += u8Step;

        if (s16HorizontalPos < -100)
            s16HorizontalPos = s16HorizontalPos + 200;
        else if (s16HorizontalPos > 100)
            s16HorizontalPos = s16HorizontalPos - 200;
        if (s16VerticalPos < -100)
            s16VerticalPos = s16VerticalPos + 200;
        else if (s16VerticalPos > 100)
            s16VerticalPos = s16VerticalPos - 200;

        SdkCp::UpdateFishEyePtz(u8Chn, s16HorizontalPos, s16VerticalPos);

        usleep(100000);
    }

    unsigned int u32ChnParamBit = 0;
    SET_BIT_UNINT(&u32ChnParamBit, u8Chn);

    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FISHEYE_SET, stFishEyeParam);
    stFishEyeParam[u8Chn].HorizontalPos = s16HorizontalPos;
    stFishEyeParam[u8Chn].VerticalPos = s16VerticalPos;
    SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FISHEYE_SET, stFishEyeParam, u32ChnParamBit, true);

    DEBUG("[CH%d] Stop s16HorizontalPos = %d, s16VerticalPos = %d",
          u8Chn + 1, s16HorizontalPos, s16VerticalPos);
}
 void MediaManage::FishEyePtz::Start(unsigned char u8Dir, unsigned char u8Step)
{
    Lock.lock();

    if (false == ThreadObj.joinable())
    {
        bThreadRun = true;
        ThreadObj = std::thread(&MediaManage::FishEyePtz::Thread, this, u8Dir, u8Step);
    }

    Lock.unlock();
}


void MediaManage::FishEyePtz::Stop()
{
    Lock.lock();

    if (ThreadObj.joinable())
    {
        bThreadRun = false;
        ThreadObj.join();
    }

    Lock.unlock();
}
#endif
