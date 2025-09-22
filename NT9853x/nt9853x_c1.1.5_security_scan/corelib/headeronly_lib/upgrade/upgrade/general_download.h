#pragma once

#include <boost/asio.hpp>
#include <functional>
#include <boost/enable_shared_from_this.hpp>
#include <functional>
#include <boost/lexical_cast.hpp>
#include <boost/utility/string_view.hpp>
#include <iostream>
#include "connect.h"

namespace firmware_upgrade
{
	struct general_download : public hl::strand::cpu, public boost::enable_shared_from_this<general_download>
	{
	private:
		boost::tribool _ret;
		std::string _path;
		std::string _range;
		std::string _ip;
		std::string _port;
		bool _is_ssl;
		get_package_parm _package_param;
		unsigned int _len;
		data_callback_type _data_cb;
		boost::shared_ptr<net_connect> _net_connect;

		void data_cb_intel(boost::tribool ret, unsigned int body_size, const hl::shared_buffer& data)
		{
			if (boost::indeterminate(ret))
			{
				_len += data.size();
			}

			HL_CALL_STACK_FRAME("firmware_upgrade_data_cb");

			_data_cb(ret, _len, body_size, data);
		}

		void go_intel()
		{
			_net_connect = boost::make_shared<net_connect>(_ip, _port, _is_ssl, _path, _range, _package_param.certificate,
				HL_STRAND_BIND(&general_download::data_cb_intel, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
			_net_connect->go();
		}

		void stop_internal()
		{
			if (_net_connect)
			{
				_net_connect->stop();
				_net_connect.reset();
			}
		}

		void read_internal()
		{
			if (_net_connect)
				_net_connect->read();
		}

		bool parse()
		{
			const std::string& http___ = "http://";
			const std::string& https___ = "https://";			
			std::string temp_data = _package_param.package;

			if (temp_data.find(http___) == 0) 
			{
				temp_data = temp_data.substr(http___.length());
				_is_ssl = false;
			}
			else if (temp_data.find(https___) == 0) 
			{
				temp_data = temp_data.substr(https___.length());
				_is_ssl = true;
			}
			else 
			{
				return false;
			}

			std::size_t idx = temp_data.find('/');
		
			if (std::string::npos == idx)
			{
				_path = "/";
				idx = temp_data.size();
			}
			else
			{
				_path = temp_data.substr(idx);
			}

			_ip = temp_data.substr(0, idx);
			idx = _ip.find(':');

			if (std::string::npos == idx) 
			{
				if (!_is_ssl)
					_port = "80";
				else
					_port = "443";
			}
			else 
			{
				_port = _ip.substr(idx + 1);
				_ip = _ip.substr(0, idx);
			}

			return true;
		}
	public:
		void stop()
		{
			HL_STRAND_ENSURE(&general_download::stop, shared_from_this());

			stop_internal();
		}

		void read()
		{
			HL_STRAND_ENSURE(&general_download::read, shared_from_this());

			read_internal();
		}

		void go()
		{
			HL_STRAND_ENSURE(&general_download::go, shared_from_this());

			bool ret = parse();
			if (!ret)
			{
				std::cout << "[general_download.h]" << "<" << __LINE__ << ">:" << "the url is error\n";
				_data_cb(false, 0, 0, hl::shared_buffer());
			}

			if (_package_param.end == 0)
				_range = "";
			else
			{
				try
				{
					std::string end = boost::lexical_cast<std::string>(_package_param.end - 1);
					std::string begin = boost::lexical_cast<std::string>(_package_param.begin);
					_range = begin + "-" + end;
				}
				catch (boost::bad_lexical_cast&ec)
				{
					std::cout << "[general_download.h]" << "<" << __LINE__ << ">:" <<ec.what() << std::endl;
					return;
				}
			}

			go_intel();
		}

		general_download(const get_package_parm & parm)
		{
			_package_param = parm;
			_data_cb = _package_param.cb;
			_len = 0;
		}
	};
}
