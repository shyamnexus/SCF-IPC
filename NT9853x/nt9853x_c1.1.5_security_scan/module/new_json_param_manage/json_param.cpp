#if defined(_SUPPORT_PARAM_COMPRESS_) || defined(_SUPPORT_PARAM_ENCRYPTION_)
	#ifdef __cplusplus
	extern "C" {
	#endif
    	extern int compress(unsigned char *dest, unsigned long *destLen, const unsigned char *source, unsigned long sourceLen);
   	 	extern int uncompress(unsigned char *dest, unsigned long *destLen, const unsigned char *source, unsigned long sourceLen);
	#ifdef __cplusplus
	}
	#endif
#endif

#include <boost/typeof/std/utility.hpp>
#include <rapidjson_config.h>
#include <rapidjson/error/en.h>
#include <hl/json.h>
#include <iostream>
#include <functional>
#include <sstream>

#include "json_param.h"
#include "json_param_manage.h"
#include "json_system_param.h"
#include "json_network_param.h"
#include "json_record_param.h"
#include "json_stream_param.h"
#include "json_event_param.h"
#ifdef _SUPPORT_INT_V3_
#include "json_ai_param.h"
#endif
#include "json_device_param.h"
#include "json_expand_param.h"
#include "json_live_param.h"
#include "commonfunc.h"
#include "systimemanage.h"
#include "json_param_class.h"
using namespace std::placeholders;
namespace IpcSysJsonPara
{	
/*********************	JsonparamBase start *****************/
	bool JsonparamBase::Getdata4json_string(const std::string& fName,  hl::json::Value& jVal, 
			std::string& setdata)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsString())
		{
			setdata = valIt->value.GetString();
			return true;
		}

		DEBUG("Get field[%s] error!!!", fName.c_str());
		return false;
	}

	bool JsonparamBase::AddFieldString2Json(const std::string& fName, hl::json::document& jsonDoc,
				hl::json::Value& jsonVal, const std::string& dataVal)
	{
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value tKeyVal(dataVal.c_str(), jsonDoc.GetAllocator());
		jsonVal.AddMember(tNameVal, tKeyVal, jsonDoc.GetAllocator());
		return true;
	}
	
	bool JsonparamBase::AddFieldString2Json(const std::string& fName, hl::json::document& jsonDoc, 
				const std::string& dataVal)
	{
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value tKeyVal(dataVal.c_str(), jsonDoc.GetAllocator());
		jsonDoc.AddMember(tNameVal, tKeyVal, jsonDoc.GetAllocator());
		return true;
	}

	bool JsonparamBase::AddFieldULLong2Json(const std::string& fName, hl::json::document& jsonDoc,
				hl::json::Value& jsonVal, const unsigned long long & dataVal)
	{
		hl::json::Value tKeyVal;
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		
		tKeyVal.SetUint64(dataVal);
		jsonVal.AddMember(tNameVal, tKeyVal, jsonDoc.GetAllocator());
		return true;
	}
				
	bool JsonparamBase::GetvalueData4json_TimeSet(const std::string& fName, hl::json::document& jsonDoc, 
			hl::json::Value& jVal, TimeSet_t *stTm)
	{		
		BOOST_AUTO(valIt, jVal.FindMember(fName));
		if(valIt != jVal.MemberEnd() && valIt->value.IsObject())
		{
			if (valIt->value.HasMember("Hour"))
			{
				stTm->Hour = valIt->value["Hour"].GetInt();
			}
			if (valIt->value.HasMember("Minute"))
			{
				stTm->Minute = valIt->value["Minute"].GetInt();
			}
			if (valIt->value.HasMember("Second"))
			{
				stTm->Second = valIt->value["Second"].GetInt();
			}
		}
		return true;
	}

	bool JsonparamBase::AddFieldInt2Json(const std::string& fName, hl::json::document& jsonDoc,hl::json::Value& jsonVal, const int & dataVal)
	{
		hl::json::Value tKeyVal;
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		
		tKeyVal.SetInt(dataVal);
		jsonVal.AddMember(tNameVal, tKeyVal, jsonDoc.GetAllocator());
		return true;
	}

	bool JsonparamBase::Add2TimesetMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal, TimeSet_t *stTm)
	{
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value tobjstm(hl::json::kObjectType);
		tobjstm.AddMember("Hour", stTm->Hour, jsonDoc.GetAllocator());
		tobjstm.AddMember("Minute", stTm->Minute, jsonDoc.GetAllocator());
		tobjstm.AddMember("Second", stTm->Second, jsonDoc.GetAllocator());
		jVal.AddMember(tNameVal, tobjstm, jsonDoc.GetAllocator());
		return true;
	}
	
	bool JsonparamBase::AddvalueData2json_DateTime(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			DateTime_t* setdata)
	{
		hl::json::Value tobjstm(hl::json::kObjectType);
		tobjstm.AddMember("year", setdata->year, jsonDoc.GetAllocator());
		tobjstm.AddMember("month", setdata->month, jsonDoc.GetAllocator());
		tobjstm.AddMember("day", setdata->day, jsonDoc.GetAllocator());
		tobjstm.AddMember("hour", setdata->hour, jsonDoc.GetAllocator());
		tobjstm.AddMember("minute", setdata->minute, jsonDoc.GetAllocator());
		tobjstm.AddMember("second", setdata->second, jsonDoc.GetAllocator());

		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		jVal.AddMember(tNameVal, tobjstm, jsonDoc.GetAllocator());	
		return true;
	}

	bool JsonparamBase::GetvalueData4json_DateTime(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			DateTime_t* setdata)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsObject())
		{
			if (valIt->value.HasMember("year"))
			{
				setdata->year = valIt->value["year"].GetInt();
			}
			if (valIt->value.HasMember("month"))
			{
				setdata->month = valIt->value["month"].GetInt();
			}
			if (valIt->value.HasMember("day"))
			{
				setdata->day = valIt->value["day"].GetInt();
			}
			if (valIt->value.HasMember("hour"))
			{
				setdata->hour = valIt->value["hour"].GetInt();
			}
			if (valIt->value.HasMember("minute"))
			{
				setdata->minute = valIt->value["minute"].GetInt();
			}
			if (valIt->value.HasMember("second"))
			{
				setdata->second = valIt->value["second"].GetInt();
			}
		}
		
		return true;
	}

	bool JsonparamBase::Getdata4json_roiPm(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					RoiParam_t *pRoipm, int num)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsArray())
		{
			hl::json::Value arrMember(hl::json::kArrayType);
			arrMember.CopyFrom(valIt->value, jsonDoc.GetAllocator());
			int tmp_len = arrMember.Size() > num ? num : arrMember.Size(); 
			for(RS_U32 i = 0; i < tmp_len; i++)
			{
				
				if (arrMember[i].HasMember("RoiIndex"))
				{
					pRoipm[i].RoiIndex = arrMember[i]["RoiIndex"].GetInt();
				}
				if (arrMember[i].HasMember("RoiSwitch"))
				{
					pRoipm[i].RoiSwitch = arrMember[i]["RoiSwitch"].GetInt();
				}
				if (arrMember[i].HasMember("IsAbsQp"))
				{
					pRoipm[i].IsAbsQp = arrMember[i]["IsAbsQp"].GetInt();
				}
				if (arrMember[i].HasMember("ROILevel"))
				{
					pRoipm[i].ROILevel = arrMember[i]["ROILevel"].GetInt();
				}
				if (arrMember[i].HasMember("ROIBgFrameRate"))
				{
					pRoipm[i].ROIBgFrameRate = arrMember[i]["ROIBgFrameRate"].GetInt();
				}
				Getdata4json_Rect("Rect", jsonDoc, arrMember[i], &pRoipm[i].Rect);
		
			}
		}
		return true;
	}

	bool JsonparamBase::Add2roiPmMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					RoiParam_t *pRoipm, int num)
	{
		if(!pRoipm)
		{
			DEBUG("<%s>[%d] error data", __func__, __LINE__);
			return false;
		}
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value tarrVal(hl::json::kArrayType);
		for(int i=0; i<num; i++)
		{
			hl::json::Value tobjroi(hl::json::kObjectType);
			tobjroi.AddMember("RoiIndex", pRoipm[i].RoiIndex, jsonDoc.GetAllocator());
			tobjroi.AddMember("RoiSwitch", pRoipm[i].RoiSwitch, jsonDoc.GetAllocator());
			tobjroi.AddMember("IsAbsQp", pRoipm[i].IsAbsQp, jsonDoc.GetAllocator());
			tobjroi.AddMember("ROILevel", pRoipm[i].ROILevel, jsonDoc.GetAllocator());
			tobjroi.AddMember("ROIBgFrameRate", pRoipm[i].ROIBgFrameRate, jsonDoc.GetAllocator());
			Add2rectMember("Rect", jsonDoc, tobjroi, &pRoipm[i].Rect);
			
			tarrVal.PushBack(tobjroi, jsonDoc.GetAllocator());
		}
		jVal.AddMember(tNameVal, tarrVal, jsonDoc.GetAllocator());	
		return true;
	
	}

	bool JsonparamBase::Getdata4json_Rect(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					Rect_t *pRect)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsObject())
		{
			if (valIt->value.HasMember("X"))
			{
				pRect->X = valIt->value["X"].GetInt();
			}
			if (valIt->value.HasMember("Y"))
			{
				pRect->Y = valIt->value["Y"].GetInt();
			}
			if (valIt->value.HasMember("Width"))
			{
				pRect->Width = valIt->value["Width"].GetInt();
			}
			if (valIt->value.HasMember("Height"))
			{
				pRect->Height = valIt->value["Height"].GetInt();
			}
		}
		return true;
	}
					
	bool JsonparamBase::Add2rectMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					Rect_t *pRect)	
	{
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value objrect(hl::json::kObjectType);
		objrect.AddMember("X", pRect->X, jsonDoc.GetAllocator());
		objrect.AddMember("Y", pRect->Y, jsonDoc.GetAllocator());
		objrect.AddMember("Width", pRect->Width, jsonDoc.GetAllocator());
		objrect.AddMember("Height", pRect->Height, jsonDoc.GetAllocator());
		jVal.AddMember(tNameVal, objrect, jsonDoc.GetAllocator());

		return true;
	}

	bool JsonparamBase::Getdata4json_ptzLinkageInfo(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					PtzLinkage_t *pLinkage)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsObject())
		{
			if (valIt->value.HasMember("PtzLinkageName"))
			{
				pLinkage->PtzLinkageName = valIt->value["PtzLinkageName"].GetInt();
			}
			if (valIt->value.HasMember("PtzLinkageNum"))
			{
				pLinkage->PtzLinkageNum = valIt->value["PtzLinkageNum"].GetInt();
			}
			if (valIt->value.HasMember("PtzLinkageEnable"))
			{
				pLinkage->PtzLinkageEnable = valIt->value["PtzLinkageEnable"].GetInt();
			}
		}
		return true;
	}

	bool JsonparamBase::Add2PTZLinkageMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					PtzLinkage_t *pLinkage)
	{
        hl::json::Value tobjstm(hl::json::kObjectType);
        tobjstm.AddMember("PtzLinkageName", pLinkage->PtzLinkageName, jsonDoc.GetAllocator());
        tobjstm.AddMember("PtzLinkageNum", pLinkage->PtzLinkageNum, jsonDoc.GetAllocator());
        tobjstm.AddMember("PtzLinkageEnable", pLinkage->PtzLinkageEnable, jsonDoc.GetAllocator());

        hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
        jVal.AddMember(tNameVal, tobjstm, jsonDoc.GetAllocator());  
        
        return true;
    }

	bool JsonparamBase::Getdata4json_line(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					Line_t *pLien, int num)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsArray())
		{
			hl::json::Value arrMember(hl::json::kArrayType);
			arrMember.CopyFrom(valIt->value, jsonDoc.GetAllocator());
			int tmp_len = arrMember.Size() > num ? num : arrMember.Size(); 
			for(RS_U32 i = 0; i < tmp_len; i++)
			{
				if (arrMember[i].HasMember("StartX"))
				{
					pLien[i].StartX = arrMember[i]["StartX"].GetInt();
				}
				if (arrMember[i].HasMember("StartY"))
				{
					pLien[i].StartY = arrMember[i]["StartY"].GetInt();
				}
				if (arrMember[i].HasMember("EndX"))
				{
					pLien[i].EndX = arrMember[i]["EndX"].GetInt();
				}
				if (arrMember[i].HasMember("EndY"))
				{
					pLien[i].EndY = arrMember[i]["EndY"].GetInt();
				}
		
			}
		}
		return true;
	}

	bool JsonparamBase::Add2arrLinemember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					Line_t *pLien, int num)
	{
		if(!pLien)
		{
			DEBUG("<%s>[%d] error data", __func__, __LINE__);
			return false;
		}
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value tarrVal(hl::json::kArrayType);
		for(int i=0; i<num; i++)
		{
			hl::json::Value tobjline(hl::json::kObjectType);
			tobjline.AddMember("StartX", pLien[i].StartX, jsonDoc.GetAllocator());
			tobjline.AddMember("StartY", pLien[i].StartY, jsonDoc.GetAllocator());
			tobjline.AddMember("EndX", pLien[i].EndX, jsonDoc.GetAllocator());
			tobjline.AddMember("EndY", pLien[i].EndY, jsonDoc.GetAllocator());
			tarrVal.PushBack(tobjline, jsonDoc.GetAllocator());
		}
		jVal.AddMember(tNameVal, tarrVal, jsonDoc.GetAllocator());	
		
		return true;
	}

	bool JsonparamBase::Getdata4json_pointarr(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
				_point_t_ *ppoint, int num)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsArray())
		{
			hl::json::Value arrMember(hl::json::kArrayType);
			arrMember.CopyFrom(valIt->value, jsonDoc.GetAllocator());
			int tmp_len = arrMember.Size() > num ? num : arrMember.Size(); 
			for(RS_U32 i = 0; i < tmp_len; i++)
			{
				if (arrMember[i].HasMember("x"))
				{
					ppoint[i].x = arrMember[i]["x"].GetInt();
				}
				if (arrMember[i].HasMember("y"))
				{
					ppoint[i].y = arrMember[i]["y"].GetInt();
				}		
			}
		}
		return true;
	}
				
	bool JsonparamBase::Add2pointarrMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
				_point_t_ *ppoint, int num)
	{
		if(!ppoint)
		{
			DEBUG("<%s>[%d] error data", __func__, __LINE__);
			return false;
		}
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value tarrVal(hl::json::kArrayType);
		for(int i=0; i<num; i++)
		{
			hl::json::Value tobjval(hl::json::kObjectType);
			tobjval.AddMember("x", ppoint[i].x, jsonDoc.GetAllocator());
			tobjval.AddMember("y", ppoint[i].y, jsonDoc.GetAllocator());	
			
			tarrVal.PushBack(tobjval, jsonDoc.GetAllocator());
		}
		jVal.AddMember(tNameVal, tarrVal, jsonDoc.GetAllocator());	
		
		return true;
	}

	bool JsonparamBase::GetvalueData4json_Rect(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			Rect_t* setdata)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsObject())
		{
			if (valIt->value.HasMember("X"))
			{
				setdata->X = valIt->value["X"].GetInt();
			}
			if (valIt->value.HasMember("Y"))
			{
				setdata->Y = valIt->value["Y"].GetInt();
			}
			if (valIt->value.HasMember("Width"))
			{
				setdata->Width = valIt->value["Width"].GetInt();
			}
			if (valIt->value.HasMember("Height"))
			{
				setdata->Height = valIt->value["Height"].GetInt();
			}
		}
		
		return true;
	}
	
	bool JsonparamBase::AddvalueData2json_Rect(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
                Rect_t* setdata)
    {
        hl::json::Value tobjstm(hl::json::kObjectType);
        tobjstm.AddMember("X", setdata->X, jsonDoc.GetAllocator());
        tobjstm.AddMember("Y", setdata->Y, jsonDoc.GetAllocator());
        tobjstm.AddMember("Width", setdata->Width, jsonDoc.GetAllocator());
        tobjstm.AddMember("Height", setdata->Height, jsonDoc.GetAllocator());

        hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
        jVal.AddMember(tNameVal, tobjstm, jsonDoc.GetAllocator());  
        
        return true;
    }

	bool JsonparamBase::Getdata4json_double(const std::string& fName,  hl::json::Value& jVal, 
			RS_DOUBLE& setdata)
	{
		auto valIt = jVal.FindMember(fName);
        
		if(valIt != jVal.MemberEnd())
		{    
            if(valIt->value.IsDouble())
            {
                setdata = valIt->value.GetDouble();
                return true;
            }
            else if(valIt->value.IsInt())
            {
                setdata = valIt->value.GetInt();
                return true;
            }
        }

		DEBUG("Get field[%s] error!!!", fName.c_str());
		return false;
	}  

	bool JsonparamBase::AddDouble2Json(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
				RS_DOUBLE& dataVal)
	{
		hl::json::Value tobjstm(hl::json::kObjectType);
        tobjstm.SetDouble(dataVal);
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
        jVal.AddMember(tNameVal, tobjstm, jsonDoc.GetAllocator());  

		return true;
	}
