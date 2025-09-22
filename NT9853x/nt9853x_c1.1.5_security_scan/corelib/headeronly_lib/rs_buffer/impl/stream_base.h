#pragma once

#include <hl/smart_buffer.h>
#include <boost/container/list.hpp>

#include <boost/enable_shared_from_this.hpp>
#include <boost/pool/pool_alloc.hpp>
#include <boost/container/list.hpp>
#include <boost/logic/tribool.hpp>
#include <boost/function.hpp>
#include <boost/chrono.hpp>

#include <string>
#include <map>

#include <rs_buffer/rs_buffer.h>
#include "tmie_corrector.h"
#include "rs_buffer_mid.h"
#include "allocator.h"
#include <rs_common/RSFrame.h>
#include "dbg.h"

//#include <securec/securec.h>  

namespace rs_buffer
{
	bool& is_stop()
	{
		static bool s_is_stop = false;
		return s_is_stop;
	}

	struct extern_info
	{
		fail_encode_cb_t fail_encode_cb;
	};

	extern_info& extern_info_instance()
	{
		static extern_info s_extern_info;
		return s_extern_info;
	}

	struct stream_info
	{
		unsigned long long write_tick_time;
		unsigned long long last_I_tick_time;
		unsigned long long fream_id;
		std::chrono::steady_clock::time_point base_time_point;
		std::map<std::string, boost::weak_ptr<asyn_read_mid> > read_info;
		stream_info()
		{
			write_tick_time = 0;
			last_I_tick_time = 0;
			fream_id = 0;
		}
	};

	void do_nothing(const boost::shared_ptr<char>&) {}

	struct stream_base : public boost::enable_shared_from_this<stream_base>
	{
	protected:
		typedef std::function<void()> notify;
		struct notifys
		{
			std::string reader;
			notify n;

			notifys(const std::string& reader, const notify& n) : reader(reader), n(n) {}
		};

		hl::mutex _m;
		time_corrector _tc;
		std::chrono::steady_clock::time_point _last_write_time_point;
		boost::container::list<weak_stream_node, boost::fast_pool_allocator<weak_stream_node> > _weak_stream;

		virtual void clean_index(unsigned long long) {}
		virtual void clean_index() {}
		virtual void set_stream_index(
			unsigned long long time,
			const hl::shared_buffer& sb,
			const se_shared_frame& se_sb,
			const weak_stream_list_it& it)
		{
			(void)time; (void)sb; (void)se_sb; (void)it;
		};

		virtual void av_capture(const std::string& reader, boost::container::vector<weak_buffer>& v) { (void)reader; (void)v;  }
		virtual void set_read_cfg(const boost::shared_ptr<asyn_read_mid>& arm) = 0;
		virtual boost::tribool locate(asyn_read_mid *arm, hl::weak_buffer& sb, se_weak_frame& se_sb, attach_weak_frame& m_wb) = 0;

		virtual boost::tuple<hl::shared_buffer, hl::shared_buffer> av_get_encode_info()
		{
			return boost::make_tuple(hl::shared_buffer(), hl::shared_buffer());
		};

		void add_callback(const std::string& reader, const notify& n)
		{
			_notifys.push_back(notifys(reader, n));
		}

		void do_callback()
		{
			for (auto size = _notifys.size(); size > 0; --size)
			{
				_notifys.front().n();
				_notifys.pop_front();
			}
		}

		/*boost::shared_ptr<void> alloc_and_copy(const hl::buffer_view* bv, size_t& size)
		{
			unsigned int len = 0;
			const hl::buffer_view *p = bv;

			for (size_t tmp_size = size; tmp_size--;) 
			{
				len += p->size();
				p++;
			}

			boost::shared_ptr<void> sp = allocator::instance().allocat(len);
			if (!sp)
			{
				NB_PRINT("buffer no free!!!\n");
				return  boost::shared_ptr<void>();
			}

			unsigned char *d = (unsigned char*)sp.get();
			unsigned int d_len = len;

			for (unsigned int i = 0; i < size; i++)
			{
				std::copy(bv->data<unsigned char>(), bv->data<unsigned char>() + bv->size(), d);
				d += bv->size();
				d_len -= bv->size();
				bv++;
			}
			
			size = len;
			return sp;
		}*/

