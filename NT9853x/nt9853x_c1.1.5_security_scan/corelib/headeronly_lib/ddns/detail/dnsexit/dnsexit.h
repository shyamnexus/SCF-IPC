#pragma once
#ifdef _WIN32
#pragma comment(lib, "libssl.lib")
#pragma comment(lib, "libcrypto.lib")
#include <hl/version_check/rapidjson_impl.h>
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
#include <hl/json.h>
#include <chrono>
#include <iostream>
#include <functional>
#include <ddns/detail/ddns_dbg.h>
#define DDNS_DBG_EXITDDNS(...) DDNS_DBG("DDNSEXIT", ##__VA_ARGS__)
namespace ddns
{
	struct __exitddns;
	typedef ho::net_service2<__exitddns> exitddns_service;
	
	class exitddns : public std::enable_shared_from_this<exitddns>, public boost::asio::coroutine
	{
	public:
		struct exitddns_param
		{
			std::string key;
			std::string hostname;
			std::string cacert_pem_path;
			unsigned int timeout;
		};

		enum exitddns_enum
		{
			TIMEOUT,
			NETWORK_ERR,
			ERR_RES,
			NO_BODY,
			FAILED,
			IP_NOT_CHANGE,
			ERR_KEY,
			HOST_NOTFOUND,
			TOO_OFTEN,
			OK
		};
	private:
		bool _dead{ false };
		exitddns_param _param;
		boost::asio::ssl::context _ctx{ boost::asio::ssl::context::sslv23 };
		boost::asio::ip::tcp::resolver _resolver{ exitddns_service::get_io_service()};
		boost::beast::ssl_stream<boost::beast::tcp_stream> _socket{ exitddns_service::get_io_service() , _ctx};
		boost::beast::http::request<boost::beast::http::empty_body> _req;
		boost::beast::http::response<boost::beast::http::string_body> _res;
		boost::beast::flat_buffer _buffer;
		boost::asio::steady_timer _timer{ exitddns_service::get_io_service() };
		std::function<void(exitddns_enum)> _cb;

		void on_timeout()
		{
			if (_dead)
				return;
			close(TIMEOUT);
			return;
		}

		void on_handshake(const boost::system::error_code& ec)
		{
			if (_dead)
				return;
			if (ec)
			{
				DDNS_DBG_EXITDDNS("%1%", ec.message());
				close(NETWORK_ERR);
				return;
			}
			go();
		}

		void on_connect(const boost::system::error_code& ec)
		{
			if (_dead)
				return;
			if (ec)
			{
				DDNS_DBG_EXITDDNS("%1%", ec.message());
				close(NETWORK_ERR);
				return;
			}
			_socket.async_handshake(boost::asio::ssl::stream_base::client, std::bind(&exitddns::on_handshake, shared_from_this(), std::placeholders::_1));
		}

		void on_resolve(const boost::system::error_code& ec, const boost::asio::ip::tcp::resolver::results_type& results)
		{
			if (_dead)
				return;
			if (ec)
			{
				DDNS_DBG_EXITDDNS("%1%", ec.message());
				close(NETWORK_ERR);
				return;
			}

			if (!SSL_set_tlsext_host_name(_socket.native_handle(), "api.dnsexit.com"))
				DDNS_DBG_EXITDDNS("SSL_set_tlsext_host_name failed");

			try
			{
				_ctx.load_verify_file(_param.cacert_pem_path);
				_socket.set_verify_mode(boost::asio::ssl::verify_peer);
				_socket.set_verify_callback(boost::asio::ssl::host_name_verification("api.dnsexit.com"));
			}
			catch (const boost::system::system_error& ec)
			{
				DDNS_DBG_EXITDDNS("%1%", ec.what());
				close(NETWORK_ERR);
				return;
			}
			boost::beast::get_lowest_layer(_socket).async_connect(results, std::bind(&exitddns::on_connect, shared_from_this(), std::placeholders::_1));
		}

		void on_send(const boost::system::error_code& ec, size_t trans_bytes)
		{
			if (_dead)
				return;
			if (ec)
			{
				DDNS_DBG_EXITDDNS("%1%", ec.message());
				close(NETWORK_ERR);
				return;
			}
			go();
		}

		void init_network()
		{
			_resolver.async_resolve("api.dnsexit.com", "443", std::bind(&exitddns::on_resolve, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
		}

		void do_update()
		{
			std::string target("/dns/ud/?apikey=");
			target.append(_param.key).append("&host=").append(_param.hostname);
			_req.version(11);
			_req.method(boost::beast::http::verb::get);
			_req.target(target.c_str());
			_req.set(boost::beast::http::field::host, "api.dnsexit.com");
			boost::beast::http::async_write(_socket, _req, std::bind(&exitddns::on_send, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
		}

#include <boost/asio/yield.hpp>
		void go(const boost::system::error_code& ec = boost::system::error_code(), size_t trans_bytes = 0)
		{
			if (_dead)
				return;
			if (ec)
			{
				DDNS_DBG_EXITDDNS("%1%", ec.message());
				close(NETWORK_ERR);
				return;
			}
			reenter(this)
			{
				_timer.expires_after(std::chrono::seconds(_param.timeout));
				_timer.async_wait(std::bind(&exitddns::on_timeout, shared_from_this()));
				yield init_network();
				yield do_update();
				for (;;)
				{
					yield boost::beast::http::async_read(_socket, _buffer, _res, std::bind(&exitddns::go, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
					if (_res.result_int() != 200)
					{
						DDNS_DBG_EXITDDNS("failed_res:%1%", _res);
						close(ERR_RES);
						return;
					}
					if (_res.body().empty())
					{
						close(NO_BODY);
						return;
					}
					DDNS_DBG_EXITDDNS("body: %1%!", _res.body());

					hl::json::document doc;
					if (doc.Parse(_res.body()).HasParseError())
					{
						DDNS_DBG_EXITDDNS("json body parse error!");
						close(FAILED);
						return;
					}
					if (doc.HasMember("code"))
					{
						const hl::json::Value& id = doc["code"];
						if (id.IsInt())
						{
							switch (id.GetInt())
							{
							case 0:
								close(OK);
								return;
							case 1:
								close(IP_NOT_CHANGE);
								return;
							case 2:
								close(ERR_KEY);
								return;
							case 6:
								close(HOST_NOTFOUND);
								return;
							case 8:
								close(TOO_OFTEN);
								return;
							default:
								DDNS_DBG_EXITDDNS("unknow body:%1%", _res.body());
								close(FAILED);
								break;
							}
						}
					}
					DDNS_DBG_EXITDDNS("unknow reason!");
					close(FAILED);
					return;
				}

			}
		}
#include <boost/asio/unyield.hpp>

		void close(exitddns_enum status)
		{
			if (!_dead)
			{
				_dead = true;
				_timer.cancel();
				_resolver.cancel();
				boost::beast::get_lowest_layer(_socket).socket().close();
				_buffer.clear();
				if (_cb)
				{
					_cb(status);
					_cb = NULL;
				}
			}
		}

	public:
		exitddns(const exitddns_param& param, const std::function<void(exitddns_enum)>& cb):_param(param),_cb(cb)
		{
		}

		void do_ddns()
		{
			go();
		}
	};

	inline void dnsexit_start(const exitddns::exitddns_param& param, const std::function<void(exitddns::exitddns_enum)>& cb)
	{
		std::make_shared<exitddns>(param, cb)->do_ddns();
	}
}