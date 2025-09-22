#ifndef SGRECT_H
#define SGRECT_H

#include <sgpoint.h>
#include <sgsize.h>


class SGRect
{
public:
    SGRect() { x1 = y1 = 0; x2 = y2 = -1; }
    SGRect(const SGPoint &topleft, const SGPoint &bottomright);
    SGRect(const SGPoint &topleft, const SGSize &size);
    SGRect(int left, int top, int width, int height);

    bool isNull() const;

    bool isEmpty() const;

    bool isValid() const;

    int left() const;

    int top() const;

    int right() const;

    int bottom() const;

    SGRect normalized() const;

    int x() const;

    int y() const;

    void setLeft(int pos);

    void setTop(int pos);

    void setRight(int pos);

    void setBottom(int pos);

    void setX(int x);

    void setY(int y);

    void setTopLeft(const SGPoint &p);

    void setBottomRight(const SGPoint &p);

    void setTopRight(const SGPoint &p);

    void setBottomLeft(const SGPoint &p);

    SGPoint topLeft() const;

    SGPoint bottomRight() const;

    SGPoint topRight() const;

    SGPoint bottomLeft() const;

    SGPoint center() const;

    void moveLeft(int pos);

    void moveTop(int pos);

    void moveRight(int pos);

    void moveBottom(int pos);

    void moveTopLeft(const SGPoint &p);

    void moveBottomRight(const SGPoint &p);

    void moveTopRight(const SGPoint &p);

    void moveBottomLeft(const SGPoint &p);

    void moveCenter(const SGPoint &p);

    inline void translate(int dx, int dy);

    inline void translate(const SGPoint &p);

    inline SGRect translated(int dx, int dy) const;

    inline SGRect translated(const SGPoint &p) const;

    void moveTo(int x, int t);

    void moveTo(const SGPoint &p);

    void setRect(int x, int y, int w, int h);

    inline void getRect(int *x, int *y, int *w, int *h) const;

    void setCoords(int x1, int y1, int x2, int y2);

    inline void getCoords(int *x1, int *y1, int *x2, int *y2) const;

    inline void adjust(int x1, int y1, int x2, int y2);

    inline SGRect adjusted(int x1, int y1, int x2, int y2) const;

    SGSize size() const;

    int width() const;

    int height() const;

    void setWidth(int w);

    void setHeight(int h);

    void setSize(const SGSize &s);

    SGRect operator|(const SGRect &r) const;

    SGRect operator&(const SGRect &r) const;

    SGRect& operator|=(const SGRect &r);

    SGRect& operator&=(const SGRect &r);

    bool contains(const SGPoint &p, bool proper=false) const;

    bool contains(int x, int y) const;

    bool contains(int x, int y, bool proper) const;

    bool contains(const SGRect &r, bool proper = false) const;

    SGRect unite(const SGRect &r) const;

    SGRect united(const SGRect &other) const;

    SGRect intersect(const SGRect &r) const;

    SGRect intersected(const SGRect &other) const;

    bool intersects(const SGRect &r) const;

    friend inline bool operator==(const SGRect &r1, const SGRect &r2);

    friend inline bool operator!=(const SGRect &r1, const SGRect &r2);

private:
    int x1;
    int y1;
    int x2;
    int y2;
};

inline bool operator==(const SGRect &r1, const SGRect &r2);
inline bool operator!=(const SGRect &r1, const SGRect &r2);

inline SGRect::SGRect(int aleft, int atop, int awidth, int aheight)
{
    x1 = aleft;
    y1 = atop;
    x2 = (aleft + awidth - 1);
    y2 = (atop + aheight - 1);
}

inline SGRect::SGRect(const SGPoint &atopLeft, const SGPoint &abottomRight)
{
    x1 = atopLeft.x();
    y1 = atopLeft.y();
    x2 = abottomRight.x();
    y2 = abottomRight.y();
}

inline SGRect::SGRect(const SGPoint &atopLeft, const SGSize &asize)
{
    x1 = atopLeft.x();
    y1 = atopLeft.y();
    x2 = (x1+asize.width() - 1);
    y2 = (y1+asize.height() - 1);
}

inline bool SGRect::isNull() const
{ return x2 == x1 - 1 && y2 == y1 - 1; }

inline bool SGRect::isEmpty() const
{ return x1 > x2 || y1 > y2; }

inline bool SGRect::isValid() const
{ return x1 <= x2 && y1 <= y2; }

inline int SGRect::left() const
{ return x1; }

inline int SGRect::top() const
{ return y1; }

