#pragma once
#include <boost/typeof/typeof.hpp>
#include <boost/multi_index_container.hpp>
#include <boost/multi_index/hashed_index.hpp>
#include <boost/multi_index/identity.hpp>
#include <boost/multi_index/member.hpp>
#include <boost/multi_index/sequenced_index.hpp>
#include <web/user_manager/user_manager.h>


namespace web
{
	

		user_manager::info::info(const std::string& user_id, unsigned int session_time, unsigned int max_session_count)
			: user_id(user_id), session_time(session_time), max_session_count(max_session_count)
		{

		}



		bool user_manager::new_login_internal(const boost::shared_ptr<login::user_info>& user_info)
		{
			hl::mutex::scoped_lock lock(_mutex);

			unsigned int max_session_count = 1;
			auto it = _user_info_cfg.find(user_info->user_id);
			if (it != _user_info_cfg.end())
			{
				max_session_count = it->second.max_session_count;
			}

			auto it2 = _login_users.find(user_info->user_id);
			if (it2 != _login_users.end())
			{
				printf("\033[1;31;40m<%s>(%d) max_session_count:%d, second.size():%d! \033[0m\n", __func__, __LINE__, max_session_count, it2->second.size());
				if (it2->second.size() >= max_session_count && max_session_count != 0)
					return false;
				//��ռģʽ��������web�ͻ���
				/*while (it2->second.size() >= max_session_count)
				{
					login::insert_fail_sessions(login::fail_sessions_info(it2->second.front()->sesseion_id, *user_info, "login_at_other"));
					hl::expiration::destroy(login::get_scope(), it2->second.front()->sesseion_id, "login_at_other");
					it2->second.pop_front();
				}*/
			}

			_login_users[user_info->user_id].emplace_back(user_info);
			return true;
		}

		void user_manager::go_away_session_internal(const boost::shared_ptr<login::user_info>& user_info, const std::string& go_away_reason)
		{
			hl::mutex::scoped_lock lock(_mutex);
			//printf("??????? %s, %d, %s, %s\n", __FUNCTION__, __LINE__, user_info->user_id.c_str(), user_info->sesseion_id.c_str());

			/*for (const auto& ii : _login_users)
			{
				for (const auto& iii : ii.second)
					printf("??????? %s, %d, %s, %s\n", __FUNCTION__, __LINE__, iii->user_id.c_str(), iii->sesseion_id.c_str());
			}*/

			auto it = _login_users.find(user_info->user_id);
			if (it == _login_users.end())
				return;

			for (auto it2 = it->second.begin(); it2 != it->second.end(); ++it2)
			{
				if (user_info->sesseion_id == (*it2)->sesseion_id)
				{
					//printf("??????? %s, %d, %s, %s\n", __FUNCTION__, __LINE__, user_info->user_id.c_str(), user_info->sesseion_id.c_str());
					login::insert_fail_sessions(login::fail_sessions_info((*it2)->sesseion_id, **it2, go_away_reason));
					hl::expiration::destroy(login::get_scope(), (*it2)->sesseion_id, go_away_reason);
					it->second.erase(it2);
					return;
				}
			}
		}

		void user_manager::go_away_user_internal(const std::string& user_id, const std::string& go_away_reason)
		{
			hl::mutex::scoped_lock lock(_mutex);

			auto it = _login_users.find(user_id);
			if (it == _login_users.end())
				return;

			for (const auto &it2 : it->second)
			{
				login::insert_fail_sessions(login::fail_sessions_info(it2->sesseion_id, *it2, go_away_reason));
				hl::expiration::destroy(login::get_scope(), it2->sesseion_id, go_away_reason);
			}

			_login_users.erase(it);
		}

		void user_manager::go_away_ip_internal(const std::string& user_id, const std::string& ip, const std::string& go_away_reason)
		{
			hl::mutex::scoped_lock lock(_mutex);

			auto it = _login_users.find(user_id);
			if (it == _login_users.end())
				return;

			for (const auto &it2 : it->second)
			{
				if (it2->peer_ip == ip)
				{
					login::insert_fail_sessions(login::fail_sessions_info(it2->sesseion_id, *it2, go_away_reason));
					hl::expiration::destroy(login::get_scope(), it2->sesseion_id, go_away_reason);
				}
			}

			_login_users.erase(it);
		}

		void user_manager::set_user_info_internal(const std::map<std::string, info>& cfg)
		{
			hl::mutex::scoped_lock lock(_mutex);

			for (const auto& i : cfg)
			{
				auto it = _login_users.find(i.first);
				if (it == _login_users.end())
					continue;

				for (const auto& it2 : it->second)
					hl::expiration::up_expired_time(web::login::get_scope(), it2->sesseion_id, i.second.session_time);
			}

			for (const auto& it3 : cfg)
			{
				_user_info_cfg[it3.first] = it3.second;
			}
		
		}

		size_t user_manager::get_user_info_internal(const std::string& user_id)
		{
			hl::mutex::scoped_lock lock(_mutex);

			auto it = _user_info_cfg.find(user_id);
			if (it == _user_info_cfg.end())
			{
				printf("[%s]<line:%d> get session time fail, use defaul time 5 minute\n", "user_manager", __LINE__);
				return 5 * 60;
			}

			return it->second.session_time;
		}

		void user_manager::go_away_all_web_session_internal(const std::string& go_away_reason)
		{
			hl::mutex::scoped_lock lock(_mutex);
			for (auto it : _login_users)
			{
				for (auto it2 = it.second.begin(); it2 != it.second.end(); )
				{
					if ((*it2)->web_login)
					{
						login::insert_fail_sessions(login::fail_sessions_info((*it2)->sesseion_id, **it2, go_away_reason));
						hl::expiration::destroy(login::get_scope(), (*it2)->sesseion_id, go_away_reason);
						it2 = it.second.erase(it2);
					}
					else
						++it2;
				}
			}
		}


		void user_manager::set_user_info(const std::map<std::string, info>& cfg)
		{
			HL_CALL_STACK_FRAME_LINE();
			instance().set_user_info_internal(cfg);
		}

		size_t user_manager::get_user_info(const std::string& user_id)
		{
			HL_CALL_STACK_FRAME_LINE();
			return instance().get_user_info_internal(user_id);
		}

		bool user_manager::new_login(const boost::shared_ptr<login::user_info>& user_info)
		{
			HL_CALL_STACK_FRAME_LINE();
			return instance().new_login_internal(user_info);
		}

		void user_manager::go_away_session(const boost::shared_ptr<login::user_info>& user_info, const std::string& go_away_reason)
		{
			HL_CALL_STACK_FRAME_LINE();
			instance().go_away_session_internal(user_info, go_away_reason);
		}

		void user_manager::go_away_user(const std::string& user_id, const std::string& go_away_reason)
		{
			HL_CALL_STACK_FRAME_LINE();
			instance().go_away_user_internal(user_id, go_away_reason);
		}

		void user_manager::go_away_ip(const std::string& user_id, const std::string& ip, const std::string& go_away_reason)
		{
			HL_CALL_STACK_FRAME_LINE();
			instance().go_away_ip_internal(user_id, ip, go_away_reason);
		}

		void user_manager::go_away_all_web_session(const std::string& go_away_reason)
		{
			HL_CALL_STACK_FRAME_LINE();
			instance().go_away_all_web_session_internal(go_away_reason);
		}
}

