#pragma once
#ifdef _WIN32
#pragma comment(lib, "libssl.lib")
#pragma comment(lib, "libcrypto.lib")
#endif // _WIN32
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/ssl.hpp>
#include <boost/beast/version.hpp>
#include <boost/asio/connect.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/format.hpp>
#include <boost/asio/coroutine.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/ssl/host_name_verification.hpp>

#include <hl/net_driver.h>
#include <chrono>
#include <iostream>
#include <functional>
#include <hl/random_connect/random_connect.h>
#include "mydns.h"
//#define DEBUG
namespace ddns
{
	struct __ddns;
	typedef ho::net_service2<__ddns> ddns_service;
	
	static void _mydns_debug(const std::string& func, int line, const std::string& msg = "")
	{
		std::cerr << (boost::format("<MY_DNS> [%1%]:[%2%]:%3%") % func % line % msg).str() << std::endl;
	}

	class mydns_impl:public std::enable_shared_from_this<mydns_impl>,public boost::asio::coroutine
	{
		bool _dead{ false };
		int _ddns_status;
		std::string _result_v4;
		std::string _result_v6;
		boost::asio::ssl::context _ctx{ boost::asio::ssl::context::sslv23};
		boost::asio::ip::tcp::resolver _resolver;
		boost::beast::ssl_stream<boost::beast::tcp_stream> _socket;
		boost::beast::http::request<boost::beast::http::empty_body> _req;
		boost::beast::http::response<boost::beast::http::string_body> _res;
		boost::beast::flat_buffer _buffer;
		boost::asio::steady_timer _timer;
		std::shared_ptr<void> _v4_cb_ptr;
		std::shared_ptr<void> _v6_cb_ptr;
		mydns_param _param;
		cb_type _cb;
		random_connect::resolver_param _r_param;
		std::string _host{"www.MyDNS.JP"};

