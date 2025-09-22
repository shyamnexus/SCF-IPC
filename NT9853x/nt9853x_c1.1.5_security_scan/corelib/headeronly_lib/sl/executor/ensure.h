#pragma once

#include <sl/executor/post.h>
#include <sl/pp/variadic_for_each_i.h>
#include <sl/shared_from.h>

#include <boost/preprocessor/cat.hpp>
#include <boost/preprocessor/comma_if.hpp>

#define SL_EXECUTOR_ENSURE_MF(mf, ...)                                        \
  if (!_executor.running_in_this_thread()) {                                  \
    boost::asio::post(                                                        \
        _executor, [SL_PP_VARIADIC_FOR_EACH_I(_SL_EXECUTOR_ENSURE_MF_CAPTURE, \
                                              _, __VA_ARGS__) _ =             \
                        sl::shared_from(this)]() mutable noexcept {           \
          _->mf(SL_PP_VARIADIC_FOR_EACH_I(_SL_EXECUTOR_ENSURE_MF_ARGS, _,     \
                                          __VA_ARGS__));                      \
        });                                                                   \
    return;                                                                   \
  }

#define _SL_EXECUTOR_ENSURE_MF_CAPTURE(_, i, e) \
  BOOST_PP_CAT(_, i) = std::move(e),
#define _SL_EXECUTOR_ENSURE_MF_ARGS(_, i, e) \
  BOOST_PP_COMMA_IF(i) std::move(BOOST_PP_CAT(_, i))

#define SL_EXECUTOR_ENSURE_F(ex, f, ...)                  \
  if (!ex.running_in_this_thread()) {                     \
    return sl::executor::post_move(ex, f, ##__VA_ARGS__); \
  }
