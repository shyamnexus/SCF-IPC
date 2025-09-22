#include "json_stream_param.h"
#include "json_param_manage.h"
#ifdef _SUPPORT_INT_V3_
#include "intelligent.h"
#endif
#include "sensormanage.h"
#include "mediamanage.h"

namespace IpcSysJsonPara
{
	/****************************StreamParam_Base start**************************/
	bool StreamParam_Base::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
	
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn < MAX_CHN_NUM)
				{			
					Getdata4json_int("VideoType", tMainVal, _streamMainPm[itmpChn].VideoType);
					Getdata4json_int("BitrateType", tMainVal, _streamMainPm[itmpChn].BitrateType);
					Getdata4json_int("BitrateMode", tMainVal, _streamMainPm[itmpChn].BitrateMode);
					Getdata4json_int("Fps", tMainVal, _streamMainPm[itmpChn].Fps);
					Getdata4json_int("CustomBitrate", tMainVal, _streamMainPm[itmpChn].CustomBitrate);
					Getdata4json_int("Bitrate", tMainVal, _streamMainPm[itmpChn].Bitrate);
					Getdata4json_int("Resolution", tMainVal, _streamMainPm[itmpChn].Resolution);
					Getdata4json_int("VideoQuality", tMainVal, _streamMainPm[itmpChn].VideoQuality);
					Getdata4json_int("IFrameInterval", tMainVal, _streamMainPm[itmpChn].IFrameInterval);
					Getdata4json_int("AudioSwitch", tMainVal, _streamMainPm[itmpChn].AudioSwitch);
					Getdata4json_int("Audiotype", tMainVal, _streamMainPm[itmpChn].Audiotype);
					Getdata4json_int("AudioBitRate", tMainVal, _streamMainPm[itmpChn].AudioBitRate);
					Getdata4json_int("ProfileLevel", tMainVal, _streamMainPm[itmpChn].ProfileLevel);
					Getdata4json_int("govLenght", tMainVal, _streamMainPm[itmpChn].govLenght);
					Getdata4json_int("UseVideoTypePlus", tMainVal, _streamMainPm[itmpChn].UseVideoTypePlus);
					Getdata4json_int("ETRSwitch", tMainVal, _streamMainPm[itmpChn].ETRSwitch);
                    Getdata4json_roiPm("RoiParam", jsonDoc, tMainVal, _streamMainPm[itmpChn].RoiParam,
						sizeof(_streamMainPm[itmpChn].RoiParam)/sizeof(_streamMainPm[itmpChn].RoiParam[0]));
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;

	}
	bool StreamParam_Base::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		int itmpChn = 0;
		for(; itmpChn < MAX_CHN_NUM; itmpChn++)
		{
			hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("VideoType", _streamMainPm[itmpChn].VideoType, jsonDoc.GetAllocator());
			tobjVal.AddMember("BitrateType", _streamMainPm[itmpChn].BitrateType, jsonDoc.GetAllocator());
			tobjVal.AddMember("BitrateMode", _streamMainPm[itmpChn].BitrateMode, jsonDoc.GetAllocator());
			tobjVal.AddMember("Fps", _streamMainPm[itmpChn].Fps, jsonDoc.GetAllocator());
			tobjVal.AddMember("CustomBitrate", _streamMainPm[itmpChn].CustomBitrate, jsonDoc.GetAllocator());
			tobjVal.AddMember("Bitrate", _streamMainPm[itmpChn].Bitrate, jsonDoc.GetAllocator());
			tobjVal.AddMember("Resolution", _streamMainPm[itmpChn].Resolution, jsonDoc.GetAllocator());
			tobjVal.AddMember("VideoQuality", _streamMainPm[itmpChn].VideoQuality, jsonDoc.GetAllocator());
			tobjVal.AddMember("IFrameInterval", _streamMainPm[itmpChn].IFrameInterval, jsonDoc.GetAllocator());
			tobjVal.AddMember("AudioSwitch", _streamMainPm[itmpChn].AudioSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("Audiotype", _streamMainPm[itmpChn].Audiotype, jsonDoc.GetAllocator());
			tobjVal.AddMember("AudioBitRate", _streamMainPm[itmpChn].AudioBitRate, jsonDoc.GetAllocator());
			tobjVal.AddMember("ProfileLevel", _streamMainPm[itmpChn].ProfileLevel, jsonDoc.GetAllocator());
			tobjVal.AddMember("govLenght", _streamMainPm[itmpChn].govLenght, jsonDoc.GetAllocator());
			tobjVal.AddMember("UseVideoTypePlus", _streamMainPm[itmpChn].UseVideoTypePlus, jsonDoc.GetAllocator());
			tobjVal.AddMember("ETRSwitch", _streamMainPm[itmpChn].ETRSwitch, jsonDoc.GetAllocator());
            Add2roiPmMember("RoiParam", jsonDoc, tobjVal, _streamMainPm[itmpChn].RoiParam,
				sizeof(_streamMainPm[itmpChn].RoiParam)/sizeof(_streamMainPm[itmpChn].RoiParam[0]));
			
			jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		}	

		return true;
	}
	
	//bool StreamParam_Base::SetDefaultParam()
	//{
	//	return true;
	//}
	
	void StreamParam_Base::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_streamMainPm), _streamMainPm, sizeof(_streamMainPm));
	}
	void StreamParam_Base::SetParamStructData(void *param, unsigned char bit)
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
			for(int i = 0; i < MAX_CHN_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_streamMainPm[i], sizeof(_streamMainPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_streamMainPm, sizeof(_streamMainPm), param, sizeof(_streamMainPm));
		}
	}
	void *StreamParam_Base::GetParamStructPtr()
	{
		return (void *)_streamMainPm;
	}

	bool StreamParam_Base::GetParamDataIsArray()	{return true;}
	void* StreamParam_Base::NewParamStructPtr()
	{
		unsigned int tsz = 0;

		MainStreamParam_t *pm = new MainStreamParam_t[MAX_CHN_NUM];
		tsz = sizeof(MainStreamParam_t)*MAX_CHN_NUM;
		rs_memcpy_s(pm, tsz, _streamMainPm, tsz);

		return (void *)pm;
	}
	
/****************************StreamParam_Base end**************************/

