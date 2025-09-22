#pragma once
#include <array>
#include <string.h>
#include <iostream>
#include <hl/call_stack.h>
#include <arpa/inet.h>
#include <mp4_packups/encode_mp4.h>
#include <mp4_packups/dbg.h>
#include "cmder.h"

namespace rs_mp4
{
	
	namespace _detail
	{
		frame_info::frame_info()
		{
			reset();
		}

		void frame_info::reset()
		{
			vps = sps = pps = NULL;
			vps_size = sps_size = pps_size = 0;
			pic.clear();
		}

		unsigned int frame_info::get_nals_size()
		{
			size_t size = 0;
			if (vps)
				size += vps_size + 4;
			if (sps)
				size += sps_size + 4;
			if (pps)
				size += pps_size + 4;

			size += pic.size() * 4;
			std::for_each(pic.begin(), pic.end(), [&](hl::shared_buffer it)
				{
					size += it.size();
				});
			return (unsigned int)size;
		}

		bool frame_info::set_h265_nal(const char* nal, const char* nal_end)
		{
			if (nal > nal_end)
				return false;

			size_t nal_size = nal_end - nal;
			if (nal_size == 0)
				return false;

			unsigned int nal_unit_type = (nal[0] & 0x7E) >> 1;
			if (nal_unit_type == 32)
			{
				vps = nal;
				vps_size = nal_size;
			}
			else if (nal_unit_type == 33)
			{
				sps = nal;
				sps_size = nal_size;
			}
			else if (nal_unit_type == 34)
			{
				pps = nal;
				pps_size = nal_size;
			}
			else if (nal_unit_type == 1 || nal_unit_type == 19)
			{
				pic.emplace_back(hl::shared_buffer(nal, nal_size));
				//pic = nal;
				//pic_size = nal_size;
			}

			return true;
		}

		bool frame_info::set_h264_nal(const char* nal, const char* nal_end)
		{
			if (nal > nal_end)
				return false;

			size_t nal_size = nal_end - nal;
			if (nal_size == 0)
				return false;

			unsigned int nal_unit_type = nal[0] & 0x1F;
			if (nal_unit_type == 7)
			{
				sps = nal;
				sps_size = nal_size;
			}
			else if (nal_unit_type == 8)
			{
				pps = nal;
				pps_size = nal_size;
			}
			else if (nal_unit_type == 1 || nal_unit_type == 5)
			{
				pic.emplace_back(hl::shared_buffer(nal, nal_size));
			}

			return true;
		}

		bool frame_info::parse(const RSFrameHead* frame_head, const char* frame_buf, unsigned int size)
		{
			reset();
			const char* p = frame_buf;
			const char* p_end;
			if (size != 0)
				p_end = frame_buf + size;
			else
				p_end = frame_buf + frame_head->FrameSize;
			const char* nal = NULL;

			while (p < p_end)
			{
				if (p_end - p < 4)
				{
					p = p_end;
					break;
				}

				if ((unsigned char)p[0] == 0 && (unsigned char)p[1] == 0 && (unsigned char)p[2] == 0 && (unsigned char)p[3] == 1)
				{
					if (nal)
					{
						if (frame_head->EncodeType == RSVideoEncodeH264 || frame_head->EncodeType == RSVideoH264FFMPEG)
						{
							if (!set_h264_nal(nal, p))
								return false;
						}
						else
						{
							if (!set_h265_nal(nal, p))
								return false;
						}
					}

					p += 4;
					nal = p;
				}
				else if ((unsigned char)p[0] == 0 && (unsigned char)p[1] == 0 && (unsigned char)p[2] == 1)
				{
					if (nal)
					{
						if (frame_head->EncodeType == RSVideoEncodeH264 || frame_head->EncodeType == RSVideoH264FFMPEG)
						{
							if (!set_h264_nal(nal, p))
								return false;
						}
						else
						{
							if (!set_h265_nal(nal, p))
								return false;
						}
					}

					p += 3;
					nal = p;
				}					
				else
					++p;
			}

			if (nal)
			{
				if (frame_head->EncodeType == RSVideoEncodeH264 || frame_head->EncodeType == RSVideoH264FFMPEG)
				{
					if (!set_h264_nal(nal, p))
						return false;
				}
				else
				{
					if (!set_h265_nal(nal, p))
						return false;
				}
			}

			if (pic.size() == 0 && size == 0)
			{
				MP4_PRINT("[record_service] frame no pic\n");
				return false;
			}
			return true;
		}

		

			record_information::record_information()
			{
				video->reserve(sizeof(stbl_information) * 10000);
				audio->reserve(sizeof(stbl_information) * 10000);
			}

			void record_information::reset()
			{
				is_change = have_audio = store_frame_head = false;
				video_file = NULL;
				audio_file = NULL;
				video_type = last_video_type = audio_type = frameRate= 0;
				height = last_height = width = last_width = channels = samplerate = audioSpecificConfig = 0;
				hisi_head_size = segment_no = audio_segment_no = data_offset = 0;
				video->clear(); audio->clear(); video_stss->clear();
			}

			void record_information::delete_temporary_file()
			{
				std::string command;
				command.append("rm -rf ").append(video_path).append(" ").append(audio_path);
				Cmder::system(command.c_str());
				video_path.clear();
				audio_path.clear();
			}

			bool record_information::open_file(const std::string& path)
			{
				video_path.append(path).append("_video");
				audio_path.append(path).append("_audio");

				video_file = fopen(video_path.c_str(), "wb+");
				audio_file = fopen(audio_path.c_str(), "wb+");
				if (!video_file || !audio_file)
				{
					MP4_PRINT("%s path create file error", path.c_str());
					return false;
				}
				return true;
			}

