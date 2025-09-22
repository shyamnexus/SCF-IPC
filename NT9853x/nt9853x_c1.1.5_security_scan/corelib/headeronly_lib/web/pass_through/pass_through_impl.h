#pragma once
#include <web/pass_through/pass_through.h>
namespace web
{
	namespace __detail
	{
			bool pass_through::session_type_auth(const server::connection_ptr& conn, const register_api_param& param, const std::string& token, std::string& user_id, const std::string& sesseion_id)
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

			void pass_through::on_reply_handle(const boost::shared_ptr<hl::http::reply>& rep, const server::connection_ptr& conn, const boost::shared_ptr<expiration_tuple_t>& expiration_tuple, bool is_auth, const std::string& sesseion_id)
			{
				//printf("%p, web resp url:%s\n",  conn.get(), conn->req.path().c_str());
				if (is_auth && sesseion_id.size())
				{
					if (expiration_tuple->get<1>())
						return;

					expiration_tuple->get<1>() = true;
					hl::expiration::erase_notify(web::login::get_scope(), expiration_tuple->get<3>(), expiration_tuple->get<0>());
				}
				if (!rep->has_content_type())
				{
					rep->set_content_type("application/json");
				}
				
				std::string accept = conn->req.get_header_value("accept-encoding");
				if (conn->req.path().find("onvif") != std::string::npos)
				{
					if (_zip_onvif && accept.find("gzip") != std::string::npos && _gzipCompress != NULL && rep->get_content().size())
					{
						std::shared_ptr<std::vector<char>> _rep = _gzipCompress((char*)rep->get_content().data(), rep->get_content().size());
						if (_rep != NULL)
						{
							rep->set_header("Content-Encoding", "gzip");
							rep->set_content(_rep->data(), _rep->size());
						}
					}
				}
				else
				{
					if (accept.find("gzip") != std::string::npos && _gzipCompress != NULL && rep->get_content().size())
					{
						std::shared_ptr<std::vector<char>> _rep = _gzipCompress((char*)rep->get_content().data(), rep->get_content().size());
						if (_rep != NULL)
						{
							rep->set_header("Content-Encoding", "gzip");
							rep->set_content(_rep->data(), _rep->size());
						}
					}
				}
		
				conn->set_reply(rep);

				if (is_auth)
					conn->write_reply();
				else
					conn->write_reply(NULL, true);
			}

			void pass_through::expiration_notify(const boost::shared_ptr<expiration_tuple_t>& expiration_tuple, const std::string& destroy_reason)
			{
				if (expiration_tuple->get<1>())
					return;

				expiration_tuple->get<1>() = true;
				server::connection_ptr conn = expiration_tuple->get<2>();

				hl::http::build_error_code::bad_request_400(conn->rep, destroy_reason);
				conn->write_reply(NULL, true);
			}

			void pass_through::on_data_callback(bool ok, const server::connection_ptr& conn, const server::message_type& body,
				const std::string& user_id, const std::string& sesseion_id, const std::string& token, 
				const register_api_param& param, const register_api_handle_type& handle)
			{
				if (!ok)
					return;

				BOOST_AUTO(expiration_tuple, boost::make_shared<expiration_tuple_t>());
				if (param.is_auth && sesseion_id.size())
				{
					expiration_tuple->get<1>() = false;
					expiration_tuple->get<2>() = conn;
					expiration_tuple->get<3>() = sesseion_id;
					hl::expiration::get(web::login::get_scope(), sesseion_id, expiration_tuple->get<0>(), HL_STRAND_BIND(&pass_through::expiration_notify, this, expiration_tuple, std::placeholders::_1), param.is_flush_session);
				}
				
				std::string accept = conn->req.get_header_value("content-encoding");
				if (accept.find("gzip") != std::string::npos && _gzipDecompress != NULL)
				{
					std::shared_ptr<std::vector<char>> _std_body = _gzipDecompress(body->data(), body->size());
					if (_std_body != NULL)
					{
						boost::shared_ptr<std::vector<char>> _body = to_boost(_std_body);
						handle(boost::make_shared<api_req_info>(_body, conn->req, user_id, conn->remote_ip(), sesseion_id, token, conn->is_ssl()),
							HL_STRAND_BIND(&pass_through::on_reply_handle, this, std::placeholders::_1, conn, expiration_tuple, param.is_auth, sesseion_id));
						return;
					}
				}
				
				handle(boost::make_shared<api_req_info>(body, conn->req, user_id, conn->remote_ip(), sesseion_id, token, conn->is_ssl(), conn->is_access_control_allow_origin(), conn->local_ip(), conn->local_port()),
					HL_STRAND_BIND(&pass_through::on_reply_handle, this, std::placeholders::_1, conn, expiration_tuple, param.is_auth, sesseion_id));

			}

			std::vector<std::string> pass_through::basic_parse(std::string authorization)
			{
				std::string type = authorization.substr(0, 5);
				authorization.erase(0, 6);
				std::vector<std::string> basic_v;
				std::string authorization_decode = base64::decode(authorization.data(), authorization.size());
				int position = authorization_decode.find(':');
				if (position >= 1)
				{
					std::string authorization_name = authorization_decode.substr(0, position);
					std::string authorization_password = authorization_decode.erase(0, position + 1);
					basic_v.push_back(authorization_name);
					basic_v.push_back(authorization_password);
				}
				return basic_v;
			}

