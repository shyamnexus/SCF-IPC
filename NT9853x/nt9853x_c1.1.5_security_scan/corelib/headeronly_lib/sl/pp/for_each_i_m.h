#pragma once

#include <boost/preprocessor/tuple/elem.hpp>

#define SL_PP_FOR_EACH_I_M(_, md, i, e) \
  BOOST_PP_TUPLE_ELEM(0, md)(BOOST_PP_TUPLE_ELEM(1, md), i, e)
