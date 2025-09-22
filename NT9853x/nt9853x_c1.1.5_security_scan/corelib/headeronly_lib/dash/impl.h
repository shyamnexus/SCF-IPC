#pragma once
#include <web/pass_through/pass_through.h>
#include <string>
#include <fstream>

#include <boost/xpressive/xpressive.hpp>

#include <securec/securec.h>
#include <rs_common/rfsframe.h>
#include <boost/container/set.hpp>
#include <boost/container/deque.hpp>
#include <hl/json.h>

#include <hl/expiration.h>

#include <hl/http/server.h>
#include <hl/call_stack.h>
#include <web/common/digest_server.h>
#include "fmp4/fmp4.h"

#include "dbg.h"

namespace rs_dash
{
	enum handle_result_type
	{
		START_OK,
		SEND_OK,
		INTERNAL_ERR,
		DATA_NULL,
		DATA_END,
		BAD_SEG_REQUEST,
		OUTSIDE_CLOSE,
		Unsupported_Media_Type
	};

	enum stream_type
	{
		VIDEO_INIT,
		VIDEO_SEG,
		AUDIO_INIT,
		AUDIO_SEG
	};

	enum
	{
		_SEG_DURATION = 5 * 1000000, //5s
		_MAX_PTS_DIFF = 1000000, // 1s
	};

	struct search_param
	{
		std::string start_time;
		std::string end_time;
		std::vector<unsigned int> record_type_ex;
		std::vector<std::string> rec_type_arr;
		unsigned int skip_i;
		unsigned int channel;
		unsigned int stream_type;
		unsigned int record_type;
		unsigned int chrome;
	};

	struct period_info
	{
		unsigned long long duration; // unit(us)
		unsigned int height;
		unsigned int width;
		unsigned int frame_rate;
		std::string codecs;

		period_info() : duration(0), height(0), width(0), frame_rate(0) {}
	};

	struct mpd_info
	{
		unsigned long long duration; // unit(us)
		period_info period;
		// boost::container::vector<period_info> periods;

		mpd_info() : duration(0) {}
	};

	typedef boost::shared_ptr<producer> fmp4_ptr;
	typedef hl::strand::callback<void(handle_result_type, int)> handler_start_cb_type;
	typedef hl::strand::callback<void(handle_result_type)> handler_send_cb_type;
	typedef hl::strand::callback<void()> handler_timeout_cb_type;

	class impl : public hl::strand::cpu, public boost::enable_shared_from_this<impl>, public boost::asio::coroutine
	{
		struct pts_correct
		{
		private:
			unsigned long long pre_pts;
			unsigned long long normal_diff; 


			bool is_corrected;
			long long correct_diff;
			unsigned int _is_skip_I;
		public:
			pts_correct() : pre_pts(0), normal_diff(_MAX_PTS_DIFF), is_corrected(false), correct_diff(0), _is_skip_I(1) {}

			void set_init(unsigned long long cur_pts)
			{
				pre_pts = cur_pts;
			}

			void is_skip_I(unsigned int skip_i)
			{
				if (skip_i <= 0)
					return;

				if (skip_i > 0)
				{
					_is_skip_I = skip_i * 4 + 1;
					normal_diff = skip_i * 4 * _MAX_PTS_DIFF;
				}
			}
			unsigned long long get(unsigned long long cur_pts)
			{
				if (is_corrected)
				{
					cur_pts -= correct_diff;
				}

				if (cur_pts - pre_pts > _is_skip_I * _MAX_PTS_DIFF)
				{
					unsigned long long old_cur = cur_pts;
					cur_pts = pre_pts + normal_diff;
					correct_diff = (long long)(old_cur - cur_pts);
					is_corrected = true;
				}
				if(cur_pts != pre_pts)
					normal_diff = cur_pts - pre_pts;
				pre_pts = cur_pts;

				return cur_pts;
			}
		};


	struct seg_control
	{
	private:
		unsigned long long pre_pts; 
		unsigned long long got_time_all; 
		unsigned long long total_duration_all; 
		unsigned int seg_n; 

	public:
		seg_control() : pre_pts(0), got_time_all(0), total_duration_all(0), seg_n(1) {}

		void set_init_pts(unsigned long long cur_pts)
		{
			pre_pts = cur_pts;
		}

		void set_duration_all(unsigned long long duration)
		{
			total_duration_all = duration;
		}

		void set_num(unsigned int n)
		{
			seg_n = n;
		}

		void add_one_frame(unsigned long long cur_pts)
		{
			if(cur_pts - pre_pts > 5 * 1000000)
				DASH_PLAYBACK_DBG("time_inter:%1%", cur_pts - pre_pts);

			got_time_all += cur_pts - pre_pts;
			pre_pts = cur_pts;
		}

