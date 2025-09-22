/********************************************************
  File name: mainthread.cpp
  Author:wz gx
  Date: 2014/11/28
  Description:    
********************************************************/

#define BOOST_BIND_GLOBAL_PLACEHOLDERS

#include "mainthread.h"
#include "recordthread.h"
#include "alarmlist.h"
#include "bitoperation.h"
#include "netinterface.h"
#include "hddmanage.h"
#include "flashmanage.h"
#include "upgrade.h"
#include "systimemanage.h"
#include "ircutmanage.h"
#include "WatchDog.h"
#include "log.h"
#include "recordmanage.h"
#include "ntpclient.h"
#include "dst.h"
#include "sensormanage.h"
#include "lightsiren_manager.h"
#include "timerpool.h"
#include "NewEventAlarm.h"
#include "commondevfunc.h"
#include "filemanage.h"
#ifdef _SUPPORT_UPNP_
#include "intf_upnp.h"
#endif
#ifdef _SUPPORT_LILINHTTP_
#include "lilincloudpush.h"
#endif
#ifdef _SUPPORT_FTP_
#include "ftpuploader.h"
#endif
#ifdef _SDK_SC327DE_128M_
#include "commonfunc.h"
#endif
#include "dome_public.h"
#ifdef _SUPPORT_RSHTTPAPI_
#include "http_user_list.h"
#endif
#ifdef _SUPPORT_NETWORK_ONVIF_
#include "onvifparamadapter.h"
#endif
#ifdef _SUPPORT_SNMPD_
#include "snmpdparamadapter.h"
#endif

#ifdef _SUPPORT_NETHDD_
#include "nasmanage.h"
#endif
#include "cmder.h"
#ifdef _SUPPORT_RS_FOCUS_
#include "intf_rsfocus.h"
#endif
#include "usermanage.h"
#ifdef _SUPPORT_STRESSTEST_
#include "stresstest.h"
#endif
#ifdef _SUPPORT_RSP2P_
#include "rs_p2p_intf.h"
#endif
#ifdef _SUPPORT_DDNS_
#include "ddns.h"
#endif
#ifdef _SUPPORT_INT_V3_

#if !defined(__PLATFORM_NT9856X__)
#include "aidbengine.h"
#endif
#endif
#include "rsapplyparams.h"
#include "pub_customer.h"
#if defined(__PLATFORM_AX620__)
#include "ax_isp.h"
#endif
#if _SUPPORT_RTMP_
#include "rtmp_ipc_av.h"
#endif

#if defined(_SUPPORT_VIDEO_UPLOAD_) && defined(_SUPPORT_CLOUDSTORAGE_)
#include "cloudcontroller.h"
#endif

#ifdef _SUPPORT_CORELIB_RTSP_
#include <rtsp/server/server.h>
#endif

#ifdef _SUPPORT_RSP2P_PROCESS_MODE_
#include <rs_p2p/online/online.h>
#endif
#include <boost/lexical_cast.hpp>
#include <boost/shared_ptr.hpp>

#include "json_network_param.h"
#include "json_param_manage.h"

#include "flashmanage.h"

#ifdef _SUPPORT_AUTO_MAINTENANCE_
#include "automaintenance.h"
#endif
#include "devhal.h"
#include "sdkcp_api.h"
#ifdef _SUPPORT_IMAGES_DOUBLE_BACKUP_
#include "images_double_backup.h"
#endif
#include "product_category_manage.h"
#ifdef _SUPPORT_RS_CLOUD_
#include "rs_limit_info.h"
#endif
using namespace IpcSysJsonPara;

MainThread *MainThread::m_pInstance = NULL;
MainThread *MainThread::Instance()
{
    if (!m_pInstance)
    {
        m_pInstance = new MainThread;
    }
    return m_pInstance;
}

MainThread::MainThread()
{
    TimerPool::init();
    Cmder::init();
    while (!Cmder::isReady())
    {
        sleep(1);
    }

    m_pMediaServ = NULL;
#ifdef _SUPPORT_NETWORK_WIFI_
    m_pCRsWpaCtrlAdapter = NULL;
    m_isWifiConfigJoin = RS_FALSE;
    rs_memset_s(&m_stRemoteWifiStatus, sizeof(TestRsp), 0, sizeof(TestRsp));
#endif

    m_bRun = RS_FALSE;
    m_NetBreak = -1;
    m_bsshserver = 0;

    rs_memset_s(&m_OldNetParam, sizeof(IpcSysJsonPara::NetGeneralParam_t), 0, sizeof(IpcSysJsonPara::NetGeneralParam_t));
    rs_memset_s(&m_NewNetParam, sizeof(IpcSysJsonPara::NetGeneralParam_t), 0, sizeof(IpcSysJsonPara::NetGeneralParam_t));

#ifdef _SUPPORT_NETWORK_P2PPUSH_
    m_P2pType = P2P_INVALID;
    m_P2PState = RS_FALSE;
#endif
    m_bInitHddFlag = RS_FALSE;
#ifdef _SUPPORT_HKPROTOCOL_
    m_hkUdpServer = NULL;
    m_hkTcpServer = NULL;
    m_HkNetParaState = RS_FALSE;
#endif
    m_bAudioWorking = RS_FALSE;
#ifdef _SUPPORT_FTPUPGRADE_
    m_IsFtpUpgrade = RS_FALSE;
#endif
#ifdef _SUPPORT_LILINHTTP_
    m_bAlarmOutputStatus = RS_FALSE;
#endif
#ifdef _SUPPORT_NETWORK_ONVIF_
    m_OnvifPtzCheckCount = 0;
#endif

    m_bPreviewAlarmChange = RS_FALSE;

#if _SUPPORT_HLS_STREAM_
    m_bHlsStreamLink = RS_FALSE;
    rs_memset_s(m_HlsChnStatus, sizeof(m_HlsChnStatus), 0, sizeof(m_HlsChnStatus));
    rs_memset_s(m_HlsChnMainStatus, sizeof(m_HlsChnMainStatus), 0, sizeof(m_HlsChnMainStatus));
    rs_memset_s(m_HlsEncTypeBackup, sizeof(m_HlsEncTypeBackup), 0, sizeof(m_HlsEncTypeBackup));
    rs_memset_s(m_HlsMainEncTypeBackup, sizeof(m_HlsMainEncTypeBackup), 0, sizeof(m_HlsMainEncTypeBackup));
#endif

#ifdef _SUPPORT_NETWORK_WIFI_
    rs_memset_s(&m_OldRoutParam, sizeof(Routpeat_t), 0, sizeof(Routpeat_t));
    rs_memset_s(&m_NewRoutParam, sizeof(Routpeat_t), 0, sizeof(Routpeat_t));
#endif

    m_bSystemReboot = RS_FALSE;

#if defined(_SUPPORT_RS_FOCUS_) && defined(__PLATFORM_MTK_SSC379G__)
	m_bInitRsfocusState = RS_FALSE;
#endif

    rs_memset_s(&m_OldUserParam, sizeof(IpcSysJsonPara::UserParam_t), 0, sizeof(IpcSysJsonPara::UserParam_t));
    rs_memset_s(&m_NewUserParam, sizeof(IpcSysJsonPara::UserParam_t), 0, sizeof(IpcSysJsonPara::UserParam_t));

    m_bRSP2PLogExport = RS_FALSE;

#if defined(_SUPPORT_COLLECTVOICE_)
    m_bRSTestVoice = RS_TRUE;
#endif
    m_isTestPath = RS_FALSE;
#ifdef _SUPPORT_NETWORK_ONVIF_
    m_pAlarmInfo = AlarmInfo::Instance();
#endif

#if defined(_SDK_SC327DE_128M_) || defined(_SDK_SC335X_16M_)
    m_mdControlByRemote = RS_FALSE;
#endif

#ifdef __PLATFORM_NT9852X__
    fp_RS_AFKEY = NULL;
#endif

#if defined(_SDK_NT98525_) && defined(_SUPPORT_INT_V3_)
	rs_memset_s(m_modelVersion, sizeof(m_modelVersion), 0, sizeof(m_modelVersion));
#endif

    ExShutterSpeed = 0;
	m_sysLogInfoType = -1;
	m_apidetection = 0;
	pthread_mutex_init(&blockLock, NULL);
}

RS_VOID MainThread::LoadConfig()
{
    ReadOnlyparam_t stReadOnlyparam = {0};
    IpcSysJsonPara::FuncSwitch_t *pstTmpFuncSwitch = const_cast<IpcSysJsonPara::FuncSwitch_t *>(pIpcJParmManage().getFuncSwitch());
    rs_memset_s(pstTmpFuncSwitch, sizeof(IpcSysJsonPara::FuncSwitch_t), 0, sizeof(IpcSysJsonPara::FuncSwitch_t));
    const RS_S8 *cps8FuncCodeMagic = FUNCCODE_USED_MAGIC;
    const RS_S8 *cps8CustomMagic = CUSTOM_USED_MAGIC;
    RS_BOOL isNeedWriteReadOnlyParam = RS_FALSE;
    RS_BOOL isNeedReboot = RS_FALSE;

    if ((pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam) == RS_FALSE) ||
        (pIpcJParmManage().readonly_param()->CheckReadOnlyPara(&stReadOnlyparam) == RS_FALSE))
    {
        DEBUG("check readonly param failed, reset it ...");
        isNeedWriteReadOnlyParam = RS_TRUE;
        isNeedReboot = RS_TRUE;
    }

     
    char *ps8FunctionCode = stReadOnlyparam.FunctionCode;
    RS_U32 FcLen = sizeof(stReadOnlyparam.FunctionCode);
    stReadOnlyparam.FuncCodeUsedFlag[sizeof(stReadOnlyparam.FuncCodeUsedFlag) - 1] = 0;
    if (strcmp(stReadOnlyparam.FuncCodeUsedFlag, cps8FuncCodeMagic) == 0)  
    {
        pstTmpFuncSwitch->RecToFileEnable = CheckFunctionBit(ps8FunctionCode, FcLen, FUNC_REC_BITINDEX);
        pstTmpFuncSwitch->ReFactoryEnable = CheckFunctionBit(ps8FunctionCode, FcLen, FUNC_REFACT_BITINDEX);
        pstTmpFuncSwitch->DualTalkEnable = CheckFunctionBit(ps8FunctionCode, FcLen, FUNC_DUAL_BITINDEX);
        pstTmpFuncSwitch->AutoFocusEnable = CheckFunctionBit(ps8FunctionCode, FcLen, FUNC_FOCUS_BITINDEX);
        pstTmpFuncSwitch->IPV6Enable = CheckFunctionBit(ps8FunctionCode, FcLen, FUNC_IPV6_BITINDEX);
        pstTmpFuncSwitch->NTSCFormat = CheckFunctionBit(ps8FunctionCode, FcLen, FUNC_NTSCFORMAT_BITINDEX) ? RS_FALSE : RS_TRUE;
        pstTmpFuncSwitch->IRISEnable = CheckFunctionBit(ps8FunctionCode, FcLen, FUNC_IRIS_BITINDEX);
        pstTmpFuncSwitch->KeyBoardEnable = CheckFunctionBit(ps8FunctionCode, FcLen, FUNC_KEYBOARD_BITINDEX);
        pstTmpFuncSwitch->JPEGEnable = CheckFunctionBit(ps8FunctionCode, FcLen, FUNC_JPEG_BITINDEX);
        pstTmpFuncSwitch->AreaEncodeEnable = CheckFunctionBit(ps8FunctionCode, FcLen, FUNC_AREA_ENCODE);
        pstTmpFuncSwitch->UseRes2M = CheckFunctionBit(ps8FunctionCode, FcLen, FUNC_USE_RES_2M);
        pstTmpFuncSwitch->UseParamControl = CheckFunctionBit(ps8FunctionCode, FcLen, FUNC_USE_PARAM_CONTROL);
        pstTmpFuncSwitch->IRCutOrder = CheckFunctionBit(ps8FunctionCode, FcLen, FUNC_IRCUT_ORDER);
        pstTmpFuncSwitch->IsNewAFDriverFlag = CheckFunctionBit(ps8FunctionCode, FcLen, FUNC_AFDRIVER_TYPE);
        pstTmpFuncSwitch->NewBallEnable = CheckFunctionBit(ps8FunctionCode, FcLen, FUNC_PTZ_VERSION);
        pstTmpFuncSwitch->WhiteBlackPointEnable = CheckFunctionBit(ps8FunctionCode, FcLen, FUNC_WHITE_BLACK_POINT);
#if defined(__PLATFORM_MTK_SSC335X__)
        pstTmpFuncSwitch->OneIRCutGpio = RS_TRUE;
#endif
#ifdef _SUPPORT_HKPROTOCOL_
        pstTmpFuncSwitch->HkProtocolEnable = CheckFunctionBit(ps8FunctionCode, FcLen, FUNC_HK_PROTOCOL);
#endif
        pstTmpFuncSwitch->DLFdFlag = CheckFunctionBit(ps8FunctionCode, FcLen, FUNC_DL_FD);
        pstTmpFuncSwitch->DFRestoreMaxFlag = CheckFunctionBit(ps8FunctionCode, FcLen, FUNC_DF_RESMAX);
#ifdef _SUPPORT_NETHDD_
        pstTmpFuncSwitch->NasEnable = CheckFunctionBit(ps8FunctionCode, FcLen, FUNC_NETHDD);
#endif
#ifdef _SUPPORT_NETWORK_P2PPUSH_
        pstTmpFuncSwitch->PushType = ps8FunctionCode[7];  
        if (pstTmpFuncSwitch->PushType >= PUSH_MAX)
        {
            pstTmpFuncSwitch->PushType = 0;
        }
#endif
        DEBUG("FunctionCode = %s", ps8FunctionCode);
    }
    else  
    {
        DEBUG("function code not take effect, earse it ...");
        rs_memset_s(stReadOnlyparam.FuncCodeUsedFlag, sizeof(stReadOnlyparam.FuncCodeUsedFlag), 0, sizeof(stReadOnlyparam.FuncCodeUsedFlag));
        rs_memset_s(stReadOnlyparam.FunctionCode, sizeof(stReadOnlyparam.FunctionCode), 0, sizeof(stReadOnlyparam.FunctionCode));
        isNeedWriteReadOnlyParam = RS_TRUE;
        pstTmpFuncSwitch->NTSCFormat = RS_TRUE;
#if __PLATFORM_MTK_SSC335X__
        pstTmpFuncSwitch->OneIRCutGpio = RS_TRUE;
#endif
    }

     
    ProductType::Instance()->ParseProductType((const RS_S8 *)&stReadOnlyparam.ProductType);

    /* parse function code for hardware,must be after ParseProductType  */
#ifdef _UI_5_0_
    if (stReadOnlyparam.FunctionParam.UseFuncFlag == FUNCTION_USE_MAGIC)
    {
        ProductType::Instance()->ParseHardwareFunctionParam((const RS_VOID *)&stReadOnlyparam.FunctionParam);
    }
#endif

    if (ProductType::Instance()->GetProductTypeInfo()->SensorIDConfirm)
    {
        stReadOnlyparam.FunctionParam.SensorTypeFunc = 0;
        isNeedWriteReadOnlyParam = RS_TRUE;
    }
    else if (ProductType::Instance()->GetProductTypeInfo()->AutoSensorCfg)
    {
        if (stReadOnlyparam.FunctionParam.SensorTypeFunc)
        {
            stReadOnlyparam.FunctionParam.SensorTypeFunc = 0;
            isNeedWriteReadOnlyParam = RS_TRUE;
        }
    }

#ifdef _UI_5_0_
    if ((stReadOnlyparam.FunctionParam.UseFuncFlag != FUNCTION_USE_MAGIC) || ProductType::Instance()->GetProductTypeInfo()->AutoSensorCfg)
#endif
    {
        RS_S8 s8SensorType[32] = {0};
        RS_S8 s8ChipType[32] = {0};
        ProductType::Instance()->GetSensorAndChipInfo(s8SensorType, s8ChipType);
        if ((0 != memcmp(stReadOnlyparam.SensorType, s8SensorType, sizeof(stReadOnlyparam.SensorType))) ||
            (0 != memcmp(stReadOnlyparam.ChipType, s8ChipType, sizeof(stReadOnlyparam.ChipType))))
        {
            DEBUG("sensor type from readonly param is invailed, fix it ...");
            rs_memcpy_s(stReadOnlyparam.SensorType, sizeof(stReadOnlyparam.SensorType), s8SensorType, sizeof(stReadOnlyparam.SensorType));
            rs_memcpy_s(stReadOnlyparam.ChipType, sizeof(stReadOnlyparam.ChipType), s8ChipType, sizeof(stReadOnlyparam.ChipType));
            isNeedWriteReadOnlyParam = RS_TRUE;
            isNeedReboot = RS_TRUE;
        }

#if defined(_SDK_SC338Q_64M_) || defined(_SDK_SC338Q_128M_)
        if (0 == strcmp(s8SensorType, "SC8238_4K") || 0 == strcmp(s8SensorType, "SC08C10"))
        {
            stReadOnlyparam.FunctionParam.IRCutFunc = 1;
            isNeedWriteReadOnlyParam = RS_TRUE;
        }
#endif
    }

    const FuncsFromProductType_t *pstFuncsFromProduct = ProductType::Instance()->GetFuncsFormProductType();

    
    if(pstFuncsFromProduct->MicAndLineEnable == RS_TRUE)
    {
        if(stReadOnlyparam.FunctionParam.AudioInFunc != 3 || stReadOnlyparam.FunctionParam.AudioOutFunc != 3)
        {
            stReadOnlyparam.FunctionParam.AudioInFunc = 3;
            stReadOnlyparam.FunctionParam.AudioOutFunc = 3;
            isNeedWriteReadOnlyParam = RS_TRUE;
        }  
    }

    if (pstFuncsFromProduct->ApertureType == 0)
    {
#if defined(_SDK_SC338Q_64M_) || defined(_SDK_SC338Q_128M_) || defined(_SDK_NT98528_)
        if (0 == strcmp(stReadOnlyparam.SensorType, "SC8238_4K"))
        {
            pstTmpFuncSwitch->ApertureType = pstFuncsFromProduct->ZoomFocusEnable == 1 ? 1 : 0;
        }
        else
#endif
        {
            pstTmpFuncSwitch->ApertureType = 0;
        }
    }
    else
    {
        pstTmpFuncSwitch->ApertureType = 3;
    }

    CDEBUG(DBG_COLOR_GREEN, "SensorType:[%s] pstTmpFuncSwitch->ApertureType=%d", stReadOnlyparam.SensorType, pstTmpFuncSwitch->ApertureType);

