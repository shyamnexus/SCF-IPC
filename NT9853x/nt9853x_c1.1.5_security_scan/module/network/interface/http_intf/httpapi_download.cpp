#include "httpapi_download.h"
#include "mainthread.h"
#include "cmder.h"
#include "systimemanage.h"
#include "hddmanage.h"
#include <dirent.h>

#define EXPORT_LOG_FILE_TAG         "RsExportLogTag"  
#define IPC_LOG_DIR					"ipc_log"  
struct UploadFileInfo_S
{
    char s8Tag[32];                 
    char s8FileName[128];           
    unsigned long long u64FileSize; 
};

namespace web
{
    http_download& http_download::instance()
    {
        static http_download s_http_download;
        return s_http_download;
    }

	http_download::http_download()
	{
		m_desTokenTid = 0;
		m_tokenValid = false;
		m_getTokenFinished = false;
		m_authedWithAdmin = false;
		m_filesize = 0;
		m_File = NULL;
		m_isDownloading = false;

		rs_memset_s(m_token, sizeof(m_token), 0, sizeof(m_token));
		rs_memset_s(m_databuf, sizeof(m_databuf), 0, sizeof(m_databuf));
	}
	
    void http_download::register_api(const register_api_param& param, const register_api_handle_type& handle)
    {
        if (_routes[param])
        {
        	DEBUG("%s had register",param.prefix.c_str());
            return;
        }

        _routes[param] = handle;
        hl::http::server::register_request_handler(param.prefix, HL_STRAND_BIND(&http_download::on_register_api, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), param.is_internal, param.max_body_size, param.is_exact, param.is_auth);
    }

    void http_download::notifyDestroyToken(int userid)
    {
        if(userid == 0)
        {
        	DEBUG("notifyDestroyToken");
            destroyTokenCb();
        }
    }
	
    void http_download::destroyTokenCb()
    {
        if(m_isDownloading)
        {
            char cmd[128] = {0};
            #if defined(__PLATFORM_NT9856X__)
            Cmder::system("ps | grep tar | grep -v grep | awk '{print $1}' | xargs kill");
            #else
            Cmder::system("ps -ef | grep tar | grep -v grep | awk '{print $1}' | xargs kill");
            #endif
			rs_sprintf_s(cmd, sizeof(cmd), "rm %s/%s/*.tar.*", EXTEND_MOUNT_DIR, IPC_LOG_DIR);
            Cmder::system(cmd);
            m_isDownloading = false;
        }

        if(m_File)
        {
            fclose(m_File);
            m_File = NULL;
        }
        m_tokenValid = false;
		rs_memset_s(m_token, sizeof(m_token), 0, sizeof(m_token));
        m_getTokenFinished = false;
        m_userid.clear();
    }

    void http_download::reply_error(const server::connection_ptr& conn, std::string& strJson, hl::http::reply::status_code_enum statusCode)
    {
        conn->rep->set_header("Cache-Control", "no-store");
        conn->rep->set_content(strJson.c_str(), strJson.size());
        conn->rep->set_code(statusCode);
        conn->rep->set_content_type("application/json");
        conn->write_reply(NULL, true);
    }

    void http_download::go(bool ok, const server::connection_ptr& conn, const server::message_type &body)
    {
        int len = 0;
        if(m_File)
            len = fread(m_databuf, 1, sizeof(m_databuf), m_File);
        if(len <= 0) 
        {
            conn->done(false);
            destroyTokenCb();
            return;
        }
        m_filesize -= len;
        conn->write(m_databuf, len, HL_STRAND_BIND(&http_download::go, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), !m_filesize);
    }

    void http_download::downloadClose(const server::connection_ptr& conn)
    {
        if (m_tokenValid)
        {
            std::string strJson = "{\"version\":\"1.0\",\"error_code\":\"download_failed\"}";
            conn->rep->set_header("Cache-Control", "no-store");
            conn->rep->set_content(strJson.c_str(), strJson.size());
            conn->rep->set_code(conn->rep->internal_server_error);
            conn->rep->set_content_type("application/json");
            conn->write_reply(NULL, true);
        }
        destroyTokenCb();
        DEBUG("downloadClose!");
    }

