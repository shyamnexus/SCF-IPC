#ifndef SGMAP_H
#define SGMAP_H

#include <assert.h>
#include "sgglobal.h"
#include "sglist.h"
#include "sgatomic.h"

struct  SGMapData
{
    struct Node {
        Node *backward;
        Node *forward[1];
    };
    enum { LastLevel = 11, Sparseness = 3 };

    SGMapData *backward;
    SGMapData *forward[SGMapData::LastLevel + 1];
    SGAtomicInt ref;
    int topLevel;
    int size;
    uint randomBits;
    uint insertInOrder : 1;
    uint sharable : 1;
    uint strictAlignment : 1;
    uint reserved : 29;

    static SGMapData *createData();
    static SGMapData *createData(int alignment);
    void continueFreeData(int offset);
    Node *node_create(Node *update[], int offset);
    Node *node_create(Node *update[], int offset, int alignment);
    void node_delete(Node *update[], int offset, Node *node);

    static SGMapData shared_null;
};


template <class Key> inline bool sgMapLessThanKey(const Key &key1, const Key &key2)
{
    return key1 < key2;
}

template <class Ptr> inline bool sgMapLessThanKey(Ptr *key1, Ptr *key2)
{
    assert(sizeof(quintptr) == sizeof(Ptr *));
    return quintptr(key1) < quintptr(key2);
}

template <class Ptr> inline bool sgMapLessThanKey(const Ptr *key1, const Ptr *key2)
{
    assert(sizeof(quintptr) == sizeof(const Ptr *));
    return quintptr(key1) < quintptr(key2);
}

template <class Key, class T>
struct SGMapNode {
    Key key;
    T value;

private:
    SGMapData::Node *backward;
    SGMapData::Node *forward[1];
};

template <class Key, class T>
struct SGMapPayloadNode
{
    Key key;
    T value;

private:
    SGMapData::Node *backward;
};


template <class Key, class T>
class SGMap
{
    typedef SGMapNode<Key, T> Node;
    typedef SGMapPayloadNode<Key, T> PayloadNode;

    union {
        SGMapData *d;
        SGMapData::Node *e;
    };

    static inline int payload() { return sizeof(PayloadNode) - sizeof(SGMapData::Node *); }
    static inline int alignment() {
        return int(sgMax(sizeof(void*), SG_ALIGNOF(Node)));
    }
    static inline Node *concrete(SGMapData::Node *node) {
        return reinterpret_cast<Node *>(reinterpret_cast<char *>(node) - payload());
    }

public:
    inline SGMap() : d(&SGMapData::shared_null)
	{ d->ref.ref(); }
	
    inline SGMap(const SGMap<Key, T> &other) : d(other.d)
    { d->ref.ref(); if (!d->sharable) detach(); }
	
    inline ~SGMap() { if (!d) return; if (!d->ref.deref()) {freeData(d); }}

    SGMap<Key, T> &operator=(const SGMap<Key, T> &other);

    inline void swap(SGMap<Key, T> &other) { sgSwap(d, other.d); }

    bool operator==(const SGMap<Key, T> &other) const;

    inline bool operator!=(const SGMap<Key, T> &other) const { return !(*this == other); }

    inline int size() const { return d->size; }

    inline bool isEmpty() const { return d->size == 0; }

    inline void detach() { if (d->ref != 1) detach_helper(); }

    inline bool isDetached() const { return d->ref == 1; }

    inline void setSharable(bool sharable) { if (!sharable) detach(); d->sharable = sharable; }

    inline bool isSharedWith(const SGMap<Key, T> &other) const { return d == other.d; }

    inline void setInsertInOrder(bool ordered) { d->insertInOrder = ordered; }

    void clear();

    int remove(const Key &key);

    T take(const Key &key);

    bool contains(const Key &key) const;

    const Key key(const T &value) const;

    const Key key(const T &value, const Key &defaultKey) const;

    const T value(const Key &key) const;

    const T value(const Key &key, const T &defaultValue) const;

    T &operator[](const Key &key);

    const T operator[](const Key &key) const;

    SGList<Key> uniqueKeys() const;

    SGList<Key> keys() const;

    SGList<Key> keys(const T &value) const;

    SGList<T> values() const;

    SGList<T> values(const Key &key) const;

    int count(const Key &key) const;

    class const_iterator;
    class iterator
    {
        friend class const_iterator;
        SGMapData::Node *i;

