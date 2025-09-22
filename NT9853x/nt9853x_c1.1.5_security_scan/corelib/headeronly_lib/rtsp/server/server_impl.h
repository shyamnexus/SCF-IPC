
#pragma once
#include <boost/asio.hpp>
#include <boost/function.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/make_shared.hpp>
#include <boost/enable_shared_from_this.hpp>
#include <boost/asio/coroutine.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/foreach.hpp>

#include <rtsp/core/common.h>
#include <rtsp/core/msg_parse.h>
#include <boost/container/vector.hpp>
#include <hl/json.h>
#include <hl/acceptor.h>
#include <boost/utility/string_view.hpp>
#include <boost/date_time/posix_time/posix_time.hpp>
#include <rs_buffer/rs_buffer.h>
#include <rs_common/RSFrame.h>
#ifndef _WIN32
#include "securec/securec.h"
#endif
#include <rtsp/server/server.h>
#include <web/common/digest_server.h>
#include <web/common/base64.h>
#include <time.h>
#include <boost/uuid/uuid_generators.hpp>
#include <boost/uuid/uuid_io.hpp>
#include <boost/xpressive/xpressive.hpp>
#include <boost/container/list.hpp>
#include <hl/protocol_adapter.h>
#include <hl/smart_buffer.h>
#include <time.h>
#include <rs_common/rfsframe.h>
#include <boost/static_assert.hpp>
#include <rs_common/net_interface.h>
#include <web/pass_through/pass_through.h>
#include <sys/time.h>
#include <cmath>
#include "usermanage.h"
#include <random>
namespace rtsp
{
	namespace rtsp_server
	{
	inline int find_num_str(const char* srcStr, unsigned int src_size, const char* keyStr, const char* endStr, std::string& result)
	{
		if (srcStr == NULL || keyStr == NULL || endStr == NULL)
		{
			return -1;
		}

		const char* start = NULL, * end = NULL;
		start = strcasestr(srcStr, keyStr);
		if (start != NULL && (unsigned int)(start - srcStr) < src_size)
		{
			start += strlen(keyStr);
			end = strstr(start, endStr);
			if (end && end - start)
			{
				result = std::string(start, end - start);
			}
			else
			{
				return -1;
			}
		}
		else
		{
			return -1;
		}

		return 0;
	}
	
	struct method_code_reason
	{
		static method_code_reason& instance()
		{
			static method_code_reason mcr;
			return mcr;
		}
		int find_method(const std::string& method)
		{
			return _method_set[method];
		}

		std::string& find_reason(int code)
		{
			return _code_reason_set[code];
		}

		void init()
		{
			_method_set["OPTIONS"] = OPTIONS + 1;
			_method_set["DESCRIBE"] = DESCRIBE + 1;
			_method_set["SETUP"] = SETUP + 1;
			_method_set["PLAY"] = PLAY + 1;
			_method_set["PAUSE"] = PAUSE + 1;
			_method_set["TEARDOWN"] = TEARDOWN + 1;
			_method_set["GET_PARAMETER"] = GET_PARAMETER + 1;
			_method_set["SET_PARAMETER"] = SET_PARAMETER + 1;
			_method_set["RECORD"] = RECORD + 1;
			_method_set["REDIRECT"] = REDIRECT + 1;

			_code_reason_set[100] = "Continue";
			_code_reason_set[201] = "Created";
			_code_reason_set[250] = "Low on Storage Space";
			_code_reason_set[300] = "Multiple Choices";
			_code_reason_set[301] = "Moved Permanently";
			_code_reason_set[302] = "Moved Temporarily";
			_code_reason_set[303] = "See Other";
			_code_reason_set[305] = "Use Proxy";
			_code_reason_set[400] = "Bad Request";
			_code_reason_set[401] = "Unauthorized";
			_code_reason_set[403] = "Forbidden";
			_code_reason_set[404] = "Not Found";
			_code_reason_set[405] = "Method Not Allowed";
			_code_reason_set[406] = "Not Acceptable";
			_code_reason_set[407] = "Proxy Authentication Required";
			_code_reason_set[408] = "Request Timeout";
			_code_reason_set[410] = "Gone";
			_code_reason_set[411] = "Length Required";
			_code_reason_set[412] = "Precondition Failed";
			_code_reason_set[413] = "Request Entity Too Large";
			_code_reason_set[414] = "Request-URI Too Long";
			_code_reason_set[415] = "Unsupported Media Type";
			_code_reason_set[453] = "Not Enough Bandwidth";
			_code_reason_set[454] = "Session Not Found";
			_code_reason_set[455] = "Method Not Valid in This State";
			_code_reason_set[456] = "Header Field Not Valid for Resource";
			_code_reason_set[457] = "Invalid Range";
			_code_reason_set[458] = "Parameter Is Read-Only";
			_code_reason_set[459] = "Aggregate Operation Not Allowed";
			_code_reason_set[460] = "Only Aggregate Operation Allowed";
			_code_reason_set[461] = "Unsupported Transport";
			_code_reason_set[462] = "Destination Unreachable";
			_code_reason_set[500] = "Internal Server Error";
			_code_reason_set[501] = "Not Implemented";
			_code_reason_set[502] = "Bad Gateway";
			_code_reason_set[503] = "Service Unavailable";
			_code_reason_set[504] = "Gateway Timeout";
			_code_reason_set[505] = "RTSP Version Not Supported";
			_code_reason_set[551] = "Option not supported";
		}

		method_code_reason()
		{

		}
		~method_code_reason()
		{
		}
	private:
		boost::container::map<std::string, int> _method_set;
		boost::container::map<int, std::string> _code_reason_set;
	};

	class udp_port
	{
		hl::mutex _m;
		unsigned short _port;
		udp_port() :_port(10000)
		{
		}
		~udp_port()
		{

		}

		static udp_port& instance()
		{
			static udp_port rup;
			return rup;
		}
	public:
		static unsigned short add_port()
		{
			hl::mutex::scoped_lock lock(udp_port::instance()._m);
			unsigned short port = udp_port::instance()._port;

			if (port == 12000)
				udp_port::instance()._port = 10000;
			else
				udp_port::instance()._port += 2;
			return port;
		}

		static void renew_port()
		{
			hl::mutex::scoped_lock lock(udp_port::instance()._m);
			if (udp_port::instance()._port > 10000)
				udp_port::instance()._port -= 2;
		}
	};



		inline time_t Dt2Sectime(unsigned int year, unsigned int month, unsigned int day, unsigned int hour, unsigned int minute, unsigned int second)
		{
			struct tm t{};
			memset_s(&t, sizeof(struct tm), 0, sizeof(struct tm));
			t.tm_year = (unsigned short)(year - 1900);
			t.tm_mon = (unsigned char)(month - 1);
			t.tm_mday = (unsigned char)day;
			t.tm_hour = (unsigned char)hour;
			t.tm_min = (unsigned char)minute;
			t.tm_sec = (unsigned char)second;
			return mktime(&t);
		}

		class random_u_type
		{

		    hl::mutex _m;
		    std::mt19937_64 _mt19937_64;
		    boost::uuids::basic_random_generator<std::mt19937_64> _r;

		    random_u_type() : _mt19937_64(time(0)), _r(_mt19937_64)
		    {

		    }

		public:
		    static size_t build_hash_value()
		    {
		        static random_u_type s_instance;
		        hl::mutex::scoped_lock lock(s_instance._m);
		        return  boost::uuids::hash_value(s_instance._r());
		    }
		};
			
		class build_ssrc
		{
			unsigned int _audio_ssrc;
			unsigned int _video_ssrc;
			unsigned int _backchannel_ssrc;
			unsigned int _metadata_ssrc;
			unsigned int _smart_metadata_ssrc;
			build_ssrc() :_audio_ssrc(random_u_type::build_hash_value()), _video_ssrc(random_u_type::build_hash_value())
				, _backchannel_ssrc(random_u_type::build_hash_value()), _metadata_ssrc(random_u_type::build_hash_value()), _smart_metadata_ssrc(random_u_type::build_hash_value())
			{
			}
			static build_ssrc& instance()
			{
				static build_ssrc bs;
				return bs;
			}
		public:
			static unsigned int audio_ssrc(unsigned short& channel)
			{
				return build_ssrc::instance()._audio_ssrc + channel;
			}
			static unsigned int video_ssrc(unsigned short& channel)
			{
				return build_ssrc::instance()._video_ssrc + channel + 128;
			}
			static unsigned int backchannel_ssrc(unsigned short& channel)
			{
				return build_ssrc::instance()._backchannel_ssrc + channel;
			}
			static unsigned int metadata_ssrc(unsigned short& channel)
			{
				return build_ssrc::instance()._metadata_ssrc + channel;
			}
			static unsigned int smart_metadata_ssrc(unsigned short& channel)
			{
				return build_ssrc::instance()._smart_metadata_ssrc + channel;
			}
		};

		struct udp_service : public boost::asio::coroutine, public boost::enable_shared_from_this<udp_service>
		{
			udp_service(const char* ip, unsigned short port, const boost::asio::strand<boost::asio::io_context::executor_type> &ioc) : _rtp_socket(ioc, boost::asio::ip::udp::endpoint(boost::asio::ip::make_address(ip), port)),
				_rtcp_socket(ioc, boost::asio::ip::udp::endpoint(boost::asio::ip::make_address(ip), port + 1)), _dead(false)
			{
				boost::system::error_code ec;
				_rtp_socket.set_option(boost::asio::ip::udp::socket::reuse_address(true), ec);
				_rtcp_socket.set_option(boost::asio::ip::udp::socket::reuse_address(true), ec);
			}
			udp_service(const char* src_ip, unsigned short src_port, const char* dst_ip, unsigned short dst_port,const boost::asio::strand<boost::asio::io_context::executor_type> &ioc) : _rtp_socket(ioc, boost::asio::ip::udp::endpoint(boost::asio::ip::make_address(src_ip), src_port)),
				_rtcp_socket(ioc, boost::asio::ip::udp::endpoint(boost::asio::ip::make_address(src_ip), src_port + 1)), _sender_rtp_endpoint(boost::asio::ip::make_address(dst_ip), dst_port), _sender_rtcp_endpoint(boost::asio::ip::make_address(dst_ip), dst_port + 1), _dead(false)
			{
				boost::system::error_code ec;
				_rtp_socket.set_option(boost::asio::ip::udp::socket::reuse_address(true), ec);
				_rtcp_socket.set_option(boost::asio::ip::udp::socket::reuse_address(true), ec);
			}
			udp_service(const char* src_ip, unsigned short src_port, const char* dst_ip, unsigned short dst_port, const std::string& ttl,const boost::asio::strand<boost::asio::io_context::executor_type> &ioc) : _rtp_socket(ioc, boost::asio::ip::udp::endpoint(boost::asio::ip::make_address(src_ip), src_port)),
				_rtcp_socket(ioc, boost::asio::ip::udp::endpoint(boost::asio::ip::make_address(src_ip), src_port + 1)), _sender_rtp_endpoint(boost::asio::ip::make_address(dst_ip), dst_port), _sender_rtcp_endpoint(boost::asio::ip::make_address(dst_ip), dst_port + 1), _dead(false)
			{
				boost::system::error_code ec;
				_rtp_socket.set_option(boost::asio::ip::udp::socket::reuse_address(true), ec);
				_rtcp_socket.set_option(boost::asio::ip::udp::socket::reuse_address(true), ec);

				boost::asio::ip::unicast::hops option(atoi(ttl.c_str()));
				_rtp_socket.set_option(option, ec);
				_rtcp_socket.set_option(option, ec);
			}
			~udp_service()
			{

			}

			void close()
			{
				// HL_STRAND_ENSURE(&udp_service::close, shared_from_this());
				close_internel();
			}

			template <typename Buffers, typename WriteHandler>
			void async_send_to(const Buffers& buffers, const WriteHandler& handler, bool is_rtp = true)
			{
				// HL_STRAND_INVOKE_SOCKET_OP((&udp_service::async_send_to<Buffers, WriteHandler>), shared_from_this(), buffers, handler, is_rtp);

				if (_dead)
				{
					return;
				}
				if (is_rtp)
					_rtp_socket.async_send_to(buffers, _sender_rtp_endpoint, handler);
				else
					_rtcp_socket.async_send_to(buffers, _sender_rtp_endpoint, handler);
			}

			template <typename Buffers>
			void send_to(const Buffers& buffers, bool is_rtp = true)
			{
				// HL_STRAND_INVOKE_SOCKET_OP((&udp_service::send_to<Buffers>), shared_from_this(), buffers, is_rtp);

				if (_dead)
				{
					return;
				}
				if (is_rtp)
					_rtp_socket.send_to(buffers, _sender_rtp_endpoint);
				else
					_rtcp_socket.send_to(buffers, _sender_rtp_endpoint);
			}
			
			template <typename Buffers, typename SenderEndpoint, typename WriteHandler>
			void async_receive_from(const Buffers& buffers, SenderEndpoint& sender_endpoint, const WriteHandler& handler, bool is_rtp = true)
			{
				// HL_STRAND_INVOKE_SOCKET_OP((&udp_service::async_receive_from<Buffers, SenderEndpoint, WriteHandler>), shared_from_this(), buffers, sender_endpoint, handler, is_rtp);

				if (_dead)
				{
					return;
				}
				if (is_rtp)
					_rtp_socket.async_receive_from(buffers, sender_endpoint, handler);
				else
					_rtcp_socket.async_receive_from(buffers, sender_endpoint, handler);
			}
		private:


			void close_internel()
			{
				if (!_dead)
				{
					_dead = true;
					_rtp_socket.close();
					_rtcp_socket.close();
				}
			}
			boost::asio::ip::udp::socket _rtp_socket;
			boost::asio::ip::udp::socket _rtcp_socket;
			boost::asio::ip::udp::endpoint _sender_rtp_endpoint;
			boost::asio::ip::udp::endpoint _sender_rtcp_endpoint;
			bool _dead;
		};

		struct stream_t
		{
			unsigned short chn{};
			unsigned short stream_type{};
		};

		enum session_state_t
		{
			STATE_INIT = 0,
			STATE_PAUSE,
			STATE_PLAY,
			STATE_STOP,
			STATE_UPDATE_PLAY,
			STATE_PLAY_NOTIFY
		};

		enum transport_t
		{
			TCP = 0,
			UDP,
			HTTP
		};

		enum streamType_t
		{
			rtp_unicast = 0,
			rtp_multicast
		};

		enum rtp_encoder_t
		{
			rtp_video = 0,
			rtp_audio,
			rtp_backchannel,
			rtp_metadata,
			rtp_smart_metadata,
			rtp_encoder_max
		};

		enum timeformatType_t
		{
			smpte_time = 0,
			normal_play_time,
			absolute_time,
			now_time,
			seek_time,
			no_time
		};

		

		struct rtp_header_extension_t
		{
			unsigned short	 exteion_id;
			unsigned short	 length;
			unsigned int ntp_timestamp_sec;
			unsigned int ntp_timestamp_usec;
			unsigned char  mbz:4;
			unsigned char  t:1;
			unsigned char  d:1;
			unsigned char  e:1;
			unsigned char  c:1;
			unsigned char  cseq;
			unsigned short padding;
		};

		struct preview_rtp_header_extension_t
		{
			unsigned short	 exteion_id;
			unsigned short	 length;
			unsigned int ntp_timestamp_sec;
			unsigned int ntp_timestamp_usec;
		};

		struct rtp_t
		{
			bool setup_flag{false};
			unsigned short pt{};
			std::string type;
			unsigned short client_port[2]{}; //rtp, rtcp
			unsigned short server_port[2]{}; //rtp, rtcp
			unsigned short interleaved[2]{};
			unsigned int ssrc{};
			unsigned short seq{};
			unsigned int rtptime{};
			unsigned int marker{};
			unsigned int exthdr_len{};
			boost::shared_ptr<udp_service> rus;
			unsigned char encode_type{};
			unsigned short video_width{};
			unsigned short video_height{};
			unsigned char video_framerate{};
			unsigned int diff{0};
		};

		inline  char* get_next_nalu(char* nalu, unsigned int len, unsigned int& nalu_len, unsigned int &code_len)
		{
			nalu_len = 0;
			code_len = 0;
			for (unsigned int i = 0; i < len - 3 && len > 3; i++)
			{
				if (nalu[i] == 0 && nalu[i + 1] == 0)
				{
					if(nalu[i + 2] == 0 && nalu[i + 3] == 1)
					{
						code_len = 4;
						nalu_len = i;
						return nalu + i;
					}
					else if(nalu[i + 2] == 1)
					{
						code_len = 3;
						nalu_len = i;
						return nalu + i;
					}
				}
			}
			return NULL;
		}

		typedef hl::strand::callback<void()> play_cb_type;
        typedef hl::strand::callback<void(const unsigned long long&)> timer_cb_type;
		struct send_frame_time_t
		{
		    unsigned long long start_frame_t{0};
		    unsigned long long cur_frame_t{0};
		    unsigned long long frame_interval_t{0};
		    unsigned long long start_play_t{0};
		    unsigned long long cur_play_t{0};
		    unsigned long long play_interval_t{0};
		};

		struct jpeg_frame_handler
		{
			//boost::string_view lqt;
			//boost::string_view cqt;

			std::vector<boost::string_view> qt_info;
			
			boost::string_view sos;

			unsigned short dri{0};

			void parse(const char* nal, unsigned int size) //rfc2435
			{
				qt_info.clear();
				sos = boost::string_view();
				dri = 0;
				//unsigned int len = 0;
				for ( unsigned int i = 0; i < size; i++)
				{
					
					if (size - i > 4 && nal[i] == 0xff && nal[i+1] == 0xdb)  //rfc2435 MakeQuantHeader
					{
					
					   	//*p++ = 0xff;      		size 69
				         //*p++ = 0xdb;            /* DQT */  		
				         
				        // *p++ = 0;               /* length msb */
				         //*p++ = 67;              /* length lsb */   
				        // *p++ = tableNo;
				        // memcpy(p, qt, 64);
						i += 2;
						unsigned int len = nal[i++] << 8;
						len |= nal[i];
						len -= 2; // 
						i++;
						if(size - i < len)
							continue;
						
						for(unsigned int j = 0; j < len / (server::q_table_length + 1) && qt_info.size() < 2; j++)
						{
							i++;
							qt_info.emplace_back(nal + i, server::q_table_length);
							if(j + 1 == len / (server::q_table_length + 1))
								i += server::q_table_length - 1;
							else
								i += server::q_table_length;
						}	
					}	

					if (size - i > 5 && nal[i] == 0xff && nal[i+1] == 0xdd && nal[i+2] == 0 && nal[i+3] == 4) //rfc2435 MakeDRIHeader
					{
					 	//*p++ = 0xff;
				        // *p++ = 0xdd;            /* DRI */
				        
				         // *p++ = 0x0;             /* length msb */
				         // *p++ = 4;               /* length lsb */
				        // *p++ = dri >> 8;        /* dri msb */
				        //  *p++ = dri & 0xff;      /* dri lsb */
			
						i += 4; 
						dri = nal[i++] << 8; 	
						dri |= nal[i]; 	
					}	

					if (size - i > 13 && nal[i] == 0xff && nal[i+1] == 0xda && nal[i+2] == 0 && nal[i+3] == 12) //rfc2435 MakeHeaders
					{
					 	//*p++ = 0xff;
				       // *p++ = 0xda;            /* SOS */
				       // *p++ = 0;               /* length msb */
				       // *p++ = 12;              /* length lsb */
			
						sos = boost::string_view(nal + i + 14,  size - (i + 14));
					//	RTSP_SERVER_DBG("jpeg size=%u sossize=%u\n", size, size - (i + 14));
						break;
					}
				}
				
			}

		};
			
		struct playback_info_t
		{
			play_cb_type play_cb;
			RfsFrameInterface *rfi;
			RfsFrameInterface::FrameS frame;
			timeformatType_t timeformat;
			time_t timediff;
	
			time_t start_time;
			time_t end_time;

			bool rate_control;
			bool immediate;
			float scale;
			float speed;
			
			double ntp_start_time;
			double ntp_end_time;
			
			bool is_play;
			unsigned int cseq;
			float speed_control_value;
			send_frame_time_t time_control[rtp_encoder_max];

			unsigned char c;
			unsigned char d;
			unsigned char e;
			unsigned char t;
			bool is_reverse;
			
			rtp_header_extension_t rhe;
			bool is_control_complete{true};
			bool is_send_complete{true};
			unsigned int recordtype;

			unsigned long long now_frame_time;
            bool record_download;
            timer_cb_type tct;
			server::announce_cb_type announce_cb;
			unsigned int bandwidth{0};
			bool is_local_time{ false };
		};

		
		struct multicast_t
		{
			unsigned int ttl;
			boost::asio::ip::udp::endpoint endpoint[rtp_encoder_max];
		};


		struct init_buffer
		{
			boost::shared_ptr<rs_buffer::asyn_read> _ar;
			init_buffer()
			{

			}

			~init_buffer()
			{
			}

			bool init(const std::string& ip, const unsigned short& port, const stream_t& s_t, bool is_metadata = false)
			{
				if (ip.empty() || port == 0)
					return false;

				if (s_t.chn != 0)
				{
					hl::json::document doc;
					hl::json::Value strValue;
					std::string  reader_name = boost::str(boost::format("rtsp_%1%_%2%_ch%3%_%4%") % ip % port % s_t.chn % s_t.stream_type);
					_ar = boost::make_shared<rs_buffer::asyn_read>();
					doc.AddMember("type", "av", doc.GetAllocator());
					rapidjson::Value object_node_id(rapidjson::kObjectType);
					object_node_id.AddMember("channel", s_t.chn - 1, doc.GetAllocator());
					object_node_id.AddMember("type", s_t.stream_type, doc.GetAllocator());
					doc.AddMember("id", object_node_id, doc.GetAllocator());
					rapidjson::Value object_node_info(rapidjson::kObjectType);
					object_node_info.AddMember("reader", strValue.SetString(rapidjson::StringRef(reader_name)), doc.GetAllocator());
					doc.AddMember("info", object_node_info, doc.GetAllocator());
					if (!_ar->start(doc))
					{
						return false;
					}
				}
				else
				{
					hl::json::document doc;
					hl::json::Value strValue;
					std::string  reader_name = boost::str(boost::format("rtsp_dev_%1%_%2%_ch%3%_%4%") % ip % port % s_t.chn % s_t.stream_type);
					_ar = boost::make_shared<rs_buffer::asyn_read>();
					doc.AddMember("type", "dualtalk", doc.GetAllocator());
					rapidjson::Value object_node(rapidjson::kObjectType);
					object_node.AddMember("talkType", "dev", doc.GetAllocator());
					object_node.AddMember("channel", 0, doc.GetAllocator());
					doc.AddMember("id", object_node, doc.GetAllocator());
					rapidjson::Value object_node_info(rapidjson::kObjectType);
					object_node_info.AddMember("reader", strValue.SetString(rapidjson::StringRef(reader_name)), doc.GetAllocator());
					doc.AddMember("info", object_node_info, doc.GetAllocator());
					if (!_ar->start(doc))
					{
						return false;
					}
				}
				return true;
			}
		};

		typedef hl::strand::callback<void(RfsFrameInterface::SearchInfo&, unsigned int&, float&, const timeformatType_t&)> renew_cb_type;
		struct session_info_t
		{
			std::vector<std::string> authenticate;
			method_type method;
			stream_t s_t{};
			std::string local_ip;
			unsigned short local_port{};
			std::string remote_ip;
			unsigned short remote_port{};
			unsigned int cseq{};
			unsigned int notify_cseq{};
			rtp_encoder_t now_encoder;
			transport_t transport{};
			std::string session_id;
			unsigned int session_timout{60};//60 s
			session_state_t state_t{};
			streamType_t stream_type{};
			rtp_t st[rtp_encoder_max]{};
			renew_cb_type renew_cb{ nullptr };
			server::close_cb_type close_cb{ nullptr };
			hl::expiration::expired_notify_t web_notify_cb{ nullptr };
			boost::shared_ptr<playback_info_t> playback_info;
			bool backchannel{ false };
			bool metadata{ false };
			bool onvif_metadata{ false };
			bool smart_metadata{false};
			bool extensions{false};
			bool multicast{ false };
			bool start_multicast{ false };
			bool smart_record_flag{false};	//smart recording flag
			bool utc_extension{ false };
			bool utc_extension_flag{false};
			std::string web_token;
			std::string web_session_id;
			hl::expiration::notify_id web_nid;
			std::string web_user_id;
			std::string user_id;
			char url_type{};
			std::shared_ptr<jpeg_frame_handler> jfh;
			server::need_auth_cb_type need_auth_cb{ nullptr };
			server::need_utc_extension_cb_type need_utc_ex{ nullptr };
			server::poe_need_auth_cb_type poe_need_auth_cb{nullptr};
			server::smart_recording_cb_type smart_recording_cb{nullptr};
			server::get_talkback_info_cb_type get_talkback_info_cb{nullptr};
			std::shared_ptr<multicast_t> mi;
			std::string metadata_init;
			std::function<std::string()> metadata_init_cb{ nullptr };
			boost::shared_ptr<init_buffer> ib;
			preview_rtp_header_extension_t prhe;
			std::string uri;
		};

		typedef std::function<void()> packet_cb_type;
		struct tcp_packet_t
		{
			boost::container::vector<boost::asio::const_buffer> buf;
			packet_cb_type cb;
		};
		
		struct udp_packet_t
		{
			boost::container::list<boost::container::vector<boost::asio::const_buffer>> buf;
			packet_cb_type cb;
			rtp_encoder_t type;
		};

		
		struct stream
		{
			friend class server;
			
				
			typedef hl::strand::callback<void(const boost::shared_ptr<tcp_packet_t>&)> send_tcp_cb_type;
			typedef hl::strand::callback<void(const boost::shared_ptr<udp_packet_t>&)> send_udp_cb_type;
			
			typedef hl::strand::callback<void()> read_cb_type;
			struct parse_param_t
			{
				char* frame_ptr;
				unsigned int frame_size;
				unsigned int nal_len;
				unsigned int nal_size ;
				char* f_ptr;
				char first_nal_header;
				unsigned char nal_type;
				unsigned short tmp;
				nalu_header_h265 *nh265;
				nalu_header_h264 *nh264;
			};
			
#if defined(CHIP_PLATFORM_3796M)
			#define RTSP_PLAY_CPU_SPLIT (1500) 
#elif defined(CHIP_PLATFORM_3536)
		    #define RTSP_PLAY_CPU_SPLIT (20000)
#else
		    #define RTSP_PLAY_CPU_SPLIT (0)
#endif
			struct handler :public boost::enable_shared_from_this<handler>
			{
			private:
				bool _dead;
				boost::shared_ptr<session_info_t> _session_info;		
				unsigned long long rtptime[rtp_encoder_max];
				unsigned char _fua[4];
				char _fua_len;
				
				send_tcp_cb_type _send_tcp_cb;
				send_udp_cb_type _send_udp_cb;
				
				read_cb_type _read_cb;
				parse_param_t _ppt{};
				boost::shared_ptr<udp_packet_t> _udp_packet{boost::make_shared<udp_packet_t>()};	
				boost::shared_ptr<tcp_packet_t> _tcp_packet{boost::make_shared<tcp_packet_t>()};	
				boost::container::list<std::string> _rtp_headers;
				std::string _header;
				int _v_modify_pts{0};//vs
				int _remainder[rtp_encoder_max];
	
