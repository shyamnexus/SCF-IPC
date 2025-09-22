#pragma once

#include <sl/pp/for_each_i_m.h>

#include <boost/preprocessor/cat.hpp>
#include <boost/preprocessor/seq/for_each_i.hpp>

#define SL_PP_TUPLE_SEQ_FOR_EACH_I(macro, data, seq) \
  BOOST_PP_SEQ_FOR_EACH_I(                           \
      SL_PP_FOR_EACH_I_M, (macro, data),             \
      BOOST_PP_CAT(_SL_PP_TUPLE_SEQ_FOR_EACH_I_0 seq, _END))

#define _SL_PP_TUPLE_SEQ_FOR_EACH_I_0(...) \
  ((__VA_ARGS__)) _SL_PP_TUPLE_SEQ_FOR_EACH_I_1
#define _SL_PP_TUPLE_SEQ_FOR_EACH_I_1(...) \
  ((__VA_ARGS__)) _SL_PP_TUPLE_SEQ_FOR_EACH_I_0
#define _SL_PP_TUPLE_SEQ_FOR_EACH_I_0_END
#define _SL_PP_TUPLE_SEQ_FOR_EACH_I_1_END
