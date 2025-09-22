#include <string.h>
#include <stdio.h>
#include "rsdefaultparams.h"
#include "sensormanage.h"
#include "bitoperation.h"
#include "mainthread.h"
#include "flashmanage.h"
#include "parameter.h"
#include "systimemanage.h"
#include "rs_securec.h"
#include "upgrade.h"
#include "lightsiren_manager.h"
#ifdef _SUPPORT_INT_V3_
#include "intelligent.h"
#endif
#include "cmder.h"
void DefaultAllStParameter(RsIpcParamOld_t* pstParameter,RS_BOOL bDefaultKeyParam)
{
	if(!pstParameter){
		return;
	}
	for(RS_S32 i = TYPE_KEY_OLD; i < TYPE_MAX_OLD; i++){
		rsParamManage::Instance()->DefaultstParam((ParamTypeOld_E)i, pstParameter, bDefaultKeyParam);
	}
}

void DefaultAllJsParameter()
{
	for(RS_S32 i = JPT_MOBILEINFO_OLD; i < JPT_MAX_OLD; i++)
	{
		if(!IpcParameter::Instance()->GetSupportJsonParamType().contains(i))
		{
			continue;
		}
		IpcParameter::Instance()->DefaultParameter((JsonParamTypeOld_E)i, NULL, RS_FALSE);
	}
}

bool DefaultStParameter(const ParamTypeOld_E type, RsIpcParamOld_t* pParameter, RS_BOOL bDefaultKeyParam)
{
	DEBUG("default param type:%d", type);
	if(!pParameter){
		return false;
	}
	bool ret = false;
	switch(type)
	{
		case TYPE_KEY_OLD:
			{
				if(bDefaultKeyParam)
				{
					ret = rsDefaultKey(pParameter , &pParameter->KeyParam);//---gwq
				}
				else
				{
					DEBUG("key param doesn't need to default!");
					ret = false;
				}
			}
			break;
		case TYPE_SYSTEM_GENERAL_OLD:
			{
				ret = rsDefaultSysGeneral(&pParameter->SysParamSet.General);
			}
				break;
		case TYPE_SYSTEM_USER_OLD:
			{
				ret = rsDefaultSysUser(pParameter->SysParamSet.User,&pParameter->NetParamSet.Rtsp);
			}
				break;
		case TYPE_SYSTEM_NTP_OLD:
			{
				ret = rsDefaultSysNtp(&pParameter->SysParamSet.Ntp);
			}
				break;
		case TYPE_SYSTEM_DST_OLD:
			{
				ret = rsDefaultSysDst(&pParameter->SysParamSet.Dst);
			}
				break;
		case TYPE_SYSTEM_CAMERA_OLD:
			{
				ret = rsDefaultSysCamera(pParameter->SysParamSet.Camera);	
			}
				break;
		case TYPE_SYSTEM_CAMERA_NIGHT_OLD:
			{
				CameraParamOld_t* pstCameraNight = pParameter->SysParamSet.CameraNight;
				ret = rsDefaultSysCameraNight(pstCameraNight);
			}
				break;
		case TYPE_STREAM_MAIN_OLD:
			{
				CameraParamOld_t* pstCamera = pParameter->SysParamSet.Camera;
				MainStreamParamOld_t* pstMainStream = pParameter->StreamParam.MainStream;
				ret = rsDefaultStreamMain(pstMainStream, pstCamera);			
			}
				break;
		case TYPE_STREAM_SUB_OLD:
			{
				CameraParamOld_t* pstCamera = pParameter->SysParamSet.Camera;
				SubStreamParamOld_t* pstSubStream = pParameter->StreamParam.SubStream;
				ret = rsDefaultStreamSub(pstSubStream, pstCamera);			
			}
				break;
		case TYPE_STREAM_MOBILE_OLD:
			{
				CameraParamOld_t* pstCamera = pParameter->SysParamSet.Camera;
				MobileStreamParamOld_t* pstMobileStream = pParameter->StreamParam.MobileStream;
				ret = rsDefaultStreamMobile(pstMobileStream,pstCamera);
			}
				break;
		case TYPE_STREAM_FOURTH_OLD:
			{
				MobileStreamParamOld_t* pstFourthStream = pParameter->StreamParam.FourthStream;
				ret = rsDefaultStreamFourth(pstFourthStream);
			}
				break;
		case TYPE_STREAM_AREA_OLD:
			{
				CutAreaStreamOld_t* pstAreaStream = pParameter->StreamParam.CutAreaStream;
				ret = rsDefaultStreamArea(pstAreaStream);
			}
				break;
		case TYPE_SCHEDULE_OLD:
			{
				ScheduleParamOld_t* pstSchedule = &pParameter->SchedulePara;
				ret = rsDefaultSchedule(pstSchedule);
			}
				break;
		case TYPE_SMART_SCHEDULE_OLD:
			{
				ScheduleParamOld_t* pstSchedule = &pParameter->SchedulePara;
				ret = rsDefaultSmartSchedule(pstSchedule);
			}
				break;
		case TYPE_RECORD_GENERAL_OLD:
			{
				RecGeneralParamOld_t* pstGeneral = pParameter->RecParamSet.General;
				ret = rsDefaultRecordGeneral(pstGeneral);
			}
				break;
		case TYPE_RECORD_COLOR_OLD:
			{
				ColorParamOld_t* pstColor = pParameter->RecParamSet.Color;
				ret = rsDefaultRecordColor(pstColor);
			}
				break;
		case TYPE_BLACKWHITE_COLOR_OLD:
			{
				BlackWhiteColorParamOld_t* pstBlackWhiteColor = pParameter->RecParamSet.BlackWhiteColor;
				ret = rsDefaultBlackWhiteColor(pstBlackWhiteColor);
			}
				break;
		case TYPE_RECORD_SMARTRECORD_OLD:
			{
				SmartRecordParamOld_t* pstSmart = pParameter->RecParamSet.SmartRecordPara;
				ret = rsDefaultRecordSmart(pstSmart);
			}
				break;
		case TYPE_RECORD_TIMINGSNAP_OLD:
			{
				TimingSnapParamOld_t* pstSnap = pParameter->RecParamSet.TimingSnapPara;
				ret = rsDefaultRecordTimingSnap(pstSnap);
			}
				break;
		case TYPE_RECORD_VOLUME_OLD:
			{
				VolumeParamOld_t* pstVolume = &pParameter->RecParamSet.VolumePara;
				ret = rsDefaultRecordVolume(pstVolume);
			}
				break;
		case TYPE_LIVE_GENERAL_OLD:
			{
				LiveGeneralParamOld_t* pstLive = &pParameter->LiveParamSet.LiveGeneralPara;
				MainStreamParamOld_t* pstMainStream = pParameter->StreamParam.MainStream;
				SubStreamParamOld_t* pstSubStream = pParameter->StreamParam.SubStream;
				MobileStreamParamOld_t* pstMobileStream = pParameter->StreamParam.MobileStream;
				ret = rsDefaultLiveGeneral(pstLive, pstMainStream, pstSubStream, pstMobileStream);
			}
				break;
		case TYPE_LIVE_OSD_OLD:
			{
				ret = rsDefaultLiveOsd(pParameter->LiveParamSet.OSDSetting,&pParameter->SysParamSet.General);			
			}
				break;
		case TYPE_LIVE_COVER_OLD:
			{	
				ret = rsDefaultLiveCover(pParameter->LiveParamSet.CoverPara);
			}
				break;
		case TYPE_NETWORK_GRNERAL_OLD:
			{
				NetGeneralParamOld_t* pstGeneral = &pParameter->NetParamSet.General;
				ret = rsDefaultNetGeneral(pstGeneral);
			}
				break;
		case TYPE_NETWORK_WIFI_OLD:
			{
				ret = rsDefaultNetWifi(&pParameter->NetParamSet.Wifi);
			}
				break;
		case TYPE_NETWORK_3G_OLD:
			{
				Net3GParamOld_t* pstNet3G = &pParameter->NetParamSet.Net3G;
				ret = rsDefaultNet3G(pstNet3G);
			}
				break;
		case TYPE_NETWORK_PLATFORM_OLD:
			{
				PlatformParamOld_t* pstPlatform = &pParameter->NetParamSet.Platform;
				ret = rsDefaultNetPlatform(pstPlatform);
			}
				break;
		case TYPE_NETWORK_MOBILE_OLD:
			{
				MobileParamOld_t* pstMobile = &pParameter->NetParamSet.Mobile;
				ret = rsDefaultNetMobile(pstMobile);
			}
				break;
		case TYPE_STREAM_ALARM_OLD:
			{
				CameraParamOld_t* pstCamera = pParameter->SysParamSet.Camera;
				MainStreamParamOld_t* pstAlarmStream = pParameter->StreamParam.AlarmStream;
				ret = rsDefaultStreamAlarm(pstCamera, pstAlarmStream);			
			}
				break;
		case TYPE_NETWORK_EMAIL_OLD:
			{
				EmailParamOld_t* pstEmail = &pParameter->NetParamSet.Email;
				ret = rsDefaultNetEmail(pstEmail);
			}
				break;
		case TYPE_NETWORK_EMAIL_NEW_OLD:
			{
				NewEmailParamOld_t* pstEmail = &pParameter->NetParamSet.NewEmail;
				ret = rsDefaultNetEmailNew(pstEmail);
			}
				break;
		case TYPE_NETWORK_DDNS_OLD:
			{
				DdnsParamOld_t* pstDdns = &pParameter->NetParamSet.Ddns;
				ret = rsDefaultNetDdns(pstDdns);
			}
				break;
		case TYPE_NETWORK_RTSP_OLD:
			{
				RtspParamOld_t* pstRtsp = &pParameter->NetParamSet.Rtsp;
				UserParamOld_t* pstUser = pParameter->SysParamSet.User;
				ret = rsDefaultNetRtsp(pstRtsp, pstUser);
			}
				break;
		case TYPE_NETWORK_FTP_OLD:
			{
				FtpParamOld_t *pstFtp = &pParameter->NetParamSet.Ftp;
				ret = rsDefaultNetFtp(pstFtp);
			}
				break;
		case TYPE_NETWORK_FTP_NEW_OLD:
			{
				NewFtpParamOld_t *pstFtp = &pParameter->NetParamSet.NewFtp;
				ret = rsDefaultNetFtpNew(pstFtp);
			}
				break;
		case TYPE_NETWORK_CLOUD_OLD:
			{
				CloudStorageParamOld_t* pstCloud = &pParameter->NetParamSet.ClouldStorage;
				ret = rsDefaultNetCloud(pstCloud);
			}
				break;
		case TYPE_NETWORK_P2P_OLD:
			{
				P2PParamOld_t* pstP2p = &pParameter->NetParamSet.P2P;
				ret = rsDefaultNetP2p(pstP2p);
			}
				break;
		case TYPE_NETWORK_IPFILTER_OLD:
			{
				IPFilterParamOld_t* pstIpFilter = &pParameter->NetParamSet.IPFilter;
				ret = rsDefaultNetIpfilter(pstIpFilter);
			}
				break;
		case TYPE_NETWORK_IPFILTER_NEW_OLD:
			{
				NewIPFilterParamOld_t* pstIpFilter = &pParameter->NetParamSet.NewIPFilter;
				ret = rsDefaultNetIpfilterNew(pstIpFilter);
			}
				break;
		case TYPE_NETWORK_MULTICAST_OLD:
			{
				MulticastParamOld_t* pstMulticast = &pParameter->NetParamSet.Multicast;
				ret = rsDefaultNetMulticast(pstMulticast);
			}
				break;
		case TYPE_NETWORK_GB28181_OLD:
			{
				ret = rsDefaultNetGB28181(&pParameter->NetParamSet.GB28181);
			}
				break;
		case TYPE_NETWORK_GB28181_NEW_OLD:
			{
				NewGB28181ParamOld_t* pstNewGb28181 = &pParameter->NetParamSet.NewGB28181;
				ret = rsDefaultNetGB28181New(pstNewGb28181);
			}
				break;
		case TYPE_NETWORK_FTPUPGRADE_OLD:
			{
				FtpUpgradeParamOld_t* pstFtpUpgrade = &pParameter->NetParamSet.FtpUpgrade;
				KeyParamOld_t* pstKeyParam = &pParameter->KeyParam;
				ret = rsDefaultNetFtpUgrade(pstFtpUpgrade,pstKeyParam);	
			}
				break;
		case TYPE_NETWORK_PUSH_OLD:
			{
				ret = rsDefaultNetPush(pParameter->NetParamSet.PushInfo);
			}
				break;
#ifndef __PLATFORM_MTK_SSC335X__		
		case TYPE_NETWORK_IPV6_OLD:
			{
				Ipv6settingOld_t* pIpv6ParamSet = &pParameter->NetParamSet.Ipv6ParamSet;
				ret = rsDefaultNetIpv6(pIpv6ParamSet);
			}
				break;
#endif
		case TYPE_NETWORK_SNMP_OLD:
			{
				SnmpParamOld_t* pstSnmpParam = &pParameter->NetParamSet.SnmpParam;
				ret = rsDefaultNetSnmp(pstSnmpParam);
			}
			break;

		case TYPE_NETWORK_ONVIF_OLD:
			{
				OnvifParamOld_t *pstOnvifParam = &pParameter->NetParamSet.OnvifParam;
				ret = rsDefaultNetOnvif(pstOnvifParam);
			}
			break;
		case TYPE_NETWORK_IPEYE_OLD:
			{
				ret = rsDefaultNetIpEye(&pParameter->NetParamSet.Ipeye);
			}
			break;
		case TYPE_ALARM_IO_OLD:
			{
				ret = rsDefaultAlarmIo(pParameter->AlarmParamSet.IoAlarm);
			}
			break;
		case TYPE_ALARM_MOTION_OLD:
			{
				ret = rsDefaultAlarmMotion(pParameter->AlarmParamSet.Motion);				
			}
			break;
		#if defined(_SUPPORT_INT_V3_)
		case TYPE_ALARM_PEA_LINE_OLD: // 2015.12.04
			{
				ret = rsDefaultAlarmPeaLine(pParameter->AlarmParamSet.PEALineSetting);
			}
			break;
		case TYPE_ALARM_PEA_PERIMETER_OLD: // 2015.12.04
			{
				ret = rsDefaultAlarmPeaPerimeter(pParameter->AlarmParamSet.PEAPerimeterSetting);
			}
			break;
		case TYPE_ALARM_OSC_OLD: // 2015.12.04
			{
				ret = rsDefaultAlarmOsc(pParameter->AlarmParamSet.OscSetting);
			}
			break;
		case TYPE_ALARM_PD_OLD: // 2016.03.09
			{
				ret = rsDefaultAlarmPd(pParameter->AlarmParamSet.PDSetting);
			}
			break;
		case TYPE_ALARM_FD_OLD: // 2016.03.09
			{
				ret = rsDefaultAlarmFd(pParameter->AlarmParamSet.FDSetting);
			}
			break;
		case TYPE_ALARM_CC_OLD: // 2016.03.09
			{
				ret = rsDefaultAlarmCC(pParameter->AlarmParamSet.CCSetting);
			}
			break;
		case TYPE_ALARM_HEATMAP_OLD:
		    {
		    	ret = rsDefaultAlarmHeatMap(pParameter->AlarmParamSet.HeatMapSetting);
		    }
            break;
		#endif
		case TYPE_ALARM_OD_OLD:
			{
				ret = rsDefaultAlarmOd(pParameter->AlarmParamSet.OdAlarm);
			}
			break;
		case TYPE_ALARM_PIR_MOTION_OLD:
			{
				ret = rsDefaultAlarmPirMotion(pParameter->AlarmParamSet.PirMotion);
			}
			break;
		case TYPE_SOUND_DETECTION_OLD:
			{
				ret = rsDefaultSoundDetection(pParameter->AlarmParamSet.SoundDetection);
			}
			break;
		case TYPE_STORAGE_DEVICE_OLD:
			{
				StorageDevParamOld_t* pstMem = &pParameter->DeviceParamSet.StorageDevice;
				ret = rsDefaultStorageDevice(pstMem);
			}
			break;
		case TYPE_PTZ_SETING_OLD:
			{
				Ptz_Set_Old_t* pstPtz = &pParameter->DeviceParamSet.ptzSet;
				ret = rsDefaultPtzSeting(pstPtz);
			}
			break;
		case TYPE_FLOODLIGHT_PARAM_OLD:
			{
				FloodLightParamOld_t *pFloodlight = &pParameter->DeviceParamSet.floodLight;
				ret = rsDefaultFloodLight(pFloodlight);
			}
			break;
        case TYPE_VoiceAlarm_PARAM_OLD:
            {
                FloodLightParamOld_t *pFloodlight = &pParameter->DeviceParamSet.floodLight;
                ret = rsDefaultVoiceAlarm(pFloodlight);
            }
            break;

		case TYPE_AUTOFOCUS_INFO_OLD:
			{
				AUTO_FOCUS_INFO_OLD_T* pstAutoFocus = &pParameter->SysParamSet.AutoFocus;
				ret = rsDefaultAutoFocusInfo(pstAutoFocus);
			}
			break;
		case TYPE_FISHEYE_SET_OLD:
	        {
	        	FishEyeParamOld_t *pstFishparam = &pParameter->DeviceParamSet.FishEye;
				ret = rsDefaultFishEyeSet(pstFishparam);
	        }
			break;
		case TYPE_NETWORK_URMETHTTP_OLD:
			{
				UrmetHttpParamOld_t* pstUrmetHttp = &pParameter->DeviceParamSet.UrmetHttp;
				ret = rsDefaultNetUrmetHttp(pstUrmetHttp);
			}
			break;
		case TYPE_PREVIEW_CTRL_OLD:
			{
				PreviewCtrlOld_t *pstPreviewCtrl = &pParameter->LiveParamSet.PreviewCtrl;
				ret = rsDefaultPreviewCtrl(pstPreviewCtrl);
			}
			break;
		case TYPE_NETWORK_VVPUSH_OLD:
			{
				VVPushSubscripParamOld_t *pstPreviewCtrl = &pParameter->NetParamSet.VVPushSubscrip;
				ret = rsDefaultNetVVPush(pstPreviewCtrl);
			}
			break;
		case TYPE_HGINT_PARAM_OLD:
			{
				HGIntParamOld_t *pstHGIntParam = pParameter->AlarmParamSet.HGIntParam;
				ret = rsDefaultHgint(pstHGIntParam);
			}
			break;
		case TYPE_SYSTEM_USER_EX_OLD:
			{
				ret = rsDefaultSysUserEx(pParameter->SysParamSet.UserEx);
			}
			break;
		case TYPE_NETWORK_HTTPS_OLD:
			{
				HttpsParamOld_t *pstHttpsParam_t = &pParameter->NetParamSet.HttpsParam;
				ret = rsDefaultNetHttps(pstHttpsParam_t);
			}
			break;
		case TYPE_NETWORK_CLOUD_NEW_OLD:
			{
				NewCloudStorageOld_t* pstNewCloudStorage = &pParameter->DeviceParamSet.newCloudStorage;
				ret = rsDefaultNetCloudNew(pstNewCloudStorage,&pParameter->KeyParam);
			}
			break;
		case TYPE_PTZ_SCHEDULE_SET_OLD:
			{
				PtzScheduleSetOld_t* pstPtzScheduleSet = &pParameter->DeviceParamSet.PTZScheduleSet;
				ret = rsDefaultPtzScheduleSet(pstPtzScheduleSet);
			}
			break;
		case TYPE_PIR_SCHEDULE_SET_OLD:
			{
				PirScheduleParamOld_t* pstPirScheduleSet = &pParameter->AlarmParamSet.PirSchedule;
				ret = rsDefaultPirScheduleSet(pstPirScheduleSet);
			}
			break;
		case TYPE_RECORD_CAPTURE_OLD:
			{
				ret = rsDefaultRecordCapture(pParameter->RecParamSet.CapturePara);
			}
			break;
		case TYPE_NAS_DEVICE_OLD:
			{
				NASDeviceInfoOld_t *pstNASDev = &pParameter->DeviceParamSet.NASDevice;
				ret = rsDefaultNasDevice(pstNASDev);
			}
			break;
		case TYPE_NETWORK_ONVIF_SET_OLD:
			{
				ret = rsDefaultNetOnvifSet(&pParameter->NetParamSet.OnvifParamSet);
			}
			break;
		case TYPE_PRESET_INFO_PARAM_OLD:
			{
				PresetInfoParamOld_t* pstPresetInfoParmSet = &pParameter->DeviceParamSet.PresetInfo;
				ret = rsDefaultPresetInfo(pstPresetInfoParmSet);
			}
			break;
		case TYPE_NETWORK_WIRELESS_OLD:
			{
				ret = rsDefaultNetWireless(&pParameter->NetParamSet.Wireless);
			}
			break;
		case TYPE_NETWORK_WIFI_NEW_OLD:
			{
				ret = rsDefaultNetWifiNew(&pParameter->NetParamSet.NewWifiParam);
			}
			break;
		case TYPE_NETWORK_MOJING_OLD:
			{
				MojingParamOld_t* pstMojingSet = &pParameter->NetParamSet.MoJing;
				ret = rsDefaultNetMojing(pstMojingSet);
			}
			break;
		case TYPE_NETWORK_MOFANG_OLD:
			{
				MofangParamOld_t* pstMoFangSet = &pParameter->NetParamSet.MoFang;
				ret = rsDefaultNetMofang(pstMoFangSet);
			}
			break;
		case TYPE_CUSTOM_RECORD_OLD:
			{
				CustomRecordParmOld_t* pstParmSet = &pParameter->DeviceParamSet.CustomRecordParm;
				ret = rsDefaultCustomRecord(pstParmSet);
			}
			break;
		case TYPE_HK_PTZ_INFO_OLD:
			{
			    PTZ_INFO_OLD_S* pstPtzInfo = &pParameter->DeviceParamSet.ptzInfo;
			   	ret = rsDefaultHkPtzInfo(pstPtzInfo);
			}
		    break;
#ifdef _SUPPORT_EVENTPUSH_
		case TYPE_ALARM_EVENT_OLD:
			{
				EventMotionParamOld_t* pEventMotionParam = pParameter->AlarmParamSet.EventMotionParam;
				ret = rsDefaultAlarmEvent(pEventMotionParam);	
			}
			break;
#endif	
		default:
			break;
	}
	return ret;
}


