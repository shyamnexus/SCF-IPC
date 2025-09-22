#pragma once
#include <sl/pp/tuple_seq_for_each_i.h>

#define SL_CRYPTO_METHOD_TABLE(first_elem, SEQ)  \
  SL_CRYPTO_ENUM_METHOD(first_elem, SEQ)         \
  SL_CRYPTO_GET_EVP_ID_METHOD(first_elem, SEQ)   \
  SL_CRYPTO_GET_ALGO_ID_METHOD(first_elem, SEQ)  \
  SL_CRYPTO_SUPPORT_ALGO_METHOD(first_elem, SEQ) \
  SL_CRYPTO_CHOOSED_ALGO_METHOD(first_elem, SEQ)

#define SL_CRYPTO_ENUM_METHOD(first_elem, SEQ) \
  enum { SL_PP_TUPLE_SEQ_FOR_EACH_I(SL_CRYPTO_ENUM_MACRO, first_elem, SEQ) };

#define SL_CRYPTO_GET_EVP_ID_METHOD(first_elem, SEQ)                        \
  int get_evp_id(int algo) {                                                \
    switch (algo) {                                                         \
      default:                                                              \
        return 0;                                                           \
        SL_PP_TUPLE_SEQ_FOR_EACH_I(SL_CRYPTO_GET_ID_MACRO, first_elem, SEQ) \
    }                                                                       \
  }

#define SL_CRYPTO_GET_ALGO_ID_METHOD(first_elem, SEQ)                         \
  int get_algo_type(int evp_id) {                                             \
    switch (evp_id) {                                                         \
      default:                                                                \
        return 0;                                                             \
        SL_PP_TUPLE_SEQ_FOR_EACH_I(SL_CRYPTO_GET_ALGO_MACRO, first_elem, SEQ) \
    }                                                                         \
  }

#define SL_CRYPTO_SUPPORT_ALGO_METHOD(first_elem, SEQ) \
  int support() { return 0; }

#define SL_CRYPTO_CHOOSED_ALGO_METHOD(first_elem, SEQ) \
  int choosed_algo() { return 0; }

#define SL_CRYPTO_ENUM_MACRO(data, i, elem) \
  BOOST_PP_TUPLE_ELEM(0, elem) = data + i,

#define SL_CRYPTO_GET_ID_MACRO(data, i, elem) \
  case BOOST_PP_TUPLE_ELEM(0, elem):          \
    return BOOST_PP_TUPLE_ELEM(1, elem);

#define SL_CRYPTO_GET_ALGO_MACRO(data, i, elem) \
  case BOOST_PP_TUPLE_ELEM(1, elem):            \
    return BOOST_PP_TUPLE_ELEM(0, elem);