		boost::shared_ptr<void> alloc_and_copy(
			const hl::buffer_view* bv, size_t& size, 
			const hl::buffer_view* secure_bv, size_t& secure_size,
			const hl::buffer_view* m_bv, size_t& m_size)
		{
			unsigned int len = 0;
			const hl::buffer_view* p = bv;

			for (size_t tmp_size = size; tmp_size--; ++p)
			{
				len += (unsigned int)p->size();
			}

			unsigned int secure_len = 0;
			const hl::buffer_view* secure_p = secure_bv;
			for (size_t tmp_size = secure_size; tmp_size--;++secure_p)
			{
				secure_len += (unsigned int)secure_p->size();
			}

			unsigned int m_len = 0;
			const hl::buffer_view* m_p = m_bv;
			for (size_t tmp_size = m_size; tmp_size--; ++m_p)
			{
				m_len += (unsigned int)m_p->size();
			}

			boost::shared_ptr<void> sp = allocator::instance().allocat(len + secure_len + m_len);
			if (!sp)
			{
				NB_PRINT("buffer no free!!!\n");
				return  boost::shared_ptr<void>();
			}

			unsigned char* d = (unsigned char*)sp.get();
			//unsigned int d_len = len + secure_len;

			for (unsigned int i = 0; i < size; i++)
			{
				std::copy(bv->data<unsigned char>(), bv->data<unsigned char>() + bv->size(), d);
				d += bv->size();
				//d_len -= bv->size();
				bv++;
			}

			for (unsigned int i = 0; i < secure_size; i++)
			{
				std::copy(secure_bv->data<unsigned char>(), secure_bv->data<unsigned char>() + secure_bv->size(), d);
				d += secure_bv->size();
				//d_len -= bv->size();
				secure_bv++;
			}

			for (unsigned int i = 0; i < m_size; i++)
			{
				std::copy(m_bv->data<unsigned char>(), m_bv->data<unsigned char>() + m_bv->size(), d);
				d += m_bv->size();
				//d_len -= bv->size();
				m_bv++;
			}

			size = len;
			secure_size = secure_len;
			m_size = m_len;
			return sp;
		}

	private:
		bool _one_stream_only_one_write_thanks;
		boost::container::list<notifys, boost::fast_pool_allocator<notifys> > _notifys;

		void do_release(void* p, const std::string& id)
		{
			hl::mutex::scoped_lock lock(_m);
			for (BOOST_AUTO(it, _notifys.begin()); it != _notifys.end(); ++it)
				if (it->reader == id)
				{
					_notifys.erase(it);
					break;
				}

			si.read_info.erase(id);
			delete (asyn_read_mid*)p;
		}

		void clean()
		{
			if (_weak_stream.empty())
				return;

			while (_weak_stream.begin() != _weak_stream.end())
			{
				if (allocator::instance().is_valid(_weak_stream.begin()->wb))
				{
					clean_index(_weak_stream.begin()->time);
					return;
				}	
				
				_weak_stream.erase(_weak_stream.begin());
			}

			clean_index();
		}

		hl::json::shared_value mk_frame_info(bool bover, bool bhide, asyn_read_mid *arm)
		{
			if (bover || bhide)
			{
				hl::json::document doc;
				if (bover)
					doc.AddMember("over", true, doc.GetAllocator());
				if (bhide)
				{
					doc.AddMember("bHide", true, doc.GetAllocator());

					//BOOST_ASSERT(arm->weak_stream_itor != _weak_stream.end());
					hl::shared_buffer sb = arm->weak_stream_itor->wb;
					if(sb.data())
					{
						RSFrameHead *h = (RSFrameHead*)sb.data();
						doc.AddMember("pts", (uint64_t)h->Pts, doc.GetAllocator());
						doc.AddMember("time", (uint64_t)h->Time, doc.GetAllocator());
					}
				}
					
				return doc;
			}

			return hl::json::null_value();

		}

