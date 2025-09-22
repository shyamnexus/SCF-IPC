#ifndef __ALARMMANAGE_H__
#define __ALARMMANAGE_H__

#include "commondef.h"
#include <map>
#include <thread>

 

class AlarmBase
{
public:
    
    enum AlarmStage_E
    {
        ALARM_START_STAGE_E,    
        ALARM_CONTINUE_STAGE_E, 
        ALARM_STOP_STAGE_E,     
        ALARM_END_STAGE_E,      

        MAX_STAGE_E,
    };

    
    enum AlarmState_E
    {
        ALARM_START_STATE_E,   
        ALARM_STOP_STATE_E,    
        ALARM_RELEASE_STATE_E, 
    };

    AlarmBase(unsigned char u8Seq, std::string sSeqName,
              AlarmType_E eMainType, std::string sMainTypeName, unsigned int u32SubType,
              bool bStopInstantlyEnd, bool bAutoStop, INT_STATUS_TYPE_E eIntType);
    ~AlarmBase();

    virtual unsigned int GetSubType()
    {
        return m_u32SubType;
    }

    virtual AlarmStage_E GetStage()
    {
        return m_eStage;
    }

    virtual void UpdateState(AlarmState_E eNewState)
    {
        m_eState = eNewState;
    }

    virtual void UpdateState(AlarmState_E eNewState, unsigned int u32NewSubType);
    virtual void ChangeStage(AlarmStage_E eNewStage);

    
    virtual void ProcessAlarmStart();
    virtual void ProcessAlarmContinue();
    virtual void ProcessAlarmStop();
    virtual void ProcessAlarmEnd();

    
    virtual void LinkLog() {}
    virtual void LinkRtspAlarm() {}
    virtual void LinkOnvifAlarm() {}
    virtual void LinkAlarmList() {}
    virtual void LinkRsCloudMsgPush() {}
    virtual void LinkRsCloudScene() {}
    virtual void LinkDomePtz() {}
    virtual void LinkEmail() {}
    virtual void LinkFtp() {}
    virtual void LinkDropbox() {}
    virtual void LinkEnforcerLight() {}
    virtual void LinkSiren() {}
    virtual void LinkAlarmLight() {}
    virtual void LinkAlarmOut() {}
    virtual void LinkRecord() {}
    virtual void LinkRecordAlarmList() {}

protected:
    unsigned char m_u8Seq{};                    
    std::string m_sSeqName{};                   
    AlarmState_E m_eState{};                    
    AlarmStage_E m_eStage{};                    
    AlarmType_E m_eMainType{};                  
    std::string m_sMainTypeName{};              
    unsigned int m_u32SubType{};                
    unsigned long long m_u64NextProcMsec{};     
    unsigned long long m_u64NextIntervalMsec{}; 
    bool m_bStopInstantlyEnd{};                 
    bool m_bAutoStop{};                         
    INT_STATUS_TYPE_E m_eIntType{INT_STAT_MAX}; 
};

 

class AlarmNormalRecord : public AlarmBase
{
public:
    AlarmNormalRecord(unsigned char u8AlarmSeq)
        : AlarmBase(u8AlarmSeq, "CH" + std::to_string(u8AlarmSeq + 1),
                    ALARM_NORMAL_RECORD, "Alarm_Normal_Record", 0,
                    true, false, INT_STAT_MAX)
    {
    }

    virtual void ProcessAlarmStart();
    virtual void ProcessAlarmContinue() {}
    virtual void ProcessAlarmStop() {}
    virtual void ProcessAlarmEnd();

    virtual void LinkRecord();
    virtual void LinkRecordAlarmList();
};

class AlarmHdd : public AlarmBase
{
public:
    AlarmHdd();

    virtual void UpdateState(AlarmState_E eNewState, unsigned int u32NewSubType);

    virtual void ProcessAlarmStart();
    virtual void ProcessAlarmContinue() {}
    virtual void ProcessAlarmStop() {}
    virtual void ProcessAlarmEnd();

private:
    void HddAlarmLinkAlarmList(bool bRegularAlarm, bool bLinkState);
};

class AlarmNetworkBreak : public AlarmBase
{
public:
    AlarmNetworkBreak();

    virtual void ProcessAlarmEnd();

