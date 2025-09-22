#include "json_record_param.h"
#include "json_param_manage.h"
#include "json_param_class.h"

namespace IpcSysJsonPara
{
	/*********************RecGeneralParam_Data start****************************/
	RecGeneralParam_Data::RecGeneralParam_Data():JsonparamBase(TYPE_RECORD_GENERAL)
	{
		rs_memset_s(_recGeneralPm, sizeof(_recGeneralPm), 0, sizeof(_recGeneralPm));
	}
	
	bool RecGeneralParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("ChnSwitch", tMainVal, _recGeneralPm[itmpChn].ChnSwitch);
					Getdata4json_int("PreRecSwitch", tMainVal, _recGeneralPm[itmpChn].PreRecSwitch);
					Getdata4json_int("RecStreamMode", tMainVal, _recGeneralPm[itmpChn].RecStreamMode);	
					Getdata4json_int("OffLineRecSwitch", tMainVal, _recGeneralPm[itmpChn].OffLineRecSwitch);					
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
	
	bool RecGeneralParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		int itmpChn = 0;
		for(; itmpChn < MAX_CHN_NUM; itmpChn++)
		{
			hl::json::Value tobjVal(hl::json::kObjectType);
			tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("ChnSwitch", _recGeneralPm[itmpChn].ChnSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("PreRecSwitch", _recGeneralPm[itmpChn].PreRecSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("RecStreamMode", _recGeneralPm[itmpChn].RecStreamMode, jsonDoc.GetAllocator());
			tobjVal.AddMember("OffLineRecSwitch", _recGeneralPm[itmpChn].OffLineRecSwitch, jsonDoc.GetAllocator());
			
			jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		}
		
		return true;
	}
	
	bool RecGeneralParam_Data::SetDefaultParam()
	{
		rs_memset_s(_recGeneralPm, sizeof(_recGeneralPm), 0, sizeof(_recGeneralPm));
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			_recGeneralPm[i].ChnSwitch = SWITCH_ON;
			_recGeneralPm[i].PreRecSwitch = SWITCH_ON;
			_recGeneralPm[i].OffLineRecSwitch = SWITCH_OFF;
			//_recGeneralPm[i].RecordMode = 0;
			//_recGeneralPm[i].RecordState = 0;
			_recGeneralPm[i].RecStreamMode = 0;
		}
		return true;
	}

	bool RecGeneralParam_Data::SetDefaultParam(unsigned char chn)
	{	
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(i != chn)
			{
				continue;
			}
			rs_memset_s(&_recGeneralPm[i], sizeof(_recGeneralPm[i]), 0, sizeof(_recGeneralPm[i]));
			_recGeneralPm[i].ChnSwitch = SWITCH_ON;
			_recGeneralPm[i].PreRecSwitch = SWITCH_ON;
			_recGeneralPm[i].OffLineRecSwitch = SWITCH_OFF;
			//_recGeneralPm[i].RecordMode = 0;
			//_recGeneralPm[i].RecordState = 0;
			_recGeneralPm[i].RecStreamMode = 0;
		}
		return true;
	}
	
	bool RecGeneralParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
		RS_S32 chn = 0;
	
		for(chn = 0; chn < MAX_CHN_NUM; chn++)
		{
			if(_recGeneralPm[chn].ChnSwitch >= SWITCH_INVALID)
			{
				_recGeneralPm[chn].ChnSwitch = SWITCH_ON;
				s8RetValue += -1;
			}
			if(_recGeneralPm[chn].PreRecSwitch >= SWITCH_INVALID)
			{
				_recGeneralPm[chn].PreRecSwitch = SWITCH_ON;
				s8RetValue += -1;
			}
			if(_recGeneralPm[chn].OffLineRecSwitch >= SWITCH_INVALID)
			{
				_recGeneralPm[chn].OffLineRecSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			//if(_recGeneralPm[chn].RecordState > 1)
			//{
			//	_recGeneralPm[chn].RecordState = 0;
			//	s8RetValue += -1;
			//}
			//if(_recGeneralPm[chn].RecordMode > 1)
			//{
			//	_recGeneralPm[chn].RecordMode = 0;
			//	s8RetValue += -1;
			//}
			if(_recGeneralPm[chn].RecStreamMode > 1)
			{
				_recGeneralPm[chn].RecStreamMode = 0;
				s8RetValue += -1;
			}
		}
	
		return s8RetValue < 0 ? false:true;
	}
	
	void RecGeneralParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_recGeneralPm), _recGeneralPm, sizeof(_recGeneralPm));
	}
	void RecGeneralParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
			for(int i = 0; i < MAX_CHN_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_recGeneralPm[i], sizeof(_recGeneralPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_recGeneralPm, sizeof(_recGeneralPm), param, sizeof(_recGeneralPm));
		}
	}
	void *RecGeneralParam_Data::GetParamStructPtr()
	{
		return (void*)_recGeneralPm;
	}

	bool RecGeneralParam_Data::GetParamDataIsArray()	{	return true;}
	
	void *RecGeneralParam_Data::NewParamStructPtr()
	{
		unsigned int tsz = 0;

		RecGeneralParam_t *pm = new RecGeneralParam_t[MAX_CHN_NUM];
		tsz = sizeof(RecGeneralParam_t)*MAX_CHN_NUM;
		rs_memcpy_s(pm, tsz, _recGeneralPm, tsz);
		return (void *)pm;
	}