#if defined(_SDK_SC30KQ_128M_) || defined(_SDK_SC338Q_64M_) || defined(_SDK_NT98529_) ||\
    defined(_SDK_NT98525_) || defined(__PLATFORM_MTK_SSC379G__) || defined(__PLATFORM_NT9853X__)
    pstTmpFuncSwitch->MicAndLineEnable = pstFuncsFromProduct->MicAndLineEnable;
#endif
    pstTmpFuncSwitch->MicInEnable = pstFuncsFromProduct->MicInEnable;
    pstTmpFuncSwitch->PirEnable = pstFuncsFromProduct->PirEnable;
    pstTmpFuncSwitch->FloodLightFlag = pstFuncsFromProduct->FloodLightFlag;
    pstTmpFuncSwitch->SMDFloodLightFlag = pstFuncsFromProduct->SMDFloodLightFlag;
    pstTmpFuncSwitch->AudioAlarmFlag = pstFuncsFromProduct->AudioAlarmFlag;
    pstTmpFuncSwitch->EnforcerLightEnable = pstFuncsFromProduct->EnforcerLightEnable;
    pstTmpFuncSwitch->WifiEnable = pstFuncsFromProduct->WifiEnable;
	pstTmpFuncSwitch->SupportWifiOn56x = pstFuncsFromProduct->SupportWifiOn56x;
    pstTmpFuncSwitch->AutoFocusEnable = pstFuncsFromProduct->AutoFocusEnable ? RS_TRUE : pstTmpFuncSwitch->AutoFocusEnable;
    pstTmpFuncSwitch->ZoomFocusEnable = pstFuncsFromProduct->ZoomFocusEnable;
    pstTmpFuncSwitch->SupportDefogFan = pstFuncsFromProduct->SupportDefogFan;
    pstTmpFuncSwitch->SupportMcuDome = pstFuncsFromProduct->SupportMcuDome;
    pstTmpFuncSwitch->SwCDSProtectFlag = pstFuncsFromProduct->SwCDSProtectFlag ? RS_TRUE : pstTmpFuncSwitch->SwCDSProtectFlag;
#ifndef _SUPPORT_DEV_AUTOTEST_
    pstTmpFuncSwitch->RecToFileEnable = pstFuncsFromProduct->RecToFileEnable ? RS_TRUE : pstTmpFuncSwitch->RecToFileEnable;
#endif
    pstTmpFuncSwitch->BackwardMirror = pstFuncsFromProduct->BackwardMirror;
    pstTmpFuncSwitch->IsChipZoomEnable = pstFuncsFromProduct->IsChipZoomEnable;
    pstTmpFuncSwitch->FishEyeResolutionEnable = pstFuncsFromProduct->FishEyeResolutionEnable ? RS_TRUE : pstTmpFuncSwitch->FishEyeResolutionEnable;
    pstTmpFuncSwitch->DoubleEyeEnable = pstFuncsFromProduct->DoubleEyeEnable;
    pstTmpFuncSwitch->FishEyeEnable = pstFuncsFromProduct->FishEyeEnable;
    pstTmpFuncSwitch->IPC4KEnable = pstFuncsFromProduct->IPC4KEnable;
    pstTmpFuncSwitch->BoxBoltIpcFlag = pstFuncsFromProduct->BoxBoltIpcFlag;
    pstTmpFuncSwitch->HidenGPIOAuto = pstFuncsFromProduct->HidenGPIOAuto;
    pstTmpFuncSwitch->IOtriggerEnable = pstFuncsFromProduct->IOtriggerEnable;
    pstTmpFuncSwitch->Box485Enable = pstFuncsFromProduct->Box485Enable;
    pstTmpFuncSwitch->AudioShowFlag = pstFuncsFromProduct->AudioShowFlag;
    pstTmpFuncSwitch->DualTalkEnable = pstFuncsFromProduct->DualTalkEnable ? RS_TRUE : pstTmpFuncSwitch->DualTalkEnable;
    pstTmpFuncSwitch->ReFactoryEnable = pstFuncsFromProduct->ReFactoryEnable ? RS_TRUE : pstTmpFuncSwitch->ReFactoryEnable;
    pstTmpFuncSwitch->LEDType = pstFuncsFromProduct->LEDType;
    pstTmpFuncSwitch->LED1ControlType = pstFuncsFromProduct->LED1ControlType;
    pstTmpFuncSwitch->LED2ControlType = pstFuncsFromProduct->LED2ControlType;
    pstTmpFuncSwitch->WarmLightEnable = pstFuncsFromProduct->WarmLightEnable;
    pstTmpFuncSwitch->WarmLightControlType = pstFuncsFromProduct->WarmLightControlType;
    pstTmpFuncSwitch->WhiteLightControlType = pstFuncsFromProduct->WhiteLightControlType;
    pstTmpFuncSwitch->KeyBoardEnable = pstFuncsFromProduct->KeyBoardEnable ? RS_TRUE : pstTmpFuncSwitch->KeyBoardEnable;
    pstTmpFuncSwitch->IRISEnable = pstFuncsFromProduct->IRISEnable ? RS_TRUE : pstTmpFuncSwitch->IRISEnable;
    pstTmpFuncSwitch->IRCutOrder = pstFuncsFromProduct->IRCutOrder ? RS_TRUE : pstTmpFuncSwitch->IRCutOrder;
    pstTmpFuncSwitch->DFRestoreMaxFlag = pstFuncsFromProduct->DFRestoreMaxFlag ? RS_TRUE : pstTmpFuncSwitch->DFRestoreMaxFlag;
    pstTmpFuncSwitch->WirelessEnable = pstFuncsFromProduct->WirelessEnable;
    pstTmpFuncSwitch->LensType = pstFuncsFromProduct->LensType;
    pstTmpFuncSwitch->SupportAdcPhotosensoFlag = pstFuncsFromProduct->SupportAdcPhotosensoFlag;
    pstTmpFuncSwitch->S32rsFocusLens = pstFuncsFromProduct->S32rsFocusLens;
    pstTmpFuncSwitch->S32rsDomeDimensionsSize = pstFuncsFromProduct->S32rsDomeDimensionsSize;

    pstTmpFuncSwitch->RedBlueLightEnable = pstFuncsFromProduct->RedBlueLightEnable;
    pstTmpFuncSwitch->WarmLightControlType2 = pstFuncsFromProduct->WarmLightControlType2;
	pstTmpFuncSwitch->CGJFlag = pstFuncsFromProduct->CGJFlag ? RS_TRUE : pstTmpFuncSwitch->CGJFlag;
	pstTmpFuncSwitch->DoorBellFlag = pstFuncsFromProduct->DoorBellFlag;

	pstTmpFuncSwitch->u8IOAlarmInNum = pstFuncsFromProduct->u8IOAlarmInNum == 0xf ? 0: pstFuncsFromProduct->u8IOAlarmInNum;
	pstTmpFuncSwitch->u8IOAlarmOutNum = pstFuncsFromProduct->u8IOAlarmOutNum == 0xf ? 0: pstFuncsFromProduct->u8IOAlarmInNum;
	

#if defined(_SDK_SC338G_128M_) || defined(_SDK_SC339G_128M_)
    pstTmpFuncSwitch->SC338GFlag = pstFuncsFromProduct->SC338GFlag;
#endif
    pstTmpFuncSwitch->SupportFullColorMode = pstFuncsFromProduct->SupportFullColorMode;
    if ((RS_TRUE == pstTmpFuncSwitch->ZoomFocusEnable) && (RS_FALSE == pstTmpFuncSwitch->IsNewAFDriverFlag))
    {
        DEBUG("fast zoom not take effect, fix it ...");
        SET_BIT(&stReadOnlyparam.FunctionCode[0], FUNC_AFDRIVER_TYPE);
        if (strcmp(stReadOnlyparam.FuncCodeUsedFlag, cps8FuncCodeMagic) != 0)
        {
            rs_memset_s(stReadOnlyparam.FuncCodeUsedFlag, sizeof(stReadOnlyparam.FuncCodeUsedFlag), 0, sizeof(stReadOnlyparam.FuncCodeUsedFlag));
            rs_sprintf_s(stReadOnlyparam.FuncCodeUsedFlag, sizeof(stReadOnlyparam.FuncCodeUsedFlag), "%s", cps8FuncCodeMagic);
        }
        isNeedWriteReadOnlyParam = RS_TRUE;
        isNeedReboot = RS_TRUE;
    }

    if (pstTmpFuncSwitch->DualTalkEnable == RS_TRUE && pstTmpFuncSwitch->AudioShowFlag == RS_FALSE)
    {
         
        pstTmpFuncSwitch->AudioShowFlag = RS_TRUE;
    }

    if (pstTmpFuncSwitch->DFRestoreMaxFlag == RS_TRUE && pstTmpFuncSwitch->IsNewAFDriverFlag == RS_TRUE &&
        pstTmpFuncSwitch->IsChipZoomEnable == RS_TRUE)
    {
        pstTmpFuncSwitch->IsChipZoomEnable = RS_FALSE;
    }

     
    pstTmpFuncSwitch->IECustomer = CUSTOMER_NORMAL;
    pstTmpFuncSwitch->CurLanguage = LANGUAGE_ENGLISH;
    pstTmpFuncSwitch->LanguageMask = LANGUAGE_MASK;
    pstTmpFuncSwitch->LanguageMaskExtend = LANGUAGE_MASK_EX;

    if (strcmp(stReadOnlyparam.CustomTypeUsedFlag, cps8CustomMagic) == 0)  
    {
        RS_U32 Custom = 0;
        RS_U32 CurLang = 0;
        RS_U32 Language = 0;
        RS_U32 LanguageExtend = 0;
        if (GetCustomAndLang(stReadOnlyparam.CustomType, &Custom, &CurLang, &Language, &LanguageExtend) == RS_TRUE)
        {
            pstTmpFuncSwitch->IECustomer = Custom;
            pstTmpFuncSwitch->CurLanguage = CurLang;
            pstTmpFuncSwitch->LanguageMask = Language;
            pstTmpFuncSwitch->LanguageMaskExtend = LanguageExtend;
        }
    }

	
	if (!ProductCategoryManage::Instance()->ParseProductCategoryConfig())
	{
        DEBUG("ParseProductCategoryConfig failed!, please check config file!");
        exit(0);
    }

     
    if (RS_FALSE == pIpcJParmManage().LoadConfigFile())
    {
        DEBUG("LoadConfig failed!, please check config file!");
        exit(0);
    }

	std::string cloudDomain = ProductCategoryManage::Instance()->GetProductCategoryInfo(PC_Cloud_SERVICE_DOMAIN_NAME);
	if(!cloudDomain.empty())
	{
		rs_memset_s(pstTmpFuncSwitch->cloud_server_domain, sizeof(pstTmpFuncSwitch->cloud_server_domain), 0, sizeof(pstTmpFuncSwitch->cloud_server_domain));
        rs_strcpy_s(pstTmpFuncSwitch->cloud_server_domain, sizeof(pstTmpFuncSwitch->cloud_server_domain), cloudDomain.c_str());
	}
			
    
	if(strlen(stReadOnlyparam.ProductCode) && !IsInvalidchar(stReadOnlyparam.ProductCode, sizeof(stReadOnlyparam.ProductCode)))
	{
		rs_memset_s(pstTmpFuncSwitch->product_code, sizeof(pstTmpFuncSwitch->product_code), 0, sizeof(pstTmpFuncSwitch->product_code));
        rs_strcpy_s(pstTmpFuncSwitch->product_code, sizeof(pstTmpFuncSwitch->product_code), stReadOnlyparam.ProductCode);
	}

	if(strlen(stReadOnlyparam.CustomerCode) && !IsInvalidchar(stReadOnlyparam.CustomerCode, sizeof(stReadOnlyparam.CustomerCode)))
	{
		 rs_memset_s(pstTmpFuncSwitch->cloud_device_customer, sizeof(pstTmpFuncSwitch->cloud_device_customer), 0, sizeof(pstTmpFuncSwitch->cloud_device_customer));
	     rs_strcpy_s(pstTmpFuncSwitch->cloud_device_customer, sizeof(pstTmpFuncSwitch->cloud_device_customer), stReadOnlyparam.CustomerCode);
	}

    pstTmpFuncSwitch->RtspEnable = RS_TRUE;
    pstTmpFuncSwitch->OnvifEnable = RS_TRUE;
#ifdef _SUPPORT_EMAIL_
    pstTmpFuncSwitch->EmailEnable = RS_TRUE;
#endif
#ifdef _SUPPORT_DDNS_
    pstTmpFuncSwitch->DdnsEnable = RS_TRUE;
#endif
    pstTmpFuncSwitch->UpnpEnable = RS_TRUE;
    pstTmpFuncSwitch->DstEnable = RS_TRUE;
    pstTmpFuncSwitch->NtpEnable = RS_TRUE;
    pstTmpFuncSwitch->IRCutEnable = RS_TRUE;
    pstTmpFuncSwitch->LogEnable = RS_TRUE;
    pstTmpFuncSwitch->P2pType = 7;
    pstTmpFuncSwitch->PushType = RS_TRUE;
    pstTmpFuncSwitch->WorkModeEnalbe = RS_TRUE;

     
#if defined(_SDK_SC327DE_128M_) || defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC379G__) || \
    defined(__PLATFORM_MTK_SSC335X__) || defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_AX620__) || \
    defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_NT9853X__)
    pstTmpFuncSwitch->AlarmStreamEnable = RS_TRUE;
#endif
#if defined(SUPPORT_VE_VIRTUAL_I)
    pstTmpFuncSwitch->VirtualIFrameEnable = RS_TRUE;
#endif
    pstTmpFuncSwitch->BLCSliderEnable = RS_TRUE;
    pstTmpFuncSwitch->AGCSliderEnable = RS_TRUE;
    pstTmpFuncSwitch->UseParamControl = RS_TRUE;

#ifndef _SDK_FLASH_8M_
#if defined(__PLATFORM_MTK_SSC335X__) || defined(__PLATFORM_NT9856X__)
    pstTmpFuncSwitch->IPFilterFlag = RS_FALSE;
#else
    pstTmpFuncSwitch->IPFilterFlag = RS_TRUE;
#endif
    pstTmpFuncSwitch->HttpsEnable = RS_TRUE;
#endif

#ifdef _SUPPORT_FTP_
    pstTmpFuncSwitch->FtpEnable = RS_TRUE;
#endif

#ifdef _SUPPORT_CLOUDSTORAGE_
    pstTmpFuncSwitch->DropBoxEnable = RS_TRUE;
#endif

#ifdef _SUPPORT_SNMPD_
    pstTmpFuncSwitch->SnmpEnable = RS_TRUE;
#endif

#ifdef _SUPPORT_AUDIODETECTION_
#if defined(__PLATFORM_MTK_SSC335X__)
    pstTmpFuncSwitch->SoundDetectionEnable = RS_FALSE;
#elif defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__) || \
    defined(__PLATFORM_AX620__) || defined(__PLATFORM_MTK_SSC369G__) || \
    defined(__PLATFORM_NT9856X__) || defined(__PLATFORM_MTK_SSC379G__) || \
    defined(__PLATFORM_NT9853X__)
    pstTmpFuncSwitch->SoundDetectionEnable = RS_FALSE;
    if (ProductType::Instance()->GetProductTypeInfo()->sensorType[0] == SENSOR_OV12895_9M)
    {
        pstTmpFuncSwitch->SupportRSD = RS_FALSE;
    }
    else
    {
#if !defined(__PLATFORM_MTK_SSC369G__) && !defined(__PLATFORM_NT9856X__)
        pstTmpFuncSwitch->SupportRSD = pstTmpFuncSwitch->AudioShowFlag;
#endif
    }
#else
    pstTmpFuncSwitch->SoundDetectionEnable = RS_FALSE;
#endif
#endif

	#if defined(__PLATFORM_NT9856X__)
	pstTmpFuncSwitch->SoundDetectionEnable = RS_FALSE;
	#endif

    pstTmpFuncSwitch->c32UserNameFlag = RS_TRUE;
    pstTmpFuncSwitch->c32PasswordFlag = RS_TRUE;

    pstTmpFuncSwitch->MotionSearchFlag = RS_TRUE;

#if defined(__PLATFORM_MTK_SSC335X__)
    pstTmpFuncSwitch->JPEGEnable = RS_FALSE;
#else
    pstTmpFuncSwitch->JPEGEnable = RS_TRUE;
#endif

#ifndef _SUPPORT_EXTERMAL_IRLED_
    pstTmpFuncSwitch->IRlightEnable = RS_TRUE;
#endif
    pstTmpFuncSwitch->IsNeedFlip = RS_FALSE;

#ifdef __RS_DOME__
    pstTmpFuncSwitch->IsRsDomeProduct = RS_TRUE;
    pstTmpFuncSwitch->AudioShowFlag = RS_TRUE;
    pstTmpFuncSwitch->NewBallEnable = RS_TRUE;
    pstTmpFuncSwitch->SupportDigitalAntiShake = RS_FALSE; 
