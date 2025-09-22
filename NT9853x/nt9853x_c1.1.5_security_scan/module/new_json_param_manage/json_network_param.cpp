#include "json_network_param.h"
#include "json_param_manage.h"
#include "commonfunc.h"
#include "mainthread.h"
#include "cmder.h"
#include "flashmanage.h"
#include "upgrade.h"
#include "json_param_class.h"
#include "ftpuploader.h"
#include "pub_customer.h"
#include <boost/typeof/typeof.hpp>

namespace IpcSysJsonPara
{
	
/*********************	NetGeneralParam_Data start *****************/
	NetGeneralParam_Data::NetGeneralParam_Data():JsonparamBase(TYPE_NETWORK_GRNERAL)
	{
		rs_memset_s(&_netGeneralPm, sizeof(NetGeneralParam_t), 0, sizeof(NetGeneralParam_t));
	}
	
	bool NetGeneralParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
		
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{	
					Getdata4json_arr("IPAddr", jsonDoc, tMainVal, _netGeneralPm.IPAddr, sizeof(_netGeneralPm.IPAddr)/sizeof(_netGeneralPm.IPAddr[0]));
					Getdata4json_arr("Netmask", jsonDoc, tMainVal, _netGeneralPm.Netmask, sizeof(_netGeneralPm.Netmask)/sizeof(_netGeneralPm.Netmask[0]));
					Getdata4json_arr("Gateway", jsonDoc, tMainVal, _netGeneralPm.Gateway, sizeof(_netGeneralPm.Gateway)/sizeof(_netGeneralPm.Gateway[0]));	
					Getdata4json_arr("Dns1", jsonDoc, tMainVal, _netGeneralPm.Dns1, sizeof(_netGeneralPm.Dns1)/sizeof(_netGeneralPm.Dns1[0]));
					Getdata4json_arr("Dns2",jsonDoc,  tMainVal, _netGeneralPm.Dns2, sizeof(_netGeneralPm.Dns2)/sizeof(_netGeneralPm.Dns2[0]));
					Getdata4json_charstring("PPPOEuser", tMainVal, _netGeneralPm.PPPOEuser, sizeof(_netGeneralPm.PPPOEuser));
					Getdata4json_charstring("Password", tMainVal, _netGeneralPm.Password, sizeof(_netGeneralPm.Password));
					Getdata4json_int("NetworkMode", tMainVal, _netGeneralPm.NetworkMode);	
					Getdata4json_int("ClientPort", tMainVal, _netGeneralPm.ClientPort);
					Getdata4json_int("WebPort", tMainVal, _netGeneralPm.WebPort);
					Getdata4json_int("MobilePort", tMainVal, _netGeneralPm.MobilePort);
					Getdata4json_int("UseUPNP", tMainVal, _netGeneralPm.UseUPNP);
					Getdata4json_int("UPnP_TMEnable", tMainVal, _netGeneralPm.UPnP_TMEnable);
					Getdata4json_int("httpsPort", tMainVal, _netGeneralPm.httpsPort);	
					Getdata4json_int("httpEnable", tMainVal, _netGeneralPm.httpEnable);
					Getdata4json_int("httpsEnable", tMainVal, _netGeneralPm.httpsEnable);
					Getdata4json_int("u16ClientPortEx", tMainVal, _netGeneralPm.u16ClientPortEx);
					Getdata4json_int("u16WebPortEx", tMainVal, _netGeneralPm.u16WebPortEx);
					Getdata4json_int("u16httpsPortEx", tMainVal, _netGeneralPm.u16httpsPortEx);	
					Getdata4json_int("u16RtspPortEx", tMainVal, _netGeneralPm.u16RtspPortEx);
					Getdata4json_int("u8UPnPAuto", tMainVal, _netGeneralPm.u8UPnPAuto);
					Getdata4json_int("DnsType", tMainVal, _netGeneralPm.DnsType);
					Getdata4json_arr("NewUseUPNP", jsonDoc, tMainVal, _netGeneralPm.NewUseUPNP, sizeof(_netGeneralPm.NewUseUPNP)/sizeof(_netGeneralPm.NewUseUPNP[0]));	
					Getdata4json_arr("NewUPnPAuto", jsonDoc, tMainVal, _netGeneralPm.NewUPnPAuto, sizeof(_netGeneralPm.NewUseUPNP)/sizeof(_netGeneralPm.NewUseUPNP[0]));
					Getdata4json_int("VideoPwdTransferCloud", tMainVal, _netGeneralPm.VideoPwdTransfer);
					Getdata4json_int("AudioPwdTransferCloud", tMainVal, _netGeneralPm.AudioPwdTransfer);
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	
	bool NetGeneralParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		AddArrMember("IPAddr", jsonDoc, tobjVal, _netGeneralPm.IPAddr, sizeof(_netGeneralPm.IPAddr)/sizeof(_netGeneralPm.IPAddr[0]));
		AddArrMember("Netmask", jsonDoc, tobjVal, _netGeneralPm.Netmask, sizeof(_netGeneralPm.Netmask)/sizeof(_netGeneralPm.Netmask[0]));
		AddArrMember("Gateway", jsonDoc, tobjVal, _netGeneralPm.Gateway, sizeof(_netGeneralPm.Gateway)/sizeof(_netGeneralPm.Gateway[0]));
		AddArrMember("Dns1", jsonDoc, tobjVal, _netGeneralPm.Dns1, sizeof(_netGeneralPm.Dns1)/sizeof(_netGeneralPm.Dns1[0]));
		AddArrMember("Dns2", jsonDoc, tobjVal, _netGeneralPm.Dns2, sizeof(_netGeneralPm.Dns2)/sizeof(_netGeneralPm.Dns2[0]));
		Add2stringMember("PPPOEuser", tobjVal, jsonDoc, _netGeneralPm.PPPOEuser);
		Add2stringMember("Password", tobjVal, jsonDoc, _netGeneralPm.Password);
		tobjVal.AddMember("NetworkMode", _netGeneralPm.NetworkMode, jsonDoc.GetAllocator());
		tobjVal.AddMember("ClientPort", _netGeneralPm.ClientPort, jsonDoc.GetAllocator());
		tobjVal.AddMember("WebPort", _netGeneralPm.WebPort, jsonDoc.GetAllocator());
		tobjVal.AddMember("MobilePort", _netGeneralPm.MobilePort, jsonDoc.GetAllocator());
		tobjVal.AddMember("UseUPNP", _netGeneralPm.UseUPNP, jsonDoc.GetAllocator());
		tobjVal.AddMember("UPnP_TMEnable", _netGeneralPm.UPnP_TMEnable, jsonDoc.GetAllocator());
		tobjVal.AddMember("httpsPort", _netGeneralPm.httpsPort, jsonDoc.GetAllocator());
		tobjVal.AddMember("httpEnable", _netGeneralPm.httpEnable, jsonDoc.GetAllocator());
		tobjVal.AddMember("httpsEnable", _netGeneralPm.httpsEnable, jsonDoc.GetAllocator());
		tobjVal.AddMember("u16ClientPortEx", _netGeneralPm.u16ClientPortEx, jsonDoc.GetAllocator());
		tobjVal.AddMember("u16WebPortEx", _netGeneralPm.u16WebPortEx, jsonDoc.GetAllocator());
		tobjVal.AddMember("u16httpsPortEx", _netGeneralPm.u16httpsPortEx, jsonDoc.GetAllocator());
		tobjVal.AddMember("u16RtspPortEx", _netGeneralPm.u16RtspPortEx, jsonDoc.GetAllocator());
		tobjVal.AddMember("u8UPnPAuto", _netGeneralPm.u8UPnPAuto, jsonDoc.GetAllocator());
		tobjVal.AddMember("DnsType", _netGeneralPm.DnsType, jsonDoc.GetAllocator());
		AddArrMember("NewUseUPNP", jsonDoc, tobjVal, _netGeneralPm.NewUseUPNP, sizeof(_netGeneralPm.NewUseUPNP)/sizeof(_netGeneralPm.NewUseUPNP[0]));
		AddArrMember("NewUPnPAuto", jsonDoc, tobjVal, _netGeneralPm.NewUPnPAuto, sizeof(_netGeneralPm.NewUPnPAuto)/sizeof(_netGeneralPm.NewUPnPAuto[0]));
		tobjVal.AddMember("VideoPwdTransferCloud", _netGeneralPm.VideoPwdTransfer, jsonDoc.GetAllocator());
		tobjVal.AddMember("AudioPwdTransferCloud", _netGeneralPm.AudioPwdTransfer, jsonDoc.GetAllocator());

		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		return true;
	}
	
	bool NetGeneralParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
		RS_S32 MaxSwitch = 0;
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			SET_BIT_BYTE(&MaxSwitch, i);
		}

		if(strlen(_netGeneralPm.PPPOEuser) >sizeof(_netGeneralPm.PPPOEuser))
		{
			rs_memset_s(_netGeneralPm.PPPOEuser, sizeof(_netGeneralPm.PPPOEuser), 0, sizeof(_netGeneralPm.PPPOEuser));
			s8RetValue += -1;
		}
		if(strlen(_netGeneralPm.Password) > sizeof(_netGeneralPm.Password))
		{
			rs_memset_s(_netGeneralPm.Password, sizeof(_netGeneralPm.Password), 0, sizeof(_netGeneralPm.Password));
			s8RetValue += -1;
		}
#if !defined(_UI_5_0_)
		if(_netGeneralPm.NetworkMode >= NET3G)
		{
			_netGeneralPm.NetworkMode = STATIC;
			s8RetValue += -1;
		}
#endif
		if(CheckMaskAdress(_netGeneralPm.Netmask) == RS_FALSE)
		{
			if(_netGeneralPm.IPAddr[0] >=1 && _netGeneralPm.IPAddr[0] <= 126)
			{
				_netGeneralPm.Netmask[0] = 255;
				_netGeneralPm.Netmask[1] = 0;
				_netGeneralPm.Netmask[2] = 0;
				_netGeneralPm.Netmask[3] = 0;
			}
			if(_netGeneralPm.IPAddr[0] >=127 && _netGeneralPm.IPAddr[0] <= 191)
			{
				_netGeneralPm.Netmask[0] = 255;
				_netGeneralPm.Netmask[1] = 255;
				_netGeneralPm.Netmask[2] = 0;
				_netGeneralPm.Netmask[3] = 0;
			}
			if(_netGeneralPm.IPAddr[0] >=192 && _netGeneralPm.IPAddr[0] <= 255)
			{
				_netGeneralPm.Netmask[0] = 255;
				_netGeneralPm.Netmask[1] = 255;
				_netGeneralPm.Netmask[2] = 255;
				_netGeneralPm.Netmask[3] = 0;
			}
			s8RetValue += -1;
		}
		if(CheckIPadress(_netGeneralPm.IPAddr, _netGeneralPm.Netmask, _netGeneralPm.Gateway) == RS_FALSE)
		{
			_netGeneralPm.IPAddr[0] = 192;
			_netGeneralPm.IPAddr[1] = 168;
			_netGeneralPm.IPAddr[2] = 1;
			_netGeneralPm.IPAddr[3] = 2;
			rs_memset_s(_netGeneralPm.Netmask, sizeof(_netGeneralPm.Netmask), 0xff, sizeof(_netGeneralPm.Netmask));
            _netGeneralPm.Netmask[3] = 0;
			_netGeneralPm.Gateway[0] = 192;
			_netGeneralPm.Gateway[1] = 168;
			_netGeneralPm.Gateway[2] = 1;
			_netGeneralPm.Gateway[3] = 1;
			_netGeneralPm.Dns1[0] = 192;
			_netGeneralPm.Dns1[1] = 168;
			_netGeneralPm.Dns1[2] = 1;
			_netGeneralPm.Dns1[3] = 1;
			_netGeneralPm.Dns2[0] = 0;
			_netGeneralPm.Dns2[1] = 0;
			_netGeneralPm.Dns2[2] = 0;
			_netGeneralPm.Dns2[3] = 0;
			rs_memset_s(_netGeneralPm.PPPOEuser, sizeof(_netGeneralPm.PPPOEuser), 0, sizeof(_netGeneralPm.PPPOEuser));
			rs_memset_s(_netGeneralPm.Password, sizeof(_netGeneralPm.Password), 0, sizeof(_netGeneralPm.Password));

			s8RetValue += -1;
		}
		if(_netGeneralPm.ClientPort > 0xffff || _netGeneralPm.ClientPort <= 0)
		{
			_netGeneralPm.ClientPort = 9000;
			s8RetValue += -1;
		}
		if(_netGeneralPm.WebPort > 0xffff || _netGeneralPm.WebPort <= 0)
		{
			_netGeneralPm.WebPort = 80;
			s8RetValue += -1;
		}
		if(_netGeneralPm.MobilePort == 0xffff || _netGeneralPm.MobilePort == 0)
		{
			_netGeneralPm.MobilePort = 8000;
			s8RetValue += -1;
		}
		if(_netGeneralPm.UseUPNP > 1)
		{
			_netGeneralPm.UseUPNP = 0;
			s8RetValue += -1;
		}
		if(_netGeneralPm.UPnP_TMEnable> 1)
		{
			_netGeneralPm.UPnP_TMEnable = 0;
			s8RetValue += -1;
		}
		if(_netGeneralPm.u8UPnPAuto > 1)
		{
			_netGeneralPm.u8UPnPAuto = 1;
			s8RetValue += -1;
		}
		if(_netGeneralPm.u16ClientPortEx == 0xffff)
		{
			_netGeneralPm.u16ClientPortEx = 9000;
			s8RetValue += -1;
		}
		if(_netGeneralPm.u16WebPortEx == 0xffff)
		{
			_netGeneralPm.u16WebPortEx = 80;
			s8RetValue += -1;
		}
		if(_netGeneralPm.u16httpsPortEx == 0xffff)
		{
			_netGeneralPm.u16httpsPortEx = 443;
			s8RetValue += -1;
		}
		if(_netGeneralPm.u16RtspPortEx == 0xffff)
		{
			_netGeneralPm.u16RtspPortEx = 554;
			s8RetValue += -1;
		}
		//CDEBUG(DBG_COLOR_CYAN, "_netGeneralPm.VideoPwdTransfer=%d", _netGeneralPm.VideoPwdTransfer);
		if(_netGeneralPm.VideoPwdTransfer > MaxSwitch)
		{
			_netGeneralPm.VideoPwdTransfer = 0;
			s8RetValue += -1;
		}

		if(_netGeneralPm.AudioPwdTransfer > 1)
		{
			_netGeneralPm.AudioPwdTransfer = 0;
			s8RetValue += -1;
		}

		return s8RetValue < 0 ? false:true;
	}
	void NetGeneralParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_netGeneralPm), &_netGeneralPm, sizeof(_netGeneralPm));
	}
	void NetGeneralParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_netGeneralPm, sizeof(_netGeneralPm), param, sizeof(_netGeneralPm));
	}
	void *NetGeneralParam_Data::GetParamStructPtr()
	{
		return (void *)&_netGeneralPm;
	}

	#ifdef _SUPPORT_CUSTOM_CONFIG_
	bool NetGeneralParam_Data::SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn)
	{
#ifdef _UI_5_0_
		
		if(CustomConfig::Instance()->chkCustomparamMap(NetGeneralParam_t_NetworkMode_E))
		{
			_netGeneralPm.NetworkMode = 0;
        	SET_BIT(&_netGeneralPm.NetworkMode, pstCustomDefparam->NetGeneralParam_t_NetworkMode);
			CDEBUG(DBG_COLOR_BLUE, "default_custome", "_netGeneralPm.NetworkMode[%d]", _netGeneralPm.NetworkMode);
		}
		
#else
		if(CustomConfig::Instance()->chkCustomparamMap(NetGeneralParam_t_NetworkMode_E))
			_netGeneralPm.NetworkMode = (NetworkMode_E)pstCustomDefparam->NetGeneralParam_t_NetworkMode;
#endif
		if(CustomConfig::Instance()->chkCustomparamMap(NetGeneralParam_t_ClientPort_E))
			_netGeneralPm.ClientPort = pstCustomDefparam->NetGeneralParam_t_ClientPort;
		if(CustomConfig::Instance()->chkCustomparamMap(NetGeneralParam_t_IPAddr_E))
		{
			_netGeneralPm.IPAddr[0]  = pstCustomDefparam->NetGeneralParam_t_IPAddr[0];
			_netGeneralPm.IPAddr[1]  = pstCustomDefparam->NetGeneralParam_t_IPAddr[1];
			_netGeneralPm.IPAddr[2]  = pstCustomDefparam->NetGeneralParam_t_IPAddr[2];
			_netGeneralPm.IPAddr[3]  = pstCustomDefparam->NetGeneralParam_t_IPAddr[3];
		}
		if(CustomConfig::Instance()->chkCustomparamMap(NetGeneralParam_t_Netmask_E))
		{
			_netGeneralPm.Netmask[0] = pstCustomDefparam->NetGeneralParam_t_Netmask[0];
			_netGeneralPm.Netmask[1] = pstCustomDefparam->NetGeneralParam_t_Netmask[1];
			_netGeneralPm.Netmask[2] = pstCustomDefparam->NetGeneralParam_t_Netmask[2];
			_netGeneralPm.Netmask[3] = pstCustomDefparam->NetGeneralParam_t_Netmask[3];
		}
		if(CustomConfig::Instance()->chkCustomparamMap(NetGeneralParam_t_Gateway_E))
		{
			_netGeneralPm.Gateway[0] = pstCustomDefparam->NetGeneralParam_t_Gateway[0];
			_netGeneralPm.Gateway[1] = pstCustomDefparam->NetGeneralParam_t_Gateway[1];
			_netGeneralPm.Gateway[2] = pstCustomDefparam->NetGeneralParam_t_Gateway[2];
			_netGeneralPm.Gateway[3] = pstCustomDefparam->NetGeneralParam_t_Gateway[3];
		}
		if(CustomConfig::Instance()->chkCustomparamMap(NetGeneralParam_t_DNS1_E))
		{
			_netGeneralPm.Dns1[0]	 = pstCustomDefparam->NetGeneralParam_t_DNS1[0];
			_netGeneralPm.Dns1[1]	 = pstCustomDefparam->NetGeneralParam_t_DNS1[1];
			_netGeneralPm.Dns1[2]	 = pstCustomDefparam->NetGeneralParam_t_DNS1[2];
			_netGeneralPm.Dns1[3]	 = pstCustomDefparam->NetGeneralParam_t_DNS1[3];
		}
		if(CustomConfig::Instance()->chkCustomparamMap(NetGeneralParam_t_DNS2_E))
		{
			_netGeneralPm.Dns2[0]	 = pstCustomDefparam->NetGeneralParam_t_DNS2[0];
			_netGeneralPm.Dns2[1]	 = pstCustomDefparam->NetGeneralParam_t_DNS2[1];
			_netGeneralPm.Dns2[2]	 = pstCustomDefparam->NetGeneralParam_t_DNS2[2];
			_netGeneralPm.Dns2[3]	 = pstCustomDefparam->NetGeneralParam_t_DNS2[3];
		}
		if(CustomConfig::Instance()->chkCustomparamMap(NetGeneralParam_t_UPNP_E))
		{
			if(pstCustomDefparam->NetGeneralParam_t_UPNP != SWITCH_ON)
			{
				_netGeneralPm.UseUPNP = pstCustomDefparam->NetGeneralParam_t_UPNP;
			}
		}
		return true;
	}
	bool NetGeneralParam_Data::ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam)
	{
		RS_S8 s8RetValue = 0;
		if((_netGeneralPm.Netmask[0] == 0 && _netGeneralPm.Netmask[1] == 0 && _netGeneralPm.Netmask[2] == 0 && _netGeneralPm.Netmask[3] == 0) \
		|| (_netGeneralPm.IPAddr[0] == 0 && _netGeneralPm.IPAddr[1] == 0 && _netGeneralPm.IPAddr[2] == 0 && _netGeneralPm.IPAddr[3] == 0) ||\
		(_netGeneralPm.Netmask[0] == 255 && _netGeneralPm.Netmask[1] == 255 && _netGeneralPm.Netmask[2] == 255 && _netGeneralPm.Netmask[3] == 255))
		{
#if defined(_UI_5_0_)
            _netGeneralPm.NetworkMode = 0;
            SET_BIT(&_netGeneralPm.NetworkMode, pstCustomDefparam->NetGeneralParam_t_NetworkMode);
#else
			_netGeneralPm.NetworkMode = (NetworkMode_E)pstCustomDefparam->NetGeneralParam_t_NetworkMode;
#endif
			_netGeneralPm.ClientPort = pstCustomDefparam->NetGeneralParam_t_ClientPort;
			_netGeneralPm.IPAddr[0] = pstCustomDefparam->NetGeneralParam_t_IPAddr[0];
			_netGeneralPm.IPAddr[1] = pstCustomDefparam->NetGeneralParam_t_IPAddr[1];
			_netGeneralPm.IPAddr[2] = pstCustomDefparam->NetGeneralParam_t_IPAddr[2];
			_netGeneralPm.IPAddr[3] = pstCustomDefparam->NetGeneralParam_t_IPAddr[3];

			_netGeneralPm.Netmask[0] = pstCustomDefparam->NetGeneralParam_t_Netmask[0];
			_netGeneralPm.Netmask[1] = pstCustomDefparam->NetGeneralParam_t_Netmask[1];
			_netGeneralPm.Netmask[2] = pstCustomDefparam->NetGeneralParam_t_Netmask[2];
			_netGeneralPm.Netmask[3] = pstCustomDefparam->NetGeneralParam_t_Netmask[3];

			_netGeneralPm.Gateway[0] = pstCustomDefparam->NetGeneralParam_t_Gateway[0];
			_netGeneralPm.Gateway[1] = pstCustomDefparam->NetGeneralParam_t_Gateway[1];
			_netGeneralPm.Gateway[2] = pstCustomDefparam->NetGeneralParam_t_Gateway[2];
			_netGeneralPm.Gateway[3] = pstCustomDefparam->NetGeneralParam_t_Gateway[3];
			
			_netGeneralPm.Dns1[0] = pstCustomDefparam->NetGeneralParam_t_DNS1[0];
			_netGeneralPm.Dns1[1] = pstCustomDefparam->NetGeneralParam_t_DNS1[1];
			_netGeneralPm.Dns1[2] = pstCustomDefparam->NetGeneralParam_t_DNS1[2];
			_netGeneralPm.Dns1[3] = pstCustomDefparam->NetGeneralParam_t_DNS1[3];

			_netGeneralPm.Dns2[0] = pstCustomDefparam->NetGeneralParam_t_DNS2[0];
			_netGeneralPm.Dns2[1] = pstCustomDefparam->NetGeneralParam_t_DNS2[1];
			_netGeneralPm.Dns2[2] = pstCustomDefparam->NetGeneralParam_t_DNS2[2];
			_netGeneralPm.Dns2[3] = pstCustomDefparam->NetGeneralParam_t_DNS2[3];

			rs_memset_s(_netGeneralPm.PPPOEuser, sizeof(_netGeneralPm.PPPOEuser), 0, sizeof(_netGeneralPm.PPPOEuser));
			rs_memset_s(_netGeneralPm.Password, sizeof(_netGeneralPm.Password), 0, sizeof(_netGeneralPm.Password));
			
			s8RetValue += -1;
		}
		return s8RetValue < 0 ? false:true;
	}
	#endif
	
	bool NetGeneralParam_Data::SetChannelDefaultParam(void* param, RS_U8 i)
	{
		NetGeneralParam_t* temp_param = (NetGeneralParam_t *)param;
		
		rs_memset_s(temp_param, sizeof(*temp_param), 0, sizeof(*temp_param));
		temp_param->IPAddr[0] = 192;
		temp_param->IPAddr[1] = 168;
		temp_param->IPAddr[2] = 1;
		temp_param->IPAddr[3] = 2;

		temp_param->Netmask[0] = 255;
		temp_param->Netmask[1] = 255;
		temp_param->Netmask[2] = 255;
		temp_param->Netmask[3] = 0;

		temp_param->Gateway[0] = 192;
		temp_param->Gateway[1] = 168;
		temp_param->Gateway[2] = 1;
		temp_param->Gateway[3] = 1;

		temp_param->Dns1[0] = 192;
		temp_param->Dns1[1] = 168;
		temp_param->Dns1[2] = 1;
		temp_param->Dns1[3] = 1;

		temp_param->Dns2[0] = 8;
		temp_param->Dns2[1] = 8;
		temp_param->Dns2[2] = 8;
		temp_param->Dns2[3] = 8;

		rs_memset_s(temp_param->PPPOEuser, sizeof(temp_param->PPPOEuser), 0, sizeof(temp_param->PPPOEuser));
		rs_memset_s(temp_param->Password, sizeof(temp_param->Password), 0, sizeof(temp_param->Password));

	#if defined(_UI_5_0_)
		temp_param->NetworkMode = 0x00;
		SET_BIT(&temp_param->NetworkMode, DHCP);
	#else
		temp_param->NetworkMode = DHCP;
	#endif
		temp_param->UseUPNP = 1;
		temp_param->WebPort = 80;

		
		temp_param->ClientPort = 9000;
		

		
		temp_param->MobilePort = 8000;	// hkprotocol port
		

		temp_param->u8UPnPAuto = 1;
		temp_param->u16ClientPortEx = temp_param->ClientPort;
		temp_param->u16WebPortEx = temp_param->WebPort;
		temp_param->u16httpsPortEx = 443;
		temp_param->u16RtspPortEx = 554;
		for(int ch = 0; ch < MAX_CHN_NUM; ch++)
		    SET_BIT(&temp_param->VideoPwdTransfer, ch);

		temp_param->AudioPwdTransfer = 1;

		rs_memset_s(temp_param->NewUseUPNP, sizeof(temp_param->NewUseUPNP), 0, sizeof(temp_param->NewUseUPNP));			
		rs_memset_s(temp_param->NewUPnPAuto, sizeof(temp_param->NewUPnPAuto), 1, sizeof(temp_param->NewUPnPAuto));

		return true;
	}
		
	bool NetGeneralParam_Data::SetDefaultParam()
	{
		SetChannelDefaultParam(static_cast<void*>(&_netGeneralPm), 0);
		return true;
	}

	void NetGeneralParam_Data::GetParamStructDefaultData(void *param)
	{
		SetChannelDefaultParam(param, 0);
		return ;
	}


