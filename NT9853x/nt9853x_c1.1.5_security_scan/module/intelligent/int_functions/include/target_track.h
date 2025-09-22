#if __RS_DOME__
#pragma once

#include <thread>
#include <memory>
#include <vector>
#include "commonenum.h"
#if defined(__PLATFORM_MTK_SSC379G__)
#include <functional>
#endif


typedef struct rsINT_OBJ
{
	float Left{0};
	float Top{0};
	float Right{0};
	float Bottom{0};
	int Id{0};
}INT_OBJ;

typedef std::function<void(int flag, INT_OBJ result_obj)> 	funcGetTrackTraget;


/*
void ctrCTargetTrack(const CTRC_TARGET_TRACK_T& stCtrcTargetTrack)
{
    if(!stCtrcTargetTrack.isRunTrack)
    {
        stop_Target_Track();
        return;
    }

    if(funcGetTrackTragetCallback)
    {
        Target_Track_SetCallFunc(funcGetTrackTragetCallback);
        return;
    }

    Target_Track_SetPara(s32SetTrackMode, s32SetTrackObjMode, stTarget);
    return;
}
*/

class CTargetTrack
{
public:
    static CTargetTrack* Instance(){ static CTargetTrack obj;return &obj;}
public:
    int startTargetTrackThread();
    int stopTargetTrackThread();
    int stop_Target_Track();
    bool getTargetTrackThreadRunFg() const;
    int Target_Track_SetPara(int Set_Mode, INT_CONTROL_TYPE_E Set_Func, INT_OBJ Set_obj); 
    int Target_Track_SetCallFunc(funcGetTrackTraget Camera_Rotate_out); 
private:
    CTargetTrack();
    ~CTargetTrack();
private:
    int Target_Track_GetDetObjs(); 
    int Target_Track_GetInitObj(); 
    int Target_Track_Process(); 
    static void TargetTrackProcess(void* param); 
private:
    int mode{0}; 
    INT_CONTROL_TYPE_E func{}; 
    std::vector<INT_OBJ> DetObjs{}; 
    INT_OBJ current_obj{}; 
    INT_OBJ result_obj{}; 
    int lost_times{0}; 
    int track_stat{0}; 

    funcGetTrackTraget m_funcGetTrackTraget; 
    std::shared_ptr<std::thread> m_Thread; 
    bool m_Thread_stat{0}; 
    bool m_Run{false};
};

#endif
