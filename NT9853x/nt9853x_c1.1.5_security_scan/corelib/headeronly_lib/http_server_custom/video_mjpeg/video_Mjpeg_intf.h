#pragma once
#include <boost/function.hpp>
#include <http_server_custom/common/RSIPCProtocol.h>
#include <http_server_custom/common/http_intf.h>
#include <web/common/digest_server.h>
#include <hl/http/server.h>
#include <hl/strand.h>
#include <rs_buffer/rs_buffer.h>
#include <queue>
namespace hl
{
	namespace http_server_custom
	{
		namespace Media_getVideo_Mjpeg
		{
			struct LuxIpcInfo
			{
				std::string ip;
				unsigned short port;
				std::string username;
				std::string passwd;
				bool isLuxIpc;
			};
			typedef std::function<void(void* data, unsigned int size)> get_Ipcframes_callback;
			bool start(unsigned int channel, unsigned int& streamtype, unsigned int fps, LuxIpcInfo& info);// { return true; }
			typedef std::function<void(std::string& data, size_t size)> data_callback;
			typedef std::function<void(void* data, size_t size)> mjpegframe_callback;
			typedef std::function<bool(const std::string&)> auth_callback;
			typedef std::function<void()> close_callback;
			typedef std::function<void(close_callback closecb)> clientclose_callback;
			struct request_param
			{
				std::string ip;
				unsigned short port;
				std::string url;
				std::string username;
				std::string passwd;
			};
			// std::string boundarytype;
			std::string& boundarytype();

			bool HttpFindNumStr(const char* srcStr, const char* leftStr, const char* rightStr, std::vector<char>& result);

			struct auto_data_callback
			{
				data_callback data_cb;
				auth_callback auth_cb;
				~auto_data_callback();
			};

			struct connetion : public hl::strand::cpu, public std::enable_shared_from_this<connetion>
			{
			private:
				request_param _param;
				auto_data_callback _auto_cb;
				unsigned int _timeout;
				std::string _write_buf;
				bool _dead;
				boost::asio::steady_timer _timer;
				boost::asio::ip::tcp::socket _socket;
				boost::asio::coroutine _cor1;
				boost::asio::coroutine _cor2;

				clientclose_callback _clicb;
				std::vector<char> _msg_buf;
				std::vector<char> _pic_buf;
				char* framedata;
				char* pic;

				char _buf[1024 * 8];
				unsigned int _left_len;
				boost::tribool _result;
				bool _IsRecvData;
				int flag;

				std::string framedatas;
			public:
				connetion(const request_param& param, const data_callback& data_cb, unsigned int timeout_secont, const std::string write_buf, const auth_callback& auth_cb, const clientclose_callback& clicb);
				~connetion();
				void client_close();
				void close();
				void start(const boost::system::error_code& error_code = boost::system::error_code());
			private:
				void start_timer();
				void on_timer();
				void resolve(const boost::system::error_code& err, boost::asio::ip::tcp::resolver::iterator endpoint_iterator,
					std::shared_ptr<boost::asio::ip::tcp::resolver>);
				void connet();
				void write();
				boost::tribool parse();
				void recvframedata(void* data, size_t size);
				void read(const boost::system::error_code& error_code = boost::system::error_code(), size_t bytes_transferred = 0);
			};

			struct reconnet : public hl::strand::cpu, public std::enable_shared_from_this<reconnet>
			{
				request_param _param;
				data_callback _cb;
				clientclose_callback _clicb;
				unsigned int _timeout;
				unsigned char auth_dst[1024];
				int _once;
				reconnet(const request_param& param, const data_callback& cb, unsigned int timeout_secont, const clientclose_callback& clicb);
				void start();
				bool auth_cb(const std::string& s);
			};

			struct request : public hl::strand::cpu, public std::enable_shared_from_this<request>
			{
				void start(const request_param& param, const data_callback& cb, unsigned int timeout_secont, const clientclose_callback& clicb);
			};

			struct sub_mtp_info
			{
			private:
				typedef std::vector<unsigned char> buf_type;
			public:
				boost::shared_ptr<buf_type> submtpbuf;
				sub_mtp_info(const char* picbuf = NULL, size_t picsize = 0);
			};

			struct _sub_mtp_info
			{
			private:
				typedef std::vector<unsigned char> buf_type;

			public:
				boost::shared_ptr<buf_type> submtpbuf;
				_sub_mtp_info(const char* picbuf = NULL, size_t picsize = 0);
			};

			class previewMjpeg_handle : public hl::strand::cpu, public boost::asio::coroutine, public std::enable_shared_from_this<previewMjpeg_handle>
			{
			private:
				std::shared_ptr<request> _req;
				sub_mtp_info  _new_sub_mtp_info;
				boost::shared_ptr<_sub_mtp_info> spsub_mtp_info;
				std::queue <boost::shared_ptr<_sub_mtp_info> > qsub_mtp_info;
				hl::http::server::connection_ptr _conn;
				bool _dead;
				unsigned int _channel;
				unsigned int _fps;
				LuxIpcInfo _info;
				std::string add_nest_head;
				void* _handle;
				void* __handle;
				unsigned int _streamtype;
				request_param param;
				bool has_data;
				bool IsClientClose;
				close_callback _close_cb;
				std::string _reader;
				rs_buffer::asyn_read _ar;
				hl::json::document doc;
				size_t MaxQueueSize;
			public:
				previewMjpeg_handle();
				~previewMjpeg_handle();
				void readjson();
				void close();
				void previewMjpeg_sender_internal();
				void read_callback_internal(const rs_buffer::weak_buffer& wb);
				bool redirect(const hl::http::server::connection_ptr& conn);
				bool pares(char* src, unsigned int& dst, const char* field);
				bool get_video_para(const hl::http::server::connection_ptr& conn);
				bool UserAuthor(const hl::http::server::connection_ptr& conn);
				void go(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body);
				void previewMjpeg_sender(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body = hl::http::server::message_type());
				void client_close_cb(close_callback close_cb);
				void data_cb(std::string& data, size_t size);
				void data_cb_internal(boost::shared_ptr<_sub_mtp_info> new_sub_mtp_info);
				void on_device_cb(void* data, size_t size);
				void on_device_cb_internal(const sub_mtp_info& new_sub_mtp_info);
			};
			void previewMjpeg_service_handler(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body);
			void register_media_getVideo_service(bool is_internal);
		}
	}
}