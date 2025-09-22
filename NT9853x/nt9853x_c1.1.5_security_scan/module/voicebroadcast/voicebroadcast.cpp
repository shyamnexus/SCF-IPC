#ifdef _SUPPORT_SYSTEM_VOICEBROADCAST_

#include "voicebroadcast.h"
#if defined(_NEED_CONVERT_STRUCT_PARAM_)
#include "rsparammanage.h"
#endif
#include "mediamanage.h"
#include <sys/stat.h>
#include <hl/net_driver.h>
#include "commonfunc.h"
//#include "commondebug.h"
#include "mainthread.h"
#include "playaudio.h"
#include "json_param_manage.h"
#include "speakermanage.h"

#define VOICE_DATA_PATH    "/mnt/voice_broadcast/"


void VoiceBroadcastManage::BroadcastEndCb()
{
    //MediaManage::Instance()->ConfigVolume();
    m_bBroadcastWork = false;
}


void VoiceBroadcastManage::BroadcastEnd()
{
    m_bBroadcastWork = false;
}
/*
 
 
      bWaitEnd -           
 
*/
bool VoiceBroadcastManage::StartBroadcast(unsigned char u8VoiceType, bool bWaitEnd)
{
    if(!pIpcJParmManage().getFuncSwitch()->AudioShowFlag)
    {
        CDEBUG(DBG_COLOR_YELLOW, "Device not support");
        return false;
    }

    
    if(m_bBroadcastWork)
    {
        Sdkcp::Media::StopAudioPlay();
    }

    
    m_strBroadcastFilePath = VOICE_DATA_PATH;
    switch(u8VoiceType)
    {
        case VBT_PLEASE_CONFIGURE_WIFI:     m_strBroadcastFilePath += "Please_configure_Network_setting_with_the_apps.pcm";  break;
        case VBT_WIFI_CONNECTING:           m_strBroadcastFilePath += "WiFi_Connecting_please wait.pcm";                     break;
        case VBT_CONFIGURE_WIFI_SUCCESS:    m_strBroadcastFilePath += "Wifi_Configure_is_success.pcm";                       break;
        case VBT_CONFIGURE_WIFI_FAILED:     m_strBroadcastFilePath += "Wifi_Configure_is_failed_please_try_again.pcm";       break;
        case VBT_RESET:                     m_strBroadcastFilePath += "Reset_success_device_is_restarting.pcm";              break;
        case VBT_WIFI_CONNECT_SUCCESS:      m_strBroadcastFilePath += "Wifi_connect is_success.pcm";                         break;
        case VBT_UPGRADE:                   m_strBroadcastFilePath += "Device_is_upgrading_please_wait.pcm";                 break;
        default:
        {
            CDEBUG(DBG_COLOR_RED, "u8VoiceType = %d not match", u8VoiceType);
            return false;
        }
    }
    
    DEBUG("u8VoiceType = %d, m_strBroadcastFilePath:%s, bWaitEnd = %d", u8VoiceType, m_strBroadcastFilePath.c_str(), bWaitEnd);

	
	#if 0
    IpcSysJsonPara::VolumeParam_t stVolumeParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);
    stVolumeParam.SirenVolume = 10;
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
	#endif

    FILE *BroadcastFp = fopen(m_strBroadcastFilePath.c_str(), "rb");
    if(NULL != BroadcastFp)
    {
        fseek(BroadcastFp, 0, SEEK_END);
        long fileSize = ftell(BroadcastFp);
        fseek(BroadcastFp, 0, SEEK_SET);
        std::vector<char> vBroadcastFileData(fileSize, 0x0);
        fread(vBroadcastFileData.data(), 1, fileSize, BroadcastFp);

        SdkCp::AudioPlayParam_S stAudioParam{};
        stAudioParam.ePlayMode = SdkCp::SINGLE_PLAY_E;
        stAudioParam.fPlayEndCb = NULL;
        SdkCp::StartAudioPlay(pstAudioParam);
        SdkCp::AddAudioPlayData(vBroadcastFileData.data(), vBroadcastFileData.size(), SdkCp::PCM_E);

        fclose(BroadcastFp);
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "open %s failed !", m_strBroadcastFilePath);
    }

    SpeakerManage::Instance()->Control(true);

    m_bBroadcastWork = true;

    if(bWaitEnd)
    {
        while(m_bBroadcastWork)
        {
            ho::thread::sleep(100);
        }

        DEBUG("u8VoiceType = %d play end", u8VoiceType);
    }

    return true;
}
#endif

