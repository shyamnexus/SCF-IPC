#pragma once
#include <web/login/login.h>
#include <rs_common/rfsframe.h>
#include <dash/dash_playback.h>
#include "handler.h"
#include "usermanage.h"
#include <random>
namespace rs_dash
{
	
	namespace tools
	{
		struct query_field
		{
			std::string key;
			std::string value;
		};

		inline bool query_field_parser(const std::string& one_query_fiel, query_field& field)
		{
			static const char* query_name = "(?>([^=]*))";
			static const char* query_value = "(?>([^&]*))";
			boost::xpressive::sregex* rex;

			try
			{
				static boost::xpressive::sregex s_rex = boost::xpressive::sregex::compile(
					std::string()
					+ query_name + "="
					+ query_value
				);

				rex = &s_rex;
			}
			catch (const boost::xpressive::regex_error& e)
			{
				std::cout << "parse fail:" << e.what();
				return false;
			}

			boost::xpressive::smatch what;

			if (regex_match(one_query_fiel, what, *rex))
			{
				field.key = what[1];
				field.value = what[2];
				return true;
			}

			return false;
		}

		inline void query_parser(const char* query, std::map<std::string, std::string>& kvs)
		{
			if (!query)
				return;

			const char* start = NULL;
			while (*query != '\0')
			{
				start = query;
				while (*query != '\0' && *query != '&')
					++query;

				query_field field;
				if (!query_field_parser(std::string(start, query), field))
					return;

				kvs[field.key] = field.value;

				if (*query == '\0')
					return;

				while (*query == '&')
					++query;
			}

			return;
		}

		inline std::string formatDateTime(const std::string& dateTime)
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


		inline void create_log_json(hl::json::document& doc, int chn, int uid, const std::string& ip, const std::string& stime, const std::string& etime)
		{

			hl::json::Value av(hl::json::kArrayType);
			av.PushBack(chn, doc.GetAllocator());
			doc.AddMember("chn", av, doc.GetAllocator());
			doc.AddMember("startTime", formatDateTime(stime), doc.GetAllocator());
			doc.AddMember("endTime", formatDateTime(etime), doc.GetAllocator());
			doc.AddMember("userID", uid, doc.GetAllocator());
			doc.AddMember("ip", ip, doc.GetAllocator());
		}
	}


	namespace test
	{
		inline void send_index_html(const boost::shared_ptr<web::api_req_info>& api_req, const web::reply_handle_type& handle)
		{
			static boost::format html(
				"<!DOCTYPE html>\r\n"
				"<html>\r\n"
				"<head>\r\n"
				"<title>Dash.js</title>\r\n"
				"<style>\r\n"
				"video {"
				"width: 640px;"
				"height: 360px;"
				"}\r\n"
				"</style>\r\n"
				"</head>\r\n"
				"<body>"
				"<h1>Adaptive Streaming with HTML5</h1>"
				"<div>"
				"<video id=\"videoPlayer\" controls></video>"
				"</div>"
				"<script src=\"./js/dash.all.min.js\"></script>"
				"<script>"
				"(function(){"
				"var url = \"./stream.mpd?%1%\";"
				"var player = dashjs.MediaPlayer().create();"
				"player.initialize(document.querySelector(\"#videoPlayer\"), url, true);"
				"})();"
				"</script>"
				"</body>"
				"</html>");
			html% api_req->req.query();
			hl::shared_buffer sb(html.str().c_str(), html.size());

			boost::shared_ptr<hl::http::reply> rep = boost::make_shared<hl::http::reply>();
			rep->set_content_type("text/html");
			rep->set_content(sb);
			rep->set_code(rep->ok);
			handle(rep);
		}

		inline void read_file(const std::string& file_name, std::vector<char>& v)
		{
			// std::ifstream fin(file_name.c_str(), std::ios::binary);
			// fin.seekg(0, std::ios::end);
			// size_t len = fin.tellg();
			// v.resize(len);

			// fin.seekg(0, std::ios::beg);
			// fin.read(v.data(), len);
			// fin.close();

			FILE* file = fopen(file_name.c_str(), "rb+");

			struct stat file_info;
			stat(file_name.c_str(), &file_info);

			v.resize(file_info.st_size);
			size_t len = fread(v.data(), 1, file_info.st_size, file);
			if(len != (size_t)file_info.st_size)
				std::cout << "read fail!!!!\n";

			fclose(file);
		}