/****************************MainStreamParam_Data start**************************/

	#ifdef _SUPPORT_CUSTOM_CONFIG_
	bool MainStreamParam_Data::SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn)
	{
		const IpcSysJsonPara::CameraParam_t* pstCamera = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const FuncSwitch_t* pstFuncSwitch = IpcJParmManage::Instance().getFuncSwitch();
		for(RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(!CHK_BIT_BYTE(&chn, i))
			{
				continue;
			}

			if(CustomConfig::Instance()->chkCustomparamMap(MainStreamParam_t_VideoType_E))
				_streamMainPm[i].VideoType = pstCustomDefparam->MainStreamParam_t_VideoType;
			if(CustomConfig::Instance()->chkCustomparamMap(MainStreamParam_t_BitrateType_E))
				_streamMainPm[i].BitrateType = pstCustomDefparam->MainStreamParam_t_BitrateType;
			if(CustomConfig::Instance()->chkCustomparamMap(MainStreamParam_t_ProfileLevel_E))
				_streamMainPm[i].ProfileLevel = pstCustomDefparam->MainStreamParam_t_ProfileLevel;
			if(CustomConfig::Instance()->chkCustomparamMap(MainStreamParam_t_BitrateMode_E))	
				_streamMainPm[i].BitrateMode = pstCustomDefparam->MainStreamParam_t_BitrateMode;
			if(CustomConfig::Instance()->chkCustomparamMap(MainStreamParam_t_VideoQuality_E))
				_streamMainPm[i].VideoQuality = pstCustomDefparam->MainStreamParam_t_VideoQuality;
			if(CustomConfig::Instance()->chkCustomparamMap(MainStreamParam_t_AudioSwitch_E))
				_streamMainPm[i].AudioSwitch = pstCustomDefparam->MainStreamParam_t_AudioSwitch;
		#ifndef _SUPPORT_URMET_BITRATE_
			if(CustomConfig::Instance()->chkCustomparamMap(MainStreamParam_t_Bitrate_E))
				_streamMainPm[i].Bitrate        = pstCustomDefparam->MainStreamParam_t_Bitrate;
			if(CustomConfig::Instance()->chkCustomparamMap(MainStreamParam_t_CustomBitrate_E))
				_streamMainPm[i].CustomBitrate  = pstCustomDefparam->MainStreamParam_t_CustomBitrate;
			if(CustomConfig::Instance()->chkCustomparamMap(MainStreamParam_t_Resolution_E))
			{
				if(pstCustomDefparam->MainStreamParam_t_Resolution < RES_MAX)
				{
					_streamMainPm[i].Resolution = pstCustomDefparam->MainStreamParam_t_Resolution;
				}
			}
			if(CustomConfig::Instance()->chkCustomparamMap(MainStreamParam_t_Fps_E))
            {
                unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(i, (tvsystem_t)pstCamera[i].FlickerCtrl,
                                                                             (Resolution_E)_streamMainPm[i].Resolution);
                _streamMainPm[i].Fps = pstCustomDefparam->MainStreamParam_t_Fps ? pstCustomDefparam->MainStreamParam_t_Fps : u8MaxFps;
            }
        #else
		#if defined(SUPPORT_VE_VIRTUAL_I)
			_streamMainPm[i].UseVideoTypePlus = 1;
		#endif
			if(pstFuncSwitch->IPC4KEnable == RS_TRUE)
			{
				_streamMainPm[i].Bitrate        = MAIN_BITRATE_8192k;
				_streamMainPm[i].CustomBitrate  = 8192;
				_streamMainPm[i].Resolution = RES_4K;
				_streamMainPm[i].Fps = 25;
			}
			else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OS05A20)
			{
				_streamMainPm[i].Bitrate        = MAIN_BITRATE_5120k;
				_streamMainPm[i].CustomBitrate  = 5120;
				_streamMainPm[i].Resolution = RES_4M;
				_streamMainPm[i].Fps = 25;
			}
			else
			{
				if(CustomConfig::Instance()->chkCustomparamMap(MainStreamParam_t_Bitrate_E))
					_streamMainPm[i].Bitrate        = pstCustomDefparam->MainStreamParam_t_Bitrate;
				if(CustomConfig::Instance()->chkCustomparamMap(MainStreamParam_t_CustomBitrate_E))
					_streamMainPm[i].CustomBitrate  = pstCustomDefparam->MainStreamParam_t_CustomBitrate;
				if(CustomConfig::Instance()->chkCustomparamMap(MainStreamParam_t_Resolution_E))
				{
					if(pstCustomDefparam->MainStreamParam_t_Resolution < RES_MAX)
					{
						_streamMainPm[i].Resolution = pstCustomDefparam->MainStreamParam_t_Resolution;
					}
				}
				if(CustomConfig::Instance()->chkCustomparamMap(MainStreamParam_t_Fps_E))
                {
                    unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(i, (tvsystem_t)pstCamera[i].FlickerCtrl,
                                                                                 (Resolution_E)_streamMainPm[i].Resolution);
                    _streamMainPm[i].Fps = pstCustomDefparam->MainStreamParam_t_Fps ? pstCustomDefparam->MainStreamParam_t_Fps : u8MaxFps;
                }
            }
		#endif
			if(CustomConfig::Instance()->chkCustomparamMap(Func_Shield_H265_E) && CustomConfig::Instance()->chkCustomparamMap(MainStreamParam_t_VideoType_E))
			{
				if(pstCustomDefparam->Func_Shield_H265 == 1 && pstCustomDefparam->MainStreamParam_t_VideoType == VT_H265)
				{
					_streamMainPm[i].VideoType = VT_H264;
				}
			}
			if(CustomConfig::Instance()->chkCustomparamMap(MainStreamParam_t_IFrameInterval_E))
			{
				if(pstCustomDefparam->MainStreamParam_t_IFrameInterval == 0)
				{
					_streamMainPm[i].IFrameInterval 	= _streamMainPm[i].Fps * 2;
				}
				else
				{
					_streamMainPm[i].IFrameInterval 	= pstCustomDefparam->MainStreamParam_t_IFrameInterval;
				}
			}
		}
		
		return true;
	}
	bool MainStreamParam_Data::ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam)
	{
		RS_S8 s8RetValue = 0;
		const IpcSysJsonPara::CameraParam_t* pstCamera = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		RS_S32 s32Format = (pstCamera[0].FlickerCtrl == 1) ? 1 : 0;

		for(RS_S32 chn = 0; chn < MAX_CHN_NUM; chn++)
		{
            unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(chn, (tvsystem_t)s32Format,
                                                                         (Resolution_E)_streamMainPm[chn].Resolution);
            if (_streamMainPm[chn].Fps > u8MaxFps || _streamMainPm[chn].Fps == 0)
			{
				_streamMainPm[chn].Fps = pstCustomDefparam->MainStreamParam_t_Fps;
				s8RetValue += -1;
			}

			if(_streamMainPm[chn].VideoType >= VT_MAX)
			{
				_streamMainPm[chn].VideoType = pstCustomDefparam->MainStreamParam_t_VideoType;
				if(pstCustomDefparam->Func_Shield_H265 == 1 && pstCustomDefparam->MainStreamParam_t_VideoType == VT_H265)
				{
					_streamMainPm[chn].VideoType = VT_H264;
				}
				s8RetValue += -1;
			}
			if(_streamMainPm[chn].BitrateType >= INVAILD_BIRATE)
			{
				_streamMainPm[chn].BitrateType = pstCustomDefparam->MainStreamParam_t_BitrateType;
				s8RetValue += -1;
			}
			if(_streamMainPm[chn].Bitrate >= MAIN_BITRATE_MAX)
			{
				_streamMainPm[chn].Bitrate = pstCustomDefparam->MainStreamParam_t_Bitrate;
				s8RetValue += -1;
			}
			if(_streamMainPm[chn].BitrateMode >= 2)
			{
				_streamMainPm[chn].Bitrate = pstCustomDefparam->MainStreamParam_t_BitrateMode;
				s8RetValue += -1;
			}
			#if defined (_SDK_SC339G_128M_)
			if(_streamMainPm[chn].CustomBitrate > 16384)
			{
				_streamMainPm[chn].CustomBitrate = pstCustomDefparam->MainStreamParam_t_CustomBitrate;
				s8RetValue += -1;
			}
			#else
			if(_streamMainPm[chn].CustomBitrate > 8192)
			{
				_streamMainPm[chn].CustomBitrate = pstCustomDefparam->MainStreamParam_t_CustomBitrate;
			}
			#endif
			if(_streamMainPm[chn].ProfileLevel > PL_HIGHPROFILE)
			{
				_streamMainPm[chn].ProfileLevel = pstCustomDefparam->MainStreamParam_t_ProfileLevel;
				s8RetValue += -1;
			}
			if(_streamMainPm[chn].IFrameInterval > _streamMainPm[chn].Fps * 4 || _streamMainPm[chn].IFrameInterval < 1)
			{
				_streamMainPm[chn].IFrameInterval = pstCustomDefparam->MainStreamParam_t_IFrameInterval;
				s8RetValue += -1;
			}
			if(_streamMainPm[chn].VideoQuality > 5)
			{
				_streamMainPm[chn].VideoQuality = pstCustomDefparam->MainStreamParam_t_VideoQuality;
				s8RetValue += -1;
			}
			if(_streamMainPm[chn].Resolution < RES_720P || _streamMainPm[chn].Resolution >= RES_MAX)
			{
				_streamMainPm[chn].Resolution = pstCustomDefparam->MainStreamParam_t_Resolution;
			}
			if(_streamMainPm[chn].AudioSwitch > 1)
			{
				_streamMainPm[chn].AudioSwitch = pstCustomDefparam->MainStreamParam_t_AudioSwitch;
			}
		}

		return s8RetValue < 0 ? false:true;
	}
	#endif

	bool MainStreamParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
		RS_S32 chn = 0;
		RS_S32 i = 0;
		RS_S32 res_flag = -1;
		RS_S32 Format = 0;
		const IpcSysJsonPara::CameraParam_t* pCamera = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

		for(chn = 0; chn < MAX_CHN_NUM; chn++)
		{
            if (pCamera[chn].FlickerCtrl == 1)
                {
                    Format = 1;
                }
                else
                {
                    Format = 0;
                }

			if(_streamMainPm[chn].VideoType >= VT_MAX)
			{
				_streamMainPm[chn].VideoType = VT_H264;
				s8RetValue += -1;
			}
			res_flag = -1;
			for (const auto &pair : SensorManage::Instance()->GetResList(chn, MENC_TYPE_BIGSTREAM))
            {
                if (_streamMainPm[chn].Resolution == pair)
				{
					res_flag = 0;
					break;
				}
            }
			if(res_flag < 0)
			{
				_streamMainPm[chn].Resolution = SensorManage::Instance()->GetMaxRes(chn, MENC_TYPE_BIGSTREAM);
				s8RetValue += -1;
			}
			if(_streamMainPm[chn].BitrateType >= INVAILD_BIRATE)
			{
				_streamMainPm[chn].BitrateType = CONST_BITRATE;
				s8RetValue += -1;
			}
			if(_streamMainPm[chn].BitrateMode > 1)
			{
				_streamMainPm[chn].BitrateMode = 0;
				s8RetValue += -1;
			}
            unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(chn, (tvsystem_t)Format,
                                                                         (Resolution_E)_streamMainPm[chn].Resolution);
            if (_streamMainPm[chn].Fps > u8MaxFps || _streamMainPm[chn].Fps == 0)
			{
				_streamMainPm[chn].Fps = u8MaxFps;
				s8RetValue += -1;
			}
			if(_streamMainPm[chn].govLenght > 30 || _streamMainPm[chn].govLenght < 1)
			{
				_streamMainPm[chn].govLenght  = 15;
				s8RetValue += -1;
			}
	#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC379G__) || defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_AX620__) || defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_NT9853X__)//wy
			if(_streamMainPm[chn].CustomBitrate > 16384 || _streamMainPm[chn].CustomBitrate == 0)//16M
			{
				_streamMainPm[chn].CustomBitrate = 4096;
				s8RetValue += -1;
			}
			
		#if defined(_SUPPORT_DSENSOR_)
				if(_streamMainPm[chn].CustomBitrate > 8192 || _streamMainPm[chn].CustomBitrate == 0)//16M
				{
					_streamMainPm[chn].CustomBitrate = 2048;
					s8RetValue += -1;
				}
		#endif
	#else
			if(_streamMainPm[chn].CustomBitrate > 8192 || _streamMainPm[chn].CustomBitrate == 0)//8M
			{
				_streamMainPm[chn].CustomBitrate = 4096;
				s8RetValue += -1;
			}
	#endif
			if(_streamMainPm[chn].Bitrate >= MAIN_BITRATE_MAX)
			{
				_streamMainPm[chn].Bitrate = MAIN_BITRATE_4096k;
				s8RetValue += -1;
			}
	#if 0
			if(_streamMainPm[chn].Resolution >= RES_MAX)
			{
				_streamMainPm[chn].Resolution = RES_1080P;
				s8RetValue += -1;
			}
	#endif
			if(_streamMainPm[chn].VideoQuality > 5)
			{
				_streamMainPm[chn].VideoQuality = 3;
				s8RetValue += -1;
			}
			if(_streamMainPm[chn].IFrameInterval > 4 * _streamMainPm[chn].Fps || _streamMainPm[chn].IFrameInterval == 0)
			{
				_streamMainPm[chn].IFrameInterval = DEFAULT_FRAME_NUM;
				s8RetValue += -1;
			}
			if(_streamMainPm[chn].AudioSwitch >= SWITCH_INVALID)
			{
				_streamMainPm[chn].AudioSwitch = SWITCH_ON;
				s8RetValue += -1;
			}
			if(_streamMainPm[chn].VideoType == VT_H265)
			{
				if(_streamMainPm[chn].ProfileLevel != PL_MAINPROFILE)
				{
					_streamMainPm[chn].ProfileLevel = PL_MAINPROFILE;
					s8RetValue += -1;
				}
			}
			else
			{
				if(_streamMainPm[chn].ProfileLevel > PL_HIGHPROFILE)
				{
					_streamMainPm[chn].ProfileLevel = PL_BASELINE;
					s8RetValue += -1;
				}
			}
			for(i = 0;i < 8;i++)
			{
				if(_streamMainPm[chn].RoiParam[i].RoiSwitch >= SWITCH_INVALID)
				{
					_streamMainPm[chn].RoiParam[i].RoiSwitch = SWITCH_OFF;
					s8RetValue += -1;
				}
				if(_streamMainPm[chn].RoiParam[i].RoiIndex != i)
				{
					_streamMainPm[chn].RoiParam[i].RoiIndex = i;
					s8RetValue += -1;
				}
				if(_streamMainPm[chn].RoiParam[i].IsAbsQp > 1)
				{
					_streamMainPm[chn].RoiParam[i].IsAbsQp = 0;
					s8RetValue += -1;
				}
				if(_streamMainPm[chn].RoiParam[i].ROILevel > 6 || _streamMainPm[chn].RoiParam[i].ROILevel == 0)
				{
					_streamMainPm[chn].RoiParam[i].ROILevel = 3;
					s8RetValue += -1;
				}
				if(_streamMainPm[chn].RoiParam[i].ROIBgFrameRate >= _streamMainPm[chn].Fps)
				{
					_streamMainPm[chn].RoiParam[i].ROIBgFrameRate = (_streamMainPm[chn].Fps == 1) ? _streamMainPm[chn].Fps : _streamMainPm[chn].Fps - 1;
					s8RetValue += -1;
				}
				if(_streamMainPm[chn].RoiParam[i].Rect.Width > 704)
				{
					_streamMainPm[chn].RoiParam[i].Rect.Width = 0;
					s8RetValue += -1;
				}
				if(_streamMainPm[chn].RoiParam[i].Rect.Height > 576)
				{
					_streamMainPm[chn].RoiParam[i].Rect.Height = 0;
					s8RetValue += -1;
				}
				if(_streamMainPm[chn].RoiParam[i].Rect.X > 704 - _streamMainPm[chn].RoiParam[i].Rect.Width)
				{
					_streamMainPm[chn].RoiParam[i].Rect.X = 0;
					s8RetValue += -1;
				}
				if(_streamMainPm[chn].RoiParam[i].Rect.Y > 576 - _streamMainPm[chn].RoiParam[i].Rect.Height)
				{
					_streamMainPm[chn].RoiParam[i].Rect.Y = 0;
					s8RetValue += -1;
				}
			}
		}

		return s8RetValue < 0 ? false:true;
	}

	bool MainStreamParam_Data::SetChannelDefaultParam(void* param, RS_U8 i)
	{
		MainStreamParam_t* temp_param = (MainStreamParam_t *)param;
		const IpcSysJsonPara::CameraParam_t* pstCamera = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

		rs_memset_s(&temp_param[i], sizeof(MainStreamParam_t), 0, sizeof(MainStreamParam_t));
		temp_param[i].BitrateType = CONST_BITRATE;
		temp_param[i].BitrateMode = 0;
		temp_param[i].VideoType = VT_H265;

	#if defined(_SUPPORT_DSENSOR_)//double sensor lwl
        std::vector<Resolution_E> vResList = SensorManage::Instance()->GetResList(i, MENC_TYPE_BIGSTREAM);
		temp_param[i].Resolution = vResList[2];
	#else
		temp_param[i].Resolution = SensorManage::Instance()->GetMaxRes(i, MENC_TYPE_BIGSTREAM);
	#endif

		if((IpcJParmManage::Instance().getFuncSwitch()->NTSCFormat == RS_TRUE) && (pstCamera[i].FlickerCtrl == 1))
		{
            unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(i, TS_NTSC, (Resolution_E)temp_param[i].Resolution);
#if defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC30KD_64M_) || defined(__PLATFORM_NT9852X__)
			temp_param[i].Fps = u8MaxFps > 30 ? 30 : u8MaxFps;
#else
            temp_param[i].Fps = u8MaxFps;
#endif
		}
		else
		{
            unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(i, TS_PAL, (Resolution_E)temp_param[i].Resolution);
#if defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC30KD_64M_) || defined(__PLATFORM_NT9852X__)
			temp_param[i].Fps = u8MaxFps > 25 ? 25 : u8MaxFps;
#else
            temp_param[i].Fps = u8MaxFps;
#endif
		}
	#if defined(__PLATFORM_NT9852X__) //chao guang jiao:98529
		if(IpcJParmManage::Instance().getFuncSwitch()->CGJFlag)
		{
			temp_param[i].Fps = 20;
		}
	#endif
		temp_param[i].VideoQuality = 5;
		temp_param[i].IFrameInterval = temp_param[i].Fps * 2;
		temp_param[i].Audiotype = AT_G711A;
		temp_param[i].AudioBitRate = AudioBR_64k;
		if (IpcJParmManage::Instance().getFuncSwitch()->FishEyeEnable ||
			IpcJParmManage::Instance().getFuncSwitch()->IPC4KEnable)
		{
			if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_IMX415)
			{
				if(IpcJParmManage::Instance().getFuncSwitch()->CGJFlag)
				{
					temp_param[i].Bitrate = MAIN_BITRATE_6144k;
					temp_param[i].CustomBitrate = 6144;
				}
				else
				{
					temp_param[i].Bitrate = MAIN_BITRATE_4096k;
					temp_param[i].CustomBitrate = 4096;
				}
			}
			else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_12M ||
                    ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SP8235)
			{
				temp_param[i].Bitrate = MAIN_BITRATE_3072k;
				temp_param[i].CustomBitrate = 3072;
			}
			else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC850SL)
			{
				temp_param[i].Bitrate = MAIN_BITRATE_4096k;
				temp_param[i].CustomBitrate = 4096;
			}
			else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC8238_4K)
			{
			#if defined(_SDK_SC338Q_64M_)
				temp_param[i].Bitrate = MAIN_BITRATE_3072k;
				temp_param[i].CustomBitrate = 3072;
			#elif defined(_SDK_NT98528_)
				temp_param[i].Bitrate = MAIN_BITRATE_4096k;
				temp_param[i].CustomBitrate = 4096;
			#endif
			}
			else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OS08C10)
			{
			#if defined(_SDK_SC338Q_64M_)
				temp_param[i].Bitrate = MAIN_BITRATE_3072k;
				temp_param[i].CustomBitrate = 3072;
			#else
				temp_param[i].Bitrate = MAIN_BITRATE_4096k;
				temp_param[i].CustomBitrate = 4096;
			#endif
			}
			else
			{
				temp_param[i].Bitrate = MAIN_BITRATE_6144k;
				temp_param[i].CustomBitrate = 6144;
			}
		}
		else
		{
#if defined(_SDK_SC335X_128M_) || defined(_SDK_SC335X_16M_) || defined(__PLATFORM_MTK_SSC327DE__)
			temp_param[i].Bitrate = MAIN_BITRATE_2048k;
			temp_param[i].CustomBitrate = 2048;
			
#elif defined(__PLATFORM_NT9856X__)
			temp_param[i].Bitrate = MAIN_BITRATE_2048k;
			temp_param[i].CustomBitrate = 2048;
			temp_param[i].Fps = 15;
			temp_param[i].IFrameInterval = 30;
#else
			if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC4210)
			{
				temp_param[i].Bitrate = MAIN_BITRATE_3072k;
				temp_param[i].CustomBitrate = 3072;
			}
			else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_9M)
			{
				temp_param[i].Bitrate = MAIN_BITRATE_5120k;
				temp_param[i].CustomBitrate = 5120;
			}
			else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OS08C10)
			{
			#if defined(_SDK_SC338Q_64M_)
				temp_param[i].Bitrate = MAIN_BITRATE_4096k;
				temp_param[i].CustomBitrate = 4096;
			#else
				temp_param[i].Bitrate = MAIN_BITRATE_3072k;
				temp_param[i].CustomBitrate = 3072;
			#endif
			}
			else if (ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_IMX307_2M ||
                    ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC200AI ||
					ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC2330 ||
                    ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC2315_2M)
			{
				temp_param[i].Bitrate = MAIN_BITRATE_2048k;
				temp_param[i].CustomBitrate = 2048;
			}
			else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC500AI)
			{
				temp_param[i].Bitrate = MAIN_BITRATE_3072k;
				temp_param[i].CustomBitrate = 3072;
			}
			else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OS05A20)
			{
#ifdef _SUPPORT_THERMAL_
				temp_param[i].Bitrate = MAIN_BITRATE_6144k;
				temp_param[i].CustomBitrate = 6144;
#else
				temp_param[i].Bitrate = MAIN_BITRATE_3072k;
				temp_param[i].CustomBitrate = 3072;
#endif
			}
#ifdef _SUPPORT_THERMAL_
			else if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_TINY) ||
                    (ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_RTD))
			{
				temp_param[i].Bitrate = MAIN_BITRATE_2048k;
				temp_param[i].CustomBitrate = 2048;
			}
#endif
			else
			{
				temp_param[i].Bitrate = MAIN_BITRATE_4096k;
				temp_param[i].CustomBitrate = 4096;
			}
