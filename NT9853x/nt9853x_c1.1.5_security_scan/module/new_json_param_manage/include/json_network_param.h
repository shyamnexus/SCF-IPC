#ifndef __JSON_NETWORK_PARAM_H__
#define __JSON_NETWORK_PARAM_H__
#include "json_param.h"
#include "json_param_class.h"

namespace IpcSysJsonPara
{
	struct NetGeneralParam_Data: public JsonparamBase
	{
		NetGeneralParam_t _netGeneralPm;

		NetGeneralParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netGeneralPm); }		
		#ifdef _SUPPORT_CUSTOM_CONFIG_
		virtual bool SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn = 0xff);	
		virtual bool ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam);
		#endif
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual void GetParamStructDefaultData(void *param);
	};
	
	struct Net3GParam_Data: public JsonparamBase
	{
		Net3GParam_t _net3GPm;

		Net3GParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_net3GPm); }		
	};

	struct DdnsParam_Data: public JsonparamBase
	{
		DdnsParam_t _netDdnsPm;

		DdnsParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netDdnsPm); }		
		#ifdef _SUPPORT_CUSTOM_CONFIG_
		virtual bool SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn = 0xff);	
		virtual bool ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam);
		#endif
	};

	struct RtspParam_Data: public JsonparamBase
	{
		RtspParam_t _netRtspPm;

		RtspParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netRtspPm); }		
		#ifdef _SUPPORT_CUSTOM_CONFIG_
		virtual bool SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn = 0xff);	
		virtual bool ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam);
		#endif
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual void GetParamStructDefaultData(void *param);
	};

	struct P2PParam_Data: public JsonparamBase
	{
		P2PParam_t _netP2pPm;

		P2PParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netP2pPm); }		
	};
    
	struct P2PServerParam_Data: public JsonparamBase
	{
		P2P_ServerParam_t _netP2pServerPm;

		P2PServerParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netP2pServerPm); }		
	};

	struct FtpUpgradeParam_Data: public JsonparamBase
	{
		FtpUpgradeParam_t _netFtpupPm;

		FtpUpgradeParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netFtpupPm); }		
	};

	struct PushInfoParam_Data: public JsonparamBase
	{
		PushInfoParam_t _netPushinfoPm[MAX_PUSH_NUM];

		PushInfoParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool SetDefaultParam(unsigned char chn);
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netPushinfoPm); }		
		virtual bool GetParamDataIsArray();
		virtual void *NewParamStructPtr();
	};

	struct Ipv6setting_Data: public JsonparamBase
	{
		Ipv6setting_t _netIpv6Pm;

		Ipv6setting_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netIpv6Pm); }		
		private:
	#ifndef __PLATFORM_MTK_SSC335X__
		void Initipv6Addr(void);
	#endif
	};

	struct OnvifParam_Data: public JsonparamBase
	{
		OnvifParam_t _netOnvifPm;

		OnvifParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netOnvifPm); }		
	private:
		bool Getdata4json_onvifScope(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc, 
				OnvifDeviceScope_t* pScopearr, int num);
		bool Getdata4json_RelayOutput(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc, 
			OnvifRelayOutput_t* pScopearr);
		bool AddarrScopeMember(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc, 
			OnvifDeviceScope_t* pScopearr);
	};

	struct IpeyeParam_Data: public JsonparamBase
	{
		IpeyeParam_t _netIpeyePm;

		IpeyeParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netIpeyePm); }		
	};

	struct SnmpParam_Data: public JsonparamBase
	{
		SnmpParam_t _netSnmpPm;

		SnmpParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netSnmpPm); }
	private:
		bool Add2EncryptionParamMember(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc, 
			PEncryptionParam_t* pEncryption, int num);
		bool Getdata4json_EncryptionParam(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc, 
			PEncryptionParam_t* pEncryption, int num);
	};

	struct VVPushSubscripParam_Data: public JsonparamBase
	{
		VVPushSubscripParam_t _netVVpushPm;

		VVPushSubscripParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netVVpushPm); }		
	};

	struct HttpsParam_Data: public JsonparamBase
	{
		HttpsParam_t _nethttpsPm;

		HttpsParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_nethttpsPm); }		
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual void GetParamStructDefaultData(void *param);
	};

	struct HttpsFileParam_Data: public JsonparamBase
	{
		HttpsFileParam_t _nethttpsfilePm;

		HttpsFileParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_nethttpsfilePm); }		
	};

	struct NewEmailParam_Data: public JsonparamBase
	{
		NewEmailParam_t _netnewEmailPm;

		NewEmailParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netnewEmailPm); }		
	};

	struct NewFtpParam_Data: public JsonparamBase
	{
		NewFtpParam_t _netNewftpPm;

		NewFtpParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netNewftpPm); }		
	};

	struct MulticastParam_Data: public JsonparamBase
	{
		MulticastParam_t _netMulticastPm;

		MulticastParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netMulticastPm); }		
		virtual bool SetChannelDefaultParam(void* param, RS_U8 i);
		virtual void GetParamStructDefaultData(void *param);
	};

	struct CloudStorageParam_Data: public JsonparamBase
	{
		CloudStorageParam_t _netCloudstoPm;

		CloudStorageParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netCloudstoPm); }		
		#ifdef _SUPPORT_CUSTOM_CONFIG_
		virtual bool SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn = 0xff);	
		virtual bool ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam);
		#endif

	private:
		static bool AddvalueData2json_NewEmailParam(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			NewEmailParam_t* setdata);
 
		static bool GetvalueData4json_NewEmailParam(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			NewEmailParam_t* setdata);

		static bool AddvalueData2json_NewFtpParam(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			NewFtpParam_t* setdata);
 
		static bool GetvalueData4json_NewFtpParam(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			NewFtpParam_t* setdata);
	};
	
	struct Wireless_Data: public JsonparamBase
	{
		Wireless_t _netWifilessPm;

		Wireless_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netWifilessPm); }		
	};

	struct NewWifiParam_Data: public JsonparamBase
	{
		NewWifiParam_t _netNewWifiPm;

		NewWifiParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netNewWifiPm); }		
	};

	struct PlatformParam_Data: public JsonparamBase
	{
		PlatformParam_t _netplatfPm;

		PlatformParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netplatfPm); }		
	};

	struct MobileParam_Data: public JsonparamBase
	{
		MobileParam_t _netmobilePm;

		MobileParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netmobilePm); }		
	};
	
	struct NewIPFilterParam_Data: public JsonparamBase
	{
		NewIPFilterParam_t _netIPFilterPm;

		NewIPFilterParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netIPFilterPm); }
	private:
		 bool Getdata4json_filterList(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc, 
			NewFilterIPAddress_t* filterList, int num);
		 bool Add2filterListMember(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc, 
			NewFilterIPAddress_t* filterList, int num);
	};

	#ifdef _SUPPORT_NETWORK_IEEE8021X_
	struct NEW_IEEE8021XParam_Data: public JsonparamBase
	{
		NEW_IEEE8021XParam_t _netIEEE8021Xpm;

		NEW_IEEE8021XParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netIEEE8021Xpm); }
	private:
		bool Add2HttpsCustomParamMember(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc, 
			HttpsCustomCertificateParam_t* pHttpsCustom);
		bool Getdata4json_HttpsCustomParam(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc, 
			HttpsCustomCertificateParam_t* pHttpsCustom);
	};
	#endif
	
	#ifdef _SUPPORT_RTMP_
	struct NEW_RTMPParam_Data: public JsonparamBase
	{
		Rtmp_t _netRtmp;

		NEW_RTMPParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netRtmp); }
	};
	#endif

    #ifdef _SUPPORT_NETWORK_GB28181_
    struct NEW_GB28181_Data: public JsonparamBase
	{
		GB28181JsonParam_t _netGB28181;

		NEW_GB28181_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netGB28181); }
	};
    #endif

    struct RS485Param_Data: public JsonparamBase
	{
		RS485Param_t _netRS485Pm;

		RS485Param_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netRS485Pm); }
	};

    struct WiegandParam_Data: public JsonparamBase
	{
		WiegandParam_t _netWiegandPm;

		WiegandParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netWiegandPm); }
	};

    struct SIPParam_Data: public JsonparamBase
	{
		SIPParam_t _netSIPPm;

		SIPParam_Data();
		virtual bool Parsedata2struct(hl::json::document& jsonDoc);
		virtual bool ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal);
		virtual bool SetDefaultParam();
		virtual bool ValidateParam();
		virtual void GetParamStructData(void *param);
		virtual void SetParamStructData(void *param, unsigned char bit);
		virtual void *GetParamStructPtr();
		unsigned int GetStructSize() { return sizeof(_netSIPPm); }
        
	private:
		static bool GetvalueData4json_SIPAccountParam(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			SIPAccountParam_t* setdata);
		static bool AddvalueData2json_SIPAccountParam(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			SIPAccountParam_t* setdata);

        static bool GetvalueData4json_SIPRecipientParam(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			SIPRecipientParam_t* setdata);
		static bool AddvalueData2json_SIPRecipientParam(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			SIPRecipientParam_t* setdata);

	};

}
#endif