/*********************RecGeneralParam_Data end****************************/

/*********************RecColorParam_Base start**************************/
	bool ColorParam_Base::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("Hue", tMainVal, _colorPm[itmpChn].Hue);
					Getdata4json_int("Bright", tMainVal, _colorPm[itmpChn].Bright);
					Getdata4json_int("Contrast", tMainVal, _colorPm[itmpChn].Contrast);	
					Getdata4json_int("Saturation", tMainVal, _colorPm[itmpChn].Saturation);
					Getdata4json_int("Sharpness", tMainVal, _colorPm[itmpChn].Sharpness);
					Getdata4json_int("Palette", tMainVal, _colorPm[itmpChn].Palette);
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
	
	bool ColorParam_Base::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		int itmpChn = 0;
		for(; itmpChn < MAX_CHN_NUM; itmpChn++)
		{
			hl::json::Value tobjVal(hl::json::kObjectType);
			tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("Hue", _colorPm[itmpChn].Hue, jsonDoc.GetAllocator());
			tobjVal.AddMember("Bright", _colorPm[itmpChn].Bright, jsonDoc.GetAllocator());
			tobjVal.AddMember("Contrast", _colorPm[itmpChn].Contrast, jsonDoc.GetAllocator());
			tobjVal.AddMember("Saturation", _colorPm[itmpChn].Saturation, jsonDoc.GetAllocator());
			tobjVal.AddMember("Sharpness", _colorPm[itmpChn].Sharpness, jsonDoc.GetAllocator());
			tobjVal.AddMember("Palette", _colorPm[itmpChn].Palette, jsonDoc.GetAllocator());		
			
			jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		}
		
		return true;
	}
	
	bool ColorParam_Base::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
		RS_S32 chn = 0;
	
		for(chn = 0; chn < MAX_CHN_NUM; chn++)
		{
			if(_colorPm[chn].Hue > 256)
			{
				_colorPm[chn].Hue = 128;
				s8RetValue += -1;
			}
			if(_colorPm[chn].Bright > 256)
			{
				_colorPm[chn].Bright = 128;
				s8RetValue += -1;
			}
			if(_colorPm[chn].Contrast > 256)
			{
				_colorPm[chn].Contrast = 128;
				s8RetValue += -1;
			}
			if(_colorPm[chn].Saturation > 256)
			{
				_colorPm[chn].Saturation = 128;
				s8RetValue += -1;
			}
			if(_colorPm[chn].Sharpness > 256)
			{
				_colorPm[chn].Sharpness = 128;
				s8RetValue += -1;
			}
			if(_colorPm[chn].Palette > 14)
			{
				_colorPm[chn].Palette = 0;
				s8RetValue += -1;
			}
		}
	
		return s8RetValue < 0 ? false:true;
	}
	
	void ColorParam_Base::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_colorPm), _colorPm, sizeof(_colorPm));
	}
	void ColorParam_Base::SetParamStructData(void *param, unsigned char bit)
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
			for(int i = 0; i < MAX_CHN_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_colorPm[i], sizeof(_colorPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_colorPm, sizeof(_colorPm), param, sizeof(_colorPm));
		}
	}
	void *ColorParam_Base::GetParamStructPtr()
	{
		return (void*)_colorPm;
	}

	bool ColorParam_Base::GetParamDataIsArray()	{	return true;}	
	
	void *ColorParam_Base::NewParamStructPtr()
	{
		unsigned int tsz = 0;

		ColorParam_t *pm = new ColorParam_t[MAX_CHN_NUM];
		tsz = sizeof(ColorParam_t)*MAX_CHN_NUM;
		rs_memcpy_s(pm, tsz, _colorPm, tsz);

		return (void *)pm;
	}
