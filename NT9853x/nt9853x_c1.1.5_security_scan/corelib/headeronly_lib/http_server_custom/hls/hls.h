#pragma once
#include <boost/function.hpp>

namespace hl
{
	namespace http_server_custom
	{
		namespace hls
		{

			void notify(unsigned int channel, unsigned int stream_type, bool is_open);
			unsigned int get_channel(const unsigned char* channel, bool& has_channel, unsigned int&stream_type);
			bool stream_has_audio(unsigned int channel, unsigned int stram_type);
			void pause_hls_server(const std::function<void()>& cb = NULL);
			bool continue_hls_server();

			void register_hls_service(bool is_internal, unsigned int max_stream, bool need_auth, const std::vector<std::string>& server_name = { "normal" });
		}
	}
}

