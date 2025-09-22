#pragma once
#include <iostream>
namespace onvif
{
	namespace discovery
	{
		struct match_param_comm
		{
			std::string ip;
			std::string mask;
			std::string xaddrs;
			std::string scopes;
			std::string endpoint;
			bool operator!=(const match_param_comm& m) const
			{
				return !(xaddrs == m.xaddrs && scopes == m.scopes);
			}
		};
		struct match_param
		{
			match_param_comm v4;
			match_param_comm v6;
		};

		class server : public std::enable_shared_from_this<server>, public hl::strand::cpu
		{
			class impl;
			unsigned int _metadata_version;
			std::shared_ptr<impl> _impl_v4;
			std::shared_ptr<impl> _impl_v6;
			match_param _match_param;
			void start_v4(const match_param& param);
			void start_v6(const match_param& param);
			void on_close(bool);
			void on_timer(bool);
			boost::asio::steady_timer _timer;
			
		public:
			server();
			void start(const match_param& param, bool support_ipv6);
			void hello(const match_param& param);
			void bye();
			void stop();
			void set_metadata_version();
			std::string metadata_version();
		};
	}
}