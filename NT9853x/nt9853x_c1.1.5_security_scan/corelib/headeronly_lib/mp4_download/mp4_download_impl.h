#pragma once
#include <boost/make_shared.hpp>
#include <boost/format.hpp>
#include <boost/lexical_cast.hpp> 

#include <hl/strand.h>
#include <hl/expiration.h>
#include <hl/smart_buffer.h>
#include <vector>

#include <hl/http/server.h>
#include <web/common/digest_server.h>
#include <web/login/login.h>
#include <web/common/session_token_auth.h>
#include <mp4_download/mp4.h>
#include <mp4_download/service.h>
#include "rskeyagreement.h"

namespace download
{
	namespace __detail
	{
		static int translate(string &passWord, string peer_key, int seq, string cipher)
		{
			
			string out;
            if(RSKeyAgreenment::instance()->translate(peer_key, seq, cipher, out) && out.size())
            {
                RS_S8 password[32];
                memset(password, 0, sizeof(password));
                strncpy(password, out.c_str(), sizeof(password));
                if((strlen(password) == 0))
                {
                    //????
                    return -1;
                }
            }
            else
            {
                return -2;
            }
            passWord = out;
            return 0;	
		}
	}

	enum auth_type
	{
		is_authenticate,
		is_session_token_auth
	};

	struct fmp4_service : public hl::strand::cpu, public boost::asio::coroutine, public std::enable_shared_from_this<fmp4_service>
	{
		hl::http::server::connection_ptr _conn;
		std::shared_ptr<download::producer> _producer;
		std::shared_ptr<download::avf_producer> _avf_producer;
		bool _dead;
		bool _is_mp4;
		bool _is_auth;
		param _param;
		std::string _filename;
		std::string _pwd;
		std::shared_ptr<std::vector<unsigned char> > _datas;
		std::string _user_id;
		std::string _sessein_idl;
		boost::asio::steady_timer _timer;
		hl::expiration::notify_id _notify_login_id;
		hl::json::document jdoc;

		fmp4_service() : _dead(false), _timer(get_strand())
		{
			_producer = std::make_shared<download::producer>();
			_avf_producer = std::make_shared<download::avf_producer>();
			_datas = std::make_shared<std::vector<unsigned char> >();
			printf("<%s> [%d] cread download mp4 handle\n", __FUNCTION__, __LINE__);
		}

		~fmp4_service()
		{
			printf("<%s> [%d] delete download mp4 handle\n", __FUNCTION__, __LINE__);
		}

		void close()
		{
			HL_STRAND_ENSURE(&fmp4_service::close, shared_from_this());
			if (_dead)
				return;

			_dead = true;
			if(_is_auth)
				hl::expiration::erase_notify(web::login::get_scope(), _sessein_idl, _notify_login_id);

			_timer.cancel();
			if (_producer)
			{
				_producer->stop();
			}

			if (_avf_producer)
			{
				_avf_producer->stop();
			}
			_conn->done(false, true);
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

		std::string formatDateTime(const std::string& dateTime)
		{
			std::string formattedDateTime;
			if (dateTime.length() == 14) {
				std::string year = dateTime.substr(0, 4);
				std::string month = dateTime.substr(4, 2);
				std::string day = dateTime.substr(6, 2);
				std::string hour = dateTime.substr(8, 2);
				std::string minute = dateTime.substr(10, 2);
				std::string second = dateTime.substr(12, 2);
				formattedDateTime = month + "/" + day + "/" + year + " " + hour + ":" + minute + ":" + second;
			}
			else
				formattedDateTime = "";

			return formattedDateTime;
		}


		void create_log_json(hl::json::document& doc, int chn, int uid, const std::string& ip, const std::string& stime, const std::string& etime)
		{
			hl::json::Value av(hl::json::kArrayType);
			av.PushBack(chn, doc.GetAllocator());
			doc.AddMember("chn", av, doc.GetAllocator());
			doc.AddMember("startTime", formatDateTime(stime), doc.GetAllocator());
			doc.AddMember("endTime", formatDateTime(etime), doc.GetAllocator());
			doc.AddMember("userID", uid, doc.GetAllocator());
			doc.AddMember("ip", ip, doc.GetAllocator());
		}

		bool parse_record_type_ex(const std::string& record_type_ex)
		{
			std::string value;
			for (auto& i : record_type_ex)
			{
				if (i == ',')
				{
					if(value.size())
						_param.record_type_ex.emplace_back(std::stoul(value));
					value.clear();
					continue;
				}

				if (i > '9' || i < '0')
					return false;
				value.push_back(i);
			}

			if (value.size())
				_param.record_type_ex.emplace_back(std::stoul(value));

			// if (param.record_type_ex.empty())
			// 	return false;

			return true;
		};

		bool get_video_para(const char* msg)
		{
			const char* p = msg;

			if (p == NULL)
			{
				std::cout << __FUNCTION__ << ":" << __LINE__ << "illegal param !!!!" << std::endl;
				return false;
			}

			if (!pares(p, _param.start_time, "start_time="))
				return false;
			if (!pares(p, _param.end_time, "end_time="))
				return false;
			if (!pares(p, _param.channel, "channel="))
				return false;
			if (!pares(p, _param.stream_type, "stream_type="))
				return false;
			if (!pares(p, _param.disk_event_id, "disk_event_id="))
				return false;
			if (!pares(p, _param.record_id, "record_id="))
				return false;
			if (!pares(p, _param.record_type, "record_type="))
				_param.record_type = 0;
			if (!pares(p, _param.download_type, "download_type="))
				_param.download_type = 0;
			
			std::string record_type_ex;
			if(pares(p, record_type_ex, "record_type_ex="))
			{
				parse_record_type_ex(record_type_ex);
			}

			std::string rec_type_arr;
			if (pares(p, rec_type_arr, "rec_type_arr="))
			{
				std::stringstream ss(rec_type_arr);
				std::string token;
				while (std::getline(ss, token, ',')) {
					_param.rec_type_arr.push_back(token);
				}
			}

			return true;
		}

		bool pares(const char* src, std::string& dst, const char* field)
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

				/*if (*tp != ',' && (*tp > '9' || *tp < '0'))
				{
					std::cout << __FUNCTION__ << ":" << __LINE__ << "illegal param !!!!" << std::endl;
					return false;
				}*/

				*(param + i) = *tp;
			}

