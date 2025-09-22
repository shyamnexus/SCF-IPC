#ifdef _SUPPORT_DEVICE_PTZ_CONSUMER_

#include "ptzmanage_consumer.h"
#include "devhal_impl.h"
#include "timerpool.h"
#include "commonfunc.h"
#include "mediamanage.h"
#include "ptzDev.h"
#include "lightsiren_manager.h"
#include "json_param_manage.h"
#include "mainthread.h"
#include "ircutmanage.h"
#include "rsapplyparams.h"
#include "snapmanager.h"

#define HORIZONTAL_STEP_BASE    128     
#define VERTICAL_STEP_BASE      64      

PtzManage_Consumer::PrivacyModeHandle_S::PrivacyModeHandle_S()
{
    _bWorkStatus = false;
	const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
	GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
	for (int ch = 0; ch < MAX_CHN_NUM; ch++)
	{
	    if(pstOsdParam[ch][OSD_CHN_PRIVACY_PIC].OSDSwitch)
	    {
	        Open();
	    }
	}
}

PtzManage_Consumer::PrivacyModeHandle_S::~PrivacyModeHandle_S()
{
    if(_bWorkStatus)
    {
        Close();
    }
}

void PtzManage_Consumer::PrivacyModeHandle_S::Open()
{
    RsMuteLock::RsObjLock HandleLock(_HandleLock);
    if(_bWorkStatus)
    {
        CDEBUG(DBG_COLOR_RED, "Privacy mode is working");
        return;
    }
    
    _bWorkStatus = true;
	PtzManage_Consumer::Instance()->ConfigIgnoreMdAlarm(true);

    
	for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
	{
	    SensorConfig::Instance()->configSwCDS_auto_Status(s32Chn, 0);
	}

    
    if((PtzManage_Consumer::Instance()->m_strProductCode == "RPW1B") && \
        pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        const IpcSysJsonPara::VolumeParam_t* pstVolume = NULL;
        GetStructPtrM(pstVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
        
        SdkCp::AudioInParam_S stParam{};

        stParam.bMicIn = pstVolume->AudioIn ? 0 : 1;
        if (pstVolume->Audiotype == AT_G711A)
            stParam.eEncodeType = SdkCp::G711A_E;
        else if (pstVolume->Audiotype == AT_G711U)
            stParam.eEncodeType = SdkCp::G711U_E;
        else if (pstVolume->Audiotype == AT_ADPCM)
            stParam.eEncodeType = SdkCp::PCM_E;
        else
            CDEBUG(DBG_COLOR_RED, "Not match Audiotype = %d", pstVolume->Audiotype);

        SdkCp::SetParam(s32Chn, SdkCp::AUDIO_IN_PARAM_E, &stParam, true);
    }

    PtzManage_Consumer::Instance()->MovePos(0, PtzManage_Consumer::Instance()->m_u32PtzMaxStep[1]);
    if(ipccommon::devhal::ptzDev::stop() != 0)
    {
        CDEBUG(DBG_COLOR_RED, "stop failed");
    }

    
    if((PtzManage_Consumer::Instance()->m_strProductCode == "RPW1B") && \
        pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        TimerPool::singleShot(100, std::bind(&MainThread::VoiceVolControl, MainThread::Instance()), TimerDriverType("20VoiceVolControl"));
    }

    for(int ch = 0; ch < MAX_CHN_NUM; ch++)
    {
        IrCutEngine::Instance()->addTask4Privatemode(1, ch);
    }
    
#if 0
    
    for(int ch = 0; ch < MAX_CHN_NUM; ch++)
    {
	    if(0 == Intf_IRCut::Instance()->checkCurIRCutState(ch))
	    {
	        Intf_IRCut::Instance()->ChangeIRStatus(ch,1);
	    }
    }

    
    if(pIpcJParmManage().getFuncSwitch()->FloodLightFlag)
    {
        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
			const IpcSysJsonPara::CameraParam_t *pstCamera = NULL;
			GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
        	SensorConfig::Instance()->configSupplementLight(s32Chn, 1, pstCamera[s32Chn].LEDEnable);
	        Intf_IRCut::Instance()->closeWhiteLight(s32Chn);
	        Intf_IRCut::Instance()->setCurSupplementLight(s32Chn,0);

			for (int i = 0; i < pIpcJParmManage().getFuncSwitch()->FloodLightFlag; i++)
			{				
				auto it_extid = LightSiren_Manager::Instance()->pstManagerHandle->m_stFloodLight.find(i);
				if(it_extid != LightSiren_Manager::Instance()->pstManagerHandle->m_stFloodLight.end())
				{
					if (LightSiren_Manager::Instance()->pstManagerHandle->m_stFloodLight[i]._bWorking == true)
					{
						LightSiren_Manager::Instance()->processFloodLightOff(i);
					}
				}
			}
        }
    }
#endif
	PtzManage_Consumer::Instance()->ConfigIgnoreMdAlarm(false);

    DEBUG("Ok");
}

