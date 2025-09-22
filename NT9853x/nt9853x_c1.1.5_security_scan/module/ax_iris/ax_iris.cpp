#include "ax_iris.h"
#include "intf_ircut.h"

//void irisctrl::init(const std::function<unsigned int(void)>& func)
void AXirisctrl::init()
{
    if(!m_binit)
    {
        //m_funcgetIspIso = func;
        m_binit = true;
        m_brun = true;
        m_ptzProductParamConfig.FocalLengthAtOne = 4.854;
        m_ptzProductParamConfig.s32FactorActMax = 1;		
        const int factorActTransform[m_ptzProductParamConfig.s32FactorActMax + 1] = {0, 16384};
        m_ptzProductParamConfig.pFactorActTransform = (int *)malloc(sizeof(factorActTransform));
        rs_memcpy_s(m_ptzProductParamConfig.pFactorActTransform, sizeof(factorActTransform), factorActTransform, sizeof(factorActTransform));
        startPirisThread();
        m_Thread = std::make_shared<std::thread>(irisctrlProcess, this);
    }
}


void AXirisctrl::deInit()
{
    if(m_binit)
    {
        m_brun = false;
	    m_bPirisProcessThreadState = false;
        m_Thread->join();
        m_binit = false;
        if(m_ptzProductParamConfig.pFactorActTransform)
        {
            free(m_ptzProductParamConfig.pFactorActTransform);
            m_ptzProductParamConfig.pFactorActTransform = NULL;
        }
    }
}

void AXirisctrl::startPirisThread()
{
    if(!m_binit)
    {
        //DOMEDEBUG(DBG_LEVE_ERR, "this mode no init !!!");
    }
	m_bPirisProcessThreadState = true;
}

void AXirisctrl::stopPirisThread()
{
    if(!m_binit)
    {
        //DOMEDEBUG(DBG_LEVE_ERR, "this mode no init !!!");
    }
	m_bPirisProcessThreadState = false;
}

