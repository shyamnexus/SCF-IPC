/********************************************************
  File name: main.cpp
  Author:wz gx
  Date: 2014/11/28
  Description: this is main function
********************************************************/
#include <boost/asio/impl/src.hpp>
#include <boost/asio/ssl/impl/src.hpp>
#ifdef _SUPPORT_RSBUFFER_DEBUG_
#include <rs_buffer/rs_buffer_stat.ipp>
#endif
#include <signal.h>
#include "mainthread.h"
#include "timerpool.h"
#include "sdkcp_manage.h"

#ifdef _SUPPORT_RSP2P_PROCESS_MODE_
#include <sys/types.h>  
#include <sys/wait.h>
#include <rs_p2p/online/online.h>
#include <src/format.cc>
#include <rs_p2p/common/log.h>
#include <errno.h>
#endif
#ifdef _SUPPORT_SYSTEM_MEM_WATCHER_
#include "sysmemwatcher.h"
#endif

RS_VOID SignalHander(RS_S32 signal)
{
	static RS_BOOL bExit = RS_FALSE;
	if(bExit == RS_FALSE)
	{
		DEBUG("application will exit by signal:%d,pid:%d", signal, getpid());
		bExit = RS_TRUE;
		MainThread::Instance()->StopMainThread();
        SdkCpManage::Instance()->DeInit();

		if(signal == SIGSEGV)
		{
			SIG_DFL(signal);
		}
		else
		{
			exit(1);
		}
	}
}

RS_VOID CaptureAllSignal()
{
	signal(SIGPIPE, SIG_IGN);
	signal(SIGTERM, SignalHander); /* killall */
	signal(SIGINT, SignalHander); /* Ctrl + c */
}

#ifdef _SUPPORT_RSP2P_PROCESS_MODE_
RS_S32 InitRSP2pProcess()
{
	pid_t ipt_pid = 0;
	
	if((ipt_pid = fork()) < 0)
	{
		printf("fork() failed: %s\r\n", strerror(errno));
		return -1;
	}
	else if(0 == ipt_pid)	// first child process
	{
		if((ipt_pid = fork()) < 0)
		{
			printf("fork() failed: %s\r\n", strerror(errno));
		}
		else if(0 == ipt_pid)	// second child process
		{
			fprintf(stderr, "\n\n");
			fprintf(stderr, "- ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ -\n");
			fprintf(stderr, "- ************************************************************ -\n");
			fprintf(stderr, "- ***** RsAgent 1.0.0 Date:%s,Time:%s ********* -\n", __DATE__, __TIME__);
			fprintf(stderr, "- ************************************************************ -\n");
			fprintf(stderr, "- ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ -\n\n");
			//rs_p2p::write_log::instance().start();
			rs_p2p::start(); 
			while (1)
			{
				sleep(1);
			}
		}
		_exit(0);
	}
	else	// parent process
	{
		if(ipt_pid != waitpid(ipt_pid, NULL, 0))
		{
			printf("waitpid error!\r\n");
		}
	}
	return 0;
}
#endif


void CheckNormalTimer(unsigned int tid)
{
	RS_U8 runStatus = MainThread::Instance()->getChkRun();
	DEBUG("Timepool public timer is running[%d]!!", runStatus);
}

RS_S32 main()
{
	CaptureAllSignal();

#ifdef _SUPPORT_RSP2P_PROCESS_MODE_
	InitRSP2pProcess();
#endif

#ifdef _SUPPORT_SYSTEM_MEM_WATCHER_
	SysMemWatcher::Instance()->Init();
#endif

	MainThread* pCMainThread = MainThread::Instance();
	pCMainThread->LoadConfig();	
	pCMainThread->InitSystem();

    TimerPool::startTimer(10*1000, CheckNormalTimer);

	pCMainThread->StartMainThread();
    pCMainThread->FeedDog();
	pCMainThread->Run();
	return 0;
}

