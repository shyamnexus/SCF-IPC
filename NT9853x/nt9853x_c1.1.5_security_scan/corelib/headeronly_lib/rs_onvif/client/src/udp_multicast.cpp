#include "udp_multicast.h"
#include "io_context.h"
#include "replace_xml.h"

namespace onvif
{
    namespace client
    {
        struct rs_onvif_client_tag;
        using service = io_core::io_context_service<rs_onvif_client_tag>;

        UdpMulticast::UdpMulticast(const UdpMulticastParm_s &udpInfo)
            : info(udpInfo)
        {
            // std::cout << "[udp_multicast][start] " << udpInfo.listenIp << " " << udpInfo.multicastIp << " " << udpInfo.port << std::endl;
            boost::system::error_code ec;
            // ipv4
            if (info.multicastIp.find("::") == std::string::npos)
            {
                socket = boost::make_shared<boost::asio::ip::udp::socket>(service::get_io_context());
                if (socket == nullptr)
                {
                    std::cerr << "[udp_multicast] make shared error!" << std::endl;
                    Close();
                    return;
                }
                boost::asio::ip::address listenAddress = boost::asio::ip::address::from_string(info.listenIp);
                boost::asio::ip::udp::endpoint listenEndpoint(listenAddress, 0);

                boost::asio::ip::address multicastAddress = boost::asio::ip::address::from_string(info.multicastIp);
                multicastEndpoint = boost::make_shared<boost::asio::ip::udp::endpoint>(multicastAddress, info.port);

                socket->open(listenEndpoint.protocol(), ec);
                socket->set_option(boost::asio::ip::udp::socket::reuse_address(true));
                socket->bind(listenEndpoint, ec);
            }
            else
            {
                // ipv6
                socket = boost::make_shared<boost::asio::ip::udp::socket>(service::get_io_context(), boost::asio::ip::udp::v6());
                if (socket == nullptr)
                {
                    std::cerr << "[udp_multicast] make shared error!" << std::endl;
                    Close();
                    return;
                }

                boost::asio::ip::address listenAddress = boost::asio::ip::address::from_string(info.listenIp);
                boost::asio::ip::udp::endpoint listenEndpoint(listenAddress, 0);

                boost::asio::ip::address multicastAddress = boost::asio::ip::address::from_string(info.multicastIp);
                multicastEndpoint = boost::make_shared<boost::asio::ip::udp::endpoint>(multicastAddress, info.port);

                socket->set_option(boost::asio::ip::multicast::enable_loopback(true));
                socket->set_option(boost::asio::ip::udp::socket::reuse_address(true));
                socket->bind(listenEndpoint, ec);
            }

            if (ec)
            {
                std::cerr << "[udp_multicast][" << __LINE__ << "][ERROR]init error!" << ec.message() << std::endl;
                // Close();
                return;
            }

            if (info.timeout < 3)
            {
                info.timeout = 3;
            }
            buffer.fill(0);
            init = true;
        }

        int UdpMulticast::Start()
        {
            if (stop || !init)
            {
                Close();
                return -1;
            }
            timeoutCheck = boost::make_shared<boost::asio::steady_timer>(service::get_io_context(), info.timeout);

            auto self = shared_from_this();
            service::post([this, self]()
                          {
            TimeoutHandle();
            SendTo(); });
            return 0;
        }

        void UdpMulticast::Close()
        {
            if (stop)
            {
                return;
            }
            stop = true;
            // std::cerr << "[udp_multicast] discovery closed!" << std::endl;
            try
            {            
                if (socket != nullptr)
                {
                    if (socket->is_open())
                    {
                        boost::system::error_code ec;
                        socket->shutdown(boost::asio::socket_base::shutdown_both, ec);
                        socket->close(ec);
                    }
                    socket.reset();
                }

                if (timeoutCheck != nullptr)
                {
                    timeoutCheck->cancel();
                    timeoutCheck.reset();
                }
            }
            catch (boost::system::error_code &ec)
            {
                std::cerr << "[udp_multicast] [" << __LINE__ << "] " << ec.what() << std::endl;
            }
                        
            if (info.callback != nullptr && init)
            {
                std::vector<std::string> multicastData;
                for (std::size_t i = 0; i < resVec.size(); i++)
                {
                    std::string data = onvif::xml_handle::XmlSoapReplace(resVec[i]);
                    multicastData.push_back(data);
                }
                std::cout << "[udp_multicast][callback] " << info.listenIp << " " << info.multicastIp << " " << info.port << " discovery closed!" << std::endl;
                info.callback(multicastData);
            }
        }

        void UdpMulticast::TimeoutHandle()
        {
            auto self = shared_from_this();
            timeoutCheck->expires_from_now(std::chrono::seconds(info.timeout));
            timeoutCheck->async_wait([this, self](const boost::system::error_code &error)
                                     { 
                            boost::ignore_unused(error);
                            Close(); });
        }

        void UdpMulticast::Receive()
        {
            if (stop)
            {
                return;
            }

            socket->async_receive_from(
                boost::asio::buffer(buffer), *multicastEndpoint,
                [this](boost::system::error_code ec, std::size_t length)
                {
                    if (stop)
                    {
                        return;
                    }
                    if (ec)
                    {
                        std::cerr << "[udp_multicast] [" << __LINE__ << "] " << ec.what() << std::endl;
                        // Close();
                        return;
                    }
                    std::string data(buffer.data());
                    buffer.fill(0);
                    resVec.push_back(data);
                    Receive();
                });
        }

        void UdpMulticast::SendTo()
        {
            if (socket->is_open())
            {
                socket->async_send_to(
                    boost::asio::buffer(info.body), *multicastEndpoint,
                    [this](boost::system::error_code ec, std::size_t /*length*/)
                    {
                        if (!ec)
                        {
                            Receive();
                        }
                        else
                        {
                            std::cerr << "[udp_multicast][" << __FUNCTION__ << "][" << __LINE__ << "][ERROR]send error!" << ec.message() << std::endl;
                            Close();
                            return;
                        }
                    });
            }
            else
            {
                std::cerr << "[udp_multicast][" << __FUNCTION__ << "][" << __LINE__ << "][ERROR]socket is not open !" << std::endl;
                Close();
                return;
            }
        }
    }
}