inline int SGRect::right() const
{ return x2; }

inline int SGRect::bottom() const
{ return y2; }

inline int SGRect::x() const
{ return x1; }

inline int SGRect::y() const
{ return y1; }

inline void SGRect::setLeft(int pos)
{ x1 = pos; }

inline void SGRect::setTop(int pos)
{ y1 = pos; }

inline void SGRect::setRight(int pos)
{ x2 = pos; }

inline void SGRect::setBottom(int pos)
{ y2 = pos; }

inline void SGRect::setTopLeft(const SGPoint &p)
{ x1 = p.x(); y1 = p.y(); }

inline void SGRect::setBottomRight(const SGPoint &p)
{ x2 = p.x(); y2 = p.y(); }

inline void SGRect::setTopRight(const SGPoint &p)
{ x2 = p.x(); y1 = p.y(); }

inline void SGRect::setBottomLeft(const SGPoint &p)
{ x1 = p.x(); y2 = p.y(); }

inline void SGRect::setX(int ax)
{ x1 = ax; }

inline void SGRect::setY(int ay)
{ y1 = ay; }

inline SGPoint SGRect::topLeft() const
{ return SGPoint(x1, y1); }

inline SGPoint SGRect::bottomRight() const
{ return SGPoint(x2, y2); }

inline SGPoint SGRect::topRight() const
{ return SGPoint(x2, y1); }

inline SGPoint SGRect::bottomLeft() const
{ return SGPoint(x1, y2); }

inline SGPoint SGRect::center() const
{ return SGPoint((x1+x2)/2, (y1+y2)/2); }

inline int SGRect::width() const
{ return  x2 - x1 + 1; }

inline int SGRect::height() const
{ return  y2 - y1 + 1; }

inline SGSize SGRect::size() const
{ return SGSize(width(), height()); }

inline void SGRect::translate(int dx, int dy)
{
    x1 += dx;
    y1 += dy;
    x2 += dx;
    y2 += dy;
}

inline void SGRect::translate(const SGPoint &p)
{
    x1 += p.x();
    y1 += p.y();
    x2 += p.x();
    y2 += p.y();
}

inline SGRect SGRect::translated(int dx, int dy) const
{ return SGRect(SGPoint(x1 + dx, y1 + dy), SGPoint(x2 + dx, y2 + dy)); }

inline SGRect SGRect::translated(const SGPoint &p) const
{ return SGRect(SGPoint(x1 + p.x(), y1 + p.y()), SGPoint(x2 + p.x(), y2 + p.y())); }

inline void SGRect::moveTo(int ax, int ay)
{
    x2 += ax - x1;
    y2 += ay - y1;
    x1 = ax;
    y1 = ay;
}

inline void SGRect::moveTo(const SGPoint &p)
{
    x2 += p.x() - x1;
    y2 += p.y() - y1;
    x1 = p.x();
    y1 = p.y();
}

inline void SGRect::moveLeft(int pos)
{ x2 += (pos - x1); x1 = pos; }

inline void SGRect::moveTop(int pos)
{ y2 += (pos - y1); y1 = pos; }

inline void SGRect::moveRight(int pos)
{
    x1 += (pos - x2);
    x2 = pos;
}

inline void SGRect::moveBottom(int pos)
{
    y1 += (pos - y2);
    y2 = pos;
}

inline void SGRect::moveTopLeft(const SGPoint &p)
{
    moveLeft(p.x());
    moveTop(p.y());
}

inline void SGRect::moveBottomRight(const SGPoint &p)
{
    moveRight(p.x());
    moveBottom(p.y());
}

inline void SGRect::moveTopRight(const SGPoint &p)
{
    moveRight(p.x());
    moveTop(p.y());
}

inline void SGRect::moveBottomLeft(const SGPoint &p)
{
    moveLeft(p.x());
    moveBottom(p.y());
}

inline void SGRect::getRect(int *ax, int *ay, int *aw, int *ah) const
{
    *ax = x1;
    *ay = y1;
    *aw = x2 - x1 + 1;
    *ah = y2 - y1 + 1;
}

inline void SGRect::setRect(int ax, int ay, int aw, int ah)
{
    x1 = ax;
    y1 = ay;
    x2 = (ax + aw - 1);
    y2 = (ay + ah - 1);
}

inline void SGRect::getCoords(int *xp1, int *yp1, int *xp2, int *yp2) const
{
    *xp1 = x1;
    *yp1 = y1;
    *xp2 = x2;
    *yp2 = y2;
}

