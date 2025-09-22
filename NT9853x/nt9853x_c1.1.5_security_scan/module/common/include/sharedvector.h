#ifndef SHAREDVECTOR_H
#define SHAREDVECTOR_H

#include <vector>
#include <bits/shared_ptr.h>

template<typename T>
class SharedVector
{
public:
    SharedVector() {}

    SharedVector(size_t sz)
    { init(sz); }

    void init(size_t sz = 0)
    { _d = std::make_shared<std::vector<T>>(sz); }

    void resize(size_t sz)
    { _d ? _d->resize(sz) : init(sz); }

    void clear()
    { _d.reset(); }

    size_t size() const
    { return _d ? _d->size() : 0; }

    bool isEmpty() const
    { return !_d || _d->empty(); }

    T *data()
    { return _d ? _d->data() : nullptr; }

    const T *data() const
    { return _d ? _d->data() : nullptr; }

    const T *constData() const
    { return _d ? _d->data() : nullptr; }

    SharedVector &operator =(const std::shared_ptr<std::vector<T>> &o)
    { _d = o; return *this; }

    T &operator[](int i)
    { return _d->data()[i]; }

    const T &operator[](int i) const
    { return _d->data()[i]; }

    const T &at(int i) const
    { return _d->data()[i]; }

    std::shared_ptr<std::vector<T>> &d()
    { return _d; }

    const std::shared_ptr<std::vector<T>> &d() const
    { return _d; }

private:
    std::shared_ptr<std::vector<T>> _d;
};

typedef SharedVector<char> SharedCArray;


#endif // SHAREDVECTOR_H