    public:
        typedef std::bidirectional_iterator_tag iterator_category;
        typedef qptrdiff difference_type;
        typedef T value_type;
        typedef T *pointer;
        typedef T &reference;

        inline operator SGMapData::Node *() const { return i; }

        inline iterator() : i(0) { }

        inline iterator(SGMapData::Node *node) : i(node) { }

        inline const Key &key() const { return concrete(i)->key; }

        inline T &value() const { return concrete(i)->value; }

        inline T &operator*() const { return concrete(i)->value; }

        inline T *operator->() const { return &concrete(i)->value; }

        inline bool operator==(const iterator &o) const { return i == o.i; }

        inline bool operator!=(const iterator &o) const { return i != o.i; }

        inline iterator &operator++() {
            i = i->forward[0];
            return *this;
        }

        inline iterator operator++(int) {
            iterator r = *this;
            i = i->forward[0];
            return r;
        }

        inline iterator &operator--() {
            i = i->backward;
            return *this;
        }

        inline iterator operator--(int) {
            iterator r = *this;
            i = i->backward;
            return r;
        }

        inline iterator operator+(int j) const
        { iterator r = *this; if (j > 0) while (j--) ++r; else while (j++) --r; return r; }

        inline iterator operator-(int j) const { return operator+(-j); }

        inline iterator &operator+=(int j) { return *this = *this + j; }

        inline iterator &operator-=(int j) { return *this = *this - j; }

    public:
        inline bool operator==(const const_iterator &o) const
        { return i == o.i; }

        inline bool operator!=(const const_iterator &o) const
        { return i != o.i; }

    private:
        inline operator bool() const { return false; }
    };

    friend class iterator;
    class const_iterator
    {
        friend class iterator;
        SGMapData::Node *i;

    public:
        typedef std::bidirectional_iterator_tag iterator_category;
        typedef qptrdiff difference_type;
        typedef T value_type;
        typedef const T *pointer;
        typedef const T &reference;

        inline operator SGMapData::Node *() const { return i; }

        inline const_iterator() : i(0) { }

        inline const_iterator(SGMapData::Node *node) : i(node) { }

        inline const_iterator(const iterator &o)
        { i = o.i; }

        inline const Key &key() const { return concrete(i)->key; }

        inline const T &value() const { return concrete(i)->value; }

        inline const T &operator*() const { return concrete(i)->value; }

        inline const T *operator->() const { return &concrete(i)->value; }

        inline bool operator==(const const_iterator &o) const { return i == o.i; }

        inline bool operator!=(const const_iterator &o) const { return i != o.i; }

        inline const_iterator &operator++() {
            i = i->forward[0];
            return *this;
        }

        inline const_iterator operator++(int) {
            const_iterator r = *this;
            i = i->forward[0];
            return r;
        }

        inline const_iterator &operator--() {
            i = i->backward;
            return *this;
        }

        inline const_iterator operator--(int) {
            const_iterator r = *this;
            i = i->backward;
            return r;
        }

        inline const_iterator operator+(int j) const
        { const_iterator r = *this; if (j > 0) while (j--) ++r; else while (j++) --r; return r; }

        inline const_iterator operator-(int j) const { return operator+(-j); }

        inline const_iterator &operator+=(int j) { return *this = *this + j; }

        inline const_iterator &operator-=(int j) { return *this = *this - j; }

    private:
        inline operator bool() const { return false; }
    };
    friend class const_iterator;

    inline iterator begin() { detach(); return iterator(e->forward[0]); }

    inline const_iterator begin() const { return const_iterator(e->forward[0]); }

    inline const_iterator constBegin() const { return const_iterator(e->forward[0]); }

    inline iterator end() {
        detach();
        return iterator(e);
    }

    inline const_iterator end() const { return const_iterator(e); }

    inline const_iterator constEnd() const { return const_iterator(e); }

    iterator erase(iterator it);

    typedef iterator Iterator;
    typedef const_iterator ConstIterator;

    inline int count() const { return d->size; }

    iterator find(const Key &key);

    const_iterator find(const Key &key) const;

    const_iterator constFind(const Key &key) const;

    iterator lowerBound(const Key &key);

    const_iterator lowerBound(const Key &key) const;

    iterator upperBound(const Key &key);

    const_iterator upperBound(const Key &key) const;

    iterator insert(const Key &key, const T &value);

    iterator insertMulti(const Key &key, const T &value);

