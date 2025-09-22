#pragma once
#include <boost/asio.hpp>
#include <sl/std/functional>
#include <thread>
#ifndef _WIN32
#include <sys/prctl.h>
#endif

#define MAX_DELAY_TIME 1000
#define TIMER_UNIT 20
#define MAX_TIME_COUNT 50
#define MAX_RECEIVE_COUNT 50
#define MULTICAST_LISTEN_PORT 9555
#define MULTICAST_ADDR "239.255.255.250"
#define MULTICAST_ADDR_ipv6 "ff02::fff3"

inline boost::asio::io_context& get_context() {
  static boost::asio::io_context context;
  static std::thread s([]() {
    context.get_executor().on_work_started();
#ifndef _WIN32
    prctl(PR_SET_NAME, (unsigned long)"multicast");
#endif
    context.run();
  });
  return context;
}

#define THREAD_ENSURE(...)                                          \
  if (!get_context().get_executor().running_in_this_thread()) {     \
    boost::asio::post(get_context(), std::bind(__VA_ARGS__)); \
    return;                                                         \
  }
