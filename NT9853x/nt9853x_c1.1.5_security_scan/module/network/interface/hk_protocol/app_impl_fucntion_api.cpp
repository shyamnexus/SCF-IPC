#ifdef _MSC_VER
#  include "stdafx.h"
#endif
#include <stdio.h>
#include <string.h>
#include "app_impl_fucntion_api.h"
#include "mainthread.h"
#include "netinterface.h"
#include "netparamadapter.h"
#include "systimemanage.h"
#include <iostream>

#if 0
static unsigned char s_MAC[] = {0x74,0x27,0xEA,0x13,0xC3,0xB6};
static unsigned char s_IPv4Address[] = {172,18,12,130};
static unsigned char s_IPv4SubnetMask[] = {255,255,0,0};
static unsigned char s_IPv4Gateway[] = {172,18,0,1};
static unsigned short s_CommandPort = 18004;
static unsigned short s_HttpPort = 80;
#endif

#define GET RS_TRUE
#define SET RS_FALSE
#ifdef _MSC_VER
#  pragma warning(disable: 4996)
#endif

#ifdef _MSC_VER
#  define in_addr_ in_addr
#else
typedef struct in_addr_ {
        union {
                struct { UCHAR s_b1,s_b2,s_b3,s_b4; } S_un_b;
                struct { USHORT s_w1,s_w2; } S_un_w;
                ULONG S_addr;
        } S_un;
#define s_addr  S_un.S_addr /* can be used for most tcp & ip code */
#define s_host  S_un.S_un_b.s_b2    // host on imp
#define s_net   S_un.S_un_b.s_b1    // network
#define s_imp   S_un.S_un_w.s_w2    // imp
#define s_impno S_un.S_un_b.s_b4    // imp #
#define s_lh    S_un.S_un_b.s_b3    // logical host
} IN_ADDR_, *PIN_ADDR_, *LPIN_ADDR_;
#endif

int gPtzCommand = 0;

#if 0
static unsigned int MAKE_NETSDK_VERSION(int _major, int _minor, int year, int month, int day)
{
    return ((_major&0xff)<<24)|((_minor&0xff)<<16)|(((year-2000)&0x3f)<<10)|((month&0xf)<<6)|(day&0x3f);
}
#endif

static unsigned int MAKE_HS_VERSION(int _major, int _minor)
{
    return ((_major&0xffff)<<16)|(_minor&&0xffff);
}

static unsigned int MAKE_HS_BUILD_VERSION(int year, int month, int day)
{
    return (((year-2000)&0xffff)<<16)|((month&0xff)<<8)|(day&0xff);
}

#ifndef _WIN32
unsigned long GetTickCount() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC,&ts);
    return (ts.tv_sec * 1000 + ts.tv_nsec/(1000*1000) );
}
#endif

int app_query_device_info_api(LPQUERY_DEVICE_INFO info)
{
	DEBUG("OK");
	MainThread* pMainThread = MainThread::Instance();
	RSNet_SystemBaseInfo_t BaseInfo;
	RSNet_NetworkBaseSet_t rsNetBaseSet;
	RS_S32 ChannelNo = 0;
	RS_S8 dataTimeStr[64];
	//const IpcSysJsonPara::KeyParam_t* pKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
	const IpcSysJsonPara::KeyParam_t* pKeyParam = NULL;
	GetStructPtrM(pKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_BASEINFO_RS, &BaseInfo, GET, sizeof(BaseInfo), ChannelNo);
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_NETBASIC_RS, &rsNetBaseSet, GET, sizeof(rsNetBaseSet), ChannelNo);

	rs_memset_s(info, sizeof(*info), 0, sizeof(*info));
	info->size = sizeof(*info);
	
	info->DeviceType = 140598;
	rs_memcpy_s(info->DeviceDescription, sizeof(info->DeviceDescription), BaseInfo.DeviceName, sizeof(info->DeviceDescription));
	rs_memcpy_s(info->DeviceSN, sizeof(info->DeviceSN), BaseInfo.DeviceType, sizeof(info->DeviceSN));
	
	#if 0
	info->CommandPort = s_CommandPort;
	info->HttpPort = s_HttpPort;
	rs_memcpy_s(info->MAC, s_MAC, sizeof(info->MAC));
	rs_memcpy_s(info->IPv4Address, s_IPv4Address, sizeof(info->IPv4Address));
	rs_memcpy_s(info->IPv4SubnetMask, s_IPv4SubnetMask, sizeof(info->IPv4SubnetMask));
	rs_memcpy_s(info->IPv4Gateway, s_IPv4Gateway, sizeof(info->IPv4Gateway));
	#endif
	#if 1
	rsNetBaseSet.StructSize	 = sizeof(rsNetBaseSet);
	info->CommandPort = rsNetBaseSet.MobilePort;
	info->HttpPort = rsNetBaseSet.WebPort;
	rs_memcpy_s(info->MAC, sizeof(info->MAC), pKeyParam->MacAddr, sizeof(info->MAC));
	rs_memcpy_s(info->IPv4Address, sizeof(info->IPv4Address), rsNetBaseSet.IPAddr, sizeof(info->IPv4Address));
	rs_memcpy_s(info->IPv4SubnetMask, sizeof(info->IPv4SubnetMask), rsNetBaseSet.NetMask, sizeof(info->IPv4SubnetMask));
	rs_memcpy_s(info->IPv4Gateway, sizeof(info->IPv4Gateway), rsNetBaseSet.GateWay, sizeof(info->IPv4Gateway));
	#endif
	info->IPv6MaskLen = 64;
	info->AnalogChannelNum = 0;
	info->DigitalChannelNum = 1;
	info->DiskNumber = 0;
	rs_memcpy_s(info->SoftwareVersion, sizeof(info->SoftwareVersion), BaseInfo.SoftwareVer, sizeof(info->SoftwareVersion));
	rs_memcpy_s(info->DSPVersion, sizeof(info->DSPVersion), " ",strlen(" "));
    DateTime_t stDateTime = SysTimeManage::GetSysTime();
	rs_sprintf_s(dataTimeStr, sizeof(dataTimeStr), "%04d-%02d-%02d %02d:%02d:%02d\n",
                 stDateTime.year, stDateTime.month, stDateTime.day,
                 stDateTime.hour, stDateTime.minute, stDateTime.second);
	rs_memcpy_s(info->BootTime, sizeof(info->BootTime), dataTimeStr, sizeof(info->BootTime));
	info->DHCP = 0;

	info->ResetAbility = 0;
	info->Activated = 1;
	info->PasswordResetAbility = 1;
	info->PasswordResetModeSecond = 1;
	#if 0
	DEBUG("CommandPort: %d", info->CommandPort);
	DEBUG("IPv4Address:%d.%d.%d.%d", rsNetBaseSet.IPAddr[0], rsNetBaseSet.IPAddr[1], rsNetBaseSet.IPAddr[2], rsNetBaseSet.IPAddr[3]);
	#endif
	return 0;
}

//0:success
//-1:failed
//-2:skip this message and not send reply to other endpoint
int app_update_device_info_api(const LPUPDATE_DEVICE_INFO info)
{
	DEBUG("OK");
	UPDATE_DEVICE_INFO& updateDeviceInfo = *info;
	
	RS_U32 ipadress = updateDeviceInfo.IPv4Address[3] + (updateDeviceInfo.IPv4Address[2] << 8) + (updateDeviceInfo.IPv4Address[1] << 16) + (updateDeviceInfo.IPv4Address[0] << 24);
	RS_U32 maskadress = updateDeviceInfo.IPv4SubnetMask[3] + (updateDeviceInfo.IPv4SubnetMask[2] << 8) + (updateDeviceInfo.IPv4SubnetMask[1] << 16) + (updateDeviceInfo.IPv4SubnetMask[0] << 24);
	RS_U32 gatewayip1 = updateDeviceInfo.IPv4Gateway[3] + (updateDeviceInfo.IPv4Gateway[2] << 8) + (updateDeviceInfo.IPv4Gateway[1] << 16) + (updateDeviceInfo.IPv4Gateway[0] << 24);
	RS_U32 gatewayip2 = (ipadress & maskadress) + 1;
	if(gatewayip1 != gatewayip2)
	{
		updateDeviceInfo.IPv4Gateway[0] = updateDeviceInfo.IPv4Address[0] & updateDeviceInfo.IPv4SubnetMask[0];
		updateDeviceInfo.IPv4Gateway[1] = updateDeviceInfo.IPv4Address[1] & updateDeviceInfo.IPv4SubnetMask[1];
		updateDeviceInfo.IPv4Gateway[2] = updateDeviceInfo.IPv4Address[2] & updateDeviceInfo.IPv4SubnetMask[2];
		updateDeviceInfo.IPv4Gateway[3]	= (updateDeviceInfo.IPv4Address[3] & updateDeviceInfo.IPv4SubnetMask[3] ) + 1;
	}
	#if 0//for debug
	DEBUG("OK, ip:%d.%d.%d.%d, netMask:%d.%d.%d.%d, gateWay:%d.%d.%d.%d, CommandPort:%d, HttpPort:%d", updateDeviceInfo.IPv4Address[0],
	updateDeviceInfo.IPv4Address[1], updateDeviceInfo.IPv4Address[2], updateDeviceInfo.IPv4Address[3], updateDeviceInfo.IPv4SubnetMask[0], updateDeviceInfo.IPv4SubnetMask[1],
	updateDeviceInfo.IPv4SubnetMask[2], updateDeviceInfo.IPv4SubnetMask[3], updateDeviceInfo.IPv4Gateway[0], updateDeviceInfo.IPv4Gateway[1], 
	updateDeviceInfo.IPv4Gateway[2], updateDeviceInfo.IPv4Gateway[3], updateDeviceInfo.CommandPort, updateDeviceInfo.HttpPort);
	#endif
	MainThread* pMainThread = MainThread::Instance();
	//const IpcSysJsonPara::KeyParam_t* pKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
	const IpcSysJsonPara::KeyParam_t* pKeyParam = NULL;
	GetStructPtrM(pKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
	if (memcmp(updateDeviceInfo.MAC, pKeyParam->MacAddr, sizeof(updateDeviceInfo.MAC)) != 0)
	{
		return -2;
	}
	RSNet_NetworkBaseSet_t rsNetBaseSet, rsNetBaseSetBp;
	rs_memset_s(&rsNetBaseSet, sizeof(RSNet_NetworkBaseSet_t), 0, sizeof(RSNet_NetworkBaseSet_t));
	RS_S32 ChannelNo = 0;
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_NETBASIC_RS, &rsNetBaseSet, GET, sizeof(rsNetBaseSet), ChannelNo);
	rs_memcpy_s(&rsNetBaseSetBp, sizeof(RSNet_NetworkBaseSet_t), &rsNetBaseSet, sizeof(RSNet_NetworkBaseSet_t));
	rsNetBaseSet.StructSize	 = sizeof(rsNetBaseSet);
	rs_memcpy_s(rsNetBaseSet.IPAddr, sizeof(rsNetBaseSet.IPAddr), updateDeviceInfo.IPv4Address, sizeof(rsNetBaseSet.IPAddr));
	rs_memcpy_s(rsNetBaseSet.NetMask, sizeof(rsNetBaseSet.NetMask), updateDeviceInfo.IPv4SubnetMask, sizeof(rsNetBaseSet.NetMask));
	rs_memcpy_s(rsNetBaseSet.GateWay, sizeof(rsNetBaseSet.GateWay), updateDeviceInfo.IPv4Gateway, sizeof(rsNetBaseSet.GateWay));
	rsNetBaseSet.MobilePort = updateDeviceInfo.CommandPort;
	rsNetBaseSet.WebPort = updateDeviceInfo.HttpPort;
	#if 0//for debug
	DEBUG("OK, IPAddr: %d.%d.%d.%d", rsNetBaseSet.IPAddr[0], rsNetBaseSet.IPAddr[1], rsNetBaseSet.IPAddr[2], rsNetBaseSet.IPAddr[3]);
	DEBUG("OK, NetMask: %d.%d.%d.%d", rsNetBaseSet.NetMask[0], rsNetBaseSet.NetMask[1], rsNetBaseSet.NetMask[2], rsNetBaseSet.NetMask[3]);
	DEBUG("OK, GateWay: %d.%d.%d.%d", rsNetBaseSet.GateWay[0], rsNetBaseSet.GateWay[1], rsNetBaseSet.GateWay[2], rsNetBaseSet.GateWay[3]);
	DEBUG("OK, ntohs MobilePort:%d, WebPort:%d, n nMobilePort:%d, nWebPort:%d", rsNetBaseSet.MobilePort, rsNetBaseSet.WebPort, 
		updateDeviceInfo.CommandPort, updateDeviceInfo.HttpPort);
	#endif
	if (memcmp(&rsNetBaseSet, &rsNetBaseSetBp, sizeof(RSNet_NetworkBaseSet_t)) != 0)
	{
		NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_NETBASIC_RS, &rsNetBaseSet, SET, sizeof(rsNetBaseSet), ChannelNo);
		pMainThread->m_HkNetParaState = RS_TRUE;
	}
	return 0;
}

int app_get_inter_login_ret_api(LPINTER_LOGIN_RET info) {
	DEBUG("OK");
    INTER_LOGIN_RET& interLoginRet = *info;
    interLoginRet.dwUserID = htonl(GetTickCount());
	rs_strncpy_s((char *)interLoginRet.sSerialNumber, sizeof(interLoginRet.sSerialNumber), " ", SERIALNO_LEN-1);
    interLoginRet.byDVRType = IPDOME;
    interLoginRet.byChanNum = 1;
    interLoginRet.byStartChan = 1;
    interLoginRet.byAlarmInPortNum = 1;
    interLoginRet.byAlarmOutPortNum = 1;
    interLoginRet.byProtocol = 0xf0;
    interLoginRet.bySubProto = 0xf0;

    return 0;
}

int app_get_inter_login_ret_v30_api(LPINTER_LOGIN_RET_V30 info, BYTE byIfVersion) {
	DEBUG("OK");
    INTER_LOGIN_RET_V30& interLoginRes = *info;

    interLoginRes.dwUserID = htonl(GetTickCount());
    rs_memcpy_s(interLoginRes.sSerialNumber, sizeof(interLoginRes.sSerialNumber), " ", strlen(" "));
    if(byIfVersion == PROTOCOL_VERSION_90) {
        interLoginRes.byDVRType = IPDOME;
        interLoginRes.byChanNum = 1;
        interLoginRes.byStartChan = 1;
        interLoginRes.byAlarmInPortNum = 1;
        interLoginRes.byAlarmOutPortNum = 1;
        interLoginRes.byAudioChan = 1;
        interLoginRes.byProtocol = 0xf0;
        interLoginRes.bySubProto = 0xf0;
        //interLoginRes.bySupport = 0x4;
        interLoginRes.bySupport = 0x5;
    } else {
        interLoginRes.byDVRType = IPDOME;
        interLoginRes.byChanNum = 1;
        interLoginRes.byStartChan = 1;
        interLoginRes.byAlarmInPortNum = 7;
        interLoginRes.byAlarmOutPortNum = 2;
        interLoginRes.byProtocol = 0xf0;
        interLoginRes.bySubProto = 0xf0;
        //interLoginRes.bySupport = 0x80;
        interLoginRes.bySupport = 0x81;
        interLoginRes.byRes[0] = 0x61;
        interLoginRes.byRes[1] = 0x06;
        interLoginRes.byRes[3] = 0x28;
    }

    return 0;
}

int app_get_inter_devicecfg_api(LPINTER_DEVICECFG info) {
	DEBUG("OK");
    INTER_DEVICECFG& interDeviceCfg = *info;

    interDeviceCfg.dwSize = htonl(sizeof(interDeviceCfg));
    rs_strcpy_s((char *)interDeviceCfg.sDVRName, sizeof(interDeviceCfg.sDVRName), "PTZ CAMERA");
    interDeviceCfg.dwDVRID = htonl(88);
    interDeviceCfg.dwRecycleRecord = htonl(1);
    rs_sprintf_s((char *)interDeviceCfg.sSerialNumber, sizeof(interDeviceCfg.sSerialNumber), " ");
    interDeviceCfg.dwSoftwareVersion = htonl(MAKE_HS_VERSION(5, 2));
    interDeviceCfg.dwSoftwareBuildDate = htonl(MAKE_HS_BUILD_VERSION(2016, 8, 15));
    interDeviceCfg.dwDSPSoftwareBuildDate = htonl(MAKE_HS_BUILD_VERSION(2016, 8, 15));
    interDeviceCfg.dwPanelVersion = htonl(MAKE_HS_VERSION(0, 0));
    interDeviceCfg.dwHardwareVersion = htonl(MAKE_HS_BUILD_VERSION(2014, 0, 0));
    interDeviceCfg.byAlarmInPortNum = 1;
    interDeviceCfg.byAlarmOutPortNum = 1;
    interDeviceCfg.byRS232Num = 1;
    interDeviceCfg.byRS485Num = 1;
    interDeviceCfg.byNetworkPortNum = 1;
    interDeviceCfg.byDVRType = IPDOME;
    interDeviceCfg.byChanNum = 1;
    interDeviceCfg.byStartChan = 1;
    interDeviceCfg.byAudioNum = 1;

    return 0;
}

int app_set_inter_devicecfg_api(const LPINTER_DEVICECFG info) {
	DEBUG("OK");
    //INTER_DEVICECFG& interDeviceCfg = *info;

    return -1;
}

int app_get_inter_devicecfg_v40_api(LPINTER_DEVICECFG_V40 info) {
	DEBUG("OK");
	INTER_DEVICECFG_V40& interDeviceCfgV40 = *info;

	interDeviceCfgV40.dwSize = htonl(sizeof(interDeviceCfgV40));
	rs_strcpy_s((char *)interDeviceCfgV40.sDVRName, sizeof(interDeviceCfgV40.sDVRName), "PTZ CAMERA");
	interDeviceCfgV40.dwDVRID = htonl(88);
	interDeviceCfgV40.dwRecycleRecord = htonl(1);
	rs_sprintf_s((char *)interDeviceCfgV40.sSerialNumber, sizeof(interDeviceCfgV40.sSerialNumber), " ");
	interDeviceCfgV40.dwSoftwareVersion = htonl(MAKE_HS_VERSION(5, 2));
	interDeviceCfgV40.dwSoftwareBuildDate = htonl(MAKE_HS_BUILD_VERSION(2016, 8, 15));
	interDeviceCfgV40.dwDSPSoftwareVersion = htonl(MAKE_HS_VERSION(5, 2));
	interDeviceCfgV40.dwDSPSoftwareBuildDate = htonl(MAKE_HS_BUILD_VERSION(2016, 8, 15));
	interDeviceCfgV40.dwPanelVersion = htonl(MAKE_HS_VERSION(0, 0));
	interDeviceCfgV40.dwHardwareVersion = htonl(MAKE_HS_BUILD_VERSION(2014, 0, 0));
	interDeviceCfgV40.byAlarmInPortNum = 1;
	interDeviceCfgV40.byAlarmOutPortNum = 1;
	interDeviceCfgV40.byRS232Num = 1;
	interDeviceCfgV40.byRS485Num = 1;
	interDeviceCfgV40.byNetworkPortNum = 1;
	interDeviceCfgV40.byDVRType = IPDOME;
	interDeviceCfgV40.byChanNum = 1;
	interDeviceCfgV40.byStartChan = 1;
	interDeviceCfgV40.byAudioNum = 1;
	interDeviceCfgV40.byStorageMode = 1;
	interDeviceCfgV40.byIPCPlug = 1;
	interDeviceCfgV40.byRes[0] = 1;
	rs_strcpy_s((char *)&(interDeviceCfgV40.byRes[3]), sizeof(interDeviceCfgV40.byRes)-3, "DS-2ZMN2006");

    return 0;
}

int app_set_inter_devicecfg_v40_api(const LPINTER_DEVICECFG_V40 info) {
	DEBUG("OK");
    //INTER_DEVICECFG_V40& interDeviceCfgV40 = *info;

    return -1;
}

int app_get_device_softhardware_ability_api(char*& pBuffer, int buf_sz, int& dataLen) 
{
	DEBUG("OK");
	std::ostringstream os;
    os << "<BasicCapability version=\"2.0\">\r\n";
    os << "<HardwareCapability>\r\n";
	os << "<HardwareVersion>0x0</HardwareVersion>\r\n";
    os << "<AlarmInPortNum>1</AlarmInPortNum>\r\n";
    os << "<AlarmOutPortNum>1</AlarmOutPortNum>\r\n";
    os << "<RS232Num>1</RS232Num>\r\n";
    os << "<RS485Num>1</RS485Num>\r\n";   
    os << "<NetworkPortNum>1</NetworkPortNum>\r\n";   
    os << "<USBNum>0</USBNum>\r\n";   
    os << "<FlashSize>128</FlashSize>\r\n";   
    os << "<RamSize>256</RamSize>\r\n";    
    os << "<USBVersion>0</USBVersion>\r\n";    
    os << "<SDNum>1</SDNum>\r\n";   
    os << "<VideoInNum>0</VideoInNum>\r\n";    
    os << "<AudioInNum>1</AudioInNum>\r\n";    
    os << "<VideoOutNum>1</VideoOutNum>\r\n";   
    os << "<AudioOutNum>1</AudioOutNum>\r\n";   
    os << "<SDSupport>1</SDSupport>\r\n";    
    os << "<WiFiSupport>0</WiFiSupport>\r\n";    
    os << "<POESupport>1</POESupport>\r\n";  
    os << "<IRSupport>0</IRSupport>\r\n";    
    os << "<VideoOutSupport>1</VideoOutSupport>\r\n";    
    os << "<ResetSupport>1</ResetSupport>\r\n";    
    os << "</HardwareCapability>\r\n";    
    os << "<SoftwareCapability>\r\n";    
    os << "<NasSupport>0</NasSupport>\r\n";    
    os << "<RtspSupport>1</RtspSupport>\r\n";    
    os << "<NtpSupport>1</NtpSupport>\r\n";    
    os << "<EptzSupport>0</EptzSupport>\r\n";    
    os << "<PtzSupport>1</PtzSupport>\r\n";    
    os << "<DDNSSupport>1</DDNSSupport>\r\n";
    os << "<UPNPSupport>1</UPNPSupport>\r\n";    
    os << "<Ipv6Support>0</Ipv6Support>\r\n";    
    os << "<VCASupport>0</VCASupport>\r\n";    
    os << "<MultipleStreamSupport>1</MultipleStreamSupport>\r\n";    
    os << "<SubStreamSupport>1</SubStreamSupport>\r\n";    
    os << "</SoftwareCapability>\r\n";    
    os << "</BasicCapability>\r\n";   
	rs_sprintf_s(pBuffer, buf_sz, "%s", os.str().c_str());
	dataLen = os.str().size();    
    return 0;
}