void PtzManage_Consumer::PrivacyModeHandle_S::Close()
{
    RsMuteLock::RsObjLock HandleLock(_HandleLock);
    if(_bWorkStatus == false)
    {
        CDEBUG(DBG_COLOR_RED, "Privacy mode is not working");
        return;
    }
    

	const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
	GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
	for (int ch = 0; ch < MAX_CHN_NUM; ch++)
	{
	    if(pstOsdParam[ch][OSD_CHN_PRIVACY_PIC].OSDSwitch == 0)
	    {
	    	PtzManage_Consumer::Instance()->ConfigIgnoreMdAlarm(true);

	        
	        if((PtzManage_Consumer::Instance()->m_strProductCode == "RPW1B") && \
	            pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
	        {
                const IpcSysJsonPara::VolumeParam_t* pstVolume = NULL;
                GetStructPtrM(pstVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
                
                SdkCp::AudioInParam_S stParam{};

                stParam.bMicIn = pstVolume->AudioIn ? 0 : 1;
                if (pstVolume->Audiotype == AT_G711A)
                    stParam.eEncodeType = SdkCp::G711A_E;
                else if (pstVolume->Audiotype == AT_G711U)
                    stParam.eEncodeType = SdkCp::G711U_E;
                else if (pstVolume->Audiotype == AT_ADPCM)
                    stParam.eEncodeType = SdkCp::PCM_E;
                else
                    CDEBUG(DBG_COLOR_RED, "Not match Audiotype = %d", pstVolume->Audiotype);

                SdkCp::SetParam(s32Chn, SdkCp::AUDIO_IN_PARAM_E, &stParam, true);
	        }
	        
	        PtzManage_Consumer::Instance()->MovePos(0, -(PtzManage_Consumer::Instance()->m_u32PtzMaxStep[1] + VERTICAL_STEP_BASE * 20));  
	        ho::thread::sleep(100);
	        PtzManage_Consumer::Instance()->MovePos(0, PtzManage_Consumer::Instance()->m_s32DelaySavePos[1]);
	        if(ipccommon::devhal::ptzDev::stop() != 0)
	        {
	            CDEBUG(DBG_COLOR_RED, "stop failed");
	        }
			PtzManage_Consumer::Instance()->ConfigIgnoreMdAlarm(false);

	        
	        if((PtzManage_Consumer::Instance()->m_strProductCode == "RPW1B") && \
	            pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
	        {
	            TimerPool::singleShot(100, std::bind(&MainThread::VoiceVolControl, MainThread::Instance()), TimerDriverType("21VoiceVolControl"));
	        }
	    }
    }

    
    
	const IpcSysJsonPara::CameraParam_t *pstCamParam = NULL;
	GetStructPtrM(pstCamParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
	
	for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
	{
	    if((0 != IrCutManage::Instance()->GetCurImgMode(s32Chn)) && (3 == pstCamParam->IRCutMode))
	    {
			SensorConfig::Instance()->configSwCDS_auto_Status(s32Chn, 1);
	    }
	    
	    
	    if((0 == IrCutManage::Instance()->GetCurImgMode(s32Chn)) && \
	        ((pstCamParam->WhiteLight == 0) || (pstCamParam->WhiteLight == 1)))
	   {
			const IpcSysJsonPara::CameraParam_t *pstCamera = NULL;
			GetStructPtrM(pstCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
			SensorConfig::Instance()->configSupplementLight(s32Chn, 1, pstCamera[s32Chn].WhiteLight);
	    }
        IrCutEngine::Instance()->addTask4Privatemode(0, s32Chn);
	}    
    
    _bWorkStatus = false;

    DEBUG("Ok");
}

PtzManage_Consumer::PanoramaHandle_S::PanoramaHandle_S()
{
    _bWorkStatus = false;
    _u32TimerId = 0;
    _u32LastRequestPos = 0;
    _u32ReservePos = PtzManage_Consumer::Instance()->m_u32PtzMaxStep[0] * 45 / 360;
}

PtzManage_Consumer::PanoramaHandle_S::~PanoramaHandle_S()
{
    if(_u32TimerId > 0)
    {
        TimerPool::killTimer(_u32TimerId);
        _u32TimerId = 0;
    }
    
    if(_bWorkStatus)
    {
        End();
    }
}

void PtzManage_Consumer::PanoramaHandle_S::HandleTimeout()
{
    CDEBUG(DBG_COLOR_RED, "TimeOut");

    if(_u32TimerId > 0)
    {
        TimerPool::killTimer(_u32TimerId);
        _u32TimerId = 0;
    }

    if(_bWorkStatus)
    {
        End();
    }
}

void PtzManage_Consumer::PanoramaHandle_S::Start(const unsigned int u32Timeout)
{
    RsMuteLock::RsObjLock HandleLock(_HandleLock);
    if(_bWorkStatus)
    {
        CDEBUG(DBG_COLOR_RED, "Panorama is working");
        return;
    }

    _bWorkStatus = true;

	IpcSysJsonPara::CoverParam_t stCoverParam[MAX_CHN_NUM][MAX_COVER_NUM], stCoverParamBp[MAX_CHN_NUM][MAX_COVER_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_COVER, stCoverParam);
	rs_memcpy_s(stCoverParamBp, sizeof(stCoverParamBp), stCoverParam, sizeof(stCoverParam));

	for (int ch = 0; ch < MAX_CHN_NUM; ch++)
	{
		for (int i = 0; i < MAX_COVER_NUM; ++i)
		{
			stCoverParam[ch][i].CoverEnable = 0;
		}
	}
	if (memcmp(stCoverParam, stCoverParamBp, sizeof(stCoverParamBp)))
	{
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_COVER, stCoverParam, false);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_LIVE_COVER, stCoverParamBp, stCoverParam);
	}

    
    if((PtzManage_Consumer::Instance()->m_strProductCode == "RPW1B") && \
        pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        const IpcSysJsonPara::VolumeParam_t* pstVolume = NULL;
        GetStructPtrM(pstVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
        
        SdkCp::AudioInParam_S stParam{};

        stParam.bMicIn = pstVolume->AudioIn ? 0 : 1;
        if (pstVolume->Audiotype == AT_G711A)
            stParam.eEncodeType = SdkCp::G711A_E;
        else if (pstVolume->Audiotype == AT_G711U)
            stParam.eEncodeType = SdkCp::G711U_E;
        else if (pstVolume->Audiotype == AT_ADPCM)
            stParam.eEncodeType = SdkCp::PCM_E;
        else
            CDEBUG(DBG_COLOR_RED, "Not match Audiotype = %d", pstVolume->Audiotype);

        SdkCp::SetParam(s32Chn, SdkCp::AUDIO_IN_PARAM_E, &stParam, true);
    }

	PtzManage_Consumer::Instance()->ConfigIgnoreMdAlarm(true);
    
    
    
	const IpcSysJsonPara::CameraParam_t *pstCamParam = NULL;
	GetStructPtrM(pstCamParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
    if(PtzManage_Consumer::Instance()->m_strProductCode == "RPW1B")
    {
        if(pstCamParam->Mirror)
        {
            
            PtzManage_Consumer::Instance()->MovePos(PtzManage_Consumer::Instance()->m_u32PtzMaxStep[0], -PtzManage_Consumer::Instance()->m_u32PtzMaxStep[1]);
            ho::thread::sleep(100);
            PtzManage_Consumer::Instance()->MovePos(-_u32ReservePos, PtzManage_Consumer::Instance()->m_u32PtzMaxStep[1] / 2);
        }
        else
        {
            PtzManage_Consumer::Instance()->MovePos(-PtzManage_Consumer::Instance()->m_u32PtzMaxStep[0], -PtzManage_Consumer::Instance()->m_u32PtzMaxStep[1]);
            ho::thread::sleep(100);
            PtzManage_Consumer::Instance()->MovePos(_u32ReservePos, PtzManage_Consumer::Instance()->m_u32PtzMaxStep[1] / 2);
        }
    }

    if(ipccommon::devhal::ptzDev::stop() != 0)
    {
        CDEBUG(DBG_COLOR_RED, "stop failed");
    }

    
    _u32TimerId = TimerPool::startTimer(u32Timeout * 1000, std::bind(&PtzManage_Consumer::PanoramaHandle_S::HandleTimeout, this), TimerDriverType("22HandleTimeout"), 0);

    DEBUG("Ok");
}

void PtzManage_Consumer::PanoramaHandle_S::End()
{
    RsMuteLock::RsObjLock HandleLock(_HandleLock);

    if(_u32TimerId > 0)
    {
        TimerPool::killTimer(_u32TimerId);
        _u32TimerId = 0;
    }
    
    if(_bWorkStatus == false)
    {
        CDEBUG(DBG_COLOR_RED, "Panorama is not working");
        return;
    }
    
    
    PtzManage_Consumer::Instance()->MovePos(-PtzManage_Consumer::Instance()->m_u32PtzMaxStep[0], -PtzManage_Consumer::Instance()->m_u32PtzMaxStep[1]);
    ho::thread::sleep(100);
    PtzManage_Consumer::Instance()->MovePos(PtzManage_Consumer::Instance()->m_s32DelaySavePos[0], PtzManage_Consumer::Instance()->m_s32DelaySavePos[1]);
    if(ipccommon::devhal::ptzDev::stop() != 0)
    {
        CDEBUG(DBG_COLOR_RED, "stop failed");
    }

	PtzManage_Consumer::Instance()->ConfigIgnoreMdAlarm(false);

    
    if((PtzManage_Consumer::Instance()->m_strProductCode == "RPW1B") && \
        pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        TimerPool::singleShot(100, std::bind(&MainThread::VoiceVolControl, MainThread::Instance()), TimerDriverType("23HandleTimeout"));
    }

    
    
	IpcSysJsonPara::CoverParam_t stCoverParam[MAX_CHN_NUM][MAX_COVER_NUM], stCoverParamBp[MAX_CHN_NUM][MAX_COVER_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_COVER, stCoverParam);
	rs_memcpy_s(stCoverParamBp, sizeof(stCoverParamBp), stCoverParam, sizeof(stCoverParam));
	for (int ch = 0; ch < MAX_CHN_NUM; ch++)
	{
		for (int i = 0; i < MAX_COVER_NUM; ++i)
		{
			stCoverParam[ch][i].CoverEnable = 1;
		}
	}
	if (memcmp(stCoverParam, stCoverParamBp, sizeof(stCoverParamBp)))
	{
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_COVER, stCoverParam, false);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_LIVE_COVER, stCoverParamBp, stCoverParam);
	}
	
    _u32LastRequestPos = 0;
    _bWorkStatus = false;

    DEBUG("Ok");
}

void PtzManage_Consumer::PanoramaHandle_S::GetImageData(const unsigned int u32Timeout, const unsigned int u32Position, std::vector<char> &vImageData)
{
    if(_u32TimerId > 0)
    {
        TimerPool::killTimer(_u32TimerId);
        _u32TimerId = 0;
    }
    
    RsMuteLock::RsObjLock HandleLock(_HandleLock);
    if(_bWorkStatus == false)
    {
        CDEBUG(DBG_COLOR_RED, "Please start first");   
        return;
    }

    
    int s32Horizontal = (u32Position - _u32LastRequestPos) * (PtzManage_Consumer::Instance()->m_u32PtzMaxStep[0] - 2 * _u32ReservePos) / 100;  
    _u32LastRequestPos = u32Position;  

	const IpcSysJsonPara::CameraParam_t *pstCamParam = NULL;
	GetStructPtrM(pstCamParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
    if(pstCamParam->Mirror)
    {
        
        PtzManage_Consumer::Instance()->MovePos(-s32Horizontal, 0);
    }
    else
    {
        PtzManage_Consumer::Instance()->MovePos(s32Horizontal, 0);
    }
    
    if(ipccommon::devhal::ptzDev::stop() != 0)
    {
        CDEBUG(DBG_COLOR_RED, "stop failed");
    }

    
    SnapManager::Image img;
	if(!SnapManager::GetImage(img, 0, 640, 480))//RES_VGA
    {
        CDEBUG(DBG_COLOR_RED, "Snap failed");
        return;
    }

    rs_memcpy_s(vImageData.data(), vImageData.size(), img.Data.data(), img.Data.size());

    
    _u32TimerId = TimerPool::startTimer(u32Timeout * 1000, std::bind(&PtzManage_Consumer::PanoramaHandle_S::HandleTimeout, this), TimerDriverType("24HandleTimeout"), 0);

    DEBUG("Ok, u32Position = %d", u32Position);
}

void PtzManage_Consumer::PanoramaHandle_S::RapidPositioning(const unsigned int u32Position)
{
    RsMuteLock::RsObjLock HandleLock(_HandleLock);
    if(_bWorkStatus)
    {
        CDEBUG(DBG_COLOR_RED, "Panorama is working");
        return;
    }

    _bWorkStatus = true;
    PtzManage_Consumer::Instance()->ConfigIgnoreMdAlarm(true);
    int s32Horizontal = 0, s32Vertical = 0;
	const IpcSysJsonPara::CameraParam_t *pstCamParam = NULL;
	GetStructPtrM(pstCamParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
    if(pstCamParam->Mirror)
    {
        
        s32Horizontal = (PtzManage_Consumer::Instance()->m_u32PtzMaxStep[0] * (100 - u32Position) / 100) - PtzManage_Consumer::Instance()->m_s32CurPos[0];
    }
    else
    {
        s32Horizontal = (PtzManage_Consumer::Instance()->m_u32PtzMaxStep[0] * u32Position / 100) - PtzManage_Consumer::Instance()->m_s32CurPos[0];
    }

    
    if(PtzManage_Consumer::Instance()->m_strProductCode == "RPW1B")
    {
        s32Vertical = PtzManage_Consumer::Instance()->m_u32PtzMaxStep[1] / 2 - PtzManage_Consumer::Instance()->m_s32CurPos[1];
    }

    
    if((PtzManage_Consumer::Instance()->m_strProductCode == "RPW1B") && \
        pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        const IpcSysJsonPara::VolumeParam_t* pstVolume = NULL;
        GetStructPtrM(pstVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
        
        SdkCp::AudioInParam_S stParam{};

        stParam.bMicIn = pstVolume->AudioIn ? 0 : 1;
        if (pstVolume->Audiotype == AT_G711A)
            stParam.eEncodeType = SdkCp::G711A_E;
        else if (pstVolume->Audiotype == AT_G711U)
            stParam.eEncodeType = SdkCp::G711U_E;
        else if (pstVolume->Audiotype == AT_ADPCM)
            stParam.eEncodeType = SdkCp::PCM_E;
        else
            CDEBUG(DBG_COLOR_RED, "Not match Audiotype = %d", pstVolume->Audiotype);

        SdkCp::SetParam(s32Chn, SdkCp::AUDIO_IN_PARAM_E, &stParam, true);
    }
		
	PtzManage_Consumer::Instance()->ConfigIgnoreMdAlarm(true);

    PtzManage_Consumer::Instance()->MovePos(s32Horizontal, s32Vertical);
    if(ipccommon::devhal::ptzDev::stop() != 0)
    {
        CDEBUG(DBG_COLOR_RED, "stop failed");
    }
	
    PtzManage_Consumer::Instance()->ConfigIgnoreMdAlarm(false);

    
    if((PtzManage_Consumer::Instance()->m_strProductCode == "RPW1B") && \
        pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        TimerPool::singleShot(100, std::bind(&MainThread::VoiceVolControl, MainThread::Instance()), TimerDriverType("25VoiceVolControl"));
    }

    PtzManage_Consumer::Instance()->DelaySavePos();
    _bWorkStatus = false;

    DEBUG("Ok, u32Position = %d", u32Position);
}

PtzManage_Consumer::AutoCalibration_S::AutoCalibration_S()
{
    _bWorkStatus = false;
    _ThreadId = 0;
}

PtzManage_Consumer::AutoCalibration_S::~AutoCalibration_S()
{
    if(_bWorkStatus)
    {
        Stop();
    }
}

void PtzManage_Consumer::AutoCalibration_S::Start()
{
    RsMuteLock::RsObjLock HandleLock(_HandleLock);
    if(_bWorkStatus)
    {
        CDEBUG(DBG_COLOR_RED, "Auto calibration is working");
        return;
    }

    _bWorkStatus = true;
    _ThreadId = CreateDetachedThread(ThreadBody, this);
	if(_ThreadId < 0)
	{
        _bWorkStatus = false;
        CDEBUG(DBG_COLOR_RED, "Create ThreadBody failed");
	}

    DEBUG("Ok");
}

void PtzManage_Consumer::AutoCalibration_S::Stop()
{
    RsMuteLock::RsObjLock HandleLock(_HandleLock);
    if(_bWorkStatus == false)
    {
        CDEBUG(DBG_COLOR_RED, "Auto calibration is not working");
        return;
    }

    if(_ThreadId > 0)
    {
        CancelThread(_ThreadId);
        _ThreadId = 0;
    }

    if(ipccommon::devhal::ptzDev::stop() != 0)
    {
        CDEBUG(DBG_COLOR_RED, "stop failed");
    }
	
	PtzManage_Consumer::Instance()->ConfigIgnoreMdAlarm(false);

    
    if((PtzManage_Consumer::Instance()->m_strProductCode == "RPW1B") && \
        pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        TimerPool::singleShot(100, std::bind(&MainThread::VoiceVolControl, MainThread::Instance()), TimerDriverType("26VoiceVolControl"));
    }

    _bWorkStatus = false;
    
    DEBUG("Ok");
}

void *PtzManage_Consumer::AutoCalibration_S::ThreadBody(void *pParam)
{
    prctl(PR_SET_NAME, (unsigned long)"AutoCalibration ThreadBody", 0, 0, 0);

    
    if((PtzManage_Consumer::Instance()->m_strProductCode == "RPW1B") && \
        pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        const IpcSysJsonPara::VolumeParam_t* pstVolume = NULL;
        GetStructPtrM(pstVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
        
        SdkCp::AudioInParam_S stParam{};

        stParam.bMicIn = pstVolume->AudioIn ? 0 : 1;
        if (pstVolume->Audiotype == AT_G711A)
            stParam.eEncodeType = SdkCp::G711A_E;
        else if (pstVolume->Audiotype == AT_G711U)
            stParam.eEncodeType = SdkCp::G711U_E;
        else if (pstVolume->Audiotype == AT_ADPCM)
            stParam.eEncodeType = SdkCp::PCM_E;
        else
            CDEBUG(DBG_COLOR_RED, "Not match Audiotype = %d", pstVolume->Audiotype);

        SdkCp::SetParam(s32Chn, SdkCp::AUDIO_IN_PARAM_E, &stParam, true);
    }

	PtzManage_Consumer::Instance()->ConfigIgnoreMdAlarm(true);

    do
    {
        
        bool bVertical = false;
        if((PtzManage_Consumer::Instance()->m_pstPrivacyModeHandle == NULL) || (false == PtzManage_Consumer::Instance()->m_pstPrivacyModeHandle->GetWorkStatus()))
        {
            bVertical = true;
        }
        
        
        if(false == PtzManage_Consumer::Instance()->MovePos(-PtzManage_Consumer::Instance()->m_u32PtzMaxStep[0], bVertical ? -PtzManage_Consumer::Instance()->m_u32PtzMaxStep[1] : 0))
        {
            CDEBUG(DBG_COLOR_RED, "MovePos failed");
            break;
        }
        
        ho::thread::sleep(100);

        
        if(false == PtzManage_Consumer::Instance()->MovePos(PtzManage_Consumer::Instance()->m_s32DelaySavePos[0], bVertical ? PtzManage_Consumer::Instance()->m_s32DelaySavePos[1] : 0))
        {
            CDEBUG(DBG_COLOR_RED, "MovePos failed");
            break;
        }
    }while(0);

    if(ipccommon::devhal::ptzDev::stop() != 0)
    {
        CDEBUG(DBG_COLOR_RED, "stop failed");
    }

	PtzManage_Consumer::Instance()->ConfigIgnoreMdAlarm(false);

    
    if((PtzManage_Consumer::Instance()->m_strProductCode == "RPW1B") && \
        pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        TimerPool::singleShot(100, std::bind(&MainThread::VoiceVolControl, MainThread::Instance()), TimerDriverType("27VoiceVolControl"));
    }
    
    DEBUG("Pos[0] = %d, [1] = %d", PtzManage_Consumer::Instance()->m_s32DelaySavePos[0], PtzManage_Consumer::Instance()->m_s32DelaySavePos[1]);

    PtzManage_Consumer::AutoCalibration_S *pAutoCalibration = (PtzManage_Consumer::AutoCalibration_S *)pParam;
    pAutoCalibration->_bWorkStatus = false;

    
    if(PtzManage_Consumer::Instance()->m_pstHumanTracking)
    {
        PtzManage_Consumer::Instance()->m_pstHumanTracking->ConfigRights(true);
    }

    return NULL;
}

PtzManage_Consumer::ContinuedTurn_S::ContinuedTurn_S()
{
    pthread_mutex_init(&_StatusLock, NULL);
    pthread_cond_init(&_StatusCond, NULL);

    _u32TimerId = 0;
    _eStatus = CONTINUED_TURN_STOP;
    _bThreadRun = true;

    _ThreadId = CreateNormalThread(ContinuedTurnThread, this);
	if(_ThreadId < 0)
	{
	    _bThreadRun = false;
        CDEBUG(DBG_COLOR_RED, "Create ContinuedTurnThread failed");
	}
}

PtzManage_Consumer::ContinuedTurn_S::~ContinuedTurn_S()
{
    if(_u32TimerId > 0)
    {
        TimerPool::killTimer(_u32TimerId);
        _u32TimerId = 0;
    }
    
    pthread_mutex_lock(&_StatusLock);
    _bThreadRun = false;
    pthread_mutex_unlock(&_StatusLock);
    pthread_cond_signal(&_StatusCond);
    
    if(_ThreadId > 0)
    {
        WaitExitThread(_ThreadId);
        _ThreadId = -1;
    }

    pthread_mutex_destroy(&_StatusLock);
	pthread_cond_destroy(&_StatusCond);
}

void PtzManage_Consumer::ContinuedTurn_S::ContinuedTurnTimeout()
{
    if(_u32TimerId > 0)
    {
        TimerPool::killTimer(_u32TimerId);
        _u32TimerId = 0;
    }

    if(_eStatus != CONTINUED_TURN_STOP)
    {
        Stop();
    }
    
    if(_bStopHumanTracking && PtzManage_Consumer::Instance()->m_pstHumanTracking)
    {
        PtzManage_Consumer::Instance()->m_pstHumanTracking->ConfigRights(true);
    }
}

/**
  */
void PtzManage_Consumer::ContinuedTurn_S::Start(unsigned int u32Timeout, bool bMute, bool bSavePos, bool bStopHumanTracking)
{
    pthread_mutex_lock(&_StatusLock);

    if(_eStatus == CONTINUED_TURN_STOP)
    {
        
        _bSavePos = bSavePos;
        if(bSavePos && (PtzManage_Consumer::Instance()->m_u32DelaySavePosTimerId > 0))
        {
            TimerPool::killTimer(PtzManage_Consumer::Instance()->m_u32DelaySavePosTimerId);
            PtzManage_Consumer::Instance()->m_u32DelaySavePosTimerId = 0;
        }

        _bStopHumanTracking = bStopHumanTracking;
        
        if((u32Timeout > 0) && (_u32TimerId == 0))
        {
            _u32TimerId = TimerPool::startTimer(u32Timeout, std::bind(&PtzManage_Consumer::ContinuedTurn_S::ContinuedTurnTimeout, this), TDT_NewDriver, 0);
        }

        
        _bMute = bMute;
        if(bMute)
        {
            const IpcSysJsonPara::VolumeParam_t* pstVolume = NULL;
            GetStructPtrM(pstVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
            
            SdkCp::AudioInParam_S stParam{};

            stParam.bMicIn = pstVolume->AudioIn ? 0 : 1;
            if (pstVolume->Audiotype == AT_G711A)
                stParam.eEncodeType = SdkCp::G711A_E;
            else if (pstVolume->Audiotype == AT_G711U)
                stParam.eEncodeType = SdkCp::G711U_E;
            else if (pstVolume->Audiotype == AT_ADPCM)
                stParam.eEncodeType = SdkCp::PCM_E;
            else
                CDEBUG(DBG_COLOR_RED, "Not match Audiotype = %d", pstVolume->Audiotype);

            SdkCp::SetParam(s32Chn, SdkCp::AUDIO_IN_PARAM_E, &stParam, true);
        }
    }

    pthread_mutex_unlock(&_StatusLock);
    pthread_cond_signal(&_StatusCond);
}

void PtzManage_Consumer::ContinuedTurn_S::Stop()
{
    if(_u32TimerId > 0)
    {
        TimerPool::killTimer(_u32TimerId);
        _u32TimerId = 0;
    }
    
    pthread_mutex_lock(&_StatusLock);
    
    if(_eStatus != CONTINUED_TURN_STOP)
    {
        _eStatus = CONTINUED_TURN_STOP;

        if(ipccommon::devhal::ptzDev::stop() != 0)
        {
            CDEBUG(DBG_COLOR_RED, "stop failed");
        }

        
        if(_bMute)
        {
            TimerPool::singleShot(100, std::bind(&MainThread::VoiceVolControl, MainThread::Instance()), TimerDriverType("29VoiceVolControl"));
        }

        if(_bSavePos)
        {
            PtzManage_Consumer::Instance()->DelaySavePos();
        }
    }

    pthread_mutex_unlock(&_StatusLock);
    pthread_cond_signal(&_StatusCond);
}

void PtzManage_Consumer::ContinuedTurn_S::SetStatus(ContinuedTurnStatus_E eStatus)
{
    if(_u32TimerId > 0)
    {
        TimerPool::resetTimer(_u32TimerId, std::bind(&PtzManage_Consumer::ContinuedTurn_S::ContinuedTurnTimeout, this));
    }
    
    if(eStatus == _eStatus)
    {
        return;
    }

    pthread_mutex_lock(&_StatusLock);
    _eStatus = eStatus;
    pthread_mutex_unlock(&_StatusLock);
    pthread_cond_signal(&_StatusCond);
}

void *PtzManage_Consumer::ContinuedTurn_S::ContinuedTurnThread(void *pParam)
{
    prctl(PR_SET_NAME, (unsigned long)"ContinuedTurnThread", 0, 0, 0);

    ContinuedTurn_S *pstContinuedTurn = (ContinuedTurn_S *)pParam;
	const IpcSysJsonPara::CameraParam_t *pstCamParam = NULL;
	GetStructPtrM(pstCamParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
    
    while(pstContinuedTurn->_bThreadRun)
    {
        
        pthread_mutex_lock(&pstContinuedTurn->_StatusLock);
        while(pstContinuedTurn->_bThreadRun && pstContinuedTurn->_eStatus == CONTINUED_TURN_STOP)
        {
            pthread_cond_wait(&pstContinuedTurn->_StatusCond, &pstContinuedTurn->_StatusLock);
        }
        pthread_mutex_unlock(&pstContinuedTurn->_StatusLock);

        int s32HStep = 0, s32VStep = 0;
        
        switch(pstContinuedTurn->_eStatus)
        {
            case CONTINUED_TURN_UP:
            {
                if(PtzManage_Consumer::Instance()->m_strProductCode == "RPW1B")
                {
                    if(((pstCamParam->Rotate == 0) && (pstCamParam->Flip == 1)) || \
                        ((pstCamParam->Rotate == 2) && (pstCamParam->Flip == 0)))
                    {
                        s32VStep = VERTICAL_STEP_BASE;
                    }
                    else
                    {
                        s32VStep = -VERTICAL_STEP_BASE;
                    }
                }
            }
                break;
            case CONTINUED_TURN_DOWN:
            {
                if(PtzManage_Consumer::Instance()->m_strProductCode == "RPW1B")
                {
                    if(((pstCamParam->Rotate == 0) && (pstCamParam->Flip == 1)) || \
                        ((pstCamParam->Rotate == 2) && (pstCamParam->Flip == 0)))
                    {
                        s32VStep = -VERTICAL_STEP_BASE;
                    }
                    else
                    {
                        s32VStep = VERTICAL_STEP_BASE;
                    }
                }
            }
                break;
            case CONTINUED_TURN_LEFT:
            {
                if(((pstCamParam->Rotate == 0) && (pstCamParam->Mirror == 1)) || \
                    ((pstCamParam->Rotate == 2) && (pstCamParam->Mirror == 0)))
                {
                    s32HStep = HORIZONTAL_STEP_BASE;
                }
                else
                {
                    s32HStep = -HORIZONTAL_STEP_BASE;
                }
            }
                break;
            case CONTINUED_TURN_RIGHT:
            {
                if(((pstCamParam->Rotate == 0) && (pstCamParam->Mirror == 1)) || \
                    ((pstCamParam->Rotate == 2) && (pstCamParam->Mirror == 0)))
                {
                    s32HStep = -HORIZONTAL_STEP_BASE;
                }
                else
                {
                    s32HStep = HORIZONTAL_STEP_BASE;
                }
            }
                break;
        }
        
        
        if(((s32HStep == 0) && (s32VStep == 0)) || \
           ((s32HStep > 0) && (PtzManage_Consumer::Instance()->m_s32CurPos[0] + s32HStep > PtzManage_Consumer::Instance()->m_u32PtzMaxCtrlStep[0])) || \
           ((s32HStep < 0) && (PtzManage_Consumer::Instance()->m_s32CurPos[0] + s32HStep < 0)) || \
           ((s32VStep > 0) && (PtzManage_Consumer::Instance()->m_s32CurPos[1] + s32VStep > PtzManage_Consumer::Instance()->m_u32PtzMaxCtrlStep[1])) || \
           ((s32VStep < 0) && (PtzManage_Consumer::Instance()->m_s32CurPos[1] + s32VStep < 0)))
        {
            ho::thread::sleep(10);
        }
        else
        {
            PtzManage_Consumer::Instance()->MovePos(s32HStep, s32VStep);
        }
    }
    
    return NULL;
}

PtzManage_Consumer::KeepWatch_S::KeepWatch_S()
{
    _bWorkStatus = false;
    _ThreadId = 0;
}

PtzManage_Consumer::KeepWatch_S::~KeepWatch_S()
{
    if(_bWorkStatus)
    {
        Stop();
    }
}

void PtzManage_Consumer::KeepWatch_S::Start(const unsigned int u32Index)
{
    RsMuteLock::RsObjLock HandleLock(_HandleLock);
    if(_bWorkStatus)
    {
        CDEBUG(DBG_COLOR_RED, "KeepWatch is working");
        return;
    }

    _u32Index = u32Index;
    _bWorkStatus = true;
    _ThreadId = CreateDetachedThread(ThreadBody, this);
	if(_ThreadId <= 0)
	{
        _bWorkStatus = false;
        CDEBUG(DBG_COLOR_RED, "Create ThreadBody failed");
	}

    DEBUG("Ok");
}

void PtzManage_Consumer::KeepWatch_S::Stop()
{
    RsMuteLock::RsObjLock HandleLock(_HandleLock);
    if(_bWorkStatus == false)
    {
        CDEBUG(DBG_COLOR_RED, "KeepWatch is not working");
        return;
    }

    if(_ThreadId > 0)
    {
        CancelThread(_ThreadId);
        _ThreadId = 0;
    }

    if(ipccommon::devhal::ptzDev::stop() != 0)
    {
        CDEBUG(DBG_COLOR_RED, "stop failed");
    }

	PtzManage_Consumer::Instance()->ConfigIgnoreMdAlarm(false);

    
    if((PtzManage_Consumer::Instance()->m_strProductCode == "RPW1B") && \
        pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        TimerPool::singleShot(100, std::bind(&MainThread::VoiceVolControl, MainThread::Instance()), TimerDriverType("30VoiceVolControl"));
    }
    
    _bWorkStatus = false;
    
    DEBUG("Ok");
}

void *PtzManage_Consumer::KeepWatch_S::ThreadBody(void *pParam)
{
    prctl(PR_SET_NAME, (unsigned long)"KeepWatch ThreadBody", 0, 0, 0);
    PtzManage_Consumer::KeepWatch_S *pstKeepWatch = (PtzManage_Consumer::KeepWatch_S *)pParam;

    
    if((PtzManage_Consumer::Instance()->m_strProductCode == "RPW1B") && \
        pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        const IpcSysJsonPara::VolumeParam_t* pstVolume = NULL;
        GetStructPtrM(pstVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
        
        SdkCp::AudioInParam_S stParam{};

        stParam.bMicIn = pstVolume->AudioIn ? 0 : 1;
        if (pstVolume->Audiotype == AT_G711A)
            stParam.eEncodeType = SdkCp::G711A_E;
        else if (pstVolume->Audiotype == AT_G711U)
            stParam.eEncodeType = SdkCp::G711U_E;
        else if (pstVolume->Audiotype == AT_ADPCM)
            stParam.eEncodeType = SdkCp::PCM_E;
        else
            CDEBUG(DBG_COLOR_RED, "Not match Audiotype = %d", pstVolume->Audiotype);

        SdkCp::SetParam(s32Chn, SdkCp::AUDIO_IN_PARAM_E, &stParam, true);
    }

	PtzManage_Consumer::Instance()->ConfigIgnoreMdAlarm(true);
	const IpcSysJsonPara::PTZConsumerParam_t *pstPtzParam = NULL;
	GetStructPtrM(pstPtzParam, IpcSysJsonPara::PTZConsumerParam_t, IpcSysJsonPara::TYPE_PTZ_CONSUMER);
	
    PtzManage_Consumer::Instance()->MovePos(pstPtzParam->KeepWatchInfo[pstKeepWatch->_u32Index].horizontal_pos - PtzManage_Consumer::Instance()->m_s32CurPos[0], \
                                   pstPtzParam->KeepWatchInfo[pstKeepWatch->_u32Index].vertical_pos - PtzManage_Consumer::Instance()->m_s32CurPos[1]);

    if(ipccommon::devhal::ptzDev::stop() != 0)
    {
        CDEBUG(DBG_COLOR_RED, "stop failed");
    }

	PtzManage_Consumer::Instance()->ConfigIgnoreMdAlarm(false);

    
    if((PtzManage_Consumer::Instance()->m_strProductCode == "RPW1B") && \
        pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        TimerPool::singleShot(100, std::bind(&MainThread::VoiceVolControl, MainThread::Instance()), TimerDriverType("31VoiceVolControl"));
    }

    DEBUG("KeepWatch pos[0] = %d, [1] = %d, Cur pos[0] = %d, [1] = %d",
            pstPtzParam->KeepWatchInfo[pstKeepWatch->_u32Index].horizontal_pos, pstPtzParam->KeepWatchInfo[pstKeepWatch->_u32Index].vertical_pos,
            PtzManage_Consumer::Instance()->m_s32CurPos[0], PtzManage_Consumer::Instance()->m_s32CurPos[1]);

    
    PtzManage_Consumer::Instance()->DelaySavePos();

    pstKeepWatch->_bWorkStatus = false;

    
    if(PtzManage_Consumer::Instance()->m_pstHumanTracking)
    {
        PtzManage_Consumer::Instance()->m_pstHumanTracking->ConfigRights(true);
    }

    return NULL;
}

void PtzManage_Consumer::DelayConfigIgnoreMdAlarm(bool bIgnoreMdAlarm)
{
    RsMuteLock::RsObjLock IgnoreMdAlarmLock(m_IgnoreMdAlarmLock);
    m_bIgnoreMdAlarm = bIgnoreMdAlarm;

    DEBUG("bIgnoreMdAlarm = %d", bIgnoreMdAlarm);
}

void PtzManage_Consumer::ConfigIgnoreMdAlarm(bool bIgnoreMdAlarm)
{
    RsMuteLock::RsObjLock IgnoreMdAlarmLock(m_IgnoreMdAlarmLock);
    
    if(m_s32IgnoreMdAlarmTimerId > 0)
    {
        TimerPool::killTimer(m_s32IgnoreMdAlarmTimerId);
        m_s32IgnoreMdAlarmTimerId = 0;
    }
    
    
    if(bIgnoreMdAlarm == false)
    {
        m_s32IgnoreMdAlarmTimerId = TimerPool::startTimer(1000, std::bind(&PtzManage_Consumer::DelayConfigIgnoreMdAlarm, this, bIgnoreMdAlarm), TimerDriverType("32DelayConfigIgnoreMdAlarm"), 0);
    }
    else
    {
        m_bIgnoreMdAlarm = bIgnoreMdAlarm;
    }

    DEBUG("bIgnoreMdAlarm = %d", bIgnoreMdAlarm);
}


PtzManage_Consumer::HumanTracking_S::HumanTracking_S()
{
    _s32ConfigRightsTimerId = 0;
    _bCanWork = true;   
    _u32UpdateTimerId = 0;
    _u8LastTurnDir = 0xff;
    _u64LastObjId = 0xffffffffffffffff;
    _u32ResetPosTimerId = 0;
    _bWorkStateBeforeStop = false;

    _pstContinuedTurn = new ContinuedTurn_S;
    if(_pstContinuedTurn == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "new ContinuedTurn_S failed");
    }
}

PtzManage_Consumer::HumanTracking_S::~HumanTracking_S()
{
    Stop();
    
    if(_pstContinuedTurn)
    {
        delete _pstContinuedTurn;
        _pstContinuedTurn = NULL;
    }
}

void PtzManage_Consumer::HumanTracking_S::DelayConfigRights(bool bCanWork)
{
    RsMuteLock::RsObjLock ConfigRightsLock(_ConfigRightsLock);
    _bCanWork = bCanWork;
    DEBUG("bCanWork = %d", bCanWork);
}

void PtzManage_Consumer::HumanTracking_S::ConfigRights(bool bCanWork)
{
    RsMuteLock::RsObjLock ConfigRightsLock(_ConfigRightsLock);
    
    if(_s32ConfigRightsTimerId > 0)
    {
        TimerPool::killTimer(_s32ConfigRightsTimerId);
        _s32ConfigRightsTimerId = 0;
    }
    
    
    if(bCanWork)
    {
        _s32ConfigRightsTimerId = TimerPool::startTimer(3000, std::bind(&PtzManage_Consumer::HumanTracking_S::DelayConfigRights, this, bCanWork), TimerDriverType("33DelayConfigRights"), 0);
    }
    else
    {        
        _bCanWork = bCanWork;
        DEBUG("bCanWork = %d", bCanWork);

        Stop();
    }
}

bool PtzManage_Consumer::HumanTracking_S::GetRights()
{
    return _bCanWork;
}


void PtzManage_Consumer::HumanTracking_S::Stop(bool bNeedRestore)
{
    if(_u32UpdateTimerId > 0)
    {
        TimerPool::killTimer(_u32UpdateTimerId);
        _u32UpdateTimerId = 0;
    }

    if(_u32ResetPosTimerId > 0)
    {
        TimerPool::killTimer(_u32ResetPosTimerId);
        _u32ResetPosTimerId = 0;
    }

    if(_pstContinuedTurn && _pstContinuedTurn->GetWorkStatus())
    {
        _pstContinuedTurn->Stop();
    }

    if(bNeedRestore && _bWorkStateBeforeStop)
    {
        PtzManage_Consumer::Instance()->KeepWatchControl(1, 0);
    }
    
    _u64LastObjId = 0xffffffffffffffff;
    _u8LastTurnDir = 0xff;
}

void PtzManage_Consumer::HumanTracking_S::UpdateHumanObjInfoTimeout()
{
    Stop(true);

    CDEBUG(DBG_COLOR_RED, "Timeout");
}

void PtzManage_Consumer::HumanTracking_S::UpdateHumanObjInfo(const std::map<unsigned long long, ObjInfo_S> mapObjInfo)
{
    if(_u32UpdateTimerId > 0)
    {
        TimerPool::killTimer(_u32UpdateTimerId);
        _u32UpdateTimerId = 0;
    }

    if(_bCanWork == false)
    {
        return;
    }
     if(mapObjInfo.empty())
    {
        
        if(_pstContinuedTurn && _pstContinuedTurn->GetWorkStatus())
        {
            _pstContinuedTurn->Stop();
        }

        if((_u64LastObjId != 0xffffffffffffffff) && (_u32ResetPosTimerId == 0))
        {
            _u32ResetPosTimerId = TimerPool::startTimer(10*1000, std::bind(&PtzManage_Consumer::KeepWatchControl, PtzManage_Consumer::Instance(), 1, 0), TimerDriverType("34KeepWatchControl"), 0);
        }

        _u64LastObjId = 0xffffffffffffffff;
        _u8LastTurnDir = 0xff;
        return;
    }

    if(_u64LastObjId == 0xffffffffffffffff)
    {
        if(_u32ResetPosTimerId > 0)
        {
            TimerPool::killTimer(_u32ResetPosTimerId);
            _u32ResetPosTimerId = 0;
        }
        
        
        float fLastObjArea = 0.0;
        unsigned long long u64ObjId = 0;
        for(auto iter = mapObjInfo.begin(); iter != mapObjInfo.end(); iter++)
        {
            if(fLastObjArea > ((iter->second._fObjWidth) * (iter->second._fObjHeight)))
            {
                continue;
            }
            else
            {
                fLastObjArea = (iter->second._fObjWidth) * (iter->second._fObjHeight);
                u64ObjId = iter->first;
            }
        }

        
        
        _u64LastObjId = u64ObjId;
        _u8LastTurnDir = 0xff;
        
        if(_pstContinuedTurn && _pstContinuedTurn->GetWorkStatus())
        {
            _pstContinuedTurn->Stop();
        }

        return;
    }
    else
    {
        static unsigned long long u64LostTime = 0;     
        
        
        if(mapObjInfo.end() == mapObjInfo.find(_u64LastObjId))
        {
            
            
            struct timeval stTimeVal;
            gettimeofday(&stTimeVal, NULL);
            unsigned long long u64CurTime = stTimeVal.tv_sec;
            u64CurTime = u64CurTime * 1000000 + stTimeVal.tv_usec;

            if(u64LostTime == 0)
            {
                
                u64LostTime = u64CurTime;
            }
            else if(u64CurTime - u64LostTime >= 2 * 1000 * 1000)
            {
                _u64LastObjId = 0xffffffffffffffff;
                _u8LastTurnDir = 0xff;
                u64LostTime = 0;
            }
            
            if(_pstContinuedTurn && _pstContinuedTurn->GetWorkStatus())
            {
                _pstContinuedTurn->Stop();
            }

            if(_u32ResetPosTimerId == 0)
            {
                _u32ResetPosTimerId = TimerPool::startTimer(10*1000, std::bind(&PtzManage_Consumer::KeepWatchControl, PtzManage_Consumer::Instance(), 1, 0), TimerDriverType("35KeepWatchControl"), 0);
            }

            return;
        }
        else
        {
            u64LostTime = 0;    
            
            if(_u32ResetPosTimerId > 0)
            {
                TimerPool::killTimer(_u32ResetPosTimerId);
                _u32ResetPosTimerId = 0;
            }
            
            
            auto iter = mapObjInfo.find(_u64LastObjId);
            if(iter != mapObjInfo.end())
            {
                
                
                float fCurPosX = iter->second._fObjX + (iter->second._fObjWidth / 2);
                ContinuedTurn_S::ContinuedTurnStatus_E eTurnDir;
                if(fCurPosX > 0.65)
                {
                    eTurnDir = ContinuedTurn_S::CONTINUED_TURN_RIGHT;
                }
                else if(fCurPosX < 0.35)
                {
                    eTurnDir = ContinuedTurn_S::CONTINUED_TURN_LEFT;
                }
                else
                {
                    if(_pstContinuedTurn && _pstContinuedTurn->GetWorkStatus())
                    {
                        _pstContinuedTurn->Stop();
                    }

                    _u8LastTurnDir = 0xff;
                    return;
                }
                 if((_u8LastTurnDir != 0xff) && (eTurnDir != _u8LastTurnDir))
                {
                    if(_pstContinuedTurn && _pstContinuedTurn->GetWorkStatus())
                    {
                        _pstContinuedTurn->Stop();
                    }

                    _u8LastTurnDir = eTurnDir;
                    return;
                }
                else
                {
                    if(_pstContinuedTurn == NULL)
                    {
                        CDEBUG(DBG_COLOR_RED, "_pstContinuedTurn is null");
                        return;
                    }

                    if(false == _pstContinuedTurn->GetWorkStatus())
                    {
                        _pstContinuedTurn->Start(0, false, false, false);
                    }

                    _pstContinuedTurn->SetStatus(eTurnDir);
                    _u8LastTurnDir = eTurnDir;
                    _bWorkStateBeforeStop = true;
                    
                    
                    _u32UpdateTimerId = TimerPool::startTimer(1000, std::bind(&PtzManage_Consumer::HumanTracking_S::UpdateHumanObjInfoTimeout, this), TimerDriverType("36UpdateHumanObjInfoTimeout"), 0);
                }
            }
        }
    }
}

PtzManage_Consumer::PtzManage_Consumer()
{
    m_bInit = false;
    m_u32DelaySavePosTimerId = 0;
    m_pstPrivacyModeHandle = NULL;
    m_pstPanoramaHandle = NULL;
    m_pstAutoCalibration = NULL;
    m_pstContinuedTurn = NULL;
    m_pstHumanTracking = NULL;

	m_s32IgnoreMdAlarmTimerId = 0;
    m_bIgnoreMdAlarm = false;
	
}

PtzManage_Consumer::~PtzManage_Consumer()
{
    DeInitPtzManage();
}

bool PtzManage_Consumer::InitPtzManage()
{
    if(0 == pIpcJParmManage().getFuncSwitch()->SupportPTZ)
    {
        CDEBUG(DBG_COLOR_RED, "Device not support ptz!");
        return false;
    }

    if(ipccommon::devhal::ptzDev::init() != 0)
    {
        CDEBUG(DBG_COLOR_RED, "init failed");
        return false;
    }

    
	ReadOnlyparam_t stReadOnlyParam;
	pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam);
	
	const IpcSysJsonPara::PTZConsumerParam_t *pstPtzParam = NULL;
	GetStructPtrM(pstPtzParam, IpcSysJsonPara::PTZConsumerParam_t, IpcSysJsonPara::TYPE_PTZ_CONSUMER);
	
    m_strProductCode = stReadOnlyParam.ProductCode;
    rs_memcpy_s(&m_u32PtzMaxStep, sizeof(m_u32PtzMaxStep), stReadOnlyParam.ptz_max_step, sizeof(stReadOnlyParam.ptz_max_step));
    rs_memcpy_s(&m_u32PtzMaxCtrlStep, sizeof(m_u32PtzMaxCtrlStep), stReadOnlyParam.ptz_max_ctrl_step, sizeof(stReadOnlyParam.ptz_max_ctrl_step));
    m_s32CurPos[0] = pstPtzParam->HorizontalPos;
    m_s32CurPos[1] = pstPtzParam->VerticalPos;
    m_s32DelaySavePos[0] = pstPtzParam->HorizontalPos;
    m_s32DelaySavePos[1] = pstPtzParam->VerticalPos;

    
    if(pIpcJParmManage().getFuncSwitch()->SupportInprivateMode && \
        (m_strProductCode == "RPW1B"))
    {
        m_pstPrivacyModeHandle = new PrivacyModeHandle_S;
        if(m_pstPrivacyModeHandle == NULL)
        {
            CDEBUG(DBG_COLOR_RED, "new PrivacyModeHandle_S failed");
        }
    }

    
    m_pstAutoCalibration = new AutoCalibration_S;
    if(m_pstAutoCalibration == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "new AutoCalibration_S failed");
    }
    else
    {
        m_pstAutoCalibration->Start();
    }

    
    m_pstPanoramaHandle = new PanoramaHandle_S;
    if(m_pstPanoramaHandle == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "new PanoramaHandle_S failed");
    }

    
    m_pstContinuedTurn = new ContinuedTurn_S;
    if(m_pstContinuedTurn == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "new ContinuedTurn_S failed");
    }

    
    m_pstKeepWatch = new KeepWatch_S;
    if(m_pstKeepWatch == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "new KeepWatch_S failed");
    }

    
    m_pstHumanTracking = new HumanTracking_S;
    if(m_pstHumanTracking == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "new HumanTracking_S failed");
    }

    m_bInit = true;
    DEBUG("Ok, m_u32PtzMaxStep[0] = %d, m_u32PtzMaxStep[1] = %d, m_u32PtzMaxCtrlStep[0] = %d, m_u32PtzMaxCtrlStep[1] = %d", \
            m_u32PtzMaxStep[0], m_u32PtzMaxStep[1], m_u32PtzMaxCtrlStep[0], m_u32PtzMaxCtrlStep[1]);
    return true;
}

bool PtzManage_Consumer::DeInitPtzManage()
{
    if(0 == pIpcJParmManage().getFuncSwitch()->SupportPTZ)
    {
        CDEBUG(DBG_COLOR_RED, "Device not support ptz!");
        return false;
    }

    if(m_pstPrivacyModeHandle)
    {
        delete m_pstPrivacyModeHandle;
        m_pstPrivacyModeHandle = NULL;
    }

    if(m_pstPanoramaHandle)
    {
        delete m_pstPanoramaHandle;
        m_pstPanoramaHandle = NULL;
    }

    if(m_pstAutoCalibration)
    {
        delete m_pstAutoCalibration;
        m_pstAutoCalibration = NULL;
    }
    
    if(m_pstContinuedTurn)
    {
        delete m_pstContinuedTurn;
        m_pstContinuedTurn = NULL;
    }

    if(m_pstKeepWatch)
    {
        delete m_pstKeepWatch;
        m_pstKeepWatch = NULL;
    }

    if(m_pstHumanTracking)
    {
        delete m_pstHumanTracking;
        m_pstHumanTracking = NULL;
    }
    
    ipccommon::devhal::ptzDev::deinit();
    m_bInit = false;
    DEBUG("Ok");

    return true;
}

void PtzManage_Consumer::GetCurPosPercent(int s32PosPercent[2])
{
    for(int i = 0; i < 2; i++)
    {
        s32PosPercent[i] = m_s32CurPos[i] * 100 / m_u32PtzMaxCtrlStep[i];
        if(s32PosPercent[i] < 0)
        {
            s32PosPercent[i] = 0;
        }
        else if(s32PosPercent[i] > 100)
        {
            s32PosPercent[i] = 100;
        }
    }


	ReadOnlyparam_t stReadOnlyParam;
	pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam);

	const IpcSysJsonPara::CameraParam_t *pstCamParam = NULL;
	GetStructPtrM(pstCamParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

    if(((pstCamParam->Rotate == 0) && (pstCamParam->Mirror == 1)) || \
        ((pstCamParam->Rotate == 2) && (pstCamParam->Mirror == 0)))
    {
        s32PosPercent[0] = 100 - s32PosPercent[0];
    }
    
    if(m_strProductCode == "RPW1B")
    {
        if(((pstCamParam->Rotate == 0) && (pstCamParam->Flip == 1)) || \
            ((pstCamParam->Rotate == 2) && (pstCamParam->Flip == 0)))
        {
            s32PosPercent[1] = 100 - s32PosPercent[1];
        }
    }
}

void PtzManage_Consumer::GetNextPosPercent(int cmd,int s32PosPercent[2])
{
    {
    	switch(cmd)
    	{
			case ContinuedTurn_S::CONTINUED_TURN_UP:
			{
				s32PosPercent[0] = (m_s32CurPos[0]) * 100 / m_u32PtzMaxCtrlStep[0];
				s32PosPercent[1] = (m_s32CurPos[1] + VERTICAL_STEP_BASE) * 100 / m_u32PtzMaxCtrlStep[1];
				
			}
				break;
			case ContinuedTurn_S::CONTINUED_TURN_DOWN:
			{
				s32PosPercent[0] = (m_s32CurPos[0]) * 100 / m_u32PtzMaxCtrlStep[0];
				s32PosPercent[1] = (m_s32CurPos[1] - VERTICAL_STEP_BASE) * 100 / m_u32PtzMaxCtrlStep[1];
			}
				break;
			case ContinuedTurn_S::CONTINUED_TURN_LEFT:
			{
				s32PosPercent[0] = (m_s32CurPos[0] + HORIZONTAL_STEP_BASE) * 100 / m_u32PtzMaxCtrlStep[0];
				s32PosPercent[1] = (m_s32CurPos[1]) * 100 / m_u32PtzMaxCtrlStep[1];
			}
				break;
			case ContinuedTurn_S::CONTINUED_TURN_RIGHT:
			{	
				s32PosPercent[0] = (m_s32CurPos[0] - HORIZONTAL_STEP_BASE) * 100 / m_u32PtzMaxCtrlStep[0];
				s32PosPercent[1] = (m_s32CurPos[1]) * 100 / m_u32PtzMaxCtrlStep[1];
			}
				break;
			default:
			{
				s32PosPercent[0] = (m_s32CurPos[0]) * 100 / m_u32PtzMaxCtrlStep[0];
				s32PosPercent[1] = (m_s32CurPos[1]) * 100 / m_u32PtzMaxCtrlStep[1];
			}
		}
        if(s32PosPercent[0] < 0)
        {
            s32PosPercent[0] = 0;
        }
        else if(s32PosPercent[0] > 100)
        {
            s32PosPercent[0] = 100;
        }

		if(s32PosPercent[1] < 0)
        {
            s32PosPercent[1] = 0;
        }
        else if(s32PosPercent[1] > 100)
        {
            s32PosPercent[1] = 100;
        }
    }


	ReadOnlyparam_t stReadOnlyParam;
	pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam);

	const IpcSysJsonPara::CameraParam_t *pstCamParam = NULL;
	GetStructPtrM(pstCamParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

    if(((pstCamParam->Rotate == 0) && (pstCamParam->Mirror == 1)) || \
        ((pstCamParam->Rotate == 2) && (pstCamParam->Mirror == 0)))
    {
        s32PosPercent[0] = 100 - s32PosPercent[0];
    }
    
    if(m_strProductCode == "RPW1B")
    {
        if(((pstCamParam->Rotate == 0) && (pstCamParam->Flip == 1)) || \
            ((pstCamParam->Rotate == 2) && (pstCamParam->Flip == 0)))
        {
            s32PosPercent[1] = 100 - s32PosPercent[1];
        }
    }
}


/*
 
 
      s32Vertical -           ，               ，               
 
*/
bool PtzManage_Consumer::MovePos(const int s32Horizontal, const int s32Vertical)
{
    
    if(s32Horizontal != 0)
    {
        int s32HStep = s32Horizontal;   

        
        if(s32HStep >= 0)
        {
            s32HStep = (s32HStep + (HORIZONTAL_STEP_BASE - 1)) / HORIZONTAL_STEP_BASE * HORIZONTAL_STEP_BASE;
        }
        else
        {
            s32HStep = (s32HStep - (HORIZONTAL_STEP_BASE - 1)) / HORIZONTAL_STEP_BASE * HORIZONTAL_STEP_BASE;
        }

        do
        {
            int s32H_Value = 0;     
            if(0 != (s32HStep / HORIZONTAL_STEP_BASE))
            {
                s32H_Value = (s32HStep > 0) ? HORIZONTAL_STEP_BASE : -HORIZONTAL_STEP_BASE;
                s32HStep = (s32HStep > 0) ? (s32HStep - HORIZONTAL_STEP_BASE) : (s32HStep + HORIZONTAL_STEP_BASE);
            }
            else
            {
                s32H_Value = s32HStep;
                s32HStep = 0;
            }
            
            if(ipccommon::devhal::ptzDev::move(s32H_Value, 0) != 0)
            {
                CDEBUG(DBG_COLOR_RED, "Horizontal move failed, remaining steps(include current failed steps) : s32HStep = %d", s32HStep + s32H_Value);
                break;
            }

            m_s32CurPos[0] += s32H_Value;
            if(m_s32CurPos[0] < 0)
            {
                m_s32CurPos[0] = 0;
            }
            else if(m_s32CurPos[0] > m_u32PtzMaxStep[0])
            {
                m_s32CurPos[0] = m_u32PtzMaxStep[0];
            }
        }while(s32HStep);
    }

    
    if(s32Vertical != 0)
    {
        int s32VStep = s32Vertical;   

        
        if(s32VStep >= 0)
        {
            s32VStep = (s32VStep + (VERTICAL_STEP_BASE - 1)) / VERTICAL_STEP_BASE * VERTICAL_STEP_BASE;
        }
        else
        {
            s32VStep = (s32VStep - (VERTICAL_STEP_BASE - 1)) / VERTICAL_STEP_BASE * VERTICAL_STEP_BASE;
        }

        do
        {
            int s32V_Value = 0;     
            if(0 != (s32VStep / VERTICAL_STEP_BASE))
            {
                s32V_Value = (s32VStep > 0) ? VERTICAL_STEP_BASE : -VERTICAL_STEP_BASE;
                s32VStep = (s32VStep > 0) ? (s32VStep - VERTICAL_STEP_BASE) : (s32VStep + VERTICAL_STEP_BASE);
            }
            else
            {
                s32V_Value = s32VStep;
                s32VStep = 0;
            }

            if(ipccommon::devhal::ptzDev::move(0, s32V_Value) != 0)
            {
                CDEBUG(DBG_COLOR_RED, "Vertical move failed, remaining steps(include current failed steps) : s32VStep = %d", s32VStep + s32V_Value);
                break;
            }

            m_s32CurPos[1] += s32V_Value;
            if(m_s32CurPos[1] < 0)
            {
                m_s32CurPos[1] = 0;
            }
            else if(m_s32CurPos[1] > m_u32PtzMaxStep[1])
            {
                m_s32CurPos[1] = m_u32PtzMaxStep[1];
            }
        }while(s32VStep);
    }

    return true;
}

void PtzManage_Consumer::DelaySavePosCb()
{
    DEBUG("m_s32DelaySavePos[0] = %d, m_s32DelaySavePos[1] = %d", m_s32DelaySavePos[0], m_s32DelaySavePos[1]);

	IpcSysJsonPara::PTZConsumerParam_t stPtzParam, stPtzParamBp;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_CONSUMER, stPtzParam);
	rs_memcpy_s(&stPtzParamBp, sizeof(stPtzParam), &stPtzParam, sizeof(stPtzParam));

    
    stPtzParam.HorizontalPos = m_s32DelaySavePos[0];
    stPtzParam.VerticalPos = m_s32DelaySavePos[1];
    
	if (memcmp(&stPtzParam, &stPtzParamBp, sizeof(stPtzParamBp)))
	{
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_CONSUMER, stPtzParam, true);
		RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PTZ_CONSUMER, &stPtzParamBp, &stPtzParam);
	}
}