bool rsDefaultKey(RsIpcParamOld_t* pParameter, KeyParamOld_t* pstKeyParam)
{
	if (pstKeyParam)
	{
		return true;
	}
	return false;
}

bool rsDefaultSysGeneral(SysGeneralParamOld_t* pstGeneral)
{
	if (pstGeneral)
	{
		pstGeneral->VideoFormat = TS_NTSC; 						  // 2016.02.01
		pstGeneral->DateMode = DATE_FMT_LINE_YMD;
		pstGeneral->TimeMode = TIME_MODE_24_HHMMSS;
		pstGeneral->AutoMaintainSwitch = SWITCH_OFF;
		pstGeneral->MaintainPeriod1 = 7;
		pstGeneral->MaintainPeriod2 = 0;
		pstGeneral->Time[0] = 0;
		pstGeneral->Time[1] = 0;
		pstGeneral->SystremLightSwitch = 0;
		pstGeneral->P2PSwitch = 1;
		pstGeneral->WatermarkSwitch = RS_FALSE;
		pstGeneral->FanSwitch = SWITCH_OFF;
		return true;
	}
	return false;
}

bool rsDefaultSysUser(UserParamOld_t* pstUser,RtspParamOld_t* pstRtsp)
{
	 
	if (pstUser)
	{
		rs_memcpy_s(pstRtsp->RtspUserName, sizeof(pstRtsp->RtspUserName), USER_CONFIG, sizeof(USER_CONFIG));
		rs_memcpy_s(pstRtsp->RtspPassword, sizeof(pstRtsp->RtspPassword), USER_CONFIG, sizeof(USER_CONFIG));
		rs_memcpy_s(pstUser[0].UserName, sizeof(pstUser[0].UserName), USER_CONFIG, sizeof(USER_CONFIG));
		rs_memcpy_s(pstUser[0].Password, sizeof(pstUser[0].Password), USER_CONFIG, sizeof(USER_CONFIG));
		rs_memcpy_s(pstUser[0].PwdConfirm, sizeof(pstUser[0].PwdConfirm), USER_CONFIG, sizeof(USER_CONFIG));
	
		pstUser[0].UserSwitch = SWITCH_ON;
		pstUser[0].PwdSwitch = SWITCH_ON;
		pstUser[0].IsLive = 0;
		pstUser[0].UserSetRight = 0xffffffff;
		pstUser[0].UserPlayBack = 1;
		pstUser[0].PlayBackChannel = 0xffffffff;
		pstUser[0].UserBackup = 0xff;
		pstUser[0].BackupChannel = 0xffffffff;
		pstUser[0].UserPreview = 0xff;
		pstUser[0].PreviewChannel = 0xffffffff;
		pstUser[0].FirstLoginFlag = 1;
		 
		for (int i = 1; i < MAX_USER_NUM; i++)
		{
			rs_snprintf_s(pstUser[i].UserName, sizeof(pstUser[i].UserName), sizeof(pstUser[i].UserName) - 1, "user%d", i);
			rs_memset_s(pstUser[i].Password, sizeof(pstUser[i].Password), 0, sizeof(pstUser[i].Password));
			rs_memset_s(pstUser[i].PwdConfirm, sizeof(pstUser[i].PwdConfirm), 0, sizeof(pstUser[i].PwdConfirm));
#ifdef _UI_5_0_
			pstUser[i].PwdSwitch = SWITCH_ON;
#else
			pstUser[i].PwdSwitch = SWITCH_OFF;
#endif
			pstUser[i].UserSwitch = SWITCH_OFF;
			pstUser[i].IsLive = 0;
			pstUser[i].UserSetRight = 0;
			pstUser[i].UserSetRight |= RIGHT_LOGIN;
			pstUser[i].UserPlayBack = 0;
			pstUser[i].PlayBackChannel = 0;
			pstUser[i].UserBackup = 0;
			pstUser[i].BackupChannel = 0;
			pstUser[i].UserPreview = 0;
			pstUser[i].PreviewChannel = 0;
		}
		return true;
	}
	return false;
}

bool rsDefaultSysNtp(NtpParamOld_t* pstNtp)
{
	if (pstNtp)
	{
		pstNtp->NtpSwitch = SWITCH_ON;
		pstNtp->NtpServer = 0;
		pstNtp->NtpPort = 13;
		pstNtp->SyncPeriod = 1440;                 /*24h*/

		pstNtp->TimeZone = 14;          	  /*GMT*/
		rs_memset_s(pstNtp->NtpServAddr,sizeof(pstNtp->NtpServAddr),0,sizeof(pstNtp->NtpServAddr));
		rs_memcpy_s(pstNtp->UTCZoneName, sizeof(pstNtp->UTCZoneName), "GMT",sizeof("GMT"));
		return false;
	}
	return false;
}

bool rsDefaultSysDst(DstParamOld_t* pstDst)
{
	if (pstDst)
	{
		pstDst->DstSwitch = SWITCH_OFF;
		pstDst->OffSet = 0;
		pstDst->DstMode = 0;
		pstDst->StartMonth = 2;
		pstDst->StartWeek = 1;
		pstDst->StartWeekDay = 0;
		pstDst->StartSecond = 0;
		pstDst->EndMonth = 10;
		pstDst->EndWeek = 0;
		pstDst->EndWeekDay = 0;
		pstDst->EndSecond = 0;
        DateTime_t stDateTime = SysTimeManage::GetSysTime();
		pstDst->StartDate[0] = stDateTime.year - 2000;
		pstDst->StartDate[1] = stDateTime.month;
		pstDst->StartDate[2] = stDateTime.day;
		pstDst->StartDate[3] = 0;
		pstDst->EndDate[0] = stDateTime.year - 2000;
		pstDst->EndDate[1] = stDateTime.month;
		pstDst->EndDate[2] = stDateTime.day;
		pstDst->EndDate[3] = 0;

		rs_memset_s(pstDst->StartHour, sizeof(pstDst->StartHour), 0, sizeof(pstDst->StartHour));
		rs_memset_s(pstDst->EndHour, sizeof(pstDst->EndHour), 0, sizeof(pstDst->EndHour));
		pstDst->StartHour[0] = stDateTime.hour;
		pstDst->EndHour[0] = stDateTime.hour;
		
		return true;
	}
	return false;
}

bool rsDefaultSysCamera(CameraParamOld_t* pstCamera)
{
	if (pstCamera) 
	{	
		ReadOnlyparam_t stReadOnlyparam;
		IpcParameter::Instance()->readonly_param()->ReadBackupParam(&stReadOnlyparam);

		for (int i = 0; i < MAX_CHN_NUM; i++)
		{
			if (pIpcJParmManage().getFuncSwitch()->HidenGPIOAuto == RS_TRUE)
			{
				pstCamera[i].IRCutMode = 3;
			}
			else if ((pIpcJParmManage().getFuncSwitch()->WarmLightEnable == RS_TRUE) && \
					(pIpcJParmManage().getFuncSwitch()->SupportFullColorMode == RS_FALSE))
			{
				pstCamera[i].IRCutMode = 1;
			}
			else
			{
				pstCamera[i].IRCutMode = 0;
			}
			
#if defined(__PLATFORM_NT9852X__) && defined(__RS_DOME__)
            pstCamera[i].IRCutMode = 3;
#endif
			rs_memset_s(&pstCamera[i].StartTime, sizeof(TimeSet_t), 0, sizeof(TimeSet_t));
			rs_memset_s(&pstCamera[i].EndTime, sizeof(TimeSet_t), 0, sizeof(TimeSet_t));
			pstCamera[i].IRCutDelay = 2;
			pstCamera[i].IRCutSensitive = 1;
			pstCamera[i].IRFuncType = 1;
			pstCamera[i].Mirror = 0;
			pstCamera[i].Flip = 0;
			if (pIpcJParmManage().getFuncSwitch()->BLCSliderEnable)
			{
				pstCamera[i].BackLightMode = 0;
				pstCamera[i].BackLightLevel = 2;
				pstCamera[i].BackLightLevelBp = 2;
				pstCamera[i].BackLightZone = 4;
				pstCamera[i].BackLightSwitch = 0;
				SET_BIT(&pstCamera[i].NewParamUsedCheck, 0);
			}
			else
			{
				pstCamera[i].BackLightMode = 0;
				pstCamera[i].BackLightSwitch = 0;
				pstCamera[i].BackLightLevel = 1;
				pstCamera[i].BackLightLevelBp = 1;
				CLR_BIT(&pstCamera[i].NewParamUsedCheck, 0);
			}
			pstCamera[i].R3dnrMode = 1;
			pstCamera[i].R3dnrThreshTarget = 128;
			pstCamera[i].DISEnable = 1;
			pstCamera[i].DefogStrength = 0x80;
			pstCamera[i].DwdrMode = 0;
			pstCamera[i].DwdrStrength = 0x80;
			pstCamera[i].HLCSwitch = 0;
			pstCamera[i].HLCStrength = 128;
			if (pIpcJParmManage().getFuncSwitch()->AGCSliderEnable == RS_TRUE)
			{
				SET_BIT(&pstCamera[i].NewParamUsedCheck, 1);
				pstCamera[i].GainControlMode = 64;
			}
			else
			{
				CLR_BIT(&pstCamera[i].NewParamUsedCheck, 1);
				pstCamera[i].GainControlMode = 2;
			}
			pstCamera[i].WBMode = 0;
			pstCamera[i].Rgain = 44;
			pstCamera[i].Ggain = 27;
			pstCamera[i].Bgain = 54;
			pstCamera[i].ShutterMode = 0;
			pstCamera[i].ShutterSpeed = 1;
			pstCamera[i].FlickerCtrl = pIpcJParmManage().getFuncSwitch()->NTSCFormat ? 1 : 0;
			pstCamera[i].CameraParamMode = 1;
			pstCamera[i].LEDEnable = 5;
			pstCamera[i].AntiShakeEnable = RS_FALSE;
			pstCamera[i].AntiShakeLevel = 4;
			if((pIpcJParmManage().getFuncSwitch()->WarmLightEnable) && (pIpcJParmManage().getFuncSwitch()->SupportFullColorMode == RS_FALSE))
			{
				pstCamera[i].IRLEDStrength = 50;
				pstCamera[i].IRLEDStrengthEx = 50;
			}
			else
			{
				pstCamera[i].IRLEDStrength = 100;
				pstCamera[i].IRLEDStrengthEx = 100;
			}
			
			pstCamera[i].AutoFocusSwitch = 0;
			pstCamera[i].IRISEnable = 0;
			pstCamera[i].StartTime.Hour = 18;
			pstCamera[i].EndTime.Hour = 6;
			if(pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
			{
				pstCamera[i].ShutterSpeedMax = 0;
				pstCamera[i].ShutterSpeedMin = 26;
				pstCamera[i].IrisValue = DOME_IRIS_F_NO_1_4;
				pstCamera[i].IrisMax = 100;
				pstCamera[i].IrisMin = 0;
			}

			if(pIpcJParmManage().getFuncSwitch()->CGJFlag) //chao guang jiao:98529
			{		
				pstCamera[i].ImageSetting = 1;	
			}
			else
			{
				pstCamera[i].ImageSetting = 0;	
			}

			pstCamera[i].WhiteLight = 0;
			pstCamera[i].ImageSensitivity = 1;
			pstCamera[i].WarmLightLevel = 1;
			if(CHK_BIT_UNINT(&stReadOnlyparam.u32ParamReadOnlyUseFirst, 1))
			{
                pstCamera[i].Rotate = (stReadOnlyparam.AngleRotation > 3) ? 0 : stReadOnlyparam.AngleRotation;
			}
			
			if(pstCamera[i].Rotate == 1 || pstCamera[i].Rotate == 3)
			{
				pstCamera[i].Rotate--;
			}
		}
		return true;
	}
	return false;
}

bool rsDefaultSysCameraNight(CameraParamOld_t* pstCameraNight)
{
	if (pstCameraNight) 
	{
		ReadOnlyparam_t stReadOnlyparam;
		IpcParameter::Instance()->readonly_param()->ReadBackupParam(&stReadOnlyparam);

		for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if (pIpcJParmManage().getFuncSwitch()->HidenGPIOAuto == RS_TRUE)
			{
				pstCameraNight[i].IRCutMode = 3;
			}
			else if ((pIpcJParmManage().getFuncSwitch()->WarmLightEnable == RS_TRUE) && \
					(pIpcJParmManage().getFuncSwitch()->SupportFullColorMode == RS_FALSE))
			{
				pstCameraNight[i].IRCutMode = 1;
			}
			else
			{
				pstCameraNight[i].IRCutMode = 0;
			}
			
#if defined(__PLATFORM_NT9852X__) && defined(__RS_DOME__)
            pstCameraNight[i].IRCutMode = 3;
#endif
			rs_memset_s(&pstCameraNight[i].StartTime, sizeof(TimeSet_t), 0, sizeof(TimeSet_t));
			rs_memset_s(&pstCameraNight[i].EndTime, sizeof(TimeSet_t), 0, sizeof(TimeSet_t));
			pstCameraNight[i].IRCutDelay = 2;
			pstCameraNight[i].IRCutSensitive = 1;
			pstCameraNight[i].IRFuncType = 1;
			pstCameraNight[i].Mirror = 0;
			pstCameraNight[i].Flip = 0;
			if (pIpcJParmManage().getFuncSwitch()->BLCSliderEnable)
			{
				pstCameraNight[i].BackLightMode = 0;
				pstCameraNight[i].BackLightLevel = 2;
				pstCameraNight[i].BackLightLevelBp = 2;
				pstCameraNight[i].BackLightZone = 4;
				pstCameraNight[i].BackLightSwitch = 0;
				SET_BIT(&pstCameraNight[i].NewParamUsedCheck, 0);
			}
			else
			{
				pstCameraNight[i].BackLightMode = 0;
				pstCameraNight[i].BackLightSwitch = 0;
				pstCameraNight[i].BackLightLevel = 1;
				pstCameraNight[i].BackLightLevelBp = 1;
				CLR_BIT(&pstCameraNight[i].NewParamUsedCheck, 0);
			}
			pstCameraNight[i].R3dnrMode = 1;
			pstCameraNight[i].R3dnrThreshTarget = 128;
			pstCameraNight[i].DISEnable = 1;
			pstCameraNight[i].DefogStrength = 0x80;
			pstCameraNight[i].DwdrMode = 0;
			pstCameraNight[i].DwdrStrength = 0x80;
			pstCameraNight[i].HLCSwitch = 0;
			pstCameraNight[i].HLCStrength = 128;
			if (pIpcJParmManage().getFuncSwitch()->AGCSliderEnable == RS_TRUE)
			{
				SET_BIT(&pstCameraNight[i].NewParamUsedCheck, 1);
				pstCameraNight[i].GainControlMode = 64;
			}
			else
			{
				CLR_BIT(&pstCameraNight[i].NewParamUsedCheck, 1);
				pstCameraNight[i].GainControlMode = 2;
			}
			pstCameraNight[i].WBMode = 0;
			pstCameraNight[i].Rgain = 44;
			pstCameraNight[i].Ggain = 27;
			pstCameraNight[i].Bgain = 54;
			pstCameraNight[i].ShutterMode = 0;
			pstCameraNight[i].ShutterSpeed = 1;
			pstCameraNight[i].FlickerCtrl = pIpcJParmManage().getFuncSwitch()->NTSCFormat ? 1 : 0;
			pstCameraNight[i].CameraParamMode = 1;
			pstCameraNight[i].LEDEnable = 5;
			pstCameraNight[i].AntiShakeEnable = RS_FALSE;
			pstCameraNight[i].AntiShakeLevel = 4;
			if((pIpcJParmManage().getFuncSwitch()->WarmLightEnable) && (pIpcJParmManage().getFuncSwitch()->SupportFullColorMode == RS_FALSE))
			{
				pstCameraNight[i].IRLEDStrength = 50;
				pstCameraNight[i].IRLEDStrengthEx = 50;
			}
			else
			{
				pstCameraNight[i].IRLEDStrength = 100;
				pstCameraNight[i].IRLEDStrengthEx = 100;
			}
			pstCameraNight[i].AutoFocusSwitch = 0;
			pstCameraNight[i].IRISEnable = 0;
			pstCameraNight[i].StartTime.Hour = 18;
			pstCameraNight[i].EndTime.Hour = 6;
			if(pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
			{
				pstCameraNight[i].ShutterSpeedMax = 0;
				pstCameraNight[i].ShutterSpeedMin = 26;
				pstCameraNight[i].IrisValue = DOME_IRIS_F_NO_1_4;
				pstCameraNight[i].IrisMax = 100;
				pstCameraNight[i].IrisMin = 0;
			}

			if(CHK_BIT_UNINT(&stReadOnlyparam.u32ParamReadOnlyUseFirst, 1))
            {
                pstCameraNight[i].Rotate = (stReadOnlyparam.AngleRotation > 3) ? 0 : stReadOnlyparam.AngleRotation;
            }

			if(pstCameraNight[i].Rotate == 1 || pstCameraNight[i].Rotate == 3)
			{
				pstCameraNight[i].Rotate--;
			}
		}
		return true;
	}
	return false;
}

bool rsDefaultStreamMain(MainStreamParamOld_t* pstMainStream, const CameraParamOld_t* const pstCamera)
{
	if (pstMainStream && pstCamera) 
	{
		for (int i = 0; i < MAX_CHN_NUM; i++)
		{
			pstMainStream[i].BitrateType = CONST_BITRATE;
			pstMainStream[i].BitrateMode = 0;
			pstMainStream[i].VideoType = VT_H265;
			pstMainStream[i].Resolution = SensorManage::Instance()->GetMaxRes(i, MENC_TYPE_BIGSTREAM);

		#if defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC30KD_64M_) || defined(__PLATFORM_NT9852X__)
			if((pIpcJParmManage().getFuncSwitch()->NTSCFormat == RS_TRUE) && (pstCamera[i].FlickerCtrl == 1))
			{
                unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(i, TS_NTSC,
                                                                            (Resolution_E)pstMainStream[i].Resolution);
				pstMainStream[i].Fps = u8MaxFps > 30 ? 30 : u8MaxFps;
			}
			else
			{
                unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(i, TS_PAL,
                                                                            (Resolution_E)pstMainStream[i].Resolution);
				pstMainStream[i].Fps = u8MaxFps > 25 ? 25 : u8MaxFps;
			}
		#else
			if((pIpcJParmManage().getFuncSwitch()->NTSCFormat == RS_TRUE) && (pstCamera[i].FlickerCtrl == 1))
			{
				pstMainStream[i].Fps = SensorManage::Instance()->GetMaxFps(i, TS_NTSC,
                                                                            (Resolution_E)pstMainStream[i].Resolution);
			}
			else
			{
				pstMainStream[i].Fps = SensorManage::Instance()->GetMaxFps(i, TS_PAL,
                                                                            (Resolution_E)pstMainStream[i].Resolution);
			}		
		#endif
		#if defined(__PLATFORM_NT9852X__)
			if(pIpcJParmManage().getFuncSwitch()->CGJFlag)
			{
				pstMainStream[i].Fps = 20;
			}
		#endif
			pstMainStream[i].VideoQuality = 5;
			pstMainStream[i].IFrameInterval = pstMainStream[i].Fps * 2;
			pstMainStream[i].LoadBalancing = 0;
			pstMainStream[i].Audiotype = AT_G711A;
			pstMainStream[i].AudioBitRate = AudioBR_64k;
			if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable || \
				pIpcJParmManage().getFuncSwitch()->IPC4KEnable)
			{
				if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_IMX415)
				{
					pstMainStream[i].Bitrate = MAIN_BITRATE_8192k;
					pstMainStream[i].CustomBitrate = 8192;
				}
				else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_12M)
				{
					pstMainStream[i].Bitrate = MAIN_BITRATE_4096k;
					pstMainStream[i].CustomBitrate = 4096;
				}
				else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC850SL)
				{
					pstMainStream[i].Bitrate = MAIN_BITRATE_4096k;
					pstMainStream[i].CustomBitrate = 4096;
				}
			#if defined(_SDK_SC338Q_64M_)
				else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC8238_4K ||
                        ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OS08C10)
				{
					pstMainStream[i].Bitrate = MAIN_BITRATE_4096k;
					pstMainStream[i].CustomBitrate = 4096;
				}
			#endif
				else
				{
					pstMainStream[i].Bitrate = MAIN_BITRATE_6144k;
					pstMainStream[i].CustomBitrate = 6144;
				}
			}
			else
			{
#if defined(_SDK_SC335X_128M_) || defined(_SDK_SC335X_16M_)  || defined(__PLATFORM_MTK_SSC327DE__)
				pstMainStream[i].Bitrate = MAIN_BITRATE_2048k;
				pstMainStream[i].CustomBitrate = 2048;
#elif defined(__PLATFORM_NT9856X__)
				pstMainStream[i].Bitrate = MAIN_BITRATE_1024k;
				pstMainStream[i].CustomBitrate = 1024;
#else
				if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC4210)
				{
					pstMainStream[i].Bitrate = MAIN_BITRATE_6144k;
					pstMainStream[i].CustomBitrate = 6144;
				}
				else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_9M ||
                        ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OS08C10)
				{
					pstMainStream[i].Bitrate = MAIN_BITRATE_5120k;
					pstMainStream[i].CustomBitrate = 5120;
				}
				else
				{
					pstMainStream[i].Bitrate = MAIN_BITRATE_4096k;
					pstMainStream[i].CustomBitrate = 4096;
				}
