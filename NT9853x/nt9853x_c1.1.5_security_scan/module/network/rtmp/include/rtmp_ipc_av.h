#ifndef __RTMP_IPC_AV_H__
#define __RTMP_IPC_AV_H__
#if defined(_SUPPORT_RTMP_)

#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/select.h>
#include <string.h>
#include <vector>
#include <iostream>
#include <fstream>
#include <pthread.h>
#include <mutex>
#include <map>
#include <string.h>
#include "sgglobal.h"
#include "timerpool.h"
#include "commondebug.h"

#include <boost/enable_shared_from_this.hpp>

#include <malloc.h>
#include "sglist.h"
#include "sgvector.h"
#include <hl/mutex.h>
#include <rs_buffer/rs_buffer.h>
#include "rs_securec.h"

#include "rtmp_push_impl.h"


class Rtmp_push_av : boost::enable_shared_from_this<Rtmp_push_av>
{
public:
    Rtmp_push_av();
    ~Rtmp_push_av();

	static Rtmp_push_av* Instance() {static Rtmp_push_av s_obj; return &s_obj;}

	int startRtmp();
	int stopRtmp();
	void reStartRtmp();
	void RtmpControl();
	void openRtmp_cb(int res, int chn);

	int m_refreshRtmp;
	int m_stopstream;

private:
	int m_bRtmpState;
	int m_bRtmpTryConnCount;
	int m_bRtmpStartType;
};

#endif
#endif
