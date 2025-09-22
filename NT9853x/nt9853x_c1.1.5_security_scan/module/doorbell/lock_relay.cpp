#include "lock_relay.h"
#include "base_gpio.h"
#include "json_param_manage.h"
#include <sys/prctl.h>

using namespace Doorbell;


void LockRelay::Init()
{
#ifdef __PLATFORM_NT9853X__
    m_mapGpio[CHECK_E] = {3, 23};
    m_mapGpio[OPEN_E] = {3, 10};
    m_mapGpio[CLOSE_E] = {3, 9};
#else
    CDEBUG(DBG_COLOR_RED, "Not match");
    return;
#endif

    for (const auto &pair : m_mapGpio)
    {
        gpio::Instance()->SetDir(pair.second.u32Group, pair.second.u32Bit,
                                 (pair.first == CHECK_E) ? e_gpio_input : e_gpio_output);
    }

    
    m_bCheckThreadRun = true;
    if (false == m_CheckThreadObj.joinable())
        m_CheckThreadObj = std::thread(&LockRelay::CheckThread, this);

    DEBUG("ok");
}

static char g_s8Value = 0;


void LockRelay::OpenDoor()
{
    const IpcSysJsonPara::DoorLockParam_t *pstDoorLock = NULL;
    GetStructPtrM(pstDoorLock, IpcSysJsonPara::DoorLockParam_t, IpcSysJsonPara::TYPE_DOORLOCK);

    if (pstDoorLock)
    {
        auto iter1 = m_mapGpio.find(OPEN_E);
        if (iter1 != m_mapGpio.end())
        {
            gpio::Instance()->SetBit(iter1->second.u32Group, iter1->second.u32Bit, pstDoorLock->ExitButtonType ? 1 : 0);
            DEBUG("ok, ExitButtonType = %d", pstDoorLock->ExitButtonType);
        }

        auto iter2 = m_mapGpio.find(CLOSE_E);
        if (iter2 != m_mapGpio.end())
        {
            gpio::Instance()->SetBit(iter2->second.u32Group, iter2->second.u32Bit, pstDoorLock->LockStatus ? 0 : 1);
            DEBUG("ok, LockStatus = %d", pstDoorLock->LockStatus);
        }
    }
}


void LockRelay::CloseDoor()
{
    const IpcSysJsonPara::DoorLockParam_t *pstDoorLock = NULL;
    GetStructPtrM(pstDoorLock, IpcSysJsonPara::DoorLockParam_t, IpcSysJsonPara::TYPE_DOORLOCK);

    if (pstDoorLock)
    {
        auto iter1 = m_mapGpio.find(OPEN_E);
        if (iter1 != m_mapGpio.end())
        {
            gpio::Instance()->SetBit(iter1->second.u32Group, iter1->second.u32Bit, pstDoorLock->ExitButtonType ? 0 : 1);
            DEBUG("ok, ExitButtonType = %d", pstDoorLock->ExitButtonType);
        }

        auto iter2 = m_mapGpio.find(CLOSE_E);
        if (iter2 != m_mapGpio.end())
        {
            gpio::Instance()->SetBit(iter2->second.u32Group, iter2->second.u32Bit, pstDoorLock->LockStatus ? 1 : 0);
            DEBUG("ok, LockStatus = %d", pstDoorLock->LockStatus);
        }
    }
}


void LockRelay::CheckThread()
{
    prctl(PR_SET_NAME, (unsigned long)"LockRelayCheckThread", 0, 0, 0);

    unsigned int u32CurValue = 0, u32LastValue = 0;

    while (m_bCheckThreadRun)
    {
        auto iter = m_mapGpio.find(CHECK_E);
        if (iter != m_mapGpio.end())
        {
            gpio::Instance()->GetBit(iter->second.u32Group, iter->second.u32Bit, u32CurValue);
        }

        if (u32CurValue != u32LastValue)
        {
            const IpcSysJsonPara::DoorLockParam_t *pstDoorLock = NULL;
            GetStructPtrM(pstDoorLock, IpcSysJsonPara::DoorLockParam_t, IpcSysJsonPara::TYPE_DOORLOCK);

            if (pstDoorLock && (pstDoorLock->MagneticSensorType == u32CurValue))
            {
            }

            u32LastValue = u32CurValue;
        }

        usleep(500000);
    }
}