#endif
			}
			if (pIpcJParmManage().getFuncSwitch()->DualTalkEnable == RS_TRUE || \
				pIpcJParmManage().getFuncSwitch()->AudioShowFlag == RS_TRUE || \
				ProductType::Instance()->GetFuncsFormProductType()->AudioShowFlag ==RS_TRUE)
			{
				pstMainStream[i].AudioSwitch = SWITCH_ON;
			}
			else
			{
				pstMainStream[i].AudioSwitch = SWITCH_OFF;
			}

			if (pstMainStream[i].VideoType == VT_H264)
			{
				pstMainStream[i].ProfileLevel = PL_BASELINE;
			}
			else
			{
				pstMainStream[i].ProfileLevel = PL_MAINPROFILE;
			}
			pstMainStream[i].UseVideoTypePlus = 0;
			pstMainStream[i].ETRSwitch = 0;
		}
		return true;
	}
	return false;
}

bool rsDefaultStreamSub(SubStreamParamOld_t* pstSubStream, const CameraParamOld_t* const pstCamera)
{
	if (pstSubStream && pstCamera)
	{
		for (int i = 0; i < MAX_CHN_NUM; i++)
		{
			pstSubStream[i].BitrateType = CONST_BITRATE;
			pstSubStream[i].BitrateMode = 0;
			pstSubStream[i].VideoType = VT_H265;
			pstSubStream[i].VideoQuality = 5;
			pstSubStream[i].LoadBalancing = 0;
			pstSubStream[i].Audiotype = AT_G711A;
			pstSubStream[i].AudioBitRate = AudioBR_64k;
			pstSubStream[i].VideoSwitch = SWITCH_ON;

			if (pIpcJParmManage().getFuncSwitch()->DualTalkEnable == RS_TRUE || \
				pIpcJParmManage().getFuncSwitch()->AudioShowFlag == RS_TRUE || \
				ProductType::Instance()->GetFuncsFormProductType()->AudioShowFlag == RS_TRUE)
			{
				pstSubStream[i].AudioSwitch = SWITCH_ON;
			}
			else
			{
				pstSubStream[i].AudioSwitch = SWITCH_OFF;

			}

		#ifndef _SUPPORT_URMET_BITRATE_
			if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_IMX226_9M) && \
				(pIpcJParmManage().getFuncSwitch()->FishEyeResolutionEnable))
			{
				pstSubStream[i].Resolution = RES_FE_720;
				pstSubStream[i].Fps = 10;
				pstSubStream[i].Bitrate = SUB_BITRATE_1024k;
				pstSubStream[i].CustomBitrate = 1024;
			}
			else if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_9M) && \
				(pIpcJParmManage().getFuncSwitch()->FishEyeResolutionEnable))
			{
				pstSubStream[i].Resolution = RES_960P;
				pstSubStream[i].Fps = 15;
				pstSubStream[i].Bitrate = SUB_BITRATE_1024k;
				pstSubStream[i].CustomBitrate = 1024;
			}	
			else if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable == RS_TRUE)
			{
				pstSubStream[i].Resolution = RES_FE_720;
				pstSubStream[i].Bitrate = SUB_BITRATE_1024k;
				pstSubStream[i].CustomBitrate = 1024;
                pstSubStream[i].Fps = SensorManage::Instance()->GetMaxFps(i, (tvsystem_t)pstCamera[i].FlickerCtrl,
                                                                          (Resolution_E)pstSubStream[i].Resolution);
			}
			else if (pIpcJParmManage().getFuncSwitch()->IPC4KEnable == RS_TRUE)
			{
            #ifdef _SUPPORT_INT_V3_
				if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
				{
				#ifdef _SDK_SC338Q_64M_	
					pstSubStream[i].Resolution = RES_720P;
				#else 
					pstSubStream[i].Resolution = RES_1080P;
				#endif
				}
				else
            #endif
				{
					pstSubStream[i].Resolution = RES_720P;
				}
			
			#ifdef __PLATFORM_MTK_SSC339G__
				if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_IMX415)
				{
					pstSubStream[i].Resolution = RES_1080P;
					pstSubStream[i].Bitrate = SUB_BITRATE_2048k;
					pstSubStream[i].CustomBitrate = 2048;
				}
				else
			#endif
				{
					pstSubStream[i].Bitrate = SUB_BITRATE_1024k;//SUB_BITRATE_1536k;//SUB_BITRATE_4096k;
					pstSubStream[i].CustomBitrate = 1024;//1536;//4096;
				}
				
				if (pIpcJParmManage().getFuncSwitch()->UseRes2M == RS_TRUE)
				{
                    if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_12M) //
                    {
                        pstSubStream[i].Fps = SensorManage::Instance()->GetMaxFps(i, (tvsystem_t)pstCamera[i].FlickerCtrl,
                                                                                  RES_12M);
                    }
                    else
                    {
                        pstSubStream[i].Fps = SensorManage::Instance()->GetMaxFps(i, (tvsystem_t)pstCamera[i].FlickerCtrl,
                                                                                  RES_5M);
                    }
				}
				else
				{
                    if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_12M) //
                    {
                        pstSubStream[i].Fps = SensorManage::Instance()->GetMaxFps(i, (tvsystem_t)pstCamera[i].FlickerCtrl,
                                                                                  RES_12M);
                    }
                    else
                    {
                        pstSubStream[i].Fps = SensorManage::Instance()->GetMaxFps(i, (tvsystem_t)pstCamera[i].FlickerCtrl,
                                                                                  RES_4K);
                    }
				}
			}
			else
			{
			#if  defined(__PLATFORM_MTK_SSC335X__)
				pstSubStream[i].Resolution = RES_VGA;
				pstSubStream[i].Fps = 20;
			#elif defined(_SDK_SC30KD_64M_)
				pstSubStream[i].Resolution = RES_VGA;
				pstSubStream[i].Fps = 30;
			#else
				pstSubStream[i].Resolution = RES_720P;
			#if defined(__PLATFORM_MTK_SSC327DE__)
				pstSubStream[i].Fps = (ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC5235) ? 20 : 30;
		#elif defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC379G__)
				pstSubStream[i].Fps = (ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_IMX335) ? 10 : 30;
		#else
				if((pIpcJParmManage().getFuncSwitch()->NTSCFormat == RS_TRUE) && (pstCamera[i].FlickerCtrl == 1))
				{
					if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_12M) //
					{
						pstSubStream[i].Fps = SensorManage::Instance()->GetMaxFps(i, TS_NTSC,
                                                                                  RES_12M);
					}
					else
					{
						pstSubStream[i].Fps = 30;
					}
				}
				else
				{
					if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_12M) //
					{
						pstSubStream[i].Fps = SensorManage::Instance()->GetMaxFps(i, TS_PAL,
                                                                                  RES_12M);
					}
					else
					{
						pstSubStream[i].Fps = 25;
					}
				}
			#endif
				
			#endif
			
			#if defined(_SDK_SC335X_128M_) || defined(_SDK_SC335X_16M_) 
				pstSubStream[i].Bitrate = SUB_BITRATE_512k;
				pstSubStream[i].CustomBitrate = 512;
			#elif defined(__PLATFORM_NT9856X__)
				pstSubStream[i].Bitrate = SUB_BITRATE_256k;
				pstSubStream[i].CustomBitrate = 256;
			#else
				pstSubStream[i].Bitrate = SUB_BITRATE_1024k;
				pstSubStream[i].CustomBitrate = 1024;
			#endif
			}
		#endif

			pstSubStream[i].IFrameInterval = pstSubStream[i].Fps * 2;
			if (pstSubStream[i].VideoType == VT_H264)
			{
				pstSubStream[i].ProfileLevel = PL_BASELINE;
			}
			else
			{
				pstSubStream[i].ProfileLevel = PL_MAINPROFILE;
			}
			pstSubStream[i].UseVideoTypePlus = 0;
		}
		return true;
	}
	return false;
}

bool rsDefaultStreamMobile(MobileStreamParamOld_t* pstMobileStream, const CameraParamOld_t* const pstCamera)
{
	if (pstMobileStream && pstCamera)
	{
		for (int i = 0; i < MAX_CHN_NUM; i++)
		{
			pstMobileStream[i].VideoSwtich = SWITCH_ON;
			pstMobileStream[i].VideoType = VT_H265;
			pstMobileStream[i].BitrateType = CONST_BITRATE;
			pstMobileStream[i].BitrateMode = 0;
		#if defined (__PLATFORM_MTK_MSC329Q__)
			pstMobileStream[i].Bitrate = SUB_BITRATE_256k;
			pstMobileStream[i].CustomBitrate = 256;
		#else
			pstMobileStream[i].Bitrate = SUB_BITRATE_512k;
			pstMobileStream[i].CustomBitrate = 512;
		#endif
			if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_IMX326_5M) &&
                (pIpcJParmManage().getFuncSwitch()->FishEyeResolutionEnable))
			{
				pstMobileStream[i].Resolution = RES_FE_480;
			}
			else if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_9M) &&
                    (pIpcJParmManage().getFuncSwitch()->FishEyeResolutionEnable))
			{
				pstMobileStream[i].Resolution = RES_VGA;
				pstMobileStream[i].Bitrate = SUB_BITRATE_512k;
				pstMobileStream[i].CustomBitrate = 512;
			}
			else if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable == RS_TRUE)
			{
				pstMobileStream[i].Resolution = RES_960P;
			}
			else if (pIpcJParmManage().getFuncSwitch()->IPC4KEnable == RS_TRUE)
			{
				pstMobileStream[i].Resolution = RES_VGA;
			}
			else
			{
			#ifdef __PLATFORM_MTK_SSC327DE__
				pstMobileStream[i].Resolution = RES_QVGA;
				pstMobileStream[i].Bitrate = SUB_BITRATE_256k;
				pstMobileStream[i].CustomBitrate = 256;
			#else
				pstMobileStream[i].Resolution = RES_VGA;
			#endif
			}
		
		#if defined(__PLATFORM_MTK_SSC327DE__)
			pstMobileStream[i].Fps = (ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC5235) ? 20 : 30;
		#elif defined(__PLATFORM_MTK_MSC339G__)
			if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_9M) &&
                (pIpcJParmManage().getFuncSwitch()->FishEyeResolutionEnable))
			 {
				pstMobileStream[i].Fps = 15;
			 }
			 else
			 {
			 	pstMobileStream[i].Fps = (ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_IMX335) ? 10 : 30;
			 }
		#else
			if((pIpcJParmManage().getFuncSwitch()->NTSCFormat == RS_TRUE) && ((pstCamera[i].FlickerCtrl == 1)))
			{
				if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_12M) //wy
				{
					pstMobileStream[i].Fps = SensorManage::Instance()->GetMaxFps(i, TS_NTSC,
                                                                                  RES_12M);
				}
				#ifdef _SDK_SC338Q_64M_
				else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC8238_4K ||
                        ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OS08C10)
				{
					pstMobileStream[i].Fps = SensorManage::Instance()->GetMaxFps(i, TS_NTSC,
                                                                                  RES_4K);
				}
				#endif
				else
				{
					pstMobileStream[i].Fps = 30;
				}
				
			#if defined(_SDK_NT98528_)
                if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC8238_4K) //hdp
                {
                    pstMobileStream[i].Fps = SensorManage::Instance()->GetMaxFps(i, TS_NTSC,
                                                                                  RES_12M);
                }
            #endif
			}
			else
			{
				if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OV12895_12M) //wy
				{
					pstMobileStream[i].Fps = SensorManage::Instance()->GetMaxFps(i, TS_PAL,
                                                                                  RES_12M);
				}
				#ifdef _SDK_SC338Q_64M_
				else if(ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_SC8238_4K ||
                        ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_OS08C10)
				{
					pstMobileStream[i].Fps = SensorManage::Instance()->GetMaxFps(i, TS_PAL,
                                                                                  RES_4K);
				}
				#endif
				else
				{
					pstMobileStream[i].Fps = 25;
				}
			}
			
		#endif
			pstMobileStream[i].VideoQuality = 5;
			pstMobileStream[i].IFrameInterval = pstMobileStream[i].Fps * 2;
			pstMobileStream[i].LoadBalancing = 0;
			pstMobileStream[i].Audiotype = AT_G711A;
			pstMobileStream[i].AudioBitRate = AudioBR_64k;
		#if defined (__PLATFORM_MTK_MSC329Q__)
			pstMobileStream[i].AudioSwitch = SWITCH_OFF;
		#else
			if (pIpcJParmManage().getFuncSwitch()->DualTalkEnable == RS_TRUE || pIpcJParmManage().getFuncSwitch()->AudioShowFlag == RS_TRUE || \
				ProductType::Instance()->GetFuncsFormProductType()->AudioShowFlag == RS_TRUE)
			{
				pstMobileStream[i].AudioSwitch = SWITCH_ON;
			}
			else
			{
				pstMobileStream[i].AudioSwitch = SWITCH_OFF;
			}
		#endif
			if (pstMobileStream[i].VideoType == VT_H264)
			{
				pstMobileStream[i].ProfileLevel = PL_BASELINE;
			}
			else
			{
				pstMobileStream[i].ProfileLevel = PL_MAINPROFILE;
			}
			
			pstMobileStream[i].UseVideoTypePlus = 0;
		}
		return true;
	}
	return false;
}

