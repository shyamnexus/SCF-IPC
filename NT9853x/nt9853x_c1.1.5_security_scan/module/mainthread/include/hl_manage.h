#ifndef _HL_MANAGE_H_
#define _HL_MANAGE_H_

#include <hl/certificate_manager.h>
#include <hl/http/server_detail/connection.h>
#include <hl/http/server.h>
#include "ioservice_pool.h"

class hl_manage
{
public:
	static hl_manage& instance(){static hl_manage obj;return obj;}
    void CertificateChangeCb(const hl::certificate::certificate_info& certificate_info);
#ifndef _SDK_FLASH_8M_
	hl::http::server::config_opt	m_topt;
#endif

#ifdef _SUPPORT_NETWORK_P2PPUSH_
	#ifdef USE_IOSERVICE_POOL
			boost::asio::steady_timer m_HandleTimer;
	#endif
#endif

private:
	hl_manage()
#ifdef _SUPPORT_NETWORK_P2PPUSH_
#ifdef USE_IOSERVICE_POOL
    : m_HandleTimer(IoSThreadPool::get_io_service())
#endif
#endif
	{}
};


#endif