int app_get_ipc_front_parameter_api(char*& pBuffer,int buf_sz, int& dataLen) 
{
	DEBUG("OK");
    std::ostringstream os;    
    os << "<CAMERAPARA version=\"1.0\">\r\n";
    os << "<PowerLineFrequencyMode>\r\n";     
    os << "<Range>0,1</Range>\r\n";     
    os << "</PowerLineFrequencyMode>\r\n";     
    os << "<WhiteBalance>\r\n";     
    os << "<WhiteBalanceMode>\r\n";     
    os << "<Range>0,1,2,14,4,5,6</Range>\r\n";     
    os << "</WhiteBalanceMode>\r\n";     
    os << "</WhiteBalance>\r\n";     
    os << "<Exposure>\r\n";     
    os << "</Exposure>\r\n";     
    os << "<IrisMode>\r\n";     
    os << "<Range>0,1</Range>\r\n";     
    os << "</IrisMode>\r\n";     
    os << "<BrightnessLevel>\r\n";     
    os << "<Min>0</Min>\r\n";     
    os << "<Max>100</Max>\r\n";     
    os << "<Default>50</Default>\r\n";     
    os << "</BrightnessLevel>\r\n";     
    os << "<ContrastLevel>\r\n";     
    os << "<Min>0</Min>\r\n";     
    os << "<Max>100</Max>\r\n";     
    os << "<Default>50</Default>\r\n";     
    os << "</ContrastLevel>\r\n";     
    os << "<SharpnessLevel>\r\n";     
    os << "<Min>0</Min>\r\n";     
    os << "<Max>100</Max>\r\n";     
    os << "<Default>50</Default>\r\n";     
    os << "</SharpnessLevel>\r\n";     
    os << "<SaturationLevel>\r\n";     
    os << "<Min>0</Min>\r\n";     
    os << "<Max>100</Max>\r\n";     
    os << "<Default>50</Default>\r\n";     
    os << "</SaturationLevel>\r\n";     
    os << "<WDR>\r\n";     
    os << "<WDREnabled>\r\n";     
    os << "<Range>0,1</Range>\r\n";     
    os << "</WDREnabled>\r\n";     
    os << "<WDRLevel1>\r\n";     
    os << "<Min>0</Min>\r\n";     
    os << "<Max>15</Max>\r\n";     
    os << "</WDRLevel1>\r\n";     
    os << "</WDR>\r\n";     
    os << "<DayNightFilter>\r\n";     
    os << "<DayNightFilterType>\r\n";     
    os << "<Range>0,1,2</Range>\r\n";     
    os << "</DayNightFilterType>\r\n";     
    os << "<SwitchSchedule>\r\n";     
    os << "<SwitchScheduleEnabled>\r\n";     
    os << "<Range>0,1</Range>\r\n";     
    os << "</SwitchScheduleEnabled>\r\n";     
    os << "<DayToNightFilterLevel>\r\n";     
    os << "<Range>0,1,2,3,4,5,6,7</Range>\r\n";     
    os << "</DayToNightFilterLevel>\r\n";     
    os << "<NightToDayFilterLevel>\r\n";     
    os << "<Range>0,1,2,3,4,5,6,7</Range>\r\n";     
    os << "</NightToDayFilterLevel>\r\n";     
    os << "<DayNightFilterTime>\r\n";     
    os << "<Min>5</Min>\r\n";     
    os << "<Max>120</Max>\r\n";     
    os << "</DayNightFilterTime>\r\n";     
    os << "</SwitchSchedule>\r\n";     
    os << "</DayNightFilter>\r\n";     
    os << "<Backlight>\r\n";     
    os << "<BacklightMode>\r\n";     
    os << "<Range>0,10</Range>\r\n";     
    os << "</BacklightMode>\r\n";     
    os << "</Backlight>\r\n";     
    os << "<Mirror>\r\n";     
    os << "<Range>0,1,2,3</Range>\r\n";     
    os << "</Mirror>\r\n";     
    os << "<LOCALOUTPUT>\r\n";     
    os << "<Range>0,1</Range>\r\n";     
    os << "</LOCALOUTPUT>\r\n";     
    os << "<DigitalNoiseReduction>\r\n";     
    os << "<DigitalNoiseReductionEnable>\r\n";     
    os << "<Range>0,1</Range>\r\n";     
    os << "</DigitalNoiseReductionEnable>\r\n";     
    os << "<DigitalNoiseReductionLevel>\r\n";     
    os << "<Min>0</Min>\r\n";     
    os << "<Max>100</Max>\r\n";     
    os << "</DigitalNoiseReductionLevel>\r\n";     
    os << "</DigitalNoiseReduction>\r\n";     
    os << "</CAMERAPARA>\r\n";
	rs_sprintf_s(pBuffer, buf_sz, "%s", os.str().c_str());
	dataLen = os.str().size(); 
    return 0;
}

int app_get_videopicability_api(char*& pBuffer, int buf_sz, int& dataLen) 
{
	DEBUG("OK");
    std::ostringstream os;  
    os << "<VideoPicAbility version=\"2.0\">\r\n"; 
    os << "<channelNO>1</channelNO>\r\n";     
    os << "<OSD>\r\n";     
    os << "<ChannelName>\r\n";     
    os << "<enabled>true</enabled>\r\n";     
    os << "</ChannelName>\r\n";     
    os << "<Week>\r\n";     
    os << "<enabled>true</enabled>\r\n";     
    os << "</Week>\r\n";     
    os << "<OSDType opt=\"xxxx-xx-xxYMD,xx-xx-xxxxMDY,xx-xx-xxxxDMY,xxxxYxxMxxD,xxMxxDxxxxY,xxDxxMxxxxY,xx/xx/xxxxM/D/Y,xxxx/xx/xxY/M/D,xx/xx/xxxxD/M/Y\"/>\r\n";
    os << "<OSDAttrib opt=\"0,1,2,3,4\"/>\r\n";     
    os << "<OSDHourType opt=\"24Hour,12Hour\"/>\r\n";     
    os << "<FontSize opt=\"16*16,32*32,48*48,64*64,adaptive\"/>\r\n";     
    os << "</OSD>\r\n";     
    os << "<MotionDetection>\r\n";     
    os << "<regionType opt=\"grid\"/>\r\n";     
    os << "<Grid>\r\n";     
    os << "<VideoFormatP>\r\n";     
    os << "<rowGranularity>18</rowGranularity>\r\n";     
    os << "<columnGranularity>22</columnGranularity>\r\n";     
    os << "</VideoFormatP>\r\n";     
    os << "<VideoFormatN>\r\n";     
    os << "<rowGranularity>15</rowGranularity>\r\n";     
    os << "<columnGranularity>22</columnGranularity>\r\n";     
    os << "</VideoFormatN>\r\n";     
    os << "</Grid>\r\n";     
    os << "<sensitivityLevel min=\"0\" max=\"5\"/>\r\n";     
    os << "<alarmTime>8</alarmTime>\r\n";     
    os << "<alarmHandleType opt=\"center,alarmout,picture,uploadftp\"/>\r\n";     
    os << "<displayMotion opt=\"true,false\"/>\r\n";     
    os << "</MotionDetection>\r\n";     
    os << "<HideDetection>\r\n";     
    os << "<HideAreaNum>1</HideAreaNum>\r\n";     
    os << "<HideArea>\r\n";     
    os << "<id>1</id>\r\n";     
    os << "<PAL>\r\n";     
    os << "<AreaX min=\"0\" max=\"704\"/>\r\n";     
    os << "<AreaY min=\"0\" max=\"576\"/>\r\n";     
    os << "</PAL>\r\n";     
    os << "<NTSC>\r\n";     
    os << "<AreaX min=\"0\" max=\"704\"/>\r\n";     
    os << "<AreaY min=\"0\" max=\"480\"/>\r\n";     
    os << "</NTSC>\r\n";     
    os << "</HideArea>\r\n";     
    os << "<sensitivity opt=\"none,low,middle,high\"/>\r\n";     
    os << "<alarmTime>8</alarmTime>\r\n";     
    os << "<alarmHandleType opt=\"center,alarmout,picture\"/>\r\n";     
    os << "</HideDetection>\r\n";     
    os << "<PrivacyMask>\r\n";     
    os << "<PrivacyMaskAreaNum>4</PrivacyMaskAreaNum>\r\n";     
    os << "<PrivacyMaskArea>\r\n";     
    os << "<id>1</id>\r\n";     
    os << "<PAL>\r\n";     
    os << "<AreaX min=\"0\" max=\"704\"/>\r\n";     
    os << "<AreaY min=\"0\" max=\"576\"/>\r\n";     
    os << "</PAL>\r\n";     
    os << "<NTSC>\r\n";     
    os << "<AreaX min=\"0\" max=\"704\"/>\r\n";     
    os << "<AreaY min=\"0\" max=\"480\"/>\r\n";     
    os << "</NTSC>\r\n";     
    os << "<id>2</id>\r\n";     
    os << "<PAL>\r\n";     
    os << "<AreaX min=\"0\" max=\"704\"/>\r\n";     
    os << "<AreaY min=\"0\" max=\"576\"/>\r\n";     
    os << "</PAL>\r\n";     
    os << "<NTSC>\r\n";
    os << "<AreaX min=\"0\" max=\"704\"/>\r\n";     
    os << "<AreaY min=\"0\" max=\"480\"/>\r\n";     
    os << "</NTSC>\r\n";     
    os << "<id>3</id>\r\n";     
    os << "<PAL>\r\n";     
    os << "<AreaX min=\"0\" max=\"704\"/>\r\n";     
    os << "<AreaY min=\"0\" max=\"576\"/>\r\n";     
    os << "</PAL>\r\n";     
    os << "<NTSC>\r\n";     
    os << "<AreaX min=\"0\" max=\"704\"/>\r\n";     
    os << "<AreaY min=\"0\" max=\"480\"/>\r\n";     
    os << "</NTSC>\r\n";     
    os << "<id>4</id>\r\n";     
    os << "<PAL>\r\n";     
    os << "<AreaX min=\"0\" max=\"704\"/>\r\n";     
    os << "<AreaY min=\"0\" max=\"576\"/>\r\n";     
    os << "</PAL>\r\n";     
    os << "<NTSC>\r\n";     
    os << "<AreaX min=\"0\" max=\"704\"/>\r\n";     
    os << "<AreaY min=\"0\" max=\"480\"/>\r\n";     
    os << "</NTSC>\r\n";     
    os << "</PrivacyMaskArea>\r\n";     
    os << "</PrivacyMask>\r\n";     
    os << "</VideoPicAbility>\r\n";     
	rs_sprintf_s(pBuffer, buf_sz, "%s", os.str().c_str());
	dataLen = os.str().size(); 
    return 0;
}

int app_get_eventability_api(char*& pBuffer, int buf_sz, int& dataLen) 
{
	DEBUG("OK");
    std::ostringstream os;
    os << "<EventAbility version=\"2.0\">\r\n";     
    os << "<channelNO>1</channelNO>\r\n";     
    os << "<ExceptionAlarm>\r\n";     
    os << "<exceptionType opt=\"diskFull,diskError,nicBroken,ipConflict,illAccess\"/>\r\n";     
    os << "<alarmHandleType opt=\"center,alarmout,picture\"/>\r\n";     
    os << "</ExceptionAlarm>\r\n";     
    os << "<AlarmIn>\r\n";     
    os << "<alarmTime>8</alarmTime>\r\n";     
    os << "<alarmHandleType opt=\"center,alarmout,picture,uploadftp\"/>\r\n";     
    os << "</AlarmIn>\r\n";     
    os << "<AlarmOut>\r\n";     
    os << "<alarmTime>8</alarmTime>\r\n";     
    os << "<pulseDuration opt=\"5,10,30,60,120,300,600,manual\"/>\r\n";     
    os << "</AlarmOut>\r\n";     
    os << "</EventAbility>\r\n";     
	rs_sprintf_s(pBuffer, buf_sz, "%s", os.str().c_str());
	dataLen = os.str().size(); 
    return 0;
}


char*& AppSensorOV12895(char*& pBuffer, int buf_sz, int& DataLen, int StreamType)
{
	std::ostringstream os;
	if(StreamType == 0)
	{
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>19</Index>\r\n";		 
		os << "<Name>720P</Name>\r\n";		 
		os << "<Resolution>1280*720</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>27</Index>\r\n";		 
		os << "<Name>1920*1080</Name>\r\n";		 
		os << "<Resolution>1920*1080</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";	 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>46</Index>\r\n";		 
		os << "<Name>2034*1296</Name>\r\n";		 
		os << "<Resolution>2034*1296</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>41</Index>\r\n";		 
		os << "<Name>2592*1520</Name>\r\n";		 
		os << "<Resolution>2592*1520</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";	 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>67</Index>\r\n";		 
		os << "<Name>2592*1944</Name>\r\n";		 
		os << "<Resolution>2592*1944</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";	 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>66</Index>\r\n";		 
		os << "<Name>3072*1728</Name>\r\n";		 
		os << "<Resolution>3072*1728</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";	 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>64</Index>\r\n";		 
		os << "<Name>3840*2160</Name>\r\n";		 
		os << "<Resolution>3840*2160</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
	}
	else
	{
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>6</Index>\r\n";		 
		os << "<Name>QVGA</Name>\r\n";		 
		os << "<Resolution>320*240</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>128</Min>\r\n";		 
		os << "<Max>4096</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";	 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>16</Index>\r\n";		 
		os << "<Name>VGA</Name>\r\n";		 
		os << "<Resolution>640*480</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>128</Min>\r\n";		 
		os << "<Max>4096</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>19</Index>\r\n";		 
		os << "<Name>720P</Name>\r\n";		 
		os << "<Resolution>1280*720</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>128</Min>\r\n";		 
		os << "<Max>4096</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>27</Index>\r\n";		 
		os << "<Name>1920*1080</Name>\r\n";		 
		os << "<Resolution>1920*1080</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>128</Min>\r\n";		 
		os << "<Max>4096</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
	}
	rs_sprintf_s(pBuffer, buf_sz, "%s", os.str().c_str());
	DataLen = os.str().size(); 
	return pBuffer;

}



char*& AppSensorIMX274(char*& pBuffer, int buf_sz, int& DataLen, int StreamType)
{
	std::ostringstream os;
	if(StreamType == 0)
	{
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>19</Index>\r\n";		 
		os << "<Name>720P</Name>\r\n";		 
		os << "<Resolution>1280*720</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";	 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";	 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>27</Index>\r\n";		 
		os << "<Name>1920*1080</Name>\r\n";		 
		os << "<Resolution>1920*1080</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>46</Index>\r\n";		 
		os << "<Name>2034*1296</Name>\r\n";		 
		os << "<Resolution>2034*1296</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>41</Index>\r\n";		 
		os << "<Name>2592*1520</Name>\r\n";		 
		os << "<Resolution>2592*1520</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>67</Index>\r\n";		 
		os << "<Name>2592*1944</Name>\r\n";		 
		os << "<Resolution>2592*1944</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>66</Index>\r\n";		 
		os << "<Name>3072*1728</Name>\r\n";		 
		os << "<Resolution>3072*1728</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>64</Index>\r\n";		 
		os << "<Name>3840*2160</Name>\r\n";		 
		os << "<Resolution>3840*2160</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
	}
	else
	{
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>6</Index>\r\n";		 
		os << "<Name>QVGA</Name>\r\n";		 
		os << "<Resolution>320*240</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>128</Min>\r\n";		 
		os << "<Max>4096</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";
		os << "</VideoResolutionEntry>\r\n";
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>16</Index>\r\n";		 
		os << "<Name>VGA</Name>\r\n";		 
		os << "<Resolution>640*480</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>128</Min>\r\n";		 
		os << "<Max>4096</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n"; 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>19</Index>\r\n";		 
		os << "<Name>720P</Name>\r\n";		 
		os << "<Resolution>1280*720</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>128</Min>\r\n";		 
		os << "<Max>4096</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";	 
		os << "<VideoResolutionEntry>\r\n";	     
	    os << "<Index>27</Index>\r\n";	     
	    os << "<Name>1920*1080</Name>\r\n";	     
	    os << "<Resolution>1920*1080</Resolution>\r\n";	     
	    os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";	     
	    os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
	    os << "<VideoBitrate>\r\n";	     
	    os << "<Min>128</Min>\r\n";	     
	    os << "<Max>4096</Max>\r\n";	     
	    os << "</VideoBitrate>\r\n";	     
	    os << "</VideoResolutionEntry>\r\n";	     
	}
	rs_sprintf_s(pBuffer, buf_sz, "%s", os.str().c_str());
	DataLen = os.str().size();
	return pBuffer;

}

