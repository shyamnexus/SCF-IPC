#ifndef SGSIZE_H
#define SGSIZE_H

#include <sgnamespace.h>


class SGSize
{
public:
    SGSize();
    SGSize(int w, int h);

    bool isNull() const;

    bool isEmpty() const;

    bool isValid() const;

    int width() const;

    int height() const;

    void setWidth(int w);

    void setHeight(int h);

    void scale(int w, int h, SG::AspectRatioMode mode);

    void scale(const SGSize &s, SG::AspectRatioMode mode);

    SGSize expandedTo(const SGSize &otherSize) const;

    SGSize boundedTo(const SGSize &otherSize) const;

    int &rwidth();

    int &rheight();

    SGSize &operator+=(const SGSize &size);

    SGSize &operator-=(const SGSize &size);

    SGSize &operator*=(qreal c);

    SGSize &operator/=(qreal c);

    friend inline bool operator==(const SGSize &s1, const SGSize &s2);

    friend inline bool operator!=(const SGSize &s1, const SGSize &s2);

    friend inline const SGSize operator+(const SGSize &s1, const SGSize &s2);

    friend inline const SGSize operator-(const SGSize &s1, const SGSize &s2);

    friend inline const SGSize operator*(const SGSize &size, qreal factor);

    friend inline const SGSize operator*(qreal factor, const SGSize &size);

    friend inline const SGSize operator/(const SGSize &size, qreal divisor);

private:
    int mWidth;
    int mHeight;
};

inline SGSize::SGSize()
{ mWidth = mHeight = -1; }

inline SGSize::SGSize(int w, int h)
{ mWidth = w; mHeight = h; }

inline bool SGSize::isNull() const
{ return mWidth==0 && mHeight==0; }

inline bool SGSize::isEmpty() const
{ return mWidth<1 || mHeight<1; }

inline bool SGSize::isValid() const
{ return mWidth>=0 && mHeight>=0; }

inline int SGSize::width() const
{ return mWidth; }

inline int SGSize::height() const
{ return mHeight; }

inline void SGSize::setWidth(int w)
{ mWidth = w; }

inline void SGSize::setHeight(int h)
{ mHeight = h; }

inline void SGSize::scale(int w, int h, SG::AspectRatioMode mode)
{ scale(SGSize(w, h), mode); }

inline int &SGSize::rwidth()
{ return mWidth; }

inline int &SGSize::rheight()
{ return mHeight; }

inline SGSize &SGSize::operator+=(const SGSize &s)
{ mWidth+=s.mWidth; mHeight+=s.mHeight; return *this; }

inline SGSize &SGSize::operator-=(const SGSize &s)
{ mWidth-=s.mWidth; mHeight-=s.mHeight; return *this; }

inline SGSize &SGSize::operator*=(qreal c)
{ mWidth = sgRound(mWidth*c); mHeight = sgRound(mHeight*c); return *this; }

inline bool operator==(const SGSize &s1, const SGSize &s2)
{ return s1.mWidth == s2.mWidth && s1.mHeight == s2.mHeight; }

inline bool operator!=(const SGSize &s1, const SGSize &s2)
{ return s1.mWidth != s2.mWidth || s1.mHeight != s2.mHeight; }

inline const SGSize operator+(const SGSize & s1, const SGSize & s2)
{ return SGSize(s1.mWidth+s2.mWidth, s1.mHeight+s2.mHeight); }

inline const SGSize operator-(const SGSize &s1, const SGSize &s2)
{ return SGSize(s1.mWidth-s2.mWidth, s1.mHeight-s2.mHeight); }

inline const SGSize operator*(const SGSize &s, qreal c)
{ return SGSize(sgRound(s.mWidth*c), sgRound(s.mHeight*c)); }

inline const SGSize operator*(qreal c, const SGSize &s)
{ return SGSize(sgRound(s.mWidth*c), sgRound(s.mHeight*c)); }

inline SGSize &SGSize::operator/=(qreal c)
{
    mWidth = sgRound(mWidth/c); mHeight = sgRound(mHeight/c);
    return *this;
}

inline const SGSize operator/(const SGSize &s, qreal c)
{
    return SGSize(sgRound(s.mWidth/c), sgRound(s.mHeight/c));
}

inline SGSize SGSize::expandedTo(const SGSize & otherSize) const
{
    return SGSize(sgMax(mWidth,otherSize.mWidth), sgMax(mHeight,otherSize.mHeight));
}

inline SGSize SGSize::boundedTo(const SGSize & otherSize) const
{
    return SGSize(sgMin(mWidth,otherSize.mWidth), sgMin(mHeight,otherSize.mHeight));
}


class SGSizeF
{
public:
    SGSizeF();
    SGSizeF(const SGSize &sz);
    SGSizeF(qreal w, qreal h);

    bool isNull() const;

    bool isEmpty() const;

    bool isValid() const;

    qreal width() const;

    qreal height() const;

    void setWidth(qreal w);

    void setHeight(qreal h);

    void scale(qreal w, qreal h, SG::AspectRatioMode mode);

