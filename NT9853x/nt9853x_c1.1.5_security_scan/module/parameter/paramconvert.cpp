#include "paramconvert.h"
#include "parameter.h"
#include "mainthread.h"
#ifdef _SUPPORT_INT_V3_
#include "intelligent.h"
#endif
#ifdef __cplusplus
extern "C"
{
#endif
    extern int compress(unsigned char *dest, unsigned long *destLen, const unsigned char *source, unsigned long sourceLen);
    extern int uncompress(unsigned char *dest, unsigned long *destLen, const unsigned char *source, unsigned long sourceLen);
#ifdef __cplusplus
}
#endif

void ParamOldConvertNew(bool isNeedReadFromFlash)
{
    IpcParameter::Instance()->InitSysParam(isNeedReadFromFlash);

	if(isNeedReadFromFlash)
	{
		KeyParamOld_t stKeyParam{};
		IpcParameter::Instance()->GetParameter(TYPE_KEY_OLD, &stKeyParam);
		pIpcJParmManage().SetParameterWithoutLock(IpcSysJsonPara::TYPE_KEY, &stKeyParam);
	}

    /******event*******/
    EventAreaParamConvert();

/******ai*******/
#ifdef _SUPPORT_INT_V3_
    AIAreaParamConvert();
#endif
    /******device******/
    DeviceAreaParamConvert();

    /****** expand *******/
    ExpandAreaParamConvert();

    /******* live ********/
    LiveAreaParamConvert();

    /******** network ********/
    NetworkAreaParamConvert();

    /********* record ************/
    RecordAreaParamConvert();

    /********* stream ************/
    StreamAreaParamConvert();

    /********* system ************/
    SystemAreaParamConvert();

    /********* schedule ************/
    ScheduleAreaParamConvert();

    ParamOldToNew();

     
    MainThread::Instance()->m_bBlockedRestart = RS_TRUE;
    WRITE_JSON_TO_FLASH(pIpcJParmManage(), FLASH_PARAM_ALL, MainThread::blocked_restart_callback);
    while (MainThread::Instance()->m_bBlockedRestart)
        sleep(1);

    if (isNeedReadFromFlash)
    {
        MainThread::Instance()->m_bBlockedRestart = RS_TRUE;
        WRITE_JSON_TO_FLASH(pIpcJParmManage(), FLASH_PARAM_ALL, MainThread::blocked_restart_callback);
        while (MainThread::Instance()->m_bBlockedRestart)
            sleep(1);
    }
}

/********************************** alarm *****************************************/
void IOParamConvert()
{
    const IOParamOld_t *pstAlarmIOParam = IpcParameter::Instance()->GetStructPtr<IOParamOld_t>(TYPE_ALARM_IO_OLD);
    IpcSysJsonPara::IOParam_t stAlarmIOParam[MAX_ALARMIO_GROUPNUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_IO, stAlarmIOParam);

    for (int chn = 0; chn < MAX_ALARMIO_GROUPNUM; chn++)
    {
        stAlarmIOParam[chn].IoAlarmSet = pstAlarmIOParam->IoAlarmSet;
        stAlarmIOParam[chn].AlarmSetting = pstAlarmIOParam->AlarmSetting;
        stAlarmIOParam[chn].AlarmOutTime = pstAlarmIOParam->AlarmOutTime;
        stAlarmIOParam[chn].RecordDelayTime = pstAlarmIOParam->RecordDelayTime;
        stAlarmIOParam[chn].AlarmOutManager = pstAlarmIOParam->AlarmOutManager[0];
        stAlarmIOParam[chn].EmailLink = pstAlarmIOParam->EmailLink;
        stAlarmIOParam[chn].RecordSwitch = pstAlarmIOParam->RecordSwitch;
        stAlarmIOParam[chn].FtpUploadSwitch = pstAlarmIOParam->FtpUploadSwitch;
        stAlarmIOParam[chn].CloudSwitch = pstAlarmIOParam->CloudSwitch;
        stAlarmIOParam[chn].PushSwitch = pstAlarmIOParam->PushSwitch;
        stAlarmIOParam[chn].FtpVdUploadSwitch = pstAlarmIOParam->FtpVdUploadSwitch;
        stAlarmIOParam[chn].LightLinkage = pstAlarmIOParam->LightLinkage;
        stAlarmIOParam[chn].FlameDetection = pstAlarmIOParam->FlameDetection;
        stAlarmIOParam[chn].CloudVdSwitch = pstAlarmIOParam->CloudVdSwitch;
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_IO, stAlarmIOParam, false);
}

void EventMotionParamConvert()
{
    const EventMotionParamOld_t *pstAlarmEventMdParam = IpcParameter::Instance()->GetStructPtr<EventMotionParamOld_t>(TYPE_ALARM_EVENT_OLD);
    IpcSysJsonPara::EventMotionParam_t stAlarmEventMdParam[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_EVENT, stAlarmEventMdParam);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        rs_memcpy_s(stAlarmEventMdParam[chn].name, sizeof(stAlarmEventMdParam[chn].name), pstAlarmEventMdParam->name, sizeof(pstAlarmEventMdParam->name));
        rs_memcpy_s(stAlarmEventMdParam[chn].UserName, sizeof(stAlarmEventMdParam[chn].UserName), pstAlarmEventMdParam->UserName, sizeof(pstAlarmEventMdParam->UserName));
        rs_memcpy_s(stAlarmEventMdParam[chn].password, sizeof(stAlarmEventMdParam[chn].password), pstAlarmEventMdParam->password, sizeof(pstAlarmEventMdParam->password));
        rs_memcpy_s(stAlarmEventMdParam[chn].addr, sizeof(stAlarmEventMdParam[chn].addr), pstAlarmEventMdParam->addr, sizeof(pstAlarmEventMdParam->addr));
        rs_memcpy_s(stAlarmEventMdParam[chn].MulticastAddr, sizeof(stAlarmEventMdParam[chn].MulticastAddr), pstAlarmEventMdParam->MulticastAddr, sizeof(pstAlarmEventMdParam->MulticastAddr));
        rs_memcpy_s(stAlarmEventMdParam[chn].url, sizeof(stAlarmEventMdParam[chn].url), pstAlarmEventMdParam->url, sizeof(pstAlarmEventMdParam->url));
        stAlarmEventMdParam[chn].udp_port = pstAlarmEventMdParam->udp_port;
        stAlarmEventMdParam[chn].port = pstAlarmEventMdParam->port;
        stAlarmEventMdParam[chn].keepAliveInterval = pstAlarmEventMdParam->keepAliveInterval;
        stAlarmEventMdParam[chn].EventEnable = pstAlarmEventMdParam->EventEnable;
        stAlarmEventMdParam[chn].Method = pstAlarmEventMdParam->Method;
        stAlarmEventMdParam[chn].udpMethod = pstAlarmEventMdParam->udpMethod;
        stAlarmEventMdParam[chn].pushWay = pstAlarmEventMdParam->pushWay;
        rs_memcpy_s(stAlarmEventMdParam[chn].LinkagePushSwitch, sizeof(stAlarmEventMdParam[chn].LinkagePushSwitch), pstAlarmEventMdParam->LinkagePushSwitch, sizeof(pstAlarmEventMdParam->LinkagePushSwitch));
    }
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_EVENT, stAlarmEventMdParam, false);
}

void MotionParamConvert()
{
    const MotionParamOld_t *pstMotionAlarmParam = IpcParameter::Instance()->GetStructPtr<MotionParamOld_t>(TYPE_ALARM_MOTION_OLD);
    IpcSysJsonPara::MotionParam_t stAlarmMotion[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, stAlarmMotion);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stAlarmMotion[chn].MotionSwitch = pstMotionAlarmParam->MotionSwitch;
        stAlarmMotion[chn].Sensitivity = pstMotionAlarmParam->Sensitivity;
        rs_memcpy_s(stAlarmMotion[chn].RegionSetting, sizeof(stAlarmMotion[chn].RegionSetting), pstMotionAlarmParam->RegionSetting, sizeof(pstMotionAlarmParam->RegionSetting));
        stAlarmMotion[chn].AlarmOutTime = pstMotionAlarmParam->AlarmOutTime;
        stAlarmMotion[chn].RecordDelayTime = pstMotionAlarmParam->RecordDelayTime;
        stAlarmMotion[chn].AlarmOutManager = pstMotionAlarmParam->AlarmOutManager[0];
        stAlarmMotion[chn].EmailLink = pstMotionAlarmParam->EmailLink;
        stAlarmMotion[chn].RecordSwitch = pstMotionAlarmParam->RecordSwitch;
        stAlarmMotion[chn].FtpUploadSwitch = pstMotionAlarmParam->FtpUploadSwitch;
        stAlarmMotion[chn].CloudSwitch = pstMotionAlarmParam->CloudSwitch;
        stAlarmMotion[chn].PushSwitch = pstMotionAlarmParam->PushSwitch;
        stAlarmMotion[chn].OnvifSensitivity = pstMotionAlarmParam->OnvifSensitivity;
        stAlarmMotion[chn].SensitivityExNight = pstMotionAlarmParam->SensitivityExNight;
        stAlarmMotion[chn].LightLinkage = pstMotionAlarmParam->LightLinkage;
        stAlarmMotion[chn].FtpVdUploadSwitch = pstMotionAlarmParam->FtpVdUploadSwitch;
        stAlarmMotion[chn].SMDswitch = pstMotionAlarmParam->SMDswitch;
        stAlarmMotion[chn].CloudVdSwitch = pstMotionAlarmParam->CloudVdSwitch;
        stAlarmMotion[chn].MotionZoneMode = pstMotionAlarmParam->MotionZoneMode;
        stAlarmMotion[chn].MotionZoneWidth = pstMotionAlarmParam->MotionZoneWidth;
        stAlarmMotion[chn].MotionZoneHeight = pstMotionAlarmParam->MotionZoneHeight;
        stAlarmMotion[chn].MotionZoneMaxRegionNum = pstMotionAlarmParam->MotionZoneMaxRegionNum;
        rs_memcpy_s(stAlarmMotion[chn].MotionZoneCoordinates, sizeof(stAlarmMotion[chn].MotionZoneCoordinates), pstMotionAlarmParam->MotionZoneCoordinates, sizeof(pstMotionAlarmParam->MotionZoneCoordinates));
    }
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MOTION, stAlarmMotion, false);
}

void ODParamConvert()
{
    const ODParamOld_t *pstODAlarmParam = IpcParameter::Instance()->GetStructPtr<ODParamOld_t>(TYPE_ALARM_OD_OLD);
    IpcSysJsonPara::ODParam_t stAlarmOD[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OD, stAlarmOD);

    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stAlarmOD[chn].ODSwitch = pstODAlarmParam->ODSwitch;
        stAlarmOD[chn].Sensitivity = pstODAlarmParam->Sensitivity;
        stAlarmOD[chn].AlarmOutTime = pstODAlarmParam->AlarmOutTime;
        stAlarmOD[chn].RecordDelayTime = pstODAlarmParam->RecordDelayTime;
        stAlarmOD[chn].AlarmOutManager = pstODAlarmParam->AlarmOutManager[0];
        stAlarmOD[chn].EmailLink = pstODAlarmParam->EmailLink;
        stAlarmOD[chn].RecordSwitch = pstODAlarmParam->RecordSwitch;
        stAlarmOD[chn].FtpUploadSwitch = pstODAlarmParam->FtpUploadSwitch;
        stAlarmOD[chn].CloudSwitch = pstODAlarmParam->CloudSwitch;
        stAlarmOD[chn].PushSwitch = pstODAlarmParam->PushSwitch;
        stAlarmOD[chn].FtpVdUploadSwitch = pstODAlarmParam->FtpVdUploadSwitch;
        stAlarmOD[chn].CloudVdSwitch = pstODAlarmParam->CloudVdSwitch;
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OD, stAlarmOD, false);
}

void NetAbnormalParamConvert()
{
    const NetAbnormalParamOld_t *pstNetAlarmParam = IpcParameter::Instance()->GetStructPtr<NetAbnormalParamOld_t>(TYPE_ALARM_NET_OLD);
    IpcSysJsonPara::NetAbnormalParam_t stAlarmNet;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_NET, stAlarmNet);

    stAlarmNet.netBreakSwitch = pstNetAlarmParam->netBreakSwitch;
    stAlarmNet.ipPusableSwitch = pstNetAlarmParam->ipPusableSwitch;
    rs_memcpy_s(stAlarmNet.netBreakAlarmOut, sizeof(stAlarmNet.netBreakAlarmOut), pstNetAlarmParam->netBreakAlarmOut, sizeof(pstNetAlarmParam->netBreakAlarmOut));
    rs_memcpy_s(stAlarmNet.ipPusableAlarmOut, sizeof(stAlarmNet.ipPusableAlarmOut), pstNetAlarmParam->ipPusableAlarmOut, sizeof(pstNetAlarmParam->ipPusableAlarmOut));

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_NET, stAlarmNet, false);
}

void MotionPirParamConvert()
{
    const MotionPirParamOld_t *pstMotionPirParam = IpcParameter::Instance()->GetStructPtr<MotionPirParamOld_t>(TYPE_ALARM_PIR_MOTION_OLD);
    IpcSysJsonPara::MotionPirParam_t stMotionPirParam[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, stMotionPirParam);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stMotionPirParam[chn].MotionPirSwitch = pstMotionPirParam->MotionPirSwitch;
        stMotionPirParam[chn].Sensitivity = pstMotionPirParam->Sensitivity;
        rs_memcpy_s(stMotionPirParam[chn].RegionSetting, sizeof(stMotionPirParam[chn].RegionSetting), pstMotionPirParam->RegionSetting, sizeof(pstMotionPirParam->RegionSetting));
        stMotionPirParam[chn].AlarmOutTime = pstMotionPirParam->AlarmOutTime;
        stMotionPirParam[chn].RecordDelayTime = pstMotionPirParam->RecordDelayTime;
        stMotionPirParam[chn].AlarmOutManager = pstMotionPirParam->AlarmOutManager[0];
        stMotionPirParam[chn].EmailLink = pstMotionPirParam->EmailLink;
        stMotionPirParam[chn].RecordSwitch = pstMotionPirParam->RecordSwitch;
        stMotionPirParam[chn].FtpUploadSwitch = pstMotionPirParam->FtpUploadSwitch;
        stMotionPirParam[chn].CloudSwitch = pstMotionPirParam->CloudSwitch;
        stMotionPirParam[chn].PushSwitch = pstMotionPirParam->PushSwitch;
        stMotionPirParam[chn].OnvifSensitivity = pstMotionPirParam->OnvifSensitivity;
        stMotionPirParam[chn].LightLinkage = pstMotionPirParam->LightLinkage;
        stMotionPirParam[chn].FtpVdUploadSwitch = pstMotionPirParam->FtpVdUploadSwitch;
        stMotionPirParam[chn].CloudVdSwitch = pstMotionPirParam->CloudVdSwitch;
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PIR_MOTION, stMotionPirParam, false);
}

void SoundDetectionParamConvert()
{
    const SoundDetectionParamOld_t *pstSoundDetectionParam = IpcParameter::Instance()->GetStructPtr<SoundDetectionParamOld_t>(TYPE_SOUND_DETECTION_OLD);
    IpcSysJsonPara::SoundDetectionParam_t stSoundDetectionParam[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SOUND_DETECTION, stSoundDetectionParam);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stSoundDetectionParam[chn].AudioAlarmSwitch = pstSoundDetectionParam->AudioAlarmSwitch;
        stSoundDetectionParam[chn].RiseSwitch = pstSoundDetectionParam->RiseSwitch;
        stSoundDetectionParam[chn].SoundIntensity = pstSoundDetectionParam->SoundIntensity;
        stSoundDetectionParam[chn].RiseSensitivity = pstSoundDetectionParam->RiseSensitivity;
        stSoundDetectionParam[chn].DeclineSensitivity = pstSoundDetectionParam->DeclineSensitivity;
        stSoundDetectionParam[chn].DeclineSwitch = pstSoundDetectionParam->DeclineSwitch;
        stSoundDetectionParam[chn].AlarmOut = pstSoundDetectionParam->AlarmOut;
        stSoundDetectionParam[chn].AlarmOutTime = pstSoundDetectionParam->AlarmOutTime;
        stSoundDetectionParam[chn].RecordSwitch = pstSoundDetectionParam->RecordSwitch;
        stSoundDetectionParam[chn].RecordDelayTime = pstSoundDetectionParam->RecordDelayTime;
        stSoundDetectionParam[chn].EmailLink = pstSoundDetectionParam->EmailLink;
        stSoundDetectionParam[chn].FtpUploadSwitch = pstSoundDetectionParam->FtpUploadSwitch;
        stSoundDetectionParam[chn].AudioInputEnable = pstSoundDetectionParam->AudioInputEnable;
        stSoundDetectionParam[chn].AlarmAudioLink = pstSoundDetectionParam->AlarmAudioLink;
        rs_memcpy_s(stSoundDetectionParam[chn].TimeSchedule, sizeof(stSoundDetectionParam[chn].TimeSchedule), pstSoundDetectionParam->TimeSchedule, sizeof(pstSoundDetectionParam->TimeSchedule));
        stSoundDetectionParam[chn].CloudSwitch = pstSoundDetectionParam->CloudSwitch;
        rs_memcpy_s(stSoundDetectionParam[chn].AlarmAudioName, sizeof(stSoundDetectionParam[chn].AlarmAudioName), pstSoundDetectionParam->AlarmAudioName, sizeof(pstSoundDetectionParam->AlarmAudioName));
        stSoundDetectionParam[chn].FtpVdUploadSwitch = pstSoundDetectionParam->FtpVdUploadSwitch;
        stSoundDetectionParam[chn].CloudVdSwitch = pstSoundDetectionParam->CloudVdSwitch;
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SOUND_DETECTION, stSoundDetectionParam, false);
}

void EventAreaParamConvert()
{
    IOParamConvert();
    EventMotionParamConvert();
    MotionParamConvert();
    ODParamConvert();
    NetAbnormalParamConvert();
    MotionPirParamConvert();
    SoundDetectionParamConvert();
}

/*********************************** ai *************************************/
#ifdef _SUPPORT_INT_V3_
void PerimeterLineParamConvert()
{
    const PerimeterLineParamOld_t *pstLCDAlarmParam = IpcParameter::Instance()->GetStructPtr<PerimeterLineParamOld_t>(TYPE_ALARM_PEA_LINE_OLD);
    IpcSysJsonPara::PerimeterLineParam_t stAlarmLCD[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stAlarmLCD);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stAlarmLCD[chn].ChnSwitch = pstLCDAlarmParam->ChnSwitch;
        stAlarmLCD[chn].AlarmOutTime = pstLCDAlarmParam->AlarmOutTime;
        stAlarmLCD[chn].RecordDelayTime = pstLCDAlarmParam->RecordDelayTime;
        stAlarmLCD[chn].AlarmOutManager = pstLCDAlarmParam->AlarmOutManager[0];
        stAlarmLCD[chn].EmailLink = pstLCDAlarmParam->EmailLink;
        stAlarmLCD[chn].RecordSwitch = pstLCDAlarmParam->RecordSwitch;
        stAlarmLCD[chn].FtpUploadSwitch = pstLCDAlarmParam->FtpUploadSwitch;
        stAlarmLCD[chn].CloudSwitch = pstLCDAlarmParam->CloudSwitch;
        stAlarmLCD[chn].RuleSwitch = 0;
        stAlarmLCD[chn].LineTwoWay = pstLCDAlarmParam->LineTwoWay;
        stAlarmLCD[chn].Scene = pstLCDAlarmParam->Scene;
        // stAlarmLCD[chn].Sensitive = pstLCDAlarmParam->Sensitive;
        if (pstLCDAlarmParam->Sensitive == 0)
            stAlarmLCD[chn].Sensitive = 25;
        else if (pstLCDAlarmParam->Sensitive == 1)
            stAlarmLCD[chn].Sensitive = 50;
        else if (pstLCDAlarmParam->Sensitive == 2)
            stAlarmLCD[chn].Sensitive = 75;
        else if (pstLCDAlarmParam->Sensitive == 3)
            stAlarmLCD[chn].Sensitive = 100;

        stAlarmLCD[chn].IVALines = pstLCDAlarmParam->IVALines;
        stAlarmLCD[chn].DrawLineEnable = pstLCDAlarmParam->DrawLineEnable;
        stAlarmLCD[chn].FtpVdUploadSwitch = pstLCDAlarmParam->FtpVdUploadSwitch;
        stAlarmLCD[chn].CheckPdVd = pstLCDAlarmParam->CheckPdVd;
        stAlarmLCD[chn].CloudVdSwitch = pstLCDAlarmParam->CloudVdSwitch;
    }

#if defined(_SDK_SC30KQ_128M_)
    const PerimeterParamOld_t *pstPerimeterParam = IpcParameter::Instance()->GetStructPtr<PerimeterParamOld_t>(TYPE_ALARM_PEA_PERIMETER_OLD);
    if (pstPerimeterParam->ChnSwitch)
    {
        for (int chn = 0; chn < MAX_CHN_NUM; chn++)
        {
            stAlarmLCD[chn].ChnSwitch = 0;
        }
    }
#endif

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_LINE, stAlarmLCD, false);
}

void PerimeterParamConvert()
{
    const PerimeterParamOld_t *pstPerimeterParam = IpcParameter::Instance()->GetStructPtr<PerimeterParamOld_t>(TYPE_ALARM_PEA_PERIMETER_OLD);
    IpcSysJsonPara::PerimeterParam_t stPerimeterParam[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPerimeterParam);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stPerimeterParam[chn].ChnSwitch = pstPerimeterParam->ChnSwitch;
        stPerimeterParam[chn].AlarmOutTime = pstPerimeterParam->AlarmOutTime;
        stPerimeterParam[chn].RecordDelayTime = pstPerimeterParam->RecordDelayTime;
        stPerimeterParam[chn].AlarmOutManager = pstPerimeterParam->AlarmOutManager[0];
        stPerimeterParam[chn].EmailLink = pstPerimeterParam->EmailLink;
        stPerimeterParam[chn].RecordSwitch = pstPerimeterParam->RecordSwitch;
        stPerimeterParam[chn].FtpUploadSwitch = pstPerimeterParam->FtpUploadSwitch;
        stPerimeterParam[chn].CloudSwitch = pstPerimeterParam->CloudSwitch;
        stPerimeterParam[chn].RuleSwitch = pstPerimeterParam->RuleSwitch;
        stPerimeterParam[chn].RuleType = pstPerimeterParam->RuleType;
        stPerimeterParam[chn].Scene = pstPerimeterParam->Scene;
        stPerimeterParam[chn].Sensitive = pstPerimeterParam->Sensitive;
        stPerimeterParam[chn].IVALines = pstPerimeterParam->IVALines;
        stPerimeterParam[chn].DrawLineEnable = pstPerimeterParam->DrawLineEnable;
        stPerimeterParam[chn].FtpVdUploadSwitch = pstPerimeterParam->FtpVdUploadSwitch;
        stPerimeterParam[chn].CheckPdVd = pstPerimeterParam->CheckPdVd;
        stPerimeterParam[chn].CloudVdSwitch = pstPerimeterParam->CloudVdSwitch;

        for (int i = 0; i < 4; i++) 
        {
            stPerimeterParam[chn].RuleLine[4 * i].StartX = pstPerimeterParam->RuleLine[2 * i].StartX;
            stPerimeterParam[chn].RuleLine[4 * i].StartY = pstPerimeterParam->RuleLine[2 * i].StartY;
            stPerimeterParam[chn].RuleLine[4 * i].EndX = pstPerimeterParam->RuleLine[2 * i].EndX;
            stPerimeterParam[chn].RuleLine[4 * i].EndY = pstPerimeterParam->RuleLine[2 * i].EndY;
            stPerimeterParam[chn].RuleLine[4 * i + 1].StartX = pstPerimeterParam->RuleLine[2 * i + 1].StartX;
            stPerimeterParam[chn].RuleLine[4 * i + 1].StartY = pstPerimeterParam->RuleLine[2 * i + 1].StartY;
            stPerimeterParam[chn].RuleLine[4 * i + 1].EndX = pstPerimeterParam->RuleLine[2 * i + 1].EndX;
            stPerimeterParam[chn].RuleLine[4 * i + 1].EndY = pstPerimeterParam->RuleLine[2 * i + 1].EndY;
            rs_memcpy_s(&stPerimeterParam[chn].RuleLine[4 * i + 2], sizeof(Line_t), &stPerimeterParam[chn].RuleLine[4 * i + 1], sizeof(Line_t));
            rs_memcpy_s(&stPerimeterParam[chn].RuleLine[4 * i + 3], sizeof(Line_t), &stPerimeterParam[chn].RuleLine[4 * i + 1], sizeof(Line_t));
        }
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PEA_PERIMETER, stPerimeterParam, false);
}

