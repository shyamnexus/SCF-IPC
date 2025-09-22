#pragma once

#include <functional>
#include <string>

namespace ddns
{
	struct mydns_param
	{
		std::string mid;
		std::string pwd;
		std::string cacert_pem_path;
		int time_out;
	};

	enum mydns_code
	{
		MYDNS_DDNS_BOTH_SUCCESS = 0,
		MYDNS_DDNS_IPV4_SUCCESS = 1,
		MYDNS_DDNS_IPV6_SUCCESS = 2,
		MYDNS_LOGIN_ERROR = -1,
		MYDNS_IPV4_OR_IPV6_ADDRESS_NOT_FOUND = -2,
		MYDNS_IPV4_AND_IPV6_ADDRESS_NOT_GET = -3,
		MYDNS_OTHER_ERROR = -99
	};

	using cb_type = std::function<void(const std::string&, mydns_code)>;
	static void mydns_start(const mydns_param& param, const cb_type& cb);
}