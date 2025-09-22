
#include "RSFrame.h"
typedef enum
{
	STREAM_TYPE_MAIN = 0,
	STREAM_TYPE_SUB,
	STREAM_TYPE_MOBILE,
	STREAM_TYPE_DUALTALK_WITH_DEV,
	STREAM_TYPE_ZEROCH,
	STREAM_TYPE_REPORT,
	STREAM_TYPE_DUALTALK_WITH_IPC,
	STREAM_TYPE_PVIEWMAX
}STREAMTYPE_E;

typedef struct
{
	WORD Year; //2011
	BYTE Month; //1 ~ 12
	BYTE Day; //1 ~ 31
	BYTE Hour; //0 ~ 23
	BYTE Minute; //0 ~ 59
	BYTE Second; //0 ~ 59
	BYTE Reserved;
}DateTime;
#include <vector>
#include <string>
namespace app_interface
{
	std::vector<std::string> get_extern_net_interface()
	{
		std::vector<std::string> st;
		st.push_back("eth0");
		return st;
	}
}
#include "client.hpp"
#include <thread>
#include <sys/stat.h>  
using namespace  rs_http_client;

	class session : public std::enable_shared_from_this<session>, public hl::strand::cpu
	{
		tcp::resolver resolver_;
		beast::tcp_stream stream_;
		beast::flat_buffer buffer_; // (Must persist between reads)

		int _timeout = 5;
		http::response<http::string_body> _resp;
		boost::asio::steady_timer _stimer;
		std::shared_ptr<beast::ssl_stream<beast::tcp_stream> > _ssl_stream_ptr;
		bool _need_close = true;
		char _session_flag = 0;// 0:mainsession, 1:alarmsession
		int _tcount = 0;
		char _req_flag = 0;//0:req_, 1:_req_nobody
		bool _dead = false;
		bool _is_https = false;
		std::shared_ptr<ssl::context> _ctx_sptr;
	private:

		void start_stimer()
		{
			_stimer.expires_from_now(std::chrono::seconds(1));
			_stimer.async_wait(std::bind(&session::on_stimer, shared_from_this(), std::placeholders::_1));
		}
		void on_shutdown(beast::error_code ec)
		{
			if (ec == net::error::eof)
			{
				ec = {};
			}
			if (ec)
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "error:%s\n", ec.message().c_str());
		}
		void on_stimer(const boost::system::error_code& error)
		{
			HL_STRAND_ENSURE(&session::on_stimer, shared_from_this(), error);
			if (_dead)
				return;
			if (error)
				return;
			if (_tcount++ >= _timeout)
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "-----tcount=%d\n", _tcount);
				_tcount = 0;
				_sess_in_sending = false;
				close_socket();

				return;
			}
			start_stimer();
		}
	public:
		bool _sess_in_sending = false;
		bool _is_connected = false;
		http::request<http::buffer_body> req_;
		http::request<http::empty_body> _req_nobody;
		const char *_host = NULL;
		const char *_port = NULL;
		session(  ) : resolver_(get_strand()), stream_(get_strand()), _stimer(get_strand())
		{
			_is_https = false;
			if (_is_https)
			{
				_ctx_sptr = std::make_shared<ssl::context>(ssl::context::tlsv12_client);
				_ssl_stream_ptr = std::make_shared<beast::ssl_stream<beast::tcp_stream>>(get_strand(), *_ctx_sptr);
				// 					load_root_certificates(*_ctx_sptr);
				_ctx_sptr->set_verify_mode(ssl::verify_none);
			}
		}
		~session() { DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "byebye sessionflag=%d,this=%p\n", _session_flag, this); }
		void close_socket()
		{
			HL_STRAND_ENSURE(&session::close_socket, shared_from_this());
			if (_dead)
				return;
			_dead = true;
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "--------cccccccclose socket\n" );
			if (_is_https)
				_ssl_stream_ptr->async_shutdown(beast::bind_front_handler(&session::on_shutdown, shared_from_this()));
			else
				stream_.close();

			_sess_in_sending = false;
			_stimer.cancel();
		}
		void run(send_buf_s &sn, const char *host, const char *port)
		{
			HL_STRAND_ENSURE(&session::run, shared_from_this(),  sn, host ,port);
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "------sessionstart this=%p\n", this);
			_need_close = false;
			_session_flag = 0;
			_timeout = 10;
			_sess_in_sending = true;
			_req_flag = 0;
			_sn = sn;
			_host = host;
			_port = port;
			if (_is_https)
			{
				if (!SSL_set_tlsext_host_name(_ssl_stream_ptr->native_handle(), _host))
				{
					beast::error_code ec{ static_cast<int>(::ERR_get_error()), net::error::get_ssl_category() };
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "error:%s\n", ec.message().c_str());
					close_socket();
					return;
				}
			}
			start_stimer();
			resolver_.async_resolve(_host, _port,
				beast::bind_front_handler(&session::on_resolve, shared_from_this()));
		}

		void fill_post_req(const char *uri, const char *body, int bodylen, bool auth)
		{
			HL_STRAND_ENSURE(&session::fill_post_req, shared_from_this(), uri, body, bodylen, auth);
			if (_dead)
				return;

			req_.clear();

			struct tm *ltime;
			char tmp[64];
			std::string tmp_uri = uri;

				time_t lt;
				time(&lt);
				ltime = localtime(&lt);
				strftime(tmp, 64, "%Y-%m-%d@%H:%M:%S", ltime);
				tmp_uri += "?";
			tmp_uri.append(tmp);
			
			req_.version(11);
			req_.method(http::verb::post);
			req_.target(tmp_uri);
			req_.set(http::field::host, _host);

			req_.set(http::field::content_type, "application/json;charset=utf-8");
			req_.set(http::field::accept, "application/json;charset=utf-8");
			req_.set(http::field::user_agent, BOOST_BEAST_VERSION_STRING);

			req_.body().data = (void*)(body);
			req_.body().size = bodylen;
			req_.body().more = false;

			req_.content_length(bodylen);
	
		}

		void send(int timeout, char req_flag = 0)
		{
			HL_STRAND_ENSURE(&session::send, shared_from_this(), timeout, req_flag);

			if (_dead)
				return;
			if (!_is_connected)
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "session--noconnect--this=%p,sessflag=%d\n",
					this, _session_flag);
				return;
			}
			if (_sess_in_sending)
				return;
			else
				_sess_in_sending = true;
			_timeout = timeout;
			_req_flag = req_flag;
			_stimer.cancel();
			start_stimer();
			if (req_flag == 0)
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_DGB, "session--sendstart--this=%p,sessflag=%d,  uri=%s\n",
					this, _session_flag, req_.target().data());

				if (_is_https)
					http::async_write(*_ssl_stream_ptr, req_, beast::bind_front_handler(&session::on_write, shared_from_this()));
				else
					http::async_write(stream_, req_, beast::bind_front_handler(&session::on_write, shared_from_this()));
			}
			else
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_DGB, "session--sendstart--this=%p,sessflag=%d,  uri=%s\n",
					this, _session_flag, _req_nobody.target().data());
				if (_is_https)
					http::async_write(*_ssl_stream_ptr, _req_nobody, beast::bind_front_handler(&session::on_write, shared_from_this()));
				else
					http::async_write(stream_, _req_nobody, beast::bind_front_handler(&session::on_write, shared_from_this()));
			}
		}
		std::vector<http::request_serializer<http::buffer_body> > _vsr;
		send_buf_s _sn;
		hl::shared_buffer _data_buf;
		unsigned int _send_total_len = 0, _real_send_len = 0;
		void on_write_header(beast::error_code ec, std::size_t bytes_transferred)
		{

			if (_dead)
				return;
			_tcount = 0;
			if (_real_send_len == 0)
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "-------cbcbcb, filelen=%d\n", _sn.data_len);
			if (bytes_transferred > 0)
				_real_send_len += bytes_transferred;

			if (ec)
			{
				if (ec == http::error::need_buffer)
				{
					int data_len;
					if (_sn.get_data_cb)
					{
						_sn.get_data_cb(_data_buf, data_len);

						//DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "bytes_transferred=%u, data_len=%u\n", bytes_transferred, data_len);
						if (data_len > 0)
						{
							_send_total_len += data_len;
							req_.body().data = (void*)(_data_buf).data();
							req_.body().size = data_len;
							req_.body().more = true;
							if (_is_https)
								http::async_write(*_ssl_stream_ptr, _vsr[0], beast::bind_front_handler(&session::on_write_header, shared_from_this()));
							else
								http::async_write(stream_, _vsr[0], beast::bind_front_handler(&session::on_write_header, shared_from_this()));

						}
						else
						{
							DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "sendover buf-datalen=%d, tcount=%d, totalen=%u, realsendlen=%u\n",
								data_len, _tcount, _send_total_len, _real_send_len);
							req_.body().more = false;
							_vsr.clear();
							_data_buf.reset();
						}
					}
					return;
				}
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "error:%s, _real_send_len=%d\n", ec.message().c_str(), _real_send_len);

				close_socket();
				return;
			}

		}
		int _updlen = 0;
		void start_upgrade(send_buf_s sn)
		{
			HL_STRAND_ENSURE(&session::start_upgrade, shared_from_this(), sn);

			if (_dead)
				return;
			if (!_vsr.empty())
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "in upgrade\n");
				return;
			}
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "-------upg-----filelen=%d------\n", sn.data_len);
			_timeout = 10;
			_req_flag = 0;
			_stimer.cancel();
			start_stimer();
			test_fill_post_req(sn.uri.c_str(), sn.data_len, sn.upgrade_token, sn.get_data_cb);
			_updlen = sn.data_len;
			http::request_serializer<http::buffer_body>  sr{ req_ };
			sr.limit(10240);
			_vsr.push_back(sr);
			if (_is_https)
				http::async_write(*_ssl_stream_ptr, _vsr[0], beast::bind_front_handler(&session::on_write_header, shared_from_this()));
			else
				http::async_write(stream_, _vsr[0], HL_STRAND_BIND(&session::on_write_header, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
		}
	private:

		void test_fill_post_req(const char *uri, int bodylen, std::string &token, upgread_data_cb datacb)
		{
			req_.clear();

			struct tm *ltime;
			char tmp[64];
			std::string tmp_uri = uri;

				time_t lt;
				time(&lt);
				ltime = localtime(&lt);
				strftime(tmp, 64, "%Y-%m-%d@%H:%M:%S", ltime);
				tmp_uri += "?";
				tmp_uri.append(tmp);
			
			req_.version(11);
			req_.method(http::verb::post);
			req_.target(tmp_uri);
			req_.set(http::field::host, _host);

			req_.set("X-Upgrade-Token", token);
			req_.set(http::field::content_type, " application/x-www-form-urlencoded");
			req_.set(http::field::accept, "application/json;charset=utf-8");
			req_.set(http::field::user_agent, BOOST_BEAST_VERSION_STRING);
			req_.content_length(bodylen);
			int data_len;
			_data_buf.allocate(102400);
			datacb(_data_buf, data_len);
			req_.body().data = (void*)(_data_buf).data();
			req_.body().size = data_len;
			req_.body().more = true;
		}

		void on_resolve(beast::error_code ec, tcp::resolver::results_type results)
		{
			if (_dead)
				return;
			if (ec)
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "error:%s\n", ec.message().c_str());
				close_socket();
			
				return;
			}
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR,"----------cccccccccccc\n" );
			//stream_.expires_after(std::chrono::seconds(_timeout));
			_tcount = 0;
			// Make the connection on the IP address we get from a lookup
			if (_is_https)
				beast::get_lowest_layer(*_ssl_stream_ptr).async_connect(results,
					beast::bind_front_handler(&session::on_connect, shared_from_this()));
			else
				stream_.async_connect(results,
					beast::bind_front_handler(&session::on_connect, shared_from_this()));
		}


		void	on_connect(beast::error_code ec, tcp::resolver::results_type::endpoint_type)
		{
			if (_dead)
				return;
			if (ec)
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "error:%s\n", ec.message().c_str());
				close_socket();
				
				return;
			}
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "----------cccccccccccc\n");

			if (_is_https)
			{
				_ssl_stream_ptr->async_handshake(ssl::stream_base::client, beast::bind_front_handler(&session::on_handshake, shared_from_this()));
				return;
			}
			_is_connected = true;
				
			start_upgrade(_sn);

			http::async_read(stream_, buffer_, _resp, beast::bind_front_handler(&session::on_read, shared_from_this()));
		}

		void on_handshake(beast::error_code ec)
		{
			if (_dead)
				return;
			if (ec)
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "error:%s\n", ec.message().c_str());
				close_socket();
				return;
			}
			_is_connected = true;

			start_upgrade(_sn);
					

			http::async_read(*_ssl_stream_ptr, buffer_, _resp, beast::bind_front_handler(&session::on_read, shared_from_this()));
		}

		void on_write(beast::error_code ec, std::size_t bytes_transferred)
		{
			boost::ignore_unused(bytes_transferred);
			if (_dead)
				return;
			if (ec)
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "error:%s\n", ec.message().c_str());
				close_socket();
			}
		}
		//int _ctb = 0;
		void on_read(beast::error_code ec, std::size_t bytes_transferred)
		{
			boost::ignore_unused(bytes_transferred);
			if (_dead)
				return;
			if (ec)
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "error:%s\n", ec.message().c_str());
				if (_req_flag == 0)
				{
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "session----this=%p,sessflag=%d, uri=%s\n",
						this, _session_flag, req_.target().data());
				}
				else
				{
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "session----this=%p,sessflag=%d, uri=%s\n",
						this, _session_flag, _req_nobody.target().data());
				}
				close_socket();
				return;
			}
			_tcount = 0;
			_stimer.cancel();
			_sess_in_sending = false;
			if (_req_flag == 0)
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_DGB, "session----this=%p,sessflag=%d, uri=%s\n",
					this, _session_flag, req_.target().data());
			}
			else
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_DGB, "session----this=%p,sessflag=%d, uri=%s\n",
					this, _session_flag, _req_nobody.target().data());
			}


			if (_need_close)
			{
				close_socket();
			}
			else
				http::async_read(stream_, buffer_, _resp, beast::bind_front_handler(&session::on_read, shared_from_this()));
		}
	};

