#pragma once

#include <boost/function.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/typeof/typeof.hpp>
#include <boost/make_shared.hpp>
#include <queue>
#include <iostream>
#include <thread>
#include <http_server_custom/rs_http_api/event_service.h>
namespace hl
{
	namespace http_server_custom
	{
		namespace rs_event_service
		{
			void API10EventResponse(const web::reply_handle_type& reply_handle, std::string& api10buf, EventServiceCode_E& ret)
			{
				boost::shared_ptr<hl::http::reply> rep = boost::make_shared<hl::http::reply>();

				if (ret == OK)
					rep->set_content_type("application/json");
				else if (ret == SubscribeIDNotExist)
				{
					api10buf.assign("SubscribeID not exist");
					rep->set_content_type("text/plain");
					rep->set_code(rep->bad_request);
				}
				else if (ret == LastItemIDNotExist)
				{
					api10buf.assign("LastItemID not exist");
					rep->set_content_type("text/plain");
					rep->set_code(rep->bad_request);
				}
				else if (ret == RequestSubscribeIDerror)
				{
					api10buf.assign("Request SubscribeID error");
					rep->set_content_type("text/plain");
					rep->set_code(rep->bad_request);
				}
				else if (ret == AlarmListempty)
				{
					api10buf.assign("AlarmList empty");
					rep->set_content_type("text/plain");
					rep->set_code(rep->bad_request);
				}
				rep->set_content(api10buf.c_str(), api10buf.size());
				reply_handle(rep);
			}


			sub_mtp_info::sub_mtp_info(const char* picbuf, size_t picsize)
			{
				if (picbuf != NULL)
				{
					submtpbuf = boost::make_shared<buf_type>();
					unsigned int  head_len = 0;
					char head[128] = { '\0' };
					char boud[] = "\r\n--boundary\r\n";

					head_len = sprintf(head, "Content-Type: application/json\r\nContent-Length: %zu\r\n\r\n", picsize);
					submtpbuf->reserve(head_len + picsize + sizeof(boud) - 1);
					submtpbuf->insert(submtpbuf->end(), head, head + head_len);
					submtpbuf->insert(submtpbuf->end(), picbuf, picbuf + picsize);
					submtpbuf->insert(submtpbuf->end(), boud, boud + sizeof(boud) - 1);
				}
				else
				{
					submtpbuf = boost::make_shared<buf_type>();
					char heartdata[] = "Content-Type: application/json\r\nContent-Length: 0\r\n\r\n\r\n--boundary\r\n";
					unsigned int  len = sizeof(heartdata);
					submtpbuf->reserve(len);
					submtpbuf->insert(submtpbuf->end(), heartdata, heartdata + len - 1);
				}
			}
			EventPullMsg_handle::EventPullMsg_handle() : heartbeat_timer(get_strand())
			{
				_dead = false;
				_handle = NULL;
				has_data = false;
				httpError = OK;
				MaxQueueSize = 10;
				printf("<%s> [%d] cread EventPullMsg handle\n", __FUNCTION__, __LINE__);
			}
			EventPullMsg_handle::~EventPullMsg_handle()
			{
				printf("<%s> [%d] delete EventPullMsg handle\n", __FUNCTION__, __LINE__);

			}

			void EventPullMsg_handle::close()
			{
				HL_STRAND_ENSURE(&EventPullMsg_handle::close, shared_from_this());

				if (!_dead)
				{
					printf("<%s>:<%d>\n", __FUNCTION__, __LINE__);
					_dead = true;
					_conn->done(false);
					_conn.reset();
					heartbeat_timer.cancel();
					if (_handle)
					{
						Api10_Stop_Event(_handle);
					}

				}
			}


			void EventPullMsg_handle::heartbeat_start_timer()
			{
				heartbeat_timer.expires_from_now(std::chrono::seconds(15));
				heartbeat_timer.async_wait(HL_STRAND_BIND(&EventPullMsg_handle::heartbeat_on_timer, shared_from_this()));
			}

			void EventPullMsg_handle::heartbeat_on_timer()
			{
				if (_dead)
				{
					return;
				}

				if (!has_data)
				{
					boost::shared_ptr<sub_mtp_info> new_sub_mtp_info = boost::make_shared<sub_mtp_info>();
					if (qsub_mtp_info.size() > MaxQueueSize)
					{
						while (!qsub_mtp_info.empty())
							qsub_mtp_info.pop();
					}
					qsub_mtp_info.push(new_sub_mtp_info);
					has_data = true;
					EventPullMsg_sender(true, _conn);
				}
				heartbeat_start_timer();
			}

#include <boost/asio/yield.hpp>

