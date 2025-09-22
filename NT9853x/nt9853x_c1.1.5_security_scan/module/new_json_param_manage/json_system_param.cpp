#include "json_system_param.h"
#include "json_param_manage.h"
#include "systimemanage.h"
#include "dome_public.h"
#include "commonfunc.h"

namespace IpcSysJsonPara
{

	/*********************	SysGeneralParam_Data start *****************/
	SysGeneralParam_Data::SysGeneralParam_Data():JsonparamBase(TYPE_SYSTEM_GENERAL)
	{
		rs_memset_s(&_generalPm, sizeof(_generalPm), 0, sizeof(_generalPm));
	}

    bool SysGeneralParam_Data::Parsedata2struct(hl::json::document &jsonDoc)
    {
        std::string tTypeName;
        tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);

        auto sysIt = jsonDoc.FindMember(tTypeName);
        if (sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
        {
            int itmpChn = -1;
            for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
            {
                hl::json::Value &tMainVal = sysIt->value[j];
                Getdata4json_int("ch", tMainVal, itmpChn);
                if (itmpChn == 0)
                {
                    Getdata4json_int("LangUseFlag", tMainVal, _generalPm.LangUseFlag);
                    Getdata4json_int("CurrentLang", tMainVal, _generalPm.CurrentLang);
                    Getdata4json_int("VideoFormat", tMainVal, _generalPm.VideoFormat);
                    Getdata4json_int("DateMode", tMainVal, _generalPm.DateMode);
                    Getdata4json_int("TimeMode", tMainVal, _generalPm.TimeMode);
                    Getdata4json_int("AutoMaintainSwitch", tMainVal, _generalPm.AutoMaintainSwitch);
                    Getdata4json_int("MaintainPeriod1", tMainVal, _generalPm.MaintainPeriod1);
                    Getdata4json_int("MaintainPeriod2", tMainVal, _generalPm.MaintainPeriod2);
                    Getdata4json_int("P2PSwitch", tMainVal, _generalPm.P2PSwitch);
                    Getdata4json_int("WatermarkSwitch", tMainVal, _generalPm.WatermarkSwitch);
                    Getdata4json_int("SystremLightSwitch", tMainVal, _generalPm.SystremLightSwitch);
                    Getdata4json_int("FanSwitch", tMainVal, _generalPm.FanSwitch);
                    Getdata4json_int("ClientAutoLogoutTime", tMainVal, _generalPm.ClientAutoLogoutTime);
                    Getdata4json_arr("Time", jsonDoc, tMainVal, _generalPm.Time, sizeof(_generalPm.Time) / sizeof(_generalPm.Time[0]));
                    Getdata4json_int("FlickerLessSwitch", tMainVal, _generalPm.FlickerLessSwitch);
                    Getdata4json_arr("SystemDateTime", jsonDoc, tMainVal, _generalPm.SystemDateTime, sizeof(_generalPm.SystemDateTime) / sizeof(_generalPm.SystemDateTime[0]));
                    break;
                }
            }

            if (itmpChn == -1)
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
    }

    bool SysGeneralParam_Data::ToJsonObject(hl::json::document &jsonDoc, hl::json::Value &jsonVal)
    {
        jsonVal.SetArray();
        hl::json::Value tobjVal;
        tobjVal.SetObject();
        tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
        tobjVal.AddMember("LangUseFlag", _generalPm.LangUseFlag, jsonDoc.GetAllocator());
        tobjVal.AddMember("CurrentLang", _generalPm.CurrentLang, jsonDoc.GetAllocator());
        tobjVal.AddMember("VideoFormat", _generalPm.VideoFormat, jsonDoc.GetAllocator());
        tobjVal.AddMember("DateMode", _generalPm.DateMode, jsonDoc.GetAllocator());
        tobjVal.AddMember("TimeMode", _generalPm.TimeMode, jsonDoc.GetAllocator());
        tobjVal.AddMember("AutoMaintainSwitch", _generalPm.AutoMaintainSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("MaintainPeriod1", _generalPm.MaintainPeriod1, jsonDoc.GetAllocator());
        tobjVal.AddMember("MaintainPeriod2", _generalPm.MaintainPeriod2, jsonDoc.GetAllocator());
        tobjVal.AddMember("P2PSwitch", _generalPm.P2PSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("WatermarkSwitch", _generalPm.WatermarkSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("SystremLightSwitch", _generalPm.SystremLightSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("FanSwitch", _generalPm.FanSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("ClientAutoLogoutTime", _generalPm.ClientAutoLogoutTime, jsonDoc.GetAllocator());
        AddArrMember("Time", jsonDoc, tobjVal, _generalPm.Time, sizeof(_generalPm.Time) / sizeof(_generalPm.Time[0]));
        tobjVal.AddMember("FlickerLessSwitch", _generalPm.FlickerLessSwitch, jsonDoc.GetAllocator());
        AddArrMember("SystemDateTime", jsonDoc, tobjVal, _generalPm.SystemDateTime, sizeof(_generalPm.SystemDateTime) / sizeof(_generalPm.SystemDateTime[0]));

        jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        return true;
    }

    void SysGeneralParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_generalPm), &_generalPm, sizeof(_generalPm));
	}

	void SysGeneralParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_generalPm, sizeof(_generalPm), param, sizeof(_generalPm));
	}

	void *SysGeneralParam_Data::GetParamStructPtr()
	{
		return (void *)&_generalPm;
	}

    bool SysGeneralParam_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;

        if (_generalPm.LangUseFlag == 0)
        {
            _generalPm.LangUseFlag = (0x01 << 4);  
            s8RetValue += -1;
        }
        if (_generalPm.CurrentLang >= LANGUAGE_MAX)
        {
            _generalPm.CurrentLang = LANGUAGE_ENGLISH;
            s8RetValue += -1;
        }
        if (_generalPm.VideoFormat != TS_NTSC)
        {
            _generalPm.VideoFormat = TS_NTSC;
            s8RetValue += -1;
        }
        if (_generalPm.DateMode > DATE_FMT_BIAS_DMY)
        {
            _generalPm.DateMode = DATE_FMT_LINE_YMD;
            s8RetValue += -1;
        }
        if (_generalPm.TimeMode > TIME_MODE_12_HHMMSS)
        {
            _generalPm.TimeMode = TIME_MODE_24_HHMMSS;
            s8RetValue += -1;
        }
        if (_generalPm.AutoMaintainSwitch >= SWITCH_INVALID)
        {
            _generalPm.AutoMaintainSwitch = SWITCH_OFF;
            s8RetValue += -1;
        }
        if (_generalPm.MaintainPeriod1 > 30)
        {
            _generalPm.MaintainPeriod1 = 7;
            s8RetValue += -1;
        }
        if (_generalPm.MaintainPeriod2 > 11)
        {   
            _generalPm.MaintainPeriod2 = 0;
            s8RetValue += -1;
        }
        if (_generalPm.Time[0] > 23)
        {
            _generalPm.Time[0] = 0;
            s8RetValue += -1;
        }
        if (_generalPm.Time[1] > 59)
        {
            _generalPm.Time[1] = 0;
            s8RetValue += -1;
        }
        if (_generalPm.P2PSwitch > 2)
        {
            _generalPm.P2PSwitch = 1;
            s8RetValue += -1;
        }
        if (_generalPm.WatermarkSwitch > 1)
        {
            _generalPm.WatermarkSwitch = SWITCH_OFF;
            s8RetValue += -1;
        }

        if (_generalPm.FlickerLessSwitch > 1)
        {
            _generalPm.FlickerLessSwitch = 0;
            s8RetValue += -1;
        }

        
        if ((_generalPm.SystemDateTime[0] < 24) ||
            (_generalPm.SystemDateTime[1] < 1) || (_generalPm.SystemDateTime[1] > 12) ||
            (_generalPm.SystemDateTime[2] < 1) || (_generalPm.SystemDateTime[2] > 31) ||
            (_generalPm.SystemDateTime[3] < 0) || (_generalPm.SystemDateTime[3] > 23) ||
            (_generalPm.SystemDateTime[4] < 0) || (_generalPm.SystemDateTime[4] > 59) ||
            (_generalPm.SystemDateTime[5] < 0) || (_generalPm.SystemDateTime[5] > 59))
        {
            std::string sVersionDate = pIpcJParmManage().getFuncSwitch()->AppVersion;
            sVersionDate = sVersionDate.substr(sVersionDate.find_last_of("-") + 1);
            sscanf(sVersionDate.c_str(), "%02d%02d%02d", (int *)&_generalPm.SystemDateTime[0],
                   (int *)&_generalPm.SystemDateTime[1],
                   (int *)&_generalPm.SystemDateTime[2]);
            _generalPm.SystemDateTime[3] = 9;
            _generalPm.SystemDateTime[4] = 0;
            _generalPm.SystemDateTime[5] = 0;
        }

        return s8RetValue < 0 ? false : true;
    }

#ifdef _SUPPORT_CUSTOM_CONFIG_
	bool SysGeneralParam_Data::SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn)
	{
		if(CustomConfig::Instance()->chkCustomparamMap(SysGeneralParam_t_VideoFormat_E))
			_generalPm.VideoFormat = pstCustomDefparam->SysGeneralParam_t_VideoFormat;
		if(CustomConfig::Instance()->chkCustomparamMap(SysGeneralParam_t_DateMode_E))
			_generalPm.DateMode 	  = pstCustomDefparam->SysGeneralParam_t_DateMode;
		if(CustomConfig::Instance()->chkCustomparamMap(SysGeneralParam_t_TimeMode_E))
			_generalPm.TimeMode	  = pstCustomDefparam->SysGeneralParam_t_TimeMode;
		if(CustomConfig::Instance()->chkCustomparamMap(SysGeneralParam_t_P2PSwitch_E))
			_generalPm.P2PSwitch	  = pstCustomDefparam->SysGeneralParam_t_P2PSwitch;
		if(CustomConfig::Instance()->chkCustomparamMap(SysGeneralParam_t_AutoMaintainSwitch_E))
			_generalPm.AutoMaintainSwitch = pstCustomDefparam->SysGeneralParam_t_AutoMaintainSwitch;

		return true;
	}
	bool SysGeneralParam_Data::ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam)
	{
		RS_S8 s8RetValue = 0;
		if(_generalPm.DateMode > DATE_FMT_BIAS_DMY)
		{
			_generalPm.DateMode = pstCustomDefparam->SysGeneralParam_t_DateMode;
			s8RetValue += -1;
		}
		if(_generalPm.TimeMode > TIME_MODE_12_HHMMSS)
		{
			_generalPm.TimeMode = pstCustomDefparam->SysGeneralParam_t_TimeMode;
			s8RetValue += -1;
		}
		if(_generalPm.P2PSwitch>= 3)
		{
			_generalPm.P2PSwitch = pstCustomDefparam->SysGeneralParam_t_P2PSwitch;
			s8RetValue += -1;
		}
		if(_generalPm.AutoMaintainSwitch >= SWITCH_INVALID)
		{
			_generalPm.AutoMaintainSwitch = pstCustomDefparam->SysGeneralParam_t_AutoMaintainSwitch;
			s8RetValue += -1;
		}
		
		return s8RetValue < 0 ? false:true;
	}
	#endif

    bool SysGeneralParam_Data::SetChannelDefaultParam(void *param, RS_U8 i)
    {
        
        SysGeneralParam_t stSysParamBp{};
        rs_memcpy_s(&stSysParamBp, sizeof(stSysParamBp), &_generalPm, sizeof(_generalPm));

        SysGeneralParam_t *temp_param = (SysGeneralParam_t *)param;
        rs_memset_s(temp_param, sizeof(*temp_param), 0, sizeof(*temp_param));
        temp_param->VideoFormat = TS_NTSC;   // 2016.02.01
        temp_param->DateMode = DATE_FMT_LINE_YMD;
        temp_param->TimeMode = TIME_MODE_24_HHMMSS;
        temp_param->AutoMaintainSwitch = SWITCH_OFF;
        temp_param->MaintainPeriod1 = 7;
        temp_param->MaintainPeriod2 = 0;
        temp_param->Time[0] = 0;
        temp_param->Time[1] = 0;
        temp_param->SystremLightSwitch = 0;
        temp_param->P2PSwitch = 2;
        temp_param->WatermarkSwitch = RS_FALSE;
        temp_param->FanSwitch = SWITCH_OFF;
        temp_param->FlickerLessSwitch = SWITCH_OFF;

        
        if ((stSysParamBp.SystemDateTime[0] < 24) ||
            (stSysParamBp.SystemDateTime[1] < 1) || (stSysParamBp.SystemDateTime[1] > 12) ||
            (stSysParamBp.SystemDateTime[2] < 1) || (stSysParamBp.SystemDateTime[2] > 31) ||
            (stSysParamBp.SystemDateTime[3] < 0) || (stSysParamBp.SystemDateTime[3] > 23) ||
            (stSysParamBp.SystemDateTime[4] < 0) || (stSysParamBp.SystemDateTime[4] > 59) ||
            (stSysParamBp.SystemDateTime[5] < 0) || (stSysParamBp.SystemDateTime[5] > 59))
        {
            std::string sVersionDate = pIpcJParmManage().getFuncSwitch()->AppVersion;
            sVersionDate = sVersionDate.substr(sVersionDate.find_last_of("-") + 1);
            sscanf_s(sVersionDate.c_str(), "%02d%02d%02d", (int *)&temp_param->SystemDateTime[0],
                   (int *)&temp_param->SystemDateTime[1],
                   (int *)&temp_param->SystemDateTime[2]);
            temp_param->SystemDateTime[3] = 9;
            temp_param->SystemDateTime[4] = 0;
            temp_param->SystemDateTime[5] = 0;
        }
        else
        {
            rs_memcpy_s(temp_param->SystemDateTime, sizeof(temp_param->SystemDateTime),
                        stSysParamBp.SystemDateTime, sizeof(stSysParamBp.SystemDateTime));
        }

        return true;
    }

    bool SysGeneralParam_Data::SetDefaultParam()
	{
		SetChannelDefaultParam(static_cast<void*>(&_generalPm), 0);
		return true;
	}

	void SysGeneralParam_Data::GetParamStructDefaultData(void *param)
	{
		SetChannelDefaultParam(param, 0);
		return ;
	}

	/*********************	SysGeneralParam_Data end *****************/

	/*********************	NtpParam_Data start *****************/
	NtpParam_Data::NtpParam_Data():JsonparamBase(TYPE_SYSTEM_NTP)
	{
		rs_memset_s(&_ntpPm, sizeof(_ntpPm), 0, sizeof(_ntpPm));
	}

	bool NtpParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("NtpSwitch", tMainVal, _ntpPm.NtpSwitch);
					Getdata4json_int("NtpServer", tMainVal, _ntpPm.NtpServer);
					Getdata4json_int("NtpPort", tMainVal, _ntpPm.NtpPort);
					Getdata4json_int("SyncPeriod", tMainVal, _ntpPm.SyncPeriod);
					Getdata4json_int("TimeZone", tMainVal, _ntpPm.TimeZone);
					Getdata4json_charstring("NtpServAddr", tMainVal, _ntpPm.NtpServAddr, sizeof(_ntpPm.NtpServAddr));
					Getdata4json_int("IsGmtCstFlag", tMainVal, _ntpPm.IsGmtCstFlag);
					Getdata4json_charstring("UTCZoneName", tMainVal, _ntpPm.UTCZoneName, sizeof(_ntpPm.UTCZoneName));
					break;
				}
				
			}
			DEBUG(" _ntpPm.NtpServAddr(%s)",  _ntpPm.NtpServAddr);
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
	}
	
	bool NtpParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal;
		tobjVal.SetObject();
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		tobjVal.AddMember("NtpSwitch", _ntpPm.NtpSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("NtpServer", _ntpPm.NtpServer, jsonDoc.GetAllocator());
		tobjVal.AddMember("NtpPort", _ntpPm.NtpPort, jsonDoc.GetAllocator());
		tobjVal.AddMember("SyncPeriod", _ntpPm.SyncPeriod, jsonDoc.GetAllocator());
		tobjVal.AddMember("TimeZone", _ntpPm.TimeZone, jsonDoc.GetAllocator());
		Add2stringMember("NtpServAddr", tobjVal, jsonDoc, (char *)_ntpPm.NtpServAddr);
		tobjVal.AddMember("IsGmtCstFlag", _ntpPm.IsGmtCstFlag, jsonDoc.GetAllocator());
		Add2stringMember("UTCZoneName", tobjVal, jsonDoc, (char *)_ntpPm.UTCZoneName);

		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		return true;
	}

	bool NtpParam_Data::SetDefaultParam()
	{
		_ntpPm.NtpSwitch = SWITCH_ON;
		_ntpPm.NtpServer = 0;
		_ntpPm.NtpPort = 13;
		_ntpPm.SyncPeriod = 1440;                 /*24h*/

		_ntpPm.TimeZone = 14;          	  /*GMT*/
		rs_memset_s(_ntpPm.NtpServAddr,sizeof(_ntpPm.NtpServAddr),0,sizeof(_ntpPm.NtpServAddr));
		rs_memcpy_s(_ntpPm.UTCZoneName, sizeof(_ntpPm.UTCZoneName), "GMT",sizeof("GMT"));
		
		return true;
	}

	void NtpParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_ntpPm), &_ntpPm, sizeof(_ntpPm));
	}

	void NtpParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_ntpPm, sizeof(_ntpPm), param, sizeof(_ntpPm));
	}

	void* NtpParam_Data::GetParamStructPtr()
	{
		return (void *)&_ntpPm;
	}
	
	bool NtpParam_Data::ValidateParam() 
	{
		RS_S8 s8RetValue = 0;
	
		if(_ntpPm.NtpSwitch >= SWITCH_INVALID)
		{
			_ntpPm.NtpSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(_ntpPm.NtpServer > 255)
		{
			_ntpPm.NtpServer = 0;
			s8RetValue += -1;
		}
		if(_ntpPm.NtpPort != 13)
		{
			_ntpPm.NtpPort = 13;
			s8RetValue += -1;
		}
		if(_ntpPm.TimeZone > 33)
		{
			_ntpPm.TimeZone = 27;/*GMT+8:00*/
			s8RetValue += -1;
		}
		return s8RetValue < 0 ? false:true;
	}

	#ifdef _SUPPORT_CUSTOM_CONFIG_
	bool NtpParam_Data::SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn)
	{
		if(CustomConfig::Instance()->chkCustomparamMap(NtpParam_t_Switch_E))
			_ntpPm.NtpSwitch  = pstCustomDefparam->NtpParam_t_Switch;
		if(CustomConfig::Instance()->chkCustomparamMap(NtpParam_t_Server_E))
			_ntpPm.NtpServer  = pstCustomDefparam->NtpParam_t_Server;
		if(CustomConfig::Instance()->chkCustomparamMap(NtpParam_t_Port_E))
			_ntpPm.NtpPort    = pstCustomDefparam->NtpParam_t_Port;
		if(CustomConfig::Instance()->chkCustomparamMap(NtpParam_t_SyncPeriod_E))
			_ntpPm.SyncPeriod = pstCustomDefparam->NtpParam_t_SyncPeriod;
		if(CustomConfig::Instance()->chkCustomparamMap(NtpParam_t_TimeZone_E))
			_ntpPm.TimeZone   = pstCustomDefparam->NtpParam_t_TimeZone;
		GetCSTTimeZoneStr(_ntpPm.TimeZone, (RS_S8 *)_ntpPm.UTCZoneName, sizeof(_ntpPm.UTCZoneName));

		return true;
	}
	bool NtpParam_Data::ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam)
	{
		return true;
	}
	#endif
	/*********************	NtpParam_Data end *****************/

	/*********************DSTParam_Date_start*********************/
	DstParam_Data::DstParam_Data():JsonparamBase(TYPE_SYSTEM_DST)
	{
		rs_memset_s(&_dstparam, sizeof(_dstparam), 0, sizeof(_dstparam));
	}
	
	bool DstParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("StartSecond", tMainVal, _dstparam.StartSecond);
					Getdata4json_int("EndSecond", tMainVal, _dstparam.EndSecond);
					Getdata4json_arr("StartHour",	jsonDoc, tMainVal, _dstparam.StartHour, sizeof(_dstparam.StartHour)/sizeof(_dstparam.StartHour[0]));
					Getdata4json_arr("EndHour",		jsonDoc, tMainVal, _dstparam.EndHour, sizeof(_dstparam.EndHour)/sizeof(_dstparam.EndHour[0]));
					Getdata4json_arr("StartDate",	jsonDoc, tMainVal, _dstparam.StartDate, sizeof(_dstparam.StartDate)/sizeof(_dstparam.StartDate[0]));
					Getdata4json_arr("EndDate", 	jsonDoc, tMainVal, _dstparam.EndDate, sizeof(_dstparam.EndDate)/sizeof(_dstparam.EndDate[0]));
					Getdata4json_int("StartMonth", tMainVal, _dstparam.StartMonth);
					Getdata4json_int("EndMonth", tMainVal, _dstparam.EndMonth);
					Getdata4json_int("StartWeek", tMainVal, _dstparam.StartWeek);
					Getdata4json_int("EndWeek", tMainVal, _dstparam.EndWeek);
					Getdata4json_int("StartWeekDay", tMainVal, _dstparam.StartWeekDay);
					Getdata4json_int("EndWeekDay", tMainVal, _dstparam.EndWeekDay);
					Getdata4json_int("DstSwitch", tMainVal, _dstparam.DstSwitch);
					Getdata4json_int("DstMode", tMainVal, _dstparam.DstMode);
					int dstval = 0;
					Getdata4json_int("HaveDstTime", tMainVal, dstval);
					_dstparam.HaveDstTime = dstval > 0? RS_TRUE : RS_FALSE;
					Getdata4json_int("OffSet", tMainVal, _dstparam.OffSet);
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
	}
	
	bool DstParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal, tLongVal;
		tobjVal.SetObject();
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		tLongVal.SetInt(_dstparam.StartSecond);
		tobjVal.AddMember("StartSecond", tLongVal, jsonDoc.GetAllocator());
		tLongVal.SetInt(_dstparam.EndSecond);
		tobjVal.AddMember("EndSecond", tLongVal, jsonDoc.GetAllocator());
		AddArrMember("StartHour", jsonDoc, tobjVal, _dstparam.StartHour, sizeof(_dstparam.StartHour)/sizeof(_dstparam.StartHour[0]));
		AddArrMember("EndHour",   jsonDoc, tobjVal, _dstparam.EndHour, sizeof(_dstparam.EndHour)/sizeof(_dstparam.EndHour[0]));
		AddArrMember("StartDate", jsonDoc, tobjVal, _dstparam.StartDate, sizeof(_dstparam.StartDate)/sizeof(_dstparam.StartDate[0]));
		AddArrMember("EndDate",   jsonDoc, tobjVal, _dstparam.EndDate, sizeof(_dstparam.EndDate)/sizeof(_dstparam.EndDate[0]));
		tobjVal.AddMember("StartMonth", _dstparam.StartMonth, jsonDoc.GetAllocator());
		tobjVal.AddMember("EndMonth", _dstparam.EndMonth, jsonDoc.GetAllocator());
		tobjVal.AddMember("StartWeek", _dstparam.StartWeek, jsonDoc.GetAllocator());
		tobjVal.AddMember("EndWeek", _dstparam.EndWeek, jsonDoc.GetAllocator());
		tobjVal.AddMember("StartWeekDay", _dstparam.StartWeekDay, jsonDoc.GetAllocator());
		tobjVal.AddMember("EndWeekDay", _dstparam.EndWeekDay, jsonDoc.GetAllocator());
		tobjVal.AddMember("DstSwitch", _dstparam.DstSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("DstMode", _dstparam.DstMode, jsonDoc.GetAllocator());
		tobjVal.AddMember("HaveDstTime",_dstparam.HaveDstTime, jsonDoc.GetAllocator());
		tobjVal.AddMember("OffSet",_dstparam.OffSet, jsonDoc.GetAllocator());

		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;

	}
	
	bool DstParam_Data::SetDefaultParam()
	{
		_dstparam.DstSwitch = SWITCH_OFF;
		_dstparam.OffSet = 0;
		_dstparam.DstMode = 0;
		_dstparam.StartMonth = 2;
		_dstparam.StartWeek = 1;
		_dstparam.StartWeekDay = 0;
		_dstparam.StartSecond = 0;
		_dstparam.EndMonth = 10;
		_dstparam.EndWeek = 0;
		_dstparam.EndWeekDay = 0;
		_dstparam.EndSecond = 0;
        DateTime_t stDateTime = SysTimeManage::GetSysTime();
		_dstparam.StartDate[0] = stDateTime.year - 2000;
		_dstparam.StartDate[1] = stDateTime.month;
		_dstparam.StartDate[2] = stDateTime.day;
		_dstparam.StartDate[3] = 0;
		_dstparam.EndDate[0] = stDateTime.year - 2000;
		_dstparam.EndDate[1] = stDateTime.month;
		_dstparam.EndDate[2] = stDateTime.day;
		_dstparam.EndDate[3] = 0;

		rs_memset_s(_dstparam.StartHour, sizeof(_dstparam.StartHour), 0, sizeof(_dstparam.StartHour));
		rs_memset_s(_dstparam.EndHour, sizeof(_dstparam.EndHour), 0, sizeof(_dstparam.EndHour));
		_dstparam.StartHour[0] = stDateTime.hour;
		_dstparam.EndHour[0] = stDateTime.hour;
		

		return true;
	}
	
	bool DstParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;

		if(_dstparam.StartSecond > _dstparam.EndSecond)
		{
			_dstparam.StartSecond = _dstparam.EndSecond;
			s8RetValue += -1;
		}
		if(_dstparam.StartHour[0] > 23)
		{
			_dstparam.StartHour[0] = 0;
			s8RetValue += -1;
		}
		if(_dstparam.StartHour[1] > 59)
		{
			_dstparam.StartHour[1] = 0;
			s8RetValue += -1;
		}
		if(_dstparam.StartHour[2] > 59)
		{
			_dstparam.StartHour[2] = 0;
			s8RetValue += -1;
		}
		if(_dstparam.EndHour[0] > 23)
		{
			_dstparam.EndHour[0] = 0;
			s8RetValue += -1;
		}
		if(_dstparam.EndHour[1] > 59)
		{
			_dstparam.EndHour[1] = 0;
			s8RetValue += -1;
		}
		if(_dstparam.EndHour[2] > 59)
		{
			_dstparam.EndHour[2] = 0;
			s8RetValue += -1;
		}
		if(_dstparam.StartDate[0] > 100)
		{
			_dstparam.StartDate[0] = 10;
			s8RetValue += -1;
		}
		if(_dstparam.StartDate[1] > 12 || _dstparam.StartDate[1] == 0)
		{
			_dstparam.StartDate[1] = 1;
			s8RetValue += -1;
		}
		if(_dstparam.StartDate[2] > 31 || _dstparam.StartDate[2] == 0)
		{
			_dstparam.StartDate[2] = 1;
			s8RetValue += -1;
		}
		if(_dstparam.EndDate[0] > 100)
		{
			_dstparam.EndDate[0] = 10;
			s8RetValue += -1;
		}
		if(_dstparam.EndDate[1] > 12 || _dstparam.EndDate[1] == 0)
		{
			_dstparam.EndDate[1] = 1;
			s8RetValue += -1;
		}
		if(_dstparam.EndDate[2] > 31 || _dstparam.EndDate[2] == 0)
		{
			_dstparam.EndDate[2] = 1;
			s8RetValue += -1;
		}
		if(_dstparam.StartMonth > 11)
		{
			_dstparam.StartMonth = 0;
			s8RetValue += -1;
		}if(_dstparam.EndMonth > 11)
		{
			_dstparam.EndMonth = 0;
			s8RetValue += -1;
		}
		if(_dstparam.StartWeek > 4)
		{
			_dstparam.StartWeek = 0;
			s8RetValue += -1;
		}
		if(_dstparam.EndWeek > 4)
		{
			_dstparam.EndWeek = 0;
			s8RetValue += -1;
		}
		if(_dstparam.StartWeekDay > 6)
		{
			_dstparam.StartWeekDay = 0;
			s8RetValue += -1;
		}
		if(_dstparam.EndWeekDay > 6)
		{
			_dstparam.EndWeekDay = 0;
			s8RetValue += -1;
		}
		if(_dstparam.DstSwitch >= SWITCH_INVALID && _dstparam.DstSwitch != 3)
		{
			_dstparam.DstSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(_dstparam.DstMode > 1)
		{
			_dstparam.DstMode = 0;
			s8RetValue += -1;
		}
		if(_dstparam.OffSet > 2)
		{
			_dstparam.OffSet = 0;
			s8RetValue += -1;
		}
		if(_dstparam.HaveDstTime > 1)
		{
			DEBUG("HaveDstTime check failed!");
			_dstparam.HaveDstTime = RS_FALSE;
			s8RetValue += -1;
		}
	
		return s8RetValue < 0 ? false:true;
	}

	void DstParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_dstparam), &_dstparam, sizeof(_dstparam));
	}

	void DstParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_dstparam, sizeof(_dstparam), param, sizeof(_dstparam));
	}
	
	void* DstParam_Data::GetParamStructPtr()
	{
		return (void *)&_dstparam;
	}
	#ifdef _SUPPORT_CUSTOM_CONFIG_
	bool DstParam_Data::SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn)
	{
		if(CustomConfig::Instance()->chkCustomparamMap(DstParam_t_DstSwitch_E))
			_dstparam.DstSwitch 	= pstCustomDefparam->DstParam_t_DstSwitch;		 
		if(CustomConfig::Instance()->chkCustomparamMap(DstParam_t_OffSet_E))
			_dstparam.OffSet 		= pstCustomDefparam->DstParam_t_OffSet; 	
		if(CustomConfig::Instance()->chkCustomparamMap(DstParam_t_DstMode_E))	
			_dstparam.DstMode 		= pstCustomDefparam->DstParam_t_DstMode;	
		if(CustomConfig::Instance()->chkCustomparamMap(DstParam_t_StartMonth_E))	 
			_dstparam.StartMonth 	= pstCustomDefparam->DstParam_t_StartMonth; 	
		if(CustomConfig::Instance()->chkCustomparamMap(DstParam_t_StartWeek_E))
			_dstparam.StartWeek 	= pstCustomDefparam->DstParam_t_StartWeek;
		if(CustomConfig::Instance()->chkCustomparamMap(DstParam_t_StartWeekDay_E))
			_dstparam.StartWeekDay 	= pstCustomDefparam->DstParam_t_StartWeekDay;	
		if(CustomConfig::Instance()->chkCustomparamMap(DstParam_t_StartSecond_E))	
			_dstparam.StartSecond 	= pstCustomDefparam->DstParam_t_StartSecond;
		if(CustomConfig::Instance()->chkCustomparamMap(DstParam_t_EndMonth_E))
			_dstparam.EndMonth 		= pstCustomDefparam->DstParam_t_EndMonth;
		if(CustomConfig::Instance()->chkCustomparamMap(DstParam_t_EndWeek_E))
			_dstparam.EndWeek 		= pstCustomDefparam->DstParam_t_EndWeek;
		if(CustomConfig::Instance()->chkCustomparamMap(DstParam_t_EndWeekDay_E))
			_dstparam.EndWeekDay 	= pstCustomDefparam->DstParam_t_EndWeekDay;
		if(CustomConfig::Instance()->chkCustomparamMap(DstParam_t_EndSecond_E))
			_dstparam.EndSecond 	= pstCustomDefparam->DstParam_t_EndSecond;
		if(CustomConfig::Instance()->chkCustomparamMap(DstParam_t_StartHour_E))
		{	
			rs_memset_s(_dstparam.StartHour, sizeof(_dstparam.StartHour), 0, sizeof(_dstparam.StartHour));
			_dstparam.StartHour[0] 	= pstCustomDefparam->DstParam_t_StartHour[0];	
		}
		if(CustomConfig::Instance()->chkCustomparamMap(DstParam_t_EndHour_E))
		{
			rs_memset_s(_dstparam.EndHour, sizeof(_dstparam.EndHour), 0, sizeof(_dstparam.EndHour));
			_dstparam.EndHour[0] 	= pstCustomDefparam->DstParam_t_EndHour[0];	
		}
		

		return true;
	}
	bool DstParam_Data::ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam)
	{
		RS_S8 s8RetValue = 0;
		if(_dstparam.StartSecond > _dstparam.EndSecond)
		{
			_dstparam.StartSecond = _dstparam.EndSecond;
			s8RetValue += -1;
		}
		if(_dstparam.StartHour[0] > 23)
		{
			_dstparam.StartHour[0] = pstCustomDefparam->DstParam_t_StartHour[0];
			s8RetValue += -1;
		}
		if(_dstparam.StartHour[1] > 59)
		{
			_dstparam.StartHour[1] = pstCustomDefparam->DstParam_t_StartHour[1];
			s8RetValue += -1;
		}
		if(_dstparam.StartHour[2] > 59)
		{
			_dstparam.StartHour[2] = pstCustomDefparam->DstParam_t_StartHour[2];
			s8RetValue += -1;
		}
		if(_dstparam.EndHour[0] > 23)
		{
			_dstparam.EndHour[0] = pstCustomDefparam->DstParam_t_EndHour[0];
			s8RetValue += -1;
		}
		if(_dstparam.EndHour[1] > 59)
		{
			_dstparam.EndHour[1] = pstCustomDefparam->DstParam_t_EndHour[1];
			s8RetValue += -1;
		}
		if(_dstparam.EndHour[2] > 59)
		{
			_dstparam.EndHour[2] = pstCustomDefparam->DstParam_t_EndHour[2];
			s8RetValue += -1;
		}
		if(_dstparam.StartDate[0] > 100)
		{
			_dstparam.StartDate[0] = pstCustomDefparam->DstParam_t_StartDate[0];
			s8RetValue += -1;
		}
		if(_dstparam.StartDate[1] > 12 || _dstparam.StartDate[1] == 0)
		{
			_dstparam.StartDate[1] = pstCustomDefparam->DstParam_t_StartDate[1];
			s8RetValue += -1;
		}
		if(_dstparam.StartDate[2] > 31 || _dstparam.StartDate[2] == 0)
		{
			_dstparam.StartDate[2] = pstCustomDefparam->DstParam_t_StartDate[2];
			s8RetValue += -1;
		}
		if(_dstparam.EndDate[0] > 100)
		{
			_dstparam.EndDate[0] = pstCustomDefparam->DstParam_t_EndDate[0];
			s8RetValue += -1;
		}
		if(_dstparam.EndDate[1] > 12 || _dstparam.EndDate[1] == 0)
		{
			_dstparam.EndDate[1] = pstCustomDefparam->DstParam_t_EndDate[1];
			s8RetValue += -1;
		}
		if(_dstparam.EndDate[2] > 31 || _dstparam.EndDate[2] == 0)
		{
			_dstparam.EndDate[2] = pstCustomDefparam->DstParam_t_EndDate[2];
			s8RetValue += -1;
		}
		if(_dstparam.StartMonth > 11)
		{
			_dstparam.StartMonth = pstCustomDefparam->DstParam_t_StartMonth;
			s8RetValue += -1;
		}if(_dstparam.EndMonth > 11)
		{
			_dstparam.EndMonth = pstCustomDefparam->DstParam_t_EndMonth;
			s8RetValue += -1;
		}
		if(_dstparam.StartWeek > 4)
		{
			_dstparam.StartWeek = pstCustomDefparam->DstParam_t_StartWeek;
			s8RetValue += -1;
		}
		if(_dstparam.EndWeek > 4)
		{
			_dstparam.EndWeek = pstCustomDefparam->DstParam_t_EndWeek;
			s8RetValue += -1;
		}
		if(_dstparam.StartWeekDay > 6)
		{
			_dstparam.StartWeekDay = pstCustomDefparam->DstParam_t_StartWeekDay;
			s8RetValue += -1;
		}
		if(_dstparam.EndWeekDay > 6)
		{
			_dstparam.EndWeekDay = pstCustomDefparam->DstParam_t_EndWeekDay;
			s8RetValue += -1;
		}
		if(_dstparam.DstSwitch >= SWITCH_INVALID && _dstparam.DstSwitch != 3)
		{
			_dstparam.DstSwitch = pstCustomDefparam->DstParam_t_DstSwitch;
			s8RetValue += -1;
		}
		if(_dstparam.DstMode > 1)
		{
			_dstparam.DstMode = pstCustomDefparam->DstParam_t_DstMode;
			s8RetValue += -1;
		}
		if(_dstparam.OffSet > 2)
		{
			_dstparam.OffSet = pstCustomDefparam->DstParam_t_OffSet;
			s8RetValue += -1;
		}
		if(_dstparam.HaveDstTime > 1)
		{
			_dstparam.HaveDstTime = (RS_BOOL)pstCustomDefparam->DstParam_t_HaveDstTime;
			s8RetValue += -1;
		}

		return s8RetValue < 0 ? false:true;
	}
	#endif