/*********************	NetGeneralParam_Data end *****************/

/*********************	Net3GParam_Data start *****************/

	Net3GParam_Data::Net3GParam_Data():JsonparamBase(TYPE_NETWORK_3G)
	{
		rs_memset_s(&_net3GPm, sizeof(Net3GParam_t), 0, sizeof(Net3GParam_t));
	}
	bool Net3GParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
		
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{	
					Getdata4json_charstring("Apn", tMainVal, _net3GPm.Apn, sizeof(_net3GPm.Apn));
					Getdata4json_charstring("DataServer", tMainVal, _net3GPm.DataServer, sizeof(_net3GPm.DataServer));
					Getdata4json_charstring("UserName", tMainVal, _net3GPm.UserName, sizeof(_net3GPm.UserName));
					Getdata4json_charstring("Password", tMainVal, _net3GPm.Password, sizeof(_net3GPm.Password));
					Getdata4json_int("NetworkType", tMainVal, _net3GPm.NetworkType);	
					Getdata4json_int("ConnectProcotol", tMainVal, _net3GPm.ConnectProcotol);	
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	bool Net3GParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		Add2stringMember("Apn", tobjVal, jsonDoc, _net3GPm.Apn);
		Add2stringMember("DataServer", tobjVal, jsonDoc, _net3GPm.DataServer);
		Add2stringMember("UserName", tobjVal, jsonDoc, _net3GPm.UserName);
		Add2stringMember("Password", tobjVal, jsonDoc, _net3GPm.Password);
		tobjVal.AddMember("NetworkType", _net3GPm.NetworkType, jsonDoc.GetAllocator());
		tobjVal.AddMember("ConnectProcotol", _net3GPm.ConnectProcotol, jsonDoc.GetAllocator());
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	
	bool Net3GParam_Data::SetDefaultParam()
	{
		rs_memset_s(&_net3GPm, sizeof(Net3GParam_t), 0, sizeof(Net3GParam_t));
		_net3GPm.NetworkType = WCDMA;
		_net3GPm.ConnectProcotol = 0;
		rs_memcpy_s(_net3GPm.Apn, sizeof(_net3GPm.Apn), "3gnet", sizeof("3gnet"));
		rs_memcpy_s(_net3GPm.DataServer, sizeof(_net3GPm.DataServer), "*99#", sizeof("*99#"));
		rs_memcpy_s(_net3GPm.UserName, sizeof(_net3GPm.UserName), "card", sizeof("card"));
		rs_memcpy_s(_net3GPm.Password, sizeof(_net3GPm.Password), "card", sizeof("card"));
		return true;
	}
	
	bool Net3GParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;

		if(strlen(_net3GPm.Apn) >= sizeof(_net3GPm.Apn))
		{
			rs_memset_s(_net3GPm.Apn, sizeof(_net3GPm.Apn), 0, sizeof(_net3GPm.Apn));
			s8RetValue += -1;
		}
		if(strlen(_net3GPm.DataServer) >= sizeof(_net3GPm.DataServer))
		{
			rs_memset_s(_net3GPm.DataServer, sizeof(_net3GPm.DataServer), 0, sizeof(_net3GPm.DataServer));
			s8RetValue += -1;
		}
		if(strlen(_net3GPm.UserName) >= sizeof(_net3GPm.UserName))
		{
			rs_memset_s(_net3GPm.UserName, sizeof(_net3GPm.UserName), 0, sizeof(_net3GPm.UserName));
			s8RetValue += -1;
		}
		if(strlen(_net3GPm.Password) >= sizeof(_net3GPm.Password))
		{
			rs_memset_s(_net3GPm.Password, sizeof(_net3GPm.Password), 0, sizeof(_net3GPm.Password));
			s8RetValue += -1;
		}
		if(_net3GPm.NetworkType > 10)  
		{
			_net3GPm.NetworkType = 0;
			s8RetValue += -1;
		}
		if(_net3GPm.ConnectProcotol > 1)
		{
			_net3GPm.ConnectProcotol = 0;
			s8RetValue += -1;
		}
		
		return s8RetValue < 0 ? false:true;
	}
	
	void Net3GParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(Net3GParam_t), &_net3GPm, sizeof(Net3GParam_t));
	}
	void Net3GParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_net3GPm, sizeof(Net3GParam_t), param, sizeof(Net3GParam_t));	
	}
	void *Net3GParam_Data::GetParamStructPtr()
	{
		return (void *)&_net3GPm;
	}

/*********************	Net3GParam_Data end *****************/

/**********************DdnsParam_Data satrt*******************************/
	DdnsParam_Data::DdnsParam_Data():JsonparamBase(TYPE_NETWORK_DDNS)
	{
		rs_memset_s(&_netDdnsPm, sizeof(_netDdnsPm), 0, sizeof(_netDdnsPm));
	}
	bool DdnsParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
		
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{	
					Getdata4json_charstring("HostName", tMainVal, _netDdnsPm.HostName, sizeof(_netDdnsPm.HostName));
					Getdata4json_arr("ServerAddr", jsonDoc, tMainVal, _netDdnsPm.ServerAddr, sizeof(_netDdnsPm.ServerAddr)/sizeof(_netDdnsPm.ServerAddr[0]));
					Getdata4json_charstring("UserName", tMainVal, _netDdnsPm.UserName, sizeof(_netDdnsPm.UserName));
					Getdata4json_charstring("Password", tMainVal, _netDdnsPm.Password, sizeof(_netDdnsPm.Password));
					Getdata4json_int("DDNSUseFlag", tMainVal, _netDdnsPm.DDNSUseFlag);	
					Getdata4json_int("DdnsSwitch", tMainVal, _netDdnsPm.DdnsSwitch);	
					Getdata4json_int("UpdateInterval", tMainVal, _netDdnsPm.UpdateInterval);	
					Getdata4json_int("CommaxUseLoginFlag", tMainVal, _netDdnsPm.CommaxUseLoginFlag);	
					Getdata4json_int("extendDDNS", tMainVal, _netDdnsPm.extendDDNS);	
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	
	bool DdnsParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		Add2stringMember("HostName", tobjVal, jsonDoc, _netDdnsPm.HostName);
		AddArrMember("ServerAddr", jsonDoc, tobjVal, _netDdnsPm.ServerAddr, sizeof(_netDdnsPm.ServerAddr)/sizeof(_netDdnsPm.ServerAddr[0]));
		Add2stringMember("UserName", tobjVal, jsonDoc, _netDdnsPm.UserName);
		Add2stringMember("Password", tobjVal, jsonDoc, _netDdnsPm.Password);
		tobjVal.AddMember("DDNSUseFlag", _netDdnsPm.DDNSUseFlag, jsonDoc.GetAllocator());
		tobjVal.AddMember("DdnsSwitch", _netDdnsPm.DdnsSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("UpdateInterval", _netDdnsPm.UpdateInterval, jsonDoc.GetAllocator());
		tobjVal.AddMember("CommaxUseLoginFlag", _netDdnsPm.CommaxUseLoginFlag, jsonDoc.GetAllocator());
		tobjVal.AddMember("extendDDNS", _netDdnsPm.extendDDNS, jsonDoc.GetAllocator());
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		return true;
	}
	
	bool DdnsParam_Data::SetDefaultParam()
	{
		_netDdnsPm.DDNSUseFlag = 0x0; 
		_netDdnsPm.extendDDNS = 0x0;
		
		_netDdnsPm.DDNSUseFlag |= (1 << NO_IP);
		//if(IpcJParmManage::Instance().getFuncSwitch()->IECustomer != CUSTOMER_EVERFOCUS)
		{
			//_netDdnsPm.DDNSUseFlag |= (1 << DDNS_3322);
		}
		
			
		_netDdnsPm.DDNSUseFlag |= (1 << DYNDNS);
		_netDdnsPm.DdnsSwitch = SWITCH_OFF;
		_netDdnsPm.UpdateInterval = 1;
		rs_memset_s(_netDdnsPm.HostName, sizeof(_netDdnsPm.HostName), 0, sizeof(_netDdnsPm.HostName));
		rs_memset_s(_netDdnsPm.ServerAddr, sizeof(_netDdnsPm.ServerAddr), 0, sizeof(_netDdnsPm.ServerAddr));
		rs_memset_s(_netDdnsPm.UserName, sizeof(_netDdnsPm.UserName), 0, sizeof(_netDdnsPm.UserName));
		rs_memset_s(_netDdnsPm.Password, sizeof(_netDdnsPm.Password), 0, sizeof(_netDdnsPm.Password));
		_netDdnsPm.ServerAddr[0] = NO_IP;
		return true;
	}
	
	bool DdnsParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;

		if(strlen(_netDdnsPm.HostName) >= sizeof(_netDdnsPm.HostName))
		{
			rs_memset_s(_netDdnsPm.HostName, sizeof(_netDdnsPm.HostName), 0, sizeof(_netDdnsPm.HostName));
			s8RetValue += -1;
		}
		if(strlen(_netDdnsPm.ServerAddr) >= sizeof(_netDdnsPm.ServerAddr))
		{
			rs_memset_s(_netDdnsPm.ServerAddr, sizeof(_netDdnsPm.ServerAddr), 0, sizeof(_netDdnsPm.ServerAddr));

			s8RetValue += -1;
		}
		if(strlen(_netDdnsPm.UserName) >= sizeof(_netDdnsPm.UserName))
		{
			rs_memset_s(_netDdnsPm.UserName,sizeof(_netDdnsPm.UserName), 0 ,sizeof(_netDdnsPm.UserName));
			s8RetValue += -1;
		}
		if(strlen(_netDdnsPm.Password) >= sizeof(_netDdnsPm.Password))
		{
			rs_memset_s(_netDdnsPm.Password, sizeof(_netDdnsPm.Password), 0, sizeof(_netDdnsPm.Password));
			s8RetValue += -1;
		}
		if(_netDdnsPm.DDNSUseFlag == 0 && _netDdnsPm.extendDDNS==0)
		{
			_netDdnsPm.DDNSUseFlag |= (0x01 << NO_IP);
			s8RetValue= -1;
		}
		if(_netDdnsPm.DdnsSwitch >= SWITCH_INVALID)
		{
			_netDdnsPm.DdnsSwitch = SWITCH_OFF;
			s8RetValue= -1;
		}
		if(IpcJParmManage::Instance().getFuncSwitch()->IECustomer == CUSTOMER_NORMAL)
		{
			if(!(_netDdnsPm.ServerAddr[0] == DYNDNS || _netDdnsPm.ServerAddr[0] == NO_IP))
			{
				_netDdnsPm.DdnsSwitch = SWITCH_OFF;
				_netDdnsPm.ServerAddr[0] = NO_IP;
				s8RetValue += -1;
			}
		}

		return s8RetValue < 0 ? false:true;
	}
	
	void DdnsParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_netDdnsPm), &_netDdnsPm, sizeof(_netDdnsPm));
	}
	void DdnsParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_netDdnsPm, sizeof(_netDdnsPm), param, sizeof(_netDdnsPm));
	}
	void *DdnsParam_Data::GetParamStructPtr()
	{
		return (void *)&_netDdnsPm;
	}

	#ifdef _SUPPORT_CUSTOM_CONFIG_
	bool DdnsParam_Data::SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn)
	{
		const FuncSwitch_t* pstFuncSwitch = IpcJParmManage::Instance().getFuncSwitch();
		_netDdnsPm.DDNSUseFlag = 0x0;
		_netDdnsPm.extendDDNS  = 0x0;
		
			
		_netDdnsPm.DDNSUseFlag |= (1 << NO_IP);	
		//if(pstFuncSwitch->IECustomer != CUSTOMER_EVERFOCUS)
		{
			//_netDdnsPm.DDNSUseFlag |= (1 << DDNS_3322);
			
		}
				
			
		_netDdnsPm.DDNSUseFlag |= (1 << DYNDNS);
		if(CustomConfig::Instance()->chkCustomparamMap(DdnsParam_t_ServerAddr_E))
			_netDdnsPm.DDNSUseFlag |= (1 << pstCustomDefparam->DdnsParam_t_ServerAddr);
		
		_netDdnsPm.DdnsSwitch = SWITCH_OFF;
		_netDdnsPm.UpdateInterval = 1;
		rs_memset_s(_netDdnsPm.HostName, sizeof(_netDdnsPm.HostName), 0, sizeof(_netDdnsPm.HostName));
		rs_memset_s(_netDdnsPm.ServerAddr, sizeof(_netDdnsPm.ServerAddr), 0, sizeof(_netDdnsPm.ServerAddr));
		rs_memset_s(_netDdnsPm.UserName, sizeof(_netDdnsPm.UserName), 0, sizeof(_netDdnsPm.UserName));
		rs_memset_s(_netDdnsPm.Password, sizeof(_netDdnsPm.Password), 0, sizeof(_netDdnsPm.Password));

		_netDdnsPm.ServerAddr[0] = NO_IP;
		if(CustomConfig::Instance()->chkCustomparamMap(DdnsParam_t_ServerAddr_E))
			_netDdnsPm.ServerAddr[0] = pstCustomDefparam->DdnsParam_t_ServerAddr;
		

		return true;
	}
	bool DdnsParam_Data::ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam)
	{
		RS_S8 s8RetValue = 0;
		
		if(strlen(_netDdnsPm.ServerAddr) >= sizeof(_netDdnsPm.ServerAddr))
		{
			_netDdnsPm.ServerAddr[0] = pstCustomDefparam->DdnsParam_t_ServerAddr;
			s8RetValue += -1;
		}

		if(_netDdnsPm.DDNSUseFlag == 0)
		{
			_netDdnsPm.DDNSUseFlag |= (1 << pstCustomDefparam->DdnsParam_t_ServerAddr);
			s8RetValue += -1;
		}

		return s8RetValue < 0 ? false:true;
	}
	#endif

/**********************DdnsParam_Data end*******************************/

/**********************RtspParam_Data start*******************************/
	RtspParam_Data::RtspParam_Data():JsonparamBase(TYPE_NETWORK_RTSP)
	{
		rs_memset_s(&_netRtspPm, sizeof(RtspParam_t), 0, sizeof(RtspParam_t));
	}
	
	bool RtspParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
		
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{	
					Getdata4json_charstring("RtspUserName", tMainVal, _netRtspPm.RtspUserName, sizeof(_netRtspPm.RtspUserName));
					Getdata4json_charstring("RtspPassword", tMainVal, _netRtspPm.RtspPassword, sizeof(_netRtspPm.RtspPassword));
					Getdata4json_int("RtspPort", tMainVal, _netRtspPm.RtspPort);
					Getdata4json_int("CheckFlag", tMainVal, _netRtspPm.CheckFlag);
					Getdata4json_int("RtspSwitch", tMainVal, _netRtspPm.RtspSwitch);
					Getdata4json_int("RTSPAuthType", tMainVal, _netRtspPm.RTSPAuthType);
					Getdata4json_int("AnonymousLogin", tMainVal, _netRtspPm.AnonymousLogin);
					Getdata4json_int("IPEYEEnable", tMainVal, _netRtspPm.IPEYEEnable);
					Getdata4json_int("MetaDataPlatform", tMainVal, _netRtspPm.MetaDataPlatform);
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	
	bool RtspParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		Add2stringMember("RtspUserName", tobjVal, jsonDoc, _netRtspPm.RtspUserName);
		Add2stringMember("RtspPassword", tobjVal, jsonDoc, _netRtspPm.RtspPassword);
		tobjVal.AddMember("RtspPort", _netRtspPm.RtspPort, jsonDoc.GetAllocator());
		tobjVal.AddMember("CheckFlag", _netRtspPm.CheckFlag, jsonDoc.GetAllocator());
		tobjVal.AddMember("RtspSwitch", _netRtspPm.RtspSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("RTSPAuthType", _netRtspPm.RTSPAuthType, jsonDoc.GetAllocator());
		tobjVal.AddMember("AnonymousLogin", _netRtspPm.AnonymousLogin, jsonDoc.GetAllocator());
		tobjVal.AddMember("IPEYEEnable", _netRtspPm.IPEYEEnable, jsonDoc.GetAllocator());
		tobjVal.AddMember("MetaDataPlatform", _netRtspPm.MetaDataPlatform, jsonDoc.GetAllocator());
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
		
	bool RtspParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;

		if(_netRtspPm.RtspSwitch >= SWITCH_INVALID)
		{
			_netRtspPm.RtspSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(strlen(_netRtspPm.RtspUserName) >= sizeof(_netRtspPm.RtspUserName) || _netRtspPm.RtspUserName[0] == '\0')
		{
			rs_strcpy_s(_netRtspPm.RtspUserName, sizeof(_netRtspPm.RtspUserName), USER_CONFIG);
			s8RetValue += -1;
		}
		if(strlen(_netRtspPm.RtspPassword) >= sizeof(_netRtspPm.RtspPassword))
		{
			rs_strcpy_s(_netRtspPm.RtspPassword, sizeof(_netRtspPm.RtspPassword), USER_CONFIG);
			s8RetValue += -1;
		}
		if((_netRtspPm.RtspPort == 0xffff) || (_netRtspPm.RtspPort == 0))
		{
			_netRtspPm.RtspPort = 554;
			s8RetValue += -1;
		}
		if(_netRtspPm.CheckFlag > 1)
		{
			_netRtspPm.CheckFlag = 0;
			s8RetValue += -1;
		}
		if(_netRtspPm.AnonymousLogin > 1)
		{
			_netRtspPm.AnonymousLogin = 0;
			s8RetValue += -1;
		}
		if(_netRtspPm.IPEYEEnable> 1)
		{
			_netRtspPm.IPEYEEnable =  0;
			s8RetValue += -1;
		}
		if(_netRtspPm.RTSPAuthType > 2)
		{
			_netRtspPm.RTSPAuthType = 0;
			s8RetValue += -1;
		}
		if(_netRtspPm.MetaDataPlatform > 2)
		{
			_netRtspPm.MetaDataPlatform = 0;
			s8RetValue += -1;
		}
		
		return s8RetValue < 0 ? false:true;
	}
	
	void RtspParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_netRtspPm), &_netRtspPm, sizeof(_netRtspPm));
	}
	void RtspParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_netRtspPm, sizeof(_netRtspPm), param, sizeof(_netRtspPm));
	}
	void *RtspParam_Data::GetParamStructPtr()
	{
		return (void *)&_netRtspPm;
	}
	#ifdef _SUPPORT_CUSTOM_CONFIG_
	bool RtspParam_Data::SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn)
	{
		if(CustomConfig::Instance()->chkCustomparamMap(UserParam_t_UserName_E))
			rs_memcpy_s(_netRtspPm.RtspUserName, sizeof(_netRtspPm.RtspUserName), pstCustomDefparam->UserParam_t_UserName, sizeof(pstCustomDefparam->UserParam_t_UserName));
		if(CustomConfig::Instance()->chkCustomparamMap(UserParam_t_Password_E))
			rs_memcpy_s(_netRtspPm.RtspPassword, sizeof(_netRtspPm.RtspPassword), pstCustomDefparam->UserParam_t_Password, sizeof(pstCustomDefparam->UserParam_t_Password));
		return true;
	}
	bool RtspParam_Data::ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam)
	{
		RS_S8 s8RetValue = 0;
		if(strlen(_netRtspPm.RtspUserName) >= sizeof(_netRtspPm.RtspUserName) || _netRtspPm.RtspUserName[0] == '\0')
		{
			rs_strcpy_s(_netRtspPm.RtspUserName, sizeof(_netRtspPm.RtspUserName), pstCustomDefparam->UserParam_t_UserName);
			s8RetValue += -1;
		}
		if(strlen(_netRtspPm.RtspPassword) >= sizeof(_netRtspPm.RtspPassword))
		{
			rs_strcpy_s(_netRtspPm.RtspPassword, sizeof(_netRtspPm.RtspPassword), pstCustomDefparam->UserParam_t_Password);
			s8RetValue += -1;
		}
		return s8RetValue < 0 ? false:true;
	}
	#endif
	
	bool RtspParam_Data::SetChannelDefaultParam(void* param, RS_U8 i)
	{
		RtspParam_t* temp_param = (RtspParam_t *)param;
		const IpcSysJsonPara::UserParam_t* pstUser = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::UserParam_t>(IpcSysJsonPara::TYPE_SYSTEM_USER);
		
		rs_memset_s(temp_param, sizeof(*temp_param), 0, sizeof(*temp_param));	
		temp_param->RtspSwitch = SWITCH_ON;
		temp_param->RtspPort =  554;
		temp_param->CheckFlag = 1;
		temp_param->RTSPAuthType = 1;
		temp_param->AnonymousLogin = 0;
		temp_param->IPEYEEnable =  0;
		rs_strcpy_s(temp_param->RtspUserName, sizeof(temp_param->RtspUserName), pstUser[0].UserName);
		rs_strcpy_s(temp_param->RtspPassword, sizeof(temp_param->RtspPassword), pstUser[0].Password);
		temp_param->MetaDataPlatform = 0;
			
		return true;
	}
		
	bool RtspParam_Data::SetDefaultParam()
	{
		SetChannelDefaultParam(static_cast<void*>(&_netRtspPm), 0);		
		return true;
	}

	void RtspParam_Data::GetParamStructDefaultData(void *param)
	{
		SetChannelDefaultParam(param, 0);
		return ;
	}

/**********************RtspParam_Data end*******************************/