#endif
		}

		if (IpcJParmManage::Instance().getFuncSwitch()->DualTalkEnable == RS_TRUE ||
			IpcJParmManage::Instance().getFuncSwitch()->AudioShowFlag == RS_TRUE ||
			ProductType::Instance()->GetFuncsFormProductType()->AudioShowFlag ==RS_TRUE)
		{
			temp_param[i].AudioSwitch = SWITCH_ON;
		}
		else
		{
			temp_param[i].AudioSwitch = SWITCH_OFF;
		}

		if (temp_param[i].VideoType == VT_H264)
		{
			temp_param[i].ProfileLevel = PL_BASELINE;
		}
		else
		{
			temp_param[i].ProfileLevel = PL_MAINPROFILE;
		}
		temp_param[i].UseVideoTypePlus = 0;
		temp_param[i].ETRSwitch = 0;

		return true;
	}
		
	bool MainStreamParam_Data::SetDefaultParam()
	{
		rs_memset_s(_streamMainPm, sizeof(_streamMainPm), 0, sizeof(_streamMainPm));
		
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			SetChannelDefaultParam(static_cast<void*>(_streamMainPm), i);
		}
		return true;
	}

	bool MainStreamParam_Data::SetDefaultParam(unsigned char chn)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(i != chn)
			{
				continue;
			}
			SetChannelDefaultParam(static_cast<void*>(_streamMainPm), i);
		}
		return true;
	}

	void MainStreamParam_Data::GetParamStructDefaultData(void *param)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			SetChannelDefaultParam(param, i);
		}
		return ;
	}
/****************************MainStreamParam_Data end**************************/
	
/****************************AlarmStreamParam_Data start**************************/
bool AlarmStreamParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
		RS_S32 chn = 0;
		RS_S32 i = 0;
		RS_S32 res_flag = -1;
		RS_S32 Format = 0;
		const IpcSysJsonPara::CameraParam_t* pCamera = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::MainStreamParam_t *pstMainStream = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);

		for(chn = 0; chn < MAX_CHN_NUM; chn++)
		{

            if (pCamera[chn].FlickerCtrl == 1)
                {
                    Format = 1;
                }
                else
                {
                    Format = 0;
                }

			if(_streamMainPm[chn].VideoType >= VT_MAX)
			{
				_streamMainPm[chn].VideoType = VT_H264;
				s8RetValue += -1;
			}
			res_flag = -1;
			for (const auto &pair : SensorManage::Instance()->GetResList(chn, MENC_TYPE_BIGSTREAM))
            {
                if (_streamMainPm[chn].Resolution == pair)
				{
					res_flag = 0;
					break;
				}
            }
			if(res_flag < 0)
			{
				_streamMainPm[chn].Resolution = SensorManage::Instance()->GetMaxRes(chn, MENC_TYPE_BIGSTREAM);
				s8RetValue += -1;
			}
			if(_streamMainPm[chn].BitrateType >= INVAILD_BIRATE)
			{
				_streamMainPm[chn].BitrateType = CONST_BITRATE;
				s8RetValue += -1;
			}
			if(_streamMainPm[chn].BitrateMode > 1)
			{
				_streamMainPm[chn].BitrateMode = 0;
				s8RetValue += -1;
			}
            unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(chn, (tvsystem_t)Format,
                                                                         (Resolution_E)_streamMainPm[chn].Resolution);
            if (_streamMainPm[chn].Fps > u8MaxFps || _streamMainPm[chn].Fps == 0)
			{
				_streamMainPm[chn].Fps = u8MaxFps;
				s8RetValue += -1;
			}
			if(_streamMainPm[chn].govLenght > 30 || _streamMainPm[chn].govLenght < 1)
			{
				_streamMainPm[chn].govLenght  = 15;
				s8RetValue += -1;
			}
	#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC379G__) || defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_AX620__) || defined(__PLATFORM_MTK_SSC369G__) //wy
			if(_streamMainPm[chn].CustomBitrate > 16384 || _streamMainPm[chn].CustomBitrate == 0)//16M
			{
				_streamMainPm[chn].CustomBitrate = 4096;
				s8RetValue += -1;
			}
			
		#if defined(_SUPPORT_DSENSOR_)
				if(_streamMainPm[chn].CustomBitrate > 8192 || _streamMainPm[chn].CustomBitrate == 0)//16M
				{
					_streamMainPm[chn].CustomBitrate = 2048;
					s8RetValue += -1;
				}
		#endif
	#else
			if(_streamMainPm[chn].CustomBitrate > 8192 || _streamMainPm[chn].CustomBitrate == 0)//8M
			{
				_streamMainPm[chn].CustomBitrate = 4096;
				s8RetValue += -1;
			}
	#endif
			if(_streamMainPm[chn].Bitrate >= MAIN_BITRATE_MAX)
			{
				_streamMainPm[chn].Bitrate = MAIN_BITRATE_4096k;
				s8RetValue += -1;
			}
	#if 0
			if(_streamMainPm[chn].Resolution >= RES_MAX)
			{
				_streamMainPm[chn].Resolution = RES_1080P;
				s8RetValue += -1;
			}
	#endif
			if(_streamMainPm[chn].VideoQuality > 5)
			{
				_streamMainPm[chn].VideoQuality = 3;
				s8RetValue += -1;
			}
			if(_streamMainPm[chn].IFrameInterval > 4 * pstMainStream[chn].Fps || _streamMainPm[chn].IFrameInterval == 0)
			{
				_streamMainPm[chn].IFrameInterval = DEFAULT_FRAME_NUM;
				s8RetValue += -1;
			}
			if(_streamMainPm[chn].AudioSwitch >= SWITCH_INVALID)
			{
				_streamMainPm[chn].AudioSwitch = SWITCH_ON;
				s8RetValue += -1;
			}
			if(_streamMainPm[chn].VideoType == VT_H265)
			{
				if(_streamMainPm[chn].ProfileLevel != PL_MAINPROFILE)
				{
					_streamMainPm[chn].ProfileLevel = PL_MAINPROFILE;
					s8RetValue += -1;
				}
			}
			else
			{
				if(_streamMainPm[chn].ProfileLevel > PL_HIGHPROFILE)
				{
					_streamMainPm[chn].ProfileLevel = PL_BASELINE;
					s8RetValue += -1;
				}
			}
			for(i = 0;i < 8;i++)
			{
				if(_streamMainPm[chn].RoiParam[i].RoiSwitch >= SWITCH_INVALID)
				{
					_streamMainPm[chn].RoiParam[i].RoiSwitch = SWITCH_OFF;
					s8RetValue += -1;
				}
				if(_streamMainPm[chn].RoiParam[i].RoiIndex != i)
				{
					_streamMainPm[chn].RoiParam[i].RoiIndex = i;
					s8RetValue += -1;
				}
				if(_streamMainPm[chn].RoiParam[i].IsAbsQp > 1)
				{
					_streamMainPm[chn].RoiParam[i].IsAbsQp = 0;
					s8RetValue += -1;
				}
				if(_streamMainPm[chn].RoiParam[i].ROILevel > 6 || _streamMainPm[chn].RoiParam[i].ROILevel == 0)
				{
					_streamMainPm[chn].RoiParam[i].ROILevel = 3;
					s8RetValue += -1;
				}
				if(_streamMainPm[chn].RoiParam[i].ROIBgFrameRate >= _streamMainPm[chn].Fps)
				{
					_streamMainPm[chn].RoiParam[i].ROIBgFrameRate = (_streamMainPm[chn].Fps == 1) ? _streamMainPm[chn].Fps : _streamMainPm[chn].Fps - 1;
					s8RetValue += -1;
				}
				if(_streamMainPm[chn].RoiParam[i].Rect.Width > 704)
				{
					_streamMainPm[chn].RoiParam[i].Rect.Width = 0;
					s8RetValue += -1;
				}
				if(_streamMainPm[chn].RoiParam[i].Rect.Height > 576)
				{
					_streamMainPm[chn].RoiParam[i].Rect.Height = 0;
					s8RetValue += -1;
				}
				if(_streamMainPm[chn].RoiParam[i].Rect.X > 704 - _streamMainPm[chn].RoiParam[i].Rect.Width)
				{
					_streamMainPm[chn].RoiParam[i].Rect.X = 0;
					s8RetValue += -1;
				}
				if(_streamMainPm[chn].RoiParam[i].Rect.Y > 576 - _streamMainPm[chn].RoiParam[i].Rect.Height)
				{
					_streamMainPm[chn].RoiParam[i].Rect.Y = 0;
					s8RetValue += -1;
				}
			}
		}

		return s8RetValue < 0 ? false:true;
	}

    bool AlarmStreamParam_Data::SetChannelDefaultParam(void* param, RS_U8 i)
	{
        MainStreamParam_t* temp_param = (MainStreamParam_t *)param;
        const IpcSysJsonPara::CameraParam_t* pstCamera = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

        rs_memset_s(&temp_param[i], sizeof(MainStreamParam_t), 0, sizeof(MainStreamParam_t));
        temp_param[i].BitrateType = CONST_BITRATE;
        temp_param[i].BitrateMode = 0;
        temp_param[i].VideoType = VT_H265;

#if defined(_SUPPORT_DSENSOR_)//double sensor lwl
        std::vector<Resolution_E> vResList = SensorManage::Instance()->GetResList(i, MENC_TYPE_BIGSTREAM);
        temp_param[i].Resolution = vResList[2];
#else
        temp_param[i].Resolution = SensorManage::Instance()->GetMaxRes(i, MENC_TYPE_BIGSTREAM);
#endif

        if((IpcJParmManage::Instance().getFuncSwitch()->NTSCFormat == RS_TRUE) && (pstCamera[i].FlickerCtrl == 1))
        {
            unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(i, TS_NTSC, (Resolution_E)temp_param[i].Resolution);
#if defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC30KD_64M_) || defined(__PLATFORM_NT9852X__)
            temp_param[i].Fps = u8MaxFps > 30 ? 30 : u8MaxFps;
#else
            temp_param[i].Fps = u8MaxFps;
#endif
        }
        else
        {
            unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(i, TS_PAL, (Resolution_E)temp_param[i].Resolution);
#if defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC30KD_64M_) || defined(__PLATFORM_NT9852X__)
            temp_param[i].Fps = u8MaxFps > 25 ? 25 : u8MaxFps;
#else
            temp_param[i].Fps = u8MaxFps;
#endif
        }
#if defined(__PLATFORM_NT9852X__) //chao guang jiao:98529
        if(IpcJParmManage::Instance().getFuncSwitch()->CGJFlag)
        {
            temp_param[i].Fps = 20;
        }
#endif
        temp_param[i].VideoQuality = 5;
        temp_param[i].IFrameInterval = temp_param[i].Fps * 2;
        temp_param[i].Audiotype = AT_G711A;
        temp_param[i].AudioBitRate = AudioBR_64k;
        if (IpcJParmManage::Instance().getFuncSwitch()->FishEyeEnable ||
            IpcJParmManage::Instance().getFuncSwitch()->IPC4KEnable)
        {
            if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_IMX415)
            {
                if(IpcJParmManage::Instance().getFuncSwitch()->CGJFlag)
                {
                    temp_param[i].Bitrate = MAIN_BITRATE_6144k;
                    temp_param[i].CustomBitrate = 6144;
                }
                else
                {
                    temp_param[i].Bitrate = MAIN_BITRATE_4096k;
                    temp_param[i].CustomBitrate = 4096;
                }
            }
            else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_12M ||
                    ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SP8235)
            {
                temp_param[i].Bitrate = MAIN_BITRATE_3072k;
                temp_param[i].CustomBitrate = 3072;
            }
            else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC850SL)
            {
                temp_param[i].Bitrate = MAIN_BITRATE_4096k;
                temp_param[i].CustomBitrate = 4096;
            }
            else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC8238_4K)
            {
    	#if defined(_SDK_SC338Q_64M_)
                temp_param[i].Bitrate = MAIN_BITRATE_3072k;
                temp_param[i].CustomBitrate = 3072;
    	#elif defined(_SDK_NT98528_)
                temp_param[i].Bitrate = MAIN_BITRATE_4096k;
                temp_param[i].CustomBitrate = 4096;
    	#endif
            }
            else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OS08C10)
            {
    	#if defined(_SDK_SC338Q_64M_)
                temp_param[i].Bitrate = MAIN_BITRATE_3072k;
                temp_param[i].CustomBitrate = 3072;
    	#else
                temp_param[i].Bitrate = MAIN_BITRATE_4096k;
                temp_param[i].CustomBitrate = 4096;
    	#endif
            }
    	#if defined(__PLATFORM_AX620__)
            else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_IMX678)
            {
                temp_param[i].Bitrate = MAIN_BITRATE_4096k;
                temp_param[i].CustomBitrate = 4096;
            }
    	#endif
    	#if defined(_SUPPORT_DSENSOR_)
            else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC500AI_SLAVE)
            {
                _streamMainPm[i].Bitrate = MAIN_BITRATE_3072k;
                _streamMainPm[i].CustomBitrate = 3072;
            }
    	#endif
            else
            {
                temp_param[i].Bitrate = MAIN_BITRATE_6144k;
                temp_param[i].CustomBitrate = 6144;
            }
        }
        else
        {
#if defined(_SDK_SC335X_128M_) || defined(_SDK_SC335X_16M_) || defined(__PLATFORM_MTK_SSC327DE__)
            temp_param[i].Bitrate = MAIN_BITRATE_2048k;
            temp_param[i].CustomBitrate = 2048;
            
#elif defined(__PLATFORM_NT9856X__)
            temp_param[i].Bitrate = MAIN_BITRATE_1024k;
            temp_param[i].CustomBitrate = 1024;
            temp_param[i].Fps = 15;
#else
            if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC4210)
            {
                temp_param[i].Bitrate = MAIN_BITRATE_3072k;
                temp_param[i].CustomBitrate = 3072;
            }
            else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_9M)
            {
                temp_param[i].Bitrate = MAIN_BITRATE_5120k;
                temp_param[i].CustomBitrate = 5120;
            }
            else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OS08C10)
            {
    	#if defined(_SDK_SC338Q_64M_)
                temp_param[i].Bitrate = MAIN_BITRATE_4096k;
                temp_param[i].CustomBitrate = 4096;
    	#else
                temp_param[i].Bitrate = MAIN_BITRATE_3072k;
                temp_param[i].CustomBitrate = 3072;
    	#endif
            }
            else if (ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_IMX307_2M ||
                    ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC200AI ||
                    ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC2330 ||
                    ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC2315_2M)
            {
                temp_param[i].Bitrate = MAIN_BITRATE_2048k;
                temp_param[i].CustomBitrate = 2048;
            }
            else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC500AI)
            {
                temp_param[i].Bitrate = MAIN_BITRATE_3072k;
                temp_param[i].CustomBitrate = 3072;
            }
#if defined(__PLATFORM_AX620__)
            else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OS04A10)
            {
                temp_param[i].Bitrate = MAIN_BITRATE_3072k;
                temp_param[i].CustomBitrate = 3072;
            }
#endif
            else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OS05A20)
            {
#ifdef _SUPPORT_THERMAL_
                temp_param[i].Bitrate = MAIN_BITRATE_6144k;
                temp_param[i].CustomBitrate = 6144;
#else
                temp_param[i].Bitrate = MAIN_BITRATE_3072k;
                temp_param[i].CustomBitrate = 3072;
#endif
            }
#ifdef _SUPPORT_THERMAL_
            else if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_TINY) ||
                    (ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_RTD))
            {
                temp_param[i].Bitrate = MAIN_BITRATE_2048k;
                temp_param[i].CustomBitrate = 2048;
            }
