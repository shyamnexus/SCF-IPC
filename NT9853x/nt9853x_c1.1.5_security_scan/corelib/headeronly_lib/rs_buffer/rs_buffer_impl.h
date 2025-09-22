

#include <hl/version_check/lib_impl.h>
#include <hl/net_driver.h>
#include <hl/json.h>

#include <boost/typeof/typeof.hpp>
//#include <openssl/rand.h>

#include <rs_buffer/rs_buffer.h>
#include "impl/rs_buffer_mid_impl.h"
#include "impl/rs_buffer_mid.h"
#include "impl/stream_maneger.h"
#include "impl/allocator.h"
#include "impl/stream_base.h"

HL_VERSION_CHECK_LIB_IMPL(HL_RS_BUFFER_VERSION)

namespace rs_buffer
{
	void init(size_t size, const fail_encode_cb_t& fail_encode_cb)
	{
		allocator::instance().init(size);
		init_callback(fail_encode_cb);
	}

	void stop()
	{
		stop_stream_base();
		stream_manager::instance().stop();
		allocator::instance().stop();
	}

	void get_buffer_info(hl::json::document& doc)
	{
		buffer_state bs;
		allocator::instance().get_buffer_state(bs);
		doc.AddMember("total_size", (uint64_t)bs.total_size, doc.GetAllocator())
			.AddMember("cur_use_size", (uint64_t)bs.cur_use_size, doc.GetAllocator())
			.AddMember("cur_force_size", (uint64_t)bs.cur_force_size, doc.GetAllocator())
			.AddMember("min_use_size", (uint64_t)bs.min_use_size, doc.GetAllocator())
			.AddMember("less_limit_count", (uint64_t)bs.less_limit_count, doc.GetAllocator());
	}

	void get_streams_info(hl::json::document& doc)
	{
		stream_manager::instance().get_streams_state(doc);
	}

	void get_force_info(hl::json::document& doc)
	{
		force_shared_manager::instance().get_force_count(doc);
	}

	asyn_read::asyn_read(boost::asio::io_service& ios) : ios(ios)
	{

	}

	struct _rs_buffer_pthread;
	typedef ho::net_service2<_rs_buffer_pthread> rs_buffer_pthread;
	asyn_read::asyn_read() : ios(rs_buffer_pthread::get_io_service())
	{

	}

	asyn_read::~asyn_read()
	{
		arm.reset();
	}

	bool asyn_read::start(const hl::json::document& doc, const std::initializer_list<char>& un_need_types)
	{
		arm = asyn_read_mid::create_read(ios, doc, un_need_types);
		if (!arm)
			return false;

		return true;
	}

	void asyn_read::read(const asyn_read_callback& cb)
	{
		if (!arm)
		{
			printf("\n\n!!!!!err err err !!!!!!!!!!!!!!!!!!\n\n");

			return;
		}

		arm->read(cb);
	}

	weak_buffer asyn_read::read_latest_frame(std::initializer_list<int> types)
	{
		if (!arm)
		{
			printf("\n\n!!!!!err err err !!!!!!!!!!!!!!!!!!\n\n");

			return weak_buffer();
		}

		return arm->read_latest_frame(types);
	}

	boost::tuple<hl::shared_buffer, hl::shared_buffer> asyn_read::get_encode_info()
	{
		if (!arm)
		{
			printf("\n\n!!!!!err err err !!!!!!!!!!!!!!!!!!\n\n");

			return boost::tuple<hl::shared_buffer, hl::shared_buffer>();
		}

		return arm->get_encode_info();
	}

	void asyn_read::stop()
	{
		arm.reset();
	}

	bool sync_write::start(const hl::json::document& doc)
	{
		swm = sync_write_mid::create_writer(doc);
		if (!swm)
			return false;

		return true;
	}

	void sync_write::write(const hl::buffer_view* bv, size_t size,
		const hl::buffer_view* secure_bv, size_t secure_size,
		const hl::buffer_view* m_bv, size_t m_size)
	{
		swm->write(bv, size, secure_bv, secure_size, m_bv, m_size);
	}

	void capture(const hl::json::document& doc, boost::container::vector<weak_buffer>& v)
	{
		boost::shared_ptr<stream_base> arm = stream_manager::instance().get_stream(parse(doc));
		if (!arm)
			return;

		BOOST_AUTO(it_info, doc.FindMember("info"));
		//BOOST_ASSERT(it_info != doc.MemberEnd() && it_info->value.IsObject());

		BOOST_AUTO(it_reader, it_info->value.FindMember("reader"));
		//BOOST_ASSERT(it_reader != doc.MemberEnd() && it_reader->value.IsString());
		//BOOST_ASSERT(strcmp(it_reader->value.GetString(), "") != 0);

		arm->capture(it_reader->value.GetString(), v);
	}
}
