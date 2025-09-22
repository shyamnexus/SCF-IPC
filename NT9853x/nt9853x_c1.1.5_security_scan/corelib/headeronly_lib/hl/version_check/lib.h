#pragma once

#include <hl/singleton.h>

#define HL_VERSION_CHECK_JOIN(a, b) HL_VERSION_CHECK_JOIN_I(a, b)
#define HL_VERSION_CHECK_JOIN_I(a, b) HL_VERSION_CHECK_JOIN_II(a, b)
#define HL_VERSION_CHECK_JOIN_II(a, b) a##b

#define HL_VERSION_CHECK_JOIN3(a, b, c) \
	HL_VERSION_CHECK_JOIN(HL_VERSION_CHECK_JOIN(a, b), c)
#define HL_VERSION_CHECK_JOIN4(a, b, c, d) \
	HL_VERSION_CHECK_JOIN(HL_VERSION_CHECK_JOIN3(a, b, c), d)
#define HL_VERSION_CHECK_JOIN5(a, b, c, d, e) \
	HL_VERSION_CHECK_JOIN(HL_VERSION_CHECK_JOIN4(a, b, c, d), e)

#ifdef HL_COMPILER_PLATFORM
#define HL_COMPILER_PLATFORM_VERSION(lib_version) \
	HL_VERSION_CHECK_JOIN3(lib_version, _, HL_COMPILER_PLATFORM)
#else
#define HL_COMPILER_PLATFORM_VERSION(lib_version) lib_version
#endif

#define HL_VERSION_CHECK_LIB(lib_version) \
	HL_VERSION_CHECK_LIB_I(HL_COMPILER_PLATFORM_VERSION(lib_version))

#define HL_VERSION_CHECK_LIB_I(lib_version) \
 \
namespace hl \
{ \
	namespace version_check \
	{ \
		struct lib_version \
		{ \
			lib_version(); \
 \
			static void instance() \
			{ \
				singleton<lib_version>::instance(); \
			} \
		}; \
	} \
}