		inline void send_dash_js(const web::reply_handle_type& handle)
		{
			std::cout << "[cdp" << __LINE__ << "]get_dash_js" << std::endl;

			std::vector<char> v;
			read_file("/mnt/dash.all.min.js", v);

			hl::shared_buffer sb(v.data(), v.size());

			boost::shared_ptr<hl::http::reply> rep = boost::make_shared<hl::http::reply>();
			rep->set_content_type("application/javascript");
			rep->set_content(sb);
			rep->set_code(rep->ok);
			handle(rep);
			std::cout << "[cdp" << __LINE__ << "]get_dash_js end" << std::endl;
		}
	}

	enum auth_type
	{
		is_authenticate,
		is_session_token_auth
	};

	namespace playback
	{
	

		struct bandwidth_param
		{
			bool frist{};
			std::string remoteip; 
			unsigned short port;
			int channel;
			int type;
			int bandwidth;
		};

		class process
		{
			bool _dead{ false };
			bool _frist{ false };
			std::string _session_id;
			std::map<std::string, playback_handler_ptr> _handlers; 
			std::map<std::string, bandwidth_param> _bandwidth_cor;
			std::set<std::string> _record_id; 
			std::set<std::string> _busy_ids; 

			void parse_query_stream(const std::string& query, std::string& id, unsigned int& seg, unsigned int& restart)
			{
				
				if (query.empty())
					return;

				std::string q = query;
				q.assign(q, q.find("?") + 1, q.size() - q.find("?") - 1);

				std::map<std::string, std::string> key_values;
				tools::query_parser(q.c_str(), key_values);

				try
				{
					id = key_values["id"];
					seg = boost::lexical_cast<unsigned int>(key_values["seg"]);
					if (query.find("restart") != std::string::npos)
						restart = boost::lexical_cast<unsigned int>(key_values["restart"]);
					else
						restart = 0;
				}
				catch (const boost::bad_lexical_cast&)
				{
					DASH_PLAYBACK_DBG("parse query error:%1%", query);
				}	
			}

			bool parse_query_mpd(const std::string& query, std::string& id, std::string& keepalive, std::string& stop, search_param& param)
			{
				// 172.16.10.35/API/PlayBack/Dash/Test?id=0&chn=0&streamtype=0&recordtype=0&s=20200923159000&e=20200923159000&skip_i=1&chrome=1
				if (query.empty())
				{
					DASH_PLAYBACK_DBG("query is empty");
					return false;
				}

				std::string record_type_ex;
				std::string q = query.c_str();
				q.assign(q, q.find("?") + 1, q.size() - q.find("?") - 1);

				auto parse_record_type_ex = [&param](const std::string& record_type_ex)->bool {
					std::string value;
					for (auto& i : record_type_ex)
					{
						if (i == ',')
						{
							if(value.size())
								param.record_type_ex.emplace_back(std::stoul(value));
							value.clear();
							continue;
						}

						if (i > '9' || i < '0')
							return false;
						value.push_back(i);
					}

					if (value.size())
						param.record_type_ex.emplace_back(std::stoul(value));

					// if (param.record_type_ex.empty())
					// 	return false;

					return true;
				};

				std::map<std::string, std::string> key_values;
				tools::query_parser(q.c_str(), key_values);
				try
				{
					stop = key_values["stop"];
					keepalive = key_values["keepalive"];
					id = key_values["id"];
					//if (id.empty())
					//	id = boost::lexical_cast<std::string>(time(NULL)); 

					param.start_time = key_values["s"];
					param.end_time = key_values["e"];
					record_type_ex = key_values["record_type_ex"];
					if (!parse_record_type_ex(record_type_ex))
						return false;
					param.channel = boost::lexical_cast<unsigned int>(key_values["chn"]);
					param.stream_type = boost::lexical_cast<unsigned int>(key_values["streamtype"]);
					if (query.find("recordtype") != std::string::npos)
						param.record_type = boost::lexical_cast<unsigned int>(key_values["recordtype"]);
					else
						param.record_type = 0;
				}
				catch (const boost::bad_lexical_cast&)
				{
					DASH_PLAYBACK_DBG("parse query error:%1%", query);
					return false;
				}

				if (query.find("skip_i") != std::string::npos)
					param.skip_i = boost::lexical_cast<unsigned int>(key_values["skip_i"]);
				else
					param.skip_i = 0;

				if (query.find("chrome") != std::string::npos)
					param.chrome = boost::lexical_cast<unsigned int>(key_values["chrome"]);
				else
					param.chrome = 0;

				if (query.find("rec_type_arr") != std::string::npos)
				{
					std::stringstream ss(key_values["rec_type_arr"]);
					std::string token;

					while (std::getline(ss, token, ',')) {
						param.rec_type_arr.push_back(token);
					}
				}

				if (param.start_time.empty() || param.end_time.empty())
					return false;

				return true;
			}


