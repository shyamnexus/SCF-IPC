#include "soft_dog.h"
#include "mainthread.h"
#include "systimemanage.h"
#include "json_param_manage.h"
#include "log.h"
#include "mainthread.h"


void SoftDog::Init()
{
    if (m_bThreadRun || (false == m_ThreadObj.joinable()))
    {
        return;
    }

    m_bThreadRun = true;
    m_ThreadObj = std::thread(std::bind(&SoftDog::Thread, this));
    m_ThreadObj.detach();

    DEBUG("OK");
}


void SoftDog::DeInit()
{
    m_bThreadRun = false;
    DEBUG("OK");
}


void SoftDog::Thread()
{
    prctl(PR_SET_NAME, (unsigned long)"SoftDogThread", 0, 0, 0);

    unsigned int u32CurSec = 0, u32TimeOutSec = 180;
    if (pIpcJParmManage().getFuncSwitch()->FtpUpgradeEnable)
    {
        u32TimeOutSec = 900;
    }

    const char *ps8Str[] = {"IRCUT_PROCESS", "RSBUFFER_MAIN_WRITER", "RSBUFFER_SUB_WRITER"};

    while (m_bThreadRun)
    {
        u32CurSec = SysTimeManage::GetClockMonotonicSec();

        for (int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
        {
            for (const auto &pair : m_mapLastFeedSec[s32Chn])
            {
                if (u32CurSec - pair.second >= u32TimeOutSec)
                {
                    CDEBUG(DBG_COLOR_RED, "[CH%d] <%s> has been stoped for %u [%u, %u] seconds, System will reboot in 2 seconds ...",
                           s32Chn + 1, ps8Str[pair.first], u32TimeOutSec, pair.second, u32CurSec);

                	switch (pair.first)
                    {
                    	case 1:
                    		MainThread::Instance()->m_sysLogInfoType = (int)E_SYS_LOGINFO_TYPE_MainStreamException;
                    		break;
                    	case 2:
                    		MainThread::Instance()->m_sysLogInfoType = (int)E_SYS_LOGINFO_TYPE_SubStreamException;
                    		break;
                    	default:
                    		break;
                    }

                    MainThread::Instance()->DelayRebootSystem(2);

                    m_bThreadRun = false;
                    break;
                }
            }
        }

        sleep(1);
    }
}
 void SoftDog::Feed(SoftDogType_E eType, int s32Chn)
{
    m_mapLastFeedSec[s32Chn][eType] = SysTimeManage::GetClockMonotonicSec();
}