			bool record_information::write_file(write_type type)
			{
				if (!video_file || !audio_file)
				{
					MP4_PRINT("write file error");
					return false;
				}

				if (type == all)
				{
					size_t lenght = fwrite(video->data(), 1, video->size() * sizeof(stbl_information), video_file);
					size_t lenght1 = fwrite(audio->data(), 1, audio->size() * sizeof(stbl_information), audio_file);
					if (lenght != video->size() * sizeof(stbl_information) || lenght1 != audio->size() * sizeof(stbl_information))
					{
						MP4_PRINT("write fail, video_lenght:%d, video_size:%d, audio_lenght:%d, audio_size:%d\n", lenght, lenght1, video->size() * sizeof(stbl_information), audio->size() * sizeof(stbl_information));
						return false;
					}
					fseek(video_file, 0, SEEK_SET);
					fseek(audio_file, 0, SEEK_SET);
				}
				else if (type == write_video)
				{
					size_t lenght = fwrite(video->data(), 1, video->size() * sizeof(stbl_information), video_file);
					if (lenght != video->size() * sizeof(stbl_information))
					{
						MP4_PRINT("write video fail\n");
						return false;
					}
				}
				else
				{
					size_t lenght = fwrite(audio->data(), 1, audio->size() * sizeof(stbl_information), audio_file);
					if (lenght != audio->size() * sizeof(stbl_information))
					{
						MP4_PRINT("write audio fail\n");
						return false;
					}
				}

				return true;
			}

			void record_information::write_vector_data(std::shared_ptr<std::vector<unsigned char> >& vector, unsigned int data)
			{
				unsigned int s_data = htonl(data);
				vector->insert(vector->end(), (unsigned char*)&s_data, (unsigned char*)&s_data + 4);
			}

			void record_information::video_record(RSFrameHead* rh, const char* data, frame_info info)
			{
				if (rh->EncodeType == RSVideoEncodeH264 || rh->EncodeType == RSVideoH264FFMPEG)
				{
					buf->insert(buf->end(), info.sps - 4, info.pps + info.pps_size);
				}
				else
				{
					buf->insert(buf->end(), info.vps - 4, info.pps + info.pps_size);
				}

				moov_info.parse(rh, (const char*)buf->data(), buf->size());

				video_type = last_video_type = rh->EncodeType;
				height = last_height = rh->VideoHead.Height;
				width = last_width = rh->VideoHead.Width;
				frameRate = rh->VideoHead.FrameRate;
			}

			void record_information::audio_record(RSFrameHead* rh, const char* data)
			{
				have_audio = true;
				if (rh->EncodeType == AAC)
				{
					audio_type = AAC;
					  
					//	hisi_head_size = 7;
					  
					//	hisi_head_size = 9;

					audioSpecificConfig = audioSpecificConfig | 0x1000;   
					switch (rh->AudioHead.SampleRate) // SampleRate 4byte
					{
					case(96000):
					{
						audioSpecificConfig = audioSpecificConfig | 0; //0x0
						break;
					}
					case(64000):
					{
						audioSpecificConfig = audioSpecificConfig | 0x0100; //0x2
						break;
					}
					case(44100):
					{
						audioSpecificConfig = audioSpecificConfig | 0x0200; //0x4
						break;
					}
					case(16000):
					{
						audioSpecificConfig = audioSpecificConfig | 0x0400; //0x8
						break;
					}
					case(8000):
					{
						audioSpecificConfig = audioSpecificConfig | 0x0580; //0xb
						break;
					}
					default:
					{
						audioSpecificConfig = audioSpecificConfig | 0x0580;
						break;
					}
					}

					switch (rh->AudioHead.Channels)   
					{
					case(1):
					{
						audioSpecificConfig = audioSpecificConfig | 0x0008; //0x1
						break;
					}
					case(2):
					{
						audioSpecificConfig = audioSpecificConfig | 0x0010; //0x2
						break;
					}
					case(4):
					{
						audioSpecificConfig = audioSpecificConfig | 0x0020; //0x4
						break;
					}
					default:
					{
						audioSpecificConfig = audioSpecificConfig | 0x0008;
						break;
					}
					}
				}
				else
				{
					if (rh->EncodeType == RSAudioEncodeG711A)
						audio_type = RSAudioEncodeG711A;
					else
						audio_type = RSAudioEncodeG711U;
						
					unsigned short* audio_pack = (unsigned short*)data;
					if (audio_pack[0] == 0x0100 && audio_pack[1] == (rh->AudioHead.PackLen - 4) >> 1)
						hisi_head_size = 4;
				}

				samplerate = rh->AudioHead.SampleRate;
				channels = rh->AudioHead.Channels;
			}

			void record_information::video_stbl_record(RSFrameHead* rh, unsigned int duration, unsigned int size)
			{
				segment_no++;
				if (rh->FrameType == RSIFrame)
					write_vector_data(video_stss, segment_no);

				stbl_information aa;
				aa.stts = duration;
				if (store_frame_head && is_change)
					aa.stsz = size + sizeof(RSFrameHead);
				else
					aa.stsz = size;
				aa.stco = data_offset;

				video->emplace_back(aa);
				if (video->size() == 130000)
				{
					write_file(write_video);
					video->clear();
				}

				if (store_frame_head)
					data_offset += size + sizeof(RSFrameHead);
				else
					data_offset += size;
			}

			void record_information::audio_stbl_record(RSFrameHead* rh, unsigned int duration)
			{
				audio_segment_no++;

				stbl_information aa;
				aa.stts = duration;
				aa.stsz = rh->FrameSize - hisi_head_size;
				aa.stco = data_offset;

				audio->emplace_back(aa);
				if (audio->size() == 130000)
				{
					write_file(write_audio);
					audio->clear();
				}

				if (store_frame_head)
					data_offset += (rh->FrameSize - hisi_head_size) + sizeof(RSFrameHead);
				else
					data_offset += (rh->FrameSize - hisi_head_size);
			}

		

			void correct_pts::reset()
			{
				frist = false;
				correct_diff = mmss_duration = record_Subtle = 0;
				pre_pts = 0;
			}

			unsigned int  correct_pts::calculate_duration(unsigned long long pts, unsigned int f_audio_duration )
			{
				if (!frist)   
				{
					frist = true;
					pre_pts = pts;
					if (f_audio_duration != 0)
					{
						correct_diff = f_audio_duration;
						mmss_duration += f_audio_duration;
					}
					else
					{
						correct_diff = frist_frame_duration;
						mmss_duration += frist_frame_duration;
					}

					return correct_diff;
				}

				if (pts >= pre_pts)
				{
					unsigned duration = (unsigned int)((pts + record_Subtle - pre_pts) / 1000);
					if (duration < max_pts_fiff)
					{
						record_Subtle = (unsigned long long)((pts + record_Subtle - pre_pts) % 1000);
						pre_pts = pts;
						correct_diff = duration;
						mmss_duration += duration;
						return duration;
					}
					MP4_PRINT("pts:%lld  pre_pts:%lld\n", pts, pre_pts);
				}

				pre_pts = pts;
				mmss_duration += correct_diff;
				return correct_diff;
			}
	}

