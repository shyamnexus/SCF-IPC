#pragma once
#include <iostream>
#include <memory>
#include <vector>
#include <string>
#include <rs_common/RSFrame.h>
#include <hl/pp.h>
#include <boost/format.hpp>
extern "C"
{
#include <libavcodec/avcodec.h>
#include <libswresample/swresample.h>
#include <libavformat/avformat.h>
}
#ifdef _WIN32
#pragma comment(lib,"avcodec.lib")
#pragma comment(lib,"avformat.lib")
#pragma comment(lib,"swresample.lib")
#pragma comment(lib,"avutil.lib")
#endif // _WIN32

#ifndef BOOST_PP_LOCAL_LIMITS
#define BOOST_PP_LOCAL_LIMITS (0, 19)
#define BOOST_PP_LOCAL_MACRO(n) \
    HL_PP_ENUM_TEMPLATE(n, typename Arg) \
    inline void __TRANSCODE_DBG_I(const std::string& module, const std::string& func, int line,  BOOST_PP_IF(n, const std::string &f, const std::string &f = "")  BOOST_PP_COMMA_IF(n) BOOST_PP_ENUM_BINARY_PARAMS(n, Arg, const& arg)) \
        { \
			std::cout << (boost::format("<%1%> [%2%:%3%] : ") % module % func % line).str() + (boost::format(f) HL_PP_ENUM_PARAMS(n, % arg)).str() + "\n"; \
        }

#include BOOST_PP_LOCAL_ITERATE()
#endif

#define TRANSCODE_DBG(module, ...)  __TRANSCODE_DBG_I(module, __FUNCTION__, __LINE__, ##__VA_ARGS__)

#define TRANSCODE_AUDIO_DBG(...)  TRANSCODE_DBG("AUDIO_TRANSCODE", ##__VA_ARGS__)
namespace transcode
{
	class audio_transcode
	{
		bool _decode_init{ false };
		bool _encode_init{ false };
		int _pcm_cr{ 0 };
		AVCodec* _decode_codec = NULL;
		AVCodecContext* _decode_cod_ctx = NULL;
		AVCodec* _encode_codec = NULL;
		AVCodecContext* _encode_cod_ctx = NULL;
		AVPacket _packet;
		AVFrame* _frame = NULL;
		std::shared_ptr<std::vector<char>> _back_buf;

		bool g711_decode_init(AVCodecID ID, const RSFrameHead* frame_head)
		{
			if (!frame_head)
			{
				TRANSCODE_AUDIO_DBG("frame_head ptr pointing to NULL");
				return false;
			}
			av_init_packet(&_packet);
			_decode_codec = avcodec_find_decoder(ID);
			if (!_decode_codec)
			{
				TRANSCODE_AUDIO_DBG("find decoder error");
				return false;
			}
			_decode_cod_ctx = avcodec_alloc_context3(_decode_codec);
			_decode_cod_ctx->sample_rate = frame_head->AudioHead.SampleRate;
			_decode_cod_ctx->channels = (int)frame_head->AudioHead.Channels;
			_decode_cod_ctx->bits_per_coded_sample = frame_head->AudioHead.BitsPerSample;
			_decode_cod_ctx->codec_type = AVMEDIA_TYPE_AUDIO;
			_pcm_cr = 2;
			if (avcodec_open2(_decode_cod_ctx, _decode_codec, NULL) != 0)
			{
				TRANSCODE_AUDIO_DBG("open decoder error");
				return false;
			}
			if (!_frame)
			{
				if (!(_frame = av_frame_alloc()))
				{
					TRANSCODE_AUDIO_DBG("frame alloc error");
					return false;
				}
			}
			return true;
		}

		bool g711_encode_init(AVCodecID ID)
		{
			_encode_codec = avcodec_find_encoder(ID);
			if (!_encode_codec)
			{
				TRANSCODE_AUDIO_DBG("find encoder error");
				return false;
			}
			_encode_cod_ctx = avcodec_alloc_context3(_encode_codec);
			_encode_cod_ctx->channels = _decode_cod_ctx->channels;
			_encode_cod_ctx->sample_rate = _decode_cod_ctx->sample_rate;
			_encode_cod_ctx->sample_fmt = AV_SAMPLE_FMT_S16;
			_encode_cod_ctx->channel_layout = av_get_default_channel_layout(_decode_cod_ctx->channels);
			_encode_cod_ctx->codec_type = AVMEDIA_TYPE_AUDIO;
			_pcm_cr = 2;
			if (avcodec_open2(_encode_cod_ctx, _encode_codec, NULL) != 0)
			{
				TRANSCODE_AUDIO_DBG("open encoder error");
				return false;
			}
			return true;
		}