/*********************DSTParam_Date_end***********************/	

	
/*********************CameraParam_Base_start*********************/
	bool CameraParam_Base::Parsedata2struct(hl::json::document& jsonDoc)
	{
		DEBUG("ok");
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
					Getdata4json_int("IRCutMode", tMainVal, _cameraparam[itmpChn].IRCutMode);
					Getdata4json_int("IRCutDelay", tMainVal, _cameraparam[itmpChn].IRCutDelay);
					Getdata4json_int("IRCutSensitive", tMainVal, _cameraparam[itmpChn].IRCutSensitive);
					Getdata4json_int("IRFuncType", tMainVal, _cameraparam[itmpChn].IRFuncType);
					Getdata4json_int("Mirror", tMainVal, _cameraparam[itmpChn].Mirror);
					Getdata4json_int("Flip", tMainVal, _cameraparam[itmpChn].Flip);
					Getdata4json_int("Rotate", tMainVal, _cameraparam[itmpChn].Rotate);
					Getdata4json_int("BackLightMode", tMainVal, _cameraparam[itmpChn].BackLightMode);
					Getdata4json_int("BackLightLevel", tMainVal, _cameraparam[itmpChn].BackLightLevel);
					Getdata4json_int("R3dnrMode", tMainVal, _cameraparam[itmpChn].R3dnrMode);
					Getdata4json_int("R3dnrThreshTarget", tMainVal, _cameraparam[itmpChn].R3dnrThreshTarget);
					Getdata4json_int("DefogMode", tMainVal, _cameraparam[itmpChn].DefogMode);
					Getdata4json_int("DefogStrength", tMainVal, _cameraparam[itmpChn].DefogStrength);
					Getdata4json_int("DwdrMode", tMainVal, _cameraparam[itmpChn].DwdrMode);
					Getdata4json_int("DwdrStrength", tMainVal, _cameraparam[itmpChn].DwdrStrength);
					Getdata4json_int("GainControlMode", tMainVal, _cameraparam[itmpChn].GainControlMode);
					Getdata4json_int("WBMode", tMainVal, _cameraparam[itmpChn].WBMode);
					Getdata4json_int("Rgain", tMainVal, _cameraparam[itmpChn].Rgain);
					Getdata4json_int("Ggain", tMainVal, _cameraparam[itmpChn].Ggain);
					Getdata4json_int("Bgain", tMainVal, _cameraparam[itmpChn].Bgain);
					Getdata4json_int("ShutterMode", tMainVal, _cameraparam[itmpChn].ShutterMode);
					Getdata4json_int("ShutterSpeed", tMainVal, _cameraparam[itmpChn].ShutterSpeed);
					Getdata4json_int("FlickerCtrl", tMainVal, _cameraparam[itmpChn].FlickerCtrl);
					
					Getdata4json_int("IRISEnable", tMainVal, _cameraparam[itmpChn].IRISEnable);
					Getdata4json_int("AutoFocusSwitch", tMainVal, _cameraparam[itmpChn].AutoFocusSwitch);
					Getdata4json_int("LEDEnable", tMainVal, _cameraparam[itmpChn].LEDEnable);
					Getdata4json_int("BackLightZone", tMainVal, _cameraparam[itmpChn].BackLightZone);
					Getdata4json_int("BackLightSwitch", tMainVal, _cameraparam[itmpChn].BackLightSwitch);
					Getdata4json_int("BackLightLevelBp", tMainVal, _cameraparam[itmpChn].BackLightLevelBp);
					Getdata4json_int("NewParamUsedCheck", tMainVal, _cameraparam[itmpChn].NewParamUsedCheck);
					Getdata4json_int("IRLEDStrength", tMainVal, _cameraparam[itmpChn].IRLEDStrength);
					GetvalueData4json_TimeSet("StartTime", jsonDoc, tMainVal, &_cameraparam[itmpChn].StartTime);
					GetvalueData4json_TimeSet("EndTime", jsonDoc, tMainVal, &_cameraparam[itmpChn].EndTime);
					Getdata4json_int("CameraParamMode", tMainVal, _cameraparam[itmpChn].CameraParamMode);

					Getdata4json_int("AntiShakeEnable", tMainVal, _cameraparam[itmpChn].AntiShakeEnable);
					Getdata4json_int("AntiShakeLevel", tMainVal, _cameraparam[itmpChn].AntiShakeLevel);
					Getdata4json_int("HLCSwitch", tMainVal, _cameraparam[itmpChn].HLCSwitch);
					Getdata4json_int("HLCStrength", tMainVal, _cameraparam[itmpChn].HLCStrength);
					Getdata4json_int("IRLEDStrengthEx", tMainVal, _cameraparam[itmpChn].IRLEDStrengthEx);
					Getdata4json_int("ShutterSpeedMax", tMainVal, _cameraparam[itmpChn].ShutterSpeedMax);
					Getdata4json_int("ShutterSpeedMin", tMainVal, _cameraparam[itmpChn].ShutterSpeedMin);
					Getdata4json_int("IrisValue", tMainVal, _cameraparam[itmpChn].IrisValue);
					Getdata4json_int("IrisMax", tMainVal, _cameraparam[itmpChn].IrisMax);
					Getdata4json_int("IrisMin", tMainVal, _cameraparam[itmpChn].IrisMin);
					Getdata4json_int("ImageSetting", tMainVal, _cameraparam[itmpChn].ImageSetting);
					Getdata4json_int("WhiteLight", tMainVal, _cameraparam[itmpChn].WhiteLight);
					Getdata4json_int("ImageSensitivity", tMainVal, _cameraparam[itmpChn].ImageSensitivity);
					Getdata4json_int("WarmLightLevel", tMainVal, _cameraparam[itmpChn].WarmLightLevel);
					Getdata4json_int("DISEnable", tMainVal, _cameraparam[itmpChn].DISEnable);
					Getdata4json_int("AntiOverEXPEnable", tMainVal, _cameraparam[itmpChn].AntiOverEXPEnable);
					Getdata4json_int("MaxZoomRatio", tMainVal, _cameraparam[itmpChn].MaxZoomRatio);
					Getdata4json_int("fiewangle_enable", tMainVal, _cameraparam[itmpChn].fiewangle_enable);
					Getdata4json_int("fiewangle_level", tMainVal, _cameraparam[itmpChn].fiewangle_level);
					Getdata4json_int("InfraredLed", tMainVal, _cameraparam[itmpChn].InfraredLed);
					Getdata4json_int("ShutterModeBP", tMainVal, _cameraparam[itmpChn].ShutterModeBP);
					Getdata4json_int("ShutterSpeedBP", tMainVal, _cameraparam[itmpChn].ShutterSpeedBP);
					Getdata4json_int("BackLightSwitchBP", tMainVal, _cameraparam[itmpChn].BackLightSwitchBP);
					Getdata4json_int("DwdrModeBP", tMainVal, _cameraparam[itmpChn].DwdrModeBP);
					Getdata4json_int("HLCSwitchBP", tMainVal, _cameraparam[itmpChn].HLCSwitchBP);
					Getdata4json_int("BackLightModeBP", tMainVal, _cameraparam[itmpChn].BackLightModeBP);
					Getdata4json_int("ImageSettingBP", tMainVal, _cameraparam[itmpChn].ImageSettingBP);
					Getdata4json_int("IRCutModeBP", tMainVal, _cameraparam[itmpChn].IRCutModeBP);
					Getdata4json_int("DwdrModeFDBP", tMainVal, _cameraparam[itmpChn].DwdrModeFDBP);
					Getdata4json_int("BackLightSwitchFDBP", tMainVal, _cameraparam[itmpChn].BackLightSwitchFDBP);
					Getdata4json_int("HLCSwitchFDBP", tMainVal, _cameraparam[itmpChn].HLCSwitchFDBP);
					Getdata4json_int("BackLightModeFDBP", tMainVal, _cameraparam[itmpChn].BackLightModeFDBP);
					Getdata4json_int("ShutterModeBP", tMainVal, _cameraparam[itmpChn].ShutterModeFDBP);
					Getdata4json_int("ShutterSpeedBP", tMainVal, _cameraparam[itmpChn].ShutterSpeedFDBP);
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

	}
	
	bool CameraParam_Base::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		int itmpChn = 0;
		for(; itmpChn < MAX_CHN_NUM; itmpChn++)
		{
			hl::json::Value tobjVal(hl::json::kObjectType);
			tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("IRCutMode", _cameraparam[itmpChn].IRCutMode, jsonDoc.GetAllocator());
			tobjVal.AddMember("IRCutDelay", _cameraparam[itmpChn].IRCutDelay, jsonDoc.GetAllocator());
			tobjVal.AddMember("IRCutSensitive", _cameraparam[itmpChn].IRCutSensitive, jsonDoc.GetAllocator());
			tobjVal.AddMember("IRFuncType", _cameraparam[itmpChn].IRFuncType, jsonDoc.GetAllocator());
			tobjVal.AddMember("Mirror", _cameraparam[itmpChn].Mirror, jsonDoc.GetAllocator());
			tobjVal.AddMember("Flip", _cameraparam[itmpChn].Flip, jsonDoc.GetAllocator());
			tobjVal.AddMember("Rotate", _cameraparam[itmpChn].Rotate, jsonDoc.GetAllocator());
			tobjVal.AddMember("BackLightMode", _cameraparam[itmpChn].BackLightMode, jsonDoc.GetAllocator());
			tobjVal.AddMember("BackLightLevel", _cameraparam[itmpChn].BackLightLevel, jsonDoc.GetAllocator());
			tobjVal.AddMember("R3dnrMode", _cameraparam[itmpChn].R3dnrMode, jsonDoc.GetAllocator());
			tobjVal.AddMember("R3dnrThreshTarget", _cameraparam[itmpChn].R3dnrThreshTarget, jsonDoc.GetAllocator());
			tobjVal.AddMember("DefogMode", _cameraparam[itmpChn].DefogMode, jsonDoc.GetAllocator());
			tobjVal.AddMember("DefogStrength",_cameraparam[itmpChn].DefogStrength, jsonDoc.GetAllocator());
			tobjVal.AddMember("DwdrMode",_cameraparam[itmpChn].DwdrMode, jsonDoc.GetAllocator());
			tobjVal.AddMember("DwdrStrength",_cameraparam[itmpChn].DwdrStrength, jsonDoc.GetAllocator());
			tobjVal.AddMember("GainControlMode",_cameraparam[itmpChn].GainControlMode, jsonDoc.GetAllocator());
			tobjVal.AddMember("WBMode", _cameraparam[itmpChn].WBMode, jsonDoc.GetAllocator());
			tobjVal.AddMember("Rgain", _cameraparam[itmpChn].Rgain, jsonDoc.GetAllocator());
			tobjVal.AddMember("Ggain", _cameraparam[itmpChn].Ggain, jsonDoc.GetAllocator());
			tobjVal.AddMember("Bgain", _cameraparam[itmpChn].Bgain, jsonDoc.GetAllocator());
			tobjVal.AddMember("ShutterMode", _cameraparam[itmpChn].ShutterMode, jsonDoc.GetAllocator());
			tobjVal.AddMember("ShutterSpeed", _cameraparam[itmpChn].ShutterSpeed, jsonDoc.GetAllocator());
			tobjVal.AddMember("FlickerCtrl", _cameraparam[itmpChn].FlickerCtrl, jsonDoc.GetAllocator());

			tobjVal.AddMember("IRISEnable", _cameraparam[itmpChn].IRISEnable, jsonDoc.GetAllocator());
			tobjVal.AddMember("AutoFocusSwitch", _cameraparam[itmpChn].AutoFocusSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("LEDEnable", _cameraparam[itmpChn].LEDEnable, jsonDoc.GetAllocator());
			tobjVal.AddMember("BackLightZone", _cameraparam[itmpChn].BackLightZone, jsonDoc.GetAllocator());
			tobjVal.AddMember("BackLightSwitch", _cameraparam[itmpChn].BackLightSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("BackLightLevelBp",_cameraparam[itmpChn].BackLightLevelBp, jsonDoc.GetAllocator());
			tobjVal.AddMember("NewParamUsedCheck",_cameraparam[itmpChn].NewParamUsedCheck, jsonDoc.GetAllocator());
			tobjVal.AddMember("IRLEDStrength", _cameraparam[itmpChn].IRLEDStrength, jsonDoc.GetAllocator());
			Add2TimesetMember("StartTime", jsonDoc, tobjVal, &_cameraparam[itmpChn].StartTime);		
			Add2TimesetMember("EndTime", jsonDoc, tobjVal, &_cameraparam[itmpChn].EndTime);
			tobjVal.AddMember("CameraParamMode", _cameraparam[itmpChn].CameraParamMode, jsonDoc.GetAllocator());
			tobjVal.AddMember("HLCSwitch", _cameraparam[itmpChn].HLCSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("AntiShakeEnable", _cameraparam[itmpChn].AntiShakeEnable, jsonDoc.GetAllocator());
			tobjVal.AddMember("AntiShakeLevel", _cameraparam[itmpChn].AntiShakeLevel, jsonDoc.GetAllocator());
			tobjVal.AddMember("HLCStrength", _cameraparam[itmpChn].HLCStrength, jsonDoc.GetAllocator());
			tobjVal.AddMember("IRLEDStrengthEx", _cameraparam[itmpChn].IRLEDStrengthEx, jsonDoc.GetAllocator());
			tobjVal.AddMember("ShutterSpeedMax", _cameraparam[itmpChn].ShutterSpeedMax, jsonDoc.GetAllocator());
			tobjVal.AddMember("ShutterSpeedMin", _cameraparam[itmpChn].ShutterSpeedMin, jsonDoc.GetAllocator());
			tobjVal.AddMember("IrisValue", _cameraparam[itmpChn].IrisValue, jsonDoc.GetAllocator());
			tobjVal.AddMember("IrisMax", _cameraparam[itmpChn].IrisMax, jsonDoc.GetAllocator());
			tobjVal.AddMember("IrisMin", _cameraparam[itmpChn].IrisMin, jsonDoc.GetAllocator());
			tobjVal.AddMember("ImageSetting",_cameraparam[itmpChn].ImageSetting, jsonDoc.GetAllocator());
			tobjVal.AddMember("WhiteLight",_cameraparam[itmpChn].WhiteLight, jsonDoc.GetAllocator());
			tobjVal.AddMember("ImageSensitivity",_cameraparam[itmpChn].ImageSensitivity, jsonDoc.GetAllocator());
			tobjVal.AddMember("WarmLightLevel",_cameraparam[itmpChn].WarmLightLevel, jsonDoc.GetAllocator());
			tobjVal.AddMember("DISEnable",_cameraparam[itmpChn].DISEnable, jsonDoc.GetAllocator());
			tobjVal.AddMember("AntiOverEXPEnable",_cameraparam[itmpChn].AntiOverEXPEnable, jsonDoc.GetAllocator());
			tobjVal.AddMember("MaxZoomRatio",_cameraparam[itmpChn].MaxZoomRatio, jsonDoc.GetAllocator());
			tobjVal.AddMember("fiewangle_enable", _cameraparam[itmpChn].fiewangle_enable, jsonDoc.GetAllocator());
			tobjVal.AddMember("fiewangle_level", _cameraparam[itmpChn].fiewangle_level, jsonDoc.GetAllocator());
			tobjVal.AddMember("InfraredLed",_cameraparam[itmpChn].InfraredLed, jsonDoc.GetAllocator());
			tobjVal.AddMember("ShutterModeBP",_cameraparam[itmpChn].ShutterModeBP, jsonDoc.GetAllocator());
			tobjVal.AddMember("ShutterSpeedBP",_cameraparam[itmpChn].ShutterSpeedBP, jsonDoc.GetAllocator());
			tobjVal.AddMember("BackLightSwitchBP",_cameraparam[itmpChn].BackLightSwitchBP, jsonDoc.GetAllocator());
			tobjVal.AddMember("DwdrModeBP",_cameraparam[itmpChn].DwdrModeBP, jsonDoc.GetAllocator());
			tobjVal.AddMember("HLCSwitchBP",_cameraparam[itmpChn].HLCSwitchBP, jsonDoc.GetAllocator());
			tobjVal.AddMember("BackLightModeBP",_cameraparam[itmpChn].BackLightModeBP, jsonDoc.GetAllocator());
			tobjVal.AddMember("ImageSettingBP",_cameraparam[itmpChn].ImageSettingBP, jsonDoc.GetAllocator());
			tobjVal.AddMember("IRCutModeBP",_cameraparam[itmpChn].IRCutModeBP, jsonDoc.GetAllocator());
			tobjVal.AddMember("BackLightSwitchFDBP",_cameraparam[itmpChn].BackLightSwitchFDBP, jsonDoc.GetAllocator());
			tobjVal.AddMember("DwdrModeFDBP",_cameraparam[itmpChn].DwdrModeFDBP, jsonDoc.GetAllocator());
			tobjVal.AddMember("HLCSwitchFDBP",_cameraparam[itmpChn].HLCSwitchFDBP, jsonDoc.GetAllocator());
			tobjVal.AddMember("BackLightModeFDBP",_cameraparam[itmpChn].BackLightModeFDBP, jsonDoc.GetAllocator());
			tobjVal.AddMember("ShutterModeFDBP",_cameraparam[itmpChn].ShutterModeFDBP, jsonDoc.GetAllocator());
			tobjVal.AddMember("ShutterSpeedFDBP",_cameraparam[itmpChn].ShutterSpeedFDBP, jsonDoc.GetAllocator());

			jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		}
		
		return true;

	}

	bool CameraParam_Base::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
		ReadOnlyparam_t stReadOnlyparam;
		IpcJParmManage::Instance().readonly_param()->ReadBackupParam(&stReadOnlyparam);
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
            if ((_cameraparam[i].ImageSetting == 2) || (_cameraparam[i].ImageSetting > 3) ||
                ((RS_FALSE == IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode) &&
                 (_cameraparam[i].ImageSetting == 0)))
            {
                if ((RS_FALSE == IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode) ||
                    pIpcJParmManage().getFuncSwitch()->CGJFlag)
                {
                    _cameraparam[i].ImageSetting = 1;
                }
                else
                {
                    _cameraparam[i].ImageSetting = 0;
                }
                s8RetValue += -1;
            }
            if(_cameraparam[i].IRCutMode > 5)
			{
				_cameraparam[i].IRCutMode = 0;
				s8RetValue += -1;
			}
			if(_cameraparam[i].IRCutDelay > 36)
			{
				_cameraparam[i].IRCutDelay = 2;
				s8RetValue += -1;
			}
			if(_cameraparam[i].IRCutSensitive > 2)
			{
				_cameraparam[i].IRCutSensitive = 0;
				s8RetValue += -1;
			}
			if(_cameraparam[i].IRFuncType > 1)
			{
				_cameraparam[i].IRFuncType = 1;
				s8RetValue += -1;
			}
			if(_cameraparam[i].Mirror > 1)
			{
				_cameraparam[i].Mirror = 0;
				s8RetValue += -1;
			}
			if(_cameraparam[i].Flip > 1)
			{
				_cameraparam[i].Flip = 0;
				s8RetValue += -1;
			}
			if(_cameraparam[i].Rotate > 3)
			{
				_cameraparam[i].Rotate = 0;
				s8RetValue += -1;
			}
			if(_cameraparam[i].BackLightSwitch > 1)
			{
				_cameraparam[i].BackLightSwitch = 0;
				s8RetValue += -1;
			}

			if(_cameraparam[i].BackLightMode > 6)
			{
				_cameraparam[i].BackLightMode = 0;
				s8RetValue += -1;
			}
			if(_cameraparam[i].BackLightZone > 4)
			{
				_cameraparam[i].BackLightZone = 4;
				s8RetValue += -1;
			}
			
			if(_cameraparam[i].BackLightLevel > 15)
			{
				_cameraparam[i].BackLightLevel = 1;
				s8RetValue += -1;
			}
			if(_cameraparam[i].BackLightLevelBp > 15)
			{
				_cameraparam[i].BackLightLevelBp = 1;
				s8RetValue += -1;
			}
			if(_cameraparam[i].AntiShakeLevel>7)
				{
				_cameraparam[i].AntiShakeLevel =4;
				s8RetValue +=-1;
			}
			if(_cameraparam[i].R3dnrMode > 2)
			{
				_cameraparam[i].R3dnrMode = 0;
				s8RetValue += -1;
			}
			if(_cameraparam[i].DefogMode > 2)
			{
				_cameraparam[i].DefogMode = 0;//1
				s8RetValue += -1;
			}

			if(_cameraparam[i].DwdrMode > 1)
			{
				_cameraparam[i].DwdrMode = 0;
				s8RetValue += -1;
			}
			
			if(_cameraparam[i].HLCSwitch > 1)
			{
				_cameraparam[i].HLCSwitch = 0;
				s8RetValue += -1;
			}
			if(_cameraparam[i].HLCStrength> 255)
			{
				_cameraparam[i].HLCStrength = 128;
				s8RetValue += -1;
			}
			if(IpcJParmManage::Instance().getFuncSwitch()->AGCSliderEnable == RS_TRUE)
			{
				if(_cameraparam[i].GainControlMode > 128)
				{
					_cameraparam[i].GainControlMode = 64;
					s8RetValue += -1;
				}
			}
			else
			{
				if(_cameraparam[i].GainControlMode > 3)
				{
					_cameraparam[i].GainControlMode = 2;
					s8RetValue += -1;
				}
			}
			if(_cameraparam[i].WBMode > 2)
			{
				_cameraparam[i].WBMode = 0;
				s8RetValue += -1;
			}
			if(_cameraparam[i].ShutterMode > 3)
			{
				_cameraparam[i].ShutterMode = 0;
				s8RetValue += -1;
			}
			if(_cameraparam[i].ShutterSpeed >= Shutter_Speed_MAX)
			{
				_cameraparam[i].ShutterSpeed = 1;
				s8RetValue += -1;
			}
			if(IpcJParmManage::Instance().getFuncSwitch()->SupportHDPROFlickerCtrl == RS_TRUE)
			{
				if(_cameraparam[i].FlickerCtrl > 4)
				{
					_cameraparam[i].FlickerCtrl = 1;
					s8RetValue += -1;
				}
			}
			else
			{
				if(_cameraparam[i].FlickerCtrl > 2)
				{
					_cameraparam[i].FlickerCtrl = 1;
					s8RetValue += -1;
				}
			}
			if(_cameraparam[i].IRISEnable> 1)
			{
				_cameraparam[i].IRISEnable = 1;
				s8RetValue += -1;
			}
			if(_cameraparam[i].AutoFocusSwitch> 1)
			{
				_cameraparam[i].AutoFocusSwitch = 0;
				s8RetValue += -1;
			}
			if(_cameraparam[i].AntiOverEXPEnable > 1)
			{
				_cameraparam[i].AntiOverEXPEnable = 0;
				s8RetValue += -1;
			}
			if(_cameraparam[i].ImageSensitivity < 0 || _cameraparam[i].ImageSensitivity > 3)
			{
				_cameraparam[i].ImageSensitivity = 1;
				s8RetValue += -1;
			}
			if(_cameraparam[i].WarmLightLevel < 0 || _cameraparam[i].WarmLightLevel > 3)
			{
				_cameraparam[i].WarmLightLevel = 1;
				s8RetValue += -1;
			}
			if(IpcJParmManage::Instance().getFuncSwitch()->IsRsDomeProduct)
			{
				if(_cameraparam[i].DISEnable > 1)
				{
					_cameraparam[i].DISEnable = 0;
					s8RetValue += -1;
				}
			}
			if(IpcJParmManage::Instance().getFuncSwitch()->SupportMcuDome)
			{
				if(_cameraparam[i].MaxZoomRatio > 4)
				{
					_cameraparam[i].MaxZoomRatio = 0;
					s8RetValue += -1;
				}
			}
			
			if(IpcJParmManage::Instance().getFuncSwitch()->CGJFlag)
			{
				if(_cameraparam[i].fiewangle_enable > 1)
				{
					_cameraparam[i].fiewangle_enable = 1;
				}

				if(_cameraparam[i].fiewangle_level < 0 || _cameraparam[i].fiewangle_level > 9)
				{
					_cameraparam[i].fiewangle_level = 0;
				}
				s8RetValue += -1;
			}
						
			if(0 == strcmp(stReadOnlyparam.ProductCode, "RPW1B"))
			{
				if(_cameraparam[i].InfraredLed > 1)
				{
					_cameraparam[i].InfraredLed = 0;
				}
			}
			else if(_cameraparam[i].InfraredLed != 1)
			{
				_cameraparam[i].InfraredLed = 1;
			}
		}
		return s8RetValue<0 ? false:true;
	}
	void CameraParam_Base::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_cameraparam), _cameraparam, sizeof(_cameraparam));
	}
	void CameraParam_Base::SetParamStructData(void *param, unsigned char bit)
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
			for(int i = 0; i < MAX_CHN_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_cameraparam[i], sizeof(_cameraparam[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_cameraparam, sizeof(_cameraparam), param, sizeof(_cameraparam));
		}
	}
	void* CameraParam_Base::GetParamStructPtr()
	{
		return (void *)_cameraparam;
	}
	
	bool CameraParam_Base::GetParamDataIsArray()	{	return true;}	
	
	void *CameraParam_Base::NewParamStructPtr()
	{
		unsigned int tsz = 0;

		CameraParam_t *pm = new CameraParam_t[MAX_CHN_NUM];
		tsz = sizeof(CameraParam_t)*MAX_CHN_NUM;
		rs_memcpy_s(pm, tsz, _cameraparam, tsz);

		return (void *)pm;
	}
