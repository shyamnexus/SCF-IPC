#include "rscheckparams.h"
#include "sensormanage.h"
#include "parameter.h"
#include "commonfunc.h"
#ifdef _SUPPORT_CUSTOM_CONFIG_
#include "customConfig.h"
#endif
#include "mediamanage.h"
#include "pub_customer.h"
#include <random>

RS_S8 CheckStParameter(const ParamTypeOld_E type, RS_VOID* pParam, RS_BOOL bModify,RsIpcParamOld_t* pRsIpcParam)
{
	RS_S8 s8RetValue = 0;
	#if 0 //def _SUPPORT_CUSTOM_CONFIG_
    CustomConfig::Instance()->modifyCheckParameter((const RS_U32)type, pParam, bModify,(RS_VOID *)pRsIpcParam);
	#endif
	switch(type)
	{
		case TYPE_KEY_OLD:
			s8RetValue = CheckKeyPara((KeyParamOld_t *)pParam, bModify);
			break;
		case TYPE_SYSTEM_GENERAL_OLD:
			s8RetValue = CheckSystemGeneralPara((SysGeneralParamOld_t *)pParam, bModify);
			break;
		case TYPE_SYSTEM_USER_OLD:
			s8RetValue = CheckSystemUserPara((UserParamOld_t *)pParam, bModify);
			break;
		case TYPE_SYSTEM_NTP_OLD:
			s8RetValue = CheckSystemNtpPara((NtpParamOld_t *)pParam, bModify);
			break;
		case TYPE_SYSTEM_DST_OLD:
			s8RetValue = CheckSystemDstPara((DstParamOld_t *)pParam, bModify);
			break;
		case TYPE_SYSTEM_CAMERA_OLD:
			s8RetValue = CheckSystemCameraPara((CameraParamOld_t *)pParam, bModify);
			break;
		case TYPE_SYSTEM_CAMERA_NIGHT_OLD:
			s8RetValue = CheckSystemCameraPara((CameraParamOld_t *)pParam, bModify);
			break;
		case TYPE_SCHEDULE_OLD:
			s8RetValue = CheckSchedulePara((ScheduleParamOld_t *)pParam, bModify);
			break;
		case TYPE_STREAM_ALARM_OLD:
			s8RetValue = CheckAlarmstreamPara((MainStreamParamOld_t *)pParam, bModify);
			break;
		case TYPE_STREAM_MAIN_OLD:
			s8RetValue = CheckMainstreamPara((MainStreamParamOld_t *)pParam, bModify);
			break;
		case TYPE_STREAM_SUB_OLD:
			s8RetValue = CheckSubstreamPara((SubStreamParamOld_t *)pParam, bModify);
			break;
		case TYPE_STREAM_MOBILE_OLD:
		case TYPE_STREAM_FOURTH_OLD:
			s8RetValue = CheckMobilestreamPara((MobileStreamParamOld_t *)pParam, bModify);
			break;
		case TYPE_STREAM_AREA_OLD:
			s8RetValue = CheckCutAreastreamPara((CutAreaStreamOld_t *)pParam, bModify);
			break;
		case TYPE_RECORD_GENERAL_OLD:
			s8RetValue = CheckRecGeneralPara((RecGeneralParamOld_t *)pParam, bModify);
			break;
		case TYPE_RECORD_COLOR_OLD:
			s8RetValue = CheckRecColorPara((ColorParamOld_t *)pParam, bModify);
			break;
		case TYPE_BLACKWHITE_COLOR_OLD:
			s8RetValue = CheckRecBlackWhiteColorPara((BlackWhiteColorParamOld_t *)pParam, bModify);
			break;
		case TYPE_RECORD_SMARTRECORD_OLD:
			s8RetValue = CheckRecSmartPara((SmartRecordParamOld_t *)pParam, bModify);
			break;
		case TYPE_RECORD_TIMINGSNAP_OLD:
			s8RetValue = CheckRecTimingSnapPara((TimingSnapParamOld_t *)pParam, bModify);
			break;
		case TYPE_RECORD_VOLUME_OLD:
			s8RetValue = CheckRecVolumePara((VolumeParamOld_t *)pParam, bModify);
			break;
		case TYPE_LIVE_GENERAL_OLD:
			s8RetValue = CheckLiveGeneralPara((LiveGeneralParamOld_t *)pParam, bModify);
			break;
		case TYPE_LIVE_OSD_OLD:
			{
			#ifdef _SUPPORT_THERMAL_
				OSDParamOld_t (*pOsd)[MAX_OSD_NUM] = static_cast<OSDParamOld_t (*)[MAX_OSD_NUM]>(pParam);
			#else
				OSDParamOld_t (*pOsd)[8] = static_cast<OSDParamOld_t (*)[8]>(pParam);
			#endif
				for(RS_U8 chn = 0; chn < MAX_CHN_NUM; chn++)
				{
					s8RetValue = CheckLiveOSDPara(pOsd[chn], bModify);
				}
				s8RetValue = (s8RetValue < 0) ? -1 : 0;
			}
			break;
		case TYPE_LIVE_COVER_OLD:
			{
				CoverParamOld_t (*pCover)[4] = static_cast<CoverParamOld_t (*)[4]>(pParam);
				for(RS_U8 chn = 0; chn < MAX_CHN_NUM; chn++)
				{
					s8RetValue += CheckLiveCoverPara(pCover[chn], bModify);
				}
				s8RetValue = (s8RetValue < 0) ? -1 : 0;
			}
			break;
		case TYPE_LIVE_INT_MANAGE_OLD: // 2016.03.09
			//s8RetValue = CheckLiveIntManagePara((IntManageParamOld_t *)pParam, bModify);
			break;

		case TYPE_NETWORK_GRNERAL_OLD:
			s8RetValue = CheckNetGeneralPara((NetGeneralParamOld_t *)pParam, bModify);
			break;
		case TYPE_NETWORK_3G_OLD:
			s8RetValue = CheckNet3GPara((Net3GParamOld_t *)pParam, bModify);
			break;
		case TYPE_NETWORK_WIFI_OLD:
			s8RetValue = CheckNetWifiPara((WifiParamOld_t *)pParam, bModify);
			break;
		case TYPE_NETWORK_PLATFORM_OLD:
			s8RetValue = CheckNetPlatformPara((PlatformParamOld_t *)pParam, bModify);
			break;
		case TYPE_NETWORK_MOBILE_OLD:
			s8RetValue = CheckNetMobilePara((MobileParamOld_t *)pParam, bModify);
			break;
		case TYPE_NETWORK_EMAIL_OLD:
			s8RetValue = CheckNetEmailPara((EmailParamOld_t *)pParam, bModify);
			break;
		case TYPE_NETWORK_EMAIL_NEW_OLD:
			s8RetValue = CheckNetNewEmailPara((NewEmailParamOld_t *)pParam, bModify);
			break;
		case TYPE_NETWORK_DDNS_OLD:
			s8RetValue = CheckNetDdnsPara((DdnsParamOld_t *)pParam, bModify);
			break;
		case TYPE_NETWORK_RTSP_OLD:
			s8RetValue = CheckNetRtspPara((RtspParamOld_t *)pParam, bModify);
			break;
		case TYPE_NETWORK_FTP_OLD:
			s8RetValue = CheckNetFtpPara((FtpParamOld_t *)pParam, bModify);
			break;
		case TYPE_NETWORK_FTP_NEW_OLD:
			s8RetValue = CheckNetNewFtpPara((NewFtpParamOld_t *)pParam, bModify);
			break;
		case TYPE_NETWORK_CLOUD_OLD:
			s8RetValue = CheckNetCloudPara((CloudStorageParamOld_t *)pParam, bModify);
			break;
		case TYPE_NETWORK_P2P_OLD:
			s8RetValue = CheckNetP2PPara((P2PParamOld_t *)pParam, bModify);
			break;
		case TYPE_NETWORK_IPFILTER_OLD:
			s8RetValue = CheckNetIPfilterPara((IPFilterParamOld_t *)pParam, bModify);
			break;
		case TYPE_NETWORK_GB28181_OLD:
			s8RetValue = CheckNetGB28181Para((GB28181ParamOld_t *)pParam, bModify);
			break;
		case TYPE_NETWORK_FTPUPGRADE_OLD:
			s8RetValue = CheckNetFtpUpgradePara((FtpUpgradeParamOld_t *)pParam, bModify);
			break;
		case TYPE_NETWORK_PUSH_OLD:
			s8RetValue = CheckNetPushPara((PushInfoParamOld_t *)pParam, bModify);
			break;
		case TYPE_NETWORK_IPV6_OLD:
			s8RetValue = CheckNetIpv6Para((Ipv6settingOld_t *)pParam, bModify);
			break;
		case TYPE_NETWORK_EPLAT_OLD:
			s8RetValue = CheckEplateformPara((Eplateform_info_Old_t *)pParam, bModify);
			break;
		case TYPE_NETWORK_ONVIF_OLD:
			s8RetValue = CheckNetOnvifPara((OnvifParamOld_t *)pParam, bModify);
			break;
		case TYPE_NETWORK_IPEYE_OLD:
			break;
		case TYPE_NETWORK_VVPUSH_OLD:
			break;
		case TYPE_ALARM_IO_OLD:
			s8RetValue = CheckAlarmIOPara((IOParamOld_t *)pParam, bModify);
			break;
		case TYPE_ALARM_MOTION_OLD:
			s8RetValue = CheckAlarmMotionPara((MotionParamOld_t *)pParam, bModify);
			break;
		#if defined(_SUPPORT_INT_V3_)
		case TYPE_ALARM_PEA_LINE_OLD: //2015.11.19
			s8RetValue = CheckAlarmPEALINEPara((PerimeterLineParamOld_t *)pParam, bModify);
			break;
		case TYPE_ALARM_PEA_PERIMETER_OLD: //2015.11.19
			s8RetValue = CheckAlarmPEAPERIMETERPara((PerimeterParamOld_t *)pParam, bModify);
			break;
		case TYPE_ALARM_OSC_OLD:
			s8RetValue = CheckAlarmOSCPara((OscParamOld_t *)pParam, bModify);
			break;
		case TYPE_ALARM_PD_OLD:// 2016.03.09
			s8RetValue = CheckAlarmPDPara((PDFDCCParamOld_t *)pParam, bModify);
			break;
		case TYPE_ALARM_FD_OLD:// 2016.03.09
			s8RetValue = CheckAlarmFDPara((PDFDCCParamOld_t *)pParam, bModify);
			break;
		case TYPE_ALARM_CC_OLD:// 2016.03.09
			s8RetValue = CheckAlarmCCPara((PDFDCCParamOld_t *)pParam, bModify);
			break;
		case TYPE_ALARM_HEATMAP_OLD:// 2016.03.09
			s8RetValue = CheckAlarmHEATMAPPara((HeatMapParamOld_t *)pParam, bModify);
			break;
		#endif
		case TYPE_COUNT_CC_OLD:// 2016.03.09
			break;
		case TYPE_ALARM_OD_OLD:
			s8RetValue = CheckAlarmODPara((ODParamOld_t *)pParam, bModify);
			break;
		case TYPE_ALARM_PIR_MOTION_OLD:
			s8RetValue = CheckAlarmPirMotionPara((MotionPirParamOld_t *)pParam, bModify);
			break;
		case TYPE_SOUND_DETECTION_OLD:
			s8RetValue = CheckSoundDetectionPara((SoundDetectionParamOld_t *)pParam, bModify);
			break;
		case TYPE_NETWORK_SNMP_OLD:
			s8RetValue = CheckSnmpPara((SnmpParamOld_t *)pParam, bModify);
			break;
		case TYPE_ALARM_NET_OLD:
			s8RetValue = CheckAlarmNetPara((NetAbnormalParamOld_t *)pParam, bModify);
			break;
		case TYPE_STORAGE_DEVICE_OLD:
			s8RetValue = CheckDevPara((DeviceParamSetOld_t *)pParam, bModify);
			break;
		case TYPE_PTZ_SETING_OLD:
			s8RetValue = CheckPtzDevPara((Ptz_Set_Old_t *)pParam, bModify);
			break;
		case TYPE_AUTOFOCUS_INFO_OLD:
			s8RetValue = CheckAutoFocusPara((AUTO_FOCUS_INFO_OLD_T *)pParam,  bModify);
			break;

		case TYPE_FLOODLIGHT_PARAM_OLD:
			s8RetValue = CheckFloodLightParam((FloodLightParamOld_t *)pParam, bModify);
			break;

		case TYPE_SMART_SCHEDULE_OLD:
			break;
#if 0
		case TYPE_DOME_PTZ_INFO:
			s8RetValue = CheckPtzInfoPara((DOME_PTZ_INFO_S *)pParam, bModify);
			break;
#endif
		case TYPE_FISHEYE_SET_OLD:
			s8RetValue = CheckFishEyepara((FishEyeParamOld_t *)pParam, bModify);
			break;
		case TYPE_NETWORK_URMETHTTP_OLD:
			s8RetValue = CheckUrmetNotificationPara((UrmetHttpParamOld_t *)pParam,  bModify);
			break;
		case TYPE_PREVIEW_CTRL_OLD:
			s8RetValue = CheckPreviewpara((PreviewCtrlOld_t *)pParam, bModify);
			break;
		case TYPE_HGINT_PARAM_OLD:
			break;
		case TYPE_SYSTEM_USER_EX_OLD:
			s8RetValue = CheckSystemUserExPara((UserParamExOld_t *)pParam,bModify);
			break;
		case TYPE_NETWORK_HTTPS_OLD:
			s8RetValue = CheckHttpsPara((HttpsParamOld_t *)pParam, bModify);
			break;
		case TYPE_PTZ_SCHEDULE_SET_OLD:
			s8RetValue = CheckPtzSchedulePara((PtzScheduleSetOld_t*)pParam, bModify);
			break;
		case TYPE_NETWORK_IPFILTER_NEW_OLD:
			break;
		case TYPE_NETWORK_MULTICAST_OLD:
			break;
		case TYPE_NETWORK_MOJING_OLD:
			break;
		case TYPE_NETWORK_MOFANG_OLD:
			break;
		case TYPE_HK_PTZ_INFO_OLD:
			break;
		default:
			DEBUG("no such type: %d, please check ...", type);
			break;
	}

	if(s8RetValue != 0)
	{
		DEBUG("check %d param failed ...", type);
	}
	return s8RetValue;
}

RS_S8 CheckSystemUserExPara(UserParamExOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return 1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		for( RS_S32 i = 0;i < MAX_USER_NUM;i++)
		{
			if(pDataPtr[i].RtspRight > 1)
			{
				pDataPtr[i].RtspRight = 0;
				s8RetValue += -1;
			}
			if(i==0 && pDataPtr[i].OnvifRight > 2)
			{
				pDataPtr[i].OnvifRight = 0;
				s8RetValue += -1;
			}
			else if(pDataPtr[i].OnvifRight > 2)
			{
				pDataPtr[i].OnvifRight = 1;
				s8RetValue += -1;
			}
		}
	}
	else
	{
		for( RS_S32 i = 0;i < MAX_USER_NUM;i++)
		{
			if(pDataPtr[i].RtspRight > 1)
			{
				s8RetValue += -1;
			}
			if(i==0 && pDataPtr[i].OnvifRight > 2)
			{
				s8RetValue += -1;
			}
			else if(pDataPtr[i].OnvifRight > 2)
			{
				s8RetValue += -1;
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckKeyPara(KeyParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(pDataPtr->MainBoardType >= BOARD_MAX)
		{
			pDataPtr->MainBoardType = RS_CM_119A;
			s8RetValue += -1;
		}
		if(pDataPtr->ChipType >= CHIP_MAX)
		{
			pDataPtr->ChipType = CHIP_HI3516D;
			s8RetValue += -1;
		}
		if(pDataPtr->ClientPort >= 0xffff || pDataPtr->ClientPort <= 0)
		{
			pDataPtr->ClientPort = 9988;
			s8RetValue += -1;
		}
		if(pDataPtr->WebPort >= 0xffff || pDataPtr->WebPort <= 0)
		{
			pDataPtr->WebPort = 80;
			s8RetValue += -1;
		}
		if(pDataPtr->LanguageMask == 0)
		{
		#ifdef _UI_5_0_
			pDataPtr->LanguageMask		= 0x02019890;
		#else
			pDataPtr->LanguageMask		= 0x0201d8d0;
		#endif
			s8RetValue += -1;
		}
		if(pDataPtr->CurLanguage > LANGUAGE_MAX || (pDataPtr->CurLanguage == 0 &&(!(pDataPtr->LanguageMask & (1 << LANGUAGE_CHINESE)))))
		{
			pDataPtr->CurLanguage = LANGUAGE_ENGLISH;
			s8RetValue += -1;
		}
		if(pDataPtr->IECustom  >= CUSTOMER_MAX)
		{
			pDataPtr->IECustom = CUSTOMER_NORMAL;
			s8RetValue += -1;
		}
		if(pDataPtr->SupportSdCard > 1)
		{
			pDataPtr->SupportSdCard = 0;
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->LogoVer) >= sizeof(pDataPtr->LogoVer))
		{
			rs_memset_s(pDataPtr->LogoVer, sizeof(pDataPtr->LogoVer), 0, sizeof(pDataPtr->LogoVer));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->BootVer) >= sizeof(pDataPtr->BootVer))
		{
			rs_memset_s(pDataPtr->BootVer, sizeof(pDataPtr->BootVer), 0, sizeof(pDataPtr->BootVer));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->KernelVer) >= sizeof(pDataPtr->KernelVer))
		{
			rs_memset_s(pDataPtr->KernelVer, sizeof(pDataPtr->KernelVer), 0, sizeof(pDataPtr->KernelVer));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->RootfsVer) >= sizeof(pDataPtr->RootfsVer))
		{
			rs_memset_s(pDataPtr->RootfsVer, sizeof(pDataPtr->RootfsVer), 0, sizeof(pDataPtr->RootfsVer));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->AppVer) >= sizeof(pDataPtr->AppVer))
		{
			rs_memset_s(pDataPtr->AppVer,  sizeof(pDataPtr->AppVer), 0,  sizeof(pDataPtr->AppVer));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->IEVer) >= sizeof(pDataPtr->IEVer))
		{
			rs_memset_s(pDataPtr->IEVer, sizeof(pDataPtr->IEVer), 0, sizeof(pDataPtr->IEVer));
			s8RetValue += -1;
		}
		unsigned int mac = 0;
		for (int i = 0; i < 6; i ++)
		{
			mac += pDataPtr->MacAddr[i];
		}
		if ((mac == 0) || (mac == (0xff * 6)))
		{
			DEBUG("##########################,MAC is :%x,%x,%x,%x,%x,%x\n",pDataPtr->MacAddr[0],pDataPtr->MacAddr[1],pDataPtr->MacAddr[2],
				pDataPtr->MacAddr[3],pDataPtr->MacAddr[4],pDataPtr->MacAddr[5]);
			if (bModify)
				{
				struct timespec t;
                clock_gettime(CLOCK_MONOTONIC, &t);
                
                unsigned char *ptime = (unsigned char *)&t.tv_nsec;

                pDataPtr->MacAddr[0] = 0x00;
                pDataPtr->MacAddr[1] = 0x23;
                pDataPtr->MacAddr[2] = 0x63;
                pDataPtr->MacAddr[3] = ptime[0]%178;
                pDataPtr->MacAddr[4] = ptime[1]%226;
                pDataPtr->MacAddr[5] = ptime[2]%234;
			}
			s8RetValue += -1;
		}

		if(pDataPtr->TvSystem > 1)
		{
			pDataPtr->TvSystem = 0;
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->ServiceID) >= sizeof(pDataPtr->ServiceID))
		{
			rs_memset_s(pDataPtr->ServiceID, sizeof(pDataPtr->ServiceID), 0, sizeof(pDataPtr->ServiceID));
			s8RetValue += -1;
		}

		for(int i = 0; i < sizeof(pDataPtr->ServiceIDEx); i++)
		{
			if(isascii(pDataPtr->ServiceIDEx[i]) ||  pDataPtr->ServiceIDEx[i] == 0xff)
			{
			}
			else
			{
				rs_memset_s(pDataPtr->ServiceIDEx, sizeof(pDataPtr->ServiceIDEx), 0, sizeof(pDataPtr->ServiceIDEx));
				s8RetValue += -1;
			}
		}
		
		if(strlen(pDataPtr->DeviceType) >= sizeof(pDataPtr->DeviceType))
		{
			rs_memset_s(pDataPtr->DeviceType, sizeof(pDataPtr->DeviceType), 0, sizeof(pDataPtr->DeviceType));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->DeviceName) >= sizeof(pDataPtr->DeviceName))
		{
			rs_memset_s(pDataPtr->DeviceName, sizeof(pDataPtr->DeviceName), 0, sizeof(pDataPtr->DeviceName));
			s8RetValue += -1;
		}
	}
	else
	{
		if(pDataPtr->MainBoardType >= BOARD_MAX)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->ChipType >= CHIP_MAX)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->LanguageMask == 0)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->ClientPort >= 0xffff || pDataPtr->ClientPort <= 0)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->WebPort >= 0xffff || pDataPtr->WebPort <= 0)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->CurLanguage > LANGUAGE_MAX || (pDataPtr->CurLanguage == 0 &&(!(pDataPtr->LanguageMask & LANGUAGE_CHINESE))))
		{
			s8RetValue += -1;
		}
		if(pDataPtr->IECustom  >= CUSTOMER_MAX)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->SupportSdCard > 1)
		{
			pDataPtr->SupportSdCard = 0;
		}
		if(strlen(pDataPtr->LogoVer) >= sizeof(pDataPtr->LogoVer))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->BootVer) >= sizeof(pDataPtr->BootVer))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->KernelVer) >= sizeof(pDataPtr->KernelVer))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->RootfsVer) >= sizeof(pDataPtr->RootfsVer))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->AppVer) >= sizeof(pDataPtr->AppVer))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->IEVer) >= sizeof(pDataPtr->IEVer))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->MacAddr) > sizeof(pDataPtr->MacAddr))
		{
			s8RetValue += -1;
		}
		if(pDataPtr->TvSystem > 1)
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->ServiceID) >= sizeof(pDataPtr->ServiceID))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->ServiceIDEx) >= sizeof(pDataPtr->ServiceIDEx))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->DeviceType) >= sizeof(pDataPtr->DeviceType) || pDataPtr->DeviceType[0] == 0xFF)
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->DeviceName) >= sizeof(pDataPtr->DeviceName) || pDataPtr->DeviceName[0] == 0xFF)
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->ProductType) >= sizeof(pDataPtr->ProductType) || pDataPtr->ProductType[0] == 0xFF)
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->MainBoard) >= sizeof(pDataPtr->MainBoard) || pDataPtr->MainBoard[0] == 0xFF)
		{
			s8RetValue += -1;
		}

	}
	return (s8RetValue < 0) ? -1 : 0;
}


