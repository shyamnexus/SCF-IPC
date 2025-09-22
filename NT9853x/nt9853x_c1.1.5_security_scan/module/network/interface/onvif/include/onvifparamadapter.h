/********************************************************
  File name: onvifparamadpter.h
  Author:cxl
  Date: 2015/11/18
  Description: onvif  
********************************************************/
#ifndef _RS_ONVIFPARAMADPTER_H_
#define _RS_ONVIFPARAMADPTER_H_
#ifdef USE_IOSERVICE_POOL
#include <boost/asio/steady_timer.hpp>
#include "ioservice_pool.h"
#else
#include <hl/net_driver.h>
#endif

#include "onvifIpcLib.h"
#include "commontype.h"
#include "pub_media.h"
#include "serverapi.h"

/* typedef struct
{
	RS_S32 chNo;
	RS_S32 SpeedOrIndex;
	RS_S32 point;
	RS_S32 flag;
	RS_S8 *username;
	RS_S32  curiseTime;
	RS_S32  lineSpeed;
	RS_S32  curiseMode;
	RS_S32  x;
	RS_S32  y;
	RS_S32  w;
	RS_S32  h;
}RsOnvifPtzCrlInfo_t; */

typedef enum onvif_int_type_e
{
	INT_TYPE_PID = 0,
	INT_TYPE_LCD,
	INT_TYPE_SOD,
	INT_TYPE_CC,
	INT_TYPE_SMD,
    INT_TYPE_DLPD = 5,
	INT_TYPE_DLFD,
	INT_TYPE_HEATMAP,
	INT_TYPE_CD,
	INT_TYPE_QD,
	INT_TYPE_LPD = 10,	
	INT_TYPE_FR,	
	INT_TYPE_MD,
	INT_TYPE_OD,
	INT_TYPE_INTRUSION,
	INT_TYPE_REGIONENTRANCE = 15,
	INT_TYPE_REGIONEXITING,
    INT_TYPE_MAX,

}ONVIF_INT_TYPE_E;

typedef enum _ptz_preset_tour_operation_
{
	PTZPresetTourOperation__Start = 0,
	PTZPresetTourOperation__Stop = 1,
	PTZPresetTourOperation__Pause = 2,
	PTZPresetTourOperation__Extended = 3
}PTZ_PRESET_TOUR_OPERATION;

#ifdef USE_IOSERVICE_POOL
class OnvifParamAdpter;
class OnvifPtzTimer
{
public:
	OnvifPtzTimer(OnvifParamAdpter *pOnvifParam): handle_timer(IoSThreadPool::get_io_service()),
		_stop(0), _timeout(0), _pOnvifParam(pOnvifParam) {}
	~OnvifPtzTimer() 
	{
		stop_timer();		
	}

	void start_timer();
	void on_timer();
	void restart_timer(int timeout);
	void stop_timer();
private:
	boost::asio::steady_timer handle_timer;
	unsigned char _stop;
	int _timeout;
	OnvifParamAdpter* _pOnvifParam;
};
#endif

class OnvifParamAdpter
{
	typedef enum _config4type_e_
	{
		C4T_VIDEO_ENCODE_OPTIONS,
		C4T_VIDEO_ENCODE2_OPTIONS,
		C4T_VIDEO_ENCODE_BUTTON,
	}OC4T_E;

#ifndef USE_IOSERVICE_POOL
struct _onvif_async_call_;
typedef ho::net_service2<_onvif_async_call_> OnvifService;
#endif

public:
    static OnvifParamAdpter* Instance();

