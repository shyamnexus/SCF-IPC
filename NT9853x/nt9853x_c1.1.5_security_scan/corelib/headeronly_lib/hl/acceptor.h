#pragma once

#include <boost/asio.hpp>
#include <boost/format.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/smart_ptr.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/logic/tribool.hpp>

#include <hl/mutex.h>
#include <hl/socket.h>
#include <hl/strand.h>
#include <hl/smart_buffer.h>
#include <hl/ipchg_notify.h>
#include <hl/certificate_manager.h>

#include <string>
#include <iostream>
#include <stdexcept>

#ifndef BOOST_PP_LOCAL_LIMITS
#define BOOST_PP_LOCAL_LIMITS (0, 19)
#define BOOST_PP_LOCAL_MACRO(n) \
    HL_PP_ENUM_TEMPLATE(n, typename Arg) \
    inline void __ACCEPTORT_DBG_I(const std::string& module, int line,  BOOST_PP_IF(n, const std::string &f, const std::string &f = "")  BOOST_PP_COMMA_IF(n) BOOST_PP_ENUM_BINARY_PARAMS(n, Arg, const& arg)) \
        { \
			std::cout << (boost::format("<%1%> [%2%] : ") % module % line).str() + (boost::format(f) HL_PP_ENUM_PARAMS(n, % arg)).str() + "\n"; \
        }

#include BOOST_PP_LOCAL_ITERATE()

#endif

#define ACCEPTOR_DBG(...)  __ACCEPTORT_DBG_I("HL::ACCEPTOR", __LINE__, ##__VA_ARGS__)

namespace hl
{
	class acceptor : public hl::strand::cpu, public boost::enable_shared_from_this<acceptor>
	{
	public:
		typedef hl::strand::callback<void(const socket::ptr&)> acceptor_callback_type;

	private:
		class server : public hl::strand::cpu, public boost::enable_shared_from_this<server>
		{
			bool _dead;
			bool _is_internal;
			unsigned short _port;
			std::string _ip;

			boost::shared_ptr<boost::asio::ip::tcp::acceptor> _acceptor;
			acceptor_callback_type _cb;
			boost::asio::steady_timer _timer;

			void on_accept(const boost::system::error_code& ec, const socket::ptr& esock)
			{
				if (_dead)
				{
					esock->close();
					return;
				}

				if (ec || !esock->get_base_info() || esock->is_max_connection_count())
					esock->close();
				else
				{
					esock->start_security_timer();
					_cb(esock);
				}

				accept();
			}

			void accept()
			{
				socket::ptr sock = socket::create();
				_acceptor->async_accept(sock->get_sock(), HL_STRAND_BIND(&server::on_accept, shared_from_this(), std::placeholders::_1, sock));
			}

			void go()
			{
				if (_dead)
					return;

				boost::asio::ip::tcp::endpoint endp(boost::asio::ip::address::from_string(_ip), _port);

				try
				{
					_acceptor = boost::make_shared<boost::asio::ip::tcp::acceptor>(get_strand(), endp);
					ACCEPTOR_DBG("acceptor ok; ip: %1%, port : %2%", _ip, _port);
				}
				catch (const boost::system::system_error& err)
				{
					if (endp.address().is_v4())
						ACCEPTOR_DBG("acceptor:%1%; ip: %2%, port : %3%", err.what(), _ip, _port);

					_timer.expires_after(boost::asio::chrono::seconds(5));
					_timer.async_wait(HL_STRAND_BIND(&server::go, shared_from_this()));
					return;
				}

				accept();
			}

		public:
			server(bool is_internal, const std::string& ip, unsigned short port, const acceptor_callback_type& cb)
				: _dead(false), _is_internal(is_internal), _port(port), _ip(ip), _cb(cb), _timer(get_strand())
			{

			}

			void start()
			{
				HL_STRAND_ENSURE(&server::start, shared_from_this());
				go();
			}

			void stop()
			{
				HL_STRAND_ENSURE(&server::stop, shared_from_this());
				if (_dead)
					return;

				_dead = true;

				if (_acceptor)
				{
					_acceptor->close();
					_acceptor.reset();
				}
				
				_timer.cancel();
				_cb = NULL;
			}
		};

		typedef boost::shared_ptr<server> server_ptr;


