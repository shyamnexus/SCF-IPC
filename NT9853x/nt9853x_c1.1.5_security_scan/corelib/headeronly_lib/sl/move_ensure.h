#pragma once

#include <sl/pp/variadic_for_each_i.h>

#include <boost/preprocessor/comma_if.hpp>
#include <sl/std/type_traits>

namespace sl {

template <class T>
auto move_ensure(T&& t) noexcept {
  return static_cast<std::remove_cvref_t<T>&&>(t);
}

}  // namespace sl

#define SL_MOVE_ENSURE(...) \
  SL_PP_VARIADIC_FOR_EACH_I(_SL_MOVE_ENSURE, _, __VA_ARGS__)
#define _SL_MOVE_ENSURE(_, i, e) BOOST_PP_COMMA_IF(i) e = sl::move_ensure(e)