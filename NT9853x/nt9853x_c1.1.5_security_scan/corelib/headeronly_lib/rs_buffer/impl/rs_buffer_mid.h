#pragma once


#include <hl/smart_buffer.h>
#include <hl/json.h>
#include <boost/container/list.hpp>

#include <boost/enable_shared_from_this.hpp>
#include <boost/container/list.hpp>
#include <boost/pool/pool_alloc.hpp>
#include <boost/function.hpp>
#include <functional>
#include <set>
#include <rs_buffer/rs_buffer.h>

namespace rs_buffer
{
	struct weak_stream_node
	{
		unsigned long long time;
		unsigned long long frame_id;
		hl::weak_buffer wb;
		se_weak_frame se_wb;
		attach_weak_frame m_wb;

		weak_stream_node(
			unsigned long long time, unsigned long long frame_id, 
			const hl::weak_buffer& wb, 
			const se_weak_frame& se_wb,
			const attach_weak_frame& m_wb)
			: time(time), frame_id(frame_id),
			wb(wb), 
			se_wb(se_wb),
			m_wb(m_wb)
		{
		}

		~weak_stream_node()
		{
			frame_id = 0;
		}
	};

	typedef boost::container::list<weak_stream_node, boost::fast_pool_allocator<weak_stream_node> >::iterator weak_stream_list_it;

	struct weak_stream_index_node
	{
		unsigned long long time;
		hl::shared_buffer sb;
		se_shared_frame se_sb;
		attach_weak_frame m_wb;
		weak_stream_list_it it;

		weak_stream_index_node(
			unsigned long long time, 
			const hl::shared_buffer& sb, 
			const se_shared_frame& se_sb, 
			const attach_weak_frame& m_wb,
			const weak_stream_list_it& it)
			: time(time), 
			sb(sb), 
			se_sb(se_sb), 
			m_wb(m_wb),
			it(it) {}

		~weak_stream_index_node()
		{

		}
	};

	class sync_write_mid
	{
		boost::shared_ptr<struct stream_base> _handle;
	public:
		static boost::shared_ptr<sync_write_mid> create_writer(const hl::json::document& sv);
		sync_write_mid(const boost::shared_ptr<stream_base>& sb);

		~sync_write_mid()
		{

		}

		void write(const hl::buffer_view* bv, size_t size,
			const hl::buffer_view* secure_bv = NULL, size_t secure_size = 0,
			const hl::buffer_view* m_bv = NULL, size_t m_size = 0);
	};
	
	class asyn_read_mid : public boost::enable_shared_from_this<asyn_read_mid>
	{
		boost::shared_ptr<struct stream_base> _handle;
	public:
		unsigned int time;
		bool is_old;
		bool is_reading;
		bool is_callback;
		bool is_over;
		bool is_frist;
		unsigned long long index_time;
		bool it_next;
		bool wait_next_frame = false;
		bool is_get_index_time;
		unsigned long long read_tick_time;
		unsigned long long frame_id;
		std::string reader;
		bool need_locate;
		weak_stream_list_it weak_stream_itor;
		unsigned long long cur_posit;
		boost::asio::io_service &ios;
		boost::shared_ptr<char> count;
		std::set<char> un_need_ftypes;

		static boost::shared_ptr<asyn_read_mid> create_read(boost::asio::io_service& ios, const hl::json::document& doc, const std::initializer_list<char>& un_need_types);
		asyn_read_mid(boost::asio::io_service &ios, const boost::shared_ptr<struct stream_base>& sb);
		void read(const asyn_read_callback& cb);
		weak_buffer read_latest_frame(std::initializer_list<int> types);
		boost::tuple<hl::shared_buffer, hl::shared_buffer> get_encode_info();
	};
}