/*
 
 
      u32DelayTime -     ，  ：s
*/
void PtzManage_Consumer::DelaySavePos(unsigned int u32DelayTime)
{
    if(m_u32DelaySavePosTimerId > 0)
    {
        TimerPool::killTimer(m_u32DelaySavePosTimerId);
        m_u32DelaySavePosTimerId = 0;
    }

    
    rs_memcpy_s(m_s32DelaySavePos, sizeof(m_s32DelaySavePos), m_s32CurPos, sizeof(m_s32CurPos));

    if(u32DelayTime > 0)
    {
        m_u32DelaySavePosTimerId = TimerPool::startTimer(u32DelayTime * 1000, std::bind(&PtzManage_Consumer::DelaySavePosCb, this), TimerDriverType("37DelaySavePosCb"), 0);
    }
}

bool PtzManage_Consumer::GetPrivacyModeWorkStatus()
{
    if(pIpcJParmManage().getFuncSwitch()->SupportInprivateMode)
    {
        if(m_pstPrivacyModeHandle)
        {
            return m_pstPrivacyModeHandle->GetWorkStatus();
        }
        else
        {
            
            return (m_bInit ? false : true);
        }
    }

    return false;
}


void PtzManage_Consumer::HandlePrivacyMode()
{
	ReadOnlyparam_t stReadOnlyParam{};
    if((0 == pIpcJParmManage().getFuncSwitch()->SupportInprivateMode) || \
        (m_strProductCode != "RPW1B"))
    {
        CDEBUG(DBG_COLOR_RED, "Device not support");
        return;
    }

    if(m_pstPrivacyModeHandle == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "m_pstPrivacyModeHandle is null");
        return;
    }

    
    do
    {
        if(m_pstAutoCalibration && m_pstAutoCalibration->GetWorkStatus())
        {
            m_pstAutoCalibration->Stop();
        }

        if(m_pstPanoramaHandle && m_pstPanoramaHandle->GetWorkStatus())
        {
            m_pstPanoramaHandle->End();
        }

        if(m_pstContinuedTurn && m_pstContinuedTurn->GetWorkStatus())
        {
            m_pstContinuedTurn->Stop();
        }

        if(m_pstKeepWatch && m_pstKeepWatch->GetWorkStatus())
        {
            m_pstKeepWatch->Stop();
        }

        if(m_pstHumanTracking)
        {
            m_pstHumanTracking->ConfigRights(false);
        }
    }while(0);

	const IpcSysJsonPara::OSDParam_t(*pstOsdParam)[MAX_OSD_NUM] = NULL;
	GetStructPtrArrayM(pstOsdParam, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
	for (int ch = 0; ch < MAX_CHN_NUM; ch++)
	{
	    if(pstOsdParam[ch][OSD_CHN_PRIVACY_PIC].OSDSwitch)
	    {
	        if(m_pstPrivacyModeHandle->GetWorkStatus())
	        {
	            CDEBUG(DBG_COLOR_RED, "Privacy mode is working");
	            return;
	        }

	        m_pstPrivacyModeHandle->Open();
	    }
	    else
	    {
	        if(m_pstPrivacyModeHandle->GetWorkStatus())
	        {
	            m_pstPrivacyModeHandle->Close();
	        }

	        
	        if(m_pstHumanTracking)
	        {
	            m_pstHumanTracking->ConfigRights(true);
	        }
	    }
	    DEBUG("Handle ok, privacy_mode = %d", pstOsdParam[ch][OSD_CHN_PRIVACY_PIC].OSDSwitch);
	}

}

