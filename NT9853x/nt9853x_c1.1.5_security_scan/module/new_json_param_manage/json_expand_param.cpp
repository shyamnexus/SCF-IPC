#include "json_expand_param.h"
#include "json_param_manage.h"
#include "json_param_class.h"

namespace IpcSysJsonPara
{
/*********************UserInfo_Data start****************************/	
	UserInfo_Data::UserInfo_Data():JsonparamBase(TYPE_USERLOGININFO)
	{
		rs_memset_s(_jsonUserinfoPm, sizeof(_jsonUserinfoPm), 0, sizeof(_jsonUserinfoPm));
	}
	
	bool UserInfo_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					auto value_lgi = tMainVal.FindMember("UserLoginInfo");
					if(value_lgi != tMainVal.MemberEnd() && value_lgi->value.IsArray())
					{	
						for (unsigned int i = 0; i < MAX_USER_NUM; ++i)
						{
							hl::json::Value &tUserLoginInfoVal = value_lgi->value[i];
							auto value_user = tUserLoginInfoVal.FindMember(pcs8UserIndex[i]);
							if(value_user != tUserLoginInfoVal.MemberEnd() && value_user->value.IsObject())
							{
								hl::json::Value &tSubVal = value_user->value;
								Getdata4json_int("LoginNum", tSubVal, _jsonUserinfoPm[i].LoginNum);
								GetvalueData4json_LoginInfo("LoginInfo", jsonDoc, tSubVal, _jsonUserinfoPm[i].LoginInfo, \
								sizeof(_jsonUserinfoPm[i].LoginInfo)/sizeof(_jsonUserinfoPm[i].LoginInfo[0]));
							}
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
		
		return true;
	}
	
	bool UserInfo_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray(); 		//"sysUser"
		hl::json::Value tobjVal(hl::json::kObjectType); //"sysUser[]"
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());//"ch:0"
		
		hl::json::Value tarruser(hl::json::kArrayType);
		
		for(int i=0; i<MAX_USER_NUM; i++)
		{				
			hl::json::Value tobjlogin(hl::json::kObjectType);
			hl::json::Value tobjuser(hl::json::kObjectType);
			tobjlogin.AddMember("LoginNum", _jsonUserinfoPm[i].LoginNum, jsonDoc.GetAllocator());
			
			Add2LoginInfoMember("LoginInfo", jsonDoc, tobjlogin, _jsonUserinfoPm[i].LoginInfo, \
							sizeof(_jsonUserinfoPm[i].LoginInfo)/sizeof(_jsonUserinfoPm[i].LoginInfo[0]));

			tobjuser.AddMember(rapidjson::GenericStringRef<char>(pcs8UserIndex[i]), tobjlogin, jsonDoc.GetAllocator());
			tarruser.PushBack(tobjuser, jsonDoc.GetAllocator());
		}
		tobjVal.AddMember("UserLoginInfo", tarruser, jsonDoc.GetAllocator());
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	
	bool UserInfo_Data::ValidateParam()
	{
		return true;
	}
	
	bool UserInfo_Data::SetDefaultParam()
	{
		rs_memset_s(_jsonUserinfoPm, sizeof(_jsonUserinfoPm), 0, sizeof(_jsonUserinfoPm));
		for(int i=0; i<MAX_USER_NUM; i++)
		{
			_jsonUserinfoPm[i].LoginNum = 3;
		}
		return true;
	}
	
	void UserInfo_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_jsonUserinfoPm), _jsonUserinfoPm, sizeof(_jsonUserinfoPm));
	}
	
	void UserInfo_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(_jsonUserinfoPm, sizeof(_jsonUserinfoPm), param, sizeof(_jsonUserinfoPm));
	}
	
	void *UserInfo_Data::GetParamStructPtr()
	{
		return (void *)_jsonUserinfoPm;
	}

	bool UserInfo_Data::GetParamDataIsArray()	{	return true;}	
	
	void *UserInfo_Data::NewParamStructPtr()
	{
		unsigned int tsz = 0;

		UserInfo_t *pm = new UserInfo_t[MAX_USER_NUM];
		tsz = sizeof(UserInfo_t)*MAX_USER_NUM;
		rs_memcpy_s(pm, tsz, _jsonUserinfoPm, tsz);

		return (void *)pm;
	}

	bool UserInfo_Data::GetvalueData4json_LoginInfo(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					LoginInfo_t *puser, int num)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsArray())
		{
			hl::json::Value arrMember(hl::json::kArrayType);
			arrMember.CopyFrom(valIt->value, jsonDoc.GetAllocator());
			int tmp_len = arrMember.Size() > num ? num : arrMember.Size(); 
			for(RS_U32 i = 0; i < tmp_len; i++)
			{
				if (arrMember[i].HasMember("LoginIPAddr"))
				{
					std::string tmp = arrMember[i]["LoginIPAddr"].GetString();
					rs_memcpy_s(puser[i].LoginIPAddr, sizeof(puser[i].LoginIPAddr), tmp.c_str(), tmp.length());
				}
				if (arrMember[i].HasMember("Time"))
				{
					std::string tmp = arrMember[i]["Time"].GetString();
					rs_memcpy_s(puser[i].Time, sizeof(puser[i].Time), tmp.c_str(), tmp.length());
				}		
			}
		}
		return true;
	}

	bool UserInfo_Data::Add2LoginInfoMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					LoginInfo_t *puser, int num)
	{
		if(!puser)
		{
			printf("<%s>[%d] error data", __func__, __LINE__);
			return false;
		}
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value tarrVal(hl::json::kArrayType);
		for(int i=0; i<num; i++)
		{
			hl::json::Value tobjval(hl::json::kObjectType);
			Add2stringMember("LoginIPAddr", tobjval, jsonDoc, puser[i].LoginIPAddr);
			Add2stringMember("Time", tobjval, jsonDoc, puser[i].Time);	
			
			tarrVal.PushBack(tobjval, jsonDoc.GetAllocator());
		}
		jVal.AddMember(tNameVal, tarrVal, jsonDoc.GetAllocator());	
		
		return true;
	}
/*********************UserInfo_Data end****************************/	

