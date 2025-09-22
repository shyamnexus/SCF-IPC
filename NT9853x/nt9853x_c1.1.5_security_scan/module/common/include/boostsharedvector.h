#ifndef BOOSTSHAREDVECTOR_H
#define BOOSTSHAREDVECTOR_H

#include <vector>
#include <memory>
#include <boost/shared_ptr.hpp>
#include<boost/make_shared.hpp>

template<typename T>
class BoostSharedVector
{
public:
    BoostSharedVector() {}

    BoostSharedVector(size_t sz)
    { init(sz); }

    void init(size_t sz = 0)
    { _d = boost::make_shared<std::vector<T>>(sz); }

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

    BoostSharedVector &operator =(const boost::shared_ptr<std::vector<T>> &o)
    { _d = o; return *this; }

    T &operator[](int i)
    { return _d->data()[i]; }

    const T &operator[](int i) const
    { return _d->data()[i]; }

    const T &at(int i) const
    { return _d->data()[i]; }

    boost::shared_ptr<std::vector<T>> &d()
    { return _d; }

    const boost::shared_ptr<std::vector<T>> &d() const
    { return _d; }

private:
    boost::shared_ptr<std::vector<T>> _d;
};

typedef BoostSharedVector<char> BoostSharedCArray;

#endif // BOOSTSHAREDVECTOR_H