		bool g726_decode_init(const RSFrameHead* frame_head)
		{
			if (!frame_head)
			{
				TRANSCODE_AUDIO_DBG("frame_head ptr pointing to NULL");
				return false;
			}
			av_init_packet(&_packet);
			_decode_codec = avcodec_find_decoder(AV_CODEC_ID_ADPCM_G726);
			if (!_decode_codec)
			{
				TRANSCODE_AUDIO_DBG("find decoder error");
				return false;
			}
			_decode_cod_ctx = avcodec_alloc_context3(_decode_codec);
			if (frame_head->EncodeType == G726_16KBPS || frame_head->EncodeType == RSAudioEncodeG726_16KBPS_ASF)
			{
				_decode_cod_ctx->bit_rate = 16000;
				_decode_cod_ctx->bits_per_coded_sample = 16000/ frame_head->AudioHead.SampleRate;
				_pcm_cr = 8;
			}
			else if (frame_head->EncodeType == G726_24KBPS || frame_head->EncodeType == RSAudioEncodeG726_24KBPS_ASF)
			{
				_decode_cod_ctx->bit_rate = 24000;
				_decode_cod_ctx->bits_per_coded_sample = 24000 / frame_head->AudioHead.SampleRate;
				_pcm_cr = 6;
			}
			else if (frame_head->EncodeType == G726_32KBPS || frame_head->EncodeType == RSAudioEncodeG726_32KBPS_ASF)
			{
				_decode_cod_ctx->bit_rate = 32000;
				_decode_cod_ctx->bits_per_coded_sample = 32000 / frame_head->AudioHead.SampleRate;
				_pcm_cr = 4;
			}
			else if (frame_head->EncodeType == G726_40KBPS || frame_head->EncodeType == RSAudioEncodeG726_40KBPS_ASF)
			{
				_decode_cod_ctx->bit_rate = 40000;
				_decode_cod_ctx->bits_per_coded_sample = 40000 / frame_head->AudioHead.SampleRate;
				_pcm_cr = 4;
			}
			_decode_cod_ctx->sample_rate = frame_head->AudioHead.SampleRate;
			_decode_cod_ctx->channels = (int)frame_head->AudioHead.Channels;
			_decode_cod_ctx->codec_type = AVMEDIA_TYPE_AUDIO;
			if (avcodec_open2(_decode_cod_ctx, _decode_codec, NULL) != 0)
			{
				TRANSCODE_AUDIO_DBG("open decoder error");
				return false;
			}
			if (!_frame)
			{
				if (!(_frame = av_frame_alloc()))
				{
					TRANSCODE_AUDIO_DBG("frame alloc error");
					return false;
				}
			}
			return true;
		}

		bool do_encode()
		{
			_back_buf->clear();
			av_packet_unref(&_packet);
			if (avcodec_send_frame(_encode_cod_ctx, _frame) != 0)
			{
				TRANSCODE_AUDIO_DBG("send frame to encode thread error");
				return false;
			}
			if (avcodec_receive_packet(_encode_cod_ctx, &_packet) != 0)
			{
				TRANSCODE_AUDIO_DBG("receive decode packet error");
				return false;
			}
			_back_buf->insert(_back_buf->end(), _packet.data, _packet.data + _packet.size);
			return true;
		}

		bool do_decode(const void* frame_buf, size_t frame_size)
		{
			if (!frame_buf)
			{
				TRANSCODE_AUDIO_DBG("frame buf empty");
				return false;
			}
			int out_len = frame_size * _pcm_cr;
			if (out_len > 4 * 1024 * 1024)
			{
				TRANSCODE_AUDIO_DBG("frame size too big");
				return false;
			}
			_back_buf->clear();
			int hisi_size = 0;
			struct hisi_head
			{
				unsigned short head;
				unsigned short len;
			};
			hisi_head* h_head = (hisi_head*)(frame_buf);
			if (h_head->head == 0x0100 && h_head->len == (frame_size - 4) >> 1)
				hisi_size = 4;
			av_frame_unref(_frame);
			_packet.data = (uint8_t*)frame_buf + hisi_size;
			_packet.size = frame_size - hisi_size;
			if (avcodec_send_packet(_decode_cod_ctx, &_packet) < 0)
			{
				TRANSCODE_AUDIO_DBG("send packet to decode thread error");
				return false;
			}
			if (avcodec_receive_frame(_decode_cod_ctx, _frame) < 0)
			{
				TRANSCODE_AUDIO_DBG("receive decode frame error");
				return false;
			}
			int decode_data_size = av_samples_get_buffer_size(NULL, _decode_cod_ctx->channels, _frame->nb_samples, _decode_cod_ctx->sample_fmt, 1);
			_back_buf->insert(_back_buf->end(), _frame->data[0], _frame->data[0] + decode_data_size);
			return true;
		}
	public:
		audio_transcode()
		{
		}
		
