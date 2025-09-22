#pragma once
#include <iostream>
#include <boost/container/map.hpp>
#include <hl/strand.h>
#include <hl/expiration.h>
#include <hl/http/server_detail/connection.h>
#include <hl/socket.h>
#include "../core/common.h"
namespace rtsp
{
	class server
	{
	public:
		enum { max_nal_length = 1400 };
		enum { q_table_length = 64 };
		enum { reboot_ret = -2 };

		struct talkback_info_t
		{
			unsigned char encodeType;
			unsigned int sampleRate;	
		};

		typedef hl::strand::callback<void()> close_cb_type;
		typedef hl::strand::callback<void(const RSFrameHead& rh)> announce_cb_type;
		typedef std::function<bool()> need_auth_cb_type;
		typedef std::function<bool(std::string user_agent, std::string path)> poe_need_auth_cb_type;
		typedef std::function<void(std::string ip, unsigned short port, int state, bool flag)> smart_recording_cb_type;
		typedef std::function<bool(std::string path)> need_utc_extension_cb_type;
		typedef std::function<void(std::vector<talkback_info_t> *p)> get_talkback_info_cb_type;
		struct param_t
		{
			unsigned int max_channel;
			unsigned int max_stream;
			unsigned int max_connection;
			unsigned int timeout;

			bool is_internal;
			unsigned short port;
			unsigned short over_http_port; //default over_http_port==port
			need_auth_cb_type need_auth_cb;
			poe_need_auth_cb_type poe_need_auth_cb;
			smart_recording_cb_type smart_recording_cb;
			need_utc_extension_cb_type need_utc_ex;
			get_talkback_info_cb_type get_talkback_info_cb;
			std::function<std::string()> metadata_init_cb{ nullptr };
			std::function<bool()> multi_is_open_cb{ nullptr };
		};

		static void start(param_t& info);
		static void stop();
		static void stop_multicast();
		static void stop_user(unsigned int user_id);
	};
}