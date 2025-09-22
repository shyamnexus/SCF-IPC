#ifdef _SUPPORT_STRESSTEST_
#include "commontype.h"
#include "commonthread.h"
#include "commonfunc.h"

class Stresstest
{
public:
    static Stresstest* Instance() { static Stresstest s_stress;return &s_stress; }
    RS_BOOL StressStart();

    void StressStop();
	
private:
	Stresstest();
	

private:
    static RS_VOID* Stresstestthread(RS_VOID* para) ;

    void initCustombitrate();

    void initVediotype();

    void resolutionchange();

    void vediotypechange();

    void DayNightchange();

    void WDRchange();

    void Audiochange();

    void FDchange();

    void PVchange();

    void HearMapchange();

    void Anglechange();

    void CCchange();

    void TargetTypechange();
private:
    RS_S32 m_Ressize;
    int m_ArrayResolution[16];
    int m_lastindex;
    RS_BOOL m_stressflag;
    RS_U8 m_defaultVtype;
    RS_U8 m_lastvediotype;
    int m_MotionTargetType;
};

#endif

