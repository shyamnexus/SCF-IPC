#ifndef SGLIST_H
#define SGLIST_H

#include <limits.h>
#include <iterator>
#include <assert.h>
#include "sgglobal.h"
#include "sgatomic.h"

struct  SGListData {
    struct Data {
        SGAtomicInt ref;
        int alloc, begin, end;
        uint sharable : 1;
        void *array[1];
    };
    enum { DataHeaderSize = sizeof(Data) - sizeof(void *) };

    Data *detach(int alloc);
    Data *detach_grow(int *i, int n);
    Data *detach();
    Data *detach2();
    Data *detach3();
    void realloc(int alloc);
    static Data shared_null;
    Data *d;
    void **erase(void **xi);
    void **append(int n);
    void **append();
    void **append(const SGListData &l);
    void **append2(const SGListData &l);
    void **prepend();
    void **insert(int i);
    void remove(int i);
    void remove(int i, int n);
    void move(int from, int to);
    inline int size() const { return d->end - d->begin; }
    inline bool isEmpty() const { return d->end  == d->begin; }
    inline void **at(int i) const { return d->array + d->begin + i; }
    inline void **begin() const { return d->array + d->begin; }
    inline void **end() const { return d->array + d->end; }
};


template <typename T>
class SGList
{
    struct Node { void *v;
        inline T &t()
        { return *reinterpret_cast<T*>(SGTypeInfo<T>::isLarge || SGTypeInfo<T>::isStatic
                                       ? v : this); }
    };

    union { SGListData p; SGListData::Data *d; };

public:
    inline SGList() : d(&SGListData::shared_null) { d->ref.ref();}

    inline SGList(const SGList<T> &l) : d(l.d) { d->ref.ref(); if (!d->sharable) detach_helper(); }

    ~SGList();

    SGList<T> &operator=(const SGList<T> &l);

    inline void swap(SGList<T> &other) { sgSwap(d, other.d); }

    bool operator==(const SGList<T> &l) const;

    inline bool operator!=(const SGList<T> &l) const { return !(*this == l); }

    inline int size() const { return p.size(); }

    inline void detach() { if (d->ref != 1) detach_helper(); }

    inline void detachShared()
    {
        if (d->ref != 1 && this->d != &SGListData::shared_null)
            detach_helper();
    }

    inline bool isDetached() const { return d->ref == 1; }

    inline void setSharable(bool sharable) { if (!sharable) detach(); d->sharable = sharable; }

    inline bool isSharedWith(const SGList<T> &other) const { return d == other.d; }

    inline bool isEmpty() const { return p.isEmpty(); }

    void clear();

    const T &at(int i) const;

    const T &operator[](int i) const;

    T &operator[](int i);

    void reserve(int size);

    void append(const T &t);

    void append(const SGList<T> &t);

    void prepend(const T &t);

    void insert(int i, const T &t);

    void replace(int i, const T &t);

    void removeAt(int i);

    int removeAll(const T &t);

    bool removeOne(const T &t);

    T takeAt(int i);

    T takeFirst();

    T takeLast();

    void move(int from, int to);

    void swap(int i, int j);

    int indexOf(const T &t, int from = 0) const;

    int lastIndexOf(const T &t, int from = -1) const;

    bool contains(const T &t) const;

    int count(const T &t) const;

    class const_iterator;

    class iterator {
    public:
        Node *i;
        typedef std::random_access_iterator_tag  iterator_category;
        typedef qptrdiff difference_type;
        typedef T value_type;
        typedef T *pointer;
        typedef T &reference;

        inline iterator() : i(0) {}
        inline iterator(Node *n) : i(n) {}
        inline iterator(const iterator &o): i(o.i){}
        inline T &operator*() const { return i->t(); }
        inline T *operator->() const { return &i->t(); }
        inline T &operator[](int j) const { return i[j].t(); }
        inline bool operator==(const iterator &o) const { return i == o.i; }
        inline bool operator!=(const iterator &o) const { return i != o.i; }
        inline bool operator<(const iterator& other) const { return i < other.i; }
        inline bool operator<=(const iterator& other) const { return i <= other.i; }
        inline bool operator>(const iterator& other) const { return i > other.i; }
        inline bool operator>=(const iterator& other) const { return i >= other.i; }

