#pragma once

#ifdef __has_cpp_attribute
#if __has_cpp_attribute(nodiscard)
#define SL_NODISCARD [[nodiscard]]
#endif
#endif

#ifndef SL_NODISCARD
#ifdef __GNUC__
#define SL_NODISCARD __attribute__((warn_unused_result))
#else
#define SL_NODISCARD
#endif
#endif
