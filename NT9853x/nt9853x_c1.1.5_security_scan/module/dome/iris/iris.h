#pragma once

#include "dome_common.h"

#if defined(__PLATFORM_MTK_SSC379G__)
#define MAX_PIRIS_VALUE		(856)		
#define MIN_PIRIS_VALUE		(0)		
#else
#define MAX_PIRIS_VALUE		(350)		
#define MIN_PIRIS_VALUE		(0)		
#endif
#define MIN_ISP_FNO_SIZE    (DOME_IRIS_F_NO_5_6)
#define MAX_ISP_FNO_SIZE    (DOME_IRIS_F_NO_1_4)


enum irisopera
{
    irisopera_none,
    irisopera_increase,
    irisopera_reduce,
    irisopera_val,
};


class irisctrl : public CDomeSingleton<irisctrl>
{
public:
    irisctrl():m_binit(false),m_brun(false),m_bPirisProcessThreadState(true),m_s32DestPos(0),
    m_s32LastDestPos(0),m_s32DesPosMax(0),m_s32DesPosMin(0),m_eirisopera(irisopera_none)/*,m_eirisoperaBp(irisopera_none)*/,m_u32ISO(0),m_eispirisfno(MAX_ISP_FNO_SIZE),m_s32Setfno(MAX_ISP_FNO_SIZE)
    {}
    ~irisctrl()
    {}

    void init(const std::function<unsigned int(void)>& func);
    void deInit();

    void startPirisThread();
    void stopPirisThread();
    int  ctrPirisFoSize(DOME_IRIS_F_NO_E fno);
    int  pirisControl(DOME_OPERA_CTRL_CMD_E cmd);
private:
    int getISO(unsigned int &u32ISO);
    
    void irisControlDome(DOME_OPERA_CTRL_CMD_E cmd, int &destPos);

    static void irisctrlProcess(void *param);
    void irisctrlProcessTask();
private:
    /* data */
    bool m_binit;
    bool m_brun;
    bool m_bPirisProcessThreadState;
    int m_s32DestPos;
    int m_s32LastDestPos;
    int m_s32DesPosMax;
    int m_s32DesPosMin;
    int m_eirisopera;
    unsigned int m_u32ISO;
    DOME_IRIS_F_NO_E m_eispirisfno;
    DOME_IRIS_F_NO_E m_s32Setfno;
    std::mutex                          m_irisoperalock;
    std::shared_ptr<std::thread>        m_Thread;
    std::function<unsigned int(void)>   m_funcgetIspIso;
};
