#pragma once


#include <boost/make_shared.hpp>
#include <boost/uuid/uuid_generators.hpp>
#include <boost/uuid/uuid_io.hpp>
#include <map>
#include <hl/uuid_generator.h>
#include <web/common/digest_server.h>
#include <rs_common/RSFrame.h>
#include <http_server_custom/mjpeg_screen/mjpeg_screen.h>
namespace hl
{
	namespace mjpeg_screen
	{
		//void stop_pictrue();
		//void get_pictrue(void* p, const get_callback& cb);
		

		/*inline hl::mutex& my_mutex()
		{
			static hl::mutex s_mutex;
			return s_mutex;
		}

		inline std::list<struct async_mjpeg*>& g_list()
		{
			static std::list<struct async_mjpeg*> g_list;
			return g_list;
		}*/

		async_mjpeg_mng::async_mjpeg_mng() : _max_count(0), _now_count(0)
		{

		}

		void async_mjpeg_mng::set_max_count(unsigned int max_count)
		{
			_mutex.lock();
			_max_count = max_count;
			_mutex.unlock();
		}

		bool async_mjpeg_mng::login()
		{
			_mutex.lock();
			if (_now_count >= _max_count)
			{
				_mutex.unlock();
				return false;
			}
				
			++_now_count;
			_mutex.unlock();
			return true;
		}

		void async_mjpeg_mng::logout()
		{
			_mutex.lock();
			if (_now_count > 0)
				--_now_count;
			_mutex.unlock();
		}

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

		sub_mtp_info::sub_mtp_info(const char* picbuf, size_t picsize)
		{
			submtpbuf = boost::make_shared<buf_type>();
			unsigned int  head_len = 0;
			char head[128] = { '\0' };
			const char boud[] = "--boundary\r\n";

			head_len = sprintf(head, "Content-Type: image/jpeg\r\nContent-Length: %zu\r\n\r\n", picsize);
			submtpbuf->reserve(head_len + picsize + sizeof(boud) - 1);
			submtpbuf->insert(submtpbuf->end(), head, head + head_len);
			submtpbuf->insert(submtpbuf->end(), picbuf, picbuf + picsize);
			submtpbuf->insert(submtpbuf->end(), boud, boud + sizeof(boud) - 1);
		}

	
		async_mjpeg::async_mjpeg()
		{
			_dead = false;
			_handle = NULL;
			_quality = 0;
			_fps = 0;
			_channel = 0;
			_type = 0;
			_is_login = false;

			//printf("<%s> [%d] cread async_mjpeg handle\n", __FUNCTION__, __LINE__);
		}
		async_mjpeg::~async_mjpeg()
		{
			//printf("<%s> [%d] delete async_mjpeg handle\n", __FUNCTION__, __LINE__);
		}

		void async_mjpeg::close()
		{
			HL_STRAND_ENSURE(&async_mjpeg::close, shared_from_this());

			if (!_dead)
			{
				_dead = true;

				if (_is_login)
				{
					printf("<%s> [%d] async_mjpeg logout ok, _channel = %d, _type = %d\n", __FUNCTION__, __LINE__, _channel, _type);
					async_mjpeg_mng::_().logout();
				}

				_ar.stop();
				_conn->done(false);
			}
		}