		void muxer::reset()
		{
			_frist = true;
			_record.reset();
			_duration_video.reset();
			_duration_audio.reset();
		}

		void muxer::write_fourcc(const char* val)
		{
			unsigned int len = _write_pos - _buf->data();
			if ((_detail::buf_size - len) < 4)
			{
				if(!write_data_to_file((void*)(_buf->data()), len))
					return;
				_write_pos = _write_pos - len;
			}
			write_data(val, 4);
		}

		void muxer::write_data(const void* data, size_t length)
		{
			unsigned int len = _write_pos - _buf->data();
			if ((_detail::buf_size - len) < length)
			{
				if(!write_data_to_file((void*)(_buf->data()), len))
					return;
				_write_pos = _write_pos - len;
			}
			std::copy((char*)data, (char*)data + length, _write_pos);
			_write_pos += length;
		}

		void muxer::write_c_string(const char* str)
		{
			size_t length = strlen(str) + 1;
			unsigned int len = _write_pos - _buf->data();
			if ((_detail::buf_size - len) < length)
			{
				if(!write_data_to_file((void*)(_buf->data()), len))
					return;
				_write_pos = _write_pos - len;
			}
			write_data(str, length);
		}

		void muxer::write_ftyp()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("ftyp");
			write_fourcc("isom");   //major_brand
			write_byte((unsigned int)0x200);       //minor_version = 1
			write_fourcc("isom");   //compatible_brand
			write_fourcc("iso2");
			write_fourcc("avc1");
			write_fourcc("iso6");
			write_fourcc("mp41");
		}

		/* 
   
		record_size:                      16                              stts(8byte) stsz(4byte) stco(4byte)     I          _record.video_stss->size()
		h264: avcc size = 105(            ) + _record.moov_info.sps_size + _record.moov_info.pps_size
		h265: hevc size = 132(            ) + _record.moov_info.sps_size + _record.moov_info.pps_size + _record.moov_info.vps_size
		g711: stsd size = 52
		aac : stsd size = 91

		video:
		record_video_size = _record.segment_no * 16 + _record.video_stss->size()
		track size: 369(            ) + record_video_size + ( h264|| h265)
		mida size:  269(            ) + record_video_size + ( h264|| h265)
		minf size:  184(            ) + record_video_size + ( h264|| h265)
		stbl size:  120(            ) + record_video_size + ( h264|| h265)
		stsd size:  16(            )  + record_video_size + ( h264|| h265)

		audio
		record_audio_size = _record.audio_segment_no * 16;
		track size: 333(            ) + record_audio_size + (g711|| aac)
		mida size:  233(            ) + record_audio_size + (g711|| aac)
		minf size:  148(            ) + record_audio_size + (g711|| aac)
		stbl size:  88(            )  + record_audio_size + (g711|| aac)
		stsd size:  16(            )  + record_audio_size + (g711|| aac)

		moov size: video_track + audio_track + 116(mvhd size + 8)
		*/
		void muxer::write_moov()
		{
			unsigned int size = 0;
			if (_record.have_audio)
			{
				size += 818 + (_record.segment_no + _record.audio_segment_no) * 16 + _record.video_stss->size();
				if (_record.video_type == RSVideoEncodeH264 || _record.video_type == RSVideoH264FFMPEG)
					size += (105 + _record.moov_info.sps_size + _record.moov_info.pps_size);
				else
					size += (132 + _record.moov_info.sps_size + _record.moov_info.pps_size + _record.moov_info.vps_size);

				if (_record.audio_type == AAC)
					size += 91;
				else
					size += 52;
			}
			else
			{
				size += 485 + _record.segment_no * 16 + _record.video_stss->size();
				if (_record.video_type == RSVideoEncodeH264 || _record.video_type == RSVideoH264FFMPEG)
					size += (105 + _record.moov_info.sps_size + _record.moov_info.pps_size);
				else
					size += (132 + _record.moov_info.sps_size + _record.moov_info.pps_size + _record.moov_info.vps_size);
			}

			write_byte(size);
			write_fourcc("moov");

			write_mvhd();
			write_trak();
			if (_record.have_audio)
				write_audio_trak();
		}

		void muxer::write_mvhd()
		{
			write_byte((unsigned int)108);
			write_fourcc("mvhd");
			write_byte((unsigned int)0);  //version(8) + flags(24)

			write_byte((unsigned int)0);  //creation_time
			write_byte((unsigned int)0);  //modification_time
			write_byte((unsigned int)0x3E8);  //timescale
			write_byte((unsigned int)_duration_video.mmss_duration);   //duration

			write_byte((unsigned int)0x10000);  //rate
			write_byte((unsigned short)0x100);    //volume
			write_byte((unsigned short)0);        //reserved
			write_byte((unsigned int)0);		 //reserved
			write_byte((unsigned int)0);		 //reserved

			write_byte((unsigned int)0x10000);  //matrix[9]
			write_byte((unsigned int)0);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0x10000);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0x40000000);

			write_byte((unsigned int)0);  //pre_defined[6]
			write_byte((unsigned int)0);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0);
			write_byte((unsigned int)3);  //next_track_ID
		}

		void muxer::write_trak()
		{
			unsigned int size = 0;
			size += 369 + _record.segment_no * 16 + _record.video_stss->size();
			if (_record.video_type == RSVideoEncodeH264 || _record.video_type == RSVideoH264FFMPEG)
				size += (105 + _record.moov_info.sps_size + _record.moov_info.pps_size);
			else
				size += (132 + _record.moov_info.sps_size + _record.moov_info.pps_size + _record.moov_info.vps_size);
			write_byte(size);
			write_fourcc("trak");

			write_tkhd();
			write_mdia();
		}

		void muxer::write_tkhd()
		{
			write_byte((unsigned int)92);
			write_fourcc("tkhd");
			write_byte((unsigned int)7);  //version(8) + flags(24)

			write_byte((unsigned int)0);	  //creation_time
			write_byte((unsigned int)0);	  //modification_time
			write_byte((unsigned int)1);	  //track_ID
			write_byte((unsigned int)0);	  //reserved
			write_byte((unsigned int)_duration_video.mmss_duration);	  //duration

			write_byte((unsigned int)0);	  //reserved[2]
			write_byte((unsigned int)0);
			write_byte((unsigned short)0);	  //layer	 
			write_byte((unsigned short)0);	  //alternate_group
			write_byte((unsigned short)0);	  //volume
			write_byte((unsigned short)0);	  //reserved

			write_byte((unsigned int)0x10000);   //matrix[9]
			write_byte((unsigned int)0);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0x10000);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0x40000000);

			write_byte((unsigned short)_record.width);
			write_byte((unsigned short)0); //width 
			write_byte((unsigned short)_record.height);
			write_byte((unsigned short)0); //height
		}

		void muxer::write_mdia()
		{

			unsigned int size = 0;
			size += 269 + _record.segment_no * 16 + _record.video_stss->size();
			if (_record.video_type == RSVideoEncodeH264 || _record.video_type == RSVideoH264FFMPEG)
				size += (105 + _record.moov_info.sps_size + _record.moov_info.pps_size);
			else
				size += (132 + _record.moov_info.sps_size + _record.moov_info.pps_size + _record.moov_info.vps_size);
			write_byte(size);
			write_fourcc("mdia");

			write_mdhd();
			write_hdlr();
			write_minf();
		}

		void muxer::write_mdhd()
		{
			write_byte((unsigned int)32);
			write_fourcc("mdhd");
			write_byte((unsigned int)0); // version(8) + flags(24)

			write_byte((unsigned int)0); //creation_time
			write_byte((unsigned int)0); //modification_time
			write_byte((unsigned int)1000); //timescale

			write_byte((unsigned int)_duration_video.mmss_duration);      //duration
			write_byte((unsigned short)0x55C4); //pad(1) + language[3](5)
			write_byte((unsigned short)0);	   //pre_defined
		}

		void muxer::write_hdlr()
		{
			write_byte((unsigned int)45);
			write_fourcc("hdlr");
			write_byte((unsigned int)0); // version(8) + flags(24)

			write_byte((unsigned int)0); //pre_defined
			write_fourcc("vide"); //handler_type
			write_byte((unsigned int)0);     //reserved[3]
			write_byte((unsigned int)0);
			write_byte((unsigned int)0);

			write_c_string("VideoHandler"); //name
		}

		void muxer::write_minf()
		{
			unsigned int size = 0;
			size += 184 + _record.segment_no * 16 + _record.video_stss->size();
			if (_record.video_type == RSVideoEncodeH264 || _record.video_type == RSVideoH264FFMPEG)
				size += (105 + _record.moov_info.sps_size + _record.moov_info.pps_size);
			else
				size += (132 + _record.moov_info.sps_size + _record.moov_info.pps_size + _record.moov_info.vps_size);
			write_byte(size);
			write_fourcc("minf");

			write_vmhd();
			write_dinf();
			write_stbl();
		}

		void muxer::write_vmhd()
		{
			write_byte((unsigned int)20);
			write_fourcc("vmhd");
			write_byte((unsigned int)1); //version(8) + flags(24)

			write_byte((unsigned short)0); //graphicsmode
			write_byte((unsigned short)0); //opcolor[3]
			write_byte((unsigned short)0);
			write_byte((unsigned short)0);
		}

		void muxer::write_dinf()
		{
			write_byte((unsigned int)36);
			write_fourcc("dinf");
			write_dref();
		}

		void muxer::write_dref()
		{
			write_byte((unsigned int)28);
			write_fourcc("dref");
			write_byte((unsigned int)0); // version(8) + flags(24)

			write_byte((unsigned int)1); //entry_count
			write_url();
		}

		void muxer::write_url()
		{
			write_byte((unsigned int)12);
			write_fourcc("url ");
			write_byte((unsigned int)1);  // version(8) + flags(24)
		}

		void muxer::write_stbl()
		{
			unsigned int size = 0;
			size += 120 + _record.segment_no * 16 + _record.video_stss->size();
			if (_record.video_type == RSVideoEncodeH264 || _record.video_type == RSVideoH264FFMPEG)
				size += (105 + _record.moov_info.sps_size + _record.moov_info.pps_size);
			else
				size += (132 + _record.moov_info.sps_size + _record.moov_info.pps_size + _record.moov_info.vps_size);
			write_byte(size);
			write_fourcc("stbl");

			write_stsd();
			write_stts();
			write_stsc();
			write_stsz();
			write_stco();
			write_stss();
		}

		void muxer::write_stsd()
		{
			if (_record.video_type == RSVideoEncodeH264 || _record.video_type == RSVideoH264FFMPEG)
			{
				write_byte((unsigned int)(121 + _record.moov_info.sps_size + _record.moov_info.pps_size));
			}
			else
			{
				write_byte((unsigned int)(148 + _record.moov_info.sps_size + _record.moov_info.pps_size + _record.moov_info.vps_size));
			}

			write_fourcc("stsd");
			write_byte((unsigned int)0); // version(8) + flags(24)

			write_byte((unsigned int)1); //entry_count

			if (_record.video_type == RSVideoEncodeH264 || _record.video_type == RSVideoH264FFMPEG)
				write_avc1();
			else
				write_hev1();
		}

		void muxer::write_avc1()
		{
			write_byte((unsigned int)(105 + _record.moov_info.sps_size + _record.moov_info.pps_size));
			write_fourcc("avc1");
			write_byte((unsigned int)0); // version(8) + flags(24)
			write_byte((unsigned short)0);
			write_byte((unsigned short)1);

			write_byte((unsigned short)0);
			write_byte((unsigned short)0);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0);

			write_byte((unsigned short)_record.width);
			write_byte((unsigned short)_record.height);
			write_byte((unsigned int)0x480000);
			write_byte((unsigned int)0x480000);
			write_byte((unsigned int)0);
			write_byte((unsigned short)1);

			char compressor_name[32] = { '0' };
			write_data(compressor_name, sizeof(compressor_name));

			write_byte((unsigned short)0x18);
			write_byte((unsigned short)0xffff);

			write_avcC();
		}

		void muxer::write_avcC()
		{
			write_byte((unsigned int)(19 + _record.moov_info.sps_size + _record.moov_info.pps_size));
			write_fourcc("avcC");

			*_write_pos++ = (char)1;
			write_data(_record.moov_info.sps + 1, 3);
			write_byte((unsigned short)0xffe1);

			write_byte((unsigned short)_record.moov_info.sps_size);
			write_data(_record.moov_info.sps, _record.moov_info.sps_size);
			*_write_pos++ = (char)1;
			write_byte((unsigned short)_record.moov_info.pps_size);
			write_data(_record.moov_info.pps, _record.moov_info.pps_size);
		}

		void muxer::write_hev1()
		{
			write_byte((unsigned int)(132 + _record.moov_info.sps_size + _record.moov_info.pps_size + _record.moov_info.vps_size));
			write_fourcc("hvc1");
			write_byte((unsigned int)0); // version(8) + flags(24)
			write_byte((unsigned short)0);
			write_byte((unsigned short)1);

			write_byte((unsigned short)0);
			write_byte((unsigned short)0);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0);

			write_byte((unsigned short)_record.width);
			write_byte((unsigned short)_record.height);
			write_byte((unsigned int)0x480000);
			write_byte((unsigned int)0x480000);
			write_byte((unsigned int)0);
			write_byte((unsigned short)1);

			char compressor_name[32] = { '0' };
			write_data(compressor_name, sizeof(compressor_name));
			write_byte((unsigned short)0x18);
			write_byte((unsigned short)0xffff);

			write_hvcC();
		}

		void muxer::write_hvcC()
		{
			write_byte((unsigned int)(46 + _record.moov_info.sps_size + _record.moov_info.pps_size + _record.moov_info.vps_size));
			write_fourcc("hvcC");

			*_write_pos++ = (char)1;
			// write_byte((unsigned int)0x01600000);
			// write_byte((unsigned int)0x00900000);
			// write_byte((unsigned int)0x00000078);
			// write_byte((unsigned int)0xf000fcfd);
			// write_byte((unsigned int)0xf8f80000);
			// write_byte((unsigned short)0x0f04);
			write_byte((unsigned int)0x02000000);
			write_byte((unsigned int)0x04b00000);
			write_byte((unsigned int)0x0000007b);
			write_byte((unsigned int)0xf000fcfd);
			write_byte((unsigned int)0xfafa0000);
			write_byte((unsigned short)0x0f03);


			write_byte((unsigned char)0x20);
			write_byte((unsigned short)0x0001);
			write_byte((unsigned short)_record.moov_info.vps_size);
			write_data(_record.moov_info.vps, _record.moov_info.vps_size);

			write_byte((unsigned char)0x21);
			write_byte((unsigned short)0x0001);
			write_byte((unsigned short)_record.moov_info.sps_size);
			write_data(_record.moov_info.sps, _record.moov_info.sps_size);

			write_byte((unsigned char)0x22);
			write_byte((unsigned short)0x0001);
			write_byte((unsigned short)_record.moov_info.pps_size);
			write_data(_record.moov_info.pps, _record.moov_info.pps_size);
		}

		void muxer::write_stts()
		{
			write_byte((unsigned int)(_record.segment_no * 8 + 16));
			write_fourcc("stts");
			write_byte((unsigned int)0);  // version(8) + flags(24)

			write_byte((unsigned int)_record.segment_no);  //sample_count

			_detail::stbl_information buf[1000];
			while (1)
			{
				size_t lenght = fread(&buf, 1, sizeof(_detail::stbl_information) * 1000, _record.video_file);
				for (unsigned int i = 0; i < lenght / sizeof(_detail::stbl_information); ++i)
				{
					write_byte((unsigned int)1);
					write_byte((unsigned int)buf[i].stts);
				}

				if (lenght != sizeof(_detail::stbl_information) * 1000)
					break;
			}
			fseek(_record.video_file, 0, SEEK_SET);
		}

		void muxer::write_stsc()
		{
			write_byte(28);
			write_fourcc("stsc");
			write_byte((unsigned int)0);  // version(8) + flags(24)

			write_byte((unsigned int)1);  //entry_count;
			write_byte((unsigned int)1);
			write_byte((unsigned int)1);
			write_byte((unsigned int)1);
		}

		void muxer::write_stsz()
		{
			write_byte((unsigned int)(_record.segment_no * 4 + 20));
			write_fourcc("stsz");
			write_byte((unsigned int)0);  // version(8) + flags(24)

			write_byte((unsigned int)0);  //sample_size;
			write_byte((unsigned int)_record.segment_no);  //sample_count

			_detail::stbl_information buf[1000];
			while (1)
			{
				size_t lenght = fread(&buf, 1, sizeof(_detail::stbl_information) * 1000, _record.video_file);
				for (unsigned int i = 0; i < lenght / sizeof(_detail::stbl_information); ++i)
				{		
					write_byte((unsigned int)buf[i].stsz);
				}

				if (lenght != sizeof(_detail::stbl_information) * 1000)
					break;
			}
			fseek(_record.video_file, 0, SEEK_SET);
		}

		void muxer::write_stco()
		{
			write_byte((unsigned int)(_record.segment_no * 4 + 16));
			write_fourcc("stco");
			write_byte((unsigned int)0);  // version(8) + flags(24)

			write_byte((unsigned int)_record.segment_no);  //sample_count

			_detail::stbl_information buf[1000];
			while (1)
			{
				size_t lenght = fread(&buf, 1, sizeof(_detail::stbl_information) * 1000, _record.video_file);
				for (unsigned int i = 0; i < lenght / sizeof(_detail::stbl_information); ++i)
				{
					write_byte((unsigned int)buf[i].stco);
				}

				if (lenght != sizeof(_detail::stbl_information) * 1000)
					break;
			}
			fseek(_record.video_file, 0, SEEK_SET);
		}

		void muxer::write_stss()
		{
			write_byte((unsigned int)(_record.video_stss->size() + 16));
			write_fourcc("stss");
			write_byte((unsigned int)0);  // version(8) + flags(24)

			write_byte((unsigned int)_record.video_stss->size() / 4);  //sample_count
			if ((unsigned int)(_detail::buf_size - (_write_pos - _buf->data())) < _record.video_stss->size())
			{
				write_data_to_file((void*)(_buf->data()), _write_pos - _buf->data());
				_write_pos = _buf->data();
			}
			write_data(_record.video_stss->data(), _record.video_stss->size());
		}

		void muxer::write_audio_trak()
		{
			unsigned int size = 0;
			if (_record.audio_type == AAC)
				size += 333 + _record.audio_segment_no * 16 + 91; // size 
			else
				size += 333 + _record.audio_segment_no * 16 + 52;
			write_byte(size);
			write_fourcc("trak");

			write_audio_tkhd();
			write_audio_mdia();
		}

		void muxer::write_audio_tkhd()
		{
			write_byte((unsigned int)92); // size
			write_fourcc("tkhd");
			write_byte((unsigned int)7);  //version(8) + flags(24)

			write_byte((unsigned int)0);	  //creation_time
			write_byte((unsigned int)0);	  //modification_time
			write_byte((unsigned int)2);	  //track_ID
			write_byte((unsigned int)0);	  //reserved
			write_byte((unsigned int)_duration_audio.mmss_duration);	  //duration

			write_byte((unsigned int)0);	  //reserved[2]
			write_byte((unsigned int)0);
			write_byte((unsigned short)0);	  //layer	 
			write_byte((unsigned short)1);	  //alternate_group
			write_byte((unsigned short)0x100);	//volume
			write_byte((unsigned short)0);	  //reserved

			write_byte((unsigned int)0x10000);   //matrix[9]
			write_byte((unsigned int)0);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0x10000);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0x40000000);


			write_byte((unsigned int)0); //width 
			write_byte((unsigned int)0); //height
		}

		void muxer::write_audio_mdia()
		{
			unsigned int size = 0;
			if (_record.audio_type == AAC)
				size += 233 + _record.audio_segment_no * 16 + 91; // 
			else
				size += 233 + _record.audio_segment_no * 16 + 52;
			write_byte(size);
			write_fourcc("mdia");

			write_audio_mdhd();
			write_audio_hdlr();
			write_audio_minf();
		}

		void muxer::write_audio_mdhd()
		{
			write_byte((unsigned int)32);
			write_fourcc("mdhd");
			write_byte((unsigned int)0); // version(8) + flags(24)

			write_byte((unsigned int)0); //creation_time
			write_byte((unsigned int)0); //modification_time
			write_byte((unsigned int)1000);	//timescale
			write_byte((unsigned int)_duration_audio.mmss_duration);      //duration
			write_byte((unsigned short)0x55C4); //pad(1) + language[3](5)
			write_byte((unsigned short)0);	   //pre_defined
		}

		void muxer::write_audio_hdlr()
		{
			write_byte((unsigned int)45);
			write_fourcc("hdlr");
			write_byte((unsigned int)0); // version(8) + flags(24)

			write_byte((unsigned int)0); //pre_defined
			write_fourcc("soun"); //handler_type
			write_byte((unsigned int)0);     //reserved[3]
			write_byte((unsigned int)0);
			write_byte((unsigned int)0);

			write_c_string("SoundHandler"); //name
		}

		void muxer::write_audio_minf()
		{
			unsigned int size = 0;
			if (_record.audio_type == AAC)
				size += 148 + _record.audio_segment_no * 16 + 91; // 148 
			else
				size += 148 + _record.audio_segment_no * 16 + 52;
			write_byte(size);
			write_fourcc("minf");

			write_audio_smhd();
			write_audio_dinf();
			write_audio_stbl();
		}

		void muxer::write_audio_smhd()
		{
			write_byte((unsigned int)16);
			write_fourcc("smhd");
			write_byte((unsigned int)0); // version(8) + flags(24)

			write_byte((unsigned short)0); // int(16) balance = 0;
			write_byte((unsigned short)0); // int(16) reserved = 0; 
		}

		void muxer::write_audio_dinf()
		{
			write_byte((unsigned int)36);
			write_fourcc("dinf");
			write_audio_dref();
		}

		void muxer::write_audio_dref()
		{
			write_byte((unsigned int)28);
			write_fourcc("dref");
			write_byte((unsigned int)0); // version(8) + flags(24)

			write_byte((unsigned int)1); //entry_count
			write_audio_url();
		}

		void muxer::write_audio_url()
		{
			write_byte((unsigned int)12);

			write_fourcc("url ");
			write_byte((unsigned int)1);  // version(8) + flags(24)
		}

		void muxer::write_audio_stbl()
		{
			unsigned int size = 0;
			if (_record.audio_type == AAC)
				size += 88 + _record.audio_segment_no * 16 + 91; // 91:aac stsd size  (record.audio_segment_no(����Ƶ֡��) * 16(��¼һ֡16byte)) 88:�̶���С
			else
				size += 88 + _record.audio_segment_no * 16 + 52;
			write_byte(size);
			write_fourcc("stbl");

			write_audio_stsd();
			write_audio_stts();
			write_audio_stsc();
			write_audio_stsz();
			write_audio_stco();
		}

		void muxer::write_audio_stsd()
		{
			if (_record.audio_type == AAC)
				write_byte((unsigned int)91);
			else
				write_byte((unsigned int)52);
			write_fourcc("stsd");
			write_byte((unsigned int)0); // version(8) + flags(24)

			write_byte((unsigned int)1); //entry_count
			write_audio_type();
		}

		void muxer::write_audio_type()
		{
			if (_record.audio_type == AAC) //size aac��39byte
				write_byte((unsigned int)75);
			else
				write_byte((unsigned int)36);

			if (_record.audio_type == AAC)
				write_fourcc("mp4a");
			else if (_record.audio_type == RSAudioEncodeG711A)
				write_fourcc("alaw");
			else
				write_fourcc("ulaw");

			write_byte((unsigned int)0); // version(8) + flags(24)
			write_byte((unsigned short)0);
			write_byte((unsigned short)1); //data_reference_index

			write_byte((unsigned int)0); //int(32)[2] reserved = 0;
			write_byte((unsigned int)0);
			write_byte((unsigned short)_record.channels); //int(16) channelcount = 2;
			write_byte((unsigned short)16); // int(16) samplesize = 16;

			write_byte((unsigned short)0); //pre_defined = 0;
			write_byte((unsigned short)0); //reserved = 0 ;

			write_byte((unsigned short)_record.samplerate); //samplerate 
			write_byte((unsigned short)0);

			if (_record.audio_type == AAC)
				write_audio_esds();
		}

		void muxer::write_audio_esds()
		{
			write_byte((unsigned int)39); //size
			write_fourcc("esds");
			write_byte((unsigned int)0);

			write_byte((unsigned short)0x319);
			write_byte((unsigned short)0);

			write_byte((unsigned short)4);
			write_byte((unsigned short)0x1140);
			write_byte((unsigned short)0x1500);
			write_byte((unsigned short)0x1800);
			write_byte((unsigned int)0);
			write_byte((unsigned int)0xfa00);

			write_byte((unsigned short)0x0502);
			write_byte((unsigned short)_record.audioSpecificConfig);
			write_byte((unsigned char)0x06);
			write_byte((unsigned short)0x0102);
		}

		void muxer::write_audio_stts()
		{
			write_byte((unsigned int)(_record.audio_segment_no * 8 + 16));
			write_fourcc("stts");
			write_byte((unsigned int)0);  // version(8) + flags(24)

			write_byte((unsigned int)_record.audio_segment_no);  //sample_count

			_detail::stbl_information buf[1000];
			while (1)
			{
				size_t lenght = fread(&buf, 1, sizeof(_detail::stbl_information) * 1000, _record.audio_file);
				for (unsigned int i = 0; i < lenght / sizeof(_detail::stbl_information); ++i)
				{
					write_byte((unsigned int)1);
					write_byte((unsigned int)buf[i].stts);
				}

				if (lenght != sizeof(_detail::stbl_information) * 1000)
					break;
			}
			fseek(_record.audio_file, 0, SEEK_SET);
		}

		void muxer::write_audio_stsc()
		{
			write_byte((unsigned int)28); //size  4 * 7
			write_fourcc("stsc");
			write_byte((unsigned int)0);  // version(8) + flags(24)

			write_byte((unsigned int)1);  //entry_count;
			write_byte((unsigned int)1);
			write_byte((unsigned int)1);
			write_byte((unsigned int)1);
		}

		void muxer::write_audio_stsz()
		{
			write_byte((unsigned int)(_record.audio_segment_no * 4 + 20)); //size
			write_fourcc("stsz");
			write_byte((unsigned int)0);  // version(8) + flags(24)

			write_byte((unsigned int)0);  //sample_size;
			write_byte((unsigned int)_record.audio_segment_no);  //sample_count

			_detail::stbl_information buf[1000];
			while (1)
			{
				size_t lenght = fread(&buf, 1, sizeof(_detail::stbl_information) * 1000, _record.audio_file);
				for (unsigned int i = 0; i < lenght / sizeof(_detail::stbl_information); ++i)
				{
					write_byte((unsigned int)buf[i].stsz);
				}

				if (lenght != sizeof(_detail::stbl_information) * 1000)
					break;
			}
			fseek(_record.audio_file, 0, SEEK_SET);
		}

		void muxer::write_audio_stco()
		{
			write_byte((unsigned int)(_record.audio_segment_no * 4 + 16)); //size
			write_fourcc("stco");
			write_byte((unsigned int)0);  // version(8) + flags(24)

			write_byte((unsigned int)_record.audio_segment_no);  //sample_count

			_detail::stbl_information buf[1000];
			while (1)
			{
				size_t lenght = fread(&buf, 1, sizeof(_detail::stbl_information) * 1000, _record.audio_file);
				for (unsigned int i = 0; i < lenght / sizeof(_detail::stbl_information); ++i)
				{
					write_byte((unsigned int)buf[i].stco);
				}

				if (lenght != sizeof(_detail::stbl_information) * 1000)
					break;
			}
			fseek(_record.audio_file, 0, SEEK_SET);
		}

		void muxer::write_nual_frame()
		{
			std::array<char, 4> vps_buf;
			std::array<char, 4> pps_buf;
			std::array<char, 4> sps_buf;

			if (_frame_info.vps && !(_rh->EncodeType == RSVideoEncodeH264 || _rh->EncodeType == RSVideoH264FFMPEG))
			{
				unsigned int s_vps = htonl((unsigned int)_frame_info.vps_size);
				std::copy((char*)&s_vps, (char*)&s_vps + 4, vps_buf.data());

				_datas->emplace_back(hl::shared_buffer(vps_buf.data(), vps_buf.size()));
				_datas->emplace_back(hl::shared_buffer(_frame_info.vps, _frame_info.vps_size));
			}

			if (_frame_info.sps)
			{
				unsigned int s_sps = htonl((unsigned int)_frame_info.sps_size);
				std::copy((char*)&s_sps, (char*)&s_sps + 4, sps_buf.data());

				_datas->emplace_back(hl::shared_buffer(sps_buf.data(), sps_buf.size()));
				_datas->emplace_back(hl::shared_buffer(_frame_info.sps, _frame_info.sps_size));
			}

			if (_frame_info.pps)
			{
				unsigned int s_pps = htonl((unsigned int)_frame_info.pps_size);
				std::copy((char*)&s_pps, (char*)&s_pps + 4, pps_buf.data());

				_datas->emplace_back(hl::shared_buffer(pps_buf.data(), pps_buf.size()));
				_datas->emplace_back(hl::shared_buffer(_frame_info.pps, _frame_info.pps_size));
			}

			if (_frame_info.pic.size() != 0)
			{
				unsigned int i = 0;
				std::for_each(_frame_info.pic.begin(), _frame_info.pic.end(), [this, &i](hl::shared_buffer it)
					{					
						std::array<char, 4> pic_buf;
						unsigned int s_pic = htonl((unsigned int)it.size());
						if (++i == _frame_info.pic.size() && _record.store_frame_head && _record.is_change)
						{
							s_pic = htonl((unsigned int)it.size() + sizeof(RSFrameHead));
						}
						std::copy((char*)&s_pic, (char*)&s_pic + 4, pic_buf.data());

						_datas->emplace_back(hl::shared_buffer(pic_buf.data(), pic_buf.size()));
						_datas->emplace_back(hl::shared_buffer(it));
					});
			}
		}

		bool muxer::write_data_to_file(void* data, size_t size, bool is_seek)
		{
			if (_file)
			{
				if (is_seek)
					fseek(_file, _detail::mdat_offset, SEEK_SET);
				size_t lenght = fwrite((const char*)data, 1, size, _file);
				if (lenght != size)
				{
					MP4_PRINT("write frame fail\n");
					return false;
				}
			}
			else
			{
				MP4_PRINT("write frame fail, file by close\n");
				return false;
			}

			return true;
		}

		int muxer::A_frame_handle()
		{
#ifdef SUPPORT_AUDIO_G726
			if(_rh->EncodeType == G726_16KBPS || _rh->EncodeType == 0x24/*MEDIA_G726_16KBPS*/ || _rh->EncodeType == G726_32KBPS || _rh->EncodeType == 0x26/*MEDIA_G726_32KBPS*/)
			{
				std::shared_ptr<std::vector<char> > buf = std::make_shared<std::vector<char> >();
				buf = _encode_audio.g726_g711a(_rh, _frame_data);
				if(!buf)
				{
					MP4_PRINT("no support audio frame\n");
					return -1;
				}

				memcpy(&_audio_rh, _rh, sizeof(RSFrameHead));
				_rh = &_audio_rh;
				_rh->FrameSize = buf->size();
				_rh->EncodeType = RSAudioEncodeG711A;
				_frame_data = buf->data();
			}
#endif		
			if (!_duration_audio.frist)
			{
				_record.audio_record(_rh, _frame_data);
				//MP4_PRINT("first: audio_type=%d\n", _record.audio_type);
			}

			if (_rh->EncodeType != _record.audio_type)
			{
				//MP4_PRINT("diff!!! audio_type=%d\n", _rh->EncodeType);
				MP4_PRINT("The audio encoding type has been changed. time is %lld\n", _rh->Time);
				_record.audio_type = _rh->EncodeType;
				//return 1;
			}

			_record.audio_stbl_record(_rh, _duration_audio.calculate_duration(_rh->Pts, _duration_audio.frist ? 0 : _duration_video.mmss_duration));

			if (!write_data_to_file((void*)(_frame_data + _record.hisi_head_size), _rh->FrameSize - _record.hisi_head_size))
				return -1;

			if (_record.store_frame_head)
			{
				if (!write_data_to_file(_rh, sizeof(RSFrameHead)))
					return -1;
			}

			return 0;
		}

		int muxer::V_frame_handle()
		{
			if(!(_rh->EncodeType == RSVideoEncodeH264 || _rh->EncodeType == RSVideoH264FFMPEG || _rh->EncodeType == RSVideoEncodeH265 || _rh->EncodeType == RSVideoH265FFMPEG))	
			{
				MP4_PRINT("no support video frame\n");
				return -1;
			}

			if (!_frame_info.parse(_rh, _frame_data))
				return -1;

			if (!_duration_video.frist)
			{
				write_ftyp();
				write_byte((unsigned int)0);
				write_fourcc("mdat");
				unsigned int len = _write_pos - _buf->data();
				_write_pos = _write_pos - len;
				_record.data_offset += len;
				_datas->emplace_back(hl::shared_buffer(_buf->data(), len));
				_record.video_record(_rh, _frame_data, _frame_info);
			}

			if (_rh->EncodeType != _record.last_video_type || _rh->VideoHead.Height != _record.last_height || _rh->VideoHead.Width != _record.last_width)
			{
				MP4_PRINT("The encoding type has been changed. time is %lld\n", _rh->Time);
				_record.is_change = true;
				_record.last_video_type = _rh->EncodeType;
				_record.last_height = _rh->VideoHead.Height;
				_record.last_width = _rh->VideoHead.Width;
				//return 1;
			}

			_record.video_stbl_record(_rh, _duration_video.calculate_duration(_rh->Pts), _frame_info.get_nals_size());

			write_nual_frame();

			bool write_result = true;
			std::for_each(_datas->begin(), _datas->end(), [=, &write_result](hl::shared_buffer it) {
				if (!write_data_to_file((void*)it.data(), it.size()))
				{
					write_result = false;
					return;
				}
				});
			if (!write_result)
				return -1;

			if (_record.store_frame_head)
			{
				if (!write_data_to_file(_rh, sizeof(RSFrameHead)))
					return -1;
			}

			return 0;
		}
		muxer::muxer()
		{
			_buf->reserve(_detail::buf_size);
			_write_pos = _buf->data();
		}

		bool muxer::start(const std::string& path_with_filename, const std::string& path1, bool store_frame_head)  
		{
#ifdef _MSC_VER
#else
			HL_CALL_STACK_FRAME_LINE();
#endif
			reset();
			_record.store_frame_head = store_frame_head;
			if (!_record.open_file(path1))
				return false;

			_file = fopen(path_with_filename.c_str(), "wb+");
			if (!_file)
			{
				MP4_PRINT("%s file open error", path_with_filename.c_str());
				return false;
			}

			return true;
		}

		int muxer::write_frame(const void* data, size_t size)
		{
#ifdef _MSC_VER
#else
			HL_CALL_STACK_FRAME_LINE();
#endif
			if (NULL == data || size <= sizeof(RSFrameHead) || size > _detail::max_size)
			{
				MP4_PRINT("data is error\n");
				return -1;
			}

			_rh = (RSFrameHead*)data;
			_frame_data = (const char*)data + sizeof(RSFrameHead);
			_datas->clear();

			if (_frist)
			{
				if (_rh->FrameType != RSIFrame)
				{
					MP4_PRINT("The first frame is't frame I\n");
					return 0;
				}

				_frist = false;
			}
			//MP4_PRINT("frameno:%d\tframetype:%c\tsize:%d\tpts:%lld\t\n", _rh->FrameNo, _rh->FrameType, _rh->FrameSize, _rh->Pts);
			if (_rh->FrameType == RSAFrame)
				return A_frame_handle();
			else
				return V_frame_handle();
		}

		bool muxer::stop()
		{
#ifdef _MSC_VER
#else
			HL_CALL_STACK_FRAME_LINE();
#endif
			auto close_file = [this]() {
				if (_record.video_file)
				{
					fclose(_record.video_file);
					_record.video_file = NULL;
				}
				if (_record.audio_file)
				{
					fclose(_record.audio_file);
					_record.audio_file = NULL;
				}
				if (_file)
				{
					fclose(_file);
					_file = NULL;
				}
			};

			if (!_record.write_file(_record.all))
			{
				close_file();
				return false;
			}

			fseek(_file, 0, SEEK_CUR);
			write_moov();
			unsigned int len = _write_pos - _buf->data();
			_write_pos = _write_pos - len;
			if (!write_data_to_file((void*)(_buf->data()), len))
			{
				close_file();
				return false;
			}

			unsigned int size = htonl(_record.data_offset - _detail::mdat_offset);
			if (!write_data_to_file((void*)(&size), sizeof(size), true))
			{
				close_file();
				return false;
			}

			close_file();
			_record.delete_temporary_file();
			MP4_PRINT("mp4 packups stop\n");
			return true;
		}
}
