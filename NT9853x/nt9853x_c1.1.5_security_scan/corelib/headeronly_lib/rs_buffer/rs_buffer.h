#pragma once


#include <hl/version_check/lib.h>
#include <hl/smart_buffer.h>
#include <hl/json.h>
#include <hl/strand.h>

#include <boost/container/vector.hpp>
#include <boost/asio/io_service.hpp>
#include <boost/tuple/tuple.hpp>
#include <boost/function.hpp>
#include <boost/noncopyable.hpp>
#include <functional>
#include <vector>
#include <rs_common/RSFrame.h>

#define HL_RS_BUFFER_VERSION \
	HL_VERSION_CHECK_JOIN(rs_buffer_, 6)

HL_VERSION_CHECK_LIB(HL_RS_BUFFER_VERSION)

namespace rs_buffer
{
	struct se_shared_frame
	{
		boost::shared_ptr<void> s;
		void* data{};
		size_t size{};

		se_shared_frame() = default;

		se_shared_frame(const boost::shared_ptr<void>& s, void* data, size_t size) 
			: s(s), data(data), size(size)
		{

		}
	};

	struct se_weak_frame
	{
		boost::weak_ptr<void> s;
		void* data{};
		size_t size{};

		se_weak_frame() = default;

		se_weak_frame(const boost::weak_ptr<void>& s, void* data, size_t size)
			: s(s), data(data), size(size)
		{

		}

		se_weak_frame(const se_shared_frame& sb)
			: s(sb.s), data(sb.data), size(sb.size)
		{

		}

		operator se_shared_frame() const
		{
			return se_shared_frame(s.lock(), data, size);
		}

		void operator=(const se_shared_frame& sb)
		{
			data = sb.data;
			s = sb.s;
			size = sb.size;
		}
	};

	using attach_weak_frame = se_weak_frame ;
	using attach_shared_frame = se_shared_frame;
   	class shared_buffer
	{
		friend class weak_buffer;
		boost::shared_ptr<void> count;
		hl::shared_buffer sb;
		se_shared_frame se_sb;
		attach_shared_frame m_sb;

	public:
		hl::json::shared_value frame_info;
		unsigned long long index_time;

		shared_buffer():index_time(0)
		{

		}

		shared_buffer(
			const boost::shared_ptr<void>& count, 
			const hl::json::shared_value& sv, 
			const hl::weak_buffer& wb, 
			const se_shared_frame& se_wb, 
			const attach_weak_frame& m_wb,
			unsigned long long index_time
		)
			:count(count), 
			sb(wb), 
			se_sb(se_wb), 
			m_sb(m_wb),
			frame_info(sv), 
			index_time(index_time) {}

		~shared_buffer()
		{

		}

		const void *data() const
		{
			return sb.data();
		}

		size_t size() const
		{
			return sb.size();
		}

		const void* se_data() const
		{
			return se_sb.data;
		}
		size_t se_size() const
		{
			return se_sb.size;
		}

		const void* m_data() const
		{
			return m_sb.data;
		}
		size_t m_size() const
		{
			return m_sb.size;
		}
	};

	class weak_buffer
	{
		boost::shared_ptr<void> count;
		hl::weak_buffer wb;
		se_weak_frame se_wb;
		attach_weak_frame m_wb;

	public:
		hl::json::shared_value frame_info;
		unsigned long long index_time;

		weak_buffer():index_time(0)
		{

		}
		weak_buffer(
			const boost::shared_ptr<void>& spt, 
			const hl::json::shared_value& sv, 
			const hl::weak_buffer& wb, 
			const se_shared_frame& se_wb, 
			const attach_weak_frame& m_wb,
			unsigned long long index_time
		)
			:count(spt), 
			wb(wb), 
			se_wb(se_wb), 
			m_wb(m_wb),
			frame_info(sv), 
			index_time(index_time) {}

		weak_buffer(const shared_buffer& sb) 
			: count(sb.count), 
			wb(sb.sb), 
			se_wb(sb.se_sb),
			m_wb(sb.m_sb),
			frame_info(sb.frame_info), 
			index_time(sb.index_time) {}

		operator shared_buffer() const
		{
			return shared_buffer(count, frame_info, wb, se_wb, m_wb, index_time);
		}

		void operator=(const shared_buffer& sb)
		{
			count = sb.count;
			wb = sb.sb;
			frame_info = sb.frame_info;
			index_time = sb.index_time;
			se_wb = sb.se_sb;
			m_wb = sb.m_sb;
		}

		~weak_buffer()
		{

		}
	};

	class sync_write : boost::noncopyable
	{
		boost::shared_ptr<class sync_write_mid> swm;
	public:
		BOOST_DEFAULTED_FUNCTION(sync_write(), {});
		bool start(const hl::json::document& sv);

		void write(const hl::buffer_view* bv, size_t size,
			const hl::buffer_view* secure_bv = NULL, size_t secure_size = 0,
			const hl::buffer_view* m_bv = NULL, size_t m_size = 0);

		~sync_write()
		{

		}
	};

	typedef std::function<void(const weak_buffer&)> asyn_read_callback;
	class asyn_read : boost::noncopyable
	{
		boost::shared_ptr<class asyn_read_mid> arm;
		boost::asio::io_service& ios;
	public:
		asyn_read();
		asyn_read(boost::asio::io_service& ios);
		~asyn_read();

		bool start(const hl::json::document& sv, const std::initializer_list<char>& un_need_types = { RSOFrame });
		void read(const asyn_read_callback& cb);
		weak_buffer read_latest_frame(std::initializer_list<int> types = {});
		
		  
		boost::tuple<hl::shared_buffer, hl::shared_buffer> get_encode_info();
		void stop();
	};

	void capture(const hl::json::document& sv, boost::container::vector<weak_buffer>& v);

	typedef hl::strand::callback<void(const hl::json::shared_value& id, bool is_true)> fail_encode_cb_t;
	void init(size_t max_memory_size, const fail_encode_cb_t& cb);
	void stop();

	void get_buffer_info(hl::json::document& doc);
	void get_streams_info(hl::json::document& doc);
	void get_force_info(hl::json::document& doc);
}

/* write json
{
	"type" : "av",		  
	"id" :				  
	{
		"channel" : 1,
		"type" : 0
	}
}
*/

/* read json
{
	"type" : "av",		  
	"id" :				  
	{
		"channel" : 1,
		"type" : 0
	},
	"info" :			  
	{
		"reader" : "IE_192.168.1.100:80",	  
		"before_time" : 0,					  
		"is_before_iframe" : true			  
		"index_time" : 10086				  
	}
}
*/

/* frame info
{
	"bHide" : true			  
	"over"	: true			  
	"pts"   : 123456		  
	"time"  : 654321		  
}
*/

