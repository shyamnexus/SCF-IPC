#ifndef __JSON_STREAM_PARAM_H__
#define __JSON_STREAM_PARAM_H__
#include "json_param.h"
#include "json_param_class.h"

namespace IpcSysJsonPara
{
	struct StreamParam_Base: public JsonparamBase
	{
		MainStreamParam_t _streamMainPm[MAX_CHN_NUM];
		
		StreamParam_Base(RS_U32 type):JsonparamBase(type){};
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		//virtual bool SetDefaultParam();
		// virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_streamMainPm); }
		virtual bool GetParamDataIsArray();
		virtual void *NewParamStructPtr();
	};

	struct MainStreamParam_Data: public StreamParam_Base
	{
		MainStreamParam_Data():StreamParam_Base(TYPE_STREAM_MAIN){
			rs_memset_s(_streamMainPm, sizeof(_streamMainPm), 0, sizeof(_streamMainPm));
		}
		
		virtual bool ValidateParam();
		bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual void GetParamStructDefaultData(void *param);
		#ifdef _SUPPORT_CUSTOM_CONFIG_
		virtual bool SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn = 0xff);	
		virtual bool ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam);
		#endif
	};

	struct AlarmStreamParam_Data: public StreamParam_Base
	{
		AlarmStreamParam_Data():StreamParam_Base(TYPE_STREAM_ALARM){
			rs_memset_s(_streamMainPm, sizeof(_streamMainPm), 0, sizeof(_streamMainPm));
		}
		
		virtual bool ValidateParam();
		bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual void GetParamStructDefaultData(void *param);
		#ifdef _SUPPORT_CUSTOM_CONFIG_
		virtual bool SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn = 0xff);	
		virtual bool ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam);
		#endif
	};

	struct SubStreamParam_Data: public JsonparamBase
	{
		SubStreamParam_t _streamSubPm[MAX_CHN_NUM];
		
		SubStreamParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_streamSubPm); }		
		#ifdef _SUPPORT_CUSTOM_CONFIG_
		virtual bool SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn = 0xff);	
		virtual bool ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam);
		#endif
		virtual bool GetParamDataIsArray();
		virtual void *NewParamStructPtr();
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual void GetParamStructDefaultData(void *param);
	};

	struct MobileStreamParam_Base: public JsonparamBase
	{
		MobileStreamParam_t _streamMobilePm[MAX_CHN_NUM];
		
		MobileStreamParam_Base(RS_U32 type):JsonparamBase(type){};
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		//virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_streamMobilePm); }		
		virtual bool GetParamDataIsArray();
		virtual void *NewParamStructPtr();
	};

	struct MobileStreamParam_Data: public MobileStreamParam_Base
	{
		MobileStreamParam_Data():MobileStreamParam_Base(TYPE_STREAM_MOBILE){
			rs_memset_s(_streamMobilePm, sizeof(_streamMobilePm), 0, sizeof(_streamMobilePm));
		}
		
		bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual void GetParamStructDefaultData(void *param);
		#ifdef _SUPPORT_CUSTOM_CONFIG_
		virtual bool SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn = 0xff);	
		virtual bool ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam);
		#endif
	};

	struct FourthStreamParam_Data: public MobileStreamParam_Base
	{
		FourthStreamParam_Data():MobileStreamParam_Base(TYPE_STREAM_FOURTH){
			rs_memset_s(_streamMobilePm, sizeof(_streamMobilePm), 0, sizeof(_streamMobilePm));
		}
		
		bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual void GetParamStructDefaultData(void *param);
	};

	struct CutAreaStream_Data: public JsonparamBase
	{
		CutAreaStream_t _streamCutPm[MAX_CHN_NUM];
		
		CutAreaStream_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_streamCutPm); }		
		virtual bool GetParamDataIsArray();
		virtual void *NewParamStructPtr();
	};
}
#endif
