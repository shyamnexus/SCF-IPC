#pragma once

#include <boost/function.hpp>
#include <string>
#include <fstream>
#include <algorithm>
#include <hl/net_driver.h>
#include <upgrade/upgrade/api.h>
#include "connect.h"

namespace firmware_upgrade
{
	
		void impl::get_general(const get_package_parm& parm)
		{
			HL_STRAND_ENSURE(&impl::get_general, shared_from_this(), parm);

			download = boost::make_shared<general_download>(parm);
			download->go();
		}

		void impl::stop()
		{
			HL_STRAND_ENSURE(&impl::stop, shared_from_this());

			if (download)
			{
				download->stop();
				download.reset();
			}
		}

		void impl::read()
		{
			HL_STRAND_ENSURE(&impl::read, shared_from_this());

			if (download)
				download->read();
		}
	


		auto_resume::auto_resume():_timer(get_strand()), _timer_timeout(get_strand())
		{
			_last_begin = 0;
			_tick = 0;
			_timeout_tick = 0;
			_dead = false;
			_flag = false;
		}

		void auto_resume::data_cb(boost::tribool tribool, unsigned int download_size, unsigned int total_size, const hl::shared_buffer& data, unsigned long long tick)
		{
			if (_dead)
				return;

			if (tick != _tick)
				return;

			if (tribool == true)
			{
				if (_extern_cb)
				{
					_extern_cb(tribool, _gpp.begin + download_size, _gpp.end + total_size, data);
					_extern_cb = NULL;
				}
				
printf("\033[0;32mAPP[LHP][%s]line[%d]  \033[0;39m\n",__func__,__LINE__);
				stop_internal();
			}

			else if (tribool == false)
			{
				++_tick;

				_last_begin = _gpp.begin;
				
				_gpp.cb = HL_STRAND_BIND(&auto_resume::data_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, _tick);
				_timer.expires_after(std::chrono::seconds(1));
				_timer.async_wait(HL_STRAND_BIND(&auto_resume::on_timer, shared_from_this()));
			}

			else
			{
				if (_gpp.end == 0)
					_gpp.end = total_size;
				_timeout_tick = 0;

				_gpp.begin = _last_begin + download_size;

				if (_extern_cb)
					_extern_cb(tribool, _gpp.begin, _gpp.end, data);
			}
		}

		void auto_resume::on_timer()
		{
			if (_dead)
				return;

			_impl->get_general(_gpp);
		}

		void auto_resume::start_time()
		{
			_timer_timeout.expires_after(std::chrono::seconds(1));
			_timer_timeout.async_wait(HL_STRAND_BIND(&auto_resume::on_timeout, shared_from_this()));
		}

		void auto_resume::on_timeout()
		{
			if (_dead)
				return;

			if (++_timeout_tick >= _timeout) {
printf("\033[0;32mAPP[LHP][%s]line[%d]  \033[0;39m\n",__func__,__LINE__);
				stop_internal();
			}else
				start_time();
		}

		void auto_resume::start(const get_package_parm& parm, unsigned int timeout)
		{
			HL_STRAND_ENSURE(&auto_resume::start, shared_from_this(), parm, timeout);
			if (_dead)
				return;

			std::cout << "[api.h]" << "<" << __LINE__ << ">:" << "start\n";
			std::cout << "url" << "<" << __LINE__ << ">:" << parm.package << std::endl;
			std::cout << "begin" << "<" << __LINE__ << ">:" << parm.begin << std::endl;
			std::cout << "end" << "<" << __LINE__ << ">:" << parm.end << std::endl;

			if (timeout)
			{
				_timeout = timeout;
				start_time();
			}

			_last_begin = parm.begin;

			_extern_cb = parm.cb;
			_gpp = parm;
			_impl = boost::make_shared<impl>();
			_gpp.cb = HL_STRAND_BIND(&auto_resume::data_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, _tick);
			_impl->get_general(_gpp);
		}

		void auto_resume::pause()
		{
			HL_STRAND_ENSURE(&auto_resume::pause, shared_from_this());
			if (_dead)
				return;

			std::cout << "[api.h]" << "<" << __LINE__ << ">:" << "pause\n";

			_last_begin = _gpp.begin;
			++_tick;
			_flag = true;

			_impl->stop();
		}

		void auto_resume::conti()
		{
			HL_STRAND_ENSURE(&auto_resume::conti, shared_from_this());
			if (_dead)
				return;

			std::cout << "[api.h]" << "<" << __LINE__ << ">:" << "conti\n";

			if (_flag)
			{
				_gpp.cb = HL_STRAND_BIND(&auto_resume::data_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4, _tick);
				_impl->get_general(_gpp);
			}
				
			_flag = false;
		}

		void auto_resume::stop_internal()
		{
			std::cout << "[api.h]" << "<" << __LINE__ << ">:" << "stop\n";

			if (!_dead)
			{
				_dead = true;
				_timer.cancel();
				_timer_timeout.cancel();

				++_tick;

				if (_extern_cb)
				{
					_extern_cb(false, _gpp.begin, _gpp.end, hl::shared_buffer());
					_extern_cb = NULL;
				}

				_impl->stop();
			}
		}

		void auto_resume::stop()
		{
		
			HL_STRAND_ENSURE(&auto_resume::stop, shared_from_this());
printf("\033[0;32mAPP[LHP][%s]line[%d]  \033[0;39m\n",__func__,__LINE__);
			stop_internal();
		}
}
