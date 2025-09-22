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

#include <fmp4/frame_produer.h>

#include <string.h>

#include <time.h>
#ifdef WIN32
#include <windows.h>
#else
#include <sys/time.h>
#endif

namespace rs_fmp4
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
		size_t pps_size;
		std::vector<hl::shared_buffer> pic;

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
			vps_size = sps_size = pps_size =  0;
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
                        return false;
				}
				else
				{
					if (!set_h265_nal(nal, p))
						return false;

                    if (head->FrameType == 'I' && (!vps || !sps || !pps))
                        return false;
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

	enum class callback_result_type
	{
		ok,
		fail,
		unsupported_media_type,
        bad_request,
        audio
	};

	using callback_type = std::function<void(std::shared_ptr<std::vector<unsigned char> >, callback_result_type)>;

	class producer : public hl::strand::cpu, public std::enable_shared_from_this<producer>
	{
		char* _write_pos;
		char _vps_buf[4];
		char _pps_buf[4];
		char _sps_buf[4];
		char _pic_buf[4];
		const char* _frame_data;
		std::vector<char> _buf;
		bool _dead;
		bool _frist;
		bool _str;
		bool _first_auido;
		bool _have_audio;
		RSFrameHead* _rh;
		RSFrameHead _rh_audio;
		frame_info _frame_info;
		time_t last_t;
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
		unsigned int _audio_count;
		unsigned int _record_mute_size;

		callback_type _on_pic_cb;
		std::shared_ptr<std::vector<unsigned char> > _datas;

		std::shared_ptr<std::vector<unsigned char> > _recode_buf;
		std::shared_ptr<std::vector<unsigned char> > _mute_buf{ std::make_shared<std::vector<unsigned char> >() };
		std::shared_ptr<rs_fmp4::frame_producer> _frame_producer;

#ifdef SUPPORT_AAC
		std::shared_ptr<pcm_aac> _pcm_aac;
#endif
		encode_audio _encode_audio;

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

			if (!parse_and_get_frame())
			{
				return;
			}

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
			const char* p = (const char*)& val + 3;
			*write_pos++ = *p--;
			*write_pos++ = *p--;
			*write_pos++ = *p--;   
			*write_pos++ = *p--;
		}

		static void write_b64(char*& write_pos, unsigned long long val)
		{
			const char* p = (const char*)& val + 7;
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
			const char* p = (const char*)& val + 1;
			*_write_pos++ = *p--;
			*_write_pos++ = *p--;
		}

		void write_b8(unsigned short val)
		{
			const char* p = (const char*)& val;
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

			if (_rh->FrameType == RSAFrame)
				write_audio_traf();
			else
				write_traf();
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
			//write_b64(_data_offset);          
			//write_b32(_duration_video); //default_sample_duration
			//write_b32(_frame_info.get_nals_size()); //default_sample_size
			if (_rh->FrameType == RSIFrame)
				write_b32(0x2000000);
			else
				write_b32(0x1010000);      //default_sample_flags
		}

		void write_tfdt()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("tfdt");
			write_b32(0x01000000);

			write_b64(_recode_mmss_video);    
			//std::cout << "_mmss_video:" << _mmss_video << std::endl;
		}

		void write_trun()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("trun");
			write_b32(0x305);
			//write_b32(5);

			write_b32(1);                             //sample_count
			write_b32((_write_pos - _seg_buf) + 24);  
			if (_rh->FrameType == RSIFrame)
				write_b32(0x2000000);
			else
				write_b32(0x1010000);      //default_sample_flags
			write_b32(_duration_video); //default_sample_duration
			write_b32(_frame_info.get_nals_size()); //default_sample_size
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
			//write_b64(_data_offset);      
			//write_b32(_duration_audio); //default_sample_duration 
			//write_b32(_rh->FrameSize); //default_sample_size ?

			//write_b32(0x2000000); //default_sample_flags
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

			write_b32(1);                             //sample_count ? 
			write_b32((_write_pos - _seg_buf) + 20); 
			write_b32(_duration_audio); //default_sample_duration 
			write_b32(_rh->FrameSize); //default_sample_size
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

		void write_free()
		{
			auto_fill_size afs(_write_pos);
			write_fourcc("free");

			write_b64(_rh->Time);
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
					//printf("_duration_audio: %d\n", _duration_audio);	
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
				
				_mmss_video += _duration_video;
			}
		}

		void write_h264_frame(const RSFrameHead* frame_head, const char* frame_buf)
		{
			_seg_buf = _write_pos;
			//write_free();
			//get_time();
			write_moof();

			write_b32(_frame_info.get_nals_size() + 8);
			write_fourcc("mdat");

			_recode_mmss_video = _mmss_video;
			int len = (int)(_write_pos - _buf.data());

			if (_str)
			{
				_data_offset = len + _frame_info.get_nals_size();
				_str = false;
			}
			else
				_data_offset += (len + _frame_info.get_nals_size());

			_write_pos = _write_pos - len;

			if (!_have_audio)
			{
				_recode_buf->clear();
				_recode_buf->insert(_recode_buf->end(), _buf.data(), _buf.data() + len);
				
				_datas->insert(_datas->end(), _recode_buf->data(), _recode_buf->data() + _recode_buf->size());
			}
			else
				_datas->insert(_datas->end(), _buf.data(), _buf.data() + len);
			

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
				std::for_each(_frame_info.pic.begin(), _frame_info.pic.end(), [this](hl::shared_buffer it)
					{
						unsigned int s_pic = htonl((unsigned int)it.size());
						memcpy(_pic_buf, &s_pic, 4);

						_datas->insert(_datas->end(), _pic_buf, _pic_buf + 4);
						_datas->insert(_datas->end(), (unsigned char*)it.data(), (unsigned char*)it.data() + it.size());
					});
			}