/**********************P2pParam_Data start*****************************/
	P2PParam_Data::P2PParam_Data():JsonparamBase(TYPE_NETWORK_P2P)
	{
		rs_memset_s(&_netP2pPm, sizeof(P2PParam_t), 0, sizeof(P2PParam_t));
	}
	
	bool P2PParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
		
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{	
					Getdata4json_charstring("Uid", tMainVal, _netP2pPm.Uid, sizeof(_netP2pPm.Uid));	
					Getdata4json_charstring("UserName", tMainVal, _netP2pPm.UserName, sizeof(_netP2pPm.UserName));	
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	
	bool P2PParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		Add2stringMember("Uid", tobjVal, jsonDoc, _netP2pPm.Uid);
		if(dataHaveEndl(_netP2pPm.UserName,sizeof(_netP2pPm.UserName)))
			Add2stringMember("UserName", tobjVal, jsonDoc, _netP2pPm.UserName);	
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	
	bool P2PParam_Data::SetDefaultParam()
	{
		#ifdef _SUPPORT_NETWORK_P2PPUSH_
	
		Rsp2pFlashParam_t pstP2pFlashParam = {0};
		bool fread = FlashManage::Instance()->ReadFlash(FlashManage::P2PParam_E, &pstP2pFlashParam, sizeof(pstP2pFlashParam));
		
		rs_memset_s(&_netP2pPm, sizeof(P2PParam_t), 0, sizeof(P2PParam_t));
		if (!fread)
		{
			if (strlen(pstP2pFlashParam.P2PParamSet.Uid) > (sizeof(pstP2pFlashParam.P2PParamSet.Uid) - 1))
			{
				pstP2pFlashParam.P2PParamSet.Uid[sizeof(pstP2pFlashParam.P2PParamSet.Uid) - 1] = '\0';
			}

			DEBUG("*** Uid<%s> ...", pstP2pFlashParam.P2PParamSet.Uid);
			MainThread::Instance()->GetP2pType(&pstP2pFlashParam.P2PParamSet);
			if ((MainThread::Instance()->GetP2pType() == P2P_INVALID) || \
				(MainThread::Instance()->GetP2pType() != P2P_RST_TUTK && strlen(pstP2pFlashParam.P2PParamSet.Uid) != 17 && \
					strlen(pstP2pFlashParam.P2PParamSet.Uid) != 20 && strlen(pstP2pFlashParam.P2PParamSet.Uid) != 16))
			{
				DEBUG("*** invalid p2p id ...");
				 rs_memset_s(pstP2pFlashParam.P2PParamSet.Uid, sizeof(pstP2pFlashParam.P2PParamSet.Uid), 0, sizeof(pstP2pFlashParam.P2PParamSet.Uid));
			}
		}

		pstP2pFlashParam.P2PParamSet.P2PState = 0;
		rs_sprintf_s(pstP2pFlashParam.P2PParamSet.UserName, sizeof(pstP2pFlashParam.P2PParamSet.UserName), "%s", USER_CONFIG);
		rs_memcpy_s(&_netP2pPm, sizeof(P2PParam_t), &pstP2pFlashParam.P2PParamSet, sizeof(P2PParam_t));
		#endif
		return true;

	}
	
	bool P2PParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;

		if(strlen(_netP2pPm.Uid) >= sizeof(_netP2pPm.Uid))
		{
			rs_memset_s(_netP2pPm.Uid, sizeof(_netP2pPm.Uid), 0, sizeof(_netP2pPm.Uid));
			s8RetValue += -1;
		}
		if(dataHaveEndl(_netP2pPm.UserName, sizeof(_netP2pPm.UserName)))
		{
			if(strlen(_netP2pPm.UserName) >= sizeof(_netP2pPm.UserName))
			{
				rs_memset_s(_netP2pPm.UserName, sizeof(_netP2pPm.UserName), 0, sizeof(_netP2pPm.UserName));
				s8RetValue += -1;
			}
		}
		if(dataHaveEndl(_netP2pPm.UserName, sizeof(_netP2pPm.UserName)))
		{
			if(strlen(_netP2pPm.Password) >= sizeof(_netP2pPm.Password))
			{
				rs_memset_s(_netP2pPm.Password, sizeof(_netP2pPm.Password), 0, sizeof(_netP2pPm.Password));
				s8RetValue += -1;
			}
		}
		if(_netP2pPm.P2PState > 1)
		{
			_netP2pPm.P2PState = 0;
			s8RetValue += -1;
		}
	
		return s8RetValue < 0 ? false:true;
	}
	void P2PParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_netP2pPm), &_netP2pPm, sizeof(_netP2pPm));
	}
	
	void P2PParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_netP2pPm, sizeof(_netP2pPm), param, sizeof(_netP2pPm));
	}
	void *P2PParam_Data::GetParamStructPtr()
	{
		return (void *)&_netP2pPm;
	}

/**********************P2pParam_Data end*******************************/

/**********************P2PServerParam_Data start*******************************/

	P2PServerParam_Data::P2PServerParam_Data():JsonparamBase(TYPE_NETWORK_P2PSERVER)
	{
		rs_memset_s(&_netP2pServerPm, sizeof(P2P_ServerParam_t), 0, sizeof(P2P_ServerParam_t));
	}
	
	bool P2PServerParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
		
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{	  
                    dataTransfer_base64Decode("ip", jsonDoc, tMainVal, _netP2pServerPm.ip, sizeof(_netP2pServerPm.ip));
                    dataTransfer_base64Decode("port", jsonDoc, tMainVal, _netP2pServerPm.port, sizeof(_netP2pServerPm.port));
					Getdata4json_int("device_status_switch", tMainVal, _netP2pServerPm.device_status_switch);
					
                    break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	
	bool P2PServerParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
        dataTransfer_base64Encode("ip", jsonDoc, tobjVal, _netP2pServerPm.ip, sizeof(_netP2pServerPm.ip));
        dataTransfer_base64Encode("port", jsonDoc, tobjVal, _netP2pServerPm.port, sizeof(_netP2pServerPm.port));
		tobjVal.AddMember("device_status_switch", _netP2pServerPm.device_status_switch, jsonDoc.GetAllocator());
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	
	bool P2PServerParam_Data::SetDefaultParam()
	{
		rs_memset_s(&_netP2pServerPm, sizeof(_netP2pServerPm), 0, sizeof(_netP2pServerPm));	
		return true;
	}
	
	bool P2PServerParam_Data::ValidateParam()
	{
        return true;
	}
	void P2PServerParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_netP2pServerPm), &_netP2pServerPm, sizeof(_netP2pServerPm));
	}
	
	void P2PServerParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_netP2pServerPm, sizeof(_netP2pServerPm), param, sizeof(_netP2pServerPm));
	}
	void *P2PServerParam_Data::GetParamStructPtr()
	{
		return (void *)&_netP2pServerPm;
	}

/**********************P2PServerParam_Data end*******************************/

/**********************FtpUpgradeParam_Data start****************************/	
	FtpUpgradeParam_Data::FtpUpgradeParam_Data():JsonparamBase(TYPE_NETWORK_FTPUPGRADE)
	{
		rs_memset_s(&_netFtpupPm, sizeof(FtpUpgradeParam_t), 0, sizeof(FtpUpgradeParam_t));
	}
	bool FtpUpgradeParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
		
		auto sysIt= jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{	
					Getdata4json_charstring("FtpAddr", tMainVal, _netFtpupPm.FtpAddr, sizeof(_netFtpupPm.FtpAddr));
					Getdata4json_charstring("UserName", tMainVal, _netFtpupPm.UserName, sizeof(_netFtpupPm.UserName));
					Getdata4json_charstring("UserPwd", tMainVal, _netFtpupPm.UserPwd, sizeof(_netFtpupPm.UserPwd));
					Getdata4json_charstring("FtpPath", tMainVal, _netFtpupPm.FtpPath, sizeof(_netFtpupPm.FtpPath));
					Getdata4json_int("FtpPort", tMainVal, _netFtpupPm.FtpPort);
					Getdata4json_int("FtpUpgradeSwitch", tMainVal, _netFtpupPm.FtpUpgradeSwitch);
					Getdata4json_int("FtpUpgradeTips", tMainVal, _netFtpupPm.FtpUpgradeTips);
					Getdata4json_int("FtpAutoTestSwitch", tMainVal, _netFtpupPm.FtpAutoTestSwitch);
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	bool FtpUpgradeParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		Add2stringMember("FtpAddr", tobjVal, jsonDoc, _netFtpupPm.FtpAddr); 	
		Add2stringMember("UserName", tobjVal, jsonDoc, _netFtpupPm.UserName);	
		Add2stringMember("UserPwd", tobjVal, jsonDoc, _netFtpupPm.UserPwd); 
		Add2stringMember("FtpPath", tobjVal, jsonDoc, _netFtpupPm.FtpPath); 
		tobjVal.AddMember("FtpPort", _netFtpupPm.FtpPort, jsonDoc.GetAllocator());
		tobjVal.AddMember("FtpUpgradeSwitch", _netFtpupPm.FtpUpgradeSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("FtpUpgradeTips", _netFtpupPm.FtpUpgradeTips, jsonDoc.GetAllocator());
		tobjVal.AddMember("FtpAutoTestSwitch", _netFtpupPm.FtpAutoTestSwitch, jsonDoc.GetAllocator());
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	bool FtpUpgradeParam_Data::SetDefaultParam()
	{
		rs_memset_s(&_netFtpupPm, sizeof(FtpUpgradeParam_t), 0, sizeof(FtpUpgradeParam_t));
		const IpcSysJsonPara::KeyParam_t* pstKeyParam = IpcJParmManage::Instance().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
		_netFtpupPm.FtpUpgradeSwitch = SWITCH_OFF;
		_netFtpupPm.FtpUpgradeTips = 0;
		
		#if defined(__PLATFORM_NT9856X__)
		_netFtpupPm.FtpAutoTestSwitch = 1;
		#endif
		return true;
	}
	bool FtpUpgradeParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
	
		if(_netFtpupPm.FtpUpgradeSwitch >= SWITCH_INVALID)
		{
			_netFtpupPm.FtpUpgradeSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(strlen(_netFtpupPm.FtpAddr) >= sizeof(_netFtpupPm.FtpAddr))
		{
			rs_memset_s(_netFtpupPm.FtpAddr, sizeof(_netFtpupPm.FtpAddr), 0, sizeof(_netFtpupPm.FtpAddr));
			s8RetValue += -1;
		}
		if(strlen(_netFtpupPm.UserName) >= sizeof(_netFtpupPm.UserName))
		{
			rs_memset_s(_netFtpupPm.UserName, sizeof(_netFtpupPm.UserName), 0, sizeof(_netFtpupPm.UserName));
			s8RetValue += -1;
		}
		if(strlen(_netFtpupPm.UserPwd) >= sizeof(_netFtpupPm.UserPwd))
		{
			rs_memset_s(_netFtpupPm.UserPwd, sizeof(_netFtpupPm.UserPwd), 0, sizeof(_netFtpupPm.UserPwd));
			s8RetValue += -1;
		}
		if(strlen(_netFtpupPm.FtpPath) >= sizeof(_netFtpupPm.FtpPath))
		{
			rs_memset_s(_netFtpupPm.FtpPath, sizeof(_netFtpupPm.FtpPath), 0, sizeof(_netFtpupPm.FtpPath));
			s8RetValue += -1;
		}

		if((_netFtpupPm.FtpPort == 0xffff) || (_netFtpupPm.FtpPort == 0))
		{
			_netFtpupPm.FtpPort = 21;
			s8RetValue += -1;
		}
		if(_netFtpupPm.FtpUpgradeTips > 1)
		{
			_netFtpupPm.FtpUpgradeTips = 1;
			s8RetValue += -1;
		}
	
		return s8RetValue < 0 ? false:true;
	}
	void FtpUpgradeParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_netFtpupPm), &_netFtpupPm, sizeof(_netFtpupPm));
	}
	void FtpUpgradeParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_netFtpupPm, sizeof(_netFtpupPm), param, sizeof(_netFtpupPm));
	}
	void *FtpUpgradeParam_Data::GetParamStructPtr()
	{
		return (void *)&_netFtpupPm;
	}
	
/**********************FtpUpgradeParam_Data end****************************/

/**********************PushInfoParam_Data start****************************/	
	PushInfoParam_Data::PushInfoParam_Data():JsonparamBase(TYPE_NETWORK_PUSH)
	{
		rs_memset_s(_netPushinfoPm, sizeof(PushInfoParam_t)*MAX_PUSH_NUM, 0, sizeof(PushInfoParam_t)*MAX_PUSH_NUM);
	}
	bool PushInfoParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
		
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{
					auto value_push = tMainVal.FindMember("Pushinfo");
					if(value_push != tMainVal.MemberEnd() && value_push->value.IsArray())
					{		
						for (unsigned int u = 0; u < value_push->value.Size(); ++u)
						{	
							hl::json::Value &tSubVal = value_push->value[u];
							Getdata4json_int("push_flag", tSubVal, _netPushinfoPm[u].push_flag);
							Getdata4json_bool("push_switch", tSubVal, _netPushinfoPm[u].pushswitch);
							Getdata4json_charstring("device_token", tSubVal, _netPushinfoPm[u].device_token, sizeof(_netPushinfoPm[u].device_token));
							Getdata4json_charstring("channel_id", tSubVal, _netPushinfoPm[u].channel_id, sizeof(_netPushinfoPm[u].channel_id));
							Getdata4json_charstring("api_key", tSubVal, _netPushinfoPm[u].api_key, sizeof(_netPushinfoPm[u].api_key));
							Getdata4json_charstring("deviece_name", tSubVal, _netPushinfoPm[u].deviece_name, sizeof(_netPushinfoPm[u].deviece_name));
						}
					}	
				}
					
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	
	bool PushInfoParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray(); 		
		hl::json::Value tobjVal(hl::json::kObjectType); 
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		
		hl::json::Value tarrpush(hl::json::kArrayType);
		
		for(int i=0; i<MAX_PUSH_NUM; i++)
		{				
			hl::json::Value tobjpush(hl::json::kObjectType);
			tobjpush.AddMember("push_flag", _netPushinfoPm[i].push_flag, jsonDoc.GetAllocator());
			tobjpush.AddMember("push_switch", _netPushinfoPm[i].pushswitch, jsonDoc.GetAllocator());
			Add2stringMember("device_token", tobjpush, jsonDoc, _netPushinfoPm[i].device_token);
			Add2stringMember("channel_id", tobjpush, jsonDoc, _netPushinfoPm[i].channel_id);
			Add2stringMember("api_key", tobjpush, jsonDoc, _netPushinfoPm[i].api_key);
			Add2stringMember("deviece_name", tobjpush, jsonDoc, _netPushinfoPm[i].deviece_name);
		
			tarrpush.PushBack(tobjpush, jsonDoc.GetAllocator());
		}
		tobjVal.AddMember("Pushinfo", tarrpush, jsonDoc.GetAllocator());
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	
	bool PushInfoParam_Data::SetDefaultParam()
	{
		rs_memset_s(_netPushinfoPm, sizeof(_netPushinfoPm), 0, sizeof(_netPushinfoPm));
		return true;
	}
	bool PushInfoParam_Data::SetDefaultParam(unsigned char chn)
	{
		for(int i = 0; i < MAX_CHN_NUM; i++)
		{
			if(i != chn)
			{
				continue;
			}
			rs_memset_s(&_netPushinfoPm[i], sizeof(_netPushinfoPm[i]), 0, sizeof(_netPushinfoPm[i]));
		}
			
		return true;
	}
	
	bool PushInfoParam_Data::ValidateParam()
	{
		return true;
	}
	void PushInfoParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_netPushinfoPm), _netPushinfoPm, sizeof(_netPushinfoPm));
	}
	void PushInfoParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		if(bit != 0)
		{
            unsigned int u32SingleChnSize = GetStructSize() / MAX_CHN_NUM;
			for(int i = 0; i < MAX_CHN_NUM; i++)
			{
				if(CHK_BIT_BYTE(&bit, i))
				{
					rs_memcpy_s(&_netPushinfoPm[i], sizeof(_netPushinfoPm[i]), (char *)param + (i * u32SingleChnSize), u32SingleChnSize);
				}
			}
		}
		else
		{
			rs_memcpy_s(_netPushinfoPm, sizeof(_netPushinfoPm), param, sizeof(_netPushinfoPm));
		}
	}
	void *PushInfoParam_Data::GetParamStructPtr()
	{
		return (void *)_netPushinfoPm;
	}

	bool PushInfoParam_Data::GetParamDataIsArray()	{	return true;}	
	
	void *PushInfoParam_Data::NewParamStructPtr()
	{
		unsigned int tsz = 0;

		PushInfoParam_t *pm = new PushInfoParam_t[MAX_PUSH_NUM];
		tsz = sizeof(PushInfoParam_t)*MAX_PUSH_NUM;
		rs_memcpy_s(pm, tsz, _netPushinfoPm, tsz);

		return (void *)pm;
	}

/**********************PushInfoParam_Data end****************************/

/**********************Ipv6setting_Data end****************************/
	Ipv6setting_Data::Ipv6setting_Data():JsonparamBase(TYPE_NETWORK_IPV6)
	{
		rs_memset_s(&_netIpv6Pm, sizeof(_netIpv6Pm), 0, sizeof(_netIpv6Pm));
	}
	bool Ipv6setting_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
		
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{	
					Getdata4json_int("prefixlen", tMainVal, _netIpv6Pm.prefixlen);
					Getdata4json_charstring("Local_ipv6_addr", tMainVal, _netIpv6Pm.Local_ipv6_addr, sizeof(_netIpv6Pm.Local_ipv6_addr));
					Getdata4json_charstring("Global_ipv6_addr", tMainVal, _netIpv6Pm.Global_ipv6_addr, sizeof(_netIpv6Pm.Global_ipv6_addr));
					Getdata4json_charstring("ipv6_dns1_addr", tMainVal, _netIpv6Pm.ipv6_dns1_addr, sizeof(_netIpv6Pm.ipv6_dns1_addr));
					Getdata4json_charstring("ipv6_dns2_addr", tMainVal, _netIpv6Pm.ipv6_dns2_addr, sizeof(_netIpv6Pm.ipv6_dns2_addr));
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	
	bool Ipv6setting_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		tobjVal.AddMember("prefixlen", _netIpv6Pm.prefixlen, jsonDoc.GetAllocator());
		Add2stringMember("Local_ipv6_addr", tobjVal, jsonDoc, _netIpv6Pm.Local_ipv6_addr);		
		Add2stringMember("Global_ipv6_addr", tobjVal, jsonDoc, _netIpv6Pm.Global_ipv6_addr);	
		Add2stringMember("ipv6_dns1_addr", tobjVal, jsonDoc, _netIpv6Pm.ipv6_dns1_addr);	
		Add2stringMember("ipv6_dns2_addr", tobjVal, jsonDoc, _netIpv6Pm.ipv6_dns2_addr);	
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	
	bool Ipv6setting_Data::SetDefaultParam()
	{
		ReadOnlyparam_t stReadOnlyParam;
		if(pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyParam) != RS_TRUE)
		{
			return false;
		}
		rs_sprintf_s(_netIpv6Pm.Local_ipv6_addr, sizeof(_netIpv6Pm.Local_ipv6_addr), "fe80::%02x%02x:%02xff:fe%02x:%02x%02x", \
		stReadOnlyParam.MacAddr[0], stReadOnlyParam.MacAddr[1], stReadOnlyParam.MacAddr[2], \
		stReadOnlyParam.MacAddr[3], stReadOnlyParam.MacAddr[4], stReadOnlyParam.MacAddr[5]);
		rs_sprintf_s(_netIpv6Pm.Global_ipv6_addr, sizeof(_netIpv6Pm.Global_ipv6_addr), "fe80::%02x%02x:%02xff:fe%02x:%02x%02x", \
		stReadOnlyParam.MacAddr[0], stReadOnlyParam.MacAddr[1], stReadOnlyParam.MacAddr[2], \
		stReadOnlyParam.MacAddr[3], stReadOnlyParam.MacAddr[4], stReadOnlyParam.MacAddr[5]);
		rs_strcpy_s(_netIpv6Pm.ipv6_dns1_addr, sizeof(_netIpv6Pm.ipv6_dns1_addr), "2606:4700:4700::1111");
		rs_strcpy_s(_netIpv6Pm.ipv6_dns2_addr, sizeof(_netIpv6Pm.ipv6_dns2_addr), "2606:4700:4700::1122");
		_netIpv6Pm.prefixlen = 64;
		#ifndef __PLATFORM_MTK_SSC335X__
		this->Initipv6Addr();
		#endif
		return true;
	}
	bool Ipv6setting_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
	
		if(strlen(_netIpv6Pm.Local_ipv6_addr)<strlen("0::0:0:0:0/0"))
		{
			rs_strcpy_s(_netIpv6Pm.Local_ipv6_addr, sizeof(_netIpv6Pm.Local_ipv6_addr), "fe80::223:63ff:fe0a:901b");
			//rs_memset_s(_netIpv6Pm.Local_ipv6_addr, 0, sizeof(_netIpv6Pm.Local_ipv6_addr));
			s8RetValue += -1;
		}
		if(_netIpv6Pm.prefixlen < 0 ||_netIpv6Pm.prefixlen > 128)
		{
			_netIpv6Pm.prefixlen = 64;
			s8RetValue += -1;
		}
	
		return true;
	}
	
	void Ipv6setting_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_netIpv6Pm), &_netIpv6Pm, sizeof(_netIpv6Pm));
	}
	void Ipv6setting_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_netIpv6Pm, sizeof(_netIpv6Pm), param, sizeof(_netIpv6Pm));
	}
	void *Ipv6setting_Data::GetParamStructPtr()
	{
		return (void *)&_netIpv6Pm;
	}

	#ifndef __PLATFORM_MTK_SSC335X__
	
	void Ipv6setting_Data::Initipv6Addr(void)
	{
		char g_Ipv6addr[64]={0};
		char s8Cmd[128]={0};
		const IpcSysJsonPara::Ipv6setting_t* stIpv6ParamSet = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::Ipv6setting_t>(IpcSysJsonPara::TYPE_NETWORK_IPV6);
		
		while(MainThread::Instance()->GetIPV6Addr(g_Ipv6addr, sizeof(g_Ipv6addr)) == 0)
		{
			MainThread::Instance()->Delipv6Addr(g_Ipv6addr);
			rs_memset_s(g_Ipv6addr, sizeof(g_Ipv6addr), 0, sizeof(g_Ipv6addr));
		}
		if(strlen(stIpv6ParamSet->Local_ipv6_addr)<= sizeof(stIpv6ParamSet->Local_ipv6_addr))
		{
			rs_snprintf_s(s8Cmd, sizeof(s8Cmd), sizeof(s8Cmd)-1, "ifconfig eth0 %s/%d", 
			stIpv6ParamSet->Local_ipv6_addr, stIpv6ParamSet->prefixlen);
			DEBUG("%s", s8Cmd);
			Cmder::system(s8Cmd);
		}
		else
		{
			
			rs_snprintf_s(s8Cmd, sizeof(s8Cmd), sizeof(s8Cmd)-1, "ifconfig eth0 fe80::223:63ff:fe0a:901b/64");
			DEBUG("%s", s8Cmd);
			Cmder::system(s8Cmd);
		}
		
	}
#endif

/**********************Ipv6setting_Data end****************************/

