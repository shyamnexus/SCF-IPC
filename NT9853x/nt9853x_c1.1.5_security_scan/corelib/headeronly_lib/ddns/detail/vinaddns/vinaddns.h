#pragma once
#include <iostream>
#include <memory>
#include <functional>
#include <hl/net_driver.h>
#include <boost/archive/iterators/base64_from_binary.hpp>
#include <boost/archive/iterators/binary_from_base64.hpp>
#include <boost/archive/iterators/transform_width.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/asio/steady_timer.hpp>
#include <ddns/detail/ddns_dbg.h>
#define DDNS_DBG_VINADDNS(...) DDNS_DBG("VINADDNS", ##__VA_ARGS__)
namespace ddns
{
	namespace vinaddns
	{
		struct vinaddns_pthread;
		typedef ho::net_service2<vinaddns_pthread> vinaddns_service;
		
		enum ddns_result
		{
			TIMEOUT = -4,
			NETWORK_ERR = -3,
			RESPOND_404 = -2,
			RESPOND_401 = -1,
			UNKNOW = 0,
			SUCCESS = 1
		};

		using vinaddns_cb_type = std::function<void(ddns_result)>;
		struct ddns_param
		{
			std::string hostname;
			std::string username;
			std::string password;
			int timeout;
			vinaddns_cb_type cb;
		};

		class vinaddns : public std::enable_shared_from_this<vinaddns>, public boost::asio::coroutine
		{
			class impl : public std::enable_shared_from_this<impl>
			{
				bool _dead{ false };
				ddns_param _param;
				vinaddns_cb_type _cb;
				boost::asio::steady_timer _timer{ vinaddns_service::get_io_service() };
				boost::beast::flat_buffer _buff;
				boost::beast::http::response<boost::beast::http::string_body> _res;
				boost::beast::http::request<boost::beast::http::empty_body> _req;
				boost::beast::tcp_stream _socket{ vinaddns_service::get_io_service() };
				bool base64_encode(std::string& input)
				{
					typedef boost::archive::iterators::base64_from_binary<boost::archive::iterators::transform_width<std::string::const_iterator, 6, 8> > Base64EncodeIterator;
					std::stringstream result;
					try
					{
						std::copy(Base64EncodeIterator(input.begin()), Base64EncodeIterator(input.end()), std::ostream_iterator<char>(result));
					}
					catch (...)
					{
						std::cout << "Base64 encode error!!!!\n";
						return false;
					}

					size_t equal_count = (3 - input.length() % 3) % 3;
					for (size_t i = 0; i < equal_count; i++)
					{
						result.put('=');
					}

					input = result.str();
					return input.empty() == false;
				}

				void on_connect(const boost::system::error_code& ec)
				{
					if (_dead)
						return;
					if (ec)
					{
						DDNS_DBG_VINADDNS("net error:%1%", ec.message());
						close(NETWORK_ERR);
						return;
					}
					send_request();
				}

				void on_write(const boost::system::error_code& ec, size_t bytes)
				{
					if (_dead)
						return;
					if (ec)
					{
						DDNS_DBG_VINADDNS("net error:%1%", ec.message());
						close(NETWORK_ERR);
						return;
					}
					boost::beast::http::async_read(_socket, _buff, _res, boost::beast::bind_front_handler(&impl::on_read, shared_from_this()));
				}

				void on_read(const boost::system::error_code& ec, size_t bytes)
				{
					if (_dead)
						return;
					if (ec)
					{
						DDNS_DBG_VINADDNS("net error:%1%", ec.message());
						close(NETWORK_ERR);
						return;
					}
					if (_res.result_int() == 200)
					{
						close(SUCCESS);
						return;
					}
					else if (_res.result_int() == 404)
					{
						DDNS_DBG_VINADDNS("404 status code, respond: %1%", _res);
						close(RESPOND_404);
						return;
					}
					else if (_res.result_int() == 401)
					{
						DDNS_DBG_VINADDNS("401 status code, respond: %1%", _res);
						close(RESPOND_401);
						return;
					}
					else
					{
						DDNS_DBG_VINADDNS("unknow status code, respond: %1%", _res);
						close(UNKNOW);
						return;
					}
				}

				void send_request()
				{
					auto auth = _param.username + ":" + _param.password;
					base64_encode(auth);
					auto target = "/nic/update?hostname=" + _param.hostname;
					_req.version(11);
					_req.method(boost::beast::http::verb::get);
					_req.target(target.c_str());
					_req.set("Host", "dns.vinaddns.com");
					_req.set("Authorization", "Basic " + auth);
					boost::beast::http::async_write(_socket, _req, boost::beast::bind_front_handler(&impl::on_write, shared_from_this()));
				}

				void on_timer()
				{
					if (_dead)
						return;
					close(TIMEOUT);
				}

				void close(ddns_result result)
				{
					if (!_dead)
					{
						_dead = true;
						_timer.cancel();
						_socket.socket().close();
						if (_cb)
							_cb(result);
						_cb = nullptr;
					}
				}

			public:
				impl(const ddns_param& param, const vinaddns_cb_type& cb):_param(param), _cb(cb)
				{
				}

				void do_connect(const boost::asio::ip::tcp::endpoint& ep)
				{
					_timer.expires_after(std::chrono::seconds(_param.timeout / 3));
					_timer.async_wait(std::bind(&impl::on_timer, shared_from_this()));
					_socket.socket().async_connect(ep, std::bind(&impl::on_connect, shared_from_this(), std::placeholders::_1));
				}
			};

			bool _dead{ false };
			ddns_param _param;
			boost::asio::ip::tcp::resolver _resolver{ vinaddns_service::get_io_service() };
			boost::asio::ip::tcp::resolver::results_type _eps;
			boost::asio::ip::basic_resolver_iterator<boost::asio::ip::tcp> _it;
			void close(ddns_result result)
			{
				if (!_dead)
				{
					_dead = true;
					_resolver.cancel();
					if (_param.cb)
						_param.cb(result);
					_param.cb = NULL;
				}
			}

			void report_cb(ddns_result result)
			{
				if (_dead)
					return;
				if (_it != _eps.end() && result != SUCCESS)
				{
					_it++;
					std::make_shared<impl>(_param, std::bind(&vinaddns::report_cb, shared_from_this(), std::placeholders::_1))->do_connect(*_it);
					return;
				}
				close(result);
			}
			
			void on_resolve(const boost::system::error_code& ec, const boost::asio::ip::tcp::resolver::results_type& eps)
			{
				if (_dead)
					return;
				if (ec)
				{
					close(NETWORK_ERR);
					return;
				}
				_eps = eps;
				_it = _eps.begin();
				std::make_shared<impl>(_param, std::bind(&vinaddns::report_cb, shared_from_this(), std::placeholders::_1))->do_connect(*_it);
			}

			void init_connect()
			{
				_resolver.async_resolve("dns.vinaddns.com", "80", boost::beast::bind_front_handler(&vinaddns::on_resolve, shared_from_this()));
			}

		public:
			vinaddns(const ddns_param& param):_param(param)
			{
				std::cout << "vinaddns go!" << std::endl;
			}
			
			void start()
			{
				init_connect();
			}
		};

		inline void start_ddns(const ddns_param& param)
		{
			std::make_shared<vinaddns>(param)->start();
		}
	}
}