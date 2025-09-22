#pragma once

#include <boost/function.hpp>
#include <boost/typeof/typeof.hpp>

#include <hl/context.h>
#include <hl/json.h>
#include <hl/vector.h>
#include <hl/mutex.h>

namespace rs_common
{
	class device_info
	{
		hl::mutex _mutex;
		hl::json::shared_value _doc;
		boost::container::vector<std::function<void(const hl::json::shared_value&)> > _cbs;

		device_info()
		{
			_cbs.reserve(32);
		}

		static device_info& instance()
		{
			static device_info s_device_info;
			return s_device_info;
		}

		void init_internal(const hl::json::Value& doc)
		{
			hl::mutex::scoped_lock lock(_mutex);

			_doc = doc;

			for (BOOST_AUTO(it, _cbs.begin()); it != _cbs.end(); ++it)
			{
				hl::context::main::post(std::bind(*it, _doc));
			}

			_cbs.clear();
		}

		void get_internal(const std::function<void(const hl::json::shared_value&)>& cb)
		{
			hl::mutex::scoped_lock lock(_mutex);

			if (_doc.access() == hl::json::null_value())
			{
				_cbs.emplace_back(cb);
			}
			else
			{
				hl::context::main::post(std::bind(cb, _doc));
			}
		}

	public:
		static void init(const hl::json::Value& doc)
		{
			instance().init_internal(doc);
		}

		static void get(const std::function<void(const hl::json::shared_value&)>& cb)
		{
			instance().get_internal(cb);
		}
	};
}


/*
#include <boost/asio.hpp>
#include <hl/version_check/boost_impl.h>
#include <hl/version_check/rapidjson_impl.h>
#include <rs_common/device_info.h>

#include <iostream>

void get(const hl::json::shared_value& doc, int i)
{
	hl::json::string s(doc);
	std::cout << i << ":" << s.data() << std::endl;;
}


int main()
{
	rs_common::device_info::get(std::bind(get, std::placeholders::_1, 1));
	rs_common::device_info::get(std::bind(get, std::placeholders::_1, 2));
	rs_common::device_info::get(std::bind(get, std::placeholders::_1, 3));

	hl::json::document doc;
	doc.AddMember("a", 111, doc.GetAllocator());
	doc.AddMember("b", 222, doc.GetAllocator());

	rs_common::device_info::init(doc);


	rs_common::device_info::get(std::bind(get, std::placeholders::_1, 4));
	rs_common::device_info::get(std::bind(get, std::placeholders::_1, 5));
	rs_common::device_info::get(std::bind(get, std::placeholders::_1, 6));

	Sleep(1000000);
}
*/