static bool g_login;
class test_http_client;
void other_thread(std::shared_ptr<test_http_client> tc);

class test_http_client : public std::enable_shared_from_this<test_http_client>
{
	std::shared_ptr<stream> dul;
	http_client_param_s ps;
	
	void login_status_fun(login_status_e status, const boost::string_view &reason, const boost::string_view &ec, std::shared_ptr<int> tmp)
	{
		//std::cerr << "login_status_fun st=" << status << "reason:"<< reason << "\n";
		if (!reason.empty())
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "login state:%d , host=%s\n", status, _host);
		if (status == rs_http_client::e_login_ok)
		{
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "login state:%d login ok, host=%s\n", status, _host);
			*tmp = 1;
		}
		else
		{
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "login state:%d login other, host=%s\n", status, _host);
			if (!ec.empty())
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "ec=%s, rs=%s\n", ec.to_string().c_str(), reason.to_string().c_str());
		}
	}

	void handle_msg_cb(const std::string uri, const std::string tmp)
	{
		//DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "---------msgcb----------\n");
		//DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "uri:%s\n, json:%s\n", uri.c_str(), sb.data());
		//std::string tmp((const char*)sb.data(), sb.size());
		if (uri == "/API/NetworkConfig/NetBase/Get")
		{
			if (tmp.find("pppoe") == std::string::npos)
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "---------msgcb--this=%p- host=%s, uri=%s, json=%s\n",
					this, _host, uri.c_str(), tmp.c_str());
				if (strstr(_host, "54.36") == NULL)
				{
					sleep(1);
					assert(0);
				}
			}
		}

		if (uri == "/API/Login/ChannelInfo/Get")
		{
			if (tmp.find("channel_param") == std::string::npos)
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "---------chn-msgcb--this=%p- host=%s, uri=%s, json=%s\n",
					this, _host, uri.c_str(), tmp.c_str());
				sleep(1);
				assert(0);
			}
		}

		if (uri == "/API/Event/Check")
		{
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "recvalarmresp host=%s\n", _host);
		}
	}

	void getpwd(std::string &user, std::string &pwd)
	{
		user = "admin";
		pwd = _pwd;
	}
	 unsigned int fct=0, mlast_frame=0;
	 unsigned int _pct = 0, _sct = 0;
