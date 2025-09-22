#include "httpapi_upgrade.h"
#include "mainthread.h"
#include "usermanage.h"
#include "NewEventAlarm.h"
#include "api_heartbeat.h"

namespace web
{
    MainThread *m_pMainthread = MainThread::Instance();

    http_upgrade &http_upgrade::instance()
    {
        static http_upgrade s_http_upgrade;
        return s_http_upgrade;
    }

    void http_upgrade::register_api()
    {
        hl::http::server::register_request_handler("/API/Maintenance/SystemUpgrade/Upgrade",
                                                   HL_STRAND_BIND(&http_upgrade::on_register_api, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), false, -1, false, true);
        hl::http::server::register_request_handler("/API/Maintenance/OnvifUpgrade/Upgrade",
                                                   HL_STRAND_BIND(&http_upgrade::on_register_api_onvif, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), false, -1, false, true);
#ifdef _SUPPORT_COMPONENT_UPGRADE_
        hl::http::server::register_request_handler("/API/Maintenance/SystemUpgrade/ComponentUpgrade",
                                                   HL_STRAND_BIND(&http_upgrade::on_register_api_component, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), false, -1, false, true);
#endif
    }

    void http_upgrade::close(const server::connection_ptr &conn)
    {
		CDEBUG(DBG_COLOR_RED,"upgrade close!!!");
        stop(conn, false);
    }

    void http_upgrade::close_onvif(const server::connection_ptr &conn)
    {
        stop_onvif(conn, false);
    }

    int http_upgrade::getUpgradeFileSize()
    {
        return _file_size;
    }

    void http_upgrade::on_data_callback_internal(bool ok, const server::connection_ptr &conn, const server::message_type &body, const std::string &user_id, const std::string &session_id, const std::string &token)
    {
        size_t tfree = 0;
        std::string strjson;

        if (_dead)
            return;

        if (!ok)
        {
            DEBUG("");
            conn->done(false);
            return;
        }

        if (0 == _file_size && NULL == m_pBuf)
        {
            DEBUG("upgrade receive data begin!");
            std::string error_code;
            std::string upgradeToken = conn->req.get_header_value("x-upgrade-token");
            _file_size = conn->req.content_length();
            m_pBuf = (char *)app_interface::upgrade::begin(upgradeToken, _file_size, _user_id,
                                                           conn->remote_ip(), error_code);
            if (NULL == m_pBuf)
            {
                DEBUG("app_interface::upgrade::begin called failed: m_pbuf is NULL!\r\n");
                conn->rep->set_content(error_code.data(), error_code.size());
                conn->rep->set_code(conn->rep->bad_request);
                conn->rep->set_content_type("application/json");
                conn->write_reply(NULL, true);
                return;
            }

            conn->set_close_notify(HL_STRAND_BIND(&http_upgrade::close, this, std::placeholders::_1));
        }

        if (body->size() != 0)
        {
			TimerPool::resetTimer(m_timer);
            tfree = _file_size - m_pos;
            tfree = tfree > 0 ? tfree : 0;
			size_t mpBufsize = m_pos + body->size();
			if(mpBufsize <= _file_size)
			{
				rs_memcpy_s(m_pBuf + m_pos, body->size(), body->data(), body->size());
			}
            m_pos += body->size();
        }

        if (m_pos == _file_size) 
        {
            DEBUG("download ok, start to upgrade!\n");
			TimerPool::killTimer(m_timer);
			m_timer = 0;

            // upgrade ok
#if 0
			strjson = "{\"version\":\"1.0\"}";
			conn->rep->set_code(conn->rep->ok);			
			conn->rep->set_content(strjson.c_str(), strjson.size());
			//conn->write_reply(NULL, true);
#endif

            // start upgrade
            stop(conn, true);
            return;
        }
        else if (m_pos > _file_size)
        {
			CDEBUG(DBG_COLOR_RED,"m_pos > _file_size!\n");
            stop(conn, false);
            return;
        }

        conn->read();
    }