	RS_BOOL		m_bOnvifTestToolRebootflag;
    RS_VOID InitOnvifServer();
    RS_VOID CheckOnvifServerStatus();
    RS_S32 SendAlarmInfo(unsigned int u32AlarmChn,ONVIF_ALARM_TYPE_E alarmType, int state, unsigned int u32AlarmInChn);
    RS_U8 *GetOnvifVersion()        { return u8OnvifVersion;}
    RS_S32 msgOnvifProcessGet(RS_S32 s32Type, RS_VOID *pvData, RS_S32 s32Len, RS_VOID *pvRecvData, RS_S32 s32RecvLen);
    RS_S32 msgOnvifProcessSet(RS_S32 s32Type, RS_VOID *pvData, RS_S32 s32Len, RS_VOID *pvRecvData, RS_S32 s32RecvLen);
    RS_S32 msgOnvifProcessInsert(RS_S32 s32Type, RS_VOID *pvData, RS_S32 s32Len, RS_VOID *pvRecvData, RS_S32 s32RecvLen);
    RS_S32 msgOnvifProcessModify(RS_S32 s32Type, RS_VOID *pvData, RS_S32 s32Len, RS_VOID *pvRecvData, RS_S32 s32RecvLen);
    RS_S32 msgOnvifProcessDelete(RS_S32 s32Type, RS_VOID *pvData, RS_S32 s32Len, RS_VOID *pvRecvData, RS_S32 s32RecvLen);
    RS_S32 msgOnvifProcessControl(RS_S32 s32Type, RS_VOID *pvData, RS_S32 s32Len, RS_VOID *pvRecvData, RS_S32 s32RecvLen);

	RS_VOID RunPtzForDF(RS_S32 chnnum ,RS_S32 operateType, RS_S32 poRS_S32, RS_S32 speedX, RS_S32 speedY, RS_S32 zoomSpeed, RS_VOID *ptzinfo);
	RS_VOID RunPtzForAF(RS_S32 s32Cmd, RS_S32 s32Index, RS_S32 s32Param2);
	RS_VOID RunPtzForDome(RS_S32 operateType, RS_S32 poRS_S32, RS_S32 speedX, RS_S32 speedY, RS_S32 zoomSpeed, RS_VOID *ptzinfo);
	RS_VOID RunPtzCmd(RS_S32 chnnum , RS_S32 operateType, RS_S32 point, RS_S32 speedX, RS_S32 speedY, RS_S32 zoomSpeed, RS_VOID * ptzinfo = NULL);

#ifdef USE_IOSERVICE_POOL	
	void SetIsGetPtzStopCmd(RS_BOOL bVal) {m_isGetPtzStopCmd=bVal;}
	RS_BOOL GetIsGetPtzStopCmd(void) {return m_isGetPtzStopCmd;}

private:
	OnvifPtzTimer m_onvifPtzTimer;
#endif

private:
	OnvifParamAdpter();
	~OnvifParamAdpter();

	RS_S32 GetDevInfo(ONVIF_DEVICE_INFO_TYPE *pDevInfo);
	RS_S32 GetHostName(ONVIF_HOST_NAME_INFO_TYPE *pHostNameInfo);
	RS_S32 SetHostName(ONVIF_HOST_NAME_INFO_TYPE *pHostNameInfo);
	RS_S32 SetSysDateTime(ONVIF_TIME_INFO_TYPE* data);
	RS_S32 GetSysDateTime(ONVIF_TIME_INFO_TYPE* data);
	RS_S32 GetRtspInfo(ONVIF_RTSP_INFO_TYPE *pRtspInfo);
	RS_S32 GetImageRange(ONVIF_COLOR_OPTIONS_INFO_TYPE *pimagerange);
	RS_S32 GetMotionConfig(ONVIF_MOTION_CONFIG_TYPE *motionCfg,int Chnnum);
	RS_S32 SetMotionConfig(ONVIF_MOTION_CONFIG_TYPE *motionCfg,int Chnnum);
	#ifndef __PLATFORM_MTK_SSC335X__
	RS_S32 DelMotionConfig(ONVIF_MOTION_CONFIG_TYPE *motionCfg);
	#endif
	RS_S32 GetSnapUrlInfo(ONVIF_SNAP_INFO_TYPE *pSnapUrlInfo,char *ProfileToken);

	RS_S32 OnvifRestionConvert(RS_S32 s32Res, RS_BOOL isSet2Onvif);
	RS_S32 GetVideoStreamRange(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE *pGetVideoOptions, int chno);
	RS_S32 GetVideoStreamRange2(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE *pGetVideoOptions, int chno);
	
