#include <rs_common/net_interface.h>
#include "log_def.h"
#include "net_log.h"
#include "httpapi_optlog.h"
#include "mainthread.h"
#include "mediamanage.h"
#include "audioplay_user.h"
#include "lightsiren_manager.h"
#include "speakermanage.h"
#include "limit_count_manager.h"
#include "systimemanage.h"
#include "rsapplyparams.h"
#include "json_param_manage.h"
#include "httpapi_intf.h"
#include "linkrecord.h"
#include "RSFrame.h"

namespace net_interface
{
    static char dulktalkClientNum = 0;
    void write_auditlog(std::string logstr, int userId, const char *ip, std::string resource, user_type type)
    {
        return;
    }
    bool rtsp_session_token_auth(const auth_param &para, std::string &sessionId)
    {
        return false;
    }
    RS_BOOL m_VoiceConfig = RS_FALSE;
    RS_U32 _frame_No = 0;
    int chat_create(int channel)
    {
        DEBUG("OK");

        if (!pIpcJParmManage().getFuncSwitch()->DualTalkEnable ||
            (AudioPlayUser::USER_DUALTALK_E == AudioPlayUser::Instance()->GetAudioPlayUser()))
        {
            return -1;
        }

        if (MainThread::Instance()->m_bAudioWorking)
        {
            LightSiren_Manager::Instance()->remote_config_siren(0, false);
        }

        const IpcSysJsonPara::VolumeParam_t *pstVolume = NULL;
        GetStructPtrM(pstVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);

        if (pstVolume->AudioSwitch == RS_TRUE)
        {
            MediaManage::Instance()->StartDualTalk();

            m_VoiceConfig = RS_TRUE;
        }

        return 0;
    }
    int chat_destroy()
    {
        DEBUG("OK");

        if (AudioPlayUser::USER_DUALTALK_E == AudioPlayUser::Instance()->GetAudioPlayUser())
        {
            MediaManage::Instance()->StopDualTalk();

            _frame_No = 0;

            return 0;
        }

        return -1;
    }