#endif
            else
            {
                temp_param[i].Bitrate = MAIN_BITRATE_4096k;
                temp_param[i].CustomBitrate = 4096;
            }
#endif
        }

        if (IpcJParmManage::Instance().getFuncSwitch()->DualTalkEnable == RS_TRUE ||
            IpcJParmManage::Instance().getFuncSwitch()->AudioShowFlag == RS_TRUE ||
            ProductType::Instance()->GetFuncsFormProductType()->AudioShowFlag ==RS_TRUE)
        {
            temp_param[i].AudioSwitch = SWITCH_ON;
        }
        else
        {
            temp_param[i].AudioSwitch = SWITCH_OFF;
        }

        if (temp_param[i].VideoType == VT_H264)
        {
            temp_param[i].ProfileLevel = PL_BASELINE;
        }
        else
        {
            temp_param[i].ProfileLevel = PL_MAINPROFILE;
        }
        temp_param[i].UseVideoTypePlus = 0;
        temp_param[i].ETRSwitch = 0;

        return true;
    }

	bool AlarmStreamParam_Data::SetDefaultParam()
	{
		rs_memset_s(_streamMainPm, sizeof(_streamMainPm), 0, sizeof(_streamMainPm));
		
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			SetChannelDefaultParam(static_cast<void*>(_streamMainPm), i);
		}
		return true;
	}

	bool AlarmStreamParam_Data::SetDefaultParam(unsigned char chn)
    {
        for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
        {
            if(i != chn)
            {
                continue;
            }
            SetChannelDefaultParam(static_cast<void*>(_streamMainPm), i);
        }
        return true;
    }
    
	void AlarmStreamParam_Data::GetParamStructDefaultData(void *param)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			SetChannelDefaultParam(param, i);
		}
		return ;
	}

	#ifdef _SUPPORT_CUSTOM_CONFIG_
	bool AlarmStreamParam_Data::SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn)
	{
		const IpcSysJsonPara::CameraParam_t* pstCamera = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

		for(RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{	
			if(!CHK_BIT_BYTE(&chn, i))
			{
				continue;
			}
			if(CustomConfig::Instance()->chkCustomparamMap(AlarmStreamParam_t_VideoType_E))
				_streamMainPm[i].VideoType	  = pstCustomDefparam->AlarmStreamParam_t_VideoType;
			if(CustomConfig::Instance()->chkCustomparamMap(AlarmStreamParam_t_Fps_E))	
			{
				if(pstCustomDefparam->AlarmStreamParam_t_Fps == 0)
				{
					_streamMainPm[i].Fps = SensorManage::Instance()->GetMaxFps(i, (tvsystem_t)pstCamera[i].FlickerCtrl,
                                                                               (Resolution_E)_streamMainPm[i].Resolution);
                }
                else
                {
					_streamMainPm[i].Fps  = pstCustomDefparam->AlarmStreamParam_t_Fps;
				}
			}
			if(CustomConfig::Instance()->chkCustomparamMap(AlarmStreamParam_t_BitrateType_E))
				_streamMainPm[i].BitrateType   = pstCustomDefparam->AlarmStreamParam_t_BitrateType;
			if(CustomConfig::Instance()->chkCustomparamMap(AlarmStreamParam_t_ProfileLevel_E))
				_streamMainPm[i].ProfileLevel  = pstCustomDefparam->AlarmStreamParam_t_ProfileLevel;
			if(CustomConfig::Instance()->chkCustomparamMap(AlarmStreamParam_t_Bitrate_E))
				_streamMainPm[i].Bitrate 	 = pstCustomDefparam->AlarmStreamParam_t_Bitrate;
			if(CustomConfig::Instance()->chkCustomparamMap(AlarmStreamParam_t_CustomBitrate_E))
				_streamMainPm[i].CustomBitrate = pstCustomDefparam->AlarmStreamParam_t_CustomBitrate;
			if(CustomConfig::Instance()->chkCustomparamMap(AlarmStreamParam_t_VideoQuality_E))
				_streamMainPm[i].VideoQuality  = pstCustomDefparam->AlarmStreamParam_t_VideoQuality;
			if(CustomConfig::Instance()->chkCustomparamMap(AlarmStreamParam_t_AudioSwitch_E))
				_streamMainPm[i].AudioSwitch  = pstCustomDefparam->AlarmStreamParam_t_AudioSwitch;

			if(CustomConfig::Instance()->chkCustomparamMap(AlarmStreamParam_t_Resolution_E))
			{
				if(pstCustomDefparam->AlarmStreamParam_t_Resolution < RES_MAX)
				{
					_streamMainPm[i].Resolution	 = pstCustomDefparam->AlarmStreamParam_t_Resolution;
				}
			}
			if(CustomConfig::Instance()->chkCustomparamMap(Func_Shield_H265_E) && CustomConfig::Instance()->chkCustomparamMap(AlarmStreamParam_t_VideoType_E))
			{
				if(pstCustomDefparam->Func_Shield_H265 == 1 && pstCustomDefparam->AlarmStreamParam_t_VideoType == VT_H265)
				{
					_streamMainPm[i].VideoType = VT_H264;
				}
			}
			if(CustomConfig::Instance()->chkCustomparamMap(AlarmStreamParam_t_IFrameInterval_E))
			{
				if(pstCustomDefparam->AlarmStreamParam_t_IFrameInterval == 0)
				{
					_streamMainPm[i].IFrameInterval	= _streamMainPm[i].Fps*2;
				}
				else
				{
					_streamMainPm[i].IFrameInterval	= pstCustomDefparam->AlarmStreamParam_t_IFrameInterval;
				}
			}
		}
		return true;
	}
	bool AlarmStreamParam_Data::ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam)
	{
		return true;
	}
	#endif
/****************************AlarmStreamParam_Data end**************************/

