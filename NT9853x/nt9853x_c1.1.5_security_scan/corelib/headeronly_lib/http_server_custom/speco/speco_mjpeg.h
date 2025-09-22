#pragma once
#include <rs_buffer/rs_buffer.h>
#include <rs_common/RSFrame.h>

#include <boost/asio.hpp>
#include <boost/enable_shared_from_this.hpp>
#include <boost/spirit/include/classic_core.hpp>
#include <boost/spirit/include/classic.hpp>
#include <boost/typeof/typeof.hpp>

#include <hl/http/server.h>
#include <web/common/digest_server.h>

#include <time.h>

namespace hl
{
	namespace http_server_custom
	{
		namespace speco
		{
			bool mjpeg_request(unsigned int stream_type);
			void close_mjpeg();
		}

		namespace detail
		{
			using namespace boost::spirit::classic;

			struct speco_async_mjpeg : public hl::strand::cpu, public boost::asio::coroutine, public boost::enable_shared_from_this<speco_async_mjpeg>
			{
			private:
				bool _dead;
				unsigned int _stream_type;
				hl::http::server::connection_ptr _conn;

				rs_buffer::asyn_read _ar;
				rs_buffer::shared_buffer _sb;

				char _sub_head[256];
				unsigned int _sub_head_len;

				void init_get_buffer()
				{
					hl::json::document doc;
					doc.AddMember("type", "av", doc.GetAllocator());
					rapidjson::Value object_node_id(rapidjson::kObjectType);
					object_node_id.AddMember("channel", 0, doc.GetAllocator());
					object_node_id.AddMember("type", _stream_type, doc.GetAllocator());
					doc.AddMember("id", object_node_id, doc.GetAllocator());

					rapidjson::Value object_node_info(rapidjson::kObjectType);

					static unsigned int n = 0;
					char reader[256];
					sprintf(reader, "speco_mjpeg_0_%u_%u", _stream_type, n++);
					std::string s(reader);

					object_node_info.AddMember("reader", s, doc.GetAllocator());
					object_node_info.AddMember("is_before_iframe", false, doc.GetAllocator());
					doc.AddMember("info", object_node_info, doc.GetAllocator());
					_ar.start(doc);
				}

				void read_callback(const rs_buffer::weak_buffer& wb)
				{
					read_callback_internal(wb);
				}

				void read_callback_internal(const rs_buffer::weak_buffer& wb)
				{
					if (_dead)
						return;

					_sb = wb;
					mjpeg_service_sender(true, _conn, hl::http::server::message_type());
				}

			public:
				speco_async_mjpeg()
				{
					printf("<%s> [%d] create speco_async_mjpeg handle\n", __FUNCTION__, __LINE__);
					_dead = false;
				}

				~speco_async_mjpeg()
				{
					printf("<%s> [%d] delete speco_async_mjpeg handle\n", __FUNCTION__, __LINE__);
				}

				void close()
				{
					if (!_dead)
					{
						_dead = true;
						_conn->done(false);
						_conn.reset();
						speco::close_mjpeg();
						_ar.stop();
					}
				}

				bool check()
				{
					const char* p = strstr(_conn->req.query().c_str(), "?channel=");
					parse_info<> info;
					if (!p)
						return false;

					info = parse(p + sizeof("?channel=") - 1, uint_p[assign_a(_stream_type)]);

					if (!info.full || !speco::mjpeg_request(_stream_type))
						return false;

					return true;
				}

				void go(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
				{
					HL_STRAND_ENSURE(&speco_async_mjpeg::go, shared_from_this(), result, conn, body);
					mjpeg_service_sender(result, conn, body);
				}

#include <boost/asio/yield.hpp>
				void mjpeg_service_sender(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
				{
					if (_dead || !result)
					{
						close();
						return;
					}

					reenter(this)
					{
						_conn = conn;

						printf("<%s> [%d] client request uri %s%s\n", __FUNCTION__, __LINE__, conn->req.path().c_str(), conn->req.query().c_str());

						if (!check())
						{
							conn->rep->set_code(conn->rep->forbidden);
							yield conn->write_reply(HL_STRAND_BIND(&speco_async_mjpeg::mjpeg_service_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
							close();
							return;
						}

						conn->set_close_notify(HL_STRAND_BIND(&speco_async_mjpeg::close, shared_from_this()));
						conn->rep->set_content_length(0, true);
						conn->rep->set_header("Content-Type", "multipart/x-mixed-replace; boundary=myboundary");
						
						yield conn->write_reply(HL_STRAND_BIND(&speco_async_mjpeg::mjpeg_service_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
						yield conn->write("--myboundary\r\n", strlen("--myboundary\r\n"), HL_STRAND_BIND(&speco_async_mjpeg::mjpeg_service_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
						init_get_buffer();

						while (1)
						{
							yield _ar.read(std::bind(&speco_async_mjpeg::read_callback, shared_from_this(), std::placeholders::_1));
							if (!_sb.data())
								continue;

							{
								RSFrameHead* fh = (RSFrameHead*)_sb.data();
								_sub_head_len = sprintf(_sub_head, "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n", fh->FrameSize);
							}

							yield conn->write(_sub_head, _sub_head_len, HL_STRAND_BIND(&speco_async_mjpeg::mjpeg_service_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
							yield conn->write((char*)_sb.data() + sizeof(RSFrameHead), ((RSFrameHead*)_sb.data())->FrameSize, HL_STRAND_BIND(&speco_async_mjpeg::mjpeg_service_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
							yield conn->write("--myboundary\r\n", strlen("--myboundary\r\n"), HL_STRAND_BIND(&speco_async_mjpeg::mjpeg_service_sender, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
						}
					}
				}
#include <boost/asio/unyield.hpp>
			};

			inline void speco_mjpeg_service_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
			{
				boost::make_shared<speco_async_mjpeg>()->go(result, conn, body);
			}
		}

		//URL : http://ip:port/cgi-bin/mjpg/video.cgi?channel=1
		inline void register_speco_mjpeg_service(bool is_internal)
		{
			std::cout << "[" << __FILE__ << "]" << "welcome to use speco_mjpeg library!!!" << std::endl;
			register_request_handler("/cgi-bin/mjpg/video.cgi", HL_STRAND_BIND(detail::speco_mjpeg_service_handler, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), is_internal, 1024 * 10);
		}
	}
}

