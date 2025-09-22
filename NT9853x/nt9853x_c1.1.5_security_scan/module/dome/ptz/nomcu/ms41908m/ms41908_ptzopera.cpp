#include "ms41908_ptzopera.h"
#include "ms41908_ptzdev.h"



int Ms41908TaskInfo::process()
{
    if(this->type == MS41908_Task_Type_3dPosion)
    {

        Ms41908Opera::Instance()->PTZ_NOMCU_3DPtzProcess(   this->arg.st3dStateArg.x1,
                                                            this->arg.st3dStateArg.y1,
                                                            this->arg.st3dStateArg.x2,
                                                            this->arg.st3dStateArg.y2);
    }
    else if(this->type == MS41908_Task_Type_reset)
    {
        if(auto observe = Ms41908Opera::Instance()->ContinuousPtzInstance().lock())
        {
            observe->resetMS41908dev(nullptr, nullptr);
        }
        else
        {
            DOMEDEBUG(DBG_LEVE_ERR, "obj no live !!");
        }
        
		Ms41908Opera::Instance()->Set_DefaultAngle();
        Ms41908Opera::Instance()->PTZ_NOMCU_ResetProcess();
    }
    return 0;
}


int Ms41908Opera::initCMs41908Opera(MS41908_DEVICE_E eDevType, bool isvail, int returnHPos, int returnVPos,const std::function<void(MS41908_CODEACT_E, MS41908_CMD_REP_ARG_T&)>& funcCommunite)
{
    if(!m_syncInitThread && eDevType != MS41908_DEVICE_ILLEGAL)
    {
        m_funcCommunite = funcCommunite;
        m_ptrMS41908Dev = std::make_shared<ms41908Dev>();
		if(m_ptrMS41908Dev)
		{
	        m_ptrMS41908Dev->initMs41908Dev(eDevType, isvail, returnHPos, returnVPos);
	        m_ptrContinuousPTZHandle = std::make_shared<ContinuousPTZHandle>(   m_ptrMS41908Dev->m_stDevConfig,
	                                                                            m_ptrMS41908Dev->m_stParameter,
	                                                                            m_ptrMS41908Dev,
	                                                                            std::bind(&Ms41908Opera::UpdatePanTiltAngle, this, std::placeholders::_1, std::placeholders::_2),
	                                                                            m_funcCommunite);
	        if(m_ptrMS41908Dev && m_ptrContinuousPTZHandle)
	        {
	            m_ptrContinuousPTZHandle->resetMS41908dev(nullptr, nullptr);
	            m_syncInitThread = std::make_shared<std::thread>(syncInitProcessThread, this);
	            if(m_syncInitThread)
	            {
	                m_syncInitThread->detach();
	            }
	        }
		}
    }
	 return 0;
}

void Ms41908Opera::syncInitProcessThread(void *para)
{
    prctl(PR_SET_NAME, (unsigned long)"dome_syncInitProcess", 0,0,0);
    Ms41908Opera* pCMs41908Opera = static_cast<Ms41908Opera*>(para);
    pCMs41908Opera->syncInitProcessTask();
}

void Ms41908Opera::syncInitProcessTask()
{
    m_ptrContinuousPTZHandle->startContinuousPTZ();
//CreateDetachedThread(PTZ_NOMCU_TestThread, NULL);		// kzf for test
    UpdatePanTiltAngle(m_ptrContinuousPTZHandle->m_panCurPos, m_ptrContinuousPTZHandle->m_tiltCurPos);
    PTZ_NOMCU_ResetProcess();
    DOMEDEBUG(DBG_LEVE_ALWAYS, "	init_nomcu syncInitProcessTask ok!!");
}


RS_VOID Ms41908Opera::UpdatePanTiltAngle(const RS_S32& panCurPos, const RS_S32& tiltCurPos)
{
    MS41908_CMD_REP_ARG_T stMS41908RepArg = {};
    stMS41908RepArg.panRad = PanValueToRad(panCurPos);
    stMS41908RepArg.TiltRad = TiltValueToRad(tiltCurPos);
    stMS41908RepArg.panPos = panCurPos;
    stMS41908RepArg.tiltPos = tiltCurPos;
    //DEBUG("(panRad, TiltRad)=(%f, %f)(%d, %d)", stMS41908RepArg.panRad, stMS41908RepArg.TiltRad,panCurPos, tiltCurPos);
    m_funcCommunite(ACT_SET_PTZ_RADPOS, stMS41908RepArg);
}


