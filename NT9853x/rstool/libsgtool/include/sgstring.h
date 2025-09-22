#ifndef SGSTRING_H
#define SGSTRING_H

#include <sgglobal.h>
#include <sgnamespace.h>
#include <sgbytearray.h>
#include <stdarg.h>
#include <assert.h>
#include <sgatomic.h>

class SGStringList;
class SGString
{
public:
    enum SplitBehavior { KeepEmptyParts, SkipEmptyParts };

    SGString() : m_pD(&Data::shared_null) { m_pD->ref.ref(); }
    SGString(const SGString &other) : m_pD(other.m_pD) { m_pD->ref.ref(); }
    explicit SGString(char c);
    explicit SGString(SGUcs2 ucs2);
    SGString(int size, char c);
    SGString(int size, SGUcs2 ucs2);
    SGString(const char *utf8, int size = -1);
    SGString(const SGUcs2 *unicode, int size);

    ~SGString();

    SGString &append(const SGString &str);
    SGString &append(const char *utf8, int size = -1);
    SGString &append(SGUcs2 ucs2);
    inline SGString &append(char c);
    SGString &prepend(const SGString &str);
    SGString &prepend(const char *utf8, int size = -1);
    SGString &prepend(SGUcs2 ucs2);
    inline SGString &prepend(char c);
    SGString &insert(int position, const SGString &str);
    SGString &insert(int position, const char *utf8, int size = -1);
    SGString &insert(int position, SGUcs2 ucs2);
    inline SGString &insert(int position, char c);
    SGString &remove(int pos, int len);
    SGString &remove(SGUcs2 ucs2, SG::CaseSensitivity cs = SG::CaseSensitive);
    SGString &remove(const SGString &str, SG::CaseSensitivity cs = SG::CaseSensitive);
    inline SGString &remove(char c, SG::CaseSensitivity cs = SG::CaseSensitive);
    SGString &replace(int pos, int len, SGUcs2 ucs2);
    SGString &replace(int pos, int len, const SGUcs2 *unicode, int slen);
    SGString &replace(int pos, int len, const SGString &after);
    SGString &replace(SGUcs2 before, SGUcs2 after, SG::CaseSensitivity cs = SG::CaseSensitive);
    SGString &replace(const SGUcs2 *before, int blen, const SGUcs2 *after,
                        int alen, SG::CaseSensitivity cs = SG::CaseSensitive);
    SGString &replace(const SGString &before, const SGString &after,
                        SG::CaseSensitivity cs = SG::CaseSensitive);
    SGString &replace(SGUcs2 ucs2, const SGString &after, SG::CaseSensitivity cs = SG::CaseSensitive);
    SGString left(int n) const;
    SGString right(int n) const;
    SGString mid(int position, int n = -1) const;
    bool startsWith(const SGString &s, SG::CaseSensitivity cs = SG::CaseSensitive) const;
    bool startsWith(const SGUcs2 &ucs2, SG::CaseSensitivity cs = SG::CaseSensitive) const;
    bool endsWith(const SGString &s, SG::CaseSensitivity cs = SG::CaseSensitive) const;
    bool endsWith(const SGUcs2 &ucs2, SG::CaseSensitivity cs = SG::CaseSensitive) const;
    SGString leftJustified(int width, SGUcs2 fill = ' ', bool truncate = false) const;
    SGString rightJustified(int width, SGUcs2 fill = ' ', bool truncate = false) const;
    SGString &fill(SGUcs2 ucs2, int size = -1);
    void truncate(int pos);
    void chop(int n);
    int indexOf(SGUcs2 ucs2, int from = 0, SG::CaseSensitivity cs = SG::CaseSensitive) const;
    int indexOf(const SGString &s, int from = 0, SG::CaseSensitivity cs = SG::CaseSensitive) const;
    int lastIndexOf(SGUcs2 ucs2, int from = -1, SG::CaseSensitivity cs = SG::CaseSensitive) const;
    int lastIndexOf(const SGString &str, int from = -1, SG::CaseSensitivity cs = SG::CaseSensitive) const;
    inline bool contains(SGUcs2 ucs2, SG::CaseSensitivity cs = SG::CaseSensitive) const;
    inline bool contains(const SGString &s, SG::CaseSensitivity cs = SG::CaseSensitive) const;
    int count(SGUcs2 ucs2, SG::CaseSensitivity cs = SG::CaseSensitive) const;
    int count(const SGString &s, SG::CaseSensitivity cs = SG::CaseSensitive) const;
    int compare(const SGString &other, SG::CaseSensitivity cs = SG::CaseSensitive) const;
    SGStringList split(const SGString &sep, SplitBehavior behavior = KeepEmptyParts,
                         SG::CaseSensitivity cs = SG::CaseSensitive) const;
    SGStringList split(const SGUcs2 &sep, SplitBehavior behavior = KeepEmptyParts,
                         SG::CaseSensitivity cs = SG::CaseSensitive) const;
    SGString toUpper() const;
    SGString toLower() const;
    SGString trimmed() const;
    SGString simplified() const;
    SGString arg(qlonglong a, int fieldwidth=0, int base=10,
                   SGUcs2 fillChar = ' ') const;
    SGString arg(qulonglong a, int fieldwidth=0, int base=10,
                   SGUcs2 fillChar = ' ') const;
    SGString arg(char a, int fieldwidth = 0,
                   SGUcs2 fillChar = ' ') const;
    SGString arg(double a, int fieldwidth = 0, char fmt = 'g', int prec = -1,
                   SGUcs2 fillChar = ' ') const;
    SGString arg(const SGString &a, int fieldwidth = 0,
                   SGUcs2 fillChar = ' ') const;
    inline SGString arg(long a, int fieldwidth=0, int base=10,
                          SGUcs2 fillChar = ' ') const;
    inline SGString arg(ulong a, int fieldwidth=0, int base=10,
                          SGUcs2 fillChar = ' ') const;
    inline SGString arg(int a, int fieldWidth = 0, int base = 10,
                          SGUcs2 fillChar = ' ') const;
    inline SGString arg(uint a, int fieldWidth = 0, int base = 10,
                          SGUcs2 fillChar = ' ') const;
    inline SGString arg(short a, int fieldWidth = 0, int base = 10,
                          SGUcs2 fillChar = ' ') const;
    inline SGString arg(const SGString &a1, const SGString &a2) const;
    inline SGString arg(const SGString &a1, const SGString &a2, const SGString &a3) const;
    inline SGString arg(const SGString &a1, const SGString &a2, const SGString &a3,
                          const SGString &a4) const;
    inline SGString arg(const SGString &a1, const SGString &a2, const SGString &a3,
                          const SGString &a4, const SGString &a5) const;
    inline SGString arg(const SGString &a1, const SGString &a2, const SGString &a3,
                          const SGString &a4, const SGString &a5, const SGString &a6) const;
    inline SGString arg(const SGString &a1, const SGString &a2, const SGString &a3,
                const SGString &a4, const SGString &a5, const SGString &a6,
                const SGString &a7) const;
    inline SGString arg(const SGString &a1, const SGString &a2, const SGString &a3,
                const SGString &a4, const SGString &a5, const SGString &a6,
                const SGString &a7, const SGString &a8) const;
    inline SGString arg(const SGString &a1, const SGString &a2, const SGString &a3,
                const SGString &a4, const SGString &a5, const SGString &a6,
                const SGString &a7, const SGString &a8, const SGString &a9) const;
    SGString    &vsprintf(const char *format, va_list ap) __attribute__ ((format (printf, 2, 0)));
    SGString    &sprintf(const char *format, ...) __attribute__ ((format (printf, 2, 3)));
    SGByteArray toUtf8() const;
    inline bool isEmpty() const;
    inline bool isNull() const;
    inline int size() const;
    inline int length() const;
    inline int count() const;
    inline int capacity() const;
    inline SGUcs2 *unicode() const;
    inline void swap(SGString &other);
    void resize(int size);
    void clear();
    inline SGUcs2 at(int i) const;

