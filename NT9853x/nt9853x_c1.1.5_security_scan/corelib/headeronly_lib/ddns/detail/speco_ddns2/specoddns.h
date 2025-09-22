#pragma once
#include <hl/random_connect/random_connect.h>
#include <hl/net_driver.h>
#include <boost/asio/coroutine.hpp>
#include <memory>
#include <ddns/detail/ddns_dbg.h>
#ifdef _WIN32
#pragma comment(lib, "libssl.lib")
#pragma comment(lib, "libcrypto.lib")
#endif // _WIN32
#define DDNS_DBG_SPECO(...) DDNS_DBG("SPECO_DDNS", ##__VA_ARGS__)

namespace ddns
{
	namespace speco_ddns
	{
		struct __ddns;
		typedef ho::net_service2<__ddns> specoddns_service;

		struct reg_param
		{
			std::string series;
			std::string ddns_name;
			std::string mac_addr;
			std::string web_port;
			std::string rtsp_port;
			std::string model;
			std::string fw_version;
			std::string serial_number;
		};

		struct update_param
		{
			std::string series;
			std::string mac_addr;
			std::string web_port;
			std::string rtsp_port;
		};

		enum ddns_status
		{
			UNKNOW_RES = -5,
			FAILED = -4,
			SERVER_BUSY = -3,
			BAD_REQUEST = -2,
			NET_ERROR = -1,
			OK = 0
		};

		class ddns_impl : public std::enable_shared_from_this<ddns_impl>, public boost::asio::coroutine
		{
			bool _register{ true };
			bool _dead{ false };
			bool _again{ false };
			std::function<void(ddns_status)> _cb;
			int _timeout;
			reg_param _rp;
			update_param _up;

			bool body_handle(const std::string& body)
			{
				auto result_pos = body.find("Result : ") + sizeof("Result : ") - 1;
				if (result_pos == 0 || result_pos >= body.size())
				{
					DDNS_DBG_SPECO("error pos");
					return false;
				}
				std::string reason;
				while (body[result_pos] != '.')
				{
					reason.push_back(body[result_pos]);
					result_pos++;
				}
				if (reason.find("Succeeded") != std::string::npos)
					return true;
				else
				{
					DDNS_DBG_SPECO("register:%1% error reason:%2%",_register, reason);
				}
				return false;
			}

			void on_send_register_request(const std::shared_ptr<void>& ptr, const std::shared_ptr<std::vector<char>>& buf)
			{
				if (_dead)
					return;
				if (buf->empty())
				{
					close(NET_ERROR);
					return;
				}
				std::string res(buf->data(), buf->size());
				auto self = shared_from_this();
				random_connect::close(ptr);
				if (res.find("HTTP/1.1 200") != std::string::npos && res.find("\r\n\r\n") != std::string::npos)
				{
					if (body_handle(res.substr(res.find("\r\n\r\n") + 4)))
					{
						close(OK);
						return;
					}
					else
					{
						close(FAILED);
						return;
					}
				}
				else if(res.find("HTTP/1.1 400") != std::string::npos)
				{
					close(BAD_REQUEST);
					return;
				}
				else if (res.find("HTTP/1.1 500") != std::string::npos && !_again)
				{
					_again = true;
					go();
					return;
				}
				else if (res.find("HTTP/1.1 500") != std::string::npos && _again)
				{
					close(SERVER_BUSY);
					return;
				}
				else
				{
					DDNS_DBG_SPECO("unknow_res: %1%", res);
					close(UNKNOW_RES);
					return;
				}
			}