    SGMap<Key, T> &unite(const SGMap<Key, T> &other);

    typedef Key key_type;
    typedef T mapped_type;
    typedef qptrdiff difference_type;
    typedef int size_type;

    inline bool empty() const { return isEmpty(); }

private:
    void detach_helper();
    void freeData(SGMapData *d);
    SGMapData::Node *findNode(const Key &key) const;
    SGMapData::Node *mutableFindNode(SGMapData::Node *update[], const Key &key) const;
    SGMapData::Node *node_create(SGMapData *d, SGMapData::Node *update[], const Key &key,
                                const T &value);
};

template <class Key, class T>
inline SGMap<Key, T> &SGMap<Key, T>::operator=(const SGMap<Key, T> &other)
{
    if (d != other.d) {
        SGMapData* o = other.d;
        o->ref.ref();
        if (!d->ref.deref())
            freeData(d);
        d = o;
        if (!d->sharable)
            detach_helper();
    }
    return *this;
}

template <class Key, class T>
inline void SGMap<Key, T>::clear()
{
    *this = SGMap<Key, T>();
}

template <class Key, class T>
inline typename SGMapData::Node *
SGMap<Key, T>::node_create(SGMapData *adt, SGMapData::Node *aupdate[], const Key &akey, const T &avalue)
{
    SGMapData::Node *abstractNode = adt->node_create(aupdate, payload(), alignment());
    try {
        Node *concreteNode = concrete(abstractNode);
        new (&concreteNode->key) Key(akey);
        try {
            new (&concreteNode->value) T(avalue);
        } catch(...) {
            concreteNode->key.~Key();
            throw;
        }
    } catch(...) {
        adt->node_delete(aupdate, payload(), abstractNode);
        throw;
    }

    return abstractNode;
}

template <class Key, class T>
inline SGMapData::Node *SGMap<Key, T>::findNode(const Key &akey) const
{
    SGMapData::Node *cur = e;
    SGMapData::Node *next = e;

    for (int i = d->topLevel; i >= 0; i--) {
        while ((next = cur->forward[i]) != e && sgMapLessThanKey<Key>(concrete(next)->key, akey))
            cur = next;
    }

    if (next != e && !sgMapLessThanKey<Key>(akey, concrete(next)->key)) {
        return next;
    } else {
        return e;
    }
}

template <class Key, class T>
inline const T SGMap<Key, T>::value(const Key &akey) const
{
    SGMapData::Node *node;
    if (d->size == 0 || (node = findNode(akey)) == e) {
        return T();
    } else {
        return concrete(node)->value;
    }
}

template <class Key, class T>
inline const T SGMap<Key, T>::value(const Key &akey, const T &adefaultValue) const
{
    SGMapData::Node *node;
    if (d->size == 0 || (node = findNode(akey)) == e) {
        return adefaultValue;
    } else {
        return concrete(node)->value;
    }
}

template <class Key, class T>
inline const T SGMap<Key, T>::operator[](const Key &akey) const
{
    return value(akey);
}

template <class Key, class T>
inline T &SGMap<Key, T>::operator[](const Key &akey)
{
    detach();

    SGMapData::Node *update[SGMapData::LastLevel + 1];
    SGMapData::Node *node = mutableFindNode(update, akey);
    if (node == e)
        node = node_create(d, update, akey, T());
    return concrete(node)->value;
}

template <class Key, class T>
inline int SGMap<Key, T>::count(const Key &akey) const
{
    int cnt = 0;
    SGMapData::Node *node = findNode(akey);
    if (node != e) {
        do {
            ++cnt;
            node = node->forward[0];
        } while (node != e && !sgMapLessThanKey<Key>(akey, concrete(node)->key));
    }
    return cnt;
}

template <class Key, class T>
inline bool SGMap<Key, T>::contains(const Key &akey) const
{
    return findNode(akey) != e;
}

template <class Key, class T>
inline typename SGMap<Key, T>::iterator SGMap<Key, T>::insert(const Key &akey,
                                                                       const T &avalue)
{
    detach();
    SGMapData::Node *update[SGMapData::LastLevel + 1];
    SGMapData::Node *node = mutableFindNode(update, akey);
    if (node == e) {
        node = node_create(d, update, akey, avalue);
    } else {
        concrete(node)->value = avalue;
    }
    return iterator(node);
}