    virtual void LinkLog();
    virtual void LinkRecord();
};

class AlarmInput : public AlarmBase
{
public:
    AlarmInput(unsigned char u8AlarmSeq)
        : AlarmBase(u8AlarmSeq, "Local<-" + std::to_string(u8AlarmSeq + 1),
                    ALARM_IO, "Alarm_Input", 0,
                    true, false, INT_STAT_MAX)
    {
    }

    virtual void LinkLog();
    virtual void LinkRtspAlarm();
    virtual void LinkOnvifAlarm();
    virtual void LinkAlarmList();
    virtual void LinkRsCloudMsgPush();
    virtual void LinkRsCloudScene();
    virtual void LinkEmail();
    virtual void LinkFtp();
    virtual void LinkDropbox();
    virtual void LinkEnforcerLight();
    virtual void LinkSiren();
    virtual void LinkAlarmLight();
    virtual void LinkAlarmOut();
    virtual void LinkRecord();
    virtual void LinkRecordAlarmList();
};

class AlarmIntManage : public AlarmBase
{
public:
    AlarmIntManage(unsigned char u8AlarmSeq, unsigned int u32SubType);

    virtual void UpdateState(AlarmState_E eNewState, unsigned int u32SubType);

    virtual void ProcessAlarmStart();
    virtual void ProcessAlarmContinue() {}
    virtual void ProcessAlarmStop() {}
    virtual void ProcessAlarmEnd();

    virtual void LinkRecordAlarmList();

private:
    void IntAlarmLinkAlarmList(bool bLinkState, unsigned int u32SmartType);

    std::map<unsigned int, bool> m_mapSmartState{};                      
    std::map<unsigned int, unsigned long long> m_mapSmartIntervalMsec{}; 
    unsigned int m_u32ProcessedSmart{};                                  
};

class AlarmMotion : public AlarmBase
{
public:
    AlarmMotion(unsigned char u8AlarmSeq, unsigned int u32SubType)
        : AlarmBase(u8AlarmSeq, "CH" + std::to_string(u8AlarmSeq + 1),
                    ALARM_MOTION, "Alarm_Motion", u32SubType,
                    false, false, INT_STAT_MAX)
    {
    }

    virtual void LinkLog();
    virtual void LinkRtspAlarm();
    virtual void LinkOnvifAlarm();
    virtual void LinkAlarmList();
    virtual void LinkRsCloudMsgPush();
    virtual void LinkRsCloudScene();
    virtual void LinkDomePtz();
    virtual void LinkEmail();
    virtual void LinkFtp();
    virtual void LinkDropbox();
    virtual void LinkEnforcerLight();
    virtual void LinkSiren();
    virtual void LinkAlarmLight();
    virtual void LinkAlarmOut();
    virtual void LinkRecord();
    virtual void LinkRecordAlarmList();
};

class AlarmFD : public AlarmBase
{
public:
    AlarmFD(unsigned char u8AlarmSeq)
        : AlarmBase(u8AlarmSeq, "CH" + std::to_string(u8AlarmSeq + 1),
                    ALARM_FD, "Alarm_FD", 0,
                    false, false, INT_STAT_FD)
    {
    }

    virtual void LinkLog();
    virtual void LinkRtspAlarm();
    virtual void LinkOnvifAlarm();
    virtual void LinkRsCloudMsgPush();
    virtual void LinkRsCloudScene();
    virtual void LinkDomePtz();
    virtual void LinkEmail();
    virtual void LinkFtp();
    virtual void LinkDropbox();
    virtual void LinkEnforcerLight();
    virtual void LinkSiren();
    virtual void LinkAlarmLight();
    virtual void LinkAlarmOut();
    virtual void LinkRecord();
};

class AlarmFaceAttribute : public AlarmBase
{
public:
    AlarmFaceAttribute(unsigned char u8AlarmSeq)
        : AlarmBase(u8AlarmSeq, "CH" + std::to_string(u8AlarmSeq + 1),
                    ALARM_FD_ATRRIBUTE, "Alarm_Face_Attribute", 0,
                    false, false, INT_STAT_AD)
    {
    }