RS_S8 CheckSystemGeneralPara(SysGeneralParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;

	if(bModify)
	{
		if(pDataPtr->LangUseFlag == 0)
		{
			pDataPtr->LangUseFlag = (0x01 << 4); 
			s8RetValue += -1;
		}
		if(pDataPtr->CurrentLang >= LANGUAGE_MAX)
		{
			pDataPtr->CurrentLang =  LANGUAGE_ENGLISH;
			s8RetValue += -1;
		}
		if(pDataPtr->VideoFormat != TS_NTSC)
		{
			pDataPtr->VideoFormat = TS_NTSC;
			s8RetValue += -1;
		}
		if(pDataPtr->DateMode > DATE_FMT_BIAS_DMY)
		{
			pDataPtr->DateMode = DATE_FMT_LINE_YMD;
			s8RetValue += -1;
		}
		if(pDataPtr->TimeMode > TIME_MODE_12_HHMMSS)
		{
			pDataPtr->TimeMode = TIME_MODE_24_HHMMSS;
			s8RetValue += -1;
		}
		if(pDataPtr->AutoMaintainSwitch >= SWITCH_INVALID)
		{
			pDataPtr->AutoMaintainSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(pDataPtr->MaintainPeriod1 > 30)
		{
			pDataPtr->MaintainPeriod1 = 7;
			s8RetValue += -1;
		}
		if(pDataPtr->MaintainPeriod2 > 11)
		{
			pDataPtr->MaintainPeriod2 = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->Time[0] > 23)
		{
			pDataPtr->Time[0] = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->Time[1] > 59)
		{
			pDataPtr->Time[1] = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->P2PSwitch > 2)
		{
			pDataPtr->P2PSwitch = 1;
			s8RetValue += -1;
		}
		if(pDataPtr->WatermarkSwitch > 1)
		{
			pDataPtr->WatermarkSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}		
	}
	else
	{
		if(pDataPtr->LangUseFlag == 0)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->CurrentLang >= LANGUAGE_MAX)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->VideoFormat != TS_NTSC)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->DateMode > DATE_FMT_BIAS_DMY)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->TimeMode > TIME_MODE_12_HHMMSS)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->AutoMaintainSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->MaintainPeriod1 > 30)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->MaintainPeriod2 > 11)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->Time[0] > 23)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->Time[1] > 59)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->P2PSwitch > 2)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->WatermarkSwitch > 1)
		{
			s8RetValue += -1;
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}


RS_S8 CheckSystemUserPara(UserParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return 1;
	}

	RS_S8 s8RetValue = 0;
	RS_S32 i = 0;
	if(bModify)
	{
		if(strlen(pDataPtr[0].UserName) >= sizeof(pDataPtr[0].UserName))
		{
			rs_strcpy_s(pDataPtr[0].UserName, sizeof(pDataPtr[0].UserName), USER_CONFIG);
			s8RetValue += -1;
		}
		if(strlen(pDataPtr[0].Password) >= sizeof(pDataPtr[0].Password))
		{
			rs_strcpy_s(pDataPtr[0].Password, sizeof(pDataPtr[0].Password), USER_CONFIG);
			s8RetValue += -1;
		}
		if(strlen(pDataPtr[0].PwdConfirm) >= sizeof(pDataPtr[0].PwdConfirm))
		{
			rs_strcpy_s(pDataPtr[0].PwdConfirm, sizeof(pDataPtr[0].PwdConfirm), USER_CONFIG);
			s8RetValue += -1;
		}
		if(pDataPtr[0].UserSetRight == 0)
		{
			pDataPtr[0].UserSetRight = 0xffff;
			s8RetValue += -1;
		}
		if(pDataPtr[0].UserPlayBack > 1)
		{
			pDataPtr[0].UserPlayBack = 1;
			s8RetValue += -1;
		}
		if(pDataPtr[0].UserBackup > 1)
		{
			pDataPtr[0].UserBackup = 1;
			s8RetValue += -1;
		}
		if(pDataPtr[0].UserPreview > 1)
		{
			pDataPtr[0].UserPreview = 1;
			s8RetValue += -1;
		}
		if(pDataPtr[0].UserSwitch >= SWITCH_INVALID)
		{
			pDataPtr[0].UserSwitch = SWITCH_ON;
			s8RetValue += -1;
		}
		if(pDataPtr[0].PwdSwitch >= SWITCH_INVALID)
		{
			pDataPtr[i].PwdSwitch =  SWITCH_OFF;
			s8RetValue += -1;
		}
		if(pDataPtr[0].IsLive > 1)
		{
			pDataPtr[0].IsLive = 0;
			s8RetValue += -1;
		}
		if(pDataPtr[0].FirstLoginFlag >= SWITCH_INVALID)
		{
			pDataPtr[0].FirstLoginFlag = SWITCH_OFF;
		}

		for(i = 1;i < MAX_USER_NUM;i++)
		{
			if(strlen(pDataPtr[i].UserName) >= sizeof(pDataPtr[i].UserName))
			{
				rs_sprintf_s(pDataPtr[i].UserName, sizeof(pDataPtr[i].UserName), "user%d", i);
				s8RetValue += -1;
			}
			if(strlen(pDataPtr[i].Password) >= sizeof(pDataPtr[i].Password))
			{
				rs_memset_s(pDataPtr[i].Password, sizeof(pDataPtr[i].Password), 0, sizeof(pDataPtr[i].Password));
				s8RetValue += -1;
			}
			if(strlen(pDataPtr[i].PwdConfirm) >= sizeof(pDataPtr[i].PwdConfirm))
			{
				rs_memset_s(pDataPtr[i].PwdConfirm, sizeof(pDataPtr[i].PwdConfirm), 0, sizeof(pDataPtr[i].PwdConfirm));
				s8RetValue += -1;
			}
			if(pDataPtr[i].UserSetRight >= RIGHT_MAX)
			{
				pDataPtr[i].UserSetRight = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].UserPlayBack > 1)
			{
				pDataPtr[i].UserPlayBack = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].UserBackup > 1)
			{
				pDataPtr[i].UserBackup = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].UserPreview > 1)
			{
				pDataPtr[i].UserPreview = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].UserSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].UserSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].PwdSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].PwdSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].IsLive > 1)
			{
				pDataPtr[i].IsLive = 0;
				s8RetValue += -1;
			}
		}
	}
	else
	{
		if(strlen(pDataPtr[0].UserName) >= sizeof(pDataPtr[0].UserName))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr[0].Password) >= sizeof(pDataPtr[0].Password))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr[0].PwdConfirm) >= sizeof(pDataPtr[0].PwdConfirm))
		{
			s8RetValue += -1;
		}
		if(pDataPtr[0].UserSetRight == 0)
		{
			s8RetValue += -1;
		}
		if(pDataPtr[0].UserPlayBack > 1)
		{
			s8RetValue += -1;
		}
		if(pDataPtr[0].UserBackup > 1)
		{
			s8RetValue += -1;
		}
		if(pDataPtr[0].UserPreview > 1)
		{
			s8RetValue += -1;
		}
		if(pDataPtr[0].UserSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(pDataPtr[0].PwdSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(pDataPtr[0].IsLive > 1)
		{
			s8RetValue += -1;
		}

		for(i = 1;i < MAX_USER_NUM;i++)
		{
			if(strlen(pDataPtr[i].UserName) >= sizeof(pDataPtr[i].UserName))
			{
				s8RetValue += -1;
				break;
			}
			if(strlen(pDataPtr[i].Password) >= sizeof(pDataPtr[i].Password))
			{
				s8RetValue += -1;
				break;
			}
			if(strlen(pDataPtr[i].PwdConfirm) >= sizeof(pDataPtr[i].PwdConfirm))
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].UserSetRight >= RIGHT_MAX)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].UserPlayBack > 1)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].UserBackup > 1)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].UserPreview > 1)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].UserSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].PwdSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].IsLive > 1)
			{
				s8RetValue += -1;
				break;
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}


RS_S8 CheckSystemNtpPara(NtpParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(pDataPtr->NtpSwitch >= SWITCH_INVALID)
		{
			pDataPtr->NtpSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(pDataPtr->NtpServer > 255)
		{
			pDataPtr->NtpServer = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->NtpPort != 13)
		{
			pDataPtr->NtpPort = 13;
			s8RetValue += -1;
		}
		if(pDataPtr->TimeZone > 33)
		{
			pDataPtr->TimeZone = 27;/*GMT+8:00*/
			s8RetValue += -1;
		}
	}
	else
	{
		if(pDataPtr->NtpSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->NtpServer > 255)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->NtpPort != 13)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->TimeZone > 33)
		{
			s8RetValue += -1;
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}


RS_S8 CheckSystemDstPara(DstParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(pDataPtr->StartSecond > pDataPtr->EndSecond)
		{
			pDataPtr->StartSecond = pDataPtr->EndSecond;
			s8RetValue += -1;
		}
		if(pDataPtr->StartHour[0] > 23)
		{
			pDataPtr->StartHour[0] = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->StartHour[1] > 59)
		{
			pDataPtr->StartHour[1] = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->StartHour[2] > 59)
		{
			pDataPtr->StartHour[2] = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->EndHour[0] > 23)
		{
			pDataPtr->EndHour[0] = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->EndHour[1] > 59)
		{
			pDataPtr->EndHour[1] = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->EndHour[2] > 59)
		{
			pDataPtr->EndHour[2] = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->StartDate[0] > 100)
		{
			pDataPtr->StartDate[0] = 10;
			s8RetValue += -1;
		}
		if(pDataPtr->StartDate[1] > 12 || pDataPtr->StartDate[1] == 0)
		{
			pDataPtr->StartDate[1] = 1;
			s8RetValue += -1;
		}
		if(pDataPtr->StartDate[2] > 31 || pDataPtr->StartDate[2] == 0)
		{
			pDataPtr->StartDate[2] = 1;
			s8RetValue += -1;
		}
		if(pDataPtr->EndDate[0] > 100)
		{
			pDataPtr->EndDate[0] = 10;
			s8RetValue += -1;
		}
		if(pDataPtr->EndDate[1] > 12 || pDataPtr->EndDate[1] == 0)
		{
			pDataPtr->EndDate[1] = 1;
			s8RetValue += -1;
		}
		if(pDataPtr->EndDate[2] > 31 || pDataPtr->EndDate[2] == 0)
		{
			pDataPtr->EndDate[2] = 1;
			s8RetValue += -1;
		}
		if(pDataPtr->StartMonth > 11)
		{
			pDataPtr->StartMonth = 0;
			s8RetValue += -1;
		}if(pDataPtr->EndMonth > 11)
		{
			pDataPtr->EndMonth = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->StartWeek > 4)
		{
			pDataPtr->StartWeek = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->EndWeek > 4)
		{
			pDataPtr->EndWeek = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->StartWeekDay > 6)
		{
			pDataPtr->StartWeekDay = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->EndWeekDay > 6)
		{
			pDataPtr->EndWeekDay = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->DstSwitch >= SWITCH_INVALID && pDataPtr->DstSwitch != 3)
		{
			pDataPtr->DstSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(pDataPtr->DstMode > 1)
		{
			pDataPtr->DstMode = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->OffSet > 2)
		{
			pDataPtr->OffSet = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->HaveDstTime > 1)
		{
			DEBUG("HaveDstTime check failed!");
			pDataPtr->HaveDstTime = RS_FALSE;
			s8RetValue += -1;
		}

	}
	else
	{
		if(pDataPtr->StartSecond > pDataPtr->EndSecond)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->StartHour[0] > 23)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->StartHour[1] > 59)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->StartHour[2] > 59)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->EndHour[0] > 23)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->EndHour[1] > 59)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->EndHour[2] > 59)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->StartDate[0] > 100)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->StartDate[1] > 12 || pDataPtr->StartDate[1] == 0)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->StartDate[2] > 31 || pDataPtr->StartDate[2] == 0)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->EndDate[0] > 100)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->EndDate[1] > 12 || pDataPtr->EndDate[1] == 0)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->EndDate[2] > 31 || pDataPtr->EndDate[2] == 0)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->StartMonth > 11)
		{
			s8RetValue += -1;
		}if(pDataPtr->EndMonth > 11)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->StartWeek > 4)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->EndWeek > 4)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->StartWeekDay > 6)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->EndWeekDay > 6)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->DstSwitch >= SWITCH_INVALID && pDataPtr->DstSwitch != 3)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->DstMode > 1)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->OffSet > 2)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->HaveDstTime > 1)
		{
			s8RetValue += -1;
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}


RS_S8 CheckSystemCameraPara(CameraParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].IRCutMode > 5)
			{
				pDataPtr[i].IRCutMode = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].IRCutDelay > 36)
			{
				pDataPtr[i].IRCutDelay = 2;
				s8RetValue += -1;
			}
			if(pDataPtr[i].IRCutSensitive > 2)
			{
				pDataPtr[i].IRCutSensitive = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].IRFuncType > 1)
			{
				pDataPtr[i].IRFuncType = 1;
				s8RetValue += -1;
			}
			if(pDataPtr[i].Mirror > 1)
			{
				pDataPtr[i].Mirror = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].Flip > 1)
			{
				pDataPtr[i].Flip = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].Rotate > 3)
			{
				pDataPtr[i].Rotate = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].BackLightSwitch > 1)
			{
				pDataPtr[i].BackLightSwitch = 0;
				s8RetValue += -1;
			}
			
			if(pDataPtr[i].BackLightMode > 6)
			{
				pDataPtr[i].BackLightMode = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].BackLightZone > 4)
			{
				pDataPtr[i].BackLightZone = 4;
				s8RetValue += -1;
			}
			
			if(pDataPtr[i].BackLightLevel > 15)
			{
				pDataPtr[i].BackLightLevel = 1;
				s8RetValue += -1;
			}
			if(pDataPtr[i].BackLightLevelBp > 15)
			{
				pDataPtr[i].BackLightLevelBp = 1;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AntiShakeLevel>7)
				{
				pDataPtr[i].AntiShakeLevel =4;
				s8RetValue +=-1;
			}
			if(pDataPtr[i].R3dnrMode > 2)
			{
				pDataPtr[i].R3dnrMode = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].DISEnable > 1)
			{
				pDataPtr[i].DISEnable = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].DefogMode > 2)
			{
				pDataPtr[i].DefogMode = 0;//1
				s8RetValue += -1;
			}

			if(pDataPtr[i].DwdrMode > 1)
			{
				pDataPtr[i].DwdrMode = 0;
				s8RetValue += -1;
			}
			
			if(pDataPtr[i].HLCSwitch > 1)
			{
				pDataPtr[i].HLCSwitch = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].HLCStrength> 255)
			{
				pDataPtr[i].HLCStrength = 128;
				s8RetValue += -1;
			}
			if(pIpcJParmManage().getFuncSwitch()->AGCSliderEnable == RS_TRUE)
			{
				if(pDataPtr[i].GainControlMode > 128)
				{
					pDataPtr[i].GainControlMode = 64;
					s8RetValue += -1;
				}
			}
			else
			{
				if(pDataPtr[i].GainControlMode > 3)
				{
					pDataPtr[i].GainControlMode = 2;
					s8RetValue += -1;
				}
			}
			if(pDataPtr[i].WBMode > 2)
			{
				pDataPtr[i].WBMode = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].ShutterMode > 3)
			{
				pDataPtr[i].ShutterMode = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].ShutterSpeed >= Shutter_Speed_MAX)
			{
				pDataPtr[i].ShutterSpeed = 1;
				s8RetValue += -1;
			}
			if(pIpcJParmManage().getFuncSwitch()->SupportHDPROFlickerCtrl == RS_TRUE)
			{
				if(pDataPtr[i].FlickerCtrl > 4)
				{
					pDataPtr[i].FlickerCtrl = 1;
					s8RetValue += -1;
				}
			}
			else
			{
				if(pDataPtr[i].FlickerCtrl > 2)
				{
					pDataPtr[i].FlickerCtrl = 1;
					s8RetValue += -1;
				}
			}
			if(pDataPtr[i].IRISEnable> 1)
			{
				pDataPtr[i].IRISEnable = 1;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AutoFocusSwitch> 1)
			{
				pDataPtr[i].AutoFocusSwitch = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].ImageSensitivity < 0 || pDataPtr[i].ImageSensitivity > 3)
			{
				pDataPtr[i].ImageSensitivity = 1;
				s8RetValue += -1;
			}
			if(pDataPtr[i].WarmLightLevel < 0 || pDataPtr[i].WarmLightLevel > 3)
			{
				pDataPtr[i].WarmLightLevel = 1;
				s8RetValue += -1;
			}
		}
	}
	else
	{
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr->IRCutMode > 5)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->IRCutDelay > 36)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->IRCutSensitive > 2)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].IRFuncType > 1)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->Mirror > 1)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->Flip > 1)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->Rotate > 3)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->BackLightSwitch > 1)
			{
				s8RetValue += -1;
			}
			
			if(pDataPtr->BackLightMode > 1)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->BackLightZone > 4)
			{
				s8RetValue += -1;
			}
			
			if(pDataPtr->BackLightLevel > 15)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->BackLightLevelBp > 15)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].AntiShakeLevel>7)
			{
				s8RetValue +=-1;
			}
			if(pDataPtr->R3dnrMode > 2)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->DISEnable > 1)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->DefogMode > 2)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].HLCSwitch > 1)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].HLCStrength> 255)
			{
				s8RetValue += -1;
			}
			
			if(pDataPtr[i].DwdrMode > 1)
			{
				s8RetValue += -1;
			}
			
			if(pIpcJParmManage().getFuncSwitch()->AGCSliderEnable == RS_TRUE)
			{
				
				if(pDataPtr->GainControlMode > 128)
				{
					s8RetValue += -1;
				}
				
			}
			else
			{
				if(pDataPtr->GainControlMode > 3)
				{
					s8RetValue += -1;
				}
			}
			if(pDataPtr->WBMode > 2)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->ShutterMode > 3)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->ShutterSpeed >= Shutter_Speed_MAX)
			{
				s8RetValue += -1;
			}
			
			if(pDataPtr->FlickerCtrl > 2)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->IRISEnable > 1)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].AutoFocusSwitch> 1)
			{

				s8RetValue += -1;
			}
			if(pDataPtr[i].ImageSensitivity < 0 || pDataPtr[i].ImageSensitivity > 3)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].WarmLightLevel < 0 || pDataPtr[i].WarmLightLevel > 3)
			{
				s8RetValue += -1;
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}


RS_S8 CheckSchedulePara(ScheduleParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}
	DEBUG("There is no need to check schedule para!");
	return 0;
}