/**********************OnvifParam_Data satrt****************************/
	OnvifParam_Data::OnvifParam_Data():JsonparamBase(TYPE_NETWORK_ONVIF)
	{
		rs_memset_s(&_netOnvifPm, sizeof(_netOnvifPm), 0, sizeof(_netOnvifPm));
	}
	
	bool OnvifParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
		
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{	
					auto valIt = tMainVal.FindMember("DiscoveryMode");
					if(valIt != tMainVal.MemberEnd() && valIt->value.IsObject())
					{
						if(valIt->value.HasMember("discoveryMode"))
						{
							_netOnvifPm.DiscoveryMode.discoveryMode = valIt->value["discoveryMode"].GetInt();
						}
					}
					
					Getdata4json_onvifScope("OnvifDeviceScope", tMainVal, jsonDoc, &_netOnvifPm.DeviceScope, ONVIF_SCOPES_MAX);
					Getdata4json_RelayOutput("RelayOutput", tMainVal, jsonDoc, &_netOnvifPm.RelayOutput);
					Getdata4json_charstring("OnvifRuleName", tMainVal, _netOnvifPm.OnvifRuleName, sizeof(_netOnvifPm.OnvifRuleName));
					Getdata4json_int("OnvifSwitch", tMainVal, _netOnvifPm.OnvifSwitch); 
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	
	bool OnvifParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		
		hl::json::Value tobjmode(hl::json::kObjectType);
		tobjmode.AddMember("discoveryMode", _netOnvifPm.DiscoveryMode.discoveryMode, jsonDoc.GetAllocator());
		tobjVal.AddMember("DiscoveryMode", tobjmode, jsonDoc.GetAllocator());
		
		AddarrScopeMember("OnvifDeviceScope",tobjVal, jsonDoc, &_netOnvifPm.DeviceScope);

		hl::json::Value tobjrelay(hl::json::kObjectType);
		hl::json::Value tLongVal;
		tobjrelay.AddMember("idleState", _netOnvifPm.RelayOutput.idleState, jsonDoc.GetAllocator());
		tobjrelay.AddMember("relayMode", _netOnvifPm.RelayOutput.relayMode, jsonDoc.GetAllocator());
		tLongVal.SetUint64(_netOnvifPm.RelayOutput.delayTime);
		tobjrelay.AddMember("delayTime", tLongVal, jsonDoc.GetAllocator());
		tobjrelay.AddMember("logicalState", _netOnvifPm.RelayOutput.logicalState, jsonDoc.GetAllocator());
		tobjVal.AddMember("RelayOutput", tobjrelay, jsonDoc.GetAllocator());

		AddArrMember("OnvifcellBits", jsonDoc, tobjVal, _netOnvifPm.OnvifcellBits, sizeof(_netOnvifPm.OnvifcellBits)/sizeof(_netOnvifPm.OnvifcellBits[0]));
		Add2stringMember("OnvifRuleName", tobjVal, jsonDoc, _netOnvifPm.OnvifRuleName); 
		tobjVal.AddMember("OnvifSwitch", _netOnvifPm.OnvifSwitch, jsonDoc.GetAllocator());
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	bool OnvifParam_Data::SetDefaultParam()
	{
		rs_memset_s(&_netOnvifPm, sizeof(_netOnvifPm), 0, sizeof(_netOnvifPm));
		rs_sprintf_s(_netOnvifPm.OnvifRuleName, sizeof(_netOnvifPm.OnvifRuleName), "MyMotionDetectorRule");
		rs_memset_s(_netOnvifPm.OnvifcellBits, 64, 0, 64);
		_netOnvifPm.DiscoveryMode.discoveryMode = 0;
		ReadOnlyparam_t stReadOnlyparam;
		if(pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam) != RS_TRUE)
		{
			return false;
		}
		char stringTmp[64] = {0};
		rs_sprintf_s(stringTmp, sizeof(stringTmp), "%02X:%02X:%02X:%02X:%02X:%02X", \
					(stReadOnlyparam.MacAddr[0] & 0xFF), (stReadOnlyparam.MacAddr[1] & 0xFF), \
					(stReadOnlyparam.MacAddr[2] & 0xFF), (stReadOnlyparam.MacAddr[3] & 0xFF), \
					(stReadOnlyparam.MacAddr[4] & 0xFF), (stReadOnlyparam.MacAddr[5] & 0xFF));
		rs_sprintf_s(_netOnvifPm.DeviceScope.onvifScopes[0],  sizeof(_netOnvifPm.DeviceScope.onvifScopes[0]), "onvif://www.onvif.org/type/Network_Video_Transmitter");
		
		rs_sprintf_s(_netOnvifPm.DeviceScope.onvifScopes[1], sizeof(_netOnvifPm.DeviceScope.onvifScopes[1]), "onvif://www.onvif.org/hardware/IPCAMERA");
		

		rs_sprintf_s(_netOnvifPm.DeviceScope.onvifScopes[2], sizeof(_netOnvifPm.DeviceScope.onvifScopes[2]), "onvif://www.onvif.org/type/video_encoder");

		if (IpcJParmManage::Instance().getFuncSwitch()->AudioShowFlag == RS_TRUE)
		{
			rs_sprintf_s(_netOnvifPm.DeviceScope.onvifScopes[3], sizeof(_netOnvifPm.DeviceScope.onvifScopes[3]), "onvif://www.onvif.org/type/audio_encoder");
		}
		
		rs_sprintf_s(_netOnvifPm.DeviceScope.onvifScopes[4],  sizeof(_netOnvifPm.DeviceScope.onvifScopes[4]), "onvif://www.onvif.org/location/%s", "UNKNOWN");//location
			
		rs_sprintf_s(_netOnvifPm.DeviceScope.onvifScopes[5],  sizeof(_netOnvifPm.DeviceScope.onvifScopes[5]), "onvif://www.onvif.org/name/%s", "IPC");//name
		
		rs_sprintf_s(_netOnvifPm.DeviceScope.onvifScopes[6],  sizeof(_netOnvifPm.DeviceScope.onvifScopes[6]), "onvif://www.onvif.org/Hardware/IPC");
		
		
		rs_sprintf_s(_netOnvifPm.DeviceScope.onvifScopes[7], sizeof(_netOnvifPm.DeviceScope.onvifScopes[7]), "onvif://www.onvif.org/Profile/Streaming");
		rs_sprintf_s(_netOnvifPm.DeviceScope.onvifScopes[8], sizeof(_netOnvifPm.DeviceScope.onvifScopes[8]), "onvif://www.onvif.org/type/ptz");
		if (IpcJParmManage::Instance().getFuncSwitch()->RecToFileEnable == RS_TRUE)
		{
			rs_sprintf_s(_netOnvifPm.DeviceScope.onvifScopes[9], sizeof(_netOnvifPm.DeviceScope.onvifScopes[9]), "onvif://www.onvif.org/Profile/G");
		}
		rs_sprintf_s(_netOnvifPm.DeviceScope.onvifScopes[10],  sizeof(_netOnvifPm.DeviceScope.onvifScopes[10]), "onvif://www.onvif.org/Profile/T");
		rs_sprintf_s(_netOnvifPm.DeviceScope.onvifScopes[11],  sizeof(_netOnvifPm.DeviceScope.onvifScopes[11]), "onvif://www.onvif.org/Profile/M");
		rs_sprintf_s(_netOnvifPm.DeviceScope.onvifScopes[12],  sizeof(_netOnvifPm.DeviceScope.onvifScopes[12]), "onvif://www.onvif.org/Profile/MAC/%s",stringTmp);

		_netOnvifPm.RelayOutput.relayMode = 0;
		_netOnvifPm.RelayOutput.logicalState = 0;
		//_netOnvifPm.OnvifSwitch = 
		return true;
	}
	
	bool OnvifParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
		//for discoveryMode
		if (_netOnvifPm.DiscoveryMode.discoveryMode > 1)
		{
			_netOnvifPm.DiscoveryMode.discoveryMode = 0;
			s8RetValue += -1;
		}
		//for onvifScopes
		for (RS_S32 i = 0; i < ONVIF_SCOPES_MAX; i++)
		{
			if (strlen(_netOnvifPm.DeviceScope.onvifScopes[i]) >= sizeof(_netOnvifPm.DeviceScope.onvifScopes[i]))
			{
				rs_memset_s(_netOnvifPm.DeviceScope.onvifScopes[i], sizeof(_netOnvifPm.DeviceScope.onvifScopes[i]), 0, sizeof(_netOnvifPm.DeviceScope.onvifScopes[i]));
				s8RetValue += -1;
			}
		}

		//for OnvifRelayOutput_t
		if (_netOnvifPm.RelayOutput.relayMode > 1)
		{
			_netOnvifPm.RelayOutput.relayMode = 0;
			s8RetValue += -1;
		}
		if (_netOnvifPm.RelayOutput.logicalState > 1)
		{
			_netOnvifPm.RelayOutput.logicalState = 0;
			s8RetValue += -1;
		}
		if (_netOnvifPm.OnvifSwitch >= SWITCH_INVALID)
		{
			_netOnvifPm.OnvifSwitch = SWITCH_ON;
			s8RetValue += -1;
		}
		
		return s8RetValue < 0 ? false:true;
	}
	
	void OnvifParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_netOnvifPm), &_netOnvifPm, sizeof(_netOnvifPm));
	}
	
	void OnvifParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_netOnvifPm, sizeof(_netOnvifPm), param, sizeof(_netOnvifPm));
	}
	
	void *OnvifParam_Data::GetParamStructPtr()
	{
		return (void *)&_netOnvifPm;
	}

	bool OnvifParam_Data::Getdata4json_onvifScope(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc, 
			OnvifDeviceScope_t* pScopearr, int num)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsArray())
		{
			hl::json::Value arrMember(hl::json::kArrayType);
			arrMember.CopyFrom(valIt->value, jsonDoc.GetAllocator());
			int tmp_len = arrMember.Size() > num ? num : arrMember.Size(); 
			for(RS_U32 i = 0; i < tmp_len; i++)
			{
            	std::string tmpstr = arrMember[i].GetString();
				rs_memcpy_s(&pScopearr->onvifScopes[i], sizeof(pScopearr->onvifScopes[i]), tmpstr.c_str(), tmpstr.length());
			}
		}
		return true;
	}

	bool OnvifParam_Data::Getdata4json_RelayOutput(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc, 
			OnvifRelayOutput_t* pScopearr)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsObject())
		{
			if (valIt->value.HasMember("idleState"))
			{
				pScopearr->idleState = valIt->value["idleState"].GetInt();
			}
			if (valIt->value.HasMember("relayMode"))
			{
				pScopearr->relayMode = valIt->value["relayMode"].GetInt();
			}
			if (valIt->value.HasMember("delayTime"))
			{
				pScopearr->delayTime = valIt->value["delayTime"].GetInt();
			}
			if (valIt->value.HasMember("logicalState"))
			{
				pScopearr->logicalState = valIt->value["logicalState"].GetInt();
			}
		}
		
		return true;
	}

	bool OnvifParam_Data::AddarrScopeMember(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc, 
			OnvifDeviceScope_t* pScopearr)
	{
		
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value arrData(hl::json::kArrayType);
		for(int i = 0; i < ONVIF_SCOPES_MAX; ++i)
		{
			//char tmp[LEN_128]={};
			// rs_memcpy_s(tmp, pScopearr->onvifScopes[i], sizeof(pScopearr->onvifScopes[i]));
			hl::json::Value scopecontent(pScopearr->onvifScopes[i], jsonDoc.GetAllocator());
			arrData.PushBack(scopecontent, jsonDoc.GetAllocator());
		}
		jVal.AddMember(tNameVal, arrData, jsonDoc.GetAllocator());	
		return true;
	}
/**********************OnvifParam_Data satrt****************************/

/**********************IpeyeParam_Data start*******************************/
	IpeyeParam_Data::IpeyeParam_Data():JsonparamBase(TYPE_NETWORK_IPEYE)
	{
		rs_memset_s(&_netIpeyePm, sizeof(IpeyeParam_t), 0, sizeof(IpeyeParam_t));
	}
	bool IpeyeParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
		
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{						
					Getdata4json_charstring("CloudId", tMainVal, _netIpeyePm.CloudId, sizeof(_netIpeyePm.CloudId));
					Getdata4json_int("CloudIdEnable", tMainVal, _netIpeyePm.CloudIdEnable);
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	
	bool IpeyeParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		Add2stringMember("CloudId", tobjVal, jsonDoc, _netIpeyePm.CloudId); 
		tobjVal.AddMember("CloudIdEnable", _netIpeyePm.CloudIdEnable, jsonDoc.GetAllocator());
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		return true;
	}
	
	bool IpeyeParam_Data::SetDefaultParam()
	{
		rs_memset_s(&_netIpeyePm, sizeof(IpeyeParam_t), 0, sizeof(IpeyeParam_t));
		return true;
	}
	
	bool IpeyeParam_Data::ValidateParam()
	{
		return true;
	}
	
	void IpeyeParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_netIpeyePm), &_netIpeyePm, sizeof(_netIpeyePm));
	}
	void IpeyeParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_netIpeyePm, sizeof(_netIpeyePm), param, sizeof(_netIpeyePm));
	}
	void *IpeyeParam_Data::GetParamStructPtr()
	{
		return (void *)&_netIpeyePm;
	}

/**********************IpeyeParam_Data end*******************************/

/**********************SnmpParam_Data start*******************************/
	SnmpParam_Data::SnmpParam_Data():JsonparamBase(TYPE_NETWORK_SNMP)
	{
		rs_memset_s(&_netSnmpPm, sizeof(SnmpParam_t), 0, sizeof(SnmpParam_t));
	}
	bool SnmpParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
		
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{			
					Getdata4json_int("SnmpVersions", tMainVal, _netSnmpPm.SnmpVersions);
					Getdata4json_int("SecurityLevel", tMainVal, _netSnmpPm.SecurityLevel);
					Getdata4json_int("SnmpEnable", tMainVal, _netSnmpPm.SnmpEnable);
					Getdata4json_int("SnmpPort", tMainVal, _netSnmpPm.SnmpPort);
					Getdata4json_int("Trapport", tMainVal, _netSnmpPm.Trapport);
					Getdata4json_charstring("readcommunity", tMainVal, _netSnmpPm.readcommunity, sizeof(_netSnmpPm.readcommunity));
					Getdata4json_charstring("writecommunity", tMainVal, _netSnmpPm.writecommunity, sizeof(_netSnmpPm.writecommunity));
					Getdata4json_charstring("TrapIPAddr", tMainVal, _netSnmpPm.TrapIPAddr, sizeof(_netSnmpPm.TrapIPAddr));
					Getdata4json_EncryptionParam("Authentication", tMainVal, jsonDoc, _netSnmpPm.Authentication,\
											sizeof(_netSnmpPm.Authentication)/sizeof(_netSnmpPm.Authentication[0]));
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	bool SnmpParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		tobjVal.AddMember("SnmpVersions", _netSnmpPm.SnmpVersions, jsonDoc.GetAllocator());
		tobjVal.AddMember("SecurityLevel", _netSnmpPm.SecurityLevel, jsonDoc.GetAllocator());
		tobjVal.AddMember("SnmpEnable", _netSnmpPm.SnmpEnable, jsonDoc.GetAllocator());
		tobjVal.AddMember("SnmpPort", _netSnmpPm.SnmpPort, jsonDoc.GetAllocator());
		tobjVal.AddMember("Trapport", _netSnmpPm.Trapport, jsonDoc.GetAllocator());
		Add2stringMember("readcommunity", tobjVal, jsonDoc, _netSnmpPm.readcommunity);
		Add2stringMember("writecommunity", tobjVal, jsonDoc, _netSnmpPm.writecommunity);
		Add2stringMember("TrapIPAddr", tobjVal, jsonDoc, _netSnmpPm.TrapIPAddr);
		Add2EncryptionParamMember("Authentication", tobjVal, jsonDoc, _netSnmpPm.Authentication, 
			sizeof(_netSnmpPm.Authentication)/sizeof(_netSnmpPm.Authentication[0]));
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	bool SnmpParam_Data::SetDefaultParam()
	{
		rs_memset_s(&_netSnmpPm, sizeof(SnmpParam_t), 0, sizeof(SnmpParam_t));
#ifdef _UI_5_0_
		_netSnmpPm.SnmpVersions = 4;
		_netSnmpPm.SecurityLevel = 0;
#else
		_netSnmpPm.SnmpVersions = 4;
#endif
		_netSnmpPm.SnmpPort = 161;
		_netSnmpPm.Trapport = 162;
		rs_sprintf_s(_netSnmpPm.readcommunity , sizeof(_netSnmpPm.readcommunity), "public");		
		rs_sprintf_s(_netSnmpPm.writecommunity , sizeof(_netSnmpPm.writecommunity), "private");
		rs_sprintf_s(_netSnmpPm.TrapIPAddr , sizeof(_netSnmpPm.TrapIPAddr), "127.0.0.1");
		rs_sprintf_s(_netSnmpPm.Authentication[0].Username , sizeof(_netSnmpPm.Authentication[0].Username), "authOnlyUser");
		_netSnmpPm.Authentication[0].Authentication = 0;
		_netSnmpPm.Authentication[0].EncryptedType = 0;
		rs_sprintf_s(_netSnmpPm.Authentication[0].AuthenticationPassword , sizeof(_netSnmpPm.Authentication[0].AuthenticationPassword), EASYSTRING_8);
		rs_sprintf_s(_netSnmpPm.Authentication[0].EncryptedPassword , sizeof(_netSnmpPm.Authentication[0].EncryptedPassword), "872477003");
		rs_sprintf_s(_netSnmpPm.Authentication[1].Username , sizeof(_netSnmpPm.Authentication[1].Username), "authPrivUser");
		_netSnmpPm.Authentication[1].Authentication = 1;
		_netSnmpPm.Authentication[1].EncryptedType = 0;
		rs_sprintf_s(_netSnmpPm.Authentication[1].AuthenticationPassword , sizeof(_netSnmpPm.Authentication[1].AuthenticationPassword), EASYSTRING_8);
		rs_sprintf_s(_netSnmpPm.Authentication[1].EncryptedPassword , sizeof(_netSnmpPm.Authentication[1].EncryptedPassword ), "872477003");
		return true;
	}
	
	bool SnmpParam_Data::ValidateParam()
	{
		return true;
	}
	void SnmpParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_netSnmpPm), &_netSnmpPm, sizeof(_netSnmpPm));
	}
	void SnmpParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_netSnmpPm, sizeof(_netSnmpPm), param, sizeof(_netSnmpPm));
	}
	void *SnmpParam_Data::GetParamStructPtr()
	{
		return (void *)&_netSnmpPm;
	}

	bool SnmpParam_Data::Add2EncryptionParamMember(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc, 
			PEncryptionParam_t* pEncryption, int num)
	{
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value arrData(hl::json::kArrayType);
		for(int i = 0; i < num; ++i)
		{
			hl::json::Value Objencry(hl::json::kObjectType);
			Objencry.AddMember("Authentication", pEncryption[i].Authentication, jsonDoc.GetAllocator());
			Objencry.AddMember("EncryptedType", pEncryption[i].EncryptedType, jsonDoc.GetAllocator());
			Add2stringMember("Username", Objencry, jsonDoc, (char*)pEncryption[i].Username);
			Add2stringMember("AuthenticationPassword", Objencry, jsonDoc, (char*)pEncryption[i].AuthenticationPassword);
			Add2stringMember("EncryptedPassword", Objencry, jsonDoc, (char*)pEncryption[i].EncryptedPassword);
			arrData.PushBack(Objencry, jsonDoc.GetAllocator());
		}
		jVal.AddMember(tNameVal, arrData, jsonDoc.GetAllocator());	
		
		return true;
	}

	bool SnmpParam_Data::Getdata4json_EncryptionParam(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc, 
			PEncryptionParam_t* pEncryption, int num)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsArray())
		{
			PEncryptionParam_t* tmp_list = pEncryption;
			hl::json::Value arrMember(hl::json::kArrayType);
			arrMember.CopyFrom(valIt->value, jsonDoc.GetAllocator());
			int tmp_len = arrMember.Size() > num ? num : arrMember.Size(); 
			for(RS_U32 i = 0; i < tmp_len; i++)
			{
            	if(arrMember[i].HasMember("Authentication"))
            	{
					tmp_list->Authentication = arrMember[i]["Authentication"].GetInt();
				}
				if(arrMember[i].HasMember("EncryptedType"))
            	{
					tmp_list->EncryptedType = arrMember[i]["EncryptedType"].GetInt();
				}
				
				if(arrMember[i].HasMember("Username"))
            	{
					std::string tmpstr = arrMember[i]["Username"].GetString();
					rs_memcpy_s(tmp_list->Username, sizeof(tmp_list->Username), tmpstr.c_str(), tmpstr.length());
				}
				if(arrMember[i].HasMember("AuthenticationPassword"))
            	{
					std::string tmpstr = arrMember[i]["AuthenticationPassword"].GetString();
					rs_memcpy_s(tmp_list->AuthenticationPassword, sizeof(tmp_list->AuthenticationPassword), tmpstr.c_str(), tmpstr.length());
				}
				if(arrMember[i].HasMember("EncryptedPassword"))
            	{
					std::string tmpstr = arrMember[i]["EncryptedPassword"].GetString();
					rs_memcpy_s(tmp_list->EncryptedPassword, sizeof(tmp_list->EncryptedPassword), tmpstr.c_str(), tmpstr.length());
				}
				tmp_list++;
			}
		}
		
		return true;
	}
/**********************SnmpParam_Data end*******************************/

/**********************VVPushSubscripParam_Data start*******************************/
	VVPushSubscripParam_Data::VVPushSubscripParam_Data():JsonparamBase(TYPE_NETWORK_VVPUSH)
	{
		rs_memset_s(&_netVVpushPm, sizeof(_netVVpushPm), 0, sizeof(_netVVpushPm));
	}
	
	bool VVPushSubscripParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
	
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{			
					Getdata4json_int("intellect", tMainVal, _netVVpushPm.intellect);
					Getdata4json_arr("motionAlarm", jsonDoc, tMainVal, _netVVpushPm.motionAlarm, sizeof(_netVVpushPm.motionAlarm)/sizeof(_netVVpushPm.motionAlarm[0]));
					Getdata4json_arr("pirAlarm", jsonDoc, tMainVal, _netVVpushPm.pirAlarm, sizeof(_netVVpushPm.pirAlarm)/sizeof(_netVVpushPm.pirAlarm[0]));
					Getdata4json_arr("ioAlarm", jsonDoc, tMainVal, _netVVpushPm.pirAlarm, sizeof(_netVVpushPm.pirAlarm)/sizeof(_netVVpushPm.pirAlarm[0]));
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}

		return true;
	}
	
	bool VVPushSubscripParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		tobjVal.AddMember("intellect", _netVVpushPm.intellect, jsonDoc.GetAllocator());
		AddArrMember("motionAlarm", jsonDoc, tobjVal, _netVVpushPm.motionAlarm, sizeof( _netVVpushPm.motionAlarm)/sizeof( _netVVpushPm.motionAlarm[0]));
		AddArrMember("pirAlarm", jsonDoc, tobjVal, _netVVpushPm.pirAlarm, sizeof( _netVVpushPm.pirAlarm)/sizeof( _netVVpushPm.pirAlarm[0]));
		AddArrMember("ioAlarm", jsonDoc, tobjVal, _netVVpushPm.ioAlarm, sizeof( _netVVpushPm.ioAlarm)/sizeof( _netVVpushPm.ioAlarm[0]));
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	
	bool VVPushSubscripParam_Data::SetDefaultParam()
	{
		_netVVpushPm.intellect = 0;
		CLR_BIT_UNINT(&_netVVpushPm.ioAlarm[0], 0);
		CLR_BIT_UNINT(&_netVVpushPm.pirAlarm[0], 0);
		CLR_BIT_UNINT(&_netVVpushPm.motionAlarm[0], 0);
		return true;
	}
	
	bool VVPushSubscripParam_Data::ValidateParam()
	{
		return true;
	}
	
	void VVPushSubscripParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_netVVpushPm), &_netVVpushPm, sizeof(_netVVpushPm));
	}
	void VVPushSubscripParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_netVVpushPm, sizeof(_netVVpushPm), param, sizeof(_netVVpushPm));
	}
	void *VVPushSubscripParam_Data::GetParamStructPtr()
	{
		return (void *)&_netVVpushPm;
	}

/**********************VVPushSubscripParam_Data end*******************************/

/**********************HttpsParam_Data satrt*******************************/
	HttpsParam_Data::HttpsParam_Data():JsonparamBase(TYPE_NETWORK_HTTPS)
	{
		rs_memset_s(&_nethttpsPm, sizeof(_nethttpsPm), 0, sizeof(_nethttpsPm));
	}
	bool HttpsParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
	
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{			
					Getdata4json_int("HttpsSwitch", tMainVal, _nethttpsPm.HttpsSwitch);
					Getdata4json_int("fileExist", tMainVal, _nethttpsPm.fileExist);
					Getdata4json_int("HttpsType", tMainVal, _nethttpsPm.HttpsType);
					Getdata4json_int("HttpsPort", tMainVal, _nethttpsPm.HttpsPort);
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}

		return true;
	}
	bool HttpsParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		tobjVal.AddMember("HttpsSwitch", _nethttpsPm.HttpsSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("fileExist", _nethttpsPm.fileExist, jsonDoc.GetAllocator());		
		tobjVal.AddMember("HttpsType", _nethttpsPm.HttpsType, jsonDoc.GetAllocator());
		tobjVal.AddMember("HttpsPort", _nethttpsPm.HttpsPort, jsonDoc.GetAllocator());
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	bool HttpsParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;

		if(_nethttpsPm.HttpsSwitch > 1 || _nethttpsPm.HttpsSwitch < 0)
		{
			_nethttpsPm.HttpsSwitch = SWITCH_ON;
			s8RetValue += -1;
		}
		if(_nethttpsPm.HttpsType > 1 || _nethttpsPm.HttpsType < 0)
		{
			_nethttpsPm.HttpsType = 0;
			s8RetValue += -1;
		}
	
		return s8RetValue < 0 ? false:true;
	}
	void HttpsParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_nethttpsPm), &_nethttpsPm, sizeof(_nethttpsPm));
	}
	void HttpsParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_nethttpsPm, sizeof(_nethttpsPm), param, sizeof(_nethttpsPm));
	}
	void *HttpsParam_Data::GetParamStructPtr()		
	{
		return (void *)&_nethttpsPm;
	}

	bool HttpsParam_Data::SetChannelDefaultParam(void* param, RS_U8 i)
	{
		HttpsParam_t* temp_param = (HttpsParam_t *)param;
		
		rs_memset_s(temp_param, sizeof(*temp_param), 0, sizeof(*temp_param));
		temp_param->HttpsSwitch = SWITCH_ON;
		temp_param->HttpsType = 0;
		temp_param->HttpsPort = 443;

		return true;
	}
		
	bool HttpsParam_Data::SetDefaultParam()
	{
		SetChannelDefaultParam(static_cast<void*>(&_nethttpsPm), 0);
		return true;
	}

	void HttpsParam_Data::GetParamStructDefaultData(void *param)
	{
		SetChannelDefaultParam(param, 0);
		return ;
	}

/**********************HttpsParam_Data end*******************************/