		void read_nolock(const asyn_read_callback& cb, asyn_read_mid *arm)
		{
			clean();
			if (_weak_stream.empty())
			{
				add_callback(arm->reader, std::bind(&stream_base::read_nolock, this, cb, arm));
				return;
			}

			if (arm->wait_next_frame)
			{
				arm->wait_next_frame = false;
				add_callback(arm->reader, std::bind(&stream_base::read_nolock, this, cb, arm));
				return;
			}

			hl::weak_buffer wb;
			se_weak_frame se_wb;
			attach_weak_frame m_wb;

			bool bover = false;
			bool bhide = false;

			for (;;)
			{
				// locate
				bool is_Iframe = false;
				if (arm->is_get_index_time && !arm->need_locate)
				{
					is_Iframe = true;
					arm->is_get_index_time = false;

					if (arm->frame_id < _weak_stream.begin()->frame_id) // over
					{
						arm->need_locate = true;
						arm->is_over = true;

						NB_PRINT("get_index_time is over");
						continue;
					}
				}

				if (arm->need_locate)
				{
					if (arm->is_over)
						bover = true;

					arm->is_frist = false;
					arm->weak_stream_itor = _weak_stream.end();
					boost::tribool tri = locate(arm, wb, se_wb, m_wb);
					if (tri) // get iv ok
					{
						arm->frame_id = arm->weak_stream_itor->frame_id - 1;
						arm->need_locate = false;
						arm->is_frist = true;
						bhide = true;
						break;
					}
					else if (!tri) // NULL
					{
						add_callback(arm->reader, std::bind(&stream_base::read_nolock, this, cb, arm));
						return;
					}
					else // no iv
					{
						is_Iframe = true;
						arm->frame_id = arm->weak_stream_itor->frame_id;
						arm->need_locate = false;
					}
				}

				if (!is_Iframe)
				{
					if (arm->frame_id + 1 < _weak_stream.begin()->frame_id) // over
					{
						arm->need_locate = true;
						arm->is_over = true;
						arm->is_frist = false;
						continue;
					}
					else if (arm->frame_id + 1 == _weak_stream.begin()->frame_id)
					{
						arm->weak_stream_itor = _weak_stream.begin();
						arm->is_frist = false;
					}
					else if (arm->frame_id == (--_weak_stream.end())->frame_id) // no data
					{
						arm->is_frist = false;
						add_callback(arm->reader, std::bind(&stream_base::read_nolock, this, cb, arm));
						return;
					}
					else
					{
						if (arm->is_frist)
						{
							arm->is_frist = false;
						}
						else
							arm->weak_stream_itor++;
					}
					
					//arm->frame_id++;
					arm->frame_id = arm->weak_stream_itor->frame_id;
				}

				arm->cur_posit = arm->weak_stream_itor->time;
				wb = arm->weak_stream_itor->wb;
				se_wb = arm->weak_stream_itor->se_wb;
				m_wb = arm->weak_stream_itor->m_wb;
				//arm->weak_stream_itor++;
				break;
			}

			{
				hl::shared_buffer sb = wb;
				if (sb.data())
				{
					RSFrameHead* head = (RSFrameHead*)sb.data();
					if (arm->un_need_ftypes.find(head->FrameType) != arm->un_need_ftypes.end())
					{
						add_callback(arm->reader, std::bind(&stream_base::read_nolock, this, cb, arm));
						return;
					}
				}
			}

			boost::shared_ptr<void> count((void*)NULL, std::bind(&do_nothing, arm->count), boost::fast_pool_allocator<void>());
			weak_buffer wwb(count, mk_frame_info(bover, bhide, arm), wb, se_wb, m_wb, arm->cur_posit);
			arm->is_callback = true;
			arm->ios.post(std::bind(cb, wwb));
			arm->is_reading = false;
			arm->is_callback = false;
			arm->is_over = false;
		}

	public:
		stream_info si;
		bool _last_encode_type;
		hl::json::shared_value _sv;

		stream_base()
		{
			_one_stream_only_one_write_thanks = false;
			si.base_time_point = _last_write_time_point = std::chrono::steady_clock::now();

			_last_encode_type = true;
		}

		virtual ~stream_base() {}

