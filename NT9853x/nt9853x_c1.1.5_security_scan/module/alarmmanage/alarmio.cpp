#include "alarmio.h"
#include "json_param_manage.h"
#include "alarmmanage.h"
#ifdef _SUPPORT_INT_V3_
#include "intelligent.h"
#endif
#include "sdkcp_manage.h"
#ifdef _SUPPORT_SNAP_
#include "snapmanager.h"
#endif
#ifdef SUPPORT_RTSP_METADATA_STREAM
#include "se_metadata.h"
#endif
#ifdef _SUPPORT_NETWORK_ONVIF_
#include "onvifparamadapter.h"
#endif
#include "NewEventAlarm.h"
#include "systimemanage.h"
#include "ioalarm.h"
#include <sys/prctl.h>

AlarmIO::AlarmIO()
{
    for (int s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum; s32Index++)
    {
        pthread_mutex_init(&m_OutputInfoLock[s32Index], NULL);
    }

    m_bThreadRun = false;
}

AlarmIO::~AlarmIO()
{
    if (m_bThreadRun)
    {
        m_bThreadRun = false;
        m_ManageThread.join();
    }

    for (int s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum; s32Index++)
    {
        pthread_mutex_destroy(&m_OutputInfoLock[s32Index]);
    }
}


void AlarmIO::Init()
{
    if (pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum ||
        pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum)
    {
        m_bThreadRun = true;
        m_ManageThread = std::thread(&AlarmIO::ManageThread, this);
    }

    DEBUG("u8IOAlarmInNum = %d, u8IOAlarmOutNum = %d",
          pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum, pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum);
}
 void AlarmIO::RemoteCtrlOutput(int s32Index, bool bState, unsigned int u32WorkSec, AlarmType_E eAlarmType)
{
    pthread_mutex_lock(&m_OutputInfoLock[s32Index]);

    if (bState)
    {
        
        if (m_mapOutputInfo[s32Index].empty())
        {
            ProcessOutputOn(s32Index);
        }

        if (u32WorkSec == 0)
        {
            m_mapOutputInfo[s32Index][eAlarmType][0] = SysTimeManage::GetClockMonotonicSec() + 0x7FFFFFFF;
        }
        else
        {
            m_mapOutputInfo[s32Index][eAlarmType][0] = SysTimeManage::GetClockMonotonicSec() + u32WorkSec;
        }
    }
    else
    {
        
        if (eAlarmType == ALARM_MAX)
        {
            if (false == m_mapOutputInfo[s32Index].empty())
            {
                m_mapOutputInfo[s32Index].clear();
                ProcessOutputOff(s32Index);
            }
        }
        else
        {
            m_mapOutputInfo[s32Index][eAlarmType][0] = 0;
        }
    }

    pthread_mutex_unlock(&m_OutputInfoLock[s32Index]);
}
 bool AlarmIO::GetCurInputAlarm(int s32Index)
{
    if (s32Index == -1)
    {
        for (s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum; s32Index++)
        {
            if (m_bCurInputAlarm[s32Index])
            {
                return true;
            }
        }

        return false;
    }
    else
    {
        return m_bCurInputAlarm[s32Index];
    }
}
 bool AlarmIO::GetCurOutputState(int s32Index)
{
    bool bState = false;

    if (s32Index == -1)
    {
        for (s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum; s32Index++)
        {
            pthread_mutex_lock(&m_OutputInfoLock[s32Index]);
            bState = m_mapOutputInfo[s32Index].empty() ? false : true;
            pthread_mutex_unlock(&m_OutputInfoLock[s32Index]);

            if (bState)
            {
                break;
            }
        }
    }
    else
    {
        pthread_mutex_lock(&m_OutputInfoLock[s32Index]);
        bState = m_mapOutputInfo[s32Index].empty() ? false : true;
        pthread_mutex_unlock(&m_OutputInfoLock[s32Index]);
    }

    return bState;
}