template <class Key, class T>
inline typename SGMap<Key, T>::iterator SGMap<Key, T>::insertMulti(const Key &akey,
                                                                            const T &avalue)
{
    detach();

    SGMapData::Node *update[SGMapData::LastLevel + 1];
    mutableFindNode(update, akey);
    return iterator(node_create(d, update, akey, avalue));
}

template <class Key, class T>
inline typename SGMap<Key, T>::const_iterator SGMap<Key, T>::find(const Key &akey) const
{
    return const_iterator(findNode(akey));
}

template <class Key, class T>
inline typename SGMap<Key, T>::const_iterator SGMap<Key, T>::constFind(const Key &akey) const
{
    return const_iterator(findNode(akey));
}

template <class Key, class T>
inline typename SGMap<Key, T>::iterator SGMap<Key, T>::find(const Key &akey)
{
    detach();
    return iterator(findNode(akey));
}

template <class Key, class T>
inline SGMap<Key, T> &SGMap<Key, T>::unite(const SGMap<Key, T> &other)
{
    SGMap<Key, T> copy(other);
    const_iterator it = copy.constEnd();
    const const_iterator b = copy.constBegin();
    while (it != b) {
        --it;
        insertMulti(it.key(), it.value());
    }
    return *this;
}

template <class Key, class T>
 void SGMap<Key, T>::freeData(SGMapData *x)
{
    if (SGTypeInfo<Key>::isComplex || SGTypeInfo<T>::isComplex) {
        SGMapData *cur = x;
        SGMapData *next = cur->forward[0];
        while (next != x) {
            cur = next;
            next = cur->forward[0];
            Node *concreteNode = concrete(reinterpret_cast<SGMapData::Node *>(cur));
            concreteNode->key.~Key();
            concreteNode->value.~T();
        }
    }
    x->continueFreeData(payload());
}

template <class Key, class T>
 int SGMap<Key, T>::remove(const Key &akey)
{
    detach();

    SGMapData::Node *update[SGMapData::LastLevel + 1];
    SGMapData::Node *cur = e;
    SGMapData::Node *next = e;
    int oldSize = d->size;

    for (int i = d->topLevel; i >= 0; i--) {
        while ((next = cur->forward[i]) != e && sgMapLessThanKey<Key>(concrete(next)->key, akey))
            cur = next;
        update[i] = cur;
    }

    if (next != e && !sgMapLessThanKey<Key>(akey, concrete(next)->key)) {
        bool deleteNext = true;
        do {
            cur = next;
            next = cur->forward[0];
            deleteNext = (next != e && !sgMapLessThanKey<Key>(concrete(cur)->key, concrete(next)->key));
            concrete(cur)->key.~Key();
            concrete(cur)->value.~T();
            d->node_delete(update, payload(), cur);
        } while (deleteNext);
    }
    return oldSize - d->size;
}

template <class Key, class T>
 T SGMap<Key, T>::take(const Key &akey)
{
    detach();

    SGMapData::Node *update[SGMapData::LastLevel + 1];
    SGMapData::Node *cur = e;
    SGMapData::Node *next = e;

    for (int i = d->topLevel; i >= 0; i--) {
        while ((next = cur->forward[i]) != e && sgMapLessThanKey<Key>(concrete(next)->key, akey))
            cur = next;
        update[i] = cur;
    }

    if (next != e && !sgMapLessThanKey<Key>(akey, concrete(next)->key)) {
        T t = concrete(next)->value;
        concrete(next)->key.~Key();
        concrete(next)->value.~T();
        d->node_delete(update, payload(), next);
        return t;
    }
    return T();
}

template <class Key, class T>
 typename SGMap<Key, T>::iterator SGMap<Key, T>::erase(iterator it)
{
    SGMapData::Node *update[SGMapData::LastLevel + 1];
    SGMapData::Node *cur = e;
    SGMapData::Node *next = e;

    if (it == iterator(e))
        return it;

    for (int i = d->topLevel; i >= 0; i--) {
        while ((next = cur->forward[i]) != e && sgMapLessThanKey<Key>(concrete(next)->key, it.key()))
            cur = next;
        update[i] = cur;
    }

    while (next != e) {
        cur = next;
        next = cur->forward[0];
        if (cur == it) {
            concrete(cur)->key.~Key();
            concrete(cur)->value.~T();
            d->node_delete(update, payload(), cur);
            return iterator(next);
        }

        for (int i = 0; i <= d->topLevel; ++i) {
            if (update[i]->forward[i] != cur)
                break;
            update[i] = cur;
        }
    }
    return end();
}