private:
	int main_stream_data_cb(const hl::shared_buffer sb, int st,std::shared_ptr<void> userh)
	{
		RSFrameHead *phead = (RSFrameHead*)sb.data();
		api_stream_param_t *pm = (api_stream_param_t*)userh.get();

 		//if (phead->FrameType == RSIFrame )
		if(_pct++ % 2300 == 0 && pm->st == 0)
 			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, " phead->FrameType=%c , no=%u, pm->st=%d\n", phead->FrameType, phead->FrameNo, pm->st);
		if(_sct++ % 2300 == 0 && pm->st == 1)
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, " phead->FrameType=%c , no=%u, pm->st=%d\n", phead->FrameType, phead->FrameNo, pm->st);

		//DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, " datasize:%d,phead->FrameType=%c , no=%u, mlast_frame=%d\n", sb.size(), phead->FrameType, phead->FrameNo, mlast_frame);
// 		if (pm->st == STREAM_TYPE_MAIN)
// 		{
// 			if (phead->FrameType == RSIFrame)
// 				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, " mmmm--phead->FrameType=%c , no=%u, this=%p\n", phead->FrameType, phead->FrameNo, this);
// 		}
// 		else
// 		{
// 			if (phead->FrameType == RSIFrame)
// 				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, " sssss--phead->FrameType=%c , no=%u, this=%p\n", phead->FrameType, phead->FrameNo, this);
// 		}
// 		_frist = false;
// 		if (phead->FrameType != RSAFrame)
// 		{
// 			if (mlast_frame == 0)
// 			{
// 				mlast_frame = phead->FrameNo;
// 				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, " datasize:%d,phead->FrameType=%c , no=%u\n", sb.size(), phead->FrameType, phead->FrameNo);
// 			}
// 			if (phead->FrameNo - mlast_frame > 1)
// 			{
// 				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "eeeeeeeeeerr--phead->FrameType=%c , no=%u, fct=%u, lastfno=%u, host=%s \n",
// 					phead->FrameType, phead->FrameNo, fct, mlast_frame, _host);
// 			}
// 			mlast_frame = phead->FrameNo;
// 		}
// 		else
// 		{
// 			// 		if (paudio == NULL)
// 			// 		{
// 			// 			paudio = fopen("./audiotest.bin", "w");
// 			// 		}
// 			// 		else
// 			// 		{
// 			// 			fwrite(sb.data(), 1, sb.size(), paudio);
// 			// 		}
// 		}
		return 0;
	}
	 unsigned int ct=0, last_frame=0;
	 bool _frist = true;
	int sub_stream_data_cb(const hl::shared_buffer sb, int st, const void* userh)
	{

		RSFrameHead *phead = (RSFrameHead*)sb.data();
// 		if (phead->FrameType == RSIFrame)
// 			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, " phead->FrameType=%c , no=%u, this=%p\n", phead->FrameType, phead->FrameNo, this);

		if (phead->FrameType != RSAFrame)
		{
			if (last_frame == 0)
			{
				last_frame = phead->FrameNo;
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, " datasize:%d,phead->FrameType=%c , no=%u\n", sb.size(), phead->FrameType, phead->FrameNo);

			}
			if (phead->FrameNo - last_frame > 1)
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "-------------datasize:%d, frameno=%u,ftype=%c, last=%u host=%s\n",
					sb.size(), phead->FrameNo, phead->FrameType, last_frame, _host);
			}
			last_frame = phead->FrameNo;
		}
		return 0;
	}
	bool _need_data = true;
	int _nb_ct = 0;
	int _st_f = -1;
	int netb_stream_data_cb(const hl::shared_buffer sb, int st, const void* userh)
	{
		if (st == MsgNetFileEnd)
		{
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR,"remoteipc fileend\n" );
			_st_f = MsgNetFileEnd;
			return 1;
		}
		if (st == MsgNetNoFrameData)
		{
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "remoteipc nodata\n");
			_st_f = MsgNetNoFrameData;
			return 0;
		}
		if (sb.data() == NULL)
		{
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "remoteipc error\n");
			return 0;
		}
		if (!_need_data)
		{
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "not need data\n");
			return 1;
		}
		RSFrameHead *phead = (RSFrameHead*)sb.data();
		if (phead->FrameType == RSIFrame)
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, " phead->FrameType=%c , no=%u, this=%p\n", phead->FrameType, phead->FrameNo, this);

		if (phead->FrameType != RSAFrame)
		{
			if (last_frame == 0)
			{
				last_frame = phead->FrameNo;
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, " datasize:%d,phead->FrameType=%c , no=%u\n", sb.size(), phead->FrameType, phead->FrameNo);

			}
			if (phead->FrameNo - last_frame > 1)
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "-------------datasize:%d, frameno=%u,ftype=%c, last=%u host=%s\n",
					sb.size(), phead->FrameNo, phead->FrameType, last_frame, _host);
			}
			last_frame = phead->FrameNo;
		}

		return 0;
	}

	int dul_stream_data_cb(const hl::shared_buffer sb,int st, const void* userh)
	{
		static unsigned int dct, dlast_frame;
		static FILE *paudio;
		RSFrameHead *phead = (RSFrameHead*)sb.data();
		if (!paudio)
		{
			paudio = fopen("./audiotest.bin", "rb");
		}
		else
		{
			if (dul)
			{
				if (dct++ % 20 == 0)
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "recv audio datasize:%d,phead->FrameType=%c , no=%u\n", sb.size(), phead->FrameType, phead->FrameNo);

				hl::shared_buffer bf;
				RSFrameHead head;
				int ret;
				ret = fread(&head, 1, sizeof(RSFrameHead), paudio);

				if (ret == 0)
				{
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "file end ret =%d\n", ret);
					dul->stop();
					return 0;
				}
				if (head.FrameType != RSAFrame)
				{
					DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "data error ret =%d\n", ret);
					return 0;
				}
				std::vector<char> vbuf;
				vbuf.reserve(head.FrameSize);
				fread(vbuf.data(), 1, head.FrameSize, paudio);

				void *sbuf = bf.allocate(sizeof(head) + head.FrameSize);
				memcpy(sbuf, &head, sizeof(head));
				memcpy((char*)sbuf + sizeof(head), vbuf.data(), head.FrameSize);
				dul->send_stream_data(bf);
			}
		}
		return 0;
	}
	void getcoretpwd(std::string &user, std::string &pwd)
	{
		DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "-----------cccccccccccccc-----------\n");
		user = "admin";
		pwd = "admin123.";
	}
	public:

	void other_thread_body()
	{
		std::string sd("{\"version\":\"1.0\",\"data\":{\"type\":[\"base_salt\"]}}");
		hl::shared_buffer sb(sd);
		int ctount = 0;
		int tc = 0;
		while (true)
		{
			sleep(1);
			_nb_ct++;
			if (_nb_ct > 20 && _nb_ct < 30)
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "sleep 1 _nb_ct=%d nonononeed\n", _nb_ct);
				_need_data = false;
			}

			if (_nb_ct == 35)
			{
				_need_data = true;
				_netb->continue_recv_data();
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "sleep 1 _nb_ct=%d needdata\n", _nb_ct);
			}

			if (_st_f == MsgNetNoFrameData || _st_f == MsgNetFileEnd)
			{
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "sleep 1 _nb_ct=%d addreq\n", _nb_ct);
				
				if(tc++ < 30)
					continue;
				_nb_ct = 0;
				_st_f = -1;
				
				net_break_record_info_s nreq;
				nreq.Begin.Month = 1;
				nreq.Begin.Day = 23;
				nreq.Begin.Year = 2022;
				nreq.Begin.Hour = 10;
				nreq.Begin.Minute = 4;
				nreq.Begin.Second = 10;

				nreq.End.Month = 1;
				nreq.End.Day = 23;
				nreq.End.Year = 2022;
				nreq.End.Hour = 10;
				nreq.End.Minute = 5;
				nreq.End.Second = 0;
				nreq.channel = 0;
				nreq.recordType = 4294967295;
				nreq.stream_type = 0;
				_netb->add_net_break_record_req(nreq);
				_netb->continue_recv_data();
			}
			//cptr->send_msg("/API/Login/ChannelInfo/Get", sb, 3);