        inline bool operator==(const const_iterator &o) const
        { return i == o.i; }

        inline bool operator!=(const const_iterator &o) const
        { return i != o.i; }

        inline bool operator<(const const_iterator& other) const
        { return i < other.i; }

        inline bool operator<=(const const_iterator& other) const
        { return i <= other.i; }

        inline bool operator>(const const_iterator& other) const
        { return i > other.i; }

        inline bool operator>=(const const_iterator& other) const
        { return i >= other.i; }

        inline iterator &operator++()
        { ++i; return *this; }

        inline iterator operator++(int)
        { Node *n = i; ++i; return n; }

        inline iterator &operator--()
        { i--; return *this; }

        inline iterator operator--(int)
        { Node *n = i; i--; return n; }

        inline iterator &operator+=(int j)
        { i+=j; return *this; }

        inline iterator &operator-=(int j)
        { i-=j; return *this; }

        inline iterator operator+(int j) const
        { return iterator(i+j); }

        inline iterator operator-(int j) const
        { return iterator(i-j); }

        inline int operator-(iterator j) const
        { return int(i - j.i); }
    };

    friend class iterator;

    class const_iterator {
    public:
        Node *i;
        typedef std::random_access_iterator_tag  iterator_category;
        typedef qptrdiff difference_type;
        typedef T value_type;
        typedef const T *pointer;
        typedef const T &reference;

        inline const_iterator() : i(0) {}

        inline const_iterator(Node *n) : i(n) {}

        inline const_iterator(const const_iterator &o): i(o.i) {}

        inline const_iterator(const iterator &o): i(o.i) {}

        inline const T &operator*() const { return i->t(); }

        inline const T *operator->() const { return &i->t(); }

        inline const T &operator[](int j) const { return i[j].t(); }

        inline bool operator==(const const_iterator &o) const { return i == o.i; }

        inline bool operator!=(const const_iterator &o) const { return i != o.i; }

        inline bool operator<(const const_iterator& other) const { return i < other.i; }

        inline bool operator<=(const const_iterator& other) const { return i <= other.i; }

        inline bool operator>(const const_iterator& other) const { return i > other.i; }

        inline bool operator>=(const const_iterator& other) const { return i >= other.i; }

        inline const_iterator &operator++() { ++i; return *this; }

        inline const_iterator operator++(int) { Node *n = i; ++i; return n; }

        inline const_iterator &operator--() { i--; return *this; }

        inline const_iterator operator--(int) { Node *n = i; i--; return n; }

        inline const_iterator &operator+=(int j) { i+=j; return *this; }

        inline const_iterator &operator-=(int j) { i-=j; return *this; }

        inline const_iterator operator+(int j) const { return const_iterator(i+j); }

        inline const_iterator operator-(int j) const { return const_iterator(i-j); }

        inline int operator-(const_iterator j) const { return i - j.i; }
    };


    friend class const_iterator;

    inline iterator begin() { detach(); return reinterpret_cast<Node *>(p.begin()); }

    inline const_iterator begin() const { return reinterpret_cast<Node *>(p.begin()); }

    inline const_iterator constBegin() const { return reinterpret_cast<Node *>(p.begin()); }

    inline iterator end() { detach(); return reinterpret_cast<Node *>(p.end()); }

    inline const_iterator end() const { return reinterpret_cast<Node *>(p.end()); }

    inline const_iterator constEnd() const { return reinterpret_cast<Node *>(p.end()); }

    iterator insert(iterator before, const T &t);

    iterator erase(iterator pos);

    iterator erase(iterator first, iterator last);

    typedef iterator Iterator;
    typedef const_iterator ConstIterator;

    inline int count() const { return p.size(); }

    inline int length() const { return p.size(); }

    inline T& first() { assert(!isEmpty()); return *begin(); }

    inline const T& first() const { assert(!isEmpty()); return at(0); }

    T& last() { assert(!isEmpty()); return *(--end()); }