/*********************PushMsgParam_Data end****************************/	
	PushMsgParam_Data::PushMsgParam_Data():JsonparamBase(TYPE_PUSHMSGPARAM)
	{
		rs_memset_s(_jsonPushmsgPm, sizeof(_jsonPushmsgPm), 0, sizeof(_jsonPushmsgPm));
	}
	
	bool PushMsgParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("hddPushSub", tMainVal, _jsonPushmsgPm[itmpChn].hddPushSub);
					Getdata4json_int("hddPush", tMainVal, _jsonPushmsgPm[itmpChn].hddPush);
					Getdata4json_int("motionAlarm", tMainVal, _jsonPushmsgPm[itmpChn].motionAlarm);
					Getdata4json_int("ioAlarm", tMainVal, _jsonPushmsgPm[itmpChn].ioAlarm);
					Getdata4json_int("smartAlarm", tMainVal, _jsonPushmsgPm[itmpChn].smartAlarm);
					Getdata4json_int("pirAlarm", tMainVal, _jsonPushmsgPm[itmpChn].pirAlarm);
					Getdata4json_int("pushNotification", tMainVal, _jsonPushmsgPm[itmpChn].pushNotification);
					Getdata4json_bool("pushNotificationSwitch", tMainVal, _jsonPushmsgPm[itmpChn].pushNotificationSwitch);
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
	
	bool PushMsgParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		
		int itmpChn = 0;
		for(; itmpChn < MAX_CHN_NUM; itmpChn++)
		{
			hl::json::Value tobjVal(hl::json::kObjectType);
			tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("hddPushSub", _jsonPushmsgPm[itmpChn].hddPushSub, jsonDoc.GetAllocator());
			tobjVal.AddMember("hddPush", _jsonPushmsgPm[itmpChn].hddPush, jsonDoc.GetAllocator());
			tobjVal.AddMember("motionAlarm", _jsonPushmsgPm[itmpChn].motionAlarm, jsonDoc.GetAllocator());
			tobjVal.AddMember("ioAlarm", _jsonPushmsgPm[itmpChn].ioAlarm, jsonDoc.GetAllocator());
			tobjVal.AddMember("smartAlarm", _jsonPushmsgPm[itmpChn].smartAlarm, jsonDoc.GetAllocator());	
			tobjVal.AddMember("pirAlarm", _jsonPushmsgPm[itmpChn].pirAlarm, jsonDoc.GetAllocator());
			tobjVal.AddMember("pushNotification", _jsonPushmsgPm[itmpChn].pushNotification, jsonDoc.GetAllocator());
			tobjVal.AddMember("pushNotificationSwitch", _jsonPushmsgPm[itmpChn].pushNotificationSwitch, jsonDoc.GetAllocator());
			jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		}
		

		return true;
	}
	
	bool PushMsgParam_Data::ValidateParam()
	{
		return true;
	}
	
	bool PushMsgParam_Data::SetDefaultParam()
	{
		for(int i=0; i<MAX_CHN_NUM; i++)
		{
			_jsonPushmsgPm[i].hddPushSub = 0xff;	
			_jsonPushmsgPm[i].hddPush = 1;    
			_jsonPushmsgPm[i].motionAlarm = 1;
			_jsonPushmsgPm[i].ioAlarm = 1;
			_jsonPushmsgPm[i].smartAlarm = 1;
			_jsonPushmsgPm[i].pirAlarm = 1;
			_jsonPushmsgPm[i].pushNotification = 1;
			_jsonPushmsgPm[i].pushNotificationSwitch = 1;
		}
		
		return true;
	}

	bool PushMsgParam_Data::SetDefaultParam(unsigned char chn)
	{
		for(int i=0; i<MAX_CHN_NUM; i++)
		{
			if(i != chn)
			{
				continue;
			}
			_jsonPushmsgPm[i].hddPushSub = 0xff;	
			_jsonPushmsgPm[i].hddPush = 1;    
			_jsonPushmsgPm[i].motionAlarm = 1;
			_jsonPushmsgPm[i].ioAlarm = 1;
			_jsonPushmsgPm[i].smartAlarm = 1;
			_jsonPushmsgPm[i].pirAlarm = 1;
			_jsonPushmsgPm[i].pushNotification = 1;
			_jsonPushmsgPm[i].pushNotificationSwitch = 1;
		}
		
		return true;
	}
	
	void PushMsgParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_jsonPushmsgPm), _jsonPushmsgPm, sizeof(_jsonPushmsgPm));
	}
	
	void PushMsgParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
			for(int i = 0; i < MAX_CHN_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_jsonPushmsgPm[i], sizeof(_jsonPushmsgPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_jsonPushmsgPm, sizeof(_jsonPushmsgPm), param, sizeof(_jsonPushmsgPm));
		}
	}
	
	void *PushMsgParam_Data::GetParamStructPtr()
	{
		return (void*)_jsonPushmsgPm;
	}

	bool PushMsgParam_Data::GetParamDataIsArray()	{	return true;}	
	
	void *PushMsgParam_Data::NewParamStructPtr()
	{
		unsigned int tsz = 0;

		PushMsgParam_t *pm = new PushMsgParam_t[MAX_CHN_NUM];
		tsz = sizeof(PushMsgParam_t)*MAX_CHN_NUM;
		rs_memcpy_s(pm, tsz, _jsonPushmsgPm, tsz);

		return (void *)pm;
	}
	
/*********************PushMsgParam_Data end****************************/

