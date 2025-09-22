#pragma once
#include <hl/strand.h>
#include <hl/protocol_adapter.h>
namespace private_protocol
{
	namespace __detail
	{
		class private_stream_service : public hl::strand::cpu
		{
			bool _old_http_switch;
			unsigned short _old_http_port = 0;
			bool _old_https_switch;
			unsigned short _old_https_port = 0;
			void start_single_link(const hl::socket::ptr& es_sock);
		public:
			private_stream_service();
			void start(bool http_switch, unsigned short http_port, bool https_switch, unsigned short https_port);
			void stop(bool http, bool https);
		};
	}
	inline  __detail::private_stream_service& server()
	{
		static __detail::private_stream_service s_instance;
		return s_instance;
	}
}