    const T& last() const { assert(!isEmpty()); return at(count() - 1); }

    inline void removeFirst() { assert(!isEmpty()); erase(begin()); }

    inline void removeLast() { assert(!isEmpty()); erase(--end()); }

    inline bool startsWith(const T &t) const { return !isEmpty() && first() == t; }

    inline bool endsWith(const T &t) const { return !isEmpty() && last() == t; }

    SGList<T> mid(int pos, int length = -1) const;

    T value(int i) const;

    T value(int i, const T &defaultValue) const;

    inline void push_back(const T &t) { append(t); }

    inline void push_front(const T &t) { prepend(t); }

    inline T& front() { return first(); }

    inline const T& front() const { return first(); }

    inline T& back() { return last(); }

    inline const T& back() const { return last(); }

    inline void pop_front() { removeFirst(); }

    inline void pop_back() { removeLast(); }

    inline bool empty() const { return isEmpty(); }
    typedef int size_type;
    typedef T value_type;
    typedef value_type *pointer;
    typedef const value_type *const_pointer;
    typedef value_type &reference;
    typedef const value_type &const_reference;
    typedef qptrdiff difference_type;

    SGList<T> &operator+=(const SGList<T> &l);

    inline SGList<T> operator+(const SGList<T> &l) const
    { SGList n = *this; n += l; return n; }

    inline SGList<T> &operator+=(const T &t)
    { append(t); return *this; }

    inline SGList<T> &operator<<(const SGList<T> &l)
    { *this += l; return *this; }

    inline SGList<T> &operator<< (const T &t)
    {
        append(t);
        return *this;
    }

private:
    Node *detach_helper_grow(int i, int n);
    void detach_helper(int alloc);
    void detach_helper();
    void freeData(SGListData::Data *d);

    void node_construct(Node *n, const T &t);
    void node_destruct(Node *n);
    void node_copy(Node *from, Node *to, Node *src);
    void node_destruct(Node *from, Node *to);
};

template <typename T>
inline void SGList<T>::node_construct(Node *n, const T &t)
{
    if (SGTypeInfo<T>::isLarge || SGTypeInfo<T>::isStatic) n->v = new T(t);
    else if (SGTypeInfo<T>::isComplex) new (n) T(t);
    else ::memcpy(n, &t, sizeof(T));
}

template <typename T>
inline void SGList<T>::node_destruct(Node *n)
{
    if (SGTypeInfo<T>::isLarge || SGTypeInfo<T>::isStatic) delete reinterpret_cast<T*>(n->v);
    else if (SGTypeInfo<T>::isComplex) reinterpret_cast<T*>(n)->~T();
}

template <typename T>
inline void SGList<T>::node_copy(Node *from, Node *to, Node *src)
{
    Node *current = from;
    if (SGTypeInfo<T>::isLarge || SGTypeInfo<T>::isStatic) {
        while(current != to) {
            current->v = new T(*reinterpret_cast<T*>(src->v));
            ++current;
            ++src;
        }
    } else if (SGTypeInfo<T>::isComplex) {
        while(current != to) {
            new (current) T(*reinterpret_cast<T*>(src));
            ++current;
            ++src;
        }
    } else {
        if (src != from && to - from > 0)
            memcpy(from, src, (to - from) * sizeof(Node *));
    }
}

template <typename T>
inline void SGList<T>::node_destruct(Node *from, Node *to)
{
    if (SGTypeInfo<T>::isLarge || SGTypeInfo<T>::isStatic)
        while(from != to) --to, delete reinterpret_cast<T*>(to->v);
    else if (SGTypeInfo<T>::isComplex)
        while (from != to) --to, reinterpret_cast<T*>(to)->~T();
}

