#pragma once

#include <hl/strand.h>
#include <hl/net_driver.h>
#include <ddns/detail/ddns_dbg.h>
#include <ddns/detail/base64.h>

#include <boost/asio.hpp>
#include <functional>
#include <boost/format.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/function.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/make_shared.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/enable_shared_from_this.hpp>

#include <string>
#include <iostream>

#define LLDDNS_DBG(...) DDNS_DBG("LLDDNS", ##__VA_ARGS__)

namespace ddns
{
	struct __ddns;
	typedef ho::net_service2<__ddns> ddns_service;

	struct lilin_ddns_param
	{
		std::string account;
		std::string password;
		std::string hostname;
		std::string local_ip;
		std::string extern_ip;		// optional
		unsigned short extern_port;	// optional
		std::string mac;
		std::string rec_period;	// optional
		std::string istatus;	// optional
		std::string systime;	// optional
		bool is_cacert_pem;
		std::string cacert_pem_path;
		std::function<void(const std::string&)> callback;
		unsigned int time_out; //second
	};

	// error code
	// "net error"  �������
	// "time out"   ���³�ʱ
	// "recv error" ���ճ���
	// "no ca.pem"  û��֤��
	// "Authorization fail" �û������������
	// "Status: XXXX"       ���������صĴ���

	namespace __ddns_detail
	{
		class lilin_ddns : public hl::strand::cpu ,public boost::enable_shared_from_this<lilin_ddns>, public boost::asio::coroutine
		{
			bool _dead;

			lilin_ddns_param _hp;
			std::string _host;

			boost::asio::steady_timer _timer;
			boost::asio::ip::tcp::resolver _resolver;
			boost::asio::ssl::context _ctx;
			boost::asio::ssl::stream<boost::asio::ip::tcp::socket> _socket;

			std::string _send_buffer;
			char _recv_buffer[4096];
			size_t _recv_len;

			void ssl_connect()
			{
				_resolver.async_resolve(_host, "443", std::bind(&lilin_ddns::connect, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}

			void connect(const boost::system::error_code& error, const boost::asio::ip::tcp::resolver::results_type& endpoints)
			{
				if (error || endpoints.empty())
				{
					go(error);
					return;
				}
			
				if (_hp.is_cacert_pem)
				{
					boost::system::error_code e;
					_ctx.load_verify_file(_hp.cacert_pem_path, e);
					if (e)
					{
						LLDDNS_DBG("load verify file ca.pem fail : %1%\n", e.message());
						close("no ca.pem");
						return;
					}

					_socket.set_verify_mode(boost::asio::ssl::verify_peer);
					_socket.set_verify_callback(boost::asio::ssl::rfc2818_verification(_host));
				}

				boost::asio::async_connect(_socket.lowest_layer(), endpoints, std::bind(&lilin_ddns::go, shared_from_this(),std::placeholders::_1, 0));
			}

			//https://<MyHostName:Pass>@ddnsipcam.com/nic/update?hostname=<MyHostName>&myip=<myIP>&extip=<extIP>&extport=<destPort>

			void write()
			{
				boost::format body("GET /nic/update?hostname=%1%&myip=%2%&extip=%3%&extport=%4%&mac=%5%&rec=%6%&devStatus=%7%&systime=%8% HTTP/1.1\r\nHost: %9%\r\nAuthorization: Basic %10%\r\n\r\n");
				body % _hp.hostname % _hp.local_ip % _hp.extern_ip % _hp.extern_port % _hp.mac % _hp.rec_period % _hp.istatus % _hp.systime % _host 
					% ddns::base64_encode((boost::format("%1%:%2%") % _hp.account % _hp.password).str());

				_send_buffer = body.str();

				LLDDNS_DBG("lilin_ddns send :\n%1%", _send_buffer);
				boost::asio::async_write(_socket, boost::asio::buffer(_send_buffer), std::bind(&lilin_ddns::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}

			void on_timer()
			{
				if (_dead)
					return;

				LLDDNS_DBG("lilin_ddns up time out");
				close("time out");
			}

			void close(const std::string& error_code)
			{
				if (!_dead)
				{
					_dead = true;
					_timer.cancel();
					_socket.lowest_layer().close();

					if (_hp.callback)
					{
						_hp.callback(error_code);
						_hp.callback = NULL;
					}
				}
			}

		public:
	#include <boost/asio/yield.hpp>
			void go(const boost::system::error_code& error_code = boost::system::error_code(), size_t bytes_transferred = 0)
			{
				if (_dead)
					return;

				if (error_code)
				{
					LLDDNS_DBG("error_code : %1%",error_code.message());
					close("net error");
					return;
				}

				reenter(this)
				{
					_timer.expires_after(std::chrono::seconds(_hp.time_out));
					_timer.async_wait(std::bind(&lilin_ddns::on_timer, shared_from_this()));

					yield ssl_connect();
					yield _socket.async_handshake(boost::asio::ssl::stream_base::client, std::bind(&lilin_ddns::go, shared_from_this(), std::placeholders::_1, 0));
					yield write();

					for (;;) 
					{
						yield _socket.async_read_some(boost::asio::buffer((char*)_recv_buffer + _recv_len, 4096 - _recv_len), 
							std::bind(&lilin_ddns::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));

						_recv_len += bytes_transferred;
						if (_recv_len >= 4096)
						{
							LLDDNS_DBG("recv msg too length");
							close("recv error");
							return;
						}

						*(_recv_buffer + _recv_len) = '\0';

						{
							char *p = strstr(_recv_buffer, "\r\n\r\n");
							if (!p)
								continue;

							if (strstr(_recv_buffer, "401 Authorization Required"))
							{
								close("Authorization fail");
								return;
							}

							char* cl = strstr(_recv_buffer, "Content-Length:");
							if (!cl)
							{
								LLDDNS_DBG("no Content-Length");
								close("recv error");
								return;
							} 

							unsigned int body_len = 0;
							sscanf_s(cl, "%*[^0-9]%i", &body_len);
							if ((_recv_len - (p - _recv_buffer + sizeof("\r\n\r\n") - 1)) < body_len)
								continue;

							LLDDNS_DBG("lilin_ddns recv :\n%1%", _recv_buffer);
							close(p + sizeof("\r\n\r\n") - 1);
						}
					}
				}
			}
	#include <boost/asio/unyield.hpp>

			static void go_up(const lilin_ddns_param& hp)
			{
				boost::make_shared<lilin_ddns>(hp)->go();
			}

		public:
			lilin_ddns(const lilin_ddns_param& hp) : _dead(false),  _hp(hp), _host("ddnsipcam.com"),_timer(get_strand()),
				_resolver(get_strand()), _ctx(boost::asio::ssl::context::sslv23), _socket(get_strand(), _ctx)
			{
				memset(_recv_buffer, 0, 4096);
				_recv_len = 0;

				if (!SSL_set_tlsext_host_name(_socket.native_handle(), _host.c_str()))
					LLDDNS_DBG("SSL_set_tlsext_host_name fail");
			}

			static void up(const lilin_ddns_param& hp)
			{
				LLDDNS_DBG("start lilin_ddns up");
				ddns_service::async_call(std::bind(&go_up, hp));
			}
		};
	}

	using __ddns_detail::lilin_ddns;
}
