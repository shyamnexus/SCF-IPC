#pragma once

#include <boost/smart_ptr.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/function.hpp>
#include <string>

namespace speco_ddns
{
	typedef enum _e_speco
	{
		SUCCESS = 0,					//	Succeeded.
		NETWORK_FAILED,				//  network fail
		FAILED,						//	Failed.
		INVALID_PARAM,				//	Failed, an invalid parameter was passed to the returning function.
		DECIVE_ALREADY_REGISTER,	//	Failed, device already registered.
		DEVICE_UNKOWN,				//	Failed, unknown device.
		DEVICE_NEED_UPDATE			//	Failed, device needs updating to latest version.
	}e_speco;

	struct input_parm
	{
		std::string series;
		std::string ddns_name;
		std::string mac_addr;
		std::string web_port;
		std::string rtsp_port;
		std::string model;
		std::string fw_version;
	};
	//typedef void(*up_callback)(_e_spceo err);
}

#include "operation.h"
#include "connect.h"
#include "service.h"

namespace speco_ddns
{
	inline boost::shared_ptr<operation_ddns>& g_dev()
	{
		static	boost::shared_ptr<operation_ddns> g_dev;
		return g_dev;
	}
	inline void init_internal(const input_parm& parm, const std::function<void(e_speco)>& cb)
	{
		if (!g_dev())// if s_dev is not exist ,create it
		{
			std::cout << "[speco_ddns]: create dev\n";
			g_dev() = boost::make_shared<operation_ddns>(parm, cb);//create
			g_dev()->go();//run
		}
		else
		{
			service::async_call(std::bind(&operation_ddns::set, g_dev(), parm));
		}
	}

	inline void init(const input_parm& param, const std::function<void(e_speco)>& cb)//post 
	{
		service::async_call(std::bind(&init_internal, param, cb));
	}

	inline void stop_internal()
	{
		if (g_dev())
		{
			g_dev()->stop();
			g_dev().reset();
		}
	}

	inline void stop()
	{
		service::async_call(std::bind(&stop_internal));
	}
}