void AlarmIO::ManageThread()
{
    prctl(PR_SET_NAME, (unsigned long)"LinkRecManageThread", 0, 0, 0);

    unsigned int u32CurSec = 0;
    bool bInputAlarm[MAX_ALARMIO_GROUPNUM]{};
    std::map<AlarmType_E, std::map<unsigned char, unsigned int>> mapOutputInfo[MAX_ALARMIO_GROUPNUM]{};

    while (1)
    {
        u32CurSec = SysTimeManage::GetClockMonotonicSec();

        const IpcSysJsonPara::IOParam_t *pstIOAlarm = NULL;
        GetStructPtrM(pstIOAlarm, IpcSysJsonPara::IOParam_t, IpcSysJsonPara::TYPE_ALARM_IO);

        
        for (int s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum; s32Index++)
        {
            if (pstIOAlarm[s32Index].AlarmSetting &&
                pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_FUN_IO, s32Index))
            {
                int s32State = -1;
                ioalarm::Instance()->CheckInputStatus(s32Index, s32State);

                if (pstIOAlarm[s32Index].IoAlarmSet == 0)
                {
                    bInputAlarm[s32Index] = s32State ? false : true;
                }
                else if (pstIOAlarm[s32Index].IoAlarmSet == 1)
                {
                    bInputAlarm[s32Index] = s32State ? true : false;
                }
            }
            else
            {
                bInputAlarm[s32Index] = false;
            }

            
            if (bInputAlarm[s32Index] != m_bCurInputAlarm[s32Index])
            {
                m_bCurInputAlarm[s32Index] = bInputAlarm[s32Index];

                AlarmManage::Instance()->UploadAlarm(ALARM_IO, bInputAlarm[s32Index], s32Index);

#ifdef _SUPPORT_INT_V3_
                const IpcSysJsonPara::LPDParam_t *pstLpdAlarm = NULL;
                GetStructPtrM(pstLpdAlarm, IpcSysJsonPara::LPDParam_t, IpcSysJsonPara::TYPE_ALARM_LPD);

                
                for (int s32Chn = 0; s32Chn < GetMaxChnNum(); s32Chn++)
                {
                    if (false == CIntelligent::Instance()->IsChnSupportIntType(s32Chn, E_INT_CONTROL_LPD))
                    {
                        continue;
                    }

                    if ((pstLpdAlarm[s32Chn].ChnSwitch == 1) && (pstLpdAlarm[s32Chn].SelectMode == 2))
                    {
                        SdkCpManage::Instance()->SetChnParam(s32Chn, IpcSysJsonPara::TYPE_ALARM_LPD, pstLpdAlarm);
                    }
                }
#endif
            }
        }

        
        for (int s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum; s32Index++)
        {
            
            pthread_mutex_lock(&m_OutputInfoLock[s32Index]);
            mapOutputInfo[s32Index] = m_mapOutputInfo[s32Index];
            pthread_mutex_unlock(&m_OutputInfoLock[s32Index]);

            
            for (auto iter_type = mapOutputInfo[s32Index].begin();
                 iter_type != mapOutputInfo[s32Index].end();
                 iter_type++)
            {
                
                for (auto iter_seq = iter_type->second.begin();
                     iter_seq != iter_type->second.end();
                     iter_seq++)
                {
                    
                    if (u32CurSec >= iter_seq->second)
                    {
                        pthread_mutex_lock(&m_OutputInfoLock[s32Index]);
                        m_mapOutputInfo[s32Index][iter_type->first].erase(iter_seq->first);
                        pthread_mutex_unlock(&m_OutputInfoLock[s32Index]);
                    }
                }

                pthread_mutex_lock(&m_OutputInfoLock[s32Index]);

                
                if (m_mapOutputInfo[s32Index][iter_type->first].empty())
                {
                    m_mapOutputInfo[s32Index].erase(iter_type->first);
                }

                
                if (m_mapOutputInfo[s32Index].empty())
                {
                    ProcessOutputOff(s32Index);
                }

                pthread_mutex_unlock(&m_OutputInfoLock[s32Index]);
            }
        }

        usleep(100000);
    }
}



