#pragma once

#include <sl/std/functional>
#include <utility>

namespace sl {

  constexpr class {
    struct _ {
      template <class F, class... Args>
      void operator()(F&& f, Args&&... args) const noexcept {
        std::invoke(std::move(f), std::forward<Args>(args)...);
      }
    };

  public:
    template <class... Args>
    auto operator()(Args&&... args) const noexcept {
      return std::bind_front(_{},
        std::bind_front(std::forward<Args>(args)...));
    }
  }bind_front_move;

}  // namespace sl