/*
 
 
      u32TimeOut -     ，  ：s
      u32Position -     Ptz      ，0-100
      vImageData -         
 
*/
int PtzManage_Consumer::PanoramaHandle(PanoramaControlCmd_E eCmd, unsigned int u32Timeout, unsigned int u32Position, std::vector<char> &vImageData)
{
    if(m_pstPanoramaHandle == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "m_pstPanoramaHandle is null");
        return -1;
    }
    
    
    do
    {
        if(m_pstPrivacyModeHandle && m_pstPrivacyModeHandle->GetWorkStatus())
        {
            CDEBUG(DBG_COLOR_RED, "Privacy mode is working");
            return -2;
        }

        if(m_pstAutoCalibration && m_pstAutoCalibration->GetWorkStatus())
        {
            m_pstAutoCalibration->Stop();
        }
        
        if(m_pstContinuedTurn && m_pstContinuedTurn->GetWorkStatus())
        {
            m_pstContinuedTurn->Stop();
        }

        if(m_pstKeepWatch && m_pstKeepWatch->GetWorkStatus())
        {
            m_pstKeepWatch->Stop();
        }
    
        if(m_pstHumanTracking)
        {
            m_pstHumanTracking->ConfigRights(false);
        }
    }while(0);

    DEBUG("Handle ok, eCmd = %d, u32Timeout = %d, u32Position = %d", eCmd, u32Timeout, u32Position);
    
    switch(eCmd)
    {
        case PANORAMA_CONTROL_START:
        {
            if(m_pstPanoramaHandle->GetWorkStatus())
            {
                CDEBUG(DBG_COLOR_RED, "Panorama is working");
                return -2;
            }

            m_pstPanoramaHandle->Start(u32Timeout);
        }
            break;
        case PANORAMA_CONTROL_PROCESS:
        {
            if(false == m_pstPanoramaHandle->GetWorkStatus())
            {
                CDEBUG(DBG_COLOR_RED, "Please start first");
                return -1;
            }
            else if((u32Position == 0xffffffff) || (u32Timeout == 0xffffffff))
            {
                CDEBUG(DBG_COLOR_RED, "Param error");
                return -1;
            }

            m_pstPanoramaHandle->GetImageData(u32Timeout, u32Position, vImageData);
        }
            break;
        case PANORAMA_CONTROL_END:
        {
            if(false == m_pstPanoramaHandle->GetWorkStatus())
            {
                CDEBUG(DBG_COLOR_RED, "Panorama is not working");
                return -1;
            }

            m_pstPanoramaHandle->End();

            
            if(m_pstHumanTracking)
            {
                m_pstHumanTracking->ConfigRights(true);
            }
        }
            break;
        case PANORAMA_RAPID_POSITIONING:
        {
            if(m_pstPanoramaHandle->GetWorkStatus())
            {
                CDEBUG(DBG_COLOR_RED, "Panorama is working");
                return -2;
            }
            
            if(m_u32DelaySavePosTimerId > 0)
            {
                TimerPool::killTimer(m_u32DelaySavePosTimerId);
                m_u32DelaySavePosTimerId = 0;
            }
            
            m_pstPanoramaHandle->RapidPositioning(u32Position);

            
            if(m_pstHumanTracking)
            {
                m_pstHumanTracking->ConfigRights(true);
            }
        }
            break;
        default:
            break;
    }
    
    return 0;
}

