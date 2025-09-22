#pragma once


#include <boost/container/deque.hpp>
#include <hl/json.h>

#include <boost/typeof/typeof.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/smart_ptr.hpp>

#include <openssl/rand.h>



#include <app_interface/app_interface.h>
#include <web/login/login.h>


namespace web
{
	namespace login
	{
		namespace __detail
		{
				token_param::token_param(std::string _sesseion_id, std::string _token, std::string _user_id, int _time)
					: sesseion_id(_sesseion_id), token(_token), user_id(_user_id), time(_time)
				{

				}

				void session_manager::on_timer()
				{
					std::map<std::string, token_param >::iterator _token_member_it = _token_member.begin();
					for (; _token_member_it != _token_member.end();)
					{
						if (--_token_member_it->second.time == 0)
						{
							_token_member_it = _token_member.erase(_token_member_it);
							continue;
						}
						++_token_member_it;
					}
					strat_timer();
				}

				void session_manager::strat_timer()
				{
					_timer.expires_after(boost::asio::chrono::seconds(1));
					_timer.async_wait(HL_STRAND_BIND(&session_manager::on_timer, this));
				}
			
				void session_manager::write_log(int subtype, const std::string& user_id, const std::string& ip, const hl::shared_buffer& body)
				{

					hl::json::document doc;
					doc.AddMember("userID", boost::lexical_cast<int>(user_id), doc.GetAllocator());
					doc.AddMember("ip", ip, doc.GetAllocator());
					doc.AddMember("remote_terminal_info", std::string((const char*)body.data(), body.size()), doc.GetAllocator());
#ifndef _WIN32
					net_interface::writelog(LT_ACCOUNT, subtype, RE_OPERATE_SUCCESS, doc);
#endif
				}

				void session_manager::login_expired(const boost::shared_ptr<user_info>& info, const std::string& destroy_reason, const hl::shared_buffer& body)
				{
#ifndef _WIN32
					ACCOUNT_LOG_TYPE_E type;
					if (destroy_reason == "logout")
						type = ATLT_LOGOUT;
					else if (destroy_reason == "one_IE")
						type = ATLT_ONE_IE;
					else if (destroy_reason == "login_at_other")
						type = ATLT_LOGIN_AT_OTHER;
					else if (destroy_reason == "have_login")
						type = ATLT_HAVE_LOGIN;
					else //destroy_reason == "expired"
						type = ATLT_SISSION_TIME_OUT;

					write_log(type, info->user_id, info->peer_ip, body);
					net_interface::login_connect_break(info->peer_ip);
#endif
					insert_fail_sessions(fail_sessions_info(info->sesseion_id, *info, destroy_reason));
					user_manager::go_away_session(info, destroy_reason);
				}