RS_S8 CheckAlarmstreamPara(MainStreamParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	RS_S32 chn = 0;
	RS_S32 i = 0;
	RS_S32 res_flag = -1;
	RS_S32 Format = 0;
	const CameraParamOld_t *pCamera = IpcParameter::Instance()->GetStructPtr<CameraParamOld_t>(TYPE_SYSTEM_CAMERA_OLD);

	if(bModify)
	{
		for(chn = 0; chn < MAX_CHN_NUM; chn++)
		{
            if(pCamera[chn].FlickerCtrl == 1)
            {
                Format = 1;
            }
            else
            {
                Format = 0;
            }

			if(pDataPtr[chn].VideoType >= VT_MAX)
			{
				pDataPtr[chn].VideoType = VT_H264;
				s8RetValue += -1;
			}

			res_flag = -1;
            for (const auto &pair : SensorManage::Instance()->GetResList(chn, MENC_TYPE_BIGSTREAM))
            {
                if (pDataPtr[chn].Resolution == pair)
				{
					res_flag = 0;
					break;
				}
            }
			if(res_flag < 0)
			{
				pDataPtr[chn].Resolution = SensorManage::Instance()->GetMaxRes(chn, MENC_TYPE_BIGSTREAM);
				s8RetValue += -1;
			}

			if(pDataPtr[chn].BitrateType >= INVAILD_BIRATE)
			{

				pDataPtr[chn].BitrateType = CONST_BITRATE;

				s8RetValue += -1;
			}
			if(pDataPtr[chn].BitrateMode > 1)
			{
				pDataPtr[chn].BitrateMode = 0;
				s8RetValue += -1;
			}

            unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(chn, (tvsystem_t)Format,
                                                                         (Resolution_E)pDataPtr[chn].Resolution);

			if(pDataPtr[chn].Fps > u8MaxFps || pDataPtr[chn].Fps == 0)
			{
				pDataPtr[chn].Fps = u8MaxFps;
				s8RetValue += -1;
			}

			if(pDataPtr[chn].CustomBitrate > 8192 || pDataPtr[chn].CustomBitrate == 0)//8M
			{
				pDataPtr[chn].CustomBitrate = 4096;
				s8RetValue += -1;
			}

			if(pDataPtr[chn].Bitrate >= MAIN_BITRATE_MAX)
			{
				pDataPtr[chn].Bitrate = MAIN_BITRATE_4096k;
				s8RetValue += -1;
			}
			#if 0
			if(pDataPtr[chn].Resolution >= RES_MAX)
			{
				pDataPtr[chn].Resolution = RES_1080P;
				s8RetValue += -1;
			}
			#endif
			if(pDataPtr[chn].VideoQuality > 5)
			{
				pDataPtr[chn].VideoQuality = 3;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].IFrameInterval > 4 * pDataPtr[chn].Fps || pDataPtr[chn].IFrameInterval == 0)
			{
				pDataPtr[chn].IFrameInterval = DEFAULT_FRAME_NUM;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].LoadBalancing > 1)
			{
				pDataPtr[chn].LoadBalancing = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].AudioSwitch >= SWITCH_INVALID)
			{
				pDataPtr[chn].AudioSwitch = SWITCH_ON;
				s8RetValue += -1;
			}

			if(pDataPtr[chn].VideoType == VT_H265)
			{
				if(pDataPtr[chn].ProfileLevel != PL_MAINPROFILE)
				{
					pDataPtr[chn].ProfileLevel = PL_MAINPROFILE;
					s8RetValue += -1;
				}
			}
			else
			{
				if(pDataPtr[chn].ProfileLevel > PL_HIGHPROFILE)
				{
					pDataPtr[chn].ProfileLevel = PL_BASELINE;
					s8RetValue += -1;
				}
			}
			for(i = 0;i < 8;i++)
			{
				if(pDataPtr[chn].RoiParam[i].RoiSwitch >= SWITCH_INVALID)
				{
					pDataPtr[chn].RoiParam[i].RoiSwitch = SWITCH_OFF;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].RoiIndex != i)
				{
					pDataPtr[chn].RoiParam[i].RoiIndex = i;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].IsAbsQp > 1)
				{
					pDataPtr[chn].RoiParam[i].IsAbsQp = 0;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].ROILevel > 6 || pDataPtr[chn].RoiParam[i].ROILevel == 0)
				{
					pDataPtr[chn].RoiParam[i].ROILevel = 3;
					s8RetValue += -1;
				}

				if(pDataPtr[chn].RoiParam[i].ROIBgFrameRate >= pDataPtr[chn].Fps)
				{
					pDataPtr[chn].RoiParam[i].ROIBgFrameRate = (pDataPtr[chn].Fps == 1) ? pDataPtr[chn].Fps : pDataPtr[chn].Fps - 1;
					s8RetValue += -1;
				}

				if(pDataPtr[chn].RoiParam[i].Rect.Width > 704)
				{
					pDataPtr[chn].RoiParam[i].Rect.Width = 0;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.Height > 576)
				{
					pDataPtr[chn].RoiParam[i].Rect.Height = 0;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.X > 704 - pDataPtr[chn].RoiParam[i].Rect.Width)
				{
					pDataPtr[chn].RoiParam[i].Rect.X = 0;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.Y > 576 - pDataPtr[chn].RoiParam[i].Rect.Height)
				{
					pDataPtr[chn].RoiParam[i].Rect.Y = 0;
					s8RetValue += -1;
				}
			}
		}
	}
	else
	{
		for(chn = 0; chn < MAX_CHN_NUM; chn++)
		{
            if(pCamera[chn].FlickerCtrl == 1)
            {
                Format = 1;
            }
            else
            {
                Format = 0;
            }

			if(pDataPtr[chn].VideoType >= VT_MAX)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].BitrateType >= INVAILD_BIRATE)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].BitrateMode > 1)
			{
				s8RetValue += -1;
				break;
			}

			if(pDataPtr[chn].CustomBitrate > 8192 || pDataPtr[chn].CustomBitrate == 0)//8M
			{
				s8RetValue += -1;
				break;
			}

            unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(chn, (tvsystem_t)Format,
                                                                         (Resolution_E)pDataPtr[chn].Resolution);

			if(pDataPtr[chn].Fps > u8MaxFps || pDataPtr[chn].Fps == 0)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].Bitrate >= MAIN_BITRATE_MAX)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].Resolution >= RES_MAX)
			{
				s8RetValue += -1;
				break;
			}
			res_flag = -1;
            for (const auto &pair : SensorManage::Instance()->GetResList(chn, MENC_TYPE_BIGSTREAM))
            {
                if (pDataPtr[chn].Resolution == pair)
				{
					res_flag = 0;
					break;
				}
            }
			s8RetValue += res_flag;

			if(pDataPtr[chn].VideoQuality > 5)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].IFrameInterval > 4 * pDataPtr[chn].Fps || pDataPtr[chn].IFrameInterval == 0)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].LoadBalancing > 1)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].AudioSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].VideoType == VT_H265)
			{
				if(pDataPtr[chn].ProfileLevel != PL_MAINPROFILE)
				{
					s8RetValue += -1;
					break;
				}
			}
			else
			{
				if(pDataPtr[chn].ProfileLevel > PL_HIGHPROFILE)
				{
					s8RetValue += -1;
					break;
				}
			}
			for(i = 0;i < 8;i++)
			{
				if(pDataPtr[chn].RoiParam[i].RoiSwitch >= SWITCH_INVALID)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].RoiIndex != i)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].IsAbsQp > 1)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].ROILevel > 6 || pDataPtr[chn].RoiParam[i].ROILevel == 0)
				{
					return -1;
				}

				if(((pDataPtr[chn].RoiParam[i].ROIBgFrameRate >= pDataPtr[chn].Fps) && (pDataPtr[chn].Fps != 1)) ||\
				   ((pDataPtr[chn].RoiParam[i].ROIBgFrameRate >  pDataPtr[chn].Fps) && (pDataPtr[chn].Fps == 1)))
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.Width > 704)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.Height > 576)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.X > 704 - pDataPtr[chn].RoiParam[i].Rect.Width)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.Y > 576 - pDataPtr[chn].RoiParam[i].Rect.Height)
				{
					return -1;
				}
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckMainstreamPara(MainStreamParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}
	RS_S8 s8RetValue = 0;
	RS_S32 chn = 0;
	RS_S32 i = 0;
	RS_S32 res_flag = -1;
	RS_S32 Format = 0;
	const CameraParamOld_t *pCamera = IpcParameter::Instance()->GetStructPtr<CameraParamOld_t>(TYPE_SYSTEM_CAMERA_OLD);

	if(bModify)
	{
		for(chn = 0; chn < MAX_CHN_NUM; chn++)
		{
            if(pCamera[chn].FlickerCtrl == 1)
            {
                Format = 1;
            }
            else
            {
                Format = 0;
            }
			
            if(pDataPtr[chn].VideoType >= VT_MAX)
			{
				pDataPtr[chn].VideoType = VT_H264;
				s8RetValue += -1;
			}
			res_flag = -1;
            for (const auto &pair : SensorManage::Instance()->GetResList(chn, MENC_TYPE_BIGSTREAM))
            {
                if (pDataPtr[chn].Resolution == pair)
				{
					res_flag = 0;
					break;
				}
            }
			if(res_flag < 0)
			{
				pDataPtr[chn].Resolution = SensorManage::Instance()->GetMaxRes(chn, MENC_TYPE_BIGSTREAM);
				s8RetValue += -1;
			}
			if(pDataPtr[chn].BitrateType >= INVAILD_BIRATE)
			{
				pDataPtr[chn].BitrateType = CONST_BITRATE;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].BitrateMode > 1)
			{
				pDataPtr[chn].BitrateMode = 0;
				s8RetValue += -1;
			}

            unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(chn, (tvsystem_t)Format,
                                                                         (Resolution_E)pDataPtr[chn].Resolution);

			if(pDataPtr[chn].Fps > u8MaxFps || pDataPtr[chn].Fps == 0)
			{
				pDataPtr[chn].Fps = u8MaxFps;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].govLenght > 30 || pDataPtr[chn].govLenght < 1)
			{
				pDataPtr[chn].govLenght  = 15;
				s8RetValue += -1;
			}
		#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC379G__) || defined(__PLATFORM_NT9852X__) //wy
			if(pDataPtr[chn].CustomBitrate > 16384 || pDataPtr[chn].CustomBitrate == 0)//16M
			{
				pDataPtr[chn].CustomBitrate = 4096;
				s8RetValue += -1;
			}
		#else
			if(pDataPtr[chn].CustomBitrate > 8192 || pDataPtr[chn].CustomBitrate == 0)//8M
			{
				pDataPtr[chn].CustomBitrate = 4096;
				s8RetValue += -1;
			}
		#endif
			if(pDataPtr[chn].Bitrate >= MAIN_BITRATE_MAX)
			{
				pDataPtr[chn].Bitrate = MAIN_BITRATE_4096k;
				s8RetValue += -1;
			}
		#if 0
			if(pDataPtr[chn].Resolution >= RES_MAX)
			{
				pDataPtr[chn].Resolution = RES_1080P;
				s8RetValue += -1;
			}
		#endif
			if(pDataPtr[chn].VideoQuality > 5)
			{
				pDataPtr[chn].VideoQuality = 3;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].IFrameInterval > 4 * pDataPtr[chn].Fps || pDataPtr[chn].IFrameInterval == 0)
			{
				pDataPtr[chn].IFrameInterval = DEFAULT_FRAME_NUM;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].LoadBalancing > 1)
			{
				pDataPtr[chn].LoadBalancing = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].AudioSwitch >= SWITCH_INVALID)
			{
				pDataPtr[chn].AudioSwitch = SWITCH_ON;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].VideoType == VT_H265)
			{
				if(pDataPtr[chn].ProfileLevel != PL_MAINPROFILE)
				{
					pDataPtr[chn].ProfileLevel = PL_MAINPROFILE;
					s8RetValue += -1;
				}
			}
			else
			{
				if(pDataPtr[chn].ProfileLevel > PL_HIGHPROFILE)
				{
					pDataPtr[chn].ProfileLevel = PL_BASELINE;
					s8RetValue += -1;
				}
			}
			for(i = 0;i < 8;i++)
			{
				if(pDataPtr[chn].RoiParam[i].RoiSwitch >= SWITCH_INVALID)
				{
					pDataPtr[chn].RoiParam[i].RoiSwitch = SWITCH_OFF;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].RoiIndex != i)
				{
					pDataPtr[chn].RoiParam[i].RoiIndex = i;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].IsAbsQp > 1)
				{
					pDataPtr[chn].RoiParam[i].IsAbsQp = 0;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].ROILevel > 6 || pDataPtr[chn].RoiParam[i].ROILevel == 0)
				{
					pDataPtr[chn].RoiParam[i].ROILevel = 3;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].ROIBgFrameRate >= pDataPtr[chn].Fps)
				{
					pDataPtr[chn].RoiParam[i].ROIBgFrameRate = (pDataPtr[chn].Fps == 1) ? pDataPtr[chn].Fps : pDataPtr[chn].Fps - 1;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.Width > 704)
				{
					pDataPtr[chn].RoiParam[i].Rect.Width = 0;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.Height > 576)
				{
					pDataPtr[chn].RoiParam[i].Rect.Height = 0;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.X > 704 - pDataPtr[chn].RoiParam[i].Rect.Width)
				{
					pDataPtr[chn].RoiParam[i].Rect.X = 0;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.Y > 576 - pDataPtr[chn].RoiParam[i].Rect.Height)
				{
					pDataPtr[chn].RoiParam[i].Rect.Y = 0;
					s8RetValue += -1;
				}
			}
		}
	}
	else
	{
		for(chn = 0; chn < MAX_CHN_NUM; chn++)
		{
            if(pCamera[chn].FlickerCtrl == 1 )
            {
                Format = 1;
            }
            else
            {
                Format = 0;
            }

			if(pDataPtr[chn].VideoType >= VT_MAX)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].BitrateType >= INVAILD_BIRATE)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].BitrateMode > 1)
			{
				s8RetValue += -1;
				break;
			}

			if(pDataPtr[chn].CustomBitrate > 8192 || pDataPtr[chn].CustomBitrate == 0)//8M
			{
				s8RetValue += -1;
				break;
			}

            unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(chn, (tvsystem_t)Format,
                                                                         (Resolution_E)pDataPtr[chn].Resolution);

			if(pDataPtr[chn].Fps > u8MaxFps || pDataPtr[chn].Fps == 0)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].Bitrate >= MAIN_BITRATE_MAX)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].Resolution >= RES_MAX)
			{
				s8RetValue += -1;
				break;
			}
			res_flag = -1;
            for (const auto &pair : SensorManage::Instance()->GetResList(chn, MENC_TYPE_BIGSTREAM))
            {
                if (pDataPtr[chn].Resolution == pair)
				{
					res_flag = 0;
					break;
				}
            }
			s8RetValue += res_flag;
			if(pDataPtr[chn].VideoQuality > 5)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].IFrameInterval > 4 * pDataPtr[chn].Fps || pDataPtr[chn].IFrameInterval == 0)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].govLenght > 30 || pDataPtr[chn].govLenght < 1)
			{
				pDataPtr[chn].govLenght  = 15;
			}
			if(pDataPtr[chn].LoadBalancing > 1)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].AudioSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].VideoType == VT_H265)
			{
				if(pDataPtr[chn].ProfileLevel != PL_MAINPROFILE)
				{
					s8RetValue += -1;
					break;
				}
			}
			else
			{
				if(pDataPtr[chn].ProfileLevel > PL_HIGHPROFILE)
				{
					s8RetValue += -1;
					break;
				}
			}
			for(i = 0;i < 8;i++)
			{
				if(pDataPtr[chn].RoiParam[i].RoiSwitch >= SWITCH_INVALID)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].RoiIndex != i)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].IsAbsQp > 1)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].ROILevel > 6 || pDataPtr[chn].RoiParam[i].ROILevel == 0)
				{
					return -1;
				}
				if(((pDataPtr[chn].RoiParam[i].ROIBgFrameRate >= pDataPtr[chn].Fps) && (pDataPtr[chn].Fps != 1)) ||\
				   ((pDataPtr[chn].RoiParam[i].ROIBgFrameRate >  pDataPtr[chn].Fps) && (pDataPtr[chn].Fps == 1)))
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.Width > 704)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.Height > 576)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.X > 704 - pDataPtr[chn].RoiParam[i].Rect.Width)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.Y > 576 - pDataPtr[chn].RoiParam[i].Rect.Height)
				{
					return -1;
				}
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}


RS_S8 CheckSubstreamPara(SubStreamParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	RS_S32 i = 0;
	RS_S32 res_flag = -1;
	RS_S32 chn = 0;
	RS_S32 Format = 0;
	const CameraParamOld_t *pCamera = IpcParameter::Instance()->GetStructPtr<CameraParamOld_t>(TYPE_SYSTEM_CAMERA_OLD);
	const MainStreamParamOld_t *pMainStream = IpcParameter::Instance()->GetStructPtr<MainStreamParamOld_t>(TYPE_STREAM_MAIN_OLD);

	if(bModify)
	{
		for(chn = 0; chn < MAX_CHN_NUM; chn++)
		{
            if(pCamera[chn].FlickerCtrl == 1 )
            {
                Format = 1;
            }
            else
            {
                Format = 0;
            }

			if(pDataPtr[chn].VideoType >= VT_MAX)
			{
				pDataPtr[chn].VideoType = VT_H264;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].BitrateType >= INVAILD_BIRATE)
			{

				pDataPtr[chn].BitrateType = CONST_BITRATE;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].BitrateMode > 1)
			{
				pDataPtr[chn].BitrateMode = 0;
				s8RetValue += -1;
			}

            unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(chn, (tvsystem_t)Format,
                                                                         (Resolution_E)pMainStream[chn].Resolution);

			if(pDataPtr[chn].Fps > u8MaxFps || pDataPtr[chn].Fps == 0)
			{
				pDataPtr[chn].Fps = u8MaxFps;
				s8RetValue += -1;
			}

			if(pDataPtr[chn].CustomBitrate > 4096 || pDataPtr[chn].CustomBitrate == 0)
			{
				pDataPtr[chn].CustomBitrate = 1024;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].Bitrate >= SUB_BITRATE_MAX)
			{
				pDataPtr[chn].Bitrate = SUB_BITRATE_1024k;
				s8RetValue += -1;
			}
			res_flag = -1;
            for (const auto &pair : SensorManage::Instance()->GetResList(chn, MENC_TYPE_SMALLSTREAM))
            {
                if (pDataPtr[chn].Resolution == pair)
				{
					res_flag = 0;
					break;
				}
            }
			if(res_flag < 0)
			{
				pDataPtr[chn].Resolution = SensorManage::Instance()->GetMaxRes(chn, MENC_TYPE_SMALLSTREAM);
				s8RetValue += -1;
			}
#if 0
			if(pDataPtr[chn].Resolution != RES_D1 && pDataPtr[chn].Resolution != RES_QVGA && pDataPtr[chn].Resolution != RES_VGA)
			{
				pDataPtr[chn].Resolution = RES_D1;
				s8RetValue += -1;
			}
#endif
			if(pDataPtr[chn].VideoQuality > 5)
			{
				pDataPtr[chn].VideoQuality = 3;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].IFrameInterval > 4 * pDataPtr[chn].Fps || pDataPtr[chn].IFrameInterval == 0)
			{
				pDataPtr[chn].IFrameInterval = DEFAULT_FRAME_NUM;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].LoadBalancing > 1)
			{
				pDataPtr[chn].LoadBalancing = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].govLenght > 30 || pDataPtr[chn].govLenght < 1)
			{
				pDataPtr[chn].govLenght  = 15;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].AudioSwitch >= SWITCH_INVALID)
			{
				pDataPtr[chn].AudioSwitch = SWITCH_ON;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].VideoType == VT_H265)
			{
				if(pDataPtr[chn].ProfileLevel != PL_MAINPROFILE)
				{
					pDataPtr[chn].ProfileLevel = PL_MAINPROFILE;
					s8RetValue += -1;
				}
			}
			else
			{
				if(pDataPtr[chn].ProfileLevel > PL_HIGHPROFILE)
				{
					pDataPtr[chn].ProfileLevel = PL_BASELINE;
					s8RetValue += -1;
				}
			}
			for(RS_S32 i = 0;i < 8;i++)
			{
				if(pDataPtr[chn].RoiParam[i].RoiSwitch >= SWITCH_INVALID)
				{
					pDataPtr[chn].RoiParam[i].RoiSwitch = SWITCH_OFF;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].RoiIndex != i)
				{
					pDataPtr[chn].RoiParam[i].RoiIndex = i;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].IsAbsQp > 1)
				{
					pDataPtr[chn].RoiParam[i].IsAbsQp = 0;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].ROILevel > 6 || pDataPtr[chn].RoiParam[i].ROILevel == 0)
				{
					pDataPtr[chn].RoiParam[i].ROILevel = 3;
					s8RetValue += -1;
				}

				if(pDataPtr[chn].RoiParam[i].ROIBgFrameRate >= pDataPtr[chn].Fps)
				{
					pDataPtr[chn].RoiParam[i].ROIBgFrameRate = (pDataPtr[chn].Fps == 1) ? pDataPtr[chn].Fps : pDataPtr[chn].Fps - 1;
					s8RetValue += -1;
				}
				
				if(pDataPtr[chn].RoiParam[i].Rect.Width > 704)
				{
					pDataPtr[chn].RoiParam[i].Rect.Width = 0;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.Height > 576)
				{
					pDataPtr[chn].RoiParam[i].Rect.Height = 0;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.X > 704 - pDataPtr[chn].RoiParam[i].Rect.Width)
				{
					pDataPtr[chn].RoiParam[i].Rect.X = 0;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.Y > 576 - pDataPtr[chn].RoiParam[i].Rect.Height)
				{
					pDataPtr[chn].RoiParam[i].Rect.Y = 0;
					s8RetValue += -1;
				}
			}
		}
	}
	else
	{
		for(chn = 0; chn < MAX_CHN_NUM; chn++)
		{
            if(pCamera[chn].FlickerCtrl == 1 )
            {
                Format = 1;
            }
            else
            {
                Format = 0;
            }

			if(pDataPtr[chn].VideoType >= VT_MAX)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].BitrateType >= INVAILD_BIRATE)
			{
				s8RetValue += -1;
				break;
			}

            unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(chn, (tvsystem_t)Format,
                                                                         (Resolution_E)pMainStream[chn].Resolution);
			if(pDataPtr[chn].Fps > u8MaxFps || pDataPtr[chn].Fps == 0)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].Bitrate >= SUB_BITRATE_MAX)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].BitrateMode > 1)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].CustomBitrate > 5120 || pDataPtr[chn].CustomBitrate == 0)
			{
				s8RetValue += -1;
				break;
			}

			res_flag = -1;
            for (const auto &pair : SensorManage::Instance()->GetResList(chn, MENC_TYPE_SMALLSTREAM))
            {
                if (pDataPtr[chn].Resolution == pair)
				{
					res_flag = 0;
					break;
				}
            }
			s8RetValue += res_flag;

			if(pDataPtr[chn].VideoQuality > 5)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].IFrameInterval > 4 * pDataPtr[chn].Fps || pDataPtr[chn].IFrameInterval == 0)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].govLenght > 30 || pDataPtr[chn].govLenght < 1)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].LoadBalancing > 1)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].AudioSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].VideoType == VT_H265)
			{
				if(pDataPtr[chn].ProfileLevel != PL_MAINPROFILE)
				{
					s8RetValue += -1;
					break;
				}
			}
			else
			{
				if(pDataPtr[chn].ProfileLevel > PL_HIGHPROFILE)
				{
					s8RetValue += -1;
					break;
				}
			}
			for(RS_S32 i = 0;i < 8;i++)
			{
				if(pDataPtr[chn].RoiParam[i].RoiSwitch >= SWITCH_INVALID)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].RoiIndex != i)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].IsAbsQp > 1)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].ROILevel > 6 || pDataPtr[chn].RoiParam[i].ROILevel == 0)
				{
					return -1;
				}

				if(((pDataPtr[chn].RoiParam[i].ROIBgFrameRate >= pDataPtr[chn].Fps) && (pDataPtr[chn].Fps != 1)) ||\
				   ((pDataPtr[chn].RoiParam[i].ROIBgFrameRate >  pDataPtr[chn].Fps) && (pDataPtr[chn].Fps == 1)))
				{
					return -1;
				}
				
				if(pDataPtr[chn].RoiParam[i].Rect.Width > 704)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.Height > 576)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.X > 704 - pDataPtr[chn].RoiParam[i].Rect.Width)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.Y > 576 - pDataPtr[chn].RoiParam[i].Rect.Height)
				{
					return -1;
				}
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}


