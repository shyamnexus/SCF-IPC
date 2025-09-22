#ifndef SGATOMIC_CXX11_H
#define SGATOMIC_CXX11_H

#if defined(ARCH_ARM_V8)

#include <sgglobal.h>
#include <atomic>

class SGAtomicInt
{
public:
    SGAtomicInt() : _atom(0) { }
    SGAtomicInt(int v) : _atom(v) { }
    SGAtomicInt(const SGAtomicInt &o) : _atom(o._atom.load()) { }

    
    inline void operator=(int v)
    { _atom = v; }

    inline void operator=(const SGAtomicInt &o)
    { _atom = o._atom.load(); }

    inline int value()
    { return _atom; }

    // Atomic API
    
    inline bool ref();

    
    inline bool deref();

    
    inline bool operator!()
    { return !_atom; }

    inline bool operator!=(int op)
    { return (op != _atom); }

    inline bool operator==(int op)
    { return (op == _atom); }

private:
    std::atomic_int _atom;
};

inline bool SGAtomicInt::ref()
{
    int _tv = 0;
    do {
        _tv = _atom.load();
    } while (!_atom.compare_exchange_weak(_tv, _tv + 1));

    return ++_tv != 0;
}

inline bool SGAtomicInt::deref()
{
    int _tv = 0;
    do {
        _tv = _atom.load();
    } while (!_atom.compare_exchange_weak(_tv, _tv - 1));

    return --_tv != 0;
}

#endif

#endif // SGATOMIC_CXX11_H
