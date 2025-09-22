#ifndef __JSON_EXPAND_PARAM_H__
#define __JSON_EXPAND_PARAM_H__
#include "json_param.h"
#include "json_param_class.h"

namespace IpcSysJsonPara
{	
	struct MobileInfo_Data:public JsondataString	/*	rspush	*/
	{
		std::string _mobStrInfo;

		MobileInfo_Data(const std::string& mobinfo = ""):JsondataString(TYPE_MOBILEINFO),
			_mobStrInfo(mobinfo) {}
		virtual const std::string& GetJsonString() {return _mobStrInfo;}
		virtual void SetJsonString(const std::string& strVal) {_mobStrInfo = strVal;}	
		void GetParamStructData(void *param) {std::string* temp=(std::string *)param; (*temp)=_mobStrInfo;}
		void SetParamStructData(void *param, unsigned char indexbit = 0) {std::string* temp=(std::string *)param;_mobStrInfo=(*temp);}
		bool SetDefaultParam(){_mobStrInfo.clear(); return true;};
	};

	struct PeekLioCfg_Data:public JsondataString	 
	{
	public:
		std::string _peekLioInfo;

		PeekLioCfg_Data(const std::string& peeklioInfo = ""):JsondataString(TYPE_PEEKLIOCFG),
			_peekLioInfo(peeklioInfo){}

		virtual const std::string& GetJsonString() {return _peekLioInfo;}
		virtual void SetJsonString(const std::string& strVal) {_peekLioInfo = strVal;}
		void GetParamStructData(void *param) {std::string* temp=(std::string *)param; (*temp)=_peekLioInfo;}
		void SetParamStructData(void *param, unsigned char indexbit = 0) {std::string* temp=(std::string *)param; _peekLioInfo=(*temp);}
		bool SetDefaultParam(){_peekLioInfo.clear(); return true;};
	};

	struct UserInfo_Data: public JsonparamBase
	{
		UserInfo_t _jsonUserinfoPm[MAX_USER_NUM];
		const RS_S8 *pcs8UserIndex[MAX_USER_NUM] = 
		{
		    "ADMIN",
		    "USER1",
		    "USER2",
		    "USER3",
		    "USER4",
			"USER5",
			"USER6"
		};
		