char*& AppSensorOV5658(char*& pBuffer, int buf_sz, int& DataLen, int StreamType)
{
	MainThread* pMainThread = MainThread::Instance();
	//const IpcSysJsonPara::KeyParam_t* pKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
	const IpcSysJsonPara::KeyParam_t* pKeyParam = NULL;
	GetStructPtrM(pKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
	std::ostringstream os;
	if(StreamType == 0)
	{
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>19</Index>\r\n";		 
		os << "<Name>720P</Name>\r\n";		 
		os << "<Resolution>1280*720</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>8192</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>20</Index>\r\n";		 
		os << "<Name>XVGA</Name>\r\n";		 
		os << "<Resolution>1280*960</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>8192</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>27</Index>\r\n";
		os << "<Name>1920*1080</Name>\r\n";		 
		os << "<Resolution>1920*1080</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>8192</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";
		
		if(pKeyParam->SensorType == SENSOR_IMX335)
		{
	        os << "<VideoResolutionEntry>\r\n";			 
			os << "<Index>56</Index>\r\n";			 
			os << "<Name>2304*1296</Name>\r\n";			 
			os << "<Resolution>2304*1296</Resolution>\r\n";			 
			os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";			 
			os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";			 
			os << "<VideoBitrate>\r\n";			 
			os << "<Min>256</Min>\r\n";			 
			os << "<Max>8192</Max>\r\n";			 
			os << "</VideoBitrate>\r\n";			 
			os << "</VideoResolutionEntry>\r\n";			 
		}
        else
        {
			os << "<VideoResolutionEntry>\r\n";			 
			os << "<Index>46</Index>\r\n";			 
			os << "<Name>2034*1296</Name>\r\n";			 
			os << "<Resolution>2034*1296</Resolution>\r\n";			 
			os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";			 
			os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";			 
			os << "<VideoBitrate>\r\n";			 
			os << "<Min>256</Min>\r\n";			 
			os << "<Max>8192</Max>\r\n";			 
			os << "</VideoBitrate>\r\n";			 
			os << "</VideoResolutionEntry>\r\n";			 
        }
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>40</Index>\r\n";		 
		os << "<Name>2048*1520</Name>\r\n";		 
		os << "<Resolution>2048*1520</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>8192</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";	 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>41</Index>\r\n";		 
		os << "<Name>2592*1520</Name>\r\n";		 
		os << "<Resolution>2592*1520</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,13,14,15</VideoFrameRate>\r\n";
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,13,14,15</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>8192</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>67</Index>\r\n";		 
		os << "<Name>2592*1944</Name>\r\n";		 
		os << "<Resolution>2592*1944</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>8192</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";
	}
	else
	{
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>6</Index>\r\n";		 
		os << "<Name>QVGA</Name>\r\n";		 
		os << "<Resolution>320*240</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>128</Min>\r\n";		 
		os << "<Max>4096</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";
		os << "</VideoResolutionEntry>\r\n";
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>16</Index>\r\n";		 
		os << "<Name>VGA</Name>\r\n";		 
		os << "<Resolution>640*480</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>128</Min>\r\n";		 
		os << "<Max>4096</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>19</Index>\r\n";		 
		os << "<Name>720P</Name>\r\n";		 
		os << "<Resolution>1280*720</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>128</Min>\r\n";		 
		os << "<Max>4096</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";
	}
	rs_sprintf_s(pBuffer, buf_sz, "%s", os.str().c_str());
	DataLen = os.str().size();
	return pBuffer;

}

char*& AppSensorOV4689(char*& pBuffer, int buf_sz, int& DataLen, int StreamType)
{
	std::ostringstream os;
	if(StreamType == 0)
	{
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>19</Index>\r\n";		 
		os << "<Name>720P</Name>\r\n";		 
		os << "<Resolution>1280*720</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14,15,13</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14,15,13</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>8192</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>20</Index>\r\n";		 
		os << "<Name>XVGA</Name>\r\n";		 
		os << "<Resolution>1280*960</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14,15,13</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14,15,13</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>8192</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>27</Index>\r\n";		 
		os << "<Name>1920*1080</Name>\r\n";		 
		os << "<Resolution>1920*1080</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14,15,13</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14,15,13</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>8192</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>46</Index>\r\n";		 
		os << "<Name>2034*1296</Name>\r\n";		 
		os << "<Resolution>2034*1296</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14,15,13</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14,15,13</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>8192</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>40</Index>\r\n";		 
		os << "<Name>2048*1520</Name>\r\n";		 
		os << "<Resolution>2048*1520</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14,15,13</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14,15,13</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>8192</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>41</Index>\r\n";		 
		os << "<Name>2592*1520</Name>\r\n";		 
		os << "<Resolution>2592*1520</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14,15,13</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14,15,13</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>8192</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
	}
	else
	{
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>6</Index>\r\n";		 
		os << "<Name>QVGA</Name>\r\n";		 
		os << "<Resolution>320*240</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14,12,15,13</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14,12,15,13</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>128</Min>\r\n";		 
		os << "<Max>4096</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>16</Index>\r\n";		 
		os << "<Name>VGA</Name>\r\n";		 
		os << "<Resolution>640*480</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14,12,15,13</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14,12,15,13</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>128</Min>\r\n";		 
		os << "<Max>4096</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>19</Index>\r\n";		 
		os << "<Name>720P</Name>\r\n";		 
		os << "<Resolution>1280*720</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14,12,15,13</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14,12,15,13</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>128</Min>\r\n";		 
		os << "<Max>4096</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
	}
	rs_sprintf_s(pBuffer, buf_sz, "%s", os.str().c_str());
	DataLen = os.str().size();
	return pBuffer;
}


char*& AppSensorIMX290(char*& pBuffer, int buf_sz, int& DataLen, int StreamType)
{
	std::ostringstream os;
	if(StreamType == 0) 
	{
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>19</Index>\r\n";		 
		os << "<Name>720P</Name>\r\n";		 
		os << "<Resolution>1280*720</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";
		os << "<Max>8192</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>20</Index>\r\n";		 
		os << "<Name>XVGA</Name>\r\n";		 
		os << "<Resolution>1280*960</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>8192</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>27</Index>\r\n";		 
		os << "<Name>1920*1080</Name>\r\n";		 
		os << "<Resolution>1920*1080</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>8192</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
	}
	else
	{
		os << "<VideoResolutionEntry>\r\n";
	    os << "<Index>6</Index>\r\n";	     
	    os << "<Name>QVGA</Name>\r\n";	     
	    os << "<Resolution>320*240</Resolution>\r\n";	     
	    os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";	     
	    os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";	     
	    os << "<VideoBitrate>\r\n";	     
	    os << "<Min>128</Min>\r\n";	     
	    os << "<Max>4096</Max>\r\n";	     
	    os << "</VideoBitrate>\r\n";	     
	    os << "</VideoResolutionEntry>\r\n";	     
	    os << "<VideoResolutionEntry>\r\n";	     
	    os << "<Index>16</Index>\r\n";	     
	    os << "<Name>VGA</Name>\r\n";	     
	    os << "<Resolution>640*480</Resolution>\r\n";	     
	    os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";	     
	    os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";	     
	    os << "<VideoBitrate>\r\n";	     
	    os << "<Min>128</Min>\r\n";	     
	    os << "<Max>4096</Max>\r\n";	     
	    os << "</VideoBitrate>\r\n";	     
	    os << "</VideoResolutionEntry>\r\n";	     
	    os << "<VideoResolutionEntry>\r\n";	     
	    os << "<Index>19</Index>\r\n";	     
	    os << "<Name>720P</Name>\r\n";	     
	    os << "<Resolution>1280*720</Resolution>\r\n";	     
	    os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";	     
	    os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";	     
	    os << "<VideoBitrate>\r\n";	     
	    os << "<Min>128</Min>\r\n";	     
	    os << "<Max>4096</Max>\r\n";	     
	    os << "</VideoBitrate>\r\n";	     
	    os << "</VideoResolutionEntry>\r\n";	     
	}
	rs_sprintf_s(pBuffer, buf_sz, "%s", os.str().c_str());
	DataLen = os.str().size();
	return pBuffer;
}

char*& AppSensorAR0330(char*& pBuffer, int buf_sz, int& DataLen, int StreamType)
{
	std::ostringstream os;
	if(StreamType == 0)
	{
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>19</Index>\r\n";		 
		os << "<Name>720P</Name>\r\n";		 
		os << "<Resolution>1280*720</Resolution>\r\n";		 
	    os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";	     
	    os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>8192</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";
		os << "</VideoResolutionEntry>\r\n";
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>20</Index>\r\n";		 
		os << "<Name>XVGA</Name>\r\n";		 
		os << "<Resolution>1280*960</Resolution>\r\n";		 
	    os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";	     
	    os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>8192</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>27</Index>\r\n";
		os << "<Name>1920*1080</Name>\r\n";		 
		os << "<Resolution>1920*1080</Resolution>\r\n";		 
	    os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";	     
	    os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>8192</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>46</Index>\r\n";		 
		os << "<Name>2034*1296</Name>\r\n";		 
		os << "<Resolution>2034*1296</Resolution>\r\n";		 
	    os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";	     
	    os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>8192</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>40</Index>\r\n";		 
		os << "<Name>2048*1520</Name>\r\n";		 
		os << "<Resolution>2048*1520</Resolution>\r\n";		 
	    os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";	     
	    os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>8192</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
	}
	else
	{
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>6</Index>\r\n";		 
		os << "<Name>QVGA</Name>\r\n";		 
		os << "<Resolution>320*240</Resolution>\r\n";		 
	    os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";	     
	    os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>128</Min>\r\n";		 
		os << "<Max>4096</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>16</Index>\r\n";		 
		os << "<Name>VGA</Name>\r\n";		 
		os << "<Resolution>640*480</Resolution>\r\n";		 
	    os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";	     
	    os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>128</Min>\r\n";		 
		os << "<Max>4096</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>19</Index>\r\n";		 
		os << "<Name>720P</Name>\r\n";		 
		os << "<Resolution>1280*720</Resolution>\r\n";		 
	    os << "<VideoFrameRate>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRate>\r\n";	     
	    os << "<VideoFrameRateN>5,6,7,8,9,10,11,12,13,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>128</Min>\r\n";		 
		os << "<Max>4096</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
	}
	rs_sprintf_s(pBuffer, buf_sz, "%s", os.str().c_str());
	DataLen = os.str().size();
	return pBuffer;
}
char*& AppSensorIMX226_9M(char*& pBuffer, int buf_sz, int& DataLen, int StreamType)
{
	std::ostringstream os;
	if(StreamType == 0)
	{
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>50</Index>\r\n";		 
		os << "<Name>720*720</Name>\r\n";		 
		os << "<Resolution>720*720</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>6</Index>\r\n";		 
		os << "<Name>1080*1080</Name>\r\n";		 
		os << "<Resolution>1080*1080</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>6</Index>\r\n";		 
		os << "<Name>1520*1520</Name>\r\n";		 
		os << "<Resolution>1520*1520</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>6</Index>\r\n";		 
		os << "<Name>2160*2160</Name>\r\n";		 
		os << "<Resolution>2160*2160</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>96</Index>\r\n";		 
		os << "<Name>2560*2560</Name>\r\n";		 
		os << "<Resolution>2560*2560</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>6</Index>\r\n";		 
		os << "<Name>3000*3000</Name>\r\n";		 
		os << "<Resolution>3000*3000</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
	}
	else
	{
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>13</Index>\r\n";		 
		os << "<Name>480*480</Name>\r\n";		 
		os << "<Resolution>480*480</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>50</Index>\r\n";		 
		os << "<Name>720*720</Name>\r\n";		 
		os << "<Resolution>720*720</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
		os << "<VideoResolutionEntry>\r\n";		 
		os << "<Index>6</Index>\r\n";		 
		os << "<Name>1080*1080</Name>\r\n";		 
		os << "<Resolution>1080*1080</Resolution>\r\n";		 
		os << "<VideoFrameRate>5,6,7,8,9,10,11,14,15,16,17,18</VideoFrameRate>\r\n";		 
		os << "<VideoFrameRateN>5,6,7,8,9,10,11,14,15,16,17,18</VideoFrameRateN>\r\n";		 
		os << "<VideoBitrate>\r\n";		 
		os << "<Min>256</Min>\r\n";		 
		os << "<Max>16384</Max>\r\n";		 
		os << "</VideoBitrate>\r\n";		 
		os << "</VideoResolutionEntry>\r\n";		 
	}
	rs_sprintf_s(pBuffer, buf_sz, "%s", os.str().c_str());
	DataLen = os.str().size();
	return pBuffer;
}

 
int app_get_audiovideocompressinfo_api(char*& pBuffer, int buf_sz, int& dataLen) 
{
	DEBUG("OK");
	MainThread* pMainThread = MainThread::Instance();
	IpcSysJsonPara::KeyParam_t KeyParam;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_KEY, KeyParam);
    std::ostringstream os;
    os << "<AudioVideoCompressInfo version=\"2.0\">\r\n";     
    os << "<AudioCompressInfo>\r\n";     
    os << "<Audio>\r\n";     
    os << "<ChannelList>\r\n";     
    os << "<ChannelEntry>\r\n";     
    os << "<ChannelNumber>1</ChannelNumber>\r\n";     
    os << "<MainAudioEncodeType>\r\n";     
    os << "<Range>1,2,6</Range>\r\n";     
    os << "</MainAudioEncodeType>\r\n";     
#if 0
    os << "<AudioInType>\r\n";     
    os << "<Range>0,1</Range>\r\n";     
    os << "</AudioInType>\r\n";     
    os << "<AudioInVolume>\r\n";     
    os << "<Min>0</Min>\r\n";     
    os << "<Max>100</Max>\r\n";     
    os << "</AudioInVolume>\r\n";     
#endif
    os << "</ChannelEntry>\r\n";     
    os << "</ChannelList>\r\n";     
    os << "</Audio>\r\n";     
    os << "<VoiceTalk>\r\n";     
    os << "<ChannelList>\r\n";     
    os << "<ChannelEntry>\r\n";     
    os << "<ChannelNumber>1</ChannelNumber>\r\n";     
    os << "<VoiceTalkEncodeType>\r\n";     
    os << "<Range>1,2,6</Range>\r\n";     
    os << "</VoiceTalkEncodeType>\r\n";     
    os << "<VoiceTalkInType>\r\n";     
    os << "<Range>0,1</Range>\r\n";     
    os << "</VoiceTalkInType>\r\n";     
    os << "</ChannelEntry>\r\n";     
    os << "</ChannelList>\r\n";     
    os << "</VoiceTalk>\r\n";     
    os << "</AudioCompressInfo>\r\n";     
    os << "<VideoCompressInfo>\r\n";     
    os << "<ChannelList>\r\n";     
    os << "<ChannelEntry>\r\n";     
    os << "<ChannelNumber>1</ChannelNumber>\r\n";     
    os << "<MainChannel>\r\n";     
    os << "<VideoEncodeType>\r\n";     
    os << "<Range>1,10</Range>\r\n";     
    os << "</VideoEncodeType>\r\n";     
    os << "<VideoEncodeEfficiency>\r\n";     
    os << "<Range>1</Range>\r\n";     
    os << "<supportEncodeType opt=\"1\"/>\r\n";     
    os << "</VideoEncodeEfficiency>\r\n";     
    os << "<VideoResolutionList>\r\n";     

	 
    if(KeyParam.SensorType ==  SENSOR_OV4689_4M/*DeviceID >= IP_CAMERA_IR_OV4689_4M*/)
    {
    	AppSensorOV4689(pBuffer, buf_sz, dataLen, 0);
    }
    else if(KeyParam.SensorType ==  SENSOR_IMX178_5M/*DeviceID >= IP_CAMERA_IR_IMX178_5M*/)
    {
    	AppSensorOV4689(pBuffer, buf_sz, dataLen, 0);
        os << "<VideoResolutionEntry>\r\n";         
        os << "<Index>28</Index>\r\n";         
        os << "<Name>2560*1920</Name>\r\n";         
        os << "<Resolution>2560*1920</Resolution>\r\n";         
        os << "<VideoFrameRate>0,1,2,3,4,5,6,7,8,9,10,11,14,12,15,13,16,17,18</VideoFrameRate>\r\n";         
        os << "<VideoFrameRateN>0,1,2,3,4,5,6,7,8,9,10,11,14,12,15,13,16,17,18</VideoFrameRateN>\r\n";         
        os << "<VideoBitrate>\r\n";         
        os << "<Min>32</Min>\r\n";         
        os << "<Max>16384</Max>\r\n";         
        os << "</VideoBitrate>\r\n";         
        os << "</VideoResolutionEntry>\r\n";         
    }
	else if(KeyParam.SensorType ==  SENSOR_OV12895_8M)
	{
		AppSensorOV12895(pBuffer, buf_sz, dataLen, 0);
	}
	else if(KeyParam.SensorType ==  SENSOR_IMX274)
	{
		AppSensorIMX274(pBuffer, buf_sz, dataLen, 0);
	}
	else if(KeyParam.SensorType == SENSOR_IMX326_5M ||\
			KeyParam.SensorType == SENSOR_OV5658_5M ||\
			KeyParam.SensorType == SENSOR_SC5035_5M ||\
			KeyParam.SensorType == SENSOR_SC5235    ||\
			KeyParam.SensorType == SENSOR_IMX335)
	{
		AppSensorOV5658(pBuffer, buf_sz, dataLen, 0);
	}
	else if(KeyParam.SensorType ==  SENSOR_IMX290 ||\
			KeyParam.SensorType ==  SENSOR_IMX323 ||\
			KeyParam.SensorType ==  SENSOR_SC2235_2M ||\
			KeyParam.SensorType ==  SENSOR_IMX307_2M)
	{
		AppSensorIMX290(pBuffer, buf_sz, dataLen, 0);
	}
	else if(KeyParam.SensorType ==  SENSOR_IMX123||\
			KeyParam.SensorType ==  SENSOR_AR0330_3M)
	{
		AppSensorAR0330(pBuffer, buf_sz, dataLen, 0);
	}
	else if(KeyParam.SensorType ==  SENSOR_IMX226_9M)
	{
		AppSensorIMX226_9M(pBuffer, buf_sz, dataLen, 0);
	}
	else
	{
		AppSensorOV4689(pBuffer, buf_sz, dataLen, 0);
	}

    os << "</VideoResolutionList>\r\n";     
    os << "<IntervalBPFrame>\r\n";     
    os << "<Range>2</Range>\r\n";     
    os << "</IntervalBPFrame>\r\n";     
    os << "<EFrame>0</EFrame>\r\n";     
    os << "</MainChannel>\r\n";     
    os << "<SubChannelList>\r\n";     
    os << "<SubChannelEntry>\r\n";    
    os << "<index>1</index>\r\n";     
    os << "<VideoEncodeType>\r\n";     
    os << "<Range>1,10</Range>\r\n";     
    os << "</VideoEncodeType>\r\n";     
    os << "<VideoEncodeEfficiency>\r\n";     
    os << "<Range>1</Range>\r\n";     
    os << "<supportEncodeType opt=\"1\"/>\r\n";     
    os << "</VideoEncodeEfficiency>\r\n";     
    os << "<VideoResolutionList>\r\n";     

	 
    if(KeyParam.SensorType ==  SENSOR_OV4689_4M/*DeviceID >= IP_CAMERA_IR_OV4689_4M*/)
    {
    	AppSensorOV4689(pBuffer, buf_sz, dataLen, 1);
    }
	else if(KeyParam.SensorType ==  SENSOR_OV12895_8M)
	{
		AppSensorOV12895(pBuffer, buf_sz, dataLen, 1);
	}
	else if(KeyParam.SensorType ==  SENSOR_IMX274)
	{
		AppSensorIMX274(pBuffer, buf_sz, dataLen, 1);
	}
	else if(KeyParam.SensorType == SENSOR_IMX326_5M ||\
			KeyParam.SensorType == SENSOR_OV5658_5M ||\
			KeyParam.SensorType == SENSOR_SC5035_5M	||\
			KeyParam.SensorType == SENSOR_SC5235    ||\
			KeyParam.SensorType == SENSOR_IMX335)
	{
		AppSensorOV5658(pBuffer, buf_sz, dataLen, 1);
	}
	else if(KeyParam.SensorType ==  SENSOR_IMX290 ||\
			KeyParam.SensorType ==  SENSOR_IMX323 ||\
			KeyParam.SensorType ==  SENSOR_SC2235_2M ||\
			KeyParam.SensorType ==  SENSOR_IMX307_2M)
	{
		AppSensorIMX290(pBuffer, buf_sz, dataLen, 1);
	}
	else if(KeyParam.SensorType ==  SENSOR_IMX123||\
			KeyParam.SensorType ==  SENSOR_AR0330_3M)
	{
		AppSensorAR0330(pBuffer, buf_sz, dataLen, 1);
	}
	else if(KeyParam.SensorType ==  SENSOR_IMX226_9M)
	{
		AppSensorIMX226_9M(pBuffer, buf_sz, dataLen, 1);
	}
	else
	{
		AppSensorOV4689(pBuffer, buf_sz, dataLen, 1);
	}

    os << "</VideoResolutionList>\r\n";     
    os << "<IntervalBPFrame>\r\n";     
    os << "<Range>2</Range>\r\n";     
    os << "</IntervalBPFrame>\r\n";     
    os << "<EFrame>0</EFrame>\r\n";     
    os << "</SubChannelEntry>\r\n";     
    os << "</SubChannelList>\r\n";     
    os << "</ChannelEntry>\r\n";     
    os << "</ChannelList>\r\n";     
    os << "</VideoCompressInfo>\r\n";     
    os << "</AudioVideoCompressInfo>\r\n";     
	rs_sprintf_s(pBuffer, buf_sz, "%s", os.str().c_str());
	dataLen = os.str().size();
    return 0;
}

int app_get_camerapara_api(char*& pBuffer, int buf_sz, int& dataLen) 
{
	DEBUG("OK");
	std::ostringstream os;
    os << "<CAMERAPARA version=\"2.0\">\r\n";     
    os << "<ChannelList>\r\n";     
    os << "<ChannelEntry>\r\n";     
    os << "<ChannelNumber>1</ChannelNumber>\r\n";     
    os << "<PowerLineFrequencyMode>\r\n";     
    os << "<Range>0,1</Range>\r\n";     
    os << "</PowerLineFrequencyMode>\r\n";     
    os << "<WhiteBalance>\r\n";     
    os << "<WhiteBalanceMode>\r\n";     
    os << "<Range>0,1,2,14,4,5,6</Range>\r\n";     
    os << "<Default>2</Default>\r\n";     
    os << "</WhiteBalanceMode>\r\n";     
    os << "<WhiteBalanceModeRGain>\r\n";     
    os << "<Min>0</Min>\r\n";     
    os << "<Max>255</Max>\r\n";     
    os << "<Default>50</Default>\r\n";     
    os << "</WhiteBalanceModeRGain>\r\n";     
    os << "<WhiteBalanceModeBGain>\r\n";     
    os << "<Min>0</Min>\r\n";     
    os << "<Max>255</Max>\r\n";     
    os << "<Default>50</Default>\r\n";     
    os << "</WhiteBalanceModeBGain>\r\n";     
    os << "</WhiteBalance>\r\n";     
    os << "<BrightnessLevel>\r\n";     
    os << "<Min>0</Min>\r\n";     
    os << "<Max>100</Max>\r\n";     
    os << "<Default>50</Default>\r\n";     
    os << "</BrightnessLevel>\r\n";     
    os << "<ContrastLevel>\r\n";     
    os << "<Min>0</Min>\r\n";     
    os << "<Max>100</Max>\r\n";     
    os << "<Default>50</Default>\r\n";     
    os << "</ContrastLevel>\r\n";     
    os << "<SharpnessLevel>\r\n";     
    os << "<Min>0</Min>\r\n";     
    os << "<Max>100</Max>\r\n";     
    os << "<Default>50</Default>\r\n";     
    os << "</SharpnessLevel>\r\n";     
    os << "<SaturationLevel>\r\n";     
    os << "<Min>0</Min>\r\n";     
    os << "<Max>100</Max>\r\n";     
    os << "<Default>50</Default>\r\n";     
    os << "</SaturationLevel>\r\n";     
    os << "<WDR>\r\n";     
    os << "<WDREnabled>\r\n";     
    os << "<Range>0,1</Range>\r\n";     
    os << "<Default>0</Default>\r\n";     
    os << "</WDREnabled>\r\n";     
    os << "<WDRLevel1>\r\n";     
    os << "<Min>0</Min>\r\n";     
    os << "<Max>15</Max>\r\n";     
    os << "<Default>0</Default>\r\n";     
    os << "</WDRLevel1>\r\n";     
    os << "</WDR>\r\n";     
    os << "<DayNightFilter>\r\n";     
    os << "<DayNightFilterType>\r\n";     
    os << "<Range>0,1,2</Range>\r\n";     
    os << "<Default>2</Default>\r\n";     
    os << "</DayNightFilterType>\r\n";     
    os << "<SwitchSchedule>\r\n";     
    os << "<NightToDayFilterLevel>\r\n";     
    os << "<Range>0,1,2,3,4,5,6,7</Range>\r\n";     
    os << "<Default>4</Default>\r\n";     
    os << "</NightToDayFilterLevel>\r\n";     
    os << "</SwitchSchedule>\r\n";     
    os << "</DayNightFilter>\r\n";     
    os << "<Backlight>\r\n";     
    os << "<BacklightMode>\r\n";     
    os << "<Range>0,10</Range>\r\n";     
    os << "<Default>0</Default>\r\n";     
    os << "</BacklightMode>\r\n";     
    os << "</Backlight>\r\n";     
    os << "<WhiteBalanceandBacklight>\r\n";     
    os << "<enabled>true</enabled>\r\n";     
    os << "</WhiteBalanceandBacklight>\r\n";     
    os << "<LowLightLimit>\r\n";     
    os << "<LowLightLimitEnabled>\r\n";     
    os << "<Range>0,1</Range>\r\n";     
    os << "<Default>0</Default>\r\n";     
    os << "</LowLightLimitEnabled>\r\n";     
    os << "<LowLightLimitLevel>\r\n";     
    os << "<Range>1,2,3,4,5</Range>\r\n";     
    os << "<Default>1</Default>\r\n";     
    os << "</LowLightLimitLevel>\r\n";     
    os << "</LowLightLimit>\r\n";     
    os << "<InitializeLensSupport>\r\n";     
    os << "<Range>0,1</Range>\r\n";     
    os << "<Default>0</Default>\r\n";     
    os << "</InitializeLensSupport>\r\n";     
    os << "<Mirror>\r\n";     
    os << "<Range>0,1,2,3</Range>\r\n";     
    os << "<Default>0</Default>\r\n";     
    os << "</Mirror>\r\n";     
    os << "<LOCALOUTPUT>\r\n";     
    os << "<Range>0,1</Range>\r\n";     
    os << "<Default>1</Default>\r\n";     
    os << "</LOCALOUTPUT>\r\n";     
    os << "<DigitalNoiseReduction>\r\n";     
    os << "<DigitalNoiseReductionEnable>\r\n";     
    os << "<Range>0,1</Range>\r\n";     
    os << "<Default>0</Default>\r\n";     
    os << "</DigitalNoiseReductionEnable>\r\n";     
    os << "<DigitalNoiseReductionLevel>\r\n";     
    os << "<Min>0</Min>\r\n";     
    os << "<Max>100</Max>\r\n";     
    os << "<Default>50</Default>\r\n";     
    os << "</DigitalNoiseReductionLevel>\r\n";     
    os << "</DigitalNoiseReduction>\r\n";     
    os << "</ChannelEntry>\r\n";     
    os << "</ChannelList>\r\n";     
    os << "</CAMERAPARA>\r\n";     
	rs_sprintf_s(pBuffer, buf_sz, "%s", os.str().c_str());
	dataLen = os.str().size();
    return 0;
}

