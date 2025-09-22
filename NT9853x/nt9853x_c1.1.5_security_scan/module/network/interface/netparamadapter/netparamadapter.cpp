/********************************************************
  File name: netparamadapter.cpp
  Author:wz gx
  Date: 2015/01/06
  Description:       
********************************************************/
#include "netparamadapter.h"
#include "mediamanage.h"
#include "json_param.h"
#include "commonfunc.h"
#include "json_param_manage.h"

NetParamAdapter::NetParamAdapter()
{
	m_pRsPrivate = new RsPrivate;
	pthread_mutex_init(&m_paramLock, NULL);
}

NetParamAdapter::~NetParamAdapter()
{
	delete m_pRsPrivate;
	pthread_mutex_destroy(&m_paramLock);
}

RS_S32 NetParamAdapter::Adapter(NetParamType_E type, RS_VOID* pParam, BOOL bSet, RS_U32 size, RS_S32 chn)
{
	if(!((PARAM_RS_START < type && type < PARAM_RS_END)||\
		 (PARAM_GB28181_START < type && type < PARAM_GB28181_END)))
	{
		DEBUG("unknown param type!");
		return -1;
	}
	IpcSysJsonPara::FuncSwitch_t* pTmpFuncSwitch = const_cast<IpcSysJsonPara::FuncSwitch_t*>(pIpcJParmManage().getFuncSwitch());
	pthread_mutex_lock(&m_paramLock);
	RS_S32 ret = 0;
	switch(type)
	{
		case PARAM_KEYCONF_RS:
			ret = m_pRsPrivate->KeyConfParamAdapter(pParam, bSet, size);
			break;
		case PARAM_LIVE_RS:
			ret = m_pRsPrivate->LiveParamAdapter(pParam, chn, bSet, size);
			break;
		case PARAM_BASEINFO_RS:
			ret = m_pRsPrivate->BaseInfoParamAdapter(pParam, bSet, size);
			break;
		case PARAM_3GINFO_RS:
			ret = m_pRsPrivate->Base3GInfoParamAdapter(pParam, bSet, size);
			break;
		case PARAM_HDD_RS:
			if(chn == -1)
			{
				ret = m_pRsPrivate->HddParamAdapter(pParam, bSet, size);
			}
			else
			{
				ret = m_pRsPrivate->HddParamAdapter(pParam, chn, bSet, size);
			}			
			break;
		case PARAM_USERINFO_RS:
			ret = m_pRsPrivate->UserInfoParamAdapter(pParam, chn, bSet, size);			
			break;
		case PARAM_MAINSTREAM_RS:
			ret = m_pRsPrivate->MainStreamParamAdapter(pParam, chn, bSet, size);
			break;
		case PARAM_SUBSTREAM_RS:
			ret = m_pRsPrivate->SubStreamParamAdapter(pParam, chn, bSet, size);
			
			break;
		case PARAM_MOBILESTREAM_RS:
            if (MediaManage::IsChnSupportMobileStream(chn))
			    ret = m_pRsPrivate->MobileStreamParamAdapter(pParam, chn, bSet, size);
			break;
		case PARAM_NETBASIC_RS:
			ret = m_pRsPrivate->NetBasicParamAdapter(pParam, bSet, size);
			
			break;
		case PARAM_PTZSET_RS:
			ret = m_pRsPrivate->PtzParamAdapter(pParam, bSet, size);
			
			break;
		case PARAM_MOBILE_RS:
			ret = m_pRsPrivate->MobileParamAdapter(pParam, bSet, size);
			break;
		case PARAM_DDNS_RS:
			#ifdef _SUPPORT_DDNS_
			ret = m_pRsPrivate->DdnsParamAdapter(pParam, bSet, size);
			
			#endif
			break;
		case PARAM_SNMP_RS:
		#ifdef _SUPPORT_SNMPD_
			ret = m_pRsPrivate->SnmpParamAdapter(pParam, bSet, size);
		#endif
			break;
		case PARAM_EMAIL_RS:
		#ifdef _SUPPORT_EMAIL_
			ret = m_pRsPrivate->EmailParamAdapter(pParam, bSet, size);
			if(NetToParam == bSet)
				m_pRsPrivate->DevParamChangeHandle(MsgParamDDNS);
		#endif
			break;
		case PARAM_NEWEMAIL_RS:
		#ifdef _SUPPORT_EMAIL_
			ret = m_pRsPrivate->NewEmailParamAdapter(pParam, bSet, size);
			if(NetToParam == bSet)
				m_pRsPrivate->DevParamChangeHandle(MsgParamDDNS);
		#endif
			break;
		case PARAM_MOTION_RS:
			ret = m_pRsPrivate->MotionParamAdapter(pParam, chn, bSet, size);
			
			break;
		case PARAM_IO_RS:
			ret = m_pRsPrivate->IOAlarmParamAdapter(pParam, chn, bSet, size);
			break;
		case PARAM_IOSCHEDULE_RS:
			ret = m_pRsPrivate->ModifyAlarmOutScParamAdapter(pParam, chn, bSet, size);
			break;
		case PARAM_REC_RS:
			if(chn == -1)
			{
				ret = m_pRsPrivate->RecordParamAdapter(pParam, bSet, size);
			}
			else
			{
				ret = m_pRsPrivate->RecordParamAdapter(pParam, chn, bSet, size);
			}
			
			break;
		case PARAM_SCHEDULE_RS:
			ret = m_pRsPrivate->ScheduleParamAdapter(pParam, chn, bSet, size);
			
			break;
		case PARAM_SMART_SCHEDULE_RS:
			ret = m_pRsPrivate->IntelligentRecParamAdapter(pParam, chn, bSet, size);
			
			break;
		case PARAM_COLOR_RS:
			ret = m_pRsPrivate->ColorParamAdapter(pParam, chn, bSet, size);
			break;
		case PARAM_GENERAL_RS:
			ret = m_pRsPrivate->GeneralParamAdapter(pParam, bSet, size);
			
			break;
		case PARAM_MAINTAIN_RS:
			ret = m_pRsPrivate->MaintainParamAdapter(pParam, bSet, size);
			
			break;
		case PARAM_RTSP_RS:
			ret = m_pRsPrivate->RtspParamAdapter(pParam, bSet, size);
			break;
		case PARAM_FTP_RS:
			if(chn == -1)
			{
				ret = m_pRsPrivate->FtpParamAdapter(pParam, bSet, size);
			}
			else
			{
				ret = m_pRsPrivate->FtpParamAdapter(pParam, chn, bSet, size);
			}
			break;
		case PARAM_SHELTER_RS:
			ret = m_pRsPrivate->ShelterParamAdapter(pParam, chn, bSet, size);
			
			break;
		case PARAM_ABNORMAL_RS:
			ret = m_pRsPrivate->AbnormalParamAdapter(pParam, chn, bSet, size);
			break;
		case PARAM_DEFAULT_RS:
			ret = m_pRsPrivate->DefaultParamAdapter(pParam, bSet, size);
			
			break;
		case PARAM_AVD_RS:
			ret = m_pRsPrivate->IntAvdParamAdapter(pParam, chn, bSet, size);
			break;
		case PARAM_OD_RS:
			ret = m_pRsPrivate->LensCoverParamAdapter(pParam, chn, bSet, size);
			break;
		case PARAM_NETABNORMAL_RS:
			ret = m_pRsPrivate->NetAbnormalParamAdapter(pParam, bSet, size);
			break;
		case PARAM_INTELLIGENT_RS:
		#if defined(_SUPPORT_INT_V3_)
			ret = m_pRsPrivate->IntelligentParamAdapter(pParam, chn, bSet, size);
		#endif
			break;
		case PARAM_PLATFORM_RS:
		#ifndef _SDK_FLASH_8M_
			ret = m_pRsPrivate->PlatformParamAdapter(pParam, bSet, size);
		#endif
			break;
		case PARAM_EMAILSCHEDULE_RS:
		#ifdef _SUPPORT_EMAIL_
			ret = m_pRsPrivate->EmailScheduleParamAdapter(pParam, bSet, size);
		#endif
			break;
		case PARAM_IPFILTER_RS:
			break;
		case PARAM_IMAGECTRL_RS:
			ret = m_pRsPrivate->IPCImageParamAdapter(pParam, chn, bSet, size);
			
			break;
		case PARAM_VOLUME_RS:
			ret = m_pRsPrivate->VoiceParamAdapter(pParam, bSet, size);
			break;
		case PARAM_P2PID_RS:
		#ifdef _SUPPORT_NETWORK_P2PPUSH_
			ret = m_pRsPrivate->P2pIDParamAdapter(pParam, bSet, size);
		#endif
			break;
		case PARAM_ROI_RS:
			ret = m_pRsPrivate->ROIParamAdapter(pParam, chn, bSet, size);
			break;
        case PARAM_OSC_RS:
		#if defined(_SUPPORT_INT_V3_)
            ret = m_pRsPrivate->GoodsLostLegacyParamAdapter(pParam, chn, bSet, size);
       	#endif
            break;
   		case PARAM_PEA_LINE_RS: // 2015.11.19
   		#if defined(_SUPPORT_INT_V3_)
            ret = m_pRsPrivate->PerimeterLineParamAdapter(pParam, chn, bSet, size);
		#endif
            break;
		case PARAM_KEYBACKUP_RS:
			ret = m_pRsPrivate->KeyParamSetAdapter(pParam, chn, bSet, size);
			break;
		case PARAM_PUSHINFO_RS:
			ret =  m_pRsPrivate->PushInfoParamAdapter(pParam, bSet, size);
			break;
#ifndef __PLATFORM_MTK_SSC335X__		
		case PARAM_IPV6SETTING_RS:
			ret =  m_pRsPrivate->IPV6ParamAdapter(pParam, bSet, size);
			break;
#endif
		case PARAM_ELECTRICITYGRID_RS:
			break;
		case PARAM_PEA_PERIMETER_RS: // 2015.11.19
		#if defined(_SUPPORT_INT_V3_)
            ret = m_pRsPrivate->PerimeterParamAdapter(pParam, chn, bSet, size);
		#endif
            break;
		case PARAM_AREA_STREAM_RS:
            if (MediaManage::IsChnSupportMobileStream(chn))
                ret = m_pRsPrivate->ModifyAreaStreamParamAdapter(pParam, chn, bSet, size);
            break;
		case PARAM_CLOUD_STORAGE_RS:
		#ifdef _SUPPORT_CLOUDSTORAGE_
            ret = m_pRsPrivate->CloudStorageParamAdapter(pParam, bSet, size);
		#endif
            break;
		case PARAM_CLOUD_EMAIL_RS:
		#ifdef _SUPPORT_CLOUDSTORAGE_
			ret = m_pRsPrivate->CloudEmailParamAdapter(pParam, bSet, size);
		#endif
			break;
		case PARAM_AUTOFOCUS_RS:
			ret = m_pRsPrivate->AutoFocusParamAdapter(pParam, chn, bSet, size);
			break;
		case PARAM_HD_RS: // 2016.03.09
		#if defined(_SUPPORT_INT_V3_)
		 	ret = m_pRsPrivate->IntPdParamAdapter(pParam, chn, bSet, size);
		#endif
			break;
		case PARAM_FD_RS: // 2016.03.09
		#if defined(_SUPPORT_INT_V3_)
			 ret = m_pRsPrivate->IntFdParamAdapter(pParam, chn, bSet, size);
		#endif
			break;
		case PARAM_CC_RS: // 2016.03.09
		#if defined(_SUPPORT_INT_V3_)
			 ret = m_pRsPrivate->IntCcParamAdapter(pParam, chn, bSet, size);
		#endif
			break;
		case PARAM_INT_MANAGE_RS: // 2016.03.09
		#if defined(_SUPPORT_INT_V3_)
			ret = m_pRsPrivate->IntManageParamAdapter(pParam, chn, bSet, size);
		#endif
			break;
		case PARAM_FISHEYE_RS:     //HAIYI 2016.08.29
			ret = m_pRsPrivate->FishEyeParamAdapter(pParam, bSet, size);
			break;
		case PARAM_SYSPARAMINFO_RS:
			ret = m_pRsPrivate->SystemParamInfoExAdapter(pParam, bSet, size);
			break;
		case PARAM_NVRIPCIO_PARAM_RS:
			ret = m_pRsPrivate->NVRIPCIOAlarmParamAdapter(pParam, chn, bSet, size);
			break;
		case PARAM_FISHEYECIRCLE_RS:
			ret = m_pRsPrivate->FishEyeCircleParamAdapter(pParam, bSet, size);
			break;
		case PARAM_PIR_RS:
			ret = m_pRsPrivate->PirParamAdapter(pParam, chn, bSet, size);
			break;
		case PARAM_PREVIEWCTRL_RS:
			ret = m_pRsPrivate->PreviewCtrlParamAdapter(pParam, chn, bSet, size);
			break;
		case PARAM_ALARMSTREAM_RS:
			ret = m_pRsPrivate->AlarmStreamParamAdapter(pParam, chn, bSet, size);
			break;
		case PARAM_ALARMSTREAMSTATE_RS:
			ret = m_pRsPrivate->AlarmStreamStateParamAdapter(pParam,chn, bSet, size);
			break;
		case PARAM_VVPUSH_RS:
			ret = m_pRsPrivate->PushParamAdapter(pParam, bSet, size);
			break;
		case PARAM_HGINT:
			break;
		case PARAM_FLOODLIGHT_RS:
			ret = m_pRsPrivate->FloodLightParamAdapter(pParam, chn, bSet, size);
			break;
		case PARAM_CAMERAMODE:
			ret = m_pRsPrivate->IPCCamerModeParamAdapter(pParam, chn, bSet, size);
			break;
		case PARAM_HTTPS_PARAM_RS:
		#ifndef _SDK_FLASH_8M_
			ret = m_pRsPrivate->HTTPsParamAdapter(pParam, bSet, size);
		#endif
			break;
		case PARAM_CERT_FILE_PARAM_RS:
		#ifndef _SDK_FLASH_8M_
			ret = m_pRsPrivate->CertificatesParamAdapter(pParam, bSet, size);
		#endif
			break;
		case PARAM_URMETHTTP:
#ifdef _SUPPORT_URMETHTTP_
			ret = m_pRsPrivate->UrmetHttpParamAdapter(pParam, chn, bSet, size);
#endif
			break;
		case PARAM_FOCUS_POINT_PARAM_RS:
			ret = m_pRsPrivate->FocusPointSetParamAdapter(pParam, bSet, size);
			break;
		case PARAM_SOUNDDETECTION_RS:
			ret = m_pRsPrivate->SoundAlarmParamAdapter(pParam, chn,bSet, size);
			usleep(1000*100);
			break;
		case PARAM_PTZ_SCHEDULE_PARAM_RS:
			ret =  m_pRsPrivate->PtzScheduleParamAdapter(pParam , bSet,size);
			break;
		case PARAM_FTPUPGRADE_PARAM_RS:
			#ifdef _SUPPORT_FTPUPGRADE_
			ret = 0;//m_pRsPrivate->FtpAutoUpgradeParamAdapter(pParam , bSet,size);
			#endif
			break;
		case PARAM_IPFILTER_NEW_RS:
#if defined(_UI_5_0_) && !defined(_SDK_FLASH_8M_)
			ret = m_pRsPrivate->NewIpFilterParamAdapter(pParam, bSet,size);
#endif
			break;
		case PARAM_CAPPARAM_RS:
			ret = m_pRsPrivate->CapSetParamAdapter(pParam, chn, bSet,size);
			break;
		default:
			ret = -1;
			DEBUG("type:%d, not implemented!", type);
			break;
	}
	pthread_mutex_unlock(&m_paramLock);
	return ret;
}