void OscParamConvert()
{
    const OscParamOld_t *pstSODAlarmParam = IpcParameter::Instance()->GetStructPtr<OscParamOld_t>(TYPE_ALARM_OSC_OLD);
    IpcSysJsonPara::OscParam_t stSODAlarm[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OSC, stSODAlarm);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stSODAlarm[chn].ChnSwitch = pstSODAlarmParam->ChnSwitch;
        stSODAlarm[chn].AlarmOutTime = pstSODAlarmParam->AlarmOutTime;
        stSODAlarm[chn].RecordDelayTime = pstSODAlarmParam->RecordDelayTime;
        stSODAlarm[chn].AlarmOutManager = pstSODAlarmParam->AlarmOutManager[0];
        stSODAlarm[chn].EmailLink = pstSODAlarmParam->EmailLink;
        stSODAlarm[chn].RecordSwitch = pstSODAlarmParam->RecordSwitch;
        stSODAlarm[chn].FtpUploadSwitch = pstSODAlarmParam->FtpUploadSwitch;
        stSODAlarm[chn].CloudSwitch = pstSODAlarmParam->CloudSwitch;
        stSODAlarm[chn].RuleSwitch = pstSODAlarmParam->RuleSwitch;
        stSODAlarm[chn].RuleType = pstSODAlarmParam->RuleType;
        rs_memcpy_s(stSODAlarm[chn].RuleRectEnable, sizeof(stSODAlarm[chn].RuleRectEnable), pstSODAlarmParam->RuleRectEnable, sizeof(pstSODAlarmParam->RuleRectEnable));
        stSODAlarm[chn].Scene = pstSODAlarmParam->Scene;
        stSODAlarm[chn].Sensitive = pstSODAlarmParam->Sensitive;
        stSODAlarm[chn].IVALines = pstSODAlarmParam->IVALines;
        stSODAlarm[chn].DrawLineEnable = pstSODAlarmParam->DrawLineEnable;
        stSODAlarm[chn].FtpVdUploadSwitch = pstSODAlarmParam->FtpVdUploadSwitch;

        for (int i = 0; i < 4; i++) 
        {
            stSODAlarm[chn].RuleRect[4 * i].StartX = pstSODAlarmParam->RuleRect[2 * i].StartX;
            stSODAlarm[chn].RuleRect[4 * i].StartY = pstSODAlarmParam->RuleRect[2 * i].StartY;
            stSODAlarm[chn].RuleRect[4 * i].EndX = pstSODAlarmParam->RuleRect[2 * i].EndX;
            stSODAlarm[chn].RuleRect[4 * i].EndY = pstSODAlarmParam->RuleRect[2 * i].EndY;
            stSODAlarm[chn].RuleRect[4 * i + 1].StartX = pstSODAlarmParam->RuleRect[2 * i + 1].StartX;
            stSODAlarm[chn].RuleRect[4 * i + 1].StartY = pstSODAlarmParam->RuleRect[2 * i + 1].StartY;
            stSODAlarm[chn].RuleRect[4 * i + 1].EndX = pstSODAlarmParam->RuleRect[2 * i + 1].EndX;
            stSODAlarm[chn].RuleRect[4 * i + 1].EndY = pstSODAlarmParam->RuleRect[2 * i + 1].EndY;
            rs_memcpy_s(&stSODAlarm[chn].RuleRect[4 * i + 2], sizeof(Line_t), &stSODAlarm[chn].RuleRect[4 * i + 1], sizeof(Line_t));
            rs_memcpy_s(&stSODAlarm[chn].RuleRect[4 * i + 3], sizeof(Line_t), &stSODAlarm[chn].RuleRect[4 * i + 1], sizeof(Line_t));
        }
        stSODAlarm[chn].CloudVdSwitch = pstSODAlarmParam->CloudVdSwitch;
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_OSC, stSODAlarm, false);
}

void PDParamConvert()
{
    const PDFDCCParamOld_t *pstPDAlarmParam = IpcParameter::Instance()->GetStructPtr<PDFDCCParamOld_t>(TYPE_ALARM_PD_OLD);
    IpcSysJsonPara::PDFDCCParam_t stPDAlarm[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PD, stPDAlarm);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stPDAlarm[chn].ChnSwitch = pstPDAlarmParam->ChnSwitch;
        stPDAlarm[chn].AlarmOutTime = pstPDAlarmParam->AlarmOutTime;
        stPDAlarm[chn].RecordDelayTime = pstPDAlarmParam->RecordDelayTime;
        stPDAlarm[chn].AlarmOutManager = pstPDAlarmParam->AlarmOutManager[0];
        stPDAlarm[chn].RecordSwitch = pstPDAlarmParam->RecordSwitch;
        stPDAlarm[chn].EmailLink = pstPDAlarmParam->EmailLink;
        stPDAlarm[chn].FtpUploadSwitch = pstPDAlarmParam->FtpUploadSwitch;
        stPDAlarm[chn].CloudSwitch = pstPDAlarmParam->CloudSwitch;
        stPDAlarm[chn].PushSwitch = pstPDAlarmParam->PushSwitch;
        stPDAlarm[chn].RuleSwitch = pstPDAlarmParam->RuleSwitch;
        stPDAlarm[chn].RuleType = pstPDAlarmParam->RuleType;
        stPDAlarm[chn].Scene = pstPDAlarmParam->Scene;
        stPDAlarm[chn].Sensitive = pstPDAlarmParam->Sensitive;
        stPDAlarm[chn].IVALines = pstPDAlarmParam->IVALines;
        stPDAlarm[chn].RuleTypeAdd = pstPDAlarmParam->RuleTypeAdd;
        stPDAlarm[chn].DrawLineEnable = pstPDAlarmParam->DrawLineEnable;
        stPDAlarm[chn].FtpVdUploadSwitch = pstPDAlarmParam->FtpVdUploadSwitch;
        stPDAlarm[chn].SnapInterval = pstPDAlarmParam->SnapInterval;
        stPDAlarm[chn].FaceEnhance = pstPDAlarmParam->FaceEnhance;
        stPDAlarm[chn].CloudVdSwitch = pstPDAlarmParam->CloudVdSwitch;
        rs_memcpy_s(stPDAlarm[chn].RuleLine, sizeof(stPDAlarm[chn].RuleLine), pstPDAlarmParam->RuleLine, sizeof(pstPDAlarmParam->RuleLine));
        for (int i = 2; i <= 3; i++)
        {
            stPDAlarm[chn].RuleLine[0 * HD_RULE_POINTS + i].StartX = pstPDAlarmParam->RuleLine[0 * HD_RULE_POINTS + 1].EndX;
            stPDAlarm[chn].RuleLine[0 * HD_RULE_POINTS + i].StartY = pstPDAlarmParam->RuleLine[0 * HD_RULE_POINTS + 1].EndY;
            stPDAlarm[chn].RuleLine[0 * HD_RULE_POINTS + i].EndX = pstPDAlarmParam->RuleLine[0 * HD_RULE_POINTS + 1].EndX;
            stPDAlarm[chn].RuleLine[0 * HD_RULE_POINTS + i].EndY = pstPDAlarmParam->RuleLine[0 * HD_RULE_POINTS + 1].EndY;
        }

        stPDAlarm[chn].pdfd.SnapModel = pstPDAlarmParam->pdfd.SnapModel;
        stPDAlarm[chn].pdfd.SnapFrameNum = pstPDAlarmParam->pdfd.SnapFrameNum;
        stPDAlarm[chn].pdfd.RollRange = pstPDAlarmParam->pdfd.RollRange;
        stPDAlarm[chn].pdfd.PitchRange = pstPDAlarmParam->pdfd.PitchRange;
        stPDAlarm[chn].pdfd.YawRange = pstPDAlarmParam->pdfd.YawRange;
        stPDAlarm[chn].pdfd.BlurStage = pstPDAlarmParam->pdfd.BlurStage;
        stPDAlarm[chn].pdfd.MinPixel = pstPDAlarmParam->pdfd.MinPixel;
        stPDAlarm[chn].pdfd.RuleKind = pstPDAlarmParam->pdfd.RuleKind;
        stPDAlarm[chn].pdfd.FaceType = pstPDAlarmParam->pdfd.FaceType;
        stPDAlarm[chn].pdfd.DetectType = pstPDAlarmParam->pdfd.DetectType;
        stPDAlarm[chn].pdfd.MotionDet = pstPDAlarmParam->pdfd.MotionDet;
        stPDAlarm[chn].pdfd.MaxPixel = pstPDAlarmParam->pdfd.MaxPixel;
        stPDAlarm[chn].pdfd.isEnableAttribute = pstPDAlarmParam->pdfd.isEnableAttribute;
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_PD, stPDAlarm, false);
}

void FDParamConvert()
{
    const PDFDCCParamOld_t *pstFDAlarmParam = IpcParameter::Instance()->GetStructPtr<PDFDCCParamOld_t>(TYPE_ALARM_FD_OLD);
    IpcSysJsonPara::PDFDCCParam_t stFDAlarm[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFDAlarm);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stFDAlarm[chn].ChnSwitch = pstFDAlarmParam->ChnSwitch;
        stFDAlarm[chn].AlarmOutTime = pstFDAlarmParam->AlarmOutTime;
        stFDAlarm[chn].RecordDelayTime = pstFDAlarmParam->RecordDelayTime;
        stFDAlarm[chn].AlarmOutManager = pstFDAlarmParam->AlarmOutManager[0];
        stFDAlarm[chn].RecordSwitch = pstFDAlarmParam->RecordSwitch;
        stFDAlarm[chn].EmailLink = pstFDAlarmParam->EmailLink;
        stFDAlarm[chn].FtpUploadSwitch = pstFDAlarmParam->FtpUploadSwitch;
        stFDAlarm[chn].CloudSwitch = pstFDAlarmParam->CloudSwitch;
        stFDAlarm[chn].PushSwitch = pstFDAlarmParam->PushSwitch;
        stFDAlarm[chn].RuleSwitch = pstFDAlarmParam->RuleSwitch;
        stFDAlarm[chn].RuleType = pstFDAlarmParam->RuleType;
        stFDAlarm[chn].Scene = pstFDAlarmParam->Scene;
        stFDAlarm[chn].Sensitive = pstFDAlarmParam->Sensitive;
        stFDAlarm[chn].IVALines = pstFDAlarmParam->IVALines;
        stFDAlarm[chn].RuleTypeAdd = pstFDAlarmParam->RuleTypeAdd;
        stFDAlarm[chn].DrawLineEnable = pstFDAlarmParam->DrawLineEnable;
        stFDAlarm[chn].FtpVdUploadSwitch = pstFDAlarmParam->FtpVdUploadSwitch;
        stFDAlarm[chn].SnapInterval = pstFDAlarmParam->SnapInterval;
        stFDAlarm[chn].FaceEnhance = pstFDAlarmParam->FaceEnhance;
        stFDAlarm[chn].CloudVdSwitch = pstFDAlarmParam->CloudVdSwitch;
        rs_memcpy_s(stFDAlarm[chn].RuleLine, sizeof(stFDAlarm[chn].RuleLine), pstFDAlarmParam->RuleLine, sizeof(pstFDAlarmParam->RuleLine));
        for (int i = 2; i <= 3; i++)
        {
            stFDAlarm[chn].RuleLine[0 * FD_RULE_POINTS + i].StartX = pstFDAlarmParam->RuleLine[0 * FD_RULE_POINTS + 1].EndX;
            stFDAlarm[chn].RuleLine[0 * FD_RULE_POINTS + i].StartY = pstFDAlarmParam->RuleLine[0 * FD_RULE_POINTS + 1].EndY;
            stFDAlarm[chn].RuleLine[0 * FD_RULE_POINTS + i].EndX = pstFDAlarmParam->RuleLine[0 * FD_RULE_POINTS + 1].EndX;
            stFDAlarm[chn].RuleLine[0 * FD_RULE_POINTS + i].EndY = pstFDAlarmParam->RuleLine[0 * FD_RULE_POINTS + 1].EndY;
        }

        stFDAlarm[chn].RuleLine[0 * FD_RULE_POINTS + 16].StartX = 0;
        stFDAlarm[chn].RuleLine[0 * FD_RULE_POINTS + 16].StartY = 0;
        stFDAlarm[chn].RuleLine[0 * FD_RULE_POINTS + 16].EndX = 0;
        stFDAlarm[chn].RuleLine[0 * FD_RULE_POINTS + 16].EndY = 0;

        stFDAlarm[chn].pdfd.SnapModel = pstFDAlarmParam->pdfd.SnapModel;
        stFDAlarm[chn].pdfd.SnapFrameNum = pstFDAlarmParam->pdfd.SnapFrameNum;
        stFDAlarm[chn].pdfd.RollRange = pstFDAlarmParam->pdfd.RollRange;
        stFDAlarm[chn].pdfd.PitchRange = pstFDAlarmParam->pdfd.PitchRange;
        stFDAlarm[chn].pdfd.YawRange = pstFDAlarmParam->pdfd.YawRange;
        stFDAlarm[chn].pdfd.BlurStage = pstFDAlarmParam->pdfd.BlurStage;
        stFDAlarm[chn].pdfd.MinPixel = pstFDAlarmParam->pdfd.MinPixel;
        stFDAlarm[chn].pdfd.RuleKind = pstFDAlarmParam->pdfd.RuleKind;
        stFDAlarm[chn].pdfd.FaceType = pstFDAlarmParam->pdfd.FaceType;
        stFDAlarm[chn].pdfd.DetectType = pstFDAlarmParam->pdfd.DetectType;
        stFDAlarm[chn].pdfd.MotionDet = pstFDAlarmParam->pdfd.MotionDet;
        stFDAlarm[chn].pdfd.MaxPixel = pstFDAlarmParam->pdfd.MaxPixel;
        stFDAlarm[chn].pdfd.isEnableAttribute = pstFDAlarmParam->pdfd.isEnableAttribute;
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFDAlarm, false);
}

void CCParamConvert()
{
    const PDFDCCParamOld_t *pstCCAlarmParam = IpcParameter::Instance()->GetStructPtr<PDFDCCParamOld_t>(TYPE_ALARM_CC_OLD);
    IpcSysJsonPara::PDFDCCParam_t stCCAlarm[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, stCCAlarm);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stCCAlarm[chn].ChnSwitch = pstCCAlarmParam->ChnSwitch;
        stCCAlarm[chn].AlarmOutTime = pstCCAlarmParam->AlarmOutTime;
        stCCAlarm[chn].RecordDelayTime = pstCCAlarmParam->RecordDelayTime;
        stCCAlarm[chn].AlarmOutManager = pstCCAlarmParam->AlarmOutManager[0];
        stCCAlarm[chn].RecordSwitch = pstCCAlarmParam->RecordSwitch;
        stCCAlarm[chn].EmailLink = pstCCAlarmParam->EmailLink;
        stCCAlarm[chn].FtpUploadSwitch = pstCCAlarmParam->FtpUploadSwitch;
        stCCAlarm[chn].CloudSwitch = pstCCAlarmParam->CloudSwitch;
        stCCAlarm[chn].PushSwitch = pstCCAlarmParam->PushSwitch;
        stCCAlarm[chn].RuleSwitch = 0;
        stCCAlarm[chn].RuleType = pstCCAlarmParam->RuleType;
        stCCAlarm[chn].Scene = pstCCAlarmParam->Scene;
        stCCAlarm[chn].Sensitive = pstCCAlarmParam->Sensitive;
        stCCAlarm[chn].IVALines = pstCCAlarmParam->IVALines;
        stCCAlarm[chn].DrawLineEnable = pstCCAlarmParam->DrawLineEnable;
        stCCAlarm[chn].FtpVdUploadSwitch = pstCCAlarmParam->FtpVdUploadSwitch;
        stCCAlarm[chn].SnapInterval = pstCCAlarmParam->SnapInterval;
        stCCAlarm[chn].FaceEnhance = pstCCAlarmParam->FaceEnhance;
        stCCAlarm[chn].CloudVdSwitch = pstCCAlarmParam->CloudVdSwitch;

        rs_memcpy_s(&stCCAlarm[chn].cc.stStart, sizeof(stCCAlarm[chn].cc.stStart), &pstCCAlarmParam->cc.stStart, sizeof(pstCCAlarmParam->cc.stStart));
        rs_memcpy_s(&stCCAlarm[chn].cc.stEnd, sizeof(stCCAlarm[chn].cc.stEnd), &pstCCAlarmParam->cc.stEnd, sizeof(pstCCAlarmParam->cc.stEnd));
        stCCAlarm[chn].cc.AlarmNum = pstCCAlarmParam->cc.AlarmNum;
        stCCAlarm[chn].cc.CCRuleType = pstCCAlarmParam->cc.CCRuleType;
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CC, stCCAlarm, false);
}

void HeatMapParamConvert()
{
    const HeatMapParamOld_t *pstHeatMapParam = IpcParameter::Instance()->GetStructPtr<HeatMapParamOld_t>(TYPE_ALARM_HEATMAP_OLD);
    IpcSysJsonPara::HeatMapParam_t stHeatMapParam[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_HEATMAP, stHeatMapParam);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stHeatMapParam[chn].ChnSwitch = pstHeatMapParam->ChnSwitch;
        stHeatMapParam[chn].RuleSwitch = pstHeatMapParam->RuleSwitch;
        stHeatMapParam[chn].RuleType = pstHeatMapParam->RuleType;
        rs_memcpy_s(stHeatMapParam[chn].RuleLine, sizeof(stHeatMapParam[chn].RuleLine), pstHeatMapParam->RuleLine, sizeof(pstHeatMapParam->RuleLine));
        for (int i = 2; i <= 3; i++)
        {
            stHeatMapParam[chn].RuleLine[(0 * HM_RULE_POINTS + (i * 2)) / 2].StartX = pstHeatMapParam->RuleLine[(0 * HM_RULE_POINTS + 2) / 2].EndX;
            stHeatMapParam[chn].RuleLine[(0 * HM_RULE_POINTS + (i * 2)) / 2].StartY = pstHeatMapParam->RuleLine[(0 * HM_RULE_POINTS + 2) / 2].EndY;
            stHeatMapParam[chn].RuleLine[(0 * HM_RULE_POINTS + (i * 2)) / 2].EndX = pstHeatMapParam->RuleLine[(0 * HM_RULE_POINTS + 2) / 2].EndX;
            stHeatMapParam[chn].RuleLine[(0 * HM_RULE_POINTS + (i * 2)) / 2].EndY = pstHeatMapParam->RuleLine[(0 * HM_RULE_POINTS + 2) / 2].EndY;
        }
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_HEATMAP, stHeatMapParam, false);
}

void CDParamConvert()
{
    if (!IpcParameter::Instance()->GetSupportJsonParamType().contains(JPT_CROWDAREA_OLD))
    {
        return;
    }

    const CDQDParamOld_t *pstCDAlarmParam = IpcParameter::Instance()->GetJsonParamrToStructParam<CDQDParamOld_t>(JPT_CROWDAREA_OLD);
    IpcSysJsonPara::CDQDParam_t stCDAlarm[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDAREA, stCDAlarm);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stCDAlarm[chn].ChnSwitch = pstCDAlarmParam->ChnSwitch;
        stCDAlarm[chn].AlarmOutTime = pstCDAlarmParam->AlarmOutTime;
        stCDAlarm[chn].RecordDelayTime = pstCDAlarmParam->RecordDelayTime;
        stCDAlarm[chn].AlarmOutManager = pstCDAlarmParam->AlarmOutManager[0];
        stCDAlarm[chn].EmailLink = pstCDAlarmParam->EmailLink;
        stCDAlarm[chn].RecordSwitch = pstCDAlarmParam->RecordSwitch;
        stCDAlarm[chn].FtpUploadSwitch = pstCDAlarmParam->FtpUploadSwitch;
        stCDAlarm[chn].CloudSwitch = pstCDAlarmParam->CloudSwitch;
        stCDAlarm[chn].PushSwitch = pstCDAlarmParam->PushSwitch;
        stCDAlarm[chn].RuleSwitch = pstCDAlarmParam->RuleSwitch;
        stCDAlarm[chn].Sensitive = pstCDAlarmParam->Sensitive;
        stCDAlarm[chn].MaxDetNum = pstCDAlarmParam->MaxDetNum;
        stCDAlarm[chn].MaxProTime = pstCDAlarmParam->MaxProTime;
        stCDAlarm[chn].MaxPixel = pstCDAlarmParam->MaxPixel;
        stCDAlarm[chn].MinPixel = pstCDAlarmParam->MinPixel;
        stCDAlarm[chn].IVALines = pstCDAlarmParam->IVALines;
        stCDAlarm[chn].DeterrenceLinkSwitch = pstCDAlarmParam->DeterrenceLinkSwitch;
        for (int i = 0; i < 32; i++)
        {
            stCDAlarm[chn].RuleLine[i].x = pstCDAlarmParam->RuleLine[i].x;
            stCDAlarm[chn].RuleLine[i].y = pstCDAlarmParam->RuleLine[i].y;
        }

        stCDAlarm[chn].Scene = pstCDAlarmParam->Scene;
        stCDAlarm[chn].FtpVdUploadSwitch = pstCDAlarmParam->FtpVdUploadSwitch;
        stCDAlarm[chn].CloudVdSwitch = pstCDAlarmParam->CloudVdSwitch;
        stCDAlarm[chn].DrawLineEnable = pstCDAlarmParam->DrawLineEnable;
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDAREA, stCDAlarm, false);
}