			enum response_type
			{
				BAD_REQUEST,
				INTERNAL_SERVER_ERR,
				NO_RECORD_DATA,
				RECODE_FILE_END,
				UNSUPPORT_MEDIA,
				NO_PERMISSION,
				PLAYBACK_MUTEX,
				STREAM_IN_PROCESS,
				ILLEGALl_ID
			};

			void send_error_reponse(const web::reply_handle_type& handle, response_type res)
			{
				boost::shared_ptr<hl::http::reply> rep = boost::make_shared<hl::http::reply>();
				unsigned int code = 0;
				std::string s;
				rapidjson::StringBuffer buf;
				rapidjson::Writer<rapidjson::StringBuffer> writer(buf);
				writer.StartObject();
				writer.Key("result");
				writer.String("failed");
				writer.Key("reason");

				switch (res)
				{
				case rs_dash::playback::process::BAD_REQUEST:
				{
					writer.String("bad request");
					code = 400;
					rep->set_code(rep->bad_request);
					break;
				}
				case rs_dash::playback::process::INTERNAL_SERVER_ERR:
				{
					writer.String("unkown error");
					code = 500;
					rep->set_code(rep->internal_server_error);
					break;
				}
				case rs_dash::playback::process::NO_RECORD_DATA:
				{
					writer.String("no data");
					code = 400;
					rep->set_code(rep->bad_request);
					break;
				}
				case rs_dash::playback::process::RECODE_FILE_END:
				{
					writer.String("record file end");
					code = 400;
					rep->set_code(rep->bad_request);
					break;
				}
				case rs_dash::playback::process::UNSUPPORT_MEDIA:
				{
					writer.String("unsupported media type");
					code = 415;
					rep->set_code(rep->unsupported_media_type);
					break;
				}
				case rs_dash::playback::process::NO_PERMISSION:
				{
					writer.String("no_permission");
					code = 400;
					rep->set_code(rep->bad_request);
					break;
				}
				case rs_dash::playback::process::PLAYBACK_MUTEX:
				{
					writer.String("playback_mutex");
					code = 400;
					rep->set_code(rep->bad_request);
					break;
				}
				case rs_dash::playback::process::STREAM_IN_PROCESS:
				{
					writer.String("stream_in_process");
					code = 400;
					rep->set_code(rep->bad_request);
					break;
				}
				case rs_dash::playback::process::ILLEGALl_ID:
				{
					writer.String("Illegal ID");
					code = 400;
					rep->set_code(rep->bad_request);
					break;
				}
				default:
				{
					writer.String("bad request");
					code = 400;
					rep->set_code(rep->bad_request);
					break;
				}
				}

				writer.EndObject();
				s = buf.GetString();
				hl::shared_buffer sb(s.c_str(), s.size());

				rep->set_content_type("application/json");
				rep->set_content(sb);
				handle(rep);
				DASH_PLAYBACK_DBG("send response:%1%, %2%", code, (char*)sb.data());
			}

			void on_handler_start(handle_result_type result, int bandwidth, const std::string& id, const web::reply_handle_type& handle)
			{
				//static const char* str_result[] = { "ok", "ok", "err", "inter_err", "data_null", "data_end", "bad_req" };
				//DASH_PLAYBACK_DBG("id:%1% start result:%2%,  \n", id, str_result[result]);
                auto bw = _bandwidth_cor.find(id);
				if (result == START_OK && _handlers[id] && bw != _bandwidth_cor.end())
				{
					playback_handler_ptr ph = _handlers[id];
					ph->send_mpd(id, handle);
					_bandwidth_cor[id].bandwidth = bandwidth;
					return;
				}

				if (result == INTERNAL_ERR)
					send_error_reponse(handle, INTERNAL_SERVER_ERR);
				else if (result == DATA_NULL)
					send_error_reponse(handle, NO_RECORD_DATA);


				auto ph = _handlers.find(id);
				if (ph != _handlers.end())
					ph->second->close();
			}

