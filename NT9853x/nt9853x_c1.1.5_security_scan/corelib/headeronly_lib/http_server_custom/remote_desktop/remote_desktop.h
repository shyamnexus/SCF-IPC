#pragma once
#include <iostream>
#include <hl/http/server.h>
#include <rs_common/RSFrame.h>
#include <queue>
namespace hl
{
	namespace http_server_custom
	{
		namespace remote_desktop
		{
			typedef enum _HTTP_ENCODE_TYPE_E_V2
			{
				http_encode_video = 0,
				http_encode_picture = 3
			}HTTP_VIDEO_ENCODE_TYPE_E;

			typedef enum _HTTP_START_RETURN_VALUE_E_V3
			{
				http_ret_ok,
				http_ret_busy,
				http_ret_unsupported_media_type,
				http_ret_not_open
			}HTTP_START_RETURN_VALUE_E;

			typedef void(*PfnDealWithRemotePic)(void* pic, int pic_size, int width, int height, void* user_parm);
			HTTP_START_RETURN_VALUE_E StartRemoteDesktop(HTTP_VIDEO_ENCODE_TYPE_E enVideoCodeType, unsigned int u32QualityLevel, unsigned int u32Fps,
				PfnDealWithRemotePic Pfn, void* pParam, int& s32Key);
			int  StopRemoteDesktop(int s32Key);
			void notify_remote_operator(const char* s);

			bool digest_auth(const hl::http::server::connection_ptr& conn, std::string& s);

			struct sub_mtp_info
			{
				typedef std::vector<unsigned char> buf_type;
				boost::shared_ptr<buf_type> submtpbuf;
				bool is_iframe;
				sub_mtp_info(const char* picbuf, size_t picsize, HTTP_VIDEO_ENCODE_TYPE_E g_type, bool is_iframe);
			};

			struct g_pic_user_parm
			{
				boost::shared_ptr<struct preview_handle>* pic_user_parm;

				g_pic_user_parm() : pic_user_parm(NULL)
				{

				}

				static g_pic_user_parm& instance()
				{
					static g_pic_user_parm s_pic_user_parm;
					return s_pic_user_parm;
				}
			};

			struct preview_handle : public hl::strand::cpu, public boost::asio::coroutine, public boost::enable_shared_from_this<preview_handle>
			{
				boost::shared_ptr<sub_mtp_info> spsub_mtp_info;
				std::queue <boost::shared_ptr<sub_mtp_info> > qsub_mtp_info;
				hl::http::server::connection_ptr _conn;
				bool has_data;
				bool _dead;
				bool _need_iframe;
				int  start_key;
				unsigned int _qualitylevel;
				unsigned int _fps;
				HTTP_VIDEO_ENCODE_TYPE_E _type;

				RSFrameHead _frameHead;
				std::string add_nest_head;
				unsigned int _q_max_size;
				preview_handle();
				~preview_handle();
				void close();
				void get_video_para(const hl::http::server::message_type& msg);
				void go(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body);
				void preview_sender(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body);
				void on_pic_internal(boost::shared_ptr<sub_mtp_info> new_sub_mtp_info, HTTP_VIDEO_ENCODE_TYPE_E type);
				static bool analyze_video_frame(void* pic, bool& is_iframe, HTTP_VIDEO_ENCODE_TYPE_E type);
				static void on_pic_cb(void* pic, int pic_size, int width, int height, void* user_parm);
			};
			void preview_operator_handler2(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body, const boost::shared_ptr<std::string>& s);
			void preview_operator_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body);
			void preview_service_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body);
			void stop_remote_desktop_ser();
			void register_service(bool is_internal);
		}
	}
}