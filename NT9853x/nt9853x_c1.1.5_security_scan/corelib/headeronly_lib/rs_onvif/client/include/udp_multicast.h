#ifndef UDP_MULTICAST_H
#define UDP_MULTICAST_H

#include <array>
#include <vector>
#include <iostream>
#include <string>
#include <memory>

#include <boost/asio.hpp>
#include <boost/make_shared.hpp>
#include <boost/core/ignore_unused.hpp>

constexpr int kBufferMax = 1024 * 5;

namespace onvif
{
    namespace client
    {
        using UdpDataCb = std::function<void(std::vector<std::string>)>;

        typedef struct UdpMulticastParm_s
        {
            uint16_t port;
            std::string listenIp;
            std::string multicastIp;
            std::string body;
            int timeout;

            UdpDataCb callback;
        } UdpMulticastParm_s;

        class UdpMulticast : public std::enable_shared_from_this<UdpMulticast>
        {
        public:
            int Start();
            UdpMulticast(const UdpMulticastParm_s &udpInfo);

        private:
            bool stop = false;
            bool init = false;
            UdpMulticastParm_s info;
            std::array<char, kBufferMax> buffer;
            std::vector<std::string> resVec;
            boost::shared_ptr<boost::asio::ip::udp::socket> socket;
            boost::shared_ptr<boost::asio::ip::udp::endpoint> multicastEndpoint;
            boost::shared_ptr<boost::asio::steady_timer> timeoutCheck;

            void SendTo();
            void Receive();
            void Close();
            void TimeoutHandle();
        };
    }
}
#endif