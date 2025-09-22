#ifndef __PARAMETER_CONVERT_H__
#define __PARAMETER_CONVERT_H__

void ParamOldConvertNew(bool isNeedReadFromFlash = true);

/******event*******/
void IOParamConvert();
void EventMotionParamConvert();
void MotionParamConvert();
void ODParamConvert();
void NetAbnormalParamConvert();
void MotionPirParamConvert();
void SoundDetectionParamConvert();

/******ai*******/
#ifdef _SUPPORT_INT_V3_
void PerimeterLineParamConvert();
void PerimeterParamConvert();
void OscParamConvert();
void PDParamConvert();
void FDParamConvert();
void CCParamConvert();
void HeatMapParamConvert();
void CDParamConvert();
void QDParamConvert();
void LPDParamConvert();
void RSDParamConvert();
void AIFuncSchedParamConvert();
void AifaceatdParamConvert();
void FaceAttributeConvert();
#endif

/******device******/
void StorageDevParamConvert();
void PtzSetParamConvert();
void PresetInfoParamConvert();
void FishEyeParamConvert();
void FloodLightParamConvert();
void NewCloudStorageConvert();
void UrmetHttpParamConvert();
void PtzScheduleSetConvert();
void NASDeviceInfoConvert();
void PTZINFOParamConvert();
void CustomRecordConvert();

/************************* expand **********************************/
void MOBILEINFOConvert();
void UserInfoConvert();
void PushMsgParamConvert();
void DomeParamConvert();
void DeterrenceParamConvert();
void RecoverPwdConvert();

/************ live ************/
void LiveGeneralParamConvert();
void LiveOSDParamConvert();
void CoverParamConvert();
void IntManageParamConvert();
void PreviewCtrlConvert();

/*************** network *************/
void NetGeneralParamConvert();
void Net3GParamConvert();
void DdnsParamConvert();
void RtspParamConvert();
void P2pParamConvert();
void FtpUpgradeParamConvert();
void PushInfoParamConvert();
void Ipv6settingConvert();
void OnvifParamConvert();
void IpeyeParamConvert();
void SnmpParamConvert();
void VVPushSubscripParamConvert();
void HttpsParamConvert();
void HttpsFileParamConvert();
void NewEmailParamConvert();
void NewFtpParamConvert();
void MulticastParamConvert();
void CloudStorageParamConvert();
void NewWifiParamConvert();
void PlatformParamConvert();
void MobileParamConvert();
void NewIPFilterParamConvert();
/***************** record ********************/
void RecGeneralParamConvert();
void ColorParamConvert();
void BlackWhiteColorParamConvert();
void VolumeParamConvert();
void CaptureParamConvert();

/***************** stream ********************/
void MainStreamParamConvert();
void AlarmStreamParamConvert();
void SubStreamParamConvert();
void MobileStreamParamConvert();
void FourthStreamParamConvert();
void CutAreaStreamConvert();

/***************** system ********************/
void SysGeneralParamConvert();
void NtpParamConvert();
void DstParamConvert();
void CameraParamConvert();
void CameraParamNightConvert();
void UserParamConvert();
void AutoFocusInfoConvert();

/******event*******/
void EventAreaParamConvert();
/******ai*******/
#ifdef _SUPPORT_INT_V3_
void AIAreaParamConvert();
#endif
/******device******/
void DeviceAreaParamConvert();
/****** expand *******/
void ExpandAreaParamConvert();
/******* live ********/
void LiveAreaParamConvert();
/******** network ********/
void NetworkAreaParamConvert();
/********* record ************/
void RecordAreaParamConvert();
/********* stream ************/
void StreamAreaParamConvert();
/********* system ************/
void SystemAreaParamConvert();
/********* schedule ************/
void ScheduleAreaParamConvert();

void ParamOldToNew();

void ParamOldToNew_Cloud1_1();

void PreValidateParamOldToNew();

#endif

