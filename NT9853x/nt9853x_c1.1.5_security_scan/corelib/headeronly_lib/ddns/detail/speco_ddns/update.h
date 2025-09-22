#pragma once
#include <boost/format.hpp>
#include <boost/bind.hpp>
#include <boost/utility/string_view.hpp>
#include <boost/make_shared.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/enable_shared_from_this.hpp>
#include <boost/function.hpp>
#include <boost/logic/tribool.hpp>

#include <string>
#include <vector>

#include "speco_ddns_api.h"
#include "connect.h"
#include "service.h"

namespace speco_ddns
{
	struct ddns_update :public boost::enable_shared_from_this<ddns_update>
	{
	private:

		std::vector<char> _buf;
		std::string _series;
		std::string _mac_addr;
		std::function<void(boost::tribool, e_speco)> _cb;
		boost::tribool _type;// true 200 ok, false 400 , indeterminate 500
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

			reslut_pos = sv.find("invalid parameter");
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

		void result(e_speco ec = SUCCESS)
		{
			_cb(_type, ec);
		}

	public:
		ddns_update(const std::string& series, const std::string& mac_addr, std::function<void(boost::tribool, e_speco)> cb)
			:_series(series), _mac_addr(mac_addr), _cb(cb), _type(true)
		{
			_buf.reserve(1024);
			std::cout << "[speco_ddns]: create update\r\n\r\n";

		}

		~ddns_update()
		{
			std::cout << "[speco_ddns]: delete update \r\n\r\n";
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
				std::cout << _buf.data() << std::endl;
				if (!strcmp(reslut, "200"))
					_type = true;
				else if (!strcmp(reslut, "400"))
					_type = false;
				else
					_type = boost::indeterminate;

				parse();
			}
			else
			{
				_buf.insert(_buf.end(), pos, pos + len);
			}
		}
		void go()
		{
			_buf.clear();
			_buf.reserve(1024);
			boost::format url("/%s/update/?mac=%s");
			url% _series;
			url% _mac_addr;
			boost::make_shared<net_connect>("specoddns.net", "80", url.str(), std::bind(&ddns_update::data_cb, shared_from_this(), _1, _2, _3, _4),
				boost::ref(service::get_io_service()))->go();

		}
		//_ptr->stop();
	};



	

}
