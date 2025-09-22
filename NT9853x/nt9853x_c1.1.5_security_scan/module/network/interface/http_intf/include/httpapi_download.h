#include <hl/smart_buffer.h>
#include <map>
#include <boost/container/vector.hpp>
#include <hl/http/server.h>
#include <hl/json.h>
#include <string>
//#include <boost/bind/bind.hpp>
#include <boost/function.hpp>
#include <boost/typeof/typeof.hpp>
#include <web/common/api_param.h>
#include <web/login/login.h>
#include "timerpool.h"

#define DEVELOP_DOWNLOAD_TOKEN "/API/Maintenance/DeveloperMode/Token"
#define DEVELOP_DOWNLOAD "/API/Maintenance/DeveloperMode/Download"

namespace web
{
	using namespace hl::http;

    class http_download : public hl::strand::cpu
    {
    public:
        http_download();
        static http_download& instance();
        void register_api(const register_api_param& param, const register_api_handle_type& handle);
        void notifyDestroyToken(int userid);
    private:
        void destroyTokenCb();
        void reply_error(const server::connection_ptr& conn, std::string& strJson, hl::http::reply::status_code_enum statusCode);
        void go(bool ok, const server::connection_ptr& conn, const server::message_type& body);
        void tokenClose(const server::connection_ptr& conn);
        void downloadClose(const server::connection_ptr& conn);
        void on_data_callback(bool ok, const server::connection_ptr& conn, const server::message_type& body, const std::string& user_id, const std::string& session_id, const std::string& token, bool is_auth);
        void done(bool ok, const server::connection_ptr& conn, const server::message_type& body);
        void compress_callback(int downloadType, const server::connection_ptr& conn);
        void on_register_api(bool ok, const server::connection_ptr& conn, const server::message_type& body);
		bool MergeExportLogFile(std::string filename);
		
        typedef boost::tuple<hl::expiration::notify_id, bool, server::connection_ptr, std::string> expiration_tuple_t;
        void on_reply_handle(const boost::shared_ptr<hl::http::reply>& rep, const server::connection_ptr& conn, const boost::shared_ptr<expiration_tuple_t>& expiration_tuple, bool is_auth, const std::string& sesseion_id);
        void expiration_notify(const boost::shared_ptr<expiration_tuple_t>& expiration_tuple, const std::string& destroy_reason);
		void parseBodyValue(std::string body, std::map<std::string, std::string> &key_value_map);
			
        std::map<register_api_param, register_api_handle_type> _routes;
        timer_id m_desTokenTid;
        bool m_tokenValid;
        bool m_getTokenFinished;
        bool m_authedWithAdmin;
        char m_token[36];
        char m_databuf[20480];
        size_t m_filesize;
        std::string m_fileName;
        std::string m_userid;
        FILE *m_File;
		bool m_isDownloading;
    };
}

