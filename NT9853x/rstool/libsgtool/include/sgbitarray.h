#ifndef SGBITARRAY_H
#define SGBITARRAY_H

#include <sgvector.h>


class SGBitArray
{
public:

    SGBitArray() : mBitsCnt(0) {}

    SGBitArray(int bitsCnt, bool set = false);

   
    inline SGBitArray(const SGBitArray &o)
    { mBitFlag = o.mBitFlag; mBitsCnt = o.mBitsCnt; }

    void fill(int bitsCnt, bool set = false);
   
    void fromRawBytes(const uchar *bits, int bitsCnt);

    
    void resize(int bitsCnt)
    { mBitFlag.resize((bitsCnt + 7) >> 0x3); mBitsCnt = bitsCnt; }
   
    int size() const { return mBitsCnt; }

    
    void toRawBytes(uchar *bits, int bitsCnt = -1) const;

   
    void setAll() { mBitFlag.fill(0xff); }

   
    void clearAll() { mBitFlag.fill(0x0); }

   
    void setBit(int i);

   
    void clearBit(int i);

    
    bool isSet(int i) const;

    
    bool allSet() const;

    
    bool allCleared() const;

    
    SGBitArray &operator|=(const SGBitArray &o);

    
    SGBitArray &operator&=(const SGBitArray &o);

    
    const SGBitArray operator|(const SGBitArray &o) const;

    
    const SGBitArray operator&(const SGBitArray &o) const;

    
    const SGBitArray operator^(const SGBitArray &r) const;

    
    SGBitArray &operator^=(const SGBitArray &r);

    
    inline bool isEmpty() const;

   
    friend bool operator==(const SGBitArray &ba1, const SGBitArray &ba2);

   
    friend inline bool operator!=(const SGBitArray &ba1, const SGBitArray &ba2);

private:
    SGVector<uchar> mBitFlag;
    int mBitsCnt;
};

inline bool SGBitArray::isEmpty() const
{ return mBitFlag.isEmpty(); }

bool operator !=(const SGBitArray &ba1, const SGBitArray &ba2)
{ return !(ba1 == ba2); }


#endif // SGBITARRAY_H
