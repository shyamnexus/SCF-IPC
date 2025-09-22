#pragma once

#include "dome_common.h"

class protocolhandle
{
public:
    protocolhandle():m_binit(false),m_bstart(false)/* ,m_s32mcuSpeed(){1, 1, 2, 7, 10, 15, 20, 32, 45, 50, 64},m_s32ms41908Speed(){1, 1, 2, 7, 10, 15, 20, 32, 45, 50, 64} */
    {}
    ~protocolhandle()
    {}
public:
    // static std::unique_ptr<protocolhandle> create()
    // {
    //     return make_unique<McuProtocolHandle>();
    // }

    // static std::unique_ptr<protocolhandle> create()
    // {
    //     return make_unique<Ms41908ProtocolHandle>();
    // }

    //void init(const DomeSerialCfg_T& stDomeSerialCfg);
    virtual void start() = 0;
    virtual void recvCmd(const void* addr, const size_t& size) = 0;
    virtual void sendCodeToMcu(const vector<int>& code) = 0;
    virtual void repCodeToMcu(const vector<int>& code) = 0;
    virtual int  upgradeStm(const char *pUpgradePackdata, int s32UpgradePackdataLen) = 0;
    virtual int  importStm(const char *pImportPackdata, int s32ImportPackdataLen) = 0;
    virtual int exchangeSpeed(const int& speed)
    {
        return RangeMap(speed, 1, 100, 1, 50);
    }
protected:
    bool                                m_binit;
    bool                                m_bstart;
};

/*  if( cmd == PTZ_CONTROL_UP || cmd == PTZ_CONTROL_DOWN || cmd == PTZ_CONTROL_LEFT || cmd == PTZ_CONTROL_RIGHT ||
        cmd == PTZ_CONTROL_LEFTUP || cmd == PTZ_CONTROL_LEFTDOWN || cmd == PTZ_CONTROL_RIGHTUP || cmd == PTZ_CONTROL_RIGHTDOWN)
    {
        static int s32ActualSpeed[] = {1, 1, 2, 7, 10, 15, 20, 32, 45, 50, 64}; 
        DEBUG("\033[1;31;40m<%s>(%d)[lwk][>>>>>>>>arg1=%d>>>>>>>>>>s32ActualSpeed=%d----]\033[0m\n", __func__, __LINE__,arg1,((arg1 % 10) >= 5) ? (arg1 / 10):(arg1 / 10 - 1));
        if (arg1 >= 10 && arg1 <= 100)
        {
            arg1 = s32ActualSpeed[((arg1 % 10) >= 5) ? (arg1 / 10):(arg1 / 10 - 1)];
        }
        else if(arg1 >= 0 && arg1 < 10)
        {
            arg1 = s32ActualSpeed[0];
        }
        else
        {
            arg1 = 15;
        }

        if (arg2 >= 10 && arg2 <= 100)
        {
            arg2 = s32ActualSpeed[((arg2 % 10) >= 5) ? (arg2 / 10):(arg2 / 10 - 1)];
        }
        else if(arg2 >= 0 && arg2 < 10)
        {
            arg2 = s32ActualSpeed[0];
        }
        else
        {
            arg2 = 15;
        }
        DEBUG("\033[1;31;40m<%s>(%d)[lwk][>>>>>>>>>>>>>>>>>>arg1=%d--arg2=%d---]\033[0m\n", __func__, __LINE__,arg1,arg2);
    } */