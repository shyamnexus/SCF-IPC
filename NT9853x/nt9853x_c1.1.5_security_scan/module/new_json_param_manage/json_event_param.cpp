#include "json_event_param.h"
#include "json_param_manage.h"
#ifdef _SUPPORT_INT_V3_
#include "intelligent.h"
#endif
#include "json_param_class.h"

namespace IpcSysJsonPara
{
	/****************************IOParam_Data start**************************/	
	IOParam_Data::IOParam_Data():JsonparamBase(TYPE_ALARM_IO)
	{
		rs_memset_s(_alarmioPm, sizeof(_alarmioPm), 0, sizeof(_alarmioPm));
	}
	bool IOParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
				if(itmpChn < MAX_ALARMIO_GROUPNUM)
				{			
					Getdata4json_int("IoAlarmSet", tMainVal, _alarmioPm[itmpChn].IoAlarmSet);
					Getdata4json_int("AlarmSetting", tMainVal, _alarmioPm[itmpChn].AlarmSetting);
					Getdata4json_int("AlarmOutTime", tMainVal, _alarmioPm[itmpChn].AlarmOutTime);
					Getdata4json_int("RecordDelayTime", tMainVal, _alarmioPm[itmpChn].RecordDelayTime);
					Getdata4json_int("AlarmOutManager", tMainVal, _alarmioPm[itmpChn].AlarmOutManager);
					Getdata4json_int("EmailLink", tMainVal, _alarmioPm[itmpChn].EmailLink);
					Getdata4json_int("RecordSwitch", tMainVal, _alarmioPm[itmpChn].RecordSwitch);
                    Getdata4json_int("RecordLink", tMainVal, _alarmioPm[itmpChn].RecordLink);
					Getdata4json_int("FtpUploadSwitch", tMainVal, _alarmioPm[itmpChn].FtpUploadSwitch);
                    Getdata4json_int("FtpPicLinkChn", tMainVal, _alarmioPm[itmpChn].FtpPicLinkChn);
					Getdata4json_int("CloudSwitch", tMainVal, _alarmioPm[itmpChn].CloudSwitch);
					Getdata4json_int("PushSwitch", tMainVal, _alarmioPm[itmpChn].PushSwitch);
					Getdata4json_int("FtpVdUploadSwitch", tMainVal, _alarmioPm[itmpChn].FtpVdUploadSwitch);
                    Getdata4json_int("FtpVideoLinkChn", tMainVal, _alarmioPm[itmpChn].FtpVideoLinkChn);
					Getdata4json_int("LightLinkage", tMainVal, _alarmioPm[itmpChn].LightLinkage);
					Getdata4json_int("FlameDetection", tMainVal, _alarmioPm[itmpChn].FlameDetection);
					Getdata4json_int("CloudVdSwitch", tMainVal, _alarmioPm[itmpChn].CloudVdSwitch);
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
	
	bool IOParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		int itmpChn = 0;
		for(; itmpChn < MAX_ALARMIO_GROUPNUM; itmpChn++)
		{
			hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("IoAlarmSet", _alarmioPm[itmpChn].IoAlarmSet, jsonDoc.GetAllocator());
			tobjVal.AddMember("AlarmSetting", _alarmioPm[itmpChn].AlarmSetting, jsonDoc.GetAllocator());
			tobjVal.AddMember("AlarmOutTime", _alarmioPm[itmpChn].AlarmOutTime, jsonDoc.GetAllocator());
			tobjVal.AddMember("RecordDelayTime", _alarmioPm[itmpChn].RecordDelayTime, jsonDoc.GetAllocator());
			tobjVal.AddMember("AlarmOutManager", _alarmioPm[itmpChn].AlarmOutManager, jsonDoc.GetAllocator());
			tobjVal.AddMember("EmailLink", _alarmioPm[itmpChn].EmailLink, jsonDoc.GetAllocator());
			tobjVal.AddMember("RecordSwitch", _alarmioPm[itmpChn].RecordSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordLink", _alarmioPm[itmpChn].RecordLink, jsonDoc.GetAllocator());
			tobjVal.AddMember("FtpUploadSwitch", _alarmioPm[itmpChn].FtpUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpPicLinkChn", _alarmioPm[itmpChn].FtpPicLinkChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("CloudSwitch", _alarmioPm[itmpChn].CloudSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("PushSwitch", _alarmioPm[itmpChn].PushSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("FtpVdUploadSwitch", _alarmioPm[itmpChn].FtpVdUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVideoLinkChn", _alarmioPm[itmpChn].FtpVideoLinkChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("LightLinkage", _alarmioPm[itmpChn].LightLinkage, jsonDoc.GetAllocator());
			tobjVal.AddMember("FlameDetection", _alarmioPm[itmpChn].FlameDetection, jsonDoc.GetAllocator());
			tobjVal.AddMember("CloudVdSwitch", _alarmioPm[itmpChn].CloudVdSwitch, jsonDoc.GetAllocator());
			
			jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		}

		return true;
	}
	
	bool IOParam_Data::SetDefaultParam()
	{
		for (RS_U8 i = 0; i < MAX_ALARMIO_GROUPNUM; i++)
		{
			
			_alarmioPm[i].IoAlarmSet = 0;
			_alarmioPm[i].FlameDetection = 0;
			_alarmioPm[i].AlarmOutManager = 0;
			for(int chn=0; chn<MAX_CHN_NUM; chn++)
			{
				SET_BIT_BYTE(&_alarmioPm[i].RecordSwitch, chn);
                SET_BIT_BYTE(&_alarmioPm[i].RecordLink, chn);
			}
			
			_alarmioPm[i].AlarmSetting = 0;
			_alarmioPm[i].AlarmOutTime = 0;
			_alarmioPm[i].RecordDelayTime = 0;
			_alarmioPm[i].EmailLink = 0;
			_alarmioPm[i].FtpUploadSwitch = 0;
            SET_BIT_BYTE(&_alarmioPm[i].FtpPicLinkChn, i);
			_alarmioPm[i].CloudSwitch = 0;
			_alarmioPm[i].PushSwitch = SWITCH_OFF;
			_alarmioPm[i].FtpVdUploadSwitch = 0;
            SET_BIT_BYTE(&_alarmioPm[i].FtpVideoLinkChn, i);
			_alarmioPm[i].CloudVdSwitch = 0;
		}
		
		return true;
	}

	bool IOParam_Data::SetDefaultParam(unsigned char chn)
	{
		for (RS_U8 i = 0; i < MAX_ALARMIO_GROUPNUM; i++)
		{
			if(i != chn)
			{
				continue;
			}
			
			_alarmioPm[i].IoAlarmSet = 0;
			_alarmioPm[i].FlameDetection = 0;
			_alarmioPm[i].AlarmOutManager = 0;
			for(int chn=0; chn<MAX_CHN_NUM; chn++)
			{
				SET_BIT_BYTE(&_alarmioPm[i].RecordSwitch, chn);
                SET_BIT_BYTE(&_alarmioPm[i].RecordLink, chn);
			}
			
			_alarmioPm[i].AlarmSetting = 0;
			_alarmioPm[i].AlarmOutTime = 0;
			_alarmioPm[i].RecordDelayTime = 0;
			_alarmioPm[i].EmailLink = 0;
			_alarmioPm[i].FtpUploadSwitch = 0;
            SET_BIT_BYTE(&_alarmioPm[i].FtpPicLinkChn, i);
			_alarmioPm[i].CloudSwitch = 0;
			_alarmioPm[i].PushSwitch = SWITCH_OFF;
			_alarmioPm[i].FtpVdUploadSwitch = 0;
            SET_BIT_BYTE(&_alarmioPm[i].FtpVideoLinkChn, i);
			_alarmioPm[i].CloudVdSwitch = 0;
		}
		
		return true;
	}
	
	bool IOParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
		RS_U8 MaxIOSwitch = 0, MAXChnSwitch = 0;
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			SET_BIT_BYTE(&MAXChnSwitch, i);
		}
        for(RS_S32 i = 0; i < MAX_ALARMIO_GROUPNUM; i++)
		{
			SET_BIT_BYTE(&MaxIOSwitch, i);
		}

		for(RS_S32 i = 0; i < MAX_ALARMIO_GROUPNUM; i++)
		{
			if(_alarmioPm[i].IoAlarmSet > 1)
			{
				_alarmioPm[i].IoAlarmSet = 0;
				s8RetValue += -1;
			}
			if(_alarmioPm[i].AlarmOutTime > 6)
			{
				_alarmioPm[i].AlarmOutTime = 0;
				s8RetValue += -1;
			}
			if(_alarmioPm[i].RecordDelayTime > 254)
			{
				_alarmioPm[i].RecordDelayTime = 0;
				s8RetValue += -1;
			}
			if(_alarmioPm[i].AlarmOutManager > MaxIOSwitch)
			{
				_alarmioPm[i].AlarmOutManager = 0;
				s8RetValue += -1;
			}
			if(_alarmioPm[i].EmailLink > MAXChnSwitch)
			{
				_alarmioPm[i].EmailLink = 0;
				s8RetValue += -1;
			}
			if(_alarmioPm[i].RecordSwitch > MAXChnSwitch)
			{
				_alarmioPm[i].RecordSwitch = 0;
				s8RetValue += -1;
			}
			if(_alarmioPm[i].FtpUploadSwitch > MAXChnSwitch)
			{
				_alarmioPm[i].FtpUploadSwitch = 0;
				s8RetValue += -1;
			}
			if(_alarmioPm[i].CloudSwitch > MAXChnSwitch)
			{
				_alarmioPm[i].CloudSwitch = 0;
				s8RetValue += -1;
			}
			if(_alarmioPm[i].PushSwitch >= SWITCH_INVALID)
			{
				_alarmioPm[i].PushSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(_alarmioPm[i].CloudVdSwitch > MAXChnSwitch)
			{
				_alarmioPm[i].CloudVdSwitch = 0;
				s8RetValue += -1;
			}
		}
		return true;
	}
	
	void IOParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_alarmioPm), _alarmioPm, sizeof(_alarmioPm));
	}
	void IOParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_ALARMIO_GROUPNUM;
			for(int i = 0; i < MAX_ALARMIO_GROUPNUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_alarmioPm[i], sizeof(_alarmioPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_alarmioPm, sizeof(_alarmioPm), param, sizeof(_alarmioPm));
		}
	}
	void *IOParam_Data::GetParamStructPtr()
	{
		return (void *)_alarmioPm;
	}

	#ifdef _SUPPORT_CUSTOM_CONFIG_
	bool IOParam_Data::SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn)
	{
		for(int i = 0; i < MAX_ALARMIO_GROUPNUM; i++)
		{
			if(!CHK_BIT_BYTE(&chn, i))
			{
				continue;
			}
			if(CustomConfig::Instance()->chkCustomparamMap(IOParam_t_IoAlarmSet_E))
				_alarmioPm[i].IoAlarmSet = pstCustomDefparam->IOParam_t_IoAlarmSet;
			
		}
		return true;
	}
	bool IOParam_Data::ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam)
	{
		return true;
	}
	#endif

	bool IOParam_Data::GetParamDataIsArray()	{	return true;}	
	
	void *IOParam_Data::NewParamStructPtr()
	{
		unsigned int tsz = 0;

		IOParam_t *pm = new IOParam_t[MAX_ALARMIO_GROUPNUM];
		tsz = sizeof(IOParam_t)*MAX_ALARMIO_GROUPNUM;
		rs_memcpy_s(pm, tsz, _alarmioPm, tsz);

		return (void *)pm;
	}
/****************************IOParam_Data end**************************/