#if defined(_SDK_NT98525_)
    if (ProductType::Instance()->GetProductTypeInfo()->sensorType[0] == SENSOR_SC4210)
    {
        pstTmpFuncSwitch->IsNeedFlip = RS_FALSE;
    }
    else if (ProductType::Instance()->GetProductTypeInfo()->sensorType[0] == SENSOR_SC200AI)
    {
        pstTmpFuncSwitch->IsNeedFlip = RS_TRUE;
    }
    else if (ProductType::Instance()->GetProductTypeInfo()->sensorType[0] == SENSOR_IMX307_2M)
    {
        if (pstTmpFuncSwitch->S32rsDomeDimensionsSize == 2) // DOME_DIMENSIONS_SIZE_5
        {
            pstTmpFuncSwitch->IsNeedFlip = RS_TRUE;
        }
    }
#elif defined(_SDK_NT98528_)
    if (ProductType::Instance()->GetProductTypeInfo()->sensorType[0] == SENSOR_SC8238_4K)
    {
        pstTmpFuncSwitch->IsNeedFlip = RS_FALSE;
        pstTmpFuncSwitch->SupportTracking = RS_TRUE;
    }
    else if (ProductType::Instance()->GetProductTypeInfo()->sensorType[0] == SENSOR_SC200AI)
    {
        pstTmpFuncSwitch->IsNeedFlip = RS_TRUE;
        pstTmpFuncSwitch->SupportPTZLinkage = RS_TRUE;
        pstTmpFuncSwitch->SupportTracking = RS_TRUE;
    }
    else if (ProductType::Instance()->GetProductTypeInfo()->sensorType[0] == SENSOR_IMX307_2M)
    {
        if (pstTmpFuncSwitch->S32rsDomeDimensionsSize == 2) // DOME_DIMENSIONS_SIZE_5
        {
            pstTmpFuncSwitch->IsNeedFlip = RS_TRUE;
        }
        pstTmpFuncSwitch->SupportPTZLinkage = RS_TRUE;
        pstTmpFuncSwitch->SupportTracking = RS_TRUE;
    }
    else if (ProductType::Instance()->GetProductTypeInfo()->sensorType[0] == SENSOR_OS05A20)
    {
        pstTmpFuncSwitch->IsNeedFlip = RS_TRUE;
        pstTmpFuncSwitch->SupportPTZLinkage = RS_TRUE;
        pstTmpFuncSwitch->SupportTracking = RS_TRUE;
    }
#elif defined(_SDK_NT98529_) && defined(_SDK_MEM_768M_)
    if(ProductType::Instance()->GetProductTypeInfo()->sensorType[0] == SENSOR_OS08C10)
    {
        pstTmpFuncSwitch->IsNeedFlip = RS_TRUE;
        pstTmpFuncSwitch->SupportPTZLinkage = RS_TRUE;
        pstTmpFuncSwitch->SupportTracking = RS_TRUE;
    }
#elif defined(_SDK_NT98529_)
    if (ProductType::Instance()->GetProductTypeInfo()->sensorType[0] == SENSOR_SC4210)
    {
        pstTmpFuncSwitch->IsNeedFlip = RS_FALSE;
    }
#elif defined(__PLATFORM_MTK_SSC379G__)
		pstTmpFuncSwitch->ApertureType = 0;
        pstTmpFuncSwitch->SupportMcuDome = RS_TRUE;
        pstTmpFuncSwitch->SupportTracking = RS_TRUE;
        pstTmpFuncSwitch->SupportPTZLinkage = RS_TRUE;
#endif
    RS_BOOL bMcuDome = CheckMcuSerialConnect() ? RS_TRUE : RS_FALSE;

    if(bMcuDome == RS_FALSE)
	{
		
		bMcuDome = (pstTmpFuncSwitch->SupportMcuDome)? pstTmpFuncSwitch->SupportMcuDome:bMcuDome;
		DEBUG("\033[1;31;40m<%s>(%d)[ljr][ bMcuDome=%d ]\033[0m\n", __func__, __LINE__, bMcuDome);
	}
    if (bMcuDome)
    {
        if (0 == strcmp(stReadOnlyparam.SensorType, "SC200AI"))
        {
            pstTmpFuncSwitch->SupportPIRIS = RS_FALSE;
        }
        else
        {
            pstTmpFuncSwitch->SupportPIRIS = RS_TRUE;
        }

        pstTmpFuncSwitch->u8IOAlarmInNum = 1;
        pstTmpFuncSwitch->u8IOAlarmOutNum = 1;
        pstTmpFuncSwitch->SwCDSProtectFlag = RS_TRUE;
#if defined(_SDK_NT98525_) || defined(_SDK_NT98528_) || defined(_SDK_NT98529_)
        pstTmpFuncSwitch->IRlightEnable = RS_TRUE;
#endif
        pstTmpFuncSwitch->AutoFocusEnable = RS_FALSE;
        pstTmpFuncSwitch->ZoomFocusEnable = RS_FALSE;
    }
    else
    {
        pstTmpFuncSwitch->u8IOAlarmInNum = 0;
        pstTmpFuncSwitch->u8IOAlarmOutNum = 0;
        pstTmpFuncSwitch->IRlightEnable = RS_TRUE;
        pstTmpFuncSwitch->HidenGPIOAuto = RS_TRUE;
    }

#ifdef _SUPPORT_RS_FOCUS_
    if (!bMcuDome && pstTmpFuncSwitch->S32rsFocusLens != parmdfYt30028FblenFg_4 && pstTmpFuncSwitch->S32rsFocusLens != parmdfYt30033FblenFg_5)
    {
        pstTmpFuncSwitch->S32rsFocusLens = parmdfYt30028FblenFg_4; 
        DEBUG("\e[1;31m not muc dome Lens type err!!!! default parmdfYt30028FblenFg_4!!!!!!\e[0m");
    }

    if (!bMcuDome && (pstTmpFuncSwitch->S32rsFocusLens == parmdfYt30028FblenFg_4 || pstTmpFuncSwitch->S32rsFocusLens == parmdfYt30033FblenFg_5))
    {
        pstTmpFuncSwitch->SupportRSFocus = RS_FALSE;
    }
    else
    {
        pstTmpFuncSwitch->SupportRSFocus = RS_TRUE;
    }
#endif

    pstTmpFuncSwitch->SupportNoMcuDome = bMcuDome ? RS_FALSE : RS_TRUE;
#else
    pstTmpFuncSwitch->IRlightEnable = RS_TRUE;
#endif

    pstTmpFuncSwitch->IRlightTime = RS_TRUE;

#if !defined(__PLATFORM_MTK_SSC327DE__)
    pstTmpFuncSwitch->HLCEnable = RS_TRUE;
#endif
#ifdef _UI_5_0_
#ifdef _SUPPORT_AACHANDLE_
    pstTmpFuncSwitch->SupportAacEncoder = RS_TRUE;
#else
    pstTmpFuncSwitch->SupportAacEncoder = RS_FALSE;
#endif
#endif
    pstTmpFuncSwitch->MulticastEnable = RS_TRUE;
    pstTmpFuncSwitch->AntiFlicker = RS_TRUE;

    pstTmpFuncSwitch->IECustomer = _IE_CUSTOMER_;
    DEBUG("\e[1;31m _IE_CUSTOMER_ = %d\e[0m", pstTmpFuncSwitch->IECustomer);

#if defined(_SUPPORT_INT_V3_)
#if !defined(_SDK_SC30KD_64M_)
    if (pstTmpFuncSwitch->RecToFileEnable)
    {
        pstTmpFuncSwitch->SupportAIv2Analisys = RS_TRUE;
    }
#endif
#endif

#if defined(_SUPPORT_INT_V3_) &&                                               \
    (defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC379G__) || \
     defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_MTK_SSC369G__) ||     \
     defined(__PLATFORM_NT9856X__) || defined(__PLATFORM_NT9853X__))
    pstTmpFuncSwitch->SupportNewAIDetectType = RS_TRUE;
#endif

    pstTmpFuncSwitch->SupportAnswer = RS_TRUE;
    pstTmpFuncSwitch->SupportEmail = RS_FALSE;
    pstTmpFuncSwitch->SupportCertificate = RS_TRUE;
    pstTmpFuncSwitch->SupportSpuerPwd = RS_TRUE;
#if defined(_SUPPORT_INT_V3_)
    pstTmpFuncSwitch->SupportAIFuncSchedule = RS_FALSE;
#endif

     
#ifdef _SUPPORT_CUSTOM_CONFIG_
    RS_U32 CustomCfg = 0;
    RS_U32 CurLangCfg = 0;
    RS_U32 LanguageCfg = 0;
    RS_U32 LanguageExtendCfg = 0;

    CustomConfig::Instance()->setCustom(pstTmpFuncSwitch->IECustomer);
    CustomConfig::Instance()->parseCustomConfig();

    if(pstTmpFuncSwitch->IECustomer != CUSTOMER_NORMAL)//23
    {
        if(GetCustomAndLang(const_cast<char *>(CustomConfig::Instance()->getCustomDefParam()->ReadOnlyparam_t_CustomType), \
        &CustomCfg, &CurLangCfg, &LanguageCfg, &LanguageExtendCfg) == RS_TRUE)
        {
            pstTmpFuncSwitch->IECustomer = CustomCfg;
            pstTmpFuncSwitch->CurLanguage = CurLangCfg;
            pstTmpFuncSwitch->LanguageMask = LanguageCfg;
            pstTmpFuncSwitch->LanguageMaskExtend = LanguageExtendCfg;
        }	

        CustomConfig::Instance()->setLanguage(CurLangCfg, LanguageCfg, LanguageExtendCfg);

        DEBUG("IECustomer:%d, CurLanguage:%d, LanguageMask:%X, LanguageMaskExtend:%X", \
            pstTmpFuncSwitch->IECustomer, CurLangCfg, LanguageCfg, LanguageExtendCfg);
    }
    pstTmpFuncSwitch->Func_Shield_H265 = (CustomConfig::Instance()->getCustomDefParam()->Func_Shield_H265) ? RS_TRUE : RS_FALSE;

#ifdef _SUPPORT_IPEYE_
    pstTmpFuncSwitch->IPEYEEnable = RS_FALSE;
#endif

    pstTmpFuncSwitch->SupportHttpMjpeg = RS_FALSE;

#ifdef _SUPPORT_SPECOHTTP_
    pstTmpFuncSwitch->SpecoEnable = RS_FALSE;
#endif
#ifdef _SUPPORT_INT_V3_
    pstTmpFuncSwitch->IntelligentPlusPIR = RS_FALSE;

#endif
#ifdef _SUPPORT_URMETHTTP_
    pstTmpFuncSwitch->UrmetHttpEnable = RS_FALSE;
#endif
#ifdef _SUPPORT_FTPUPGRADE_
    pstTmpFuncSwitch->FtpUpgradeEnable =  RS_FALSE;
#endif

    pstTmpFuncSwitch->MotionHalfBlock = RS_FALSE;
    pstTmpFuncSwitch->WaterMarkEnable = RS_FALSE;
    pstTmpFuncSwitch->FTPVideoEnable = RS_FALSE;
    pstTmpFuncSwitch->BlackWhiteColorEnable = RS_FALSE;
    pstTmpFuncSwitch->SupportUPnPDiscover = RS_FALSE;
    pstTmpFuncSwitch->JPEGEnable = pstTmpFuncSwitch->JPEGEnable;
    pstTmpFuncSwitch->IRlightEnable = pstTmpFuncSwitch->IRlightEnable;
    pstTmpFuncSwitch->MotionSearchFlag = pstTmpFuncSwitch->MotionSearchFlag;

    pstTmpFuncSwitch->IRlightTime = pstTmpFuncSwitch->IRlightTime;

    pstTmpFuncSwitch->HttpsEnable = pstTmpFuncSwitch->HttpsEnable;

#ifdef _SUPPORT_LILINHTTP_
    pstTmpFuncSwitch->LilinEnable = RS_TRUE;
#endif

#ifdef _SUPPORT_NETWORK_IPV6_
    pstTmpFuncSwitch->IPV6Enable = RS_FALSE;
#endif
    pstTmpFuncSwitch->HttpSnapCurRes = RS_FALSE;
    pstTmpFuncSwitch->SupportHDPROFlickerCtrl = RS_FALSE;
    pstTmpFuncSwitch->SupportSirenAudioType = RS_FALSE;

#endif
#ifdef _SUPPORT_MOTIONSEARCH_
    pstTmpFuncSwitch->MotionSearchFlag = RS_TRUE;
#endif
#ifdef _SUPPORT_SDCAPTURE_
    pstTmpFuncSwitch->SupportImageSearch = RS_TRUE;
#endif
#ifdef _SUPPORT_NETHDD_
    pstTmpFuncSwitch->NasEnable = RS_TRUE;
#endif

#ifdef _SUPPORT_NETWORK_IPV6_
    pstTmpFuncSwitch->IPV6Enable = RS_TRUE;
#endif

#ifdef _SUPPORT_FTPUPGRADE_
    pstTmpFuncSwitch->FtpUpgradeEnable = RS_TRUE;
#endif

#if defined (__PLATFORM_NT9856X__) &&  defined(_SDK_NT98566_)
	pstTmpFuncSwitch->SupportLullaby = RS_TRUE;
	pstTmpFuncSwitch->SupportBabyMode = RS_TRUE;
    pstTmpFuncSwitch->SupportInprivateMode = RS_TRUE;
    pstTmpFuncSwitch->LedStatuMode = pstFuncsFromProduct->LedStatuMode;
    pstTmpFuncSwitch->SupportPTZ = pstFuncsFromProduct->SupportPTZ;
#elif defined(_SDK_NT98566_F16M_)
    pstTmpFuncSwitch->SupportInprivateMode = RS_FALSE;
#elif defined(__PLATFORM_NT9853X__)
    pstTmpFuncSwitch->SupportInprivateMode = pstTmpFuncSwitch->DoorBellFlag ? RS_FALSE : RS_TRUE;
#else 
    pstTmpFuncSwitch->SupportInprivateMode = RS_TRUE;
#endif

    if (isNeedWriteReadOnlyParam == RS_TRUE)
    {
        pIpcJParmManage().readonly_param()->WriteBackupParam(&stReadOnlyparam);
        if (isNeedReboot == RS_TRUE)
        {
            DEBUG("system will reboot in 2 seconds ...");
            sleep(2);
            Cmder::system("reboot -f");
        }
    }

    if (pstTmpFuncSwitch->AudioAlarmFlag)
        Update_SirenData();

    pstTmpFuncSwitch->SupportRoi = RS_FALSE;
}

