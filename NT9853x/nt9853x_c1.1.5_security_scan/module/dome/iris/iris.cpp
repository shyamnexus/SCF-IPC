#include "iris.h"
#include "dome_manage.h"
#include "ircutmanage.h"

void irisctrl::init(const std::function<unsigned int(void)>& func)
{
    if(!m_binit)
    {
        m_funcgetIspIso = func;
        m_binit = true;
        m_brun = true;
        startPirisThread();
        m_Thread = std::make_shared<std::thread>(irisctrlProcess, this);
    }
}


void irisctrl::deInit()
{
    if(m_binit)
    {
        m_brun = false;
	    m_bPirisProcessThreadState = false;
        m_Thread->join();
        m_binit = false;
    }
}

void irisctrl::startPirisThread()
{
    if(!m_binit)
    {
        DOMEDEBUG(DBG_LEVE_ERR, "this mode no init !!!");
    }
	m_bPirisProcessThreadState = true;
}

void irisctrl::stopPirisThread()
{
    if(!m_binit)
    {
        DOMEDEBUG(DBG_LEVE_ERR, "this mode no init !!!");
    }
	m_bPirisProcessThreadState = false;
}

int irisctrl::ctrPirisFoSize(DOME_IRIS_F_NO_E fno)
{
    if(!m_binit)
    {
        DOMEDEBUG(DBG_LEVE_ERR, "this mode no init !!!");
        return -1;
    }

    if(m_s32Setfno != fno)
    {
        std::lock_guard<std::mutex> lock(m_irisoperalock);
        m_eirisopera = irisopera_val;
        m_s32Setfno = fno;
    }
    return 0;
}

int irisctrl::pirisControl(DOME_OPERA_CTRL_CMD_E cmd)
{
    if(!m_binit)
    {
        DOMEDEBUG(DBG_LEVE_ERR, "this mode no init !!!");
        return -1;
    }
    std::lock_guard<std::mutex> lock(m_irisoperalock);
    if(cmd == DOME_OPERA_CTRPIRIS_PIRIS_REDUCE)		
    {
        if(m_eispirisfno < MAX_ISP_FNO_SIZE)
        {
            DOMEDEBUG(DBG_LEVE_INFO, "irisopera_increase");
            m_eirisopera = irisopera_increase;
        }
        else
        {
            m_eirisopera = irisopera_none;
        }
    }
    else if(cmd == DOME_OPERA_CTRPIRIS_PIRIS_INCREASE)	
    {
        if(m_eispirisfno > MIN_ISP_FNO_SIZE)
        {
            DOMEDEBUG(DBG_LEVE_INFO, "irisopera_reduce");
            m_eirisopera = irisopera_reduce;
        }
        else
        {
            m_eirisopera = irisopera_none;
        }
    }
	return 0;
}

void irisctrl::irisctrlProcess(void *param)
{
    prctl(PR_SET_NAME, "dome_irisctrlProcess");
    irisctrl *irisctrlThread = static_cast<irisctrl *>(param);
    irisctrlThread->irisctrlProcessTask();
}

void irisctrl::irisControlDome(DOME_OPERA_CTRL_CMD_E cmd, int &destPosorPirisVal)
{
    shared_ptr<DomeArgDerive<Iris2DomeManageArg_T>> ptrstIris2DomeManageArg =  make_shared<DomeArgDerive<Iris2DomeManageArg_T>>();
    switch (cmd)
    {
    case DOME_OPERA_CTRLENS_PIRIS_POS_GET:
    {
        DomeArgDerive<Iris2DomeManageArg_T>& arg = *ptrstIris2DomeManageArg.get();
        arg->ispirisfno = m_eispirisfno;
        domemanage::Instance()->controlDome(DOME_OPERA_MODE_IRIS_SETGET, cmd, ptrstIris2DomeManageArg);
        destPosorPirisVal = arg->destPos;
    }
        break;
    case DOME_OPERA_CTRLENS_PIRIS_POS_SET:
    {
        DomeArgDerive<Iris2DomeManageArg_T>& arg = *ptrstIris2DomeManageArg.get();
        arg->destPos = destPosorPirisVal;
        domemanage::Instance()->controlDome(DOME_OPERA_MODE_IRIS_SETGET, cmd, ptrstIris2DomeManageArg);
    }
        break;
    case DOME_OPERA_CTRLENS_PIRIS_OPTIMALVAL_GET:
    {
        domemanage::Instance()->controlDome(DOME_OPERA_MODE_IRIS_SETGET, cmd, ptrstIris2DomeManageArg);
        DomeArgDerive<Iris2DomeManageArg_T>& arg = *ptrstIris2DomeManageArg.get();
        destPosorPirisVal = arg->curOptimalPirisVal;
    }
        break;
    default:
        break;
    }
}


