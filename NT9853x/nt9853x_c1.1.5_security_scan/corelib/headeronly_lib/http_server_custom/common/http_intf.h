#ifndef __http_intf_h__
#define __http_intf_h__
#include <http_server_custom/common/RSIPCProtocol.h>
#include <vector>
typedef enum _http_ret_code_e_
{
    OK               = 0,
	NotFound         = -1,
	NotImplemented   = -2,
	BadRequest       = -3,
    NoContent        = -4,
    MovedPermanently = -5, 
    Unauthorized     = -6,
    Forbidden        = -7,  
    InternalServErr  = -8
}HttpRetCode_E;

typedef struct _http_function_s_
{
	unsigned int private_http_protocol:1;//1:enable, 0:disable
	unsigned int lorex_http_protocol:1;//1:enable, 0:disable
	unsigned int onvif_http_protocol:1;//1:enable, 0:disable
	unsigned int recordplayback_http_protocol:1;//1:enable, 0:disable
	unsigned int push_info_control_protocol:1;//1:enable,0:disable
	unsigned int pintron_protocol:1;//1:enable,0:disable
	unsigned int sunapi_protocol:1;//1:enable,0:disable
	unsigned int Control4_protocol:1;//1:enable,0:disable
}HttpFunSwitch_t;

namespace hl
{
	namespace http_server_custom
	{
		void HttpFunctionSwitch(HttpFunSwitch_t& hfs);
		char HttpCameraParamConfig(std::vector<Web_Camera_t>& wct, web_channel_t& pmsk, char serOrget);
		char HttpVideoColorConfig(std::vector<Web_VideoColor_t>& wct, web_channel_t& pmsk, char serOrget);
		char HttpLiveConfig(std::vector<Web_LiveGeneral_t>& wct, char serOrget);
		char HttpOSDConfig(std::vector<Web_OSD_t>& wct, web_channel_t& pmsk, char serOrget);
		char HttpOSDSConfig(std::vector<Web_OSD_t>& wct, web_channel_t& pmsk, char serOrget);

