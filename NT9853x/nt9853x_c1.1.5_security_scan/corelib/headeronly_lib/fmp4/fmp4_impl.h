#pragma once

#include <boost/make_shared.hpp>
#include <boost/format.hpp>

#include <hl/strand.h>
#include <hl/smart_buffer.h>
#include <hl/expiration.h>
#include <web/login/login.h>
#include <vector>

#include <hl/http/server.h>
#include <web/common/digest_server.h>
#include <fmp4/fmp4.h>
#include <fmp4/fmp4_service.h>
#include "usermanage.h"

namespace rs_fmp4
{
	enum auth_type
	{
		is_authenticate,
		is_session_token_auth
	};

	struct fmp4_service : public hl::strand::cpu, public boost::asio::coroutine, public std::enable_shared_from_this<fmp4_service>
	{
		hl::http::server::connection_ptr _conn;
		std::shared_ptr<rs_fmp4::producer> _producer;
		bool _dead;
		bool _is_auth;
		unsigned int _channel;
		unsigned int _type;
		unsigned int _chrome;
		std::shared_ptr<std::vector<unsigned char> > _datas;
		std::string _user_id;
		std::string _sessein_idl;
		boost::asio::steady_timer _timer;
		hl::expiration::notify_id _notify_login_id;

		fmp4_service(bool is_auth) : _dead(false), _is_auth(is_auth), _timer(get_strand())
		{
			_producer = std::make_shared<rs_fmp4::producer>();
			_datas = std::make_shared<std::vector<unsigned char> >();
			printf("<%s> [%d] cread fmp4 handle\n", __FUNCTION__, __LINE__);
		}

		~fmp4_service()
		{			
			printf("<%s> [%d] delete fmp4 handle\n", __FUNCTION__, __LINE__);
		}

		void close()
		{
			HL_STRAND_ENSURE(&fmp4_service::close, shared_from_this());

			if (_dead)
				return;

			_dead = true;
			if(_is_auth)
				hl::expiration::erase_notify(web::login::get_scope(), _sessein_idl, _notify_login_id);
            net_interface::dash_streaming_bandwidth(_conn->remote_ip(), _conn->remote_port(), _channel, _type, true);
			_timer.cancel();
			if (_producer)
			{
				_producer->stop();
			}
			_conn->done(false);
		}

		void on_timer_handle()
		{
			if (_dead)
				return;

			if (_is_auth && net_interface::keep_preview(boost::lexical_cast<int>(_user_id)))
				hl::expiration::flush_expired(web::login::get_scope(), _sessein_idl);

			on_timer();
		}

		void on_timer()
		{
			if (_dead)
				return;

			_timer.expires_after(boost::asio::chrono::milliseconds(30 * 1000));
			_timer.async_wait(HL_STRAND_BIND(&fmp4_service::on_timer_handle, shared_from_this()));
		}

		bool get_video_para(const char* msg)
		{
			const char* p = msg;

			//char* p = (char*)conn->req.query().c_str();
			if (p == NULL)
			{
				std::cout << __FUNCTION__ << ":" << __LINE__ << "illegal param !!!!" << std::endl;
				return false;
			}

			if (!pares(p, _channel, "channel="))
				return false;
			if (!pares(p, _type, "type="))
				return false;
			if (!pares(p, _chrome, "chrome="))
				_chrome = 0;

			return true;
		}

		bool pares(const char* src, unsigned int& dst, const char* field)
		{
			const char* p = strstr(src, field);
			if (!p)
				return false;

			p += strlen(field);
			char param[32] = { '\0' };
			for (unsigned int i = 0; i < sizeof(param); i++)
			{
				const char* tp = p + i;

				if (*tp == '\0' || *tp == '&' || *tp == '@')
					break;

				if (*tp > '9' || *tp < '0')
				{
					std::cout << __FUNCTION__ << ":" << __LINE__ << "illegal param !!!!" << std::endl;
					return false;
				}

				*(param + i) = *tp;
			}

			dst = atoi(param);
			return true;
		}

#include <boost/asio/yield.hpp>

		void go(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body, std::string sessein_idl, std::string user_id)
		{
			HL_STRAND_ENSURE(&fmp4_service::go, shared_from_this(), result, conn, body, sessein_idl, user_id);
			_sessein_idl = sessein_idl;
			_user_id = user_id;
			preview_sender(result, conn, body);
		}

