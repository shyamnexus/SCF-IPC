#pragma once



#include <boost/typeof/typeof.hpp>
#include <boost/lexical_cast.hpp>

#include "rs_buffer_mid.h"
#include "stream_maneger.h"
#include "stream_base.h"

namespace rs_buffer
{
	std::string parse(const hl::json::document& doc, hl::json::shared_value* sv = NULL)
	{
		std::string s;

		BOOST_AUTO(it_type, doc.FindMember("type"));
		//BOOST_ASSERT(it_type != doc.MemberEnd() && it_type->value.IsString());

		s.append(it_type->value.GetString());

		BOOST_AUTO(it_id, doc.FindMember("id"));
		if (sv)
			*sv = it_id->value;
		
		//BOOST_ASSERT(it_id != doc.MemberEnd() && it_id->value.IsObject());

		for (BOOST_AUTO(itr, it_id->value.MemberBegin()); itr != it_id->value.MemberEnd(); ++itr)
		{
			if (itr->value.IsString())
			{
				s.append("_").append(boost::lexical_cast<std::string>(itr->value.GetString()));
			}
			else if (itr->value.IsInt())
			{
				s.append("_").append(boost::lexical_cast<std::string>(itr->value.GetInt()));
			}
			else
			{
				BOOST_ASSERT(false);
			}
		}

		return s;	
	}

	boost::shared_ptr<sync_write_mid> sync_write_mid::create_writer(const hl::json::document& doc)
	{
		hl::json::shared_value sv;
		 boost::shared_ptr<stream_base> sb = stream_manager::instance().get_stream(parse(doc, &sv));
		 if (!sb)
			 return boost::shared_ptr<sync_write_mid>();

		 return	sb->create_writer(sv);
	}

	sync_write_mid::sync_write_mid(const boost::shared_ptr<stream_base>& sb)
	{
		_handle = sb;
	}

	void sync_write_mid::write(const hl::buffer_view* bv, size_t size,
		const hl::buffer_view* secure_bv, size_t secure_size,
		const hl::buffer_view* m_bv, size_t m_size)
	{
		_handle->write(bv, size, secure_bv, secure_size, m_bv, m_size);
	}

	boost::shared_ptr<asyn_read_mid> asyn_read_mid::create_read(boost::asio::io_service& ios, const hl::json::document& doc, const std::initializer_list<char>& un_need_types)
	{
		boost::shared_ptr<stream_base> sb = stream_manager::instance().get_stream(parse(doc));
		if (!sb)
			return boost::shared_ptr<asyn_read_mid>();

		BOOST_AUTO(it_info, doc.FindMember("info"));
		//BOOST_ASSERT(it_info != doc.MemberEnd() && it_info->value.IsObject());


		BOOST_AUTO(it_reader, it_info->value.FindMember("reader"));
		//BOOST_ASSERT(it_reader != doc.MemberEnd() && it_reader->value.IsString());
		//BOOST_ASSERT(strcmp(it_reader->value.GetString(), "") != 0);

		bool need_locat = true;
		bool it_next = false;
		unsigned long long index_time = 0;
		unsigned int before_time = 0;
		bool is_before_iframe = true;

		BOOST_AUTO(it_index_time, it_info->value.FindMember("index_time"));
		if (it_index_time != it_info->value.MemberEnd())
		{
			index_time = it_index_time->value.GetUint64();
			need_locat = false;

			auto it_next_it = it_info->value.FindMember("it_next");
			if (it_next_it != it_info->value.MemberEnd() && it_next_it->value.IsBool())
			{
				it_next = it_next_it->value.GetBool();
			}

			printf("[rs_buffer]<%s>(%d) index_time: %llu, it_next: %d\n", __FUNCTION__, __LINE__, index_time, it_next);
		}
		else
		{
			BOOST_AUTO(it_before_time, it_info->value.FindMember("before_time"));
			if (it_before_time != it_info->value.MemberEnd() && it_before_time->value.IsInt())
				before_time = it_before_time->value.GetInt();

			BOOST_AUTO(it_is_before_iframe, it_info->value.FindMember("is_before_iframe"));
			if (it_is_before_iframe != it_info->value.MemberEnd() && it_is_before_iframe->value.IsBool())
				is_before_iframe = it_is_before_iframe->value.GetBool();

			need_locat = true;
		}

		return sb->create_reader(ios, it_reader->value.GetString(), need_locat, before_time, is_before_iframe, index_time, it_next, un_need_types);
	}

	asyn_read_mid::asyn_read_mid(boost::asio::io_service &ios, const boost::shared_ptr<struct stream_base>& sb) : ios(ios)
	{
		_handle = sb;
		time = 0;
		is_old = false;
		is_reading = false;
		is_callback = false;
		is_over = false;
		index_time = 0;
		is_get_index_time = false;
		read_tick_time = 0;
		//reader = NULL;
		need_locate = false;
		cur_posit = 0;
		//count = boost::make_shared<char>(0);
	}

	void asyn_read_mid::read(const asyn_read_callback& cb)
	{
		_handle->read(cb, this);
	}

	weak_buffer asyn_read_mid::read_latest_frame(std::initializer_list<int> types)
	{
		return _handle->read_latest_frame(*this, types);
	}

	boost::tuple<hl::shared_buffer, hl::shared_buffer> asyn_read_mid::get_encode_info()
	{
		return _handle->get_encode_info();
	}
}