int app_get_serialability_api(char*& pBuffer, int buf_sz, int& dataLen) 
{
	DEBUG("OK");
	std::ostringstream os;
    os << "<SerialAbility version=\"2.0\">\r\n";     
    os << "<RS232>\r\n";     
    os << "<RS232Num>1</RS232Num>\r\n";     
    os << "<RS232Entry>\r\n";     
    os << "<baudRate opt=\"2400,4800,9600,19200,38400,57600,76800,115.2k\"/>\r\n";     
    os << "<dataBit opt=\"5,6,7,8\"/>\r\n";     
    os << "<stopBit opt=\"1,2\"/>\r\n";     
    os << "<parity opt=\"none,odd,even\"/>\r\n";     
    os << "<flowcontrol opt=\"none,soft\"/>\r\n";     
    os << "<workMode opt=\"transparentChan,console\"/>\r\n";     
    os << "</RS232Entry>\r\n";     
    os << "</RS232>\r\n";     
    os << "<RS485>\r\n";     
    os << "<RS485Num>1</RS485Num>\r\n";     
    os << "<RS485Entry>\r\n";     
    os << "<baudRate opt=\"1200,2400,4800,9600,19200,38400,57600,76800,115.2k\"/>\r\n";     
    os << "<dataBit opt=\"5,6,7,8\"/>\r\n";     
    os << "<stopBit opt=\"1,2\"/>\r\n";     
    os << "<parity opt=\"none,odd,even\"/>\r\n";     
    os << "<flowcontrol opt=\"none,soft,hard\"/>\r\n";     
    os << "<decoderAddress min=\"0\" max=\"255\"/>\r\n";     
    os << "</RS485Entry>\r\n";     
    os << "</RS485>\r\n";     
    os << "</SerialAbility>\r\n";     
	rs_sprintf_s(pBuffer, buf_sz, "%s", os.str().c_str());
	dataLen = os.str().size();
    return 0;
}

int app_get_netappability_api(char*& pBuffer, int buf_sz, int& dataLen) 
{
	DEBUG("OK");
	std::ostringstream os;
    os << "<NetAppAbility version=\"2.0\">\r\n";     
    os << "<NTP>\r\n";     
    os << "<intervalUnit>minute</intervalUnit>\r\n";     
    os << "</NTP>\r\n";     
    os << "<Net>\r\n";     
    os << "<NetworkInterface>\r\n";     
    os << "<networkInterfaceNum>1</networkInterfaceNum>\r\n";     
    os << "<NetworkInterfaceEntry>\r\n";     
    os << "<id>1</id>\r\n";     
    os << "<type opt=\"10Mbase-T,10MBase-T-full,100MBase-TX,100M-full,10M/100M/1000M-adapt\"/>\r\n";     
    os << "<MTU min=\"500\" max=\"1500\"/>\r\n";     
    os << "</NetworkInterfaceEntry>\r\n";     
    os << "</NetworkInterface>\r\n";     
    os << "<multicastIpAddr opt=\"IPV4,IPV6\"/>\r\n";     
    os << "<IPv6Address>\r\n";     
    os << "<IPv6List>\r\n";     
    os << "<enabled>true</enabled>\r\n";     
    os << "</IPv6List>\r\n";     
    os << "<IPv6Mode opt=\"routerAdvertisement,DHCP,manual\"/>\r\n";     
    os << "</IPv6Address>\r\n";     
    os << "<DHCPandPPPoE>\r\n";     
    os << "<enabled>true</enabled>\r\n";     
    os << "</DHCPandPPPoE>\r\n";     
    os << "</Net>\r\n";     
    os << "<Email>\r\n";     
    os << "<receiverNum>3</receiverNum>\r\n";     
    os << "</Email>\r\n";     
    os << "<UPNP>\r\n";     
    os << "<NATType opt=\"manual,auto\"/>\r\n";     
    os << "<friendNameLen min=\"1\" max=\"64\"/>\r\n";     
    os << "<serverPort>\r\n";     
    os << "<enabled>true</enabled>\r\n";     
    os << "</serverPort>\r\n";     
    os << "<HTTPPort>\r\n";     
    os << "<enabled>true</enabled>\r\n";     
    os << "</HTTPPort>\r\n";     
    os << "<RTSPPort>\r\n";     
    os << "<enabled>true</enabled>\r\n";     
    os << "</RTSPPort>\r\n";     
    os << "</UPNP>\r\n";     
    os << "<IPAddrFilter>\r\n";     
    os << "<IPAddrType opt=\"IPV4\"/>\r\n";     
    os << "<filterType opt=\"forbid,permit\"/>\r\n";     
    os << "</IPAddrFilter>\r\n";     
    os << "<FTP>\r\n";     
    os << "<AnonyFTP>\r\n";     
    os << "<enabled>true</enabled>\r\n";     
    os << "</AnonyFTP>\r\n";     
    os << "<dirLevel opt=\"rootDir,topDir,subDir\"/>\r\n";     
    os << "<topDirMode opt=\"deviceName,deviceNO,deviceIP\"/>\r\n";     
    os << "<subDirMode opt=\"chanName,chanNO\"/>\r\n";     
    os << "</FTP>\r\n";     
    os << "<QoS>\r\n";     
    os << "<manageDscp>\r\n";     
    os << "<Min>0</Min>\r\n";     
    os << "<Max>63</Max>\r\n";     
    os << "</manageDscp>\r\n";     
    os << "<alarmDscp>\r\n";     
    os << "<Min>0</Min>\r\n";     
    os << "<Max>63</Max>\r\n";     
    os << "</alarmDscp>\r\n";     
    os << "<videoDscp>\r\n";     
    os << "<Min>0</Min>\r\n";     
    os << "<Max>63</Max>\r\n";     
    os << "</videoDscp>\r\n";     
    os << "<audioDscp>\r\n";     
    os << "<Min>0</Min>\r\n";     
    os << "<Max>63</Max>\r\n";     
    os << "</audioDscp>\r\n";     
    os << "<flagType opt=\"videoAudio\"/>\r\n";     
    os << "</QoS>\r\n";     
    os << "</NetAppAbility>\r\n";     
	rs_sprintf_s(pBuffer, buf_sz, "%s", os.str().c_str());
	dataLen = os.str().size();
    return 0;
}

int app_get_recordability_api(char*& pBuffer, int buf_sz, int& dataLen) 
{
	DEBUG("OK");
    std::ostringstream os;    
    os << "<RecordAbility version=\"2.0\">\r\n";     
    os << "<RecordScheduleNum>8</RecordScheduleNum>\r\n";     
    os << "<sceneChangeDetectionRecord>true</sceneChangeDetectionRecord>\r\n";     
    os << "</RecordAbility>\r\n";     
	rs_sprintf_s(pBuffer, buf_sz, "%s", os.str().c_str());
	dataLen = os.str().size();
    return 0;
}

int app_get_userability_api(char*& pBuffer, int buf_sz, int& dataLen) 
{
	DEBUG("OK");
    std::ostringstream os;
    os << "<UserAbility version=\"2.0\">\r\n";     
    os << "<userNum>32</userNum>\r\n";     
    os << "<userNameLength min=\"1\" max=\"32\"/>\r\n";     
    os << "<userPasswordLength min=\"1\" max=\"16\"/>\r\n";     
    os << "<RemotePermission>\r\n";     
    os << "<permissionType type=\"admin\" opt=\"preview,alarmOutOrUpload,record,playback,parameterConfig,logOrStateCheck,restartOrShutdown,upgrade,voiceTalk,PTZControl,contorlLocalOut,transParentChannel\"/>\r\n";
    os << "</RemotePermission>\r\n";     
    os << "<RemotePermission>\r\n";     
    os << "<permissionType type=\"viewer\" opt=\"preview,playback,logOrStateCheck\"/>\r\n";     
    os << "</RemotePermission>\r\n";     
    os << "<RemotePermission>\r\n";     
    os << "<permissionType type=\"operator\" opt=\"preview,alarmOutOrUpload,record,playback,parameterConfig,logOrStateCheck,restartOrShutdown,upgrade,voiceTalk,PTZControl,contorlLocalOut,transParentChannel\"/>\r\n";
    os << "</RemotePermission>\r\n";     
    os << "<UserNet>\r\n";     
    os << "<IPV4Address>true</IPV4Address>\r\n";     
    os << "<IPV6Address>true</IPV6Address>\r\n";     
    os << "<MACAddress>true</MACAddress>\r\n";     
    os << "</UserNet>\r\n";     
    os << "<ViewerDefaultPermission>\r\n";     
    os << "<RemotePermission>\r\n";     
    os << "<permissionType opt=\"preview\"/>\r\n";     
    os << "</RemotePermission>\r\n";     
    os << "</ViewerDefaultPermission>\r\n";     
    os << "<OperatorDefaultPermission>\r\n";     
    os << "<RemotePermission>\r\n";     
    os << "<permissionType opt=\"preview,record,playback,logOrStateCheck,voiceTalk,PTZControl\"/>\r\n";     
    os << "</RemotePermission>\r\n";     
    os << "</OperatorDefaultPermission>\r\n";     
    os << "</UserAbility>\r\n";     
	rs_sprintf_s(pBuffer, buf_sz, "%s", os.str().c_str());
	dataLen = os.str().size();
    return 0;
}

int app_get_jpegcaptureability_api(char*& pBuffer, int buf_sz, int& dataLen) 
{
	DEBUG("OK");
    std::ostringstream os;
    os << "<JpegCaptureAbility version=\"2.0\">\r\n";     
    os << "<channelNO>1</channelNO>\r\n";     
    os << "<ManualCapture>\r\n";     
    os << "<ResolutionEntry>\r\n";     
    os << "<resolutionName>720P</resolutionName>\r\n";     
    os << "<index>5</index>\r\n";     
    os << "</ResolutionEntry>\r\n";     
    os << "</ManualCapture>\r\n";     
    os << "<SchedCapture>\r\n";     
    os << "<TimingCap>\r\n";     
    os << "<ResolutionEntry>\r\n";     
    os << "<resolutionName>720P</resolutionName>\r\n";     
    os << "<index>5</index>\r\n";     
    os << "</ResolutionEntry>\r\n";     
    os << "<intervalUnit>ms</intervalUnit>\r\n";     
    os << "<interval min=\"1000\" max=\"604800000\" opt=\"0\"/>\r\n";     
    os << "</TimingCap>\r\n";     
    os << "<EventCap>\r\n";     
    os << "<eventType opt=\"motion\"/>\r\n";     
    os << "<ResolutionEntry>\r\n";     
    os << "<resolutionName>720P</resolutionName>\r\n";     
    os << "<index>5</index>\r\n";     
    os << "</ResolutionEntry>\r\n";     
    os << "<intervalUnit>ms</intervalUnit>\r\n";     
    os << "<interval min=\"1000\" max=\"65535\" opt=\"0\"/>\r\n";     
    os << "<capTimes min=\"1\" max=\"120\"/>\r\n";     
    os << "<eventCapChan opt=\"1\"/>\r\n";     
    os << "<alarmInCapChan opt=\"1\"/>\r\n";     
    os << "</EventCap>\r\n";     
    os << "</SchedCapture>\r\n";     
    os << "</JpegCaptureAbility>\r\n";     
	rs_sprintf_s(pBuffer, buf_sz, "%s", os.str().c_str());
	dataLen = os.str().size();
    return 0;
}

int app_get_inter_cameraparamcfg_api(LPINTER_CAMERAPARAMCFG info) 
{
	DEBUG("OK");
    INTER_CAMERAPARAMCFG& interCameraParamCfg = *info;

    interCameraParamCfg.dwSize = htonl(sizeof(INTER_CAMERAPARAMCFG));
    interCameraParamCfg.struVideoEffect.byBrightnessLevel = 50;
    interCameraParamCfg.struVideoEffect.byContrastLevel = 50;
    interCameraParamCfg.struVideoEffect.byHueLevel = 50;
    interCameraParamCfg.struVideoEffect.bySaturationLevel = 50;
    interCameraParamCfg.struVideoEffect.bySharpnessLevel = 50;

    return 0;
}

int app_get_inter_ipparacfg_v31_api(LPINTER_IPPARACFG_V31 info) {
	DEBUG("OK");
	INTER_IPPARACFG_V31& interIpparacfgV31 = *info;
	MainThread* pMainThread = MainThread::Instance();
	IpcSysJsonPara::UserParam_t userParam[MAX_USER_NUM];
	IpcSysJsonPara::NetGeneralParam_t netGeneralParam;
	RSNet_NetworkBaseSet_t rsNetBaseSet;
	RS_S32 ChannelNo = 0;
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, userParam);
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, netGeneralParam);
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_NETBASIC_RS, &rsNetBaseSet, GET, sizeof(rsNetBaseSet), ChannelNo);
#if 1
	interIpparacfgV31.dwSize = htonl(sizeof(LPINTER_IPPARACFG_V31));
	interIpparacfgV31.struIPDevInfo[0].byEnable = 1;
	interIpparacfgV31.struIPDevInfo[0].byProType = 0;
	interIpparacfgV31.struIPDevInfo[0].byEnableQuickAdd = 1;
	rs_memcpy_s(interIpparacfgV31.struIPDevInfo[0].sUserName, sizeof(interIpparacfgV31.struIPDevInfo[0].sUserName), userParam[0].UserName, sizeof(interIpparacfgV31.struIPDevInfo[0].sUserName));
	rs_memcpy_s(interIpparacfgV31.struIPDevInfo[0].sPassWORD, sizeof(interIpparacfgV31.struIPDevInfo[0].sPassWORD), userParam[0].Password, sizeof(interIpparacfgV31.struIPDevInfo[0].sPassWORD));
	rs_memcpy_s(interIpparacfgV31.struIPDevInfo[0].byDomain, sizeof(interIpparacfgV31.struIPDevInfo[0].byDomain), netGeneralParam.Dns1, sizeof(netGeneralParam.Dns1));
	in_addr_ struIP;
	struIP.s_net 	= rsNetBaseSet.IPAddr[0];
	struIP.s_host 	= rsNetBaseSet.IPAddr[1];
	struIP.s_lh 	= rsNetBaseSet.IPAddr[2];
	struIP.s_impno 	= rsNetBaseSet.IPAddr[3];
	((in_addr_*)(&interIpparacfgV31.struIPDevInfo[0].struIP.v4))->s_addr = htonl(struIP.s_addr);
	interIpparacfgV31.struIPDevInfo[0].wDVRPort = htonl(rsNetBaseSet.Port);
		
	SET_BIT_BYTE(interIpparacfgV31.byAnalogChanEnable, 0);
	SET_BIT_BYTE(interIpparacfgV31.byAnalogChanEnable, 1);
	DEBUG("AnalogChanEnable:%x", interIpparacfgV31.byAnalogChanEnable[0]);

	interIpparacfgV31.struIPChanInfo[0].byEnable = 1;
	interIpparacfgV31.struIPChanInfo[0].byIPID = 1;
	interIpparacfgV31.struIPChanInfo[0].byChannel = 1;
#endif

	return 0;
}

int app_get_inter_ntppara_api(LPINTER_NTPPARA info) {
	DEBUG("OK");
    INTER_NTPPARA& interNtpPara = *info;
    rs_strcpy_s((char *)interNtpPara.sNTPServer, sizeof(interNtpPara.sNTPServer), "time.window.com");
    interNtpPara.wNtpPort = htons(123);
    interNtpPara.cTimeDifferenceH = 0;
    interNtpPara.cTimeDifferenceM = 0;
    return 0;
}

int app_set_inter_ntppara_api(const LPINTER_NTPPARA info) {
	DEBUG("OK");
    return -1;
}

int app_get_inter_zoneanddst_api(LPINTER_ZONEANDDST info) {
	DEBUG("OK");
    INTER_ZONEANDDST& interZoneAndDst = *info;
    interZoneAndDst.dwSize = htonl(sizeof(interZoneAndDst));

    interZoneAndDst.dwEnableDST = htonl(0);
    interZoneAndDst.byDSTBias = 60;
    interZoneAndDst.struBeginPoint.dwMonth = htonl(3);
    interZoneAndDst.struBeginPoint.dwHour = htonl(2);
    interZoneAndDst.struEndPoint.dwMonth = htonl(9);
    interZoneAndDst.struEndPoint.dwWeekNo = htonl(4);
    interZoneAndDst.struEndPoint.dwHour = htonl(2);
    return 0;
}

int app_set_inter_zoneanddst_api(const LPINTER_ZONEANDDST info) {
	DEBUG("OK");
    return -1;
}

int app_get_inter_network_bonding_api(LPINTER_NETWORK_BONDING info) {
	DEBUG("OK");
    INTER_NETWORK_BONDING& interNetworkBonding = *info;
    interNetworkBonding.dwSize = htonl(sizeof(interNetworkBonding));

    return 0;
}

int app_get_inter_netcfg_api(LPINTER_NETCFG info) {
	DEBUG("OK");
	MainThread* pMainThread = MainThread::Instance();
	RSNet_NetworkBaseSet_t rsNetBaseSet;
	RS_S32 ChannelNo = 0;
	//const IpcSysJsonPara::KeyParam_t* pKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
	const IpcSysJsonPara::KeyParam_t* pKeyParam = NULL;
	GetStructPtrM(pKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_NETBASIC_RS, &rsNetBaseSet, GET, sizeof(rsNetBaseSet), ChannelNo);

	in_addr_ DVRIP;
	DVRIP.s_net 	= rsNetBaseSet.IPAddr[0];
	DVRIP.s_host 	= rsNetBaseSet.IPAddr[1];
	DVRIP.s_lh 	= rsNetBaseSet.IPAddr[2];
	DVRIP.s_impno = rsNetBaseSet.IPAddr[3];

	in_addr_ struDVRIPMask;
	struDVRIPMask.s_net 	= rsNetBaseSet.NetMask[0];
	struDVRIPMask.s_host 	= rsNetBaseSet.NetMask[1];
	struDVRIPMask.s_lh 		= rsNetBaseSet.NetMask[2];
	struDVRIPMask.s_impno 	= rsNetBaseSet.NetMask[3];

	in_addr_ struGatewayIpAddr;
	struGatewayIpAddr.s_net 		= rsNetBaseSet.GateWay[0];
	struGatewayIpAddr.s_host 	= rsNetBaseSet.GateWay[1];
	struGatewayIpAddr.s_lh 		= rsNetBaseSet.GateWay[2];
	struGatewayIpAddr.s_impno 	= rsNetBaseSet.GateWay[3];

	INTER_NETCFG& interNetCfg = *info;
	interNetCfg.dwSize = htonl(sizeof(interNetCfg));
	interNetCfg.struEtherNet[0].dwDVRIP = htonl(DVRIP.s_addr);
	interNetCfg.struEtherNet[0].dwDVRIPMask = htonl(struDVRIPMask.s_addr);
	interNetCfg.struEtherNet[0].dwNetInterface = htonl(5);
	#if 0
	interNetCfg.struEtherNet[0].wDVRPort = htons(s_CommandPort);
	rs_memcpy_s(interNetCfg.struEtherNet[0].byMACAddr, s_MAC, MACADDR_LEN);
	interNetCfg.wHttpPort = htons(s_HttpPort);
	#endif
	interNetCfg.struEtherNet[0].wDVRPort = htons(rsNetBaseSet.MobilePort);
	rs_memcpy_s(interNetCfg.struEtherNet[0].byMACAddr, sizeof(interNetCfg.struEtherNet[0].byMACAddr), pKeyParam->MacAddr, MACADDR_LEN);	
	interNetCfg.wHttpPort = htons(rsNetBaseSet.WebPort);
	
	interNetCfg.dwGatewayIP = htonl(struGatewayIpAddr.s_addr);
	return 0;
}

int app_set_inter_netcfg_api(const LPINTER_NETCFG info) {
	DEBUG("OK");
    //INTER_NETCFG& interNetCfg = *info;
    return -1;
}

int app_get_inter_netcfg_v30_api(LPINTER_NETCFG_V30 info) {
	DEBUG("OK");
	MainThread* pMainThread = MainThread::Instance();
	RSNet_NetworkBaseSet_t rsNetBaseSet;
	RS_S32 ChannelNo = 0;

	//const IpcSysJsonPara::KeyParam_t* pKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
	const IpcSysJsonPara::KeyParam_t* pKeyParam = NULL;
	GetStructPtrM(pKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_NETBASIC_RS, &rsNetBaseSet, GET, sizeof(rsNetBaseSet), ChannelNo);

	in_addr_ DVRIP;
	DVRIP.s_net 	= rsNetBaseSet.IPAddr[0];
	DVRIP.s_host 	= rsNetBaseSet.IPAddr[1];
	DVRIP.s_lh 	= rsNetBaseSet.IPAddr[2];
	DVRIP.s_impno = rsNetBaseSet.IPAddr[3];

	in_addr_ struDVRIPMask;
	struDVRIPMask.s_net 	= rsNetBaseSet.NetMask[0];
	struDVRIPMask.s_host 	= rsNetBaseSet.NetMask[1];
	struDVRIPMask.s_lh 		= rsNetBaseSet.NetMask[2];
	struDVRIPMask.s_impno 	= rsNetBaseSet.NetMask[3];

	in_addr_ struGatewayIpAddr;
	struGatewayIpAddr.s_net 		= rsNetBaseSet.GateWay[0];
	struGatewayIpAddr.s_host 	= rsNetBaseSet.GateWay[1];
	struGatewayIpAddr.s_lh 		= rsNetBaseSet.GateWay[2];
	struGatewayIpAddr.s_impno 	= rsNetBaseSet.GateWay[3];

	INTER_NETCFG_V30& interNetCfgV30 = *info;
	interNetCfgV30.dwSize = htonl(sizeof(interNetCfgV30));
	((in_addr_*)(&interNetCfgV30.struEtherNet[0].DVRIP.v4))->s_addr = htonl(DVRIP.s_addr);
	((in_addr_*)(&interNetCfgV30.struEtherNet[0].struDVRIPMask.v4))->s_addr = htonl(struDVRIPMask.s_addr);
	interNetCfgV30.struEtherNet[0].dwNetInterface = htonl(5);
	interNetCfgV30.struEtherNet[0].wDVRPort = htons(rsNetBaseSet.MobilePort);
	interNetCfgV30.struEtherNet[0].wMTU = htons(1500);
	rs_memcpy_s(interNetCfgV30.struEtherNet[0].byMACAddr, sizeof(interNetCfgV30.struEtherNet[0].byMACAddr), pKeyParam->MacAddr, MACADDR_LEN);
	((in_addr_*)(&interNetCfgV30.struDnsServer1IpAddr.v4))->s_addr = 0;
	((in_addr_*)(&interNetCfgV30.struDnsServer2IpAddr.v4))->s_addr = 0;
	interNetCfgV30.wIpResolverPort = htons(0);
	interNetCfgV30.wHttpPortNo = htons(rsNetBaseSet.WebPort);
	
	((in_addr_*)(&interNetCfgV30.struGatewayIpAddr.v4))->s_addr = htonl(struGatewayIpAddr.s_addr);
	return 0;
}

