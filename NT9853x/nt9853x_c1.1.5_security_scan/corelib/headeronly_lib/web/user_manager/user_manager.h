#pragma once
#include <boost/container/deque.hpp>
#include <boost/container/map.hpp>
#include <boost/typeof/typeof.hpp>
#include <boost/multi_index_container.hpp>
#include <boost/multi_index/hashed_index.hpp>
#include <boost/multi_index/identity.hpp>
#include <boost/multi_index/member.hpp>
#include <boost/multi_index/sequenced_index.hpp>
#include <hl/expiration.h>

#include "../common/common.h"
#include <iostream>
namespace web
{
	class user_manager
	{
	public:
		struct info
		{
			std::string user_id;
			unsigned int session_time; // per user id
			unsigned int max_session_count; // per user id

			info(const std::string& user_id, unsigned int session_time, unsigned int max_session_count);
			info()
			{
			}
		};
	private:

		hl::mutex _mutex;
		std::map<std::string, std::list<boost::shared_ptr<login::user_info> > > _login_users;
		std::map<std::string, info> _user_info_cfg;
		bool new_login_internal(const boost::shared_ptr<login::user_info>& user_info);
		void go_away_session_internal(const boost::shared_ptr<login::user_info>& user_info, const std::string& go_away_reason);
		void go_away_user_internal(const std::string& user_id, const std::string& go_away_reason);
		void go_away_ip_internal(const std::string& user_id, const std::string& ip, const std::string& go_away_reason);
		void set_user_info_internal(const std::map<std::string, info>& cfg);
		size_t get_user_info_internal(const std::string& user_id);
		void go_away_all_web_session_internal(const std::string& go_away_reason);
	public:
		static void set_user_info(const std::map<std::string, info>& cfg);
		static size_t get_user_info(const std::string& user_id);
		static bool new_login(const boost::shared_ptr<login::user_info>& user_info);
		static void go_away_session(const boost::shared_ptr<login::user_info>& user_info, const std::string& go_away_reason);
		static void go_away_user(const std::string& user_id, const std::string& go_away_reason);
		static void go_away_ip(const std::string& user_id, const std::string& ip, const std::string& go_away_reason);
		static void go_away_all_web_session(const std::string& go_away_reason);
		static user_manager& instance()
		{
			static user_manager s_user_manager;
			return s_user_manager;
		}
	};
}