#pragma once
#include <boost/function.hpp>
#include <string>

namespace speco_ddns
{
	typedef enum _e_speco
	{
		SUCCESS=0,					//	Succeeded.
		NETWORK_FAILED,				//  network fail
		FAILED,						//	Failed.
		INVALID_PARAM,				//	Failed, an invalid parameter was passed to the returning function.
		DECIVE_ALREADY_REGISTER,	//	Failed, device already registered.
		DEVICE_UNKOWN,				//	Failed, unknown device.
		DEVICE_NEED_UPDATE			//	Failed, device needs updating to version.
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
	
	void init(const input_parm& parm, const boost::function<void(e_speco)>&);
	void stop();
}
