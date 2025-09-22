#ifndef SGPOINT_H
#define SGPOINT_H

#include <sgglobal.h>


class SGPoint
{
public:
    SGPoint();
    SGPoint(int xpos, int ypos);

    bool isNull() const;
    int x() const;
    int y() const;
    void setX(int x);
    void setY(int y);
    int manhattanLength() const  { return sgAbs(x()) + sgAbs(y()); }
    int &rx();
    int &ry();
    SGPoint &operator+=(const SGPoint &p);
    SGPoint &operator-=(const SGPoint &p);
    SGPoint &operator*=(float c);
    SGPoint &operator*=(double c);
    SGPoint &operator*=(int c);
    SGPoint &operator/=(qreal c);
    friend inline bool operator==(const SGPoint &p1, const SGPoint &p2);
    friend inline bool operator!=(const SGPoint &p1, const SGPoint &p2);
    friend inline const SGPoint operator+(const SGPoint &p1, const SGPoint &p2);
    friend inline const SGPoint operator-(const SGPoint &p1, const SGPoint &p2);
    friend inline const SGPoint operator*(const SGPoint &point, float factor);
    friend inline const SGPoint operator*(float factor, const SGPoint &point);
    friend inline const SGPoint operator*(const SGPoint &point, double factor);
    friend inline const SGPoint operator*(double factor, const SGPoint &point);
    friend inline const SGPoint operator*(const SGPoint &point, int factor);
    friend inline const SGPoint operator*(int factor, const SGPoint &point);
    friend inline const SGPoint operator-(const SGPoint &point);
    friend inline const SGPoint operator/(const SGPoint &point, qreal divisor);

private:
    int mX;
    int mY;
};

inline SGPoint::SGPoint()
{ mX = 0; mY = 0; }

inline SGPoint::SGPoint(int xpos, int ypos)
{ mX = xpos; mY = ypos; }

inline bool SGPoint::isNull() const
{ return mX == 0 && mY == 0; }

inline int SGPoint::x() const
{ return mX; }

inline int SGPoint::y() const
{ return mY; }

inline void SGPoint::setX(int xpos)
{ mX = xpos; }

inline void SGPoint::setY(int ypos)
{ mY = ypos; }

inline int &SGPoint::rx()
{ return mX; }

inline int &SGPoint::ry()
{ return mY; }

inline SGPoint &SGPoint::operator+=(const SGPoint &p)
{
    mX += p.mX;
    mY += p.mY;
    return *this;
}

inline SGPoint &SGPoint::operator-=(const SGPoint &p)
{
    mX -= p.mX;
    mY -= p.mY;
    return *this;
}

inline SGPoint &SGPoint::operator*=(float c)
{
    mX = sgRound(mX * c);
    mY = sgRound(mY * c);
    return *this;
}

inline SGPoint &SGPoint::operator*=(double c)
{
    mX = sgRound(mX * c);
    mY = sgRound(mY * c);
    return *this;
}

inline SGPoint &SGPoint::operator*=(int c)
{
    mX = mX * c;
    mY = mY * c;
    return *this;
}

inline bool operator==(const SGPoint &p1, const SGPoint &p2)
{ return p1.mX == p2.mX && p1.mY == p2.mY; }

inline bool operator!=(const SGPoint &p1, const SGPoint &p2)
{ return p1.mX != p2.mX || p1.mY != p2.mY; }

inline const SGPoint operator+(const SGPoint &p1, const SGPoint &p2)
{ return SGPoint(p1.mX + p2.mX, p1.mY + p2.mY); }

inline const SGPoint operator-(const SGPoint &p1, const SGPoint &p2)
{ return SGPoint(p1.mX - p2.mX, p1.mY - p2.mY); }

inline const SGPoint operator*(const SGPoint &p, float c)
{ return SGPoint(sgRound(p.mX * c), sgRound(p.mY * c)); }

inline const SGPoint operator*(const SGPoint &p, double c)
{ return SGPoint(sgRound(p.mX * c), sgRound(p.mY * c)); }

inline const SGPoint operator*(const SGPoint &p, int c)
{ return SGPoint(p.mX * c, p.mY * c); }

inline const SGPoint operator*(float c, const SGPoint &p)
{ return SGPoint(sgRound(p.mX * c), sgRound(p.mY * c)); }

inline const SGPoint operator*(double c, const SGPoint &p)
{ return SGPoint(sgRound(p.mX * c), sgRound(p.mY * c)); }

inline const SGPoint operator*(int c, const SGPoint &p)
{ return SGPoint(p.mX * c, p.mY * c); }