/*********************RecColorParam_Base end****************************/

/*********************RecColorParam_Data start***********************/ 
	bool ColorParam_Data::SetDefaultParam(unsigned char chn)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(i != chn)
			{
				continue;
			}
			_colorPm[i].Bright = 128;
			_colorPm[i].Contrast = 128;
			_colorPm[i].Hue = 128;
			_colorPm[i].Saturation = 128;
			_colorPm[i].Sharpness = 128;
			_colorPm[i].Palette = 0;
		}
		return true;
	}
	bool ColorParam_Data::SetDefaultParam()
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			_colorPm[i].Bright = 128;
			_colorPm[i].Contrast = 128;
			_colorPm[i].Hue = 128;
			_colorPm[i].Saturation = 128;
			_colorPm[i].Sharpness = 128;
			_colorPm[i].Palette = 0;
		}
		return true;
	}
	#ifdef _SUPPORT_CUSTOM_CONFIG_
	bool ColorParam_Data::SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn)
	{
		for(RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(!CHK_BIT_BYTE(&chn, i))
			{
				continue;
			}
			if(CustomConfig::Instance()->chkCustomparamMap(ColorParam_t_Bright_E))
			{
				if(pstCustomDefparam->ColorParam_t_Bright != 128)
				{
					_colorPm[i].Bright = pstCustomDefparam->ColorParam_t_Bright;
				}
			}
			if(CustomConfig::Instance()->chkCustomparamMap(ColorParam_t_Contrast_E))
			{
				if(pstCustomDefparam->ColorParam_t_Contrast != 128)
				{
					_colorPm[i].Contrast = pstCustomDefparam->ColorParam_t_Contrast;
				}
			}
			if(CustomConfig::Instance()->chkCustomparamMap(ColorParam_t_Hue_E))
			{
				if(pstCustomDefparam->ColorParam_t_Hue != 128)
				{
					_colorPm[i].Hue = pstCustomDefparam->ColorParam_t_Hue;
				}
			}
			if(CustomConfig::Instance()->chkCustomparamMap(ColorParam_t_Saturation_E))
			{
				if(pstCustomDefparam->ColorParam_t_Saturation != 128)
				{
					_colorPm[i].Saturation = pstCustomDefparam->ColorParam_t_Saturation;
				}
			}
			if(CustomConfig::Instance()->chkCustomparamMap(ColorParam_t_Sharpness_E))
			{
				if(pstCustomDefparam->ColorParam_t_Sharpness != 128)
				{
					_colorPm[i].Sharpness = pstCustomDefparam->ColorParam_t_Sharpness;
				}
			}
			if(CustomConfig::Instance()->chkCustomparamMap(ColorParam_t_Palette_E))
			{
				if(pstCustomDefparam->ColorParam_t_Palette != 128)
				{
					_colorPm[i].Palette = pstCustomDefparam->ColorParam_t_Palette;
				}
			}
		}
		
		return true;
	}
	bool ColorParam_Data::ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam)
	{
		RS_S8 s8RetValue = 0;
		for(RS_S32 chn = 0; chn < MAX_CHN_NUM; chn++)
		{
			if(_colorPm[chn].Hue > 256)
			{
				_colorPm[chn].Hue = pstCustomDefparam->ColorParam_t_Hue;
				s8RetValue += -1;
			}
			if(_colorPm[chn].Bright > 256)
			{
				_colorPm[chn].Bright = pstCustomDefparam->ColorParam_t_Bright;
				s8RetValue += -1;
			}
			if(_colorPm[chn].Contrast > 256)
			{
				_colorPm[chn].Contrast = pstCustomDefparam->ColorParam_t_Contrast;
				s8RetValue += -1;
			}
			if(_colorPm[chn].Saturation > 256)
			{
				_colorPm[chn].Saturation = pstCustomDefparam->ColorParam_t_Saturation;
				s8RetValue += -1;
			}
			if(_colorPm[chn].Sharpness > 256)
			{
				_colorPm[chn].Sharpness = pstCustomDefparam->ColorParam_t_Sharpness;
				s8RetValue += -1;
			}
			if(_colorPm[chn].Palette > 14)
			{
				_colorPm[chn].Palette = pstCustomDefparam->ColorParam_t_Palette;
				s8RetValue += -1;
			}
		}
		return s8RetValue < 0 ? false:true;
	}
	#endif
