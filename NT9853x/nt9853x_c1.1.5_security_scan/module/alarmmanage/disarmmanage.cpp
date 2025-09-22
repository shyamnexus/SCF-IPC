#include "disarmmanage.h"
#include "json_param_manage.h"
#include "systimemanage.h"
#include "commonfunc.h"
 static bool Check824NvrSchedule(char s8Schedule[7][48])
{
    DateTime_t stCurTime = SysTimeManage::GetSysTime();
    int week = (stCurTime.week >= 0 && stCurTime.week < 7) ? stCurTime.week : 0;
    int halfhour = stCurTime.hour * 2 + ((stCurTime.minute * 60 + stCurTime.second) > (60 * 30) ? 1 : 0);
    return (s8Schedule[week][halfhour] > 0) ? true : false;
}


void DisarmManage::Init()
{
    
    SwitchToIpcDisarm();

    DEBUG("ok");
}


void DisarmManage::SwitchToIpcDisarm()
{
    RsMuteLock::RsObjLock Lock(m_DisarmParamLock);

    const IpcSysJsonPara::AlarmDisarming_Param_t *pstDisarmParam = NULL;
    GetStructPtrM(pstDisarmParam, IpcSysJsonPara::AlarmDisarming_Param_t, IpcSysJsonPara::TYPE_ALARM_DISARMING);

    rs_memset_s(&m_stDisarmParam, sizeof(m_stDisarmParam), 0, sizeof(m_stDisarmParam));
    m_stDisarmParam.s8Mode = 0;
    m_stDisarmParam.ModeParam.stIpcDisarm.bEnable = pstDisarmParam->Enable;
    m_stDisarmParam.ModeParam.stIpcDisarm.bSiren = pstDisarmParam->Siren;
    m_stDisarmParam.ModeParam.stIpcDisarm.bAlarmLight = pstDisarmParam->AlarmLight;
    m_stDisarmParam.ModeParam.stIpcDisarm.bEnforcerLight = pstDisarmParam->EnforcerLight;
    m_stDisarmParam.ModeParam.stIpcDisarm.bMobilePush = pstDisarmParam->MobilePush;
    m_stDisarmParam.ModeParam.stIpcDisarm.bEmail = pstDisarmParam->Email;
    m_stDisarmParam.ModeParam.stIpcDisarm.s8AlarmOutBit = ((pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum > 1) &&
                                                           pstDisarmParam->AlarmOut)
                                                              ? pstDisarmParam->Alarmoutchannel
                                                              : pstDisarmParam->AlarmOut;
    m_stDisarmParam.ModeParam.stIpcDisarm.s8PrivacyModeChnBit = ((GetMaxChnNum() > 1) && pstDisarmParam->PrivacyMode)
                                                                    ? pstDisarmParam->PrivacyModechannel
                                                                    : pstDisarmParam->PrivacyMode;
}



void DisarmManage::SetDisarmParam(const DisarmParam_S &stParam)
{
    RsMuteLock::RsObjLock Lock(m_DisarmParamLock);
    rs_memcpy_s(&m_stDisarmParam, sizeof(m_stDisarmParam), &stParam, sizeof(stParam));
}



bool DisarmManage::CheckNvrDisarm()
{
    RsMuteLock::RsObjLock Lock(m_DisarmParamLock);
    return (m_stDisarmParam.s8Mode == 0) ? false : true;
}



bool DisarmManage::CheckSiren()
{
    RsMuteLock::RsObjLock Lock(m_DisarmParamLock);

    if (m_stDisarmParam.s8Mode == 0)
    {
        if (m_stDisarmParam.ModeParam.stIpcDisarm.bEnable &&
            m_stDisarmParam.ModeParam.stIpcDisarm.bSiren &&
            pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUM_DISARMING, 0))
        {
            return true;
        }
    }
    else if (m_stDisarmParam.s8Mode == 1)
    {
        if (m_stDisarmParam.ModeParam.st824NvrDisarm.bEnable &&
            m_stDisarmParam.ModeParam.st824NvrDisarm.bAlarmOut &&
            Check824NvrSchedule(m_stDisarmParam.ModeParam.st824NvrDisarm.s8Schedule))
        {
            return true;
        }
    }
    else if (m_stDisarmParam.s8Mode == 2)
    {
        if (m_stDisarmParam.ModeParam.stCloudNvrDisarm.bEnable &&
            m_stDisarmParam.ModeParam.stCloudNvrDisarm.bSiren)
        {
            return true;
        }
    }

    return false;
}



bool DisarmManage::CheckAlarmLight()
{
    RsMuteLock::RsObjLock Lock(m_DisarmParamLock);

    if (m_stDisarmParam.s8Mode == 0)
    {
        if (m_stDisarmParam.ModeParam.stIpcDisarm.bEnable &&
            m_stDisarmParam.ModeParam.stIpcDisarm.bAlarmLight &&
            pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUM_DISARMING, 0))
        {
            return true;
        }
    }
    else if (m_stDisarmParam.s8Mode == 1)
    {
        if (m_stDisarmParam.ModeParam.st824NvrDisarm.bEnable &&
            m_stDisarmParam.ModeParam.st824NvrDisarm.bAlarmOut &&
            Check824NvrSchedule(m_stDisarmParam.ModeParam.st824NvrDisarm.s8Schedule))
        {
            return true;
        }
    }
    else if (m_stDisarmParam.s8Mode == 2)
    {
        if (m_stDisarmParam.ModeParam.stCloudNvrDisarm.bEnable &&
            m_stDisarmParam.ModeParam.stCloudNvrDisarm.bAlarmLight)
        {
            return true;
        }
    }

    return false;
}