		char HttpVideoCoverConfig(std::vector<Web_VideoCover_t>& wct, web_channel_t& pmsk, char serOrget);
		char HttpROIConfig(std::vector<Web_ROI_t>& wct, web_channel_t& pmsk, char serOrget);
		char HttpStreamUriConfig(std::vector<Web_StreamUri_t>& wct, char serOrget);
		char HttpMainStreamConfig(std::vector<Web_MainStream_t>& wct, web_channel_t& pmsk, char serOrget);
		char HttpSubStreamConfig(std::vector<Web_SubStream_t>& wct, web_channel_t& pmsk, char serOrget);
		char HttpMobileStreamConfig(std::vector<Web_MobileStream_t>& wct, web_channel_t& pmsk, char serOrget);
		char HttpAudioConfig(std::vector<Web_Audio_t>& wct, web_channel_t& pmsk, char serOrget);
		char HttpNetBaseConfig(std::vector<Web_NetBase_t>& wct, char serOrget);
		char HttpDDNSConfig(std::vector<Web_DDNS_t>& wct, char serOrget);
		char HttpEmailConfig(std::vector<Web_Email_t>& wct, char serOrget);
		char HttpP2PConfig(std::vector<Web_NetP2P_t>& wct, char serOrget);
		char HttpRTSPConfig(std::vector<Web_NetRtsp_t>& wct, char serOrget);
		char HttpFTPConfig(std::vector<Web_NetFtp_t>& wct, char serOrget);
		char HttpIOAlarmConfig(std::vector<Web_IOAlarm_t>& wct, web_channel_t& pmsk, char serOrget);
		char HttpMotionConfig(std::vector<Web_Motion_t>& wct, web_channel_t& pmsk, char serOrget);
		char HttpPerimLineConfig(std::vector<Web_PerimLine_t>& wct, web_channel_t& pmsk, char serOrget);
		char HttpPerimeterConfig(std::vector<Web_Perimeter_t>& wct, web_channel_t& pmsk, char serOrget);
		char HttpSODAlarmConfig(std::vector<Web_Osc_t>& wct, web_channel_t& pmsk, char serOrget);
		char HttpPDFDCCAlarmConfig(std::vector<Web_PDFDCC_t>& wct, web_channel_t& pmsk, char serOrget, char PDFDCCflag);//0:PD/1:FD/2:CC
		char HttpODAlarmConfig(std::vector<Web_ODAlarm_t>& wct, web_channel_t& pmsk, char serOrget);
		char HttpGeneralRecConfig(std::vector<Web_RecGeneral_t>& wct, web_channel_t& pmsk, char serOrget);
		char HttpSmartRecConfig(std::vector<Web_RecSmart_t>& wct, web_channel_t& pmsk, char serOrget);
		char HttpScheduleConfig(std::vector<Web_Schedule_t>& wct, web_channel_t& pmsk, char serOrget);
		char HttpSystemInfoConfig(std::vector<Web_SysGeneral_t>& wct, char serOrget);
		char HttpUserInfoConfig(std::vector<Web_Users_t>& wct, char serOrget);
		char HttpNTPConfig(std::vector<Web_SysNtp_t>& wct, char serOrget);
		char HttpDSTConfig(std::vector<Web_SysDst_t>& wct, char serOrget);
		char HttpDeviceInfoConfig(std::vector<Web_OldDeviceInfo_t>& wct, char serOrget);
		char HttpDevStorageConfig(std::vector<Web_DeviceStorage_t>& wct, char serOrget);
		char HttpIPFilterConfig(std::vector<Web_IPFilter_t>& wct, char serOrget);
		char HttpimageDefaultParamConfig(std::vector<Web_Camera_t>& wct, char serOrget);
		char HttpcolorDefaultConfig(std::vector<Web_VideoColor_t>& wct, char serOrget);
		char HttprebootConfig(char serOrget);
		char HttpLoadDefaultConfig(std::vector<Web_LoadDefault_t>& wct, char serOrget);
		char HttpGetAlarmInfoConfig(Web_AlarmInfoReq_t& Alarm, char serOrget);
		char HttpPtzCtrlConfig(std::vector<Web_PtzCtrl_t>& wct, char serOrget);
		char HttpsnapshotConfig(void*& Ptr, unsigned char& streamtype, unsigned int& size, char serOrget);
		char HttpLoginConfig(Web_AuthorParam_t* Author, int& ret);//0 success  -1 user error  -2 password error
		char HttpGetDeviceInfoConfig(std::vector<Web_DeviceInfo_t>& wct, char serOrget);
		char HttpChannelConfig(std::vector<Web_ChannelConfig_t>& wct, web_channel_t& channel, char serOrget);
		char HttpsnapshotConfig(void*& Ptr, Web_SnapInfo_t& snapinfo, char serOrget);

#if 1
		signed char HttpLorexOutputResolutionConfig(void*& Ptr, char serOrget);
		signed char HttpLorexCheckTimezoneConfig(void*& Ptr, char serOrget);
		signed char HttpLorexDeviceStatusConfig(void*& Ptr, char serOrget);
		signed char HttpLorexPtzCtrlConfig(void*& Ptr, char serOrget);
		signed char HttpLorexDeviceConfig(void*& Ptr, char serOrget);
		signed char HttpLorexChannelConfig(void*& Ptr, char serOrget);
		signed char HttpLorexEnvConfig(void*& Ptr, char serOrget);
		signed char HttpLorexPairConfig(void*& Ptr, char serOrget);
		signed char HttpLorexGetChannelSettingsConfig(void*& Ptr, char serOrget);
		signed char HttpLorexUpdateChannelSettingConfig(void*& Ptr, char serOrget);
		signed char HttpLorexRemoteCtrlConfig(void*& Ptr, char serOrget);
		signed char HttpLorexMediaFileConfig(void*& Ptr, char serOrget);
		signed char HttpLorexMediaFileNumsConfig(void*& Ptr, char serOrget);
		signed char HttpLorexUserInfoConfig(void*& Ptr, char serOrget);
		signed char HttpLorexPrivSettingsConfig(void*& Ptr, char serOrget);
		signed char HttpLorexRecordingConfig(void*& Ptr, char serOrget);
		signed char HttpLorexGetPictureConfig(void*& Ptr, char serOrget);
		signed char HttpLorexCheckFirmwareConfig(void*& Ptr, char serOrget);
		signed char HttpLorexUpgradeFirmwareConfig(void*& Ptr, char serOrget);
		signed char HttpLorexTimeZoneConfig(void*& Ptr, char serOrget);
#endif

		char HttpP2pGetPushList(std::vector<Web_PushInfo_t>& vpt);
		char HttpP2pDeletePushList(std::vector<Web_PushInfo_t>& vpt, bool allflag);

		char HttpGetRecodList(std::vector<Web_RecordList_t>& rlist, Web_GetRecordReq_t& req);
		char HttpGetsyslog(std::vector<Web_Log_t>& wct, Web_Search_Log_t& req, char serOrget);
		char HttpGetAlarmState(unsigned char& alarmType, unsigned char& alarmState, char action);
		int  HttpSaveCustomParam_intf(const char* buf, int len, char action);
		char HttpAccessToken(Web_TokenInfo_t& tokeninfo);
		char HttpAlarmOutControlConfig(Web_AlarmOut_t& alarmout, char action);
		char HttpSearchSmartCountConfig(Web_SearchSmartCountReq_t* pSearchSmartCountReq, Web_SearchSmartCountResp_t* pSearchSmartCountResp);
		char HttpGetVideoImageConfig(void*& Ptr, unsigned int& size);
		char IsUnauthorized();
		char IsIpcOnvifEnable();
		char IsOnvifDevAuthorization();
	}
}

#endif // __mini_http_h__

