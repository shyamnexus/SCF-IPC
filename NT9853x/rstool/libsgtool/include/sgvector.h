#ifndef SGVECTOR_H
#define SGVECTOR_H

#include <stdlib.h>
#include <assert.h>
#include <new>
#include "sgalgorithms.h"
#include "sgatomic.h"

struct SGVectorData
{
    SGAtomicInt ref;
    int alloc;
    int size;
    uint sharable : 1;
    uint capacity : 1;
    uint reserved : 30;

    static SGVectorData shared_null;
    static SGVectorData *malloc(int sizeofTypedData, int size, int sizeofT, SGVectorData *init);
    static SGVectorData *allocate(int size, int alignment);
    static SGVectorData *reallocate(SGVectorData *old, int newsize, int oldsize, int alignment);
    static void freeData(SGVectorData *data, int alignment);
    static int grow(int sizeofTypedData, int size, int sizeofT, bool excessive);
};

template <typename T>
struct SGVectorTypedData : private SGVectorData
{
    T array[1];

    static inline void free(SGVectorTypedData<T> *x, int alignment) { SGVectorData::freeData(static_cast<SGVectorData *>(x), alignment); }
};

template <typename T>
class SGVector
{
    typedef SGVectorTypedData<T> Data;
    union {
        SGVectorData *d;
        Data *p;
    };

public:
    inline SGVector() : d(&SGVectorData::shared_null) { d->ref.ref(); }
    explicit SGVector(int size);
    SGVector(int size, const T &t);
    inline SGVector(const SGVector<T> &v) : d(v.d) { d->ref.ref(); if (!d->sharable) detach_helper(); }

    inline ~SGVector() { if (!d) return; if (!d->ref.deref()) free(p); }

    SGVector<T> &operator=(const SGVector<T> &v);

    inline void swap(SGVector<T> &other) { sgSwap(d, other.d); }

    bool operator==(const SGVector<T> &v) const;

    inline bool operator!=(const SGVector<T> &v) const { return !(*this == v); }

    inline int size() const { return d->size; }
	
    inline bool isEmpty() const { return d->size == 0; }

    void resize(int size);

    inline int capacity() const { return d->alloc; }

    void reserve(int size);

    inline void squeeze() { realloc(d->size, d->size); d->capacity = 0; }

    inline void detach() { if (d->ref != 1) detach_helper(); }

    inline bool isDetached() const { return d->ref == 1; }

    inline void setSharable(bool sharable) { if (!sharable) detach(); d->sharable = sharable; }

    inline bool isSharedWith(const SGVector<T> &other) const { return d == other.d; }

    inline T *data() { detach(); return p->array; }

    inline const T *data() const { return p->array; }

    inline const T *constData() const { return p->array; }

    void clear();

    const T &at(int i) const;

    T &operator[](int i);

    const T &operator[](int i) const;

    void append(const T &t);

    void prepend(const T &t);

    void insert(int i, const T &t);

    void insert(int i, int n, const T &t);

    void replace(int i, const T &t);

    void remove(int i);

    void remove(int i, int n);

    SGVector<T> &fill(const T &t, int size = -1);

    int indexOf(const T &t, int from = 0) const;

    int lastIndexOf(const T &t, int from = -1) const;

    bool contains(const T &t) const;

    int count(const T &t) const;

    typedef T* iterator;
    typedef const T* const_iterator;

    inline iterator begin() { detach(); return p->array; }

    inline const_iterator begin() const { return p->array; }

    inline const_iterator constBegin() const { return p->array; }

    inline iterator end() { detach(); return p->array + d->size; }

    inline const_iterator end() const { return p->array + d->size; }

    inline const_iterator constEnd() const { return p->array + d->size; }

    iterator insert(iterator before, int n, const T &x);

    inline iterator insert(iterator before, const T &x) { return insert(before, 1, x); }

    inline iterator erase(iterator pos) { return erase(pos, pos+1); }

    iterator erase(iterator begin, iterator end);

    inline int count() const { return d->size; }

    inline T& first() { assert(!isEmpty()); return *begin(); }

    inline const T &first() const { assert(!isEmpty()); return *begin(); }

    inline T& last() { assert(!isEmpty()); return *(end()-1); }

    inline const T &last() const { assert(!isEmpty()); return *(end()-1); }

    inline bool startsWith(const T &t) const { return !isEmpty() && first() == t; }

    inline bool endsWith(const T &t) const { return !isEmpty() && last() == t; }

    SGVector<T> mid(int pos, int length = -1) const;

