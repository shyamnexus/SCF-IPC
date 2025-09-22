#pragma once
#include <rs_buffer/rs_buffer.h>
#include <rs_common/RSFrame.h>
#include <rs_common/net_interface.h>

#include <hl/strand.h>
#include <fmp4/g711_aac.h>
#include <boost/asio/io_context.hpp>
#include <boost/asio/steady_timer.hpp>

void write1();

namespace rs_fmp4
{
	class frame_producer : public hl::strand::cpu, public std::enable_shared_from_this<frame_producer>
	{
		bool _dead;
		bool _frist;
		bool _mandatory_I;
		bool _have_frame;
		rs_buffer::asyn_read _ar;
		rs_buffer::shared_buffer _sb;
		hl::shared_buffer _sb1;
		RSFrameHead* _rh;
#ifdef SUPPORT_AAC
		std::shared_ptr<pcm_aac> _pcm_aac;
#endif
		encode_audio _encode_audio;
		unsigned int _channel;
		unsigned int _type;
		unsigned int _chrome;

		hl::strand::callback<void(const RSFrameHead* frame_head, const char* frame_buf)> _callback;
		boost::asio::steady_timer _timer;

		void fmp4_sender_internal()
		{
			if (_dead)
				return;

			if (_frist)
			{
				_frist = false;
				timer();
			}
			_ar.read(HL_STRAND_BIND(&frame_producer::read_callback, shared_from_this(), std::placeholders::_1));
		}

		void read_callback(const rs_buffer::weak_buffer& wb)
		{
			HL_STRAND_ENSURE(&frame_producer::read_callback, shared_from_this(), wb);
			read_callback_internal(wb);
		}

		void on_timer()
		{
			if (_dead)
				return;

			if(!_have_frame)
				_callback(NULL, NULL);
		}

		void timer()
		{
			_timer.expires_after(boost::asio::chrono::milliseconds(18 * 1000));
			_timer.async_wait(HL_STRAND_BIND(&frame_producer::on_timer, shared_from_this()));
		}

		void read_callback_internal(const rs_buffer::weak_buffer& wb)
		{
			if (_dead)
				return;

			_sb = wb;
			RSFrameHead* rh = (RSFrameHead*)_sb.data();
			char* data = (char*)(rh + 1);
		
			if (rh)
			{
				if (_mandatory_I && rh->FrameType != 'I')
				{
					fmp4_sender_internal();
					return;
				}
				else
					_mandatory_I = false;

				if ((rh->EncodeType == RSVideoEncodeH264 || rh->EncodeType == RSVideoH264FFMPEG) && rh->bVirtualIEnable == 1 && _chrome == 1)
				{
					if (!net_interface::forced_ipc_iframe(_channel, _type))
					{
						printf("forced ipc iframe fail!!!\n");
					}
					printf("forced ipc iframe success!!!\n");
					_mandatory_I = true;
					_chrome = 0;
					fmp4_sender_internal();
					return;
				}

				_have_frame = true;
				if (rh->FrameType != RSAFrame)
				{		
					if (_sb.frame_info.access().IsObject())
					{
	/*					auto it = _sb.frame_info.access().FindMember("over");
						if (it == _sb.frame_info.access().MemberEnd())
						{
							_callback(rh, data);
							return;
						}

						if (!it->value.IsBool())
						{
							_callback(rh, data);
							return;
						}*/
						auto it = _sb.frame_info.access().FindMember("bHide");
						if (it == _sb.frame_info.access().MemberEnd())
						{
							_callback(rh, data);
							return;
						}

						if (!it->value.IsBool())
						{
							_callback(rh, data);
							return;
						}

						if (it->value.GetBool())
						{
							auto its = _sb.frame_info.access().FindMember("pts");

							if (its == _sb.frame_info.access().MemberEnd())
							{
								_callback(rh, data);
								return;
							}

							if (!its->value.IsUint64())
							{
								_callback(rh, data);
								return;
							}

							memcpy(_rh, rh, sizeof(RSFrameHead));

							_rh->Pts = its->value.GetUint64() - 1000;
							_callback(_rh, data);
						}
					}				
					else
						_callback(rh, data);
					return;
				}
				else
				{	
					if (rh->EncodeType == AAC)
					{
#ifdef SUPPORT_AAC
						memcpy(_rh, rh, sizeof(RSFrameHead));
						if ((data[1] & 0x01) == 1)
						{
						 	_rh->FrameSize -= 7;
						 	data = data + 7;
						}
						else
						{
						 	_rh->FrameSize -= 9;
							data = data + 9;
						}

						_callback(_rh, data);
#else
						fmp4_sender_internal();
						return;
#endif
					}
					else
					{
#ifdef SUPPORT_AAC
						std::shared_ptr<std::vector<char> > buf = _pcm_aac->audio_encode(rh, data);

						if (!buf)
						{
							fmp4_sender_internal();
							return;
						}

						 _sb1 = hl::shared_buffer(buf->data(), buf->size(), buf);

						 RSFrameHead* rh = (RSFrameHead*)_sb1.data();
						 char* data = (char*)(rh + 1);
						 _callback(rh, data);
#else

						if (rh->EncodeType != G711_A)
						{
							std::shared_ptr<std::vector<char> > buf = std::make_shared<std::vector<char> >();
							 if(rh->EncodeType == G711_U)
								buf = _encode_audio.g711u_g711a(rh, data);
#ifdef SUPPORT_AUDIO_G726
							else if (rh->EncodeType == G726_16KBPS || rh->EncodeType == 0x24/*MEDIA_G726_16KBPS*/ || rh->EncodeType == G726_32KBPS || rh->EncodeType == 0x26/*MEDIA_G726_32KBPS*/)
								buf = _encode_audio.g726_g711a(rh, data);
#endif
								
							 if (!buf || !buf->size())
							{
								fmp4_sender_internal();
								return;
							}

							memcpy(_rh, rh, sizeof(RSFrameHead));
							_rh->FrameSize = buf->size();
							data = (char*)buf->data();
							_callback(_rh, data);
						}			
						else
						{
							unsigned int hisi_head_size = 0;
							unsigned short* audio_pack = (unsigned short*)data;
							if (audio_pack[0] == 0x0100 && audio_pack[1] == (rh->AudioHead.PackLen - 4) >> 1)
								hisi_head_size = 4;

							memcpy(_rh, rh, sizeof(RSFrameHead));
							_rh->FrameSize -= hisi_head_size;
							_callback(_rh, data + hisi_head_size);
						}
#endif
					}
					return;
				}
			}

			fmp4_sender_internal();
		}

