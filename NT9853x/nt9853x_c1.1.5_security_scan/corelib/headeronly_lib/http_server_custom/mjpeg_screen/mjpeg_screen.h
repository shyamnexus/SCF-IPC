#pragma once
#include <boost/function.hpp>
#include <hl/mutex.h>
#include <hl/http/server.h>
#include <vector>
#include <rs_buffer/rs_buffer.h>
namespace hl
{
	namespace mjpeg_screen
	{
		typedef std::function<void(void* date, unsigned int len)> get_callback;
		bool start_pictrue(unsigned int chanal, unsigned int type, unsigned int quality, unsigned int fps, bool is_default);// { return true; }
		bool get_pwd_by_usrname(const std::string& usr, std::string& pwd);// { pwd = "123"; return true; }
		struct async_mjpeg_mng
		{
			hl::mutex _mutex;
			unsigned int _max_count;
			unsigned int _now_count;
			async_mjpeg_mng();
			void set_max_count(unsigned int max_count);
			bool login();
			void logout();
			static async_mjpeg_mng& _()
			{
				static async_mjpeg_mng _;
				return _;
			}
		};
		bool digest_auth(const hl::http::server::connection_ptr& conn, std::string& s);
		struct sub_mtp_info
		{
		private:
			typedef std::vector<unsigned char> buf_type;
		public:
			boost::shared_ptr<buf_type> submtpbuf;
			sub_mtp_info(const char* picbuf = NULL, size_t picsize = 0);
		};

		struct async_mjpeg : public boost::asio::coroutine, public boost::enable_shared_from_this<async_mjpeg>, public hl::strand::cpu
		{
			std::string _add_nest_head;
			hl::http::server::connection_ptr _conn;
			sub_mtp_info _sub_mtp_info;

			bool _dead;
			bool _handle;
			unsigned int _quality;
			unsigned int _fps;
			unsigned int _channel;
			unsigned int _type;
			bool _is_default_param;
			bool _is_login;

			rs_buffer::asyn_read _ar;
			async_mjpeg();
			~async_mjpeg();
			void close();
			bool pares(char* src, unsigned int& dst, const char* field);
			bool get_video_para(const hl::http::server::connection_ptr& conn);
			bool redirect(const hl::http::server::connection_ptr& conn);
			void readjson();
			void go(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body);
			void mjpeg_service_sender(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body = hl::http::server::message_type());
			void on_ipc_internal(const rs_buffer::weak_buffer& wb);
		};
		void mjpeg_service_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body);
	}
	void register_mjpeg_screen_service(bool is_internal, unsigned int max_login);
}