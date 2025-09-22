#pragma once

#include <sl/pp/for_each_i_m.h>

#include <boost/preprocessor/facilities/is_empty.hpp>
#include <boost/preprocessor/if.hpp>
#include <boost/preprocessor/seq/for_each_i.hpp>
#include <boost/preprocessor/tuple/eat.hpp>
#include <boost/preprocessor/variadic/to_seq.hpp>

#define SL_PP_VARIADIC_FOR_EACH_I(macro, data, ...)                   \
  BOOST_PP_IIF(BOOST_PP_IS_EMPTY(__VA_ARGS__), BOOST_PP_TUPLE_EAT(3), \
               BOOST_PP_SEQ_FOR_EACH_I)                               \
  (SL_PP_FOR_EACH_I_M, (macro, data), BOOST_PP_VARIADIC_TO_SEQ(__VA_ARGS__))
