#ifndef __JSON_SYSTEM_PARAM_H__
#define __JSON_SYSTEM_PARAM_H__

#include "json_param.h"
#include "json_param_class.h"

namespace IpcSysJsonPara
{
	struct SysGeneralParam_Data: public JsonparamBase
	{
		SysGeneralParam_t _generalPm;
		
		SysGeneralParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_generalPm); }
		#ifdef _SUPPORT_CUSTOM_CONFIG_
		virtual bool SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn = 0xff);	
		virtual bool ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam);
		#endif
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual void GetParamStructDefaultData(void *param);
	};

	struct NtpParam_Data: public JsonparamBase
	{		
		NtpParam_t _ntpPm;

		NtpParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_ntpPm); }
		#ifdef _SUPPORT_CUSTOM_CONFIG_
		virtual bool SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn = 0xff);	
		virtual bool ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam);
		#endif
	};

	struct DstParam_Data: public JsonparamBase
	{
		DstParam_t _dstparam;

		DstParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_dstparam); }
		#ifdef _SUPPORT_CUSTOM_CONFIG_
		virtual bool SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn = 0xff);	
		virtual bool ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam);
		#endif
	};
	
	struct CameraParam_Base: public JsonparamBase
	{
		CameraParam_t _cameraparam[MAX_CHN_NUM];

		CameraParam_Base(RS_U8 u8type):JsonparamBase(u8type) {};
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_cameraparam); }
		virtual bool GetParamDataIsArray();
		virtual void *NewParamStructPtr();
	};

	
	struct CameraParam_Data:public CameraParam_Base
	{
		CameraParam_Data(void):CameraParam_Base(TYPE_SYSTEM_CAMERA){
			rs_memset_s(_cameraparam, sizeof(_cameraparam), 0, sizeof(_cameraparam));
		}
		bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		#ifdef _SUPPORT_CUSTOM_CONFIG_
		virtual bool SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn = 0xff);	
		virtual bool ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam);
		#endif
	};
	
	struct CameraParam_Night:public CameraParam_Base
	{
		CameraParam_Night(void):CameraParam_Base(TYPE_SYSTEM_CAMERA_NIGHT){
			rs_memset_s(_cameraparam, sizeof(_cameraparam), 0, sizeof(_cameraparam));
		}
		bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
	};

	struct UserParam_Data: public JsonparamBase
	{
		UserParam_t _userPm[MAX_USER_NUM];
		std::map<std::string, int> map_userName;
		
		UserParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_userPm); }
		#ifdef _SUPPORT_CUSTOM_CONFIG_
		virtual bool SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn = 0xff);	
		virtual bool ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam);
		#endif
		virtual bool GetParamDataIsArray();
		virtual void *NewParamStructPtr();
	};
	
	struct LogcollectParam_Data: public JsonparamBase
	{		
		LogCollectParam_t _logcollectPm;

		LogcollectParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_logcollectPm); }
	};

	struct ThermalCameraParam_Data: public JsonparamBase
	{
		ThermalCameraParam_t _ThermalCameraPm;

		ThermalCameraParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_ThermalCameraPm); }

		private:
		bool Getdata4json_Rectarr(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal, Rect_t *prect);
		bool Add2RectarrMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal, Rect_t *prect);
	};
	
#ifdef _SUPPORT_URMETFOCUS_
	struct AutoFocusInfo_Data: public JsonparamBase
	{
		_AUTO_FOCUS_INFO_T_ _autofocusaram[MAX_CHN_NUM];

		AutoFocusInfo_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_autofocusaram); }
		virtual bool GetParamDataIsArray();
		virtual void *NewParamStructPtr();
	};
#else
	struct AutoFocusInfo_Data: public JsonparamBase
	{
		_AUTO_FOCUS_INFO_T_ _autofocusaram[MAX_CHN_NUM];

		AutoFocusInfo_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_autofocusaram); }
		virtual bool GetParamDataIsArray();
		virtual void *NewParamStructPtr();
	};
#endif

	struct CONSUMERINFO_PARAM_Data: public JsonparamBase
	{
		ConsumerInfoParam_t _ConsumerInfoTPm;

		CONSUMERINFO_PARAM_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
        unsigned int GetStructSize() { return sizeof(_ConsumerInfoTPm); }
	};
}

#endif
