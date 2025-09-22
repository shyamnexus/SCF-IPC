#pragma once
#include <vector>
#include <iostream>
namespace rs_projection_screen
{
	void register_projection_screen_service(bool is_internal, unsigned int max_stream, bool need_auth, const std::vector<std::string>& server_name = { "normal" });
}