		boost::shared_ptr<sync_write_mid> create_writer(const hl::json::shared_value& sv)
		{
			if (is_stop())
			{
				return boost::shared_ptr<sync_write_mid>();
			}

			hl::mutex::scoped_lock lock(_m);
			BOOST_ASSERT(!_one_stream_only_one_write_thanks);
			if (_one_stream_only_one_write_thanks)
			{
				NB_PRINT("_one_stream_only_one_write_thanks\n");
			}

			_sv = sv;
			_one_stream_only_one_write_thanks = true;
			return boost::make_shared<sync_write_mid>(shared_from_this());
		}
		
		boost::shared_ptr<asyn_read_mid> create_reader(
			boost::asio::io_service& ios, 
			const std::string &id, 
			bool need_locat, 
			unsigned int time, 
			bool is_old, 
			unsigned long long index_time,
			bool it_next,
			const std::initializer_list<char>& un_need_types)
		{
			if (is_stop())
			{
				return boost::shared_ptr<asyn_read_mid>();
			}

			hl::mutex::scoped_lock lock(_m);
			boost::shared_ptr<asyn_read_mid> arm(new asyn_read_mid(ios, shared_from_this()), std::bind(&stream_base::do_release, this, std::placeholders::_1, id));
			arm->reader = id;
			arm->time = time;
			arm->is_old = is_old;
			arm->index_time = index_time;
			arm->frame_id = 0; 
			arm->is_frist = false;
			arm->need_locate = need_locat;
			arm->it_next = it_next;
			arm->un_need_ftypes = un_need_types;
			set_read_cfg(arm);

			BOOST_ASSERT(si.read_info.find(id) == si.read_info.end());
			si.read_info.insert(std::make_pair(id,arm)); 
			return arm;
		}

		bool is_true_encode_type(unsigned char type)
		{
			if (type == RSVideoEncodeMPEG4 || type == RSVideoEncodeMJPEG || 
				type == RSVideoEncodeJPEG || type == RSVideoEncodeMP4)
				return false;

			return true;
		}

		void filde_mjpeg(const RSFrameHead *rsfh, size_t size, bool& is_cb, bool& cb_value, bool& is_write)
		{
			if (size < sizeof(RSFrameHead))
			{
				NB_PRINT("first data size < %zu\n", sizeof(RSFrameHead));
				is_cb = false;
				is_write = true;
				return;
			}
				
			if (_last_encode_type && is_true_encode_type(rsfh->EncodeType))
			{
				is_cb = false;
				is_write = true;
				return;
			}
			
			if (_last_encode_type && !is_true_encode_type(rsfh->EncodeType))
			{
				_last_encode_type = false;

				is_cb = true;
				cb_value = false;
				is_write = false;
				return;
			}

			if (!_last_encode_type && is_true_encode_type(rsfh->EncodeType))
			{
				_last_encode_type = true;
				is_cb = true;
				cb_value = true;
				is_write = true;
				return;
			}
			
			if (!_last_encode_type && !is_true_encode_type(rsfh->EncodeType))
			{
				is_cb = false;
				is_write = false;

				return;
			}
		}
 
		void write(const hl::buffer_view* bv, size_t size,
			const hl::buffer_view* secure_bv, size_t secure_size,
			const hl::buffer_view* m_bv, size_t m_size)
		{
			if (is_stop())
				return;

			//BOOST_ASSERT(bv);

			if (extern_info_instance().fail_encode_cb)
			{
				bool is_cb, cb_value, is_write = false;
				filde_mjpeg((RSFrameHead*)(bv->data()), bv->size(), is_cb, cb_value, is_write);

				if (is_cb)
					extern_info_instance().fail_encode_cb(_sv, cb_value);

				if (!is_write)
					return;
			}
			
			boost::shared_ptr<void> sp = alloc_and_copy(
				bv, size, 
				secure_bv, secure_size, 
				m_bv, m_size);

			if (!sp)
				return;

			hl::shared_buffer sb(sp, size);

			se_weak_frame se_sb;
			if (secure_bv && secure_size)
			{
				se_sb = se_shared_frame(sp, (char*)sp.get() + size, secure_size);
			}

			attach_weak_frame m_sb;
			if (m_bv && m_size)
			{
				m_sb = se_shared_frame(sp, (char*)sp.get() + size + secure_size, m_size);
			}

			hl::mutex::scoped_lock lock(_m);
			clean();
			si.write_tick_time = _tc.correct(_last_write_time_point);
			si.fream_id++;

			_weak_stream.emplace_back(si.write_tick_time, si.fream_id, sb, se_sb, m_sb);
			set_stream_index(si.write_tick_time, sb, se_sb, --_weak_stream.end());
			do_callback();
		}