/****************************SubStreamParam_Data start**************************/
	SubStreamParam_Data::SubStreamParam_Data():JsonparamBase(TYPE_STREAM_SUB)
	{
		rs_memset_s(_streamSubPm, sizeof(_streamSubPm), 0, sizeof(_streamSubPm));
	}
	bool SubStreamParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
	
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn < MAX_CHN_NUM)
				{			
					Getdata4json_int("VideoType", tMainVal, _streamSubPm[itmpChn].VideoType);
					Getdata4json_int("BitrateType", tMainVal, _streamSubPm[itmpChn].BitrateType);
					Getdata4json_int("BitrateMode", tMainVal, _streamSubPm[itmpChn].BitrateMode);
					Getdata4json_int("Fps", tMainVal, _streamSubPm[itmpChn].Fps);
					Getdata4json_int("CustomBitrate", tMainVal, _streamSubPm[itmpChn].CustomBitrate);
					Getdata4json_int("Bitrate", tMainVal, _streamSubPm[itmpChn].Bitrate);
					Getdata4json_int("Resolution", tMainVal, _streamSubPm[itmpChn].Resolution);
					Getdata4json_int("VideoQuality", tMainVal, _streamSubPm[itmpChn].VideoQuality);
					Getdata4json_int("IFrameInterval", tMainVal, _streamSubPm[itmpChn].IFrameInterval);
					Getdata4json_int("AudioSwitch", tMainVal, _streamSubPm[itmpChn].AudioSwitch);
					Getdata4json_int("Audiotype", tMainVal, _streamSubPm[itmpChn].Audiotype);
					Getdata4json_int("AudioBitRate", tMainVal, _streamSubPm[itmpChn].AudioBitRate);
					Getdata4json_int("ProfileLevel", tMainVal, _streamSubPm[itmpChn].ProfileLevel);
					Getdata4json_int("govLenght", tMainVal, _streamSubPm[itmpChn].govLenght);
					Getdata4json_int("UseVideoTypePlus", tMainVal, _streamSubPm[itmpChn].UseVideoTypePlus);
                    Getdata4json_roiPm("RoiParam", jsonDoc, tMainVal, _streamSubPm[itmpChn].RoiParam,
						sizeof(_streamSubPm[itmpChn].RoiParam)/sizeof(_streamSubPm[itmpChn].RoiParam[0]));
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;

	}
	bool SubStreamParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		int itmpChn = 0;
		for(; itmpChn < MAX_CHN_NUM; itmpChn++)
		{
			hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("VideoType", _streamSubPm[itmpChn].VideoType, jsonDoc.GetAllocator());
			tobjVal.AddMember("BitrateType", _streamSubPm[itmpChn].BitrateType, jsonDoc.GetAllocator());
			tobjVal.AddMember("BitrateMode", _streamSubPm[itmpChn].BitrateMode, jsonDoc.GetAllocator());
			tobjVal.AddMember("Fps", _streamSubPm[itmpChn].Fps, jsonDoc.GetAllocator());
			tobjVal.AddMember("CustomBitrate", _streamSubPm[itmpChn].CustomBitrate, jsonDoc.GetAllocator());
			tobjVal.AddMember("Bitrate", _streamSubPm[itmpChn].Bitrate, jsonDoc.GetAllocator());
			tobjVal.AddMember("Resolution", _streamSubPm[itmpChn].Resolution, jsonDoc.GetAllocator());
			tobjVal.AddMember("VideoQuality", _streamSubPm[itmpChn].VideoQuality, jsonDoc.GetAllocator());
			tobjVal.AddMember("IFrameInterval", _streamSubPm[itmpChn].IFrameInterval, jsonDoc.GetAllocator());
			tobjVal.AddMember("AudioSwitch", _streamSubPm[itmpChn].AudioSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("Audiotype", _streamSubPm[itmpChn].Audiotype, jsonDoc.GetAllocator());
			tobjVal.AddMember("AudioBitRate", _streamSubPm[itmpChn].AudioBitRate, jsonDoc.GetAllocator());
			tobjVal.AddMember("ProfileLevel", _streamSubPm[itmpChn].ProfileLevel, jsonDoc.GetAllocator());
			tobjVal.AddMember("govLenght", _streamSubPm[itmpChn].govLenght, jsonDoc.GetAllocator());
			tobjVal.AddMember("UseVideoTypePlus", _streamSubPm[itmpChn].UseVideoTypePlus, jsonDoc.GetAllocator());
            Add2roiPmMember("RoiParam", jsonDoc, tobjVal, _streamSubPm[itmpChn].RoiParam,
				sizeof(_streamSubPm[itmpChn].RoiParam)/sizeof(_streamSubPm[itmpChn].RoiParam[0]));
			
			jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		}

		return true;
	}
	
	bool SubStreamParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
		RS_S32 i = 0;
		RS_S32 res_flag = -1;
		RS_S32 chn = 0;
		RS_S32 Format = 0;
		const IpcSysJsonPara::CameraParam_t* pCamera = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::MainStreamParam_t* pMainStreamCamera = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);
	
		for(chn = 0; chn < MAX_CHN_NUM; chn++)
		{
            if(pCamera[chn].FlickerCtrl == 1 )
            {
                Format = 1;
            }
            else
            {
                Format = 0;
            }

			if(_streamSubPm[chn].VideoType >= VT_MAX)
			{
				_streamSubPm[chn].VideoType = VT_H264;
				s8RetValue += -1;
			}
			if(_streamSubPm[chn].BitrateType >= INVAILD_BIRATE)
			{
				_streamSubPm[chn].BitrateType = CONST_BITRATE;
				s8RetValue += -1;
			}
			if(_streamSubPm[chn].BitrateMode > 1)
			{
				_streamSubPm[chn].BitrateMode = 0;
				s8RetValue += -1;
			}

            unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(chn, (tvsystem_t)Format,
                                                                         (Resolution_E)pMainStreamCamera[chn].Resolution);
			if(_streamSubPm[chn].Fps > u8MaxFps || _streamSubPm[chn].Fps == 0)
			{
				_streamSubPm[chn].Fps = u8MaxFps;
				s8RetValue += -1;
			}

			if(_streamSubPm[chn].CustomBitrate > 4096 || _streamSubPm[chn].CustomBitrate == 0)
			{
				_streamSubPm[chn].CustomBitrate = 1024;
				s8RetValue += -1;
			}
			if(_streamSubPm[chn].Bitrate >= SUB_BITRATE_MAX)
			{
				_streamSubPm[chn].Bitrate = SUB_BITRATE_1024k;
				s8RetValue += -1;
			}

			res_flag = -1;
            for (const auto &pair : SensorManage::Instance()->GetResList(chn, MENC_TYPE_SMALLSTREAM))
            {
                if (_streamSubPm[chn].Resolution == pair)
				{
					res_flag = 0;
					break;
				}
            }
			if(res_flag < 0)
			{
				_streamSubPm[chn].Resolution = SensorManage::Instance()->GetMaxRes(chn, MENC_TYPE_SMALLSTREAM);
				s8RetValue += -1;
			}
			if(_streamSubPm[chn].VideoQuality > 5)
			{
				_streamSubPm[chn].VideoQuality = 3;
				s8RetValue += -1;
			}
			if(_streamSubPm[chn].IFrameInterval > 4 * _streamSubPm[chn].Fps || _streamSubPm[chn].IFrameInterval == 0)
			{
				_streamSubPm[chn].IFrameInterval = DEFAULT_FRAME_NUM;
				s8RetValue += -1;
			}
			if(_streamSubPm[chn].govLenght > 30 || _streamSubPm[chn].govLenght < 1)
			{
				_streamSubPm[chn].govLenght  = 15;
				s8RetValue += -1;
			}
			if(_streamSubPm[chn].AudioSwitch >= SWITCH_INVALID)
			{
				_streamSubPm[chn].AudioSwitch = SWITCH_ON;
				s8RetValue += -1;
			}
			if(_streamSubPm[chn].VideoType == VT_H265)
			{
				if(_streamSubPm[chn].ProfileLevel != PL_MAINPROFILE)
				{
					_streamSubPm[chn].ProfileLevel = PL_MAINPROFILE;
					s8RetValue += -1;
				}
			}
			else
			{
				if(_streamSubPm[chn].ProfileLevel > PL_HIGHPROFILE)
				{
					_streamSubPm[chn].ProfileLevel = PL_BASELINE;
					s8RetValue += -1;
				}
			}
			for(RS_S32 i = 0;i < 8;i++)
			{
				if(_streamSubPm[chn].RoiParam[i].RoiSwitch >= SWITCH_INVALID)
				{
					_streamSubPm[chn].RoiParam[i].RoiSwitch = SWITCH_OFF;
					s8RetValue += -1;
				}
				if(_streamSubPm[chn].RoiParam[i].RoiIndex != i)
				{
					_streamSubPm[chn].RoiParam[i].RoiIndex = i;
					s8RetValue += -1;
				}
				if(_streamSubPm[chn].RoiParam[i].IsAbsQp > 1)
				{
					_streamSubPm[chn].RoiParam[i].IsAbsQp = 0;
					s8RetValue += -1;
				}
				if(_streamSubPm[chn].RoiParam[i].ROILevel > 6 || _streamSubPm[chn].RoiParam[i].ROILevel == 0)
				{
					_streamSubPm[chn].RoiParam[i].ROILevel = 3;
					s8RetValue += -1;
				}

				if(_streamSubPm[chn].RoiParam[i].ROIBgFrameRate >= _streamSubPm[chn].Fps)
				{
					_streamSubPm[chn].RoiParam[i].ROIBgFrameRate = (_streamSubPm[chn].Fps == 1) ? _streamSubPm[chn].Fps : _streamSubPm[chn].Fps - 1;
					s8RetValue += -1;
				}
				
				if(_streamSubPm[chn].RoiParam[i].Rect.Width > 704)
				{
					_streamSubPm[chn].RoiParam[i].Rect.Width = 0;
					s8RetValue += -1;
				}
				if(_streamSubPm[chn].RoiParam[i].Rect.Height > 576)
				{
					_streamSubPm[chn].RoiParam[i].Rect.Height = 0;
					s8RetValue += -1;
				}
				if(_streamSubPm[chn].RoiParam[i].Rect.X > 704 - _streamSubPm[chn].RoiParam[i].Rect.Width)
				{
					_streamSubPm[chn].RoiParam[i].Rect.X = 0;
					s8RetValue += -1;
				}
				if(_streamSubPm[chn].RoiParam[i].Rect.Y > 576 - _streamSubPm[chn].RoiParam[i].Rect.Height)
				{
					_streamSubPm[chn].RoiParam[i].Rect.Y = 0;
					s8RetValue += -1;
				}
			}
		}
		
		return s8RetValue < 0 ? false:true;
	}
	void SubStreamParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_streamSubPm), _streamSubPm, sizeof(_streamSubPm));
	}
	void SubStreamParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
			for(int i = 0; i < MAX_CHN_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_streamSubPm[i], sizeof(_streamSubPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_streamSubPm, sizeof(_streamSubPm), param, sizeof(_streamSubPm));
		}
	}
	void *SubStreamParam_Data::GetParamStructPtr()
	{
		return (void*)_streamSubPm;
	}

	#ifdef _SUPPORT_CUSTOM_CONFIG_
	bool SubStreamParam_Data::SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn)
	{
		const FuncSwitch_t* pstFuncSwitch = IpcJParmManage::Instance().getFuncSwitch();
		for(RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{		
			if(!CHK_BIT_BYTE(&chn, i))
			{
				continue;
			}

			if(CustomConfig::Instance()->chkCustomparamMap(SubStreamParam_t_VideoType_E))
				_streamSubPm[i].VideoType = pstCustomDefparam->SubStreamParam_t_VideoType;
			if(CustomConfig::Instance()->chkCustomparamMap(Func_Shield_H265_E) && CustomConfig::Instance()->chkCustomparamMap(SubStreamParam_t_VideoType_E))
			{
				if(pstCustomDefparam->Func_Shield_H265 == 1 && pstCustomDefparam->SubStreamParam_t_VideoType == VT_H265)
				{
					_streamSubPm[i].VideoType = VT_H264;
				}
			}
		#ifndef _SUPPORT_URMET_BITRATE_
			if(CustomConfig::Instance()->chkCustomparamMap(SubStreamParam_t_Resolution_E))
			{
				if(pstCustomDefparam->SubStreamParam_t_Resolution < RES_MAX)
				{
					_streamSubPm[i].Resolution   	 = pstCustomDefparam->SubStreamParam_t_Resolution;
				}
			}
			if(CustomConfig::Instance()->chkCustomparamMap(SubStreamParam_t_Bitrate_E))
				_streamSubPm[i].Bitrate		 = pstCustomDefparam->SubStreamParam_t_Bitrate;
			if(CustomConfig::Instance()->chkCustomparamMap(SubStreamParam_t_CustomBitrate_E))
				_streamSubPm[i].CustomBitrate	 = pstCustomDefparam->SubStreamParam_t_CustomBitrate;
			if(CustomConfig::Instance()->chkCustomparamMap(SubStreamParam_t_Fps_E))
			{
				if(pstCustomDefparam->SubStreamParam_t_Fps != 0)
				{
					_streamSubPm[i].Fps = pstCustomDefparam->SubStreamParam_t_Fps;
				}
			}
		#else			
		#if defined(SUPPORT_VE_VIRTUAL_I)
			_streamSubPm[i].UseVideoTypePlus = 1;
		#endif
			if(pstFuncSwitch->IPC4KEnable == RS_TRUE)
			{
				_streamSubPm[i].Bitrate        = SUB_BITRATE_1280k;
				_streamSubPm[i].CustomBitrate  = 1280;
				_streamSubPm[i].Resolution = RES_720P;
				_streamSubPm[i].Fps = 15;
			}
			else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OS05A20)
			{
				_streamSubPm[i].Bitrate        = SUB_BITRATE_1024k;
				_streamSubPm[i].CustomBitrate  = 1024;
				_streamSubPm[i].Resolution = RES_1080P;
				_streamSubPm[i].Fps = 10;
			}
			else
			{
				if(CustomConfig::Instance()->chkCustomparamMap(SubStreamParam_t_Resolution_E))
				{
					if(pstCustomDefparam->SubStreamParam_t_Resolution < RES_MAX)
					{
						_streamSubPm[i].Resolution   	 = pstCustomDefparam->SubStreamParam_t_Resolution;
					}
				}
				if(CustomConfig::Instance()->chkCustomparamMap(SubStreamParam_t_Bitrate_E))
					_streamSubPm[i].Bitrate		 = pstCustomDefparam->SubStreamParam_t_Bitrate;
				if(CustomConfig::Instance()->chkCustomparamMap(SubStreamParam_t_CustomBitrate_E))
					_streamSubPm[i].CustomBitrate	 = pstCustomDefparam->SubStreamParam_t_CustomBitrate;
				if(CustomConfig::Instance()->chkCustomparamMap(SubStreamParam_t_Fps_E))
				{
					if(pstCustomDefparam->SubStreamParam_t_Fps != 0)
					{
						_streamSubPm[i].Fps = pstCustomDefparam->SubStreamParam_t_Fps;
					}
				}
			}
		#endif
			if(CustomConfig::Instance()->chkCustomparamMap(SubStreamParam_t_BitrateType_E))
				_streamSubPm[i].BitrateType    = pstCustomDefparam->SubStreamParam_t_BitrateType;
			if(CustomConfig::Instance()->chkCustomparamMap(SubStreamParam_t_ProfileLevel_E))
				_streamSubPm[i].ProfileLevel   = pstCustomDefparam->SubStreamParam_t_ProfileLevel;
			if(CustomConfig::Instance()->chkCustomparamMap(SubStreamParam_t_VideoQuality_E))
				_streamSubPm[i].VideoQuality 	 = pstCustomDefparam->SubStreamParam_t_VideoQuality;
			if(CustomConfig::Instance()->chkCustomparamMap(SubStreamParam_t_AudioSwitch_E))
				_streamSubPm[i].AudioSwitch	 = pstCustomDefparam->SubStreamParam_t_AudioSwitch;
			if(CustomConfig::Instance()->chkCustomparamMap(SubStreamParam_t_IFrameInterval_E))
			{
				if(pstCustomDefparam->SubStreamParam_t_IFrameInterval == 0)
				{
					_streamSubPm[i].IFrameInterval 	= _streamSubPm[i].Fps*2;
				}
				else
				{
					_streamSubPm[i].IFrameInterval 	= pstCustomDefparam->SubStreamParam_t_IFrameInterval;
				}
			}
		}
		
		return true;
	}
	bool SubStreamParam_Data::ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam)
	{
		RS_S8 s8RetValue = 0;
		const IpcSysJsonPara::CameraParam_t* pstCamera = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::MainStreamParam_t* pMainStream = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);

		for(RS_S32 chn = 0; chn < MAX_CHN_NUM; chn++)
		{
            RS_S32 s32Format = (pstCamera[chn].FlickerCtrl == 1) ? 1 : 0;

			if(_streamSubPm[chn].VideoType >= VT_MAX)
			{
				_streamSubPm[chn].VideoType = pstCustomDefparam->SubStreamParam_t_VideoType;
				if(pstCustomDefparam->Func_Shield_H265 == 1 && pstCustomDefparam->SubStreamParam_t_VideoType == VT_H265)
				{
					_streamSubPm[chn].VideoType = VT_H264;
				}
					s8RetValue += -1;
			}
			if(_streamSubPm[chn].BitrateType >= INVAILD_BIRATE)
			{
				_streamSubPm[chn].BitrateType = pstCustomDefparam->SubStreamParam_t_BitrateType;
				s8RetValue += -1;
			}
			if(_streamSubPm[chn].Bitrate >= SUB_BITRATE_MAX)
			{
				_streamSubPm[chn].Bitrate = pstCustomDefparam->SubStreamParam_t_Bitrate;
				s8RetValue += -1;
			}
			if(_streamSubPm[chn].ProfileLevel > PL_HIGHPROFILE)
			{
				_streamSubPm[chn].ProfileLevel = pstCustomDefparam->SubStreamParam_t_ProfileLevel;
				s8RetValue += -1;
			}

			if(_streamSubPm[chn].IFrameInterval > _streamSubPm[chn].Fps * 4 || _streamSubPm[chn].IFrameInterval < 1)
			{
				_streamSubPm[chn].IFrameInterval = pstCustomDefparam->SubStreamParam_t_IFrameInterval;
				s8RetValue += -1;
			}

            unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(chn, (tvsystem_t)s32Format,
                                                                         (Resolution_E)pMainStream[chn].Resolution);
			if(_streamSubPm[chn].Fps > u8MaxFps || _streamSubPm[chn].Fps == 0)
			{
				if(pstCustomDefparam->SubStreamParam_t_Fps > 0)
				{
					_streamSubPm[chn].Fps = pstCustomDefparam->SubStreamParam_t_Fps;
				}
				else
				{
					_streamSubPm[chn].Fps = u8MaxFps;
				}		
				s8RetValue += -1;
			}

			if(_streamSubPm[chn].VideoQuality > 5)
			{
				_streamSubPm[chn].VideoQuality = pstCustomDefparam->SubStreamParam_t_VideoQuality;
				s8RetValue += -1;
			}
			
			if(_streamSubPm[chn].CustomBitrate > 4096 || _streamSubPm[chn].CustomBitrate < 128)
			{
				_streamSubPm[chn].CustomBitrate = pstCustomDefparam->SubStreamParam_t_CustomBitrate;
				s8RetValue += -1;
			}
			if(_streamSubPm[chn].AudioSwitch > 1)
			{
				_streamSubPm[chn].AudioSwitch = pstCustomDefparam->SubStreamParam_t_AudioSwitch;
			}

			int res_flag = -1;
            for (const auto &pair : SensorManage::Instance()->GetResList(chn, MENC_TYPE_SMALLSTREAM))
            {
                if (_streamSubPm[chn].Resolution == pair)
				{
					res_flag = 0;
					break;
				}
            }
			if(res_flag < 0)
			{
				_streamSubPm[chn].Resolution = pstCustomDefparam->SubStreamParam_t_Resolution;
				s8RetValue += -1;
			}
		}

		return s8RetValue < 0 ? false:true;
	}
	#endif
	bool SubStreamParam_Data::GetParamDataIsArray()	{return true;}	
	
	void *SubStreamParam_Data::NewParamStructPtr()	
	{
		unsigned int tsz = 0;

		SubStreamParam_t *pm = new SubStreamParam_t[MAX_CHN_NUM];
		tsz = sizeof(SubStreamParam_t)*MAX_CHN_NUM;
		rs_memcpy_s(pm, tsz, _streamSubPm, tsz);

		return (void *)pm;
	}	

	bool SubStreamParam_Data::SetChannelDefaultParam(void* param, RS_U8 i)
	{
		SubStreamParam_t* temp_param = (SubStreamParam_t *)param;
		
		const IpcSysJsonPara::CameraParam_t* pstCamera = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::MainStreamParam_t* pMainStream = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);

		rs_memset_s(&temp_param[i], sizeof(SubStreamParam_t), 0, sizeof(SubStreamParam_t));
		temp_param[i].BitrateType = CONST_BITRATE;
		temp_param[i].BitrateMode = 0;
		temp_param[i].VideoType = VT_H265;
		temp_param[i].VideoQuality = 5;
		temp_param[i].Audiotype = AT_G711A;
		temp_param[i].AudioBitRate = AudioBR_64k;
		temp_param[i].VideoSwitch = SWITCH_ON;

		if (IpcJParmManage::Instance().getFuncSwitch()->DualTalkEnable == RS_TRUE ||
			IpcJParmManage::Instance().getFuncSwitch()->AudioShowFlag == RS_TRUE ||
			ProductType::Instance()->GetFuncsFormProductType()->AudioShowFlag == RS_TRUE)
		{
			temp_param[i].AudioSwitch = SWITCH_ON;
		}
		else
		{
			temp_param[i].AudioSwitch = SWITCH_OFF;
		}

#ifndef _SUPPORT_URMET_BITRATE_
		if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_IMX226_9M) && \
			(IpcJParmManage::Instance().getFuncSwitch()->FishEyeResolutionEnable))
		{
			temp_param[i].Resolution = RES_FE_720;
			temp_param[i].Fps = 10;
			temp_param[i].Bitrate = SUB_BITRATE_1024k;
			temp_param[i].CustomBitrate = 1024;
		}
		else if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_9M) && \
			(IpcJParmManage::Instance().getFuncSwitch()->FishEyeResolutionEnable))
		{
			if(pMainStream[i].Resolution == RES_3840_3000)
				temp_param[i].Resolution = RES_960P;
			else
				temp_param[i].Resolution = RES_FE_1080;

				temp_param[i].Fps = 15;
				temp_param[i].Bitrate = SUB_BITRATE_1024k;
				temp_param[i].CustomBitrate = 1024;
		}	
		else if (IpcJParmManage::Instance().getFuncSwitch()->FishEyeEnable == RS_TRUE)
		{
			temp_param[i].Resolution = RES_FE_720;
			temp_param[i].Bitrate = SUB_BITRATE_1024k;
			temp_param[i].CustomBitrate = 1024;
            temp_param[i].Resolution = SensorManage::Instance()->GetMaxRes(i, MENC_TYPE_SMALLSTREAM);
            temp_param[i].Fps = SensorManage::Instance()->GetMaxFps(i, (tvsystem_t)pstCamera[i].FlickerCtrl,
                                                                        (Resolution_E)temp_param[i].Resolution);
		}
		else if (IpcJParmManage::Instance().getFuncSwitch()->IPC4KEnable == RS_TRUE)
		{
		#ifdef _SUPPORT_INT_V3_
			if (0 == CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
		#endif
			{
				
					#ifdef _SDK_SC338Q_64M_	
						temp_param[i].Resolution = RES_720P;
					#else 
						temp_param[i].Resolution = RES_1080P;
					#endif
				
			}
			else
			{
				temp_param[i].Resolution = RES_720P;
			}

		#ifdef __PLATFORM_MTK_SSC339G__
			if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_IMX415)
			{
				temp_param[i].Resolution = RES_1080P;
				temp_param[i].Bitrate = SUB_BITRATE_2048k;
				temp_param[i].CustomBitrate = 2048;
			}
			else
		#elif defined(__PLATFORM_MTK_SSC379G__)
			if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC850SL)
			{
				temp_param[i].Resolution = RES_1080P;
				temp_param[i].Bitrate = SUB_BITRATE_1024k;
				temp_param[i].CustomBitrate = 1024;
			}
			else
		#endif
			{
				temp_param[i].Bitrate = SUB_BITRATE_1024k;//SUB_BITRATE_1536k;//SUB_BITRATE_4096k;
				temp_param[i].CustomBitrate = 1024;//1536;//4096;
			}
			
			if (IpcJParmManage::Instance().getFuncSwitch()->UseRes2M == RS_TRUE)
			{
                if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_12M) //
                {
                    temp_param[i].Fps = SensorManage::Instance()->GetMaxFps(i, (tvsystem_t)pstCamera[i].FlickerCtrl,
                                                                            RES_12M);
                }
                else
                {
                    temp_param[i].Fps = SensorManage::Instance()->GetMaxFps(i, (tvsystem_t)pstCamera[i].FlickerCtrl,
                                                                            RES_5M);
                }
			}
			else
			{
                if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_12M) //
                {
                    temp_param[i].Fps = SensorManage::Instance()->GetMaxFps(i, (tvsystem_t)pstCamera[i].FlickerCtrl,
                                                                            RES_12M);
                }