void QDParamConvert()
{
    if (!IpcParameter::Instance()->GetSupportJsonParamType().contains(JPT_CROWDQUE_OLD))
    {
        return;
    }

    const CDQDParamOld_t *pstQDAlarmParam = IpcParameter::Instance()->GetJsonParamrToStructParam<CDQDParamOld_t>(JPT_CROWDQUE_OLD);
    IpcSysJsonPara::CDQDParam_t stQDAlarm[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDQUE, stQDAlarm);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stQDAlarm[chn].ChnSwitch = pstQDAlarmParam->ChnSwitch;
        stQDAlarm[chn].AlarmOutTime = pstQDAlarmParam->AlarmOutTime;
        stQDAlarm[chn].RecordDelayTime = pstQDAlarmParam->RecordDelayTime;
        stQDAlarm[chn].AlarmOutManager = pstQDAlarmParam->AlarmOutManager[0];
        stQDAlarm[chn].EmailLink = pstQDAlarmParam->EmailLink;
        stQDAlarm[chn].RecordSwitch = pstQDAlarmParam->RecordSwitch;
        stQDAlarm[chn].FtpUploadSwitch = pstQDAlarmParam->FtpUploadSwitch;
        stQDAlarm[chn].CloudSwitch = pstQDAlarmParam->CloudSwitch;
        stQDAlarm[chn].PushSwitch = pstQDAlarmParam->PushSwitch;
        stQDAlarm[chn].RuleSwitch = pstQDAlarmParam->RuleSwitch;
        stQDAlarm[chn].Sensitive = pstQDAlarmParam->Sensitive;
        stQDAlarm[chn].MaxDetNum = pstQDAlarmParam->MaxDetNum;
        stQDAlarm[chn].MaxProTime = pstQDAlarmParam->MaxProTime;
        stQDAlarm[chn].MaxPixel = pstQDAlarmParam->MaxPixel;
        stQDAlarm[chn].MinPixel = pstQDAlarmParam->MinPixel;
        stQDAlarm[chn].IVALines = pstQDAlarmParam->IVALines;
        stQDAlarm[chn].DeterrenceLinkSwitch = pstQDAlarmParam->DeterrenceLinkSwitch;
        for (int i = 0; i < 32; i++)
        {
            stQDAlarm[chn].RuleLine[i].x = pstQDAlarmParam->RuleLine[i].x;
            stQDAlarm[chn].RuleLine[i].y = pstQDAlarmParam->RuleLine[i].y;
        }

        stQDAlarm[chn].Scene = pstQDAlarmParam->Scene;
        stQDAlarm[chn].FtpVdUploadSwitch = pstQDAlarmParam->FtpVdUploadSwitch;
        stQDAlarm[chn].CloudVdSwitch = pstQDAlarmParam->CloudVdSwitch;
        stQDAlarm[chn].DrawLineEnable = pstQDAlarmParam->DrawLineEnable;
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_CROWDQUE, stQDAlarm, false);
}

void LPDParamConvert()
{
    if (!IpcParameter::Instance()->GetSupportJsonParamType().contains(JPT_LPD_OLD))
    {
        return;
    }

    const LPDParamOld_t *pstLPDParam = IpcParameter::Instance()->GetJsonParamrToStructParam<LPDParamOld_t>(JPT_LPD_OLD);
    IpcSysJsonPara::LPDParam_t stLPDParam[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParam);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stLPDParam[chn].ChnSwitch = pstLPDParam->ChnSwitch;
        stLPDParam[chn].AlarmOutManager = pstLPDParam->AlarmOutManager[0];
        stLPDParam[chn].AlarmOutTime = pstLPDParam->AlarmOutTime;
        stLPDParam[chn].RecordSwitch = pstLPDParam->RecordSwitch;
        stLPDParam[chn].RecordDelayTime = pstLPDParam->RecordDelayTime;
        stLPDParam[chn].EmailSwitch = pstLPDParam->EmailSwitch;
        stLPDParam[chn].FtpPicSwitch = pstLPDParam->FtpPicSwitch;
        stLPDParam[chn].FtpVdSwitch = pstLPDParam->FtpVdSwitch;
        stLPDParam[chn].CloudPicSwitch = pstLPDParam->CloudPicSwitch;
        stLPDParam[chn].CloudVdSwitch = pstLPDParam->CloudVdSwitch;
        stLPDParam[chn].DeterrenceLinkSwitch = pstLPDParam->DeterrenceLinkSwitch;

        stLPDParam[chn].RuleSwitch = pstLPDParam->RuleSwitch;
        stLPDParam[chn].DrawLineSwitch = pstLPDParam->DrawLineSwitch;
        stLPDParam[chn].LPDEnhance = pstLPDParam->LPDEnhance;
        stLPDParam[chn].DayEnhanceLevel = pstLPDParam->DayEnhanceLevel;
        stLPDParam[chn].NightEnhanceLevel = pstLPDParam->NightEnhanceLevel;
        for (int i = 0; i < 16; i++)
        {
            stLPDParam[chn].RuleLine[i].x = pstLPDParam->RuleLine[i].x;
            stLPDParam[chn].RuleLine[i].y = pstLPDParam->RuleLine[i].y;
        }
        for (int i = 5; i <= 8; i++)
        {
            stLPDParam[chn].RuleLine[0 * LPD_RULE_POINTS + (i - 1)].x = pstLPDParam->RuleLine[0 * LPD_RULE_POINTS + 3].x;
            stLPDParam[chn].RuleLine[0 * LPD_RULE_POINTS + (i - 1)].y = pstLPDParam->RuleLine[0 * LPD_RULE_POINTS + 3].y;
        }
        stLPDParam[chn].MinPixel = pstLPDParam->MinPixel;
        stLPDParam[chn].DetectRange = pstLPDParam->DetectRange;
        stLPDParam[chn].DetectType = pstLPDParam->DetectType;
        stLPDParam[chn].MaxPixel = pstLPDParam->MaxPixel;
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_LPD, stLPDParam, false);
}

void RSDParamConvert()
{
    if (!IpcParameter::Instance()->GetSupportJsonParamType().contains(JPT_RSD_OLD))
    {
        return;
    }

    const RSDParamOld_t *pstRSDParam = IpcParameter::Instance()->GetJsonParamrToStructParam<RSDParamOld_t>(JPT_RSD_OLD);
    IpcSysJsonPara::RSDParam_t stRSDParam[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_RSD, stRSDParam);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stRSDParam[chn].ChnSwitch = pstRSDParam->ChnSwitch;
        stRSDParam[chn].AlarmOutManager = pstRSDParam->AlarmOutManager[0];
        stRSDParam[chn].AlarmOutTime = pstRSDParam->AlarmOutTime;
        stRSDParam[chn].RecordSwitch = pstRSDParam->RecordSwitch;
        stRSDParam[chn].RecordDelayTime = pstRSDParam->RecordDelayTime;
        stRSDParam[chn].EmailSwitch = pstRSDParam->EmailSwitch;
        stRSDParam[chn].FtpPicSwitch = pstRSDParam->FtpPicSwitch;
        stRSDParam[chn].FtpVdSwitch = pstRSDParam->FtpVdSwitch;
        stRSDParam[chn].CloudPicSwitch = pstRSDParam->CloudPicSwitch;
        stRSDParam[chn].CloudVdSwitch = pstRSDParam->CloudVdSwitch;
        stRSDParam[chn].DeterrenceLinkSwitch = pstRSDParam->DeterrenceLinkSwitch;
        stRSDParam[chn].Sensitive = pstRSDParam->Sensitive;
        stRSDParam[chn].DetectType = pstRSDParam->DetectType;
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_RSD, stRSDParam, false);
}

void AIFuncSchedParamConvert()
{
    if (!IpcParameter::Instance()->GetSupportJsonParamType().contains(JPT_AIFUNC_SCHEDULE_OLD))
    {
        return;
    }

    const AIFuncSchedParamOld_t *pstAIFuncSchedParam = IpcParameter::Instance()->GetJsonParamrToStructParam<AIFuncSchedParamOld_t>(JPT_AIFUNC_SCHEDULE_OLD);
    IpcSysJsonPara::AIFuncSchedParam_t stAIFuncSchedParam[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_AIFUNC_SCHEDULE, stAIFuncSchedParam);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stAIFuncSchedParam[chn].Switch = pstAIFuncSchedParam[chn].Switch;
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_AIFUNC_SCHEDULE, stAIFuncSchedParam, false);
}

void AifaceatdParamConvert()
{
    if (!IpcParameter::Instance()->GetSupportJsonParamType().contains(JPT_AIFACEATD_OLD))
    {
        return;
    }

    hl::json::document objAiAtndnSndEmParam;
    IpcParameter::Instance()->GetParameter(JPT_AIFACEATD_OLD, objAiAtndnSndEmParam);
    IpcSysJsonPara::Aifaceatd_Param_t stAifaceatdParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_AIFACEATD, stAifaceatdParam);

    if (objAiAtndnSndEmParam.HasMember("SndEab") && objAiAtndnSndEmParam["SndEab"].IsInt())
    {
        stAifaceatdParam.Enable = objAiAtndnSndEmParam["SndEab"].GetInt();
    }

    if (objAiAtndnSndEmParam.HasMember("SndMode") && objAiAtndnSndEmParam["SndMode"].IsInt())
    {
        stAifaceatdParam.SendMode = objAiAtndnSndEmParam["SndMode"].GetInt();
    }

    if (objAiAtndnSndEmParam.HasMember("SndWkOrDay") && objAiAtndnSndEmParam["SndWkOrDay"].IsInt())
    {
        stAifaceatdParam.SendWkOrDay = objAiAtndnSndEmParam["SndWkOrDay"].GetInt();
    }

    if (objAiAtndnSndEmParam.HasMember("WkDays") && objAiAtndnSndEmParam["WkDays"].IsInt())
    {
        stAifaceatdParam.WorkDay = objAiAtndnSndEmParam["WkDays"].GetInt();
    }

    if (objAiAtndnSndEmParam.HasMember("GrpsId") && objAiAtndnSndEmParam["GrpsId"].IsInt())
    {
        stAifaceatdParam.GroupId = objAiAtndnSndEmParam["GrpsId"].GetInt();
    }

    if (objAiAtndnSndEmParam.HasMember("SndTm") && objAiAtndnSndEmParam["SndTm"].IsString())
    {
        std::string SndTm = objAiAtndnSndEmParam["SndTm"].GetString();
        rs_memcpy_s(stAifaceatdParam.SendTime, sizeof(stAifaceatdParam.SendTime), SndTm.c_str(), SndTm.length());
    }

    if (objAiAtndnSndEmParam.HasMember("OnDtTm") && objAiAtndnSndEmParam["OnDtTm"].IsString())
    {
        std::string OnDtTm = objAiAtndnSndEmParam["OnDtTm"].GetString();
        rs_memcpy_s(stAifaceatdParam.OnDutyTime, sizeof(stAifaceatdParam.OnDutyTime), OnDtTm.c_str(), OnDtTm.length());
    }

    if (objAiAtndnSndEmParam.HasMember("OffDtTm") && objAiAtndnSndEmParam["OffDtTm"].IsString())
    {
        std::string OffDtTm = objAiAtndnSndEmParam["OffDtTm"].GetString();
        rs_memcpy_s(stAifaceatdParam.OffDutyTime, sizeof(stAifaceatdParam.OffDutyTime), OffDtTm.c_str(), OffDtTm.length());
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_AIFACEATD, stAifaceatdParam, false);
}

void FaceAttributeConvert()
{
    if (!IpcParameter::Instance()->GetSupportJsonParamType().contains(JPT_AIFACEATT_OLD))
    {
        return;
    }

    hl::json::document objAiAttributeParam;
    IpcParameter::Instance()->GetParameter(JPT_AIFACEATT_OLD, objAiAttributeParam);
    IpcSysJsonPara::FaceAttribute_Param_t stFaceAttribute;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_AIFACEATT, stFaceAttribute);

    if (objAiAttributeParam.HasMember("alarm_type") && objAiAttributeParam["alarm_type"].IsInt())
    {
        stFaceAttribute.AlarmType = objAiAttributeParam["alarm_type"].GetInt();
    }

    if (objAiAttributeParam.HasMember("latch_time") && objAiAttributeParam["latch_time"].IsInt())
    {
        stFaceAttribute.AlarmOutTime = objAiAttributeParam["latch_time"].GetInt();
    }

    if (objAiAttributeParam.HasMember("record_enable") && objAiAttributeParam["record_enable"].IsInt())
    {
        stFaceAttribute.RecordSwitch = objAiAttributeParam["record_enable"].GetInt();
    }

    if (objAiAttributeParam.HasMember("post_recording") && objAiAttributeParam["post_recording"].IsInt())
    {
        stFaceAttribute.RecordDelayTime = objAiAttributeParam["post_recording"].GetInt();
    }

    if (objAiAttributeParam.HasMember("send_email") && objAiAttributeParam["send_email"].IsInt())
    {
        stFaceAttribute.EmailSwitch = objAiAttributeParam["send_email"].GetInt();
    }

    if (objAiAttributeParam.HasMember("alarm_out") && objAiAttributeParam["alarm_out"].IsArray())
    {
        hl::json::document AlarmOutSwitch;
        AlarmOutSwitch.SetArray();
        AlarmOutSwitch.CopyFrom(objAiAttributeParam["alarm_out"], objAiAttributeParam.GetAllocator());

        for (RS_U32 j = 0; j < AlarmOutSwitch.Size(); ++j)
        {
            const hl::json::Value &cltmpVal1 = AlarmOutSwitch[j];
            if (cltmpVal1.IsInt())
            {
                stFaceAttribute.AlarmOutManager = cltmpVal1.GetInt();
            }
        }
    }

    if (objAiAttributeParam.HasMember("ftp_picture_upload") && objAiAttributeParam["ftp_picture_upload"].IsInt())
    {
        stFaceAttribute.FtpPicSwitch = objAiAttributeParam["ftp_picture_upload"].GetInt();
    }

    if (objAiAttributeParam.HasMember("ftp_video_upload") && objAiAttributeParam["ftp_video_upload"].IsInt())
    {
        stFaceAttribute.FtpVdSwitch = objAiAttributeParam["ftp_video_upload"].GetInt();
    }

    if (objAiAttributeParam.HasMember("picture_to_cloud") && objAiAttributeParam["picture_to_cloud"].IsInt())
    {
        stFaceAttribute.CloudPicSwitch = objAiAttributeParam["picture_to_cloud"].GetInt();
    }

    if (objAiAttributeParam.HasMember("video_to_cloud") && objAiAttributeParam["video_to_cloud"].IsInt())
    {
        stFaceAttribute.CloudVdSwitch = objAiAttributeParam["video_to_cloud"].GetInt();
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_AIFACEATT, stFaceAttribute, false);
}

void AIAreaParamConvert()
{
    if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
    {
        PerimeterLineParamConvert();
    }
    if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
    {
        PerimeterParamConvert();
    }
    if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
    {
        OscParamConvert();
    }
    if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
    {
        PDParamConvert();
    }
    if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
    {
        FDParamConvert();
        if (pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
        {
            AifaceatdParamConvert();
            FaceAttributeConvert();
        }
    }
    if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
    {
        CCParamConvert();
    }
    if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_HEATMAP))
    {
        HeatMapParamConvert();
    }
    if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
    {
        CDParamConvert();
    }
    if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
    {
        QDParamConvert();
    }
    if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
    {
        LPDParamConvert();
    }
    if (pIpcJParmManage().getFuncSwitch()->SupportRSD)
    {
        RSDParamConvert();
    }
    if (pIpcJParmManage().getFuncSwitch()->SupportAIFuncSchedule)
    {
        AIFuncSchedParamConvert();
    }
}
#endif
/*********************************** device *************************************/
void StorageDevParamConvert()
{
    const StorageDevParamOld_t *psStorageDevParam = IpcParameter::Instance()->GetStructPtr<StorageDevParamOld_t>(TYPE_STORAGE_DEVICE_OLD);
    IpcSysJsonPara::StorageDevParam_t stStorageDevParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STORAGE_DEVICE, stStorageDevParam);

    stStorageDevParam.Redundancy = psStorageDevParam->Redundancy;
    stStorageDevParam.OverWritePeriod = psStorageDevParam->OverWritePeriod;
    stStorageDevParam.OverWriteSwitch = psStorageDevParam->OverWriteSwitch;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STORAGE_DEVICE, stStorageDevParam, false);
}

void PtzSetParamConvert()
{
    const Ptz_Set_Old_t *pstPtzSetParam = IpcParameter::Instance()->GetStructPtr<Ptz_Set_Old_t>(TYPE_PTZ_SETING_OLD);
    IpcSysJsonPara::Ptz_Set_t stPtzSet;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SETING, stPtzSet);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stPtzSet.UnitPtz[chn].Protocol = pstPtzSetParam->UnitPtz[chn].Protocol;
        stPtzSet.UnitPtz[chn].Baudrate = pstPtzSetParam->UnitPtz[chn].Baudrate;
        stPtzSet.UnitPtz[chn].DataBit = pstPtzSetParam->UnitPtz[chn].DataBit;
        stPtzSet.UnitPtz[chn].StopBit = pstPtzSetParam->UnitPtz[chn].StopBit;
        stPtzSet.UnitPtz[chn].Check = pstPtzSetParam->UnitPtz[chn].Check;
        stPtzSet.UnitPtz[chn].Number = pstPtzSetParam->UnitPtz[chn].Number;
        stPtzSet.UnitPtz[chn].EnablePtzCruise = pstPtzSetParam->UnitPtz[chn].EnablePtzCruise;
        stPtzSet.UnitPtz[chn].reserve = pstPtzSetParam->UnitPtz[chn].reserve;
#ifdef __RS_DOME__
        stPtzSet.UnitPtzFocus[chn].FocusMode = pstPtzSetParam->UnitPtzFocus[chn].FocusMode;
        rs_memcpy_s(stPtzSet.UnitPtzFocus[chn].reserve, sizeof(stPtzSet.UnitPtzFocus[chn].reserve), pstPtzSetParam->UnitPtzFocus[chn].reserve, sizeof(pstPtzSetParam->UnitPtzFocus[chn].reserve));
#endif
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SETING, stPtzSet, false);
}

void PresetInfoParamConvert()
{
    const PresetInfoParamOld_t *pstPresetInfoParam = IpcParameter::Instance()->GetStructPtr<PresetInfoParamOld_t>(TYPE_PRESET_INFO_PARAM_OLD);
    IpcSysJsonPara::PresetInfoParam_t stPresetInfoParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PRESET_INFO_PARAM, stPresetInfoParam);

    rs_memcpy_s(stPresetInfoParam.m_isSetpre, sizeof(stPresetInfoParam.m_isSetpre), pstPresetInfoParam->m_isSetpre, sizeof(pstPresetInfoParam->m_isSetpre));
    rs_memcpy_s(stPresetInfoParam.m_SetpreName, sizeof(stPresetInfoParam.m_SetpreName), pstPresetInfoParam->m_SetpreName, sizeof(pstPresetInfoParam->m_SetpreName));
    rs_memcpy_s(stPresetInfoParam.m_VerticalSetprePostion, sizeof(stPresetInfoParam.m_VerticalSetprePostion), pstPresetInfoParam->m_VerticalSetprePostion, sizeof(pstPresetInfoParam->m_VerticalSetprePostion));
    rs_memcpy_s(stPresetInfoParam.m_HorizonSetprePostion, sizeof(stPresetInfoParam.m_HorizonSetprePostion), pstPresetInfoParam->m_HorizonSetprePostion, sizeof(pstPresetInfoParam->m_HorizonSetprePostion));
    stPresetInfoParam.VerticalPos = pstPresetInfoParam->VerticalPos;
    stPresetInfoParam.HorizonPos = pstPresetInfoParam->HorizonPos;
    stPresetInfoParam.VerticalStagesCounter = pstPresetInfoParam->VerticalStagesCounter;
    stPresetInfoParam.HorizonStagesCounter = pstPresetInfoParam->HorizonStagesCounter;
    stPresetInfoParam.PrivacyModeSwitch = pstPresetInfoParam->PrivacyModeSwitch;
    stPresetInfoParam.TraceModeSwitch = pstPresetInfoParam->TraceModeSwitch;
    stPresetInfoParam.isSavePos = pstPresetInfoParam->isSavePos;
    stPresetInfoParam.s32MaxVerticalPos = pstPresetInfoParam->s32MaxVerticalPos;
    stPresetInfoParam.s32MaxHorizonPos = pstPresetInfoParam->s32MaxHorizonPos;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PRESET_INFO_PARAM, stPresetInfoParam, false);
}

void FloodLightParamConvert()
{
    const FloodLightParamOld_t *pstFloodLightParam = IpcParameter::Instance()->GetStructPtr<FloodLightParamOld_t>(TYPE_FLOODLIGHT_PARAM_OLD);
    IpcSysJsonPara::FloodLightParam_t stFloodLightParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam);

    stFloodLightParam.BrightTime = pstFloodLightParam->BrightTime;
    stFloodLightParam.FloodLightMode = pstFloodLightParam->FloodLightMode;
    stFloodLightParam.FloodLightSwitch = pstFloodLightParam->FloodLightSwitch;
    stFloodLightParam.StrobeFrequency = pstFloodLightParam->StrobeFrequency;
    rs_memcpy_s(stFloodLightParam.RegionSetting, sizeof(stFloodLightParam.RegionSetting), pstFloodLightParam->RegionSetting, sizeof(pstFloodLightParam->RegionSetting));
    stFloodLightParam.Sensitivity = pstFloodLightParam->Sensitivity;
    stFloodLightParam.AlarmOutTime = pstFloodLightParam->AlarmOutTime;
    stFloodLightParam.RecordDelayTime = pstFloodLightParam->RecordDelayTime;
    stFloodLightParam.EmailLink = pstFloodLightParam->EmailLink;
    stFloodLightParam.AlarmOutManager = pstFloodLightParam->AlarmOutManager[0];
    stFloodLightParam.RecordSwitch = pstFloodLightParam->RecordSwitch;
    stFloodLightParam.OnvifSensitivity = pstFloodLightParam->OnvifSensitivity;
    stFloodLightParam.SensitivityExNight = pstFloodLightParam->SensitivityExNight;
    stFloodLightParam.loudAlarmLink = pstFloodLightParam->loudAlarmLink;
    stFloodLightParam.SirenSwitch = pstFloodLightParam->SirenSwitch;
    stFloodLightParam.SirenTime = pstFloodLightParam->SirenTime;
    stFloodLightParam.ColorImageCtrl = pstFloodLightParam->ColorImageCtrl;
    stFloodLightParam.DeterrenceSwitch = pstFloodLightParam->DeterrenceSwitch;
    stFloodLightParam.DeterrenceZoneMode = pstFloodLightParam->DeterrenceZoneMode;
    stFloodLightParam.DeterrenceZoneMaxRegionNum = pstFloodLightParam->DeterrenceZoneMaxRegionNum;
    stFloodLightParam.EnforcerLightSwitch = pstFloodLightParam->EnforcerLightSwitch;
    stFloodLightParam.EnforcerBrightTime = pstFloodLightParam->EnforcerBrightTime;
    stFloodLightParam.SirenType = pstFloodLightParam->SirenType;
    rs_memcpy_s(stFloodLightParam.DeterrenceZoneCoordinates, sizeof(stFloodLightParam.DeterrenceZoneCoordinates), pstFloodLightParam->DeterrenceZoneCoordinates, sizeof(pstFloodLightParam->DeterrenceZoneCoordinates));

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_FLOODLIGHT_PARAM, stFloodLightParam, false);
}

void NewCloudStorageConvert()
{
    const NewCloudStorageOld_t *psNewCloudStorage = IpcParameter::Instance()->GetStructPtr<NewCloudStorageOld_t>(TYPE_NETWORK_CLOUD_NEW_OLD);
    IpcSysJsonPara::NewCloudStorage_t stNewCloudStorage;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW, stNewCloudStorage);

    rs_memcpy_s(stNewCloudStorage.Dropboxtoken, sizeof(stNewCloudStorage.Dropboxtoken), psNewCloudStorage->Dropboxtoken, sizeof(psNewCloudStorage->Dropboxtoken));
    rs_memcpy_s(stNewCloudStorage.DriveName, sizeof(stNewCloudStorage.DriveName), psNewCloudStorage->DriveName, sizeof(psNewCloudStorage->DriveName));
    stNewCloudStorage.AlarmEnable = psNewCloudStorage->AlarmEnable;
    stNewCloudStorage.CloudType = psNewCloudStorage->CloudType;
    stNewCloudStorage.CloudEnable = psNewCloudStorage->CloudEnable;
    stNewCloudStorage.CloudOverWrite = psNewCloudStorage->CloudOverWrite;
    stNewCloudStorage.IntervalTime = psNewCloudStorage->IntervalTime;
    stNewCloudStorage.VideoBKFormat = psNewCloudStorage->VideoBKFormat;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_CLOUD_NEW, stNewCloudStorage, false);
}