bool rsDefaultStreamFourth(MobileStreamParamOld_t* pstFourthStream)
{
	if(pstFourthStream)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			pstFourthStream[i].VideoSwtich = SWITCH_ON;
			pstFourthStream[i].VideoType = VT_H264;
			pstFourthStream[i].BitrateType = CONST_BITRATE;
			pstFourthStream[i].BitrateMode = 0;
		#if defined (__PLATFORM_MTK_MSC329Q__)
			pstFourthStream[i].Bitrate = SUB_BITRATE_256k;
			pstFourthStream[i].CustomBitrate = 256;
		#else
			pstFourthStream[i].Bitrate = SUB_BITRATE_512k;
			pstFourthStream[i].CustomBitrate = 512;
		#endif
			pstFourthStream[i].Fps = 10;
			pstFourthStream[i].VideoQuality = 5;
			pstFourthStream[i].IFrameInterval = pstFourthStream[i].Fps * 2;
			pstFourthStream[i].LoadBalancing = 0;
			pstFourthStream[i].Audiotype = AT_G711A;
			pstFourthStream[i].AudioBitRate = AudioBR_64k;
		#if defined (__PLATFORM_MTK_MSC329Q__)
			pstFourthStream[i].AudioSwitch = SWITCH_OFF;
		#else
			if (pIpcJParmManage().getFuncSwitch()->DualTalkEnable == RS_TRUE || pIpcJParmManage().getFuncSwitch()->AudioShowFlag == RS_TRUE ||\
				ProductType::Instance()->GetFuncsFormProductType()->AudioShowFlag == RS_TRUE)
			{
				pstFourthStream[i].AudioSwitch = SWITCH_ON;
			}
			else
			{
				pstFourthStream[i].AudioSwitch = SWITCH_OFF;
			}
		#endif
			if (pstFourthStream[i].VideoType == VT_H264)
			{
				pstFourthStream[i].ProfileLevel = PL_BASELINE;
			}
			else
			{
				pstFourthStream[i].ProfileLevel = PL_MAINPROFILE;
			}
			if ((ProductType::Instance()->GetProductTypeInfo()->sensorType[i] == SENSOR_IMX326_5M) &&
                (pIpcJParmManage().getFuncSwitch()->FishEyeResolutionEnable))
			{
				pstFourthStream[i].Resolution = RES_FE_480;
			}
			else if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable == RS_TRUE)
			{
				pstFourthStream[i].Resolution = RES_960P;
			}
			else if (pIpcJParmManage().getFuncSwitch()->IPC4KEnable == RS_TRUE)
			{
				pstFourthStream[i].Resolution = RES_VGA;
			}
			else
			{
				pstFourthStream[i].Resolution = RES_VGA;
			}
			pstFourthStream[i].UseVideoTypePlus = 0;
		}
		return true;
	}
	return false;
}

bool rsDefaultStreamArea(CutAreaStreamOld_t* pstAreaStream)
{
	if (pstAreaStream)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			pstAreaStream[i].x = 128;
			pstAreaStream[i].y = 128;
			pstAreaStream[i].w = 320;
			pstAreaStream[i].h = 240;
			pstAreaStream[i].areaSwitch = 0;
		}
		return true;
	}
	return false;
}

bool rsDefaultSchedule(ScheduleParamOld_t* pstSchedule)
{
	if (pstSchedule)
	{
		rs_memset_s(pstSchedule->EmailScheduleExt, sizeof(pstSchedule->EmailScheduleExt), 0, sizeof(pstSchedule->EmailScheduleExt));
		
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			for (RS_U8 w = 0; w < 7; w++)
			{
				for (RS_U8 h = 0; h < 48; h++)
				{
					SET_BIT_UNINT(&pstSchedule->Schedule[i][w][h], 0); 
					SET_BIT_UNINT(&pstSchedule->Schedule[i][w][h], 1); 
					SET_BIT_UNINT(&pstSchedule->Schedule[i][w][h], 2); 
					SET_BIT_UNINT(&pstSchedule->Schedule[i][w][h], 7); 
					SET_BIT_UNINT(&pstSchedule->Schedule[i][w][h], 17); 
					SET_BIT_UNINT(&pstSchedule->Schedule[i][w][h], 18); 
					CLR_BIT_UNINT(&pstSchedule->Schedule[i][w][h], 24); 
					CLR_BIT_UNINT(&pstSchedule->Schedule[i][w][h], 25); 
					CLR_BIT_UNINT(&pstSchedule->Schedule[i][w][h], 26); 
					CLR_BIT_UNINT(&pstSchedule->Schedule[i][w][h], 31); 
					SET_BIT_UNINT(&pstSchedule->ScheduleExt[i][w][h], 6); 
					CLR_BIT_UNINT(&pstSchedule->ScheduleExt[i][w][h], 30); 

					
				}
			}
		}
		return true;
	}
	return false;
}

bool rsDefaultSmartSchedule(ScheduleParamOld_t* pstSchedule)
{
	if (pstSchedule)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			for (RS_U8 w = 0; w < 7; w++)
			{
				for (RS_U8 h = 0; h < 48; h++)
				{
					CLR_BIT_UNINT(&pstSchedule->ScheduleExt[i][w][h], 0); 
					CLR_BIT_UNINT(&pstSchedule->ScheduleExt[i][w][h], 1); 
					CLR_BIT_UNINT(&pstSchedule->ScheduleExt[i][w][h], 24); 
					
				}
			}
		}
		return true;
	}
	return false;
}

bool rsDefaultRecordGeneral(RecGeneralParamOld_t* pstGeneral)
{
	if (pstGeneral)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			pstGeneral[i].ChnSwitch = SWITCH_ON;
			pstGeneral[i].PreRecSwitch = SWITCH_ON;
		#ifdef _SUPPORT_NETWORK_GB28181_
			pstGeneral[i].OffLineRecSwitch = SWITCH_ON;
		#else
			pstGeneral[i].OffLineRecSwitch = SWITCH_OFF;
		#endif
			pstGeneral[i].RecordMode = 0;
			pstGeneral[i].RecordState = 0;
			pstGeneral[i].RecStreamMode = 0;
		}
		return true;
	}
	return false;
}

bool rsDefaultRecordColor(ColorParamOld_t* pstColor)
{
	if (pstColor)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			pstColor[i].Bright = 128;
			pstColor[i].Contrast = 128;
			pstColor[i].Hue = 128;
			pstColor[i].Saturation = 128;
			pstColor[i].Sharpness = 128;
		}
		return true;
	}
	return false;
}

bool rsDefaultBlackWhiteColor(BlackWhiteColorParamOld_t* pstBlackWhiteColor)
{
	if (pstBlackWhiteColor)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			pstBlackWhiteColor[i].Bright = 128;
			pstBlackWhiteColor[i].Contrast = 128;
			pstBlackWhiteColor[i].Hue = 128;
			pstBlackWhiteColor[i].Saturation = 128;
			pstBlackWhiteColor[i].Sharpness = 128;
		}
		return true;
	}
	return false;
}

bool rsDefaultRecordSmart(SmartRecordParamOld_t* pstSmart)
{
	if (pstSmart)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			pstSmart[i].SmartType = 0;
		}
		return true;
	}
	return false;
}

bool rsDefaultRecordTimingSnap(TimingSnapParamOld_t* pstSnap)
{
	if (pstSnap)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			pstSnap[i].SnapSwitch = SWITCH_OFF;
			pstSnap[i].SnapInterval = 5;
			pstSnap[i].SnapType |= (0x01 << ALARM_MOTION);
			pstSnap[i].SnapQua = 0;
		}
		return true;
	}
	return false;
}

bool rsDefaultRecordVolume(VolumeParamOld_t* pstVolume)
{
	if(pstVolume)
	{
		pstVolume->AudioBitRate = AudioBR_64k;
		#if defined(_SDK_NT98529_) || defined(_SDK_SC30KQ_128M_) || defined(_SDK_NT98525_) || defined(_SDK_SC338Q_64M_) || defined(_SDK_SC338Q_128M_)
		if(pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable)
		{
			pstVolume->LineOutVolume = 9;
			pstVolume->MicInVolume = 9;
			pstVolume->SirenVolume = 9;
		}
		else
		{
			pstVolume->LineOutVolume = 7;
			pstVolume->MicInVolume = 7;
			pstVolume->SirenVolume = 7;
		}
		#else
			pstVolume->LineOutVolume = 7;
			pstVolume->MicInVolume = 7;
			pstVolume->SirenVolume = 7;
		#endif	
	
		
		pstVolume->Audiotype = AT_G711A;
		
		if (pIpcJParmManage().getFuncSwitch()->DualTalkEnable == RS_TRUE || pIpcJParmManage().getFuncSwitch()->AudioShowFlag == RS_TRUE || ProductType::Instance()->GetFuncsFormProductType()->AudioShowFlag ==RS_TRUE)
		{
			pstVolume->AudioSwitch = SWITCH_ON;		}
		else
		{
			pstVolume->AudioSwitch = SWITCH_OFF;
		}
		
		
		
		return true;
	}
	return false;
}

bool rsDefaultLiveGeneral(LiveGeneralParamOld_t* pstLive, MainStreamParamOld_t* pMainStream, SubStreamParamOld_t* pSubStream, MobileStreamParamOld_t* pMobileStream)
{
	if (pstLive)
	{
		pstLive->LiveStreamChoice = 0;
		pstLive->ShowActionSwitch = 1;

		 
		//MainStreamParam_t* pMainStream = IpcParameter::Instance()->GetStructPtr<MainStreamParam_t>(TYPE_STREAM_MAIN); 
		//SubStreamParam_t* pSubStream = IpcParameter::Instance()->GetStructPtr<SubStreamParam_t>(TYPE_STREAM_SUB); 
		//MobileStreamParam_t* pMobileStream = IpcParameter::Instance()->GetStructPtr<MobileStreamParam_t>(TYPE_STREAM_MOBILE); 
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			for (RS_U8 k = 0; k < sizeof(pMainStream[i].RoiParam) / sizeof(pMainStream[i].RoiParam[0]); k++)
			{
				pMainStream[i].RoiParam[k].RoiIndex = 0;
				pMainStream[i].RoiParam[k].RoiSwitch = 0;
				pMainStream[i].RoiParam[k].IsAbsQp = 0;

				
				pMainStream[i].RoiParam[k].ROILevel = 1;
				pMainStream[i].RoiParam[k].ROIBgFrameRate = pMainStream[i].Fps - 1;
				
				pMainStream[i].RoiParam[k].Rect.X = 0;
				pMainStream[i].RoiParam[k].Rect.Y = 0;
				pMainStream[i].RoiParam[k].Rect.Width = 0;
				pMainStream[i].RoiParam[k].Rect.Height = 0;
			}
			for (RS_U8 k = 0; k < sizeof(pMobileStream[i].RoiParam) / sizeof(pMobileStream[i].RoiParam[0]); k++)
			{
				pMobileStream[i].RoiParam[k].RoiIndex = 0;
				pMobileStream[i].RoiParam[k].RoiSwitch = 0;
				pMobileStream[i].RoiParam[k].IsAbsQp = 0;

				
				pMobileStream[i].RoiParam[k].ROILevel = 1;
				pMobileStream[i].RoiParam[k].ROIBgFrameRate = pMobileStream[i].Fps - 1;
				
				pMobileStream[i].RoiParam[k].Rect.X = 0;
				pMobileStream[i].RoiParam[k].Rect.Y = 0;
				pMobileStream[i].RoiParam[k].Rect.Width = 0;
				pMobileStream[i].RoiParam[k].Rect.Height = 0;
			}
			for (RS_U8 k = 0; k < sizeof(pSubStream[i].RoiParam) / sizeof(pSubStream[i].RoiParam[0]); k++)
			{
				pSubStream[i].RoiParam[k].RoiIndex = 0;
				pSubStream[i].RoiParam[k].RoiSwitch = 0;
				pSubStream[i].RoiParam[k].IsAbsQp = 0;

				
				pSubStream[i].RoiParam[k].ROILevel = 1;
				pSubStream[i].RoiParam[k].ROIBgFrameRate = pSubStream[i].Fps - 1;
				
				pSubStream[i].RoiParam[k].Rect.X = 0;
				pSubStream[i].RoiParam[k].Rect.Y = 0;
				pSubStream[i].RoiParam[k].Rect.Width = 0;
				pSubStream[i].RoiParam[k].Rect.Height = 0;
			}
		}
		return true;
	}
	return false;
}

#ifdef _SUPPORT_THERMAL_
bool rsDefaultLiveOsd(OSDParamOld_t (*pstOsd)[MAX_OSD_NUM] , SysGeneralParamOld_t* pstGeneral)
#else
bool rsDefaultLiveOsd(OSDParamOld_t (*pstOsd)[8] , SysGeneralParamOld_t* pstGeneral)
#endif
{
	if(!pstOsd)
	{	
		return false;
	}
	for (RS_U8 chn = 0; chn < MAX_CHN_NUM; chn++)
	{
		if(pstOsd[chn])
		{
		#ifdef _SUPPORT_THERMAL_
			for (RS_U8 i = 0; i < MAX_OSD_NUM; i++)
		#else
			for (RS_U8 i = 0; i < 8; i++)
		#endif
			{
				if (chn == 0)
				{
				#ifdef SUPPORT_MULITEDITABLE_OSD
					if (i == OSD_CHN_NAME || i == OSD_CHN_NAME1 || i == OSD_CHN_NAME2 || i == OSD_CHN_PLATE)
				#else
					if (i == OSD_CHN_NAME)
				#endif
					{
						if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable == RS_TRUE || pIpcJParmManage().getFuncSwitch()->FishEyeResolutionEnable == RS_TRUE)
						{
							pstOsd[chn][i].OSDSwitch = SWITCH_OFF;
							pstOsd[chn][i].Rect.X = 220;
							pstOsd[chn][i].Rect.Y = 50;
						}
						else
						{
							pstOsd[chn][i].OSDSwitch = SWITCH_ON;
						#ifdef SUPPORT_MULITEDITABLE_OSD
							pstOsd[chn][i].Rect.X = 50;
							pstOsd[chn][i].Rect.Y = 50 * ((i == OSD_CHN_PLATE) ? (i - 1) : i) + 50;
						#else
							pstOsd[chn][i].Rect.X = 290;
							pstOsd[chn][i].Rect.Y = 0;
						#endif
						}
						pstOsd[chn][i].OSDType = i;
						pstOsd[chn][i].Alpha = 64;
						pstOsd[chn][i].Rect.Width = 0;
						pstOsd[chn][i].Rect.Height = 0;
						pstOsd[chn][i].ShowCarNumFlag = SWITCH_OFF;
						pstOsd[chn][i].ShowGPSFlag = SWITCH_ON;
						pstOsd[chn][i].ShowSpeedFlag = SWITCH_OFF;
					#ifdef SUPPORT_MULITEDITABLE_OSD
						rs_sprintf_s(pstOsd[chn][i].Content, sizeof(pstOsd[chn][i].Content), "Camera%d", ((i == OSD_CHN_PLATE) ? (i - 2) : (i - 1)));
					#else
						rs_memcpy_s(pstOsd[chn][i].Content, sizeof(pstOsd[chn][i].Content), "Camera", sizeof("Camera"));
					#endif
					}
					else if (i == OSD_PREVIEW_TIME)
					{
						if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable == RS_TRUE || pIpcJParmManage().getFuncSwitch()->FishEyeResolutionEnable == RS_TRUE)
						{
							pstOsd[chn][i].OSDSwitch = SWITCH_OFF;
							pstOsd[chn][i].Rect.X = 370;
							pstOsd[chn][i].Rect.Y = 50;
						}
						else
						{
							pstOsd[chn][i].OSDSwitch = SWITCH_ON;
							pstOsd[chn][i].Rect.X = 390;
							pstOsd[chn][i].Rect.Y = 0;
						}
						pstOsd[chn][i].OSDType = i;
						pstOsd[chn][i].Alpha = 64;
						pstOsd[chn][i].Rect.Width = 0;
						pstOsd[chn][i].Rect.Height = 0;
						rs_memset_s(pstOsd[chn][i].Content, sizeof(pstOsd[chn][i].Content), 0, sizeof(pstOsd[chn][i].Content));
					}
					else if (i == OSD_CHN_PIC)
					{
						pstOsd[chn][i].OSDSwitch = pstGeneral->WatermarkSwitch;
						pstOsd[chn][i].OSDType = i;
						pstOsd[chn][i].Rect.X = 683;
						pstOsd[chn][i].Rect.Y = 0;
					}
					else if (i == OSD_CHN_ALARM)
					{
						pstOsd[chn][i].OSDSwitch = SWITCH_OFF;
						pstOsd[chn][i].OSDType = i;
						pstOsd[chn][i].Rect.X = 0;
						pstOsd[chn][i].Rect.Y = 50;
					}
					else
					{
						pstOsd[chn][i].OSDSwitch = SWITCH_OFF;
						pstOsd[chn][i].OSDType = i;
						pstOsd[chn][i].Alpha = 128;
						pstOsd[chn][i].Rect.X = 0;
						pstOsd[chn][i].Rect.Y = 0;
						pstOsd[chn][i].Rect.Width = 0;
						pstOsd[chn][i].Rect.Height = 0;
						rs_memset_s(pstOsd[chn][i].Content, sizeof(pstOsd[chn][i].Content), 0, sizeof(pstOsd[chn][i].Content));
					}
				}
				else
				{
					pstOsd[chn][i].OSDSwitch = SWITCH_OFF;
					pstOsd[chn][i].OSDType = i;
					pstOsd[chn][i].Alpha = 128;
					pstOsd[chn][i].Rect.X = 0;
					pstOsd[chn][i].Rect.Y = 0;
					pstOsd[chn][i].Rect.Width = 0;
					pstOsd[chn][i].Rect.Height = 0;
					rs_memset_s(pstOsd[chn][i].Content, sizeof(pstOsd[chn][i].Content), 0, sizeof(pstOsd[chn][i].Content));
				}
				
				if (pIpcJParmManage().getFuncSwitch()->FishEyeResolutionEnable == RS_FALSE)
				{
					pstOsd[chn][i].OSDInvertSwitch = SWITCH_ON;
				}
				else
				{
					pstOsd[chn][i].OSDInvertSwitch = SWITCH_OFF;
				}
			}
		}
		else
		{
			return false;
		}
	}
	return true;
}