    inline SGUcs2 operator[](int i) const;
    inline SGUcs2 operator[](uint i) const;
    inline SGUcs2 &operator[](int i);
    inline SGUcs2 &operator[](uint i);
    SGString &operator=(SGUcs2 ucs2);
    SGString &operator=(const SGString &other);
    inline SGString &operator+=(SGUcs2 ucs2);
    inline SGString &operator+=(const SGString &s);
    bool operator==(const SGString &other) const;
    bool operator<(const SGString &s) const;
    inline bool operator>(const SGString &s) const { return s < *this; }
    inline bool operator!=(const SGString &s) const { return !operator==(s); }
    inline bool operator<=(const SGString &s) const { return !operator>(s); }
    inline bool operator>=(const SGString &s) const { return !operator<(s); }

    short  toShort(bool *ok=0, int base=10) const;
    ushort toUShort(bool *ok=0, int base=10) const;
    int toInt(bool *ok=0, int base=10) const;
    uint toUInt(bool *ok=0, int base=10) const;
    long toLong(bool *ok=0, int base=10) const;
    ulong toULong(bool *ok=0, int base=10) const;
    qlonglong toLongLong(bool *ok=0, int base=10) const;
    qulonglong toULongLong(bool *ok=0, int base=10) const;
    float toFloat(bool *ok=0) const;
    double toDouble(bool *ok=0) const;

