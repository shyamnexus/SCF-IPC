#ifndef NETWORK_H
#define NETWORK_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <sys/ioctl.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <netinet/in.h>
#include <net/if.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/epoll.h>
#include <signal.h>
#include <sys/sem.h>
#include "util.h"

#include <boost/asio.hpp>
#include <boost/bind/bind.hpp>
#include <boost/function.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/make_shared.hpp>
#include <boost/enable_shared_from_this.hpp>
#include <boost/asio/coroutine.hpp>
#include <boost/asio/yield.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/chrono.hpp>
#include <cstdio>
#include <vector>
#include <stack>
// #include "securec/securec.h"

#include <hl/net_driver.h>

#include <iostream>
#include <memory>
#include <string>

namespace onvif
{
    namespace client
    {
        struct event_server_tag;
        typedef ho::net_service2<event_server_tag> event_service;

        enum
        {
            MAX_BUFFER_LEN = 1024 * 10 * 2
        };

        class TcpServer : public boost::asio::coroutine, public boost::enable_shared_from_this<TcpServer>
        {
        public:
            TcpServer(const boost::shared_ptr<EventPush_s> &param);
            ~TcpServer();
            void start(const boost::system::error_code &ec = boost::system::error_code(), std::size_t len = 0);
            void close(void);
            boost::asio::ip::tcp::socket &get_sock();

        private:
            boost::shared_ptr<EventPush_s> m_param;
            boost::asio::ip::tcp::socket m_socket;
            boost::asio::steady_timer m_timer;
            bool m_dead;
            char m_message[MAX_BUFFER_LEN];
            std::size_t m_len;
            unsigned short port;
            std::string ipaddress;

            void receivemessage(const boost::system::error_code &ec, std::size_t len, std::string &m_message_node, int m_contentLength);

            int check_message(std::size_t len);
            void start_timer(void);
            void on_timer(void);
        };

        class EventServer : public boost::asio::coroutine, public boost::enable_shared_from_this<EventServer>
        {
        public:
            EventServer(EventPush_s *param, const char *interface, unsigned short port) : m_port(port), m_dead(false), m_interface(interface), m_timer(event_service::get_io_service())
            {
                if (param != NULL)
                {
                    m_param = boost::make_shared<EventPush_s>(*param);
                }
            }
            ~EventServer() {}
            void start(void);

        private:
            void go(void);
            void start_timer();
            void on_timer();
            void start_internel();
            void back_start();
            char onvif_check_ip_change(std::string &src_ip, std::string &interfacename);
            boost::asio::ip::tcp::endpoint get_endpoint(const char *ip, unsigned short port);

            unsigned short m_port;
            int m_dead;
            std::string m_interface;
            boost::asio::steady_timer m_timer;
            boost::shared_ptr<EventPush_s> m_param;
            std::string m_ip;
            boost::shared_ptr<boost::asio::ip::tcp::acceptor> m_acceptor;
            boost::shared_ptr<TcpServer> m_tcpserver;
        };
        typedef boost::shared_ptr<EventServer> eventServer;
        int ONVIF_ProcessStartFirmwareUpgradeHttpMsg(const onvif::client::DevInfo_s &dev, std::string filePath, const std::string &url);
    }
}
#endif