int app_set_inter_netcfg_v30_api(const LPINTER_NETCFG_V30 info) {
	#if 1
	DEBUG("OK");
	INTER_NETCFG_V30& interNetCfgV30 = *info;
	MainThread* pMainThread = MainThread::Instance();
	RSNet_NetworkBaseSet_t rsNetBaseSet;
	RS_S32 ChannelNo = 0;
	//DWORD IPAddr = ntohl(interNetCfgV30.struEtherNet[0].DVRIP.v4.s_addr);
	//DWORD NetMask = ntohl(interNetCfgV30.struEtherNet[0].struDVRIPMask.v4.s_addr);
	//DWORD GateWay = ntohl(interNetCfgV30.struGatewayIpAddr.v4.s_addr);
	DWORD IPAddr = ntohl(((in_addr_*)(&interNetCfgV30.struEtherNet[0].DVRIP.v4))->s_addr);
	DWORD NetMask = ntohl(((in_addr_*)(&interNetCfgV30.struEtherNet[0].struDVRIPMask.v4))->s_addr);
	DWORD GateWay = ntohl(((in_addr_*)(&interNetCfgV30.struGatewayIpAddr.v4))->s_addr);
		
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_NETBASIC_RS, &rsNetBaseSet, GET, sizeof(rsNetBaseSet), ChannelNo);
	rsNetBaseSet.StructSize	 = sizeof(rsNetBaseSet);
	rs_memcpy_s(rsNetBaseSet.IPAddr, sizeof(rsNetBaseSet.IPAddr), &IPAddr, sizeof(rsNetBaseSet.IPAddr));
	rs_memcpy_s(rsNetBaseSet.NetMask, sizeof(rsNetBaseSet.NetMask), &NetMask, sizeof(rsNetBaseSet.NetMask));
	rs_memcpy_s(rsNetBaseSet.GateWay, sizeof(rsNetBaseSet.GateWay), &GateWay, sizeof(rsNetBaseSet.GateWay));
	rsNetBaseSet.MobilePort = ntohs(interNetCfgV30.struEtherNet[0].wDVRPort);
	rsNetBaseSet.WebPort = ntohs(interNetCfgV30.wHttpPortNo);
	#if 0//for debug
	DEBUG("OK, IPAddr: %d.%d.%d.%d", rsNetBaseSet.IPAddr[0], rsNetBaseSet.IPAddr[1], rsNetBaseSet.IPAddr[2], rsNetBaseSet.IPAddr[3]);
	DEBUG("OK, NetMask: %d.%d.%d.%d", rsNetBaseSet.NetMask[0], rsNetBaseSet.NetMask[1], rsNetBaseSet.NetMask[2], rsNetBaseSet.NetMask[3]);
	DEBUG("OK, GateWay: %d.%d.%d.%d", rsNetBaseSet.GateWay[0], rsNetBaseSet.GateWay[1], rsNetBaseSet.GateWay[2], rsNetBaseSet.GateWay[3]);
	DEBUG("OK, MobilePort:%d, WebPort:%d", rsNetBaseSet.MobilePort, rsNetBaseSet.WebPort);
	#endif
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_NETBASIC_RS, &rsNetBaseSet, SET, sizeof(rsNetBaseSet), ChannelNo);
	
	#if 0//for debug
	DEBUG("ManageHost1:%s\n", inet_ntoa(interNetCfgV30.struManageHost1IpAddr.v4));
	DEBUG("ManageHost2:%s\n", inet_ntoa(interNetCfgV30.struManageHost2IpAddr.v4));
	DEBUG("AlarmHost:%s\n", inet_ntoa(interNetCfgV30.struAlarmHostIpAddr.v4));
	DEBUG("Gateway:%s\n", inet_ntoa(interNetCfgV30.struGatewayIpAddr.v4));
	DEBUG("Multicast:%s\n", inet_ntoa(interNetCfgV30.struMulticastIpAddr.v4));
	DEBUG("DVRIP:%s\n", inet_ntoa(interNetCfgV30.struEtherNet[0].DVRIP.v4));
	#endif
	#endif
	return 0;
}

int app_get_inter_rtspcfg_ex_api(LPINTER_RTSPCFG_EX info) {
	DEBUG("OK");
	#if 1
	MainThread* pMainThread = MainThread::Instance();
	RSNet_NetworkBaseSet_t rsNetBaseSet;
	RS_S32 ChannelNo = 0;
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_NETBASIC_RS, &rsNetBaseSet, GET, sizeof(rsNetBaseSet), ChannelNo);
	in_addr_ DVRIP;
	DVRIP.s_net 	= rsNetBaseSet.IPAddr[0];
	DVRIP.s_host 	= rsNetBaseSet.IPAddr[1];
	DVRIP.s_lh 	= rsNetBaseSet.IPAddr[2];
	DVRIP.s_impno = rsNetBaseSet.IPAddr[3];
	//DEBUG("OK, IP: %d.%d.%d.%d", rsNetBaseSet.IPAddr[0], rsNetBaseSet.IPAddr[1], rsNetBaseSet.IPAddr[2], rsNetBaseSet.IPAddr[3]);
	INTER_RTSPCFG_EX& interRtspCfgEx = *info;
	interRtspCfgEx.dwSize = htonl(sizeof(interRtspCfgEx));
	interRtspCfgEx.wPort = htons(554);
	interRtspCfgEx.wPortTmp = htons(554);
	interRtspCfgEx.dwIpAddr = htonl(DVRIP.s_addr);
	interRtspCfgEx.wHttpPort = htons(80);
	interRtspCfgEx.wHttpPortTmp = htons(80);
	#endif
	return 0;
}

int app_dev_reboot_api() {
	DEBUG("OK");
	MainThread* pMainThread = MainThread::Instance();
	DEBUG("ReBoot*[%s]*<%d>*Api to restart\n", __func__, __LINE__);	
	pMainThread->RebootSystem();
	return 0;
}

int app_dvr_restore_api() {
	DEBUG("OK");
    return -1;
}

int app_get_inter_piccfg_v30_api(LPINTER_PICCFG_V30 info, int channel) {
	DEBUG("OK");
	if (channel > MAX_CHN_NUM || channel < 0)
	{
		return -1;
	}
	else
	{
		if (channel != 0)
		{
			channel -= 1;
		}
	}
	INTER_PICCFG_V30& interPicCfgV30 = *info;
	MainThread* pMainThread = MainThread::Instance();
	RSNetNew_SoleLivingset_t rsLiveSet;
	RSNet_SoleVideoCover_t rsCoverSet;
	RSNet_SoleODParam_t rsODSet;
	RSNet_SoleMotionSet_t rsMotionSet;
	//osd
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_LIVE_RS, &rsLiveSet, GET, sizeof(rsLiveSet), channel);
	interPicCfgV30.dwSize = htonl(sizeof(interPicCfgV30));
	rs_strncpy_s((char *)interPicCfgV30.sChanName, sizeof(interPicCfgV30.sChanName), rsLiveSet.ChnName, NAME_LEN);
	interPicCfgV30.dwVideoFormat = htonl(1);
	interPicCfgV30.dwShowChanName = htonl(rsLiveSet.ShowChnNameFlag);
	interPicCfgV30.wShowNameTopLeftX = htons(rsLiveSet.ChnNamePosX);
	interPicCfgV30.wShowNameTopLeftY = htons(rsLiveSet.ChnNamePosY);

	interPicCfgV30.dwShowOsd = htonl(rsLiveSet.ShowDateTimeFlag);
	interPicCfgV30.wOSDTopLeftX = htons(rsLiveSet.DateTimePosX);
	interPicCfgV30.wOSDTopLeftY = htons(rsLiveSet.DateTimePosY);
	interPicCfgV30.byHourOSDType = rsLiveSet.TimeMode;

	#if 1
	interPicCfgV30.byOSDType = 4;
	interPicCfgV30.byDispWeek = 0;
	interPicCfgV30.byOSDAttrib = 3;
	#endif

	#if 0
	//DEBUG("OK, rs ChnName:%s, byte %x %x %x %x %x %x", rsLiveSet.ChnName, rsLiveSet.ChnName[0],
		//rsLiveSet.ChnName[1], rsLiveSet.ChnName[2], rsLiveSet.ChnName[3], rsLiveSet.ChnName[4], rsLiveSet.ChnName[5],rsLiveSet.ChnName[6]);
	DEBUG("OK, sChanName:%s, dwVideoFormat:%d, dwShowChanName:%d, nx:%d, ny:%d", interPicCfgV30.sChanName, ntohl(interPicCfgV30.dwVideoFormat),
		interPicCfgV30.dwShowChanName, interPicCfgV30.wShowNameTopLeftX, interPicCfgV30.wShowNameTopLeftY);
	DEBUG("OK, dwShowOsd:%d, wOSDTopLeftX:%d, wOSDTopLeftY:%d, byOSDType:%d, byDispWeek:%d, byOSDAttrib:%d, byHourOSDType:%d",
		interPicCfgV30.dwShowOsd, interPicCfgV30.wOSDTopLeftX, interPicCfgV30.wOSDTopLeftY, interPicCfgV30.byOSDType,
		interPicCfgV30.byDispWeek, interPicCfgV30.byOSDAttrib, interPicCfgV30.byHourOSDType);
	#endif

	//SHELTER
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_SHELTER_RS, &rsCoverSet, GET, sizeof(rsCoverSet), channel);
	interPicCfgV30.dwEnableHide = htonl(rsCoverSet.VideoCoverSwitch);
	for(int i = 0; i < MAX_SHELTERNUM; i++)
	{
		interPicCfgV30.struShelter[i].wHideAreaTopLeftX = htons(rsCoverSet.VideoCoverArea[i].x);
		interPicCfgV30.struShelter[i].wHideAreaTopLeftY = htons(rsCoverSet.VideoCoverArea[i].y);
		interPicCfgV30.struShelter[i].wHideAreaWidth = htons(rsCoverSet.VideoCoverArea[i].w);
		interPicCfgV30.struShelter[i].wHideAreaHeight = htons(rsCoverSet.VideoCoverArea[i].h);
		#if 0
		DEBUG("OK, i:%d, x:%d, y:%d, w:%d, h:%d", i, rsCoverSet.VideoCoverArea[i].x, 
			rsCoverSet.VideoCoverArea[i].y, rsCoverSet.VideoCoverArea[i].w, rsCoverSet.VideoCoverArea[i].h);
		#endif
	}

	//HIDEALARM
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_OD_RS, &rsODSet, GET, sizeof(rsODSet), channel);
	if (rsODSet.ODSwitch == 0)
	{
		interPicCfgV30.struHideAlarm.dwEnableHideAlarm = htonl(0);
	}
	else if (rsODSet.ODSwitch == 1)
	{
		if (rsODSet.Sensitivity == 5)
		{
			interPicCfgV30.struHideAlarm.dwEnableHideAlarm = htonl(1);
		}
		else if(rsODSet.Sensitivity == 3)
		{
			interPicCfgV30.struHideAlarm.dwEnableHideAlarm = htonl(2);
		}
		else if(rsODSet.Sensitivity == 0)
		{
			interPicCfgV30.struHideAlarm.dwEnableHideAlarm = htonl(3);			
		}
		else
		{
			interPicCfgV30.struHideAlarm.dwEnableHideAlarm = htonl(1);
		}
	}
	
	DWORD dwHandleTypeH = 0;
	if (rsODSet.Alarmout == 1)
	{
		//DEBUG("OK, H Alarmout");
		SET_BIT_LONG(&dwHandleTypeH, 3);
	}

	if (rsODSet.EmailLink == 1)
	{
		//DEBUG("OK, H EmailLink");
		SET_BIT_LONG(&dwHandleTypeH, 4);
	}
	interPicCfgV30.struHideAlarm.struHideAlarmHandleType.dwHandleType = htonl(dwHandleTypeH);

	//Motion
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_MOTION_RS, &rsMotionSet, GET, sizeof(rsMotionSet), channel);
	#if 0
	if (rsMotionSet.Sensitivity >= 3 && rsMotionSet.Sensitivity <=7)
	{
		interPicCfgV30.struMotion.byMotionSenstive = 8 - rsMotionSet.Sensitivity;
	}
	else
	{
		interPicCfgV30.struMotion.byMotionSenstive = 0xff;
	}
	#endif
	if(rsMotionSet.Sensitivity == 0)
	{
		interPicCfgV30.struMotion.byMotionSenstive = 5;
	}
	else if(rsMotionSet.Sensitivity == 1 || rsMotionSet.Sensitivity == 2)
	{
		interPicCfgV30.struMotion.byMotionSenstive = 4;
	}
	else if(rsMotionSet.Sensitivity == 3 || rsMotionSet.Sensitivity == 4)
	{
		interPicCfgV30.struMotion.byMotionSenstive = 3;
	}
	else if(rsMotionSet.Sensitivity == 5 || rsMotionSet.Sensitivity == 6)
	{
		interPicCfgV30.struMotion.byMotionSenstive = 2;
	}
	else if(rsMotionSet.Sensitivity == 7)
	{
		interPicCfgV30.struMotion.byMotionSenstive = 1;
	}
	else
	{
		interPicCfgV30.struMotion.byMotionSenstive = 0xff;
	}
	interPicCfgV30.struMotion.byEnableHandleMotion = rsMotionSet.ChnSwitch;
	DWORD dwHandleTypeM = 0;
	if (rsMotionSet.AlarmOut == 1)
	{
		//DEBUG("OK, M Alarmout");
		SET_BIT_LONG(&dwHandleTypeM, 3);
	}

	if (rsMotionSet.SendEmail== 1)
	{
		//DEBUG("OK, M SendEmail");
		SET_BIT_LONG(&dwHandleTypeM, 4);
	}
	interPicCfgV30.struMotion.struMotionHandleType.dwHandleType = htonl(dwHandleTypeM);


	rs_memset_s(interPicCfgV30.struMotion.byMotionScope, sizeof(interPicCfgV30.struMotion.byMotionScope), 0, sizeof(interPicCfgV30.struMotion.byMotionScope));
	for(int i = 0; i < 15; i++)
	{
		for(int k = 0; k < 22; k++)
		{
			if (CHK_BIT_BYTE(&rsMotionSet.BlockRegion.RegionSetting3531[((44 * (i * 2)) + (k * 2)) / 8] , ((44 * (i * 2) + (k * 2)) % 8)) ||\
					CHK_BIT_BYTE(&rsMotionSet.BlockRegion.RegionSetting3531[((44 * (i * 2)) + (k * 2) + 1) / 8], ((44 * (i * 2) + (k * 2 + 1)) % 8)) ||\
					CHK_BIT_BYTE(&rsMotionSet.BlockRegion.RegionSetting3531[((44 * (i * 2 + 1)) + (k * 2)) / 8] , ((44 * (i * 2 + 1) + (k * 2)) % 8)) ||\
					CHK_BIT_BYTE(&rsMotionSet.BlockRegion.RegionSetting3531[((44 * (i * 2 + 1)) + (k * 2 + 1)) / 8] , ((44 * (i * 2 + 1) + (k * 2 + 1)) % 8)))
			{
				SET_BIT_BYTE(&interPicCfgV30.struMotion.byMotionScope[i][k / 8], k % 8);
			}
		}

	}
	for(int i=0; i<MAX_DAYS; i++) {
	interPicCfgV30.struMotion.struAlarmTime[i][0].byStopHour = 24;
	}
	#if 0
	DEBUG("OK, byMotionSenstive:%d, byEnableHandleMotion:%d, dwHandleType:%x", interPicCfgV30.struMotion.byMotionSenstive,
		interPicCfgV30.struMotion.byEnableHandleMotion, ntohl(interPicCfgV30.struMotion.struMotionHandleType.dwHandleType));
	#endif
	
	return 0;

}

