#pragma once

#include <sl/executor/single_threaded.h>

#include <boost/asio/strand.hpp>

namespace sl {

namespace executor {

class multithreaded : public _detail::threaded_base {
 public:
  using threaded_base::threaded_base;

  boost::asio::strand<boost::asio::io_context::executor_type>
  new_executor() noexcept {
    return boost::asio::make_strand(threaded_base::new_executor());
  }
};

}  // namespace executor

}  // namespace sl

#define SL_EXECUTOR_MULTITHREADED(thread_name, num_threads)          \
  inline auto new_executor() noexcept {                              \
    static sl::executor::multithreaded s(#thread_name, num_threads); \
    return s.new_executor();                                         \
  }
