#pragma once

#include <hl/pp.h>
#include <boost/asio/io_context.hpp>
#include <boost/asio/post.hpp>
#include <boost/core/noncopyable.hpp>
#include <boost/smart_ptr/make_shared.hpp>
#include <boost/smart_ptr/enable_shared_from_this.hpp>
#include <functional>
#include <boost/function.hpp>
#ifndef _WIN32
#include <unistd.h>
#endif

namespace hl
{
	namespace context
	{
		template<typename Tag>
		class scheduler;

		namespace __detail
		{
			class stop_all_threads
			{
				friend class hl::singleton<stop_all_threads>;

				stop_all_threads()
				{
#ifdef _WIN32
					onexit(&stop);
#else
					on_exit(&stop, NULL);
#endif
				}

#ifdef _WIN32
				static int stop()
#else
				static void stop(int, void*)
#endif
				{
					_exit(0);
				}

				void instance()
				{
					hl::singleton<stop_all_threads>::instance();
				}
			};

			struct main_tag;
			struct pool_tag;
			struct storage_tag;

			template <typename Tag>
			class thread_num
			{
				friend class hl::context::scheduler<Tag>;

				static size_t call()
				{
					return 1;
				}
			};

			template <>
			class thread_num<pool_tag>
			{
				friend class hl::context::scheduler<pool_tag>;

				static size_t call()
				{
					return boost::asio::detail::thread::hardware_concurrency() * 2;
				}
			};
		}

		class object;
		template <typename>
		class object_impl;

		template <typename Tag>
		class scheduler
		{
			friend class hl::context::object;
			template <typename>
			friend class object_impl;

			boost::asio::io_context _io_context;

			scheduler() : _io_context(__detail::thread_num<Tag>::call())
			{
				_io_context.get_executor().on_work_started();

				size_t n = __detail::thread_num<Tag>::call();
				do
				{
#ifdef _WIN32
					CreateThread(NULL, 0, &thread_fun, &_io_context, 0, NULL);
#else
					pthread_t h;
					pthread_create(&h, NULL, &thread_fun, &_io_context);
#endif
				} while (--n);
			}

			static
#ifdef _WIN32
				DWORD WINAPI
#else
				void*
#endif
				thread_fun(void* p)
			{
				((boost::asio::io_context*)p)->run();
				return 0;
			}

			static boost::asio::io_context& get_io_context()
			{
				static scheduler s_instance;
				return s_instance._io_context;
			}

		public:
			template <typename Handler>
			static void post(const Handler& h)
			{
				boost::asio::post(get_io_context(), h);
			}
		};

		typedef scheduler<__detail::main_tag> main;
		typedef scheduler<__detail::pool_tag> pool;
		typedef scheduler<__detail::storage_tag> storage;

		class object
		{
		protected:
			typedef std::function<void()> StopedHandler;

			static bool running_in_main()
			{
				return main::get_io_context().get_executor().running_in_this_thread();
			}

			template <typename Handler>
			static void post(const Handler& h)
			{
				main::post(h);
			}

#define BOOST_PP_LOCAL_LIMITS (0, 9)
#define BOOST_PP_LOCAL_MACRO(n) \
			template <typename Ptr, typename Mf BOOST_PP_ENUM_TRAILING_PARAMS(n, typename Arg)> \
			static void call_in_main(Ptr& p, Mf mf BOOST_PP_ENUM_TRAILING_BINARY_PARAMS(n, Arg, const& arg)) \
			{ \
				if (running_in_main()) \
					(p.get()->*mf)(BOOST_PP_ENUM_PARAMS(n, arg)); \
				else \
					post(std::bind(mf, p BOOST_PP_ENUM_TRAILING_PARAMS(n, arg))); \
			}
#include BOOST_PP_LOCAL_ITERATE()
		};

		template <typename Derived>
		class object_impl : boost::noncopyable, public object, public boost::enable_shared_from_this<Derived>
		{
		protected:
			using boost::enable_shared_from_this<Derived>::shared_from_this;
			using boost::enable_shared_from_this<Derived>::weak_from_this;

			static boost::asio::io_context& get_io_context()
			{
				return main::get_io_context();
			}

			static void call_stoped_handler(const StopedHandler& h = NULL)
			{
				if (h)
					post(h);
			}

		public:
			typedef boost::shared_ptr<Derived> ptr;
		};
	}
}
