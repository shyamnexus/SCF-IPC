#ifdef _SUPPORT_NFC_

#include "nfc_manage.h"
#include "commondebug.h"
#include "systimemanage.h"
#ifdef __PLATFORM_NT9853X__
#include "nfc_fm17622.h"
#endif
#include <sys/prctl.h>
#include <unistd.h>


void NfcManage::Init()
{
    
#ifdef __PLATFORM_NT9853X__
    if (false == nfc_fm17622::Init())
#endif
    {
        CDEBUG(DBG_COLOR_RED, "Init failed");
        return;
    }

    
    m_bThreadRun = true;
    if (false == m_ThreadObj.joinable())
    {
        m_ThreadObj = std::thread(&NfcManage::Thread, this);
    }

    DEBUG("ok");
}


void NfcManage::DeInit()
{
    
    m_bThreadRun = false;
    if (m_ThreadObj.joinable())
    {
        m_ThreadObj.join();
    }

    
#ifdef __PLATFORM_NT9853X__
    if (false == nfc_fm17622::DeInit())
#endif
    {
        CDEBUG(DBG_COLOR_RED, "DeInit failed");
    }

    DEBUG("ok");
}
 unsigned int NfcManage::Read(unsigned char u8TimeOutSec)
{
    
    m_bThreadRun = false;
    if (m_ThreadObj.joinable())
    {
        m_ThreadObj.join();
    }

    unsigned int u32Data = 0, u32StartSec = SysTimeManage::GetClockMonotonicSec();

    while (1)
    {
        if (SysTimeManage::GetClockMonotonicSec() - u32StartSec >= u8TimeOutSec)
        {
            CDEBUG(DBG_COLOR_RED, "Time out, u8TimeOutSec = %d", u8TimeOutSec);
            break;
        }

        
#ifdef __PLATFORM_NT9853X__
        u32Data = nfc_fm17622::ReadData();
#endif

        if (u32Data)
        {
            CDEBUG(DBG_COLOR_GREEN, "%u", u32Data);
            break;
        }

        usleep(100000);
    }

    
    m_bThreadRun = true;
    if (false == m_ThreadObj.joinable())
    {
        m_ThreadObj = std::thread(&NfcManage::Thread, this);
    }

    return u32Data;
}


void NfcManage::Thread()
{
    prctl(PR_SET_NAME, (unsigned long)"NfcThread", 0, 0, 0);

    while (m_bThreadRun)
    {
#ifdef __PLATFORM_NT9853X__
        unsigned int u32Data = nfc_fm17622::ReadData();
#endif

        if (u32Data)
            CDEBUG(DBG_COLOR_GREEN, "%u", u32Data);

        sleep(1);
    }
}

#endif
