#pragma once
#include <hl/protocol_adapter.h>
#include <hl/socket.h>
namespace hl_onvif
{
	class server : public hl::strand::cpu
	{
		void acceptor_handle(const hl::socket::ptr& sock);
		server();
		std::string character_match1;
		std::string character_match2;
	public:
		void start(unsigned short http_port);
		void stop(unsigned short http_port);
		static server& instance()
		{
			static server o_o;
			return o_o;
		}
	};
}