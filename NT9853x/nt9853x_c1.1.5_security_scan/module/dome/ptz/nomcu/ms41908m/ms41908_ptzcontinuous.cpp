#include "ms41908_ptzopera.h"


void Ms41908Opera::ContinuousPTZHandle::ContinuousPTZProcessThread(void *para)
{
    nice(-20);
    prctl(PR_SET_NAME, (unsigned long)"dome_ContinuousPTZProcess", 0,0,0);
    ContinuousPTZHandle* pContinuousPTZHandle = static_cast<ContinuousPTZHandle*>(para);
    pContinuousPTZHandle->ContinuousPTZProcessTask();
}

void Ms41908Opera::ContinuousPTZHandle::startContinuousPTZ()
{
    if (!m_ContinuousPTZProcessThread)
    {
        m_brun = true;
        m_ContinuousPTZProcessThread = std::make_shared<std::thread>(ContinuousPTZProcessThread, this);
    }
}

void Ms41908Opera::ContinuousPTZHandle::stopContinuousPTZ()
{
    if(m_ContinuousPTZProcessThread)
    {
        m_brun =false;
        m_ContinuousPTZProcessThread->join();
        m_ContinuousPTZProcessThread.reset();
    }
}

void Ms41908Opera::ContinuousPTZHandle::ContinuousPTZProcessTask()
{
    const int panSpeedBase = m_ptrMS41908Dev->m_stDevConfig.s32PanMoveOnceMax;
    const int tiltSpeedBase  = m_ptrMS41908Dev->m_stDevConfig.s32TiltMoveOnceMax;
    int panMove = 0;
    int tiltMove = 0;
    int needSleep = 0;

    float speedFactor = 0;
    int zoomValue = 0;
    int panSpeed = 0;
    int tiltSpeed = 0;
    int panDirection = 1;
    int tiltDirection = 1;

    while(m_brun)
    {

        std::unique_lock<std::mutex> locllock(m_instructionlocker); // cvlock
        m_cvInstructionlock.wait(locllock, [this](){
            return m_ePtzInstruction != PTZ_NOMCU_STOP;
        });

        panSpeed = std::abs(m_panSpeed);
        tiltSpeed = std::abs(m_tiltSpeed);
        panDirection = (m_panSpeed >= 0) ? 1 : -1;
        tiltDirection = (m_tiltSpeed >= 0) ? 1 : -1;

        MS41908_CMD_REP_ARG_T stMS41908RepArg = {};
        m_downfuncCommunite(ACT_GET_ZOOM_VALUE, stMS41908RepArg);
        speedFactor = RangeMap(stMS41908RepArg.zoomVal, 0, 16384, 1 * 100, 0.5 * 100) / 100.0;	
        //DEBUG("instruction=%d m_panSpeed=%d m_tiltSpeed=%d zoomVal=%d", instruction, m_panSpeed, m_tiltSpeed, stMS41908RepArg.zoomVal);
        panMove = RangeMap(m_panSpeed, -50, 50, -panSpeedBase * speedFactor, panSpeedBase * speedFactor);
        tiltMove = RangeMap(m_tiltSpeed, -50, 50, -tiltSpeedBase * speedFactor, tiltSpeedBase * speedFactor);
        if(0 == m_panSpeed)
        {
            panMove = 0;
        }
        else if(0 == panMove)
        {
            panMove = 1 * panDirection;
        }
        if(0 == m_tiltSpeed)
        {
            tiltMove = 0;
        }
        else if(0 == tiltMove)
        {
            tiltMove = 1 * tiltDirection;
        }
        locllock.unlock();
        MovePanTiltByPos(PTZ_NOMCU_SEEK_MOVE, panMove, tiltMove);
        
        m_tmpStopMove++;
        if(m_tmpStopMove == 1500)
        {
            domeglobal::msleep_for(500);
            m_tmpStopMove = 0;
        }
        sched_yield();

    }
}


RS_VOID Ms41908Opera::ContinuousPTZHandle::GetPtzInstruction(PTZ_NOMCU_CONTROL_E &instruction)
{
    instruction = m_ePtzInstruction;
}

RS_VOID Ms41908Opera::ContinuousPTZHandle::MoveUp(RS_S32 speed)
{
    std::lock_guard<std::mutex> locllock(m_instructionlocker); // cvlock
    m_ePtzInstruction = PTZ_NOMCU_UP;
    m_panSpeed = 0;
    m_tiltSpeed = -speed;
    m_cvInstructionlock.notify_one();
}