/*********************	JsonparamBase end *****************/

/*********************	JsondataString start *****************/
	bool JsondataString::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		hl::json::document tdoc;

		jsonVal.SetObject();
		if(GetJsonString().size()>0)
		{
			tdoc.Parse(GetJsonString().c_str());
		}
		else
		{
			tdoc.Parse("{}");
		}
		
		if(tdoc.HasParseError())
		{
			DEBUG("Parse error(%s): (%d:%d)%s", GetJsonString().c_str(),
				tdoc.GetParseError(), (int)tdoc.GetErrorOffset(), 
				rapidjson::GetParseError_En(tdoc.GetParseError()));
			return false;
		}

		jsonVal.CopyFrom(tdoc, jsonDoc.GetAllocator());
		return true;
	}

	bool JsondataString::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		std::string jsonVal;

		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
		auto tit = jsonDoc.FindMember(tTypeName);
		if(tit != jsonDoc.MemberEnd() && tit->value.IsObject())
		{
			hl::json::Value& tval = jsonDoc[tTypeName];

			rapidjson::StringBuffer buffer;
	        rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
	        tval.Accept(writer);
			
			jsonVal = buffer.GetString();
			SetJsonString(jsonVal);
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
	}
/*********************	JsondataString end *****************/
#if 0
/*********************	EmailParam_Data start *****************/
	EmailParam_Data::EmailParam_Data():JsonparamBase(TYPE_NETWORK_EMAIL) {}
/*********************	EmailParam_Data end *****************/

/*********************	RecGeneralParam_Data start *****************/
	RecGeneralParam_Data::RecGeneralParam_Data():JsonparamBase(TYPE_RECORD_GENERAL) {}
/*********************	RecGeneralParam_Data end *****************/
#endif

/*********************	SaveJParmStrBuf start*************/
	SaveJParmStrBuf::SaveJParmStrBuf(const std::string jsonParm)
	{
		_crc = 0;
		_buf = NULL;
		_org_len = 0;
		_comp_len = 0;
		_compress(jsonParm);
	}

	SaveJParmStrBuf::SaveJParmStrBuf(const   unsigned char* c_jsonParm, unsigned int len)
	{
		_crc = 0;
		_buf = NULL;
		_org_len = 0;
		_comp_len = 0;
		_compress(c_jsonParm, len);
	}

	SaveJParmStrBuf::~SaveJParmStrBuf()
	{
		if(_buf != NULL)
		{
			delete[] _buf;
		}
	}

	bool SaveJParmStrBuf::_compress(const std::string jsonParm)
	{
		if(0 != jsonParm.size())
		{	
			_org_len = jsonParm.size();
			_comp_len = _org_len;
			_buf = new unsigned char[_comp_len];
			if(compress(_buf, &_comp_len, (RS_U8 *)jsonParm.data(), jsonParm.size()))
			{
				DEBUG("param compress error ...");
				return false;
			}
		}
		else
		{
			DEBUG("param compress error ...");
			return false;
		}
		
		return true;
	}

	bool SaveJParmStrBuf::_compress(const  unsigned char* c_jsonParm, unsigned int len)
	{
		if(0 != len && c_jsonParm)
		{	
			_org_len = len;
			_comp_len = _org_len;
			_buf = new unsigned char[_comp_len];
			if(compress(_buf, &_comp_len, (RS_U8 *)c_jsonParm, len))
			{
				DEBUG("param compress error ...");
				return false;
			}
		}
		else
		{
			DEBUG("param compress error ...");
			return false;
		}
		
		return true;
	}
/*********************	SaveJParmStrBuf end*************/

/*********************	JsonParamArea start*************/
	JsonParamArea::JsonParamArea(JParamAreaType_E arType, const std::string& artypeName,
					const IpcJsonParamSet& paramSet):_arType(arType), _parmAreaName(artypeName),
					_jsonAreaKeyName("areaParmName")
	{
		_paramSet = paramSet;
		_paramMap.clear();
		_ptrJsonParm = NULL;
	}
					
	JsonParamArea::~JsonParamArea()
	{
	}
	
	bool JsonParamArea::SetStringJsonParam(const std::string& strJsonPam)
	{
		if(strJsonPam.size() == 0)
		{
			return false;
		}
		
		if(NULL != _ptrJsonParm)	
		{
			delete _ptrJsonParm;
		}
		_ptrJsonParm = new SaveJParmStrBuf(strJsonPam);
		return true;
	}

	bool JsonParamArea::SetStringJsonParam(const unsigned      char* c_JsonPam, unsigned int len)
	{
		if(!c_JsonPam || len < 1)
		{
			return false;
		}
		
		if(NULL != _ptrJsonParm)	
		{
			delete _ptrJsonParm;
		}
		_ptrJsonParm = new SaveJParmStrBuf(c_JsonPam, len);
		return true;
	}
	
	bool JsonParamArea::LoadJsonParm2Struct(const std::string& jsonParm)
	{
		return LoadJsonParm2Struct(jsonParm.c_str());
	}

	bool JsonParamArea::LoadJsonParm2Struct(const char* c_jsonParm)
	{
		hl::json::document tmaindoc;

		if(c_jsonParm && strlen(c_jsonParm) != 0)
		{
			tmaindoc.Parse(c_jsonParm);	
			if(tmaindoc.HasParseError())
			{
				DEBUG("Parse error(%s): (%d:%d)%s", c_jsonParm,
					tmaindoc.GetParseError(), (int)tmaindoc.GetErrorOffset(), 
					rapidjson::GetParseError_En(tmaindoc.GetParseError()));
				return false;
			}

			if(true == _buildAllParams4Jdoc(tmaindoc))
			{
				return true;
			}			
		}
		else
		{
			//load defalut value;
			DEBUG("LoadJsonParm2Struct [%s] default all params!!!",_parmAreaName.c_str());
			if(true == _loadDefault2Struct())
			{
				return true;
			}
		}

		return false;
	}

	bool JsonParamArea::StrucData2StrJson(std::string areaName, std::string& strJson)
	{
		IpcJsonParmMap::iterator it;
		hl::json::document tdoc;
		hl::json::Value tareaKeyNameVal(_jsonAreaKeyName.c_str(), tdoc.GetAllocator());
		tdoc.AddMember(tareaKeyNameVal, areaName, tdoc.GetAllocator());
		
		for(it=_paramMap.begin();it!=_paramMap.end();++it)
		{
			bool ret = false;
			hl::json::Value tVal;
			std::string tTypeName;
			tTypeName = IpcJParmManage::Instance().GetParmStructName(it->first);

			ret = it->second->ToJsonObject(tdoc, tVal);
			if(false == ret)
			{
				DEBUG("ToJsonObject called failure: paramType(%s)", 
						tTypeName.c_str());
				continue;
			}

			hl::json::Value tstrNameVal(tTypeName.c_str(), tdoc.GetAllocator());
			tdoc.AddMember(tstrNameVal, tVal, tdoc.GetAllocator());
		}

		rapidjson::StringBuffer buffer;
        rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
        tdoc.Accept(writer);
		strJson = buffer.GetString();
		return true;
	}

	void JsonParamArea::GetBaseParamStructData(unsigned int pmType , void *param, int opertype)
	{
		IpcJsonParmMap::iterator it_param;
		it_param = _paramMap.find(pmType);
		if(it_param!= _paramMap.end())
		{
			if(opertype == 0)
			{
				it_param->second->GetParamStructDefaultData(param);
			}
			else
			{
				it_param->second->GetParamStructData(param);
			}
		}
	}

	void JsonParamArea::SetBaseParamStructData(unsigned int pmType , void *param, unsigned char indexbit)
	{
		JsonparamBase * jsbasePtr = NULL;
		IpcJsonParmMap::iterator it_param;
		it_param = _paramMap.find(pmType);
		if(it_param!= _paramMap.end())
		{
			jsbasePtr = it_param->second;
			if(jsbasePtr->GetParamDataIsArray() && indexbit != 0)
			{
				//qiujunbin
				jsbasePtr->SetParamStructData(param, indexbit);
				if(false == jsbasePtr->ValidateParam())
				{
					DEBUG(" (%s) exists invalid param!!!",
							IpcJParmManage::Instance().GetParmStructName(pmType).c_str());
				}
			}
			else{
				jsbasePtr->SetParamStructData(param);
				if(false == jsbasePtr->ValidateParam())
				{
					DEBUG(" (%s) exists invalid param!!!",
							IpcJParmManage::Instance().GetParmStructName(pmType).c_str());
				}
			}
		}
	}

	unsigned int JsonParamArea::GetBaseParamStructSize(unsigned int pmType)
	{
		IpcJsonParmMap::iterator it_param;
		it_param = _paramMap.find(pmType);
		if(it_param!= _paramMap.end())
		{
			return it_param->second->GetStructSize();
		}
		return 0;
	}

	void JsonParamArea::DefaultBaseParamStructData(unsigned int pmType)
	{
		auto it_param = _paramMap.find(pmType);
		if(it_param!= _paramMap.end())
		{
			JsonparamBase* jsbasePtr = it_param->second;
			jsbasePtr->SetDefaultParam();
			if(false == jsbasePtr->ValidateParam())
			{
				DEBUG(" (%s) exists invalid param!!!",
						IpcJParmManage::Instance().GetParmStructName(pmType).c_str());
			}
			#ifdef _SUPPORT_CUSTOM_CONFIG_
			const CustomDefParam_t* pstCustomDefparam = CustomConfig::Instance()->getCustomDefParam();
			jsbasePtr->SetDefaultCustomerParam(pstCustomDefparam);
			if(false == jsbasePtr->ValidateCustomerParam(pstCustomDefparam))
			{
				DEBUG(" (%s) exists customer invalid param!!!",
						IpcJParmManage::Instance().GetParmStructName(pmType).c_str());
			}
			#endif
		}
	}
	
	void JsonParamArea::DefaultBaseParamStructData(unsigned int pmType, unsigned char chn)
	{
		auto it_param = _paramMap.find(pmType);
		if(it_param!= _paramMap.end())
		{
			JsonparamBase* jsbasePtr = it_param->second;
			jsbasePtr->SetDefaultParam(chn);
			if(false == jsbasePtr->ValidateParam())
			{
				DEBUG(" (%s) exists invalid param!!!",
						IpcJParmManage::Instance().GetParmStructName(pmType).c_str());
			}
			#ifdef _SUPPORT_CUSTOM_CONFIG_
			const CustomDefParam_t* pstCustomDefparam = CustomConfig::Instance()->getCustomDefParam();
			jsbasePtr->SetDefaultCustomerParam(pstCustomDefparam, chn);
			if(false == jsbasePtr->ValidateCustomerParam(pstCustomDefparam))
			{
				DEBUG(" (%s) exists customer invalid param!!!",
						IpcJParmManage::Instance().GetParmStructName(pmType).c_str());
			}
			#endif
		}
	}
	
	void JsonParamArea::ValidateAreaParam()
	{
		for(auto it_param = _paramMap.begin(); it_param != _paramMap.end(); ++it_param)
		{
			JsonparamBase * jsbasePtr = it_param->second;
			if(jsbasePtr != NULL)
			{
				if(false == jsbasePtr->ValidateParam())
				{
					DEBUG(" (%s) exists invalid param!!!",
							IpcJParmManage::Instance().GetParmStructName(it_param->first).c_str());
				}
			}
		}
	}
#if 0
	bool JsonParamArea::CompressJsonAreaParm(RSVector<char> &comprParam, unsigned long &comprLen)
	{
	
		if(0 != _strJsonParm.size())
		{	
			comprLen = ALIGN_UP(_strJsonParm.size(), 64);
			comprParam.resize(comprLen);
			if(compress((RS_U8 *)comprParam.data(), &comprLen, (RS_U8 *)_strJsonParm.data(), _strJsonParm.size()))
			{
				DEBUG("param compress error ...");
				return false;
			}
		}
		else
		{
			DEBUG("param compress error ...");
			return false;
		}
	
		return true;
	}