template <class Key, class T>
 void SGMap<Key, T>::detach_helper()
{
    union { SGMapData *d; SGMapData::Node *e; } x;
    x.d = SGMapData::createData(alignment());
    if (d->size) {
        x.d->insertInOrder = true;
        SGMapData::Node *update[SGMapData::LastLevel + 1];
        SGMapData::Node *cur = e->forward[0];
        update[0] = x.e;
        while (cur != e) {
            try {
                Node *concreteNode = concrete(cur);
                node_create(x.d, update, concreteNode->key, concreteNode->value);
            } catch(...) {
                freeData(x.d);
                throw;
            }
            cur = cur->forward[0];
        }
        x.d->insertInOrder = false;
    }
    if (!d->ref.deref())
        freeData(d);
    d = x.d;
}

template <class Key, class T>
 SGMapData::Node *SGMap<Key, T>::mutableFindNode(SGMapData::Node *aupdate[],
                                                                   const Key &akey) const
{
    SGMapData::Node *cur = e;
    SGMapData::Node *next = e;

    for (int i = d->topLevel; i >= 0; i--) {
        while ((next = cur->forward[i]) != e && sgMapLessThanKey<Key>(concrete(next)->key, akey))
            cur = next;
        aupdate[i] = cur;
    }
    if (next != e && !sgMapLessThanKey<Key>(akey, concrete(next)->key)) {
        return next;
    } else {
        return e;
    }
}

template <class Key, class T>
 SGList<Key> SGMap<Key, T>::uniqueKeys() const
{
    SGList<Key> res;
    res.reserve(size());
    const_iterator i = begin();
    if (i != end()) {
        for (;;) {
            const Key &aKey = i.key();
            res.append(aKey);
            do {
                if (++i == end())
                    goto break_out_of_outer_loop;
            } while (!(aKey < i.key()));
        }
    }
break_out_of_outer_loop:
    return res;
}

template <class Key, class T>
 SGList<Key> SGMap<Key, T>::keys() const
{
    SGList<Key> res;
    res.reserve(size());
    const_iterator i = begin();
    while (i != end()) {
        res.append(i.key());
        ++i;
    }
    return res;
}

template <class Key, class T>
 SGList<Key> SGMap<Key, T>::keys(const T &avalue) const
{
    SGList<Key> res;
    const_iterator i = begin();
    while (i != end()) {
        if (i.value() == avalue)
            res.append(i.key());
        ++i;
    }
    return res;
}

template <class Key, class T>
 const Key SGMap<Key, T>::key(const T &avalue) const
{
    return key(avalue, Key());
}

template <class Key, class T>
 const Key SGMap<Key, T>::key(const T &avalue, const Key &defaultKey) const
{
    const_iterator i = begin();
    while (i != end()) {
        if (i.value() == avalue)
            return i.key();
        ++i;
    }

    return defaultKey;
}

template <class Key, class T>
 SGList<T> SGMap<Key, T>::values() const
{
    SGList<T> res;
    res.reserve(size());
    const_iterator i = begin();
    while (i != end()) {
        res.append(i.value());
        ++i;
    }
    return res;
}

template <class Key, class T>
 SGList<T> SGMap<Key, T>::values(const Key &akey) const
{
    SGList<T> res;
    SGMapData::Node *node = findNode(akey);
    if (node != e) {
        do {
            res.append(concrete(node)->value);
            node = node->forward[0];
        } while (node != e && !sgMapLessThanKey<Key>(akey, concrete(node)->key));
    }
    return res;
}

template <class Key, class T>
inline typename SGMap<Key, T>::const_iterator
SGMap<Key, T>::lowerBound(const Key &akey) const
{
    SGMapData::Node *update[SGMapData::LastLevel + 1];
    mutableFindNode(update, akey);
    return const_iterator(update[0]->forward[0]);
}

template <class Key, class T>
inline typename SGMap<Key, T>::iterator SGMap<Key, T>::lowerBound(const Key &akey)
{
    detach();
    return static_cast<SGMapData::Node *>(const_cast<const SGMap *>(this)->lowerBound(akey));
}