bool DisarmManage::CheckEnforcerLight()
{
    RsMuteLock::RsObjLock Lock(m_DisarmParamLock);

    if (m_stDisarmParam.s8Mode == 0)
    {
        if (m_stDisarmParam.ModeParam.stIpcDisarm.bEnable &&
            m_stDisarmParam.ModeParam.stIpcDisarm.bEnforcerLight &&
            pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUM_DISARMING, 0))
        {
            return true;
        }
    }
    else if (m_stDisarmParam.s8Mode == 1)
    {
        if (m_stDisarmParam.ModeParam.st824NvrDisarm.bEnable &&
            m_stDisarmParam.ModeParam.st824NvrDisarm.bAlarmOut &&
            Check824NvrSchedule(m_stDisarmParam.ModeParam.st824NvrDisarm.s8Schedule))
        {
            return true;
        }
    }
    else if (m_stDisarmParam.s8Mode == 2)
    {
        if (m_stDisarmParam.ModeParam.stCloudNvrDisarm.bEnable &&
            m_stDisarmParam.ModeParam.stCloudNvrDisarm.bEnforcerLight)
        {
            return true;
        }
    }

    return false;
}
 bool DisarmManage::CheckAlarmOut(char s8Index)
{
    RsMuteLock::RsObjLock Lock(m_DisarmParamLock);

    if (m_stDisarmParam.s8Mode == 0)
    {
        if (m_stDisarmParam.ModeParam.stIpcDisarm.bEnable &&
            CHK_BIT(&m_stDisarmParam.ModeParam.stIpcDisarm.s8AlarmOutBit, s8Index) &&
            pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUM_DISARMING, 0))
        {
            return true;
        }
    }
    else if (m_stDisarmParam.s8Mode == 1)
    {
        if (m_stDisarmParam.ModeParam.st824NvrDisarm.bEnable &&
            m_stDisarmParam.ModeParam.st824NvrDisarm.bAlarmOut &&
            Check824NvrSchedule(m_stDisarmParam.ModeParam.st824NvrDisarm.s8Schedule))
        {
            return true;
        }
    }
    else if (m_stDisarmParam.s8Mode == 2)
    {
        if (m_stDisarmParam.ModeParam.stCloudNvrDisarm.bEnable &&
            m_stDisarmParam.ModeParam.stCloudNvrDisarm.bAlarmOut)
        {
            return true;
        }
    }

    return false;
}



bool DisarmManage::CheckMobilePush()
{
    RsMuteLock::RsObjLock Lock(m_DisarmParamLock);

    if (m_stDisarmParam.s8Mode == 0)
    {
        if (m_stDisarmParam.ModeParam.stIpcDisarm.bEnable &&
            m_stDisarmParam.ModeParam.stIpcDisarm.bMobilePush &&
            pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUM_DISARMING, 0))
        {
            return true;
        }
    }
    else if (m_stDisarmParam.s8Mode == 1)
    {
        if (m_stDisarmParam.ModeParam.st824NvrDisarm.bEnable &&
            m_stDisarmParam.ModeParam.st824NvrDisarm.bMobilePush &&
            Check824NvrSchedule(m_stDisarmParam.ModeParam.st824NvrDisarm.s8Schedule))
        {
            return true;
        }
    }
    else if (m_stDisarmParam.s8Mode == 2)
    {
        if (m_stDisarmParam.ModeParam.stCloudNvrDisarm.bEnable &&
            m_stDisarmParam.ModeParam.stCloudNvrDisarm.bMobilePush)
        {
            return true;
        }
    }

    return false;
}



bool DisarmManage::CheckEventPush()
{
    RsMuteLock::RsObjLock Lock(m_DisarmParamLock);

    if (m_stDisarmParam.s8Mode == 1)
    {
        if (m_stDisarmParam.ModeParam.st824NvrDisarm.bEnable &&
            m_stDisarmParam.ModeParam.st824NvrDisarm.bEventPush &&
            Check824NvrSchedule(m_stDisarmParam.ModeParam.st824NvrDisarm.s8Schedule))
        {
            return true;
        }
    }

    return false;
}



bool DisarmManage::CheckEmail()
{
    RsMuteLock::RsObjLock Lock(m_DisarmParamLock);

    if (m_stDisarmParam.s8Mode == 0)
    {
        if (m_stDisarmParam.ModeParam.stIpcDisarm.bEnable &&
            m_stDisarmParam.ModeParam.stIpcDisarm.bEmail &&
            pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUM_DISARMING, 0))
        {
            return true;
        }
    }
    else if (m_stDisarmParam.s8Mode == 1)
    {
        if (m_stDisarmParam.ModeParam.st824NvrDisarm.bEnable &&
            m_stDisarmParam.ModeParam.st824NvrDisarm.bEmail &&
            Check824NvrSchedule(m_stDisarmParam.ModeParam.st824NvrDisarm.s8Schedule))
        {
            return true;
        }
    }

    return false;
}
 bool DisarmManage::CheckPrivacyMode(char s8Chn)
{
    RsMuteLock::RsObjLock Lock(m_DisarmParamLock);

    if (m_stDisarmParam.s8Mode == 0)
    {
        if (m_stDisarmParam.ModeParam.stIpcDisarm.bEnable &&
            CHK_BIT(&m_stDisarmParam.ModeParam.stIpcDisarm.s8PrivacyModeChnBit, s8Chn) &&
            pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUM_DISARMING, 0))
        {
            return true;
        }
    }

    return false;
}