    T value(int i) const;

    T value(int i, const T &defaultValue) const;

    typedef T value_type;
    typedef value_type* pointer;
    typedef const value_type* const_pointer;
    typedef value_type& reference;
    typedef const value_type& const_reference;
    typedef qptrdiff difference_type;
    typedef iterator Iterator;
    typedef const_iterator ConstIterator;
    typedef int size_type;

    inline void push_back(const T &t) { append(t); }

    inline void push_front(const T &t) { prepend(t); }

    void pop_front() { assert(!isEmpty()); erase(begin()); }

    void pop_back() { assert(!isEmpty()); erase(end()-1); }

    inline bool empty() const
    { return d->size == 0; }

    inline T& front() { return first(); }

    inline const_reference front() const { return first(); }

    inline reference back() { return last(); }

    inline const_reference back() const { return last(); }

    SGVector<T> &operator+=(const SGVector<T> &l);

    inline SGVector<T> operator+(const SGVector<T> &l) const
    { SGVector n = *this; n += l; return n; }

    inline SGVector<T> &operator+=(const T &t)
    { append(t); return *this; }

    inline SGVector<T> &operator<< (const T &t)
    { append(t); return *this; }

    inline SGVector<T> &operator<<(const SGVector<T> &l)
    { *this += l; return *this; }

private:
    void detach_helper();
    SGVectorData *malloc(int alloc);
    void realloc(int size, int alloc);
    void free(Data *d);

    int sizeOfTypedData()
    {
        return reinterpret_cast<const char *>(&(reinterpret_cast<const Data *>(this))->array[1]) - reinterpret_cast<const char *>(this);
    }

    inline int alignOfTypedData() const
    {
        return sgMax<int>(sizeof(void*), SG_ALIGNOF(Data));
    }
};

template <typename T>
void SGVector<T>::detach_helper()
{ realloc(d->size, d->alloc); }

template <typename T>
void SGVector<T>::reserve(int asize)
{ if (asize > d->alloc) realloc(d->size, asize); if (d->ref == 1) d->capacity = 1; }

template <typename T>
void SGVector<T>::resize(int asize)
{
    realloc(asize, (asize > d->alloc || (!d->capacity && asize < d->size && asize < (d->alloc >> 1))) ?
          SGVectorData::grow(sizeOfTypedData(), asize, sizeof(T), SGTypeInfo<T>::isStatic)
          : d->alloc);
}
template <typename T>
inline void SGVector<T>::clear()
{ *this = SGVector<T>(); }

template <typename T>
inline const T &SGVector<T>::at(int i) const
{
    assert(i >= 0 && i < d->size);
    return p->array[i];
}

template <typename T>
inline const T &SGVector<T>::operator[](int i) const
{
    assert(i >= 0 && i < d->size);
    return p->array[i];
}

template <typename T>
inline T &SGVector<T>::operator[](int i)
{
    assert(i >= 0 && i < d->size);
    return data()[i];
}

template <typename T>
inline void SGVector<T>::insert(int i, const T &t)
{
    assert(i >= 0 && i <= d->size);
    insert(begin() + i, 1, t);
}

template <typename T>
inline void SGVector<T>::insert(int i, int n, const T &t)
{
    assert(i >= 0 && i <= d->size);
    insert(begin() + i, n, t);
}

template <typename T>
inline void SGVector<T>::remove(int i, int n)
{
    assert(i >= 0 && n >= 0 && i + n <= d->size);
    erase(begin() + i, begin() + i + n);
}
template <typename T>
inline void SGVector<T>::remove(int i)
{
    assert(i >= 0 && i < d->size);
    erase(begin() + i, begin() + i + 1);
}

template <typename T>
inline void SGVector<T>::prepend(const T &t)
{ insert(begin(), 1, t); }

template <typename T>
inline void SGVector<T>::replace(int i, const T &t)
{
    assert(i >= 0 && i < d->size);
    const T copy(t);
    data()[i] = copy;
}

template <typename T>
SGVector<T> &SGVector<T>::operator=(const SGVector<T> &v)
{
    SGVectorData *o = v.d;
    o->ref.ref();
    if (!d->ref.deref())
        free(p);
    d = o;
    if (!d->sharable)
        detach_helper();
    return *this;
}

template <typename T>
inline SGVectorData *SGVector<T>::malloc(int aalloc)
{
    SGVectorData *vectordata = SGVectorData::allocate(sizeOfTypedData() + (aalloc - 1) * sizeof(T), alignOfTypedData());
    return vectordata;
}

