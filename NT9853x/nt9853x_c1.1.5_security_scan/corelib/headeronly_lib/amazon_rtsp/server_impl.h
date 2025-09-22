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
#include <hl/strand.h>
#include <rtsp/core/msg_parse.h>
#include <hl/socket.h>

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

#include <boost/static_assert.hpp>
#include <rs_common/net_interface.h>
#include <web/pass_through/pass_through.h>
#include <amazon_rtsp/io_context.h>
#include <hl/acceptor.h>
#include <amazon_rtsp/server.h>
#include <hl/transcode.h>
// #include "rssmarthomeserv.h"
namespace amazon_rtsp
{
	constexpr unsigned short H264_CHANGE_FAIL = 999;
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
		int method_code_reason::find_method(const std::string &method)
		{
			return _method_set[method];
		}

		std::string& method_code_reason::find_reason(int code)
		{
			return _code_reason_set[code];
		}

		void method_code_reason::init()
		{
			_method_set["OPTIONS"] = rtsp::OPTIONS + 1;
			_method_set["DESCRIBE"] = rtsp::DESCRIBE + 1;
			_method_set["SETUP"] = rtsp::SETUP + 1;
			_method_set["PLAY"] = rtsp::PLAY + 1;
			_method_set["PAUSE"] = rtsp::PAUSE + 1;
			_method_set["TEARDOWN"] = rtsp::TEARDOWN + 1;
			_method_set["GET_PARAMETER"] = rtsp::GET_PARAMETER + 1;
			_method_set["SET_PARAMETER"] = rtsp::SET_PARAMETER + 1;
			_method_set["RECORD"] = rtsp::RECORD + 1;
			_method_set["REDIRECT"] = rtsp::REDIRECT + 1;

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
		
		method_code_reason::method_code_reason()
		{
			
		}
		method_code_reason::~method_code_reason()
		{
		}


		udp_port::udp_port() :_port(10000)
		{
		}
		udp_port::~udp_port()
		{

		}
		unsigned short udp_port::add_port()
		{
			hl::mutex::scoped_lock lock(udp_port::instance()._m);
			unsigned short port = udp_port::instance()._port;
			
			if(port == 12000)
				udp_port::instance()._port = 10000;
			else
				udp_port::instance()._port += 2;
			return port;
		}

		void udp_port::renew_port()
		{
			hl::mutex::scoped_lock lock(udp_port::instance()._m);
			if (udp_port::instance()._port > 10000)
				udp_port::instance()._port -= 2;
		}


		inline static time_t Dt2Sectime(const RfsFrameInterface::RecordTimeS* mytm)
		{
			struct tm t;
			t.tm_year = mytm->year - 1900;
			t.tm_mon = mytm->month - 1;
			t.tm_mday = mytm->day;
			t.tm_hour = mytm->hour;
			t.tm_min = mytm->minute;
			t.tm_sec = mytm->second;
			return mktime(&t);
		}

		class random_u_type
		{

		    hl::mutex _m;
		    boost::mt19937_64 _mt19937_64;
		    boost::uuids::basic_random_generator<boost::mt19937_64> _r;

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
			build_ssrc() :_audio_ssrc(random_u_type::build_hash_value()), _video_ssrc(random_u_type::build_hash_value())
				, _backchannel_ssrc(random_u_type::build_hash_value()), _metadata_ssrc(random_u_type::build_hash_value())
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
		};

		struct udp_service : public hl::strand::cpu, public boost::asio::coroutine, public boost::enable_shared_from_this<udp_service>
		{
			udp_service(const char* ip, unsigned short port) : _rtp_socket(get_strand(), boost::asio::ip::udp::endpoint(boost::asio::ip::make_address(ip), port)),
				_rtcp_socket(get_strand(), boost::asio::ip::udp::endpoint(boost::asio::ip::make_address(ip), port + 1)), _dead(false)
			{
				_rtp_socket.set_option(boost::asio::ip::udp::socket::reuse_address(true));
				_rtcp_socket.set_option(boost::asio::ip::udp::socket::reuse_address(true));
			}
			udp_service(const char* src_ip, unsigned short src_port, const char* dst_ip, unsigned short dst_port) : _rtp_socket(get_strand(), boost::asio::ip::udp::endpoint(boost::asio::ip::make_address(src_ip), src_port)),
				_rtcp_socket(get_strand(), boost::asio::ip::udp::endpoint(boost::asio::ip::make_address(src_ip), src_port + 1)), _sender_rtp_endpoint(boost::asio::ip::make_address(dst_ip), dst_port), _sender_rtcp_endpoint(boost::asio::ip::make_address(dst_ip), dst_port + 1), _dead(false)
			{
				_rtp_socket.set_option(boost::asio::ip::udp::socket::reuse_address(true));
				_rtcp_socket.set_option(boost::asio::ip::udp::socket::reuse_address(true));
			}
			~udp_service()
			{

			}

			void close()
			{
				HL_STRAND_ENSURE(&udp_service::close, shared_from_this());
				close_internel();
			}

			template <typename Buffers, typename WriteHandler>
			void async_send_to(const Buffers& buffers, const WriteHandler& handler, bool is_rtp = true)
			{
				HL_STRAND_INVOKE_SOCKET_OP((&udp_service::async_send_to<Buffers, WriteHandler>), shared_from_this(), buffers, handler, is_rtp);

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
				HL_STRAND_INVOKE_SOCKET_OP((&udp_service::send_to<Buffers>), shared_from_this(), buffers, is_rtp);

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
				HL_STRAND_INVOKE_SOCKET_OP((&udp_service::async_receive_from<Buffers, SenderEndpoint, WriteHandler>), shared_from_this(), buffers, sender_endpoint, handler, is_rtp);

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
			unsigned short chn;
			unsigned short stream_type;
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
			rtp_metadata,
			rtp_backchannel,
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

		struct rtp_t
		{
			bool setup_flag;
			unsigned short pt;
			std::string type;
			unsigned short client_port[2]; //rtp, rtcp
			unsigned short server_port[2]; //rtp, rtcp
			unsigned short interleaved[2];
			unsigned int ssrc;
			unsigned short seq;
			unsigned int rtptime;
			unsigned int marker;
			unsigned int exthdr_len;
			boost::shared_ptr<udp_service> rus;
			unsigned char encode_type;
			unsigned short video_width;
			unsigned short video_height;
			unsigned char video_framerate;
			unsigned int diff{0};
		};

		inline static char* get_next_nalu(char* nalu, unsigned int len, unsigned int& nalu_len)
		{
			nalu_len = 0;
			for (unsigned int i = 0; i < len - 3 && len > 3; i++)
			{
				if (nalu[i] == 0 && nalu[i + 1] == 0 && nalu[i + 2] == 0 && nalu[i + 3] == 1)
				{
					nalu_len = i;
					return nalu + i;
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
					//	AMAZON_RTSP_SERVER_DBG("jpeg size=%u sossize=%u\n", size, size - (i + 14));
						break;
					}
				}
				
			}

		};
			
		
		typedef hl::strand::callback<void(RfsFrameInterface::SearchInfo&, unsigned int&, float&, const timeformatType_t&)> renew_cb_type;
		struct session_info_t
		{
			server::bw_cb_type bw_cb;
			std::vector<std::string> authenticate;
			rtsp::method_type method;
			stream_t s_t;
			std::string local_ip;
			unsigned short local_port;
			std::string remote_ip;
			unsigned short remote_port;
			unsigned int cseq;
			unsigned int notify_cseq;
			rtp_encoder_t now_encoder;
			transport_t transport;
			std::string session_id;
			unsigned int session_timout;//60 s
			session_state_t state_t;
			streamType_t stream_type;
			rtp_t st[rtp_encoder_max];
			renew_cb_type renew_cb;
			server::close_cb_type close_cb;
			hl::expiration::expired_notify_t web_notify_cb;
			bool backchannel;
			bool metadata;
			bool extensions{false};
			std::string web_token;
			std::string web_session_id;
			hl::expiration::notify_id web_nid;
			std::string web_user_id;
			char url_type;
			std::shared_ptr<jpeg_frame_handler> jfh;
			server::need_auth_cb_type need_auth_cb;
			bool is_open_h264{false};
			// bool is_amazon_token_auth{false};
			std::string uri;
			std::string amazon_token;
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
			struct init_buffer
			{
				boost::shared_ptr<rs_buffer::asyn_read> _ar;
				init_buffer()
				{
					
				}

				~init_buffer()
				{
				}

				bool init(const std::string& ip, const unsigned short& port, const stream_t& s_t)
				{	
					if(ip.empty() || port == 0)
						return false;
					
					if(s_t.chn != 0)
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
					return true;
				}
			};
				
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
				rtsp::nalu_header_h265 *nh265;
				rtsp::nalu_header_h264 *nh264;
			};
			
#if defined(CHIP_PLATFORM_3796M)
			#define RTSP_PLAY_CPU_SPLIT (1500) 
#elif defined(CHIP_PLATFORM_3536)
		    #define RTSP_PLAY_CPU_SPLIT (20000)
#else
		    #define RTSP_PLAY_CPU_SPLIT (12000)
#endif
			struct handler :public boost::enable_shared_from_this<handler>
			{
			private:
				bool _dead;
				boost::shared_ptr<session_info_t> _session_info;		
				unsigned long long rtptime[rtp_encoder_max];
				unsigned char _fua[3];
				char _fua_len;
				
				send_tcp_cb_type _send_tcp_cb;
				send_udp_cb_type _send_udp_cb;
				
				read_cb_type _read_cb;
				parse_param_t _ppt{};
				boost::shared_ptr<udp_packet_t> _udp_packet{boost::make_shared<udp_packet_t>()};	
				boost::shared_ptr<tcp_packet_t> _tcp_packet{boost::make_shared<tcp_packet_t>()};	
				boost::container::list<std::string> _rtp_headers;
				std::string _header;

				transcode::audio_transcode _audio_t;//
			public:
				handler(const boost::shared_ptr<session_info_t>& session_info,   const send_tcp_cb_type& send_tcp_cb, const send_udp_cb_type& send_udp_cb, const read_cb_type& read_cb)
					: _dead(false), _session_info(session_info), _send_tcp_cb(send_tcp_cb), _send_udp_cb(send_udp_cb), _read_cb(read_cb)
				{
					rtptime[rtp_video] = 0;
					rtptime[rtp_audio] = 0;
					_header.resize(1500);
				}
				~handler()
				{
					AMAZON_RTSP_SERVER_DBG("~stream handler\n");
				}
				
				void close()
				{
					if (!_dead)
					{	
						AMAZON_RTSP_SERVER_DBG("stream handler\n");
						_dead = true;
						if(_session_info)
						{
							_session_info->close_cb = NULL;
						}		
						_udp_packet->cb = NULL;
						_tcp_packet->cb = NULL;
						_session_info.reset();
						_send_tcp_cb = NULL;
						_send_udp_cb = NULL;
						_read_cb = NULL;
						AMAZON_RTSP_SERVER_DBG("stream handler\n");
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
						
						_read_cb();
					}
				}

				void send_rtp_packet(RSFrameHead *rh)
				{
					if (_dead)
						return;
					
					while (1)
					{
						if (rh->FrameType == RSAFrame)
						{
							_ppt.nal_len = _ppt.frame_size;
							if (_ppt.nal_len <= server::max_nal_length)
							{
								_session_info->st[rtp_audio].marker = 1;
								build_rtp_packet(rh, _ppt.frame_ptr, _ppt.nal_len, rtp_audio, 0);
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
							if (_ppt.nal_len <= server::max_nal_length)
							{
								_session_info->st[rtp_metadata].marker = 1;
								_fua[0] = 0xaa;
								build_rtp_packet(rh, _ppt.frame_ptr, _ppt.nal_len, rtp_metadata, 1);
							}
							else
							{
								_ppt.nal_size = _ppt.nal_len;
								_ppt.f_ptr = _ppt.frame_ptr;
								_fua[0] = 0xbb;
								while (_ppt.nal_size > server::max_nal_length)
								{
									_session_info->st[rtp_metadata].marker = 0;
									build_rtp_packet(rh, _ppt.f_ptr, server::max_nal_length, rtp_metadata, 1);
									_fua[0] = 0xcc;
									_ppt.f_ptr += server::max_nal_length;
									_ppt.nal_size -= server::max_nal_length;
								}
								_fua[0] = 0xdd;
								_session_info->st[rtp_metadata].marker = 1;
								build_rtp_packet(rh, _ppt.f_ptr, _ppt.nal_size, rtp_metadata, 1);
							}
							break;
						}
						else
						{		
							
							_session_info->st[rtp_video].marker = 0;
							if (_session_info->st[rtp_video].type == "JPEG")
							{
								build_rtp_jpeg_packet(rh);
								break;
							}
							else
							{
								
								if (get_next_nalu(_ppt.frame_ptr, _ppt.frame_size, _ppt.nal_len) == NULL)
								{
									_ppt.nal_len = _ppt.frame_size;
								}
								
								if(_ppt.nal_len < 2)
								{
									_ppt.frame_ptr += _ppt.nal_len + 4;
									_ppt.frame_size -= _ppt.nal_len + 4;
									continue;
								}
								//AMAZON_RTSP_SERVER_DBG(" _ppt.nal_len=%1%, _ppt.frame_size=%2%\n", _ppt.nal_len, _ppt.frame_size);
								
								if (_session_info->st[rtp_video].type == "H265")
								{
									unsigned short tmp = ntohs(*(unsigned short *)_ppt.frame_ptr);
									rtsp::nalu_header_h265 *ph265 = (rtsp::nalu_header_h265 *)&tmp;
									if(!(ph265->type == 32 || ph265->type == 33 || ph265->type == 34 || ph265->type == 39|| ph265->type == 40))
									{
										//AMAZON_RTSP_SERVER_DBG("ph265->type=%1%, FrameNo%2%\n", ph265->type, rh->FrameNo);
										_ppt.nal_len = _ppt.frame_size;
										if (_ppt.nal_len <= server::max_nal_length)
											_session_info->st[rtp_video].marker = 1;
									}		
								}
								else //H264
								{
									rtsp::nalu_header_h264 *nh264 = (rtsp::nalu_header_h264 *)_ppt.frame_ptr;
									if(!(nh264->type == 6 || nh264->type == 7 || nh264->type == 8))
									{
										//AMAZON_RTSP_SERVER_DBG("nh264->type=%1%, FrameNo%2%\n", nh264->type, rh->FrameNo);
										_ppt.nal_len = _ppt.frame_size;
										if (_ppt.nal_len <= server::max_nal_length)
											_session_info->st[rtp_video].marker = 1;
									}
								}
								
								if (_ppt.nal_len <= server::max_nal_length)
								{	
									build_rtp_packet(rh, _ppt.frame_ptr, _ppt.nal_len, rtp_video, 0);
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
										_ppt.nal_type = (_ppt.frame_ptr[0] >> 1) & 0x3F;//��ʽ�ο� nalu_header_h265
										_fua[0] = 49 << 1;				// FU indicator   TYPE : 49
										_fua[1] = 1;					//LayerId = 0, TID = 1
										_fua[2] = (1 << 7) | _ppt.nal_type;	// FU header  S = 1  E = 0

									}
									else //H264
									{
										_fua_len = 2;
										_ppt.first_nal_header = 1;
										//_ppt.nh264 = (nalu_header_h264 *)_ppt.f_ptr;
										_ppt.nal_type = _ppt.frame_ptr[0] & 0x1F;//��ʽ�ο� nalu_header_h264
										_fua[0] = 28 | (*_ppt.f_ptr & 0xe0);		// FU indicator  fu_a TYPE : 28
										_fua[1] = (1 << 7) | _ppt.nal_type;		// FU header  S = 1  E = 0  R = 0
									}
									
									while (_ppt.nal_size > server::max_nal_length)
									{
										_session_info->st[rtp_video].marker = 0;
										//AMAZON_RTSP_SERVER_DBG(" _ppt.nal_size= %1%\n", _ppt.nal_size);
										build_rtp_packet(rh, _ppt.f_ptr + _ppt.first_nal_header, server::max_nal_length - _ppt.first_nal_header, rtp_video, 1);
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
									build_rtp_packet(rh, _ppt.f_ptr, _ppt.nal_size, rtp_video, 1);
								}
							}
							
							if (_ppt.nal_len == _ppt.frame_size)
							{
								break;
							}
							else
							{
								_ppt.frame_ptr += _ppt.nal_len + 4;
								_ppt.frame_size -= _ppt.nal_len + 4;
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

				void tran_pcmu(RSFrameHead* rh)
				{
					_audio_t.init_transcode_to_pcm(rh);
					auto buf = _audio_t.transcode_to_g711u((char *)rh + sizeof(RSFrameHead) + 4, rh->FrameSize - 4);
					memset_s(&_ppt, sizeof(parse_param_t), 0, sizeof(parse_param_t));
					_ppt.frame_ptr = buf->data();
					_ppt.frame_size = buf->size();
					_ppt.nal_len = 0;
					send_rtp_packet(rh);
				}

				void handler_rtp_packet(RSFrameHead *rh)
				{
					if (rh->FrameTag == RSFrameTag && rh->FrameSize > 4)
					{	
						//printf("handler_rtp_packet rh->FrameSize=%d EncodeType:%d=%d FrameRate:%d=%d\n", rh->FrameSize, _session_info->st[rtp_video].encode_type, rh->EncodeType, _session_info->st[rtp_video].video_framerate, rh->VideoHead.FrameRate);
						if (rh->FrameType == 'M')
						{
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
						else if (rh->FrameType != RSAFrame && _session_info->st[rtp_video].setup_flag)
						{		
							if (rh->EncodeType != RSVideoEncodeH264 && rh->EncodeType != RSVideoH264FFMPEG)
							{
								if (_read_cb)
									_read_cb();
								return;
							}

							_udp_packet->type = rtp_video;
							if (_session_info->st[rtp_video].encode_type != rh->EncodeType)
							{
								AMAZON_RTSP_SERVER_DBG("handler_rtp_packet EncodeType:%d=%d FrameRate:%d=%d\n", _session_info->st[rtp_video].encode_type, rh->EncodeType, _session_info->st[rtp_video].video_framerate, rh->VideoHead.FrameRate);
								if (_session_info->close_cb)
									_session_info->close_cb();
								return;
							}
						}
						else if (rh->FrameType == RSAFrame && _session_info->st[rtp_audio].setup_flag)
						{	
							_udp_packet->type = rtp_audio;	
							if (_session_info->st[rtp_audio].encode_type != rh->EncodeType)
							{
								AMAZON_RTSP_SERVER_DBG("audio encode change\n");
								if (_session_info->close_cb)
									_session_info->close_cb();
								return;
							}

							if (rh->EncodeType != 0x01 && rh->EncodeType != 0x02)
							{
								tran_pcmu(rh);
								return;
							}
						}
						else
						{
							//AMAZON_RTSP_SERVER_DBG("frame error\n");
							if(_read_cb)
								_read_cb();
							return;
						}
						memset_s(&_ppt, sizeof(parse_param_t), 0, sizeof(parse_param_t));
						_ppt.frame_ptr = (char *)rh + sizeof(RSFrameHead) + 4;
						_ppt.frame_size = rh->FrameSize - 4;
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
				

				void build_rtp_jpeg_packet(RSFrameHead* rh)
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

					rtsp::rtp_header *header = (rtsp::rtp_header *)(&_header.front() + rth_size);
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
						if (rh->Pts >= rtptime[rtp_video])
						{
							_session_info->st[rtp_video].rtptime += (rh->Pts - rtptime[rtp_video]) / 100 * 9;
						}
						else
						{
							if (rh->VideoHead.FrameRate)
							{
								_session_info->st[rtp_video].rtptime += 90000 / rh->VideoHead.FrameRate;
							}
							else
								_session_info->st[rtp_video].rtptime += 3600;
						}
					}
					
					header->ts_n(_session_info->st[rtp_video].rtptime);
					rtptime[rtp_video] = rh->Pts;	
					header->m = 0;

					unsigned int header_size = rth_size + sizeof(rtsp::rtp_header) + _session_info->st[rtp_video].exthdr_len;
					rtsp::jpeg_main_header *jpghdr = (rtsp::jpeg_main_header *)(&_header.front() + header_size);
					jpghdr->bc.type_specific = 0;
					jpghdr->bc.fragment_offset = 0;
					jpghdr->type = 1 | (_session_info->jfh->dri ? 64 : 0);
					jpghdr->q = 255;
					jpghdr->width = rh->VideoHead.Width / 8;
					jpghdr->height = rh->VideoHead.Height / 8;	
					jpghdr->bc.fragment_offset = 0;
					jpghdr->bc.type_specific = 0;
					header_size += sizeof(rtsp::jpeg_main_header);
					
					if (_session_info->jfh->dri)
					{
						rtsp::jpeg_restart_marker_header *rsthdr = (rtsp::jpeg_restart_marker_header *)(&_header.front() +  header_size);
		                rsthdr->restart_interval_n(_session_info->jfh->dri);
		                rsthdr->f = 1;        /* This code does not align RIs */
		                rsthdr->l = 1;
		                rsthdr->retart_count = 0x3fff;
						header_size += sizeof(rtsp::jpeg_restart_marker_header);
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
							struct rtsp::jpeg_q_table_header *qtblhdr = (rtsp::jpeg_q_table_header *)(&_header.front() +  header_size);
					        qtblhdr->mbz = 0;
			                qtblhdr->precision = 0; /* This code uses 8 bit tables only */
			                qtblhdr->length_n(_session_info->jfh->qt_info.size() * server::q_table_length);  /* 2 64-byte tables */
							rtpheadlen += sizeof(rtsp::jpeg_q_table_header);
							data_len -= sizeof(rtsp::jpeg_q_table_header) + _session_info->jfh->qt_info.size() * server::q_table_length;

							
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
				


				void build_rtp_packet(RSFrameHead *rh, const char *nal, unsigned int nal_size, rtp_encoder_t type, char is_fu_a)
				{
					unsigned int rth_size = 0;
					unsigned int headersize = 0;
					unsigned int send_len = sizeof(rtsp::rtp_header);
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
					rtsp::rtp_header *header = (rtsp::rtp_header *)(&_header.front() + rth_size);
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
					if (rtptime[type])
					{						
						if (type == rtp_video)
						{
							if (rh->Pts >= rtptime[type])
							{
								_session_info->st[type].rtptime += (rh->Pts - rtptime[type]) / 100 * 9;
							}
							else
							{
								if (rh->VideoHead.FrameRate)
								{
									_session_info->st[type].rtptime += 90000 / rh->VideoHead.FrameRate;
								}
								else
									_session_info->st[type].rtptime += 3600;
							}
						}
					
						else if (type == rtp_audio)
						{
							if (rh->Pts >= rtptime[type])
								_session_info->st[type].rtptime += (rh->Pts - rtptime[type]) / 1000 * 8;
							else
								_session_info->st[type].rtptime += 160;
						}
					}
					
					header->ts_n(_session_info->st[type].rtptime);
					rtptime[type] = rh->Pts;		

					headersize += rth_size + sizeof(rtsp::rtp_header);

					if (is_fu_a)
					{
						std::copy((const char*)_fua, (const char*)_fua + _fua_len, _header.begin() + headersize);
						headersize += _fua_len;	
					}	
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
				boost::shared_ptr<stream::init_buffer> _ib;
				boost::shared_ptr<rtsp::helper::header_parser> _parser;
				user_auth::auth_result_2 _ar;

			public:
				handler(const server::param_t& info, const boost::shared_ptr<session_info_t>& session_info,   bool is_over_http = false) : _session_info(session_info), _dead(false),  _status_code(-1),
					_max_channel(info.max_channel), _max_stream(info.max_stream), _max_connection(info.max_connection)
				{
					_video_bw = 0;
					_audio_bw = 0;	
					_session_info->bw_cb = info.bw_cb;
					_session_info->method = rtsp::OPTIONS;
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
					_session_info->backchannel = false;
					_session_info->metadata = false;
					_session_info->need_auth_cb = info.need_auth_cb;
				}
				~handler()
				{
					AMAZON_RTSP_SERVER_DBG("~message handler\n");
				}

				void close()
				{
					if (!_dead)
					{
						AMAZON_RTSP_SERVER_DBG("message handler\n");
						_dead = true;
						
						if(!_session_info->web_session_id.empty())
						{
							hl::expiration::erase_notify(web::login::get_scope(), _session_info->web_session_id, _session_info->web_nid);	
						}
						if(_session_info)
						{
							AMAZON_RTSP_SERVER_DBG("close = %1%\n", _session_info->s_t.chn);
							net_interface::rtsp_connect_break(_session_info->remote_ip, _session_info->url_type, _session_info->s_t.stream_type);
							_session_info->renew_cb = NULL;
							_session_info->web_notify_cb = NULL;
							_session_info->bw_cb = NULL;
							_session_info->need_auth_cb  = NULL;
						}	
			
						_session_info.reset();
						_ib.reset();
						_parser.reset();
					}
				}
				
			
				int parse_build(const char* buf, int len, std::string& write_buf)
				{
					write_buf.clear();
					_status_code = rtsp::OK;
				
					if (parse(buf, len) != -1)
						build(write_buf);
					return _status_code;
				}

				void build_error(std::string& msg, int status_code = -1)
				{
					if (status_code != -1)
						_status_code = status_code;
					AMAZON_RTSP_SERVER_DBG("_status_code = %1%\n", _status_code);
					boost::container::vector<field_type> fields;
					if (_status_code == rtsp::UNAUTHORIZED)
					{
						for (auto i : _session_info->authenticate)
							fields.emplace_back("WWW-Authenticate", i);
						if (_session_info->authenticate.empty())
							_status_code = rtsp::BAD_REQUEST;
					}
					build_head(msg, fields, _session_info->cseq, _status_code, method_code_reason::instance().find_reason(_status_code));
				}

				bool build_describe(std::string& msg)
				{
					_status_code = rtsp::OK;
					AMAZON_RTSP_SERVER_DBG("describe chn=%1%\n", _session_info->s_t.chn);
					_ib = boost::make_shared<stream::init_buffer>();
					if (!_ib->init(_session_info->remote_ip, _session_info->remote_port, _session_info->s_t))
					{
						_status_code = rtsp::INTERNAL_SERVER_ERROR;
						build_error(msg);
						if (_ib->_ar)
							_ib->_ar->stop();
						return true;
					}
					std::string body;
					body.reserve(1024);
					build_rtsp_i_t(body);
					boost::container::vector<field_type> fields;
					fields.emplace_back("Content-Type", "application/sdp");
					fields.emplace_back("Content-Length", boost::str(boost::format("%1%") % body.size()));
					build_head(msg, fields, _session_info->cseq);
					msg += body;

					if (_ib && _ib->_ar)
						_ib->_ar->stop();

					if (_status_code == H264_CHANGE_FAIL)
					{
						AMAZON_RTSP_SERVER_DBG("wait change h264\n");
						msg.clear();
						return false;
					}
					AMAZON_RTSP_SERVER_DBG("msg=%1%\n", msg);
					return true;
				}

			private:
				int parse_path()
				{
					try
					{
						unsigned int chn = 0, stream_type = 0;

						static boost::xpressive::sregex rex = boost::xpressive::sregex::compile(
							std::string()
							+ "rtsp://" + "(.*?)" + ":?" + "([0-9]*)?" + "/" + "(.*?)" 
						);
						std::string s = _parser->path();
						boost::xpressive::smatch what;
						AMAZON_RTSP_SERVER_DBG("what[3].str()=%1%\n", _parser->path());
						if (regex_match(s, what, rex))
						{
							if (!what[3].str().empty())
							{
								
								if (what[3].str().find("rtsp/streaming") != std::string::npos)
								{
									_session_info->url_type = 0;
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
												AMAZON_RTSP_SERVER_DBG("path=%1% url error\n");
											}
											return rtsp::OK;
										}
									}
									AMAZON_RTSP_SERVER_DBG("path=%1% url error\n", path);
									return rtsp::BAD_REQUEST;
								}
								else
								{
									AMAZON_RTSP_SERVER_DBG("url error\n");
									return rtsp::BAD_REQUEST;
								}
							}
							else
							{
								AMAZON_RTSP_SERVER_DBG("BAD_REQUEST\n");
								return rtsp::BAD_REQUEST;
							}

							s = _parser->query("channel");
							if (s.empty())
							{
								AMAZON_RTSP_SERVER_DBG("channel empty\n");
								return rtsp::BAD_REQUEST;
							}
							else
								chn = atoi(s.c_str());
						
							s = _parser->query("subtype");
							if (!s.empty())
								stream_type = atoi(s.c_str());

							if (_session_info->method == rtsp::DESCRIBE || _session_info->method == rtsp::OPTIONS  || _session_info->method == rtsp::SETUP)
							{
								_session_info->s_t.chn = chn;	
								if(!_session_info->backchannel)
								{
									if(chn <= 0 || chn > _max_channel)
										return rtsp::BAD_REQUEST;
								}
								
								_session_info->s_t.stream_type = stream_type;
								if (!_session_info->is_open_h264)
								{
									_session_info->is_open_h264 = true;
									open_change_h264(_session_info->s_t.chn, _session_info->s_t.stream_type);
								}
							
								if (!net_interface::rtsp_check_connect(_session_info->remote_ip, _session_info->url_type, _session_info->s_t.stream_type))
									return 453;
							}
							
							if (_session_info->s_t.stream_type > _max_stream - 1)
							{
								AMAZON_RTSP_SERVER_DBG("%1%=%2% %3%=%4%\n", _session_info->s_t.chn, _max_channel, _session_info->s_t.stream_type,  _max_stream - 1);
								return rtsp::BAD_REQUEST;
							}
						}
					}
					catch (const boost::xpressive::regex_error& e)
					{
						AMAZON_RTSP_SERVER_DBG("regex_error error\n");
						return rtsp::BAD_REQUEST;
					}

					return rtsp::OK;
				}

				int parse_cseq()
				{
					std::string cseq_str = _parser->get_header_value("cseq");
					std::string tmp;
					for (size_t i = 0; i < cseq_str.size(); i++)
					{
						if (rtsp::helper::header_parser::is_num(cseq_str.c_str()[i]))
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
								AMAZON_RTSP_SERVER_DBG("_cseq:%1%, rec_cseq:%2%", _session_info->cseq, cseq);
							}
						}
						catch (const boost::bad_lexical_cast&)
						{
							return rtsp::BAD_REQUEST;
						}
						
					}
					else
						return rtsp::BAD_REQUEST;
					return rtsp::OK;

				}

				

				int parse_authorization()
				{
					if(_session_info->need_auth_cb && !_session_info->need_auth_cb())
						return rtsp::OK;

					// if (_session_info->is_amazon_token_auth)
					// 	return rtsp::OK;
					// AMAZON_RTSP_SERVER_DBG("uri = %1%\n", _session_info->uri);
					// AMAZON_RTSP_SERVER_DBG("amazon_token = %1%\n", _session_info->amazon_token);

					if (!_session_info->amazon_token.empty())
					{
						if (net_interface::SmartHome_token_Verify(_session_info->uri))
							return rtsp::OK;
					}

					if(!_session_info->web_token.empty())
					{
						if(_session_info->web_session_id.empty())
						{
							net_interface:: auth_param ap;
							ap.channel = _session_info->s_t.chn;
							ap.subtype = _session_info->s_t.stream_type;
							ap.type = 0;
							
							ap.token = _parser->query("token");
                        	if(!net_interface::rtsp_session_token_auth(ap, _session_info->web_session_id))
                            	return rtsp::BAD_REQUEST;
							
							boost::shared_ptr<web::login::user_info> ui = boost::static_pointer_cast<web::login::user_info>(hl::expiration::get(web::login::get_scope(), _session_info->web_session_id, _session_info->web_nid, _session_info->web_notify_cb));
							if (ui)
							{
							  	_session_info->web_user_id =  ui->user_id;
							}
						}
						else
						{
												
							if(_session_info->web_token != _parser->query("token"))
								 return rtsp::BAD_REQUEST;
						}
						return rtsp::OK;
					}
					else
					{
						bool is_invok_auth2 = false;
						user_auth::auth_result_2 _ar;
						_session_info->authenticate.clear();
						if (net_interface::chk_md5_switch(1))
						{
							std::string authenticate;
							_ar = digest_server::authenticate(_parser->get_header_value("authorization"), authenticate, _parser->method().c_str(), _session_info->remote_ip, is_invok_auth2, parse_details::rfc2069, parse_details::rtsp);
							_session_info->authenticate.emplace_back(authenticate);
						}
						else if (net_interface::chk_sha256_switch(1))
						{
							std::string authenticate;
							_ar = digest_server::authenticate(_parser->get_header_value("authorization"), authenticate, _parser->method().c_str(), _session_info->remote_ip, is_invok_auth2, parse_details::rfc7616_sha256_only, parse_details::rtsp);
							_session_info->authenticate.emplace_back(authenticate);
						}


						if (_ar.result != 0)
							return rtsp::UNAUTHORIZED;
						return rtsp::OK;
					}
				}

#define AMAZON_PARSE_FUN(f) \
	_status_code = f(); \
	if (_status_code != rtsp::OK) \
		return _status_code; \

				int parse_option()
				{
					AMAZON_PARSE_FUN(parse_path)
					AMAZON_PARSE_FUN(parse_cseq)
					_session_info->method = rtsp::OPTIONS;
					return _status_code;
				}

				int parse_describe()
				{
					AMAZON_PARSE_FUN(parse_path)
					AMAZON_PARSE_FUN(parse_cseq)
					AMAZON_PARSE_FUN(parse_authorization)
					_session_info->method = rtsp::DESCRIBE;
					return _status_code;
				}

				int parse_setup_query()
				{
					_session_info->backchannel = false;
					_session_info->metadata = false;
					std::string trackID = _parser->query("trackID");
					if (trackID == "1")
					{
						if(_session_info->st[rtp_video].setup_flag)
							return 459;
						_session_info->st[rtp_video].setup_flag = true;
						_session_info->now_encoder = rtp_video;
					}
					else if (trackID == "2")
					{
						if(_session_info->st[rtp_audio].setup_flag)
							return 459;
						_session_info->st[rtp_audio].setup_flag = true;
						_session_info->now_encoder = rtp_audio;
					}
					else
					{
						AMAZON_RTSP_SERVER_DBG("trackID=%1%\n",trackID);
						return rtsp::BAD_REQUEST;
					}
					return rtsp::OK;
				}

				int parse_setup_transport()
				{
					std::string transport = _parser->get_header_value("transport");
					if (transport.empty())
						return rtsp::BAD_REQUEST;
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
									AMAZON_RTSP_SERVER_DBG(" %1%\n",*it);
									return rtsp::BAD_REQUEST;
								}							
					        }
							else if ((*it).find("interleaved") != std::string::npos && _session_info->transport != UDP)
					        {
								if (sscanf_s((*it).c_str(), "interleaved=%hd-%hd", &_session_info->st[_session_info->now_encoder].interleaved[0], &_session_info->st[_session_info->now_encoder].interleaved[1]) != 2)
								{
									AMAZON_RTSP_SERVER_DBG(" %1%\n",*it);
									return rtsp::BAD_REQUEST;
								}														
					        }
						}
					}
					catch (std::exception& e)
					{
						AMAZON_RTSP_SERVER_DBG("try catch\n");
						return rtsp::BAD_REQUEST;
					}
					return rtsp::OK;
				}

				int parse_setup()
				{					
					AMAZON_PARSE_FUN(parse_path)
					AMAZON_PARSE_FUN(parse_cseq)
					AMAZON_PARSE_FUN(parse_authorization)
					AMAZON_PARSE_FUN(parse_setup_query)
					AMAZON_PARSE_FUN(parse_setup_transport)
					_session_info->method = rtsp::SETUP;
					return _status_code;
				}

				int parse_session()
				{
					if (_parser->get_header_value("session") == _session_info->session_id)
					{
						return rtsp::OK;
					}
					AMAZON_RTSP_SERVER_DBG("session = %1% %2%\n", _parser->get_header_value("session"), _session_info->session_id);
					return 454;
				}


				int parse_play()
				{
					if (!_session_info->st[rtp_video].setup_flag && !_session_info->st[rtp_audio].setup_flag &&
						!_session_info->st[rtp_backchannel].setup_flag && !_session_info->st[rtp_metadata].setup_flag)
						return rtsp::BAD_REQUEST;
					//AMAZON_PARSE_FUN(parse_path)
					AMAZON_PARSE_FUN(parse_cseq)
					AMAZON_PARSE_FUN(parse_authorization)
					AMAZON_PARSE_FUN(parse_session)				
					_session_info->method = rtsp::PLAY;
					return _status_code;
				}

				int parse_pause()
				{		
					if (!_session_info->st[rtp_video].setup_flag && !_session_info->st[rtp_audio].setup_flag &&
						!_session_info->st[rtp_backchannel].setup_flag && !_session_info->st[rtp_metadata].setup_flag)
						return rtsp::BAD_REQUEST;
					AMAZON_PARSE_FUN(parse_path)
					AMAZON_PARSE_FUN(parse_cseq)
					AMAZON_PARSE_FUN(parse_authorization)
					AMAZON_PARSE_FUN(parse_session)
					_session_info->method = rtsp::PAUSE;
					return _status_code;
				}

				int parse_teardown()
				{
					AMAZON_PARSE_FUN(parse_path)
					AMAZON_PARSE_FUN(parse_cseq)
					AMAZON_PARSE_FUN(parse_authorization)
					//AMAZON_PARSE_FUN(parse_session)
					_session_info->method = rtsp::TEARDOWN;
					return _status_code;
				}

				int parse_get_parameter()
				{
					AMAZON_PARSE_FUN(parse_path)
					AMAZON_PARSE_FUN(parse_cseq)
					AMAZON_PARSE_FUN(parse_authorization)
					AMAZON_PARSE_FUN(parse_session)
					_session_info->method = rtsp::GET_PARAMETER;
					return _status_code;
				}

				int parse_set_parameter()
				{
					AMAZON_PARSE_FUN(parse_path)
					AMAZON_PARSE_FUN(parse_cseq)
					AMAZON_PARSE_FUN(parse_authorization)
					AMAZON_PARSE_FUN(parse_session)
					_session_info->method = rtsp::SET_PARAMETER;
					return _status_code;
				}

				int parse(const char* buf, int len)
				{
					if (buf == NULL)
					{
						_status_code = rtsp::BAD_REQUEST;
						if (_status_code != rtsp::OK)
							_session_info->state_t = STATE_STOP;
						return _status_code;
					}

					boost::tribool result;
					const char* pbody = NULL;
					_parser = boost::make_shared<rtsp::helper::header_parser>();
					if(strstr(buf, "rtsp://") == NULL)
					{
						boost::tie(result, pbody) = _parser->parse(buf, len, true);
						if (!result || boost::indeterminate(result))
						{
							AMAZON_RTSP_SERVER_DBG("Request parse error");
							_status_code = -1;
							return _status_code;
						}
						std::string cseq_str = boost::str(boost::format("%1%") % _session_info->notify_cseq);
						if(_parser->get_header_value("session") != _session_info->session_id || _parser->status_code() != "200" || cseq_str != _parser->get_header_value("cseq"))
						{
							_status_code = -1;
							_session_info->state_t = STATE_STOP;
							return _status_code;
						}
						return rtsp::OK;
					}
					else
						boost::tie(result, pbody) = _parser->parse(buf, len, false);
					if (!result || boost::indeterminate(result))
					{
						AMAZON_RTSP_SERVER_DBG("Request parse error");
						_status_code = -1;
						return _status_code;
					}
					
					if(_session_info->web_token.empty())
						_session_info->web_token = _parser->query("token");

					if (_session_info->amazon_token.empty())
					{
						if (!_parser->query("jwt_token").empty())
							_session_info->amazon_token = _parser->query("jwt_token");
						else
							_session_info->amazon_token = _parser->query("token");
					}

					if (_session_info->uri.empty())
						_session_info->uri = _parser->path() + '?' + _parser->query();
					
					switch (method_code_reason::instance().find_method(_parser->method()) - 1)
					{
					case  rtsp::OPTIONS:
						parse_option();
						break;
					case  rtsp::DESCRIBE:
						parse_describe();
						break;
					case  rtsp::SETUP:
						parse_setup();
						break;
					case  rtsp::PLAY:
						parse_play();
						break;
					case  rtsp::PAUSE:
						parse_pause();
						break;
					case  rtsp::TEARDOWN:
						parse_teardown();
						break;
					case  rtsp::GET_PARAMETER:
						parse_get_parameter();
						break;
					case  rtsp::SET_PARAMETER:
						parse_set_parameter();
						break;
					default:
						_status_code = rtsp::METHOD_NOT_ALLOWED;
						break;
					}

					
					if (_status_code != rtsp::OK && _status_code != rtsp::UNAUTHORIZED)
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

					char* sps = NULL;
					unsigned int sps_len = 0;
					char* pps = NULL;
					unsigned int pps_len = 0;
					unsigned int begin_code = 1; //00 00 00 01
					frame_ptr += sizeof(begin_code);
					frame_size -= sizeof(begin_code);
					unsigned int nal_len = 0;
					while (1)
					{
						if (get_next_nalu(frame_ptr, frame_size, nal_len) == NULL)
						{
							nal_len = frame_size;
						}
						if(!nal_len)
						{
							frame_ptr += nal_len + sizeof(begin_code);
							frame_size -= nal_len + sizeof(begin_code);
							continue;
						}
						if (type == "H264")
						{
							rtsp::nalu_header_h264* nalu = (rtsp::nalu_header_h264*)frame_ptr;
							if (!nalu->f)
							{
								if (nalu->type == rtsp::NAL_SPS)
								{
									sps = frame_ptr;
									sps_len = nal_len;
								}
								else if (nalu->type == rtsp::NAL_PPS)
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
						if (nal_len == frame_size)
						{
							break;
						}
						else
						{
							frame_ptr += nal_len + sizeof(begin_code);
							frame_size -= nal_len + sizeof(begin_code);
						}
					}
				}

				void build_video_sdp(std::string& msg, const RSFrameHead* rh)
				{
					if (rh->EncodeType != RSVideoEncodeH264 && rh->EncodeType != RSVideoH264FFMPEG)
					{
						_status_code = H264_CHANGE_FAIL;
						return;
					}

					if (rh)
					{
						_session_info->st[rtp_video].encode_type = rh->EncodeType;
						_session_info->st[rtp_video].pt = 96;
						/*switch (rh->EncodeType)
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
						}*/
						_session_info->st[rtp_video].video_framerate = rh->VideoHead.FrameRate;
						_session_info->st[rtp_video].video_height = rh->VideoHead.Height;
						_session_info->st[rtp_video].video_width = rh->VideoHead.Width;
						_session_info->st[rtp_video].type = "H264";

						msg += boost::str(boost::format("m=video 0 RTP/AVP %1%\r\n") % _session_info->st[rtp_video].pt);

						msg += boost::str(boost::format("a=control:%1%?channel=%2%&subtype=%3%") % _parser->path() % _session_info->s_t.chn % _session_info->s_t.stream_type);
					
						if(_parser->query("token").empty())
							msg += "&trackID=1\r\n";
						else
							msg += "&token=" + _parser->query("token") + "&trackID=1\r\n";
						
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

				void build_audio_sdp(std::string& msg, const RSFrameHead* rh)
				{
					if (audio_is_close(_session_info->s_t.chn, _session_info->s_t.stream_type))
						return;

					if (rh)
					{
						_session_info->st[rtp_audio].encode_type = rh->EncodeType;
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
						default:
							_session_info->st[rtp_audio].type = "PCMU";
							_session_info->st[rtp_audio].pt = 0;
							break;
						}
						msg += boost::str(boost::format("m=audio 0 RTP/AVP %1%\r\n") % _session_info->st[rtp_audio].pt);
						msg += boost::str(boost::format("a=control:%1%?channel=%2%&subtype=%3%") % _parser->path() % _session_info->s_t.chn  % _session_info->s_t.stream_type);

						if(_parser->query("token").empty())
							msg += "&trackID=2\r\n";
						else
							msg += "&token=" + _parser->query("token") + "&trackID=2\r\n";
	
						msg += boost::str(boost::format("a=rtpmap:%1% %2%/%3%\r\n") % _session_info->st[rtp_audio].pt % _session_info->st[rtp_audio].type % rh->AudioHead.SampleRate);
						if (_audio_bw)
							msg += boost::str(boost::format("b=AS:%1%\r\n") % _audio_bw);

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
					if (_ib->_ar)
					{
						boost::tuple<hl::shared_buffer, hl::shared_buffer> encode_info = _ib->_ar->get_encode_info();

						rh = (RSFrameHead*)encode_info.get<0>().data(); //video
						build_video_sdp(msg, rh);

						rh = (RSFrameHead*)encode_info.get<1>().data();
						build_audio_sdp(msg, rh);//audio
					}

				}

				void build_setup(std::string& msg)
				{
					AMAZON_RTSP_SERVER_DBG("setup chn=%1% session=%2%\n", _session_info->s_t.chn,  _session_info->session_id);
					boost::container::vector<field_type> fields;
					fields.emplace_back("Session", _session_info->session_id + boost::str(boost::format(";timeout=%d") % _session_info->session_timout));
					if (_session_info->now_encoder == rtp_video)
					{
						_session_info->st[rtp_video].ssrc = build_ssrc::video_ssrc(_session_info->s_t.chn);
						_session_info->st[rtp_metadata].ssrc = _session_info->st[rtp_video].ssrc;
					}
					else if(_session_info->now_encoder == rtp_audio)
						_session_info->st[rtp_audio].ssrc = build_ssrc::audio_ssrc(_session_info->s_t.chn);
					else if(_session_info->now_encoder == rtp_backchannel)
						_session_info->st[rtp_backchannel].ssrc = build_ssrc::backchannel_ssrc(_session_info->s_t.chn);
					else
						_session_info->st[rtp_metadata].ssrc = build_ssrc::metadata_ssrc(_session_info->s_t.chn);
					

					
					if (_session_info->transport == UDP)
					{
						while (1)
						{
							try
							{
								_session_info->st[_session_info->now_encoder].server_port[0] = udp_port::add_port();
								_session_info->st[_session_info->now_encoder].server_port[1] = _session_info->st[_session_info->now_encoder].server_port[0] + 1;
								_session_info->st[_session_info->now_encoder].rus = boost::make_shared<udp_service>(_session_info->local_ip.c_str(), _session_info->st[_session_info->now_encoder].server_port[0], _session_info->remote_ip.c_str(), _session_info->st[_session_info->now_encoder].client_port[0]);
								break;
							}
							catch (const std::exception& e)
							{
								continue;
							}
						}
						fields.emplace_back("Transport", _parser->get_header_value("transport") + boost::str(boost::format(";server_port=%u-%u") % _session_info->st[_session_info->now_encoder].server_port[0] % _session_info->st[_session_info->now_encoder].server_port[1]) + boost::str(boost::format(";ssrc=%x") % _session_info->st[_session_info->now_encoder].ssrc) + ";mode=\"play\"");
					}
					else
						fields.emplace_back("Transport", _parser->get_header_value("transport") + boost::str(boost::format(";ssrc=%x") % _session_info->st[_session_info->now_encoder].ssrc) + ";mode=\"play\"");
					build_head(msg, fields, _session_info->cseq);

				}



				void build_play(std::string& msg)
				{
					if ( _session_info->state_t == STATE_PLAY)
						return;
					
					AMAZON_RTSP_SERVER_DBG("play chn=%1%\n", _session_info->s_t.chn);
					boost::container::vector<field_type> fields;
					fields.emplace_back("Session", _session_info->session_id);
					std::string rtp_info;
					for(int i = 0; i < rtp_backchannel; i++)
					{
						if (_session_info->st[i].setup_flag)
						{
							if (!rtp_info.empty())
								rtp_info += ",";
							
							if(!_session_info->st[i].seq)
								_session_info->st[i].seq = static_cast<unsigned short>(random_u_type::build_hash_value());
							if (!_session_info->st[i].rtptime)
							{
								_session_info->st[i].rtptime = static_cast<unsigned short>(random_u_type::build_hash_value());
							}

							if (_parser->query("token").empty())
								rtp_info += boost::str(boost::format("url=%1%?channel=%2%&subtype=%3%") % _parser->path() % _session_info->s_t.chn
									% _session_info->s_t.stream_type);
							else
								rtp_info += boost::str(boost::format("url=%1%?channel=%2%&subtype=%3%&token=%4%") % _parser->path() % _session_info->s_t.chn
									% _session_info->s_t.stream_type % _parser->query("token"));
							if (_session_info->metadata)
								rtp_info += "&metadata=true";
							if (_session_info->extensions)
								rtp_info += "&extensions=true";
							rtp_info += boost::str(boost::format("&trackID=%1%;seq=%2%;rtptime=%3%") % (i + 1) % _session_info->st[i].seq % _session_info->st[i].rtptime);
						}
					}
					
					if (!rtp_info.empty())
						fields.emplace_back("RTP-Info", rtp_info);
					
					if(_session_info->st[rtp_video].setup_flag && _session_info->metadata && _session_info->extensions)
					{
						_session_info->st[rtp_metadata].rtptime = _session_info->st[rtp_video].rtptime;
						_session_info->st[rtp_metadata].seq = static_cast<unsigned short>(random_u_type::build_hash_value());
						_session_info->st[rtp_metadata].setup_flag = true;
						AMAZON_RTSP_SERVER_DBG("play chn=%1% subtype=%2% metadata\n", _session_info->s_t.chn, _session_info->s_t.stream_type);
					}
					build_head(msg, fields, _session_info->cseq);
				}

				void build_pause(std::string& msg)
				{
					AMAZON_RTSP_SERVER_DBG("pause chn=%1%\n", _session_info->s_t.chn);
					_session_info->state_t = STATE_PAUSE;
					boost::container::vector<field_type> fields;
					fields.emplace_back("Session", _session_info->session_id);
					build_head(msg, fields, _session_info->cseq);
				}

				void build_teardown(std::string& msg)
				{
					AMAZON_RTSP_SERVER_DBG("teardown = %1%\n", _session_info->s_t.chn);
					_session_info->state_t = STATE_STOP;
					boost::container::vector<field_type> fields;
					fields.emplace_back("Session", _session_info->session_id);
					build_head(msg, fields, _session_info->cseq);
				}

				void build_get_parameter(std::string& msg)
				{
					AMAZON_RTSP_SERVER_DBG("get_parameter = %1%\n", _session_info->s_t.chn);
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
					if (_status_code != rtsp::OK)
					{
						build_error(buf);
					}
					else
					{
						switch (_session_info->method)
						{
						case  rtsp::OPTIONS:
							build_option(buf);
							break;
						case  rtsp::DESCRIBE:
							build_describe(buf);
							break;
						case  rtsp::SETUP:
							build_setup(buf);
							break;
						case  rtsp::PLAY:
							build_play(buf);
							break;
						case  rtsp::PAUSE:
							build_pause(buf);
							break;
						case  rtsp::TEARDOWN:
							build_teardown(buf);
							break;
						case  rtsp::GET_PARAMETER:
							build_get_parameter(buf);
							break;
						case  rtsp::SET_PARAMETER:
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
			boost::asio::steady_timer _check_h264_timer{ get_strand() };
			unsigned int _check_tik{0};

			bool _dead;
			boost::asio::steady_timer _timer;
			std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>> _sock;
			boost::shared_ptr<boost::container::vector<char> > _read_buf;
			int _status_code;
			bool _keep_alive;
			unsigned int _timeout;

			boost::shared_ptr<message::handler> _msg_handler;
			boost::shared_ptr<session_info_t> _session_info;
			boost::shared_ptr<stream::init_buffer> _ib;
			boost::shared_ptr<stream::handler> _stream_handler;
			std::string _write_buf;

			bool _is_writing{false};
			boost::container::list<boost::shared_ptr<tcp_packet_t>> _packet_list;
			server::close_cb_type _close_cb;
			std::string _tls_recv_string;
			rs_buffer::shared_buffer _sb;
		public:
			process(const std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& sock, const server::param_t& info, const server::close_cb_type& cb) :_dead(false), _timer(get_strand()), _sock(sock),
				_status_code(-1),  _keep_alive(false), _timeout(info.timeout)
			{	
				_session_info = boost::make_shared<session_info_t>();
				boost::system::error_code ec;
				auto local_endpoint = _sock->lowest_layer().local_endpoint(ec);
				_session_info->local_ip = local_endpoint.address().to_string();
				_session_info->local_port = local_endpoint.port();

				BOOST_AUTO(endpoint, _sock->lowest_layer().remote_endpoint(ec));
				_session_info->remote_ip = endpoint.address().to_string();
				_session_info->remote_port = endpoint.port();

				_msg_handler = boost::make_shared<message::handler>(info, _session_info);	
				_write_buf.reserve(1024 * 2);
				_close_cb = cb;
			}

			~process()
			{
				AMAZON_RTSP_SERVER_DBG("~process\n");
			}

			void start()
			{
				HL_STRAND_ENSURE(&process::start, shared_from_this());
				
				//_session_info->renew_cb = HL_STRAND_BIND(&process::renew_start, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4);
				_session_info->close_cb = HL_STRAND_BIND(&process::close_internel, shared_from_this());
				_session_info->web_notify_cb = HL_STRAND_BIND(&process::web_notify_handler, shared_from_this(), std::placeholders::_1);
				start_timer();
				read_message();
			}
		

			void close()
			{
				HL_STRAND_ENSURE(&process::close, shared_from_this());
				close_internel();
			}
		private:
			void web_notify_handler(const std::string& sid)
			{
				HL_STRAND_ENSURE(&process::web_notify_handler, shared_from_this(), sid);
				close_internel();
			}

			void on_check_h264_timer()
			{
				if (_dead)
					return;
				_check_tik++;
				if (_check_tik > 20)
				{
					AMAZON_RTSP_SERVER_DBG("in 20s change h264 fail\n");
					close_internel();
					return;
				}
				if (_msg_handler->build_describe(_write_buf))
				{
					write_message(_write_buf, HL_STRAND_BIND(&process::write_handler, shared_from_this()));
					return;
				}
				start_check_h264_timer();
			}

			void start_check_h264_timer()
			{
				_check_h264_timer.expires_after(std::chrono::seconds(1));
				_check_h264_timer.async_wait(HL_STRAND_BIND(&process::on_check_h264_timer, shared_from_this()));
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
						AMAZON_RTSP_SERVER_DBG("_keep_alive : false\n");
						close_internel();
						return;
					}
				}
				start_timer();
			}

			void message_handler(const char *body, unsigned int size)
			{
				auto self = shared_from_this();
				_status_code = _msg_handler->parse_build(body, size, _write_buf);
				if (_status_code == -1)
				{
					AMAZON_RTSP_SERVER_DBG("_status_code == -1\n");
					close_internel();
					return;
				}
				else if (_status_code == H264_CHANGE_FAIL)
				{
					start_check_h264_timer();
					return;
				}

				if (_status_code == rtsp::OK)
					_keep_alive = true;
				if (!_write_buf.empty())
				{
					auto ret = play(); //play��ʱ����ȥ��rsbuufer���� ���з�֡���� �ص������ŵ����Ͷ���
					if (ret == (int)STATE_STOP && _session_info->method != rtsp::TEARDOWN)
					{
						RTSP_SERVER_DBG("500 STATE_STOP\n");
						_msg_handler->build_error(_write_buf, rtsp::INTERNAL_SERVER_ERROR);
						write_message(_write_buf, HL_STRAND_BIND(&process::close_internel, shared_from_this())); //����Ӧ����Ϣ�ŵ����Ͷ��� _packet_list
						return;
					}
					else if (ret == 453)
					{
						RTSP_SERVER_DBG("453 STATE_STOP\n");
						_msg_handler->build_error(_write_buf, 453);
						write_message(_write_buf, HL_STRAND_BIND(&process::close_internel, shared_from_this())); //����Ӧ����Ϣ�ŵ����Ͷ���_packet_list
						return;
					}
					else
						write_message(_write_buf, HL_STRAND_BIND(&process::write_handler, shared_from_this())); //����Ӧ����Ϣ�ŵ����Ͷ���_packet_list
					//RTSP_SERVER_DBG("_write_buf=%1%\n", _write_buf);
					
				}
			}

			void read_message(size_t size = 4 * 1024)
			{
				if (!_read_buf)
				{
					_read_buf = boost::make_shared<boost::container::vector<char> >();
					_read_buf->resize(size);
				}
				read_handler();
			}

			void read_handler(const boost::system::error_code& ec = boost::system::error_code(),  size_t recv_len = 0, unsigned int recv_pos = 0)
			{
				if (_dead)
					return;
				if (recv_pos > 1024 * 4 || ec)
				{
					AMAZON_RTSP_SERVER_DBG("error : %1%\n", ec.message());
					close_internel();
					return;
				}

				recv_pos += recv_len;
				if (recv_pos)
				{	
					auto all_size = recv_pos;
					auto left_size = 0;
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
								AMAZON_RTSP_SERVER_DBG("rth->length_h() large = %1% %2%\n", rth->length_h(), recv_pos);
								close_internel();
								return;
							}

							if (sizeof(rtp_tcp_head) + rth->length_h() <= all_size)
							{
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
							AMAZON_RTSP_SERVER_DBG("_read_buf format error\n");
							close_internel();
							return;
						}
					}
					recv_pos = all_size;
				}

				_sock->async_read_some(boost::asio::buffer(_read_buf->data() + recv_pos, _read_buf->size() - recv_pos), HL_STRAND_BIND(&process::read_handler, shared_from_this(), std::placeholders::_1, std::placeholders::_2, recv_pos));
			}

			void write_handler()
			{
				
				//RTSP_SERVER_DBG("write_message success\n");
			}
			
			void write_message(const std::string& buf, const packet_cb_type& cb)
			{		
				boost::shared_ptr<tcp_packet_t> tcp_packet = boost::make_shared<tcp_packet_t>();	
				tcp_packet->buf.emplace_back(boost::asio::buffer(buf.c_str(), buf.size()));
				tcp_packet->cb = cb;
				add_tcp_packet(tcp_packet);
			}
			


			void close_internel()
			{
				if (_dead)
					return;
				
				AMAZON_RTSP_SERVER_DBG("process\n");
				_dead = true;
				_timer.cancel();
				_check_h264_timer.cancel();
				_packet_list.clear();
				if (_sock)
				{
					boost::system::error_code ec;
					boost::asio::socket_base::linger option(true, 0);
					_sock->lowest_layer().set_option(option, ec);

					if (ec)
						SOCKET_DBG("set_option linger : %1%", ec.message());
					_sock->lowest_layer().close();
				}
				if (_session_info)
				{
					if (_session_info->is_open_h264)
						close_change_h264(_session_info->s_t.chn, _session_info->s_t.stream_type);

					if(_session_info->transport == UDP)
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
								udp_port::renew_port();
							}
						}
					}
				}
                

				if (_msg_handler)
				{
					_msg_handler->close();
					_msg_handler.reset();
				}
				
				if (_stream_handler)
				{
					_stream_handler->close();
					_stream_handler.reset();
				}

				if (_ib)
				{
					if(_ib->_ar)
						_ib->_ar->stop();
				}
                
				_ib.reset();
				_session_info.reset();
				if(_close_cb)
					_close_cb();
				_close_cb = NULL;
				AMAZON_RTSP_SERVER_DBG("process\n");
			}
				
			session_state_t play()
			{
				if (_session_info && _session_info->state_t != STATE_STOP)
				{
					if(_session_info->method == rtsp::PLAY)
					{
						if(!_stream_handler && (_session_info->st[rtp_video].setup_flag || _session_info->st[rtp_audio].setup_flag || _session_info->st[rtp_metadata].setup_flag))
						{	
							net_interface::rtsp_connect_success(_session_info->remote_ip, _session_info->url_type, _session_info->s_t.stream_type);
							_stream_handler = boost::make_shared<stream::handler>(_session_info, HL_STRAND_BIND(&process::add_tcp_packet, shared_from_this(), std::placeholders::_1), 
							HL_STRAND_BIND(&process::send_udp_packet, shared_from_this(), std::placeholders::_1), HL_STRAND_BIND(&process::read_stream, shared_from_this()));

							_ib = boost::make_shared<stream::init_buffer>();
							if (!_ib->init(_session_info->remote_ip, _session_info->remote_port, _session_info->s_t))
							{
								AMAZON_RTSP_SERVER_DBG(" close\n");
								close_internel();
								return STATE_STOP;
							}
							_session_info->state_t = STATE_PLAY;
							AMAZON_RTSP_SERVER_DBG(" read_stream start\n");
							read_stream();
							if(_session_info)
								return _session_info->state_t;
						}
					}
					if(_session_info)
						return _session_info->state_t;
				}
				return STATE_STOP;
			}
			
			void read_stream_callback(const rs_buffer::weak_buffer& wb)
			{
				if (_dead)
					return;
				if (_session_info && _session_info->state_t == STATE_PLAY)
				{						
					_sb = wb;
					unsigned char* p = (unsigned char *)_sb.data();
					RSFrameHead* rh = (RSFrameHead *)p;
					if (rh == NULL)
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
				if (_ib->_ar)
				{
					_ib->_ar->read(HL_STRAND_BIND(&process::read_stream_callback, shared_from_this(), std::placeholders::_1));
				}
			}
		
			void send_tcp_packet_handler(const boost::system::error_code& ec, const boost::shared_ptr<tcp_packet_t>& p)
			{
				if (_dead)
					return;

				if (ec)
				{
					AMAZON_RTSP_SERVER_DBG("error %1%\n", ec.message());
					close_internel();
					return;
				}
				p->cb();
				p->cb = NULL;
				send_tcp_packet();
			}
			
			void send_tcp_packet()
			{				
				if (_packet_list.size())
				{
				 	boost::shared_ptr<tcp_packet_t> p = _packet_list.front();
					_packet_list.pop_front();
					_is_writing = true;	
					boost::asio::async_write(*_sock, p->buf, HL_STRAND_BIND(&process::send_tcp_packet_handler, shared_from_this(), std::placeholders::_1, p));			
				}
				else
					_is_writing = false;				

			}
			
			void add_tcp_packet(const boost::shared_ptr<tcp_packet_t> &packet)
			{
				if(_dead || !packet)
					return;
				_packet_list.emplace_back(packet);	
				if(_is_writing)
					return;
				
				send_tcp_packet();	
			}

			void send_udp_packet_handler(const boost::system::error_code& ec, unsigned int size, const boost::shared_ptr<udp_packet_t> &packet)
			{
				if (_dead)
					return;

				if (ec)
				{
					AMAZON_RTSP_SERVER_DBG("error %1%\n", ec.message());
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


		
		struct ssl_server_opt
		{
			hl::mutex _mutex;
			bool no_sslv2;
			bool no_sslv3;
			bool no_tlsv1;
			bool no_tlsv1_1;
			bool no_tlsv1_2;
			bool no_tlsv1_3;

			bool need_cbc;

			ssl_server_opt() : no_sslv2(true), no_sslv3(true), no_tlsv1(true), no_tlsv1_1(true), no_tlsv1_2(false), no_tlsv1_3(false), need_cbc(false), _tick(0)
			{
				method_code_reason::instance().init();
			}

			static unsigned int is_new()
			{
				hl::mutex::scoped_lock lock(instance()._mutex);
				return instance()._tick;
			}

			static std::string get_algorithm_suite()
			{
				static std::string s_algorithm_suite = "ECDHE-ECDSA-AES256-GCM-SHA384:ECDHE-RSA-AES256-GCM-SHA384:DHE-RSA-AES256-GCM-SHA384:ECDHE-ECDSA-CHACHA20-POLY1305:ECDHE-RSA-CHACHA20-POLY1305:DHE-RSA-CHACHA20-POLY1305";
				static std::string s_cbc_algor_suite = "ECDHE-ECDSA-AES256-SHA384:ECDHE-RSA-AES256-SHA384:DHE-RSA-AES256-SHA256:ECDHE-ECDSA-AES256-SHA:ECDHE-RSA-AES256-SHA:ECDHE-ECDSA-AES256-GCM-SHA384:ECDHE-RSA-AES256-GCM-SHA384:DHE-RSA-AES256-GCM-SHA384:ECDHE-ECDSA-CHACHA20-POLY1305:ECDHE-RSA-CHACHA20-POLY1305:DHE-RSA-CHACHA20-POLY1305";

				hl::mutex::scoped_lock lock(instance()._mutex);
				if (instance().need_cbc)
					return s_cbc_algor_suite;

				return s_algorithm_suite;
			}

			static long get_ssl_method()
			{
				hl::mutex::scoped_lock lock(instance()._mutex);
				long server_ssl_options = 0;
				const ssl_server_opt& opt = instance();

				if (opt.no_sslv2)
					server_ssl_options |= boost::asio::ssl::context::no_sslv2;
				if (opt.no_sslv3)
					server_ssl_options |= boost::asio::ssl::context::no_sslv3;
				if (opt.no_tlsv1)
					server_ssl_options |= boost::asio::ssl::context::no_tlsv1;
				if (opt.no_tlsv1_1)
					server_ssl_options |= boost::asio::ssl::context::no_tlsv1_1;
				if (opt.no_tlsv1_2)
					server_ssl_options |= boost::asio::ssl::context::no_tlsv1_2;
				if (opt.no_tlsv1_3)
					server_ssl_options |= boost::asio::ssl::context::no_tlsv1_3;

				server_ssl_options |= SSL_OP_NO_RENEGOTIATION;

				return server_ssl_options;
			}

			void operator=(const ssl_server_opt& opt)
			{
				no_sslv2 = opt.no_sslv2;
				no_sslv3 = opt.no_sslv3;
				no_tlsv1 = opt.no_tlsv1;
				no_tlsv1_1 = opt.no_tlsv1_1;
				no_tlsv1_2 = opt.no_tlsv1_2;
				no_tlsv1_3 = opt.no_tlsv1_3;
				need_cbc = opt.need_cbc;
			}

			static void set(const ssl_server_opt& opt)
			{
				hl::mutex::scoped_lock lock(instance()._mutex);
				unsigned int tick = instance()._tick;
				instance() = opt;
				instance()._tick = ++tick;
			}

			static ssl_server_opt& instance()
			{
				static ssl_server_opt s_ssl_server_opt;
				return s_ssl_server_opt;
			}
		private:
			unsigned int _tick;
		};

		class session: public hl::strand::cpu, public std::enable_shared_from_this<session>
		{
			using session_cb_type = std::function<void()>;
			bool _dead{ false };
			boost::asio::ssl::context _context{ boost::asio::ssl::context::sslv23 };
			std::shared_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>> _socket;
			session_cb_type _close_cb{ nullptr };
			boost::shared_ptr<process> _p;

		public:
			session(const hl::socket::ptr& sock, const std::string& cert, const std::string& key, const session_cb_type& close_cb): _close_cb(close_cb)
			{
				sock->stop_security_timer();
				boost::system::error_code error;

				SSL_CTX_set_cipher_list(_context.native_handle(), ssl_server_opt::get_algorithm_suite().c_str());
				_context.set_options(ssl_server_opt::get_ssl_method(), error);
				_context.use_certificate_chain(boost::asio::const_buffer(cert.data(), cert.size()), error);
				_context.use_private_key(boost::asio::const_buffer(key.data(), key.size()), boost::asio::ssl::context::pem, error);
				_socket = std::make_shared<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>(std::move(sock->get_sock()), _context);
			}
			~session()
			{

			}
			void start()
			{
				HL_STRAND_ENSURE(&session::start, shared_from_this());
				do_handshake();
			}

			void close()
			{
				HL_STRAND_ENSURE(&session::close, shared_from_this());
				if (_dead)
					return;
				_dead = true;
				if(_close_cb)
					_close_cb();
				_close_cb = nullptr;
				if(_p)
					_p->close();
				_p.reset();
				_socket.reset();
			}

			
		private:
			void do_handshake_handler(const boost::system::error_code& error)
			{
				if (_dead)
					return;
				if (error)
				{
					AMAZON_RTSP_SERVER_DBG("error %1%\n", error.message());
					boost::system::error_code ec;
					boost::asio::socket_base::linger option(true, 0);
					_socket->lowest_layer().set_option(option, ec);
					_socket->lowest_layer().close();
					close();
					return;
				}
			//	AMAZON_RTSP_SERVER_DBG("do_handshake success\n");
				server::param_t info;
				_p = boost::make_shared<process>(_socket, info, HL_STRAND_BIND(&session::close, shared_from_this()));
				_p->start();
			}

			void do_handshake()
			{
				_socket->async_handshake(boost::asio::ssl::stream_base::server, HL_STRAND_BIND(&session::do_handshake_handler, shared_from_this(), std::placeholders::_1));
			}
		};

		class amazon_impl : public hl::strand::cpu
		{
			bool _dead{ false };
			boost::shared_ptr<hl::acceptor> _acceptor;
			std::map<int, std::shared_ptr<session>> _sessions;
			std::string _cert;
			std::string _key;
		public:
			void seesion_close(int i)
			{
				_sessions.erase(i);
			}

			void accept_handler(const hl::socket::ptr& sock)
			{
				if (_dead)
					return;
				static int i = 0;
				while (_sessions.find(i) != _sessions.end())
					i++;

				std::shared_ptr<session> s = std::make_shared<session>(sock, _cert, _key, HL_STRAND_BIND(&amazon_impl::seesion_close, this, i));
				s->start();
				_sessions.emplace(i++, s);
			}

			void start()
			{
				HL_STRAND_ENSURE(&amazon_impl::start, this);
			    AMAZON_RTSP_SERVER_DBG("start\n");
				close();
				_dead = false;
				_acceptor = boost::make_shared<hl::acceptor>(443, false, HL_STRAND_BIND(&amazon_impl::accept_handler, this, std::placeholders::_1));
				_acceptor->start();
			}

			void ser_cert_key(const std::string& cert, const std::string& key)
			{
				HL_STRAND_ENSURE(&amazon_impl::ser_cert_key, this, cert, key);
				_cert = cert;
				_key = key;
			}

			void close()
			{
				if (_dead)
					return;
				_dead = true;
				if (_acceptor)
					_acceptor->stop();
				_acceptor.reset();
				for (const auto& it : _sessions)
					it.second->close();
				_sessions.clear();
			}

			void stop()
			{
				HL_STRAND_ENSURE(&amazon_impl::stop, this);
				close();
			}

			static amazon_impl& instance()
			{
				static amazon_impl _amazon_impl;
				return _amazon_impl;
			}
		};

		void server::start()
		{
			amazon_impl::instance().start();
		}

		void server::stop()
		{
			amazon_impl::instance().stop();
		}

		void server::ser_cert_key(const std::string& cert, const std::string& key)
		{	
			amazon_impl::instance().ser_cert_key(cert, key);
		}

}