/*
 
 
*/
int PtzManage_Consumer::AutoCalibrationHandle()
{
    if(m_pstAutoCalibration == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "m_pstAutoCalibration is null");
        return -1;
    }

    
    do
    {
        if(m_pstPrivacyModeHandle && m_pstPrivacyModeHandle->GetWorkStatus())
        {
            CDEBUG(DBG_COLOR_RED, "Privacy mode is working");
            return -2;
        }

        if(m_pstPanoramaHandle && m_pstPanoramaHandle->GetWorkStatus())
        {
            CDEBUG(DBG_COLOR_RED, "Panorama is working");
            return -2;
        }

        if(m_pstAutoCalibration && m_pstAutoCalibration->GetWorkStatus())
        {
            CDEBUG(DBG_COLOR_RED, "Auto calibration is working");
            return -2;
        }
        
        if(m_pstContinuedTurn && m_pstContinuedTurn->GetWorkStatus())
        {
            m_pstContinuedTurn->Stop();
        }

        if(m_pstKeepWatch && m_pstKeepWatch->GetWorkStatus())
        {
            m_pstKeepWatch->Stop();
        }
    
        if(m_pstHumanTracking)
        {
            m_pstHumanTracking->ConfigRights(false);
        }
    }while(0);

    m_pstAutoCalibration->Start();

    DEBUG("ok");
    return 0;
}