template <class Key, class T>
inline typename SGMap<Key, T>::const_iterator
SGMap<Key, T>::upperBound(const Key &akey) const
{
    SGMapData::Node *update[SGMapData::LastLevel + 1];
    mutableFindNode(update, akey);
    SGMapData::Node *node = update[0]->forward[0];
    while (node != e && !sgMapLessThanKey<Key>(akey, concrete(node)->key))
        node = node->forward[0];
    return const_iterator(node);
}

template <class Key, class T>
inline typename SGMap<Key, T>::iterator SGMap<Key, T>::upperBound(const Key &akey)
{
    detach();
    return static_cast<SGMapData::Node *>(const_cast<const SGMap *>(this)->upperBound(akey));
}

template <class Key, class T>
bool SGMap<Key, T>::operator==(const SGMap<Key, T> &other) const
{
    if (size() != other.size())
        return false;
    if (d == other.d)
        return true;

    const_iterator it1 = begin();
    const_iterator it2 = other.begin();

    while (it1 != end()) {
        if (!(it1.value() == it2.value()) || sgMapLessThanKey(it1.key(), it2.key()) || sgMapLessThanKey(it2.key(), it1.key()))
            return false;
        ++it2;
        ++it1;
    }
    return true;
}


template <class Key, class T>
class SGMultiMap : public SGMap<Key, T>
{
public:
    SGMultiMap() {}
    SGMultiMap(const SGMap<Key, T> &other) : SGMap<Key, T>(other) {}

    inline void swap(SGMultiMap<Key, T> &other) { SGMap<Key, T>::swap(other); }

    inline typename SGMap<Key, T>::iterator replace(const Key &key, const T &value)
    { return SGMap<Key, T>::insert(key, value); }

    inline typename SGMap<Key, T>::iterator insert(const Key &key, const T &value)
    { return SGMap<Key, T>::insertMulti(key, value); }

    inline SGMultiMap &operator+=(const SGMultiMap &other)
    { this->unite(other); return *this; }

    inline SGMultiMap operator+(const SGMultiMap &other) const
    { SGMultiMap result = *this; result += other; return result; }

    using SGMap<Key, T>::contains;
    using SGMap<Key, T>::remove;
    using SGMap<Key, T>::count;
    using SGMap<Key, T>::find;
    using SGMap<Key, T>::constFind;

    bool contains(const Key &key, const T &value) const;

    int remove(const Key &key, const T &value);

    int count(const Key &key, const T &value) const;

    typename SGMap<Key, T>::iterator find(const Key &key, const T &value) {
        typename SGMap<Key, T>::iterator i(find(key));
        typename SGMap<Key, T>::iterator end(this->end());
        while (i != end && !sgMapLessThanKey<Key>(key, i.key())) {
            if (i.value() == value)
                return i;
            ++i;
        }
        return end;
    }

    typename SGMap<Key, T>::const_iterator find(const Key &key, const T &value) const {
        typename SGMap<Key, T>::const_iterator i(constFind(key));
        typename SGMap<Key, T>::const_iterator end(SGMap<Key, T>::constEnd());
        while (i != end && !sgMapLessThanKey<Key>(key, i.key())) {
            if (i.value() == value)
                return i;
            ++i;
        }
        return end;
    }

    typename SGMap<Key, T>::const_iterator constFind(const Key &key, const T &value) const
        { return find(key, value); }
private:
    T &operator[](const Key &key);
    const T operator[](const Key &key) const;
};

template <class Key, class T>
inline bool SGMultiMap<Key, T>::contains(const Key &key, const T &value) const
{
    return constFind(key, value) != SGMap<Key, T>::constEnd();
}

template <class Key, class T>
inline int SGMultiMap<Key, T>::remove(const Key &key, const T &value)
{
    int n = 0;
    typename SGMap<Key, T>::iterator i(find(key));
    typename SGMap<Key, T>::iterator end(SGMap<Key, T>::end());
    while (i != end && !sgMapLessThanKey<Key>(key, i.key())) {
        if (i.value() == value) {
            i = this->erase(i);
            ++n;
        } else {
            ++i;
        }
    }
    return n;
}

template <class Key, class T>
inline int SGMultiMap<Key, T>::count(const Key &key, const T &value) const
{
    int n = 0;
    typename SGMap<Key, T>::const_iterator i(constFind(key));
    typename SGMap<Key, T>::const_iterator end(SGMap<Key, T>::constEnd());
    while (i != end && !sgMapLessThanKey<Key>(key, i.key())) {
        if (i.value() == value)
            ++n;
        ++i;
    }
    return n;
}

#endif // SGMAP_H