RS_VOID Ms41908Opera::PTZ_NOMCU_3DPtzProcess(RS_S32 x1,RS_S32 y1,RS_S32 x2,RS_S32 y2)
{
	float ScreenX = 0;			
	float ScreenY = 0;			
	float panTarRad = 0;			
	float tiltTarRad = 0;		
	float r = 0;					

	ScreenX = (x1 + x2) / 2.0;
	ScreenY = (y1 + y2) / 2.0;
	//DEBUG("(ScreenX, ScreenY)=(%f, %f)", ScreenX, ScreenY);
	Vector3f vec3f;
    MS41908_CMD_REP_ARG_T stMS41908RepArg = {};
    m_funcCommunite(ACT_GET_ALL, stMS41908RepArg);
    //DEBUG("stMS41908RepArg (x, y, z)=(%f, %f, %f, %f)" ,stMS41908RepArg.fieldangleh, stMS41908RepArg.fieldanglev, stMS41908RepArg.panRad, stMS41908RepArg.TiltRad);
	ScreenToCart(ScreenX, ScreenY,stMS41908RepArg.fieldangleh, stMS41908RepArg.fieldanglev, vec3f, stMS41908RepArg.panRad, stMS41908RepArg.TiltRad);
	//DEBUG("vec3f (x, y, z)=(%f, %f, %f)", vec3f.x, vec3f.y, vec3f.z);
	CartToSph(vec3f.x, vec3f.y, vec3f.z, panTarRad, tiltTarRad, r);
	//DEBUG("panTarAngle=%f tiltTarAngle=%f r=%f", RadToAngle(panTarRad), RadToAngle(tiltTarRad), r);
    if(!isnan(panTarRad) && !isnan(tiltTarRad))
    {
        if(RadToAngle(panTarRad) < m_ptrMS41908Dev->m_stDevConfig.s32PanAngleMin)
        {
            panTarRad += 2 * PI;
        }
        //DEBUG("panTiltTarAngleCorrect=(%f, %f)", RadToAngle(panTarRad), RadToAngle(tiltTarRad));
	    m_ptrContinuousPTZHandle->MovePanTiltByPos(PTZ_NOMCU_SEEK_PAN_TILT_VALUE, PanRadToValue(panTarRad), TiltRadToValue(tiltTarRad));
    }
    else
    {
        DOMEDEBUG(DBG_LEVE_ERR, "	exchange vec3d err!!");
    }
}

RS_VOID Ms41908Opera::PTZ_NOMCU_ResetProcess()
{
    int defaultPan = 0,defaultTilt = 0;
    defaultPan = PanRadToValue(AngleToRad(m_ptrMS41908Dev->m_stDevConfig.s32DefaultPanAngle));
    defaultTilt = TiltRadToValue(AngleToRad(m_ptrMS41908Dev->m_stDevConfig.s32DefaultTiltAngle));
    m_ptrContinuousPTZHandle->MovePanTiltByPos(PTZ_NOMCU_SEEK_PAN_TILT_VALUE, defaultPan, defaultTilt);
    
    //pPTZCtrl->ZoomFocusControl(PTZ_FOCUS_ONEPUSH);
    //MS41908_CMD_REP_ARG_T stMS41908RepArg = {};
    //m_funcCommunite(ACT_SET_FOCUS_ONEPUSH, stMS41908RepArg);
}

RS_VOID Ms41908Opera::Set_DefaultAngle()
{
    m_ptrMS41908Dev->m_stDevConfig.s32DefaultPanAngle = ((std::abs(m_ptrMS41908Dev->m_stDevConfig.s32PanAngleMax) + std::abs(m_ptrMS41908Dev->m_stDevConfig.s32PanAngleMin))/2 - std::abs(m_ptrMS41908Dev->m_stDevConfig.s32PanAngleMin));
	m_ptrMS41908Dev->m_stDevConfig.s32DefaultTiltAngle = ((std::abs(m_ptrMS41908Dev->m_stDevConfig.s32TiltAngleMax) + std::abs(m_ptrMS41908Dev->m_stDevConfig.s32TiltAngleMin))/2 - std::abs(m_ptrMS41908Dev->m_stDevConfig.s32TiltAngleMin));
}