bool rsDefaultLiveCover(CoverParamOld_t (*pCover)[4])
{
	if(!pCover)
	{
		return false;
	}
	for (RS_U8 chn = 0; chn < MAX_CHN_NUM; chn++)
	{
		if (pCover[chn])
		{
			for (RS_U8 i = 0; i < 4; i++)
			{
				pCover[chn][i].CoverEnable = SWITCH_OFF;
				pCover[chn][i].CoverSwitch = SWITCH_OFF;
				pCover[chn][i].Rect.X = 160 * i + 60;
				pCover[chn][i].Rect.Y = 100;
				pCover[chn][i].Rect.Width = 100;
				pCover[chn][i].Rect.Height = 100;
			}
		}
		else
			return false;
	}
	return true;
}


bool rsDefaultNetGeneral(NetGeneralParamOld_t* pstGeneral)
{
	if (pstGeneral)
	{
		rs_memset_s(pstGeneral, sizeof(NetGeneralParamOld_t), 0, sizeof(NetGeneralParamOld_t));
		pstGeneral->IPAddr[0] = 192;
		pstGeneral->IPAddr[1] = 168;
		pstGeneral->IPAddr[2] = 1;
		pstGeneral->IPAddr[3] = 168;

		pstGeneral->Netmask[0] = 255;
		pstGeneral->Netmask[1] = 255;
		pstGeneral->Netmask[2] = 255;
		pstGeneral->Netmask[3] = 0;

		pstGeneral->Gateway[0] = 192;
		pstGeneral->Gateway[1] = 168;
		pstGeneral->Gateway[2] = 1;
		pstGeneral->Gateway[3] = 1;

		pstGeneral->Dns1[0] = 192;
		pstGeneral->Dns1[1] = 168;
		pstGeneral->Dns1[2] = 1;
		pstGeneral->Dns1[3] = 1;

		pstGeneral->Dns2[0] = 8;
		pstGeneral->Dns2[1] = 8;
		pstGeneral->Dns2[2] = 8;
		pstGeneral->Dns2[3] = 8;

		rs_memset_s(pstGeneral->PPPOEuser, sizeof(pstGeneral->PPPOEuser), 0, sizeof(pstGeneral->PPPOEuser));
		rs_memset_s(pstGeneral->Password, sizeof(pstGeneral->Password), 0, sizeof(pstGeneral->Password));

	#if defined(_UI_5_0_)
		pstGeneral->NetworkMode = 0x00;
		SET_BIT(&pstGeneral->NetworkMode, DHCP);
	#else
		pstGeneral->NetworkMode = DHCP;
	#endif
		pstGeneral->UseUPNP = 1;
		pstGeneral->WebPort = 80;

		
		pstGeneral->ClientPort = 9000;
		

		
		pstGeneral->MobilePort = 8000;	// hkprotocol port
		

		pstGeneral->u8UPnPAuto = 1;
		pstGeneral->u16ClientPortEx = pstGeneral->ClientPort;
		pstGeneral->u16WebPortEx = pstGeneral->WebPort;
		pstGeneral->u16httpsPortEx = 443;
		pstGeneral->u16RtspPortEx = 554;
		for(int ch = 0; ch < MAX_CHN_NUM; ch++)
		    SET_BIT(&pstGeneral->VideoPwdTransfer, ch);
		
		rs_memset_s(pstGeneral->NewUseUPNP, sizeof(pstGeneral->NewUseUPNP), 0, sizeof(pstGeneral->NewUseUPNP));			
		rs_memset_s(pstGeneral->NewUPnPAuto, sizeof(pstGeneral->NewUPnPAuto), 1, sizeof(pstGeneral->NewUPnPAuto));
		return true;
	}
	return false;
}

bool rsDefaultNetWifi(WifiParamOld_t* pstWifi)
{
	if (pstWifi)
	{
		rs_memset_s(pstWifi, sizeof(WifiParamOld_t), 0, sizeof(WifiParamOld_t));
		return true;
	}
	return false;
}

bool rsDefaultNet3G(Net3GParamOld_t* pstNet3G)
{
	if (pstNet3G)
	{
		rs_memset_s(pstNet3G, sizeof(Net3GParamOld_t), 0, sizeof(Net3GParamOld_t));
		pstNet3G->NetworkType = WCDMA;
		pstNet3G->ConnectProcotol = 0;
		rs_memcpy_s(pstNet3G->Apn, sizeof(pstNet3G->Apn), "3gnet", sizeof("3gnet"));
		rs_memcpy_s(pstNet3G->DataServer, sizeof(pstNet3G->DataServer), "*99#", sizeof("*99#"));
		rs_memcpy_s(pstNet3G->UserName, sizeof(pstNet3G->UserName), "card", sizeof("card"));
		rs_memcpy_s(pstNet3G->Password, sizeof(pstNet3G->Password), "card", sizeof("card"));
		return true;
	}
	return false;
}

bool rsDefaultNetPlatform(PlatformParamOld_t* pstPlatform)
{
	if (pstPlatform)
	{
		rs_memset_s(pstPlatform, sizeof(PlatformParamOld_t), 0, sizeof(PlatformParamOld_t));
		return true;
	}
	return false;
}

bool rsDefaultNetMobile(MobileParamOld_t* pstMobile)
{
	if (pstMobile)
	{
		rs_memset_s(pstMobile, sizeof(MobileParamOld_t), 0, sizeof(MobileParamOld_t));
		rs_strcpy_s(pstMobile->UserName, sizeof(pstMobile->UserName), USER_CONFIG);
		rs_strcpy_s(pstMobile->UserPwd, sizeof(pstMobile->UserPwd), EASYSTRING_6);
		return true;
	}
	return false;
}

bool rsDefaultStreamAlarm(CameraParamOld_t* pstCamera, MainStreamParamOld_t* pstAlarmStream)
{
	if (pstCamera && pstAlarmStream)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			pstAlarmStream[i].BitrateType = CONST_BITRATE;
			pstAlarmStream[i].BitrateMode = 0;
			pstAlarmStream[i].VideoType = VT_H265;
			pstAlarmStream[i].Resolution = SensorManage::Instance()->GetMaxRes(i, MENC_TYPE_BIGSTREAM);
            pstAlarmStream[i].Fps = SensorManage::Instance()->GetMaxFps(i, (tvsystem_t)pstCamera[i].FlickerCtrl,
                                                                          (Resolution_E)pstAlarmStream[i].Resolution);
			pstAlarmStream[i].VideoQuality = 5;
			pstAlarmStream[i].IFrameInterval = pstAlarmStream[i].Fps * 2;
			pstAlarmStream[i].LoadBalancing = 0;
			pstAlarmStream[i].Audiotype = AT_G711A;
			pstAlarmStream[i].AudioBitRate = AudioBR_64k;
			if (pIpcJParmManage().getFuncSwitch()->FishEyeEnable || pIpcJParmManage().getFuncSwitch()->IPC4KEnable)
			{
				pstAlarmStream[i].Bitrate = MAIN_BITRATE_8192k;
				pstAlarmStream[i].CustomBitrate = 8192;
			}
			else
			{
				pstAlarmStream[i].Bitrate = MAIN_BITRATE_4096k;
				pstAlarmStream[i].CustomBitrate = 4096;
			}
			if (pIpcJParmManage().getFuncSwitch()->DualTalkEnable == RS_TRUE || pIpcJParmManage().getFuncSwitch()->AudioShowFlag == RS_TRUE)
			{
				pstAlarmStream[i].AudioSwitch = SWITCH_ON;
			}
			else
			{
				pstAlarmStream[i].AudioSwitch = SWITCH_OFF;
			}
			if (pstAlarmStream[i].VideoType == VT_H264)
			{
				pstAlarmStream[i].ProfileLevel = PL_BASELINE;
			}
			else
			{
				pstAlarmStream[i].ProfileLevel = PL_MAINPROFILE;
			}
			pstAlarmStream[i].UseVideoTypePlus = 0;
			pstAlarmStream[i].ETRSwitch = 0;
		}
		return true;
	}
	return false;
}

bool rsDefaultNetEmail(EmailParamOld_t* pstEmail)
{
	if (pstEmail)
	{
		rs_memset_s(pstEmail, sizeof(EmailParamOld_t), 0, sizeof(EmailParamOld_t));
		pstEmail->EmailSwitch = SWITCH_OFF;
		pstEmail->EmailSwitchCheck = SWITCH_OFF;
		pstEmail->SSLSwitch = SWITCH_OFF;
		pstEmail->Port = 25;
		pstEmail->Intervaltime = 1;
		return true;
	}
	return false;
}

bool rsDefaultNetEmailNew(NewEmailParamOld_t* pstEmail)
{
	if (pstEmail)
	{
		rs_memset_s(pstEmail, sizeof(NewEmailParamOld_t), 0, sizeof(NewEmailParamOld_t));
		pstEmail->EmailSwitch = SWITCH_OFF;
		pstEmail->EmailSwitchCheck = SWITCH_OFF;
		pstEmail->SSLSwitch = SWITCH_OFF;
		pstEmail->Port = 25;
		pstEmail->Intervaltime = 1;
		return true;
	}
	return false;
}

bool rsDefaultNetDdns(DdnsParamOld_t* pstDdns)
{
	if (pstDdns)
	{
		pstDdns->DDNSUseFlag = 0x0; 
		pstDdns->extendDDNS = 0x0;
		
			pstDdns->DDNSUseFlag |= (1 << NO_IP);
			//if(pIpcJParmManage().getFuncSwitch()->IECustomer != CUSTOMER_EVERFOCUS)
			{
				//pstDdns->DDNSUseFlag |= (1 << DDNS_3322);
			}
		
		
		pstDdns->DDNSUseFlag |= (1 << DYNDNS);
		pstDdns->DdnsSwitch = SWITCH_OFF;
		pstDdns->UpdateInterval = 1;
		rs_memset_s(pstDdns->HostName, sizeof(pstDdns->HostName), 0, sizeof(pstDdns->HostName));
		rs_memset_s(pstDdns->ServerAddr, sizeof(pstDdns->ServerAddr), 0, sizeof(pstDdns->ServerAddr));
		rs_memset_s(pstDdns->UserName, sizeof(pstDdns->UserName), 0, sizeof(pstDdns->UserName));
		rs_memset_s(pstDdns->Password, sizeof(pstDdns->Password), 0, sizeof(pstDdns->Password));
		pstDdns->ServerAddr[0] = NO_IP;
		return true;
	}
	return false;
}

bool rsDefaultNetRtsp(RtspParamOld_t* pstRtsp, const UserParamOld_t *pstUser)
{
	if (pstRtsp && pstUser)
	{
		rs_memset_s(pstRtsp, sizeof(RtspParamOld_t), 0, sizeof(RtspParamOld_t));
		pstRtsp->RtspSwitch = SWITCH_ON;
		pstRtsp->RtspPort =  554;
		pstRtsp->CheckFlag = 1;
		pstRtsp->RTSPAuthType = 1;
		pstRtsp->AnonymousLogin = 0;
		pstRtsp->IPEYEEnable =  0;
		rs_strcpy_s(pstRtsp->RtspUserName, sizeof(pstRtsp->RtspUserName), pstUser[0].UserName);
		rs_strcpy_s(pstRtsp->RtspPassword, sizeof(pstRtsp->RtspPassword), pstUser[0].Password);
		return true;
	}
	return false;
}

bool rsDefaultNetFtp(FtpParamOld_t* pstFtp)
{
	if (pstFtp)
	{
		rs_memset_s(pstFtp, sizeof(FtpParamOld_t), 0, sizeof(FtpParamOld_t));
		pstFtp->FtpPort = 21;
		pstFtp->FtpSwitch = SWITCH_OFF;
		pstFtp->TimeInterval = 5;
		pstFtp->VideoSwitch = 0;
		return true;
	}
	return false;
}

bool rsDefaultNetFtpNew(NewFtpParamOld_t* pstFtp)
{
	if (pstFtp)
	{
		rs_memset_s(pstFtp, sizeof(NewFtpParamOld_t), 0, sizeof(NewFtpParamOld_t));
		pstFtp->FtpPort = 21;
		pstFtp->FtpSwitch = SWITCH_OFF;
		pstFtp->TimeInterval = 5;
		pstFtp->VideoSwitch = 0;
		return true;
	}
	return false;
}

bool rsDefaultNetCloud(CloudStorageParamOld_t* pstCloud)
{
	if (pstCloud)
	{
		rs_memset_s(pstCloud, sizeof(CloudStorageParamOld_t), 0, sizeof(CloudStorageParamOld_t));
		pstCloud->CloudSwitch = SWITCH_OFF;
		pstCloud->CloudType = 0;
		pstCloud->TimeTrigger = 0;
		rs_strcpy_s(pstCloud->DirName, sizeof(pstCloud->DirName), "CloudIPC");
		rs_strcpy_s(pstCloud->CloudVer, sizeof(pstCloud->CloudVer), "V1.0.0");
		pstCloud->CloudEmail.EmailSwitch = SWITCH_OFF;
		pstCloud->CloudFtp.FtpSwitch = SWITCH_OFF;
		return true;
	}
	return false;
}