			void pass_through::on_register_api(bool ok, const server::connection_ptr& conn, const server::message_type& body,
				const register_api_param& param, const register_api_handle_type& handle)
			{
				//printf("%p, web recv url:%s\n",  conn.get(), conn->req.path().c_str());
				if (!ok)
					return;

				if (conn->req.method() != "POST" && param.is_post)
				{
					if (!conn->is_access_control_allow_origin() || (conn->is_access_control_allow_origin() && conn->req.path().find("API/Web/Login") == std::string::npos))
					{
						hl::http::build_error_code::method_not_allowed_405(conn->rep, "POST");
						conn->write_reply(NULL, true);
						return;
					}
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
							conn->set_timeout(param.timeout);
							conn->set_data_callback(HL_STRAND_BIND(&pass_through::on_data_callback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, user_id, sesseion_id, token, param, handle));
							conn->auth_result(true, true);
							return;
						}
						if (param.auth_type == param.e_only_session || ((param.auth_type & param.e_only_session) == param.e_only_session && sesseion_id.size() && token.size()))
						{
							conn->auth_result(false, false);
							conn->write_reply(NULL, true);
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
						}
						else
						{
							conn->set_timeout(param.timeout);
							conn->set_data_callback(HL_STRAND_BIND(&pass_through::on_data_callback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, ar2.user_id, "", "", param, handle));
							conn->auth_result(true, true);
							return;
						}
					}

					if ((param.auth_type & param.e_only_basic) == param.e_only_basic && type == "Basic ")
					{
						user_auth::auth_result_2 ar2;
						std::string authorization = conn->req.get_header_value("authorization");
						std::vector<std::string> keep = basic_parse(authorization);
						if (keep.size())
						{
							std::string authorization_name = keep.front();
							std::string authorization_password = keep.back();
							ar2 = user_auth::auth2(boost::bind(digest_server::basic_verify, authorization_password, boost::placeholders::_1), authorization_name, conn->remote_ip(), parse_details::protocol::http_no_session);
						}
						else
						{
							conn->rep->set_header("WWW-Authenticate", "Basic realm=\"drvice\"");
							conn->rep->set_code(conn->rep->unauthorized);
							conn->auth_result(false, false);
							conn->write_reply(NULL, true);
							return;
						}

						if (ar2.result != user_auth::RES_OK)
						{
							conn->rep->set_header("WWW-Authenticate", "Basic realm=\"drvice\"");
							conn->rep->set_code(conn->rep->unauthorized);
							conn->auth_result(false, false);
							conn->write_reply(NULL, true);
						}
						else
						{
							conn->set_timeout(param.timeout);
							conn->set_data_callback(HL_STRAND_BIND(&pass_through::on_data_callback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, ar2.user_id, "", "", param, handle));
							conn->auth_result(true, true);
							return;
						}
					}

					return;
				}
				else if (/*!param.is_auth && */param.is_safe)
				{
					conn->set_timeout(param.timeout);
					conn->set_data_callback(HL_STRAND_BIND(&pass_through::on_data_callback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, "", "", "", param, handle));
					conn->auth_result(true, true);
				}
				else
				{
					conn->set_timeout(param.timeout);
					conn->set_data_callback(HL_STRAND_BIND(&pass_through::on_data_callback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, "", "", "", param, handle));
					conn->auth_result(true, false);
				}
			}


			void pass_through::register_api(const register_api_param& param, const register_api_handle_type& handle)
			{
				HL_STRAND_BIND(&pass_through::register_api, this, param, handle);
				hl::http::server::register_request_handler(param.prefix, HL_STRAND_BIND(&pass_through::on_register_api, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, param, handle), param.is_internal, param.max_body_size, param.is_exact, param.is_auth);
			}
			
			void pass_through::set_gzip_handle(const std::function<std::shared_ptr< std::vector<char>>(const char*, ulong)>& gzipCompress, const std::function<std::shared_ptr<std::vector<char>>(const char*, ulong)>& gzipDecompress)
			{
				_gzipCompress = gzipCompress;
				_gzipDecompress = gzipDecompress;
			}

			void pass_through::set_onvif_iszip(bool need)
			{
				_zip_onvif = need;
			}
			
			pass_through& instance()
			{	
				static pass_through s_pass_through;
				return s_pass_through;
			}	

	}

	void register_api(const register_api_param& param, const register_api_handle_type& handle)
	{
		__detail::instance().register_api(param, handle);
	}
	
	void set_gzip_handle(const std::function<std::shared_ptr<std::vector<char>>(const char*, ulong)>& gzipCompress, const std::function<std::shared_ptr<std::vector<char>>(const char*, ulong)>& gzipDecompress)
	{
		__detail::instance().set_gzip_handle(gzipCompress, gzipDecompress);
	}

	void set_onvif_iszip(bool need)
	{
		__detail::instance().set_onvif_iszip(need);
	}
}
