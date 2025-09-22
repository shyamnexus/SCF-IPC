#pragma once
#include <rs_buffer/rs_buffer.h>
#include <rs_common/RSFrame.h>
//#include <rs_common/net_interface.h>

#include <hl/strand.h>
#include <projection_screen/g711_mp3.h>

namespace rs_projection_screen
{
	class frame_producer : public hl::strand::cpu, public std::enable_shared_from_this<frame_producer>
	{
		bool _dead;
		bool _frist;
		bool _have_frame;
		bool _is_h265{};
		rs_buffer::asyn_read _ar;
		rs_buffer::shared_buffer _sb;
		hl::shared_buffer _sb1;
		RSFrameHead* _rh;
		std::shared_ptr<pcm_aac> _pcm_aac;
		//encode_audio _encode_audio;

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

			if (!_have_frame)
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
				_have_frame = true;
				if (rh->EncodeType == RSVideoEncodeH265 || rh->EncodeType == RSVideoH265FFMPEG)
				{
					std::cout << "projection_screen frame is h265!!!!!!!\n";
					_is_h265 = true;
					fmp4_sender_internal();
					return;
				}
				if (rh->FrameType != RSAFrame)
				{
					_is_h265 = false;
					if (_sb.frame_info.access().IsObject())
					{
						/*auto it = _sb.frame_info.access().FindMember("over");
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
				else if(!_is_h265)
				{
					if (rh->EncodeType == AAC)
					{
						fmp4_sender_internal();
						return;
						// memcpy(_rh, rh, sizeof(RSFrameHead));
						// if ((data[1] & 0x01) == 1)
						// {
						// 	_rh->FrameSize -= 7;
						// 	data = data + 7;
						// }
						// else
						// {
						// 	_rh->FrameSize -= 9;
						// 	data = data + 9;
						// }

						// _callback(_rh, data);
					}
					else
					{
#if 0
						if (rh->EncodeType != G711_A)
						{
							std::shared_ptr<std::vector<char> > buf = _encode_audio.g711u_g711a(rh, data);

							if (!buf || buf->size() == 0)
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
#if 1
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
#endif
					}
					return;
				}
			}

			fmp4_sender_internal();
		}

	public:
		frame_producer() : _dead(false), _frist(true), _have_frame(false), _timer(get_strand())
		{
			_rh = NULL;
			_rh = (RSFrameHead*)malloc(sizeof(RSFrameHead));
			_pcm_aac = std::make_shared<pcm_aac>();
		}

		void start(unsigned int channel, unsigned int type)
		{
			HL_STRAND_ENSURE(&frame_producer::start, shared_from_this(), channel, type);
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
			_ar.start(doc);
		}

		void stop()
		{
			HL_STRAND_ENSURE(&frame_producer::stop, shared_from_this());
			if (_dead)
				return;

			_dead = true;
			_ar.stop();
			free(_rh);
			_callback = NULL;
			_timer.cancel();
			if (_pcm_aac)
				_pcm_aac->stop();
		}

		void get(const hl::strand::callback<void(const RSFrameHead* frame_head, const char* frame_buf)>& callback)
		{
			HL_STRAND_ENSURE(&frame_producer::get, shared_from_this(), callback);
			_callback = callback;
			fmp4_sender_internal();
		}
	};
}