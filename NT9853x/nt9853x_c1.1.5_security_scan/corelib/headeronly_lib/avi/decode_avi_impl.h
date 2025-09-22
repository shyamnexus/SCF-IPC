#pragma once
#include <avi/decode_avi.h>



namespace rs_avi
{
		void demuxer::write_video_head()
		{
			_video_rh.FrameTag = std::move(RSFrameTag);
			_video_rh.FrameType = std::move(_frame_type);
			_video_rh.EncodeType = std::move(_encode_type);
			_video_rh.Channel = 0;
			_video_rh.bVirtualIEnable = 0;
			_video_rh.Reserved = 0;
			_video_rh.FrameNo = std::move(_frame_no_v);
			_video_rh.FrameSize = std::move(_frame_size);
			_video_rh.Time = std::move(_time);
			_video_rh.Pts = std::move(_pts);
			_video_rh.VideoHead.Width = std::move(_width);
			_video_rh.VideoHead.Height = std::move(_height);
			_video_rh.VideoHead.FrameRate = 0x1e;
			_video_rh.VideoHead.System = 0x4e;
			_video_rh.VideoHead.WaterMark = 1;
			_video_rh.VideoHead.bRefFrame = 0;
			_video_rh.VideoHead.IFrameNoOffset = 0;
			_video_rh.VideoHead.bFishEye = 0;
			_video_rh.VideoHead.Reserved = 0;
		}

		void demuxer::write_audio_head()
		{
			_audio_rh.FrameTag = std::move(RSFrameTag);
			_audio_rh.FrameType = std::move(RSAFrame);
			_audio_rh.EncodeType = _audio_encode_type;
			_audio_rh.Channel = 0;
			_audio_rh.bVirtualIEnable = 0;
			_audio_rh.Reserved = 0;
			_audio_rh.FrameNo = std::move(_frame_no_a);
			_audio_rh.FrameSize = std::move(_frame_size);
			_audio_rh.Time = std::move(_time);
			_audio_rh.Pts = std::move(_pts);
			_audio_rh.AudioHead.SampleRate = std::move(_samplerate);
			_audio_rh.AudioHead.Channels = std::move(_channels);
			_audio_rh.AudioHead.BitsPerSample = 16;
			_audio_rh.AudioHead.PackLen = std::move(_frame_size);
		}

		std::shared_ptr<std::vector<unsigned char> > demuxer::read_data()
		{
			while (1)
			{
				//Get an AVPacket
				std::shared_ptr<std::vector<unsigned char> > data = std::make_shared<std::vector<unsigned char> >();
				if (av_read_frame(_ifmt_ctx, &_pkt) < 0)
				{
					av_packet_unref(&_pkt);
					return std::shared_ptr<std::vector<unsigned char> >();
				}

				if (_pkt.stream_index == _videoindex && _pkt.flags == 1)
					_read_frist = true;

				if (!_read_frist)
				{
					av_packet_unref(&_pkt);
					continue;
				}

				if (_pkt.stream_index == _videoindex)
				{
					_frame_size = _pkt.size;
					if (_pkt.flags == 1)
					{
						_frame_type = RSIFrame;
					}
					else
					{
						_frame_type = RSPFrame;
					}

					_frame_no_v++;
					_pts = _time = (static_cast<unsigned long long>(1000 * _frame_no_v) * _ifmt_ctx->streams[_videoindex]->time_base.num / _ifmt_ctx->streams[_videoindex]->time_base.den) * 1000;

					write_video_head();
					data->reserve(_pkt.size + sizeof(RSFrameHead));
					
					RSFrameHead _rh;
					std::copy((unsigned char*)_pkt.data + (_pkt.size - sizeof(RSFrameHead)), (unsigned char*)_pkt.data + _pkt.size, (unsigned char*)&_rh);
					if (_rh.FrameTag != RSFrameTag)
					{
						data->insert(data->end(), (unsigned char*)&_video_rh, (unsigned char*)&_video_rh + sizeof(RSFrameHead));
						data->insert(data->end(), (unsigned char*)_pkt.data, (unsigned char*)_pkt.data + _pkt.size);
					}
					else
					{
						_rh.FrameSize = _pkt.size - sizeof(RSFrameHead);
						_rh.Pts = _pts;
						_rh.Time = _time;
						data->insert(data->end(), (unsigned char*)&_rh, (unsigned char*)&_rh + sizeof(RSFrameHead));
						data->insert(data->end(), (unsigned char*)_pkt.data, (unsigned char*)_pkt.data + (_pkt.size - 40));
					}
				}
				else if (_pkt.stream_index == _audioindex)
				{
					_frame_no_a++;
								
					if (_audio_encode_type != AAC)
					{
						_frame_size = _pkt.size + 4;
						_pts = _time = _frame_no_a * (_ifmt_ctx->streams[_audioindex]->time_base.num * 1000)/ _ifmt_ctx->streams[_audioindex]->time_base.den * 1000;
					}
					else
					{
						_frame_size = _pkt.size;
						_pts = _time = _frame_no_a * 128 * 1000;
					}

					write_audio_head();
	
					data->reserve(_frame_size + sizeof(RSFrameHead));
					data->insert(data->end(), (unsigned char*)&_audio_rh, (unsigned char*)&_audio_rh + sizeof(RSFrameHead));
					if (_audio_encode_type != AAC)
					{
						unsigned short haisi_heand_1 = 0x0100;
						unsigned short haisi_heand_2 = (unsigned short)_pkt.size >> 1;
						data->insert(data->end(), (unsigned char*)&haisi_heand_1, (unsigned char*)&haisi_heand_1 + 2);
						data->insert(data->end(), (unsigned char*)&haisi_heand_2, (unsigned char*)&haisi_heand_2 + 2);
					}
					data->insert(data->end(), _pkt.data, _pkt.data + _pkt.size);
				}
				else
				{
					av_packet_unref(&_pkt);
					continue;
				}

				av_packet_unref(&_pkt);
				return data;
			}
		}