#ifdef __PLATFORM_NT9852X__
                else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SP8235)
                {
                    temp_param[i].Fps = SensorManage::Instance()->GetMaxFps(i, (tvsystem_t)pstCamera[i].FlickerCtrl,
                                                                            RES_4512_2512);
                }
#endif
                else
                {
                    temp_param[i].Fps = SensorManage::Instance()->GetMaxFps(i, (tvsystem_t)pstCamera[i].FlickerCtrl,
                                                                            RES_4K);
                }
			}
		}
		else
		{
		#if  defined(__PLATFORM_MTK_SSC335X__)
			temp_param[i].Resolution = RES_VGA;
			temp_param[i].Fps = 20;
		#elif defined(_SDK_SC30KD_64M_)
			temp_param[i].Resolution = RES_VGA;
			temp_param[i].Fps = 30;
		#else
			temp_param[i].Resolution = RES_720P;
			
		#if defined(__PLATFORM_MTK_SSC327DE__)	
				if((IpcJParmManage::Instance().getFuncSwitch()->NTSCFormat == RS_TRUE) && (pstCamera[i].FlickerCtrl == 1))
				{
					temp_param[i].Fps = (ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC5235) ? 20 : 30;
				}
				else
				{
					temp_param[i].Fps = (ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC5235) ? 20 : 25;
				}
		#elif defined(__PLATFORM_MTK_SSC339G__)
				temp_param[i].Fps = (ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_IMX335) ? 10 : 30;
		#elif defined(_SUPPORT_THERMAL_)
                if ((IpcJParmManage::Instance().getFuncSwitch()->NTSCFormat == RS_TRUE) && (pstCamera[i].FlickerCtrl == 1))
                {
                    temp_param[i].Fps = SensorManage::Instance()->GetMaxFps(i, TS_NTSC,
                                                                            (Resolution_E)temp_param[i].Resolution);
                }
                else
                {
                    temp_param[i].Fps = SensorManage::Instance()->GetMaxFps(i, TS_PAL,
                                                                            (Resolution_E)temp_param[i].Resolution);
                }
		#else
				if((IpcJParmManage::Instance().getFuncSwitch()->NTSCFormat == RS_TRUE) && (pstCamera[i].FlickerCtrl == 1))
				{
					if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_12M) //
					{
						temp_param[i].Fps = SensorManage::Instance()->GetMaxFps(i, TS_NTSC, RES_12M);
					}
					else
					{
						temp_param[i].Fps = 30;
					}
				}
				else
				{
					if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_12M) //
					{
						temp_param[i].Fps = SensorManage::Instance()->GetMaxFps(i, TS_PAL, RES_12M);
					}
					else
					{
						temp_param[i].Fps = 25;
					}
				}
		#endif
			
		#endif
		
		#if defined(_SDK_SC335X_128M_) || defined(_SDK_SC335X_16M_) 
			temp_param[i].Bitrate = SUB_BITRATE_512k;
			temp_param[i].CustomBitrate = 512;
		#elif defined(__PLATFORM_NT9856X__)
			temp_param[i].Resolution = RES_720P;
			temp_param[i].Fps = 15;
			temp_param[i].Bitrate = SUB_BITRATE_512k;
			temp_param[i].CustomBitrate = 512;
			temp_param[i].Resolution = RES_720P;
			temp_param[i].IFrameInterval = 30;
		#elif defined(_SUPPORT_THERMAL_)
            if((ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_TINY) || (ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_RTD))
            {
                temp_param[i].Bitrate = SUB_BITRATE_512k;
                temp_param[i].CustomBitrate = 512;
				temp_param[i].Resolution = RES_VGA;
            }
            else
            {
                temp_param[i].Bitrate = SUB_BITRATE_1024k;
                temp_param[i].CustomBitrate = 1024;
            }
		#else
			temp_param[i].Bitrate = SUB_BITRATE_1024k;
			temp_param[i].CustomBitrate = 1024;
		#endif
		}
#endif

#if defined(__PLATFORM_NT9852X__)//chao guang jiao:98529
		if(IpcJParmManage::Instance().getFuncSwitch()->CGJFlag)
		{
			temp_param[i].Fps = 20;
			temp_param[i].Resolution = RES_720P;
		}
#endif

#if defined(_SUPPORT_DSENSOR_)//double sensor lwl
			temp_param[i].Resolution = SensorManage::Instance()->GetMaxRes(chn, MENC_TYPE_SMALLSTREAM)
			temp_param[i].Fps = SensorManage::Instance()->GetMaxFps(i, TS_PAL,
                                                                    (Resolution_E)temp_param[i].Resolution);
#endif

		temp_param[i].IFrameInterval = temp_param[i].Fps * 2;
		if (temp_param[i].VideoType == VT_H264)
		{
			temp_param[i].ProfileLevel = PL_BASELINE;
		}
		else
		{
			temp_param[i].ProfileLevel = PL_MAINPROFILE;
		}
		temp_param[i].UseVideoTypePlus = 0;
		return true;
	}
		
	bool SubStreamParam_Data::SetDefaultParam()
	{
		rs_memset_s(_streamSubPm, sizeof(_streamSubPm), 0, sizeof(_streamSubPm));
		
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			SetChannelDefaultParam(static_cast<void*>(_streamSubPm), i);
		}
		return true;
	}

	bool SubStreamParam_Data::SetDefaultParam(unsigned char chn)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(i != chn)
			{
				continue;
			}
			SetChannelDefaultParam(static_cast<void*>(_streamSubPm), i);
		}
		return true;
	}

	void SubStreamParam_Data::GetParamStructDefaultData(void *param)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			SetChannelDefaultParam(param, i);
		}
		return ;
	}
/****************************SubStreamParam_Data start**************************/

/****************************MobileStreamParam_Base start************************/
	bool MobileStreamParam_Base::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
	
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn < MAX_CHN_NUM)
				{			
					Getdata4json_int("VideoSwtich", tMainVal, _streamMobilePm[itmpChn].VideoSwtich);
					Getdata4json_int("VideoType", tMainVal, _streamMobilePm[itmpChn].VideoType);
					Getdata4json_int("BitrateType", tMainVal, _streamMobilePm[itmpChn].BitrateType);
					Getdata4json_int("BitrateMode", tMainVal, _streamMobilePm[itmpChn].BitrateMode);
					Getdata4json_int("Fps", tMainVal, _streamMobilePm[itmpChn].Fps);
					Getdata4json_int("CustomBitrate", tMainVal, _streamMobilePm[itmpChn].CustomBitrate);
					Getdata4json_int("Bitrate", tMainVal, _streamMobilePm[itmpChn].Bitrate);
					Getdata4json_int("Resolution", tMainVal, _streamMobilePm[itmpChn].Resolution);
					Getdata4json_int("VideoQuality", tMainVal, _streamMobilePm[itmpChn].VideoQuality);
					Getdata4json_int("IFrameInterval", tMainVal, _streamMobilePm[itmpChn].IFrameInterval);
					Getdata4json_int("AudioSwitch", tMainVal, _streamMobilePm[itmpChn].AudioSwitch);
					Getdata4json_int("Audiotype", tMainVal, _streamMobilePm[itmpChn].Audiotype);
					Getdata4json_int("AudioBitRate", tMainVal, _streamMobilePm[itmpChn].AudioBitRate);
					Getdata4json_int("ProfileLevel", tMainVal, _streamMobilePm[itmpChn].ProfileLevel);
					Getdata4json_int("govLenght", tMainVal, _streamMobilePm[itmpChn].govLenght);
					Getdata4json_int("UseVideoTypePlus", tMainVal, _streamMobilePm[itmpChn].UseVideoTypePlus);
					Getdata4json_roiPm("RoiParam", jsonDoc, tMainVal, _streamMobilePm[itmpChn].RoiParam,\
						sizeof(_streamMobilePm[itmpChn].RoiParam)/sizeof(_streamMobilePm[itmpChn].RoiParam[0]));
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	
	bool MobileStreamParam_Base::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		int itmpChn = 0;
		for(; itmpChn < MAX_CHN_NUM; itmpChn++)
		{
			hl::json::Value tobjVal(hl::json::kObjectType);	
			tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("VideoSwtich", _streamMobilePm[itmpChn].VideoSwtich, jsonDoc.GetAllocator());
			tobjVal.AddMember("VideoType", _streamMobilePm[itmpChn].VideoType, jsonDoc.GetAllocator());
			tobjVal.AddMember("BitrateType", _streamMobilePm[itmpChn].BitrateType, jsonDoc.GetAllocator());
			tobjVal.AddMember("BitrateMode", _streamMobilePm[itmpChn].BitrateMode, jsonDoc.GetAllocator());
			tobjVal.AddMember("Fps", _streamMobilePm[itmpChn].Fps, jsonDoc.GetAllocator());
			tobjVal.AddMember("CustomBitrate", _streamMobilePm[itmpChn].CustomBitrate, jsonDoc.GetAllocator());
			tobjVal.AddMember("Bitrate", _streamMobilePm[itmpChn].Bitrate, jsonDoc.GetAllocator());
			tobjVal.AddMember("Resolution", _streamMobilePm[itmpChn].Resolution, jsonDoc.GetAllocator());
			tobjVal.AddMember("VideoQuality", _streamMobilePm[itmpChn].VideoQuality, jsonDoc.GetAllocator());
			tobjVal.AddMember("IFrameInterval", _streamMobilePm[itmpChn].IFrameInterval, jsonDoc.GetAllocator());
			tobjVal.AddMember("AudioSwitch", _streamMobilePm[itmpChn].AudioSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("Audiotype", _streamMobilePm[itmpChn].Audiotype, jsonDoc.GetAllocator());
			tobjVal.AddMember("AudioBitRate", _streamMobilePm[itmpChn].AudioBitRate, jsonDoc.GetAllocator());
			tobjVal.AddMember("ProfileLevel", _streamMobilePm[itmpChn].ProfileLevel, jsonDoc.GetAllocator());
			tobjVal.AddMember("govLenght", _streamMobilePm[itmpChn].govLenght, jsonDoc.GetAllocator());
			tobjVal.AddMember("UseVideoTypePlus", _streamMobilePm[itmpChn].UseVideoTypePlus, jsonDoc.GetAllocator());
			Add2roiPmMember("RoiParam", jsonDoc, tobjVal, _streamMobilePm[itmpChn].RoiParam, \
				sizeof(_streamMobilePm[itmpChn].RoiParam)/sizeof(_streamMobilePm[itmpChn].RoiParam[0]));
			
			jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		}
		

		return true;
	}
	
	bool MobileStreamParam_Base::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
		RS_S32 i = 0;
		RS_S32 res_flag = -1;
		RS_S32 chn = 0;
		RS_S32 Format = 0;
		const IpcSysJsonPara::CameraParam_t* pCamera = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::MainStreamParam_t* pMainStreamCamera = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);

		for(chn = 0; chn < MAX_CHN_NUM; chn++)
		{
            if(pCamera[chn].FlickerCtrl == 1 )
            {
                Format = 1;
            }
            else
            {
                Format = 0;
            }

			if(_streamMobilePm[chn].VideoSwtich >= SWITCH_INVALID)
			{
			    _streamMobilePm[chn].VideoSwtich = MediaManage::IsChnSupportMobileStream(chn) ? SWITCH_ON : SWITCH_OFF;
			}
			if(_streamMobilePm[chn].VideoType >= VT_MAX)
			{
				_streamMobilePm[chn].VideoType = VT_H264;
				s8RetValue += -1;
			}
		#if 0
			if(_streamMobilePm[chn].VideoType >= VT_MAX)
			{
				_streamMobilePm[chn].VideoType = VT_H265;
				s8RetValue += -1;
			}
		#endif
			if(_streamMobilePm[chn].BitrateType >= INVAILD_BIRATE)
			{
				_streamMobilePm[chn].BitrateType = CONST_BITRATE;
				s8RetValue += -1;
			}
			if(_streamMobilePm[chn].BitrateMode > 1)
			{
				_streamMobilePm[chn].BitrateMode = 0;
				s8RetValue += -1;
			}
            unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(chn, (tvsystem_t)Format,
                                                                         (Resolution_E)pMainStreamCamera[chn].Resolution);
			if(_streamMobilePm[chn].Fps > u8MaxFps || _streamMobilePm[chn].Fps == 0)
			{
				_streamMobilePm[chn].Fps = u8MaxFps;
				s8RetValue += -1;
			}
			if(_streamMobilePm[chn].CustomBitrate > 1536 || _streamMobilePm[chn].CustomBitrate == 0)
			{
				_streamMobilePm[chn].CustomBitrate = 256;
				s8RetValue += -1;
			}
			if(_streamMobilePm[chn].govLenght > 30 || _streamMobilePm[chn].govLenght < 1)
			{
				_streamMobilePm[chn].govLenght  = 15;
				s8RetValue += -1;
			}

#ifdef _SUPPORT_URMET_BITRATE_
			if(_streamMobilePm[chn].Bitrate > SUB_BITRATE_2048k)
			{
				_streamMobilePm[chn].Bitrate = SUB_BITRATE_256k;
				s8RetValue += -1;
			}
#else
			if(_streamMobilePm[chn].Bitrate > SUB_BITRATE_4096k)
			{
				_streamMobilePm[chn].Bitrate = SUB_BITRATE_256k;
				s8RetValue += -1;
			}
#endif

			res_flag = -1;
            for (const auto &pair : SensorManage::Instance()->GetResList(chn, MENC_TYPE_MOBILESTREAM))
            {
                if (_streamMobilePm[chn].Resolution == pair)
				{
					res_flag = 0;
					break;
				}
            }
			if(res_flag < 0)
			{
				_streamMobilePm[chn].Resolution = SensorManage::Instance()->GetMaxRes(chn, MENC_TYPE_MOBILESTREAM);
				s8RetValue += -1;
			}
			if(_streamMobilePm[chn].VideoQuality > 5)
			{
				_streamMobilePm[chn].VideoQuality = 3;
				s8RetValue += -1;
			}
			if(_streamMobilePm[chn].IFrameInterval > 4 * _streamMobilePm[chn].Fps || _streamMobilePm[chn].IFrameInterval == 0)
			{
				_streamMobilePm[chn].IFrameInterval = DEFAULT_FRAME_NUM;
				s8RetValue += -1;
			}
			if(_streamMobilePm[chn].AudioSwitch >= SWITCH_INVALID)
			{
				_streamMobilePm[chn].AudioSwitch = SWITCH_ON;
				s8RetValue += -1;
			}
			if(_streamMobilePm[chn].VideoType == VT_H265)
			{
				if(_streamMobilePm[chn].ProfileLevel != PL_MAINPROFILE)
				{
					_streamMobilePm[chn].ProfileLevel = PL_MAINPROFILE;
					s8RetValue += -1;
				}
			}
			else
			{
				if(_streamMobilePm[chn].ProfileLevel > PL_HIGHPROFILE)
				{
					_streamMobilePm[chn].ProfileLevel = PL_BASELINE;
					s8RetValue += -1;
				}
			}
			for(RS_S32 i = 0;i < 8;i++)
			{
				if(_streamMobilePm[chn].RoiParam[i].RoiSwitch >= SWITCH_INVALID)
				{
					_streamMobilePm[chn].RoiParam[i].RoiSwitch = SWITCH_OFF;
					s8RetValue += -1;
				}
				if(_streamMobilePm[chn].RoiParam[i].RoiIndex != i)
				{
					_streamMobilePm[chn].RoiParam[i].RoiIndex = i;
					s8RetValue += -1;
				}
				if(_streamMobilePm[chn].RoiParam[i].IsAbsQp > 1)
				{
					_streamMobilePm[chn].RoiParam[i].IsAbsQp = 0;
					s8RetValue += -1;
				}
				if(_streamMobilePm[chn].RoiParam[i].ROILevel > 6 || _streamMobilePm[chn].RoiParam[i].ROILevel == 0)
				{
					_streamMobilePm[chn].RoiParam[i].ROILevel = 3;
					s8RetValue += -1;
				}

				if(_streamMobilePm[chn].RoiParam[i].ROIBgFrameRate >= _streamMobilePm[chn].Fps)
				{
					_streamMobilePm[chn].RoiParam[i].ROIBgFrameRate = (_streamMobilePm[chn].Fps == 1) ? _streamMobilePm[chn].Fps : _streamMobilePm[chn].Fps - 1;
					s8RetValue += -1;
				}
				
				if(_streamMobilePm[chn].RoiParam[i].Rect.Width > 704)
				{
					_streamMobilePm[chn].RoiParam[i].Rect.Width = 0;
					s8RetValue += -1;
				}
				if(_streamMobilePm[chn].RoiParam[i].Rect.Height > 576)
				{
					_streamMobilePm[chn].RoiParam[i].Rect.Height = 0;
					s8RetValue += -1;
				}
				if(_streamMobilePm[chn].RoiParam[i].Rect.X > 704 - _streamMobilePm[chn].RoiParam[i].Rect.Width)
				{
					_streamMobilePm[chn].RoiParam[i].Rect.X = 0;
					s8RetValue += -1;
				}
				if(_streamMobilePm[chn].RoiParam[i].Rect.Y > 576 - _streamMobilePm[chn].RoiParam[i].Rect.Height)
				{
					_streamMobilePm[chn].RoiParam[i].Rect.Y = 0;
					s8RetValue += -1;
				}
			}
		}
	
	
		return s8RetValue < 0 ? false:true;
	}
	void MobileStreamParam_Base::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_streamMobilePm), _streamMobilePm, sizeof(_streamMobilePm));
	}
	void MobileStreamParam_Base::SetParamStructData(void *param, unsigned char bit)
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
			for(int i = 0; i < MAX_CHN_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_streamMobilePm[i], sizeof(_streamMobilePm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_streamMobilePm, sizeof(_streamMobilePm), param, sizeof(_streamMobilePm));
		}
	}
	void *MobileStreamParam_Base::GetParamStructPtr()
	{
		return (void *)_streamMobilePm;
	}

	bool MobileStreamParam_Base::GetParamDataIsArray()	{return true;}	
	
	void *MobileStreamParam_Base::NewParamStructPtr()
	{
		unsigned int tsz = 0;

		MobileStreamParam_t *pm = new MobileStreamParam_t[MAX_CHN_NUM];
		tsz = sizeof(MobileStreamParam_t)*MAX_CHN_NUM;
		rs_memcpy_s(pm, tsz, _streamMobilePm, tsz);

		return (void *)pm;
	}	