#endif

	bool JsonParamArea::_loadDefault2Struct()
	{
		for(auto it = _paramSet.begin(); it != _paramSet.end(); ++it)
		{
			JsonparamBase *pbase = NULL;
			int ttype = *it;
			pbase = _newParams2Type(ttype);
			if(NULL == pbase)
			{
				DEBUG("NewParams2Type (%s) called failure!!!", 
						IpcJParmManage::Instance().GetParmStructName(ttype).c_str());
				continue;
			}
			
			IpcJParmManage::Instance().AddNeedDefaultParamType(ttype);
			_addJsonstruct2Map(ttype, pbase);
		}
		
		return true;
	}

	bool JsonParamArea::_buildAllParams4Jdoc(hl::json::document& mainDoc)
	{
		std::string temp_str;
		
		if(0 == _paramSet.size())
		{
			DEBUG("build json param failed [areaId=%d, %s]: _paramSet.size()=0!!!", 
					_arType, _parmAreaName.c_str());
			return false;
		}

		if(false == JsonparamBase::Getdata4json_string(_jsonAreaKeyName, mainDoc, temp_str))
		{
			DEBUG("Get [%s] value failure!!!", _jsonAreaKeyName.c_str());
			return false;
		}

		if(false == IpcJParmManage::Instance().ChkAreaPNameExsit(temp_str))
		{
			DEBUG("ChkAreaPNameExsit %s:%s not exsit!!!", _jsonAreaKeyName.c_str(), temp_str.c_str());
			return false;
		}

		for(auto it = _paramSet.begin(); it != _paramSet.end(); ++it)
		{
			JsonparamBase *pbase = NULL;
			int ttype = *it;
			
			pbase = _newParams2Type(ttype);
			if(NULL == pbase)
			{
				DEBUG("NewParams2Type (%s) called failure!!!", 
						IpcJParmManage::Instance().GetParmStructName(ttype).c_str());
				continue;
			}
			
			if(false == pbase->Parsedata2struct(mainDoc))
			{
				IpcJParmManage::Instance().AddNeedDefaultParamType(ttype);
				DEBUG("Parsedata2struct (%s) called failure!!!",
						IpcJParmManage::Instance().GetParmStructName(ttype).c_str());
			}
			
			_addJsonstruct2Map(ttype, pbase);
		}
		return true;
	}
	
	JsonparamBase* JsonParamArea::_newParams2Type(unsigned int pmType)
	{
		JsonparamBase *pbase = NULL;
		JsonParamType_E enumType = (JsonParamType_E)pmType;
		
		switch(enumType)
		{
			case TYPE_SYSTEM_GENERAL:
				{
					SysGeneralParam_Data *psys = new SysGeneralParam_Data();
					pbase = static_cast<JsonparamBase *>(psys);
				}
				break;
			case TYPE_SYSTEM_NTP:
				{
					NtpParam_Data *pntp = new NtpParam_Data();
					pbase = static_cast<JsonparamBase *>(pntp);
				}
				break;
			case TYPE_SYSTEM_DST:
				{
					DstParam_Data *pdst = new DstParam_Data();
					pbase = static_cast<JsonparamBase *>(pdst);
				}
				break;
			case TYPE_SYSTEM_CAMERA:
				{
					CameraParam_Data *pcamera = new CameraParam_Data();
					pbase = static_cast<JsonparamBase *>(pcamera);
				}
				break;
			case TYPE_SYSTEM_CAMERA_NIGHT:
				{
					CameraParam_Night *pcamera_night = new CameraParam_Night();
					pbase = static_cast<JsonparamBase *>(pcamera_night);
				}
				break;
			case TYPE_SYSTEM_USER:
				{
					UserParam_Data *puser = new UserParam_Data();
					pbase = static_cast<JsonparamBase *>(puser);
				}
				break;
			case TYPE_AUTOFOCUS_INFO:
				{
					AutoFocusInfo_Data *pautoF = new AutoFocusInfo_Data();
					pbase = static_cast<JsonparamBase *>(pautoF);
				}
				break;
			case TYPE_NETWORK_GRNERAL:
				{
					NetGeneralParam_Data *pnetgen = new NetGeneralParam_Data();
					pbase = static_cast<JsonparamBase *>(pnetgen);	
				}
				break;
			case TYPE_NETWORK_3G:
				{
					Net3GParam_Data *p3g = new Net3GParam_Data();
					pbase = static_cast<JsonparamBase *>(p3g);	
				}
				break;
			case TYPE_NETWORK_PLATFORM:
				{
					PlatformParam_Data *pplatm = new PlatformParam_Data();
					pbase = static_cast<JsonparamBase *>(pplatm);	
				}
				break;
			case TYPE_NETWORK_DDNS:
				{
					DdnsParam_Data *pnetddns = new DdnsParam_Data();
					pbase = static_cast<JsonparamBase *>(pnetddns);	
				}
				break;
			case TYPE_NETWORK_RTSP:
				{
					RtspParam_Data *pnetrtsp = new RtspParam_Data();
					pbase = static_cast<JsonparamBase *>(pnetrtsp);	
				}
				break;
			case TYPE_NETWORK_P2P:
				{
					P2PParam_Data *pnetp2p = new P2PParam_Data();
					pbase = static_cast<JsonparamBase *>(pnetp2p);	
				}
				break;
			case TYPE_NETWORK_FTPUPGRADE:
				{
					FtpUpgradeParam_Data *pnetftpup = new FtpUpgradeParam_Data();
					pbase = static_cast<JsonparamBase *>(pnetftpup);
				}
				break;
			case TYPE_NETWORK_PUSH:
				{
					PushInfoParam_Data *pnetpush = new PushInfoParam_Data();
					pbase = static_cast<JsonparamBase *>(pnetpush);
				}
				break;
			case TYPE_NETWORK_IPV6:
				{
					Ipv6setting_Data *pnetipv6 = new Ipv6setting_Data();
					pbase = static_cast<JsonparamBase *>(pnetipv6);
				}
				break;
			case TYPE_NETWORK_ONVIF:
				{
					OnvifParam_Data *pnetonvif = new OnvifParam_Data();
					pbase = static_cast<JsonparamBase *>(pnetonvif);
				}
				break;
			case TYPE_NETWORK_IPEYE:
				{
					IpeyeParam_Data *pnetipeyes = new IpeyeParam_Data();
					pbase = static_cast<JsonparamBase *>(pnetipeyes);
				}
				break;
			case TYPE_NETWORK_SNMP:
				{
					SnmpParam_Data *pnetsnmp = new SnmpParam_Data();
					pbase = static_cast<JsonparamBase *>(pnetsnmp);
				}
				break;
			case TYPE_NETWORK_VVPUSH:
				{
					VVPushSubscripParam_Data *pnetvvpush = new VVPushSubscripParam_Data();
					pbase = static_cast<JsonparamBase *>(pnetvvpush);
				}
				break;
			case TYPE_NETWORK_HTTPS:
				{
					HttpsParam_Data *pnethttps = new HttpsParam_Data();
					pbase = static_cast<JsonparamBase *>(pnethttps);
				}
				break;
			case TYPE_NETWORK_HTTPS_FILE:
				{
					HttpsFileParam_Data *pnethttpsfile = new HttpsFileParam_Data();
					pbase = static_cast<JsonparamBase *>(pnethttpsfile);
				}
				break;
			case TYPE_NETWORK_EMAIL_NEW:
				{
					NewEmailParam_Data *pnetemail = new NewEmailParam_Data();
					pbase = static_cast<JsonparamBase *>(pnetemail);
				}
				break;
			case TYPE_NETWORK_FTP_NEW:
				{
					NewFtpParam_Data *pnetftp = new NewFtpParam_Data();
					pbase = static_cast<JsonparamBase *>(pnetftp);
				}
				break;
			case TYPE_NETWORK_IPFILTER_NEW:
				{
					NewIPFilterParam_Data *pnetfilt = new NewIPFilterParam_Data();
					pbase = static_cast<JsonparamBase *>(pnetfilt);	
				}
				break;
			case TYPE_NETWORK_MULTICAST:
				{
					MulticastParam_Data *pnetmulti = new MulticastParam_Data();
					pbase = static_cast<JsonparamBase *>(pnetmulti);
				}
				break;
			case TYPE_NETWORK_WIFI_NEW:
				{
					NewWifiParam_Data *pnetwifi = new NewWifiParam_Data();
					pbase = static_cast<JsonparamBase *>(pnetwifi);
				}
				break;
			case TYPE_NETWORK_MOBILE:
				{
					MobileParam_Data *pmbpm = new MobileParam_Data();
					pbase = static_cast<JsonparamBase *>(pmbpm);
				}
				break;
			case TYPE_NETWORK_CLOUD:
				{
					CloudStorageParam_Data *pcldstg = new CloudStorageParam_Data();
					pbase = static_cast<JsonparamBase *>(pcldstg);	
				}
				break;
			case TYPE_RECORD_GENERAL:
				{
					RecGeneralParam_Data *precgen = new RecGeneralParam_Data();
					pbase = static_cast<JsonparamBase *>(precgen);	
				}
				break;
			case TYPE_RECORD_COLOR:
				{
					ColorParam_Data *preccol = new ColorParam_Data();
					pbase = static_cast<JsonparamBase *>(preccol);	
				}
				break;
			case TYPE_BLACKWHITE_COLOR:
				{
					ColorParam_BlackWhite *preccolBW = new ColorParam_BlackWhite();
					pbase = static_cast<JsonparamBase *>(preccolBW);	
				}
				break;
			case TYPE_RECORD_VOLUME:
				{
					VolumeParam_Data *precvol = new VolumeParam_Data();
					pbase = static_cast<JsonparamBase *>(precvol);	
				}
				break;
			case TYPE_RECORD_CAPTURE:
				{
					CaptureParam_Data *preccap = new CaptureParam_Data();
					pbase = static_cast<JsonparamBase *>(preccap);	
				}
				break;
			case TYPE_STREAM_MAIN:
				{
					MainStreamParam_Data *pmainstraem = new MainStreamParam_Data();
					pbase = static_cast<JsonparamBase *>(pmainstraem);
				}
				break;
			case TYPE_STREAM_ALARM:
				{
					AlarmStreamParam_Data *palarmstraem = new AlarmStreamParam_Data();
					pbase = static_cast<JsonparamBase *>(palarmstraem);
				}
				break;
			case TYPE_STREAM_SUB:
				{
					SubStreamParam_Data *psubstraem = new SubStreamParam_Data();
					pbase = static_cast<JsonparamBase *>(psubstraem);
				}
				break;
			case TYPE_STREAM_MOBILE:
				{
					MobileStreamParam_Data *pmobilestraem = new MobileStreamParam_Data();
					pbase = static_cast<JsonparamBase *>(pmobilestraem);
				}
				break;
			case TYPE_STREAM_FOURTH:
				{
					FourthStreamParam_Data *pfourthstraem = new FourthStreamParam_Data();
					pbase = static_cast<JsonparamBase *>(pfourthstraem);
				}
				break;
			case TYPE_STREAM_AREA:
				{
					CutAreaStream_Data *pcutstraem = new CutAreaStream_Data();
					pbase = static_cast<JsonparamBase *>(pcutstraem);
				}
				break;
			case TYPE_ALARM_IO:
				{
					IOParam_Data *pioalarm = new IOParam_Data();
					pbase = static_cast<JsonparamBase *>(pioalarm);
				}
				break;
			case TYPE_ALARM_EVENT:
				{
					EventMotionParam_Data *peventmotion = new EventMotionParam_Data();
					pbase = static_cast<JsonparamBase *>(peventmotion);
				}
				break;
			case TYPE_ALARM_MOTION:
				{
					MotionParam_Data *pmoiton = new MotionParam_Data();
					pbase = static_cast<JsonparamBase *>(pmoiton);
				}
				break;
			case TYPE_ALARM_NET:
				{
					NetAbnormalParam_Data *pnet = new NetAbnormalParam_Data();
					pbase = static_cast<JsonparamBase *>(pnet);
				}
				break;
			case TYPE_ALARM_OD:
				{
					ODParam_Data *pod = new ODParam_Data();
					pbase = static_cast<JsonparamBase *>(pod);
				}
				break;
			case TYPE_ALARM_PIR_MOTION:
				{
					MotionPirParam_Data *ppirmotion = new MotionPirParam_Data();
					pbase = static_cast<JsonparamBase *>(ppirmotion);
				}
				break;
			case TYPE_SOUND_DETECTION:
				{
					SoundDetectionParam_Data *psd = new SoundDetectionParam_Data();
					pbase = static_cast<JsonparamBase *>(psd);
				}
				break;
			#ifdef _SUPPORT_INT_V3_
			case TYPE_ALARM_PEA_LINE:
				{
					PerimeterLineParam_Data *plcdalarm = new PerimeterLineParam_Data();
					pbase = static_cast<JsonparamBase *>(plcdalarm);
				}
				break;
			case TYPE_ALARM_PEA_PERIMETER:
				{
					PerimeterParam_Data *ppidalarm = new PerimeterParam_Data();
					pbase = static_cast<JsonparamBase *>(ppidalarm);
				}
				break;
			case TYPE_ALARM_OSC:
				{
					OscParam_t_Data *psod = new OscParam_t_Data();
					pbase = static_cast<JsonparamBase *>(psod);
				}
				break;
			case TYPE_ALARM_PD:
				{
					PDAlarmParam_Data *ppd = new PDAlarmParam_Data();
					pbase = static_cast<JsonparamBase *>(ppd);
				}
				break;
			case TYPE_ALARM_FD:
				{
					FDAlarmParam_Data *pfd = new FDAlarmParam_Data();
					pbase = static_cast<JsonparamBase *>(pfd);
				}
				break;
			case TYPE_ALARM_CC:
				{
					CCAlarmParam_Data *pcc = new CCAlarmParam_Data();
					pbase = static_cast<JsonparamBase *>(pcc);
				}
				break;
			case TYPE_ALARM_HEATMAP:
				{
					HeatMapParam_Data *phm = new HeatMapParam_Data();
					pbase = static_cast<JsonparamBase *>(phm);
				}
				break;
			case TYPE_ALARM_CROWDAREA:
				{
					CDParam_Dara *pcd = new CDParam_Dara();
					pbase = static_cast<JsonparamBase *>(pcd);
				}
				break;
			case TYPE_ALARM_CROWDQUE:
				{
					QDParam_Dara *pqd = new QDParam_Dara();
					pbase = static_cast<JsonparamBase *>(pqd);
				}
				break;
			case TYPE_ALARM_LPD:
				{
					LPDParam_Data *plpd = new LPDParam_Data();
					pbase = static_cast<JsonparamBase *>(plpd);
				}
				break;
			case TYPE_ALARM_RSD:
				{
					RSDParam_Data *prsd = new RSDParam_Data();
					pbase = static_cast<JsonparamBase *>(prsd);
				}
				break;
			case TYPE_AIFUNC_SCHEDULE:
				{
					AIFuncSchedParam_Data *paisch = new AIFuncSchedParam_Data();
					pbase = static_cast<JsonparamBase *>(paisch);
				}
				break;
			case TYPE_AIFACEATD:
				{
					Aifaceatd_Data *pai = new Aifaceatd_Data;
					pbase = static_cast<JsonparamBase*>(pai);
				}
				break;
			case TYPE_AIFACEATT:
				{
					FaceAttribute_Data *pfaceattr = new FaceAttribute_Data;
					pbase = static_cast<JsonparamBase *>(pfaceattr);
				}
				break;
			case TYPE_ALARM_INTRUSION:
				{
					IntrusionParam_Data *pfaceattr = new IntrusionParam_Data;
					pbase = static_cast<JsonparamBase *>(pfaceattr);
				}
				break;
			case TYPE_ALARM_REGIONENTRANCE:
				{
					RegionEntranceParam_Data *pfaceattr = new RegionEntranceParam_Data;
					pbase = static_cast<JsonparamBase *>(pfaceattr);
				}
				break;
			case TYPE_ALARM_REGIONEXITING:
				{
					RegionExitingParam_Data *pfaceattr = new RegionExitingParam_Data;
					pbase = static_cast<JsonparamBase *>(pfaceattr);
				}
				break;
			case TYPE_ALARM_MULTITYPE:
				{
					MultiTypeRecParam_t_Data *pmtr = new MultiTypeRecParam_t_Data;
					pbase = static_cast<JsonparamBase *>(pmtr);
				}
				break;
			#endif
			case TYPE_STORAGE_DEVICE:
				{
					StorageDevParam_Data *pstorage = new StorageDevParam_Data();
					pbase = static_cast<JsonparamBase *>(pstorage);
				}
				break;
			case TYPE_PTZ_SETING:
				{
					Ptz_Set_Data *pptz = new Ptz_Set_Data();
					pbase = static_cast<JsonparamBase *>(pptz);
				}
				break;
			case TYPE_PRESET_INFO_PARAM:
				{
					PresetInfoParam_Data *ppreset = new PresetInfoParam_Data();
					pbase = static_cast<JsonparamBase *>(ppreset);
				}
				break;
			case TYPE_FISHEYE_SET:
				{
					FishEyeParam_Data *pfisheye = new FishEyeParam_Data();
					pbase = static_cast<JsonparamBase *>(pfisheye);
				}
				break;
			case TYPE_FLOODLIGHT_PARAM:
				{
					FloodLightParam_Data *pfloodlight = new FloodLightParam_Data();
					pbase = static_cast<JsonparamBase *>(pfloodlight );
				}
				break;
			#ifdef _SUPPORT_CLOUDSTORAGE_
			case TYPE_NETWORK_CLOUD_NEW:
				{
					NewCloudStorage_Data *pnewcloud = new NewCloudStorage_Data();
					pbase = static_cast<JsonparamBase *>(pnewcloud);
				}
				break;
			#endif
			#ifdef _SUPPORT_URMETHTTP_
			case TYPE_NETWORK_URMETHTTP:
				{
					UrmetHttpParam_Data *purmet = new UrmetHttpParam_Data();
					pbase = static_cast<JsonparamBase *>(purmet);
				}
				break;
			#endif
			#ifdef  _SUPPORT_NETHDD_
			case TYPE_NAS_DEVICE:
				{
					NASDeviceInfo_Data *pnas = new NASDeviceInfo_Data();
					pbase = static_cast<JsonparamBase *>(pnas);
				}
				break;
			#endif
			#ifdef __RS_DOME__
			case TYPE_PTZ_SCHEDULE_SET:
				{
					PtzScheduleSet_Data *pptzsch = new PtzScheduleSet_Data();
					pbase = static_cast<JsonparamBase *>(pptzsch);
				}
				break;
			case TYPE_HK_PTZ_INFO:
				{
					PTZ_INFO_Data *pptzinfo = new PTZ_INFO_Data();
					pbase = static_cast<JsonparamBase *>(pptzinfo);
				}
				break;
			case TYPE_PTZ:
				{
					DomeParam_Data *pptz = new DomeParam_Data();
					pbase = static_cast<JsonparamBase *>(pptz);
				}
				break;
			#endif
			case TYPE_CUSTOM_RECORD:
				{
					CustomRecordParm_Data *pcustomrec = new CustomRecordParm_Data();
					pbase = static_cast<JsonparamBase *>(pcustomrec);
				}
				break;
			case TYPE_LIVE_GENERAL:
				{
					LiveGeneralParam_Data *pLiveGeneral = new LiveGeneralParam_Data();
					pbase = static_cast<JsonparamBase *>(pLiveGeneral);	
				}
				break;
            case TYPE_LIVE_OSD:
				{
					LiveOSDParam_Data *pliveOsd = new LiveOSDParam_Data();
					pbase = static_cast<JsonparamBase *>(pliveOsd);	
				}
				break;

            case TYPE_LIVE_COVER:
				{
					CoverParam_Data *pLiveCoverPm = new CoverParam_Data();
					pbase = static_cast<JsonparamBase *>(pLiveCoverPm);	
				}
				break;
            case TYPE_LIVE_INT_MANAGE:
				{
					IntManageParam_Data *pLiveIntManagePm = new IntManageParam_Data();
					pbase = static_cast<JsonparamBase *>(pLiveIntManagePm);	
				}
				break;
            case TYPE_PREVIEW_CTRL:
    			{
    				PreviewCtrl_Data *pLivePreviewCtrlPm = new PreviewCtrl_Data();
    				pbase = static_cast<JsonparamBase *>(pLivePreviewCtrlPm);	
    			}
    			break;
			case TYPE_MOBILEINFO:
				{
					MobileInfo_Data *pmb = new MobileInfo_Data;
					pbase = static_cast<JsonparamBase*>(pmb);
				}
				break;
			case TYPE_PEEKLIOCFG:
				{
					PeekLioCfg_Data *ppk = new PeekLioCfg_Data;
					pbase = static_cast<JsonparamBase*>(ppk);
				}
				break;
			case TYPE_USERLOGININFO:
				{
					UserInfo_Data *puserlogin = new UserInfo_Data();
					pbase = static_cast<JsonparamBase *>(puserlogin);
				}
				break;
			case TYPE_PUSHMSGPARAM:
				{
					PushMsgParam_Data *ppushpm = new PushMsgParam_Data();
					pbase = static_cast<JsonparamBase *>(ppushpm);
				}
				break;
			case TYPE_DETERRENCEPARAM:
				{
					DeterrenceParam_Data* pdete = new DeterrenceParam_Data();
					pbase = static_cast<JsonparamBase *>(pdete);
				}
				break;
			case TYPE_RECOVERPWD:
				{
					RecoverPwd_Data *precopwd = new RecoverPwd_Data;
					pbase = static_cast<JsonparamBase*>(precopwd);
				}
				break;
			#ifdef _SUPPORT_NETWORK_IEEE8021X_
			case TYPE_IEEE8021X:
				{
					NEW_IEEE8021XParam_Data *pieee8021x = new NEW_IEEE8021XParam_Data();
					pbase = static_cast<JsonparamBase*>(pieee8021x);
				}
				break;
			#endif
			#ifdef _SUPPORT_RTMP_
			case TYPE_NETWORK_RTMP:
				{
					NEW_RTMPParam_Data *prtmp = new NEW_RTMPParam_Data();
					pbase = static_cast<JsonparamBase*>(prtmp);
				}
				break;
			#endif
            case TYPE_LOGBLOCK:
				{
					LogBlockHead_Data* plogblock = new LogBlockHead_Data();
					pbase = static_cast<JsonparamBase *>(plogblock);
				}
				break;
            #ifdef _SUPPORT_NETWORK_GB28181_            
            case TYPE_GB28181:
                {
                    NEW_GB28181_Data* pgb28181 = new NEW_GB28181_Data();
                    pbase = static_cast<JsonparamBase *>(pgb28181);
                }
                break;
            #endif
            case TYPE_NETWORK_P2PSERVER:
				{
					P2PServerParam_Data *pserverp2p = new P2PServerParam_Data();
					pbase = static_cast<JsonparamBase *>(pserverp2p);	
				}
				break;
			case TYPE_LOG_COLLECT:
				{
                    LogcollectParam_Data* pLogcollect = new LogcollectParam_Data();
                    pbase = static_cast<JsonparamBase *>(pLogcollect);
                }
                break;
			#ifdef _SUPPORT_THERMAL_
			case TYPE_SYSTEM_TEMR_CAMERA:
				{
                    ThermalCameraParam_Data* pThermalCamera = new ThermalCameraParam_Data();
                    pbase = static_cast<JsonparamBase *>(pThermalCamera);
                }
                break;
			case TYPE_ALARM_FIRE:
				{
                    FireDetectionParam_Data* pFirePm = new FireDetectionParam_Data();
                    pbase = static_cast<JsonparamBase *>(pFirePm);
                }
                break;
			case TYPE_ALARM_MEASURE:
				{
                    MeasureParam_Data* pMeasureParam = new MeasureParam_Data();
                    pbase = static_cast<JsonparamBase *>(pMeasureParam);
                }
                break;
			#endif
			#ifdef _SUPPORT_RS_CLOUD_
			case TYPE_CONSUMERINFO_PARAM:
				{
                    CONSUMERINFO_PARAM_Data* pConsumerInfo= new CONSUMERINFO_PARAM_Data();
                    pbase = static_cast<JsonparamBase *>(pConsumerInfo);
                }
                break;
			#endif
			case TYPE_SCHEDULE_TEMPLATE:
				{
					ScheduleTemplate_Data* pScheduleTemplate = new ScheduleTemplate_Data();
					pbase = static_cast<JsonparamBase *>(pScheduleTemplate);
				}
				break;
			case TYPE_ALARM_COMBINED:
				{
					CombinedAlarmParam_Data* pCombinedAlarmParam = new CombinedAlarmParam_Data();
					pbase = static_cast<JsonparamBase *>(pCombinedAlarmParam);
				}
				break;
			case TYPE_MOBILE_PUSH:
				{
					MobilePush_Data* pmobilePushParam = new MobilePush_Data();
					pbase = static_cast<JsonparamBase *>(pmobilePushParam);
				}
				break;
			case TYPE_BABYMODE:
				{
					BabyModeParam_Data* pBabyModeParam = new BabyModeParam_Data();
					pbase = static_cast<JsonparamBase *>(pBabyModeParam);
				}
				break;
			case TYPE_LEDSTATUS:
				{
					LedStatusParam_Data* pLedStatusParam = new LedStatusParam_Data();
					pbase = static_cast<JsonparamBase *>(pLedStatusParam);
				}
				break;
			case TYPE_PTZ_CONSUMER:
				{
					PTZConsumerParam_Data* pPTZConsumerParam = new PTZConsumerParam_Data();
					pbase = static_cast<JsonparamBase *>(pPTZConsumerParam);
				}
				break;
			case TYPE_ALARM_DISARMING:
				{
					DisarmingAlarmParam_Data* pDisarmingAlarmParam = new DisarmingAlarmParam_Data();
					pbase = static_cast<JsonparamBase *>(pDisarmingAlarmParam);
				}
				break;
            case TYPE_DOORLOCK:
				{
					DoorLockParam_Data* pDoorLockParam = new DoorLockParam_Data();
					pbase = static_cast<JsonparamBase *>(pDoorLockParam);
				}
				break;
            case TYPE_NETWORK_RS485:
				{
					RS485Param_Data* pRS485Param = new RS485Param_Data();
					pbase = static_cast<JsonparamBase *>(pRS485Param);
				}
				break;
            case TYPE_NETWORK_WIEGAND:
				{
					WiegandParam_Data* pWiegandParam = new WiegandParam_Data();
					pbase = static_cast<JsonparamBase *>(pWiegandParam);
				}
				break;
            case TYPE_NETWORK_SIP:
				{
					SIPParam_Data* pSIPParam = new SIPParam_Data();
					pbase = static_cast<JsonparamBase *>(pSIPParam);
				}
				break;
			default:
			{
				DEBUG("unknow JsonParamType_E pmType(%u)!!!", pmType);
				return NULL;
			}				
		}

		return pbase;
	}
	
	bool JsonParamArea::_addJsonstruct2Map(unsigned int paramType, JsonparamBase *pjsonbase)
	{
		IpcJsonParmMap::iterator it;

		if(NULL == pjsonbase)	return false;		
		if(paramType<TYPE_SYSTEM_GENERAL || paramType>=JPT_MAX)
		{
			DEBUG("unknow JsonParamType_E paramType(%u)!!!", paramType);
			return false;
		}

		it = _paramMap.find(paramType);
		if(it!=_paramMap.end())
		{
			DEBUG("delete paramType[%d] JsonparamBase point!!!", paramType);
			delete it->second;
			_paramMap.erase(it);
		}
		_paramMap.insert(std::pair<unsigned int, JsonparamBase *>(paramType, pjsonbase));
		return true;

	}