    void scale(const SGSizeF &s, SG::AspectRatioMode mode);

    SGSizeF expandedTo(const SGSizeF &otherSize) const;

    SGSizeF boundedTo(const SGSizeF &otherSize) const;

    qreal &rwidth();

    qreal &rheight();

    SGSizeF &operator+=(const SGSizeF &size);

    SGSizeF &operator-=(const SGSizeF &size);

    SGSizeF &operator*=(qreal c);

    SGSizeF &operator/=(qreal c);

    friend inline bool operator==(const SGSizeF &s1, const SGSizeF &s2);

    friend inline bool operator!=(const SGSizeF &s1, const SGSizeF &s2);

    friend inline const SGSizeF operator+(const SGSizeF &s1, const SGSizeF &s2);

    friend inline const SGSizeF operator-(const SGSizeF &s1, const SGSizeF &s2);

    friend inline const SGSizeF operator*(const SGSizeF &size, qreal factor);

    friend inline const SGSizeF operator*(qreal factor, const SGSizeF & size);

    friend inline const SGSizeF operator/(const SGSizeF &size, qreal divisor);

    inline SGSize toSize() const;

private:
    qreal mWidth;
    qreal mHeight;
};

inline SGSizeF::SGSizeF()
{ mWidth = mHeight = -1.; }

inline SGSizeF::SGSizeF(const SGSize &sz)
    : mWidth(sz.width()), mHeight(sz.height())
{
}

inline SGSizeF::SGSizeF(qreal w, qreal h)
{ mWidth = w; mHeight = h; }

inline bool SGSizeF::isNull() const
{ return sgIsNull(mWidth) && sgIsNull(mHeight); }

inline bool SGSizeF::isEmpty() const
{ return mWidth <= 0. || mHeight <= 0.; }

inline bool SGSizeF::isValid() const
{ return mWidth >= 0. && mHeight >= 0.; }

inline qreal SGSizeF::width() const
{ return mWidth; }

inline qreal SGSizeF::height() const
{ return mHeight; }

inline void SGSizeF::setWidth(qreal w)
{ mWidth = w; }

inline void SGSizeF::setHeight(qreal h)
{ mHeight = h; }

inline void SGSizeF::scale(qreal w, qreal h, SG::AspectRatioMode mode)
{ scale(SGSizeF(w, h), mode); }

inline qreal &SGSizeF::rwidth()
{ return mWidth; }

inline qreal &SGSizeF::rheight()
{ return mHeight; }

inline SGSizeF &SGSizeF::operator+=(const SGSizeF &s)
{ mWidth += s.mWidth; mHeight += s.mHeight; return *this; }

inline SGSizeF &SGSizeF::operator-=(const SGSizeF &s)
{ mWidth -= s.mWidth; mHeight -= s.mHeight; return *this; }

inline SGSizeF &SGSizeF::operator*=(qreal c)
{ mWidth *= c; mHeight *= c; return *this; }

inline bool operator==(const SGSizeF &s1, const SGSizeF &s2)
{ return sgFuzzyCompare(s1.mWidth, s2.mWidth) && sgFuzzyCompare(s1.mHeight, s2.mHeight); }

inline bool operator!=(const SGSizeF &s1, const SGSizeF &s2)
{ return !sgFuzzyCompare(s1.mWidth, s2.mWidth) || !sgFuzzyCompare(s1.mHeight, s2.mHeight); }

inline const SGSizeF operator+(const SGSizeF & s1, const SGSizeF & s2)
{ return SGSizeF(s1.mWidth+s2.mWidth, s1.mHeight+s2.mHeight); }

inline const SGSizeF operator-(const SGSizeF &s1, const SGSizeF &s2)
{ return SGSizeF(s1.mWidth-s2.mWidth, s1.mHeight-s2.mHeight); }

inline const SGSizeF operator*(const SGSizeF &s, qreal c)
{ return SGSizeF(s.mWidth*c, s.mHeight*c); }

inline const SGSizeF operator*(qreal c, const SGSizeF &s)
{ return SGSizeF(s.mWidth*c, s.mHeight*c); }

inline SGSizeF &SGSizeF::operator/=(qreal c)
{
    mWidth = mWidth/c; mHeight = mHeight/c;
    return *this;
}

inline const SGSizeF operator/(const SGSizeF &s, qreal c)
{
    return SGSizeF(s.mWidth/c, s.mHeight/c);
}

inline SGSizeF SGSizeF::expandedTo(const SGSizeF & otherSize) const
{
    return SGSizeF(sgMax(mWidth,otherSize.mWidth), sgMax(mHeight,otherSize.mHeight));
}

inline SGSizeF SGSizeF::boundedTo(const SGSizeF & otherSize) const
{
    return SGSizeF(sgMin(mWidth,otherSize.mWidth), sgMin(mHeight,otherSize.mHeight));
}

inline SGSize SGSizeF::toSize() const
{
    return SGSize(sgRound(mWidth), sgRound(mHeight));
}

#endif // SGSIZE_H