template <typename T>
inline SGList<T> &SGList<T>::operator=(const SGList<T> &l)
{
    if (d != l.d) {
        SGListData::Data *o = l.d;
        o->ref.ref();
        if (!d->ref.deref())
            freeData(d);
        d = o;
        if (!d->sharable)
            detach_helper();
    }
    return *this;
}
template <typename T>
inline typename SGList<T>::iterator SGList<T>::insert(iterator before, const T &t)
{
    int iBefore = int(before.i - reinterpret_cast<Node *>(p.begin()));
    Node *n = reinterpret_cast<Node *>(p.insert(iBefore));
    try {
        node_construct(n, t);
    } catch(...) {
        p.remove(iBefore);
        throw;
    }
    return n;
}
template <typename T>
inline typename SGList<T>::iterator SGList<T>::erase(iterator it)
{
    node_destruct(it.i);
    return reinterpret_cast<Node *>(p.erase(reinterpret_cast<void**>(it.i)));
}

template <typename T>
inline const T &SGList<T>::at(int i) const
{
    assert(i >= 0 && i < p.size());
    return reinterpret_cast<Node *>(p.at(i))->t();
}

template <typename T>
inline const T &SGList<T>::operator[](int i) const
{
    assert(i >= 0 && i < p.size());
    return reinterpret_cast<Node *>(p.at(i))->t();
}

template <typename T>
inline T &SGList<T>::operator[](int i)
{
    assert(i >= 0 && i < p.size());
    detach();
    return reinterpret_cast<Node *>(p.at(i))->t();
}

template <typename T>
inline void SGList<T>::removeAt(int i)
{
    if(i >= 0 && i < p.size()) {
        detach();
        node_destruct(reinterpret_cast<Node *>(p.at(i)));
        p.remove(i);
    }
}

template <typename T>
inline T SGList<T>::takeAt(int i)
{ assert(i >= 0 && i < p.size());
 detach(); Node *n = reinterpret_cast<Node *>(p.at(i)); T t = n->t(); node_destruct(n);
 p.remove(i); return t; }
template <typename T>
inline T SGList<T>::takeFirst()
{ T t = first(); removeFirst(); return t; }
template <typename T>
inline T SGList<T>::takeLast()
{ T t = last(); removeLast(); return t; }

template <typename T>
 void SGList<T>::reserve(int alloc)
{
    if (d->alloc < alloc) {
        if (d->ref != 1)
            detach_helper(alloc);
        else
            p.realloc(alloc);
    }
}

template <typename T>
 void SGList<T>::append(const T &t)
{
    if (d->ref != 1) {
        Node *n = detach_helper_grow(INT_MAX, 1);
        try {
            node_construct(n, t);
        } catch(...) {
            --d->end;
            throw;
        }
    } else {
        if (SGTypeInfo<T>::isLarge || SGTypeInfo<T>::isStatic) {
            Node *n = reinterpret_cast<Node *>(p.append());
            try {
                node_construct(n, t);
            } catch(...) {
                --d->end;
                throw;
            }
        } else {
            Node *n, copy;
            node_construct(&copy, t); // t might be a reference to an object in the array
            try {
                n = reinterpret_cast<Node *>(p.append());;
            } catch(...) {
                node_destruct(&copy);
                throw;
            }
            *n = copy;
        }
    }
}

template <typename T>
inline void SGList<T>::prepend(const T &t)
{
    if (d->ref != 1) {
        Node *n = detach_helper_grow(0, 1);
        try {
            node_construct(n, t);
        } catch(...) {
            ++d->begin;
            throw;
        }
    } else {
        if (SGTypeInfo<T>::isLarge || SGTypeInfo<T>::isStatic) {
            Node *n = reinterpret_cast<Node *>(p.prepend());
            try {
                node_construct(n, t);
            } catch(...) {
                ++d->begin;
                throw;
            }
        } else {
            Node *n, copy;
            node_construct(&copy, t); // t might be a reference to an object in the array
            try {
                n = reinterpret_cast<Node *>(p.prepend());;
            } catch(...) {
                node_destruct(&copy);
                throw;
            }
            *n = copy;
        }
    }
}

template <typename T>
inline void SGList<T>::insert(int i, const T &t)
{
    if (d->ref != 1) {
        Node *n = detach_helper_grow(i, 1);
        try {
            node_construct(n, t);
        } catch(...) {
            p.remove(i);
            throw;
        }
    } else {
        if (SGTypeInfo<T>::isLarge || SGTypeInfo<T>::isStatic) {
            Node *n = reinterpret_cast<Node *>(p.insert(i));
            try {
                node_construct(n, t);
            } catch(...) {
                p.remove(i);
                throw;
            }
        } else {
            Node *n, copy;
            node_construct(&copy, t); // t might be a reference to an object in the array
            try {
                n = reinterpret_cast<Node *>(p.insert(i));;
            } catch(...) {
                node_destruct(&copy);
                throw;
            }
            *n = copy;
        }
    }
}

