#pragma once
#include <iostream>
#include <boost/container/map.hpp>
#include <hl/expiration.h>
#include <rtsp/core/common.h>
#include <rs_common/rfsframe.h>
namespace amazon_rtsp
{
#define AMAZON_RTSP_SERVER_DBG(...) RTSP_DBG("AMAZON_RTSP_SERVER", ##__VA_ARGS__)

#ifdef  _WIN32
	void open_change_h264(unsigned int channel, int subtype) {}
	void close_change_h264(unsigned int channel, int subtype) {}
	bool audio_is_close(unsigned short& chn, unsigned short& streamtype) {}
#else
	void open_change_h264(unsigned int channel, int subtype);
	void close_change_h264(unsigned int channel, int subtype);
	bool audio_is_close(unsigned short& chn, unsigned short& streamtype);
#endif // ! _win32

	using rtp_tcp_head = rtsp::rtp_tcp_head;
	//int OK = rtsp::OK;

	struct method_code_reason
	{
		static method_code_reason& instance()
		{
			static method_code_reason mcr;
			return mcr;
		}
		int find_method(const std::string& method);
		std::string& find_reason(int code);
		void init();
		method_code_reason();
		~method_code_reason();
	private:
		boost::container::map<std::string, int> _method_set;
		boost::container::map<int, std::string> _code_reason_set;
	};

	class udp_port
	{
		hl::mutex _m;
		unsigned short _port;
		udp_port();
		~udp_port();
		static udp_port& instance()
		{
			static udp_port rup;
			return rup;
		}
	public:
		static unsigned short add_port();
		static void renew_port();
	};

	class server
	{
	public:
		enum { max_nal_length = 1400 };
		enum { q_table_length = 64 };
		struct bw_info
		{
			unsigned int channel;
			unsigned int stream_type;

			unsigned int video_bw;
			unsigned int audio_bw;
			bool is_enough_bw;
		};

		struct state_info
		{
			std::string user_id;
			std::string remote_ip;
			unsigned int channel; //ch0 = 1 ch1 = 2
			unsigned int stream_type;//0 main, 1 sub
			int status_code{ 200 };
			char login_state;// 0 connecting, 1 connect_success 2 .login_out
		};

		typedef hl::strand::callback<void()> close_cb_type;
		typedef hl::strand::callback<void(bw_info&)> bw_cb_type;
		typedef hl::strand::callback<void(const RSFrameHead& rh)> announce_cb_type;
		typedef hl::strand::callback<void(const state_info& state)> state_cb_type;
		typedef std::function<bool()> need_auth_cb_type;
		typedef std::function<bool(std::string uri)> amazon_token_auth_cb_type;

		struct param_t
		{
			unsigned int max_channel{ 128 };
			unsigned int max_stream{ 3 };
			unsigned int max_connection{ 1000 };
			unsigned int timeout{ 60 };

			bool is_internal;
			unsigned short port;
			unsigned short over_http_port; //default over_http_port==port
			bw_cb_type bw_cb{ nullptr };
			state_cb_type state_cb{ nullptr };
			need_auth_cb_type need_auth_cb{ nullptr };
			amazon_token_auth_cb_type amazon_token_auth_cb;
		};

		static void start();
		static void stop();
		static void ser_cert_key(const std::string& cert, const std::string& key);
	};
}