			public:
				handler(const boost::shared_ptr<session_info_t>& session_info,   const send_tcp_cb_type& send_tcp_cb, const send_udp_cb_type& send_udp_cb, const read_cb_type& read_cb)
					: _dead(false), _session_info(session_info), _send_tcp_cb(send_tcp_cb), _send_udp_cb(send_udp_cb), _read_cb(read_cb)
				{
					rtptime[rtp_video] = 0;
					rtptime[rtp_audio] = 0;
					_remainder[rtp_video] = 0;
					_remainder[rtp_audio] = 0;
					_header.resize(1500);
				}
				handler(const boost::shared_ptr<session_info_t>& session_info, const send_udp_cb_type& send_udp_cb, const read_cb_type& read_cb)
					: _dead(false), _session_info(session_info),  _send_udp_cb(send_udp_cb), _read_cb(read_cb)
				{
					rtptime[rtp_video] = 0;
					rtptime[rtp_audio] = 0;
					_remainder[rtp_video] = 0;
					_remainder[rtp_audio] = 0;
					_header.resize(1500);
				}
				~handler()
				{
					RTSP_SERVER_DBG("~stream handler\n");
				}
				
				void close()
				{
					if (!_dead)
					{	
						RTSP_SERVER_DBG("stream handler\n");
						_dead = true;
						usleep(200);
						if(_session_info)
						{
							_session_info->close_cb = NULL;
							if(_session_info->playback_info)
							{
								if (_session_info->playback_info->rfi != NULL)
									_session_info->playback_info->rfi->release();
								_session_info->playback_info->rfi = NULL;
								_session_info->playback_info->play_cb = NULL;
								_session_info->playback_info->announce_cb = NULL;
                                _session_info->playback_info->tct = NULL;
							}
						}		
						_udp_packet->cb = NULL;
						_tcp_packet->cb = NULL;
						_session_info.reset();
						_send_tcp_cb = NULL;
						_send_udp_cb = NULL;
						_read_cb = NULL;
						RTSP_SERVER_DBG("stream handler\n");
					}
				}

				void read_stream()
				{
					if(_dead)
						return;
					
					if(_read_cb && _session_info)
					{
						_rtp_headers.clear();
						if (_session_info->transport == UDP)
						{
							_udp_packet->buf.clear();
						}
						else
						{
							_tcp_packet->buf.clear();
						}
						
						if(_session_info->playback_info)
						{
							_session_info->playback_info->is_send_complete = true;
							//RTSP_SERVER_DBG("_tcp_packet size%1% is_control_complete%2%\n", _tcp_packet->buf.size(), _session_info->playback_info->is_control_complete);
							if(_session_info->playback_info->is_control_complete)
								_read_cb();
						}
						else
							_read_cb();
					}
				}
				
				bool renew_start(RfsFrameInterface::SearchInfo &parm, const unsigned int &cseq, const float &scale, const timeformatType_t& timeformat)
				{
					if (_dead)
						return false;
					if(!_session_info->playback_info)
						return false;
                    RTSP_SERVER_DBG("renew_start\n");
					_session_info->playback_info->d = 1;
					_session_info->playback_info->frame.pFrameHead = NULL;
					_session_info->playback_info->is_reverse = false;
					_session_info->playback_info->is_play = false;
					_session_info->playback_info->speed_control_value = 1;
					_session_info->playback_info->cseq = cseq;
                    rtptime[rtp_video] = 0;
					rtptime[rtp_audio] = 0;
					rtptime[rtp_metadata] = 0;
					rtptime[rtp_smart_metadata] = 0;
					_v_modify_pts = 0;
					_remainder[rtp_video] = 0;
					_remainder[rtp_audio] = 0;
					memset_s(&_session_info->playback_info->time_control[rtp_video], sizeof(send_frame_time_t), 0, sizeof(send_frame_time_t));
                    if (_session_info->playback_info->rfi != NULL)
						_session_info->playback_info->rfi->release();
                    _session_info->playback_info->rfi = NULL;
					_session_info->playback_info->rfi = RfsFrameInterface::create();
					if (_session_info->playback_info->rfi == NULL)
					{
						RTSP_SERVER_DBG("_session_info->playback_info->rfi NULL\n");
						return false;
					}

					if( _session_info->playback_info->rfi->start(parm))
					{
						if (_session_info->playback_info->rfi != NULL)
							_session_info->playback_info->rfi->release();
						_session_info->playback_info->rfi = NULL;
						return false;
					}

                    if(_session_info->playback_info->record_download)
                    {
                        _session_info->playback_info->rfi->setStat(0);
                        return true;
                    }
                    
					if(scale < 0)
					{
						_session_info->playback_info->is_reverse = true;
						_session_info->playback_info->speed_control_value = -scale;	
						if(scale >= -16)
						{
						    _session_info->playback_info->rfi->setStat(-1);
						}
						else if(scale < -16 && scale >= -32)
						{
							_session_info->playback_info->rfi->setStat(-2);
						}
						else 
						{
							_session_info->playback_info->rfi->setStat(-3);
						}
						
						if(_session_info->playback_info->rfi->seek(parm.endTime))
						{
							RTSP_SERVER_DBG("seek false\n");
							return false;
						}	
					}
					else
					{
						if(scale <= 1)
						{
							_session_info->playback_info->rfi->setStat(0);
							if(scale == 0)
								_session_info->playback_info->speed_control_value = 1;	
							else
								_session_info->playback_info->speed_control_value = scale;	
						}
						else if(scale > 1 && scale <= 4)
						{
							_session_info->playback_info->rfi->setStat(0);
							_session_info->playback_info->speed_control_value = scale;	
						}
						else if(scale > 4 && scale <= 16)
						{
							_session_info->playback_info->rfi->setStat(1);
							_session_info->playback_info->speed_control_value = scale;	
						}
						else if(scale > 16 && scale <= 32)
						{
							_session_info->playback_info->rfi->setStat(2);
							_session_info->playback_info->speed_control_value = scale;	
						}
						else
						{
							_session_info->playback_info->rfi->setStat(3);
							_session_info->playback_info->speed_control_value = scale;	
						}	
					}
					_session_info->playback_info->speed_control_value *= _session_info->playback_info->speed;
					return true;
				}
		
				

				void send_rtp_packet(RSFrameHead *rh)
				{
					if (_dead)
						return;
					
					bool first_packet = true;
					unsigned int code_len = 0;
					while (1)
					{
						if (rh->FrameType == RSAFrame)
						{
							_ppt.nal_len = _ppt.frame_size;
							if (_ppt.nal_len <= server::max_nal_length)
							{
								_session_info->st[rtp_audio].marker = 1;
								if (_session_info->st[rtp_audio].setup_flag && _session_info->st[rtp_audio].type == "mpeg4-generic")
								{
									//add au header
									_fua[0] = 0;
									_fua[1] = 16; // 16-bits AU headers-length
									_fua[2] = (unsigned char)(_ppt.nal_len >> 5); 
									_fua[3] = (unsigned char)(_ppt.nal_len & 0x1f) << 3;
									_fua_len = 4;

									build_rtp_packet(rh, _ppt.frame_ptr, _ppt.nal_len, rtp_audio, 1, first_packet);
								}
								else
								{
									build_rtp_packet(rh, _ppt.frame_ptr, _ppt.nal_len, rtp_audio, 0, first_packet);
								}
							}
							break;
						}
						else if(rh->FrameType == 'M')
						{
							if(_session_info->st[rtp_video].rtptime)
								_session_info->st[rtp_metadata].rtptime = _session_info->st[rtp_video].rtptime;
							else
								_session_info->st[rtp_metadata].rtptime = rh->Pts / 100 * 9;	
							_ppt.nal_len = _ppt.frame_size;		
							_fua_len = 1;
							if(_session_info->onvif_metadata)
								_fua_len = 0;

							if(_session_info->utc_extension_flag)
							{
								build_preview_rtp_header_extension(rh, _session_info->prhe);
								_session_info->st[rtp_metadata].exthdr_len = sizeof(preview_rtp_header_extension_t);
							}
							
						//	RTSP_SERVER_DBG("metadata msg = %1%\n",std::string(_ppt.frame_ptr, _ppt.nal_len));
							if (_ppt.nal_len <= server::max_nal_length)
							{
								_session_info->st[rtp_metadata].marker = 1;
								_fua[0] = 0xaa;
								build_rtp_packet(rh, _ppt.frame_ptr, _ppt.nal_len, rtp_metadata, 1, first_packet);
							}
							else
							{
								_ppt.nal_size = _ppt.nal_len;
								_ppt.f_ptr = _ppt.frame_ptr;
								_fua[0] = 0xbb;
								while (_ppt.nal_size > server::max_nal_length)
								{
									_session_info->st[rtp_metadata].marker = 0;
									build_rtp_packet(rh, _ppt.f_ptr, server::max_nal_length, rtp_metadata, 1, first_packet);
									_fua[0] = 0xcc;
									_ppt.f_ptr += server::max_nal_length;
									_ppt.nal_size -= server::max_nal_length;
								}
								_fua[0] = 0xdd;
								_session_info->st[rtp_metadata].marker = 1;
								build_rtp_packet(rh, _ppt.f_ptr, _ppt.nal_size, rtp_metadata, 1, first_packet);
							}
							break;
						}
						else if(rh->FrameType == 'Y')
						{
							if(_session_info->st[rtp_video].rtptime)
								_session_info->st[rtp_smart_metadata].rtptime = _session_info->st[rtp_video].rtptime;
							else
								_session_info->st[rtp_smart_metadata].rtptime = rh->Pts / 100 * 9;	
							_ppt.nal_len = _ppt.frame_size;		
							_fua_len = 1;
							if(_session_info->smart_metadata)
								_fua_len = 0;

							if (_ppt.nal_len <= server::max_nal_length)
							{
								_session_info->st[rtp_smart_metadata].marker = 1;
								_fua[0] = 0xaa;
								build_rtp_packet(rh, _ppt.frame_ptr, _ppt.nal_len, rtp_smart_metadata, 1, first_packet);
							}
							else
							{
								_ppt.nal_size = _ppt.nal_len;
								_ppt.f_ptr = _ppt.frame_ptr;
								_fua[0] = 0xbb;
								while (_ppt.nal_size > server::max_nal_length)
								{
									_session_info->st[rtp_smart_metadata].marker = 0;
									build_rtp_packet(rh, _ppt.f_ptr, server::max_nal_length, rtp_smart_metadata, 1, first_packet);
									_fua[0] = 0xcc;
									_ppt.f_ptr += server::max_nal_length;
									_ppt.nal_size -= server::max_nal_length;
								}
								_fua[0] = 0xdd;
								_session_info->st[rtp_smart_metadata].marker = 1;
								build_rtp_packet(rh, _ppt.f_ptr, _ppt.nal_size, rtp_smart_metadata, 1, first_packet);
							}
							break;
						}
						else
						{		
							if(_session_info->utc_extension_flag && !_session_info->playback_info && first_packet)
							{
								build_preview_rtp_header_extension(rh, _session_info->prhe);
								_session_info->st[rtp_video].exthdr_len = sizeof(preview_rtp_header_extension_t);
							}
							
							_session_info->st[rtp_video].marker = 0;
							if (_session_info->st[rtp_video].type == "JPEG")
							{
								build_rtp_jpeg_packet(rh, first_packet);
								break;
							}
							else
							{
								
								if (get_next_nalu(_ppt.frame_ptr, _ppt.frame_size, _ppt.nal_len, code_len) == NULL)
								{
									_ppt.nal_len = _ppt.frame_size;
								}
								
								if(_ppt.nal_len < 2)
								{
									_ppt.frame_ptr += _ppt.nal_len + code_len;
									_ppt.frame_size -= _ppt.nal_len + code_len;
									continue;
								}
								//RTSP_SERVER_DBG(" _ppt.nal_len=%1%, _ppt.frame_size=%2%\n", _ppt.nal_len, _ppt.frame_size);
								
								if (_session_info->st[rtp_video].type == "H265")
								{
									unsigned short tmp = ntohs(*(unsigned short *)_ppt.frame_ptr);
									nalu_header_h265 *ph265 = (nalu_header_h265 *)&tmp;
									if(!(ph265->type == 32 || ph265->type == 33 || ph265->type == 34 || ph265->type == 39|| ph265->type == 40))
									{
										//RTSP_SERVER_DBG("ph265->type=%1%, FrameNo%2%\n", ph265->type, rh->FrameNo);
										_ppt.nal_len = _ppt.frame_size;
										if (_ppt.nal_len <= server::max_nal_length)
											_session_info->st[rtp_video].marker = 1;
									}		
								}
								else //H264
								{
									nalu_header_h264 *nh264 = (nalu_header_h264 *)_ppt.frame_ptr;
									if(!(nh264->type == 6 || nh264->type == 7 || nh264->type == 8))
									{
										//RTSP_SERVER_DBG("nh264->type=%1%, FrameNo%2%\n", nh264->type, rh->FrameNo);
										_ppt.nal_len = _ppt.frame_size;
										if (_ppt.nal_len <= server::max_nal_length)
											_session_info->st[rtp_video].marker = 1;
									}
								}
								
								if (_ppt.nal_len <= server::max_nal_length)
								{	
									build_rtp_packet(rh, _ppt.frame_ptr, _ppt.nal_len, rtp_video, 0, first_packet);
								}
								else
								{
									// H264												 H265
									// The FU indicator									PayloadHdr (Type=49) 
									//  + --------------- +								+-------------- - +-------------- - +
									//	| 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |        		| 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
									//	+-+-+-+-+-+-+-+-+								+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
									//	| F | NRI | Type								| F |           Type          |     LayerId   |     TID   |
									//	+ -------------- - +							+------------ - +---------------- - +


									//The FU header										
									//+---------------+									+-------------- - +
									//  | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |				| 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
									//	+-+-+-+-+-+-+-+-+								+-+-+-+-+-+-+-+-+			
									//	| S | E | R | Type 								| S | E | FuType |
									//	+-------------- - +								+-------------- - +

									_ppt.nal_size = _ppt.nal_len;
									_ppt.f_ptr = _ppt.frame_ptr;
									_ppt.first_nal_header = 0;
									_ppt.nal_type = 0;
									if (_session_info->st[rtp_video].type == "H265")
									{
										_fua_len = 3;
										_ppt.first_nal_header = 2;
										//_ppt.tmp = ntohs(*(unsigned short *)_ppt.frame_ptr);
										//_ppt.nh265 = (nalu_header_h265 *)&_ppt.tmp;
										//_ppt.nal_type = (unsigned char)_ppt.nh265->type;//
										_ppt.nal_type = (_ppt.frame_ptr[0] >> 1) & 0x3F;  
										_fua[0] = 49 << 1;				// FU indicator   TYPE : 49
										_fua[1] = _ppt.frame_ptr[1];					//LayerId = 0, TID = 1
										_fua[2] = (1 << 7) | _ppt.nal_type;	// FU header  S = 1  E = 0

									}
									else //H264
									{
										_fua_len = 2;
										_ppt.first_nal_header = 1;
										//_ppt.nh264 = (nalu_header_h264 *)_ppt.f_ptr;
										_ppt.nal_type = _ppt.frame_ptr[0] & 0x1F;  
										_fua[0] = 28 | (*_ppt.f_ptr & 0xe0);		// FU indicator  fu_a TYPE : 28
										_fua[1] = (1 << 7) | _ppt.nal_type;		// FU header  S = 1  E = 0  R = 0
									}
									
									while (_ppt.nal_size > server::max_nal_length)
									{
										_session_info->st[rtp_video].marker = 0;
										//RTSP_SERVER_DBG(" _ppt.nal_size= %1%\n", _ppt.nal_size);
										build_rtp_packet(rh, _ppt.f_ptr + _ppt.first_nal_header, server::max_nal_length - _ppt.first_nal_header, rtp_video, 1, first_packet);
										_ppt.first_nal_header = 0;
										if (_session_info->st[rtp_video].type != "H265")
											_fua[1] = _ppt.nal_type;			// FU header  S = 0  E = 0  R = 0	
										_fua[2] = _ppt.nal_type;
										_ppt.f_ptr += server::max_nal_length;
										_ppt.nal_size -= server::max_nal_length;
									}
									if (_session_info->st[rtp_video].type != "H265")
										_fua[1] = (1 << 6) | _ppt.nal_type; // FU header  S = 0  E = 1  R = 0
									_fua[2] = (1 << 6) | _ppt.nal_type;
									
									_session_info->st[rtp_video].marker = 1;
									build_rtp_packet(rh, _ppt.f_ptr, _ppt.nal_size, rtp_video, 1, first_packet);
								}
							}
							
							if (_ppt.nal_len == _ppt.frame_size)
							{
								break;
							}
							else
							{
								_ppt.frame_ptr += _ppt.nal_len + code_len;
								_ppt.frame_size -= _ppt.nal_len + code_len;
							}
						}
					}
					if (_session_info->transport == UDP)
					{
						_udp_packet->cb = std::bind(&handler::read_stream, shared_from_this());
						if(_send_udp_cb)
						{							
							_send_udp_cb(_udp_packet);
						}
					}
					else
					{
						_tcp_packet->cb = std::bind(&handler::read_stream, shared_from_this());
						if(_send_tcp_cb)
						{	
							_send_tcp_cb(_tcp_packet);
						}
						
					}
				}		
			
				void start_play_control(RSFrameHead *rh, rtp_encoder_t type)
				{
					if(!_session_info->playback_info->rate_control)
					{
						return;
					}
					
					unsigned long long sleep_time =  0;		
					sleep_time = speed_control(rh, _session_info->playback_info->time_control[type]);
					if (sleep_time > 16000000)
					{
						return;
					}	
					sleep_time = static_cast<unsigned long long>(static_cast<double>(sleep_time) / _session_info->playback_info->speed_control_value / 1000);
				//	RTSP_SERVER_DBG(" sleep_time=%1%\n", sleep_time);
                    if(_session_info->playback_info->tct && sleep_time)
                    {
                    	_session_info->playback_info->is_control_complete = false;
                    	_session_info->playback_info->tct(sleep_time);
                    }
				}

				void skip_aac_adts(char *ptr, unsigned int bytes, unsigned char *rtpPkt)
				{
					if (0xFF != ptr[0] || 0xF0 != (ptr[1] & 0xF0) || bytes <= 7 || (int)bytes != (((ptr[3] & 0x03) << 11) | (ptr[4] << 3) | ((ptr[5] >> 5) & 0x07)))
					{
						RTSP_SERVER_DBG("channel %1% ADTS header error\n", _session_info->s_t.chn);
						return;
					}

					// skip ADTS header
					_ppt.frame_ptr += 7;
					_ppt.frame_size -=7;
				}

				void handler_rtp_packet(RSFrameHead *rh)
				{
					if (_dead)
						return;
					if(rh->FrameType == RSVirIFrame && !_v_modify_pts)
					{
						_v_modify_pts = rh->Pts - rtptime[rtp_video];//microseconds
					
					}
					//RTSP_SERVER_DBG("is_v=%1% rtptime[rtp_video]=%2% rh->Pts=%3% rh->FrameType=%4%\n", is_v, rtptime[rtp_video], rh->Pts, rh->FrameType);
					if (rh->FrameTag == RSFrameTag && rh->FrameSize > 4)
					{	
						//printf("handler_rtp_packet rh->FrameSize=%d EncodeType:%d=%d FrameRate:%d=%d\n", rh->FrameSize, _session_info->st[rtp_video].encode_type, rh->EncodeType, _session_info->st[rtp_video].video_framerate, rh->VideoHead.FrameRate);
						if (rh->FrameType == 'M')
						{
							if(!_session_info->onvif_metadata)
							{
								if(_read_cb)
									_read_cb();
								return;
							}

							if(_session_info->st[rtp_metadata].setup_flag)
							{
								memset_s(&_ppt, sizeof(parse_param_t), 0, sizeof(parse_param_t));
								_ppt.frame_ptr = (char *)rh + sizeof(RSFrameHead);
								_ppt.frame_size = rh->FrameSize;
								_ppt.nal_len = rh->FrameSize;
								_udp_packet->type = rtp_metadata;	
								send_rtp_packet(rh);
							}
							else
							{
								if(_read_cb)
									_read_cb();
							}
							return;
						}
						else if(rh->FrameType == 'Y')
						{
							if(!_session_info->smart_metadata)
							{
								if(_read_cb)
									_read_cb();
								return;
							}
								
							if(_session_info->st[rtp_smart_metadata].setup_flag)
							{
								memset_s(&_ppt, sizeof(parse_param_t), 0, sizeof(parse_param_t));
								_ppt.frame_ptr = (char *)rh + sizeof(RSFrameHead);
								_ppt.frame_size = rh->FrameSize;
								_ppt.nal_len = rh->FrameSize;
								_udp_packet->type = rtp_smart_metadata;	
								send_rtp_packet(rh);
							}
							else
							{
								if(_read_cb)
									_read_cb();
							}
							return;
						}
						else if (rh->FrameType != RSAFrame && _session_info->st[rtp_video].setup_flag)
						{		
							_udp_packet->type = rtp_video;
							if (_session_info->playback_info)
							{
								if (_session_info->st[rtp_video].encode_type != rh->EncodeType  || _session_info->st[rtp_video].video_framerate != rh->VideoHead.FrameRate)
								{
									RSFrameHead _rh;
									memcpy_s(&_rh, sizeof(RSFrameHead), rh, sizeof(RSFrameHead));
									_rh.FrameSize = 0;
									RTSP_SERVER_DBG("announce");
									_session_info->playback_info->announce_cb(_rh);
								}
								_session_info->playback_info->now_frame_time = rh->Time;
                                if(!_session_info->playback_info->record_download)
								    start_play_control(rh, rtp_video);
								
								if (RSIFrame == rh->FrameType || RSVirIFrame == rh->FrameType)
				                {
				                	_session_info->playback_info->c= 1;                	
				                }
								
								build_rtp_header_extension(rh, _session_info->playback_info->rhe);	
							}
							else
							{
								if (_session_info->st[rtp_video].encode_type != rh->EncodeType)
								{
									RTSP_SERVER_DBG("handler_rtp_packet EncodeType:%1%=%2%\n", _session_info->st[rtp_video].encode_type, rh->EncodeType);
									if(_session_info->close_cb)
										_session_info->close_cb();
									return;
								}
							}
						}
						else if (rh->FrameType == RSAFrame && _session_info->st[rtp_audio].setup_flag)
						{
							_udp_packet->type = rtp_audio;	
							if(!_session_info->playback_info)
							{
								if (_session_info->st[rtp_audio].encode_type != rh->EncodeType)
								{
									RTSP_SERVER_DBG("audio encode change\n");
									if(_session_info->close_cb)
										_session_info->close_cb();
									return;
								}
							}
							else
							{
								if (_session_info->st[rtp_audio].encode_type != rh->EncodeType)
								{
									RSFrameHead _rh;
									memcpy_s(&_rh, sizeof(RSFrameHead), rh, sizeof(RSFrameHead));
									_rh.FrameSize = 0;
									_session_info->playback_info->announce_cb(_rh);
								}
								_session_info->playback_info->is_control_complete = true;
							}
						}
						else
						{
							//RTSP_SERVER_DBG("frame error\n");
							if(_read_cb)
								_read_cb();
							return;
						}
						short* temp_head = (short *)((char *)rh + sizeof(RSFrameHead));
						memset_s(&_ppt, sizeof(parse_param_t), 0, sizeof(parse_param_t));
						if (temp_head[0] == 0x0100 && (unsigned int)temp_head[1] == ((rh->FrameSize-4)>>1))
						{
							//have hisi head
							_ppt.frame_ptr = (char *)rh + sizeof(RSFrameHead) + 4;
							_ppt.frame_size = rh->FrameSize - 4;
						} 
						else
						{
							_ppt.frame_ptr = (char *)rh + sizeof(RSFrameHead);
							_ppt.frame_size = rh->FrameSize;
						}

						if (rh->FrameType == RSAFrame && _session_info->st[rtp_audio].setup_flag && _session_info->st[rtp_audio].type == "mpeg4-generic")
						{
							skip_aac_adts(_ppt.frame_ptr, _ppt.frame_size, NULL);
						}

						_ppt.nal_len = 0;
						send_rtp_packet(rh);
					}
					else
					{
						if(_read_cb)
							_read_cb();
						return;
					}
					
				}

				void read_record()
				{
					if (_dead)
						return;
					
					if (_session_info->state_t == STATE_PLAY)
					{
						_session_info->playback_info->is_play = true;
						_session_info->playback_info->is_send_complete = false;
						if(_session_info->playback_info->rfi == NULL)
						{
							RTSP_SERVER_DBG("_session_info->playback_info->rfi NULL\n");
							if(_session_info->close_cb)
								_session_info->close_cb();
							return;
						}
						
						_session_info->st[rtp_video].exthdr_len = sizeof(rtp_header_extension_t);
						_session_info->playback_info->c = 0;
						_session_info->playback_info->e = 0;
						_session_info->playback_info->t = 0;

						if (_session_info->playback_info->rfi->getFrame(_session_info->playback_info->frame) == 0)
						{
							if(_session_info->playback_info->frame.pFrameHead == NULL)
							{
								if (_session_info->playback_info->rfi != NULL)
									_session_info->playback_info->rfi->release();
								_session_info->playback_info->rfi = NULL;
								RTSP_SERVER_DBG("_session_info->playback_info->frame.pFrameHead NULL\n");
								_session_info->playback_info->is_play = false;
								_session_info->state_t = STATE_PLAY_NOTIFY;
								if(_session_info->playback_info->play_cb)
									_session_info->playback_info->play_cb();
								return ;
							}
							auto rh = (RSFrameHead *)_session_info->playback_info->frame.pFrameHead;
							handler_rtp_packet(rh);							
						}
						else
						{
							RTSP_SERVER_DBG("getFrame error\n");
							if(_session_info->close_cb)
								_session_info->close_cb();
							return;
						}	
					}
					else
					{
		  
						RTSP_SERVER_DBG("state_t=%d\n", _session_info->state_t);
						_session_info->playback_info->is_play = false;
						if(_session_info->state_t == STATE_UPDATE_PLAY && _session_info->playback_info->play_cb)
							_session_info->playback_info->play_cb();
						return ;
					}
				}
			
			private:		
				unsigned long long speed_control(RSFrameHead *rh, send_frame_time_t &time_control)
				{
					unsigned long long dif = 0;
					struct timespec tv;
					clock_gettime(CLOCK_MONOTONIC, &tv);
					time_control.cur_play_t = (unsigned long long)tv.tv_sec * 1000000 + tv.tv_nsec / 1000;
					time_control.cur_frame_t = rh->Pts;
					if(time_control.start_play_t)		
						time_control.play_interval_t = time_control.cur_play_t - time_control.start_play_t;
					
					if (time_control.frame_interval_t < time_control.play_interval_t)
					{
						dif =  time_control.play_interval_t - time_control.frame_interval_t;
					}
			
					
					if(time_control.start_frame_t)
					{
						time_control.frame_interval_t = (time_control.cur_frame_t < time_control.start_frame_t) ? time_control.start_frame_t - time_control.cur_frame_t :  time_control.cur_frame_t - time_control.start_frame_t;
					}

					dif = time_control.frame_interval_t - dif;
					
					if(dif > RTSP_PLAY_CPU_SPLIT)
						dif -= RTSP_PLAY_CPU_SPLIT;
					else 
						dif = 0;
					time_control.start_frame_t = time_control.cur_frame_t;
					time_control.start_play_t = time_control.cur_play_t;
					return dif;
				}
				

