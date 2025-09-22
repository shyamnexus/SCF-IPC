#ifdef _SUPPORT_DEVICE_PTZ_CONSUMER_

#ifndef __PTZMANAGE_H__
#define __PTZMANAGE_H__

#include "rslock.h"
#include <string>
#include <map>
#include <vector>

/****************************************************************************************************
 ****************************************************************************************************/

class PtzManage_Consumer
{
public:
    static PtzManage_Consumer *Instance() { static PtzManage_Consumer obj; return &obj; }

    bool InitPtzManage();
    bool DeInitPtzManage();
    void GetCurPosPercent(int s32PosPercent[2]);
	void GetNextPosPercent(int cmd,int s32PosPercent[2]);
	bool IsIgnoreMdAlarm() { return m_bIgnoreMdAlarm; }
    bool GetPrivacyModeWorkStatus();
    void HandlePrivacyMode();
    int AutoCalibrationHandle();
    int ControlStepTurn(const int s32Horizontal, const int s32Vertical);
    int ControlContinueTurn(const unsigned int u32TurnDir, const unsigned int u32Timeout = 0);
    int KeepWatchControl(const int s32Command, const int s32Index);
    
    enum PanoramaControlCmd_E
    {
        PANORAMA_CONTROL_START,     
        PANORAMA_CONTROL_PROCESS,   
        PANORAMA_CONTROL_END,       
        PANORAMA_RAPID_POSITIONING, 
    };

    int PanoramaHandle(PanoramaControlCmd_E eCmd, unsigned int u32Timeout, unsigned int u32Position, std::vector<char> &vImageData);

    struct ObjInfo_S
    {
        float _fObjX;
        float _fObjY;
        float _fObjWidth;
        float _fObjHeight;
    };

    void HumanTracking(const std::map<unsigned long long, ObjInfo_S> mapObjInfo);
    void StopHumanTracking();

private:
    struct PrivacyModeHandle_S
    {
    public:
        PrivacyModeHandle_S();
        ~PrivacyModeHandle_S();
        
        bool GetWorkStatus() { return _bWorkStatus; }
        void Open();
        void Close();

    private:
        bool _bWorkStatus;          
        RsMuteLock _HandleLock;     
    };
    
    struct PanoramaHandle_S
    {
    public:
        PanoramaHandle_S();
        ~PanoramaHandle_S();
        
        bool GetWorkStatus() { return _bWorkStatus; }
        void Start(const unsigned int u32Timeout);
        void End();
        void GetImageData(const unsigned int u32Timeout, const unsigned int u32Position, std::vector<char> &vImageData);
        void RapidPositioning(const unsigned int u32Position);

    private:
        void HandleTimeout();

        bool _bWorkStatus;                  
        RsMuteLock _HandleLock;             
        unsigned int _u32TimerId;           
        unsigned int _u32ReservePos;        
        unsigned int _u32LastRequestPos;    
    };

    struct AutoCalibration_S
    {
    public:
        AutoCalibration_S();
        ~AutoCalibration_S();
        
        bool GetWorkStatus() { return _bWorkStatus; }
        void Start();
        void Stop();
        
    private:
        static void *ThreadBody(void *pParam);

        bool _bWorkStatus;          
        long _ThreadId;             
        RsMuteLock _HandleLock;     
    };
    
    struct ContinuedTurn_S
    {
    public:
        enum ContinuedTurnStatus_E
        {
            CONTINUED_TURN_STOP,
            CONTINUED_TURN_UP,
            CONTINUED_TURN_DOWN,
            CONTINUED_TURN_LEFT,
            CONTINUED_TURN_RIGHT,
        };
        
        ContinuedTurn_S();
        ~ContinuedTurn_S();
        
        bool GetWorkStatus() { return (_eStatus == CONTINUED_TURN_STOP) ? false : true; }
        void Start(unsigned int u32Timeout, bool bMute, bool bSavePos, bool StopHumanTracking);
        void Stop();
        void SetStatus(ContinuedTurnStatus_E eStatus);

    private:
        static void *ContinuedTurnThread(void *pParam);
        void ContinuedTurnTimeout();

        pthread_mutex_t _StatusLock;
        pthread_cond_t _StatusCond;
        long _ThreadId;                     
        bool _bThreadRun;                   
        
        ContinuedTurnStatus_E _eStatus;     
        unsigned int _u32TimerId;           
        bool _bMute;                        
        bool _bSavePos;                     
        bool _bStopHumanTracking;           
		
		};

    struct KeepWatch_S
    {
    public:
        KeepWatch_S();
        ~KeepWatch_S();
        
        bool GetWorkStatus() { return _bWorkStatus; }
        void Start(const unsigned int u32Index);
        void Stop();
        
    private:
        static void *ThreadBody(void *pParam);

        bool _bWorkStatus;          
        unsigned int _u32Index;     
        long _ThreadId;             
        RsMuteLock _HandleLock;     
    };

    struct HumanTracking_S
    {
    public:
        HumanTracking_S();
        ~HumanTracking_S();
        
        void Stop(bool bNeedRestore = false);
        void DelayConfigRights(bool bCanWork);
        void ConfigRights(bool bCanWork);
        bool GetRights();
        void UpdateHumanObjInfoTimeout();
        void UpdateHumanObjInfo(const std::map<unsigned long long, ObjInfo_S> mapObjInfo);

    private:
        RsMuteLock _ConfigRightsLock;           
        int _s32ConfigRightsTimerId;            
        bool _bCanWork;                         
        unsigned int _u32UpdateTimerId;         
        ContinuedTurn_S *_pstContinuedTurn;     
        unsigned char _u8LastTurnDir;           
        unsigned long long _u64LastObjId;       
        unsigned int _u32ResetPosTimerId;       
        bool _bWorkStateBeforeStop;             
    };
    
    PtzManage_Consumer();
    ~PtzManage_Consumer();

    void DelayConfigIgnoreMdAlarm(bool bIgnoreMdAlarm);
    void ConfigIgnoreMdAlarm(bool bIgnoreMdAlarm);
    bool MovePos(const int s32Horizontal, const int s32Vertical);
    bool CalibrationPos();
    
    void DelaySavePosCb();
    void DelaySavePos(unsigned int u32DelayTime = 10);

    bool m_bInit;

    std::string m_strProductCode;               
    
    unsigned int m_u32PtzMaxStep[2];            
    unsigned int m_u32PtzMaxCtrlStep[2];        

    int m_s32CurPos[2];                         
    unsigned int m_u32DelaySavePosTimerId;      
    int m_s32DelaySavePos[2];                   

    PrivacyModeHandle_S *m_pstPrivacyModeHandle;
    AutoCalibration_S *m_pstAutoCalibration;    
    PanoramaHandle_S *m_pstPanoramaHandle;      
    ContinuedTurn_S *m_pstContinuedTurn;        
    
    HumanTracking_S *m_pstHumanTracking;        
    KeepWatch_S *m_pstKeepWatch;                

    RsMuteLock m_IgnoreMdAlarmLock;             
    int m_s32IgnoreMdAlarmTimerId;              
    bool m_bIgnoreMdAlarm;                      
};

#endif
#endif

