#pragma once
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/version.hpp>
#include <boost/asio/strand.hpp>
#include <boost/asio/coroutine.hpp>
#include <hl/net_driver.h>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <memory>
#include <string>

#define UPDATE_IP(x, m, ...) printf("\033[0;31m[%s][%s] <%d>:" x"\033[0;39m\n",  m, __func__, __LINE__ , ##__VA_ARGS__)

#define UPDATE_IP_PRINT(x, ...) UPDATE_IP(x, "UPDATE_IP", ##__VA_ARGS__)

namespace update_domain_ip
{
    typedef enum _E_UPDATE_IP_ERR_CODE
    {
        UPDATE_IP_ERR_OK = 0,		
        UPDATE_IP_ERR_RESOLVE,
        UPDATE_IP_ERR_CONNECT,
        UPDATE_IP_ERR_WRITE,
        UPDATE_IP_ERR_READ,
        UPDATE_IP_ERR_ACCOUNT_PASSWORD,
    } _E_UPDATE_IP_ERR_CODE;

    struct param
    {
        std::string username;
        std::string password;
        std::string ipaddress;
    };

    struct update_pthread;
    typedef ho::net_service2<update_pthread> update_ip;
    
    class update : public std::enable_shared_from_this<update>
    {
        boost::asio::coroutine _cor;
        boost::asio::ip::tcp::resolver _resolver{ update_ip::get_io_service() };
        boost::beast::tcp_stream _stream{ update_ip::get_io_service() };
        boost::beast::flat_buffer _buffer;
        boost::beast::http::request<boost::beast::http::empty_body> _req;
        boost::beast::http::response<boost::beast::http::string_body> _res;
        std::function<void(int)> _callback;
        std::string _host{};
        std::string _port{};
        bool _dead{};

        void stop(int result, boost::beast::error_code ec = boost::beast::error_code())
        {
            if (_dead)
            {
                return;
            }
            _dead = true;
            if (_callback)
            {
                _callback(result);
                _callback = NULL;
            }
            _stream.socket().shutdown(boost::asio::ip::tcp::socket::shutdown_both, ec);
        }

        void resolve(const boost::beast::error_code& error, boost::asio::ip::tcp::resolver::results_type results)
        {
            if (_dead)
                return;
            if (error)
            {
                UPDATE_IP_PRINT("resolve error code : %s\n", error.message().c_str());
                stop(UPDATE_IP_ERR_RESOLVE);
                return;
            }
            _stream.expires_after(std::chrono::seconds(30));
            _stream.async_connect(results, boost::beast::bind_front_handler(&update::connect, shared_from_this()));
        }

        void connect(const boost::beast::error_code& error, boost::asio::ip::tcp::resolver::results_type::endpoint_type)
        {
            if (_dead)
                return;
            if (error)
            {
                UPDATE_IP_PRINT("connect error code : %s\n", error.message().c_str());
                stop(UPDATE_IP_ERR_CONNECT);
                return;
            }
            _stream.expires_after(std::chrono::seconds(30));
            boost::beast::http::async_write(_stream, _req, boost::beast::bind_front_handler(&update::go, shared_from_this()));
        }

        void read_result(const boost::beast::error_code& error, std::size_t bytes_transferred)
        {
            boost::ignore_unused(bytes_transferred);
            if (_dead)
                return;
            if (error)
            {
                UPDATE_IP_PRINT("read error code : %s\n", error.message().c_str());
                stop(UPDATE_IP_ERR_READ);
                return;
            }
            int position_body = _res.body().find("<body>");
            int position_br = _res.body().find("<br>");
            int trposition_br = _res.body().find("<br>", position_br+1);
            int rposition_br = _res.body().rfind("<br>");
            std::string body = _res.body().substr(position_body + 6, position_br-position_body-6);
            std::string reason = _res.body().substr(trposition_br + 4, rposition_br- trposition_br-4);

            if (_res.body().find("Update successful") != std::string::npos)
            {
                UPDATE_IP_PRINT("Result : %d, body : %s", _res.result_int(), body.c_str());
                stop(UPDATE_IP_ERR_OK);
            }
            else
            {
                UPDATE_IP_PRINT("Result : %d, body : %s, reason : %s", _res.result_int(), body.c_str(), reason.c_str());
                stop(UPDATE_IP_ERR_ACCOUNT_PASSWORD);
            }
        }

#include <boost/asio/yield.hpp>

        void go(const boost::beast::error_code& error = boost::beast::error_code(), std::size_t bytes_transferred = 0)
        {
            if (_dead)
                return;
            if (error)
            {
                UPDATE_IP_PRINT("write error code : %s\n", error.message().c_str());
                stop(UPDATE_IP_ERR_WRITE);
                return;
            }
            reenter(_cor)
            {
                yield _resolver.async_resolve(_host, _port, boost::beast::bind_front_handler(&update::resolve, shared_from_this()));
                boost::ignore_unused(bytes_transferred);
                yield boost::beast::http::async_read(_stream, _buffer, _res, boost::beast::bind_front_handler(&update::read_result, shared_from_this()));
            }
        }
#include <boost/asio/unyield.hpp>

    public:
        explicit update()
        {
            _host = "ns.gvdip.com";
            _port = "80";
        }

        void start(const param& _param, const std::function<void(int)>& callback)
        {
            std::string hostname = _param.username;
            if (hostname.find(".gvdip.com") == std::string::npos)
            {
                hostname += ".gvdip.com";
            }
            std::string target;
            target = "/updateip.aspx?username=" + hostname + "&password=" + _param.password + "&ipaddress=" + _param.ipaddress;

            _callback = callback;
            _req.version(11);
            _req.method(boost::beast::http::verb::get);
            _req.target(target);
            _req.set(boost::beast::http::field::host, _host);
            _req.set(boost::beast::http::field::user_agent, BOOST_BEAST_VERSION_STRING);
            go();
        }
    };

    inline void start_update_ip(const param& _param, const std::function<void(int)>& callback)
    {
        std::make_shared<update>()->start(_param, callback);
    }
    
}