/****************************EventMotionParam_t start**************************/
	EventMotionParam_Data::EventMotionParam_Data():JsonparamBase(TYPE_ALARM_EVENT)
	{
		rs_memset_s(_alarmeventmotionPm, sizeof(_alarmeventmotionPm), 0, sizeof(_alarmeventmotionPm));
	}
	bool EventMotionParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_charstring("name", tMainVal, _alarmeventmotionPm[itmpChn].name, sizeof(_alarmeventmotionPm[itmpChn].name));
					Getdata4json_charstring("UserName", tMainVal, _alarmeventmotionPm[itmpChn].UserName, sizeof(_alarmeventmotionPm[itmpChn].UserName));
					Getdata4json_charstring("password", tMainVal, _alarmeventmotionPm[itmpChn].password, sizeof(_alarmeventmotionPm[itmpChn].password));
					Getdata4json_charstring("addr", tMainVal, _alarmeventmotionPm[itmpChn].addr, sizeof(_alarmeventmotionPm[itmpChn].addr));
					Getdata4json_charstring("MulticastAddr", tMainVal, _alarmeventmotionPm[itmpChn].MulticastAddr, sizeof(_alarmeventmotionPm[itmpChn].MulticastAddr));
					Getdata4json_charstring("url", tMainVal, _alarmeventmotionPm[itmpChn].url, sizeof(_alarmeventmotionPm[itmpChn].url));
					Getdata4json_int("udp_port", tMainVal, _alarmeventmotionPm[itmpChn].udp_port);
					Getdata4json_int("port", tMainVal, _alarmeventmotionPm[itmpChn].port);
					Getdata4json_int("keepAliveInterval", tMainVal, _alarmeventmotionPm[itmpChn].keepAliveInterval);
					Getdata4json_int("EventEnable", tMainVal, _alarmeventmotionPm[itmpChn].EventEnable);
					Getdata4json_int("AlarmPrecise", tMainVal, _alarmeventmotionPm[itmpChn].AlarmPrecise);
					Getdata4json_int("Method", tMainVal, _alarmeventmotionPm[itmpChn].Method);
					Getdata4json_int("udpMethod", tMainVal, _alarmeventmotionPm[itmpChn].udpMethod);
					Getdata4json_int("pushWay", tMainVal, _alarmeventmotionPm[itmpChn].pushWay);
					Getdata4json_arr("LinkagePushSwitch", jsonDoc, tMainVal, _alarmeventmotionPm[itmpChn].LinkagePushSwitch, 
						sizeof(_alarmeventmotionPm[itmpChn].LinkagePushSwitch)/sizeof(_alarmeventmotionPm[itmpChn].LinkagePushSwitch[0]));
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}	
		}
		return true;
	}
	
	bool EventMotionParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		int itmpChn = 0;
		for(; itmpChn < MAX_CHN_NUM; itmpChn++)
		{
			hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
			Add2stringMember("name", tobjVal, jsonDoc, _alarmeventmotionPm[itmpChn].name);
			Add2stringMember("UserName", tobjVal, jsonDoc, _alarmeventmotionPm[itmpChn].UserName);
			Add2stringMember("password", tobjVal, jsonDoc, _alarmeventmotionPm[itmpChn].password);
			Add2stringMember("addr", tobjVal, jsonDoc, _alarmeventmotionPm[itmpChn].addr);
			Add2stringMember("MulticastAddr", tobjVal, jsonDoc, _alarmeventmotionPm[itmpChn].MulticastAddr);
			Add2stringMember("url", tobjVal, jsonDoc, _alarmeventmotionPm[itmpChn].url);
			tobjVal.AddMember("udp_port", _alarmeventmotionPm[itmpChn].udp_port, jsonDoc.GetAllocator());
			tobjVal.AddMember("port", _alarmeventmotionPm[itmpChn].port, jsonDoc.GetAllocator());
			tobjVal.AddMember("keepAliveInterval", _alarmeventmotionPm[itmpChn].keepAliveInterval, jsonDoc.GetAllocator());
			tobjVal.AddMember("EventEnable", _alarmeventmotionPm[itmpChn].EventEnable, jsonDoc.GetAllocator());
			tobjVal.AddMember("AlarmPrecise", _alarmeventmotionPm[itmpChn].AlarmPrecise, jsonDoc.GetAllocator());
			tobjVal.AddMember("Method", _alarmeventmotionPm[itmpChn].Method, jsonDoc.GetAllocator());
			tobjVal.AddMember("udpMethod", _alarmeventmotionPm[itmpChn].udpMethod, jsonDoc.GetAllocator());
			tobjVal.AddMember("pushWay", _alarmeventmotionPm[itmpChn].pushWay, jsonDoc.GetAllocator());
			AddArrMember("LinkagePushSwitch", jsonDoc, tobjVal, _alarmeventmotionPm[itmpChn].LinkagePushSwitch, 
							sizeof(_alarmeventmotionPm[itmpChn].LinkagePushSwitch)/sizeof(_alarmeventmotionPm[itmpChn].LinkagePushSwitch[0]));
			
			jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		}

		return true;
	}
	
	bool EventMotionParam_Data::SetDefaultParam()
	{
		rs_memset_s(_alarmeventmotionPm, sizeof(_alarmeventmotionPm), 0, sizeof(_alarmeventmotionPm));
		for(RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			rs_strcpy_s(_alarmeventmotionPm[i].url,sizeof(_alarmeventmotionPm[i].url),"API/AlarmEvent/EventPush");
			rs_strcpy_s(_alarmeventmotionPm[i].MulticastAddr,sizeof(_alarmeventmotionPm[i].MulticastAddr), MULTICASTADDR);
			_alarmeventmotionPm[i].port = 123;
			_alarmeventmotionPm[i].EventEnable = SWITCH_OFF;		
			_alarmeventmotionPm[i].AlarmPrecise = RS_FALSE;	
			_alarmeventmotionPm[i].keepAliveInterval = 0;	
			_alarmeventmotionPm[i].Method = 1;//GET	
			_alarmeventmotionPm[i].udp_port = 5000;
			_alarmeventmotionPm[i].pushWay = 2;
			_alarmeventmotionPm[i].udpMethod = 2;
			for(RS_U8 j = 0; j < 21; j++)
				_alarmeventmotionPm[i].LinkagePushSwitch[j] = SWITCH_ON;
		}

		return true;
	}

	bool EventMotionParam_Data::SetDefaultParam(unsigned char chn)
	{
		for(RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(i != chn)
			{
				continue;
			}
			rs_memset_s(&_alarmeventmotionPm[i], sizeof(_alarmeventmotionPm[i]), 0, sizeof(_alarmeventmotionPm[i]));
			rs_strcpy_s(_alarmeventmotionPm[i].url,sizeof(_alarmeventmotionPm[i].url),"API/AlarmEvent/EventPush");
			rs_strcpy_s(_alarmeventmotionPm[i].MulticastAddr,sizeof(_alarmeventmotionPm[i].MulticastAddr),MULTICASTADDR);
			_alarmeventmotionPm[i].port = 123;
			_alarmeventmotionPm[i].EventEnable = SWITCH_OFF;		
			_alarmeventmotionPm[i].AlarmPrecise = RS_FALSE;	
			_alarmeventmotionPm[i].keepAliveInterval = 0;	
			_alarmeventmotionPm[i].Method = 1;//GET	
			_alarmeventmotionPm[i].udp_port = 5000;
			_alarmeventmotionPm[i].pushWay = 2;
			_alarmeventmotionPm[i].udpMethod = 2;
			for(RS_U8 j = 0; j < 21; j++)
				_alarmeventmotionPm[i].LinkagePushSwitch[j] = SWITCH_ON;
		}

		return true;
	}
	
	bool EventMotionParam_Data::ValidateParam()
	{
		RS_S8 retval = 0;
		for(int i=0; i< MAX_CHN_NUM; i++)
		{
			if(strlen(_alarmeventmotionPm->url) >= sizeof(_alarmeventmotionPm->url))
			{
				memset(_alarmeventmotionPm->url, 0, sizeof(_alarmeventmotionPm->url));
				retval += -1;
			}
			if(strlen(_alarmeventmotionPm->MulticastAddr) >= sizeof(_alarmeventmotionPm->MulticastAddr))
			{
				memset(_alarmeventmotionPm->MulticastAddr, 0, sizeof(_alarmeventmotionPm->MulticastAddr));
				retval += -1;
			}
			if(_alarmeventmotionPm[i].EventEnable > SWITCH_INVALID)
			{
				_alarmeventmotionPm[i].EventEnable = SWITCH_OFF;
				retval += -1;
			}
			if(_alarmeventmotionPm[i].AlarmPrecise > SWITCH_INVALID)
			{
				_alarmeventmotionPm[i].AlarmPrecise = RS_TRUE;
				retval += -1;
			}
			if(_alarmeventmotionPm[i].Method > 1)
			{
				_alarmeventmotionPm[i].Method = 1;
				retval += -1;
			}
			if(_alarmeventmotionPm[i].pushWay != 2)
			{
				_alarmeventmotionPm[i].pushWay = 2;
				retval += -1;
			}
			if(_alarmeventmotionPm[i].udpMethod > 2)
			{
				_alarmeventmotionPm[i].udpMethod = 2;
				retval += -1;
			}
		}
		return true;
	}
	void EventMotionParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_alarmeventmotionPm), _alarmeventmotionPm, sizeof(_alarmeventmotionPm));
	}
	void EventMotionParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
			for(int i = 0; i < MAX_CHN_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_alarmeventmotionPm[i], sizeof(_alarmeventmotionPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_alarmeventmotionPm, sizeof(_alarmeventmotionPm), param, sizeof(_alarmeventmotionPm));
		}
	}
	void *EventMotionParam_Data::GetParamStructPtr()
	{
		return (void *)_alarmeventmotionPm;
	}
	
	bool EventMotionParam_Data::GetParamDataIsArray()	{	return true;}	
	
	void *EventMotionParam_Data::NewParamStructPtr()
	{
		unsigned int tsz = 0;

		EventMotionParam_t *pm = new EventMotionParam_t[MAX_CHN_NUM];
		tsz = sizeof(EventMotionParam_t)*MAX_CHN_NUM;
		rs_memcpy_s(pm, tsz, _alarmeventmotionPm, tsz);

		return (void *)pm;
	}

/****************************EventMotionParam_t end**************************/