/*********************	JsonParamArea end*************/


/*********************	Schedule start *************/

/*********************	Schedule_Data start ****************/

	
	
	/*--------------------------Schedule start--------------------------*/
	void Schedule::UpdataSchedule(unsigned int chn, unsigned int etype, std::vector<schedule_group_data> &schetime)
	{
		statisticsTimePointToSchMap(schetime);
		arrangeTimePeriodOfWeekday();
		roundingTimeHour();
		//printSchMap();

		std::vector<SchTimeInfo_t> schetimeinfo;
		schetimeinfo.clear();
		for(auto iter = m_CalcSchedule.begin(); iter != m_CalcSchedule.end(); iter++)
		{
			for (auto tpit = iter->second.begin(); tpit != iter->second.end(); tpit++)
			{
				SchTimeInfo_t tmp;
				tmp.weekday = 0;
				SET_BIT_BYTE(&tmp.weekday, iter->first);

				tmp.time_begin.hour = tpit->startTime / 60;
				tmp.time_begin.minute = tpit->startTime%60;
				tmp.time_begin.second  = 0;

				
				tmp.time_end.hour = (tpit->endTime-1)/60;
				tmp.time_end.minute = (tpit->endTime-1)%60;

				tmp.time_end.second = 59;

				schetimeinfo.push_back(tmp);
			}
		}
	
		std::map<unsigned int, FuncScheduleManage>::iterator it = m_funcschedule.find(chn);
		if(it != m_funcschedule.end())
		{
			it->second.UpdataFuncSchedule(etype, schetimeinfo);
		}
		else
		{
			FuncScheduleManage funcschemanage;
			funcschemanage.UpdataFuncSchedule(etype, schetimeinfo);
			m_funcschedule.insert({chn, funcschemanage});
		}
	}
	
	bool Schedule::GetScheduleValue(unsigned int chn, unsigned int etype)
	{
		std::map<unsigned int, FuncScheduleManage>::iterator it = m_funcschedule.find(chn);
		if(it != m_funcschedule.end())
		{
			return it->second.GetFuncScheduleValue(etype);
		}
		else
		{
			return false;
		}
		return false;
	}
	
	void Schedule::DefaultSchedule(unsigned int chn, unsigned int etype)
	{
		std::map<unsigned int, FuncScheduleManage>::iterator it = m_funcschedule.find(chn);
		if(it != m_funcschedule.end())
		{
			it->second.DefaultFuncSchedule(etype);
		}
	}
	
	void Schedule::PrintSchedule(unsigned int chn, unsigned int etype)
	{
		std::map<unsigned int, FuncScheduleManage>::iterator it = m_funcschedule.find(chn);
		if(it != m_funcschedule.end())
		{
			it->second.PrintFuncSchedule(etype);
		}
	}
	
	void Schedule::GrpUpdataSchedule(unsigned int chn, unsigned int etype, unsigned int grpid, std::vector<schedule_group_data> &schetime)
	{
		statisticsTimePointToSchMap(schetime);
		arrangeTimePeriodOfWeekday();
		roundingTimeHour();
		//printSchMap();

		std::vector<SchTimeInfo_t> schetimeinfo;
		schetimeinfo.clear();
		for(auto iter= m_CalcSchedule.begin(); iter != m_CalcSchedule.end(); iter++)
		{
			for (auto tpit = iter->second.begin(); tpit != iter->second.end(); tpit++)
			{
				SchTimeInfo_t tmp;
				tmp.weekday = 0;
				SET_BIT_BYTE(&tmp.weekday, iter->first);

				tmp.time_begin.hour = tpit->startTime / 60;
				tmp.time_begin.minute = tpit->startTime%60;
				tmp.time_begin.second  = 0;
				
				tmp.time_end.hour = (tpit->endTime-1)/60;
				tmp.time_end.minute = (tpit->endTime-1)%60;

				tmp.time_end.second = 59;

				schetimeinfo.push_back(tmp);
			}
		}

		std::map<unsigned int, FuncScheduleManage>::iterator it = m_funcschedule.find(chn);
		if(it != m_funcschedule.end())
		{
			it->second.GrpUpdataFuncSchedule(etype, grpid, schetimeinfo);
		}
		else
		{ 
			FuncScheduleManage funcschemanage;
			funcschemanage.GrpUpdataFuncSchedule(etype, grpid, schetimeinfo);
			m_funcschedule.insert({chn, funcschemanage});
		}
	}

	bool Schedule::GrpGetScheduleValue(unsigned int chn, unsigned int etype, unsigned int grpid)
	{
		std::map<unsigned int, FuncScheduleManage>::iterator it = m_funcschedule.find(chn);
		if(it != m_funcschedule.end())
		{
			return it->second.GrpGetFuncScheduleValue(etype, grpid);
		}
		else
		{
			printf("not find this chn[%d]!!", chn);
			return false;
		}
		return false;
	}

	void Schedule::GrpDefaultSchedule(unsigned int chn, unsigned int etype, unsigned int grpid)
	{
		std::map<unsigned int, FuncScheduleManage>::iterator it = m_funcschedule.find(chn);
		if(it != m_funcschedule.end())
		{
			it->second.GrpDefaultFuncSchedule(etype, grpid);
		}
	}

	void Schedule::GrpPrintSchedule(unsigned int chn, unsigned int etype, unsigned int grpid)
	{
		std::map<unsigned int, FuncScheduleManage>::iterator it = m_funcschedule.find(chn);
		if(it != m_funcschedule.end())
		{
			it->second.GrpPrintFuncSchedule(etype, grpid);
		}
	}

	void Schedule::pushTimePointForWeekday(int wd, SchTimePoint_t tp)
	{
		auto it = m_CalcSchedule.find(wd);
		if(it != m_CalcSchedule.end())
		{
			it->second.push_back(tp);
		}
		else
		{
			printf("can not find this weekday!!!\n");
		}
	}

	void Schedule::statisticsTimePointToSchMap(std::vector<schedule_group_data> &vecSche)
	{
		m_CalcSchedule.clear();
		for(int day = 0; day <= 6; day++)
		{
			std::vector<SchTimePoint_t> vecTimePoint;
			m_CalcSchedule.insert(std::make_pair(day, vecTimePoint));
		}

		for(int i = 0; i < vecSche.size(); i++)
		{
			if(vecSche[i]._enable == false)
			{
				continue;
			}

			if(vecSche[i]._start_time > vecSche[i]._end_time) 
			{
				for(int day = 0; day <= 6; ++day)
				{
					if(CHK_BIT_BYTE(&vecSche[i]._weekday, day))
					{
						SchTimePoint_t m_timePoint;
						m_timePoint.startTime = vecSche[i]._start_time;
						m_timePoint.endTime = 1440;
						pushTimePointForWeekday(day, m_timePoint);

						m_timePoint.startTime = 0;
						m_timePoint.endTime = vecSche[i]._end_time;
						pushTimePointForWeekday((day + 1 > 6 ? 0 : day + 1), m_timePoint);
					}
				}
			}
			else if(vecSche[i]._start_time < vecSche[i]._end_time)
			{
				for(int day = 0; day <= 6; ++day)
				{
					if(CHK_BIT_BYTE(&vecSche[i]._weekday, day))
					{
						SchTimePoint_t m_timePoint;
						m_timePoint.startTime = vecSche[i]._start_time;
						m_timePoint.endTime = vecSche[i]._end_time;
						pushTimePointForWeekday(day, m_timePoint);
					}
				} 
			}
		}
	}

	void Schedule::arrangeTimePeriodOfWeekday()
	{
		for(auto itMap = m_CalcSchedule.begin(); itMap != m_CalcSchedule.end(); itMap++)
		{
			std::vector<SchTimePoint_t> sortVec = itMap->second;
			sortTimePeriods(sortVec);
			mergeTimePeriods(sortVec);
			itMap->second = sortVec;
		}
	}

	void Schedule::roundingTimeHour()
	{
		for(auto itMap = m_CalcSchedule.begin(); itMap != m_CalcSchedule.end(); itMap++)
		{
			std::vector<SchTimePoint_t> vecTp_round;
			auto itVec = itMap->second.begin();
			for(; itVec != itMap->second.end(); itVec++)
			{
				if(itVec->endTime/60 > itVec->startTime/60)
				{
					int remainder = itVec->endTime%60;
					if(remainder > 0)
					{
						vecTp_round.push_back({itVec->startTime, itVec->endTime - remainder});
						vecTp_round.push_back({itVec->endTime - remainder, itVec->endTime});
						continue;
					}
				}

				vecTp_round.push_back({itVec->startTime, itVec->endTime});
				
			}

			itMap->second.assign(vecTp_round.begin(), vecTp_round.end());
		}
	}

	static bool compareStartTime(SchTimePoint_t tp1, SchTimePoint_t tp2)
	{
		return (tp1.startTime < tp2.startTime) || (tp1.startTime == tp2.startTime && tp1.endTime < tp2.endTime);
	}

	void Schedule::sortTimePeriods(std::vector<SchTimePoint_t> &vecTp)
	{
		std::sort(vecTp.begin(), vecTp.end(), compareStartTime);
	}

	void Schedule::mergeTimePeriods(std::vector<SchTimePoint_t> &vecTp)
	{
		std::vector<SchTimePoint_t> vecTp_merge;
		bool exitForState = false;
		for(auto tp1 = vecTp.begin(); tp1 != vecTp.end(); tp1++)
		{
			int whereEnd = 0;
			for(auto tp2 = tp1+1; tp2 != vecTp.end(); tp2++)
			{
				SchTimePoint_t tpIn;
				if(tp2->startTime <= tp1->endTime && tp2->endTime > tp1->endTime)
				{
					tp1->endTime = tp2->endTime;
					tpIn = *tp1;
				}
				else if(tp2->startTime < tp2->endTime && tp2->endTime <= tp1->endTime)
				{
					tpIn = *tp1;
				}
				else if(tp2->startTime > tp1->endTime && tp2->endTime > tp1->endTime)
				{
					vecTp_merge.push_back(*tp1);
					tpIn = *tp2;

					if(tp2+1 != vecTp.end())
					{
						tp1 += whereEnd;
						break;
					}
				}
				whereEnd++;

				if(tp2+1 == vecTp.end())
				{
					vecTp_merge.push_back(tpIn);
					exitForState = true;
				}
			}

			if(exitForState)
				break;
		}

		if(vecTp_merge.size() > 0)
		{
			vecTp.assign(vecTp_merge.begin(), vecTp_merge.end());
		}
	}

	void Schedule::printSchMap()
	{
		for(auto itMap = m_CalcSchedule.begin(); itMap != m_CalcSchedule.end(); itMap++)
		{
			DEBUG("%d: ", itMap->first);
			for(auto itVec = itMap->second.begin(); itVec != itMap->second.end(); itVec++)
			{
				DEBUG("%d - %d  ", itVec->startTime, itVec->endTime);
			}
		}
	}
	/*--------------------------Schedule end--------------------------*/
	
	/*--------------------------FuncScheduleManage start--------------------------*/
	void FuncScheduleManage::UpdataFuncSchedule(unsigned int etype, std::vector<SchTimeInfo_t> &schetimeinfo) 
	{
		std::map<unsigned int, FuncSchedule>::iterator it = m_funcscheduleManage.find(etype);
		if(it != m_funcscheduleManage.end())
		{
			m_funcscheduleManage.erase(it);
			
			FuncSchedule funcsche;
			funcsche.updata_funcschedule(schetimeinfo);
			m_funcscheduleManage.insert({etype, funcsche});
		}
		else
		{
			FuncSchedule funcsche;
			funcsche.updata_funcschedule(schetimeinfo);
			m_funcscheduleManage.insert({etype, funcsche});
		}
	}
	
	bool FuncScheduleManage::GetFuncScheduleValue(unsigned int etype)
	{
		std::map<unsigned int, FuncSchedule>::iterator it = m_funcscheduleManage.find(etype);
		if(it != m_funcscheduleManage.end())
		{
			return it->second.get_funcschedule_value();
		}
		else
		{
			return false;
		}
		return false;
	}
	
	void FuncScheduleManage::DefaultFuncSchedule(unsigned int etype)
	{
		std::map<unsigned int, FuncSchedule>::iterator it = m_funcscheduleManage.find(etype);
		if(it != m_funcscheduleManage.end())
		{
			it->second.default_funcschedule();
		}
		else
		{
			//DEBUG("not support this type[%d] !!!\n", etype);
		}
	}
	
	void FuncScheduleManage::PrintFuncSchedule(unsigned int etype)
	{
		std::map<unsigned int, FuncSchedule>::iterator it = m_funcscheduleManage.find(etype);
		if(it != m_funcscheduleManage.end())
		{
			it->second.print_funcschedule();
		}
		else
		{
			DEBUG("not support this type[%d] !!!\n", etype);
		}
	}

