#pragma once

#include <boost/make_shared.hpp>
#include <hl/http/server_detail/connection.h>
#include <onvif/server.h>
namespace hl_onvif
{
	
	void server::acceptor_handle(const hl::socket::ptr& sock)
	{
		boost::make_shared<hl::http::server::__detail::connection>(sock)->start();
	}

	server::server() : character_match1("POST /onvif/"), character_match2("GET /onvif/")
	{

	}

	void server::start(unsigned short http_port)
	{
		HL_STRAND_ENSURE(&server::start, this, http_port);

		hl::protocol_adapter::instance().register_handle(character_match1, HL_STRAND_BIND(&server::acceptor_handle, this, std::placeholders::_1), http_port);
		hl::protocol_adapter::instance().register_handle(character_match2, HL_STRAND_BIND(&server::acceptor_handle, this, std::placeholders::_1), http_port);
	}

	void server::stop(unsigned short http_port)
	{
		HL_STRAND_ENSURE(&server::stop, this, http_port);
		hl::protocol_adapter::instance().unregister_handle(character_match1, http_port);
		hl::protocol_adapter::instance().unregister_handle(character_match2, http_port);
	}
}