		bool is_end()
		{
			return ((got_time_all >= (unsigned long long)(_SEG_DURATION * (unsigned long long)seg_n)) ||
				(got_time_all >= total_duration_all));
		}
	};

	struct mute_control
	{
	private:
		unsigned long long _pre_pts;
		unsigned long long _got_time;
		unsigned long long _iframe_time;

	public:
		mute_control() : _pre_pts(0), _got_time(0), _iframe_time(0) {}

		void init(unsigned long long pts, unsigned long long time)
		{
			_pre_pts = pts;
			_iframe_time = time;
		}

		void add_one(unsigned long long pts)
		{
			_got_time += pts - _pre_pts;
			_pre_pts = pts;
		}

		void reset()
		{
			_got_time = 0;
		}

		unsigned long long got_time() 
		{
			return (_got_time / 1000);
		}

		unsigned long long iframe_time()
		{
			return _iframe_time;
		}
	};

	bool _dead;
	bool _is_audio;
	bool _get_flag;
	bool _seg_end;
	bool _is_mjpeg;
	bool _skip_frame;
	bool _is_restart;

	fmp4_ptr _pfmp4;
	RfsFrameInterface* _prfs;
	RfsFrameInterface::timeline_info _timeline_info;
	mpd_info _mpd_info;
	RfsFrameInterface::FrameS _cur_frame;
	RfsFrameInterface::FrameS _cur_frame1;
	unsigned int _cur_seg;
	unsigned long long _record_time;
	pts_correct _pts_correct;
	pts_correct _pts_correct_audio;
	seg_control _seg_control;
	mute_control _mute_control;
	web::reply_handle_type _handle;
	RSFrameHead _pre_fh; 

	boost::asio::coroutine _coro1;
	boost::asio::coroutine _coro2;

	search_param _search_param;
	handler_start_cb_type _start_cb;
	handler_send_cb_type _send_cb;

	hl::shared_buffer _sb;
	hl::http::server::connection_ptr _conn;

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

	void search_record()
	{
		if (_dead)
			return;

		RfsFrameInterface::SearchInfo rfs_param;

		string_to_record_time(_search_param.start_time, rfs_param.startTime);
		string_to_record_time(_search_param.end_time, rfs_param.endTime);

		int i = 0;
		rfs_param.picflag = 0;
		rfs_param.chn = _search_param.channel;
		rfs_param.streamType = _search_param.stream_type;
		rfs_param.recordType = _search_param.record_type;
		rfs_param.record_type_arry = _search_param.rec_type_arr;

		if(_search_param.record_type_ex.size() > sizeof(rfs_param.newRecordType))
		{
			DASH_PLAYBACK_DBG("newRecordType size error");
			close(DATA_NULL);
			return;
		}

		//rfs_param.newRecordType[i++] = _search_param.record_type;
		for(auto& it : _search_param.record_type_ex)
		{
			rfs_param.newRecordType[i++] = it;
		}

		rfs_param.recordId = -1;
		rfs_param.diskEventId = -1;
		if (_prfs->start(rfs_param))
		{
			DASH_PLAYBACK_DBG("rfsframe start error");
			close(DATA_NULL);
			return;
		}

		_prfs->setStat(_search_param.skip_i);
		_pts_correct.is_skip_I(_search_param.skip_i);
		_pts_correct_audio.is_skip_I(_search_param.skip_i);
		go();
	}

