#ifndef __JSON_RECORD_PARAM_H__
#define __JSON_RECORD_PARAM_H__
#include "json_param.h"
#include "json_param_class.h"

namespace IpcSysJsonPara
{
	struct RecGeneralParam_Data: public JsonparamBase
	{
		RecGeneralParam_t _recGeneralPm[MAX_CHN_NUM];

		RecGeneralParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_recGeneralPm); }		
		virtual bool GetParamDataIsArray();
		virtual void *NewParamStructPtr();
	};

	struct ColorParam_Base: public JsonparamBase
	{
		ColorParam_t _colorPm[MAX_CHN_NUM];

		ColorParam_Base(RS_U8 u8type):JsonparamBase(u8type) {};
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		//virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_colorPm); }		
		virtual bool GetParamDataIsArray();
		virtual void *NewParamStructPtr();
	};

	struct ColorParam_Data:public ColorParam_Base
	{
		ColorParam_Data(void):ColorParam_Base(TYPE_RECORD_COLOR){
			rs_memset_s(_colorPm, sizeof(_colorPm), 0, sizeof(_colorPm));}
		bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		#ifdef _SUPPORT_CUSTOM_CONFIG_
		virtual bool SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn = 0xff);	
		virtual bool ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam);
		#endif
	};

	struct ColorParam_BlackWhite:public ColorParam_Base
	{
		ColorParam_BlackWhite(void):ColorParam_Base(TYPE_BLACKWHITE_COLOR){
			rs_memset_s(_colorPm, sizeof(_colorPm), 0, sizeof(_colorPm));
		}
		bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		#ifdef _SUPPORT_CUSTOM_CONFIG_
		virtual bool SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn = 0xff);	
		virtual bool ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam);
		#endif
	};
	
	struct VolumeParam_Data: public JsonparamBase
	{
		VolumeParam_t _VolunmePm;

		VolumeParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_VolunmePm); }		
		#ifdef _SUPPORT_CUSTOM_CONFIG_
		virtual bool SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn = 0xff);	
		virtual bool ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam);
		#endif
	};

	struct CaptureParam_Data: public JsonparamBase
	{
		CaptureParam_t _capturePm[MAX_CHN_NUM];

		CaptureParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_capturePm); }		
		virtual bool GetParamDataIsArray();
		virtual void *NewParamStructPtr();
	};
}

#endif

