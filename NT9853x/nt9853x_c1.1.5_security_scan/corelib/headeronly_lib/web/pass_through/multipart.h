#pragma once

#include <hl/smart_buffer.h>
#include <hl/json.h>
#include <hl/map.h>
#include <hl/vector.h>
#include <hl/http/server.h>

#include <string>

#include <functional>
#include <boost/function.hpp>
#include <boost/typeof/typeof.hpp>
#include <boost/shared_ptr.hpp>
#include <hl/ipchg_notify.h>
#include "../common/api_param.h"

namespace web
{
	struct multipart_param
	{
		typedef boost::container::vector<std::pair<std::string, std::string> > headers_t;
		struct subpart
		{
			headers_t header;
			hl::shared_buffer body;
		};


		typedef std::function<void()> get_func_t;
		typedef std::function<void()> cancel_func_t;

		struct create_info
		{
			get_func_t get_func;
			cancel_func_t cancel_func;

			boost::shared_ptr<hl::http::reply> fail_reply;
		};

		typedef std::function<boost::shared_ptr<create_info>(const boost::shared_ptr<api_req_info>&)> create_func_t;
		create_func_t create;
	};

	namespace __detail
	{
		using namespace hl::http;

		class multipart : public hl::default_strand
		{

		};

		inline void on_register_multipart_api(bool ok, const server::connection_ptr& conn, const server::message_type& message)
		{

		}

		inline void register_multipart_api(const register_api_param& api_param, const multipart_param& mul_param)
		{
			server::register_request_handler(api_param.prefix, std::bind(on_register_multipart_api, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), api_param.is_internal, api_param.max_body_size, api_param.is_exact);
		}
	}

}