
#pragma once
#include <string>

namespace ipccommon
{
	namespace tutk_push
	{
		struct tutk_push_param_t
		{
			std::string host;
			std::string port;
			std::string p2pid;
		};

		void start(tutk_push_param_t &para);
	}
}
