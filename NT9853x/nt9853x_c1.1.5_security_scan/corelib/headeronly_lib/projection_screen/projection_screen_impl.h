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
#include <projection_screen/projection_screen.h>
#include <projection_screen/projection_screen_service.h>
#include <rs_common/net_interface.h>
#include "usermanage.h"
//#include "rssmarthomeserv.h"

namespace hl
{
	namespace http_server_custom
	{
		namespace hls
		{
			void notify(unsigned int channel, unsigned int stream_type, bool is_open);
		}
	}
}

namespace rs_projection_screen
{
	enum auth_type
	{
		is_authenticate,
		is_session_token_auth
	};

	struct projection_screen_sevier : public hl::strand::cpu, public boost::asio::coroutine, public std::enable_shared_from_this<projection_screen_sevier>
	{
		hl::http::server::connection_ptr _conn;
		std::shared_ptr<rs_projection_screen::producer> _producer;
		bool _dead;
		unsigned int _channel;
		unsigned int _type;
		unsigned int _chrome;
		std::shared_ptr<std::vector<unsigned char> > _datas;
		std::string _user_id;
		std::string _sessein_idl;

		projection_screen_sevier() : _dead(false)
		{
			_producer = std::make_shared<rs_projection_screen::producer>();
			_datas = std::make_shared<std::vector<unsigned char> >();			
			printf("<%s> [%d] cread projection_screen handle\n", __FUNCTION__, __LINE__);
		}

		~projection_screen_sevier()
		{
			printf("<%s> [%d] delete projection_screen handle\n", __FUNCTION__, __LINE__);
		}

		void close()
		{
			HL_STRAND_ENSURE(&projection_screen_sevier::close, shared_from_this());

			if (_dead)
				return;

			hl::http_server_custom::hls::notify(_channel, _type, false);
			_dead = true;
			if (_producer)
				_producer->stop();

			_conn->done(false);
		}

		static short int hexChar2dec(char c) 
		{
			if ('0' <= c && c <= '9') {
				return short(c - '0');
			}
			else if ('a' <= c && c <= 'f') {
				return (short(c - 'a') + 10);
			}
			else if ('A' <= c && c <= 'F') {
				return (short(c - 'A') + 10);
			}
			else {
				return -1;
			}
		}

		std::string deescapeURL(const std::string& URL) 
		{
			std::string result = "";
			for (unsigned int i = 0; i < URL.size(); i++) {
				char c = URL[i];
				if (c != '%') {
					result += c;
				}
				else {
					char c1 = URL[++i];
					char c0 = URL[++i];
					int num = 0;
					num += hexChar2dec(c1) * 16 + hexChar2dec(c0);
					result += char(num);
				}
			}
			return result;
		}

		bool pares(const char* src)
		{
			unsigned char channel[65];
			memset(channel, 0, 65);
			char tmp_channel[65] = { 0 };
			std::string str_src(src);
			std::string str_dts = deescapeURL(str_src);
			int n = sscanf(str_dts.c_str(), "/hls/live/%64s", tmp_channel);
			const char* q = strstr(tmp_channel, "/");
			if (!q)
				return false;

			memcpy(channel, tmp_channel, q - tmp_channel);
			n += sscanf(q, "/%u/", &_type);

			if (n != 2)
				return false;
			unsigned int s_channel = 0;
			for (unsigned int i = 0; i < sizeof(channel); ++i)
			{
				unsigned char* tp = channel + i;
				if (*tp > '0' && *tp <= '9')
				{
					s_channel = atoi((const char*)tp);
					break;
				}
			}

			if (s_channel == 0)
				return false;

			_channel = s_channel - 1;
			return true;
		}

#include <boost/asio/yield.hpp>

		void go(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body, std::string sessein_idl, std::string user_id)
		{
			HL_STRAND_ENSURE(&projection_screen_sevier::go, shared_from_this(), result, conn, body, sessein_idl, user_id);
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

				conn->set_data_callback(HL_STRAND_BIND(&projection_screen_sevier::preview_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
				yield conn->auth_result(true, true);

				if (!pares(_conn->req.path().c_str()))
				{
					printf("<%s>:<%d> url:%s\n", __FUNCTION__, __LINE__, _conn->req.path().c_str());
					_conn->rep->set_code(_conn->rep->bad_request);
					_conn->write_reply();
					close();
					return;
				}

				if (!net_interface::SmartHome_token_Verify(_conn->req.path() + '?' + _conn->req.query()))
				{
					printf("<%s>:<%d> query:%s\n", __FUNCTION__, __LINE__, _conn->req.query().c_str());
					_conn->rep->set_code(_conn->rep->bad_request);
					_conn->write_reply();
					close();
					return;
				}

				hl::http_server_custom::hls::notify(_channel, _type, true);
				_producer->start(_channel, _type);

				conn->set_close_notify(HL_STRAND_BIND(&projection_screen_sevier::close, shared_from_this()));

				yield _producer->get_frame(HL_STRAND_BIND(&projection_screen_sevier::on_pic_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2));

				conn->rep->set_header("Content-Type", "video/mp4");
				conn->rep->set_header("Cache-Control", "no-cache;no-store");
				conn->rep->set_header("Transfer-Encoding", "chunked");
				conn->rep->set_content_length(0, true);
				conn->is_chunked(true);

				yield conn->write_reply(HL_STRAND_BIND(&projection_screen_sevier::preview_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
				yield conn->write((char*)_datas->data(), _datas->size(), HL_STRAND_BIND(&projection_screen_sevier::preview_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
				_datas->clear();

				while (1)
				{
					yield _producer->get_frame(HL_STRAND_BIND(&projection_screen_sevier::on_pic_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2));

					yield conn->write((char*)_datas->data(), _datas->size(), HL_STRAND_BIND(&projection_screen_sevier::preview_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

					_datas->clear();
				}
			}
		}
#include <boost/asio/unyield.hpp>

		void on_pic_cb(const std::shared_ptr<std::vector<unsigned char> >& datas, callback_result_type result_type)
		{
			HL_STRAND_ENSURE(&projection_screen_sevier::on_pic_cb, shared_from_this(), datas, result_type);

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

	void projection_screen_service_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body, bool need_auth)
	{
		std::string sessein_idl;
		std::string user_id;
		if (need_auth && !auth(conn, is_authenticate, sessein_idl, user_id))
		{
			printf("authenticate fail");
			conn->rep->set_code(conn->rep->unauthorized);
			conn->auth_result(false, false);
			conn->write_reply(NULL, true);
			return;
		}
		else
		{
			std::shared_ptr<projection_screen_sevier> ap = std::make_shared<projection_screen_sevier>();
			ap->go(result, conn, body, sessein_idl, user_id);
		}
	}

	//chromcast        url:http://172.16.10.185/hls/live/CH1/1/livetop.mp4
	//amazon fire tv   url:http://172.16.10.185/hls/live/CH1/1/livetop.m3u8
	void register_projection_screen_service(bool is_internal, unsigned int max_stream, bool need_auth, const std::vector<std::string>& server_name)
	{
		std::cout << "[" << __FILE__ << "] " << "welcome to use projection screen library !!!" << std::endl;
		register_request_handler("/hls/live", HL_STRAND_BIND(projection_screen_service_handler, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, need_auth), is_internal, 1024, false, need_auth, server_name);
	}
}