		UserInfo_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool ValidateParam();
		virtual bool SetDefaultParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_jsonUserinfoPm); }		
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();
	private:
		bool GetvalueData4json_LoginInfo(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					LoginInfo_t *puser, int num);
		bool Add2LoginInfoMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					LoginInfo_t *puser, int num);
	
	};

	struct PushMsgParam_Data: public JsonparamBase
	{
		PushMsgParam_t _jsonPushmsgPm[MAX_CHN_NUM];
		
		PushMsgParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool ValidateParam();
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_jsonPushmsgPm); }		
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();
	};

	#ifdef __RS_DOME__
	struct DomeParam_Data: public JsonparamBase
	{
		DomeParam_t _jsonDomePm;
		
		DomeParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool ValidateParam();
		virtual bool SetDefaultParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_jsonDomePm); }	
	private:
		bool Add2DomeTrackMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					DomeTrackParam_t *pdome);

		bool Getdata4json_DomeTrack(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					DomeTrackParam_t *pdome);

		bool Add2DomeWatchModeMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					DomeWatchModeParam_t *pdome);

		bool Getdata4json_DomeWatchMode(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					DomeWatchModeParam_t *pdome);

		bool Add2DomeTourMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					DomeTourParam_t *pdome);

		bool Getdata4json_DomeTour(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					DomeTourParam_t *pdome);

		bool Add2DomeLineScanMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					DomeLineScanParam_t *pdome);

		bool Getdata4json_DomeLineScan(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					DomeLineScanParam_t *pdome);

		bool Add2DomePatternScanMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					DomePatternScanParam_t *pdome);

		bool Getdata4json_DomePatternScan(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					DomePatternScanParam_t *pdome);

		bool Add2DomePtzPanTiltMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					DomePtzPanTiltParam_t *pdome);

		bool Getdata4json_DomePtzPanTilt(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					DomePtzPanTiltParam_t *pdome);

		bool Add2DomePointMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					DomePointParam_t *pdome);

		bool Getdata4json_DomePoint(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					DomePointParam_t *pdome);
					
		bool Add2DomePrivatePonitMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					PRIVATE_PTZ_POINT_T *pPrivate_point, int num);

		bool Add2DomePrivateMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					DomePrivateParam_t *pdome);

		bool Getdata4json_DomePrivatePoint(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					PRIVATE_PTZ_POINT_T *pPrivate_point, int num);

		bool Getdata4json_DomePrivate(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					DomePrivateParam_t *pdome);
					
		bool Add2DomeIntelligentMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					DomeIntelligentParam_t *pdome);

		bool Getdata4json_DomeIntelligent(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					DomeIntelligentParam_t *pdome);
	
	};
	#endif
	
	struct DeterrenceParam_Data: public JsonparamBase
	{
		DeterrenceParam_t _jsonDeterrencePm[MAX_CHN_NUM];
		
		DeterrenceParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool ValidateParam();
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_jsonDeterrencePm); }	
		virtual bool GetParamDataIsArray();	
		virtual void *NewParamStructPtr();	
		virtual void GetParamStructDefaultData(void *param);
	};

	struct RecoverPwd_Data:public JsonparamBase	 
	{
		RecoverPwd_Param_t _jsonRecoerpwdPm;
		RecoverPwd_Data();

		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool ValidateParam();
		virtual bool SetDefaultParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_jsonRecoerpwdPm); }		
	};


    struct LogBlockHead_Data: public JsonparamBase
    {
       LogBlockHead_t _LogBlockHeadPm;
    
       LogBlockHead_Data();
       virtual bool Parsedata2struct(hl::json::document& jsonDoc);
       virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
       virtual bool SetDefaultParam();
       virtual bool ValidateParam();
       virtual void GetParamStructData(void *param);
       virtual void SetParamStructData(void *param, unsigned char bit);
       virtual void *GetParamStructPtr();
	   unsigned int GetStructSize() { return sizeof(_LogBlockHeadPm); }      
    };
    
	struct ScheduleTemplate_Data: public JsonparamBase
	{
		ScheduleTemplate_t _ScheduleTemplatePm;

		ScheduleTemplate_Data();
		
		bool Getdata4json_Template(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal, schedule_group_data (*pTemplate)[SCHEDULE_TEMPLATE_COUNT][8], const int x, const int y);
		bool Add2TemplateMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal, schedule_group_data (*pTemplate)[SCHEDULE_TEMPLATE_COUNT][8], const int x, const int y);
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr(); 
		
	};

	struct BabyModeParam_Data: public JsonparamBase
	{
		BabyModeParam_t _jsonBabyModePm;
		
		BabyModeParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool ValidateParam();
		virtual bool SetDefaultParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_jsonBabyModePm); }	
	};
	
	struct LedStatusParam_Data: public JsonparamBase
	{
		LedStatusParam_t _jsonLedStatusPm;
		
		LedStatusParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool ValidateParam();
		virtual bool SetDefaultParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_jsonLedStatusPm); }	
	};
	
	struct PTZConsumerParam_Data: public JsonparamBase
	{
		PTZConsumerParam_t _jsonPTZConsumerPm;
		
		PTZConsumerParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool ValidateParam();
		virtual bool SetDefaultParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_jsonPTZConsumerPm); }	
		bool Add2KeepWatchInfo(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
				KeepWatchInfo_t *pkeepwatchinfo, int num);
		bool Getdata4json_KeepWatchInfo(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
			KeepWatchInfo_t *pkeepwatchinfo, int num);
	};
}
#endif