template <typename T>
SGVector<T>::SGVector(int asize)
{
    d = malloc(asize);
    d->ref = 1;
    d->alloc = d->size = asize;
    d->sharable = true;
    d->capacity = false;
    if (SGTypeInfo<T>::isComplex) {
        T* b = p->array;
        T* i = p->array + d->size;
        while (i != b)
            new (--i) T;
    } else {
        memset(p->array, 0, asize * sizeof(T));
    }
}

template <typename T>
SGVector<T>::SGVector(int asize, const T &t)
{
    d = malloc(asize);
    d->ref = 1;
    d->alloc = d->size = asize;
    d->sharable = true;
    d->capacity = false;
    T* i = p->array + d->size;
    while (i != p->array)
        new (--i) T(t);
}

template <typename T>
void SGVector<T>::free(Data *x)
{
    if (SGTypeInfo<T>::isComplex) {
        T* b = x->array;
        union { SGVectorData *d; Data *p; } u;
        u.p = x;
        T* i = b + u.d->size;
        while (i-- != b)
             i->~T();
    }
    x->free(x, alignOfTypedData());
}

template <typename T>
void SGVector<T>::realloc(int asize, int aalloc)
{
    assert(asize <= aalloc);
    T *pOld;
    T *pNew;
    union { SGVectorData *d; Data *p; } x;
    x.d = d;

    if (SGTypeInfo<T>::isComplex && asize < d->size && d->ref == 1 ) {
        pOld = p->array + d->size;
        pNew = p->array + asize;
        while (asize < d->size) {
            (--pOld)->~T();
            d->size--;
        }
    }

    if (aalloc != d->alloc || d->ref != 1) {
        if (SGTypeInfo<T>::isStatic) {
            x.d = malloc(aalloc);
            x.d->size = 0;
        } else if (d->ref != 1) {
            x.d = malloc(aalloc);
            if (SGTypeInfo<T>::isComplex) {
                x.d->size = 0;
            } else {
		int psz = sizeOfTypedData() + (sgMin(aalloc, d->alloc) - 1) * sizeof(T);
               	void *vxp = x.p;
               	void *vp = p;
               	::memcpy(vxp, vp, psz);
               	x.d->size = d->size;    
            }
        } else {
            SGVectorData *mem = SGVectorData::reallocate(d, sizeOfTypedData() + (aalloc - 1) * sizeof(T),
                                                       sizeOfTypedData() + (d->alloc - 1) * sizeof(T), alignOfTypedData());
            x.d = d = mem;
            x.d->size = d->size;
        }
        x.d->ref = 1;
        x.d->alloc = aalloc;
        x.d->sharable = true;
        x.d->capacity = d->capacity;
        x.d->reserved = 0;
    }

    if (SGTypeInfo<T>::isComplex) {
        pOld = p->array + x.d->size;
        pNew = x.p->array + x.d->size;
        const int toMove = sgMin(asize, d->size);
        while (x.d->size < toMove) {
            new (pNew++) T(*pOld++);
            x.d->size++;
        }

        while (x.d->size < asize) {
            new (pNew++) T;
            x.d->size++;
        }
    } else if (asize > x.d->size) {
	char *dst = (char *)x.p->array;
       	dst += x.d->size * sizeof(T);
        int remain = (asize - x.d->size) * sizeof(T);
        memset(dst, 0, remain);
    }
    x.d->size = asize;

    if (d != x.d) {
        if (!d->ref.deref())
            free(p);
        d = x.d;
    }
}

template<typename T>
 T SGVector<T>::value(int i) const
{
    if (i < 0 || i >= d->size) {
        return T();
    }
    return p->array[i];
}

template<typename T>
 T SGVector<T>::value(int i, const T &defaultValue) const
{
    return ((i < 0 || i >= d->size) ? defaultValue : p->array[i]);
}

template <typename T>
void SGVector<T>::append(const T &t)
{
    if (d->ref != 1 || d->size + 1 > d->alloc) {
        const T copy(t);
        realloc(d->size, SGVectorData::grow(sizeOfTypedData(), d->size + 1, sizeof(T),
                                           SGTypeInfo<T>::isStatic));
        if (SGTypeInfo<T>::isComplex)
            new (p->array + d->size) T(copy);
        else
            p->array[d->size] = copy;
    } else {
        if (SGTypeInfo<T>::isComplex)
            new (p->array + d->size) T(t);
        else
            p->array[d->size] = t;
    }
    ++d->size;
}