	RS_S32 GetVideoStreamInfo(ONVIF_VIDEO_ENCODE_TYPE *pGetVideoStream, int chno);
	RS_S32 SetVideoStreamInfo(ONVIF_VIDEO_ENCODE_TYPE *pSetVideoStream, int chno);
	RS_S32 GetAudioEncodeOptions(ONVIF_AUDIO_ENCODE_OPTIONS_TYPE *pGetAudioEncodeOptions);
	RS_S32 GetAudioStreamInfo(ONVIF_AUDIO_ENCODE_TYPE *pGetAudioStream);
	RS_S32 SetAudioStreamInfo(ONVIF_AUDIO_ENCODE_TYPE *pSetAudioStream);
	RS_S32 GetVideoStreamNum();
	RS_S32 GetVideoRotateParam(ONVIF_VIDEO_MAX_AREA_TYPE *pGetVideoRotate);
	RS_S32 SetVideoRotateParam(ONVIF_VIDEO_MAX_AREA_TYPE *pSetVideoRotate);
	
	RS_S32 GetVideoRotateRangeParam(ONVIF_VIDEO_SOURCE_OPTIONS_TYPE *pGetVideoRotateRange);
	RS_S32 GetImagingParam(ONVIF_COLOR_INFO_TYPE *pimage);	
	RS_S32 SetImagingParam(ONVIF_COLOR_INFO_TYPE *pimage);
	RS_S32 GetStreamUri(ONVIF_RTSP_URL_INFO_TYPE *pUrlInfo, ONVIF_RTSP_URL_INFO_TYPE *pRtspInfo);	
	RS_S32 GetNTP(ONVIF_NTP_INFO_TYPE *pGsm);	
	RS_S32 SetNTP(ONVIF_NTP_INFO_TYPE *pGsm);
	RS_S32 SetNetInfo(ONVIF_NET_CONFIG_INFO_TYPE *pNetInfo);
	RS_S32 SetNetDnsInfo(ONVIF_NET_CONFIG_INFO_TYPE *pNetInfo);
	RS_S32 GetVideoMaxArea(ONVIF_VIDEO_MAX_AREA_TYPE *pVideoMaxArea);
	RS_S32 SetVideoMaxArea(ONVIF_VIDEO_MAX_AREA_TYPE *pVideoMaxArea);
	 
	RS_S32 GetRecordConfig(ONVIF_RECORDJOB_CFG_INFO_TYPE *pRecordCfg,int chno);
	RS_S32 SetRecordConfig(ONVIF_RECORDJOB_CFG_INFO_TYPE *pRecordCfg);
	RS_S32 GetRecordTime(ONVIF_RECORD_TIME_INFO_TYPE *pRecvTime);
	RS_S32 GetRecordCHNNUM(int * pvRecvData);
	
	RS_S32 GetSometimeRecordTime(ONVIF_RECORD_TIME_SET_INFO *pGetTime,ONVIF_RECORD_TIME_INFO_TYPE *pChooseTime);
	RS_S32 GetMediaAttributes(time_t *pvData,ONVIF_MediaAttributes *pvRecvData);
	#ifndef __PLATFORM_NT9856X__
	RS_S32 GetLineCrossingCountConfig(ONVIF_CROSSINGS_TYPE *pvData, int Chnnum);
	RS_S32 GetFieldDetectionConfig(ONVIF_FIELDS_TYPE *pvData, int Chnnum);
	RS_S32 GetLinedetectionConfig(ONVIF_FIELDS_TYPE *pvRecvData, int Chnnum);
	RS_S32 GetFaceRecorgnizeConfig(ONVIF_FACERECORGNIZE_TYPE *pvRecvData,int Chnnum);
	RS_S32 GetLicenseRecorgnizeConfig(ONVIF_LICENSERECORGNIZE_TYPE *pvRecvData,int Chnnum);
	RS_S32 setLinecrossingCountsensitive(int value,int Chnnum);
	RS_S32 setFieldetectionSensitive(int value, int Chnnum);
	RS_S32 setLinedetectionConfig(ONVIF_FIELD_TYPE *pvData, int Chnnum);
	RS_S32 setLinedetectionSensitive(int value, int Chnnum);
	RS_S32 setLinecrossingCountconfig(ONVIF_CROSSING_TYPE *pvRecvData, int Chnnum);
	RS_S32 setFieldetectionConfig(ONVIF_FIELD_TYPE *pvRecvData, int Chnnum);
	RS_S32 SetFacerecorgnizeConfig(ONVIF_FACERECORGNIZE_TYPE *pvRecvData, int Chnnum);
	RS_S32 SetLicenserecorgnizeConfig(ONVIF_LICENSERECORGNIZE_TYPE *pvRecvData, int Chnnum);
	#endif
	RS_S32 DelIntMembers(char **pvRecvData, int s32RecvLen, int Chnnum);