bool rsDefaultNetP2p(P2PParamOld_t* pstP2p)
{
#ifdef _SUPPORT_NETWORK_P2PPUSH_
	if (pstP2p)
	{
		Rsp2pFlashParamOld_t pstP2pFlashParam = {0};
		FlashManage::Instance()->ReadFlash(FlashManage::P2PParam_E, &pstP2pFlashParam, sizeof(pstP2pFlashParam));
		
		rs_memset_s(pstP2p, sizeof(P2PParamOld_t), 0, sizeof(P2PParamOld_t));
		if (!FlashManage::Instance()->ReadFlash(FlashManage::P2PParam_E, &pstP2pFlashParam, sizeof(Rsp2pFlashParamOld_t)))
		{
			if (strlen(pstP2pFlashParam.P2PParamSet.Uid) > (sizeof(pstP2pFlashParam.P2PParamSet.Uid) - 1))
			{
				pstP2pFlashParam.P2PParamSet.Uid[sizeof(pstP2pFlashParam.P2PParamSet.Uid) - 1] = '\0';
			}

			DEBUG("*** Uid<%s> ...", pstP2pFlashParam.P2PParamSet.Uid);
			//MainThread::Instance()->GetP2pType(&pstP2pFlashParam.P2PParamSet);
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
		rs_memcpy_s(pstP2p, sizeof(P2PParamOld_t), &pstP2pFlashParam.P2PParamSet, sizeof(P2PParamOld_t));
		return true;
	}
#endif
	return false;
}

bool rsDefaultNetIpfilter(IPFilterParamOld_t* pstIpFilter)
{
	if(pstIpFilter)
	{
		rs_memset_s(pstIpFilter, sizeof(IPFilterParamOld_t), 0, sizeof(IPFilterParamOld_t));
		pstIpFilter->FilterSwitch = SWITCH_OFF;

	#ifndef _SDK_FLASH_8M_
		Cmder::system("/mnt/iptables -F");
		Cmder::system("/mnt/iptables -P INPUT ACCEPT");
	#endif
		return true;
	}
	return false;
}

bool rsDefaultNetIpfilterNew(NewIPFilterParamOld_t* pstIpFilter)
{
#if defined(_UI_5_0_)
	if (pstIpFilter)
	{
		rs_memset_s(pstIpFilter, sizeof(NewIPFilterParamOld_t), 0, sizeof(NewIPFilterParamOld_t));
		pstIpFilter->EnableIPFilter = SWITCH_OFF;

#ifndef _SDK_FLASH_8M_
		Cmder::system("/mnt/iptables -F");
		Cmder::system("/mnt/iptables -P INPUT ACCEPT");
#endif
		return true;
	}
#endif
	return false;
}

bool rsDefaultNetMulticast(MulticastParamOld_t* pstMulticast)
{
	if (pstMulticast)
	{
		rs_memset_s(pstMulticast, sizeof(MulticastParamOld_t), 0, sizeof(MulticastParamOld_t));
		pstMulticast->MulticastSwitch = 1;
		pstMulticast->SubMulticastwitch = 1;
		rs_memcpy_s(pstMulticast->MainMulticastAddr, sizeof(pstMulticast->MainMulticastAddr), MULTICASTADDR, sizeof(MULTICASTADDR));
		rs_memcpy_s(pstMulticast->SubMulticastAddr, sizeof(pstMulticast->SubMulticastAddr), MULTICASTADDR, sizeof(MULTICASTADDR));
		rs_memcpy_s(pstMulticast->MobileMulticastAddr, sizeof(pstMulticast->MobileMulticastAddr), MULTICASTADDR, sizeof(MULTICASTADDR));
		rs_memcpy_s(pstMulticast->AudioMulticastAddr, sizeof(pstMulticast->AudioMulticastAddr), MULTICASTADDR, sizeof(MULTICASTADDR));
		rs_memcpy_s(pstMulticast->MetadataMulticastAddr, sizeof(pstMulticast->MetadataMulticastAddr), MULTICASTADDR, sizeof(MULTICASTADDR));
		pstMulticast->MainMulticastPort = 10000;
		pstMulticast->SubMulticastPort = 10002;
		pstMulticast->MobileMulticastPort = 10004;
		pstMulticast->AudioMulticastPort = 10008;
		pstMulticast->MetadataMulticastPort = 10012;
		return true;
	}
	return false;
}

bool rsDefaultNetGB28181(GB28181ParamOld_t* pstGb28181)
{
	if (pstGb28181)
	{
		rs_memset_s(pstGb28181, sizeof(GB28181ParamOld_t), 0, sizeof(GB28181ParamOld_t));
		return true;
	}
	return false;
}

bool rsDefaultNetGB28181New(NewGB28181ParamOld_t* pstNewGb28181)
{
	if (pstNewGb28181)
	{
		rs_memset_s(pstNewGb28181, sizeof(NewGB28181ParamOld_t), 0, sizeof(NewGB28181ParamOld_t));
		return true;
		return true;
	}
	return false;
}

bool rsDefaultNetFtpUgrade(FtpUpgradeParamOld_t* pstFtpUpgrade , const KeyParamOld_t* pstKeyParam)
{
	if (pstFtpUpgrade)
	{
		rs_memset_s(pstFtpUpgrade, sizeof(FtpUpgradeParamOld_t), 0, sizeof(FtpUpgradeParamOld_t));
		pstFtpUpgrade->FtpUpgradeSwitch = SWITCH_OFF;
		pstFtpUpgrade->FtpUpgradeTips = 0;
		return true;
	}
	return false;
}

bool rsDefaultNetPush(PushInfoParamOld_t* pstPushInfo)
{
	if(pstPushInfo)
	{
		rs_memset_s(pstPushInfo, sizeof(PushInfoParamOld_t)*MAX_PUSH_NUM, 0, sizeof(PushInfoParamOld_t)*MAX_PUSH_NUM);
		return true;
	}
	return false;
}

#ifndef __PLATFORM_MTK_SSC335X__
bool rsDefaultNetIpv6(Ipv6settingOld_t* pstIpv6ParamSet)
{
	if (pstIpv6ParamSet)
	{
		rs_strcpy_s(pstIpv6ParamSet->Local_ipv6_addr, sizeof(pstIpv6ParamSet->Local_ipv6_addr), "fe80::223:63ff:fe0a:901b");
		rs_strcpy_s(pstIpv6ParamSet->Global_ipv6_addr, sizeof(pstIpv6ParamSet->Global_ipv6_addr), "fe80::223:63ff:fe0a:901b");
		rs_strcpy_s(pstIpv6ParamSet->ipv6_dns1_addr, sizeof(pstIpv6ParamSet->ipv6_dns1_addr), "2001:4860:4860::8888");
		rs_strcpy_s(pstIpv6ParamSet->ipv6_dns2_addr, sizeof(pstIpv6ParamSet->ipv6_dns2_addr), "2001:4860:4860::8844");
		pstIpv6ParamSet->prefixlen = 64;
		MainThread::Instance()->Initipv6Addr();
		CDEBUG(DBG_COLOR_GREEN, "clear IPV6 and default Link ipv6");
		return true;
	}
	return false;
}
#endif

bool rsDefaultNetSnmp(SnmpParamOld_t* pstSnmpParam)
{
	if (pstSnmpParam)
	{
		rs_memset_s(pstSnmpParam, sizeof(SnmpParamOld_t), 0, sizeof(SnmpParamOld_t));
#ifdef _UI_5_0_
		pstSnmpParam->SnmpVersions = 3;
		pstSnmpParam->SecurityLevel = 2;
#else
		pstSnmpParam->SnmpVersions = 0;
#endif
		pstSnmpParam->SnmpPort = 161;
		pstSnmpParam->Trapport = 162;
		rs_sprintf_s(pstSnmpParam->readcommunity , sizeof(pstSnmpParam->readcommunity), "public");		
		rs_sprintf_s(pstSnmpParam->writecommunity , sizeof(pstSnmpParam->writecommunity), "private");
		rs_sprintf_s(pstSnmpParam->TrapIPAddr , sizeof(pstSnmpParam->TrapIPAddr), "127.0.0.1");
		rs_sprintf_s(pstSnmpParam->Authentication[0].Username , sizeof(pstSnmpParam->Authentication[0].Username), "authOnlyUser");
		pstSnmpParam->Authentication[0].Authentication = 0;
		pstSnmpParam->Authentication[0].EncryptedType = 0;
		rs_sprintf_s(pstSnmpParam->Authentication[0].AuthenticationPassword , sizeof(pstSnmpParam->Authentication[0].AuthenticationPassword), EASYSTRING_8);
		rs_sprintf_s(pstSnmpParam->Authentication[0].EncryptedPassword , sizeof(pstSnmpParam->Authentication[0].EncryptedPassword), "872477003");
		rs_sprintf_s(pstSnmpParam->Authentication[1].Username , sizeof(pstSnmpParam->Authentication[1].Username), "authPrivUser");
		pstSnmpParam->Authentication[1].Authentication = 1;
		pstSnmpParam->Authentication[1].EncryptedType = 0;
		rs_sprintf_s(pstSnmpParam->Authentication[1].AuthenticationPassword , sizeof(pstSnmpParam->Authentication[1].AuthenticationPassword), EASYSTRING_8);
		rs_sprintf_s(pstSnmpParam->Authentication[1].EncryptedPassword , sizeof(pstSnmpParam->Authentication[1].EncryptedPassword ), "872477003");
		return true;
	}
	return false;
}

bool rsDefaultNetOnvif(OnvifParamOld_t* pstOnvifParam)
{
	if (pstOnvifParam)
	{
		rs_memset_s(pstOnvifParam, sizeof(OnvifParamOld_t), 0, sizeof(OnvifParamOld_t));
		rs_sprintf_s(pstOnvifParam->OnvifRuleName, sizeof(pstOnvifParam->OnvifRuleName), "MyMotionDetectorRule");
		rs_memset_s(pstOnvifParam->OnvifcellBits, 64, 0, 64);
		pstOnvifParam->DiscoveryMode.discoveryMode = 0;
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
		rs_sprintf_s(pstOnvifParam->DeviceScope.onvifScopes[0],  sizeof(pstOnvifParam->DeviceScope.onvifScopes[0]), "onvif://www.onvif.org/type/Network_Video_Transmitter");
		
		rs_sprintf_s(pstOnvifParam->DeviceScope.onvifScopes[1], sizeof(pstOnvifParam->DeviceScope.onvifScopes[1]), "onvif://www.onvif.org/hardware/IPCAMERA");
		

		rs_sprintf_s(pstOnvifParam->DeviceScope.onvifScopes[2], sizeof(pstOnvifParam->DeviceScope.onvifScopes[2]), "onvif://www.onvif.org/type/video_encoder");

		if (pIpcJParmManage().getFuncSwitch()->AudioShowFlag == RS_TRUE)
		{
			rs_sprintf_s(pstOnvifParam->DeviceScope.onvifScopes[3], sizeof(pstOnvifParam->DeviceScope.onvifScopes[3]), "onvif://www.onvif.org/type/audio_encoder");
		}
		
		rs_sprintf_s(pstOnvifParam->DeviceScope.onvifScopes[4],  sizeof(pstOnvifParam->DeviceScope.onvifScopes[4]), "onvif://www.onvif.org/location/%s", "UNKNOWN");//location
		
		
		
		rs_sprintf_s(pstOnvifParam->DeviceScope.onvifScopes[5],  sizeof(pstOnvifParam->DeviceScope.onvifScopes[5]), "onvif://www.onvif.org/name/%s", "IPC");//name
		
		
		
		rs_sprintf_s(pstOnvifParam->DeviceScope.onvifScopes[6],  sizeof(pstOnvifParam->DeviceScope.onvifScopes[6]), "onvif://www.onvif.org/Hardware/IPC");
		
		
		rs_sprintf_s(pstOnvifParam->DeviceScope.onvifScopes[7], sizeof(pstOnvifParam->DeviceScope.onvifScopes[7]), "onvif://www.onvif.org/Profile/Streaming");
		rs_sprintf_s(pstOnvifParam->DeviceScope.onvifScopes[8], sizeof(pstOnvifParam->DeviceScope.onvifScopes[8]), "onvif://www.onvif.org/type/ptz");
		if (pIpcJParmManage().getFuncSwitch()->RecToFileEnable == RS_TRUE)
		{
			rs_sprintf_s(pstOnvifParam->DeviceScope.onvifScopes[9], sizeof(pstOnvifParam->DeviceScope.onvifScopes[9]), "onvif://www.onvif.org/Profile/G");
		}
		rs_sprintf_s(pstOnvifParam->DeviceScope.onvifScopes[10],  sizeof(pstOnvifParam->DeviceScope.onvifScopes[10]), "onvif://www.onvif.org/Profile/T");
		rs_sprintf_s(pstOnvifParam->DeviceScope.onvifScopes[11],  sizeof(pstOnvifParam->DeviceScope.onvifScopes[11]), "onvif://www.onvif.org/Profile/M");
		rs_sprintf_s(pstOnvifParam->DeviceScope.onvifScopes[12],  sizeof(pstOnvifParam->DeviceScope.onvifScopes[12]), "onvif://www.onvif.org/Profile/MAC/%s",stringTmp);

		pstOnvifParam->RelayOutput.relayMode = 0;
		pstOnvifParam->RelayOutput.logicalState = 0;
		return true;
	}
	return false;
}

bool rsDefaultNetIpEye(IpeyeParamOld_t* pstIPeye)
{
	if (pstIPeye)
	{
		rs_memset_s(pstIPeye, sizeof(IpeyeParamOld_t), 0, sizeof(IpeyeParamOld_t));
		return true;
	}
	return false;
}

bool rsDefaultAlarmIo(IOParamOld_t* pstIoAlarm)
{
	if (pstIoAlarm)
	{
		rs_memset_s(pstIoAlarm, sizeof(IOParamOld_t)*MAX_CHN_NUM, 0, sizeof(IOParamOld_t)*MAX_CHN_NUM);
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			
			pstIoAlarm[i].IoAlarmSet = 2;
			pstIoAlarm[i].FlameDetection = 0;
			pstIoAlarm[i].AlarmOutManager[0] = 0;
			pstIoAlarm[i].RecordSwitch = SWITCH_ON;//SWITCH_OFF;
			
			pstIoAlarm[i].AlarmSetting = 0;
			pstIoAlarm[i].AlarmOutTime = 0;
			pstIoAlarm[i].RecordDelayTime = 0;
			pstIoAlarm[i].EmailLink = SWITCH_OFF;
			pstIoAlarm[i].FtpUploadSwitch = SWITCH_OFF;
			pstIoAlarm[i].CloudSwitch = SWITCH_OFF;
			pstIoAlarm[i].PushSwitch = SWITCH_OFF;
			pstIoAlarm[i].FtpVdUploadSwitch = SWITCH_OFF;
			pstIoAlarm[i].CloudVdSwitch = SWITCH_OFF;
		}
		return true;
	}
	return false;
}

bool rsDefaultAlarmMotion(MotionParamOld_t* pstMotionAlarm)
{
	if (pstMotionAlarm)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			
			pstMotionAlarm[i].MotionSwitch = SWITCH_ON;
			
			pstMotionAlarm[i].MotionZoneMaxRegionNum = 3;
			pstMotionAlarm[i].MotionZoneMode = 0;
			pstMotionAlarm[i].MotionZoneHeight = 0;
			pstMotionAlarm[i].MotionZoneWidth = 0;
			pstMotionAlarm[i].MotionZoneCoordinates[0][0] = 0;
			pstMotionAlarm[i].MotionZoneCoordinates[0][1] = 0;
			pstMotionAlarm[i].MotionZoneCoordinates[0][2] = 704;
			pstMotionAlarm[i].MotionZoneCoordinates[0][3] = 480;
			for (RS_U8 j = 1; j < 3; ++j)
			{
				pstMotionAlarm[i].MotionZoneCoordinates[j][0] = 0;
				pstMotionAlarm[i].MotionZoneCoordinates[j][1] = 0;
				pstMotionAlarm[i].MotionZoneCoordinates[j][2] = 0;
				pstMotionAlarm[i].MotionZoneCoordinates[j][3] = 0;
			}
			pstMotionAlarm[i].Sensitivity = 5;
			pstMotionAlarm[i].SensitivityExNight = 5;
			pstMotionAlarm[i].AlarmOutTime = 0;
			pstMotionAlarm[i].RecordDelayTime = 0;
			pstMotionAlarm[i].AlarmOutManager[0] = 0;
			pstMotionAlarm[i].EmailLink = SWITCH_ON;
			pstMotionAlarm[i].RecordSwitch = SWITCH_ON;
			pstMotionAlarm[i].FtpUploadSwitch = SWITCH_ON;
			pstMotionAlarm[i].PushSwitch = SWITCH_ON;
			pstMotionAlarm[i].CloudSwitch = SWITCH_OFF;
			pstMotionAlarm[i].CloudVdSwitch = SWITCH_OFF;
			pstMotionAlarm[i].loudAlarmLink = SWITCH_OFF;
			pstMotionAlarm[i].FtpVdUploadSwitch = SWITCH_OFF;
			pstMotionAlarm[i].SMDswitch = SWITCH_OFF;
			pstMotionAlarm[i].LightLinkage =  SWITCH_ON;
			rs_memset_s(pstMotionAlarm[i].RegionSetting, sizeof(pstMotionAlarm[i].RegionSetting), 0xFF, sizeof(pstMotionAlarm[i].RegionSetting));
		}
		return true;
	}
	return false;
}

bool rsDefaultAlarmPeaLine(PerimeterLineParamOld_t* pstPerimeterLine)
{
	if (pstPerimeterLine)
	{
		rs_memset_s(pstPerimeterLine, sizeof(PerimeterLineParamOld_t)*MAX_CHN_NUM, 0, sizeof(PerimeterLineParamOld_t)*MAX_CHN_NUM);
		pstPerimeterLine->Sensitive = 1;
		pstPerimeterLine->DrawLineEnable = SWITCH_ON;
		pstPerimeterLine->IVALines = SWITCH_ON;
		pstPerimeterLine->FtpUploadSwitch = SWITCH_OFF;
		pstPerimeterLine->CloudSwitch = SWITCH_OFF;
		pstPerimeterLine->FtpVdUploadSwitch = SWITCH_OFF;
		pstPerimeterLine->CloudVdSwitch = SWITCH_OFF;
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			pstPerimeterLine[i].ChnSwitch = SWITCH_OFF;
			
		}
		return true;
	}
	return false;
}

bool rsDefaultAlarmPeaPerimeter(PerimeterParamOld_t* pstPerimeter)
{
	if (pstPerimeter)
	{
		rs_memset_s(pstPerimeter, sizeof(PerimeterParamOld_t)*MAX_CHN_NUM, 0, sizeof(PerimeterParamOld_t)*MAX_CHN_NUM);
		pstPerimeter->Sensitive = 1;
		pstPerimeter->DrawLineEnable = SWITCH_ON;
		pstPerimeter->IVALines = SWITCH_ON;
		pstPerimeter->FtpUploadSwitch = SWITCH_OFF;
		pstPerimeter->CloudSwitch = SWITCH_OFF;
		pstPerimeter->FtpVdUploadSwitch = SWITCH_OFF;
		pstPerimeter->CloudVdSwitch = SWITCH_OFF;
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			pstPerimeter[i].ChnSwitch = SWITCH_OFF;
			
		}
		return true;
	}
	return false;
}

bool rsDefaultAlarmOsc(OscParamOld_t* pstOsc)
{
	if (pstOsc)
	{
		rs_memset_s(pstOsc, sizeof(OscParamOld_t)*MAX_CHN_NUM, 0, sizeof(OscParamOld_t)*MAX_CHN_NUM);
		pstOsc->Sensitive = 1;
		pstOsc->DrawLineEnable = SWITCH_ON;
		pstOsc->IVALines = SWITCH_ON;
		pstOsc->FtpUploadSwitch = SWITCH_OFF;
		pstOsc->CloudSwitch = SWITCH_OFF;
		pstOsc->FtpVdUploadSwitch = SWITCH_OFF;
		pstOsc->CloudVdSwitch = SWITCH_OFF;
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			pstOsc[i].ChnSwitch = SWITCH_OFF;
			
		}
		return true;
	}
	return false;
}

bool rsDefaultAlarmPd(PDFDCCParamOld_t* pstPD)
{
	if (pstPD)
	{
		rs_memset_s(pstPD, sizeof(PDFDCCParamOld_t)*MAX_CHN_NUM, 0, sizeof(PDFDCCParamOld_t)*MAX_CHN_NUM);
		pstPD->Sensitive = 1;
		pstPD->DrawLineEnable = SWITCH_ON;
		pstPD->IVALines = SWITCH_ON;
		pstPD->FtpUploadSwitch = SWITCH_OFF;
		pstPD->CloudSwitch = SWITCH_OFF;
		pstPD->FtpVdUploadSwitch = SWITCH_OFF;
		pstPD->CloudVdSwitch = SWITCH_OFF;
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			pstPD[i].ChnSwitch = SWITCH_OFF;
		#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC379G__) || defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_AX620__)
			pstPD[i].pdfd.SnapFrameNum = 1;
			pstPD[i].pdfd.RollRange = 30;
			pstPD[i].pdfd.PitchRange = 30;
			pstPD[i].RuleSwitch = 1;
			pstPD[i].pdfd.DetectType = 3;
			pstPD[i].RuleLine[0].StartX = 30;
			pstPD[i].RuleLine[0].StartY = 30;
			pstPD[i].RuleLine[0].EndX = 30;
			pstPD[i].RuleLine[0].EndY = 545;
			pstPD[i].RuleLine[1].StartX = 675;
			pstPD[i].RuleLine[1].StartY = 545;
			pstPD[i].RuleLine[1].EndX = 675;
			pstPD[i].RuleLine[1].EndY = 30;
			pstPD[i].pdfd.YawRange = 45;
			pstPD[i].pdfd.BlurStage = 100;
			pstPD[i].pdfd.MinPixel = 64;
			pstPD[i].pdfd.MaxPixel = 640;
			pstPD[i].SnapInterval = 2;
			pstPD[i].pdfd.SnapModel = 0;
			pstPD[i].Sensitive = 60;
			pstPD[i].pdfd.MotionDet = 1;
		#endif
			
		}
		return true;
	}
	return false;
}

