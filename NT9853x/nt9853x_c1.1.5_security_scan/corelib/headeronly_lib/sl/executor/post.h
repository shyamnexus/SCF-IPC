#pragma once

#include <boost/asio/post.hpp>
#include <sl/std/functional>
#include <utility>

namespace sl {

namespace executor {

template <class Executor, class F>
inline void _post(Executor&& ex, F&& f) noexcept {
  boost::asio::post(
      std::forward<Executor>(ex),
      [f = std::forward<F>(f)]() mutable noexcept { std::move(f)(); });
}

constexpr struct {
  template <class Executor, class... Args>
  void operator()(Executor&& ex, Args&&... args) const noexcept {
    sl::executor::_post(std::forward<Executor>(ex),
         std::bind_front(std::forward<Args>(args)...));
  }
} post;

constexpr struct {
  template <class Executor, class... Args>
  void operator()(Executor&& ex, Args&&... args) const noexcept {
    sl::executor::_post(std::forward<Executor>(ex), std::bind_front(std::move(args)...));
  }
} post_move;

}  // namespace executor

}  // namespace sl