void FuncScheduleManage::GrpUpdataFuncSchedule(unsigned int etype, unsigned int grpid, std::vector<SchTimeInfo_t> &schetimeinfo)
{
    std::map<unsigned int, std::map<unsigned int, FuncSchedule>>::iterator it_etype = m_grpfuncscheduleManage.find(etype);
    if(it_etype != m_grpfuncscheduleManage.end())
    {
        std::map<unsigned int, FuncSchedule>::iterator it_grpid = it_etype->second.find(grpid);
        if(it_grpid != it_etype->second.end())
        {
            it_grpid->second.updata_funcschedule(schetimeinfo);
        }
        else
        {
            FuncSchedule funcsche;
			funcsche.updata_funcschedule(schetimeinfo);
			it_etype->second.insert({grpid, funcsche});
        }
    }
    else
    {
        std::map<unsigned int, FuncSchedule> mapfuncschedule;
        FuncSchedule funcsche;
        funcsche.updata_funcschedule(schetimeinfo);
        mapfuncschedule.insert({grpid, funcsche});
        m_grpfuncscheduleManage.insert({etype, mapfuncschedule});
    }
}

bool FuncScheduleManage::GrpGetFuncScheduleValue(unsigned int etype, unsigned int grpid)
{
    std::map<unsigned int, std::map<unsigned int, FuncSchedule>>::iterator it_etype = m_grpfuncscheduleManage.find(etype);
    if(it_etype != m_grpfuncscheduleManage.end())
    {
        std::map<unsigned int, FuncSchedule>::iterator it_grpid = it_etype->second.find(grpid);
        if(it_grpid != it_etype->second.end())
        {
            return it_grpid->second.get_funcschedule_value();
        }
        else
        {
            printf("not have this grpid[%d]", grpid);
            return false;  
        }
    }
    else
    {
        printf("not have this etype[%d]", etype);
        return false;
    } 
}

void FuncScheduleManage::GrpDefaultFuncSchedule(unsigned int etype, unsigned int grpid)
{
    std::map<unsigned int, std::map<unsigned int, FuncSchedule>>::iterator it_etype = m_grpfuncscheduleManage.find(etype);
    if(it_etype != m_grpfuncscheduleManage.end())
    {
        std::map<unsigned int, FuncSchedule>::iterator it_grpid = it_etype->second.find(grpid);
        if(it_grpid != it_etype->second.end())
        {
            it_grpid->second.default_funcschedule();
        }
        else
        {
            printf("not have this grpid[%d]", grpid);
        }
    }
    else
    {
        printf("not have this etype[%d]", etype);
    }
}