RS_VOID MainThread::RestoreFactory()
{
    
    ALARM_INFO_S stAlarmInfo;
    rs_memset_s(&stAlarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
    stAlarmInfo.AlarmType = DEVSTATUS_REPORT_E;
    stAlarmInfo.RebootResCode = REBOOT_CODE_UNDEF;
	newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
    m_bSystemReboot = RS_TRUE;

#if defined(_SUPPORT_AACONSOLE_) && !defined(__PLATFORM_AX620__)
    if (pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable)
    {
        OperationAFManager::Instance()->Get(0)->Rs_AF_AAConsole();
    }
#endif

	MainThread::Instance()->StopMainThread();	
    pIpcJParmManage().DefaultAllParam();
    std::vector<unsigned int> DefaultScheduleVec;
    for (int index = IpcSysJsonPara::TYPE_SCHEDULE_IMAGE; index < IpcSysJsonPara::TYPE_SCHEDULE_MAX; index++)
    {
        DefaultScheduleVec.clear();
        pIpcJParmManage().GetDefaultScheduleVec((IpcSysJsonPara::DefaultScheduleType)index, DefaultScheduleVec);
        
        for(int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
            pIpcJParmManage().DefaultScheduleParameter(DefaultScheduleVec, s32Chn);
        }
    }

    if (pIpcJParmManage().getFuncSwitch()->LogEnable)
    {
        IpcLog_t log{};
        log.MainType = LOG_SYSTEM;
        log.SubType = SYS_DEFAULT;
        log.Operation = SYSTEM_DEFAULT;
        Log::Instance()->WriteLog(log);
    }
#ifdef _SUPPORT_NETWORK_WIFI_56X_
	if(pIpcJParmManage().getFuncSwitch()->SupportWifiOn56x)
	{
		SGVector<char> device_param(sizeof(RsIpcDeviceParam_t), 0x0);
		if(!FlashManage::Instance()->ReadFlash(FlashManage::MainNormalParam_E, (RS_VOID *)device_param.data(), device_param.size()))
		{
			DEBUG("param_type:[%d] read error, default all param ...",FlashManage::MainNormalParam_E);
			return ;
		}
		
		RsIpcDeviceParam_t * pstIpcDeviceParam = (RsIpcDeviceParam_t *)device_param.data();
		rs_memset_s(pstIpcDeviceParam->ssid_after_autotest, sizeof(pstIpcDeviceParam->ssid_after_autotest), 0, sizeof(pstIpcDeviceParam->ssid_after_autotest));
		rs_memset_s(pstIpcDeviceParam->psk_after_autotest, sizeof(pstIpcDeviceParam->psk_after_autotest), 0, sizeof(pstIpcDeviceParam->psk_after_autotest));

		rs_memcpy_s(device_param.data(), device_param.size(), pstIpcDeviceParam, sizeof(RsIpcDeviceParam_t));
		if(!FlashManage::Instance()->WriteFlash( FlashManage::MainNormalParam_E , device_param.data(),sizeof(RsIpcDeviceParam_t)))
		{
			DEBUG("write flash failed!");
			return;
		}
		//sync();
	}
#endif	
    DEBUG("System is recovering original\n");

    if (pIpcJParmManage().getFuncSwitch()->LogEnable)
    {
        Log::Instance()->ClearLog();
    }

    CDEBUG(DBG_COLOR_RED, "A master reset is about to restart ...");
    RebootSystem();
}

RS_VOID MainThread::StartRecordThread()
{
    if (pIpcJParmManage().getFuncSwitch()->RecToFileEnable == RS_TRUE && NULL != CRecordManage::Instance())
    {
        CRecordManage::Instance()->EnableRecord(RCB_MODIFY_SYSPARA);
        if (pIpcJParmManage().getFuncSwitch()->SupportImageSearch)
        {
            CRecordManage::Instance()->EnableCapture();
        }
    }
}

RS_VOID MainThread::StopRecordThread()
{
    if (pIpcJParmManage().getFuncSwitch()->RecToFileEnable == RS_TRUE && NULL != CRecordManage::Instance())
    {
        CRecordManage::Instance()->DisableRecord(RCB_MODIFY_SYSPARA);
        if (pIpcJParmManage().getFuncSwitch()->SupportImageSearch)
        {
            CRecordManage::Instance()->DisableCapture();
        }
    }
}

typedef enum
{
    FIRST_ATTR = 0,
    RESET_ALG_DATA = 1,
    RESETEVENTCNT,
    UPDATEHDDSTATUS,
    PROCESSSDCARDSPACELIMIT,
    PROCESSSRECORD,
    CHECKRECORDSCHEDULE,
    GETMEMORYUSAGE,
    REBOOTSYSTEM,
    CHECKONVIFSERVERSTATUS,
    PROCESSDSTTIME,
    NTPUPDATETIME,
    PROCESSLOGCACHETIMEOUT,
    AUTOMAINTAIN,
    FUNTION_MAX
} RunWhere;

RS_VOID MainThread::CheckConnectionCounts()
{
	int ret = hl::socket::server_limit::instance().get_connection_count();
    int maxcount = 200;
    #ifdef __PLATFORM_MTK_SSC369G__
        maxcount = 500;
    #endif
    DEBUG("maxcount :%d, Check Connection Counts [%d]!!", maxcount, ret);
	if((ret > maxcount) && (m_sysLogInfoType != E_SYS_LOGINFO_TYPE_ConnectionCountException))
	{
		m_sysLogInfoType = (int)E_SYS_LOGINFO_TYPE_ConnectionCountException;
        m_apidetection = 1;
		DelayRebootSystem(1);
	}
}

RS_VOID MainThread::Run()
{
	pthread_mutex_lock(&blockLock);
	struct timespec stCurTime {};
    clock_gettime(CLOCK_MONOTONIC, &stCurTime);
    //blockDetectLastWorkTime = stCurTime.tv_sec;
	pthread_mutex_unlock(&blockLock);
    if (pIpcJParmManage().getFuncSwitch()->LogEnable)
    {
        IpcLog_t log{};
        log.MainType = LOG_SYSTEM;
        log.SubType = SYS_STARTUP;
        log.Operation = SYSTEM_SETUP;
#ifdef _SUPPORT_IMAGES_DOUBLE_BACKUP_
        log.LogInfo.SystemLog.ImagePart = GetCurPart();
#endif
        Log::Instance()->WriteLog(log);
    }

    const IpcSysJsonPara::NtpParam_t *pNtpParam = NULL;
    std::shared_ptr<IpcSysJsonPara::NtpParam_t> spt =
        IpcSysJsonPara::IpcJParmManage::Instance().GetStructPtr_01<IpcSysJsonPara::NtpParam_t>(IpcSysJsonPara::TYPE_SYSTEM_NTP);
    pNtpParam = spt.get();

    if (pIpcJParmManage().getFuncSwitch()->NtpEnable && pNtpParam->NtpSwitch == SWITCH_ON)
    {
        NtpThread::Instance()->NtpUpdateTime(NULL, NULL);
    }

    DateTime_t stCurDateTime{}, stDateTimeBp{};
    unsigned int u32CurSec = 0,
                 u32LastNtpSec = u32CurSec, u32LastBpDTSec = u32CurSec;
    bool bTimeNormal = true;
	int limitdaytime = 0;

    pthread_mutex_lock(&blockLock);
    bTimeNormal = SysTimeManage::GetClockMonotonicSec(u32CurSec);
    pthread_mutex_unlock(&blockLock);

#ifdef _SUPPORT_IMAGES_DOUBLE_BACKUP_
    InitImagesDoubleBackup();
#endif

    while (1)
    {
        stCurDateTime = SysTimeManage::GetSysTime();
        pthread_mutex_lock(&blockLock);
        bTimeNormal = SysTimeManage::GetClockMonotonicSec(u32CurSec);
        pthread_mutex_unlock(&blockLock);

        if (u32CurSec - u32LastNtpSec > 10)
        {
            spt = IpcSysJsonPara::IpcJParmManage::Instance().GetStructPtr_01<IpcSysJsonPara::NtpParam_t>(IpcSysJsonPara::TYPE_SYSTEM_NTP);
            pNtpParam = spt.get();
            u32LastNtpSec = u32CurSec;
			CheckConnectionCounts();
        }

        m_ChkRun = FIRST_ATTR;
        if (stCurDateTime.second != stDateTimeBp.second && m_bRun)
        {
#if defined(_SUPPORT_NETHDD_) || !defined(_SDK_FLASH_8M_)
            if (pIpcJParmManage().getFuncSwitch()->RecToFileEnable && m_bInitHddFlag == RS_TRUE && NULL != CRecordManage::Instance())
            {
                RS_BOOL bNewDay = RS_FALSE;
                if (stCurDateTime.day != stDateTimeBp.day)
                {
                    bNewDay = RS_TRUE;
                }

                m_ChkRun = PROCESSSRECORD;
                CRecordManage::Instance()->ProcessRecord(&stCurDateTime, bNewDay);
                m_ChkRun = CHECKRECORDSCHEDULE;
                CRecordManage::Instance()->CheckRecordSchedule();
            }
#endif

#ifdef _SUPPORT_NETWORK_ONVIF_
            if (OnvifParamAdpter::Instance() != NULL)
            {
                if (stCurDateTime.second % 33 == 0 && !OnvifParamAdpter::Instance()->m_bOnvifTestToolRebootflag)
                {
                    m_ChkRun = CHECKONVIFSERVERSTATUS;
                    OnvifParamAdpter::Instance()->CheckOnvifServerStatus();
                }
            }
#endif

            
#ifdef _SUPPORT_RSP2P_
            if ((stCurDateTime.year != stDateTimeBp.year) ||
                (stCurDateTime.month != stDateTimeBp.month) ||
                (stCurDateTime.day != stDateTimeBp.day))
            {
                app_agent::dev_status_change();
            }
            
            if ((stCurDateTime.year != stDateTimeBp.year) ||
                (stCurDateTime.month != stDateTimeBp.month) ||
                (stCurDateTime.day != stDateTimeBp.day))
            {
               if (stDateTimeBp.day != 0 && stDateTimeBp.month != 0 && stDateTimeBp.year != 0)
				{
                   if(RsLimitInfoManage::Instance()->m_subscrition != 0)
                   {
                        RsLimitInfoManage::Instance()->UpdatePicCount();
                        if(limitdaytime > RsLimitInfoManage::Instance()->GetFrequency())
                        {
                                RsLimitInfoManage::Instance()->SetFrequencyDay(limitdaytime);
                                limitdaytime = 0;
                        }
                        else
                        {    
                                limitdaytime = limitdaytime + 1;
                                RsLimitInfoManage::Instance()->SetFrequencyDay(limitdaytime);
                        }
                        DEBUG("Update date:[%d]",limitdaytime);
                   }
                   else
                   {
                        limitdaytime = 0;
                        DEBUG("Reset Update date:[%d]",limitdaytime);
                   }        
               	}
            }
#endif

#if defined(_SUPPORT_RTMP_)
            if (0 == stCurDateTime.second % 5)
            {
                Rtmp_push_av::Instance()->RtmpControl();
            }
#endif

            if (pIpcJParmManage().getFuncSwitch()->DstEnable)
            {
                m_ChkRun = PROCESSDSTTIME;
                Dst::Instance()->ProcessDstTime();
            }

            rs_memcpy_s(&stDateTimeBp, sizeof(stDateTimeBp), &stCurDateTime, sizeof(stCurDateTime));

            if (stDateTimeBp.hour == 0 && stDateTimeBp.minute == 7 && stDateTimeBp.second == 50)
            {
                if (pIpcJParmManage().getFuncSwitch()->NtpEnable && pNtpParam->NtpSwitch == SWITCH_ON && m_mapNVRSid.empty())
                {
                    m_ChkRun = NTPUPDATETIME;
                    NtpThread::Instance()->NtpUpdateTime(NULL, NULL);
                }
            }

            if (pIpcJParmManage().getFuncSwitch()->LogEnable == RS_TRUE)
            {
                m_ChkRun = PROCESSLOGCACHETIMEOUT;
                Log::Instance()->ProcessLogCacheTimeOut();
            }

#ifdef _SUPPORT_AUTO_MAINTENANCE_
            m_ChkRun = AUTOMAINTAIN;
            AutoMaintenance::Instance()->CheckAutoMaintenance();
#endif

            if (m_RebootSystemFlag == 1)
            {
                m_RebootSystemFlag = 0;
                CDEBUG(DBG_COLOR_RED, "The restart flag is set");
                m_ChkRun = REBOOTSYSTEM;
                RebootSystem();
            }

            
            if (u32CurSec - u32LastBpDTSec >= 604800)
            {
                SAVE_JSON_PARAME(pIpcJParmManage(), SAVE_PARAM_ALL, NULL);
                u32LastBpDTSec = u32CurSec;
            }
            pthread_mutex_lock(&blockLock);
			#if 0
            if(bTimeNormal && ((u32CurSec > blockDetectLastWorkTime ? (u32CurSec - blockDetectLastWorkTime) : (blockDetectLastWorkTime - u32CurSec)) > 80)) 
            {
                CDEBUG(DBG_COLOR_RED, "The api is blocked begin reboot u32CurSec:%lld blockDetectLastWorkTime:%lld ",u32CurSec,blockDetectLastWorkTime);
                pthread_mutex_unlock(&blockLock);
                bTimeNormal = SysTimeManage::GetClockMonotonicSec(u32CurSec);
                if(bTimeNormal && ((u32CurSec > blockDetectLastWorkTime ? (u32CurSec - blockDetectLastWorkTime) : (blockDetectLastWorkTime - u32CurSec)) > 80))
                {
                    CDEBUG(DBG_COLOR_RED, "The api is blocked begin reboot u32CurSec:%lld blockDetectLastWorkTime:%lld ",u32CurSec,blockDetectLastWorkTime);
                }
                else
                {
                    CDEBUG(DBG_COLOR_RED, "bTimeNormal:%d u32CurSec:%lld blockDetectLastWorkTime:%lld ",bTimeNormal,u32CurSec,blockDetectLastWorkTime);
                    continue;
                }
                m_ChkRun = REBOOTSYSTEM;
                m_sysLogInfoType = E_SYS_LOGINFO_TYPE_APIBlockDetection;
                m_apidetection = 1;
                RebootSystem();
            }
			#endif
            #if 0
			if(blockDetectLastWorkTime > 80)
			{
				CDEBUG(DBG_COLOR_RED, "The api is blocked begin reboot!!! ");
				pthread_mutex_unlock(&blockLock);
				m_ChkRun = REBOOTSYSTEM;
                m_sysLogInfoType = E_SYS_LOGINFO_TYPE_APIBlockDetection;
                m_apidetection = 1;
                RebootSystem();
			}
            #endif
			blockDetectLastWorkTime++;
            pthread_mutex_unlock(&blockLock);
        }
        else
        {
            mSleep(100);
            continue;
        }
    }
}

RS_VOID *MainThread::toFeedDog(RS_VOID *para)
{
    prctl(PR_SET_NAME, (unsigned long)"toFeedDog", 0, 0, 0);

    unsigned int u32LastFeedSec = 0, u32CurSec = 0;
#ifndef _SUPPORT_NFS_DEBUG_
    WatchDog::Instance()->feed();
#endif

    while (1)
    {
    #ifndef _SUPPORT_NFS_DEBUG_
        u32CurSec = SysTimeManage::GetClockMonotonicSec();
        if (u32CurSec - u32LastFeedSec >= 5)
        {
            WatchDog::Instance()->feed();
            u32LastFeedSec = u32CurSec;
        }
    #endif
        mSleep(100);
    }
}

RS_VOID MainThread::StartMainThread()
{
    m_bRun = RS_TRUE;
#if defined(_SUPPORT_NETHDD_) || !defined(_SDK_FLASH_8M_)
    if (pIpcJParmManage().getFuncSwitch()->RecToFileEnable == RS_TRUE && m_bInitHddFlag == RS_TRUE)
    {
        StartRecordThread();
    }
#endif
}

RS_VOID MainThread::StopMainThread()
{
#if defined(_SUPPORT_NETHDD_) || !defined(_SDK_FLASH_8M_)
    if (pIpcJParmManage().getFuncSwitch()->RecToFileEnable == RS_TRUE)
    {
        StopRecordThread();
    }
#endif
    m_bRun = RS_FALSE;
}

RS_VOID *MainThread::DelayRebootThread(RS_VOID *para)
{
    prctl(PR_SET_NAME, (unsigned long)"DelayRebootThread", 0, 0, 0);
    MainThread *pCMainThread = (MainThread *)para;
    DEBUG("System will restart in %d seconds ...", pCMainThread->m_s32RebootDelayTime);

#ifdef _SUPPORT_UPNP_
    Intf_UPnP::Instance()->stopUpnpServer();
    Intf_UPnP::Instance()->stopUpnpDiscover();
#endif

    sleep(pCMainThread->m_s32RebootDelayTime);
    pCMainThread->RebootSystem();
    return NULL;
}

RS_VOID MainThread::DelayRebootSystem(int sec)
{
    m_s32RebootDelayTime = sec;
    m_bSystemReboot = RS_TRUE;
    if (CreateDetachedThread(DelayRebootThread, this) < 0)
    {
        DEBUG("DelayRebootThread create thread failed!");
    }

    return;
}

bool MainThread::GetRebootTimeout(int optCode, unsigned int &needTimeout)
{
    unsigned rettimeout = 100; 
    REBOOT_RES_CODE rescode = REBOOT_CODE_UNDEF;

    char tempStr[REBOOT_CODE_MAX][32] = {"REBOOT_CODE_UNDEF", "REBOOT_CODE_UPGRADE",
                                         "REBOOT_CODE_RESUME_DEF", "REBOOT_CODE_WEB_REBOOT", "REBOOT_CODE_SET_NETWORK",
                                         "REBOOT_CODE_IMPORT_PARAM", "REBOOT_CODE_CFG_PARAM"};
    if (optCode >= (int)REBOOT_CODE_UNDEF && optCode < (int)REBOOT_CODE_MAX)
    {
        rescode = (REBOOT_RES_CODE)optCode;
    }

    switch (rescode)
    {
    case REBOOT_CODE_UPGRADE:
    {
#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC369G__) || defined(__PLATFORM_MTK_SSC379G__)
        rettimeout = 130;
#elif defined(_SDK_SC327DE_128M_)
        rettimeout = 130;
#elif defined(_SDK_SC335X_128M_) || defined(_SDK_SC335X_16M_)
        rettimeout = 150;
#else
        rettimeout = 125;
#endif

#if defined(__RS_DOME__)
        rettimeout += 60;
#endif
    }
    break;
    case REBOOT_CODE_WEB_REBOOT:
    case REBOOT_CODE_SET_NETWORK:
    case REBOOT_CODE_IMPORT_PARAM:
    case REBOOT_CODE_CFG_PARAM:
    case REBOOT_CODE_RESUME_DEF:
        rettimeout = 100;
        break;
    default:
        break;
    }

    needTimeout = rettimeout;
    DEBUG("optCode[%d]=%s needTimout=%d\r\n", optCode, tempStr[rescode], needTimeout);
    return true;
}

RS_VOID MainThread::SoftDogRebootSystem(char rebootCode) 
{
	switch (rebootCode)
	{
		case 2:
			m_sysLogInfoType = (int)E_SYS_LOGINFO_TYPE_MainStreamException;
			break;
		case 3:
			m_sysLogInfoType = (int)E_SYS_LOGINFO_TYPE_SubStreamException;
			break;
		default:
			break;
	}
    m_apidetection = 1;
	RebootSystem();
}

RS_VOID MainThread::RebootSystem(int res_code)
{
#ifdef _SUPPORT_STRESSTEST_
    Stresstest::Instance()->StressStop(); 
#endif
    m_bSystemReboot = RS_TRUE;
	if(!m_apidetection)
	{
	    ALARM_INFO_S stAlarmInfo;
	    REBOOT_RES_CODE res = REBOOT_CODE_UNDEF;

	    rs_memset_s(&stAlarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
	    stAlarmInfo.AlarmType = DEVSTATUS_REPORT_E;
	    stAlarmInfo.RebootResCode = REBOOT_CODE_UNDEF;
	    if (res_code > 0)
	    {
	        res = (REBOOT_RES_CODE)res_code;
	        if (res >= REBOOT_CODE_UNDEF && res < REBOOT_CODE_MAX)
	        {
	            stAlarmInfo.RebootResCode = res;
	        }
	    }
		newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
	}

    if (pIpcJParmManage().getFuncSwitch()->LogEnable)
    {
        IpcLog_t log{};
        log.MainType = LOG_SYSTEM;
        log.SubType = SYS_REBOOT;
        log.Operation = SYSTEM_REBOOT;
        		
		switch(m_sysLogInfoType)
		{
			case 0 :
				SET_BIT_BYTE(&log.LogInfo.SystemLog.LogInfoType, E_SYS_LOGINFO_TYPE_MainStreamException);
				CDEBUG(DBG_COLOR_RED, "Code 1");
				break;
			case 1 : 
				SET_BIT_BYTE(&log.LogInfo.SystemLog.LogInfoType, E_SYS_LOGINFO_TYPE_SubStreamException);
				CDEBUG(DBG_COLOR_RED, "Code 2");
				break;
			case 2 : 
				SET_BIT_BYTE(&log.LogInfo.SystemLog.LogInfoType, E_SYS_LOGINFO_TYPE_ConnectionCountException);
				CDEBUG(DBG_COLOR_RED, "Code 3");
				break;
			case 3 : 
				SET_BIT_BYTE(&log.LogInfo.SystemLog.LogInfoType, E_SYS_LOGINFO_TYPE_APIBlockDetection);
				CDEBUG(DBG_COLOR_RED, "Code 4");
				break;
			default:
				break;
		}

        Log::Instance()->WriteLog(log);
    }

    m_bBlockedRestart = RS_TRUE;
    SAVE_JSON_PARAME(pIpcJParmManage(), SAVE_PARAM_ALL, blocked_restart_callback);
    while (m_bBlockedRestart)
        usleep(100);

    sleep(2);
    StopMainThread();

    if (res_code != REBOOT_CODE_UPGRADE)
    {
        CIntfDomeManage::Instance()->ResetDomeMcu();
        sleep(4); 
    }

     
    DEBUG("System will restart...");
#if !defined(__PLATFORM_MTK_SSC339G__) && !defined(__PLATFORM_NT9852X__) && \
	!defined(__PLATFORM_MTK_SSC369G__)
    sleep(1);
    Cmder::system("reboot -f");
#else

#ifndef _SUPPORT_NFS_DEBUG_
    if (res_code != REBOOT_CODE_UPGRADE)
    {
        WatchDog::Instance()->reset();
    }
    else
    {
        Cmder::system("reboot");
    }
#else
        Cmder::system("reboot");
#endif

#endif
    while (1)
    {
        sleep(1);
    }
}

#ifdef _SUPPORT_NETWORK_WIFI_
 
RS_VOID MainThread::ProcessNetBreak()
{
    const IpcSysJsonPara::NetGeneralParam_t *pstNetGenParam = NULL;
    GetStructPtrM(pstNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
    if (pIpcJParmManage().getFuncSwitch()->WirelessEnable || pIpcJParmManage().getFuncSwitch()->WifiEnable)
    {
        RS_S8 s8Cmd[128] = {0};
        rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig eth0 0.0.0.0", SYS_SBIN_PATH);
        Cmder::system(s8Cmd);

#ifdef _UI_5_0_
        if (CHK_BIT(&pstNetGenParam->NetworkMode, WIFI))
#else
        if (pstNetGenParam->NetworkMode == WIFI)
#endif
        {
            RS_S8 u8NetAddrStr[32] = {0};
            RS_S8 s8Cmd[128] = {0};
            const IpcSysJsonPara::NewWifiParam_t *pstWifi = NULL;
            GetStructPtrM(pstWifi, IpcSysJsonPara::NewWifiParam_t, IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW);
            rs_sprintf_s(u8NetAddrStr, sizeof(u8NetAddrStr), "%d.%d.%d.%d", pstWifi->gateway[0], pstWifi->gateway[1], pstWifi->gateway[2], pstWifi->gateway[3]);
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/route add default gw %s dev wlan0 ", SYS_SBIN_PATH, u8NetAddrStr);
            DEBUG("msg : %s", s8Cmd);
            Cmder::system(s8Cmd);
        }

#ifdef _UI_5_0_
        if (CHK_BIT(&pstNetGenParam->NetworkMode, PPPOE))
#else
        if (pstNetGenParam->NetworkMode == PPPOE)
#endif
        {
            rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "killall -9 adsl-connect;killall -9 pppd;killall -9 pppoe &");
            Cmder::system(s8Cmd);
            rs_memset_s(s8Cmd, sizeof(s8Cmd), 0, sizeof(s8Cmd));
            rs_sprintf_s(s8Cmd, sizeof(s8Cmd), "%s/ifconfig ppp0 0.0.0.0", SYS_SBIN_PATH);
            Cmder::system(s8Cmd);
        }
    }
}
#endif

RS_VOID MainThread::AutoMaintain()
{
    DateTime_t stDateTime = SysTimeManage::GetSysTime();
    RS_S32 CurTime = 0, ResetTime = 0;
    Week_E WeekTable[] = {WK_MONDAY, WK_TUESDAY, WK_WEDNESDAY,
                          WK_THURSDAY, WK_FRIDAY, WK_SATURDAY, WK_SUNDAY};

    // const IpcSysJsonPara::SysGeneralParam_t* pSysGenParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::SysGeneralParam_t>(IpcSysJsonPara::TYPE_SYSTEM_GENERAL);
    const IpcSysJsonPara::SysGeneralParam_t *pSysGenParam = NULL;
    GetStructPtrM(pSysGenParam, IpcSysJsonPara::SysGeneralParam_t, IpcSysJsonPara::TYPE_SYSTEM_GENERAL);

    if (pSysGenParam->AutoMaintainSwitch)  
    {
        switch (pSysGenParam->MaintainPeriod1)
        {
        case 0:
            break;
        case 1:
            if ((pSysGenParam->MaintainPeriod2 >= 7) ||
                (stDateTime.week != WeekTable[pSysGenParam->MaintainPeriod2]))
            {
                return;
            }
            break;
        case 2:
            if (pSysGenParam->MaintainPeriod2 != stDateTime.day)
            {
                return;
            }
            break;
        default:
            return;
            break;
        }
    }
    else
    {
        return;
    }

    CurTime = stDateTime.hour * 3600 + stDateTime.minute * 60 + stDateTime.second;

     
    ResetTime = pSysGenParam->Time[0] * 3600 +
                pSysGenParam->Time[1] * 60 + 50;

    if ((CurTime >= ResetTime) && (CurTime <= (ResetTime + 10)))
    {
        ALARM_INFO_S alarmInfo;
        rs_memset_s(&alarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
        alarmInfo.AlarmType = DEVSTATUS_REPORT_E;
        alarmInfo.GeneralAlarm.s32Status = 2;
		newEventManage::instance().WriteAlarmIntoList(alarmInfo);

        DEBUG("Maintain");
        usleep(25 * 10000);
        if (pIpcJParmManage().getFuncSwitch()->LogEnable)
        {
            IpcLog_t log{};
            log.MainType = LOG_SYSTEM;
            log.SubType = SYS_MAINTAIN;
            log.Operation = SYSTEM_MAINTANI;
            Log::Instance()->WriteLog(log);
        }

        RebootSystem();
    }
}

RS_BOOL MainThread::GetMTStatus()
{
    return m_bRun;
}

MainboardType_E MainThread::GetMainBoardType()
{
    ReadOnlyparam_t stReadOnlyparam;
    if (pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam) == RS_FALSE)
    {
        return RS_CM_119A;
    }

    int index = GetMainBoardIndex(stReadOnlyparam.MainBoardType);
    if (index == -1)
    {
        return RS_CM_119A;
    }

    return (MainboardType_E)index;
}

#if defined(__PLATFORM_NT9852X__) // chao guang jiao:98529
RS_BOOL MainThread::DillwithCGJCOVER(bool isCover)
{
    IpcSysJsonPara::MainStreamParam_t mainStreamParam[MAX_CHN_NUM], mainStreamParamBp[MAX_CHN_NUM];
    IpcSysJsonPara::SubStreamParam_t subStreamParam[MAX_CHN_NUM], subStreamParambp[MAX_CHN_NUM];
    IpcSysJsonPara::MobileStreamParam_t mobileStreamParam[MAX_CHN_NUM], mobileStreamParambp[MAX_CHN_NUM];

    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam);
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam);
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam);

    rs_memcpy_s(mainStreamParamBp, sizeof(mainStreamParamBp), mainStreamParam, sizeof(mainStreamParam));
    rs_memcpy_s(subStreamParambp, sizeof(subStreamParambp), subStreamParam, sizeof(subStreamParam));
    rs_memcpy_s(mobileStreamParambp, sizeof(mobileStreamParambp), mobileStreamParam, sizeof(mobileStreamParam));

    if (isCover)
    {
        if (mainStreamParam[0].Resolution == RES_4K ||
            mainStreamParam[0].Resolution == RES_JUNI_5M ||
            mainStreamParam[0].Resolution == RES_5M)
        {
            if (mainStreamParam[0].Fps > 15)
                mainStreamParam[0].Fps = 15;
        }
        else if (mainStreamParam[0].Resolution == RES_4M ||
                mainStreamParam[0].Resolution == RES_JUNI_3M)
        {
            if (mainStreamParam[0].Fps > 20)
                mainStreamParam[0].Fps = 20;
        }
        else
        {
            if (mainStreamParam[0].Fps > 25)
                mainStreamParam[0].Fps = 25;
        }
		
		if(mainStreamParam[0].Fps != mainStreamParamBp[0].Fps)
		{
			subStreamParam[0].Fps = mainStreamParam[0].Fps;
			mobileStreamParam[0].Fps = mainStreamParam[0].Fps;
		}
    }
    else
    {
        if (mainStreamParam[0].Resolution == RES_4K ||
            mainStreamParam[0].Resolution == RES_JUNI_5M ||
            mainStreamParam[0].Resolution == RES_5M)
        {
            if (mainStreamParam[0].Fps > 20)
                mainStreamParam[0].Fps = 20;
        }
        else
        {
            if (mainStreamParam[0].Fps > 25)
                mainStreamParam[0].Fps = 25;
        }

        if (subStreamParam[0].Resolution == RES_QVGA)
        {
            subStreamParam[0].Resolution = RES_VGA;
        }

        if (mobileStreamParam[0].Resolution == RES_QVGA)
        {
            mobileStreamParam[0].Resolution = RES_VGA;
        }
    }

    if (memcmp(mainStreamParam, mainStreamParamBp, sizeof(mainStreamParam)))
    {
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam, false);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp, mainStreamParam);
    }
    if (memcmp(subStreamParam, subStreamParambp, sizeof(subStreamParam)))
    {
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam, false);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParambp, subStreamParam);
    }
    if (memcmp(mobileStreamParam, mobileStreamParambp, sizeof(mobileStreamParam)))
    {
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam, false);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParambp, mobileStreamParam);
    }

    return RS_TRUE;
}
#endif

