#ifndef HTTP_SESSION_H
#define HTTP_SESSION_H

#include <iostream>
#include <fstream>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/version.hpp>
#include <boost/asio/strand.hpp>
#include <boost/asio.hpp>
#include <boost/beast/ssl.hpp>

#include <hl/crypto/aes_256_gcm.h>
#include <hl/crypto/hex.h>
#include <sl/crypto/base64.h>
#include <web/common/digest_client.h>

#define CONTENT_TYPE "application/soap+xml; charset=utf-8"
#include <hl/strand.h>
namespace onvif
{
    namespace client
    {
        using HttpDataCb = std::function<void(unsigned int statusCode, std::string body, void *parm, void *arg)>;
        typedef struct HttpClientParm_s
        {
            bool https = false;
            bool getInfo = false;
            uint16_t port;
            std::string user;
            std::string passwd;
            std::string ip;
            std::string path;
            std::string filePath;
            int timeout;
            std::string body;
            std::string method;
            void *parm;
            void *arg;
            bool digest;

            HttpDataCb callback;
        } HttpClientParm_s;

        class HttpClient : public hl::strand::cpu, public std::enable_shared_from_this<HttpClient>
        {
        private:
            unsigned int code = 0;
            std::string responseBody;
            unsigned int bodySize = 0;
            HttpClientParm_s httpClientParm;

            bool stop = false;
            bool _timeout = false;
            bool first = true;
            bool digest;
            parse_details::str_map sm;
            const boost::asio::strand<boost::asio::io_context::executor_type> &_ioc;
            boost::asio::ip::tcp::resolver resolver;
            boost::asio::steady_timer timeoutCheck;
            boost::beast::tcp_stream stream;
            boost::asio::ssl::context sslCtx;

            hl::mutex _m;
            // boost::beast::ssl_stream<boost::beast::tcp_stream> httpsStream;
            boost::shared_ptr<boost::beast::ssl_stream<boost::beast::tcp_stream>> httpsStream;
            boost::shared_ptr<boost::beast::ssl_stream<boost::beast::tcp_stream>> _httpsStream;

            boost::beast::flat_buffer buffer; // (Must persist between reads)
            boost::beast::http::request<boost::beast::http::string_body> req;
            boost::beast::http::response<boost::beast::http::string_body> res;

            void Resolve();
            void Connect(boost::beast::error_code ec, boost::asio::ip::tcp::resolver::results_type results);
            void Request(boost::beast::error_code ec);
            void Handshake(boost::beast::error_code ec);
            void HttpsRequest(boost::beast::error_code ec);
            void Response(boost::beast::error_code ec);
            void ResponseHandle(boost::beast::error_code ec);
            void SetHttpsStream();
            boost::shared_ptr<boost::beast::ssl_stream<boost::beast::tcp_stream>> GetHttpsStream(); 
            void Shutdown();

            void SetRequest();
            void GenerateAuthInfo(const std::string &info);
            void TimeoutHandle();
            void TimeoutHandler();

            void CloseSocket();
            void ErrorHandle(int line, boost::beast::error_code ec, std::string what, unsigned int _code);

        public:
            HttpClient(HttpClientParm_s dev);
            void Start();
        };
    }
}

#endif