RS_VOID Ms41908Opera::ContinuousPTZHandle::MoveDown(RS_S32 speed)
{
    std::lock_guard<std::mutex> locllock(m_instructionlocker); // cvlock
    m_ePtzInstruction = PTZ_NOMCU_DOWN;
    m_panSpeed = 0;
    m_tiltSpeed = speed;
    m_cvInstructionlock.notify_one();
}

RS_VOID Ms41908Opera::ContinuousPTZHandle::MoveLeft(RS_S32 speed)
{
    std::lock_guard<std::mutex> locllock(m_instructionlocker); // cvlock
    m_ePtzInstruction = PTZ_NOMCU_LEFT;
    m_panSpeed = speed;
    m_tiltSpeed = 0;
    m_cvInstructionlock.notify_one();
}

RS_VOID Ms41908Opera::ContinuousPTZHandle::MoveRight(RS_S32 speed)
{
    std::lock_guard<std::mutex> locllock(m_instructionlocker); // cvlock
    m_ePtzInstruction = PTZ_NOMCU_RIGHT;
    m_panSpeed = -speed;
    m_tiltSpeed = 0;
    m_cvInstructionlock.notify_one();
}

RS_VOID Ms41908Opera::ContinuousPTZHandle::MoveLeftUp(RS_S32 panSpeed, RS_S32 tiltSpeed)
{
    std::lock_guard<std::mutex> locllock(m_instructionlocker); // cvlock
    m_ePtzInstruction = PTZ_NOMCU_LEFTUP;
    m_panSpeed = panSpeed;
    m_tiltSpeed = -tiltSpeed;
    m_cvInstructionlock.notify_one();
}

RS_VOID Ms41908Opera::ContinuousPTZHandle::MoveLeftDown(RS_S32 panSpeed, RS_S32 tiltSpeed)
{
    std::lock_guard<std::mutex> locllock(m_instructionlocker); // cvlock
    m_ePtzInstruction = PTZ_NOMCU_LEFTDOWN;
    m_panSpeed = panSpeed;
    m_tiltSpeed = tiltSpeed;
    m_cvInstructionlock.notify_one();
}

RS_VOID Ms41908Opera::ContinuousPTZHandle::MoveRightUp(RS_S32 panSpeed, RS_S32 tiltSpeed)
{
    std::lock_guard<std::mutex> locllock(m_instructionlocker); // cvlock
    m_ePtzInstruction = PTZ_NOMCU_RIGHTUP;
    m_panSpeed = -panSpeed;
    m_tiltSpeed = -tiltSpeed;
    m_cvInstructionlock.notify_one();
}

RS_VOID Ms41908Opera::ContinuousPTZHandle::MoveRightDown(RS_S32 panSpeed, RS_S32 tiltSpeed)
{
    std::lock_guard<std::mutex> locllock(m_instructionlocker); // cvlock
    m_ePtzInstruction = PTZ_NOMCU_RIGHTDOWN;
    m_panSpeed = -panSpeed;
    m_tiltSpeed = tiltSpeed;
    m_cvInstructionlock.notify_one();
}

RS_VOID Ms41908Opera::ContinuousPTZHandle::PanTiltStop()
{
    std::lock_guard<std::mutex> locllock(m_instructionlocker); // cvlock
    m_ePtzInstruction = PTZ_NOMCU_STOP;
    m_panSpeed = 0;
    m_tiltSpeed = 0;
    m_tmpStopMove=0;
    m_cvInstructionlock.notify_one();
}

RS_VOID Ms41908Opera::ContinuousPTZHandle::PanTiltReset()
{
    DomeTaskQueue<Ms41908TaskInfo>::Instance()->pushTask(std::move(std::make_unique<Ms41908TaskInfo>(MS41908_Task_Type_reset, MS41908_TASK_COMM_ARG_T{})));
    //m_stPtzState.eState = PTZ_NOMCU_STATE_RESET;
}

RS_VOID Ms41908Opera::ContinuousPTZHandle::GetCurPan(RS_S32 &pan)
{
    pan = m_panCurPos;
}
RS_VOID Ms41908Opera::ContinuousPTZHandle::GetCurTilt(RS_S32 &tilt)
{
    tilt = m_tiltCurPos;
}

