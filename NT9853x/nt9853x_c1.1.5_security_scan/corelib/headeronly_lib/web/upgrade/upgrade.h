#pragma once
#include <hl/strand.h>
#include <hl/http/server.h>

#include <boost/shared_ptr.hpp>

#include "../pass_through/pass_through.h"

#ifndef _WIN32
#include <securec/securec.h>
#endif

#ifndef BOOST_PP_LOCAL_LIMITS
#define BOOST_PP_LOCAL_LIMITS (0, 10)
#define BOOST_PP_LOCAL_MACRO(n) \
    HL_PP_ENUM_TEMPLATE(n, typename Arg) \
    inline void __UPGRADE_DBG_I(const std::string& module, int line,  BOOST_PP_IF(n, const std::string &f, const std::string &f = "")  BOOST_PP_COMMA_IF(n) BOOST_PP_ENUM_BINARY_PARAMS(n, Arg, const& arg)) \
        { \
			std::cout << (boost::format("<%1%> [%2%] : ") % module % line).str() + (boost::format(f) HL_PP_ENUM_PARAMS(n, % arg)).str() + "\n"; \
        }

#include BOOST_PP_LOCAL_ITERATE()

#endif

#define UPGRADE_DBG(...)  __UPGRADE_DBG_I("WEB::UPGRADE", __LINE__, ##__VA_ARGS__)

namespace app_interface
{
	namespace upgrade
	{
		//size_t gggsize = 0;
		void* begin(const std::string& token, size_t size, const std::string& user_id, const std::string& remote_ip, std::string& error_code);
		//{
		//	gggsize = size;  
		//	static std::vector<char> v; 
		//	v.resize(1024 * 1024 * 1024); 
		//	return v.data(); 
		//}
		void end(void* p, const std::string& user_id, const std::string& remote_ip, std::string& error_code);
		//{
		//	std::cout << gggsize << "----\n";
		//	//std::cout.write((char*)p, gggsize);
		//	std::cout << "----\n";
		//}
	}
}

namespace web
{
	namespace __detail
	{
		class multipart_request
		{
		private:

			boost::asio::coroutine _coro;
			std::string _boundary;
			std::string _one_line;
			std::map<std::string, std::string> _fields;
			std::map<std::string, std::string> _querys;
			size_t _cur_head_size;
			size_t _content_length;

		public:
			enum
			{
				e_hl_http_max_head_length = 2 * 1024
			};

			multipart_request();
			size_t header_size();
			size_t content_length();
			std::string get_header_value(const char* name);
			boost::tuple<boost::tribool, char*> parse(char* buf, char* end);
		private:
			bool format_header_fields(const std::string& l);
			boost::tribool consume(char c);
		};

		class upgrade : public hl::strand::cpu
		{
			struct impl : public hl::strand::cpu, public boost::asio::coroutine, public boost::enable_shared_from_this<impl>
			{
				bool _dead;

				char* _p;
				char* _src_p;
				std::string _error_code;

				multipart_request _mpreq;
				char* _parse_pos;
				boost::tribool _parser_result;

				std::string _boundary;
				size_t _file_size;
				size_t _has_recv_len;
				size_t _terminator_len;
				hl::http::server::connection_ptr _conn;

				std::string _user_id;
				impl();
				~impl();
				bool auth(const hl::http::server::connection_ptr& conn);
				bool find_boundary(const server::connection_ptr& conn);
				void on_data_callback(bool ok, const server::connection_ptr& conn, const server::message_type& body);
				void start(bool ok, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body);
				void close_notify(const hl::http::server::connection_ptr& conn);
				void stop(bool ok = false);
			};
			void on_upgrade(bool result, const hl::http::server::connection_ptr& conn, const hl::http::server::message_type& body);
			upgrade()
			{
			}

			static void regiser()
			{
				static upgrade s_upgrade;
				hl::http::server::register_request_handler("/API/Maintenance/SystemUpgrade/Upgrade", HL_STRAND_BIND(&upgrade::on_upgrade, &s_upgrade, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), false, -1);
			}
		};
	}
	using __detail::upgrade;
}