    SGString &setNum(qlonglong n, int base=10);
    SGString &setNum(qulonglong n, int base=10);
    SGString &setNum(double n, char f='g', int prec=6);
    inline SGString &setNum(short, int base=10);
    inline SGString &setNum(ushort, int base=10);
    inline SGString &setNum(int, int base=10);
    inline SGString &setNum(uint, int base=10);
    inline SGString &setNum(long, int base=10);
    inline SGString &setNum(ulong, int base=10);
    inline SGString &setNum(float, char f='g', int prec=6);

    static SGString number(int, int base=10);
    static SGString number(uint, int base=10);
    static SGString number(long, int base=10);
    static SGString number(ulong, int base=10);
    static SGString number(qlonglong, int base=10);
    static SGString number(qulonglong, int base=10);
    static SGString number(double, char f='g', int prec=6);
    static inline int compare(const SGString &s1, const SGString &s2,
                              SG::CaseSensitivity cs = SG::CaseSensitive);
    static inline SGString fromUtf8(const char *utf8, int size = -1);

private:
    struct Data {
        SGAtomicInt ref;
        int alloc;
        int size;
        SGUcs2 *p;

        static Data shared_null;
        static void allocMemory(Data *pd, int count, bool more = false);
    };

    void createData();
    void releaseData();
    void detach();
    SGString multiArg(int numArgs, const SGString **args) const;

    static int utf8ToUcs2(SGUcs2 *ucs2, const char *utf8, int size);
    static int ucs2ToUtf8(char *utf8, const SGUcs2 *ucs2, int size);

    Data *m_pD;
};


inline SGString &SGString::append(SGUcs2 ucs2)
{
    if (m_pD->ref != 1)
        detach();

    Data::allocMemory(m_pD, m_pD->size + 2, true);
    m_pD->p[m_pD->size++] = ucs2;
    m_pD->p[m_pD->size] = 0x0000;

    return *this;
}

inline SGString &SGString::append(char c)
{ return append((SGUcs2)c); }

inline SGString &SGString::prepend(char c)
{ return prepend((SGUcs2)c); }

inline SGString &SGString::insert(int position, char c)
{ return insert(position, (SGUcs2)c); }

inline SGString &SGString::remove(char c, SG::CaseSensitivity cs)
{ return remove((SGUcs2)c, cs); }

inline SGString SGString::arg(int a, int fieldWidth, int base, SGUcs2 fillChar) const
{ return arg(qlonglong(a), fieldWidth, base, fillChar); }

inline SGString SGString::arg(uint a, int fieldWidth, int base, SGUcs2 fillChar) const
{ return arg(qulonglong(a), fieldWidth, base, fillChar); }

inline SGString SGString::arg(long a, int fieldWidth, int base, SGUcs2 fillChar) const
{ return arg(qlonglong(a), fieldWidth, base, fillChar); }

inline SGString SGString::arg(ulong a, int fieldWidth, int base, SGUcs2 fillChar) const
{ return arg(qulonglong(a), fieldWidth, base, fillChar); }

inline SGString SGString::arg(short a, int fieldWidth, int base, SGUcs2 fillChar) const
{ return arg(qlonglong(a), fieldWidth, base, fillChar); }

inline SGString SGString::arg(const SGString &a1, const SGString &a2) const
{ const SGString *args[2] = { &a1, &a2 }; return multiArg(2, args); }

inline SGString SGString::arg(const SGString &a1, const SGString &a2, const SGString &a3) const
{ const SGString *args[3] = { &a1, &a2, &a3 }; return multiArg(3, args); }

inline SGString SGString::arg(const SGString &a1, const SGString &a2,
                                  const SGString &a3, const SGString &a4) const
{ const SGString *args[4] = { &a1, &a2, &a3, &a4 }; return multiArg(4, args); }

inline SGString SGString::arg(const SGString &a1, const SGString &a2, const SGString &a3,
                            const SGString &a4, const SGString &a5) const
{ const SGString *args[5] = { &a1, &a2, &a3, &a4, &a5 }; return multiArg(5, args); }

