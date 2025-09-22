#pragma once
#include <vector>
#include <hl/smart_buffer.h>
#include <mp4_packups/g711_aac.h>
namespace rs_mp4
{
	namespace _detail
	{
		enum
		{
			mdat_offset = 36,
			max_size = 10 * 1024 * 1024,
			max_pts_fiff = 1500,   
			frist_frame_duration = 10,    
			buf_size = 2 * 1024 * 1024
		};

		struct stbl_information
		{
			unsigned int stts{ 0 };
			unsigned int stsz{ 0 };
			unsigned int stco{ 0 };
		};

		struct frame_info    
		{
			const char* vps;
			size_t vps_size;
			const char* sps;
			size_t sps_size;
			const char* pps;
			size_t pps_size;
			std::vector<hl::shared_buffer> pic;
			frame_info();
			void reset();
			unsigned int get_nals_size();
			bool set_h265_nal(const char* nal, const char* nal_end);
			bool set_h264_nal(const char* nal, const char* nal_end);
			bool parse(const RSFrameHead* frame_head, const char* frame_buf, unsigned int size = 0);
		};

		struct record_information   
		{
			enum write_type
			{
				write_video,
				write_audio,
				all
			};
			bool is_change{ false };
			bool have_audio{ false };
			bool store_frame_head{ false };
			FILE* video_file{ NULL };
			FILE* audio_file{ NULL };
			unsigned char video_type{ 0 };
			unsigned char last_video_type{ 0 };
			unsigned char audio_type{ 0 };
			unsigned char frameRate{ 0 };
			unsigned short height{ 0 };
			unsigned short last_height{ 0 };
			unsigned short width{ 0 };
			unsigned short last_width{ 0 };
			unsigned short samplerate{ 0 };
			unsigned short channels{ 0 };
			unsigned short audioSpecificConfig{ 0 };   
			unsigned int hisi_head_size{ 0 };
			unsigned int segment_no{ 0 };
			unsigned int audio_segment_no{ 0 };
			unsigned int data_offset{ 0 };
			std::string video_path;
			std::string audio_path;
			frame_info moov_info;

			std::shared_ptr<std::vector<unsigned char> > buf{ std::make_shared<std::vector<unsigned char> >() };   
			std::shared_ptr<std::vector<stbl_information, std::allocator<stbl_information> > > video{ std::make_shared<std::vector<stbl_information, std::allocator<stbl_information> > >() };
			std::shared_ptr<std::vector<stbl_information, std::allocator<stbl_information> > > audio{ std::make_shared<std::vector<stbl_information, std::allocator<stbl_information> > >() };
			std::shared_ptr<std::vector<unsigned char> > video_stss{ std::make_shared<std::vector<unsigned char> >() };
			record_information();
			void reset();
			void delete_temporary_file();
			bool open_file(const std::string& path);
			bool write_file(write_type type);
			void write_vector_data(std::shared_ptr<std::vector<unsigned char> >& vector, unsigned int data);
			void video_record(RSFrameHead* rh, const char* data, frame_info info);
			void audio_record(RSFrameHead* rh, const char* data);
			void video_stbl_record(RSFrameHead* rh, unsigned int duration, unsigned int size);
			void audio_stbl_record(RSFrameHead* rh, unsigned int duration);
		};

		struct correct_pts   
		{
			bool frist{ false };
			unsigned int mmss_duration{ 0 };   
			unsigned int record_Subtle{ 0 };
			unsigned int correct_diff{ 0 };   

			unsigned long long pre_pts{ 0 };   
			void reset();
			unsigned int calculate_duration(unsigned long long pts, unsigned int f_audio_duration = 0);
		};
	}

	class muxer
	{
		bool _frist{ true };
		FILE* _file{ NULL };
		const char* _frame_data{ NULL };
		char* _write_pos{ NULL };
		RSFrameHead* _rh;
#ifdef SUPPORT_AUDIO_G726
		RSFrameHead _audio_rh;
		encode_audio _encode_audio;
#endif
		_detail::frame_info _frame_info;
		_detail::record_information _record;
		_detail::correct_pts _duration_video;
		_detail::correct_pts _duration_audio;

		std::shared_ptr<std::vector<hl::shared_buffer> > _datas{ std::make_shared<std::vector<hl::shared_buffer> >() };
		std::shared_ptr<std::vector<char> > _buf = std::make_shared<std::vector<char> >();
		void reset();
		template <typename T>
		static void write_byte(char*& write_pos, T t)
		{
			const char* p = (const char*)&t + (sizeof(t) - 1);
			for (unsigned int i = 0; i < sizeof(t); ++i)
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
				write_byte(_old_pos, (unsigned int)(*_write_pos - _old_pos));
			}
		};

		template <typename T>
		void write_byte(T val)
		{
			unsigned int len = _write_pos - _buf->data();
			if ((_detail::buf_size - len) < sizeof(val))
			{
				if(!write_data_to_file((void*)(_buf->data()), len))
					return;
				_write_pos = _write_pos - len;
			}
			write_byte(_write_pos, val);
		}
		void write_fourcc(const char* val);
		void write_data(const void* data, size_t length);
		void write_c_string(const char* str);
		void write_ftyp();
		void write_moov();
		void write_mvhd();
		void write_trak();
		void write_tkhd();
		void write_mdia();
		void write_mdhd();
		void write_hdlr();
		void write_minf();
		void write_vmhd();
		void write_dinf();
		void write_dref();
		void write_url();
		void write_stbl();
		void write_stsd();
		void write_avc1();
		void write_avcC();
		void write_hev1();
		void write_hvcC();
		void write_stts();
		void write_stsc();
		void write_stsz();
		void write_stco();
		void write_stss();
		void write_audio_trak();
		void write_audio_tkhd();
		void write_audio_mdia();
		void write_audio_mdhd();
		void write_audio_hdlr();
		void write_audio_minf();
		void write_audio_smhd();
		void write_audio_dinf();
		void write_audio_dref();
		void write_audio_url();
		void write_audio_stbl();
		void write_audio_stsd();
		void write_audio_type();
		void write_audio_esds();
		void write_audio_stts();
		void write_audio_stsc();
		void write_audio_stsz();
		void write_audio_stco();
		void write_nual_frame();
		bool write_data_to_file(void* data, size_t size, bool is_seek = false);
		int A_frame_handle();
		int V_frame_handle();
	public:
		muxer();
		bool start(const std::string& path_with_filename, const std::string& path1, bool store_frame_head = false);// path_with_filename:·�����ļ��� path1:��ʱ�ļ�·��(/log/0/ ͬʱд�����ļ���Ҫ������ʱ�ļ�ƴ�� /log/0/ch1 /log/0/ch2 ....) store_frame_head: ��¼I֡��?
		int write_frame(const void* data, size_t size); // 0 success, -1 false, 1 Switch files 
		bool stop();
	};
}