template <typename T>
typename SGVector<T>::iterator SGVector<T>::insert(iterator before, size_type n, const T &t)
{
    int offset = int(before - p->array);
    if (n != 0) {
        const T copy(t);
        if (d->ref != 1 || d->size + n > d->alloc)
            realloc(d->size, SGVectorData::grow(sizeOfTypedData(), d->size + n, sizeof(T),
                                               SGTypeInfo<T>::isStatic));
        if (SGTypeInfo<T>::isStatic) {
            T *b = p->array + d->size;
            T *i = p->array + d->size + n;
            while (i != b)
                new (--i) T;
            i = p->array + d->size;
            T *j = i + n;
            b = p->array + offset;
            while (i != b)
                *--j = *--i;
            i = b+n;
            while (i != b)
                *--i = copy;
        } else {
            T *b = p->array + offset;
            T *i = b + n;
            memmove(i, b, (d->size - offset) * sizeof(T));
            while (i != b)
                new (--i) T(copy);
        }
        d->size += n;
    }
    return p->array + offset;
}

template <typename T>
typename SGVector<T>::iterator SGVector<T>::erase(iterator abegin, iterator aend)
{
    int f = int(abegin - p->array);
    int l = int(aend - p->array);
    int n = l - f;
    detach();
    if (SGTypeInfo<T>::isComplex) {
        sgCopy(p->array+l, p->array+d->size, p->array+f);
        T *i = p->array+d->size;
        T* b = p->array+d->size-n;
        while (i != b) {
            --i;
            i->~T();
        }
    } else {
        memmove(p->array + f, p->array + l, (d->size-l)*sizeof(T));
    }
    d->size -= n;
    return p->array + f;
}

template <typename T>
bool SGVector<T>::operator==(const SGVector<T> &v) const
{
    if (d->size != v.d->size)
        return false;
    if (d == v.d)
        return true;
    T* b = p->array;
    T* i = b + d->size;
    T* j = v.p->array + d->size;
    while (i != b)
        if (!(*--i == *--j))
            return false;
    return true;
}

template <typename T>
SGVector<T> &SGVector<T>::fill(const T &from, int asize)
{
    const T copy(from);
    resize(asize < 0 ? d->size : asize);
    if (d->size) {
        T *i = p->array + d->size;
        T *b = p->array;
        while (i != b)
            *--i = copy;
    }
    return *this;
}

template <typename T>
SGVector<T> &SGVector<T>::operator+=(const SGVector &l)
{
    int newSize = d->size + l.d->size;
    realloc(d->size, newSize);

    T *w = p->array + newSize;
    T *i = l.p->array + l.d->size;
    T *b = l.p->array;
    while (i != b) {
        if (SGTypeInfo<T>::isComplex)
            new (--w) T(*--i);
        else
            *--w = *--i;
    }
    d->size = newSize;
    return *this;
}

template <typename T>
int SGVector<T>::indexOf(const T &t, int from) const
{
    if (from < 0)
        from = sgMax(from + d->size, 0);
    if (from < d->size) {
        T* n = p->array + from - 1;
        T* e = p->array + d->size;
        while (++n != e)
            if (*n == t)
                return n - p->array;
    }
    return -1;
}

template <typename T>
int SGVector<T>::lastIndexOf(const T &t, int from) const
{
    if (from < 0)
        from += d->size;
    else if (from >= d->size)
        from = d->size-1;
    if (from >= 0) {
        T* b = p->array;
        T* n = p->array + from + 1;
        while (n != b) {
            if (*--n == t)
                return n - b;
        }
    }
    return -1;
}

template <typename T>
bool SGVector<T>::contains(const T &t) const
{
    T* b = p->array;
    T* i = p->array + d->size;
    while (i != b)
        if (*--i == t)
            return true;
    return false;
}

template <typename T>
int SGVector<T>::count(const T &t) const
{
    int c = 0;
    T* b = p->array;
    T* i = p->array + d->size;
    while (i != b)
        if (*--i == t)
            ++c;
    return c;
}

template <typename T>
 SGVector<T> SGVector<T>::mid(int pos, int length) const
{
    if (length < 0)
        length = size() - pos;
    if (pos == 0 && length == size())
        return *this;
    if (pos + length > size())
        length = size() - pos;
    SGVector<T> copy;
    copy.reserve(length);
    for (int i = pos; i < pos + length; ++i)
        copy += at(i);
    return copy;
}

#endif // SGVECTOR_H
