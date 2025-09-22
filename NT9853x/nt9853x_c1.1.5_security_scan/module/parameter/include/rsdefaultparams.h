#ifndef __RSDEFAULT_PARAMS_H__
#define __RSDEFAULT_PARAMS_H__
#include "parameter.h"
#include "rsparammanage.h"

void DefaultAllStParameter(RsIpcParamOld_t* pstParameter,RS_BOOL bDefaultKeyParam = RS_FALSE);
void DefaultAllJsParameter();
bool DefaultStParameter(const ParamTypeOld_E type, RsIpcParamOld_t* pParameter, RS_BOOL bDefaultKeyParam = RS_FALSE);
bool rsDefaultSysGeneral(SysGeneralParamOld_t* pstGeneral);
bool rsDefaultSysUser(UserParamOld_t* pstUser,RtspParamOld_t* pstRtsp);
bool rsDefaultSysNtp(NtpParamOld_t* pstNtp);
bool rsDefaultSysDst(DstParamOld_t* pstDst);
bool rsDefaultSysCamera(CameraParamOld_t* pstCamera);
bool rsDefaultSysCameraNight(CameraParamOld_t* pstCameraNight);
bool rsDefaultStreamMain(MainStreamParamOld_t* pstMainStream, const CameraParamOld_t* const pstCamera);
bool rsDefaultStreamSub(SubStreamParamOld_t* pstSubStream, const CameraParamOld_t* const pstCamera);
bool rsDefaultStreamMobile(MobileStreamParamOld_t* pstMobileStream, const CameraParamOld_t* const pstCamera);
bool rsDefaultStreamFourth(MobileStreamParamOld_t* pstFourthStream);
bool rsDefaultStreamArea(CutAreaStreamOld_t* pstAreaStream);
bool rsDefaultSchedule(ScheduleParamOld_t* pstSchedule);
bool rsDefaultSmartSchedule(ScheduleParamOld_t* pstSchedule);
bool rsDefaultRecordGeneral(RecGeneralParamOld_t* pstGeneral);
bool rsDefaultRecordColor(ColorParamOld_t* pstColor);
bool rsDefaultBlackWhiteColor(BlackWhiteColorParamOld_t* pstBlackWhiteColor);
bool rsDefaultRecordSmart(SmartRecordParamOld_t* pstSmart);
bool rsDefaultRecordTimingSnap(TimingSnapParamOld_t* pstSnap);
bool rsDefaultRecordVolume(VolumeParamOld_t* pstVolume);
bool rsDefaultLiveGeneral(LiveGeneralParamOld_t* pstLive, MainStreamParamOld_t* pMainStream, SubStreamParamOld_t* pSubStream, MobileStreamParamOld_t* pMobileStream);
#ifdef _SUPPORT_THERMAL_
bool rsDefaultLiveOsd(OSDParamOld_t (*pstOsd)[MAX_OSD_NUM] , SysGeneralParamOld_t* pstGeneral);
#else
bool rsDefaultLiveOsd(OSDParamOld_t (*pstOsd)[8] , SysGeneralParamOld_t* pstGeneral);
#endif
bool rsDefaultLiveCover(CoverParamOld_t (*pCover)[4]);
bool rsDefaultNetGeneral(NetGeneralParamOld_t* pstGeneral);
bool rsDefaultNetWifi(WifiParamOld_t* pstWifi);
bool rsDefaultNet3G(Net3GParamOld_t* pstNet3G);
bool rsDefaultNetPlatform(PlatformParamOld_t* pstPlatform);
bool rsDefaultNetMobile(MobileParamOld_t* pstMobile);
bool rsDefaultStreamAlarm(CameraParamOld_t* pstCamera, MainStreamParamOld_t* pstAlarmStream);
bool rsDefaultNetEmail(EmailParamOld_t* pstEmail);
bool rsDefaultNetEmailNew(NewEmailParamOld_t* pstEmail);
bool rsDefaultNetDdns(DdnsParamOld_t* pstDdns);
bool rsDefaultNetRtsp(RtspParamOld_t* pstRtsp, const UserParamOld_t *pstUser);
bool rsDefaultNetFtp(FtpParamOld_t* pstFtp);
bool rsDefaultNetFtpNew(NewFtpParamOld_t* pstFtp);
bool rsDefaultNetCloud(CloudStorageParamOld_t* pstCloud);
bool rsDefaultNetP2p(P2PParamOld_t* pstP2p);
bool rsDefaultNetIpfilter(IPFilterParamOld_t* pstIpFilter);
bool rsDefaultNetIpfilterNew(NewIPFilterParamOld_t* pstIpFilter);
bool rsDefaultNetMulticast(MulticastParamOld_t* pstMulticast);
bool rsDefaultNetGB28181(GB28181ParamOld_t* pstGb28181);
bool rsDefaultNetGB28181New(NewGB28181ParamOld_t* pstNewGb28181);
bool rsDefaultNetFtpUgrade(FtpUpgradeParamOld_t* pstFtpUpgrade , const KeyParamOld_t* pstKeyParam);
bool rsDefaultNetPush(PushInfoParamOld_t* pstPushInfo);
bool rsDefaultNetIpv6(Ipv6settingOld_t* pstIpv6ParamSet);
bool rsDefaultNetSnmp(SnmpParamOld_t* pstSnmpParam);
bool rsDefaultNetOnvif(OnvifParamOld_t* pstOnvifParam);
bool rsDefaultNetIpEye(IpeyeParamOld_t* pstIPeye);
bool rsDefaultAlarmIo(IOParamOld_t* pstIoAlarm);
bool rsDefaultAlarmMotion(MotionParamOld_t* pstMotionAlarm);
bool rsDefaultAlarmPeaLine(PerimeterLineParamOld_t* pstPerimeterLine);
bool rsDefaultAlarmPeaPerimeter(PerimeterParamOld_t* pstPerimeter);
bool rsDefaultAlarmOsc(OscParamOld_t* pstOsc);
bool rsDefaultAlarmPd(PDFDCCParamOld_t* pstPD);
bool rsDefaultAlarmFd(PDFDCCParamOld_t* pstFD);
bool rsDefaultAlarmCC(PDFDCCParamOld_t* pstCC);
bool rsDefaultAlarmHeatMap(HeatMapParamOld_t* pstHeatMap);
bool rsDefaultAlarmOd(ODParamOld_t* pstOdAlarm);
bool rsDefaultAlarmPirMotion(MotionPirParamOld_t* pstMotionPirAlarm);
bool rsDefaultSoundDetection(SoundDetectionParamOld_t* pstSoundDetection);
bool rsDefaultStorageDevice(StorageDevParamOld_t* pstMem);
bool rsDefaultPtzSeting(Ptz_Set_Old_t* pstPtz);
bool rsDefaultFloodLight(FloodLightParamOld_t* pstFloodlight);
bool rsDefaultVoiceAlarm(FloodLightParamOld_t* pstFloodlight);//����
bool rsDefaultAutoFocusInfo(AUTO_FOCUS_INFO_OLD_T* pstAutoFocus);
bool rsDefaultFishEyeSet(FishEyeParamOld_t* pstFishparam);
bool rsDefaultNetUrmetHttp(UrmetHttpParamOld_t* pstUrmetHttp);
bool rsDefaultPreviewCtrl(PreviewCtrlOld_t* pstPreviewCtrl);
bool rsDefaultNetVVPush(VVPushSubscripParamOld_t* pstPreviewCtrl);
bool rsDefaultHgint(HGIntParamOld_t* pstHGIntParam);
bool rsDefaultSysUserEx(UserParamExOld_t* pstUserEx);
bool rsDefaultNetHttps(HttpsParamOld_t* pstHttpsParam_t);
bool rsDefaultNetCloudNew(NewCloudStorageOld_t* pstNewCloudStorage ,KeyParamOld_t* pstKeyParam);
bool rsDefaultPtzScheduleSet(PtzScheduleSetOld_t* pstPtzScheduleSet);
bool rsDefaultPirScheduleSet(PirScheduleParamOld_t* pstPirScheduleSet);
bool rsDefaultRecordCapture(CaptureParamOld_t* pstCaptruePara);
bool rsDefaultNasDevice(NASDeviceInfoOld_t* pstNASDev);
bool rsDefaultNetOnvifSet(OnvifParamSetOld_t* pstOnvifParmSet);
bool rsDefaultPresetInfo(PresetInfoParamOld_t* pstPresetInfoParmSet);
bool rsDefaultNetWireless(WirelessOld_t* pstWirelessSet);
bool rsDefaultNetWifiNew(NewWifiParamOld_t* pstWifi);
bool rsDefaultNetMojing(MojingParamOld_t* pstMojingSet);
bool rsDefaultNetMofang(MofangParamOld_t* pstMoFangSet);
bool rsDefaultCustomRecord(CustomRecordParmOld_t* pstParmSet);
bool rsDefaultHkPtzInfo(PTZ_INFO_OLD_S* pstPtzInfo);
bool rsDefaultKey(RsIpcParamOld_t* pParameter, KeyParamOld_t* pstKeyParam);
#ifdef _SUPPORT_EVENTPUSH_
bool rsDefaultAlarmEvent(	EventMotionParamOld_t* pEventMotionParam);
#endif


#endif