    int chat_audio_data(const char *data, int len, unsigned char encode_type)
    {
        if (pIpcJParmManage().getFuncSwitch()->DualTalkEnable)
        {
            const IpcSysJsonPara::VolumeParam_t *pstVolume = NULL;
            GetStructPtrM(pstVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
            if (pstVolume->AudioSwitch)
            {
                std::vector<char> vData((len + sizeof(RSFrameHead)), 0x0);
                RSFrameHead stRSFrameHead{};
                stRSFrameHead.FrameTag = RSFrameTag;
                stRSFrameHead.FrameType = RSAFrame;
                stRSFrameHead.FrameSize = len;
                stRSFrameHead.AudioHead.SampleRate = 8000;
                stRSFrameHead.EncodeType = encode_type;
                stRSFrameHead.AudioHead.BitsPerSample = 16;
                stRSFrameHead.AudioHead.PackLen = len;
                stRSFrameHead.FrameNo = _frame_No++;

                rs_memcpy_s(vData.data(), sizeof(RSFrameHead), &stRSFrameHead, sizeof(RSFrameHead));
                rs_memcpy_s(vData.data() + sizeof(RSFrameHead), len, data, len);
                MediaManage::Instance()->SendDualTalkData((char *)vData.data(), (unsigned int)vData.size());

                return 0;
            }
        }

        return -1;
    }
    bool chk_md5_switch(int type)
    {
        return true;
    }
    bool chk_sha256_switch(int type)
    {
        return true;
    }

    void writelog(const int maintype, const int subtype, const int result, const hl::json::document &value)
    {
        LOG_TYPE_E tmainType = (LOG_TYPE_E)(maintype);
        ACCOUNT_LOG_TYPE_E tsubType = (ACCOUNT_LOG_TYPE_E)(subtype);
        RECORD_LOG_TYEP_E recsubType = (RECORD_LOG_TYEP_E)(subtype);
        OP_RESULT_E tRes = (OP_RESULT_E)result;
        int tuid = -1;
        std::string tip;
        _NET_ACCOUNT_LOG_TYPE_E_ tacclogtype;
        _NET_RECORD_LOG_TYPE_E_ treclogtype;
        if (value.IsObject())
        {
            rapidjson::StringBuffer buffer;
            rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
            value.Accept(writer);
            DEBUG("MainType:%d, subType:%d  %s\r\n",
                  maintype, subtype, buffer.GetString());
        }

        if (LT_ACCOUNT == tmainType)
        {
            switch (tsubType)
            {
            case ATLT_LOGIN:
                tacclogtype = NET_ATLT_LOGIN;
                break;
            case ATLT_LOGOUT:
                tacclogtype = NET_ATLT_LOGOUT;
                break;
            default:
                DEBUG("LT_ACCOUNT unknow subType!\r\n");
                return;
            }

            if (value.HasMember("userID") && value["userID"].IsInt())
            {
                tuid = value["userID"].GetInt();
            }

            if (value.HasMember("ip") && value["ip"].IsString())
            {
                tip = value["ip"].GetString();
            }

            if (tuid >= 0)
            {
                httpoptlog::AccoutOptLog optlog(tacclogtype, tuid, tip);
                optlog.SetOpResult(tRes);
            }
        }
        else if (LT_RECORD == tmainType)
        {
            switch (recsubType)
            {
            case RLT_PLAYBACK:
                treclogtype = NET_RLT_PLAYBACK;
                break;
            case RLT_BACKUP:
                treclogtype = NET_RLT_BACKUP;
                break;
            default:
                DEBUG("LT_RECORD unknow subType!\r\n");
                return;
            }
            if (value.HasMember("userID") && value["userID"].IsInt())
            {
                tuid = value["userID"].GetInt();
            }

            if (value.HasMember("ip") && value["ip"].IsString())
            {
                tip = value["ip"].GetString();
            }

            if (tuid >= 0)
            {
                httpoptlog::RecordOptLog optlog(treclogtype, tuid, tip);
                optlog.SetOpResult(tRes);
            }
        }
    }

    void getnetwork(netinfo *info)
    {
    }

    bool need_enc_stream(unsigned ch, int stream_type, std::string login_id)
    {      
        auto it = MainThread::Instance()->m_mapNVRSid.find(login_id);
        if (it != MainThread::Instance()->m_mapNVRSid.end())
        {
            return false;
        }
        else
        {
            const IpcSysJsonPara::NetGeneralParam_t *pNetGenParam = NULL;
            GetStructPtrM(pNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
            
            if ((ch == -1) && (stream_type == 3))
            {   
                return pNetGenParam->AudioPwdTransfer;
            }

            if ((ch < 0) || (ch >= MAX_CHN_NUM))
            {
                return false;
            }
            else 
            {
                return CHK_BIT(&pNetGenParam->VideoPwdTransfer, ch);
            }
        }
    }

    bool keep_preview(int user_index)
    {
        return true;
    }

    RS_BOOL m_bVoiceConfig = RS_FALSE;
    void dualtalk_data_handle(const void *data, int data_len, int ch, int uid)
    {
        if (pIpcJParmManage().getFuncSwitch()->DualTalkEnable)
        {
            RSFrameHead *pstRSFrame = (RSFrameHead *)data;
            if ((pstRSFrame == NULL) || (pstRSFrame->FrameTag != RSFrameTag))
            {
                DEBUG("frameinfo error !");
                return;
            }

            const IpcSysJsonPara::VolumeParam_t *pstVolume = NULL;
            GetStructPtrM(pstVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
            if (pstVolume->AudioSwitch)
            {
                MediaManage::Instance()->SendDualTalkData((char *)data, data_len);
            }
        }
    }

    void speaker_dualtalk(int ch, int handle)
    {
        
        return ;
    }

    bool CheckIsDevdualtalk(int ch)
    {
        return true;
    }

    int fun_startTalk(int ch, int handle, start_dualtalk_handle_fcb sdc)
    {
        DEBUG("OK");
		#if defined(__PLATFORM_MTK_SSC379G__) && defined(__RS_DOME__)
		IpcSysJsonPara::CameraParam_t  Camera[MAX_CHN_NUM];
		rs_memset_s(Camera, sizeof(Camera), 0, sizeof(Camera));
		pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, Camera);
		if(Camera[0].LowPowerMode == 1)
		{
			DEBUG("eco mode!!!!!  exit dualtalk");
			return -1;
		}
		#endif
        dulktalkClientNum++;

        if (!pIpcJParmManage().getFuncSwitch()->DualTalkEnable ||
            (AudioPlayUser::USER_DUALTALK_E == AudioPlayUser::Instance()->GetAudioPlayUser()))
        {
            sdc(-1, ch, handle);
            return -1;
        }

        if (MainThread::Instance()->m_bAudioWorking)
        {
            LightSiren_Manager::Instance()->remote_config_siren(0, false);
        }

        const IpcSysJsonPara::VolumeParam_t *pstVolume = NULL;
        GetStructPtrM(pstVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
        if (pstVolume->AudioSwitch == RS_TRUE)
        {
            MediaManage::Instance()->StartDualTalk();

            m_bVoiceConfig = RS_TRUE;
        }

        sdc(0, ch, handle);
        return 0; 
    }

    void start_dualtalk(int ch, int handle, start_dualtalk_handle_fcb sdc)
    {
        DEBUG("OK");
        std::thread t1(fun_startTalk, ch, handle, sdc);
        t1.detach();
    }

    int start_dualtalk(int ch, int handle)
    {
        DEBUG("OK");
        dulktalkClientNum++;

        if (!pIpcJParmManage().getFuncSwitch()->DualTalkEnable ||
            (AudioPlayUser::USER_DUALTALK_E == AudioPlayUser::Instance()->GetAudioPlayUser()))
        {
            return -1;
        }

        if (MainThread::Instance()->m_bAudioWorking)
        {
            LightSiren_Manager::Instance()->remote_config_siren(0, false);
        }

        const IpcSysJsonPara::VolumeParam_t *pstVolume = NULL;
        GetStructPtrM(pstVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
        if (pstVolume->AudioSwitch == RS_TRUE)
        {
            MediaManage::Instance()->StartDualTalk();

            m_bVoiceConfig = RS_TRUE;
        }

        return 0;
    }

    void end_dualtalk(int ch, int handle)
    {
        DEBUG("OK");

        if ((AudioPlayUser::USER_DUALTALK_E == AudioPlayUser::Instance()->GetAudioPlayUser()) &&
            (dulktalkClientNum == 1))
        {
            MediaManage::Instance()->StopDualTalk();
        }
		if(dulktalkClientNum > 0)
		{
        	dulktalkClientNum--;
		}
    }

    int curDualtalkChn()
    {
        return 0;
    }

    bool close_dualtalk_by_ui()
    {
        return false;
    }

    void actiave_chn_preview(int chn, unsigned int type)
    {
    }

    bool protocol_need_encrypto()
    {
#if !defined(_UI_5_0_) || defined(_SDK_SC335X_16M_)
        return false;
#else
        return true;
#endif
    }

    bool need_send_audio(int userIdx)
    {
        return true;
    }

    bool forced_ipc_iframe(int ch, int stream_type)
    {
        return true;
    }

    void actiave_chn_preview(int chn, unsigned int type, preview_active_cb cb)
    {
        cb(true);
    }

     
    bool login_check(std::string remoteip)
    {
        return LimitCountManager::Instance()->CheckLogin();
    }
    void login_connect_success(std::string remoteip, std::string localip)
    {
        DEBUG("remoteip: %s, localip: %s", remoteip.c_str(), localip.c_str());
        LimitCountManager::Instance()->AddLoginCount();
    }
    void login_connect_break(std::string remoteip)
    {
        LimitCountManager::Instance()->SubLoginCount();
    }

     
    bool stream_check_connect(std::string remoteip, int type, int streamtype)
    {
        return true;
    }
    void stream_connect_success(std::string remoteip, int type, int streamtype)
    {
    }
    void stream_connect_break(std::string remoteip, int type, int streamtype)
    {
        HTTP_API_CALL_DBG
        if (streamtype == 0 && type == 0)
        {
            for (auto it = MainThread::Instance()->m_veANRInfo.begin(); it != MainThread::Instance()->m_veANRInfo.end(); it++)
            {
                CDEBUG(DBG_COLOR_PURPLE, "[it->id:%s----remoteip:%s]", it->id.c_str(), remoteip.c_str());
                if (it->id == remoteip)
                {
                    if (MediaManage::Instance()->GetAlarmStreamState())
                    {
                        IpcSysJsonPara::MainStreamParam_t stAlarmStream[MAX_CHN_NUM];
                        IpcSysJsonPara::MainStreamParam_t stMainStreamParam[MAX_CHN_NUM];
                        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamParam);
                        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, stAlarmStream);
                        MediaManage::Instance()->SetAlarmStreamState(false);
                        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, stAlarmStream, stMainStreamParam);
                    }

                    CDEBUG(DBG_COLOR_PURPLE, "[it->enable:%d]", it->enable);
                    if (it->enable == true)
                    {
                        DateTime_t startDate = SysTimeManage::GetSysTime();
                        startDate.year -= 2000;
                        it->start_time = DateTimeToU32(&startDate);
                        
                        CDEBUG(DBG_COLOR_PURPLE, "[SetRecAddFlag  it->start_time:%d  startDate:%d:%d:%d_%d:%d:%d]",
                               it->start_time, startDate.year, startDate.month, startDate.day, startDate.hour, startDate.minute, startDate.second);

                        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
                        {
                            LinkRecord::Instance()->SetSupplyNetBreakRec(s32Chn, true);
                        }
                    }
                }
            }
        }
    }
    bool rtsp_check_connect(std::string remoteip, int type, int streamtype)
    {
        return true;
    }
    void rtsp_connect_success(std::string remoteip, int type, int streamtype)
    {
    }
    void rtsp_connect_break(std::string remoteip, int type, int streamtype)
    {
    }

    void rtsp_multicast_endpoint(int channel, int type, int encoder_type, boost::asio::ip::udp::endpoint &endpoint, unsigned int &ttl)
    {
        IpcSysJsonPara::MulticastParam_t pMulticastParam = {0};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MULTICAST, pMulticastParam);

        if (encoder_type == 0) // rtp_video
            endpoint = boost::asio::ip::udp::endpoint(boost::asio::ip::make_address(pMulticastParam.MainMulticastAddr), pMulticastParam.MainMulticastPort);
        else if (encoder_type == 1) // rtp_audio
            endpoint = boost::asio::ip::udp::endpoint(boost::asio::ip::make_address(pMulticastParam.MainMulticastAddr), pMulticastParam.AudioMulticastPort);
        else if (encoder_type == 3) // rtp_metadata
            endpoint = boost::asio::ip::udp::endpoint(boost::asio::ip::make_address(pMulticastParam.MainMulticastAddr), pMulticastParam.MetadataMulticastPort);

        ttl = 127;
    }

