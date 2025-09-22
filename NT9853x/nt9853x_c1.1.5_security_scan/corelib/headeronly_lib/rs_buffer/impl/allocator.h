#pragma once
#include <hl/smart_buffer.h>
#include <hl/mutex.h>

#include <boost/static_assert.hpp>
#include "dbg.h"

namespace rs_buffer
{

#define MIN_USE 70

	struct buffer_state
	{
		double total_size;
		double cur_use_size;
		double cur_force_size;
		unsigned int min_use_size;
		unsigned long long less_limit_count;

		buffer_state():total_size(0), cur_use_size(0), cur_force_size(0), min_use_size(0), less_limit_count(0){}

		~buffer_state()
		{

		}
	};

	class allocator
	{
		struct block_info
		{
			bool valid;
			bool free;
			unsigned int size;
			block_info(bool valid, bool free, unsigned int size) : valid(valid), free(free), size(size) {}
			~block_info()
			{

			}
		};BOOST_STATIC_ASSERT(sizeof(block_info) == 8);

		struct used_block_info
		{
			block_info bi;
			boost::shared_ptr<void> sp;
			unsigned char reserved[8];

			used_block_info *next(unsigned int size)
			{
				return (used_block_info*)((unsigned char*)this + size);
			}

			used_block_info *next()
			{
				return (used_block_info*)((unsigned char*)this + bi.size);
			}

			static used_block_info *from_data(const void* data)
			{
				return (used_block_info*)((unsigned char*)data - sizeof(used_block_info));
			}

			void *data()
			{
				return this + 1;
			}

			void add_size(size_t size)
			{
				bi.size += (unsigned int)size;
			}

			bool enough(size_t size)
			{
				return bi.size >= size;
			}

			bool biger(size_t size)
			{
				return bi.size > size;
			}

			size_t size()
			{
				return bi.size;
			}

			bool valid()
			{
				return bi.valid;
			}

			bool try_release()
			{
				if (bi.free)
					return true;

				bi.valid = false;
				boost::weak_ptr<void> wp(sp);
				sp.~shared_ptr<void>();

				boost::shared_ptr<void> tmp = wp.lock();
				if (tmp)
				{
					new (&sp) boost::shared_ptr<void>(tmp);
					return false;
				}

				bi.free = true;
				return true;
			}

		};BOOST_STATIC_ASSERT((sizeof(used_block_info) % 8) == 0);

		buffer_state _bs;
		double _cur_use_size;
		double _cur_force_size;

		used_block_info *_start;
		used_block_info *_end;
		used_block_info *_cur;
		hl::mutex _m;

	public:
		allocator()
		{
			_cur_use_size = 0;
			_cur_force_size = 0;
			_start = _end = _cur = NULL;
			NB_PRINT("welcome to use new buffer library !!!\n");
		}

		~allocator()
		{

		}

		void stop()
		{
			if (_start)
			{
				free(_start);
				_start = NULL;
			}
		}

		void init(size_t size)
		{
			hl::mutex::scoped_lock lock(_m);

			printf("[%s]<%d>,  size = %zu\n", __FUNCTION__, __LINE__, size);

			if (size == 0 || size > 1024 * 1024 * 1024)
			{
				NB_PRINT("size = %zu", size);
			}
			if (!_start)
			{
				_start = (used_block_info*)malloc(size);
				_end = (used_block_info*)((unsigned char*)_start + size);
				_cur = _start;
				BOOST_ASSERT(_start);

				_bs.total_size = (double)size;
				_bs.cur_use_size = (double)size;
				_bs.cur_force_size = 0;
				_bs.less_limit_count = 0;
				_bs.min_use_size = 100;

				const unsigned long long one_init_block = 1024 * 1024 * 1024;
				for (unsigned int i = 0; ; i++)
				{
					if (size > one_init_block)
					{
						new ((unsigned char*)_start + i * one_init_block) block_info(false, true, one_init_block);
						size -= one_init_block;
					}
					else
					{
						new ((unsigned char*)_start + i * one_init_block) block_info(false, true, (unsigned int)size);
						break;
					}
				}
			}
		}

		static void do_nothing(void*){}

		bool is_valid(const hl::weak_buffer& wb)
		{
			hl::shared_buffer sb = wb;
			const void *ubi = sb.data();

			hl::mutex::scoped_lock lock(_m);
			if (ubi && used_block_info::from_data(ubi)->valid())
				return true;

			return false;
		}

		bool is_valid(const boost::weak_ptr<void>& wp)
		{
			boost::shared_ptr<void> sp = wp.lock();
			if (!sp)
				return false;

			const void *ubi = sp.get();

			hl::mutex::scoped_lock lock(_m);
			if (ubi && used_block_info::from_data(ubi)->valid())
				return true;

			return false;
		}

		static allocator& instance()
		{
			return hl::singleton<allocator>::instance();
		}

		boost::shared_ptr<void> allocat(size_t size)
		{
			size_t need_size = ((size + 7) & (~7)) + sizeof(used_block_info);

			hl::mutex::scoped_lock lock(_m);
			used_block_info* scan_mem = _cur;
			used_block_info* free_start = _cur;

			do
			{
				if (_cur >= _end)
				{
					_cur = _start;
					free_start = _cur;
					
					unsigned int use_rate = (unsigned int)((_cur_use_size / _bs.total_size) * 100);
					unsigned int force_rate = (unsigned int)((_cur_force_size / _bs.total_size) * 100);
					unsigned int total = use_rate + force_rate;

					//NB_PRINT("cur_use_size = %4.0lf, %%%d, cur_force_size = %4.0lf, %%%d\n", _cur_use_size, use_rate, _cur_force_size, force_rate);

					_bs.cur_use_size = _cur_use_size;
					_bs.cur_force_size = _cur_force_size;
					if (total < _bs.min_use_size)
						_bs.min_use_size = total;
					if (total <= MIN_USE)
						_bs.less_limit_count++;

					_cur_use_size = 0;
					_cur_force_size = 0;
				}

				if (_cur->try_release())
				{
					if (free_start != _cur)
						free_start->add_size(_cur->size());

					if (free_start->enough(need_size))
					{
						_cur = free_start->next((unsigned int)need_size);

						if (free_start->biger(need_size))
							new (_cur) block_info(false, true, (unsigned int)(free_start->size() - need_size));

						new (free_start) block_info(true, false, (unsigned int)need_size);
						_cur_use_size += (double)(free_start->size());
						return *(new (&(free_start->sp)) boost::shared_ptr<void>(free_start->data(), &do_nothing, boost::fast_pool_allocator<void>()));
					}
				}
				else
				{
                   _cur_force_size += _cur->size();	
				   free_start = _cur->next();
				}

				_cur = _cur->next();
			} while (scan_mem != _cur);

			return  boost::shared_ptr<void>();
		}

		void get_buffer_state(buffer_state& bs)
		{
			hl::mutex::scoped_lock lock(_m);
			bs = _bs;
		}
	};
}