RS_S8 CheckMobilestreamPara(MobileStreamParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	RS_S32 i = 0;
	RS_S32 res_flag = -1;
	RS_S32 chn = 0;
	RS_S32 Format = 0;
	const CameraParamOld_t *pstCamera = IpcParameter::Instance()->GetStructPtr<CameraParamOld_t>(TYPE_SYSTEM_CAMERA_OLD);
    const MainStreamParamOld_t *pMainStream = IpcParameter::Instance()->GetStructPtr<MainStreamParamOld_t>(TYPE_STREAM_MAIN_OLD);

	if(bModify)
	{
		for(chn = 0; chn < MAX_CHN_NUM; chn++)
		{
            if(pstCamera[chn].FlickerCtrl == 1 )
            {
                Format = 1;
            }
            else
            {
                Format = 0;
            }

			if(pDataPtr[chn].VideoSwtich >= SWITCH_INVALID)
			{
			    pDataPtr[chn].VideoSwtich = MediaManage::IsChnSupportMobileStream(chn) ? SWITCH_ON : SWITCH_OFF;
			}
			if(pDataPtr[chn].VideoType >= VT_MAX)
			{
				pDataPtr[chn].VideoType = VT_H264;
				s8RetValue += -1;
			}
		#if 0
			if(pDataPtr[chn].VideoType >= VT_MAX)
			{
				pDataPtr[chn].VideoType = VT_H265;
				s8RetValue += -1;
			}
		#endif
			if(pDataPtr[chn].BitrateType >= INVAILD_BIRATE)
			{

				pDataPtr[chn].BitrateType = CONST_BITRATE;

				s8RetValue += -1;
			}
			if(pDataPtr[chn].BitrateMode > 1)
			{
				pDataPtr[chn].BitrateMode = 0;
				s8RetValue += -1;
			}

            unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(chn, (tvsystem_t)Format,
                                                                         (Resolution_E)pMainStream[chn].Resolution);
			if(pDataPtr[chn].Fps > u8MaxFps || pDataPtr[chn].Fps == 0)
			{

				pDataPtr[chn].Fps = u8MaxFps;

				s8RetValue += -1;
			}
			if(pDataPtr[chn].CustomBitrate > 1536 || pDataPtr[chn].CustomBitrate == 0)
			{
				pDataPtr[chn].CustomBitrate = 256;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].govLenght > 30 || pDataPtr[chn].govLenght < 1)
			{
				pDataPtr[chn].govLenght  = 15;
				s8RetValue += -1;
			}

#ifdef _SUPPORT_URMET_BITRATE_
			if(pDataPtr[chn].Bitrate > SUB_BITRATE_2048k)
			{
				pDataPtr[chn].Bitrate = SUB_BITRATE_256k;
				s8RetValue += -1;
			}
#else
			if(pDataPtr[chn].Bitrate > SUB_BITRATE_4096k)
			{
				pDataPtr[chn].Bitrate = SUB_BITRATE_256k;
				s8RetValue += -1;
			}
#endif

			res_flag = -1;
            for (const auto &pair : SensorManage::Instance()->GetResList(chn, MENC_TYPE_MOBILESTREAM))
            {
                if (pDataPtr[chn].Resolution == pair)
				{
					res_flag = 0;
					break;
				}
            }
			if(res_flag < 0)
			{
				pDataPtr[chn].Resolution = SensorManage::Instance()->GetMaxRes(chn, MENC_TYPE_MOBILESTREAM);
				s8RetValue += -1;
			}
#if 0
			if(pDataPtr[chn].Resolution >= RES_MAX)
			{
				pDataPtr[chn].Resolution = RES_QVGA;
				s8RetValue += -1;
			}
#endif
			if(pDataPtr[chn].VideoQuality > 5)
			{
				pDataPtr[chn].VideoQuality = 3;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].IFrameInterval > 4 * pDataPtr[chn].Fps || pDataPtr[chn].IFrameInterval == 0)
			{
				pDataPtr[chn].IFrameInterval = DEFAULT_FRAME_NUM;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].LoadBalancing > 1)
			{
				pDataPtr[chn].LoadBalancing = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].AudioSwitch >= SWITCH_INVALID)
			{
				pDataPtr[chn].AudioSwitch = SWITCH_ON;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].VideoType == VT_H265)
			{
				if(pDataPtr[chn].ProfileLevel != PL_MAINPROFILE)
				{
					pDataPtr[chn].ProfileLevel = PL_MAINPROFILE;
					s8RetValue += -1;
				}
			}
			else
			{
				if(pDataPtr[chn].ProfileLevel > PL_HIGHPROFILE)
				{
					pDataPtr[chn].ProfileLevel = PL_BASELINE;
					s8RetValue += -1;
				}
			}
			for(RS_S32 i = 0;i < 8;i++)
			{
				if(pDataPtr[chn].RoiParam[i].RoiSwitch >= SWITCH_INVALID)
				{
					pDataPtr[chn].RoiParam[i].RoiSwitch = SWITCH_OFF;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].RoiIndex != i)
				{
					pDataPtr[chn].RoiParam[i].RoiIndex = i;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].IsAbsQp > 1)
				{
					pDataPtr[chn].RoiParam[i].IsAbsQp = 0;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].ROILevel > 6 || pDataPtr[chn].RoiParam[i].ROILevel == 0)
				{
					pDataPtr[chn].RoiParam[i].ROILevel = 3;
					s8RetValue += -1;
				}

				if(pDataPtr[chn].RoiParam[i].ROIBgFrameRate >= pDataPtr[chn].Fps)
				{
					pDataPtr[chn].RoiParam[i].ROIBgFrameRate = (pDataPtr[chn].Fps == 1) ? pDataPtr[chn].Fps : pDataPtr[chn].Fps - 1;
					s8RetValue += -1;
				}
				
				if(pDataPtr[chn].RoiParam[i].Rect.Width > 704)
				{
					pDataPtr[chn].RoiParam[i].Rect.Width = 0;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.Height > 576)
				{
					pDataPtr[chn].RoiParam[i].Rect.Height = 0;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.X > 704 - pDataPtr[chn].RoiParam[i].Rect.Width)
				{
					pDataPtr[chn].RoiParam[i].Rect.X = 0;
					s8RetValue += -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.Y > 576 - pDataPtr[chn].RoiParam[i].Rect.Height)
				{
					pDataPtr[chn].RoiParam[i].Rect.Y = 0;
					s8RetValue += -1;
				}
			}
		}
	}
	else
	{
		for(chn = 0; chn < MAX_CHN_NUM; chn++)
		{
            if(pstCamera[chn].FlickerCtrl == 1 )
            {
                Format = 1;
            }
            else
            {
                Format = 0;
            }

			if(pDataPtr[chn].VideoSwtich > SWITCH_ON)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].VideoType >= VT_MAX)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].BitrateType >= INVAILD_BIRATE)
			{
				s8RetValue += -1;
				break;
			}

            unsigned char u8MaxFps = SensorManage::Instance()->GetMaxFps(chn, (tvsystem_t)Format,
                                                                         (Resolution_E)pMainStream[chn].Resolution);
			if(pDataPtr[chn].Fps > u8MaxFps || pDataPtr[chn].Fps == 0)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].BitrateMode > 1)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].CustomBitrate > 1536 || pDataPtr[chn].CustomBitrate == 0)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].Bitrate > SUB_BITRATE_1536k)
			{
				s8RetValue += -1;
				break;
			}
			res_flag = -1;
            for (const auto &pair : SensorManage::Instance()->GetResList(chn, MENC_TYPE_MOBILESTREAM))
            {
                if (pDataPtr[chn].Resolution == pair)
				{
					res_flag = 0;
					break;
				}
            }
			s8RetValue += res_flag;
			if(pDataPtr[chn].VideoQuality > 5)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].govLenght > 30 || pDataPtr[chn].govLenght < 1)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].IFrameInterval > 4 * pDataPtr[chn].Fps || pDataPtr[chn].IFrameInterval == 0)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].LoadBalancing > 1)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].AudioSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[chn].VideoType == VT_H265)
			{
				if(pDataPtr[chn].ProfileLevel != PL_MAINPROFILE)
				{
					s8RetValue += -1;
					break;
				}
			}
			else
			{
				if(pDataPtr[chn].ProfileLevel > PL_HIGHPROFILE)
				{
					s8RetValue += -1;
					break;
				}
			}
			for(RS_S32 i = 0;i < 8;i++)
			{
				if(pDataPtr[chn].RoiParam[i].RoiSwitch >= SWITCH_INVALID)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].RoiIndex != i)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].IsAbsQp > 1)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].ROILevel > 6 || pDataPtr[chn].RoiParam[i].ROILevel == 0)
				{
					return -1;
				}

				if(((pDataPtr[chn].RoiParam[i].ROIBgFrameRate >= pDataPtr[chn].Fps) && (pDataPtr[chn].Fps != 1)) ||\
				   ((pDataPtr[chn].RoiParam[i].ROIBgFrameRate >  pDataPtr[chn].Fps) && (pDataPtr[chn].Fps == 1)))
				{
					return -1;
				}
				
				if(pDataPtr[chn].RoiParam[i].Rect.Width > 704)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.Height > 576)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.X > 704 - pDataPtr[chn].RoiParam[i].Rect.Width)
				{
					return -1;
				}
				if(pDataPtr[chn].RoiParam[i].Rect.Y > 576 - pDataPtr[chn].RoiParam[i].Rect.Height)
				{
					return -1;
				}
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}