				void session_manager::on_register_login_api(const boost::shared_ptr<api_req_info>& req, const reply_handle_type& reply_handle)
				{
					user_auth::auth_result_2 ar2;

					std::string authorization = req->req.get_header_value("authorization");
					std::string authenticate;
					bool is_invok_auth2 = false;
					bool is_only_token = false;

					ar2 = digest_server::authenticate(authorization.c_str(), authenticate, req->req.method().c_str(), req->remote_ip, is_invok_auth2, parse_details::rfc2617, parse_details::protocol::http, req->body, true);

					boost::shared_ptr<hl::http::reply> rep = boost::make_shared<hl::http::reply>();
					rep->set_header("WWW-Authenticate", authenticate);

					if (req->is_access_control_allow_origin && req->req.method() == "OPTIONS")
					{
						rep->set_content_type("application/json");
						rep->set_content("{}", 2);
					}


					if (ar2.result != user_auth::RES_OK)
					{
						if (req->req.method() != "OPTIONS")
						{
							if (is_invok_auth2)
								rep->set_code(rep->bad_request);
							else
								rep->set_code(rep->unauthorized);
						}
					}
					else
					{
						if (!net_interface::login_check(req->remote_ip))
						{
							hl::http::build_error_code::bad_request_400(rep, "have_login");
							reply_handle(rep);
							return;
						}

						unsigned char buf[32];

						if (RAND_bytes(buf, 32) != 1)
						{
							hl::http::build_error_code::internal_server_error_500(rep);
							reply_handle(rep);
							return;
						}

						boost::container::vector<unsigned char> src_buf;
						src_buf.insert(src_buf.end(), buf, buf + sizeof(buf));
						std::string sesseion_id = base64::byte_to_hexstr(src_buf);

						if (RAND_bytes(buf, 32) != 1)
						{
							hl::http::build_error_code::internal_server_error_500(rep);
							reply_handle(rep);
							return;
						}

						boost::container::vector<unsigned char> src_token;
						src_token.insert(src_token.end(), buf, buf + sizeof(buf));
						std::string token = base64::byte_to_hexstr(src_token);

						std::string info;
						hl::json::document doc;
						if (!doc.Parse((char*)req->body.data(), req->body.size()).HasParseError() && doc.HasMember("data"))
						{
							const hl::json::Value& dt = doc["data"];
							if (dt.IsObject() && dt.HasMember("remote_terminal_info"))
							{
								const hl::json::Value& uid = dt["remote_terminal_info"];
								if (uid.IsString())
									info = uid.GetString();
							}
						}

						boost::shared_ptr<user_info> uinfo;
						if (info.find("WEB") != std::string::npos)
							uinfo = boost::make_shared<user_info>(ar2.user_id, req->remote_ip, sesseion_id, token, req->is_https, true);
						else
							uinfo = boost::make_shared<user_info>(ar2.user_id, req->remote_ip, sesseion_id, token, req->is_https);

						if (!doc.Parse((char*)req->body.data(), req->body.size()).HasParseError() && doc.HasMember("data"))
						{
							const hl::json::Value& dt = doc["data"];
							if (dt.IsObject() && dt.HasMember("register_uid"))
							{
								const hl::json::Value& uid = dt["register_uid"];
								uinfo->register_uid = uid.GetString();
							}
							else if (dt.IsObject() && dt.HasMember("is_only_token"))
							{
								const hl::json::Value& token = dt["is_only_token"];
								is_only_token = token.GetBool();
							}
							else
							{
								uinfo->register_uid.clear();
							}
						}
						else
						{
							uinfo->register_uid.clear();
						}

						if (is_only_token)
						{
							std::string voucher_token;
							static bool is_frist_only_token = true;
							while (1)
							{
								if (RAND_bytes(buf, 32) != 1)
								{
									hl::http::build_error_code::internal_server_error_500(rep);
									reply_handle(rep);
									return;
								}

								boost::container::vector<unsigned char> src_buf;
								src_buf.insert(src_buf.end(), buf, buf + sizeof(buf));
								voucher_token = base64::byte_to_hexstr(src_buf);

								auto it = _token_member.find(voucher_token);
								if (it == _token_member.end())
								{
									_token_member.insert(std::pair<std::string, token_param>(voucher_token, token_param(sesseion_id, token, ar2.user_id, 60)));
									token = voucher_token;
									if (is_frist_only_token)
									{
										is_frist_only_token = false;
										strat_timer();
									}
									break;
								}
							}
						}
						else
						{
							if (!hl::expiration::create(get_scope(), sesseion_id, uinfo, web::user_manager::get_user_info(ar2.user_id), HL_STRAND_BIND(&session_manager::login_expired, this, uinfo, std::placeholders::_1, req->body), "expired"))
							{
								hl::http::build_error_code::internal_server_error_500(rep);
								reply_handle(rep);
								return;
							}
						}

						//user_manager::new_login(uinfo);
						if (!user_manager::new_login(uinfo))
						{
							hl::expiration::destroy(login::get_scope(), uinfo->sesseion_id, "have_login");
							hl::http::build_error_code::bad_request_400(rep, "have_login");
							reply_handle(rep);
							return;
						}
#ifndef _WIN32
						write_log(ATLT_LOGIN, uinfo->user_id, uinfo->peer_ip, req->body);
#endif
						uinfo->body = std::string((char*)req->body.data(), req->body.size());
						app_interface::session_login(*uinfo);
						net_interface::login_connect_success(req->remote_ip, req->local_ip);

						boost::shared_ptr<void> last_uinfo = web::__detail::session_auth(req->req.get_header_value("cookie"), req->remote_ip);

						if (last_uinfo)
						{
							login::user_info *luinfo = (login::user_info*)(last_uinfo.get());
							hl::expiration::destroy(login::get_scope(), luinfo->sesseion_id, "one_IE");
							insert_fail_sessions(fail_sessions_info(luinfo->sesseion_id, *luinfo,  "one_IE"));
						}
			
						rep->set_header("X-csrftoken", token);
						
						if (!is_only_token)
						{
							std::string cookie;
							std::string session = "session";

							session.append("_").append(boost::lexical_cast<std::string>(pares_host_for_port(req->req.host(), req->is_https))).append("=");
							if (req->is_https)
							{
								if(info.find("WEB") != std::string::npos)
									cookie.append(session).append(sesseion_id);
								else
									cookie.append("session=").append(sesseion_id);
								cookie.append(";HttpOnly;Secure;path=/");
								if (req->is_access_control_allow_origin)
									cookie.append(";SameSite=None");
							}
							else
							{
								if(info.find("WEB") != std::string::npos)
									cookie.append(session).append(sesseion_id);
								else
									cookie.append("session=").append(sesseion_id);
								cookie.append(";HttpOnly;path=/");
							}	

							rep->set_header("Set-Cookie", cookie);
						}
					}

					if (req->req.method() != "OPTIONS")
					{
						if (ar2.reason.size())
							rep->set_content(ar2.reason.c_str(), ar2.reason.size());
						else
							rep->set_content_length(0);
					}

					reply_handle(rep);
				}