#ifdef SUPPORT_AAC
			if (!_have_audio && _recode_mmss_video > _audio_count * 128)
			{	
				memcpy(&_rh_audio, _rh, sizeof(RSFrameHead));

				_rh_audio.FrameSize = sizeof(fdk_mute_aac);
				_rh_audio.FrameType = RSAFrame;
				_rh = (RSFrameHead*)&_rh_audio;
				_frame_data = (const char*)fdk_mute_aac;

				_recode_mmss_audio = _audio_count * 128;
				_mmss_audio = (_audio_count + 1) * 128;
				_duration_audio = 128;

				_audio_count++;
				write_audio_frame(_rh, _frame_data);
			}
#else
		if (!_have_audio && _duration_video != 0 && _duration_video < 1001)
			{
				memcpy(&_rh_audio, _rh, sizeof(RSFrameHead));
				int ss = _duration_video * (8000 / 1000) + _record_mute_size;
				_rh_audio.FrameSize = 480; // _duration_audio is ms;
				_rh_audio.FrameType = RSAFrame;
				_rh = (RSFrameHead*)&_rh_audio;
				if (ss < 480)
				{
					_record_mute_size = ss;
					_on_pic_cb(_datas, callback_result_type::ok);
					return;
				}

				for (;;)
				{					
					_frame_data = (const char*)_mute_buf->data();

					_duration_audio = 60;
					_mmss_audio += _duration_audio;

					ss -= 480;

					if (ss < 480)
					{
						_record_mute_size = ss;
						write_audio_frame(_rh, _frame_data);
						break;
					}
					else
						write_audio_frame(_rh, _frame_data, false);
				}
			}
#endif
			else
				_on_pic_cb(_datas, callback_result_type::ok);
		}

		void write_h265_frame(const RSFrameHead* frame_head, const char* frame_buf)
		{
			_seg_buf = _write_pos;
			//write_free();
			write_moof();

			write_b32(_frame_info.get_nals_size() + 8);
			write_fourcc("mdat");

			_recode_mmss_video = _mmss_video;
			int len = (int)(_write_pos - _buf.data());

			if (_str)
			{
				_data_offset = (len + _frame_info.get_nals_size());
				_str = false;
			}
			else
				_data_offset += (len + _frame_info.get_nals_size());

			_write_pos = _write_pos - len;

			if (!_have_audio)
			{
				_recode_buf->clear();
				_recode_buf->insert(_recode_buf->end(), _buf.data(), _buf.data() + len);
				_datas->insert(_datas->end(), _recode_buf->data(), _recode_buf->data() + _recode_buf->size());
			}
			else
				_datas->insert(_datas->end(), _buf.data(), _buf.data() + len);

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
				std::for_each(_frame_info.pic.begin(), _frame_info.pic.end(), [this](hl::shared_buffer it)
					{
						unsigned int s_pic = htonl((unsigned int)it.size());
						memcpy(_pic_buf, &s_pic, 4);

						_datas->insert(_datas->end(), _pic_buf, _pic_buf + 4);
						_datas->insert(_datas->end(), (unsigned char*)it.data(), (unsigned char*)it.data() + it.size());
					});
			}