void UrmetHttpParamConvert()
{
#ifdef _SUPPORT_URMETHTTP_
    const UrmetHttpParamOld_t *pstUrmetHttpParam = IpcParameter::Instance()->GetStructPtr<UrmetHttpParamOld_t>(TYPE_NETWORK_URMETHTTP_OLD);
    IpcSysJsonPara::UrmetHttpParam_t stUrmetHttpParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_URMETHTTP, stUrmetHttpParam);

    stUrmetHttpParam.UrmetNotificationSwitch = pstUrmetHttpParam->UrmetNotificationSwitch;
    stUrmetHttpParam.CurAlarmType = pstUrmetHttpParam->CurAlarmType;
    stUrmetHttpParam.UrmetAlarmBitEnable = pstUrmetHttpParam->UrmetAlarmBitEnable;
    rs_memcpy_s(stUrmetHttpParam.UrmetName, sizeof(stUrmetHttpParam.UrmetName), pstUrmetHttpParam->UrmetName, sizeof(pstUrmetHttpParam->UrmetName));
    rs_memcpy_s(stUrmetHttpParam.UrmetURL, sizeof(stUrmetHttpParam.UrmetURL), pstUrmetHttpParam->UrmetURL, sizeof(pstUrmetHttpParam->UrmetURL));
    rs_memcpy_s(stUrmetHttpParam.UserName, sizeof(stUrmetHttpParam.UserName), pstUrmetHttpParam->UserName, sizeof(pstUrmetHttpParam->UserName));
    rs_memcpy_s(stUrmetHttpParam.Password, sizeof(stUrmetHttpParam.Password), pstUrmetHttpParam->Password, sizeof(pstUrmetHttpParam->Password));
    for (int i = 0; i < 9; i++)
    {
        stUrmetHttpParam.UrmetNotificationAlarmInfo[i].AlarmType = pstUrmetHttpParam->UrmetNotificationAlarmInfo[i].AlarmType;
        stUrmetHttpParam.UrmetNotificationAlarmInfo[i].PostAlarmTime = pstUrmetHttpParam->UrmetNotificationAlarmInfo[i].PostAlarmTime;
        stUrmetHttpParam.UrmetNotificationAlarmInfo[i].IntervalTime = pstUrmetHttpParam->UrmetNotificationAlarmInfo[i].IntervalTime;
        stUrmetHttpParam.UrmetNotificationAlarmInfo[i].AlarmEnable = pstUrmetHttpParam->UrmetNotificationAlarmInfo[i].AlarmEnable;
        rs_memcpy_s(stUrmetHttpParam.UrmetNotificationAlarmInfo[i].MessageInfo, sizeof(stUrmetHttpParam.UrmetNotificationAlarmInfo[i].MessageInfo),
                    pstUrmetHttpParam->UrmetNotificationAlarmInfo[i].MessageInfo, sizeof(pstUrmetHttpParam->UrmetNotificationAlarmInfo[i].MessageInfo));
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_URMETHTTP, stUrmetHttpParam, false);
#endif
}

void PtzScheduleSetConvert()
{
    const PtzScheduleSetOld_t *pstPtzSchedule = IpcParameter::Instance()->GetStructPtr<PtzScheduleSetOld_t>(TYPE_PTZ_SCHEDULE_SET_OLD);
    IpcSysJsonPara::PtzScheduleSet_t stPtzSchedule;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET, stPtzSchedule);

    stPtzSchedule.Recovertime = pstPtzSchedule->Recovertime;
    stPtzSchedule.CruiseSwhich = pstPtzSchedule->CruiseSwhich;
    stPtzSchedule.RecoverPtzFlag = pstPtzSchedule->RecoverPtzFlag;
    stPtzSchedule.TourRecoverflag = pstPtzSchedule->TourRecoverflag;
    stPtzSchedule.ScheduleTourWayFlag = pstPtzSchedule->ScheduleTourWayFlag;
    rs_memcpy_s(stPtzSchedule.Interval_time, sizeof(stPtzSchedule.Interval_time), pstPtzSchedule->Interval_time, sizeof(pstPtzSchedule->Interval_time));

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ_SCHEDULE_SET, stPtzSchedule, false);
}

void NASDeviceInfoConvert()
{
#ifdef _SUPPORT_NETHDD_
    const NASDeviceInfoOld_t *pstNASDeviceInfo = IpcParameter::Instance()->GetStructPtr<NASDeviceInfoOld_t>(TYPE_NAS_DEVICE_OLD);
    IpcSysJsonPara::NASDeviceInfo_t stNASDeviceInfo;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NAS_DEVICE, stNASDeviceInfo);
    for (int i = 0; i < 8; i++)
    {
        stNASDeviceInfo.NetHddInfo[i].Enable = pstNASDeviceInfo->NetHddInfo[i].Enable;
        stNASDeviceInfo.NetHddInfo[i].MountType = pstNASDeviceInfo->NetHddInfo[i].MountType;
        rs_memcpy_s(stNASDeviceInfo.NetHddInfo[i].UserName, sizeof(stNASDeviceInfo.NetHddInfo[i].UserName), pstNASDeviceInfo->NetHddInfo[i].UserName, sizeof(pstNASDeviceInfo->NetHddInfo[i].UserName));
        rs_memcpy_s(stNASDeviceInfo.NetHddInfo[i].Password, sizeof(stNASDeviceInfo.NetHddInfo[i].Password), pstNASDeviceInfo->NetHddInfo[i].Password, sizeof(pstNASDeviceInfo->NetHddInfo[i].Password));
        rs_memcpy_s(stNASDeviceInfo.NetHddInfo[i].MountIP, sizeof(stNASDeviceInfo.NetHddInfo[i].MountIP), pstNASDeviceInfo->NetHddInfo[i].MountIP, sizeof(pstNASDeviceInfo->NetHddInfo[i].MountIP));
        rs_memcpy_s(stNASDeviceInfo.NetHddInfo[i].MountDir, sizeof(stNASDeviceInfo.NetHddInfo[i].MountDir), pstNASDeviceInfo->NetHddInfo[i].MountDir, sizeof(pstNASDeviceInfo->NetHddInfo[i].MountDir));
        stNASDeviceInfo.NetHddInfo[i].MountSize = pstNASDeviceInfo->NetHddInfo[i].MountSize;
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NAS_DEVICE, stNASDeviceInfo, false);
#endif
}

void PTZINFOParamConvert()
{
    const PTZ_INFO_OLD_S *pstPTZINFO = IpcParameter::Instance()->GetStructPtr<PTZ_INFO_OLD_S>(TYPE_HK_PTZ_INFO_OLD);
    IpcSysJsonPara::PTZ_INFO_S stPTZINFO;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, stPTZINFO);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stPTZINFO.currentCruiseMode = pstPTZINFO->currentCruiseMode;
        stPTZINFO.panBeltTimes = pstPTZINFO->panBeltTimes;
        stPTZINFO.tiltBeltTimes = pstPTZINFO->tiltBeltTimes;
        stPTZINFO.flagWatchBreak = pstPTZINFO->flagWatchBreak;
        stPTZINFO.isUsed = pstPTZINFO->isUsed;
        for (int i = 0; i < 256; i++)
        {
            rs_memcpy_s(stPTZINFO.preset_point[i].name, sizeof(stPTZINFO.preset_point[i].name), pstPTZINFO->preset_point[i].name, sizeof(pstPTZINFO->preset_point[i].name));
            rs_memcpy_s(stPTZINFO.preset_point[i].token, sizeof(stPTZINFO.preset_point[i].token), pstPTZINFO->preset_point[i].token, sizeof(pstPTZINFO->preset_point[i].token));
            stPTZINFO.preset_point[i].panPos = pstPTZINFO->preset_point[i].panPos;
            stPTZINFO.preset_point[i].tiltPos = pstPTZINFO->preset_point[i].tiltPos;
            stPTZINFO.preset_point[i].PresetBusy = pstPTZINFO->preset_point[i].PresetBusy;
            stPTZINFO.preset_point[i].time_interval = pstPTZINFO->preset_point[i].time_interval;
            stPTZINFO.preset_point[i].zoomPos = pstPTZINFO->preset_point[i].zoomPos;
            stPTZINFO.preset_point[i].focusPos = pstPTZINFO->preset_point[i].focusPos;
        }
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_HK_PTZ_INFO, stPTZINFO, false);
}

void CustomRecordConvert()
{
    const CustomRecordParmOld_t *pstCustomRecordParm = IpcParameter::Instance()->GetStructPtr<CustomRecordParmOld_t>(TYPE_CUSTOM_RECORD_OLD);
    IpcSysJsonPara::CustomRecordParm_t stCustomRecordParm;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_CUSTOM_RECORD, stCustomRecordParm);

    stCustomRecordParm.LinkAlarmid = pstCustomRecordParm->LinkAlarmid;
    stCustomRecordParm.CurMaxConfigAudioid = pstCustomRecordParm->CurMaxConfigAudioid;
    stCustomRecordParm.MaxConfigAudioNum = pstCustomRecordParm->MaxConfigAudioNum;
    stCustomRecordParm.MaxSolidAudioNum = pstCustomRecordParm->MaxSolidAudioNum;
    rs_memcpy_s(stCustomRecordParm.AudioListIndex, sizeof(stCustomRecordParm.AudioListIndex), pstCustomRecordParm->AudioListIndex, sizeof(pstCustomRecordParm->AudioListIndex));
    rs_memcpy_s(stCustomRecordParm.AudioName, sizeof(stCustomRecordParm.AudioName), pstCustomRecordParm->AudioName, sizeof(pstCustomRecordParm->AudioName));
    rs_memcpy_s(stCustomRecordParm.Playlist, sizeof(stCustomRecordParm.Playlist), pstCustomRecordParm->Playlist, sizeof(pstCustomRecordParm->Playlist));

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_CUSTOM_RECORD, stCustomRecordParm, false);
}

void DeviceAreaParamConvert()
{
    StorageDevParamConvert();
    PtzSetParamConvert();
    PresetInfoParamConvert();
    FloodLightParamConvert();
    NewCloudStorageConvert();
    UrmetHttpParamConvert();
    NASDeviceInfoConvert();
    if (pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
    {
        PtzScheduleSetConvert();
        PTZINFOParamConvert();
    }
    CustomRecordConvert();
}
/******************************** expand ********************************************/

void MOBILEINFOConvert()
{
    if (!IpcParameter::Instance()->GetSupportJsonParamType().contains(JPT_MOBILEINFO_OLD))
    {
        return;
    }

    boost::shared_ptr<hl::json::document> spcltmpDom(boost::make_shared<hl::json::document>());
    IpcParameter::Instance()->GetParameter(JPT_MOBILEINFO_OLD, spcltmpDom);
    std::string mb_str;

    rapidjson::StringBuffer Mb_buffer;
    rapidjson::Writer<rapidjson::StringBuffer> Mb_writer(Mb_buffer);
    spcltmpDom->Accept(Mb_writer);
    mb_str = Mb_buffer.GetString();

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_MOBILEINFO, mb_str, false);
}

void UserInfoConvert()
{
    if (!IpcParameter::Instance()->GetSupportJsonParamType().contains(JPT_USERLOGININFO_OLD))
    {
        return;
    }

    const UserInfoOld_t *pstUserInfo = IpcParameter::Instance()->GetJsonParamrToStructParam<UserInfoOld_t>(JPT_USERLOGININFO_OLD);
    IpcSysJsonPara::UserInfo_t stUserInfo[MAX_USER_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_USERLOGININFO, stUserInfo);
    for (int chn = 0; chn < MAX_USER_NUM; chn++)
    {

        stUserInfo[chn].LoginNum = pstUserInfo[chn].LoginNum;
        for (int i = 0; i < 10; i++)
        {
            rs_memcpy_s(stUserInfo[chn].LoginInfo[i].LoginIPAddr, sizeof(stUserInfo[chn].LoginInfo[i].LoginIPAddr), pstUserInfo[chn].LoginInfo[i].LoginIPAddr, sizeof(pstUserInfo[chn].LoginInfo[i].LoginIPAddr));
            rs_memcpy_s(stUserInfo[chn].LoginInfo[i].Time, sizeof(stUserInfo[chn].LoginInfo[i].Time), pstUserInfo[chn].LoginInfo[i].Time, sizeof(pstUserInfo[chn].LoginInfo[i].Time));
        }
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_USERLOGININFO, stUserInfo, false);
}

void PushMsgParamConvert()
{
    if (!IpcParameter::Instance()->GetSupportJsonParamType().contains(JPT_PUSHMSGPARAM_OLD))
    {
        return;
    }

    const PushMsgParamOld_t *pstPushMsgParam = IpcParameter::Instance()->GetJsonParamrToStructParam<PushMsgParamOld_t>(JPT_PUSHMSGPARAM_OLD);
    IpcSysJsonPara::PushMsgParam_t stPushMsgParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PUSHMSGPARAM, stPushMsgParam);

    stPushMsgParam.hddPushSub = pstPushMsgParam->hddPushSub;
    stPushMsgParam.hddPush = pstPushMsgParam->hddPush;
    stPushMsgParam.motionAlarm = pstPushMsgParam->motionAlarm;
    stPushMsgParam.ioAlarm = pstPushMsgParam->ioAlarm;
    stPushMsgParam.smartAlarm = pstPushMsgParam->smartAlarm;
    stPushMsgParam.pirAlarm = pstPushMsgParam->pirAlarm;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PUSHMSGPARAM, stPushMsgParam, false);
}

void DomeParamConvert()
{
    if (!IpcParameter::Instance()->GetSupportJsonParamType().contains(JPT_PTZ_OLD))
    {
        return;
    }

    const DomeParamOld_t *pstDomeParam = IpcParameter::Instance()->GetJsonParamrToStructParam<DomeParamOld_t>(JPT_PTZ_OLD);
    IpcSysJsonPara::DomeParam_t stDomeParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam);

    stDomeParam.stDomeTrackParam.u8AutoTrackSwitch = pstDomeParam->stDomeTrackParam.u8AutoTrackSwitch;
    stDomeParam.stDomeTrackParam.u8TrackPresetCusPos = pstDomeParam->stDomeTrackParam.u8TrackPresetCusPos;
    stDomeParam.stDomeTrackParam.u8TrackingZoomRatio = pstDomeParam->stDomeTrackParam.u8TrackingZoomRatio;
    stDomeParam.stDomeTrackParam.u8TrackingDuration = pstDomeParam->stDomeTrackParam.u8TrackingDuration;
    stDomeParam.stDomeTrackParam.u8PDTrackSwitch = pstDomeParam->stDomeTrackParam.u8PDTrackSwitch;

    stDomeParam.stDomeWatchModeParam.u8WatchModeTime = pstDomeParam->stDomeWatchModeParam.u8WatchModeTime;
    stDomeParam.stDomeWatchModeParam.u8WatchModeMode = pstDomeParam->stDomeWatchModeParam.u8WatchModeMode;
    stDomeParam.stDomeWatchModeParam.u8WatchModeNum = pstDomeParam->stDomeWatchModeParam.u8WatchModeNum;

    rs_memcpy_s(stDomeParam.stDomeTourParam.u8Trace, sizeof(stDomeParam.stDomeTourParam.u8Trace),
                pstDomeParam->stDomeTourParam.u8Trace, sizeof(pstDomeParam->stDomeTourParam.u8Trace));
    stDomeParam.stDomeTourParam.u8TraceInterval = pstDomeParam->stDomeTourParam.u8TraceInterval;
    stDomeParam.stDomeTourParam.u8TraceState = pstDomeParam->stDomeTourParam.u8TraceState;
    
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 32; j++)
        {
            stDomeParam.stDomeTourParam.u8TraceSpeed[i][j] = 3;
            stDomeParam.stDomeTourParam.u8TracePointInterval[i][j] = 20;
        }
    }

    stDomeParam.stDomeLineScanParam.u8lineScanArea = pstDomeParam->stDomeLineScanParam.u8lineScanArea;
    stDomeParam.stDomeLineScanParam.u8lineScanSpeed = pstDomeParam->stDomeLineScanParam.u8lineScanSpeed;

    rs_memcpy_s(stDomeParam.stDomePatternScanParam.u8PatternTrack, sizeof(stDomeParam.stDomePatternScanParam.u8PatternTrack),
                pstDomeParam->stDomePatternScanParam.u8PatternTrack, sizeof(stDomeParam.stDomePatternScanParam.u8PatternTrack));
    stDomeParam.stDomePatternScanParam.u8PatternState = pstDomeParam->stDomePatternScanParam.u8PatternState;

    stDomeParam.stDomePtzPanTiltParam.s32IsSetPos = pstDomeParam->stDomePtzPanTiltParam.s32IsSetPos;
    stDomeParam.stDomePtzPanTiltParam.s32SavePanStep = pstDomeParam->stDomePtzPanTiltParam.s32SavePanStep;
    stDomeParam.stDomePtzPanTiltParam.s32SaveTiltStep = pstDomeParam->stDomePtzPanTiltParam.s32SaveTiltStep;

    stDomeParam.stDomePointParam.u32PointTimesNum = pstDomeParam->stDomePointParam.u32PointTimesNum;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PTZ, stDomeParam, false);
}

void DeterrenceParamConvert()
{
    if (!IpcParameter::Instance()->GetSupportJsonParamType().contains(JPT_DETERRENCEPARAM_OLD))
    {
        return;
    }

    const DeterrenceParamOld_t *pstDeterrenceParam = IpcParameter::Instance()->GetJsonParamrToStructParam<DeterrenceParamOld_t>(JPT_DETERRENCEPARAM_OLD);
    IpcSysJsonPara::DeterrenceParam_t stDeterrenceParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_DETERRENCEPARAM, stDeterrenceParam);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stDeterrenceParam.FloodLightLinkSwitch = pstDeterrenceParam->FloodLightLinkSwitch;
        stDeterrenceParam.WarningLightLinkSwitch = pstDeterrenceParam->WarningLightLinkSwitch;
        stDeterrenceParam.SirenLinkSwitch = pstDeterrenceParam->SirenLinkSwitch;
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_DETERRENCEPARAM, stDeterrenceParam, false);
}

void RecoverPwdConvert()
{
    if (!IpcParameter::Instance()->GetSupportJsonParamType().contains(JPT_RECOVERPWD_OLD))
    {
        return;
    }

    hl::json::document objRecoverPwdParam;

    IpcParameter::Instance()->GetParameter(JPT_RECOVERPWD_OLD, objRecoverPwdParam);
    IpcSysJsonPara::RecoverPwd_Param_t stRecoverPwdParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECOVERPWD, stRecoverPwdParam);

    if (objRecoverPwdParam.HasMember("useAnswer") && objRecoverPwdParam["useAnswer"].IsInt())
    {
        stRecoverPwdParam._useAnswer = objRecoverPwdParam["useAnswer"].GetInt();
    }

    if (objRecoverPwdParam.HasMember("useEmail") && objRecoverPwdParam["useEmail"].IsInt())
    {
        stRecoverPwdParam._useEmail = objRecoverPwdParam["useEmail"].GetInt();
    }

    if (objRecoverPwdParam.HasMember("useCertificate") && objRecoverPwdParam["useCertificate"].IsInt())
    {
        stRecoverPwdParam._useCertificate = objRecoverPwdParam["useCertificate"].GetInt();
    }

    if (objRecoverPwdParam.HasMember("useSuperPwd") && objRecoverPwdParam["useSuperPwd"].IsInt())
    {
        stRecoverPwdParam._useSuperPwd = objRecoverPwdParam["useSuperPwd"].GetInt();
    }

    if (objRecoverPwdParam.HasMember("question") && objRecoverPwdParam["question"].IsArray())
    {
        for (unsigned int i = 0; i < 3; ++i)
        {
            if (objRecoverPwdParam["question"][i].IsInt())
            {
                stRecoverPwdParam._question[i] = objRecoverPwdParam["question"][i].GetInt();
            }
        }
    }

    if (objRecoverPwdParam.HasMember("answer") && objRecoverPwdParam["answer"].IsArray())
    {
        for (unsigned int i = 0; i < 3; ++i)
        {
            if (objRecoverPwdParam["answer"][i].IsString())
            {
                std::string anstr = objRecoverPwdParam["answer"][i].GetString();
                rs_memcpy_s(stRecoverPwdParam._answer[i], sizeof(stRecoverPwdParam._answer[i]), anstr.c_str(), anstr.length());
            }
        }
    }

    if (objRecoverPwdParam.HasMember("email") && objRecoverPwdParam["email"].IsString())
    {
        std::string emstr = objRecoverPwdParam["email"].GetString();
        rs_memcpy_s(stRecoverPwdParam._email, sizeof(stRecoverPwdParam._email), emstr.c_str(), emstr.length());
    }

    if (objRecoverPwdParam.HasMember("emailCode") && objRecoverPwdParam["emailCode"].IsString())
    {
        std::string emcdstr = objRecoverPwdParam["emailCode"].GetString();
        rs_memcpy_s(stRecoverPwdParam._emailCode, sizeof(stRecoverPwdParam._email), emcdstr.c_str(), emcdstr.length());
    }

    if (objRecoverPwdParam.HasMember("certificate") && objRecoverPwdParam["certificate"].IsString())
    {
        std::string cerstr = objRecoverPwdParam["certificate"].GetString();
        rs_memcpy_s(stRecoverPwdParam._certificate, sizeof(stRecoverPwdParam._certificate), cerstr.c_str(), cerstr.length());
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECOVERPWD, stRecoverPwdParam, false);
}

void ExpandAreaParamConvert()
{
    MOBILEINFOConvert();
    UserInfoConvert();
    PushMsgParamConvert();
    if (pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
    {
        DomeParamConvert();
    }
    DeterrenceParamConvert();
    RecoverPwdConvert();
}
/************************************ live *****************************************/

void LiveGeneralParamConvert()
{
    const LiveGeneralParamOld_t *pstLiveGeneralParam = IpcParameter::Instance()->GetStructPtr<LiveGeneralParamOld_t>(TYPE_LIVE_GENERAL_OLD);
    IpcSysJsonPara::LiveGeneralParam_t stLiveGeneralParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_GENERAL, stLiveGeneralParam);

    stLiveGeneralParam.ShowActionSwitch = pstLiveGeneralParam->ShowActionSwitch;
    stLiveGeneralParam.LiveStreamChoice = pstLiveGeneralParam->LiveStreamChoice;
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_GENERAL, stLiveGeneralParam, false);
}