				void session_manager::on_register_gtc_api(const boost::shared_ptr<api_req_info>& req, const reply_handle_type& reply_handle)
				{
					boost::shared_ptr<hl::http::reply> rep = boost::make_shared<hl::http::reply>();
					hl::json::document doc;
					std::string register_uid;
					if (!doc.Parse((char*)req->body.data(), req->body.size()).HasParseError() && doc.HasMember("data"))
					{
						const hl::json::Value& dt = doc["data"];
						if (dt.IsObject() && dt.HasMember("register_uid"))
						{
							const hl::json::Value& uid = dt["register_uid"];
							register_uid = uid.GetString();
						}
						else
						{
							rep->set_code(rep->unauthorized);
							rep->set_content_length(0);
							reply_handle(rep);
							return;
						}
					}
					else
					{
						rep->set_code(rep->unauthorized);
						rep->set_content_length(0);
						reply_handle(rep);
						return;
					}
					auto it = _token_member.find(register_uid);
					if (it != _token_member.end())
					{
						boost::shared_ptr<user_info> uinfo = boost::make_shared<user_info>(it->second.user_id, req->remote_ip, it->second.sesseion_id, it->second.token, req->is_https);
						if (!hl::expiration::create(get_scope(), it->second.sesseion_id, uinfo, web::user_manager::get_user_info(it->second.user_id), HL_STRAND_BIND(&session_manager::login_expired, this, uinfo, std::placeholders::_1, req->body), "expired"))
						{
							hl::http::build_error_code::internal_server_error_500(rep);
							reply_handle(rep);
							return;
						}

						rep->set_header("X-csrftoken", it->second.token);
						std::string cookie;

						if (req->is_https)
							cookie.append("session=").append(it->second.sesseion_id).append(";Secure;HttpOnly;path=/");
						else
							cookie.append("session=").append(it->second.sesseion_id).append(";HttpOnly;path=/");

						rep->set_header("Set-Cookie", cookie);
					}
					else
						rep->set_code(rep->unauthorized);

					rep->set_content_length(0);
					reply_handle(rep);
				}

				void session_manager::on_register_logout_api(const boost::shared_ptr<api_req_info>& req, const reply_handle_type& reply_handle)
				{
					std::string sessionid = web::__detail::pares_session(req->req.get_header_value("cookie"), pares_host_for_port(req->req.host(), req->is_https));
					// hl::expiration::destroy(login::get_scope(), sessionid, "logout");
					boost::shared_ptr<hl::http::reply> rep = boost::make_shared<hl::http::reply>();
					
					hl::json::document doc;
					doc.AddMember("version", "1.0", doc.GetAllocator());
					doc.AddMember("result", "success", doc.GetAllocator());
					rapidjson::StringBuffer  buffer;
					rapidjson::Writer<rapidjson::StringBuffer>  writer(buffer);
					doc.Accept(writer);

					rep->set_content(buffer.GetString(), buffer.GetSize());
					reply_handle(rep);

					hl::expiration::destroy(login::get_scope(), sessionid, "logout");
				}

				session_manager::session_manager()
				{

				}

				void session_manager::register_login_api(const web::register_api_param& param)
				{
					HL_STRAND_BIND(&session_manager::register_login_api, this, param);
					web::register_api(param, HL_STRAND_BIND(&session_manager::on_register_login_api, this, std::placeholders::_1, std::placeholders::_2));
				}

				void session_manager::register_logout_api(const web::register_api_param& param)
				{
					HL_STRAND_BIND(&session_manager::register_logout_api, this, param);
					web::register_api(param, HL_STRAND_BIND(&session_manager::on_register_logout_api, this, std::placeholders::_1, std::placeholders::_2));
				}

				void session_manager::register_gtc_api(const web::register_api_param& param)
				{
					HL_STRAND_BIND(&session_manager::register_gtc_api, this, param);
					web::register_api(param, HL_STRAND_BIND(&session_manager::on_register_gtc_api, this, std::placeholders::_1, std::placeholders::_2));
				}

				bool session_manager::is_fail_session_internal(const std::string& session, fail_sessions_info& info)
				{
					hl::mutex::scoped_lock lock(_mutex);

					BOOST_AUTO(it, _fail_sessions.get<1>().find(session));
					if (it == _fail_sessions.get<1>().end())
					{
						return false;
					}

					info = *it;
					return true;
				}

				void session_manager::insert_fail_sessions(const fail_sessions_info& fail_session)
				{
					hl::mutex::scoped_lock lock(_mutex);
					BOOST_AUTO(it, _fail_sessions.get<1>().find(fail_session.session_id));
					if (it != _fail_sessions.get<1>().end())
						return;

					_fail_sessions.get<1>().emplace(fail_session);
					while (_fail_sessions.size() > e_max_fail_session_num)
					{
						_fail_sessions.pop_front();
					}
				}

		}

		void insert_fail_sessions(const fail_sessions_info& fail_session)
		{
			__detail::session_manager::instance().insert_fail_sessions(fail_session);
		}

		bool is_fail_session(const std::string& session, fail_sessions_info& info)
		{
			return __detail::session_manager::instance().is_fail_session_internal(session, info);
		}

		void register_login_api(const web::register_api_param& param)
		{
			__detail::session_manager::instance().register_login_api(param);
		}

		void register_logout_api(const web::register_api_param& param)
		{
			__detail::session_manager::instance().register_logout_api(param);
		}

		void register_gtc_api(const web::register_api_param& param)
		{
			__detail::session_manager::instance().register_gtc_api(param);
		}
	}
}
