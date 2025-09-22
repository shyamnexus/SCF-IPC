#pragma once
#include <hl/strand.h>
#include <hl/smart_buffer.h>
#include <boost/logic/tribool.hpp>
#include <boost/asio/steady_timer.hpp>

namespace firmware_upgrade
{
	typedef hl::strand::callback<void(boost::tribool tribool, unsigned int download_size, unsigned int total_size, const hl::shared_buffer& data)> data_callback_type;
	struct get_package_parm
	{
		std::string package;
		std::string certificate;
		unsigned int begin;
		unsigned int end;
		data_callback_type cb;
	};
}

#include "general_download.h"
namespace firmware_upgrade
{

	struct impl : public hl::strand::cpu, public boost::enable_shared_from_this<impl>
	{
		boost::shared_ptr<general_download> download;
	public:
		void get_general(const get_package_parm& parm);
		void stop();
		void read();
	};

	class auto_resume : public hl::strand::cpu, public boost::enable_shared_from_this<auto_resume>
	{
		boost::asio::steady_timer _timer;
		boost::asio::steady_timer _timer_timeout;
		boost::shared_ptr<impl> _impl;
		data_callback_type _extern_cb;
		get_package_parm _gpp;

		unsigned long long _tick;
		unsigned int _timeout;
		unsigned int _timeout_tick;
		bool _dead;
		bool _flag;
		unsigned int _last_begin;
	public:
		auto_resume();
		void data_cb(boost::tribool tribool, unsigned int download_size, unsigned int total_size, const hl::shared_buffer& data, unsigned long long tick);
		void on_timer();
		void start_time();
		void on_timeout();
		void start(const get_package_parm& parm, unsigned int timeout);
		void pause();
		void conti();
		void stop_internal();
		void stop();
	};
}