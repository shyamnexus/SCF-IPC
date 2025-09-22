#pragma once

#if defined(NO_DEBUG_HL_CALL_STACK) || !defined(DEBUG_HL_CALL_STACK) && !defined(DEBUG_HL)
#undef DEBUG_HL_CALL_STACK
#else
#ifndef DEBUG_HL_CALL_STACK
#define DEBUG_HL_CALL_STACK
#endif
#endif

#ifndef DEBUG_HL_CALL_STACK

#define __HL_CALL_STACK_THREAD(name)
#define HL_CALL_STACK_THREAD(name)
#define HL_CALL_STACK_FRAME(frame_name)
#define HL_CALL_STACK_FRAME_LINE()

#else

#include <hl/mutex.h>
#include <boost/asio/steady_timer.hpp>
#include <boost/typeof/typeof.hpp>
#include <boost/type_index.hpp>
#include <boost/type_traits/remove_pointer.hpp>
#include <boost/type_traits/is_function.hpp>
#include <boost/type_traits/is_member_function_pointer.hpp>
#include <boost/function_types/parameter_types.hpp>
#include <boost/mpl/front.hpp>
#include <boost/core/enable_if.hpp>
#include <boost/smart_ptr/make_shared.hpp>
#include <boost/utility/string_view.hpp>
#include <boost/format.hpp>
#include <boost/preprocessor/stringize.hpp>
#include <boost/preprocessor/cat.hpp>
#include <vector>
#include <map>
#include <iostream>
#include <signal.h>
#ifndef _WIN32
#include <sys/types.h>
#include <sys/syscall.h>
#endif

namespace hl
{
	class call_stack
	{
		struct time
		{
			unsigned long long tick;
			unsigned long long ms;

			enum
			{
				e_tick_duration_ms = 300,
				e_long_frame_ms = 600,
				e_blocking_frame_ms = 20000
			};

			time() : tick(0), ms(0) {}
			~time() {}

			void refresh()
			{
				auto now = std::chrono::steady_clock::now();
				ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
				++tick;
			}

			bool is_long(const time& now) const
			{
				return now.tick >= tick + e_long_frame_ms/e_tick_duration_ms;
			}

			bool check_blocking() const
			{
				return tick % ((e_blocking_frame_ms>>1)/e_tick_duration_ms) == 0;
			}

			bool is_blocking(const time& now) const
			{
				return now.tick >= tick + e_blocking_frame_ms/e_tick_duration_ms;
			}
		};

	public:
		class frame
		{
			friend class call_stack;

		public:
			struct name
			{
				boost::string_view prefix;
				boost::string_view func;

				template <typename T>
				struct namespace_prefix
				{
					std::string _str;

					namespace_prefix()
					{
						std::string str = boost::typeindex::type_id<T>().pretty_name();
						size_t pos = str.find_last_of(':');
						if (pos == std::string::npos)
							return;
#ifdef _WIN32
						size_t start = (str[0] == 'c' ? 6 : 7);
						_str = str.substr(start, pos + 1 - start);
#else
						_str = str.substr(0, pos + 1);
#endif
					}

					~namespace_prefix() {}

					static boost::string_view get()
					{
						static namespace_prefix s_instance;
						return s_instance._str;
					}
				};

				struct const_string : boost::string_view
				{
					template <size_t N>
					const_string(const char(&str)[N]) : boost::string_view(str, N-1) {}
					~const_string() {}
				};

				static name make(const const_string& func)
				{
					name n;
					n.func = func;
					return n;
				}

				static name make(long, const const_string& func)
				{
					name n;
					n.prefix = const_string("_line_:");
					n.func = func;
					return n;
				}

				template <typename F>
				static typename boost::enable_if<boost::is_function<typename boost::remove_pointer<F>::type>, name>::type
					make(const const_string& func)
				{
					name n;
					n.prefix = const_string("_global_:");
					n.func = func;
					if (n.func[0] == '&')
						n.func.remove_prefix(1);
					return n;
				}