// 			if (ctount++ > 100000)
// 			{
// 				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "end-----------ctount=%d\n", ctount);
// 				break;
// 			}
// 			cptr->send_msg("/API/NetworkConfig/NetBase/Get", sb, 3);
// 			cptr->send_msg("/API/SystemInfo/Base/Get", sb, 3);
// 			cptr->send_msg("/API/NetworkConfig/NetBase/Get", sb, 3);
// 			cptr->send_msg("/API/ChannelConfig/ImageControl/Range", sb, 3);
		}

		const void *p = NULL;
		// 	std::shared_ptr<stream> st = std::make_shared<stream>(ptr, std::bind(&main_stream_data_cb, std::placeholders::_1, p));
		// 	st->start(STREAM_TYPE_MAIN, 0, E_PREVIEW, true);
		// 
		// 	std::shared_ptr<stream> sub = std::make_shared<stream>(ptr, std::bind(&sub_stream_data_cb, std::placeholders::_1, p));
		// 	sub->start(STREAM_TYPE_SUB, 0, E_PREVIEW, true);
		//	sleep(5);
		// 	DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "stop------------stream start\n");
		// 	ptr->stop();
		// 	ptr.reset();
		// 	sub.reset();
		// 	st.reset();
	}
	std::shared_ptr<http_client> cptr;
	const char *_pwd = NULL;
	const char *_host = NULL;
	std::shared_ptr<stream> _netb = NULL;
	int stream_bkcb(stream_break_status_e status)
	{
		DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "stream break\n");
	}
	void open_stream( int ch, bool enc_json, STREAMTYPE_E tp)
	{
		std::shared_ptr<api_stream_param_t> pm = std::make_shared<api_stream_param_t>();
		pm->ch = ch;
		pm->enc_json_body = enc_json;
		pm->st = tp;
		pm->tp = E_PREVIEW;
		pm->cb = std::bind(&test_http_client::main_stream_data_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2, pm);

		std::shared_ptr<stream> st = std::make_shared<stream>(cptr, *pm, std::bind(&test_http_client::stream_bkcb, shared_from_this(), std::placeholders::_1));
		st->start();
	}

	void cli_start(const char* host,const char* port, const char *pwd,  int ch)
	{
		_pwd = pwd;
		_host = host;
		std::shared_ptr<int> slo = std::make_shared<int>(0);
		ps.host = host;
		ps.port = port;
		ps.chn = ch;
		if (strcmp(port, "443") == 0)
			ps.https = true;
		else
			ps.https = false;
		ps.getfunc = std::bind(&test_http_client::getpwd, shared_from_this(),std::placeholders::_1, std::placeholders::_2);
		ps.lcb = std::bind(&test_http_client::login_status_fun, shared_from_this(), std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, slo);
		ps.gcb = std::bind(&test_http_client::handle_msg_cb, shared_from_this(),std::placeholders::_1, std::placeholders::_2);
		ps.get_alarm_time_interval = 1;
		ps.reconnect = true;
		ps.oem_type = -1;
		// Launch the asynchronous operation
		cptr = std::make_shared<http_client>(ps);
		cptr->start();
		std::string sd("{\"version\":\"1.0\",\"data\":{\"type\":[\"base_salt\"]}}");
		hl::shared_buffer sb(sd);

		while (1)
		{
			if (*slo)
			{
				cptr->send_msg("/API/Maintenance/TransKey/Get", sb, 3);
				break;
			}
			else
				DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "wait login sleep 5\n");
			sleep(1);
		}
		bool enc_json = true;;
		if (strstr(_host, "11.73") != NULL)
		{
			enc_json = false;
		}

		cptr->send_msg("/API/Login/DeviceInfo/Get", sb, 3);


		const void *p = NULL;
		open_stream(0, enc_json, STREAM_TYPE_MAIN);
		open_stream(0, enc_json, STREAM_TYPE_SUB);

		//api_stream_param_t spm;
