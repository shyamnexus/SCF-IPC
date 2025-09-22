#pragma once
#include <boost/date_time.hpp>
#include <boost/typeof/typeof.hpp>
#include <boost/asio/buffer.hpp>
#include <boost/format.hpp>
#include <boost/enable_shared_from_this.hpp>

#include <hl/smart_buffer.h>
#include <vector>
#include <rs_common/RSFrame.h>
#include <rs_buffer/rs_buffer.h>

#include <mp4_download/g711_aac.h>
#include <mp4_download/get_frame.h>

#include <string.h>

#include <time.h>
#ifdef WIN32
#include <windows.h>
#else
#include <sys/time.h>
#endif

#include "usermanage.h"

#define DOWNLOAD_MP4_BUG 0

namespace download
{
	struct frame_info
	{
		RSFrameHead* head;
		const char* data;

		const char* vps;
		size_t vps_size;
		const char* sps;
		size_t sps_size;
		const char* pps;
		size_t pps_size;std::vector<hl::shared_buffer> pic;

		frame_info()
		{
			tidy();
		}

		~frame_info()
		{

		}

		void tidy()
		{
			head = NULL;
			data = vps = sps = pps = NULL;
			vps_size = sps_size = pps_size = 0;		
			pic.clear();
		}

		unsigned int get_nals_size()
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

		bool set_h265_nal(const char* nal, const char* nal_end)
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
			}

