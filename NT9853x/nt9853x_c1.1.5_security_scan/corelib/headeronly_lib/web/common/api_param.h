#pragma once

#include <boost/container/map.hpp>
#include <boost/container/vector.hpp>

#include <hl/smart_buffer.h>
#include <hl/http/server.h>

#include <string>

namespace web
{
	struct register_api_param
	{
		std::string prefix;
		bool is_internal;
		int max_body_size;
		bool is_auth; // token 
		bool is_exact;
		bool is_flush_session;
		unsigned int timeout;
		bool is_onvif;
		bool is_post;
		bool is_safe;

		std::function<bool()> is_dynamic_auth_cb;

		char auth_type;

		enum
		{
			e_only_session = 0x01,
			e_only_digest = 0x02,
			e_only_basic = 0x04,
			e_all = 0x03
		};

		BOOST_DEFAULTED_FUNCTION(register_api_param(), {});

		register_api_param(const std::string& prefix) : prefix(prefix)
		{
			
		}

		// real_timeout = timeout * 5
		register_api_param(const std::string& prefix, bool is_internal, int max_body_size, bool is_auth, bool is_exact, bool is_flush = true, unsigned int timeout = 12)
			: prefix(prefix), is_internal(is_internal), max_body_size(max_body_size), is_auth(is_auth), is_exact(is_exact), is_flush_session(is_flush), timeout(timeout), is_onvif(false), is_post(true)
		{
			auth_type = e_only_session;
			is_safe = false;
		}

		bool operator<(const register_api_param& x) const
		{
			return prefix < x.prefix;
		}
	};

	struct api_req_info
	{
		enum platform
		{
			normal = 0,
			cloud = 1
		};
		hl::shared_buffer body;
		hl::http::request req;
		std::string user;
		std::string remote_ip;
		std::string session_id;
		std::string token;
		bool is_https;
		bool is_access_control_allow_origin;
		std::string local_ip;
		unsigned short local_port;
		platform plat{};
		api_req_info(const boost::shared_ptr<std::vector<char> >& v_body, const hl::http::request& req, const std::string& user, const std::string& remote_ip, const std::string& session_id, const std::string& token, bool is_https = false,
			bool access_control_allow_origin = false, const std::string& local_ip = "", unsigned short local_port = 80)
			: body(v_body->data(), v_body->size(), v_body), req(req), user(user), remote_ip(remote_ip), session_id(session_id), token(token), is_https(is_https), is_access_control_allow_origin(access_control_allow_origin),
			local_ip(local_ip), local_port(local_port)

		{

		}
	};

	struct header_fields
	{
		struct header
		{
			std::string name;
			std::string value;
		};

		std::vector<header> headers;
	};
}