RS_S32 MainThread::DelayGoAwayUser(IpcSysJsonPara::UserParam_t *pOldParam, IpcSysJsonPara::UserParam_t *pNewParam)
{
    if (0 != memcmp(pNewParam, pOldParam, sizeof(m_NewUserParam)))
    {
        rs_memcpy_s(m_OldUserParam, sizeof(m_OldUserParam), pOldParam, sizeof(m_OldUserParam)); // gwq
        rs_memcpy_s(m_NewUserParam, sizeof(m_NewUserParam), pNewParam, sizeof(m_NewUserParam));
        CreateDetachedThread(GoAwayUserThread, this);
    }
    return 0;
}

RS_S32 MainThread::GoAwayHttpAndHttpsUser()
{
    for (int i = 0; i < MAX_USER_NUM; i++)
    {
        if (0 != memcmp(&m_OldUserParam[i], &m_NewUserParam[i], sizeof(m_NewUserParam[i]))) 
        {
            std::string uid = std::to_string(i);
            LoginUserInfo::instance().GoAwayHttpUser(uid, "user_expired");
            LoginUserInfo::instance().GoAwayHttpsUser(uid, "user_expired");
        }
    }
    return 0;
}

RS_VOID *MainThread::GoAwayUserThread(RS_VOID *para)
{
    prctl(PR_SET_NAME, (unsigned long)"GoAwayUserThread", 0, 0, 0);
    MainThread *pCMainThread = (MainThread *)para;
    sleep(1);
    for (int i = 0; i < MAX_USER_NUM; i++)
    {
        if (0 != memcmp(&pCMainThread->m_OldUserParam[i], &pCMainThread->m_NewUserParam[i], sizeof(pCMainThread->m_NewUserParam[i]))) 
        {
            DEBUG("[%d] user info changed! Please relogin!", i);
            ALARM_INFO_S stAlarmInfo{};
            stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
            stAlarmInfo.AlarmType = ADMINUSER_INFO_CHANGE_E;
            stAlarmInfo.GeneralAlarm.s32Status = 1;
            stAlarmInfo.GeneralAlarm.s32Channel = 0;
            stAlarmInfo.GeneralAlarm.UserInfoChangeId = i;
			newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
        }
    }
    sleep(1);

    pCMainThread->GoAwayHttpAndHttpsUser();
    return NULL;
}

RS_BOOL MainThread::isNeedcustomerDivide()
{
    return RS_FALSE;
}

RS_VOID MainThread::CloseAllAiFunc(int ch)
{
    unsigned int u32ChnParamBit = 0;
    SET_BIT_UNINT(&u32ChnParamBit, ch);

#ifdef _SUPPORT_INT_V3_
    if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_DLFD))
    {
        IpcSysJsonPara::PDFDCCParam_t stFDParam[MAX_CHN_NUM], stFDParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFDParam);
        rs_memcpy_s(stFDParamBp, sizeof(stFDParamBp), stFDParam, sizeof(stFDParam));

        stFDParam[ch].ChnSwitch = 0;

        if (memcmp(stFDParam, stFDParamBp, sizeof(stFDParam)))
        {
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFDParam, u32ChnParamBit, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_FD, stFDParamBp, stFDParam, u32ChnParamBit);
        }
    }

    if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_DLPD))
    {
        IpcSysJsonPara::PDFDCCParam_t stPDParam[MAX_CHN_NUM], stPDParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PD, stPDParam);
        rs_memcpy_s(stPDParamBp, sizeof(stPDParamBp), stPDParam, sizeof(stPDParam));

        stPDParam[ch].ChnSwitch = 0;

        if (memcmp(stPDParam, stPDParamBp, sizeof(stPDParam)))
        {
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PD, stPDParam, u32ChnParamBit, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PD, stPDParamBp, stPDParam, u32ChnParamBit);
        }
    }

    if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_MULTITYPE))
    {
        IpcSysJsonPara::MultiTypeRecParam_t stMTRParam[MAX_CHN_NUM], stMTRParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MULTITYPE, stMTRParam);
        rs_memcpy_s(stMTRParamBp, sizeof(stMTRParamBp), stMTRParam, sizeof(stMTRParam));

        stMTRParam[ch].ChnSwitch = 0;

        if (memcmp(stMTRParam, stMTRParam, sizeof(stMTRParam)))
        {
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MULTITYPE, stMTRParam, u32ChnParamBit, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MULTITYPE, stMTRParamBp, stMTRParam, u32ChnParamBit);
        }
    }

    if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_PID))
    {
        IpcSysJsonPara::PerimeterParam_t stPIDParam[MAX_CHN_NUM], stPIDParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPIDParam);
        rs_memcpy_s(stPIDParamBp, sizeof(stPIDParamBp), stPIDParam, sizeof(stPIDParam));

        stPIDParam[ch].ChnSwitch = 0;

        if (memcmp(stPIDParam, stPIDParamBp, sizeof(stPIDParam)))
        {
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPIDParam, u32ChnParamBit, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPIDParamBp, stPIDParam, u32ChnParamBit);
        }
    }

    if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_INTRUSION))
    {
        IpcSysJsonPara::IntrusionParam_t stIntrusionParam[MAX_CHN_NUM], stIntrusionParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_INTRUSION, stIntrusionParam);
        rs_memcpy_s(stIntrusionParamBp, sizeof(stIntrusionParamBp), stIntrusionParam, sizeof(stIntrusionParam));

        stIntrusionParam[ch].ChnSwitch = 0;

        if (memcmp(stIntrusionParam, stIntrusionParamBp, sizeof(stIntrusionParam)))
        {
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_INTRUSION, stIntrusionParam, u32ChnParamBit, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_INTRUSION, stIntrusionParamBp, stIntrusionParam, u32ChnParamBit);
        }
    }

    if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_REGIONENTRANCE))
    {
        IpcSysJsonPara::RegionEnterExitParam_t stEntranceParam[MAX_CHN_NUM], stEntranceParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE, stEntranceParam);
        rs_memcpy_s(stEntranceParamBp, sizeof(stEntranceParamBp), stEntranceParam, sizeof(stEntranceParam));

        stEntranceParam[ch].ChnSwitch = 0;

        if (memcmp(stEntranceParam, stEntranceParamBp, sizeof(stEntranceParam)))
        {
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE, stEntranceParam, u32ChnParamBit, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_REGIONENTRANCE, stEntranceParamBp, stEntranceParam, u32ChnParamBit);
        }
    }

    if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_REGIONEXITING))
    {
        IpcSysJsonPara::RegionEnterExitParam_t stExitingParam[MAX_CHN_NUM], stExitingParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_REGIONEXITING, stExitingParam);
        rs_memcpy_s(stExitingParamBp, sizeof(stExitingParamBp), stExitingParam, sizeof(stExitingParam));

        stExitingParam[ch].ChnSwitch = 0;

        if (memcmp(stExitingParam, stExitingParamBp, sizeof(stExitingParam)))
        {
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_REGIONEXITING, stExitingParam, u32ChnParamBit, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_REGIONEXITING, stExitingParamBp, stExitingParam, u32ChnParamBit);
        }
    }

    if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_LCD))
    {
        IpcSysJsonPara::PerimeterLineParam_t stLCDParam[MAX_CHN_NUM], stLCDParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stLCDParam);
        rs_memcpy_s(stLCDParamBp, sizeof(stLCDParamBp), stLCDParam, sizeof(stLCDParam));

        stLCDParam[ch].ChnSwitch = 0;

        if (memcmp(stLCDParam, stLCDParamBp, sizeof(stLCDParam)))
        {
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stLCDParam, u32ChnParamBit, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stLCDParamBp, stLCDParam, u32ChnParamBit);
        }
    }

    if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_SOD))
    {
        IpcSysJsonPara::OscParam_t stOSCParam[MAX_CHN_NUM], stOSCParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OSC, stOSCParam);
        rs_memcpy_s(stOSCParamBp, sizeof(stOSCParamBp), stOSCParam, sizeof(stOSCParam));

        stOSCParam[ch].ChnSwitch = 0;

        if (memcmp(stOSCParam, stOSCParamBp, sizeof(stOSCParam)))
        {
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OSC, stOSCParam, u32ChnParamBit, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_OSC, stOSCParamBp, stOSCParam, u32ChnParamBit);
        }
    }

    if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_CC))
    {
        IpcSysJsonPara::PDFDCCParam_t stCCParam[MAX_CHN_NUM], stCCParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, stCCParam);
        rs_memcpy_s(stCCParamBp, sizeof(stCCParamBp), stCCParam, sizeof(stCCParam));

        stCCParam[ch].ChnSwitch = 0;

        if (memcmp(stCCParam, stCCParamBp, sizeof(stCCParam)))
        {
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, stCCParam, u32ChnParamBit, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CC, stCCParamBp, stCCParam, u32ChnParamBit);
        }
    }

    if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_HEATMAP))
    {
        IpcSysJsonPara::HeatMapParam_t stHMParam[MAX_CHN_NUM], stHMParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_HEATMAP, stHMParam);
        rs_memcpy_s(stHMParamBp, sizeof(stHMParamBp), stHMParam, sizeof(stHMParam));

        stHMParam[ch].ChnSwitch = 0;

        if (memcmp(stHMParam, stHMParamBp, sizeof(stHMParam)))
        {
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_HEATMAP, stHMParam, u32ChnParamBit, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_HEATMAP, stHMParamBp, stHMParam, u32ChnParamBit);
        }
    }

    if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_CD))
    {
        IpcSysJsonPara::CDQDParam_t stCDParam[MAX_CHN_NUM] = {0};
        IpcSysJsonPara::CDQDParam_t stCDParamBp[MAX_CHN_NUM] = {0};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDAREA, stCDParam);
        rs_memcpy_s(stCDParamBp, sizeof(stCDParamBp), stCDParam, sizeof(stCDParam));

        stCDParam[ch].ChnSwitch = 0;

        if (memcmp(stCDParam, stCDParamBp, sizeof(stCDParam)))
        {
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDAREA, stCDParam, u32ChnParamBit, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CROWDAREA, stCDParamBp, stCDParam, u32ChnParamBit);
        }
    }

    if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_QD))
    {
        IpcSysJsonPara::CDQDParam_t stQDParam[MAX_CHN_NUM] = {0};
        IpcSysJsonPara::CDQDParam_t stQDParamBp[MAX_CHN_NUM] = {0};
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDQUE, stQDParam);
        rs_memcpy_s(stQDParamBp, sizeof(stQDParamBp), stQDParam, sizeof(stQDParam));

        stQDParam[ch].ChnSwitch = 0;

        if (memcmp(stQDParam, stQDParamBp, sizeof(stQDParam)))
        {
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDQUE, stQDParam, u32ChnParamBit, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_CROWDQUE, stQDParamBp, stQDParam, u32ChnParamBit);
        }
    }

    if (CIntelligent::Instance()->IsChnSupportIntType(ch, E_INT_CONTROL_LPD))
    {
        IpcSysJsonPara::LPDParam_t stLPDParam[MAX_CHN_NUM], stLPDParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParam);
        rs_memcpy_s(stLPDParamBp, sizeof(stLPDParamBp), stLPDParam, sizeof(stLPDParam));

        stLPDParam[ch].ChnSwitch = 0;

        if (memcmp(stLPDParam, stLPDParamBp, sizeof(stLPDParam)))
        {
            SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParam, u32ChnParamBit, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParamBp, stLPDParam, u32ChnParamBit);
        }
    }