				void build_rtp_jpeg_packet(RSFrameHead* rh, bool &first_packet)
				{
					_ppt.frame_ptr = (char *)rh + sizeof(RSFrameHead);
					_ppt.frame_size = rh->FrameSize;
					_session_info->jfh->parse(_ppt.frame_ptr, _ppt.frame_size);
					_ppt.nal_len = _session_info->jfh->sos.size();
					rtp_tcp_head *rth = NULL;
					unsigned int rth_size = 0;					
					unsigned int rtpheadlen = 0;
					if (_session_info->transport != UDP)
					{
						rth_size = sizeof(rtp_tcp_head);
						rth = (rtp_tcp_head *)&_header.front();
						rth->magic = 0x24;
						rth->channel = _session_info->st[rtp_video].interleaved[0];
					}

					rtp_header *header = (rtp_header *)(&_header.front() + rth_size);
					header->v = 2; // rtp_version
					header->p = 0;
					if(_session_info->st[rtp_video].exthdr_len)
						header->x = 1;
					else
						header->x = 0;
					header->cc = 0;
					header->ssrc_n(_session_info->st[rtp_video].ssrc);
					header->pt = _session_info->st[rtp_video].pt;
					if (rtptime[rtp_video])
					{						
						if(_session_info->playback_info)
						{
							int diff = rh->Pts > rtptime[rtp_video] ? (rh->Pts - rtptime[rtp_video]) : (rtptime[rtp_video] - rh->Pts);
							if(_session_info->playback_info->is_reverse && _session_info->playback_info->rate_control)
							{
								if(diff >=  16000000 && rh->VideoHead.FrameRate)
								{
									_session_info->st[rtp_video].rtptime -= 90000 / rh->VideoHead.FrameRate;
								}
								else
								{
									_session_info->st[rtp_video].rtptime -= diff / 100 * 9;
								}
							}
							else
							{
								if(diff >=  16000000 && rh->VideoHead.FrameRate)
								{
									_session_info->st[rtp_video].rtptime += 90000 / rh->VideoHead.FrameRate;
								}
								else
								{
									_session_info->st[rtp_video].rtptime += diff / 100 * 9;
								}
							}

						}
						else		
						{
							if(rh->Pts >= rtptime[rtp_video])
							{
								_session_info->st[rtp_video].rtptime += (rh->Pts - rtptime[rtp_video]) / 100 * 9;
							}
							else
							{
								if(rh->VideoHead.FrameRate)
								{
									_session_info->st[rtp_video].rtptime += 90000 / rh->VideoHead.FrameRate;
								}
								else
									_session_info->st[rtp_video].rtptime += 3600;
							}
						}
					}
					
					header->ts_n(_session_info->st[rtp_video].rtptime);
					rtptime[rtp_video] = rh->Pts;	
					header->m = 0;
					if(_session_info->st[rtp_video].exthdr_len && _session_info->playback_info)
					{
						std::copy((const char*)&_session_info->playback_info->rhe, (const char*)&_session_info->playback_info->rhe + sizeof(rtp_header_extension_t), _header.begin() + rth_size + sizeof(rtp_header));
					}
					else if(_session_info->st[rtp_video].exthdr_len && first_packet)
					{
						std::copy((const char*)&_session_info->prhe, (const char*)&_session_info->prhe + sizeof(preview_rtp_header_extension_t), _header.begin() + rth_size + sizeof(rtp_header));
					}

					first_packet = false;		
					
					unsigned int header_size = rth_size + sizeof(rtp_header) + _session_info->st[rtp_video].exthdr_len;
					jpeg_main_header *jpghdr = (jpeg_main_header *)(&_header.front() + header_size);
					jpghdr->bc.type_specific = 0;
					jpghdr->bc.fragment_offset = 0;
					jpghdr->type = 1 | (_session_info->jfh->dri ? 64 : 0);
					jpghdr->q = 255;
					jpghdr->width = rh->VideoHead.Width / 8;
					jpghdr->height = rh->VideoHead.Height / 8;	
					jpghdr->bc.fragment_offset = 0;
					jpghdr->bc.type_specific = 0;
					header_size += sizeof(jpeg_main_header);
					
					if (_session_info->jfh->dri)
					{
						jpeg_restart_marker_header *rsthdr = (jpeg_restart_marker_header *)(&_header.front() +  header_size);
		                rsthdr->restart_interval_n(_session_info->jfh->dri);
		                rsthdr->f = 1;        /* This code does not align RIs */
		                rsthdr->l = 1;
		                rsthdr->retart_count = 0x3fff;
						header_size += sizeof(jpeg_restart_marker_header);
				    }
					
					unsigned int data_len = 0;
					unsigned int tyspec_off = 0;
					unsigned int fragment_offset = 0;
					while(_ppt.nal_len > 0)
					{
						header->seq_n(_session_info->st[rtp_video].seq++);		
						rtpheadlen = header_size;
						data_len = server::max_nal_length - rtpheadlen;
						tyspec_off = htonl(*(unsigned int *)jpghdr);
						std::copy((const char *)&tyspec_off, (const char *)&tyspec_off + sizeof(unsigned int), (char *)jpghdr);
						if(fragment_offset == 0)
						{
							struct jpeg_q_table_header *qtblhdr = (jpeg_q_table_header *)(&_header.front() +  header_size);
					        qtblhdr->mbz = 0;
			                qtblhdr->precision = 0; /* This code uses 8 bit tables only */
			                qtblhdr->length_n(_session_info->jfh->qt_info.size() * server::q_table_length);  /* 2 64-byte tables */
							rtpheadlen += sizeof(jpeg_q_table_header);
							data_len -= sizeof(jpeg_q_table_header) + _session_info->jfh->qt_info.size() * server::q_table_length;

							
						}
										
		                if (data_len >= _ppt.nal_len)
						{
	                        data_len = _ppt.nal_len;
	                       	header->m = 1;
              			}

						
						if (_session_info->transport == UDP)
						{
							_rtp_headers.emplace_back(&_header.front(), rtpheadlen);
							boost::container::vector<boost::asio::const_buffer> buffer;
							buffer.emplace_back(boost::asio::buffer(_rtp_headers.back().data(), _rtp_headers.back().size()));
							if(fragment_offset == 0)
							{
								for(unsigned int i = 0; i <_session_info->jfh->qt_info.size(); i++)
									buffer.emplace_back(boost::asio::buffer(_session_info->jfh->qt_info.at(i).data(), _session_info->jfh->qt_info.at(i).size()));
							}
							buffer.emplace_back(boost::asio::buffer(_session_info->jfh->sos.data()  + fragment_offset, data_len));	
							_udp_packet->buf.emplace_back(std::move(buffer));
						}
						else
						{
							if(fragment_offset == 0)
								rth->length_n(rtpheadlen + data_len +  _session_info->jfh->qt_info.size() * server::q_table_length - rth_size);
							else
								rth->length_n(rtpheadlen + data_len - rth_size);	
							_rtp_headers.emplace_back(&_header.front(), rtpheadlen);
							_tcp_packet->buf.emplace_back(boost::asio::buffer(_rtp_headers.back().data(), _rtp_headers.back().size()));
							if(fragment_offset == 0)
							{
								for(unsigned int i = 0; i <_session_info->jfh->qt_info.size(); i++)
									_tcp_packet->buf.emplace_back(boost::asio::buffer(_session_info->jfh->qt_info.at(i).data(), _session_info->jfh->qt_info.at(i).size()));
							}
							_tcp_packet->buf.emplace_back(boost::asio::buffer(_session_info->jfh->sos.data() + fragment_offset, data_len));	
						}
						
						_ppt.nal_len -= data_len;
						fragment_offset += data_len;
						jpghdr->bc.type_specific = 0;
						jpghdr->bc.fragment_offset = fragment_offset;
					}
					_session_info->st[rtp_video].exthdr_len = 0;
				}
				
				void build_rtp_header_extension(RSFrameHead *rh, rtp_header_extension_t &rhe)
				{			
					if(_session_info->playback_info->is_reverse && (RSIFrame == rh->FrameType || RSVirIFrame == rh->FrameType))
						_session_info->playback_info->d= 1;
					
					rhe.exteion_id= htons(0xABAC);
					rhe.length = htons(3);
					rhe.c = _session_info->playback_info->c;
					rhe.d = _session_info->playback_info->d;
					rhe.e = _session_info->playback_info->e;
					rhe.t = _session_info->playback_info->t;
					if(_session_info->playback_info->c)
						_session_info->playback_info->c = 0;
					_session_info->playback_info->d= 0;
					rhe.mbz = 0;
					rhe.ntp_timestamp_sec = htonl(rh->Time / 1000000 + 2208988800UL);
					rhe.ntp_timestamp_usec = htonl(((rh->Time % 1000000) << 32) / 1000000);
					rhe.cseq = static_cast<unsigned char>(_session_info->playback_info->cseq); 
					rhe.padding = 0;
					//RTSP_SERVER_DBG("rhe.ntp_timestamp_sec=%1% ntp_timestamp_sec=%2% ntp_timestamp_usec=%3% pts=%4%\n", rh->Time, rh->Time / 1000000 + 2208988800UL - _session_info->playback_info->timediff, ((rh->Time % 1000000) << 32) / 1000000, rh->Pts);
				}

				void build_preview_rtp_header_extension(RSFrameHead *rh, preview_rtp_header_extension_t &prhe)
				{
					prhe.exteion_id= htons(0xABAC);
					prhe.length = htons(2);
					if(!_session_info->utc_extension)
					{
						prhe.ntp_timestamp_sec = htonl(rh->Time / 1000000 + 2208988800UL);
					}
					else
					{
						time_t lTm = rh->Time / 1000000;
						struct tm stTm;
						gmtime_r(&lTm, &stTm);
						prhe.ntp_timestamp_sec = htonl(mktime(&stTm) + 2208988800UL);
					}
					prhe.ntp_timestamp_usec = htonl(((rh->Time % 1000000) << 32) / 1000000);
				}

				void build_rtp_packet(RSFrameHead *rh, const char *nal, unsigned int nal_size, rtp_encoder_t type, char is_fu_a, bool &first_packet)
				{
					unsigned int rth_size = 0;
					unsigned int headersize = 0;
					unsigned int send_len = sizeof(rtp_header);
					if (is_fu_a)
						send_len += _fua_len;
					send_len += _session_info->st[type].exthdr_len;
					if (_session_info->transport != UDP)
					{
						rth_size = sizeof(rtp_tcp_head);
						rtp_tcp_head *rth = (rtp_tcp_head *)&_header.front();
						rth->magic = 0x24;
						rth->channel = _session_info->st[type].interleaved[0];
						send_len += nal_size;
						rth->length_n(send_len);
					}
					rtp_header *header = (rtp_header *)(&_header.front() + rth_size);
					header->v = 2; // rtp_version
					header->p = 0;
					if(_session_info->st[type].exthdr_len)
						header->x = 1;
					else
						header->x = 0;
					header->cc = 0;
					header->m = _session_info->st[type].marker;
					header->pt = _session_info->st[type].pt;
					header->ssrc_n(_session_info->st[type].ssrc);
					header->seq_n(_session_info->st[type].seq++);

					unsigned long long pts_v = rh->Pts;
					if(_v_modify_pts)
						pts_v  =  rh->Pts - _v_modify_pts;

					if (rtptime[type])
					{						
						if (type == rtp_video)
						{
							if(_v_modify_pts)
							{
								auto add_pts = 10000;
								if(rh->VideoHead.FrameRate)
									add_pts = 1000000 / rh->VideoHead.FrameRate;
									// add_pts = 90000 / rh->VideoHead.FrameRate * 100 / 9;
								
								if(_session_info->playback_info && _session_info->playback_info->is_reverse)
									pts_v -= add_pts;
								else
									pts_v += add_pts;
							}
							
							
							if(_session_info->playback_info)
							{
								int diff = pts_v > rtptime[type] ? (pts_v - rtptime[type]) : (rtptime[type] - pts_v);
								if(_session_info->playback_info->is_reverse && _session_info->playback_info->rate_control)
								{
									if(diff >=  16000000 && rh->VideoHead.FrameRate)
									{
										if(first_packet)
										{
											_session_info->st[type].rtptime -= (90000 + _remainder[type]) / rh->VideoHead.FrameRate;
											_remainder[type] = (90000 + _remainder[type]) % rh->VideoHead.FrameRate;
										}
										else
											_session_info->st[type].rtptime -= 90000 / rh->VideoHead.FrameRate;
									}
									else
									{
										if(first_packet)
										{
											_session_info->st[type].rtptime -= (diff * 9 + _remainder[type]) / 100;
											_remainder[type] = (diff * 9 + _remainder[type]) % 100;
										}
										else
											_session_info->st[type].rtptime -= diff * 9 / 100;
									}
								}
								else
								{
									if(diff >=  16000000 && rh->VideoHead.FrameRate)
									{
										if(first_packet)
										{
											_session_info->st[type].rtptime += (90000 + _remainder[type]) / rh->VideoHead.FrameRate;
											_remainder[type] = (90000 + _remainder[type]) % rh->VideoHead.FrameRate;
										}
										else
											_session_info->st[type].rtptime += 90000 / rh->VideoHead.FrameRate;
									}
									else
									{
										if(first_packet)
										{
											_session_info->st[type].rtptime += (diff * 9 + _remainder[type]) / 100;
											_remainder[type] = (diff * 9 + _remainder[type]) % 100;
										}
										else
											_session_info->st[type].rtptime += diff * 9 / 100;
									}
								}

							}
							else		
							{
								if(pts_v >= rtptime[type])
								{
									if(first_packet)
									{
										_session_info->st[type].rtptime += ((pts_v - rtptime[type]) * 9 + _remainder[type]) / 100;
										_remainder[type] = ((pts_v - rtptime[type]) * 9 + _remainder[type]) % 100;
									}
									else
										_session_info->st[type].rtptime += (pts_v - rtptime[type]) * 9 / 100;
								}
								else
								{
									if(rh->VideoHead.FrameRate)
									{
										if(first_packet)
										{
											_session_info->st[type].rtptime += (90000 + _remainder[type]) / rh->VideoHead.FrameRate;
											_remainder[type] = (90000 + _remainder[type]) % rh->VideoHead.FrameRate;
										}
										else
											_session_info->st[type].rtptime += 90000 / rh->VideoHead.FrameRate;
									}
									else
										_session_info->st[type].rtptime += 3600;
								}
							}
						}
						else if (type == rtp_audio)
						{
							if(_v_modify_pts)
								pts_v += 20000;

							if(_session_info->playback_info)
							{
								int diff = pts_v > rtptime[type] ? (pts_v - rtptime[type]) : (rtptime[type] - pts_v);
								if(diff >=  16000000)
									_session_info->st[type].rtptime += 160;
								else
								{
									if(first_packet)
									{
										_session_info->st[type].rtptime += (diff * rh->AudioHead.SampleRate + _remainder[type]) / 1000000;
										_remainder[type] = (diff * rh->AudioHead.SampleRate + _remainder[type]) % 1000000;
									}
									else
										_session_info->st[type].rtptime += diff * rh->AudioHead.SampleRate / 1000000;
								}
							}
							else
							{
								if(pts_v >= rtptime[type])
								{
									if(first_packet)
									{
										// _session_info->st[type].rtptime += (pts_v - rtptime[type]) / 1000 * 8;
										_session_info->st[type].rtptime += ((pts_v - rtptime[type]) * rh->AudioHead.SampleRate + _remainder[type]) / 1000000;
										_remainder[type] = ((pts_v - rtptime[type]) * rh->AudioHead.SampleRate + _remainder[type]) % 1000000;
									}
									else
										_session_info->st[type].rtptime += (pts_v - rtptime[type]) * rh->AudioHead.SampleRate / 1000000;
								}
								else
									_session_info->st[type].rtptime += 160;								
							}
						}
					}
					
					header->ts_n(_session_info->st[type].rtptime);
					rtptime[type] = pts_v;		

					headersize += rth_size + sizeof(rtp_header);
					if(_session_info->st[type].exthdr_len && _session_info->playback_info)
					{
						std::copy((const char*)&_session_info->playback_info->rhe, (const char*)&_session_info->playback_info->rhe + sizeof(rtp_header_extension_t), _header.begin() + headersize);
						headersize += sizeof(rtp_header_extension_t);
					}
					else if(_session_info->st[type].exthdr_len && first_packet)
					{
						std::copy((const char*)&_session_info->prhe, (const char*)&_session_info->prhe + sizeof(preview_rtp_header_extension_t), _header.begin() + headersize);
						headersize += sizeof(preview_rtp_header_extension_t);
					}	
					if (is_fu_a)
					{
						std::copy((const char*)_fua, (const char*)_fua + _fua_len, _header.begin() + headersize);
						headersize += _fua_len;	
					}
					first_packet = false;	
					_rtp_headers.emplace_back(&_header.front(), headersize);
					_session_info->st[type].exthdr_len = 0;
					if (_session_info->transport == UDP)
					{
						boost::container::vector<boost::asio::const_buffer> buffer;
						buffer.emplace_back(boost::asio::buffer(_rtp_headers.back().data(), _rtp_headers.back().size()));
						buffer.emplace_back(boost::asio::buffer(nal, nal_size));	
						_udp_packet->buf.emplace_back(std::move(buffer));
					}
					else
					{
						_tcp_packet->buf.emplace_back(boost::asio::buffer(_rtp_headers.back().data(), _rtp_headers.back().size()));
						_tcp_packet->buf.emplace_back(boost::asio::buffer(nal, nal_size));	
					}
				}
			};
		};

		typedef std::pair<std::string, std::string> field_type;
		struct play_list_t
		{
			std::string path;
			boost::container::vector<field_type> fields;
			RfsFrameInterface::SearchInfo parm;
			unsigned int cseq;
			float scale;
			timeformatType_t timeformat;
		};


		class multicast_process : public hl::strand::cpu, public boost::asio::coroutine, public std::enable_shared_from_this<multicast_process>
		{
			bool _dead{ false };
			boost::shared_ptr<session_info_t> _session_info;
			boost::shared_ptr<stream::handler> _stream_handler;
			rs_buffer::shared_buffer _sb;
			bool _has_read_m{ false };

			void send_udp_packet_handler(const boost::system::error_code& ec, unsigned int size, const boost::shared_ptr<udp_packet_t>& packet)
			{
				if (_dead)
					return;

				if (ec)
				{
					RTSP_SERVER_DBG("error %1%\n", ec.message());
					close();
					return;
				}
				packet->buf.pop_front();
				send_udp_packet(packet);
			}

			void send_udp_packet(const boost::shared_ptr<udp_packet_t>& packet)
			{
				if (_dead)
					return;
				if (packet->buf.size())
				{
					if (_session_info->st[packet->type].rus)
						_session_info->st[packet->type].rus->async_send_to(packet->buf.front(), HL_STRAND_BIND(&multicast_process::send_udp_packet_handler, shared_from_this(), std::placeholders::_1, std::placeholders::_2, packet));
				}
				else
					packet->cb();
			}

			void read_stream_callback(const rs_buffer::weak_buffer& wb)
			{
				if (_dead)
					return;

				_sb = wb;
				unsigned char* mp = (unsigned char*)_sb.m_data();
				unsigned char* p = (unsigned char*)_sb.data();
				RSFrameHead* rh = nullptr;
				_has_read_m = false;
				if (p)
				{
					rh = (RSFrameHead*)p;
				}
				else if(mp)
				{
					rh = (RSFrameHead*)mp;
				}
				else
				{
					read_stream();
					return;
				}

				_stream_handler->handler_rtp_packet(rh);
			}


			void read_stream()
			{
				if (_dead)
					return;
				if (!_session_info->metadata_init_cb)
				{

					unsigned char* mp = (unsigned char*)_sb.m_data();
					if (mp && !_has_read_m)
					{
						_has_read_m = true;
						RSFrameHead* rh = (RSFrameHead*)mp;
						_stream_handler->handler_rtp_packet(rh);
					}
					else
						_session_info->ib->_ar->read(HL_STRAND_BIND(&multicast_process::read_stream_callback, shared_from_this(), std::placeholders::_1));
				}
				else
				{
					_session_info->metadata_init_cb = nullptr;
					RSFrameHead* rh = (RSFrameHead*)_session_info->metadata_init.data();
					_stream_handler->handler_rtp_packet(rh);
				}
			}

			void go()
			{

				//	net_interface::rtsp_connect_success(_session_info->remote_ip, _session_info->url_type, _session_info->s_t.stream_type);
				_stream_handler = boost::make_shared<stream::handler>(_session_info, HL_STRAND_BIND(&multicast_process::send_udp_packet, shared_from_this(), std::placeholders::_1), HL_STRAND_BIND(&multicast_process::read_stream, shared_from_this()));
				if (!_session_info->ib)
				{
					_session_info->ib = boost::make_shared<init_buffer>();
					if (!_session_info->ib->init(_session_info->remote_ip, _session_info->remote_port, _session_info->s_t))
					{
						RTSP_SERVER_DBG(" _ib->init failed\n");
						return;
					}
				}
				boost::tuple<hl::shared_buffer, hl::shared_buffer> encode_info = _session_info->ib->_ar->get_encode_info();
				auto rh = (RSFrameHead *)encode_info.get<0>().data(); //video
				if (_session_info->st[rtp_video].type.empty())
				{
					switch (rh->EncodeType)
					{
					case RSVideoEncodeH264:
					case RSVideoH264FFMPEG:
						_session_info->st[rtp_video].type = "H264";
						break;
					case RSVideoEncodeMPEG4:
					case RSVideoEncodeMJPEG:
					case RSVideoEncodeJPEG:
						_session_info->st[rtp_video].pt = 26;
						_session_info->st[rtp_video].type = "JPEG";
						_session_info->jfh = std::make_shared<jpeg_frame_handler>();
						break;
					case RSVideoEncodeH265:
					case RSVideoH265FFMPEG:
						_session_info->st[rtp_video].pt = 96;
						_session_info->st[rtp_video].type = "H265";
						break;
					default:
						_session_info->st[rtp_video].type = "H264";
						break;
					}
				}
				_session_info->close_cb = HL_STRAND_BIND(&multicast_process::close, shared_from_this());
		
			
				read_stream();
			}

			void close()
			{
				if (_dead)
					return;
				_dead = true;

				for (int i = 0; i < rtp_encoder_max; i++)
				{
					if (_session_info->st[i].setup_flag)
					{
						if (_session_info->st[i].rus)
						{
							_session_info->st[i].rus->close();
							//_session_info->st[i].rus.reset();
						}
						// udp_port::renew_port();
					}
				}
				

				if (_stream_handler)
				{
					net_interface::rtsp_streaming_bandwidth(_session_info->remote_ip, _session_info->remote_port, _session_info->s_t.chn, _session_info->s_t.stream_type, true, _session_info->st[rtp_video].setup_flag, _session_info->st[rtp_audio].setup_flag);
					_stream_handler->close();
					_stream_handler.reset();
				}

				if (_session_info->ib)
				{
					if (_session_info->ib->_ar)
						_session_info->ib->_ar->stop();
				}

				_session_info->renew_cb = nullptr;
				_session_info->close_cb = nullptr;
				_session_info->web_notify_cb= nullptr;
				_session_info->need_auth_cb = nullptr;
				_session_info->need_utc_ex = nullptr;
				_session_info->get_talkback_info_cb = nullptr;
				_session_info->poe_need_auth_cb = nullptr;
				_session_info->metadata_init_cb = nullptr;
				if(_session_info->smart_recording_cb)
				{
					_session_info->smart_recording_cb(_session_info->remote_ip, _session_info->remote_port, 2, _session_info->smart_record_flag);
				}
				_session_info->smart_recording_cb = nullptr;
			}

		public:
			multicast_process(const boost::shared_ptr<session_info_t>& session_info)
			{
				_session_info = session_info;
			}

			void start()
			{
				HL_STRAND_ENSURE(&multicast_process::start, shared_from_this());
				go();
			}

			
			void stop()
			{
				HL_STRAND_ENSURE(&multicast_process::stop, shared_from_this());
				close();
			}

			void set_setup_flag(const rtp_t& rtp, rtp_encoder_t type)
			{
				HL_STRAND_ENSURE(&multicast_process::set_setup_flag, shared_from_this(), rtp, type);
				if (_dead)
					return;
				
				if (_session_info && !_session_info->st[type].setup_flag)
				{
					_session_info->st[type] = rtp;

				}
			}

			rtp_t get_setup_flag(rtp_encoder_t type)
			{
				return _session_info->st[type];
			}

		};

		struct multicast_info
		{
			std::map<std::pair<unsigned short, unsigned short>, std::pair<std::shared_ptr<multicast_process>, unsigned int> > multi;
			hl::mutex m;

			bool find(const std::pair<unsigned short, unsigned short>& key)
			{
				hl::mutex::scoped_lock lock(m);
				auto it = multi.find(key);
				if (it != multi.end())
				{
					return true;
				}

				return false;
			}

			rtp_t find_rtp_t(const std::pair<unsigned short, unsigned short>& key, rtp_encoder_t type)
			{
				hl::mutex::scoped_lock lock(m);
				rtp_t rtp{};
				auto it = multi.find(key);
				if (it != multi.end())
				{
					rtp = it->second.first->get_setup_flag(type);
				}

				return rtp;
			}

			int add(const std::pair<unsigned short, unsigned short>& key, const boost::shared_ptr<session_info_t>& value)
			{
				hl::mutex::scoped_lock lock(m);
				auto it = multi.find(key);
				if (it != multi.end())
				{
					it->second.second++;
					for (int i = 0; i < rtp_encoder_max; i++)
					{
						if(value->st[i].setup_flag)
							it->second.first->set_setup_flag(value->st[i], (enum rtp_encoder_t)i);
					}
					RTSP_SERVER_DBG("~client start multicast, all client num=%1%\n", it->second.second);
					return 0;
				}

				if (!net_interface::rtsp_streaming_bandwidth(value->remote_ip, value->remote_port, value->s_t.chn, value->s_t.stream_type, false, value->st[rtp_video].setup_flag, value->st[rtp_audio].setup_flag))
				{
					return 453;
				}
				std::shared_ptr<multicast_process> mp = std::make_shared<multicast_process>(value);
				mp->start();
				multi.emplace(key, std::pair<std::shared_ptr<multicast_process>, unsigned int>(mp, 1));
				return 0;
			}

			void erase(const std::pair<unsigned short, unsigned short>& key)
			{
				hl::mutex::scoped_lock lock(m);
				auto it = multi.find(key);
				if (it == multi.end())
					return;
				it->second.second--;
				if (!it->second.second)
				{
					RTSP_SERVER_DBG("~client stop multicast, all client num=%1%\n", it->second.second);
					it->second.first->stop();
					multi.erase(key);
				}
			}

			static multicast_info& instance()
			{
				static multicast_info mi;
				return mi;
			}
		};


