#if !BOOST_PP_IS_ITERATING

#ifndef __hl_strand_h__
#define __hl_strand_h__

#include <hl/call_stack.h>
#include <boost/asio/io_context.hpp>
#include <boost/asio/strand.hpp>
#include <boost/asio/dispatch.hpp>
#include <boost/asio/post.hpp>
#include <boost/preprocessor/expand.hpp>
#include <boost/preprocessor/iteration/iterate.hpp>
#include <boost/preprocessor/repetition/enum_params.hpp>
#include <boost/preprocessor/repetition/enum_trailing_params.hpp>
#include <boost/preprocessor/repetition/enum_binary_params.hpp>
#include <boost/preprocessor/repetition/enum_trailing_binary_params.hpp>
#include <boost/type_traits/is_member_function_pointer.hpp>
#include <boost/type_traits/remove_reference.hpp>
#include <boost/type_traits/is_base_of.hpp>
#include <boost/mpl/front.hpp>
#include <boost/mpl/if.hpp>
#include <boost/tti/has_type.hpp>
#include <boost/tti/has_static_member_function.hpp>
#include <boost/core/enable_if.hpp>
#include <boost/core/explicit_operator_bool.hpp>
#include <boost/function_types/parameter_types.hpp>
#include <boost/function.hpp>
#include <functional>
#include <boost/typeof/typeof.hpp>
#include <boost/smart_ptr/make_shared.hpp>
#include <boost/type_index.hpp>
#ifndef _WIN32
#include <sys/prctl.h>
#endif

namespace hl
{
	class strand
	{
		struct __backend_thread_num
		{		
			BOOST_TTI_HAS_STATIC_MEMBER_FUNCTION(backend_thread_num);

			template <typename Tag>
			struct implemented_in : has_static_member_function_backend_thread_num<Tag, size_t()> {};

			template <typename Tag>
			static typename boost::enable_if<implemented_in<Tag>, size_t>::type get()
			{
				return Tag::backend_thread_num();
			}

			template <typename Tag>
			static typename boost::disable_if<implemented_in<Tag>, size_t>::type get()
			{
				return 1;
			}
		};
		
		template <typename Tag>
		struct __backend
		{
			typedef std::pair<boost::asio::io_context*, std::string> thread_param_type;

			boost::asio::io_context _io_context;

			static
#ifdef _WIN32
			DWORD WINAPI thread_fun(void* p)
			{
				__HL_CALL_STACK_THREAD("hl_strand_backend");
				static_cast<boost::asio::io_context *>(p)->run();
				return 0;
			}
#else
			void* thread_fun(void* p)
			{

				thread_param_type *pp = (thread_param_type*)p;
                std::size_t first_pos = pp->second.find_last_of(':');
                if (first_pos == std::string::npos)
                {
                    prctl(PR_SET_NAME, pp->second.c_str());
                }
                else
                {
                    std::string thr_sub_name = pp->second.substr(first_pos + 1);
                    std::size_t second_pos = thr_sub_name.find_last_of('<');
                    if (second_pos == std::string::npos)
                    {
                        prctl(PR_SET_NAME, thr_sub_name.c_str());
                    }
                    else
                    {
                        prctl(PR_SET_NAME, thr_sub_name.substr(second_pos + 1).c_str());
                    }
                }

				//prctl(PR_SET_NAME, pp->second.c_str());
				__HL_CALL_STACK_THREAD(pp->second.c_str());
				pp->first->run();
				return 0;
			}
#endif
				

			__backend()
			{
				_io_context.get_executor().on_work_started();

				size_t thread_num = __backend_thread_num::get<Tag>();
				do
				{
#ifdef _WIN32
					CreateThread(NULL, 0, &thread_fun, &_io_context, 0, NULL);
#else
					thread_param_type *p = new thread_param_type(&_io_context, boost::typeindex::type_id<Tag>().pretty_name());

					pthread_t h;
					pthread_create(&h, NULL, &thread_fun, p);
#endif
				} while (--thread_num);
			}

			~__backend() {}

			static boost::asio::io_context& get_io_context()
			{
				static __backend s_backend;
				return s_backend._io_context;
			}
		};

		struct __strand_base {};

	public:
		template <typename Tag, typename = void>
		class basic : __strand_base
		{
			friend class strand;

			typedef basic __basic_type;
			typedef boost::asio::io_context& __strand_type;

			__strand_type _strand;

		protected:
			basic() : _strand(__backend<Tag>::get_io_context()) {}
			~basic() {}

			__strand_type get_strand() const
			{
				return _strand;
			}