int app_set_inter_piccfg_v30_api(const LPINTER_PICCFG_V30 info, int channel) {
 	DEBUG("---OK");

	if (info == NULL)
	{
		return -1;
	}
	if (channel > MAX_CHN_NUM || channel < 0)
	{
		return -1;
	}
	else
	{
		if (channel != 0)
		{
			channel -= 1;
		}
	}
	INTER_PICCFG_V30& interPicCfgV30 = *info;
	MainThread* pMainThread = MainThread::Instance();
	RSNetNew_SoleLivingset_t rsLiveSet;
	RSNetNew_SoleLivingset_t rsLiveSetBp;
	RSNet_SoleVideoCover_t rsCoverSet;
	RSNet_SoleVideoCover_t rsCoverSetBp;
	RSNet_SoleODParam_t rsODSet;
	RSNet_SoleODParam_t rsODSetBp;
	RSNet_SoleMotionSet_t rsMotionSet;
	RSNet_SoleMotionSet_t rsMotionSetBp;
	//osd
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_LIVE_RS, &rsLiveSet, GET, sizeof(rsLiveSet), channel);
	rs_memcpy_s(&rsLiveSetBp, sizeof(RSNetNew_SoleLivingset_t), &rsLiveSet, sizeof(RSNetNew_SoleLivingset_t));
	rs_strncpy_s(rsLiveSet.ChnName, sizeof(rsLiveSet.ChnName), (char *)interPicCfgV30.sChanName, NAME_LEN);
	rsLiveSet.ShowChnNameFlag = ntohl(interPicCfgV30.dwShowChanName);
	rsLiveSet.ChnNamePosX = ntohs( interPicCfgV30.wShowNameTopLeftX);
	rsLiveSet.ChnNamePosY = ntohs(interPicCfgV30.wShowNameTopLeftY);

	rsLiveSet.ShowDateTimeFlag = ntohl(interPicCfgV30.dwShowOsd);
	rsLiveSet.DateTimePosX = ntohs(interPicCfgV30.wOSDTopLeftX);
	rsLiveSet.DateTimePosY = ntohs(interPicCfgV30.wOSDTopLeftY);
	rsLiveSet.TimeMode = interPicCfgV30.byHourOSDType;
	rsLiveSet.StructSize  = sizeof(rsLiveSet);
	rsLiveSet.ChannelMask = (0x01 << channel);
	DEBUG("YYYY interPicCfgV30.ChnName = %s\n",interPicCfgV30.sChanName);
	if(memcmp(&rsLiveSetBp, &rsLiveSet, sizeof(RSNet_SoleVideoCover_t)) != 0)
	{
		NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_LIVE_RS, &rsLiveSet, SET, sizeof(rsLiveSet), channel);
	}
	#if 0
	//DEBUG("OK, rs ChnName:%s, byte %x %x %x %x %x %x", rsLiveSet.ChnName, rsLiveSet.ChnName[0],
		//rsLiveSet.ChnName[1], rsLiveSet.ChnName[2], rsLiveSet.ChnName[3], rsLiveSet.ChnName[4], rsLiveSet.ChnName[5],rsLiveSet.ChnName[6]);
	DEBUG("OK, sChanName:%s, dwVideoFormat:%d, dwShowChanName:%d, nx:%d, ny:%d", interPicCfgV30.sChanName, ntohl(interPicCfgV30.dwVideoFormat),
		ntohl(interPicCfgV30.dwShowChanName), ntohs(interPicCfgV30.wShowNameTopLeftX), ntohs(interPicCfgV30.wShowNameTopLeftY));
	DEBUG("OK, dwShowOsd:%d, wOSDTopLeftX:%d, wOSDTopLeftY:%d, byHourOSDType:%d, byDispWeek:%d, byOSDAttrib:%d, byHourOSDType:%d, byOSDType:%d",
		ntohl(interPicCfgV30.dwShowOsd), ntohs(interPicCfgV30.wOSDTopLeftX), ntohs(interPicCfgV30.wOSDTopLeftY), interPicCfgV30.byHourOSDType,
		interPicCfgV30.byDispWeek, interPicCfgV30.byOSDAttrib, interPicCfgV30.byHourOSDType, interPicCfgV30.byOSDType);
	#endif

	//SHELTER
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_SHELTER_RS, &rsCoverSet, GET, sizeof(rsCoverSet), channel);
	rs_memcpy_s(&rsCoverSetBp, sizeof(RSNet_SoleVideoCover_t), &rsCoverSet, sizeof(RSNet_SoleVideoCover_t));
	rsCoverSet.VideoCoverSwitch = ntohl(interPicCfgV30.dwEnableHide);
	for(int i = 0; i < MAX_SHELTERNUM; i++)
	{
		rsCoverSet.VideoCoverArea[i].CoverSwitch = 1;
		rsCoverSet.VideoCoverArea[i].x = ntohs(interPicCfgV30.struShelter[i].wHideAreaTopLeftX);
		rsCoverSet.VideoCoverArea[i].y = ntohs(interPicCfgV30.struShelter[i].wHideAreaTopLeftY);
		rsCoverSet.VideoCoverArea[i].w = ntohs(interPicCfgV30.struShelter[i].wHideAreaWidth);
		rsCoverSet.VideoCoverArea[i].h = ntohs(interPicCfgV30.struShelter[i].wHideAreaHeight);
		#if 0
		DEBUG("OK, i:%d, x:%d, y:%d, w:%d, h:%d", i, ntohs(interPicCfgV30.struShelter[i].wHideAreaTopLeftX), 
			ntohs(interPicCfgV30.struShelter[i].wHideAreaTopLeftY), ntohs(interPicCfgV30.struShelter[i].wHideAreaWidth), ntohs(interPicCfgV30.struShelter[i].wHideAreaHeight));
		#endif
	}
	rsCoverSet.StructSize  = sizeof(rsCoverSet);
	rsCoverSet.ChannelMask = (0x01 << channel);
	if(memcmp(&rsCoverSetBp, &rsCoverSet, sizeof(RSNet_SoleVideoCover_t)) != 0)
	{
		NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_SHELTER_RS, &rsCoverSet, SET, sizeof(rsCoverSet), channel);
	}

	//HIDEALARM
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_OD_RS, &rsODSet, GET, sizeof(rsODSet), channel);
	rs_memcpy_s(&rsODSetBp, sizeof(RSNet_SoleODParam_t), &rsODSet, sizeof(RSNet_SoleODParam_t));
	#if 0
	DEBUG("OK, dwEnableHideAlarm:%d, x:%d, y:%d, w:%d, h:%d", ntohl(interPicCfgV30.struHideAlarm.dwEnableHideAlarm),
	ntohs(interPicCfgV30.struHideAlarm.wHideAlarmAreaTopLeftX), ntohs(interPicCfgV30.struHideAlarm.wHideAlarmAreaTopLeftY),
	ntohs(interPicCfgV30.struHideAlarm.wHideAlarmAreaWidth), ntohs(interPicCfgV30.struHideAlarm.wHideAlarmAreaHeight));
	DEBUG("OK, dwHandleType:%x, byAlarmOutTriggered:%d, bh:%d, bm:%d, eh:%d, em:%d", ntohl(interPicCfgV30.struHideAlarm.struHideAlarmHandleType.dwHandleType),
		interPicCfgV30.struHideAlarm.struHideAlarmHandleType.byAlarmOutTriggered[0], interPicCfgV30.struHideAlarm.struAlarmTime[0][0].byStartHour, 
		interPicCfgV30.struHideAlarm.struAlarmTime[0][0].byStartMin, interPicCfgV30.struHideAlarm.struAlarmTime[0][0].byStopHour,
		interPicCfgV30.struHideAlarm.struAlarmTime[0][0].byStopMin);
	#endif
	if (ntohl(interPicCfgV30.struHideAlarm.dwEnableHideAlarm) == 0)
	{
		rsODSet.ODSwitch = 0;
	}
	else
	{
		rsODSet.ODSwitch = 1;
		if (ntohl(interPicCfgV30.struHideAlarm.dwEnableHideAlarm) == 1)
		{
			rsODSet.Sensitivity = 5;
		}
		else if(ntohl(interPicCfgV30.struHideAlarm.dwEnableHideAlarm) == 2)
		{
			rsODSet.Sensitivity = 3;
		}
		else if(ntohl(interPicCfgV30.struHideAlarm.dwEnableHideAlarm) == 3)
		{
			rsODSet.Sensitivity = 0;
		}
	}

	DWORD dwHandleTypeH = ntohl(interPicCfgV30.struHideAlarm.struHideAlarmHandleType.dwHandleType);
	if(CHK_BIT_LONG(&dwHandleTypeH, 3))
	{
		//DEBUG("OK, H Alarmout 1");
		rsODSet.Alarmout = 1;
	}
	else
	{
		//DEBUG("OK, H Alarmout 0");
		rsODSet.Alarmout = 0;
	}

	if (CHK_BIT_LONG(&dwHandleTypeH, 4))
	{
		//DEBUG("OK, H EmailLink 1");
		rsODSet.EmailLink = 1;
	}
	else
	{
		//DEBUG("OK, H EmailLink 0");
		rsODSet.EmailLink = 0;
	}
	rsODSet.ChannelMask 	= (0x01 << channel);
	rsODSet.StructSize		= sizeof(rsODSet);
	if(memcmp(&rsODSetBp, &rsODSet, sizeof(RSNet_SoleODParam_t)) != 0)
	{
		NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_OD_RS, &rsODSet, SET, sizeof(rsODSet), channel);
	}
	//Motion
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_MOTION_RS, &rsMotionSet, GET, sizeof(rsMotionSet), channel);
	rs_memcpy_s(&rsMotionSetBp, sizeof(RSNet_SoleMotionSet_t), &rsMotionSet, sizeof(RSNet_SoleMotionSet_t));
	#if 0
	for (int j = 0; j < 64; j++)
	{
		for (int k = 0; k < 12; k++)
		{
			DEBUG("MotionScope[%d][%d]=%x\n", j, k, interPicCfgV30.struMotion.byMotionScope[j][k]);
		}
	}
	#endif
	rs_memset_s(rsMotionSet.BlockRegion.RegionSetting3531, sizeof(rsMotionSet.BlockRegion.RegionSetting3531), 0, sizeof(rsMotionSet.BlockRegion.RegionSetting3531));
	for(int i = 0; i < 15; i++)
	{
		for(int k = 0; k < 22; k++)
		{
			if(CHK_BIT_BYTE(&interPicCfgV30.struMotion.byMotionScope[i][k / 8], k % 8))
			{
				SET_BIT_BYTE(&rsMotionSet.BlockRegion.RegionSetting3531[((44 * (i * 2)) + (k * 2)) / 8] , ((44 * (i * 2) + (k * 2)) % 8));
				SET_BIT_BYTE(&rsMotionSet.BlockRegion.RegionSetting3531[((44 * (i * 2)) + (k * 2) + 1) / 8], ((44 * (i * 2) + (k * 2 + 1)) % 8));
				SET_BIT_BYTE(&rsMotionSet.BlockRegion.RegionSetting3531[((44 * (i * 2 + 1)) + (k * 2)) / 8] , ((44 * (i * 2 + 1) + (k * 2)) % 8));
				SET_BIT_BYTE(&rsMotionSet.BlockRegion.RegionSetting3531[((44 * (i * 2 + 1)) + (k * 2 + 1)) / 8] , ((44 * (i * 2 + 1) + (k * 2 + 1)) % 8));

			}

		}

	}
	#if 0
	DEBUG("OK, byMotionSenstive:%d, byEnableHandleMotion:%d, dwHandleType:%x", interPicCfgV30.struMotion.byMotionSenstive,
		interPicCfgV30.struMotion.byEnableHandleMotion, ntohl(interPicCfgV30.struMotion.struMotionHandleType.dwHandleType));
	#endif
	#if 0
	if (interPicCfgV30.struMotion.byMotionSenstive > 0 && interPicCfgV30.struMotion.byMotionSenstive <= 5)
	{
		rsMotionSet.Sensitivity = 8 - interPicCfgV30.struMotion.byMotionSenstive;
	}
	#endif
	if(interPicCfgV30.struMotion.byMotionSenstive == 5)
	{
		rsMotionSet.Sensitivity = 0;
	}
	else if(interPicCfgV30.struMotion.byMotionSenstive == 4)
	{
		rsMotionSet.Sensitivity = 1;
	}
	else if(interPicCfgV30.struMotion.byMotionSenstive == 3)
	{
		rsMotionSet.Sensitivity = 3;
	}
	else if(interPicCfgV30.struMotion.byMotionSenstive == 2)
	{
		rsMotionSet.Sensitivity = 5;
	}
	else if(interPicCfgV30.struMotion.byMotionSenstive == 1)
	{
		rsMotionSet.Sensitivity = 7;
	}
	rsMotionSet.ChnSwitch = interPicCfgV30.struMotion.byEnableHandleMotion;

	DWORD dwHandleTypeM = ntohl(interPicCfgV30.struMotion.struMotionHandleType.dwHandleType);
	if(CHK_BIT_LONG(&dwHandleTypeM, 3))
	{
		//DEBUG("OK, M Alarmout 1");
		rsMotionSet.AlarmOut = 1;
	}
	else
	{
		//DEBUG("OK, M Alarmout 0");
		rsMotionSet.AlarmOut = 0;
	}

	if (CHK_BIT_LONG(&dwHandleTypeM, 4))
	{
		//DEBUG("OK, M SendEmail 1");
		rsMotionSet.SendEmail = 1;
	}
	else
	{
		//DEBUG("OK, M SendEmail 0");
		rsMotionSet.SendEmail = 0;
	}
	rsMotionSet.ChannelMask	    	= (1 << channel);
	rsMotionSet.StructSize      	= sizeof(rsMotionSet);
	if(memcmp(&rsMotionSetBp, &rsMotionSet, sizeof(RSNet_SoleMotionSet_t)) != 0)
	{
		NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_MOTION_RS, &rsMotionSet, SET, sizeof(rsMotionSet), channel);
	}

	return 0;
}

int app_get_inter_rs232cfg_v30_api(LPINTER_RS232CFG_V30 info) {
	DEBUG("OK");
    INTER_RS232CFG_V30& interRs232cfgV30 = *info;

    interRs232cfgV30.dwSize = htonl(sizeof(interRs232cfgV30));
    return 0;
}

int app_set_inter_rs232cfg_v30_api(const LPINTER_RS232CFG_V30 info) {
	DEBUG("OK");
    //INTER_RS232CFG_V30& interRs232cfgV30 = *info;

    return -1;
}

int app_get_inter_decodercfg_v30_api(LPINTER_DECODERCFG_V30 info) {
	DEBUG("OK");
    INTER_DECODERCFG_V30& interDecoderCfgV30 = *info;

    interDecoderCfgV30.dwSize = htonl(sizeof(INTER_DECODERCFG_V30));
    interDecoderCfgV30.dwBaudrate = htonl(0);
    interDecoderCfgV30.byDataBit = 3;
    interDecoderCfgV30.byStopBit = 0;
    interDecoderCfgV30.byParity = 0;
    interDecoderCfgV30.byFlowcontrol = 0;
    interDecoderCfgV30.wDecoderType = htons(9);
    interDecoderCfgV30.wDecoderAddress = htons(0);
    return 0;
}

int app_set_inter_decodercfg_v30_api(const LPINTER_DECODERCFG_V30 info) {
	DEBUG("OK");
    //INTER_DECODERCFG_V30& interDecoderCfgV30 = *info;

    return -1;
}

int app_get_inter_videopara_api(LPINTER_VIDEOPARA info, int channel) {
	DEBUG("OK");
	if (channel > MAX_CHN_NUM || channel < 0)
	{
		return -1;
	}
	else
	{
		if (channel != 0)
		{
			channel -= 1;
		}
	}
	INTER_VIDEOPARA& interVideoPara = *info;
	MainThread* pMainThread = MainThread::Instance();
	RSNet_SoleColorSet_t rsColorSet;
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_COLOR_RS, &rsColorSet, GET, sizeof(rsColorSet), channel);
	interVideoPara.byBrightness = rsColorSet.Brightness;
	interVideoPara.byContrast = rsColorSet.contrast;
	interVideoPara.bySaturation = rsColorSet.saturation;
	//interVideoPara.byHue = rsColorSet.Chroma;
	#if 1
	DEBUG("GET OK, byBrightness:%d, byContrast:%d, bySaturation:%d, bySaturation:%d", 
		interVideoPara.byBrightness, interVideoPara.byContrast, interVideoPara.bySaturation, interVideoPara.byHue);
	#endif
	return 0;
}

int app_set_inter_videopara_api(const LPINTER_VIDEOPARA info, int channel) {
	DEBUG("OK");
	if (info == NULL)
	{
		return -1;
	}
	if (channel > MAX_CHN_NUM || channel < 0)
	{
		return -1;
	}
	else
	{
		if (channel != 0)
		{
			channel -= 1;
		}
	}
	INTER_VIDEOPARA& interVideoPara = *info;
	MainThread* pMainThread = MainThread::Instance();
	RSNet_SoleColorSet_t rsColorSet;
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_COLOR_RS, &rsColorSet, GET, sizeof(rsColorSet), channel);
	rsColorSet.StructSize	= sizeof(rsColorSet);
	rsColorSet.ChannelMask  	= (0x01 << channel);
	rsColorSet.Brightness 	= interVideoPara.byBrightness;
	rsColorSet.contrast 		= interVideoPara.byContrast;
	rsColorSet.saturation 	= interVideoPara.bySaturation;
	//rsColorSet.Chroma 		= interVideoPara.byHue;
	rsColorSet.DefaultColor	= 0;
	#if 1
	DEBUG("SET OK, byBrightness:%d, byContrast:%d, bySaturation:%d, bySaturation:%d, DefaultColor:%d", 
		interVideoPara.byBrightness, interVideoPara.byContrast, interVideoPara.bySaturation, interVideoPara.byHue, rsColorSet.DefaultColor);
	#endif
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_COLOR_RS, &rsColorSet, SET, sizeof(rsColorSet), channel);
	return 0;
}

int app_get_inter_user_v30_api(LPINTER_USER_V30 info) {
	DEBUG("OK");
	INTER_USER_V30& interUserV30 = *info;
	rs_memset_s(&interUserV30, sizeof(interUserV30), 0, sizeof(interUserV30));
	interUserV30.dwSize = htonl(sizeof(interUserV30));
	MainThread* pMainThread = MainThread::Instance();
	RS_S32 ChannelNo = 0;
	RSNet_SoleUserInfo_t rsUserSet;
	RSNet_NetworkBaseSet_t rsNetBaseSet;
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_NETBASIC_RS, &rsNetBaseSet, GET, sizeof(rsNetBaseSet), ChannelNo);
	for(RS_S32 i = 0; i < MAX_USER_NUM; i++)
	{
		NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_USERINFO_RS, &rsUserSet, GET, sizeof(rsUserSet), i);

		if(pIpcJParmManage().getFuncSwitch()->c32UserNameFlag == RS_TRUE)
		{
			rs_memcpy_s(interUserV30.struUser[i].sUserName, sizeof(interUserV30.struUser[i].sUserName), rsUserSet.c32UserName, sizeof(rsUserSet.c32UserName));
		}
		else
		{
			rs_memcpy_s(interUserV30.struUser[i].sUserName, sizeof(interUserV30.struUser[i].sUserName), rsUserSet.UserName, sizeof(rsUserSet.UserName));
		}

		if(pIpcJParmManage().getFuncSwitch()->c32PasswordFlag == RS_TRUE)
		{
			//rs_memcpy_s(interUserV30.struUser[i].sPassWORD, rsUserSet.c32Password,  sizeof(rsUserSet.c32Password));
		}
		else
		{
			rs_memcpy_s(interUserV30.struUser[i].sPassWORD, sizeof(interUserV30.struUser[i].sPassWORD), rsUserSet.Password, sizeof(rsUserSet.Password));
		}
		interUserV30.struUser[i].dwRight = htonl(1);
		in_addr_ DVRIP;
		DVRIP.s_net 	= rsNetBaseSet.IPAddr[0];
		DVRIP.s_host 	= rsNetBaseSet.IPAddr[1];
		DVRIP.s_lh 	= rsNetBaseSet.IPAddr[2];
		DVRIP.s_impno = rsNetBaseSet.IPAddr[3];
		((in_addr_*)(&interUserV30.struUser[i].struUserIP.v4))->s_addr = htonl(DVRIP.s_addr);
		interUserV30.struUser[i].byPriority = 2;
	}
	return 0;
}

int app_set_inter_user_v30_api(const LPINTER_USER_V30 info) {
	DEBUG("OK");
    //INTER_USER_V30& interUserV30 = *info;

    return -1;
}

int app_get_inter_ddnspara_v30_api(LPINTER_DDNSPARA_V30 info) {
	DEBUG("OK");
	//INTER_DDNSPARA_V30& interDdnsparaV30 = *info;
	#if 0
	RSNet_DDNSSet_t rsDdnsSet;
	RS_S32 ChannelNo = 0;
	MainThread* pMainThread = MainThread::Instance();
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_DDNS_RS, &rsDdnsSet, GET, sizeof(rsDdnsSet), ChannelNo);
	interDdnsparaV30.byEnableDDNS = 0;
	interDdnsparaV30.byHostIndex = 0;
	rs_memcpy_s(interDdnsparaV30.struDDNS[0].sUsername, "SecurEye", sizeof("SecurEye"));
	rs_memcpy_s(interDdnsparaV30.struDDNS[0].sPassWORD, "SecurEye", sizeof("SecurEye"));
	#endif
	return 0;
}

int app_set_inter_ddnspara_v30_api(const LPINTER_DDNSPARA_V30 info) {
	DEBUG("OK");
    //INTER_DDNSPARA_V30& interDdnsparaV30 = *info;
    return -1;
}

int app_get_inter_ftpcfg_api(LPINTER_FTPCFG info) {
	DEBUG("OK");
    INTER_FTPCFG& interFtpcfg = *info;
    interFtpcfg.dwSize = htonl(sizeof(interFtpcfg));
    return 0;
}

int app_set_inter_ftpcfg_api(const LPINTER_FTPCFG info) {
	DEBUG("OK");
    //INTER_FTPCFG& interFtpcfg = *info;
    return -1;
}

int app_get_inter_hdcfg_api(LPINTER_HDCFG info) {
	DEBUG("OK");
    INTER_HDCFG& interHdcfg = *info;
    interHdcfg.dwSize = htonl(sizeof(interHdcfg));
    return 0;
}

int app_set_inter_hdcfg_api(const LPINTER_HDCFG info) {
	DEBUG("OK");
    //INTER_HDCFG& interHdcfg = *info;
    return -1;
}

int app_get_inter_workstate_v30_api(LPINTER_WORKSTATE_V30 info) {
	DEBUG("OK");
    //INTER_WORKSTATE_V30& interWorkStateV30 = *info;
    return 0;
}