		struct message
		{
			friend class server;
			struct handler : public boost::enable_shared_from_this<handler>
			{
			private:
				boost::shared_ptr<session_info_t> _session_info;
				bool _dead;
				int _status_code{200};
				unsigned int _max_channel;
				unsigned int _max_stream;
				unsigned int _max_connection;
				unsigned int _video_bw;
				unsigned int _audio_bw;
				boost::shared_ptr<helper::header_parser> _parser;
				user_auth::auth_result_2 _ar;
				boost::shared_ptr<playback_info_t> _playback_info;
				std::function<std::string()> _metadata_init_cb{ nullptr };
				std::function<bool()> _multi_is_open_cb{ nullptr };
				const boost::asio::strand<boost::asio::io_context::executor_type> &_ioc;
				
			public:
				handler(const server::param_t& info, const boost::shared_ptr<session_info_t>& session_info, const boost::asio::strand<boost::asio::io_context::executor_type> &ioc,  bool is_over_http = false) : _session_info(session_info), _dead(false),  _status_code(-1),
					_max_channel(info.max_channel), _max_stream(info.max_stream), _max_connection(info.max_connection), _ioc(ioc)
				{
					_video_bw = 0;
					_audio_bw = 0;	
					_metadata_init_cb = info.metadata_init_cb;
					_multi_is_open_cb = info.multi_is_open_cb;
					_session_info->method = OPTIONS;
					_session_info->cseq = 0;
					_session_info->state_t = STATE_INIT;
					_session_info->session_timout = info.timeout;
					_session_info->session_id = boost::str(boost::format("%1%") % random_u_type::build_hash_value());
					
					for (int i = 0; i < rtp_encoder_max; i++)
					{
						_session_info->st[i].seq = 0;
						_session_info->st[i].rtptime = 0;
						_session_info->st[i].setup_flag = false;
						_session_info->st[i].marker = 0;
						_session_info->st[i].exthdr_len = 0;
					}
					if (is_over_http)
						_session_info->transport = HTTP;
					_session_info->backchannel = false;
					_session_info->metadata = false;
					_session_info->onvif_metadata = false;
					_session_info->smart_metadata = false;
					
					_session_info->need_auth_cb = info.need_auth_cb;
					_session_info->need_utc_ex = info.need_utc_ex;
					_session_info->get_talkback_info_cb = info.get_talkback_info_cb;
					_session_info->poe_need_auth_cb = info.poe_need_auth_cb;
					_session_info->smart_recording_cb = info.smart_recording_cb;
				}
				~handler()
				{
					RTSP_SERVER_DBG("~message handler\n");
				}

				void close()
				{
					if (!_dead)
					{
						RTSP_SERVER_DBG("message handler\n");
						_dead = true;
						
						if(!_session_info->web_session_id.empty())
						{
							hl::expiration::erase_notify(web::login::get_scope(), _session_info->web_session_id, _session_info->web_nid);	
						}
						if(_session_info)
						{
							RTSP_SERVER_DBG("close = %1%\n", _session_info->s_t.chn);
							net_interface::rtsp_connect_break(_session_info->remote_ip, _session_info->url_type, _session_info->s_t.stream_type);
							_session_info->renew_cb = NULL;
							_session_info->web_notify_cb = NULL;
							_session_info->need_auth_cb  = NULL;
							_session_info->need_utc_ex = NULL;
							_session_info->get_talkback_info_cb = NULL;
							_session_info->poe_need_auth_cb = NULL;
							if(_session_info->smart_recording_cb)
							{
								_session_info->smart_recording_cb(_session_info->remote_ip, _session_info->remote_port, 2, _session_info->smart_record_flag);
							}
							_session_info->smart_recording_cb = NULL;
							if(_session_info->backchannel)
							{
								net_interface::chat_destroy();
							}
						}	
						_metadata_init_cb = nullptr;
						_session_info.reset();
						_parser.reset();
						_playback_info.reset();
						
					}
				}
				
				void audio_backchannel(const char *packet, int packe_len)
				{
					if(packe_len > (int)sizeof(rtp_header))
					{
						rtp_header *rh = (rtp_header *)packet;
						if(rh->v == 2 && rh->p == 0  && rh->cc == 0 && (rh->pt == 0 || rh->pt == 8  || rh->pt == 98))
						{
							auto audio_encode = RSAudioEncodeG711U;
							if(rh->x == 1 && packe_len > (int)(sizeof(rtp_header) + 4))
							{
								unsigned short extend_length = ntohs((unsigned short)(*(unsigned short*)(packet +  sizeof(rtp_header) + 2)));
								unsigned short ex_size = 4 + extend_length * 4;
								if (packe_len < (int)(ex_size + sizeof(rtp_header)))
								{
									return ;
								}
								
								if(rh->pt == 98)
									audio_encode = AAC;
								else if(rh->pt == 8)
									audio_encode = RSAudioEncodeG711A;
							

								net_interface::chat_audio_data(packet +  sizeof(rtp_header) + ex_size, packe_len - sizeof(rtp_header) - ex_size, audio_encode);
							}
							else
							{
								if(rh->pt == 98)
									audio_encode = AAC;
								else if(rh->pt == 8)
									audio_encode = RSAudioEncodeG711A;

								net_interface::chat_audio_data(packet +  sizeof(rtp_header), packe_len - sizeof(rtp_header), audio_encode);
							}
						}
					}
				}

				void build_record_parm(RfsFrameInterface::SearchInfo& parm, time_t starttime = 0, time_t endtime = 0)
				{
					memset_s(&parm, sizeof(RfsFrameInterface::SearchInfo), 0, sizeof(RfsFrameInterface::SearchInfo));
					parm.chn = _session_info->s_t.chn - 1;
					parm.streamType = _session_info->s_t.stream_type;
					parm.recordType = _playback_info->recordtype;
					struct tm start, end;
					starttime += _playback_info->start_time;
					starttime = starttime > _playback_info->end_time ? _playback_info->end_time : starttime;
					gmtime_r(&starttime, &start);

					parm.startTime.year = start.tm_year + 1900;
					parm.startTime.month = start.tm_mon + 1;
					parm.startTime.day = start.tm_mday;
					parm.startTime.hour = start.tm_hour;
					parm.startTime.minute = start.tm_min;
					parm.startTime.second = start.tm_sec;

					if(endtime)
					{
						endtime += _playback_info->start_time;
						endtime = endtime > _playback_info->end_time ? _playback_info->end_time : endtime;
					}
					else
						endtime = _playback_info->end_time;
					gmtime_r(&endtime, &end);

					parm.endTime.year = end.tm_year + 1900;
					parm.endTime.month = end.tm_mon + 1;
					parm.endTime.day = end.tm_mday;
					parm.endTime.hour = end.tm_hour;
					parm.endTime.minute = end.tm_min;
					parm.endTime.second = end.tm_sec;

				}

				
				void build_play_notify(std::string& msg)
				{
					msg += boost::str(boost::format("PLAY_NOTIFY %1%")  % _session_info->uri);
					msg.append(" RTSP/1.0\r\n");

					_session_info->notify_cseq = _session_info->cseq + 1;
					msg += boost::str(boost::format("CSeq: %1%\r\nNotify-Reason: end-of-stream\r\n") % _session_info->notify_cseq);
					msg += boost::str(boost::format("Request-Status: cseq=%1% status=200 reason=\"OK\"\r\n")% _session_info->cseq);
					_session_info->cseq++;
					std::string rtp_info;
					for(int i = 0; i < rtp_backchannel; i++)
					{
						if (_session_info->st[i].setup_flag)
						{
							if (!rtp_info.empty())
								rtp_info += ",";
							
							if (_playback_info)
							{
								if(_parser->query().empty())
									rtp_info += boost::str(boost::format("url=%1%/trackID=%2%;seq=%3%;rtptime=%4%") % _session_info->uri % (i + 1) % _session_info->st[i].seq % _session_info->st[i].rtptime);								
								else
									rtp_info += boost::str(boost::format("url=%1%&trackID=%2%;seq=%3%;rtptime=%4%") % _session_info->uri % (i + 1) % _session_info->st[i].seq % _session_info->st[i].rtptime);								
							}
						}
					}
					if (!rtp_info.empty())
						msg += boost::str(boost::format("RTP-Info: %1%\r\n") % rtp_info);
					msg += boost::str(boost::format("Session: %1%\r\n") % _session_info->session_id);
					build_date(msg);
					msg += "\r\n";
					
					if (_session_info->transport == HTTP)
					{
						msg = web::base64::encode(msg.c_str(), msg.size());
					}

				}

				void build_announce(std::string& msg, const RSFrameHead& rh)
				{
					std::string body;
					const boost::posix_time::ptime now = boost::posix_time::microsec_clock::local_time();
					const boost::posix_time::time_duration td = now.time_of_day();
					body += "v=0\r\n";
					body += boost::str(boost::format("o=- %1% %2% IN IP4 %3%\r\n") % td.total_microseconds() % td.total_microseconds() % _session_info->remote_ip);
					body += "s=RTSP Session\r\n";
					body += "c=IN IP4 0.0.0.0\r\n";
					body += "t=0 0\r\n";

					if (rh.FrameType == RSAFrame)
						build_audio_sdp(body, &rh);//audio
					else
						build_video_sdp(body, &rh);		
					body += "\r\n";
					
					msg += boost::str(boost::format("ANNOUNCE %1%") % _session_info->uri);
					msg.append(" RTSP/1.0\r\n");

					_session_info->notify_cseq = _session_info->cseq + 1;
					msg += boost::str(boost::format("CSeq: %1%\r\n") % _session_info->notify_cseq);
					build_date(msg);
					msg += boost::str(boost::format("Content-Length: %1%\r\n\r\n") % body.size());
					msg += body;
					
					if (_session_info->transport == HTTP)
					{
						msg = web::base64::encode(msg.c_str(), msg.size());
					}
				}
				
				int parse_build(const char* buf, int len, std::string& write_buf)
				{
					write_buf.clear();
					if (parse(buf, len) != -1)
						build(write_buf);
					return _status_code;
				}
				
				void build_error(std::string& msg, int status_code = -1)
				{
					if (status_code != -1)
						_status_code = status_code;
					RTSP_SERVER_DBG("_status_code = %1%\n", _status_code);
					boost::container::vector<field_type> fields;
					if (_status_code == UNAUTHORIZED)
					{
						for (auto i : _session_info->authenticate)
							fields.emplace_back("WWW-Authenticate", i);
						if (_session_info->authenticate.empty())
							_status_code = BAD_REQUEST;
					}
					build_head(msg, fields, _session_info->cseq, _status_code, method_code_reason::instance().find_reason(_status_code));
				}
			private:
				int parse_path()
				{
					try
					{
						unsigned int chn = 0, stream_type = 0;
						struct tm start_t{}, end_t{};
						static boost::xpressive::sregex rex = boost::xpressive::sregex::compile(
							std::string()
							+ "rtsp://" + "(.*?)" + ":?" + "([0-9]*)?" + "/" + "(.*?)" 
						);
						std::string s = _parser->path();
						boost::xpressive::smatch what;
						if (regex_match(s, what, rex))
						{
							if (!what[3].str().empty())
							{
								
								if (what[3].str().find("rtsp/streaming") != std::string::npos)
								{
									_session_info->url_type = 0;
									//printf("%s %d\n", __FUNCTION__, __LINE__);
								}
								else if (what[3].str().find("rtsp/playback") != std::string::npos || what[3].str().find("rtsp/download") != std::string::npos)
								{
									if(!_playback_info)
									{
										_session_info->url_type = 1; 
										_playback_info = boost::make_shared<playback_info_t>();
										if(_playback_info)
										{
											_session_info->playback_info = _playback_info; 
											_playback_info->rfi = NULL;
											_playback_info->rate_control = true;
											_playback_info->immediate = false;
											_playback_info->scale = 0;
											_playback_info->ntp_start_time = 0.0;
											_playback_info->ntp_end_time = 0.0;
											_playback_info->cseq = 0;
											_playback_info->is_play = false;
											if(what[3].str() == "rtsp/download")
                                            	_playback_info->record_download = true;
											else
												_playback_info->record_download = false;
                                            _playback_info->now_frame_time = 0;
										}
									}
									
									s = _parser->query("recordtype");
									if (s.empty())
									{
										_playback_info->recordtype = 0xFFFFFFFF;
									}
									else
										_playback_info->recordtype = static_cast<unsigned int>(atoll(s.c_str()));
								
									s = _parser->query("starttime");
									if (s.empty())
									{
										RTSP_SERVER_DBG("no starttime\n");
										return BAD_REQUEST;
									}
									else
									{
#ifndef _WIN32
										if (strptime(s.c_str(), "%Y-%m-%dT%H:%M:%SZ", &start_t) == NULL)
										{
											RTSP_SERVER_DBG("parm error\n");
											return BAD_REQUEST;
										}
#endif			
									}
									s = _parser->query("endtime");
									if (s.empty())
									{
										RTSP_SERVER_DBG("no endtime\n");
										return BAD_REQUEST;
									}
									else
									{
#ifndef _WIN32
										if (strptime(s.c_str(), "%Y-%m-%dT%H:%M:%SZ", &end_t) == NULL)
										{
											RTSP_SERVER_DBG("parm error\n");
											return BAD_REQUEST;
										}
#endif
									}
									
									s = _parser->query("localtime");
									if (s == "true")
									{
										RTSP_SERVER_DBG("localtime = true\n");
										_playback_info->is_local_time = true;
									}
									else
									{
										RTSP_SERVER_DBG("localtime = false\n");
										_playback_info->is_local_time = false;
									}

								}
								else if (what[3].str().find("rtsp/dualtalk") != std::string::npos)
								{
									_session_info->url_type = 2; 
									_session_info->backchannel = true;
									//printf("%s %d\n", __FUNCTION__, __LINE__);
								}
								else if (what[3].str().find("av_stream") != std::string::npos)
								{
									std::string path = what[3].str();
									size_t pos1{}, pos2{};
									if ((pos1 = path.find("ch")) != std::string::npos)
									{
										if ((pos2 = path.find("/", pos1)) != std::string::npos && (pos2 - pos1 - 2))
										{
											_session_info->s_t.chn = atoi(path.substr(pos1 + 2, pos2 - pos1 - 2).c_str());
										
											if (path.find("main") != std::string::npos)
											{
												_session_info->s_t.stream_type = 0;
											}
											else if (path.find("sub") != std::string::npos)
											{
												_session_info->s_t.stream_type = 1;
											}
											else if (path.find("third") != std::string::npos)
											{
												_session_info->s_t.stream_type = 2;
											}
											else
											{
												RTSP_SERVER_DBG("path=%1% url error\n", path);
											}
											return OK;
										}
									}
									RTSP_SERVER_DBG("path=%1% url error\n", path);
									return BAD_REQUEST;
								}
								else if(what[3].str().find("StdCh") != std::string::npos)
								{
									std::string path = what[3].str();
									_session_info->s_t.chn = 1;

									std::size_t pos1 = path.find("StdCh");
									int temp = atoi(path.substr(pos1 + 5).c_str());
									if (temp > (int)_max_stream || temp <= 0)
									{
										RTSP_SERVER_DBG("%1%=%2% %3%=%4%\n", _session_info->s_t.chn, _max_channel, temp,  _max_stream);
										return BAD_REQUEST;
									}

									_session_info->s_t.stream_type = temp -1;
									_session_info->url_type = 0;
									return OK;
								}
								else if (what[3].str().find("ch") != std::string::npos)
								{
									std::string path = what[3].str();
									size_t pos1{}, pos2{}, pos3{};
									pos1 = path.find("ch");
									
									if ((pos2 = path.find("/", pos1)) != std::string::npos && (pos2 - pos1 - 2))
									{
										_session_info->s_t.chn = atoi(path.substr(pos1 + 2, pos2 - pos1 - 2).c_str());

										if (path.size() > pos2 + 1)
										{
											pos3 = path.find("/", pos2 + 1);
											if (pos3 != std::string::npos)
											{
												_session_info->s_t.stream_type = atoi(path.substr(pos2 + 1, pos3 - pos2).c_str());
											}
											_session_info->s_t.stream_type = atoi(path.substr(pos2 + 1, path.size() - pos2 - 1).c_str());
										}

										if(_session_info->s_t.chn <= 0 || _session_info->s_t.chn > _max_channel)
										{
											RTSP_SERVER_DBG("%1%=%2%\n", _session_info->s_t.chn, _max_channel);
											return BAD_REQUEST;
										}
											
										if (_session_info->s_t.stream_type > _max_stream - 1)
										{
											RTSP_SERVER_DBG("%1%=%2% %3%=%4%\n", _session_info->s_t.chn, _max_channel, _session_info->s_t.stream_type,  _max_stream - 1);
											return BAD_REQUEST;
										}

										_session_info->url_type = 0;								
										return OK;
									}
									
									RTSP_SERVER_DBG("url error\n");
									return BAD_REQUEST;
								}
								else
								{
									RTSP_SERVER_DBG("url error\n");
									return BAD_REQUEST;
								}
							}
							else
							{
								RTSP_SERVER_DBG("6666\n");
								return BAD_REQUEST;
							}

							s = _parser->query("channel");
							if (s.empty())
							{
								RTSP_SERVER_DBG("channel empty\n");
								return BAD_REQUEST;
							}
							else
								chn = atoi(s.c_str());
						
							s = _parser->query("subtype");
							if (!s.empty())
								stream_type = atoi(s.c_str());

							if (_parser->query("metadata") == "true")
							{
								RTSP_SERVER_DBG("setup metadata\n");
								_session_info->metadata = true;
							}

							if (_parser->query("onvif_metadata") == "true")
							{
								RTSP_SERVER_DBG("setup onvif_metadata\n");
								_session_info->onvif_metadata = true;
							}

							if (_parser->query("smart_metadata") == "true")
							{
								RTSP_SERVER_DBG("setup smart_metadata\n");
								_session_info->smart_metadata = true;
							}

							if(_session_info->need_utc_ex && !_session_info->utc_extension_flag)
							{
								_session_info->utc_extension = _session_info->need_utc_ex(_parser->path() + '?' + _parser->query());
								_session_info->utc_extension_flag = true;
							}

							if (_parser->query("extensions") == "true")
							{
								_session_info->extensions = true;
							}

							if (_parser->query("multicast") == "true")
							{
								if (_multi_is_open_cb)
								{
									if (!_multi_is_open_cb())
										return 501;
								}
								_session_info->multicast = true;
								if(!_session_info->mi)
									_session_info->mi = std::make_shared<multicast_t>();
							}

							if(_parser->query("smart_recording") == "true")
							{
								RTSP_SERVER_DBG("supplementation footage\n");
								_session_info->smart_record_flag = true;
							}

							if(_parser->get_header_value("require") == "www.onvif.org/ver20/backchannel")
								_session_info->backchannel = true;
							
							if (_session_info->method == DESCRIBE || _session_info->method == OPTIONS  || _session_info->method == SETUP)
							{
								_session_info->s_t.chn = chn;	
								if(!_session_info->backchannel)
								{
									if(chn < 0 || chn > _max_channel)
										return BAD_REQUEST;
								}
								
								_session_info->s_t.stream_type = stream_type;
								if (_playback_info)
								{
									time_t utc, rtc;
									struct tm tm{};
									time(&rtc);
#ifndef _WIN32
									gmtime_r(&rtc, &tm);
#else
									gmtime_s(&tm, &rtc);
#endif
									utc = mktime(&tm);
									_playback_info->timediff = rtc - utc;
									
									if (_playback_info->is_local_time)
									{
										_playback_info->start_time = mktime(&start_t) + _playback_info->timediff;
										_playback_info->end_time = mktime(&end_t) + _playback_info->timediff;
										RTSP_SERVER_DBG("start_time : %1%\n", _playback_info->start_time);
									}
									else
									{
										_playback_info->start_time = mktime(&start_t) + _playback_info->timediff + _playback_info->timediff;
										_playback_info->end_time = mktime(&end_t) + _playback_info->timediff + _playback_info->timediff;
										RTSP_SERVER_DBG("start_time : %1%\n", _playback_info->start_time);
									}
									
									if (_playback_info->start_time && _playback_info->end_time && _playback_info->start_time > _playback_info->end_time)
									{
										RTSP_SERVER_DBG("parm error\n");
										return BAD_REQUEST;
									} 
									_playback_info->ntp_end_time = _playback_info->end_time - _playback_info->start_time;
									RTSP_SERVER_DBG("start:%1%=%2% end:%3%=%4%\n", _playback_info->start_time, mktime(&start_t) + _playback_info->timediff, _playback_info->end_time, mktime(&end_t) + _playback_info->timediff);
								}
								if (!net_interface::rtsp_check_connect(_session_info->remote_ip, _session_info->url_type, _session_info->s_t.stream_type))
									return 453;
							}
							
							if (_session_info->s_t.stream_type > _max_stream - 1)
							{
								RTSP_SERVER_DBG("%1%=%2% %3%=%4%\n", _session_info->s_t.chn, _max_channel, _session_info->s_t.stream_type,  _max_stream - 1);
								return BAD_REQUEST;
							}
						}
					}
					catch (const boost::xpressive::regex_error& e)
					{
						RTSP_SERVER_DBG("regex_error error\n");
						return BAD_REQUEST;
					}

					return OK;
				}

				int parse_cseq()
				{
					std::string cseq_str = _parser->get_header_value("cseq");
					std::string tmp;
					for (size_t i = 0; i < cseq_str.size(); i++)
					{
						if (helper::header_parser::is_num(cseq_str.c_str()[i]))
							tmp += cseq_str.c_str()[i];
						else
							break;
					}
					if (!tmp.empty())
					{
						
						_session_info->cseq++;
						try
						{
							unsigned int cseq = boost::lexical_cast<unsigned int>(tmp);
							if (_session_info->cseq != cseq)
							{
								_session_info->cseq = cseq;
								RTSP_SERVER_DBG("_cseq:%1%, rec_cseq:%2%", _session_info->cseq, cseq);
							}
						}
						catch (const boost::bad_lexical_cast&)
						{
							return BAD_REQUEST;
						}
						
					}
					else
						return BAD_REQUEST;
					return OK;

				}

				

				int parse_authorization()
				{
					if(_session_info->need_auth_cb && !_session_info->need_auth_cb())
						return OK;
					
					if (_session_info->poe_need_auth_cb)
					{
						if (!_session_info->poe_need_auth_cb(_parser->get_header_value("user-agent"), _parser->path()))
							return OK;
					}
					
					if(!_session_info->web_token.empty())
					{
						if(_session_info->web_session_id.empty())
						{
							bool is_playback = false;
							if(_playback_info)
								is_playback = true;
							net_interface:: auth_param ap;
							ap.channel = _session_info->s_t.chn;
							ap.subtype = _session_info->s_t.stream_type;

							if(is_playback)
								ap.type = 1;
							else if(_session_info->backchannel)
								ap.type = 2;
							else
								ap.type = 0;
							
							ap.token = _parser->query("token");
                        	if(!net_interface::rtsp_session_token_auth(ap, _session_info->web_session_id))
                            	return BAD_REQUEST;
							
							boost::shared_ptr<web::login::user_info> ui = boost::static_pointer_cast<web::login::user_info>(hl::expiration::get(web::login::get_scope(), _session_info->web_session_id, _session_info->web_nid, _session_info->web_notify_cb));
							if (ui)
							{
							  	_session_info->web_user_id =  ui->user_id;
								_session_info->user_id = ui->user_id;
							}
						}
						else
						{
												
							if(_session_info->web_token != _parser->query("token"))
								 return BAD_REQUEST;
						}
							
					}
					else
					{
						bool is_invok_auth2 = false;
						user_auth::auth_result_2 _ar;
						_session_info->authenticate.clear();
						if(net_interface::chk_md5_switch(1))
						{
							std::string authenticate;
							_ar = digest_server::authenticate(_parser->get_header_value("authorization"), authenticate, _parser->method().c_str(), _session_info->remote_ip, is_invok_auth2, parse_details::rfc2069, parse_details::rtsp);
							_session_info->authenticate.emplace_back(authenticate);	
						}
						else if(net_interface::chk_sha256_switch(1))
						{
							std::string authenticate;
							_ar = digest_server::authenticate(_parser->get_header_value("authorization"), authenticate, _parser->method().c_str(), _session_info->remote_ip, is_invok_auth2, parse_details::rfc7616_sha256_only, parse_details::rtsp);
							_session_info->authenticate.emplace_back(authenticate);	
						}
						_session_info->user_id = _ar.user_id;
						
						if (_ar.result != 0)
						{
								return UNAUTHORIZED;
						}
						
					}		

					if (_playback_info)
					{

						if (_playback_info->record_download)
						{
#ifdef RTSP_IPC_AUTH
							if (!UserManage::instance()->canBackup(atoi(_session_info->user_id.c_str()), _session_info->s_t.chn - 1, 1))
								return UNAUTHORIZED;
#else
							if (!UserManage::instance()->canBackup(atoi(_session_info->user_id.c_str()), _session_info->s_t.chn - 1))
								return UNAUTHORIZED;
#endif
						}
						else
						{
#ifdef RTSP_IPC_AUTH
							if (!UserManage::instance()->canPlayback(atoi(_session_info->user_id.c_str()), _session_info->s_t.chn - 1, 1))
								return UNAUTHORIZED;
#else
							if (!UserManage::instance()->canPlayback(atoi(_session_info->user_id.c_str()), _session_info->s_t.chn - 1))
								return UNAUTHORIZED;
#endif
						}

					}
					else if (_session_info->backchannel)
					{
#ifdef RTSP_IPC_AUTH
						if (!UserManage::instance()->judgeAuthority(atoi(_session_info->user_id.c_str()), UserManage::GA_AudioCtrl, 1))
							return UNAUTHORIZED;
#else
						if (!UserManage::instance()->judgeAuthority(atoi(_session_info->user_id.c_str()), UserManage::GA_AudioCtrl))
							return UNAUTHORIZED;
#endif		
					}
					else
					{
#ifdef RTSP_IPC_AUTH
						if (!UserManage::instance()->canPreview(atoi(_session_info->user_id.c_str()), _session_info->s_t.chn - 1, 1))
							return UNAUTHORIZED;
#else
						if (!UserManage::instance()->canPreview(atoi(_session_info->user_id.c_str()), _session_info->s_t.chn - 1))
							return UNAUTHORIZED;
#endif
					}

					return OK;
				}

#define PARSE_FUN(f) \
	_status_code = f(); \
	if (_status_code != OK) \
		return _status_code; \

				int parse_option()
				{
					PARSE_FUN(parse_path)
					PARSE_FUN(parse_cseq)
					_session_info->method = OPTIONS;
					return _status_code;
				}

				int parse_describe()
				{
					PARSE_FUN(parse_path)
					PARSE_FUN(parse_cseq)
					PARSE_FUN(parse_authorization)
					_session_info->method = DESCRIBE;
					return _status_code;
				}