/**********************HttpsFileParam_Data start*******************************/
	HttpsFileParam_Data::HttpsFileParam_Data():JsonparamBase(TYPE_NETWORK_HTTPS_FILE)
	{
		rs_memset_s(&_nethttpsfilePm, sizeof(_nethttpsfilePm), 0, sizeof(_nethttpsfilePm));
	}
	bool HttpsFileParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
	
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{			
					Getdata4json_arr("HttpsFileSize", jsonDoc, tMainVal, _nethttpsfilePm.HttpsFileSize, \
									sizeof(_nethttpsfilePm.HttpsFileSize)/sizeof(_nethttpsfilePm.HttpsFileSize[0]));
					Getdata4json_charstring("HttpsFile", tMainVal, _nethttpsfilePm.HttpsFile, sizeof(_nethttpsfilePm.HttpsFile));
					Getdata4json_int("bcompress", tMainVal, _nethttpsfilePm.bcompress);
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	
	bool HttpsFileParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		AddArrMember("HttpsFileSize", jsonDoc, tobjVal, _nethttpsfilePm.HttpsFileSize, \
									sizeof(_nethttpsfilePm.HttpsFileSize)/sizeof(_nethttpsfilePm.HttpsFileSize[0]));
		Add2stringMember("HttpsFile", tobjVal, jsonDoc, _nethttpsfilePm.HttpsFile);
		tobjVal.AddMember("bcompress", _nethttpsfilePm.bcompress, jsonDoc.GetAllocator());
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	
	bool HttpsFileParam_Data::SetDefaultParam()
	{
		//rs_memset_s(&_nethttpsfilePm, sizeof(_nethttpsfilePm), 0, sizeof(_nethttpsfilePm));
		return true;
	}
	
	bool HttpsFileParam_Data::ValidateParam()
	{
		return true;
	}
	void HttpsFileParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_nethttpsfilePm), &_nethttpsfilePm, sizeof(_nethttpsfilePm));
	}
	void HttpsFileParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_nethttpsfilePm, sizeof(_nethttpsfilePm), param, sizeof(_nethttpsfilePm));
	}
	void *HttpsFileParam_Data::GetParamStructPtr()
	{
		return (void *)&_nethttpsfilePm;
	}
		
/**********************HttpsFileParam_Data end*******************************/

/**********************NewEmailParam_Data start*******************************/
	NewEmailParam_Data::NewEmailParam_Data():JsonparamBase(TYPE_NETWORK_EMAIL_NEW)
	{
		rs_memset_s(&_netnewEmailPm, sizeof(NewEmailParam_t), 0, sizeof(NewEmailParam_t));
	}
	
	bool NewEmailParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
	
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{			
					Getdata4json_charstring("SMTP", tMainVal, _netnewEmailPm.SMTP, sizeof(_netnewEmailPm.SMTP));
					Getdata4json_charstring("From", tMainVal, _netnewEmailPm.From, sizeof(_netnewEmailPm.From));
					Getdata4json_charstring("Password", tMainVal, _netnewEmailPm.Password, sizeof(_netnewEmailPm.Password)); 
					Getdata4json_arrstring("To", jsonDoc, tMainVal, _netnewEmailPm.To, \
									sizeof(_netnewEmailPm.To)/sizeof(_netnewEmailPm.To[0]));
					Getdata4json_int("Port", tMainVal, _netnewEmailPm.Port);
					Getdata4json_int("SSLSwitch", tMainVal, _netnewEmailPm.SSLSwitch);
					Getdata4json_int("EmailSwitch", tMainVal, _netnewEmailPm.EmailSwitch);
					Getdata4json_int("Intervaltime", tMainVal, _netnewEmailPm.Intervaltime);
					Getdata4json_int("EmailSwitchCheck", tMainVal, _netnewEmailPm.EmailSwitchCheck);					
					Getdata4json_charstring("usename", tMainVal, _netnewEmailPm.usename, sizeof(_netnewEmailPm.usename));
					Getdata4json_int("kgCheck", tMainVal, _netnewEmailPm.kgCheck);
					Getdata4json_int("EmailType", tMainVal, _netnewEmailPm.EmailType);
					Getdata4json_charstring("OutlookAcount", tMainVal, _netnewEmailPm.OutlookAcount, sizeof(_netnewEmailPm.OutlookAcount));
					Getdata4json_charstring("RefreshToken", tMainVal, _netnewEmailPm.RefreshToken, sizeof(_netnewEmailPm.RefreshToken));
					
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	
	bool NewEmailParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator()); 
		Add2stringMember("SMTP", tobjVal, jsonDoc, _netnewEmailPm.SMTP);
		Add2stringMember("From", tobjVal, jsonDoc, _netnewEmailPm.From);
		Add2stringMember("Password", tobjVal, jsonDoc, _netnewEmailPm.Password);		
		Add2arrStringMember("To", tobjVal, jsonDoc, _netnewEmailPm.To, \
									sizeof(_netnewEmailPm.To)/sizeof(_netnewEmailPm.To[0]));
		tobjVal.AddMember("Port", _netnewEmailPm.Port, jsonDoc.GetAllocator());
		tobjVal.AddMember("SSLSwitch", _netnewEmailPm.SSLSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("EmailSwitch", _netnewEmailPm.EmailSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("Intervaltime", _netnewEmailPm.Intervaltime, jsonDoc.GetAllocator());
		tobjVal.AddMember("EmailSwitchCheck", _netnewEmailPm.EmailSwitchCheck, jsonDoc.GetAllocator());
		Add2stringMember("usename", tobjVal, jsonDoc, _netnewEmailPm.usename);
		tobjVal.AddMember("kgCheck", _netnewEmailPm.kgCheck, jsonDoc.GetAllocator());
		tobjVal.AddMember("EmailType", _netnewEmailPm.EmailType, jsonDoc.GetAllocator());
		Add2stringMember("OutlookAcount", tobjVal, jsonDoc, _netnewEmailPm.OutlookAcount);
		Add2stringMember("RefreshToken", tobjVal, jsonDoc, _netnewEmailPm.RefreshToken);
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	
	bool NewEmailParam_Data::SetDefaultParam()
	{
		rs_memset_s(&_netnewEmailPm, sizeof(NewEmailParam_t), 0, sizeof(NewEmailParam_t));
		_netnewEmailPm.EmailSwitch = SWITCH_OFF;
		_netnewEmailPm.EmailSwitchCheck = SWITCH_OFF;
		_netnewEmailPm.SSLSwitch = SWITCH_OFF;
		_netnewEmailPm.Port = 25;
		_netnewEmailPm.Intervaltime = 1;
		_netnewEmailPm.EmailType = 0;
		return true;
	}
	bool NewEmailParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;

		if(_netnewEmailPm.EmailSwitch >= SWITCH_INVALID)
		{
			_netnewEmailPm.EmailSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(strlen(_netnewEmailPm.SMTP) >= sizeof(_netnewEmailPm.SMTP))
		{
			rs_memset_s(_netnewEmailPm.SMTP, sizeof(_netnewEmailPm.SMTP), 0, sizeof(_netnewEmailPm.SMTP));
			s8RetValue += -1;
		}
		if(strlen(_netnewEmailPm.From) >= sizeof(_netnewEmailPm.From))
		{
			rs_memset_s(_netnewEmailPm.From, sizeof(_netnewEmailPm.From), 0, sizeof(_netnewEmailPm.From));
			s8RetValue += -1;
		}
		if(strlen(_netnewEmailPm.Password) >= sizeof(_netnewEmailPm.Password))
		{
			rs_memset_s(_netnewEmailPm.Password, sizeof(_netnewEmailPm.Password), 0, sizeof(_netnewEmailPm.Password));
			s8RetValue += -1;
		}
		if(strlen(_netnewEmailPm.To[0]) >= sizeof(_netnewEmailPm.To[0]))
		{
			rs_memset_s(_netnewEmailPm.To[0], sizeof(_netnewEmailPm.To[0]), 0, sizeof(_netnewEmailPm.To[0]));
			s8RetValue += -1;
		}
		if(strlen(_netnewEmailPm.To[1]) >= sizeof(_netnewEmailPm.To[1]))
		{
			rs_memset_s(_netnewEmailPm.To[1], sizeof(_netnewEmailPm.To[1]), 0, sizeof(_netnewEmailPm.To[1]));
			s8RetValue += -1;
		}
		if(strlen(_netnewEmailPm.To[2]) >= sizeof(_netnewEmailPm.To[2]))
		{
			rs_memset_s(_netnewEmailPm.To[2], sizeof(_netnewEmailPm.To[2]), 0, sizeof(_netnewEmailPm.To[2]));
			s8RetValue += -1;
		}
		if(_netnewEmailPm.Port == 0xffff || _netnewEmailPm.Port == 0)
		{
			_netnewEmailPm.Port = 25;
			s8RetValue += -1;
		}
		if(_netnewEmailPm.SSLSwitch >= 4)
		{
			_netnewEmailPm.SSLSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(_netnewEmailPm.Intervaltime > 3)
		{
			_netnewEmailPm.Intervaltime = 1;
			s8RetValue += -1;
		}
	
		return s8RetValue < 0 ? false:true;
	}
	
	void NewEmailParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_netnewEmailPm), &_netnewEmailPm, sizeof(_netnewEmailPm));
	}
	void NewEmailParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_netnewEmailPm, sizeof(_netnewEmailPm), param, sizeof(_netnewEmailPm));
	}
	void *NewEmailParam_Data::GetParamStructPtr()
	{
		return (void *)&_netnewEmailPm;
	}

/**********************NewEmailParam_Data end*******************************/

/**********************NewFtpParam_Data start*******************************/
	NewFtpParam_Data::NewFtpParam_Data():JsonparamBase(TYPE_NETWORK_FTP_NEW)
	{
		rs_memset_s(&_netNewftpPm, sizeof(NewFtpParam_t), 0, sizeof(NewFtpParam_t));
	}
	bool NewFtpParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
	
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{			
					Getdata4json_charstring("FtpServer", tMainVal, _netNewftpPm.FtpServer, sizeof(_netNewftpPm.FtpServer));
					Getdata4json_charstring("FtpLoginName", tMainVal, _netNewftpPm.FtpLoginName, sizeof(_netNewftpPm.FtpLoginName));
					Getdata4json_charstring("FtpLoginPwd", tMainVal, _netNewftpPm.FtpLoginPwd, sizeof(_netNewftpPm.FtpLoginPwd)); 
					Getdata4json_int("FtpPort", tMainVal, _netNewftpPm.FtpPort);
					Getdata4json_int("FtpSwitch", tMainVal, _netNewftpPm.FtpSwitch);
					Getdata4json_int("TimeInterval", tMainVal, _netNewftpPm.TimeInterval);
					Getdata4json_int("ReqTypeMask", tMainVal, _netNewftpPm.ReqTypeMask);
					Getdata4json_int("RecType", tMainVal, _netNewftpPm.RecType);					
					Getdata4json_charstring("FilePath", tMainVal, _netNewftpPm.FilePath, sizeof(_netNewftpPm.FilePath));
					Getdata4json_int("VideoSwitch", tMainVal, _netNewftpPm.VideoSwitch);
					Getdata4json_int("VideoStreamType", tMainVal, _netNewftpPm.VideoStreamType);
					Getdata4json_int("FtpMode", tMainVal, _netNewftpPm.FtpMode);
					
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	
	bool NewFtpParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		Add2stringMember("FtpServer", tobjVal, jsonDoc, _netNewftpPm.FtpServer);
		Add2stringMember("FtpLoginName", tobjVal, jsonDoc, _netNewftpPm.FtpLoginName);
		Add2stringMember("FtpLoginPwd", tobjVal, jsonDoc, _netNewftpPm.FtpLoginPwd);	
		tobjVal.AddMember("FtpPort", _netNewftpPm.FtpPort, jsonDoc.GetAllocator());
		tobjVal.AddMember("FtpSwitch", _netNewftpPm.FtpSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("TimeInterval", _netNewftpPm.TimeInterval, jsonDoc.GetAllocator());
		tobjVal.AddMember("ReqTypeMask", _netNewftpPm.ReqTypeMask, jsonDoc.GetAllocator());
		tobjVal.AddMember("RecType", _netNewftpPm.RecType, jsonDoc.GetAllocator());
		Add2stringMember("FilePath", tobjVal, jsonDoc, _netNewftpPm.FilePath);
		tobjVal.AddMember("VideoSwitch", _netNewftpPm.VideoSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("VideoStreamType", _netNewftpPm.VideoStreamType, jsonDoc.GetAllocator());
		tobjVal.AddMember("FtpMode", _netNewftpPm.FtpMode, jsonDoc.GetAllocator());
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	
	bool NewFtpParam_Data::SetDefaultParam()
	{
		rs_memset_s(&_netNewftpPm, sizeof(NewFtpParam_t), 0, sizeof(NewFtpParam_t));
		_netNewftpPm.FtpPort = 21;
		_netNewftpPm.FtpSwitch = SWITCH_OFF;
		_netNewftpPm.TimeInterval = 5;
		_netNewftpPm.VideoSwitch = 0;
		_netNewftpPm.FtpMode = 2;
		return true;
	}
	
	bool NewFtpParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;

		if(_netNewftpPm.FtpSwitch >= SWITCH_INVALID)
		{
			_netNewftpPm.FtpSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(strlen(_netNewftpPm.FtpServer) >= sizeof(_netNewftpPm.FtpServer))
		{
			rs_memset_s(_netNewftpPm.FtpServer, sizeof(_netNewftpPm.FtpServer), 0, sizeof(_netNewftpPm.FtpServer));
			s8RetValue += -1;
		}
		if(strlen(_netNewftpPm.FtpLoginName) >= sizeof(_netNewftpPm.FtpLoginName))
		{
			rs_memset_s(_netNewftpPm.FtpLoginName, sizeof(_netNewftpPm.FtpLoginName), 0, sizeof(_netNewftpPm.FtpLoginName));
			s8RetValue += -1;
		}
		if(strlen(_netNewftpPm.FtpLoginPwd) >= sizeof(_netNewftpPm.FtpLoginPwd))
		{
			rs_memset_s(_netNewftpPm.FtpLoginPwd, sizeof(_netNewftpPm.FtpLoginPwd), 0, sizeof(_netNewftpPm.FtpLoginPwd));
			s8RetValue += -1;
		}
		if(strlen(_netNewftpPm.FilePath) >= sizeof(_netNewftpPm.FilePath))
		{
			rs_memset_s(_netNewftpPm.FilePath, sizeof(_netNewftpPm.FilePath), 0, sizeof(_netNewftpPm.FilePath));
			s8RetValue += -1;
		}
		if(_netNewftpPm.FtpPort == 0x10000 || _netNewftpPm.FtpPort == 0)
		{
			_netNewftpPm.FtpPort = 21;
			s8RetValue += -1;
		}
		if(_netNewftpPm.RecType > 3)
		{
			_netNewftpPm.RecType = 1;
			s8RetValue += -1;
		}
		if(_netNewftpPm.VideoStreamType > 1)
		{
			_netNewftpPm.RecType = 0;
			s8RetValue += -1;
		}
		
		if(_netNewftpPm.FtpMode > FtpUploader::TYPE_SFTP)
		{
			_netNewftpPm.FtpMode = FtpUploader::TYPE_SFTP;
			s8RetValue += -1;
		}
	
		return s8RetValue < 0 ? false:true;
	}
	
	void NewFtpParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_netNewftpPm), &_netNewftpPm, sizeof(_netNewftpPm));
	}
	void NewFtpParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_netNewftpPm, sizeof(_netNewftpPm), param, sizeof(_netNewftpPm));
	}
	void *NewFtpParam_Data::GetParamStructPtr()
	{
		return (void *)&_netNewftpPm;
	}
	
/**********************NewFtpParam_Data end*******************************/

/**********************MulticastParam_Data start*******************************/
	MulticastParam_Data::MulticastParam_Data():JsonparamBase(TYPE_NETWORK_MULTICAST)
	{
		rs_memset_s(&_netMulticastPm, sizeof(MulticastParam_t), 0, sizeof(MulticastParam_t));
	}	
	
	bool MulticastParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
	
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{			
					Getdata4json_charstring("MainMulticastAddr", tMainVal, _netMulticastPm.MainMulticastAddr, sizeof(_netMulticastPm.MainMulticastAddr));
					Getdata4json_charstring("SubMulticastAddr", tMainVal, _netMulticastPm.SubMulticastAddr, sizeof(_netMulticastPm.SubMulticastAddr));
					Getdata4json_charstring("MobileMulticastAddr", tMainVal, _netMulticastPm.MobileMulticastAddr, sizeof(_netMulticastPm.MobileMulticastAddr));	
					Getdata4json_charstring("AudioMulticastAddr", tMainVal, _netMulticastPm.AudioMulticastAddr, sizeof(_netMulticastPm.AudioMulticastAddr));	
					Getdata4json_charstring("MetadataMulticastAddr", tMainVal, _netMulticastPm.MetadataMulticastAddr, sizeof(_netMulticastPm.MetadataMulticastAddr));	
					Getdata4json_int("MainMulticastPort", tMainVal, _netMulticastPm.MainMulticastPort);
					Getdata4json_int("SubMulticastPort", tMainVal, _netMulticastPm.SubMulticastPort);
					Getdata4json_int("MobileMulticastPort", tMainVal, _netMulticastPm.MobileMulticastPort);
					Getdata4json_int("AudioMulticastPort", tMainVal, _netMulticastPm.AudioMulticastPort);
					Getdata4json_int("MetadataMulticastPort", tMainVal, _netMulticastPm.MetadataMulticastPort);
					Getdata4json_int("MulticastSwitch", tMainVal, _netMulticastPm.MulticastSwitch);
					Getdata4json_int("SubMulticastwitch", tMainVal, _netMulticastPm.SubMulticastwitch);
				
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	
	bool MulticastParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
	
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		Add2stringMember("MainMulticastAddr", tobjVal, jsonDoc, _netMulticastPm.MainMulticastAddr);
		Add2stringMember("SubMulticastAddr", tobjVal, jsonDoc, _netMulticastPm.SubMulticastAddr);
		Add2stringMember("MobileMulticastAddr", tobjVal, jsonDoc, _netMulticastPm.MobileMulticastAddr); 
		Add2stringMember("AudioMulticastAddr", tobjVal, jsonDoc, _netMulticastPm.AudioMulticastAddr);
		Add2stringMember("MetadataMulticastAddr", tobjVal, jsonDoc, _netMulticastPm.MetadataMulticastAddr); 
		tobjVal.AddMember("MainMulticastPort", _netMulticastPm.MainMulticastPort, jsonDoc.GetAllocator());
		tobjVal.AddMember("SubMulticastPort", _netMulticastPm.SubMulticastPort, jsonDoc.GetAllocator());
		tobjVal.AddMember("MobileMulticastPort", _netMulticastPm.MobileMulticastPort, jsonDoc.GetAllocator());
		tobjVal.AddMember("AudioMulticastPort", _netMulticastPm.AudioMulticastPort, jsonDoc.GetAllocator());
		tobjVal.AddMember("MetadataMulticastPort", _netMulticastPm.MetadataMulticastPort, jsonDoc.GetAllocator());
		tobjVal.AddMember("MulticastSwitch", _netMulticastPm.MulticastSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("SubMulticastwitch", _netMulticastPm.SubMulticastwitch, jsonDoc.GetAllocator());
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	
	bool MulticastParam_Data::ValidateParam()
	{
		return true;
	}
	void MulticastParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_netMulticastPm), &_netMulticastPm, sizeof(_netMulticastPm));
	}
	void MulticastParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_netMulticastPm, sizeof(_netMulticastPm), param, sizeof(_netMulticastPm));
	}
	void *MulticastParam_Data::GetParamStructPtr()
	{
		return (void *)&_netMulticastPm;
	}
	
	bool MulticastParam_Data::SetChannelDefaultParam(void* param, RS_U8 i)
	{
		MulticastParam_t* temp_param= (MulticastParam_t *)param;
		
		rs_memset_s(temp_param, sizeof(*temp_param), 0, sizeof(*temp_param));
		temp_param->MulticastSwitch = 1;
		temp_param->SubMulticastwitch = 1;
		rs_memcpy_s(temp_param->MainMulticastAddr, sizeof(temp_param->MainMulticastAddr), MULTICASTADDR, sizeof(MULTICASTADDR));
		rs_memcpy_s(temp_param->SubMulticastAddr, sizeof(temp_param->SubMulticastAddr), MULTICASTADDR, sizeof(MULTICASTADDR));
		rs_memcpy_s(temp_param->MobileMulticastAddr, sizeof(temp_param->MobileMulticastAddr), MULTICASTADDR, sizeof(MULTICASTADDR));
		rs_memcpy_s(temp_param->AudioMulticastAddr, sizeof(temp_param->AudioMulticastAddr), MULTICASTADDR, sizeof(MULTICASTADDR));
		rs_memcpy_s(temp_param->MetadataMulticastAddr, sizeof(temp_param->MetadataMulticastAddr), MULTICASTADDR, sizeof(MULTICASTADDR));
		temp_param->MainMulticastPort = 10000;
		temp_param->SubMulticastPort = 10002;
		temp_param->MobileMulticastPort = 10004;
		temp_param->AudioMulticastPort = 10008;
		temp_param->MetadataMulticastPort = 10012;

		return true;
	}
		
	bool MulticastParam_Data::SetDefaultParam()
	{
		SetChannelDefaultParam(static_cast<void*>(&_netMulticastPm), 0);
		return true;
	}

	void MulticastParam_Data::GetParamStructDefaultData(void *param)
	{
		SetChannelDefaultParam(param, 0);
		return ;
	}

/**********************MulticastParam_Data end*******************************/