/****************************MobileStreamParam_Base end**************************/

/****************************MobileStreamParam_Data start**************************/

	#ifdef _SUPPORT_CUSTOM_CONFIG_
	bool MobileStreamParam_Data::SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn)
	{
		const FuncSwitch_t* pstFuncSwitch = IpcJParmManage::Instance().getFuncSwitch();
		
		for(RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(!CHK_BIT_BYTE(&chn, i))
			{
				continue;
			}

			if(CustomConfig::Instance()->chkCustomparamMap(MobileStreamParam_t_VideoType_E))
				_streamMobilePm[i].VideoType = pstCustomDefparam->MobileStreamParam_t_VideoType;
			if(CustomConfig::Instance()->chkCustomparamMap(Func_Shield_H265_E) && CustomConfig::Instance()->chkCustomparamMap(MobileStreamParam_t_VideoType_E))
			{	
				if(pstCustomDefparam->Func_Shield_H265 == 1 && pstCustomDefparam->MobileStreamParam_t_VideoType == VT_H265)
				{
					_streamMobilePm[i].VideoType = VT_H264;
				}
			}
		#ifndef _SUPPORT_URMET_BITRATE_
			if(CustomConfig::Instance()->chkCustomparamMap(MobileStreamParam_t_Resolution_E))
			{
				if(pstCustomDefparam->MobileStreamParam_t_Resolution < RES_MAX)
				{	
					_streamMobilePm[i].Resolution     = pstCustomDefparam->MobileStreamParam_t_Resolution;
				}
			}
			if(CustomConfig::Instance()->chkCustomparamMap(MobileStreamParam_t_Bitrate_E))
				_streamMobilePm[i].Bitrate 		= pstCustomDefparam->MobileStreamParam_t_Bitrate;
			if(CustomConfig::Instance()->chkCustomparamMap(MobileStreamParam_t_CustomBitrate_E))
				_streamMobilePm[i].CustomBitrate	= pstCustomDefparam->MobileStreamParam_t_CustomBitrate;
			if(CustomConfig::Instance()->chkCustomparamMap(MobileStreamParam_t_Fps_E))
			{
				if(pstCustomDefparam->MobileStreamParam_t_Fps != 0)
				{
					_streamMobilePm[i].Fps 		    = pstCustomDefparam->MobileStreamParam_t_Fps;
				}
			}
		#else
		#if defined(SUPPORT_VE_VIRTUAL_I)
			_streamMobilePm[i].UseVideoTypePlus = 1;
		#endif
			if(pstFuncSwitch->IPC4KEnable == RS_TRUE)
			{
				_streamMobilePm[i].Resolution     = RES_QVGA;
				_streamMobilePm[i].Bitrate 		= SUB_BITRATE_128k;
				_streamMobilePm[i].CustomBitrate	= 128;
				_streamMobilePm[i].Fps 		    = 3;
			}
			else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OS05A20)
			{
				_streamMobilePm[i].Resolution     = RES_VGA;
				_streamMobilePm[i].Bitrate 		= SUB_BITRATE_256k;
				_streamMobilePm[i].CustomBitrate	= 256;
				_streamMobilePm[i].Fps 		    = 3;
			}
			else
			{
				if(CustomConfig::Instance()->chkCustomparamMap(MobileStreamParam_t_Resolution_E))
				{
					if(pstCustomDefparam->MobileStreamParam_t_Resolution < RES_MAX)
					{	
						_streamMobilePm[i].Resolution     = pstCustomDefparam->MobileStreamParam_t_Resolution;
					}
				}
				if(CustomConfig::Instance()->chkCustomparamMap(MobileStreamParam_t_Bitrate_E))
					_streamMobilePm[i].Bitrate 		= pstCustomDefparam->MobileStreamParam_t_Bitrate;
				if(CustomConfig::Instance()->chkCustomparamMap(MobileStreamParam_t_CustomBitrate_E))
					_streamMobilePm[i].CustomBitrate	= pstCustomDefparam->MobileStreamParam_t_CustomBitrate;
				if(CustomConfig::Instance()->chkCustomparamMap(MobileStreamParam_t_Fps_E))
					if(pstCustomDefparam->MobileStreamParam_t_Fps != 0)
					{
						_streamMobilePm[i].Fps 		    = pstCustomDefparam->MobileStreamParam_t_Fps;
					}
			}		
		#endif
			if(CustomConfig::Instance()->chkCustomparamMap(MobileStreamParam_t_VideoSwtich_E))
				_streamMobilePm[i].VideoSwtich = pstCustomDefparam->MobileStreamParam_t_VideoSwtich;
			if(CustomConfig::Instance()->chkCustomparamMap(MobileStreamParam_t_BitrateType_E))
				_streamMobilePm[i].BitrateType    = pstCustomDefparam->MobileStreamParam_t_BitrateType;
			if(CustomConfig::Instance()->chkCustomparamMap(MobileStreamParam_t_ProfileLevel_E))
				_streamMobilePm[i].ProfileLevel   = pstCustomDefparam->MobileStreamParam_t_ProfileLevel;
			if(CustomConfig::Instance()->chkCustomparamMap(MobileStreamParam_t_VideoQuality_E))
				_streamMobilePm[i].VideoQuality	= pstCustomDefparam->MobileStreamParam_t_VideoQuality;
			if(CustomConfig::Instance()->chkCustomparamMap(MobileStreamParam_t_AudioSwitch_E))
				_streamMobilePm[i].AudioSwitch	= pstCustomDefparam->MobileStreamParam_t_AudioSwitch;
			if(CustomConfig::Instance()->chkCustomparamMap(MobileStreamParam_t_IFrameInterval_E))
			{	
				if(pstCustomDefparam->MobileStreamParam_t_IFrameInterval == 0)
				{
					_streamMobilePm[i].IFrameInterval 	= _streamMobilePm[i].Fps*2;
				}
				else
				{
					_streamMobilePm[i].IFrameInterval 	= pstCustomDefparam->MobileStreamParam_t_IFrameInterval;
				}
			}
		}

		return true;
	}
	bool MobileStreamParam_Data::ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam)
	{
		RS_S8 s8RetValue = 0;
		const IpcSysJsonPara::CameraParam_t* pstCamera = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::MainStreamParam_t* pMainStream = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);

		for(RS_S32 chn = 0; chn < MAX_CHN_NUM; chn++)
		{
            RS_S32 s32Format = (pstCamera[chn].FlickerCtrl == 1) ? 1 : 0;

			if(_streamMobilePm[chn].VideoType >= VT_MAX)
			{
				_streamMobilePm[chn].VideoType = pstCustomDefparam->MobileStreamParam_t_VideoType;
				if(pstCustomDefparam->Func_Shield_H265 == 1 && pstCustomDefparam->MobileStreamParam_t_VideoType == VT_H265)
				{
					_streamMobilePm[chn].VideoType = VT_H264;
				}
				s8RetValue += -1;
			}
			
			if(_streamMobilePm[chn].VideoSwtich >= 2)
			{
				_streamMobilePm[chn].VideoSwtich = pstCustomDefparam->MobileStreamParam_t_VideoSwtich;
				s8RetValue += -1;
			}
			if(_streamMobilePm[chn].BitrateType >= INVAILD_BIRATE)
			{

				_streamMobilePm[chn].BitrateType = pstCustomDefparam->MobileStreamParam_t_BitrateType;
				s8RetValue += -1;
			}

			if(_streamMobilePm[chn].Bitrate >= SUB_BITRATE_MAX)
			{
				_streamMobilePm[chn].Bitrate = pstCustomDefparam->MobileStreamParam_t_Bitrate;
				s8RetValue += -1;
			}

			if(_streamMobilePm[chn].ProfileLevel > PL_HIGHPROFILE)
			{
				_streamMobilePm[chn].ProfileLevel = pstCustomDefparam->MobileStreamParam_t_ProfileLevel;
				s8RetValue += -1;
			}

			if(_streamMobilePm[chn].IFrameInterval > _streamMobilePm[chn].Fps * 4 || _streamMobilePm[chn].IFrameInterval < 0)
			{
				_streamMobilePm[chn].IFrameInterval = pstCustomDefparam->MobileStreamParam_t_IFrameInterval;
				s8RetValue += -1;
			}

			if(_streamMobilePm[chn].CustomBitrate > 1536 || _streamMobilePm[chn].CustomBitrate < 8)
			{
				_streamMobilePm[chn].CustomBitrate = pstCustomDefparam->MobileStreamParam_t_CustomBitrate;
				s8RetValue += -1;
			}

			if(_streamMobilePm[chn].VideoQuality > 5)
			{
				_streamMobilePm[chn].VideoQuality = pstCustomDefparam->MobileStreamParam_t_VideoQuality;
				s8RetValue += -1;
			}

			if(_streamMobilePm[chn].AudioSwitch > 1)
			{
				_streamMobilePm[chn].AudioSwitch = pstCustomDefparam->MobileStreamParam_t_AudioSwitch;
			}

            unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(chn, (tvsystem_t)s32Format,
                                                                         (Resolution_E)pMainStream[chn].Resolution);
			if(_streamMobilePm[chn].Fps > u8MaxFps || _streamMobilePm[chn].Fps == 0)
			{
				if(pstCustomDefparam->MobileStreamParam_t_Fps > 0)
				{
					_streamMobilePm[chn].Fps = pstCustomDefparam->MobileStreamParam_t_Fps;
				}
				else
				{
					_streamMobilePm[chn].Fps = pstCustomDefparam->MobileStreamParam_t_Fps;
				}
				s8RetValue += -1;
			}

			int res_flag = -1;
            for (const auto &pair : SensorManage::Instance()->GetResList(chn, MENC_TYPE_MOBILESTREAM))
            {
                if (_streamMobilePm[chn].Resolution == pair)
				{
					res_flag = 0;
					break;
				}
            }
			if(res_flag < 0)
			{
				_streamMobilePm[chn].Resolution = pstCustomDefparam->MobileStreamParam_t_Resolution;
				s8RetValue += -1;
			}
		}
		
		return true;
	}
	#endif

	bool MobileStreamParam_Data::SetChannelDefaultParam(void* param, RS_U8 i)
	{
		MobileStreamParam_t* temp_param = (MobileStreamParam_t *)param;
		
		const IpcSysJsonPara::CameraParam_t* pstCamera = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		const IpcSysJsonPara::MainStreamParam_t* pMainStream = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);

		rs_memset_s(&temp_param[i], sizeof(MobileStreamParam_t), 0, sizeof(MobileStreamParam_t));
	#if defined(_SUPPORT_DSENSOR_)//double sensor lwl
		temp_param[i].VideoSwtich = SWITCH_OFF;
	#elif defined(_SUPPORT_THERMAL_) && defined(__PLATFORM_NT9852X__)   
		if (i >= MAX_OPTICAL_CHN_NUM)
		{
			temp_param[i].VideoSwtich = SWITCH_OFF;
		}
		else
		{
			temp_param[i].VideoSwtich = SWITCH_ON;
		}
	#else
		temp_param[i].VideoSwtich = SWITCH_ON;
	#endif
		temp_param[i].VideoType = VT_H265;
		temp_param[i].BitrateType = CONST_BITRATE;
		temp_param[i].BitrateMode = 0;
	#if defined (__PLATFORM_MTK_MSC329Q__)
		temp_param[i].Bitrate = SUB_BITRATE_256k;
		temp_param[i].CustomBitrate = 256;
	#else
		temp_param[i].Bitrate = SUB_BITRATE_512k;
		temp_param[i].CustomBitrate = 512;
	#endif
		if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_IMX326_5M) &&
            (IpcJParmManage::Instance().getFuncSwitch()->FishEyeResolutionEnable))
		{
			temp_param[i].Resolution = RES_FE_480;
		}
		else if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_9M) &&
                (IpcJParmManage::Instance().getFuncSwitch()->FishEyeResolutionEnable))
		{
			if(pMainStream[i].Resolution == RES_3840_3000)
				temp_param[i].Resolution = RES_VGA;
			else
				temp_param[i].Resolution = RES_FE_480;
			
			temp_param[i].Bitrate = SUB_BITRATE_512k;
			temp_param[i].CustomBitrate = 512;
		}
		else if (IpcJParmManage::Instance().getFuncSwitch()->FishEyeEnable == RS_TRUE)
		{
			temp_param[i].Resolution = RES_FE_512;
		}
		else if (IpcJParmManage::Instance().getFuncSwitch()->IPC4KEnable == RS_TRUE)
		{
			temp_param[i].Resolution = RES_VGA;
		}
		else
		{
		#ifdef __PLATFORM_MTK_SSC327DE__
			temp_param[i].Resolution = RES_QVGA;
			temp_param[i].Bitrate = SUB_BITRATE_256k;
			temp_param[i].CustomBitrate = 256;
		#else
			temp_param[i].Resolution = RES_VGA;
		#endif
		}
	
	#if defined(__PLATFORM_MTK_SSC327DE__)
		if((IpcJParmManage::Instance().getFuncSwitch()->NTSCFormat == RS_TRUE) && (pstCamera[i].FlickerCtrl == 1))
		{
			temp_param[i].Fps = (ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC5235) ? 20 : 30;
		}
		else
		{
			temp_param[i].Fps = (ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC5235) ? 20 : 25;
		}		
	#elif defined(__PLATFORM_MTK_SSC339G__)
		if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_9M) &&
            (IpcJParmManage::Instance().getFuncSwitch()->FishEyeResolutionEnable))
			{
				temp_param[i].Fps = 15;
			}
			else
			{
				temp_param[i].Fps = (ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_IMX335) ? 10 : 30;
			}
	#else
		tvsystem_t eFormat = TS_PAL;

		if ((IpcJParmManage::Instance().getFuncSwitch()->NTSCFormat == RS_TRUE) && ((pstCamera[i].FlickerCtrl == 1)))
		{
			eFormat = TS_NTSC;
		}

		if (ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_12M) // wy
		{
			temp_param[i].Fps = SensorManage::Instance()->GetMaxFps(i, eFormat, RES_12M);
		}
