#include "http_session.h"
#include "replace_xml.h"

namespace onvif
{
    namespace client
    {
        HttpClient::HttpClient(HttpClientParm_s dev)
            : httpClientParm(dev), _ioc(get_strand()), resolver(_ioc), timeoutCheck(_ioc), stream(_ioc),
              sslCtx(boost::asio::ssl::context::sslv23_client)
        {
            res.result(0);
            sslCtx.set_verify_mode(boost::asio::ssl::verify_none);
            sslCtx.set_options(boost::asio::ssl::context::tlsv12 | boost::asio::ssl::context::tlsv13);
        }

        // Report a failure
        void HttpClient::ErrorHandle(int line, boost::beast::error_code ec, std::string what, unsigned int _code)
        {
            std::cerr << "[http_session][" << line << "][" << what << "] : " << ec.message() << " code : " << _code << std::endl;
            code = _code;
            Shutdown();
        }

        void HttpClient::TimeoutHandler()
        {
            if (stop)
            {
                return;
            }

            // std::cerr << "[http_session] timeout " << httpClientParm.ip << ":" << httpClientParm.port << httpClientParm.path << " " << code << std::endl;
            _timeout = true;
            if (httpClientParm.body.find("PullMessages") == std::string::npos)
            {
                code = 408;
            }
            else
            {
                code = 600;
            }

            Shutdown();
        }

        void HttpClient::TimeoutHandle()
        {
            if (stop)
            {
                return;
            }

            timeoutCheck.expires_after(std::chrono::seconds(httpClientParm.timeout));
            timeoutCheck.async_wait(HL_STRAND_BIND(&HttpClient::TimeoutHandler, shared_from_this()));
        }

        // Start the asynchronous operation
        void HttpClient::Start()
        {
            HL_STRAND_INVOKE_SOCKET_OP(&HttpClient::Start, shared_from_this());
            if (httpClientParm.timeout <= 0)
            {
                httpClientParm.timeout = 10;
            }
            Resolve();
            TimeoutHandle();
        }

        boost::shared_ptr<boost::beast::ssl_stream<boost::beast::tcp_stream>> HttpClient::GetHttpsStream()
        {
            if (first)
                return httpsStream;
            else
                return _httpsStream;
        }

        void HttpClient::SetHttpsStream()
        {
            if (first)
                httpsStream = boost::make_shared<boost::beast::ssl_stream<boost::beast::tcp_stream>>(_ioc, sslCtx);
            else
                _httpsStream = boost::make_shared<boost::beast::ssl_stream<boost::beast::tcp_stream>>(_ioc, sslCtx);
        }

