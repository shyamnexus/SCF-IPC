#pragma once

#include "dome_common.h"
#include "mcuprotocol.h"
#include "ms41908protocol.h"



class ptzctrl : public CDomeSingleton<ptzctrl>
{
public:
    ptzctrl():m_binit(false),m_upgradefg(false), m_importfg(false)
    {
        m_ptrMcuprotocolhandle.reset();
    }
    ~ptzctrl()
    {}
public:
    int init(shared_ptr<protocolhandle> mcuprotocolhandle);
public:
    void ptzControl(DOME_OPERA_CTRL_CMD_E cmd, int arg1 = 0, int arg2 = 0);
    void ptzControl(DOME_OPERA_CTRL_CMD_E cmd, int arg1, int arg2, int arg3, int arg4);
    dome_ctl_callback_parm dealPtzControl(DOME_OPERA_CTRL_CMD_E cmd,const shared_ptr<DomeArgBase> ptrBaseArg);
    int  mcuUpgradeControl(const char* buff,  unsigned int len);
    int  mcuImportControl(const char* buff,  unsigned int len);
    void domeControl(const McuVisca2DomeManageArg_T& stMcuVisca2DomeManageArg);
public:
    void domeControl(MS41908_CMD_REP_ARG_T& stMS41908CmdRepArg);
private:
    static constexpr float sreenX(){ return 2.727;}//1920/704
    static constexpr float sreenY(){ return 1.875;}//1080/576
private:
    bool m_binit;
    bool m_upgradefg;
    bool m_importfg;
    shared_ptr<protocolhandle> m_ptrMcuprotocolhandle;
};

