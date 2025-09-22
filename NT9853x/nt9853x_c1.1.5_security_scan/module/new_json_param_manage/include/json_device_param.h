#ifndef __JSON_DEVICE_PARAM_H__
#define __JSON_DEVICE_PARAM_H__
#include "json_param.h"
#include "json_param_class.h"

namespace IpcSysJsonPara
{
	struct StorageDevParam_Data: public JsonparamBase
	{
		StorageDevParam_t _deviceStorageDevPm;
		
		StorageDevParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_deviceStorageDevPm); }		
	};

	struct Ptz_Set_Data: public JsonparamBase
	{
		Ptz_Set_t _devicePtzPm;
		
		Ptz_Set_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_devicePtzPm); }		
	};

	struct PresetInfoParam_Data: public JsonparamBase
	{
		PresetInfoParam_t _devicePresetInfoPm;
		
		PresetInfoParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_devicePresetInfoPm); }		
	};

	struct FishEyeParam_Data: public JsonparamBase
	{
		FishEyeParam_t _deviceFishEyePm[MAX_CHN_NUM];

		FishEyeParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_deviceFishEyePm); }		
		virtual bool GetParamDataIsArray();
		virtual void *NewParamStructPtr();
	};

	struct FloodLightParam_Data: public JsonparamBase
	{
		FloodLightParam_t _deviceFloodLightPm[MAX_CHN_NUM];
		
		FloodLightParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_deviceFloodLightPm); }		
		virtual bool GetParamDataIsArray();
		virtual void *NewParamStructPtr();
	};
#ifdef _SUPPORT_CLOUDSTORAGE_
	struct NewCloudStorage_Data: public JsonparamBase
	{
		NewCloudStorage_t _deviceNewCloudStoragePm;
		
		NewCloudStorage_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_deviceNewCloudStoragePm); }
	};
#endif
	#ifdef _SUPPORT_URMETHTTP_
	struct UrmetHttpParam_Data: public JsonparamBase
	{
		UrmetHttpParam_t _deviceUrmetHttpPm;
		
		UrmetHttpParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_deviceUrmetHttpPm); }		
	private:
		bool Add2UrmetHttpMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					UrmetNotificationParam_t *param, int num);
		bool Getdata4json_UrmetHttp(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					UrmetNotificationParam_t *param, int num);
	};
	#endif
	
	#ifdef _SUPPORT_NETHDD_
	struct NASDeviceInfo_Data: public JsonparamBase
	{
		NASDeviceInfo_t _deviceNASDevicePm;
		
		NASDeviceInfo_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_deviceNASDevicePm); }		
	private:
		bool Add2NetHddInfoMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					NetworkHddInfo_t *pnet, int num);
		bool Getdata4json_NetHddInfo(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					NetworkHddInfo_t *pnet, int num);
	};
	#endif

	#ifdef __RS_DOME__
	struct PtzScheduleSet_Data: public JsonparamBase
	{
		PtzScheduleSet_t _devicePtzSchedulePm;
		
		PtzScheduleSet_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_devicePtzSchedulePm); }
		private:
		bool Getdata4json_PtzScheduleTasks(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					PtzScheduleTasks_t (*pTasks)[48], int x, int y);
		bool Add2PtzScheduleTasksMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					PtzScheduleTasks_t (*pTasks)[48], int x, int y);		
	};
	
	struct PTZ_INFO_Data: public JsonparamBase
	{
		PTZ_INFO_S _devicePtzinfoPm;
		
		PTZ_INFO_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_devicePtzinfoPm); }	
	private:
		bool Getdata4json_PTZPOINT(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					PTZ_POINT_T *ppoint, int num);
		bool Add2PTZpointMember(const std::string& fName, hl::json::document& jsonDoc, hl::json::Value& jVal,
					PTZ_POINT_T *ppoint, int num);
	
	};
	#endif
	
	struct CustomRecordParm_Data: public JsonparamBase
	{
		CustomRecordParm_t _deviceCustomRecordPm;
		
		CustomRecordParm_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(CustomRecordParm_t); }		
	};

	struct MobilePush_Data: public JsonparamBase
	{
		MobilePush_t _mobilePushPm[MAX_CHN_NUM];
		
		MobilePush_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_mobilePushPm); }	
		virtual bool GetParamDataIsArray();
		virtual void *NewParamStructPtr();
	};

	struct DoorLockParam_Data: public JsonparamBase
	{
		DoorLockParam_t _deviceDoorLockPm;
		
		DoorLockParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_deviceDoorLockPm); }		
	};
}
#endif