		void init_connect()
		{
			_resolver.async_resolve(_host, "443", std::bind(&mydns_impl::on_resolve, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
		}

		void on_resolve(const boost::system::error_code& ec, const boost::asio::ip::tcp::resolver::results_type& results)
		{
			if (_dead)
				return;
			if (ec)
			{
				_mydns_debug(__FUNCTION__, __LINE__, ec.message());
				close();
				return;
			}

			if (!SSL_set_tlsext_host_name(_socket.native_handle(), _host.c_str()))
            	_mydns_debug(__FUNCTION__, __LINE__, ec.message());

			try
			{
				_ctx.load_verify_file(_param.cacert_pem_path);
				_socket.set_verify_mode(boost::asio::ssl::verify_peer);
				_socket.set_verify_callback(boost::asio::ssl::host_name_verification(_host));
			}
			catch (const boost::system::system_error& ec)
			{
				_mydns_debug(__FUNCTION__, __LINE__, ec.what());
				close();
				return;
			}

			boost::beast::get_lowest_layer(_socket).async_connect(results, std::bind(&mydns_impl::on_connect, shared_from_this(), std::placeholders::_1));
		}

		void on_connect(const boost::system::error_code& ec)
		{
			if (_dead)
				return;
			if (ec)
			{
				_mydns_debug(__FUNCTION__, __LINE__, ec.message());
				close();
				return;
			}
			_socket.async_handshake(boost::asio::ssl::stream_base::client, std::bind(&mydns_impl::on_handshake, shared_from_this(), std::placeholders::_1));
		}

		void on_handshake(const boost::system::error_code& ec)
		{
			if (_dead)
				return;
			if (ec)
			{
				_mydns_debug(__FUNCTION__, __LINE__, ec.message());
				close();
				return;
			}
			go();
		}

		void init_request_body()
		{
			boost::format str("/directip.html?MID=%1%&PWD=%2%&IPV4ADDR=%3%&IPV6ADDR=%4%");
			str% _param.mid% _param.pwd% _result_v4% _result_v6;
			auto target = str.str();
			_req.version(11);
			_req.method(boost::beast::http::verb::post);
			_req.target(target.c_str());
			_req.set(boost::beast::http::field::host, _host);
			_req.set(boost::beast::http::field::user_agent, BOOST_BEAST_VERSION_STRING);
			send();
		}

		void send()
		{
			boost::beast::http::async_write(_socket, _req, std::bind(&mydns_impl::on_send, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
		}

		void on_send(const boost::system::error_code& ec, size_t trans_bytes)
		{
			if (_dead)
				return;
			if (ec)
			{
				_mydns_debug(__FUNCTION__, __LINE__, ec.message());
				close();
				return;
			}
			go();
		}

		void time_out()
		{
			if (_dead)
				return;
			_mydns_debug(__FUNCTION__, __LINE__, "DDNS Time Out!");
			close();
			return;
		}

		void parse_body(std::string& body, bool v4 = true)
		{
			std::string line;
			std::vector<std::string> lines;
			body = body.substr(body.find("\r\n\r\n") + 4);
			for (auto it = body.begin(); it != body.end(); it++)
			{
				if (*it != '\r' && *it != '\n')
					line.push_back(*it);
				else
				{
					if ((*it == '\r') && (it++ == body.end() || *it != '\n'))
						break;
					if (line.empty())
						continue;
					lines.emplace_back(line);
					line.clear();
				}
			}
			if (lines.size() >= 2 && v4)
				_result_v4 = lines[1];
			else if(line.size() >= 2 && !v4)
				_result_v6 = lines[1];
		}

		void v4_30x_cb(const std::shared_ptr<void>& ptr, const std::shared_ptr<std::vector<char>>& buf)
		{
			if (_dead)
				return;
			if (_v4_cb_ptr)
			{
				random_connect::close(_v4_cb_ptr);
				_v4_cb_ptr = ptr;
			}
			if (buf->empty())
			{
				go();
				return;
			}
			std::string body(buf->data(), buf->size());
			if (body.find("\r\n\r\n") != body.npos)
				parse_body(body);

			go();
		}

		void v4_cb(const std::shared_ptr<void>& ptr, const std::shared_ptr<std::vector<char>>& buf)
		{
			if (_dead)
				return;
			_v4_cb_ptr = ptr;
			if (buf->empty())
			{
				go();
				return;
			}
			std::string body(buf->data(), buf->size());
			if (body.find("HTTP/1.1 30") != body.npos)
			{
				auto uri_pos = body.find("Location") + sizeof("Location: ") - 1;
				if (uri_pos == 0 || uri_pos >= body.size())
				{
					_mydns_debug(__FUNCTION__, __LINE__, "error pos");
					return;
				}
				std::string uri;
				while (body[uri_pos] != '\r')
				{
					uri.push_back(body[uri_pos]);
					uri_pos++;
				}
				std::string req;
				req.append("GET " + uri + " HTTP/1.1\r\n");
				req.append("Host: v4.ipv6-test.com\r\n\r\n");
				random_connect::start(ddns_service::get_io_service(), random_connect::resolver_param("v4.ipv6-test.com", "443", req,
					std::bind(&mydns_impl::v4_30x_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2), true, _param.cacert_pem_path,
					_param.time_out / 3
				));
				return;
			}
			if (body.find("\r\n\r\n") != body.npos)
				parse_body(body);
			go();
		}

		void v6_30x_cb(const std::shared_ptr<void>& ptr, const std::shared_ptr<std::vector<char>>& buf)
		{
			if (_dead)
				return;
			if (_v6_cb_ptr)
			{
				random_connect::close(_v6_cb_ptr);
				_v6_cb_ptr = ptr;
			}
			if (buf->empty())
			{
				go();
				return;
			}
			std::string body(buf->data(), buf->size());
			if (body.find("\r\n\r\n") != body.npos)
				parse_body(body, false);

			go();
		}

		void v6_cb(const std::shared_ptr<void>& ptr, const std::shared_ptr<std::vector<char>>& buf)
		{
			if (_dead)
				return;
			_v6_cb_ptr = ptr;
			if (buf->empty())
			{
				go();
				return;
			}
			std::string body(buf->data(),buf->size());
			if (body.find("HTTP/1.1 30") != body.npos)
			{
				auto uri_pos = body.find("Location") + sizeof("Location: ") - 1;
				if (uri_pos == 0 || uri_pos >= body.size())
				{
					_mydns_debug(__FUNCTION__, __LINE__, "error pos");
					return;
				}
				std::string uri;
				while (body[uri_pos] != '\r')
				{
					uri.push_back(body[uri_pos]);
					uri_pos++;
				}
				std::string req;
				req.append("GET " + uri + " HTTP/1.1\r\n");
				req.append("Host: v6.ipv6-test.com\r\n\r\n");
				random_connect::start(ddns_service::get_io_service(), random_connect::resolver_param("v6.ipv6-test.com", "443", req,
					std::bind(&mydns_impl::v6_30x_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2), true, _param.cacert_pem_path,
					_param.time_out / 3
				));
				return;
			}
			if (body.find("\r\n\r\n") != body.npos)
				parse_body(body, false);
			go();
		}

		void get_v4_wan_ip()
		{
			std::string req;
			req.append("GET /api/myip.php HTTP/1.1\r\n");
			req.append("Host: v4.ipv6-test.com\r\n\r\n");
			_r_param.host = "v4.ipv6-test.com";
			_r_param.data_cb = std::bind(&mydns_impl::v4_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2);
			_r_param.send_content = req;
			random_connect::start(ddns_service::get_io_service(), _r_param);
		}

		void get_v6_wan_ip()
		{
			std::string req;
			req.append("GET /api/myip.php HTTP/1.1\r\n");
			req.append("Host: v6.ipv6-test.com\r\n\r\n");
			_r_param.host = "v6.ipv6-test.com";
			_r_param.data_cb = std::bind(&mydns_impl::v6_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2);
			_r_param.send_content = req;
			random_connect::start(ddns_service::get_io_service(), _r_param);
		}

#include <boost/asio/yield.hpp>
		void go(const boost::system::error_code& ec = boost::system::error_code(),size_t trans_bytes = 0)
		{
			if (_dead)
				return;
			if (ec)
			{
				_mydns_debug(__FUNCTION__, __LINE__, ec.message());
				close();
				return;
			}
			std::string login_status;
			reenter(this)
			{
				_timer.expires_after(std::chrono::seconds(_param.time_out));
				_timer.async_wait(std::bind(&mydns_impl::time_out, shared_from_this()));
				yield get_v4_wan_ip();
				yield get_v6_wan_ip();
				if (_result_v4.empty() && _result_v6.empty())
				{
					_ddns_status = MYDNS_IPV4_AND_IPV6_ADDRESS_NOT_GET;
					close();
					return;
				}
				yield init_connect();
				yield init_request_body();
				for (;;)
				{
					yield boost::beast::http::async_read(_socket, _buffer, _res, std::bind(&mydns_impl::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
					if (_res.result_int() != 200)
					{
						boost::format estr("HTTP response status code:%1%");
						estr% _res.result_int();
						_mydns_debug(__FUNCTION__, __LINE__, estr.str());
						close();
						return;
					}
					if (!_res.body().empty())
						login_status = _res.body().substr(_res.body().find("login_status =") + sizeof("login_status ="), 2);
					else
					{
						_mydns_debug(__FUNCTION__, __LINE__, "empty body");
						close();
						return;
					}
					if (_res.body().find("notify OK") != std::string::npos)
					{
						if (login_status == "-6")
							_ddns_status = MYDNS_DDNS_IPV4_SUCCESS;
						else if (_res.body().find("IPv4 Address format error") != std::string::npos)
							_ddns_status = MYDNS_DDNS_IPV6_SUCCESS;
						else
							_ddns_status = MYDNS_DDNS_BOTH_SUCCESS;
					}
					else if (_res.body().find("notify NG") != std::string::npos)
					{
						if (login_status == "-1")
							_ddns_status = MYDNS_LOGIN_ERROR;
						else if (login_status == "-6")
							_ddns_status = MYDNS_IPV4_OR_IPV6_ADDRESS_NOT_FOUND;
					}
					close();
					return;
				}
			}
		}
#include <boost/asio/unyield.hpp>
		
		void close()
		{
			if (!_dead)
			{
				_dead = true;
				_timer.cancel();
				_resolver.cancel();
				boost::beast::get_lowest_layer(_socket).socket().close();
				_result_v4.clear();
				_result_v4.shrink_to_fit();
				_result_v6.clear();
				_result_v6.shrink_to_fit();
				_buffer.clear();
				_buffer.shrink_to_fit();
				_res.clear();
				_req.clear();
				if (_v4_cb_ptr)
				{
					random_connect::close(_v4_cb_ptr);
					_v4_cb_ptr = NULL;
				}
				if (_v6_cb_ptr)
				{
					random_connect::close(_v6_cb_ptr);
					_v6_cb_ptr = NULL;
				}
				if (_r_param.data_cb)
					_r_param.data_cb = NULL;
				if (_cb)
				{
					_cb(_param.mid,(mydns_code)_ddns_status);
					_cb = NULL;
				}
			}
		}

	public:
		mydns_impl(const mydns_param& param, const cb_type& cb) :_ddns_status(MYDNS_OTHER_ERROR), _resolver(ddns_service::get_io_service()),
			_socket(ddns_service::get_io_service(), _ctx), _timer(ddns_service::get_io_service()), _param(param), _cb(cb)
		{
			_r_param.is_ssl = false;
			_r_param.port = "80";
			_r_param.time_out = param.time_out / 3;
			_r_param.verify_file = param.cacert_pem_path;
		}
#ifdef DEBUG
		~mydns_impl()
		{
			std::cout << "~mydns_impl " << std::endl;
		}
#endif // DEBUG

		void run()
		{
			ddns_service::async_call(std::bind(&mydns_impl::go, shared_from_this(), boost::system::error_code(), 0));
		}
		
	};

	void mydns_start(const mydns_param& param, const cb_type& cb)
	{
		std::make_shared<mydns_impl>(param, cb)->run();
	}
}