/*********************RecColorParam_Data end***********************/ 

/*********************RecColorParam_BlackWhite start***************/ 
	bool ColorParam_BlackWhite::SetDefaultParam()
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			_colorPm[i].Bright = 128;
			_colorPm[i].Contrast = 128;
			_colorPm[i].Hue = 128;
			_colorPm[i].Saturation = 128;
			_colorPm[i].Sharpness = 128;
		}
		return true;
	}
	bool ColorParam_BlackWhite::SetDefaultParam(unsigned char chn)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(i != chn)
			{
				continue;
			}
			_colorPm[i].Bright = 128;
			_colorPm[i].Contrast = 128;
			_colorPm[i].Hue = 128;
			_colorPm[i].Saturation = 128;
			_colorPm[i].Sharpness = 128;
		}
		return true;
	}
	#ifdef _SUPPORT_CUSTOM_CONFIG_
	bool ColorParam_BlackWhite::SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn)
	{
		for(RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(!CHK_BIT_BYTE(&chn, i))
			{
				continue;
			}
			if(CustomConfig::Instance()->chkCustomparamMap(ColorParam_t_Bright_E))
			{
				if(pstCustomDefparam->ColorParam_t_Bright != 128)
				{
					_colorPm[i].Bright = pstCustomDefparam->ColorParam_t_Bright;
				}
			}
			if(CustomConfig::Instance()->chkCustomparamMap(ColorParam_t_Contrast_E))
			{
				if(pstCustomDefparam->ColorParam_t_Contrast != 128)
				{
					_colorPm[i].Contrast = pstCustomDefparam->ColorParam_t_Contrast;
				}
			}
			if(CustomConfig::Instance()->chkCustomparamMap(ColorParam_t_Hue_E))
			{
				if(pstCustomDefparam->ColorParam_t_Hue != 128)
				{
					_colorPm[i].Hue = pstCustomDefparam->ColorParam_t_Hue;
				}
			}
			if(CustomConfig::Instance()->chkCustomparamMap(ColorParam_t_Saturation_E))
			{
				if(pstCustomDefparam->ColorParam_t_Saturation != 128)
				{
					_colorPm[i].Saturation = pstCustomDefparam->ColorParam_t_Saturation;
				}
			}
			if(CustomConfig::Instance()->chkCustomparamMap(ColorParam_t_Sharpness_E))
			{
				if(pstCustomDefparam->ColorParam_t_Sharpness != 128)
				{
					_colorPm[i].Sharpness = pstCustomDefparam->ColorParam_t_Sharpness;
				}
			}
			if(CustomConfig::Instance()->chkCustomparamMap(ColorParam_t_Palette_E))
			{
				if(pstCustomDefparam->ColorParam_t_Palette != 128)
				{
					_colorPm[i].Palette = pstCustomDefparam->ColorParam_t_Palette;
				}
			}
		}
		
		return true;
	}
	bool ColorParam_BlackWhite::ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam)
	{
		RS_S8 s8RetValue = 0;
		for(RS_S32 chn = 0; chn < MAX_CHN_NUM; chn++)
		{
			if(_colorPm[chn].Hue > 256)
			{
				_colorPm[chn].Hue = pstCustomDefparam->ColorParam_t_Hue;
				s8RetValue += -1;
			}
			if(_colorPm[chn].Bright > 256)
			{
				_colorPm[chn].Bright = pstCustomDefparam->ColorParam_t_Bright;
				s8RetValue += -1;
			}
			if(_colorPm[chn].Contrast > 256)
			{
				_colorPm[chn].Contrast = pstCustomDefparam->ColorParam_t_Contrast;
				s8RetValue += -1;
			}
			if(_colorPm[chn].Saturation > 256)
			{
				_colorPm[chn].Saturation = pstCustomDefparam->ColorParam_t_Saturation;
				s8RetValue += -1;
			}
			if(_colorPm[chn].Sharpness > 256)
			{
				_colorPm[chn].Sharpness = pstCustomDefparam->ColorParam_t_Sharpness;
				s8RetValue += -1;
			}
			if(_colorPm[chn].Palette > 14)
			{
				_colorPm[chn].Palette = pstCustomDefparam->ColorParam_t_Palette;
				s8RetValue += -1;
			}
		}

		return s8RetValue < 0 ? false:true;
	}
	#endif
