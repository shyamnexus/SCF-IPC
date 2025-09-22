#pragma once

#include <hl/version_check/lib.h>

#define HL_VERSION_CHECK_LIB_IMPL(lib_version) \
	HL_VERSION_CHECK_LIB_IMPL_I(HL_COMPILER_PLATFORM_VERSION(lib_version))

#define HL_VERSION_CHECK_LIB_IMPL_I(lib_version) \
 \
namespace hl \
{ \
	namespace version_check \
	{ \
		lib_version::lib_version() \
		{ \
		} \
	} \
}
