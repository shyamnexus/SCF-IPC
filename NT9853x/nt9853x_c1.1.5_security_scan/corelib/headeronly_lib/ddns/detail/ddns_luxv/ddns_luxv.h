#pragma once
#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/make_shared.hpp>
#include <boost/function.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/typeof/typeof.hpp>
#include <boost/enable_shared_from_this.hpp>

#include <hl/net_driver.h>
#include <hl/strand.h>

#include <iostream>
#include <ddns/detail/ddns_dbg.h>

#define DDNS_LUXV_DBG(...) DDNS_DBG("DDNS_LUXV", ##__VA_ARGS__)

namespace ddns_luxv
{
	enum
	{
		LUXV_ERR_UNORPW = 1,
		LUXV_ERR_OK = 0,
		LUXV_ERR_DNS = -1,
		LUXV_ERR_SOCKET = -2,
		LUXV_ERR_CONNECT = -3,
		LUXV_ERR_CONNECT_TIMEOUT = -4,
		LUXV_ERR_GETSOCKOPT = -5,
		LUXV_ERR_SETSOCKOPT = -6,
		LUXV_ERR_SELECT = -7,
		LUXV_ERR_BADPORT = -8,
		LUXV_ERR_SEND = -9,
		LUXV_ERR_SEND_TIMEOUT = -10,
		LUXV_ERR_RECEIVE = -11,
		LUXV_ERR_RECEIVE_TIMEOUT = -12,
		LUXV_ERR_AUTH = -13,
		LUXV_ERR_SSL_RAND = -14,
		LUXV_ERR_SSL_METHOD = -15,
		LUXV_ERR_SSL_CTXNEW = -16,
		LUXV_ERR_SSL_CTXSET = -17,
		LUXV_ERR_SSL_NEW = -18,
		LUXV_ERR_SSL_SETFD = -19,
		LUXV_ERR_SSL_CONNECT = -20,
		LUXV_ERR_FOPEN = -21,
		LUXV_ERR_UNKNOWN = -99,
	};

	enum E_IPVer
	{
		e_IPV4,
		e_IPV6
	};

	struct ddns_luxv_param
	{
		std::string username;
		std::string userpwd;
		std::string serial;
		std::string IPaddr;
		E_IPVer IPVser;
		std::function<void(int)> callback;
	};

	class updater : public hl::strand::cpu, public boost::enable_shared_from_this<updater>
	{
		class impl : public hl::strand::cpu, public boost::asio::coroutine, public boost::enable_shared_from_this<impl>
		{
			bool _dead;
			ddns_luxv_param _dlp;
			std::string _host;
			boost::asio::steady_timer _timer;
			boost::asio::ip::tcp::resolver _resolver;
			boost::asio::ssl::context _ctx;
			boost::asio::ssl::stream<boost::asio::ip::tcp::socket> _socket;

			std::string _send_buffer;
			char _recv_buffer[4096];
			size_t _recv_len;
			int _test_result;