/*********************DomeParam_Data start****************************/
#ifdef __RS_DOME__
	DomeParam_Data::DomeParam_Data():JsonparamBase(TYPE_PTZ)
	{
		rs_memset_s(&_jsonDomePm, sizeof(_jsonDomePm), 0, sizeof(_jsonDomePm));
	}
	bool DomeParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_DomeTrack("stDomeTrackParam", jsonDoc, tMainVal, &_jsonDomePm.stDomeTrackParam);
					Getdata4json_DomeWatchMode("stDomeWatchModeParam", jsonDoc, tMainVal, &_jsonDomePm.stDomeWatchModeParam);
					Getdata4json_DomeTour("stDomeTourParam", jsonDoc, tMainVal, &_jsonDomePm.stDomeTourParam);
					Getdata4json_DomeLineScan("stDomeLineScanParam", jsonDoc, tMainVal, &_jsonDomePm.stDomeLineScanParam);
					Getdata4json_DomePatternScan("stDomePatternScanParam", jsonDoc, tMainVal, &_jsonDomePm.stDomePatternScanParam);
					Getdata4json_DomePtzPanTilt("stDomePtzPanTiltParam", jsonDoc, tMainVal, &_jsonDomePm.stDomePtzPanTiltParam);
					Getdata4json_DomePoint("stDomePointParam", jsonDoc, tMainVal, &_jsonDomePm.stDomePointParam);
					Getdata4json_DomePrivate("stDomePrivateParam", jsonDoc, tMainVal, &_jsonDomePm.stDomePrivateParam);
					Getdata4json_DomeIntelligent("stDomeIntelligentParam", jsonDoc, tMainVal, &_jsonDomePm.stDomeIntelligentParam);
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
	
	bool DomeParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{	
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		int itmpChn = 0;
		
		tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
				
		Add2DomeTrackMember("stDomeTrackParam", jsonDoc, tobjVal, &_jsonDomePm.stDomeTrackParam);
		Add2DomeWatchModeMember("stDomeWatchModeParam", jsonDoc, tobjVal, &_jsonDomePm.stDomeWatchModeParam);
		Add2DomeTourMember("stDomeTourParam", jsonDoc, tobjVal, &_jsonDomePm.stDomeTourParam);
		Add2DomeLineScanMember("stDomeLineScanParam", jsonDoc, tobjVal, &_jsonDomePm.stDomeLineScanParam);
		Add2DomePatternScanMember("stDomePatternScanParam", jsonDoc, tobjVal, &_jsonDomePm.stDomePatternScanParam);
		Add2DomePtzPanTiltMember("stDomePtzPanTiltParam", jsonDoc, tobjVal, &_jsonDomePm.stDomePtzPanTiltParam);
		Add2DomePointMember("stDomePointParam", jsonDoc, tobjVal, &_jsonDomePm.stDomePointParam);
		Add2DomePrivateMember("stDomePrivateParam", jsonDoc, tobjVal, &_jsonDomePm.stDomePrivateParam);
		Add2DomeIntelligentMember("stDomeIntelligentParam", jsonDoc, tobjVal, &_jsonDomePm.stDomeIntelligentParam);
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	bool DomeParam_Data::ValidateParam()
	{
		return true;
	}
	
	bool DomeParam_Data::SetDefaultParam()
	{
		
		DomeParam_t oldJsonDomePm;
		RS_U32 u32PointTimesNumOld = 0;
		rs_memcpy_s(&oldJsonDomePm.stDomePrivateParam, sizeof(DomePrivateParam_t), &_jsonDomePm.stDomePrivateParam, sizeof(DomePrivateParam_t));
		u32PointTimesNumOld = _jsonDomePm.stDomePointParam.u32PointTimesNum;

		
		rs_memset_s(&_jsonDomePm, sizeof(_jsonDomePm), 0, sizeof(_jsonDomePm));


		rs_memcpy_s(&_jsonDomePm.stDomePrivateParam, sizeof(DomePrivateParam_t), &oldJsonDomePm.stDomePrivateParam, sizeof(DomePrivateParam_t));
		_jsonDomePm.stDomeTrackParam.u8AutoTrackSwitch = 0; 
		_jsonDomePm.stDomeTrackParam.u8TrackPresetCusPos = 255;
		_jsonDomePm.stDomeTrackParam.u8TrackingZoomRatio = 1;
		_jsonDomePm.stDomeTrackParam.u8TrackingDuration = 60;	
		_jsonDomePm.stDomeTrackParam.u8PDTrackSwitch = 0;	
		_jsonDomePm.stDomeTrackParam.u8TrackPresetCusPos = 25;

		_jsonDomePm.stDomeWatchModeParam.u8WatchModeTime = 20;
		_jsonDomePm.stDomeWatchModeParam.u8WatchModeMode = PTZ_WATCH_DEFAULT_CRUISE;
		_jsonDomePm.stDomeWatchModeParam.u8WatchModeNum = 0;	

		_jsonDomePm.stDomeTourParam.u8TraceInterval = 20;
		_jsonDomePm.stDomePointParam.u32PointTimesNum = u32PointTimesNumOld;
		
		return true;
	}
	
	void DomeParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_jsonDomePm), &_jsonDomePm, sizeof(_jsonDomePm));
	}
	void DomeParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_jsonDomePm, sizeof(_jsonDomePm), param, sizeof(_jsonDomePm));
	}
	void *DomeParam_Data::GetParamStructPtr()
	{
		return (void *)&_jsonDomePm;
	}

	bool DomeParam_Data::Add2DomeTrackMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
			DomeTrackParam_t *pdome)
	{
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value objval(hl::json::kObjectType);
		objval.AddMember("u8AutoTrackSwitch", pdome->u8AutoTrackSwitch, jsonDoc.GetAllocator());
		objval.AddMember("u8TrackPresetCusPos", pdome->u8TrackPresetCusPos, jsonDoc.GetAllocator());
		objval.AddMember("u8TrackingZoomRatio", pdome->u8TrackingZoomRatio, jsonDoc.GetAllocator());
		objval.AddMember("u8TrackingDuration", pdome->u8TrackingDuration, jsonDoc.GetAllocator());
		objval.AddMember("u8PDTrackSwitch", pdome->u8PDTrackSwitch, jsonDoc.GetAllocator());
		jVal.AddMember(tNameVal, objval, jsonDoc.GetAllocator());

		return true;
	}
			
	bool DomeParam_Data::Getdata4json_DomeTrack(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
		DomeTrackParam_t *pdome)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsObject())
		{
			if (valIt->value.HasMember("u8AutoTrackSwitch"))
			{
				pdome->u8AutoTrackSwitch = valIt->value["u8AutoTrackSwitch"].GetInt();
			}
			if (valIt->value.HasMember("u8TrackPresetCusPos"))
			{
				pdome->u8TrackPresetCusPos = valIt->value["u8TrackPresetCusPos"].GetInt();
			}
			if (valIt->value.HasMember("u8TrackingZoomRatio"))
			{
				pdome->u8TrackingZoomRatio = valIt->value["u8TrackingZoomRatio"].GetInt();
			}
			if (valIt->value.HasMember("u8TrackingDuration"))
			{
				pdome->u8TrackingDuration = valIt->value["u8TrackingDuration"].GetInt();
			}
			if (valIt->value.HasMember("u8PDTrackSwitch"))
			{
				pdome->u8PDTrackSwitch = valIt->value["u8PDTrackSwitch"].GetInt();
			}
		}
		
		return true;
	}

	bool DomeParam_Data::Add2DomeWatchModeMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
		DomeWatchModeParam_t *pdome)
	{
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value objval(hl::json::kObjectType);
		objval.AddMember("u8WatchModeTime", pdome->u8WatchModeTime, jsonDoc.GetAllocator());
		objval.AddMember("u8WatchModeMode", pdome->u8WatchModeMode, jsonDoc.GetAllocator());
		objval.AddMember("u8WatchModeNum", pdome->u8WatchModeNum, jsonDoc.GetAllocator());
		jVal.AddMember(tNameVal, objval, jsonDoc.GetAllocator());

		return true;
	}

	bool DomeParam_Data::Getdata4json_DomeWatchMode(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
		DomeWatchModeParam_t *pdome)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsObject())
		{
			if (valIt->value.HasMember("u8WatchModeTime"))
			{
				pdome->u8WatchModeTime = valIt->value["u8WatchModeTime"].GetInt();
			}
			if (valIt->value.HasMember("u8WatchModeMode"))
			{
				pdome->u8WatchModeMode = valIt->value["u8WatchModeMode"].GetInt();
			}
			if (valIt->value.HasMember("u8WatchModeNum"))
			{
				pdome->u8WatchModeNum = valIt->value["u8WatchModeNum"].GetInt();
			}
		}
		
		return true;
	}

	bool DomeParam_Data::Add2DomeTourMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
		DomeTourParam_t *pdome)
	{
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value objval(hl::json::kObjectType);
		dataTransfer_base64("u8Trace", jsonDoc, objval, pdome->u8Trace, sizeof(pdome->u8Trace));
		dataTransfer_base64("u8TracePointInterval", jsonDoc, objval, pdome->u8TracePointInterval, sizeof(pdome->u8TracePointInterval));
		dataTransfer_base64("u8TraceSpeed", jsonDoc, objval, pdome->u8TraceSpeed, sizeof(pdome->u8TraceSpeed));
		objval.AddMember("u8TraceInterval", pdome->u8TraceInterval, jsonDoc.GetAllocator());
		objval.AddMember("u8TraceState", pdome->u8TraceState, jsonDoc.GetAllocator());
		
		jVal.AddMember(tNameVal, objval, jsonDoc.GetAllocator());

		return true;
	}

	bool DomeParam_Data::Getdata4json_DomeTour(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
		DomeTourParam_t *pdome)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsObject())
		{
			if (valIt->value.HasMember("u8Trace"))
			{
				std::string tmp_str = valIt->value["u8Trace"].GetString();
				base64_64_to_bits((char*)pdome->u8Trace, (char *)tmp_str.c_str());
			}
			if (valIt->value.HasMember("u8TracePointInterval"))
			{  
				std::string tmp_str = valIt->value["u8TracePointInterval"].GetString();
				base64_64_to_bits((char*)pdome->u8TracePointInterval, (char *)tmp_str.c_str());
			}

			if (valIt->value.HasMember("u8TraceSpeed"))
			{  
				
				std::string tmp_str = valIt->value["u8TraceSpeed"].GetString();
				base64_64_to_bits((char*)pdome->u8TraceSpeed, (char *)tmp_str.c_str());
			}
			if (valIt->value.HasMember("u8TraceInterval"))
			{
				pdome->u8TraceInterval = valIt->value["u8TraceInterval"].GetInt();
			}
			if (valIt->value.HasMember("u8TraceState"))
			{
				pdome->u8TraceState = valIt->value["u8TraceState"].GetInt();
			}
		}
		
		return true;
	}

	bool DomeParam_Data::Add2DomeLineScanMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
		DomeLineScanParam_t *pdome)
	{
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value objval(hl::json::kObjectType);
		objval.AddMember("u8lineScanArea", pdome->u8lineScanArea, jsonDoc.GetAllocator());
		objval.AddMember("u8lineScanSpeed", pdome->u8lineScanSpeed, jsonDoc.GetAllocator());
		
		jVal.AddMember(tNameVal, objval, jsonDoc.GetAllocator());

		return true;
	}

	bool DomeParam_Data::Getdata4json_DomeLineScan(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
		DomeLineScanParam_t *pdome)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsObject())
		{
			if (valIt->value.HasMember("u8lineScanArea"))
			{
				pdome->u8lineScanArea = valIt->value["u8lineScanArea"].GetInt();
			}
			if (valIt->value.HasMember("u8lineScanSpeed"))
			{
				pdome->u8lineScanSpeed = valIt->value["u8lineScanSpeed"].GetInt();
			}
		}
		
		return true;
	}

	bool DomeParam_Data::Add2DomePatternScanMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
		DomePatternScanParam_t *pdome)
	{
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value objval(hl::json::kObjectType);
		AddArrMember("u8PatternTrack", jsonDoc, objval, pdome->u8PatternTrack, \
						sizeof(pdome->u8PatternTrack)/sizeof(pdome->u8PatternTrack[0]));
		objval.AddMember("u8PatternState", pdome->u8PatternState, jsonDoc.GetAllocator());
		
		jVal.AddMember(tNameVal, objval, jsonDoc.GetAllocator());

		return true;
	}

	bool DomeParam_Data::Getdata4json_DomePatternScan(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
		DomePatternScanParam_t *pdome)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsObject())
		{
			if (valIt->value.HasMember("u8PatternTrack"))
			{
				Getdata4json_arr("u8PatternTrack", jsonDoc, valIt->value, pdome->u8PatternTrack, \
								sizeof(pdome->u8PatternTrack)/sizeof(pdome->u8PatternTrack[0]));
			}
			if (valIt->value.HasMember("u8PatternState"))
			{
				pdome->u8PatternState = valIt->value["u8PatternState"].GetInt();
			}
		}
		
		return true;
	}

	bool DomeParam_Data::Add2DomePtzPanTiltMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
		DomePtzPanTiltParam_t *pdome)
	{
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value objval(hl::json::kObjectType);
		objval.AddMember("s32IsSetPos", pdome->s32IsSetPos, jsonDoc.GetAllocator());
		objval.AddMember("s32SavePanStep", pdome->s32SavePanStep, jsonDoc.GetAllocator());
		objval.AddMember("s32SaveTiltStep", pdome->s32SaveTiltStep, jsonDoc.GetAllocator());
		
		jVal.AddMember(tNameVal, objval, jsonDoc.GetAllocator());

		return true;
	}

	bool DomeParam_Data::Getdata4json_DomePtzPanTilt(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
		DomePtzPanTiltParam_t *pdome)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsObject())
		{
			if (valIt->value.HasMember("s32IsSetPos"))
			{
				pdome->s32IsSetPos = valIt->value["s32IsSetPos"].GetInt();
			}
			if (valIt->value.HasMember("s32SavePanStep"))
			{
				pdome->s32SavePanStep = valIt->value["s32SavePanStep"].GetInt();
			}
			if (valIt->value.HasMember("s32SaveTiltStep"))
			{
				pdome->s32SaveTiltStep = valIt->value["s32SaveTiltStep"].GetInt();
			}
		}
		
		return true;
	}

	bool DomeParam_Data::Add2DomePointMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
		DomePointParam_t *pdome)
	{
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value objval(hl::json::kObjectType);
		objval.AddMember("u32PointTimesNum", pdome->u32PointTimesNum, jsonDoc.GetAllocator());
		
		jVal.AddMember(tNameVal, objval, jsonDoc.GetAllocator());

		return true;
	}

	bool DomeParam_Data::Getdata4json_DomePoint(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					DomePointParam_t *pdome)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsObject())
		{
			if (valIt->value.HasMember("u32PointTimesNum"))
			{
				pdome->u32PointTimesNum = valIt->value["u32PointTimesNum"].GetInt();
			}
		}
		
		return true;
	}

	bool DomeParam_Data::Add2DomePrivatePonitMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
		PRIVATE_PTZ_POINT_T *pPrivate_point, int num)
	{
		if(!pPrivate_point)
		{
			DEBUG("<%s>[%d] error data", __func__, __LINE__);
			return false;
		}
		
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());

		hl::json::Value tarrVal(hl::json::kArrayType);
		for(int i=0; i<num; i++)
		{
			hl::json::Value tobj(hl::json::kObjectType);
			
			Add2stringMember("name", tobj, jsonDoc, pPrivate_point[i].name);
			tobj.AddMember("panPos", pPrivate_point[i].panPos, jsonDoc.GetAllocator());
			tobj.AddMember("tiltPos", pPrivate_point[i].tiltPos, jsonDoc.GetAllocator());
			tobj.AddMember("zoomPos", pPrivate_point[i].zoomPos, jsonDoc.GetAllocator());
			tobj.AddMember("focusPos", pPrivate_point[i].focusPos, jsonDoc.GetAllocator());
			tobj.AddMember("PresetBusy", pPrivate_point[i].PresetBusy, jsonDoc.GetAllocator());
			tobj.AddMember("digitalZoomPos", pPrivate_point[i].digitalZoomPos, jsonDoc.GetAllocator());
			
			tarrVal.PushBack(tobj, jsonDoc.GetAllocator());
		}

		jVal.AddMember(tNameVal, tarrVal, jsonDoc.GetAllocator());

		return true;

	}

	bool DomeParam_Data::Add2DomePrivateMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
		DomePrivateParam_t *pdome)
	{

		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value tobjprivateponit(hl::json::kObjectType);
		hl::json::Value objval(hl::json::kObjectType);
		Add2DomePrivatePonitMember("stPrivate_point", jsonDoc, tobjprivateponit, pdome->stPrivate_point, \
							sizeof(pdome->stPrivate_point)/sizeof(pdome->stPrivate_point[0]));

		jVal.AddMember(tNameVal, tobjprivateponit, jsonDoc.GetAllocator());	

		return true;
	}

	bool DomeParam_Data::Getdata4json_DomePrivatePoint(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
			PRIVATE_PTZ_POINT_T *pPrivate_point, int num)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsArray())
		{
			hl::json::Value arrMember(hl::json::kArrayType);
			arrMember.CopyFrom(valIt->value, jsonDoc.GetAllocator());
			int tmp_len = arrMember.Size() > num ? num : arrMember.Size(); 
			for(RS_U32 i = 0; i < tmp_len; i++)
			{ 
				if (arrMember[i].HasMember("name"))
				{ 
					std::string tmp = arrMember[i]["name"].GetString();
					rs_memcpy_s(pPrivate_point[i].name, sizeof(pPrivate_point[i].name), tmp.c_str(), tmp.length());
				}
				if (arrMember[i].HasMember("panPos"))
				{
					pPrivate_point[i].panPos = arrMember[i]["panPos"].GetInt();
				}
				if (arrMember[i].HasMember("tiltPos"))
				{
					pPrivate_point[i].tiltPos = arrMember[i]["tiltPos"].GetInt();
				}
				if (arrMember[i].HasMember("zoomPos"))
				{
					pPrivate_point[i].zoomPos = arrMember[i]["zoomPos"].GetInt();
				}
				if (arrMember[i].HasMember("focusPos"))
				{
					pPrivate_point[i].focusPos = arrMember[i]["focusPos"].GetInt();
				}
				if (arrMember[i].HasMember("PresetBusy"))
				{
					pPrivate_point[i].PresetBusy = arrMember[i]["PresetBusy"].GetInt();
				}
				if (arrMember[i].HasMember("digitalZoomPos"))
				{
					pPrivate_point[i].digitalZoomPos = arrMember[i]["digitalZoomPos"].GetInt();
				}

			}
		}
		return true;
	}

	bool DomeParam_Data::Getdata4json_DomePrivate(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					DomePrivateParam_t *pdome)
	{
		auto valIt = jVal.FindMember(fName);

		if(valIt != jVal.MemberEnd() && valIt->value.IsObject())
		{
			hl::json::Value &tSubVal = valIt->value;
			Getdata4json_DomePrivatePoint("stPrivate_point", jsonDoc, tSubVal, pdome->stPrivate_point, \
							sizeof(pdome->stPrivate_point)/sizeof(pdome->stPrivate_point[0]));
		}
		
		return true;

	}

	bool DomeParam_Data::Add2DomeIntelligentMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
		DomeIntelligentParam_t *pdome)
	{
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value objval(hl::json::kObjectType);
		objval.AddMember("u8CurIntProcZone", pdome->u8CurIntProcZone, jsonDoc.GetAllocator());
		Add2pointarrMember("RuleLine", jsonDoc, objval, pdome->RuleLine, \
						sizeof(pdome->RuleLine)/sizeof(pdome->RuleLine[0]));
		AddArrMember("BallPosh", jsonDoc, objval, pdome->BallPosh, \
						sizeof(pdome->BallPosh)/sizeof(pdome->BallPosh[0]));
		AddArrMember("BallPosv", jsonDoc, objval, pdome->BallPosv, \
						sizeof(pdome->BallPosv)/sizeof(pdome->BallPosv[0]));
		AddArrMember("BallZoom", jsonDoc, objval, pdome->BallZoom, \
						sizeof(pdome->BallZoom)/sizeof(pdome->BallZoom[0]));
		
		jVal.AddMember(tNameVal, objval, jsonDoc.GetAllocator());

		return true;
	}

	bool DomeParam_Data::Getdata4json_DomeIntelligent(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					DomeIntelligentParam_t *pdome)
	{
		auto valIt = jVal.FindMember(fName);
		 //printJson(valIt->value);
		if(valIt != jVal.MemberEnd() && valIt->value.IsObject())
		{
			if (valIt->value.HasMember("u8CurIntProcZone"))
			{
				pdome->u8CurIntProcZone = valIt->value["u8CurIntProcZone"].GetInt();
			}
			if (valIt->value.HasMember("RuleLine"))
			{
				Getdata4json_pointarr("RuleLine", jsonDoc, valIt->value, pdome->RuleLine, \
								sizeof(pdome->RuleLine)/sizeof(pdome->RuleLine[0]));				
			}
			if (valIt->value.HasMember("BallPosh"))
			{
				Getdata4json_arr("BallPosh", jsonDoc, valIt->value, pdome->BallPosh, \
								sizeof(pdome->BallPosh)/sizeof(pdome->BallPosh[0]));
			}
			if (valIt->value.HasMember("BallPosv"))
			{
				Getdata4json_arr("BallPosv", jsonDoc, valIt->value, pdome->BallPosv, \
								sizeof(pdome->BallPosv)/sizeof(pdome->BallPosv[0]));
			}
			if (valIt->value.HasMember("BallZoom"))
			{
				Getdata4json_arr("BallZoom", jsonDoc, valIt->value, pdome->BallZoom, \
								sizeof(pdome->BallZoom)/sizeof(pdome->BallZoom[0]));
			}
		}
		
		return true;

	}
