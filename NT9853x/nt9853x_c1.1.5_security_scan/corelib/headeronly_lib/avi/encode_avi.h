#pragma once
#include <iostream>
#include <fstream>

#ifdef _MSC_VER
#include <rs_common/RSFrame.h>
#include "dbg.h"
#include <vector>
#else
#include <rs_common/RSFrame.h>
#include <hl/strand.h>
#include <avi/dbg.h>
#include <vector>
#endif

extern "C"
{
#include <libavutil/avassert.h>
#include <libavutil/channel_layout.h>
#include <libavutil/opt.h>
#include <libavutil/mathematics.h>
#include <libavformat/avformat.h>
#include <libswresample/swresample.h>
#include <libavcodec/avcodec.h>
};

namespace rs_avi
{
	enum class audio_type
	{
		g711a = 0x0006,
		g711u = 0x0007,
		aac = 0x00ff
	};
#ifdef SUPPORT_AUDIO_G726
	namespace detail
	{
		class encode_audio
		{
			std::shared_ptr<std::vector<char> > _buf2;
			std::shared_ptr<std::vector<char> > _buf3;
			bool _frist{ true };
			int _buf_len;
			int _buf1_len;

			AVCodecContext* _context = NULL;
			AVPacket _avpkt;
			AVFrame* _decoded_frame = NULL;
		public:
			encode_audio();
			std::shared_ptr<std::vector<char> > g711a_encode(const uint8_t* data, size_t size);
			std::shared_ptr<std::vector<char> > g726_decode(const RSFrameHead* frame_head, const char* frame_buf);
			std::shared_ptr<std::vector<char> > g726_g711a(const RSFrameHead* frame_head, const char* frame_buf);
		};
	}
#endif
	class muxer
	{
		bool _frist_v{ true };
		bool _frist_a{ true };
		bool _is_h265{ true };
		bool _is_change{ false };
		std::string _file_name;
		RSFrameHead* _rh{ NULL };
		unsigned char* _data{ NULL };
		AVFormatContext* _ofmt_ctx{ NULL };
		unsigned char _video_type{ 0 };
		unsigned char _audio_type_1{ 0 };
		unsigned char _frameRate{ 0 };
		unsigned short _height{ 0 };
		unsigned short _last_height{ 0 };
		unsigned short _width{ 0 };
		unsigned short _last_width{ 0 };
		unsigned int _duration_video{ 0 };
		unsigned int _duration_audio{ 0 };
		unsigned int _record_Subtle_video{ 0 };
		unsigned int _record_Subtle_audio{ 0 };
		unsigned long long _record_Pts_video{ 0 };
		unsigned long long _record_Pts_audio{ 0 };
		unsigned int _mmss_video{ 0 };
		unsigned int m_frameNum{ 0 };
		unsigned int m_frameNum_a{ 0 };
		unsigned int _audio_size{ 0 };
		unsigned int _one_frame_time{ 48 }; //
		int _samplerate{ 0 };
		int _count{ 0 };
#ifdef SUPPORT_AUDIO_G726
		detail::encode_audio _encode_audio;
		RSFrameHead _audio_rh;
#endif
		audio_type _audio_type{ audio_type::aac };
		void tidy();
		void frame_duration(const RSFrameHead* frame_head);
		bool add_mute(unsigned int count);
		bool write();
		bool video_stream();
		bool audio_stream();
		bool write_head();
		void amend_file_tag();
	public:
		muxer();
		~muxer();
		int write_frame(const void* data, size_t size);  // 0 success, -1 false, 1 Switch files 
		void start(const std::string& path, int samplerate = 8000);
		void stop();
	};
}