RS_FLOAT Ms41908Opera::PanValueToRad(RS_S32 panValue)
{
	RS_FLOAT panAngle = 0;
	panAngle = (RS_FLOAT)panValue * m_ptrMS41908Dev->m_stDevConfig.s32PanAngleSum / m_ptrMS41908Dev->m_stDevConfig.s32PanStep;
	panAngle += m_ptrMS41908Dev->m_stDevConfig.s32PanAngleMin;
	return AngleToRad(panAngle);
}

RS_FLOAT Ms41908Opera::TiltValueToRad(RS_S32 tiltValue)
{
	RS_FLOAT tiltAngle = 0;
	tiltAngle = (RS_FLOAT)tiltValue * m_ptrMS41908Dev->m_stDevConfig.s32TiltAngleSum / m_ptrMS41908Dev->m_stDevConfig.s32TiltStep;
	tiltAngle += m_ptrMS41908Dev->m_stDevConfig.s32TiltAngleMin;
	return AngleToRad(tiltAngle);
}

RS_S32 Ms41908Opera::PanRadToValue(RS_FLOAT panRad)
{
	RS_FLOAT panAngle = 0;
	panAngle = RadToAngle(panRad);
	panAngle -= m_ptrMS41908Dev->m_stDevConfig.s32PanAngleMin;
	return panAngle * m_ptrMS41908Dev->m_stDevConfig.s32PanStep / m_ptrMS41908Dev->m_stDevConfig.s32PanAngleSum;
}

RS_S32 Ms41908Opera::TiltRadToValue(RS_FLOAT tiltRad)
{
	RS_FLOAT tiltAngle = 0;
	tiltAngle = RadToAngle(tiltRad);
	tiltAngle -= m_ptrMS41908Dev->m_stDevConfig.s32TiltAngleMin;
	return tiltAngle * m_ptrMS41908Dev->m_stDevConfig.s32TiltStep / m_ptrMS41908Dev->m_stDevConfig.s32TiltAngleSum;
}


