#ifndef SGFONTMATRIX_H
#define SGFONTMATRIX_H

#include <sgstring.h>
#include <sgstringlist.h>
#include <sgrect.h>
#include <sgvector.h>
#include <sgfont.h>

#define FONTMETRICS_CACHE_SIZE (5 * 1024 * 1024)

class SGFontEngine;

struct DrawPositionInfo{
    int xOffset;
    int yOffset;
    SGVector<int>  xLineOffset;
    SGList<SGRect> lineRects;
};

struct PaintInfo{
    SGRect lineRect;
    SGVector<const GlyphBitmap*> glyphInfoList;
};


class SGFontMetrics
{
public:

    SGFontMetrics(const SGString& text, const SGFont &font,
                  int rowSpacing = 0, int colSpacing = 0);

    virtual ~SGFontMetrics();
 
    int lengthForPixel();
 
    void setWorpWrap(bool yes);
  
    const SGStringList &subText();// const { return mSubText; }

    const SGList<SGRect> &lineRects();
  
    SGVector<int> characterWidth();

    const SGVector<const GlyphBitmap *> glyphBitmap() const;

    const SGVector<SGVector<const GlyphBitmap *> > subGlyphBitmap() ;

    SGSize sizeHint();
 
    bool isRightToLeft() const;
 
    int textPixelSize();

    static int textPixelSize(SGString text, SGFont font = 16);

    static void thaiFontCheck(const ushort *unicode, int *top, int *above, int *below);
  
    void setAlignment(int flag = SG::AlignCenter);
    
    void setTextMinRect(int x = 0, int y = 0, int w = 0, int h = 0);
   
    const SGVector<PaintInfo> &paintInfoList();
    
    SGVector<int> charCombinationNum();
   
    static void setFontFile(const SGString& fileName, int cacheSize = FONTMETRICS_CACHE_SIZE);
   
    static void closeFontFile();
  
    static void clearFontCache();
   
    static void disableReverseAlignment(bool yes);

private:
    
    int divideText();

    int nextWordSize(ushort *unicode, int length, void *info, bool reverse);
    int unicodeByteSize(ushort unicode);
    int calcTextLength();
    inline bool isCJK(ushort unicode);
   
    inline bool isPunctuationMark(ushort unicode);

    SGStringList mSubText;
    SGVector<SGVector<const GlyphBitmap*> > mSubGlyphBitmap;
    SGVector<int> mCharCombination;
    SGVector<int> mCharWidth;
    SGList<SGRect> mLineRects; 
    SGString mText;
    SGFontEngine *m_pFontEngine;

    int mTextLength;
    int mRowSpacing;
    int mColSpacing;
    int mMaxLineWidth;            
    int mFontSize;
    bool m_bWordWrap;
    bool m_bItalic;

    int mAlignmentFlag;
    SGPoint mStartPoint;
    SGRect mTextRect;
    DrawPositionInfo mDrawPositionInfo;
    SGVector<PaintInfo> mPaintInfoList;
    bool m_bNeedDivideText;

    static bool m_bReverseAlignOff;
};

inline bool SGFontMetrics::isCJK(ushort unicode)
{
    if ((unicode >= 0x30a0 && unicode <= 0x30ff)
            || (unicode >= 0x4e00 && unicode <= 0x9fcf)
            || (unicode >= 0xac00 && unicode <= 0xd7af))
        return true;

    return false;
}

inline bool SGFontMetrics::isPunctuationMark(ushort unicode)
{
    
    unsigned short punctuationMarkTable[7] = {0x3001, 0x3002, 0xFF01, 0xFF1A, 0xFF1B, 0xFF0C, 0xFF1F};
    for (unsigned int m = 0; m < sizeof(punctuationMarkTable)/sizeof(unsigned short); ++m) {
        if (punctuationMarkTable[m] == unicode)
            return true;
    }

    return false;
}

#endif // SGFONTMATRIX_H
