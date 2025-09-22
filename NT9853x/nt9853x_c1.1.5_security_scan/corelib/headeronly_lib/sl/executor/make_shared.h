#pragma once

#include <sl/shared_from.h>

#include <memory>
#include <utility>

namespace sl {

namespace executor {

template <template <class...> class T, class Executor, class... Args>
inline auto make_shared(Executor ex, Args&&... args) noexcept {
  static_assert(sl::shared_from_this<T<Executor>>::value, "");
  return std::make_shared<T<Executor>>(std::move(ex),
                                       std::forward<Args>(args)...);
}

}  // namespace executor

}  // namespace sl