			return true;
		}

		bool set_h264_nal(const char* nal, const char* nal_end)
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

		bool parse()
		{
			unsigned int frame_size = head->FrameSize;
			if (frame_size > 10 * 1024 * 1024)
			{
				printf("[record_service] frame_size error %u\n", frame_size);
				return false;
			}

			const char* p = data;
			const char* p_end = data + frame_size;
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
						if (head->EncodeType == RSVideoEncodeH264 || head->EncodeType == RSVideoH264FFMPEG)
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
						if (head->EncodeType == RSVideoEncodeH264 || head->EncodeType == RSVideoH264FFMPEG)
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
				if (head->EncodeType == RSVideoEncodeH264 || head->EncodeType == RSVideoH264FFMPEG)
				{
					if (!set_h264_nal(nal, p))
						return false;

					if (head->FrameType == 'I' && (!sps || !pps))
					{
						printf("[record_service] frame no sps || pps\n");
						return false;
					}
				}
				else
				{
					if (!set_h265_nal(nal, p))
						return false;

					if (head->FrameType == 'I' && (!vps || !sps || !pps))
					{
						printf("[record_service] frame no vps || sps || pps\n");
						return false;
					}
				}
			}

			if (pic.size() == 0)
			{
				printf("[record_service] frame no pic\n");
				return false;
			}
			return true;
		}

		void set_frame(const RSFrameHead* frame_head, const char* frame_buf)
		{
			tidy();
			head = (RSFrameHead*)frame_head;
			if (!frame_head)
				return;

			data = frame_buf;
		}
	};

	class producer : public hl::strand::cpu, public std::enable_shared_from_this<producer>
	{
		char* _write_pos;
		char _vps_buf[4];
		char _pps_buf[4];
		char _sps_buf[4];
		char _pic_buf[4];
		const char* _frame_data;
		std::vector<char> _buf;
		bool _is_change;
		bool _dead;
		bool _frist;
		bool _str;
		bool _have_audio{ false };
#if FMP4_BUG
		FILE* _file;
#endif
		RSFrameHead* _rh;
		RSFrameHead _rh_aac;
		RSFrameHead* _i_rh;
		frame_info _frame_info;
		time_t last_t;
		const char* _i_data;
		char* _seg_buf;
		unsigned int _duration_video;
		unsigned int _duration_audio;
		unsigned long long _data_offset;
		unsigned long long _record_Pts_video;
		unsigned long long _record_Pts_audio;
		unsigned long long _record_Subtle_video;
		unsigned long long _record_Subtle_audio;
		unsigned int _segment_no;
		unsigned int _mmss_video;
		unsigned int _recode_mmss_video;
		unsigned int _mmss_audio;
		unsigned int _recode_mmss_audio;
		unsigned int _frame_type;
		unsigned int _mute_count;
		unsigned short _last_width;
		unsigned short _last_height;
		unsigned char _video_type;

		hl::shared_buffer _sb1;
#ifdef SUPPORT_AAC
		std::shared_ptr<pcm_aac> _pcm_aac;
#endif
		encode_audio _encode_audio;
		std::shared_ptr<download::frame_producer> _frame_producer;
		hl::strand::callback<void(const std::shared_ptr<std::vector<unsigned char> >&)> _on_pic_cb;

		std::shared_ptr<std::vector<unsigned char> > _datas;
		std::vector<unsigned char> _audio_datas;

		std::shared_ptr<std::vector<unsigned char> > _video_trun;
		std::shared_ptr<std::vector<unsigned char> > _audio_trun;

		bool parse_and_get_frame()
		{
			_frame_info.set_frame(_rh, _frame_data);
			if (!_frame_info.head)
				return true;

			if (!_frame_info.parse())
				return false;

			return true;
		}

		void on_write_internal(const RSFrameHead* frame_head, const char* frame_buf)
		{

			//if (!parse_and_get_frame())
			//{
			//	return;
			//}

			if (_rh->EncodeType == RSVideoEncodeH264 || _rh->EncodeType == RSVideoH264FFMPEG)
			{
				write_h264_frame(frame_head, frame_buf);
				return;
			}
			else
			{
				write_h265_frame(frame_head, frame_buf);
				return;
			}

		}

		static void write_b32(char*& write_pos, unsigned int val)
		{
			const char* p = (const char*)&val + 3;
			*write_pos++ = *p--;
			*write_pos++ = *p--;
			*write_pos++ = *p--;
			*write_pos++ = *p--;
		}

		static void write_b64(char*& write_pos, unsigned long long val)
		{
			const char* p = (const char*)&val + 7;
			*write_pos++ = *p--;
			*write_pos++ = *p--;
			*write_pos++ = *p--;
			*write_pos++ = *p--;
			*write_pos++ = *p--;
			*write_pos++ = *p--;
			*write_pos++ = *p--;
			*write_pos++ = *p--;
		}

		struct auto_fill_size
		{
			char* _old_pos;
			char** _write_pos;
			auto_fill_size(char*& write_pos) : _old_pos(write_pos), _write_pos(&write_pos)
			{
				*_write_pos += 4;
			}
			~auto_fill_size()
			{
				write_b32(_old_pos, (unsigned int)(*_write_pos - _old_pos));
			}
		};

		void write_b64(unsigned long long val)
		{
			write_b64(_write_pos, val);
		}

		void write_b32(unsigned int val)
		{
			write_b32(_write_pos, val);
		}

		void write_b16(unsigned short val)
		{
			const char* p = (const char*)&val + 1;
			*_write_pos++ = *p--;
			*_write_pos++ = *p--;
		}

		void write_b8(unsigned short val)
		{
			const char* p = (const char*)&val;
			*_write_pos++ = *p--;
		}

		void write_fourcc(const char* val)
		{
			//*(int*)_write_pos = *(const int*)val;
			//_write_pos += 4;
			write_data(val, 4);
		}

		void write_data(const void* data, size_t len)
		{
			if (len >= 100000)
			{
				printf("[record_service] frame very size\n");
				return;
			}
			
			memcpy(_write_pos, data, len);
			_write_pos += len;
		}

		void write_c_string(const char* str)
		{
			size_t len = strlen(str) + 1;
			write_data(str, len);
		}

		void write_ftyp()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("ftyp");
			write_fourcc("isom");   //major_brand
			write_b32(0x200);       //minor_version = 1
			write_fourcc("isom");   //compatible_brand
			write_fourcc("iso2");
			write_fourcc("avc1");
			write_fourcc("iso6");
			write_fourcc("mp41");
		}

		void write_moov()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("moov");

			write_mvhd();
			write_trak();
			write_audio_trak();
			write_mvex();
			write_udta();
		}

		void write_mvhd()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("mvhd");
			write_b32(0);  //version(8) + flags(24)

			write_b32(0);  //creation_time
			write_b32(0);  //modification_time
			write_b32(0x3E8);  //timescale
			write_b32(0);   //duration

			write_b32(0x10000);  //rate
			write_b16(0x100);    //volume
			write_b16(0);        //reserved
			write_b32(0);		 //reserved
			write_b32(0);		 //reserved

			write_b32(0x10000);  //matrix[9]
			write_b32(0);
			write_b32(0);
			write_b32(0);
			write_b32(0x10000);
			write_b32(0);
			write_b32(0);
			write_b32(0);
			write_b32(0x40000000);

			write_b32(0);  //pre_defined[6]
			write_b32(0);
			write_b32(0);
			write_b32(0);
			write_b32(0);
			write_b32(0);

			write_b32(0xffffffff);  //next_track_ID
			//write_b32(3);  //next_track_ID
		}

		void write_trak()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("trak");

			write_tkhd();
			write_mdia();
		}

		void write_tkhd()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("tkhd");
			write_b32(7);  //version(8) + flags(24)

			write_b32(0);	  //creation_time
			write_b32(0);	  //modification_time
			write_b32(1);	  //track_ID
			write_b32(0);	  //reserved
			write_b32(0);	  //duration

			write_b32(0);	  //reserved[2]
			write_b32(0);
			write_b16(0);	  //layer	 
			write_b16(0);	  //alternate_group
			write_b16(0);	  //volume
			write_b16(0);	  //reserved

			write_b32(0x10000);   //matrix[9]
			write_b32(0);
			write_b32(0);
			write_b32(0);
			write_b32(0x10000);
			write_b32(0);
			write_b32(0);
			write_b32(0);
			write_b32(0x40000000);

			write_b16(_rh->VideoHead.Width);
			write_b16(0); //width 
			write_b16(_rh->VideoHead.Height);
			write_b16(0); //height
		}

		void write_mdia()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("mdia");

			write_mdhd();
			write_hdlr();
			write_minf();
		}

		void write_mdhd()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("mdhd");
			write_b32(0); // version(8) + flags(24)

			write_b32(0); //creation_time
			write_b32(0); //modification_time
			write_b32(1000); //timescale

			write_b32(0);      //duration
			write_b16(0x55C4); //pad(1) + language[3](5)
			write_b16(0);	   //pre_defined
		}

		void write_hdlr()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("hdlr");
			write_b32(0); // version(8) + flags(24)

			write_b32(0); //pre_defined
			write_fourcc("vide"); //handler_type
			write_b32(0);     //reserved[3]
			write_b32(0);
			write_b32(0);

			write_c_string("Bento4 Video Handler"); //name
		}

		void write_minf()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("minf");

			write_vmhd();
			write_dinf();
			write_stbl();
		}

		void write_vmhd()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("vmhd");
			write_b32(1); //version(8) + flags(24)

			write_b16(0); //graphicsmode
			write_b16(0); //opcolor[3]
			write_b16(0);
			write_b16(0);
		}

		void write_dinf()
		{
			auto_fill_size afs(_write_pos);

			write_fourcc("dinf");
			write_dref();
		}

		void write_dref()
		{
			auto_fill_size afs(_write_pos);

			write_fourcc("dref");
			write_b32(0); // version(8) + flags(24)

			write_b32(1); //entry_count
			write_url();
		}

		void write_url()
		{
			auto_fill_size afs(_write_pos);

			write_fourcc("url ");
			write_b32(1);  // version(8) + flags(24)
		}

		void write_stbl()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("stbl");

			write_stsd();
			write_stts();
			write_stsc();
			write_stsz();
			write_stco();
			write_stss();
		}

		void write_stsd()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("stsd");
			write_b32(0); // version(8) + flags(24)

			write_b32(1); //entry_count

			if (_rh->EncodeType == RSVideoEncodeH264 || _rh->EncodeType == RSVideoH264FFMPEG)
				write_avc1();
			else
				write_hev1();
		}

		void write_avc1()
		{
			auto_fill_size afs(_write_pos);

			write_fourcc("avc1");
			write_b32(0); // version(8) + flags(24)
			write_b16(0);
			write_b16(1);

			write_b16(0);
			write_b16(0);
			write_b32(0);
			write_b32(0);
			write_b32(0);

			write_b16(_rh->VideoHead.Width);
			write_b16(_rh->VideoHead.Height);
			write_b32(0x480000);
			write_b32(0x480000);
			write_b32(0);
			write_b16(1);

			char compressor_name[32] = { '0' };
			write_data(compressor_name, sizeof(compressor_name));
			write_b16(0x18);
			write_b16(0xffff);

			write_avcC();
		}

		void write_avcC()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("avcC");

			*_write_pos++ = (char)1;
			write_data(_frame_info.sps + 1, 3);
			write_b16(0xffe1);

			write_b16((unsigned short)_frame_info.sps_size);
			write_data(_frame_info.sps, _frame_info.sps_size);
			*_write_pos++ = (char)1;
			write_b16((unsigned short)_frame_info.pps_size);
			write_data(_frame_info.pps, _frame_info.pps_size);
		}

		void write_hev1()
		{
			auto_fill_size afs(_write_pos);

			write_fourcc("hvc1");
			write_b32(0); // version(8) + flags(24)
			write_b16(0);
			write_b16(1);

			write_b16(0);
			write_b16(0);
			write_b32(0);
			write_b32(0);
			write_b32(0);

			write_b16(_rh->VideoHead.Width);
			write_b16(_rh->VideoHead.Height);
			write_b32(0x480000);
			write_b32(0x480000);
			write_b32(0);
			write_b16(1);

			char compressor_name[32] = { '0' };
			write_data(compressor_name, sizeof(compressor_name));
			write_b16(0x18);
			write_b16(0xffff);

			write_hvcC();
		}

		void write_hvcC()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("hvcC");

			*_write_pos++ = (char)1;
			// write_b32(0x01600000);
			// write_b32(0x00900000);
			// write_b32(0x00000078);
			// write_b32(0xf000fcfd);
			// write_b32(0xf8f80000);
			// write_b16(0x0f04);
			write_b32(0x02000000);
			write_b32(0x04b00000);
			write_b32(0x0000007b);
			write_b32(0xf000fcfd);
			write_b32(0xfafa0000);
			write_b16(0x0f03);

			write_b8(0x20);
			write_b16(0x0001);
			write_b16((unsigned short)_frame_info.vps_size);
			write_data(_frame_info.vps, _frame_info.vps_size);

			write_b8(0x21);
			write_b16(0x0001);
			write_b16((unsigned short)_frame_info.sps_size);
			write_data(_frame_info.sps, _frame_info.sps_size);

			write_b8(0x22);
			write_b16(0x0001);
			write_b16((unsigned short)_frame_info.pps_size);
			write_data(_frame_info.pps, _frame_info.pps_size);
		}

		void write_audio_trak()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("trak");

			write_audio_tkhd();
			write_audio_mdia();
		}

		void write_audio_tkhd()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("tkhd");
			write_b32(7);  //version(8) + flags(24)

			write_b32(0);	  //creation_time
			write_b32(0);	  //modification_time
			write_b32(2);	  //track_ID
			write_b32(0);	  //reserved
			write_b32(0);	  //duration

			write_b32(0);	  //reserved[2]
			write_b32(0);
			write_b16(0);	  //layer	 
			write_b16(1);	  //alternate_group
			write_b16(0x100);	//volume
			write_b16(0);	  //reserved

			write_b32(0x10000);   //matrix[9]
			write_b32(0);
			write_b32(0);
			write_b32(0);
			write_b32(0x10000);
			write_b32(0);
			write_b32(0);
			write_b32(0);
			write_b32(0x40000000);


			write_b32(0); //width 
			write_b32(0); //height
		}

		void write_audio_mdia()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("mdia");

			write_audio_mdhd();
			write_audio_hdlr();
			write_audio_minf();
		}

		void write_audio_mdhd()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("mdhd");
			write_b32(0); // version(8) + flags(24)

			write_b32(0); //creation_time
			write_b32(0); //modification_time
			write_b32(1000);	//timescale
			write_b32(0);      //duration
			write_b16(0x55C4); //pad(1) + language[3](5)
			write_b16(0);	   //pre_defined
		}

		void write_audio_hdlr()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("hdlr");
			write_b32(0); // version(8) + flags(24)

			write_b32(0); //pre_defined
			write_fourcc("soun"); //handler_type
			write_b32(0);     //reserved[3]
			write_b32(0);
			write_b32(0);

			write_c_string("Bento4 Sound Handler"); //name
		}

		void write_audio_minf()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("minf");

			write_audio_smhd();
			write_audio_dinf();
			write_audio_stbl();
		}

		void write_audio_smhd()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("smhd");
			write_b32(0); // version(8) + flags(24)

			write_b16(0); // int(16) balance = 0;
			write_b16(0); // int(16) reserved = 0; 
		}

		void write_audio_dinf()
		{
			auto_fill_size afs(_write_pos);

			write_fourcc("dinf");
			write_audio_dref();
		}

		void write_audio_dref()
		{
			auto_fill_size afs(_write_pos);

			write_fourcc("dref");
			write_b32(0); // version(8) + flags(24)

			write_b32(1); //entry_count
			write_audio_url();
		}

		void write_audio_url()
		{
			auto_fill_size afs(_write_pos);

			write_fourcc("url ");
			write_b32(1);  // version(8) + flags(24)
		}

		void write_audio_stbl()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("stbl");

			write_audio_stsd();
			write_stts();
			write_stsc();
			write_stsz();
			write_stco();
		}

		void write_audio_stsd()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("stsd");
			write_b32(0); // version(8) + flags(24)

			write_b32(1); //entry_count
			write_audio_mp4a();
		}

		void write_audio_mp4a()
		{
			auto_fill_size afs(_write_pos);
#ifdef SUPPORT_AAC
			write_fourcc("mp4a");
#else
			write_fourcc("alaw");
#endif

			write_b32(0); //const unsigned int(8)[6] reserved = 0; 
			write_b16(0);
			write_b16(1); //data_reference_index

			write_b32(0); //int(32)[2] reserved = 0;
			write_b32(0);
			write_b16(1); //int(16) channelcount = 2;
			//write_b16(_rh->AudioHead.Channels);
			write_b16(16); // int(16) samplesize = 16;
			write_b16(0); //pre_defined = 0;
			write_b16(0); //reserved = 0 ;

			write_b16(8000); //samplerate 
			//write_b16(_rh->AudioHead.SampleRate);
			write_b16(0);
#ifdef SUPPORT_AAC
			write_audio_esds();
#endif

		}

		void write_audio_esds()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("esds");
			write_b32(0);

			write_b16(0x319);
			write_b16(0);

			write_b16(4);
			write_b16(0x1140);
			write_b16(0x1500);
			write_b16(0x1800);
			write_b32(0);
			write_b32(0xfa00);

			write_b16(0x0502);
			write_b16(0x1588);
			//write_b16(0x0D88);
			write_b8(0x06);
			write_b16(0x0102);
		}

		void write_stts()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("stts");
			write_b32(0);  // version(8) + flags(24)

			write_b32(0);  //entry_count;
		}

		void write_stsc()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("stsc");
			write_b32(0);  // version(8) + flags(24)

			write_b32(0);  //entry_count;
		}

		void write_stsz()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("stsz");
			write_b32(0);  // version(8) + flags(24)

			write_b32(0);  //sample_size;
			write_b32(0);  //sample_count
		}

		void write_stco()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("stco");
			write_b32(0);  // version(8) + flags(24)

			write_b32(0);  //entry_count;
		}

		void write_stss()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("stss");
			write_b32(0);  // version(8) + flags(24)

			write_b32(0); //entry_count;
		}

		void write_mvex()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("mvex");

			write_video_trex();
			write_audio_trex();
		}

		void write_video_trex()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("trex");
			write_b32(0);  //version(8) + flags(24)

			write_b32(1);  //track_ID
			write_b32(1);  //default_sample_description_index
			write_b32(0);  //default_sample_duration
			write_b32(0);  //default_sample_size
			write_b32(0);  //default_sample_flags  ?
		}

		void write_audio_trex()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("trex");
			write_b32(0);  //version(8) + flags(24)

			write_b32(2);  //track_ID
			write_b32(1);  //default_sample_description_index
			write_b32(0);  //default_sample_duration
			write_b32(0);  //default_sample_size
			write_b32(0);  //default_sample_flags  ?
		}

		void write_udta()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("udta");

			write_meta();
		}

		void write_meta()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("meta");
			write_b32(0);

			write_meta_hdlr();
			write_ilst();
		}

		void write_meta_hdlr()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("hdlr");

			write_b32(0);
			write_b32(0);
			write_fourcc("mdir");

			write_fourcc("appl");
			write_b32(0);
			write_b32(0);
			write_b8(0);
		}

		void write_ilst()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("ilst");

			write_ilst_oof();
		}

		void write_ilst_oof()
		{
			auto_fill_size afs(_write_pos);
			 
			write_b32(0xa9746f6f);

			write_ilst_data();
		}

		void write_ilst_data()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("data");
			write_b32(1);

			write_b32(0);
			write_fourcc("Lavf");
			write_b32(0x35382e33);
			write_b32(0x312e3130);
			write_b8(0x34);
		}

		void write_moof()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("moof");

			write_mfhd();

			write_traf();
			if(_audio_datas.size() != 0)
				write_audio_traf();
		}

		void write_mfhd()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("mfhd");
			write_b32(0);  //version(8) + flags(24)

			write_b32(++_segment_no);  //sequence_number
		}

		void write_traf()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("traf");

			write_tfhd();
			write_tfdt();
			write_trun();
		}

		void write_tfhd()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("tfhd");
			write_b32(0x20022);
			write_b32(1);             //track_ID

			write_b32(1);
			if (_rh->FrameType == RSIFrame)
				write_b32(0x2000000);      //default_sample_flag
			else
				write_b32(0x1010000);
		}

		void write_tfdt()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("tfdt");
			write_b32(0x01000000);

			write_b64(_recode_mmss_video);
		}

		void write_trun()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("trun");
			write_b32(0x305);

			write_b32(_video_trun->size() / 8);        //sample_count
			if(_audio_datas.size() != 0)
				write_b32((_write_pos - _seg_buf) + 16 + _video_trun->size() + 68 + _audio_trun->size() - 88);  //moof��mdat��ʽ���ݵ�ƫ����(w-s + video_trun_size + audio_tfra(68 + audio_trun_size))
			else
				write_b32((_write_pos - _seg_buf) + 16 + _video_trun->size() - 88);  
			//write_b32((_write_pos - _seg_buf) + 16 + _video_trun->size() + 68 + _audio_trun->size());  //moof��mdat��ʽ���ݵ�ƫ����(w-s + video_trun_size + audio_tfra(68 + audio_trun_size))
			if (_rh->FrameType == RSIFrame)
				write_b32(0x2000000);      //default_sample_flag
			else
				write_b32(0x1010000);

			write_data(_video_trun->data(), _video_trun->size());
		}

		void write_audio_traf()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("traf");

			write_audio_tfhd();
			write_audio_tfdt();
			write_audio_trun();
		}

		void write_audio_tfhd()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("tfhd");
			write_b32(0x20002);
			write_b32(2);    //track_ID

			write_b32(1);
		}

		void write_audio_tfdt()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("tfdt");
			write_b32(0x01000000);

			write_b64(_recode_mmss_audio);    
		}

		void write_audio_trun()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("trun");
			write_b32(0x301);
			//write_b32(1);

			write_b32(_audio_trun->size() / 8);                             //sample_count ? 
			write_b32((_write_pos - _seg_buf) + 12 + _audio_trun->size() + _datas->size() - 88);   
			write_data(_audio_trun->data(), _audio_trun->size());
		}

		void write_prft()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("prft");
			write_b32(0x1000000);

			write_b32(1);
			write_b64(get_time());
			write_b64(get_time());
		}

		  
		//typedef struct _RS_FREE_TAG_ {
		//	int      type;
		//	int      count;
		//	int      length;
		//	int      reserve;
		//	uint64_t start_offset;
		//}RS_FREE_TAG;
		void write_free()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("free");

			write_b32(1); //count  ֻ����Ƶ֡
			write_b32(0); //count  reserve(4)
			write_b32(1); // type = 1
			write_b32(1); // ֻ��һ֡
			write_b32(1); // ֡ͷ40���ֽ� + 8���ֽ�
			write_b32(0); // reserve(4)
			write_b64(_data_offset + 16); // _data_offset + 16

			write_data(_rh, sizeof(RSFrameHead));
			write_b64(0);
		}

		unsigned long long get_time()
		{
			struct timeval unix_time;
			unix_time.tv_sec = (unsigned long)((_rh->Time) / (1000 * 1000));
			unix_time.tv_usec = (unsigned long)((_rh->Time) % (1000 * 1000));

			time_t now_t = (_rh->Time) / 1000;
			if (now_t - last_t > 990)
			{
				time_t t = unix_time.tv_sec - (8 * 60 * 60);
				tm* t_tm = localtime(&t);
				std::cout << "NOW IS : " << t_tm->tm_year + 1900 << "/" << t_tm->tm_mon + 1 << "/" << t_tm->tm_mday << " " << t_tm->tm_hour << ":" << t_tm->tm_min << ":" << t_tm->tm_sec << std::endl;
				last_t = now_t;
			}

			return (((unsigned long long) (unix_time.tv_sec + 2208988800UL) << 32) + ((unsigned long long)(unix_time.tv_usec / 1e6 * 4294967296.)));
		}

		void frame_duration(const RSFrameHead* frame_head)
		{
			if (_rh->FrameType == RSAFrame)
			{
				if (frame_head->Pts > _record_Pts_audio)
				{
					_duration_audio = (unsigned int)((frame_head->Pts + _record_Subtle_audio - _record_Pts_audio) / 1000);
					_record_Subtle_audio = (unsigned long long)((frame_head->Pts + _record_Subtle_audio - _record_Pts_audio) % 1000);
				}

				_mmss_audio += _duration_audio;
			}
			else
			{
				if (frame_head->Pts > _record_Pts_video)
				{
					_duration_video = (unsigned int)((frame_head->Pts + _record_Subtle_video - _record_Pts_video) / 1000);
					_record_Subtle_video = (unsigned long long)((frame_head->Pts + _record_Subtle_video - _record_Pts_video) % 1000);
				}

				//printf("mmss_audio %d _mmss_video %d duration_video: %d\n", _mmss_audio, _mmss_video, _duration_video);
				_mmss_video += _duration_video;
			}
		}

		void write_h264_frame(const RSFrameHead* frame_head, const char* frame_buf)
		{
			if (_frame_info.sps)
			{
				unsigned int s_sps = htonl((unsigned int)_frame_info.sps_size);
				memcpy(_sps_buf, &s_sps, 4);

				_datas->insert(_datas->end(), _sps_buf, _sps_buf + 4);
				_datas->insert(_datas->end(), _frame_info.sps, _frame_info.sps + _frame_info.sps_size);
			}

			if (_frame_info.pps)
			{
				unsigned int s_pps = htonl((unsigned int)_frame_info.pps_size);
				memcpy(_pps_buf, &s_pps, 4);

				_datas->insert(_datas->end(), _pps_buf, _pps_buf + 4);
				_datas->insert(_datas->end(), _frame_info.pps, _frame_info.pps + _frame_info.pps_size);
			}

			if (_frame_info.pic.size() != 0)
			{
				unsigned int i = 0;
				std::for_each(_frame_info.pic.begin(), _frame_info.pic.end(), [this, &i](hl::shared_buffer it)
					{
						unsigned int s_pic = htonl((unsigned int)it.size());
						if (++i == _frame_info.pic.size() && _is_change)
							s_pic = htonl((unsigned int)it.size() + sizeof(RSFrameHead));
						memcpy(_pic_buf, &s_pic, 4);

						_datas->insert(_datas->end(), _pic_buf, _pic_buf + 4);
						_datas->insert(_datas->end(), (unsigned char*)it.data(), (unsigned char*)it.data() + it.size());
					});
				if(_is_change)
					_datas->insert(_datas->end(), (unsigned char*)_rh, (unsigned char*)_rh + sizeof(RSFrameHead));
			}

			send_data();
		}

		void write_h265_frame(const RSFrameHead* frame_head, const char* frame_buf)
		{
			if (_frame_info.vps)
			{
				unsigned int s_vps = htonl((unsigned int)_frame_info.vps_size);
				memcpy(_vps_buf, &s_vps, 4);

				_datas->insert(_datas->end(), _vps_buf, _vps_buf + 4);
				_datas->insert(_datas->end(), _frame_info.vps, _frame_info.vps + _frame_info.vps_size);
			}

			if (_frame_info.sps)
			{
				unsigned int s_sps = htonl((unsigned int)_frame_info.sps_size);
				memcpy(_sps_buf, &s_sps, 4);

				_datas->insert(_datas->end(), _sps_buf, _sps_buf + 4);
				_datas->insert(_datas->end(), _frame_info.sps, _frame_info.sps + _frame_info.sps_size);
			}

			if (_frame_info.pps)
			{
				unsigned int s_pps = htonl((unsigned int)_frame_info.pps_size);
				memcpy(_pps_buf, &s_pps, 4);

				_datas->insert(_datas->end(), _pps_buf, _pps_buf + 4);
				_datas->insert(_datas->end(), _frame_info.pps, _frame_info.pps + _frame_info.pps_size);
			}

			if (_frame_info.pic.size() != 0)
			{
				unsigned int i = 0;
				std::for_each(_frame_info.pic.begin(), _frame_info.pic.end(), [this, &i](hl::shared_buffer it)
					{
						unsigned int s_pic = htonl((unsigned int)it.size());
						if (++i == _frame_info.pic.size() && _is_change)
							s_pic = htonl((unsigned int)it.size() + sizeof(RSFrameHead));
						memcpy(_pic_buf, &s_pic, 4);

						_datas->insert(_datas->end(), _pic_buf, _pic_buf + 4);
						_datas->insert(_datas->end(), (unsigned char*)it.data(), (unsigned char*)it.data() + it.size());
					});
				if(_is_change)
					_datas->insert(_datas->end(), (unsigned char*)_rh, (unsigned char*)_rh + sizeof(RSFrameHead));
			}
			send_data();
		}

		void write_vector_data(std::shared_ptr<std::vector<unsigned char> >& vector, unsigned int data)
		{
			unsigned int s_data = htonl(data);
			vector->insert(vector->end(), (unsigned char*)&s_data, (unsigned char*)&s_data + 4);
		}

		void send_data()
		{
			_seg_buf = _write_pos;

#ifdef SUPPORT_AAC
			if (!_have_audio && _recode_mmss_video > _mute_count * 128) //û����Ƶ��һ��moof����һ֡����֡
			{
				_mute_count++;
				_recode_mmss_audio = (_mute_count - 1) * 128;
				_mmss_audio = _mute_count * 128;
				_duration_audio = 128;

				write_vector_data(_audio_trun, _duration_audio);
				write_vector_data(_audio_trun, 4);

				_audio_datas.insert(_audio_datas.end(), fdk_mute_aac, fdk_mute_aac + sizeof(fdk_mute_aac));
			}
#else
				if (!_have_audio && _duration_video != 0) //????,??moof???????
			{	
				_recode_mmss_audio = _recode_mmss_video;
				_mmss_audio = _mmss_video;
				_duration_audio = _duration_video;

				write_vector_data(_audio_trun, _duration_audio);
				write_vector_data(_audio_trun, _duration_video * (8000 / 1000));

				for (unsigned int i = 0; i < _duration_video * (8000 / 1000); ++i)
				{
					_audio_datas.emplace_back(0xd5);
				}
			}

#endif	

			if (_rh->FrameType == RSIFrame)
			{			
				send_data_frame();
				_i_data = NULL;
				_i_rh = NULL;
				return;
			}

			_frame_producer->get(HL_STRAND_BIND(&producer::write_frame_data, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
		}

		void send_data_frame()
		{
			write_free();
			write_moof();
			write_b32(_datas->size() + _audio_datas.size() + 8);
			write_fourcc("mdat");

			int len = (int)(_write_pos - _buf.data());
			_recode_mmss_video = _mmss_video;
			if (_str)
			{
				_data_offset = len + _datas->size() + _audio_datas.size();
				_str = false;
			}
			else
				_data_offset += (len + _datas->size() + _audio_datas.size());

			_write_pos = _write_pos - len;

			_recode_mmss_audio = _mmss_audio;

			_datas->insert(_datas->begin(), _buf.data(), _buf.data() + len);
			if(_audio_datas.data())
				_datas->insert(_datas->end(), _audio_datas.data(), _audio_datas.data() + _audio_datas.size());

			_on_pic_cb(_datas);
#if FMP4_BUG
			fwrite(_datas->data(), 1, _datas->size(), _file);
			fwrite(_audio_datas.data(), 1, _audio_datas.size(), _file);
#endif

			_audio_datas.clear();
			_video_trun->clear();
			_audio_trun->clear();
		}

		void A_frame_handle(const RSFrameHead* frame_head, const char* frame_buf)
		{
			if (frame_head->EncodeType == AAC)
			{
#ifdef SUPPORT_AAC
				_frame_data = (const char*)frame_buf;
				memcpy(&_rh_aac, frame_head, sizeof(RSFrameHead));
				if ((_frame_data[1] & 0x01) == 1) //aac֡ͷ7�ֽ�
				{
					_rh_aac.FrameSize -= 7;
					_rh = &_rh_aac;
					_frame_data = (const char*)_frame_data + 7;
				}
				else                             //aac֡ͷ7�ֽ�
				{
					_rh_aac.FrameSize -= 9;
					_rh = &_rh_aac;
					_frame_data = (const char*)_frame_data + 9;
				}
			
#else
				_frame_producer->get(HL_STRAND_BIND(&producer::write_frame_data, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
				return;
#endif
			}
			else
			{
#ifdef SUPPORT_AAC
				std::shared_ptr<std::vector<char> > buf = _pcm_aac->audio_encode(frame_head, (const char*)frame_buf);
		
				if (!buf)
				{
					_frame_producer->get(HL_STRAND_BIND(&producer::write_frame_data, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
					return;
				}

				_sb1 = hl::shared_buffer(buf->data(), buf->size(), buf);

				_rh = (RSFrameHead*)_sb1.data();
				_frame_data = (char*)_sb1.data() + sizeof(RSFrameHead);
#else
				if (frame_head->EncodeType != G711_A)
				{
					std::shared_ptr<std::vector<char> > buf = std::make_shared<std::vector<char> >();
					if(frame_head->EncodeType == G711_U)
						buf = _encode_audio.g711u_g711a(frame_head, frame_buf);
#ifdef SUPPORT_AUDIO_G726						
					else if(frame_head->EncodeType == G726_16KBPS || frame_head->EncodeType == 0x24/*MEDIA_G726_16KBPS*/ || frame_head->EncodeType == G726_32KBPS || frame_head->EncodeType == 0x26/*MEDIA_G726_32KBPS*/)
						buf = _encode_audio.g726_g711a(frame_head, frame_buf);
#endif
					if (!buf || buf->size() == 0)
					{
						_frame_producer->get(HL_STRAND_BIND(&producer::write_frame_data, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
						return;
					}
						
					memcpy(&_rh_aac, frame_head, sizeof(RSFrameHead));
					_rh_aac.FrameSize = buf->size();
					_rh = &_rh_aac;
					_frame_data = (char*)buf->data();
				}
				else
				{
					unsigned int hisi_head_size = 0;
					unsigned short* audio_pack = (unsigned short*)frame_buf;
					if (audio_pack[0] == 0x0100 && audio_pack[1] == (frame_head->AudioHead.PackLen - 4) >> 1)
						hisi_head_size = 4;

					memcpy(&_rh_aac, frame_head, sizeof(RSFrameHead));
					_rh_aac.FrameSize = frame_head->FrameSize - hisi_head_size;
					_rh = &_rh_aac;
					_frame_data = (char*)frame_buf + hisi_head_size;
				}
#endif			
			}

			_have_audio = true;
			frame_duration(_rh);

			if (_record_Pts_audio == 0)
			{
				_duration_audio = 128;
				_mmss_audio = _recode_mmss_audio + 128;
				_record_Subtle_audio = 0;
			}
			_record_Pts_audio = _rh->Pts;


			write_vector_data(_audio_trun, _duration_audio);
			write_vector_data(_audio_trun, _rh->FrameSize);

			_audio_datas.insert(_audio_datas.end(), _frame_data, _frame_data + _rh->FrameSize);
			_frame_producer->get(HL_STRAND_BIND(&producer::write_frame_data, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
		}

		void V_frame_handle(const RSFrameHead* frame_head, const char* frame_buf)
		{
			_rh = (RSFrameHead*)frame_head;
			_frame_data = (const char*)frame_buf;

			frame_duration(frame_head);

			if (!parse_and_get_frame())
			{
				printf("[record_service] parse_and_get_frame error \n");
				_frame_producer->get(HL_STRAND_BIND(&producer::write_frame_data, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
				return;
			}

			_record_Pts_video = _rh->Pts;

			if (_frist && _rh->FrameType == RSIFrame)
			{
				_frist = false;
				write_ftyp();
				write_moov();
				int len = _write_pos - _buf.data();
				_data_offset += len;
				_duration_video = 0;
				_mmss_video = 0;
				_record_Subtle_video = 0;
				_video_type = _rh->EncodeType;
				_last_height = _rh->VideoHead.Height;
				_last_width = _rh->VideoHead.Width;
			}

			if (_rh->EncodeType != _video_type || _rh->VideoHead.Height != _last_height || _rh->VideoHead.Width != _last_width)
			{
				_is_change = true;
				_video_type = _rh->EncodeType;
				_last_height = _rh->VideoHead.Height;
				_last_width = _rh->VideoHead.Width;
			}

			write_vector_data(_video_trun, _duration_video);
			if(_is_change)
				write_vector_data(_video_trun, _frame_info.get_nals_size() + sizeof(RSFrameHead));
			else
				write_vector_data(_video_trun, _frame_info.get_nals_size());
			on_write_internal(_rh, _frame_data);
		}

	public:
		producer() : _is_change(false), _dead(false), _frist(true), _str(true), _duration_video(0), _duration_audio(0), _data_offset(0), _record_Pts_video(0), _record_Pts_audio(0),
			_record_Subtle_video(0), _record_Subtle_audio(0), _mmss_video(0), _recode_mmss_video(0), _mmss_audio(0), _recode_mmss_audio(0), _frame_type(0), _mute_count(1), _last_width(0), _last_height(0), _video_type(0)
		{
			memset(&_rh_aac, 0, sizeof(RSFrameHead));
			_segment_no = 0;
			_buf.reserve(100 * 1024);
			_write_pos = _buf.data();
			_i_rh = NULL;
			_i_data = NULL;

#ifdef SUPPORT_AAC
				_pcm_aac = std::make_shared<pcm_aac>();
#endif
			_frame_producer = std::make_shared<download::frame_producer>();

			_datas = std::make_shared<std::vector<unsigned char> >();;
			_video_trun = std::make_shared<std::vector<unsigned char> >();
			_audio_trun = std::make_shared<std::vector<unsigned char> >();
#if FMP4_BUG
			_file = fopen("G:/home/1234.mp4", "wb+");
#endif
		}

		~producer()
		{
			
		}

		void start(param s_param)
		{
			HL_STRAND_ENSURE(&producer::start, shared_from_this(), s_param);
			_frame_producer->start(s_param);
		}

		void write_frame_data(const RSFrameHead* frame_head, const char* frame_buf)
		{
			HL_STRAND_ENSURE(&producer::write_frame_data, shared_from_this(), frame_head, frame_buf);
			if (_dead)
				return;

			if (frame_head == NULL && frame_buf == NULL)
			{
				if(_datas->empty())
					_on_pic_cb(_datas);
				else
					send_data_frame();
				return;
			}

			if (frame_head->FrameType == RSIFrame && !_datas->empty() && !_frist)
			{
				send_data_frame();
				_i_rh = (RSFrameHead*)frame_head;
				_i_data = (const char*)frame_buf;
				return;
			}

			if (frame_head->FrameType == RSAFrame)
				A_frame_handle(frame_head, frame_buf);
			else
				V_frame_handle(frame_head, frame_buf);
		}

		void get_frame(const hl::strand::callback<void(const std::shared_ptr<std::vector<unsigned char> >&)>& callback)
		{
			HL_STRAND_ENSURE(&producer::get_frame, shared_from_this(), callback);
			_datas->clear();
			_on_pic_cb = callback;
			if (_i_rh == NULL && _i_data == NULL)
				_frame_producer->get(HL_STRAND_BIND(&producer::write_frame_data, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
			else
				write_frame_data(_i_rh, _i_data);
		}

		void stop()
		{
			HL_STRAND_ENSURE(&producer::stop, shared_from_this());
			if (_dead)
				return;

			_dead = true;
			_on_pic_cb = NULL;
			if (_frame_producer)
			{
				_frame_producer->stop();
			}
#ifdef SUPPORT_AAC
			if (_pcm_aac)
			{
				_pcm_aac->stop();
			}
#endif
		}
	};


#include <sl/crypto/frame_aes.h>

	namespace _detail
	{
		static const unsigned int Crc32Table[256] = {
			0x00000000L, 0x77073096L, 0xee0e612cL, 0x990951baL, 0x076dc419L,
			0x706af48fL, 0xe963a535L, 0x9e6495a3L, 0x0edb8832L, 0x79dcb8a4L,
			0xe0d5e91eL, 0x97d2d988L, 0x09b64c2bL, 0x7eb17cbdL, 0xe7b82d07L,
			0x90bf1d91L, 0x1db71064L, 0x6ab020f2L, 0xf3b97148L, 0x84be41deL,
			0x1adad47dL, 0x6ddde4ebL, 0xf4d4b551L, 0x83d385c7L, 0x136c9856L,
			0x646ba8c0L, 0xfd62f97aL, 0x8a65c9ecL, 0x14015c4fL, 0x63066cd9L,
			0xfa0f3d63L, 0x8d080df5L, 0x3b6e20c8L, 0x4c69105eL, 0xd56041e4L,
			0xa2677172L, 0x3c03e4d1L, 0x4b04d447L, 0xd20d85fdL, 0xa50ab56bL,
			0x35b5a8faL, 0x42b2986cL, 0xdbbbc9d6L, 0xacbcf940L, 0x32d86ce3L,
			0x45df5c75L, 0xdcd60dcfL, 0xabd13d59L, 0x26d930acL, 0x51de003aL,
			0xc8d75180L, 0xbfd06116L, 0x21b4f4b5L, 0x56b3c423L, 0xcfba9599L,
			0xb8bda50fL, 0x2802b89eL, 0x5f058808L, 0xc60cd9b2L, 0xb10be924L,
			0x2f6f7c87L, 0x58684c11L, 0xc1611dabL, 0xb6662d3dL, 0x76dc4190L,
			0x01db7106L, 0x98d220bcL, 0xefd5102aL, 0x71b18589L, 0x06b6b51fL,
			0x9fbfe4a5L, 0xe8b8d433L, 0x7807c9a2L, 0x0f00f934L, 0x9609a88eL,
			0xe10e9818L, 0x7f6a0dbbL, 0x086d3d2dL, 0x91646c97L, 0xe6635c01L,
			0x6b6b51f4L, 0x1c6c6162L, 0x856530d8L, 0xf262004eL, 0x6c0695edL,
			0x1b01a57bL, 0x8208f4c1L, 0xf50fc457L, 0x65b0d9c6L, 0x12b7e950L,
			0x8bbeb8eaL, 0xfcb9887cL, 0x62dd1ddfL, 0x15da2d49L, 0x8cd37cf3L,
			0xfbd44c65L, 0x4db26158L, 0x3ab551ceL, 0xa3bc0074L, 0xd4bb30e2L,
			0x4adfa541L, 0x3dd895d7L, 0xa4d1c46dL, 0xd3d6f4fbL, 0x4369e96aL,
			0x346ed9fcL, 0xad678846L, 0xda60b8d0L, 0x44042d73L, 0x33031de5L,
			0xaa0a4c5fL, 0xdd0d7cc9L, 0x5005713cL, 0x270241aaL, 0xbe0b1010L,
			0xc90c2086L, 0x5768b525L, 0x206f85b3L, 0xb966d409L, 0xce61e49fL,
			0x5edef90eL, 0x29d9c998L, 0xb0d09822L, 0xc7d7a8b4L, 0x59b33d17L,
			0x2eb40d81L, 0xb7bd5c3bL, 0xc0ba6cadL, 0xedb88320L, 0x9abfb3b6L,
			0x03b6e20cL, 0x74b1d29aL, 0xead54739L, 0x9dd277afL, 0x04db2615L,
			0x73dc1683L, 0xe3630b12L, 0x94643b84L, 0x0d6d6a3eL, 0x7a6a5aa8L,
			0xe40ecf0bL, 0x9309ff9dL, 0x0a00ae27L, 0x7d079eb1L, 0xf00f9344L,
			0x8708a3d2L, 0x1e01f268L, 0x6906c2feL, 0xf762575dL, 0x806567cbL,
			0x196c3671L, 0x6e6b06e7L, 0xfed41b76L, 0x89d32be0L, 0x10da7a5aL,
			0x67dd4accL, 0xf9b9df6fL, 0x8ebeeff9L, 0x17b7be43L, 0x60b08ed5L,
			0xd6d6a3e8L, 0xa1d1937eL, 0x38d8c2c4L, 0x4fdff252L, 0xd1bb67f1L,
			0xa6bc5767L, 0x3fb506ddL, 0x48b2364bL, 0xd80d2bdaL, 0xaf0a1b4cL,
			0x36034af6L, 0x41047a60L, 0xdf60efc3L, 0xa867df55L, 0x316e8eefL,
			0x4669be79L, 0xcb61b38cL, 0xbc66831aL, 0x256fd2a0L, 0x5268e236L,
			0xcc0c7795L, 0xbb0b4703L, 0x220216b9L, 0x5505262fL, 0xc5ba3bbeL,
			0xb2bd0b28L, 0x2bb45a92L, 0x5cb36a04L, 0xc2d7ffa7L, 0xb5d0cf31L,
			0x2cd99e8bL, 0x5bdeae1dL, 0x9b64c2b0L, 0xec63f226L, 0x756aa39cL,
			0x026d930aL, 0x9c0906a9L, 0xeb0e363fL, 0x72076785L, 0x05005713L,
			0x95bf4a82L, 0xe2b87a14L, 0x7bb12baeL, 0x0cb61b38L, 0x92d28e9bL,
			0xe5d5be0dL, 0x7cdcefb7L, 0x0bdbdf21L, 0x86d3d2d4L, 0xf1d4e242L,
			0x68ddb3f8L, 0x1fda836eL, 0x81be16cdL, 0xf6b9265bL, 0x6fb077e1L,
			0x18b74777L, 0x88085ae6L, 0xff0f6a70L, 0x66063bcaL, 0x11010b5cL,
			0x8f659effL, 0xf862ae69L, 0x616bffd3L, 0x166ccf45L, 0xa00ae278L,
			0xd70dd2eeL, 0x4e048354L, 0x3903b3c2L, 0xa7672661L, 0xd06016f7L,
			0x4969474dL, 0x3e6e77dbL, 0xaed16a4aL, 0xd9d65adcL, 0x40df0b66L,
			0x37d83bf0L, 0xa9bcae53L, 0xdebb9ec5L, 0x47b2cf7fL, 0x30b5ffe9L,
			0xbdbdf21cL, 0xcabac28aL, 0x53b39330L, 0x24b4a3a6L, 0xbad03605L,
			0xcdd70693L, 0x54de5729L, 0x23d967bfL, 0xb3667a2eL, 0xc4614ab8L,
			0x5d681b02L, 0x2a6f2b94L, 0xb40bbe37L, 0xc30c8ea1L, 0x5a05df1bL,
			0x2d02ef8dL
		};

		inline unsigned int GenerateCrc(unsigned int crc,
			const void* pBuffer, size_t len)
		{
			const char* s = (const char*)pBuffer;

			if (s == NULL)
				return crc;

			while (len)
			{
				crc = Crc32Table[(crc ^ *s++) & 0xff] ^ (crc >> 8);
				len--;
			}

			return crc;
		}

		inline bool generate_root_key(
					const void* pwd, size_t pwd_len,
					const unsigned char* salt, size_t salt_len,
					unsigned char* root_key, size_t root_key_len
				)
				{
					int tmp_pwd_len = static_cast<int>(pwd_len);
					int tmp_salt_len = static_cast<int>(salt_len);
					int tmp_root_key_len = static_cast<int>(root_key_len);
					if (tmp_pwd_len < 0 || tmp_salt_len < 0 || tmp_root_key_len < 0)
						return false;

					int ret = PKCS5_PBKDF2_HMAC(
						static_cast<const char*>(pwd), tmp_pwd_len,
						salt, tmp_salt_len,
						10015, EVP_sha256(),
						tmp_root_key_len, root_key
					);

					return ret == 1;
				}
	}


	class avf_producer : public hl::strand::cpu, public std::enable_shared_from_this<avf_producer>
	{
		bool _dead{};
		bool _frist{};
		bool _end{};
		bool _is_crypto{};
		unsigned long long _data_offset{56};
		unsigned long long _tail_crc{};	
		unsigned short _record_crc{};		
		unsigned int _channel{};
		unsigned long long _begin_time{};
		RSFrameHead _rh;
		RSFrameTail _tail_rh;
		std::string _salt;

		hl::strand::callback<void(const std::shared_ptr<std::vector<unsigned char> >&)> _on_pic_cb;
		std::shared_ptr<download::frame_producer> _frame_producer{ std::make_shared<download::frame_producer>() }; 
		std::shared_ptr<std::vector<unsigned char>> _datas{ std::make_shared<std::vector<unsigned char>>() };
		std::shared_ptr<std::vector<unsigned char>> _key_offset{ std::make_shared<std::vector<unsigned char>>() };

		std::shared_ptr<sl::crypto::frame::aes_cbc::aes_cbc_obj> _aes_cbc_obj;

		struct file_head
		{
			RSFileHead fh;
			RSFileHeadInfo fh_info;
		};

		void write_file_hend()
		{
			file_head write_file_head;
			write_file_head.fh.Tag = RSFileTag;
			write_file_head.fh.HeadInfoSize = sizeof(RSFileHeadInfo);
			write_file_head.fh.Status = RSFileWritingData;
			write_file_head.fh.TailInfoOffset = 0;   
			if (_is_crypto)
			{
				memcpy(&write_file_head.fh.Guid, _salt.c_str(), sizeof(write_file_head.fh.Guid));				
			}
			else
			{
				write_file_head.fh.Guid.Data1 = 0xc4980c3b;
				write_file_head.fh.Guid.Data2 = 0xba0a;
				write_file_head.fh.Guid.Data3 = 0x40c3;
				write_file_head.fh.Guid.Data4[7] = 0xac;
				write_file_head.fh.Guid.Data4[6] = 0x8d;
				write_file_head.fh.Guid.Data4[5] = 0xa8;
				write_file_head.fh.Guid.Data4[4] = 0x2f;
				write_file_head.fh.Guid.Data4[3] = 0x3e;
				write_file_head.fh.Guid.Data4[2] = 0x88;
				write_file_head.fh.Guid.Data4[1] = 0xe9;
				write_file_head.fh.Guid.Data4[0] = 0xb7;
			}

			write_file_head.fh_info.BeginTime = 0;   
			write_file_head.fh_info.EndTime = 0;   

			_tail_crc = _detail::GenerateCrc(_tail_crc, (const void*)&write_file_head.fh, sizeof(write_file_head.fh));
			_tail_crc = _detail::GenerateCrc(_tail_crc, (const void*)&write_file_head.fh_info, sizeof(write_file_head.fh_info));

			_datas->insert(_datas->begin(), (unsigned char*)&write_file_head, (unsigned char*)&write_file_head + sizeof(write_file_head));
		}

		void add_tail_head(unsigned short crc)
		{
			RSFrameTail tail_rh;
			tail_rh.Tag = RSFrameTailTag;
			tail_rh.Size = sizeof(RSFrameTail) + 1 + sizeof(CrcZero);
			CrcZero Crc;
			Crc.CrcFlag = crc;

			_rh.FrameTag = RSFrameExTag;
			_rh.FrameSize = _rh.FrameSize + tail_rh.Size;

			_datas->insert(_datas->begin(), (unsigned char*)&_rh, (unsigned char*)&_rh + sizeof(RSFrameHead));

			_datas->insert(_datas->end(), (unsigned char*)&tail_rh, (unsigned char*)&tail_rh + sizeof(RSFrameTail));
			_datas->push_back(crc_0);
			_datas->insert(_datas->end(), (unsigned char*)&Crc, (unsigned char*)&Crc + sizeof(CrcZero));
		}

		void A_frame_handle(const char* frame_buf)
		{
			if (!_is_crypto)
			{
				_datas->insert(_datas->end(), (unsigned char*)&_rh, (unsigned char*)&_rh + sizeof(RSFrameHead));
				_datas->insert(_datas->end(), frame_buf, frame_buf + _rh.FrameSize);
			}
			else
			{
				unsigned short crc = _detail::GenerateCrc(0, frame_buf, _rh.FrameSize);

				unsigned int len = _rh.FrameSize % 16;

				_datas->insert(_datas->end(), frame_buf, frame_buf + _rh.FrameSize);

				_aes_cbc_obj->crypto(frame_buf + len, _rh.FrameSize - len, _datas->data() + len, _rh.Time);
				add_tail_head(crc);
			}
			
			unsigned int len = 8 - _datas->size() % 8;
			for (unsigned int j = 0; j < len && len != 8; j++)
			{
				_datas->insert(_datas->end(), (char)0);
			}
			_data_offset += _datas->size();
			_on_pic_cb(_datas);			
		}

		void V_frame_handle(const char* frame_buf)
		{
			if (!_is_crypto)
			{
				if (_rh.FrameType == 'I' || _rh.FrameType == 'V')
				{
					_key_offset->insert(_key_offset->end(), (unsigned char*)&_rh.Time, (unsigned char*)&_rh.Time + sizeof(_rh.Time));
					_key_offset->insert(_key_offset->end(), (unsigned char*)&_data_offset, (unsigned char*)&_data_offset + 8);
				}

				_datas->insert(_datas->end(), (unsigned char*)&_rh, (unsigned char*)&_rh + sizeof(RSFrameHead));
				_datas->insert(_datas->end(), frame_buf, frame_buf + _rh.FrameSize);
			}
			else
			{
				unsigned short crc;
				if (_rh.FrameType == 'I')
				{
					_record_crc = 0;
					crc = _detail::GenerateCrc(_record_crc, frame_buf, _rh.FrameSize);

					_datas->insert(_datas->end(), frame_buf, frame_buf + _rh.FrameSize);

					_aes_cbc_obj->crypto(frame_buf, 256, _datas->data(), _rh.Time);
					_key_offset->insert(_key_offset->end(), (unsigned char*)&_rh.Time, (unsigned char*)&_rh.Time + sizeof(_rh.Time));
					_key_offset->insert(_key_offset->end(), (unsigned char*)&_data_offset, (unsigned char*)&_data_offset + 8);
				}
				else
				{
					if(_rh.FrameType == 'V')
					{
						_key_offset->insert(_key_offset->end(), (unsigned char*)&_rh.Time, (unsigned char*)&_rh.Time + sizeof(_rh.Time));
						_key_offset->insert(_key_offset->end(), (unsigned char*)&_data_offset, (unsigned char*)&_data_offset + 8);
					}

					crc = _detail::GenerateCrc(_record_crc, frame_buf, _rh.FrameSize);
					_record_crc = crc;

					_datas->insert(_datas->end(), frame_buf, frame_buf + _rh.FrameSize);
				}

				add_tail_head(crc);
			}

			int len = 8 - _datas->size() % 8;
			for (int j = 0; j < len && len != 8; j++)
			{
				_datas->insert(_datas->end(), (char)0);
			}
			_data_offset += _datas->size();

			if (!_frist)
			{
				_frist = true;
				_begin_time = _rh.Time;
				write_file_hend();
			}

			_on_pic_cb(_datas);
		}

	public:
		avf_producer()
		{			
			memset(&_rh, 0, sizeof(RSFrameHead));
		}

		void start(param s_param, std::string pwd)
		{
			HL_STRAND_ENSURE(&avf_producer::start, shared_from_this(), s_param, pwd);
			
			if (!pwd.empty())
				_is_crypto = true;

			_channel = s_param.channel;

			if (_is_crypto)
			{
				std::string KI;
				KI.resize(40);

				_salt.resize(16);
				if (!RAND_bytes((unsigned char*)_salt.c_str(), 16))
				{
					_end = true;
					std::cout << "enrypto rf file: produce salt fail!!!!!!\n";
				}

				if (!_detail::generate_root_key(pwd.c_str(), pwd.size(), (const unsigned char*)_salt.c_str(), _salt.size(),
					(unsigned char*)KI.c_str(), KI.size()))
				{
					_end = true;
					std::cout << "enrypto rf file: produce KI fail!!!!!!\n";
				}
				  

				_aes_cbc_obj = std::make_shared<sl::crypto::frame::aes_cbc::aes_cbc_obj>(KI, sl::crypto::frame::aes_cbc::e_256_key_len, 1);
			}
							
			_frame_producer->start(s_param);
		}

		void write_frame_data(const RSFrameHead* frame_head, const char* frame_buf)
		{
			HL_STRAND_ENSURE(&avf_producer::write_frame_data, shared_from_this(), frame_head, frame_buf);
			if (_dead)
				return;

			if (frame_head == NULL && frame_buf == NULL)
			{
				_end = true;
				RSFileListHead write_end_head;
				write_end_head.Tag = RSFileIndexListTagEx;
				write_end_head.ListHeadInfoSize = 0;
				write_end_head.ItemSize = sizeof(RSFileFrameIndex);
				write_end_head.ListSize = _key_offset->size();

#if defined(OBSERVINT)
				backupspecialinfo_t* t = new backupspecialinfo_t;
				std::fill((unsigned char*)t, (unsigned char*)t + sizeof(backupspecialinfo_t), 0);

				UserManage::instance()->getBackupPartialInfo(t);

				t->tag = RSBackupSpecialiInfoTag;
				t->struct_size = sizeof(backupspecialinfo_t);
				t->channel = _channel;
				t->begin_time = _begin_time;
				t->end_time = _rh.Time;
#endif

				std::vector<unsigned char> data;
				data.resize(sizeof(RSFileInfoTail));
				if (_is_crypto)
				{
					_tail_crc = _detail::GenerateCrc(_tail_crc, (const void*)&write_end_head, sizeof(RSFileListHead));
					_tail_crc = _detail::GenerateCrc(_tail_crc, (const void*)_key_offset->data(), _key_offset->size());

					RSFileInfoTail rfit;
#if defined(OBSERVINT)
					_tail_crc = _detail::GenerateCrc(_tail_crc, (const void*)t, sizeof(backupspecialinfo_t));
					rfit.Tag = RSFileInfoTag2;
#else
					rfit.Tag = RSFileInfoTag;
#endif
					rfit.Crc = _tail_crc;
				
					_aes_cbc_obj->crypto((const void*)&rfit, sizeof(RSFileInfoTail), data.data(), *(unsigned long long*)_salt.c_str());
				}

				_datas->insert(_datas->end(), (unsigned char*)&write_end_head, (unsigned char*)&write_end_head + sizeof(RSFileListHead));
				_datas->insert(_datas->end(), (unsigned char*)_key_offset->data(), (unsigned char*)_key_offset->data() + _key_offset->size());

#if defined(OBSERVINT)
				_datas->insert(_datas->end(), (unsigned char*)t, (unsigned char*)t + sizeof(backupspecialinfo_t));		
				delete t;				
#endif

				if (_is_crypto)
					_datas->insert(_datas->end(), data.data(), data.data() + data.size());
					
				_on_pic_cb(_datas);
				return;
			}

			std::copy((unsigned char*)frame_head, (unsigned char*)frame_head + sizeof(RSFrameHead), (unsigned char*)&_rh);
			if (frame_head->FrameType == RSAFrame)
				A_frame_handle(frame_buf);
			else
				V_frame_handle(frame_buf);
		}

		void get_frame(const hl::strand::callback<void(const std::shared_ptr<std::vector<unsigned char> >&)>& callback)
		{
			HL_STRAND_ENSURE(&avf_producer::get_frame, shared_from_this(), callback);
			_datas->clear();
			_on_pic_cb = callback;
			if (_end)
			{
				_on_pic_cb(_datas);
				return;
			}
			_frame_producer->get(HL_STRAND_BIND(&avf_producer::write_frame_data, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
		}

		void stop()
		{
			HL_STRAND_ENSURE(&avf_producer::stop, shared_from_this());
			if (_dead)
				return;

			_dead = true;

			if (_frame_producer)
			{
				_frame_producer->stop();
				_frame_producer.reset();
			}

			_on_pic_cb = NULL;
		}
	};
}