/*********************CameraParam_Base_end***********************/ 

/*********************CameraParam_Data_start***********************/ 
 
	bool CameraParam_Data::SetDefaultParam()	
	{
		ReadOnlyparam_t stReadOnlyparam;
		IpcJParmManage::Instance().readonly_param()->ReadBackupParam(&stReadOnlyparam);

		for (int i = 0; i < MAX_CHN_NUM; i++)
		{
			if (IpcJParmManage::Instance().getFuncSwitch()->HidenGPIOAuto == RS_TRUE)
			{
				_cameraparam[i].IRCutMode = 3;
			}
			else if ((IpcJParmManage::Instance().getFuncSwitch()->WarmLightEnable == RS_TRUE) && \
					(IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode == RS_FALSE))
			{
				_cameraparam[i].IRCutMode = 1;
			}
			else
			{
				_cameraparam[i].IRCutMode = 0;
			}
#if defined(__PLATFORM_NT9852X__) && defined(__RS_DOME__)
            _cameraparam[i].IRCutMode = 3;
#endif
			rs_memset_s(&_cameraparam[i].StartTime, sizeof(TimeSet_t), 0, sizeof(TimeSet_t));
			rs_memset_s(&_cameraparam[i].EndTime, sizeof(TimeSet_t), 0, sizeof(TimeSet_t));
			_cameraparam[i].IRCutDelay = 2;
			_cameraparam[i].IRCutSensitive = 1;
			_cameraparam[i].IRFuncType = 1;
			_cameraparam[i].Mirror = 0;
			_cameraparam[i].Flip = 0;
			if (IpcJParmManage::Instance().getFuncSwitch()->BLCSliderEnable)
			{
				_cameraparam[i].BackLightMode = 0;
				_cameraparam[i].BackLightLevel = 2;
				_cameraparam[i].BackLightLevelBp = 2;
				_cameraparam[i].BackLightZone = 4;
				_cameraparam[i].BackLightSwitch = 0;
				SET_BIT(&_cameraparam[i].NewParamUsedCheck, 0);
			}
			else
			{
				_cameraparam[i].BackLightMode = 0;
				_cameraparam[i].BackLightSwitch = 0;
				_cameraparam[i].BackLightLevel = 1;
				_cameraparam[i].BackLightLevelBp = 1;
				CLR_BIT(&_cameraparam[i].NewParamUsedCheck, 0);
			}
			_cameraparam[i].R3dnrMode = 1;
			_cameraparam[i].R3dnrThreshTarget = 128;
			_cameraparam[i].DefogMode = 0;//pstSensorCfg->defaultDefog;
			_cameraparam[i].DefogStrength = 0x80;
			_cameraparam[i].DwdrMode = 0;
			_cameraparam[i].DwdrStrength = 0x80;
			_cameraparam[i].HLCSwitch = 0;
			_cameraparam[i].HLCStrength = 128;
			if (IpcJParmManage::Instance().getFuncSwitch()->AGCSliderEnable == RS_TRUE)
			{
				SET_BIT(&_cameraparam[i].NewParamUsedCheck, 1);
				_cameraparam[i].GainControlMode = 64;
			}
			else
			{
				CLR_BIT(&_cameraparam[i].NewParamUsedCheck, 1);
				_cameraparam[i].GainControlMode = 2;
			}
			_cameraparam[i].WBMode = 0;
			_cameraparam[i].Rgain = 44;
			_cameraparam[i].Ggain = 27;
			_cameraparam[i].Bgain = 54;
			_cameraparam[i].ShutterMode = 0;
			_cameraparam[i].ShutterSpeed = 1;
			_cameraparam[i].FlickerCtrl = IpcJParmManage::Instance().getFuncSwitch()->NTSCFormat ? 1 : 0;
			_cameraparam[i].CameraParamMode = 1;
			_cameraparam[i].LEDEnable = 5;
			_cameraparam[i].AntiShakeEnable = RS_FALSE;
			_cameraparam[i].AntiShakeLevel = 4;
			if((IpcJParmManage::Instance().getFuncSwitch()->WarmLightEnable) && (IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode == RS_FALSE))
			{
				_cameraparam[i].IRLEDStrength = 50;
				_cameraparam[i].IRLEDStrengthEx = 50;
			}
			else
			{
				_cameraparam[i].IRLEDStrength = 100;
				_cameraparam[i].IRLEDStrengthEx = 100;
			}
			
			_cameraparam[i].AutoFocusSwitch = 0;
			_cameraparam[i].IRISEnable = 0;
			_cameraparam[i].StartTime.Hour = 18;
			_cameraparam[i].EndTime.Hour = 6;
			if(IpcJParmManage::Instance().getFuncSwitch()->IsRsDomeProduct)
			{
				_cameraparam[i].ShutterSpeedMax = 0;
				_cameraparam[i].ShutterSpeedMin = 26;
				_cameraparam[i].IrisValue = DOME_IRIS_F_NO_1_4;
				_cameraparam[i].IrisMax = 100;
				_cameraparam[i].IrisMin = 0;
			}
			
			if ((RS_FALSE == IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode) ||
                pIpcJParmManage().getFuncSwitch()->CGJFlag)
            {
                _cameraparam[i].ImageSetting = 1;
            }
            else
            {
                _cameraparam[i].ImageSetting = 0;
            }

			_cameraparam[i].WhiteLight = 0;
			_cameraparam[i].ImageSensitivity = 1;
			_cameraparam[i].WarmLightLevel = 1;

			if(IpcJParmManage::Instance().getFuncSwitch()->IsRsDomeProduct)
			{
				_cameraparam[i].DISEnable = 0;
			}
			if(IpcJParmManage::Instance().getFuncSwitch()->SupportMcuDome)
			{
				_cameraparam[i].MaxZoomRatio = 0;
			}

			if(CHK_BIT_UNINT(&stReadOnlyparam.u32ParamReadOnlyUseFirst, 1))
			{
                _cameraparam[i].Rotate = (stReadOnlyparam.AngleRotation > 3) ? 0 : stReadOnlyparam.AngleRotation;
			}
			
			if(_cameraparam[i].Rotate == 1 || _cameraparam[i].Rotate == 3)
			{
				_cameraparam[i].Rotate--;
			}

			if(IpcJParmManage::Instance().getFuncSwitch()->CGJFlag)
			{
				_cameraparam[i].fiewangle_enable = SWITCH_ON;
				_cameraparam[i].fiewangle_level = 0;
			}	
					
			if(0 == strcmp(stReadOnlyparam.ProductCode, "RPW1B"))
			{
				_cameraparam[i].InfraredLed = 0;
				_cameraparam[i].LEDEnable = 5;
			}
			else
			{
				_cameraparam[i].InfraredLed = 1;
				_cameraparam[i].LEDEnable = 5;
			}
#if defined(__PLATFORM_MTK_SSC379G__)
            if(IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode && IpcJParmManage::Instance().getFuncSwitch()->IsRsDomeProduct)
            {
                _cameraparam[i].LEDEnable = 2; 
            }
#endif
			_cameraparam[i].AntiOverEXPEnable = SWITCH_OFF; 
			_cameraparam[i].ShutterModeBP = _cameraparam[i].ShutterMode;
			_cameraparam[i].ShutterSpeedBP = _cameraparam[i].ShutterSpeed;
			_cameraparam[i].BackLightSwitchBP = _cameraparam[i].BackLightSwitch;
			_cameraparam[i].DwdrModeBP = _cameraparam[i].DwdrMode;
			_cameraparam[i].HLCSwitchBP = _cameraparam[i].HLCSwitch;
			_cameraparam[i].BackLightModeBP = _cameraparam[i].BackLightMode;
			_cameraparam[i].ImageSettingBP = _cameraparam[i].ImageSetting;
			_cameraparam[i].IRCutModeBP = _cameraparam[i].IRCutMode;
			_cameraparam[i].BackLightSwitchFDBP = _cameraparam[i].BackLightSwitch;
			_cameraparam[i].DwdrModeFDBP = _cameraparam[i].DwdrMode;
			_cameraparam[i].HLCSwitchFDBP = _cameraparam[i].HLCSwitch;
			_cameraparam[i].BackLightModeFDBP = _cameraparam[i].BackLightMode;
			_cameraparam[i].ShutterModeFDBP = _cameraparam[i].ShutterMode;
			_cameraparam[i].ShutterSpeedFDBP = _cameraparam[i].ShutterSpeed;
		}
		
		return true;
	}
	bool CameraParam_Data::SetDefaultParam(unsigned char chn)
	{
		ReadOnlyparam_t stReadOnlyparam;
		IpcJParmManage::Instance().readonly_param()->ReadBackupParam(&stReadOnlyparam);

		for (int i = 0; i < MAX_CHN_NUM; i++)
		{
			if(i != chn)
			{
				continue;
			}

			if (IpcJParmManage::Instance().getFuncSwitch()->HidenGPIOAuto == RS_TRUE)
			{
				_cameraparam[i].IRCutMode = 3;
			}
			else if ((IpcJParmManage::Instance().getFuncSwitch()->WarmLightEnable == RS_TRUE) && \
					(IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode == RS_FALSE))
			{
				_cameraparam[i].IRCutMode = 1;
			}
			else
			{
				_cameraparam[i].IRCutMode = 0;
			}
#if defined(__PLATFORM_NT9852X__) && defined(__RS_DOME__)
            _cameraparam[i].IRCutMode = 3;
#endif
			rs_memset_s(&_cameraparam[i].StartTime, sizeof(TimeSet_t), 0, sizeof(TimeSet_t));
			rs_memset_s(&_cameraparam[i].EndTime, sizeof(TimeSet_t), 0, sizeof(TimeSet_t));
			_cameraparam[i].IRCutDelay = 2;
			_cameraparam[i].IRCutSensitive = 1;
			_cameraparam[i].IRFuncType = 1;
			_cameraparam[i].Mirror = 0;
			_cameraparam[i].Flip = 0;
			if (IpcJParmManage::Instance().getFuncSwitch()->BLCSliderEnable)
			{
				_cameraparam[i].BackLightMode = 0;
				_cameraparam[i].BackLightLevel = 2;
				_cameraparam[i].BackLightLevelBp = 2;
				_cameraparam[i].BackLightZone = 4;
				_cameraparam[i].BackLightSwitch = 0;
				SET_BIT(&_cameraparam[i].NewParamUsedCheck, 0);
			}
			else
			{
				_cameraparam[i].BackLightMode = 0;
				_cameraparam[i].BackLightSwitch = 0;
				_cameraparam[i].BackLightLevel = 1;
				_cameraparam[i].BackLightLevelBp = 1;
				CLR_BIT(&_cameraparam[i].NewParamUsedCheck, 0);
			}
			_cameraparam[i].R3dnrMode = 1;
			_cameraparam[i].R3dnrThreshTarget = 128;
			_cameraparam[i].DefogMode = 0;//pstSensorCfg->defaultDefog;
			_cameraparam[i].DefogStrength = 0x80;
			_cameraparam[i].DwdrMode = 0;
			_cameraparam[i].DwdrStrength = 0x80;
			_cameraparam[i].HLCSwitch = 0;
			_cameraparam[i].HLCStrength = 128;
			if (IpcJParmManage::Instance().getFuncSwitch()->AGCSliderEnable == RS_TRUE)
			{
				SET_BIT(&_cameraparam[i].NewParamUsedCheck, 1);
				_cameraparam[i].GainControlMode = 64;
			}
			else
			{
				CLR_BIT(&_cameraparam[i].NewParamUsedCheck, 1);
				_cameraparam[i].GainControlMode = 2;
			}
			_cameraparam[i].WBMode = 0;
			_cameraparam[i].Rgain = 44;
			_cameraparam[i].Ggain = 27;
			_cameraparam[i].Bgain = 54;
			_cameraparam[i].ShutterMode = 0;
			_cameraparam[i].ShutterSpeed = 1;
			_cameraparam[i].FlickerCtrl = IpcJParmManage::Instance().getFuncSwitch()->NTSCFormat ? 1 : 0;
			_cameraparam[i].CameraParamMode = 1;
			_cameraparam[i].LEDEnable = 5;
			_cameraparam[i].AntiShakeEnable = RS_FALSE;
			_cameraparam[i].AntiShakeLevel = 4;
			if((IpcJParmManage::Instance().getFuncSwitch()->WarmLightEnable) && (IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode == RS_FALSE))
			{
				_cameraparam[i].IRLEDStrength = 50;
				_cameraparam[i].IRLEDStrengthEx = 50;
			}
			else
			{
				_cameraparam[i].IRLEDStrength = 100;
				_cameraparam[i].IRLEDStrengthEx = 100;
			}
			
			_cameraparam[i].AutoFocusSwitch = 0;
			_cameraparam[i].IRISEnable = 0;
			_cameraparam[i].StartTime.Hour = 18;
			_cameraparam[i].EndTime.Hour = 6;
			if(IpcJParmManage::Instance().getFuncSwitch()->IsRsDomeProduct)
			{
				_cameraparam[i].ShutterSpeedMax = 0;
				_cameraparam[i].ShutterSpeedMin = 26;
				_cameraparam[i].IrisValue = DOME_IRIS_F_NO_1_4;
				_cameraparam[i].IrisMax = 100;
				_cameraparam[i].IrisMin = 0;
			}

            if ((RS_FALSE == IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode) ||
                pIpcJParmManage().getFuncSwitch()->CGJFlag)
            {
                _cameraparam[i].ImageSetting = 1;
            }
            else
            {
                _cameraparam[i].ImageSetting = 0;
            }

			_cameraparam[i].WhiteLight = 0;
			_cameraparam[i].ImageSensitivity = 1;
			_cameraparam[i].WarmLightLevel = 1;

			if(IpcJParmManage::Instance().getFuncSwitch()->IsRsDomeProduct)
			{
				_cameraparam[i].DISEnable = 0;
			}
			if(IpcJParmManage::Instance().getFuncSwitch()->SupportMcuDome)
			{
				_cameraparam[i].MaxZoomRatio = 0;
			}

			if(CHK_BIT_UNINT(&stReadOnlyparam.u32ParamReadOnlyUseFirst, 1))
			{
                _cameraparam[i].Rotate = (stReadOnlyparam.AngleRotation > 3) ? 0 : stReadOnlyparam.AngleRotation;
			}
			
			if(_cameraparam[i].Rotate == 1 || _cameraparam[i].Rotate == 3)
			{
				_cameraparam[i].Rotate--;
			}

			if(IpcJParmManage::Instance().getFuncSwitch()->CGJFlag)
			{
				_cameraparam[i].fiewangle_enable = SWITCH_ON;
				_cameraparam[i].fiewangle_level = 0;
			}	
			
			if(0 == strcmp(stReadOnlyparam.ProductCode, "RPW1B"))
			{
				_cameraparam[i].InfraredLed = 0;
				_cameraparam[i].LEDEnable = 5;
			}
			else
			{
				_cameraparam[i].InfraredLed = 1;
				_cameraparam[i].LEDEnable = 5;
			}
#if defined(__PLATFORM_MTK_SSC379G__)
            if(IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode && IpcJParmManage::Instance().getFuncSwitch()->IsRsDomeProduct)
            {
                _cameraparam[i].LEDEnable = 2; 
            }
#endif
			_cameraparam[i].AntiOverEXPEnable = SWITCH_OFF; 
			_cameraparam[i].ShutterModeBP = _cameraparam[i].ShutterMode;
			_cameraparam[i].ShutterSpeedBP = _cameraparam[i].ShutterSpeed;
			_cameraparam[i].BackLightSwitchBP = _cameraparam[i].BackLightSwitch;
			_cameraparam[i].DwdrModeBP = _cameraparam[i].DwdrMode;
			_cameraparam[i].HLCSwitchBP = _cameraparam[i].HLCSwitch;
			_cameraparam[i].BackLightModeBP = _cameraparam[i].BackLightMode;
			_cameraparam[i].ImageSettingBP = _cameraparam[i].ImageSetting;
			_cameraparam[i].IRCutModeBP = _cameraparam[i].IRCutMode;
			_cameraparam[i].BackLightSwitchFDBP = _cameraparam[i].BackLightSwitch;
			_cameraparam[i].DwdrModeFDBP = _cameraparam[i].DwdrMode;
			_cameraparam[i].HLCSwitchFDBP = _cameraparam[i].HLCSwitch;
			_cameraparam[i].BackLightModeFDBP = _cameraparam[i].BackLightMode;
			_cameraparam[i].ShutterModeFDBP = _cameraparam[i].ShutterMode;
			_cameraparam[i].ShutterSpeedFDBP = _cameraparam[i].ShutterSpeed;
		}
		
		return true;
	}

	#ifdef _SUPPORT_CUSTOM_CONFIG_
	bool CameraParam_Data::SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn)
	{
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(!CHK_BIT_BYTE(&chn, i))
			{
				continue;
			}
			if(CustomConfig::Instance()->chkCustomparamMap(CameraParam_t_FlickerCtrl_E))
			{
				if(pstCustomDefparam->CameraParam_t_FlickerCtrl == 3)
				{
					_cameraparam[i].FlickerCtrl = IpcJParmManage::Instance().getFuncSwitch()->NTSCFormat ? 1:0;
				}
				else
				{
					_cameraparam[i].FlickerCtrl = pstCustomDefparam->CameraParam_t_FlickerCtrl;
				}
			}
			if(CustomConfig::Instance()->chkCustomparamMap(CameraParam_t_WdrMode_E))
				_cameraparam[i].DwdrMode = pstCustomDefparam->CameraParam_t_WdrMode;
			if(CustomConfig::Instance()->chkCustomparamMap(CameraParam_t_GainControlMode_E))
				_cameraparam[i].GainControlMode = pstCustomDefparam->CameraParam_t_GainControlMode;
			if(CustomConfig::Instance()->chkCustomparamMap(CameraParam_t_ShutterMode_E))
				_cameraparam[i].ShutterMode  = pstCustomDefparam->CameraParam_t_ShutterMode;
			
			if(IpcJParmManage::Instance().getFuncSwitch()->SupportHDPROFlickerCtrl)
			{
				_cameraparam[i].ShutterSpeed = 4;
			}
			else
			{
				if(CustomConfig::Instance()->chkCustomparamMap(CameraParam_t_ShutterSpeed_E))
					_cameraparam[i].ShutterSpeed = pstCustomDefparam->CameraParam_t_ShutterSpeed;
			}
			if(CustomConfig::Instance()->chkCustomparamMap(CameraParam_t_DefogMode_E))
				_cameraparam[i].DefogMode= pstCustomDefparam->CameraParam_t_DefogMode;
		}
		
		return true;
	}
	
	bool CameraParam_Data::ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam)
	{
		return true;
	}
	#endif
