#pragma once

#include <hl/mutex.h>
#include <boost/uuid/uuid_generators.hpp>
#include <boost/uuid/uuid_io.hpp>
#include <random>
namespace hl
{
	class uuid_generator
	{
		hl::mutex _m;
		std::mt19937_64 _mt19937_64;
		boost::uuids::basic_random_generator<std::mt19937_64> _r;

		uuid_generator() : _mt19937_64(time(0)), _r(_mt19937_64)
		{
			
		}

	public:
		static std::string gen()
		{
			static uuid_generator s_instance;
			hl::mutex::scoped_lock lock(s_instance._m);
			return boost::uuids::to_string(s_instance._r());
		}

		static size_t gen_n()
		{
			static uuid_generator s_instance;
			hl::mutex::scoped_lock lock(s_instance._m);
			return  boost::uuids::hash_value(s_instance._r());
		}
	};
}
