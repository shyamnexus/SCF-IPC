#pragma once

#include <hl/smart_buffer.h>
#include <hl/mutex.h>

#include <rapidjson/document.h>
#include <boost/make_shared.hpp>
#include <string>
#include <vector>
#include <map>

#include "stream_base.h"
#include "av_stream.h"
#include "dualtalk_stream.h"

namespace rs_buffer
{
	struct stream_manager
	{
	private:
		hl::mutex _m;
		std::map<std::string, boost::weak_ptr<stream_base> > streams;
		bool _is_stop{};

		void delete_stream(stream_base* p, const std::string& s)
		{
			hl::mutex::scoped_lock lock(_m);
			streams.erase(s);
			delete p;
		}

		boost::shared_ptr<stream_base> find(const std::string& s)
		{
			BOOST_AUTO(it, streams.find(s));
			if (it != streams.end())
				return it->second.lock();

			return boost::shared_ptr<stream_base>();
		}

		boost::shared_ptr<stream_base> create(const std::string& id)
		{
			boost::shared_ptr<stream_base> sb;
			if (id.find("av") == 0)
				sb = boost::shared_ptr<av_stream>(new av_stream, std::bind(&stream_manager::delete_stream, this, std::placeholders::_1, id));
			else if (id.find("dualtalk") == 0)
				sb = boost::shared_ptr<dualtalk_stream>(new dualtalk_stream, std::bind(&stream_manager::delete_stream, this, std::placeholders::_1, id));
			else
				return boost::shared_ptr<stream_base>();

			streams.insert(std::make_pair(id, sb));
			return sb;
		}

	public:
		BOOST_DEFAULTED_FUNCTION(stream_manager(), {});

		boost::shared_ptr<stream_base> get_stream(const std::string& id)
		{
			hl::mutex::scoped_lock lock(_m);

			if (_is_stop)
				return boost::shared_ptr<stream_base>();

			boost::shared_ptr<stream_base> sb = find(id); 
			if (!sb)
				sb = create(id);

			return sb;
		}

		void get_streams_state(hl::json::document& doc)
		{
			hl::mutex::scoped_lock lock(_m);
			
			if (_is_stop)
				return;

			for (BOOST_AUTO(it, streams.begin()); it != streams.end(); it++)
			{
				rapidjson::Value stream_obj(rapidjson::kObjectType);
				boost::shared_ptr<stream_base> sb = it->second.lock();
				sb->get_stream_info(doc, stream_obj);
				doc.AddMember(rapidjson::StringRef(it->first), stream_obj, doc.GetAllocator());
			}
		}

		void stop()
		{
			hl::mutex::scoped_lock lock(_m);
			_is_stop = true;
		}

		static stream_manager& instance()
		{
			return hl::singleton<stream_manager>::instance();
		}
	};
}