	void init_timeline()
	{
		if (_dead)
			return;

		if (!_prfs->get_timeline_info(_timeline_info) || !_timeline_info.events.size())
		{
			DASH_PLAYBACK_DBG("Get search event info error.");
			close(DATA_NULL);
			return;
		}


		DASH_PLAYBACK_DBG("seek to %1%", _timeline_info.events[0].start_time);
		_prfs->seek(_timeline_info.events[0].start_time);
		RSFrameHead* phead = NULL;
		do
		{
			if(_prfs->getFrame(_cur_frame) < 0)
			{
				DASH_PLAYBACK_DBG("getFrame error");
				close(DATA_NULL);
				return;
			}

			if ((!_cur_frame.pFrameHead) || (!_cur_frame.pData))
			{
				DASH_PLAYBACK_DBG("getFrame error");
				close(DATA_NULL);
				return;
			}

			if (_cur_frame.pFrameHead)
			{
				phead = (RSFrameHead*)_cur_frame.pFrameHead;
#ifdef DEBUG
					printf("\033[0;30m cdp [%s][%d] find first Iframe... is_audio:%d, no:%d, type:%c, size:%d, pts:%llu, time:%llu, encode_type:%d, width:%d, height:%d\033[0;37m \n", __func__, __LINE__,
						_is_audio, phead->FrameNo, phead->FrameType, phead->FrameSize, phead->Pts, phead->Time, phead->EncodeType, phead->VideoHead.Width, phead->VideoHead.Height);
#endif
				if (phead->FrameType == 'I') 
				{
					_pts_correct.set_init(phead->Pts);
					_pts_correct_audio.set_init(phead->Pts);
					_seg_control.set_init_pts(phead->Pts);
					_mute_control.init(phead->Pts, phead->Time);
					_pre_fh = *(RSFrameHead*)_cur_frame.pFrameHead;

					break;
				}
			}
		} while (1);

			if (!phead)
			{
				DASH_PLAYBACK_DBG("NO Iframe in event!!");
				close(DATA_NULL);
				return;
			}

			_mpd_info.duration = _timeline_info.total_time;
			_mpd_info.period.duration = _timeline_info.total_time;
			_mpd_info.period.height = phead->VideoHead.Height;
			_mpd_info.period.width = phead->VideoHead.Width;
			_mpd_info.period.frame_rate = phead->VideoHead.FrameRate;
			if (phead->EncodeType == RSVideoH265FFMPEG || phead->EncodeType == RSVideoEncodeH265)
				_mpd_info.period.codecs = "hev1.1.6.L90.b0";
			else
				_mpd_info.period.codecs = "avc1.4D001E"; 

			_seg_control.set_duration_all(_mpd_info.duration);
			DASH_PLAYBACK_DBG("seek to %1%", _timeline_info.events[0].start_time);
			_prfs->seek(phead->Time);
			go();
		}

		enum get_frame_result_type
		{
			_GETDATAOK,
			_GETDATAERR,
			_FRAMENULL
		};

