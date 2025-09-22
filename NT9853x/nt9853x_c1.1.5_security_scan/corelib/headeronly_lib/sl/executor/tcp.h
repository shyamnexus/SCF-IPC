#pragma once

#include <boost/asio/ip/tcp.hpp>

namespace sl {

namespace executor {

namespace tcp {

template <class Executor>
using socket = boost::asio::basic_stream_socket<boost::asio::ip::tcp, Executor>;

template <class Executor>
using acceptor =
    boost::asio::basic_socket_acceptor<boost::asio::ip::tcp, Executor>;

template <class Executor>
using resolver =
    boost::asio::ip::basic_resolver<boost::asio::ip::tcp, Executor>;

}  // namespace tcp

}  // namespace executor

}  // namespace sl