#pragma once
#include <boost/asio/post.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/strand.hpp>
#include <boost/asio/dispatch.hpp>
#include <thread>


namespace amazon_rtsp
{
	namespace io_core
	{
		using ioc_service = boost::asio::io_context;

		template <typename Tag>
		class io_context_service
		{
			
			static bool running_in_this_thread() 
			{
				return get_io_context().get_executor().running_in_this_thread();
			}

		public:

			template <typename F>
			static void post(F&& f) 
			{
				boost::asio::post(get_io_context(), std::forward<F>(f));
			}

			static ioc_service& get_io_context()
			{
				static ioc_service ioc{1};
				static std::thread _([]()
				{
					ioc.get_executor().on_work_started();
					ioc.run();
				});
				return ioc;
			}
		};
	}
}