void irisctrl::irisctrlProcessTask()
{
    //const IpcSysJsonPara::CameraParam_t* pstCamera = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
	const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
	pstCamera = IrCutEngine::Instance()->getCameraParam();

    if(pstCamera->ShutterMode == 1 || pstCamera->ShutterMode == 3)
    {
        m_eispirisfno = static_cast<DOME_IRIS_F_NO_E>(pstCamera->IrisValue);
        irisControlDome(DOME_OPERA_CTRLENS_PIRIS_POS_GET, m_s32DestPos);
        irisControlDome(DOME_OPERA_CTRLENS_PIRIS_POS_SET, m_s32DestPos);
        m_s32LastDestPos = m_s32DestPos;
    }

    while(m_brun)
    {
        pstCamera = IrCutEngine::Instance()->getCameraParam();

        if(m_bPirisProcessThreadState == false)
        {
            if(!m_brun){ break;}
            domeglobal::secsleep_for(1);
            continue;
        }
        
        if(pstCamera->ShutterMode == 0 || pstCamera->ShutterMode == 2)		
        {
            m_u32ISO = m_funcgetIspIso();
            if(m_u32ISO < 1000)
            {
                irisControlDome(DOME_OPERA_CTRLENS_PIRIS_OPTIMALVAL_GET, m_s32DestPos);
            }
            else if(m_u32ISO > 3200)
            {
                m_s32DestPos = m_s32LastDestPos - 10;
            }

            
            m_s32DesPosMin = RangeMap(pstCamera->IrisMax, 0, 100, MAX_PIRIS_VALUE, MIN_PIRIS_VALUE);
            m_s32DesPosMax = RangeMap(pstCamera->IrisMin, 0, 100, MAX_PIRIS_VALUE, MIN_PIRIS_VALUE);
            m_s32DestPos = max(min(m_s32DestPos, m_s32DesPosMax), m_s32DesPosMin);
        }
        else if(pstCamera->ShutterMode == 1 || pstCamera->ShutterMode == 3)
        {
            std::lock_guard<std::mutex> lock(m_irisoperalock);
            if(m_eirisopera != irisopera_none)
            {
                if(m_eirisopera == irisopera_val)
                {
                    m_eispirisfno = m_s32Setfno;
                    irisControlDome(DOME_OPERA_CTRLENS_PIRIS_POS_GET, m_s32DestPos);
                }
                else
                {
                    if(m_eirisopera == irisopera_increase)		
                    {
                        if(m_eispirisfno < MAX_ISP_FNO_SIZE)
                        {
                            m_eispirisfno = static_cast<DOME_IRIS_F_NO_E>(static_cast<int>(m_eispirisfno)+1);
                        }
                    }
                    else if(m_eirisopera == irisopera_reduce)	
                    {
                        if(m_eispirisfno > MIN_ISP_FNO_SIZE)
                        {
                            m_eispirisfno = static_cast<DOME_IRIS_F_NO_E>(static_cast<int>(m_eispirisfno)-1);
                        }
                    }
                    irisControlDome(DOME_OPERA_CTRLENS_PIRIS_POS_GET, m_s32DestPos);
                    IpcSysJsonPara::CameraParam_t stCamera[MAX_CHN_NUM], stCameraBp[MAX_CHN_NUM];
                    GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera);
                    
                    rs_memcpy_s(stCameraBp,  sizeof(stCamera), stCamera, sizeof(stCamera));
                    stCamera[0].IrisValue = m_eispirisfno;
                    if(stCamera[0].IrisValue != stCameraBp[0].IrisValue)
                    {
                        DOMEDEBUG(DBG_LEVE_INFO, "IrisValue:%d", stCamera[0].IrisValue);
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera,false);
                    }
                    else
                    {
                        DOMEDEBUG(DBG_LEVE_INFO, "no change iris val No:%d !!",m_eispirisfno);
                    }
                }
                m_eirisopera = irisopera_none;
            }
        }

        if(m_s32DestPos != m_s32LastDestPos)
        {
            irisControlDome(DOME_OPERA_CTRLENS_PIRIS_POS_SET, m_s32DestPos);
            m_s32LastDestPos = m_s32DestPos;
        }

        m_eispirisfno = static_cast<DOME_IRIS_F_NO_E>(pstCamera->IrisValue);
        domeglobal::msleep_for(500);
    }
    return ;
}