#ifdef SUPPORT_AAC
			if (!_have_audio && _recode_mmss_video > _audio_count * 128)
			{	
				memcpy(&_rh_audio, _rh, sizeof(RSFrameHead));

				_rh_audio.FrameSize = sizeof(fdk_mute_aac);
				_rh_audio.FrameType = RSAFrame;
				_rh = (RSFrameHead*)&_rh_audio;
				_frame_data = (const char*)fdk_mute_aac;

				_recode_mmss_audio = _audio_count * 128;
				_mmss_audio = (_audio_count + 1) * 128;
				_duration_audio = 128;

				_audio_count++;
				write_audio_frame(_rh, _frame_data);
			}
#else
			if (!_have_audio && _duration_video != 0 && _duration_video < 1001)
			{
				memcpy(&_rh_audio, _rh, sizeof(RSFrameHead));
				int ss = _duration_video * (8000 / 1000) + _record_mute_size;
				_rh_audio.FrameSize = 480; // _duration_audio is ms;
				_rh_audio.FrameType = RSAFrame;
				_rh = (RSFrameHead*)&_rh_audio;
				if (ss < 480)
				{
					_record_mute_size = ss;
					_on_pic_cb(_datas, callback_result_type::ok);
					return;
				}

				for (;;)
				{					
					_frame_data = (const char*)_mute_buf->data();

					_duration_audio = 60;
					_mmss_audio += _duration_audio;

					ss -= 480;

					if (ss < 480)
					{
						_record_mute_size = ss;
						write_audio_frame(_rh, _frame_data);
						break;
					}
					else
						write_audio_frame(_rh, _frame_data, false);
				}
			}