/**********************CloudStorageParam_Data start *******************************/

	CloudStorageParam_Data::CloudStorageParam_Data():JsonparamBase(TYPE_NETWORK_CLOUD)
	{
		rs_memset_s(&_netCloudstoPm, sizeof(CloudStorageParam_t), 0, sizeof(CloudStorageParam_t));
	}
	bool CloudStorageParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
	
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{			
					Getdata4json_charstring("DirName", tMainVal, _netCloudstoPm.DirName, sizeof(_netCloudstoPm.DirName));
					Getdata4json_int("CloudSwitch", tMainVal, _netCloudstoPm.CloudSwitch);
					Getdata4json_int("CloudType", tMainVal, _netCloudstoPm.CloudType);
					Getdata4json_int("TimeTrigger", tMainVal, _netCloudstoPm.TimeTrigger);
					Getdata4json_int("MotionSwitch", tMainVal, _netCloudstoPm.MotionSwitch);
					
					GetvalueData4json_NewEmailParam("CloudEmail", tMainVal, jsonDoc, &_netCloudstoPm.CloudEmail);
					GetvalueData4json_NewFtpParam("CloudFtp", tMainVal, jsonDoc, &_netCloudstoPm.CloudFtp);
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	bool CloudStorageParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
	
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		Add2stringMember("DirName", tobjVal, jsonDoc, _netCloudstoPm.DirName);
		tobjVal.AddMember("CloudSwitch", _netCloudstoPm.CloudSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("CloudType", _netCloudstoPm.CloudType, jsonDoc.GetAllocator());
		tobjVal.AddMember("TimeTrigger", _netCloudstoPm.TimeTrigger, jsonDoc.GetAllocator());
		tobjVal.AddMember("MotionSwitch", _netCloudstoPm.MotionSwitch, jsonDoc.GetAllocator());
		AddvalueData2json_NewEmailParam("CloudEmail", tobjVal, jsonDoc, &_netCloudstoPm.CloudEmail);
		AddvalueData2json_NewFtpParam("CloudFtp", tobjVal, jsonDoc, &_netCloudstoPm.CloudFtp);
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	bool CloudStorageParam_Data::SetDefaultParam()
	{
		rs_memset_s(&_netCloudstoPm, sizeof(CloudStorageParam_t), 0, sizeof(CloudStorageParam_t));
		_netCloudstoPm.CloudSwitch = SWITCH_OFF;
		_netCloudstoPm.CloudType = 0;
		_netCloudstoPm.TimeTrigger = 0;
		rs_strcpy_s(_netCloudstoPm.DirName, sizeof(_netCloudstoPm.DirName), "CloudIPC");
		//rs_strcpy_s(_netCloudstoPm.CloudVer, sizeof(_netCloudstoPm.CloudVer), "V1.0.0");
		_netCloudstoPm.CloudEmail.EmailSwitch = SWITCH_OFF;
		_netCloudstoPm.CloudFtp.FtpSwitch = SWITCH_OFF;
		return true;
	}
	bool CloudStorageParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;

		if(_netCloudstoPm.CloudSwitch >= SWITCH_INVALID)
		{

			_netCloudstoPm.CloudSwitch = SWITCH_OFF;

			s8RetValue += -1;
		}
		#if 0
		for(RS_S32 i = 0; i < 3; i++)
		{
			if(strlen(_netCloudstoPm.Key[i]) >= sizeof(_netCloudstoPm.Key[i]))
			{
				rs_memset_s(_netCloudstoPm.Key[i], sizeof(_netCloudstoPm.Key[i]), 0, sizeof(_netCloudstoPm.Key[i]));
				s8RetValue += -1;
			}
			if(strlen(_netCloudstoPm.Secret[i]) >= sizeof(_netCloudstoPm.Secret[i]))
			{
				rs_memset_s(_netCloudstoPm.Secret[i],sizeof(_netCloudstoPm.Secret[i]),0,sizeof(_netCloudstoPm.Secret[i]));
				s8RetValue += -1;
			}
		}
		#endif
		if(strlen(_netCloudstoPm.DirName) >= sizeof(_netCloudstoPm.DirName))
		{
			rs_memset_s(_netCloudstoPm.DirName, sizeof(_netCloudstoPm.DirName), 0, sizeof(_netCloudstoPm.DirName));
			s8RetValue += -1;
		}
		//if(strlen(_netCloudstoPm.FTPPATH) >= sizeof(_netCloudstoPm.FTPPATH))
		//{
		//	rs_memset_s(_netCloudstoPm.FTPPATH ,sizeof(_netCloudstoPm.FTPPATH), 0 ,sizeof(_netCloudstoPm.FTPPATH));
		//	s8RetValue += -1;
		//}
		//if(strlen(_netCloudstoPm.CloudVer) > sizeof(_netCloudstoPm.CloudVer))
		//{
		//	rs_memset_s(_netCloudstoPm.CloudVer,sizeof(_netCloudstoPm.CloudVer), 0 ,sizeof(_netCloudstoPm.CloudVer));
		//	s8RetValue += -1;
		//}
		if(_netCloudstoPm.CloudType > 1)
		{

			_netCloudstoPm.CloudType = 0;

			s8RetValue += -1;
		}
		if(_netCloudstoPm.TimeTrigger > 1)
		{
			_netCloudstoPm.TimeTrigger = 0;
			s8RetValue += -1;
		}
		//s8RetValue += CheckNetNewEmailPara(&_netCloudstoPm.CloudEmail,bModify);
		//s8RetValue += CheckNetNewFtpPara(&_netCloudstoPm.CloudFtp,bModify);
	
		return s8RetValue < 0 ? false:true;
	}
	void CloudStorageParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(CloudStorageParam_t), &_netCloudstoPm, sizeof(CloudStorageParam_t));
	}
	void CloudStorageParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_netCloudstoPm, sizeof(CloudStorageParam_t), param, sizeof(CloudStorageParam_t));
	}
	void *CloudStorageParam_Data::GetParamStructPtr()
	{
		return (void *)&_netCloudstoPm;
	}

	
	#ifdef _SUPPORT_CUSTOM_CONFIG_
	bool CloudStorageParam_Data::SetDefaultCustomerParam(const CustomDefParam_t* pstCustomDefparam, unsigned char chn)
	{
		if(CustomConfig::Instance()->chkCustomparamMap(CloudStorageParam_t_CloudSwitch_E))
			_netCloudstoPm.CloudSwitch = pstCustomDefparam->CloudStorageParam_t_CloudSwitch;
		if(CustomConfig::Instance()->chkCustomparamMap(CloudStorageParam_t_CloudType_E))
			_netCloudstoPm.CloudType = pstCustomDefparam->CloudStorageParam_t_CloudType;

		return true;
	}
	bool CloudStorageParam_Data::ValidateCustomerParam(const CustomDefParam_t* pstCustomDefparam)
	{
		RS_S8 s8RetValue = 0;
		if(_netCloudstoPm.CloudSwitch >= SWITCH_INVALID)
		{			
			_netCloudstoPm.CloudSwitch = pstCustomDefparam->CloudStorageParam_t_CloudSwitch;
			s8RetValue += -1;
		}
		if(_netCloudstoPm.CloudType > 1)
		{
			_netCloudstoPm.CloudType = pstCustomDefparam->CloudStorageParam_t_CloudType;
			s8RetValue += -1;
		}

		return s8RetValue < 0? false:true;
	}
	#endif

	bool CloudStorageParam_Data::AddvalueData2json_NewEmailParam(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			NewEmailParam_t* setdata)
	{		
		hl::json::Value tobjeml(hl::json::kObjectType);
		Add2stringMember("SMTP", tobjeml, jsonDoc, setdata->SMTP);
		Add2stringMember("From", tobjeml, jsonDoc, setdata->From);
		Add2stringMember("Password", tobjeml, jsonDoc, setdata->Password);
		Add2arrStringMember("To", tobjeml, jsonDoc, setdata->To, \
									sizeof(setdata->To)/sizeof(setdata->To[0]));
		tobjeml.AddMember("Port", setdata->Port, jsonDoc.GetAllocator());
		tobjeml.AddMember("SSLSwitch", setdata->SSLSwitch, jsonDoc.GetAllocator());
		tobjeml.AddMember("EmailSwitch", setdata->EmailSwitch, jsonDoc.GetAllocator());
		tobjeml.AddMember("Intervaltime", setdata->Intervaltime, jsonDoc.GetAllocator());
		tobjeml.AddMember("EmailSwitchCheck", setdata->EmailSwitchCheck, jsonDoc.GetAllocator());
		Add2stringMember("usename", tobjeml, jsonDoc, setdata->usename);
		tobjeml.AddMember("kgCheck", setdata->kgCheck, jsonDoc.GetAllocator());

		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		jVal.AddMember(tNameVal, tobjeml, jsonDoc.GetAllocator());	
		
		return true;
	}
 
	bool CloudStorageParam_Data::GetvalueData4json_NewEmailParam(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			NewEmailParam_t* setdata)
	{
		BOOST_AUTO(valIt, jVal.FindMember(fName));
		if(valIt != jVal.MemberEnd() && valIt->value.IsObject())
		{
			Getdata4json_charstring("SMTP", valIt->value, setdata->SMTP, sizeof(setdata->SMTP));
			Getdata4json_charstring("From", valIt->value, setdata->From, sizeof(setdata->From));
			Getdata4json_charstring("Password", valIt->value, setdata->Password, sizeof(setdata->Password));	
			Getdata4json_arrstring("To", jsonDoc, valIt->value, setdata->To, \
							sizeof(setdata->To)/sizeof(setdata->To[0]));
			Getdata4json_int("Port", valIt->value, setdata->Port);
			Getdata4json_int("SSLSwitch", valIt->value, setdata->SSLSwitch);
			Getdata4json_int("EmailSwitch", valIt->value, setdata->EmailSwitch);
			Getdata4json_int("Intervaltime", valIt->value, setdata->Intervaltime);
			Getdata4json_int("EmailSwitchCheck", valIt->value, setdata->EmailSwitchCheck);					
			Getdata4json_charstring("usename", valIt->value, setdata->usename, sizeof(setdata->usename));
			Getdata4json_int("kgCheck", valIt->value, setdata->kgCheck);
		}
		
		return true;
	}

	bool CloudStorageParam_Data::AddvalueData2json_NewFtpParam(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			NewFtpParam_t* setdata)
	{
		hl::json::Value tobjftp(hl::json::kObjectType);
		
		Add2stringMember("FtpServer", tobjftp, jsonDoc, setdata->FtpServer);
		Add2stringMember("FtpLoginName", tobjftp, jsonDoc, setdata->FtpLoginName);
		Add2stringMember("FtpLoginPwd", tobjftp, jsonDoc, setdata->FtpLoginPwd);	
		tobjftp.AddMember("FtpPort", setdata->FtpPort, jsonDoc.GetAllocator());
		tobjftp.AddMember("FtpSwitch", setdata->FtpSwitch, jsonDoc.GetAllocator());
		tobjftp.AddMember("TimeInterval", setdata->TimeInterval, jsonDoc.GetAllocator());
		tobjftp.AddMember("ReqTypeMask", setdata->ReqTypeMask, jsonDoc.GetAllocator());
		tobjftp.AddMember("RecType", setdata->RecType, jsonDoc.GetAllocator());
		Add2stringMember("FilePath", tobjftp, jsonDoc, setdata->FilePath);
		tobjftp.AddMember("VideoSwitch", setdata->VideoSwitch, jsonDoc.GetAllocator());
		tobjftp.AddMember("VideoStreamType", setdata->VideoStreamType, jsonDoc.GetAllocator());
		tobjftp.AddMember("FtpMode", setdata->FtpMode, jsonDoc.GetAllocator());

		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		jVal.AddMember(tNameVal, tobjftp, jsonDoc.GetAllocator());	
		
		return true;
	}
 
	bool CloudStorageParam_Data::GetvalueData4json_NewFtpParam(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			NewFtpParam_t* setdata)
	{
		BOOST_AUTO(valIt, jVal.FindMember(fName));
		if(valIt != jVal.MemberEnd() && valIt->value.IsObject())
		{
			Getdata4json_charstring("FtpServer", valIt->value, setdata->FtpServer, sizeof(setdata->FtpServer));
			Getdata4json_charstring("FtpLoginName", valIt->value, setdata->FtpLoginName, sizeof(setdata->FtpLoginName));
			Getdata4json_charstring("FtpLoginPwd", valIt->value, setdata->FtpLoginPwd, sizeof(setdata->FtpLoginPwd)); 
			Getdata4json_int("FtpPort", valIt->value, setdata->FtpPort);
			Getdata4json_int("FtpSwitch", valIt->value, setdata->FtpSwitch);
			Getdata4json_int("TimeInterval", valIt->value, setdata->TimeInterval);
			Getdata4json_int("ReqTypeMask", valIt->value, setdata->ReqTypeMask);
			Getdata4json_int("RecType", valIt->value, setdata->RecType);					
			Getdata4json_charstring("FilePath", valIt->value, setdata->FilePath, sizeof(setdata->FilePath));
			Getdata4json_int("VideoSwitch", valIt->value, setdata->VideoSwitch);
			Getdata4json_int("VideoStreamType", valIt->value, setdata->VideoStreamType);	
			Getdata4json_int("FtpMode", valIt->value, setdata->FtpMode);
		}
		
		return true;
	}
		
		
/**********************CloudStorageParam_Data end *******************************/


/**********************NewWifiParam_Data start*******************************/
	NewWifiParam_Data::NewWifiParam_Data():JsonparamBase(TYPE_NETWORK_WIFI_NEW)
	{
		rs_memset_s(&_netNewWifiPm, sizeof(NewWifiParam_t), 0, sizeof(NewWifiParam_t));
	}
	bool NewWifiParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
	
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{			
					Getdata4json_charstring("ssid", tMainVal, _netNewWifiPm.ssid, sizeof(_netNewWifiPm.ssid));
					Getdata4json_charstring("pwd", tMainVal, _netNewWifiPm.pwd, sizeof(_netNewWifiPm.pwd));
					Getdata4json_arr("ip", jsonDoc, tMainVal, _netNewWifiPm.ip, sizeof(_netNewWifiPm.ip)/sizeof(_netNewWifiPm.ip[0]));	
					Getdata4json_arr("netmask", jsonDoc, tMainVal, _netNewWifiPm.netmask, sizeof(_netNewWifiPm.netmask)/sizeof(_netNewWifiPm.netmask[0]));	
					Getdata4json_arr("gateway", jsonDoc, tMainVal, _netNewWifiPm.gateway, sizeof(_netNewWifiPm.gateway)/sizeof(_netNewWifiPm.gateway[0]));	
					Getdata4json_arr("dns", jsonDoc, tMainVal, _netNewWifiPm.dns, sizeof(_netNewWifiPm.dns)/sizeof(_netNewWifiPm.dns[0]));	
					//Getdata4json_arr("mac", jsonDoc, tMainVal, _netNewWifiPm.mac, sizeof(_netNewWifiPm.mac)/sizeof(_netNewWifiPm.mac[0]));	
					Getdata4json_int("encryptType", tMainVal, _netNewWifiPm.encryptType);
					Getdata4json_int("wifiSwitch", tMainVal, _netNewWifiPm.wifiSwitch);
					Getdata4json_int("netMode", tMainVal, _netNewWifiPm.netMode);
					Getdata4json_int("isOnlineAPconnect", tMainVal, _netNewWifiPm.isOnlineAPconnect);	
					Getdata4json_int("authMode", tMainVal, _netNewWifiPm.authMode);
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	bool NewWifiParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
	
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		Add2stringMember("ssid", tobjVal, jsonDoc, _netNewWifiPm.ssid);
		Add2stringMember("pwd", tobjVal, jsonDoc, _netNewWifiPm.pwd);
		AddArrMember("ip", jsonDoc, tobjVal, _netNewWifiPm.ip, sizeof(_netNewWifiPm.ip)/sizeof(_netNewWifiPm.ip[0])); 
		AddArrMember("netmask", jsonDoc, tobjVal, _netNewWifiPm.netmask, sizeof(_netNewWifiPm.netmask)/sizeof(_netNewWifiPm.netmask[0]));
		AddArrMember("gateway", jsonDoc, tobjVal, _netNewWifiPm.gateway, sizeof(_netNewWifiPm.gateway)/sizeof(_netNewWifiPm.gateway[0])); 
		AddArrMember("dns", jsonDoc, tobjVal, _netNewWifiPm.dns, sizeof(_netNewWifiPm.dns)/sizeof(_netNewWifiPm.dns[0])); 
		//AddArrMember("mac", jsonDoc, tobjVal, _netNewWifiPm.mac, sizeof(_netNewWifiPm.mac)/sizeof(_netNewWifiPm.mac[0])); 
		tobjVal.AddMember("encryptType", _netNewWifiPm.encryptType, jsonDoc.GetAllocator());
		tobjVal.AddMember("wifiSwitch", _netNewWifiPm.wifiSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("netMode", _netNewWifiPm.netMode, jsonDoc.GetAllocator());
		tobjVal.AddMember("isOnlineAPconnect", _netNewWifiPm.isOnlineAPconnect, jsonDoc.GetAllocator());
		tobjVal.AddMember("authMode", _netNewWifiPm.authMode, jsonDoc.GetAllocator());
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	bool NewWifiParam_Data::SetDefaultParam()
	{
		rs_memset_s(&_netNewWifiPm, sizeof(NewWifiParam_t), 0, sizeof(NewWifiParam_t));
		return true;
	}
	
	bool NewWifiParam_Data::ValidateParam()
	{
		return true;
	}
	void NewWifiParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_netNewWifiPm), &_netNewWifiPm, sizeof(_netNewWifiPm));
	}
	void NewWifiParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_netNewWifiPm, sizeof(_netNewWifiPm), param, sizeof(_netNewWifiPm));	
	}
	void *NewWifiParam_Data::GetParamStructPtr()
	{
		return (void *)&_netNewWifiPm;
	}

/**********************NewWifiParam_Data end*******************************/
	
/********************** PlatformParam_Data start *******************************/

	PlatformParam_Data::PlatformParam_Data():JsonparamBase(TYPE_NETWORK_PLATFORM)
	{
		rs_memset_s(&_netplatfPm, sizeof(_netplatfPm), 0, sizeof(_netplatfPm));
	}
	bool PlatformParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
	
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{
					Getdata4json_charstring("PuID", tMainVal, _netplatfPm.PuID, sizeof(_netplatfPm.PuID));
					Getdata4json_charstring("PlatformIPAddr", tMainVal, _netplatfPm.PlatformIPAddr, sizeof(_netplatfPm.PlatformIPAddr));
					
					Getdata4json_int("PlatformShowTag", tMainVal, _netplatfPm.PlatformShowTag);
					Getdata4json_int("PlatformPort", tMainVal, _netplatfPm.PlatformPort);
					Getdata4json_int("PlatformSelect", tMainVal, _netplatfPm.PlatformSelect);
					Getdata4json_int("PlatformSwitch", tMainVal, _netplatfPm.PlatformSwitch);	
					Getdata4json_int("MediaConType", tMainVal, _netplatfPm.MediaConType);
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	bool PlatformParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
	
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		Add2stringMember("PuID", tobjVal, jsonDoc, _netplatfPm.PuID);
		Add2stringMember("PlatformIPAddr", tobjVal, jsonDoc, _netplatfPm.PlatformIPAddr);
		
		tobjVal.AddMember("PlatformShowTag", _netplatfPm.PlatformShowTag, jsonDoc.GetAllocator());
		tobjVal.AddMember("PlatformPort", _netplatfPm.PlatformPort, jsonDoc.GetAllocator());
		tobjVal.AddMember("PlatformSelect", _netplatfPm.PlatformSelect, jsonDoc.GetAllocator());
		tobjVal.AddMember("PlatformSwitch", _netplatfPm.PlatformSwitch, jsonDoc.GetAllocator());
		tobjVal.AddMember("MediaConType", _netplatfPm.MediaConType, jsonDoc.GetAllocator());
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	bool PlatformParam_Data::SetDefaultParam()
	{
		rs_memset_s(&_netplatfPm, sizeof(PlatformParam_t), 0, sizeof(PlatformParam_t));
		return true;
	}
	bool PlatformParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
	
		if(_netplatfPm.PlatformSwitch >= SWITCH_INVALID)
		{
			_netplatfPm.PlatformSwitch = SWITCH_ON;
			s8RetValue += -1;
		}
		if (strlen(_netplatfPm.PuID) >= sizeof(_netplatfPm.PuID))
		{
			rs_strcpy_s(_netplatfPm.PuID, sizeof(_netplatfPm.PuID), "1003000000000000000000000000");
			s8RetValue += -1;
		}
		if (strlen(_netplatfPm.PlatformIPAddr) >= sizeof(_netplatfPm.PlatformIPAddr))
		{
			rs_strcpy_s(_netplatfPm.PlatformIPAddr, sizeof(_netplatfPm.PlatformIPAddr), "192.168.1.101");
			s8RetValue += -1;
		}
		if(_netplatfPm.PlatformPort == 0xffff || _netplatfPm.PlatformPort == 0)
		{
			_netplatfPm.PlatformPort = 9005;
			s8RetValue += -1;
		}
		if(_netplatfPm.PlatformSelect > 2)
		{
			_netplatfPm.PlatformSelect = 0;
			s8RetValue += -1;
		}
		if(_netplatfPm.MediaConType > 1)
		{
			_netplatfPm.MediaConType = 0;
			s8RetValue += -1;
		}

		return s8RetValue < 0 ? false:true;
	}
	void PlatformParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(PlatformParam_t), &_netplatfPm, sizeof(PlatformParam_t));
	}
	void PlatformParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_netplatfPm, sizeof(PlatformParam_t), param, sizeof(PlatformParam_t));
	}
	void *PlatformParam_Data::GetParamStructPtr()
	{
		return (void *)&_netplatfPm;
	}
/********************** PlatformParam_Data end *******************************/
	
/********************** MobileParam_Data start *******************************/

	
	MobileParam_Data::MobileParam_Data():JsonparamBase(TYPE_NETWORK_MOBILE)
	{
		rs_memset_s(&_netmobilePm, sizeof(MobileParam_t), 0, sizeof(MobileParam_t));
	}
	bool MobileParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
	
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{
					Getdata4json_charstring("UserName", tMainVal, _netmobilePm.UserName, sizeof(_netmobilePm.UserName));
					Getdata4json_charstring("UserPwd", tMainVal, _netmobilePm.UserPwd, sizeof(_netmobilePm.UserPwd));
					
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	bool MobileParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
	
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		Add2stringMember("UserName", tobjVal, jsonDoc, _netmobilePm.UserName);
		Add2stringMember("UserPwd", tobjVal, jsonDoc, _netmobilePm.UserPwd);
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	bool MobileParam_Data::SetDefaultParam()
	{
		rs_memset_s(&_netmobilePm, sizeof(MobileParam_t), 0, sizeof(MobileParam_t));
		rs_strcpy_s(_netmobilePm.UserName, sizeof(_netmobilePm.UserName), USER_CONFIG);
		rs_strcpy_s(_netmobilePm.UserPwd, sizeof(_netmobilePm.UserPwd), EASYSTRING_6);
		return true;
	}
	bool MobileParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
	
		if(strlen(_netmobilePm.UserName) >= sizeof(_netmobilePm.UserName))
		{
			rs_memset_s(_netmobilePm.UserName, sizeof(_netmobilePm.UserName), 0, sizeof(_netmobilePm.UserName));
			s8RetValue += -1;
		}
		if(strlen(_netmobilePm.UserPwd) >= sizeof(_netmobilePm.UserPwd))
		{
			rs_memset_s(_netmobilePm.UserPwd, sizeof(_netmobilePm.UserPwd), 0, sizeof(_netmobilePm.UserPwd));
			s8RetValue += -1;
		}
		
		return s8RetValue < 0 ? false:true;
	}
	void MobileParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(MobileParam_t), &_netmobilePm, sizeof(MobileParam_t));
	}
	void MobileParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_netmobilePm, sizeof(MobileParam_t), param, sizeof(MobileParam_t));
	}
	void *MobileParam_Data::GetParamStructPtr()
	{
		return (void *)&_netmobilePm;
	}
	
/********************** MobileParam_Data end *******************************/

/**********************IPFilterParam_Data start*************************/
	NewIPFilterParam_Data::NewIPFilterParam_Data():JsonparamBase(TYPE_NETWORK_IPFILTER_NEW)
	{
		rs_memset_s(&_netIPFilterPm, sizeof(NewIPFilterParam_t), 0, sizeof(NewIPFilterParam_t));
	}

	bool NewIPFilterParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
		
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{	
					Getdata4json_int("EnableIPFilter", tMainVal, _netIPFilterPm.EnableIPFilter);
					Getdata4json_int("ChooseIPFilter", tMainVal, _netIPFilterPm.ChooseIPFilter);
					Getdata4json_int("RestrictedType", tMainVal, _netIPFilterPm.RestrictedType);
					Getdata4json_int("BlacklistCount", tMainVal, _netIPFilterPm.BlacklistCount);
					Getdata4json_int("WhitelistCount", tMainVal, _netIPFilterPm.WhitelistCount);
					Getdata4json_filterList("Blacklist", tMainVal, jsonDoc, _netIPFilterPm.Blacklist, _netIPFilterPm.BlacklistCount);
					Getdata4json_filterList("Whitelist", tMainVal, jsonDoc, _netIPFilterPm.Whitelist, _netIPFilterPm.WhitelistCount);
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}
			return true;
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
		
	bool NewIPFilterParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		
		tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
		tobjVal.AddMember("EnableIPFilter", _netIPFilterPm.EnableIPFilter, jsonDoc.GetAllocator());
		tobjVal.AddMember("ChooseIPFilter", _netIPFilterPm.ChooseIPFilter, jsonDoc.GetAllocator());
		tobjVal.AddMember("RestrictedType", _netIPFilterPm.RestrictedType, jsonDoc.GetAllocator());
		tobjVal.AddMember("BlacklistCount", _netIPFilterPm.BlacklistCount, jsonDoc.GetAllocator());
		tobjVal.AddMember("WhitelistCount", _netIPFilterPm.WhitelistCount, jsonDoc.GetAllocator());
		Add2filterListMember("Blacklist", tobjVal, jsonDoc, _netIPFilterPm.Blacklist, _netIPFilterPm.BlacklistCount);
		Add2filterListMember("Whitelist", tobjVal, jsonDoc, _netIPFilterPm.Whitelist, _netIPFilterPm.WhitelistCount);	
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	bool NewIPFilterParam_Data::SetDefaultParam()
	{
		rs_memset_s(&_netIPFilterPm, sizeof(NewIPFilterParam_t), 0, sizeof(NewIPFilterParam_t));
		_netIPFilterPm.EnableIPFilter = SWITCH_OFF;

#ifndef _SDK_FLASH_8M_
		Cmder::system("/mnt/iptables -F");
		Cmder::system("/mnt/iptables -P INPUT ACCEPT");
#endif
		return true;
	}
	bool NewIPFilterParam_Data::ValidateParam()
	{
		return true;
	}
	void NewIPFilterParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_netIPFilterPm), &_netIPFilterPm, sizeof(_netIPFilterPm));
	}
	void NewIPFilterParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_netIPFilterPm, sizeof(_netIPFilterPm), param, sizeof(_netIPFilterPm));
	}	
	void *NewIPFilterParam_Data::GetParamStructPtr()
	{
		return (void*)&_netIPFilterPm;
	}
	
	bool NewIPFilterParam_Data::Getdata4json_filterList(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc, 
				NewFilterIPAddress_t* filterList, int num)
	{
		auto valIt = jVal.FindMember(fName);
		if(valIt != jVal.MemberEnd() && valIt->value.IsArray())
		{
			NewFilterIPAddress_t* tmp_list = filterList;
			hl::json::Value arrMember(hl::json::kArrayType);
			arrMember.CopyFrom(valIt->value, jsonDoc.GetAllocator());
			int tmp_len = arrMember.Size() > num ? num : arrMember.Size(); 
			for(RS_U32 i = 0; i < tmp_len; i++)
			{
				if(arrMember[i].HasMember("StartIPAddress"))
				{
					std::string tmpstr = arrMember[i]["StartIPAddress"].GetString();
					rs_memcpy_s(tmp_list->StartIPAddress, sizeof(tmp_list->StartIPAddress), tmpstr.c_str(), tmpstr.length());
				}
				if(arrMember[i].HasMember("EndIPAddress"))
				{
					std::string tmpstr = arrMember[i]["EndIPAddress"].GetString();
					rs_memcpy_s(tmp_list->EndIPAddress, sizeof(tmp_list->EndIPAddress), tmpstr.c_str(), tmpstr.length());
				}
				if(arrMember[i].HasMember("IPType"))
				{
					tmp_list->IPType = arrMember[i]["IPType"].GetInt();
				}
				tmp_list++;
			}
		}
		
		return true;
	}
	
	bool NewIPFilterParam_Data::Add2filterListMember(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc, 
			NewFilterIPAddress_t* filterList, int num)
	{
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		hl::json::Value arrData(hl::json::kArrayType);
		for(int i = 0; i < num; ++i)
		{
			hl::json::Value listObj(hl::json::kObjectType);
			Add2stringMember("StartIPAddress", listObj, jsonDoc, (char*)filterList[i].StartIPAddress);
			Add2stringMember("EndIPAddress", listObj, jsonDoc, (char*)filterList[i].EndIPAddress);
			listObj.AddMember("IPType", filterList[i].IPType, jsonDoc.GetAllocator());
			arrData.PushBack(listObj, jsonDoc.GetAllocator());
		}
		jVal.AddMember(tNameVal, arrData, jsonDoc.GetAllocator());	
		return true;

	}
