#pragma once

#include <utility>

namespace sl {

constexpr class {
  template <class F>
  struct _ {
    F f;
    ~_() noexcept { f(); }
  };

 public:
  template <class F>
  _<F> operator=(F&& f) const noexcept {
    return {std::forward<F>(f)};
  }
} _scope_exit;

}  // namespace sl

#define SL_SCOPE_EXIT                                    \
  const auto _SL_SCOPE_EXIT(_sl_scope_exit_, __LINE__) = \
      sl::_scope_exit = [&]() noexcept
#define _SL_SCOPE_EXIT(a, b) _SL_SCOPE_EXIT_I(a, b)
#define _SL_SCOPE_EXIT_I(a, b) a##b