RS_S8 CheckCutAreastreamPara(CutAreaStreamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;

	if(bModify)
	{
		if(pDataPtr->areaSwitch >= SWITCH_INVALID)
		{
			pDataPtr->areaSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}

		if(pDataPtr->x < 0)
		{
			pDataPtr->x = 128;
			s8RetValue += -1;
		}

		if(pDataPtr->y < 0)
		{
			pDataPtr->y = 128;
			s8RetValue += -1;
		}

		if(pDataPtr->w < 320)
		{
			pDataPtr->w = 320;
			s8RetValue += -1;
		}

		if(pDataPtr->h < 240)
		{
			pDataPtr->h = 240;
			s8RetValue += -1;
		}

	}
	else
	{
		if(pDataPtr->areaSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}

		if(pDataPtr->x < 0)
		{
			s8RetValue += -1;
		}

		if(pDataPtr->y < 0)
		{
			s8RetValue += -1;
		}

		if(pDataPtr->w < 320)
		{
			s8RetValue += -1;
		}

		if(pDataPtr->h < 240)
		{
			s8RetValue += -1;
		}
	}

	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckRecGeneralPara(RecGeneralParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	RS_S32 chn = 0;
	if(bModify)
	{
		for(chn = 0; chn < MAX_CHN_NUM; chn++)
		{
			if(pDataPtr[chn].ChnSwitch >= SWITCH_INVALID)
			{
				pDataPtr[chn].ChnSwitch = SWITCH_ON;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].PreRecSwitch >= SWITCH_INVALID)
			{
				pDataPtr[chn].PreRecSwitch = SWITCH_ON;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].OffLineRecSwitch >= SWITCH_INVALID)
			{
				pDataPtr[chn].OffLineRecSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].RecordState > 1)
			{
				pDataPtr[chn].RecordState = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].RecordMode > 1)
			{
				pDataPtr[chn].RecordMode = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].RecStreamMode > 1)
			{
				pDataPtr[chn].RecStreamMode = 0;
				s8RetValue += -1;
			}
		}
	}
	else
	{
		for(chn = 0; chn < MAX_CHN_NUM; chn++)
		{
			if( pDataPtr[chn].ChnSwitch >= SWITCH_INVALID || \
				pDataPtr[chn].PreRecSwitch >= SWITCH_INVALID ||\
				pDataPtr[chn].OffLineRecSwitch >= SWITCH_INVALID ||\
				pDataPtr[chn].RecordState > 1 ||\
				pDataPtr[chn].RecordMode > 1 ||\
				pDataPtr[chn].RecStreamMode > 1)
			{
				s8RetValue += -1;
				break;
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckRecColorPara(ColorParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	RS_S32 chn = 0;
	if(bModify)
	{
		for(chn = 0; chn < MAX_CHN_NUM; chn++)
		{
			if(pDataPtr[chn].Hue > 256)
			{
				pDataPtr[chn].Hue = 128;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].Bright > 256)
			{
				pDataPtr[chn].Bright = 128;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].Contrast > 256)
			{
				pDataPtr[chn].Contrast = 128;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].Saturation > 256)
			{
				pDataPtr[chn].Saturation = 128;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].Sharpness > 256)
			{
				pDataPtr[chn].Sharpness = 128;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].reserve[0] == 255 && pDataPtr[chn].reserve[1] == 255 && pDataPtr[chn].reserve[2])
			{
				rs_memset_s(pDataPtr,sizeof(ColorParamOld_t)*MAX_CHN_NUM,0,sizeof(ColorParamOld_t)*MAX_CHN_NUM);
				pDataPtr[chn].Hue = 128;
				pDataPtr[chn].Bright = 128;
				pDataPtr[chn].Contrast = 128;
				pDataPtr[chn].Saturation = 128;
				pDataPtr[chn].Sharpness = 128;
				s8RetValue += -1;
			}
		}
	}
	else
	{
		for(chn = 0;chn < MAX_CHN_NUM;chn++)
		{
			if( pDataPtr[chn].Hue > 256 ||\
				pDataPtr[chn].Bright > 256 ||\
				pDataPtr[chn].Contrast > 256 ||\
				pDataPtr[chn].Saturation > 256 ||\
				pDataPtr[chn].Sharpness > 256)
			{
				s8RetValue += -1;
				break;
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckRecBlackWhiteColorPara(BlackWhiteColorParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	RS_S32 chn = 0;
	if(bModify)
	{
		for(chn = 0; chn < MAX_CHN_NUM; chn++)
		{
			if(pDataPtr[chn].Hue > 256)
			{
				pDataPtr[chn].Hue = 128;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].Bright > 256)
			{
				pDataPtr[chn].Bright = 128;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].Contrast > 256)
			{
				pDataPtr[chn].Contrast = 128;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].Saturation > 256)
			{
				pDataPtr[chn].Saturation = 128;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].Sharpness > 256)
			{
				pDataPtr[chn].Sharpness = 128;
				s8RetValue += -1;
			}
		}
	}
	else
	{
		for(chn = 0;chn < MAX_CHN_NUM;chn++)
		{
			if( pDataPtr[chn].Hue > 256 ||\
				pDataPtr[chn].Bright > 256 ||\
				pDataPtr[chn].Contrast > 256 ||\
				pDataPtr[chn].Saturation > 256 ||\
				pDataPtr[chn].Sharpness > 256)
			{
				s8RetValue += -1;
				break;
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckRecSmartPara(SmartRecordParamOld_t *pDataPtr, RS_BOOL bModify)
{
	RS_S8 s8RetValue = 0;
	if(!pDataPtr)
	{
		return -1;
	}
	 
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckRecTimingSnapPara(TimingSnapParamOld_t*pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	RS_S32 chn = 0;
	if(bModify)
	{
		for(chn = 0;chn < MAX_CHN_NUM;chn++)
		{
			if(pDataPtr[chn].SnapSwitch >= SWITCH_INVALID)
			{
				pDataPtr[chn].SnapSwitch = SWITCH_OFF;
				 s8RetValue += -1;
			}
			if(pDataPtr[chn].SnapType >= ALARM_MAX)
			{
				pDataPtr[chn].SnapType = 0;
				pDataPtr[chn].SnapType |= (0x01 << ALARM_MOTION);
				s8RetValue += -1;
			}
			if(pDataPtr[chn].SnapInterval > 100 || pDataPtr[chn].SnapInterval == 0)
			{
				pDataPtr[chn].SnapInterval = 10;
				s8RetValue += -1;
			}
			if(pDataPtr[chn].SnapQua > 4)
			{
				pDataPtr[chn].SnapQua = 0;
				s8RetValue += -1;
			}
		}
	}
	else
	{
		for(chn = 0;chn < MAX_CHN_NUM;chn++)
		{
			if( pDataPtr[chn].SnapSwitch >= SWITCH_INVALID ||\
				pDataPtr[chn].SnapType >=ALARM_MAX ||\
				(pDataPtr[chn].SnapInterval > 100 || pDataPtr[chn].SnapInterval == 0)||\
				pDataPtr[chn].SnapQua > 4)
			{
				 s8RetValue += -1;
				 break;
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckRecVolumePara(VolumeParamOld_t*pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}
	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(pDataPtr->AudioSwitch >= SWITCH_INVALID)
		{
			pDataPtr->AudioSwitch = SWITCH_ON;
			s8RetValue += -1;
		}
		if(pDataPtr->Audiotype >= AT_MAX)
		{
			pDataPtr->Audiotype = AT_G711A;
			s8RetValue += -1;
		}
		if(pDataPtr->AudioBitRate >= AudioBR_MAX)
		{
			pDataPtr->AudioBitRate = AudioBR_64k;
			s8RetValue += -1;
		}
		if(pDataPtr->MicInVolume > 10)
		{
			pDataPtr->MicInVolume = 5;
			s8RetValue += -1;
		}
		if(pDataPtr->LineOutVolume > 10)
		{
			pDataPtr->LineOutVolume = 5;
			s8RetValue += -1;
		}
		if((pDataPtr->SirenVolume > 10) || (pDataPtr->SirenVolume < 1))
		{
			pDataPtr->SirenVolume = 7;//ttt
			s8RetValue += -1;
		}
	}
	else
	{
		if(pDataPtr->AudioSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->Audiotype >= AT_MAX)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->AudioBitRate >= AudioBR_MAX)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->MicInVolume > 10)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->LineOutVolume > 10)
		{
			s8RetValue += -1;
		}
		if((pDataPtr->SirenVolume > 10) || (pDataPtr->SirenVolume < 1))
		{
			s8RetValue += -1;
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckLiveGeneralPara(LiveGeneralParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(pDataPtr->ShowActionSwitch >= SWITCH_INVALID)
		{
			pDataPtr->ShowActionSwitch = SWITCH_ON;
			s8RetValue += -1;
		}
		if(pDataPtr->LiveStreamChoice > 1)
		{
			pDataPtr->LiveStreamChoice = 0;
			s8RetValue += -1;
		}
	}
	else
	{
		if(pDataPtr->ShowActionSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->LiveStreamChoice > 1)
		{
			s8RetValue += -1;
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckLiveOSDPara(OSDParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	const MainStreamParamOld_t* pMainStream = IpcParameter::Instance()->GetStructPtr<MainStreamParamOld_t>(TYPE_STREAM_MAIN_OLD);
 	Size_t size = GetImageSize((Resolution_E)pMainStream[0].Resolution);

	RS_S8 s8RetValue = 0;
	RS_S32 num = 0;
	if(bModify)
	{
	#ifdef _SUPPORT_THERMAL_
		for(num = 0; num < MAX_OSD_NUM; num++)
	#else
		for(num = 0; num < 8; num++)
	#endif
		{
			if(pDataPtr[num].OSDSwitch >= SWITCH_INVALID)
			{
				pDataPtr[num].OSDSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[num].OSDType > 10)  
			{
				pDataPtr[num].OSDType = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[num].Alpha > 128)
			{
				pDataPtr[num].Alpha = 128;
				s8RetValue += -1;
			}
			if(strlen(pDataPtr[num].Content) >= sizeof(pDataPtr[num].Content))
			{
				rs_strcpy_s(pDataPtr[num].Content, sizeof(pDataPtr[num].Content), "Camera");
				s8RetValue += -1;
			}
			if(pDataPtr[num].Rect.Width > size.w)
			{
				pDataPtr[num].Rect.Width = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[num].Rect.Height > size.h)
			{
				pDataPtr[num].Rect.Height = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[num].Rect.X > size.w - pDataPtr[num].Rect.Width)
			{
				pDataPtr[num].Rect.X = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[num].Rect.Y > size.h - pDataPtr[num].Rect.Height)
			{
				pDataPtr[num].Rect.Y = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[num].OSDInvertSwitch >= SWITCH_INVALID)
			{
				pDataPtr[num].OSDInvertSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
		}
	}
	else
	{
	#ifdef _SUPPORT_THERMAL_
		for(num = 0; num < MAX_OSD_NUM; num++)
	#else
		for(num = 0; num < 8; num++)
	#endif
		{
			if(pDataPtr[num].OSDSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[num].OSDType > 10)  
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[num].Alpha > 128)
			{
				s8RetValue += -1;
				break;
			}
			if(strlen(pDataPtr[num].Content) >= sizeof(pDataPtr[num].Content))
			{
				s8RetValue += -1;
			}
			if(pDataPtr[num].Rect.Width > size.w)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[num].Rect.Height > size.h)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[num].Rect.X > size.w - pDataPtr[num].Rect.Width)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[num].Rect.Y > size.h - pDataPtr[num].Rect.Height)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[num].OSDInvertSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckLiveCoverPara(CoverParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}
	const MainStreamParamOld_t* pMainStream = IpcParameter::Instance()->GetStructPtr<MainStreamParamOld_t>(TYPE_STREAM_MAIN_OLD);
	Size_t size = GetImageSize((Resolution_E)pMainStream[0].Resolution);

	RS_S8 s8RetValue = 0;
	RS_S32 num = 0;
	if(bModify)
	{
		for(num = 0; num < 4; num++)
		{
			if(pDataPtr[num].CoverEnable >= SWITCH_INVALID)
			{
				pDataPtr[num].CoverEnable = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[num].CoverSwitch >= SWITCH_INVALID)
			{
				pDataPtr[num].CoverSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[num].Rect.Width > size.w || pDataPtr[num].Rect.Width < 0)
			{
				pDataPtr[num].Rect.Width = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[num].Rect.Height > size.h || pDataPtr[num].Rect.Height < 0)
			{
				pDataPtr[num].Rect.Height = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[num].Rect.X > size.w - pDataPtr[num].Rect.Width || pDataPtr[num].Rect.X < 0)
			{
				pDataPtr[num].Rect.X = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[num].Rect.Y > size.h - pDataPtr[num].Rect.Height || pDataPtr[num].Rect.Y < 0)
			{
				pDataPtr[num].Rect.Y = 0;
				s8RetValue += -1;
			}
		}
	}
	else
	{
		for(num = 0; num < 4; num++)
		{
			if(pDataPtr[num].CoverEnable >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[num].CoverSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[num].Rect.Width > size.w || pDataPtr[num].Rect.Width < 0)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[num].Rect.Height > size.h || pDataPtr[num].Rect.Height < 0)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[num].Rect.X > size.w - pDataPtr[num].Rect.Width || pDataPtr[num].Rect.X < 0)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[num].Rect.Y > size.h - pDataPtr[num].Rect.Height || pDataPtr[num].Rect.Y < 0)
			{
				s8RetValue += -1;
				break;
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckNetGeneralPara(NetGeneralParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	RS_S32 MaxSwitch = 0;
	for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
	{
		SET_BIT_BYTE(&MaxSwitch, i);
	}
	if(bModify)
	{
		if(strlen(pDataPtr->PPPOEuser) >sizeof(pDataPtr->PPPOEuser))
		{
			rs_memset_s(pDataPtr->PPPOEuser, sizeof(pDataPtr->PPPOEuser), 0, sizeof(pDataPtr->PPPOEuser));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Password) > sizeof(pDataPtr->Password))
		{
			rs_memset_s(pDataPtr->Password, sizeof(pDataPtr->Password), 0, sizeof(pDataPtr->Password));
			s8RetValue += -1;
		}
#if !defined(_UI_5_0_)
		if(pDataPtr->NetworkMode >= NET3G)
		{
			pDataPtr->NetworkMode = STATIC;
			s8RetValue += -1;
		}
#endif
		if(CheckMaskAdress(pDataPtr->Netmask) == RS_FALSE)
		{
			if(pDataPtr->IPAddr[0] >=1 && pDataPtr->IPAddr[0] <= 126)
			{
				pDataPtr->Netmask[0] = 255;
				pDataPtr->Netmask[1] = 0;
				pDataPtr->Netmask[2] = 0;
				pDataPtr->Netmask[3] = 0;
			}
			if(pDataPtr->IPAddr[0] >=127 && pDataPtr->IPAddr[0] <= 191)
			{
				pDataPtr->Netmask[0] = 255;
				pDataPtr->Netmask[1] = 255;
				pDataPtr->Netmask[2] = 0;
				pDataPtr->Netmask[3] = 0;
			}
			if(pDataPtr->IPAddr[0] >=192 && pDataPtr->IPAddr[0] <= 255)
			{
				pDataPtr->Netmask[0] = 255;
				pDataPtr->Netmask[1] = 255;
				pDataPtr->Netmask[2] = 255;
				pDataPtr->Netmask[3] = 0;
			}
			s8RetValue += -1;
		}
		if(CheckIPadress(pDataPtr->IPAddr, pDataPtr->Netmask, pDataPtr->Gateway) == RS_FALSE)
		{
			pDataPtr->IPAddr[0] = 192;
			pDataPtr->IPAddr[1] = 168;
			pDataPtr->IPAddr[2] = 1;
			pDataPtr->IPAddr[3] = 168;
            rs_memset_s(pDataPtr->Netmask, sizeof(pDataPtr->Netmask), 0xff, sizeof(pDataPtr->Netmask));
            pDataPtr->Netmask[3] = 0;
			pDataPtr->Gateway[0] = 192;
			pDataPtr->Gateway[1] = 168;
			pDataPtr->Gateway[2] = 1;
			pDataPtr->Gateway[3] = 1;
			pDataPtr->Dns1[0] = 192;
			pDataPtr->Dns1[1] = 168;
			pDataPtr->Dns1[2] = 1;
			pDataPtr->Dns1[3] = 1;
			pDataPtr->Dns2[0] = 0;
			pDataPtr->Dns2[1] = 0;
			pDataPtr->Dns2[2] = 0;
			pDataPtr->Dns2[3] = 0;
			rs_memset_s(pDataPtr->PPPOEuser, sizeof(pDataPtr->PPPOEuser), 0, sizeof(pDataPtr->PPPOEuser));
			rs_memset_s(pDataPtr->Password, sizeof(pDataPtr->Password), 0, sizeof(pDataPtr->Password));

			s8RetValue += -1;
		}
		if(pDataPtr->ClientPort > 0xffff || pDataPtr->ClientPort <= 0)
		{
			pDataPtr->ClientPort = 9000;
			s8RetValue += -1;
		}
		if(pDataPtr->WebPort > 0xffff || pDataPtr->WebPort <= 0)
		{
			pDataPtr->WebPort = 80;
			s8RetValue += -1;
		}
		if(pDataPtr->MobilePort == 0xffff || pDataPtr->MobilePort == 0)
		{
			pDataPtr->MobilePort = 8000;
			s8RetValue += -1;
		}
		if(pDataPtr->UseUPNP > 1)
		{
			pDataPtr->UseUPNP = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->UPnP_TMEnable> 1)
		{
			pDataPtr->UPnP_TMEnable = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->u8UPnPAuto > 1)
		{
			pDataPtr->u8UPnPAuto = 1;
			s8RetValue += -1;
		}
		if(pDataPtr->u16ClientPortEx == 0xffff)
		{
			pDataPtr->u16ClientPortEx = 9000;
			s8RetValue += -1;
		}
		if(pDataPtr->u16WebPortEx == 0xffff)
		{
			pDataPtr->u16WebPortEx = 80;
			s8RetValue += -1;
		}
		if(pDataPtr->u16httpsPortEx == 0xffff)
		{
			pDataPtr->u16httpsPortEx = 443;
			s8RetValue += -1;
		}
		if(pDataPtr->u16RtspPortEx == 0xffff)
		{
			pDataPtr->u16RtspPortEx = 554;
			s8RetValue += -1;
		}
		//CDEBUG(DBG_COLOR_CYAN, "pDataPtr->VideoPwdTransfer=%d", pDataPtr->VideoPwdTransfer);
		if(pDataPtr->VideoPwdTransfer > MaxSwitch && !(pDataPtr->VideoPwdTransfer == 2 && MaxSwitch < 2))
		{
			pDataPtr->VideoPwdTransfer = 0;
			s8RetValue += -1;
		}
	}
	else
	{
		if(strlen(pDataPtr->PPPOEuser) > sizeof(pDataPtr->PPPOEuser))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Password) > sizeof(pDataPtr->Password))
		{
			s8RetValue += -1;
		}
#if !defined(_UI_5_0_)
		if(pDataPtr->NetworkMode >= NET3G)
		{
			s8RetValue += -1;
		}
#endif
		if((pDataPtr->Netmask[0] == 0 && pDataPtr->Netmask[1] == 0 && pDataPtr->Netmask[2] == 0 &&
			pDataPtr->Netmask[3] == 0) || (pDataPtr->IPAddr[0] == 0 && pDataPtr->IPAddr[1] == 0 &&
			pDataPtr->IPAddr[2] == 0 && pDataPtr->IPAddr[3] == 0) || (pDataPtr->Netmask[0] == 255 && pDataPtr->Netmask[1] == 255 && pDataPtr->Netmask[2] == 255 &&
			pDataPtr->Netmask[3] == 255))
		{
			s8RetValue += -1;
		}
		if(pDataPtr->ClientPort >= 0xffff || pDataPtr->ClientPort <= 0)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->WebPort >= 0xffff || pDataPtr->WebPort <= 0)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->UseUPNP > 1)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->UPnP_TMEnable > 1)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->u8UPnPAuto > 1)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->u16ClientPortEx == 0xffff)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->u16WebPortEx == 0xffff)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->u16httpsPortEx == 0xffff)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->u16RtspPortEx == 0xffff)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->VideoPwdTransfer > MaxSwitch)
		{
			s8RetValue += -1;
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckNet3GPara(Net3GParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(strlen(pDataPtr->Apn) >= sizeof(pDataPtr->Apn))
		{
			rs_memset_s(pDataPtr->Apn, sizeof(pDataPtr->Apn), 0, sizeof(pDataPtr->Apn));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->DataServer) >= sizeof(pDataPtr->DataServer))
		{
			rs_memset_s(pDataPtr->DataServer, sizeof(pDataPtr->DataServer), 0, sizeof(pDataPtr->DataServer));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->UserName) >= sizeof(pDataPtr->UserName))
		{
			rs_memset_s(pDataPtr->UserName, sizeof(pDataPtr->UserName), 0, sizeof(pDataPtr->UserName));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Password) >= sizeof(pDataPtr->Password))
		{
			rs_memset_s(pDataPtr->Password, sizeof(pDataPtr->Password), 0, sizeof(pDataPtr->Password));
			s8RetValue += -1;
		}
		if(pDataPtr->NetworkType > 10)  
		{
			pDataPtr->NetworkType = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->ConnectProcotol > 1)
		{
			pDataPtr->ConnectProcotol = 0;
			s8RetValue += -1;
		}

	}
	else
	{
		if(strlen(pDataPtr->Apn) >= sizeof(pDataPtr->Apn))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->DataServer) >= sizeof(pDataPtr->DataServer))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->UserName) >= sizeof(pDataPtr->UserName))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Password) >= sizeof(pDataPtr->Password))
		{
			s8RetValue += -1;
		}
		if(pDataPtr->NetworkType > 10)  
		{
			s8RetValue += -1;
		}
		if(pDataPtr->ConnectProcotol > 1)
		{
			s8RetValue += -1;
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckNetWifiPara(WifiParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(pDataPtr->WifiSwitch >= SWITCH_INVALID)
		{
			pDataPtr->WifiSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->SSID) >= sizeof(pDataPtr->SSID))
		{
			rs_memset_s(pDataPtr->SSID, sizeof(pDataPtr->SSID), 0, sizeof(pDataPtr->SSID));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Pwd) >= sizeof(pDataPtr->Pwd))
		{
			rs_memset_s(pDataPtr->Pwd, sizeof(pDataPtr->Pwd), 0, sizeof(pDataPtr->Pwd));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Ip) >= sizeof(pDataPtr->Ip))
		{
			rs_memset_s(pDataPtr->Ip, sizeof(pDataPtr->Ip), 0, sizeof(pDataPtr->Ip));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Gateway) > sizeof(pDataPtr->Gateway))
		{
			rs_memset_s(pDataPtr->Gateway, sizeof(pDataPtr->Gateway), 0, sizeof(pDataPtr->Gateway));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Netmask) > sizeof(pDataPtr->Netmask))
		{
			rs_memset_s(pDataPtr->Netmask, sizeof(pDataPtr->Netmask), 0, sizeof(pDataPtr->Netmask));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Dns) > sizeof(pDataPtr->Dns))
		{
			rs_memset_s(pDataPtr->Dns, sizeof(pDataPtr->Dns), 0, sizeof(pDataPtr->Dns));
			s8RetValue += -1;
		}
		if(pDataPtr->EncryptType > 4)
		{
			pDataPtr->EncryptType = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->AuthMode > 4)
		{
			pDataPtr->AuthMode = 0;
			s8RetValue += -1;
		}

		for(RS_S32 i = 0; i < 5; i++)
		{
			if(strlen(pDataPtr->SSIDRecord[i].SSID) >= sizeof(pDataPtr->SSIDRecord[i].SSID))
			{
				rs_memset_s(pDataPtr->SSIDRecord[i].SSID, sizeof(pDataPtr->SSIDRecord[i].SSID), 0, sizeof(pDataPtr->SSIDRecord[i].SSID));
				s8RetValue += -1;
			}
			if(strlen(pDataPtr->SSIDRecord[i].Protocol) >= sizeof(pDataPtr->SSIDRecord[i].Protocol))
			{
				rs_memset_s(pDataPtr->SSIDRecord[i].Protocol, sizeof(pDataPtr->SSIDRecord[i].Protocol), 0, sizeof(pDataPtr->SSIDRecord[i].Protocol));
				s8RetValue += -1;
			}
			if(strlen(pDataPtr->SSIDRecord[i].MacAddr) > sizeof(pDataPtr->SSIDRecord[i].MacAddr))
			{
				rs_memset_s(pDataPtr->SSIDRecord[i].MacAddr, sizeof(pDataPtr->SSIDRecord[i].MacAddr), 0, sizeof(pDataPtr->SSIDRecord[i].MacAddr));
				s8RetValue += -1;
			}
			if(pDataPtr->SSIDRecord[i].EncryptType > 4)
			{
				pDataPtr->SSIDRecord[i].EncryptType = 0;
				s8RetValue += -1;
			}
			if(pDataPtr->SSIDRecord[i].AuthMode > 4)
			{
				pDataPtr->SSIDRecord[i].AuthMode = 0;
				s8RetValue += -1;
			}
			if(pDataPtr->SSIDRecord[i].SignalQuality > 5)
			{
				pDataPtr->SSIDRecord[i].EncryptType = 0;
				s8RetValue += -1;
			}
		}
	}
	else
	{
		if(pDataPtr->WifiSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->SSID) >= sizeof(pDataPtr->SSID))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Pwd) >= sizeof(pDataPtr->Pwd))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Ip) >= sizeof(pDataPtr->Ip))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Gateway) > sizeof(pDataPtr->Gateway))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Netmask) > sizeof(pDataPtr->Netmask))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Dns) > sizeof(pDataPtr->Dns))
		{
			s8RetValue += -1;
		}
		if(pDataPtr->EncryptType > 4)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->AuthMode > 4)
		{
			s8RetValue += -1;
		}

		for(RS_S32 i = 0;i < 5;i++)
		{
			if(strlen(pDataPtr->SSIDRecord[i].SSID) >= sizeof(pDataPtr->SSIDRecord[i].SSID))
			{
				s8RetValue += -1;
				break;
			}
			if(strlen(pDataPtr->SSIDRecord[i].Protocol) >= sizeof(pDataPtr->SSIDRecord[i].Protocol))
			{
				s8RetValue += -1;
				break;
			}
			if(strlen(pDataPtr->SSIDRecord[i].MacAddr) > sizeof(pDataPtr->SSIDRecord[i].MacAddr))
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr->SSIDRecord[i].EncryptType > 4)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr->SSIDRecord[i].AuthMode > 4)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr->SSIDRecord[i].SignalQuality > 5)
			{
				s8RetValue += -1;
				break;
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckNetPlatformPara(PlatformParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(pDataPtr->PlatformSwitch >= SWITCH_INVALID)
		{
			pDataPtr->PlatformSwitch = SWITCH_ON;
			s8RetValue += -1;
		}
		if (strlen(pDataPtr->PuID) >= sizeof(pDataPtr->PuID))
		{
			rs_strcpy_s(pDataPtr->PuID, sizeof(pDataPtr->PuID), "1003000000000000000000000000");
			s8RetValue += -1;
		}
		if (strlen(pDataPtr->PlatformIPAddr) >= sizeof(pDataPtr->PlatformIPAddr))
		{
			rs_strcpy_s(pDataPtr->PlatformIPAddr, sizeof(pDataPtr->PlatformIPAddr), "");
			s8RetValue += -1;
		}
		if(pDataPtr->PlatformPort == 0xffff || pDataPtr->PlatformPort == 0)
		{
			pDataPtr->PlatformPort = 9005;
			s8RetValue += -1;
		}
		if(pDataPtr->PlatformSelect > 2)
		{
			pDataPtr->PlatformSelect = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->MediaConType > 1)
		{
			pDataPtr->MediaConType = 0;
			s8RetValue += -1;
		}
	}
	else
	{
		if (strlen(pDataPtr->PuID) >= sizeof(pDataPtr->PuID))
		{
			s8RetValue += -1;
		}
		if (strlen(pDataPtr->PlatformIPAddr) >= sizeof(pDataPtr->PlatformIPAddr))
		{
			s8RetValue += -1;
		}
		if(pDataPtr->PlatformPort == 0xffff || pDataPtr->PlatformPort == 0)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->PlatformSelect > 2)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->PlatformSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->MediaConType > 1)
		{
			s8RetValue += -1;
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckNetMobilePara(MobileParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(strlen(pDataPtr->UserName) >= sizeof(pDataPtr->UserName))
		{
			rs_memset_s(pDataPtr->UserName, sizeof(pDataPtr->UserName), 0, sizeof(pDataPtr->UserName));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->UserPwd) >= sizeof(pDataPtr->UserPwd))
		{
			rs_memset_s(pDataPtr->UserPwd, sizeof(pDataPtr->UserPwd), 0, sizeof(pDataPtr->UserPwd));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->IPAddr) >= sizeof(pDataPtr->IPAddr))
		{
			rs_memset_s(pDataPtr->IPAddr, sizeof(pDataPtr->IPAddr), 0, sizeof(pDataPtr->IPAddr));
			s8RetValue += -1;
		}

		if(pDataPtr->NetType > 3)
		{
			pDataPtr->NetType = 3;
			s8RetValue += -1;
		}
	}
	else
	{
		if(strlen(pDataPtr->UserName) >= sizeof(pDataPtr->UserName))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->UserPwd) >= sizeof(pDataPtr->UserPwd))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->IPAddr) >= sizeof(pDataPtr->IPAddr))
		{
			s8RetValue += -1;
		}
		if(pDataPtr->NetType > 3)
		{
			s8RetValue += -1;
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckNetNewEmailPara(NewEmailParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(pDataPtr->EmailSwitch >= SWITCH_INVALID)
		{
			pDataPtr->EmailSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->SMTP) >= sizeof(pDataPtr->SMTP))
		{
			rs_memset_s(pDataPtr->SMTP, sizeof(pDataPtr->SMTP), 0, sizeof(pDataPtr->SMTP));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->From) >= sizeof(pDataPtr->From))
		{
			rs_memset_s(pDataPtr->From, sizeof(pDataPtr->From), 0, sizeof(pDataPtr->From));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Password) >= sizeof(pDataPtr->Password))
		{
			rs_memset_s(pDataPtr->Password, sizeof(pDataPtr->Password), 0, sizeof(pDataPtr->Password));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->To[0]) >= sizeof(pDataPtr->To[0]))
		{
			rs_memset_s(pDataPtr->To[0], sizeof(pDataPtr->To[0]), 0, sizeof(pDataPtr->To[0]));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->To[1]) >= sizeof(pDataPtr->To[1]))
		{
			rs_memset_s(pDataPtr->To[1], sizeof(pDataPtr->To[1]), 0, sizeof(pDataPtr->To[1]));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->To[2]) >= sizeof(pDataPtr->To[2]))
		{
			rs_memset_s(pDataPtr->To[2], sizeof(pDataPtr->To[2]), 0, sizeof(pDataPtr->To[2]));
			s8RetValue += -1;
		}
		if(pDataPtr->Port == 0xffff || pDataPtr->Port == 0)
		{
			pDataPtr->Port = 25;
			s8RetValue += -1;
		}
		if(pDataPtr->SSLSwitch >= 4)
		{
			pDataPtr->SSLSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(pDataPtr->Intervaltime > 3)
		{
			pDataPtr->Intervaltime = 1;
			s8RetValue += -1;
		}
	}
	else
	{
		if(pDataPtr->EmailSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->SMTP) >= sizeof(pDataPtr->SMTP))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->From) >= sizeof(pDataPtr->From))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Password) >= sizeof(pDataPtr->Password))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->To[0]) >= sizeof(pDataPtr->To[0]))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->To[1]) >= sizeof(pDataPtr->To[1]))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->To[2]) >= sizeof(pDataPtr->To[2]))
		{
			s8RetValue += -1;
		}
		if(pDataPtr->Port == 0xffff || pDataPtr->Port == 0)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->SSLSwitch >= 4)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->Intervaltime > 3)
		{
			s8RetValue += -1;
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckNetEmailPara(EmailParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}
	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(pDataPtr->EmailSwitch >= SWITCH_INVALID)
		{
			pDataPtr->EmailSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->SMTP) >= sizeof(pDataPtr->SMTP))
		{
			rs_memset_s(pDataPtr->SMTP, sizeof(pDataPtr->SMTP), 0, sizeof(pDataPtr->SMTP));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->From) >= sizeof(pDataPtr->From))
		{
			rs_memset_s(pDataPtr->From, sizeof(pDataPtr->From), 0, sizeof(pDataPtr->From));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Password) >= sizeof(pDataPtr->Password))
		{
			rs_memset_s(pDataPtr->Password, sizeof(pDataPtr->Password), 0, sizeof(pDataPtr->Password));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->To[0]) >= sizeof(pDataPtr->To[0]))
		{
			rs_memset_s(pDataPtr->To[0], sizeof(pDataPtr->To[0]), 0, sizeof(pDataPtr->To[0]));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->To[1]) >= sizeof(pDataPtr->To[1]))
		{
			rs_memset_s(pDataPtr->To[1], sizeof(pDataPtr->To[1]), 0, sizeof(pDataPtr->To[1]));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->To[2]) >= sizeof(pDataPtr->To[2]))
		{
			rs_memset_s(pDataPtr->To[2], sizeof(pDataPtr->To[2]), 0, sizeof(pDataPtr->To[2]));
			s8RetValue += -1;
		}
		if(pDataPtr->Port == 0xffff || pDataPtr->Port == 0)
		{
			pDataPtr->Port = 25;
			s8RetValue += -1;
		}
		if(pDataPtr->SSLSwitch >= 4)
		{
			pDataPtr->SSLSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(pDataPtr->Intervaltime > 3)
		{
			pDataPtr->Intervaltime = 1;
			s8RetValue += -1;
		}
	}
	else
	{
		if(pDataPtr->EmailSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->SMTP) >= sizeof(pDataPtr->SMTP))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->From) >= sizeof(pDataPtr->From))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Password) >= sizeof(pDataPtr->Password))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->To[0]) >= sizeof(pDataPtr->To[0]))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->To[1]) >= sizeof(pDataPtr->To[1]))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->To[2]) >= sizeof(pDataPtr->To[2]))
		{
			s8RetValue += -1;
		}
		if(pDataPtr->Port == 0xffff || pDataPtr->Port == 0)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->SSLSwitch >= 4)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->Intervaltime > 3)
		{
			s8RetValue += -1;
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckNetDdnsPara(DdnsParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(strlen(pDataPtr->HostName) >= sizeof(pDataPtr->HostName))
		{
			rs_memset_s(pDataPtr->HostName, sizeof(pDataPtr->HostName), 0, sizeof(pDataPtr->HostName));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->ServerAddr) >= sizeof(pDataPtr->ServerAddr))
		{
			rs_memset_s(pDataPtr->ServerAddr, sizeof(pDataPtr->ServerAddr), 0, sizeof(pDataPtr->ServerAddr));

			s8RetValue += -1;
		}
		if(strlen(pDataPtr->UserName) >= sizeof(pDataPtr->UserName))
		{
			rs_memset_s(pDataPtr->UserName,sizeof(pDataPtr->UserName), 0 ,sizeof(pDataPtr->UserName));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Password) >= sizeof(pDataPtr->Password))
		{
			rs_memset_s(pDataPtr->Password, sizeof(pDataPtr->Password), 0, sizeof(pDataPtr->Password));
			s8RetValue += -1;
		}
		if(pDataPtr->DDNSUseFlag == 0&&pDataPtr->extendDDNS==0)
		{
			pDataPtr->DDNSUseFlag |= (0x01 << NO_IP);
			s8RetValue= -1;
		}
		if(pDataPtr->DdnsSwitch >= SWITCH_INVALID)
		{
			pDataPtr->DdnsSwitch = SWITCH_OFF;
			s8RetValue= -1;
		}
	}
	else
	{
		if(strlen(pDataPtr->HostName) >= sizeof(pDataPtr->HostName))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->ServerAddr) >= sizeof(pDataPtr->ServerAddr))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->UserName) >= sizeof(pDataPtr->UserName))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Password) >= sizeof(pDataPtr->Password))
		{
			s8RetValue += -1;
		}
		if(pDataPtr->DDNSUseFlag == 0&&pDataPtr->extendDDNS==0)
		{
			s8RetValue= -1;
		}
		if(pDataPtr->DdnsSwitch >= SWITCH_INVALID)
		{
			s8RetValue= -1;
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckNetRtspPara(RtspParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;

	if(bModify)
	{
		if(pDataPtr->RtspSwitch >= SWITCH_INVALID)
		{
			pDataPtr->RtspSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->RtspUserName) >= sizeof(pDataPtr->RtspUserName) || pDataPtr->RtspUserName[0] == '\0')
		{
			rs_strcpy_s(pDataPtr->RtspUserName, sizeof(pDataPtr->RtspUserName), USER_CONFIG);
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->RtspPassword) >= sizeof(pDataPtr->RtspPassword))
		{
			rs_strcpy_s(pDataPtr->RtspPassword, sizeof(pDataPtr->RtspPassword), USER_CONFIG);
			s8RetValue += -1;
		}
		if((pDataPtr->RtspPort == 0xffff) || (pDataPtr->RtspPort == 0))
		{
			pDataPtr->RtspPort = 554;
			s8RetValue += -1;
		}
		if(pDataPtr->CheckFlag > 1)
		{
			pDataPtr->CheckFlag = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->AnonymousLogin > 1)
		{
			pDataPtr->AnonymousLogin = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->IPEYEEnable> 1)
		{
			pDataPtr->IPEYEEnable =  0;
			s8RetValue += -1;
		}
		if(pDataPtr->RTSPAuthType > 2)
		{
			pDataPtr->RTSPAuthType = 0;
			s8RetValue += -1;
		}
	}
	else
	{
		if(pDataPtr->RtspSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->RtspUserName) >= sizeof(pDataPtr->RtspUserName) || pDataPtr->RtspUserName[0] == '\0')
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->RtspPassword) >= sizeof(pDataPtr->RtspPassword))
		{
			s8RetValue += -1;
		}
		if((pDataPtr->RtspPort == 0xffff) || (pDataPtr->RtspPort == 0))
		{
			s8RetValue += -1;
		}
		if(pDataPtr->CheckFlag > 1)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->AnonymousLogin > 1)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->IPEYEEnable> 1)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->RTSPAuthType > 2)
		{
			s8RetValue += -1;
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckNetNewFtpPara(NewFtpParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(pDataPtr->FtpSwitch >= SWITCH_INVALID)
		{
			pDataPtr->FtpSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FtpServer) >= sizeof(pDataPtr->FtpServer))
		{
			rs_memset_s(pDataPtr->FtpServer, sizeof(pDataPtr->FtpServer), 0, sizeof(pDataPtr->FtpServer));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FtpLoginName) >= sizeof(pDataPtr->FtpLoginName))
		{
			rs_memset_s(pDataPtr->FtpLoginName, sizeof(pDataPtr->FtpLoginName), 0, sizeof(pDataPtr->FtpLoginName));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FtpLoginPwd) >= sizeof(pDataPtr->FtpLoginPwd))
		{
			rs_memset_s(pDataPtr->FtpLoginPwd, sizeof(pDataPtr->FtpLoginPwd), 0, sizeof(pDataPtr->FtpLoginPwd));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FilePath) >= sizeof(pDataPtr->FilePath))
		{
			rs_memset_s(pDataPtr->FilePath, sizeof(pDataPtr->FilePath), 0, sizeof(pDataPtr->FilePath));
			s8RetValue += -1;
		}
		if(pDataPtr->FtpPort == 0xffff || pDataPtr->FtpPort == 0)
		{
			pDataPtr->FtpPort = 21;
			s8RetValue += -1;
		}
		if(pDataPtr->RecType > 3)
		{
			pDataPtr->RecType = 1;
			s8RetValue += -1;
		}
		if(pDataPtr->VideoStreamType > 1)
		{
			pDataPtr->RecType = 0;
			s8RetValue += -1;
		}
	}
	else
	{
		if(pDataPtr->FtpSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FtpServer) >= sizeof(pDataPtr->FtpServer))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FtpLoginName) >= sizeof(pDataPtr->FtpLoginName))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FtpLoginPwd) >= sizeof(pDataPtr->FtpLoginPwd))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FilePath) >= sizeof(pDataPtr->FilePath))
		{
			s8RetValue += -1;
		}
		if(pDataPtr->FtpPort == 0xffff || pDataPtr->FtpPort == 0)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->RecType > 3)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->VideoStreamType > 1)
		{
			s8RetValue += -1;
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckNetFtpPara(FtpParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(pDataPtr->FtpSwitch >= SWITCH_INVALID)
		{
			pDataPtr->FtpSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FtpIpAddr) >= sizeof(pDataPtr->FtpIpAddr))
		{
			rs_memset_s(pDataPtr->FtpIpAddr, sizeof(pDataPtr->FtpIpAddr), 0, sizeof(pDataPtr->FtpIpAddr));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FtpLoginName) >= sizeof(pDataPtr->FtpLoginName))
		{
			rs_memset_s(pDataPtr->FtpLoginName, sizeof(pDataPtr->FtpLoginName), 0, sizeof(pDataPtr->FtpLoginName));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FtpLoginPwd) >= sizeof(pDataPtr->FtpLoginPwd))
		{
			rs_memset_s(pDataPtr->FtpLoginPwd, sizeof(pDataPtr->FtpLoginPwd), 0, sizeof(pDataPtr->FtpLoginPwd));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FilePath) >= sizeof(pDataPtr->FilePath))
		{
			rs_memset_s(pDataPtr->FilePath, sizeof(pDataPtr->FilePath), 0, sizeof(pDataPtr->FilePath));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FtpServer) >= sizeof(pDataPtr->FtpServer))
		{
			rs_memset_s(pDataPtr->FtpServer, sizeof(pDataPtr->FtpServer), 0, sizeof(pDataPtr->FtpServer));
			s8RetValue += -1;
		}
		if(pDataPtr->FtpPort == 0xffff || pDataPtr->FtpPort == 0)
		{
			pDataPtr->FtpPort = 21;
			s8RetValue += -1;
		}
		if(pDataPtr->RecType > 3)
		{
			pDataPtr->RecType = 1;
			s8RetValue += -1;
		}
	}
	else
	{
		if(pDataPtr->FtpSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FtpIpAddr) >= sizeof(pDataPtr->FtpIpAddr))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FtpLoginName) >= sizeof(pDataPtr->FtpLoginName))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FtpLoginPwd) >= sizeof(pDataPtr->FtpLoginPwd))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FilePath) >= sizeof(pDataPtr->FilePath))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FtpServer) >= sizeof(pDataPtr->FtpServer))
		{
			s8RetValue += -1;
		}
		if(pDataPtr->FtpPort == 0xffff || pDataPtr->FtpPort == 0)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->RecType > 3)
		{
			s8RetValue += -1;
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckNetCloudPara(CloudStorageParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(pDataPtr->CloudSwitch >= SWITCH_INVALID)
		{

			pDataPtr->CloudSwitch = SWITCH_OFF;

			s8RetValue += -1;
		}
		for(RS_S32 i = 0; i < 3; i++)
		{
			if(strlen(pDataPtr->Key[i]) >= sizeof(pDataPtr->Key[i]))
			{
				rs_memset_s(pDataPtr->Key[i], sizeof(pDataPtr->Key[i]), 0, sizeof(pDataPtr->Key[i]));
				s8RetValue += -1;
			}
			if(strlen(pDataPtr->Secret[i]) >= sizeof(pDataPtr->Secret[i]))
			{
				rs_memset_s(pDataPtr->Secret[i],sizeof(pDataPtr->Secret[i]),0,sizeof(pDataPtr->Secret[i]));
				s8RetValue += -1;
			}
		}
		if(strlen(pDataPtr->DirName) >= sizeof(pDataPtr->DirName))
		{
			rs_memset_s(pDataPtr->DirName, sizeof(pDataPtr->DirName), 0, sizeof(pDataPtr->DirName));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FTPPATH) >= sizeof(pDataPtr->FTPPATH))
		{
			rs_memset_s(pDataPtr->FTPPATH ,sizeof(pDataPtr->FTPPATH), 0 ,sizeof(pDataPtr->FTPPATH));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->CloudVer) > sizeof(pDataPtr->CloudVer))
		{
			rs_memset_s(pDataPtr->CloudVer,sizeof(pDataPtr->CloudVer), 0 ,sizeof(pDataPtr->CloudVer));
			s8RetValue += -1;
		}
		if(pDataPtr->CloudType > 1)
		{

			pDataPtr->CloudType = 0;

			s8RetValue += -1;
		}
		if(pDataPtr->TimeTrigger > 1)
		{
			pDataPtr->TimeTrigger = 0;
			s8RetValue += -1;
		}
		s8RetValue += CheckNetNewEmailPara(&pDataPtr->CloudEmail,bModify);
		s8RetValue += CheckNetNewFtpPara(&pDataPtr->CloudFtp,bModify);
	}
	else
	{
		if(pDataPtr->CloudSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		for(RS_S32 i = 0; i < 3; i++)
		{
			if(strlen(pDataPtr->Key[i]) >= sizeof(pDataPtr->Key[i]))
			{
				s8RetValue += -1;
				break;
			}
			if(strlen(pDataPtr->Secret[i]) >= sizeof(pDataPtr->Secret[i]))
			{
				s8RetValue += -1;
				break;
			}
		}
		if(strlen(pDataPtr->DirName) >= sizeof(pDataPtr->DirName))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FTPPATH) >= sizeof(pDataPtr->FTPPATH))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->CloudVer) > sizeof(pDataPtr->CloudVer))
		{
			s8RetValue += -1;
		}
		if(pDataPtr->CloudType > 1)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->TimeTrigger > 1)
		{
			s8RetValue += -1;
		}
		s8RetValue += CheckNetNewEmailPara(&pDataPtr->CloudEmail,bModify);
		s8RetValue += CheckNetNewFtpPara(&pDataPtr->CloudFtp,bModify);
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckNetP2PPara(P2PParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(strlen(pDataPtr->Uid) >= sizeof(pDataPtr->Uid))
		{
			rs_memset_s(pDataPtr->Uid, sizeof(pDataPtr->Uid), 0, sizeof(pDataPtr->Uid));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->UserName) >= sizeof(pDataPtr->UserName))
		{
			rs_memset_s(pDataPtr->UserName, sizeof(pDataPtr->UserName), 0, sizeof(pDataPtr->UserName));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Password) >= sizeof(pDataPtr->Password))
		{
			rs_memset_s(pDataPtr->Password, sizeof(pDataPtr->Password), 0, sizeof(pDataPtr->Password));
			s8RetValue += -1;
		}
		if(pDataPtr->P2PState > 1)
		{
			pDataPtr->P2PState = 0;
			s8RetValue += -1;
		}
	}
	else
	{
		if(strlen(pDataPtr->Uid) >= sizeof(pDataPtr->Uid))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->UserName) >= sizeof(pDataPtr->UserName))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Password) >= sizeof(pDataPtr->Password))
		{
			s8RetValue += -1;
		}
		if(pDataPtr->P2PState > 1)
		{
			s8RetValue += -1;
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckNetFtpUpgradePara(FtpUpgradeParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(pDataPtr->FtpUpgradeSwitch >= SWITCH_INVALID)
		{
			pDataPtr->FtpUpgradeSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FtpAddr) >= sizeof(pDataPtr->FtpAddr))
		{
			rs_memset_s(pDataPtr->FtpAddr, sizeof(pDataPtr->FtpAddr), 0, sizeof(pDataPtr->FtpAddr));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->UserName) >= sizeof(pDataPtr->UserName))
		{
			rs_memset_s(pDataPtr->UserName, sizeof(pDataPtr->UserName), 0, sizeof(pDataPtr->UserName));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->UserPwd) >= sizeof(pDataPtr->UserPwd))
		{
			rs_memset_s(pDataPtr->UserPwd, sizeof(pDataPtr->UserPwd), 0, sizeof(pDataPtr->UserPwd));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FtpPath) >= sizeof(pDataPtr->FtpPath))
		{
			rs_memset_s(pDataPtr->FtpPath, sizeof(pDataPtr->FtpPath), 0, sizeof(pDataPtr->FtpPath));
			s8RetValue += -1;
		}

		if((pDataPtr->FtpPort == 0xffff) || (pDataPtr->FtpPort == 0))
		{
			pDataPtr->FtpPort = 21;
			s8RetValue += -1;
		}
		if(pDataPtr->FtpUpgradeTips > 1)
		{
			pDataPtr->FtpUpgradeTips = 1;
			s8RetValue += -1;
		}
	}
	else
	{
		if(pDataPtr->FtpUpgradeSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FtpAddr) >= sizeof(pDataPtr->FtpAddr))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->UserName) >= sizeof(pDataPtr->UserName))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->UserPwd) >= sizeof(pDataPtr->UserPwd))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->FtpPath) >= sizeof(pDataPtr->FtpPath))
		{
			s8RetValue += -1;
		}

		if((pDataPtr->FtpPort == 0xffff) || (pDataPtr->FtpPort == 0))
		{
			s8RetValue += -1;
		}
		if(pDataPtr->FtpUpgradeTips > 1)
		{
			s8RetValue += -1;
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckSnmpPara(SnmpParamOld_t *pDataPtr, RS_BOOL bModify)
{
	return 0;
}

RS_S8 CheckNetPushPara(PushInfoParamOld_t *pDataPtr, RS_BOOL bModify)
{
	return 0;
}

RS_S8 CheckNetIpv6Para(Ipv6settingOld_t *pDataPtr, RS_BOOL bModify)
{
	return 0;

	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(strlen(pDataPtr->Local_ipv6_addr)<strlen("0::0:0:0:0/0"))
		{
			rs_strcpy_s(pDataPtr->Local_ipv6_addr, sizeof(pDataPtr->Local_ipv6_addr), "fe80::223:63ff:fe0a:901b");
			////rs_memset_s(pDataPtr->Local_ipv6_addr, 0, sizeof(pDataPtr->Local_ipv6_addr));
			s8RetValue += -1;
		}
		if(pDataPtr->prefixlen < 0)
		{
			pDataPtr->prefixlen = 64;
			s8RetValue += -1;
		}
	}
	else
	{
		if(strlen(pDataPtr->Local_ipv6_addr)<strlen("0::0:0:0:0/0"))
		{
			s8RetValue += -1;
		}
		if(pDataPtr->prefixlen < 0)
		{
			s8RetValue += -1;
		}
	}

	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckEplateformPara(Eplateform_info_Old_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(strlen(pDataPtr->device_name) >= sizeof(pDataPtr->device_name))
		{
			rs_memset_s(pDataPtr->device_name, sizeof(pDataPtr->device_name), 0, sizeof(pDataPtr->device_name));
			s8RetValue += -1;
		}
		if( pDataPtr->device_ip[0] == 0 && pDataPtr->device_ip[1] == 0 && \
			pDataPtr->device_ip[2] == 0 && pDataPtr->device_ip[3] == 0)
		{
			pDataPtr->device_ip[0] = 192;
			pDataPtr->device_ip[1] = 168;
			pDataPtr->device_ip[2] = 1;
			pDataPtr->device_ip[3] = 168;
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->passwd) >= sizeof(pDataPtr->passwd))
		{
			rs_memset_s(pDataPtr->passwd, sizeof(pDataPtr->passwd), 0, sizeof(pDataPtr->passwd));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->device_id) >= sizeof(pDataPtr->device_id))
		{
			rs_memset_s(pDataPtr->device_id, sizeof(pDataPtr->device_id), 0, sizeof(pDataPtr->device_id));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->channel_id[0]) >= sizeof(pDataPtr->channel_id[0]))
		{
			rs_memset_s(pDataPtr->channel_id[0], sizeof(pDataPtr->channel_id[0]), 0, sizeof(pDataPtr->channel_id[0]));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->channel_id[1]) >= sizeof(pDataPtr->channel_id[1]))
		{
			rs_memset_s(pDataPtr->channel_id[1], sizeof(pDataPtr->channel_id[1]), 0, sizeof(pDataPtr->channel_id[1]));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->channel_id[2]) >= sizeof(pDataPtr->channel_id[2]))
		{
			rs_memset_s(pDataPtr->channel_id[2], sizeof(pDataPtr->channel_id[2]), 0, sizeof(pDataPtr->channel_id[2]));
			s8RetValue += -1;
		}
		if( pDataPtr->platform_ip[0] == 0 && pDataPtr->platform_ip[1] == 0 && \
			pDataPtr->platform_ip[2] == 0 && pDataPtr->platform_ip[3] == 0)
		{
			pDataPtr->platform_ip[0] = 172;
			pDataPtr->platform_ip[1] = 16;
			pDataPtr->platform_ip[2] = 12;
			pDataPtr->platform_ip[3] = 125;
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->platform_id) >= sizeof(pDataPtr->platform_id))
		{
			rs_memset_s(pDataPtr->platform_id, sizeof(pDataPtr->platform_id), 0, sizeof(pDataPtr->platform_id));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->scenes_id) >= sizeof(pDataPtr->scenes_id))
		{
			rs_memset_s(pDataPtr->scenes_id, sizeof(pDataPtr->scenes_id), 0, sizeof(pDataPtr->scenes_id));
			s8RetValue += -1;
		}
		if(pDataPtr->sip_port == 0xffff || pDataPtr->sip_port == 0)
		{
			pDataPtr->sip_port = 7513;
			s8RetValue += -1;
		}
		if(pDataPtr->rtsp_port == 0xffff || pDataPtr->rtsp_port == 0)
		{
			pDataPtr->rtsp_port = 554;
			s8RetValue += -1;
		}
		if(pDataPtr->expire < 0 || pDataPtr->expire > 120)
		{
			pDataPtr->expire = 30;
			s8RetValue += -1;
		}
		if(pDataPtr->remotePort == 0xffff || pDataPtr->remotePort == 0)
		{
			pDataPtr->remotePort = 5060;
			s8RetValue += -1;
		}
	}
	else
	{
		if(strlen(pDataPtr->device_name) >= sizeof(pDataPtr->device_name))
		{
			s8RetValue += -1;
		}
		if( pDataPtr->device_ip[0] == 0 && pDataPtr->device_ip[1] == 0 && \
			pDataPtr->device_ip[2] == 0 && pDataPtr->device_ip[3] == 0)
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->passwd) >= sizeof(pDataPtr->passwd))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->device_id) >= sizeof(pDataPtr->device_id))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->channel_id[0]) >= sizeof(pDataPtr->channel_id[0]))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->channel_id[1]) >= sizeof(pDataPtr->channel_id[1]))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->channel_id[2]) >= sizeof(pDataPtr->channel_id[2]))
		{
			s8RetValue += -1;
		}
		if( pDataPtr->platform_ip[0] == 0 && pDataPtr->platform_ip[1] == 0 && \
			pDataPtr->platform_ip[2] == 0 && pDataPtr->platform_ip[3] == 0)
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->platform_id) >= sizeof(pDataPtr->platform_id))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->scenes_id) >= sizeof(pDataPtr->scenes_id))
		{
			s8RetValue += -1;
		}
		if(pDataPtr->sip_port == 0xffff || pDataPtr->sip_port == 0)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->rtsp_port == 0xffff || pDataPtr->rtsp_port == 0)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->expire < 0 || pDataPtr->expire > 120)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->remotePort == 0xffff || pDataPtr->remotePort == 0)
		{
			s8RetValue += -1;
		}

	}

	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckNetOnvifPara(OnvifParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if (bModify)
	{
		//for discoveryMode
		if (pDataPtr->DiscoveryMode.discoveryMode > 1)
		{
			pDataPtr->DiscoveryMode.discoveryMode = 0;
			s8RetValue += -1;
		}
		//for onvifScopes
		for (RS_S32 i = 0; i < ONVIF_SCOPES_MAX; i++)
		{
			if (strlen(pDataPtr->DeviceScope.onvifScopes[i]) >= sizeof(pDataPtr->DeviceScope.onvifScopes[i]))
			{
				rs_memset_s(pDataPtr->DeviceScope.onvifScopes[i], sizeof(pDataPtr->DeviceScope.onvifScopes[i]), 0, sizeof(pDataPtr->DeviceScope.onvifScopes[i]));
				s8RetValue += -1;
			}
		}

		//for OnvifRelayOutput_t
		if (pDataPtr->RelayOutput.relayMode > 1)
		{
			pDataPtr->RelayOutput.relayMode = 0;
			s8RetValue += -1;
		}
		if (pDataPtr->RelayOutput.logicalState > 1)
		{
			pDataPtr->RelayOutput.logicalState = 0;
			s8RetValue += -1;
		}
	}
	else
	{
		//for discoveryMode
		if (pDataPtr->DiscoveryMode.discoveryMode > 1)
		{
			s8RetValue += -1;
		}
		//for onvifScopes
		for (RS_S32 i = 0; i < ONVIF_SCOPES_MAX; i++)
		{
			if (strlen(pDataPtr->DeviceScope.onvifScopes[i]) >= sizeof(pDataPtr->DeviceScope.onvifScopes[i]))
			{
				s8RetValue += -1;
				break;
			}
		}
		//for OnvifRelayOutput_t
		if (pDataPtr->RelayOutput.relayMode > 1)
		{
			s8RetValue += -1;
		}
		if (pDataPtr->RelayOutput.logicalState > 1)
		{
			s8RetValue += -1;
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckNetIPfilterPara(IPFilterParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(pDataPtr->FilterSwitch >= 3)
		{
			pDataPtr->FilterSwitch = 0;
			s8RetValue += -1;
		}
		for(RS_S32 i = 0; i< MAX_IPFILTER_NUM; i++)
		{
			if(pDataPtr->FilterIPAddress[i].IPFilterEnable > 1)
			{
				pDataPtr->FilterIPAddress[i].IPFilterEnable = 0;
				s8RetValue += -1;
				break;
			}

			if((strlen(pDataPtr->FilterIPAddress[i].IPAddr) >= sizeof(pDataPtr->FilterIPAddress[i].IPAddr))||\
				(pDataPtr->FilterIPAddress[i].IPAddr[0] >= 255 || pDataPtr->FilterIPAddress[i].IPAddr[1] >= 255 || \
				pDataPtr->FilterIPAddress[i].IPAddr[2] >= 255 || pDataPtr->FilterIPAddress[i].IPAddr[3] >= 255))
			{
				rs_memset_s(pDataPtr->FilterIPAddress[i].IPAddr, sizeof(pDataPtr->FilterIPAddress[i].IPAddr), 0, sizeof(pDataPtr->FilterIPAddress[i].IPAddr));
				s8RetValue += -1;
				break;
			}
		}
	}
	else
	{
		if(pDataPtr->FilterSwitch >= 3)
		{
			s8RetValue += -1;
		}
		for(RS_S32 i = 0; i< MAX_IPFILTER_NUM; i++)
		{
			if(pDataPtr->FilterIPAddress[i].IPFilterEnable > 1)
			{
				s8RetValue += -1;
				break;
			}
			if((strlen(pDataPtr->FilterIPAddress[i].IPAddr) >= sizeof(pDataPtr->FilterIPAddress[i].IPAddr))||\
				(pDataPtr->FilterIPAddress[i].IPAddr[0] >= 255 || pDataPtr->FilterIPAddress[i].IPAddr[1] >= 255 || \
				pDataPtr->FilterIPAddress[i].IPAddr[2] >= 255 || pDataPtr->FilterIPAddress[i].IPAddr[3] >= 255))
			{
				s8RetValue += -1;
				break;
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckNetGB28181Para(GB28181ParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(pDataPtr->GB28181Switch >= SWITCH_INVALID)
		{
			pDataPtr->GB28181Switch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->DeviceId) >= sizeof(pDataPtr->DeviceId))
		{
			rs_memset_s(pDataPtr->DeviceId, sizeof(pDataPtr->DeviceId), 0, sizeof(pDataPtr->DeviceId));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->AlarmId) >= sizeof(pDataPtr->AlarmId))
		{
			rs_memset_s(pDataPtr->AlarmId, sizeof(pDataPtr->AlarmId), 0, sizeof(pDataPtr->AlarmId));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->SipSrvId) >= sizeof(pDataPtr->SipSrvId))
		{
			rs_memset_s(pDataPtr->SipSrvId, sizeof(pDataPtr->SipSrvId), 0, sizeof(pDataPtr->SipSrvId));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->SipSrvIp) >= sizeof(pDataPtr->SipSrvIp))
		{
			rs_memset_s(pDataPtr->SipSrvIp, sizeof(pDataPtr->SipSrvIp), 0, sizeof(pDataPtr->SipSrvIp));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->SipSrvPwd) >= sizeof(pDataPtr->SipSrvPwd))
		{
			rs_memset_s(pDataPtr->SipSrvPwd,sizeof(pDataPtr->SipSrvPwd),0,sizeof(pDataPtr->SipSrvPwd));
			s8RetValue += -1;
		}
		if((pDataPtr->SipSrvPort == 0xffff) || pDataPtr->SipSrvPort == 0)
		{
			pDataPtr->SipSrvPort = 20;
			s8RetValue += -1;
		}
	}
	else
	{
		if(pDataPtr->GB28181Switch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->DeviceId) >= sizeof(pDataPtr->DeviceId))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->AlarmId) >= sizeof(pDataPtr->AlarmId))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->SipSrvId) >= sizeof(pDataPtr->SipSrvId))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->SipSrvIp) >= sizeof(pDataPtr->SipSrvIp))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->SipSrvPwd) >= sizeof(pDataPtr->SipSrvPwd))
		{
			s8RetValue += -1;
		}
		if((pDataPtr->SipSrvPort == 0xffff) || pDataPtr->SipSrvPort == 0)
		{
			s8RetValue += -1;
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckAlarmIOPara(IOParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].IoAlarmSet > 2)
			{
				pDataPtr[i].IoAlarmSet = 2;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutTime > 6)
			{
				pDataPtr[i].AlarmOutTime = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordDelayTime > 254)
			{
				pDataPtr[i].RecordDelayTime = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutManager[0] == 0xff)
			{
				pDataPtr[i].AlarmOutManager[0] = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].EmailLink >= SWITCH_INVALID)
			{
				pDataPtr[i].EmailLink = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].RecordSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].FtpUploadSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].FtpUploadSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].CloudSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].CloudSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].PushSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].PushSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
		}
	}
	else
	{
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].IoAlarmSet > 2)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutTime > 6)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordDelayTime > 254)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutManager[0] == 0xff)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].EmailLink >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].FtpUploadSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].CloudSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].PushSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckAlarmMotionPara(MotionParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;

	if(bModify)
	{
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].MotionSwitch >= 3)
			{
				pDataPtr[i].MotionSwitch = SWITCH_ON;
				s8RetValue += -1;
			}
			if(pDataPtr[i].Sensitivity > 7)
			{
				pDataPtr[i].Sensitivity = 5;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutTime > 6)
			{
				pDataPtr[i].AlarmOutTime = 0;
				s8RetValue += -1;
			}
			if(pDataPtr->RecordDelayTime > 254)
			{
				pDataPtr[i].RecordDelayTime = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutManager[0] == 0xff)
			{
				pDataPtr[i].AlarmOutManager[0] = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].EmailLink >= SWITCH_INVALID)
			{
				pDataPtr[i].EmailLink = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].RecordSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].FtpUploadSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].FtpUploadSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].CloudSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].CloudSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].PushSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].PushSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].LightLinkage >= SWITCH_INVALID)
			{
				pDataPtr[i].LightLinkage =  SWITCH_ON;
				s8RetValue += -1;
			}
			if(pDataPtr[i].loudAlarmLink >= SWITCH_INVALID)
			{
				pDataPtr[i].loudAlarmLink = SWITCH_ON;
				s8RetValue += -1;
			}
			if(pDataPtr[i].SMDswitch >= SWITCH_INVALID)
			{
				pDataPtr[i].SMDswitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].MotionZoneMode == 0xff)
			{
				pDataPtr[i].MotionZoneMode = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].MotionZoneMaxRegionNum > 3)
			{
				pDataPtr[i].MotionZoneMaxRegionNum = 0;
				s8RetValue += -1;
			}
			for(RS_S32 j = 0; j < 3; j++)
			{
				for(RS_S32 n = 0; n < 4; n++)
				{
					if(pDataPtr[i].MotionZoneCoordinates[j][n] > 800)
					{
						pDataPtr[i].MotionZoneCoordinates[j][n] = 0;
						s8RetValue += -1;
					}
				}
			}
		}

	}
	else
	{
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].MotionSwitch >= 3)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].Sensitivity > 7)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutTime > 6)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordDelayTime > 254)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutManager[0] == 0xff)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].EmailLink >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->FtpUploadSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].CloudSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].PushSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].LightLinkage >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].loudAlarmLink >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].SMDswitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckAlarmPirMotionPara(MotionPirParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;

	if(bModify)
	{
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].MotionPirSwitch > SWITCH_INVALID)
			{
				pDataPtr[i].MotionPirSwitch = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].Sensitivity > 7)
			{
				pDataPtr[i].Sensitivity = 5;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutTime > 6)
			{
				pDataPtr[i].AlarmOutTime = 0;
				s8RetValue += -1;
			}
			if(pDataPtr->RecordDelayTime > 254)
			{
				pDataPtr[i].RecordDelayTime = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutManager[0] == 0xff)
			{
				pDataPtr[i].AlarmOutManager[0] = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].EmailLink >= SWITCH_INVALID)
			{
				pDataPtr[i].EmailLink = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].RecordSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].FtpUploadSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].FtpUploadSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].CloudSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].CloudSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].PushSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].PushSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].LightLinkage >= SWITCH_INVALID)
			{
				pDataPtr[i].LightLinkage =  SWITCH_ON;
				s8RetValue += -1;
			}
			if(pDataPtr[i].loudAlarmLink >= SWITCH_INVALID)
			{
				pDataPtr[i].loudAlarmLink =  SWITCH_ON;
				s8RetValue += -1;
			}
		}
	}
	else
	{
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].MotionPirSwitch > SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].Sensitivity > 7)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutTime > 6)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordDelayTime > 254)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutManager[0] == 0xff)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].EmailLink >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->FtpUploadSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].CloudSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].PushSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckSoundDetectionPara(SoundDetectionParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}
	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].AudioAlarmSwitch > SWITCH_INVALID)
			{
				pDataPtr[i].AudioAlarmSwitch = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RiseSwitch > SWITCH_INVALID)
			{
				pDataPtr[i].RiseSwitch = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RiseSensitivity > 100 || pDataPtr[i].RiseSensitivity< 1)
			{
				pDataPtr[i].RiseSensitivity = 50;
				s8RetValue += -1;
			}
			if(pDataPtr[i].DeclineSwitch> SWITCH_INVALID)
			{
				pDataPtr[i].DeclineSwitch = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].DeclineSensitivity > 100 || pDataPtr[i].DeclineSensitivity< 1)
			{
				pDataPtr[i].DeclineSensitivity = 50;
				s8RetValue += -1;
			}
			if(pDataPtr[i].SoundIntensity> 100 || pDataPtr[i].SoundIntensity< 1)
			{
				pDataPtr[i].SoundIntensity = 50;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOut > SWITCH_INVALID)
			{
				pDataPtr[i].AlarmOut = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutTime > 6)
			{
				pDataPtr[i].AlarmOutTime = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].RecordSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr->RecordDelayTime > 254)
			{
				pDataPtr[i].RecordDelayTime = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].EmailLink >= SWITCH_INVALID)
			{
				pDataPtr[i].EmailLink = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].FtpUploadSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].FtpUploadSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AudioInputEnable >= SWITCH_INVALID)
			{
				pDataPtr[i].AudioInputEnable = SWITCH_OFF;
				s8RetValue += -1;
			}
		}
	}
	else
	{
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].AudioAlarmSwitch> SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].RiseSensitivity> 100)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].DeclineSensitivity> 100)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].SoundIntensity> 100)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutTime > 6)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordDelayTime > 254)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].EmailLink >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->FtpUploadSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->AudioInputEnable >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckAlarmODPara(ODParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].ODSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].ODSwitch = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].Sensitivity > 5)
			{
				pDataPtr[i].Sensitivity = 3;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutTime > 6)
			{
				pDataPtr[i].AlarmOutTime = 0;
				s8RetValue += -1;
			}
			if(pDataPtr->RecordDelayTime > 254)
			{
				pDataPtr[i].RecordDelayTime = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutManager[0] == 0xff)
			{
				pDataPtr[i].AlarmOutManager[0] = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].EmailLink >= SWITCH_INVALID)
			{
				pDataPtr[i].EmailLink = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].RecordSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].FtpUploadSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].FtpUploadSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].CloudSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].CloudSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].PushSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].PushSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
		}
	}
	else
	{
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].ODSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].Sensitivity > 5)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutTime > 6)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordDelayTime > 254)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutManager[0] == 0xff)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].EmailLink >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->FtpUploadSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].CloudSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].PushSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}