#if 0

		api_stream_param_t stpm;
		stpm.cb = std::bind(&test_http_client::main_stream_data_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2, &stpm);
		stpm.ch = 0;
		stpm.enc_json_body = enc_json;
		stpm.st = STREAM_TYPE_REPORT;
		stpm.tp = E_PREVIEW;
		std::shared_ptr<stream> mob = std::make_shared<stream>(cptr, stpm);
		mob->start();
		//_netb = std::make_shared<stream>(cptr, std::bind(&test_http_client::netb_stream_data_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2, p));

		net_break_record_info_s nreq;
		nreq.Begin.Month = 1;
		nreq.Begin.Day = 23;
		nreq.Begin.Year = 2022;
		nreq.Begin.Hour = 10;
		nreq.Begin.Minute = 1;
		nreq.Begin.Second = 10;

		nreq.End.Month = 1;
		nreq.End.Day = 23;
		nreq.End.Year = 2022;
		nreq.End.Hour = 10;
		nreq.End.Minute = 2;
		nreq.End.Second = 0;
		nreq.channel = 0;
		nreq.recordType = 4294967295;
		nreq.stream_type = 0;
#endif

// 		_netb->add_net_break_record_req(nreq);
// 		_netb->start(STREAM_TYPE_MAIN, 0, E_NET_BREAK_RECORD, enc_json);
// 
// 		std::thread bthread(other_thread, shared_from_this());
// 		bthread.detach();
//		pm.cb = std::bind(&test_http_client::dul_stream_data_cb, shared_from_this(), std::placeholders::_1, std::placeholders::_2, p);
//		dul = std::make_shared<stream>(cptr, pm );
		//dul->start(STREAM_TYPE_DUALTALK_WITH_DEV, 0, E_DUALTALK_DEV, enc_json); 
		//cptr->send_msg("/API/Login/ChannelInfo/Get", sb, 3);
		

		int ppk = 0;
		while (1)
		{
			sleep(20);
// 			if (ppk++ > 1)
// 				break;
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "-------------sleep60 ct=%d------------\n", ppk);
		}

		cptr->stop();