inline SGString SGString::arg(const SGString &a1, const SGString &a2, const SGString &a3,
                            const SGString &a4, const SGString &a5, const SGString &a6) const
{ const SGString *args[6] = { &a1, &a2, &a3, &a4, &a5, &a6 }; return multiArg(6, args); }

inline SGString SGString::arg(const SGString &a1, const SGString &a2, const SGString &a3,
                            const SGString &a4, const SGString &a5, const SGString &a6,
                            const SGString &a7) const
{ const SGString *args[7] = { &a1, &a2, &a3, &a4, &a5, &a6,  &a7 }; return multiArg(7, args); }

inline SGString SGString::arg(const SGString &a1, const SGString &a2, const SGString &a3,
                            const SGString &a4, const SGString &a5, const SGString &a6,
                            const SGString &a7, const SGString &a8) const
{ const SGString *args[8] = { &a1, &a2, &a3, &a4, &a5, &a6,  &a7, &a8 }; return multiArg(8, args); }

inline SGString SGString::arg(const SGString &a1, const SGString &a2, const SGString &a3,
                            const SGString &a4, const SGString &a5, const SGString &a6,
                            const SGString &a7, const SGString &a8, const SGString &a9) const
{ const SGString *args[9] = { &a1, &a2, &a3, &a4, &a5, &a6,  &a7, &a8, &a9 }; return multiArg(9, args); }

inline bool SGString::isEmpty() const
{ return m_pD->size == 0; }

inline bool SGString::isNull() const
{ return !m_pD->p; }

inline int SGString::size() const
{ return m_pD->size; }

inline int SGString::length() const
{ return m_pD->size; }

inline int SGString::count() const
{ return m_pD->size; }

inline int SGString::capacity() const
{ return m_pD->alloc; }

inline SGUcs2 *SGString::unicode() const
{ return m_pD->p; }

inline void SGString::swap(SGString &other)
{ sgSwap(m_pD, other.m_pD); }

inline SGUcs2 SGString::at(int i) const
{ assert(i < size()); return m_pD->p[i]; }

inline SGUcs2 SGString::operator[](int i) const
{ assert(i < size()); return m_pD->p[i]; }

inline SGUcs2 SGString::operator[](uint i) const
{ assert((int)i < size()); return m_pD->p[i]; }

inline SGUcs2 &SGString::operator[](int i)
{ assert(i < size()); return m_pD->p[i]; }

inline SGUcs2 &SGString::operator[](uint i)
{ assert((int)i < size()); return m_pD->p[i]; }

inline bool SGString::contains(SGUcs2 ucs2, SG::CaseSensitivity cs) const
{ return indexOf(ucs2, 0, cs) != -1; }

inline bool SGString::contains(const SGString &s, SG::CaseSensitivity cs) const
{ return indexOf(s, 0, cs) != -1; }

inline SGString &SGString::operator +=(SGUcs2 ucs2)
{ return append(ucs2); }

inline SGString &SGString::operator+=(const SGString &s)
{ return append(s); }

inline SGString &SGString::setNum(short n, int base)
{ return setNum(qlonglong(n), base); }

inline SGString &SGString::setNum(ushort n, int base)
{ return setNum(qulonglong(n), base); }

inline SGString &SGString::setNum(int n, int base)
{ return setNum(qlonglong(n), base); }

inline SGString &SGString::setNum(uint n, int base)
{ return setNum(qulonglong(n), base); }

inline SGString &SGString::setNum(long n, int base)
{ return setNum(qlonglong(n), base); }

inline SGString &SGString::setNum(ulong n, int base)
{ return setNum(qulonglong(n), base); }

inline SGString &SGString::setNum(float n, char f, int prec)
{ return setNum(double(n),f,prec); }

inline int SGString::compare(const SGString &s1, const SGString &s2, SG::CaseSensitivity cs)
{ return s1.compare(s2, cs); }

SGString SGString::fromUtf8(const char *utf8, int size)
{ return SGString(utf8, size); }


////////////////////////////////////////////////////////////////////////////////
inline const SGString operator+(const SGString &s1, const SGString &s2)
{ SGString t(s1); t += s2; return t; }

inline const SGString operator+(const SGString &s1, SGUcs2 s2)
{ SGString t(s1); t += s2; return t; }

inline const SGString operator+(SGUcs2 s1, const SGString &s2)
{ SGString t(s1); t += s2; return t; }

#endif // SGSTRING_H