#ifdef __PLATFORM_NT9852X__
		else if (ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SP8235)
		{
			temp_param[i].Fps = SensorManage::Instance()->GetMaxFps(i, eFormat, RES_4512_2512);
		}
#endif
#ifdef _SDK_SC338Q_64M_
		else if (ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC8238_4K ||
					ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OS08C10)
		{
			temp_param[i].Fps = SensorManage::Instance()->GetMaxFps(i, eFormat, RES_4K);
		}
#endif
#ifdef _SUPPORT_THERMAL_
		else if (ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_RTD)
		{
			temp_param[i].Fps = SensorManage::Instance()->GetMaxFps(i, eFormat, RES_VGA);
		}
#endif
#if defined(_SDK_NT98528_)
		else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC8238_4K) //hdp
		{
			temp_param[i].Fps = SensorManage::Instance()->GetMaxFps(i, eFormat, RES_12M);
		}
		else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OS08C10)
		{
			temp_param[i].Fps = SensorManage::Instance()->GetMaxFps(i, eFormat, RES_4K);
		}
#endif
		else
		{
			temp_param[i].Fps = eFormat == TS_NTSC ? 30 : 25;
		}
		
#endif
#if defined(__PLATFORM_NT9852X__) // chao guang jiao:98529
		if(IpcJParmManage::Instance().getFuncSwitch()->CGJFlag)
		{
			temp_param[i].Fps = 20;
		}
#endif
		temp_param[i].VideoQuality = 5;
		temp_param[i].IFrameInterval = temp_param[i].Fps * 2;
		temp_param[i].Audiotype = AT_G711A;
		temp_param[i].AudioBitRate = AudioBR_64k;
#if defined (__PLATFORM_MTK_MSC329Q__)
		temp_param[i].AudioSwitch = SWITCH_OFF;
#else
            if (IpcJParmManage::Instance().getFuncSwitch()->DualTalkEnable == RS_TRUE || IpcJParmManage::Instance().getFuncSwitch()->AudioShowFlag == RS_TRUE ||
                ProductType::Instance()->GetFuncsFormProductType()->AudioShowFlag == RS_TRUE)
            {
                temp_param[i].AudioSwitch = SWITCH_ON;
            }
            else
            {
                temp_param[i].AudioSwitch = SWITCH_OFF;
            }
	#endif
		if (temp_param[i].VideoType == VT_H264)
		{
			temp_param[i].ProfileLevel = PL_BASELINE;
		}
		else
		{
			temp_param[i].ProfileLevel = PL_MAINPROFILE;
		}
		
		temp_param[i].UseVideoTypePlus = 0;

		return true;
	}
		
	bool MobileStreamParam_Data::SetDefaultParam()
	{
		rs_memset_s(_streamMobilePm, sizeof(_streamMobilePm), 0, sizeof(_streamMobilePm));
		
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			SetChannelDefaultParam(static_cast<void*>(_streamMobilePm), i);
		}
		return true;
	}

	bool MobileStreamParam_Data::SetDefaultParam(unsigned char chn)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(i != chn)
			{
				continue;
			}
			SetChannelDefaultParam(static_cast<void*>(_streamMobilePm), i);
		}
		return true;
	}

	void MobileStreamParam_Data::GetParamStructDefaultData(void *param)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			SetChannelDefaultParam(param, i);
		}
		return ;
	}
/****************************MobileStreamParam_Data end**************************/

/****************************FourthStreamParam_Data start**************************/
	bool FourthStreamParam_Data::SetChannelDefaultParam(void* param, RS_U8 i)
	{
		MobileStreamParam_t* temp_param = (MobileStreamParam_t *)param;
		
		rs_memset_s(&temp_param[i], sizeof(MobileStreamParam_t), 0, sizeof(MobileStreamParam_t));
		temp_param[i].VideoSwtich = SWITCH_ON;
		temp_param[i].VideoType = VT_H264;
		temp_param[i].BitrateType = CONST_BITRATE;
		temp_param[i].BitrateMode = 0;
	#if defined (__PLATFORM_MTK_MSC329Q__)
		temp_param[i].Bitrate = SUB_BITRATE_256k;
		temp_param[i].CustomBitrate = 256;
	#else
		temp_param[i].Bitrate = SUB_BITRATE_512k;
		temp_param[i].CustomBitrate = 512;
	#endif
		temp_param[i].Fps = 10;
		temp_param[i].VideoQuality = 5;
		temp_param[i].IFrameInterval = temp_param[i].Fps * 2;
		temp_param[i].Audiotype = AT_G711A;
		temp_param[i].AudioBitRate = AudioBR_64k;
	#if defined (__PLATFORM_MTK_MSC329Q__)
		temp_param[i].AudioSwitch = SWITCH_OFF;
	#else
		if (IpcJParmManage::Instance().getFuncSwitch()->DualTalkEnable == RS_TRUE || IpcJParmManage::Instance().getFuncSwitch()->AudioShowFlag == RS_TRUE ||\
			ProductType::Instance()->GetFuncsFormProductType()->AudioShowFlag == RS_TRUE)
		{
			temp_param[i].AudioSwitch = SWITCH_ON;
		}
		else
		{
			temp_param[i].AudioSwitch = SWITCH_OFF;
		}
	#endif
		if (temp_param[i].VideoType == VT_H264)
		{
			temp_param[i].ProfileLevel = PL_BASELINE;
		}
		else
		{
			temp_param[i].ProfileLevel = PL_MAINPROFILE;
		}
		if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_IMX326_5M) &&
            (IpcJParmManage::Instance().getFuncSwitch()->FishEyeResolutionEnable))
		{
			temp_param[i].Resolution = RES_FE_480;
		}
		else if (IpcJParmManage::Instance().getFuncSwitch()->FishEyeEnable == RS_TRUE)
		{
			temp_param[i].Resolution = RES_FE_512;
		}
		else if (IpcJParmManage::Instance().getFuncSwitch()->IPC4KEnable == RS_TRUE)
		{
			temp_param[i].Resolution = RES_VGA;
		}
		else
		{
			temp_param[i].Resolution = RES_VGA;
		}
		temp_param[i].UseVideoTypePlus = 0;

		return true;
	}
		
	bool FourthStreamParam_Data::SetDefaultParam()
	{
		rs_memset_s(_streamMobilePm, sizeof(_streamMobilePm), 0, sizeof(_streamMobilePm));
		
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			SetChannelDefaultParam(static_cast<void*>(_streamMobilePm), i);
		}
		return true;
	}

	bool FourthStreamParam_Data::SetDefaultParam(unsigned char chn)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(i != chn)
			{
				continue;
			}
			SetChannelDefaultParam(static_cast<void*>(_streamMobilePm), i);
		}
		return true;
	}

	void FourthStreamParam_Data::GetParamStructDefaultData(void *param)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			SetChannelDefaultParam(param, i);
		}
		return ;
	}

/****************************FourthStreamParam_Data end**************************/

/****************************CutAreaStream_Data start**************************/
	CutAreaStream_Data::CutAreaStream_Data():JsonparamBase(TYPE_STREAM_AREA)
	{
		rs_memset_s(_streamCutPm, sizeof(_streamCutPm), 0, sizeof(_streamCutPm));
	}
	bool CutAreaStream_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
	
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn < MAX_CHN_NUM)
				{			
					Getdata4json_int("x", tMainVal, _streamCutPm[itmpChn].x);
					Getdata4json_int("y", tMainVal, _streamCutPm[itmpChn].y);
					Getdata4json_int("w", tMainVal, _streamCutPm[itmpChn].w);
					Getdata4json_int("h", tMainVal, _streamCutPm[itmpChn].h);
					Getdata4json_int("areaSwitch", tMainVal, _streamCutPm[itmpChn].areaSwitch);
									
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	
	bool CutAreaStream_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		int itmpChn = 0;
		for(; itmpChn < MAX_CHN_NUM; itmpChn++)
		{
			hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("x", _streamCutPm[itmpChn].x, jsonDoc.GetAllocator());
			tobjVal.AddMember("y", _streamCutPm[itmpChn].y, jsonDoc.GetAllocator());
			tobjVal.AddMember("w", _streamCutPm[itmpChn].w, jsonDoc.GetAllocator());
			tobjVal.AddMember("h", _streamCutPm[itmpChn].h, jsonDoc.GetAllocator());
			tobjVal.AddMember("areaSwitch", _streamCutPm[itmpChn].areaSwitch, jsonDoc.GetAllocator());
			
			jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		}
		

		return true;
	}
	
	bool CutAreaStream_Data::SetDefaultParam()
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			_streamCutPm[i].x = 128;
			_streamCutPm[i].y = 128;
			_streamCutPm[i].w = 320;
			_streamCutPm[i].h = 240;
			_streamCutPm[i].areaSwitch = 0;
		}
		
		return true;
	}
	bool CutAreaStream_Data::SetDefaultParam(unsigned char chn)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(i != chn)
			{
				continue;
			}
			_streamCutPm[i].x = 128;
			_streamCutPm[i].y = 128;
			_streamCutPm[i].w = 320;
			_streamCutPm[i].h = 240;
			_streamCutPm[i].areaSwitch = 0;
		}
		
		return true;
	}
	bool CutAreaStream_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;

		if(_streamCutPm->areaSwitch >= SWITCH_INVALID)
		{
			_streamCutPm->areaSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}

		if(_streamCutPm->x < 0)
		{
			_streamCutPm->x = 128;
			s8RetValue += -1;
		}

		if(_streamCutPm->y < 0)
		{
			_streamCutPm->y = 128;
			s8RetValue += -1;
		}

		if(_streamCutPm->w < 320)
		{
			_streamCutPm->w = 320;
			s8RetValue += -1;
		}

		if(_streamCutPm->h < 240)
		{
			_streamCutPm->h = 240;
			s8RetValue += -1;
		}

		return s8RetValue < 0 ? false:true;
	}
	
	void CutAreaStream_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_streamCutPm), _streamCutPm, sizeof(_streamCutPm));
	}
	void CutAreaStream_Data::SetParamStructData(void *param, unsigned char bit)
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
			for(int i = 0; i < MAX_CHN_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_streamCutPm[i], sizeof(_streamCutPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_streamCutPm, sizeof(_streamCutPm), param, sizeof(_streamCutPm));
		}
	}
	void *CutAreaStream_Data::GetParamStructPtr()
	{
		return (void *)_streamCutPm;
	}

	bool CutAreaStream_Data::GetParamDataIsArray()	{return true;}	
	
	void *CutAreaStream_Data::NewParamStructPtr()	
	{
		unsigned int tsz = 0;

		CutAreaStream_t *pm = new CutAreaStream_t[MAX_CHN_NUM];
		tsz = sizeof(CutAreaStream_t)*MAX_CHN_NUM;
		rs_memcpy_s(pm, tsz, _streamCutPm, tsz);

		return (void *)pm;
	}	

/****************************CutAreaStream_Data end**************************/

}