		bool _dead;
		bool _is_internal;
		unsigned short _port;

		boost::shared_ptr<void> _register_ip_id;
		acceptor_callback_type _cb;

		struct servers
		{
			std::pair<std::string, server_ptr> servers_ipv4;
			std::pair<std::string, server_ptr> servers_ipv6;
			std::pair<std::string, server_ptr> servers_ipv6_link;
		};

		std::map<std::string, servers> _servers;

		void start_srever(const std::map<std::string, hl::extern_ips>& ips)
		{
			if (_dead)
				return;

			for (auto& n : ips)
			{
				if (_servers.find(n.first) == _servers.end())
				{
					_servers[n.first] = servers();
				}

				auto& if_server = _servers[n.first];

				if (n.second.ipv4 != if_server.servers_ipv4.first)
				{
					if (if_server.servers_ipv4.second)
						if_server.servers_ipv4.second->stop();

					if (n.second.ipv4.size())
					{
						if_server.servers_ipv4 = std::make_pair(n.second.ipv4, boost::make_shared<server>(_is_internal, n.second.ipv4, _port, _cb));
						if_server.servers_ipv4.second->start();
					}
				}

				if_server.servers_ipv4.first = n.second.ipv4;

				if (n.second.ipv6 != if_server.servers_ipv6.first)
				{
					if (if_server.servers_ipv6.second)
						if_server.servers_ipv6.second->stop();

					if (n.second.ipv6.size())
					{
						if_server.servers_ipv6 = std::make_pair(n.second.ipv6, boost::make_shared<server>(_is_internal, n.second.ipv6 + "%" + n.first, _port, _cb));
						if_server.servers_ipv6.second->start();
					}
				}

				if_server.servers_ipv6.first = n.second.ipv6;

				if (n.second.ipv6_link != if_server.servers_ipv6_link.first)
				{
					if (if_server.servers_ipv6_link.second)
						if_server.servers_ipv6_link.second->stop();

					if (n.second.ipv6_link.size())
					{
						if_server.servers_ipv6_link = std::make_pair(n.second.ipv6_link, boost::make_shared<server>(_is_internal, n.second.ipv6_link + "%" + n.first, _port, _cb));
						if_server.servers_ipv6_link.second->start();
					}
				}

				if_server.servers_ipv6_link.first = n.second.ipv6_link;
			}

			std::vector<std::string> delete_interface;

			for (auto& o : _servers)
				if (ips.find(o.first) == ips.end())
					delete_interface.emplace_back(o.first);

			for (auto& d : delete_interface)
			{
				auto s = _servers[d];
				if (s.servers_ipv4.second)
					s.servers_ipv4.second->stop();

				if (s.servers_ipv6.second)
					s.servers_ipv6.second->stop();

				if (s.servers_ipv6_link.second)
					s.servers_ipv6_link.second->stop();

				_servers.erase(d);
			}
		}

	public:
		acceptor(unsigned short port, bool is_internal, const acceptor_callback_type& cb)
			:  _dead(false), _is_internal(is_internal), _port(port), _cb(cb)
		{
				
		}

		void start()
		{
			HL_STRAND_ENSURE(&acceptor::start, shared_from_this());
			_register_ip_id = ipchg_notify::register_server(HL_STRAND_BIND(&acceptor::start_srever, shared_from_this(), std::placeholders::_1));
		}

		void stop()
		{
			HL_STRAND_ENSURE(&acceptor::stop, shared_from_this());

			if (_dead)
				return;

			_dead = true;
			ipchg_notify::unregister_server(_register_ip_id);

			for (auto& s : _servers)
			{
				if (s.second.servers_ipv4.second)
					s.second.servers_ipv4.second->stop();

				if (s.second.servers_ipv6.second)
					s.second.servers_ipv6.second->stop();

				if (s.second.servers_ipv6_link.second)
					s.second.servers_ipv6_link.second->stop();
			}

			_servers.clear();
			_cb = NULL;
		}

		typedef boost::shared_ptr<acceptor> ptr;

		static ptr create(unsigned short port, bool is_internal, const acceptor_callback_type& cb)
		{
			ptr p = boost::make_shared<acceptor>(port, is_internal, cb);
			p->start();
			return p;
		}
	};
}
