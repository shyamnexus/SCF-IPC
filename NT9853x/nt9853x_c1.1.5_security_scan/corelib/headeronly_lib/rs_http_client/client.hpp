#pragma once
#include <boost/beast/core.hpp>
#include <boost/beast/ssl.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/version.hpp>
#include <boost/container/vector.hpp>
#include <boost/asio/read.hpp>
#include <iostream>
#include <functional>
#include <queue>
#include <map>
#include <ctime>
#include <list>
#include <hl/crypto/aes_256_gcm.h>
#include <hl/mutex.h>
#include "hl/ipchg_notify.h"
#include <rs_common/RSFrame.h>
#include <web/common/parse_details.h>
#include "type.h"
#include "comm_def.h"
#include "intf_preview.h"

#define LEVE_RSHTTPC_DGB 8
#define LEVE_RSHTTPC_INFO 7

#define LEVE_RSHTTPC_ERR 6
#define LEVE_RSHTTPC_CLOSE 5

namespace rs_http_client
{
	int print_set_get(int leve = 0);
}
#define RS_HTTPC_PRINT(pszModeName, pszFmt, ...) \
	do {\
		fprintf(stderr,"[%s][%s] line[%u] " pszFmt,pszModeName, __func__, __LINE__,  ##__VA_ARGS__);\
		fflush(stderr);\
	}while(0)

#define DBG_RSHTTPC_PRINT(u32Level, pszFmt, ...)     \
			do	\
		{	\
					if (rs_http_client::print_set_get() >= u32Level)  \
					{	\
									RS_HTTPC_PRINT("RSHTTPC",pszFmt,##__VA_ARGS__);   \
								}	\
				}	\
		while(0)


#define DBG_RSSTREAMC_PRINT(u32Level, pszFmt, ...)     \
			do	\
		{	\
					if (rs_http_client::print_set_get() >= u32Level)  \
					{	\
									RS_HTTPC_PRINT("APISTREAM",pszFmt,##__VA_ARGS__);   \
								}	\
				}	\
		while(0)

namespace rs_http_client
{
	namespace beast = boost::beast;         // from <boost/beast.hpp>
	namespace http = beast::http;           // from <boost/beast/http.hpp>
	namespace net = boost::asio;            // from <boost/asio.hpp>
	namespace ssl = boost::asio::ssl;
	using tcp = boost::asio::ip::tcp;       // from <boost/asio/ip/tcp.hpp>
	enum login_status_e
	{
		e_login_ok = 0,
		e_login_faile,
		e_read_timeout,
		e_connect_break,
		e_login_out,
	};
	enum stream_break_status_e
	{
		e_stream_initiative_close = 0,
		e_stream_recv_overtime,
		e_stream_success,
		e_net_read_error,
		e_net_connect_error,
		e_session_id_not_found = 400,
		e_check_id_not_found = 401,
		e_key_id_not_found,
		e_json_format_invalid,
		e_no_frame_data,
		e_dec_failed,
		e_msg_type_error,
		e_get_rand_id_failed,
		e_no_authority,
		e_no_resource,
		e_close_direct,
		e_talk_busy,
		e_talk_fail,
		e_no_bandwidth,
		e_playback_mutex,
	};

    enum session_flag_e
    {
        e_main_flag = 0,
        e_alarm_flag,
        e_login_flag = 3,
        e_temp_flag,
    };


	// Performs an HTTP GET and prints the response
	typedef std::function<void(std::string& user, std::string& pwd)> get_user_pwd_f;
	typedef std::function<void(login_status_e status, const boost::string_view& reason, const boost::string_view& ec)> login_status_cb;
	//typedef hl::strand::callback<void(const std::string &uri, hl::shared_buffer msgbody)> give_msg_cb;
	typedef std::function<void(const std::string uri, const std::string msgbody, unsigned int id)> give_msg_cb;
	typedef std::function<void()> keep_alive_cb;
	typedef std::function<void(std::string jsonstr, int& datalen)> data_cb;
	typedef std::function<void(hl::shared_buffer& sb, int& datalen, login_status_e status)> upgread_data_cb;

	  
	typedef  std::function<int(hl::shared_buffer sb, int state)> stream_data_cb;
	  
	typedef std::function<int(stream_break_status_e status)> stream_break_cb;
	typedef std::function<void()> notify_cb;

	typedef struct {
		bool sendflag = false;
		data_cb _kcb;
		notify_cb _nclose_cb;
		notify_cb _nlogin_out_cb;
	}stream_info;

	typedef struct {
		const char* host = NULL;
		const char* port = NULL;
		bool https = false;
		bool reconnect = true;
		unsigned char get_alarm_time_interval = 0;//0:do not get alarm
		get_user_pwd_f getfunc;
		login_status_cb lcb;
		give_msg_cb gcb;
		keep_alive_cb kal_cb;
		int oem_type;
		int chn = -1;
		bool login_use_register_uid = true;
	} http_client_param_s;
	typedef struct
	{
		std::string uri;
		hl::shared_buffer msg_buf;
		int timeout = 5;
		bool internal_flag = false;
		bool empty_body_req = false;
		bool auth = false;
		upgread_data_cb get_data_cb;
		std::string upgrade_token;
		int data_len = 0;
		int seq = 0;
		unsigned int id;
	} send_buf_s;

	class http_client : public std::enable_shared_from_this<http_client>
	{
	private:
		bool _dead = false;
		bool _stop = false;
		int _stop_count = 0;
		give_msg_cb _resp_msgbody_cb;
		bool _auto_reconnect = false;
        bool _reconnect = true;
		//	http::response<http::string_body> resp;
		parse_details::str_map _sm;
		typedef std::shared_ptr<class http_client> client_sptr_t;
		boost::asio::steady_timer _timer;
		get_user_pwd_f _getcb;
		bool _login = false;
		int _timeout_ct = 0;
		unsigned char  _get_alarm_time_interval = 0;
		bool _get_alarm_frist = true;
		friend class session;
		unsigned int _stream_id = 0;
		int _seq = 0;
		hl::mutex _stream_mutex;
		bool _auth_flag = false;
		int _oem_type = 0;
		boost::shared_ptr<void> _ipchange_id;
		bool _ip_port_changed = false;
		std::shared_ptr<boost::asio::io_context> _ioc;
		bool _use_register_uid = true;
		std::list<send_buf_s> _mainsess_remain_sbuf;
		class session : public std::enable_shared_from_this<session>
		{
			tcp::resolver resolver_;
			beast::tcp_stream stream_;
			beast::flat_buffer buffer_; // (Must persist between reads)

			int _timeout = 5;
			http::response<http::string_body> _resp;
			boost::asio::steady_timer _stimer;
			std::shared_ptr<beast::ssl_stream<beast::tcp_stream> > _ssl_stream_ptr;
			client_sptr_t _client_ptr;
			bool _need_close = true;
            session_flag_e _session_flag = e_main_flag;// 0:mainsession, 1:alarmsession
			int _tcount = 0;
			bool _dead = false;
			bool _is_https = false;
			std::shared_ptr<ssl::context> _ctx_sptr;
			hl::mutex _opt_mutex;

			std::shared_ptr<boost::asio::io_context> _ioc;
		private:
			void start_stimer();
			void on_shutdown(beast::error_code ec);
			void on_stimer(const boost::system::error_code& error);
		public:
			int _local_port = 0;
			bool _sess_in_sending = false;
			bool _is_connected = false;
			http::request<http::buffer_body> req_;
			http::request<http::empty_body> _req_nobody;
			session(client_sptr_t p, bool https, session_flag_e sess_flag);
			~session();
			void close_socket();
			void run(int timeout, bool bclose);
			void push_session_msg(send_buf_s sb);
			void push_and_send_msg(send_buf_s sb);
			void push_mainsession_remainsbuf_fun();
		private:
			std::list<send_buf_s> _slbuf;
			void fill_post_req(const char* uri, const char* body, int bodylen, bool auth);
			void start_upgrade(send_buf_s sn);
			void send_continue();
			void test_fill_post_req(const char* uri, int bodylen, std::string& token, upgread_data_cb datacb);
			int _seq = 0;
			std::vector<http::request_serializer<http::buffer_body> > _vsr;
			hl::shared_buffer _data_buf;
			unsigned int _send_total_len = 0, _real_send_len = 0;
			void on_write_header(beast::error_code ec, std::size_t bytes_transferred);
			void fill_empty_body_req(const char* uri, bool auth);
			void on_resolve(beast::error_code ec, tcp::resolver::results_type results);
			void on_connect(beast::error_code ec, tcp::resolver::results_type::endpoint_type);
			void on_handshake(beast::error_code ec);
			void write_msg();
			void on_write(beast::error_code ec, std::size_t bytes_transferred);
			void on_read(beast::error_code ec, std::size_t bytes_transferred);
		};
		std::shared_ptr<session> _main_session;
		std::shared_ptr<session> _alarm_session;
		int _login_count = 0;
		int _send_heart_count = 0;
		int _login_timeout = 5;
		int _heart_timeout = 5;
		int _msg_timeout = 5;
		int _keep_login_count = 30;
		int _keep_login_time = 30;
		unsigned char _get_alarm_count = 0;

		unsigned int _alarm_read_id = 0;
		unsigned int _alarm_seq = 0;
		unsigned int _alarm_lap = 0;
		bool _can_send_alarm = false;
		bool _upperlevel_timeout_flag = false;  
		void start_timer();
		void send_heart_msg();
		void send_keep_login_msg();
		bool _expired = false;
		void on_timer();
		const std::string _strjson = "{\"version\":\"1.0\",\"data\":{}}";
		//void subscribe_alarm();
		void login(bool auth);
		bool parse_resp_reason(http::response<http::string_body>& resp, int rcode);
		void parse_alarm_resp(http::response<http::string_body>& resp);
		  
		void send_msg_own(const std::string& puri, hl::shared_buffer& jsonbdoy, int timeout);
		void send_overtime_remain_msg();
	public:
		login_status_cb _login_st_cb;
		bool _is_https = false;
		const char* _host = NULL;
		const char* _port = NULL;
		std::map<int, stream_info> _stream_info;
		int _chn = -1;
		bool _bipfrist = false;
		keep_alive_cb _kalcb;
		http_client(http_client_param_s& hcs);
		~http_client();
		void ip_changed_notify(const std::map<std::string, hl::extern_ips>& ipinfo);
		void start();
		void handle_alarm_resp(http::response<http::string_body> &resp, send_buf_s &sb);
		void handle_temp_resp(http::response<http::string_body> &resp, send_buf_s &sb);
		void handle_login_resp(http::response<http::string_body>& resp);
		void handle_main_session_resp(http::response<http::string_body>& resp, send_buf_s& sb);
		bool parse_expired(std::string &body);
		void stop();
		void reset_session(session_flag_e sess_flag);
		int create_stream_info(stream_info& kinfo);
		void modify_stream_info(unsigned int id, bool isdel);
		void send_msg(const std::string& puri, hl::shared_buffer& jsonbdoy, int timeout, unsigned int id, bool internal_flag = false);
        void send_alarm_req(const std::string &puri, hl::shared_buffer &jsonbdoy);
        void send_temp_req(const std::string &puri, hl::shared_buffer &jsonbdoy, int timeout, unsigned int id, bool internal_flag = false);
		void send_upgrade_data(const std::string& puri, upgread_data_cb funcb, int datalen, std::string& upgrade_token);
        void set_reconnect(bool reconn);
	
		void update_login_info(bool ishttps, const char* port, const char* host);
		
	};
	bool enc_msg_body(const hl::shared_buffer& hstr, const hl::shared_buffer& bstr, hl::shared_buffer& outbuf, boost::container::vector<unsigned char>& vkid);
	class msg_buf
	{
	public:
		enum
		{
			e_enc_len = 256,
			e_max_req_msg_len = 1024,
			e_max_data_len = 10 * 1024 * 1024,
			e_msg_tag = 1733578829 // "MPTg"
		};


		struct msg_prefix
		{
			unsigned int tag, header_len, json_body_len, total_len;
			msg_prefix() : tag(e_msg_tag), header_len(0), json_body_len(0), total_len(0)
			{

			}

			bool is_valid_req()
			{
				return (tag == e_msg_tag && header_len && json_body_len && header_len + json_body_len <= e_max_req_msg_len && total_len <= e_max_data_len);
			}
		}_prefix;
	private:
		hl::shared_buffer _header;
		hl::shared_buffer _json_body;
		hl::shared_buffer _enc_data;
		hl::shared_buffer _data;
		bool allocate_buf(unsigned int len, hl::shared_buffer& sb, boost::asio::mutable_buffer& mb);
	public:
		unsigned int _stream_buf_len = 1024 * 512;
		unsigned int _recv_len = 0;
		unsigned int _parsed_offset = 0;
		std::vector<char> _stream_buf;
		void reset();
		boost::asio::mutable_buffer get_prefix_buf();
		bool prepare_for_recv_msg(boost::container::vector<boost::asio::mutable_buffer>& buffers);
		bool set_hl_shared_buf(const char* data);
		unsigned int get_real_stream_data_len() const
		{
			return _prefix.total_len - (_prefix.header_len + _prefix.json_body_len);
		}
		unsigned int get_real_json_header_len() const
		{
			return _prefix.header_len;
		}
		unsigned int get_real_json_body_len() const
		{
			return _prefix.json_body_len;
		}
		const hl::shared_buffer& get_header() const
		{
			return _header;
		}
		unsigned int get_prefix_size()
		{
			return sizeof(_prefix);
		}
		const hl::shared_buffer& get_body() const
		{
			return _json_body;
		}
		const hl::shared_buffer& get_enc_data() const
		{
			return _enc_data;
		}
		hl::shared_buffer& get_enc_data()
		{
			return _enc_data;
		}

		const hl::shared_buffer& get_data() const
		{
			return _data;
		}
		hl::shared_buffer& get_data()
		{
			return _data;
		}
		hl::shared_buffer& get_header()
		{
			return _header;
		}

		hl::shared_buffer& get_body()
		{
			return _json_body;
		}
		bool set_msg(const hl::shared_buffer& header, const hl::shared_buffer& body, boost::container::vector<unsigned char>& enc_dec_key);
		bool set_msg(const hl::shared_buffer& header, const hl::shared_buffer& json_body, const hl::shared_buffer& need_enc_data, const hl::shared_buffer& data, boost::container::vector<unsigned char>& enc_dec_key);
		boost::container::vector<boost::asio::const_buffer> prepare_for_send_msg() const;
	};
	bool dec_msg_body(msg_buf& mbuf, boost::container::vector<unsigned char>& kid);
	bool dec_data_body(const msg_buf& mbuf, boost::container::vector<unsigned char>& kid, unsigned int enc_len, hl::shared_buffer& out);

	typedef enum
	{
		E_PREVIEW = 0,
		E_PLAY_BACK,
		E_DUALTALK_DEV,
		E_DUALTALK_CHANNEL,
		E_NET_BREAK_RECORD,
		E_INVALID,
	}net_business_type_E;

	enum {
		re_ok = 200,
		re_session_id_not_found = 400,
		re_check_id_not_found = 401,
		re_key_id_not_found,
		re_json_format_invalid,
		re_no_frame_data,
		re_dec_failed,
		re_msg_type_error,
		re_get_rand_id_failed,
		re_no_authority,
		re_no_resource,
		re_close_direct,
		re_talk_busy,
		re_talk_fail,
		re_no_bandwidth,
		re_playback_mutex,
	};

	typedef struct {
		DateTime Begin;
		DateTime End;
		int channel;
		char stream_type;
		unsigned int recordType;
	}net_break_record_info_s;

	typedef enum
	{
		MsgNetPreview = 1,
		MsgNetPlayback = 2,
		MsgNetDownload,
		MsgNetFrameSendComplete,
		MsgNetNeedMoreFrame,
		MsgNetNoFrameData,
		MsgNetFileEnd,
		MsgNetFrameData,
		MsgNetHeartBeat,
		MsgNetSayHello,
		MsgNetDualtalk,
		MsgNetBreakRecord,
		MsgNetUnkown,
		MsgNetBreakRecordConnected,
	}net_msg_type_E;


	typedef struct {
		STREAMTYPE_E st;
		int ch;
		net_business_type_E tp;
		bool enc_json_body;
		stream_data_cb cb;
	} api_stream_param_t;
	
	class ssocket : public std::enable_shared_from_this<ssocket>
	{
	public:
		bool _dead = false;
		unsigned short _local_port = 0;
		std::shared_ptr<boost::asio::ip::tcp::socket> _sock;
		std::shared_ptr<boost::asio::io_context> _ioc;
		tcp::resolver _resolver;
	public:
		ssocket(std::shared_ptr<boost::asio::io_context> ioc);
		~ssocket();
		boost::asio::ip::tcp::socket& get_sock();
		void close();
		unsigned short get_local_port();
		template <typename WriteHandler>
		void async_connect(boost::asio::ip::tcp::endpoint& endp, const WriteHandler& handler)
		{
			if (_dead)
			{
				handler(boost::system::errc::make_error_code(boost::system::errc::owner_dead), 0);
				return;
			}
			_sock->async_connect(endp, handler);
		}
		
		template <typename WriteHandler>
		void async_resolve(const char* host, const char* port, const WriteHandler& handler)
		{
			if (_dead)
			{
				tcp::resolver::results_type results;
				handler(boost::system::errc::make_error_code(boost::system::errc::owner_dead),results);
				return;
			}
			_resolver.async_resolve(host, port, handler);
		}

		template <typename WriteHandler>
		void async_connect(tcp::resolver::results_type &results, const WriteHandler& handler)
		{
			if (_dead)
			{
				handler(boost::system::errc::make_error_code(boost::system::errc::owner_dead), 0);
				return;
			}
			boost::asio::async_connect(*_sock, results, handler);
		}
		
		template <typename MutableBufferSequence, typename ReadHandler>
		void async_read_some(const MutableBufferSequence& buffers, const ReadHandler& handler)
		{
			if (_dead)
			{
				handler(boost::system::errc::make_error_code(boost::system::errc::owner_dead), 0);
				return;
			}
			_sock->async_read_some(buffers, handler);
		}
		template <typename Buffers, typename WriteHandler>
		void async_read(const Buffers& buffers, const WriteHandler& handler)
		{
			if (_dead)
			{
				handler(boost::system::errc::make_error_code(boost::system::errc::owner_dead), 0);
				return;
			}
			boost::asio::async_read(*_sock, buffers, handler);
		}
		template <typename Buffers, typename CompletionCondition, typename WriteHandler>
		void async_read(const Buffers& buffers, const CompletionCondition& completion_condition, const WriteHandler& handler)
		{
			if (_dead)
			{
				handler(boost::system::errc::make_error_code(boost::system::errc::owner_dead), 0);
				return;
			}
			boost::asio::async_read(*_sock, buffers, completion_condition, handler);
		}
		template <typename Buffers, typename WriteHandler>
		void async_write(const Buffers& buffers, const WriteHandler& handler)
		{
			if (_dead)
			{
				handler(boost::system::errc::make_error_code(boost::system::errc::owner_dead), 0);
				return;
			}
			boost::asio::async_write(*_sock, buffers, handler);
		}
		template <typename Buffers, typename CompletionCondition, typename WriteHandler>
		void async_write(const Buffers& buffers, const CompletionCondition& completion_condition, const WriteHandler& handler)
		{
			if (_dead)
			{
				handler(boost::system::errc::make_error_code(boost::system::errc::owner_dead), 0);
				return;
			}
			boost::asio::async_write(*_sock, buffers, completion_condition, handler);
		}
		typedef std::shared_ptr<ssocket> ptr;
	};
	
	class stream : public std::enable_shared_from_this<stream>
	{
		msg_buf _recv_buf;
		std::queue<msg_buf> _send_queue;
		std::shared_ptr<http_client> _http_ptr;
		stream_data_cb _sdc_funcb;
		stream_break_cb _stream_break_cb;
		boost::asio::steady_timer _timer;
		//std::shared_ptr<boost::asio::ip::tcp::socket> _sock_ptr;
		ssocket::ptr _sock_ptr;
		std::string _id;
		boost::container::vector<unsigned char> _key;
		std::string _session_id;
		std::string _check_id;
		STREAMTYPE_E _stream_type = STREAM_TYPE_PVIEWMAX;
		bool _in_sending = false;
		bool _dead = false;
		int _business_type = E_INVALID;
		int _channel = 0;
		unsigned int _seq = 0;
		bool _handsharke_ok = false;
		int _enc_data_len = 0;
		int _heart_count = 0;
		int _stream_recv_count = 0;
		int _recv_data_timeout_sec = 5;
		int _reconnect_timeout = 5;
		unsigned int _my_id = 0;
		int _print_flag = 0;
		bool _start_flag = false;
		bool _enc_json_body = true;
		bool _connected = false;
		std::queue<net_break_record_info_s> _record_info;
		char _recv_or_sendreq = 0;//top layer 1:recv, 2:sendreq
		bool  _breakrecordreconnect = false;
		int _local_ch = 0;
		std::shared_ptr<boost::asio::io_context> _ioc;
		boost::asio::coroutine *_pcort = NULL;
		msg_buf::msg_prefix *_px = NULL;
		bool _reconnect_imdt = false;
		uint64_t _index_time = 0;
		std::string _str_host;
		const int _dec_interval = 32;
		int _dec_count = 0;
		bool _can_send_data = false;
	public:
		stream(std::shared_ptr<http_client> ptr, api_stream_param_t& parm,stream_break_cb sbc);
		~stream();
		void start();
		void add_net_break_record_req(net_break_record_info_s& rinfo);
		void continue_recv_data();
		void send_stream_data(const hl::shared_buffer bf);
		void stop();
	private:
		void main_session_login_out();
		void send_heart_beat();
		void stream_on_timer();
		void start_stream_timer();
		bool parse_id_key(const char* data, int len);
		void get_key_id_cb(std::string sb, int& len);
		void get_id_key();
		bool parse_json(int& msg_type, int& res_code);
		void send_preview_req();
		void send_dualtalk_req();
		void send_net_break_record_req();
		void need_data_req(bool bneed);

		void handle_prev_data(const boost::system::error_code& ec, size_t bytes_transferred);
		void recv_msg_and_data();
		void parse_prev_msg();
		void consume_data();
		bool _print_frist = true;
		void handle_hello_resp(int msg_type, int res_code);
		void get_stream_data(int msg_type, int res_code);
		bool _read_flag = false;
		void read_prefix();
		template<typename T>
		bool get_jsonbody_value(std::string &ts, const char *fstr, T &v);
		void handle_msg(const boost::system::error_code& error, size_t bytes_transferred);
		void handle_prefix(const boost::system::error_code& error, size_t bytes_transferred);
		void over_send(const boost::system::error_code& error, std::size_t bytes_transferred);
		void start_send(msg_buf& bf);
		void over_connect(const boost::system::error_code& error);
		void send_hello();
		void on_resolve(const boost::system::error_code& error, tcp::resolver::results_type results);
	};
}