int AXirisctrl::ctrPirisFoSize(IRIS_F_NO_E fno)
{
    if(!m_binit)
    {
        //DOMEDEBUG(DBG_LEVE_ERR, "this mode no init !!!");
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

int AXirisctrl::pirisControl(AX_OPERA_CTRL_CMD_E cmd)
{
    if(!m_binit)
    {
        return -1;
    }
    std::lock_guard<std::mutex> lock(m_irisoperalock);
    if(cmd == AX_OPERA_CTRPIRIS_PIRIS_REDUCE)		
    {
        if(m_eispirisfno < MAX_ISP_FNO_SIZE)
        {
            m_eirisopera = irisopera_increase;
        }
        else
        {
            m_eirisopera = irisopera_none;
        }
    }
    else if(cmd == AX_OPERA_CTRPIRIS_PIRIS_INCREASE)	
    {
        if(m_eispirisfno > MIN_ISP_FNO_SIZE)
        {
            m_eirisopera = irisopera_reduce;
        }
        else
        {
            m_eirisopera = irisopera_none;
        }
    }
	return 0;
}

void AXirisctrl::irisctrlProcess(void *param)
{
    prctl(PR_SET_NAME, "AX_irisctrlProcess");
    AXirisctrl *irisctrlThread = static_cast<AXirisctrl *>(param);
    irisctrlThread->irisctrlProcessTask();
}

int AXirisctrl::getFno2PirisValue(int pos) const
{
    return fnoToPirisValue[pos];
}

int AXirisctrl::setPirisValue(int destPos)
{
    if(m_binit)
    {
        #if defined(_SUPPORT_RS_FOCUS_)
            CIntfRSFocus::Instance()->RS_SetIrisValue(destPos);
        #endif
    }
    return 0;
}

int AXirisctrl::zoom2FactorActual(int zoom)
{
    if(zoom < 0 || zoom > 16384)
    {
        zoom = max(min(zoom, 16384), 0);
        //DOMEDEBUG(DBG_LEVE_ERR, "ERROR! Zoom is invalid.");
    }
    int factor = 0;
    for(int i = 0; i < m_ptzProductParamConfig.s32FactorActMax; ++i)
    {
        if(zoom >= m_ptzProductParamConfig.pFactorActTransform[i] && zoom <= m_ptzProductParamConfig.pFactorActTransform[i + 1])
        {
            factor = i + 1;
            break;
        }
    }
    return factor;
}

float AXirisctrl::zoom2FocalLength(int zoom)
{
    if(m_binit)
    {
        float focalLength = 0;
        int factor = zoom2FactorActual(zoom);
        focalLength = RangeMap(zoom, m_ptzProductParamConfig.pFactorActTransform[factor - 1], m_ptzProductParamConfig.pFactorActTransform[factor], m_ptzProductParamConfig.FocalLengthAtOne * factor * 100, m_ptzProductParamConfig.FocalLengthAtOne * (factor + 1) * 100) / 100.0;
        return focalLength;
    }
    return 0.0;
}

int AXirisctrl::getfocalLengthPirisValue()
{

    int pirisValue = 0;
    int curZoom = 0;
    CIntfRSFocus::Instance()->RS_GetCurZoom(curZoom);
    float focalLength = zoom2FocalLength(curZoom);
    for(int i = 0; i < 6; ++i)
    {
        if(focalLength >= focalLengthToPirisValue[i][0] && focalLength <= focalLengthToPirisValue[i + 1][0])
        {
            pirisValue = RangeMap(focalLength * 100, focalLengthToPirisValue[i][0] * 100, focalLengthToPirisValue[i + 1][0] * 100, \
                                focalLengthToPirisValue[i][1], focalLengthToPirisValue[i + 1][1]);
            break;
        }
    }
    return pirisValue;
}

int AXirisctrl::CtrPirisSize(IRIS_F_NO_E fno)
{
    if(!m_binit)
    {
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

void AXirisctrl::irisControlDome(AX_OPERA_CTRL_CMD_E cmd, int &destPosorPirisVal)
{
    switch (cmd)
    {
    case AX_OPERA_CTRLENS_PIRIS_POS_GET:
    {
        destPosorPirisVal = static_cast<int>(getFno2PirisValue(m_eispirisfno));
    }
        break;
    case AX_OPERA_CTRLENS_PIRIS_POS_SET:
    {
        setPirisValue(destPosorPirisVal);
    }
        break;
    case AX_OPERA_CTRLENS_PIRIS_OPTIMALVAL_GET:
    {
        destPosorPirisVal = getfocalLengthPirisValue();
    }
        break;
    default:
        break;
    }
}


void AXirisctrl::irisctrlProcessTask()
{
	const IpcSysJsonPara::CameraParam_t* pstCamera = NULL;
	pstCamera = Intf_IRCut::Instance()->getCameraParam();

    if(pstCamera->ShutterMode == 1 || pstCamera->ShutterMode == 3)
    {
        m_eispirisfno = static_cast<IRIS_F_NO_E>(pstCamera->IrisValue);
        irisControlDome(AX_OPERA_CTRLENS_PIRIS_POS_GET, m_s32DestPos);
        irisControlDome(AX_OPERA_CTRLENS_PIRIS_POS_SET, m_s32DestPos);
        m_s32LastDestPos = m_s32DestPos;
    }

    while(m_brun)
    {
       pstCamera = Intf_IRCut::Instance()->getCameraParam();

        if(m_bPirisProcessThreadState == false)
        {
            if(!m_brun){ break;}
            sleep(1);
            continue;
        }
        
        if(pstCamera->ShutterMode == 0 || pstCamera->ShutterMode == 2)		
        {
            m_u32ISO = 0;
            if(m_u32ISO < 1000)
            {
                irisControlDome(AX_OPERA_CTRLENS_PIRIS_OPTIMALVAL_GET, m_s32DestPos);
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
                    irisControlDome(AX_OPERA_CTRLENS_PIRIS_POS_GET, m_s32DestPos);
                }
                else
                {
                    if(m_eirisopera == irisopera_increase)		
                    {
                        if(m_eispirisfno < MAX_ISP_FNO_SIZE)
                        {
                            m_eispirisfno = static_cast<IRIS_F_NO_E>(static_cast<int>(m_eispirisfno)+1);
                        }
                    }
                    else if(m_eirisopera == irisopera_reduce)	
                    {
                        if(m_eispirisfno > MIN_ISP_FNO_SIZE)
                        {
                            m_eispirisfno = static_cast<IRIS_F_NO_E>(static_cast<int>(m_eispirisfno)-1);
                        }
                    }
                    irisControlDome(AX_OPERA_CTRLENS_PIRIS_POS_GET, m_s32DestPos);
                    IpcSysJsonPara::CameraParam_t stCamera[MAX_CHN_NUM], stCameraBp[MAX_CHN_NUM];
                    pIpcJParmManage().GetParameter(IpcSysJsonPara::TYPE_SYSTEM_CAMERA, &stCamera);
                    
                    rs_memcpy_s(stCameraBp,  sizeof(stCamera), stCamera, sizeof(stCamera));
                    stCamera[0].IrisValue = m_eispirisfno;
                    if(stCamera[0].IrisValue != stCameraBp[0].IrisValue)
                    {
                        DEBUG("[AX_IRIS]", "IrisValue:%d", stCamera[0].IrisValue);
                        SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_SYSTEM_CAMERA, stCamera,false);
                    }
                    else
                    {
                        DEBUG("[AX_IRIS]", "no change iris val No:%d !!",m_eispirisfno);
                    }
                }
                m_eirisopera = irisopera_none;
            }
        }

        if(m_s32DestPos != m_s32LastDestPos)
        {
            irisControlDome(AX_OPERA_CTRLENS_PIRIS_POS_SET, m_s32DestPos);
            m_s32LastDestPos = m_s32DestPos;
        }

        m_eispirisfno = static_cast<IRIS_F_NO_E>(pstCamera->IrisValue);
        usleep(500*1000);
    }
    return ;
}