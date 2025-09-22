#pragma once
#include <boost/make_shared.hpp>
#include <boost/format.hpp>
#include <string.h>
#include <web/common/digest_server.h>
#include <http_server_custom/remote_desktop/remote_desktop.h>
namespace hl
{
	namespace http_server_custom
	{
		namespace remote_desktop
		{
			bool digest_auth(const hl::http::server::connection_ptr& conn, std::string &s)
			{
				bool is_invok_auth2 = false;
				user_auth::auth_result_2 ar2 = digest_server::authenticate(conn->req.get_header_value("authorization"), s, conn->req.method(), conn->remote_ip(), is_invok_auth2, parse_details::rfc2617, parse_details::protocol::http);
				if (ar2.result != user_auth::RES_OK)
				{
					if (is_invok_auth2)
						conn->rep->set_code(conn->rep->bad_request);
					else
					{
						conn->rep->set_code(conn->rep->unauthorized);
						conn->rep->set_header("WWW-Authenticate", s.c_str());
					}
					
					conn->write_reply(NULL, false);
					return false;
				}

				return true;
			}

		

			sub_mtp_info::sub_mtp_info(const char* picbuf, size_t picsize, HTTP_VIDEO_ENCODE_TYPE_E g_type, bool is_iframe) : is_iframe(is_iframe)
			{
				submtpbuf = boost::make_shared<buf_type>();
				char head[128] = { 0 };
				unsigned int  head_len = 0;
				char boud[] = "--boundary\r\n";
				switch (g_type)
				{
				case http_encode_picture:
				{
					head_len = sprintf(head, "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n", (unsigned int)picsize);
					break;
				}
				case http_encode_video:
				{
					head_len = sprintf(head, "Content-Type: application/octet-stream\r\nContent-Length: %u\r\n\r\n", (unsigned int)picsize);
					break;
				}
				}

				submtpbuf->resize(head_len + picsize + sizeof(boud) - 1);
				memcpy(&submtpbuf->front(), head, head_len);
				memcpy(&submtpbuf->front() + head_len, picbuf, picsize);
				memcpy(&submtpbuf->front() + head_len + picsize, boud, sizeof(boud) - 1);
			}



			preview_handle::preview_handle()
			{
				_need_iframe = true;
				start_key = -1;
				_dead = false;
				has_data = true;
				_qualitylevel = 1;
				_fps = 10;
				_type = http_encode_picture;
				_q_max_size = 1;
				printf("<%s> [%d] cread preview handle\n", __FUNCTION__, __LINE__);
			}
			preview_handle::~preview_handle()
			{
				printf("<%s> [%d] delete preview handle\n", __FUNCTION__, __LINE__);
			}

			void preview_handle::close()
			{
				HL_STRAND_ENSURE(&preview_handle::close, shared_from_this());

				if (!_dead)
				{
					_dead = true;
					_conn->done(false);
					_conn.reset();
					_type = http_encode_picture;
					if (start_key != -1)
						StopRemoteDesktop(start_key);

					if (g_pic_user_parm::instance().pic_user_parm != NULL && g_pic_user_parm::instance().pic_user_parm->get() == this)
					{
						delete g_pic_user_parm::instance().pic_user_parm;
						g_pic_user_parm::instance().pic_user_parm = NULL;
					}
				}
			}

			void preview_handle::get_video_para(const hl::http::server::message_type& msg)
			{
				std::vector<char> tmp_msg;
				tmp_msg.insert(tmp_msg.end(), msg->begin(), msg->end());
				tmp_msg.push_back('\0');

				const char* body = tmp_msg.data();
				if (*body != '\0')
				{
					printf("<%s> [%d] http body %s\n", __FUNCTION__, __LINE__, body);
					int qualitylevel = -1;
					int fps = -1;
					int type = 0;
					sscanf(body, "%*[^0-9]%i%*[^0-9]%i%*[^0-9]%i", &type, &fps, &qualitylevel);
					if (type != 0 && type != 3)
					{
						type = 0;
					}

					_type = (HTTP_VIDEO_ENCODE_TYPE_E)type;

					if (qualitylevel >= 0 && fps > 0)
					{
						_qualitylevel = qualitylevel;
						_fps = fps;

						if (type == http_encode_video)
							_q_max_size = 10;
						else
							_q_max_size = 1;
					}
					printf("<%s> [%d] _qualitylevel : %d, _fps : %d, type = %d\n", __FUNCTION__, __LINE__, _qualitylevel, _fps, _type);
				}
			}

			void preview_handle::go(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				HL_STRAND_ENSURE(&preview_handle::go, shared_from_this(), result, conn, body);
				preview_sender(result, conn, body);
			}

#include <boost/asio/yield.hpp>

