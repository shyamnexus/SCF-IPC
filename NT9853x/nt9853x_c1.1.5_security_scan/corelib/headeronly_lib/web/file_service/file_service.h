#pragma once

#include <boost/make_shared.hpp>
#include <boost/algorithm/algorithm.hpp>
#include <boost/typeof/typeof.hpp>
#include <boost/asio/coroutine.hpp>
#include <boost/algorithm/string/trim.hpp>

#include <sys/stat.h>
#include <sys/types.h>

#include <map>
#include <fstream>
#include <hl/strand.h>
#include <hl/http/server.h>

#include "../common/session_token_auth.h"
#include "../key_manager/key_manager.h"
#include "../login/login.h"

#ifdef _WIN32
#define stat _stat
#endif

namespace web
{
	namespace __detail
	{
		using namespace hl::http;
		
		inline std::pair<std::string, std::string>& surveillanceplugin_name()
		{
			static std::pair<std::string, std::string> _;
			return _;
		}
		
		inline std::string& index_html_ins()
		{
			static std::string s_index_html;
			return s_index_html;
		}

		inline std::map<std::string, std::string>& mime_types_ins()
		{
			static std::map<std::string, std::string> s_mime_types;
			return s_mime_types;
		}

		inline std::set<std::string>& no_auth_web_files()
		{
			static std::set<std::string> s_no_auth_web_files;
			return s_no_auth_web_files;
		}

		inline std::string& login_resources()
		{
			static std::string s_login_resources;
			return s_login_resources;
		}

		inline bool& low_cpu()
		{
			static bool _{};
			return _;
		}

		struct ie_file_tag {};
		struct async_file : public hl::strand::basic<ie_file_tag>, public boost::asio::coroutine, public boost::enable_shared_from_this<async_file>
		{
			FILE* _fd;
			std::string _path;
			std::string _etag;
			std::vector<char> _buf;
			int _n;
			struct stat _info;
			std::string _home_dir;
			char* _real_path;
			std::string _error_reply;

			std::string _sesseion_id;
			web::login::fail_sessions_info _fail_sid_info;
			std::string _fail_sid_info_reason;

			bool _is_persistent_conn;
			std::string _src_path;
			async_file(const std::string& home_dir);
			~async_file();
			void go(bool result, const server::connection_ptr& conn, const server::message_type& body);
			void set_mime_type(const std::string& path, const server::connection_ptr& conn);
			void start(bool result, const server::connection_ptr& conn, const server::message_type& body);
		};

		class file_service_manager : public hl::strand::cpu
		{
			bool _ban_web;
			char* resolved_path;
			void register_mimi_type(const char* ext, const char* type);
			void read_no_auth_file(const std::string& home_dir);
			void file_service_handler(bool result, const server::connection_ptr& conn, const server::message_type& body, const std::string& home_dir);
		public:
			void register_other_file_service(bool is_internal, const std::string& url_prefix, const std::string& home_dir);
			void register_file_service(bool is_internal, const std::string& url_prefix, const std::string& home_dir, const std::string& homepage, bool ban_web);
			static file_service_manager& instance()
			{
				static file_service_manager s_file_service_manager;
				return s_file_service_manager;
			}
		};
	}
	void set_surveillanceplugin(const std::string& plugin_name, const std::string& redirect_url);
	void register_file_service(bool is_internal, const std::string& url_prefix, const std::string& home_dir, const std::string& homepage = "index.html", bool ban_web = false);
	void register_other_file_service(bool is_internal, const std::string& url_prefix, const std::string& home_dir);
}