inline const SGPoint operator-(const SGPoint &p)
{ return SGPoint(-p.mX, -p.mY); }

inline SGPoint &SGPoint::operator/=(qreal c)
{
    mX = sgRound(mX / c);
    mY = sgRound(mY / c);
    return *this;
}

inline const SGPoint operator/(const SGPoint &p, qreal c)
{ return SGPoint(sgRound(p.mX / c), sgRound(p.mY / c)); }


class SGPointF
{
public:
    SGPointF();
    SGPointF(const SGPoint &p);
    SGPointF(qreal xpos, qreal ypos);

    qreal manhattanLength() const;
    bool isNull() const;
    qreal x() const;
    qreal y() const;
    void setX(qreal x);
    void setY(qreal y);
    qreal &rx();
    qreal &ry();
    SGPointF &operator+=(const SGPointF &p);
    SGPointF &operator-=(const SGPointF &p);
    SGPointF &operator*=(qreal c);
    SGPointF &operator/=(qreal c);
    friend inline bool operator==(const SGPointF &p1, const SGPointF &p2);
    friend inline bool operator!=(const SGPointF &p1, const SGPointF &p2);
    friend inline const SGPointF operator+(const SGPointF &p1, const SGPointF &p2);
    friend inline const SGPointF operator-(const SGPointF &p1, const SGPointF &p2);
    friend inline const SGPointF operator*(qreal factor, const SGPointF &point);
    friend inline const SGPointF operator*(const SGPointF &point, qreal factor);
    friend inline const SGPointF operator-(const SGPointF &point);
    friend inline const SGPointF operator/(const SGPointF &point, qreal divisor);
    SGPoint toPoint() const;

private:
    qreal mX;
    qreal mY;
};

inline SGPointF::SGPointF() : mX(0), mY(0) { }

inline SGPointF::SGPointF(qreal xpos, qreal ypos) : mX(xpos), mY(ypos) { }

inline SGPointF::SGPointF(const SGPoint &p) : mX(p.x()), mY(p.y()) { }

inline bool SGPointF::isNull() const
{ return sgIsNull(mX) && sgIsNull(mY); }

inline qreal SGPointF::x() const
{ return mX; }

inline qreal SGPointF::y() const
{ return mY; }

inline void SGPointF::setX(qreal xpos)
{ mX = xpos; }

inline void SGPointF::setY(qreal ypos)
{ mY = ypos; }

inline qreal &SGPointF::rx()
{ return mX; }

inline qreal &SGPointF::ry()
{ return mY; }

inline SGPointF &SGPointF::operator+=(const SGPointF &p)
{
    mX += p.mX;
    mY += p.mY;
    return *this;
}

inline SGPointF &SGPointF::operator-=(const SGPointF &p)
{
    mX -= p.mX;
    mY -= p.mY;
    return *this;
}

inline SGPointF &SGPointF::operator*=(qreal c)
{
    mX *= c;
    mY *= c;
    return *this;
}

inline bool operator==(const SGPointF &p1, const SGPointF &p2)
{
    return sgFuzzyIsNull(p1.mX - p2.mX) && sgFuzzyIsNull(p1.mY - p2.mY);
}

inline bool operator!=(const SGPointF &p1, const SGPointF &p2)
{
    return !sgFuzzyIsNull(p1.mX - p2.mX) || !sgFuzzyIsNull(p1.mY - p2.mY);
}

inline const SGPointF operator+(const SGPointF &p1, const SGPointF &p2)
{
    return SGPointF(p1.mX + p2.mX, p1.mY + p2.mY);
}

inline const SGPointF operator-(const SGPointF &p1, const SGPointF &p2)
{
    return SGPointF(p1.mX - p2.mX, p1.mY - p2.mY);
}

inline const SGPointF operator*(const SGPointF &p, qreal c)
{
    return SGPointF(p.mX * c, p.mY * c);
}

inline const SGPointF operator*(qreal c, const SGPointF &p)
{
    return SGPointF(p.mX * c, p.mY * c);
}

inline const SGPointF operator-(const SGPointF &p)
{
    return SGPointF(-p.mX, -p.mY);
}

inline SGPointF &SGPointF::operator/=(qreal c)
{
    mX /= c;
    mY /= c;
    return *this;
}

inline const SGPointF operator/(const SGPointF &p, qreal c)
{
    return SGPointF(p.mX / c, p.mY / c);
}

inline SGPoint SGPointF::toPoint() const
{
    return SGPoint(sgRound(mX), sgRound(mY));
}

#endif // SGPOINT_H