			void on_handler_send(handle_result_type result, const std::string& id, const web::reply_handle_type& handle)
			{
				//static const char* str_result[] = { "ok", "ok", "err", "inter_err", "data_null", "data_end", "bad_req" , "Unsupported_Media_Type" };
				//DASH_PLAYBACK_DBG("id:%1% send result:%2%", id, str_result[result]);

				_busy_ids.erase(id);

				if (result == SEND_OK)
					return;

				if (result == DATA_END)
					send_error_reponse(handle, RECODE_FILE_END);
				else if (result == BAD_SEG_REQUEST)
					send_error_reponse(handle, BAD_REQUEST);
				else if (result == DATA_NULL)
					send_error_reponse(handle, NO_RECORD_DATA);
				else if (result == Unsupported_Media_Type)
					send_error_reponse(handle, UNSUPPORT_MEDIA);
				else
					send_error_reponse(handle, INTERNAL_SERVER_ERR);

				auto ph = _handlers.find(id);
				if (ph != _handlers.end())
					ph->second->close();
			}

			void on_handler_seg_send(handle_result_type result, const std::string& id, const hl::http::server::connection_ptr& conn)
			{
				static const char* str_result[] = { "ok", "ok", "inter_err", "data_null", "data_end", "bad_req" , "", "Unsupported_Media_Type" };
				DASH_PLAYBACK_DBG("id:%1% send result:%2%", id, str_result[result]);

				_busy_ids.erase(id);

				if (result == SEND_OK)
					return;

				if (result == DATA_END)
				{
					hl::http::build_error_code::bad_request_400(conn->rep, "record file end");
					conn->write_reply(NULL, true);
				}
				else if (result == BAD_SEG_REQUEST)
				{
					hl::http::build_error_code::bad_request_400(conn->rep, "bad request");
					conn->write_reply(NULL, true);
				}
				else if (result == DATA_NULL)
				{
					hl::http::build_error_code::bad_request_400(conn->rep, "no data");
					conn->write_reply(NULL, true);
				}
				else if (result == Unsupported_Media_Type)
				{
					hl::http::build_error_code::unsupported_media_type_413(conn->rep);
					conn->write_reply(NULL, true);
				}
				else
				{
					hl::http::build_error_code::internal_server_error_500(conn->rep);
					conn->write_reply(NULL, true);
				}

				auto ph = _handlers.find(id);
				if (ph != _handlers.end())
					ph->second->close();
			}

			void on_timeout(const std::string& id)
			{
				DASH_PLAYBACK_DBG("close id:%1%", id);
				if (_handlers[id])
				{
					_handlers.erase(id);
					_record_id.erase(id);
					DASH_PLAYBACK_DBG("_handlers size:%1%", _handlers.size());
					if (_handlers.empty())
					{
						_dead = false;
						DASH_PLAYBACK_DBG("web mutex open:%1%", _handlers.size());
					}
				}

                auto bw = _bandwidth_cor.find(id);
				if (bw != _bandwidth_cor.end())
				{					
					net_interface::dash_playback_bandwidth(_bandwidth_cor[id].remoteip, _bandwidth_cor[id].port, _bandwidth_cor[id].channel, _bandwidth_cor[id].type, true, _bandwidth_cor[id].bandwidth);			
					_bandwidth_cor.erase(id);
				}
			}

			process()
			{
				
			}

		public:
			static process& instance()
			{
				static process p;
				return p;
			}