/*********************CameraParam_Data_end***********************/ 

/*********************CameraParam_Data_start***********************/ 

	bool CameraParam_Night::SetDefaultParam()
	{
		ReadOnlyparam_t stReadOnlyparam;
		IpcJParmManage::Instance().readonly_param()->ReadBackupParam(&stReadOnlyparam);

		for (int i = 0; i < MAX_CHN_NUM; i++)
		{
			if (IpcJParmManage::Instance().getFuncSwitch()->HidenGPIOAuto == RS_TRUE)
			{
				_cameraparam[i].IRCutMode = 3;
			}
			else if ((IpcJParmManage::Instance().getFuncSwitch()->WarmLightEnable == RS_TRUE) && \
					(IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode == RS_FALSE))
			{
				_cameraparam[i].IRCutMode = 1;
			}
			else
			{
				_cameraparam[i].IRCutMode = 0;
			}
#if defined(__PLATFORM_NT9852X__) && defined(__RS_DOME__)
            _cameraparam[i].IRCutMode = 3;
#endif
			rs_memset_s(&_cameraparam[i].StartTime, sizeof(TimeSet_t), 0, sizeof(TimeSet_t));
			rs_memset_s(&_cameraparam[i].EndTime, sizeof(TimeSet_t), 0, sizeof(TimeSet_t));
			_cameraparam[i].IRCutDelay = 2;
			_cameraparam[i].IRCutSensitive = 1;
			_cameraparam[i].IRFuncType = 1;
			_cameraparam[i].Mirror = 0;
			_cameraparam[i].Flip = 0;
			if (IpcJParmManage::Instance().getFuncSwitch()->BLCSliderEnable)
			{
				_cameraparam[i].BackLightMode = 0;
				_cameraparam[i].BackLightLevel = 2;
				_cameraparam[i].BackLightLevelBp = 2;
				_cameraparam[i].BackLightZone = 4;
				_cameraparam[i].BackLightSwitch = 0;
				SET_BIT(&_cameraparam[i].NewParamUsedCheck, 0);
			}
			else
			{
				_cameraparam[i].BackLightMode = 0;
				_cameraparam[i].BackLightSwitch = 0;
				_cameraparam[i].BackLightLevel = 1;
				_cameraparam[i].BackLightLevelBp = 1;
				CLR_BIT(&_cameraparam[i].NewParamUsedCheck, 0);
			}
			_cameraparam[i].R3dnrMode = 1;
			_cameraparam[i].R3dnrThreshTarget = 128;
			_cameraparam[i].DefogMode = 0;//pstSensorCfg->defaultDefog;
			_cameraparam[i].DefogStrength = 0x80;
			_cameraparam[i].DwdrMode = 0;
			_cameraparam[i].DwdrStrength = 0x80;
			_cameraparam[i].HLCSwitch = 0;
			_cameraparam[i].HLCStrength = 128;
			if (IpcJParmManage::Instance().getFuncSwitch()->AGCSliderEnable == RS_TRUE)
			{
				SET_BIT(&_cameraparam[i].NewParamUsedCheck, 1);
				_cameraparam[i].GainControlMode = 64;
			}
			else
			{
				CLR_BIT(&_cameraparam[i].NewParamUsedCheck, 1);
				_cameraparam[i].GainControlMode = 2;
			}
			_cameraparam[i].WBMode = 0;
			_cameraparam[i].Rgain = 44;
			_cameraparam[i].Ggain = 27;
			_cameraparam[i].Bgain = 54;
			_cameraparam[i].ShutterMode = 0;
			_cameraparam[i].ShutterSpeed = 1;
			_cameraparam[i].FlickerCtrl = IpcJParmManage::Instance().getFuncSwitch()->NTSCFormat ? 1 : 0;
			_cameraparam[i].CameraParamMode = 1;
			_cameraparam[i].LEDEnable = 5;
			_cameraparam[i].AntiShakeEnable = RS_FALSE;
			_cameraparam[i].AntiShakeLevel = 4;
			if((IpcJParmManage::Instance().getFuncSwitch()->WarmLightEnable) && (IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode == RS_FALSE))
			{
				_cameraparam[i].IRLEDStrength = 50;
				_cameraparam[i].IRLEDStrengthEx = 50;
			}
			else
			{
				_cameraparam[i].IRLEDStrength = 100;
				_cameraparam[i].IRLEDStrengthEx = 100;
			}
			
			_cameraparam[i].AutoFocusSwitch = 0;
			_cameraparam[i].IRISEnable = 0;
			_cameraparam[i].StartTime.Hour = 18;
			_cameraparam[i].EndTime.Hour = 6;
			if(IpcJParmManage::Instance().getFuncSwitch()->IsRsDomeProduct)
			{
				_cameraparam[i].ShutterSpeedMax = 0;
				_cameraparam[i].ShutterSpeedMin = 26;
				_cameraparam[i].IrisValue = DOME_IRIS_F_NO_1_4;
				_cameraparam[i].IrisMax = 100;
				_cameraparam[i].IrisMin = 0;
			}

            if ((RS_FALSE == IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode) ||
                pIpcJParmManage().getFuncSwitch()->CGJFlag)
            {
                _cameraparam[i].ImageSetting = 1;
            }
            else
            {
                _cameraparam[i].ImageSetting = 0;
            }

			_cameraparam[i].WhiteLight = 0;
			_cameraparam[i].ImageSensitivity = 1;
			_cameraparam[i].WarmLightLevel = 1;
			_cameraparam[i].AntiOverEXPEnable = SWITCH_OFF;
			if(CHK_BIT_UNINT(&stReadOnlyparam.u32ParamReadOnlyUseFirst, 1))
			{
                _cameraparam[i].Rotate = (stReadOnlyparam.AngleRotation > 3) ? 0 : stReadOnlyparam.AngleRotation;
			}
			
			if(_cameraparam[i].Rotate == 1 || _cameraparam[i].Rotate == 3)
			{
				_cameraparam[i].Rotate--;
			}
			
			if(0 == strcmp(stReadOnlyparam.ProductCode, "RPW1B"))
			{
				_cameraparam[i].InfraredLed = 0;
				_cameraparam[i].LEDEnable = 1;
			}
			else
			{
				_cameraparam[i].InfraredLed = 1;
				_cameraparam[i].LEDEnable = 5;
			}
#if defined(__PLATFORM_MTK_SSC379G__)
            if(IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode && IpcJParmManage::Instance().getFuncSwitch()->IsRsDomeProduct)
            {
                _cameraparam[i].LEDEnable = 2; 
            }
#endif
			_cameraparam[i].ShutterModeBP = _cameraparam[i].ShutterMode;
			_cameraparam[i].ShutterSpeedBP = _cameraparam[i].ShutterSpeed;
			_cameraparam[i].BackLightSwitchBP = _cameraparam[i].BackLightSwitch;
			_cameraparam[i].DwdrModeBP = _cameraparam[i].DwdrMode;
			_cameraparam[i].HLCSwitchBP = _cameraparam[i].HLCSwitch;
			_cameraparam[i].BackLightModeBP = _cameraparam[i].BackLightMode;
			_cameraparam[i].ImageSettingBP = _cameraparam[i].ImageSetting;
			_cameraparam[i].IRCutModeBP = _cameraparam[i].IRCutMode;
			_cameraparam[i].BackLightSwitchFDBP = _cameraparam[i].BackLightSwitch;
			_cameraparam[i].DwdrModeFDBP = _cameraparam[i].DwdrMode;
			_cameraparam[i].HLCSwitchFDBP = _cameraparam[i].HLCSwitch;
			_cameraparam[i].BackLightModeFDBP = _cameraparam[i].BackLightMode;
			_cameraparam[i].ShutterModeFDBP = _cameraparam[i].ShutterMode;
			_cameraparam[i].ShutterSpeedFDBP = _cameraparam[i].ShutterSpeed;
		}
		
		return true;
	}
	bool CameraParam_Night::SetDefaultParam(unsigned char chn)
	{
		ReadOnlyparam_t stReadOnlyparam;
		IpcJParmManage::Instance().readonly_param()->ReadBackupParam(&stReadOnlyparam);

		for (int i = 0; i < MAX_CHN_NUM; i++)
		{
			if(i != chn)
			{
				continue;
			}

			if (IpcJParmManage::Instance().getFuncSwitch()->HidenGPIOAuto == RS_TRUE)
			{
				_cameraparam[i].IRCutMode = 3;
			}
			else if ((IpcJParmManage::Instance().getFuncSwitch()->WarmLightEnable == RS_TRUE) && \
					(IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode == RS_FALSE))
			{
				_cameraparam[i].IRCutMode = 1;
			}
			else
			{
				_cameraparam[i].IRCutMode = 0;
			}
#if defined(__PLATFORM_NT9852X__) && defined(__RS_DOME__)
            _cameraparam[i].IRCutMode = 3;
#endif
			rs_memset_s(&_cameraparam[i].StartTime, sizeof(TimeSet_t), 0, sizeof(TimeSet_t));
			rs_memset_s(&_cameraparam[i].EndTime, sizeof(TimeSet_t), 0, sizeof(TimeSet_t));
			_cameraparam[i].IRCutDelay = 2;
			_cameraparam[i].IRCutSensitive = 1;
			_cameraparam[i].IRFuncType = 1;
			_cameraparam[i].Mirror = 0;
			_cameraparam[i].Flip = 0;
			if (IpcJParmManage::Instance().getFuncSwitch()->BLCSliderEnable)
			{
				_cameraparam[i].BackLightMode = 0;
				_cameraparam[i].BackLightLevel = 2;
				_cameraparam[i].BackLightLevelBp = 2;
				_cameraparam[i].BackLightZone = 4;
				_cameraparam[i].BackLightSwitch = 0;
				SET_BIT(&_cameraparam[i].NewParamUsedCheck, 0);
			}
			else
			{
				_cameraparam[i].BackLightMode = 0;
				_cameraparam[i].BackLightSwitch = 0;
				_cameraparam[i].BackLightLevel = 1;
				_cameraparam[i].BackLightLevelBp = 1;
				CLR_BIT(&_cameraparam[i].NewParamUsedCheck, 0);
			}
			_cameraparam[i].R3dnrMode = 1;
			_cameraparam[i].R3dnrThreshTarget = 128;
			_cameraparam[i].DefogMode = 0;//pstSensorCfg->defaultDefog;
			_cameraparam[i].DefogStrength = 0x80;
			_cameraparam[i].DwdrMode = 0;
			_cameraparam[i].DwdrStrength = 0x80;
			_cameraparam[i].HLCSwitch = 0;
			_cameraparam[i].HLCStrength = 128;
			if (IpcJParmManage::Instance().getFuncSwitch()->AGCSliderEnable == RS_TRUE)
			{
				SET_BIT(&_cameraparam[i].NewParamUsedCheck, 1);
				_cameraparam[i].GainControlMode = 64;
			}
			else
			{
				CLR_BIT(&_cameraparam[i].NewParamUsedCheck, 1);
				_cameraparam[i].GainControlMode = 2;
			}
			_cameraparam[i].WBMode = 0;
			_cameraparam[i].Rgain = 44;
			_cameraparam[i].Ggain = 27;
			_cameraparam[i].Bgain = 54;
			_cameraparam[i].ShutterMode = 0;
			_cameraparam[i].ShutterSpeed = 1;
			_cameraparam[i].FlickerCtrl = IpcJParmManage::Instance().getFuncSwitch()->NTSCFormat ? 1 : 0;
			_cameraparam[i].CameraParamMode = 1;
			_cameraparam[i].LEDEnable = 5;
			_cameraparam[i].AntiShakeEnable = RS_FALSE;
			_cameraparam[i].AntiShakeLevel = 4;
			if((IpcJParmManage::Instance().getFuncSwitch()->WarmLightEnable) && (IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode == RS_FALSE))
			{
				_cameraparam[i].IRLEDStrength = 50;
				_cameraparam[i].IRLEDStrengthEx = 50;
			}
			else
			{
				_cameraparam[i].IRLEDStrength = 100;
				_cameraparam[i].IRLEDStrengthEx = 100;
			}
			
			_cameraparam[i].AutoFocusSwitch = 0;
			_cameraparam[i].IRISEnable = 0;
			_cameraparam[i].StartTime.Hour = 18;
			_cameraparam[i].EndTime.Hour = 6;
			if(IpcJParmManage::Instance().getFuncSwitch()->IsRsDomeProduct)
			{
				_cameraparam[i].ShutterSpeedMax = 0;
				_cameraparam[i].ShutterSpeedMin = 26;
				_cameraparam[i].IrisValue = DOME_IRIS_F_NO_1_4;
				_cameraparam[i].IrisMax = 100;
				_cameraparam[i].IrisMin = 0;
			}

            if ((RS_FALSE == IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode) ||
                pIpcJParmManage().getFuncSwitch()->CGJFlag)
            {
                _cameraparam[i].ImageSetting = 1;
            }
            else
            {
                _cameraparam[i].ImageSetting = 0;
            }

			_cameraparam[i].WhiteLight = 0;
			_cameraparam[i].ImageSensitivity = 1;
			_cameraparam[i].WarmLightLevel = 1;
			_cameraparam[i].AntiOverEXPEnable = SWITCH_OFF;
			if(CHK_BIT_UNINT(&stReadOnlyparam.u32ParamReadOnlyUseFirst, 1))
			{
                _cameraparam[i].Rotate = (stReadOnlyparam.AngleRotation > 3) ? 0 : stReadOnlyparam.AngleRotation;
			}
			
			if(_cameraparam[i].Rotate == 1 || _cameraparam[i].Rotate == 3)
			{
				_cameraparam[i].Rotate--;
			}
			
			if(0 == strcmp(stReadOnlyparam.ProductCode, "RPW1B"))
			{
				_cameraparam[i].InfraredLed = 0;
				_cameraparam[i].LEDEnable = 1;
			}
			else
			{
				_cameraparam[i].InfraredLed = 1;
				_cameraparam[i].LEDEnable = 5;
			}
#if defined(__PLATFORM_MTK_SSC379G__)
            if(IpcJParmManage::Instance().getFuncSwitch()->SupportFullColorMode && IpcJParmManage::Instance().getFuncSwitch()->IsRsDomeProduct)
            {
                _cameraparam[i].LEDEnable = 2; 
            }
#endif
			_cameraparam[i].ShutterModeBP = _cameraparam[i].ShutterMode;
			_cameraparam[i].ShutterSpeedBP = _cameraparam[i].ShutterSpeed;
			_cameraparam[i].BackLightSwitchBP = _cameraparam[i].BackLightSwitch;
			_cameraparam[i].DwdrModeBP = _cameraparam[i].DwdrMode;
			_cameraparam[i].HLCSwitchBP = _cameraparam[i].HLCSwitch;
			_cameraparam[i].BackLightModeBP = _cameraparam[i].BackLightMode;
			_cameraparam[i].ImageSettingBP = _cameraparam[i].ImageSetting;
			_cameraparam[i].IRCutModeBP = _cameraparam[i].IRCutMode;
			_cameraparam[i].BackLightSwitchFDBP = _cameraparam[i].BackLightSwitch;
			_cameraparam[i].DwdrModeFDBP = _cameraparam[i].DwdrMode;
			_cameraparam[i].HLCSwitchFDBP = _cameraparam[i].HLCSwitch;
			_cameraparam[i].BackLightModeFDBP = _cameraparam[i].BackLightMode;
			_cameraparam[i].ShutterModeFDBP = _cameraparam[i].ShutterMode;
			_cameraparam[i].ShutterSpeedFDBP = _cameraparam[i].ShutterSpeed;
		}
		
		return true;
	}