    virtual void LinkRtspAlarm();
    virtual void LinkOnvifAlarm();
    virtual void LinkEmail();
    virtual void LinkFtp();
    virtual void LinkDropbox();
    virtual void LinkEnforcerLight();
    virtual void LinkSiren();
    virtual void LinkAlarmLight();
    virtual void LinkAlarmOut();
    virtual void LinkRecord();
};

class AlarmPD : public AlarmBase
{
public:
    AlarmPD(unsigned char u8AlarmSeq, unsigned int u32SubType)
        : AlarmBase(u8AlarmSeq, "CH" + std::to_string(u8AlarmSeq + 1),
                    ALARM_PD, "Alarm_PD", u32SubType,
                    false, false, INT_STAT_PD)
    {
    }

    virtual void LinkLog();
    virtual void LinkRtspAlarm();
    virtual void LinkOnvifAlarm();
    virtual void LinkRsCloudMsgPush();
    virtual void LinkRsCloudScene();
    virtual void LinkDomePtz();
    virtual void LinkEmail();
    virtual void LinkFtp();
    virtual void LinkDropbox();
    virtual void LinkEnforcerLight();
    virtual void LinkSiren();
    virtual void LinkAlarmLight();
    virtual void LinkAlarmOut();
    virtual void LinkRecord();
};

class AlarmMtr : public AlarmBase
{
public:
    AlarmMtr(unsigned char u8AlarmSeq, unsigned int u32SubType)
        : AlarmBase(u8AlarmSeq, "CH" + std::to_string(u8AlarmSeq + 1),
                    ALARM_MULTITYPE, "ALARM_MULTITYPE", u32SubType,
                    false, false, INT_STAT_MULTITYPE)
    {
    }

    virtual void LinkLog();
    virtual void LinkRtspAlarm();
    virtual void LinkOnvifAlarm();
    virtual void LinkRsCloudMsgPush();
    virtual void LinkRsCloudScene();
    virtual void LinkDomePtz();
    virtual void LinkEmail();
    virtual void LinkFtp();
    virtual void LinkDropbox();
    virtual void LinkEnforcerLight();
    virtual void LinkSiren();
    virtual void LinkAlarmLight();
    virtual void LinkAlarmOut();
    virtual void LinkRecord();
};

class AlarmLCD : public AlarmBase
{
public:
    AlarmLCD(unsigned char u8AlarmSeq, unsigned int u32SubType)
        : AlarmBase(u8AlarmSeq, "CH" + std::to_string(u8AlarmSeq + 1),
                    ALARM_PEALINE, "Alarm_LCD", u32SubType,
                    false, false, INT_STAT_LCD)
    {
    }

    virtual void LinkLog();
    virtual void LinkRtspAlarm();
    virtual void LinkOnvifAlarm();
    virtual void LinkRsCloudMsgPush();
    virtual void LinkRsCloudScene();
    virtual void LinkDomePtz();
    virtual void LinkEmail();
    virtual void LinkFtp();
    virtual void LinkDropbox();
    virtual void LinkEnforcerLight();
    virtual void LinkSiren();
    virtual void LinkAlarmLight();
    virtual void LinkAlarmOut();
    virtual void LinkRecord();
};

class AlarmIntrusion : public AlarmBase
{
public:
    AlarmIntrusion(unsigned char u8AlarmSeq, unsigned int u32SubType)
        : AlarmBase(u8AlarmSeq, "CH" + std::to_string(u8AlarmSeq + 1),
                    ALARM_INTRUSION, "Alarm_Intrusion", u32SubType,
                    false, false, INT_STAT_INTRUSION)
    {
    }

    virtual void LinkLog();
    virtual void LinkRtspAlarm();
    virtual void LinkOnvifAlarm();
    virtual void LinkRsCloudMsgPush();
    virtual void LinkRsCloudScene();
    virtual void LinkDomePtz();
    virtual void LinkEmail();
    virtual void LinkFtp();
    virtual void LinkDropbox();
    virtual void LinkEnforcerLight();
    virtual void LinkSiren();
    virtual void LinkAlarmLight();
    virtual void LinkAlarmOut();
    virtual void LinkRecord();
};