			void ssl_connect()
			{
				_resolver.async_resolve(_host, "443", std::bind(&impl::connect, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}

			void connect(const boost::system::error_code& error, const boost::asio::ip::tcp::resolver::results_type& endpoints)
			{
				if (_dead)
					return;

				if (error || endpoints.empty())
				{
					go(error);
					return;
				}

				if (e_IPV6 == _dlp.IPVser)
				{
					BOOST_AUTO(it, endpoints.begin());
					for (; it != endpoints.end(); it++)
					{
						if (it->endpoint().protocol() == boost::asio::ip::tcp::v6())
							break;
					}

					if (it == endpoints.end())
					{
						DDNS_LUXV_DBG("async resolve fail : IPv6 host not found");
						close();
						return;
					}
				}

				boost::asio::async_connect(_socket.lowest_layer(), endpoints, std::bind(&impl::handshake, shared_from_this(), std::placeholders::_1));
			}

			void handshake(const boost::system::error_code& error)
			{
				if (_dead)
					return;

				if (error)
				{
					go(error);
					return;
				}

				_socket.async_handshake(boost::asio::ssl::stream_base::client, std::bind(&impl::go, shared_from_this(), std::placeholders::_1, 0));
			}

			void send_request()
			{
				boost::format body("-----011000010111000001101001\r\nContent-Disposition: form-data; name=\"user\"\r\n\r\n%1%\r\n"\
					"-----011000010111000001101001\r\nContent-Disposition: form-data; name=\"pass\"\r\n\r\n%2%\r\n"\
					"-----011000010111000001101001\r\nContent-Disposition: form-data; name=\"serial\"\r\n\r\n%3%\r\n"\
					"-----011000010111000001101001--");
				body% _dlp.username% _dlp.userpwd% _dlp.serial;

				boost::format msg("POST / HTTP/1.1\r\n"\
					"HOST: %1%\r\n"\
					"cache-control: no-cache\r\n"\
					"Content-Length: %2%\r\n"\
					"content-type: multipart/form-data; boundary=---011000010111000001101001\r\n\r\n%3%");
				msg% _host% body.size() % body.str();

				_send_buffer = msg.str();

				//DDNS_LUXV_DBG("luxv_ddns send: %s", _send_buffer.c_str());
				boost::asio::async_write(_socket, boost::asio::buffer(_send_buffer), std::bind(&impl::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			}

			void on_timer()
			{
				if (_dead)
					return;

				DDNS_LUXV_DBG("time out");
				close();
			}

			void close()
			{
				if (!_dead)
				{
					_dead = true;
					_timer.cancel();
					_resolver.cancel();
					_socket.lowest_layer().close();

					if (_dlp.callback)
					{
						_dlp.callback(_test_result);
						_dlp.callback = NULL;
					}
				}
			}

#include <boost/asio/yield.hpp>
			void go(const boost::system::error_code& error_code = boost::system::error_code(), size_t bytes_transferred = 0)
			{
				if (_dead)
					return;

				if (error_code)
				{
					DDNS_LUXV_DBG("error_code: %s", error_code.message().c_str());
					close();
					return;
				}

				reenter(this)
				{
					_timer.expires_after(std::chrono::seconds(3 * 60));
					_timer.async_wait(std::bind(&impl::on_timer, shared_from_this()));

					yield ssl_connect();
					yield send_request();

					for (;;) // receive_response
					{
						yield _socket.async_read_some(boost::asio::buffer((char*)_recv_buffer + _recv_len, sizeof(_recv_buffer) - _recv_len),
							std::bind(&impl::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));

						_recv_len += bytes_transferred;
						if (_recv_len >= sizeof(_recv_buffer))
						{
							DDNS_LUXV_DBG("Receive msg more than max size of receive buffer");
							close();
							return;
						}

						*(_recv_buffer + _recv_len) = '\0';
						char* pbody = strstr(_recv_buffer, "\r\n\r\n");
						if (!pbody)
							continue;

						char* cl = strstr(_recv_buffer, "Content-Length:");
						if (!cl)
						{
							DDNS_LUXV_DBG("no Content-Length");
							close();
							return;
						}

						unsigned int body_len = 0;
						sscanf_s(cl, "%*[^0-9]%i", &body_len);
						if ((_recv_len - (pbody - _recv_buffer + sizeof("\r\n\r\n") - 1)) < body_len)
							continue;

						//DDNS_LUXV_DBG("Receive msg:%s", _recv_buffer);
						if (1 != body_len)
						{
							close();
							return;
						}

						switch (pbody[4])
						{
						case '1':
							_test_result = LUXV_ERR_OK;
							break;
						case '2':
							_test_result = LUXV_ERR_UNORPW;
							break;
						default:
							_test_result = LUXV_ERR_RECEIVE;
							break;
						}

						close();
						return;
					}
				}
			}
#include <boost/asio/unyield.hpp>

		public:
			impl(const ddns_luxv_param& dlp) : _dead(false), _dlp(dlp),
				_host(e_IPV4 == dlp.IPVser ? "ecdapi.luxvision.com.br" : "ecdapi6.luxvision.com.br"), _timer(get_strand()),
				_resolver(get_strand()), _ctx(boost::asio::ssl::context::sslv23), _socket(get_strand(), _ctx)
			{
				memset(_recv_buffer, 0, sizeof(_recv_buffer));
				_recv_len = 0;
				_test_result = LUXV_ERR_UNKNOWN;

				if (!SSL_set_tlsext_host_name(_socket.native_handle(), _host.c_str()))
					DDNS_LUXV_DBG("SSL_set_tlsext_host_name fail.");
			}

			void start()
			{
				HL_STRAND_ENSURE(&impl::start, shared_from_this());
				go();
			}

			void stop()
			{
				HL_STRAND_ENSURE(&impl::stop, shared_from_this());
				_dlp.callback = NULL;
				close();
			}
		};

		boost::shared_ptr<impl> _impl;

	public:
		updater(const ddns_luxv_param& dlp) : _impl(boost::make_shared<impl>(dlp))
		{

		}

		void start()
		{
			_impl->start();
		}

		void stop()
		{
			if (_impl)
			{
				_impl->stop();
				_impl.reset();
			}
		}
	};	
}