// 		st->stop();
// 		sub->stop();
// 
// 		sub.reset();
// 		st.reset();
		cptr.reset();
	}
};


void upgrade_data_fun(hl::shared_buffer &sb, int &len)
{
	static FILE *fp;
	if (fp == NULL)
	{
		fp = fopen("./upg-test-file", "rb");
		if (fp == NULL)
		{
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "open file failed\n");
			return;
		}
	}

		void *buf = NULL;
		if (sb.size() < 102400)
		{
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "buf-------small\n");
			return;
		}
		buf = (void*)sb.data();
		int rlen = fread(buf, 1, 102400, fp);
		if (rlen == 0)
		{
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "file end\n");
		}
		//DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "readfilelen=%d\n", rlen);
		len = rlen;
	
}
//
// FILE *paudio = NULL;

struct param_t
{
	const char *host;
	const char *port;
	const char *pwd;
	int _ch;
	std::shared_ptr<test_http_client> sp;
};

void other_thread(std::shared_ptr<test_http_client> tc)
{
	tc->other_thread_body();
}

void client_main_thread(std::shared_ptr<param_t> pt)
{
	(pt->sp)->cli_start(pt->host, pt->port, pt->pwd, pt->_ch);
}
void open_ipc(const char *host, const char *port, const char *pwd,  int ch)
{
	std::shared_ptr<test_http_client> ct1 = std::make_shared<test_http_client>();

	std::shared_ptr<param_t> pt = std::make_shared<param_t>();
	pt->host = host ;
	pt->port = port;
	pt->pwd = pwd;
	pt->sp = ct1;
	pt->_ch = ch;
	std::thread bthread(client_main_thread, pt);
	bthread.detach();
}

