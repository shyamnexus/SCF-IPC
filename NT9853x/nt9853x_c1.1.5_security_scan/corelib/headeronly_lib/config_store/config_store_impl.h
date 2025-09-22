#pragma once

#include <functional>
#include <boost/logic/tribool.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/typeof/typeof.hpp>
#include <boost/make_shared.hpp>
#include <hl/mutex.h>
#include <hl/module_versions_manager.h>
#include <list>
#include <config_store/config_store.h>
namespace config_store
{
	namespace __detail
	{
		inline unsigned int GenerateCrc(unsigned int crc,
			const void* pBuffer, size_t len)
		{
			const char* s = (const char*)pBuffer;

			if (s == NULL)
				return crc;

			while (len)
			{
				crc = Crc32Table[(crc ^ *s++) & 0xff] ^ (crc >> 8);
				len--;
			}

			return crc;
		}
ffff
		inline void* my_malloc(size_t size)
		{
			void* pdata = malloc(size);
			// 			config_store_DBG("malloc add:%p\n", pdata);
			return pdata;
		}

		inline void do_free(SyncKeyParam* buf)
		{
			// 			config_store_DBG("free buf:%p\n", buf);
			free(buf);
		}

		inline void do_nothing(const boost::shared_ptr<SyncKeyParam>&) {}

		struct stored_data
		{
			boost::shared_ptr<SyncKeyParam> _buf;
			frontend_cb _cb;

			void fill_buf(const void* buf, const size_t size, const frontend_cb& cb)
			{
				_buf = boost::shared_ptr<SyncKeyParam>((SyncKeyParam*)my_malloc(sizeof(SyncKeyParam) + size), &do_free);
				memcpy(_buf.get() + 1, buf, size);
				memset(_buf.get(), 0, sizeof(SyncKeyParam));
				_buf->size = size;
				_cb = cb;
			}

			bool check_internal(unsigned int size)
			{
				if (size + sizeof(SyncKeyParam) > storage_block_size())
					return false;
				
				unsigned int crc;

				int crclen = FIELD_OFFSET(SyncKeyParam, crc);
				crc = GenerateCrc(0, _buf.get(), crclen);
				crc = GenerateCrc(crc, (char*)_buf.get() + crclen + sizeof(_buf->crc), size + sizeof(*_buf.get()) - crclen - sizeof(_buf->crc));
				if (crc == _buf->crc)
					return true;
				else
					return false;
			}

			bool check()
			{
				if (check_internal(_buf->size))
					return true;
				
				if (check_internal(_buf->seq))
				{
					std::swap(_buf->seq, _buf->size);
					return true;
				}
				else
					return false;
			}

			void calc_check(unsigned int seq)
			{
				_buf->seq = seq;
				int crclen = FIELD_OFFSET(SyncKeyParam, crc);
				_buf->crc = GenerateCrc(0, _buf.get(), crclen);
				_buf->crc = GenerateCrc(_buf->crc, (char*)_buf.get() + crclen + sizeof(_buf->crc), _buf->size + sizeof(*_buf.get()) - crclen - sizeof(_buf->crc));
			}

			void prepare_read(size_t block_size)
			{
				_buf = boost::shared_ptr<SyncKeyParam>((SyncKeyParam*)my_malloc(block_size), &do_free);
			}

			hl::shared_buffer get_shared_data()
			{
				hl::shared_buffer sb(boost::shared_ptr<void>(_buf.get() + 1, std::bind(&do_nothing, _buf)), _buf->size);
				return sb;
			}
		};

		struct data_cache
		{
			typedef std::function<void(const stored_data& sd, const std::list<frontend_cb>& cb_list)>  background_cb;

			hl::mutex _mutex;
			stored_data _sd;
			background_cb _cb;
			std::list<frontend_cb> _cb_list;

			void get_data_cb(background_cb cb)
			{
				hl::mutex::scoped_lock lock(_mutex);
				_cb = cb;
				try_invoke();
			}

			void try_invoke()
			{
				if (_sd._buf.get() && _cb)
				{
					_cb(_sd, _cb_list);
					_sd._buf.reset();
					_cb = NULL;
					_cb_list.clear();
				}
			}

			void write(const stored_data& sd)
			{
				hl::mutex::scoped_lock lock(_mutex);
				_sd = sd;
				if (sd._cb)
					_cb_list.push_back(sd._cb);
				try_invoke();
			}

			static data_cache& instance()
			{
				return hl::singleton<data_cache>::instance();
			}
		};

		struct background_writer
		{
			boost::tribool _main_block;
			unsigned int _seq;
			boost::asio::steady_timer _timer;

			background_writer() : _main_block(boost::indeterminate), _seq(0), _timer(my_service::get_io_service())
			{
				hl::module_versions_manager::add("config_store", "1.0");
				start();
			}