    void http_upgrade::on_data_callback_internal_onvif(bool ok, const server::connection_ptr &conn, const server::message_type &body, const std::string &user_id, const std::string &session_id, const std::string &token)
    {
        size_t tfree = 0;
        std::string strjson;

        if (_dead)
            return;

        if (!ok)
        {
            DEBUG("");
            conn->done(false);
            return;
        }

        if (0 == _file_size && NULL == m_pBuf)
        {
            DEBUG("upgrade receive data begin!");
            std::string error_code;
            std::string upgradeToken = conn->req.get_header_value("x-upgrade-token");
            _file_size = conn->req.content_length();
            m_pBuf = (char *)app_interface::upgrade::begin_onvif(upgradeToken, _file_size, _user_id,
                                                                 conn->remote_ip(), error_code);
            if (NULL == m_pBuf)
            {
                DEBUG("app_interface::upgrade::begin called failed: m_pbuf is NULL!\r\n");
                conn->rep->set_content(error_code.data(), error_code.size());
                conn->rep->set_code(conn->rep->bad_request);
                conn->rep->set_content_type("application/json");
                conn->write_reply(NULL, true);
                return;
            }

            conn->set_close_notify(HL_STRAND_BIND(&http_upgrade::close_onvif, this, std::placeholders::_1));
        }

        if (body->size() != 0)
        {
            tfree = _file_size - m_pos;
            tfree = tfree > 0 ? tfree : 0;
            memcpy_s(m_pBuf + m_pos, tfree, body->data(), body->size());
            m_pos += body->size();
        }

        if (m_pos == _file_size) 
        {
            DEBUG("download ok, start to upgrade!\n");

            // upgrade ok
#if 0
			strjson = "{\"version\":\"1.0\"}";
			conn->rep->set_code(conn->rep->ok); 		
			conn->rep->set_content(strjson.c_str(), strjson.size());
			//conn->write_reply(NULL, true);
#endif

            // start upgrade
            stop_onvif(conn, true);
            return;
        }
        else if (m_pos > _file_size)
        {
            stop_onvif(conn, false);
            return;
        }

        conn->read();
    }

    void http_upgrade::on_data_callback(bool ok, const server::connection_ptr &conn, const server::message_type &body, const std::string &user_id, const std::string &session_id, const std::string &token)
    {
        post(std::bind(&http_upgrade::on_data_callback_internal, this, ok, conn, body, user_id, session_id, token));
    }

    void http_upgrade::on_data_callback_onvif(bool ok, const server::connection_ptr &conn, const server::message_type &body, const std::string &user_id, const std::string &session_id, const std::string &token)
    {
        post(std::bind(&http_upgrade::on_data_callback_internal_onvif, this, ok, conn, body, user_id, session_id, token));
    }

    void http_upgrade::done(bool ok, const server::connection_ptr &conn, const server::message_type &body)
    {
        post(std::bind(&http_upgrade::done_internal, this, ok, conn, body));
    }

    void http_upgrade::done_internal(bool ok, const server::connection_ptr &conn, const server::message_type &body)
    {
        conn->done(false);
    }

    void http_upgrade::sendResponse(const std::string &body, bool ok)
    {
        DEBUG("sendResponse: %s,%s", body.c_str(), ok ? "true" : "false");

        if (NULL == _conn.get())
        {
            DEBUG("_conn not set: get() is NULL!!!");
            return;
        }

        _conn->rep->set_code(_conn->rep->ok);
        if (!ok)
        {
            _conn->rep->set_code(_conn->rep->bad_request);
        }

        if (body.size())
        {
            _conn->rep->set_content(body.data(), body.size());
            _conn->rep->set_content_type("application/json");
        }

        _conn->write_reply(NULL, true);
    }

    void http_upgrade::sendResponse_415(const std::string &body, bool ok)
    {
        DEBUG("sendResponse: %s,%s", body.c_str(), ok ? "true" : "false");

        if (NULL == _conn.get())
        {
            DEBUG("_conn not set: get() is NULL!!!");
            return;
        }

        _conn->rep->set_code(_conn->rep->ok);
        if (!ok)
        {
            //_conn->rep->set_code(_conn->rep->bad_request);
            _conn->rep->set_code(_conn->rep->unsupported_media_type);
        }

        if (body.size())
        {
            _conn->rep->set_content(body.data(), body.size());
            _conn->rep->set_content_type("application/json");
        }

        _conn->write_reply(NULL, true);

        sleep(1);
        
        ALARM_INFO_S stAlarmInfo;
        rs_memset_s(&stAlarmInfo, sizeof(stAlarmInfo), 0, sizeof(ALARM_INFO_S));
        stAlarmInfo.AlarmType = DEVSTATUS_REPORT_E;
        stAlarmInfo.RebootResCode = REBOOT_CODE_UPGRADE;
		newEventManage::instance().WriteAlarmIntoList(stAlarmInfo);
    }

    void http_upgrade::stop(const server::connection_ptr &conn, bool ok)
    {
        if (_dead)
            return;

        _dead = true;

        DEBUG("upgrade end(%s)\r\n", ok ? "true" : "false");
        std::string error_code;
        if (ok)
        {
            app_interface::upgrade::end(m_pBuf, _user_id, conn->remote_ip(), error_code);
            if (error_code.size() > 0)
            {
                DEBUG("upgrading failure, %s", error_code.c_str());
            }
        }
        else
        {
            error_code = "{\"version\":\"1.0\",\"error_code\":\"file_error\"}";
        }

        if (error_code.size())
        {
            sendResponse(error_code, false);
        }

        _conn.reset();

		auto port = web::pares_host_for_port(conn->req.host(), conn->is_ssl());
		std::string session_id = __detail::pares_session(conn->req.get_header_value("cookie"), port);
        api_heartbeat::instance().setTickLimit(session_id, 60);

        if (!ok)
        {
            sleep(1);
            m_pMainthread->RebootSystem(REBOOT_CODE_UPGRADE); 
        }
    }

