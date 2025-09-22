#pragma once
#include <boost/format.hpp>
#include <boost/utility/string_view.hpp>
#include <boost/make_shared.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/enable_shared_from_this.hpp>
#include <boost/logic/tribool.hpp>

#include <vector>
#include "connect.h"
#include "speco_ddns_api.h"
#include "service.h"

namespace speco_ddns
{

	struct ddns_register :public boost::enable_shared_from_this<ddns_register>
	{
	private:

		input_parm  _param;
		std::vector<char> _buf;
		boost::tribool _type;
		std::function<void(boost::tribool, e_speco)> _cb;

		void result(e_speco ec = SUCCESS)
		{
			_cb(_type, ec);

		}

		void data_cb(boost::tribool ret, const char* pos, size_t len, const char* reslut)
		{
			if (ret == false)
			{
				result(NETWORK_FAILED);
				return;
			}

			if (ret == true)
			{
				_buf.push_back('\0');
				std::cout << _buf.data();
				if (!strcmp(reslut, "200"))
				{
					_type = true;
					parse();
				}
				else if (!strcmp(reslut, "400"))
				{
					_type = false;
					result();
				}
				else
				{
					std::cout << __LINE__ << "\n\n\n\n";
					_type = boost::indeterminate;
					result();
				}



			}
			else
			{
				_buf.insert(_buf.end(), pos, pos + len);
			}
		}

		void parse()
		{
			boost::string_view sv(&_buf.front(), _buf.size());
			size_t pos = sv.find("Result");
			if (pos == boost::string_view::npos)
				result(FAILED);
			size_t reslut_pos = sv.find("Succeeded");
			if (reslut_pos != boost::string_view::npos)
			{
				result();
				return;
			}
			reslut_pos = sv.find("Failed.");
			if (reslut_pos != boost::string_view::npos)
			{
				result(FAILED);
				return;
			}

			reslut_pos = sv.find("an invalid parameter");
			if (reslut_pos != boost::string_view::npos)
			{
				result(INVALID_PARAM);
				return;
			}

			reslut_pos = sv.find("device already registered");
			if (reslut_pos != boost::string_view::npos)
			{
				result(DECIVE_ALREADY_REGISTER);
				return;
			}


			reslut_pos = sv.find("unknown device");
			if (reslut_pos != boost::string_view::npos)
			{
				result(DEVICE_UNKOWN);
				return;
			}

			reslut_pos = sv.find("device needs updating");
			if (reslut_pos != boost::string_view::npos)
			{
				result(DEVICE_NEED_UPDATE);
				return;
			}
		}

		
	public:

		ddns_register(const input_parm& param, std::function<void(boost::tribool, e_speco)>cb)
			:_param(param), _type(true), _cb(cb)
		{
			std::cout << "[speco_ddns]: register cteate \r\n\r\n";
			_buf.reserve(1024);
		}
		~ddns_register()
		{
			std::cout << "[speco_ddns]: register free \r\n\r\n";
		}
		void go()
		{
			_buf.clear();
			_buf.reserve(1024);
			boost::format url("/%s/register/?name=%s&mac=%s&port=%d&video=%d&model=%s&version=%s");
			url% _param.series;
			url% _param.ddns_name;
			url% _param.mac_addr;
			url% _param.web_port;
			url% _param.rtsp_port;
			url% _param.model;
			url% _param.fw_version;
			boost::make_shared<net_connect>("specoddns.net", "80", url.str(), std::bind(&ddns_register::data_cb, shared_from_this(), _1, _2, _3, _4),
				boost::ref(service::get_io_service()))->go();

		}


	};


	

	

	//	_ptr->stop();
}
