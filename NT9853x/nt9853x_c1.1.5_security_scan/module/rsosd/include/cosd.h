/********************************************************
  Copyright (C), 2007-2099,SZ-STREAMING Tech. Co., Ltd.
  File name: cosd.h
  Author:
  Date:
  Description:
 
  1.Date		: 2010/2/22
    Author	       : c47559
    Modification:         

********************************************************/
#ifndef __COSD_H__
#define __COSD_H__
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <string>
#include <deque>

#include "osderrorcode.h"
#include "cosddatatype.h"
#include "rs_securec.h"
////////////////////////////////////////////////////////////////////////////////
typedef unsigned char  uchar;
typedef unsigned char  quint8;
typedef signed char    qint8;
typedef unsigned short ushort;
typedef unsigned int   uint;

struct Glyph
{
    quint8 width;
    quint8 height;
    quint8 bytesPerLine;
    qint8 x;
    qint8 y;
    qint8 advance;
};

class RSText
{
public:
    RSText(FILE *fp, const char *text);
    ~RSText();

    void analyUnicode();
    Glyph* fontSizeInfo() const { return m_pGlyph; }
    ushort* unicodeInfo() const { return m_pUnicode; }
    int unicodeSize() const { return mLength; }
    int width() const;
    uchar** fontMatrix() const { return m_pMatrix; }
	void divideText(std::deque<std::string> &textLine, int maxLineWidth);
    void displayThaiFont(const ushort *unicode, int *top, int *above, int *below) const;
    bool hasArbic() const { return mIsIncArbic; }

    static FILE *openFontFile(const char *fileName);
    static void closeFontFile(FILE *fp);
    static int height() { return mPixelSize; }

private:
    int utf8ToUnicode(const char *utf, char *unicode);
	int nextWordSize(ushort* unicode, int length, void *info, bool reverse);
    int unicodeByteSize(ushort unicode);
    void freeMemory();
    inline bool isCJK(ushort unicode);
    inline int seekFile(uint offset);
    inline int readFile(void *pData, long size);


    FILE* m_pFp;
    Glyph* m_pGlyph;
    uchar** m_pMatrix;
    const char* m_pText;
    ushort* m_pUnicode;
    int mLength;
	int mColSpacing;
    bool mIsIncArbic;

    static int mPixelSize;
};

inline int RSText::seekFile(uint offset)
{ return fseek(m_pFp, offset, SEEK_SET); }

inline int RSText::readFile(void *pData, long size)
{ rs_memset_s(pData, size, 0, size); return fread(pData, 1, size, m_pFp); }

inline bool RSText::isCJK(ushort unicode)
{
    if ((unicode >= 0x30a0 && unicode <= 0x30ff)
            || (unicode >= 0x4e00 && unicode <= 0x9fcf)
            || (unicode >= 0xac00 && unicode <= 0xd7af))
        return true;

    return false;
}


////////////////////////////////////////////////////////////////////////////////
class COsd
{
    public:
        picturecache_t m_PictureCache[MAX_PICTURECACHE_NUM]; 
        unsigned char m_Alpha;

    public:
        COsd(unsigned char alpha);

    public:
        /*************************************************************
 
 
        *************************************************************/
        virtual int InitOsd(void *para = NULL) = 0;
        virtual int UnInitOsd(void *para = NULL) = 0;

        /*************************************************************
 
        *************************************************************/
        virtual int ClearOsd(int x, int y, int w, int h, void *para = NULL) = 0;

        /*************************************************************
 
        *************************************************************/
        virtual int ClearFullScreen(void *para = NULL) = 0;

        /*************************************************************
 
            x,y:    ；color:   ；other:        
        *************************************************************/
        virtual int DrawPixel(int x, int y, color_t color, void *other = NULL) = 0;

        /*************************************************************
 
        *************************************************************/
        virtual color_t GetPixel(int x, int y, void *other = NULL) = 0;

        /******************************************************************
 
        ******************************************************************/
        virtual bool ValidPixelCoordinates(int x, int y, void *other = NULL) = 0;

        /*set alpha */
        virtual void SetAlpha(unsigned char alpha);

        ////////////////////////////////////////////////////////////////////////////////////
         
        int LoadFont(const char *fileName);
        int UnloadFont();
        ///////////////////////////////////////////////////////////
        virtual int DrawFillBox(int x, int y, int w, int h, color_t color, void *other = NULL) = 0;
        virtual int TextOut(int x, int y, const char *pString, color_t color, void *other = NULL) = 0;
        virtual int TextOut(textoutattr_t *pString, void *other = NULL) = 0;
        virtual int DrawHorizontalLine(int x, int y, int length, color_t color, void *other = NULL) = 0;
        virtual int DrawVerticalLine(int x, int y, int height, color_t color, void *other = NULL) = 0;
        virtual int DrawRectangle(int x, int y, int w, int h, int thick, color_t color, void *other = NULL) = 0;
        virtual int AntiFlicker() = 0;
        virtual int AntiFlicker(int x,int y,int w,int h) = 0;
        virtual void* SetDrawParaType(int type) = 0;

private:
	
public:
	FILE *m_pFontFp;
};

#endif/*__OSD_H__*/