class AlarmRegionEntrance : public AlarmBase
{
public:
    AlarmRegionEntrance(unsigned char u8AlarmSeq, unsigned int u32SubType)
        : AlarmBase(u8AlarmSeq, "CH" + std::to_string(u8AlarmSeq + 1),
                    ALARM_REGIONENTRANCE, "Alarm_Region_Entrance", u32SubType,
                    false, false, INT_STAT_REGIONENTRANCE)
    {
    }

    virtual void LinkLog();
    virtual void LinkRtspAlarm();
    virtual void LinkOnvifAlarm();
    virtual void LinkRsCloudMsgPush();
    virtual void LinkRsCloudScene();
    virtual void LinkDomePtz();
    virtual void LinkEmail();
    virtual void LinkFtp();
    virtual void LinkDropbox();
    virtual void LinkEnforcerLight();
    virtual void LinkSiren();
    virtual void LinkAlarmLight();
    virtual void LinkAlarmOut();
    virtual void LinkRecord();
};

class AlarmRegionExiting : public AlarmBase
{
public:
    AlarmRegionExiting(unsigned char u8AlarmSeq, unsigned int u32SubType)
        : AlarmBase(u8AlarmSeq, "CH" + std::to_string(u8AlarmSeq + 1),
                    ALARM_REGIONEXITING, "Alarm_Region_Exiting", u32SubType,
                    false, false, INT_STAT_REGIONEXITING)
    {
    }

    virtual void LinkLog();
    virtual void LinkRtspAlarm();
    virtual void LinkOnvifAlarm();
    virtual void LinkRsCloudMsgPush();
    virtual void LinkRsCloudScene();
    virtual void LinkDomePtz();
    virtual void LinkEmail();
    virtual void LinkFtp();
    virtual void LinkDropbox();
    virtual void LinkEnforcerLight();
    virtual void LinkSiren();
    virtual void LinkAlarmLight();
    virtual void LinkAlarmOut();
    virtual void LinkRecord();
};

class AlarmSOD : public AlarmBase
{
public:
    AlarmSOD(unsigned char u8AlarmSeq)
        : AlarmBase(u8AlarmSeq, "CH" + std::to_string(u8AlarmSeq + 1),
                    ALARM_OSC, "Alarm_SOD", 0,
                    false, false, INT_STAT_OSC)
    {
    }

    virtual void LinkLog();
    virtual void LinkRtspAlarm();
    virtual void LinkOnvifAlarm();
    virtual void LinkRsCloudMsgPush();
    virtual void LinkRsCloudScene();
    virtual void LinkDomePtz();
    virtual void LinkEmail();
    virtual void LinkFtp();
    virtual void LinkDropbox();
    virtual void LinkEnforcerLight();
    virtual void LinkSiren();
    virtual void LinkAlarmLight();
    virtual void LinkAlarmOut();
    virtual void LinkRecord();
};

class AlarmCC : public AlarmBase
{
public:
    AlarmCC(unsigned char u8AlarmSeq)
        : AlarmBase(u8AlarmSeq, "CH" + std::to_string(u8AlarmSeq + 1),
                    ALARM_CC, "Alarm_CC", 0,
                    false, false, INT_STAT_CC)
    {
    }

    virtual void LinkLog();
    virtual void LinkRtspAlarm();
    virtual void LinkOnvifAlarm();
    virtual void LinkRsCloudMsgPush();
    virtual void LinkRsCloudScene();
    virtual void LinkDomePtz();
    virtual void LinkEmail();
    virtual void LinkFtp();
    virtual void LinkDropbox();
    virtual void LinkEnforcerLight();
    virtual void LinkSiren();
    virtual void LinkAlarmLight();
    virtual void LinkAlarmOut();
    virtual void LinkRecord();
};

class AlarmCD : public AlarmBase
{
public:
    AlarmCD(unsigned char u8AlarmSeq)
        : AlarmBase(u8AlarmSeq, "CH" + std::to_string(u8AlarmSeq + 1),
                    ALARM_CD, "Alarm_CD", 0,
                    false, false, INT_STAT_CD)
    {
    }