			void start()
			{
				data_cache::instance().get_data_cb(std::bind(&background_writer::on_data, this, std::placeholders::_1, std::placeholders::_2));
			}

			void on_data(const stored_data& sd, const std::list<frontend_cb>& cb_list)
			{
				my_service::async_call(std::bind(&background_writer::on_data_internal, this, sd, cb_list));
			}

			void on_data_internal(stored_data sd, std::list<frontend_cb> cb_list)
			{
				bool ret;
				boost::shared_ptr<stored_data> sd1;

				if (!ensure_readed(sd1))
				{
					config_store_DBG("read all faild!!!\n");
					return;
				}

				_seq++;
				_main_block = !_main_block;
				sd.calc_check(_seq);

				ret = write_to_storage((bool)_main_block, sd._buf.get(), sd._buf->size + sizeof(SyncKeyParam));
				if (ret)
					config_store_DBG("write_to_storage _main_block=%d,seq=%u,size=%u,crc=%u\n", (bool)_main_block, sd._buf->seq, sd._buf->size, sd._buf->crc);
				else
				{
					_main_block = !_main_block;
					ret = write_to_storage((bool)_main_block, sd._buf.get(), sd._buf->size + sizeof(SyncKeyParam));
					config_store_DBG("write_to_storage _main_block=%d,seq=%u,size=%u,crc=%u\n", (bool)_main_block, sd._buf->seq, sd._buf->size, sd._buf->crc);
				}
				for (BOOST_AUTO(cb_iter, cb_list.begin()); cb_iter != cb_list.end(); cb_iter++)
				{
					(*cb_iter)(ret);
				}
				start_timer();
			}

			void start_timer()
			{
				_timer.expires_from_now(std::chrono::seconds(1));
				_timer.async_wait(std::bind(&background_writer::start, this));
			}

			void on_read(hl::shared_buffer& sb)
			{
				my_service::sync_call(std::bind(&background_writer::on_read_internal, this, boost::ref(sb)));
			}

			void on_read_internal(hl::shared_buffer& sb)
			{
				boost::shared_ptr<stored_data> sd;

				if (!ensure_readed(sd))
				{
					config_store_DBG("read all faild!!!\n");
					return;
				}

				if (!sd && !(sd = read_one_block(bool(_main_block), _seq)) && (sd = read_one_block(!bool(_main_block), _seq)))
					_main_block = !_main_block;

				if (sd)
				{
					sb = sd->get_shared_data();
					config_store_DBG("read_from_storage block=%d,seq=%u,size=%u,crc=%u\n", (bool)_main_block, sd->_buf->seq, sd->_buf->size, sd->_buf->crc);
				}
			}

			boost::shared_ptr<stored_data> read_one_block(bool main, unsigned int& seq)
			{
				boost::shared_ptr<stored_data> sd = boost::make_shared<stored_data>();

				sd->prepare_read(storage_block_size());
				if (read_from_storage(main, sd->_buf.get(), storage_block_size()))
				{
					if (sd->check())
					{
						seq = sd->_buf->seq;
						return sd;
					}
					else
					{
						config_store_DBG("read_from_storage block=%d,seq=%u,size=%u,crc=%u failed!!!\n", main, sd->_buf->seq, sd->_buf->size, sd->_buf->crc);
						return boost::shared_ptr<stored_data>();
					}
				}
				else
				{
					config_store_DBG("read_from_storage block=%d failed!!!\n", main);
					return boost::shared_ptr<stored_data>();
				}
			}

			bool ensure_readed(boost::shared_ptr<stored_data>& sd)
			{
				if (indeterminate(_main_block))
				{
					unsigned int seq_main = 0, seq_sub = 0;

					sd = read_one_block(true, seq_main);
					if (sd)
					{
						_main_block = true;
						_seq = seq_main;
					}

					boost::shared_ptr<stored_data> sdtmp = read_one_block(false, seq_sub);
					if (sdtmp && seq_sub > seq_main)
					{
						_main_block = false;
						_seq = seq_sub;
						sd = sdtmp;
					}

					if (indeterminate(_main_block))
					{
						_main_block = true;
						return false;
					}
				}

				return true;
			}

			static background_writer& instance()
			{
				return hl::singleton<background_writer>::instance();
			}
		};
	}

	//if read nothing ,you need to use default param;
	hl::shared_buffer sync_read()
	{
		hl::shared_buffer pdata;

		__detail::background_writer::instance().on_read(pdata);
		return pdata;
	}

	void async_write(const void* data, size_t size, const std::function<void(bool)>& cb)
	{
		if (size + sizeof(__detail::SyncKeyParam) > storage_block_size())
			return;

		__detail::stored_data sd;

		sd.fill_buf(data, size, cb);
		__detail::data_cache::instance().write(sd);
	}
}