#endif
/*********************DomeParam_Data end****************************/

/*********************DeterrenceParam_Data start****************************/
	DeterrenceParam_Data::DeterrenceParam_Data():JsonparamBase(TYPE_DETERRENCEPARAM)
	{
		rs_memset_s(_jsonDeterrencePm, sizeof(_jsonDeterrencePm), 0, sizeof(_jsonDeterrencePm));
	}
	
	bool DeterrenceParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("FloodLightLinkSwitch", tMainVal, _jsonDeterrencePm[itmpChn].FloodLightLinkSwitch);
					Getdata4json_int("WarningLightLinkSwitch", tMainVal, _jsonDeterrencePm[itmpChn].WarningLightLinkSwitch);
					Getdata4json_int("SirenLinkSwitch", tMainVal, _jsonDeterrencePm[itmpChn].SirenLinkSwitch);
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
	
	bool DeterrenceParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();

		int itmpChn = 0;
		for(; itmpChn < MAX_CHN_NUM; itmpChn++)
		{
            hl::json::Value tobjVal(hl::json::kObjectType);
			tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
			tobjVal.AddMember("FloodLightLinkSwitch", _jsonDeterrencePm[itmpChn].FloodLightLinkSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("WarningLightLinkSwitch", _jsonDeterrencePm[itmpChn].WarningLightLinkSwitch, jsonDoc.GetAllocator());
			tobjVal.AddMember("SirenLinkSwitch", _jsonDeterrencePm[itmpChn].SirenLinkSwitch, jsonDoc.GetAllocator());		
			jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		}

		return true;
	}
	
	bool DeterrenceParam_Data::ValidateParam()
	{
		return true;
	}
	
	bool DeterrenceParam_Data::SetChannelDefaultParam(void* param, RS_U8 i)
	{
		DeterrenceParam_t* temp_param = (DeterrenceParam_t *)param;
		rs_memset_s(&temp_param[i], sizeof(DeterrenceParam_t), 0, sizeof(DeterrenceParam_t));
		temp_param[i].FloodLightLinkSwitch = 0xFFFFFFFD; 
		temp_param[i].WarningLightLinkSwitch = 0xFFFFFFFD;
		temp_param[i].SirenLinkSwitch = 0xFFE00000;

		return true;
	}

	bool DeterrenceParam_Data::SetDefaultParam()
	{
		rs_memset_s(_jsonDeterrencePm, sizeof(_jsonDeterrencePm), 0, sizeof(_jsonDeterrencePm));
		for(int i = 0; i < MAX_CHN_NUM; i++)
		{
			_jsonDeterrencePm[i].FloodLightLinkSwitch = 0xFFFFFFFD;
			_jsonDeterrencePm[i].WarningLightLinkSwitch = 0xFFFFFFFD;
			_jsonDeterrencePm[i].SirenLinkSwitch = 0xFFE00004;
		}
		
		return true;
	}

	bool DeterrenceParam_Data::SetDefaultParam(unsigned char chn)
	{
		for(int i = 0; i < MAX_CHN_NUM; i++)
		{
			if(chn != i)
			{
				continue;
			}
			rs_memset_s(&_jsonDeterrencePm[i], sizeof(_jsonDeterrencePm[i]), 0, sizeof(_jsonDeterrencePm[i]));
			_jsonDeterrencePm[i].FloodLightLinkSwitch = 0xFFFFFFFD;
			_jsonDeterrencePm[i].WarningLightLinkSwitch = 0xFFFFFFFD;
			_jsonDeterrencePm[i].SirenLinkSwitch = 0xFFE00004;
		}
		return true;
	}
	
	void DeterrenceParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_jsonDeterrencePm), _jsonDeterrencePm, sizeof(_jsonDeterrencePm));
	}
	void DeterrenceParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
			for(int i = 0; i < MAX_CHN_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_jsonDeterrencePm[i], sizeof(_jsonDeterrencePm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_jsonDeterrencePm, sizeof(_jsonDeterrencePm), param, sizeof(_jsonDeterrencePm));
		}
	}
	void *DeterrenceParam_Data::GetParamStructPtr()
	{
		return (void *)_jsonDeterrencePm;
	}

	bool DeterrenceParam_Data::GetParamDataIsArray()	{return true;}

	void *DeterrenceParam_Data::NewParamStructPtr()	
	{
		unsigned int tsz = 0;
		DeterrenceParam_t *pm = new DeterrenceParam_t[MAX_CHN_NUM];
		tsz = sizeof(DeterrenceParam_t)*MAX_CHN_NUM;
		rs_memcpy_s(pm, tsz, _jsonDeterrencePm, tsz);

		return (void *)pm;
	}

	void DeterrenceParam_Data::GetParamStructDefaultData(void *param)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			SetChannelDefaultParam(param, i);
		}
		return ;
	}
		