				int parse_setup_query()
				{
					std::string trackID;
					if(_parser->query().empty())
					{
						std::string path = _parser->path();
						std::size_t pos = path.find("trackID=");
						if(pos == std::string::npos || pos + 8 == path.size())
							return BAD_REQUEST;
						trackID = path.substr(pos + 8);
					}
					else
						trackID = _parser->query("trackID");

					_session_info->backchannel = false;
					_session_info->metadata = false;
					_session_info->onvif_metadata = false;
					_session_info->smart_metadata = false;
					if (trackID == "1")
					{
						if(_session_info->st[rtp_video].setup_flag)
							return 459;
						_session_info->st[rtp_video].setup_flag = true;
						_session_info->now_encoder = rtp_video;
						if(_session_info->extensions)
						{
							_session_info->metadata = true;
							_session_info->st[rtp_metadata].interleaved[0] = 0x04;
							_session_info->st[rtp_metadata].interleaved[1] = 0x05;
						}
					}
					else if (trackID == "2")
					{
						if(_session_info->st[rtp_audio].setup_flag)
							return 459;
						_session_info->st[rtp_audio].setup_flag = true;
						_session_info->now_encoder = rtp_audio;
					}
					else if (trackID == "3" && !_playback_info)
					{
						_session_info->backchannel = true;
						net_interface::chat_create(_session_info->s_t.chn);
						if(_session_info->st[rtp_backchannel].setup_flag)
							return 459;
						_session_info->st[rtp_backchannel].setup_flag = true;
						_session_info->now_encoder = rtp_backchannel;
					}
					else if (trackID == "4")
					{
						RTSP_SERVER_DBG("play chn=%1% subtype=%2% smart_metadata\n", _session_info->s_t.chn, _session_info->s_t.stream_type);
						_session_info->smart_metadata = true;
						if(_session_info->st[rtp_smart_metadata].setup_flag)
							return 459;
						_session_info->st[rtp_smart_metadata].setup_flag = true;
						_session_info->now_encoder = rtp_smart_metadata;
					}
					else if (trackID == "5")
					{
						RTSP_SERVER_DBG("play chn=%1% subtype=%2% onvif_metadata\n", _session_info->s_t.chn, _session_info->s_t.stream_type);
						_session_info->onvif_metadata = true;
						if (_session_info->st[rtp_metadata].setup_flag)
							return 459;
						if (_metadata_init_cb)
						{
							_session_info->metadata_init_cb = _metadata_init_cb;
							std::string  metadata_init = _session_info->metadata_init_cb();
							_session_info->metadata_init.reserve(sizeof(RSFrameHead) + metadata_init.size());
							_session_info->metadata_init.resize(sizeof(RSFrameHead));
							RSFrameHead* rh = (RSFrameHead *)_session_info->metadata_init.data();
							rh->FrameTag = RSFrameTag;
							rh->FrameSize = metadata_init.size();
							rh->FrameType = 'M';
							_session_info->metadata_init.append(metadata_init);
						}
					
						_session_info->st[rtp_metadata].setup_flag = true;
						_session_info->now_encoder = rtp_metadata;
					}
					else
					{
					    if(_playback_info)
                        {
                        	_session_info->now_encoder = rtp_video;
                            _playback_info->record_download = true;
                            _session_info->st[rtp_audio].setup_flag = true;
                            _session_info->st[rtp_video].setup_flag = true;
                            return OK;
                        }
						RTSP_SERVER_DBG("trackID=%1%\n",trackID);
						return BAD_REQUEST;
					}
					return OK;
				}
				int parse_setup_transport()
				{
					std::string transport = _parser->get_header_value("transport");
					if (transport.empty())
						return BAD_REQUEST;
					try
					{
						_session_info->stream_type = rtp_unicast;
						boost::char_separator<char> sep(";");
						boost::tokenizer<boost::char_separator<char> > tok(transport, sep);
						for (boost::tokenizer<boost::char_separator<char> >::iterator it = tok.begin(); it != tok.end(); ++it)
						{
							if ((*it) ==  "RTP/AVP/TCP")
					        {
					        	if (_session_info->transport != HTTP)
									_session_info->transport = TCP;
					        }
							else if ((*it) ==  "RTP/AVP" || (*it) ==  "RTP/AVP/UDP")
					        {
					        	_session_info->transport = UDP;
					        }
							else if ((*it) ==  "unicast")
					        {
					        	_session_info->stream_type = rtp_unicast;
					        }
							else if ((*it) ==  "multicast")
					        {
					        	_session_info->stream_type = rtp_multicast;
					        }
							else if ((*it).find("client_port") != std::string::npos && _session_info->transport == UDP)
					        {
								if (sscanf_s((*it).c_str(), "client_port=%hd-%hd", &_session_info->st[_session_info->now_encoder].client_port[0], &_session_info->st[_session_info->now_encoder].client_port[1]) != 2)
								{
									RTSP_SERVER_DBG(" %1%\n",*it);
									return BAD_REQUEST;
								}							
					        }
							else if ((*it).find("interleaved") != std::string::npos && _session_info->transport != UDP)
					        {
								if (sscanf_s((*it).c_str(), "interleaved=%hd-%hd", &_session_info->st[_session_info->now_encoder].interleaved[0], &_session_info->st[_session_info->now_encoder].interleaved[1]) != 2)
								{
									RTSP_SERVER_DBG(" %1%\n",*it);
									return BAD_REQUEST;
								}														
					        }
						}
					}
					catch (std::exception& e)
					{
						RTSP_SERVER_DBG("try catch\n");
						return BAD_REQUEST;
					}

					
					
					return OK;
				}

				int parse_setup()
				{					
					PARSE_FUN(parse_path)
					PARSE_FUN(parse_cseq)
					PARSE_FUN(parse_authorization)
					PARSE_FUN(parse_setup_query)
					PARSE_FUN(parse_setup_transport)
					_session_info->method = SETUP;
					return _status_code;
				}

				int parse_session()
				{
					if (_parser->get_header_value("session") == _session_info->session_id)
					{
						return OK;
					}
					RTSP_SERVER_DBG("session = %1% %2%\n", _parser->get_header_value("session"), _session_info->session_id);
					return OK;
				}

				int parse_playback_info()
				{

					if(!_playback_info)
						return OK;
					
					if (_parser->get_header_value("rate-control") == "no")
						_playback_info->rate_control = false;
					else 
						_playback_info->rate_control = true;

					//if (_parser->get_header_value("immediate") == "yes")
					//	_playback_info->immediate = true;
					_playback_info->immediate = true;

					std::string scale = _parser->get_header_value("scale");
					if(!scale.empty())
						_playback_info->scale = atof(scale.c_str());
					else
						_playback_info->scale = 1.0;

					scale = _parser->get_header_value("speed");
					if(!scale.empty())
						_playback_info->speed = atof(scale.c_str());
					else
						_playback_info->speed = 1.0;
				
					std::string range_info = _parser->get_header_value("range");

					unsigned int year=0;
					unsigned int month = 0, day = 0, hour = 0, minute = 0, second = 0;

					if (!range_info.empty())
					{
						std::size_t pos1 = 0, pos2 = 0;
						if ((pos1 = range_info.find("clock=")) != std::string::npos)
						{
							if ((pos2 = range_info.find("-")) != std::string::npos)
							{
								_playback_info->timeformat = absolute_time;
								
								if (pos2 - pos1 - 6 > 0)
								{
									auto start_str = range_info.substr(pos1 + 6, pos2 - 6);
									if (sscanf_s(start_str.c_str(), "%04u%02u%02uT%02u%02u%02uZ",
										&year, &month, &day,
										&hour, &minute, &second) != 6)
										return BAD_REQUEST;

								//	RTSP_SERVER_DBG("start_time=%1% end_time=%2%\n", _playback_info->start_time, _playback_info->end_time);
								//	RTSP_SERVER_DBG("range_info=%1% immediate=%2% scale=%3%\n", range_info, _parser->get_header_value("immediate"), _parser->get_header_value("scale"));
								//	printf("rtspserver %d %u/%u/%u_%u:%u:%u\n", __LINE__, year, month, day, hour, minute, second);
									if (pos2 + 1 == range_info.size() && _playback_info->scale < 0)
									{
										_playback_info->end_time = Dt2Sectime(year, month, day, hour, minute, second) + _playback_info->timediff + _playback_info->timediff;
									}
									else
									{
										time_t value = Dt2Sectime(year, month, day, hour, minute, second);
									//	RTSP_SERVER_DBG("value=%1% timediff=%2%\n", value, _playback_info->timediff);
										_playback_info->start_time = value + _playback_info->timediff + _playback_info->timediff;
									//	RTSP_SERVER_DBG("start_time=%1% end_time=%2%\n", _playback_info->start_time, _playback_info->end_time);
									}
								}
								else
									return BAD_REQUEST;
							//	RTSP_SERVER_DBG("pos1=%1% pos2=%2%\n", pos1, pos2);
								if (pos2 + 1 < range_info.size())
								{
								//	RTSP_SERVER_DBG("pos1=%1% pos2=%2% %3%\n", pos1, pos2, range_info.size());
									auto end_str = range_info.substr(pos2 + 1, range_info.size() - pos2 - 1);
									if (sscanf_s(end_str.c_str(), "%04u%02u%02uT%02u%02u%02uZ",
										&year, &month, &day,
										&hour, &minute, &second) != 6)
										return BAD_REQUEST;
									_playback_info->end_time = Dt2Sectime(year, month, day, hour, minute, second) + _playback_info->timediff + _playback_info->timediff;
								}
							}

							_playback_info->ntp_start_time = 0;
							_playback_info->ntp_end_time = labs(_playback_info->end_time - _playback_info->start_time);
							_playback_info->end_time -= 1;
						}
						else if ((pos1 = range_info.find("npt=")) != std::string::npos)
						{
						    _playback_info->ntp_start_time = 0;
							_playback_info->ntp_end_time = labs(_playback_info->end_time - _playback_info->start_time);
							if(range_info == "npt=now-")
							{
								_playback_info->timeformat = now_time;
								if (_playback_info->scale < 0)
									_playback_info->ntp_end_time = _session_info->playback_info->now_frame_time / 1000000 - _playback_info->start_time;
								else
									_playback_info->ntp_start_time = _session_info->playback_info->now_frame_time / 1000000 - _playback_info->start_time;
							}
							
							if ((pos2 = range_info.find("-")) != std::string::npos)
							{
								_playback_info->timeformat = normal_play_time;

								if (range_info.find(":") != std::string::npos)
								{
									unsigned int hh = 0;
									unsigned int mm = 0, ss = 0;
									if (pos2 - pos1 - 4 > 0)
									{
										auto npt_str = range_info.substr(pos1 + 4, pos2 - 4);
										if (sscanf_s(npt_str.c_str(), "%u:%02u:%02u",
											&hh, &mm, &ss) != 3)
											return BAD_REQUEST;

										if (pos2 + 1 == range_info.size() && _playback_info->scale < 0)
											_playback_info->ntp_end_time = hh * 3600 + mm * 60 + ss;
										else
											_playback_info->ntp_start_time = hh * 3600 + mm * 60 + ss;										
									}
									else
									{	
										if (_playback_info->scale < 0)
											_playback_info->ntp_end_time = _playback_info->now_frame_time / 1000000 - _playback_info->start_time;
										else
											_playback_info->ntp_start_time = _playback_info->now_frame_time / 1000000 - _playback_info->start_time;
									}
											
									if (pos2 + 1 < range_info.size())
									{
										auto npt_str = range_info.substr(pos2 + 1, range_info.size() - pos2 - 1);
										if (sscanf_s(npt_str.c_str(), "%u:%02u:%02u",
											&hh, &mm, &ss) != 3)
											return BAD_REQUEST;
										if (pos2 - pos1 - 4 == 0 && _playback_info->scale < 0)
											_playback_info->ntp_start_time = hh * 3600 + mm * 60 + ss;
										else
											_playback_info->ntp_end_time = hh * 3600 + mm * 60 + ss;
									}		
									else
										_playback_info->timeformat = seek_time;
								}
								else
								{
									if (pos2 - pos1 - 4 > 0)
									{
										if (pos2 + 1 == range_info.size() && _playback_info->scale < 0)
										{
										    _playback_info->ntp_end_time = atof(range_info.substr(pos1 + 4, pos2 - 4).c_str());
                                             //RTSP_SERVER_DBG("ntp_start_time=%1% ntp_end_time=%2%\n",_playback_info->ntp_start_time, _playback_info->ntp_end_time);
                                        }
										else
										{
										    _playback_info->ntp_start_time = atof(range_info.substr(pos1 + 4, pos2 - 4).c_str());
                                            // RTSP_SERVER_DBG("ntp_start_time=%1% ntp_end_time=%2%\n",_playback_info->ntp_start_time, _playback_info->ntp_end_time);
                                         }
										
									}
									else
									{	
									     //RTSP_SERVER_DBG("ntp_start_time=%1% ntp_end_time=%2%\n",_playback_info->ntp_start_time, _playback_info->ntp_end_time);
										if (_playback_info->scale < 0)
											_playback_info->ntp_end_time = _playback_info->now_frame_time / 1000000 - _playback_info->start_time;
										else
											_playback_info->ntp_start_time = _playback_info->now_frame_time / 1000000 - _playback_info->start_time;
									}
									
									if (pos2 + 1 < range_info.size())
									{	
									    // RTSP_SERVER_DBG("ntp_start_time=%1% ntp_end_time=%2%\n",_playback_info->ntp_start_time, _playback_info->ntp_end_time);
										if (pos2 - pos1 - 4 == 0 && _playback_info->scale < 0)
											_playback_info->ntp_start_time = atof(range_info.substr(pos2 + 1, range_info.size() - pos2 - 1).c_str());		
										else
											_playback_info->ntp_end_time = atof(range_info.substr(pos2 + 1, range_info.size() - pos2 - 1).c_str());	
									}
									else
										_playback_info->timeformat = seek_time;
								}

							}
							if (_playback_info->ntp_start_time > _playback_info->ntp_end_time)
								std::swap(_playback_info->ntp_start_time, _playback_info->ntp_end_time);
							 if (_playback_info->start_time > _playback_info->end_time)
								std::swap(_playback_info->start_time, _playback_info->end_time);
                              //RTSP_SERVER_DBG("ntp_start_time=%1% ntp_end_time=%2%\n",_playback_info->ntp_start_time, _playback_info->ntp_end_time);
						}
						else
						{
							return 501;
						}
					}
					else
					{	
					    //RTSP_SERVER_DBG("ntp_start_time=%1% ntp_end_time=%2% %3%\n",_playback_info->ntp_start_time, _playback_info->ntp_end_time,  _playback_info->now_frame_time);
					    if(_playback_info->now_frame_time)
						{
						    _playback_info->ntp_start_time = 0;
						    _playback_info->ntp_end_time = labs(_playback_info->end_time - _playback_info->start_time);
    						if (_playback_info->scale < 0)
    							_playback_info->ntp_end_time = _playback_info->now_frame_time / 1000000 - _playback_info->start_time;
    						else
    							_playback_info->ntp_start_time = _playback_info->now_frame_time / 1000000 - _playback_info->start_time;		
                        }
                        //RTSP_SERVER_DBG("ntp_start_time=%1% ntp_end_time=%2%\n",_playback_info->ntp_start_time, _playback_info->ntp_end_time);
						_playback_info->timeformat = no_time;
					}
					
					return OK;
				}


				int parse_play()
				{
					if (!_session_info->st[rtp_video].setup_flag && !_session_info->st[rtp_audio].setup_flag &&
						!_session_info->st[rtp_backchannel].setup_flag && !_session_info->st[rtp_metadata].setup_flag && !_session_info->st[rtp_smart_metadata].setup_flag)
						return BAD_REQUEST;
					//PARSE_FUN(parse_path)

					PARSE_FUN(parse_cseq)
					PARSE_FUN(parse_authorization)
					PARSE_FUN(parse_session)				
					PARSE_FUN(parse_playback_info)
					_session_info->method = PLAY;
					return _status_code;
				}

				int parse_pause()
				{		
					if (!_session_info->st[rtp_video].setup_flag && !_session_info->st[rtp_audio].setup_flag &&
						!_session_info->st[rtp_backchannel].setup_flag && !_session_info->st[rtp_metadata].setup_flag && !_session_info->st[rtp_smart_metadata].setup_flag)
						return BAD_REQUEST;
					PARSE_FUN(parse_path)
					PARSE_FUN(parse_cseq)
					PARSE_FUN(parse_authorization)
					PARSE_FUN(parse_session)
					_session_info->method = PAUSE;
					return _status_code;
				}

				int parse_teardown()
				{
					PARSE_FUN(parse_path)
					PARSE_FUN(parse_cseq)
					PARSE_FUN(parse_authorization)
					//PARSE_FUN(parse_session)
					_session_info->method = TEARDOWN;
					return _status_code;
				}

				int parse_get_parameter()
				{
					PARSE_FUN(parse_path)
					PARSE_FUN(parse_cseq)
					PARSE_FUN(parse_authorization)
					PARSE_FUN(parse_session)
					_session_info->method = GET_PARAMETER;
					return _status_code;
				}

				int parse_set_parameter()
				{
					PARSE_FUN(parse_path)
					PARSE_FUN(parse_cseq)
					PARSE_FUN(parse_authorization)
					PARSE_FUN(parse_session)
					_session_info->method = SET_PARAMETER;
					return _status_code;
				}

				int parse(const char* buf, int len)
				{
					boost::tribool result;
					const char* pbody = NULL;
					_parser = boost::make_shared<helper::header_parser>();
					boost::tie(result, pbody) = _parser->parse(buf, len, false);
					if (!result || boost::indeterminate(result))
					{
					//	RTSP_SERVER_DBG("error body=%1%\n", std::string(buf, len));
						RTSP_SERVER_DBG("Request parse error");
						_status_code = -1;
						return _status_code;
					}

					if(_session_info->web_token.empty())
						_session_info->web_token = _parser->query("token");
					
					if (_session_info->uri.empty())
					{
						if(_parser->query().empty())
							_session_info->uri = _parser->path();
						else
							_session_info->uri = _parser->path() + '?' + _parser->query();
					}
						
					switch (method_code_reason::instance().find_method(_parser->method()) - 1)
					{
					case  OPTIONS:
						parse_option();
						break;
					case  DESCRIBE:
						parse_describe();
						break;
					case  SETUP:
						parse_setup();
						break;
					case  PLAY:
						parse_play();
						break;
					case  PAUSE:
						parse_pause();
						break;
					case  TEARDOWN:
						parse_teardown();
						break;
					case  GET_PARAMETER:
						parse_get_parameter();
						break;
					case  SET_PARAMETER:
						parse_set_parameter();
						break;
					default:
						_status_code = METHOD_NOT_ALLOWED;
						break;
					}

					
					if (_status_code != OK && _status_code != UNAUTHORIZED)
						_session_info->state_t = STATE_STOP;
					return _status_code;
				}

				void build_date(std::string& msg)
				{
					char date_str[32];
					struct tm t1;
					time_t tt;
					time(&tt);

					localtime_r(&tt, &t1);
					memset_s(date_str, sizeof(date_str), 0, sizeof(date_str));

					strftime(date_str, sizeof(date_str), "%a, %d %b %Y %T GMT", &t1);
					msg += "Date: ";
					msg += date_str;
					msg += "\r\n";
				}

				void build_head(std::string& msg, const boost::container::vector<field_type>& fields, unsigned int &cseq,  int status = 200, const boost::string_view& code = "OK")
				{
					msg.clear();
					msg += boost::str(boost::format("RTSP/1.0 %1% %2%\r\nCSeq: %3%\r\n") % status % code % cseq);
					for (size_t i = 0; i < fields.size(); i++)
					{
						msg.append(fields[i].first);
						msg.append(": ");
						msg.append(fields[i].second);
						msg.append("\r\n");
					}
					build_date(msg);
					msg.append("\r\n");
				}


				void build_option(std::string& msg)
				{
					boost::container::vector<field_type> fields;
					fields.emplace_back("Public", "OPTIONS, DESCRIBE, PLAY, PAUSE, SETUP, TEARDOWN, SET_PARAMETER, GET_PARAMETER");
					build_head(msg, fields, _session_info->cseq);
				}

				void build_rtsp_i_t_media_info(std::string& msg, std::string& type, char* frame_ptr, unsigned int frame_size)
				{
					if (type == "JPEG" || frame_ptr == NULL || frame_size < 5)
						return;
					char* vps = NULL;
					unsigned int vps_len = 0;
					char* sps = NULL;
					unsigned int sps_len = 0;
					char* pps = NULL;
					unsigned int pps_len = 0;
					// unsigned int begin_code = 1; //00 00 00 01
					// frame_ptr += sizeof(begin_code);
					// frame_size -= sizeof(begin_code);
					unsigned int nal_len = 0;
					unsigned int code_len = 0;
					while (1)
					{
						if (get_next_nalu(frame_ptr, frame_size, nal_len, code_len) == NULL)
						{
							nal_len = frame_size;
						}
						if(!nal_len)
						{
							frame_ptr += nal_len + code_len;
							frame_size -= nal_len + code_len;
							continue;
						}
						if (type == "H264")
						{
							nalu_header_h264* nalu = (nalu_header_h264*)frame_ptr;
							if (!nalu->f)
							{
								if (nalu->type == NAL_SPS)
								{
									sps = frame_ptr;
									sps_len = nal_len;
								}
								else if (nalu->type == NAL_PPS)
								{
									pps = frame_ptr;
									pps_len = nal_len;
								}
								if (sps != NULL && sps_len > 3 && pps != NULL)
								{
									msg += boost::str(boost::format("a=fmtp:96 profile-level-id=%02x%02x%02x; packetization-mode=1; sprop-parameter-sets=%s,%s\r\n")
										% (int)sps[1] % (int)sps[2] % (int)sps[3] % web::base64::encode(sps, sps_len) % web::base64::encode(pps, pps_len));
									break;
								}
							}
						}
						else if (type == "H265")
						{
							unsigned short tmp = ntohs(*(unsigned short*)frame_ptr);
							nalu_header_h265 nalu;
							memcpy_s(&nalu, sizeof(nalu), &tmp, sizeof(tmp));
							if (!nalu.f)
							{
								if (nalu.type == HEVC_NAL_VPS)
								{
									vps = frame_ptr;
									vps_len = nal_len;
								}
								else if (nalu.type == HEVC_NAL_SPS)
								{
									sps = frame_ptr;
									sps_len = nal_len;
								}
								else if (nalu.type == HEVC_NAL_PPS)
								{
									pps = frame_ptr;
									pps_len = nal_len;
								}
								if (sps != NULL && pps != NULL)
								{
									msg.append(boost::str(boost::format("a=fmtp:96 sprop-vps=%1%; sprop-sps=%2%; sprop-pps=%3%\r\n")% web::base64::encode(vps, vps_len) % web::base64::encode(sps, sps_len) % web::base64::encode(pps, pps_len)));
									break;
								}
							}
						}
						if (nal_len == frame_size)
						{
							break;
						}
						else
						{
							frame_ptr += nal_len + code_len;
							frame_size -= nal_len + code_len;
						}
					}
				}

				void build_video_sdp(std::string& msg, const RSFrameHead* rh)
				{
					if (rh)
					{
						_session_info->st[rtp_video].encode_type = rh->EncodeType;
						_session_info->st[rtp_video].pt = 96;
						switch (rh->EncodeType)
						{
						case RSVideoEncodeH264:
						case RSVideoH264FFMPEG:
							_session_info->st[rtp_video].type = "H264";
							break;
						case RSVideoEncodeMPEG4:
						case RSVideoEncodeMJPEG:
						case RSVideoEncodeJPEG:
							_session_info->st[rtp_video].pt = 26;
							_session_info->st[rtp_video].type = "JPEG";
							_session_info->jfh = std::make_shared<jpeg_frame_handler>();
							break;
						case RSVideoEncodeH265:
						case RSVideoH265FFMPEG:
							_session_info->st[rtp_video].pt = 96;
							_session_info->st[rtp_video].type = "H265";
							break;
						default:
							_session_info->st[rtp_video].type = "H264";
							break;
						}
						_session_info->st[rtp_video].video_framerate = rh->VideoHead.FrameRate;
						_session_info->st[rtp_video].video_height = rh->VideoHead.Height;
						_session_info->st[rtp_video].video_width = rh->VideoHead.Width;

						msg += boost::str(boost::format("m=video 0 RTP/AVP %1%\r\n") % _session_info->st[rtp_video].pt);
						if (_session_info->multicast)
						{
							net_interface::rtsp_multicast_endpoint(_session_info->s_t.chn, _session_info->s_t.stream_type, rtp_video, _session_info->mi->endpoint[rtp_video], _session_info->mi->ttl);
							msg += boost::str(boost::format("c=IN IP4 %1%\r\n") % _session_info->mi->endpoint[rtp_video].address().to_string());
						}

						if(_parser->query().empty())
							msg += boost::str(boost::format("a=control:%1%/trackID=1\r\n") % _session_info->uri);
						else
							msg += boost::str(boost::format("a=control:%1%&trackID=1\r\n") % _session_info->uri);	
						
						msg += boost::str(boost::format("a=rtpmap:%1% %2%/90000\r\n") % _session_info->st[rtp_video].pt % _session_info->st[rtp_video].type);
						int frame = rh->VideoHead.FrameRate;
						if (_video_bw)
							msg += boost::str(boost::format("b=AS:%1%\r\n") % _video_bw);
						msg += boost::str(boost::format("a=framerate:%1%\r\n") % frame);
						msg += boost::str(boost::format("a=x-dimensions:%1%,%2%\r\n") % rh->VideoHead.Width % rh->VideoHead.Height);

						char* frame_ptr = (char *)rh + sizeof(RSFrameHead);
						build_rtsp_i_t_media_info(msg, _session_info->st[rtp_video].type, frame_ptr, rh->FrameSize);
						msg += "a=recvonly\r\n";
					}
				}

				std::string get_aac_config(unsigned int s, unsigned char channels)
				{
					const unsigned int sample[] = { 96000,88200,64000,48000,44100,32000,24000,22050,16000,12000,11025,8000,7350 };
					unsigned int i;
					for (i = 0; i < sizeof(sample) / sizeof(unsigned int); i++)
					{
						if (sample[i] == s)
							break;
					}

					int profile = 1;
					char ConfigStr[12] = {0};
					snprintf(ConfigStr, sizeof(ConfigStr), "%02x%02x", 
							(unsigned char)((profile + 1) << 3)|(i >> 1), 
							(unsigned char)((i << 7)|(channels<< 3)));
					
					return ConfigStr;
				}

