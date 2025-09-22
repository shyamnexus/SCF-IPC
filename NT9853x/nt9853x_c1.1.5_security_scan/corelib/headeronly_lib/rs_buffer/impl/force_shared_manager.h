#pragma once


#include <hl/json.h>

#include <boost/weak_ptr.hpp>
#include <boost/pool/pool_alloc.hpp>


#include <vector>

namespace rs_buffer
{
	struct streams_count
	{
		std::string reader;
		boost::weak_ptr<char> wpt;

		streams_count(const std::string& s, const boost::weak_ptr<char>& w) : reader(s), wpt(w)
		{

		}

		~streams_count()
		{

		}
	};

	class force_shared_manager
	{
		hl::mutex _m;
		boost::container::vector<streams_count> _infos;

		void remove(void*, const std::string &reader)
		{
			hl::mutex::scoped_lock lock(_m);
			for (unsigned int i = 0; i < _infos.size(); i++)
			{
				if (_infos.at(i).reader == reader)
				{
					_infos.at(i).reader.clear();
					return;
				}
			}
		}

	public:
		force_shared_manager()
		{
			_infos.reserve(128);
		}

		~force_shared_manager()
		{

		}

		void set(const std::string& reader, boost::shared_ptr<char>& spt)
		{
			hl::mutex::scoped_lock lock(_m);
			boost::shared_ptr<char> tmp((char*)NULL, std::bind(&force_shared_manager::remove, this, std::placeholders::_1, reader), boost::fast_pool_allocator<void>());
			spt = tmp;

			for (unsigned int i = 0; i < _infos.size(); i++)
			{
				if (_infos.at(i).reader.empty())
				{
					_infos.at(i).reader = reader;
					_infos.at(i).wpt = spt;
					return;
				}
			}

			_infos.emplace_back(reader, spt);
		}

		void get_force_count(hl::json::document& doc)
		{
			hl::mutex::scoped_lock lock(_m);

			rapidjson::Value array(rapidjson::kArrayType);
			for (unsigned int i = 0; i < _infos.size(); i++)
			{
				if (_infos.at(i).reader.empty())
					continue;

				rapidjson::Value object(rapidjson::kObjectType);
				object.AddMember(rapidjson::StringRef(_infos.at(i).reader.c_str()), (uint64_t)_infos.at(i).wpt.use_count(), doc.GetAllocator());
				array.PushBack(object, doc.GetAllocator());
			}

			doc.AddMember("readers", array, doc.GetAllocator());
		}
		
		static force_shared_manager& instance()
		{
			return hl::singleton<force_shared_manager>::instance();
		}
	};
}