		bool async_mjpeg::pares(char* src, unsigned int& dst, const char* field)
		{
			char* p = strstr(src, field);
			if (!p) return false;

			p += strlen(field);
			char param[32] = { '\0' };
			for (unsigned int i = 0; i < sizeof(param); i++)
			{
				char* tp = p + i;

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

		bool async_mjpeg::get_video_para(const hl::http::server::connection_ptr& conn)
		{
			//conn->req.content.push_back('\0');
			//conn->req.dump();
			std::cout << conn->req.query() << std::endl;
			char* p = (char*)conn->req.query().c_str();
			if (p == NULL)
			{
				std::cout << __FUNCTION__ << ":" << __LINE__ << "illegal param !!!!" << std::endl;
				return false;
			}

			if (!pares(p, _channel, "channel="))  return false;
			if (!pares(p, _type, "type="))     return false;
			if (!pares(p, _quality, "quality="))  return false;
			if (!pares(p, _fps, "fps="))     return false;
			return true;
		}

		bool async_mjpeg::redirect(const hl::http::server::connection_ptr& conn)
		{
			//std::cout << "---" <<conn->req.uri << std::endl;
			//std::cout << "---" <<conn->req.query << std::endl;

			if (conn->req.query() == "")
				return false;

			if (strstr(conn->req.query().c_str(), "@"))
				return true;

			conn->rep->set_code(conn->rep->found);// = conn->rep.moved_temporarily;
			std::string new_url;
			new_url.append(conn->req.path()).append("?").append(conn->req.query()).append("@").append(hl::uuid_generator::gen());
			conn->rep->set_header("Location", new_url.c_str());
			conn->write_reply();
			return false;
		}

		void async_mjpeg::readjson()
		{
			hl::json::document doc;
			static unsigned long long preggsuid;
			preggsuid++;
			boost::format f("MJPEG_reader_ch%1%_%2%");
			f % _channel % preggsuid;
			doc.AddMember("type", "av", doc.GetAllocator());
			rapidjson::Value object_node_id(rapidjson::kObjectType);
			object_node_id.AddMember("channel", _channel, doc.GetAllocator());
			object_node_id.AddMember("type", _type, doc.GetAllocator());
			doc.AddMember("id", object_node_id, doc.GetAllocator());

			std::string reader = f.str();
			rapidjson::Value object_node_info(rapidjson::kObjectType);
			object_node_info.AddMember("reader", reader, doc.GetAllocator());
			object_node_info.AddMember("is_before_iframe", false, doc.GetAllocator());
			doc.AddMember("info", object_node_info, doc.GetAllocator());
			_ar.start(doc);
		}

		void async_mjpeg::go(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body )
		{
			HL_STRAND_ENSURE(&async_mjpeg::go, shared_from_this(), result, conn, body);
			mjpeg_service_sender(result, conn, body);
		}

#include <boost/asio/yield.hpp>

		void async_mjpeg::mjpeg_service_sender(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
		{
			if (!result || _dead)
			{
				close();
				return;
			}

			reenter(this)
			{
				_conn = conn;

				if (!redirect(conn))
				{
					return;
				}

				if (!digest_auth(conn, _add_nest_head))
				{
					return;
				}

				_is_default_param = !get_video_para(conn);
				std::cout << __FUNCTION__ << ":" << __LINE__ << "channel=" << _channel
					<< "type=" << _type
					<< "quality=" << _quality
					<< "fps=" << _fps << std::endl;

				conn->set_data_callback(HL_STRAND_BIND(&async_mjpeg::mjpeg_service_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
				yield conn->auth_result(true, true);

				_type = 1;
				if (!start_pictrue(_channel, _type, _quality, _fps, _is_default_param))
				{
					printf("<%s> [%d] async_mjpeg start_pictrue fail, _channel = %d, _type = %d\n", __FUNCTION__, __LINE__, _channel, _type);
					close();
					return;
				}

				if (!async_mjpeg_mng::_().login())
				{
					printf("<%s> [%d] async_mjpeg max login count, _channel = %d, _type = %d\n", __FUNCTION__, __LINE__, _channel, _type);
					conn->rep->set_code(conn->rep->ok);
					conn->rep->set_content_type("text/plain");
					conn->rep->set_content("Sorry! The number of connections exceeds the maximum limit!", sizeof("Sorry! The number of connections exceeds the maximum limit!") - 1);
					yield conn->write_reply(HL_STRAND_BIND(&async_mjpeg::mjpeg_service_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), true);
					close();
					return;
				}

				_is_login = true;
				printf("<%s> [%d] async_mjpeg login ok, _channel = %d, _type = %d\n", __FUNCTION__, __LINE__, _channel, _type);

				conn->set_close_notify(HL_STRAND_BIND(&async_mjpeg::close, shared_from_this()));
				conn->rep->set_header("Authorization-Info", _add_nest_head.c_str());
				conn->rep->set_header("Content-Type", "multipart/x-mixed-replace; boundary=boundary");
				conn->rep->set_content_length(0, true);

				yield conn->write_reply(HL_STRAND_BIND(&async_mjpeg::mjpeg_service_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
				yield conn->write("--boundary\r\n", strlen("--boundary\r\n"), HL_STRAND_BIND(&async_mjpeg::mjpeg_service_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));


				conn->start();

				readjson();
				while (1)
				{
					yield _ar.read(std::bind(&async_mjpeg::on_ipc_internal, shared_from_this(), std::placeholders::_1));
					yield conn->write((const char*)_sub_mtp_info.submtpbuf->data(), _sub_mtp_info.submtpbuf->size(), HL_STRAND_BIND(&async_mjpeg::mjpeg_service_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
				}
			}
		}
#include <boost/asio/unyield.hpp>

		/*void on_ipc_internal(const sub_mtp_info& new_sub_mtp_info)
		{
			HL_STRAND_ENSURE(&async_mjpeg::on_ipc_internal, shared_from_this(), new_sub_mtp_info);

			if (_dead)
				return;
			_sub_mtp_info = new_sub_mtp_info;
			mjpeg_service_sender(true, _conn);

		}*/
			
		void async_mjpeg::on_ipc_internal(const rs_buffer::weak_buffer& wb)
		{
			HL_STRAND_ENSURE(&async_mjpeg::on_ipc_internal, shared_from_this(), wb);
			if (_dead)
				return;

			rs_buffer::shared_buffer sb = wb;
			if (sb.data() == NULL || sb.size() == 0)
			{
				printf("<%s> [%d] on_ipc_cb fail, _channel = %d, _type = %d\n", __FUNCTION__, __LINE__, _channel, _type);
				close();
				return;
			}

			RSFrameHead* p = (RSFrameHead*)(unsigned char*)sb.data();
			if (p && p->FrameType == RSAFrame)
			{
				_ar.read(std::bind(&async_mjpeg::on_ipc_internal, shared_from_this(), std::placeholders::_1));
				return;
			}

			sub_mtp_info info((char*)(p + 1), p->FrameSize);
			_sub_mtp_info = info;
			mjpeg_service_sender(true, _conn);
		}

		void mjpeg_service_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
		{
			boost::make_shared<async_mjpeg>()->mjpeg_service_sender(result, conn, body);
		}

		//inline void close(async_mjpeg* p)
		//{
		//	p->close();
		//}

		//inline void stop_internal()
		//{
		//	my_mutex().lock();
		//	std::list<async_mjpeg* > list = g_list();
		//	my_mutex().unlock();

		//	for (auto && l :list)
		//	{
		//		l->close();
		//	}
		//}

		//inline void stop()
		//{
		//	HL_STRAND_BIND(stop_internal)();
		//}
	}

	//URL : http://ip:port/mjpeg?channel=0&type=0&quality=0&fps=10
	void register_mjpeg_screen_service(bool is_internal, unsigned int max_login)
	{
		std::cout << "[" << __FILE__ << "]" << "welcome to use mjpeg screen library!!!" << std::endl;
		hl::mjpeg_screen::async_mjpeg_mng::_().set_max_count(max_login);
		register_request_handler("/mjpeg", HL_STRAND_BIND(mjpeg_screen::mjpeg_service_handler, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), is_internal, 1024 * 10, true, true);
	}
}