				void set_talkback_encoder_sdp(std::vector<server::talkback_info_t> &vec, const RSFrameHead* rh, std::string &pt, std::string &rtpmap)
				{
					if(vec.size() < 1)
					{
						server::talkback_info_t encInfo;
						encInfo.encodeType = rh->EncodeType;
						encInfo.sampleRate = rh->AudioHead.SampleRate;
						vec.push_back(encInfo);
					}

					for(std::size_t i = 0; i < vec.size(); i++)
					{
						switch (vec[i].encodeType)
						{
						case 0x01:
							rtpmap += boost::str(boost::format("a=rtpmap:8 PCMA/%1%\r\n") % vec[i].sampleRate);
							pt += " 8";
							break;
						case 0x02:
							rtpmap += boost::str(boost::format("a=rtpmap:0 PCMU/%1%\r\n") % vec[i].sampleRate);
							pt += " 0";
							break;
						case 0x03:
							rtpmap += boost::str(boost::format("a=rtpmap:99 PCM/%1%\r\n") % vec[i].sampleRate);
							pt += " 99";
							break;
						case 0x24:
						case 0x04:
							rtpmap += boost::str(boost::format("a=rtpmap:97 G726-16/%1%\r\n") % vec[i].sampleRate);
							pt += " 97";
							break;
						case 0x25:
						case 0x05:
							rtpmap += boost::str(boost::format("a=rtpmap:97 G726-24/%1%\r\n") % vec[i].sampleRate);
							pt += " 97";
							break;
						case 0x26:
						case 0x06:
							rtpmap += boost::str(boost::format("a=rtpmap:97 G726-32/%1%\r\n") % vec[i].sampleRate);
							pt += " 97";
							break;
						case 0x27:
						case 0x07:
							rtpmap += boost::str(boost::format("a=rtpmap:97 G726-40/%1%\r\n") % vec[i].sampleRate);
							pt += " 97";
							break;
						case 0x0a:
							rtpmap += boost::str(boost::format("a=rtpmap:98 mpeg4-generic/%1%/1\r\n") % vec[i].sampleRate);
							pt += " 98";
							break;
						default:
							_session_info->st[rtp_audio].type = "PCMU";
							pt += " 0";
							break;
						}
					}
				}

				void build_audio_sdp(std::string& msg, const RSFrameHead* rh)
				{
#ifdef RTSP_IPC_AUTH
					if (!UserManage::instance()->judgeAuthority(atoi(_session_info->user_id.c_str()), UserManage::GA_AudioCtrl, 1))
						return;
#else
					if (!UserManage::instance()->judgeAuthority(atoi(_session_info->user_id.c_str()), UserManage::GA_AudioCtrl))
						return;
#endif
					if (rh)
					{
						_session_info->st[rtp_audio].encode_type = rh->EncodeType;
						unsigned short bit_rate = 0;
						switch (rh->EncodeType)
						{
						case 0x01:
							_session_info->st[rtp_audio].type = "PCMA";
							_session_info->st[rtp_audio].pt = 8;
							break;
						case 0x02:
							_session_info->st[rtp_audio].type = "PCMU";
							_session_info->st[rtp_audio].pt = 0;
							break;
						case 0x03:
							_session_info->st[rtp_audio].type = "PCM";
							_session_info->st[rtp_audio].pt = 99;
							break;
						case 0x24:
						case 0x04:
							_session_info->st[rtp_audio].type = "G726";
							_session_info->st[rtp_audio].pt = 97;
							bit_rate = 16;
							break;
						case 0x25:
						case 0x05:
							_session_info->st[rtp_audio].type = "G726";
							_session_info->st[rtp_audio].pt = 97;
							bit_rate = 24;
							break;
						case 0x26:
						case 0x06:
							_session_info->st[rtp_audio].type = "G726";
							_session_info->st[rtp_audio].pt = 97;
							bit_rate = 32;
							break;
						case 0x27:
						case 0x07:
							_session_info->st[rtp_audio].type = "G726";
							_session_info->st[rtp_audio].pt = 97;
							bit_rate = 40;
							break;
						case 0x0a:
							_session_info->st[rtp_audio].type = "mpeg4-generic";
							_session_info->st[rtp_audio].pt = 98;
							break;
						default:
							_session_info->st[rtp_audio].type = "PCMU";
							_session_info->st[rtp_audio].pt = 0;
							break;
						}
						msg += boost::str(boost::format("m=audio 0 RTP/AVP %1%\r\n") % _session_info->st[rtp_audio].pt);
						if (_session_info->multicast)
						{
							net_interface::rtsp_multicast_endpoint(_session_info->s_t.chn, _session_info->s_t.stream_type, rtp_audio, _session_info->mi->endpoint[rtp_audio], _session_info->mi->ttl);
							msg += boost::str(boost::format("c=IN IP4 %1%\r\n") % _session_info->mi->endpoint[rtp_audio].address().to_string());
						}

						if(_parser->query().empty())
							msg += boost::str(boost::format("a=control:%1%/trackID=2\r\n") % _session_info->uri);
						else
							msg += boost::str(boost::format("a=control:%1%&trackID=2\r\n") % _session_info->uri);
						
						if (_session_info->st[rtp_audio].type == "G726")
							msg += boost::str(boost::format("a=rtpmap:%1% %2%-%3%/%4%\r\n") % _session_info->st[rtp_audio].pt % _session_info->st[rtp_audio].type % bit_rate % rh->AudioHead.SampleRate);
						else if (_session_info->st[rtp_audio].type == "mpeg4-generic")
						{
							msg += boost::str(boost::format("a=rtpmap:%1% %2%/%3%/1\r\n") % _session_info->st[rtp_audio].pt % _session_info->st[rtp_audio].type % rh->AudioHead.SampleRate);
							std::string aac_config = get_aac_config(rh->AudioHead.SampleRate, rh->AudioHead.Channels);
							msg += boost::str(boost::format("a=fmtp:%1% profile-level-id=15; streamtype=5; mode=AAC-hbr; config=%2%;SizeLength=13; IndexLength=3; IndexDeltaLength=3; Profile=1;\r\n") %  _session_info->st[rtp_audio].pt % aac_config);
						}
						else
							msg += boost::str(boost::format("a=rtpmap:%1% %2%/%3%\r\n") % _session_info->st[rtp_audio].pt % _session_info->st[rtp_audio].type % rh->AudioHead.SampleRate);
						if (_audio_bw)
							msg += boost::str(boost::format("b=AS:%1%\r\n") % _audio_bw);
						if (_playback_info)
							msg += boost::str(boost::format("a=x-onvif-track:AudioTrackToken_%1%_%2%\r\n") % (_session_info->s_t.chn - 1) % (_session_info->s_t.stream_type ? "sub" : "main"));
						msg += "a=recvonly\r\n";

						if (!_playback_info && _session_info->backchannel)
						{
							if(_session_info->s_t.chn == 0)
							{
								msg += "m=audio 0 RTP/AVP 0\r\n";
								if(_parser->query().empty())
									msg += boost::str(boost::format("a=control:%1%/trackID=3\r\n") % _session_info->uri);
								else
									msg += boost::str(boost::format("a=control:%1%&trackID=3\r\n") % _session_info->uri);
								msg += "a=rtpmap:0 PCMU/8000\r\n";
							}
							else
							{
								std::vector<server::talkback_info_t> vec;
								if(_session_info->get_talkback_info_cb)
								{
									_session_info->get_talkback_info_cb(&vec);
								}
								std::string msg_pt;
								std::string msg_rtpmap;
								set_talkback_encoder_sdp(vec, rh, msg_pt, msg_rtpmap);
								msg += "m=audio 0 RTP/AVP" + msg_pt + "\r\n";
								if(_parser->query().empty())
									msg += boost::str(boost::format("a=control:%1%/trackID=3\r\n") % _session_info->uri);
								else
									msg += boost::str(boost::format("a=control:%1%&trackID=3\r\n") % _session_info->uri);
								msg += msg_rtpmap;
							}
							msg += "a=sendonly\r\n";
						}
					}	
				}

				void build_metadata_sdp(std::string& msg)
				{
					if(_session_info->onvif_metadata)
					{
						_session_info->st[rtp_metadata].pt = 107;
						if(_session_info->extensions)
						{
							msg += "m=application 0 TCP vss_rtsp\r\n";
						}
						else
						{
							msg += boost::str(boost::format("m=application 0 RTP/AVP %1%\r\n") % _session_info->st[rtp_metadata].pt);
							if (_session_info->multicast)
							{
								net_interface::rtsp_multicast_endpoint(_session_info->s_t.chn, _session_info->s_t.stream_type, rtp_metadata, _session_info->mi->endpoint[rtp_metadata], _session_info->mi->ttl);
								msg += boost::str(boost::format("c=IN IP4 %1%\r\n") % _session_info->mi->endpoint[rtp_metadata].address().to_string());
							}
							
							if(_parser->query().empty())
								msg += boost::str(boost::format("a=control:%1%/trackID=5\r\n") % _session_info->uri);
							else
								msg += boost::str(boost::format("a=control:%1%&trackID=5\r\n") % _session_info->uri);
						}
						
						msg += boost::str(boost::format("a=rtpmap:%1% vnd.onvif.metadata/90000\r\n") % _session_info->st[rtp_metadata].pt);
						msg += "a=recvonly\r\n";
					}

					if(_session_info->smart_metadata)
					{
						_session_info->st[rtp_smart_metadata].pt = 108;
						if(_session_info->extensions)
						{
							msg += "m=application 0 TCP vss_rtsp\r\n";
						}
						else
						{
							msg += boost::str(boost::format("m=application 0 RTP/AVP %1%\r\n") % _session_info->st[rtp_smart_metadata].pt);
							if (_session_info->multicast)
							{
								net_interface::rtsp_multicast_endpoint(_session_info->s_t.chn, _session_info->s_t.stream_type, rtp_smart_metadata, _session_info->mi->endpoint[rtp_smart_metadata], _session_info->mi->ttl);
								msg += boost::str(boost::format("c=IN IP4 %1%\r\n") % _session_info->mi->endpoint[rtp_smart_metadata].address().to_string());
							}
							
							if(_parser->query().empty())
								msg += boost::str(boost::format("a=control:%1%/trackID=4\r\n") % _session_info->uri);
							else
								msg += boost::str(boost::format("a=control:%1%&trackID=4\r\n") % _session_info->uri);
						}
						
						msg += boost::str(boost::format("a=rtpmap:%1% vnd.smart.metadata/90000\r\n") % _session_info->st[rtp_smart_metadata].pt);
						msg += "a=recvonly\r\n";
					}
				}
				
				void build_rtsp_i_t(std::string& msg)
				{
					const boost::posix_time::ptime now = boost::posix_time::microsec_clock::local_time();
					const boost::posix_time::time_duration td = now.time_of_day();
					msg += "v=0\r\n";
					msg += boost::str(boost::format("o=- %1% %2% IN IP4 %3%\r\n") % td.total_microseconds() % td.total_microseconds() % _session_info->local_ip);
					msg += "s=RTSP Session\r\n";
					msg += "t=0 0\r\n";

					//msg += boost::str(boost::format("b=AS:5000\r\n") % frame);
					RSFrameHead *rh = NULL;
					if (_playback_info)
					{
						bool is_add_video = false, is_add_audio = false;
						RfsFrameInterface::FrameS frame;
						for (int i = 0; i < 20; i++)//read 50 frame
						{	
							if (_playback_info->rfi->getFrame(frame) == 0)
							{
								rh = (RSFrameHead *)frame.pFrameHead;
								if (rh != NULL && rh->FrameTag == RSFrameTag)
								{
									if (rh->FrameType != RSAFrame)
									{
										
										if(!is_add_video)
										{
											is_add_video = true;
											build_video_sdp(msg, rh);
										}
									}
									else
									{
										if (!is_add_audio)
										{
											build_audio_sdp(msg, rh);
											is_add_audio = true;
										}
									}
								}
								else
									break;
							}
							else
								break;
							
							if (is_add_video && is_add_audio)
								break;
						}						
					}
					else
					{
						if(_session_info->ib->_ar)
						{
							boost::tuple<hl::shared_buffer, hl::shared_buffer> encode_info = _session_info->ib->_ar->get_encode_info();
						
							rh = (RSFrameHead *)encode_info.get<0>().data(); //video
							build_video_sdp(msg, rh);				
							
							rh = (RSFrameHead *)encode_info.get<1>().data();
							build_audio_sdp(msg, rh);//audio
						}
						else if(_session_info->backchannel && _session_info->s_t.chn == 0)
						{
							RSFrameHead talk_rh;
							memset_s(&talk_rh, sizeof(RSFrameHead), 0, sizeof(RSFrameHead));
							talk_rh.EncodeType = 0x02;
							talk_rh.AudioHead.SampleRate = 8000;
							build_audio_sdp(msg, &talk_rh);//audio
						}	
					}
					if(_session_info->smart_metadata || _session_info->onvif_metadata)
						build_metadata_sdp(msg);
				}

				void  build_describe(std::string& msg)
				{
					RTSP_SERVER_DBG("describe chn=%1%\n", _session_info->s_t.chn);
					if (_playback_info)
					{
						_playback_info->rfi = RfsFrameInterface::create();
						RfsFrameInterface::SearchInfo parm;
						build_record_parm(parm);
						if (_playback_info->rfi == NULL || _playback_info->rfi->start(parm))
						{
							RTSP_SERVER_DBG("rfi NULL or start failed\n");
							_status_code = INTERNAL_SERVER_ERROR;
							build_error(msg);
							if (_playback_info->rfi != NULL)
							{
								_playback_info->rfi->release();
								_playback_info->rfi = NULL;
							}
							return;
						}
					}
					else
					{
						if(!_session_info->ib)
						{
							_session_info->ib = boost::make_shared<init_buffer>();
							if (!_session_info->ib->init(_session_info->remote_ip, _session_info->remote_port, _session_info->s_t, _session_info->onvif_metadata))
							{
								_status_code = INTERNAL_SERVER_ERROR;
								build_error(msg);
								if (_session_info->ib->_ar)
									_session_info->ib->_ar->stop();
								_session_info->ib->_ar.reset();
								return;
							}
						}
					}
					
					std::string body;
					body.reserve(1024);
					build_rtsp_i_t(body);
					boost::container::vector<field_type> fields;
					fields.emplace_back("Content-Type", "application/sdp");
					fields.emplace_back("Content-Length", boost::str(boost::format("%1%") % body.size()));
					build_head(msg, fields, _session_info->cseq);
					msg += body;
					if (_playback_info && _playback_info->rfi != NULL)
					{
						_playback_info->rfi->release();
						_playback_info->rfi = NULL;
					}
				//	if(_session_info->ib->_ar && _ib->_ar)
					//	_ib->_ar->stop();
					//if (_playback_info)
					//	net_interface::write_auditlog("Rtsp playback describe successfully", atoi(_ar.user_id.c_str()), _ar.remote_ip.c_str(), "Rtsp");
					///else
					//	net_interface::write_auditlog("Rtsp preview describe successfully", atoi(_ar.user_id.c_str()), _ar.remote_ip.c_str(), "Rtsp");
				}

				void build_setup(std::string& msg)
				{
					RTSP_SERVER_DBG("setup chn=%1% session=%2%\n", _session_info->s_t.chn,  _session_info->session_id);
					boost::container::vector<field_type> fields;
					fields.emplace_back("Session", _session_info->session_id + boost::str(boost::format(";timeout=%d") % _session_info->session_timout));
					if (_session_info->now_encoder == rtp_video)
					{
						_session_info->st[rtp_video].ssrc = build_ssrc::video_ssrc(_session_info->s_t.chn);
						_session_info->st[rtp_metadata].ssrc = _session_info->st[rtp_video].ssrc;
						_session_info->st[rtp_smart_metadata].ssrc =  _session_info->st[rtp_video].ssrc;
					}
					else if(_session_info->now_encoder == rtp_audio)
						_session_info->st[rtp_audio].ssrc = build_ssrc::audio_ssrc(_session_info->s_t.chn);
					else if(_session_info->now_encoder == rtp_backchannel)
						_session_info->st[rtp_backchannel].ssrc = build_ssrc::backchannel_ssrc(_session_info->s_t.chn);
					else if(_session_info->now_encoder == rtp_metadata)
						_session_info->st[rtp_metadata].ssrc = build_ssrc::metadata_ssrc(_session_info->s_t.chn);
					else if(_session_info->now_encoder == rtp_smart_metadata)
						_session_info->st[rtp_smart_metadata].ssrc = build_ssrc::smart_metadata_ssrc(_session_info->s_t.chn);
					
					if(_playback_info && _playback_info->record_download)
						_session_info->st[rtp_audio].ssrc = build_ssrc::audio_ssrc(_session_info->s_t.chn);
					
					if (_session_info->transport == UDP || _session_info->multicast)
					{
						// std::string transport_value = "RTP/AVP;multicast";
						std::string transport_value = _parser->get_header_value("transport");
						
						auto ttl = _parser->get_header_value("ttl");
						unsigned int tick = 10;
						while (tick--)
						{
							try
							{
								_session_info->st[_session_info->now_encoder].server_port[0] = udp_port::add_port();
								_session_info->st[_session_info->now_encoder].server_port[1] = _session_info->st[_session_info->now_encoder].server_port[0] + 1;
								if (!_session_info->multicast)
									_session_info->st[_session_info->now_encoder].rus = boost::make_shared<udp_service>(_session_info->local_ip.c_str(), _session_info->st[_session_info->now_encoder].server_port[0],
										_session_info->remote_ip.c_str(), _session_info->st[_session_info->now_encoder].client_port[0], _ioc);
								else
								{
									if(!multicast_info::instance().find(std::pair<unsigned short, unsigned short>(_session_info->s_t.chn, _session_info->s_t.stream_type)))
										_session_info->st[_session_info->now_encoder].rus = boost::make_shared<udp_service>(_session_info->local_ip.c_str(), _session_info->st[_session_info->now_encoder].server_port[0],
										_session_info->mi->endpoint[_session_info->now_encoder].address().to_string().c_str(), _session_info->mi->endpoint[_session_info->now_encoder].port(), ttl, _ioc);
									else
									{
										auto st = multicast_info::instance().find_rtp_t(std::pair<unsigned short, unsigned short>(_session_info->s_t.chn, _session_info->s_t.stream_type), _session_info->now_encoder);
										if (st.setup_flag)
											_session_info->st[_session_info->now_encoder] = st;
									}
								}
								break;
							}
							catch (const std::exception& e)
							{
								continue;
							}
						}
						
						if (_session_info->multicast)
						{
							unsigned short multicast_port = _session_info->mi->endpoint[_session_info->now_encoder].port();
							transport_value = "RTP/AVP;multicast";
							transport_value.append(boost::str(boost::format(";destination=%s;port=%u-%u") % _session_info->mi->endpoint[_session_info->now_encoder].address().to_string()
								% multicast_port % (multicast_port + 1)));

							if (ttl.empty())
								ttl = std::to_string(_session_info->mi->ttl);
							transport_value.append(boost::str(boost::format(";ttl=%s") % ttl));
						}
						else
						{
							transport_value.append(boost::str(boost::format(";server_port=%u-%u") % _session_info->st[_session_info->now_encoder].server_port[0] % _session_info->st[_session_info->now_encoder].server_port[1]));
						}
						transport_value.append(boost::str(boost::format(";ssrc=%x") % _session_info->st[_session_info->now_encoder].ssrc) + ";mode=\"play\"");
						fields.emplace_back("Transport", transport_value);
					}
					else
						fields.emplace_back("Transport", _parser->get_header_value("transport") + boost::str(boost::format(";ssrc=%x") % _session_info->st[_session_info->now_encoder].ssrc) + ";mode=\"play\"");
					build_head(msg, fields, _session_info->cseq);
					//if (_playback_info)
					//	net_interface::write_auditlog("Rtsp playback setup successfully", atoi(_ar.user_id.c_str()), _ar.remote_ip.c_str(), "Rtsp");
					//else
					//	net_interface::write_auditlog("Rtsp preview setup successfully", atoi(_ar.user_id.c_str()), _ar.remote_ip.c_str(), "Rtsp");
				}

				int build_npt(std::string& msg, boost::container::vector<field_type>& fields)
				{
					if (_playback_info->rfi == NULL)
					{
						fields.emplace_back("Range", boost::str(boost::format("npt=0.0-%1%") % _playback_info->ntp_end_time));
					}
					else
					{
						if (_playback_info->immediate || !_playback_info->is_play)
						{
							_session_info->state_t = STATE_UPDATE_PLAY;
						}
						
						
						if (_playback_info->ntp_start_time)
							fields.emplace_back("Range", boost::str(boost::format("npt=%1%-%2%") % _playback_info->ntp_start_time % _playback_info->ntp_end_time));
						else
							fields.emplace_back("Range", boost::str(boost::format("npt=0.0-%1%") % _playback_info->ntp_end_time));
					}
					
					return _status_code;
				}

				void build_play(std::string& msg)
				{
					if ((!_playback_info && _session_info->state_t == STATE_PLAY))
						return;
					
					RTSP_SERVER_DBG("play chn=%1%\n", _session_info->s_t.chn);
					boost::container::vector<field_type> fields;
					fields.emplace_back("Session", _session_info->session_id);
					if (_playback_info)
					{
						if (build_npt(msg, fields) != OK)
							return;
					}

					std::string rtp_info;
					int trackID = 0;
					for(int i = 0; i < rtp_backchannel; i++)
					{
						if (_session_info->st[i].setup_flag)
						{
							trackID = i + 1;
							if (!rtp_info.empty())
								rtp_info += ",";
							
							if(!_session_info->st[i].seq)
								_session_info->st[i].seq = static_cast<unsigned short>(random_u_type::build_hash_value());
							if (!_session_info->st[i].rtptime)
							{
								if(i == rtp_audio)
								{
									_session_info->st[i].rtptime = _session_info->st[rtp_video].rtptime;
								}
								else
								{
									if (_playback_info && _playback_info->scale < 0)
										_session_info->st[i].rtptime = random_u_type::build_hash_value();
									else
										_session_info->st[i].rtptime = static_cast<unsigned short>(random_u_type::build_hash_value());
								}
							}
							if (!_playback_info)
							{
								if (i == rtp_metadata && _session_info->onvif_metadata)
								{
									trackID = 5;
								}
								if(i == rtp_smart_metadata && _session_info->smart_metadata)
								{
									trackID = 4;
								}
							}
							if(_parser->query().empty())
								rtp_info += boost::str(boost::format("url=%1%/trackID=%2%;seq=%3%;rtptime=%4%")% _session_info->uri % trackID % _session_info->st[i].seq % _session_info->st[i].rtptime);
							else
								rtp_info += boost::str(boost::format("url=%1%&trackID=%2%;seq=%3%;rtptime=%4%")% _session_info->uri % trackID % _session_info->st[i].seq % _session_info->st[i].rtptime);
						}
					}
					
					if (!rtp_info.empty())
						fields.emplace_back("RTP-Info", rtp_info);
					
					if(_session_info->st[rtp_video].setup_flag && _session_info->metadata && _session_info->extensions)
					{
						_session_info->st[rtp_metadata].rtptime = _session_info->st[rtp_video].rtptime;
						_session_info->st[rtp_metadata].seq = static_cast<unsigned short>(random_u_type::build_hash_value());
						_session_info->st[rtp_metadata].setup_flag = true;
						RTSP_SERVER_DBG("play chn=%1% subtype=%2% metadata\n", _session_info->s_t.chn, _session_info->s_t.stream_type);
					}
					if(_session_info->st[rtp_video].setup_flag && _session_info->smart_metadata && _session_info->extensions)
					{
						_session_info->st[rtp_smart_metadata].rtptime = _session_info->st[rtp_video].rtptime;
						_session_info->st[rtp_smart_metadata].seq = static_cast<unsigned short>(random_u_type::build_hash_value());
						_session_info->st[rtp_smart_metadata].setup_flag = true;
						RTSP_SERVER_DBG("play chn=%1% subtype=%2% smart_metadata\n", _session_info->s_t.chn, _session_info->s_t.stream_type);
					}
					build_head(msg, fields, _session_info->cseq);
					
					//if (_playback_info)
					//	net_interface::write_auditlog("Rtsp playback play successfully", atoi(_ar.user_id.c_str()), _ar.remote_ip.c_str(), "Rtsp");
					//else
					//	net_interface::write_auditlog("Rtsp preview play successfully", atoi(_ar.user_id.c_str()), _ar.remote_ip.c_str(), "Rtsp");
				}

				void build_pause(std::string& msg)
				{
					RTSP_SERVER_DBG("pause chn=%1%\n", _session_info->s_t.chn);
					_session_info->state_t = STATE_PAUSE;
					boost::container::vector<field_type> fields;
					fields.emplace_back("Session", _session_info->session_id);
					build_head(msg, fields, _session_info->cseq);

					//if (_playback_info)
					//	net_interface::write_auditlog("Rtsp playback pause successfully", atoi(_ar.user_id.c_str()), _ar.remote_ip.c_str(), "Rtsp");
					//else
					//	net_interface::write_auditlog("Rtsp preview pause successfully", atoi(_ar.user_id.c_str()), _ar.remote_ip.c_str(), "Rtsp");
				}

				void build_teardown(std::string& msg)
				{
					RTSP_SERVER_DBG("teardown = %1%\n", _session_info->s_t.chn);
					_session_info->state_t = STATE_STOP;
					boost::container::vector<field_type> fields;
					fields.emplace_back("Session", _session_info->session_id);
					build_head(msg, fields, _session_info->cseq);
					//if (_playback_info)
					///	net_interface::write_auditlog("Rtsp playback teardown successfully", atoi(_ar.user_id.c_str()), _ar.remote_ip.c_str(), "Rtsp");
					//else
						//net_interface::write_auditlog("Rtsp preview teardown successfully", atoi(_ar.user_id.c_str()), _ar.remote_ip.c_str(), "Rtsp");
				}

				void build_get_parameter(std::string& msg)
				{
				//	RTSP_SERVER_DBG("get_parameter = %1%\n", _session_info->s_t.chn);
					boost::container::vector<field_type> fields;
					fields.emplace_back("Session", _session_info->session_id);
					build_head(msg, fields, _session_info->cseq);
				}


				void build_set_parameter(std::string& msg)
				{
					boost::container::vector<field_type> fields;
					fields.emplace_back("Session", _session_info->session_id);
					build_head(msg, fields, _session_info->cseq);
				}

				void build(std::string& buf)
				{
					if (_status_code != OK)
					{
						build_error(buf);
					}
					else
					{
						switch (_session_info->method)
						{
						case  OPTIONS:
							build_option(buf);
							break;
						case  DESCRIBE:
							build_describe(buf);
							break;
						case  SETUP:
							build_setup(buf);
							break;
						case  PLAY:
							build_play(buf);
							break;
						case  PAUSE:
							build_pause(buf);
							break;
						case  TEARDOWN:
							build_teardown(buf);
							break;
						case  GET_PARAMETER:
							build_get_parameter(buf);
							break;
						case  SET_PARAMETER:
							build_set_parameter(buf);
							break;
						default:
							break;
						}
					}
				}
			};
		};


		struct process : public hl::strand::cpu, public boost::asio::coroutine, public boost::enable_shared_from_this<process>
		{
			friend class server;
		private:
			bool _dead;
			boost::asio::steady_timer _timer;
			boost::asio::steady_timer _timer_record;
	
			hl::socket::ptr _http_get_sock;
			hl::socket::ptr _sock;
			boost::shared_ptr<boost::container::vector<char> > _read_buf;
			int _status_code;

			bool _over_http;
			bool _keep_alive;
			unsigned int _timeout;

			boost::shared_ptr<message::handler> _msg_handler;
			boost::shared_ptr<session_info_t> _session_info;
			boost::shared_ptr<stream::handler> _stream_handler;
			std::string _write_buf;
			std::string _notify_buf;
			boost::asio::ip::udp::endpoint _video_rtcp_endpoint;
			boost::asio::ip::udp::endpoint _audio_rtcp_endpoint;
			boost::container::vector<char> _rtcp_buf;
			boost::container::vector<char> _rtcp_buf2;