			dst = param;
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

				/*if (*tp > '9' || *tp < '0')
				{
					std::cout << __FUNCTION__ << ":" << __LINE__ << "illegal param !!!!" << std::endl;
					return false;
				}*/

				*(param + i) = *tp;
			}

			dst = atoi(param);
			return true;
		}

		bool parse_body(const std::string& body)
		{
			hl::json::document doc;
			if (doc.Parse(body.data(), body.size()).HasParseError() || !doc.IsObject())
				return false;

			auto data = doc.FindMember("data");
			if (data == doc.MemberEnd() || !data->value.IsObject())
				return false;

			auto base_enc_password = data->value.FindMember("base_enc_password");
			if (base_enc_password == data->value.MemberEnd() || !base_enc_password->value.IsObject())
				return false;

			auto& it = base_enc_password->value;
			int seq;
			std::string peer_key;
			std::string cipher;

			if (!hl::json::get(it, "seq", seq))
				return false;

			if (!hl::json::get(it, "peer_key", peer_key))
				return false;

			if (!hl::json::get(it, "cipher", cipher))
				return false;

			if(__detail::translate(_pwd, peer_key, seq, cipher) != 0)
				return false;

			return true;
		}

		bool auth(const hl::http::server::connection_ptr& conn, auth_type type)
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
				//return false;
			}
			else
				return false;

			return true;
		}

		std::string filename()
		{
			std::string filename;
			filename.append("IP_CH").append(boost::lexical_cast<std::string>(_param.channel)).append("-").append(_param.start_time).append("-").append(_param.end_time).append((_is_mp4) ? ".mp4" : ".avf");
			boost::format body("attachment;filename=%s");
			body% filename;
			return body.str();
		}
