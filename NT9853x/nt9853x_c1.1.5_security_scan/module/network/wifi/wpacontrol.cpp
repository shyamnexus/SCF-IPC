#ifdef _SUPPORT_NETWORK_WIFI_56X_

#include "wpacontrol.h"
#include "commondebug.h"
#include "rs_securec.h"
#include <unistd.h>
#include <time.h>
#include <fcntl.h>
#include <errno.h>
#include <arpa/inet.h>

bool WpaControl::Open(const std::string sPath)
{
    if(sPath.empty())
    {
        CDEBUG(DBG_COLOR_RED, "sPath is empty");
        return false;
    }
    
	static int s32Counter = 0;
	int s32TryTimes = 0;

    if(m_pstWpaCtrl)
    {
        free(m_pstWpaCtrl);
        m_pstWpaCtrl = NULL;
    }
    
	m_pstWpaCtrl = (WpaCtrl_S *)malloc(sizeof(WpaCtrl_S));
	if (m_pstWpaCtrl == NULL)
	{
	    CDEBUG(DBG_COLOR_RED, "malloc failed, err:%s", strerror(errno));
		return false;
	}

	rs_memset_s(m_pstWpaCtrl, sizeof(WpaCtrl_S), 0, sizeof(WpaCtrl_S));

    if (sPath.size() >= sizeof(m_pstWpaCtrl->dest.sun_path))
    {
        CDEBUG(DBG_COLOR_RED, "[strlen(ps8Path) = %d] >= [sizeof(m_pstWpaCtrl->dest.sun_path) = %d]", sPath.size(), sizeof(m_pstWpaCtrl->dest.sun_path));
        free(m_pstWpaCtrl);
        m_pstWpaCtrl = NULL;
        return false;
    }

	m_pstWpaCtrl->s = socket(PF_UNIX, SOCK_DGRAM, 0);
	if (m_pstWpaCtrl->s < 0)
	{
	    CDEBUG(DBG_COLOR_RED, "socket failed, err:%s", strerror(errno));
		free(m_pstWpaCtrl);
        m_pstWpaCtrl = NULL;
		return false;
	}

	m_pstWpaCtrl->local.sun_family = AF_UNIX;
	s32Counter++;
	
try_again:
	rs_sprintf_s(m_pstWpaCtrl->local.sun_path, sizeof(m_pstWpaCtrl->local.sun_path), "/tmp/wpa_ctrl_%d-%d", getpid(), s32Counter);
	
	s32TryTimes++;
	
	if (bind(m_pstWpaCtrl->s, (struct sockaddr *)&m_pstWpaCtrl->local, sizeof(m_pstWpaCtrl->local)) < 0)
	{
		if (errno == EADDRINUSE && s32TryTimes < 2)
		{
			/*
			 * getpid() returns unique identifier for this instance
			 * of wpa_ctrl, so the existing socket file must have
			 * been left by unclean termination of an earlier run.
			 * Remove the file and try again.
			 */
			unlink(m_pstWpaCtrl->local.sun_path);
			goto try_again;
		}
		
		close(m_pstWpaCtrl->s);
		free(m_pstWpaCtrl);
        m_pstWpaCtrl = NULL;
		CDEBUG(DBG_COLOR_RED, "bind failed");
		return false;
	}

    m_pstWpaCtrl->dest.sun_family = AF_UNIX;
    rs_strncpy_s(m_pstWpaCtrl->dest.sun_path, sizeof(m_pstWpaCtrl->dest.sun_path), sPath.c_str(), sizeof(m_pstWpaCtrl->dest.sun_path)-1);
    
	if (connect(m_pstWpaCtrl->s, (struct sockaddr *) &m_pstWpaCtrl->dest, sizeof(m_pstWpaCtrl->dest)) < 0)
	{
		close(m_pstWpaCtrl->s);
		unlink(m_pstWpaCtrl->local.sun_path);
		free(m_pstWpaCtrl);
        m_pstWpaCtrl = NULL;
		CDEBUG(DBG_COLOR_RED, "connect failed");
		return false;
	}

	/*
	 * Make socket non-blocking so that we don't hang forever if
	 * target dies unexpectedly.
	 */
	int flags = fcntl(m_pstWpaCtrl->s, F_GETFL);
	if (flags >= 0)
	{
		flags |= O_NONBLOCK;
		
		if (fcntl(m_pstWpaCtrl->s, F_SETFL, flags) < 0)
		{
		    CDEBUG(DBG_COLOR_RED, "fcntl failed, err:%s", strerror(errno));
		}
	}

    DEBUG("Open %s ok", sPath.c_str());
	return true;
}

void WpaControl::Close()
{
    if(!m_pstWpaCtrl)
    {
        CDEBUG(DBG_COLOR_RED, "m_pstWpaCtrl is null");
        return;
    }

    unlink(m_pstWpaCtrl->local.sun_path);
    
	if (m_pstWpaCtrl->s >= 0)
	{
		close(m_pstWpaCtrl->s);
	}
	
	free(m_pstWpaCtrl);
	m_pstWpaCtrl = NULL;
    DEBUG("Close ok");
}

bool WpaControl::Request(const std::string sCmd, std::string &sReply)
{
    if(!m_pstWpaCtrl || sCmd.empty())
    {
        CDEBUG(DBG_COLOR_RED, "param error");
        return false;
    }

    struct timeval tv {};
	time_t started_at = time(NULL);
	fd_set rfds;
	errno = 0;
	
retry_send:
	if (send(m_pstWpaCtrl->s, sCmd.c_str(), sCmd.size(), 0) < 0)
	{
		if (errno == EAGAIN || errno == EBUSY || errno == EWOULDBLOCK)
		{
			/*
			 * Must be a non-blocking socket... Try for a bit
			 * longer before giving up.
			 */
			
			time_t n = time(NULL);
			if (n > started_at + 5)
			{
				goto send_err;
			}
			
			sleep(1);
			goto retry_send;
		}
		
	send_err:
        return false;
	}

	while (1)
	{
		tv.tv_sec = 10;
		tv.tv_usec = 0;
		FD_ZERO(&rfds);
		FD_SET(m_pstWpaCtrl->s, &rfds);
		
		int ret = select(m_pstWpaCtrl->s + 1, &rfds, NULL, NULL, &tv);
		if (ret < 0)
		{
            CDEBUG(DBG_COLOR_RED, "select failed, ret = %d", ret);
            return false;
		}

		if (FD_ISSET(m_pstWpaCtrl->s, &rfds))
		{
            char *ps8Reply = (char *)malloc(10240);
            if(ps8Reply == NULL)
            {
                CDEBUG(DBG_COLOR_RED, "malloc failed");
                return false;
            }

			ret = recv(m_pstWpaCtrl->s, ps8Reply, 10240, 0);
			if (ret < 0)
			{
			    sReply = ps8Reply;
			    free(ps8Reply);
			    ps8Reply = NULL;
                CDEBUG(DBG_COLOR_RED, "recv failed, ret = %d", ret);
                return false;
			}

			if (ret > 0 && ps8Reply[0] == '<')
			{
				/* This is an unsolicited message from
				 * wpa_supplicant, not the ps8Reply to the
				 * request. Use msg_cb to report this to the
				 * caller. */
				continue;
			}
			
            sReply = ps8Reply;
            free(ps8Reply);
            ps8Reply = NULL;
			break;
		}
		else
		{
            return false;
		}
	}
	
	return true;
}

#endif

