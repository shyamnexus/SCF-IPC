#pragma once

#include <boost/asio.hpp>
#include <functional>
#include <boost/format.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/function.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/make_shared.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/enable_shared_from_this.hpp>
#include <boost/typeof/typeof.hpp>

#include <string>
#include <iostream>

#include <hl/strand.h>
#include <hl/net_driver.h>

namespace ddns
{
	struct __ddns;
	typedef ho::net_service2<__ddns> ddns_service;

	struct hypeddns_param
	{
		std::string token;
		std::string user;
		std::string pass;
		std::string url;
		bool is_cacert_pem;
		std::string cacert_pem_path;
		std::function<void(bool)> callback;
		unsigned int time_out; //second
	};

	class hypeddns : public hl::strand::cpu,public boost::enable_shared_from_this<hypeddns>, public boost::asio::coroutine
	{
		bool _dead;
		hypeddns_param _hp;
		bool _is_ipv4;

		boost::asio::steady_timer _timer;
		boost::asio::ip::tcp::resolver _resolver;
		boost::asio::ssl::context _ctx;
		boost::asio::ssl::stream<boost::asio::ip::tcp::socket> _socket;

		std::string _send_buffer;
		char _recv_buffer[4096];
		size_t _recv_len;

		void ssl_connect()
		{
			if (_is_ipv4)
				_resolver.async_resolve("api.hypedns.com", "443", std::bind(&hypeddns::connect, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			else
				_resolver.async_resolve("api6.hypedns.com", "443", std::bind(&hypeddns::connect, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
		}

		void connect(const boost::system::error_code& error, const boost::asio::ip::tcp::resolver::results_type& endpoints)
		{
			if (error || endpoints.empty())
			{
				printf("[%s]<%d>:async resolve fail : %s\n", __FUNCTION__, __LINE__, error.message().c_str());
				close();
				return;
			}

			if (!_is_ipv4)
			{
				BOOST_AUTO(it, endpoints.begin());
				for (; it != endpoints.end(); it++)
				{
					if (it->endpoint().protocol() == boost::asio::ip::tcp::v6())
						break;
				}

				if (it == endpoints.end())
				{
					printf("[%s]<%d>:async resolve fail : IPv6 host not found\n", __FUNCTION__, __LINE__);
					close();
					return;
				}
			}
			
			if (_hp.is_cacert_pem)
			{
				boost::system::error_code e;
				_ctx.load_verify_file(_hp.cacert_pem_path, e);
				if (e)
				{
					printf("[%s]<%d>: load verify file ca.pem fail : %s\n", __FUNCTION__, __LINE__, e.message().c_str());
					close();
					return;
				}

				_socket.set_verify_mode(boost::asio::ssl::verify_peer);
				if (_is_ipv4)
					_socket.set_verify_callback(boost::asio::ssl::rfc2818_verification("api.hypedns.com"));
				else
					_socket.set_verify_callback(boost::asio::ssl::rfc2818_verification("api6.hypedns.com"));

			}

			boost::asio::async_connect(_socket.lowest_layer(), endpoints, std::bind(&hypeddns::go, shared_from_this(),std::placeholders::_1, 0));
		}

		void on_timer()
		{
			if (_dead)
				return;

			printf("[%s]<%d>: hypeddns up time out\n", __FUNCTION__, __LINE__);
			close();
		}

		void close()
		{
			if (_dead)
				return;

			_dead = true;
			_timer.cancel();
			_socket.lowest_layer().close();

			if (_hp.callback)
			{
				_hp.callback(false);
				_hp.callback = NULL;
			}
		}

#include <boost/asio/yield.hpp>
		void go(const boost::system::error_code& error_code = boost::system::error_code(), size_t bytes_transferred = 0)
		{
			if (_dead)
			{
				close();
				return;
			}

			if (error_code)
			{
				printf("[%s]<%d>: error_code : %s\n", __FUNCTION__, __LINE__, error_code.message().c_str());
				close();
				return;
			}

			reenter(this)
			{
				_timer.expires_after(std::chrono::seconds(_hp.time_out));
				_timer.async_wait(std::bind(&hypeddns::on_timer, shared_from_this()));

				yield ssl_connect();
				yield _socket.async_handshake(boost::asio::ssl::stream_base::client, std::bind(&hypeddns::go, shared_from_this(), std::placeholders::_1, 0));

				{
					std::string body;
					body = "token=" + _hp.token + "&user=" + _hp.user + "&pass=" + _hp.pass + "&url=" + _hp.url;
					boost::format fmt = boost::format("%s") % body.size();
					_send_buffer.append("POST / HTTP/1.1\r\n");
					if (_is_ipv4)
						_send_buffer.append("Host: api.hypedns.com\r\n");
					else
						_send_buffer.append("Host: api6.hypedns.com\r\n");

					_send_buffer.append("content-type: application/x-www-form-urlencoded\r\n")
						.append("Content-Length: ").append(fmt.str()).append("\r\n\r\n").append(body);

					printf("[%s]<%d>: hypeddns send :\n%s\n", __FUNCTION__, __LINE__, _send_buffer.c_str());
				}
				yield boost::asio::async_write(_socket, boost::asio::buffer(_send_buffer), std::bind(&hypeddns::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));

				for (;;)
				{
					yield _socket.async_read_some(boost::asio::buffer((char*)_recv_buffer + _recv_len, 4096 - _recv_len), 
						std::bind(&hypeddns::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));

					_recv_len += bytes_transferred;
					if (_recv_len >= 4096)
					{
						printf("[%s]<%d>: recv msg too length\n", __FUNCTION__, __LINE__);
						close();
						return;
					}

					*(_recv_buffer + _recv_len) = '\0';

					{
						char *p = strstr(_recv_buffer, "\r\n\r\n");
						if (!p)
							continue;

						if (_recv_len > (size_t)(p  + 4 - _recv_buffer))
						{
							printf("[%s]<%d>: hypeddns recv :\n%s\n", __FUNCTION__, __LINE__, _recv_buffer);
							char *r = strstr(_recv_buffer, "\r\n\r\n");
							if (*(r + 4) == '0')
								_hp.callback(true);
							else
								_hp.callback(false);

							_hp.callback = NULL;
							close();
							break;
						}
					}
				}
			}
		}
#include <boost/asio/unyield.hpp>

		static void up(const hypeddns_param& hp, bool is_ipv4)
		{
			boost::make_shared<hypeddns>(hp, is_ipv4)->go();
		}

	public:
		hypeddns(const hypeddns_param& hp, bool is_ipv4) : _dead(false), _hp(hp), _is_ipv4(is_ipv4), 
			_timer(get_strand()), _resolver(get_strand()), _ctx(boost::asio::ssl::context::sslv23), _socket(get_strand(), _ctx)
		{
			printf("[%s]<%d>: start hypeddns ipv%d up\n", __FUNCTION__, __LINE__, _is_ipv4? 4 : 6);

			memset(_recv_buffer, 0, 4096);
			_recv_len = 0;

			const char *p = NULL;
			if (_is_ipv4)
				p = "api.hypedns.com";
			else
				p = "api6.hypedns.com";

			if (!SSL_set_tlsext_host_name(_socket.native_handle(), p))
				printf("[%s]<%d>: SSL_set_tlsext_host_name fail\n", __FUNCTION__, __LINE__);
		}

		static void ipv4_up(const hypeddns_param& hp)
		{
			ddns_service::async_call(std::bind(&up, hp, true));
		}

		static void ipv6_up(const hypeddns_param& hp)
		{
			ddns_service::async_call(std::bind(&up, hp, false));
		}
	};
}