			boost::shared_ptr<boost::container::vector<char> > _backchannel_buf;
			boost::asio::ip::udp::endpoint _backchannel_endpoint;
			bool _start_backchannel;
			bool _is_writing{false};
			boost::container::list<boost::shared_ptr<tcp_packet_t>> _packet_list;
			server::close_cb_type _close_cb;
			rs_buffer::shared_buffer _sb;
			bool _has_read_m{ false };

		public:
			process(const hl::socket::ptr& sock, const server::param_t& info, const server::close_cb_type& cb) :_dead(false), _timer(get_strand()),_timer_record(get_strand()), _sock(sock),
				_status_code(-1), _over_http(false), _keep_alive(false), _timeout(info.timeout)
			{	
				_session_info = boost::make_shared<session_info_t>();
				_session_info->local_ip = sock->local_ip();
				_session_info->local_port = sock->local_port();
				_session_info->remote_ip = sock->remote_ip();
				_session_info->remote_port = sock->remote_port();
				_msg_handler = boost::make_shared<message::handler>(info, _session_info, get_strand());		
				_write_buf.reserve(1024 * 2);
				_notify_buf.reserve(1024 * 2);
				_start_backchannel= false;
				_close_cb = cb;
			}

			process(const hl::socket::ptr& get_sock, const hl::socket::ptr& post_sock, const boost::shared_ptr<boost::container::vector<char> >& read_buf, const server::param_t& info, const server::close_cb_type& cb) :_dead(false), _timer(get_strand()),
			 _timer_record(get_strand()),  _http_get_sock(get_sock), _sock(post_sock), _read_buf(read_buf), _status_code(-1), _over_http(true), 
			 _keep_alive(false), _timeout(info.timeout)
			{
				_session_info = boost::make_shared<session_info_t>();
				_session_info->local_ip = get_sock->local_ip();
				_session_info->local_port = get_sock->local_port();
				_session_info->remote_ip = get_sock->remote_ip();
				_session_info->remote_port = get_sock->remote_port();
				_msg_handler = boost::make_shared<message::handler>(info, _session_info, get_strand(), true);
				_write_buf.reserve(1024 * 2);
				_notify_buf.reserve(1024 * 2);
				_start_backchannel = false;
				_close_cb = cb;
			}
			~process()
			{
				RTSP_SERVER_DBG("~process\n");
			}

			void start()
			{
				HL_STRAND_ENSURE(&process::start, shared_from_this());
				if(_sock)
					_sock->stop_security_timer();
				if(_http_get_sock)
				{
					_http_get_sock->stop_security_timer();
				}

				_session_info->renew_cb = HL_STRAND_BIND(&process::renew_start, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4);
				_session_info->close_cb = HL_STRAND_BIND(&process::close, shared_from_this());
				_session_info->web_notify_cb = HL_STRAND_BIND(&process::web_notify_handler, shared_from_this(), std::placeholders::_1);
				start_timer();
				read_message();
			}

			void close()
			{
				HL_STRAND_ENSURE(&process::close, shared_from_this());
				close_internel();
			}
			
			void stop_user(unsigned int user_id)
			{
				HL_STRAND_ENSURE(&process::stop_user, shared_from_this(), user_id);

				RTSP_SERVER_DBG("user_id : %1%\n", user_id);
				if (_session_info == nullptr)
				{
					return;
				}

				if(!_session_info->user_id.empty() && user_id == (unsigned int)atoi(_session_info->user_id.c_str()))
					close_internel();
			}

			void close_multicast()
			{
				HL_STRAND_ENSURE(&process::close_multicast, shared_from_this());
				if (_dead)
					return;
				if(_session_info && _session_info->multicast)
					close_internel();
			}
			
		private:
			void web_notify_handler(const std::string& sid)
			{
				HL_STRAND_ENSURE(&process::web_notify_handler, shared_from_this(), sid);
				close_internel();
			}

            void playback_on_timer(const boost::system::error_code& ec)
            {
                if (_dead)
					return;
				if(ec)
				{
					//RTSP_SERVER_DBG("playback_on_timer cancel is_control_complete true\n");
					_session_info->playback_info->is_control_complete = true;
					return;
				}
				//RTSP_SERVER_DBG("playback_on_timer is_send_complete=%1% is_control_complete=%2%", _session_info->playback_info->is_send_complete, _session_info->playback_info->is_control_complete);
				_session_info->playback_info->is_control_complete = true;
				if(_session_info->playback_info->is_send_complete)
                	_stream_handler->read_record();
            }
            
            void playback_start_timer(const unsigned long long &sleep_time)
            {
            	if (_dead)
					return;
				//RTSP_SERVER_DBG("playback_start_timer sleep_time=%1%", sleep_time);
            	_timer_record.expires_after(std::chrono::milliseconds(sleep_time));
				_timer_record.async_wait(HL_STRAND_BIND(&process::playback_on_timer, shared_from_this(), std::placeholders::_1));
            }
            
			void start_timer()
			{
				_keep_alive = false;
				_timer.expires_after(std::chrono::seconds(_timeout));
				_timer.async_wait(HL_STRAND_BIND(&process::on_timer, shared_from_this()));
			}
			
			void on_timer()
			{
				if (_dead)
					return;
				
				if(!_session_info->web_token.empty())
				{
					if(net_interface::keep_preview(atoi(_session_info->web_user_id.c_str())))
						hl::expiration::flush_expired(web::login::get_scope(), _session_info->web_session_id);
				}
				else
				{
					
					if (!_keep_alive)
					{
						RTSP_SERVER_DBG("_keep_alive : false _timeout=%1%\n", _timeout);
						close_internel();
						return;
					}
				}
				start_timer();
			}

			void message_handler(const char *body, unsigned int size)
			{
				_status_code = _msg_handler->parse_build(body, size, _write_buf);
				if (_status_code == -1)
				{
					RTSP_SERVER_DBG("_status_code == -1\n");
					close_internel();
					return;
				}

				if (_session_info && _session_info->playback_info)
				{
					if (_stream_handler)
					{
						if (_session_info->state_t == STATE_UPDATE_PLAY || _session_info->state_t == STATE_PAUSE)
						{
							RTSP_SERVER_DBG("is_control_complete = %d is_send_complete=%d \n", _session_info->playback_info->is_control_complete, _session_info->playback_info->is_send_complete);
							_timer_record.cancel();
							if (_session_info->playback_info->is_send_complete)
								_session_info->playback_info->is_play = false;
						}
					}
				}

				if (_status_code == OK)
					_keep_alive = true;
				
				auto ret = play();   
				if (_write_buf.empty())
				{
					if (ret == (int)STATE_STOP)
					{
						RTSP_SERVER_DBG("500 STATE_STOP\n");
						_msg_handler->build_error(_write_buf, INTERNAL_SERVER_ERROR);
						write_message(_write_buf, HL_STRAND_BIND(&process::close_internel, shared_from_this()), true);
					}
				}
				else
				{

					if (ret == (int)STATE_STOP)
					{
						write_message(_write_buf, HL_STRAND_BIND(&process::close_internel, shared_from_this()));
					}
					else if (ret == 453)
					{
						RTSP_SERVER_DBG("453 STATE_STOP\n");
						_msg_handler->build_error(_write_buf, 453);
						write_message(_write_buf, HL_STRAND_BIND(&process::close_internel, shared_from_this()));
	
					}
					else
						write_message(_write_buf, HL_STRAND_BIND(&process::write_handler, shared_from_this()));
				}
			}

			void read_message(size_t size = 4 * 1024)
			{
				int recv_len = 0;
				boost::shared_ptr<boost::container::vector<char> > http_recv_buf;
				if (_over_http)
				{
					RTSP_SERVER_DBG("_read_buf : %1%\n", _read_buf->data());
					http_recv_buf = _read_buf;
					_read_buf.reset();
				}

				if (!_read_buf)
				{
					_read_buf = boost::make_shared<boost::container::vector<char> >();
					_read_buf->resize(size);
				}

				if (_over_http && http_recv_buf)
				{
					char* message = nullptr;
					if ((message = strstr(http_recv_buf->data(), "\r\n\r\n")) != NULL)
					{
						message = message + 4;
						recv_len = http_recv_buf->size() - (message - http_recv_buf->data());
					}
					else
					{
						message = http_recv_buf->data();
						recv_len = http_recv_buf->size();
					}
					memcpy_s(_read_buf->data(), _read_buf->size(), message, recv_len);
				}
				read_handler(boost::system::error_code(), recv_len);
			}

			void read_handler(const boost::system::error_code& ec = boost::system::error_code(),  size_t recv_len = 0, unsigned int recv_pos = 0)
			{
				if (_dead)
					return;
				if (recv_pos > 1024 * 4 || ec)
				{
					RTSP_SERVER_DBG("error : %1%\n", ec.message());
					close_internel();
					return;
				}

				recv_pos += recv_len;
				if (recv_pos)
				{
					if (_over_http)
					{
						std::string message64 = std::string(_read_buf->data(), recv_pos);
						message64.erase(std::remove_if(message64.begin(), message64.end(), [](unsigned char x) {return std::isspace(x); }), message64.end());
						std::string message = web::base64::decode(message64.data(), message64.size());
						if (message.find("rtsp://") != std::string::npos)
						{
							size_t msg_end = 0;
							if ((msg_end = message.find("\r\n\r\n")) != std::string::npos)
							{
								unsigned int content_size = 0;
								std::string body_length;
								if (find_num_str(message.data(), recv_pos, "Content-Length:", "\r\n", body_length) == 0)
								{
									if (!body_length.empty())
										content_size = atoi(body_length.c_str());
								}
								if (msg_end + 4 + content_size <= recv_pos)
								{
									message_handler(message.data(), msg_end + 4);
									read_handler();
									return;
								}
							}
						}
						else if(message.find("RTSP/1.0") != boost::string_view::npos)
						{
							if (message.find("\r\n\r\n")!= boost::string_view::npos)
							{
								_keep_alive = true;
								read_handler();
								return;
							}
						}
						else
						{
							RTSP_SERVER_DBG("_read_buf format error\n");
							close_internel();
							return;
						}
					}
					else
					{
						unsigned int all_size = recv_pos;
						unsigned int left_size = 0;
						while (all_size)
						{
							boost::string_view data = boost::string_view(_read_buf->data() + left_size, all_size);
							if (*(_read_buf->data() + left_size) == '$')
							{
								if (all_size < sizeof(rtp_tcp_head))
									break;
								_keep_alive = true;
								rtp_tcp_head* rth = (rtp_tcp_head *)data.data();
								if (rth->length_h() > server::max_nal_length || sizeof(rtp_tcp_head) + rth->length_h() > _read_buf->size())
								{
									RTSP_SERVER_DBG("rth->length_h() large = %1% %2%\n", rth->length_h(), recv_pos);
									close_internel();
									return;
								}

								if (sizeof(rtp_tcp_head) + rth->length_h() <= all_size)
								{
									if (_session_info->st[rtp_backchannel].setup_flag && rth->channel == _session_info->st[rtp_backchannel].interleaved[0])
										_msg_handler->audio_backchannel(data.data() + sizeof(rtp_tcp_head), rth->length_h());
									left_size += sizeof(rtp_tcp_head) + rth->length_h();
									all_size -= sizeof(rtp_tcp_head) + rth->length_h();
								}
								else
								{
									if(left_size)
										std::move(_read_buf->begin() + left_size, _read_buf->begin() + recv_pos, _read_buf->begin());
									break;
								}
							}
							else if(data.find("rtsp://") != boost::string_view::npos)
							{
								size_t msg_end = 0;
								if ((msg_end = data.find("\r\n\r\n")) != boost::string_view::npos)
								{
									unsigned int content_size = 0;
									std::string body_length;
									if (find_num_str(data.data(), all_size, "Content-Length:", "\r\n", body_length) == 0)
									{
										if(!body_length.empty())
											content_size = atoi(body_length.c_str());										
									}

									if (msg_end + 4 + content_size <= all_size)
									{
										message_handler(_read_buf->data() + left_size, msg_end + 4);
										left_size += msg_end + 4 + content_size;
										all_size -= msg_end + 4 + content_size;
										if(left_size != recv_pos)
											std::move(_read_buf->begin() + left_size, _read_buf->begin() + recv_pos, _read_buf->begin());
										recv_pos = all_size;
										left_size = 0;
										continue;
									}	
								}
								if(left_size)
									std::move(_read_buf->begin() + left_size, _read_buf->begin() + recv_pos, _read_buf->begin());
								break;
							}
							else if (data.find("RTSP/1.0") != boost::string_view::npos)
							{
								size_t msg_end = 0;
								if ((msg_end = data.find("\r\n\r\n")) != boost::string_view::npos)
								{
									left_size += msg_end + 4;
									all_size -= msg_end + 4;

									std::move(_read_buf->begin() + left_size, _read_buf->begin() + recv_pos, _read_buf->begin());
									recv_pos = all_size;
									left_size = 0;
									continue;
								}
								if (left_size)
									std::move(_read_buf->begin() + left_size, _read_buf->begin() + recv_pos, _read_buf->begin());
								break;
							}
							else
							{
								RTSP_SERVER_DBG("_read_buf format error\n");
								close_internel();
								return;
							}
						}
						recv_pos = all_size;
					}
				}

				_sock->async_read_some(boost::asio::buffer(_read_buf->data() + recv_pos, _read_buf->size() - recv_pos), HL_STRAND_BIND(&process::read_handler, shared_from_this(), std::placeholders::_1, std::placeholders::_2, recv_pos));
				
			}

			void write_handler()
			{

				//RTSP_SERVER_DBG("write_message success\n");
			}
			
			void write_message(const std::string& buf, const packet_cb_type& cb, bool is_end = false)
			{		
				boost::shared_ptr<tcp_packet_t> tcp_packet = boost::make_shared<tcp_packet_t>();	
				tcp_packet->buf.emplace_back(boost::asio::buffer(buf.c_str(), buf.size()));
				tcp_packet->cb = cb;
				add_tcp_packet(tcp_packet, is_end);
			}
			

			void close_internel()
			{
				if (_dead)
					return;
				
				RTSP_SERVER_DBG("process\n");
				_dead = true;
				usleep(200);
				_timer.cancel();
                _timer_record.cancel();

				_packet_list.clear();
				if (_sock)
				{
					_sock->close();
				}
				if (_session_info)
				{
					if(_session_info->transport == UDP && !_session_info->multicast)
					{
						for (int i = 0; i < rtp_encoder_max; i++)
						{
							if (_session_info->st[i].setup_flag)
							{
								if (_session_info->st[i].rus)
								{
									_session_info->st[i].rus->close();
									//_session_info->st[i].rus.reset();
								}
								// udp_port::renew_port();
							}
						}
					}
					if(_session_info->playback_info)
					{
						if (_session_info->playback_info->rfi != NULL)
						{
							_session_info->playback_info->rfi->release();

						}
						_session_info->playback_info->rfi = NULL;
						_session_info->playback_info->play_cb = NULL;
						_session_info->playback_info->announce_cb = NULL;
                        _session_info->playback_info->tct = NULL;
					}
				}
                
				if (_over_http)
				{
					if(_http_get_sock)
					{
						_http_get_sock->close();
						//_http_get_sock.reset();
					}
				}

				if (_msg_handler)
				{
					_msg_handler->close();
					_msg_handler.reset();
				}
				
				if (_stream_handler)
				{
					if(_session_info && !_session_info->multicast)
					{
						if(_session_info->playback_info)	
							net_interface::rtsp_playback_bandwidth(_session_info->remote_ip, _session_info->remote_port, _session_info->s_t.chn, _session_info->s_t.stream_type, true, _session_info->playback_info->bandwidth);
						else	
                        {
                            net_interface::rtsp_streaming_bandwidth(_session_info->remote_ip, _session_info->remote_port, _session_info->s_t.chn, _session_info->s_t.stream_type, true, _session_info->st[rtp_video].setup_flag, _session_info->st[rtp_audio].setup_flag);
                        }
					}
					_stream_handler->close();
					_stream_handler.reset();
				}

				if (_session_info->ib)
				{
					if(_session_info->ib->_ar)
						_session_info->ib->_ar->stop();
					_session_info->ib.reset();
				}
                
				multicast_info::instance().erase(std::pair<unsigned short, unsigned short>(_session_info->s_t.chn, _session_info->s_t.stream_type));
				_session_info.reset();
				if(_close_cb)
					_close_cb();
				_close_cb = NULL;
				
				RTSP_SERVER_DBG("process\n");
			}
			
			void video_rtcp_handler(const boost::system::error_code& ec, std::size_t len)
			{
				if (_dead)
					return;
				if (ec)
				{
					RTSP_SERVER_DBG("error %1%\n", ec.message());
					close_internel();
					return;
				}

				if (_session_info)
				{
					if (_video_rtcp_endpoint.address().to_string() == _session_info->remote_ip && _video_rtcp_endpoint.port() == _session_info->st[rtp_video].client_port[1])
					{
						_keep_alive = true;
					}

					read_video_rtcp();
				}

			}

			void read_video_rtcp()
			{
				if (_dead)
					return;
				if (_session_info && _session_info->st[rtp_video].setup_flag && _session_info->st[rtp_video].rus)
				{
					_session_info->st[rtp_video].rus->async_receive_from(boost::asio::buffer(_rtcp_buf.data(), _rtcp_buf.size()), _video_rtcp_endpoint, HL_STRAND_BIND(&process::video_rtcp_handler, shared_from_this(), std::placeholders::_1, std::placeholders::_2), false);
				}
			}

			void audio_rtcp_handler(const boost::system::error_code& ec, std::size_t len)
			{
				if (_dead)
					return;
				if (ec)
				{
					RTSP_SERVER_DBG("error %1%\n", ec.message());
					close_internel();
					return;
				}

				if (_session_info)
				{
					if (_audio_rtcp_endpoint.address().to_string() == _session_info->remote_ip && _audio_rtcp_endpoint.port() == _session_info->st[rtp_audio].client_port[1])
					{
						_keep_alive = true;
					}
					read_audio_rtcp();
				}
	
			}

			void read_audio_rtcp()
			{
				if (_dead)
					return;
				if (_session_info && _session_info->st[rtp_audio].setup_flag && _session_info->st[rtp_audio].rus)
				{
					_session_info->st[rtp_audio].rus->async_receive_from(boost::asio::buffer(_rtcp_buf2.data(), _rtcp_buf2.size()), _audio_rtcp_endpoint, HL_STRAND_BIND(&process::audio_rtcp_handler, shared_from_this(), std::placeholders::_1, std::placeholders::_2), false);
				}
			}
			
			void renew_start(RfsFrameInterface::SearchInfo parm, const unsigned int &cseq, const float &scale, const timeformatType_t& timeformat)
			{
				if (_dead)
					return;	
				if(_stream_handler)
				{
					_stream_handler->renew_start(parm, cseq, scale, timeformat);
				}
			}
			
			void handler_relay_play_request(const boost::system::error_code& ec = boost::system::error_code())
			{
				if (_dead)
					return;
				if (ec)
				{
					RTSP_SERVER_DBG("error : %1%\n", ec.message());
					close_internel();
					return;
				}
				renew_play();
			}

			void notify_handler()
			{
				if (_dead)
					return;

				_notify_buf.clear();
				RTSP_SERVER_DBG("success\n");
			}
			
			void play_notify()
			{
				if (_dead)
					return;
				_msg_handler->build_play_notify(_notify_buf);
				write_message(_notify_buf, HL_STRAND_BIND(&process::notify_handler, shared_from_this()));
				
			}

			void announce(const RSFrameHead& rh)
			{
				if (_dead)
					return;
				RTSP_SERVER_DBG(" announce\n");
				_msg_handler->build_announce(_notify_buf, rh);
				write_message(_notify_buf, HL_STRAND_BIND(&process::notify_handler, shared_from_this()));
			}
			
			void send_relay_play_request()
			{
				if (_dead)
					return;
				
				if(_session_info->state_t == STATE_UPDATE_PLAY)
				{
				    RTSP_SERVER_DBG("send_relay_play_request\n");
					renew_play();
				}
				else if(_session_info->state_t == STATE_PLAY_NOTIFY)
				{
					RTSP_SERVER_DBG("STATE_PLAY_NOTIFY\n");
					play_notify();
				}
				
			}

			void renew_play()
			{
				if (_session_info && _session_info->playback_info && !_session_info->playback_info->is_play
					&& (_session_info->st[rtp_video].setup_flag || _session_info->st[rtp_audio].setup_flag))
				{
					if(!(_session_info->state_t == STATE_PAUSE && _session_info->playback_info->timeformat == no_time))
					{
						RfsFrameInterface::SearchInfo parm;
						_msg_handler->build_record_parm(parm, _session_info->playback_info->ntp_start_time, _session_info->playback_info->ntp_end_time);
						_stream_handler->renew_start(parm, _session_info->cseq, _session_info->playback_info->scale, _session_info->playback_info->timeformat);
						//_session_info->playback_info->play_cb = HL_STRAND_BIND(&process::send_relay_play_request, shared_from_this());
					}
					_session_info->state_t = STATE_PLAY;
					RTSP_SERVER_DBG("renew_play success\n");
					post_read_stream(HL_STRAND_BIND(&process::read_stream, shared_from_this()));
				}
			}
			
			template <typename post_read_handler_type>
			void post_read_stream(const post_read_handler_type& handler)
			{
				handler();
			}
			
			int play()
			{
				if (_session_info && _session_info->state_t != STATE_STOP)
				{
					auto state = _session_info->state_t;
					if(_session_info->method == PLAY)
					{
						if (_session_info->multicast && !_session_info->start_multicast)
						{
							net_interface::rtsp_connect_success(_session_info->remote_ip, _session_info->url_type, _session_info->s_t.stream_type);
							_session_info->start_multicast = true;
							boost::shared_ptr<session_info_t> mi = boost::make_shared<session_info_t>();
							
							*mi = *_session_info;
							mi->renew_cb = NULL;
							mi->close_cb = NULL;
							mi->web_notify_cb = NULL;
							mi->need_auth_cb = NULL;
							mi->need_utc_ex = NULL;
							mi->get_talkback_info_cb = NULL;
							mi->poe_need_auth_cb = NULL;
							mi->smart_recording_cb = NULL;
							_session_info->ib.reset();

							if (multicast_info::instance().add(std::pair<unsigned short, unsigned short>(_session_info->s_t.chn, _session_info->s_t.stream_type), mi) == 453)
								return 453;
							
							return state;
						}

						if(_session_info->st[rtp_backchannel].setup_flag && !_start_backchannel)
						{
							_start_backchannel = true;
							RTSP_SERVER_DBG("read_backchannel statrt\n");
							read_backchannel();
						}

						if(!_stream_handler && (_session_info->st[rtp_video].setup_flag || _session_info->st[rtp_audio].setup_flag || _session_info->st[rtp_metadata].setup_flag || _session_info->st[rtp_smart_metadata].setup_flag))
						{	
							net_interface::rtsp_connect_success(_session_info->remote_ip, _session_info->url_type, _session_info->s_t.stream_type);
							_stream_handler = boost::make_shared<stream::handler>(_session_info, HL_STRAND_BIND(&process::add_tcp_packet, shared_from_this(), std::placeholders::_1, false), 
							HL_STRAND_BIND(&process::send_udp_packet, shared_from_this(), std::placeholders::_1), HL_STRAND_BIND(&process::read_stream, shared_from_this()));

							if(_session_info->playback_info)
							{
								if (!net_interface::rtsp_playback_bandwidth(_session_info->remote_ip, _session_info->remote_port, _session_info->s_t.chn, _session_info->s_t.stream_type, false, _session_info->playback_info->bandwidth))
								{
									RTSP_SERVER_DBG(" close\n");
									return 453;
								}
								RfsFrameInterface::SearchInfo parm;
								_msg_handler->build_record_parm(parm);
								_stream_handler->renew_start(parm, _session_info->cseq, _session_info->playback_info->scale, _session_info->playback_info->timeformat);
								_session_info->playback_info->play_cb = HL_STRAND_BIND(&process::send_relay_play_request, shared_from_this());
                                _session_info->playback_info->tct = HL_STRAND_BIND(&process::playback_start_timer, shared_from_this(), std::placeholders::_1);
								_session_info->playback_info->announce_cb = HL_STRAND_BIND(&process::announce, shared_from_this(), std::placeholders::_1);
							
							}
							else
							{
								if (!net_interface::rtsp_streaming_bandwidth(_session_info->remote_ip, _session_info->remote_port, _session_info->s_t.chn, _session_info->s_t.stream_type, false, _session_info->st[rtp_video].setup_flag, _session_info->st[rtp_audio].setup_flag))
								{
									RTSP_SERVER_DBG(" close\n");
									return 453;
								}

								if(_session_info->smart_recording_cb)
								{
									_session_info->smart_recording_cb(_session_info->remote_ip, _session_info->remote_port, 1, _session_info->smart_record_flag);
								}
							}
							if (_session_info->transport == UDP)
							{
								_rtcp_buf.resize(2 * 1024);
								_rtcp_buf2.resize(2 * 1024);
								read_video_rtcp();
								read_audio_rtcp();
							}
							_session_info->state_t = STATE_PLAY;
							RTSP_SERVER_DBG(" read_stream start\n");
							read_stream();
							
							return state;
						}
						renew_play();
					}
					return state;
				}
				return STATE_STOP;
			}

			
			void backchannel_handler(const boost::system::error_code& ec, std::size_t len)
			{
				if (_dead)
					return;
				if (ec)
				{
					RTSP_SERVER_DBG("error %1%\n", ec.message());
					close_internel();
					return;
				}

				if (_backchannel_endpoint.address().to_string() == _session_info->remote_ip && _backchannel_endpoint.port() == _session_info->st[rtp_backchannel].client_port[0])
				{
					_keep_alive = true;
					_msg_handler->audio_backchannel(_backchannel_buf->data(), len);
				}
				else
					RTSP_SERVER_DBG("port %1% == %2%\n", _backchannel_endpoint.port(), _session_info->st[rtp_backchannel].client_port[0]);
				read_backchannel();
			}
			