void LiveOSDParamConvert()
{
#ifdef _SUPPORT_THERMAL_
    const OSDParamOld_t(*pstOSDParam)[MAX_OSD_NUM] = (const OSDParamOld_t(*)[MAX_OSD_NUM])IpcParameter::Instance()->GetStructPtr<OSDParamOld_t>(TYPE_LIVE_OSD_OLD);
#else
	const OSDParamOld_t(*pstOSDParam)[8] = (const OSDParamOld_t(*)[8])IpcParameter::Instance()->GetStructPtr<OSDParamOld_t>(TYPE_LIVE_OSD_OLD);
#endif
	IpcSysJsonPara::OSDParam_t stOSDParam[MAX_CHN_NUM][MAX_OSD_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, stOSDParam);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
	#ifdef _SUPPORT_THERMAL_
        for (int n = 0; n < MAX_OSD_NUM; n++)
	#else
		for (int n = 0; n < 8; n++)
	#endif
        {
            stOSDParam[chn][n].OSDSwitch = pstOSDParam[chn][n].OSDSwitch;
            stOSDParam[chn][n].OSDType = pstOSDParam[chn][n].OSDType;
            stOSDParam[chn][n].Alpha = pstOSDParam[chn][n].Alpha;
            stOSDParam[chn][n].ShowCarNumFlag = pstOSDParam[chn][n].ShowCarNumFlag;
            stOSDParam[chn][n].ShowGPSFlag = pstOSDParam[chn][n].ShowGPSFlag;
            stOSDParam[chn][n].ShowSpeedFlag = pstOSDParam[chn][n].ShowSpeedFlag;
            stOSDParam[chn][n].OSDInvertSwitch = pstOSDParam[chn][n].OSDInvertSwitch;
            rs_memcpy_s(stOSDParam[chn][n].Content, sizeof(stOSDParam[chn][n].Content), pstOSDParam[chn][n].Content, sizeof(pstOSDParam[chn][n].Content));
            stOSDParam[chn][n].Rect.X = pstOSDParam[chn][n].Rect.X;
            stOSDParam[chn][n].Rect.Y = pstOSDParam[chn][n].Rect.Y;
            stOSDParam[chn][n].Rect.Width = pstOSDParam[chn][n].Rect.Width;
            stOSDParam[chn][n].Rect.Height = pstOSDParam[chn][n].Rect.Height;

            
            if (n == OSD_CHN_GPS && pIpcJParmManage().getFuncSwitch()->SupportMcuDome)
            {
                stOSDParam[chn][n].OSDSwitch = SWITCH_ON;
                stOSDParam[chn][n].OSDType = n;
                stOSDParam[chn][n].Rect.X = 30;
                stOSDParam[chn][n].Rect.Y = 500;
            }
        }
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_OSD, stOSDParam, false);
}

void CoverParamConvert()
{
    const CoverParamOld_t(*pstCoverParam)[4] = (const CoverParamOld_t(*)[4])IpcParameter::Instance()->GetStructPtr<CoverParamOld_t>(TYPE_LIVE_COVER_OLD);
    IpcSysJsonPara::CoverParam_t stCoverParam[MAX_CHN_NUM][MAX_COVER_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_COVER, stCoverParam);

    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        for (int n = 0; n < 4; n++)
        {
            stCoverParam[chn][n].CoverEnable = pstCoverParam[chn][n].CoverEnable;
            stCoverParam[chn][n].CoverSwitch = pstCoverParam[chn][n].CoverSwitch;
            stCoverParam[chn][n].posh = pstCoverParam[chn][n].posh;
            stCoverParam[chn][n].posv = pstCoverParam[chn][n].posv;
            stCoverParam[chn][n].zoom = pstCoverParam[chn][n].zoom;
            stCoverParam[chn][n].Rect.X = pstCoverParam[chn][n].Rect.X;
            stCoverParam[chn][n].Rect.Y = pstCoverParam[chn][n].Rect.Y;
            stCoverParam[chn][n].Rect.Width = pstCoverParam[chn][n].Rect.Width;
            stCoverParam[chn][n].Rect.Height = pstCoverParam[chn][n].Rect.Height;
            stCoverParam[chn][n].BallPosh = pstCoverParam[chn][n].BallPosh;
            stCoverParam[chn][n].BallPosv = pstCoverParam[chn][n].BallPosv;
            stCoverParam[chn][n].BallZoom = pstCoverParam[chn][n].BallZoom;
            stCoverParam[chn][n].CurrentRect.X = pstCoverParam[chn][n].CurrentRect.X;
            stCoverParam[chn][n].CurrentRect.Y = pstCoverParam[chn][n].CurrentRect.Y;
            stCoverParam[chn][n].CurrentRect.Width = pstCoverParam[chn][n].CurrentRect.Width;
            stCoverParam[chn][n].CurrentRect.Height = pstCoverParam[chn][n].CurrentRect.Height;
#if __RS_DOME__
            
            stCoverParam[chn][n].CoverEnable = 0;
            stCoverParam[chn][n].CoverSwitch = 0;
            stCoverParam[chn][n].Rect.Width = 0;
            stCoverParam[chn][n].Rect.Height = 0;
            stCoverParam[chn][n].DisplayFactor = 1;
#endif
        }
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_COVER, stCoverParam, false);
}

void IntManageParamConvert()
{
    const IntManageParamOld_t *pstIntManageParam = IpcParameter::Instance()->GetStructPtr<IntManageParamOld_t>(TYPE_LIVE_INT_MANAGE_OLD);
    IpcSysJsonPara::IntManageParam_t stIntManageParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_INT_MANAGE, stIntManageParam);

    stIntManageParam.FunSwitchDisplay = pstIntManageParam->FunSwitchDisplay;
    stIntManageParam.RecordDisplay = pstIntManageParam->RecordDisplay;
    stIntManageParam.EmailDisplay = pstIntManageParam->EmailDisplay;
    stIntManageParam.AlarmOutDisplay = pstIntManageParam->AlarmOutDisplay;
    stIntManageParam.AlramDisplay = pstIntManageParam->AlramDisplay;
    stIntManageParam.InCountDisplay = pstIntManageParam->InCountDisplay;
    stIntManageParam.OutCountDisplay = pstIntManageParam->OutCountDisplay;
    stIntManageParam.SceneDisplay = pstIntManageParam->SceneDisplay;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_LIVE_INT_MANAGE, stIntManageParam, false);
}

void PreviewCtrlConvert()
{
    const PreviewCtrlOld_t *pstPreviewCtrl = IpcParameter::Instance()->GetStructPtr<PreviewCtrlOld_t>(TYPE_PREVIEW_CTRL_OLD);
    IpcSysJsonPara::PreviewCtrl_t stPreviewCtrl[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl);

    stPreviewCtrl[0].IntCrossSwitch = pstPreviewCtrl->IntCrossSwitch;
    stPreviewCtrl[0].FloodLightMode = pstPreviewCtrl->FloodLightMode;
    stPreviewCtrl[0].FloodLightValue = pstPreviewCtrl->FloodLightValue;
    stPreviewCtrl[0].AudioAlarmSwitch = pstPreviewCtrl->AudioAlarmSwitch;
    stPreviewCtrl[0].FlashLight = pstPreviewCtrl->FlashLight;
    stPreviewCtrl[0].FlashFrequency = pstPreviewCtrl->FlashFrequency;
    stPreviewCtrl[0].SupplementLightValue = pstPreviewCtrl->SupplementLightValue;
    stPreviewCtrl[0].EnforcerLightSwitch = pstPreviewCtrl->EnforcerLightSwitch;
    stPreviewCtrl[0].SupplementLightValue2 = pstPreviewCtrl->SupplementLightValue2;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_PREVIEW_CTRL, stPreviewCtrl, false);
}

void LiveAreaParamConvert()
{
    LiveGeneralParamConvert();
    LiveOSDParamConvert();
    CoverParamConvert();
    IntManageParamConvert();
    PreviewCtrlConvert();
}

/************************************** network *********************************************/
void NetGeneralParamConvert()
{
    const NetGeneralParamOld_t *pstNetGeneralParam = IpcParameter::Instance()->GetStructPtr<NetGeneralParamOld_t>(TYPE_NETWORK_GRNERAL_OLD);
    IpcSysJsonPara::NetGeneralParam_t stNetGeneralParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, stNetGeneralParam);

    rs_memcpy_s(stNetGeneralParam.IPAddr, sizeof(stNetGeneralParam.IPAddr), pstNetGeneralParam->IPAddr, sizeof(pstNetGeneralParam->IPAddr));
    rs_memcpy_s(stNetGeneralParam.Netmask, sizeof(stNetGeneralParam.Netmask), pstNetGeneralParam->Netmask, sizeof(pstNetGeneralParam->Netmask));
    rs_memcpy_s(stNetGeneralParam.Gateway, sizeof(stNetGeneralParam.Gateway), pstNetGeneralParam->Gateway, sizeof(pstNetGeneralParam->Gateway));
    rs_memcpy_s(stNetGeneralParam.Dns1, sizeof(stNetGeneralParam.Dns1), pstNetGeneralParam->Dns1, sizeof(stNetGeneralParam.Dns1));
    rs_memcpy_s(stNetGeneralParam.Dns2, sizeof(stNetGeneralParam.Dns2), pstNetGeneralParam->Dns2, sizeof(pstNetGeneralParam->Dns2));
    rs_memcpy_s(stNetGeneralParam.PPPOEuser, sizeof(stNetGeneralParam.PPPOEuser), pstNetGeneralParam->PPPOEuser, sizeof(pstNetGeneralParam->PPPOEuser));
    rs_memcpy_s(stNetGeneralParam.Password, sizeof(stNetGeneralParam.Password), pstNetGeneralParam->Password, sizeof(pstNetGeneralParam->Password));
    stNetGeneralParam.NetworkMode = pstNetGeneralParam->NetworkMode;
    stNetGeneralParam.ClientPort = pstNetGeneralParam->ClientPort;
    stNetGeneralParam.WebPort = pstNetGeneralParam->WebPort;
    stNetGeneralParam.MobilePort = pstNetGeneralParam->MobilePort;
    stNetGeneralParam.UseUPNP = pstNetGeneralParam->UseUPNP;
    stNetGeneralParam.UPnP_TMEnable = pstNetGeneralParam->UPnP_TMEnable;
    stNetGeneralParam.httpsPort = pstNetGeneralParam->httpsPort;
    stNetGeneralParam.httpEnable = pstNetGeneralParam->httpEnable;
    stNetGeneralParam.httpsEnable = pstNetGeneralParam->httpsEnable;
    stNetGeneralParam.u16ClientPortEx = pstNetGeneralParam->u16ClientPortEx;
    stNetGeneralParam.u16WebPortEx = pstNetGeneralParam->u16WebPortEx;
    stNetGeneralParam.u16httpsPortEx = pstNetGeneralParam->u16httpsPortEx;
    stNetGeneralParam.u16RtspPortEx = pstNetGeneralParam->u16RtspPortEx;
    stNetGeneralParam.u8UPnPAuto = pstNetGeneralParam->u8UPnPAuto;
    stNetGeneralParam.DnsType = pstNetGeneralParam->DnsType;
    rs_memcpy_s(stNetGeneralParam.NewUseUPNP, sizeof(stNetGeneralParam.NewUseUPNP), pstNetGeneralParam->NewUseUPNP, sizeof(pstNetGeneralParam->NewUseUPNP));
    rs_memcpy_s(stNetGeneralParam.NewUPnPAuto, sizeof(stNetGeneralParam.NewUPnPAuto), pstNetGeneralParam->NewUPnPAuto, sizeof(pstNetGeneralParam->NewUPnPAuto));
    stNetGeneralParam.VideoPwdTransfer = 0;
    if(pstNetGeneralParam->VideoPwdTransfer == 2)
    {
		for(int ch = 0; ch < GetMaxChnNum(); ch++)
		    SET_BIT(&stNetGeneralParam.VideoPwdTransfer, ch);
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_GRNERAL, stNetGeneralParam, false);
}

void Net3GParamConvert()
{
    const Net3GParamOld_t *pstNet3GParam = IpcParameter::Instance()->GetStructPtr<Net3GParamOld_t>(TYPE_NETWORK_3G_OLD);
    IpcSysJsonPara::Net3GParam_t stNet3GParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_3G, stNet3GParam);

    rs_memcpy_s(stNet3GParam.Apn, sizeof(stNet3GParam.Apn), pstNet3GParam->Apn, sizeof(pstNet3GParam->Apn));
    rs_memcpy_s(stNet3GParam.DataServer, sizeof(stNet3GParam.DataServer), pstNet3GParam->DataServer, sizeof(pstNet3GParam->DataServer));
    rs_memcpy_s(stNet3GParam.UserName, sizeof(stNet3GParam.UserName), pstNet3GParam->UserName, sizeof(pstNet3GParam->UserName));
    rs_memcpy_s(stNet3GParam.Password, sizeof(stNet3GParam.Password), pstNet3GParam->Password, sizeof(pstNet3GParam->Password));
    stNet3GParam.NetworkType = pstNet3GParam->NetworkType;
    stNet3GParam.ConnectProcotol = pstNet3GParam->ConnectProcotol;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_3G, stNet3GParam, false);
}

void DdnsParamConvert()
{
    const DdnsParamOld_t *pstDdnsParam = IpcParameter::Instance()->GetStructPtr<DdnsParamOld_t>(TYPE_NETWORK_DDNS_OLD);
    if (pstDdnsParam->ServerAddr[0] != DDNS_3322)
    {
        IpcSysJsonPara::DdnsParam_t stDdnsParam;
        GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_DDNS, stDdnsParam);
        rs_memcpy_s(stDdnsParam.HostName, sizeof(stDdnsParam.HostName), pstDdnsParam->HostName, sizeof(pstDdnsParam->HostName));
        rs_memcpy_s(stDdnsParam.ServerAddr, sizeof(stDdnsParam.ServerAddr), pstDdnsParam->ServerAddr, sizeof(pstDdnsParam->ServerAddr));
        rs_memcpy_s(stDdnsParam.UserName, sizeof(stDdnsParam.UserName), pstDdnsParam->UserName, sizeof(pstDdnsParam->UserName));
        rs_memcpy_s(stDdnsParam.Password, sizeof(stDdnsParam.Password), pstDdnsParam->Password, sizeof(pstDdnsParam->Password));
        stDdnsParam.DDNSUseFlag = pstDdnsParam->DDNSUseFlag;
        stDdnsParam.DdnsSwitch = pstDdnsParam->DdnsSwitch;
        stDdnsParam.UpdateInterval = pstDdnsParam->UpdateInterval;
        stDdnsParam.CommaxUseLoginFlag = pstDdnsParam->CommaxUseLoginFlag;
        stDdnsParam.extendDDNS = pstDdnsParam->extendDDNS;
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_DDNS, stDdnsParam, false);
    }
    else
    {
        pIpcJParmManage().DefaultParameter(IpcSysJsonPara::TYPE_NETWORK_DDNS);
    }
}

void RtspParamConvert()
{
    const RtspParamOld_t *pstRtspParam = IpcParameter::Instance()->GetStructPtr<RtspParamOld_t>(TYPE_NETWORK_RTSP_OLD);
    IpcSysJsonPara::RtspParam_t stRtspParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, stRtspParam);

    rs_memcpy_s(stRtspParam.RtspUserName, sizeof(stRtspParam.RtspUserName), pstRtspParam->RtspUserName, sizeof(pstRtspParam->RtspUserName));
    rs_memcpy_s(stRtspParam.RtspPassword, sizeof(stRtspParam.RtspPassword), pstRtspParam->RtspPassword, sizeof(pstRtspParam->RtspPassword));
    stRtspParam.RtspPort = pstRtspParam->RtspPort;
    stRtspParam.CheckFlag = pstRtspParam->CheckFlag;
    stRtspParam.RtspSwitch = pstRtspParam->RtspSwitch;
    stRtspParam.RTSPAuthType = pstRtspParam->RTSPAuthType;
    stRtspParam.AnonymousLogin = pstRtspParam->AnonymousLogin;
    stRtspParam.IPEYEEnable = pstRtspParam->IPEYEEnable;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_RTSP, stRtspParam, false);
}

void P2pParamConvert()
{
    const P2PParamOld_t *pstP2PParam = IpcParameter::Instance()->GetStructPtr<P2PParamOld_t>(TYPE_NETWORK_P2P_OLD);
    IpcSysJsonPara::P2PParam_t stP2PParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_P2P, stP2PParam);

    rs_memcpy_s(stP2PParam.Uid, sizeof(stP2PParam.Uid), pstP2PParam->Uid, sizeof(pstP2PParam->Uid));
    rs_memcpy_s(stP2PParam.UserName, sizeof(stP2PParam.UserName), pstP2PParam->UserName, sizeof(pstP2PParam->UserName));
    rs_memcpy_s(stP2PParam.Password, sizeof(stP2PParam.Password), pstP2PParam->Password, sizeof(pstP2PParam->Password));
    stP2PParam.P2PState = pstP2PParam->P2PState;
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_P2P, stP2PParam, false);
}

void FtpUpgradeParamConvert()
{
    const FtpUpgradeParamOld_t *pstFtpUpgradeParam = IpcParameter::Instance()->GetStructPtr<FtpUpgradeParamOld_t>(TYPE_NETWORK_FTPUPGRADE_OLD);
    IpcSysJsonPara::FtpUpgradeParam_t stFtpUpgradeParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE, stFtpUpgradeParam);

    rs_memcpy_s(stFtpUpgradeParam.FtpAddr, sizeof(stFtpUpgradeParam.FtpAddr), pstFtpUpgradeParam->FtpAddr, sizeof(pstFtpUpgradeParam->FtpAddr));
    rs_memcpy_s(stFtpUpgradeParam.UserName, sizeof(stFtpUpgradeParam.UserName), pstFtpUpgradeParam->UserName, sizeof(pstFtpUpgradeParam->UserName));
    rs_memcpy_s(stFtpUpgradeParam.UserPwd, sizeof(stFtpUpgradeParam.UserPwd), pstFtpUpgradeParam->UserPwd, sizeof(pstFtpUpgradeParam->UserPwd));
    rs_memcpy_s(stFtpUpgradeParam.FtpPath, sizeof(stFtpUpgradeParam.FtpPath), pstFtpUpgradeParam->FtpPath, sizeof(pstFtpUpgradeParam->FtpPath));
    stFtpUpgradeParam.FtpPort = pstFtpUpgradeParam->FtpPort;
    stFtpUpgradeParam.FtpUpgradeSwitch = pstFtpUpgradeParam->FtpUpgradeSwitch;
    stFtpUpgradeParam.FtpUpgradeTips = pstFtpUpgradeParam->FtpUpgradeTips;
    stFtpUpgradeParam.FtpAutoTestSwitch = pstFtpUpgradeParam->FtpAutoTestSwitch;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_FTPUPGRADE, stFtpUpgradeParam, false);
}

void PushInfoParamConvert()
{
    const PushInfoParamOld_t *pstPushInfoParam = IpcParameter::Instance()->GetStructPtr<PushInfoParamOld_t>(TYPE_NETWORK_PUSH_OLD);
    IpcSysJsonPara::PushInfoParam_t stPushInfoParam[MAX_PUSH_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_PUSH, stPushInfoParam);

    for (int n = 0; n < MAX_PUSH_NUM; n++)
    {
        stPushInfoParam[n].push_flag = pstPushInfoParam[n].push_flag;
        stPushInfoParam[n].pushswitch = pstPushInfoParam[n].pushswitch;
        rs_memcpy_s(stPushInfoParam[n].device_token, sizeof(stPushInfoParam[n].device_token), pstPushInfoParam[n].device_token, sizeof(pstPushInfoParam[n].device_token));
        rs_memcpy_s(stPushInfoParam[n].channel_id, sizeof(stPushInfoParam[n].channel_id), pstPushInfoParam[n].channel_id, sizeof(pstPushInfoParam[n].channel_id));
        rs_memcpy_s(stPushInfoParam[n].api_key, sizeof(stPushInfoParam[n].api_key), pstPushInfoParam[n].api_key, sizeof(pstPushInfoParam[n].api_key));
        rs_memcpy_s(stPushInfoParam[n].deviece_name, sizeof(stPushInfoParam[n].deviece_name), pstPushInfoParam[n].deviece_name, sizeof(pstPushInfoParam[n].deviece_name));
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_PUSH, stPushInfoParam, false);
}

void Ipv6settingConvert()
{
    const Ipv6settingOld_t *pstIpv6setting = IpcParameter::Instance()->GetStructPtr<Ipv6settingOld_t>(TYPE_NETWORK_IPV6_OLD);
    IpcSysJsonPara::Ipv6setting_t stIpv6setting;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPV6, stIpv6setting);

    rs_memcpy_s(stIpv6setting.Local_ipv6_addr, sizeof(stIpv6setting.Local_ipv6_addr), pstIpv6setting->Local_ipv6_addr, sizeof(pstIpv6setting->Local_ipv6_addr));
    rs_memcpy_s(stIpv6setting.Global_ipv6_addr, sizeof(stIpv6setting.Global_ipv6_addr), pstIpv6setting->Global_ipv6_addr, sizeof(pstIpv6setting->Global_ipv6_addr));
    rs_memcpy_s(stIpv6setting.ipv6_dns1_addr, sizeof(stIpv6setting.ipv6_dns1_addr), pstIpv6setting->ipv6_dns1_addr, sizeof(pstIpv6setting->ipv6_dns1_addr));
    rs_memcpy_s(stIpv6setting.ipv6_dns2_addr, sizeof(stIpv6setting.ipv6_dns2_addr), pstIpv6setting->ipv6_dns2_addr, sizeof(pstIpv6setting->ipv6_dns2_addr));
    stIpv6setting.prefixlen = pstIpv6setting->prefixlen;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPV6, stIpv6setting, false);
}

void OnvifParamConvert()
{
    const OnvifParamOld_t *pstOnvifParam = IpcParameter::Instance()->GetStructPtr<OnvifParamOld_t>(TYPE_NETWORK_ONVIF_OLD);
    const OnvifParamSetOld_t *pstOnvifParamSet = IpcParameter::Instance()->GetStructPtr<OnvifParamSetOld_t>(TYPE_NETWORK_ONVIF_SET_OLD);
    IpcSysJsonPara::OnvifParam_t stOnvifParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_ONVIF, stOnvifParam);

    stOnvifParam.DiscoveryMode.discoveryMode = pstOnvifParam->DiscoveryMode.discoveryMode;
    for (int n = 0; n < ONVIF_SCOPES_MAX; n++)
    {

        rs_memcpy_s(stOnvifParam.DeviceScope.onvifScopes[n], sizeof(stOnvifParam.DeviceScope.onvifScopes[n]),
                    pstOnvifParam->DeviceScope.onvifScopes[n], sizeof(pstOnvifParam->DeviceScope.onvifScopes[n]));
    }
    stOnvifParam.RelayOutput.idleState = pstOnvifParam->RelayOutput.idleState;
    stOnvifParam.RelayOutput.relayMode = pstOnvifParam->RelayOutput.relayMode;
    stOnvifParam.RelayOutput.delayTime = pstOnvifParam->RelayOutput.delayTime;
    stOnvifParam.RelayOutput.logicalState = pstOnvifParam->RelayOutput.logicalState;
    rs_memcpy_s(stOnvifParam.OnvifcellBits, sizeof(stOnvifParam.OnvifcellBits), pstOnvifParam->OnvifcellBits, sizeof(pstOnvifParam->OnvifcellBits));
    rs_memcpy_s(stOnvifParam.OnvifRuleName, sizeof(stOnvifParam.OnvifRuleName), pstOnvifParam->OnvifRuleName, sizeof(pstOnvifParam->OnvifRuleName));
    stOnvifParam.OnvifSwitch = pstOnvifParamSet->OnvifSwitch;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_ONVIF, stOnvifParam, false);
}

void IpeyeParamConvert()
{
    const IpeyeParamOld_t *pstIpeyeParam = IpcParameter::Instance()->GetStructPtr<IpeyeParamOld_t>(TYPE_NETWORK_IPEYE_OLD);
    IpcSysJsonPara::IpeyeParam_t stIpeyeParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPEYE, stIpeyeParam);

    rs_memcpy_s(stIpeyeParam.CloudId, sizeof(stIpeyeParam.CloudId), pstIpeyeParam->CloudId, sizeof(pstIpeyeParam->CloudId));
    stIpeyeParam.CloudIdEnable = pstIpeyeParam->CloudIdEnable;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPEYE, stIpeyeParam, false);
}

