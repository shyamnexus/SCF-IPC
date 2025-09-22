#ifndef __JSON_LIVE_PARAM_H__
#define __JSON_LIVE_PARAM_H__
#include "json_param.h"
#include "json_param_class.h"

namespace IpcSysJsonPara
{
	struct LiveGeneralParam_Data: public JsonparamBase
	{
	    LiveGeneralParam_t _LiveGeneralPm;

	    LiveGeneralParam_Data();
	    virtual bool Parsedata2struct(hl::json::document& jsonDoc);
	    virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
	    virtual bool SetDefaultParam();
	    virtual bool ValidateParam();
	    virtual void GetParamStructData(void *param);
	    virtual void SetParamStructData(void *param, unsigned char bit);
	    virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_LiveGeneralPm); }      
	};

	struct LiveOSDParam_Data: public JsonparamBase
    {
        OSDParam_t _LiveOsdPm[MAX_CHN_NUM][MAX_OSD_NUM];

        LiveOSDParam_Data();
        virtual bool Parsedata2struct(hl::json::document& jsonDoc);
        virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
        virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
        virtual bool ValidateParam();
        virtual void GetParamStructData(void *param);
        virtual void SetParamStructData(void *param, unsigned char bit);
        virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_LiveOsdPm); }      
		#ifdef _SUPPORT_CUSTOM_CONFIG_
		virtual bool SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn = 0xff);	
		virtual bool ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam);
		#endif
		virtual bool GetParamDataIsArray();
		virtual void *NewParamStructPtr();
    };

	struct CoverParam_Data: public JsonparamBase
	{
	   CoverParam_t _LiveCoverPm[MAX_CHN_NUM][MAX_COVER_NUM];

		CoverParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_LiveCoverPm); }  
		virtual bool GetParamDataIsArray();
		virtual void *NewParamStructPtr();
	};

	struct IntManageParam_Data: public JsonparamBase
    {
      IntManageParam_t _LiveIntManagePm[MAX_CHN_NUM];

		IntManageParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_LiveIntManagePm); }   
		virtual bool GetParamDataIsArray();
		virtual void *NewParamStructPtr();
    };

	struct PreviewCtrl_Data: public JsonparamBase
	{
		PreviewCtrl_t _LivePreviewCtrlPm[MAX_CHN_NUM];

		PreviewCtrl_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_LivePreviewCtrlPm); }     
		virtual bool GetParamDataIsArray();
		virtual void *NewParamStructPtr(); 
		#ifdef _SUPPORT_CUSTOM_CONFIG_
		virtual bool SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn = 0xff);	
		virtual bool ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam);
		#endif
	};
}
#endif