/****************************MotionParam_t start**************************/
	MotionParam_Data::MotionParam_Data():JsonparamBase(TYPE_ALARM_MOTION)
	{
		rs_memset_s(_alarmmotionPm, sizeof(_alarmmotionPm), 0, sizeof(_alarmmotionPm));
	}
	bool MotionParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("MotionSwitch", tMainVal, _alarmmotionPm[itmpChn].MotionSwitch);
					Getdata4json_int("Sensitivity", tMainVal, _alarmmotionPm[itmpChn].Sensitivity);
					Getdata4json_arr("RegionSetting", jsonDoc, tMainVal, _alarmmotionPm[itmpChn].RegionSetting, 
						sizeof(_alarmmotionPm[itmpChn].RegionSetting)/sizeof(_alarmmotionPm[itmpChn].RegionSetting[0]));
					Getdata4json_int("AlarmOutTime", tMainVal, _alarmmotionPm[itmpChn].AlarmOutTime);
					Getdata4json_int("RecordDelayTime", tMainVal, _alarmmotionPm[itmpChn].RecordDelayTime);
					Getdata4json_int("AlarmOutManager", tMainVal, _alarmmotionPm[itmpChn].AlarmOutManager);
					Getdata4json_int("EmailLink", tMainVal, _alarmmotionPm[itmpChn].EmailLink);
					Getdata4json_int("RecordSwitch", tMainVal, _alarmmotionPm[itmpChn].RecordSwitch);
                    Getdata4json_int("RecordLink", tMainVal, _alarmmotionPm[itmpChn].RecordLink);
					Getdata4json_int("FtpUploadSwitch", tMainVal, _alarmmotionPm[itmpChn].FtpUploadSwitch);
                    Getdata4json_int("FtpPicLinkChn", tMainVal, _alarmmotionPm[itmpChn].FtpPicLinkChn);
					Getdata4json_int("CloudSwitch", tMainVal, _alarmmotionPm[itmpChn].CloudSwitch);
					Getdata4json_int("PushSwitch", tMainVal, _alarmmotionPm[itmpChn].PushSwitch);
					Getdata4json_int("OnvifSensitivity", tMainVal, _alarmmotionPm[itmpChn].OnvifSensitivity);
					Getdata4json_int("SensitivityExNight", tMainVal, _alarmmotionPm[itmpChn].SensitivityExNight);
					Getdata4json_int("LightLinkage", tMainVal, _alarmmotionPm[itmpChn].LightLinkage);
					Getdata4json_int("FtpVdUploadSwitch", tMainVal, _alarmmotionPm[itmpChn].FtpVdUploadSwitch);
                    Getdata4json_int("FtpVideoLinkChn", tMainVal, _alarmmotionPm[itmpChn].FtpVideoLinkChn);
					Getdata4json_int("SMDswitch", tMainVal, _alarmmotionPm[itmpChn].SMDswitch);
					Getdata4json_int("CloudVdSwitch", tMainVal, _alarmmotionPm[itmpChn].CloudVdSwitch);

					Getdata4json_int("MotionZoneMode", tMainVal, _alarmmotionPm[itmpChn].MotionZoneMode);
					Getdata4json_int("MotionZoneWidth", tMainVal, _alarmmotionPm[itmpChn].MotionZoneWidth);
					Getdata4json_int("MotionZoneHeight", tMainVal, _alarmmotionPm[itmpChn].MotionZoneHeight);
					Getdata4json_int("MotionZoneMaxRegionNum", tMainVal, _alarmmotionPm[itmpChn].MotionZoneMaxRegionNum);
					dataTransfer_debase64("MotionZoneCoordinates", jsonDoc, tMainVal, _alarmmotionPm[itmpChn].MotionZoneCoordinates);

					Getdata4json_int("TargetType", tMainVal, _alarmmotionPm[itmpChn].TargetType);
					Getdata4json_int("DeterrenceLinkSwitch", tMainVal, _alarmmotionPm[itmpChn].DeterrenceLinkSwitch);
					Getdata4json_int("IoSwitch", tMainVal, _alarmmotionPm[itmpChn].IoSwitch);
					Getdata4json_int("human_tracking_enable", tMainVal, _alarmmotionPm[itmpChn].human_tracking_enable);
					Getdata4json_charstring("MotionRulename", tMainVal, _alarmmotionPm[itmpChn].MotionRulename, sizeof(_alarmmotionPm[itmpChn].MotionRulename));
					Getdata4json_charstring("AnalyticsModuleName", tMainVal, _alarmmotionPm[itmpChn].AnalyticsModuleName, sizeof(_alarmmotionPm[itmpChn].AnalyticsModuleName));
					Getdata4json_ptzLinkageInfo("ptzLinkageInfo", jsonDoc, tMainVal,&_alarmmotionPm[itmpChn].ptzLinkageInfo);
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
		}
        else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		return true;
	}
	
	bool MotionParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		int itmpChn = 0;
		for(; itmpChn < MAX_CHN_NUM; itmpChn++)
		{
			hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("MotionSwitch", _alarmmotionPm[itmpChn].MotionSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("Sensitivity", _alarmmotionPm[itmpChn].Sensitivity, jsonDoc.GetAllocator());
			AddArrMember("RegionSetting", jsonDoc, tobjVal, _alarmmotionPm[itmpChn].RegionSetting, 
							sizeof(_alarmmotionPm[itmpChn].RegionSetting)/sizeof(_alarmmotionPm[itmpChn].RegionSetting[0]));
			tobjVal.AddMember("AlarmOutTime", _alarmmotionPm[itmpChn].AlarmOutTime, jsonDoc.GetAllocator());
			tobjVal.AddMember("RecordDelayTime", _alarmmotionPm[itmpChn].RecordDelayTime, jsonDoc.GetAllocator());
			tobjVal.AddMember("AlarmOutManager", _alarmmotionPm[itmpChn].AlarmOutManager, jsonDoc.GetAllocator());
			tobjVal.AddMember("EmailLink", _alarmmotionPm[itmpChn].EmailLink, jsonDoc.GetAllocator());
			tobjVal.AddMember("RecordSwitch", _alarmmotionPm[itmpChn].RecordSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordLink", _alarmmotionPm[itmpChn].RecordLink, jsonDoc.GetAllocator());
			tobjVal.AddMember("FtpUploadSwitch", _alarmmotionPm[itmpChn].FtpUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpPicLinkChn", _alarmmotionPm[itmpChn].FtpPicLinkChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("CloudSwitch", _alarmmotionPm[itmpChn].CloudSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("PushSwitch", _alarmmotionPm[itmpChn].PushSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("OnvifSensitivity", _alarmmotionPm[itmpChn].OnvifSensitivity, jsonDoc.GetAllocator());
			tobjVal.AddMember("SensitivityExNight", _alarmmotionPm[itmpChn].SensitivityExNight, jsonDoc.GetAllocator());
			tobjVal.AddMember("LightLinkage", _alarmmotionPm[itmpChn].LightLinkage, jsonDoc.GetAllocator());
			tobjVal.AddMember("FtpVdUploadSwitch", _alarmmotionPm[itmpChn].FtpVdUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVideoLinkChn", _alarmmotionPm[itmpChn].FtpVideoLinkChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("SMDswitch", _alarmmotionPm[itmpChn].SMDswitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("CloudVdSwitch", _alarmmotionPm[itmpChn].CloudVdSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("MotionZoneMode", _alarmmotionPm[itmpChn].MotionZoneMode, jsonDoc.GetAllocator());
			tobjVal.AddMember("MotionZoneWidth", _alarmmotionPm[itmpChn].MotionZoneWidth, jsonDoc.GetAllocator());
			tobjVal.AddMember("MotionZoneHeight", _alarmmotionPm[itmpChn].MotionZoneHeight, jsonDoc.GetAllocator());
			tobjVal.AddMember("MotionZoneMaxRegionNum", _alarmmotionPm[itmpChn].MotionZoneMaxRegionNum, jsonDoc.GetAllocator());
			dataTransfer_base64("MotionZoneCoordinates", jsonDoc, tobjVal, _alarmmotionPm[itmpChn].MotionZoneCoordinates, 
																	sizeof(_alarmmotionPm[itmpChn].MotionZoneCoordinates));
			tobjVal.AddMember("TargetType", _alarmmotionPm[itmpChn].TargetType, jsonDoc.GetAllocator());
			tobjVal.AddMember("DeterrenceLinkSwitch", _alarmmotionPm[itmpChn].DeterrenceLinkSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("IoSwitch", _alarmmotionPm[itmpChn].IoSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("human_tracking_enable", _alarmmotionPm[itmpChn].human_tracking_enable, jsonDoc.GetAllocator());
			Add2stringMember("MotionRulename", tobjVal, jsonDoc, _alarmmotionPm[itmpChn].MotionRulename);
			Add2stringMember("AnalyticsModuleName", tobjVal, jsonDoc, _alarmmotionPm[itmpChn].AnalyticsModuleName);
			Add2PTZLinkageMember("ptzLinkageInfo", jsonDoc, tobjVal, &_alarmmotionPm[itmpChn].ptzLinkageInfo);
			jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		}

		return true;
	}
	
	bool MotionParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
		RS_U8 MaxSwitch = 0;
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			SET_BIT_BYTE(&MaxSwitch, i);
		}
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(_alarmmotionPm[i].MotionSwitch >= 3)
			{
				_alarmmotionPm[i].MotionSwitch = SWITCH_ON;
				s8RetValue += -1;
			}
			if(_alarmmotionPm[i].Sensitivity > 8)
			{
				_alarmmotionPm[i].Sensitivity = 3;
				s8RetValue += -1;
			}
			if(_alarmmotionPm[i].AlarmOutTime > 6)
			{
				_alarmmotionPm[i].AlarmOutTime = 0;
				s8RetValue += -1;
			}
			if(_alarmmotionPm->RecordDelayTime > 254)
			{
				_alarmmotionPm[i].RecordDelayTime = 0;
				s8RetValue += -1;
			}
			if(_alarmmotionPm[i].AlarmOutManager > MaxSwitch)
			{
				_alarmmotionPm[i].AlarmOutManager = 0;
				s8RetValue += -1;
			}
			if(_alarmmotionPm[i].EmailLink > MaxSwitch)
			{
				_alarmmotionPm[i].EmailLink = 0;
				s8RetValue += -1;
			}
			if(_alarmmotionPm[i].RecordSwitch > MaxSwitch)
			{
				_alarmmotionPm[i].RecordSwitch = 0;
				s8RetValue += -1;
			}
			if(_alarmmotionPm[i].FtpUploadSwitch > MaxSwitch)
			{
				_alarmmotionPm[i].FtpUploadSwitch = 0;
				s8RetValue += -1;
			}
			if(_alarmmotionPm[i].CloudSwitch > MaxSwitch)
			{
				_alarmmotionPm[i].CloudSwitch = 0;
				s8RetValue += -1;
			}
			if(_alarmmotionPm[i].PushSwitch >= SWITCH_INVALID)
			{
				_alarmmotionPm[i].PushSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(_alarmmotionPm[i].LightLinkage >= SWITCH_INVALID)
			{
				_alarmmotionPm[i].LightLinkage = SWITCH_ON;
				s8RetValue += -1;
			}
            if ((_alarmmotionPm[i].SMDswitch >= SWITCH_INVALID) ||
                ((false == CIntelligent::Instance()->IsChnSupportIntType(i, E_INT_CONTROL_SMD)) &&
                 _alarmmotionPm[i].SMDswitch))
            {
                _alarmmotionPm[i].SMDswitch = SWITCH_OFF;
				s8RetValue += -1;
            }
            if(_alarmmotionPm[i].DeterrenceLinkSwitch >= SWITCH_INVALID)
			{
				_alarmmotionPm[i].DeterrenceLinkSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(strlen(_alarmmotionPm[i].MotionRulename) > sizeof(_alarmmotionPm[i].MotionRulename))
			{
				rs_memset_s(_alarmmotionPm[i].MotionRulename, sizeof(_alarmmotionPm[i].MotionRulename), 0, sizeof(_alarmmotionPm[i].MotionRulename));
				s8RetValue += -1;
			}
			if(strlen(_alarmmotionPm[i].AnalyticsModuleName) > sizeof(_alarmmotionPm[i].AnalyticsModuleName))
			{
				rs_memset_s(_alarmmotionPm[i].AnalyticsModuleName, sizeof(_alarmmotionPm[i].AnalyticsModuleName), 0, sizeof(_alarmmotionPm[i].AnalyticsModuleName));
				s8RetValue += -1;
			}
			if(_alarmmotionPm[i].ptzLinkageInfo.PtzLinkageEnable >= SWITCH_INVALID)
			{
				_alarmmotionPm[i].ptzLinkageInfo.PtzLinkageEnable = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(_alarmmotionPm[i].ptzLinkageInfo.PtzLinkageName  >= 3)
			{
				_alarmmotionPm[i].ptzLinkageInfo.PtzLinkageName = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(_alarmmotionPm[i].ptzLinkageInfo.PtzLinkageNum < 1 || _alarmmotionPm[i].ptzLinkageInfo.PtzLinkageNum > 255)
			{
				_alarmmotionPm[i].ptzLinkageInfo.PtzLinkageNum = 1;
				s8RetValue += -1;
			}
			if(_alarmmotionPm[i].human_tracking_enable >= SWITCH_INVALID)
			{
				_alarmmotionPm[i].human_tracking_enable = SWITCH_OFF;
				s8RetValue += -1;
			}
		}

		return true;
	}
	
	void MotionParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_alarmmotionPm), _alarmmotionPm, sizeof(_alarmmotionPm));
	}
	void MotionParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
			for(int i = 0; i < MAX_CHN_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_alarmmotionPm[i], sizeof(_alarmmotionPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_alarmmotionPm, sizeof(_alarmmotionPm), param, sizeof(_alarmmotionPm));
		}
	}	
	void *MotionParam_Data::GetParamStructPtr()
	{
		return (void *)_alarmmotionPm;
	}
	#ifdef _SUPPORT_CUSTOM_CONFIG_
	bool MotionParam_Data::SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn)
	{
		for(RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(!CHK_BIT_BYTE(&chn, i))
			{
				continue;
			}
			if(CustomConfig::Instance()->chkCustomparamMap(MotionParam_t_MotionSwitch_E))
				_alarmmotionPm[i].MotionSwitch = pstCustomDefparam->MotionParam_t_MotionSwitch;
			if(CustomConfig::Instance()->chkCustomparamMap(MotionParam_t_Sensitivity_E))
				_alarmmotionPm[i].Sensitivity  = pstCustomDefparam->MotionParam_t_Sensitivity;
			if(CustomConfig::Instance()->chkCustomparamMap(MotionParam_t_SensitivityEXNight_E))
				_alarmmotionPm[i].SensitivityExNight = pstCustomDefparam->MotionParam_t_SensitivityEXNight;
			if(CustomConfig::Instance()->chkCustomparamMap(MotionParam_t_EmailLink_E))
				SET_BIT_BYTE(&_alarmmotionPm[i].EmailLink, pstCustomDefparam->MotionParam_t_EmailLink);

			if(CustomConfig::Instance()->chkCustomparamMap(MotionParam_t_RegionSetting_E))
			{
				if(pstCustomDefparam->MotionParam_t_RegionSetting == 1)
				{
					rs_memset_s(_alarmmotionPm[i].RegionSetting, sizeof(_alarmmotionPm[i].RegionSetting), 0xFF, sizeof(_alarmmotionPm[i].RegionSetting));
				}
				else
				{
					rs_memset_s(_alarmmotionPm[i].RegionSetting, sizeof(_alarmmotionPm[i].RegionSetting), 0, sizeof(_alarmmotionPm[i].RegionSetting));
				}
			}
		}
		
		return true;
	}
	bool MotionParam_Data::ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam)
	{
		RS_S8 s8RetValue = 0;

		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(_alarmmotionPm[i].MotionSwitch > SWITCH_INVALID)
			{
				_alarmmotionPm[i].MotionSwitch = pstCustomDefparam->MotionParam_t_MotionSwitch;
			}
			if(_alarmmotionPm[i].Sensitivity > 7)
			{	
				_alarmmotionPm[i].Sensitivity = pstCustomDefparam->MotionParam_t_Sensitivity;		
				s8RetValue += -1;
			}
			if(_alarmmotionPm[i].SensitivityExNight > 7)
			{	
				_alarmmotionPm[i].SensitivityExNight = pstCustomDefparam->MotionParam_t_SensitivityEXNight;		
				s8RetValue += -1;
			}
		}

		return s8RetValue < 0 ? false:true;
	}
	#endif

	bool MotionParam_Data::GetParamDataIsArray()	{	return true;}	
	
	void *MotionParam_Data::NewParamStructPtr()
	{
		unsigned int tsz = 0;

		MotionParam_t *pm = new MotionParam_t[MAX_CHN_NUM];
		tsz = sizeof(MotionParam_t)*MAX_CHN_NUM;
		rs_memcpy_s(pm, tsz, _alarmmotionPm, tsz);

		return (void *)pm;
	}
	
	bool MotionParam_Data::SetChannelDefaultParam(void* param, RS_U8 i)
	{
		MotionParam_t* temp_param = (MotionParam_t *)param;

		rs_memset_s(&temp_param[i], sizeof(MotionParam_t), 0, sizeof(MotionParam_t));
		
		temp_param[i].MotionSwitch =  SWITCH_ON;
		
		temp_param[i].MotionZoneMaxRegionNum = 3;
		temp_param[i].MotionZoneMode = 0;
		temp_param[i].MotionZoneHeight = 0;
		temp_param[i].MotionZoneWidth = 0;
		temp_param[i].MotionZoneCoordinates[0][0] = 0;
		temp_param[i].MotionZoneCoordinates[0][1] = 0;
		temp_param[i].MotionZoneCoordinates[0][2] = 704;
		temp_param[i].MotionZoneCoordinates[0][3] = 480;
		for (RS_U8 j = 1; j < 3; ++j)
		{
			temp_param[i].MotionZoneCoordinates[j][0] = 0;
			temp_param[i].MotionZoneCoordinates[j][1] = 0;
			temp_param[i].MotionZoneCoordinates[j][2] = 0;
			temp_param[i].MotionZoneCoordinates[j][3] = 0;
		}
		temp_param[i].Sensitivity = 3;
		temp_param[i].SensitivityExNight = 3;
		temp_param[i].AlarmOutTime = 0;
		temp_param[i].RecordDelayTime = 0;
		temp_param[i].AlarmOutManager = 0;
		temp_param[i].EmailLink = 0;
		temp_param[i].RecordSwitch = SWITCH_ON;
		SET_BIT_BYTE(&temp_param[i].RecordLink, i);
		temp_param[i].FtpUploadSwitch = 0;
		SET_BIT_BYTE(&temp_param[i].FtpPicLinkChn, i);
		temp_param[i].PushSwitch = SWITCH_ON;
		temp_param[i].IoSwitch = SWITCH_OFF;
		temp_param[i].CloudSwitch = 0;
		temp_param[i].CloudVdSwitch = 0;
		temp_param[i].FtpUploadSwitch = 0;
		SET_BIT_BYTE(&temp_param[i].FtpVideoLinkChn, i);
		temp_param[i].LightLinkage =  SWITCH_ON;
		rs_memset_s(temp_param[i].RegionSetting, sizeof(temp_param[i].RegionSetting), 0xFF, sizeof(temp_param[i].RegionSetting));
		temp_param[i].DeterrenceLinkSwitch = 0;
		if(CIntelligent::Instance()->IsChnSupportIntType(i, E_INT_CONTROL_SMD))
		{
			if(IpcJParmManage::Instance().getFuncSwitch()->DoorBellFlag)
			{
				temp_param[i].TargetType = 1;
			}
			else
			{
				temp_param[i].TargetType = 3;
			}
			temp_param[i].SMDswitch = SWITCH_ON;
		}
		else
		{
			temp_param[i].TargetType = 0;
			temp_param[i].SMDswitch = SWITCH_OFF;
		}
		
		rs_memset_s(temp_param[i].MotionRulename, sizeof(temp_param[i].MotionRulename), 0, sizeof(temp_param[i].MotionRulename));
		rs_sprintf_s(temp_param[i].MotionRulename, sizeof(temp_param[i].MotionRulename), "MyCellMotionDetector_rule%d", i);
		rs_memset_s(temp_param[i].AnalyticsModuleName, sizeof(temp_param[i].AnalyticsModuleName), 0, sizeof(temp_param[i].AnalyticsModuleName));
		rs_sprintf_s(temp_param[i].AnalyticsModuleName, sizeof(temp_param[i].AnalyticsModuleName), "MyCellMotionDetectorModuleName%d", i);
		temp_param[i].ptzLinkageInfo.PtzLinkageEnable = 0;
		temp_param[i].ptzLinkageInfo.PtzLinkageName = 0;
		temp_param[i].ptzLinkageInfo.PtzLinkageNum = 1;
		return true;
	}
		
	bool MotionParam_Data::SetDefaultParam()
	{
		rs_memset_s(_alarmmotionPm, sizeof(_alarmmotionPm), 0, sizeof(_alarmmotionPm));
		
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			SetChannelDefaultParam(static_cast<void*>(_alarmmotionPm), i);
		}
		return true;
	}

	bool MotionParam_Data::SetDefaultParam(unsigned char chn)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(i != chn)
			{
				continue;
			}
			SetChannelDefaultParam(static_cast<void*>(_alarmmotionPm), i);
		}
		return true;
	}

	void MotionParam_Data::GetParamStructDefaultData(void *param)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			SetChannelDefaultParam(param, i);
		}
		return ;
	}
	
	
/****************************MotionParam_t end**************************/