        void HttpClient::Resolve()
        {
            if (stop)
            {
                return;
            }

            std::string port = std::to_string(httpClientParm.port);

            // Look up the domain name
            if (httpClientParm.https)
            {
                SetHttpsStream();
                if (!SSL_set_tlsext_host_name(GetHttpsStream()->native_handle(), httpClientParm.ip.c_str()))
                {
                    boost::beast::error_code ec{static_cast<int>(::ERR_get_error()), boost::asio::error::get_ssl_category()};
                    ErrorHandle(__LINE__, ec, "set host name", 404);
                }
            }
            resolver.async_resolve(httpClientParm.ip.c_str(), port.c_str(), HL_STRAND_BIND(&HttpClient::Connect, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
        }

        void HttpClient::Connect(boost::beast::error_code ec, boost::asio::ip::tcp::resolver::results_type results)
        {
            if (stop)
            {
                return;
            }

            if (ec)
            {
                return ErrorHandle(__LINE__, ec, "resolve", 404);
            }

            if (httpClientParm.https)
            {
                boost::beast::get_lowest_layer(*GetHttpsStream()).async_connect(results, HL_STRAND_BIND(&HttpClient::Handshake, shared_from_this(), std::placeholders::_1));
            }
            else
            {
                stream.async_connect(results, HL_STRAND_BIND(&HttpClient::Request, shared_from_this(), std::placeholders::_1));
            }
        }

        void HttpClient::Handshake(boost::beast::error_code ec)
        {
            if (stop)
            {
                return;
            }
            if (ec)
            {
                return ErrorHandle(__LINE__, ec, "connect", res.result_int());
            }

            // Perform the SSL handshake
            GetHttpsStream()->async_handshake(
                boost::asio::ssl::stream_base::client,
                HL_STRAND_BIND(&HttpClient::HttpsRequest, shared_from_this(), std::placeholders::_1));
        }

        void HttpClient::SetRequest()
        {
            req.version(11);
            if (httpClientParm.method.empty())
            {
                req.method(boost::beast::http::verb::post);
                req.set(boost::beast::http::field::content_type, CONTENT_TYPE);
            }
            else
            {
                req.method(boost::beast::http::verb::get);
            }
            req.target(httpClientParm.path);
            req.set(boost::beast::http::field::host, httpClientParm.ip);
            req.set(boost::beast::http::field::user_agent, BOOST_BEAST_VERSION_STRING);

            if (!first)
            {
                std::string authInfo(res.at(boost::beast::http::field::www_authenticate).data(), res.at(boost::beast::http::field::www_authenticate).size());
                GenerateAuthInfo(authInfo);
                res.clear();
                res.body().clear();
            }

            auto responseStr = sm["response"];
            if (!responseStr.empty())
            {
                req.set(boost::beast::http::field::authorization, responseStr);
            }

            std::size_t length = httpClientParm.body.length();
            std::stringstream ss;
            ss << length;

            req.body() = httpClientParm.body;
            req.set(boost::beast::http::field::content_length, ss.str());

            // std::cout << __LINE__ << " request : \n " << req << std::endl;
        }

        void HttpClient::Request(boost::beast::error_code ec)
        {
            if (stop)
            {
                return;
            }

            if (ec)
            {
                return ErrorHandle(__LINE__, ec, "connect", 495);
            }
            SetRequest();

            boost::beast::http::async_write(stream, req, HL_STRAND_BIND(&HttpClient::Response, shared_from_this(), std::placeholders::_1));
        }

        void HttpClient::HttpsRequest(boost::beast::error_code ec)
        {
            if (stop)
            {
                return;
            }

            if (ec)
            {
                return ErrorHandle(__LINE__, ec, "connect", 495);
            }
            SetRequest();

            // Send the HTTP request to the remote host
            boost::beast::http::async_write(*GetHttpsStream(), req,
                                            HL_STRAND_BIND(
                                                &HttpClient::Response,
                                                shared_from_this(), std::placeholders::_1));
        }

        void HttpClient::Response(boost::beast::error_code ec)
        {
            if (stop)
            {
                return;
            }

            if (ec)
            {
                return ErrorHandle(__LINE__, ec, "request", 404);
            }

            // Receive the HTTP response
            if (httpClientParm.https)
            {
                boost::beast::http::async_read(*GetHttpsStream(), buffer, res,
                                               HL_STRAND_BIND(&HttpClient::ResponseHandle,
                                                              shared_from_this(), std::placeholders::_1));
            }
            else
            {
                boost::beast::http::async_read(stream, buffer, res,
                                               HL_STRAND_BIND(&HttpClient::ResponseHandle,
                                                              shared_from_this(), std::placeholders::_1));
            }
        }

        void HttpClient::GenerateAuthInfo(const std::string &info)
        {
            if (res.find(boost::beast::http::field::www_authenticate) == res.end())
            {
                std::cerr << "no find authenticate!" << std::endl;
                return;
            }

            if (info.find("Basic") != std::string::npos)
            {
                std::string basic_str = httpClientParm.user + ":" + httpClientParm.passwd;
                std::string basic_out_str;
                if (!sl::crypto::base64::encode(basic_str, basic_out_str))
                {
                    std::cout << __func__ << " base64 encode error, str : " << basic_str << std::endl;
                }

                sm["response"] = "Basic " + basic_out_str;
            }
            else if (parse_details::parse(info.c_str() + 6, sm))
            {
                std::vector<unsigned char> ctmp(hl::crypto::aes_256_gcm::e_key_len / 2, 0);
                if (RAND_bytes(ctmp.data(), hl::crypto::aes_256_gcm::e_key_len / 2) != 1)
                {
                    std::cerr << "rand bytes error!" << std::endl;
                    return;
                }

                sm["userhash"] = "false";
                sm["username"] = httpClientParm.user;
                sm["pwd"] = httpClientParm.passwd;
                sm["nc"] = "00000001";
                sm["cnonce"] = hl::crypto::hex::encode(ctmp);
                sm["qop"] = "auth";
                if (httpClientParm.method.empty())
                {
                    digest_client::gen_response(sm["response"], sm, parse_details::rfc2617, httpClientParm.path, "POST");
                }
                else
                {
                    digest_client::gen_response(sm["response"], sm, parse_details::rfc2617, httpClientParm.path, httpClientParm.method);
                }
            }
        }

        void HttpClient::ResponseHandle(boost::beast::error_code ec)
        {
            if (stop)
            {
                return;
            }

            if (ec && ec != boost::asio::error::eof)
            {
                return ErrorHandle(__LINE__, ec, "response", res.result_int());
            }

            code = res.result_int();
            if (code == 401 && first)
            {
                CloseSocket();
                first = false;
                Resolve();
                return;
            }

            bodySize = res.body().size();
            responseBody.assign(res.body().c_str(), bodySize);
            Shutdown();
        }

        void HttpClient::Shutdown()
        {
            {
                hl::mutex::scoped_lock lock(_m);
                if (stop)
                {
                    return;
                }

                stop = true;
            }

            try
            {
                if (!_timeout)
                    timeoutCheck.cancel();
            }
            catch (boost::system::error_code &ec)
            {
                std::cerr << __LINE__ << " " << ec.what() << std::endl;
            }

            CloseSocket();

            std::string ret;
            if (code == 200 && httpClientParm.getInfo && !responseBody.empty())
            {
                ret = onvif::xml_handle::XmlSoapReplace(responseBody);
            }
            else
            {
                ret = responseBody;
            }
            if (httpClientParm.callback)
            {
                httpClientParm.callback(code, ret, httpClientParm.parm, httpClientParm.arg);
                httpClientParm.callback = nullptr;
            }

            return;
        }

        void HttpClient::CloseSocket()
        {
            hl::mutex::scoped_lock lock(_m);
            try
            {
                boost::beast::error_code _ec;
                if (httpClientParm.https)
                {
                    if (GetHttpsStream())
                    {
                        GetHttpsStream()->shutdown(_ec);
                        if (GetHttpsStream()->next_layer().socket().is_open())
                        {
                            GetHttpsStream()->next_layer().socket().close(_ec);
                        }
                    }
                }
                else
                {
                    if (stream.socket().is_open())
                    {
                        stream.socket().close(_ec);
                    }
                }
                res.result(0);
            }
            catch (const std::exception &ec)
            {
                std::cerr << "[http_session] [closesocket]" << __LINE__ << " " << ec.what() << std::endl;
            }
        }
    }
}
