#pragma once
#include <mp4_packups/decode_mp4.h>
#include <arpa/inet.h>
#include <hl/call_stack.h>
#include <mp4_packups/dbg.h>
namespace rs_mp4
{
		void demuxer::write_video_head()
		{
			_video_rh.FrameTag = RSFrameTag;
			_video_rh.FrameType = _frame_type;
			_video_rh.EncodeType = _encode_type;
			_video_rh.Channel = 0;
			_video_rh.bVirtualIEnable = 0;
			_video_rh.Reserved = 0;
			_video_rh.FrameNo = _frame_no_v;
			_video_rh.FrameSize = _frame_size;
			_video_rh.Time = _time;
			_video_rh.Pts = _pts;
			_video_rh.VideoHead.Width = _width;
			_video_rh.VideoHead.Height = _height;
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
			_audio_rh.FrameTag = RSFrameTag;
			_audio_rh.FrameType = RSAFrame;
			_audio_rh.EncodeType = _audio_encode_type;
			_audio_rh.Channel = 0;
			_audio_rh.bVirtualIEnable = 0;
			_audio_rh.Reserved = 0;
			_audio_rh.FrameNo = _frame_no_a;
			_audio_rh.FrameSize = _frame_size;
			_audio_rh.Time = _time;
			_audio_rh.Pts = _pts;
			_audio_rh.AudioHead.SampleRate = _samplerate;
			_audio_rh.AudioHead.Channels = _channels;
			_audio_rh.AudioHead.BitsPerSample = 16;
			_audio_rh.AudioHead.PackLen = _frame_size;
		}
		
		bool fill_h264_naul(boost::shared_ptr<std::vector<unsigned char> >&data, const char* offset_, int size)
		{
			const char* offset = offset_;
			unsigned int null = ntohl(1);

			unsigned short sps_size = ((*(unsigned short*)offset & 0x00FF) << 8) | ((*(unsigned short*)offset & 0xFF00) >> 8);
			offset += 2;
			data->insert(data->end(), (unsigned char*)&null, (unsigned char*)&null + 4);
			if (offset + sps_size <= offset_ + size)
				data->insert(data->end(), offset, offset + sps_size);
			else
				return false;
			offset += sps_size + 1;

			unsigned short pps_size = ((*(unsigned short*)offset & 0x00FF) << 8) | ((*(unsigned short*)offset & 0xFF00) >> 8);
			offset += 2;
			data->insert(data->end(), (unsigned char*)&null, (unsigned char*)&null + 4);
			if (offset + pps_size <= offset_ + size)
				data->insert(data->end(), offset, offset + pps_size);
			else
				return false;

			offset += pps_size;
			return true;
		}

		bool fill_h265_naul(boost::shared_ptr<std::vector<unsigned char> >& data, const char* offset_, int size)
		{
			const char* offset = offset_;
			unsigned int null = ntohl(1);

			unsigned short vps_size = ((*(unsigned short*)offset & 0x00FF) << 8) | ((*(unsigned short*)offset & 0xFF00) >> 8);
			offset += 2;
			data->insert(data->end(), (unsigned char*)&null, (unsigned char*)&null + 4);
			if (offset + vps_size <= offset_ + size)
				data->insert(data->end(), offset, offset + vps_size);
			else
				return false;
			offset += vps_size + 3;

			unsigned short sps_size = ((*(unsigned short*)offset & 0x00FF) << 8) | ((*(unsigned short*)offset & 0xFF00) >> 8);
			offset += 2;
			data->insert(data->end(), (unsigned char*)&null, (unsigned char*)&null + 4);
			if (offset + sps_size <= offset_ + size)
				data->insert(data->end(), offset, offset + sps_size);
			else
				return false;
			offset += sps_size + 3;

			unsigned short pps_size = ((*(unsigned short*)offset & 0x00FF) << 8) | ((*(unsigned short*)offset & 0xFF00) >> 8);
			offset += 2;
			data->insert(data->end(), (unsigned char*)&null, (unsigned char*)&null + 4);
			if (offset + pps_size <= offset_ + size)
				data->insert(data->end(), offset, offset + pps_size);
			else
				return false;

			offset += pps_size;

			return true;
		}
		