int app_get_inter_compressioncfg_v30_api(LPINTER_COMPRESSIONCFG_V30 info, int channel) {
	DEBUG("OK");
	if (channel > MAX_CHN_NUM || channel < 0)
	{
		return -1;
	}
	else
	{
		if (channel != 0)
		{
			channel -= 1;
		}
	}
	INTER_COMPRESSIONCFG_V30& interCompressionCfgV30 = *info;
	#if 1
	interCompressionCfgV30.dwSize = htonl(sizeof(INTER_COMPRESSIONCFG_V30));
	MainThread* pMainThread = MainThread::Instance();
	//const IpcSysJsonPara::KeyParam_t* pKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
	const IpcSysJsonPara::KeyParam_t* pKeyParam = NULL;
	GetStructPtrM(pKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
	RSNetNew_SoleStreamset_t rsMainStreamGet;
	RSNetNew_SoleStreamset_t rsSubStreamGet;

	/*main stream*/
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_MAINSTREAM_RS, &rsMainStreamGet, GET, sizeof(rsMainStreamGet), channel);
	//const IpcSysJsonPara::MainStreamParam_t* pMainStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::MainStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_MAIN);
	const IpcSysJsonPara::MainStreamParam_t* pMainStream = NULL;
	GetStructPtrM(pMainStream, IpcSysJsonPara::MainStreamParam_t, IpcSysJsonPara::TYPE_STREAM_MAIN);	
	#if 1
	interCompressionCfgV30.struNormalHighRecordPara.byStreamType = 1;
	if(pMainStream[channel].Resolution == RES_720P)
	{
		interCompressionCfgV30.struNormalHighRecordPara.byResolution = 19;
	}
	else if (pMainStream[channel].Resolution == RES_960P)
	{
		interCompressionCfgV30.struNormalHighRecordPara.byResolution = 20;
	}
	else if (pMainStream[channel].Resolution == RES_1080P)
	{
	    interCompressionCfgV30.struNormalHighRecordPara.byResolution = 27;
	}
	else if (pMainStream[channel].Resolution == RES_3M)
	{
        if(pKeyParam->SensorType == SENSOR_SC5235 || pKeyParam->SensorType == SENSOR_IMX335)
		{
		    interCompressionCfgV30.struNormalHighRecordPara.byResolution = 40;
		}
		else
		{	
		    interCompressionCfgV30.struNormalHighRecordPara.byResolution = 30;
		}
	}
	else if (pMainStream[channel].Resolution == RES_FE_2048)
	{
		interCompressionCfgV30.struNormalHighRecordPara.byResolution = 31;
	}
	else if (pMainStream[channel].Resolution == RES_JUNI_3M)
	{	    
		if(pKeyParam->SensorType == SENSOR_IMX335)
		{
			interCompressionCfgV30.struNormalHighRecordPara.byResolution = 56;
		}
		else
		{
			interCompressionCfgV30.struNormalHighRecordPara.byResolution = 46;
		}        
	}
	else if (pMainStream[channel].Resolution == RES_4M)
	{
		interCompressionCfgV30.struNormalHighRecordPara.byResolution = 41;
	}
	else if (pMainStream[channel].Resolution == RES_5M)
	{
		interCompressionCfgV30.struNormalHighRecordPara.byResolution = 67;
	}
	else if (pMainStream[channel].Resolution == RES_JUNI_5M)
	{
		interCompressionCfgV30.struNormalHighRecordPara.byResolution = 66;
	}
	else if (pMainStream[channel].Resolution == RES_4K)
	{
		interCompressionCfgV30.struNormalHighRecordPara.byResolution = 64;
	}
	else if (pMainStream[channel].Resolution == RES_FE_720)
	{
		interCompressionCfgV30.struNormalHighRecordPara.byResolution = 50;
	}
	else if (pMainStream[channel].Resolution == RES_FE_720)
	{
		interCompressionCfgV30.struNormalHighRecordPara.byResolution = 96;
	}
	else
	{
		interCompressionCfgV30.struNormalHighRecordPara.byResolution = 27;
	}

	if (rsMainStreamGet.BitrateType== 0)
	{
		interCompressionCfgV30.struNormalHighRecordPara.byBitrateType = 1;
	}
	else if (rsMainStreamGet.BitrateType== 1)
	{
		interCompressionCfgV30.struNormalHighRecordPara.byBitrateType = 0;
	}
	else
	{
		interCompressionCfgV30.struNormalHighRecordPara.byBitrateType = 1;
	}

	interCompressionCfgV30.struNormalHighRecordPara.byPicQuality = 5 - rsMainStreamGet.VideoQuality;

	if (rsMainStreamGet.BitRateMode == 0)
	{
		#ifndef _SUPPORT_URMET_BITRATE_
		if (rsMainStreamGet.Bitrate >= MAIN_BITRATE_32k && rsMainStreamGet.Bitrate <= MAIN_BITRATE_2048k)
		{
			interCompressionCfgV30.struNormalHighRecordPara.dwVideoBitrate = htonl(rsMainStreamGet.Bitrate + 2);
		}
		else if(rsMainStreamGet.Bitrate == MAIN_BITRATE_3072k)
		{
			interCompressionCfgV30.struNormalHighRecordPara.dwVideoBitrate = htonl(24);
		}
		#else
		if(rsMainStreamGet.Bitrate == MAIN_BITRATE_3072k)
		{
			interCompressionCfgV30.struNormalHighRecordPara.dwVideoBitrate = htonl(24);
		}
		#endif
		else if(rsMainStreamGet.Bitrate == MAIN_BITRATE_4096k)
		{
			interCompressionCfgV30.struNormalHighRecordPara.dwVideoBitrate = htonl(25);
		}
		else if (rsMainStreamGet.Bitrate == MAIN_BITRATE_8192k)
		{
			interCompressionCfgV30.struNormalHighRecordPara.dwVideoBitrate = htonl(26);
		}
		#ifndef _SUPPORT_URMET_BITRATE_
		else if (rsMainStreamGet.Bitrate == MAIN_BITRATE_16384k)
		{
			interCompressionCfgV30.struNormalHighRecordPara.dwVideoBitrate = htonl(27);
		}
		#endif
		else
		{
			interCompressionCfgV30.struNormalHighRecordPara.dwVideoBitrate = htonl(24);
		}
	}
	else if (rsMainStreamGet.BitRateMode == 1)
	{
		interCompressionCfgV30.struNormalHighRecordPara.dwVideoBitrate = htonl( (1 << 31) | (rsMainStreamGet.CustomBitrate * 1024));
	}
	
	switch(rsMainStreamGet.Fps)
	{
		case 1:
			interCompressionCfgV30.struNormalHighRecordPara.dwVideoFrameRate = htonl(5);
			break;
		case 2:
			interCompressionCfgV30.struNormalHighRecordPara.dwVideoFrameRate = htonl(6);
			break;
		case 4:
			interCompressionCfgV30.struNormalHighRecordPara.dwVideoFrameRate = htonl(7);
			break;
		case 6:
			interCompressionCfgV30.struNormalHighRecordPara.dwVideoFrameRate = htonl(8);
			break;
		case 8:
			interCompressionCfgV30.struNormalHighRecordPara.dwVideoFrameRate = htonl(9);
			break;
		case 10:
			interCompressionCfgV30.struNormalHighRecordPara.dwVideoFrameRate = htonl(10);
			break;
		case 12:
			interCompressionCfgV30.struNormalHighRecordPara.dwVideoFrameRate = htonl(11);
			break;
		case 15:
			interCompressionCfgV30.struNormalHighRecordPara.dwVideoFrameRate = htonl(14);
			break;
		case 16:
			interCompressionCfgV30.struNormalHighRecordPara.dwVideoFrameRate = htonl(12);
			break;
		case 18:
			interCompressionCfgV30.struNormalHighRecordPara.dwVideoFrameRate = htonl(15);
			break;
		case 20:
			interCompressionCfgV30.struNormalHighRecordPara.dwVideoFrameRate = htonl(13);
			break;
		case 22:
			interCompressionCfgV30.struNormalHighRecordPara.dwVideoFrameRate = htonl(16);
			break;
		case 25:
			interCompressionCfgV30.struNormalHighRecordPara.dwVideoFrameRate = htonl(17);
			break;
		case 30:
			interCompressionCfgV30.struNormalHighRecordPara.dwVideoFrameRate = htonl(18);
			break;
		default:
			break;
			
	}
	interCompressionCfgV30.struNormalHighRecordPara.wIntervalFrameI = htons(rsMainStreamGet.IFrameInterval);
	interCompressionCfgV30.struNormalHighRecordPara.byIntervalBPFrame = 2;

	if (rsMainStreamGet.VideoEncType == VT_H265)
	{
		interCompressionCfgV30.struNormalHighRecordPara.byVideoEncType = 10;
	}
	else if (rsMainStreamGet.VideoEncType == VT_H264)
	{
		interCompressionCfgV30.struNormalHighRecordPara.byVideoEncType = 1;
	}
	else if (rsMainStreamGet.VideoEncType == VT_MJPEG)
	{
		interCompressionCfgV30.struNormalHighRecordPara.byVideoEncType = 2;
	}
	else
	{
		interCompressionCfgV30.struNormalHighRecordPara.byVideoEncType = 1;
	}


	if (rsMainStreamGet.AudioEncType == 0)//AT_G711A
	{
		interCompressionCfgV30.struNormalHighRecordPara.byAudioEncType = 2;
	}
	else if(rsMainStreamGet.AudioEncType == 1)//AT_G711U
	{
		interCompressionCfgV30.struNormalHighRecordPara.byAudioEncType = 1;
	}
	else if (rsMainStreamGet.AudioEncType == 3 || rsMainStreamGet.AudioEncType == 4 ||
		rsMainStreamGet.AudioEncType == 5 || rsMainStreamGet.AudioEncType == 6)
		//AT_G726_16K AT_G726_24K AT_G726_32K  AT_G726_40K
	{
		interCompressionCfgV30.struNormalHighRecordPara.byAudioEncType = 6;
	}
	else
	{
		interCompressionCfgV30.struNormalHighRecordPara.byAudioEncType = 2;
	}
	interCompressionCfgV30.struNormalHighRecordPara.byres[0] = 1;
	#endif
	#endif

	/*sub stream*/
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_SUBSTREAM_RS, &rsSubStreamGet, GET, sizeof(rsSubStreamGet), channel);
	//const IpcSysJsonPara::SubStreamParam_t* pSubStream = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SubStreamParam_t>(IpcSysJsonPara::TYPE_STREAM_SUB);
	const IpcSysJsonPara::SubStreamParam_t* pSubStream = NULL;
	GetStructPtrM(pSubStream, IpcSysJsonPara::SubStreamParam_t, IpcSysJsonPara::TYPE_STREAM_SUB);
	interCompressionCfgV30.struNetPara.byStreamType = 1;

	if(pSubStream[channel].Resolution == RES_QCIF)
	{
		interCompressionCfgV30.struNetPara.byResolution = 2;
	}
	else if (pSubStream[channel].Resolution == RES_QVGA)
	{
		interCompressionCfgV30.struNetPara.byResolution = 6;
	}
	else if (pSubStream[channel].Resolution == RES_CIF)
	{
		interCompressionCfgV30.struNetPara.byResolution = 1;
	}
	else if (pSubStream[channel].Resolution == RES_VGA)
	{
		interCompressionCfgV30.struNetPara.byResolution = 16;
	}
	else if (pSubStream[channel].Resolution == RES_FE_480)
	{
		interCompressionCfgV30.struNetPara.byResolution = 13;
	}
	else if (pSubStream[channel].Resolution == RES_FE_720)
	{
		interCompressionCfgV30.struNetPara.byResolution = 50;
	}
	else if(pSubStream[channel].Resolution == RES_720P)
	{
		interCompressionCfgV30.struNetPara.byResolution = 19;
	}
	else if(pSubStream[channel].Resolution == RES_1080P)
	{
		interCompressionCfgV30.struNetPara.byResolution = 27;
	}
	else
	{
		interCompressionCfgV30.struNetPara.byResolution = 16;
	}

	if (rsSubStreamGet.BitrateType== 0)
	{
		interCompressionCfgV30.struNetPara.byBitrateType = 1;
	}
	else if (rsSubStreamGet.BitrateType== 1)
	{
		interCompressionCfgV30.struNetPara.byBitrateType = 0;
	}
	else
	{
		interCompressionCfgV30.struNetPara.byBitrateType = 1;
	}
	interCompressionCfgV30.struNetPara.byPicQuality = 5 - rsSubStreamGet.VideoQuality;

	if (rsSubStreamGet.BitRateMode == 0)
	{
		#ifndef _SUPPORT_URMET_BITRATE_
		if (rsSubStreamGet.Bitrate >= SUB_BITRATE_32k && rsSubStreamGet.Bitrate <= SUB_BITRATE_512k)
		{
			interCompressionCfgV30.struNetPara.dwVideoBitrate = htonl(rsSubStreamGet.Bitrate - 1);
		}
		else if(rsSubStreamGet.Bitrate == SUB_BITRATE_768k)
		{
			interCompressionCfgV30.struNetPara.dwVideoBitrate = htonl(17);
		}
		#else
		if(rsSubStreamGet.Bitrate == SUB_BITRATE_768k)
		{
			interCompressionCfgV30.struNetPara.dwVideoBitrate = htonl(17);
		}
		#endif
		else if(rsSubStreamGet.Bitrate == SUB_BITRATE_1024k)
		{
			interCompressionCfgV30.struNetPara.dwVideoBitrate = htonl(19);
		}
		else if(rsSubStreamGet.Bitrate == SUB_BITRATE_1536k)
		{
			interCompressionCfgV30.struNetPara.dwVideoBitrate = htonl(21);
		}
		#ifndef _SUPPORT_URMET_BITRATE_
		else if (rsSubStreamGet.Bitrate >= SUB_BITRATE_2048k && rsSubStreamGet.Bitrate <= SUB_BITRATE_4096k)
		{
			interCompressionCfgV30.struNetPara.dwVideoBitrate = htonl(rsSubStreamGet.Bitrate + 3);
		}
		#endif
		else
		{
			interCompressionCfgV30.struNetPara.dwVideoBitrate = htonl(24);
		}
	}
	else if (rsSubStreamGet.BitRateMode == 1)
	{
		interCompressionCfgV30.struNetPara.dwVideoBitrate = htonl( (1 << 31) | (rsSubStreamGet.CustomBitrate * 1024));
	}
	switch(rsSubStreamGet.Fps)
	{
		case 1:
			interCompressionCfgV30.struNetPara.dwVideoFrameRate = htonl(5);
			break;
		case 2:
			interCompressionCfgV30.struNetPara.dwVideoFrameRate = htonl(6);
			break;
		case 4:
			interCompressionCfgV30.struNetPara.dwVideoFrameRate = htonl(7);
			break;
		case 6:
			interCompressionCfgV30.struNetPara.dwVideoFrameRate = htonl(8);
			break;
		case 8:
			interCompressionCfgV30.struNetPara.dwVideoFrameRate = htonl(9);
			break;
		case 10:
			interCompressionCfgV30.struNetPara.dwVideoFrameRate = htonl(10);
			break;
		case 12:
			interCompressionCfgV30.struNetPara.dwVideoFrameRate = htonl(11);
			break;
		case 15:
			interCompressionCfgV30.struNetPara.dwVideoFrameRate = htonl(14);
			break;
		case 16:
			interCompressionCfgV30.struNetPara.dwVideoFrameRate = htonl(12);
			break;
		case 18:
			interCompressionCfgV30.struNetPara.dwVideoFrameRate = htonl(15);
			break;
		case 20:
			interCompressionCfgV30.struNetPara.dwVideoFrameRate = htonl(13);
			break;
		case 22:
			interCompressionCfgV30.struNetPara.dwVideoFrameRate = htonl(16);
			break;
		case 25:
			interCompressionCfgV30.struNetPara.dwVideoFrameRate = htonl(17);
			break;
		case 30:
			interCompressionCfgV30.struNetPara.dwVideoFrameRate = htonl(18);
			break;
		default:
			break;
			
	}
	interCompressionCfgV30.struNetPara.wIntervalFrameI = htons(rsSubStreamGet.IFrameInterval);
	interCompressionCfgV30.struNetPara.byIntervalBPFrame = 2;
	if (rsSubStreamGet.VideoEncType == VT_H265)
	{
		interCompressionCfgV30.struNetPara.byVideoEncType = 10; 
	}
	else if (rsSubStreamGet.VideoEncType == VT_H264)
	{
		interCompressionCfgV30.struNetPara.byVideoEncType = 1;
	}
	else if (rsSubStreamGet.VideoEncType == VT_MJPEG)
	{
		interCompressionCfgV30.struNetPara.byVideoEncType = 2;
	}
	else
	{
		interCompressionCfgV30.struNetPara.byVideoEncType = 1;
	}
	interCompressionCfgV30.struNetPara.byAudioEncType = 1;
	interCompressionCfgV30.struNetPara.byres[0] = 1;

	#if 0
	DEBUG("G MAIN: byStreamType:%d, byResolution:%d, byBitrateType:%d, byPicQuality:%d, dwVideoBitrate:%d, dwVideoFrameRate:%d", 
		interCompressionCfgV30.struNormalHighRecordPara.byStreamType, interCompressionCfgV30.struNormalHighRecordPara.byResolution, 
		interCompressionCfgV30.struNormalHighRecordPara.byBitrateType, interCompressionCfgV30.struNormalHighRecordPara.byPicQuality, 
		ntohl(interCompressionCfgV30.struNormalHighRecordPara.dwVideoBitrate), 
		ntohl(interCompressionCfgV30.struNormalHighRecordPara.dwVideoFrameRate));
	DEBUG("G MAIN: wIntervalFrameI:%d, byIntervalBPFrame:%d, byVideoEncType:%d, byAudioEncType:%d", 
		ntohs(interCompressionCfgV30.struNormalHighRecordPara.wIntervalFrameI), interCompressionCfgV30.struNormalHighRecordPara.byIntervalBPFrame,
		interCompressionCfgV30.struNormalHighRecordPara.byVideoEncType, interCompressionCfgV30.struNormalHighRecordPara.byAudioEncType);

	DEBUG("G SUB: byStreamType:%d, byResolution:%d, byBitrateType:%d, byPicQuality:%d, dwVideoBitrate:%d, dwVideoFrameRate:%d", 
		interCompressionCfgV30.struNetPara.byStreamType, interCompressionCfgV30.struNetPara.byResolution, interCompressionCfgV30.struNetPara.byBitrateType, 
		interCompressionCfgV30.struNetPara.byPicQuality, ntohl(interCompressionCfgV30.struNetPara.dwVideoBitrate), 
		ntohl(interCompressionCfgV30.struNetPara.dwVideoFrameRate));
	DEBUG("G SUB: wIntervalFrameI:%d, byIntervalBPFrame:%d, byVideoEncType:%d, byAudioEncType:%d", 
		ntohs(interCompressionCfgV30.struNetPara.wIntervalFrameI), interCompressionCfgV30.struNetPara.byIntervalBPFrame,
		interCompressionCfgV30.struNetPara.byVideoEncType, interCompressionCfgV30.struNetPara.byAudioEncType);
	#endif
	#if 0
	/*main stream*/
	interCompressionCfgV30.struNormalHighRecordPara.byStreamType = 1;
	interCompressionCfgV30.struNormalHighRecordPara.byResolution = 19;
	interCompressionCfgV30.struNormalHighRecordPara.byBitrateType = 1;
	interCompressionCfgV30.struNormalHighRecordPara.byPicQuality = 2;
	interCompressionCfgV30.struNormalHighRecordPara.dwVideoBitrate = htonl(16);
	interCompressionCfgV30.struNormalHighRecordPara.dwVideoFrameRate = htonl(25);
	interCompressionCfgV30.struNormalHighRecordPara.wIntervalFrameI = htons(25);
	interCompressionCfgV30.struNormalHighRecordPara.byIntervalBPFrame = 2;
	interCompressionCfgV30.struNormalHighRecordPara.byVideoEncType = 1;
	interCompressionCfgV30.struNormalHighRecordPara.byAudioEncType = 1;
	interCompressionCfgV30.struNormalHighRecordPara.byres[0] = 1;

	/*sub stream*/
	interCompressionCfgV30.struNetPara.byStreamType = 1;
	interCompressionCfgV30.struNetPara.byResolution = 1;
	interCompressionCfgV30.struNetPara.byBitrateType = 1;
	interCompressionCfgV30.struNetPara.byPicQuality = 2;
	interCompressionCfgV30.struNetPara.dwVideoBitrate = htonl(16);
	interCompressionCfgV30.struNetPara.dwVideoFrameRate = htonl(25);
	interCompressionCfgV30.struNetPara.wIntervalFrameI = htons(25);
	interCompressionCfgV30.struNetPara.byIntervalBPFrame = 2;
	interCompressionCfgV30.struNetPara.byVideoEncType = 1;
	interCompressionCfgV30.struNetPara.byAudioEncType = 1;
	interCompressionCfgV30.struNetPara.byres[0] = 1;
	#endif
	#if 0
	/*res*/
	interCompressionCfgV30.struNormalLowRecordPara.byStreamType = 1;
	interCompressionCfgV30.struNormalLowRecordPara.byResolution = 19;
	interCompressionCfgV30.struNormalLowRecordPara.byBitrateType = 1;
	interCompressionCfgV30.struNormalLowRecordPara.byPicQuality = 2;
	interCompressionCfgV30.struNormalLowRecordPara.dwVideoBitrate = htonl(16);
	interCompressionCfgV30.struNormalLowRecordPara.dwVideoFrameRate = htonl(25);
	interCompressionCfgV30.struNormalLowRecordPara.wIntervalFrameI = htons(25);
	interCompressionCfgV30.struNormalLowRecordPara.byIntervalBPFrame = 2;
	interCompressionCfgV30.struNormalLowRecordPara.byVideoEncType = 1;
	interCompressionCfgV30.struNormalLowRecordPara.byAudioEncType = 1;
	interCompressionCfgV30.struNormalLowRecordPara.byres[0] = 1;

	/*event*/
	interCompressionCfgV30.struEventRecordPara.byStreamType = 1;
	interCompressionCfgV30.struEventRecordPara.byResolution = 1;
	interCompressionCfgV30.struEventRecordPara.byBitrateType = 1;
	interCompressionCfgV30.struEventRecordPara.byPicQuality = 2;
	interCompressionCfgV30.struEventRecordPara.dwVideoBitrate = htonl(16);
	interCompressionCfgV30.struEventRecordPara.dwVideoFrameRate = htonl(25);
	interCompressionCfgV30.struEventRecordPara.wIntervalFrameI = htons(25);
	interCompressionCfgV30.struEventRecordPara.byIntervalBPFrame = 2;
	interCompressionCfgV30.struEventRecordPara.byVideoEncType = 1;
	interCompressionCfgV30.struEventRecordPara.byAudioEncType = 1;
	interCompressionCfgV30.struEventRecordPara.byres[0] = 1;
	#endif

	return 0;

}

