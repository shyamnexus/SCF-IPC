#ifndef FONTPROPERTY_H
#define FONTPROPERTY_H
#include <sgglobal.h>
#include <sgatomic.h>

#define FONT_MAX_SIZE 255
#define FONT_MIN_SIZE 1

struct SGFontAttr {
    uchar fontsize;
    uchar italic : 1;
    uchar boldFace : 1;
    uchar outline : 1;
    uchar underline : 1;
};

struct FTGlyph {
    quint16 width;
    quint16 height;
    quint16 bytesPerLine;
    qint16 x;
    qint16 yUpper;
    qint16 yLower;
    qint16 advance;     
};

struct GlyphBitmap {
    FTGlyph sizeInfo;
    SGFontAttr fontAttr;
    uchar* fontMetrics;
    SGUcs2 unicode;
    SGAtomicInt ref;
};

#define GET_UNDERLINE_HEIGHT(a) (((a) >> 3) + 1)


#endif // FONTPROPERTY_H