inline void SGRect::setCoords(int xp1, int yp1, int xp2, int yp2)
{
    x1 = xp1;
    y1 = yp1;
    x2 = xp2;
    y2 = yp2;
}

inline SGRect SGRect::adjusted(int xp1, int yp1, int xp2, int yp2) const
{ return SGRect(SGPoint(x1 + xp1, y1 + yp1), SGPoint(x2 + xp2, y2 + yp2)); }

inline void SGRect::adjust(int dx1, int dy1, int dx2, int dy2)
{
    x1 += dx1;
    y1 += dy1;
    x2 += dx2;
    y2 += dy2;
}

inline void SGRect::setWidth(int w)
{ x2 = (x1 + w - 1); }

inline void SGRect::setHeight(int h)
{ y2 = (y1 + h - 1); }

inline void SGRect::setSize(const SGSize &s)
{
    x2 = (s.width()  + x1 - 1);
    y2 = (s.height() + y1 - 1);
}

inline bool SGRect::contains(int ax, int ay, bool aproper) const
{
    return contains(SGPoint(ax, ay), aproper);
}

inline bool SGRect::contains(int ax, int ay) const
{
    return contains(SGPoint(ax, ay), false);
}

inline SGRect& SGRect::operator|=(const SGRect &r)
{
    *this = *this | r;
    return *this;
}

inline SGRect& SGRect::operator&=(const SGRect &r)
{
    *this = *this & r;
    return *this;
}

inline SGRect SGRect::intersect(const SGRect &r) const
{
    return *this & r;
}

inline SGRect SGRect::intersected(const SGRect &other) const
{
    return intersect(other);
}

inline SGRect SGRect::unite(const SGRect &r) const
{
    return *this | r;
}

inline SGRect SGRect::united(const SGRect &r) const
{
     return unite(r);
}

inline bool operator==(const SGRect &r1, const SGRect &r2)
{
    return r1.x1==r2.x1 && r1.x2==r2.x2 && r1.y1==r2.y1 && r1.y2==r2.y2;
}

inline bool operator!=(const SGRect &r1, const SGRect &r2)
{
    return r1.x1!=r2.x1 || r1.x2!=r2.x2 || r1.y1!=r2.y1 || r1.y2!=r2.y2;
}


class SGRectF
{
public:
    SGRectF() { xp = yp = 0.; w = h = 0.; }
    SGRectF(const SGPointF &topleft, const SGSizeF &size);
    SGRectF(const SGPointF &topleft, const SGPointF &bottomRight);
    SGRectF(qreal left, qreal top, qreal width, qreal height);
    SGRectF(const SGRect &rect);

    bool isNull() const;

    bool isEmpty() const;

    bool isValid() const;

    SGRectF normalized() const;

    inline qreal left() const { return xp; }

    inline qreal top() const { return yp; }

    inline qreal right() const { return xp + w; }

    inline qreal bottom() const { return yp + h; }

    inline qreal x() const;

    inline qreal y() const;

    inline void setLeft(qreal pos);

    inline void setTop(qreal pos);

    inline void setRight(qreal pos);

    inline void setBottom(qreal pos);

    inline void setX(qreal pos) { setLeft(pos); }

    inline void setY(qreal pos) { setTop(pos); }

    inline SGPointF topLeft() const { return SGPointF(xp, yp); }

    inline SGPointF bottomRight() const { return SGPointF(xp+w, yp+h); }

    inline SGPointF topRight() const { return SGPointF(xp+w, yp); }

    inline SGPointF bottomLeft() const { return SGPointF(xp, yp+h); }

    inline SGPointF center() const;

    void setTopLeft(const SGPointF &p);

    void setBottomRight(const SGPointF &p);

    void setTopRight(const SGPointF &p);

    void setBottomLeft(const SGPointF &p);

    void moveLeft(qreal pos);

    void moveTop(qreal pos);

    void moveRight(qreal pos);

    void moveBottom(qreal pos);

    void moveTopLeft(const SGPointF &p);

    void moveBottomRight(const SGPointF &p);

    void moveTopRight(const SGPointF &p);

    void moveBottomLeft(const SGPointF &p);

    void moveCenter(const SGPointF &p);

    void translate(qreal dx, qreal dy);

    void translate(const SGPointF &p);

    SGRectF translated(qreal dx, qreal dy) const;

    SGRectF translated(const SGPointF &p) const;

    void moveTo(qreal x, qreal t);

    void moveTo(const SGPointF &p);

    void setRect(qreal x, qreal y, qreal w, qreal h);