			void preview_handle::preview_sender(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				if (!result || _dead)
				{
					close();
					return;
				}

				reenter(this)
				{
					if (g_pic_user_parm::instance().pic_user_parm != NULL)
					{
						conn->rep->set_code(conn->rep->service_unavailable);
						conn->write_reply(NULL, true);
						return;
					}

					if (!digest_auth(conn, add_nest_head))
						return;

					_conn = conn;

					conn->set_data_callback(HL_STRAND_BIND(&preview_handle::preview_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
					yield conn->auth_result(true, true);

					get_video_para(body);
					g_pic_user_parm::instance().pic_user_parm = new boost::shared_ptr<preview_handle>(shared_from_this());
					{
						HTTP_START_RETURN_VALUE_E ret = StartRemoteDesktop(_type, _qualitylevel, _fps, on_pic_cb, g_pic_user_parm::instance().pic_user_parm, start_key);

						if (ret != http_ret_ok)
						{
							if (ret == http_ret_busy)
								conn->rep->set_code(conn->rep->service_unavailable);
							else if (ret == http_ret_unsupported_media_type)
								conn->rep->set_code(conn->rep->unsupported_media_type);
							else
								conn->rep->set_code(conn->rep->forbidden);

							conn->write_reply(NULL, true);
							close();
							return;
						}
					}

					_need_iframe = true;
					conn->set_close_notify(HL_STRAND_BIND(&preview_handle::close, shared_from_this()));
					conn->rep->set_header("Authorization-Info", add_nest_head.c_str());
					conn->rep->set_content_length(0, true);
					conn->rep->set_header("Content-Type", "multipart/x-mixed-replace; boundary=boundary");

					yield conn->write_reply(HL_STRAND_BIND(&preview_handle::preview_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
					yield conn->write("--boundary\r\n", strlen("--boundary\r\n"), HL_STRAND_BIND(&preview_handle::preview_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

					while (1)
					{
						if (qsub_mtp_info.empty())
						{
							yield has_data = false;
							continue;
						}

						spsub_mtp_info = qsub_mtp_info.front();
						qsub_mtp_info.pop();

						yield conn->write((char*)spsub_mtp_info->submtpbuf->data(), spsub_mtp_info->submtpbuf->size(), HL_STRAND_BIND(&preview_handle::preview_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
					}
				}
			}
#include <boost/asio/unyield.hpp>

			void preview_handle::on_pic_internal(boost::shared_ptr<sub_mtp_info> new_sub_mtp_info, HTTP_VIDEO_ENCODE_TYPE_E type)
			{
					HL_STRAND_ENSURE(&preview_handle::on_pic_internal, shared_from_this(), new_sub_mtp_info, type);
					
				if (_dead)
				{
					return;
				}

				if (qsub_mtp_info.size() > _q_max_size)
				{
					printf("[%s]<%d> lost frames \n", __func__, __LINE__);
					while (!qsub_mtp_info.empty())
						qsub_mtp_info.pop();
					_need_iframe = true;
				}

				if (_need_iframe)
				{
					if (!new_sub_mtp_info->is_iframe)
						return;
					_need_iframe = false;
				}

				qsub_mtp_info.push(new_sub_mtp_info);

				if (!has_data)
				{
					has_data = true;
					preview_sender(true, _conn, hl::http::server::message_type());
				}
			}

			bool preview_handle::analyze_video_frame(void* pic, bool& is_iframe, HTTP_VIDEO_ENCODE_TYPE_E type)
			{
				// DBG_HTTP_PRINT(0,"type = %d\n", g_type);
				is_iframe = true;

				if (type == http_encode_video)
				{
					RSFrameHead frameHead;
					memcpy(&frameHead, pic, sizeof(RSFrameHead));
					if (frameHead.FrameTag != RSFrameTag)
					{
						printf("<%s>:(%d), frame FrameTag err\n", __FUNCTION__, __LINE__);
						return false;
					}

					if (frameHead.FrameType == RSIFrame)
						is_iframe = true;
					else
						is_iframe = false;
				}

				return true;
			}

			void preview_handle::on_pic_cb(void* pic, int pic_size, int width, int height, void* user_parm)
			{
				if (pic == NULL)
					return;

				boost::shared_ptr<preview_handle> p = *(boost::shared_ptr<preview_handle>*)user_parm;
				bool is_iframe;
				if (!analyze_video_frame(pic, is_iframe, p->_type))
					return;

				boost::shared_ptr<sub_mtp_info> new_sub_mtp_info = boost::make_shared<sub_mtp_info>((const char*)pic, (size_t)pic_size, p->_type, is_iframe);
				p->on_pic_internal(new_sub_mtp_info, p->_type);
			}


			void preview_operator_handler2(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body, const boost::shared_ptr<std::string>& s)
			{
				conn->rep->set_header("Authorization-Info", s->c_str());
				conn->write_reply();

				std::vector<char> buf;
				buf.insert(buf.end(), body->begin(), body->end());
				buf.push_back('\0');
				notify_remote_operator(buf.data());
			}

			void preview_operator_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				boost::shared_ptr<std::string> s = boost::make_shared<std::string>();
				if (!digest_auth(conn, *s))
				{
					return;
				}

				conn->set_data_callback(HL_STRAND_BIND(preview_operator_handler2, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, s));
				conn->auth_result(true, true);
			}

			void preview_service_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				boost::make_shared<preview_handle>()->go(result, conn, body);
			}

			void stop_remote_desktop_ser()
			{
				if (g_pic_user_parm::instance().pic_user_parm != NULL)
					(*(g_pic_user_parm::instance().pic_user_parm))->close();
			}

			void register_service(bool is_internal)
			{
				std::cout << "[" << __FILE__ << "] " << "welcome to use remode_desktop library !!!" << std::endl;
				register_request_handler("/remote_desktop/video", HL_STRAND_BIND(remote_desktop::preview_service_handler, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), is_internal, 1024 * 10, true, true);
				register_request_handler("/remote_desktop/operator", HL_STRAND_BIND(remote_desktop::preview_operator_handler, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), is_internal, 1024 * 10, true, true);
			}
		}
	}
}