/*********************DeterrenceParam_Data end****************************/

/*********************	RecoverPwd_Data start ****************/
	RecoverPwd_Data::RecoverPwd_Data():JsonparamBase(TYPE_RECOVERPWD)
	{
		rs_memset_s(&_jsonRecoerpwdPm, sizeof(_jsonRecoerpwdPm), 0, sizeof(_jsonRecoerpwdPm));
	}

	bool RecoverPwd_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("useAnswer", tMainVal, _jsonRecoerpwdPm._useAnswer);
					Getdata4json_int("useEmail", tMainVal, _jsonRecoerpwdPm._useEmail);
					Getdata4json_int("useCertificate", tMainVal, _jsonRecoerpwdPm._useCertificate);
					Getdata4json_int("useSuperPwd", tMainVal, _jsonRecoerpwdPm._useSuperPwd);

					Getdata4json_charstring("email", tMainVal, _jsonRecoerpwdPm._email, sizeof(_jsonRecoerpwdPm._email));
					Getdata4json_charstring("emailCode", tMainVal, _jsonRecoerpwdPm._emailCode, sizeof(_jsonRecoerpwdPm._emailCode));
					Getdata4json_charstring("certificate", tMainVal, _jsonRecoerpwdPm._certificate, sizeof(_jsonRecoerpwdPm._certificate));

					Getdata4json_arr("question", jsonDoc, tMainVal, _jsonRecoerpwdPm._question, \
								sizeof(_jsonRecoerpwdPm._question)/sizeof(_jsonRecoerpwdPm._question[0]));
					Getdata4json_arrstring("answer", jsonDoc, tMainVal, _jsonRecoerpwdPm._answer, \
								sizeof(_jsonRecoerpwdPm._answer)/sizeof(_jsonRecoerpwdPm._answer[0]));
					Getdata4json_arr("salt", jsonDoc, tMainVal, _jsonRecoerpwdPm._salt, 
														sizeof(_jsonRecoerpwdPm._salt)/sizeof(_jsonRecoerpwdPm._salt[0]));
					
					break;
				}
			}
			
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
	}

	bool RecoverPwd_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		tobjVal.AddMember("useAnswer", _jsonRecoerpwdPm._useAnswer, jsonDoc.GetAllocator());
		tobjVal.AddMember("useEmail", _jsonRecoerpwdPm._useEmail, jsonDoc.GetAllocator());
		tobjVal.AddMember("useCertificate", _jsonRecoerpwdPm._useCertificate, jsonDoc.GetAllocator());
		tobjVal.AddMember("useSuperPwd", _jsonRecoerpwdPm._useSuperPwd, jsonDoc.GetAllocator());
		AddArrMember("question", jsonDoc, tobjVal, _jsonRecoerpwdPm._question, \
					sizeof(_jsonRecoerpwdPm._question)/sizeof(_jsonRecoerpwdPm._question[0]));
		Add2arrStringMember("answer", tobjVal, jsonDoc, _jsonRecoerpwdPm._answer, \
						sizeof(_jsonRecoerpwdPm._answer)/sizeof(_jsonRecoerpwdPm._answer[0]));
		Add2stringMember("email", tobjVal, jsonDoc, _jsonRecoerpwdPm._email);
		Add2stringMember("emailCode", tobjVal, jsonDoc, _jsonRecoerpwdPm._emailCode);
		Add2stringMember("certificate", tobjVal, jsonDoc, _jsonRecoerpwdPm._certificate);
		
		AddArrMember("salt", jsonDoc, tobjVal, _jsonRecoerpwdPm._salt,
			sizeof( _jsonRecoerpwdPm._salt)/sizeof( _jsonRecoerpwdPm._salt[0]));
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		return true;
	}

	bool RecoverPwd_Data::ValidateParam()
	{
		return true;
	}
	
	bool RecoverPwd_Data::SetDefaultParam()
	{
		rs_memset_s(&_jsonRecoerpwdPm, sizeof(_jsonRecoerpwdPm), 0, sizeof(_jsonRecoerpwdPm));
		return true;
	}
	
	void RecoverPwd_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_jsonRecoerpwdPm), &_jsonRecoerpwdPm, sizeof(_jsonRecoerpwdPm));
	}
	
	void RecoverPwd_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_jsonRecoerpwdPm, sizeof(_jsonRecoerpwdPm), param, sizeof(_jsonRecoerpwdPm));
	}
	
	void *RecoverPwd_Data::GetParamStructPtr()
	{
		return (void *)&_jsonRecoerpwdPm;
	}
	