    virtual void LinkLog();
    virtual void LinkRtspAlarm();
    virtual void LinkOnvifAlarm();
    virtual void LinkRsCloudMsgPush();
    virtual void LinkRsCloudScene();
    virtual void LinkDomePtz();
    virtual void LinkEmail();
    virtual void LinkFtp();
    virtual void LinkDropbox();
    virtual void LinkEnforcerLight();
    virtual void LinkSiren();
    virtual void LinkAlarmLight();
    virtual void LinkAlarmOut();
    virtual void LinkRecord();
};

class AlarmQD : public AlarmBase
{
public:
    AlarmQD(unsigned char u8AlarmSeq)
        : AlarmBase(u8AlarmSeq, "CH" + std::to_string(u8AlarmSeq + 1),
                    ALARM_QD, "Alarm_QD", 0,
                    false, false, INT_STAT_QD)
    {
    }

    virtual void LinkLog();
    virtual void LinkRtspAlarm();
    virtual void LinkOnvifAlarm();
    virtual void LinkRsCloudMsgPush();
    virtual void LinkRsCloudScene();
    virtual void LinkDomePtz();
    virtual void LinkEmail();
    virtual void LinkFtp();
    virtual void LinkDropbox();
    virtual void LinkEnforcerLight();
    virtual void LinkSiren();
    virtual void LinkAlarmLight();
    virtual void LinkAlarmOut();
    virtual void LinkRecord();
};

class AlarmLPD : public AlarmBase
{
public:
    AlarmLPD(unsigned char u8AlarmSeq)
        : AlarmBase(u8AlarmSeq, "CH" + std::to_string(u8AlarmSeq + 1),
                    ALARM_LPD, "Alarm_LPD", 0,
                    false, false, INT_STAT_LPD)
    {
    }

    virtual void LinkLog();
    virtual void LinkRtspAlarm();
    virtual void LinkOnvifAlarm();
    virtual void LinkRsCloudMsgPush();
    virtual void LinkRsCloudScene();
    virtual void LinkDomePtz();
    virtual void LinkEmail();
    virtual void LinkFtp();
    virtual void LinkDropbox();
    virtual void LinkEnforcerLight();
    virtual void LinkSiren();
    virtual void LinkAlarmLight();
    virtual void LinkAlarmOut();
    virtual void LinkRecord();
};

class AlarmVideoTampering : public AlarmBase
{
public:
    AlarmVideoTampering(unsigned char u8AlarmSeq)
        : AlarmBase(u8AlarmSeq, "CH" + std::to_string(u8AlarmSeq + 1),
                    ALARM_OD, "Alarm_Video_Tampering", 0,
                    false, false, INT_STAT_MAX)
    {
    }

    virtual void LinkLog();
    virtual void LinkRtspAlarm();
    virtual void LinkOnvifAlarm();
    virtual void LinkAlarmList();
    virtual void LinkRsCloudMsgPush();
    virtual void LinkRsCloudScene();
    virtual void LinkDomePtz();
    virtual void LinkEmail();
    virtual void LinkFtp();
    virtual void LinkDropbox();
    virtual void LinkEnforcerLight();
    virtual void LinkSiren();
    virtual void LinkAlarmLight();
    virtual void LinkAlarmOut();
    virtual void LinkRecord();
    virtual void LinkRecordAlarmList();
};

class AlarmAsd : public AlarmBase
{
public:
    AlarmAsd()
        : AlarmBase(0, "Dev",
                    ALARM_SOUND_DETECTION, "Alarm_Asd", 0,
                    false, false, INT_STAT_MAX)
    {
    }

    virtual void LinkLog();
    virtual void LinkRtspAlarm();
    virtual void LinkOnvifAlarm();
    virtual void LinkAlarmList();
    virtual void LinkRsCloudMsgPush();
    virtual void LinkRsCloudScene();
    virtual void LinkEmail();
    virtual void LinkFtp();
    virtual void LinkDropbox();
    virtual void LinkAlarmOut();
    virtual void LinkRecord();
    virtual void LinkRecordAlarmList();
};

class AlarmRsd : public AlarmBase
{
public:
    AlarmRsd()
        : AlarmBase(0, "Dev",
                    ALARM_RSD, "Alarm_Rsd", 0,
                    false, false, INT_STAT_RSD)
    {
    }