/*********************CameraParam_Data_end***********************/

/*********************UserParam_Data start***********************/
	UserParam_Data::UserParam_Data():JsonparamBase(TYPE_SYSTEM_USER)
	{
		rs_memset_s(_userPm, sizeof(_userPm), 0, sizeof(_userPm));
	}
	
	bool UserParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					auto value_user = tMainVal.FindMember("User");
					if(value_user != tMainVal.MemberEnd() && value_user->value.IsArray())
					{		
						for (unsigned int u = 0; u < value_user->value.Size(); ++u)
						{	
							hl::json::Value &tSubVal = value_user->value[u];
							Getdata4json_charstring("UserName", tSubVal, _userPm[u].UserName, sizeof(_userPm[u].UserName));
							Getdata4json_charstring("Password", tSubVal, _userPm[u].Password, sizeof(_userPm[u].Password));
							Getdata4json_charstring("PwdConfirm", tSubVal, _userPm[u].PwdConfirm, sizeof(_userPm[u].PwdConfirm));
							Getdata4json_uint("UserSetRight", tSubVal, _userPm[u].UserSetRight);
							Getdata4json_uint("PreviewChannel", tSubVal, _userPm[u].PreviewChannel);
							Getdata4json_uint("PlayBackChannel", tSubVal, _userPm[u].PlayBackChannel);
							Getdata4json_uint("BackupChannel", tSubVal, _userPm[u].BackupChannel);
							Getdata4json_int("UserPlayBack", tSubVal, _userPm[u].UserPlayBack);
							Getdata4json_int("UserBackup", tSubVal, _userPm[u].UserBackup);
							Getdata4json_int("UserPreview", tSubVal, _userPm[u].UserPreview);
							Getdata4json_int("UserSwitch", tSubVal, _userPm[u].UserSwitch);
							Getdata4json_int("PwdSwitch", tSubVal, _userPm[u].PwdSwitch);
							Getdata4json_int("IsLive", tSubVal, _userPm[u].IsLive);
							Getdata4json_int("FirstLoginFlag", tSubVal, _userPm[u].FirstLoginFlag);
							Getdata4json_int("RtspRight", tSubVal, _userPm[u].RtspRight);
							Getdata4json_int("OnvifRight", tSubVal, _userPm[u].OnvifRight);
							GetvalueData4json_DateTime("stLastModifyPasswd", tSubVal, jsonDoc, &_userPm[u].stLastModifyPasswd);
							Getdata4json_int("RecoverPasswordFlag", tSubVal, _userPm[u].RecoverPasswordFlag);
						}
					}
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
	}
	
	bool UserParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray(); 		//"sysUser"
		hl::json::Value tobjVal(hl::json::kObjectType); //"sysUser[]"
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());//"ch:0"
		
		hl::json::Value tarruser(hl::json::kArrayType);
		for(int i=0; i<MAX_USER_NUM; i++)
		{
			hl::json::Value tobjuser(hl::json::kObjectType);
			hl::json::Value tval;
			Add2stringMember("UserName", tobjuser, jsonDoc, _userPm[i].UserName);
			Add2stringMember("Password", tobjuser, jsonDoc, _userPm[i].Password);
			Add2stringMember("PwdConfirm", tobjuser, jsonDoc, _userPm[i].PwdConfirm);
			tval.SetUint(_userPm[i].UserSetRight);
			tobjuser.AddMember("UserSetRight", tval, jsonDoc.GetAllocator());
			tval.SetUint(_userPm[i].PreviewChannel);
			tobjuser.AddMember("PreviewChannel", tval, jsonDoc.GetAllocator());
			tval.SetUint(_userPm[i].PlayBackChannel);
			tobjuser.AddMember("PlayBackChannel", tval, jsonDoc.GetAllocator());
			tval.SetUint(_userPm[i].BackupChannel);
			tobjuser.AddMember("BackupChannel", tval, jsonDoc.GetAllocator());
			tobjuser.AddMember("UserPlayBack", _userPm[i].UserPlayBack, jsonDoc.GetAllocator());
			tobjuser.AddMember("UserBackup", _userPm[i].UserBackup, jsonDoc.GetAllocator());
			tobjuser.AddMember("UserPreview", _userPm[i].UserPreview, jsonDoc.GetAllocator());
			tobjuser.AddMember("UserSwitch",_userPm[i].UserSwitch, jsonDoc.GetAllocator());
			tobjuser.AddMember("PwdSwitch",_userPm[i].PwdSwitch, jsonDoc.GetAllocator());
			tobjuser.AddMember("IsLive",_userPm[i].IsLive, jsonDoc.GetAllocator());
			tobjuser.AddMember("FirstLoginFlag",_userPm[i].FirstLoginFlag, jsonDoc.GetAllocator());
			tobjuser.AddMember("RtspRight",_userPm[i].RtspRight, jsonDoc.GetAllocator());
			tobjuser.AddMember("OnvifRight",_userPm[i].OnvifRight, jsonDoc.GetAllocator());
			AddvalueData2json_DateTime("stLastModifyPasswd", tobjuser, jsonDoc, &_userPm[i].stLastModifyPasswd);
			tobjuser.AddMember("RecoverPasswordFlag",_userPm[i].RecoverPasswordFlag, jsonDoc.GetAllocator());

			tarruser.PushBack(tobjuser, jsonDoc.GetAllocator());
		}
		tobjVal.AddMember("User", tarruser, jsonDoc.GetAllocator());
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	
	bool UserParam_Data::SetDefaultParam()
	{
		IpcSysJsonPara::RtspParam_t stRtspParam;
		IpcJParmManage::Instance().GetParameterWithoutLock(IpcSysJsonPara::TYPE_NETWORK_RTSP, &stRtspParam);
		rs_memcpy_s(stRtspParam.RtspUserName, sizeof(stRtspParam.RtspUserName), USER_CONFIG, sizeof(USER_CONFIG));
		rs_memcpy_s(stRtspParam.RtspPassword, sizeof(stRtspParam.RtspPassword), USER_CONFIG, sizeof(USER_CONFIG));
		rs_memcpy_s(_userPm[0].UserName, sizeof(_userPm[0].UserName), USER_CONFIG, sizeof(USER_CONFIG));
		rs_memcpy_s(_userPm[0].Password, sizeof(_userPm[0].Password), USER_CONFIG, sizeof(USER_CONFIG));
		rs_memcpy_s(_userPm[0].PwdConfirm, sizeof(_userPm[0].PwdConfirm), USER_CONFIG, sizeof(USER_CONFIG));
	
		_userPm[0].UserSwitch = SWITCH_ON;
		_userPm[0].PwdSwitch = SWITCH_ON;
		_userPm[0].IsLive = 0;
		_userPm[0].UserSetRight = 0xffffffff;
		_userPm[0].UserPlayBack = 1;
		_userPm[0].PlayBackChannel = 0xffffffff;
		_userPm[0].UserBackup = 0xff;
		_userPm[0].BackupChannel = 0xffffffff;
		_userPm[0].UserPreview = 0xff;
		_userPm[0].PreviewChannel = 0xffffffff;
		_userPm[0].FirstLoginFlag = 1;
		_userPm[0].RecoverPasswordFlag = _userPm[0].FirstLoginFlag == 1 ? 0 : 2;
		_userPm[0].RtspRight = 1;
		 
		for (int i = 1; i < MAX_USER_NUM; i++)
		{
			rs_snprintf_s(_userPm[i].UserName, sizeof(_userPm[i].UserName), sizeof(_userPm[i].UserName)-1, "user%d", i);
			rs_memset_s(_userPm[i].Password, sizeof(_userPm[i].Password), 0, sizeof(_userPm[i].Password));
			rs_memset_s(_userPm[i].PwdConfirm, sizeof(_userPm[i].PwdConfirm), 0, sizeof(_userPm[i].PwdConfirm));
#ifdef _UI_5_0_
			_userPm[i].PwdSwitch = SWITCH_ON;
#else
			_userPm[i].PwdSwitch = SWITCH_OFF;
#endif
			_userPm[i].UserSwitch = SWITCH_OFF;
			_userPm[i].IsLive = 0;
			_userPm[i].UserSetRight = 0;
			_userPm[i].UserSetRight |= RIGHT_LOGIN;
			_userPm[i].UserPlayBack = 0;
			_userPm[i].PlayBackChannel = 0;
			_userPm[i].UserBackup = 0;
			_userPm[i].BackupChannel = 0;
			_userPm[i].UserPreview = 0;
			_userPm[i].PreviewChannel = 0;
			_userPm[i].RtspRight = 0;
			_userPm[i].RecoverPasswordFlag = 2;
		}
		IpcJParmManage::Instance().SetParameterWithoutLock(IpcSysJsonPara::TYPE_NETWORK_RTSP, &stRtspParam);
		return true;
	}
	
	bool UserParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
		RS_S32 i = 0;

		if(strlen(_userPm[0].UserName) >= sizeof(_userPm[0].UserName))
		{
			rs_strcpy_s(_userPm[0].UserName, sizeof(_userPm[0].UserName), USER_CONFIG);
			s8RetValue += -1;
		}
		if(strlen(_userPm[0].Password) >= sizeof(_userPm[0].Password))
		{
			rs_strcpy_s(_userPm[0].Password, sizeof(_userPm[0].Password), USER_CONFIG);
			s8RetValue += -1;
		}
		if(strlen(_userPm[0].PwdConfirm) >= sizeof(_userPm[0].PwdConfirm))
		{
			rs_strcpy_s(_userPm[0].PwdConfirm, sizeof(_userPm[0].PwdConfirm), USER_CONFIG);
			s8RetValue += -1;
		}
		if(_userPm[0].UserSetRight == 0)
		{
			_userPm[0].UserSetRight = 0xffff;
			s8RetValue += -1;
		}
		if(_userPm[0].UserPlayBack > 1)
		{
			_userPm[0].UserPlayBack = 1;
			s8RetValue += -1;
		}
		if(_userPm[0].UserBackup > 1)
		{
			_userPm[0].UserBackup = 1;
			s8RetValue += -1;
		}
		if(_userPm[0].UserPreview > 1)
		{
			_userPm[0].UserPreview = 1;
			s8RetValue += -1;
		}
		if(_userPm[0].UserSwitch >= SWITCH_INVALID)
		{
			_userPm[0].UserSwitch = SWITCH_ON;
			s8RetValue += -1;
		}
		if(_userPm[0].PwdSwitch >= SWITCH_INVALID)
		{
			_userPm[i].PwdSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(_userPm[0].IsLive > 1)
		{
			_userPm[0].IsLive = 0;
			s8RetValue += -1;
		}
		if(_userPm[0].FirstLoginFlag >= SWITCH_INVALID)
		{
			_userPm[0].FirstLoginFlag = SWITCH_OFF;
		}
		if(_userPm[0].RecoverPasswordFlag > 2)
		{
			_userPm[0].RecoverPasswordFlag = _userPm[0].FirstLoginFlag == 1 ? 0 : 1;
		}

		for(i = 1;i < MAX_USER_NUM;i++)
		{
			if(strlen(_userPm[i].UserName) >= sizeof(_userPm[i].UserName))
			{
				rs_sprintf_s(_userPm[i].UserName, sizeof(_userPm[i].UserName), "user%d", i);
				s8RetValue += -1;
			}
			if(strlen(_userPm[i].Password) >= sizeof(_userPm[i].Password))
			{
				rs_memset_s(_userPm[i].Password, sizeof(_userPm[i].Password), 0, sizeof(_userPm[i].Password));
				s8RetValue += -1;
			}
			if(strlen(_userPm[i].PwdConfirm) >= sizeof(_userPm[i].PwdConfirm))
			{
				rs_memset_s(_userPm[i].PwdConfirm, sizeof(_userPm[i].PwdConfirm), 0, sizeof(_userPm[i].PwdConfirm));
				s8RetValue += -1;
			}
			if(_userPm[i].UserSetRight >= RIGHT_MAX)
			{
				_userPm[i].UserSetRight = 0;
				s8RetValue += -1;
			}
			if(_userPm[i].UserPlayBack > 1)
			{
				_userPm[i].UserPlayBack = 0;
				s8RetValue += -1;
			}
			if(_userPm[i].UserBackup > 1)
			{
				_userPm[i].UserBackup = 0;
				s8RetValue += -1;
			}
			if(_userPm[i].UserPreview > 1)
			{
				_userPm[i].UserPreview = 0;
				s8RetValue += -1;
			}
			if(_userPm[i].UserSwitch >= SWITCH_INVALID)
			{
				_userPm[i].UserSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(_userPm[i].PwdSwitch >= SWITCH_INVALID)
			{
				_userPm[i].PwdSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(_userPm[i].IsLive > 1)
			{
				_userPm[i].IsLive = 0;
				s8RetValue += -1;
			}
		}
	
		return s8RetValue < 0 ? false:true;
	}

	 
	void UserParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_userPm), _userPm, sizeof(_userPm));
	}
	
	void UserParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(_userPm, sizeof(_userPm), param, sizeof(_userPm));
	}

	void* UserParam_Data::GetParamStructPtr()
	{
		return (void*)&_userPm;
	}

	#ifdef _SUPPORT_CUSTOM_CONFIG_
	bool UserParam_Data::SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn)
	{
		if(CustomConfig::Instance()->chkCustomparamMap(UserParam_t_UserName_E))
			rs_memcpy_s(_userPm[0].UserName, sizeof(_userPm[0].UserName), pstCustomDefparam->UserParam_t_UserName, sizeof(pstCustomDefparam->UserParam_t_UserName));
		if(CustomConfig::Instance()->chkCustomparamMap(UserParam_t_Password_E))
		{
			rs_memcpy_s(_userPm[0].Password, sizeof(_userPm[0].Password), pstCustomDefparam->UserParam_t_Password, sizeof(pstCustomDefparam->UserParam_t_Password));
			rs_memcpy_s(_userPm[0].PwdConfirm, sizeof(_userPm[0].PwdConfirm), pstCustomDefparam->UserParam_t_Password, sizeof(pstCustomDefparam->UserParam_t_Password));
		}
			
		
		_userPm[0].FirstLoginFlag = pstCustomDefparam->UserParam_t_FirstLogin;
		_userPm[0].RecoverPasswordFlag = _userPm[0].FirstLoginFlag == 1 ? 0 : 1;
		return true;
	}
	bool UserParam_Data::ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam)
	{
		RS_S8 s8RetValue = 0;
		if(strlen(_userPm[0].UserName) >= sizeof(_userPm[0].UserName))
		{
			rs_strcpy_s(_userPm[0].UserName, sizeof(_userPm[0].UserName), pstCustomDefparam->UserParam_t_UserName);
			s8RetValue += -1;
		}
		if(strlen(_userPm[0].Password) >= sizeof(_userPm[0].Password))
		{
			rs_strcpy_s(_userPm[0].Password, sizeof(_userPm[0].Password), pstCustomDefparam->UserParam_t_Password);
			s8RetValue += -1;
		}
		if(strlen(_userPm[0].PwdConfirm) >= sizeof(_userPm[0].PwdConfirm))
		{
			rs_strcpy_s(_userPm[0].PwdConfirm, sizeof(_userPm[0].PwdConfirm), pstCustomDefparam->UserParam_t_Password);
			s8RetValue += -1;
		}
		if(_userPm[0].FirstLoginFlag > 1)
		{
			_userPm[0].FirstLoginFlag = 0;
			s8RetValue += -1;
		}
		if(_userPm[0].RecoverPasswordFlag > 1)
		{
			_userPm[0].RecoverPasswordFlag = 1;
			s8RetValue += -1;
		}
		return s8RetValue < 0 ? false:true;
	}
	#endif
	
	bool UserParam_Data::GetParamDataIsArray() {	return true;}	
		
	void *UserParam_Data::NewParamStructPtr()
	{
		unsigned int tsz = 0;
	
		UserParam_t *pm = new UserParam_t[MAX_USER_NUM];
		tsz = sizeof(UserParam_t)*MAX_USER_NUM;
		rs_memcpy_s(pm, tsz, _userPm, tsz);
	
		return (void *)pm;
	}
