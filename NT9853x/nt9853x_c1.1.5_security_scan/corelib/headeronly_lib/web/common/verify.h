#pragma once

#include <hl/smart_buffer.h>
#include <hl/http/server.h>
#include <hl/json.h>
#include <hl/net_driver.h>

#include <string>
#include <vector>
#include <boost/container/vector.hpp>
#include <boost/typeof/typeof.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/fusion/adapted/boost_tuple.hpp>
#include <boost/fusion/include/boost_tuple.hpp>

#include "../common/api_param.h"
#include "../common/common.h"
#include "../user_manager/user_manager.h"
#include "../common/user_auth.h"
#include "../common/digest_server.h"
#include "../common/session_token_auth.h"
#include "../common/base64.h"

namespace web
{
	namespace __detail
	{
		using namespace hl::http;
		typedef boost::function<void()> session_certification;
		typedef boost::function<void(bool _true, session_certification _stop)> impl_certification;
		struct verify_pthread;
		typedef ho::net_service2<verify_pthread> verify_service;
		class verify : public hl::strand::cpu
		{
			boost::asio::steady_timer _steady_timer{ verify_service::get_io_service() };
			bool _dead;

			bool session_type_auth(const server::connection_ptr& conn, const register_api_param& param, const std::string& token, std::string& user_id, const std::string& sesseion_id)
			{
				auto port = pares_host_for_port(conn->req.host(), conn->is_ssl());
				if (conn->req.get_header_value("cookie").empty())
				{
					hl::http::build_error_code::bad_request_400(conn->rep, "no_login");
					return false;
				}

				if (!session_token_auth(conn->req.get_header_value("cookie"), token, user_id, conn->remote_ip(), param.is_flush_session, port))
				{
					boost::shared_ptr<void> last_uinfo = web::__detail::session_auth(conn->req.get_header_value("cookie"), conn->remote_ip(), port);

					if (last_uinfo)
					{
						hl::http::build_error_code::bad_request_400(conn->rep, "one_IE");
						return false;
					}
				}

				login::fail_sessions_info fail_sid_info;
				if (login::is_fail_session(sesseion_id, fail_sid_info))
				{
					hl::http::build_error_code::bad_request_400(conn->rep, fail_sid_info.reason);
					return false;
				}

				if (!session_token_auth(conn->req.get_header_value("cookie"), token, user_id, conn->remote_ip(), param.is_flush_session, port))
				{
					hl::http::build_error_code::bad_request_400(conn->rep, "expired");
					return false;
				}

				return true;
			}

			void renovate_start(const server::connection_ptr& conn)
			{
				if (_dead)
					return;
				_steady_timer.expires_from_now(std::chrono::seconds(10));
				_steady_timer.async_wait(std::bind(&verify::renovate_session, this, conn));
			}

			void renovate_session(const server::connection_ptr& conn)
			{
				if (_dead)
					return;
				std::string sessionid = pares_session(conn->req.get_header_value("cookie"), pares_host_for_port(conn->req.host(), conn->is_ssl()));
				hl::expiration::flush_expired(web::login::get_scope(), sessionid);
				renovate_start(conn);
			}

			void renovate_stop()
			{
				if (!_dead)
				{
					_dead = true;
					_steady_timer.cancel();
				}
			}

			std::vector<std::string> basic_parse(std::string authorization)
			{
				std::string type = authorization.substr(0, 5);
				authorization.erase(0, 6);
				std::vector<std::string> basic;
				if (authorization.empty() || type != "Basic")
					return basic;
				std::string authorization_decode = base64::decode(authorization.data(), authorization.size());
				int position = authorization_decode.find(':');
				std::string authorization_name = authorization_decode.substr(0, position);
				std::string authorization_password = authorization_decode.erase(0, position + 1);
				basic.push_back(authorization_name);
				basic.push_back(authorization_password);			
				return basic;
			}
		public:

			void on_certification_api(const server::connection_ptr& conn, const register_api_param& param, const __detail::impl_certification& cb)
			{
				if (conn->req.method() != "POST" && param.is_post)
				{
					hl::http::build_error_code::method_not_allowed_405(conn->rep, "POST");
					conn->write_reply(NULL, true);
					cb(false, NULL);
					return;
				}
				
				bool is_dynamic_auth = false;
				if (param.is_dynamic_auth_cb && param.is_dynamic_auth_cb())
					is_dynamic_auth = true;

				if (param.is_auth && !is_dynamic_auth)
				{
					if ((param.auth_type & param.e_only_session) == param.e_only_session)
					{
						std::string user_id;
						std::string sesseion_id = pares_session(conn->req.get_header_value("cookie"), pares_host_for_port(conn->req.host(), conn->is_ssl()));
						std::string token = conn->req.get_header_value("x-csrftoken");
						if (session_type_auth(conn, param, token, user_id, sesseion_id))
						{
							renovate_start(conn);
							cb(true, boost::bind(&verify::renovate_stop, this));
							return;
						} 

						if (param.auth_type == param.e_only_session || ((param.auth_type & param.e_only_session) == param.e_only_session && sesseion_id.size() && token.size()))
						{
							conn->auth_result(false, false);
							conn->write_reply(NULL, true);
							cb(false, NULL);
							return;
						}
					}

					conn->rep->reset();

					std::string authorization_reserve = conn->req.get_header_value("authorization");
					std::string type = authorization_reserve.substr(0, 6);
			
					if ((param.auth_type & param.e_only_digest) == param.e_only_digest && (type == "Digest" || type == ""))
					{
						user_auth::auth_result_2 ar2;
						std::string authorization = conn->req.get_header_value("authorization");
						std::string authenticate;
						bool is_invok_auth2 = false;
						ar2 = digest_server::authenticate(authorization.c_str(), authenticate, conn->req.method().c_str(), conn->remote_ip(), is_invok_auth2, parse_details::rfc2617, parse_details::protocol::http_no_session);
						conn->rep->set_header("WWW-Authenticate", authenticate);
						if (ar2.result != user_auth::RES_OK)
						{
							//if (is_invok_auth2)
							//	conn->rep->set_code(conn->rep->bad_request);
							//#else							
							conn->rep->set_code(conn->rep->unauthorized);
							conn->auth_result(false, false);
							conn->write_reply(NULL, true);
							cb(false, NULL);
							return;
						}
						else
						{
							cb(true, NULL);
							return;
						}
					}

					if ((param.auth_type & param.e_only_basic) == param.e_only_basic && (type == "Basic " || type == ""))
					{
						user_auth::auth_result_2 ar2;
						std::string authorization = conn->req.get_header_value("authorization");
						std::vector<std::string> keep = basic_parse(authorization);
						conn->rep->set_header("WWW-Authenticate", "Basic");
						if (keep.size())
						{
							std::string authorization_name = keep.front();
							std::string authorization_password = keep.back();
							ar2 = user_auth::auth2(boost::bind(digest_server::basic_verify, authorization_password, std::placeholders::_1), authorization_name, conn->remote_ip(), parse_details::protocol::http_no_session);
						}

						if (ar2.result != user_auth::RES_OK)
						{
							conn->rep->set_code(conn->rep->unauthorized);
							conn->auth_result(false, false);
							conn->write_reply(NULL, true);
							cb(false, NULL);
							return;
						}
						else
						{
							cb(true, NULL);
							return;
						}
					}
				}
				cb(true,NULL);
				return;
			}
		};
	}

	inline void certification_api(const hl::http::server::connection_ptr& conn,const register_api_param& param,const __detail::impl_certification& cb)
	{
		static __detail::verify s_verify;
		s_verify.on_certification_api(conn, param, cb);
	}

}
