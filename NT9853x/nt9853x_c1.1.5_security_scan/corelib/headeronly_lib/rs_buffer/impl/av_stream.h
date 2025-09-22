#pragma once


#include <boost/typeof/typeof.hpp>
#include <boost/logic/tribool.hpp>
#include <boost/chrono.hpp>
#include <functional>

#include <rs_buffer/rs_buffer.h>
#include "force_shared_manager.h"
#include "tmie_corrector.h"
#include "stream_base.h"
#include "allocator.h"
#include <rs_common/RSFrame.h>

namespace rs_buffer
{
	typedef boost::container::list<weak_stream_index_node, boost::fast_pool_allocator<weak_stream_index_node> > weak_stream_index_list;
	typedef boost::container::list<weak_stream_index_node, boost::fast_pool_allocator<weak_stream_index_node> >::const_iterator weak_stream_index_list_it;

	inline weak_stream_index_list_it lower_bound(const weak_stream_index_list& l, unsigned long long time)
	{
		BOOST_AUTO(it, l.begin());
		for (; it != l.end(); ++it)
			if (it->time >= time)
				break;

		return it;
	}

	class av_stream : public stream_base
	{
		weak_stream_index_list _iframe_index;
		hl::shared_buffer _last_iframe;
		hl::shared_buffer _last_aframe;
		se_shared_frame _se_last_iframe;
		se_shared_frame _se_last_aframe;
		time_corrector _audio_tc;

		void clean_index(unsigned long long time)
		{
			while (!_iframe_index.empty() && _iframe_index.begin()->time < time) 
			{
				_iframe_index.erase(_iframe_index.begin());
			}
		}

		void clean_index()
		{ 
			_iframe_index.clear();
		}

		void get_index_time(const boost::shared_ptr<asyn_read_mid>& arm)
		{
			arm->cur_posit = 0;
			if (_iframe_index.empty())
			{
				printf("[rs_buffer:%s]<%s>(%d) index_time: %llu\n",arm->reader.c_str(), __FUNCTION__, __LINE__, arm->index_time);
				return;
			}

			if (!arm->need_locate)
			{
				arm->cur_posit = arm->index_time;
				for (arm->weak_stream_itor = _weak_stream.begin(); arm->weak_stream_itor != _weak_stream.end(); arm->weak_stream_itor++)
				{
					if (arm->weak_stream_itor->time >= arm->cur_posit)
					{
						if (arm->cur_posit == arm->weak_stream_itor->time)
						{
							if (arm->it_next)
							{
								arm->frame_id = arm->weak_stream_itor->frame_id;
								if (++arm->weak_stream_itor == _weak_stream.end())
								{
									printf("[rs_buffer:%s]<%s>(%d) no frame,wait\n", arm->reader.c_str(), __FUNCTION__, __LINE__);
									arm->wait_next_frame = true;   
									return;
								}
								else
								{
									hl::shared_buffer sb = arm->weak_stream_itor->wb;
									RSFrameHead* frame = (RSFrameHead*)(sb.data());
									if (!frame)
									{
										printf("[rs_buffer:%s]<%s>(%d) no frame\n", arm->reader.c_str(), __FUNCTION__, __LINE__);
										arm->need_locate = true;
									}
								}
							}
							else
							{
								hl::shared_buffer sb = arm->weak_stream_itor->wb;
								RSFrameHead* frame = (RSFrameHead*)(sb.data());
								if (!frame || frame->FrameType == RSVirIFrame)
								{
									if (!frame)
										printf("[rs_buffer:%s]<%s>(%d) !!!!!!!!!!!!!!!!!\n", arm->reader.c_str(), __FUNCTION__, __LINE__);
									else
										printf("[rs_buffer:%s]<%s>(%d) %c !!!!!!!!!!!!!!!!!\n", arm->reader.c_str(), __FUNCTION__, __LINE__, frame->FrameType);

									arm->need_locate = true;
								}
							}

							arm->frame_id = arm->weak_stream_itor->frame_id;
							if(!arm->need_locate)
								arm->is_get_index_time = true;

							return;
						}	

						arm->need_locate = true;
						printf("[rs_buffer:%s]<%s>(%d) !!!!!!!!!!!!!!!!!\n", arm->reader.c_str(), __FUNCTION__, __LINE__);   
						return;
					}
				}

				if (arm->weak_stream_itor == _weak_stream.end())
				{
					printf("[rs_buffer:%s]<%s>(%d) !!!!!!!!!!!!!!!!!\n", arm->reader.c_str(), __FUNCTION__, __LINE__);
					arm->need_locate = true;

					if (arm->it_next)
					{
						arm->cur_posit = (--(_iframe_index.end()))->time;
					}

					return;
				}

				BOOST_ASSERT(false);
			}

			std::chrono::microseconds duration_us =
				std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - _last_write_time_point);