    void getRect(qreal *x, qreal *y, qreal *w, qreal *h) const;

    void setCoords(qreal x1, qreal y1, qreal x2, qreal y2);

    void getCoords(qreal *x1, qreal *y1, qreal *x2, qreal *y2) const;

    inline void adjust(qreal x1, qreal y1, qreal x2, qreal y2);

    inline SGRectF adjusted(qreal x1, qreal y1, qreal x2, qreal y2) const;

    SGSizeF size() const;

    qreal width() const;

    qreal height() const;

    void setWidth(qreal w);

    void setHeight(qreal h);

    void setSize(const SGSizeF &s);

    SGRectF operator|(const SGRectF &r) const;

    SGRectF operator&(const SGRectF &r) const;

    SGRectF& operator|=(const SGRectF &r);

    SGRectF& operator&=(const SGRectF &r);

    bool contains(const SGPointF &p) const;

    bool contains(qreal x, qreal y) const;

    bool contains(const SGRectF &r) const;

    SGRectF unite(const SGRectF &r) const;

    SGRectF united(const SGRectF &other) const;

    SGRectF intersect(const SGRectF &r) const;

    SGRectF intersected(const SGRectF &other) const;

    bool intersects(const SGRectF &r) const;

    friend inline bool operator==(const SGRectF &r1, const SGRectF &r2);

    friend inline bool operator!=(const SGRectF &r1, const SGRectF &r2);

    SGRect toRect() const;

    SGRect toAlignedRect() const;

private:
    qreal xp;
    qreal yp;
    qreal w;
    qreal h;
};

inline bool operator==(const SGRectF &r1, const SGRectF &r2);
inline bool operator!=(const SGRectF &r1, const SGRectF &r2);

inline SGRectF::SGRectF(qreal aleft, qreal atop, qreal awidth, qreal aheight)
    : xp(aleft), yp(atop), w(awidth), h(aheight)
{
}

inline SGRectF::SGRectF(const SGPointF &atopLeft, const SGSizeF &asize)
{
    xp = atopLeft.x();
    yp = atopLeft.y();
    w = asize.width();
    h = asize.height();
}

inline SGRectF::SGRectF(const SGPointF &atopLeft, const SGPointF &abottomRight)
{
    xp = atopLeft.x();
    yp = atopLeft.y();
    w = abottomRight.x() - xp;
    h = abottomRight.y() - yp;
}

inline SGRectF::SGRectF(const SGRect &r)
    : xp(r.x()), yp(r.y()), w(r.width()), h(r.height())
{
}

inline bool SGRectF::isNull() const
{ return w == 0. && h == 0.; }

inline bool SGRectF::isEmpty() const
{ return w <= 0. || h <= 0.; }

inline bool SGRectF::isValid() const
{ return w > 0. && h > 0.; }

inline qreal SGRectF::x() const
{ return xp; }

inline qreal SGRectF::y() const
{ return yp; }

inline void SGRectF::setLeft(qreal pos) { qreal diff = pos - xp; xp += diff; w -= diff; }

inline void SGRectF::setRight(qreal pos) { w = pos - xp; }

inline void SGRectF::setTop(qreal pos) { qreal diff = pos - yp; yp += diff; h -= diff; }

inline void SGRectF::setBottom(qreal pos) { h = pos - yp; }

inline void SGRectF::setTopLeft(const SGPointF &p) { setLeft(p.x()); setTop(p.y()); }

inline void SGRectF::setTopRight(const SGPointF &p) { setRight(p.x()); setTop(p.y()); }

inline void SGRectF::setBottomLeft(const SGPointF &p) { setLeft(p.x()); setBottom(p.y()); }

inline void SGRectF::setBottomRight(const SGPointF &p) { setRight(p.x()); setBottom(p.y()); }

inline SGPointF SGRectF::center() const
{ return SGPointF(xp + w/2, yp + h/2); }

inline void SGRectF::moveLeft(qreal pos) { xp = pos; }

inline void SGRectF::moveTop(qreal pos) { yp = pos; }

inline void SGRectF::moveRight(qreal pos) { xp = pos - w; }

inline void SGRectF::moveBottom(qreal pos) { yp = pos - h; }

inline void SGRectF::moveTopLeft(const SGPointF &p) { moveLeft(p.x()); moveTop(p.y()); }

inline void SGRectF::moveTopRight(const SGPointF &p) { moveRight(p.x()); moveTop(p.y()); }