    bool rtsp_streaming_bandwidth(std::string remoteip, unsigned short port, int channel, int type, bool exit, bool is_req_video, bool is_req_audio)
    {
        channel = channel - 1;
        std::string _unique_id = boost::str(boost::format("RTSP_%1%_%2%_ch%3%_%4%") % remoteip.c_str() % port % channel % type);

        BandwidthInfo binfo{};
        binfo.optType = 0;
        binfo.channel = channel;
        binfo.streamType = type;

        if (!exit)
            return OutputBandwidthControl::instance()->request_output_bandwidth(_unique_id, binfo);
        else
            OutputBandwidthControl::instance()->release_output_bandwidth(_unique_id);

        return true;
    }

    bool rtsp_playback_bandwidth(std::string remoteip, unsigned short port, int channel, int type, bool is_exit, unsigned int bandwidth)
    {
        channel = channel - 1;
        std::string _unique_id = boost::str(boost::format("rplayback_%1%_%2%_ch%3%_%4%") % remoteip.c_str() % port % channel % type);

        BandwidthInfo binfo{};
        binfo.optType = 1;
        binfo.channel = channel;
        binfo.streamType = type;
        binfo.usedBandwidth = bandwidth;

        if (!is_exit)
            return OutputBandwidthControl::instance()->request_output_bandwidth(_unique_id, binfo);
        else
            OutputBandwidthControl::instance()->release_output_bandwidth(_unique_id);
        return true;
    }