		boost::shared_ptr<std::vector<unsigned char> > demuxer::read_data()
		{
			while (1)
			{
				//Get an AVPacket
				boost::shared_ptr<std::vector<unsigned char> > data = boost::make_shared<std::vector<unsigned char> >();
				if (av_read_frame(_ifmt_ctx, &_pkt) < 0)
				{
					av_packet_unref(&_pkt);
					return boost::shared_ptr<std::vector<unsigned char> >();
				}

				if (_pkt.stream_index == _videoindex)
				{
					RSFrameHead _rh;
					std::copy((unsigned char*)_pkt.data + (_pkt.size - sizeof(RSFrameHead)),
					(unsigned char*)_pkt.data + _pkt.size, (unsigned char*)&_rh);
					if(_rh.FrameTag == RSFrameTag && (_rh.EncodeType != _encode_type || _rh.VideoHead.Height != _height || _rh.VideoHead.Width != _width))
					{
						_width = _rh.VideoHead.Width;
						_height = _rh.VideoHead.Height;
						_encode_type = _rh.EncodeType;
					}
					else if (_rh.FrameTag != RSFrameTag)
					{
						if (_ifmt_ctx->streams[_videoindex]->codecpar->codec_id == AV_CODEC_ID_H264)
							_encode_type = RSVideoEncodeH264;
						else if (_ifmt_ctx->streams[_videoindex]->codecpar->codec_id == AV_CODEC_ID_MJPEG)
							_encode_type = RSVideoEncodeMJPEG;
						else
							_encode_type = RSVideoEncodeH265;

						_width = _ifmt_ctx->streams[_videoindex]->codecpar->width;
						_height = _ifmt_ctx->streams[_videoindex]->codecpar->height;
					}					
					
					_frame_size = _pkt.size;
					if (_pkt.flags == 1)
					{
						_key_frame_count++;
						_frame_type = RSIFrame;
						
						auto nal = _pkt.data[4];
						if (_encode_type == RSVideoEncodeH264 || _encode_type == RSVideoH264FFMPEG)
						{
							unsigned int nal_unit_type = nal & 0x1F;
							if (!(nal_unit_type == 7 || nal_unit_type == 8) && (_ifmt_ctx->streams[_videoindex]->codecpar->extradata && _ifmt_ctx->streams[_videoindex]->codecpar->extradata_size > 6))
							{
								auto extradata = std::string(_ifmt_ctx->streams[_videoindex]->codecpar->extradata + 6, _ifmt_ctx->streams[_videoindex]->codecpar->extradata + _ifmt_ctx->streams[_videoindex]->codecpar->extradata_size);
								if (!fill_h264_naul(data, extradata.c_str(), extradata.size()))
								{
									MP4_PRINT("video data error\n");
									av_packet_unref(&_pkt);
									return boost::shared_ptr<std::vector<unsigned char> >();
								}

								_frame_size += data->size();
							}
						}
						else
						{
							unsigned int nal_unit_type = (nal & 0x7E) >> 1;
							if (!(nal_unit_type == 32 || nal_unit_type == 33 || nal_unit_type == 34) && (_ifmt_ctx->streams[_videoindex]->codecpar->extradata && _ifmt_ctx->streams[_videoindex]->codecpar->extradata_size > 26))
							{
								auto extradata = std::string(_ifmt_ctx->streams[_videoindex]->codecpar->extradata + 26, _ifmt_ctx->streams[_videoindex]->codecpar->extradata + _ifmt_ctx->streams[_videoindex]->codecpar->extradata_size);
								if (!fill_h265_naul(data, extradata.c_str(), extradata.size()))
								{
									MP4_PRINT("video data error\n");
									av_packet_unref(&_pkt);
									return boost::shared_ptr<std::vector<unsigned char> >();
								}

								_frame_size += data->size();
							}
						}
					}
					else
					{
						_frame_type = RSPFrame;
						if (_key_frame)
							continue;
					}

					_frame_no_v++;
					auto a = (double)_ifmt_ctx->streams[_videoindex]->time_base.den / _ifmt_ctx->streams[_videoindex]->time_base.num / 1000;
					if (_pkt.pts < 0)
						_pts = _time = 0;
					else
					{
						if(_ifmt_ctx->streams[_videoindex]->time_base.den == 1000)
							_pts = _time = _pkt.pts / a * 1000;        
						else
							_pts = _time = _pkt.pts / a * 1000; /*_pts = _time = _video_rh.Time + (double)_pkt.duration / a * 1000;*/
					}

					write_video_head();
					data->reserve(_pkt.size + sizeof(RSFrameHead));
					//printf("frameno:%d\tsize:%d\tpts:%lld\t\n", _video_rh.FrameNo, _video_rh.FrameSize, _video_rh.Pts);

					unsigned int null = ntohl(1);
					unsigned char* offset = _pkt.data;

					if(_rh.FrameTag == RSFrameTag)
					{
						_rh.FrameSize = _pkt.size - sizeof(RSFrameHead);
						_rh.Time = _time;
						_rh.Pts = _pts;
						data->insert(data->end(), (unsigned char*)&_rh, (unsigned char*)&_rh + sizeof(RSFrameHead));
					}
					else
						data->insert(data->begin(), (unsigned char*)&_video_rh, (unsigned char*)&_video_rh + sizeof(RSFrameHead));
					
					bool dead = false;
					if (_encode_type != RSVideoEncodeMJPEG)
					{
						unsigned int video_size = 0;
						for (; offset < _pkt.data + _pkt.size;)
						{
							unsigned int size = 0;
							if (offset + 4 <= _pkt.data + _pkt.size)
								size = ntohl(*(unsigned int*)offset);
							else
							{
								dead = true;
								break;
							}

							video_size += 4;
							video_size += size;
							if (video_size > (unsigned int)_pkt.size)
							{
								dead = true;
								break;
							}

							offset += 4;
							data->insert(data->end(), (unsigned char*)&null, (unsigned char*)&null + 4);

							if (offset + size <= _pkt.data + _pkt.size)
								data->insert(data->end(), offset, offset + size);
							else
							{
								dead = true;
								break;
							}

							offset += size;
						}
					}
					else
						data->insert(data->end(), offset, offset + _pkt.size);

					if (_rh.FrameTag == RSFrameTag)
						data->erase(data->begin() + (data->size() - 40), data->end());

					if (dead)
					{
						MP4_PRINT("video data error\n");
						av_packet_unref(&_pkt);
						return boost::shared_ptr<std::vector<unsigned char> >();
					}

				}
				else if (_pkt.stream_index == _audioindex)
				{
					if (_key_frame)
						continue;
					if (_audio_encode_type != AAC)
					{
						_frame_no_a++;
						_frame_size = _pkt.size + 4;
						auto a = (double)(_ifmt_ctx->streams[_audioindex]->time_base.den / _ifmt_ctx->streams[_audioindex]->time_base.num / 1000);
						if (_pkt.pts < 0)
							_pts = _time = 0;
						else
							_pts = _time = _pkt.pts / a * 1000;

						write_audio_head();
						//printf("frameno:%d\tsize:%d\tpts:%lld\t\n", _audio_rh.FrameNo, _audio_rh.FrameSize, _audio_rh.Pts);
						unsigned short haisi_heand_1 = 0x0100;
						unsigned short haisi_heand_2 = (unsigned short)_pkt.size >> 1;
						data->reserve(_pkt.size + sizeof(RSFrameHead) + 4);
						data->insert(data->end(), (unsigned char*)&_audio_rh, (unsigned char*)&_audio_rh + sizeof(RSFrameHead));
						data->insert(data->end(), (unsigned char*)&haisi_heand_1, (unsigned char*)&haisi_heand_1 + 2);
						data->insert(data->end(), (unsigned char*)&haisi_heand_2, (unsigned char*)&haisi_heand_2 + 2);
						data->insert(data->end(), _pkt.data, _pkt.data + _pkt.size);
					}
					else
					{
						_frame_no_a++;
						_frame_size = _pkt.size;
						auto a = (double)(_ifmt_ctx->streams[_audioindex]->time_base.den / _ifmt_ctx->streams[_audioindex]->time_base.num / 1000);
						if (_pkt.pts < 0)
							_pts = _time = 0;
						else
							_pts = _time = _pkt.pts / a * 1000;

						write_audio_head();

						data->reserve(_frame_size + sizeof(RSFrameHead));
						data->insert(data->end(), (unsigned char*)&_audio_rh, (unsigned char*)&_audio_rh + sizeof(RSFrameHead));
						data->insert(data->end(), _pkt.data, _pkt.data + _pkt.size);
					}
				}
				else
				{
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
				MP4_PRINT("Could not open input file\n");
				return false;
			}
			/*if ((ret = avformat_find_stream_info(_ifmt_ctx, 0)) < 0)
			{
				MP4_PRINT("Failed to retrieve input stream information\n");
				return false;
			}*/

			for (unsigned int i = 0; i < _ifmt_ctx->nb_streams; i++)
			{
				//Create output AVStream according to input AVStream
				auto streams = _ifmt_ctx->streams[i];
				if (streams->time_base.den == 0)
				{
					MP4_PRINT("file format err\n");
					return false;
				}
				if (_ifmt_ctx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO)
				{
					_videoindex = i;
					auto dur = (double)streams->duration * streams->time_base.num / streams->time_base.den * 1000;
					if (dur > _duration)
						_duration = dur;
				}
				else if (_ifmt_ctx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO)
				{
					_audioindex = i;
					auto dur = (double)streams->duration * streams->time_base.num / streams->time_base.den * 1000;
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
				_channels = cod_ctx->ch_layout.nb_channels;
				_samplerate = cod_ctx->sample_rate;
			}

			if (_ifmt_ctx->streams[_videoindex]->codecpar->codec_id == AV_CODEC_ID_H264)
				_encode_type = RSVideoEncodeH264;
			else if(_ifmt_ctx->streams[_videoindex]->codecpar->codec_id == AV_CODEC_ID_MJPEG)
				_encode_type = RSVideoEncodeMJPEG;
			else
				_encode_type = RSVideoEncodeH265;

			_width = _ifmt_ctx->streams[_videoindex]->codecpar->width;
			_height = _ifmt_ctx->streams[_videoindex]->codecpar->height;

			return true;
		}

		demuxer::demuxer() : _frist(false), _key_frame(false), _index(0), _key_frame_count(0), _size(0), _duration(0), _frame_type(0), _encode_type(0), _channels(0), _width(0),
			_height(0), _IFrameNoOffset(0), _samplerate(0), _frame_no_v(0), _frame_no_a(0), _frame_size(0), _pts(0), _time(0), _videoindex(-1), _audioindex(-1)
		{
			_ifmt_ctx = NULL;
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
				MP4_PRINT("again open\n");
				return false;
			}

			_path = path;
			return demuxer_init();
		}

		boost::shared_ptr<std::vector<unsigned char> > demuxer::read_frame()
		{
#ifdef _MSC_VER
#else
			HL_CALL_STACK_FRAME_LINE();
#endif
			if (!_frist)
			{
				MP4_PRINT("There is no call open\n");
				return boost::shared_ptr<std::vector<unsigned char> >();
			}

			if (_key_frame)
			{
				for (;;)
				{
					boost::shared_ptr<std::vector<unsigned char> > buf = read_data();
					if (_key_frame_count >= _index && _frame_type == RSIFrame)
						return buf;
				}
			}
			else
				return read_data();
		}

		void demuxer::GetTimeRange(unsigned long long& beginTime, unsigned long long& endTime)//ms
		{
#ifdef _MSC_VER
#else
			HL_CALL_STACK_FRAME_LINE();
#endif

			if (!_frist)
			{
				MP4_PRINT("There is no call open\n");
				return;
			}

			beginTime = 0;
			if (_duration != 0)
			{
				endTime = _duration;
			}
		}

		bool demuxer::SeekByTime(unsigned int time)//s
		{
#ifdef _MSC_VER
#else
			HL_CALL_STACK_FRAME_LINE();
#endif
			if (!_frist)
			{
				MP4_PRINT("There is no call open\n");
				return false;
			}

			int ret = av_seek_frame(_ifmt_ctx, 0, time * ((_ifmt_ctx->streams[_videoindex]->time_base.den / _ifmt_ctx->streams[_videoindex]->time_base.num) / 1000) * 1000, AVSEEK_FLAG_BACKWARD);
			if (ret < 0)
				return false;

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
				MP4_PRINT("There is no call open\n");
				return;
			}

			if (_ifmt_ctx)
				avformat_close_input(&_ifmt_ctx);
		}
}