template <typename T>
inline void SGList<T>::replace(int i, const T &t)
{
    assert(i >= 0 && i < p.size());
    detach();
    reinterpret_cast<Node *>(p.at(i))->t() = t;
}

template <typename T>
inline void SGList<T>::swap(int i, int j)
{
    assert(i >= 0 && i < p.size() && j >= 0 && j < p.size());
    detach();
    void *t = d->array[d->begin + i];
    d->array[d->begin + i] = d->array[d->begin + j];
    d->array[d->begin + j] = t;
}

template <typename T>
inline void SGList<T>::move(int from, int to)
{
    assert(from >= 0 && from < p.size() && to >= 0 && to < p.size());
    detach();
    p.move(from, to);
}

template<typename T>
 SGList<T> SGList<T>::mid(int pos, int alength) const
{
    if (alength < 0 || pos + alength > size())
        alength = size() - pos;
    if (pos == 0 && alength == size())
        return *this;
    SGList<T> cpy;
    if (alength <= 0)
        return cpy;
    cpy.reserve(alength);
    cpy.d->end = alength;
    try {
        cpy.node_copy(reinterpret_cast<Node *>(cpy.p.begin()),
                      reinterpret_cast<Node *>(cpy.p.end()),
                      reinterpret_cast<Node *>(p.begin() + pos));
    } catch(...) {
        // restore the old end
        cpy.d->end = 0;
        throw;
    }
    return cpy;
}

template<typename T>
 T SGList<T>::value(int i) const
{
    if (i < 0 || i >= p.size()) {
        return T();
    }
    return reinterpret_cast<Node *>(p.at(i))->t();
}

template<typename T>
 T SGList<T>::value(int i, const T& defaultValue) const
{
    return ((i < 0 || i >= p.size()) ? defaultValue : reinterpret_cast<Node *>(p.at(i))->t());
}

template <typename T>
 typename SGList<T>::Node *SGList<T>::detach_helper_grow(int i, int c)
{
    Node *n = reinterpret_cast<Node *>(p.begin());
    SGListData::Data *x = p.detach_grow(&i, c);
    try {
        node_copy(reinterpret_cast<Node *>(p.begin()),
                  reinterpret_cast<Node *>(p.begin() + i), n);
    } catch(...) {
        sgFree(d);
        d = x;
        throw;
    }
    try {
        node_copy(reinterpret_cast<Node *>(p.begin() + i + c),
                  reinterpret_cast<Node *>(p.end()), n + i);
    } catch(...) {
        node_destruct(reinterpret_cast<Node *>(p.begin()),
                      reinterpret_cast<Node *>(p.begin() + i));
        sgFree(d);
        d = x;
        throw;
    }

    if (!x->ref.deref())
        freeData(x);

    return reinterpret_cast<Node *>(p.begin() + i);
}

template <typename T>
 void SGList<T>::detach_helper(int alloc)
{
    Node *n = reinterpret_cast<Node *>(p.begin());
    SGListData::Data *x = p.detach(alloc);
    try {
        node_copy(reinterpret_cast<Node *>(p.begin()), reinterpret_cast<Node *>(p.end()), n);
    } catch(...) {
        sgFree(d);
        d = x;
        throw;
    }

    if (!x->ref.deref())
        freeData(x);
}

template <typename T>
 void SGList<T>::detach_helper()
{
    detach_helper(d->alloc);
}

 template <typename T>
 SGList<T>::~SGList()
{
    if (!d->ref.deref())
        freeData(d);
}

