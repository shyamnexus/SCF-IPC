#pragma once
#include <rs_buffer/rs_buffer.h>
#include <rs_common/RSFrame.h>

#include <rs_common/rfsframe.h>

#include <hl/strand.h>
#include <mp4_download/mp4.h>

namespace download
{
	enum
	{
		_MAX_PTS_DIFF = 1000000,
	};

	struct param
	{
		std::string start_time{};
		std::string end_time{};
		std::vector<unsigned int> record_type_ex;
		std::vector<std::string> rec_type_arr;
		unsigned int channel{};
		unsigned int record_type{};
		unsigned int stream_type{};
		unsigned int disk_event_id{};
		unsigned int record_id{};
		unsigned int download_type{};
	};

	class frame_producer : public hl::strand::cpu, public std::enable_shared_from_this<frame_producer>
	{
		//У��pts
		struct pts_correct
		{
		private:
			unsigned long long pre_pts;
			unsigned long long normal_diff; 


			bool is_corrected;
			long long correct_diff;

		public:
			pts_correct() : pre_pts(0), normal_diff(_MAX_PTS_DIFF), is_corrected(false), correct_diff(0) {}

			void set_init(unsigned long long cur_pts)
			{
				pre_pts = cur_pts;
			}


			unsigned long long get(unsigned long long cur_pts)
			{
				if (is_corrected)
				{
					cur_pts -= correct_diff;
				}

				if (cur_pts - pre_pts > _MAX_PTS_DIFF)
				{
					//std::cout << "pts correct!!!!!\n";
					unsigned long long old_cur = cur_pts;
					cur_pts = pre_pts + normal_diff;
					correct_diff = (long long)(old_cur - cur_pts);
					is_corrected = true;
				}
				normal_diff = cur_pts - pre_pts;
				pre_pts = cur_pts;

				return cur_pts;
			}
		};

		bool _dead;
		bool _frist;
		bool _frist_au;
		bool _frist_frame;

		unsigned long long _pts_au;
		RSFrameHead _recode_rh;
		RfsFrameInterface* _prfs;
		RfsFrameInterface::FrameS _cur_frame;

		pts_correct _video_pts_correct;
		pts_correct _audio_pts_correct;

		hl::strand::callback<void(const RSFrameHead* frame_head, const char* frame_buf)> _callback;

		bool get_frame(RfsFrameInterface::FrameS& cur_frame)
		{
			if (!_prfs)
			{
				std::cout << "function:" << __FUNCTION__ << " LINE:" << __LINE__ << " prfs is null!!\n";
				return false;
			}

			if (_prfs->getFrame(cur_frame) < 0)
			{
				std::cout << "function:" << __FUNCTION__ << " LINE:" << __LINE__ << " getframe data error!!\n";
				return false;
			}

			if ((!cur_frame.pFrameHead) || (!cur_frame.pData))
			{
				std::cout << "function:" << __FUNCTION__ << " LINE:" << __LINE__ << " read end!!\n";
				return false;
			}

			return true;
		}

		void get_frame_handle()
		{
			if (_dead)
				return;

			if (!get_frame(_cur_frame))
			{
				_callback(NULL, NULL);
				return;
			}

			RSFrameHead* phead = (RSFrameHead*)_cur_frame.pFrameHead;
			const char* data = _cur_frame.pData;

			if (_frist_frame)
			{
				if (phead->FrameType != RSIFrame)
				{
					std::cout << "function:" << __FUNCTION__ << " LINE:" << __LINE__ << " frist frame not I!!\n";
					get_frame_handle();
					return;
				}
				else
					_frist_frame = false;
			}

			if (phead->FrameType != RSAFrame)
			{
				if (_frist)
				{
					_frist = false;
					_recode_rh = *(RSFrameHead*)_cur_frame.pFrameHead;
					_video_pts_correct.set_init(_recode_rh.Pts);
				}

				if (_recode_rh.EncodeType != phead->EncodeType) 
				{
					//_callback(NULL, NULL);
					printf("The encoding type has been changed. Please request again, time is %lld\n", phead->Time);
					_recode_rh.EncodeType = phead->EncodeType;
					//return;
				}

				phead->Pts = _video_pts_correct.get(phead->Pts);
			}
			else
			{
				if (_frist_au)
				{
					_frist_au = false;
					_pts_au = phead->Pts;
				}
				else
				{
					if (_pts_au >= phead->Pts)  
					{
						get_frame_handle();
						return;
					}
					else
						_pts_au = phead->Pts;
				}
			}

			_callback(phead, data);
		}