inline void SGRectF::moveBottomLeft(const SGPointF &p) { moveLeft(p.x()); moveBottom(p.y()); }

inline void SGRectF::moveBottomRight(const SGPointF &p) { moveRight(p.x()); moveBottom(p.y()); }

inline void SGRectF::moveCenter(const SGPointF &p) { xp = p.x() - w/2; yp = p.y() - h/2; }

inline qreal SGRectF::width() const
{ return w; }

inline qreal SGRectF::height() const
{ return h; }

inline SGSizeF SGRectF::size() const
{ return SGSizeF(w, h); }

inline void SGRectF::translate(qreal dx, qreal dy)
{
    xp += dx;
    yp += dy;
}

inline void SGRectF::translate(const SGPointF &p)
{
    xp += p.x();
    yp += p.y();
}

inline void SGRectF::moveTo(qreal ax, qreal ay)
{
    xp = ax;
    yp = ay;
}

inline void SGRectF::moveTo(const SGPointF &p)
{
    xp = p.x();
    yp = p.y();
}

inline SGRectF SGRectF::translated(qreal dx, qreal dy) const
{ return SGRectF(xp + dx, yp + dy, w, h); }

inline SGRectF SGRectF::translated(const SGPointF &p) const
{ return SGRectF(xp + p.x(), yp + p.y(), w, h); }

inline void SGRectF::getRect(qreal *ax, qreal *ay, qreal *aaw, qreal *aah) const
{
    *ax = this->xp;
    *ay = this->yp;
    *aaw = this->w;
    *aah = this->h;
}

inline void SGRectF::setRect(qreal ax, qreal ay, qreal aaw, qreal aah)
{
    this->xp = ax;
    this->yp = ay;
    this->w = aaw;
    this->h = aah;
}

inline void SGRectF::getCoords(qreal *xp1, qreal *yp1, qreal *xp2, qreal *yp2) const
{
    *xp1 = xp;
    *yp1 = yp;
    *xp2 = xp + w;
    *yp2 = yp + h;
}

inline void SGRectF::setCoords(qreal xp1, qreal yp1, qreal xp2, qreal yp2)
{
    xp = xp1;
    yp = yp1;
    w = xp2 - xp1;
    h = yp2 - yp1;
}

inline void SGRectF::adjust(qreal xp1, qreal yp1, qreal xp2, qreal yp2)
{ xp += xp1; yp += yp1; w += xp2 - xp1; h += yp2 - yp1; }

inline SGRectF SGRectF::adjusted(qreal xp1, qreal yp1, qreal xp2, qreal yp2) const
{ return SGRectF(xp + xp1, yp + yp1, w + xp2 - xp1, h + yp2 - yp1); }

inline void SGRectF::setWidth(qreal aw)
{ this->w = aw; }

inline void SGRectF::setHeight(qreal ah)
{ this->h = ah; }

inline void SGRectF::setSize(const SGSizeF &s)
{
    w = s.width();
    h = s.height();
}

inline bool SGRectF::contains(qreal ax, qreal ay) const
{
    return contains(SGPointF(ax, ay));
}

inline SGRectF& SGRectF::operator|=(const SGRectF &r)
{
    *this = *this | r;
    return *this;
}

inline SGRectF& SGRectF::operator&=(const SGRectF &r)
{
    *this = *this & r;
    return *this;
}

inline SGRectF SGRectF::intersect(const SGRectF &r) const
{
    return *this & r;
}

inline SGRectF SGRectF::intersected(const SGRectF &r) const
{
    return intersect(r);
}

inline SGRectF SGRectF::unite(const SGRectF &r) const
{
    return *this | r;
}

inline SGRectF SGRectF::united(const SGRectF &r) const
{
    return unite(r);
}

inline bool operator==(const SGRectF &r1, const SGRectF &r2)
{
    return sgFuzzyCompare(r1.xp, r2.xp) && sgFuzzyCompare(r1.yp, r2.yp)
           && sgFuzzyCompare(r1.w, r2.w) && sgFuzzyCompare(r1.h, r2.h);
}

inline bool operator!=(const SGRectF &r1, const SGRectF &r2)
{
    return !sgFuzzyCompare(r1.xp, r2.xp) || !sgFuzzyCompare(r1.yp, r2.yp)
           || !sgFuzzyCompare(r1.w, r2.w) || !sgFuzzyCompare(r1.h, r2.h);
}

inline SGRect SGRectF::toRect() const
{
    return SGRect(sgRound(xp), sgRound(yp), sgRound(w), sgRound(h));
}

#endif // SGRECT_H