			void get_url(const web::reply_handle_type& handle)
			{
				std::string id;
				std::random_device rd;
				std::mt19937 g(rd());
				while (1)
				{
					id = boost::lexical_cast<std::string>(g());

					if (_record_id.find(id) == _record_id.end())
						break;
				}

				_record_id.emplace(id);
				std::string url_mpd = "/API/PlayBack/Dash/stream.mpd?id=" + id;
				std::string url_alive = "/API/PlayBack/Dash/stream.mpd?id=" + id + "&keepalive=1";
				std::string url_stop = "/API/PlayBack/Dash/stream.mpd?id=" + id + "&stop=1";

				std::string s;
				rapidjson::StringBuffer buf;
				rapidjson::Writer<rapidjson::StringBuffer> writer(buf);
				writer.StartObject();
				writer.Key("result");
				writer.String("success");
				writer.Key("data");
				writer.StartObject();
				writer.Key("mpd");
				writer.String(url_mpd);
				writer.Key("keepalive");
				writer.String(url_alive);
				writer.Key("stop");
				writer.String(url_stop);
				writer.EndObject();
				writer.EndObject();
				s = buf.GetString();
				hl::shared_buffer sb(s.c_str(), s.size());

				boost::shared_ptr<hl::http::reply> rep = boost::make_shared<hl::http::reply>();
				rep->set_content_type("application/json");
				rep->set_code(rep->ok);
				rep->set_content(sb);
				handle(rep);
			}

			void get_mpd(const boost::shared_ptr<web::api_req_info>& api_req, const web::reply_handle_type& handle, bool is_auth)
			{
				if (is_auth)
				{
					DASH_PLAYBACK_DBG("request:%1%, session_id:%2%, _session_id:%3%, handlers_size:%4%", api_req->req.query(), api_req->session_id, _session_id, _handlers.size());

					if (!_dead || _handlers.size() == 0) 
					{
						_dead = true;
						DASH_PLAYBACK_DBG("web mutex!!!!!!!!");
						_session_id = api_req->session_id;
					}

					if (api_req->session_id != _session_id)
					{
						DASH_PLAYBACK_DBG("PLAYBACK_MUTEX");
						send_error_reponse(handle, PLAYBACK_MUTEX);
						return;
					}
				}

				std::string id;
				std::string keepalive;
				std::string stop;
				search_param param;
				hl::json::document jdoc;
				if (!parse_query_mpd(api_req->req.query(), id, keepalive, stop, param) || id.empty() || param.start_time >= param.end_time)
				{
					DASH_PLAYBACK_DBG("bad mpd request");
					send_error_reponse(handle, BAD_REQUEST);
					tools::create_log_json(jdoc, (int)param.channel, std::stoi(id), api_req->remote_ip, param.start_time, param.end_time);
					net_interface::writelog(LT_RECORD, RLT_PLAYBACK, RE_OPERATE_FAILED, jdoc);
					return;
				}

				if (!UserManage::instance()->canPlayback(atoi((api_req->user).c_str()), param.channel))
				{
					DASH_PLAYBACK_DBG("NO_PERMISSION");
					send_error_reponse(handle, NO_PERMISSION);
					tools::create_log_json(jdoc, (int)param.channel, std::stoi(id), api_req->remote_ip, param.start_time, param.end_time);
					net_interface::writelog(LT_RECORD, RLT_PLAYBACK, RE_OPERATE_FAILED, jdoc);
					return;
				}

				if (net_interface::GetDevicePlaybackState())
				{
					DASH_PLAYBACK_DBG("PLAYBACK_MUTEX");
					send_error_reponse(handle, PLAYBACK_MUTEX);
					tools::create_log_json(jdoc, (int)param.channel, std::stoi(id), api_req->remote_ip, param.start_time, param.end_time);
					net_interface::writelog(LT_RECORD, RLT_PLAYBACK, RE_OPERATE_FAILED, jdoc);
					return;
				}

				auto it = _handlers.find(id);

				if ((stop.size() || keepalive.size()))
				{
					if (it == _handlers.end())
					{
						DASH_PLAYBACK_DBG("[no id ,%1% fail]bad mpd request", stop.size() ? "stop" : "keep_alive");
						send_error_reponse(handle, BAD_REQUEST);
						return;
					}

					if (stop.size())
						it->second->close();
					else
						it->second->keep_alive();

					boost::shared_ptr<hl::http::reply> rep = boost::make_shared<hl::http::reply>();
					rep->set_code(rep->ok);
					handle(rep);
					return;
				}

				if (it != _handlers.end()) 
				{
					DASH_PLAYBACK_DBG("This id:%1% Already playing back, is Illegal ID", id.c_str());
					send_error_reponse(handle, ILLEGALl_ID);
					tools::create_log_json(jdoc, (int)param.channel, std::stoi(id), api_req->remote_ip, param.start_time, param.end_time);
					net_interface::writelog(LT_RECORD, RLT_PLAYBACK, RE_OPERATE_FAILED, jdoc);
					return;
					//it->second->close();
					//_handlers.erase(id);
				}
				
				if (is_auth && !UserManage::instance()->getAuthResult(std::stoi(api_req->user), api_req->session_id))
				{
					DASH_PLAYBACK_DBG("NO_PERMISSION");
					send_error_reponse(handle, NO_PERMISSION);
					tools::create_log_json(jdoc, (int)param.channel, std::stoi(id), api_req->remote_ip, param.start_time, param.end_time);
					net_interface::writelog(LT_RECORD, RLT_PLAYBACK, RE_OPERATE_FAILED, jdoc);
					return;
				}

				tools::create_log_json(jdoc, (int)param.channel, std::stoi(id), api_req->remote_ip, param.start_time, param.end_time);
				net_interface::writelog(LT_RECORD, RLT_PLAYBACK, RE_OPERATE_SUCCESS, jdoc);
				
				bandwidth_param par;
				par.channel = param.channel;
				par.type = param.stream_type;
				_bandwidth_cor[id] = par;
				playback_handler_ptr ph = boost::make_shared<playback_handler>();
				_handlers[id] = ph;
				ph->start(param, HL_STRAND_BIND(&process::on_handler_start, this, std::placeholders::_1, std::placeholders::_2, id, handle), HL_STRAND_BIND(&process::on_timeout, this, id));
			}

