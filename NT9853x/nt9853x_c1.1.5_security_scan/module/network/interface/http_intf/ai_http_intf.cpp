#include "ai_http_intf.h"
#include <string.h>
#include "rs_securec.h"

#if defined(_SUPPORT_INT_V3_)

namespace web
{
    http_ai &http_ai::instance()
    {
        static http_ai s_http_ai;
        return s_http_ai;
    }

    void http_ai::register_api(const register_api_param &param)
    {
        hl::http::server::register_request_handler(param.prefix, HL_STRAND_BIND(&http_ai::start_register_api, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), param.is_internal, param.max_body_size, param.is_exact, param.is_auth);
    }

    
    void http_ai::destroyTokenCb()
    {
        m_tokenValid = false;
        rs_memset_s(m_token, sizeof(m_token), 0, sizeof(m_token));
    }

    void http_ai::reply(const server::connection_ptr &conn, std::string &strJson, hl::http::reply::status_code_enum statusCode)
    {
        conn->rep->set_content(strJson.c_str(), strJson.size());
        conn->rep->set_code(statusCode);
        conn->rep->set_content_type("application/json");
        conn->write_reply();
    }

    void http_ai::close(const server::connection_ptr &conn, const std::string &session_id, const std::string &token)
    {
        std::map<std::string, MsgCloseCbFunc_t>::iterator iter;
        iter = m_mNewdataLinkCloseFunRegist.find(conn->req.path());

        if (iter != m_mNewdataLinkCloseFunRegist.end())
            iter->second(session_id, token);

        if (m_tokenValid)
        {
            
            std::string strJson = "{\"version\":\"1.0\",\"error_code\":\"Ai_failed\"}";

            conn->rep->set_content(strJson.c_str(), strJson.size());
            conn->rep->set_code(conn->rep->internal_server_error);
            conn->rep->set_content_type("application/json");
            conn->write_reply();
        }
    }

    void http_ai::done(bool ok, const server::connection_ptr &conn, const server::message_type &body)
    {
        conn->done(false);
    }

    void http_ai::start_register_api(bool ok, const server::connection_ptr &conn, const server::message_type &body)
    {
        if (!ok)
            return;

        if (conn->req.method() != "POST")
        {
            hl::http::build_error_code::method_not_allowed_405(conn->rep, "POST");
            conn->write_reply(HL_STRAND_BIND(&http_ai::done, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
            return;
        }

        std::string user_id;     
        std::string session_id = __detail::pares_session(conn->req.get_header_value("cookie"), pares_host_for_port(conn->req.host(), conn->is_ssl()));
        auto port = web::pares_host_for_port(conn->req.host(), conn->is_ssl());
        std::string token = conn->req.get_header_value("x-csrftoken");

        if (conn->req.get_header_value("cookie").empty())
        {
            hl::http::build_error_code::bad_request_400(conn->rep, "no_login");
            conn->write_reply(HL_STRAND_BIND(&http_ai::done, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
            return;
        }

        if (!__detail::session_token_auth(conn->req.get_header_value("cookie"), token, user_id, conn->remote_ip(), true, port))
        {
            boost::shared_ptr<void> last_uinfo = web::__detail::session_auth(conn->req.get_header_value("cookie"), conn->remote_ip(), port);

            if (last_uinfo)
            {
                hl::http::build_error_code::bad_request_400(conn->rep, "one_IE");
                conn->write_reply(HL_STRAND_BIND(&http_ai::done, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
                return;
            }
        }

        login::fail_sessions_info fail_sid_info;
        if (login::is_fail_session(session_id, fail_sid_info))
        {
            hl::http::build_error_code::bad_request_400(conn->rep, fail_sid_info.reason);
            conn->write_reply(HL_STRAND_BIND(&http_ai::done, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
            return;
        }

        if (!__detail::session_token_auth(conn->req.get_header_value("cookie"), token, user_id, conn->remote_ip(), true, port))
        {
            hl::http::build_error_code::bad_request_400(conn->rep, "expired");
            conn->write_reply(HL_STRAND_BIND(&http_ai::done, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
            return;
        }

        conn->set_timeout(60);
        conn->set_data_callback(HL_STRAND_BIND(&http_ai::data_callback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, user_id, session_id, token, true));
        conn->auth_result(true);
    }

    void http_ai::data_callback(bool ok, const server::connection_ptr &conn, const server::message_type &body, const std::string &user_id, const std::string &session_id, const std::string &token, bool is_auth)
    {
        if (!ok)
        {
            return;
        }

        hl::json::document doc;

        if (!body->size())
        {
            std::string strJson = "{\"version\":\"1.0\",\"error_code\":\"param_error\"}";
            reply(conn, strJson, conn->rep->bad_request);
            return;
        }

        if (doc.Parse((char *)body->data(), body->size()).HasParseError())
        {
            std::string strJson = "{\"version\":\"1.0\",\"error_code\":\"param_error\"}";
            reply(conn, strJson, conn->rep->bad_request);
            return;
        }

        if (doc.HasMember("data"))
        {
            const hl::json::Value &dt = doc["data"];
            if (!dt.IsObject())
            {
                std::string strJson = "{\"version\":\"1.0\",\"error_code\":\"jsonformat_error\"}";
                reply(conn, strJson, conn->rep->bad_request);
                return;
            }

            std::map<std::string, MsgHandlerCbFunc_t>::iterator iter;
            iter = m_mNewdataLinkRegist.find(conn->req.path());
            if (iter != m_mNewdataLinkRegist.end())
            {
                iter->second(conn, dt, session_id, user_id, token);
                return;
            }
        }
        else
        {
            std::string strJson = "{\"version\":\"1.0\",\"error_code\":\"jsonformat_error\"}";
            reply(conn, strJson, conn->rep->bad_request);
            return;
        }
    }

    bool http_ai::LinkWriteNotify(const hl::http::server::connection_ptr &conn, const hl::json::Value &jv)
    {
        hl::json::document doc;
        doc.AddMember("data", hl::json::Value(jv, doc.GetAllocator()).Move(), doc.GetAllocator());
        hl::json::string str(doc);
        std::string srtmpVal(str.data());

        reply(conn, srtmpVal, conn->rep->ok);
        return true;
    }

    void http_ai::RegisterDataLink(const char *msgtype, MsgHandlerCbFunc_t &aicb, int maxSize)
    {
        if (NULL == msgtype)
            return;

        std::pair<std::map<std::string, MsgHandlerCbFunc_t>::iterator, bool> iter;
        iter = m_mNewdataLinkRegist.insert(std::pair<std::string, MsgHandlerCbFunc_t>(msgtype, aicb));

        std::cout << iter.second << std::endl;
        if (true != iter.second)
            return;

        web::register_api_param param(msgtype, false, maxSize, true, true);
        register_api(param);
    }

    void http_ai::RegisterDataLinkClose(const char *msgtype, MsgCloseCbFunc_t &aicb)
    {
        if (NULL == msgtype)
            return;

        std::pair<std::map<std::string, MsgCloseCbFunc_t>::iterator, bool> iter;
        iter = m_mNewdataLinkCloseFunRegist.insert(std::pair<std::string, MsgCloseCbFunc_t>(msgtype, aicb));

        std::cout << iter.second << std::endl;
    }

}
#endif
