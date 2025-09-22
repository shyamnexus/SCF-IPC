#pragma once

#include <boost/enable_shared_from_this.hpp>

#include <hl/strand.h>

#include "detail/get_wanip.h"
#include <ddns/detail/base64.h>

namespace ddns_vantech
{
	struct update_info
	{
		std::string host_name;
		std::string user;
		std::string password;
	};

	class updater : public hl::strand::cpu, public boost::enable_shared_from_this<updater>
	{
		class impl : public hl::strand::cpu, public boost::asio::coroutine, public boost::enable_shared_from_this<impl>
		{
			bool _dead;
			std::string _host;
			std::string _port;
			std::string _wanip;
			update_info _param;
			std::function<void(const std::string& ret)> _cb;

			boost::shared_ptr<get_wanip> _get_wanip;
			boost::shared_ptr<connection> _update_connect;

			void on_getwanip(const std::string& ip)
			{
				if (_dead)
					return;

				if (ip.empty())
				{
					_cb("get wapip error");
					close();
					return;
				}
				else
				{
					_wanip = ip;
					DDNS_DBG_VANTECH("wan_ip:%s", _wanip.c_str());
					go();
				}
			}

			void do_update()
			{
				std::string auth;
				auth.append(_param.user);
				auth.append(":");
				auth.append(_param.password);
				auth = ddns::base64_encode(auth);

				boost::format msg("GET /nic/update/default.aspx?hostname=%1%&myip=%2% HTTP/1.1\r\n" \
					"Host: %3%\r\n" \
					"Authorization: Basic %4%\r\n\r\n");
				msg% _param.host_name% _wanip% _host% auth;
				_update_connect = boost::make_shared<connection>(_host, _port);
				_update_connect->send(hl::shared_buffer(msg.str().c_str(), msg.size()), std::bind(&impl::on_update, shared_from_this(), std::placeholders::_1));
			}

			void on_update(const hl::shared_buffer& ret)
			{
				if (_dead)
					return;

				if (!_cb)
					return;

				if (!ret.size())
				{
					_cb("connection error");
					close();
					return;
				}

				std::string str((char*)ret.data(), ret.size());
				std::string ret_arr[] = { "good", "nochg", "badauth", "nohost", "badsys", "911" };
				for (int i = 0; i < 6; i++)
				{
					if (str == ret_arr[i])
					{
						_cb(str);
						close();
						return;
					}
				}
				_cb("unkown update result");
				close();
			}

			void close()
			{
				if (_dead)
					return;

				_dead = true;
				_cb = NULL;
				if (_get_wanip)
				{
					_get_wanip->stop();
					_get_wanip.reset();
				}
				if (_update_connect)
				{
					_update_connect->stop();
					_update_connect.reset();
				}
			}

#include <boost/asio/yield.hpp>
			void go()
			{
				if (_dead)
					return;

				reenter(this)
				{
					_get_wanip = boost::make_shared<get_wanip>(std::bind(&impl::on_getwanip, shared_from_this(), std::placeholders::_1));
					yield _get_wanip->get();
					yield do_update();
				}
			}
#include <boost/asio/unyield.hpp>

		public:
			impl(const update_info& param, const std::function<void(const std::string& ret)>& cb)
				: _dead(false), _host("www.vantechdns.net"), _port("80"), _param(param), _cb(cb)
			{
			}
#ifdef DBG
			~impl()
			{
				DDNS_DBG_VANTECH("~impl\n");
			}
#endif
			void start()
			{
				HL_STRAND_ENSURE(&impl::start, shared_from_this());
				go();
			}

			void stop()
			{
				HL_STRAND_ENSURE(&impl::stop, shared_from_this());
				close();
			}
		};

		boost::shared_ptr<impl> _impl;

	public:
		updater(const update_info& param, const std::function<void(const std::string& ret)>& cb)
			: _impl(boost::make_shared<impl>(param, cb))
		{
		}

#ifdef DBG
		~updater()
		{
			DDNS_DBG_VANTECH("~updater\n");
		}
#endif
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