/*********************RecColorParam_BlackWhite end***********************/

/*********************VolumeParam_Data start**************************/
	VolumeParam_Data::VolumeParam_Data():JsonparamBase(TYPE_RECORD_VOLUME)
	{
		rs_memset_s(&_VolunmePm, sizeof(_VolunmePm), 0, sizeof(_VolunmePm));		
	}
	
	bool VolumeParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
				if(itmpChn == 0)
				{	
					Getdata4json_int("AudioSwitch", tMainVal, _VolunmePm.AudioSwitch);
					Getdata4json_int("Audiotype", tMainVal, _VolunmePm.Audiotype);
					Getdata4json_int("AudioBitRate", tMainVal, _VolunmePm.AudioBitRate);
					Getdata4json_int("MicInVolume", tMainVal, _VolunmePm.MicInVolume);	
					Getdata4json_int("LineOutVolume", tMainVal, _VolunmePm.LineOutVolume);
					Getdata4json_int("SirenVolume", tMainVal, _VolunmePm.SirenVolume);
					Getdata4json_int("AudioIn", tMainVal, _VolunmePm.AudioIn);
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
	
	bool VolumeParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		tobjVal.AddMember("AudioSwitch", _VolunmePm.AudioSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("Audiotype", _VolunmePm.Audiotype, jsonDoc.GetAllocator());
		tobjVal.AddMember("AudioBitRate", _VolunmePm.AudioBitRate, jsonDoc.GetAllocator());
		tobjVal.AddMember("MicInVolume", _VolunmePm.MicInVolume, jsonDoc.GetAllocator());
		tobjVal.AddMember("LineOutVolume", _VolunmePm.LineOutVolume, jsonDoc.GetAllocator());
		tobjVal.AddMember("SirenVolume", _VolunmePm.SirenVolume, jsonDoc.GetAllocator());
		tobjVal.AddMember("AudioIn", _VolunmePm.AudioIn, jsonDoc.GetAllocator());
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		return true;
	}
	
	bool VolumeParam_Data::SetDefaultParam()
	{
		_VolunmePm.AudioBitRate = AudioBR_64k;
#if defined(_SDK_NT98529_) || defined(_SDK_SC30KQ_128M_) || defined(_SDK_NT98525_) || \
    defined(_SDK_SC338Q_64M_) || defined(_SDK_SC338Q_128M_) || defined(_SUPPORT_THERMAL_)
		if(IpcJParmManage::Instance().getFuncSwitch()->EnforcerLightEnable)
		{
			_VolunmePm.LineOutVolume = 9;
			_VolunmePm.MicInVolume = 9;
			_VolunmePm.SirenVolume = 9;
		}
		else
		{
			_VolunmePm.LineOutVolume = 7;
			_VolunmePm.MicInVolume = 7;
			_VolunmePm.SirenVolume = 7;
		}
#elif defined(__PLATFORM_NT9856X__)
		_VolunmePm.LineOutVolume = 10;
		_VolunmePm.MicInVolume = 7;
		_VolunmePm.SirenVolume = 7;
#else
			_VolunmePm.LineOutVolume = 7;
			_VolunmePm.MicInVolume = 7;
			_VolunmePm.SirenVolume = 7;
#endif	
	
		
		_VolunmePm.Audiotype = AT_G711A;
		
		if (IpcJParmManage::Instance().getFuncSwitch()->DualTalkEnable == RS_TRUE || IpcJParmManage::Instance().getFuncSwitch()->AudioShowFlag == RS_TRUE || ProductType::Instance()->GetFuncsFormProductType()->AudioShowFlag ==RS_TRUE)
		{
            _VolunmePm.AudioSwitch = SWITCH_ON;
        }
		else
		{
			_VolunmePm.AudioSwitch = SWITCH_OFF;
		}
		
		if (pIpcJParmManage().getFuncSwitch()->MicAndLineEnable || pIpcJParmManage().getFuncSwitch()->MicInEnable)
            _VolunmePm.AudioIn = 0; 
        else
            _VolunmePm.AudioIn = 1; 
		
		return true;
	}
	
	bool VolumeParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
	
		if(_VolunmePm.AudioSwitch >= SWITCH_INVALID)
		{
			_VolunmePm.AudioSwitch = SWITCH_ON;
			s8RetValue += -1;
		}
		if(_VolunmePm.Audiotype >= AT_MAX)
		{
			_VolunmePm.Audiotype = AT_G711A;
			s8RetValue += -1;
		}
		if(_VolunmePm.AudioBitRate >= AudioBR_MAX)
		{
			_VolunmePm.AudioBitRate = AudioBR_64k;
			s8RetValue += -1;
		}
		if(_VolunmePm.MicInVolume > 10)
		{
			_VolunmePm.MicInVolume = 5;
			s8RetValue += -1;
		}
		if(_VolunmePm.LineOutVolume > 10)
		{
			_VolunmePm.LineOutVolume = 5;
			s8RetValue += -1;
		}
		if((_VolunmePm.SirenVolume > 10) || (_VolunmePm.SirenVolume < 1))
		{
			_VolunmePm.SirenVolume = 7;//ttt
			s8RetValue += -1;
		}
		 
		if (pIpcJParmManage().getFuncSwitch()->MicAndLineEnable == false)
        {
            if (pIpcJParmManage().getFuncSwitch()->MicInEnable && (_VolunmePm.AudioIn == 1))
            {
                _VolunmePm.AudioIn = 0;
    			s8RetValue += -1;
            }
            else if ((pIpcJParmManage().getFuncSwitch()->MicInEnable == false) && (_VolunmePm.AudioIn == 0))
            {
                _VolunmePm.AudioIn = 1;
    			s8RetValue += -1;
            }
        }
	
		return s8RetValue < 0 ? false:true;
	}
	
	void VolumeParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_VolunmePm), &_VolunmePm, sizeof(_VolunmePm));
	}
	void VolumeParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_VolunmePm, sizeof(_VolunmePm), param, sizeof(_VolunmePm));
	}
	void *VolumeParam_Data::GetParamStructPtr()
	{
		return (void*)&_VolunmePm;
	}
	#ifdef _SUPPORT_CUSTOM_CONFIG_
	bool VolumeParam_Data::SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn)
	{
		if(CustomConfig::Instance()->chkCustomparamMap(AudioParam_t_LineOutVolume_E))
			_VolunmePm.LineOutVolume = pstCustomDefparam->AudioParam_t_LineOutVolume;
		if(CustomConfig::Instance()->chkCustomparamMap(AudioParam_t_MicInVolume_E))
			_VolunmePm.MicInVolume = pstCustomDefparam->AudioParam_t_MicInVolume;
		if(CustomConfig::Instance()->chkCustomparamMap(AudioParam_t_Audiotype_E))	
			_VolunmePm.Audiotype = pstCustomDefparam->AudioParam_t_Audiotype;

		return true;
	}
	bool VolumeParam_Data::ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam)
	{
		return true;
	}
	#endif