		get_frame_result_type get_frame_data()
		{
			if (!_prfs)
			{
				DASH_PLAYBACK_DBG("_prfs is null!!");
				return _GETDATAERR;
			}

			RSFrameHead* phead = NULL;

			if (_is_audio)
			{
				do
				{
					if (_prfs->getFrame(_cur_frame) < 0)
					{
						DASH_PLAYBACK_DBG("getframe audio data error!!");
						return _GETDATAERR;
					}

					if ((!_cur_frame.pFrameHead) || (!_cur_frame.pData))
						break;

					phead = (RSFrameHead*)_cur_frame.pFrameHead;

					if (_search_param.chrome == 1 && (phead->EncodeType == RSVideoEncodeH264 || phead->EncodeType == RSVideoH264FFMPEG) && phead->bVirtualIEnable == 1)
					{
						_search_param.chrome = 0;
						while (1)
						{
							if (phead->FrameType == 'I')
							{
								while (1)
								{
									if (_prfs->getFrame(_cur_frame1) < 0)
									{
										DASH_PLAYBACK_DBG("getframe video data error!!");
										return _GETDATAERR;
									}

									if ((!_cur_frame1.pFrameHead) || (!_cur_frame1.pData))
										return _FRAMENULL;

									RSFrameHead* phead1 = (RSFrameHead*)_cur_frame1.pFrameHead;
									if (phead1->FrameType == 'P' || phead1->FrameType == 'I' || phead1->FrameType == 'V')
									{
										if (phead1->FrameNo - phead->FrameNo == 1)
											_skip_frame = true;
										break;
									}
								}

								if (_skip_frame)
								{
									_pts_correct.set_init(phead->Pts);
									_pts_correct_audio.set_init(phead->Pts);
									_seg_control.set_init_pts(phead->Pts);
									_mute_control.init(phead->Pts, phead->Time);
									_pre_fh = *(RSFrameHead*)_cur_frame.pFrameHead;
									if (_is_audio)
										break;
									else
										return _GETDATAOK;
								}
							}

							if (_prfs->getFrame(_cur_frame) < 0)
							{
								DASH_PLAYBACK_DBG("getframe video data error!!");
								return _GETDATAERR;
							}

							if ((!_cur_frame.pFrameHead) || (!_cur_frame.pData))
								break;

							phead = (RSFrameHead*)_cur_frame.pFrameHead;
						}
					}

#ifdef SUPPORT_AAC
#ifdef SUPPORT_AUDIO_G726
					if (phead->FrameType == 'A')
#else
					if (phead->FrameType == 'A' && !(phead->EncodeType == G726_16KBPS || phead->EncodeType == 0x24/*MEDIA_G726_16KBPS*/ || phead->EncodeType == G726_32KBPS || phead->EncodeType == 0x26/*MEDIA_G726_32KBPS*/))
#endif
#else
#ifdef SUPPORT_AUDIO_G726
					if (phead->FrameType == 'A' && phead->EncodeType != AAC)
#else
					if (phead->FrameType == 'A' && phead->EncodeType != AAC && !(phead->EncodeType == G726_16KBPS || phead->EncodeType == 0x24/*MEDIA_G726_16KBPS*/ || phead->EncodeType == G726_32KBPS || phead->EncodeType == 0x26/*MEDIA_G726_32KBPS*/))
#endif
#endif
					{
						//if (_search_param.skip_i == 0)
						phead->Pts = _pts_correct.get(phead->Pts);

						break;
					}
					else
					{
						phead->Pts = _pts_correct_audio.get(phead->Pts);
						_mute_control.add_one(phead->Pts);
						_seg_control.add_one_frame(phead->Pts);
						if (_seg_control.is_end())
						{
#ifdef DBG
							printf("\033[0;31m cdp [%s][%d] cur seg end of frame: is_audio:%d, type:%c, no:%d, size:%d \033[0;39m \n", __func__, __LINE__,
								_is_audio, phead->FrameType, phead->FrameNo, phead->FrameSize);
#endif
							DASH_PLAYBACK_DBG("period end");
							_pfmp4->restart(_is_audio);
							_record_time = phead->Time;
							_seg_end = true;
							phead = NULL;
							break;
						}

						phead = NULL;
					}
				} while (1);
			}
			else
			{
				do
				{
					if (_prfs->getFrame(_cur_frame) < 0)
					{
						DASH_PLAYBACK_DBG("getframe video data error!!");
						return _GETDATAERR;
					}

					if ((!_cur_frame.pFrameHead) || (!_cur_frame.pData))
						break;

					phead = (RSFrameHead*)_cur_frame.pFrameHead;

					if (_search_param.chrome == 1 && (phead->EncodeType == RSVideoEncodeH264 || phead->EncodeType == RSVideoH264FFMPEG) && phead->bVirtualIEnable == 1)
					{
						_search_param.chrome = 0;
						while (1)
						{
							if (phead->FrameType == 'I')
							{
								while (1)
								{
									if (_prfs->getFrame(_cur_frame1) < 0)
									{
										DASH_PLAYBACK_DBG("getframe video data error!!");
										return _GETDATAERR;
									}

									if ((!_cur_frame1.pFrameHead) || (!_cur_frame1.pData))
										return _FRAMENULL;

									RSFrameHead* phead1 = (RSFrameHead*)_cur_frame1.pFrameHead;
									if (phead1->FrameType == 'P' || phead1->FrameType == 'I' || phead1->FrameType == 'V')
									{
										if (phead1->FrameNo - phead->FrameNo == 1)
											_skip_frame = true;
										break;
									}
								}

								if (_skip_frame)
								{
									_pts_correct.set_init(phead->Pts);
									_pts_correct_audio.set_init(phead->Pts);
									_seg_control.set_init_pts(phead->Pts);
									_mute_control.init(phead->Pts, phead->Time);
									_pre_fh = *(RSFrameHead*)_cur_frame.pFrameHead;
									if (_is_audio)
										break;
									else
										return _GETDATAOK;
								}
							}

							if (_prfs->getFrame(_cur_frame) < 0)
							{
								DASH_PLAYBACK_DBG("getframe video data error!!");
								return _GETDATAERR;
							}

							if ((!_cur_frame.pFrameHead) || (!_cur_frame.pData))
								break;

							phead = (RSFrameHead*)_cur_frame.pFrameHead;
						}
					}

#ifdef S_DBG

					if (phead->FrameType == 'A')
						printf("\033[0;31m cdp [%s][%d] A \033[0;39m \n", __func__, __LINE__);
#endif		
					if (phead->FrameType == 'P' || phead->FrameType == 'I' || phead->FrameType == 'V')
					{
						phead->Pts = _pts_correct.get(phead->Pts);

						_seg_control.add_one_frame(phead->Pts);
						break;
					}
					else
						phead = NULL;

				} while (1);
			}

			if (!phead)
			{
				//DASH_PLAYBACK_DBG("get frame null");
				return _FRAMENULL;
			}

			return _GETDATAOK;
		}

		bool need_init(RSFrameHead* ph)
		{
			if (!ph)
				return false;

			if (ph->FrameType != 'I')
				return false;

			if (ph->VideoHead.Width != _pre_fh.VideoHead.Width ||
				ph->VideoHead.Height != _pre_fh.VideoHead.Height ||
				ph->EncodeType != _pre_fh.EncodeType)
			{
				DASH_PLAYBACK_DBG("codecs info change, insert init info.(%1%,%2%,%3%)-(%4%,%5%,%6%)",
					_pre_fh.VideoHead.Width, _pre_fh.VideoHead.Height, _pre_fh.EncodeType,
					ph->VideoHead.Width, ph->VideoHead.Height, ph->EncodeType);
				_pre_fh = *ph;
				return true;
			}

			return false;
		}

#include <boost/asio/yield.hpp>
		void go()
		{
			if (_dead)
				return;

			reenter(_coro1)
			{
				yield search_record();
				yield init_timeline();

				if (_start_cb)
				{
					_start_cb(START_OK, _prfs->aveBitrate());
					_start_cb = NULL;
				}
			}

		}
#include <boost/asio/unyield.hpp>	