void SnmpParamConvert()
{
    const SnmpParamOld_t *pstSnmpParam = IpcParameter::Instance()->GetStructPtr<SnmpParamOld_t>(TYPE_NETWORK_SNMP_OLD);
    IpcSysJsonPara::SnmpParam_t stSnmpParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_SNMP, stSnmpParam);

    stSnmpParam.SnmpVersions = pstSnmpParam->SnmpVersions;
    stSnmpParam.SecurityLevel = pstSnmpParam->SecurityLevel;
    stSnmpParam.SnmpEnable = pstSnmpParam->SnmpEnable;
    stSnmpParam.SnmpPort = pstSnmpParam->SnmpPort;
    stSnmpParam.Trapport = pstSnmpParam->Trapport;
    rs_memcpy_s(stSnmpParam.readcommunity, sizeof(stSnmpParam.readcommunity), pstSnmpParam->readcommunity, sizeof(pstSnmpParam->readcommunity));
    rs_memcpy_s(stSnmpParam.writecommunity, sizeof(stSnmpParam.writecommunity), pstSnmpParam->writecommunity, sizeof(pstSnmpParam->writecommunity));
    rs_memcpy_s(stSnmpParam.TrapIPAddr, sizeof(stSnmpParam.TrapIPAddr), pstSnmpParam->TrapIPAddr, sizeof(pstSnmpParam->TrapIPAddr));

    for (int n = 0; n < 2; n++)
    {
        stSnmpParam.Authentication[n].Authentication = pstSnmpParam->Authentication[n].Authentication;
        stSnmpParam.Authentication[n].EncryptedType = pstSnmpParam->Authentication[n].EncryptedType;

        rs_memcpy_s(stSnmpParam.Authentication[n].Username, sizeof(stSnmpParam.Authentication[n].Username), pstSnmpParam->Authentication[n].Username, sizeof(pstSnmpParam->Authentication[n].Username));
        rs_memcpy_s(stSnmpParam.Authentication[n].AuthenticationPassword, sizeof(stSnmpParam.Authentication[n].AuthenticationPassword),
                    pstSnmpParam->Authentication[n].AuthenticationPassword, sizeof(pstSnmpParam->Authentication[n].AuthenticationPassword));
        rs_memcpy_s(stSnmpParam.Authentication[n].EncryptedPassword, sizeof(stSnmpParam.Authentication[n].EncryptedPassword),
                    pstSnmpParam->Authentication[n].EncryptedPassword, sizeof(pstSnmpParam->Authentication[n].EncryptedPassword));
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_SNMP, stSnmpParam, false);
}

void VVPushSubscripParamConvert()
{
    const VVPushSubscripParamOld_t *pstVVPushSubscripParam = IpcParameter::Instance()->GetStructPtr<VVPushSubscripParamOld_t>(TYPE_NETWORK_VVPUSH_OLD);
    IpcSysJsonPara::VVPushSubscripParam_t stVVPushSubscripParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_VVPUSH, stVVPushSubscripParam);

    stVVPushSubscripParam.intellect = pstVVPushSubscripParam->intellect;
    rs_memcpy_s(stVVPushSubscripParam.motionAlarm, sizeof(stVVPushSubscripParam.motionAlarm), pstVVPushSubscripParam->motionAlarm, sizeof(pstVVPushSubscripParam->motionAlarm));
    rs_memcpy_s(stVVPushSubscripParam.pirAlarm, sizeof(stVVPushSubscripParam.pirAlarm), pstVVPushSubscripParam->pirAlarm, sizeof(pstVVPushSubscripParam->pirAlarm));
    rs_memcpy_s(stVVPushSubscripParam.ioAlarm, sizeof(stVVPushSubscripParam.ioAlarm), pstVVPushSubscripParam->ioAlarm, sizeof(pstVVPushSubscripParam->ioAlarm));

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_VVPUSH, stVVPushSubscripParam, false);
}

void HttpsParamConvert()
{
    const HttpsParamOld_t *pstHttpsParam = IpcParameter::Instance()->GetStructPtr<HttpsParamOld_t>(TYPE_NETWORK_HTTPS_OLD);
    IpcSysJsonPara::HttpsParam_t stHttpsParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS, stHttpsParam);

    stHttpsParam.HttpsSwitch = pstHttpsParam->HttpsSwitch;
    stHttpsParam.fileExist = pstHttpsParam->fileExist;
    stHttpsParam.HttpsType = pstHttpsParam->HttpsType;
    stHttpsParam.HttpsPort = pstHttpsParam->HttpsPort;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS, stHttpsParam, false);
}

void HttpsFileParamConvert()
{
    const HttpsFileParamOld_t *pstHttpsFileParam = IpcParameter::Instance()->GetStructPtr<HttpsFileParamOld_t>(TYPE_NETWORK_HTTPS_FILE_OLD);
    IpcSysJsonPara::HttpsFileParam_t stHttpsFileParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS_FILE, stHttpsFileParam);

     
    if (pstHttpsFileParam->bcompress == 1 && pstHttpsFileParam->HttpsFileSize[0] != 0 && pstHttpsFileParam->HttpsFileSize[1] != 0)
    {
        RS_ULONG u64Size = pstHttpsFileParam->HttpsFileSize[0] + 1;
        RS_U8 *pUnComp = new RS_U8[u64Size];
        rs_memset_s(pUnComp, u64Size, 0, u64Size);
        if (uncompress(pUnComp, &u64Size, (RS_U8 *)pstHttpsFileParam->HttpsFile, pstHttpsFileParam->HttpsFileSize[1]))
        {
            DEBUG("https certificate info uncompress error!!!");
            return;
        }
        rs_memcpy_s(stHttpsFileParam.HttpsFile, sizeof(stHttpsFileParam.HttpsFile), pUnComp, u64Size);
        rs_memcpy_s(stHttpsFileParam.HttpsFileSize, sizeof(stHttpsFileParam.HttpsFileSize), pstHttpsFileParam->HttpsFileSize, sizeof(pstHttpsFileParam->HttpsFileSize));
        stHttpsFileParam.bcompress = 0;
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_HTTPS_FILE, stHttpsFileParam, false);
}

void NewEmailParamConvert()
{
    const NewEmailParamOld_t *pstNewEmailParam = IpcParameter::Instance()->GetStructPtr<NewEmailParamOld_t>(TYPE_NETWORK_EMAIL_NEW_OLD);
    IpcSysJsonPara::NewEmailParam_t stNewEmailParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, stNewEmailParam);

    rs_memcpy_s(stNewEmailParam.SMTP, sizeof(stNewEmailParam.SMTP), pstNewEmailParam->SMTP, sizeof(pstNewEmailParam->SMTP));
    rs_memcpy_s(stNewEmailParam.From, sizeof(stNewEmailParam.From), pstNewEmailParam->From, sizeof(pstNewEmailParam->From));
    rs_memcpy_s(stNewEmailParam.Password, sizeof(stNewEmailParam.Password), pstNewEmailParam->Password, sizeof(pstNewEmailParam->Password));
    rs_memcpy_s(stNewEmailParam.To, sizeof(stNewEmailParam.To), pstNewEmailParam->To, sizeof(pstNewEmailParam->To));
    stNewEmailParam.Port = pstNewEmailParam->Port;
    stNewEmailParam.SSLSwitch = pstNewEmailParam->SSLSwitch;
    stNewEmailParam.EmailSwitch = pstNewEmailParam->EmailSwitch;
    stNewEmailParam.Intervaltime = pstNewEmailParam->Intervaltime;
    stNewEmailParam.EmailSwitchCheck = pstNewEmailParam->EmailSwitchCheck;
    rs_memcpy_s(stNewEmailParam.usename, sizeof(stNewEmailParam.usename), pstNewEmailParam->usename, sizeof(pstNewEmailParam->usename));
    stNewEmailParam.kgCheck = pstNewEmailParam->kgCheck;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_EMAIL_NEW, stNewEmailParam, false);
}

void NewFtpParamConvert()
{
    const NewFtpParamOld_t *pstNewFtpParam = IpcParameter::Instance()->GetStructPtr<NewFtpParamOld_t>(TYPE_NETWORK_FTP_NEW_OLD);
    IpcSysJsonPara::NewFtpParam_t stNewFtpParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_FTP_NEW, stNewFtpParam);

    rs_memcpy_s(stNewFtpParam.FtpServer, sizeof(stNewFtpParam.FtpServer), pstNewFtpParam->FtpServer, sizeof(pstNewFtpParam->FtpServer));
    rs_memcpy_s(stNewFtpParam.FtpLoginName, sizeof(stNewFtpParam.FtpLoginName), pstNewFtpParam->FtpLoginName, sizeof(pstNewFtpParam->FtpLoginName));
    rs_memcpy_s(stNewFtpParam.FtpLoginPwd, sizeof(stNewFtpParam.FtpLoginPwd), pstNewFtpParam->FtpLoginPwd, sizeof(pstNewFtpParam->FtpLoginPwd));
    stNewFtpParam.FtpPort = pstNewFtpParam->FtpPort;
    stNewFtpParam.FtpSwitch = pstNewFtpParam->FtpSwitch;
    stNewFtpParam.TimeInterval = pstNewFtpParam->TimeInterval;
    stNewFtpParam.ReqTypeMask = pstNewFtpParam->ReqTypeMask;
    stNewFtpParam.RecType = pstNewFtpParam->RecType;
    rs_memcpy_s(stNewFtpParam.FilePath, sizeof(stNewFtpParam.FilePath), pstNewFtpParam->FilePath, sizeof(pstNewFtpParam->FilePath));
    stNewFtpParam.VideoSwitch = pstNewFtpParam->VideoSwitch;
    stNewFtpParam.VideoStreamType = pstNewFtpParam->VideoStreamType;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_FTP_NEW, stNewFtpParam, false);
}

void MulticastParamConvert()
{
    const MulticastParamOld_t *pstMulticastParam = IpcParameter::Instance()->GetStructPtr<MulticastParamOld_t>(TYPE_NETWORK_MULTICAST_OLD);
    IpcSysJsonPara::MulticastParam_t stMulticastParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MULTICAST, stMulticastParam);

    rs_memcpy_s(stMulticastParam.MainMulticastAddr, sizeof(stMulticastParam.MainMulticastAddr), pstMulticastParam->MainMulticastAddr, sizeof(pstMulticastParam->MainMulticastAddr));
    rs_memcpy_s(stMulticastParam.SubMulticastAddr, sizeof(stMulticastParam.SubMulticastAddr), pstMulticastParam->SubMulticastAddr, sizeof(pstMulticastParam->SubMulticastAddr));
    rs_memcpy_s(stMulticastParam.MobileMulticastAddr, sizeof(stMulticastParam.MobileMulticastAddr), pstMulticastParam->MobileMulticastAddr, sizeof(pstMulticastParam->MobileMulticastAddr));
    rs_memcpy_s(stMulticastParam.AudioMulticastAddr, sizeof(stMulticastParam.AudioMulticastAddr), pstMulticastParam->AudioMulticastAddr, sizeof(pstMulticastParam->AudioMulticastAddr));
    rs_memcpy_s(stMulticastParam.MetadataMulticastAddr, sizeof(stMulticastParam.MetadataMulticastAddr), pstMulticastParam->MetadataMulticastAddr, sizeof(pstMulticastParam->MetadataMulticastAddr));
    stMulticastParam.MainMulticastPort = pstMulticastParam->MainMulticastPort;
    stMulticastParam.SubMulticastPort = pstMulticastParam->SubMulticastPort;
    stMulticastParam.MobileMulticastPort = pstMulticastParam->MobileMulticastPort;
    stMulticastParam.AudioMulticastPort = pstMulticastParam->AudioMulticastPort;
    stMulticastParam.MetadataMulticastPort = pstMulticastParam->MetadataMulticastPort;
    stMulticastParam.MulticastSwitch = pstMulticastParam->MulticastSwitch;
    stMulticastParam.SubMulticastwitch = pstMulticastParam->SubMulticastwitch;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MULTICAST, stMulticastParam, false);
}

void CloudStorageParamConvert()
{
    const CloudStorageParamOld_t *pstCloudStorageParam = IpcParameter::Instance()->GetStructPtr<CloudStorageParamOld_t>(TYPE_NETWORK_CLOUD_OLD);
    IpcSysJsonPara::CloudStorageParam_t stCloudStorageParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_CLOUD, stCloudStorageParam);

    rs_memcpy_s(stCloudStorageParam.DirName, sizeof(stCloudStorageParam.DirName), pstCloudStorageParam->DirName, sizeof(pstCloudStorageParam->DirName));
    stCloudStorageParam.CloudSwitch = pstCloudStorageParam->CloudSwitch;
    stCloudStorageParam.CloudType = pstCloudStorageParam->CloudType;
    stCloudStorageParam.TimeTrigger = pstCloudStorageParam->TimeTrigger;
    stCloudStorageParam.MotionSwitch = pstCloudStorageParam->MotionSwitch;

    rs_memcpy_s(stCloudStorageParam.CloudEmail.SMTP, sizeof(stCloudStorageParam.CloudEmail.SMTP),
                pstCloudStorageParam->CloudEmail.SMTP, sizeof(pstCloudStorageParam->CloudEmail.SMTP));
    rs_memcpy_s(stCloudStorageParam.CloudEmail.From, sizeof(stCloudStorageParam.CloudEmail.From),
                pstCloudStorageParam->CloudEmail.From, sizeof(pstCloudStorageParam->CloudEmail.From));
    rs_memcpy_s(stCloudStorageParam.CloudEmail.Password, sizeof(stCloudStorageParam.CloudEmail.Password),
                pstCloudStorageParam->CloudEmail.Password, sizeof(pstCloudStorageParam->CloudEmail.Password));
    rs_memcpy_s(stCloudStorageParam.CloudEmail.To, sizeof(stCloudStorageParam.CloudEmail.To),
                pstCloudStorageParam->CloudEmail.To, sizeof(pstCloudStorageParam->CloudEmail.To));
    stCloudStorageParam.CloudEmail.Port = pstCloudStorageParam->CloudEmail.Port;
    stCloudStorageParam.CloudEmail.SSLSwitch = pstCloudStorageParam->CloudEmail.SSLSwitch;
    stCloudStorageParam.CloudEmail.EmailSwitch = pstCloudStorageParam->CloudEmail.EmailSwitch;
    stCloudStorageParam.CloudEmail.Intervaltime = pstCloudStorageParam->CloudEmail.Intervaltime;
    stCloudStorageParam.CloudEmail.EmailSwitchCheck = pstCloudStorageParam->CloudEmail.EmailSwitchCheck;
    rs_memcpy_s(stCloudStorageParam.CloudEmail.usename, sizeof(stCloudStorageParam.CloudEmail.usename),
                pstCloudStorageParam->CloudEmail.usename, sizeof(pstCloudStorageParam->CloudEmail.usename));
    stCloudStorageParam.CloudEmail.kgCheck = pstCloudStorageParam->CloudEmail.kgCheck;

    rs_memcpy_s(stCloudStorageParam.CloudFtp.FtpServer, sizeof(stCloudStorageParam.CloudFtp.FtpServer), pstCloudStorageParam->CloudFtp.FtpServer, sizeof(pstCloudStorageParam->CloudFtp.FtpServer));
    rs_memcpy_s(stCloudStorageParam.CloudFtp.FtpLoginName, sizeof(stCloudStorageParam.CloudFtp.FtpLoginName), pstCloudStorageParam->CloudFtp.FtpLoginName, sizeof(pstCloudStorageParam->CloudFtp.FtpLoginName));
    rs_memcpy_s(stCloudStorageParam.CloudFtp.FtpLoginPwd, sizeof(stCloudStorageParam.CloudFtp.FtpLoginPwd), pstCloudStorageParam->CloudFtp.FtpLoginPwd, sizeof(pstCloudStorageParam->CloudFtp.FtpLoginPwd));
    stCloudStorageParam.CloudFtp.FtpPort = pstCloudStorageParam->CloudFtp.FtpPort;
    stCloudStorageParam.CloudFtp.FtpSwitch = pstCloudStorageParam->CloudFtp.FtpSwitch;
    stCloudStorageParam.CloudFtp.TimeInterval = pstCloudStorageParam->CloudFtp.TimeInterval;
    stCloudStorageParam.CloudFtp.ReqTypeMask = pstCloudStorageParam->CloudFtp.ReqTypeMask;
    stCloudStorageParam.CloudFtp.RecType = pstCloudStorageParam->CloudFtp.RecType;
    rs_memcpy_s(stCloudStorageParam.CloudFtp.FilePath, sizeof(stCloudStorageParam.CloudFtp.FilePath), pstCloudStorageParam->CloudFtp.FilePath, sizeof(pstCloudStorageParam->CloudFtp.FilePath));
    stCloudStorageParam.CloudFtp.VideoSwitch = pstCloudStorageParam->CloudFtp.VideoSwitch;
    stCloudStorageParam.CloudFtp.VideoStreamType = pstCloudStorageParam->CloudFtp.VideoStreamType;
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_CLOUD, stCloudStorageParam, false);
}

void NewWifiParamConvert()
{
    const NewWifiParamOld_t *pstNewWifiParam = IpcParameter::Instance()->GetStructPtr<NewWifiParamOld_t>(TYPE_NETWORK_WIFI_NEW_OLD);
    IpcSysJsonPara::NewWifiParam_t stNewWifiParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, stNewWifiParam);

    rs_memcpy_s(stNewWifiParam.ssid, sizeof(stNewWifiParam.ssid), pstNewWifiParam->ssid, sizeof(pstNewWifiParam->ssid));
    rs_memcpy_s(stNewWifiParam.pwd, sizeof(stNewWifiParam.pwd), pstNewWifiParam->pwd, sizeof(pstNewWifiParam->pwd));
    rs_memcpy_s(stNewWifiParam.ip, sizeof(stNewWifiParam.ip), pstNewWifiParam->ip, sizeof(pstNewWifiParam->ip));
    rs_memcpy_s(stNewWifiParam.netmask, sizeof(stNewWifiParam.netmask), pstNewWifiParam->netmask, sizeof(pstNewWifiParam->netmask));
    rs_memcpy_s(stNewWifiParam.gateway, sizeof(stNewWifiParam.gateway), pstNewWifiParam->gateway, sizeof(pstNewWifiParam->gateway));
    rs_memcpy_s(stNewWifiParam.dns, sizeof(stNewWifiParam.dns), pstNewWifiParam->dns, sizeof(pstNewWifiParam->dns));
    stNewWifiParam.encryptType = pstNewWifiParam->encryptType;
    stNewWifiParam.wifiSwitch = pstNewWifiParam->wifiSwitch;
    stNewWifiParam.authMode = pstNewWifiParam->authMode;
    stNewWifiParam.netMode = pstNewWifiParam->netMode;
    stNewWifiParam.isOnlineAPconnect = pstNewWifiParam->isOnlineAPconnect;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_WIFI_NEW, stNewWifiParam, false);
}

void PlatformParamConvert()
{
    const PlatformParamOld_t *pstPlatformParam = IpcParameter::Instance()->GetStructPtr<PlatformParamOld_t>(TYPE_NETWORK_PLATFORM_OLD);
    IpcSysJsonPara::PlatformParam_t stPlatformParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_PLATFORM, stPlatformParam);

    rs_memcpy_s(stPlatformParam.PuID, sizeof(stPlatformParam.PuID), pstPlatformParam->PuID, sizeof(pstPlatformParam->PuID));
    rs_memcpy_s(stPlatformParam.PlatformIPAddr, sizeof(stPlatformParam.PlatformIPAddr), pstPlatformParam->PlatformIPAddr, sizeof(pstPlatformParam->PlatformIPAddr));
    stPlatformParam.PlatformShowTag = pstPlatformParam->PlatformShowTag;
    stPlatformParam.PlatformPort = pstPlatformParam->PlatformPort;
    stPlatformParam.PlatformSelect = pstPlatformParam->PlatformSelect;
    stPlatformParam.PlatformSwitch = pstPlatformParam->PlatformSwitch;
    stPlatformParam.MediaConType = pstPlatformParam->MediaConType;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_PLATFORM, stPlatformParam, false);
}

void MobileParamConvert()
{
    const MobileParamOld_t *pstMobileParam = IpcParameter::Instance()->GetStructPtr<MobileParamOld_t>(TYPE_NETWORK_MOBILE_OLD);
    IpcSysJsonPara::MobileParam_t stMobileParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MOBILE, stMobileParam);

    rs_memcpy_s(stMobileParam.UserName, sizeof(stMobileParam.UserName), pstMobileParam->UserName, sizeof(pstMobileParam->UserName));
    rs_memcpy_s(stMobileParam.UserPwd, sizeof(stMobileParam.UserPwd), pstMobileParam->UserPwd, sizeof(pstMobileParam->UserPwd));

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_MOBILE, stMobileParam, false);
}

void NewIPFilterParamConvert()
{
    const NewIPFilterParamOld_t *pstNewIPFilterParam = IpcParameter::Instance()->GetStructPtr<NewIPFilterParamOld_t>(TYPE_NETWORK_IPFILTER_NEW_OLD);
    IpcSysJsonPara::NewIPFilterParam_t stNewIPFilterParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPFILTER_NEW, stNewIPFilterParam);

    stNewIPFilterParam.EnableIPFilter = pstNewIPFilterParam->EnableIPFilter;
    stNewIPFilterParam.ChooseIPFilter = pstNewIPFilterParam->ChooseIPFilter;
    stNewIPFilterParam.RestrictedType = pstNewIPFilterParam->RestrictedType;
    stNewIPFilterParam.BlacklistCount = pstNewIPFilterParam->BlacklistCount;
    stNewIPFilterParam.WhitelistCount = pstNewIPFilterParam->WhitelistCount;

    for (int n = 0; n < 64; n++)
    {
        rs_memcpy_s(stNewIPFilterParam.Blacklist[n].StartIPAddress, sizeof(stNewIPFilterParam.Blacklist[n].StartIPAddress),
                    pstNewIPFilterParam->Blacklist[n].StartIPAddress, sizeof(pstNewIPFilterParam->Blacklist[n].StartIPAddress));
        rs_memcpy_s(stNewIPFilterParam.Blacklist[n].EndIPAddress, sizeof(stNewIPFilterParam.Blacklist[n].EndIPAddress),
                    pstNewIPFilterParam->Blacklist[n].EndIPAddress, sizeof(pstNewIPFilterParam->Blacklist[n].EndIPAddress));
        stNewIPFilterParam.Blacklist[n].IPType = pstNewIPFilterParam->Blacklist[n].IPType;

        rs_memcpy_s(stNewIPFilterParam.Whitelist[n].StartIPAddress, sizeof(stNewIPFilterParam.Whitelist[n].StartIPAddress),
                    pstNewIPFilterParam->Whitelist[n].StartIPAddress, sizeof(pstNewIPFilterParam->Whitelist[n].StartIPAddress));
        rs_memcpy_s(stNewIPFilterParam.Whitelist[n].EndIPAddress, sizeof(stNewIPFilterParam.Whitelist[n].EndIPAddress),
                    pstNewIPFilterParam->Whitelist[n].EndIPAddress, sizeof(pstNewIPFilterParam->Whitelist[n].EndIPAddress));
        stNewIPFilterParam.Whitelist[n].IPType = pstNewIPFilterParam->Whitelist[n].IPType;
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_NETWORK_IPFILTER_NEW, stNewIPFilterParam, false);
}

void NetworkAreaParamConvert()
{
    NetGeneralParamConvert();
    Net3GParamConvert();
    DdnsParamConvert();
    RtspParamConvert();
    P2pParamConvert();
    FtpUpgradeParamConvert();
    PushInfoParamConvert();
    Ipv6settingConvert();
    OnvifParamConvert();
    IpeyeParamConvert();
    SnmpParamConvert();
    VVPushSubscripParamConvert();
    HttpsParamConvert();
    HttpsFileParamConvert();
    NewEmailParamConvert();
    NewFtpParamConvert();
    MulticastParamConvert();
    CloudStorageParamConvert();
    NewWifiParamConvert();
    PlatformParamConvert();
    MobileParamConvert();
    NewIPFilterParamConvert();
}

