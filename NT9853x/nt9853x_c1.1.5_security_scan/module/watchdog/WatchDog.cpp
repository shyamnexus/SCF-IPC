#include "WatchDog.h"
#include "devhal.h"
#include "commondebug.h"

////////////////////////////////////////////////////////////////////////////////////////////////////


///    IPC_HAL_WDT_Open()
///    IPC_HAL_WDT_Enable()
///    IPC_HAL_WDT_SetTimeout()
///    IPC_HAL_WDT_Feed() / IPC_HAL_WDT_Reset
///    IPC_HAL_WDT_Disable()
///    IPC_HAL_WDT_Close()
////////////////////////////////////////////////////////////////////////////////////////////////////

WatchDog::WatchDog()
{
    m_bEnable = false;
}

WatchDog::~WatchDog()
{
    close();
}

bool WatchDog::open()
{
    if (m_bEnable)
    {
        CDEBUG(DBG_COLOR_RED, "m_bEnable = %d", m_bEnable);
        return false;
    }

    if (0 != IPC_HAL_WDT_Open())
    {
        CDEBUG(DBG_COLOR_RED, "IPC_HAL_WDT_Open failed");
        return false;
    }

    if (0 != IPC_HAL_WDT_Enable())
    {
        CDEBUG(DBG_COLOR_RED, "IPC_HAL_WDT_Enable failed");
        return false;
    }

    m_bEnable = true;
    DEBUG("ok");
    return true;
}

bool WatchDog::setTimeOut(unsigned int u32Msec)
{
    if (m_bEnable == false)
    {
        CDEBUG(DBG_COLOR_RED, "m_bEnable = %d", m_bEnable);
        return false;
    }

    if (0 != IPC_HAL_WDT_SetTimeout(u32Msec))
    {
        CDEBUG(DBG_COLOR_RED, "IPC_HAL_WDT_SetTimeout %u failed", u32Msec);
        return false;
    }

    DEBUG("ok, u32Msec = %u", u32Msec);
    return true;
}

bool WatchDog::reset()
{
    if (m_bEnable == false)
    {
        CDEBUG(DBG_COLOR_RED, "m_bEnable = %d", m_bEnable);
        return false;
    }

    if (0 != IPC_HAL_WDT_Reset())
    {
        CDEBUG(DBG_COLOR_RED, "IPC_HAL_WDT_Reset failed");
        return false;
    }

    DEBUG("ok");
    return true;
}

bool WatchDog::feed()
{
    if (m_bEnable == false)
    {
        CDEBUG(DBG_COLOR_RED, "m_bEnable = %d", m_bEnable);
        return false;
    }

    if (0 != IPC_HAL_WDT_Feed())
    {
        CDEBUG(DBG_COLOR_RED, "IPC_HAL_WDT_Feed failed");
        return false;
    }

    return true;
}

bool WatchDog::close()
{
    if (m_bEnable == false)
    {
        CDEBUG(DBG_COLOR_RED, "m_bEnable = %d", m_bEnable);
        return false;
    }

    if (0 != IPC_HAL_WDT_Disable())
    {
        CDEBUG(DBG_COLOR_RED, "IPC_HAL_WDT_Disable failed");
        return false;
    }

    if (0 != IPC_HAL_WDT_Close())
    {
        CDEBUG(DBG_COLOR_RED, "IPC_HAL_WDT_Close failed");
        return false;
    }

    m_bEnable = false;
    DEBUG("ok");
    return true;
}