		void string_to_record_time(const std::string& str, RfsFrameInterface::RecordTimeS& time)
		{
			if (str.empty())
				return;

			int y, m, d, H, M, S;
			sscanf(str.c_str(), "%4d%2d%2d%2d%2d%2d", &y, &m, &d, &H, &M, &S);
			time.year = y;
			time.month = m;
			time.day = d;
			time.hour = H;
			time.minute = M;
			time.second = S;
		}

	public:
		frame_producer() : _dead(false), _frist(true), _frist_au(true), _frist_frame(true), _prfs(NULL)
		{
			memset(&_recode_rh, 0, sizeof(RSFrameHead));
		}

		void start(param s_param)
		{
			HL_STRAND_ENSURE(&frame_producer::start, shared_from_this(), s_param);

			_prfs = RfsFrameInterface::create();
			if (!_prfs)
			{
				printf("rfsframe create error");
				stop();
			}

			if (s_param.download_type == 0)  // event backup
			{
				RfsFrameInterface::RfsEventIndexS rfs_evindex;

				string_to_record_time(s_param.start_time, rfs_evindex.start_time);
				string_to_record_time(s_param.end_time, rfs_evindex.end_time);
				rfs_evindex.chn = s_param.channel;
				rfs_evindex.disk_event_id = s_param.disk_event_id;
				rfs_evindex.record_id = s_param.record_id;

				if (_prfs->start(rfs_evindex, rfs_evindex.start_time, rfs_evindex.end_time))
				{
					printf("rfsframe start error");
					stop();
					return;
				}
			}	

			if (s_param.download_type == 1)  // cut backup
			{
				RfsFrameInterface::SearchInfo rfs_param;

				string_to_record_time(s_param.start_time, rfs_param.startTime);
				string_to_record_time(s_param.end_time, rfs_param.endTime);

				int i = 0;
				rfs_param.picflag = 0;
				rfs_param.chn = s_param.channel;
				rfs_param.streamType = s_param.stream_type;
				rfs_param.recordType = s_param.record_type;
				rfs_param.record_type_arry = s_param.rec_type_arr;

				if(s_param.record_type_ex.size() > sizeof(rfs_param.newRecordType))
				{
					printf("newRecordType size error");
					return;
				}

				//rfs_param.newRecordType[i++] = s_param.record_type;
				for(auto& it : s_param.record_type_ex)
				{
					rfs_param.newRecordType[i++] = it;
				}

				rfs_param.recordId = -1;
				rfs_param.diskEventId = -1;
				if (_prfs->start(rfs_param))
				{
					printf("rfsframe start error");
					return;
				}
			}
		
		}

		void get(const hl::strand::callback<void(const RSFrameHead* frame_head, const char* frame_buf)>& callback)
		{
			HL_STRAND_ENSURE(&frame_producer::get, shared_from_this(), callback);
			_callback = callback;
			get_frame_handle();
		}

		void stop()
		{
			HL_STRAND_ENSURE(&frame_producer::stop, shared_from_this());
			if (_dead)
				return;

			_dead = true;
			_callback = NULL;
			if (_prfs)
			{
				_prfs->release();
				_prfs = NULL;
			}
		}
	};
}


