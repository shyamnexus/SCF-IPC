//#include <web/login/login.h>
#include <web/pass_through/pass_through.h>
#include <web/common/api_param.h>
#include <hl/expiration.h>
#include <map>

#include "httpapi_session.h"



class api_heartbeat : public hl::strand::cpu
{
    void handle(const boost::shared_ptr<web::api_req_info>& info, const web::reply_handle_type& reply)
	{
        std::string sessionId = info->session_id;
        bool keep_alive = false;
        std::string user_name = info->user;
        hl::json::document d;

        if (info->body.size())
        {
            if(d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                boost::shared_ptr<hl::http::reply> rep = boost::make_shared<hl::http::reply>();
                rep->set_code((hl::http::reply::status_code_enum)400);
                std::string strJson = "{\"result\":\"failed\",\"error_code\":\"param_error\"}";
                rep->set_content(strJson.data(), strJson.size());
                std::string str = "application/json";
                rep->set_header("Content-Type", str);
                reply(rep);
                CDEBUG(DBG_COLOR_RED, "[%s] %s", sessionId.c_str(), strJson.c_str());
                return;
            }
            else
            {
                if (d.IsObject()) {
                    BOOST_AUTO(obj, d.FindMember("data"));
                    if (obj != d.MemberEnd() && obj->value.IsObject())
                    {
                        const hl::json::Value &v = d["data"];
                        if(v.HasMember("keep_alive") && v["keep_alive"].IsBool() && v["keep_alive"].GetBool())
                        {
                            hl::expiration::flush_expired(web::login::get_scope(), sessionId);
                            keep_alive = true;
                        }
                    }
                }
            }
        }

        boost::shared_ptr<hl::http::reply> rep = boost::make_shared<hl::http::reply>();
        rep->set_code((hl::http::reply::status_code_enum)200);
        std::string strJson = "{\"result\":\"success\"}";
        rep->set_content(strJson.data(), strJson.size());
        std::string str = "application/json";
        rep->set_header("Content-Type", str);
        reply(rep);

        hl::mutex::scoped_lock lock(_mutex);
        std::map<std::string, heart_beat_s>::iterator iter;
        iter = _users_heartbeat.find(sessionId);
        if(iter != _users_heartbeat.end())
        {
            heart_beat_s &hbs = iter->second;
            hbs.cur_tick = 0;
            hbs.tick_limit = keep_alive ? 210 : hbs.tick_limit;
        }
	}

	void start_timer()
	{
		_timer.expires_after(boost::asio::chrono::seconds(1));
		_timer.async_wait(HL_STRAND_BIND(&api_heartbeat::on_timer, this));
	}

	void on_timer()
	{
		hl::mutex::scoped_lock lock(_mutex);
        std::map<std::string, heart_beat_s>::iterator iter = _users_heartbeat.begin();
        for(; iter != _users_heartbeat.end(); )
		{
            heart_beat_s &hbs = iter->second;
            hbs.cur_tick++;

            if(hbs.cur_tick > hbs.tick_limit)
            {
                boost::shared_ptr<web::login::user_info> spInfo = boost::make_shared<web::login::user_info>();
                spInfo->sesseion_id = iter->first;
                spInfo->user_id = hbs.user_id;
				ApiSessionManage::instanc()->removeSidSubscribeApiInfo(spInfo->sesseion_id);
                web::user_manager::go_away_session(spInfo, "no_heartbeat");
                CDEBUG(DBG_COLOR_RED, "[%s] go away session, id = %s, no_heartbeat", spInfo->sesseion_id.c_str(), spInfo->user_id.c_str());
				iter = _users_heartbeat.erase(iter);
				break;
            }

			
            if(hbs.flush_session_flag && hbs.tick_limit == 210) 
            {
                std::map<std::string, web::user_manager::info> userCfg;
                userCfg.insert(std::pair<std::string, web::user_manager::info>(hbs.user_id, web::user_manager::info(hbs.user_id, 5*60, 0)));
                web::user_manager::set_user_info(userCfg);
                hbs.flush_session_flag = false;
            }
			iter++;
		}
		start_timer();
	}

public:
	bool _is_start;
	boost::asio::steady_timer _timer;
	hl::mutex _mutex;
    struct heart_beat_s{
          unsigned int cur_tick;
          unsigned int tick_limit;
          std::string user_id;
          bool flush_session_flag;
    };
    std::map<std::string, heart_beat_s> _users_heartbeat;

    api_heartbeat() : _is_start(false), _timer(get_strand())
	{
	}

    void register_()
    {
        hl::mutex::scoped_lock lock(_mutex);

        web::register_api_param param_heartB("/API/Login/Heartbeat", false, 1024, true, true, false);
        web::register_api(param_heartB, HL_STRAND_BIND(&api_heartbeat::handle, this, std::placeholders::_1, std::placeholders::_2));
    }

    void login(const std::string& session_id, const string& user_id)
	{
		hl::mutex::scoped_lock lock(_mutex);

		if (!_is_start)
		{
			_is_start = true;
			start_timer();
		}
        
        heart_beat_s hbs;
        hbs.cur_tick = 0;
        hbs.tick_limit = 60;
        hbs.user_id = user_id;
        hbs.flush_session_flag = true;
        _users_heartbeat.emplace(session_id, hbs);
	}

    void logout(const std::string& session_id)
	{
		hl::mutex::scoped_lock lock(_mutex);
		_users_heartbeat.erase(session_id); 
 	}

	void setTickLimit(const std::string& session_id, int limit)
	{
		hl::mutex::scoped_lock lock(_mutex);
		auto it = _users_heartbeat.find(session_id);
		if (it != _users_heartbeat.end())
		{
			heart_beat_s &hbs = it->second;
			hbs.tick_limit = limit;
		}
	}

	static api_heartbeat& instance()
	{
		static api_heartbeat O_o;
		return O_o;
	}
};