/*********************	ODParam_Data start*************/	
	ODParam_Data::ODParam_Data():JsonparamBase(TYPE_ALARM_OD)
	{
		rs_memset_s(_alarmodPm, sizeof(_alarmodPm), 0, sizeof(_alarmodPm));
	}
	bool ODParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("ODSwitch", tMainVal, _alarmodPm[itmpChn].ODSwitch);
					Getdata4json_int("Sensitivity", tMainVal, _alarmodPm[itmpChn].Sensitivity);
					Getdata4json_int("AlarmOutTime", tMainVal, _alarmodPm[itmpChn].AlarmOutTime);
					Getdata4json_int("RecordDelayTime", tMainVal, _alarmodPm[itmpChn].RecordDelayTime);
					Getdata4json_int("AlarmOutManager", tMainVal, _alarmodPm[itmpChn].AlarmOutManager);
					Getdata4json_int("EmailLink", tMainVal, _alarmodPm[itmpChn].EmailLink);
					Getdata4json_int("RecordSwitch", tMainVal, _alarmodPm[itmpChn].RecordSwitch);
                    Getdata4json_int("RecordLink", tMainVal, _alarmodPm[itmpChn].RecordLink);
					Getdata4json_int("FtpUploadSwitch", tMainVal, _alarmodPm[itmpChn].FtpUploadSwitch);
                    Getdata4json_int("FtpPicLinkChn", tMainVal, _alarmodPm[itmpChn].FtpPicLinkChn);
					Getdata4json_int("CloudSwitch", tMainVal, _alarmodPm[itmpChn].CloudSwitch);
					Getdata4json_int("PushSwitch", tMainVal, _alarmodPm[itmpChn].PushSwitch);
					Getdata4json_int("FtpVdUploadSwitch", tMainVal, _alarmodPm[itmpChn].FtpVdUploadSwitch);
                    Getdata4json_int("FtpVideoLinkChn", tMainVal, _alarmodPm[itmpChn].FtpVideoLinkChn);
					Getdata4json_int("CloudVdSwitch", tMainVal, _alarmodPm[itmpChn].CloudVdSwitch);
					Getdata4json_int("DeterrenceLinkSwitch", tMainVal, _alarmodPm[itmpChn].DeterrenceLinkSwitch);
					Getdata4json_int("IoSwitch", tMainVal, _alarmodPm[itmpChn].IoSwitch);
					Getdata4json_ptzLinkageInfo("ptzLinkageInfo", jsonDoc, tMainVal,&_alarmodPm[itmpChn].ptzLinkageInfo);
				
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}	
		}
		return true;
	}
	bool ODParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		int itmpChn = 0;
		for(; itmpChn < MAX_CHN_NUM; itmpChn++)
		{
			hl::json::Value tobjVal(hl::json::kObjectType);
            tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
		
			tobjVal.AddMember("ODSwitch", _alarmodPm[itmpChn].ODSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("Sensitivity", _alarmodPm[itmpChn].Sensitivity, jsonDoc.GetAllocator());
			tobjVal.AddMember("AlarmOutTime", _alarmodPm[itmpChn].AlarmOutTime, jsonDoc.GetAllocator());
			tobjVal.AddMember("RecordDelayTime", _alarmodPm[itmpChn].RecordDelayTime, jsonDoc.GetAllocator());
			tobjVal.AddMember("AlarmOutManager", _alarmodPm[itmpChn].AlarmOutManager, jsonDoc.GetAllocator());
			tobjVal.AddMember("EmailLink", _alarmodPm[itmpChn].EmailLink, jsonDoc.GetAllocator());
			tobjVal.AddMember("RecordSwitch", _alarmodPm[itmpChn].RecordSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordLink", _alarmodPm[itmpChn].RecordLink, jsonDoc.GetAllocator());
			tobjVal.AddMember("FtpUploadSwitch", _alarmodPm[itmpChn].FtpUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpPicLinkChn", _alarmodPm[itmpChn].FtpPicLinkChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("CloudSwitch", _alarmodPm[itmpChn].CloudSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("PushSwitch", _alarmodPm[itmpChn].PushSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("FtpVdUploadSwitch", _alarmodPm[itmpChn].FtpVdUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVideoLinkChn", _alarmodPm[itmpChn].FtpVideoLinkChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("CloudVdSwitch", _alarmodPm[itmpChn].CloudVdSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("DeterrenceLinkSwitch", _alarmodPm[itmpChn].DeterrenceLinkSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("IoSwitch", _alarmodPm[itmpChn].IoSwitch, jsonDoc.GetAllocator());
			Add2PTZLinkageMember("ptzLinkageInfo", jsonDoc, tobjVal, &_alarmodPm[itmpChn].ptzLinkageInfo);
			
			jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		}

		return true;

	}
	bool ODParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
		RS_U8 MaxSwitch = 0;
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			SET_BIT_BYTE(&MaxSwitch, i);
		}
	
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(_alarmodPm[i].ODSwitch >= SWITCH_INVALID)
			{
				_alarmodPm[i].ODSwitch = 0;
				s8RetValue += -1;
			}
			if(_alarmodPm[i].Sensitivity > 6)
			{
				_alarmodPm[i].Sensitivity = 3;
				s8RetValue += -1;
			}
			if(_alarmodPm[i].AlarmOutTime > 6)
			{
				_alarmodPm[i].AlarmOutTime = 0;
				s8RetValue += -1;
			}
			if(_alarmodPm->RecordDelayTime > 254)
			{
				_alarmodPm[i].RecordDelayTime = 0;
				s8RetValue += -1;
			}
			if(_alarmodPm[i].AlarmOutManager > MaxSwitch)
			{
				_alarmodPm[i].AlarmOutManager = 0;
				s8RetValue += -1;
			}
			if(_alarmodPm[i].EmailLink > MaxSwitch)
			{
				_alarmodPm[i].EmailLink = 0;
				s8RetValue += -1;
			}
			if(_alarmodPm[i].RecordSwitch > MaxSwitch)
			{
				_alarmodPm[i].RecordSwitch = 0;
				s8RetValue += -1;
			}
			if(_alarmodPm[i].FtpUploadSwitch > MaxSwitch)
			{
				_alarmodPm[i].FtpUploadSwitch = 0;
				s8RetValue += -1;
			}
			if(_alarmodPm[i].CloudSwitch > MaxSwitch)
			{
				_alarmodPm[i].CloudSwitch = 0;
				s8RetValue += -1;
			}
			if(_alarmodPm[i].PushSwitch >= SWITCH_INVALID)
			{
				_alarmodPm[i].PushSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(_alarmodPm[i].DeterrenceLinkSwitch >= SWITCH_INVALID)
			{
				_alarmodPm[i].DeterrenceLinkSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(_alarmodPm[i].ptzLinkageInfo.PtzLinkageEnable >= SWITCH_INVALID)
			{
				_alarmodPm[i].ptzLinkageInfo.PtzLinkageEnable = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(_alarmodPm[i].ptzLinkageInfo.PtzLinkageName  >= 3)
			{
				_alarmodPm[i].ptzLinkageInfo.PtzLinkageName = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(_alarmodPm[i].ptzLinkageInfo.PtzLinkageNum < 1 || _alarmodPm[i].ptzLinkageInfo.PtzLinkageNum > 255)
			{
				_alarmodPm[i].ptzLinkageInfo.PtzLinkageNum = 1;
				s8RetValue += -1;
			}
		}
	
		return true;
	}
	void ODParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_alarmodPm), _alarmodPm, sizeof(_alarmodPm));
	}
	void ODParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
			for(int i = 0; i < MAX_CHN_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_alarmodPm[i], sizeof(_alarmodPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_alarmodPm, sizeof(_alarmodPm), param, sizeof(_alarmodPm));
		}
	}
	void *ODParam_Data::GetParamStructPtr()
	{
		return (void *)_alarmodPm;
	}

	#ifdef _SUPPORT_CUSTOM_CONFIG_
	bool ODParam_Data::SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn)
	{
		for(RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(!CHK_BIT_BYTE(&chn, i))
			{
				continue;
			}
			if(CustomConfig::Instance()->chkCustomparamMap(ODParam_t_ODSwitch_E))
				_alarmodPm[i].ODSwitch = pstCustomDefparam->ODParam_t_ODSwitch;	  
		}

		return true;
	}
	bool ODParam_Data::ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam)
	{
		return true;
	}
	#endif

	bool ODParam_Data::GetParamDataIsArray()	{	return true;}	
	
	void *ODParam_Data::NewParamStructPtr()
	{
		unsigned int tsz = 0;

		ODParam_t *pm = new ODParam_t[MAX_CHN_NUM];
		tsz = sizeof(ODParam_t)*MAX_CHN_NUM;
		rs_memcpy_s(pm, tsz, _alarmodPm, tsz);

		return (void *)pm;
	}

	bool ODParam_Data::SetChannelDefaultParam(void* param, RS_U8 i)
	{
		ODParam_t* temp_param = (ODParam_t *)param;

		rs_memset_s(&temp_param[i], sizeof(ODParam_t), 0, sizeof(ODParam_t));
		temp_param[i].ODSwitch = SWITCH_OFF;
		temp_param[i].Sensitivity = 3;
		temp_param[i].AlarmOutTime = 0;
		temp_param[i].RecordDelayTime = 0;
		temp_param[i].AlarmOutManager = 0;
		temp_param[i].EmailLink = 0;
		temp_param[i].RecordSwitch = RS_TRUE;
		SET_BIT_BYTE(&temp_param[i].RecordLink, i);
		temp_param[i].FtpUploadSwitch = 0;
		SET_BIT_BYTE(&temp_param[i].FtpPicLinkChn, i);
		temp_param[i].CloudSwitch = 0;
		temp_param[i].PushSwitch = SWITCH_OFF;
		temp_param[i].FtpVdUploadSwitch = 0;
		SET_BIT_BYTE(&temp_param[i].FtpVideoLinkChn, i);
		temp_param[i].CloudVdSwitch = 0;
		temp_param[i].DeterrenceLinkSwitch = SWITCH_OFF;
		temp_param[i].IoSwitch = SWITCH_OFF;
		temp_param[i].ptzLinkageInfo.PtzLinkageEnable = 0;
		temp_param[i].ptzLinkageInfo.PtzLinkageName = 0;
		temp_param[i].ptzLinkageInfo.PtzLinkageNum = 1;
		return true;
	}
		
	bool ODParam_Data::SetDefaultParam()
	{
		rs_memset_s(_alarmodPm, sizeof(_alarmodPm), 0, sizeof(_alarmodPm));
		
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			SetChannelDefaultParam(static_cast<void*>(_alarmodPm), i);
		}
		return true;
	}

	bool ODParam_Data::SetDefaultParam(unsigned char chn)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(i != chn)
			{
				continue;
			}
			SetChannelDefaultParam(static_cast<void*>(_alarmodPm), i);
		}
		return true;
	}

	void ODParam_Data::GetParamStructDefaultData(void *param)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			SetChannelDefaultParam(param, i);
		}
		return ;
	}
	

/*********************	ODParam_Data end*************/	

/*********************	NetAbnormalParam_Data end*************/ 
	NetAbnormalParam_Data::NetAbnormalParam_Data():JsonparamBase(TYPE_ALARM_NET)
	{
		rs_memset_s(&_alarmAbnormalPm, sizeof(NetAbnormalParam_t), 0, sizeof(NetAbnormalParam_t));
	}
	bool NetAbnormalParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("netBreakSwitch", tMainVal, _alarmAbnormalPm.netBreakSwitch);
					Getdata4json_int("ipPusableSwitch", tMainVal, _alarmAbnormalPm.ipPusableSwitch);
					Getdata4json_arr("netBreakAlarmOut", jsonDoc, tMainVal, _alarmAbnormalPm.netBreakAlarmOut, 
						sizeof(_alarmAbnormalPm.netBreakAlarmOut)/sizeof(_alarmAbnormalPm.netBreakAlarmOut[0]));
					Getdata4json_arr("ipPusableAlarmOut", jsonDoc, tMainVal, _alarmAbnormalPm.ipPusableAlarmOut, 
						sizeof(_alarmAbnormalPm.ipPusableAlarmOut)/sizeof(_alarmAbnormalPm.ipPusableAlarmOut[0]));
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}	
		}
		
		return true;
	}
	bool NetAbnormalParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		int itmpChn = 0;
	
        tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
		tobjVal.AddMember("netBreakSwitch", _alarmAbnormalPm.netBreakSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("ipPusableSwitch", _alarmAbnormalPm.ipPusableSwitch, jsonDoc.GetAllocator());
		AddArrMember("netBreakAlarmOut", jsonDoc, tobjVal, _alarmAbnormalPm.netBreakAlarmOut, 
						sizeof(_alarmAbnormalPm.netBreakAlarmOut)/sizeof(_alarmAbnormalPm.netBreakAlarmOut[0]));
		AddArrMember("ipPusableAlarmOut", jsonDoc, tobjVal, _alarmAbnormalPm.ipPusableAlarmOut, 
						sizeof(_alarmAbnormalPm.ipPusableAlarmOut)/sizeof(_alarmAbnormalPm.ipPusableAlarmOut[0]));
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());

		return true;
		
	}
	bool NetAbnormalParam_Data::SetDefaultParam()
	{
		return true;
	}
	bool NetAbnormalParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
		int i=0;

		if(_alarmAbnormalPm.netBreakSwitch<0 || _alarmAbnormalPm.netBreakSwitch>1)
		{
			_alarmAbnormalPm.netBreakSwitch = 0;
			s8RetValue += -1;
		}
		if(_alarmAbnormalPm.ipPusableSwitch<0 || _alarmAbnormalPm.ipPusableSwitch>1)
		{
			_alarmAbnormalPm.ipPusableSwitch = 0;
			s8RetValue += -1;
		}
		for(i=0; i<4; i++)
		{
			if(_alarmAbnormalPm.netBreakAlarmOut[i]<0 || _alarmAbnormalPm.netBreakAlarmOut[i]>1)
			{
				_alarmAbnormalPm.netBreakAlarmOut[i] = 0;
				s8RetValue += -1;
			}

			if(_alarmAbnormalPm.ipPusableAlarmOut[i]<0 || _alarmAbnormalPm.ipPusableAlarmOut[i]>1)
			{
				_alarmAbnormalPm.ipPusableAlarmOut[i] = 0;
				s8RetValue += -1;
			}
		}
		return	true;
	}
	
	void NetAbnormalParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(NetAbnormalParam_t), &_alarmAbnormalPm, sizeof(NetAbnormalParam_t));
	}
	
	void NetAbnormalParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_alarmAbnormalPm,  sizeof(NetAbnormalParam_t), param,  sizeof(NetAbnormalParam_t));
	}
	void *NetAbnormalParam_Data::GetParamStructPtr()
	{
		return (void *)&_alarmAbnormalPm;
	}
		
/*********************	NetAbnormalParam_Data end*************/ 
	