#if 1
int main(int argc, char** argv)
{

	//test();
// 	boost::container::vector<boost::asio::const_buffer> tmp_mb;
// 	tmp_mb.reserve(5);
// 	if (tmp_mb.empty())
// 		DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "--eeeeeeee\n");
// 	else
// 		DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "--nnnnnnnnnnn\n");

	// Check command line arguments.
// 	if (argc != 3 )
// 	{
// 		std::cerr <<
// 			"Usage: http-client-async <host> <port> \n" <<
// 			"Example:\n" <<
// 			"    http-client-async www.example.com 80 \n" <<
// 			"    http-client-async www.example.com 80 1.0\n";
// 		return EXIT_FAILURE;
// 	}
//	open_ipc("www.baidu.com", "443", "admin123.");
	rs_http_client::print_set_get(8);
	//open_ipc("172.20.55.6", "65012", "admin123.", 0);
	//open_ipc("172.20.60.33", "80", "11111qqq", 0);
	open_ipc("172.20.56.30", "80", "admin123.", 0);

//	open_ipc("192.168.1.106", "80", "admin123.", 1);
// 	open_ipc("172.16.11.36", "80", "admin123.",2);
// 	open_ipc("172.16.11.14", "80", "admin123.",3);
// 	open_ipc("172.16.11.50", "80", "admin123.",4);
// 	open_ipc("172.16.11.56", "80", "admin123.", 5);
// 	open_ipc("172.16.11.65", "80", "admin123.", 6);
// 	open_ipc("172.16.11.70", "80", "admin123.", 7);
// 	open_ipc("172.16.11.76", "82", "admin123.", 8);
// 	open_ipc("172.16.11.95", "80", "admin123.", 9);
// 	open_ipc("172.16.11.103", "80", "admin123.", 10);
// 	open_ipc("172.16.11.108", "80", "admin123.", 11);
// 	open_ipc("172.16.11.109", "80", "admin123.", 12);
// 	open_ipc("172.16.11.119", "80", "admin123.", 13);
// 	open_ipc("172.16.11.120", "80", "admin123.", 14);
// 	open_ipc("172.16.11.122", "80", "admin123.", 15);
// 	open_ipc("172.16.11.123", "80", "admin123.", 16);


//	open_ipc("10.10.25.152", "80", "admin123.");
// 	struct stat sbf;
// 	stat("./upg-test-file", &sbf);
// 	send_buf_s sn;
// 	sn.uri = "/test/upgrade";
// 	sn.upgrade_token = "132467980";
// 	sn.data_len = sbf.st_size;
// 	sn.get_data_cb = std::bind(&upgrade_data_fun, std::placeholders::_1, std::placeholders::_2);
// 	std::shared_ptr<session> ss = std::make_shared<session>();
// 	ss->run(sn, host, port);
	while (true)
	{
		DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "stat\n");
		sleep(10);
	}
	
	DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "-------------end------------\n");
	return EXIT_SUCCESS;
}
#else