		void preview_sender(bool result, hl::http::server::connection_ptr conn, const hl::http::server::message_type& body)
		{
			if (!result || _dead)
			{
				close();
				return;
			}

			reenter(this)
			{
				_conn = conn;

				if (_is_auth)
					hl::expiration::get(web::login::get_scope(), _sessein_idl, _notify_login_id, HL_STRAND_BIND(&fmp4_service::close, shared_from_this()));

				on_timer();

				conn->set_data_callback(HL_STRAND_BIND(&fmp4_service::preview_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
				yield conn->auth_result(true, true);

				if (!get_video_para(_conn->req.query().c_str()))
				{
					printf("<%s>:<%d>\n", __FUNCTION__, __LINE__);
					_conn->rep->set_code(_conn->rep->bad_request);
					_conn->write_reply();
					close();
					return;
				}

				if (_is_auth && !UserManage::instance()->canPreview(atoi(_user_id.c_str()), _channel))
				{					
					hl::http::build_error_code::bad_request_400(_conn->rep, "no_permission");
					_conn->write_reply(NULL, true);
					return;
				}

				if (!net_interface::dash_streaming_bandwidth(_conn->remote_ip(), _conn->remote_port(), _channel, _type, false))
				{
					hl::http::build_error_code::bad_request_400(_conn->rep, "Bandwidth_exhausted");
					_conn->write_reply(NULL, true);
					return;
				}

				net_interface::actiave_chn_preview(_channel, _type, NULL);
				if(!_producer->start(_channel, _type, _chrome))
				{
					printf("<%s>:<%d>:rs_buffer_fail\n", __FUNCTION__, __LINE__);
					hl::http::build_error_code::bad_request_400(_conn->rep, "rs_buffer_fail");
					_conn->write_reply(NULL, true);
					return;
				}

				conn->set_close_notify(HL_STRAND_BIND(&fmp4_service::close, shared_from_this()));

				yield _producer->get_frame(HL_STRAND_BIND(&fmp4_service::on_pic_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2));

				conn->rep->set_header("Content-Type", "video/mp4");
				conn->rep->set_header("Cache-Control", "no-cache;no-store");
				conn->rep->set_header("Transfer-Encoding", "chunked");
				//conn->rep->add_header("Pragma", "no-cache");
				conn->rep->set_content_length(0, true);
				conn->is_chunked(true);

				yield conn->write_reply(HL_STRAND_BIND(&fmp4_service::preview_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
				yield conn->write((char*)_datas->data(), _datas->size(), HL_STRAND_BIND(&fmp4_service::preview_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
				_datas->clear();

				while (1)
				{
					yield _producer->get_frame(HL_STRAND_BIND(&fmp4_service::on_pic_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
		
					yield conn->write((char*)_datas->data(), _datas->size(), HL_STRAND_BIND(&fmp4_service::preview_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

					_datas->clear();
				}
			}
		}
#include <boost/asio/unyield.hpp>

		void on_pic_cb(const std::shared_ptr<std::vector<unsigned char> >& datas, callback_result_type result_type)
		{
			HL_STRAND_ENSURE(&fmp4_service::on_pic_cb, shared_from_this(), datas, result_type);

			if (_dead)
				return;

			if (result_type == callback_result_type::fail)
			{
				close();
				return;
			}
			else if (result_type == callback_result_type::unsupported_media_type)
			{
				hl::http::build_error_code::unsupported_media_type_413(_conn->rep);
				_conn->write_reply(NULL, true);
				return;
			}
			else if (result_type == callback_result_type::bad_request)
			{
				hl::http::build_error_code::bad_request_400(_conn->rep, "Cannot search video stream");
				_conn->write_reply(NULL, true);
				return;
			}
			else
			{
				_datas = datas;
				//_datas = std::move(datas);
				preview_sender(true, _conn, hl::http::server::message_type());
			}
		}
	};

	bool auth(const hl::http::server::connection_ptr& conn, auth_type type, std::string& _sessein_idl, std::string& _user_id)
	{
		if (type == is_authenticate)
		{
			user_auth::auth_result_2 ar2;
			std::string authorization = conn->req.get_header_value("authorization");;
			std::string authenticate;
			bool is_invok_auth2 = false;
			ar2 = digest_server::authenticate(authorization.c_str(), authenticate, conn->req.method().c_str(), conn->remote_ip(), is_invok_auth2, parse_details::rfc2069, parse_details::protocol::http_no_session);
			conn->rep->set_header("WWW-Authenticate", authenticate);

			if (ar2.result != user_auth::RES_OK)
				return false;
		}
		else if (type == is_session_token_auth)
		{
			auto port = web::pares_host_for_port(conn->req.host(), conn->is_ssl());
			_sessein_idl = web::pares_session(conn->req.get_header_value("cookie"), port);
			std::string token = conn->req.get_header_value("x-csrftoken");

			if (conn->req.get_header_value("cookie").empty())
			{
				hl::http::build_error_code::bad_request_400(conn->rep, "no_login");
				return false;
			}

			if (!web::session_token_auth(conn->req.get_header_value("cookie"), token, _user_id, conn->remote_ip(), true, port))
			{
				boost::shared_ptr<void> last_uinfo = web::__detail::session_auth(conn->req.get_header_value("cookie"), conn->remote_ip(), port);

				if (last_uinfo)
				{
					hl::http::build_error_code::bad_request_400(conn->rep, "one_IE");
					return false;
				}
			}

			web::login::fail_sessions_info fail_sid_info;
			if (web::login::is_fail_session(_sessein_idl, fail_sid_info))
			{
				hl::http::build_error_code::bad_request_400(conn->rep, fail_sid_info.reason);
				return false;
			}

			if (!web::session_token_auth(conn->req.get_header_value("cookie"), token, _user_id, conn->remote_ip(), true, port))
			{
				hl::http::build_error_code::bad_request_400(conn->rep, "expired");
				return false;
			}
		}
		else
			return false;

		return true;
	}

	void preview_fmp4_service_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body, bool is_auth)
	{
		std::string sessein_idl;
		std::string user_id;
		if (is_auth && !auth(conn, is_session_token_auth, sessein_idl, user_id))
		{
			printf("session_token_auth fail");
			conn->auth_result(false, false);
			conn->write_reply(NULL, true);
			return;
		}
		else
		{
			std::shared_ptr<fmp4_service> ap = std::make_shared<fmp4_service>(is_auth);
			ap->go(result, conn, body, sessein_idl, user_id);
		}
	}

	//URL : http://ip:port/live.mp4?channel=0&type=0
	void register_fmp4_service(bool is_internal, bool is_auth)
	{
		std::cout << "[" << __FILE__ << "] " << "welcome to use fmp4 library !!! 111" << std::endl;
		register_request_handler("/live.mp4", HL_STRAND_BIND(preview_fmp4_service_handler, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, is_auth), is_internal, 1024, true, is_auth);
		//register_request_handler("/playback.mp4", HL_STRAND_BIND(preview_fmp4_service_handler, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), is_internal, 1024, true, is_auth);
	}
}