    void http_download::tokenClose(const server::connection_ptr &conn)
    {
        if(m_getTokenFinished)
            return;

        if (m_tokenValid)
        {
            TimerPool::killTimer(m_desTokenTid);
            std::string strJson = "{\"version\":\"1.0\",\"error_code\":\"token_generation_failed\"}";
            conn->rep->set_header("Cache-Control", "no-store");
            conn->rep->set_content(strJson.c_str(), strJson.size());
            conn->rep->set_code(conn->rep->internal_server_error);
            conn->rep->set_content_type("application/json");
            conn->write_reply(NULL, true);
        }
        destroyTokenCb();
		DEBUG("tokenClose!");
    }

	//downloadType:0->IPC_Local 
    void http_download::compress_callback(int downloadType, const server::connection_ptr& conn)
    {
        m_getTokenFinished = false;
        conn->set_close_notify(HL_STRAND_BIND(&http_download::tokenClose, this, std::placeholders::_1));

        char filename[128] = {0};
		if(m_tokenValid)
        {
			
			if(0 == downloadType)
			{
				DateTime_t stDateTime = SysTimeManage::GetSysTime();
				rs_sprintf_s(filename, sizeof(filename), "ipc_sdcard_%04d%02d%02d_%02d%02d%02d.tar.tz", \
						stDateTime.year, stDateTime.month, stDateTime.day, stDateTime.hour, stDateTime.minute, stDateTime.second);
				if(!MergeExportLogFile(filename))
				{
					std::string strJson = "{\"version\":\"1.0\",\"reason\":\"Unknown error!\",\"error_code\":\"download_failed\"}";
		            reply_error(conn, strJson, conn->rep->internal_server_error);
		            destroyTokenCb();
					CDEBUG(DBG_COLOR_RED, "compress_callback, mergeExportLogFile failed!");
					return;
				}
			}
        }

        m_fileName = filename;

        if(m_tokenValid)
        {
            std::string strJson = "{\"version\":\"1.0\"}";
            conn->rep->set_header("x-download-token", m_token);
            reply_error(conn, strJson, conn->rep->ok);
            m_getTokenFinished = true;
            m_desTokenTid = TimerPool::singleShot(10*60*1000, std::bind(&http_download::destroyTokenCb, this)); 
        }
        else
        {
            std::string strJson = "{\"version\":\"1.0\",\"reason\":\"Unknown error!\",\"error_code\":\"download_failed\"}";
            reply_error(conn, strJson, conn->rep->internal_server_error);
            destroyTokenCb();
			DEBUG("compress_callback,download_failed!");
        }
    }