		bool demuxer::demuxer_init()
		{
			//av_register_all();
			//Input
			av_log_set_level(AV_LOG_FATAL);
			int ret = 0;
			if ((ret = avformat_open_input(&_ifmt_ctx, _path.c_str(), 0, 0)) < 0)
			{
				AVI_PRINT("Could not open input file\n");
				return false;
			}
			/*if ((ret = avformat_find_stream_info(_ifmt_ctx, 0)) < 0)
			{
				AVI_PRINT("Failed to retrieve input stream information\n");
				return false;
			}*/

			for (unsigned int i = 0; i < _ifmt_ctx->nb_streams; i++)
			{
				auto streams = _ifmt_ctx->streams[i];
				if (streams->time_base.den == 0)
				{
					AVI_PRINT("file format err\n");
					return false;
				}
				//Create output AVStream according to input AVStream
				if (_ifmt_ctx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO)
				{
					_videoindex = i;
					auto dur = (double)streams->duration * streams->time_base.num / streams->time_base.den * 1000000;
					if (dur > _duration)
						_duration = dur;
				}
				else if (_ifmt_ctx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO)
				{
					_audioindex = i;
					auto dur = (double)streams->duration * streams->time_base.num / streams->time_base.den * 1000000;
					if (dur > _duration)
						_duration = dur;
				}
				else
					break;
			}

			av_dump_format(_ifmt_ctx, 0, _path.c_str(), 0);

			if (_audioindex != -1)
			{
				AVCodecParameters* cod_ctx = _ifmt_ctx->streams[_audioindex]->codecpar;

				if (cod_ctx->codec_id == AV_CODEC_ID_PCM_MULAW)
					_audio_encode_type = RSAudioEncodeG711U;
				else if (cod_ctx->codec_id == AV_CODEC_ID_PCM_ALAW)
					_audio_encode_type = RSAudioEncodeG711A;
				else
					_audio_encode_type = AAC;
				_channels = cod_ctx->ch_layout.nb_channels;;
				_samplerate = cod_ctx->sample_rate;
			}

			if (_ifmt_ctx->streams[_videoindex]->codecpar->codec_id == AV_CODEC_ID_H264)
				_encode_type = RSVideoEncodeH264;
			else
				_encode_type = RSVideoEncodeH265;

			_width = _ifmt_ctx->streams[_videoindex]->codecpar->width;
			_height = _ifmt_ctx->streams[_videoindex]->codecpar->height;

			return true;
		}

		demuxer::demuxer()
		{
			std::fill((unsigned char*)&_video_rh, (unsigned char*)&_video_rh + sizeof(RSFrameHead), 0);
			std::fill((unsigned char*)&_audio_rh, (unsigned char*)&_audio_rh + sizeof(RSFrameHead), 0);
			std::fill((unsigned char*)&_pkt, (unsigned char*)&_pkt + sizeof(AVPacket), 0);
		}

		bool demuxer::open(std::string path)
		{
#ifdef _MSC_VER
#else
			HL_CALL_STACK_FRAME_LINE();
#endif

			if (!_frist)
				_frist = true;
			else
			{
				AVI_PRINT("again open\n");
				return false;
			}

			_path = path;
			return demuxer_init();
		}

		std::shared_ptr<std::vector<unsigned char> > demuxer::read_frame()
		{
#ifdef _MSC_VER
#else
			HL_CALL_STACK_FRAME_LINE();
#endif
			if (!_frist)
			{
				AVI_PRINT("There is no call open\n");
				return std::shared_ptr<std::vector<unsigned char> >();
			}

			return read_data();
		}

		void demuxer::GetTimeRange(unsigned long long& beginTime, unsigned long long& endTime)
		{
#ifdef _MSC_VER
#else
			HL_CALL_STACK_FRAME_LINE();
#endif

			if (!_frist)
			{
				AVI_PRINT("There is no call open\n");
				AVI_PRINT(" beginTime:%lld  endTime:%lld\n",beginTime, endTime);
				return;
			}

			beginTime = 0;
			if (_duration != 0)
			{
				endTime = std::move(_duration);
				AVI_PRINT(" beginTime:%lld  endTime:%lld\n",beginTime, endTime);
			}
		}

		bool demuxer::SeekByTime(unsigned int time)
		{
#ifdef _MSC_VER
#else
			HL_CALL_STACK_FRAME_LINE();
#endif
			if (!_frist)
			{
				AVI_PRINT("There is no call open\n");
				return false;
			}

			int ret = av_seek_frame(_ifmt_ctx, 0, time * _ifmt_ctx->streams[0]->time_base.den / _ifmt_ctx->streams[0]->time_base.num, AVSEEK_FLAG_BACKWARD);
			if (ret < 0)
				return false;
			_frame_no_v = time * (_ifmt_ctx->streams[0]->time_base.den / _ifmt_ctx->streams[0]->time_base.num);
			return true;
		}

		void demuxer::stop()
		{
#ifdef _MSC_VER
#else
			HL_CALL_STACK_FRAME_LINE();
#endif
			if (!_frist)
			{
				AVI_PRINT("There is no call open\n");
				return;
			}

			if (_ifmt_ctx)
				avformat_close_input(&_ifmt_ctx);
		}
}