RS_S8 CheckAlarmPEALINEPara(PerimeterLineParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].ChnSwitch > SWITCH_INVALID)
			{
				pDataPtr[i].ChnSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutTime > 6)
			{
				pDataPtr[i].AlarmOutTime = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordDelayTime > 254)
			{
				pDataPtr[i].RecordDelayTime = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutManager[0] == 0xff)
			{
				pDataPtr[i].AlarmOutManager[0] = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].EmailLink >= SWITCH_INVALID)
			{
				pDataPtr[i].EmailLink = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].RecordSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].FtpUploadSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].FtpUploadSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].CloudSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].CloudSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].PushSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].PushSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RuleSwitch > 15) 
			{
				pDataPtr[i].RuleSwitch = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RuleType > 170) 
			{
				pDataPtr[i].RuleType = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].LineTwoWay > 15) 
			{
				pDataPtr->LineTwoWay = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].Sensitive > 3) 
			{
				pDataPtr[i].Sensitive = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].Scene >= SWITCH_INVALID)
			{
				pDataPtr[i].Scene = SWITCH_OFF;
				s8RetValue += -1;
			}
		}
	}
	else
	{
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].ChnSwitch > SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].AlarmOutTime > 6)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RecordDelayTime > 254)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].AlarmOutManager[0] == 0xff)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].EmailLink >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RecordSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].FtpUploadSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].CloudSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].PushSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RuleSwitch > 15) 
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RuleType > 170) 
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].LineTwoWay > 15) 
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].Sensitive > 3) 
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].Scene >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}


