#pragma once

#include <sl/scope_exit.h>

#include <cstdlib>
#include <new>
#include <sl/std/functional>
#include <sl/std/type_traits>
#include <utility>

namespace sl {

namespace _function_detail {

struct storage {
  char data[sizeof(void*) * 4];

  void* get() noexcept { return data; }

  template <class T>
  T* get() noexcept {
    return static_cast<T*>(get());
  }
};

template <class F, bool>
struct manager {
  template <class _>
  static void init(storage& s, _&& f) noexcept {
    ::new (s.get()) F(std::forward<_>(f));
  }

  static void destroy(storage& s) noexcept { s.get<F>()->~F(); }

  template <bool M, class R, class... Args>
  static std::enable_if_t<M, R> invoke(storage& s, Args&&... args) noexcept {
    return std::invoke(std::move(*s.get<F>()), std::forward<Args>(args)...);
  }

  template <bool M, class R, class... Args>
  static std::enable_if_t<!M, R> invoke(storage& s, Args&&... args) noexcept {
    return std::invoke(*s.get<F>(), std::forward<Args>(args)...);
  }
};

template <class F>
struct manager<F, false> {
  template <class _>
  static void init(storage& s, _&& f) noexcept {
    *s.get<F*>() = new F(std::forward<_>(f));
  }

  static void destroy(storage& s) noexcept { delete *s.get<F*>(); }

  template <bool M, class R, class... Args>
  static std::enable_if_t<M, R> invoke(storage& s, Args&&... args) noexcept {
    return std::invoke(std::move(**s.get<F*>()), std::forward<Args>(args)...);
  }

  template <bool M, class R, class... Args>
  static std::enable_if_t<!M, R> invoke(storage& s, Args&&... args) noexcept {
    return std::invoke(**s.get<F*>(), std::forward<Args>(args)...);
  }
};

constexpr auto alignment = 8;
static_assert(sizeof(void*) <= alignment && alignof(void*) <= alignment &&
                  (alignment % alignof(void*) == 0),
              "");

template <class _, class F = std::decay_t<_>>
using manager_t =
    manager<F, sizeof(F) <= sizeof(storage) && alignof(F) <= alignment &&
                   (alignment % alignof(F) == 0)>;

template <class F>
struct not_function {
  using type = void;
};

template <bool M, class R, class... Args>
class function;

template <bool M, class R, class... Args>
struct not_function<function<M, R, Args...>> {};

template <class F>
struct not_function<std::reference_wrapper<F>> {};

template <class _, class F = std::decay_t<_>>
using not_function_t = typename not_function<F>::type;

template <bool M, class R, class... Args>
class alignas(alignment) function {
  storage _storage;
  void (*_destroy)(storage&);
  R (*_invoke)(storage&, Args&&...);

  template <class F>
  void _init(F&& f) noexcept {
    using manager = manager_t<F>;
    manager::init(_storage, std::forward<F>(f));
    _destroy = &manager::destroy;
    _invoke = &manager::template invoke<M, R, Args...>;
  }

  void _move_init(function& f) noexcept {
    if (f._destroy) {
      _storage = f._storage;
      _destroy = f._destroy;
      _invoke = f._invoke;
      f._destroy = nullptr;
    } else
      _destroy = nullptr;
  }

  void _try_destroy() noexcept {
    if (_destroy) _destroy(_storage);
  }

  void _try_destroy_clear() noexcept {
    if (_destroy) {
      _destroy(_storage);
      _destroy = nullptr;
    }
  }

  void _abort_if_empty() noexcept {
    if (_destroy == nullptr) std::abort();
  }

 public:
  function(decltype(nullptr) = nullptr) noexcept : _destroy{nullptr} {}

  template <class F, class = not_function_t<F>>
  function(F&& f) noexcept {
    _init(std::forward<F>(f));
  }

  function(function&& f) noexcept { _move_init(f); }

  function& operator=(decltype(nullptr)) noexcept {
    _try_destroy_clear();
    return *this;
  }

  template <class F, class = not_function_t<F>>
  function& operator=(F&& f) noexcept {
    _try_destroy();
    _init(std::forward<F>(f));
    return *this;
  }

  function& operator=(function&& f) noexcept {
    if (&f != this) {
      _try_destroy();
      _move_init(f);
    }
    return *this;
  }

  ~function() noexcept { _try_destroy(); }

  explicit operator bool() const noexcept { return _destroy != nullptr; }

  template <bool B = M>
  std::enable_if_t<B, R> operator()(Args... args) && noexcept {
    _abort_if_empty();
    SL_SCOPE_EXIT { _try_destroy_clear(); };
    return _invoke(_storage, std::forward<Args>(args)...);
  }

  template <bool B = M>
  std::enable_if_t<!B, R> operator()(Args... args) & noexcept {
    _abort_if_empty();
    return _invoke(_storage, std::forward<Args>(args)...);
  }
};

template <class>
struct traits;

template <class R, class... Args>
struct traits<R(Args...)> {
  using type = function<false, R, Args...>;
};

template <class R, class... Args>
struct traits<R(Args...) &&> {
  using type = function<true, R, Args...>;
};

}  // namespace _function_detail

template <class S>
using function = typename _function_detail::traits<S>::type;

}  // namespace sl