/*********************************** record *****************************************/
void RecGeneralParamConvert()
{
    const RecGeneralParamOld_t *pstRecGeneralParam = IpcParameter::Instance()->GetStructPtr<RecGeneralParamOld_t>(TYPE_RECORD_GENERAL_OLD);
    IpcSysJsonPara::RecGeneralParam_t RecGeneralParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_GENERAL, RecGeneralParam);

    RecGeneralParam.ChnSwitch = pstRecGeneralParam->ChnSwitch;
    RecGeneralParam.PreRecSwitch = pstRecGeneralParam->PreRecSwitch;
    RecGeneralParam.RecStreamMode = pstRecGeneralParam->RecStreamMode;
    RecGeneralParam.OffLineRecSwitch = pstRecGeneralParam->OffLineRecSwitch;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_GENERAL, RecGeneralParam, false);
}

void ColorParamConvert()
{
    const ColorParamOld_t *pstColorParam = IpcParameter::Instance()->GetStructPtr<ColorParamOld_t>(TYPE_RECORD_COLOR_OLD);
    IpcSysJsonPara::ColorParam_t stColorParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, stColorParam);

    stColorParam.Hue = pstColorParam->Hue;
    stColorParam.Bright = pstColorParam->Bright;
    stColorParam.Contrast = pstColorParam->Contrast;
    stColorParam.Saturation = pstColorParam->Saturation;
    stColorParam.Sharpness = pstColorParam->Sharpness;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_COLOR, stColorParam, false);
}

void BlackWhiteColorParamConvert()
{
    const BlackWhiteColorParamOld_t *pstBWColorParam = IpcParameter::Instance()->GetStructPtr<BlackWhiteColorParamOld_t>(TYPE_BLACKWHITE_COLOR_OLD);
    IpcSysJsonPara::ColorParam_t stBWColorParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_BLACKWHITE_COLOR, stBWColorParam);

    stBWColorParam.Hue = pstBWColorParam->Hue;
    stBWColorParam.Bright = pstBWColorParam->Bright;
    stBWColorParam.Contrast = pstBWColorParam->Contrast;
    stBWColorParam.Saturation = pstBWColorParam->Saturation;
    stBWColorParam.Sharpness = pstBWColorParam->Sharpness;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_BLACKWHITE_COLOR, stBWColorParam, false);
}

void VolumeParamConvert()
{
    const VolumeParamOld_t *pstVolumeParam = IpcParameter::Instance()->GetStructPtr<VolumeParamOld_t>(TYPE_RECORD_VOLUME_OLD);
    IpcSysJsonPara::VolumeParam_t stVolumeParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam);

    stVolumeParam.AudioSwitch = pstVolumeParam->AudioSwitch;
    stVolumeParam.Audiotype = pstVolumeParam->Audiotype;
    stVolumeParam.AudioBitRate = pstVolumeParam->AudioBitRate;
    stVolumeParam.MicInVolume = pstVolumeParam->MicInVolume;
    stVolumeParam.LineOutVolume = pstVolumeParam->LineOutVolume;
    stVolumeParam.SirenVolume = pstVolumeParam->SirenVolume;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_VOLUME, stVolumeParam, false);
}

void CaptureParamConvert()
{
    const CaptureParamOld_t *pstCaptureParam = IpcParameter::Instance()->GetStructPtr<CaptureParamOld_t>(TYPE_RECORD_CAPTURE_OLD);
    IpcSysJsonPara::CaptureParam_t stCaptureParam[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_CAPTURE, stCaptureParam);

    stCaptureParam[0].ChnSwitch = pstCaptureParam[0].ChnSwitch;
    stCaptureParam[0].ManualSwitch = pstCaptureParam[0].ManualSwitch;
    stCaptureParam[0].StreamType = pstCaptureParam[0].StreamType;
    stCaptureParam[0].NormalCapInterval = pstCaptureParam[0].NormalCapInterval;
    stCaptureParam[0].AlarmCapInterval = pstCaptureParam[0].AlarmCapInterval;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_RECORD_CAPTURE, stCaptureParam, false);
}

void RecordAreaParamConvert()
{
    RecGeneralParamConvert();
    ColorParamConvert();
    BlackWhiteColorParamConvert();
    VolumeParamConvert();
    CaptureParamConvert();
}

/************************** stream *********************************/
void MainStreamParamConvert()
{
    const MainStreamParamOld_t *pstMainStreamParam = IpcParameter::Instance()->GetStructPtr<MainStreamParamOld_t>(TYPE_STREAM_MAIN_OLD);
    IpcSysJsonPara::MainStreamParam_t stMainStreamParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamParam);

    stMainStreamParam.VideoType = pstMainStreamParam->VideoType;
    stMainStreamParam.BitrateType = pstMainStreamParam->BitrateType;
    stMainStreamParam.BitrateMode = pstMainStreamParam->BitrateMode;
    stMainStreamParam.Fps = pstMainStreamParam->Fps;
    stMainStreamParam.CustomBitrate = pstMainStreamParam->CustomBitrate;
    stMainStreamParam.Bitrate = pstMainStreamParam->Bitrate;
    stMainStreamParam.Resolution = pstMainStreamParam->Resolution;
    stMainStreamParam.VideoQuality = pstMainStreamParam->VideoQuality;
    stMainStreamParam.IFrameInterval = pstMainStreamParam->IFrameInterval;
    stMainStreamParam.AudioSwitch = pstMainStreamParam->AudioSwitch;
    stMainStreamParam.Audiotype = pstMainStreamParam->Audiotype;
    stMainStreamParam.AudioBitRate = pstMainStreamParam->AudioBitRate;
    stMainStreamParam.ProfileLevel = pstMainStreamParam->ProfileLevel;
    stMainStreamParam.govLenght = pstMainStreamParam->govLenght;
    stMainStreamParam.UseVideoTypePlus = pstMainStreamParam->UseVideoTypePlus;
    stMainStreamParam.ETRSwitch = pstMainStreamParam->ETRSwitch;

    for (int i = 0; i < 8; i++)
    {
        stMainStreamParam.RoiParam[i].RoiIndex = pstMainStreamParam->RoiParam[i].RoiIndex;
        stMainStreamParam.RoiParam[i].RoiSwitch = pstMainStreamParam->RoiParam[i].RoiSwitch;
        stMainStreamParam.RoiParam[i].IsAbsQp = pstMainStreamParam->RoiParam[i].IsAbsQp;
        stMainStreamParam.RoiParam[i].ROILevel = pstMainStreamParam->RoiParam[i].ROILevel;
        stMainStreamParam.RoiParam[i].ROIBgFrameRate = pstMainStreamParam->RoiParam[i].ROIBgFrameRate;

        stMainStreamParam.RoiParam[i].Rect.Height = pstMainStreamParam->RoiParam[i].Rect.Height;
        stMainStreamParam.RoiParam[i].Rect.Width = pstMainStreamParam->RoiParam[i].Rect.Width;
        stMainStreamParam.RoiParam[i].Rect.X = pstMainStreamParam->RoiParam[i].Rect.X;
        stMainStreamParam.RoiParam[i].Rect.Y = pstMainStreamParam->RoiParam[i].Rect.Y;
    }
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamParam, false);
}

void AlarmStreamParamConvert()
{
    const MainStreamParamOld_t *pstAlarmStreamParam = IpcParameter::Instance()->GetStructPtr<MainStreamParamOld_t>(TYPE_STREAM_ALARM_OLD);
    IpcSysJsonPara::MainStreamParam_t stAlarmStreamParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, stAlarmStreamParam);

    stAlarmStreamParam.VideoType = pstAlarmStreamParam->VideoType;
    stAlarmStreamParam.BitrateType = pstAlarmStreamParam->BitrateType;
    stAlarmStreamParam.BitrateMode = pstAlarmStreamParam->BitrateMode;
    stAlarmStreamParam.Fps = pstAlarmStreamParam->Fps;
    stAlarmStreamParam.CustomBitrate = pstAlarmStreamParam->CustomBitrate;
    stAlarmStreamParam.Bitrate = pstAlarmStreamParam->Bitrate;
    stAlarmStreamParam.Resolution = pstAlarmStreamParam->Resolution;
    stAlarmStreamParam.VideoQuality = pstAlarmStreamParam->VideoQuality;
    stAlarmStreamParam.IFrameInterval = pstAlarmStreamParam->IFrameInterval;
    stAlarmStreamParam.AudioSwitch = pstAlarmStreamParam->AudioSwitch;
    stAlarmStreamParam.Audiotype = pstAlarmStreamParam->Audiotype;
    stAlarmStreamParam.AudioBitRate = pstAlarmStreamParam->AudioBitRate;
    stAlarmStreamParam.ProfileLevel = pstAlarmStreamParam->ProfileLevel;
    stAlarmStreamParam.govLenght = pstAlarmStreamParam->govLenght;
    stAlarmStreamParam.UseVideoTypePlus = pstAlarmStreamParam->UseVideoTypePlus;
    stAlarmStreamParam.ETRSwitch = pstAlarmStreamParam->ETRSwitch;

    for (int i = 0; i < 8; i++)
    {
        stAlarmStreamParam.RoiParam[i].RoiIndex = pstAlarmStreamParam->RoiParam[i].RoiIndex;
        stAlarmStreamParam.RoiParam[i].RoiSwitch = pstAlarmStreamParam->RoiParam[i].RoiSwitch;
        stAlarmStreamParam.RoiParam[i].IsAbsQp = pstAlarmStreamParam->RoiParam[i].IsAbsQp;
        stAlarmStreamParam.RoiParam[i].ROILevel = pstAlarmStreamParam->RoiParam[i].ROILevel;
        stAlarmStreamParam.RoiParam[i].ROIBgFrameRate = pstAlarmStreamParam->RoiParam[i].ROIBgFrameRate;
        stAlarmStreamParam.RoiParam[i].Rect.Height = pstAlarmStreamParam->RoiParam[i].Rect.Height;
        stAlarmStreamParam.RoiParam[i].Rect.Width = pstAlarmStreamParam->RoiParam[i].Rect.Width;
        stAlarmStreamParam.RoiParam[i].Rect.X = pstAlarmStreamParam->RoiParam[i].Rect.X;
        stAlarmStreamParam.RoiParam[i].Rect.Y = pstAlarmStreamParam->RoiParam[i].Rect.Y;
    }
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_ALARM, stAlarmStreamParam, false);
}

void SubStreamParamConvert()
{
    const SubStreamParamOld_t *pstSubStreamParam = IpcParameter::Instance()->GetStructPtr<SubStreamParamOld_t>(TYPE_STREAM_SUB_OLD);
    IpcSysJsonPara::SubStreamParam_t stSubStreamParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStreamParam);

    stSubStreamParam.VideoType = pstSubStreamParam->VideoType;
    stSubStreamParam.BitrateType = pstSubStreamParam->BitrateType;
    stSubStreamParam.BitrateMode = pstSubStreamParam->BitrateMode;
    stSubStreamParam.Fps = pstSubStreamParam->Fps;
    stSubStreamParam.CustomBitrate = pstSubStreamParam->CustomBitrate;
    stSubStreamParam.Bitrate = pstSubStreamParam->Bitrate;
    stSubStreamParam.Resolution = pstSubStreamParam->Resolution;
    stSubStreamParam.VideoQuality = pstSubStreamParam->VideoQuality;
    stSubStreamParam.IFrameInterval = pstSubStreamParam->IFrameInterval;
    stSubStreamParam.AudioSwitch = pstSubStreamParam->AudioSwitch;
    stSubStreamParam.Audiotype = pstSubStreamParam->Audiotype;
    stSubStreamParam.AudioBitRate = pstSubStreamParam->AudioBitRate;
    stSubStreamParam.ProfileLevel = pstSubStreamParam->ProfileLevel;
    stSubStreamParam.govLenght = pstSubStreamParam->govLenght;
    stSubStreamParam.UseVideoTypePlus = pstSubStreamParam->UseVideoTypePlus;
    stSubStreamParam.VideoSwitch = pstSubStreamParam->VideoSwitch;

    for (int i = 0; i < 8; i++)
    {
        stSubStreamParam.RoiParam[i].RoiIndex = pstSubStreamParam->RoiParam[i].RoiIndex;
        stSubStreamParam.RoiParam[i].RoiSwitch = pstSubStreamParam->RoiParam[i].RoiSwitch;
        stSubStreamParam.RoiParam[i].IsAbsQp = pstSubStreamParam->RoiParam[i].IsAbsQp;
        stSubStreamParam.RoiParam[i].ROILevel = pstSubStreamParam->RoiParam[i].ROILevel;
        stSubStreamParam.RoiParam[i].ROIBgFrameRate = pstSubStreamParam->RoiParam[i].ROIBgFrameRate;
        stSubStreamParam.RoiParam[i].Rect.Height = pstSubStreamParam->RoiParam[i].Rect.Height;
        stSubStreamParam.RoiParam[i].Rect.Width = pstSubStreamParam->RoiParam[i].Rect.Width;
        stSubStreamParam.RoiParam[i].Rect.X = pstSubStreamParam->RoiParam[i].Rect.X;
        stSubStreamParam.RoiParam[i].Rect.Y = pstSubStreamParam->RoiParam[i].Rect.Y;
    }
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStreamParam, false);
}

void MobileStreamParamConvert()
{
    const MobileStreamParamOld_t *pstSubStreamParam = IpcParameter::Instance()->GetStructPtr<MobileStreamParamOld_t>(TYPE_STREAM_MOBILE_OLD);
    IpcSysJsonPara::MobileStreamParam_t stMobileStreamParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, stMobileStreamParam);

    stMobileStreamParam.VideoType = pstSubStreamParam->VideoType;
    stMobileStreamParam.BitrateType = pstSubStreamParam->BitrateType;
    stMobileStreamParam.BitrateMode = pstSubStreamParam->BitrateMode;
    stMobileStreamParam.Fps = pstSubStreamParam->Fps;
    stMobileStreamParam.CustomBitrate = pstSubStreamParam->CustomBitrate;
    stMobileStreamParam.Bitrate = pstSubStreamParam->Bitrate;
    stMobileStreamParam.Resolution = pstSubStreamParam->Resolution;
    stMobileStreamParam.VideoQuality = pstSubStreamParam->VideoQuality;
    stMobileStreamParam.IFrameInterval = pstSubStreamParam->IFrameInterval;
    stMobileStreamParam.AudioSwitch = pstSubStreamParam->AudioSwitch;
    stMobileStreamParam.Audiotype = pstSubStreamParam->Audiotype;
    stMobileStreamParam.AudioBitRate = pstSubStreamParam->AudioBitRate;
    stMobileStreamParam.ProfileLevel = pstSubStreamParam->ProfileLevel;
    stMobileStreamParam.govLenght = pstSubStreamParam->govLenght;
    stMobileStreamParam.UseVideoTypePlus = pstSubStreamParam->UseVideoTypePlus;
    stMobileStreamParam.VideoSwtich = pstSubStreamParam->VideoSwtich;

    for (int i = 0; i < 8; i++)
    {
        stMobileStreamParam.RoiParam[i].RoiIndex = pstSubStreamParam->RoiParam[i].RoiIndex;
        stMobileStreamParam.RoiParam[i].RoiSwitch = pstSubStreamParam->RoiParam[i].RoiSwitch;
        stMobileStreamParam.RoiParam[i].IsAbsQp = pstSubStreamParam->RoiParam[i].IsAbsQp;
        stMobileStreamParam.RoiParam[i].ROILevel = pstSubStreamParam->RoiParam[i].ROILevel;
        stMobileStreamParam.RoiParam[i].ROIBgFrameRate = pstSubStreamParam->RoiParam[i].ROIBgFrameRate;
        stMobileStreamParam.RoiParam[i].Rect.Height = pstSubStreamParam->RoiParam[i].Rect.Height;
        stMobileStreamParam.RoiParam[i].Rect.Width = pstSubStreamParam->RoiParam[i].Rect.Width;
        stMobileStreamParam.RoiParam[i].Rect.X = pstSubStreamParam->RoiParam[i].Rect.X;
        stMobileStreamParam.RoiParam[i].Rect.Y = pstSubStreamParam->RoiParam[i].Rect.Y;
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MOBILE, stMobileStreamParam, false);
}

void FourthStreamParamConvert()
{
    const MobileStreamParamOld_t *pstFourthStreamParam = IpcParameter::Instance()->GetStructPtr<MobileStreamParamOld_t>(TYPE_STREAM_FOURTH_OLD);
    IpcSysJsonPara::MobileStreamParam_t stFourthStreamParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, stFourthStreamParam);

    stFourthStreamParam.VideoType = pstFourthStreamParam->VideoType;
    stFourthStreamParam.BitrateType = pstFourthStreamParam->BitrateType;
    stFourthStreamParam.BitrateMode = pstFourthStreamParam->BitrateMode;
    stFourthStreamParam.Fps = pstFourthStreamParam->Fps;
    stFourthStreamParam.CustomBitrate = pstFourthStreamParam->CustomBitrate;
    stFourthStreamParam.Bitrate = pstFourthStreamParam->Bitrate;
    stFourthStreamParam.Resolution = pstFourthStreamParam->Resolution;
    stFourthStreamParam.VideoQuality = pstFourthStreamParam->VideoQuality;
    stFourthStreamParam.IFrameInterval = pstFourthStreamParam->IFrameInterval;
    stFourthStreamParam.AudioSwitch = pstFourthStreamParam->AudioSwitch;
    stFourthStreamParam.Audiotype = pstFourthStreamParam->Audiotype;
    stFourthStreamParam.AudioBitRate = pstFourthStreamParam->AudioBitRate;
    stFourthStreamParam.ProfileLevel = pstFourthStreamParam->ProfileLevel;
    stFourthStreamParam.govLenght = pstFourthStreamParam->govLenght;
    stFourthStreamParam.UseVideoTypePlus = pstFourthStreamParam->UseVideoTypePlus;
    stFourthStreamParam.VideoSwtich = pstFourthStreamParam->VideoSwtich;

    for (int i = 0; i < 8; i++)
    {
        stFourthStreamParam.RoiParam[i].RoiIndex = pstFourthStreamParam->RoiParam[i].RoiIndex;
        stFourthStreamParam.RoiParam[i].RoiSwitch = pstFourthStreamParam->RoiParam[i].RoiSwitch;
        stFourthStreamParam.RoiParam[i].IsAbsQp = pstFourthStreamParam->RoiParam[i].IsAbsQp;
        stFourthStreamParam.RoiParam[i].ROILevel = pstFourthStreamParam->RoiParam[i].ROILevel;
        stFourthStreamParam.RoiParam[i].ROIBgFrameRate = pstFourthStreamParam->RoiParam[i].ROIBgFrameRate;
        stFourthStreamParam.RoiParam[i].Rect.Height = pstFourthStreamParam->RoiParam[i].Rect.Height;
        stFourthStreamParam.RoiParam[i].Rect.Width = pstFourthStreamParam->RoiParam[i].Rect.Width;
        stFourthStreamParam.RoiParam[i].Rect.X = pstFourthStreamParam->RoiParam[i].Rect.X;
        stFourthStreamParam.RoiParam[i].Rect.Y = pstFourthStreamParam->RoiParam[i].Rect.Y;
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_FOURTH, stFourthStreamParam, false);
}

void CutAreaStreamConvert()
{
    const CutAreaStreamOld_t *pstCutAreaStream = IpcParameter::Instance()->GetStructPtr<CutAreaStreamOld_t>(TYPE_STREAM_AREA_OLD);
    IpcSysJsonPara::CutAreaStream_t stCutAreaStream;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_AREA, stCutAreaStream);

    stCutAreaStream.x = pstCutAreaStream->x;
    stCutAreaStream.y = pstCutAreaStream->y;
    stCutAreaStream.w = pstCutAreaStream->w;
    stCutAreaStream.h = pstCutAreaStream->h;
    stCutAreaStream.areaSwitch = pstCutAreaStream->areaSwitch;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_AREA, stCutAreaStream, false);
}

/***************************** system ************************************/
void SysGeneralParamConvert()
{
    const SysGeneralParamOld_t *pstSysGeneralParam = IpcParameter::Instance()->GetStructPtr<SysGeneralParamOld_t>(TYPE_SYSTEM_GENERAL_OLD);
    IpcSysJsonPara::SysGeneralParam_t stSysGeneralParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGeneralParam);

    stSysGeneralParam.LangUseFlag = pstSysGeneralParam->LangUseFlag;
    stSysGeneralParam.CurrentLang = pstSysGeneralParam->CurrentLang;
    stSysGeneralParam.VideoFormat = pstSysGeneralParam->VideoFormat;
    stSysGeneralParam.DateMode = pstSysGeneralParam->DateMode;
    stSysGeneralParam.TimeMode = pstSysGeneralParam->TimeMode;
    stSysGeneralParam.AutoMaintainSwitch = pstSysGeneralParam->AutoMaintainSwitch;
    stSysGeneralParam.MaintainPeriod1 = pstSysGeneralParam->MaintainPeriod1;
    stSysGeneralParam.MaintainPeriod2 = pstSysGeneralParam->MaintainPeriod2;
    stSysGeneralParam.Time[0] = pstSysGeneralParam->Time[0];
    stSysGeneralParam.Time[1] = pstSysGeneralParam->Time[1];
    stSysGeneralParam.P2PSwitch = pstSysGeneralParam->P2PSwitch;
    stSysGeneralParam.WatermarkSwitch = pstSysGeneralParam->WatermarkSwitch;
    stSysGeneralParam.SystremLightSwitch = pstSysGeneralParam->SystremLightSwitch;
    stSysGeneralParam.FanSwitch = pstSysGeneralParam->FanSwitch;
    stSysGeneralParam.ClientAutoLogoutTime = pstSysGeneralParam->ClientAutoLogoutTime;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGeneralParam, false);
}

void NtpParamConvert()
{
    const NtpParamOld_t *pstNtpParam = IpcParameter::Instance()->GetStructPtr<NtpParamOld_t>(TYPE_SYSTEM_NTP_OLD);
    IpcSysJsonPara::NtpParam_t stNtpParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, stNtpParam);

    stNtpParam.NtpSwitch = pstNtpParam->NtpSwitch;
    stNtpParam.NtpServer = pstNtpParam->NtpServer;
    stNtpParam.NtpPort = pstNtpParam->NtpPort;
    stNtpParam.SyncPeriod = pstNtpParam->SyncPeriod;
    stNtpParam.TimeZone = pstNtpParam->TimeZone;
    stNtpParam.IsGmtCstFlag = pstNtpParam->IsGmtCstFlag;
    rs_memcpy_s(stNtpParam.NtpServAddr, sizeof(stNtpParam.NtpServAddr), pstNtpParam->NtpServAddr, sizeof(pstNtpParam->NtpServAddr));
    rs_memcpy_s(stNtpParam.UTCZoneName, sizeof(stNtpParam.UTCZoneName), pstNtpParam->UTCZoneName, sizeof(pstNtpParam->UTCZoneName));

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_NTP, stNtpParam, false);
}

