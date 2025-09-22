#pragma once

#include <hl/singleton.h>

namespace hl
{
	namespace http
	{
		namespace server
		{
			namespace __detail
			{
				struct __https_port;

				inline void set_https_port(unsigned short port)
				{
					hl::singleton<unsigned short, __https_port>::instance() = port;
				}

				inline unsigned short get_https_port()
				{
					return hl::singleton<unsigned short, __https_port>::instance();
				}
			}
		}
	}
}