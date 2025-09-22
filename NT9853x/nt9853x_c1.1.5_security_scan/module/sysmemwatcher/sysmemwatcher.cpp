#include "sysmemwatcher.h"
#include "timerpool.h"
#include "cmder.h"
#include "commondebug.h"
#include <functional>
#include <fstream>
#include <stdint.h>
#include "commondebug.h"
#include "mainthread.h"

void SysMemWatcher::Init()
{
    m_s32TimerId = TimerPool::startTimer(500, std::bind(&SysMemWatcher::_checkMemory, this));
	/*int ret = access("test", F_OK);
	if(ret == -1)
	{
		ret = mkfifo("test", 0664);
		if(ret == -1)
		{
			DEBUG("mkfifo failed\n");
		}

		int fd = open("test", O_WRONLY);
		if(fd == -1)
		{
			DEBUG("open failed\n");
		}
	}*/
}

void SysMemWatcher::DeInit()
{
    if(m_s32TimerId > 0)
    {
        TimerPool::killTimer(m_s32TimerId);
        m_s32TimerId = 0;
    }
}

void SysMemWatcher::_getMemInfo(int mem[], int memberCnt)
{
    std::ifstream f("/proc/meminfo");
    if (!f)
	{
        for (int i = 0; i < memberCnt; i++)
		{
            mem[i] = 0;
		}
		
		CDEBUG(DBG_COLOR_RED, "open /proc/meminfo failed");
        return;
    }

    int rowCnt = 0;
    std::string line;
    while (std::getline(f, line))
	{
        sscanf(line.c_str(), "%*s%u", &mem[rowCnt++]);
        if (rowCnt >= memberCnt)
		{
            break;
		}
	}
}

void SysMemWatcher::_checkMemory()
{
	if (m_bClearing)
	{
		return;
	}
	
    int32_t mem[RT_Count];
    _getMemInfo(mem, RT_Count);
     static unsigned char u8RebootCount = 0;
    
    if (mem[RT_Available] <= 5 * 1024)
    {
        CDEBUG(DBG_COLOR_RED, "Memory too low, free:%dKB, available:%dKB, buffers:%dKB, cached:%dKB", 
                                mem[RT_Free], mem[RT_Available], mem[RT_Buffers], mem[RT_Cached]);

        if (u8RebootCount++ >= 3)
        {
            MainThread::Instance()->RebootSystem();
        }
    }
    else if (u8RebootCount > 0)
    {
        u8RebootCount = 0;
    }


    /* 1、      10MB buffer cache                (free)     
 
 
     */
	#if defined(_SDK_NT98525_)
	const int minFreeMem1 = 16 * 1024;
	#else
	const int minFreeMem1 = 10 * 1024;
	#endif
    if (mem[RT_Free] >= minFreeMem1)
	{
        return;
	}
	
	#if defined(_SDK_NT98525_)
	const int minFreeMem2 = 12 * 1024;
	#else
	const int minFreeMem2 = 1.5 * 1024;
	#endif
    if (mem[RT_Free] >= minFreeMem2)
    {
        int lastBufCache = mMemInfo[RT_Buffers] + mMemInfo[RT_Cached];
        int nowBufCache = mem[RT_Buffers] + mem[RT_Cached];
        if (nowBufCache - lastBufCache < mem[RT_Free] / 3)
		{
            return;
		}
	}

    {
		m_bClearing = true;
		Cmder::system("free");
		Cmder::system("echo 3 > /proc/sys/vm/drop_caches");
		Cmder::system("free");
    }

    _getMemInfo(mMemInfo, RT_Count);
	
	m_bClearing = false;

#if 0
    CDEBUG(DBG_COLOR_YELLOW,"(before drop_caches): free:%dKB, available:%dKB, buffers:%dKB, cached:%dKB", 
                                mem[RT_Free], mem[RT_Available], mem[RT_Buffers], mem[RT_Cached]);
    CDEBUG(DBG_COLOR_GREEN,"(after drop_caches): free:%dKB, available:%dKB, buffers:%dKB, cached:%dKB", 
                                mMemInfo[RT_Free], mMemInfo[RT_Available], mMemInfo[RT_Buffers], mMemInfo[RT_Cached]);
#endif
}