			bool running_in_this_thread() const
			{
				return _strand.get_executor().running_in_this_thread();
			}
		};

		template <typename Tag>
		class basic<Tag, typename boost::enable_if<__backend_thread_num::implemented_in<Tag> >::type> : __strand_base
		{
			friend class strand;

			typedef basic __basic_type;
			typedef boost::asio::strand<boost::asio::io_context::executor_type> __strand_type;

			__strand_type _strand;

		protected:
			basic() : _strand(boost::asio::make_strand(__backend<Tag>::get_io_context())) {}
			~basic() {}

			const __strand_type& get_strand() const
			{
				return _strand;
			}

			bool running_in_this_thread() const
			{
				return _strand.running_in_this_thread();
			}
		};

	private:
		struct __cpu_tag
		{
			static size_t backend_thread_num()
			{
#ifdef BACKEND_THREAD_NUM
				return BACKEND_THREAD_NUM;
#else
				return boost::asio::detail::thread::hardware_concurrency() * 2 + 8;
#endif // BACKEND_THREAD_NUM

				
			}
		};

	public:
		typedef basic<__cpu_tag> cpu;

	private:
		struct __global_tag {};
		typedef basic<__global_tag> __global;

		template <typename F, typename Basic>
		class __bind_t
		{
			F _f;
			Basic _basic;
			bool _force_post;

		public:
			typedef void result_type;

			__bind_t(const F& f, const Basic& b) : _f(f), _basic(b), _force_post(false) {}
			__bind_t(const __bind_t& other, bool) : _f(other._f), _basic(other._basic), _force_post(true) {}
			~__bind_t() {}

#define __HL_STRAND_ITERATING_BIND_T
#define BOOST_PP_ITERATION_LIMITS (0, 9)
#define BOOST_PP_FILENAME_1 <hl/strand.h>
#include BOOST_PP_ITERATE()
#undef __HL_STRAND_ITERATING_BIND_T
		};

		template <typename F>
		struct __class_of
		{
			typedef typename boost::function_types::parameter_types<F>::type parameter_types;
			typedef typename boost::mpl::front<parameter_types>::type class_reference_type;
			typedef typename boost::remove_reference<class_reference_type>::type type;
		};

		struct __basic_type
		{			
			template <typename F>
			struct typedef_in_class_of : boost::mpl::and_<
				boost::is_member_function_pointer<F>,
				boost::is_base_of<__strand_base, typename __class_of<F>::type>
			> {};
		};

		template <typename BindF, typename Basic>
		struct __bind_result
		{
			typedef __bind_t<BindF, typename Basic::__basic_type> type;
		};

	public:
		template <typename F, typename BindF, typename P>
		static typename boost::lazy_enable_if<__basic_type::typedef_in_class_of<F>, __bind_result<BindF, typename __class_of<F>::type> >::type
			__bind(const BindF& bind_f, const P& p)
		{
			return typename __bind_result<BindF, typename __class_of<F>::type>::type(bind_f, *p);
		}

		template <typename F, typename BindF, typename P>
		static typename boost::lazy_disable_if<__basic_type::typedef_in_class_of<F>, __bind_result<BindF, __global> >::type
			__bind(const BindF& bind_f, const P&)
		{
			return typename __bind_result<BindF, __global>::type(bind_f, __global());
		}

#ifdef DEBUG_HL_CALL_STACK
	private:
		template <typename F>
		struct __bind_frame_t
		{
			typedef void result_type;

			F _f;
			hl::call_stack::frame::name _frame_name;

			__bind_frame_t(const F& f, const hl::call_stack::frame::name& frame_name) : _f(f), _frame_name(frame_name) {}
			~__bind_frame_t() {}

#define __HL_STRAND_ITERATING_BIND_FRAME_T
#define BOOST_PP_ITERATION_LIMITS (0, 9)
#define BOOST_PP_FILENAME_1 <hl/strand.h>
#include BOOST_PP_ITERATE()
#undef __HL_STRAND_ITERATING_BIND_FRAME_T
		};

	public:
		template <typename F>
		static __bind_frame_t<F> __bind_frame(const F& f, const hl::call_stack::frame::name& frame_name)
		{
			return __bind_frame_t<F>(f, frame_name);
		}
#endif

	public:
		template <typename Signature, typename Dummy = void>
		class callback;

#define __HL_STRAND_ITERATING_CALLBACK
#define BOOST_PP_ITERATION_LIMITS (0, 9)
#define BOOST_PP_FILENAME_1 <hl/strand.h>
#include BOOST_PP_ITERATE()
#undef __HL_STRAND_ITERATING_CALLBACK
	};
}

