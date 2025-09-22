#pragma once
#include <iostream>
#include <string>
#include <map>
#include <cassert>
#include <cstdio>

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <pthread.h>
#include <unistd.h>
#endif

#include <hl/singleton.h>

namespace hl
{
	namespace module_versions_manager
	{
		class mutex
		{
			friend class impl;

			mutex()
			{
	#ifdef _WIN32
				InitializeCriticalSection(&_h);
	#else
				pthread_mutex_init(&_h, NULL);
	#endif
			}

			~mutex()
			{
	#ifdef _WIN32
				DeleteCriticalSection(&_h);
	#else
				pthread_mutex_destroy(&_h);
	#endif
			}

			void lock()
			{
	#ifdef _WIN32
				EnterCriticalSection(&_h);
	#else
				pthread_mutex_lock(&_h);
	#endif
			}

			void unlock()
			{
	#ifdef _WIN32
				LeaveCriticalSection(&_h);
	#else
				pthread_mutex_unlock(&_h);
	#endif
			}

	#ifdef _WIN32
			CRITICAL_SECTION
	#else
			pthread_mutex_t
	#endif
				_h;
			friend class detail;
		};

		class impl
		{
			std::map<std::string, std::string> _module_versions;
			mutex _mutex;

			impl()
			{

			}

			~impl()
			{

			}

		public:
			void add(const std::string& module_name, const std::string& version)
			{
				_mutex.lock();
				std::pair<std::map<std::string, std::string>::iterator, bool> ret = _module_versions.insert(std::make_pair(module_name, version));
				if (!ret.second)
				{
					printf("module name %s, version %s, is conflict\n", module_name.c_str(), version.c_str());
					assert(ret.second);
				}
			
				_mutex.unlock();
			}

			std::map<std::string, std::string> query()
			{
				_mutex.lock();
				std::map<std::string, std::string> tmp = _module_versions;
				_mutex.unlock();
				return tmp;
			}

			static impl& instance()
			{
				static impl s_impl;
				return s_impl;
			}
		};

		inline void add(const std::string& module_name, const std::string& version)
		{
			impl::instance().add(module_name, version);
		}

		inline std::map<std::string, std::string> query()
		{
			return impl::instance().query();
		}
	}
}

#define GLOBLE_REGISTER_MODULE_VERSION(module_name, module_version)  GLOBLE_REGISTER_MODULE_VERSION_I(module_name, JOIN_VERSION(module_version)) 
#define JOIN_VERSION(module_version) #module_version
#define GLOBLE_REGISTER_MODULE_VERSION_I(module_name, module_version) \
class module_name##_register_version \
{ \
	friend class hl::singleton<module_name##_register_version>; \
	module_name##_register_version() \
	{ \
		hl::module_versions_manager::add(#module_name, module_version); \
	} \
\
	static void o_o() \
	{ \
		hl::singleton<module_name##_register_version>::instance(); \
	} \
};