template <typename T>
 bool SGList<T>::operator==(const SGList<T> &l) const
{
    if (p.size() != l.p.size())
        return false;
    if (d == l.d)
        return true;
    Node *i = reinterpret_cast<Node *>(p.end());
    Node *b = reinterpret_cast<Node *>(p.begin());
    Node *li = reinterpret_cast<Node *>(l.p.end());
    while (i != b) {
        --i; --li;
        if (!(i->t() == li->t()))
            return false;
    }
    return true;
}

template <typename T>
 void SGList<T>::freeData(SGListData::Data *data)
{
    node_destruct(reinterpret_cast<Node *>(data->array + data->begin),
                  reinterpret_cast<Node *>(data->array + data->end));
    sgFree(data);
}


template <typename T>
 void SGList<T>::clear()
{
    *this = SGList<T>();
}

template <typename T>
 int SGList<T>::removeAll(const T &_t)
{
    int index = indexOf(_t);
    if (index == -1)
        return 0;

    const T t = _t;
    detach();

    Node *i = reinterpret_cast<Node *>(p.at(index));
    Node *e = reinterpret_cast<Node *>(p.end());
    Node *n = i;
    node_destruct(i);
    while (++i != e) {
        if (i->t() == t)
            node_destruct(i);
        else
            *n++ = *i;
    }

    int removedCount = e - n;
    d->end -= removedCount;
    return removedCount;
}

template <typename T>
 bool SGList<T>::removeOne(const T &_t)
{
    int index = indexOf(_t);
    if (index != -1) {
        removeAt(index);
        return true;
    }
    return false;
}

template <typename T>
 typename SGList<T>::iterator SGList<T>::erase(typename SGList<T>::iterator afirst,
                                                                 typename SGList<T>::iterator alast)
{
    for (Node *n = afirst.i; n < alast.i; ++n)
        node_destruct(n);
    int idx = afirst - begin();
    p.remove(idx, alast - afirst);
    return begin() + idx;
}

template <typename T>
 SGList<T> &SGList<T>::operator+=(const SGList<T> &l)
{
    if (!l.isEmpty()) {
        if (isEmpty()) {
            *this = l;
        } else {
            Node *n = (d->ref != 1)
                      ? detach_helper_grow(INT_MAX, l.size())
                      : reinterpret_cast<Node *>(p.append2(l.p));
            try {
                node_copy(n, reinterpret_cast<Node *>(p.end()),
                          reinterpret_cast<Node *>(l.p.begin()));
            } catch(...) {
                // restore the old end
                d->end -= int(reinterpret_cast<Node *>(p.end()) - n);
                throw;
            }
        }
    }
    return *this;
}

template <typename T>
inline void SGList<T>::append(const SGList<T> &t)
{
    *this += t;
}

template <typename T>
 int SGList<T>::indexOf(const T &t, int from) const
{
    if (from < 0)
        from = sgMax(from + p.size(), 0);
    if (from < p.size()) {
        Node *n = reinterpret_cast<Node *>(p.at(from -1));
        Node *e = reinterpret_cast<Node *>(p.end());
        while (++n != e)
            if (n->t() == t)
                return int(n - reinterpret_cast<Node *>(p.begin()));
    }
    return -1;
}

template <typename T>
 int SGList<T>::lastIndexOf(const T &t, int from) const
{
    if (from < 0)
        from += p.size();
    else if (from >= p.size())
        from = p.size()-1;
    if (from >= 0) {
        Node *b = reinterpret_cast<Node *>(p.begin());
        Node *n = reinterpret_cast<Node *>(p.at(from + 1));
        while (n-- != b) {
            if (n->t() == t)
                return n - b;
        }
    }
    return -1;
}

template <typename T>
bool SGList<T>::contains(const T &t) const
{
    Node *b = reinterpret_cast<Node *>(p.begin());
    Node *i = reinterpret_cast<Node *>(p.end());
    while (i-- != b)
        if (i->t() == t)
            return true;

    return false;
}

template <typename T>
 int SGList<T>::count(const T &t) const
{
    int c = 0;
    Node *b = reinterpret_cast<Node *>(p.begin());
    Node *i = reinterpret_cast<Node *>(p.end());
    while (i-- != b)
        if (i->t() == t)
            ++c;
    return c;
}

#endif // SGLIST_H