#endif

#ifdef _SUPPORT_AUDIODETECTION_
    if (pIpcJParmManage().getFuncSwitch()->SupportRSD)
    {
        IpcSysJsonPara::RSDParam_t stRSDParam[MAX_CHN_NUM], stRSDParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_RSD, stRSDParam);
        rs_memcpy_s(stRSDParamBp, sizeof(stRSDParamBp), stRSDParam, sizeof(stRSDParam));
        stRSDParam->ChnSwitch = 0;
        if (stRSDParam->ChnSwitch != stRSDParamBp->ChnSwitch)
        {
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_RSD, stRSDParam, true);
            RsApplyParams::Instance()->ApplyParams(TYPE_ALARM_RSD, stRSDParamBp, stRSDParam, u32ChnParamBit);
        }
    }
#endif
}

RS_BOOL MainThread::CheckAIFuncSchedule(int s32Chn)
{
    if (pIpcJParmManage().getFuncSwitch()->SupportAIFuncSchedule)
    {
        const IpcSysJsonPara::AIFuncSchedParam_t *pstAIFuncSchedParam = NULL;
        GetStructPtrM(pstAIFuncSchedParam, IpcSysJsonPara::AIFuncSchedParam_t, IpcSysJsonPara::TYPE_AIFUNC_SCHEDULE);
        return (pstAIFuncSchedParam[s32Chn].Switch == 1) ? RS_TRUE : RS_FALSE;
    }

    return RS_FALSE;
}

#ifdef _SUPPORT_THERMAL_
RS_VOID MainThread::CloseAllThermalFunc()
{
    IpcSysJsonPara::FireDetectionParam_t stFireParam, stFireParamBp;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FIRE, stFireParam);
    rs_memcpy_s(&stFireParamBp, sizeof(stFireParamBp), &stFireParam, sizeof(stFireParam));
    stFireParam.ChnSwitch = 0;
    if (memcmp(&stFireParam, &stFireParamBp, sizeof(stFireParam)))
    {
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FIRE, stFireParam, true);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_FIRE, &stFireParamBp, &stFireParam);
    }

    IpcSysJsonPara::MeasureParam_t stMeasureParam, stMeasureParamBp;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MEASURE, stMeasureParam);
    rs_memcpy_s(&stMeasureParamBp, sizeof(stMeasureParamBp), &stMeasureParam, sizeof(stMeasureParam));
    stMeasureParam.ChnSwitch = 0;
    if (memcmp(&stMeasureParam, &stMeasureParamBp, sizeof(stMeasureParam)))
    {
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MEASURE, stMeasureParam, true);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MEASURE, &stMeasureParamBp, &stMeasureParam);
    }
}

RS_BOOL MainThread::CheckThermalFuncSchedule()
{
    if (pIpcJParmManage().getFuncSwitch()->SupportAIFuncSchedule)
    {
        const IpcSysJsonPara::AIFuncSchedParam_t *pstAIFuncSchedParam = NULL;
        GetStructPtrM(pstAIFuncSchedParam, IpcSysJsonPara::AIFuncSchedParam_t, IpcSysJsonPara::TYPE_AIFUNC_SCHEDULE);
        return (pstAIFuncSchedParam[1].ThermalSwitch == 1) ? RS_TRUE : RS_FALSE;
    }

    return RS_FALSE;
}
#endif

RS_VOID MainThread::StopNetTranslate()
{
    for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
    {
        if (NetInterface::Instance() != NULL)
        {
            NetInterface::Instance()->DisableNetworkTranslate(i, STREAM_TYPE_DUALTALK);
        }
    }
}

RS_BOOL MainThread::SetFocusParam(RS_U32 u32Channel, RS_U32 u32Cmd, RS_S32 s32Param1, RS_S32 s32Param2)
{
#if !defined(__PLATFORM_AX620__) && !defined(__PLATFORM_NT9856X__)
    if (pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable)
        OperationAFManager::Instance()->Get(u32Channel)->Rs_SetAutoFocusParam(u32Cmd, s32Param1, s32Param2);
#endif
    return RS_TRUE;
}

RS_VOID MainThread::GetAutoFocusMax(RS_U32 u32Channel, RS_U32 *ZoomPosMax, RS_U32 *FocusPosMax)
{
#if !defined(__PLATFORM_AX620__) && !defined(__PLATFORM_NT9856X__)
    if (pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable)
        OperationAFManager::Instance()->Get(u32Channel)->Rs_GetAutoFocusValue(AF_GET_VALUE_MAX, ZoomPosMax, FocusPosMax);
#endif
}

RS_VOID MainThread::GetAutoFocusCurCmd(RS_U32 u32Channel, RS_U32 &u32CurrentCmd)
{
#if !defined(__PLATFORM_AX620__) && !defined(__PLATFORM_NT9856X__)
    if (pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable)
        OperationAFManager::Instance()->Get(u32Channel)->Rs_GetAutoFocusCurCmd(u32CurrentCmd);
#endif
}

#ifdef _SUPPORT_NETWORK_P2PPUSH_
RS_BOOL MainThread::OpenP2P()
{
    RS_S8 cmd[128] = {0};
    const IpcSysJsonPara::P2PParam_t *pstP2pParam = NULL;
    GetStructPtrM(pstP2pParam, IpcSysJsonPara::P2PParam_t, IpcSysJsonPara::TYPE_NETWORK_P2P);
    if (m_P2pType == P2P_TUTK)
    {
         
        if (strlen(pstP2pParam->Uid) != 0)
        {
#if defined(_SDK_SC335X_16M_)
            rs_sprintf_s(cmd, sizeof(cmd), "cd /plugs/335_file;./P2PTunnelServer_dog.sh %s &", pstP2pParam->Uid);
#else
            rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./P2PTunnelServer_dog.sh %s &", pstP2pParam->Uid);
#endif
            Cmder::system(cmd);
        }
        else
        {
            DEBUG("p2p id error!");
            return RS_FALSE;
        }

        
    }
    else if (m_P2pType == P2P_RST_TUTK)
    {
         
        if (strlen(pstP2pParam->Uid) != 0)
        {
#if defined(_SDK_SC335X_16M_)
            rs_sprintf_s(cmd, sizeof(cmd), "cd /plugs/335_file;./P2PTunnelServer_dog.sh %s &", pstP2pParam->Uid + 3);
#else
            rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;./P2PTunnelServer_dog.sh %s &", pstP2pParam->Uid + 3);
#endif
            Cmder::system(cmd);
        }
        else
        {
            DEBUG("p2p id error!");
            return RS_FALSE;
        }
        RS_S8 port[8] = "80";
        RS_S8 host[32] = "push.iotcplatform.com";
        RS_S8 P2pUid[32] = {0};
        rs_strcpy_s(P2pUid, sizeof(P2pUid), pstP2pParam->Uid + 3);
        DEBUG("port:%s", port);
        DEBUG("host:%s", host);
        DEBUG("P2pUid:%s", P2pUid);
        const IpcSysJsonPara::PushMsgParam_t *pstPushMsgParam = NULL;
        GetStructPtrM(pstPushMsgParam, IpcSysJsonPara::PushMsgParam_t, IpcSysJsonPara::TYPE_PUSHMSGPARAM);
        RS_U64 tNotification = pstPushMsgParam->pushNotification * 60;
        
    }
    else if (m_P2pType == P2P_T2U || m_P2pType == P2P_SECUREYE_T2U)
    {
        if (CreateDetachedThread(GetP2PStateThread, this) < 0)
        {
            DEBUG("create thread failed");
            exit(0);
            return RS_FALSE;
        }
    }
    else
    {
        DEBUG("nothing to do with this p2p type");
    }

#ifdef _SUPPORT_RSP2P_
    ReadOnlyparam_t stReadOnlyparam = {0};
    pIpcJParmManage().readonly_param()->ReadBackupParam(&stReadOnlyparam);
    if ((strlen((char *)stReadOnlyparam.rsIotId) > 0))
    {
        app_agent::app_agent_server_start();
#ifndef _SUPPORT_RSP2P_PROCESS_MODE_
        Cmder::system("cd /mnt; ./Agent &");
#endif
        return RS_TRUE;
    }
#endif

    return RS_TRUE;
}

RS_BOOL MainThread::CloseP2P()
{
    RS_S32 ret = Cmder::system("cd /mnt;./kill_P2P.sh &");
    if (ret < 0)
    {
        return RS_FALSE;
    }

#ifdef _SUPPORT_RSP2P_
    RS_S8 cmd[128] = {0};
    rs_sprintf_s(cmd, sizeof(cmd), "cd /mnt;killall -9 Agent");
    Cmder::system(cmd);
#endif

    m_P2PState = RS_FALSE;
    return RS_TRUE;
}
#endif

RS_BOOL MainThread::SetCgiFileParam()
{
    DEBUG("Enter SetCgiFileParam");
    const IpcSysJsonPara::KeyParam_t *pKeyParam = NULL;
    GetStructPtrM(pKeyParam, IpcSysJsonPara::KeyParam_t, IpcSysJsonPara::TYPE_KEY);
    const IpcSysJsonPara::UserParam_t *pUserParam = NULL;
    GetStructPtrM(pUserParam, IpcSysJsonPara::UserParam_t, IpcSysJsonPara::TYPE_SYSTEM_USER);
    CgiFileParam_t m_pCgiParam = {0};
    m_pCgiParam.media_port = pKeyParam->ClientPort;
    m_pCgiParam.sdflag = pKeyParam->SupportSdCard;
    m_pCgiParam.cur_lang = pKeyParam->CurLanguage;
    m_pCgiParam.LanguageMask = pKeyParam->LanguageMask;
    m_pCgiParam.ExtendIELangMask = pKeyParam->ExtendIELangMask;
    m_pCgiParam.IEcutsom = pKeyParam->IECustom;
    m_pCgiParam.FirstLoginFlag = pUserParam[0].FirstLoginFlag;
#if 0
	m_pCgiParam->zip;
	m_pCgiParam->dev_type;
#endif
    m_pCgiParam.uiversion = 0;
    m_pCgiParam.pureDVRFlag = 0;
    rs_memcpy_s(m_pCgiParam.devtime, sizeof(m_pCgiParam.devtime), "0", sizeof("0"));
    const IpcSysJsonPara::OSDParam_t(*pOsd)[MAX_OSD_NUM] = NULL;
    GetStructPtrArrayM(pOsd, IpcSysJsonPara::OSDParam_t, IpcSysJsonPara::TYPE_LIVE_OSD, MAX_OSD_NUM);
    if (pKeyParam->IECustom == CUSTOMER_ZIP)
    {
        for (RS_U8 chn = 0; chn < MAX_CHN_NUM; chn++)
        {
            for (RS_U8 i = 0; i < MAX_OSD_NUM; i++)
            {
                if (chn == 0)
                {
                    if (memcmp(pOsd[chn][OSD_CHN_NAME].Content, "Camera", sizeof("Camera")) == 0)
                    {
                        const IpcSysJsonPara::NetGeneralParam_t *pNetGenParam = NULL;
                        GetStructPtrM(pNetGenParam, IpcSysJsonPara::NetGeneralParam_t, IpcSysJsonPara::TYPE_NETWORK_GRNERAL);
                        RS_S8 IPAddr[36] = {0};
                        rs_sprintf_s(IPAddr, sizeof(IPAddr), "%03d.%03d.%03d.%03d", pNetGenParam->IPAddr[0], pNetGenParam->IPAddr[1],
                                     pNetGenParam->IPAddr[2], pNetGenParam->IPAddr[3]);
                        rs_memcpy_s(m_pCgiParam.InterfaceName, sizeof(m_pCgiParam.InterfaceName), IPAddr, sizeof(m_pCgiParam.InterfaceName));
                    }
                    else
                    {
                        rs_memcpy_s(m_pCgiParam.InterfaceName, sizeof(m_pCgiParam.InterfaceName), pOsd[chn][OSD_CHN_NAME].Content, sizeof(pOsd[chn][OSD_CHN_NAME].Content));
                    }
                }
                else
                {
                    rs_memcpy_s(m_pCgiParam.InterfaceName, sizeof(m_pCgiParam.InterfaceName), pOsd[chn][OSD_CHN_NAME].Content, sizeof(m_pCgiParam.InterfaceName));
                }
            }
        }
    }
    else
    {
        rs_memcpy_s(m_pCgiParam.InterfaceName, sizeof(m_pCgiParam.InterfaceName), "IP Camera", sizeof("IP Camera"));
    }
    RS_S32 configFd = open("/tmp/CgiParam", O_RDWR | O_CREAT | O_TRUNC);
    if (configFd < 0)
    {
        DEBUG("config open failed!");
        perror("perror");
        return RS_FALSE;
    }
    RS_S8 *buffer = (RS_S8 *)malloc(4096);
    if (!buffer)
    {
        DEBUG("bad malloc,can't load custom config file!");
        close(configFd);
        return RS_FALSE;
    }
    rs_sprintf_s(buffer, 4096, " media_port=%d;\n sdflag=%d;\n cur_lang=%d;\n LanguageMask=%d;\n ExtendIELangMask=%d;\n IEcutsom=%d;\n uiversion=%d;\n pureDVRFlag=%d;\n devtime=%s;\n InterfaceName=%s;\n FirstLoginFlag=%d;\n",
                 m_pCgiParam.media_port, m_pCgiParam.sdflag, m_pCgiParam.cur_lang, m_pCgiParam.LanguageMask,
                 m_pCgiParam.ExtendIELangMask, m_pCgiParam.IEcutsom, m_pCgiParam.uiversion, m_pCgiParam.pureDVRFlag,
                 m_pCgiParam.devtime, m_pCgiParam.InterfaceName, m_pCgiParam.FirstLoginFlag);
    DEBUG("********************FirstLoginFlag=%d*************************\n", m_pCgiParam.FirstLoginFlag);
    if (write(configFd, buffer, 4096) < 0)
    {
        free(buffer);
        close(configFd);
        return RS_FALSE;
    }
    free(buffer);
    buffer = NULL;
    close(configFd);
    return RS_TRUE;
}