bool rsDefaultAlarmFd(PDFDCCParamOld_t* pstFD)
{
	if (pstFD)
	{
		rs_memset_s(pstFD, sizeof(PDFDCCParamOld_t)*MAX_CHN_NUM, 0, sizeof(PDFDCCParamOld_t)*MAX_CHN_NUM);
		pstFD->Sensitive = 1;
		pstFD->DrawLineEnable = SWITCH_ON;
		pstFD->IVALines = SWITCH_ON;
		pstFD->FtpUploadSwitch = SWITCH_OFF;
		pstFD->CloudSwitch = SWITCH_OFF;
		pstFD->FtpVdUploadSwitch = SWITCH_OFF;
		pstFD->CloudVdSwitch = SWITCH_OFF;
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			pstFD[i].ChnSwitch = SWITCH_OFF;
		#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_MTK_SSC379G__) || defined(__PLATFORM_AX620__)
			pstFD[i].pdfd.SnapFrameNum = 1;
			pstFD[i].pdfd.RollRange = 30;
			pstFD[i].pdfd.PitchRange = 30;
			pstFD[i].RuleSwitch = 1;
			pstFD[i].RuleLine[0].StartX = 30;
			pstFD[i].RuleLine[0].StartY = 30;
			pstFD[i].RuleLine[0].EndX = 30;
			pstFD[i].RuleLine[0].EndY = 545;
			pstFD[i].RuleLine[1].StartX = 675;
			pstFD[i].RuleLine[1].StartY = 545;
			pstFD[i].RuleLine[1].EndX = 675;
			pstFD[i].RuleLine[1].EndY = 30;
			pstFD[i].RuleLine[16].StartX = 322;
			pstFD[i].RuleLine[16].StartY = 30;
			pstFD[i].RuleLine[16].EndX = 322;
			pstFD[i].RuleLine[16].EndY = 545;
			pstFD[i].pdfd.MotionDet = 0;
		#else
			pstFD[i].pdfd.SnapFrameNum = 3;
			pstFD[i].pdfd.RollRange = 45;
			pstFD[i].pdfd.PitchRange = 45;
		#endif
			pstFD[i].pdfd.YawRange = 45;
			pstFD[i].pdfd.BlurStage = 100;
			pstFD[i].pdfd.MinPixel = 64;
			pstFD[i].pdfd.MaxPixel = 640;
			pstFD[i].SnapInterval = 2;
			pstFD[i].pdfd.SnapModel = 2;
			
		}
		return true;
	}
	return false;
}

bool rsDefaultAlarmCC(PDFDCCParamOld_t* pstCC)
{
	if (pstCC)
	{
		rs_memset_s(pstCC, sizeof(PDFDCCParamOld_t)*MAX_CHN_NUM, 0, sizeof(PDFDCCParamOld_t)*MAX_CHN_NUM);
		pstCC->Sensitive = 1;
		pstCC->DrawLineEnable = SWITCH_ON;
		pstCC->IVALines = SWITCH_ON;
		pstCC->cc.CCRuleType = 1;
		pstCC->cc.stEnd.Hour = 23;
		pstCC->cc.stEnd.Minute = 59;
		pstCC->cc.stEnd.Second = 59;
		pstCC->cc.AlarmNum = 1;
		pstCC->FtpUploadSwitch = SWITCH_OFF;
		pstCC->CloudSwitch = SWITCH_OFF;
		pstCC->FtpVdUploadSwitch = SWITCH_OFF;
		pstCC->CloudVdSwitch = SWITCH_OFF;
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			pstCC[i].ChnSwitch = SWITCH_OFF;
			
		}
		return true;
	}
	return false;
}

bool rsDefaultAlarmHeatMap(HeatMapParamOld_t* pstHeatMap)
{
	if (pstHeatMap)
	{
		rs_memset_s(pstHeatMap, sizeof(HeatMapParamOld_t)*MAX_CHN_NUM, 0, sizeof(HeatMapParamOld_t)*MAX_CHN_NUM);
		pstHeatMap->RuleSwitch = 1;
		pstHeatMap->RuleLine[0].StartX = 0;
		pstHeatMap->RuleLine[0].StartY = 0;
		pstHeatMap->RuleLine[0].EndX = 704;
		pstHeatMap->RuleLine[0].EndY = 0;
		pstHeatMap->RuleLine[1].StartX = 704;
		pstHeatMap->RuleLine[1].StartY = 576;
		pstHeatMap->RuleLine[1].EndX = 0;
		pstHeatMap->RuleLine[1].EndY = 576;
		return true;
	}
	return false;
}

bool rsDefaultAlarmOd(ODParamOld_t* pstOdAlarm)
{
	if (pstOdAlarm)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			pstOdAlarm[i].ODSwitch = SWITCH_OFF;
			pstOdAlarm[i].Sensitivity = 3;
			pstOdAlarm[i].AlarmOutTime = 0;
			pstOdAlarm[i].RecordDelayTime = 0;
			pstOdAlarm[i].AlarmOutManager[0] = 0;
			pstOdAlarm[i].EmailLink = SWITCH_OFF;
			pstOdAlarm[i].RecordSwitch = SWITCH_OFF;
			pstOdAlarm[i].FtpUploadSwitch = SWITCH_OFF;
			pstOdAlarm[i].CloudSwitch = SWITCH_OFF;
			pstOdAlarm[i].PushSwitch = SWITCH_OFF;
			pstOdAlarm[i].FtpVdUploadSwitch = SWITCH_OFF;
			pstOdAlarm[i].CloudVdSwitch = SWITCH_OFF;
		}
		return true;
	}
	return false;
}

bool rsDefaultAlarmPirMotion(MotionPirParamOld_t* pstMotionPirAlarm)
{
	if (pstMotionPirAlarm)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			pstMotionPirAlarm[i].MotionPirSwitch =  SWITCH_ON;
			pstMotionPirAlarm[i].Sensitivity = 5;
			pstMotionPirAlarm[i].AlarmOutTime = 0;
			pstMotionPirAlarm[i].RecordDelayTime = 0;
			pstMotionPirAlarm[i].AlarmOutManager[0] = 0;
			pstMotionPirAlarm[i].EmailLink = SWITCH_ON;
			pstMotionPirAlarm[i].RecordSwitch = SWITCH_ON;
			pstMotionPirAlarm[i].FtpUploadSwitch = SWITCH_OFF;
			pstMotionPirAlarm[i].CloudSwitch = SWITCH_OFF;
			pstMotionPirAlarm[i].FtpVdUploadSwitch = SWITCH_OFF;
			pstMotionPirAlarm[i].CloudVdSwitch = SWITCH_OFF;
			pstMotionPirAlarm[i].PushSwitch = SWITCH_OFF;
			pstMotionPirAlarm[i].loudAlarmLink = SWITCH_OFF;
			pstMotionPirAlarm[i].LightLinkage =  SWITCH_ON;
			rs_memset_s(pstMotionPirAlarm[i].RegionSetting, sizeof(pstMotionPirAlarm[i].RegionSetting), 0xff, sizeof(pstMotionPirAlarm[i].RegionSetting));
		}
		return true;
	}
	return false;
}

bool rsDefaultSoundDetection(SoundDetectionParamOld_t* pstSoundDetection)
{
	if (pstSoundDetection)
	{
		rs_memset_s(pstSoundDetection, sizeof(SoundDetectionParamOld_t), 0, sizeof(SoundDetectionParamOld_t));
		pstSoundDetection->AudioAlarmSwitch = SWITCH_OFF;
		pstSoundDetection->RiseSwitch =  SWITCH_OFF;
		pstSoundDetection->RiseSensitivity = 50;
		pstSoundDetection->DeclineSwitch = SWITCH_OFF;
		pstSoundDetection->DeclineSensitivity = 50;
		pstSoundDetection->SoundIntensity = 50;
		pstSoundDetection->AlarmOut = SWITCH_OFF;
		pstSoundDetection->AlarmOutTime = 0;
		pstSoundDetection->RecordSwitch = SWITCH_OFF;
		pstSoundDetection->RecordDelayTime = 0;
		pstSoundDetection->EmailLink = SWITCH_OFF;
		pstSoundDetection->FtpUploadSwitch = SWITCH_OFF;
		pstSoundDetection->CloudSwitch = SWITCH_OFF;
		pstSoundDetection->FtpVdUploadSwitch = SWITCH_OFF;
		pstSoundDetection->CloudVdSwitch = SWITCH_OFF;
		pstSoundDetection->AudioInputEnable = SWITCH_OFF;
		pstSoundDetection->StructSize = sizeof(SoundDetectionParamOld_t);
		rs_memset_s(pstSoundDetection->TimeSchedule, sizeof(pstSoundDetection->TimeSchedule), 0xff, sizeof(pstSoundDetection->TimeSchedule));
		return true;
	}
	return false;
}

bool rsDefaultStorageDevice(StorageDevParamOld_t* pstMem)
{
	if (pstMem)
	{
		rs_memset_s(pstMem, sizeof(StorageDevParamOld_t), 0, sizeof(StorageDevParamOld_t));
		pstMem->OverWriteSwitch = SWITCH_ON;
		pstMem->OverWriteMode = 0;
		pstMem->OverWritePeriod = 0;
		pstMem->Redundancy = 0;
		return true;
	}
	return false;
}

bool rsDefaultPtzSeting(Ptz_Set_Old_t* pstPtz)
{
	if (pstPtz)
	{
		rs_memset_s(pstPtz, sizeof(Ptz_Set_Old_t), 0, sizeof(Ptz_Set_Old_t));
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			pstPtz->UnitPtz[i].Protocol = 0;
			pstPtz->UnitPtz[i].Baudrate = 3;
			pstPtz->UnitPtz[i].DataBit = 0;
			pstPtz->UnitPtz[i].StopBit = 0;
			pstPtz->UnitPtz[i].Check = 0;
			//pstPtz->UnitPtz[i].Number = 254;
			pstPtz->UnitPtz[i].EnablePtzCruise = 1;
			pstPtz->UnitPtz[i].reserve = 0;
		#ifdef __RS_DOME__
			pstPtz->UnitPtzFocus[i].FocusMode = 1;
		#endif
		}
		//PTZCtrl::Instance()->SavePtzSet(pstPtz); lwk
		return true;
	}
	return false;
}

bool rsDefaultFloodLight(FloodLightParamOld_t* pstFloodlight)
{
	if (pstFloodlight)
	{
		//rs_memset_s(pstFloodlight, sizeof(FloodLightParam_t), 0, sizeof(FloodLightParam_t));
		pstFloodlight->BrightTime =  60;
		pstFloodlight->FloodLightMode = 0;
		pstFloodlight->FloodLightSwitch =  SWITCH_ON;
		pstFloodlight->StrobeFrequency = 1;
		pstFloodlight->Sensitivity = 4;
		pstFloodlight->SensitivityExNight = 4;
		pstFloodlight->AlarmOutManager[0] = 0;
		pstFloodlight->AlarmOutTime = 0;
		pstFloodlight->RecordDelayTime = 0;
		pstFloodlight->CloudSwitch = SWITCH_OFF;
		pstFloodlight->EmailLink = SWITCH_OFF;
		pstFloodlight->FtpUploadSwitch = SWITCH_OFF;
		pstFloodlight->loudAlarmLink = SWITCH_OFF;
		pstFloodlight->PushSwitch = SWITCH_OFF;
		pstFloodlight->RecordSwitch = SWITCH_OFF;
		//pstFloodlight->SirenSwitch = SWITCH_OFF;
		//pstFloodlight->SirenType = 0;
		//pstFloodlight->SirenTime = 10;
		pstFloodlight->EnforcerLightSwitch = SWITCH_OFF;
		pstFloodlight->EnforcerBrightTime =  60;
		pstFloodlight->ColorImageCtrl =  0;
		pstFloodlight->StructSize = sizeof(FloodLightParamOld_t);
		rs_memset_s(pstFloodlight->TimeSchedule, sizeof(pstFloodlight->TimeSchedule), 0, sizeof(pstFloodlight->TimeSchedule));
		rs_memset_s(pstFloodlight->RegionSetting, sizeof(pstFloodlight->RegionSetting), 0xff, sizeof(pstFloodlight->RegionSetting));
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			for (RS_U8 w = 0; w < 7; w++)
			{
				for (RS_U8 h = 0; h < 48; h++)
				{
					pstFloodlight->TimeSchedule[i][w][h] = (h > 12 && h < 37) ? 0 : 1;
				}
			}
		}

		pstFloodlight->DeterrenceZoneMaxRegionNum = 3;
		pstFloodlight->DeterrenceZoneMode = 0;
		pstFloodlight->DeterrenceSwitch = 0;

		pstFloodlight->DeterrenceZoneCoordinates[0][0] = 0;
		pstFloodlight->DeterrenceZoneCoordinates[0][1] = 0;
		pstFloodlight->DeterrenceZoneCoordinates[0][2] = 704;
		pstFloodlight->DeterrenceZoneCoordinates[0][3] = 480;
		for (RS_U8 j = 1; j < 3; ++j)
		{
			pstFloodlight->DeterrenceZoneCoordinates[j][0] = 0;
			pstFloodlight->DeterrenceZoneCoordinates[j][1] = 0;
			pstFloodlight->DeterrenceZoneCoordinates[j][2] = 0;
			pstFloodlight->DeterrenceZoneCoordinates[j][3] = 0;
		}
		return true;
	}
	return false;
}

bool rsDefaultVoiceAlarm(FloodLightParamOld_t* pstFloodlight)
{
    if (pstFloodlight)
    {
        pstFloodlight->SirenSwitch = SWITCH_OFF;
		pstFloodlight->SirenType = 1;
        
        pstFloodlight->SirenTime = 10;
		std::vector<char> vHeadWrite(WRITE_BLOCK_SIZE, 0x0);
        if(pIpcJParmManage().getFuncSwitch()->EnforcerLightEnable)
        {
            std::shared_ptr<SirenDataInfoOld_t> Siren_HeadInfo = std::make_shared<SirenDataInfoOld_t>();
            for(int i = 0; i < 3; i++)
            {
                Siren_HeadInfo.get()->data[i].size[0] = 0xffffffff;
                Siren_HeadInfo.get()->data[i].size[1] = 0xffffffff;
                Siren_HeadInfo.get()->data[i].pos = 0xffffffff;
                rs_sprintf_s(Siren_HeadInfo.get()->data[i].name, sizeof(Siren_HeadInfo.get()->data[i].name), "User-defined%d", i+1);
                rs_memset_s(Siren_HeadInfo.get()->data[i].integrality, sizeof(Siren_HeadInfo.get()->data[i].integrality), 0, sizeof(Siren_HeadInfo.get()->data[i].integrality));
                Siren_HeadInfo.get()->num = 0;
                
                
            }
            rs_memcpy_s(vHeadWrite.data(), vHeadWrite.size(), Siren_HeadInfo.get(), sizeof(SirenDataInfoOld_t));
			LightSiren_Manager::Instance()->WriteVoiceToFlash(vHeadWrite, 0);
        }
        
        return true;
    }
    return false;
}


bool rsDefaultAutoFocusInfo(AUTO_FOCUS_INFO_OLD_T* pstAutoFocus)
{
	if(pstAutoFocus)
	{
		pstAutoFocus->AFMode 			= 0;
		pstAutoFocus->LensInitSwitch 	= 0;
		pstAutoFocus->PowerMode 		= 0;
		pstAutoFocus->TDNAFSwitch 	= 0;
		
		return true;
	}
	return false;
}

bool rsDefaultFishEyeSet(FishEyeParamOld_t* pstFishparam)
{
	if (pstFishparam)
	{
		rs_memset_s(pstFishparam, sizeof(FishEyeParamOld_t), 0, sizeof(FishEyeParamOld_t));
		pstFishparam->code_mode = 0;
		pstFishparam->StructSize = sizeof(FishEyeParamOld_t);
		pstFishparam->mode[0].mount_mode = 0;
		pstFishparam->mode[1].mount_mode = 0;
		pstFishparam->mode[0].show_mode = 0;
		pstFishparam->mode[1].show_mode = 0;
		//4ptz
		pstFishparam->mode1_pos[1][0].x = 66;//35;//187;
		pstFishparam->mode1_pos[1][1].x = 122;//465;//273;
		pstFishparam->mode1_pos[1][2].x = 30;//900;//360;
		pstFishparam->mode1_pos[1][3].x = -57;//-390;//102;

		pstFishparam->mode1_pos[1][0].y = 85;//147;//131;
		pstFishparam->mode1_pos[1][1].y = -30;//132;//136;
		pstFishparam->mode1_pos[1][2].y = -65;//213;//109;
		pstFishparam->mode1_pos[1][3].y = 112;//132;//136;

		pstFishparam->mode2_pos[1][0].x = -150;//-195;//141;
		pstFishparam->mode2_pos[1][1].x = 170;//180;//216;
		pstFishparam->mode2_pos[1][2].x = -165;//315;//243;
		pstFishparam->mode2_pos[1][3].x = 115;//150;//210;

		pstFishparam->mode2_pos[1][0].y = 153;//54;//162;
		pstFishparam->mode2_pos[1][1].y = 99;//18;//174;
		pstFishparam->mode2_pos[1][2].y = -171;//0;//180;
		pstFishparam->mode2_pos[1][3].y = -108;//126;//138;

		pstFishparam->mode3_pos[1][0].x = 0;//510;//282;
		pstFishparam->mode3_pos[1][1].x = 43;//0;//180;
		pstFishparam->mode3_pos[1][2].x = -181;//-420;//96;
		pstFishparam->mode3_pos[1][3].x = 9;//900;//360;

		pstFishparam->mode3_pos[1][0].y = 0;//135;//135;
		pstFishparam->mode3_pos[1][1].y = -41;//231;//103;
		pstFishparam->mode3_pos[1][2].y = 22;//138;//134;
		pstFishparam->mode3_pos[1][3].y = -107;//258;//94;

		//3ptz
		pstFishparam->mode1_pos[0][0].x = 0;//-900;//0;
		pstFishparam->mode1_pos[0][1].x = 9;//35;//187;
		pstFishparam->mode1_pos[0][2].x = -178;//465;//273;
		pstFishparam->mode1_pos[0][3].x = 85;//900;//360;

		pstFishparam->mode1_pos[0][0].y = 0;//540;//0;
		pstFishparam->mode1_pos[0][1].y = 182;//177;//121;
		pstFishparam->mode1_pos[0][2].y = 21;//132;//136;
		pstFishparam->mode1_pos[0][3].y = -27;//189;//117;

		pstFishparam->mode2_pos[0][0].x = 0;//-900;//0;
		pstFishparam->mode2_pos[0][1].x = -55;//141;
		pstFishparam->mode2_pos[0][2].x = -245;//216;
		pstFishparam->mode2_pos[0][3].x = 160;//243;

		pstFishparam->mode2_pos[0][0].y = 0;//540;//0;
		pstFishparam->mode2_pos[0][1].y = 207;//180;
		pstFishparam->mode2_pos[0][2].y = -90;//180;
		pstFishparam->mode2_pos[0][3].y = -36;//0;//180;

		pstFishparam->mode3_pos[0][0].x = 0;//-900;//0;
		pstFishparam->mode3_pos[0][1].x = -13;//0;//180;
		pstFishparam->mode3_pos[0][2].x = -185;//450;//270;
		pstFishparam->mode3_pos[0][3].x = 102;//900;//360;

		pstFishparam->mode3_pos[0][0].y = 0;//540;//0;
		pstFishparam->mode3_pos[0][1].y = 131;//177;//121;
		pstFishparam->mode3_pos[0][2].y = 9;//141;//133;
		pstFishparam->mode3_pos[0][3].y = -33;//252;//96;
		return true;
	}
	return false;
}