			void get_init_stream(const boost::shared_ptr<web::api_req_info>& api_req, const web::reply_handle_type& handle, stream_type type)
			{
				DASH_PLAYBACK_DBG("request:%1%", api_req->req.query());

				std::string id;
				unsigned int seg = 0;
				unsigned int restart = 0;
				parse_query_stream(api_req->req.query(), id, seg, restart);
				auto ph = _handlers.find(id);
				if (ph == _handlers.end())
				{
					DASH_PLAYBACK_DBG("There is no handler for ID:%1%", id);
					send_error_reponse(handle, BAD_REQUEST);
					return;
				}

				if (net_interface::GetDevicePlaybackState())
				{
					DASH_PLAYBACK_DBG("PLAYBACK_MUTEX");
					ph->second->close();
					send_error_reponse(handle, PLAYBACK_MUTEX);
					return;
				}

				if (_busy_ids.find(id) != _busy_ids.end())
				{
					DASH_PLAYBACK_DBG("ID:%1% is in process", id);
					send_error_reponse(handle, STREAM_IN_PROCESS);
					return;
				}
				_busy_ids.insert(id);
				ph->second->keep_alive();

				if (type == VIDEO_INIT)
					ph->second->send_video_init(handle, HL_STRAND_BIND(&process::on_handler_send, this, std::placeholders::_1, id, handle));
				else if (type == AUDIO_INIT)
					ph->second->send_audio_init(handle, HL_STRAND_BIND(&process::on_handler_send, this, std::placeholders::_1, id, handle));
			}

			void get_seg_stream(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body, stream_type type)
			{
				DASH_PLAYBACK_DBG("%1% request:%2%", type == VIDEO_SEG ? "video" : "audio", conn->req.query().c_str());

				std::string id;
				unsigned int seg = 0;
				unsigned int restart = 0;
				parse_query_stream(conn->req.query(), id, seg, restart);
				auto ph = _handlers.find(id);
				if (ph == _handlers.end())
				{
					DASH_PLAYBACK_DBG("There is no handler for ID:%1%", id);
					hl::http::build_error_code::bad_request_400(conn->rep, "bad request");
					conn->write_reply(NULL, true);
					return;
				}
			
				if (net_interface::GetDevicePlaybackState())
				{
					DASH_PLAYBACK_DBG("PLAYBACK_MUTEX");
					ph->second->close();
					hl::http::build_error_code::bad_request_400(conn->rep, "playback_mutex");
					conn->write_reply(NULL, true);
					return;
				}

				auto bw = _bandwidth_cor.find(id);
				if (bw != _bandwidth_cor.end())
				{
					if (!bw->second.frist)
					{
						bw->second.frist = true;
						bw->second.remoteip = conn->remote_ip();
						bw->second.port = conn->remote_port();						
						if (!net_interface::dash_playback_bandwidth(bw->second.remoteip, bw->second.port, bw->second.channel, bw->second.type, false, bw->second.bandwidth))
						{
							DASH_PLAYBACK_DBG("Bandwidth_exhausted");
							ph->second->close();
							hl::http::build_error_code::bad_request_400(conn->rep, "Bandwidth_exhausted");
							conn->write_reply(NULL, true);
							return;
						}	
					}					
				}
				
				if (_busy_ids.find(id) != _busy_ids.end())
				{
					DASH_PLAYBACK_DBG("ID:%1% is in process", id);
					hl::http::build_error_code::bad_request_400(conn->rep, "stream_in_process");
					conn->write_reply(NULL, true);
					return;
				}
				_busy_ids.insert(id);
				ph->second->keep_alive();

				if (type == VIDEO_SEG)
					ph->second->send_video_seg(restart, seg, result, conn, body, HL_STRAND_BIND(&process::on_handler_seg_send, this, std::placeholders::_1, id, conn));
				else if (type == AUDIO_SEG)
					ph->second->send_audio_seg(restart, seg, result, conn, body, HL_STRAND_BIND(&process::on_handler_seg_send, this, std::placeholders::_1, id, conn));
			}
		};