    void http_upgrade::stop_onvif(const server::connection_ptr &conn, bool ok)
    {
        if (_dead)
            return;

        _dead = true;

        DEBUG("upgrade end(%s)\r\n", ok ? "true" : "false");
        std::string error_code;
        if (ok)
        {
            app_interface::upgrade::end_onvif(m_pBuf, _user_id, conn->remote_ip(), error_code);
            if (error_code.size() > 0)
            {
                DEBUG("upgrading failure, %s", error_code.c_str());
            }
        }
        else
        {
            error_code = "{\"version\":\"1.0\",\"error_code\":\"file_error\"}";
        }

        if (error_code.size())
        {
            sendResponse(error_code, false);
        }

        _conn.reset();

        if (!ok)
        {
            sleep(1);
            m_pMainthread->RebootSystem(REBOOT_CODE_UPGRADE); 
        }
    }

    void http_upgrade::on_register_api_internal(bool ok, const server::connection_ptr &conn, const server::message_type &body)
    {
        DEBUG("accept a system upgrade request!");

        if (!ok)
        {
            conn->done(false);
            return;
        }

        if (conn->req.method() != "POST")
        {
            hl::http::build_error_code::method_not_allowed_405(conn->rep, "POST");
            conn->write_reply(HL_STRAND_BIND(&http_upgrade::done, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
            return;
        }

        std::string session_id = __detail::pares_session(conn->req.get_header_value("cookie"), pares_host_for_port(conn->req.host(), conn->is_ssl()));
        auto port = web::pares_host_for_port(conn->req.host(), conn->is_ssl());
        std::string token = conn->req.get_header_value("x-csrftoken");
        // if (route->first.is_auth)
        {
            login::fail_sessions_info fail_sid_info;
            if (login::is_fail_session(session_id, fail_sid_info))
            {
                hl::http::build_error_code::bad_request_400(conn->rep, fail_sid_info.reason);
                conn->write_reply(HL_STRAND_BIND(&http_upgrade::done, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
                return;
            }

            if (!__detail::session_token_auth(conn->req.get_header_value("cookie"), token, _user_id, conn->remote_ip(), true, port))
            {
                hl::http::build_error_code::bad_request_400(conn->rep, "no_login");
                conn->write_reply(HL_STRAND_BIND(&http_upgrade::done, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
                return;
            }
        }

		if (m_timer == 0)
        	m_timer = TimerPool::singleShot(180000, std::bind(&http_upgrade::close, this, conn));

        conn->set_timeout(60);
        conn->set_data_callback(HL_STRAND_BIND(&http_upgrade::on_data_callback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, _user_id, session_id, token));
        conn->auth_result(true);
		api_heartbeat::instance().setTickLimit(session_id, 180);

        _conn = conn;
    }

    void http_upgrade::on_register_api_internal_onvif(bool ok, const server::connection_ptr &conn, const server::message_type &body)
    {
        DEBUG("accept a onvif upgrade request!");

        if (!ok)
        {
            conn->done(false);
            return;
        }

        std::string session_id = __detail::pares_session(conn->req.get_header_value("cookie"), pares_host_for_port(conn->req.host(), conn->is_ssl()));
        std::string token = conn->req.get_header_value("x-csrftoken");

        conn->set_timeout(60);
        conn->set_data_callback(HL_STRAND_BIND(&http_upgrade::on_data_callback_onvif, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, _user_id, session_id, token));
        conn->auth_result(true);

        _conn = conn;
    }

    void http_upgrade::on_register_api(bool ok, const server::connection_ptr &conn, const server::message_type &body)
    {
        post(std::bind(&http_upgrade::on_register_api_internal, this, ok, conn, body));
    }

    void http_upgrade::on_register_api_onvif(bool ok, const server::connection_ptr &conn, const server::message_type &body)
    {
        post(std::bind(&http_upgrade::on_register_api_internal_onvif, this, ok, conn, body));
    }

#ifdef _SUPPORT_COMPONENT_UPGRADE_

    void http_upgrade::close_component(const server::connection_ptr &conn)
    {
        stop_component(conn, false);
    }

    void http_upgrade::on_data_callback_internal_component(bool ok, const server::connection_ptr &conn, const server::message_type &body, const std::string &user_id, const std::string &session_id, const std::string &token)
    {
        size_t tfree = 0;
        std::string strjson;

        if (_dead)
            return;

        if (!ok)
        {
            DEBUG("");
            conn->done(false);
            return;
        }

        if (0 == _file_size && NULL == m_pBuf)
        {
            DEBUG("upgrade receive data begin!");
            std::string error_code;
            std::string upgradeToken = conn->req.get_header_value("x-upgrade-token");
            _file_size = conn->req.content_length();
            m_pBuf = (char *)app_interface::upgrade::begin_component(upgradeToken, _file_size, _user_id,
                                                                     conn->remote_ip(), error_code);
            if (NULL == m_pBuf)
            {
                DEBUG("app_interface::upgrade::begin called failed: m_pbuf is NULL!\r\n");
                conn->rep->set_content(error_code.data(), error_code.size());
                conn->rep->set_code(conn->rep->bad_request);
                conn->rep->set_content_type("application/json");
                conn->write_reply(NULL, true);
                return;
            }

            conn->set_close_notify(HL_STRAND_BIND(&http_upgrade::close_component, this, std::placeholders::_1));
        }

        if (body->size() != 0)
        {
            tfree = _file_size - m_pos;
            tfree = tfree > 0 ? tfree : 0;
            rs_memcpy_s(m_pBuf + m_pos, body->size(), body->data(), body->size());
            m_pos += body->size();
        }

        if (m_pos == _file_size) 
        {
            DEBUG("download ok, start to upgrade!\n");
            // start upgrade
            stop_component(conn, true);
            return;
        }
        else if (m_pos > _file_size)
        {
            stop_component(conn, false);
            return;
        }

        conn->read();
    }

    void http_upgrade::on_data_callback_component(bool ok, const server::connection_ptr &conn, const server::message_type &body, const std::string &user_id, const std::string &session_id, const std::string &token)
    {
        post(std::bind(&http_upgrade::on_data_callback_internal_component, this, ok, conn, body, user_id, session_id, token));
    }

    void http_upgrade::stop_component(const server::connection_ptr &conn, bool ok)
    {
        if (_dead)
            return;

        _dead = true;

        DEBUG("upgrade end(%s)\r\n", ok ? "true" : "false");
        std::string error_code;
        if (ok)
        {
            app_interface::upgrade::end_component(m_pBuf, _user_id, conn->remote_ip(), error_code);
            if (error_code.size() > 0)
            {
                DEBUG("upgrading failure, %s", error_code.c_str());
            }
        }
        else
        {
            error_code = "{\"version\":\"1.0\",\"error_code\":\"file_error\"}";
        }

        if (error_code.size())
        {
            sendResponse(error_code, false);
        }

        _conn.reset();

        if (!ok)
        {
            sleep(1);
            m_pMainthread->RebootSystem(REBOOT_CODE_UPGRADE); 
        }
    }

    void http_upgrade::on_register_api_internal_component(bool ok, const server::connection_ptr &conn, const server::message_type &body)
    {
        DEBUG("accept a system upgrade request!");

        if (!ok)
        {
            conn->done(false);
            return;
        }

        if (conn->req.method() != "POST")
        {
            hl::http::build_error_code::method_not_allowed_405(conn->rep, "POST");
            conn->write_reply(HL_STRAND_BIND(&http_upgrade::done, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
            return;
        }

        std::string session_id = __detail::pares_session(conn->req.get_header_value("cookie"), pares_host_for_port(conn->req.host(), conn->is_ssl()));
        auto port = web::pares_host_for_port(conn->req.host(), conn->is_ssl());
        std::string token = conn->req.get_header_value("x-csrftoken");

        login::fail_sessions_info fail_sid_info;
        if (login::is_fail_session(session_id, fail_sid_info))
        {
            hl::http::build_error_code::bad_request_400(conn->rep, fail_sid_info.reason);
            conn->write_reply(HL_STRAND_BIND(&http_upgrade::done, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
            return;
        }

        if (!__detail::session_token_auth(conn->req.get_header_value("cookie"), token, _user_id, conn->remote_ip(), true, port))
        {
            hl::http::build_error_code::bad_request_400(conn->rep, "no_login");
            conn->write_reply(HL_STRAND_BIND(&http_upgrade::done, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
            return;
        }

        conn->set_timeout(60);
        conn->set_data_callback(HL_STRAND_BIND(&http_upgrade::on_data_callback_component, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, _user_id, session_id, token));
        conn->auth_result(true);

        _conn = conn;
    }

    void http_upgrade::on_register_api_component(bool ok, const server::connection_ptr &conn, const server::message_type &body)
    {
        post(std::bind(&http_upgrade::on_register_api_internal_component, this, ok, conn, body));
    }
#endif
}