/*********************UserParam_Data end****************************/

/*********************AutoFocusInfo_Data start**************************/	
#ifdef _SUPPORT_URMETFOCUS_
	AutoFocusInfo_Data::AutoFocusInfo_Data():JsonparamBase(TYPE_AUTOFOCUS_INFO)
	{
		rs_memset_s(_autofocusaram, sizeof(_autofocusaram), 0, sizeof(_autofocusaram));
	}
	
	bool AutoFocusInfo_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("channel", tMainVal, _autofocusaram[itmpChn].channel);
					Getdata4json_int("structsize", tMainVal, _autofocusaram[itmpChn].structsize);
					Getdata4json_int("AFMode", tMainVal, _autofocusaram[itmpChn].AFMode);	
					Getdata4json_int("PowerMode", tMainVal, _autofocusaram[itmpChn].PowerMode);
					Getdata4json_int("TDNAFSwitch", tMainVal, _autofocusaram[itmpChn].TDNAFSwitch);
					Getdata4json_int("LensInitSwitch", tMainVal, _autofocusaram[itmpChn].LensInitSwitch);
					Getdata4json_int("ZoomPos", tMainVal, _autofocusaram[itmpChn].ZoomPos);
					Getdata4json_int("FocusPos", tMainVal, _autofocusaram[itmpChn].FocusPos);
					Getdata4json_int("ZoomStep", tMainVal, _autofocusaram[itmpChn].ZoomStep);
					Getdata4json_int("FocusStep", tMainVal, _autofocusaram[itmpChn].FocusStep);
					Getdata4json_int("ZoomFocusShift", tMainVal, _autofocusaram[itmpChn].ZoomFocusShift);
					Getdata4json_int("UrmetZoomPos", tMainVal, _autofocusaram[itmpChn].UrmetZoomPos);
					Getdata4json_int("bResetFlag", tMainVal, _autofocusaram[itmpChn].bResetFlag);
					Getdata4json_int("UrmetWIDEModeFlag", tMainVal, _autofocusaram[itmpChn].UrmetWIDEModeFlag);
					Getdata4json_int("CalibShiftPostion", tMainVal, _autofocusaram[itmpChn].CalibShiftPostion);
					Getdata4json_int("NewZoomFocusShift", tMainVal, _autofocusaram[itmpChn].NewZoomFocusShift);
					Getdata4json_int("UrmetSaveFlag", tMainVal, _autofocusaram[itmpChn].UrmetSaveFlag);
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
	
	bool AutoFocusInfo_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		int itmpChn =0;
		for(; itmpChn < MAX_CHN_NUM; itmpChn++)
		{
			hl::json::Value tobjVal(hl::json::kObjectType);
			tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("channel", _autofocusaram[itmpChn].channel, jsonDoc.GetAllocator());
			tobjVal.AddMember("structsize", _autofocusaram[itmpChn].structsize, jsonDoc.GetAllocator());
			tobjVal.AddMember("AFMode", _autofocusaram[itmpChn].AFMode, jsonDoc.GetAllocator());
			tobjVal.AddMember("PowerMode", _autofocusaram[itmpChn].PowerMode, jsonDoc.GetAllocator());
			tobjVal.AddMember("TDNAFSwitch", _autofocusaram[itmpChn].TDNAFSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("LensInitSwitch", _autofocusaram[itmpChn].LensInitSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("ZoomPos", _autofocusaram[itmpChn].ZoomPos, jsonDoc.GetAllocator());
			tobjVal.AddMember("FocusPos", _autofocusaram[itmpChn].FocusPos, jsonDoc.GetAllocator());
			tobjVal.AddMember("ZoomStep", _autofocusaram[itmpChn].ZoomStep, jsonDoc.GetAllocator());
			tobjVal.AddMember("FocusStep", _autofocusaram[itmpChn].FocusStep, jsonDoc.GetAllocator());
			tobjVal.AddMember("ZoomFocusShift", _autofocusaram[itmpChn].ZoomFocusShift, jsonDoc.GetAllocator());
			tobjVal.AddMember("UrmetZoomPos", _autofocusaram[itmpChn].UrmetZoomPos, jsonDoc.GetAllocator());
			tobjVal.AddMember("bResetFlag", _autofocusaram[itmpChn].bResetFlag, jsonDoc.GetAllocator());
			tobjVal.AddMember("UrmetWIDEModeFlag", _autofocusaram[itmpChn].UrmetWIDEModeFlag, jsonDoc.GetAllocator());
			tobjVal.AddMember("UrmetSaveFlag", _autofocusaram[itmpChn].UrmetSaveFlag, jsonDoc.GetAllocator());
			tobjVal.AddMember("CalibShiftPostion", _autofocusaram[itmpChn].CalibShiftPostion, jsonDoc.GetAllocator());
			tobjVal.AddMember("NewZoomFocusShift", _autofocusaram[itmpChn].NewZoomFocusShift, jsonDoc.GetAllocator());
		}
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		return true;
	}
	
	bool AutoFocusInfo_Data::SetDefaultParam()
	{
		return true;
	}

	bool AutoFocusInfo_Data::SetDefaultParam(unsigned char chn)
	{
		return true;
	}

    bool AutoFocusInfo_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;
        ReadOnlyparam_t stReadOnlyparam = {0};
        IpcJParmManage::Instance().readonly_param()->ReadBackupParam(&stReadOnlyparam);

        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
            if (_autofocusaram[s32Chn].AFMode >= FOCUS_AF_MODE_MAX)
            {
                _autofocusaram[s32Chn].AFMode = FOCUS_AF_MODE_AUTO;
                s8RetValue += -1;
            }
            if (_autofocusaram[s32Chn].LensInitSwitch >= SWITCH_INVALID)
            {
                _autofocusaram[s32Chn].LensInitSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_autofocusaram[s32Chn].PowerMode >= FOCUS_POWER_MODE_MAX)
            {
                _autofocusaram[s32Chn].PowerMode = FOCUS_POWER_MODE_POSI;
                s8RetValue += -1;
            }
            if (_autofocusaram[s32Chn].TDNAFSwitch >= SWITCH_INVALID)
            {
                _autofocusaram[s32Chn].TDNAFSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_autofocusaram[s32Chn].NewZoomFocusShift == 0)
            {
#if (MAX_CHN_NUM > 1)
                if (stReadOnlyparam.ChnsCalibValue[s32Chn].NewZoomFocusShift != 0)
                {
                    _autofocusaram[s32Chn].NewZoomFocusShift = stReadOnlyparam.ChnsCalibValue[s32Chn].NewZoomFocusShift;
                    _autofocusaram[s32Chn].CalibShiftPostion = stReadOnlyparam.ChnsCalibValue[s32Chn].CalibShiftPostion;
                    CDEBUG(DBG_COLOR_YELLOW, "s32Chn = %d, NewZoomFocusShift = %d, CalibShiftPostion = %d",
                           s32Chn, _autofocusaram[s32Chn].NewZoomFocusShift, _autofocusaram[s32Chn].CalibShiftPostion);
                    s8RetValue += -1;
                }
#else
                if (stReadOnlyparam.CalibValue.NewZoomFocusShift != 0)
                {
                    _autofocusaram[s32Chn].NewZoomFocusShift = stReadOnlyparam.CalibValue.NewZoomFocusShift;
                    _autofocusaram[s32Chn].CalibShiftPostion = stReadOnlyparam.CalibValue.CalibShiftPostion;
                    CDEBUG(DBG_COLOR_YELLOW, "s32Chn = %d, NewZoomFocusShift = %d, CalibShiftPostion = %d",
                           s32Chn, _autofocusaram[s32Chn].NewZoomFocusShift, _autofocusaram[s32Chn].CalibShiftPostion);
                    s8RetValue += -1;
                }
#endif
            }
            if (_autofocusaram[s32Chn].NewZoomFocusShift == 0xFFFF)
            {
                _autofocusaram[s32Chn].NewZoomFocusShift = 0;
                s8RetValue += -1;
            }
            if (_autofocusaram[s32Chn].ZoomFocusShift == 0xFFFF)
            {
                _autofocusaram[s32Chn].ZoomFocusShift = 0;
                s8RetValue += -1;
            }
        }

        return s8RetValue < 0 ? false : true;
    }

    void AutoFocusInfo_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_autofocusaram), _autofocusaram, sizeof(_autofocusaram));
	}
	
	void AutoFocusInfo_Data::SetParamStructData(void *param, unsigned char bit)
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
			for(int i = 0; i < MAX_CHN_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_autofocusaram[i], sizeof(_autofocusaram[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_autofocusaram, sizeof(_autofocusaram), param, sizeof(_autofocusaram));
		}
	}
	
	void *AutoFocusInfo_Data::GetParamStructPtr()
	{
		return (void *)_autofocusaram;
	}
	
	bool AutoFocusInfo_Data::GetParamDataIsArray() {	return true;}	
		
	void *AutoFocusInfo_Data::NewParamStructPtr()
	{
		unsigned int tsz = 0;
	
		_AUTO_FOCUS_INFO_T_ *pm = new _AUTO_FOCUS_INFO_T_[MAX_CHN_NUM];
		tsz = sizeof(_AUTO_FOCUS_INFO_T_)*MAX_CHN_NUM;
		rs_memcpy_s(pm, tsz, _autofocusaram, tsz);
	
		return (void *)pm;
	}
