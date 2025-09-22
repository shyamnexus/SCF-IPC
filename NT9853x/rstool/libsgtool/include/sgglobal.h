#ifndef SGGLOBAL_H
#define SGGLOBAL_H

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/time.h>

#define SG_ALIGNOF(type)   __alignof__(type)

#define INVALID_TIMER	0

typedef signed char qint8;         /* 8 bit signed */
typedef unsigned char quint8;      /* 8 bit unsigned */
typedef short qint16;              /* 16 bit signed */
typedef unsigned short quint16;    /* 16 bit unsigned */
typedef int qint32;                /* 32 bit signed */
typedef unsigned int quint32;      /* 32 bit unsigned */
typedef long long qint64;           /* 64 bit signed */
typedef unsigned long long quint64; /* 64 bit unsigned */
typedef qint64 qlonglong;
typedef quint64 qulonglong;
typedef unsigned char uchar;
typedef unsigned short ushort;
typedef unsigned int uint;
typedef unsigned long ulong;
typedef float qreal;
typedef quint32 timer_id;
typedef struct timeval timeval;
typedef unsigned int sgargb;
typedef ushort SGUcs2;

template <int> struct __SGIntegerSize;
template <>    struct __SGIntegerSize<1> { typedef quint8  Unsigned; typedef qint8  Signed; };
template <>    struct __SGIntegerSize<2> { typedef quint16 Unsigned; typedef qint16 Signed; };
template <>    struct __SGIntegerSize<4> { typedef quint32 Unsigned; typedef qint32 Signed; };
template <>    struct __SGIntegerSize<8> { typedef quint64 Unsigned; typedef qint64 Signed; };
template <class T> struct __SGIntegerSizeOf: __SGIntegerSize<sizeof(T)> { };
typedef __SGIntegerSizeOf<void*>::Unsigned quintptr;
typedef __SGIntegerSizeOf<void*>::Signed qptrdiff;

template <typename T>
class SGTypeInfo
{
public:
    enum {
        isPointer = false,
        isComplex = true,
        isStatic = true,
        isLarge = (sizeof(T)>sizeof(void*)),
        isDummy = false
    };
};

template <typename T>
class SGTypeInfo<T*>
{
public:
    enum {
        isPointer = true,
        isComplex = false,
        isStatic = false,
        isLarge = false,
        isDummy = false
    };
};

enum {
    SG_COMPLEX_TYPE = 0,
    SG_PRIMITIVE_TYPE = 0x1,
    SG_STATIC_TYPE = 0,
    SG_MOVABLE_TYPE = 0x2,
    SG_DUMMY_TYPE = 0x4
};

#define SG_DECLARE_TYPEINFO_BODY(TYPE, FLAGS) \
class SGTypeInfo<TYPE > \
{ \
public: \
    enum { \
        isComplex = (((FLAGS) & SG_PRIMITIVE_TYPE) == 0), \
        isStatic = (((FLAGS) & (SG_MOVABLE_TYPE | SG_PRIMITIVE_TYPE)) == 0), \
        isLarge = (sizeof(TYPE)>sizeof(void*)), \
        isPointer = false, \
        isDummy = (((FLAGS) & SG_DUMMY_TYPE) != 0) \
    }; \
    static inline const char *name() { return #TYPE; } \
}

#define SG_DECLARE_TYPEINFO(TYPE, FLAGS) \
template<> \
SG_DECLARE_TYPEINFO_BODY(TYPE, FLAGS)

SG_DECLARE_TYPEINFO(bool, SG_PRIMITIVE_TYPE);
SG_DECLARE_TYPEINFO(char, SG_PRIMITIVE_TYPE);
SG_DECLARE_TYPEINFO(signed char, SG_PRIMITIVE_TYPE);
SG_DECLARE_TYPEINFO(uchar, SG_PRIMITIVE_TYPE);
SG_DECLARE_TYPEINFO(short, SG_PRIMITIVE_TYPE);
SG_DECLARE_TYPEINFO(ushort, SG_PRIMITIVE_TYPE);
SG_DECLARE_TYPEINFO(int, SG_PRIMITIVE_TYPE);
SG_DECLARE_TYPEINFO(uint, SG_PRIMITIVE_TYPE);
SG_DECLARE_TYPEINFO(long, SG_PRIMITIVE_TYPE);
SG_DECLARE_TYPEINFO(ulong, SG_PRIMITIVE_TYPE);
SG_DECLARE_TYPEINFO(qint64, SG_PRIMITIVE_TYPE);
SG_DECLARE_TYPEINFO(quint64, SG_PRIMITIVE_TYPE);
SG_DECLARE_TYPEINFO(float, SG_PRIMITIVE_TYPE);
SG_DECLARE_TYPEINFO(double, SG_PRIMITIVE_TYPE);


class SGBool
{
    bool b;

public:
    