		void read(const asyn_read_callback& cb, asyn_read_mid *arm)
		{
			if (is_stop())
				return;

			hl::mutex::scoped_lock lock(_m);
			if (arm->is_reading)
			{
				NB_PRINT("%s call read again before first callback invoked\n", arm->reader.c_str());
				return;
			}
			
			BOOST_ASSERT(arm->is_reading == false);
			arm->is_reading = true;
			arm->read_tick_time = std::chrono::duration_cast<std::chrono::microseconds>
				(std::chrono::steady_clock::now() - si.base_time_point).count();
			/*if(arm->read_tick_time < arm->time)
				NB_PRINT("%s = time %s = befine_time Not enough time ahead\n",arm->time,arm->read_tick_time);*/

			read_nolock(cb, arm);
		}

		weak_buffer read_latest_frame(const asyn_read_mid& arm, std::initializer_list<int> types)
		{
			if (is_stop())
				return weak_buffer();

			hl::mutex::scoped_lock lock(_m);
			if (_weak_stream.empty())
				return weak_buffer();

			if (types.size() == 0)
			return weak_buffer(arm.count, rapidjson::Document(), _weak_stream.back().wb, _weak_stream.back().se_wb, _weak_stream.back().m_wb, _weak_stream.back().time);

			for (auto iter = _weak_stream.rbegin(); iter != _weak_stream.rend(); ++iter)
			{
				hl::shared_buffer sb(iter->wb);
				if (sb.data())
				{
					RSFrameHead* pHd = (RSFrameHead*)sb.data();
					if (std::find(types.begin(), types.end(), pHd->FrameType) != types.end())
						return weak_buffer(arm.count, rapidjson::Document(), iter->wb, iter->se_wb, _weak_stream.back().m_wb, iter->time);
				}
			}

			return weak_buffer();
		}

		boost::tuple<hl::shared_buffer, hl::shared_buffer> get_encode_info()
		{
			if (is_stop())
				return boost::tuple<hl::shared_buffer, hl::shared_buffer>();

			hl::mutex::scoped_lock lock(_m);
			return av_get_encode_info();
		}

		void capture(const std::string& reader, boost::container::vector<weak_buffer>& v)
		{
			if (is_stop())
				return;

			hl::mutex::scoped_lock lock(_m);
			clean();
			av_capture(reader, v);
		}

		void get_stream_info(rapidjson::Document& doc, rapidjson::Value& obj)
		{
			if (is_stop())
				return;

			hl::mutex::scoped_lock lock(_m);

			unsigned long long time = std::chrono::duration_cast<std::chrono::microseconds>
				(std::chrono::steady_clock::now() - si.base_time_point).count();

			obj.AddMember("now_tick_time", (uint64_t)time, doc.GetAllocator());
			obj.AddMember("write_tick_time", (uint64_t)si.write_tick_time, doc.GetAllocator());
			obj.AddMember("last_I_tick_time", (uint64_t)si.last_I_tick_time, doc.GetAllocator());

			for (BOOST_AUTO(read_it, si.read_info.begin()); read_it != si.read_info.end(); read_it++)
			{
				rapidjson::Value object(rapidjson::kObjectType);
				boost::shared_ptr<asyn_read_mid> arm = read_it->second.lock();
				if (!arm)
					continue;

				object.AddMember("is_reading", arm->is_reading, doc.GetAllocator());
				object.AddMember("is_callback", arm->is_callback, doc.GetAllocator());
				object.AddMember("read_tick_time", (uint64_t)arm->read_tick_time, doc.GetAllocator());
				obj.AddMember(rapidjson::StringRef(arm->reader), object, doc.GetAllocator());
			}
		}
	};

	void init_callback(const fail_encode_cb_t& fail_encode_cb)
	{
		extern_info_instance().fail_encode_cb = fail_encode_cb;
	}

	void stop_stream_base()
	{
		is_stop() = true;
	}

}
