#pragma once
#include <hl/random_connect/random_connect.h>
#include <boost/asio/coroutine.hpp>
#include <boost/format.hpp>
#include <boost/archive/iterators/base64_from_binary.hpp>
#include <boost/archive/iterators/binary_from_base64.hpp>
#include <boost/archive/iterators/transform_width.hpp>
#include <ddns/detail/dyndns/detail/dyndns.h>
#include <sstream>
#include <ddns/detail/ddns_dbg.h>
#define DDNS_DBG_CHANGEIP(...) DDNS_DBG("CHANGEIP_DDNS", ##__VA_ARGS__)
namespace ddns
{
	namespace changeip_ddns
	{
		struct __ddns;
		typedef ho::net_service2<__ddns> changeip_service;

		enum ddns_state
		{
			encode_error = -4,
			network_error = -3,
			need_premium_dns = -2,
			hostname_error = -1,
			unknown = 0,
			ok
		};

		struct changeip_ddns_para
		{
			std::string userid;
			std::string password;
			std::string hostname;
			std::string verify_file;
			std::function<void(ddns_state)> callback;
		};

		class changeip: public std::enable_shared_from_this<changeip>, public boost::asio::coroutine
		{
			bool _dead{ false };
			std::string _wan_ip;
			changeip_ddns_para _para;
			random_connect::resolver_param _rp;
			std::shared_ptr<void> _cb_ptr;
			ddns_state _state{ unknown };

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

			void on_get_wan_ip(const std::shared_ptr<void>& ptr, const std::shared_ptr<std::vector<char>>& buf)
			{
				if (_dead)
					return;
				if (buf->empty())
				{
					DDNS_DBG_CHANGEIP("send content error! random_connect try over!");
					random_connect::close(ptr);
					close(network_error);
					return;
				}
				std::string body(buf->data());
				random_connect::close(ptr);
				if (body.find("\r\n\r\n") != body.npos)
				{
					_wan_ip = body.substr(body.find("\r\n\r\n") + 4);
				}
				else
				{
					close(network_error);
					return;
				}
				go();
				return;
			}

			void get_wan_ip()
			{
				_rp.send_content.clear();
				_rp.host = "dynamic.zoneedit.com";
				_rp.send_content.append("GET /checkip.html HTTP/1.1\r\n");
				_rp.send_content.append("Host: dynamic.zoneedit.com\r\n\r\n");
				_rp.data_cb = std::bind(&changeip::on_get_wan_ip, shared_from_this(), std::placeholders::_1, std::placeholders::_2);
				random_connect::start(changeip_service::get_io_service(), _rp);
			}

			void on_do_ddns(const std::shared_ptr<void>& ptr, const std::shared_ptr<std::vector<char>>& buf)
			{
				if (_dead)
					return;
				if (buf->empty())
				{
					DDNS_DBG_CHANGEIP("send content error! random_connect try over!");
					random_connect::close(ptr);
					close(network_error);
					return;
				}
				std::string body(buf->data());
				_cb_ptr = ptr;
				if (body.find("\r\n") != body.npos)
				{
					std::string line;
					std::vector<std::string> lines;
					body = body.substr(0,body.find("\r\n"));
					if (body.find("200") != body.npos)
					{
						close(ok);
						return;
					}
					else if (body.find("402") != body.npos)
					{
						close(need_premium_dns);
						return;
					}
					else if(body.find("422") != body.npos)
					{
						close(hostname_error);
						return;
					}
					else
					{
						DDNS_DBG_CHANGEIP("recv content:%s", buf->data());
						close(unknown);
						return;
					}
				}
			}

			void do_ddns()
			{
				auto auth = _para.userid + ":" + _para.password;
				if (!base64_encode(auth))
				{
					DDNS_DBG_CHANGEIP("userid or password base64 encode error!pls check!");
					close(encode_error);
					return;
				}
				if (_wan_ip.empty())
				{
					DDNS_DBG_CHANGEIP("get wan ip failed!");
					close(network_error);
					return;
				}
				_rp.send_content.clear();
				_rp.host = "nic.ChangeIP.com";
				boost::format content("GET /nic/update?ip=%1%&hostname=%2%&set=*1&offline=NO HTTP/1.1\r\n"\
					"Host: nic.ChangeIP.com\r\n"\
				"Authorization: Basic %3%\r\n\r\n");
				content% _wan_ip% _para.hostname% auth;
				_rp.send_content = content.str();
				_rp.data_cb = std::bind(&changeip::on_do_ddns, shared_from_this(), std::placeholders::_1, std::placeholders::_2);
				random_connect::start(changeip_service::get_io_service(), _rp);
			}

#include <boost/asio/yield.hpp>
			void go()
			{
				if (_dead)
					return;
				reenter(this)
				{
					yield get_wan_ip();
					yield do_ddns();
				}
			}
#include <boost/asio/unyield.hpp>

			void close(ddns_state state)
			{
				if (!_dead)
				{
					_dead = true;
					if (_para.callback)
						_para.callback(state);
				}
				if (_cb_ptr)
				{
					random_connect::close(_cb_ptr);
					_cb_ptr = NULL;
				}
				_para.callback = NULL;
			}
		public:
			changeip(const changeip_ddns_para& para):_para(para)
			{
				_rp.is_ssl = true;
				_rp.port = "443";
				_rp.time_out = 10;
				_rp.verify_file = para.verify_file;
			}

			void start()
			{
				go();
			}
		};

		inline void changeip_ddns_start(const changeip_ddns_para& para)
		{
			std::make_shared<changeip>(para)->start();
		}
	}
}