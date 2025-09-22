#pragma once
#include <boost/date_time.hpp>
#include <boost/bind.hpp>
#include <boost/format.hpp>
#include <boost/smart_ptr.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/utility/string_view.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/smart_ptr/enable_shared_from_this.hpp>
#include <boost/asio/coroutine.hpp>
#include <boost/logic/tribool.hpp>
#include <boost/function.hpp>

#include <vector>
#include "speco_ddns_api.h"
#include "register.h"
#include "update.h"
#include <string>


#include "service.h"
#include "connect.h"

namespace speco_ddns
{
	struct operation_ddns :public boost::enable_shared_from_this<operation_ddns>
	{
	private:
		boost::shared_ptr<ddns_update> _update_ptr;
		input_parm _param;

		boost::asio::steady_timer _timer;
		boost::asio::coroutine _cor;
		bool _is_register;
		bool _is_timing;
		bool _dead;
		unsigned long long _timer_seq;

		boost::tribool _type;
		std::function<void(e_speco)> _cb;
		e_speco _result;

		void start_time()
		{
			++_timer_seq;
			_timer.expires_from_now(std::chrono::seconds(3600));
			_timer.async_wait(std::bind(&operation_ddns::on_time, shared_from_this(), _timer_seq));
			_is_timing = true;
		}

		void on_time(unsigned long long timer_seq)
		{
			if (_dead)
				return;
			_is_timing = false;
			if (_timer_seq == timer_seq)
			{
				_update_ptr = boost::make_shared<ddns_update>(_param.series, _param.mac_addr, std::bind(&operation_ddns::back_cb, shared_from_this(), _1, _2));
				_update_ptr->go();
			}
		}

		void close_time()
		{
			++_timer_seq;
			_timer.cancel();

		}

		void callback(boost::tribool ret, e_speco ec)
		{
			_type = ret;
			_result = ec;
			go_internal();
		}

		void back_cb(boost::tribool ret, e_speco ec)
		{
			if (_dead)
			{
				return;
			}
			if (ret == true && ec == SUCCESS)
			{
				start_time();
				return;
			}
			if (boost::indeterminate(_type))
			{
				_update_ptr = boost::make_shared<ddns_update>(_param.series, _param.mac_addr, std::bind(&operation_ddns::back_cb, shared_from_this(), _1, _2));
				_update_ptr->go();
			}
		}

		void regist()
		{
			boost::make_shared<ddns_register>(_param, std::bind(&operation_ddns::callback, shared_from_this(), _1, _2))->go();
		}

		void update()
		{
			boost::make_shared<ddns_update>(_param.series, _param.mac_addr, std::bind(&operation_ddns::callback, shared_from_this(), _1, _2))->go();

		}
		void go_internal()
		{
			reenter(_cor)
			{
				for (;;)
				{

					if (_is_register)
					{
						yield	regist();

						if (_type == false)
						{
							_cb(NETWORK_FAILED);
							stop();
							yield continue;
						}
						if (boost::indeterminate(_type))
						{
							continue;
						}
						else
							if (_result != SUCCESS)
							{
								_cb(_result);
								stop();
								yield continue;
							}
					}

					yield update();
					if (_type == false)
					{
						_cb(FAILED);
						stop();
						yield continue;
					}

					if (boost::indeterminate(_type))
					{
						continue;
					}

					_cb(_result);
					if (_result != SUCCESS)
					{
						stop();
						yield continue;
					}
					_dead = false;
					start_time();
					yield;

				}
			}
		}
		

	





	public:
		operation_ddns(const input_parm& param, const std::function<void(e_speco)>& cb) :_param(param), _timer(service::get_io_service()),
			_is_register(true), _is_timing(false), _dead(false), _timer_seq(1), _type(true), _cb(cb), _result(SUCCESS) {}
		~operation_ddns()
		{

		}
#include <boost/asio/yield.hpp>

	
		void set(const input_parm& param)
		{
			if (!_is_timing)
				_update_ptr.reset();
			close_time();
			if (_param.ddns_name != param.ddns_name || _param.web_port != param.web_port || _param.rtsp_port != param.rtsp_port)
			{
				_is_register = true;
			}
			else
			{
				_is_register = false;
			}
			_param.series = param.series;
			_param.ddns_name = param.ddns_name;
			_param.mac_addr = param.mac_addr;
			_param.fw_version = param.fw_version;
			_param.model = param.model;
			_param.rtsp_port = param.rtsp_port;
			_param.web_port = param.web_port;

			go_internal();
		}


		void go()
		{
			service::async_call(std::bind(&operation_ddns::go_internal, shared_from_this()));
		}

		void stop()
		{
			if (!_dead)
			{
				_dead = true;
				if (_update_ptr)
					_update_ptr.reset();
				close_time();
			}
		}
	};




#include <boost/asio/unyield.hpp>
}