int app_set_inter_compressioncfg_v30_api(const LPINTER_COMPRESSIONCFG_V30 info, int channel) {
	DEBUG("OK");
	if (info == NULL)
	{
		return -1;
	}
	if (channel > MAX_CHN_NUM || channel < 0)
	{
		return -1;
	}
	else
	{
		if (channel != 0)
		{
			channel -= 1;
		}
	}
	INTER_COMPRESSIONCFG_V30& interCompressionCfgV30 = *info;
	MainThread* pMainThread = MainThread::Instance();
	//const IpcSysJsonPara::KeyParam_t* pKeyParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::KeyParam_t>(IpcSysJsonPara::TYPE_KEY);
	const IpcSysJsonPara::KeyParam_t* pKeyParam = NULL;
	GetStructPtrM(pKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
	RSNetNew_SoleStreamset_t rsMainStreamGet;
	RSNetNew_SoleStreamset_t rsMainSubStreamBp;
	RSNetNew_SoleStreamset_t rsSubStreamGet;
	//main stream
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_MAINSTREAM_RS, &rsMainStreamGet, GET, sizeof(rsMainStreamGet), channel);
	rs_memcpy_s(&rsMainSubStreamBp, sizeof(RSNetNew_SoleStreamset_t), &rsMainStreamGet, sizeof(RSNetNew_SoleStreamset_t));
	DEBUG("<app-set-inter-compressioncfg-v30-api> HAIYI Res = %d\n",interCompressionCfgV30.struNormalHighRecordPara.byResolution);
	DEBUG("byVideoEncType = %d\n",interCompressionCfgV30.struNormalHighRecordPara.byVideoEncType);

	if(interCompressionCfgV30.struNormalHighRecordPara.byVideoEncType  == 10)
	{
		rsMainStreamGet.VideoEncType = VT_H265;
	}

	if(interCompressionCfgV30.struNormalHighRecordPara.byVideoEncType  == 1)
	{
		rsMainStreamGet.VideoEncType = VT_H264;
	}

	

	if(interCompressionCfgV30.struNormalHighRecordPara.byResolution == 19)//RES_1280_720_E
	{
		rsMainStreamGet.ResolutionsetIndex = 0;
	}
	else if (interCompressionCfgV30.struNormalHighRecordPara.byResolution == 20)//RES_1280_960_E
	{
		rsMainStreamGet.ResolutionsetIndex = 1;   
	}
	else if (interCompressionCfgV30.struNormalHighRecordPara.byResolution == 27)//RES_1920_1080_E
	{
		if(pKeyParam->SensorType == SENSOR_IMX274 || \
			pKeyParam->SensorType == SENSOR_OV12895_8M)
		{
			rsMainStreamGet.ResolutionsetIndex = 1;	
		}
		else
		{
			rsMainStreamGet.ResolutionsetIndex = 2;	
		}

	}
	else if (interCompressionCfgV30.struNormalHighRecordPara.byResolution == 30)//RES_2048_1536_E
	{
	
	}
	else if (interCompressionCfgV30.struNormalHighRecordPara.byResolution == 31)//RES_2048_2048_E
	{
		//
	}
	else if (interCompressionCfgV30.struNormalHighRecordPara.byResolution == 46 || interCompressionCfgV30.struNormalHighRecordPara.byResolution == 56)//RES_2304_1296_E
	{
	 	if(pKeyParam->SensorType == SENSOR_IMX274 || \
			pKeyParam->SensorType == SENSOR_OV12895_8M)
		{
			rsMainStreamGet.ResolutionsetIndex = 2;	
		}
		else
		{
			rsMainStreamGet.ResolutionsetIndex = 3;	
		}
	}
	else if(interCompressionCfgV30.struNormalHighRecordPara.byResolution == 40)//RES_MINI_3M
	{
		rsMainStreamGet.ResolutionsetIndex = 4;
	}
	else if (interCompressionCfgV30.struNormalHighRecordPara.byResolution == 41)//RES_2592_1520_E
	{
	 	if(pKeyParam->SensorType == SENSOR_IMX274 || \
			pKeyParam->SensorType == SENSOR_OV12895_8M)
		{
			rsMainStreamGet.ResolutionsetIndex = 3;	
		}
		else
		{
			rsMainStreamGet.ResolutionsetIndex = 5;	
		}
	}
	else if (interCompressionCfgV30.struNormalHighRecordPara.byResolution == 67)//RES_2592_1944_E
	{
		if(pKeyParam->SensorType == SENSOR_IMX335 || pKeyParam->SensorType == SENSOR_SC5235 )
		{
			rsMainStreamGet.ResolutionsetIndex = 6;
		}
		else
		{
			rsMainStreamGet.ResolutionsetIndex = 4;
		}	
	}
	else if (interCompressionCfgV30.struNormalHighRecordPara.byResolution == 66)//RES_3072_1728_E
	{
	 	rsMainStreamGet.ResolutionsetIndex = 5;
	}
	else if (interCompressionCfgV30.struNormalHighRecordPara.byResolution == 64)//RES_3840_2160_E
	{
	 	rsMainStreamGet.ResolutionsetIndex = 6;
	}
	else if (interCompressionCfgV30.struNormalHighRecordPara.byResolution == 50)//RES_720_720_E
	{
		rsMainStreamGet.ResolutionsetIndex = 0;
	}
	else if (interCompressionCfgV30.struNormalHighRecordPara.byResolution == 96)//RES_720_720_E
	{
		rsMainStreamGet.ResolutionsetIndex = 4;
	}

	if (interCompressionCfgV30.struNormalHighRecordPara.byBitrateType == 1)
	{
		rsMainStreamGet.BitrateType = 0;
	}
	else if (interCompressionCfgV30.struNormalHighRecordPara.byBitrateType == 0 )
	{
		rsMainStreamGet.BitrateType = 1;
	}

	rsMainStreamGet.VideoQuality = 5 - interCompressionCfgV30.struNormalHighRecordPara.byPicQuality;
	rsMainStreamGet.BitRateMode = ntohl(interCompressionCfgV30.struNormalHighRecordPara.dwVideoBitrate) >> 31;
	if (ntohl(interCompressionCfgV30.struNormalHighRecordPara.dwVideoBitrate) >> 31 == 0)
	{
    	if (ntohl(interCompressionCfgV30.struNormalHighRecordPara.dwVideoBitrate) >= 2 //MAIN_BITRATE_32k~MAIN_BITRATE_2048k
    		&& ntohl(interCompressionCfgV30.struNormalHighRecordPara.dwVideoBitrate) <= 23)
    	{
    		rsMainStreamGet.Bitrate = (MAIN_BitrateMode_E)(ntohl(interCompressionCfgV30.struNormalHighRecordPara.dwVideoBitrate) - 2);
    	}
    	else if(ntohl(interCompressionCfgV30.struNormalHighRecordPara.dwVideoBitrate) == 24)
    	{
    		rsMainStreamGet.Bitrate = MAIN_BITRATE_3072k;
    	}
    	else if(ntohl(interCompressionCfgV30.struNormalHighRecordPara.dwVideoBitrate) == 25)
    	{
    		rsMainStreamGet.Bitrate = MAIN_BITRATE_4096k;
    	}
    	else if (ntohl(interCompressionCfgV30.struNormalHighRecordPara.dwVideoBitrate) == 26)
    	{
    		rsMainStreamGet.Bitrate = MAIN_BITRATE_8192k;
    	}
#ifndef _SUPPORT_URMET_BITRATE_
    	else if (ntohl(interCompressionCfgV30.struNormalHighRecordPara.dwVideoBitrate) == 27)
        {
            rsMainStreamGet.Bitrate = MAIN_BITRATE_16384k;
        }
#endif
	}
	else
	{
		RS_S32 MainVideoBitrate = (ntohl(interCompressionCfgV30.struNormalHighRecordPara.dwVideoBitrate) & 0x7fffffff) / 1024;
		if (MainVideoBitrate <= 256)
		{
			rsMainStreamGet.CustomBitrate = 256;
		}
		else if (MainVideoBitrate >= 8192)
		{
			rsMainStreamGet.CustomBitrate = 8192;
		}
		else
		{
			rsMainStreamGet.CustomBitrate = MainVideoBitrate;
		}
	}

	switch(ntohl(interCompressionCfgV30.struNormalHighRecordPara.dwVideoFrameRate))
	{
		case 5:
			rsMainStreamGet.Fps = 1;
			break;
		case 6:
			rsMainStreamGet.Fps = 2;
			break;
		case 7:
			rsMainStreamGet.Fps = 4;
			break;
		case 8:
			rsMainStreamGet.Fps = 6;
			break;
		case 9:
			rsMainStreamGet.Fps = 8;
			break;
		case 10:
			rsMainStreamGet.Fps = 10;
			break;
		case 11:
			rsMainStreamGet.Fps = 12;
			break;
		case 14:
			rsMainStreamGet.Fps = 15;
			break;
		case 12:
			rsMainStreamGet.Fps = 16;
			break;
		case 15:
			rsMainStreamGet.Fps = 18;
			break;
		case 13:
			rsMainStreamGet.Fps = 20;
			break;
		case 16:
			rsMainStreamGet.Fps = 22;
			break;
		case 17:
			rsMainStreamGet.Fps = 25;
			break;
		case 18:
			rsMainStreamGet.Fps = 30;
			break;
		default:
			break;
	}

	#if 1
	if (interCompressionCfgV30.struNormalHighRecordPara.byAudioEncType == 2)//AT_G711A
	{
		rsMainStreamGet.AudioEncType = 0;
	}
	else if(interCompressionCfgV30.struNormalHighRecordPara.byAudioEncType == 1)//AT_G711U
	{
		rsMainStreamGet.AudioEncType = 1;
	}
	else if (interCompressionCfgV30.struNormalHighRecordPara.byAudioEncType == 6)
		//AT_G726_16K AT_G726_24K AT_G726_32K  AT_G726_40K
	{
		rsMainStreamGet.AudioEncType = 3;
		//rsMainStreamGet.AudioEncType = 4;
		//rsMainStreamGet.AudioEncType = 5;
		//rsMainStreamGet.AudioEncType = 6;
	}
	#endif
	
	rsMainStreamGet.IFrameInterval  = ntohs(interCompressionCfgV30.struNormalHighRecordPara.wIntervalFrameI);
	rsMainStreamGet.StructSize      = sizeof(rsMainStreamGet);
	rsMainStreamGet.ChannelMask    	= (0x01 << channel);
	if(memcmp(&rsMainSubStreamBp, &rsMainStreamGet, sizeof(RSNetNew_SoleStreamset_t)) != 0)
	{
		NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_MAINSTREAM_RS, &rsMainStreamGet, SET, sizeof(rsMainStreamGet), channel);
	}
	/*sub stream*/
	NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_SUBSTREAM_RS, &rsSubStreamGet, GET, sizeof(rsSubStreamGet), channel);
	rs_memcpy_s(&rsMainSubStreamBp, sizeof(RSNetNew_SoleStreamset_t), &rsSubStreamGet, sizeof(RSNetNew_SoleStreamset_t));
	DEBUG("<app-set-inter-compressioncfg-v30-api> Sub Stream HAIYI Res = %d\n",interCompressionCfgV30.struNetPara.byResolution);
	DEBUG("byVideoEncType = %d\n",interCompressionCfgV30.struNetPara.byVideoEncType);

	if(interCompressionCfgV30.struNetPara.byVideoEncType  == 10)
	{
		rsSubStreamGet.VideoEncType = VT_H265;
	}

	if(interCompressionCfgV30.struNetPara.byVideoEncType  == 1)
	{
		rsSubStreamGet.VideoEncType = VT_H264;
	}

	if(interCompressionCfgV30.struNetPara.byResolution == 2)//RES_176_144_E
	{
		//
	}
	else if (interCompressionCfgV30.struNetPara.byResolution == 6)//RES_320_240_E
	{
		rsSubStreamGet.ResolutionsetIndex = 0;
	}
	else if (interCompressionCfgV30.struNetPara.byResolution == 1)//RES_352_288_E
	{
		//
	}
	else if (interCompressionCfgV30.struNetPara.byResolution == 16)//RES_640_480_E
	{
		rsSubStreamGet.ResolutionsetIndex = 1;
	}
	else if(interCompressionCfgV30.struNetPara.byResolution == 19) // 720p
	{
		rsSubStreamGet.ResolutionsetIndex = 2;
	}
	else if(interCompressionCfgV30.struNetPara.byResolution == 27) //1080p
	{
		rsSubStreamGet.ResolutionsetIndex = 3;
	}
	else if(interCompressionCfgV30.struNetPara.byResolution == 13) //RES_480_480_E
	{
		rsSubStreamGet.ResolutionsetIndex = 0;
	}
	else if(interCompressionCfgV30.struNetPara.byResolution == 50) //RES_720_720_E
	{
		rsSubStreamGet.ResolutionsetIndex = 1;
	}
	if (interCompressionCfgV30.struNetPara.byBitrateType == 1)
	{
		rsSubStreamGet.BitrateType = 0;
	}
	else if (interCompressionCfgV30.struNetPara.byBitrateType == 0)
	{
		rsSubStreamGet.BitrateType = 1;
	}

	rsSubStreamGet.VideoQuality = 5 - interCompressionCfgV30.struNetPara.byPicQuality;
	rsSubStreamGet.BitRateMode = ntohl(interCompressionCfgV30.struNetPara.dwVideoBitrate) >> 31;
	if (ntohl(interCompressionCfgV30.struNetPara.dwVideoBitrate) >> 31 == 0)
	{
    	if (ntohl(interCompressionCfgV30.struNetPara.dwVideoBitrate) >= 2 && ntohl(rsSubStreamGet.Bitrate) <= 15)//SUB_BITRATE_32k~SUB_BITRATE_512k
    	{
    		rsSubStreamGet.Bitrate = (SUB_BitrateMode_E)(ntohl(interCompressionCfgV30.struNetPara.dwVideoBitrate ) + 1);
    	}
    	else if(ntohl(interCompressionCfgV30.struNetPara.dwVideoBitrate) == 17)
    	{
    		rsSubStreamGet.Bitrate = SUB_BITRATE_768k;
    	}
    	else if(ntohl(interCompressionCfgV30.struNetPara.dwVideoBitrate) == 19)
    	{
    		rsSubStreamGet.Bitrate = SUB_BITRATE_1024k;
    	}
    	else if(ntohl(interCompressionCfgV30.struNetPara.dwVideoBitrate) == 21)
    	{
    		rsSubStreamGet.Bitrate = SUB_BITRATE_1536k;
    	}
    	else if (htonl(interCompressionCfgV30.struNetPara.dwVideoBitrate) >= 23 && //SUB_BITRATE_2048k,SUB_BITRATE_3072k,SUB_BITRATE_4096k
    		htonl(interCompressionCfgV30.struNetPara.dwVideoBitrate) <= 25)
        {
            rsSubStreamGet.Bitrate = (SUB_BitrateMode_E)(htonl(interCompressionCfgV30.struNetPara.dwVideoBitrate) - 3);
        }
	}
	else
	{
		RS_S32 SubVideoBitrate = (ntohl(interCompressionCfgV30.struNetPara.dwVideoBitrate) & 0x7fffffff) / 1024;
		if (SubVideoBitrate <= 128)
		{
			rsSubStreamGet.CustomBitrate = 128;
		}
		else if (SubVideoBitrate >= 4096)
		{
			rsSubStreamGet.CustomBitrate = 4096;
		}
		else
		{
			rsSubStreamGet.CustomBitrate = SubVideoBitrate;
		}
	}

	switch(ntohl(interCompressionCfgV30.struNetPara.dwVideoFrameRate))
	{
		case 5:
			rsSubStreamGet.Fps = 1;
			break;
		case 6:
			rsSubStreamGet.Fps = 2;
			break;
		case 7:
			rsSubStreamGet.Fps = 4;
			break;
		case 8:
			rsSubStreamGet.Fps = 6;
			break;
		case 9:
			rsSubStreamGet.Fps = 8;
			break;
		case 10:
			rsSubStreamGet.Fps = 10;
			break;
		case 11:
			rsSubStreamGet.Fps = 12;
			break;
		case 14:
			rsSubStreamGet.Fps = 15;
			break;
		case 12:
			rsSubStreamGet.Fps = 16;
			break;
		case 15:
			rsSubStreamGet.Fps = 18;
			break;
		case 13:
			rsSubStreamGet.Fps = 20;
			break;
		case 16:
			rsSubStreamGet.Fps = 22;
			break;
		case 17:
			rsSubStreamGet.Fps = 25;
			break;
		case 18:
			rsSubStreamGet.Fps = 30;
			break;
		default:
			break;
			
	}
	
	rsSubStreamGet.IFrameInterval = ntohs(interCompressionCfgV30.struNetPara.wIntervalFrameI);
	rsSubStreamGet.StructSize	  	= sizeof(rsSubStreamGet);
	rsSubStreamGet.ChannelMask    	= (0x01 << channel);
	if(memcmp(&rsMainSubStreamBp, &rsSubStreamGet, sizeof(RSNetNew_SoleStreamset_t)) != 0)
	{
		NetInterface::Instance()->GetParamAdapter()->Adapter(PARAM_SUBSTREAM_RS, &rsSubStreamGet, SET, sizeof(rsSubStreamGet), channel);
	}
	#if 0//for DEBUG
	DEBUG("S MAIN: byStreamType:%d, byResolution:%d, byBitrateType:%d, byPicQuality:%d, dwVideoBitrate:%d, dwVideoFrameRate:%d", 
		interCompressionCfgV30.struNormalHighRecordPara.byStreamType, interCompressionCfgV30.struNormalHighRecordPara.byResolution, 
		interCompressionCfgV30.struNormalHighRecordPara.byBitrateType, interCompressionCfgV30.struNormalHighRecordPara.byPicQuality, 
		ntohl(interCompressionCfgV30.struNormalHighRecordPara.dwVideoBitrate), 
		ntohl(interCompressionCfgV30.struNormalHighRecordPara.dwVideoFrameRate));
	DEBUG("S MAIN: wIntervalFrameI:%d, byIntervalBPFrame:%d, byVideoEncType:%d, byAudioEncType:%d", 
		ntohs(interCompressionCfgV30.struNormalHighRecordPara.wIntervalFrameI), interCompressionCfgV30.struNormalHighRecordPara.byIntervalBPFrame,
		interCompressionCfgV30.struNormalHighRecordPara.byVideoEncType, interCompressionCfgV30.struNormalHighRecordPara.byAudioEncType);

	DEBUG("S SUB: byStreamType:%d, byResolution:%d, byBitrateType:%d, byPicQuality:%d, dwVideoBitrate:%d, dwVideoFrameRate:%d", 
		interCompressionCfgV30.struNetPara.byStreamType, interCompressionCfgV30.struNetPara.byResolution, interCompressionCfgV30.struNetPara.byBitrateType, 
		interCompressionCfgV30.struNetPara.byPicQuality, ntohl(interCompressionCfgV30.struNetPara.dwVideoBitrate), 
		ntohl(interCompressionCfgV30.struNetPara.dwVideoFrameRate));
	DEBUG("S SUB: wIntervalFrameI:%d, byIntervalBPFrame:%d, byVideoEncType:%d, byAudioEncType:%d", 
		ntohs(interCompressionCfgV30.struNetPara.wIntervalFrameI), interCompressionCfgV30.struNetPara.byIntervalBPFrame,
		interCompressionCfgV30.struNetPara.byVideoEncType, interCompressionCfgV30.struNetPara.byAudioEncType);
	#if 0
	DEBUG("RES: byStreamType:%d, byResolution:%d, byBitrateType:%d, byPicQuality:%d, dwVideoBitrate:%d, dwVideoFrameRate:%d", 
		interCompressionCfgV30.struNormalLowRecordPara.byStreamType, interCompressionCfgV30.struNormalLowRecordPara.byResolution, 
		interCompressionCfgV30.struNormalLowRecordPara.byBitrateType, interCompressionCfgV30.struNormalLowRecordPara.byPicQuality, 
		ntohl(interCompressionCfgV30.struNormalLowRecordPara.dwVideoBitrate), 
		ntohl(interCompressionCfgV30.struNormalLowRecordPara.dwVideoFrameRate));
	DEBUG("RES: wIntervalFrameI:%d, byIntervalBPFrame:%d, byVideoEncType:%d, byAudioEncType:%d", 
		ntohs(interCompressionCfgV30.struNormalLowRecordPara.wIntervalFrameI), interCompressionCfgV30.struNormalLowRecordPara.byIntervalBPFrame,
		interCompressionCfgV30.struNormalLowRecordPara.byVideoEncType, interCompressionCfgV30.struNormalLowRecordPara.byAudioEncType);

	DEBUG("EVENT: byStreamType:%d, byResolution:%d, byBitrateType:%d, byPicQuality:%d, dwVideoBitrate:%d, dwVideoFrameRate:%d", 
		interCompressionCfgV30.struEventRecordPara.byStreamType, interCompressionCfgV30.struEventRecordPara.byResolution, 
		interCompressionCfgV30.struEventRecordPara.byBitrateType, interCompressionCfgV30.struEventRecordPara.byPicQuality, 
		ntohl(interCompressionCfgV30.struEventRecordPara.dwVideoBitrate), ntohl(interCompressionCfgV30.struEventRecordPara.dwVideoFrameRate));
	DEBUG("EVENT: wIntervalFrameI:%d, byIntervalBPFrame:%d, byVideoEncType:%d, byAudioEncType:%d", 
		ntohs(interCompressionCfgV30.struEventRecordPara.wIntervalFrameI), interCompressionCfgV30.struEventRecordPara.byIntervalBPFrame,
		interCompressionCfgV30.struEventRecordPara.byVideoEncType, interCompressionCfgV30.struEventRecordPara.byAudioEncType);
	#endif
	
	#endif
	return 0;
}

int app_get_inter_showstring_v30_api(LPINTER_SHOWSTRING_V30 info, int channel) {
	DEBUG("OK");
    INTER_SHOWSTRING_V30& interShowStringV30 = *info;
    interShowStringV30.dwSize = htonl(sizeof(interShowStringV30));

    rs_strncpy_s(interShowStringV30.struStringInfo[0].sString, sizeof(interShowStringV30.struStringInfo[0].sString), " ", 88-1);
    interShowStringV30.struStringInfo[0].dwShowString = htonl(1);
    interShowStringV30.struStringInfo[0].wShowStringTopLeftX = htons(50);
    interShowStringV30.struStringInfo[0].wShowStringTopLeftY = htons(50);

    return 0;
}

int app_set_inter_showstring_v30_api(const LPINTER_SHOWSTRING_V30 info, int channel) {
	DEBUG("OK");
    //INTER_SHOWSTRING_V30& interShowStringV30 = *info;
    return -1;
}

int app_get_inter_alarmincfg_v30_api(LPINTER_ALARMINCFG_V30 info, int alarm_number) {
	DEBUG("OK");
    INTER_ALARMINCFG_V30& interAlarmInCfgV30 = *info;
    interAlarmInCfgV30.dwSize = htonl(sizeof(interAlarmInCfgV30));
    return 0;
}

int app_set_inter_alarmincfg_v30_api(const LPINTER_ALARMINCFG_V30 info, int alarm_number) {
	DEBUG("OK");
    //INTER_ALARMINCFG_V30& interAlarmInCfgV30 = *info;
    return -1;
}

int app_get_inter_alarmoutcfg_v30_api(LPINTER_ALARMOUTCFG_V30 info, int alarm_number) {
	DEBUG("OK");
    INTER_ALARMOUTCFG_V30& interAlarmOutCfgV30 = *info;
    interAlarmOutCfgV30.dwSize = htonl(sizeof(interAlarmOutCfgV30));
    return 0;
}

int app_set_inter_alarmoutcfg_v30_api(const LPINTER_ALARMOUTCFG_V30 info, int alarm_number) {
	DEBUG("OK");
    //INTER_ALARMOUTCFG_V30& interAlarmOutCfgV30 = *info;
    return -1;
}

int app_get_inter_exception_v30_api(LPINTER_EXCEPTION_V30 info) {
	DEBUG("OK");
    INTER_EXCEPTION_V30& interExceptionV30 = *info;
    interExceptionV30.dwSize = htonl(sizeof(interExceptionV30));
    return 0;
}

int app_set_inter_exception_v30_api(const LPINTER_EXCEPTION_V30 info) {
	DEBUG("OK");
   // INTER_EXCEPTION_V30& interExceptionV30 = *info;
    return -1;
}

int app_get_inter_record_v30_api(LPINTER_RECORD_V30 info) {
	DEBUG("OK");
    INTER_RECORD_V30& interRecordV30 = *info;
    interRecordV30.dwSize = htonl(sizeof(interRecordV30));
    return 0;
}

int app_set_inter_record_v30_api(const LPINTER_RECORD_V30 info) {
	DEBUG("OK");
    //INTER_RECORD_V30& interRecordV30 = *info;
    return -1;
}

int app_set_inter_timecfg_api(const LPINTER_TIME info)
{
	DEBUG("OK");

	DateTime_t stCurTime{};
	stCurTime.year	= ntohl(info->dwYear);
	stCurTime.month	= ntohl(info->dwMonth);
	stCurTime.day	= ntohl(info->dwDay);
	stCurTime.hour	= ntohl(info->dwHour);
	stCurTime.minute = ntohl(info->dwMinute);
	stCurTime.second = ntohl(info->dwSecond);

	if(false == SysTimeManage::SetSysTime(&stCurTime))
	{
		return -1;
	}

	return 0;
}
#ifdef _MSC_VER
#  pragma warning(default: 4996)
#endif
