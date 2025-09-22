#include "service.h"
#include "mediamanage.h"
#include "commondebug.h"
#include "upgrade.h"
#include "mainthread.h"
#ifdef SECURE_RSBUFFER
#include "streamcipher.h"
#endif
#include "json_param_manage.h"
#include "speakermanage.h"
#include "lightsiren_manager.h"
#include "RSFrame.h"

/*
*_talk_mode:
 
 
*/

namespace cloud_pro
{
	bool mandatory_main_stream()
    {
        return false;
    }

	bool is_before_iframe()
    {
        return true;
    }
	
	unsigned int before_time()
    {
        return 0;
    }
	
    bool rfs_dualtalk::start()
    {
        DEBUG("_talk_mode:%s", _talk_mode.c_str());

		if(MainThread::Instance()->m_bSystemReboot == RS_TRUE || Upgrade::Instance()->IsUpgrading())
        {
            CDEBUG(DBG_COLOR_RED, "Device upgrading");
            return false;
        }
	
		const IpcSysJsonPara::VolumeParam_t* pstVolume = NULL;
		GetStructPtrM(pstVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
        if(pstVolume->AudioSwitch == RS_FALSE)
        {
            CDEBUG(DBG_COLOR_RED, "Switch off, AudioSwitch = %d", pstVolume->AudioSwitch);
            return false;
        }

        bool bFullDuplex = false;
        
        if((_talk_mode == "full duplex") || (_talk_mode == "old mode") || (_talk_mode == "analogue audio"))
        {
            std::shared_ptr<hl::json::document> doc = std::make_shared<hl::json::document>();
        	doc->AddMember("type", "dualtalk", doc->GetAllocator());
        	rapidjson::Value object_node_id(rapidjson::kObjectType);
        	object_node_id.AddMember("talkType", "dev", doc->GetAllocator());
        	object_node_id.AddMember("channel", 0, doc->GetAllocator());
        	doc->AddMember("id", object_node_id, doc->GetAllocator());
        	rapidjson::Value object_node_info(rapidjson::kObjectType);
        	object_node_info.AddMember("reader", "Consumer_APP_Dualtalk", doc->GetAllocator());
        	doc->AddMember("info", object_node_info, doc->GetAllocator());
        	if(false == _ar.start(*doc))
        	{
                return false;
        	}

        	bFullDuplex = true;
        }
        else if(_talk_mode == "half duplex")
        {
        	bFullDuplex = false;
        }
        else
        {
            return false;
        }

        if (MainThread::Instance()->m_bAudioWorking)
        {
            LightSiren_Manager::Instance()->remote_config_siren(0, false);
        }

        if (pstVolume->AudioSwitch == RS_TRUE)
        {
			MediaManage::Instance()->StartDualTalk();
        }

        return true;
    }

    void rfs_dualtalk::get_dualtalk_frame(const talkdata_cb_type &cb)
    {
        if((_talk_mode == "full duplex") || (_talk_mode == "old mode") || (_talk_mode == "analogue audio"))
        {
            _ar.read(cb);
        }
    }

    void rfs_dualtalk::from_client_dualtalk_frame(const char *data, unsigned int size)
    {
	  uint64_t t_time = 0;
        if(!data || size <= sizeof(RSFrameHead))
        {
            CDEBUG(DBG_COLOR_RED, "Data error, size = %u", size);
            return;
        }

        if(pIpcJParmManage().getFuncSwitch()->DualTalkEnable)
    	{
			RSFrameHead *pstRSFrame = (RSFrameHead*)data;
            if((pstRSFrame == NULL) || (pstRSFrame->FrameTag != RSFrameTag) || \
                (pstRSFrame->FrameType != RSCBC256AFrame))
            {
                DEBUG("frameinfo error !");
                return;
            }
			
		#ifdef SECURE_RSBUFFER
    	    std::vector<char> vData(size, 0xD5);
    	    size_t dataBytes = (vData.size() - sizeof(RSFrameHead));
			size_t unAlignBytes = dataBytes % 16;
	        if (unAlignBytes > 0)
	        {
	            rs_memcpy_s(vData.data(), (unAlignBytes + sizeof(RSFrameHead)),  data, (unAlignBytes + sizeof(RSFrameHead)));
	        }
			
			rs_memcpy_s(&t_time,8,&(pstRSFrame->Time),8);
			StreamCipher::Instance()->decrypt((data + sizeof(RSFrameHead) + unAlignBytes), (vData.data() + sizeof(RSFrameHead) + unAlignBytes),
                                     (vData.size() - sizeof(RSFrameHead) - unAlignBytes), t_time);
        	pstRSFrame->FrameType = RSAFrame;

			const IpcSysJsonPara::VolumeParam_t* pstVolume = NULL;
			GetStructPtrM(pstVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
            if(pstVolume->AudioSwitch)
            {
                rs_memcpy_s(vData.data(), sizeof(RSFrameHead), pstRSFrame, sizeof(RSFrameHead));
                MediaManage::Instance()->SendDualTalkData((char *)vData.data(), size);
            }
		#endif
    	}
    }

    void rfs_dualtalk::stop()
    {
        DEBUG("_talk_mode:%s", _talk_mode.c_str());
        if((_talk_mode == "full duplex") || (_talk_mode == "old mode") || (_talk_mode == "analogue audio"))
        {
            _ar.stop();
            MediaManage::Instance()->StopDualTalk();
        }
        else if(_talk_mode == "half duplex")
        {
            MediaManage::Instance()->StopDualTalk();
        }
    }
}

