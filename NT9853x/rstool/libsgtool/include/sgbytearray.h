#ifndef SGBYTEARRAY_H
#define SGBYTEARRAY_H

#include <sgatomic.h>

class SGByteArray
{
    friend class SGString;

public:
    SGByteArray() : m_pD(&Data::shared_null) { m_pD->ref.ref(); }
    SGByteArray(const SGByteArray &other) : m_pD(other.m_pD) { m_pD->ref.ref(); }

    SGByteArray(int size);
    SGByteArray(int size, char c);
    SGByteArray(const char *s, int size = -1);

    ~SGByteArray();

    void fromRawBytes(char *s, int size = -1, bool copy = true);
    inline bool isEmpty() const;
    inline int size() const;
    inline char *data();
    inline char *constData() const;

    SGByteArray &operator=(const SGByteArray &other);

    bool operator==(const SGByteArray &s) const;
    bool operator<(const SGByteArray &s) const;
    inline bool operator>(const SGByteArray &s) const { return s < *this; }
    inline bool operator!=(const SGByteArray &s) const { return !operator==(s); }
    inline bool operator<=(const SGByteArray &s) const { return !operator>(s); }
    inline bool operator>=(const SGByteArray &s) const { return !operator<(s); }

private:
    struct Data {
        SGAtomicInt ref;
        int alloc;
        int size;
        char *p;

        static Data shared_null;
        static void allocMemory(Data *pd, int sz, bool more = false);
    };

    void createData();
    void releaseData();

    Data *m_pD;
};

bool SGByteArray::isEmpty() const
{ return m_pD->size == 0; }

int SGByteArray::size() const
{ return m_pD->size; }

char *SGByteArray::data()
{ return m_pD->p; }

char *SGByteArray::constData() const
{ return m_pD->p; }

#endif // SGBYTEARRAY_H
