#pragma once
#include <hl/strand.h>
#include <boost/enable_shared_from_this.hpp>
#include <rs_buffer/rs_buffer.h>
#include "../core/dbg.h"//��Ϊtest.cpp�õ���RTSP_CLIENT_DBG,��ȥ����ʱȥ��
namespace rtsp
{
	namespace rtsp_client
	{
		class client_impl;
	}
	class client : public hl::strand::cpu, public boost::enable_shared_from_this<client>
	{
	public:
		enum connect_state
		{
			RTSP_CONNECT_SUCC,
			RTSP_CONNECT_ERR_PSWD, // �û�������֤�������������Զ�����
			RTSP_CONNECT_ERR
		};

		enum class connect_state_talk
		{
			RTSP_CONNECT_SUCC_RECV, // �������ӽ��������ɽ�������
			RTSP_CONNECT_SUCC_SEND, // �������ӽ��������ɷ�������
			RTSP_CONNECT_ERR_PSWD, // �û�������֤����
			RTSP_CONNECT_ERR_NET // �����������쳣����
		}; 

		struct stream_param
		{
			enum class report_type
			{
				STREAM, // ����width+height+encode
				HAS_AUDIO // ����has_audio
			};

			report_type type{ report_type::STREAM };
			unsigned int width{0};
			unsigned int height{0};
			std::string encode{};
			bool has_audio{false};	

			stream_param() : width(0), height(0) {}
		};

		typedef hl::strand::callback<void(connect_state)> state_cb_type;
		typedef hl::strand::callback<void(stream_param)> stream_info_cb_type;

		enum talkback_result_type
		{
			START_OK,
			START_ERR,
			SEND_OK,
			SEND_ERR,
		};

		typedef hl::strand::callback<void(talkback_result_type)> talkback_cb_type;

		enum transmission_mode
		{
			OVER_TCP,
			OVER_HTTP,
			OVER_HTTPS
		};
		
		enum class customization
		{
			none = 0,
		    filter_pt = 1 << 0, // ��sdp����ptȫ������
		    reconnect_1s = 1 << 1 // ����ʧ��ʱ1s������֪ͨ����
		};

		enum class heartbeat_type
		{
			RTSP,
			RTCP
		};

		typedef std::function<void(const std::vector<hl::buffer_view>&)> write_cb_type;

		struct connect_param
		{
			std::string host;
			std::string port;
			std::string uri;
			std::string usrname;
			std::string pswd;
			transmission_mode trans_mode;
			unsigned char frame_rate;
			unsigned char channel;
			unsigned char stream_type;
			bool audio_flag;
			bool support_talkback;
			bool refFrame_flag;
			bool fisheye_flag;
			state_cb_type state_cb;
			stream_info_cb_type stream_info_cb;
			rs_buffer::sync_write* p_write_id;
			rs_buffer::sync_write* p_write_id_talk;
			write_cb_type write_cb{ nullptr }; // Choose between write_cb and p_write_id.
			write_cb_type write_cb_talk{ nullptr }; // the same as write_cb
			unsigned int custom{ (unsigned int)customization::none }; // ������û������ֵ���� (filter_pt | reconnect_1s)
			heartbeat_type heartb{ heartbeat_type::RTSP };
		};

		typedef std::function<void(connect_state_talk)> talk_report_cb_type;
		struct rtpmap
		{
			rtpmap(int p, std::string& t, unsigned int s):pt(p), type(t), sample_rate(s) {}
			
			int pt; // rtp payload type, ����talkonly_send()ָ����ʽ����
			std::string type;// �������ͣ��� PCMA
			unsigned int sample_rate; // �����ʣ��� 16000
		};
		typedef std::function<void(std::vector<rtpmap>)> talk_audio_info_cb_type;
		struct connect_param_talk
		{
			std::string host;
			std::string port;
			std::string uri;
			std::string usrname;
			std::string pswd;
			unsigned char rtp_type;// Ĭ�ϸ�ʽ;��������rtpmap.pt����
			unsigned char channel;
			unsigned char stream_type;
			talk_report_cb_type report_cb;
			write_cb_type write_cb{ nullptr };
			talk_audio_info_cb_type audio_info_cb{ nullptr };// rtpmaps
		};
		//////////////////////end of common////////////////////////////
		
		boost::shared_ptr<rtsp_client::client_impl> _impl;
		void param_cp(const connect_param_talk& from, connect_param& to);

	public:
		void connect(const connect_param& param);// ����ͨ��������
		void close();
		void talk_start(const talkback_cb_type& cb);// ��ͨ����Ƶ���Խ�
		void talk_stop();
		///////////////////////////////////////////////////////////////////////////////
		void connect_talkonly(const connect_param_talk& param);// ����Ƶֻ�Խ���������
		void talkonly_send(const hl::shared_buffer& data, int pt=-1);// ��������Ƶֻ�Խ�;-1ֻΪ����ǰ��û�����Ĵ���
		void talkonly_stop();// ��������Ƶֻ�Խ�����connect_talkonly����ʹ�ã������ٵ�close
	};
	typedef boost::shared_ptr<client> client_ptr;
}