	RS_S32 GetUrl(ONVIF_REPLAY_URI_INFO_TYPE *pGetUrl,int chno);
	RS_S32 GetSdRecAbility(ONVIF_IPC_COMPATIBLE_SDRECORD_INFO_TYPE *pGetSdRecord);
	RS_S32 GetOsdInfo(ONVIF_OSD_CFG_INFO_TYPE * pGetOsdinfo);
	RS_S32 SetOsdInfo(ONVIF_OSD_CFG_INFO_TYPE * pSetOsdinfo,int Chnnum);
	RS_S32 NetCfgDelaySet(ONVIF_NET_CONFIG_INFO_TYPE *pNetInfo);
	RS_S32 GetNetInfo(ONVIF_NET_CONFIG_INFO_TYPE *pNetInfo);				
	RS_S32 GetUserInfo(ONVIF_USER_INFO_TYPE *pUserInfo);
	RS_S32 CreateUserInfo(ONVIF_USER_INFO_TYPE *pUserInfo);
	RS_S32 ModifyUserInfo(ONVIF_USER_INFO_TYPE *pUserInfo);
	RS_S32 DelUserInfo(ONVIF_USER_INFO_TYPE *pUserInfo);
	RS_S32 GetRelayOutput(ONVIF_RELAY_OUTPUT_TYPE *pRelayOutput);
	RS_S32 SetRelayOutput(ONVIF_RELAY_OUTPUT_TYPE *pRelayOutput);
	RS_S32 GetRelayInput(ONVIF_RELAY_INPUT_TYPE *pRelayInput);
	RS_S32 SetRelayInput(ONVIF_RELAY_INPUT_TYPE *pRelayInput);
	RS_S32 GetDiscoveryMode(ONVIF_DISCOVERY_MODE_TYPE *pDiscoveryMode);
	RS_S32 SetDiscoveryMode(ONVIF_DISCOVERY_MODE_TYPE *pDiscoveryMode);
	RS_S32 GetDeviceScope(ONVIF_DEVICE_SCOPE * pDeviceScope);
	RS_S32 SetDeviceScope(ONVIF_DEVICE_SCOPE * pDeviceScope);
	RS_S32 ResetFactory(RS_S8 IsSoft);	
	RS_S32 RestartOnvifScan();
	//RS_VOID RunPtzCmd(RS_S32 operateType, RS_S32 point, RS_S32 speedX, RS_S32 speedY, RS_S32 zoomSpeed);
	RS_S32 GetIPCCapability(ONVIF_IPC_Capability_TYPE *pRecvData);
	RS_S32 GetMasksInfo(ONVIF_Mask_CFG_INFO_TYPE * pMasksInfo,int chno);
	RS_S32 SetMasksInfo(ONVIF_Mask_CFG_INFO_TYPE * pMasksInfo,int Chnnum);
	//RS_S32 StartMulticast(ONVIF_MULTICAST_STREAM_TYPE * pstStreamType);
	//RS_S32 StopMulticast(unsigned char profile);
	RS_S32 GetAudioOutputInfo(ONVIF_AUDIO_OUTPUT_TYPE * pAudioInfo);
	RS_S32 SetAudioOutputInfo(ONVIF_AUDIO_OUTPUT_TYPE * pAudioInfo);
	RS_S32 GetAudioOutputOptionInfo(ONVIF_AUDIO_OUTPUT_OPTIONS_TYPE * pAudioInfo);

	RS_S32 GetMetadata(ONVIF_METADATA_INFO_TYPE *pMetadata);
	RS_S32 SetMetadata(ONVIF_METADATA_INFO_TYPE *pMetadata);