void OutputLinkProcess(bool bState)
{
    // alarm list
    ALARM_INFO_S stAlarmInfo{};
    stAlarmInfo.AlarmType = IO_OUTPUT_ALARM_E;
    stAlarmInfo.AlarmTime = SysTimeManage::GetSysTime();
    stAlarmInfo.GeneralAlarm.s32Channel = 0;
    stAlarmInfo.GeneralAlarm.s32Status = bState;
    stAlarmInfo.GeneralAlarm.u32ChannelBit = (1 << 0);
    newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);

    // onvif alarm
#ifdef _SUPPORT_NETWORK_ONVIF_
    if (pIpcJParmManage().getFuncSwitch()->OnvifEnable && OnvifParamAdpter::Instance())
    {
        OnvifParamAdpter::Instance()->SendAlarmInfo(0, (ONVIF_ALARM_TYPE_E)ONVIF_ALARM_IO_OUTPUT, bState, 0);
    }
#endif

    // rtsp alarm
#ifdef SUPPORT_RTSP_METADATA_STREAM
    
    time_t sec = time(NULL);
    struct tm stAlarmTime = {};
    gmtime_r(&sec, &stAlarmTime);

    
    const IpcSysJsonPara::RtspParam_t *pstRtspParam = NULL;
    GetStructPtrM(pstRtspParam, IpcSysJsonPara::RtspParam_t, IpcSysJsonPara::TYPE_NETWORK_RTSP);
    int s32Platform = (int)pub_common::cfgMeta::platformSupport::none;
    if (pstRtspParam->MetaDataPlatform == 1)
    {
        s32Platform = (int)pub_common::cfgMeta::platformSupport::general;
    }
    else if (pstRtspParam->MetaDataPlatform == 2)
    {
        s32Platform = (int)pub_common::cfgMeta::platformSupport::milestone;
    }

    
    SnapManager::Image img;
    if (SnapManager::GetImage(img, 0, 640, 480))
    {
        SharedCArray vEncodeSnapData = AiTools::base64Encode(img.Data.data(), img.Data.size());
        pub_common::cfgMeta::alarm_write(0, (int)pub_common::cfgMeta::eventTopic::tns1_ioOuput, bState,
                                         stAlarmTime, vEncodeSnapData.data(), s32Platform);
    }
#endif
}



void AlarmIO::ProcessOutputOn(int s32Index)
{
    
    ioalarm::Instance()->ConfigOutputStatus(s32Index, 1);

    
    OutputLinkProcess(true);

    CDEBUG(DBG_COLOR_RED, "*************** Alarm output [%d] on ***************", s32Index);
}



void AlarmIO::ProcessOutputOff(int s32Index)
{
    
    ioalarm::Instance()->ConfigOutputStatus(s32Index, 0);

    
    OutputLinkProcess(false);

    CDEBUG(DBG_COLOR_GREEN, "*************** Alarm output [%u] off ***************", s32Index);
}
 void AlarmIO::LinkAlarmOut(unsigned char u8AlarmSeq, AlarmType_E eAlarmType, LinkState_E eLinkState, std::map<int, int> mapLinkIndexDelay)
{
    if (pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum)
    {
        for (int s32Index = 0; s32Index < pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum; s32Index++)
        {
            auto iter = mapLinkIndexDelay.find(s32Index);
            if (iter != mapLinkIndexDelay.end())
            {
                pthread_mutex_lock(&m_OutputInfoLock[s32Index]);

                
                if ((m_mapOutputInfo[s32Index].end() == m_mapOutputInfo[s32Index].find(eAlarmType)) ||
                    (m_mapOutputInfo[s32Index][eAlarmType].end() == m_mapOutputInfo[s32Index][eAlarmType].find(u8AlarmSeq)))
                {
                    if (eLinkState == ALARM_START_LINK_E)
                    {
                        
                        if (m_mapOutputInfo[s32Index].empty())
                        {
                            ProcessOutputOn(s32Index);
                        }

                        m_mapOutputInfo[s32Index][eAlarmType][u8AlarmSeq] = SysTimeManage::GetClockMonotonicSec() + iter->second;
                    }
                }
                else
                {
                    
                    m_mapOutputInfo[s32Index][eAlarmType][u8AlarmSeq] = SysTimeManage::GetClockMonotonicSec() + iter->second;
                }

                pthread_mutex_unlock(&m_OutputInfoLock[s32Index]);
            }
        }
    }
}