void test()
{
	using namespace rapidjson;

	// 	boost::format fstr("%1%/%2%/%3%");
	// 	boost::format tstr("%1%:%2%:%3%");
	// 	fstr % 2 % 3 % 2022;
	// 	tstr % 23 % 13 % 54;
	// 	DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "fstr=%s\n", fstr.str().c_str());
	// 	fstr.clear();
	// 	tstr.clear();
	// 	fstr % 12 % 13 % 2021;
	// 	tstr % 13 % 13 % 14;
	// 	DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "fstr=%s\n", fstr.str().c_str());
	BYTE m = 2, D = 32;

	hl::json::document jbody;

	boost::format fstr("%1%/%2%/%3%");
	boost::format tstr("%1%:%2%:%3%");
	fstr % (int)m % (int)D % 2002;
	GenericValue<UTF8<> > dtmp(fstr.str().c_str(), fstr.size(), jbody.GetAllocator());
	jbody.AddMember("start_date", dtmp, jbody.GetAllocator());
	tstr % 8 % 44 % 59;
	GenericValue<UTF8<> > ttmp(tstr.str().c_str(), tstr.size(), jbody.GetAllocator());
	jbody.AddMember("start_time", ttmp, jbody.GetAllocator());
	hl::json::string bstr(jbody);
	DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR, "------------send reqjbody=%s\n", bstr.data());

}
#include <stdio.h>
#include <openssl/rsa.h>
#include <openssl/pem.h>
#define PASS "8888"   
int test_dec_enc_rsa(const char *prkey, const char *pukey)
{
	BIO *bio = NULL;
	RSA *publicRsa = NULL;
	RSA *privateRsa = NULL;
	if ((bio = BIO_new_mem_buf((void *)pukey, strlen(pukey))) == NULL) {
		DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR,"BIO_new_mem_buf publicKey error\n");
		return -1;
	}

	if ((publicRsa = PEM_read_bio_RSAPublicKey(bio, NULL, NULL, NULL)) == NULL) {
		DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR,"PEM_read_bio_RSAPublicKey error\n");
		return -1;
	}
	BIO_free_all(bio);

	if ((bio = BIO_new_mem_buf((void *)prkey, -1)) == NULL) {
		DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR,"BIO_new_mem_buf privateKey error\n");
		return -1;
	}
	OpenSSL_add_all_algorithms();
	if ((privateRsa = PEM_read_bio_RSAPrivateKey(bio, NULL, NULL, (char *)PASS)) == NULL) {
		DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR,"PEM_read_RSAPrivateKey error\n");
		return NULL;
	}
	BIO_free_all(bio);

	unsigned char *source = (unsigned char *)"123456789";

	int rsa_len = RSA_size(publicRsa);

	unsigned char *encryptMsg = (unsigned char *)malloc(rsa_len);
	memset(encryptMsg, 0, rsa_len);

	int len = rsa_len - 11;

	if (RSA_public_encrypt(len, source, encryptMsg, publicRsa, RSA_PKCS1_PADDING) < 0)
		DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR,"RSA_public_encrypt error\n");
	else {
		rsa_len = RSA_size(privateRsa);
		unsigned char *decryptMsg = (unsigned char *)malloc(rsa_len);
		memset(decryptMsg, 0, rsa_len);

		int mun = RSA_private_decrypt(rsa_len, encryptMsg, decryptMsg, privateRsa, RSA_PKCS1_PADDING);

		if (mun < 0)
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR,"RSA_private_decrypt error\n");
		else
			DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR,"RSA_private_decrypt %s\n", decryptMsg);
	}

	RSA_free(publicRsa);
	RSA_free(privateRsa);
	return 0;
}
bool generate_key()
{
	int				ret = 0;
	RSA				*r = NULL;
	BIGNUM			*bne = NULL;
	BIO				*bp_public = NULL, *bp_private = NULL;

	int				bits = 2048;
	unsigned long	e = RSA_F4;

	// 1. generate rsa key
	bne = BN_new();
	ret = BN_set_word(bne, e);
	if (ret != 1) {
		BN_free(bne);
		return false;
	}

	r = RSA_new();
	ret = RSA_generate_key_ex(r, bits, bne, NULL);
	if (ret != 1) {

		RSA_free(r);
		BN_free(bne);
		return false;
	}

	// 2. save public key file
	bp_public = BIO_new_file("public.pem", "w+");
	ret = PEM_write_bio_RSAPublicKey(bp_public, r);
	if (ret != 1) {
		BIO_free_all(bp_public);
		RSA_free(r);
		BN_free(bne);
		return false;
	}

		BIO *pubio = BIO_new(BIO_s_mem());
		PEM_write_bio_RSAPublicKey(pubio, r);

		int pukeylen = BIO_pending(pubio);
		char *pu_key = (char*)malloc(pukeylen + 1); /* Null-terminate */
		bzero(pu_key, pukeylen + 1);
		BIO_read(pubio, pu_key, pukeylen);
		DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR,"%s\n", pu_key);


	// 3. save private key file
	bp_private = BIO_new_file("private.pem", "w+");
	ret = PEM_write_bio_RSAPrivateKey(bp_private, r, NULL, NULL, 0, NULL, NULL);


	BIO *bio = BIO_new(BIO_s_mem());
	PEM_write_bio_RSAPrivateKey(bio, r, NULL, NULL, 0, NULL, NULL);

	int keylen = BIO_pending(bio);
	char *pem_key = (char*)malloc(keylen + 1); /* Null-terminate */
	bzero(pem_key, keylen + 1);
	BIO_read(bio, pem_key, keylen);

	DBG_RSHTTPC_PRINT(LEVE_RSHTTPC_ERR,"%s\n", pem_key);


	test_dec_enc_rsa(pem_key,pu_key);

	// 4. free

	BIO_free_all(bp_public);
	BIO_free_all(bp_private);
	BIO_free_all(bio);
	BIO_free_all(pubio);
	RSA_free(r);
	BN_free(bne);


	free(pem_key);
	return (ret == 1);
}

int main(int argc, char* argv[])
{
	//generate_key();

	return 0;
}
#endif