			void send_register_request()
			{
				std::string str;
				str.append("GET /").append(_rp.series).append("/register/?name=").append(_rp.ddns_name)
					.append("&mac=").append(_rp.mac_addr).append("&port=").append(_rp.web_port).append("&video=").append(_rp.rtsp_port).append("&model=").
					append(_rp.model).append("&version=").append(_rp.fw_version).append("&sn=").append(_rp.serial_number).append(" HTTP/1.1\r\n").
					append("Host: specoddns.net\r\n\r\n");
				random_connect::start(specoddns_service::get_io_service(), random_connect::resolver_param("specoddns.net", "80", str,
					std::bind(&ddns_impl::on_send_register_request, shared_from_this(), std::placeholders::_1, std::placeholders::_2), false, "",
					_timeout
				));
			}

			void on_send_update_request(const std::shared_ptr<void>& ptr, const std::shared_ptr<std::vector<char>>& buf)
			{
				if (_dead)
					return;
				if (buf->empty())
				{
					close(NET_ERROR);
					return;
				}
				std::string res(buf->data(), buf->size());
				auto self = shared_from_this();
				random_connect::close(ptr);
				if (res.find("HTTP/1.1 200") != std::string::npos && res.find("\r\n\r\n") != std::string::npos)
				{
					if (body_handle(res.substr(res.find("\r\n\r\n") + 4)))
					{
						close(OK);
						return;
					}
					else
					{
						close(FAILED);
						return;
					}
				}
				else if (res.find("HTTP/1.1 400") != std::string::npos)
				{
					close(BAD_REQUEST);
					return;
				}
				else if (res.find("HTTP/1.1 500") != std::string::npos && !_again)
				{
					_again = true;
					go();
					return;
				}
				else if (res.find("HTTP/1.1 500") != std::string::npos && _again)
				{
					close(SERVER_BUSY);
					return;
				}
				else
				{
					DDNS_DBG_SPECO("unknow_res: %1%", res);
					close(UNKNOW_RES);
					return;
				}
			}

			void send_update_request()
			{
				std::string str;
				str.append("GET /").append(_up.series).append("/update/?mac=").append(_up.mac_addr);
				if (!_up.web_port.empty())
					str.append("&port=").append(_up.web_port);
				if (!_up.rtsp_port.empty())
					str.append("&video=").append(_up.rtsp_port);
				str.append(" HTTP/1.1\r\n").append("Host: specoddns.net\r\n\r\n");
				random_connect::start(specoddns_service::get_io_service(), random_connect::resolver_param("specoddns.net", "80", str,
					std::bind(&ddns_impl::on_send_register_request, shared_from_this(), std::placeholders::_1, std::placeholders::_2), false, "",
					_timeout
				));
			}

#include <boost/asio/yield.hpp>
			void go()
			{
				if (_dead)
					return;
				reenter(this)
				{
					if (_register)
					{
						yield send_register_request();
						if (_again)
						{
							yield send_register_request();
						}	
					}
					else
					{
						yield send_update_request();
						if(_again)
						{
							yield send_update_request();
						}
					}
				}
			}
#include <boost/asio/unyield.hpp>

			void close(ddns_status status)
			{
				auto self = shared_from_this();
				if (!_dead)
				{
					_dead = true;
					if (_cb)
						_cb(status);
					_cb = nullptr;
				}
			}

		public:
			ddns_impl(const std::function<void(ddns_status)>& cb, int timeout):_cb(cb),_timeout(timeout)
			{
			}
#ifdef DEBUG
			~ddns_impl()
			{
				std::cout << __FUNCTION__ << std::endl;
			}
#endif // DEBUG

			void do_reg(const reg_param& rp)
			{
				_rp = rp;
				go();
			}

			void do_update(const update_param& up)
			{
				_register = false;
				_up = up;
				go();
			}
		};

		inline void speco_register_ddns(const reg_param& rp, const std::function<void(ddns_status)>& cb, int timeout = 30)
		{
			std::make_shared<ddns_impl>(cb, timeout)->do_reg(rp);
		}

		inline void speco_update_ddns(const update_param& up, const std::function<void(ddns_status)>& cb, int timeout = 30)
		{
			std::make_shared<ddns_impl>(cb, timeout)->do_update(up);
		}
	}
}