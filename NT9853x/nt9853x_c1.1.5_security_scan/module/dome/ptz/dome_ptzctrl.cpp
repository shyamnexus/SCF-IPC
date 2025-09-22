#include "dome_ptzctrl.h"
#include "dome_manage.h"

int ptzctrl::init(shared_ptr<protocolhandle> protocolhandle)
{
    if(!m_binit)
    {
        if(!m_ptrMcuprotocolhandle)
        {
            m_ptrMcuprotocolhandle = protocolhandle;
            m_ptrMcuprotocolhandle->start();
        }
        m_binit = true;
    }
    return 0;
}

dome_ctl_callback_parm ptzctrl::dealPtzControl(DOME_OPERA_CTRL_CMD_E cmd,const shared_ptr<DomeArgBase> ptrBaseArg)
{
    shared_ptr<DomeArgDerive<App2DomeManageArg_T>> ptrSonArg = dynamic_pointer_cast<DomeArgDerive<App2DomeManageArg_T>>(ptrBaseArg);
    ptzControl(cmd, ptrSonArg->getArg().arg1, ptrSonArg->getArg().arg2);
    return dome_ctl_callback_parm();
}

void ptzctrl::ptzControl(DOME_OPERA_CTRL_CMD_E cmd, int arg1, int arg2)
{
    if(!m_binit)
    {
        DOMEDEBUG(DBG_LEVE_ERR, "ptzControl no init !!!");
        return;
    }

    if(m_upgradefg || m_importfg)
    {
        DOMEDEBUG(DBG_LEVE_WRN, "mcu upgeading m_importfg cmd:%d", cmd);
        return;
    }
    DOMEDEBUG(DBG_LEVE_INFO, "cmd:%d,%s arg1:%d arg2:%d", cmd, debugTest::Instance()->operactrlcmd2str(cmd), arg1, arg2);
    /*mcu stop zoom*/
    if(domemanage::Instance()->getSwitch().bSupportMCU)
    {
        if(cmd == DOME_OPERA_CTRLENS_FOCUS_STOP || cmd == DOME_OPERA_CTRLENS_FOCUS_ZOOMSTOP || cmd == DOME_OPERA_CTRLENS_FOCUS_FOCUSSTOP)
        {
            cmd = DOME_OPERA_PTZCTR_STOP;
        }
    }

    if( cmd == DOME_OPERA_PTZCTR_UP || cmd == DOME_OPERA_PTZCTR_DOWN || cmd == DOME_OPERA_PTZCTR_LEFT || cmd == DOME_OPERA_PTZCTR_RIGHT ||
        cmd == DOME_OPERA_PTZCTR_LEFTUP || cmd == DOME_OPERA_PTZCTR_LEFTDOWN || cmd == DOME_OPERA_PTZCTR_RIGHTUP || cmd == DOME_OPERA_PTZCTR_RIGHTDOWN || cmd == DOME_OPERA_PTZCTR_AUTOPAN_START)
    {
        arg1 = m_ptrMcuprotocolhandle->exchangeSpeed(arg1);
        arg2 = m_ptrMcuprotocolhandle->exchangeSpeed(arg2);
        //DEBUG("\033[1;31;40m<%s>(%d)[lwk][>>>>>>>>arg1=%d>>>>>>>>>>arg2=%d----]\033[0m\n", __func__, __LINE__,arg1,arg2);
    }

    vector<int> tmpcode;
    tmpcode.push_back(cmd);
    tmpcode.push_back(arg1);
    tmpcode.push_back(arg2);
    m_ptrMcuprotocolhandle->sendCodeToMcu(tmpcode);

}