bool rsDefaultNetUrmetHttp(UrmetHttpParamOld_t* pstUrmetHttp)
{
	if (pstUrmetHttp)
	{
		rs_memset_s(pstUrmetHttp,sizeof(UrmetHttpParamOld_t),0,sizeof(UrmetHttpParamOld_t));
		pstUrmetHttp->UrmetNotificationSwitch = SWITCH_OFF;
		pstUrmetHttp->UrmetAlarmBitEnable = 0x1ff;
		rs_strcpy_s(pstUrmetHttp->UrmetName, sizeof(pstUrmetHttp->UrmetName), "push_notification");
		rs_strcpy_s(pstUrmetHttp->UrmetURL,  sizeof(pstUrmetHttp->UrmetURL),"http://www.cloud.urmet.com/tool/webapi/public/pn_raise_event/");
		rs_strcpy_s(pstUrmetHttp->UserName,  sizeof(pstUrmetHttp->UserName), "urmet");
		rs_strcpy_s(pstUrmetHttp->Password,  sizeof(pstUrmetHttp->Password),"urmet");
		for (RS_U8 i = 0; i < 9; i++)
		{
			pstUrmetHttp->UrmetNotificationAlarmInfo[i].AlarmType = i;
			pstUrmetHttp->UrmetNotificationAlarmInfo[i].PostAlarmTime = 30;
			pstUrmetHttp->UrmetNotificationAlarmInfo[i].IntervalTime = 30;
			rs_strcpy_s(pstUrmetHttp->UrmetNotificationAlarmInfo[i].MessageInfo, sizeof(pstUrmetHttp->UrmetNotificationAlarmInfo[i].MessageInfo),"uid=B28XH1PYCW25TN9WGAWJ;event_type=1;event_time=0");
		}
		return true;
	}
	return false;
}

bool rsDefaultPreviewCtrl(PreviewCtrlOld_t* pstPreviewCtrl)
{
	if (pstPreviewCtrl)
	{
		rs_memset_s(pstPreviewCtrl, sizeof(PreviewCtrlOld_t), 0, sizeof(PreviewCtrlOld_t));
		if(pIpcJParmManage().getFuncSwitch()->IntCrossEnable == RS_TRUE)
		{
			pstPreviewCtrl->IntCrossSwitch = 0;
		}
		else
		{
			pstPreviewCtrl->IntCrossSwitch = 1;
		}
		pstPreviewCtrl->AudioAlarmSwitch = SWITCH_OFF;
		pstPreviewCtrl->FloodLightMode = SWITCH_OFF;
		pstPreviewCtrl->FloodLightValue = pIpcJParmManage().getFuncSwitch()->SupportFullColorMode ? 100 : 50;
		pstPreviewCtrl->SupplementLightValue = pIpcJParmManage().getFuncSwitch()->SupportFullColorMode ? 50 : 0;
		pstPreviewCtrl->SupplementLightValue2 = pIpcJParmManage().getFuncSwitch()->SupportFullColorMode ? 50 : 0;
		pstPreviewCtrl->FlashLight = 1;
		pstPreviewCtrl->FlashFrequency = 1;
		pstPreviewCtrl->EnforcerLightSwitch = SWITCH_OFF;
		return true;
	}	
	return false;
}

bool rsDefaultNetVVPush(VVPushSubscripParamOld_t* pstPreviewCtrl)
{
	if (pstPreviewCtrl)
	{
		pstPreviewCtrl->intellect = 0;
		CLR_BIT_UNINT(&pstPreviewCtrl->ioAlarm[0], 0);
		CLR_BIT_UNINT(&pstPreviewCtrl->pirAlarm[0], 0);
		CLR_BIT_UNINT(&pstPreviewCtrl->motionAlarm[0], 0);
		return true;
	}
	return false;
}

bool rsDefaultHgint(HGIntParamOld_t* pstHGIntParam)
{
	if (pstHGIntParam)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			pstHGIntParam[i].HGIntSwitch = 1;
			pstHGIntParam[i].delaycount = 10;
			pstHGIntParam[i].misscount = 5;
			pstHGIntParam[i].rminsize_w = 40;
			pstHGIntParam[i].rminsize_h = 40;
			pstHGIntParam[i].rmaxsize_w = 400;
			pstHGIntParam[i].rmaxsize_h = 400;
			pstHGIntParam[i].pminsize = 30;
			pstHGIntParam[i].pmaxsize = 80;
			pstHGIntParam[i].tframeNum = 3;
			pstHGIntParam[i].cropused = 0;
			pstHGIntParam[i].croproi.Height = 0;
			pstHGIntParam[i].croproi.Width = 0;
			pstHGIntParam[i].croproi.X = 0;
			pstHGIntParam[i].croproi.Y = 0;
		}
		return true;
	}
	return false;
}

bool rsDefaultSysUserEx(UserParamExOld_t* pstUserEx)
{
	 
	if (pstUserEx)
	{
		pstUserEx[0].RtspRight = 1;
		pstUserEx[0].OnvifRight = 0;
		 
		for (RS_U8 i = 1; i < MAX_USER_NUM; i++)
		{
			pstUserEx[i].RtspRight = 0;
			pstUserEx[i].OnvifRight = 1;
		}
		return true;
	}
	return false;
}

bool rsDefaultNetHttps(HttpsParamOld_t* pstHttpsParam_t)
{
	if (pstHttpsParam_t)
	{
		rs_memset_s(pstHttpsParam_t, sizeof(HttpsParamOld_t), 0, sizeof(HttpsParamOld_t));
		pstHttpsParam_t->HttpsSwitch = SWITCH_OFF;
		pstHttpsParam_t->HttpsType = 0;
		pstHttpsParam_t->HttpsPort = 443;
		return true;
	}
	return false;
}
 
bool rsDefaultNetCloudNew(NewCloudStorageOld_t* pstNewCloudStorage ,KeyParamOld_t* pstKeyParam)
{
	if (pstNewCloudStorage)
	{
		pstNewCloudStorage->AlarmEnable = SWITCH_OFF;
		pstNewCloudStorage->CloudEnable = SWITCH_OFF;
		pstNewCloudStorage->CloudType = SWITCH_OFF;
		pstNewCloudStorage->TimeTrigger = 7;
        pstNewCloudStorage->IntervalTime = 0;
		if(strlen(pstKeyParam->DeviceType) != 0)
		{
			rs_memcpy_s(pstNewCloudStorage->DriveName, sizeof(pstNewCloudStorage->DriveName), pstKeyParam->DeviceType,sizeof(pstKeyParam->DeviceType));
		}
		else
		{
			rs_memcpy_s(pstNewCloudStorage->DriveName, sizeof(pstNewCloudStorage->DriveName), "IP CAMERA",sizeof("IP CAMERA"));
		}
        
        rs_memset_s(pstNewCloudStorage->Dropboxtoken, sizeof(pstNewCloudStorage->Dropboxtoken), 0, sizeof(pstNewCloudStorage->Dropboxtoken));

        return true;
	}
	return false;
}

bool rsDefaultPtzScheduleSet(PtzScheduleSetOld_t* pstPtzScheduleSet)
{
	if (pstPtzScheduleSet)
	{
		pstPtzScheduleSet->CruiseSwhich = SWITCH_OFF;
		pstPtzScheduleSet->Recovertime = 5;
		pstPtzScheduleSet->RecoverPtzFlag = 0;
		pstPtzScheduleSet->TourRecoverflag = 0;
		rs_memset_s(pstPtzScheduleSet->EventScHalfHour, sizeof(pstPtzScheduleSet->EventScHalfHour),0, sizeof(pstPtzScheduleSet->EventScHalfHour));
		return true;
	}
	return false;
}

bool rsDefaultPirScheduleSet(PirScheduleParamOld_t* pstPirScheduleSet)
{
	if (pstPirScheduleSet)
	{
		for (RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{
			for (RS_U8 w = 0; w < 7; w++)
			{
				for (RS_U8 h = 0; h < 48; h++)
				{
					pstPirScheduleSet->TimeSchedule[i][w][h] = 1;
				}
			}
		}
		return true;
	}
	return false;
}

bool rsDefaultRecordCapture(CaptureParamOld_t* pstCaptruePara)
{
	if (pstCaptruePara)
	{
		rs_memset_s(pstCaptruePara, sizeof(CaptureParamOld_t) * MAX_CHN_NUM, 0, sizeof(CaptureParamOld_t) * MAX_CHN_NUM);
		return true;
	}
	return false;
}

bool rsDefaultNasDevice(NASDeviceInfoOld_t* pstNASDev)
{
	if (pstNASDev)
	{
		rs_memset_s(pstNASDev, sizeof(NASDeviceInfoOld_t), 0, sizeof(NASDeviceInfoOld_t));
		return true;
	}
	return false;
}

bool rsDefaultNetOnvifSet(OnvifParamSetOld_t* pstOnvifParmSet)
{
	if (pstOnvifParmSet)
	{
		rs_memset_s(pstOnvifParmSet, sizeof(OnvifParamSetOld_t), 0, sizeof(OnvifParamSetOld_t));
		return true;
	}
	return false;
}

bool rsDefaultPresetInfo(PresetInfoParamOld_t* pstPresetInfoParmSet)
{
	if (pstPresetInfoParmSet)
	{
		rs_memset_s(pstPresetInfoParmSet, sizeof(PresetInfoParamOld_t), 0, sizeof(PresetInfoParamOld_t));
		RS_U32 VerPostion = 0, HorPostion = 0;
		for (RS_S32 i = 0; i < 4; i++)
		{
			if (i == 0)
			{
				pstPresetInfoParmSet->m_isSetpre[i] = RS_TRUE;
				rs_strcpy_s(pstPresetInfoParmSet->m_SetpreName[i], sizeof(pstPresetInfoParmSet->m_SetpreName[i]), "Home");
				pstPresetInfoParmSet->m_VerticalSetprePostion[i] = (RS_S32)VerPostion;
				pstPresetInfoParmSet->m_HorizonSetprePostion[i] = (RS_S32)HorPostion;
			}
			else
			{
				pstPresetInfoParmSet->m_isSetpre[i] = RS_FALSE;
				rs_memset_s(pstPresetInfoParmSet->m_SetpreName[i], sizeof(RS_S8)*64, 0, sizeof(RS_S8)*64);
				pstPresetInfoParmSet->m_VerticalSetprePostion[i] = -1;
				pstPresetInfoParmSet->m_HorizonSetprePostion[i] = -1;
			}
		}
		return true;
	}
	return false;
}

bool rsDefaultNetWireless(WirelessOld_t* pstWirelessSet)
{
	if (pstWirelessSet)
	{
		rs_memset_s(pstWirelessSet, sizeof(WirelessOld_t), 0, sizeof(WirelessOld_t));
		return true;
	}
	return false;
}

bool rsDefaultNetWifiNew(NewWifiParamOld_t* pstWifi)
{
	if (pstWifi)
	{
		rs_memset_s(pstWifi, sizeof(NewWifiParamOld_t), 0, sizeof(NewWifiParamOld_t));
		return true;
	}
	return false;
}

bool rsDefaultNetMojing(MojingParamOld_t* pstMojingSet)
{
	if (pstMojingSet)
	{
		pstMojingSet->sslEnable = RS_TRUE;
		rs_strcpy_s(pstMojingSet->firmwareVer,sizeof(pstMojingSet->firmwareVer), "V31CHWA1GP0L02P02");
		rs_strcpy_s(pstMojingSet->firmwareMD5,sizeof(pstMojingSet->firmwareMD5), "64b5da4a4b26c780b6f35f86c885e196");
		rs_strcpy_s(pstMojingSet->softwareVer,sizeof(pstMojingSet->softwareVer), "V31CHWA1GP0L02P02");
		rs_strcpy_s(pstMojingSet->softwareMD5,sizeof(pstMojingSet->softwareMD5), "64b5da4a4b26c780b6f35f86c885e196");
		rs_strcpy_s(pstMojingSet->host,sizeof(pstMojingSet->host), "open.mj.sctel.com.cn");
		pstMojingSet->port = 29995;
		return true;
	}
	return false;
}

bool rsDefaultNetMofang(MofangParamOld_t* pstMoFangSet)
{
	if (pstMoFangSet)
	{
		ReadOnlyparam_t stReadOnlyparam;
		IpcParameter::Instance()->readonly_param()->ReadBackupParam(&stReadOnlyparam);
		rs_strcpy_s(pstMoFangSet->pin,sizeof(pstMoFangSet->pin),"06004000EC2A");
		rs_strcpy_s(pstMoFangSet->key,sizeof(pstMoFangSet->key),"3307FA595FE56DD5");
		//rs_strcpy_s(ptMoFangSet->sn,"123455432112339");
		rs_sprintf_s(pstMoFangSet->sn, sizeof(pstMoFangSet->sn), "21102%02X%02X%02X%02X%02X%02X00", \
						(stReadOnlyparam.MacAddr[0] & 0xFF), (stReadOnlyparam.MacAddr[1] & 0xFF), \
						(stReadOnlyparam.MacAddr[2] & 0xFF), (stReadOnlyparam.MacAddr[3] & 0xFF), \
						(stReadOnlyparam.MacAddr[4] & 0xFF), (stReadOnlyparam.MacAddr[5] & 0xFF));

		rs_strcpy_s(pstMoFangSet->host,sizeof(pstMoFangSet->host),"elinkintf.sccl.cn");
		rs_strcpy_s(pstMoFangSet->version,sizeof(pstMoFangSet->version),"V001");
		pstMoFangSet->port = 6037;
		return true;
	}
	return false;
}

bool rsDefaultCustomRecord(CustomRecordParmOld_t* pstParmSet)
{
	if (pstParmSet)
	{
		rs_memset_s(pstParmSet, sizeof(CustomRecordParmOld_t), 0, sizeof(CustomRecordParmOld_t));
		pstParmSet->LinkAlarmid = 1;
		pstParmSet->CurMaxConfigAudioid = 0;

		pstParmSet->MaxConfigAudioNum = 2;			//config max id
		pstParmSet->MaxSolidAudioNum = 0;			//config max id	
		return true;
	}
	return false;
}

bool rsDefaultHkPtzInfo(PTZ_INFO_OLD_S* pstPtzInfo)
{
	if (pstPtzInfo)
	{
		
		for (int i = 0; i < 256; ++i)
		{
			pstPtzInfo->preset_point[i].time_interval = 0;
			pstPtzInfo->preset_point[i].PresetBusy = 0;
			rs_memset_s(pstPtzInfo->preset_point[i].name, sizeof(pstPtzInfo->preset_point[i].name), 0, sizeof(pstPtzInfo->preset_point[i].name));
			rs_memset_s(pstPtzInfo->preset_point[i].token, sizeof(pstPtzInfo->preset_point[i].token), 0, sizeof(pstPtzInfo->preset_point[i].token));
			rs_snprintf_s(pstPtzInfo->preset_point[i].token, sizeof(pstPtzInfo->preset_point[i].token), sizeof(pstPtzInfo->preset_point[i].token)-1, "%d", i+1);
			pstPtzInfo->preset_point[i].panPos = 0;
			pstPtzInfo->preset_point[i].tiltPos = 0;
			pstPtzInfo->preset_point[i].zoomPos = 0;
			pstPtzInfo->preset_point[i].focusPos = 0;
		}
		pstPtzInfo->setting_num = 0;
		pstPtzInfo->currentCruiseMode = PTZ_NO_CRUISE;
		pstPtzInfo->flagWatchBreak = 0;
		return true;
	}
	return false;
}

#ifdef _SUPPORT_EVENTPUSH_
bool rsDefaultAlarmEvent(	EventMotionParamOld_t* pEventMotionParam)
{
	if (pEventMotionParam)
	{
		rs_memset_s(pEventMotionParam, sizeof(EventMotionParamOld_t),0, sizeof(EventMotionParamOld_t)*MAX_CHN_NUM);

		for(RS_U8 i = 0; i < MAX_CHN_NUM; i++)
		{			
			rs_strcpy_s(pEventMotionParam->url,sizeof(pEventMotionParam->url),"API/AlarmEvent/EventPush");
			rs_strcpy_s(pEventMotionParam->MulticastAddr,sizeof(pEventMotionParam->MulticastAddr),MULTICASTADDR);
			pEventMotionParam[i].port = 123;
			pEventMotionParam[i].EventEnable = RS_FALSE;		
			pEventMotionParam[i].keepAliveInterval = 0;	
			pEventMotionParam[i].Method = 1;//GET	
			pEventMotionParam[i].udp_port = 5000;
			pEventMotionParam[i].pushWay = 0;
			pEventMotionParam[i].udpMethod = 2;
		}
		return true;
	}
	return false;
}
#endif