/*********************	RecoverPwd_Data end ****************/

/*********************  LogHead_Data start*************/
    LogBlockHead_Data::LogBlockHead_Data():JsonparamBase(TYPE_LOGBLOCK)
    {
        rs_memset_s(&_LogBlockHeadPm, sizeof(_LogBlockHeadPm), 0, sizeof(_LogBlockHeadPm));
        _LogBlockHeadPm.blockCount = LOG_BLOCK_NUM;
        _LogBlockHeadPm.blockSize = LOG_BLOCK_SIZE;
        _LogBlockHeadPm.blockCurrent = 0;
        _LogBlockHeadPm.preBlkDescSize = LOGBLOCK_DESC_SIZE;
        _LogBlockHeadPm.blockCapacity = BlOCK_CAPACITY;
        for(RS_U8 i = 0; i < LOG_BLOCK_NUM; i++)
        {
            _LogBlockHeadPm.blockFlag[i] = 0;
        }
    }
    
    bool LogBlockHead_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
                    Getdata4json_int("blockCount", tMainVal, _LogBlockHeadPm.blockCount);
                    Getdata4json_int("blockSize", tMainVal, _LogBlockHeadPm.blockSize);  
                    Getdata4json_int("blockCurrent", tMainVal, _LogBlockHeadPm.blockCurrent);  
                    Getdata4json_int("preBlkDescSize", tMainVal, _LogBlockHeadPm.preBlkDescSize);
                    Getdata4json_int("blockCapacity", tMainVal, _LogBlockHeadPm.blockCapacity);
                    Getdata4json_arr("blockFlag", jsonDoc, tMainVal, _LogBlockHeadPm.blockFlag, \
									sizeof(_LogBlockHeadPm.blockFlag)/sizeof(_LogBlockHeadPm.blockFlag[0]));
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
    bool LogBlockHead_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
    {
        jsonVal.SetArray();
        hl::json::Value tobjVal(hl::json::kObjectType);

        tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
        tobjVal.AddMember("blockCount", _LogBlockHeadPm.blockCount, jsonDoc.GetAllocator());
        tobjVal.AddMember("blockSize", _LogBlockHeadPm.blockSize, jsonDoc.GetAllocator());
        tobjVal.AddMember("blockCurrent", _LogBlockHeadPm.blockCurrent, jsonDoc.GetAllocator());
        tobjVal.AddMember("preBlkDescSize", _LogBlockHeadPm.preBlkDescSize, jsonDoc.GetAllocator());
        tobjVal.AddMember("blockCapacity", _LogBlockHeadPm.blockCapacity, jsonDoc.GetAllocator());
        AddArrMember("blockFlag", jsonDoc, tobjVal, _LogBlockHeadPm.blockFlag, \
									sizeof(_LogBlockHeadPm.blockFlag)/sizeof(_LogBlockHeadPm.blockFlag[0]));
        
        jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        return true;

    }
    bool LogBlockHead_Data::SetDefaultParam()
    {
        rs_memset_s(&_LogBlockHeadPm, sizeof(_LogBlockHeadPm), 0, sizeof(_LogBlockHeadPm));
        _LogBlockHeadPm.blockCount = LOG_BLOCK_NUM;
        _LogBlockHeadPm.blockSize = LOG_BLOCK_SIZE;
        _LogBlockHeadPm.blockCurrent = 0;
        _LogBlockHeadPm.preBlkDescSize = LOGBLOCK_DESC_SIZE;
        _LogBlockHeadPm.blockCapacity = BlOCK_CAPACITY;
        for(RS_U8 i = 0; i < LOG_BLOCK_NUM; i++)
        {
            _LogBlockHeadPm.blockFlag[i] = 0;
        }
        return true;
    }
    bool LogBlockHead_Data::ValidateParam()
    {
		RS_S8 s8RetValue = 0;
	
		if(_LogBlockHeadPm.blockCurrent < 0 || _LogBlockHeadPm.blockCurrent > BlOCK_CAPACITY) 
		{
			_LogBlockHeadPm.blockCurrent = 0;
			s8RetValue += -1;
		}

        return true;
    }
    void LogBlockHead_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_LogBlockHeadPm), &_LogBlockHeadPm, sizeof(_LogBlockHeadPm));
    }
    void LogBlockHead_Data::SetParamStructData(void *param, unsigned char bit)
    {
        rs_memcpy_s(&_LogBlockHeadPm, sizeof(_LogBlockHeadPm), param, sizeof(_LogBlockHeadPm));
    }
    void *LogBlockHead_Data::GetParamStructPtr()
    {
        return (void*)&_LogBlockHeadPm;
    }   
/*********************  LogHead_Data end*************/ 