void ptzctrl::ptzControl(DOME_OPERA_CTRL_CMD_E cmd, int arg1, int arg2, int arg3, int arg4)
{
    if(!m_binit)
    {
        DOMEDEBUG(DBG_LEVE_ERR, "ptzControl no init !!!");
        return;
    }

    if(m_upgradefg || m_importfg)
    {
        DOMEDEBUG(DBG_LEVE_WRN, "mcu upgeading m_importfg!!");
        return;
    }

    vector<int> tmpcode;
    tmpcode.push_back(cmd);

    if(cmd == DOME_OPERA_PTZCTR_3D_POSITION)
    {
        int changeX = 0,changeY = 0;
        int x1 = arg1;
        int y1 = arg2;
        int x2 = arg3;
        int y2 = arg4;
        //const IpcSysJsonPara::CameraParam_t* pstCameraParam = pIpcJParmManage().GetStructPtr<IpcSysJsonPara::CameraParam_t>(IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
        const IpcSysJsonPara::CameraParam_t* pstCameraParam = NULL;
		GetStructPtrM(pstCameraParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
        
        DOMEDEBUG(DBG_LEVE_INFO, "[RS] Rotate:%d Fir.point:[%d,%d]  End.point:[%d,%d]", pstCameraParam->Rotate, x1, y1, x2, y2);
        if (domemanage::Instance()->getSwitch().bSupportMCU)
        {
            
            x1 = arg1 * sreenX();
            y1 = arg2 * sreenY();
            x2 = arg3 * sreenX(); // 1920/704
            y2 = arg4 * sreenY(); // 1080/576
            changeX = 1920;
            changeY = 1080;
        }
        else
        {
            changeX = 704;
            changeY = 576;
        }

        if( (pIpcJParmManage().getFuncSwitch()->IsNeedFlip && pstCameraParam->Rotate == 0)||
            (!pIpcJParmManage().getFuncSwitch()->IsNeedFlip && pstCameraParam->Rotate == 2))
        {
            x1 = changeX - x1;
            x2 = changeX - x2;
            y1 = changeY - y1;
            y2 = changeY - y2;
        }

        if(domemanage::Instance()->getSwitch().bSupportMCU)
        {
            
            y1 = changeY - y1;
            y2 = changeY - y2;
        }
        DOMEDEBUG(DBG_LEVE_INFO, "[JD] Fir.point:[%d,%d]  End.point:[%d,%d]", x1, y1, x2, y2);
        if( (pIpcJParmManage().getFuncSwitch()->IsNeedFlip && pstCameraParam->Rotate == 0)||
            (!pIpcJParmManage().getFuncSwitch()->IsNeedFlip && pstCameraParam->Rotate == 2))
        {
            std::swap(x1,x2);
            std::swap(y1,y2);
        }


        
        if(pstCameraParam->Flip && pstCameraParam->Mirror)
        {
            y1 = changeY - y1;
            y2 = changeY - y2;
            x1 = changeX - x1;
            x2 = changeX - x2;
            std::swap(x1,x2);
            std::swap(y1,y2);
        }
        else if(pstCameraParam->Flip)
        {
            y1 = changeY - y1;
            y2 = changeY - y2;
        }
        else if(pstCameraParam->Mirror)
        {
            x1 = changeX - x1;
            x2 = changeX - x2;
            std::swap(x1,x2);
            std::swap(y1,y2);
        }


        tmpcode.push_back(x1);
        tmpcode.push_back(y1);
        tmpcode.push_back(x2);
        tmpcode.push_back(y2);
    }
    m_ptrMcuprotocolhandle->sendCodeToMcu(tmpcode);
}

int ptzctrl::mcuUpgradeControl(const char* buff,  unsigned int len)
{
    if(!m_binit)
    {
        DOMEDEBUG(DBG_LEVE_ERR, "ptzControl no init !!!");
        return -1;
    }

    DOMEDEBUG(DBG_LEVE_INFO, "OK!");
    if(!m_upgradefg && !m_importfg)
    {
        m_upgradefg = true;
        return m_ptrMcuprotocolhandle->upgradeStm(buff, len);
    }
    return -1;
}

int ptzctrl::mcuImportControl(const char* buff,  unsigned int len)
{
    if(!m_binit)
    {
        DOMEDEBUG(DBG_LEVE_ERR, "ptzControl no init !!!");
        return -1;
    }

    DOMEDEBUG(DBG_LEVE_INFO, "OK!");
    if(!m_importfg && !m_upgradefg)
    {
        m_importfg = true;
        return m_ptrMcuprotocolhandle->importStm(buff, len);
    }
    return -1;
}

void ptzctrl::domeControl(const McuVisca2DomeManageArg_T& stMcuVisca2DomeManageArg)
{
    if(!m_binit)
    {
        DOMEDEBUG(DBG_LEVE_ERR, "ptzControl no init !!!");
        return;
    }

    if(stMcuVisca2DomeManageArg.tag != DOME_OPERA_PTZCTR_SONYRESPOND_ZOOM_POS_INQ && stMcuVisca2DomeManageArg.tag != DOME_OPERA_PTZCTR_SONYRESPOND_FOCUS_POS_INQ)
    {
        DOMEDEBUG(DBG_LEVE_INFO, "cmdtype:%d cmd:%d,%s", stMcuVisca2DomeManageArg.cmdtype, stMcuVisca2DomeManageArg.tag, debugTest::Instance()->operactrlcmd2str(stMcuVisca2DomeManageArg.tag));
    }

    shared_ptr<DomeArgDerive<McuVisca2DomeManageArg_T>> ptrArg = make_shared<DomeArgDerive<McuVisca2DomeManageArg_T>>();
    ptrArg->setArg(stMcuVisca2DomeManageArg);
    if(stMcuVisca2DomeManageArg.cmdtype == mcuprotocol::viscapack::mcuup_inquiry_no_9)
    {
        if(m_upgradefg || m_importfg)
        {
            DOMEDEBUG(DBG_LEVE_WRN, "mcu upgeading m_importfg!!");
            return;
        }

        const shared_ptr<DomeArgBase> ptrSonArg = domemanage::Instance()->controlDome(DOME_OPERA_MODE_MCU_GET, stMcuVisca2DomeManageArg.tag, ptrArg);
        const shared_ptr<DomeArgDerive<DomeManage2ViscaMcuArg_T>> ptr_repArg = dynamic_pointer_cast<DomeArgDerive<DomeManage2ViscaMcuArg_T>>(ptrSonArg);
        const DomeManage2ViscaMcuArg_T&  stDomeManage2ViscaMcuArg = ptr_repArg->getArg();
        vector<int> code(2, 0);
        switch(stDomeManage2ViscaMcuArg.tag)
        {
        case DOME_OPERA_PTZCTR_SONYRESPOND_ZOOM_POS_INQ:	
            code[0] = DOME_OPERA_PTZCTR_SONYRESPOND_ZOOM_POS_INQ;
            code[1] = stDomeManage2ViscaMcuArg.zoomValue;
            break;
        case DOME_OPERA_PTZCTR_SONYRESPOND_FOCUS_POS_INQ:	
            code[0] = DOME_OPERA_PTZCTR_SONYRESPOND_FOCUS_POS_INQ;
            code[1] = stDomeManage2ViscaMcuArg.focusValue;
            break;
        case DOME_OPERA_PTZCTR_IRLEDTYPE:
            code[0] = DOME_OPERA_PTZCTR_IRLEDTYPE;
            code[1] = stDomeManage2ViscaMcuArg.ledtype;
            break;
        case DOME_OPERA_PTZCTR_LENS_TYPE:
            code[0] = DOME_OPERA_PTZCTR_LENS_TYPE;
            code[1] = stDomeManage2ViscaMcuArg.lenstype;
            break;
        default:
            DOMEDEBUG(DBG_LEVE_WRN, "cmd:%d", stDomeManage2ViscaMcuArg.tag);
            break;
        }
        m_ptrMcuprotocolhandle->repCodeToMcu(code);
    }
    else if(stMcuVisca2DomeManageArg.cmdtype == mcuprotocol::viscapack::mcuup_command_no_1 || stMcuVisca2DomeManageArg.cmdtype == mcuprotocol::viscapack::mcuup_export_no_5)
    {
        domemanage::Instance()->controlDome(DOME_OPERA_MODE_MCU_SET, stMcuVisca2DomeManageArg.tag, ptrArg);
    }
}

void ptzctrl::domeControl(MS41908_CMD_REP_ARG_T& stMS41908CmdRepArg)
{
    if(!m_binit)
    {
        DOMEDEBUG(DBG_LEVE_ERR, "ptzControl no init !!!");
        return;
    }

    if(stMS41908CmdRepArg.cmdtype == ms41908protocol::ms41908upcodeup_unknow_no_0)
    {
        DOMEDEBUG(DBG_LEVE_ERR, "stMS41908CmdRepArg cmdtype err!!!");
        return;
    }
    DOMEDEBUG(DBG_LEVE_INFO, "cmdtype:%d cmd:%d,%s", stMS41908CmdRepArg.cmdtype, stMS41908CmdRepArg.tag, debugTest::Instance()->operactrlcmd2str(stMS41908CmdRepArg.tag));

    shared_ptr<DomeArgDerive<MS41908DomeManageArg_T>> ptrArg = make_shared<DomeArgDerive<MS41908DomeManageArg_T>>();
    if(stMS41908CmdRepArg.cmdtype == ms41908protocol::ms41908upcodeup_command_no_1)
    {
        stMS41908CmdRepArg >> ptrArg->getArg();
        domemanage::Instance()->controlDome(DOME_OPERA_MODE_MS48909_SETGET, stMS41908CmdRepArg.tag, ptrArg);
    }
    else if(stMS41908CmdRepArg.cmdtype == ms41908protocol::ms41908upcodeup_command_no_2)
    {
        const shared_ptr<DomeArgBase> ptrSonArg = domemanage::Instance()->controlDome(DOME_OPERA_MODE_MS48909_SETGET, stMS41908CmdRepArg.tag, ptrArg);
        const shared_ptr<DomeArgDerive<MS41908DomeManageArg_T>> ptr_repArg = dynamic_pointer_cast<DomeArgDerive<MS41908DomeManageArg_T>>(ptrSonArg);
        MS41908DomeManageArg_T& stMS41908DomeManageArgRef = ptr_repArg->getArg();
        stMS41908CmdRepArg << ptr_repArg->getArg();
    }
}