RS_S8 CheckAlarmPEAPERIMETERPara(PerimeterParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].ChnSwitch > SWITCH_INVALID)
			{
				pDataPtr[i].ChnSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutTime > 6)
			{
				pDataPtr[i].AlarmOutTime = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordDelayTime > 254)
			{
				pDataPtr[i].RecordDelayTime = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutManager[0] == 0xff)
			{
				pDataPtr[i].AlarmOutManager[0] = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].EmailLink >= SWITCH_INVALID)
			{
				pDataPtr[i].EmailLink = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].RecordSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].FtpUploadSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].FtpUploadSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].CloudSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].CloudSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].PushSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].PushSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RuleSwitch > 15) 
			{
				pDataPtr[i].RuleSwitch = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RuleType > 170) 
			{
				pDataPtr[i].RuleType = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].LineTwoWay > 15) 
			{
				pDataPtr->LineTwoWay = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].Sensitive > 3) 
			{
				pDataPtr[i].Sensitive = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].Scene >= SWITCH_INVALID)
			{
				pDataPtr[i].Scene = SWITCH_OFF;
				s8RetValue += -1;
			}
		}
	}
	else
	{
		for(RS_S32 i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].ChnSwitch > SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].AlarmOutTime > 6)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RecordDelayTime > 254)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].AlarmOutManager[0] == 0xff)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].EmailLink >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RecordSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].FtpUploadSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].CloudSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].PushSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RuleSwitch > 15) 
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RuleType > 170) 
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].LineTwoWay > 15) 
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].Sensitive > 3) 
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].Scene >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckAlarmOSCPara(OscParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	RS_S32 i = 0;

	if(bModify)
	{
		for(i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].ChnSwitch > SWITCH_INVALID)
			{
				pDataPtr[i].ChnSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutTime > 4)
			{
				pDataPtr[i].AlarmOutTime = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordDelayTime > 254)
			{
				pDataPtr[i].RecordDelayTime = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutManager[0] == 0xff)
			{
				pDataPtr[i].AlarmOutManager[0] = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].EmailLink >= SWITCH_INVALID)
			{
				pDataPtr[i].EmailLink = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].RecordSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].FtpUploadSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].FtpUploadSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].CloudSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].CloudSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].PushSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].PushSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RuleSwitch > 15) 
			{
				pDataPtr[i].RuleSwitch = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RuleType > 170) 
			{
				pDataPtr[i].RuleType = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].Sensitive > 3) 
			{
				pDataPtr[i].Sensitive = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].Scene >= SWITCH_INVALID)
			{
				pDataPtr[i].Scene = SWITCH_OFF;
				s8RetValue += -1;
			}
		}
	}
	else
	{
		for(i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].ChnSwitch > SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].AlarmOutTime > 4)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RecordDelayTime > 254)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].AlarmOutManager[0] == 0xff)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].EmailLink >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RecordSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].FtpUploadSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].CloudSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].PushSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RuleSwitch > 15) 
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RuleType > 170) 
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].Sensitive > 3) 
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].Scene >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

// PD 2016.03.09
RS_S8 CheckAlarmPDPara(PDFDCCParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	RS_S32 i = 0;

	if(bModify)
	{
		for(i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].ChnSwitch > SWITCH_INVALID)
			{
				pDataPtr[i].ChnSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutTime > 4)
			{
				pDataPtr[i].AlarmOutTime = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordDelayTime > 254)
			{
				pDataPtr[i].RecordDelayTime = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutManager[0] == 0xff)
			{
				pDataPtr[i].AlarmOutManager[0] = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].EmailLink >= SWITCH_INVALID)
			{
				pDataPtr[i].EmailLink = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].RecordSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].FtpUploadSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].FtpUploadSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].CloudSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].CloudSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].PushSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].PushSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RuleSwitch > 1) 
			{
				pDataPtr[i].RuleSwitch = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RuleType > 170) 
			{
				pDataPtr[i].RuleType = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].Sensitive > 100) 
			{
				pDataPtr[i].Sensitive = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].Scene >= SWITCH_INVALID)
			{
				pDataPtr[i].Scene = SWITCH_OFF;
				s8RetValue += -1;
			}

			if(pDataPtr[i].SnapInterval > 255 || pDataPtr[i].SnapInterval < 1)
			{
				pDataPtr[i].SnapInterval = 2;
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.RollRange > 180)
			{
				pDataPtr[i].pdfd.RollRange = 30;
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.PitchRange > 180)
			{
				pDataPtr[i].pdfd.PitchRange = 30;
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.YawRange > 180)
			{
				pDataPtr[i].pdfd.YawRange = 45;
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.BlurStage > 100)
			{
				pDataPtr[i].pdfd.BlurStage = 100;
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.SnapFrameNum > 255 || pDataPtr[i].pdfd.SnapFrameNum < 1)
			{
				pDataPtr[i].pdfd.SnapFrameNum = 1;
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.SnapModel > 5)
			{
				pDataPtr[i].pdfd.SnapModel = 2;
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.MinPixel > 1080 || pDataPtr[i].pdfd.MinPixel < 32)
			{
				pDataPtr[i].pdfd.MinPixel = 64;
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.MaxPixel > 1080 || pDataPtr[i].pdfd.MaxPixel < 320 || pDataPtr[i].pdfd.MinPixel >= pDataPtr[i].pdfd.MaxPixel)
			{
				pDataPtr[i].pdfd.MaxPixel = 640;
				s8RetValue += -1;
			}
		}
	}
	else
	{
		for(i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].ChnSwitch > SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].AlarmOutTime > 4)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RecordDelayTime > 254)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].AlarmOutManager[0] == 0xff)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].EmailLink >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RecordSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].FtpUploadSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].CloudSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].PushSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RuleSwitch > 1) 
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RuleType > 170) 
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].Sensitive > 3) 
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].Scene >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].SnapInterval > 255 || pDataPtr[i].SnapInterval < 1)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.RollRange > 180)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.PitchRange > 180)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.YawRange > 180)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.BlurStage > 100)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.SnapFrameNum > 255 || pDataPtr[i].pdfd.SnapFrameNum < 1)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.SnapModel > 5)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.MinPixel > 1080 || pDataPtr[i].pdfd.MinPixel < 32)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.MaxPixel > 1080 || pDataPtr[i].pdfd.MaxPixel < 320 || pDataPtr[i].pdfd.MinPixel >= pDataPtr[i].pdfd.MaxPixel)
			{
				s8RetValue += -1;
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

// FD 2016.03.09
RS_S8 CheckAlarmFDPara(PDFDCCParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	RS_S32 i = 0;

	if(bModify)
	{
		for(i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].ChnSwitch > SWITCH_INVALID)
			{
				pDataPtr[i].ChnSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutTime > 4)
			{
				pDataPtr[i].AlarmOutTime = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordDelayTime > 254)
			{
				pDataPtr[i].RecordDelayTime = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutManager[0] == 0xff)
			{
				pDataPtr[i].AlarmOutManager[0] = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].EmailLink >= SWITCH_INVALID)
			{
				pDataPtr[i].EmailLink = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].RecordSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].FtpUploadSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].FtpUploadSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].CloudSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].CloudSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].PushSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].PushSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].FaceEnhance >= SWITCH_INVALID)
			{
				pDataPtr[i].FaceEnhance = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RuleSwitch > 1) 
			{
				pDataPtr[i].RuleSwitch = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RuleType > 170) 
			{
				pDataPtr[i].RuleType = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].Sensitive > 3) 
			{
				pDataPtr[i].Sensitive = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].Scene >= SWITCH_INVALID)
			{
				pDataPtr[i].Scene = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].SnapInterval > 255 || pDataPtr[i].SnapInterval < 1)
			{
				pDataPtr[i].SnapInterval = 2;
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.RollRange > 180)
			{
				pDataPtr[i].pdfd.RollRange = 45;
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.PitchRange > 180)
			{
				pDataPtr[i].pdfd.PitchRange = 45;
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.YawRange > 180)
			{
				pDataPtr[i].pdfd.YawRange = 45;
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.BlurStage > 100)
			{
				pDataPtr[i].pdfd.BlurStage = 100;
				s8RetValue += -1;
			}
		#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC379G__) || defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_AX620__)
			if(pDataPtr[i].pdfd.SnapFrameNum > 255 || pDataPtr[i].pdfd.SnapFrameNum < 1)
			{
				pDataPtr[i].pdfd.SnapFrameNum = 1;
				s8RetValue += -1;
			}
		#else
			if(pDataPtr[i].pdfd.SnapFrameNum > 3 || pDataPtr[i].pdfd.SnapFrameNum < 1)
			{
				pDataPtr[i].pdfd.SnapFrameNum = 1;
				s8RetValue += -1;
			}
		#endif
			if(pDataPtr[i].pdfd.SnapModel > 5)
			{
				pDataPtr[i].pdfd.SnapModel = 2;
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.MinPixel > 1080 || pDataPtr[i].pdfd.MinPixel < 32)
			{
				pDataPtr[i].pdfd.MinPixel = 64;
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.MaxPixel > 1080 || pDataPtr[i].pdfd.MaxPixel < 320 || pDataPtr[i].pdfd.MinPixel >= pDataPtr[i].pdfd.MaxPixel)
			{
				pDataPtr[i].pdfd.MaxPixel = 640;
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.FaceType > 2)
			{
				pDataPtr[i].pdfd.FaceType = 0;
				s8RetValue += -1;
			}

			
			if((pDataPtr[i].RuleLine[16].StartX == 0) && (pDataPtr[i].RuleLine[16].StartY == 0) && \
				(pDataPtr[i].RuleLine[16].EndX == 0) && (pDataPtr[i].RuleLine[16].EndY == 0))
			{
				pDataPtr[i].RuleLine[16].StartX = 322;
				pDataPtr[i].RuleLine[16].StartY = 30;
				pDataPtr[i].RuleLine[16].EndX = 322;
				pDataPtr[i].RuleLine[16].EndY = 545;

				s8RetValue += -1;
			}
		}
	}
	else
	{
		for(i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].ChnSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].AlarmOutTime > 4)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RecordDelayTime > 254)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].AlarmOutManager[0] == 0xff)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].EmailLink >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RecordSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].FtpUploadSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].CloudSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].PushSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].FaceEnhance >= SWITCH_INVALID)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].RuleSwitch > 1) 
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RuleType > 170) 
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].Sensitive > 3) 
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].Scene >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].SnapInterval > 255 || pDataPtr[i].SnapInterval < 1)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.RollRange > 180)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.PitchRange > 180)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.YawRange > 180)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.BlurStage > 100)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.SnapFrameNum > 255 || pDataPtr[i].pdfd.SnapFrameNum < 1)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.SnapModel > 5)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.MinPixel > 1080 || pDataPtr[i].pdfd.MinPixel < 32)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.MaxPixel > 1080 || pDataPtr[i].pdfd.MaxPixel < 320 || pDataPtr[i].pdfd.MinPixel >= pDataPtr[i].pdfd.MaxPixel)
			{
				s8RetValue += -1;
			}
			if(pDataPtr[i].pdfd.FaceType > 2)
			{
				s8RetValue += -1;
			}

			
			if((pDataPtr[i].RuleLine[16].StartX == 0) && (pDataPtr[i].RuleLine[16].StartY == 0) && \
				(pDataPtr[i].RuleLine[16].EndX == 0) && (pDataPtr[i].RuleLine[16].EndY == 0))
			{
				s8RetValue += -1;
			}
		}
	}

	return (s8RetValue < 0) ? -1 : 0;
}

// CC 2016.03.09
RS_S8 CheckAlarmCCPara(PDFDCCParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	RS_S32 i = 0;

	if(bModify)
	{
		for(i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].ChnSwitch > SWITCH_INVALID)
			{
				pDataPtr[i].ChnSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutTime > 4)
			{
				pDataPtr[i].AlarmOutTime = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordDelayTime > 254)
			{
				pDataPtr[i].RecordDelayTime = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].AlarmOutManager[0] == 0xff)
			{
				pDataPtr[i].AlarmOutManager[0] = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].EmailLink >= SWITCH_INVALID)
			{
				pDataPtr[i].EmailLink = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RecordSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].RecordSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].FtpUploadSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].FtpUploadSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].CloudSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].CloudSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].PushSwitch >= SWITCH_INVALID)
			{
				pDataPtr[i].PushSwitch = SWITCH_OFF;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RuleSwitch > 1) 
			{
				pDataPtr[i].RuleSwitch = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].RuleType > 170) 
			{
				pDataPtr[i].RuleType = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].Sensitive > 3) 
			{
				pDataPtr[i].Sensitive = 0;
				s8RetValue += -1;
			}
			if(pDataPtr[i].Scene >= SWITCH_INVALID)
			{
				pDataPtr[i].Scene = SWITCH_OFF;
				s8RetValue += -1;
			}
		}
	}
	else
	{
		for(i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].ChnSwitch > SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].AlarmOutTime > 4)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RecordDelayTime > 254)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].AlarmOutManager[0] == 0xff)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].EmailLink >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RecordSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].FtpUploadSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].CloudSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].PushSwitch >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RuleSwitch > 1) 
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].RuleType > 170) 
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].Sensitive > 3) 
			{
				s8RetValue += -1;
				break;
			}
			if(pDataPtr[i].Scene >= SWITCH_INVALID)
			{
				s8RetValue += -1;
				break;
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

//2020.06.02
RS_S8 CheckAlarmHEATMAPPara(HeatMapParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 ret = 0;
	RS_S32 i = 0;

	if(bModify)
	{
		for(i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].ChnSwitch > SWITCH_INVALID)
			{
				pDataPtr[i].ChnSwitch = SWITCH_OFF;
				ret += -1;
			}
			if(pDataPtr[i].RuleSwitch > 1) 
			{
				pDataPtr[i].RuleSwitch = 0;
				ret += -1;
			}
			if(pDataPtr[i].RuleType > 16843009)
			{
				pDataPtr[i].RuleType = 0;
				ret += -1;
			}
		}
	}
	else
	{
		for(i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr[i].ChnSwitch > SWITCH_INVALID)
			{
				ret += -1;
				break;
			}
			if(pDataPtr[i].RuleSwitch > 1) 
			{
				ret += -1;
				break;
			}
			if(pDataPtr[i].RuleType > 16843009) // 
			{
				ret += -1;
				break;
			}
		}
	}
	return (ret < 0) ? -1 : 0;
}


