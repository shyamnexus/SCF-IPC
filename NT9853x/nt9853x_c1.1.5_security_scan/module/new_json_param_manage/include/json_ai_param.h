#ifndef __JSON_AI_PARAM_H__
#define __JSON_AI_PARAM_H__
#include "json_param.h"
#include "json_param_class.h"

namespace IpcSysJsonPara
{
	struct PerimeterLineParam_Data: public JsonparamBase
	{
		PerimeterLineParam_t _alarmlcdPm[MAX_CHN_NUM];
		
		PerimeterLineParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_alarmlcdPm); }		
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();	
		virtual void GetParamStructDefaultData(void *param);
	};

	struct PerimeterParam_Data: public JsonparamBase
	{
		PerimeterParam_t _alarmpidPm[MAX_CHN_NUM];
		
		PerimeterParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_alarmpidPm); }		
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();	
		virtual void GetParamStructDefaultData(void *param);
	};

	struct OscParam_t_Data: public JsonparamBase
	{
		OscParam_t _alarmsodPm[MAX_CHN_NUM];
		
		OscParam_t_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_alarmsodPm); }		
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();	
		virtual void GetParamStructDefaultData(void *param);
	};

	struct ParamPdfdcc_Base
	{
		PDFDCCParam_t _alarm_Intpdfdcc[MAX_CHN_NUM];

		ParamPdfdcc_Base(){};
		bool Parsedata2Basestruct(std::string& tTypeName, hl::json::document& jsonDoc, int Chn = 0);
		bool ToJsonObject_Base(hl::json::document& jsonDoc, hl::json::Value& jsonVal, int itmpChn = 0);
		
		virtual bool Parsedata2UnionStruct(std::string& tTypeName, hl::json::document& jsonDoc, int Chn = 0) = 0;
		virtual bool ToJsonObject4Union(hl::json::document& jsonDoc, hl::json::Value& jsonVal, int itmpChn = 0) = 0;
	};

	struct ParamPdfd_Base:  public JsonparamBase, public ParamPdfdcc_Base
	{
		ParamPdfd_Base(RS_U32 type):JsonparamBase(type){};

		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_alarm_Intpdfdcc); }
		
		virtual bool Parsedata2UnionStruct(std::string& tTypeName, hl::json::document& jsonDoc, int itmpChn = 0);
		virtual bool ToJsonObject4Union(hl::json::document& jsonDoc, hl::json::Value& jsonVal, int itmpChn = 0);
	};

	struct FDAlarmParam_Data:  public ParamPdfd_Base
	{
		FDAlarmParam_Data();
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();
		virtual void GetParamStructDefaultData(void *param);	
	};

	struct PDAlarmParam_Data:public ParamPdfd_Base
	{
		PDAlarmParam_Data();
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();	
		virtual void GetParamStructDefaultData(void *param);
	};

	struct CCAlarmParam_Data: public JsonparamBase, public ParamPdfdcc_Base
	{
		CCAlarmParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_alarm_Intpdfdcc); }
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();	
		virtual void GetParamStructDefaultData(void *param);

		virtual bool Parsedata2UnionStruct(std::string& tTypeName, hl::json::document& jsonDoc, int itmpChn = 0);
		virtual bool ToJsonObject4Union(hl::json::document& jsonDoc, hl::json::Value& jsonVal, int itmpChn = 0);
	};

	struct MultiTypeRecParam_t_Data: public JsonparamBase
	{
		MultiTypeRecParam_t _alarmMtrPm[MAX_CHN_NUM];
		
		MultiTypeRecParam_t_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_alarmMtrPm); }		
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();	
		virtual void GetParamStructDefaultData(void *param);
	};
	struct HeatMapParam_Data: public JsonparamBase
	{
		HeatMapParam_t _alarmHmPm[MAX_CHN_NUM];
		
		HeatMapParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_alarmHmPm); }	
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();	
		virtual void GetParamStructDefaultData(void *param);
	};

	struct CDQDParam_Base: public JsonparamBase
	{
		CDQDParam_t _alarmCDQDPm[MAX_CHN_NUM];
		
		CDQDParam_Base(RS_U32 type):JsonparamBase(type){};
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_alarmCDQDPm); }		
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();	
	};
	
	struct CDParam_Dara: public CDQDParam_Base
	{
		CDParam_Dara();
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual bool SetDefaultParam(void);
		virtual bool SetDefaultParam(unsigned char chn);
		virtual void GetParamStructDefaultData(void *param);
	};

	struct QDParam_Dara: public CDQDParam_Base
	{
		QDParam_Dara();
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual bool SetDefaultParam(void);
		virtual bool SetDefaultParam(unsigned char chn);
		virtual void GetParamStructDefaultData(void *param);
	};

	struct LPDParam_Data: public JsonparamBase
	{
		LPDParam_t _alarmLPDPm[MAX_CHN_NUM];
		
		LPDParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool ValidateParam();
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_alarmLPDPm); }		
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();	
		virtual void GetParamStructDefaultData(void *param);
	};

	struct RSDParam_Data: public JsonparamBase
	{
		RSDParam_t _alarmRSDPm[MAX_CHN_NUM];
		
		RSDParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool ValidateParam();
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_alarmRSDPm); }		
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();	
		virtual void GetParamStructDefaultData(void *param);
	};

	struct AIFuncSchedParam_Data: public JsonparamBase
	{
		AIFuncSchedParam_t _jsonAischPm[MAX_CHN_NUM];
		
		AIFuncSchedParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool ValidateParam();
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_jsonAischPm); }		
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();	
	};

	struct Aifaceatd_Data:public JsonparamBase	 
	{
		Aifaceatd_Param_t _jsonFaceatdPm[MAX_CHN_NUM];
		
		Aifaceatd_Data();
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ValidateParam();
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_jsonFaceatdPm); }	

	};

	struct FaceAttribute_Data:public JsonparamBase
	{
		FaceAttribute_Param_t _jsonexFaceAttributePm[MAX_CHN_NUM];

		FaceAttribute_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool ValidateParam();
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_jsonexFaceAttributePm); }		
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();	
			
	};

	struct IntrusionParam_Data: public JsonparamBase
	{
		IntrusionParam_t _alarmIntrusionPm[MAX_CHN_NUM];
		
		IntrusionParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_alarmIntrusionPm); }	
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();	
		virtual void GetParamStructDefaultData(void *param);
	};

	struct RegionEnterExitParam_Base:  public JsonparamBase
	{
		RegionEnterExitParam_t _alarm_RegEntExt[MAX_CHN_NUM];

		RegionEnterExitParam_Base(RS_U32 type):JsonparamBase(type){};
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_alarm_RegEntExt); }		
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();	
	};

	struct RegionEntranceParam_Data:  public RegionEnterExitParam_Base
	{
		RegionEntranceParam_Data();
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual void GetParamStructDefaultData(void *param);
	};

	struct RegionExitingParam_Data:  public RegionEnterExitParam_Base
	{
		RegionExitingParam_Data();
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual void GetParamStructDefaultData(void *param);
	};
}
#endif