			void EventPullMsg_handle::EventPullMsg_sender(bool write_result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body )
			{
				if (!write_result || _dead)
				{
					printf("<%s>:<%d>\n", __FUNCTION__, __LINE__);
					close();
					return;
				}

				reenter(this)
				{

					_conn = conn;

					/*if (IsAuth() && detail::UserAuthor(_conn) != 1)
					{
						printf("<%s>:<%d>\n", __FUNCTION__, __LINE__);
						close();
						return;
					}*/

					conn->set_data_callback(HL_STRAND_BIND(&EventPullMsg_handle::EventPullMsg_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
					yield conn->auth_result(true, true);

					api10buf.insert(api10buf.end(), body->begin(), body->end());

					conn->set_close_notify(HL_STRAND_BIND(&EventPullMsg_handle::close, shared_from_this()));
					conn->rep->set_header("Authorization-Info", add_nest_head.c_str());
					conn->rep->set_content_length(0, true);
					conn->rep->set_header("Content-Type", "multipart/x-mixed-replace; boundary=boundary");
						
					yield conn->write_reply(HL_STRAND_BIND(&EventPullMsg_handle::EventPullMsg_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
					yield conn->write("--boundary\r\n", strlen("--boundary\r\n"), HL_STRAND_BIND(&EventPullMsg_handle::EventPullMsg_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

					_handle = Api10_Start_Event(api10buf, httpError, std::bind(&EventPullMsg_handle::data_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
					if (httpError != OK)
					{
						if (httpError == OK)
							_conn->rep->set_content_type("application/json");
						else if (httpError == SubscribeIDNotExist)
						{
							api10buf.assign("SubscribeID not exist");
							_conn->rep->set_content_type("text/plain");
							_conn->rep->set_code(_conn->rep->bad_request);
						}
						else if (httpError == LastItemIDNotExist)
						{
							api10buf.assign("LastItemID not exist");
							_conn->rep->set_content_type("text/plain");
							_conn->rep->set_code(_conn->rep->bad_request);
						}
						else if (httpError == RequestSubscribeIDerror)
						{
							api10buf.assign("Request SubscribeID error");
							_conn->rep->set_content_type("text/plain");
							_conn->rep->set_code(_conn->rep->bad_request);
						}
						else if (httpError == AlarmListempty)
						{
							api10buf.assign("AlarmList empty");
							_conn->rep->set_content_type("text/plain");
							_conn->rep->set_code(_conn->rep->bad_request);
						}
						_conn->rep->set_content(api10buf.c_str(), api10buf.size());
						_conn->write_reply(NULL, true);
						close();
						return;
					}
					else if (!_handle)
					{
						printf("<%s>:<%d>\n", __FUNCTION__, __LINE__);
						close();
						return;
					}

					heartbeat_start_timer();
					while (1)
					{
						if (qsub_mtp_info.empty())
						{
							yield has_data = false;
							continue;
						}

						spsub_mtp_info = qsub_mtp_info.front();
						qsub_mtp_info.pop();
						yield conn->write((char*)spsub_mtp_info->submtpbuf->data(), spsub_mtp_info->submtpbuf->size(), HL_STRAND_BIND(&EventPullMsg_handle::EventPullMsg_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
					}

				}
			}

			void EventPullMsg_handle::data_cb(std::string& data, size_t size)
			{
				if (data.empty())
					return;

				boost::shared_ptr<sub_mtp_info> new_sub_mtp_info = boost::make_shared<sub_mtp_info>(data.c_str(), size);
				data_cb_internal(new_sub_mtp_info);
			}


			void EventPullMsg_handle::data_cb_internal(boost::shared_ptr<sub_mtp_info> new_sub_mtp_info)
			{
				HL_STRAND_ENSURE(&EventPullMsg_handle::data_cb_internal, shared_from_this(), new_sub_mtp_info);
				if (_dead)
				{
					printf("<%s>:<%d>\n", __FUNCTION__, __LINE__);
					close();
					return;
				}

				if (qsub_mtp_info.size() > MaxQueueSize)
				{
					while (!qsub_mtp_info.empty())
						qsub_mtp_info.pop();
				}

				qsub_mtp_info.push(new_sub_mtp_info);

				if (!has_data)
				{
					has_data = true;
					EventPullMsg_sender(true, _conn);

				}
			}

			void API10Handle(const boost::shared_ptr<web::api_req_info>& api_req, const web::reply_handle_type& reply_handle)
			{
				//if (IsAuth() && detail::UserAuthor(conn) != 1)
				//	return;

				EventServiceCode_E ret;
				const char* pbuf = (char*)api_req->body.data();
				std::string api10buf = std::string(pbuf, api_req->body.size());
				if (NULL != strstr(api_req->req.path().c_str(), "GetSupportAlarms"))
					ret = Api10Hander_Intf(api10buf, E_GetSupportAlarms);
				else if (NULL != strstr(api_req->req.path().c_str(), "Subscribe"))
					ret = Api10Hander_Intf(api10buf, E_Subscribe);
				else if (NULL != strstr(api_req->req.path().c_str(), "Unsubscribe"))
					ret = Api10Hander_Intf(api10buf, E_Unsubscribe);

				API10EventResponse(reply_handle, api10buf, ret);
			}

			void GetAlarmMessages_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				boost::shared_ptr<EventPullMsg_handle> ap = boost::make_shared<EventPullMsg_handle>();
				ap->EventPullMsg_sender(result, conn, body);
			}
		}

		void register_Api10_event_service(bool is_internal)
		{
			std::cout << "[" << __FILE__ << "] " << "welcome to use event_service library !!!" << std::endl;

			web::register_api_param param1("/API10/GetSupportAlarms", is_internal, 1024 * 1024, false, true);
			web::register_api(param1, HL_STRAND_BIND(rs_event_service::API10Handle, std::placeholders::_1, std::placeholders::_2));

			web::register_api_param param2("/API10/Subscribe", is_internal, 1024 * 1024, false, true);
			web::register_api(param2, HL_STRAND_BIND(rs_event_service::API10Handle, std::placeholders::_1, std::placeholders::_2));

			web::register_api_param param3("/API10/Unsubscribe", is_internal, 1024 * 1024, false, true);
			web::register_api(param3, HL_STRAND_BIND(rs_event_service::API10Handle, std::placeholders::_1, std::placeholders::_2));

			register_request_handler("/API10/GetAlarmMessages", HL_STRAND_BIND(rs_event_service::GetAlarmMessages_handler, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), is_internal, 1024);
		}
	}
}