#define HL_STRAND_BIND(...) \
hl::strand::__bind<BOOST_TYPEOF(BOOST_PP_EXPAND(__HL_STRAND_BIND_I(__VA_ARGS__)))>( \
	__HL_STRAND_BIND_FRAME(__VA_ARGS__), \
	BOOST_PP_EXPAND(__HL_STRAND_BIND_II(__VA_ARGS__, 0)) \
)
#define __HL_STRAND_BIND_I(f, ...) f
#define __HL_STRAND_BIND_II(_, p, ...) p
#ifdef DEBUG_HL_CALL_STACK
#define __HL_STRAND_FRAME_NAME(...) __HL_STRAND_FRAME_NAME_I(BOOST_PP_EXPAND(__HL_STRAND_BIND_I(__VA_ARGS__)))
#define __HL_STRAND_FRAME_NAME_I(f) hl::call_stack::frame::name::make<BOOST_TYPEOF(f)>(BOOST_PP_STRINGIZE(f))
#define __HL_STRAND_BIND_FRAME(...) \
hl::strand::__bind_frame(std::bind(__VA_ARGS__), __HL_STRAND_FRAME_NAME(__VA_ARGS__))
#define __HL_STRAND_FRAME(...) hl::call_stack::frame __hl_strand_frame(__HL_STRAND_FRAME_NAME(__VA_ARGS__))
#else
#define __HL_STRAND_BIND_FRAME(...) std::bind(__VA_ARGS__)
#define __HL_STRAND_FRAME(...)
#endif

#define HL_STRAND_ENSURE(...) \
if (!running_in_this_thread()) \
{ \
	boost::asio::post(get_strand(), std::bind(__VA_ARGS__)); \
	return; \
} \
__HL_STRAND_FRAME(__VA_ARGS__);

#define HL_STRAND_INVOKE_SOCKET_OP(...) \
if (!running_in_this_thread()) \
{ \
	boost::asio::dispatch(get_strand(), std::bind(__VA_ARGS__)); \
	return; \
} \
__HL_STRAND_FRAME(__VA_ARGS__);

#endif

#elif defined(__HL_STRAND_ITERATING_BIND_T)

#define N BOOST_PP_ITERATION()

#if N
template <BOOST_PP_ENUM_PARAMS(N, typename A)>
#endif
void operator()(BOOST_PP_ENUM_BINARY_PARAMS(N, const A, &a)) const
{
	if (!_force_post && _basic.running_in_this_thread())
	{
		_f(BOOST_PP_ENUM_PARAMS(N, a));
		return;
	}
#if N
	BOOST_AUTO(f, std::bind(_f, BOOST_PP_ENUM_PARAMS(N, a)));
#else
	const F& f = _f;
#endif
	if (_force_post)
		boost::asio::post(_basic.get_strand(), f);
	else
		boost::asio::dispatch(_basic.get_strand(), f);
}

#undef N

#elif defined(__HL_STRAND_ITERATING_BIND_FRAME_T)

#define N BOOST_PP_ITERATION()

#if N
template <BOOST_PP_ENUM_PARAMS(N, typename A)>
#endif
void operator()(BOOST_PP_ENUM_BINARY_PARAMS(N, const A, &a)) const
{
	hl::call_stack::frame f(_frame_name);
	_f(BOOST_PP_ENUM_PARAMS(N, a));
}

#undef N

#elif defined(__HL_STRAND_ITERATING_CALLBACK)

#define N BOOST_PP_ITERATION()

template <BOOST_PP_ENUM_PARAMS(N, typename A) BOOST_PP_COMMA_IF(N) typename Dummy>
class callback<void(BOOST_PP_ENUM_PARAMS(N, A)), Dummy>
{
	struct __clear_type {};
	typedef std::function<void(BOOST_PP_ENUM_PARAMS(N, A))> __function_type;
	boost::shared_ptr<__function_type> _f;

public:
	callback(__clear_type * = NULL) {}

	template <typename F, typename Basic>
	callback(const __bind_t<F, Basic>& f) : _f(boost::make_shared<__function_type>(__bind_t<F, Basic>(f, true))) {}

	~callback() {}

	BOOST_EXPLICIT_OPERATOR_BOOL()

	bool operator!() const
	{
		return !_f;
	}

	void operator=(__clear_type *)
	{
		_f.reset();
	}

	void operator()(BOOST_PP_ENUM_BINARY_PARAMS(N, A, a)) const
	{
		if (_f)
			(*_f)(BOOST_PP_ENUM_PARAMS(N, a));
	}
};

#undef N

#endif