RS_S8 CheckAlarmNetPara(NetAbnormalParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	int i=0;

	if(bModify)
	{
		if(pDataPtr->netBreakSwitch<0 || pDataPtr->netBreakSwitch>1)
		{
			pDataPtr->netBreakSwitch = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->ipPusableSwitch<0 || pDataPtr->ipPusableSwitch>1)
		{
			pDataPtr->ipPusableSwitch = 0;
			s8RetValue += -1;
		}
		for(i=0; i<4; i++)
		{
			if(pDataPtr->netBreakAlarmOut[i]<0 || pDataPtr->netBreakAlarmOut[i]>1)
			{
				pDataPtr->netBreakAlarmOut[i] = 0;
				s8RetValue += -1;
			}

			if(pDataPtr->ipPusableAlarmOut[i]<0 || pDataPtr->ipPusableAlarmOut[i]>1)
			{
				pDataPtr->ipPusableAlarmOut[i] = 0;
				s8RetValue += -1;
			}
		}
	}
	else
	{
		if(pDataPtr->netBreakSwitch<0 || pDataPtr->netBreakSwitch>1)
		{
			s8RetValue += -1;
		}

		if(pDataPtr->ipPusableSwitch<0 || pDataPtr->ipPusableSwitch>1)
		{
			s8RetValue += -1;
		}

		for(i=0; i<4; i++)
		{
			if(pDataPtr->netBreakAlarmOut[i]<0 || pDataPtr->netBreakAlarmOut[i]>1)
			{
				s8RetValue += -1;
			}

			if(pDataPtr->ipPusableAlarmOut[i]<0 || pDataPtr->ipPusableAlarmOut[i]>1)
			{
				s8RetValue += -1;
			}
		}
	}
	return 0;
}

RS_S8 CheckDevPara(DeviceParamSetOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(pDataPtr->StorageDevice.Redundancy > 1)
		{
			pDataPtr->StorageDevice.Redundancy = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->StorageDevice.OverWriteSwitch >= SWITCH_INVALID)
		{
			pDataPtr->StorageDevice.OverWriteSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(pDataPtr->StorageDevice.OverWriteMode > 1)
		{
			pDataPtr->StorageDevice.OverWriteMode = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->StorageDevice.OverWriteSwitch)
		{
			if(pDataPtr->StorageDevice.OverWriteMode == 1) 
			{
				if((pDataPtr->StorageDevice.OverWritePeriod > 90 * 24) || (pDataPtr->StorageDevice.OverWritePeriod % 24)) 
				{
					pDataPtr->StorageDevice.OverWritePeriod = 24;
					s8RetValue += -1;
				}
			}
			else
			{
				if(pDataPtr->StorageDevice.OverWritePeriod > 90 * 24)
				{
					pDataPtr->StorageDevice.OverWritePeriod = 24;
					s8RetValue += -1;
				}
			}
		}
	}
	else
	{
		if(pDataPtr->StorageDevice.Redundancy > 1)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->StorageDevice.OverWriteSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->StorageDevice.OverWriteMode > 1)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->StorageDevice.OverWriteSwitch)
		{
			if(pDataPtr->StorageDevice.OverWriteMode == 1) 
			{
				if((pDataPtr->StorageDevice.OverWritePeriod > 90 * 24) || (pDataPtr->StorageDevice.OverWritePeriod % 24)) 
				{
					s8RetValue += -1;
				}
			}
			else
			{
				if(pDataPtr->StorageDevice.OverWritePeriod > 90 * 24)
				{
					s8RetValue += -1;
				}
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckPtzSchedulePara(PtzScheduleSetOld_t *pDataPtr,RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}
	RS_S8 s8RetValue = 0;
	if(bModify)
	{
		if(pDataPtr->CruiseSwhich >= SWITCH_INVALID)
		{
			pDataPtr->CruiseSwhich = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(pDataPtr->Recovertime > 720)
		{
			pDataPtr->Recovertime = 0;
			s8RetValue += -1;
		}
	}else
	{
		if(pDataPtr->CruiseSwhich >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->Recovertime > 720)
		{
			s8RetValue += -1;
		}
	}
	return s8RetValue;
}

RS_S8 CheckPtzDevPara(Ptz_Set_Old_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;
	RS_S32 i = 0;

	if(bModify)
	{
		for(i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr->UnitPtz[i].Protocol > 1)
			{
				pDataPtr->UnitPtz[i].Protocol = 0;
				s8RetValue += -1;
			}
			if(pDataPtr->UnitPtz[i].Baudrate > 3)
			{
				pDataPtr->UnitPtz[i].Baudrate = 3;
				s8RetValue += -1;
			}
			if(pDataPtr->UnitPtz[i].DataBit > 3)
			{
				pDataPtr->UnitPtz[i].DataBit = 0;
				s8RetValue += -1;
			}
			if(pDataPtr->UnitPtz[i].StopBit > 1)
			{
				pDataPtr->UnitPtz[i].StopBit = 0;
				s8RetValue += -1;
			}
			if(pDataPtr->UnitPtz[i].Check > 4)
			{
				pDataPtr->UnitPtz[i].Check = 0;
				s8RetValue += -1;
			}
			if(pDataPtr->UnitPtz[i].Number > 255)
			{
				pDataPtr->UnitPtz[i].Number = 0;
				s8RetValue += -1;
			}
			if(pDataPtr->UnitPtz[i].EnablePtzCruise > 1)
			{
				pDataPtr->UnitPtz[i].EnablePtzCruise = 0;
				s8RetValue += -1;
			}
		#ifdef __RS_DOME__
			if(pDataPtr->UnitPtzFocus[i].FocusMode > 2)
			{
				pDataPtr->UnitPtzFocus[i].FocusMode = 1;
				s8RetValue += -1;
			}
		#endif
		}
	}
	else
	{
		for(i = 0; i < MAX_CHN_NUM; i++)
		{
			if(pDataPtr->UnitPtz[i].Protocol > 1)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->UnitPtz[i].Baudrate > 3)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->UnitPtz[i].DataBit > 3)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->UnitPtz[i].StopBit > 1)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->UnitPtz[i].Check > 4)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->UnitPtz[i].Number > 255)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->UnitPtz[i].EnablePtzCruise > 1)
			{
				s8RetValue += -1;
			}
		#ifdef __RS_DOME__
			if(pDataPtr->UnitPtzFocus[i].FocusMode > 2)
			{
				s8RetValue += -1;
			}
		#endif
		}
	}
	return s8RetValue;
}

RS_S8 CheckAutoFocusPara(AUTO_FOCUS_INFO_OLD_T *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;

	if(bModify)
	{
		if(pDataPtr->AFMode >= FOCUS_AF_MODE_MAX)
		{
			pDataPtr->AFMode = FOCUS_AF_MODE_AUTO;
			s8RetValue += -1;
		}
		if(pDataPtr->LensInitSwitch >= SWITCH_INVALID)
		{
			pDataPtr->LensInitSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(pDataPtr->PowerMode >= FOCUS_POWER_MODE_MAX)
		{
			pDataPtr->PowerMode = FOCUS_POWER_MODE_POSI;
			s8RetValue += -1;
		}
		if(pDataPtr->TDNAFSwitch >= SWITCH_INVALID)
		{
			pDataPtr->TDNAFSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		ReadOnlyparam_t stReadOnlyparam = {0};
		IpcParameter::Instance()->readonly_param()->ReadBackupParam(&stReadOnlyparam);
		if((pDataPtr->NewZoomFocusShift == 0) && \
			(stReadOnlyparam.CalibValue.NewZoomFocusShift != 0))
		{
			pDataPtr->NewZoomFocusShift = stReadOnlyparam.CalibValue.NewZoomFocusShift;
			pDataPtr->CalibShiftPostion = stReadOnlyparam.CalibValue.CalibShiftPostion;
			DEBUG("pDataPtr->NewZoomFocusShift = %d pDataPtr->CalibShiftPostion = %d",pDataPtr->NewZoomFocusShift,pDataPtr->CalibShiftPostion);
			s8RetValue += -1;
		}
		if(pDataPtr->NewZoomFocusShift == 0xFFFF)
		{
			pDataPtr->NewZoomFocusShift = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->ZoomFocusShift == 0xFFFF)
		{
			pDataPtr->ZoomFocusShift = 0;
			s8RetValue += -1;
		}
	}
	else
	{
		if(pDataPtr->AFMode >= FOCUS_AF_MODE_MAX)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->LensInitSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->PowerMode >= FOCUS_POWER_MODE_MAX)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->TDNAFSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		ReadOnlyparam_t stReadOnlyparam = {0};
		IpcParameter::Instance()->readonly_param()->ReadBackupParam(&stReadOnlyparam);
		if((pDataPtr->NewZoomFocusShift == 0 || pDataPtr->CalibShiftPostion == 0) && \
			(stReadOnlyparam.CalibValue.NewZoomFocusShift != 0))
		{
			s8RetValue += -1;
		}
		if(pDataPtr->NewZoomFocusShift == 0xFFFF)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->ZoomFocusShift == 0xFFFF)
		{
			s8RetValue += -1;
		}
	}
	return s8RetValue;
}

RS_S8 CheckFloodLightParam(FloodLightParamOld_t * pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}

	RS_S8 s8RetValue = 0;

	if(bModify)
	{
		
		if(pDataPtr->BrightTime < 5 || pDataPtr->BrightTime > 180)
		{
			pDataPtr->BrightTime = 60;
			s8RetValue += -1;
		}
		

		if(pDataPtr->FloodLightMode >= 2)
		{
			pDataPtr->FloodLightMode = 0;
			s8RetValue += -1;
		}

		if(pDataPtr->FloodLightSwitch >= SWITCH_INVALID)
		{
			pDataPtr->FloodLightSwitch = SWITCH_ON;
			s8RetValue += -1;
		}

		if(pDataPtr->StrobeFrequency > 2)
		{
			pDataPtr->StrobeFrequency = 1;
			s8RetValue += -1;
		}

		if(pDataPtr->Sensitivity > 8 || pDataPtr->Sensitivity < 1)
		{
			pDataPtr->Sensitivity = 5;
			s8RetValue += -1;
		}

		if(pDataPtr->SensitivityExNight > 8 || pDataPtr->SensitivityExNight < 1)
		{
			pDataPtr->SensitivityExNight = 5;
			s8RetValue += -1;
		}

		if(pDataPtr->AlarmOutTime > 6)
		{
			pDataPtr->AlarmOutTime = 0;
			s8RetValue += -1;
		}

		if(pDataPtr->RecordDelayTime > 254)
		{
			pDataPtr->RecordDelayTime = 0;
			s8RetValue += -1;
		}

		if(pDataPtr->AlarmOutManager[0] == 0xff)
		{
			pDataPtr->AlarmOutManager[0] = 0;
			s8RetValue += -1;
		}

		if(pDataPtr->EmailLink >= SWITCH_INVALID)
		{
			pDataPtr->EmailLink = SWITCH_OFF;
			s8RetValue += -1;
		}

		if(pDataPtr->RecordSwitch >= SWITCH_INVALID)
		{
			pDataPtr->RecordSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}

		if(pDataPtr->FtpUploadSwitch >= SWITCH_INVALID)
		{
			pDataPtr->FtpUploadSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}

		if(pDataPtr->CloudSwitch >= SWITCH_INVALID)
		{
			pDataPtr->CloudSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}

		if(pDataPtr->PushSwitch >= SWITCH_INVALID)
		{
			pDataPtr->PushSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}

		if(pDataPtr->loudAlarmLink >= SWITCH_INVALID)
		{
			pDataPtr->loudAlarmLink = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(pDataPtr->SirenSwitch >= SWITCH_INVALID)
		{
			pDataPtr->loudAlarmLink = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(pDataPtr->SirenType < 0 || pDataPtr->SirenType > 4)
		{
			pDataPtr->SirenType = 1;
			s8RetValue += -1;
		}
		if(pDataPtr->SirenTime > 180 || pDataPtr->SirenTime < 5)
		{
			pDataPtr->SirenTime = 10;
			s8RetValue += -1;
		}
		if(pDataPtr->ColorImageCtrl > 2)
		{
			pDataPtr->ColorImageCtrl = 1;
			s8RetValue += -1;
		}
	}
	else
	{
		
		if(pDataPtr->BrightTime < 5 || pDataPtr->BrightTime > 180)
		{
			s8RetValue += -1;
		}
		

		if(pDataPtr->FloodLightMode >= 2)
		{
			s8RetValue += -1;
		}

		if(pDataPtr->FloodLightSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}

		if(pDataPtr->StrobeFrequency > 2)
		{
			s8RetValue += -1;
		}

		if(pDataPtr->Sensitivity > 8 || pDataPtr->Sensitivity < 1)
		{
			s8RetValue += -1;
		}

		if(pDataPtr->SensitivityExNight > 8 || pDataPtr->SensitivityExNight < 1)
		{
			s8RetValue += -1;
		}

		if(pDataPtr->AlarmOutTime > 6)
		{
			s8RetValue += -1;
		}

		if(pDataPtr->RecordDelayTime > 254)
		{
			s8RetValue += -1;
		}

		if(pDataPtr->AlarmOutManager[0] == 0xff)
		{
			s8RetValue += -1;
		}

		if(pDataPtr->EmailLink >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}

		if(pDataPtr->RecordSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}

		if(pDataPtr->FtpUploadSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}

		if(pDataPtr->CloudSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}

		if(pDataPtr->PushSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}

		if(pDataPtr->loudAlarmLink >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->SirenSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->SirenType < 0 || pDataPtr->SirenType > 4)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->SirenTime > 180 || pDataPtr->SirenTime < 5)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->ColorImageCtrl > 2)
		{
			s8RetValue += -1;
		}
	}

	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckPreviewpara(PreviewCtrlOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
	{
		return -1;
	}
	RS_S8 s8RetValue = 0;

	if(bModify)
	{
		if(pDataPtr->FloodLightMode >= SWITCH_INVALID)
		{
			pDataPtr->FloodLightMode = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(pDataPtr->AudioAlarmSwitch >= SWITCH_INVALID)
		{
			pDataPtr->AudioAlarmSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(pDataPtr->FlashLight >= SWITCH_INVALID)
		{
			pDataPtr->FlashLight = SWITCH_ON;
			s8RetValue += -1;
		}
		if(pDataPtr->FlashFrequency >= 3)
		{
			pDataPtr->FlashLight = 1;
			s8RetValue += -1;
		}
		if((pDataPtr->FloodLightValue > 100) || (pDataPtr->FloodLightValue < 1))
		{
			pDataPtr->FloodLightValue = pIpcJParmManage().getFuncSwitch()->SupportFullColorMode ? 100 : 50;
			s8RetValue += -1;
		}
		if(pIpcJParmManage().getFuncSwitch()->SupportFullColorMode && ((pDataPtr->SupplementLightValue > 100) || (pDataPtr->SupplementLightValue < 0)))
		{
			pDataPtr->SupplementLightValue = 100;
			s8RetValue += -1;
		}
		if(pIpcJParmManage().getFuncSwitch()->SupportFullColorMode && ((pDataPtr->SupplementLightValue2 > 100) || (pDataPtr->SupplementLightValue2 < 0)))
		{
			pDataPtr->SupplementLightValue2 = 100;
			s8RetValue += -1;
		}
	}
	else
	{
		if(pDataPtr->FloodLightMode >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->AudioAlarmSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->FlashLight >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->FlashFrequency >= 3)
		{
			s8RetValue += -1;
		}
		if((pDataPtr->FloodLightValue > 100) || (pDataPtr->FloodLightValue < 1))
		{
			s8RetValue += -1;
		}
		if(pIpcJParmManage().getFuncSwitch()->SupportFullColorMode && ((pDataPtr->SupplementLightValue > 100) || (pDataPtr->SupplementLightValue < 0)))
		{
			s8RetValue += -1;
		}
		if(pIpcJParmManage().getFuncSwitch()->SupportFullColorMode && ((pDataPtr->SupplementLightValue2 > 100) || (pDataPtr->SupplementLightValue2 < 0)))
		{
			s8RetValue += -1;
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckFishEyepara(FishEyeParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
		return -1;
	RS_S8 s8RetValue = 0;

	if(bModify)
	{
		if(pDataPtr->code_mode > 1 || pDataPtr->code_mode < 0)
		{
			pDataPtr->code_mode = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->mode[0].mount_mode > 2 || pDataPtr->mode[0].mount_mode < 0)
		{
			pDataPtr->mode[0].mount_mode = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->mode[0].show_mode > 32 || pDataPtr->mode[0].mount_mode < 0)
		{
			pDataPtr->mode[0].show_mode = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->mode[1].mount_mode > 2 || pDataPtr->mode[1].mount_mode < 0)
		{
			pDataPtr->mode[1].mount_mode = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->mode[1].show_mode > 3 || pDataPtr->mode[1].mount_mode < 0)
		{
			pDataPtr->mode[1].show_mode = 0;
			s8RetValue += -1;
		}
		if(pDataPtr->StructSize != sizeof(FishEyeParamOld_t))
		{
			pDataPtr->StructSize = sizeof(FishEyeParamOld_t);
			s8RetValue += -1;
		}
	}
	else
	{
		if(pDataPtr->code_mode > 1 || pDataPtr->code_mode < 0)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->mode[pDataPtr->code_mode].mount_mode > 2 || pDataPtr->mode[pDataPtr->code_mode].mount_mode < 0)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->mode[pDataPtr->code_mode].show_mode > 3 || pDataPtr->mode[pDataPtr->code_mode].mount_mode < 0)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->StructSize != sizeof(FishEyeParamOld_t))
		{
			s8RetValue += -1;
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckHttpsPara(HttpsParamOld_t *pDataPtr,RS_BOOL bModify)
{
	if(!pDataPtr)
		return -1;
	RS_S8 s8RetValue = 0;

	if(bModify)
	{
		if(pDataPtr->HttpsSwitch > 1 || pDataPtr->HttpsSwitch < 0)
		{
			pDataPtr->HttpsSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(pDataPtr->HttpsType > 1 || pDataPtr->HttpsType < 0)
		{
			pDataPtr->HttpsType = 0;
			s8RetValue += -1;
		}
	}
	else
	{
		if(pDataPtr->HttpsSwitch > 1 || pDataPtr->HttpsSwitch < 0)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->HttpsType > 1 || pDataPtr->HttpsType < 0)
		{
			s8RetValue += -1;
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}

RS_S8 CheckUrmetNotificationPara(UrmetHttpParamOld_t *pDataPtr, RS_BOOL bModify)
{
	if(!pDataPtr)
		return -1;

	RS_S8 s8RetValue = 0;
	RS_S32 i = 0;

	if(bModify)
	{
		if(pDataPtr->UrmetNotificationSwitch >= SWITCH_INVALID)
		{
			pDataPtr->UrmetNotificationSwitch = SWITCH_OFF;
			s8RetValue += -1;
		}
		if(pDataPtr->UrmetAlarmBitEnable >= 0xFFFFFFFF)
		{
			pDataPtr->UrmetAlarmBitEnable = 0;
			s8RetValue += -1;
		}
			  if(strlen(pDataPtr->UrmetName) >= sizeof(pDataPtr->UrmetName))
		{
			rs_memset_s(pDataPtr->UrmetName, sizeof(pDataPtr->UrmetName), 0, sizeof(pDataPtr->UrmetName));
			s8RetValue += -1;
		}
			  if(strlen(pDataPtr->UrmetURL) >= sizeof(pDataPtr->UrmetURL))
		{
			rs_memset_s(pDataPtr->UrmetURL, sizeof(pDataPtr->UrmetURL), 0, sizeof(pDataPtr->UrmetURL));
			s8RetValue += -1;
		}
			  if(strlen(pDataPtr->UserName) >= sizeof(pDataPtr->UserName))
		{
			rs_memset_s(pDataPtr->UserName, sizeof(pDataPtr->UserName), 0, sizeof(pDataPtr->UserName));
			s8RetValue += -1;
		}
		   if(strlen(pDataPtr->Password) >= sizeof(pDataPtr->Password))
		{
			rs_memset_s(pDataPtr->Password, sizeof(pDataPtr->Password), 0, sizeof(pDataPtr->Password));
			s8RetValue += -1;
		}

		for(i=0;i<9;i++)
		{
			if(pDataPtr->UrmetNotificationAlarmInfo[i].AlarmType > 0xFF)
			{
				pDataPtr->UrmetNotificationAlarmInfo[i].AlarmType = 0;
				s8RetValue += -1;
			}
			if(pDataPtr->UrmetNotificationAlarmInfo[i].PostAlarmTime > 200 ||pDataPtr->UrmetNotificationAlarmInfo[i].PostAlarmTime==0)
			{
				pDataPtr->UrmetNotificationAlarmInfo[i].PostAlarmTime = 30;
				s8RetValue += -1;
			}
			if(pDataPtr->UrmetNotificationAlarmInfo[i].IntervalTime > 200 ||pDataPtr->UrmetNotificationAlarmInfo[i].IntervalTime==0)
			{
				pDataPtr->UrmetNotificationAlarmInfo[i].IntervalTime =30;
				s8RetValue += -1;
			}
			if(strlen(pDataPtr->UrmetNotificationAlarmInfo[i].MessageInfo) >= sizeof(pDataPtr->UrmetNotificationAlarmInfo[i].MessageInfo))
			{
				rs_memset_s(pDataPtr->UrmetNotificationAlarmInfo[i].MessageInfo, sizeof(pDataPtr->UrmetNotificationAlarmInfo[i].MessageInfo), 0, sizeof(pDataPtr->UrmetNotificationAlarmInfo[i].MessageInfo));
				s8RetValue += -1;
			}
		}
	}
	else
	{
		if(pDataPtr->UrmetNotificationSwitch >= SWITCH_INVALID)
		{
			s8RetValue += -1;
		}
		if(pDataPtr->UrmetAlarmBitEnable >= 0xFFFFFFFF)
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->UrmetName) >= sizeof(pDataPtr->UrmetName))
		{
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->UrmetURL) >= sizeof(pDataPtr->UrmetURL))
		{
			s8RetValue += -1;
		}
		  if(strlen(pDataPtr->UserName) >= sizeof(pDataPtr->UserName))
		{
			rs_memset_s(pDataPtr->UserName, sizeof(pDataPtr->UserName), 0, sizeof(pDataPtr->UserName));
			s8RetValue += -1;
		}
		if(strlen(pDataPtr->Password) >= sizeof(pDataPtr->Password))
		{
			rs_memset_s(pDataPtr->Password, sizeof(pDataPtr->Password), 0, sizeof(pDataPtr->Password));
			s8RetValue += -1;
		}

		for(i=0;i<9;i++)
		{
			if(pDataPtr->UrmetNotificationAlarmInfo[i].AlarmType > 0xFF)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->UrmetNotificationAlarmInfo[i].PostAlarmTime > 200 ||pDataPtr->UrmetNotificationAlarmInfo[i].PostAlarmTime==0)
			{
				s8RetValue += -1;
			}
			if(pDataPtr->UrmetNotificationAlarmInfo[i].IntervalTime > 200 ||pDataPtr->UrmetNotificationAlarmInfo[i].IntervalTime==0)
			{
				s8RetValue += -1;
			}
			if(strlen(pDataPtr->UrmetNotificationAlarmInfo[i].MessageInfo) >= sizeof(pDataPtr->UrmetNotificationAlarmInfo[i].MessageInfo))
			{
				s8RetValue += -1;
			}
		}
	}
	return (s8RetValue < 0) ? -1 : 0;
}
