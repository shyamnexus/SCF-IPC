#pragma once

#include <boost/asio/io_context.hpp>
#include <cstddef>
#include <string>
#include <thread>
#ifdef _WIN32
#include <processthreadsapi.h>
#include <wchar.h>
#else
#include <sys/prctl.h>
#endif

namespace sl {

namespace executor {

namespace _detail {

class threaded_base {
  boost::asio::io_context _ioc;

 public:
  threaded_base(const std::string& thread_name,
                std::size_t num_threads) noexcept
      : _ioc{num_threads == 1 ? 1 : -1} {
    new_executor().on_work_started();

    auto f = [thread_name, this]() noexcept {
      const char* str = thread_name.c_str();
#ifdef _WIN32
      std::mbstate_t state{};
      wchar_t wstr[16]{};
      (void)::mbsrtowcs_s(nullptr, wstr, &str, 15, &state);
      (void)::SetThreadDescription(GetCurrentThread(), wstr);
#else
      (void)::prctl(PR_SET_NAME, str);
#endif
      _ioc.run();
    };

    while (num_threads--) std::thread{f}.detach();
  }

  boost::asio::io_context::executor_type new_executor() noexcept {
    return _ioc.get_executor();
  }
};

}  // namespace _detail

class single_threaded : public _detail::threaded_base {
 public:
  single_threaded(const std::string& thread_name) noexcept
      : threaded_base{thread_name, 1} {}
};

}  // namespace executor

}  // namespace sl

#define SL_EXECUTOR_SINGLE_THREADED(thread_name)          \
  inline auto new_executor() noexcept {                   \
    static sl::executor::single_threaded s(#thread_name); \
    return s.new_executor();                              \
  }