			void read_backchannel(size_t size = 4 * 1024)
			{
				  
				if (!_backchannel_buf)
				{
					_backchannel_buf = boost::make_shared<boost::container::vector<char> >();
					_backchannel_buf->resize(size);
				}
				if(_over_http)
				{
					over_http_read_backchannel();
				}
				else
				{
					if (_session_info->st[rtp_backchannel].rus)
					{
						_session_info->st[rtp_backchannel].rus->async_receive_from(boost::asio::buffer(_backchannel_buf->data(), _backchannel_buf->size()), _backchannel_endpoint, HL_STRAND_BIND(&process::backchannel_handler, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
					}
				}				
			}

			void over_http_read_backchannel(const boost::system::error_code& ec = boost::system::error_code(),  size_t recv_len = 0, unsigned int recv_pos = 0)
			{
				if (_dead)
					return;
				if (ec)
				{
					RTSP_SERVER_DBG("error : %1%\n", ec.message());
					close_internel();
					return;
				}

				recv_pos += recv_len;
				if(recv_pos)
				{
					auto all_size = recv_pos;
					auto left_size = 0;
					while (all_size)
					{
						boost::string_view data = boost::string_view(_backchannel_buf->data() + left_size, all_size);
						if (*(_backchannel_buf->data() + left_size) == '$')
						{
							_keep_alive = true;
							rtp_tcp_head* rth = (rtp_tcp_head *)data.data();
							if (rth->length_h() > server::max_nal_length || sizeof(rtp_tcp_head) + rth->length_h() > _read_buf->size())
							{
								RTSP_SERVER_DBG("rth->length_h() large = %1% %2%\n", rth->length_h(), recv_pos);
								close_internel();
								return;
							}

							if (sizeof(rtp_tcp_head) + rth->length_h() <= recv_pos)
							{
								if (_session_info->st[rtp_backchannel].setup_flag && rth->channel == _session_info->st[rtp_backchannel].interleaved[0])
									_msg_handler->audio_backchannel(data.data() + sizeof(rtp_tcp_head), rth->length_h());
								left_size += sizeof(rtp_tcp_head) + rth->length_h();
								all_size -= sizeof(rtp_tcp_head) + rth->length_h();
							}
							else
							{
								if(left_size)
									std::move(_backchannel_buf->begin() + left_size, _read_buf->begin() + recv_pos, _backchannel_buf->begin());
								break;
							}
						}
						else
						{
							RTSP_SERVER_DBG("_read_buf format error\n");
							close_internel();
							return;
						}
					}
					recv_pos = all_size;
				}
				_http_get_sock->async_read_some(boost::asio::buffer(_backchannel_buf->data() + recv_pos, _backchannel_buf->size() - recv_pos), HL_STRAND_BIND(&process::over_http_read_backchannel, shared_from_this(), std::placeholders::_1, std::placeholders::_2, recv_pos));
			}
			
			void read_stream_callback(const rs_buffer::weak_buffer& wb)
			{
				if (_dead)
					return;
				if (_session_info && _session_info->state_t == STATE_PLAY)
				{						
					_sb = wb;
					unsigned char* mp = (unsigned char*)_sb.m_data();
					unsigned char* p = (unsigned char*)_sb.data();
					RSFrameHead* rh = nullptr;
					_has_read_m = false;
					if (p)
					{
						rh = (RSFrameHead*)p;
					}
					else if (mp)
					{
						rh = (RSFrameHead*)mp;
					}
					else
					{
						read_stream();
						return;
					}

					_stream_handler->handler_rtp_packet(rh);

				}
			}
			
			
			void read_stream()
			{
				if (_dead)
					return;
				if(_session_info->playback_info)
				{
					_stream_handler->read_record();
				}
				else
				{
					if (!_session_info->metadata_init_cb)
					{
						unsigned char* mp = (unsigned char*)_sb.m_data();
						if (mp && !_has_read_m)
						{
							_has_read_m = true;
							RSFrameHead* rh = (RSFrameHead*)mp;
							_stream_handler->handler_rtp_packet(rh);
						}
						else
							_session_info->ib->_ar->read(HL_STRAND_BIND(&process::read_stream_callback, shared_from_this(), std::placeholders::_1));
					}
					else
					{
						_session_info->metadata_init_cb = nullptr;
						RSFrameHead* rh = (RSFrameHead*)_session_info->metadata_init.data();
						_stream_handler->handler_rtp_packet(rh);
					}
				}		
			}
		
			void send_tcp_packet_handler(const boost::system::error_code& ec, const boost::shared_ptr<tcp_packet_t>& p)
			{
				if (_dead)
					return;

				if (ec)
				{
					RTSP_SERVER_DBG("error %1%\n", ec.message());
					close_internel();
					return;
				}
				p->cb();
				p->cb = NULL;
				send_tcp_packet();
			}
			
			void send_tcp_packet(bool is_end = false)
			{				
				if (_packet_list.size())
				{
				 	boost::shared_ptr<tcp_packet_t> p = _packet_list.front();
					_packet_list.pop_front();
					_is_writing = true;	
					if(_over_http && _http_get_sock)
						 _http_get_sock->async_write(p->buf, HL_STRAND_BIND(&process::send_tcp_packet_handler, shared_from_this(), std::placeholders::_1, p));
					else
						_sock->async_write(p->buf, HL_STRAND_BIND(&process::send_tcp_packet_handler, shared_from_this(), std::placeholders::_1, p), is_end);				
				}
				else
					_is_writing = false;				

			}
			
			void add_tcp_packet(const boost::shared_ptr<tcp_packet_t> &packet, bool is_end = false)
			{
				if(_dead || !packet)
					return;
				_packet_list.emplace_back(packet);	
				if(_is_writing)
					return;
				
				send_tcp_packet(is_end);	
			}


			void send_udp_packet_handler(const boost::system::error_code& ec, unsigned int size, const boost::shared_ptr<udp_packet_t> &packet)
			{
				if (_dead)
					return;

				if (ec)
				{
					RTSP_SERVER_DBG("error %1%\n", ec.message());
					close_internel();
					return;
				}
				packet->buf.pop_front();
				send_udp_packet(packet);
			}

			void send_udp_packet(const boost::shared_ptr<udp_packet_t> &packet)
			{
				if (_dead)
					return;
				if(packet->buf.size())
				{
					if(_session_info->st[packet->type].rus)
						_session_info->st[packet->type].rus->async_send_to(packet->buf.front(), HL_STRAND_BIND(&process::send_udp_packet_handler, shared_from_this(),  std::placeholders::_1,  std::placeholders::_2, packet));		
				}
				else
					packet->cb();	
			}
		};



		typedef hl::strand::callback<void(const boost::system::error_code&, size_t)> read_cb_type;
		struct read_until : public boost::enable_shared_from_this<read_until>
		{
		private:
			bool _dead;
			hl::socket::ptr _sock;
			boost::shared_ptr<boost::container::vector<char> > _read_buf;
			read_cb_type _cb;
			bool _is_post;
		public:
			read_until(const hl::socket::ptr& sock, const boost::shared_ptr<boost::container::vector<char> >& read_buf, const read_cb_type& cb, bool is_post) :_dead(false), _sock(sock), _read_buf(read_buf), _cb(cb), _is_post(is_post)
			{

			}
			~read_until()
			{

			}

			void close()
			{
				if (!_dead)
				{
					_dead = true;
					//_sock.reset();
					_read_buf.reset();
					_cb = NULL;
				}
			}

			void read_some_handler(const boost::system::error_code& ec = boost::system::error_code(), size_t recv_len = 0, unsigned int recv_pos = 0)
			{
				if (ec)
				{
					if (_cb)
						_cb(ec, 0);
					close();
					return;
				}
				HL_CALL_STACK_FRAME_LINE();
				recv_pos += recv_len;
				if (recv_pos)
				{
					if (_sock && _read_buf && _cb)
					{
						if(_is_post)
						{
							char* message = NULL;	
							if ((message = strstr(_read_buf->data(), "\r\n\r\n")) != NULL)
							{
								int size = recv_pos - (message + 4 - _read_buf->data());
								if(size)
								{	
									_read_buf->erase(_read_buf->begin() + recv_pos, _read_buf->end());
									_cb(ec, recv_pos);
									return;
								}
							}
						}
						else
						{
							if (strstr(_read_buf->data(), "\r\n\r\n") != NULL)
							{
								_cb(ec, recv_pos);
								return;
							}
						}
					}

				}
				_sock->async_read_some(boost::asio::buffer(_read_buf->data() + recv_pos, _read_buf->size() - recv_pos), HL_STRAND_BIND(&read_until::read_some_handler, shared_from_this(), std::placeholders::_1, std::placeholders::_2, recv_pos));
			}
		};

		struct over_http_socket_info
		{
			hl::socket::ptr sock;
			std::string sessioncookie;
			boost::shared_ptr<boost::container::vector<char> > read_buf;
			boost::shared_ptr<read_until> aru;
			bool need_close;
			bool need_delete;
		};

		struct over_http : public hl::strand::cpu, public boost::enable_shared_from_this<over_http>
		{
		private:
			bool _dead{false};
			boost::container::vector<over_http_socket_info> _get_socks;
			boost::container::vector<over_http_socket_info> _post_socks;
			std::string _write_buf;
			server::param_t _info;
			boost::asio::steady_timer _timer;
			std::map<unsigned int, boost::shared_ptr<process>> _p;
		public:
			int index{0};
			over_http(const server::param_t& info) :_info(info), _timer(get_strand())
			{

			}
			~over_http()
			{

			}

			void stop_user(unsigned int user_id)
			{
				for (const auto& it : _p)
				{
					it.second->stop_user(user_id);
				}
			}

			void stop()
			{
				HL_STRAND_ENSURE(&over_http::stop, shared_from_this());
				if(_dead)
					return;
				_dead = true;
				if (_info.over_http_port)
				{
					hl::protocol_adapter::instance().unregister_handle("POST /rtsp/streaming", _info.over_http_port);
					hl::protocol_adapter::instance().unregister_handle("GET /rtsp/streaming", _info.over_http_port);
					hl::protocol_adapter::instance().unregister_handle("POST /rtsp/playback", _info.over_http_port);
					hl::protocol_adapter::instance().unregister_handle("GET /rtsp/playback", _info.over_http_port);
					hl::protocol_adapter::instance().unregister_handle("POST /rtsp/dualtalk", _info.over_http_port);
					hl::protocol_adapter::instance().unregister_handle("GET /rtsp/dualtalk", _info.over_http_port);
					hl::protocol_adapter::instance().unregister_handle("POST /rtsp/download", _info.over_http_port);
					hl::protocol_adapter::instance().unregister_handle("GET /rtsp/download", _info.over_http_port);
					hl::protocol_adapter::instance().unregister_handle("POST /ch", _info.over_http_port);
					hl::protocol_adapter::instance().unregister_handle("GET /ch", _info.over_http_port);
					hl::protocol_adapter::instance().unregister_handle("POST /StdCh", _info.over_http_port);
					hl::protocol_adapter::instance().unregister_handle("GET /StdCh", _info.over_http_port);
				}
				
				for (const auto& it : _p)
				{
					it.second->close();
				}
				for (boost::container::vector<over_http_socket_info>::iterator it = _get_socks.begin(); it != _get_socks.end(); it++)
				{
					if (it->sock)
						it->sock->close();
					if (it->aru)
						it->aru->close();
					
				}

				for (boost::container::vector<over_http_socket_info>::iterator it = _post_socks.begin(); it != _post_socks.end(); it++)
				{
					if (it->sock)
						it->sock->close();
					if (it->aru)
						it->aru->close();
				}
				_get_socks.clear();
				_post_socks.clear();
				_timer.cancel();
			}
			
			void start()
			{
				HL_STRAND_ENSURE(&over_http::start, shared_from_this());
				if (_info.over_http_port)
				{
					hl::protocol_adapter::instance().register_handle("POST /rtsp/streaming", HL_STRAND_BIND(&over_http::accept_post, shared_from_this(), std::placeholders::_1), _info.over_http_port);
					hl::protocol_adapter::instance().register_handle("GET /rtsp/streaming", HL_STRAND_BIND(&over_http::accept_get, shared_from_this(), std::placeholders::_1), _info.over_http_port);
					hl::protocol_adapter::instance().register_handle("POST /rtsp/playback", HL_STRAND_BIND(&over_http::accept_post, shared_from_this(), std::placeholders::_1), _info.over_http_port);
					hl::protocol_adapter::instance().register_handle("GET /rtsp/playback", HL_STRAND_BIND(&over_http::accept_get, shared_from_this(), std::placeholders::_1), _info.over_http_port);
					hl::protocol_adapter::instance().register_handle("POST /rtsp/dualtalk", HL_STRAND_BIND(&over_http::accept_post, shared_from_this(), std::placeholders::_1), _info.over_http_port);
					hl::protocol_adapter::instance().register_handle("GET /rtsp/dualtalk", HL_STRAND_BIND(&over_http::accept_get, shared_from_this(), std::placeholders::_1), _info.over_http_port);
					hl::protocol_adapter::instance().register_handle("POST /rtsp/download", HL_STRAND_BIND(&over_http::accept_post, shared_from_this(), std::placeholders::_1), _info.over_http_port);
					hl::protocol_adapter::instance().register_handle("GET /rtsp/download", HL_STRAND_BIND(&over_http::accept_get, shared_from_this(), std::placeholders::_1), _info.over_http_port);
					hl::protocol_adapter::instance().register_handle("POST /ch", HL_STRAND_BIND(&over_http::accept_post, shared_from_this(), std::placeholders::_1), _info.over_http_port);
					hl::protocol_adapter::instance().register_handle("GET /ch", HL_STRAND_BIND(&over_http::accept_get, shared_from_this(), std::placeholders::_1), _info.over_http_port);
					hl::protocol_adapter::instance().register_handle("POST /StdCh", HL_STRAND_BIND(&over_http::accept_post, shared_from_this(), std::placeholders::_1), _info.over_http_port);
					hl::protocol_adapter::instance().register_handle("GET /StdCh", HL_STRAND_BIND(&over_http::accept_get, shared_from_this(), std::placeholders::_1), _info.over_http_port);
				}
				
				start_timer();
			}

			void accept_get_https(const hl::socket::ptr& sock, const boost::shared_ptr<hl::http::request>& req, const boost::shared_ptr<std::vector<char> >& body)
			{
				HL_STRAND_ENSURE(&over_http::accept_get_https, shared_from_this(), sock, req, body);
				if(_dead)
					return;
				over_http_socket_info ohsi;
				ohsi.need_close = false;
				ohsi.sock = sock;
				ohsi.sessioncookie = req->get_header_value("x-sessioncookie");
				_get_socks.emplace_back(ohsi);
				
				bool is_close = false;				
				if (req->get_header_value("accept") != "application/x-rtsp-tunnelled")
				{
					_write_buf = "HTTP/1.1 400 Bad Request\r\nConnection: close\r\nContent-Type: application/x-rtsp-tunnelled\r\n\r\n";
					is_close = true;
				}
				else
					_write_buf = "HTTP/1.1 200 OK\r\nConnection: close\r\nContent-Type: application/x-rtsp-tunnelled\r\n\r\n";

				_get_socks.back().sock->async_write(boost::asio::buffer(_write_buf.c_str(), _write_buf.size()), HL_STRAND_BIND(&over_http::get_write_handle, shared_from_this(), std::placeholders::_1, _get_socks.back()), is_close);
			}

			
			void accept_post_https(const hl::socket::ptr& sock, const boost::shared_ptr<hl::http::request>& req, const boost::shared_ptr<std::vector<char> >& body)
			{
				HL_STRAND_ENSURE(&over_http::accept_post_https, shared_from_this(), sock, req, body);
				if(_dead)
					return;
				over_http_socket_info ohsi;
				ohsi.need_close = false;
				ohsi.sock = sock;
				
				ohsi.read_buf = boost::make_shared<boost::container::vector<char> >();
				
				const char *header = "\r\n\r\n";
				ohsi.read_buf->insert(ohsi.read_buf->end(), header, header + 4);
				if(body->size())
					ohsi.read_buf->insert(ohsi.read_buf->end(), body->begin(), body->end());
				ohsi.read_buf->resize(1024);
				_post_socks.emplace_back(ohsi);
				_post_socks.back().aru = boost::make_shared<read_until>(sock, _post_socks.back().read_buf, HL_STRAND_BIND(&over_http::post_read_handle_https, shared_from_this(), std::placeholders::_1, std::placeholders::_2, _post_socks.back(), req), true);
				_post_socks.back().aru->read_some_handler(boost::system::error_code(), 0, body->size() + 4);
			}
			
		private:

			void close_process(unsigned int index)
			{
				_p.erase(index);
			}
			
			void post_read_handle_https(const boost::system::error_code& ec, size_t recv_len, const over_http_socket_info& ohsi, const boost::shared_ptr<hl::http::request>& req)
			{	
				if(_dead)
					return;
				if (ec)
				{
					if (ohsi.sock)
						ohsi.sock->close();
					RTSP_SERVER_DBG(" close\n");
					return;
				}

				if (req->get_header_value("content-type") != "application/x-rtsp-tunnelled")
				{
					if (ohsi.sock)
						ohsi.sock->close();
					RTSP_SERVER_DBG(" close\n");
					return;
				}

				for (size_t i = 0; i < _get_socks.size(); i++)
				{
					for (std::size_t j = 0; j < _post_socks.size(); j++)
					{
						if (ohsi.read_buf == _post_socks.at(j).read_buf)
						{
							if (_get_socks.at(i).sessioncookie == req->get_header_value("x-sessioncookie") && _get_socks.at(i).sock->remote_ip() == ohsi.sock->remote_ip())
							{
								_post_socks.at(j).need_close = true;
								_get_socks.at(i).need_close = true;

								while (_p.find(index) != _p.end())
									index++;
								auto pro = boost::make_shared<process>(_get_socks.at(i).sock, ohsi.sock, ohsi.read_buf, _info, HL_STRAND_BIND(&over_http::close_process, this, index));
								_p.emplace(index++, pro);
								pro->start();

								_get_socks.erase(_get_socks.begin() + i);
								_post_socks.erase(_post_socks.begin() + j);
								return;
							}
						}
					}
				}
			}

			void accept_get(const hl::socket::ptr& sock)
			{
				if(_dead)
					return;
				over_http_socket_info ohsi;
				ohsi.need_close = false;
				ohsi.sock = sock;
				ohsi.read_buf = boost::make_shared<boost::container::vector<char> >();
				ohsi.read_buf->resize(1024);
				_get_socks.emplace_back(ohsi);
				_get_socks.back().aru = boost::make_shared<read_until>(sock, _get_socks.back().read_buf, HL_STRAND_BIND(&over_http::get_read_handle, shared_from_this(), std::placeholders::_1, std::placeholders::_2, _get_socks.back()), false);
				_get_socks.back().aru->read_some_handler();
			}

			
			void accept_post(const hl::socket::ptr& sock)
			{
				if(_dead)
					return;
				over_http_socket_info ohsi;
				ohsi.need_close = false;
				ohsi.sock = sock;
				ohsi.read_buf = boost::make_shared<boost::container::vector<char> >();
				ohsi.read_buf->resize(1024);
				_post_socks.emplace_back(ohsi);
				_post_socks.back().aru = boost::make_shared<read_until>(sock, _post_socks.back().read_buf, HL_STRAND_BIND(&over_http::post_read_handle, shared_from_this(), std::placeholders::_1, std::placeholders::_2, _post_socks.back()), true);
				_post_socks.back().aru->read_some_handler();
			}
			
			void post_read_handle(const boost::system::error_code& ec, size_t recv_len, const over_http_socket_info& ohsi)
			{	
				if(_dead)
					return;
				if (ec)
				{
					if (ohsi.sock)
						ohsi.sock->close();
					RTSP_SERVER_DBG(" close ec=%1%\n", ec.message());
					return;
				}
				hl::http::request req;
				char* parse_pos = ohsi.read_buf->data();
				boost::tribool parser_result;
				boost::tie(parser_result, parse_pos) = req.parse(parse_pos, ohsi.read_buf->data() + recv_len);
				if (boost::indeterminate(parser_result))
				{
					if (ohsi.sock)
						ohsi.sock->close();
					RTSP_SERVER_DBG(" close\n");
					return;
				}

				if (!parser_result || req.get_header_value("content-type") != "application/x-rtsp-tunnelled")
				{
					if (ohsi.sock)
						ohsi.sock->close();
					RTSP_SERVER_DBG(" close\n");
					return;
				}

				for (size_t i = 0; i < _get_socks.size(); i++)
				{
					for (std::size_t j = 0; j < _post_socks.size(); j++)
					{
						if (ohsi.read_buf == _post_socks.at(j).read_buf)
						{
							if (_get_socks.at(i).sessioncookie == req.get_header_value("x-sessioncookie") && _get_socks.at(i).sock->remote_ip() == ohsi.sock->remote_ip())
							{
								RTSP_SERVER_DBG(" over http\n");
								_post_socks.at(j).need_close = true;
								_get_socks.at(i).need_close = true;

								while (_p.find(index) != _p.end())
									index++;
								auto pro = boost::make_shared<process>(_get_socks.at(i).sock, ohsi.sock, ohsi.read_buf, _info, HL_STRAND_BIND(&over_http::close_process, this, index));
								_p.emplace(index++, pro);
								pro->start();
								//_get_socks.at(i).sock.reset();
								//_get_socks.at(i).read_buf.reset();
								//_post_socks.at(j).sock.reset();
								//_post_socks.at(j).read_buf.reset();
								_get_socks.erase(_get_socks.begin() + i);
								_post_socks.erase(_post_socks.begin() + j);
								return;
							}
						}
					}
				}
			}

			void get_write_handle(const boost::system::error_code& ec, const over_http_socket_info& ohsi)
			{
				if(_dead)
					return;
				if (ec)
				{
					if (ohsi.sock)
						ohsi.sock->close();
					RTSP_SERVER_DBG(" close\n");
				}
				return;
			}

			void get_read_handle(const boost::system::error_code& ec, size_t recv_len, const over_http_socket_info& ohsi)
			{
				if(_dead)
					return;
				if (ec)
				{
					if (ohsi.sock)
						ohsi.sock->close();
					RTSP_SERVER_DBG(" close ec=%1%\n",ec.message());
					return;
				}
				bool is_close = false;
				hl::http::request req;
				char* parse_pos = ohsi.read_buf->data();
				boost::tribool parser_result;
				boost::tie(parser_result, parse_pos) = req.parse(parse_pos, ohsi.read_buf->data() + recv_len);
				if (boost::indeterminate(parser_result))
				{
					if (ohsi.sock)
						ohsi.sock->close();
					RTSP_SERVER_DBG(" close\n");
					return;
				}

				for (std::size_t i = 0; i < _get_socks.size(); i++)
				{
					if (ohsi.read_buf == _get_socks.at(i).read_buf)
					{
						_get_socks.at(i).sessioncookie = req.get_header_value("x-sessioncookie");
						RTSP_SERVER_DBG(" sessioncookie=%1%\n", _get_socks.at(i).sessioncookie);
						break;
					}
				}
		
				if (!parser_result || req.get_header_value("accept") != "application/x-rtsp-tunnelled")
				{
					_write_buf = "HTTP/1.1 400 Bad Request\r\nConnection: close\r\nContent-Type: application/x-rtsp-tunnelled\r\n\r\n";
					is_close = true;
				}
				else
					_write_buf = "HTTP/1.1 200 OK\r\nConnection: close\r\nContent-Type: application/x-rtsp-tunnelled\r\n\r\n";

				ohsi.sock->async_write(boost::asio::buffer(_write_buf.c_str(), _write_buf.size()), HL_STRAND_BIND(&over_http::get_write_handle, shared_from_this(), std::placeholders::_1, ohsi), is_close);
			}

			void start_timer()
			{
				_timer.expires_after(std::chrono::seconds(10));
				_timer.async_wait(HL_STRAND_BIND(&over_http::on_timer, shared_from_this()));
			}

			void on_timer()
			{
				if(_dead)
					return;
				for (boost::container::vector<over_http_socket_info>::iterator it = _get_socks.begin(); it != _get_socks.end();)
				{
					if (it->need_delete)
					{
						if (it->sock)
							it->sock->close();

						//it->sock.reset();
						if (it->aru)
							it->aru->close();
						it->aru.reset();
						it = _get_socks.erase(it);
					}
					else
					{
						it->need_close = true;
						++it;
					}
				}

				for (boost::container::vector<over_http_socket_info>::iterator it = _post_socks.begin(); it != _post_socks.end();)
				{
					if (it->need_close)
					{
						if (it->sock)
							it->sock->close();
						//it->sock.reset();
						if (it->aru)
							it->aru->close();
						it->aru.reset();
						it = _post_socks.erase(it);
					}
					else
					{
						it->need_close = true;
						++it;
					}
				}
				start_timer();
			}
		};

		struct impl : public hl::strand::cpu
		{
		private:
			boost::shared_ptr<over_http> _over_http_handler;
			unsigned short _port;
			std::map<unsigned int, boost::shared_ptr<process>> _p;
		public:
			impl()
			{
			}
			~impl()
			{
			}
			static impl& instance()
			{
				static impl i;
				return i;
			}

			void start(const server::param_t& info)
			{
				HL_STRAND_ENSURE(&impl::start, this, info);
				multicast_info::instance();
				_port = info.port;
				if (_port)
				{
					hl::protocol_adapter::instance().register_handle("OPTIONS rtsp://", HL_STRAND_BIND(&impl::accept_handle, this, std::placeholders::_1, info), _port);
					hl::protocol_adapter::instance().register_handle("DESCRIBE rtsp://", HL_STRAND_BIND(&impl::accept_handle, this, std::placeholders::_1, info), _port);
					hl::protocol_adapter::instance().register_handle("SETUP rtsp://", HL_STRAND_BIND(&impl::accept_handle, this, std::placeholders::_1, info), _port);
				}

				method_code_reason::instance().init();
				_over_http_handler = boost::make_shared<over_http>(info);
				_over_http_handler->start();

			}

			void stop()
			{
				HL_STRAND_ENSURE(&impl::stop, this);
				if (_port)
				{
					hl::protocol_adapter::instance().unregister_handle("OPTIONS rtsp://", _port);
					hl::protocol_adapter::instance().unregister_handle("DESCRIBE rtsp://", _port);
					hl::protocol_adapter::instance().unregister_handle("SETUP rtsp://", _port);
				}
				if(_over_http_handler)
					_over_http_handler->stop();
				for (const auto& it : _p)
				{
					it.second->close();
				}
			}

			void stop_user(unsigned int user_id)
			{
				if(_over_http_handler)
					_over_http_handler->stop_user(user_id);
				for (const auto& it : _p)
				{
					it.second->stop_user(user_id);
				}
			
			}

			void stop_multicast()
			{
				HL_STRAND_ENSURE(&impl::stop_multicast, this)
				for (const auto& it : _p)
				{
					it.second->close_multicast();
				}
				
			}

			void accept_over_https(const hl::socket::ptr& sock, bool is_get, const boost::shared_ptr<hl::http::request>& req, const boost::shared_ptr<std::vector<char> >& body)
			{
				if(body->size() > 1000 || !_over_http_handler || !req)
				{
					RTSP_SERVER_DBG(" close size=%1%\n", body->size());
					sock->close();
					return;
				}	
				
				if(is_get)
					_over_http_handler->accept_get_https(sock, req, body);
				else
					_over_http_handler->accept_post_https(sock, req, body);
			}
			
		private:
			void close_process(unsigned int index)
			{
				_p.erase(index);
			}

			void accept_handle(const hl::socket::ptr& sock, const server::param_t& info)
			{
				static int index = 0;
				while (_p.find(index) != _p.end())
					index++;
				auto pro = boost::make_shared<process>(sock, info, HL_STRAND_BIND(&impl::close_process, this, index));
				_p.emplace(index++, pro);
				pro->start();
			}
		};
	}
	static rtsp_server::impl& instance_out()
	{
		return rtsp_server::impl::instance();
	}

	void server::start(param_t& info)
	{
		rtsp_server::impl::instance().start(info);
	}



	void server::stop()
	{
		rtsp_server::impl::instance().stop();
	}


	void server::stop_user(unsigned int user_id)
	{
		rtsp_server::impl::instance().stop_user(user_id);
	}


	void server::stop_multicast()
	{
		rtsp_server::impl::instance().stop_multicast();
	}


	void over_https(const hl::socket::ptr& sock, bool is_get, const boost::shared_ptr<hl::http::request>& req, const boost::shared_ptr<std::vector<char> >& body)
	{
		instance_out().accept_over_https(sock, is_get, req, body);		
	}
}
   