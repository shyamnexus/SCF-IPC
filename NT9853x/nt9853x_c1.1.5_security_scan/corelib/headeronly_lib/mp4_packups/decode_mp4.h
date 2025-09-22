#pragma once
#include <iostream>
#ifdef _MSC_VER
#include "g711_aac.h"
#else
#include <mp4_packups/g711_aac.h>
#endif
#include <boost/shared_ptr.hpp>
#include <boost/make_shared.hpp>
extern "C"
{
#include <libavutil/avassert.h>
#include <libavutil/channel_layout.h>
#include <libavutil/opt.h>
#include <libavcodec/avcodec.h>
#include <libavutil/mathematics.h>
#include <libavformat/avformat.h>
#include <libswresample/swresample.h>
};
namespace rs_mp4
{
	class demuxer
	{
		bool _frist;
		bool _key_frame;
		std::string _path;
		RSFrameHead _video_rh;
		RSFrameHead _audio_rh;
		encode_audio _encode_audio;
		char _audio_encode_type{ 0 };
		unsigned int _index;
		unsigned int _key_frame_count;
		unsigned int _size;
		int64_t _duration;
		char _frame_type;
		char _encode_type;
		char _channels;
		unsigned short _width;
		unsigned short _height;
		unsigned short _IFrameNoOffset;
		unsigned int _samplerate;
		unsigned int _frame_no_v;
		unsigned int _frame_no_a;
		unsigned int _frame_size;
		unsigned long long _pts;
		unsigned long long _time;
		AVFormatContext* _ifmt_ctx;
		AVPacket _pkt;
		int _videoindex;
		int _audioindex;
	private:
		void write_video_head();
		void write_audio_head();
		boost::shared_ptr<std::vector<unsigned char> > read_data();
		bool demuxer_init();
	public:
		demuxer();
		bool open(std::string path);
		boost::shared_ptr<std::vector<unsigned char> > read_frame();
		void GetTimeRange(unsigned long long& beginTime, unsigned long long& endTime);
		bool SeekByTime(unsigned int time);
		void stop();
	};
}