/*********************  ScheduleTemplate_Data start*************/ 
 	ScheduleTemplate_Data::ScheduleTemplate_Data():JsonparamBase(TYPE_SCHEDULE_TEMPLATE)
    {
        rs_memset_s(&_ScheduleTemplatePm, sizeof(_ScheduleTemplatePm), 0, sizeof(_ScheduleTemplatePm));
		rs_memcpy_s(_ScheduleTemplatePm.Name[0], 36, "7x24", sizeof("7x24"));
		_ScheduleTemplatePm.Template[0][0]._enable =true;
		_ScheduleTemplatePm.Template[0][0]._start_time = 0;
		_ScheduleTemplatePm.Template[0][0]._end_time = 23*60+59; 
		_ScheduleTemplatePm.Template[0][0]._weekday = 0x7f; 

		rs_memcpy_s(_ScheduleTemplatePm.Name[1], 36, "5x24", sizeof("5x24"));
		_ScheduleTemplatePm.Template[1][0]._enable =true;
		_ScheduleTemplatePm.Template[1][0]._start_time = 0;
		_ScheduleTemplatePm.Template[1][0]._end_time = 23*60+59;
		_ScheduleTemplatePm.Template[1][0]._weekday = 0x3e; 	
    }
    
    bool ScheduleTemplate_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_arrstring("Name", jsonDoc, tMainVal,_ScheduleTemplatePm.Name, \
							sizeof(_ScheduleTemplatePm.Name)/sizeof(_ScheduleTemplatePm.Name[0]));
			
					Getdata4json_Template("Template", jsonDoc, tMainVal, &_ScheduleTemplatePm.Template, SCHEDULE_TEMPLATE_COUNT, 8);		
				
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
    bool ScheduleTemplate_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
    {
        jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		Add2arrStringMember("Name", tobjVal, jsonDoc, _ScheduleTemplatePm.Name, \
					sizeof(_ScheduleTemplatePm.Name)/sizeof(_ScheduleTemplatePm.Name[0]));
		Add2TemplateMember("Template", jsonDoc, tobjVal, &_ScheduleTemplatePm.Template, SCHEDULE_TEMPLATE_COUNT, 8);
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());

        return true;
    }
    bool ScheduleTemplate_Data::SetDefaultParam()
    { 
        rs_memset_s(&_ScheduleTemplatePm, sizeof(_ScheduleTemplatePm), 0, sizeof(_ScheduleTemplatePm));
		rs_memcpy_s(_ScheduleTemplatePm.Name[0], 36, "7x24", sizeof("7x24"));
		_ScheduleTemplatePm.Template[0][0]._enable =true;
		_ScheduleTemplatePm.Template[0][0]._start_time = 0;
		_ScheduleTemplatePm.Template[0][0]._end_time = 24*60; 
		_ScheduleTemplatePm.Template[0][0]._weekday = 0x7f; 
        
		rs_memcpy_s(_ScheduleTemplatePm.Name[1], 36, "5x24", sizeof("5x24"));
		_ScheduleTemplatePm.Template[1][0]._enable =true;
		_ScheduleTemplatePm.Template[1][0]._start_time = 0;
		_ScheduleTemplatePm.Template[1][0]._end_time = 24*60;
		_ScheduleTemplatePm.Template[1][0]._weekday = 0x3e; 	
		
		return true;
    }
    bool ScheduleTemplate_Data::ValidateParam()
    {
        return true;
    }
    void ScheduleTemplate_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_ScheduleTemplatePm), &_ScheduleTemplatePm, sizeof(_ScheduleTemplatePm));
    }
    void ScheduleTemplate_Data::SetParamStructData(void *param, unsigned char bit)
    {
        rs_memcpy_s(&_ScheduleTemplatePm, sizeof(_ScheduleTemplatePm), param, sizeof(_ScheduleTemplatePm));
    }
    void *ScheduleTemplate_Data::GetParamStructPtr()
    {
        return (void*)&_ScheduleTemplatePm;
    }  
	
	bool ScheduleTemplate_Data::Getdata4json_Template(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					schedule_group_data (*pTemplate)[SCHEDULE_TEMPLATE_COUNT][8], const int x, const int y)
	{
		auto  valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsArray())
		{
			hl::json::Value arrMember(hl::json::kArrayType);
			arrMember.CopyFrom(valIt->value, jsonDoc.GetAllocator());
			int tmp_x = arrMember.Size() > x ? x : arrMember.Size(); 
			for(RS_U32 i = 0; i < tmp_x; i++)
			{
				hl::json::Value arrMemberSub(hl::json::kArrayType);
				arrMemberSub.CopyFrom(arrMember[i], jsonDoc.GetAllocator());
				int tmp_y = arrMemberSub.Size() > y ? y : arrMemberSub.Size(); 
				for(int j = 0; j < tmp_y; j++)
				{
					if (arrMemberSub[j].HasMember("_enable"))
					{
						(*pTemplate)[i][j]._enable = arrMemberSub[j]["_enable"].GetInt();
					}
					if (arrMemberSub[j].HasMember("_start_time"))
					{
						(*pTemplate)[i][j]._start_time = arrMemberSub[j]["_start_time"].GetInt();				
					}
					if (arrMemberSub[j].HasMember("_end_time"))
					{
						(*pTemplate)[i][j]._end_time = arrMemberSub[j]["_end_time"].GetInt();		
					}
					if (arrMemberSub[j].HasMember("_weekday"))
					{
						(*pTemplate)[i][j]._weekday = arrMemberSub[j]["_weekday"].GetInt();		
					}
				}						
			}
		}
		return true;
	}

	bool ScheduleTemplate_Data::Add2TemplateMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					schedule_group_data (*pTemplate)[SCHEDULE_TEMPLATE_COUNT][8], const int x, const int y)
	{
		if(!pTemplate)
		{
			DEBUG("<%s>[%d] error data", __func__, __LINE__);
			return false;
		}
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value tarrVal(hl::json::kArrayType);
		for(int i = 0; i < x; i++)
		{
			hl::json::Value tobjTemplate(hl::json::kArrayType);
			for(int j = 0; j < y; j++)
			{
				hl::json::Value tobjTemplatesub(hl::json::kObjectType);
				tobjTemplatesub.AddMember("_enable", (*pTemplate)[i][j]._enable, jsonDoc.GetAllocator());
				tobjTemplatesub.AddMember("_start_time", (*pTemplate)[i][j]._start_time, jsonDoc.GetAllocator());
				tobjTemplatesub.AddMember("_end_time", (*pTemplate)[i][j]._end_time, jsonDoc.GetAllocator());
				tobjTemplatesub.AddMember("_weekday", (*pTemplate)[i][j]._weekday, jsonDoc.GetAllocator());
				tobjTemplate.PushBack(tobjTemplatesub, jsonDoc.GetAllocator());
			}
			tarrVal.PushBack(tobjTemplate, jsonDoc.GetAllocator());
		}
		jVal.AddMember(tNameVal, tarrVal, jsonDoc.GetAllocator());	

		return true;
	}



/*********************  ScheduleTemplate_Data end*************/ 

/*********************BabyModeParam_Data start****************************/
	BabyModeParam_Data::BabyModeParam_Data():JsonparamBase(TYPE_BABYMODE)
	{
		rs_memset_s(&_jsonBabyModePm, sizeof(_jsonBabyModePm), 0, sizeof(_jsonBabyModePm));
	}

	bool BabyModeParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("swtich", tMainVal, _jsonBabyModePm.swtich);
					Getdata4json_int("infraredLedBp", tMainVal, _jsonBabyModePm.infraredLedBp);
					Getdata4json_int("imageSettingBp", tMainVal, _jsonBabyModePm.imageSettingBp);
					Getdata4json_int("ledStatusSwitchBp", tMainVal, _jsonBabyModePm.ledStatusSwitchBp);
					Getdata4json_int("mdEnableBp", tMainVal, _jsonBabyModePm.mdEnableBp);
					Getdata4json_int("smdEnableBp", tMainVal, _jsonBabyModePm.smdEnableBp);
					Getdata4json_int("mdRecBp", tMainVal, _jsonBabyModePm.mdRecBp);
					Getdata4json_int("alarmLightSwitchBp", tMainVal, _jsonBabyModePm.alarmLightSwitchBp);
					Getdata4json_int("sirenSwitchBp", tMainVal, _jsonBabyModePm.sirenSwitchBp);
					Getdata4json_int("alarmEnforcerSwitchBp", tMainVal, _jsonBabyModePm.alarmEnforcerSwitchBp);
					Getdata4json_int("sounddetectionEnableBp", tMainVal, _jsonBabyModePm.sounddetectionEnableBp);
					Getdata4json_int("sounddetectionFuncBp", tMainVal, _jsonBabyModePm.sounddetectionFuncBp);
					Getdata4json_int("sounddetectionRecBp", tMainVal, _jsonBabyModePm.sounddetectionRecBp);
					Getdata4json_int("audioInputSwitchBp", tMainVal, _jsonBabyModePm.audioInputSwitchBp);
					break;
				}
			}
			
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
	}

	bool BabyModeParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		tobjVal.AddMember("swtich", _jsonBabyModePm.swtich, jsonDoc.GetAllocator());
		tobjVal.AddMember("infraredLedBp", _jsonBabyModePm.infraredLedBp, jsonDoc.GetAllocator());
		tobjVal.AddMember("imageSettingBp", _jsonBabyModePm.imageSettingBp, jsonDoc.GetAllocator());
		tobjVal.AddMember("ledStatusSwitchBp", _jsonBabyModePm.ledStatusSwitchBp, jsonDoc.GetAllocator());
		tobjVal.AddMember("mdEnableBp", _jsonBabyModePm.mdEnableBp, jsonDoc.GetAllocator());
		tobjVal.AddMember("smdEnableBp", _jsonBabyModePm.smdEnableBp, jsonDoc.GetAllocator());
		tobjVal.AddMember("mdRecBp", _jsonBabyModePm.mdRecBp, jsonDoc.GetAllocator());
		tobjVal.AddMember("alarmLightSwitchBp", _jsonBabyModePm.alarmLightSwitchBp, jsonDoc.GetAllocator());
		tobjVal.AddMember("sirenSwitchBp", _jsonBabyModePm.sirenSwitchBp, jsonDoc.GetAllocator());
		tobjVal.AddMember("alarmEnforcerSwitchBp", _jsonBabyModePm.alarmEnforcerSwitchBp, jsonDoc.GetAllocator());
		tobjVal.AddMember("sounddetectionEnableBp", _jsonBabyModePm.sounddetectionEnableBp, jsonDoc.GetAllocator());
		tobjVal.AddMember("sounddetectionFuncBp", _jsonBabyModePm.sounddetectionFuncBp, jsonDoc.GetAllocator());
		tobjVal.AddMember("sounddetectionRecBp", _jsonBabyModePm.sounddetectionRecBp, jsonDoc.GetAllocator());
		tobjVal.AddMember("audioInputSwitchBp", _jsonBabyModePm.audioInputSwitchBp, jsonDoc.GetAllocator());
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());						
		return true;
	}

	bool BabyModeParam_Data::ValidateParam()
	{
		return true;
	}
	
	bool BabyModeParam_Data::SetDefaultParam()
	{
		rs_memset_s(&_jsonBabyModePm, sizeof(_jsonBabyModePm), 0, sizeof(_jsonBabyModePm));
		return true;
	}
	
	void BabyModeParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_jsonBabyModePm), &_jsonBabyModePm, sizeof(_jsonBabyModePm));
	}
	
	void BabyModeParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_jsonBabyModePm, sizeof(_jsonBabyModePm), param, sizeof(_jsonBabyModePm));
	}
	
	void *BabyModeParam_Data::GetParamStructPtr()
	{
		return (void *)&_jsonBabyModePm;
	}
	

