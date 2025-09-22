#pragma once
#include <string>

namespace web
{
	namespace login
	{
		inline std::string get_scope()
		{
			return "web_session";
		}

		struct user_info
		{
			std::string user_id;
			std::string peer_ip;
			std::string sesseion_id;
			std::string token;
			std::string register_uid;
			std::string body;
			bool is_https;
			bool web_login;

			user_info()
			{

			}

			user_info(const std::string& user_id, const std::string& peer_ip, const std::string& sesseion_id, const std::string& token, bool is_https = false, bool web_login = false)
				: user_id(user_id), peer_ip(peer_ip), sesseion_id(sesseion_id), token(token), is_https(is_https), web_login(web_login)
			{

			}
		};

		struct fail_sessions_info
		{
			std::string session_id;
			login::user_info user_info;
			std::string reason;

			fail_sessions_info()
			{

			}

			fail_sessions_info(const std::string& session_id, const login::user_info& user_info,
				const std::string& reason) : session_id(session_id), user_info(user_info), reason(reason)
			{

			}
		};
 
		bool is_fail_session(const std::string& session, fail_sessions_info& info);
		void insert_fail_sessions(const fail_sessions_info& fail_session);
	}
}