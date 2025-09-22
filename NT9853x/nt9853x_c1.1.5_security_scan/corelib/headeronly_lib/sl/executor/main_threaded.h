#pragma once

#include <boost/asio/io_context.hpp>

namespace sl {

namespace executor {

inline auto& main_threaded() noexcept {
  static class _ {
    boost::asio::io_context _ioc{1};

   public:
    boost::asio::io_context::executor_type new_executor() noexcept {
      return _ioc.get_executor();
    }

    void run(bool on_work_started = true) noexcept {
      if (on_work_started) _ioc.get_executor().on_work_started();
      _ioc.run();
    }
  } s;
  return s;
}

}  // namespace executor

}  // namespace sl

#define SL_EXECUTOR_MAIN_THREADED()                      \
  inline auto new_executor() noexcept {                  \
    return sl::executor::main_threaded().new_executor(); \
  }