/*********************	MotionPirParam_Data start *****************/
	MotionPirParam_Data::MotionPirParam_Data():JsonparamBase(TYPE_ALARM_PIR_MOTION)
	{
		rs_memset_s(_alarmpirmotionPm, sizeof(_alarmpirmotionPm), 0, sizeof(_alarmpirmotionPm));
	}
	
	bool MotionPirParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("MotionPirSwitch", tMainVal, _alarmpirmotionPm[itmpChn].MotionPirSwitch);
					Getdata4json_int("Sensitivity", tMainVal, _alarmpirmotionPm[itmpChn].Sensitivity);
					Getdata4json_arr("RegionSetting", jsonDoc, tMainVal, _alarmpirmotionPm[itmpChn].RegionSetting, 
						sizeof(_alarmpirmotionPm[itmpChn].RegionSetting)/sizeof(_alarmpirmotionPm[itmpChn].RegionSetting[0]));
					Getdata4json_int("AlarmOutTime", tMainVal, _alarmpirmotionPm[itmpChn].AlarmOutTime);
					Getdata4json_int("RecordDelayTime", tMainVal, _alarmpirmotionPm[itmpChn].RecordDelayTime);
					Getdata4json_int("AlarmOutManager", tMainVal, _alarmpirmotionPm[itmpChn].AlarmOutManager);
					Getdata4json_int("EmailLink", tMainVal, _alarmpirmotionPm[itmpChn].EmailLink);
					Getdata4json_int("RecordSwitch", tMainVal, _alarmpirmotionPm[itmpChn].RecordSwitch);
                    Getdata4json_int("RecordLink", tMainVal, _alarmpirmotionPm[itmpChn].RecordLink);
					Getdata4json_int("FtpUploadSwitch", tMainVal, _alarmpirmotionPm[itmpChn].FtpUploadSwitch);
                    Getdata4json_int("FtpPicLinkChn", tMainVal, _alarmpirmotionPm[itmpChn].FtpPicLinkChn);
					Getdata4json_int("PushSwitch", tMainVal, _alarmpirmotionPm[itmpChn].PushSwitch);
					Getdata4json_int("CloudSwitch", tMainVal, _alarmpirmotionPm[itmpChn].CloudSwitch);
					Getdata4json_int("OnvifSensitivity", tMainVal, _alarmpirmotionPm[itmpChn].OnvifSensitivity);
					Getdata4json_int("LightLinkage", tMainVal, _alarmpirmotionPm[itmpChn].LightLinkage);
					Getdata4json_int("FtpVdUploadSwitch", tMainVal, _alarmpirmotionPm[itmpChn].FtpVdUploadSwitch);
                    Getdata4json_int("FtpVideoLinkChn", tMainVal, _alarmpirmotionPm[itmpChn].FtpVideoLinkChn);
					Getdata4json_int("CloudVdSwitch", tMainVal, _alarmpirmotionPm[itmpChn].CloudVdSwitch);
					Getdata4json_int("DeterrenceLinkSwitch", tMainVal, _alarmpirmotionPm[itmpChn].DeterrenceLinkSwitch);
					Getdata4json_int("IoSwitch", tMainVal, _alarmpirmotionPm[itmpChn].IoSwitch);
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}	
		}
		return true;
	}
	bool MotionPirParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		int itmpChn = 0;
		for(; itmpChn < MAX_CHN_NUM; itmpChn++)
		{
			hl::json::Value tobjVal(hl::json::kObjectType);
			tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("MotionPirSwitch", _alarmpirmotionPm[itmpChn].MotionPirSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("Sensitivity", _alarmpirmotionPm[itmpChn].Sensitivity, jsonDoc.GetAllocator());
			AddArrMember("RegionSetting", jsonDoc, tobjVal, _alarmpirmotionPm[itmpChn].RegionSetting, 
							sizeof(_alarmpirmotionPm[itmpChn].RegionSetting)/sizeof(_alarmpirmotionPm[itmpChn].RegionSetting[0]));
			tobjVal.AddMember("AlarmOutTime", _alarmpirmotionPm[itmpChn].AlarmOutTime, jsonDoc.GetAllocator());
			tobjVal.AddMember("RecordDelayTime", _alarmpirmotionPm[itmpChn].RecordDelayTime, jsonDoc.GetAllocator());
			tobjVal.AddMember("AlarmOutManager", _alarmpirmotionPm[itmpChn].AlarmOutManager, jsonDoc.GetAllocator());
			tobjVal.AddMember("EmailLink", _alarmpirmotionPm[itmpChn].EmailLink, jsonDoc.GetAllocator());
			tobjVal.AddMember("RecordSwitch", _alarmpirmotionPm[itmpChn].RecordSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordLink", _alarmpirmotionPm[itmpChn].RecordLink, jsonDoc.GetAllocator());
			tobjVal.AddMember("FtpUploadSwitch", _alarmpirmotionPm[itmpChn].FtpUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpPicLinkChn", _alarmpirmotionPm[itmpChn].FtpPicLinkChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("PushSwitch", _alarmpirmotionPm[itmpChn].PushSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("CloudSwitch", _alarmpirmotionPm[itmpChn].CloudSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("OnvifSensitivity", _alarmpirmotionPm[itmpChn].OnvifSensitivity, jsonDoc.GetAllocator());
			tobjVal.AddMember("LightLinkage", _alarmpirmotionPm[itmpChn].LightLinkage, jsonDoc.GetAllocator());
			tobjVal.AddMember("FtpVdUploadSwitch", _alarmpirmotionPm[itmpChn].FtpVdUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVideoLinkChn", _alarmpirmotionPm[itmpChn].FtpVideoLinkChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("CloudVdSwitch", _alarmpirmotionPm[itmpChn].CloudVdSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("DeterrenceLinkSwitch", _alarmpirmotionPm[itmpChn].DeterrenceLinkSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("IoSwitch", _alarmpirmotionPm[itmpChn].IoSwitch, jsonDoc.GetAllocator());
			
			jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		}

		return true;
	}
	bool MotionPirParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
		RS_U8 MaxSwitch = 0;
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			SET_BIT_BYTE(&MaxSwitch, i);
		}

		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(_alarmpirmotionPm[i].MotionPirSwitch > SWITCH_INVALID)
			{
				_alarmpirmotionPm[i].MotionPirSwitch = 0;
				s8RetValue += -1;
			}
			if(_alarmpirmotionPm[i].Sensitivity > 7)
			{
				_alarmpirmotionPm[i].Sensitivity = 5;
				s8RetValue += -1;
			}
			if(_alarmpirmotionPm[i].AlarmOutTime > 6)
			{
				_alarmpirmotionPm[i].AlarmOutTime = 0;
				s8RetValue += -1;
			}
			if(_alarmpirmotionPm->RecordDelayTime > 254)
			{
				_alarmpirmotionPm[i].RecordDelayTime = 0;
				s8RetValue += -1;
			}
			if(_alarmpirmotionPm[i].AlarmOutManager > MaxSwitch)
			{
				_alarmpirmotionPm[i].AlarmOutManager = 0;
				s8RetValue += -1;
			}
			if(_alarmpirmotionPm[i].EmailLink > MaxSwitch)
			{
				_alarmpirmotionPm[i].EmailLink = 0;
				s8RetValue += -1;
			}
			if(_alarmpirmotionPm[i].RecordSwitch > MaxSwitch)
			{
				_alarmpirmotionPm[i].RecordSwitch = 0;
				s8RetValue += -1;
			}
			if(_alarmpirmotionPm[i].FtpUploadSwitch > MaxSwitch)
			{
				_alarmpirmotionPm[i].FtpUploadSwitch = 0;
				s8RetValue += -1;
			}
			if(_alarmpirmotionPm[i].PushSwitch >= SWITCH_INVALID)
			{
				_alarmpirmotionPm[i].PushSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(_alarmpirmotionPm[i].CloudSwitch > MaxSwitch)
			{
				_alarmpirmotionPm[i].CloudSwitch = 0;
				s8RetValue += -1;
			}
			if(_alarmpirmotionPm[i].LightLinkage >= SWITCH_INVALID)
			{
				_alarmpirmotionPm[i].LightLinkage = SWITCH_ON;
				s8RetValue += -1;
			}
			if(_alarmpirmotionPm[i].DeterrenceLinkSwitch >= SWITCH_INVALID)
			{
				_alarmpirmotionPm[i].DeterrenceLinkSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
		}
	
		return true;
	}
	
	void MotionPirParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_alarmpirmotionPm), _alarmpirmotionPm, sizeof(_alarmpirmotionPm));
	}
	void MotionPirParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
			for(int i = 0; i < MAX_CHN_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_alarmpirmotionPm[i], sizeof(_alarmpirmotionPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_alarmpirmotionPm, sizeof(_alarmpirmotionPm), param, sizeof(_alarmpirmotionPm));
		}
	}	
	void *MotionPirParam_Data::GetParamStructPtr()
	{
		return (void *)_alarmpirmotionPm;
	}

	bool MotionPirParam_Data::GetParamDataIsArray()	{	return true;}	
	
	void *MotionPirParam_Data::NewParamStructPtr()
	{
		unsigned int tsz = 0;

		MotionPirParam_t *pm = new MotionPirParam_t[MAX_CHN_NUM];
		tsz = sizeof(MotionPirParam_t)*MAX_CHN_NUM;
		rs_memcpy_s(pm, tsz, _alarmpirmotionPm, tsz);

		return (void *)pm;
	}

	bool MotionPirParam_Data::SetChannelDefaultParam(void* param, RS_U8 i)
	{
		MotionPirParam_t* temp_param = (MotionPirParam_t *)param;

		temp_param[i].MotionPirSwitch = SWITCH_OFF;
		temp_param[i].Sensitivity = 3;
		temp_param[i].AlarmOutTime = 0;
		temp_param[i].RecordDelayTime = 0;
		temp_param[i].AlarmOutManager = 0;
		temp_param[i].EmailLink = 0;
		temp_param[i].RecordSwitch = RS_TRUE;
		SET_BIT_BYTE(&temp_param[i].RecordLink, i);
		temp_param[i].FtpUploadSwitch = 0;
		SET_BIT_BYTE(&temp_param[i].FtpPicLinkChn, i);
		temp_param[i].CloudSwitch = 0;
		temp_param[i].PushSwitch = SWITCH_OFF;
		temp_param[i].FtpVdUploadSwitch = 0;
		SET_BIT_BYTE(&temp_param[i].FtpVideoLinkChn, i);
		temp_param[i].CloudVdSwitch = 0;
		temp_param[i].LightLinkage =  SWITCH_ON;
		temp_param[i].DeterrenceLinkSwitch = SWITCH_OFF;
		temp_param[i].IoSwitch = SWITCH_OFF;
		rs_memset_s(temp_param[i].RegionSetting, sizeof(temp_param[i].RegionSetting), 0xff, sizeof(temp_param[i].RegionSetting));
		return true;
	}
	bool MotionPirParam_Data::SetDefaultParam()
	{
		rs_memset_s(_alarmpirmotionPm, sizeof(_alarmpirmotionPm), 0, sizeof(_alarmpirmotionPm));
		
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			SetChannelDefaultParam(static_cast<void*>(_alarmpirmotionPm), i);
		}
		return true;
	}

	bool MotionPirParam_Data::SetDefaultParam(unsigned char chn)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(i != chn)
			{
				continue;
			}
			SetChannelDefaultParam(static_cast<void*>(_alarmpirmotionPm), i);
		}
		return true;
	}

	void MotionPirParam_Data::GetParamStructDefaultData(void *param)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			SetChannelDefaultParam(param, i);
		}
		return ;
	}
/*********************	MotionPirParam_Data end *****************/

/*********************	SoundDetectionParam_Data start ***************/
	SoundDetectionParam_Data::SoundDetectionParam_Data():JsonparamBase(TYPE_SOUND_DETECTION)
	{
		rs_memset_s(_alarmsounddetPm, sizeof(_alarmsounddetPm), 0, sizeof(_alarmsounddetPm));
	}
	bool SoundDetectionParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("AudioAlarmSwitch", tMainVal, _alarmsounddetPm[itmpChn].AudioAlarmSwitch);
					Getdata4json_int("RiseSwitch", tMainVal, _alarmsounddetPm[itmpChn].RiseSwitch);
					Getdata4json_int("SoundIntensity", tMainVal, _alarmsounddetPm[itmpChn].SoundIntensity);
					Getdata4json_int("RiseSensitivity", tMainVal, _alarmsounddetPm[itmpChn].RiseSensitivity);
					Getdata4json_int("DeclineSensitivity", tMainVal, _alarmsounddetPm[itmpChn].DeclineSensitivity);
					Getdata4json_int("DeclineSwitch", tMainVal, _alarmsounddetPm[itmpChn].DeclineSwitch);
					Getdata4json_int("AlarmOut", tMainVal, _alarmsounddetPm[itmpChn].AlarmOut);
					Getdata4json_int("AlarmOutTime", tMainVal, _alarmsounddetPm[itmpChn].AlarmOutTime);
					Getdata4json_int("RecordSwitch", tMainVal, _alarmsounddetPm[itmpChn].RecordSwitch);
                    Getdata4json_int("RecordLink", tMainVal, _alarmsounddetPm[itmpChn].RecordLink);
					Getdata4json_int("RecordDelayTime", tMainVal, _alarmsounddetPm[itmpChn].RecordDelayTime);
					Getdata4json_int("EmailLink", tMainVal, _alarmsounddetPm[itmpChn].EmailLink);
					Getdata4json_int("FtpUploadSwitch", tMainVal, _alarmsounddetPm[itmpChn].FtpUploadSwitch);
                    Getdata4json_int("FtpPicLinkChn", tMainVal, _alarmsounddetPm[itmpChn].FtpPicLinkChn);
					Getdata4json_int("AudioInputEnable", tMainVal, _alarmsounddetPm[itmpChn].AudioInputEnable);
					Getdata4json_int("AlarmAudioLink", tMainVal, _alarmsounddetPm[itmpChn].AlarmAudioLink);
					dataTransfer_base64("TimeSchedule", jsonDoc, tMainVal, _alarmsounddetPm[itmpChn].TimeSchedule, sizeof(_alarmsounddetPm[itmpChn].TimeSchedule));
					Getdata4json_int("CloudSwitch", tMainVal, _alarmsounddetPm[itmpChn].CloudSwitch);
					Getdata4json_charstring("AlarmAudioName", tMainVal, _alarmsounddetPm[itmpChn].AlarmAudioName, sizeof(_alarmsounddetPm[itmpChn].AlarmAudioName));
					Getdata4json_int("FtpVdUploadSwitch", tMainVal, _alarmsounddetPm[itmpChn].FtpVdUploadSwitch);
                    Getdata4json_int("FtpVideoLinkChn", tMainVal, _alarmsounddetPm[itmpChn].FtpVideoLinkChn);
					Getdata4json_int("CloudVdSwitch", tMainVal, _alarmsounddetPm[itmpChn].CloudVdSwitch);
					Getdata4json_int("DeterrenceLinkSwitch", tMainVal, _alarmsounddetPm[itmpChn].DeterrenceLinkSwitch);
					Getdata4json_int("IoSwitch", tMainVal, _alarmsounddetPm[itmpChn].IoSwitch);
				
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}	
		}
		return true;
	}
	bool SoundDetectionParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		int itmpChn = 0;
		for(; itmpChn < MAX_CHN_NUM; itmpChn++)
		{
			hl::json::Value tobjVal(hl::json::kObjectType);
			tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());		
			tobjVal.AddMember("AudioAlarmSwitch", _alarmsounddetPm[itmpChn].AudioAlarmSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("RiseSwitch", _alarmsounddetPm[itmpChn].RiseSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("SoundIntensity", _alarmsounddetPm[itmpChn].SoundIntensity, jsonDoc.GetAllocator());
			tobjVal.AddMember("RiseSensitivity", _alarmsounddetPm[itmpChn].RiseSensitivity, jsonDoc.GetAllocator());
			tobjVal.AddMember("DeclineSensitivity", _alarmsounddetPm[itmpChn].DeclineSensitivity, jsonDoc.GetAllocator());
			tobjVal.AddMember("DeclineSwitch", _alarmsounddetPm[itmpChn].DeclineSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("AlarmOut", _alarmsounddetPm[itmpChn].AlarmOut, jsonDoc.GetAllocator());
			tobjVal.AddMember("AlarmOutTime", _alarmsounddetPm[itmpChn].AlarmOutTime, jsonDoc.GetAllocator());
			tobjVal.AddMember("RecordSwitch", _alarmsounddetPm[itmpChn].RecordSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordLink", _alarmsounddetPm[itmpChn].RecordLink, jsonDoc.GetAllocator());
			tobjVal.AddMember("RecordDelayTime", _alarmsounddetPm[itmpChn].RecordDelayTime, jsonDoc.GetAllocator());
			tobjVal.AddMember("EmailLink", _alarmsounddetPm[itmpChn].EmailLink, jsonDoc.GetAllocator());
			tobjVal.AddMember("FtpUploadSwitch", _alarmsounddetPm[itmpChn].FtpUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpPicLinkChn", _alarmsounddetPm[itmpChn].FtpPicLinkChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("AudioInputEnable", _alarmsounddetPm[itmpChn].AudioInputEnable, jsonDoc.GetAllocator());
			tobjVal.AddMember("AlarmAudioLink", _alarmsounddetPm[itmpChn].AlarmAudioLink, jsonDoc.GetAllocator());
			dataTransfer_debase64("TimeSchedule", jsonDoc, tobjVal, _alarmsounddetPm[itmpChn].TimeSchedule);
			tobjVal.AddMember("CloudSwitch", _alarmsounddetPm[itmpChn].CloudSwitch, jsonDoc.GetAllocator());
			Add2stringMember("AlarmAudioName", tobjVal, jsonDoc, _alarmsounddetPm[itmpChn].AlarmAudioName);
			tobjVal.AddMember("FtpVdUploadSwitch", _alarmsounddetPm[itmpChn].FtpVdUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVideoLinkChn", _alarmsounddetPm[itmpChn].FtpVideoLinkChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("CloudVdSwitch", _alarmsounddetPm[itmpChn].CloudVdSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("DeterrenceLinkSwitch", _alarmsounddetPm[itmpChn].DeterrenceLinkSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("IoSwitch", _alarmsounddetPm[itmpChn].IoSwitch, jsonDoc.GetAllocator());

			jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		}
		
		return true;
	}
	bool SoundDetectionParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
		RS_U8 MaxSwitch = 0;
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			SET_BIT_BYTE(&MaxSwitch, i);
		}

		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(_alarmsounddetPm[i].AudioAlarmSwitch > SWITCH_INVALID)
			{
				_alarmsounddetPm[i].AudioAlarmSwitch = 0;
				s8RetValue += -1;
			}
			if(_alarmsounddetPm[i].RiseSwitch > SWITCH_INVALID)
			{
				_alarmsounddetPm[i].RiseSwitch = 0;
				s8RetValue += -1;
			}
			if(_alarmsounddetPm[i].RiseSensitivity > 100 || _alarmsounddetPm[i].RiseSensitivity< 1)
			{
				_alarmsounddetPm[i].RiseSensitivity = 50;
				s8RetValue += -1;
			}
			if(_alarmsounddetPm[i].DeclineSwitch> SWITCH_INVALID)
			{
				_alarmsounddetPm[i].DeclineSwitch = 0;
				s8RetValue += -1;
			}
			if(_alarmsounddetPm[i].DeclineSensitivity > 100 || _alarmsounddetPm[i].DeclineSensitivity< 1)
			{
				_alarmsounddetPm[i].DeclineSensitivity = 50;
				s8RetValue += -1;
			}
			if(_alarmsounddetPm[i].SoundIntensity> 100 || _alarmsounddetPm[i].SoundIntensity< 1)
			{
				_alarmsounddetPm[i].SoundIntensity = 50;
				s8RetValue += -1;
			}
			if(_alarmsounddetPm[i].AlarmOut > MaxSwitch)
			{
				_alarmsounddetPm[i].AlarmOut = 0;
				s8RetValue += -1;
			}
			if(_alarmsounddetPm[i].AlarmOutTime > 6)
			{
				_alarmsounddetPm[i].AlarmOutTime = 0;
				s8RetValue += -1;
			}
			if(_alarmsounddetPm[i].RecordSwitch > MaxSwitch)
			{
				_alarmsounddetPm[i].RecordSwitch = 0;
				s8RetValue += -1;
			}
			if(_alarmsounddetPm->RecordDelayTime > 254)
			{
				_alarmsounddetPm[i].RecordDelayTime = 0;
				s8RetValue += -1;
			}
			if(_alarmsounddetPm[i].EmailLink > MaxSwitch)
			{
				_alarmsounddetPm[i].EmailLink = 0;
				s8RetValue += -1;
			}
			if(_alarmsounddetPm[i].FtpUploadSwitch > MaxSwitch)
			{
				_alarmsounddetPm[i].FtpUploadSwitch = 0;
				s8RetValue += -1;
			}
			if(_alarmsounddetPm[i].AudioInputEnable >= SWITCH_INVALID)
			{
				_alarmsounddetPm[i].AudioInputEnable = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(_alarmsounddetPm[i].DeterrenceLinkSwitch >= SWITCH_INVALID)
			{
				_alarmsounddetPm[i].DeterrenceLinkSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
		}
	
		return true;
	}
	void SoundDetectionParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_alarmsounddetPm), _alarmsounddetPm, sizeof(_alarmsounddetPm));
	}
	void SoundDetectionParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
			for(int i = 0; i < MAX_CHN_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_alarmsounddetPm[i], sizeof(_alarmsounddetPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_alarmsounddetPm, sizeof(_alarmsounddetPm), param, sizeof(_alarmsounddetPm));
		}
	}
	void *SoundDetectionParam_Data::GetParamStructPtr()
	{
		return _alarmsounddetPm;
	}

	bool SoundDetectionParam_Data::GetParamDataIsArray()	{	return true;}	
	
	void *SoundDetectionParam_Data::NewParamStructPtr()
	{
		unsigned int tsz = 0;

		SoundDetectionParam_t *pm = new SoundDetectionParam_t[MAX_CHN_NUM];
		tsz = sizeof(SoundDetectionParam_t)*MAX_CHN_NUM;
		rs_memcpy_s(pm, tsz, _alarmsounddetPm, tsz);

		return (void *)pm;
	}

	bool SoundDetectionParam_Data::SetChannelDefaultParam(void* param, RS_U8 i)
	{
		SoundDetectionParam_t* temp_param = (SoundDetectionParam_t *)param;

		rs_memset_s(&temp_param[i], sizeof(SoundDetectionParam_t), 0, sizeof(SoundDetectionParam_t));
		temp_param[i].AudioAlarmSwitch = SWITCH_OFF;
		temp_param[i].RiseSwitch =  SWITCH_OFF;
		temp_param[i].RiseSensitivity = 50;
		temp_param[i].DeclineSwitch = SWITCH_OFF;
		temp_param[i].DeclineSensitivity = 50;
		temp_param[i].SoundIntensity = 50;
		temp_param[i].AlarmOut = 0;
		temp_param[i].AlarmOutTime = 0;
		temp_param[i].RecordSwitch = 0;
		SET_BIT(&temp_param[i].RecordLink, i);
		temp_param[i].RecordDelayTime = 0;
		temp_param[i].EmailLink = 0;
		temp_param[i].FtpUploadSwitch = 0;
		SET_BIT(&temp_param[i].FtpPicLinkChn, i);
		temp_param[i].CloudSwitch = 0;
		temp_param[i].FtpVdUploadSwitch = 0;
		SET_BIT(&temp_param[i].FtpVideoLinkChn, i);
		temp_param[i].CloudVdSwitch = 0;
		temp_param[i].AudioInputEnable = SWITCH_OFF;
		temp_param[i].DeterrenceLinkSwitch = SWITCH_OFF;
		rs_memset_s(temp_param[i].TimeSchedule, sizeof(temp_param[i].TimeSchedule), 0xff, sizeof(_alarmsounddetPm[i].TimeSchedule));

		return true;
	}
		
	bool SoundDetectionParam_Data::SetDefaultParam()
	{
		rs_memset_s(_alarmsounddetPm, sizeof(_alarmsounddetPm), 0, sizeof(_alarmsounddetPm));
		
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			SetChannelDefaultParam(static_cast<void*>(_alarmsounddetPm), i);
		}
		return true;
	}

	bool SoundDetectionParam_Data::SetDefaultParam(unsigned char chn)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(i != chn)
			{
				continue;
			}
			SetChannelDefaultParam(static_cast<void*>(_alarmsounddetPm), i);
		}
		return true;
	}

	void SoundDetectionParam_Data::GetParamStructDefaultData(void *param)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			SetChannelDefaultParam(param, i);
		}
		return ;
	}

