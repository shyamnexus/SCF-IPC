#include "tp2802.h"
#include "devhal.h"
#include "commondef.h"

int tp2802::Init()
{
#ifndef NOT_SUPPORT_CVBS
    if (!_enable)
    {
        _enable = true;
        return IPC_HAL_TP2802_Open();
    }
#endif
    return -1;
}

void tp2802::Deinit()
{
#ifndef NOT_SUPPORT_CVBS
    if (_enable)
    {
        _enable = false;
        IPC_HAL_TP2802_Close();
    }
#endif
}

int tp2802::Config(bool _ntsc)
{
#ifndef NOT_SUPPORT_CVBS
    if (_enable)
    {
        if (_ntsc)
        {
            return IPC_HAL_TP2802_SetNTSC();
        }
        else
        {
            return IPC_HAL_TP2802_SetPALC();
        }
    }
#endif
    return -1;
}