void FuncScheduleManage::GrpPrintFuncSchedule(unsigned int etype, unsigned int grpid)
{
    std::map<unsigned int, std::map<unsigned int, FuncSchedule>>::iterator it_etype = m_grpfuncscheduleManage.find(etype);
    if(it_etype != m_grpfuncscheduleManage.end())
    {
        std::map<unsigned int, FuncSchedule>::iterator it_grpid = it_etype->second.find(grpid);
        if(it_grpid != it_etype->second.end())
        {
            it_grpid->second.print_funcschedule();
        }
        else
        {
            printf("not have this grpid[%d]", grpid);
        }
    }
    else
    {
        printf("not have this etype[%d]", etype);
    }
}

	/*--------------------------FuncScheduleManage end--------------------------*/
	
	/*--------------------------FuncSchedule start--------------------------*/
	void FuncSchedule::updata_funcschedule(std::vector<SchTimeInfo_t> &schetimeinfo)
	{
		 
		this->default_funcschedule();
		unsigned int day = -1;
		for(std::vector<SchTimeInfo_t>::iterator it = schetimeinfo.begin(); it != schetimeinfo.end(); it++)
		{
			for(unsigned int i = 0; i < 7; i++)
			{
				if(CHK_BIT_BYTE(&it->weekday, i))
				{
					day = i;
					break;
				}
			}
			handle_data(*it, day);
		}

		//print_funcschedule();
	}
	
	bool FuncSchedule::get_funcschedule_value()
	{
		DateTime_t stDateTime = SysTimeManage::GetSysTime();
		unsigned int curtime = stDateTime.minute*60 + stDateTime.second;
		
		if(m_weekofhours[stDateTime.week][stDateTime.hour] == 0xff)
		{
			return true;
		}
		else if(m_weekofhours[stDateTime.week][stDateTime.hour] == 0)
		{
			return false;
		}
		else
		{
			TimeInterval tmp_interval =m_TimeInterval[stDateTime.week][m_weekofhours[stDateTime.week][stDateTime.hour]-1];
			switch(tmp_interval.flag)
			{
				case 1:
				{
					if(curtime < tmp_interval.tm_sec)
					{
						return false;
					}
					else
					{
						return true;
					}
					break;
				}
				case 2:
				{
					if(curtime > tmp_interval.tm_sec)
					{
						return false;
					}
					else
					{
						return true;
					}
					break;
				}
				case 3:
				{
					 
					for(std::vector<TimeInfo>::iterator tim_it = tmp_interval.vec_tm.begin(); tim_it != tmp_interval.vec_tm.end(); ++tim_it)
					{
						if((curtime < (*tim_it).tm_sec_start) || (curtime > (*tim_it).tm_sec_end))
						{
							continue;
						}
						else
						{
							return true;
						}
					}
					break;
				}
				default:
					break;
			}
		}
		return false;
	}
	
	void FuncSchedule::default_funcschedule()
	{
		for(unsigned int i = 0; i <7; i++)
		{
			m_index[i] = 1;
			for(unsigned int j =0; j <24; j++)
			{
				if((j < 16) && (m_weekofhours[i][j] != 0) && (m_weekofhours[i][j] != 0xff))
				{
					m_TimeInterval[i][m_weekofhours[i][j]-1].flag = 0;
					m_TimeInterval[i][m_weekofhours[i][j]-1].tm_sec = 0;
					m_TimeInterval[i][m_weekofhours[i][j]-1].vec_tm.clear();	
				}
				m_weekofhours[i][j] = 0;
			}
		}
	}
	
	void FuncSchedule::handle_data(SchTimeInfo_t &schetimeinfo, unsigned int day)
	{
		unsigned short curtmsec_start = schetimeinfo.time_begin.minute*60 + schetimeinfo.time_begin.second;
		unsigned short curtmsec_end = schetimeinfo.time_end.minute*60 + schetimeinfo.time_end.second;

		if(schetimeinfo.time_begin.hour == schetimeinfo.time_end.hour)
		{
			m_weekofhours[day][schetimeinfo.time_begin.hour] = m_index[day];
			m_TimeInterval[day][m_index[day]-1].flag = 3;
			TimeInfo tmp_time;
			tmp_time.tm_sec_start = curtmsec_start; 
			tmp_time.tm_sec_end = curtmsec_end; 
			m_TimeInterval[day][m_index[day]-1].vec_tm.clear();
			m_TimeInterval[day][m_index[day]-1].vec_tm.push_back(tmp_time);
			++m_index[day]; 
		}
		else
		{
			if(schetimeinfo.time_begin.minute > 0)
			{
				m_weekofhours[day][schetimeinfo.time_begin.hour] = m_index[day];
				m_TimeInterval[day][m_index[day]-1].flag = 1;  
				m_TimeInterval[day][m_index[day]-1].tm_sec = curtmsec_start; 
				m_TimeInterval[day][m_index[day]-1].vec_tm.clear();
				++m_index[day]; 
			}
			else
			{
				m_weekofhours[day][schetimeinfo.time_begin.hour] = 0xff;
			}

			for(unsigned int j = schetimeinfo.time_begin.hour+1; j < schetimeinfo.time_end.hour; j++)
			{
				if(j > schetimeinfo.time_begin.hour && j < schetimeinfo.time_end.hour)
				{
					m_weekofhours[day][j] = 0xff;
				}
			}

			if(schetimeinfo.time_end.minute > 0)
			{
				if(schetimeinfo.time_end.minute == 59 && schetimeinfo.time_end.second == 59)
				{
					m_weekofhours[day][schetimeinfo.time_end.hour] = 0xff;
				}
				else
				{
					m_weekofhours[day][schetimeinfo.time_end.hour] = m_index[day];
					m_TimeInterval[day][m_index[day]-1].flag = 2;  
					m_TimeInterval[day][m_index[day]-1].tm_sec = curtmsec_end; 
					m_TimeInterval[day][m_index[day]-1].vec_tm.clear();
					++m_index[day];  
				}
			}
		}
	}
	
	void FuncSchedule::print_funcschedule()
	{
		DEBUG("------m_weekofhours------");
		for(unsigned int i =0; i <7; ++i)
		{
			for(unsigned int j =0; j < 24; ++j)
			{
				printf("%d ", this->m_weekofhours[i][j]);
			}
			printf("\n");
		}
		DEBUG("------m_TimeInterval------");
	
		for(unsigned int i =0; i <7; ++i)
		{
			printf("--%u--\n",i);
			for(unsigned int j =0; j < 24; ++j)
			{
				if((m_weekofhours[i][j] != 0) && (m_weekofhours[i][j] != 0xff))
				{
					printf("m_TimeInterval[%u][%d]	flag =%d, ",i, m_weekofhours[i][j]-1, m_TimeInterval[i][m_weekofhours[i][j]-1].flag);
					printf("tm_sec =%d, ",m_TimeInterval[i][m_weekofhours[i][j]-1].tm_sec);
					for(std::vector<TimeInfo>::iterator tim_it = m_TimeInterval[i][m_weekofhours[i][j]-1].vec_tm.begin(); tim_it != m_TimeInterval[i][m_weekofhours[i][j]-1].vec_tm.end(); ++tim_it)
					{
						printf("tm_sec_start =%d, ", tim_it->tm_sec_start);
						printf("tm_sec_end =%d, ", tim_it->tm_sec_end);
					}
					printf("\n");
				}
				else
				{
					printf("%d\n",m_weekofhours[i][j]);
				}
			}
		}
	}
	/*--------------------------FuncSchedule end--------------------------*/
	   
	SchedWeek::SchedWeek(RS_U8 day):_tday(day)
	{
		_time_map.clear();
		FullAllZero();
	}

	SchedWeek::SchedWeek(RS_U8 day, RS_BOOL setflag):_tday(day)
	{
		_time_map.clear();
		if(setflag)
		{
			FullAllTure();
		}
		else{
			FullAllZero();
		}
	}

	SchedWeek::SchedWeek(RS_U8 day, RS_U8 begin, RS_U8 end, RS_BOOL setflag):_tday(day)
	{
		_time_map.clear();
		for(unsigned int i=0;i<SCHEDULE_BITS_MAX;i++)	
		{	
			if(i>begin && i<end)
			{
				if(setflag)
					SetBit(i);
				else	
					ResetBit(i);
			}
			else
			{
				if(setflag)
					ResetBit(i);
				else	
					SetBit(i);
			}
		}
	}
	
	SchedWeek::SchedWeek(const std::string& sday)
	{
		_time_map.clear();
		WeekToDayIndex(sday);
		FullAllZero();
	}

	SchedWeek::SchedWeek(const std::string& sday, const std::string& times):_time(times)
	{
		_time_map.clear();
		WeekToDayIndex(sday);		
	}

	SchedWeek::SchedWeek(const std::string& sday, const unsigned long long & times):_time(times)
	{
		_time_map.clear();
		WeekToDayIndex(sday);		
	}

	bool SchedWeek::TestBit(unsigned int bitIdx) const
	{
		try
		{
			return _time.test(bitIdx);
		}
		catch(const std::out_of_range& e)
		{
			DEBUG("out_of_range(%d):%s", bitIdx, e.what());
			return false;
		}
		return true;
	}
	bool SchedWeek::SetData(std::vector<schedule_group_data> &data)
	{
		_data = data;
		return true;
	}

	bool SchedWeek::SetData(unsigned int grpid,std::vector<schedule_group_data> &data)
	{
		_data_map[grpid] = data;
		return true;
	}

	bool SchedWeek::GetData(std::vector<schedule_group_data> &data)
	{
		data = _data;
		return true;
	}

	bool SchedWeek::GetData(unsigned int grpid,std::vector<schedule_group_data> &data)
	{
		data = _data;
		return true;
	}
	
	bool SchedWeek::SetBit(unsigned int bitIdx)
	{
		try
		{
			_time.set(bitIdx);
		}
		catch(const std::out_of_range& e)
		{
			DEBUG("out_of_range(%d):%s", bitIdx, e.what());
			return false;
		}
		
		return true;
	}
	
	bool SchedWeek::ResetBit(unsigned int bitIdx)
	{
		try
		{
			_time.reset(bitIdx);
		}
		catch(const std::out_of_range& e)
		{
			DEBUG("out_of_range(%d):%s", bitIdx, e.what());
			return false;
		}
		
		return true;
	}
	
	bool SchedWeek::TestBit(unsigned int grpid, unsigned int bitIdx) const
	{
		try
		{
			//std::bitset<SCHEDULE_BITS_MAX> tmp = _time_map[grpid];
			auto it = _time_map.find(grpid);
			return it->second.test(bitIdx);
		}
		catch(const std::out_of_range& e)
		{
			DEBUG("grp[%d]out_of_range(%d):%s", grpid, bitIdx, e.what());
			return false;
		}
	}
	
	bool SchedWeek::SetBit(unsigned int grpid, unsigned int bitIdx)
	{
		try
		{
			_time_map[grpid].set(bitIdx);
		}
		catch(const std::out_of_range& e)
		{
			DEBUG("grp[%d]out_of_range(%d):%s", grpid, bitIdx, e.what());
			return false;
		}
		
		return true;
	}
	
	bool SchedWeek::ResetBit(unsigned int grpid, unsigned int bitIdx)
	{
		try
		{
			_time_map[grpid].reset(bitIdx);
		}
		catch(const std::out_of_range& e)
		{
			DEBUG("grp[%d]out_of_range(%d):%s", grpid, bitIdx, e.what());
			return false;
		}
		
		return true;
	}
	
	void SchedWeek::FullAllZero()	
	{
		for(unsigned int i=0;i<SCHEDULE_BITS_MAX;i++)	ResetBit(i);
	}
	
	void SchedWeek::FullAllTure()
	{
		for(unsigned int i=0;i<SCHEDULE_BITS_MAX;i++)	SetBit(i);
	}

	bool SchedWeek::BitsToString(std::string& bitstr)
	{
		bitstr = _time.to_string<char,std::string::traits_type,std::string::allocator_type>();
		return true;
	}

	bool SchedWeek::BitsToULLong(unsigned long long & bitULLong)
	{
		bitULLong = _time.to_ullong();
		return true;
	}

	bool SchedWeek::DayToWeekString(std::string& weekstr)
	{
		char wdata[7][16] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

		if(_tday>=WK_SUN && _tday<WK_MAX)
		{
			weekstr = wdata[_tday];
		}
		else
		{
			weekstr = "UnknowWeek";
		}

		return true;
	}

	bool SchedWeek::WeekToDayIndex(const std::string& weekstr)
	{
		int i = 0;
		std::map<std::string, int> twmap;
		std::map<std::string, int>::iterator it;		
		char wdata[WK_MAX][16] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

		for(i=WK_SUN;i<WK_MAX;i++)
		{
			twmap[wdata[i]] = i;
		}

		it = twmap.find(weekstr);
		if(it!=twmap.end()) 
		{
			_tday = it->second;
			return true;
		}

		return false;
	}

	bool SchedWeek::AddGrpSchWeek2Map(unsigned int grpId, std::vector<schedule_group_data> &data)
	{
		this->_data_map[grpId] = data;
		return true;	
	}

	bool SchedWeek::AddGrpSchWeek2Map(unsigned int grpId, const unsigned long long & times)
	{
		std::bitset<SCHEDULE_BITS_MAX> temp(times);
		this->_time_map[grpId] = temp;
		return true;	
	}

	SchedTypeData::SchedTypeData(unsigned int schedType):_schedluType(schedType)
	{
		unsigned int i = 0;
		for(i=WK_SUN;i<WK_MAX;i++)
		{
			SchedWeek tweek(i);
			_weeks.push_back(tweek);
		}
	}

	bool SchedTypeData::SetWeeksData(SchedWeek& weeksdata)
	{
		_week = weeksdata;
		return true;
	}

	bool SchedTypeData::ToJsonObject(hl::json::document& jdoc, hl::json::Value& jval)
	{
		if(!jval.IsArray())
		{
			DEBUG("hl::json::Value is no Array type!!!");
			return false;
		}

		if(_week._data_map.empty())
		{
			for(BOOST_AUTO(it, _week._data.begin());it!=_week._data.end();++it)
			{
				hl::json::Value tobj(hl::json::kObjectType);
				schedule_group_data &schGrdata = *(it);
				JsonparamBase::AddFieldInt2Json("enable", jdoc, tobj, schGrdata._enable);
				JsonparamBase::AddFieldInt2Json("weekday", jdoc, tobj, schGrdata._weekday);
				JsonparamBase::AddFieldInt2Json("start_time", jdoc, tobj, schGrdata._start_time);
				JsonparamBase::AddFieldInt2Json("end_time", jdoc, tobj, schGrdata._end_time);
				jval.PushBack(tobj, jdoc.GetAllocator());
			}
		}
		else
		{
			for(BOOST_AUTO(it, _week._data_map.begin());it!=_week._data_map.end();++it)
			{
				hl::json::Value tobj(hl::json::kObjectType);
				int grId = it->first;
				JsonparamBase::AddFieldInt2Json("grid", jdoc, tobj, grId);
				hl::json::Value subarray(hl::json::kArrayType);
				SchedWeek::SchGroupData grdata =it->second;
				for(BOOST_AUTO(grit, grdata.begin());grit!=grdata.end();++grit)
				{
					hl::json::Value tobjsub(hl::json::kObjectType);
					schedule_group_data &schGrdata = *(grit);
					JsonparamBase::AddFieldInt2Json("enable", jdoc, tobjsub, schGrdata._enable);
					JsonparamBase::AddFieldInt2Json("weekday", jdoc, tobjsub, schGrdata._weekday);
					JsonparamBase::AddFieldInt2Json("start_time", jdoc, tobjsub, schGrdata._start_time);
					JsonparamBase::AddFieldInt2Json("end_time", jdoc, tobjsub, schGrdata._end_time);
					subarray.PushBack(tobjsub, jdoc.GetAllocator());
				}
				tobj.AddMember("schedule_list", subarray, jdoc.GetAllocator());
				jval.PushBack(tobj, jdoc.GetAllocator());
			}
		}

		return true;
	}

	Schedule_Data::Schedule_Data(JParamAreaType_E areaType):JsonparamBase(TYPE_SCHEDULE_DATA),//areaType
			_fieldname("schedule_type"),_areatype(areaType)
	{		
	}

	RS_S8 Schedule_Data::_schTypeJudge(RS_U32 jschtype)
	{
		
		bool isDBSchedule = (jschtype == JST_REC_FR || jschtype == JST_CAP_FR || jschtype == JST_EVT_FR || jschtype == JST_ALM_FR || \
							 jschtype == JST_ELM_FR || jschtype == JST_FTP_FR || jschtype == JST_VDL_FR || jschtype == JST_CLD_FR || jschtype == JST_VDL_FR || \
							 jschtype == JST_REC_LPR || jschtype == JST_CAP_LPR || jschtype == JST_EVT_LPR || jschtype == JST_ALM_LPR || \
							 jschtype == JST_ELM_LPR || jschtype == JST_FTP_LPR || jschtype == JST_VDL_LPR || jschtype == JST_CLD_LPR || jschtype == JST_VDL_LPR);
		if(isDBSchedule)
		{
			return DB_Sch;
		}

		if(jschtype == JST_FLT_NORMAL)
		{
			return SupplementLT_Sch;
		}
		
		bool isFLT = (jschtype == JST_FLT_MOTION || jschtype == JST_FLT_IO || jschtype == JST_FLT_PIR || \
					  jschtype == JST_FLT_SMART || jschtype == JST_FLT_SD  || jschtype == JST_FLT_VT || jschtype == JST_FLT_PID || \
					  jschtype == JST_FLT_LCD || jschtype == JST_FLT_SOD || jschtype == JST_FLT_PD || jschtype == JST_FLT_FD || \
					  jschtype == JST_FLT_CC || jschtype == JST_FLT_FR || jschtype == JST_FLT_FATT || jschtype == JST_FLT_CD || \
					  jschtype == JST_FLT_QD || jschtype == JST_FLT_LPD || jschtype == JST_FLT_LPR || jschtype == JST_FLT_RSD || \
					  jschtype == JST_FLT_INTRUSION || jschtype == JST_FLT_REGIONENTRANCE || jschtype == JST_FLT_REGIONEXITING);
		if(isFLT)
		{
			return FLT_Sch;
		}
		
		bool isEFT = (jschtype == JST_EFT_NORMAL || jschtype == JST_EFT_MOTION || jschtype == JST_EFT_IO || jschtype == JST_EFT_PIR || \
					  jschtype == JST_EFT_SMART || jschtype == JST_EFT_SD  || jschtype == JST_EFT_VT || jschtype == JST_EFT_PID || \
					  jschtype == JST_EFT_LCD || jschtype == JST_EFT_SOD || jschtype == JST_EFT_PD || jschtype == JST_EFT_FD || \
					  jschtype == JST_EFT_CC || jschtype == JST_EFT_FR || jschtype == JST_EFT_FATT || jschtype == JST_EFT_CD || \
					  jschtype == JST_EFT_QD || jschtype == JST_EFT_LPD || jschtype == JST_EFT_LPR || jschtype == JST_EFT_RSD || \
					  jschtype == JST_EFT_INTRUSION || jschtype == JST_EFT_REGIONENTRANCE || jschtype == JST_EFT_REGIONEXITING);
		if(isEFT)
		{
			return EFT_Sch;
		}

		bool isSRN = (jschtype == JST_SRN_NORMAL || jschtype == JST_SRN_MOTION || jschtype == JST_SRN_IO || jschtype == JST_SRN_PIR || \
					  jschtype == JST_SRN_SMART || jschtype == JST_SRN_SD || jschtype == JST_SRN_VT || jschtype == JST_SRN_PID || \
					  jschtype == JST_SRN_LCD || jschtype == JST_SRN_SOD || jschtype == JST_SRN_PD || jschtype == JST_SRN_FD || \
					  jschtype == JST_SRN_CC || jschtype == JST_SRN_FR || jschtype == JST_SRN_FATT || jschtype == JST_SRN_CD || \
					  jschtype == JST_SRN_QD || jschtype == JST_SRN_LPD || jschtype == JST_EFT_LPR || jschtype == JST_SRN_RSD || \
					  jschtype == JST_SRN_INTRUSION || jschtype == JST_SRN_REGIONENTRANCE || jschtype == JST_SRN_REGIONEXITING);
		if(isSRN)
		{
			return SRN_Sch;
		}
		
		if(jschtype == JST_IRCUT_MODE ||jschtype == JST_IMG_SCH)
		{
			return IRCUT_Sch;
		}

		return Def_Sch;
	}

	bool Schedule_Data::_HandleschDefdata(RS_S8 Etype, SchedWeek& Week)
	{
		int weekday;
		for(int i=0; i<=7; i++)
		{
			SET_BIT_UNINT(&weekday, i );
		}
		if(Etype == DB_Sch)	//isDBSchedule
		{	
			schedule_group_data schdata(0,weekday,0,0);
			Week._data.push_back(schdata);
		}
		else if(Etype == SupplementLT_Sch || Etype == IRCUT_Sch)
		{
			schedule_group_data schdata0(1,weekday,0,6*60);
			Week._data.push_back(schdata0);
			schedule_group_data schdata1(1,weekday,18*60,24*60);
			Week._data.push_back(schdata1);
		}
		else if(Etype == AIFUN_Sch)	//isAIFUNC
		{
			schedule_group_data schdata(0,weekday,0,0);
			Week._data.push_back(schdata);
		}
		/*
		else if(Etype == IRCUT_Sch)	//JST_IRCUT_MODE
		{
			schedule_group_data tschdata(1,weekday,6*60,18*60);
			Week._data.push_back(tschdata);
		}
		*/
		else
		{	//default
			schedule_group_data tschdata(1,weekday,0,24*60);
			Week._data.push_back(tschdata);
		}
		
		return true;
	}
	
	bool Schedule_Data::HandleDefault2struct(unsigned int jsAreaParamType, SchedTypeMap hadprocmap[MAX_CHN_NUM])
	{
		IpcJsonParamSet tSchParamSet;
		bool ret = false;
		ret = IpcJParmManage::Instance()._getJSchAreaParmSet(jsAreaParamType, tSchParamSet);
		if(!ret || tSchParamSet.empty())
		{
			DEBUG("_getJAreaParmSet jsonParmAreaId[%d] failure!", jsAreaParamType);
			return false;
		}

		for(int chn = 0; chn < MAX_CHN_NUM; chn++)
		{
			
			for(auto itsch = tSchParamSet.begin(); itsch != tSchParamSet.end(); itsch++)
			{
				SchedWeek Week;
				auto it = hadprocmap[chn].find(*itsch);
				if(it != hadprocmap[chn].end())	continue;

				int Etype = _schTypeJudge(*itsch);
				_HandleschDefdata(Etype, Week);

				boost::shared_ptr<SchedTypeData> s_tsched = boost::make_shared<SchedTypeData>(*itsch);
				s_tsched->SetWeeksData(Week);
				AddScheduleData2Map((RS_U16)*itsch, s_tsched, chn);
			}
		}

		return true;
	}

	bool Schedule_Data::ParseDefaultdata2struct()
	{
		SchedTypeMap thadProc[MAX_CHN_NUM];
		for(int chn = 0; chn < MAX_CHN_NUM; chn++)
		{
			thadProc[chn].clear();
		}

		return HandleDefault2struct(_areatype, thadProc);
	}	

	bool Schedule_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		SchedTypeMap extSchType[MAX_CHN_NUM];
		std::string tKeyName = "schData";
		auto schAreaIt = jsonDoc.FindMember(tKeyName);
		if(schAreaIt != jsonDoc.MemberEnd() && schAreaIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < schAreaIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = schAreaIt->value[j];
				{
					tKeyName = "ScheduleList";
					auto schtyIt = tMainVal.FindMember(tKeyName);
					if(schtyIt == tMainVal.MemberEnd() || !schtyIt->value.IsArray())
					{
						DEBUG("Has not member(%s)...", tKeyName.c_str());
						break;
					}

					for(auto iit = schtyIt->value.Begin();iit!=schtyIt->value.End();++iit)
					{
						unsigned int t_schedType = JST_MAX;
						int itmpChn = -1;
						std::string tschTypename;
						hl::json::Value& tSchedVal = *iit;
						Getdata4json_int("ch", tSchedVal, itmpChn);
						tKeyName = "schedule_type";
						Getdata4json_string(tKeyName, tSchedVal, tschTypename);
						IpcJParmManage::Instance().GetSchParmStructIndex(tschTypename, t_schedType);
						if(!IpcJParmManage::Instance().ChkSupportSchType(_areatype, t_schedType))
						{
							DEBUG("Unsupport schedType: %d(%s)!!!", t_schedType, tschTypename.c_str());
							continue;
						}

						
						SchedWeek week;
						auto weekit = tSchedVal.FindMember("schedule_list");
						if(weekit == tSchedVal.MemberEnd() || !weekit->value.IsArray())
							continue;
						
						extSchType[itmpChn][t_schedType] = 1;
					
						for(auto wkit = weekit->value.Begin();wkit!=weekit->value.End();++wkit)
						{
							hl::json::Value& tweekVal = *wkit;
							if(tweekVal.HasMember("grid")) 
							{
								int grid;
								if(!Getdata4json_int("grid", tweekVal, grid))
								{
									DEBUG( "parse error!!!");
									return false;
								}
								auto grSchList = tweekVal.FindMember("schedule_list");
								if(grSchList !=tweekVal.MemberEnd() &&  grSchList->value.IsArray())
								{
									std::vector<schedule_group_data> grV;
									for(auto grit = grSchList->value.Begin();grit!=grSchList->value.End();++grit)
									{
										hl::json::Value& tgrVal = *grit;
										
										int enable = 0;
										int start_time = 0,end_time = 0;
										int weekday = 0;

										if(!Getdata4json_int("enable", tgrVal, enable))
										{
											DEBUG( "parse error!!!");
											return false;
										}
										if(!Getdata4json_int("weekday", tgrVal, weekday))
										{
											DEBUG( "parse error!!!");
											return false;
										}
										if(!Getdata4json_int("start_time", tgrVal, start_time))
										{
											DEBUG("parse error!!!");
											return false;
										}
										if(!Getdata4json_int("end_time", tgrVal, end_time))
										{
											DEBUG("parse error!!!");
											return false;
										}

										schedule_group_data tSchGrData(enable,weekday,start_time,end_time);
										grV.push_back(tSchGrData);
										
									}
									week.AddGrpSchWeek2Map(grid,grV);
								}
							}
							else
							{
								int enable = 0;
								int start_time = 0,end_time = 0;
								int weekday = 0;
	
								if(!Getdata4json_int("enable", tweekVal, enable))
								{
									DEBUG( "parse error!!!");
									return false;
								}
								if(!Getdata4json_int("weekday", tweekVal, weekday))
								{
									DEBUG( "parse error!!!");
									return false;
								}
								if(!Getdata4json_int("start_time", tweekVal, start_time))
								{
									DEBUG( "parse error!!!");
									return false;
								}
								if(!Getdata4json_int("end_time", tweekVal, end_time))
								{
									DEBUG( "parse error!!!");
									return false;
								}
	
								schedule_group_data tSchGrData(enable,weekday,start_time,end_time);
								week._data.push_back(tSchGrData);

							}

							
						}
					

						boost::shared_ptr<SchedTypeData> s_tsched = boost::make_shared<SchedTypeData>(t_schedType);
						s_tsched->SetWeeksData(week);
						AddScheduleData2Map((RS_U16)t_schedType, s_tsched, itmpChn);
					}
				}
			}
		}
		else
		{
			DEBUG( "Has not member(%s)...", tKeyName.c_str());
			return false;
		}

		HandleDefault2struct(_areatype, extSchType);
		
		for(unsigned int ch = 0; ch< MAX_CHN_NUM ;ch++)
		{
			for(auto it = _schedmap[ch].begin();it!=_schedmap[ch].end();it++)
			{
				Schedule::Instance()->UpdataSchedule(ch,it->first,it->second->_week._data);
			}
		}
		return true;
	}

	bool Schedule_Data::AddScheduleData2Map(RS_U16 schedType, 
							boost::shared_ptr<SchedTypeData>& sSchedData, unsigned char chn)
	{
		ScheduleMap::iterator it;
		
		it = _schedmap[chn].find(schedType);
		if(it != _schedmap[chn].end())
		{			
			_schedmap[chn].erase(it);
		}

		_schedmap[chn].insert(std::pair<RS_U16, boost::shared_ptr<SchedTypeData> >(schedType, 
			sSchedData));	
		return true;
	}

	bool Schedule_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		for(int chn = 0; chn < MAX_CHN_NUM; chn++)
		{
			ScheduleMap::iterator it;
			hl::json::Value schDataObjVal;
			hl::json::Value schedArrVal;
			
			schDataObjVal.SetObject();
			schedArrVal.SetArray();
			
			for(it=_schedmap[chn].begin();it!=_schedmap[chn].end();++it)
			{
				hl::json::Value tschedTypeObjVal;
				hl::json::Value tweeksVal;
				std::string ttypeName;

				tschedTypeObjVal.SetObject();
				tschedTypeObjVal.AddMember("ch", chn, jsonDoc.GetAllocator());
				ttypeName = IpcJParmManage::Instance().GetSchParmStructName(it->first);
				AddFieldString2Json(_fieldname, jsonDoc, tschedTypeObjVal, ttypeName);

				tweeksVal.SetArray();
				it->second->ToJsonObject(jsonDoc, tweeksVal);
				tschedTypeObjVal.AddMember("schedule_list", tweeksVal, jsonDoc.GetAllocator());

				schedArrVal.PushBack(tschedTypeObjVal, jsonDoc.GetAllocator());
			}
			schDataObjVal.AddMember("ch", chn, jsonDoc.GetAllocator());
			schDataObjVal.AddMember("ScheduleList", schedArrVal, jsonDoc.GetAllocator());

			jsonVal.PushBack(schDataObjVal, jsonDoc.GetAllocator());
		}
		
		return true;
	}

	boost::shared_ptr<SchedTypeData> Schedule_Data::GetSchedData(unsigned int schedType, unsigned char chn)
	{
		ScheduleMap::iterator it;
		if(chn >= MAX_CHN_NUM)
		{
			DEBUG("error chn num:%d", chn);
		}
		
		it = _schedmap[chn].find(schedType);
		if(it!=_schedmap[chn].end())
		{
			return it->second;
		}

		return boost::shared_ptr<SchedTypeData>();
	}

	//boost::shared_ptr<SchedTypeData> Schedule_Data::operator[] (unsigned int schedType)
	//{
	//	return GetSchedData(schedType);
	//}