/*********************BabyModeParam_Data end****************************/

/*********************LedStatusParam_Data start****************************/
	LedStatusParam_Data::LedStatusParam_Data():JsonparamBase(TYPE_LEDSTATUS)
	{
		rs_memset_s(&_jsonLedStatusPm, sizeof(_jsonLedStatusPm), 0, sizeof(_jsonLedStatusPm));
	}

	bool LedStatusParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("swtich", tMainVal, _jsonLedStatusPm.LedStatusSwitch);
					break;
				}
			}
			
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
	}

	bool LedStatusParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		tobjVal.AddMember("swtich", _jsonLedStatusPm.LedStatusSwitch, jsonDoc.GetAllocator());
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());						
		return true;
	}

	bool LedStatusParam_Data::ValidateParam()
	{
		return true;
	}
	
	bool LedStatusParam_Data::SetDefaultParam()
	{
		rs_memset_s(&_jsonLedStatusPm, sizeof(_jsonLedStatusPm), 0, sizeof(_jsonLedStatusPm));
		_jsonLedStatusPm.LedStatusSwitch = 1;
		return true;
	}
	
	void LedStatusParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_jsonLedStatusPm), &_jsonLedStatusPm, sizeof(_jsonLedStatusPm));
	}
	
	void LedStatusParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_jsonLedStatusPm, sizeof(_jsonLedStatusPm), param, sizeof(_jsonLedStatusPm));
	}
	
	void *LedStatusParam_Data::GetParamStructPtr()
	{
		return (void *)&_jsonLedStatusPm;
	}
	

/*********************LedStatusParam_Data end****************************/

/*********************PTZConsumerParam_Data start****************************/
	PTZConsumerParam_Data::PTZConsumerParam_Data():JsonparamBase(TYPE_PTZ_CONSUMER)
	{
		rs_memset_s(&_jsonPTZConsumerPm, sizeof(_jsonPTZConsumerPm), 0, sizeof(_jsonPTZConsumerPm));
	}

	bool PTZConsumerParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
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
					Getdata4json_int("HorizontalPos", tMainVal, _jsonPTZConsumerPm.HorizontalPos);
					Getdata4json_int("VerticalPos", tMainVal, _jsonPTZConsumerPm.VerticalPos);
					Getdata4json_KeepWatchInfo("KeepWatchInfo", jsonDoc, tMainVal, _jsonPTZConsumerPm.KeepWatchInfo,sizeof(_jsonPTZConsumerPm.KeepWatchInfo)/sizeof(_jsonPTZConsumerPm.KeepWatchInfo[0]));
					break;
				}
			}
			
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
	}

	bool PTZConsumerParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		tobjVal.AddMember("HorizontalPos", _jsonPTZConsumerPm.HorizontalPos, jsonDoc.GetAllocator());
		tobjVal.AddMember("VerticalPos", _jsonPTZConsumerPm.VerticalPos, jsonDoc.GetAllocator());
		Add2KeepWatchInfo("KeepWatchInfo", jsonDoc, tobjVal, _jsonPTZConsumerPm.KeepWatchInfo,sizeof(_jsonPTZConsumerPm.KeepWatchInfo)/sizeof(_jsonPTZConsumerPm.KeepWatchInfo[0]));
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());						
		return true;
	}

	bool PTZConsumerParam_Data::ValidateParam()
	{
		return true;
	}
	
	bool PTZConsumerParam_Data::SetDefaultParam()
	{
		rs_memset_s(&_jsonPTZConsumerPm, sizeof(_jsonPTZConsumerPm), 0, sizeof(_jsonPTZConsumerPm));
		ReadOnlyparam_t stReadOnlyparam{};
		IpcJParmManage::Instance().readonly_param()->ReadBackupParam(&stReadOnlyparam);
		
		_jsonPTZConsumerPm.HorizontalPos = stReadOnlyparam.ptz_reference_pos[0];
		_jsonPTZConsumerPm.VerticalPos = stReadOnlyparam.ptz_reference_pos[1];
		_jsonPTZConsumerPm.KeepWatchInfo[0].enable = SWITCH_ON;
		_jsonPTZConsumerPm.KeepWatchInfo[0].horizontal_pos = stReadOnlyparam.ptz_reference_pos[0];
		_jsonPTZConsumerPm.KeepWatchInfo[0].vertical_pos = stReadOnlyparam.ptz_reference_pos[1];

		return true;
	}
	
	void PTZConsumerParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_jsonPTZConsumerPm), &_jsonPTZConsumerPm, sizeof(_jsonPTZConsumerPm));
	}
	
	void PTZConsumerParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_jsonPTZConsumerPm, sizeof(_jsonPTZConsumerPm), param, sizeof(_jsonPTZConsumerPm));
	}
	
	void *PTZConsumerParam_Data::GetParamStructPtr()
	{
		return (void *)&_jsonPTZConsumerPm;
	}
	
	bool PTZConsumerParam_Data::Add2KeepWatchInfo(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
			KeepWatchInfo_t *pkeepwatchinfo, int num)
	{
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value tarrVal(hl::json::kArrayType);
		for(int i=0; i<num; i++)
		{
			hl::json::Value tobjmode(hl::json::kObjectType);
			tobjmode.AddMember("enable", pkeepwatchinfo[i].enable, jsonDoc.GetAllocator());
			tobjmode.AddMember("horizontal_pos", pkeepwatchinfo[i].horizontal_pos, jsonDoc.GetAllocator());
			tobjmode.AddMember("vertical_pos", pkeepwatchinfo[i].vertical_pos, jsonDoc.GetAllocator());
			tarrVal.PushBack(tobjmode, jsonDoc.GetAllocator());
		}
		
		jVal.AddMember(tNameVal, tarrVal, jsonDoc.GetAllocator());	

		return true;
	}
			
	bool PTZConsumerParam_Data::Getdata4json_KeepWatchInfo(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
		KeepWatchInfo_t *pkeepwatchinfo, int num)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsArray())
		{
			hl::json::Value arrMember(hl::json::kArrayType);
			arrMember.CopyFrom(valIt->value, jsonDoc.GetAllocator());
			int tmp_len = arrMember.Size() > num ? num : arrMember.Size(); 
			for(RS_U32 i = 0; i < tmp_len; i++)
			{
				if (arrMember[i].HasMember("enable"))
				{
					pkeepwatchinfo[i].enable = arrMember[i]["enable"].GetInt();
				}
				if (arrMember[i].HasMember("horizontal_pos"))
				{
					pkeepwatchinfo[i].horizontal_pos = arrMember[i]["horizontal_pos"].GetInt();
				}
				if (arrMember[i].HasMember("vertical_pos"))
				{
					pkeepwatchinfo[i].vertical_pos = arrMember[i]["vertical_pos"].GetInt();
				}
			}
		}
		return true;
	}

/*********************PTZConsumerParam_Data end****************************/

}