/**********************IPFilterParam_Data end****************************/
			
/*********************DeterrenceParam_Data start****************************/
#ifdef _SUPPORT_NETWORK_IEEE8021X_
	NEW_IEEE8021XParam_Data::NEW_IEEE8021XParam_Data():JsonparamBase(TYPE_IEEE8021X)
	{
		rs_memset_s(&_netIEEE8021Xpm, sizeof(_netIEEE8021Xpm), 0, sizeof(_netIEEE8021Xpm));
	}
		
	bool NEW_IEEE8021XParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
	
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{
					Getdata4json_charstring("user_name", tMainVal, _netIEEE8021Xpm.user_name, sizeof(_netIEEE8021Xpm.user_name));
					Getdata4json_charstring("password", tMainVal, _netIEEE8021Xpm.password, sizeof(_netIEEE8021Xpm.password));
					Getdata4json_HttpsCustomParam("http_ca_cert", tMainVal, jsonDoc, &_netIEEE8021Xpm.ca_cert);
					Getdata4json_HttpsCustomParam("http_client_cert", tMainVal, jsonDoc, &_netIEEE8021Xpm.client_cert);
					Getdata4json_HttpsCustomParam("http_private_key", tMainVal, jsonDoc, &_netIEEE8021Xpm.private_key);
					Getdata4json_charstring("private_key_password", tMainVal, _netIEEE8021Xpm.private_key_password, sizeof(_netIEEE8021Xpm.private_key_password));
					Getdata4json_int("ieee8021x_switch", tMainVal, _netIEEE8021Xpm.ieee8021x_switch);
					Getdata4json_int("auth_methods", tMainVal, _netIEEE8021Xpm.auth_methods);
					Getdata4json_int("eapol_version", tMainVal, _netIEEE8021Xpm.eapol_version);
					break;
				}
			}
			
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}	
		}
		
		return true;
	}
	
	bool NEW_IEEE8021XParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		int itmpChn = 0;
		tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
		Add2stringMember("user_name", tobjVal, jsonDoc,  _netIEEE8021Xpm.user_name);
		Add2stringMember("password", tobjVal, jsonDoc,  _netIEEE8021Xpm.password);
		Add2HttpsCustomParamMember("http_ca_cert", tobjVal, jsonDoc, &_netIEEE8021Xpm.ca_cert);
		Add2HttpsCustomParamMember("http_client_cert", tobjVal, jsonDoc, &_netIEEE8021Xpm.client_cert);
		Add2HttpsCustomParamMember("http_private_key", tobjVal, jsonDoc, &_netIEEE8021Xpm.private_key);
		Add2stringMember("private_key_password", tobjVal, jsonDoc,  _netIEEE8021Xpm.private_key_password);
		tobjVal.AddMember("ieee8021x_switch", _netIEEE8021Xpm.ieee8021x_switch, jsonDoc.GetAllocator());
		tobjVal.AddMember("auth_methods", _netIEEE8021Xpm.auth_methods, jsonDoc.GetAllocator());
		tobjVal.AddMember("eapol_version", _netIEEE8021Xpm.eapol_version, jsonDoc.GetAllocator());		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	
	bool NEW_IEEE8021XParam_Data::ValidateParam()
	{
		return true;
	}
	
	bool NEW_IEEE8021XParam_Data::SetDefaultParam()
	{
		rs_memset_s(&_netIEEE8021Xpm, sizeof(_netIEEE8021Xpm), 0, sizeof(_netIEEE8021Xpm));
		rs_strcpy_s(_netIEEE8021Xpm.user_name, sizeof(_netIEEE8021Xpm.user_name), "");
		rs_strcpy_s(_netIEEE8021Xpm.password, sizeof(_netIEEE8021Xpm.password), "");
		_netIEEE8021Xpm.ca_cert.https_custom_size[0] = 1;
		_netIEEE8021Xpm.ca_cert.https_custom_size[1] = 1;
		rs_strcpy_s(_netIEEE8021Xpm.ca_cert.https_custom_integrality, sizeof(_netIEEE8021Xpm.ca_cert.https_custom_integrality), "https_custom_integrality");
		rs_strcpy_s(_netIEEE8021Xpm.ca_cert.https_custom_certificate, sizeof(_netIEEE8021Xpm.ca_cert.https_custom_certificate), "https_custom_certificate");
		_netIEEE8021Xpm.client_cert.https_custom_size[0] = 1;
		_netIEEE8021Xpm.client_cert.https_custom_size[1] = 1;
		rs_strcpy_s(_netIEEE8021Xpm.client_cert.https_custom_integrality, sizeof(_netIEEE8021Xpm.client_cert.https_custom_integrality), "https_custom_integrality");
		rs_strcpy_s(_netIEEE8021Xpm.client_cert.https_custom_certificate, sizeof(_netIEEE8021Xpm.client_cert.https_custom_certificate), "https_custom_certificate");
		_netIEEE8021Xpm.client_cert.https_custom_size[0] = 1;
		_netIEEE8021Xpm.client_cert.https_custom_size[1] = 1;
		rs_strcpy_s(_netIEEE8021Xpm.private_key.https_custom_integrality, sizeof(_netIEEE8021Xpm.private_key.https_custom_integrality), "https_custom_integrality");
		rs_strcpy_s(_netIEEE8021Xpm.private_key.https_custom_certificate, sizeof(_netIEEE8021Xpm.private_key.https_custom_certificate), "https_custom_certificate");
		rs_strcpy_s(_netIEEE8021Xpm.private_key_password, sizeof(_netIEEE8021Xpm.private_key_password), "private_key_password");
		_netIEEE8021Xpm.ieee8021x_switch = 0;
		_netIEEE8021Xpm.auth_methods = 0;
		_netIEEE8021Xpm.eapol_version = 2;
		return true;
	}
	
	void NEW_IEEE8021XParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_netIEEE8021Xpm), &_netIEEE8021Xpm, sizeof(_netIEEE8021Xpm));
	}
	void NEW_IEEE8021XParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_netIEEE8021Xpm, sizeof(_netIEEE8021Xpm), param, sizeof(_netIEEE8021Xpm));
	}
	void *NEW_IEEE8021XParam_Data::GetParamStructPtr()
	{
		return (void *)&_netIEEE8021Xpm;
	}
	bool NEW_IEEE8021XParam_Data::Add2HttpsCustomParamMember(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			HttpsCustomCertificateParam_t* pHttpsCustom)
	{		
		hl::json::Value tobjeml(hl::json::kObjectType);
		
		AddArrMember("https_custom_size", jsonDoc, tobjeml, pHttpsCustom->https_custom_size, \
			sizeof(pHttpsCustom->https_custom_size)/sizeof(pHttpsCustom->https_custom_size[0]));
		Add2stringMember("https_custom_integrality", tobjeml, jsonDoc, pHttpsCustom->https_custom_integrality);
		Add2stringMember("https_custom_certificate", tobjeml, jsonDoc, pHttpsCustom->https_custom_certificate);
		
		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		jVal.AddMember(tNameVal, tobjeml, jsonDoc.GetAllocator());	
		
		return true;
	}
	bool NEW_IEEE8021XParam_Data::Getdata4json_HttpsCustomParam(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc, 
			HttpsCustomCertificateParam_t* pHttpsCustom)
	{
		BOOST_AUTO(valIt, jVal.FindMember(fName));
		if(valIt != jVal.MemberEnd() && valIt->value.IsObject())
		{
			Getdata4json_arr("https_custom_size", jsonDoc, valIt->value, pHttpsCustom->https_custom_size, \
				sizeof(pHttpsCustom->https_custom_size)/sizeof(pHttpsCustom->https_custom_size[0]));
			Getdata4json_charstring("https_custom_integrality", valIt->value, pHttpsCustom->https_custom_integrality, sizeof(pHttpsCustom->https_custom_integrality));
			Getdata4json_charstring("https_custom_certificate", valIt->value, pHttpsCustom->https_custom_certificate, sizeof(pHttpsCustom->https_custom_certificate));	
		}
		
		return true;
	}
#endif
/*********************DeterrenceParam_Data end****************************/
			
/*********************RTMPParam_Data start****************************/
#ifdef _SUPPORT_RTMP_
	NEW_RTMPParam_Data::NEW_RTMPParam_Data():JsonparamBase(TYPE_NETWORK_RTMP)
	{
		rs_memset_s(&_netRtmp, sizeof(_netRtmp), 0, sizeof(_netRtmp));
	}
		
	bool NEW_RTMPParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
	{
		std::string tTypeName;
		tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);
	
		auto sysIt = jsonDoc.FindMember(tTypeName);
		if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
		{
			int itmpChn = -1;
			for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
			{
				hl::json::Value &tMainVal = sysIt->value[j];
				Getdata4json_int("ch", tMainVal, itmpChn);
				if(itmpChn == 0)
				{
					Getdata4json_int("rtmp_switch", tMainVal, _netRtmp.rtmp_switch);
					Getdata4json_charstring("server_address", tMainVal, _netRtmp.server_address, sizeof(_netRtmp.server_address));
					Getdata4json_int("stream_type", tMainVal, _netRtmp.stream_type);
					Getdata4json_int("rtmp_channel", tMainVal, _netRtmp.rtmp_channel);
					break;
				}
			}
		
			if(itmpChn == -1)
			{
				DEBUG("Has not member(%s)...", tTypeName.c_str());
				return false;
			}	
		}
		else
		{
			DEBUG("Has not member(%s)...", tTypeName.c_str());
			return false;
		}
		
		return true;
	}
	
	bool NEW_RTMPParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
	{
		jsonVal.SetArray();
		hl::json::Value tobjVal(hl::json::kObjectType);
		int itmpChn = 0;
		tobjVal.AddMember("ch", itmpChn, jsonDoc.GetAllocator());
		tobjVal.AddMember("rtmp_switch", _netRtmp.rtmp_switch, jsonDoc.GetAllocator());
		Add2stringMember("server_address", tobjVal, jsonDoc, _netRtmp.server_address);
		tobjVal.AddMember("stream_type", _netRtmp.stream_type, jsonDoc.GetAllocator());	
		tobjVal.AddMember("rtmp_channel", _netRtmp.rtmp_channel, jsonDoc.GetAllocator());	
		
		jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
		
		return true;
	}
	
	bool NEW_RTMPParam_Data::ValidateParam()
	{
		RS_S8 s8RetValue = 0;
			
		if(_netRtmp.rtmp_switch >= SWITCH_INVALID)
		{
			_netRtmp.rtmp_switch = SWITCH_OFF;
			s8RetValue += -1;
		}

		if(strlen(_netRtmp.server_address) >= sizeof(_netRtmp.server_address))
		{
			rs_memset_s(_netRtmp.server_address, sizeof(_netRtmp.server_address), 0, sizeof(_netRtmp.server_address));
			s8RetValue += -1;
		}

		if(_netRtmp.stream_type >= 3)
		{
			_netRtmp.stream_type = 0;
			s8RetValue += -1;
		}
		
		return s8RetValue < 0 ? false:true;
	}
	
	bool NEW_RTMPParam_Data::SetDefaultParam()
	{
		rs_memset_s(&_netRtmp, sizeof(_netRtmp), 0, sizeof(_netRtmp));
		SET_BIT(&_netRtmp.rtmp_channel, 0);
		return true;
	}
	
	void NEW_RTMPParam_Data::GetParamStructData(void *param)
	{
		rs_memcpy_s(param, sizeof(_netRtmp), &_netRtmp, sizeof(_netRtmp));
	}
	void NEW_RTMPParam_Data::SetParamStructData(void *param, unsigned char bit)
	{
		rs_memcpy_s(&_netRtmp, sizeof(_netRtmp), param, sizeof(_netRtmp));
	}
	void *NEW_RTMPParam_Data::GetParamStructPtr()
	{
		return (void *)&_netRtmp;
	}
#endif
/*********************RTMPParam_Data end****************************/


/*********************NEW_GB28181_Data start****************************/
#ifdef _SUPPORT_NETWORK_GB28181_
    NEW_GB28181_Data::NEW_GB28181_Data():JsonparamBase(TYPE_GB28181)     
    {
        rs_memset_s(&_netGB28181, sizeof(_netGB28181), 0, sizeof(_netGB28181));
    } 
    bool NEW_GB28181_Data::Parsedata2struct(hl::json::document& jsonDoc)
    {
        std::string tTypeName;
        tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);

        auto sysIt = jsonDoc.FindMember(tTypeName);
        if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
        {
            int itmpChn = -1;
            for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
            {
                hl::json::Value &tMainVal = sysIt->value[j];
                Getdata4json_int("ch", tMainVal, itmpChn);
                if(itmpChn == 0)
                {  
                    Getdata4json_int("server_port", tMainVal, _netGB28181.server_port);
                    Getdata4json_int("local_port", tMainVal, _netGB28181.local_port);
                    Getdata4json_charstring("server_ip", tMainVal, _netGB28181.server_ip, sizeof(_netGB28181.server_ip));
                    Getdata4json_charstring("server_id", tMainVal, _netGB28181.server_id, sizeof(_netGB28181.server_id));
                    Getdata4json_charstring("device_id", tMainVal, _netGB28181.device_id, sizeof(_netGB28181.device_id));
                    Getdata4json_arrstring("channel_nvr_id", jsonDoc, tMainVal, _netGB28181.channel_nvr_id, 
    								sizeof(_netGB28181.channel_nvr_id)/sizeof(_netGB28181.channel_nvr_id[0]));
                    Getdata4json_charstring("pwd", tMainVal, _netGB28181.pwd, sizeof(_netGB28181.pwd));
                    Getdata4json_arrstring("alarm_id", jsonDoc, tMainVal, _netGB28181.alarm_id, 
    								sizeof(_netGB28181.alarm_id)/sizeof(_netGB28181.alarm_id[0]));
                    Getdata4json_int("enableflag", tMainVal, _netGB28181.enableflag);
                    Getdata4json_int("stream_port", tMainVal, _netGB28181.stream_port);
                    Getdata4json_int("md5Enable", tMainVal, _netGB28181.md5Enable);
                    Getdata4json_int("maxtimeouts", tMainVal, _netGB28181.maxtimeouts);
                    Getdata4json_int("streamtype", tMainVal, _netGB28181.streamtype);
                    Getdata4json_int("heartbeatTime", tMainVal, _netGB28181.heartbeatTime);
                    Getdata4json_charstring("dev_name", tMainVal, _netGB28181.dev_name, sizeof(_netGB28181.dev_name));
                    Getdata4json_charstring("server_domain", tMainVal, _netGB28181.server_domain, sizeof(_netGB28181.server_domain));
                    Getdata4json_int("expires", tMainVal, _netGB28181.expires);
                    Getdata4json_int("support_broadcasttalk", tMainVal, _netGB28181.support_broadcasttalk);
                    break;
                }
           }
           
           if(itmpChn == -1)
           {
               DEBUG("Has not member(%s)...", tTypeName.c_str());
               return false;
           }
           return true;
        }
        else
        {
           DEBUG("Has not member(%s)...", tTypeName.c_str());
           return false;
        }
        return true;

    }  
    bool NEW_GB28181_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
    {
        jsonVal.SetArray();
        hl::json::Value tobjVal(hl::json::kObjectType);

        tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
        tobjVal.AddMember("server_port", _netGB28181.server_port, jsonDoc.GetAllocator());	
        tobjVal.AddMember("local_port", _netGB28181.local_port, jsonDoc.GetAllocator());  
        Add2stringMember("server_ip", tobjVal, jsonDoc, _netGB28181.server_ip);
        Add2stringMember("server_id", tobjVal, jsonDoc, _netGB28181.server_id);
        Add2stringMember("device_id", tobjVal, jsonDoc, _netGB28181.device_id);
        Add2arrStringMember("channel_nvr_id", tobjVal, jsonDoc, _netGB28181.channel_nvr_id, \
				sizeof(_netGB28181.channel_nvr_id)/sizeof(_netGB28181.channel_nvr_id[0]));
        Add2stringMember("pwd", tobjVal, jsonDoc, _netGB28181.pwd);
        Add2arrStringMember("alarm_id", tobjVal, jsonDoc, _netGB28181.alarm_id, \
				sizeof(_netGB28181.alarm_id)/sizeof(_netGB28181.alarm_id[0]));
        tobjVal.AddMember("enableflag", _netGB28181.enableflag, jsonDoc.GetAllocator());  
        tobjVal.AddMember("stream_port", _netGB28181.stream_port, jsonDoc.GetAllocator());  
        tobjVal.AddMember("md5Enable", _netGB28181.md5Enable, jsonDoc.GetAllocator());  
        tobjVal.AddMember("maxtimeouts", _netGB28181.maxtimeouts, jsonDoc.GetAllocator());  
        tobjVal.AddMember("streamtype", _netGB28181.streamtype, jsonDoc.GetAllocator());  
        tobjVal.AddMember("heartbeatTime", _netGB28181.heartbeatTime, jsonDoc.GetAllocator());          
        Add2stringMember("dev_name", tobjVal, jsonDoc, _netGB28181.dev_name);
        Add2stringMember("server_domain", tobjVal, jsonDoc, _netGB28181.server_domain);
        tobjVal.AddMember("expires", _netGB28181.expires, jsonDoc.GetAllocator());  
        tobjVal.AddMember("support_broadcasttalk", _netGB28181.support_broadcasttalk, jsonDoc.GetAllocator());  

        jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        return true;

    }
    bool NEW_GB28181_Data::SetDefaultParam()
    {
        rs_memset_s(&_netGB28181, sizeof(_netGB28181), 0, sizeof(_netGB28181));
        _netGB28181.server_port = 5061;
        _netGB28181.local_port = 5060;
        _netGB28181.enableflag = 0;
        _netGB28181.stream_port = 55550;
        _netGB28181.md5Enable = 1;
        _netGB28181.maxtimeouts = 3;
        _netGB28181.streamtype = 1;
        _netGB28181.heartbeatTime = 60;
        _netGB28181.expires = 3600;
        _netGB28181.support_broadcasttalk = 0;
        return true;
    }
    bool NEW_GB28181_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;

        if(_netGB28181.local_port < 5060 || _netGB28181.local_port > 5064)
        {
            _netGB28181.local_port = 5060;
            s8RetValue += -1;
        }
        if(_netGB28181.server_port < 0 || _netGB28181.server_port > 65535)
        {
            _netGB28181.server_port = 5060;
            s8RetValue += -1;
        }
        if(_netGB28181.stream_port < 55550 || _netGB28181.stream_port > 55554)
        {
            _netGB28181.stream_port = 55550;
            s8RetValue += -1;
        }
        if(_netGB28181.enableflag < 0 || _netGB28181.enableflag > 1)
        {
            _netGB28181.enableflag = 0;
            s8RetValue += -1;
        }
        if(_netGB28181.md5Enable < 0 || _netGB28181.md5Enable > 1)
        {
            _netGB28181.md5Enable = 1;
            s8RetValue += -1;
        }
        if(_netGB28181.support_broadcasttalk < 0 || _netGB28181.support_broadcasttalk > 1)
        {
            _netGB28181.support_broadcasttalk = 0;
            s8RetValue += -1;
        }

        if(_netGB28181.maxtimeouts < 3 || _netGB28181.maxtimeouts > 255)
        {
            _netGB28181.maxtimeouts = 3;
            s8RetValue += -1;
        }

        if(_netGB28181.heartbeatTime < 5 || _netGB28181.heartbeatTime > 255)
        {
            _netGB28181.heartbeatTime = 5;
            s8RetValue += -1;
        }

        if(_netGB28181.expires < 30 || _netGB28181.expires > 100000)
        {
            _netGB28181.expires = 30;
            s8RetValue += -1;
        }

        if(_netGB28181.streamtype < 0 || _netGB28181.streamtype > 1)
        {
            _netGB28181.streamtype = 1;
            s8RetValue += -1;
        }

       return s8RetValue < 0 ? false:true;
    }    
    void NEW_GB28181_Data::GetParamStructData(void *param)
    {
		rs_memcpy_s(param, sizeof(_netGB28181), &_netGB28181, sizeof(_netGB28181));
    }
    void NEW_GB28181_Data::SetParamStructData(void *param, unsigned char bit)
    {
		rs_memcpy_s(&_netGB28181, sizeof(_netGB28181), param, sizeof(_netGB28181));
    }
    void* NEW_GB28181_Data::GetParamStructPtr()
    {
        return (void*)&_netGB28181;
    }
#endif
/*********************NEW_GB28181_Data end****************************/

/*********************RS485Param_Data start****************************/
    RS485Param_Data::RS485Param_Data():JsonparamBase(TYPE_NETWORK_RS485)     
    {
        rs_memset_s(&_netRS485Pm, sizeof(_netRS485Pm), 0, sizeof(_netRS485Pm));
    } 
    bool RS485Param_Data::Parsedata2struct(hl::json::document& jsonDoc)
    {
        std::string tTypeName;
        tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);

        auto sysIt = jsonDoc.FindMember(tTypeName);
        if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
        {
            int itmpChn = -1;
            for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
            {
                hl::json::Value &tMainVal = sysIt->value[j];
                Getdata4json_int("ch", tMainVal, itmpChn);
                if(itmpChn == 0)
                {
                    Getdata4json_int("Enable", tMainVal, _netRS485Pm.Enable);
                    Getdata4json_int("Protocol", tMainVal, _netRS485Pm.Protocol);
                    Getdata4json_int("Baudrate", tMainVal, _netRS485Pm.Baudrate);
                    Getdata4json_int("DataBit", tMainVal, _netRS485Pm.DataBit);
                    Getdata4json_int("StopBit", tMainVal, _netRS485Pm.StopBit);
                    Getdata4json_int("Parity", tMainVal, _netRS485Pm.Parity);
                    Getdata4json_int("Address", tMainVal, _netRS485Pm.Address);
                    
                    break;
                }
           }
           
           if(itmpChn == -1)
           {
               DEBUG("Has not member(%s)...", tTypeName.c_str());
               return false;
           }
           return true;
        }
        else
        {
           DEBUG("Has not member(%s)...", tTypeName.c_str());
           return false;
        }
        return true;

    }  
    bool RS485Param_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
    {
        jsonVal.SetArray();
        hl::json::Value tobjVal(hl::json::kObjectType);

        tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
        tobjVal.AddMember("Enable", _netRS485Pm.Enable, jsonDoc.GetAllocator());
        tobjVal.AddMember("Protocol", _netRS485Pm.Protocol, jsonDoc.GetAllocator());
        tobjVal.AddMember("Baudrate", _netRS485Pm.Baudrate, jsonDoc.GetAllocator());
        tobjVal.AddMember("DataBit", _netRS485Pm.DataBit, jsonDoc.GetAllocator());
        tobjVal.AddMember("StopBit", _netRS485Pm.StopBit, jsonDoc.GetAllocator());
        tobjVal.AddMember("Parity", _netRS485Pm.Parity, jsonDoc.GetAllocator());
        tobjVal.AddMember("Address", _netRS485Pm.Address, jsonDoc.GetAllocator());

        jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        return true;

    }
    bool RS485Param_Data::SetDefaultParam()
    {
        rs_memset_s(&_netRS485Pm, sizeof(_netRS485Pm), 0, sizeof(_netRS485Pm));
        _netRS485Pm.Enable = 0;
        _netRS485Pm.Protocol = 0;
        _netRS485Pm.Baudrate = 9600;
        _netRS485Pm.DataBit = 8;
        _netRS485Pm.StopBit = 1;
        _netRS485Pm.Parity = 0;
        _netRS485Pm.Address = 1;
        
        return true;
    }
    bool RS485Param_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;

		if(_netRS485Pm.Enable >= SWITCH_INVALID)
		{
			_netRS485Pm.Enable = SWITCH_OFF;
			s8RetValue += -1;
		}
        if(_netRS485Pm.Protocol > 1)
		{
			_netRS485Pm.Protocol = 0;
			s8RetValue += -1;
		}
        if(_netRS485Pm.Baudrate < 0 || _netRS485Pm.Baudrate > 0xffffffff)
        {
            _netRS485Pm.Baudrate = 9600;
            s8RetValue += -1;
        }
        if(_netRS485Pm.DataBit < 0 || _netRS485Pm.DataBit > 8)
        {
            _netRS485Pm.DataBit = 8;
            s8RetValue += -1;
        }
        if(_netRS485Pm.StopBit < 0 || _netRS485Pm.StopBit > 1)
        {
            _netRS485Pm.StopBit = 1;
            s8RetValue += -1;
        }
        if(_netRS485Pm.Parity < 0 || _netRS485Pm.Parity > 1)
        {
            _netRS485Pm.Parity = 0;
            s8RetValue += -1;
        }
        if(_netRS485Pm.Address < 0 || _netRS485Pm.Address > 1)
        {
            _netRS485Pm.Address = 1;
            s8RetValue += -1;
        }

       return ((s8RetValue < 0) ? false : true);
    }    
    void RS485Param_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_netRS485Pm), &_netRS485Pm, sizeof(_netRS485Pm));
    }
    void RS485Param_Data::SetParamStructData(void *param, unsigned char bit)
    {
        rs_memcpy_s(&_netRS485Pm, sizeof(_netRS485Pm), param, sizeof(_netRS485Pm));
    }
    void* RS485Param_Data::GetParamStructPtr()
    {
        return (void*)&_netRS485Pm;
    }
