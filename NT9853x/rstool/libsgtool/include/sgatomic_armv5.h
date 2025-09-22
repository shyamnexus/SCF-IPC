#ifndef SGATOMIC_ARMV5_H
#define SGATOMIC_ARMV5_H


class SGAtomicInt
{
public:
    volatile int mValue;

    
    inline void operator=(int value)
    {
        mValue = value;
    }

    inline int value() { return mValue; }

    // Atomic API
    
    inline bool ref();

    
    inline bool deref();

    
    inline bool operator!()
    {
       return !mValue;
    }

    inline bool operator!=(int op)
    {
        return (op != mValue);
    }

    inline bool operator==(int op)
    {
        return (op == mValue);
    }
};

extern "C" typedef int (qt_atomic_eabi_cmpxchg_int_t)(int oldval, int newval, volatile int *ptr);
#define qt_atomic_eabi_cmpxchg_int (*reinterpret_cast<qt_atomic_eabi_cmpxchg_int_t *>(0xffff0fc0))


inline bool SGAtomicInt::ref()
{
    int originalValue;
    int newValue;
    do {
        originalValue = mValue;
        newValue = originalValue + 1;
    } while (qt_atomic_eabi_cmpxchg_int(originalValue, newValue, &mValue) != 0);
    return newValue != 0;
}

inline bool SGAtomicInt::deref()
{
    int originalValue;
    int newValue;
    do {
        originalValue = mValue;
        newValue = originalValue - 1;
    } while (qt_atomic_eabi_cmpxchg_int(originalValue, newValue, &mValue) != 0);
    return newValue != 0;
}

#endif // SGATOMIC_ARMV5_H