    inline explicit SGBool(bool B) : b(B) {}
    
    inline operator const void *() const
    { return b ? static_cast<const void *>(this) : static_cast<const void *>(0); }
};


inline bool operator==(SGBool b1, bool b2) { return !b1 == !b2; }

inline bool operator==(bool b1, SGBool b2) { return !b1 == !b2; }

inline bool operator==(SGBool b1, SGBool b2) { return !b1 == !b2; }
/*!

*/
inline bool operator!=(SGBool b1, bool b2) { return !b1 != !b2; }
/*!
    \overload
    \relates SGBool

*/
inline bool operator!=(bool b1, SGBool b2) { return !b1 != !b2; }
/*!
    \overload
    \relates SGBool

*/
inline bool operator!=(SGBool b1, SGBool b2) { return !b1 != !b2; }

template <typename T>
static inline T sgAbs(const T &t) { return t >= 0 ? t : -t; }


/*!
 */
static inline int sgRound(qreal d)
{ return d >= qreal(0.0) ? int(d + qreal(0.5)) : int(d - int(d-1) + qreal(0.5)) + int(d-1); }

/*!
 */
static inline qint64 sgRound64(qreal d)
{ return d >= qreal(0.0) ? qint64(d + qreal(0.5)) : qint64(d - qreal(qint64(d-1)) + qreal(0.5)) + qint64(d-1); }

/*!
 */
template <typename T>
static inline const T &sgMin(const T &a, const T &b) { return (a < b) ? a : b; }

/*!
 */
template <typename T>
static inline const T &sgMax(const T &a, const T &b) { return (a < b) ? b : a; }

/*!
 */
template <typename T>
static inline const T &rsBound(const T &min, const T &val, const T &max)
{ return sgMax(min, sgMin(max, val)); }

/*!
 */
template <typename T>
inline void sgSwap(T &value1, T &value2)
{
    const T t = value1;
    value1 = value2;
    value2 = t;
}

/*!
 */
static inline uchar alpha(sgargb argb)
{
    return argb >> 24;
}

/*!
 */
static inline uchar red(sgargb argb)
{
    return (argb >> 16) & 0xff;
}

/*!
 */
static inline uchar green(sgargb argb)
{
    return (argb >> 8) & 0xff;
}

/*!
 */
static inline uchar blue(sgargb argb)
{
    return argb & 0xff;
}

/*!
 */
static inline bool sgFuzzyCompare(double p1, double p2)
{
    return (sgAbs(p1 - p2) <= 0.000000000001 * sgMin(sgAbs(p1), sgAbs(p2)));
}

/*!
 */
static inline bool sgFuzzyCompare(float p1, float p2)
{
    return (sgAbs(p1 - p2) <= 0.00001f * sgMin(sgAbs(p1), sgAbs(p2)));
}

/*!
 */
static inline bool sgFuzzyIsNull(double d)
{
    return sgAbs(d) <= 0.000000000001;
}

/*!
 */
static inline bool sgFuzzyIsNull(float f)
{
    return sgAbs(f) <= 0.00001f;
}

/*!
 */
static inline bool isBigEndian()
{
    short word = 0x0001;

    if((*(char *)& word) != 0x01 )
        return true;

    return false;
}

/*!
 */
static inline ushort flipWORD( ushort in )
{
    return ( (in >> 8) | (in << 8) );
}

/*!
 */
static inline uint flipDWORD( uint in )
{
    return ( ((in&0xFF000000)>>24) | ((in&0x000000FF)<<24) |
          ((in&0x00FF0000)>>8 ) | ((in&0x0000FF00)<<8 ) );
}

static inline bool sgIsNull(double d)
{
    union U {
        double d;
        quint64 u;
    };
    U val;
    val.d = d;
    return val.u == quint64(0);
}

static inline bool sgIsNull(float f)
{
    union U {
        float f;
        quint32 u;
    };
    U val;
    val.f = f;
    return val.u == 0u;
}

/*!
 */
static inline bool isCharacter(uchar ch)
{
    return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z');
}

/*!
 */
static inline bool isOdd(quint32 v)
{ return v & 0x1; }

/*!
 */
static inline void sg_set_bit(uchar *bits, int offset)
{ bits[offset >> 0x3] |= 0x1 << (offset & 0x7); }

/*!
 */
static inline void sg_clear_bit(uchar *bits, int offset)
{ bits[offset >> 0x3] &= ~(0x1 << (offset & 0x7)); }

/*!
 */
static inline bool sg_bit_isset(const uchar *bits, int offset)
{ return bits[offset >> 0x3] & (0x1 << (offset & 0x7)); }

/*!
 */
static inline void sg_set_bit(quint32 *bits, int offset)
{ bits[offset >> 0x5] |= 0x1 << (offset & 0x1f); }

/*!
 */
static inline void sg_clear_bit(quint32 *bits, int offset)
{ bits[offset >> 0x5] &= ~(0x1 << (offset & 0x1f)); }

/*!
 */
static inline bool sg_bit_isset(const quint32 *bits, int offset)
{ return bits[offset >> 0x5] & (0x1 << (offset & 0x1f)); }


#define EINTR_LOOP(var, cmd)                    \
    do {                                        \
        var = cmd;                              \
    } while (var == -1 && errno == EINTR)

/*!
 */
static inline qint64 sg_safe_read(int fd, void *data, qint64 maxlen)
{
    qint64 ret = 0;
    EINTR_LOOP(ret, read(fd, data, maxlen));
    return ret;
}

/*!
 */
static inline qint64 sg_safe_write(int fd, const void *data, qint64 len)
{
    qint64 ret = 0;
    EINTR_LOOP(ret, write(fd, data, len));
    return ret;
}

/*!
 *  Internal operator functions for timevals
 */
static inline timeval &normalizedTimeval(timeval &t)
{
    while (t.tv_usec > 1000000l) {
        ++t.tv_sec;
        t.tv_usec -= 1000000l;
    }
    while (t.tv_usec < 0l) {
        --t.tv_sec;
        t.tv_usec += 1000000l;
    }
    return t;
}

/*!
 */
static inline bool operator<(const timeval &t1, const timeval &t2)
{ return t1.tv_sec < t2.tv_sec || (t1.tv_sec == t2.tv_sec && t1.tv_usec < t2.tv_usec); }

/*!
 */
static inline bool operator==(const timeval &t1, const timeval &t2)
{ return t1.tv_sec == t2.tv_sec && t1.tv_usec == t2.tv_usec; }

/*!
 */
static inline timeval &operator+=(timeval &t1, const timeval &t2)
{
    t1.tv_sec += t2.tv_sec;
    t1.tv_usec += t2.tv_usec;
    return normalizedTimeval(t1);
}

/*!
 */
static inline timeval operator+(const timeval &t1, const timeval &t2)
{
    timeval tmp;
    tmp.tv_sec = t1.tv_sec + t2.tv_sec;
    tmp.tv_usec = t1.tv_usec + t2.tv_usec;
    return normalizedTimeval(tmp);
}

/*!
 */
static inline timeval operator-(const timeval &t1, const timeval &t2)
{
    timeval tmp;
    tmp.tv_sec = t1.tv_sec - (t2.tv_sec - 1);
    tmp.tv_usec = t1.tv_usec - (t2.tv_usec + 1000000);
    return normalizedTimeval(tmp);
}

/*!
 */
static inline timeval operator*(const timeval &t1, int mul)
{
    timeval tmp;
    tmp.tv_sec = t1.tv_sec * mul;
    tmp.tv_usec = t1.tv_usec * mul;
    return normalizedTimeval(tmp);
}

class SGFlag
{
    int i;
public:
    inline SGFlag(int i);
    inline operator int() const { return i; }
};

inline SGFlag::SGFlag(int ai) : i(ai) {}


template<typename T>
class SGFlags
{
    typedef void** Zero;

public:
    typedef T enum_type;
    inline SGFlags(const SGFlags &f) : _f(f._f) {}
    inline SGFlags(T f) : _f(f) {}
    inline SGFlags(int f) : _f(f) {}
    inline SGFlags(Zero = 0) : _f(0) {}
    inline SGFlags(SGFlag f) : _f(f) {}
    inline SGFlags &operator=(const SGFlags &f) { _f = f._f; return *this; }
    inline SGFlags &operator&=(int mask) { _f &= mask; return *this; }
    inline SGFlags &operator&=(uint mask) { _f &= mask; return *this; }
    inline SGFlags &operator|=(SGFlags f) { _f |= f._f; return *this; }
    inline SGFlags &operator|=(T f) { _f |= f; return *this; }
    inline SGFlags &operator^=(SGFlags f) { _f ^= f._f; return *this; }
    inline SGFlags &operator^=(T f) { _f ^= f; return *this; }
    inline operator int() const { return _f; }
    inline SGFlags operator|(SGFlags f) const { return SGFlags(T(_f | f._f)); }
    inline SGFlags operator|(T f) const { return SGFlags(T(_f | f)); }
    inline SGFlags operator^(SGFlags f) const { return SGFlags(T(_f ^ f._f)); }
    inline SGFlags operator^(T f) const { return SGFlags(T(_f ^ f)); }
    inline SGFlags operator&(int mask) const { return SGFlags(T(_f & mask)); }
    inline SGFlags operator&(uint mask) const { return SGFlags(T(_f & mask)); }
    inline SGFlags operator&(T f) const { return SGFlags(T(_f & f)); }
    inline SGFlags operator~() const { return SGFlags(T(~_f)); }
    inline bool operator!() const { return !_f; }
    inline bool testFlag(T f) const { return (_f & f) == f && (f != 0 || _f == int(f) ); }

private:
    uint _f;
};

#define SG_DECLARE_FLAGS(Flags, T)\
typedef SGFlags<T> Flags;

#define SG_UNUSED(x) (void)x;
#define SG_ASSERT(cond)
#define SG_DISABLE_COPY(Class) \
    Class(const Class &); \
    Class &operator=(const Class &);

/*!


 */
static inline void *sgMalloc(size_t size)
{
    return ::malloc(size);
}

/*!

 */
static inline void sgFree(void *ptr)
{
    ::free(ptr);
}

/*!

 */
static inline void *sgRealloc(void *ptr, size_t size)
{
    return ::realloc(ptr, size);
}

/*!


 */
static inline void *sgReallocAligned(void *pOld, size_t newSize, size_t oldSize,
                                     size_t aligedSize)
{
    SG_UNUSED(oldSize);

    void *pReal = pOld ? static_cast<void **>(pOld)[-1] : 0;
    if (aligedSize <= sizeof(void *)) {
        void **pNew = static_cast<void **>(realloc(pReal, newSize + sizeof(void*)));
        if (!pNew)
            return 0;

        if (pNew == pReal)
            return pOld;

        *pNew = pNew;
        return pNew + 1;
    }

    pReal = realloc(pReal, newSize + aligedSize);
    if (!pReal)
        return 0;

    quintptr faked = reinterpret_cast<quintptr>(pReal) + aligedSize;
    faked &= ~(aligedSize - 1);

    void **faked_ptr = reinterpret_cast<void **>(faked);
    faked_ptr[-1] = pReal;

    return faked_ptr;
}

/*!

 */
static inline void *sgMallocAligned(size_t size, size_t alignment)
{
    return sgReallocAligned(0, size, 0, alignment);
}

/*!

 */
static inline void sgFreeAligned(void *ptr)
{
    if (!ptr)
        return;
		
    void **ptr2 = (void **)(ptr);
    free(ptr2[-1]);
}

template <typename T>
static inline void sg_quick_copy(T *dst, const T *src, int count)
{
    if (count <= 0)
        return;

    int n = (count + 7) / 8;
    switch (count & 0x07)
    {
    case 0: do { *dst++ = *src++;
    case 7:      *dst++ = *src++;
    case 6:      *dst++ = *src++;
    case 5:      *dst++ = *src++;
    case 4:      *dst++ = *src++;
    case 3:      *dst++ = *src++;
    case 2:      *dst++ = *src++;
    case 1:      *dst++ = *src++;
    } while (--n > 0);
    }
}

template <typename T>
static inline void sg_quick_copy_inverse(T *dst, const T *src, int count)
{
    if (count <= 0)
        return;

    dst += count;
    src += count;
    int n = (count + 7) / 8;
    switch (count & 0x07)
    {
    case 0: do { *--dst = *--src;
    case 7:      *--dst = *--src;
    case 6:      *--dst = *--src;
    case 5:      *--dst = *--src;
    case 4:      *--dst = *--src;
    case 3:      *--dst = *--src;
    case 2:      *--dst = *--src;
    case 1:      *--dst = *--src;
    } while (--n > 0);
    }
}

template <typename T>
static inline void sg_quick_fill(T *dst, T val, int count)
{
    int n = (count + 7) / 8;
    switch (count & 0x07)
    {
    case 0: do { *dst++ = val;
    case 7:      *dst++ = val;
    case 6:      *dst++ = val;
    case 5:      *dst++ = val;
    case 4:      *dst++ = val;
    case 3:      *dst++ = val;
    case 2:      *dst++ = val;
    case 1:      *dst++ = val;
    } while (--n > 0);
    }
}

template <typename T>
static inline void sg_quick_move(T *dst, const T *src, int count)
{
    if (dst < src)
        sg_quick_copy(dst, src, count);
    else if (dst > src)
        sg_quick_copy_inverse(dst, src, count);
}

static inline void sg_quick_bytes_move(void *dst, const void *src, int bytes)
{
    sg_quick_move((uchar *)dst, (const uchar *)src, bytes);
}

#endif // SGGLOBAL_H
