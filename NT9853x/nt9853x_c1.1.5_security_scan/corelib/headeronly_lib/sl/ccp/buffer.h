#pragma once

#include <cstddef>
#include <sl/std/type_traits>
#include <string>
#include <utility>

namespace sl {

namespace ccp {

namespace _buffer_detail {

template <class T, class = void>
struct object_size : std::integral_constant<std::size_t, sizeof(T)> {};

template <class T>
struct object_size<T, std::remove_cv_t<T>>
    : std::integral_constant<std::size_t, 0> {};

template <class T, bool M, class E = std::remove_pointer_t<T>>
using is_data_pointer =
    std::bool_constant < std::is_pointer<T>::value &&
    (!M || !std::is_const<E>::value) && object_size<E>::value<2>;

template <class T, bool M = false, class = std::true_type>
struct has_mf_data : std::false_type {};

template <class T, bool M>
struct has_mf_data<
    T, M, typename is_data_pointer<decltype(std::declval<T>().data()), M>::type>
    : std::true_type {};

#if defined(__GNUC__) && __cplusplus < 201703L || defined(_MSC_VER) && !_HAS_CXX17 

template <class T>
struct has_mf_data<
    T, true,
    std::bool_constant<
        std::is_same<std::remove_cvref_t<T>, std::string>::value &&
        !std::is_const<std::remove_reference_t<T>>::value>> : std::true_type {};

#endif  // __GNUC__ == 4

template <class T, class = std::size_t>
struct has_mf_size : std::false_type {};

template <class T>
struct has_mf_size<T, decltype(std::size_t{std::declval<T>().size()})>
    : std::true_type {};

template <class T, bool M = false>
using is_buffer = std::conjunction<has_mf_data<T, M>, has_mf_size<T>>;

template <class T, class = void>
struct has_mf_resize : std::false_type {};

template <class T>
struct has_mf_resize<
    T, sl::void_t<decltype(std::declval<T>().resize(std::size_t{}))>>
    : std::true_type {};

}  // namespace _buffer_detail

template <class T>
using is_const_buffer = _buffer_detail::is_buffer<T>;
template <class T>
using require_const_buffer = std::enable_if_t<is_const_buffer<T>::value>;

template <class T>
using is_mutable_buffer = _buffer_detail::is_buffer<T, true>;
template <class T>
using require_mutable_buffer = std::enable_if_t<is_mutable_buffer<T>::value>;

template <class T>
using is_resizable_buffer =
    std::conjunction<is_mutable_buffer<T>, _buffer_detail::has_mf_resize<T>>;
template <class T>
using require_resizable_buffer =
    std::enable_if_t<is_resizable_buffer<T>::value>;

}  // namespace ccp

}  // namespace sl