		void send_data()
		{
			if (_dead)
				return;

			if (_seg_end)
			{
				_sb = hl::shared_buffer();
				send_seg_handler(true, _conn, hl::http::server::message_type());
				return;
			}

			if (_is_audio && _search_param.skip_i > 0)
			{
				DASH_PLAYBACK_DBG("write mute audio(1):%1%, %2%", 5 * 1000, _mute_control.iframe_time());
				_pfmp4->write_mute_audio(5 * 1000, _mute_control.iframe_time(), true);
				_sb = _pfmp4->get_audio_m4s();
				_seg_end = true;
				send_seg_handler(true, _conn, hl::http::server::message_type());
				return;
			}

			get_frame_result_type ret = get_frame_data();

			if (ret != _GETDATAOK)
			{
				//if (_GETDATAERR == ret)
				//	DASH_PLAYBACK_DBG("get frame err.");
				//else if (_FRAMENULL == ret)
				//	DASH_PLAYBACK_DBG("get frame null.");

				if (_seg_end && _get_flag)
				{
					if (_is_audio && _mute_control.got_time() > 200)
					{
						DASH_PLAYBACK_DBG("write mute audio(0):%1%, %2%", _mute_control.got_time(), _mute_control.iframe_time());
						_pfmp4->write_mute_audio(_mute_control.got_time(), _mute_control.iframe_time(), false);
						_mute_control.reset();
						_sb = _pfmp4->get_audio_m4s();
					}
					else
						_sb = hl::shared_buffer();
					send_seg_handler(true, _conn, hl::http::server::message_type());
					return;
				}

				if (_get_flag) 
				{
					_seg_end = true;
					_sb = hl::shared_buffer();
					send_seg_handler(true, _conn, hl::http::server::message_type());
					return;
				}

				do
				{
					if ((_is_audio && _mute_control.got_time() > 200)) 
						break;

					DASH_PLAYBACK_DBG("record file end:%1%", _mute_control.got_time());
					if (_send_cb)
					{
						if (_cur_seg > 1)
							_send_cb(DATA_END);
						else
							_send_cb(DATA_NULL);
					}
					return;
				} while (0);
			}

			if (_is_audio && _mute_control.got_time() > 200 && !_get_flag) 
			{
				if (ret != _GETDATAOK)
				{
					DASH_PLAYBACK_DBG("write mute audio(1):%1%, %2%", _mute_control.got_time(), _mute_control.iframe_time());
					_pfmp4->write_mute_audio(_mute_control.got_time(), _mute_control.iframe_time(), true);
					_seg_end = true;
					_sb = _pfmp4->get_audio_m4s();
					send_seg_handler(true, _conn, hl::http::server::message_type());
					return;
				}
				else
				{
					DASH_PLAYBACK_DBG("write mute audio(0):%1%, %2%", _mute_control.got_time(), _mute_control.iframe_time());
					_pfmp4->write_mute_audio(_mute_control.got_time(), _mute_control.iframe_time(), false);
				}

				_mute_control.reset();
			}

			_mute_control.reset();
			_get_flag = true;

			if (!(((RSFrameHead*)_cur_frame.pFrameHead)->EncodeType == RSVideoEncodeH264 || ((RSFrameHead*)_cur_frame.pFrameHead)->EncodeType == RSVideoH264FFMPEG
				|| ((RSFrameHead*)_cur_frame.pFrameHead)->EncodeType == RSVideoEncodeH265 || ((RSFrameHead*)_cur_frame.pFrameHead)->EncodeType == RSVideoH265FFMPEG) && _is_audio == false)
			{
				DASH_PLAYBACK_DBG("EncodeType is Unsupported Media Type\n");
				_seg_end = true;
				_is_mjpeg = true;
				_sb = hl::shared_buffer();
				send_seg_handler(true, _conn, hl::http::server::message_type());
				return;
			}

			_pfmp4->write_frame_data((RSFrameHead*)_cur_frame.pFrameHead, _cur_frame.pData, _is_restart ? true : need_init((RSFrameHead*)_cur_frame.pFrameHead), _is_restart);
			if (((RSFrameHead*)_cur_frame.pFrameHead)->EncodeType != 'I')
				_pre_fh = *(RSFrameHead*)_cur_frame.pFrameHead;
			_is_restart = false;
#ifdef DBG
			RSFrameHead* ph = (RSFrameHead*)_cur_frame.pFrameHead;
			printf("\033[0;31m cdp [%s][%d] write frame to m4s: no:%d, type:%c, size:%d, pts:%llu, time:%llu, encode_type:%d, width:%d, height:%d \033[0;39m \n", __func__, __LINE__,
				ph->FrameNo, ph->FrameType, ph->FrameSize, ph->Pts, ph->Time, ph->EncodeType, ph->VideoHead.Width, ph->VideoHead.Height);
#endif
			if (_cur_frame1.pFrameHead && _cur_frame1.pData && !_is_audio)
			{
				_pfmp4->write_frame_data((RSFrameHead*)_cur_frame1.pFrameHead, _cur_frame1.pData, need_init((RSFrameHead*)_cur_frame1.pFrameHead));
				_cur_frame1.pFrameHead = NULL;
				_cur_frame1.pData = NULL;
			}

			if (_seg_control.is_end())
			{
				DASH_PLAYBACK_DBG("period end");
				//RSFrameHead* ph = (RSFrameHead*)_cur_frame.pFrameHead;
				_record_time = ((RSFrameHead*)_cur_frame.pFrameHead)->Time;
				_pfmp4->restart(_is_audio);
				_seg_end = true;
			}

			hl::shared_buffer sb;
			if (_is_audio)
			{
				sb = _pfmp4->get_audio_m4s();

				if (!sb.data() && _seg_end)
				{
					_sb = hl::shared_buffer();
					send_seg_handler(true, _conn, hl::http::server::message_type());
					return;
				}
				else if (!sb.data())
				{
					send_data();
					return;
				}
			}
			else
				sb = _pfmp4->get_video_m4s();


			if (!sb.data())
			{
				DASH_PLAYBACK_DBG("record file end");
				if (_send_cb)
				{
					if (_cur_seg > 1)
						_send_cb(DATA_END);
					else
						_send_cb(DATA_NULL);

				}
				return;
			}

			_sb = sb;
			send_seg_handler(true, _conn, hl::http::server::message_type());
		}

