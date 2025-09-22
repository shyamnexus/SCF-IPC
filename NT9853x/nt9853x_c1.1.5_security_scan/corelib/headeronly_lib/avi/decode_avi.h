#pragma once
#include <iostream>
#ifdef _MSC_VER
#include <rs_common/RSFrame.h>
#include "dbg.h"
#else
#include <rs_common/RSFrame.h>
#include <hl/strand.h>
#include <avi/dbg.h>
#endif
#include <vector>
#include <memory>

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
	class demuxer
	{
		bool _frist{ false };
		bool _read_frist{ false };
		std::string _path;
		RSFrameHead _video_rh;
		RSFrameHead _audio_rh;
		int64_t _duration{ 0 };
		char _frame_type{ 0 };
		char _encode_type{ 0 };
		char _audio_encode_type{ 0 };
		char _channels{ 0 };
		unsigned short _width{ 0 };
		unsigned short _height{ 0 };
		unsigned int _samplerate{ 0 };
		unsigned int _frame_no_v{ 0 };
		unsigned int _frame_no_a{ 0 };
		unsigned int _frame_size{ 0 };
		unsigned long long _pts{ 0 };
		unsigned long long _time{ 0 };
		AVFormatContext* _ifmt_ctx{ NULL };
		AVPacket _pkt;
		int _videoindex{ -1 };
		int _audioindex{ -1 };
		void write_video_head();
		void write_audio_head();
		std::shared_ptr<std::vector<unsigned char> > read_data();
		bool demuxer_init();
	public:
		demuxer();
		bool open(std::string path);
		std::shared_ptr<std::vector<unsigned char> > read_frame();
		void GetTimeRange(unsigned long long& beginTime, unsigned long long& endTime);
		bool SeekByTime(unsigned int time);
		void stop();
	};
}