/*********************	SoundDetectionParam_Data end *****************/
/*********************	FireDetectionParam_Data start *****************/		
	FireDetectionParam_Data::FireDetectionParam_Data():JsonparamBase(TYPE_ALARM_FIRE)
	{
		rs_memset_s(&_alarmFireDetecPm, sizeof(_alarmFireDetecPm), 0, sizeof(_alarmFireDetecPm));
	}
	bool FireDetectionParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("ChnSwitch", tMainVal, _alarmFireDetecPm.ChnSwitch);      
					Getdata4json_int("Sensitive", tMainVal, _alarmFireDetecPm.Sensitive);    

					Getdata4json_int("AlarmOutTime", tMainVal, _alarmFireDetecPm.AlarmOutTime);      
					Getdata4json_int("RecordDelayTime", tMainVal, _alarmFireDetecPm.RecordDelayTime);    
					Getdata4json_int("RecordSwitch", tMainVal, _alarmFireDetecPm.RecordSwitch);  
                    Getdata4json_int("RecordLink", tMainVal, _alarmFireDetecPm.RecordLink);
					Getdata4json_int("AlarmOutLinkChn", tMainVal, _alarmFireDetecPm.AlarmOutLinkChn);     
					Getdata4json_int("EmailLink", tMainVal, _alarmFireDetecPm.EmailLink);     
					Getdata4json_int("FtpUploadSwitch", tMainVal, _alarmFireDetecPm.FtpUploadSwitch);  
                    Getdata4json_int("FtpPicLinkChn", tMainVal, _alarmFireDetecPm.FtpPicLinkChn);
					Getdata4json_int("CloudSwitch", tMainVal, _alarmFireDetecPm.CloudSwitch);     
					Getdata4json_int("PushSwitch", tMainVal, _alarmFireDetecPm.PushSwitch);    
					Getdata4json_int("FtpVdUploadSwitch", tMainVal, _alarmFireDetecPm.FtpVdUploadSwitch);  
                    Getdata4json_int("FtpVideoLinkChn", tMainVal, _alarmFireDetecPm.FtpVideoLinkChn);
					Getdata4json_int("CloudVdSwitch", tMainVal, _alarmFireDetecPm.CloudVdSwitch);    
					Getdata4json_int("DeterrenceLinkSwitch", tMainVal, _alarmFireDetecPm.DeterrenceLinkSwitch);	
					Getdata4json_int("IoSwitch", tMainVal, _alarmFireDetecPm.IoSwitch);
					
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}	
		}
		
		return true;
	}	
	bool FireDetectionParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		int itmpChn = 0;
	
		tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
		tobjVal.AddMember("ChnSwitch", _alarmFireDetecPm.ChnSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("Sensitive", _alarmFireDetecPm.Sensitive, jsonDoc.GetAllocator());

		tobjVal.AddMember("AlarmOutTime", _alarmFireDetecPm.AlarmOutTime, jsonDoc.GetAllocator());
		tobjVal.AddMember("RecordDelayTime", _alarmFireDetecPm.RecordDelayTime, jsonDoc.GetAllocator());
		tobjVal.AddMember("RecordSwitch", _alarmFireDetecPm.RecordSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("RecordLink", _alarmFireDetecPm.RecordLink, jsonDoc.GetAllocator());
		tobjVal.AddMember("AlarmOutLinkChn", _alarmFireDetecPm.AlarmOutLinkChn, jsonDoc.GetAllocator());
		tobjVal.AddMember("EmailLink", _alarmFireDetecPm.EmailLink, jsonDoc.GetAllocator());
		tobjVal.AddMember("FtpUploadSwitch", _alarmFireDetecPm.FtpUploadSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("FtpPicLinkChn", _alarmFireDetecPm.FtpPicLinkChn, jsonDoc.GetAllocator());
		tobjVal.AddMember("CloudSwitch", _alarmFireDetecPm.CloudSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("PushSwitch", _alarmFireDetecPm.PushSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("FtpVdUploadSwitch", _alarmFireDetecPm.FtpVdUploadSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("FtpVideoLinkChn", _alarmFireDetecPm.FtpVideoLinkChn, jsonDoc.GetAllocator());
		tobjVal.AddMember("CloudVdSwitch", _alarmFireDetecPm.CloudVdSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("DeterrenceLinkSwitch", _alarmFireDetecPm.DeterrenceLinkSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("IoSwitch", _alarmFireDetecPm.IoSwitch, jsonDoc.GetAllocator());
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());

		return true;
	}
	bool FireDetectionParam_Data::SetDefaultParam()
	{
		rs_memset_s(&_alarmFireDetecPm, sizeof(FireDetectionParam_t), 0, sizeof(FireDetectionParam_t));
    #ifdef _SUPPORT_THERMAL_
		_alarmFireDetecPm.Sensitive = 50;
		_alarmFireDetecPm.EmailLink = 0;
        _alarmFireDetecPm.FtpUploadSwitch = SWITCH_OFF;
        SET_BIT(&_alarmFireDetecPm.FtpPicLinkChn, MAX_OPTICAL_CHN_NUM);
        _alarmFireDetecPm.FtpVdUploadSwitch = SWITCH_OFF;
        SET_BIT(&_alarmFireDetecPm.FtpVideoLinkChn, MAX_OPTICAL_CHN_NUM);
        _alarmFireDetecPm.CloudSwitch = SWITCH_OFF;
		SET_BIT(&_alarmFireDetecPm.CloudVdSwitch, MAX_OPTICAL_CHN_NUM);
        _alarmFireDetecPm.RecordSwitch = 1;
        SET_BIT(&_alarmFireDetecPm.RecordLink, MAX_OPTICAL_CHN_NUM);
		_alarmFireDetecPm.DeterrenceLinkSwitch = SWITCH_OFF;
		_alarmFireDetecPm.IoSwitch = SWITCH_OFF;
	#endif
		return true;
	
	}
	bool FireDetectionParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;

        if(_alarmFireDetecPm.Sensitive < 1 || _alarmFireDetecPm.Sensitive > 100)
		{
			_alarmFireDetecPm.Sensitive = 50;
			s8RetValue += -1;
		}

        return true;
	}
	void FireDetectionParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_alarmFireDetecPm), &_alarmFireDetecPm, sizeof(_alarmFireDetecPm));
	}
	void FireDetectionParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_alarmFireDetecPm, sizeof(_alarmFireDetecPm), param, sizeof(_alarmFireDetecPm));
	}
	void *FireDetectionParam_Data::GetParamStructPtr()
	{
		return (void *)&_alarmFireDetecPm;
	}
	bool FireDetectionParam_Data::SetChannelDefaultParam(void* param)
	{
		FireDetectionParam_t* temp_param = (FireDetectionParam_t *)param;	
		rs_memset_s(&temp_param[0], sizeof(FireDetectionParam_t), 0, sizeof(FireDetectionParam_t));
	#ifdef _SUPPORT_THERMAL_
		temp_param->Sensitive = 50;
		temp_param->AlarmOutTime = 0;
		temp_param->RecordDelayTime = 0;
		temp_param->RecordSwitch = 1;
		SET_BIT(&temp_param->RecordLink, MAX_OPTICAL_CHN_NUM);
		temp_param->EmailLink = 0;
		temp_param->FtpUploadSwitch = 0;
		SET_BIT(&temp_param->FtpPicLinkChn, MAX_OPTICAL_CHN_NUM);
        temp_param->CloudSwitch = 0;
		temp_param->PushSwitch = SWITCH_OFF;
		temp_param->FtpVdUploadSwitch = 0;
		SET_BIT(&temp_param->FtpVideoLinkChn, MAX_OPTICAL_CHN_NUM);
		SET_BIT(&temp_param->CloudVdSwitch, MAX_OPTICAL_CHN_NUM);
        temp_param->DeterrenceLinkSwitch = SWITCH_OFF;
		temp_param->IoSwitch = SWITCH_OFF;
	#endif
		return true;
	}
	void FireDetectionParam_Data::GetParamStructDefaultData(void *param)
	{
		SetChannelDefaultParam(param);
		return ;
	}
