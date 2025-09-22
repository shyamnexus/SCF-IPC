#pragma once

#include <boost/preprocessor/iteration/local.hpp>
#include <boost/preprocessor/repetition/enum_params.hpp>
#include <boost/preprocessor/repetition/enum_binary_params.hpp>
#include <boost/preprocessor/repetition/enum_trailing_params.hpp>
#include <boost/preprocessor/repetition/enum_trailing_binary_params.hpp>
#include <boost/preprocessor/repetition/repeat.hpp>

#define HL_PP_ENUM_PARAMS(n, data) BOOST_PP_REPEAT(n, __HL_PP_ENUM_PARAMS_I, data)
#define __HL_PP_ENUM_PARAMS_I(z, n, data) data##n
#define HL_PP_ENUM_TEMPLATE(n, data) BOOST_PP_IF(n, __HL_PP_ENUM_TEMPLATE_I, BOOST_PP_TUPLE_EAT(2))(n, data)
#define __HL_PP_ENUM_TEMPLATE_I(n, data) template <BOOST_PP_ENUM_PARAMS(n, data) >
#define HL_PP_VARIADIC_ELEM_0(e0, ...) e0