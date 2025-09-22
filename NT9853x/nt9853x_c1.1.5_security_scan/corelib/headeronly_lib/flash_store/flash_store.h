#pragma once
#include <functional>
#include <hl/smart_buffer.h>
#include <boost/array.hpp>
#include <hl/strand.h>
#include <zlib.h>
namespace hl
{
	namespace flash_store
	{
		enum e_param_type
		{
			e_factory_param,
			e_user_param_left,
			e_user_param_right
		};

		typedef std::function<void(void* p, size_t size, e_param_type type)> write_flash_fun;
		typedef std::function<void(void* p, size_t size, e_param_type type)> read_flash_fun;
		boost::array<hl::shared_buffer, 3> init(const write_flash_fun& write_flash_func, const read_flash_fun& read_flash_func, size_t flash_factory_size, size_t flash_user_size);
		void write_factory(const hl::shared_buffer& factory_common, const hl::shared_buffer& factory_personal, const hl::strand::callback<void(bool)>& write_callback);
		void write_user(const hl::shared_buffer& user_personal, const hl::strand::callback<void(bool)>& write_callback);
	}
}