/*********************	FireDetectionParam_Data end *****************/
/*********************	MeasureParam_Data start *****************/	
	MeasureParam_Data::MeasureParam_Data():JsonparamBase(TYPE_ALARM_MEASURE)
	{
		rs_memset_s(&_alarmMeasurePm, sizeof(_alarmMeasurePm), 0, sizeof(_alarmMeasurePm));
	}
	bool MeasureParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("ChnSwitch", tMainVal, _alarmMeasurePm.ChnSwitch);
					Getdata4json_int("ColorBarSwitch", tMainVal, _alarmMeasurePm.ColorBarSwitch);
					Getdata4json_int("DisplayTempOnPlace", tMainVal, _alarmMeasurePm.DisplayTempOnPlace);
					Getdata4json_int("DisplayMaxTemp", tMainVal, _alarmMeasurePm.DisplayMaxTemp);
					Getdata4json_int("DisplayMinTemp", tMainVal, _alarmMeasurePm.DisplayMinTemp);
					Getdata4json_int("DisplayAverageTemp", tMainVal, _alarmMeasurePm.DisplayAverageTemp);
					Getdata4json_int("DisplayPos", tMainVal, _alarmMeasurePm.DisplayPos);
					Getdata4json_int("SpotMeasurementSwitch", tMainVal, _alarmMeasurePm.SpotMeasurementSwitch);
					Getdata4json_int("DistanceUnit", tMainVal, _alarmMeasurePm.DistanceUnit);
					Getdata4json_int("TempUnit", tMainVal, _alarmMeasurePm.TempUnit);
                    Getdata4json_int("GainMode", tMainVal, _alarmMeasurePm.GainMode);
					Getdata4json_int("Distance", tMainVal, _alarmMeasurePm.Distance);
					Getdata4json_int("ReflectiveTemp", tMainVal, _alarmMeasurePm.ReflectiveTemp);
					Getdata4json_int("Emissivity", tMainVal, _alarmMeasurePm.Emissivity);
                    Getdata4json_int("DisaplyColor", tMainVal, _alarmMeasurePm.DisaplyColor);
					Getdata4json_int("AlarmOutLinkChn", tMainVal, _alarmMeasurePm.AlarmOutLinkChn);
					Getdata4json_int("AlarmOutTime", tMainVal, _alarmMeasurePm.AlarmOutTime);
					Getdata4json_int("RecordDelayTime", tMainVal, _alarmMeasurePm.RecordDelayTime);
					Getdata4json_int("RecordSwitch", tMainVal, _alarmMeasurePm.RecordSwitch);
                    Getdata4json_int("RecordLink", tMainVal, _alarmMeasurePm.RecordLink);
					Getdata4json_int("EmailLink", tMainVal, _alarmMeasurePm.EmailLink);
					Getdata4json_int("FtpUploadSwitch", tMainVal, _alarmMeasurePm.FtpUploadSwitch);
                    Getdata4json_int("FtpPicLinkChn", tMainVal, _alarmMeasurePm.FtpPicLinkChn);
					Getdata4json_int("CloudSwitch", tMainVal, _alarmMeasurePm.CloudSwitch);
					Getdata4json_int("FtpVdUploadSwitch", tMainVal, _alarmMeasurePm.FtpVdUploadSwitch);
                    Getdata4json_int("FtpVideoLinkChn", tMainVal, _alarmMeasurePm.FtpVideoLinkChn);
					Getdata4json_int("CloudVdSwitch", tMainVal, _alarmMeasurePm.CloudVdSwitch);
					Getdata4json_int("DeterrenceLinkSwitch", tMainVal, _alarmMeasurePm.DeterrenceLinkSwitch);	
					Getdata4json_int("IoSwitch", tMainVal, _alarmMeasurePm.IoSwitch);
					GetvalueData4json_MeasureRuleInfo("RuleInfo", jsonDoc, tMainVal, _alarmMeasurePm.RuleInfo, MAX_MEASUREMENT_RULE_NUM);
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
		}
		
		return true;
	}	
	bool MeasureParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		int itmpChn = 0;
	
		tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
		tobjVal.AddMember("ChnSwitch", _alarmMeasurePm.ChnSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("ColorBarSwitch", _alarmMeasurePm.ColorBarSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("DisplayTempOnPlace", _alarmMeasurePm.DisplayTempOnPlace, jsonDoc.GetAllocator());
		tobjVal.AddMember("DisplayMaxTemp", _alarmMeasurePm.DisplayMaxTemp, jsonDoc.GetAllocator());
		tobjVal.AddMember("DisplayMinTemp", _alarmMeasurePm.DisplayMinTemp, jsonDoc.GetAllocator());
		tobjVal.AddMember("DisplayAverageTemp", _alarmMeasurePm.DisplayAverageTemp, jsonDoc.GetAllocator());
		tobjVal.AddMember("DisplayPos", _alarmMeasurePm.DisplayPos, jsonDoc.GetAllocator());
		tobjVal.AddMember("SpotMeasurementSwitch", _alarmMeasurePm.SpotMeasurementSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("DistanceUnit", _alarmMeasurePm.DistanceUnit, jsonDoc.GetAllocator());
		tobjVal.AddMember("TempUnit", _alarmMeasurePm.TempUnit, jsonDoc.GetAllocator());
        tobjVal.AddMember("GainMode", _alarmMeasurePm.GainMode, jsonDoc.GetAllocator());
		tobjVal.AddMember("Distance", _alarmMeasurePm.Distance, jsonDoc.GetAllocator());
		tobjVal.AddMember("ReflectiveTemp", _alarmMeasurePm.ReflectiveTemp, jsonDoc.GetAllocator());
		tobjVal.AddMember("Emissivity", _alarmMeasurePm.Emissivity, jsonDoc.GetAllocator());
        tobjVal.AddMember("DisaplyColor", _alarmMeasurePm.DisaplyColor, jsonDoc.GetAllocator());
		tobjVal.AddMember("AlarmOutLinkChn", _alarmMeasurePm.AlarmOutLinkChn, jsonDoc.GetAllocator());
		tobjVal.AddMember("AlarmOutTime", _alarmMeasurePm.AlarmOutTime, jsonDoc.GetAllocator());
		tobjVal.AddMember("RecordDelayTime", _alarmMeasurePm.RecordDelayTime, jsonDoc.GetAllocator());
		tobjVal.AddMember("RecordSwitch", _alarmMeasurePm.RecordSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("RecordLink", _alarmMeasurePm.RecordLink, jsonDoc.GetAllocator());
		tobjVal.AddMember("EmailLink", _alarmMeasurePm.EmailLink, jsonDoc.GetAllocator());
		tobjVal.AddMember("FtpUploadSwitch", _alarmMeasurePm.FtpUploadSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("FtpPicLinkChn", _alarmMeasurePm.FtpPicLinkChn, jsonDoc.GetAllocator());
		tobjVal.AddMember("CloudSwitch", _alarmMeasurePm.CloudSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("FtpVdUploadSwitch", _alarmMeasurePm.FtpVdUploadSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("FtpVideoLinkChn", _alarmMeasurePm.FtpVideoLinkChn, jsonDoc.GetAllocator());
		tobjVal.AddMember("CloudVdSwitch", _alarmMeasurePm.CloudVdSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("DeterrenceLinkSwitch", _alarmMeasurePm.DeterrenceLinkSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("IoSwitch", _alarmMeasurePm.IoSwitch, jsonDoc.GetAllocator());
		Add2MeasureRuleInfoMember("RuleInfo", jsonDoc, tobjVal, _alarmMeasurePm.RuleInfo, MAX_MEASUREMENT_RULE_NUM);

		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());

		return true;
	}
	bool MeasureParam_Data::SetDefaultParam()
	{
		rs_memset_s(&_alarmMeasurePm, sizeof(MeasureParam_t), 0, sizeof(MeasureParam_t));
    #ifdef _SUPPORT_THERMAL_
		_alarmMeasurePm.DisplayPos = 0;
		_alarmMeasurePm.TempUnit = 0;
    #if defined(__PLATFORM_NT9852X__)
        _alarmMeasurePm.GainMode = 0;
    #elif defined(_SDK_SC379G_128M_)
        _alarmMeasurePm.GainMode = 2;
    #endif
		_alarmMeasurePm.ReflectiveTemp = 2500;
        _alarmMeasurePm.Emissivity = 98;
		_alarmMeasurePm.Distance = 100;
		_alarmMeasurePm.DisplayMaxTemp = 1;
        _alarmMeasurePm.SpotMeasurementSwitch = SWITCH_OFF;
		_alarmMeasurePm.DistanceUnit = 0;
        SET_BIT(&_alarmMeasurePm.DisplayTempOnPlace, MAX_OPTICAL_CHN_NUM);
        _alarmMeasurePm.EmailLink = 0;
        _alarmMeasurePm.FtpUploadSwitch = SWITCH_OFF;
        SET_BIT(&_alarmMeasurePm.FtpPicLinkChn, MAX_OPTICAL_CHN_NUM);
        _alarmMeasurePm.FtpVdUploadSwitch = SWITCH_OFF;
        SET_BIT(&_alarmMeasurePm.FtpVideoLinkChn, MAX_OPTICAL_CHN_NUM);
        _alarmMeasurePm.CloudSwitch = SWITCH_OFF;
        SET_BIT(&_alarmMeasurePm.CloudVdSwitch, MAX_OPTICAL_CHN_NUM);
        _alarmMeasurePm.RecordSwitch = 1;
        SET_BIT(&_alarmMeasurePm.RecordLink, MAX_OPTICAL_CHN_NUM);
		
        for(int i = 0; i < MAX_MEASUREMENT_RULE_NUM; i++)
        {
            _alarmMeasurePm.RuleInfo[i].RuleSwitch = 0xff;
            _alarmMeasurePm.RuleInfo[i].Emissivity = 98;
            _alarmMeasurePm.RuleInfo[i].Distance = 100;
            _alarmMeasurePm.RuleInfo[i].ReflectiveTemp = 2500;
            _alarmMeasurePm.RuleInfo[i].AlarmTemp = 10000;
            _alarmMeasurePm.RuleInfo[i].DurationTime = 3;
            _alarmMeasurePm.RuleInfo[i].ToleranceTemp = 300;
            rs_sprintf_s(_alarmMeasurePm.RuleInfo[i].RuleName, sizeof(_alarmMeasurePm.RuleInfo[i].RuleName), "%d", i+1);
            for(int j = 0; j < 8; j++)
            {
                _alarmMeasurePm.RuleInfo[i].RulePos[j].x = -1;
                _alarmMeasurePm.RuleInfo[i].RulePos[j].y = -1;
            }
        }
    #endif
		return true;
	}
	bool MeasureParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
		if(_alarmMeasurePm.DisplayPos > 1)
		{
			_alarmMeasurePm.DisplayPos = 0;
			s8RetValue += -1;
		}
		if(_alarmMeasurePm.TempUnit > 2)
		{
			_alarmMeasurePm.TempUnit = 0;
			s8RetValue += -1;
		}
        if(_alarmMeasurePm.GainMode > 2)
		{
        #if defined(__PLATFORM_NT9852X__)
            _alarmMeasurePm.GainMode = 0;
        #elif defined(_SDK_SC379G_128M_)
            _alarmMeasurePm.GainMode = 2;
        #endif
			s8RetValue += -1;
		}
        if (_alarmMeasurePm.ReflectiveTemp < -30000 || _alarmMeasurePm.ReflectiveTemp >= 102300)
		{
            _alarmMeasurePm.ReflectiveTemp = 25300;
			s8RetValue += -1;
		}
		if(_alarmMeasurePm.Emissivity < 1 || _alarmMeasurePm.Emissivity > 100)
		{
            _alarmMeasurePm.Emissivity = 98;
			s8RetValue += -1;
		}
        if(_alarmMeasurePm.SpotMeasurementSwitch > 1)
		{
			_alarmMeasurePm.SpotMeasurementSwitch = 0;
			s8RetValue += -1;
		}
        if(_alarmMeasurePm.DistanceUnit > 1)
		{
			_alarmMeasurePm.DistanceUnit = 0;
			s8RetValue += -1;
		}

		for(int i = 0; i < MAX_MEASUREMENT_RULE_NUM; i++)
		{
			if(_alarmMeasurePm.RuleInfo[i].RuleName[0] == 0)
			{
				rs_sprintf_s(_alarmMeasurePm.RuleInfo[i].RuleName, sizeof(_alarmMeasurePm.RuleInfo[i].RuleName), "%d", i+1);
				s8RetValue += -1;
			}
			if(_alarmMeasurePm.RuleInfo[i].Emissivity < 1 || _alarmMeasurePm.RuleInfo[i].Emissivity > 100 )
			{
                _alarmMeasurePm.RuleInfo[i].Emissivity = 98;
				s8RetValue += -1;
			}
			if(_alarmMeasurePm.RuleInfo[i].ToleranceTemp < 0 || _alarmMeasurePm.RuleInfo[i].ToleranceTemp > 500)
			{
                _alarmMeasurePm.RuleInfo[i].ToleranceTemp = 10000;
				s8RetValue += -1;
			}
            if (_alarmMeasurePm.RuleInfo[i].RuleType > 2)
			{
				_alarmMeasurePm.RuleInfo[i].RuleType = 0;
				s8RetValue += -1;
			}
			if(_alarmMeasurePm.RuleInfo[i].AlarmRule > 7)
			{
			    if(_alarmMeasurePm.RuleInfo[i].RuleType == 0)
                {
                    _alarmMeasurePm.RuleInfo[i].AlarmRule = 4;
                    s8RetValue += -1;
                }
				else
                {
                    _alarmMeasurePm.RuleInfo[i].AlarmRule = 0;
                    s8RetValue += -1;
                }
			}
		}
		return true;
	}
	void MeasureParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_alarmMeasurePm), &_alarmMeasurePm, sizeof(_alarmMeasurePm));
	}
	void MeasureParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_alarmMeasurePm, sizeof(_alarmMeasurePm), param, sizeof(_alarmMeasurePm));
	}
	void *MeasureParam_Data::GetParamStructPtr()
	{
		return (void *)&_alarmMeasurePm;
	}

	bool MeasureParam_Data::GetvalueData4json_MeasureRuleInfo(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					MeasureRuleInfo_t *pruleif, int num)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsArray())
		{
			hl::json::Value arrMember(hl::json::kArrayType);
			arrMember.CopyFrom(valIt->value, jsonDoc.GetAllocator());
			int tmp_len = arrMember.Size() > num ? num : arrMember.Size(); 
			for(RS_U32 i = 0; i < tmp_len; i++)
			{ 
				if (arrMember[i].HasMember("RuleSwitch"))
				{
					pruleif[i].RuleSwitch = arrMember[i]["RuleSwitch"].GetInt();
				}
				if (arrMember[i].HasMember("RuleType"))
				{
					pruleif[i].RuleType = arrMember[i]["RuleType"].GetInt();
				}
				if (arrMember[i].HasMember("AlarmRule"))
				{
					pruleif[i].AlarmRule = arrMember[i]["AlarmRule"].GetInt();
				}
				if (arrMember[i].HasMember("DurationTime"))
				{
					pruleif[i].DurationTime = arrMember[i]["DurationTime"].GetInt();
				}
				if (arrMember[i].HasMember("Emissivity"))
				{
					pruleif[i].Emissivity = arrMember[i]["Emissivity"].GetInt();
				}
				if (arrMember[i].HasMember("Distance"))
				{
					pruleif[i].Distance = arrMember[i]["Distance"].GetInt();
				}
				if (arrMember[i].HasMember("ReflectiveTemp"))
				{
					pruleif[i].ReflectiveTemp = arrMember[i]["ReflectiveTemp"].GetInt();
				}
				if (arrMember[i].HasMember("RuleName"))
				{
					std::string tmp = arrMember[i]["RuleName"].GetString();
					rs_memcpy_s(pruleif[i].RuleName, sizeof(pruleif[i].RuleName), tmp.c_str(), tmp.length());
				}
				if (arrMember[i].HasMember("AlarmTemp"))
				{
					pruleif[i].AlarmTemp = arrMember[i]["AlarmTemp"].GetInt();
				}
				if (arrMember[i].HasMember("ToleranceTemp"))
				{
					pruleif[i].ToleranceTemp = arrMember[i]["ToleranceTemp"].GetInt();
				}
				if (arrMember[i].HasMember("RulePos"))
				{
					hl::json::Value tobj(hl::json::kObjectType);
					tobj.CopyFrom(arrMember[i], jsonDoc.GetAllocator());
					Getdata4json_pointarr("RulePos", jsonDoc, tobj, pruleif[i].RulePos, sizeof(pruleif[i].RulePos)/sizeof(pruleif[i].RulePos[0]));
				}		
			}
		}
		return true;
	}
	bool MeasureParam_Data::Add2MeasureRuleInfoMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					MeasureRuleInfo_t *pruleif, int num)
	{
		if(!pruleif)
		{
			printf("<%s>[%d] error data", __func__, __LINE__);
			return false;
		}
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value tarrVal(hl::json::kArrayType);
		for(int i=0; i<num; i++)
		{
			hl::json::Value tobjval(hl::json::kObjectType); 

			tobjval.AddMember("RuleSwitch", pruleif[i].RuleSwitch, jsonDoc.GetAllocator());
			tobjval.AddMember("RuleType", pruleif[i].RuleType, jsonDoc.GetAllocator());
			tobjval.AddMember("AlarmRule", pruleif[i].AlarmRule, jsonDoc.GetAllocator());
			tobjval.AddMember("DurationTime", pruleif[i].DurationTime, jsonDoc.GetAllocator());
			tobjval.AddMember("Emissivity", pruleif[i].Emissivity, jsonDoc.GetAllocator());
			tobjval.AddMember("Distance", pruleif[i].Distance, jsonDoc.GetAllocator());
			tobjval.AddMember("ReflectiveTemp", pruleif[i].ReflectiveTemp, jsonDoc.GetAllocator());
			Add2stringMember("RuleName", tobjval, jsonDoc, pruleif[i].RuleName);
			tobjval.AddMember("AlarmTemp", pruleif[i].AlarmTemp, jsonDoc.GetAllocator());
			tobjval.AddMember("ToleranceTemp", pruleif[i].ToleranceTemp, jsonDoc.GetAllocator());
			Add2pointarrMember("RulePos", jsonDoc, tobjval, pruleif[i].RulePos, 
						sizeof(pruleif[i].RulePos)/sizeof(pruleif[i].RulePos[0]));
			
			tarrVal.PushBack(tobjval, jsonDoc.GetAllocator());
		}
		jVal.AddMember(tNameVal, tarrVal, jsonDoc.GetAllocator());	
		
		return true;
	}	
	bool MeasureParam_Data::SetChannelDefaultParam(void* param)
	{
		MeasureParam_t* temp_param = (MeasureParam_t *)param;
		rs_memset_s(&temp_param[0], sizeof(MeasureParam_t), 0, sizeof(MeasureParam_t));
	#ifdef _SUPPORT_THERMAL_
		temp_param->ColorBarSwitch = 0;
		SET_BIT(&temp_param->DisplayTempOnPlace, MAX_OPTICAL_CHN_NUM);
		temp_param->DisplayMaxTemp = 1;
		temp_param->DisplayMinTemp = 0;
		temp_param->DisplayAverageTemp = 0;
		temp_param->DisplayPos = 0;
		temp_param->SpotMeasurementSwitch = SWITCH_OFF;
		temp_param->DistanceUnit = 0;
		temp_param->TempUnit = 0;
    #if defined(__PLATFORM_NT9852X__)
        temp_param->GainMode = 0;
    #elif defined(_SDK_SC379G_128M_)
        temp_param->GainMode = 2;
    #endif
		temp_param->Distance = 100;
		temp_param->ReflectiveTemp = 2500;
		temp_param->Emissivity = 98;
        temp_param->DisaplyColor = 0;

		temp_param->AlarmOutTime = 0;
		temp_param->RecordDelayTime = 0;
		temp_param->RecordSwitch = 1;
		SET_BIT(&temp_param->RecordLink, MAX_OPTICAL_CHN_NUM);
		temp_param->EmailLink = 0;
		temp_param->FtpUploadSwitch = 0;
		SET_BIT(&temp_param->FtpPicLinkChn, MAX_OPTICAL_CHN_NUM);
        temp_param->CloudSwitch = 0;
		temp_param->FtpVdUploadSwitch = 0;
		SET_BIT(&temp_param->FtpVideoLinkChn, MAX_OPTICAL_CHN_NUM);
		temp_param->CloudVdSwitch = 0;
        temp_param->DeterrenceLinkSwitch = SWITCH_OFF;
		temp_param->IoSwitch = SWITCH_OFF;

		for(int i = 0; i < MAX_MEASUREMENT_RULE_NUM; i++)
        {
            temp_param->RuleInfo[i].RuleSwitch = 0xff;
            temp_param->RuleInfo[i].Emissivity = 98;
            temp_param->RuleInfo[i].Distance = 100;
            temp_param->RuleInfo[i].ReflectiveTemp = 2500;
            temp_param->RuleInfo[i].AlarmTemp = 10000;
            temp_param->RuleInfo[i].DurationTime = 3;
            temp_param->RuleInfo[i].ToleranceTemp = 300;
            rs_sprintf_s(temp_param->RuleInfo[i].RuleName, sizeof(temp_param->RuleInfo[i].RuleName), "%d", i+1);
            for(int j = 0; j < 8; j++)
            {
                temp_param->RuleInfo[i].RulePos[j].x = -1;
                temp_param->RuleInfo[i].RulePos[j].y = -1;
            }
        }
	#endif
		return true;
	}
	void MeasureParam_Data::GetParamStructDefaultData(void *param)
	{
		SetChannelDefaultParam(param);
		return ;
	}
