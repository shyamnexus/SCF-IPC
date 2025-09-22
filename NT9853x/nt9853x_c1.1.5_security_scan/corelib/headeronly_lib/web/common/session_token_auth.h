#pragma once
#include <hl/expiration.h>
#include "common.h"

namespace web
{
	namespace __detail
	{
		inline unsigned short pares_host_for_port(const std::string& host, bool is_ssl)
		{
			if (host.empty())
				return 0;
			if(host.find("[") != std::string::npos)//ipv6
			{
				if(*host.rbegin() == ']')
					return is_ssl ? 443 : 80;
				else
				{
					auto port = host.substr(host.find(']') + 2);
					try
					{
						auto s_port = boost::lexical_cast<unsigned short>(port);
						return s_port;
					}
					catch (const boost::bad_lexical_cast&)
					{
						std::cout<<__FUNCTION__<<":"<<"bad_lexical_cast "<<port<<std::endl;
						return 0;
					}
				}
			}
			else//ipv4
			{
				if (host.find(":") == std::string::npos)
					return is_ssl ? 443 : 80;
				else
				{
					auto port = host.substr(host.find(':') + 1);
					try
					{
						auto s_port = boost::lexical_cast<unsigned short>(port);
						return s_port;
					}
					catch (const boost::bad_lexical_cast&)
					{
						std::cout<<__FUNCTION__<<":"<<"bad_lexical_cast "<<port<<std::endl;
						return 0;
					}
				}
			}
		}

		inline std::string pares_session(const std::string& cookie, const unsigned short& port)
		{
			std::string session = "session";
			session.append("_").append(boost::lexical_cast<std::string>(port)).append("=");
			const char* p = strstr(cookie.c_str(), session.c_str());
			if (!p)
			{
				p = strstr(cookie.c_str(), "session=");
				if(!p)
					return "";
				p += sizeof("session=") - 1;
			}
			else
				p += session.size();

			
			std::string s;
			s.reserve(64);

			for (; p != cookie.c_str() + cookie.size(); ++p)
			{
				if (*p == ';')
					break;

				s.push_back(*p);
			}

			return s;
		}

		inline boost::shared_ptr<void> session_auth(const std::string& cookie, const std::string& ip, bool is_flush = true, const unsigned short& port = 80)
		{
			hl::expiration::notify_id nid;
			std::string sessionid = pares_session(cookie, port);
			boost::shared_ptr<void> user_info = hl::expiration::get(web::login::get_scope(), sessionid, nid, NULL, is_flush);
			if (!user_info)
				return boost::shared_ptr<void>();

			login::user_info* ui = (login::user_info*)user_info.get();
			if (ui->peer_ip != ip)
				return boost::shared_ptr<void>();

			return user_info;
		}

		inline bool session_token_auth(const std::string& cookie, const std::string& token, std::string& user, const std::string& ip, bool is_flush = true, const unsigned short& port = 80)
		{
			hl::expiration::notify_id nid;
			std::string sessionid = pares_session(cookie, port);
			boost::shared_ptr<void> user_info = hl::expiration::get(web::login::get_scope(), sessionid, nid, NULL, is_flush);
			if (!user_info)
				return false;

			login::user_info* ui = (login::user_info*)user_info.get();
			user = ui->user_id;

			if (ui->token == token && ui->peer_ip == ip)
				return true;

			return false;
		}
	}

	using __detail::pares_host_for_port;
	using __detail::pares_session;
	using __detail::session_auth;
	using __detail::session_token_auth;
}