/*********************	Schedule_Data end *****************/

/*********************	JsonScheduleParamArea start*************/
	JsonScheduleParamArea::JsonScheduleParamArea(JParamAreaType_E arType, const std::string& artypeName,
					const IpcJsonParamSet& paramSet):_arType(arType), _parmAreaName(artypeName),
					_jsonAreaKeyName("areaParmName")
	{
		_schParamSet = paramSet;
		_pSched = NULL;
		_ptrJsonParm = NULL;
	}
					
	JsonScheduleParamArea::~JsonScheduleParamArea()
	{
		if(_pSched != NULL)
		{
			delete _pSched;
		}
	}

	bool JsonScheduleParamArea::SetStringJsonParam(const std::string& strJsonPam)
	{
		if(strJsonPam.size() == 0)
		{
			return false;
		}
		
		if(NULL != _ptrJsonParm)	
		{
			delete _ptrJsonParm;
		}
		_ptrJsonParm = new SaveJParmStrBuf(strJsonPam);
		return true;
	}

	bool JsonScheduleParamArea::SetStringJsonParam(const unsigned char* strJsonPam, unsigned int len)
	{
		if(!strJsonPam && len == 0)
		{
			return false;
		}
		
		if(NULL != _ptrJsonParm)	
		{
			delete _ptrJsonParm;
		}
		_ptrJsonParm = new SaveJParmStrBuf(strJsonPam, len);
		return true;
	}

	bool JsonScheduleParamArea::LoadJsonParm2Struct(const std::string& jsonParm)
	{
		hl::json::document tmaindoc;

		if(jsonParm.size()>0)
		{
			tmaindoc.Parse(jsonParm.c_str());	
			if(tmaindoc.HasParseError())
			{
				DEBUG("Parse error(%s): (%d:%d)%s", jsonParm.c_str(),
					tmaindoc.GetParseError(), (int)tmaindoc.GetErrorOffset(), 
					rapidjson::GetParseError_En(tmaindoc.GetParseError()));
				return false;
			}

			if(true == _buildAllParams4Jdoc(tmaindoc))
			{
				return true;
			}
		}
		else
		{
			//load defalut value;
			DEBUG("LoadJsonParm2Struct [%s] default all params!!!",_parmAreaName.c_str());
			if(true == _loadDefault2Struct())
			{
				return true;
			}
		}
		return false;
	}

	bool JsonScheduleParamArea::LoadJsonParm2Struct(const char* c_jsonParm)
	{
		hl::json::document tmaindoc;

		if(c_jsonParm)
		{
			tmaindoc.Parse(c_jsonParm);	
			if(tmaindoc.HasParseError())
			{
				DEBUG("Parse error(%s): (%d:%d)%s", c_jsonParm,
					tmaindoc.GetParseError(), (int)tmaindoc.GetErrorOffset(), 
					rapidjson::GetParseError_En(tmaindoc.GetParseError()));
				return false;
			}

			if(true == _buildAllParams4Jdoc(tmaindoc))
			{
				return true;
			}
		}
		else
		{
			//load defalut value;
			DEBUG("LoadJsonParm2Struct [%s] default all params!!!",_parmAreaName.c_str());
			if(true == _loadDefault2Struct())
			{
				return true;
			}
		}
		return false;
	}

	bool JsonScheduleParamArea::_loadDefault2Struct()
	{
		_pSched = new Schedule_Data(_arType);
		if(NULL == _pSched)
		{
			DEBUG("new Schedule_Data (%s) called failure!!!", _parmAreaName.c_str());
			return false;
		}
		if(false == _pSched->ParseDefaultdata2struct())
		{
			DEBUG("ParseDefaultdata2struct (%s) called failure!!!", _parmAreaName.c_str());
			return false;
		}
		
		std::string jsonParm;
		StrucData2StrJson(_parmAreaName ,jsonParm);
		SetStringJsonParam(jsonParm);
		return true;
	}
	
	bool JsonScheduleParamArea::_buildAllParams4Jdoc(hl::json::document& mainDoc)
	{
		std::string temp_str;
		
		if(0 == _schParamSet.size())
		{
			DEBUG("build json param failed [areaId=%d, %s]: _paramSet.size()=0!!!", 
					_arType, _parmAreaName.c_str());
			return false;
		}

		if(false == JsonparamBase::Getdata4json_string(_jsonAreaKeyName, mainDoc, temp_str))
		{
			DEBUG("Get [%s] value failure!!!", _jsonAreaKeyName.c_str());
			return false;
		}

		if(false == IpcJParmManage::Instance().ChkAreaPNameExsit(temp_str))
		{
			DEBUG("ChkAreaPNameExsit %s:%s not exsit!!!", _jsonAreaKeyName.c_str(), temp_str.c_str());
			return false;
		}

		_pSched = new Schedule_Data(_arType);
		if(NULL == _pSched)
		{
			DEBUG("new Schedule_Data (%s) called failure!!!", _parmAreaName.c_str());
			return false;
		}
		
		if(false == _pSched->Parsedata2struct(mainDoc))
		{
			DEBUG("Parsedata2struct (%s) called failure!!!", _parmAreaName.c_str());
		}
		return true;
	}

	bool JsonScheduleParamArea::StrucData2StrJson(std::string areaName, std::string& strJson)
	{
		hl::json::document tdoc;
		hl::json::Value tareaKeyNameVal(_jsonAreaKeyName.c_str(), tdoc.GetAllocator());
		tdoc.AddMember(tareaKeyNameVal, areaName, tdoc.GetAllocator());

		hl::json::Value tVal;
		_pSched->ToJsonObject(tdoc, tVal);
		tdoc.AddMember("schData", tVal, tdoc.GetAllocator());

		rapidjson::StringBuffer buffer;
		rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
		tdoc.Accept(writer);
		strJson = buffer.GetString();		 

		return true;
	}

	bool JsonScheduleParamArea::GetBaseScheduleParameter(unsigned int jschtype, std::vector<schedule_group_data> &param, unsigned char chn, int opertype)
	{
		boost::shared_ptr<const IpcSysJsonPara::SchedTypeData> sp_sched = _pSched->GetSchedData(jschtype, chn);
		if(!sp_sched)
		{
			DEBUG("GetBaseScheduleParameter (%s) called failure!!!",
					IpcJParmManage::Instance().GetSchParmStructName(jschtype).c_str());
			return false;
		}

		if(opertype == 0)
		{
			SchedWeek Week;
			int Etype = _pSched->_schTypeJudge(jschtype);
			_pSched->_HandleschDefdata(Etype, Week);
			Week.GetData(param);
		}
		else
		{
			param = sp_sched->_week._data;
		}
		return true;
	}


	bool JsonScheduleParamArea::SetBaseScheduleParameter(unsigned int jschtype, std::vector<schedule_group_data> &param, unsigned char chn)
	{
		boost::shared_ptr<IpcSysJsonPara::SchedTypeData> sp_sched = _pSched->GetSchedData(jschtype, chn);
		if(!sp_sched)
		{
			DEBUG("GetBaseScheduleParameter (%s) called failure!!!",
					IpcJParmManage::Instance().GetSchParmStructName(jschtype).c_str());
			return false;
		}
		sp_sched->_week._data = param;
		
		Schedule::Instance()->UpdataSchedule(chn,jschtype,sp_sched->_week._data); 
		
		return true;
	}

	bool JsonScheduleParamArea::GetBaseScheduleParameterGrp(unsigned int grpid, unsigned int jschtype, std::vector<schedule_group_data>& param, unsigned char chn)
	{
		boost::shared_ptr<IpcSysJsonPara::SchedTypeData> sp_sched = _pSched->GetSchedData(jschtype, chn);
		if(!sp_sched)
		{
			DEBUG( "GetBaseScheduleParameter (%s) called failure!!!",
					IpcJParmManage::Instance().GetSchParmStructName(jschtype).c_str());
			return false;
		}
		
		sp_sched->_week.GetData(grpid,param);
		return true;
	}		

	bool JsonScheduleParamArea::SetBaseScheduleParameterGrp(unsigned int grpid, unsigned int jschtype, std::vector<schedule_group_data>& param, unsigned char chn)
	{
		boost::shared_ptr<IpcSysJsonPara::SchedTypeData> sp_sched = _pSched->GetSchedData(jschtype, chn);
		if(!sp_sched)
		{
			DEBUG( "GetBaseScheduleParameter (%s) called failure!!!",
					IpcJParmManage::Instance().GetSchParmStructName(jschtype).c_str());
			return false;
		}

		
		sp_sched->_week.SetData(grpid,param);

		
		Schedule::Instance()->GrpUpdataSchedule(chn,jschtype,grpid,param); 
		return true;
	}

	bool JsonScheduleParamArea::GroupListToSchBit(RS_U8 param[8][48], std::vector<schedule_group_data>& SchList)
	{
		for(int i = 0;i<SchList.size();i++)
		{
			for(int j = 0;j <7;j++)
			{
				if(SchList[i]._enable && CHK_BIT_UNINT(&SchList[i]._weekday, j)) 
				{
					int firstpos =SchList[i]._start_time/30;
					int endpos = SchList[i]._end_time/30;
					for(int k  = firstpos;k<=endpos;k++)
					{
						param[j][k] = 1;
					}
						
				}
			}
		}

		return true;
	}

	bool JsonScheduleParamArea::SchBitToGroupList(RS_U8 param[8][48], std::vector<schedule_group_data>& SchList)
	{
		std::map<int,schedule_group_data> grmp;
		int groud_num = 0;
		for(int i =0;i<=WK_SATURDAY;i++)
		{
			if(groud_num >=8)
						break;
			int firstpos = 0,endpos = 0;
			bool loop = true;
			
			for(int j = 0;j<48;j++)
			{
				if(param[i][j] && loop)
				{
					loop = false;
					firstpos = j;
				}
				else if((!param[i][j] || j == 47) && !loop)
				{
					endpos = j;
					if(j == 47)
						endpos = 48;
					loop = true;
					

					bool flag = false;
					int weekday;
					for(int k =0;k<grmp.size();k++) 
					{
						if(grmp[k]._start_time == firstpos && grmp[k]._end_time == endpos -1)
						{
							flag = true;
							SET_BIT_UNINT(&grmp[k]._weekday , i);
						}
						
					}

					if(!flag)
					{
						SET_BIT_UNINT(&weekday, i);
						schedule_group_data data(1,weekday,firstpos,endpos-1);
						grmp[groud_num] = data;
						groud_num++;
						if(groud_num >=8)
							break;
					}
				}
			}
		}

		for(int i = 0;i<grmp.size();i++)
		{
			schedule_group_data data(grmp[i]._enable,grmp[i]._weekday,grmp[i]._start_time*30,grmp[i]._end_time*30);
			SchList.push_back(data);
		}
		return true;
	}


	bool JsonScheduleParamArea::SetBaseScheduleParameter(unsigned int jschtype, RS_U8 param[8][48], unsigned char chn)
	{
		boost::shared_ptr<IpcSysJsonPara::SchedTypeData> sp_sched = _pSched->GetSchedData(jschtype, chn);
		if(!sp_sched)
		{
			DEBUG("GetBaseScheduleParameter (%s) called failure!!!",
					IpcJParmManage::Instance().GetSchParmStructName(jschtype).c_str());
			return false;
		}

		std::vector<schedule_group_data> data;
		SchBitToGroupList(param, data);
		sp_sched->_week._data = data;

		
		Schedule::Instance()->UpdataSchedule(chn,jschtype,sp_sched->_week._data);
		
		return true;
	}

	
	bool JsonScheduleParamArea::GetBaseScheduleParameter(unsigned int jschtype, RS_U8 param[8][48], unsigned char chn)
	{
		boost::shared_ptr<IpcSysJsonPara::SchedTypeData> sp_sched = _pSched->GetSchedData(jschtype, chn);
		if(!sp_sched)
		{
			DEBUG( "GetBaseScheduleParameter (%s) called failure!!!",
					IpcJParmManage::Instance().GetSchParmStructName(jschtype).c_str());
			return false;
		}
		
		GroupListToSchBit(param,sp_sched->_week._data );
		
		return true;
	}

	bool JsonScheduleParamArea::GetBaseScheduleParameterGrp(unsigned int grpid, unsigned int jschtype, RS_U8 param[8][48], unsigned char chn)
	{
		boost::shared_ptr<IpcSysJsonPara::SchedTypeData> sp_sched = _pSched->GetSchedData(jschtype, chn);
		if(!sp_sched)
		{
			DEBUG("GetBaseScheduleParameter (%s) called failure!!!",
					IpcJParmManage::Instance().GetSchParmStructName(jschtype).c_str());
			return false;
		}
		
		GroupListToSchBit(param,sp_sched->_week._data );
		return true;
	}		

	bool JsonScheduleParamArea::SetBaseScheduleParameterGrp(unsigned int grpid, unsigned int jschtype, RS_U8 param[8][48], unsigned char chn)
	{
		boost::shared_ptr<IpcSysJsonPara::SchedTypeData> sp_sched = _pSched->GetSchedData(jschtype, chn);
		if(!sp_sched)
		{
			DEBUG( "GetBaseScheduleParameter (%s) called failure!!!",
					IpcJParmManage::Instance().GetSchParmStructName(jschtype).c_str());
			return false;
		}

		std::vector<schedule_group_data> data;
		SchBitToGroupList(param, data);
		sp_sched->_week._data = data;

		
		//Schedule::Instance()->UpdataSchedule((unsigned int)chn,jschtype,grpid,sp_sched->_week._data);
		return true;
	}

	bool JsonScheduleParamArea::CheckBaseScheduleParameterGrp(unsigned int grpid, unsigned int jschtype, unsigned int weekIndex, unsigned int halfHourIndex, unsigned char chn)
	{
		boost::shared_ptr<const IpcSysJsonPara::SchedTypeData> sp_sched = _pSched->GetSchedData(jschtype, chn);
		if(!sp_sched)
		{
			DEBUG("GetBaseScheduleParameter (%s) called failure!!!",
					IpcJParmManage::Instance().GetSchParmStructName(jschtype).c_str());
			return false;
		}
		
		return sp_sched->_weeks[weekIndex].TestBit(grpid, halfHourIndex) ? 1:0;
	}

	bool JsonScheduleParamArea::DefaultBaseScheduleParameter(std::vector<unsigned int> DefaultScheduleVec, unsigned char chn)
	{
		for(auto it = DefaultScheduleVec.begin(); it != DefaultScheduleVec.end(); it++)
		{
			boost::shared_ptr<IpcSysJsonPara::SchedTypeData> sp_sched = _pSched->GetSchedData(*it, chn);
			if(!sp_sched)
			{
				continue;
			}

			SchedWeek Week;
			int Etype = _pSched->_schTypeJudge(*it);
			_pSched->_HandleschDefdata(Etype, Week);

			sp_sched->SetWeeksData(Week);
			
			Schedule::Instance()->UpdataSchedule(chn,sp_sched->_schedluType,Week._data);
		}
		return true;
	}

	bool JsonScheduleParamArea::DefaultBaseScheduleParameter(unsigned int jschtype, unsigned char chn)
	{
		boost::shared_ptr<IpcSysJsonPara::SchedTypeData> sp_sched = _pSched->GetSchedData(jschtype, chn);
		if(!sp_sched)
		{
			return false;
		}

		SchedWeek Week;
		int Etype = _pSched->_schTypeJudge(jschtype);
		_pSched->_HandleschDefdata(Etype, Week);

		sp_sched->SetWeeksData(Week);
		
		Schedule::Instance()->UpdataSchedule(chn,jschtype,Week._data);
		return true;
	}
	
	bool JsonScheduleParamArea::CheckBaseScheduleParameter(unsigned int jschtype, unsigned int weekIndex, unsigned int halfHourIndex, unsigned char chn)
	{
		boost::shared_ptr<const IpcSysJsonPara::SchedTypeData> sp_sched = _pSched->GetSchedData(jschtype, chn);
		if(!sp_sched)
		{
			DEBUG("GetBaseScheduleParameter (%s) called failure!!!",
					IpcJParmManage::Instance().GetSchParmStructName(jschtype).c_str());
			return false;
		}

		return sp_sched->_weeks[weekIndex].TestBit(halfHourIndex);
	}
/*********************	JsonScheduleParamArea end*************/


/*********************	Schedule end*************/

}
