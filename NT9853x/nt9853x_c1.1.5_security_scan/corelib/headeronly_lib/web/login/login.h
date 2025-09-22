#pragma once
#include "../common/api_param.h"
#include <web/pass_through/pass_through.h>
#include "../common/digest_server.h"
#include "../common/base64.h"
#include "../user_manager/user_manager.h"
#include <hl/strand.h>
#include <hl/expiration.h>
#ifndef _WIN32 
#include "rs_common/net_interface.h"
#include "log_def.h"
#endif
namespace web
{
	namespace login
	{
		namespace __detail
		{
			struct token_param
			{
				std::string sesseion_id;
				std::string token;
				std::string user_id;
				int time;
				token_param(std::string _sesseion_id, std::string _token, std::string _user_id, int _time);
				token_param()
				{

				}
			};

			using namespace hl::http;
			using boost::multi_index_container;
			using namespace boost::multi_index;
			class session_manager : public hl::strand::cpu
			{
				multi_index_container<
					fail_sessions_info,
					indexed_by<
					sequenced<>,
					hashed_unique<BOOST_MULTI_INDEX_MEMBER(fail_sessions_info, std::string, session_id) > >
				> _fail_sessions;

				hl::mutex _mutex;
				std::map<std::string, token_param> _token_member;
				boost::asio::steady_timer _timer{ get_strand() };

				enum
				{
					e_max_fail_session_num = 100
				};

				void on_timer();
				void strat_timer();
				void write_log(int subtype, const std::string& user_id, const std::string& ip, const hl::shared_buffer& body);
				void login_expired(const boost::shared_ptr<user_info>& info, const std::string& destroy_reason, const hl::shared_buffer& body);
				void on_register_login_api(const boost::shared_ptr<api_req_info>& req, const reply_handle_type& reply_handle);
				void on_register_logout_api(const boost::shared_ptr<api_req_info>& req, const reply_handle_type& reply_handle);
				void on_register_gtc_api(const boost::shared_ptr<api_req_info>& req, const reply_handle_type& reply_handle);
				session_manager();
			public:
				void register_login_api(const web::register_api_param& param);
				void register_logout_api(const web::register_api_param& param);
				void register_gtc_api(const web::register_api_param& param);
				bool is_fail_session_internal(const std::string& session, fail_sessions_info& info);
				void insert_fail_sessions(const fail_sessions_info& fail_session);
				static session_manager& instance()
				{
					static session_manager s_session_manager;
					return s_session_manager;
				}
			};
			
		}
		void insert_fail_sessions(const fail_sessions_info& fail_session);
		bool is_fail_session(const std::string& session, fail_sessions_info& info);
		void register_login_api(const web::register_api_param& param);
		void register_logout_api(const web::register_api_param& param);
		void register_gtc_api(const web::register_api_param& param);

	}
}