				template <typename F>
				static typename boost::enable_if<boost::is_member_function_pointer<F>, name>::type
					make(const const_string& func)
				{
					typedef typename boost::function_types::parameter_types<F>::type parameter_types;
					typedef typename boost::mpl::front<parameter_types>::type class_type;
					name n;
					n.prefix = namespace_prefix<class_type>::get();
					n.func = func;
					n.func.remove_prefix(1);
					return n;
				}
			};

		private:
			struct info
			{
				name frame_name;
				time begin;
			};

		public:
			frame(const name& name)
			{
				if (thread::current())
					thread::current()->add(name);
			}

			~frame()
			{
				if (thread::current())
					thread::current()->del();
			}
		};

		class thread
		{
			friend class call_stack;

			struct info
			{
				typedef boost::shared_ptr<info> ptr;

				hl::mutex _mutex;
				std::string _name;
				std::vector<frame::info> _frames;
				frame::info _last_frame;
				std::string _format_buf;
				time _now;
				bool _check_time;

				void add(const frame::name& frame_name)
				{
					hl::mutex::scoped_lock lock(_mutex);
					frame::info frame_info;
					frame_info.frame_name = frame_name;
					frame_info.begin = _now;
					_frames.push_back(frame_info);
				}

				void del()
				{
					hl::mutex::scoped_lock lock(_mutex);
					if (_check_time && _frames.back().begin.is_long(_now))
						dump("[HL_CALL_STACK_LONG]");
					if (_frames.size() == 1)
						_last_frame = _frames.back();
					_frames.pop_back();
				}

				void refresh_time(const time& now)
				{
					hl::mutex::scoped_lock lock(_mutex);
					_now = now;
					if (_check_time && !_frames.empty() && _now.check_blocking() && _frames.front().begin.is_blocking(_now))
						dump("[HL_CALL_STACK_BLOCKING]");	
				}

				void dump(const boost::string_view& what)
				{
					boost::format fmt("%1%thread:{name:'%2%', now:(%3%, %4%ms)}\n");
					fmt % what % _name % _now.tick % _now.ms;
					_format_buf = fmt.str();

					if (_frames.empty())
					{
						fmt.parse("\tlast_frame:{name:'%1%%2%', begin:(%3%, %4%ms)\n");
						fmt % _last_frame.frame_name.prefix % _last_frame.frame_name.func;
						fmt % _last_frame.begin.tick % _last_frame.begin.ms;
						_format_buf += fmt.str();
					}
					else
					{
						fmt.parse("\tframe:{name:'%1%%2%', begin:(%3%, %4%ms), elapse:(%5%, %6%ms)}\n");
						for (BOOST_AUTO(it, _frames.begin()); it != _frames.end(); ++it)
						{
							fmt % it->frame_name.prefix % it->frame_name.func;
							fmt % it->begin.tick % it->begin.ms;
							fmt % (_now.tick - it->begin.tick) % (_now.ms - it->begin.ms);
							_format_buf += fmt.str();
							fmt.clear_binds();
						}
					}				
					
					std::cout << _format_buf;
				}
			};

			static info *& current()
			{
				static
#ifdef _WIN32
					__declspec(thread)
#else
					__thread
#endif
					info *s_info = NULL;
				return s_info;
			}

			info::ptr _info_ptr;

		public:
			thread(const boost::string_view& name, bool check_time = false)
			{
				if (!current())
				{
					_info_ptr = boost::make_shared<info>();
					_info_ptr->_name.append(name.data(), name.size());
					_info_ptr->_check_time = check_time;
					current() = _info_ptr.get();
					__threads::instance().add(_info_ptr);
				}
			}

			~thread()
			{
				if (_info_ptr)
				{
					_info_ptr.reset();
					current() = NULL;
					__threads::instance().del();
				}
			}
		};

