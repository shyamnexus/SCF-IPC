#pragma once

#include <boost/asio/basic_waitable_timer.hpp>
#include <chrono>

namespace sl {

namespace executor {

template <class Executor>
using steady_timer = boost::asio::basic_waitable_timer<
    std::chrono::steady_clock,
    boost::asio::wait_traits<std::chrono::steady_clock>, Executor>;

}

}  // namespace sl