			unsigned long long real_time = si.write_tick_time + duration_us.count();
			unsigned long long before_time = arm->time * 1000 * 1000; 
			unsigned long long index_time = 0;
			if (real_time > before_time)
				index_time = real_time - before_time;
			else
				index_time = 0;

			BOOST_AUTO(it, rs_buffer::lower_bound(_iframe_index, index_time));
			if (it != _iframe_index.end())
			{
				if (index_time == it->time || !arm->is_old || (arm->is_old && it == _iframe_index.begin()))
					arm->cur_posit = it->time;
				else
					arm->cur_posit = (--it)->time;   
				return;
			}

			if (arm->is_old)
				arm->cur_posit = (--(_iframe_index.end()))->time;
			else
				arm->cur_posit = index_time;

				// printf("[rs_buffer:%s]<%s>(%d) real_time: %llu, cur_posit:%llu\n"
				// 	,arm->reader.c_str(), __FUNCTION__, __LINE__, real_time,arm->cur_posit);

			return;
		}

		boost::tribool locate(asyn_read_mid *arm, hl::weak_buffer& wb, se_weak_frame& se_wb, attach_weak_frame& m_wb)
		{
			BOOST_AUTO(it, rs_buffer::lower_bound(_iframe_index, arm->cur_posit));
			if (it == _iframe_index.end())
				return false; // wait

			arm->cur_posit = it->time;
			arm->weak_stream_itor = it->it;

			if (!it->sb.data())
				return boost::indeterminate; // no i frame

			wb = it->sb;
			se_wb = it->se_sb;
			m_wb = it->m_wb;
			return true;
		}

		void set_stream_index(
			unsigned long long time, 
			const hl::shared_buffer& sb, 
			const se_shared_frame& se_sb,
			const weak_stream_list_it& it)
		{
			RSFrameHead* frame = (RSFrameHead*)(sb.data());

			if (frame->FrameType == RSIFrame || frame->FrameType == RSVirIFrame)
			{
				si.last_I_tick_time = time;

				if (frame->FrameType == RSIFrame)
				{
					_iframe_index.emplace_back(time, hl::shared_buffer(), se_shared_frame(), attach_shared_frame(), it);
					_last_iframe = sb;
					_se_last_iframe = se_sb;
				}
				else
				{
					_iframe_index.emplace_back(time, _last_iframe, _se_last_iframe, attach_shared_frame(), it);
				}
			}

			if (frame->FrameType == RSAFrame)
			{
				_last_aframe = sb;
				_se_last_aframe = se_sb;
			}
		}

		void set_read_cfg(const boost::shared_ptr<asyn_read_mid>& arm)
		{
			get_index_time(arm);
			force_shared_manager::instance().set(arm->reader, arm->count);
		}

		void av_capture(const std::string& reader, boost::container::vector<weak_buffer>& v)
		{
			if (_iframe_index.empty())
				return;

			boost::shared_ptr<char> count;
			force_shared_manager::instance().set(reader, count);
			if (_iframe_index.back().sb.data())
			{
				weak_buffer wb(count, rapidjson::Document(), _iframe_index.back().sb, _iframe_index.back().se_sb, _iframe_index.back().m_wb, _iframe_index.back().time);
				v.emplace_back(wb);
			}

			weak_buffer wb(count, rapidjson::Document(), _iframe_index.back().it->wb, _iframe_index.back().it->se_wb, _iframe_index.back().m_wb, _iframe_index.back().it->time);
			v.emplace_back(wb);
		}

		boost::tuple<hl::shared_buffer, hl::shared_buffer> av_get_encode_info()
		{
			return boost::make_tuple(_last_iframe, _last_aframe);
		}
	};
}
