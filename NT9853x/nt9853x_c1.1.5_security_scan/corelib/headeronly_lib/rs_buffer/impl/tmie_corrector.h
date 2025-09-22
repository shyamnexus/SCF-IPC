#pragma once

#include <boost/chrono/system_clocks.hpp>
#include <boost/chrono/time_point.hpp>

#include "dbg.h"

namespace rs_buffer
{

#if 0
	class time_corrector
	{
#define MAX_DUR_FRAME_UTIME		(3 * 1000 * 1000) 
	public:
		time_corrector()
		{
			_tick_time = -1;
		}

		unsigned long long correct(unsigned long long src_time)
		{
			if (_tick_time == -1)
			{
				_tick_time = 0;
				_last_write_time = std::chrono::steady_clock::now();
				_last_src = src_time;
			}
			else
			{
				// src_time ����3s, tick time ʹ�� last_write_time �� now write_time ��ʱ����
				if (src_time <= _last_src || (src_time - _last_src) > MAX_DUR_FRAME_UTIME)
				{
					//NB_PRINT("!!!!!!!!!!!!!!!!!!!!!!reparation pts time!!!!!!!!!!!!!!!!!!!!!\n");
					std::chrono::microseconds duration_us =
						std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - _last_write_time);

					_tick_time += duration_us.count();
				}
				else // src_time С��3s, tick time ʹ�� _last_pts_time �� now pts ��ʱ����
				{
					_tick_time += src_time - _last_src;
				}
			}

			_last_write_time = std::chrono::steady_clock::now();
			_last_src = src_time;
			return _tick_time;
		}

	private:
		unsigned long long _last_src;  // us
		long long _tick_time; // us
		std::chrono::steady_clock::time_point _last_write_time; // us
	};
#endif

	class time_corrector
	{
		long long _tick_time; // us
		std::chrono::steady_clock::time_point _last_write_time; // us

	public:
		time_corrector()
		{
			_tick_time = -1;
		}

		~time_corrector()
		{

		}

		unsigned long long correct(std::chrono::steady_clock::time_point &tp)
		{
			tp = std::chrono::steady_clock::now();
			if (_tick_time == -1)
			{
				_tick_time = 0;
			}
			else
			{
				std::chrono::microseconds duration_us = std::chrono::duration_cast<std::chrono::microseconds>(tp - _last_write_time);

				BOOST_ASSERT(duration_us.count() >= 0);
				_tick_time += duration_us.count();
			}

			_last_write_time = tp;
			return _tick_time;
		}
	};
}