void DstParamConvert()
{
    const DstParamOld_t *pstDstParam = IpcParameter::Instance()->GetStructPtr<DstParamOld_t>(TYPE_SYSTEM_DST_OLD);
    IpcSysJsonPara::DstParam_t stDstParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_DST, stDstParam);

    stDstParam.StartSecond = pstDstParam->StartSecond;
    stDstParam.EndSecond = pstDstParam->EndSecond;
    stDstParam.StartHour[0] = pstDstParam->StartHour[0];
    stDstParam.StartHour[1] = pstDstParam->StartHour[1];
    stDstParam.StartHour[2] = pstDstParam->StartHour[2];
    stDstParam.EndHour[0] = pstDstParam->EndHour[0];
    stDstParam.EndHour[1] = pstDstParam->EndHour[1];
    stDstParam.EndHour[2] = pstDstParam->EndHour[2];
    stDstParam.StartDate[0] = pstDstParam->StartDate[0];
    stDstParam.StartDate[1] = pstDstParam->StartDate[1];
    stDstParam.StartDate[2] = pstDstParam->StartDate[2];
    stDstParam.EndDate[0] = pstDstParam->EndDate[0];
    stDstParam.EndDate[1] = pstDstParam->EndDate[1];
    stDstParam.EndDate[2] = pstDstParam->EndDate[2];
    stDstParam.StartMonth = pstDstParam->StartMonth;
    stDstParam.EndMonth = pstDstParam->EndMonth;
    stDstParam.StartWeek = pstDstParam->StartWeek;
    stDstParam.EndWeek = pstDstParam->EndWeek;
    stDstParam.StartWeekDay = pstDstParam->StartWeekDay;
    stDstParam.EndWeekDay = pstDstParam->EndWeekDay;
    stDstParam.DstSwitch = pstDstParam->DstSwitch;
    stDstParam.DstMode = pstDstParam->DstMode;
    stDstParam.HaveDstTime = pstDstParam->HaveDstTime;
    stDstParam.OffSet = pstDstParam->OffSet;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_DST, stDstParam, false);
}

void CameraParamConvert()
{
    const CameraParamOld_t *pstCameraParam = IpcParameter::Instance()->GetStructPtr<CameraParamOld_t>(TYPE_SYSTEM_CAMERA_OLD);
	const PreviewCtrlOld_t *pstPreviewCtrl = IpcParameter::Instance()->GetStructPtr<PreviewCtrlOld_t>(TYPE_PREVIEW_CTRL_OLD);
    IpcSysJsonPara::CameraParam_t stCameraParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCameraParam);

    stCameraParam.IRCutMode = pstCameraParam->IRCutMode;
    stCameraParam.IRCutDelay = pstCameraParam->IRCutDelay;
    stCameraParam.IRCutSensitive = pstCameraParam->IRCutSensitive;
    stCameraParam.IRFuncType = pstCameraParam->IRFuncType;
    stCameraParam.Mirror = pstCameraParam->Mirror;
    stCameraParam.Flip = pstCameraParam->Flip;
    stCameraParam.Rotate = pstCameraParam->Rotate;
    stCameraParam.BackLightMode = pstCameraParam->BackLightMode;
    stCameraParam.BackLightLevel = pstCameraParam->BackLightLevel;
    stCameraParam.R3dnrMode = pstCameraParam->R3dnrMode;
    stCameraParam.R3dnrThreshTarget = pstCameraParam->R3dnrThreshTarget;
    stCameraParam.DefogMode = 0;
    stCameraParam.DefogStrength = pstCameraParam->DefogStrength;
    stCameraParam.DwdrMode = pstCameraParam->DwdrMode;
    stCameraParam.DwdrStrength = pstCameraParam->DwdrStrength;
    stCameraParam.GainControlMode = pstCameraParam->GainControlMode;
    stCameraParam.WBMode = pstCameraParam->WBMode;
    stCameraParam.Rgain = pstCameraParam->Rgain;
    stCameraParam.Ggain = pstCameraParam->Ggain;
    stCameraParam.Bgain = pstCameraParam->Bgain;
    stCameraParam.ShutterMode = pstCameraParam->ShutterMode;
    stCameraParam.ShutterSpeed = pstCameraParam->ShutterSpeed;
    stCameraParam.FlickerCtrl = pstCameraParam->FlickerCtrl;
    stCameraParam.IRISEnable = pstCameraParam->IRISEnable;
    stCameraParam.AutoFocusSwitch = pstCameraParam->AutoFocusSwitch;
    stCameraParam.LEDEnable = pstCameraParam->LEDEnable;
    stCameraParam.BackLightZone = pstCameraParam->BackLightZone;
    stCameraParam.BackLightSwitch = pstCameraParam->BackLightSwitch;
    stCameraParam.NewParamUsedCheck = pstCameraParam->NewParamUsedCheck;
    stCameraParam.IRLEDStrength = pstCameraParam->IRLEDStrength;
    stCameraParam.StartTime.Hour = pstCameraParam->StartTime.Hour;
    stCameraParam.StartTime.Minute = pstCameraParam->StartTime.Minute;
    stCameraParam.StartTime.Second = pstCameraParam->StartTime.Second;
    stCameraParam.EndTime.Hour = pstCameraParam->EndTime.Hour;
    stCameraParam.EndTime.Minute = pstCameraParam->EndTime.Minute;
    stCameraParam.EndTime.Second = pstCameraParam->EndTime.Second;
    stCameraParam.CameraParamMode = pstCameraParam->CameraParamMode;
    stCameraParam.AntiShakeEnable = pstCameraParam->AntiShakeEnable;
    stCameraParam.AntiShakeLevel = pstCameraParam->AntiShakeLevel;
    stCameraParam.HLCSwitch = pstCameraParam->HLCSwitch;
    stCameraParam.HLCStrength = pstCameraParam->HLCStrength;
    stCameraParam.IRLEDStrengthEx = pstCameraParam->IRLEDStrengthEx;
    stCameraParam.ShutterSpeedMax = pstCameraParam->ShutterSpeedMax;
    stCameraParam.ShutterSpeedMin = pstCameraParam->ShutterSpeedMin;
    stCameraParam.IrisValue = pstCameraParam->IrisValue;
    stCameraParam.IrisMax = pstCameraParam->IrisMax;
    stCameraParam.IrisMin = pstCameraParam->IrisMin;
    stCameraParam.ImageSetting = pstCameraParam->ImageSetting;
    stCameraParam.WhiteLight = pstCameraParam->WhiteLight;
    stCameraParam.ImageSensitivity = pstCameraParam->ImageSensitivity;
    stCameraParam.WarmLightLevel = pstCameraParam->WarmLightLevel;
	stCameraParam.fiewangle_enable = pstPreviewCtrl->fiewangle_enable;
	stCameraParam.fiewangle_level = pstPreviewCtrl->fiewangle_level;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCameraParam, false);
}

void CameraParamNightConvert()
{
    const CameraParamOld_t *pstCameraParam = IpcParameter::Instance()->GetStructPtr<CameraParamOld_t>(TYPE_SYSTEM_CAMERA_NIGHT_OLD);
    IpcSysJsonPara::CameraParam_t stCameraParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, stCameraParam);

    stCameraParam.IRCutMode = pstCameraParam->IRCutMode;
    stCameraParam.IRCutDelay = pstCameraParam->IRCutDelay;
    stCameraParam.IRCutSensitive = pstCameraParam->IRCutSensitive;
    stCameraParam.IRFuncType = pstCameraParam->IRFuncType;
    stCameraParam.Mirror = pstCameraParam->Mirror;
    stCameraParam.Flip = pstCameraParam->Flip;
    stCameraParam.Rotate = pstCameraParam->Rotate;
    stCameraParam.BackLightMode = pstCameraParam->BackLightMode;
    stCameraParam.BackLightLevel = pstCameraParam->BackLightLevel;
    stCameraParam.R3dnrMode = pstCameraParam->R3dnrMode;
    stCameraParam.R3dnrThreshTarget = pstCameraParam->R3dnrThreshTarget;
    stCameraParam.DefogMode = 0;//pstCameraParam->DefogMode;
    stCameraParam.DefogStrength = pstCameraParam->DefogStrength;
    stCameraParam.DwdrMode = pstCameraParam->DwdrMode;
    stCameraParam.DwdrStrength = pstCameraParam->DwdrStrength;
    stCameraParam.GainControlMode = pstCameraParam->GainControlMode;
    stCameraParam.WBMode = pstCameraParam->WBMode;
    stCameraParam.Rgain = pstCameraParam->Rgain;
    stCameraParam.Ggain = pstCameraParam->Ggain;
    stCameraParam.Bgain = pstCameraParam->Bgain;
    stCameraParam.ShutterMode = pstCameraParam->ShutterMode;
    stCameraParam.ShutterSpeed = pstCameraParam->ShutterSpeed;
    stCameraParam.FlickerCtrl = pstCameraParam->FlickerCtrl;
    stCameraParam.IRISEnable = pstCameraParam->IRISEnable;
    stCameraParam.AutoFocusSwitch = pstCameraParam->AutoFocusSwitch;
    stCameraParam.LEDEnable = pstCameraParam->LEDEnable;
    stCameraParam.BackLightZone = pstCameraParam->BackLightZone;
    stCameraParam.BackLightSwitch = pstCameraParam->BackLightSwitch;
    stCameraParam.NewParamUsedCheck = pstCameraParam->NewParamUsedCheck;
    stCameraParam.IRLEDStrength = pstCameraParam->IRLEDStrength;
    stCameraParam.StartTime.Hour = pstCameraParam->StartTime.Hour;
    stCameraParam.StartTime.Minute = pstCameraParam->StartTime.Minute;
    stCameraParam.StartTime.Second = pstCameraParam->StartTime.Second;
    stCameraParam.EndTime.Hour = pstCameraParam->EndTime.Hour;
    stCameraParam.EndTime.Minute = pstCameraParam->EndTime.Minute;
    stCameraParam.EndTime.Second = pstCameraParam->EndTime.Second;
    stCameraParam.CameraParamMode = pstCameraParam->CameraParamMode;
    stCameraParam.AntiShakeEnable = pstCameraParam->AntiShakeEnable;
    stCameraParam.AntiShakeLevel = pstCameraParam->AntiShakeLevel;
    stCameraParam.HLCSwitch = pstCameraParam->HLCSwitch;
    stCameraParam.HLCStrength = pstCameraParam->HLCStrength;
    stCameraParam.IRLEDStrengthEx = pstCameraParam->IRLEDStrengthEx;
    stCameraParam.ShutterSpeedMax = pstCameraParam->ShutterSpeedMax;
    stCameraParam.ShutterSpeedMin = pstCameraParam->ShutterSpeedMin;
    stCameraParam.IrisValue = pstCameraParam->IrisValue;
    stCameraParam.IrisMax = pstCameraParam->IrisMax;
    stCameraParam.IrisMin = pstCameraParam->IrisMin;
    stCameraParam.ImageSetting = pstCameraParam->ImageSetting;
    stCameraParam.WhiteLight = pstCameraParam->WhiteLight;
    stCameraParam.ImageSensitivity = pstCameraParam->ImageSensitivity;
    stCameraParam.WarmLightLevel = pstCameraParam->WarmLightLevel;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, stCameraParam, false);
}

void UserParamConvert()
{
    const UserParamOld_t *pstUserParam = IpcParameter::Instance()->GetStructPtr<UserParamOld_t>(TYPE_SYSTEM_USER_OLD);
    const UserParamExOld_t *pstUserParamEx = IpcParameter::Instance()->GetStructPtr<UserParamExOld_t>(TYPE_SYSTEM_USER_EX_OLD);

    IpcSysJsonPara::UserParam_t stUserParam[MAX_USER_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam);

    for (int n = 0; n < MAX_USER_NUM; n++)
    {
        stUserParam[n].UserSetRight = pstUserParam[n].UserSetRight;
        stUserParam[n].PreviewChannel = pstUserParam[n].PreviewChannel;
        stUserParam[n].PlayBackChannel = pstUserParam[n].PlayBackChannel;
        stUserParam[n].BackupChannel = pstUserParam[n].BackupChannel;
        stUserParam[n].UserPlayBack = pstUserParam[n].UserPlayBack;
        stUserParam[n].UserBackup = pstUserParam[n].UserBackup;
        stUserParam[n].UserPreview = pstUserParam[n].UserPreview;
        stUserParam[n].UserSwitch = pstUserParam[n].UserSwitch;
        stUserParam[n].PwdSwitch = pstUserParam[n].PwdSwitch;
        stUserParam[n].IsLive = pstUserParam[n].IsLive;
        stUserParam[n].FirstLoginFlag = pstUserParam[n].FirstLoginFlag;
        stUserParam[n].RtspRight = pstUserParamEx[n].RtspRight;
        stUserParam[n].OnvifRight = pstUserParamEx[n].OnvifRight;

        stUserParam[n].stLastModifyPasswd.day = pstUserParamEx[n].stLastModifyPasswd.day;
        stUserParam[n].stLastModifyPasswd.hour = pstUserParamEx[n].stLastModifyPasswd.hour;
        stUserParam[n].stLastModifyPasswd.minute = pstUserParamEx[n].stLastModifyPasswd.minute;
        stUserParam[n].stLastModifyPasswd.month = pstUserParamEx[n].stLastModifyPasswd.month;
        stUserParam[n].stLastModifyPasswd.second = pstUserParamEx[n].stLastModifyPasswd.second;
        stUserParam[n].stLastModifyPasswd.week = pstUserParamEx[n].stLastModifyPasswd.week;
        stUserParam[n].stLastModifyPasswd.year = pstUserParamEx[n].stLastModifyPasswd.year;

        rs_memcpy_s(stUserParam[n].UserName, sizeof(stUserParam[n].UserName), pstUserParam[n].UserName, sizeof(pstUserParam[n].UserName));
        rs_memcpy_s(stUserParam[n].Password, sizeof(stUserParam[n].Password), pstUserParam[n].Password, sizeof(pstUserParam[n].Password));
        rs_memcpy_s(stUserParam[n].PwdConfirm, sizeof(stUserParam[n].PwdConfirm), pstUserParam[n].PwdConfirm, sizeof(pstUserParam[n].PwdConfirm));
    }

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_USER, stUserParam, false);
}

#ifdef _SUPPORT_URMETFOCUS_
void AutoFocusInfoConvert()
{
    const AUTO_FOCUS_INFO_OLD_T *pstAutoFocusParam = IpcParameter::Instance()->GetStructPtr<AUTO_FOCUS_INFO_OLD_T>(TYPE_AUTOFOCUS_INFO_OLD);

    IpcSysJsonPara::AUTO_FOCUS_INFO_T stAutoFocusParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_AUTOFOCUS_INFO, stAutoFocusParam);

    stAutoFocusParam.channel = pstAutoFocusParam->channel;
    stAutoFocusParam.AFMode = pstAutoFocusParam->AFMode;
    stAutoFocusParam.PowerMode = pstAutoFocusParam->PowerMode;
    stAutoFocusParam.TDNAFSwitch = pstAutoFocusParam->TDNAFSwitch;
    stAutoFocusParam.LensInitSwitch = pstAutoFocusParam->LensInitSwitch;
    stAutoFocusParam.ZoomPos = pstAutoFocusParam->ZoomPos;
    stAutoFocusParam.FocusPos = pstAutoFocusParam->FocusPos;
    stAutoFocusParam.ZoomStep = pstAutoFocusParam->ZoomStep;
    stAutoFocusParam.FocusStep = pstAutoFocusParam->FocusStep;
    stAutoFocusParam.ZoomFocusShift = pstAutoFocusParam->ZoomFocusShift;
    stAutoFocusParam.UrmetZoomPos = pstAutoFocusParam->UrmetZoomPos;
    stAutoFocusParam.bResetFlag = pstAutoFocusParam->bResetFlag;
    stAutoFocusParam.UrmetWIDEModeFlag = pstAutoFocusParam->UrmetWIDEModeFlag;
    stAutoFocusParam.CalibShiftPostion = pstAutoFocusParam->CalibShiftPostion;
    stAutoFocusParam.NewZoomFocusShift = pstAutoFocusParam->NewZoomFocusShift;
    stAutoFocusParam.UrmetSaveFlag = pstAutoFocusParam->UrmetSaveFlag;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_AUTOFOCUS_INFO, stAutoFocusParam, false);
}
#else
void AutoFocusInfoConvert()
{
    const AUTO_FOCUS_INFO_OLD_T *pstAutoFocusParam = IpcParameter::Instance()->GetStructPtr<AUTO_FOCUS_INFO_OLD_T>(TYPE_AUTOFOCUS_INFO_OLD);

    IpcSysJsonPara::AUTO_FOCUS_INFO_T stAutoFocusParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_AUTOFOCUS_INFO, stAutoFocusParam);

    stAutoFocusParam.channel = pstAutoFocusParam->channel;
    stAutoFocusParam.AFMode = pstAutoFocusParam->AFMode;
    stAutoFocusParam.PowerMode = pstAutoFocusParam->PowerMode;
    stAutoFocusParam.TDNAFSwitch = pstAutoFocusParam->TDNAFSwitch;
    stAutoFocusParam.LensInitSwitch = pstAutoFocusParam->LensInitSwitch;
    stAutoFocusParam.ZoomPos = pstAutoFocusParam->ZoomPos;
    stAutoFocusParam.FocusPos = pstAutoFocusParam->FocusPos;
    stAutoFocusParam.ZoomStep = pstAutoFocusParam->ZoomStep;
    stAutoFocusParam.FocusStep = pstAutoFocusParam->FocusStep;
    stAutoFocusParam.ZoomFocusShift = pstAutoFocusParam->ZoomFocusShift;
    stAutoFocusParam.bResetFlag = pstAutoFocusParam->bResetFlag;
    stAutoFocusParam.PosiModeSaveFlag = pstAutoFocusParam->PosiModeSaveFlag;
    stAutoFocusParam.PosiModeZoomPos = pstAutoFocusParam->PosiModeZoomPos;
    stAutoFocusParam.CalibShiftPostion = pstAutoFocusParam->CalibShiftPostion;
    stAutoFocusParam.NewZoomFocusShift = pstAutoFocusParam->NewZoomFocusShift;

    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_AUTOFOCUS_INFO, stAutoFocusParam, false);
}
#endif

/********* stream ************/
void StreamAreaParamConvert()
{
    MainStreamParamConvert();
    AlarmStreamParamConvert();
    SubStreamParamConvert();
    MobileStreamParamConvert();
    FourthStreamParamConvert();
    CutAreaStreamConvert();
}
/********* system ************/
void SystemAreaParamConvert()
{
    SysGeneralParamConvert();
    NtpParamConvert();
    DstParamConvert();
    CameraParamConvert();
    CameraParamNightConvert();
    UserParamConvert();
    AutoFocusInfoConvert();
}

/********* schedule ************/
void ScheduleAreaParamConvert()
{
    for (unsigned int i = JST_REC_NORMAL_OLD; i < JST_MAX_OLD; i++)
    {
        if (pIpcJParmManage().chkSchTypeIsSupport(i) && IpcParameter::Instance()->chkSupportsch(i))
        {
            RS_U8 u8ScheduleValue[8][48] = {0};
            IpcParameter::Instance()->GetScheduleParameter((JsonScheduleTypeOld)i, u8ScheduleValue);
            for(int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
            {
                pIpcJParmManage().SetScheduleParameter(i, u8ScheduleValue, s32Chn);
            }
        }
    }
}


void ParamOldToNew()
{
	
	std::vector<unsigned int> vDefaultSchType;
	for(int i = IpcSysJsonPara::TYPE_SCHEDULE_IMAGE; i <IpcSysJsonPara::TYPE_SCHEDULE_MAX;i++)
	{
		 pIpcJParmManage().GetDefaultScheduleVec((IpcSysJsonPara::DefaultScheduleType)i, vDefaultSchType);
           
	}
	 
    if (!vDefaultSchType.empty())
    {
        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
            pIpcJParmManage().DefaultScheduleParameter(vDefaultSchType, s32Chn);
        }
    }

    IpcSysJsonPara::PDFDCCParam_t stFDParam[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFDParam);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stFDParam[chn].Sensitive = 60;
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FD, stFDParam, false);
    }
    #if defined(_SUPPORT_DSENSOR_)
    IpcSysJsonPara::CameraParam_t stCameraParam[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCameraParam);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stCameraParam[chn].Mirror = 0;
        stCameraParam[chn].Flip = 0;
        stCameraParam[chn].Rotate = 0;
    }
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCameraParam, false);
    #endif

    IpcSysJsonPara::CameraParam_t stCameraDayParam[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCameraDayParam);
    IpcSysJsonPara::CameraParam_t stCameraNightParam[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, stCameraNightParam);
    for (int chn = 0; chn < GetMaxChnNum(); chn++)
    {
        stCameraDayParam[chn].DefogMode = 0;
        stCameraNightParam[chn].DefogMode = 0;
    }
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCameraDayParam, false);
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, stCameraNightParam, false);

	IpcSysJsonPara::SysGeneralParam_t stSysGenParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGenParam);
	stSysGenParam.AutoMaintainSwitch = SWITCH_OFF;
	stSysGenParam.MaintainPeriod1 = 7;
	stSysGenParam.MaintainPeriod2 = 0;
	stSysGenParam.Time[0] = 0;
    stSysGenParam.Time[1] = 0;
	SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_GENERAL, stSysGenParam, false);

    IpcSysJsonPara::NEW_IEEE8021XParam_t stIeee8021xParam;
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_IEEE8021X, stIeee8021xParam);
    if(stIeee8021xParam.auth_methods == 2)
    {
        stIeee8021xParam.auth_methods = 0;
    }
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_IEEE8021X, stIeee8021xParam, false);
}


void ParamOldToNew_Cloud1_1()
{
    IpcSysJsonPara::CameraParam_t stCameraParam[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCameraParam);
    IpcSysJsonPara::CameraParam_t stCameraNightParam[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, stCameraNightParam);
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        stCameraParam[chn].DefogMode = 0;
        stCameraNightParam[chn].DefogMode = 0;
    }
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCameraParam, false);
    SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA_NIGHT, stCameraNightParam, false);
}


/**
 
 *
 * @details
 
 *   - _resolutio_e: 80            81            82            83            84            85            86
 *   -          824: RES_1024_288  RES_1536_432  RES_2048_576  RES_3072_864  RES_3840_1080 RES_4096_1152 RES_4512_2512
 *   -         C1.2: RES_4512_2512 RES_1024_288  RES_1536_432  RES_2048_576  RES_3072_864  RES_3840_1080 RES_4096_1152
 
 */
void PreValidateParamOldToNew()
{
    IpcSysJsonPara::MainStreamParam_t stMainStreamParam[MAX_CHN_NUM], stMainStreamParamBp[MAX_CHN_NUM];
    IpcSysJsonPara::SubStreamParam_t stSubStreamParam[MAX_CHN_NUM], stSubStreamParamBp[MAX_CHN_NUM];
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamParam);
    rs_memcpy_s(stMainStreamParamBp, sizeof(stMainStreamParamBp), stMainStreamParam, sizeof(stMainStreamParam));
    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStreamParam);
    rs_memcpy_s(stSubStreamParamBp, sizeof(stSubStreamParamBp), stSubStreamParam, sizeof(stSubStreamParam));
    for (int chn = 0; chn < MAX_CHN_NUM; chn++)
    {
        RS_U8 u8main_resolution = stMainStreamParam[chn].Resolution;
        RS_U8 u8sub_resolution = stSubStreamParam[chn].Resolution;
        if(u8main_resolution >= RES_4512_2512 && u8main_resolution <= RES_4096_1152)
        {
            stMainStreamParam[chn].Resolution = RES_4512_2512 + (u8main_resolution - RES_4512_2512 + 1) % 7;
        }
        if(u8sub_resolution >= RES_4512_2512 && u8sub_resolution <= RES_4096_1152)
        {
            stSubStreamParam[chn].Resolution = RES_4512_2512 + (u8sub_resolution - RES_4512_2512 + 1) % 7;
        }
    }
    if (memcmp(stMainStreamParam, stMainStreamParamBp, sizeof(stMainStreamParam)))
    {
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_MAIN, stMainStreamParam, false);
    }
    if (memcmp(stSubStreamParam, stSubStreamParamBp, sizeof(stSubStreamParam)))
    {
        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_STREAM_SUB, stSubStreamParam, false);
    }
    DEBUG("Parameter correction completed");
}