	private:
		struct __threads
		{
#ifdef _WIN32
			typedef DWORD thread_id;
			static thread_id current_thread_id()
			{
				return GetCurrentThreadId();
			}
#else
			typedef pid_t thread_id;
			static thread_id current_thread_id()
			{
				return syscall(SYS_gettid);
			}
#endif

			hl::mutex _mutex;
			std::map<thread_id, thread::info::ptr> _threads;
			time _now;

			static __threads& instance()
			{
				static __threads s_instance;
				return s_instance;
			}

			__threads()
			{
				_now.refresh();

				boost::format fmt("[HL_CALL_STACK]enabled, now(%1%, %2%ms), tick_duration:%3%ms\n");
				fmt % _now.tick % _now.ms % time::e_tick_duration_ms;
				std::cout << fmt.str();

#ifdef _WIN32
				CreateThread(NULL, 0, &thread_fun, this, 0, NULL);
#else
				::signal(SIGSEGV, &on_signal);
				::signal(SIGABRT, &on_signal);

				pthread_t h;
				pthread_create(&h, NULL, &thread_fun, this);
#endif
			}

			~__threads() {}

#ifndef _WIN32
			static void on_signal(int signum)
			{
				const char *c_what = "[HL_CALL_STACK_CRASH]";

				thread::info::ptr thread_info_ptr = instance().get();
				if (thread_info_ptr)
					thread_info_ptr->dump(c_what);
				else
					std::cout << c_what << std::endl;

				::signal(SIGSEGV, SIG_DFL);
				::signal(SIGABRT, SIG_DFL);
				::raise(signum);
			}
#endif

			static
#ifdef _WIN32
				DWORD WINAPI
#else
				void*
#endif
				thread_fun(void* p)
			{
				thread t("hl_call_stack_threads");
				static_cast<__threads *>(p)->run();
				return 0;
			}

			void run()
			{
				std::vector<thread::info::ptr> threads;
				do
				{
#ifdef _WIN32
					Sleep(time::e_tick_duration_ms);
#else
					usleep(time::e_tick_duration_ms * 1000);
#endif
					{
						hl::mutex::scoped_lock lock(_mutex);
						_now.refresh();

						threads.clear();
						threads.reserve(_threads.size());
						for (BOOST_AUTO(it, _threads.begin()); it != _threads.end(); ++it)
							threads.push_back(it->second);
					}

					for (BOOST_AUTO(it, threads.begin()); it != threads.end(); ++it)
						(*it)->refresh_time(_now);
				} while (true);
			}

			void add(const thread::info::ptr& thread_info_ptr)
			{
				hl::mutex::scoped_lock lock(_mutex);
				_threads.insert(std::make_pair(current_thread_id(), thread_info_ptr));
				thread_info_ptr->_now = _now;
			}

			void del()
			{
				hl::mutex::scoped_lock lock(_mutex);
				_threads.erase(current_thread_id());
			}

			thread::info::ptr get()
			{
				hl::mutex::scoped_lock lock(_mutex);
				BOOST_AUTO(it, _threads.find(current_thread_id()));
				if (it != _threads.end())
					return it->second;
				return thread::info::ptr();
			}
		};
	};
}

#define __HL_CALL_STACK_THREAD(name) \
hl::call_stack::thread __hl_call_stack_thread(name, true)

#define HL_CALL_STACK_THREAD(name) \
hl::call_stack::thread __hl_call_stack_thread(name)

#define HL_CALL_STACK_FRAME(frame_name) \
BOOST_PP_CAT(hl::call_stack::frame __hl_call_stack_frame, __LINE__)( \
hl::call_stack::frame::name::make(frame_name) \
)

#define HL_CALL_STACK_FRAME_LINE() \
BOOST_PP_CAT(hl::call_stack::frame __hl_call_stack_frame, __LINE__)( \
hl::call_stack::frame::name::make(__LINE__, BOOST_PP_STRINGIZE(BOOST_PP_CAT(__LINE__,))) \
)

#endif