		void send_inter(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
		{
			HL_STRAND_ENSURE(&impl::send_inter, shared_from_this(), result, conn, body);
			if (_dead)
				return;

			send_seg_handler(result, conn, body);
		}

#include <boost/asio/yield.hpp>
		void send_seg_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body)
		{
			if (!result || _dead)
			{
				DASH_PLAYBACK_DBG("result:%1%, _dead:%2%", result, _dead);
				return;
			}

			reenter(_coro2)
			{
				for (;;)
				{
					conn->set_data_callback(HL_STRAND_BIND(&impl::send_seg_handler, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
					yield conn->auth_result(true, true);

					conn->set_close_notify(HL_STRAND_BIND(&impl::http_close, shared_from_this()));

					yield send_data();

					conn->rep->set_header("Content-Type", "application/octet-stream");
					conn->rep->set_header("Cache-Control", "no-cache;no-store");
					conn->rep->set_header("Transfer-Encoding", "chunked");
					conn->rep->set_content_length(0, true);
					conn->is_chunked(true);

					yield conn->write_reply(HL_STRAND_BIND(&impl::send_seg_handler, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
					yield conn->write((char*)_sb.data(), _sb.size(), HL_STRAND_BIND(&impl::send_seg_handler, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
					_sb.reset();
					while (1)
					{
						yield send_data();

						yield conn->write((char*)_sb.data(), _sb.size(), HL_STRAND_BIND(&impl::send_seg_handler, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

						if (!_sb.data())
						{
							if (_send_cb)
								_send_cb(SEND_OK);

							http_close();
							break;
						}
						_sb.reset();
					}

					yield;
				}
			}
		}
#include <boost/asio/unyield.hpp>	

	public:
		impl(bool is_audio = false) : _dead(false), _is_audio(is_audio), _get_flag(false), _seg_end(false), _is_mjpeg(false), _skip_frame(false),
			_prfs(NULL), _cur_seg(0), _record_time(0) {}

#ifdef DBG
		~impl()
		{
			DASH_PLAYBACK_DBG("~impl");
		}
#endif

		void start(const search_param& param, const handler_start_cb_type& cb)
		{

			HL_STRAND_ENSURE(&impl::start, shared_from_this(), param, cb);
			if (_dead)
				return;

			_search_param = param;
			_start_cb = cb;

			_prfs = RfsFrameInterface::create();
			if (!_prfs)
			{
				DASH_PLAYBACK_DBG("rfsframe create error");
				close(INTERNAL_ERR);
			}

			_pfmp4 = boost::make_shared<producer>();
			if (!_pfmp4)
			{
				DASH_PLAYBACK_DBG("pfmp4 create error");
				close(INTERNAL_ERR);
			}
			go();
		}

		void http_close()
		{
			HL_STRAND_ENSURE(&impl::http_close, shared_from_this());

			if (_dead)
				return;

			if (_conn)
			{
				_conn->done(false, true);
			}
		}

		void close(handle_result_type result)
		{
			HL_STRAND_ENSURE(&impl::close, shared_from_this(), result);
			if (_dead)
				return;

			_dead = true;
			
			if (_conn)
			{
				_conn->done(false, true);
			}

			if (_prfs)
			{
				_prfs->release();
				_prfs = NULL;
			}

			if (_pfmp4)
			{
				_pfmp4->stop();
			}		

			if (_start_cb && result != OUTSIDE_CLOSE)
				_start_cb(result, 0);
			_start_cb = NULL;

			if (_send_cb && result != OUTSIDE_CLOSE)
				_send_cb(result);
			_send_cb = NULL;
		}

		void send_mpd(const std::string& id, const web::reply_handle_type& handle)
		{
			HL_STRAND_ENSURE(&impl::send_mpd, shared_from_this(), id, handle);
			if (_dead)
				return;

			/* �ṹ��
			<mdp>
				<period>
					<video--AdaptationSet>
					<audio--AdaptationSet>
				</period>
			</mpd>
			*/

			boost::format video(
				"<AdaptationSet maxHeight=\"%1%\" maxWidth=\"%2%\" mimeType=\"video/mp4\" segmentAlignment=\"true\" startWithSAP=\"1\">"
				"<SegmentTemplate duration=\"%3%\" initialization=\"$RepresentationID$/init.mp4?id=%4%&amp;seg=0\" media=\"$RepresentationID$/seg.m4s?id=%5%&amp;seg=$Number$\" "
				"startNumber=\"1\" timescale=\"1000000\"/>"
				"<Representation bandwidth=\"102400\" codecs=\"%6%\" frameRate=\"%7%\" id=\"video\" />"
				"</AdaptationSet>"
			);
			// video % (2106) % (3840)
			video% _mpd_info.period.height% _mpd_info.period.width
				% (_SEG_DURATION) % id% id% _mpd_info.period.codecs% _mpd_info.period.frame_rate;


			boost::format audio(
				"<AdaptationSet mimeType=\"audio/mp4\" segmentAlignment=\"true\" startWithSAP=\"1\">"
				"<SegmentTemplate duration=\"%1%\" initialization=\"$RepresentationID$/init.mp4?id=%2%&amp;seg=0\" media=\"$RepresentationID$/seg.m4s?id=%3%&amp;seg=$Number$\" "
				"startNumber=\"1\" timescale=\"1000000\"/>"
#ifdef SUPPORT_AAC
				"<Representation audioSamplingRate=\"8000\" bandwidth=\"102400\" codecs=\"mp4a.40.2\" id=\"audio\">"
#else
				"<Representation audioSamplingRate=\"8000\" bandwidth=\"102400\" codecs=\"alaw\" id=\"audio\">"
#endif
				"<AudioChannelConfiguration schemeIdUri=\"urn:mpeg:dash:23003:3:audio_channel_configuration:2011\" value=\"1\"/>"
				"</Representation>"
				"</AdaptationSet>"
			);
			audio % (_SEG_DURATION) % id% id;

			char buf1[1024] = { 0 };
			sprintf(buf1, "%.2f", (double)_mpd_info.period.duration / 1000000);
			boost::format period_str(
				"<Period duration=\"PT%1%S\">"
				"%2%"
				"%3%"
				"</Period>"
			);
			period_str% buf1 % (video.str()) % (audio.str());


			char buf2[1024] = { 0 };
			sprintf(buf2, "%.2f", (double)_mpd_info.duration / 1000000); 
			boost::format xml(
				"<?xml version=\"1.0\" ?>"
				"<MPD mediaPresentationDuration=\"PT%1%S\" minBufferTime=\"PT0.01S\" profiles=\"urn:mpeg:dash:profile:isoff-live:2011\" "
				"type=\"static\" xmlns=\"urn:mpeg:dash:schema:mpd:2011\">"
				"%2%"
				"</MPD>"
			);
			xml% buf2% period_str.str();
#ifdef DBG
			DASH_PLAYBACK_DBG("\n\nmpd_string:%1%\n\n", xml.str());
#endif


			hl::shared_buffer sb(xml.str().c_str(), xml.size());
			boost::shared_ptr<hl::http::reply> rep = boost::make_shared<hl::http::reply>();
			rep->set_content_type("application/octet-stream");
			rep->set_content(sb);
			rep->set_code(rep->ok);
			handle(rep);
			DASH_PLAYBACK_DBG("send mpd ok");
		}

		void send_init(const web::reply_handle_type& handle, const handler_send_cb_type& cb)
		{
			HL_STRAND_ENSURE(&impl::send_init, shared_from_this(), handle, cb);
#ifdef DBG
			printf("\033[0;31m cdp [%s][%d] get init.mp4, is_audio:%d \033[0;39m \n", __func__, __LINE__, _is_audio);
#endif

			if (_dead)
				return;

			_send_cb = cb;
			if ((!_cur_frame.pFrameHead) || (!_cur_frame.pData))
			{
				DASH_PLAYBACK_DBG("curIframe is invalid");
				close(DATA_NULL);
				return;
			}

#ifdef DBG
			RSFrameHead* phead = (RSFrameHead*)_cur_frame.pFrameHead;
			printf("\033[0;31m cdp [%s][%d] Iframe for init file:is_audio:%d,  no:%d, type:%c, size:%d, pts:%llu, time:%llu, encode_type:%d, width:%d, height:%d \033[0;39m \n", __func__, __LINE__,
				_is_audio, phead->FrameNo, phead->FrameType, phead->FrameSize, phead->Pts, phead->Time, phead->EncodeType, phead->VideoHead.Width, phead->VideoHead.Height);
#endif

			if (!(((RSFrameHead*)_cur_frame.pFrameHead)->EncodeType == RSVideoEncodeH264 || ((RSFrameHead*)_cur_frame.pFrameHead)->EncodeType == RSVideoH264FFMPEG
				|| ((RSFrameHead*)_cur_frame.pFrameHead)->EncodeType == RSVideoEncodeH265 || ((RSFrameHead*)_cur_frame.pFrameHead)->EncodeType == RSVideoH265FFMPEG) && _is_audio == false)
			{
				if (_send_cb)
				{
					DASH_PLAYBACK_DBG("<DASH_PALYBACK> send is Unsupported Media Type");
					_send_cb(Unsupported_Media_Type);
				}
				return;
			}


			hl::shared_buffer sb;
			if (_is_audio)
			{
				_pfmp4->get_video_init((RSFrameHead*)_cur_frame.pFrameHead, _cur_frame.pData);
				sb = _pfmp4->get_audio_init();
			}
			else
			{
				sb = _pfmp4->get_video_init((RSFrameHead*)_cur_frame.pFrameHead, _cur_frame.pData);
			}

			boost::shared_ptr<hl::http::reply> rep = boost::make_shared<hl::http::reply>();
			rep->set_content_type("application/octet-stream");
			rep->set_content(sb);
			rep->set_code(rep->ok);
			handle(rep);

			DASH_PLAYBACK_DBG("send init.mp4(%1%) ok", (_is_audio ? "audio" : "video"));
			if (_send_cb)
				_send_cb(SEND_OK);
		}

		void send_seg(unsigned int restart, unsigned int seg, bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body, const handler_send_cb_type& cb)
		{
			HL_STRAND_ENSURE(&impl::send_seg, shared_from_this(), restart, seg, result, conn, body, cb);
			if (_dead)
				return;
#ifdef DBG
			printf("\033[0;31m cdp [%s][%d] get stream seg:%d, _cur_seg:%d, is_audio:%d \033[0;39m \n", __func__, __LINE__, seg, _cur_seg, _is_audio);
#endif
			_send_cb = cb;
			_conn = conn;
			_is_restart = false;
			if (_is_mjpeg)
			{
				if (_send_cb)
				{
					DASH_PLAYBACK_DBG("send is Unsupported Media Type\n");
					//hl::http::build_error_code::unsupported_media_type_413(_conn->rep);
					//_conn->write_reply(NULL, true);
					_send_cb(Unsupported_Media_Type);
				}
				return;
			}

			if (!_pfmp4)
			{
				DASH_PLAYBACK_DBG("pfmp4 is null!!!");
				hl::http::build_error_code::internal_server_error_500(_conn->rep);
				_conn->write_reply(NULL, true);
				close(INTERNAL_ERR);
				return;
			}

			if (seg == _cur_seg + 1)
			{
				_cur_seg = seg;
				_seg_control.set_num(seg);
			}
			else
			{
				if (restart == 1)
				{
					DASH_PLAYBACK_DBG("restart seek to %1%", _record_time);
					_is_restart = true;
					_prfs->seek(_record_time);
				}
				else
				{
					DASH_PLAYBACK_DBG("bad seg request, seg:%1%, _cur_seg:%2%", seg, _cur_seg);
					if (_send_cb)
						_send_cb(BAD_SEG_REQUEST);

					return;
				}
			}

			_get_flag = false;
			_seg_end = false;
			_mute_control.reset();
			send_inter(result, _conn, body);
		}
	};
}