#ifndef __JSON_EVENT_PARAM_H__
#define __JSON_EVENT_PARAM_H__
#include "json_param.h"
#include "json_param_class.h"

namespace IpcSysJsonPara
{
	struct IOParam_Data: public JsonparamBase
	{
		IOParam_t _alarmioPm[MAX_ALARMIO_GROUPNUM];
		
		IOParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_alarmioPm); }	
		#ifdef _SUPPORT_CUSTOM_CONFIG_
		virtual bool SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn = 0xff);	
		virtual bool ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam);
		#endif
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();
	};

	struct EventMotionParam_Data: public JsonparamBase
	{
		EventMotionParam_t _alarmeventmotionPm[MAX_CHN_NUM];
		
		EventMotionParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_alarmeventmotionPm); }		
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();
	};
	struct DisarmingAlarmParam_Data: public JsonparamBase
	{
		AlarmDisarming_Param_t _alarmDisarmingPm;
		
		DisarmingAlarmParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() {return sizeof(_alarmDisarmingPm); }		
	};

	struct MotionParam_Data: public JsonparamBase
	{
		MotionParam_t _alarmmotionPm[MAX_CHN_NUM];
		
		MotionParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_alarmmotionPm); }		
		#ifdef _SUPPORT_CUSTOM_CONFIG_
		virtual bool SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn = 0xff);	
		virtual bool ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam);
		#endif
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();
		virtual void GetParamStructDefaultData(void *param);
	};

	struct ODParam_Data: public JsonparamBase
	{
		ODParam_t _alarmodPm[MAX_CHN_NUM];
		
		ODParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_alarmodPm); }		
		#ifdef _SUPPORT_CUSTOM_CONFIG_
		virtual bool SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn = 0xff);	
		virtual bool ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam);
		#endif
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();
		virtual void GetParamStructDefaultData(void *param);
	};

	struct NetAbnormalParam_Data: public JsonparamBase
	{
		NetAbnormalParam_t _alarmAbnormalPm;
		
		NetAbnormalParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_alarmAbnormalPm); }		
	};

	struct MotionPirParam_Data: public JsonparamBase
	{
		MotionPirParam_t _alarmpirmotionPm[MAX_CHN_NUM];
		
		MotionPirParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_alarmpirmotionPm); }		
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();
		virtual void GetParamStructDefaultData(void *param);
	};
	
	struct SoundDetectionParam_Data: public JsonparamBase
	{
		SoundDetectionParam_t _alarmsounddetPm[MAX_CHN_NUM];
		
		SoundDetectionParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_alarmsounddetPm); }		
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();
		virtual void GetParamStructDefaultData(void *param);

	};

	struct FireDetectionParam_Data: public JsonparamBase
	{
		FireDetectionParam_t _alarmFireDetecPm;
		
		FireDetectionParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_alarmFireDetecPm); }		
		virtual bool SetChannelDefaultParam(void *param);
		virtual void GetParamStructDefaultData(void *param);
	};

	struct MeasureParam_Data: public JsonparamBase
	{
		MeasureParam_t _alarmMeasurePm;
		
		MeasureParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_alarmMeasurePm); }	
		virtual bool SetChannelDefaultParam(void *param);
		virtual void GetParamStructDefaultData(void *param);
		private:
		bool GetvalueData4json_MeasureRuleInfo(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					MeasureRuleInfo_t *pruleif, int num);
		bool Add2MeasureRuleInfoMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					MeasureRuleInfo_t *pruleif, int num);	
	
	};

	
	struct CombinedAlarmParam_Data: public JsonparamBase
	{
		CombinationAlarm_Param_t _alarmCombinedPm[MAX_COMBINEDALARM_NUM];
		
		CombinedAlarmParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { printf("3333333333333333333333333333");return sizeof(_alarmCombinedPm); }		
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();
	};
}
#endif