    bool dash_streaming_bandwidth(std::string remoteip, unsigned short port, int channel, int type, bool is_exit)
    {
        std::string _unique_id = boost::str(boost::format("DASH_%1%_%2%_ch%3%_%4%") % remoteip.c_str() % port % channel % type);
        BandwidthInfo binfo;
        binfo.optType = 0;
        binfo.channel = channel;
        binfo.streamType = type;

        if (!is_exit)
            return OutputBandwidthControl::instance()->request_output_bandwidth(_unique_id, binfo);
        else
            OutputBandwidthControl::instance()->release_output_bandwidth(_unique_id);

        return true;
    }

    bool dash_playback_bandwidth(std::string remoteip, unsigned short port, int channel, int type, bool is_exit, unsigned int bandwidth)
    {
        std::string _unique_id = boost::str(boost::format("dsplayback_%1%_%2%_ch%3%_%4%") % remoteip.c_str() % port % channel % type);
        BandwidthInfo binfo;
        binfo.optType = 1;
        binfo.channel = channel;
        binfo.streamType = type;
        binfo.usedBandwidth = bandwidth;

        if (!is_exit)
            return OutputBandwidthControl::instance()->request_output_bandwidth(_unique_id, binfo);
        else
            OutputBandwidthControl::instance()->release_output_bandwidth(_unique_id);

        return true;
    }