#ifdef _SUPPORT_IPEYE_
RS_VOID MainThread::SetIPEyeStatus(IpcSysJsonPara::RtspParam_t *pRtsp)
{
    DEBUG("Enter SetIPEyeStatus");
    if (pIpcJParmManage().getFuncSwitch()->SupportLarga)
    {
        Cmder::system("cd /mnt;killall -9 LargaServer_dog.sh");
        Cmder::system("cd /mnt;killall -9 LargaServer");
    }
    else
    {
        Cmder::system("cd /mnt;killall -9 IpEyeServer_dog.sh");
        Cmder::system("cd /mnt;killall -9 IpEyeServer");
    }

    if (pRtsp->IPEYEEnable == RS_TRUE && pRtsp->RtspSwitch == RS_TRUE)
    {
        RS_S8 StartCommand[1024] = {0};
        RS_S8 CustomName[32] = {0};

        
        rs_memcpy_s(CustomName, sizeof(CustomName), "", sizeof(CustomName));
        

#ifndef _SUPPORT_CORELIB_RTSP_
        rs_sprintf_s(StartCommand, sizeof(StartCommand), "cd /mnt/;./IpEyeServer_dog.sh -sleep=5s -enable_http=1 -enable_debug=1  -vendor=%s -config_dir=/tmp/ -streams=rtsp://%s:%s@127.0.0.1:%d/ch01/0,rtsp://%s:%s@127.0.0.1:%d/ch01/1 &",
                     CustomName, pRtsp->RtspUserName, pRtsp->RtspPassword, pRtsp->RtspPort, pRtsp->RtspUserName, pRtsp->RtspPassword, pRtsp->RtspPort);
#else
        rs_sprintf_s(StartCommand, sizeof(StartCommand), "cd /mnt/;./IpEyeServer_dog.sh -sleep=5s -enable_http=1 -enable_debug=1  -vendor=%s -config_dir=/tmp/ -streams=rtsp://%s:%s@127.0.0.1:%d/rtsp/streaming?channel=01\"&\"subtype=0,rtsp://%s:%s@127.0.0.1:%d/rtsp/streaming?channel=01\"&\"subtype=1 &",
                     CustomName, pRtsp->RtspUserName, pRtsp->RtspPassword, pRtsp->RtspPort, pRtsp->RtspUserName, pRtsp->RtspPassword, pRtsp->RtspPort);
#endif
        Cmder::system(StartCommand);
        DEBUG("StartCommand: %s", StartCommand);
    }
}
#endif

RS_VOID *MainThread::HandleNASDeviceParamThread(RS_VOID *param)
{
    prctl(PR_SET_NAME, (unsigned long)"HandleNASDeviceParamThread", 0, 0, 0);

    ALARM_INFO_S stAlarmInfo;
    IpcSysJsonPara::NASDeviceInfo_t stOldParam, stNewParam;
    rs_memcpy_s(&stOldParam, sizeof(IpcSysJsonPara::NASDeviceInfo_t), param, sizeof(IpcSysJsonPara::NASDeviceInfo_t));
    rs_memcpy_s(&stNewParam, sizeof(IpcSysJsonPara::NASDeviceInfo_t), (RS_S8 *)param + sizeof(IpcSysJsonPara::NASDeviceInfo_t), sizeof(IpcSysJsonPara::NASDeviceInfo_t));
    rs_memset_s(&stAlarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
    // sleep(2);

    stAlarmInfo.AlarmType = REPORT_HDD_STATUS;
    stAlarmInfo.HddStatusAlarm.HddStatus = 2;
	newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
#ifdef _SUPPORT_NETHDD_
    NasManage::Instance()->NasParam(&stOldParam, &stNewParam);
#endif
    rs_memset_s(&stAlarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
    stAlarmInfo.AlarmType = REPORT_HDD_STATUS;
    stAlarmInfo.HddStatusAlarm.HddStatus = 0;
	newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);

    delete[] static_cast<IpcSysJsonPara::NASDeviceInfo_t*>(param);
    return NULL;
}

void MainThread::GetZoomPozition(unsigned char u8Chn, unsigned int &u32MaxZoom, unsigned int &u32CurZoom)
{
    
    if (false == m_bZoomInit[u8Chn])
    {
        return;
    }

    if (pIpcJParmManage().getFuncSwitch()->SupportRSFocus)
    {
#ifdef _SUPPORT_RS_FOCUS_
        RS_S32 CurZoom = 0;
        CIntfRSFocus::Instance()->RS_GetCurZoom(CurZoom);
        u32MaxZoom = 16384;
        u32CurZoom = CurZoom;
#endif
    }
    else
    {
#if !defined(__PLATFORM_AX620__) && !defined(__PLATFORM_NT9856X__)
        OperationAFManager::Instance()->Get(u8Chn)->Rs_GetAutoFocusValue(AF_GET_ZOOM_VALUE, &u32MaxZoom, &u32CurZoom);
#endif
    }
}

RS_S32 MainThread::GetLiveUserNums()
{
    return 0;
}

#ifdef _SUPPORT_NETWORK_WIFI_
RS_VOID *MainThread::SetWifiParamterThread(RS_VOID *para)
{
    prctl(PR_SET_NAME, (unsigned long)"SetWifiParamterThread", 0, 0, 0);
    RS_BOOL binit = RS_FALSE;
    MainThread *pCMainThread = (MainThread *)para;
    mSleep(1000);
    Cmder::system("ifconfig wlan0 down");

    sleep(2);

    Cmder::system("ifconfig wlan0 up");
    if (pCMainThread->m_pCRsWpaCtrlAdapter->GetAPModeInitStatus())
    {
        binit = RS_TRUE;
        pCMainThread->m_pCRsWpaCtrlAdapter->StartWpaModule(RS_FALSE);
    }
    pCMainThread->m_pCRsWpaCtrlAdapter->InitWifiRouterStation(&pCMainThread->m_NewRoutParam);
    pCMainThread->m_pCRsWpaCtrlAdapter->SetNetLighRuning(RS_TRUE);
    pCMainThread->ConnectWifiDone(binit);
    return NULL;
}

RS_S32 MainThread::ConnectWifiDone(RS_BOOL binit)
{
    const IpcSysJsonPara::NtpParam_t *pNtpParam = NULL;
    GetStructPtrM(pNtpParam, IpcSysJsonPara::NtpParam_t, IpcSysJsonPara::TYPE_SYSTEM_NTP);

    if (pIpcJParmManage().getFuncSwitch()->NtpEnable && pNtpParam->NtpSwitch == SWITCH_ON)
    {
        sleep(2);
        NtpThread::Instance()->NtpUpdateTime(NULL, NULL);
    }

    if (binit)
    {
        IpcSysJsonPara::VolumeParam_t volumeParam, volumeBp;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam);
        rs_memcpy_s(&volumeBp, sizeof(IpcSysJsonPara::VolumeParam_t), &volumeParam, sizeof(IpcSysJsonPara::VolumeParam_t));
        if (volumeParam.AudioSwitch == 0)
        {
            volumeParam.AudioSwitch = 1;
            ChangeAllStreamVolSwitch(volumeBp.AudioSwitch, volumeParam.AudioSwitch);
            SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, volumeParam, true);
            RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_RECORD_VOLUME, &volumeBp, &volumeParam);
        }
        StartRecordThread();

        InitP2PHandle();
		#ifdef _SUPPORT_NETWORK_P2PPUSH_
        InitP2PPush();
		#endif
    }
    return 0;
}

RS_S32 MainThread::DelaySetWifiParamter(Routpeat_t *pOldParam, Routpeat_t *pNewParam)
{

    if (0 != memcmp(pNewParam, pOldParam, sizeof(Routpeat_t)))
    {
        rs_memcpy_s(&m_OldRoutParam, sizeof(Routpeat_t), pOldParam, sizeof(Routpeat_t));
        rs_memcpy_s(&m_NewRoutParam, sizeof(Routpeat_t), pNewParam, sizeof(Routpeat_t));

        IpcSysJsonPara::NewWifiParam_t stWifiParam = {0};
        rs_strcpy_s(stWifiParam.ssid, sizeof(stWifiParam.ssid), m_NewRoutParam.ssid);
        rs_strcpy_s(stWifiParam.pwd, sizeof(stWifiParam.pwd), m_NewRoutParam.pskValue);

        if (!strcmp(m_NewRoutParam.security, "WPA-PSK") || !strcmp(m_NewRoutParam.security, "WPA_PSK") || !strcmp(m_NewRoutParam.security, "WPAPSK"))
        {
            stWifiParam.encryptType = 2;
        }
        else if (!strcmp(m_NewRoutParam.security, "WPA2-PSK") || !strcmp(m_NewRoutParam.security, "WPA2_PSK") || !strcmp(m_NewRoutParam.security, "WPA2PSK"))
        {
            stWifiParam.encryptType = 3;
        }
        else if (!strcmp(m_NewRoutParam.security, "NONE"))
        {
            stWifiParam.encryptType = 0;
        }
        else
        {
            DEBUG("No support WifiEncryptType");
        }
        stWifiParam.wifiSwitch = 1;
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, stWifiParam, true);

        CreateDetachedThread(SetWifiParamterThread, this);
    }

    return 0;
}
RS_BOOL MainThread::STA_StartP2PThread()
{
    if (!InitP2PHandle())
    {
        DEBUG("STA Mode Start P2P Thread failed");
    }

    return RS_FALSE;
}
#endif

RS_BOOL MainThread::Update_SirenData()
{
    rs_memset_s(&m_SirenData, sizeof(IpcSysJsonPara::SirenDataInfo_t), 0, sizeof(IpcSysJsonPara::SirenDataInfo_t));
    if (!FlashManage::Instance()->ReadFlash(FlashManage::SirenData_E, &m_SirenData, sizeof(IpcSysJsonPara::SirenDataInfo_t), 0))
    {
        CDEBUG(DBG_COLOR_RED, "read user voice info fail");
        return RS_FALSE;
    }

    return RS_TRUE;
}

RS_BOOL MainThread::CheckLegitimacy_SirenData()
{
	
	IpcSysJsonPara::FloodLightParam_t stFloodLightParam[MAX_CHN_NUM];
	GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam);
	if(m_SirenData.data[stFloodLightParam[0].SirenType-2].size[1] == 0xffffffff)
	{
        stFloodLightParam[0].SirenType = 1;
		SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam, true);
		CDEBUG(DBG_COLOR_PURPLE, "Siren Type Recover Default Value!!!");
	}

	return RS_TRUE;
}

#ifdef _SUPPORT_HLS_STREAM_
RS_VOID MainThread::HlsStopAllMediaPreview()
{
    
}
#endif

#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
static RS_U8 check_key(RS_U32 key)
{
    if (key < 1400)
    {
        return 1; // zoom+
    }
    else if ((key > 1400) && (key < 1850))
    {
        return 2; // zoom-
    }
    else
    {
        return 0xff;
    }
}

RS_U8 MainThread::RS_AFKEY_OpenKeyVal(RS_VOID)
{
    fp_RS_AFKEY = fopen("/sys/bus/iio/devices/iio:device0/in_voltage2_raw", "r");
    if (fp_RS_AFKEY == NULL)
    {
        DEBUG("fopen failed: %s\r\n", strerror(errno));
        return -1;
    }

    return 1;
}

RS_U8 MainThread::RS_AFKEY_ReadKeyVal(RS_VOID)
{
    RS_S32 adc_value = 0;
    char buf[10] = {0};
    if (fp_RS_AFKEY)
    {
        fseek(fp_RS_AFKEY, 0L, SEEK_END);
        int filesize = ftell(fp_RS_AFKEY);
        fseek(fp_RS_AFKEY, 0L, SEEK_SET);
        fread(buf, filesize, 1, fp_RS_AFKEY);
        sscanf(buf, "%d", &adc_value);
        return check_key(adc_value);
    }
    else
    {
        return 0xff;
    }
}

RS_U8 MainThread::RS_AFKEY_CloseKeyVal(RS_VOID)
{
    if (fp_RS_AFKEY)
    {
        fclose(fp_RS_AFKEY);
    }
    return 0;
}
#endif

 
#if defined(_SDK_SC327DE_128M_) || defined(__PLATFORM_MTK_SSC339G__) || \
    defined(__PLATFORM_MTK_SSC335X__) || defined(__PLATFORM_NT9852X__) || \
    defined(__PLATFORM_NT9853X__)
RS_VOID *MainThread::RS_KeyBoard_Thread(RS_VOID *pParam)
{
    prctl(PR_SET_NAME, (unsigned long)"RS_KeyBoard_Thread", 0, 0, 0);

    OperationAF *pOperaFocus = OperationAFManager::Instance()->Get(0);
    RS_U32 u32KeyTimes = 0, tmpKeytimes = 0;
    RS_U32 u32Cmd = 0;
    RS_U32 u32LastSignal = 255;
    RS_BOOL bCtrFlag = RS_TRUE;
    RS_U32 u32RetAutoKey = 255;
    RS_U8 ret = 0;

#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
    ret = MainThread::Instance()->RS_AFKEY_OpenKeyVal();
#endif

    while (true)
    {
        if ((pIpcJParmManage().getFuncSwitch()->KeyBoardEnable) && (pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable))
        {
#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
            if (ret)
            {
                u32RetAutoKey = MainThread::Instance()->RS_AFKEY_ReadKeyVal();
            }
#else
            u32RetAutoKey = IPC_HAL_AFKEY_ReadKeyVal();
#endif

            if(u32RetAutoKey != u32LastSignal)
            {
				CDEBUG(DBG_COLOR_RED, "u32RetAutoKey = %d", u32RetAutoKey);
            }

            if (u32RetAutoKey != 255)
            {
                if (++u32KeyTimes > 3)
                {
#if defined(_SDK_SC327DE_128M_) || defined(__PLATFORM_MTK_SSC339G__) || \
    defined(_SDK_SC335X_128M_) || defined(_SDK_SC335X_16M_)
                    if (u32RetAutoKey == 9) // zoom -
                    {
                        u32Cmd = FOCUS_ZOOM_OUT;
                    }
                    else if (u32RetAutoKey == 8) // zoom +
                    {
                        u32Cmd = FOCUS_ZOOM_IN;
                    }

                    if (bCtrFlag == RS_TRUE)
                    {
                        pOperaFocus->Rs_SetAutoFocusParam(u32Cmd, 0, 0);
                        bCtrFlag = RS_FALSE;
                    }

                    u32KeyTimes = 0;
#elif defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
                    if (u32RetAutoKey == 2) // zoom -
                    {
                        u32Cmd = FOCUS_ZOOM_OUT;
                    }
                    else if (u32RetAutoKey == 1) // zoom +
                    {
                        u32Cmd = FOCUS_ZOOM_IN;
                    }

                    if (bCtrFlag == RS_TRUE)
                    {
                        pOperaFocus->Rs_SetAutoFocusParam(u32Cmd, 0, 0);
                        bCtrFlag = RS_FALSE;
                    }

                    u32KeyTimes = 0;
#endif
                }
                tmpKeytimes = 0;
            }
            else if (u32RetAutoKey == 255)
            {
                if (++tmpKeytimes > 3)
                {
                    if(u32RetAutoKey != u32LastSignal)
					{
						pOperaFocus->Rs_SetAutoFocusParam(u32Cmd, 0, 1);
						bCtrFlag = RS_TRUE;
					}
					tmpKeytimes = 0;
                }
                else
				{
					mSleep(20);
					continue;
				}
            }
            u32LastSignal = u32RetAutoKey;
        }

        mSleep(20);
    }

#if defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
    MainThread::Instance()->RS_AFKEY_CloseKeyVal();
#endif

    return NULL;
}
#endif

RS_VOID MainThread::AlarmAudioPlayHandle(int status)
{
    ALARM_INFO_S alarmInfo;
    rs_memset_s(&alarmInfo, sizeof(ALARM_INFO_S), 0, sizeof(ALARM_INFO_S));
    alarmInfo.AlarmType = ALARM_AUDIO_PLAY_E;
    alarmInfo.GeneralAlarm.s32Status = status;
	newEventManage::instance().WriteAlarmIntoList(alarmInfo);
}

RS_VOID MainThread::ChangeAllStreamVolSwitch(const RS_U8 &boldSwitch, const RS_U8 &bnewSwitch)
{
    if (boldSwitch != bnewSwitch)
    {
         
         
        IpcSysJsonPara::MainStreamParam_t mainStreamParam[MAX_CHN_NUM], mainStreamParamBp[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam);
        rs_memcpy_s(mainStreamParamBp, sizeof(mainStreamParam), mainStreamParam, sizeof(mainStreamParam));
        IpcSysJsonPara::SubStreamParam_t subStreamParam[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam);
        IpcSysJsonPara::MobileStreamParam_t mobileStreamParam[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam);
#ifdef _SUPPORT_STREAM_FOURTH_
        IpcSysJsonPara::MobileStreamParam_t fourthStreamParam[MAX_CHN_NUM];
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, fourthStreamParam);
#endif
        unsigned int u32ChnParamBit = 0;
        for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
        {
            SET_BIT_UNINT(&u32ChnParamBit, i);
            if (bnewSwitch == 0)
            {
                mainStreamParam[i].AudioSwitch = 0;
                subStreamParam[i].AudioSwitch = 0;
                mobileStreamParam[i].AudioSwitch = 0;
#ifdef _SUPPORT_STREAM_FOURTH_
                fourthStreamParam[i].AudioSwitch = 0;
#endif
            }
            else
            {
                mainStreamParam[i].AudioSwitch = 1;
                subStreamParam[i].AudioSwitch = 1;
                mobileStreamParam[i].AudioSwitch = 1;
#ifdef _SUPPORT_STREAM_FOURTH_
                fourthStreamParam[i].AudioSwitch = 1;
#endif
            }
            if (i == MAX_CHN_NUM - 1)
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam, u32ChnParamBit, false);
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam, u32ChnParamBit, false);
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam, u32ChnParamBit, false);
#ifdef _SUPPORT_STREAM_FOURTH_
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, fourthStreamParam, u32ChnParamBit, false);
#endif
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp, mainStreamParam, u32ChnParamBit);
            }
        }
    }
}

