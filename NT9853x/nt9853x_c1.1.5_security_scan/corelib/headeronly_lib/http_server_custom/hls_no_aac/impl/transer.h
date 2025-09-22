#pragma once
#include <boost/smart_ptr/shared_ptr.hpp>
#include <boost/smart_ptr/make_shared.hpp>

#include <vector>
#include <stdio.h>
#include <rs_common/RSFrame.h>


namespace hl
{
	namespace http_server_custom
	{
		namespace hls
		{
			namespace detail
			{
				class transcoder
				{
				public:
					transcoder()
					{
					
					}

					void init_transcoder(RSFrameHead* aframe)
					{
							
					}

					~transcoder()
					{
						
					}

					boost::shared_ptr<std::vector<char> > trans(void* data, size_t size, RSFrameHead* aframe)
					{
						return boost::make_shared<std::vector<char> >();
					}

				};
			}
		}
	}
}


