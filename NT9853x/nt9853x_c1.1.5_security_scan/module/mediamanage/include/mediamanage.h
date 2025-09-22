#ifndef __MEDIA_MANAGE_H__
#define __MEDIA_MANAGE_H__

#include "rslock.h"
#include "sdkcp_param_type.h"
#include "pub_device.h"
#include "pub_media.h"
#include <thread>
#include <mutex>

class MediaManage
{
public:
    static MediaManage *Instance()
    {
        static MediaManage obj;
        return &obj;
    }

    void Init();
    void DeInit();

    bool StartDualTalk();
    bool StopDualTalk();
    bool SendDualTalkData(const char *pu8Data, unsigned int u32Size, unsigned int u32AudioType = 0);

    void PlayVoicePrompts(const char *ps8Data, unsigned int u32Size, unsigned char u8Volume);
    void StopVoicePrompts();

    bool PlayAudioFile(const std::string sFile, SdkCp::AudioPlayParam_S &stAudioParam, int s32AudioType = -1, unsigned int u32SampleRate = 8000);

    void SetAlarmStreamState(bool bEnable);
    bool GetAlarmStreamState();

#ifdef __PLATFORM_NT9853X__
    inline void StartFishEyePtz(unsigned char u8Chn, unsigned char u8Dir, unsigned char u8Step)
    {
        if (m_pstFishEyePtz[u8Chn])
            m_pstFishEyePtz[u8Chn]->Start(u8Dir, u8Step);
    }

    inline void StopFishEyePtz(unsigned char u8Chn)
    {
        if (m_pstFishEyePtz[u8Chn])
            m_pstFishEyePtz[u8Chn]->Stop();
    }
#endif

    static bool IsChnSupportCover(unsigned char u8Chn);
    static unsigned char HasChnSupportCover();
    static bool IsChnSupportMobileStream(unsigned char u8Chn);
    static unsigned char HasChnSupportMobileStream();
    static bool StreamForceIFrame(unsigned char u8Chn, MENC_STREAM_TYPE_E eType);
    static unsigned char GetStreamMaxFps(unsigned char u8Chn, MENC_STREAM_TYPE_E eStreamType,
                                         tvsystem_t eFormat, Resolution_E eRes);
    static unsigned int GetMainStreamBitrate(MAIN_BitrateMode_E eMode);
    static unsigned int GetSubStreamBitrate(SUB_BitrateMode_E eMode);
    static Resolution_E MediaSnapResolutuonConfig(int s32Chn);

    static void VencCb(unsigned char u8Chn, SdkCp::StreamType_E eStreamType, const void *pRsFrameHead,
                       const std::vector<const void *> &vData);
    static void ThumbnailCb(unsigned char u8Chn, const void *pRsFrameHead, const std::vector<const void *> &vData);
    static void AencCb(unsigned char u8Chn, SdkCp::StreamType_E eStreamType, const void *pRsFrameHead,
                       const void *pData);

private:
    RsMuteLock m_AlarmStreamStateLock{}; 
    bool m_bAlarmStreamState{};          

    int m_s32VoicePromptsTimerId{-1};           
    unsigned char m_u8VoicePromptsVolume{0xff}; 

#ifdef __PLATFORM_NT9853X__
    struct FishEyePtz
    {
    public:
        FishEyePtz(int s32Chn);
        ~FishEyePtz()
        {
            Stop();
        }

        void Start(unsigned char u8Dir, unsigned char u8Step);
        void Stop();

    private:
        void Thread(unsigned char u8Dir, unsigned char u8Step);

        unsigned char u8Chn{};   
        std::mutex Lock{};       
        bool bThreadRun{};       
        std::thread ThreadObj{}; 
    } *m_pstFishEyePtz[MAX_CHN_NUM]{};
#endif
};

#endif
