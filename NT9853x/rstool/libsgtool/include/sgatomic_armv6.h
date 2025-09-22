#ifndef SGATOMIC_ARMV6_H
#define SGATOMIC_ARMV6_H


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

inline bool SGAtomicInt::ref()
{
    int newValue;
    int result;
    asm volatile("0:\n"
                 "ldrex %[newValue], [%[mValue]]\n"
                 "add %[newValue], %[newValue], #1\n"
                 "strex %[result], %[newValue], [%[mValue]]\n"
                 "teq %[result], #0\n"
                 "bne 0b\n"
                 : [newValue] "=&r" (newValue),
                   [result] "=&r" (result),
                   "+m" (mValue)
                 : [mValue] "r" (&mValue)
                 : "cc", "memory");
    return newValue != 0;
}

inline bool SGAtomicInt::deref()
{
    int newValue;
    int result;
    asm volatile("0:\n"
                 "ldrex %[newValue], [%[mValue]]\n"
                 "sub %[newValue], %[newValue], #1\n"
                 "strex %[result], %[newValue], [%[mValue]]\n"
                 "teq %[result], #0\n"
                 "bne 0b\n"
                 : [newValue] "=&r" (newValue),
                   [result] "=&r" (result),
                   "+m" (mValue)
                 : [mValue] "r" (&mValue)
                 : "cc", "memory");
    return newValue != 0;

}

#endif // SGATOMIC_ARMV6_H
