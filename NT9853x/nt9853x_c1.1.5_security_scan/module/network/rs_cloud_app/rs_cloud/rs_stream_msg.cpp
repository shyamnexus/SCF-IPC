#include "service.h"
#include "rsapi_userrights.h"
#include "upgrade.h"
#include "audioplay_user.h"
#include "json_param_manage.h"
#include "limit_count_manager.h"

namespace cloud_pro
{
    std::string p2p_stream_msg_handler::start(const stream_num_info &stStreamNumInfo, const close2_cb_type &cbCloseStream)
    {
        /*
          */

        
        if (Upgrade::Instance()->IsUpgrading())
        {
            CDEBUG(DBG_COLOR_RED, "Device upgrading");
            return "device_upgrading";
        }

        
         
        if (((_req.msg == "preview") && (false == rs_api::RsApiUserRights::Instance()->CheckUserRights(_req.uid, rs_api::RsApiUserRights::UserRights_Live, _req.channel))) ||
            ((_req.msg == "playback") && (false == rs_api::RsApiUserRights::Instance()->CheckUserRights(_req.uid, rs_api::RsApiUserRights::UserRights_Playback, _req.channel))) ||
            ((_req.msg == "download") && (false == rs_api::RsApiUserRights::Instance()->CheckUserRights(_req.uid, rs_api::RsApiUserRights::UserRights_Playback, _req.channel))) ||
            ((_req.msg == "dualtalk") && (false == rs_api::RsApiUserRights::Instance()->CheckUserRights(_req.uid, rs_api::RsApiUserRights::UserRights_Talk, 0))))
        {
            CDEBUG(DBG_COLOR_RED, "No permission");
            return "no_permission";
        }

        
        if (_req.msg == "dualtalk")
        {
            
            const IpcSysJsonPara::VolumeParam_t *pstVolume = NULL;
            GetStructPtrM(pstVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
            if (pstVolume->AudioSwitch == RS_FALSE)
            {
                CDEBUG(DBG_COLOR_RED, "Switch off, AudioSwitch = %d", pstVolume->AudioSwitch);
                return "switch_off";
            }

            
            if (AudioPlayUser::USER_DUALTALK_E == AudioPlayUser::Instance()->GetAudioPlayUser())
            {
                CDEBUG(DBG_COLOR_RED, "DualTalkWorking");
                return "busy";
            }
        }

        
        int s32StreamType = 0;
        if (_req.stream_type == "main_stream")
        {
            s32StreamType = 0;
        }
        else if (_req.stream_type == "sub_stream")
        {
            s32StreamType = 1;
        }
        else if (_req.stream_type == "mobile_stream")
        {
            s32StreamType = 2;
        }

        
        std::string sStreamId = std::to_string(_req.channel) + "#" + _req.stream_type + "#" + _req.msg_id;

        
        int s32Ret = LimitCountManager::Instance()->AddStream(_req.channel, s32StreamType, sStreamId);
        if (s32Ret == -2)
        {
            CDEBUG(DBG_COLOR_RED, "Stream num reach max");
            return "max_num";
        }
        else if (s32Ret == -3)
        {
            CDEBUG(DBG_COLOR_RED, "Band width reach max");
            return "not enough bandwidth";
        }

        return "ok";
    }

    void p2p_stream_msg_handler::stop()
    {
        
        std::string sStreamId = std::to_string(_req.channel) + "#" + _req.stream_type + "#" + _req.msg_id;

        LimitCountManager::Instance()->SubStream(sStreamId);
    }

    void p2p_stream_msg_handler::set_cb(const close2_cb_type &cbCloseStream)
    {
    }
}
