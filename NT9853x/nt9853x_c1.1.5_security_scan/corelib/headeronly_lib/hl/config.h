#pragma once

#include <boost/config.hpp>

#ifdef __has_cpp_attribute
#	if __has_cpp_attribute(nodiscard)
#		define HL_ATTRIBUTE_NODISCARD [[nodiscard]]
#	endif
#endif

#ifndef HL_ATTRIBUTE_NODISCARD
#	ifdef __GNUC__
#		define HL_ATTRIBUTE_NODISCARD __attribute__((warn_unused_result))
#	else
#		define HL_ATTRIBUTE_NODISCARD
#	endif
#endif