/*********************	MeasureParam_Data end *****************/

					
/****************************CombinedAlarmParam_Data start**************************/
	CombinedAlarmParam_Data::CombinedAlarmParam_Data():JsonparamBase(TYPE_ALARM_COMBINED)
	{
		rs_memset_s(_alarmCombinedPm, sizeof(_alarmCombinedPm), 0, sizeof(_alarmCombinedPm));
	}
	bool CombinedAlarmParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
	
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				
				bool ret = Getdata4json_charstring("CustomizedName", tMainVal, _alarmCombinedPm[j].CustomizedName, sizeof(_alarmCombinedPm[j].CustomizedName));
				Getdata4json_int("AlarmSwitch", tMainVal, _alarmCombinedPm[j].AlarmSwitch);
				Getdata4json_int("AlarmOutTime", tMainVal, _alarmCombinedPm[j].AlarmOutTime);
				Getdata4json_int("AlarmOutManager", tMainVal, _alarmCombinedPm[j].AlarmOutManager);
				Getdata4json_int("RecordSwitch", tMainVal, _alarmCombinedPm[j].RecordSwitch);
                Getdata4json_int("RecordLink", tMainVal, _alarmCombinedPm[j].RecordLink);
				Getdata4json_int("RecordDelayTime", tMainVal, _alarmCombinedPm[j].RecordDelayTime);
				Getdata4json_int("EmailLink", tMainVal, _alarmCombinedPm[j].EmailLink);
				Getdata4json_int("FtpUploadSwitch", tMainVal, _alarmCombinedPm[j].FtpUploadSwitch);
                Getdata4json_int("FtpPicLinkChn", tMainVal, _alarmCombinedPm[j].FtpPicLinkChn);
				Getdata4json_int("CloudSwitch", tMainVal, _alarmCombinedPm[j].CloudSwitch);
				Getdata4json_int("FtpVdUploadSwitch", tMainVal, _alarmCombinedPm[j].FtpVdUploadSwitch);
                Getdata4json_int("FtpVideoLinkChn", tMainVal, _alarmCombinedPm[j].FtpVideoLinkChn);
				Getdata4json_int("CloudVdSwitch", tMainVal, _alarmCombinedPm[j].CloudVdSwitch);
				Getdata4json_int("EventPushSwitch", tMainVal, _alarmCombinedPm[j].EventPushSwitch);
				Getdata4json_int("StatusFlag", tMainVal, _alarmCombinedPm[j].StatusFlag);
				Getdata4json_int("DeterrenSwitch", tMainVal, _alarmCombinedPm[j].DeterrenSwitch);
				Getdata4json_arr("AlarmType", jsonDoc, tMainVal, _alarmCombinedPm[j].AlarmType, 
					sizeof(_alarmCombinedPm[j].AlarmType)/sizeof(_alarmCombinedPm[j].AlarmType[0]));
				Getdata4json_arr("AlarmSource", jsonDoc, tMainVal, _alarmCombinedPm[j].AlarmSource, 
					sizeof(_alarmCombinedPm[j].AlarmSource)/sizeof(_alarmCombinedPm[j].AlarmSource[0]));
				Getdata4json_arr("ConfigureState", jsonDoc, tMainVal, _alarmCombinedPm[j].ConfigureState, 
					sizeof(_alarmCombinedPm[j].ConfigureState)/sizeof(_alarmCombinedPm[j].ConfigureState[0]));
				if(!ret)
					return false;
			}
		}
		return true;
	}
	
	bool CombinedAlarmParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		int itmpChn = 0;
		for(int i = 0; i <MAX_COMBINEDALARM_NUM; i++)
		{
			hl::json::Value tobjVal(hl::json::kObjectType);
			Add2stringMember("CustomizedName", tobjVal, jsonDoc, _alarmCombinedPm[i].CustomizedName);
			tobjVal.AddMember("AlarmSwitch", _alarmCombinedPm[i].AlarmSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("AlarmOutTime", _alarmCombinedPm[i].AlarmOutTime, jsonDoc.GetAllocator());
			tobjVal.AddMember("AlarmOutManager", _alarmCombinedPm[i].AlarmOutManager, jsonDoc.GetAllocator());
			tobjVal.AddMember("RecordSwitch", _alarmCombinedPm[i].RecordSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("RecordLink", _alarmCombinedPm[i].RecordLink, jsonDoc.GetAllocator());
			tobjVal.AddMember("RecordDelayTime", _alarmCombinedPm[i].RecordDelayTime, jsonDoc.GetAllocator());
			tobjVal.AddMember("EmailLink", _alarmCombinedPm[i].EmailLink, jsonDoc.GetAllocator());
			tobjVal.AddMember("FtpUploadSwitch", _alarmCombinedPm[i].FtpUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpPicLinkChn", _alarmCombinedPm[i].FtpPicLinkChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("CloudSwitch", _alarmCombinedPm[i].CloudSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("FtpVdUploadSwitch", _alarmCombinedPm[i].FtpVdUploadSwitch, jsonDoc.GetAllocator());
            tobjVal.AddMember("FtpVideoLinkChn", _alarmCombinedPm[i].FtpVideoLinkChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("CloudVdSwitch", _alarmCombinedPm[i].CloudVdSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("EventPushSwitch", _alarmCombinedPm[i].EventPushSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("StatusFlag", _alarmCombinedPm[i].StatusFlag, jsonDoc.GetAllocator());
			tobjVal.AddMember("DeterrenSwitch", _alarmCombinedPm[i].DeterrenSwitch, jsonDoc.GetAllocator());
			
			AddArrMember("AlarmType", jsonDoc, tobjVal, _alarmCombinedPm[i].AlarmType, 
							sizeof(_alarmCombinedPm[i].AlarmType)/sizeof(_alarmCombinedPm[i].AlarmType[0]));
			AddArrMember("AlarmSource", jsonDoc, tobjVal, _alarmCombinedPm[i].AlarmSource, 
							sizeof(_alarmCombinedPm[i].AlarmSource)/sizeof(_alarmCombinedPm[i].AlarmSource[0]));

			AddArrMember("ConfigureState", jsonDoc, tobjVal, _alarmCombinedPm[i].ConfigureState, 
			sizeof(_alarmCombinedPm[i].ConfigureState)/sizeof(_alarmCombinedPm[i].ConfigureState[0]));
			
			jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		}

		return true;
	}
	
	bool CombinedAlarmParam_Data::SetDefaultParam()
	{
		rs_memset_s(_alarmCombinedPm, sizeof(_alarmCombinedPm), 0, sizeof(_alarmCombinedPm));
		
		_alarmCombinedPm[0].StatusFlag = 1;
		_alarmCombinedPm[0].ConfigureState[0] = 1;
		_alarmCombinedPm[0].ConfigureState[1] = 1;
		

		return true;
	}

	
	
	bool CombinedAlarmParam_Data::ValidateParam()
	{
		RS_S8 retval = 0;
		
		return true;
	}
	void CombinedAlarmParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_alarmCombinedPm), _alarmCombinedPm, sizeof(_alarmCombinedPm));
	}
	void CombinedAlarmParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		if(bit != 0)
		{
			unsigned int u32SingleChnSize = GetStructSize() / MAX_COMBINEDALARM_NUM;
			for(int i = 0; i < MAX_COMBINEDALARM_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_alarmCombinedPm[i], sizeof(_alarmCombinedPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_alarmCombinedPm, sizeof(_alarmCombinedPm), param, sizeof(_alarmCombinedPm));
		}
	}
	void *CombinedAlarmParam_Data::GetParamStructPtr()
	{
		return (void *)_alarmCombinedPm;
	}
	
	bool CombinedAlarmParam_Data::GetParamDataIsArray()	{	return true;}	
	
	void *CombinedAlarmParam_Data::NewParamStructPtr()
	{
		unsigned int tsz = 0;

		CombinationAlarm_Param_t *pm = new CombinationAlarm_Param_t[MAX_COMBINEDALARM_NUM];
		tsz = sizeof(CombinationAlarm_Param_t)*MAX_COMBINEDALARM_NUM;
		rs_memcpy_s(pm, tsz, _alarmCombinedPm, tsz);

		return (void *)pm;
	}

/****************************CombinedAlarmParam_Data end**************************/
	
/****************************DisarmingAlarmParam start**************************/
	DisarmingAlarmParam_Data::DisarmingAlarmParam_Data():JsonparamBase(TYPE_ALARM_DISARMING)
	{
		rs_memset_s(&_alarmDisarmingPm, sizeof(_alarmDisarmingPm), 0, sizeof(_alarmDisarmingPm));
	}
	bool DisarmingAlarmParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("Enable", tMainVal, _alarmDisarmingPm.Enable);	
					Getdata4json_int("PrivacyMode", tMainVal, _alarmDisarmingPm.PrivacyMode);	
					Getdata4json_int("Siren", tMainVal, _alarmDisarmingPm.Siren);	
					Getdata4json_int("AlarmLight", tMainVal, _alarmDisarmingPm.AlarmLight);	
					Getdata4json_int("EnforcerLight", tMainVal, _alarmDisarmingPm.EnforcerLight);	
					Getdata4json_int("AlarmOut", tMainVal, _alarmDisarmingPm.AlarmOut);	
					Getdata4json_int("Alarmoutchannel", tMainVal, _alarmDisarmingPm.Alarmoutchannel);	
					Getdata4json_int("Email", tMainVal, _alarmDisarmingPm.Email);	
					Getdata4json_int("MobilePush", tMainVal, _alarmDisarmingPm.MobilePush);	
					Getdata4json_int("PrivacyModechannel", tMainVal, _alarmDisarmingPm.PrivacyModechannel);	
				}

				if(itmpChn == -1)
				{
					DEBUG("Has not member(%s)...", tTypeName.c_str());
					return false;
				}
			}
		}
		return true;
	}
	
	bool DisarmingAlarmParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		tobjVal.AddMember("Enable", _alarmDisarmingPm.Enable, jsonDoc.GetAllocator());
		tobjVal.AddMember("PrivacyMode", _alarmDisarmingPm.PrivacyMode, jsonDoc.GetAllocator());
		tobjVal.AddMember("Siren", _alarmDisarmingPm.Siren, jsonDoc.GetAllocator());
		tobjVal.AddMember("AlarmLight", _alarmDisarmingPm.AlarmLight, jsonDoc.GetAllocator());
		tobjVal.AddMember("EnforcerLight", _alarmDisarmingPm.EnforcerLight, jsonDoc.GetAllocator());
		tobjVal.AddMember("AlarmOut", _alarmDisarmingPm.AlarmOut, jsonDoc.GetAllocator());
		tobjVal.AddMember("Alarmoutchannel", _alarmDisarmingPm.Alarmoutchannel, jsonDoc.GetAllocator());
		tobjVal.AddMember("Email", _alarmDisarmingPm.Email, jsonDoc.GetAllocator());
		tobjVal.AddMember("MobilePush", _alarmDisarmingPm.MobilePush, jsonDoc.GetAllocator());
		tobjVal.AddMember("PrivacyModechannel", _alarmDisarmingPm.PrivacyModechannel, jsonDoc.GetAllocator());
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());

		return true;
	}
	
	bool DisarmingAlarmParam_Data::SetDefaultParam()
	{
		rs_memset_s(&_alarmDisarmingPm, sizeof(_alarmDisarmingPm), 0, sizeof(_alarmDisarmingPm));

		return true;
	}

	bool DisarmingAlarmParam_Data::ValidateParam()
	{
		RS_S8 retval = 0;
		
		return true;
	}
	void DisarmingAlarmParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_alarmDisarmingPm), &_alarmDisarmingPm, sizeof(_alarmDisarmingPm));
	}
	void DisarmingAlarmParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		
		rs_memcpy_s(&_alarmDisarmingPm, sizeof(_alarmDisarmingPm), param, sizeof(_alarmDisarmingPm));
	
	}
	void *DisarmingAlarmParam_Data::GetParamStructPtr()
	{
		return (void *)&_alarmDisarmingPm;
	}
	
/****************************CombinedAlarmParam_Data end**************************/

}