    virtual void LinkLog();
    virtual void LinkRtspAlarm();
    virtual void LinkOnvifAlarm();
    virtual void LinkRsCloudMsgPush();
    virtual void LinkRsCloudScene();
    virtual void LinkDomePtz();
    virtual void LinkEmail();
    virtual void LinkFtp();
    virtual void LinkDropbox();
    virtual void LinkEnforcerLight();
    virtual void LinkSiren();
    virtual void LinkAlarmLight();
    virtual void LinkAlarmOut();
    virtual void LinkRecord();
};

class AlarmFire : public AlarmBase
{
public:
    AlarmFire()
        : AlarmBase(1, "Dev",
                    ALARM_FIREDETECTION, "Alarm_Fire", 0,
                    false, false, INT_STAT_FIREDETECTION)
    {
    }

    virtual void LinkLog();
    virtual void LinkRtspAlarm();
    virtual void LinkOnvifAlarm();
    virtual void LinkRsCloudMsgPush();
    virtual void LinkRsCloudScene();
    virtual void LinkEmail();
    virtual void LinkFtp();
    virtual void LinkDropbox();
    virtual void LinkEnforcerLight();
    virtual void LinkSiren();
    virtual void LinkAlarmLight();
    virtual void LinkAlarmOut();
    virtual void LinkRecord();
};

class AlarmMeasure : public AlarmBase
{
public:
    AlarmMeasure()
        : AlarmBase(1, "Dev",
                    ALARM_MEASURE, "Alarm_Measure", 0,
                    false, false, INT_STAT_MEASURE)
    {
    }

    virtual void LinkLog();
    virtual void LinkRtspAlarm();
    virtual void LinkOnvifAlarm();
    virtual void LinkRsCloudMsgPush();
    virtual void LinkRsCloudScene();
    virtual void LinkEmail();
    virtual void LinkFtp();
    virtual void LinkDropbox();
    virtual void LinkEnforcerLight();
    virtual void LinkSiren();
    virtual void LinkAlarmLight();
    virtual void LinkAlarmOut();
    virtual void LinkRecord();
};

class AlarmPir : public AlarmBase
{
public:
    AlarmPir(unsigned char u8AlarmSeq)
        : AlarmBase(u8AlarmSeq, "CH" + std::to_string(u8AlarmSeq + 1),
                    ALARM_MOTION_PIR, "Alarm_Pir", 0,
                    false, false, INT_STAT_MAX)
    {
    }

    virtual void LinkLog();
    virtual void LinkRtspAlarm();
    virtual void LinkOnvifAlarm();
    virtual void LinkAlarmList();
    virtual void LinkRsCloudMsgPush();
    virtual void LinkRsCloudScene();
    virtual void LinkDomePtz();
    virtual void LinkEmail();
    virtual void LinkFtp();
    virtual void LinkDropbox();
    virtual void LinkEnforcerLight();
    virtual void LinkSiren();
    virtual void LinkAlarmLight();
    virtual void LinkAlarmOut();
    virtual void LinkRecord();
    virtual void LinkRecordAlarmList();
};

 

class AlarmManage
{
public:
    static AlarmManage *Instance()
    {
        static AlarmManage obj;
        return &obj;
    }

    void Init();
    void UploadAlarm(AlarmType_E eMainType, bool bAlarmState, unsigned char u8AlarmSeq = 0, unsigned int u32SubType = 0);
    void ReleaseAlarm(AlarmType_E eMainType, unsigned char u8AlarmSeq = 0);
    unsigned int GetCurAlarmSubType(AlarmType_E eMainType, unsigned char u8AlarmSeq = 0);
    bool CheckInAlarm(AlarmType_E eMainType, unsigned char u8AlarmSeq = 0);
    void UploadIntManageAlarm(unsigned char u8AlarmSeq, AlarmBase::AlarmState_E eAlarmState, INT_STATUS_TYPE_E eSmartType);

private:
    AlarmManage();
    ~AlarmManage();

    AlarmBase *NewAlarmBase(AlarmType_E eMainType, unsigned int u32SubType, unsigned char u8AlarmSeq);
    void ManageThread();

    pthread_mutex_t m_AlarmLock;                                              
    std::map<AlarmType_E, std::map<unsigned char, AlarmBase *>> m_mapAlarm{}; 
    bool m_bThreadRun{};                                                      
    std::thread m_ManageThread;                                               
};

#endif