RS_VOID Ms41908Opera::ContinuousPTZHandle::GetCurPanAndTilt(RS_S32 &pan, RS_S32 &tilt)
{
    pan = m_panCurPos;
    tilt = m_tiltCurPos;
}

RS_S32 Ms41908Opera::ContinuousPTZHandle::MovePanTiltByPos(PTZ_NOMCU_SEEK_MODE_E seekMode, RS_S32 pan, RS_S32 tilt, RS_S32 panSpeed, RS_S32 tiltSpeed)
{
    DOMEDEBUG(DBG_LEVE_INFO, "seekMode=%d pan=%d tilt=%d", seekMode, pan, tilt);
    DOMEDEBUG(DBG_LEVE_INFO, "PTZ_current(%6d, %6d)", m_panCurPos,  m_tiltCurPos);
	std::lock_guard<std::mutex> lock(m_mutexPanTilt);

	RS_S32 currentPan = m_panCurPos;
	RS_S32 currentTilt = m_tiltCurPos;
	RS_S32 ret = 0;
	RS_S32 panStep = 0;
	RS_S32 tiltStep = 0;
	RS_S32 panOnceStep = 0;
	RS_S32 tiltOnceStep = 0;

	if(-1 == panSpeed)
	{
		panSpeed = m_stDevConfig.s32PanMoveOnceMax;
	}
	if(-1 == tiltSpeed)
	{
		tiltSpeed = m_stDevConfig.s32TiltMoveOnceMax;
	}

	if(seekMode == PTZ_NOMCU_SEEK_PAN_VALUE)
	{
		pan -= m_panCurPos;
		tilt = 0;
	}
	else if(seekMode == PTZ_NOMCU_SEEK_TILT_VALUE)
	{
		tilt -= m_tiltCurPos;
		pan = 0;
	}
	else if(seekMode == PTZ_NOMCU_SEEK_PAN_TILT_VALUE)
	{
		pan -= m_panCurPos;
		tilt -= m_tiltCurPos;
	}

	panStep = pan;
	tiltStep = tilt;

	if(m_stDevConfig.s32PanAngleSum != 360)
	{
		if(m_panCurPos + panStep < m_stParameter.s32PanMin)
		{
			panStep = m_stParameter.s32PanMin - m_panCurPos;
		}
		else if(m_panCurPos + panStep > m_stParameter.s32PanMax)
		{
			panStep = m_stParameter.s32PanMax - m_panCurPos;
		}
	}
	if(m_stDevConfig.s32TiltAngleSum != 360)
	{
		if(m_tiltCurPos + tiltStep < m_stParameter.s32TiltMin)
		{
			tiltStep = m_stParameter.s32TiltMin - m_tiltCurPos;
		}
		else if(m_tiltCurPos + tiltStep > m_stParameter.s32TiltMax)
		{
			tiltStep = m_stParameter.s32TiltMax - m_tiltCurPos;
		}
	}

	// DEBUG("\033[1;32mm_panCurPos=%d\033[0m\n", m_panCurPos);

	if(0 == panStep && 0 == tiltStep)
	{
		
		return 1;
	}

	//DEBUG("PTZ_set(%6d, %6d)\n", m_panCurPos, m_tiltCurPos);
	while(panStep != 0 || tiltStep != 0)
	{
		
		panOnceStep = max(min(panStep, panSpeed), -panSpeed);
		panOnceStep = max(min(panOnceStep, m_stDevConfig.s32PanMoveOnceMax), -m_stDevConfig.s32PanMoveOnceMax);
		panStep -= panOnceStep;
		
		tiltOnceStep = max(min(tiltStep, tiltSpeed), -tiltSpeed);
		tiltOnceStep = max(min(tiltOnceStep, m_stDevConfig.s32TiltMoveOnceMax), -m_stDevConfig.s32TiltMoveOnceMax);
		tiltStep -= tiltOnceStep;
		//DEBUG("\033[1;32m panStep=%d tiltStep=%d panOnceStep=%d tiltOnceStep=%d\033[0m\n", panStep, tiltStep, panOnceStep, tiltOnceStep);
		m_ptrMS41908Dev->setPanAndTiltMove(panOnceStep, tiltOnceStep);	
		if(ret != 0)
		{
			DEBUG("Dev set pan and tilt failed!");
		}

		if(m_panCurPos + panOnceStep < m_stParameter.s32PanMin && m_stDevConfig.s32PanAngleSum == 360)
		{
			m_panCurPos += panOnceStep + m_stDevConfig.s32PanStep;
		}
		else if(m_panCurPos + panOnceStep > m_stParameter.s32PanMax && m_stDevConfig.s32PanAngleSum == 360)
		{
			m_panCurPos += panOnceStep - m_stDevConfig.s32PanStep;
		}
		else
		{
			m_panCurPos += panOnceStep;
		}
		if(m_tiltCurPos + tiltOnceStep < m_stParameter.s32TiltMin && m_stDevConfig.s32PanAngleSum == 360)
		{
			m_tiltCurPos += tiltOnceStep + m_stDevConfig.s32PanStep;
		}
		else if(m_tiltCurPos + tiltOnceStep > m_stParameter.s32TiltMax && m_stDevConfig.s32PanAngleSum == 360)
		{
			m_tiltCurPos += tiltOnceStep - m_stDevConfig.s32PanStep;
		}
		else
		{
			m_tiltCurPos += tiltOnceStep;
		}
		m_updatePanTiltAngle(m_panCurPos, m_tiltCurPos);
	}

    DOMEDEBUG(DBG_LEVE_INFO, "PTZ_current(%6d, %6d)", m_panCurPos,  m_tiltCurPos);

	return 0;
}

