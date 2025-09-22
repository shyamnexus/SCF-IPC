#pragma once
#include <map>
#include <tuple>
#include <mutex>
#include <memory>
#include <vector>
#include <thread>
#include <algorithm>
#include <iostream>
#include <assert.h>
#include <string.h>
#include <list>
#include <type_traits>
#include <limits>
#include <math.h>
#include <numeric>
#include <valarray>
#include <atomic>
#include <condition_variable>
#include <unordered_map>

#include <unistd.h>
#include <errno.h>
#include "mainthread.h"
#include "commondebug.h"
#include "parameter.h"
#include "taskqueue.h"
#include "intf_rsfocus.h"
using namespace std;


typedef enum
{
	IRIS_F_NO_32_0 = 0,
	IRIS_F_NO_22_0 = 1,
	IRIS_F_NO_16_0 = 2,
	IRIS_F_NO_11_0 = 3,
	IRIS_F_NO_8_0 = 4,
	IRIS_F_NO_5_6 = 5,
	IRIS_F_NO_4_0 = 6,
	IRIS_F_NO_2_8 = 7,
	IRIS_F_NO_2_0 = 8,
	IRIS_F_NO_1_4 = 9,
    IRIS_F_NO_1_2 = 10,
	IRIS_F_NO_1_0 = 11,

	IRIS_F_NO_BUTT,
} IRIS_F_NO_E;


const int fnoToPirisValue[12] = {0, 0, 0, 0, 0, 185, 140, 95, 50, 5, 286, 0};
    
/*const float focalLengthToPirisValue[17][2] = {{5.27, 0}, {5.83, 16}, {6.50, 33}, {7.29, 50}, {8.26, 68}, {9.45, 85}, {10.93, 102},
                                                                {12.80, 111}, {15.23, 120}, {18.43, 130}, {22.73, 139}, {28.58, 148}, {36.58, 158},
                                                                {47.48, 167}, {63.01, 176}, {95.10, 185}, {143.98, 185}};*/

const float focalLengthToPirisValue[7][2] = {{4.854, 0}, {5.483, 54}, {6.073, 107}, {6.663, 161}, {7.253, 214}, {8.021, 286},{9.710, 286}};
typedef enum 
{
	AX_OPERA_CTRPIRIS_PIRIS_STOP,		
	AX_OPERA_CTRPIRIS_PIRIS_INCREASE, 
	AX_OPERA_CTRPIRIS_PIRIS_REDUCE,	
    /*LENS*/
	AX_OPERA_CTRLENS_PIRIS_POS_GET, 
	AX_OPERA_CTRLENS_PIRIS_POS_SET, 
	AX_OPERA_CTRLENS_PIRIS_REDUCE,  
	AX_OPERA_CTRLENS_PIRIS_OPTIMALVAL_GET
}AX_OPERA_CTRL_CMD_E;

#define MAX_PIRIS_VALUE		(286)		
#define MIN_PIRIS_VALUE		(0)		
#define MIN_ISP_FNO_SIZE    (IRIS_F_NO_1_2)
#define MAX_ISP_FNO_SIZE    (IRIS_F_NO_1_0)


enum irisopera
{
    irisopera_none,
    irisopera_increase,
    irisopera_reduce,
    irisopera_val,
};

class AXirisctrl : public CDomeSingleton<AXirisctrl>
{
public:
    typedef struct
    {
        
        int s32FactorActMax;				
        float FocalLengthAtOne;			
        int *pFactorActTransform;
    } PtzProductParamConfig_t;

    AXirisctrl():m_binit(false),m_brun(false),m_bPirisProcessThreadState(true),m_s32DestPos(0),
    m_s32LastDestPos(0),m_s32DesPosMax(0),m_s32DesPosMin(0),m_eirisopera(irisopera_none)/*,m_eirisoperaBp(irisopera_none)*/,m_u32ISO(0),m_eispirisfno(MAX_ISP_FNO_SIZE),m_s32Setfno(MAX_ISP_FNO_SIZE)
    {}
    ~AXirisctrl()
    {}

    //void init(const std::function<unsigned int(void)>& func);
    void init();
    void deInit();

    void startPirisThread();
    void stopPirisThread();
    int  ctrPirisFoSize(IRIS_F_NO_E fno);
    int  pirisControl(AX_OPERA_CTRL_CMD_E cmd);
    int  CtrPirisSize(IRIS_F_NO_E fno);
private:
    int getISO(unsigned int &u32ISO);
    
    void irisControlDome(AX_OPERA_CTRL_CMD_E cmd, int &destPos);

    static void irisctrlProcess(void *param);
    void irisctrlProcessTask();
    int getFno2PirisValue(int pos) const;
    int setPirisValue(int destPos);
    int getfocalLengthPirisValue();
    float zoom2FocalLength(int zoom);
    int zoom2FactorActual(int zoom);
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
    IRIS_F_NO_E m_eispirisfno;
    IRIS_F_NO_E m_s32Setfno;
    std::mutex                          m_irisoperalock;
    std::shared_ptr<std::thread>        m_Thread;
    std::function<unsigned int(void)>   m_funcgetIspIso;
    PtzProductParamConfig_t m_ptzProductParamConfig{};
};