#include <boost/asio/yield.hpp>

		void go(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body, bool is_mp4, bool is_auth)
		{
			HL_STRAND_ENSURE(&fmp4_service::go, shared_from_this(), result, conn, body, is_mp4, is_auth);
			if (_dead)
				return;
			_is_mp4 = is_mp4;
			_is_auth = is_auth;
			preview_sender(result, conn, body);
		}

		void preview_sender(bool result, const hl::http::server::connection_ptr conn, const hl::http::server::message_type& body)
		{
			if (!result || _dead)
			{
				close();
				return;
			}

			reenter(this)
			{
				_conn = conn;

				if (_is_auth && !auth(conn, is_session_token_auth))
				{
					printf("session_token_auth fail");
					conn->auth_result(false, false);
					conn->write_reply(NULL, true);
					return;
				}

				if(_is_auth)
					hl::expiration::get(web::login::get_scope(), _sessein_idl, _notify_login_id, HL_STRAND_BIND(&fmp4_service::close, shared_from_this()));
				else
					_user_id = "0";

				on_timer();

				conn->set_data_callback(HL_STRAND_BIND(&fmp4_service::preview_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
				yield conn->auth_result(true, true);
				if (!get_video_para(_conn->req.query().c_str()))
				{
					printf("<%s>:<%d>\n", __FUNCTION__, __LINE__);
					_conn->rep->set_code(_conn->rep->bad_request);
					_conn->write_reply();
					close();
					create_log_json(jdoc, (int)_param.channel, boost::lexical_cast<int>(_user_id), _conn->remote_ip(), _param.start_time, _param.end_time);
					net_interface::writelog(LT_RECORD, RLT_BACKUP, RE_OPERATE_FAILED, jdoc);
					return;
				}
				
				if (_is_auth && !UserManage::instance()->canBackup(atoi(_user_id.c_str()), _param.channel))
				{
					std::cout << "id:" << atoi(_user_id.c_str()) << "channel:" << _param.channel << std::endl;
					hl::http::build_error_code::bad_request_400(_conn->rep, "no_permission");
					_conn->write_reply(NULL, true);
					create_log_json(jdoc, (int)_param.channel, boost::lexical_cast<int>(_user_id), _conn->remote_ip(), _param.start_time, _param.end_time);
					net_interface::writelog(LT_RECORD, RLT_BACKUP, RE_OPERATE_FAILED, jdoc);
					return;
				}

				if (_is_auth && !UserManage::instance()->getAuthResult(boost::lexical_cast<int>(_user_id), _sessein_idl))
				{
					printf("<%s>:<%d>\n", __FUNCTION__, __LINE__);
					hl::http::build_error_code::bad_request_400(_conn->rep, "no_permission");
					_conn->write_reply(NULL, true);
					create_log_json(jdoc, (int)_param.channel, boost::lexical_cast<int>(_user_id), _conn->remote_ip(), _param.start_time, _param.end_time);
					net_interface::writelog(LT_RECORD, RLT_BACKUP, RE_OPERATE_FAILED, jdoc);
					return;
				}

				if (!_is_mp4 && body.get()->size())
				{
					if (!parse_body(std::string(body.get()->data(), body.get()->size())))
					{
						printf("<%s>:<%d>: <pwd decrypto error>\n", __FUNCTION__, __LINE__);
						hl::http::build_error_code::bad_request_400(_conn->rep, "");
						_conn->write_reply(NULL, true);
						create_log_json(jdoc, (int)_param.channel, boost::lexical_cast<int>(_user_id), _conn->remote_ip(), _param.start_time, _param.end_time);
						net_interface::writelog(LT_RECORD, RLT_BACKUP, RE_OPERATE_FAILED, jdoc);
						return;
					}
				}

				_filename = filename();
				//std::cout << "filename:" << _filename << std::endl;
				if(_is_mp4)
					_producer->start(_param);
				else
					_avf_producer->start(_param, _pwd);

				conn->set_close_notify(HL_STRAND_BIND(&fmp4_service::close, shared_from_this()));
				conn->rep->set_header("Content-Type", "video/mp4");
				conn->rep->set_header("Cache-Control", "no-cache;no-store");
				conn->rep->set_header("Content-Disposition", _filename);
				conn->rep->set_header("Transfer-Encoding", "chunked");
				conn->rep->set_content_length(0, true);
				conn->is_chunked(true);

				yield conn->write_reply(HL_STRAND_BIND(&fmp4_service::preview_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

				create_log_json(jdoc, (int)_param.channel, boost::lexical_cast<int>(_user_id), _conn->remote_ip(), _param.start_time, _param.end_time);
				net_interface::writelog(LT_RECORD, RLT_BACKUP, RE_OPERATE_SUCCESS, jdoc);
				while (1)
				{
					if (_is_mp4)
						yield _producer->get_frame(HL_STRAND_BIND(&fmp4_service::on_pic_cb, shared_from_this(), std::placeholders::_1));
					else
						yield _avf_producer->get_frame(HL_STRAND_BIND(&fmp4_service::on_pic_cb, shared_from_this(), std::placeholders::_1));

					yield conn->write((char*)_datas->data(), _datas->size(), HL_STRAND_BIND(&fmp4_service::preview_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

					if (_datas->empty())
					{
						close();
						return;
					}

					_datas->clear();
				}
			}
		}
#include <boost/asio/unyield.hpp>

		void on_pic_cb(const std::shared_ptr<std::vector<unsigned char> >& datas)
		{
			HL_STRAND_ENSURE(&fmp4_service::on_pic_cb, shared_from_this(), datas);
			if (_dead)
				return;

			_datas = datas;
			preview_sender(true, _conn, hl::http::server::message_type());
		}
	};

	void preview_download_service_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body, bool is_mp4, bool is_auth)
	{
		//boost::make_shared<fmp4_service>()->go(result, conn, body);
		std::shared_ptr<fmp4_service> ap = std::make_shared<fmp4_service>();
		ap->go(result, conn, body, is_mp4, is_auth);
	}

	//URL : http://ip:port/download.mp4?channel=0&record_type=1&disk_event_id=1&record_id=1&stream_type=0&start_time=20210119000&end_time=202101092399
	//URL : http://ip:port/download.avf?channel=1&record_type=1&disk_event_id=1&record_id=1&stream_type=0&start_time=20210119000&end_time=202101092399
	void register_download_mp4_service(bool is_internal, bool is_auth)
	{
		std::cout << "[" << __FILE__ << "] " << "welcome to use download mp4 library !!! 111" << std::endl;
		register_request_handler("/download.mp4", HL_STRAND_BIND(preview_download_service_handler, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, true, is_auth), is_internal, 1024, true, is_auth);
		register_request_handler("/download.avf", HL_STRAND_BIND(preview_download_service_handler, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, false, is_auth), is_internal, 1024, true, is_auth);
		//register_request_handler("/playback.mp4", HL_STRAND_BIND(preview_service_handler, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), is_internal, 1024);
	}
}