RS_S32 Ms41908Opera::ContinuousPTZHandle::resetMS41908dev(RS_S32 *panLoseRes, RS_S32 *tiltLoseRes)
{
	//DEBUG("OK,s32PanMoveOnceMax=%d,%d",m_ptrMS41908Dev->m_stDevConfig.s32PanMoveOnceMax,-m_ptrMS41908Dev->m_stDevConfig.s32PanMoveOnceMax);
	std::lock_guard<std::mutex> lock(m_mutexPanTilt);

    
    if(m_ptrMS41908Dev->m_stDevConfig.bIsHavePanPi == RS_FALSE)	
    {
		RS_S32 panStep = m_stParameter.s32PanMax * 1.3;		
		RS_S32 panOnceStep = 0;
        DEBUG("reset pan no pi panStep=%d",panStep);
		while(panStep != 0)
		{
			panOnceStep = max(min(panStep, m_ptrMS41908Dev->m_stDevConfig.s32PanMoveOnceMax), -m_ptrMS41908Dev->m_stDevConfig.s32PanMoveOnceMax);
			panStep -= panOnceStep;
			m_ptrMS41908Dev->setPanAndTiltMove(-panOnceStep, 0);
		}
    }
    else    
    {
        DEBUG("reset pan with pi");
        RS_S32 panMoveStep = m_ptrMS41908Dev->m_stDevConfig.s32PanMoveOnceMax;
        RS_S32 direction = 1;
        RS_U8 state = 0;
        RS_U8 lastState = 0;
        RS_S32 panAccumulateStep = 0;
        m_ptrMS41908Dev->setPiLedState(1);
        
        m_ptrMS41908Dev->getPanPiState(lastState);
        direction = (0 == lastState) ? 1 : -1;
        if(pIpcJParmManage().getFuncSwitch()->S32rsFocusLens == parmdfYt30033FblenFg_5)
        {
            DEBUG("\033[1;31;40m<%s>(%d)[ljr]++++++++++++parmdfYt30033FblenFg_5++++++++++++++++++\033[0m\n", __func__, __LINE__, parmdfYt30033FblenFg_5);
            RS_U8 PanHalfCircleNum = (m_ptrMS41908Dev->m_stDevConfig.s32PanStep / 2) / panMoveStep; 
            while(PanHalfCircleNum--)
            {
                m_ptrMS41908Dev->setPanAndTiltMove(panMoveStep * -1, 0);
            }  
        }
       
        while(1)
        {
            m_ptrMS41908Dev->setPanAndTiltMove(panMoveStep * direction, 0);
            m_panCurPos += panMoveStep * direction;
            m_ptrMS41908Dev->getPanPiState(state);
            //DEBUG("\033[1;31;40m<%s>(%d)[lwk][-state=%d---lastState=%d---]\033[0m\n", __func__, __LINE__,state,lastState);
            if(state != lastState)
            {
                lastState = state;
                direction = -direction;
                if(panMoveStep >= 2)
                {
                    panMoveStep /= 2;
                }
                else if(panMoveStep <= 1 && -1 == direction)
                {
                    
                    while(state != lastState)
                    {
                        m_ptrMS41908Dev->setPanAndTiltMove(-1, 0);
                        m_panCurPos -= 1;
                        m_ptrMS41908Dev->getPanPiState(state);
                    }
                    lastState = state;
                    while(state != lastState)
                    {
                        m_ptrMS41908Dev->setPanAndTiltMove(1, 0);
                        m_panCurPos += 1;
                        m_ptrMS41908Dev->getPanPiState(state);
                    }
                    lastState = state;
                    break;
                }
            }
            
            if(panAccumulateStep < m_ptrMS41908Dev->m_stDevConfig.s32PanStep)
            {
                panAccumulateStep += panMoveStep;
            }
            else
            {
                static int Overtimeinit = 0;
                Overtimeinit++;
                if(Overtimeinit > 2)
                {
                    break;
                }
                DEBUG("\033[1;31;40m<%s>(%d)[ljr]++++++++++++++++++++++++++++++\033[0m\n", __func__, __LINE__);
                direction = -direction;
                panAccumulateStep = 0;

            }  
        }
    }

    
    if(m_ptrMS41908Dev->m_stDevConfig.bIsHaveTiltPi == RS_FALSE)	
    {
		RS_S32 tiltStep = m_stParameter.s32TiltMax * 1.3;		
		RS_S32 tiltOnceStep = 0;
        DEBUG("reset tilt no pi s32TiltMoveOnceMax=%d,tiltStep=%d",m_ptrMS41908Dev->m_stDevConfig.s32TiltMoveOnceMax,tiltStep);
		while(tiltStep != 0)
		{
			tiltOnceStep = max(min(tiltStep, m_ptrMS41908Dev->m_stDevConfig.s32TiltMoveOnceMax), -m_ptrMS41908Dev->m_stDevConfig.s32TiltMoveOnceMax);
			tiltStep -= tiltOnceStep;
			m_ptrMS41908Dev->setPanAndTiltMove(0, -tiltOnceStep);
		}
    }
    else    
    {
        DEBUG("reset tilt with pi");
        RS_S32 tiltMoveStep = 200;
        RS_S32 direction = 1;
        RS_U8 state = 0;
        RS_U8 lastState = 0;

        m_ptrMS41908Dev->setPiLedState(1);

        
        m_ptrMS41908Dev->getTiltPiState(lastState);
        direction = (0 == lastState) ? 1 : -1;
        while(1)
        {
            m_ptrMS41908Dev->setPanAndTiltMove(0, tiltMoveStep * direction);
            m_tiltCurPos += tiltMoveStep * direction;
            m_ptrMS41908Dev->getTiltPiState(state);
            if(state != lastState)
            {
                lastState = state;
                direction = -direction;
                if(tiltMoveStep >= 2)
                {
                    tiltMoveStep /= 2;
                }
                else if(tiltMoveStep <= 1 && -1 == direction)
                {
                    
                    while(state != lastState)
                    {
                        m_ptrMS41908Dev->setPanAndTiltMove(0, -1);
                        m_tiltCurPos -= 1;
                        m_ptrMS41908Dev->getTiltPiState(state);
                    }
                    lastState = state;
                    while(state != lastState)
                    {
                        m_ptrMS41908Dev->setPanAndTiltMove(0, 1);
                        m_tiltCurPos += 1;
                        m_ptrMS41908Dev->getTiltPiState(state);
                    }
                    lastState = state;
                    break;
                }
            }
        }

        m_ptrMS41908Dev->setPiLedState(0);
    }

    if(panLoseRes != NULL && tiltLoseRes != NULL)
    {
        *panLoseRes = m_panCurPos;
        *tiltLoseRes = m_tiltCurPos;
    }
    DEBUG("Lose step, panLose=%d tiltLose=%d", m_panCurPos, m_tiltCurPos);
    m_panCurPos = m_ptrMS41908Dev->m_stDevConfig.s32PanPiCur;
	m_tiltCurPos = 0;
	DEBUG("m_panCurPos=%d m_tiltCurPos=%d", m_panCurPos, m_tiltCurPos);
	return 0;

}