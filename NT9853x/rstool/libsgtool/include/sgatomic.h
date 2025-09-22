#ifndef SGATOMIC_H
#define SGATOMIC_H

#define SG_USE_ATOMIC_REF

#if defined(SG_USE_ATOMIC_REF)

#include <sgstaticassert.h>

#if !defined(ARCH_ARM_V8)
SG_STATIC_ASSERT_X(sizeof(long) != 8, "Arch error, please use '-DARCH_ARM_V8' !");
#endif

#if defined(ARCH_ARM_V8)
#include <sgatomic_cxx11.h>
#elif defined(ARCH_ARM_V7) || defined(ARCH_ARM_V6)
#include <sgatomic_armv6.h>
#elif defined(ARCH_ARM_V5)
#include <sgatomic_armv5.h>
#else
#error "Please define arch of chip !!!"
#endif

#  define Q_BASIC_ATOMIC_INITIALIZER(a) { (a) }

#else

#define SGAtomicInt int
#define Q_BASIC_ATOMIC_INITIALIZER(a)   a
#endif

#endif // SGATOMIC_H