		void get_url(const web::reply_handle_type& handle)
		{
			process::instance().get_url(handle);
		}

		void get_mpd(const boost::shared_ptr<web::api_req_info>& api_req, const web::reply_handle_type& handle, bool is_auth)
		{
			process::instance().get_mpd(api_req, handle, is_auth);
		}

		void get_init_stream(const boost::shared_ptr<web::api_req_info>& api_req, const web::reply_handle_type& handle, stream_type type)
		{
			process::instance().get_init_stream(api_req, handle, type);
		}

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

		void get_seg_stream(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body, stream_type type, bool is_auth)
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
				process::instance().get_seg_stream(result, conn, body, type);
		}
	};

	void register_playback_video_service(bool is_internal, bool is_auth)
	{
		register_request_handler("/API/PlayBack/Dash/video/seg.m4s", HL_STRAND_BIND(playback::get_seg_stream, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, VIDEO_SEG, is_auth), is_internal, 1024 * 1024, true, is_auth);
	}

	void register_playback_audio_service(bool is_internal, bool is_auth)
	{
		register_request_handler("/API/PlayBack/Dash/audio/seg.m4s", HL_STRAND_BIND(playback::get_seg_stream, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, AUDIO_SEG, is_auth), is_internal, 1024 * 1024, true, is_auth);
	}

	void register_playback_service(bool is_internal, bool is_auth)
	{
		/*web::register_api_param param1("/API/PlayBack/Dash/Test", is_internal, 1024 * 1024, false, true);
		param1.is_post = false;
		web::register_api(param1, HL_STRAND_BIND(test::send_index_html, std::placeholders::_1, std::placeholders::_2));

		web::register_api_param param2("/API/PlayBack/Dash/js/dash.all.min.js", is_internal, 1024 * 1024, false, true);
		param2.is_post = false;
		web::register_api(param2, HL_STRAND_BIND(test::send_dash_js, std::placeholders::_2));*/

		web::register_api_param param3("/API/GetDashPlaybackUrl", is_internal, 1024 * 1024, is_auth, true);
		param3.is_post = false;
		web::register_api(param3, HL_STRAND_BIND(playback::get_url, std::placeholders::_2));

		web::register_api_param param4("/API/PlayBack/Dash/stream.mpd", is_internal, 1024 * 1024, is_auth, true);
		param4.is_post = false;
		web::register_api(param4, HL_STRAND_BIND(playback::get_mpd, std::placeholders::_1, std::placeholders::_2, is_auth));

		web::register_api_param param5("/API/PlayBack/Dash/video/init.mp4", is_internal, 1024 * 1024, is_auth, true);
		param5.is_post = false;
		web::register_api(param5, HL_STRAND_BIND(playback::get_init_stream, std::placeholders::_1, std::placeholders::_2, VIDEO_INIT));

		web::register_api_param param7("/API/PlayBack/Dash/audio/init.mp4", is_internal, 1024 * 1024, is_auth, true);
		param7.is_post = false;
		web::register_api(param7, HL_STRAND_BIND(playback::get_init_stream, std::placeholders::_1, std::placeholders::_2, AUDIO_INIT));
	}
}
   