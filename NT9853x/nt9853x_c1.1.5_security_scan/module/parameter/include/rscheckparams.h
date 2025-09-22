#ifndef __RSCHECK_PARAMS_H__
#define __RSCHECK_PARAMS_H__
#include "rsstparameter.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "commondebug.h"

//#include "json_param.h"

RS_S8 CheckStParameter(const ParamTypeOld_E type, RS_VOID* pParam, RS_BOOL bModify,RsIpcParamOld_t* pRsIpcParam);
RS_S8 CheckSystemUserExPara(UserParamExOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckKeyPara(KeyParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckSystemGeneralPara(SysGeneralParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckSystemUserPara(UserParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckSystemNtpPara(NtpParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckSystemDstPara(DstParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckSystemCameraPara(CameraParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckSchedulePara(ScheduleParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckAlarmstreamPara(MainStreamParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckMainstreamPara(MainStreamParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckSubstreamPara(SubStreamParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckMobilestreamPara(MobileStreamParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckCutAreastreamPara(CutAreaStreamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckRecGeneralPara(RecGeneralParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckRecColorPara(ColorParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckRecBlackWhiteColorPara(BlackWhiteColorParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckRecSmartPara(SmartRecordParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckRecTimingSnapPara(TimingSnapParamOld_t*pDataPtr, RS_BOOL bModify);
RS_S8 CheckRecVolumePara(VolumeParamOld_t*pDataPtr, RS_BOOL bModify);
RS_S8 CheckLiveGeneralPara(LiveGeneralParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckLiveOSDPara(OSDParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckLiveCoverPara(CoverParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckNetGeneralPara(NetGeneralParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckNet3GPara(Net3GParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckNetWifiPara(WifiParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckNetPlatformPara(PlatformParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckNetMobilePara(MobileParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckNetNewEmailPara(NewEmailParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckNetEmailPara(EmailParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckNetDdnsPara(DdnsParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckNetRtspPara(RtspParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckNetNewFtpPara(NewFtpParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckNetFtpPara(FtpParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckNetCloudPara(CloudStorageParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckNetP2PPara(P2PParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckNetFtpUpgradePara(FtpUpgradeParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckSnmpPara(SnmpParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckNetPushPara(PushInfoParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckNetIpv6Para(Ipv6settingOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckEplateformPara(Eplateform_info_Old_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckNetOnvifPara(OnvifParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckNetIPfilterPara(IPFilterParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckNetGB28181Para(GB28181ParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckAlarmIOPara(IOParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckAlarmMotionPara(MotionParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckAlarmPirMotionPara(MotionPirParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckSoundDetectionPara(SoundDetectionParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckAlarmODPara(ODParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckAlarmPEALINEPara(PerimeterLineParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckAlarmPEAPERIMETERPara(PerimeterParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckAlarmOSCPara(OscParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckAlarmPDPara(PDFDCCParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckAlarmFDPara(PDFDCCParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckAlarmCCPara(PDFDCCParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckAlarmHEATMAPPara(HeatMapParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckAlarmNetPara(NetAbnormalParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckDevPara(DeviceParamSetOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckPtzSchedulePara(PtzScheduleSetOld_t *pDataPtr,RS_BOOL bModify);
RS_S8 CheckPtzDevPara(Ptz_Set_Old_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckAutoFocusPara(AUTO_FOCUS_INFO_OLD_T *pDataPtr, RS_BOOL bModify);
RS_S8 CheckFloodLightParam(FloodLightParamOld_t * pDataPtr, RS_BOOL bModify);
RS_S8 CheckPreviewpara(PreviewCtrlOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckFishEyepara(FishEyeParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckHttpsPara(HttpsParamOld_t *pDataPtr,RS_BOOL bModify);
RS_S8 CheckUrmetNotificationPara(UrmetHttpParamOld_t *pDataPtr, RS_BOOL bModify);
RS_S8 CheckUrmetNotificationPara(UrmetHttpParamOld_t *pDataPtr, RS_BOOL bModify);

#endif