/*
 
 
      s32Vertical -           ，               ，               
 
*/
int PtzManage_Consumer::ControlStepTurn(const int s32Horizontal, const int s32Vertical)
{
    
    do
    {
        if(m_pstPrivacyModeHandle && m_pstPrivacyModeHandle->GetWorkStatus())
        {
            CDEBUG(DBG_COLOR_RED, "Privacy mode is working");
            return -2;
        }
        
        if(m_pstPanoramaHandle && m_pstPanoramaHandle->GetWorkStatus())
        {
            CDEBUG(DBG_COLOR_RED, "Panorama is working");
            return -2;
        }
        
        if(m_pstAutoCalibration && m_pstAutoCalibration->GetWorkStatus())
        {
            CDEBUG(DBG_COLOR_RED, "Auto calibration is working");
            return -2;
        }

        if(m_pstKeepWatch && m_pstKeepWatch->GetWorkStatus())
        {
            m_pstKeepWatch->Stop();
        }

        if(m_pstHumanTracking)
        {
            m_pstHumanTracking->ConfigRights(false);
        }

        
        if(m_pstContinuedTurn && m_pstContinuedTurn->GetWorkStatus())
        {
            return 0;
        }
    }while(0);

    int s32HStep = s32Horizontal, s32VStep = s32Vertical;
	const IpcSysJsonPara::CameraParam_t *pstCamParam = NULL;
	GetStructPtrM(pstCamParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
	
    if(((pstCamParam->Rotate == 0) && (pstCamParam->Mirror == 1)) || \
        ((pstCamParam->Rotate == 2) && (pstCamParam->Mirror == 0)))
    {
        s32HStep = -s32HStep;
    }

    if(m_strProductCode == "RPW1B")
    {
        if(((pstCamParam->Rotate == 0) && (pstCamParam->Flip == 1)) || \
            ((pstCamParam->Rotate == 2) && (pstCamParam->Flip == 0)))
        {
            s32VStep = -s32VStep;
        }
    }

    
    if(((s32HStep == 0) && (s32VStep == 0)) || \
       ((s32HStep > 0) && (m_s32CurPos[0] + s32HStep > m_u32PtzMaxCtrlStep[0])) || \
       ((s32HStep < 0) && (m_s32CurPos[0] + s32HStep < 0)) || \
       ((s32VStep > 0) && (m_s32CurPos[1] + s32VStep > m_u32PtzMaxCtrlStep[1])) || \
       ((s32VStep < 0) && (m_s32CurPos[1] + s32VStep < 0)))
    {
        if(m_pstHumanTracking)
        {
            m_pstHumanTracking->ConfigRights(true);
        }
        
        return 0;
    }

    if(m_u32DelaySavePosTimerId > 0)
    {
        TimerPool::killTimer(m_u32DelaySavePosTimerId);
        m_u32DelaySavePosTimerId = 0;
    }

	ConfigIgnoreMdAlarm(true);

    
    if((PtzManage_Consumer::Instance()->m_strProductCode == "RPW1B") && \
        pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        const IpcSysJsonPara::VolumeParam_t* pstVolume = NULL;
        GetStructPtrM(pstVolume, IpcSysJsonPara::VolumeParam_t, IpcSysJsonPara::TYPE_RECORD_VOLUME);
        
        SdkCp::AudioInParam_S stParam{};

        stParam.bMicIn = pstVolume->AudioIn ? 0 : 1;
        if (pstVolume->Audiotype == AT_G711A)
            stParam.eEncodeType = SdkCp::G711A_E;
        else if (pstVolume->Audiotype == AT_G711U)
            stParam.eEncodeType = SdkCp::G711U_E;
        else if (pstVolume->Audiotype == AT_ADPCM)
            stParam.eEncodeType = SdkCp::PCM_E;
        else
            CDEBUG(DBG_COLOR_RED, "Not match Audiotype = %d", pstVolume->Audiotype);

        SdkCp::SetParam(s32Chn, SdkCp::AUDIO_IN_PARAM_E, &stParam, true);
    }
    
    if(false == MovePos(s32HStep, s32VStep))
    {
        CDEBUG(DBG_COLOR_RED, "SpecifiedTurn failed");
        return -1;
    }

    if(ipccommon::devhal::ptzDev::stop() != 0)
    {
        CDEBUG(DBG_COLOR_RED, "stop failed");
    }
	ConfigIgnoreMdAlarm(false);

    
    if((PtzManage_Consumer::Instance()->m_strProductCode == "RPW1B") && \
        pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        TimerPool::singleShot(100, std::bind(&MainThread::VoiceVolControl, MainThread::Instance()), TimerDriverType("38VoiceVolControl"));
    }

    DelaySavePos();

    
    if(m_pstHumanTracking)
    {
        m_pstHumanTracking->ConfigRights(true);
    }
    return 0;
}

/*
 
 
      u32Timeout -   0              ，            ，  ：ms
 
*/
int PtzManage_Consumer::ControlContinueTurn(const unsigned int u32TurnDir, const unsigned int u32Timeout)
{
    if(m_pstContinuedTurn == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "m_pstContinuedTurn is null");
        return -1;
    }

    
    do
    {
        if(m_pstPrivacyModeHandle && m_pstPrivacyModeHandle->GetWorkStatus())
        {
            CDEBUG(DBG_COLOR_RED, "Privacy mode is working");
            return -2;
        }
        
        if(m_pstPanoramaHandle && m_pstPanoramaHandle->GetWorkStatus())
        {
            CDEBUG(DBG_COLOR_RED, "Panorama is working");
            return -2;
        }

        if(m_pstAutoCalibration && m_pstAutoCalibration->GetWorkStatus())
        {
            CDEBUG(DBG_COLOR_RED, "Auto calibration is working");
            return -2;
        }

        if(m_pstKeepWatch && m_pstKeepWatch->GetWorkStatus())
        {
            m_pstKeepWatch->Stop();
        }

        if(m_pstHumanTracking)
        {
            m_pstHumanTracking->ConfigRights(false);
        }
    }while(0);


    if(u32TurnDir == 0)     
    {
        if(false == m_pstContinuedTurn->GetWorkStatus())
        {
            CDEBUG(DBG_COLOR_RED, "Continue turn is not working");
            return -1;
        }

        m_pstContinuedTurn->Stop();
		
		ConfigIgnoreMdAlarm(true);

        
        if(m_pstHumanTracking)
        {
            m_pstHumanTracking->ConfigRights(true);
        }
    }
    else
    {
        ContinuedTurn_S::ContinuedTurnStatus_E eTurnDir;
        switch(u32TurnDir)
        {
            case 1:     eTurnDir = ContinuedTurn_S::CONTINUED_TURN_UP;          break;
            case 2:     eTurnDir = ContinuedTurn_S::CONTINUED_TURN_DOWN;        break;
            case 3:     eTurnDir = ContinuedTurn_S::CONTINUED_TURN_LEFT;        break;
            case 4:     eTurnDir = ContinuedTurn_S::CONTINUED_TURN_RIGHT;       break;
            default:
            {
                CDEBUG(DBG_COLOR_RED, "u32TurnDir = %d not match", u32TurnDir);
                return -1;
            }
        }

        if(false == m_pstContinuedTurn->GetWorkStatus())
        {
            if((PtzManage_Consumer::Instance()->m_strProductCode == "RPW1B") && \
                pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
            {
                m_pstContinuedTurn->Start(u32Timeout, true, true, true);
            }
            else
            {
                m_pstContinuedTurn->Start(u32Timeout, false, true, true);
            }
        }
                
        m_pstContinuedTurn->SetStatus(eTurnDir);
    }
	ConfigIgnoreMdAlarm(false);

    return 0;
}

/**
  */
int PtzManage_Consumer::KeepWatchControl(const int s32Command, const int s32Index)
{
    
    do
    {
        if(m_pstPrivacyModeHandle && m_pstPrivacyModeHandle->GetWorkStatus())
        {
            CDEBUG(DBG_COLOR_RED, "Privacy mode is working");
            return -2;
        }
        
        if(m_pstPanoramaHandle && m_pstPanoramaHandle->GetWorkStatus())
        {
            CDEBUG(DBG_COLOR_RED, "Panorama is working");
            return -2;
        }
        
        if(m_pstAutoCalibration && m_pstAutoCalibration->GetWorkStatus())
        {
            CDEBUG(DBG_COLOR_RED, "Auto calibration is working");
            return -2;
        }

        if(m_pstContinuedTurn && m_pstContinuedTurn->GetWorkStatus())
        {
            CDEBUG(DBG_COLOR_RED, "Continued turn is working");
            return -2;
        }

        
        if(m_pstKeepWatch && m_pstKeepWatch->GetWorkStatus())
        {
            CDEBUG(DBG_COLOR_RED, "KeepWatch is working");
            return -2;
        }

        if(m_pstHumanTracking)
        {
            m_pstHumanTracking->ConfigRights(false);
        }
    }while(0);

    if(m_u32DelaySavePosTimerId > 0)
    {
        TimerPool::killTimer(m_u32DelaySavePosTimerId);
        m_u32DelaySavePosTimerId = 0;
    }

    DEBUG("s32Command = %d, s32Index = %d", s32Command, s32Index);
    
    if(s32Command == 0)
    {
		IpcSysJsonPara::PTZConsumerParam_t stPtzParam, stPtzParamBp;
		GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_CONSUMER, stPtzParam);
		rs_memcpy_s(&stPtzParamBp, sizeof(stPtzParam), &stPtzParam, sizeof(stPtzParam));


        stPtzParam.KeepWatchInfo[s32Index].enable = 1;
		stPtzParam.KeepWatchInfo[s32Index].horizontal_pos = m_s32CurPos[0];
        stPtzParam.KeepWatchInfo[s32Index].vertical_pos = m_s32CurPos[1];

        DEBUG("horizontal_pos = %d, vertical_pos = %d", \
                stPtzParam.KeepWatchInfo[s32Index].horizontal_pos, stPtzParam.KeepWatchInfo[s32Index].vertical_pos);

		if (memcmp(&stPtzParam, &stPtzParamBp, sizeof(stPtzParamBp)))
		{
			SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_CONSUMER, stPtzParam, true);
			RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_PTZ_CONSUMER, &stPtzParamBp, &stPtzParam);
		
		}


        if(m_pstHumanTracking)
        {
            m_pstHumanTracking->ConfigRights(true);
        }    
		
	}
    else if(s32Command == 1)
    {
        if(m_pstKeepWatch == NULL)
        {
            CDEBUG(DBG_COLOR_RED, "m_pstKeepWatch is null");
            return -1;
        }

		const IpcSysJsonPara::PTZConsumerParam_t *pstPtzParam = NULL;
		GetStructPtrM(pstPtzParam, IpcSysJsonPara::PTZConsumerParam_t, IpcSysJsonPara::TYPE_PTZ_CONSUMER);
        if(pstPtzParam->KeepWatchInfo[s32Index].enable == 0)
        {
            CDEBUG(DBG_COLOR_RED, "s32Index = %d is not enable", s32Index);
            return -1;
        }

        m_pstKeepWatch->Start(s32Index);
    }

    return 0;
}

void PtzManage_Consumer::HumanTracking(const std::map<unsigned long long, ObjInfo_S> mapObjInfo)
{
    
    if(m_pstHumanTracking && m_pstHumanTracking->GetRights())
    {
        m_pstHumanTracking->UpdateHumanObjInfo(mapObjInfo);
    }
}

void PtzManage_Consumer::StopHumanTracking()
{
    if(m_pstHumanTracking)
    {
        m_pstHumanTracking->Stop(true);
    }
}
#endif

