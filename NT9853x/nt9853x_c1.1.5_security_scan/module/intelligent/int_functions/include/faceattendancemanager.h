#ifndef FACEATTENDANCESENDMANAGER_H
#define FACEATTENDANCESENDMANAGER_H

#ifdef _SUPPORT_INT_V3_

#include <hl/json.h>
#include <iostream>
#include "sgdatetime.h"
#include "sgmap.h"
#include "taskqueue.h"
#include "aifilemanager.h"

enum SEND_EMAIL_MODE_E
{
    DAY_SEND_MODE,  
    WEEK_SEND_MODE,  
    MONTH_SEND_MODE,  
    MAX_SEND_MODE  
};

struct SendEmailParam_T
{
    bool bSend;  
    SEND_EMAIL_MODE_E eSndMode;  
    RS_S32 iSndWkOrDay;      
    RS_S32 arcGrpId;  
    RS_U8 arucChns;  
    unsigned char arcSendTime[3];  
    unsigned char arcOnDutyTime[3];  
    unsigned char arcOffDutyTime[3];  
    unsigned char ucWkDs;  
};

enum FACE_ATTENDANCE_STATE_E
{
    NORMAL,  
    LATE,  
   	LEAVE_EARLY,  
    LATE_LEAVE_EARLY,  
    ABSENCE,  
    COUNT
};

struct FaceAttendanceInfo_T
{
    FaceAttendanceInfo_T() : ucOnChn(0xff), ucOffChn(0xff), eState(NORMAL) {}

    SGDateTime clOnDT;  
    SGDateTime clOffDT;  
    unsigned char ucOnChn;  
    unsigned char ucOffChn;  
    FACE_ATTENDANCE_STATE_E eState;  
};

struct SnapInfo_T
{
    SGDateTime clOnDT;  
    SGDateTime clOffDT;  
    unsigned char ucChn;  
};

typedef SGMap<unsigned int, SGVector<SnapInfo_T> > mpSnapInfo;
typedef SGMap<unsigned long long, mpSnapInfo> mpFaceAttendanceInfo;

class CFaceAttendanceManager : public TaskQueue
{
public:
    enum SEND_EMAIL_CONTROL_TYPE_E
    {
        UPDATA_PARAM,  
        SEND_CYCLE,         
    };

    static void init();  
    static void addUpdateParamTask();
    void addSendTask(const hl::json::Value &objJsonData);
    static void sspdFaceAttendanceTask();  
    static void rstFaceAttendanceTask();  
    void processFileData();  
    virtual ~CFaceAttendanceManager();


private:
    enum FILE_CONTROL_TYPE_E
    {
        REMOVE_ALL,  
        REMOVE_SPECIFIED,  
        REMOVE_UNSPECIFIED  
    };

    struct SendControlTask : public Task
    {
        SEND_EMAIL_CONTROL_TYPE_E eType;  
        SGVector<char> vtParam;  
    };

	CFaceAttendanceManager();
	
    int processTask(Task *pstTask);  
    void updateSendParam(void *pvParam);	  
	void startTimer();	 
	void stopTimer();	 
	bool isFileExist(char *pFileNane);  
	void processSendEmail(char *pFileNane);  
	void rsDTtoRecDT(const SGDateTime &clRsDT, record_time_t &stRcDT);  
	SGDateTime tmtToRsDT(unsigned long long ullSec);  
	void tmtToRsDT(unsigned long long ullSec, SGDateTime &clRsDT);	 
	void removeFile(FILE_CONTROL_TYPE_E eMode, char *pFileNane = NULL);  
	bool creatCsvFile(char *pFileNane);  
	bool writeCsvFile(char *pFileNane,
                      SGDateTime &clStartDT,
                      SGDateTime &clEndDT,
                      SGList<FaceInfo> &listFaceInfo,
                      SGVector<SharedDLGroup> &vtGrps,
                      SGList<SAISnapedFaceInfo> &listSnapFaceInfo);  
	SGString getDateFormat();  
	mpFaceAttendanceInfo getFaceAttendenceInfoMp(SGList<SAISnapedFaceInfo> &listSnapFaceInfo);  
	SGVector<FaceAttendanceInfo_T> getFaceAttendenceInfo(const FaceInfo &stFcIf,
                                                      	 SGDateTime &clStartDT,
                                                      	 SGDateTime &clEndDT,
                                                      	 mpFaceAttendanceInfo &mpDtl);  
	unsigned int rsDToKey(const SGDate &clD);  
	void creatDir();	  

    timer_id m_TimerID;  
    SendEmailParam_T m_stSendParam;  
    AIFileManager *m_pAIFileManager;  
    std::string m_FilePath;	 
    static CFaceAttendanceManager *m_pSelf;
};

#endif
#endif // FACEATTENDANCESENDMANAGER_H

