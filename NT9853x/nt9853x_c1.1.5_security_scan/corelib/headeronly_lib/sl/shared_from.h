#pragma once

#include <sl/std/type_traits>
#include <utility>

namespace sl {

template <class T, class = void>
struct shared_from_this : std::false_type {};

template <class T>
struct shared_from_this<
    T, sl::void_t<decltype(std::declval<T>().shared_from_this())>>
    : std::true_type {};

constexpr struct {
  template <class T, class = std::enable_if_t<!sl::shared_from_this<T>::value>>
  T* operator()(T* t) const noexcept {
    return t;
  }

  template <class T, class = std::enable_if_t<sl::shared_from_this<T>::value>>
  auto operator()(T* t) const noexcept {
    return t->shared_from_this();
  }
} shared_from;

}  // namespace sl