#else
	AutoFocusInfo_Data::AutoFocusInfo_Data():JsonparamBase(TYPE_AUTOFOCUS_INFO)
	{
		rs_memset_s(_autofocusaram, sizeof(_autofocusaram), 0, sizeof(_autofocusaram));
	}
	
	bool AutoFocusInfo_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("channel", tMainVal, _autofocusaram[itmpChn].channel);
					Getdata4json_int("structsize", tMainVal, _autofocusaram[itmpChn].structsize);
					Getdata4json_int("AFMode", tMainVal, _autofocusaram[itmpChn].AFMode);	
					Getdata4json_int("PowerMode", tMainVal, _autofocusaram[itmpChn].PowerMode);
					Getdata4json_int("TDNAFSwitch", tMainVal, _autofocusaram[itmpChn].TDNAFSwitch);
					Getdata4json_int("LensInitSwitch", tMainVal, _autofocusaram[itmpChn].LensInitSwitch);
					Getdata4json_int("ZoomPos", tMainVal, _autofocusaram[itmpChn].ZoomPos);
					Getdata4json_int("FocusPos", tMainVal, _autofocusaram[itmpChn].FocusPos);
					Getdata4json_int("ZoomStep", tMainVal, _autofocusaram[itmpChn].ZoomStep);
					Getdata4json_int("FocusStep", tMainVal, _autofocusaram[itmpChn].FocusStep);
					Getdata4json_int("ZoomFocusShift", tMainVal, _autofocusaram[itmpChn].ZoomFocusShift);
					Getdata4json_int("bResetFlag", tMainVal, _autofocusaram[itmpChn].bResetFlag);
					Getdata4json_int("PosiModeSaveFlag", tMainVal, _autofocusaram[itmpChn].PosiModeSaveFlag);
					Getdata4json_int("PosiModeZoomPos", tMainVal, _autofocusaram[itmpChn].PosiModeZoomPos);
					Getdata4json_int("CalibShiftPostion", tMainVal, _autofocusaram[itmpChn].CalibShiftPostion);
					Getdata4json_int("NewZoomFocusShift", tMainVal, _autofocusaram[itmpChn].NewZoomFocusShift);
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
	
	bool AutoFocusInfo_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		int itmpChn =0;
		for(; itmpChn < MAX_CHN_NUM; itmpChn++)
		{
			hl::json::Value tobjVal(hl::json::kObjectType);
			tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("channel", _autofocusaram[itmpChn].channel, jsonDoc.GetAllocator());
			tobjVal.AddMember("structsize", _autofocusaram[itmpChn].structsize, jsonDoc.GetAllocator());
			tobjVal.AddMember("AFMode", _autofocusaram[itmpChn].AFMode, jsonDoc.GetAllocator());
			tobjVal.AddMember("PowerMode", _autofocusaram[itmpChn].PowerMode, jsonDoc.GetAllocator());
			tobjVal.AddMember("TDNAFSwitch", _autofocusaram[itmpChn].TDNAFSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("LensInitSwitch", _autofocusaram[itmpChn].LensInitSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("ZoomPos", _autofocusaram[itmpChn].ZoomPos, jsonDoc.GetAllocator());
			tobjVal.AddMember("FocusPos", _autofocusaram[itmpChn].FocusPos, jsonDoc.GetAllocator());
			tobjVal.AddMember("ZoomStep", _autofocusaram[itmpChn].ZoomStep, jsonDoc.GetAllocator());
			tobjVal.AddMember("FocusStep", _autofocusaram[itmpChn].FocusStep, jsonDoc.GetAllocator());
			tobjVal.AddMember("ZoomFocusShift", _autofocusaram[itmpChn].ZoomFocusShift, jsonDoc.GetAllocator());
			tobjVal.AddMember("bResetFlag", _autofocusaram[itmpChn].bResetFlag, jsonDoc.GetAllocator());
			tobjVal.AddMember("PosiModeSaveFlag", _autofocusaram[itmpChn].PosiModeSaveFlag, jsonDoc.GetAllocator());
			tobjVal.AddMember("PosiModeZoomPos", _autofocusaram[itmpChn].PosiModeZoomPos, jsonDoc.GetAllocator());
			tobjVal.AddMember("CalibShiftPostion", _autofocusaram[itmpChn].CalibShiftPostion, jsonDoc.GetAllocator());
			tobjVal.AddMember("NewZoomFocusShift", _autofocusaram[itmpChn].NewZoomFocusShift, jsonDoc.GetAllocator());
			
			jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		}
		
		return true;
	}
	
	bool AutoFocusInfo_Data::SetDefaultParam()
	{
		for(int i=0; i<MAX_CHN_NUM; i++)
		{
			_autofocusaram[i].AFMode 			= 0;
			_autofocusaram[i].LensInitSwitch 	= 0;
			_autofocusaram[i].PowerMode 		= 0;
			_autofocusaram[i].TDNAFSwitch 		= 0;	
		}
		
		return true;
	}
	bool AutoFocusInfo_Data::SetDefaultParam(unsigned char chn)
	{
		for(int i=0; i<MAX_CHN_NUM; i++)
		{
			if(i != chn)
			{
				continue;
			}
			_autofocusaram[i].AFMode 			= 0;
			_autofocusaram[i].LensInitSwitch 	= 0;
			_autofocusaram[i].PowerMode 		= 0;
			_autofocusaram[i].TDNAFSwitch 		= 0;	
		}
		
		return true;
	}

    bool AutoFocusInfo_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;
        ReadOnlyparam_t stReadOnlyparam = {0};
        IpcJParmManage::Instance().readonly_param()->ReadBackupParam(&stReadOnlyparam);

        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
            if (_autofocusaram[s32Chn].AFMode >= FOCUS_AF_MODE_MAX)
            {
                _autofocusaram[s32Chn].AFMode = FOCUS_AF_MODE_AUTO;
                s8RetValue += -1;
            }
            if (_autofocusaram[s32Chn].LensInitSwitch >= SWITCH_INVALID)
            {
                _autofocusaram[s32Chn].LensInitSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_autofocusaram[s32Chn].PowerMode >= FOCUS_POWER_MODE_MAX)
            {
                _autofocusaram[s32Chn].PowerMode = FOCUS_POWER_MODE_POSI;
                s8RetValue += -1;
            }
            if (_autofocusaram[s32Chn].TDNAFSwitch >= SWITCH_INVALID)
            {
                _autofocusaram[s32Chn].TDNAFSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (_autofocusaram[s32Chn].NewZoomFocusShift == 0)
            {
#if (MAX_CHN_NUM > 1)
                if (stReadOnlyparam.ChnsCalibValue[s32Chn].NewZoomFocusShift != 0)
                {
                    _autofocusaram[s32Chn].NewZoomFocusShift = stReadOnlyparam.ChnsCalibValue[s32Chn].NewZoomFocusShift;
                    _autofocusaram[s32Chn].CalibShiftPostion = stReadOnlyparam.ChnsCalibValue[s32Chn].CalibShiftPostion;
                    CDEBUG(DBG_COLOR_YELLOW, "s32Chn = %d, NewZoomFocusShift = %d, CalibShiftPostion = %d",
                           s32Chn, _autofocusaram[s32Chn].NewZoomFocusShift, _autofocusaram[s32Chn].CalibShiftPostion);
                    s8RetValue += -1;
                }
#else
                if (stReadOnlyparam.CalibValue.NewZoomFocusShift != 0)
                {
                    _autofocusaram[s32Chn].NewZoomFocusShift = stReadOnlyparam.CalibValue.NewZoomFocusShift;
                    _autofocusaram[s32Chn].CalibShiftPostion = stReadOnlyparam.CalibValue.CalibShiftPostion;
                    CDEBUG(DBG_COLOR_YELLOW, "s32Chn = %d, NewZoomFocusShift = %d, CalibShiftPostion = %d",
                           s32Chn, _autofocusaram[s32Chn].NewZoomFocusShift, _autofocusaram[s32Chn].CalibShiftPostion);
                    s8RetValue += -1;
                }
#endif
            }
            if (_autofocusaram[s32Chn].NewZoomFocusShift == 0xFFFF)
            {
                _autofocusaram[s32Chn].NewZoomFocusShift = 0;
                s8RetValue += -1;
            }
            if (_autofocusaram[s32Chn].ZoomFocusShift == 0xFFFF)
            {
                _autofocusaram[s32Chn].ZoomFocusShift = 0;
                s8RetValue += -1;
            }
        }

        return s8RetValue < 0 ? false : true;
    }

    void AutoFocusInfo_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_autofocusaram), _autofocusaram, sizeof(_autofocusaram));
	}
	
	void AutoFocusInfo_Data::SetParamStructData(void *param, unsigned char bit)
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
			for(int i = 0; i < MAX_CHN_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_autofocusaram[i], sizeof(_autofocusaram[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_autofocusaram, sizeof(_autofocusaram), param, sizeof(_autofocusaram));
		}
	}

	void *AutoFocusInfo_Data::GetParamStructPtr()
	{
		return (void *)_autofocusaram;
	}

	bool AutoFocusInfo_Data::GetParamDataIsArray() {	return true;}	
		
	void *AutoFocusInfo_Data::NewParamStructPtr()
	{
		unsigned int tsz = 0;
	
		_AUTO_FOCUS_INFO_T_ *pm = new _AUTO_FOCUS_INFO_T_[MAX_CHN_NUM];
		tsz = sizeof(_AUTO_FOCUS_INFO_T_)*MAX_CHN_NUM;
		rs_memcpy_s(pm, tsz, _autofocusaram, tsz);
	
		return (void *)pm;
	}
#endif
/*********************AutoFocusInfo_Data end****************************/

/*********************LogcollectParam_Data start****************************/
LogcollectParam_Data::LogcollectParam_Data():JsonparamBase(TYPE_LOG_COLLECT)
	{
		rs_memset_s(&_logcollectPm, sizeof(_logcollectPm), 0, sizeof(_logcollectPm));
	}
	
	bool LogcollectParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("logcollectenable", tMainVal, _logcollectPm.logcollectenable);
					Getdata4json_int("logcollectmode", tMainVal, _logcollectPm.logcollectmode);
					Getdata4json_charstring("username", tMainVal, _logcollectPm.username, sizeof(_logcollectPm.username));
					Getdata4json_charstring("password", tMainVal, _logcollectPm.password, sizeof(_logcollectPm.password));
					Getdata4json_charstring("server_address", tMainVal, _logcollectPm.server_address, sizeof(_logcollectPm.server_address));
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
	}
	bool LogcollectParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
    {
        jsonVal.SetArray();
        hl::json::Value tobjVal(hl::json::kObjectType);

        tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
        tobjVal.AddMember("logcollectenable", _logcollectPm.logcollectenable, jsonDoc.GetAllocator());	
        tobjVal.AddMember("logcollectmode", _logcollectPm.logcollectmode, jsonDoc.GetAllocator());  
        Add2stringMember("username", tobjVal, jsonDoc, _logcollectPm.username);
        Add2stringMember("password", tobjVal, jsonDoc, _logcollectPm.password);
        Add2stringMember("server_address", tobjVal, jsonDoc, _logcollectPm.server_address);
        jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        return true;
    }
	bool LogcollectParam_Data::SetDefaultParam()
    {
        rs_memset_s(&_logcollectPm, sizeof(_logcollectPm), 0, sizeof(_logcollectPm));
		_logcollectPm.logcollectmode = 1;
		#if defined(__PLATFORM_NT9856X__)
		_logcollectPm.logcollectenable = 0;
		#endif
        return true;
    }
	bool LogcollectParam_Data::ValidateParam()
	{
		return true;
	}
	 void LogcollectParam_Data::GetParamStructData(void *param)
    {
		rs_memcpy_s(param, sizeof(_logcollectPm), &_logcollectPm, sizeof(_logcollectPm));
    }
    void LogcollectParam_Data::SetParamStructData(void *param, unsigned char bit)
    {
		rs_memcpy_s(&_logcollectPm, sizeof(_logcollectPm), param, sizeof(_logcollectPm));
    }
    void* LogcollectParam_Data::GetParamStructPtr()
    {
        return (void*)&_logcollectPm;
    }
