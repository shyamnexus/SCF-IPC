#pragma once

#include <hl/http/common/dbg.h>
#include <hl/http/common/error_code.h>

namespace hl
{
	namespace http
	{
		namespace __detail
		{
			class tick_transfer_all_t
			{
				boost::shared_ptr<unsigned long long> _tick;
			public:
				tick_transfer_all_t(const boost::shared_ptr<unsigned long long>& tick) : _tick(tick)
				{

				}

				typedef std::size_t result_type;
				std::size_t operator()(const boost::system::error_code& err, std::size_t size)
				{
					*_tick = 0;
					return boost::asio::transfer_all()(err, size);
				}
			};
		}
	}
}
	
		