		~audio_transcode()
		{
			if (_frame)
				av_frame_free(&_frame);
			if (_decode_cod_ctx)
			{
				avcodec_close(_decode_cod_ctx);
				avcodec_free_context(&_decode_cod_ctx);
			}
			if (_encode_cod_ctx)
			{
				avcodec_close(_encode_cod_ctx);
				avcodec_free_context(&_encode_cod_ctx);
			}
		}

		void init_transcode_to_pcm(const RSFrameHead* frame_head)
		{
			if (!frame_head)
			{
				TRANSCODE_AUDIO_DBG("frame_head ptr pointing to NULL");
				return;
			}
			if (!_decode_init)
			{
				_back_buf = std::make_shared<std::vector<char>>();
				switch (frame_head->EncodeType)
				{
				case G711_A:
					_decode_init = g711_decode_init(AV_CODEC_ID_PCM_ALAW, frame_head);
					break;
				case G711_U:
					_decode_init = g711_decode_init(AV_CODEC_ID_PCM_MULAW, frame_head);
					break;
				case G726_16KBPS:
				case RSAudioEncodeG726_16KBPS_ASF:
				case G726_24KBPS:
				case RSAudioEncodeG726_24KBPS_ASF:
				case G726_32KBPS:
				case RSAudioEncodeG726_32KBPS_ASF:
				case G726_40KBPS:
				case RSAudioEncodeG726_40KBPS_ASF:
					_decode_init = g726_decode_init(frame_head);
					break;
				default:
					break;
				}
			}
		}

		std::shared_ptr<std::vector<char>> transcode_to_pcm(const void* frame_buf, size_t frame_size)
		{
			if (!frame_buf)
			{
				TRANSCODE_AUDIO_DBG("frame buf empty");
				return std::shared_ptr<std::vector<char>>();
			}
			if (!_decode_init)
			{
				TRANSCODE_AUDIO_DBG("decoder not init");
				return std::shared_ptr<std::vector<char>>();
			}
			if (!do_decode(frame_buf, frame_size))
			{
				TRANSCODE_AUDIO_DBG("transcode to pcm error");
				return std::shared_ptr<std::vector<char>>();
			}
			return _back_buf;
		}

		std::shared_ptr<std::vector<char>> transcode_to_g711a(const void* frame_buf, size_t frame_size)
		{
			if (!frame_buf)
			{
				TRANSCODE_AUDIO_DBG("frame buf empty");
				return std::shared_ptr<std::vector<char>>();
			}
			transcode_to_pcm(frame_buf, frame_size);
			if (_back_buf->empty())
				return std::shared_ptr<std::vector<char>>();
			if (!_encode_init)
			{
				_encode_init = g711_encode_init(AV_CODEC_ID_PCM_ALAW);
				if (!_encode_init)
				{
					TRANSCODE_AUDIO_DBG("encoder init error");
					return std::shared_ptr<std::vector<char>>();
				}
			}
			if (!do_encode())
			{
				TRANSCODE_AUDIO_DBG("transcode to g711a error");
				return std::shared_ptr<std::vector<char>>();
			}
			return _back_buf;
		}

		std::shared_ptr<std::vector<char>> transcode_to_g711u(const void* frame_buf, size_t frame_size)
		{
			if (!frame_buf)
			{
				TRANSCODE_AUDIO_DBG("frame buf empty");
				return std::shared_ptr<std::vector<char>>();
			}
			transcode_to_pcm(frame_buf, frame_size);
			if (_back_buf->empty())
				return std::shared_ptr<std::vector<char>>();
			if (!_encode_init)
			{
				_encode_init = g711_encode_init(AV_CODEC_ID_PCM_MULAW);
				if (!_encode_init)
				{
					TRANSCODE_AUDIO_DBG("encoder init error");
					return std::shared_ptr<std::vector<char>>();
				}
			}
			if (!do_encode())
			{
				TRANSCODE_AUDIO_DBG("transcode to g711u error");
				return std::shared_ptr<std::vector<char>>();
			}
			return _back_buf;
		}
	};
}