#endif
			else
				_on_pic_cb(_datas, callback_result_type::ok);
		}

		void write_audio_frame(const RSFrameHead* frame_head, const char* frame_buf, bool write_frame = true)
		{
			_seg_buf = _write_pos;
			//write_free();
			write_moof();

			write_b32(frame_head->FrameSize + 8);
			write_fourcc("mdat");

			//printf("_mmss_audio:%d  _recode_mmss_audio:%d  _duration_audio:%d\n", _mmss_audio, _recode_mmss_audio, _duration_audio);

			// if (_mmss_audio != _recode_mmss_audio + _duration_audio)
			// 	std::cout << "audio duration error!!!!!!!!!\n";

			_recode_mmss_audio = _mmss_audio;
			int len = (int)(_write_pos - _buf.data());
			if (_str)
			{
				_data_offset = (len + frame_head->FrameSize);
				_str = false;
			}
			else
				_data_offset += (len + frame_head->FrameSize);

			_datas->insert(_datas->end(), _buf.data(), _buf.data() + len);
	

			_write_pos = _write_pos - len;

			_datas->insert(_datas->end(), frame_buf, frame_buf + frame_head->FrameSize);
			if(write_frame)
				_on_pic_cb(_datas, callback_result_type::ok);
		}

		void reset()
		{
			_recode_buf->clear();
			_have_audio = false;
			_frist = _str = _first_auido = true;
			_data_offset = _record_Pts_video = _record_Pts_audio = _record_Subtle_video = _record_Subtle_audio = 0;
			_duration_video = _duration_audio = _mmss_video = _recode_mmss_video = _mmss_audio = _recode_mmss_audio = _segment_no = _frame_type = _audio_count  = _record_mute_size  = 0;
		}

	public:
		producer() : _dead(false), _frist(true), _str(true), _first_auido(true), _have_audio(false), _duration_video(0), _duration_audio(0), _data_offset(0), _record_Pts_video(0), _record_Pts_audio(0),
			_record_Subtle_video(0), _record_Subtle_audio(0), _mmss_video(0), _recode_mmss_video(0), _mmss_audio(0), _recode_mmss_audio(0), _frame_type(0)
		{
			_datas = std::make_shared<std::vector<unsigned char> >();
			_recode_buf = std::make_shared<std::vector<unsigned char> >();
			_frame_producer = std::make_shared<rs_fmp4::frame_producer>();
			memset(&_rh_audio, 0, sizeof(RSFrameHead));
			_segment_no = 0;
			_audio_count = 0;
			_record_mute_size = 0;
			_buf.reserve(2 * 1024);
			_write_pos = _buf.data();
			_mute_buf->reserve(480);
			for (unsigned int i = 0; i < 480; ++i)
			{
				_mute_buf->emplace_back(0xd5);
			}
		}

		~producer()
		{

		}

		void stop_ex()
		{
			HL_STRAND_ENSURE(&producer::stop_ex, shared_from_this());
			reset();
		}

		void write_frame_data_ex(const RSFrameHead* frame_head, const char* frame_buf, const callback_type& callback)
		{
            HL_STRAND_ENSURE(&producer::write_frame_data_ex, shared_from_this(), frame_head, frame_buf, callback);
            _datas->clear();
			_on_pic_cb = callback;

			if (frame_head == NULL && frame_buf == NULL)
			{
				_on_pic_cb(_datas, callback_result_type::bad_request);
				return;
			}

			_rh = (RSFrameHead*)frame_head;
			_frame_data = frame_buf;
			frame_duration(frame_head);

			if (_rh->FrameType == RSAFrame)
			{
				if (frame_head->EncodeType == AAC)
				{
					memcpy(&_rh_audio, frame_head, sizeof(RSFrameHead));
					if ((_frame_data[1] & 0x01) == 1)
					{
						_rh_audio.FrameSize -= 7;
						_rh = &_rh_audio;
						_frame_data = (const char*)_frame_data + 7;
					}
					else
					{
						_rh_audio.FrameSize -= 9;
						_rh = &_rh_audio;
						_frame_data = (const char*)_frame_data + 9;
					}
				}
				else
				{
#ifdef SUPPORT_AAC
					std::shared_ptr<std::vector<char> > buf = _pcm_aac->audio_encode(frame_head, (const char*)frame_buf);

					if (!buf)
					{
						_on_pic_cb(_datas, callback_result_type::audio);
						return;
					}

					hl::shared_buffer sb1 = hl::shared_buffer(buf->data(), buf->size(), buf);
					_rh = (RSFrameHead*)sb1.data();
					_frame_data = (char*)sb1.data() + sizeof(RSFrameHead);
#else
					if (frame_head->EncodeType == G711_U)
					{
						std::shared_ptr<std::vector<char> > buf = _encode_audio.g711u_g711a(frame_head, (const char*)frame_buf);
						if (!buf || buf->size() == 0)
						{
							_on_pic_cb(_datas, callback_result_type::audio);
							return;
						}

						memcpy(&_rh_audio, frame_head, sizeof(RSFrameHead));
						_rh_audio.FrameSize = buf->size();
						_rh = &_rh_audio;
						_frame_data = (char*)buf->data();
					}
#ifdef SUPPORT_AUDIO_G726
					else if (frame_head->EncodeType == G726_16KBPS || frame_head->EncodeType == 0x24/*MEDIA_G726_16KBPS*/ || frame_head->EncodeType == G726_32KBPS || frame_head->EncodeType == 0x26/*MEDIA_G726_32KBPS*/)
					{
						std::shared_ptr<std::vector<char> > buf = _encode_audio.g726_g711a(frame_head, (const char*)frame_buf);
						if (!buf || buf->size() == 0)
						{
							_on_pic_cb(_datas, callback_result_type::audio);
							return;
						}

						memcpy(&_rh_audio, frame_head, sizeof(RSFrameHead));
						_rh_audio.FrameSize = buf->size();
						_rh = &_rh_audio;
						_frame_data = (char*)buf->data();

					}
#endif
					else if (frame_head->EncodeType == G711_A)
					{
						unsigned int hisi_head_size = 0;
						unsigned short* audio_pack = (unsigned short*)frame_buf;
						if (audio_pack[0] == 0x0100 && audio_pack[1] == (frame_head->AudioHead.PackLen - 4) >> 1)
							hisi_head_size = 4;

						memcpy(&_rh_audio, frame_head, sizeof(RSFrameHead));
						_rh_audio.FrameSize = frame_head->FrameSize - hisi_head_size;
						_rh = &_rh_audio;
						_frame_data = (char*)frame_buf + hisi_head_size;
					}
#endif			
				}

				_have_audio = true;
				if (_record_Pts_audio == 0)
				{
#ifdef SUPPORT_AAC
					_duration_audio = 128;
					_recode_mmss_audio = _recode_mmss_audio;
					_mmss_audio = _recode_mmss_audio + 128;
					_record_Subtle_audio = 0;
#else
					_duration_audio = 60;
					_recode_mmss_audio = _recode_mmss_audio;
					_mmss_audio = _recode_mmss_audio + 60;
					_record_Subtle_audio = 0;
#endif
				}

				_have_audio = true;
				if (_record_Pts_audio == 0)
				{
#ifdef SUPPORT_AAC
					_duration_audio = 128;
					_recode_mmss_audio = _recode_mmss_audio;
					_mmss_audio = _recode_mmss_audio + 128;
					_record_Subtle_audio = 0;
#else
					_duration_audio = 60;
					_recode_mmss_audio = _recode_mmss_audio;
					_mmss_audio = _recode_mmss_audio + 60;
					_record_Subtle_audio = 0;
#endif
				}

				_record_Pts_audio = _rh->Pts;

				write_audio_frame(_rh, _frame_data);
			}
			else
			{
				if (_frame_type == 0)
					_frame_type = frame_head->EncodeType;
				else
				{
					if (_frame_type != frame_head->EncodeType)
					{
						_on_pic_cb(_datas, callback_result_type::fail);
						return;
					}
				}
			
				if (!(_rh->EncodeType == RSVideoEncodeH264 || _rh->EncodeType == RSVideoH264FFMPEG || _rh->EncodeType == RSVideoEncodeH265 || _rh->EncodeType == RSVideoH265FFMPEG))
				{
					_on_pic_cb(_datas, callback_result_type::unsupported_media_type);
					return;
				}

				if (!parse_and_get_frame())
				{
					std::cout << "video frame error!!!!!!!!!\n";
					_on_pic_cb(_datas, callback_result_type::fail);
					return;
				}

				_record_Pts_video = _rh->Pts;

				if (_frist)
				{
					_frist = false;
					write_ftyp();
					write_moov();
					int len = (int)(_write_pos - _buf.data());
					_data_offset += len;
					_duration_video = 10;
					_mmss_video = 10;
					_recode_mmss_video = 0;
					_record_Subtle_video = 0;
					last_t = (_rh->Time) / 1000;
				}

				on_write_internal(frame_head, frame_buf);
			}
		}

		void write_frame_data(const RSFrameHead* frame_head, const char* frame_buf)
		{
			HL_STRAND_ENSURE(&producer::write_frame_data, shared_from_this(), frame_head, frame_buf);
			if (_dead)
				return;

			if (frame_head == NULL && frame_buf == NULL)
			{
				_on_pic_cb(_datas, callback_result_type::bad_request);
				return;
			}

			_rh = (RSFrameHead*)frame_head;
			_frame_data = frame_buf;
			frame_duration(frame_head);

			if (_rh->FrameType == RSAFrame)
			{
				_have_audio = true;
				if (_record_Pts_audio == 0)
				{
#ifdef SUPPORT_AAC
					_duration_audio = 128;
					_recode_mmss_audio = _recode_mmss_audio;
					_mmss_audio = _recode_mmss_audio + 128;
					_record_Subtle_audio = 0;
#else
					_duration_audio = 60;
					_recode_mmss_audio = _recode_mmss_audio;
					_mmss_audio = _recode_mmss_audio + 60;
					_record_Subtle_audio = 0;
#endif
				}

				_record_Pts_audio = _rh->Pts;

				write_audio_frame(_rh, _frame_data);		
			}
			else
			{
				if (_frame_type == 0)
					_frame_type = frame_head->EncodeType;
				else
				{
					if (_frame_type != frame_head->EncodeType)
					{
                        _on_pic_cb(_datas, callback_result_type::fail);
						return;
					}
				}

				if (!(_rh->EncodeType == RSVideoEncodeH264 || _rh->EncodeType == RSVideoH264FFMPEG || _rh->EncodeType == RSVideoEncodeH265 || _rh->EncodeType == RSVideoH265FFMPEG))
				{
                    _on_pic_cb(_datas, callback_result_type::unsupported_media_type);
					return;
				}

				if (!parse_and_get_frame())
				{
					std::cout << "video frame error!!!!!!!!!\n";
					_on_pic_cb(_datas, callback_result_type::fail);
					return;
				}
				
				_record_Pts_video = _rh->Pts;

				if (_frist)
				{
					_frist = false;
					write_ftyp();
					write_moov();
					int len = (int)(_write_pos - _buf.data());
					_data_offset += len;
					_duration_video = 10;
					_mmss_video = 10;
					_recode_mmss_video = 0;
					_record_Subtle_video = 0;
					last_t = (_rh->Time) / 1000;
				}
			
				on_write_internal(frame_head, frame_buf);
			}
		}

		bool start(unsigned int channel, unsigned int type, unsigned int chrome)
		{
			return _frame_producer->start(channel, type, chrome);
		}

		void get_frame(const callback_type &callback)
		{
			HL_STRAND_ENSURE(&producer::get_frame, shared_from_this(), callback);
			_datas->clear();
			_on_pic_cb = callback;
			_frame_producer->get(HL_STRAND_BIND(&producer::write_frame_data, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
		}

		void stop()
		{
			HL_STRAND_ENSURE(&producer::stop, shared_from_this());
			if (_dead)
				return;

			_dead = true;
			reset();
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
}