/*********************RS485Param_Data end****************************/

/*********************WiegandParam_Data start****************************/
    WiegandParam_Data::WiegandParam_Data():JsonparamBase(TYPE_NETWORK_WIEGAND)     
    {
        rs_memset_s(&_netWiegandPm, sizeof(_netWiegandPm), 0, sizeof(_netWiegandPm));
    } 
    bool WiegandParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
    {
        std::string tTypeName;
        tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);

        auto sysIt = jsonDoc.FindMember(tTypeName);
        if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
        {
            int itmpChn = -1;
            for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
            {
                hl::json::Value &tMainVal = sysIt->value[j];
                Getdata4json_int("ch", tMainVal, itmpChn);
                if(itmpChn == 0)
                {
                    Getdata4json_int("Enable", tMainVal, _netWiegandPm.Enable);
                    Getdata4json_int("Direction", tMainVal, _netWiegandPm.Direction);
                    
                    break;
                }
           }
           
           if(itmpChn == -1)
           {
               DEBUG("Has not member(%s)...", tTypeName.c_str());
               return false;
           }
           return true;
        }
        else
        {
           DEBUG("Has not member(%s)...", tTypeName.c_str());
           return false;
        }
        return true;

    }  
    bool WiegandParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
    {
        jsonVal.SetArray();
        hl::json::Value tobjVal(hl::json::kObjectType);

        tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
        tobjVal.AddMember("Enable", _netWiegandPm.Enable, jsonDoc.GetAllocator());
        tobjVal.AddMember("Direction", _netWiegandPm.Direction, jsonDoc.GetAllocator());

        jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        return true;

    }
    bool WiegandParam_Data::SetDefaultParam()
    {
        rs_memset_s(&_netWiegandPm, sizeof(_netWiegandPm), 0, sizeof(_netWiegandPm));
        _netWiegandPm.Enable = 0;
        _netWiegandPm.Direction = 0;
        
        return true;
    }
    bool WiegandParam_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;

		if(_netWiegandPm.Enable >= SWITCH_INVALID)
		{
			_netWiegandPm.Enable = SWITCH_OFF;
			s8RetValue += -1;
		}
        if(_netWiegandPm.Direction > 0)
		{
			_netWiegandPm.Direction = 0;
			s8RetValue += -1;
		}

       return ((s8RetValue < 0) ? false : true);
    }    
    void WiegandParam_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_netWiegandPm), &_netWiegandPm, sizeof(_netWiegandPm));
    }
    void WiegandParam_Data::SetParamStructData(void *param, unsigned char bit)
    {
        rs_memcpy_s(&_netWiegandPm, sizeof(_netWiegandPm), param, sizeof(_netWiegandPm));
    }
    void* WiegandParam_Data::GetParamStructPtr()
    {
        return (void*)&_netWiegandPm;
    }
/*********************WiegandParam_Data end****************************/

/*********************SIPParam_Data start****************************/
    SIPParam_Data::SIPParam_Data():JsonparamBase(TYPE_NETWORK_WIEGAND)     
    {
        rs_memset_s(&_netSIPPm, sizeof(_netSIPPm), 0, sizeof(_netSIPPm));
    } 
    bool SIPParam_Data::Parsedata2struct(hl::json::document& jsonDoc)
    {
        std::string tTypeName;
        tTypeName = IpcJParmManage::Instance().GetParmStructName(_jsparamType);

        auto sysIt = jsonDoc.FindMember(tTypeName);
        if(sysIt != jsonDoc.MemberEnd() && sysIt->value.IsArray())
        {
            int itmpChn = -1;
            for (unsigned int j = 0; j < sysIt->value.Size(); ++j)
            {
                hl::json::Value &tMainVal = sysIt->value[j];
                Getdata4json_int("ch", tMainVal, itmpChn);
                if(itmpChn == 0)
                {
                    Getdata4json_int("Enable", tMainVal, _netSIPPm.Enable);
                    Getdata4json_int("SIPCallSwitch", tMainVal, _netSIPPm.SIPCallSwitch);
                    Getdata4json_int("VOIPStreamType", tMainVal, _netSIPPm.VOIPStreamType);
                    Getdata4json_int("SIPPort", tMainVal, _netSIPPm.SIPPort);
                    Getdata4json_int("SIPTLSPort", tMainVal, _netSIPPm.SIPTLSPort);
                    Getdata4json_int("RTPPort", tMainVal, _netSIPPm.RTPPort);
                    Getdata4json_int("ICESwitch", tMainVal, _netSIPPm.ICESwitch);
                    Getdata4json_int("TURNSwitch", tMainVal, _netSIPPm.TURNSwitch);
                    Getdata4json_charstring("TURNServerAddress", tMainVal, _netSIPPm.TURNServerAddress, sizeof(_netSIPPm.TURNServerAddress));
                    Getdata4json_charstring("UserName", tMainVal, _netSIPPm.UserName, sizeof(_netSIPPm.UserName));
                    Getdata4json_charstring("password", tMainVal, _netSIPPm.password, sizeof(_netSIPPm.password));
                    Getdata4json_int("STUNSwitch", tMainVal, _netSIPPm.STUNSwitch);
                    Getdata4json_charstring("STUNServerAddress", tMainVal, _netSIPPm.STUNServerAddress, sizeof(_netSIPPm.STUNServerAddress));
                    for(int i = 0; i < (sizeof(_netSIPPm.SipAccountArr) / sizeof(_netSIPPm.SipAccountArr[0])); i++)
					    GetvalueData4json_SIPAccountParam("SipAccountArr", tMainVal, jsonDoc, &_netSIPPm.SipAccountArr[i]);
                    for(int i = 0; i < (sizeof(_netSIPPm.SipRecipientArr) / sizeof(_netSIPPm.SipRecipientArr[0])); i++)
                        GetvalueData4json_SIPRecipientParam("SipRecipientArr", tMainVal, jsonDoc, &_netSIPPm.SipRecipientArr[i]);
                    
                    break;
                }
           }
           
           if(itmpChn == -1)
           {
               DEBUG("Has not member(%s)...", tTypeName.c_str());
               return false;
           }
           return true;
        }
        else
        {
           DEBUG("Has not member(%s)...", tTypeName.c_str());
           return false;
        }
        return true;

    }  
    bool SIPParam_Data::ToJsonObject(hl::json::document& jsonDoc, hl::json::Value& jsonVal)
    {
        jsonVal.SetArray();
        hl::json::Value tobjVal(hl::json::kObjectType);

        tobjVal.AddMember("ch", 0, jsonDoc.GetAllocator());
        tobjVal.AddMember("Enable", _netSIPPm.Enable, jsonDoc.GetAllocator());
        tobjVal.AddMember("SIPCallSwitch", _netSIPPm.SIPCallSwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("VOIPStreamType", _netSIPPm.VOIPStreamType, jsonDoc.GetAllocator());
        tobjVal.AddMember("SIPPort", _netSIPPm.SIPPort, jsonDoc.GetAllocator());
        tobjVal.AddMember("SIPTLSPort", _netSIPPm.SIPTLSPort, jsonDoc.GetAllocator());
        tobjVal.AddMember("RTPPort", _netSIPPm.RTPPort, jsonDoc.GetAllocator());
        tobjVal.AddMember("ICESwitch", _netSIPPm.ICESwitch, jsonDoc.GetAllocator());
        tobjVal.AddMember("TURNSwitch", _netSIPPm.TURNSwitch, jsonDoc.GetAllocator());
        Add2stringMember("TURNServerAddress", tobjVal, jsonDoc, _netSIPPm.TURNServerAddress);
        Add2stringMember("UserName", tobjVal, jsonDoc, _netSIPPm.UserName);
        Add2stringMember("password", tobjVal, jsonDoc, _netSIPPm.password);
        tobjVal.AddMember("STUNSwitch", _netSIPPm.STUNSwitch, jsonDoc.GetAllocator());
        Add2stringMember("STUNServerAddress", tobjVal, jsonDoc, _netSIPPm.STUNServerAddress);
        for(int i = 0; i < (sizeof(_netSIPPm.SipAccountArr) / sizeof(_netSIPPm.SipAccountArr[0])); i++)
		    AddvalueData2json_SIPAccountParam("SipAccountArr", tobjVal, jsonDoc, &_netSIPPm.SipAccountArr[i]);
        for(int i = 0; i < (sizeof(_netSIPPm.SipRecipientArr) / sizeof(_netSIPPm.SipRecipientArr[0])); i++)
		    AddvalueData2json_SIPRecipientParam("SipRecipientArr", tobjVal, jsonDoc, &_netSIPPm.SipRecipientArr[i]);

        jsonVal.PushBack(tobjVal, jsonDoc.GetAllocator());
        return true;

    }
    bool SIPParam_Data::SetDefaultParam()
    {
        rs_memset_s(&_netSIPPm, sizeof(_netSIPPm), 0, sizeof(_netSIPPm));
        _netSIPPm.Enable = SWITCH_OFF;
        _netSIPPm.SIPCallSwitch = SWITCH_OFF;
        _netSIPPm.VOIPStreamType = 0;
        _netSIPPm.SIPPort = 5060;
        _netSIPPm.SIPTLSPort = 5061;
        _netSIPPm.RTPPort = 4000;
        _netSIPPm.ICESwitch = SWITCH_OFF;
        _netSIPPm.TURNSwitch = SWITCH_OFF;
        _netSIPPm.STUNSwitch = SWITCH_OFF;

        _netSIPPm.SipAccountArr[0].ActiveSwitch = SWITCH_ON;
        rs_strncpy_s(_netSIPPm.SipAccountArr[0].Name, sizeof(_netSIPPm.SipAccountArr[0].Name), "Peer-to Peer", sizeof(_netSIPPm.SipAccountArr[0].Name));
        rs_strncpy_s(_netSIPPm.SipAccountArr[0].UserID, sizeof(_netSIPPm.SipAccountArr[0].UserID), "Peer-to Peer", sizeof(_netSIPPm.SipAccountArr[0].UserID));
        rs_strncpy_s(_netSIPPm.SipAccountArr[0].SIPAddress, sizeof(_netSIPPm.SipAccountArr[0].SIPAddress), "", sizeof(_netSIPPm.SipAccountArr[0].SIPAddress));
        
        return true;
    }
    bool SIPParam_Data::ValidateParam()
    {
        RS_S8 s8RetValue = 0;

        if(_netSIPPm.Enable >= SWITCH_INVALID)
        {
            _netSIPPm.Enable = SWITCH_OFF;
            s8RetValue += -1;
        }
        if(_netSIPPm.SIPCallSwitch >= SWITCH_INVALID)
        {
            _netSIPPm.SIPCallSwitch = SWITCH_OFF;
            s8RetValue += -1;
        }
        if(_netSIPPm.VOIPStreamType > 2)
        {
            _netSIPPm.VOIPStreamType = 0;
            s8RetValue += -1;
        }
        if(_netSIPPm.SIPPort > 0xffffffff || _netSIPPm.SIPPort <= 0)
		{
			_netSIPPm.SIPPort = 9000;
			s8RetValue += -1;
		}
        if(_netSIPPm.SIPTLSPort > 0xffffffff || _netSIPPm.SIPTLSPort <= 0)
		{
			_netSIPPm.SIPTLSPort = 9000;
			s8RetValue += -1;
		}
        if(_netSIPPm.RTPPort > 0xffffffff || _netSIPPm.RTPPort <= 0)
		{
			_netSIPPm.RTPPort = 9000;
			s8RetValue += -1;
		}
        if(_netSIPPm.ICESwitch >= SWITCH_INVALID)
        {
            _netSIPPm.ICESwitch = SWITCH_OFF;
            s8RetValue += -1;
        }
        if(_netSIPPm.TURNSwitch >= SWITCH_INVALID)
        {
            _netSIPPm.TURNSwitch = SWITCH_OFF;
            s8RetValue += -1;
        }
        if (strlen(_netSIPPm.TURNServerAddress) >= sizeof(_netSIPPm.TURNServerAddress))
        {
            rs_memset_s(_netSIPPm.TURNServerAddress, sizeof(_netSIPPm.TURNServerAddress), 0, sizeof(_netSIPPm.TURNServerAddress));
            s8RetValue += -1;
        }
        if (strlen(_netSIPPm.UserName) >= sizeof(_netSIPPm.UserName))
        {
            rs_memset_s(_netSIPPm.UserName, sizeof(_netSIPPm.UserName), 0, sizeof(_netSIPPm.UserName));
            s8RetValue += -1;
        }
        if (strlen(_netSIPPm.password) >= sizeof(_netSIPPm.password))
        {
           rs_memset_s(_netSIPPm.password, sizeof(_netSIPPm.password), 0, sizeof(_netSIPPm.password));
           s8RetValue += -1;
        }
        if(_netSIPPm.STUNSwitch >= SWITCH_INVALID)
        {
            _netSIPPm.STUNSwitch = SWITCH_OFF;
            s8RetValue += -1;
        }
        if (strlen(_netSIPPm.STUNServerAddress) >= sizeof(_netSIPPm.STUNServerAddress))
        {
           rs_memset_s(_netSIPPm.STUNServerAddress, sizeof(_netSIPPm.STUNServerAddress), 0, sizeof(_netSIPPm.STUNServerAddress));
           s8RetValue += -1;
        }

        for(int i = 0; i < (sizeof(_netSIPPm.SipAccountArr) / sizeof(_netSIPPm.SipAccountArr[0])); i++)
        {
            if(_netSIPPm.SipAccountArr[i].ActiveSwitch >= SWITCH_INVALID)
            {
                _netSIPPm.SipAccountArr[i].ActiveSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (strlen(_netSIPPm.SipAccountArr[i].Name) >= sizeof(_netSIPPm.SipAccountArr[i].Name))
            {
               rs_memset_s(_netSIPPm.SipAccountArr[i].Name, sizeof(_netSIPPm.SipAccountArr[i].Name), 0, sizeof(_netSIPPm.SipAccountArr[i].Name));
               s8RetValue += -1;
            }
            if (strlen(_netSIPPm.SipAccountArr[i].UserID) >= sizeof(_netSIPPm.SipAccountArr[i].UserID))
            {
               rs_memset_s(_netSIPPm.SipAccountArr[i].UserID, sizeof(_netSIPPm.SipAccountArr[i].UserID), 0, sizeof(_netSIPPm.SipAccountArr[i].UserID));
               s8RetValue += -1;
            }
            if (strlen(_netSIPPm.SipAccountArr[i].SIPAddress) >= sizeof(_netSIPPm.SipAccountArr[i].SIPAddress))
            {
               rs_memset_s(_netSIPPm.SipAccountArr[i].SIPAddress, sizeof(_netSIPPm.SipAccountArr[i].SIPAddress), 0, sizeof(_netSIPPm.SipAccountArr[i].SIPAddress));
               s8RetValue += -1;
            }
            if(_netSIPPm.SipAccountArr[i].TransportMode > 2)
            {
                _netSIPPm.SipAccountArr[i].TransportMode = 0;
                s8RetValue += -1;
            }
            if(_netSIPPm.SipAccountArr[i].status > 1)
            {
                _netSIPPm.SipAccountArr[i].status = 0;
                s8RetValue += -1;
            }
            if (strlen(_netSIPPm.SipAccountArr[i].Domain) >= sizeof(_netSIPPm.SipAccountArr[i].Domain))
            {
               rs_memset_s(_netSIPPm.SipAccountArr[i].Domain, sizeof(_netSIPPm.SipAccountArr[i].Domain), 0, sizeof(_netSIPPm.SipAccountArr[i].Domain));
               s8RetValue += -1;
            }
            if (strlen(_netSIPPm.SipAccountArr[i].Password) >= sizeof(_netSIPPm.SipAccountArr[i].Password))
            {
               rs_memset_s(_netSIPPm.SipAccountArr[i].Password, sizeof(_netSIPPm.SipAccountArr[i].Password), 0, sizeof(_netSIPPm.SipAccountArr[i].Password));
               s8RetValue += -1;
            }
            if (strlen(_netSIPPm.SipAccountArr[i].AuthenticationID) >= sizeof(_netSIPPm.SipAccountArr[i].AuthenticationID))
            {
               rs_memset_s(_netSIPPm.SipAccountArr[i].AuthenticationID, sizeof(_netSIPPm.SipAccountArr[i].AuthenticationID), 0, sizeof(_netSIPPm.SipAccountArr[i].AuthenticationID));
               s8RetValue += -1;
            }
            if (strlen(_netSIPPm.SipAccountArr[i].CallerID) >= sizeof(_netSIPPm.SipAccountArr[i].CallerID))
            {
               rs_memset_s(_netSIPPm.SipAccountArr[i].CallerID, sizeof(_netSIPPm.SipAccountArr[i].CallerID), 0, sizeof(_netSIPPm.SipAccountArr[i].CallerID));
               s8RetValue += -1;
            }
        }

        for(int i = 0; i < (sizeof(_netSIPPm.SipRecipientArr) / sizeof(_netSIPPm.SipRecipientArr[0])); i++)
        {
            if(_netSIPPm.SipRecipientArr[i].SelectSwitch >= SWITCH_INVALID)
            {
                _netSIPPm.SipRecipientArr[i].SelectSwitch = SWITCH_OFF;
                s8RetValue += -1;
            }
            if (strlen(_netSIPPm.SipRecipientArr[i].Name) >= sizeof(_netSIPPm.SipRecipientArr[i].Name))
            {
               rs_memset_s(_netSIPPm.SipRecipientArr[i].Name, sizeof(_netSIPPm.SipRecipientArr[i].Name), 0, sizeof(_netSIPPm.SipRecipientArr[i].Name));
               s8RetValue += -1;
            }
            if (strlen(_netSIPPm.SipRecipientArr[i].SIPAddress) >= sizeof(_netSIPPm.SipRecipientArr[i].SIPAddress))
            {
               rs_memset_s(_netSIPPm.SipRecipientArr[i].SIPAddress, sizeof(_netSIPPm.SipRecipientArr[i].SIPAddress), 0, sizeof(_netSIPPm.SipRecipientArr[i].SIPAddress));
               s8RetValue += -1;
            }
        }

       return ((s8RetValue < 0) ? false : true);
    }    
    void SIPParam_Data::GetParamStructData(void *param)
    {
        rs_memcpy_s(param, sizeof(_netSIPPm), &_netSIPPm, sizeof(_netSIPPm));
    }
    void SIPParam_Data::SetParamStructData(void *param, unsigned char bit)
    {
        rs_memcpy_s(&_netSIPPm, sizeof(_netSIPPm), param, sizeof(_netSIPPm));
    }
    void* SIPParam_Data::GetParamStructPtr()
    {
        return (void*)&_netSIPPm;
    }

    bool SIPParam_Data::GetvalueData4json_SIPAccountParam(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			SIPAccountParam_t* setdata)
	{
		BOOST_AUTO(valIt, jVal.FindMember(fName));
		if(valIt != jVal.MemberEnd() && valIt->value.IsObject())
		{
			Getdata4json_int("ActiveSwitch", valIt->value, setdata->ActiveSwitch);
			Getdata4json_charstring("Name", valIt->value, setdata->Name, sizeof(setdata->Name));
			Getdata4json_charstring("UserID", valIt->value, setdata->UserID, sizeof(setdata->UserID));
			Getdata4json_charstring("SIPAddress", valIt->value, setdata->SIPAddress, sizeof(setdata->SIPAddress));	
			Getdata4json_int("TransportMode", valIt->value, setdata->TransportMode);
			Getdata4json_int("status", valIt->value, setdata->status);
			Getdata4json_charstring("Domain", valIt->value, setdata->Domain, sizeof(setdata->Domain));
            Getdata4json_charstring("Password", valIt->value, setdata->Password, sizeof(setdata->Password));
            Getdata4json_charstring("AuthenticationID", valIt->value, setdata->AuthenticationID, sizeof(setdata->AuthenticationID));
            Getdata4json_charstring("CallerID", valIt->value, setdata->CallerID, sizeof(setdata->CallerID));
		}
		
		return true;
	}

    bool SIPParam_Data::AddvalueData2json_SIPAccountParam(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			SIPAccountParam_t* setdata)
	{        
		hl::json::Value tobjeml(hl::json::kObjectType);
		tobjeml.AddMember("ActiveSwitch", setdata->ActiveSwitch, jsonDoc.GetAllocator());
		Add2stringMember("Name", tobjeml, jsonDoc, setdata->Name);
		Add2stringMember("UserID", tobjeml, jsonDoc, setdata->UserID);
		Add2stringMember("SIPAddress", tobjeml, jsonDoc, setdata->SIPAddress);
		tobjeml.AddMember("TransportMode", setdata->TransportMode, jsonDoc.GetAllocator());
		tobjeml.AddMember("status", setdata->status, jsonDoc.GetAllocator());
		Add2stringMember("Domain", tobjeml, jsonDoc, setdata->Domain);
		Add2stringMember("Password", tobjeml, jsonDoc, setdata->Password);
		Add2stringMember("AuthenticationID", tobjeml, jsonDoc, setdata->AuthenticationID);
		Add2stringMember("CallerID", tobjeml, jsonDoc, setdata->CallerID);

		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		jVal.AddMember(tNameVal, tobjeml, jsonDoc.GetAllocator());	
		
		return true;
	}

    bool SIPParam_Data::GetvalueData4json_SIPRecipientParam(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			SIPRecipientParam_t* setdata)
	{
		BOOST_AUTO(valIt, jVal.FindMember(fName));
		if(valIt != jVal.MemberEnd() && valIt->value.IsObject())
		{
			Getdata4json_int("SelectSwitch", valIt->value, setdata->SelectSwitch);
			Getdata4json_charstring("Name", valIt->value, setdata->Name, sizeof(setdata->Name));
			Getdata4json_charstring("SIPAddress", valIt->value, setdata->SIPAddress, sizeof(setdata->SIPAddress));	
		}
		
		return true;
	}

    bool SIPParam_Data::AddvalueData2json_SIPRecipientParam(const std::string& fName, hl::json::Value& jVal, hl::json::document& jsonDoc,
			SIPRecipientParam_t* setdata)
	{        
		hl::json::Value tobjeml(hl::json::kObjectType);
		tobjeml.AddMember("SelectSwitch", setdata->SelectSwitch, jsonDoc.GetAllocator());
		Add2stringMember("Name", tobjeml, jsonDoc, setdata->Name);
		Add2stringMember("SIPAddress", tobjeml, jsonDoc, setdata->SIPAddress);

		hl::json::Value tNameVal(fName.c_str(), jsonDoc.GetAllocator());
		jVal.AddMember(tNameVal, tobjeml, jsonDoc.GetAllocator());	
		
		return true;
	}
/*********************SIPParam_Data end****************************/

}