	public:
		frame_producer() : _dead(false), _frist(true), _mandatory_I(false), _have_frame(false), _channel(0), _type(0), _chrome(0),  _timer(get_strand())
		{
			_rh = NULL;
			_rh = (RSFrameHead*)malloc(sizeof(RSFrameHead));
#ifdef SUPPORT_AAC
			_pcm_aac = std::make_shared<pcm_aac>();
#endif
		}

		bool start(unsigned int channel, unsigned int type, unsigned int chrome)
		{
			std::cout << "frame_producer start!!!!\n";
			_channel = channel;
			_type = type;
			_chrome = chrome;
			hl::json::document doc;
			doc.AddMember("type", "av", doc.GetAllocator());
			rapidjson::Value object_node_id(rapidjson::kObjectType);
			object_node_id.AddMember("channel", channel, doc.GetAllocator());
			object_node_id.AddMember("type", type, doc.GetAllocator());
			doc.AddMember("id", object_node_id, doc.GetAllocator());

			rapidjson::Value object_node_info(rapidjson::kObjectType);
			static unsigned long long i = 1;
			std::string s = "preview_fmp4 ";
			s.append(boost::lexical_cast<std::string>(++i));
			object_node_info.AddMember("reader", s, doc.GetAllocator());
			//object_node_info.AddMember("before_time", 60, doc.GetAllocator());
			object_node_info.AddMember("is_before_iframe", false, doc.GetAllocator());
			doc.AddMember("info", object_node_info, doc.GetAllocator());
			return _ar.start(doc);
		}

		void stop()
		{
			HL_STRAND_ENSURE(&frame_producer::stop, shared_from_this());
			if (_dead)
				return;
			std::cout << "frame_producer stop!!!!\n";
			_dead = true;
			_ar.stop();
			free(_rh);
			_callback = NULL;
			_timer.cancel();
#ifdef SUPPORT_AAC
			if (_pcm_aac)
			{
				_pcm_aac->stop();
			}
#endif
		}

		void get(const hl::strand::callback<void(const RSFrameHead* frame_head, const char* frame_buf)>& callback)
		{
			HL_STRAND_ENSURE(&frame_producer::get, shared_from_this(), callback);
			_callback = callback;
			fmp4_sender_internal();
		}
	};
}
