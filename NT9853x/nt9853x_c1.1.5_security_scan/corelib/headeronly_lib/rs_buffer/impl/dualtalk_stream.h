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
	class dualtalk_stream : public stream_base
	{
		void set_read_cfg(const boost::shared_ptr<asyn_read_mid>& arm)
		{
			if (_weak_stream.empty())
				arm->cur_posit = 0;
			else
				arm->cur_posit = _weak_stream.back().time;

			force_shared_manager::instance().set(arm->reader, arm->count);
		}

		boost::tribool locate(asyn_read_mid *arm, hl::weak_buffer& sb, se_weak_frame& se_sb, attach_weak_frame& m_wb)
		{
			(void)sb;
			(void)se_sb;
			(void)m_wb;

			for (BOOST_AUTO(it, _weak_stream.begin()); it != _weak_stream.end(); ++it)
				if (it->time >= arm->cur_posit)
				{
					arm->cur_posit = it->time;
					arm->weak_stream_itor = it;
					return boost::indeterminate;
				}
					

			return false;
		}
	};
}