/*********************VolumeParam_Data end****************************/

/*********************CaptureParam_Data start**************************/
	CaptureParam_Data::CaptureParam_Data():JsonparamBase(TYPE_RECORD_CAPTURE)
	{
		rs_memset_s(_capturePm, sizeof(_capturePm), 0, sizeof(_capturePm));
	}
	
	bool CaptureParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("ChnSwitch", tMainVal, _capturePm[itmpChn].ChnSwitch);
					Getdata4json_int("ManualSwitch", tMainVal, _capturePm[itmpChn].ManualSwitch);
					Getdata4json_int("StreamType", tMainVal, _capturePm[itmpChn].StreamType);	
					Getdata4json_int("NormalCapInterval", tMainVal, _capturePm[itmpChn].NormalCapInterval);
					Getdata4json_int("AlarmCapInterval", tMainVal, _capturePm[itmpChn].AlarmCapInterval);	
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
	
	bool CaptureParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		int itmpChn = 0;
		for(; itmpChn < MAX_CHN_NUM; itmpChn++)
		{
			hl::json::Value tobjVal(hl::json::kObjectType);
			tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("ChnSwitch", _capturePm[itmpChn].ChnSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("ManualSwitch", _capturePm[itmpChn].ManualSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("StreamType", _capturePm[itmpChn].StreamType, jsonDoc.GetAllocator());
			tobjVal.AddMember("NormalCapInterval", _capturePm[itmpChn].NormalCapInterval, jsonDoc.GetAllocator());
			tobjVal.AddMember("AlarmCapInterval", _capturePm[itmpChn].AlarmCapInterval, jsonDoc.GetAllocator());
			
			jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		}
		
		return true;
	}
	
	bool CaptureParam_Data::SetDefaultParam()
	{
		rs_memset_s(_capturePm, sizeof(_capturePm), 0, sizeof(_capturePm));
		return true;
	}
	bool CaptureParam_Data::SetDefaultParam(unsigned char chn)
	{
		for(int i = 0; i < MAX_CHN_NUM; i++)
		{
			if(i != chn)
			{
				continue;
			}
			rs_memset_s(&_capturePm[i], sizeof(_capturePm[i]), 0, sizeof(_capturePm[i]));
		}
			
		return true;
	}
	bool CaptureParam_Data::ValidateParam()
	{
		return true;
	}
	
	void CaptureParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_capturePm), _capturePm, sizeof(_capturePm));
	}
	void CaptureParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
			for(int i = 0; i < MAX_CHN_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_capturePm[i], sizeof(_capturePm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_capturePm, sizeof(_capturePm), param, sizeof(_capturePm));
		}
	}
	void *CaptureParam_Data::GetParamStructPtr()
	{
		return (void*)_capturePm;
	}

	bool CaptureParam_Data::GetParamDataIsArray()	{	return true;}	
	
	void *CaptureParam_Data::NewParamStructPtr()
	{
		unsigned int tsz = 0;

		CaptureParam_t *pm = new CaptureParam_t[MAX_CHN_NUM];
		tsz = sizeof(CaptureParam_t)*MAX_CHN_NUM;
		rs_memcpy_s(pm, tsz, _capturePm, tsz);

		return (void *)pm;
	}
/*********************CaptureParam_Data end****************************/

}