int Ms41908Opera::ms41908Dev::initMs41908Dev(MS41908_DEVICE_E eDevType, bool isvail, int returnHPos, int returnVPos)
{
    m_stDevConfig.eDevType = eDevType;
    switch(eDevType)
    {
        case MS41908_DEVICE_ALERT:
        {
            m_stDevConfig.s32PanStep = 4039;
            m_stDevConfig.s32TiltStep = 1250;//1400//1078;
            
            // m_stDevConfig.s32PanAngleMax = 177;
            m_stDevConfig.s32PanAngleMin = 0;	
            m_stDevConfig.s32PanAngleMax = 354;
            m_stDevConfig.s32TiltAngleMin = -5;		
            m_stDevConfig.s32TiltAngleMax = 90;		
            // m_stDevConfig.s32PanAngleMax = 354;
            // m_stDevConfig.s32TiltAngleMax = 95;
            m_stDevConfig.bIsHavePanPi = false;
            if(m_stDevConfig.bIsHavePanPi)
            {
                m_stDevConfig.s32PanPiCur = 0;
            }
            else
            {
                m_stDevConfig.s32PanPiCur = 0;
            }
            m_stDevConfig.bIsHaveTiltPi = false;
            m_stDevConfig.s32PanMoveOnceMax = 17;		//DEV_PAN_MOVE_ONCE_MAX;  *4 = 68
            m_stDevConfig.s32TiltMoveOnceMax = 17;		//DEV_TILT_MOVE_ONCE_MAX;
            // m_stDevConfig.s32DefaultPanAngle = 180;
            // m_stDevConfig.s32DefaultTiltAngle = 40;
            break;
        }
        case MS41908_DEVICE_ANTIRIOT:
        {
            m_stDevConfig.s32PanStep = 3638;
            m_stDevConfig.s32TiltStep = 546;//1078;
            
            // m_stDevConfig.s32PanAngleMax = 177;
            m_stDevConfig.s32PanAngleMin = 0;	
            m_stDevConfig.s32PanAngleMax = 350; //354;
            m_stDevConfig.s32TiltAngleMin = 0;		
            m_stDevConfig.s32TiltAngleMax = 80;		
            // m_stDevConfig.s32PanAngleMax = 354;
            // m_stDevConfig.s32TiltAngleMax = 95;
            m_stDevConfig.bIsHavePanPi = true;
            if(m_stDevConfig.bIsHavePanPi)
            {
                constexpr float dx = 240.0/350.0;
                m_stDevConfig.s32PanPiCur = m_stDevConfig.s32PanStep * dx;
            }
            else
            {
                m_stDevConfig.s32PanPiCur = 0;
            }
            m_stDevConfig.bIsHaveTiltPi = false;
            m_stDevConfig.s32PanMoveOnceMax = 15;		//DEV_PAN_MOVE_ONCE_MAX;
            m_stDevConfig.s32TiltMoveOnceMax = 10;		//DEV_TILT_MOVE_ONCE_MAX;
            // m_stDevConfig.s32DefaultPanAngle = 180;
            // m_stDevConfig.s32DefaultTiltAngle = 40;
            break;
        }
        default:
        {
            DEBUG("Error: Unknow dev type!");
            return -1;
        }
    }


    m_stDevConfig.s32PanAngleSum = m_stDevConfig.s32PanAngleMax - m_stDevConfig.s32PanAngleMin;
    m_stDevConfig.s32TiltAngleSum = m_stDevConfig.s32TiltAngleMax - m_stDevConfig.s32TiltAngleMin;
    m_stParameter.s32PanMin = 0;
    m_stParameter.s32PanMax = m_stDevConfig.s32PanStep;
    m_stParameter.s32TiltMin = 0;
    m_stParameter.s32TiltMax = m_stDevConfig.s32TiltStep;

    if(isvail)
    {
        m_stDevConfig.s32DefaultPanAngle = ((std::abs(m_stDevConfig.s32PanAngleMax) + std::abs(m_stDevConfig.s32PanAngleMin))/2 - std::abs(m_stDevConfig.s32PanAngleMin));
    }
    else
    {
        float panAngle = 0;
        panAngle = (float)returnHPos * m_stDevConfig.s32PanAngleSum / m_stDevConfig.s32PanStep;
        panAngle += m_stDevConfig.s32PanAngleMin;
        m_stDevConfig.s32DefaultPanAngle = panAngle;
    }

    if(isvail)
    {
        m_stDevConfig.s32DefaultTiltAngle = ((std::abs(m_stDevConfig.s32TiltAngleMax) + std::abs(m_stDevConfig.s32TiltAngleMin))/2 - std::abs(m_stDevConfig.s32TiltAngleMin));
    }
    else
    {
        float tiltAngle = 0;
        tiltAngle = (float)returnVPos * m_stDevConfig.s32TiltAngleSum / m_stDevConfig.s32TiltStep;
        tiltAngle += m_stDevConfig.s32TiltAngleMin;
        m_stDevConfig.s32DefaultTiltAngle = tiltAngle;
    }

    DOMEDEBUG(DBG_LEVE_ALWAYS, "s32PanMin=%d s32PanMax=%d s32TiltMin=%d s32TiltMax=%d defaultAnge:%d:%d", m_stParameter.s32PanMin, m_stParameter.s32PanMax, m_stParameter.s32TiltMin, m_stParameter.s32TiltMax,m_stDevConfig.s32DefaultPanAngle,m_stDevConfig.s32DefaultTiltAngle);

    ipccommon::devhal::ptzDev::init();
    return 0;
}

int Ms41908Opera::ms41908Dev::deinitMs41908Dev()
{
    ipccommon::devhal::ptzDev::deinit();
    return 0;
}

int Ms41908Opera::ms41908Dev::setPanAndTiltMove(int panStep, int tiltStep)
{
	//DEBUG("ptz_dev_setPanAndTiltMove...........%d %d\n", panStep, tiltStep);

    if(m_stDevConfig.eDevType == MS41908_DEVICE_ALERT)
    {
        panStep = -panStep;
        tiltStep = -tiltStep;		
        panStep *= 4;
        tiltStep *= 4;
    }
    else if(m_stDevConfig.eDevType == MS41908_DEVICE_ANTIRIOT)
    {
        panStep = -panStep;
        panStep *= 4;
        tiltStep *= 4;
    }


    return ipccommon::devhal::ptzDev::move(panStep, tiltStep);
}

int Ms41908Opera::ms41908Dev::getPanPiState(unsigned char& state)
{
    return ipccommon::devhal::ptzDev::getPanPiState(state);
}

int Ms41908Opera::ms41908Dev::getTiltPiState(unsigned char& state)
{
    return ipccommon::devhal::ptzDev::getTiltPiState(state);
}

int Ms41908Opera::ms41908Dev::setPiLedState(const unsigned char& ledEnable)
{
    return ipccommon::devhal::ptzDev::setPiLedState(ledEnable);
}