    void http_download::on_data_callback(bool ok, const server::connection_ptr& conn, const server::message_type& body, const std::string& user_id, const std::string& session_id, const std::string& token, bool is_auth)
    {
        if (!ok)
            return;

		auto route = _routes.find(conn->req.path());
        if (route == _routes.end())
        {
            conn->done(false);
            return;
        }

        const server::message_type &_body = body;
		int downloadType = 0;
        if(strcmp(conn->req.path().c_str(), DEVELOP_DOWNLOAD_TOKEN) == 0)
        {
            if (m_isDownloading) {
                std::string strJson = "{\"version\":\"1.0\",\"error_code\":\"frequent_operation\"}";
                reply_error(conn, strJson, conn->rep->bad_request);
                return;
            }

            BOOST_AUTO(expiration_tuple, boost::make_shared<expiration_tuple_t>());
            if (is_auth && session_id.size())
            {
                expiration_tuple->get<1>() = false;
                expiration_tuple->get<2>() = conn;
                expiration_tuple->get<3>() = session_id;
                hl::expiration::get(web::login::get_scope(), session_id, expiration_tuple->get<0>(), HL_STRAND_BIND(&http_download::expiration_notify, this, expiration_tuple, std::placeholders::_1), route->first.is_flush_session);
            }
            const boost::shared_ptr<web::api_req_info> info = boost::make_shared<api_req_info>(_body, conn->req, user_id, conn->remote_ip(), session_id, token, conn->is_ssl());
             
            route->second(info, HL_STRAND_BIND(&http_download::on_reply_handle, this, std::placeholders::_1, conn, expiration_tuple, is_auth, session_id));
            while (info->user == user_id)
            {
                sleep(1);
            }
            if (info->user.empty())
            {
            	DEBUG("FullLog_Download_Token auth failed!");
                m_authedWithAdmin = false;
                return;
            }
            else if (std::string::npos != info->user.find("_authedWithAdmin"))
            {
            	DEBUG("FullLog_Download_Token auth successfully!");
                m_authedWithAdmin = true;
            }

			if (std::string::npos != info->user.find("IPC_Local"))
            {
                downloadType = 0;
            }
			
            hl::json::document doc;
            if (_body->size())
            {
                if (doc.Parse((char *)_body->data(), _body->size()).HasParseError())
                {
                    std::string strJson = "{\"version\":\"1.0\",\"reason\":\"Body parse error!\",\"error_code\":\"param_error\"}";
                    reply_error(conn, strJson, conn->rep->bad_request);
                    return;
                }
            }
			
            if (!CHddManage::Instance()->CheckSdCard())
            {
                std::string strJson = "{\"version\":\"1.0\",\"error_code\":\"no_hdd\"}";
                reply_error(conn, strJson, conn->rep->internal_server_error);
                return;
            }

            
            if(!m_tokenValid)
            {
                if(m_isDownloading)
                {
                    std::string strJson = "{\"version\":\"1.0\",\"reason\":\"Another downloading is processing!\",\"error_code\":\"downloading\"}";
                    reply_error(conn, strJson, conn->rep->internal_server_error);
                    return;
                }

                m_isDownloading = true;
                unsigned char buf[32] = {0};
                if (RAND_bytes(buf, 32) == 1)
                {
                    DEBUG("token generation success!");
                    boost::container::vector<unsigned char> token;
                    token.insert(token.end(), buf, buf + sizeof(buf));
					rs_memset_s(m_token, sizeof(m_token), 0, sizeof(m_token));
                    rs_memcpy_s(m_token, sizeof(m_token), base64::byte_to_hexstr(token).c_str(), 32);
                    m_tokenValid = true;
                    TimerPool::singleShot(10, boost::bind(&http_download::compress_callback, this, downloadType, conn), TimerDriverType("13compress_callback"));
                    conn->set_timeout(240); //20min
                    return;
                }
                else
                {
                    m_isDownloading = false;
                    
                    DEBUG("token generation failed!");
                    std::string strJson = "{\"version\":\"1.0\",\"error_code\":\"token_generation_failed\"}";
                    reply_error(conn, strJson, conn->rep->internal_server_error);
                    return;
                }
            }
            else
            {
                std::string strJson = "{\"version\":\"1.0\",\"reason\":\"A token is exist now!\",\"error_code\":\"downloading\"}";
                reply_error(conn, strJson, conn->rep->bad_request);
                return;
            }
        }
        else
        {
            
            string cookie = conn->req.get_header_value("cookie");
            string session_id = __detail::pares_session(conn->req.get_header_value("cookie"), pares_host_for_port(conn->req.host(), conn->is_ssl()));
            auto port = web::pares_host_for_port(conn->req.host(), conn->is_ssl());
            string se_user_id;
            string token, downloadToken;
            string Transfer;
			
            if (_body->size()< strlen("x-download-token"))
            {
                std::string strJson = "{\"version\":\"1.0\",\"reason\":\"Body size error!\",\"error_code\":\"param_error\"}";
                reply_error(conn, strJson, conn->rep->bad_request);
                destroyTokenCb();
                return;
            }

            Transfer.assign((char *)_body->data(), _body->size());
			std::map<std::string, std::string> map_key_value;
			parseBodyValue(Transfer, map_key_value);
			auto iter_download = map_key_value.find("x-download-token");
			if(iter_download != map_key_value.end())
			{
				downloadToken = iter_download->second;
			}

			auto iter_token = map_key_value.find("X-csrftoken");
			if(iter_token != map_key_value.end())
			{
				token = iter_token->second;
			}
			
            if (!downloadToken.empty())
            {
                if (route->first.is_auth)
                {
                    if (cookie.empty() || token.empty())
                    {
                        conn->rep->set_header("Cache-Control", "no-store");
                        hl::http::build_error_code::bad_request_400(conn->rep, "no_login");
                        conn->write_reply(HL_STRAND_BIND(&http_download::done, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), true);

                        destroyTokenCb();
                        return;
                    }
					
                    if (!__detail::session_token_auth(cookie, token, se_user_id, conn->remote_ip(), route->first.is_flush_session, port))
                    {

                        boost::shared_ptr<void> last_uinfo = web::__detail::session_auth(cookie, conn->remote_ip(), port);

                        if (last_uinfo)
                        {
                            conn->rep->set_header("Cache-Control", "no-store");
                            hl::http::build_error_code::bad_request_400(conn->rep, "one_IE");
                            conn->write_reply(HL_STRAND_BIND(&http_download::done, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), true);

                            destroyTokenCb();
                            return;
                        }
                    }

                    login::fail_sessions_info fail_sid_info;
                    if (login::is_fail_session(session_id, fail_sid_info))
                    {
                        conn->rep->set_header("Cache-Control", "no-store");
                        hl::http::build_error_code::bad_request_400(conn->rep, fail_sid_info.reason);
                        conn->write_reply(HL_STRAND_BIND(&http_download::done, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), true);

                        destroyTokenCb();
                        return;
                    }

                    if (!__detail::session_token_auth(cookie, token, se_user_id, conn->remote_ip(), route->first.is_flush_session, port))
                    {
                        conn->rep->set_header("Cache-Control", "no-store");
                        hl::http::build_error_code::bad_request_400(conn->rep, "expired");
                        conn->write_reply(HL_STRAND_BIND(&http_download::done, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), true);

                        destroyTokenCb();
                        return;
                    }
                    m_userid = se_user_id;
                }

                if (false == m_authedWithAdmin)
                {
                    std::string strJson = "{\"version\":\"1.0\",\"error_code\":\"no_permission\"}";
                    reply_error(conn, strJson, conn->rep->bad_request);
                    destroyTokenCb();
                    return;
                }

                if (downloadToken.size() > 32 || strncmp(downloadToken.c_str(), m_token, 32) != 0)
                {
					DEBUG("token invalid!");
                    std::string strJson = "{\"version\":\"1.0\",\"error_code\":\"token_invalid\"}";
                    reply_error(conn, strJson, conn->rep->bad_request);
                    destroyTokenCb();
                    return;
                }

                struct stat info;
                string path = std::string(EXTEND_MOUNT_DIR) + "/" + std::string(IPC_LOG_DIR) + "/" + m_fileName;
                if (stat(path.c_str(), &info) < 0)
                {
                    std::string strJson = "{\"version\":\"1.0\",\"reason\":\"No found file!\",\"error_code\":\"file_error\"}";
                    destroyTokenCb();
                    return;
                }

                if(m_File == NULL)
                {
                    m_File = fopen(path.c_str(), "rb");
                    if(m_File != NULL)
                    {
                        TimerPool::killTimer(m_desTokenTid);
                        conn->set_close_notify(HL_STRAND_BIND(&http_download::downloadClose, this, std::placeholders::_1));

                        std::string str = "attachment; filename=\"";
                        str.append(m_fileName);
                        str.append("\"");
                        conn->rep->set_header("Content-disposition", str);
                        conn->rep->set_content_length(info.st_size);
                        m_filesize = info.st_size;
                        conn->rep->set_header("Content-type", "application/octet-stream");
                        conn->rep->set_header("Cache-Control", "no-store");
                        conn->write_reply(HL_STRAND_BIND(&http_download::go, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
                    }
                    else
                    {
						DEBUG("File %s open failed!", path.c_str());
                        std::string strJson = "{\"version\":\"1.0\",\"reason\":\"File open failed!\",\"error_code\":\"file_error\"}";
                        reply_error(conn, strJson, conn->rep->internal_server_error);
                        destroyTokenCb();
                        return;
                    }
                }
                else
                {
                    std::string strJson = "{\"version\":\"1.0\",\"reason\":\"File is opening now!\",\"error_code\":\"downloading\"}";
                    reply_error(conn, strJson, conn->rep->internal_server_error);
                    return;
                }
            }
            else
            {
                std::string strJson = "{\"version\":\"1.0\",\"reason\":\"The request need data key-value!\"\"error_code\":\"param_error\"}";
                reply_error(conn, strJson, conn->rep->bad_request);
                destroyTokenCb();
                return;
            }
        }
    }

    void http_download::done(bool ok, const server::connection_ptr& conn, const server::message_type& body)
    {
        conn->done(false);
    }

    void http_download::on_register_api(bool ok, const server::connection_ptr& conn, const server::message_type& body)
    {
        if (!ok)
                return;

        BOOST_AUTO(route, _routes.find(conn->req.path()));

        if (route == _routes.end())
        {
            conn->done(false);
            return;
        }

        if (conn->req.method() != "POST")
        {
            conn->rep->set_header("Cache-Control", "no-store");
            hl::http::build_error_code::method_not_allowed_405(conn->rep, "POST");
            conn->write_reply(HL_STRAND_BIND(&http_download::done, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), true);
            return;
        }

        std::string user_id;
        std::string session_id = __detail::pares_session(conn->req.get_header_value("cookie"), pares_host_for_port(conn->req.host(), conn->is_ssl()));
        auto port = web::pares_host_for_port(conn->req.host(), conn->is_ssl());
        std::string token = conn->req.get_header_value("x-csrftoken");
        if (route->first.is_auth && strcmp(conn->req.path().c_str(), DEVELOP_DOWNLOAD_TOKEN) == 0)
        {
            if (conn->req.get_header_value("cookie").empty())
            {
                conn->rep->set_header("Cache-Control", "no-store");
                hl::http::build_error_code::bad_request_400(conn->rep, "no_login");
                conn->write_reply(HL_STRAND_BIND(&http_download::done, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), true);
                return;
            }

            if (!__detail::session_token_auth(conn->req.get_header_value("cookie"), token, user_id, conn->remote_ip(), route->first.is_flush_session, port))
            {
                boost::shared_ptr<void> last_uinfo = web::__detail::session_auth(conn->req.get_header_value("cookie"), conn->remote_ip(), port);

                if (last_uinfo)
                {
                    conn->rep->set_header("Cache-Control", "no-store");
                    hl::http::build_error_code::bad_request_400(conn->rep, "one_IE");
                    conn->write_reply(HL_STRAND_BIND(&http_download::done, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), true);
                    return;
                }
            }

            login::fail_sessions_info fail_sid_info;
            if (login::is_fail_session(session_id, fail_sid_info))
            {
                conn->rep->set_header("Cache-Control", "no-store");
                hl::http::build_error_code::bad_request_400(conn->rep, fail_sid_info.reason);
                conn->write_reply(HL_STRAND_BIND(&http_download::done, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), true);
                return;
            }

            if (!__detail::session_token_auth(conn->req.get_header_value("cookie"), token, user_id, conn->remote_ip(), route->first.is_flush_session, port))
            {
                conn->rep->set_header("Cache-Control", "no-store");
                hl::http::build_error_code::bad_request_400(conn->rep, "expired");
                conn->write_reply(HL_STRAND_BIND(&http_download::done, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), true);
                return;
            }
            m_userid = user_id;
        }
        conn->set_timeout(route->first.timeout);
        conn->set_data_callback(HL_STRAND_BIND(&http_download::on_data_callback, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, user_id, session_id, token, route->first.is_auth));
        conn->auth_result(true);
    }

    void http_download::on_reply_handle(const boost::shared_ptr<hl::http::reply>& rep, const server::connection_ptr& conn, const boost::shared_ptr<expiration_tuple_t>& expiration_tuple, bool is_auth, const std::string& sesseion_id)
    {
        if (true == m_authedWithAdmin)
            return;

        if (is_auth && sesseion_id.size())
        {
            if (expiration_tuple->get<1>())
                return;

            expiration_tuple->get<1>() = true;
            hl::expiration::erase_notify(web::login::get_scope(), expiration_tuple->get<3>(), expiration_tuple->get<0>());
        }
        if (!rep->has_content_type())
        {
            rep->set_content_type("application/json");
        }

        conn->set_reply(rep);

        if (is_auth)
            conn->write_reply();
        else
            conn->write_reply(NULL, true);
    }

    void http_download::expiration_notify(const boost::shared_ptr<expiration_tuple_t>& expiration_tuple, const std::string& destroy_reason)
    {
        if (expiration_tuple->get<1>())
            return;

        expiration_tuple->get<1>() = true;
        server::connection_ptr conn = expiration_tuple->get<2>();

        hl::http::build_error_code::bad_request_400(conn->rep, destroy_reason);
        conn->write_reply(NULL, true);
    }

	void http_download::parseBodyValue(std::string body, std::map<std::string, std::string> &map_key_value)
	{
		char split = '&';
		body = body + split;
		std::size_t pos = body.find(split);
		std::string key, value;
	    while(std::string::npos != pos)
	    {
	        std::string temp = body.substr(0, pos);
	       	std::size_t key_pos = temp.find("=");
			if(std::string::npos != key_pos)
			{
				key = temp.substr(0, key_pos);
				value = temp.substr(key_pos + 1, temp.size() - key_pos - 1);
				map_key_value.emplace(key, value);
			}
			
	        body = body.substr(pos + 1, body.size());
	        pos = body.find(split);
	    }
	}

	bool http_download::MergeExportLogFile(std::string filename)
	{
		char cmd[128] = {0};
		std::string logDir = std::string(EXTEND_MOUNT_DIR) + "/" + std::string(IPC_LOG_DIR) + "/";
		std::string dmesgLogName = logDir + "dmesg";
		std::string mediaLogName = logDir + "media";

		 
		rs_snprintf_s(cmd, sizeof(cmd), sizeof(cmd) - 1, "dmesg >> %s", dmesgLogName.c_str());
		Cmder::system(cmd);

         
#if defined(__PLATFORM_MTK_SSC327DE__) || defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_MTK_SSC335X__) || \
    defined(__PLATFORM_MTK_SSC379G__)
		rs_snprintf_s(cmd, sizeof(cmd), sizeof(cmd) - 1, "cat /proc/mi_modules/mi_sys_mma/mma_heap_name0 >> %s", mediaLogName.c_str());
		Cmder::system(cmd);
#elif defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_NT9853X__)
		rs_snprintf_s(cmd, sizeof(cmd), sizeof(cmd) - 1, "cat /proc/hdal/*/info >> %s", mediaLogName.c_str());
		Cmder::system(cmd);
#endif

		std::string strExportLogFile = logDir + filename;
	    FILE *fp_write = fopen(strExportLogFile.c_str(), "wb");
	    if(fp_write == NULL)
	    {
	        CDEBUG(DBG_COLOR_RED, "fopen %s failed, err:%s", strExportLogFile.c_str(), strerror(errno));
			rs_snprintf_s(cmd, sizeof(cmd), sizeof(cmd) - 1, "rm %s*.log*", logDir.c_str());
       		Cmder::system(cmd);
	        return false;
	    }

		DIR *pd = opendir(logDir.c_str());
  		if(pd == NULL)
	    {
	       	DEBUG("fopen %s failed, err:%s", logDir.c_str(), strerror(errno));
			rs_snprintf_s(cmd, sizeof(cmd), sizeof(cmd) - 1, "rm %s*.log*", logDir.c_str());
			Cmder::system(cmd);
			fclose(fp_write);
			return false;
	    }
	
		struct dirent *ptr = NULL;
   		while (NULL != (ptr = readdir(pd)))
	    {
	        if (strcmp(ptr->d_name, ".") && strcmp(ptr->d_name, "..") && !strstr(ptr->d_name, "..") && \
				((DT_DIR == ptr->d_type) || 0 == strcmp(ptr->d_name, "dmesg") || 0 == strcmp(ptr->d_name, "media")))
	        {
	            
	            std::string tarFileName = std::string(ptr->d_name) + ".log.tar.gz";
				std::string tarFilePath = logDir + tarFileName;
	            rs_snprintf_s(cmd, sizeof(cmd), sizeof(cmd) - 1, "cd %s;tar -czf %s %s", logDir.c_str(), tarFileName.c_str(), ptr->d_name);
				Cmder::system(cmd, false);
				
	            do
	            {
	                
	                if (0 != access(tarFilePath.c_str(), F_OK))
	                {
	                    DEBUG("Not found file %s", tarFilePath.c_str());
	                    break;
	                }
	                
	                
	                struct stat stFileInfo {};
	                stat(tarFilePath.c_str(), &stFileInfo);
	                if (stFileInfo.st_size <= 0)
	                {
	                    DEBUG("strTarFile:%s, stFileInfo.st_size = %d Bytes invaild", tarFilePath.c_str(), stFileInfo.st_size);
	                    break;
	                }

	                
	                struct statfs stInfo {};
		            statfs(EXTEND_MOUNT_DIR, &stInfo);
					unsigned long long freeSpace = stInfo.f_bsize * stInfo.f_bfree;
	                if (freeSpace <= stFileInfo.st_size)
	                {
	                    DEBUG("Not enough space, u64FreeSize = %llu MB, stFileInfo.st_size = %llu Bytes", freeSpace/1024/1024, stFileInfo.st_size);
	                    break;
	                }
	                
	                
	                UploadFileInfo_S stUploadFileInfo {};
	                rs_strcpy_s(stUploadFileInfo.s8Tag, sizeof(stUploadFileInfo.s8Tag), EXPORT_LOG_FILE_TAG);
	                rs_strcpy_s(stUploadFileInfo.s8FileName, sizeof(stUploadFileInfo.s8FileName), tarFileName.c_str());
	                stUploadFileInfo.u64FileSize = stFileInfo.st_size;
					//printf("\033[1m\033[36;40m<%s>(%d) s8Tag:%s s8FileName:%s u64FileSize:%llu  \033[0m\n", __func__, __LINE__, stUploadFileInfo.s8Tag,stUploadFileInfo.s8FileName,stUploadFileInfo.u64FileSize);
	                if (fwrite(&stUploadFileInfo, sizeof(stUploadFileInfo), 1, fp_write) <= 0)
	                {
	                    DEBUG("strTarFile:%s, fwrite UploadFileInfo_S failed", tarFilePath.c_str());
	                    break;
	                }

	                 
	                if(tarFilePath.find("..") != std::string::npos)
					{
		                FILE *fp_read = popen(tarFilePath.c_str(), "rb");
		                if (fp_read == NULL)
		                {
		                    DEBUG("fopen %s failed, err:%s", tarFilePath.c_str(), strerror(errno));
		                    break;
		                }
		                
		                unsigned long long u64Remain = stUploadFileInfo.u64FileSize;
		                while(1)
		                {
		                    std::vector<char> vBuf;
		                    
		                    if (u64Remain == 0)
		                    {
		                        break;
		                    }
		                    else if (u64Remain >= 10240)
		                    {
		                        vBuf.resize(10240);
		                    }
		                    else
		                    {
		                        vBuf.resize(u64Remain);
		                    }
		                    
		                    if (fgets(vBuf.data(), vBuf.size(), fp_read) <= 0)
		                    {
		                        break;
		                    }
		                    
		                    fwrite(vBuf.data(), vBuf.size(), 1, fp_write);
		                    u64Remain -= vBuf.size();
		                }
		                
		                pclose(fp_read);

			            //当前压缩文件写入导出文件后，就将当前压缩文件删除
			            rs_snprintf_s(cmd, sizeof(cmd), sizeof(cmd) - 1, "rm %s", tarFilePath.c_str());
						Cmder::system(cmd);
	                }
	            }while(0);
	        }

        	usleep(10000);
   		}

		rs_snprintf_s(cmd, sizeof(cmd), sizeof(cmd) - 1, "rm %s %s", dmesgLogName.c_str(), mediaLogName.c_str());
		Cmder::system(cmd);
		
	    closedir(pd);
	    fclose(fp_write);
		return true;
	}
}

