#pragma once

#include <boost/asio/ip/udp.hpp>

namespace sl {

namespace executor {

namespace udp {

template <class Executor>
using socket =
    boost::asio::basic_datagram_socket<boost::asio::ip::udp, Executor>;

template <class Executor>
using resolver =
    boost::asio::ip::basic_resolver<boost::asio::ip::udp, Executor>;

}  // namespace udp

}  // namespace executor

}  // namespace sl