#ifdef __PLATFORM_MTK_SSC327DE__
bool MainThread::JudgeSteamParamNeedReboot(int s32Chn, void *param, void *paramBp, int type)
{
    bool isInvirtualFrame = false, isVideoresChange = false, isVideocodelevelChange = false, isVideotypeChange = false;

    if (type == MENC_TYPE_BIGSTREAM)
    {
        IpcSysJsonPara::MainStreamParam_t *pstMainstreamParam = (IpcSysJsonPara::MainStreamParam_t *)param;
        IpcSysJsonPara::MainStreamParam_t *pstMainstreamParamBp = (IpcSysJsonPara::MainStreamParam_t *)paramBp;
        if (pstMainstreamParam[s32Chn].UseVideoTypePlus == 0 && pstMainstreamParamBp[s32Chn].UseVideoTypePlus == 0)
        {
            return false;
        }
        else if (pstMainstreamParam[s32Chn].UseVideoTypePlus != pstMainstreamParamBp[s32Chn].UseVideoTypePlus)
        {
            return true;
        }
        else
        {
            isInvirtualFrame = true;
        }

        if (pstMainstreamParam[s32Chn].VideoType != pstMainstreamParamBp[s32Chn].VideoType)
        {
            isVideotypeChange = true;
        }

        if (pstMainstreamParam[s32Chn].Resolution != pstMainstreamParamBp[s32Chn].Resolution)
        {
            isVideoresChange = true;
        }

        if (pstMainstreamParam[s32Chn].ProfileLevel != pstMainstreamParamBp[s32Chn].ProfileLevel)
        {
            isVideocodelevelChange = true;
        }

        if (isInvirtualFrame && (isVideotypeChange || isVideoresChange || isVideocodelevelChange))
        {
            return true;
        }
    }
    else if (type == MENC_TYPE_SMALLSTREAM)
    {
        IpcSysJsonPara::SubStreamParam_t *pstSubstreamParam = (IpcSysJsonPara::SubStreamParam_t *)param;
        IpcSysJsonPara::SubStreamParam_t *pstSubstreamParamBp = (IpcSysJsonPara::SubStreamParam_t *)paramBp;
        if (pstSubstreamParam[s32Chn].UseVideoTypePlus == 0 && pstSubstreamParamBp[s32Chn].UseVideoTypePlus == 0)
        {
            return false;
        }
        else if (pstSubstreamParam[s32Chn].UseVideoTypePlus != pstSubstreamParamBp[s32Chn].UseVideoTypePlus)
        {
            return true;
        }
        else
        {
            isInvirtualFrame = true;
        }

        if (pstSubstreamParam[s32Chn].VideoType != pstSubstreamParamBp[s32Chn].VideoType)
        {
            isVideotypeChange = true;
        }

        if (pstSubstreamParam[s32Chn].Resolution != pstSubstreamParamBp[s32Chn].Resolution)
        {
            isVideoresChange = true;
        }

        if (pstSubstreamParam[s32Chn].ProfileLevel != pstSubstreamParamBp[s32Chn].ProfileLevel)
        {
            isVideocodelevelChange = true;
        }

        if (isInvirtualFrame && (isVideotypeChange || isVideoresChange || isVideocodelevelChange))
        {
            return true;
        }
    }
    else if (type == MENC_TYPE_MOBILESTREAM)
    {
        IpcSysJsonPara::MobileStreamParam_t *pstMobilestreamParam = (IpcSysJsonPara::MobileStreamParam_t *)param;
        IpcSysJsonPara::MobileStreamParam_t *pstMobilestreamParamBp = (IpcSysJsonPara::MobileStreamParam_t *)paramBp;
        if (pstMobilestreamParam[s32Chn].UseVideoTypePlus == 0 && pstMobilestreamParamBp[s32Chn].UseVideoTypePlus == 0)
        {
            return false;
        }
        else if (pstMobilestreamParam[s32Chn].UseVideoTypePlus != pstMobilestreamParamBp[s32Chn].UseVideoTypePlus)
        {
            return true;
        }
        else
        {
            isInvirtualFrame = true;
        }

        if (pstMobilestreamParam[s32Chn].VideoType != pstMobilestreamParamBp[s32Chn].VideoType)
        {
            isVideotypeChange = true;
        }

        if (pstMobilestreamParam[s32Chn].Resolution != pstMobilestreamParamBp[s32Chn].Resolution)
        {
            isVideoresChange = true;
        }

        if (pstMobilestreamParam[s32Chn].ProfileLevel != pstMobilestreamParamBp[s32Chn].ProfileLevel)
        {
            isVideocodelevelChange = true;
        }

        if (isInvirtualFrame && (isVideotypeChange || isVideoresChange || isVideocodelevelChange))
        {
            return true;
        }
    }
#ifdef _SUPPORT_STREAM_FOURTH_
    else if (type == MENC_TYPE_FOURTHSTREAM)
    {
        IpcSysJsonPara::MobileStreamParam_t *pstMobilestreamParam = (IpcSysJsonPara::MobileStreamParam_t *)param;
        IpcSysJsonPara::MobileStreamParam_t *pstMobilestreamParamBp = (IpcSysJsonPara::MobileStreamParam_t *)paramBp;
        if (pstMobilestreamParam[s32Chn].UseVideoTypePlus == 0 && pstMobilestreamParamBp[s32Chn].UseVideoTypePlus == 0)
        {
            return false;
        }
        else if (pstMobilestreamParam[s32Chn].UseVideoTypePlus != pstMobilestreamParamBp[s32Chn].UseVideoTypePlus)
        {
            return true;
        }
        else
        {
            isInvirtualFrame = true;
        }

        if (pstMobilestreamParam[s32Chn].VideoType != pstMobilestreamParamBp[s32Chn].VideoType)
        {
            isVideotypeChange = true;
        }

        if (pstMobilestreamParam[s32Chn].Resolution != pstMobilestreamParamBp[s32Chn].Resolution)
        {
            isVideoresChange = true;
        }

        if (pstMobilestreamParam[s32Chn].ProfileLevel != pstMobilestreamParamBp[s32Chn].ProfileLevel)
        {
            isVideocodelevelChange = true;
        }

        if (isInvirtualFrame && (isVideotypeChange || isVideoresChange || isVideocodelevelChange))
        {
            return true;
        }
    }
#endif

    return false;
}
#endif

RS_VOID MainThread::DealWithCameraParam(IpcSysJsonPara::JsonParamType_E eType, void *pOldParam, void *pNewParam, unsigned int u32ChangeChnParamBit)
{
    IpcSysJsonPara::MainStreamParam_t mainStreamParam[MAX_CHN_NUM], mainStreamParamBp[MAX_CHN_NUM];
    IpcSysJsonPara::SubStreamParam_t subStreamParam[MAX_CHN_NUM], subStreamParamBp[MAX_CHN_NUM];
    IpcSysJsonPara::MobileStreamParam_t mobileStreamParam[MAX_CHN_NUM], mobileStreamParamBp[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam);
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam);
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam);
    rs_memcpy_s(mainStreamParamBp, sizeof(mainStreamParam), mainStreamParam, sizeof(mainStreamParam));
    rs_memcpy_s(subStreamParamBp, sizeof(subStreamParam), subStreamParam, sizeof(subStreamParam));
    rs_memcpy_s(mobileStreamParamBp, sizeof(mobileStreamParam), mobileStreamParam, sizeof(mobileStreamParam));

    int MainChange = 0, SubChange = 0, MoblieChange = 0;
    unsigned int u32ChnParamBit = u32ChangeChnParamBit;

    IpcSysJsonPara::CameraParam_t stOldParam[MAX_CHN_NUM], stNewParam[MAX_CHN_NUM];
    rs_memcpy_s(stOldParam, sizeof(stOldParam), pOldParam, sizeof(stOldParam));
    rs_memcpy_s(stNewParam, sizeof(stNewParam), pNewParam, sizeof(stNewParam));

    for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
    {
        if (stNewParam[s32Chn].Rotate == 1 || stNewParam[s32Chn].Rotate == 3)
        {
            Size_t size;
            size = GetImageSize((Resolution_E)subStreamParam[0].Resolution);

            if (size.h <= 256)
            {
                std::vector<Resolution_E> vResList = SensorManage::Instance()->GetResList(s32Chn, MENC_TYPE_SMALLSTREAM);
                for (int i = 0; i < vResList.size(); i++)
                {
                    if (subStreamParam[s32Chn].Resolution == vResList[i])
                    {
                        subStreamParam[s32Chn].Resolution = vResList[i + 1];
                        SubChange = 1;
                        SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
                        break;
                    }
                }
            }

            size = GetImageSize((Resolution_E)mobileStreamParam[s32Chn].Resolution);

            if (size.h <= 256)
            {
                std::vector<Resolution_E> vResList = SensorManage::Instance()->GetResList(s32Chn, MENC_TYPE_MOBILESTREAM);
                for (int i = 0; i < vResList.size(); i++)
                {
                    if (mobileStreamParam[s32Chn].Resolution == vResList[i])
                    {
                        mobileStreamParam[s32Chn].Resolution = vResList[i + 1];
                        SubChange = 1;
                        SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
                        break;
                    }
                }
            }
        }

        if (stNewParam[s32Chn].DwdrMode == 1)
        {
            if (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_IMX274)
            {
                if (mainStreamParam[s32Chn].Fps > 25)
                {
                    mainStreamParam[s32Chn].Fps = 25;
                    MainChange = 1;
                    SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
                }

                if (subStreamParam[s32Chn].Fps > 25)
                {
                    subStreamParam[s32Chn].Fps = 25;
                    SubChange = 1;
                    SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
                }

                if (mobileStreamParam[s32Chn].Fps > 25)
                {
                    mobileStreamParam[s32Chn].Fps = 25;
                    MoblieChange = 1;
                    SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
                }
            }
            else if (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_IMX307_2M ||
                     ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC4210 ||
                     ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC200AI || 
                     ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC2330)
            {
                if ((stNewParam[s32Chn].FlickerCtrl == 1 && mainStreamParam[s32Chn].Fps > 30) ||
                    (stNewParam[s32Chn].FlickerCtrl == 0 && mainStreamParam[s32Chn].Fps > 25))
                {
                    mainStreamParam[s32Chn].Fps = stNewParam[s32Chn].FlickerCtrl ? 30 : 25;
                    MainChange = 1;
                    SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
                }

                if ((stNewParam[s32Chn].FlickerCtrl == 1 && subStreamParam[s32Chn].Fps > 30) ||
                    (stNewParam[s32Chn].FlickerCtrl == 0 && subStreamParam[s32Chn].Fps > 25))
                {
                    subStreamParam[s32Chn].Fps = stNewParam[s32Chn].FlickerCtrl ? 30 : 25;
                    SubChange = 1;
                    SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
                }

                if ((stNewParam[s32Chn].FlickerCtrl == 1 && mobileStreamParam[s32Chn].Fps > 30) ||
                    (stNewParam[s32Chn].FlickerCtrl == 0 && mobileStreamParam[s32Chn].Fps > 25))
                {
                    mobileStreamParam[s32Chn].Fps = stNewParam[s32Chn].FlickerCtrl ? 30 : 25;
                    MoblieChange = 1;
                    SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
                }
            }
            else if (ProductType::Instance()->GetProductTypeInfo()->sensorType[s32Chn] == SENSOR_SC835HAI)
            {
                if (mainStreamParam[s32Chn].Fps > 20)
                {
                    mainStreamParam[s32Chn].Fps = 20;
                    MainChange = 1;
                    SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
                }

                if (subStreamParam[s32Chn].Fps > 20)
                {
                    subStreamParam[s32Chn].Fps = 20;
                    SubChange = 1;
                    SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
                }

                if (mobileStreamParam[s32Chn].Fps > 20)
                {
                    mobileStreamParam[s32Chn].Fps = 20;
                    MoblieChange = 1;
                    SET_BIT_UNINT(&u32ChnParamBit, s32Chn);
                }
            }
        }
    }

    
    SET_JSON_CHNPARAME(pIpcJParmManage(), eType, stNewParam, u32ChnParamBit, true);
    RsApplyParams::Instance()->ApplyParams(eType, stOldParam, stNewParam, u32ChnParamBit);

    if (MainChange == 1)
    {
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParam, u32ChnParamBit, false);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MAIN, mainStreamParamBp, mainStreamParam, u32ChnParamBit);
        MainChange = 0;
    }

    if (SubChange == 1)
    {
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParam, u32ChnParamBit, false);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_SUB, subStreamParamBp, subStreamParam, u32ChnParamBit);
        SubChange = 0;
    }

    if (MoblieChange == 1)
    {
        SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParam, u32ChnParamBit, false);
        RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_STREAM_MOBILE, mobileStreamParamBp, mobileStreamParam, u32ChnParamBit);
        MoblieChange = 0;
    }
}

RS_S32 MainThread::HomeCarmaPanCtrl(RS_S32 s32Cmd, RS_S32 s32Index, RS_S32 s32Param2)
{
    DEBUG("OK");
    return 0;
}

RS_S32 MainThread::DfCtrl(RS_U32 u32Channel, RS_S32 s32Cmd, RS_S32 s32Index, RS_S32 s32Param2)
{
    DEBUG("[CH%d] s32Cmd = %d, s32Index = %d, s32Param2 = %d", u32Channel + 1, s32Cmd, s32Index, s32Param2);
    RS_U32 u32CurrentCmd = FOCUS_MAX;

    if ((pIpcJParmManage().getFuncSwitch()->AutoFocusEnable || pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable) &&
        (pIpcJParmManage().getFuncSwitch()->Box485Enable == RS_FALSE))  
    {
        switch (s32Cmd)
        {
        case PTZLOCAL_CMD_ZOOMIN:
        {
            if (RS_TRUE == pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable)
            {
                SetFocusParam(u32Channel, FOCUS_ZOOM_IN, s32Index, s32Param2);
            }
        }
        break;
        case PTZLOCAL_CMD_ZOOMOUT:
        {
            if (RS_TRUE == pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable)
            {
                SetFocusParam(u32Channel, FOCUS_ZOOM_OUT, 0, s32Param2);
            }
        }
        break;
        case PTZLOCAL_CMD_FOCUSNEAR:
        {
            if (RS_TRUE == pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable)
            {
                SetFocusParam(u32Channel, FOCUS_NEAR, s32Index, s32Param2);
            }
        }
        break;
        case PTZLOCAL_CMD_FOCUSFAR:
        {
            if (RS_TRUE == pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable)
            {
                SetFocusParam(u32Channel, FOCUS_FAR, s32Index, s32Param2);
            }
        }
        break;
        case PTZLOCAL_CMD_SETPRESET:
            break;
        case PTZLOCAL_CMD_CLEARPRESET:
            break;
        case PTZLOCAL_CMD_CALLPRESET:
            break;
        case PTZLOCAL_CMD_DEFAULT:
        {
            if (RS_TRUE == pIpcJParmManage().getFuncSwitch()->ZoomFocusEnable)
            {
                SetFocusParam(u32Channel, FOCUS_CALLRESET, 0, 0);
            }
        }
        break;
        case PTZLOCAL_ZOOM_POSITION:
        {
            SetFocusParam(u32Channel, FOCUS_ZOOMPOSITION, s32Index, 0);
        }
        break;
        case PTZLOCAL_FOCUS_POSITION:
        {
            SetFocusParam(u32Channel, FOCUS_FOCUSPOSITION, s32Index, 0);
        }
        break;
        case PTZLOCAL_ZOOM_MOVE:
        {
            if (s32Param2 == 1)
            {
                GetAutoFocusCurCmd(u32Channel, u32CurrentCmd);
                if (u32CurrentCmd != FOCUS_AUTOFOCUS)
                {
                    SetFocusParam(u32Channel, FOCUS_ZOOM_IN, s32Index, 0);
                }
            }
            else if (s32Param2 == 0)
            {
                GetAutoFocusCurCmd(u32Channel, u32CurrentCmd);
                if (u32CurrentCmd != FOCUS_AUTOFOCUS)
                {
                    SetFocusParam(u32Channel, FOCUS_ZOOM_OUT, s32Index, 0);
                }
            }
            else if (s32Param2 == 2)
            {
                mSleep(50);
                GetAutoFocusCurCmd(u32Channel, u32CurrentCmd);
                if (u32CurrentCmd != FOCUS_AUTOFOCUS)
                {
                    SetFocusParam(u32Channel, FOCUS_ZOOM_OUT, s32Index, 1);
                }
            }
        }
        break;
        case PTZLOCAL_FOCUS_MOVE:
        {
            if (s32Param2 == 1)
            {
                SetFocusParam(u32Channel, FOCUS_NEAR, s32Index, 0);
            }
            else if (s32Param2 == 0)
            {
                SetFocusParam(u32Channel, FOCUS_FAR, s32Index, 0);
            }
            else if (s32Param2 == 2)
            {
                mSleep(50);
                SetFocusParam(u32Channel, FOCUS_FAR, s32Index, 1);
            }
        }
        break;
        case PTZLOCAL_REFRESH_INFOR:
        {
            SetFocusParam(u32Channel, FOCUS_REFREASH, 0, 0);
        }
        break;
        case PTZLOCAL_AUTO_FOCUS:
        {
            SetFocusParam(u32Channel, FOCUS_AUTOFOCUS, 0, 0);
        }
        break;
        case PTZLOCAL_AREA_FOCUS:
            break;
        case PTZLOCAL_CALIBRATION_SETTING:
        {
            SetFocusParam(u32Channel, FOCUS_CALIBRATION, 0, 0);
        }
        break;
        default:
            break;
        }
    }

    return 0;
}

#ifdef _SUPPORT_DDNS_
RS_VOID MainThread::DdnsGetReturnValue(RS_S32 ret, RS_VOID* para)
{
	if(para)
	{
		MainThread *pCMainthread = (MainThread *)para;
		pCMainthread->m_ddnsRetVal = ret;
	}
}

RS_S32 MainThread::DDNSTest()
{
	if(pIpcJParmManage().getFuncSwitch()->DdnsEnable)
	{
		m_ddnsRetVal = -1024;
		Ddns::Instance()->DdnsUpdate(DdnsGetReturnValue, this);
		RS_U32 count = 0;

        while(m_ddnsRetVal == -1024 && ++count != 360)
        {
            mSleep(500);
        }
        if(count == 720)
        {
            m_ddnsRetVal = 1;
        }
			
		DEBUG("m_ddnsRetVal = %d", m_ddnsRetVal);
		return m_ddnsRetVal;
	}
	
    return -1;
}
#endif

#ifdef _SUPPORT_NETHDD_
RS_BOOL MainThread::isNasChangeHdd()
{
    return NasManage::Instance()->getNasChangeFg();
}
#endif

RS_U8 MainThread::RecordGetRecStop()
{
    if (CRecordManage::Instance())
    {
        return CRecordManage::Instance()->GetRecStop();
    }
    else
    {
        return 0;
    }
}