    //**********************Output Bandwidth Control************************
    OutputBandwidthControl *OutputBandwidthControl::m_pSelf = NULL;
    void OutputBandwidthControl::Init()
    {
        if (m_pSelf == NULL)
        {
            m_pSelf = new OutputBandwidthControl;
        }
    }

    OutputBandwidthControl *OutputBandwidthControl::instance()
    {
        if (m_pSelf == NULL)
        {
            m_pSelf = new OutputBandwidthControl;
        }

        return m_pSelf;
    }

    bool OutputBandwidthControl::calUsedBandwidth(BandwidthInfo &info)
    {
        return true;
    }

    bool OutputBandwidthControl::request_output_bandwidth(std::string &id, BandwidthInfo &info)
    {
        
        if ((0 != info.streamType) &&
            (1 != info.streamType) &&
            (2 != info.streamType))
        {
            return true;
        }

        return (1 == LimitCountManager::Instance()->AddStream(info.channel, info.streamType, id)) ? true : false;
    }

    void OutputBandwidthControl::release_output_bandwidth(std::string &id)
    {
        LimitCountManager::Instance()->SubStream(id);
    }

    bool GetDevicePlaybackState()
    {
        return false;
    }

    bool client_playback_mutex()
    {
        return true;
    }

	bool getKIAndEncryptType(std::string& KI, int &Encryptype) // 0 CBC128 ;1 CBC256
	{
        IpcSysJsonPara::ConsumerInfoParam_t stConsumerInfo{};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM, stConsumerInfo);
		KI = std::string(stConsumerInfo.key_iv);
		Encryptype = 1; //0 CBC128 ;1 CBC256
        DEBUG("========================KI:%s Encryptype:%d=========================",KI.c_str(),Encryptype);
        if(KI.size() == 0)
            return false;
            
		return true;
	}
}