	RS_S32 GetFWUpgradeinfo(ONVIF_TYPE_INFO_E *pvData, ONVIF_START_FIRMWARE_UPGRADE_TYPE *pMetadata);
	RS_VOID Tokengeneration(char* ptrtoken);
	RS_S32 GetRecordEventList(ONVIF_RECORD_SEARCH_INFO * pvData, void *pvRecvData);
	/*Onvif Preset*/
	RS_S32 GetPresetPointInfo(ONVIF_PRESET_INFO_TYPE *PresetInfo);
	RS_S32 SetPresetPointInfo(PRESET_ITEM_TYPE *PresetInfo);
	RS_S32 GotoPresetPoint(PRESET_ITEM_TYPE *PresetInfo);
	RS_S32 DelPresetPoint(char *PresetToken);
	RS_VOID GetPTZStatusInfo(ONVIF_PTZ_SPEED_TYPE *pvRecvData);
    RS_VOID ChangeCharBit(RS_U8 *c);
    RS_S32 GetOnvifTimeZone(const RS_S8* pTzStr);
    RS_S32 GetOnvifTimeZoneStr(RS_S32 tz , RS_S8* pTzStr, int ptz_sz);
    RS_U8 GetOnvifBitrate(RS_S32 bitrate, MENC_STREAM_TYPE_E mst);
    RS_S32 CheckNetPortInfo(ONVIF_NET_CONFIG_INFO_TYPE *pNetInfo);
    
    RS_S32 SquareTransformation(unsigned char *big, unsigned char *small, int bDirection);

    RS_S32 msgMainStreamEncodeConfig(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE *pstGetVideoOptions, RS_S32 s32Type,int ChnNum);
    RS_S32 msgSubStreamEncodeConfig(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE *pstGetVideoOptions, RS_S32 s32Type,int ChnNum);
    RS_S32 msgMobileStreamEncodeConfig(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE *pstGetVideoOptions, RS_S32 s32Type,int ChnNum);
    RS_S32 msgAllStreamEncodeConfig(ONVIF_VIDEO_ENCODE_OPTIONS_TYPE *pstGetVideoOptions, RS_S32 s32Type);
    RS_VOID checkOnvifPtzTimeout(RS_S32 timeOut);
	RS_VOID SetSynchronizationPoint(ONVIF_RTSP_URL_INFO_TYPE *pRtspUrlinfo);

	/*lwk*/
	#ifdef __RS_DOME__
	RS_S32 InitPresetTourMap();
	RS_S32 CreatePresetTour(RS_VOID *pvRecvData, size_t s32RecvLen);
	RS_S32 DelPreseTourLine(char *pPresetTourToken);
	RS_S32 ModifyPresetTour(ONVIF_PRESET_TOUR_TYPE *pvData);
	RS_S32 OperatePresetTour(char *pPresetTourToken, int operation);
	RS_S32 GetPresetTour(ONVIF_PRESET_TOUR_INFO_TYPE *pPresetTour);
	RS_S32 stopPresetTour();
	#endif
public:
	#ifdef __RS_DOME__
	RS_S32 updatePresetTour();
	#endif
private:
    static RS_VOID *NetCfgDelaySetThread(RS_VOID* para);
    static RS_VOID *OnvifScanThreadProbe(RS_VOID* para);
    static RS_VOID *OnvifScanThreadHelloBye(RS_VOID* para);
    static RS_VOID *OnvifServerThread(RS_VOID* para);

private:
    static OnvifParamAdpter *m_pInstance;
	RS_U32      m_operateType;
    RS_U8       u8OnvifVersion[16];
	RS_S8       m_s8OnvifDiscoveryExit;	/* bit 0: StartOnvifDiscoveryHelloBye bit 1:StartOnvifDiscoveryProbe */
    RS_U8       m_OnvifPtzStopFlag; 
    RS_BOOL     m_isGetPtzStopCmd;
    ONVIF_NET_CONFIG_INFO_TYPE m_stOnvifNetInfo;

	RS_BOOL  m_MapToken[4]= {};
	std::map<std::string, ONVIF_PRESET_TOUR_TYPE> m_tokenTourMap;
};

#endif

