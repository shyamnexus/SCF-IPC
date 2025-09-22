#ifndef __IO_SERVICE_POOL_H__
#define __IO_SERVICE_POOL_H__

#ifdef USE_IOSERVICE_POOL
#include <hl/net_driver.h>
#include <boost/smart_ptr/shared_ptr.hpp>
#include <boost/smart_ptr/make_shared.hpp>

#include <vector>

namespace ho
{
	template <typename Tag>
	struct IoServicePool
	{
		typedef boost::asio::io_service io_service;

		static io_service& get_io_service()
		{
			return instance()._io_service;
		}

		template <typename F>
		static void async_call(const F& f)
		{
			get_io_service().post(f);
		}

		template <typename F>
		static void sync_call(const F& f)
		{
			ho::event e;
			get_io_service().dispatch(sync_handler<F>(f, &e));
			e.wait();
		}

		template <typename T>
		static void async_delete(T *x)
		{
			get_io_service().post(std::bind(&boost::checked_delete<T>, x));
		}

		static void shutdown()
		{
			instance().reset();
		}
		
		~IoServicePool()
		{
			std::vector<boost::shared_ptr<ho::thread> >::iterator it;
			
			delete _work;
			for(it=_v_s_threads.begin();it!=_v_s_threads.end();++it)
			{
				(*it)->join();
				(*it).reset();
			}
		}

	private:
		template <typename F>
		struct sync_handler
		{
			sync_handler(const F& f, event *e) : _f(f), _e(e) {}
			void operator()()
			{
				_f();
				_e->notify();
			}
			F _f;
			event *_e;
		};

		void run()
		{
			prctl(PR_SET_NAME, (unsigned long)"IoServicePool", 0, 0, 0);
			//std::cout << "PID:" << pthread_self() << std::endl;
			_io_service.run();
		}

	public:
		IoServicePool(const IoServicePool& t) = delete;
		IoServicePool& operator=(const IoServicePool& t) = delete;
		
		static IoServicePool& instance()
		{
			return hl::singleton<IoServicePool>::instance();
		}

		IoServicePool()
		{
			_thread_nums = 5;
			_work = new io_service::work(_io_service);
			for(unsigned int i=0;i<_thread_nums;i++)
			{
				boost::shared_ptr<ho::thread> sp = boost::make_shared<ho::thread>();
				(*sp) = std::bind(&IoServicePool<Tag>::run, this);
				_v_s_threads.push_back(sp);
				usleep(100);
			}
		}	

	private:
		io_service _io_service;
		io_service::work *_work;
		unsigned int _thread_nums;
		std::vector<boost::shared_ptr<ho::thread> > _v_s_threads;		
	};	
}

struct HoThreadPool;
typedef ho::IoServicePool<HoThreadPool> IoSThreadPool;
#endif

#endif