/*********************LogcollectParam_Data end****************************/

/*********************ThermalCameraParam_Data end****************************/
	ThermalCameraParam_Data::ThermalCameraParam_Data():JsonparamBase(TYPE_SYSTEM_TEMR_CAMERA)
	{
		rs_memset_s(&_ThermalCameraPm, sizeof(_ThermalCameraPm), 0, sizeof(_ThermalCameraPm));
	}
	bool ThermalCameraParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("R2dNoiseReduction", tMainVal, _ThermalCameraPm.R2dNoiseReduction);
					Getdata4json_int("R3dNoiseReduction", tMainVal, _ThermalCameraPm.R3dNoiseReduction);
					Getdata4json_int("DetailEnhancement", tMainVal, _ThermalCameraPm.DetailEnhancement);
					Getdata4json_int("EnhanceRegional", tMainVal, _ThermalCameraPm.EnhanceRegional);
					Getdata4json_int("Fusiontype", tMainVal, _ThermalCameraPm.Fusiontype);
					Getdata4json_int("ImageFusionRatio", tMainVal, _ThermalCameraPm.ImageFusionRatio);
					Getdata4json_int("EdgeFusionRatio", tMainVal, _ThermalCameraPm.EdgeFusionRatio);
					Getdata4json_int("HorizontalTrim", tMainVal, _ThermalCameraPm.HorizontalTrim);
					Getdata4json_int("VerticalTrim", tMainVal, _ThermalCameraPm.VerticalTrim);
					Getdata4json_int("FusionDistance", tMainVal, _ThermalCameraPm.FusionDistance);
					Getdata4json_Rect("CustomEnhanceRect", jsonDoc, tMainVal, &_ThermalCameraPm.CustomEnhanceRect);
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
	}
	bool ThermalCameraParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
        jsonVal.SetArray();
        hl::json::Value tobjVal(hl::json::kObjectType);

        tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
        tobjVal.AddMember("R2dNoiseReduction", _ThermalCameraPm.R2dNoiseReduction, jsonDoc.GetAllocator());	
        tobjVal.AddMember("R3dNoiseReduction", _ThermalCameraPm.R3dNoiseReduction, jsonDoc.GetAllocator());  
		tobjVal.AddMember("DetailEnhancement", _ThermalCameraPm.DetailEnhancement, jsonDoc.GetAllocator());	
        tobjVal.AddMember("EnhanceRegional", _ThermalCameraPm.EnhanceRegional, jsonDoc.GetAllocator());  
		tobjVal.AddMember("Fusiontype", _ThermalCameraPm.Fusiontype, jsonDoc.GetAllocator());	
        tobjVal.AddMember("ImageFusionRatio", _ThermalCameraPm.ImageFusionRatio, jsonDoc.GetAllocator());  
		tobjVal.AddMember("EdgeFusionRatio", _ThermalCameraPm.EdgeFusionRatio, jsonDoc.GetAllocator());	
        tobjVal.AddMember("HorizontalTrim", _ThermalCameraPm.HorizontalTrim, jsonDoc.GetAllocator());  
		tobjVal.AddMember("VerticalTrim", _ThermalCameraPm.VerticalTrim, jsonDoc.GetAllocator());  
		tobjVal.AddMember("FusionDistance", _ThermalCameraPm.FusionDistance, jsonDoc.GetAllocator());  
		Add2rectMember("CustomEnhanceRect", jsonDoc, tobjVal, &_ThermalCameraPm.CustomEnhanceRect);

        jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        return true;
    }
	bool ThermalCameraParam_Data::SetDefaultParam()
	{
		rs_memset_s(&_ThermalCameraPm, sizeof(ThermalCameraParam_t), 0, sizeof(ThermalCameraParam_t));
		_ThermalCameraPm.R2dNoiseReduction = 50;
		_ThermalCameraPm.R3dNoiseReduction = 30;
		_ThermalCameraPm.DetailEnhancement = 25;
		_ThermalCameraPm.EnhanceRegional = 8;
		_ThermalCameraPm.Fusiontype = 0;
		_ThermalCameraPm.ImageFusionRatio = 50;
		_ThermalCameraPm.EdgeFusionRatio = 50;
		_ThermalCameraPm.HorizontalTrim = 0;
		_ThermalCameraPm.VerticalTrim = 0;
		_ThermalCameraPm.FusionDistance = 200;
		return true;
	}
	bool ThermalCameraParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
	#ifdef _SUPPORT_THERMAL_
		if(_ThermalCameraPm.R2dNoiseReduction < 0 || _ThermalCameraPm.R2dNoiseReduction > 100 )
		{
			_ThermalCameraPm.R2dNoiseReduction = 50;
			s8RetValue += -1;
		}
		if(_ThermalCameraPm.R3dNoiseReduction < 0 || _ThermalCameraPm.R3dNoiseReduction > 100 )
		{
			_ThermalCameraPm.R3dNoiseReduction = 30;
			s8RetValue += -1;
		}
		if(_ThermalCameraPm.DetailEnhancement < 0 || _ThermalCameraPm.DetailEnhancement > 100 )
		{
			_ThermalCameraPm.DetailEnhancement = 25;
			s8RetValue += -1;
		}
		if(_ThermalCameraPm.EnhanceRegional < 0 || _ThermalCameraPm.EnhanceRegional > 8 )
		{
			_ThermalCameraPm.EnhanceRegional = 8;
			s8RetValue += -1;
		}
		if(_ThermalCameraPm.Fusiontype < 0 || _ThermalCameraPm.Fusiontype > 1 )
		{
			_ThermalCameraPm.Fusiontype = 0;
			s8RetValue += -1;
		}
		if(_ThermalCameraPm.ImageFusionRatio < 1 || _ThermalCameraPm.ImageFusionRatio > 100 )
		{
			_ThermalCameraPm.ImageFusionRatio = 50;
			s8RetValue += -1;
		}
		if(_ThermalCameraPm.EdgeFusionRatio < 1 || _ThermalCameraPm.EdgeFusionRatio > 100 )
		{
			_ThermalCameraPm.EdgeFusionRatio = 50;
			s8RetValue += -1;
		}
		if(_ThermalCameraPm.HorizontalTrim < -100 || _ThermalCameraPm.HorizontalTrim > 100 )
		{
			_ThermalCameraPm.HorizontalTrim = 0;
			s8RetValue += -1;
		}
		if(_ThermalCameraPm.VerticalTrim < -100 || _ThermalCameraPm.VerticalTrim > 100 )
		{
			_ThermalCameraPm.VerticalTrim = 0;
			s8RetValue += -1;
		}
		if(_ThermalCameraPm.FusionDistance < 100 || _ThermalCameraPm.FusionDistance > 20000 )
		{
			_ThermalCameraPm.FusionDistance = 200;
			s8RetValue += -1;
		}
#endif

		return (s8RetValue < 0) ? false : true;
	}
	void ThermalCameraParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_ThermalCameraPm), &_ThermalCameraPm, sizeof(_ThermalCameraPm));
    }
	void ThermalCameraParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_ThermalCameraPm, sizeof(_ThermalCameraPm), param, sizeof(_ThermalCameraPm));
	}
	void *ThermalCameraParam_Data::GetParamStructPtr()
	{
		return (void *)&_ThermalCameraPm;
	}

	bool ThermalCameraParam_Data::Getdata4json_Rectarr(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal, Rect_t *prect)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsArray())
		{
			hl::json::Value arrMember(hl::json::kArrayType);
			arrMember.CopyFrom(valIt->value, jsonDoc.GetAllocator());
			int tmp_len = arrMember.Size() > 1 ? 1 : arrMember.Size(); 
			for(RS_U32 i = 0; i < tmp_len; i++)
			{	
				if (arrMember[i].HasMember("X"))
				{
					prect[i].X = arrMember[i]["X"].GetInt();
				}
				if (arrMember[i].HasMember("Y"))
				{
					prect[i].Y = arrMember[i]["Y"].GetInt();
				}
				if (arrMember[i].HasMember("Width"))
				{
					prect[i].Width = arrMember[i]["Width"].GetInt();
				}
				if (arrMember[i].HasMember("Height"))
				{
					prect[i].Height = arrMember[i]["Height"].GetInt();
				}	
			}
		}
		return true;

	}
	bool ThermalCameraParam_Data::Add2RectarrMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal, Rect_t *prect)
	{
		if(!prect)
		{
			printf("<%s>[%d] error data", __func__, __LINE__);
			return false;
		}
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value tarrVal(hl::json::kArrayType);
        hl::json::Value tobjVal(hl::json::kObjectType);
        tobjVal.AddMember("X", prect[0].X, jsonDoc.GetAllocator());
        tobjVal.AddMember("Y", prect[0].Y, jsonDoc.GetAllocator());
        tobjVal.AddMember("Width", prect[0].Width, jsonDoc.GetAllocator());
        tobjVal.AddMember("Height", prect[0].Height, jsonDoc.GetAllocator());
        tarrVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		jVal.AddMember(tNameVal, tarrVal, jsonDoc.GetAllocator());	
		
		return true;

	}
/*********************ThermalCameraParam_Data end****************************/

/*********************CONSUMERINFO_PARAM_Data start****************************/
	CONSUMERINFO_PARAM_Data::CONSUMERINFO_PARAM_Data():JsonparamBase(TYPE_CONSUMERINFO_PARAM)
	{
		rs_memset_s(&_ConsumerInfoTPm, sizeof(_ConsumerInfoTPm), 0, sizeof(_ConsumerInfoTPm));
	}
	
	bool CONSUMERINFO_PARAM_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
                    Getdata4json_int("cloud_switch", tMainVal, _ConsumerInfoTPm.cloud_switch);
                    Getdata4json_int("privacy_clause_switch", tMainVal, _ConsumerInfoTPm.privacy_clause_switch);
					Getdata4json_charstring("user_uid", tMainVal, _ConsumerInfoTPm.user_uid, sizeof(_ConsumerInfoTPm.user_uid));
					Getdata4json_charstring("user_did", tMainVal, _ConsumerInfoTPm.user_did, sizeof(_ConsumerInfoTPm.user_did));
					Getdata4json_charstring("auth_key", tMainVal, _ConsumerInfoTPm.auth_key, sizeof(_ConsumerInfoTPm.auth_key));
					Getdata4json_charstring("country_code", tMainVal, _ConsumerInfoTPm.country_code, sizeof(_ConsumerInfoTPm.country_code));
					Getdata4json_charstring("server_port", tMainVal, _ConsumerInfoTPm.server_port, sizeof(_ConsumerInfoTPm.server_port));
					Getdata4json_charstring("key_iv", tMainVal, _ConsumerInfoTPm.key_iv, sizeof(_ConsumerInfoTPm.key_iv));
					Getdata4json_twoDimensionalArr("server_ip_addr", jsonDoc, tMainVal, _ConsumerInfoTPm.server_ip_addr, \
									sizeof(_ConsumerInfoTPm.server_ip_addr)/sizeof(_ConsumerInfoTPm.server_ip_addr[0]), sizeof(_ConsumerInfoTPm.server_ip_addr[0]));
					Getdata4json_arr("server_ip_port", jsonDoc, tMainVal, _ConsumerInfoTPm.server_ip_port, sizeof(_ConsumerInfoTPm.server_ip_port)/sizeof(_ConsumerInfoTPm.server_ip_port[0]));
                    Getdata4json_charstring("country_code_list", tMainVal, _ConsumerInfoTPm.country_code_list, sizeof(_ConsumerInfoTPm.country_code_list));
                    Getdata4json_charstring("area_code", tMainVal, _ConsumerInfoTPm.area_code, sizeof(_ConsumerInfoTPm.area_code));
                    Getdata4json_charstring("user_email", tMainVal, _ConsumerInfoTPm.user_email, sizeof(_ConsumerInfoTPm.user_email));
					Getdata4json_arr("pushed_images_count", jsonDoc, tMainVal, _ConsumerInfoTPm.pushed_images_count, \
						sizeof(_ConsumerInfoTPm.pushed_images_count)/sizeof(_ConsumerInfoTPm.pushed_images_count[0]));
					Getdata4json_arr("sent_images_count", jsonDoc, tMainVal, _ConsumerInfoTPm.sent_images_count, \
						sizeof(_ConsumerInfoTPm.sent_images_count)/sizeof(_ConsumerInfoTPm.sent_images_count[0]));
					Getdata4json_arr("sent_msg_count", jsonDoc, tMainVal, _ConsumerInfoTPm.sent_msg_count, \
						sizeof(_ConsumerInfoTPm.sent_msg_count)/sizeof(_ConsumerInfoTPm.sent_msg_count[0]));
					Getdata4json_arr("pushed_msg_count", jsonDoc, tMainVal, _ConsumerInfoTPm.pushed_msg_count, \
						sizeof(_ConsumerInfoTPm.pushed_msg_count)/sizeof(_ConsumerInfoTPm.pushed_msg_count[0]));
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
	}
	bool CONSUMERINFO_PARAM_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);

		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
        tobjVal.AddMember("cloud_switch", _ConsumerInfoTPm.cloud_switch, jsonDoc.GetAllocator());
        tobjVal.AddMember("privacy_clause_switch", _ConsumerInfoTPm.privacy_clause_switch, jsonDoc.GetAllocator());
		Add2stringMember("user_uid", tobjVal, jsonDoc, _ConsumerInfoTPm.user_uid);
		Add2stringMember("user_did", tobjVal, jsonDoc, _ConsumerInfoTPm.user_did);
		Add2stringMember("auth_key", tobjVal, jsonDoc, _ConsumerInfoTPm.auth_key);
		Add2stringMember("country_code", tobjVal, jsonDoc, _ConsumerInfoTPm.country_code);
		Add2stringMember("server_port", tobjVal, jsonDoc, _ConsumerInfoTPm.server_port);
		Add2stringMember("key_iv", tobjVal, jsonDoc, _ConsumerInfoTPm.key_iv);
		Add2twoDimensionalArrMember("server_ip_addr", tobjVal, jsonDoc, _ConsumerInfoTPm.server_ip_addr, \
							sizeof(_ConsumerInfoTPm.server_ip_addr)/sizeof(_ConsumerInfoTPm.server_ip_addr[0]), sizeof(_ConsumerInfoTPm.server_ip_addr[0]));
		AddArrMember("server_ip_port", jsonDoc, tobjVal, _ConsumerInfoTPm.server_ip_port, 
						sizeof(_ConsumerInfoTPm.server_ip_port)/sizeof(_ConsumerInfoTPm.server_ip_port[0]));
        Add2stringMember("country_code_list", tobjVal, jsonDoc, _ConsumerInfoTPm.country_code_list);
        Add2stringMember("area_code", tobjVal, jsonDoc, _ConsumerInfoTPm.area_code);
        Add2stringMember("user_email", tobjVal, jsonDoc, _ConsumerInfoTPm.user_email);
		AddArrMember("pushed_images_count", jsonDoc, tobjVal, _ConsumerInfoTPm.pushed_images_count, 
						sizeof(_ConsumerInfoTPm.pushed_images_count)/sizeof(_ConsumerInfoTPm.pushed_images_count[0]));
		AddArrMember("sent_images_count", jsonDoc, tobjVal, _ConsumerInfoTPm.sent_images_count, 
						sizeof(_ConsumerInfoTPm.sent_images_count)/sizeof(_ConsumerInfoTPm.sent_images_count[0]));
		AddArrMember("sent_msg_count", jsonDoc, tobjVal, _ConsumerInfoTPm.sent_msg_count, 
						sizeof(_ConsumerInfoTPm.sent_msg_count)/sizeof(_ConsumerInfoTPm.sent_msg_count[0]));
		AddArrMember("pushed_msg_count", jsonDoc, tobjVal, _ConsumerInfoTPm.pushed_msg_count, 
						sizeof(_ConsumerInfoTPm.pushed_msg_count)/sizeof(_ConsumerInfoTPm.pushed_msg_count[0]));
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		return true;
	}
	bool CONSUMERINFO_PARAM_Data::SetDefaultParam()
	{
		RS_U16 pushedimagescount[MAX_CHN_NUM]; 
    	RS_U16 sentimagescount[MAX_CHN_NUM];   
    	RS_U16 sentmsgcount[MAX_CHN_NUM];
		RS_U16 pushmsgcount[MAX_CHN_NUM];
		for(int i = 0; i < MAX_CHN_NUM; i++)
		{
			pushedimagescount[i] = _ConsumerInfoTPm.pushed_images_count[i];
			sentimagescount[i] = _ConsumerInfoTPm.sent_images_count[i];
			sentmsgcount[i] = _ConsumerInfoTPm.sent_msg_count[i];
			pushmsgcount[i] = _ConsumerInfoTPm.pushed_msg_count[i];
		}
		rs_memset_s(&_ConsumerInfoTPm, sizeof(_ConsumerInfoTPm), 0, sizeof(_ConsumerInfoTPm));
		for(int i = 0; i < MAX_CHN_NUM; i++)
		{
			_ConsumerInfoTPm.pushed_images_count[i] = pushedimagescount[i];
			_ConsumerInfoTPm.sent_images_count[i] = sentimagescount[i];
			_ConsumerInfoTPm.sent_msg_count[i] = sentmsgcount[i];
			_ConsumerInfoTPm.pushed_msg_count[i] = pushmsgcount[i];
		}
		
		return true;
	}
	bool CONSUMERINFO_PARAM_Data::ValidateParam()
	{
		return true;
	}
	 void CONSUMERINFO_PARAM_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_ConsumerInfoTPm), &_ConsumerInfoTPm, sizeof(_ConsumerInfoTPm));
	}
	void CONSUMERINFO_PARAM_Data::SetParamStructData(void *param, unsigned char indexbit)
	{
		rs_memcpy_s(&_ConsumerInfoTPm, sizeof(_ConsumerInfoTPm), param, sizeof(_ConsumerInfoTPm));
	}
	void* CONSUMERINFO_PARAM_Data::GetParamStructPtr()
	{
		return (void*)&_ConsumerInfoTPm;
	}
/*********************CONSUMERINFO_PARAM_Data end****************************/

}

