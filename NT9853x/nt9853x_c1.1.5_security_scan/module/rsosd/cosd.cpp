/********************************************************
  Copyright (C), 2007-2099,SZ-STREAMING Tech. Co., Ltd.
  File name:
    osd.cpp
  Author:

  Date:
  Description:
  1.Date		: 2010/2/22
    Author	       : c47559
    Modification:         

********************************************************/
#include "cosd.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
//#include "osddebug.h"
#include "arabic_rule.h" /*Arabic display*/

////////////////////////////////////////////////////////////////////////////////
/*
 *******************************************************************************
 * date       : 2014/11/27
  *
                     struct Glyph
                    {
                        quint8 width;                       
                        quint8 height;                      
                        quint8 bytesPerLine;                     
                        qint8 x;                                 
                        qint8 y;                                 
                        qint8 advance;                    
                    };

 
                  bytesPerLine * height   ，               。
 
 
};
 *******************************************************************************
*/

struct Header
{
    char magic[4];
    quint8 pixelSize;
};

static int obtainFontLen(const char *text)
{
    if (!text)
        return 0;

    const char* pStr = text;
    int length = 0;

    while (*pStr != '\0')
    {
        int temp = 0x80;
        int num = 0;
        if ((*pStr & temp) == 0)
        {
            length++;
            num++;
        }
        else
        {
            while (*pStr & temp)
            {
                num++;
                temp >>= 1;
            }
            length++;
        }

        pStr += num;
    }

    return length;
}

int RSText::mPixelSize = 0;

RSText::RSText(FILE *fp,const char *text)
    : m_pFp(fp),m_pGlyph(0), m_pMatrix(0), m_pText(text),
      m_pUnicode(0), mLength(0), mColSpacing(0), mIsIncArbic(false)
{
}

RSText::~RSText()
{
    freeMemory();
}

void RSText::analyUnicode()
{
    mLength = obtainFontLen(m_pText);
    m_pUnicode = (ushort*)malloc(mLength * sizeof(ushort));
    if (!m_pUnicode)
    {
        DEBUG("malloc unicode data failed.\n");
        return;
    }
    rs_memset_s(m_pUnicode, mLength * sizeof(ushort), 0, mLength * sizeof(ushort));

    const char* textPos = m_pText;
    for(int i=0; i<mLength; ++i)
    {
        char unicode[2] = {0};
        int size = utf8ToUnicode(textPos, unicode);
        m_pUnicode[i] = unicode[0] << 8 | unicode[1];
        textPos += size;
    }

     
    if (isIncludeHebrew(m_pUnicode, mLength)) 
    {
        mIsIncArbic = true;
        reversalHebrew(m_pUnicode, mLength);
    }
    else if (isIncludeArbic(m_pUnicode, mLength)) 
    {
        mIsIncArbic = true;
        arabicRulesConvert(m_pUnicode, mLength);
    }

    if (mLength)
    {
        m_pGlyph = (Glyph*)malloc(mLength * sizeof(Glyph));
        if (!m_pGlyph)
        {
            DEBUG("malloc glyph data failed.\n");
            return;
        }
        rs_memset_s(m_pGlyph, mLength * sizeof(Glyph), 0, mLength * sizeof(Glyph));

        m_pMatrix = (uchar**)malloc(mLength * sizeof(uchar*));
        if (!m_pMatrix)
        {
            DEBUG("malloc text matrix data failed.\n");
            return;
        }
        rs_memset_s(m_pMatrix, mLength * sizeof(uchar*), 0, mLength * sizeof(uchar*));

        for(int i=0; i<mLength; ++i)
        {
            if (seekFile(m_pUnicode[i] * 4) < 0)
                return;

            uchar data[4] = {0};
            if (!readFile(data, 4))
                return;

            uint addr = data[0] | data[1] << 8 | data[2] << 16 | data[3] << 24;
            if (seekFile(addr) < 0)
                return;

            if (!readFile(&m_pGlyph[i], sizeof(Glyph)))
                return;

			size_t bytesPerLine = m_pGlyph[i].bytesPerLine;
			size_t height = m_pGlyph[i].height;
			
			if (bytesPerLine == 0 || height == 0) {
                DEBUG("malloc Matrix data failed.\n");
                return;
			}
			
			if (bytesPerLine > SIZE_MAX / height) {
                DEBUG("malloc Matrix data failed.\n");
                return;
			}

            size_t dataLine = bytesPerLine * height;
			
            if (dataLine == 0)
                continue;

            m_pMatrix[i] = (uchar*)malloc(dataLine * sizeof(uchar));
            if (!m_pMatrix[i])
            {
                DEBUG("malloc Matrix data failed.\n");
                return;
            }

            if (!readFile(m_pMatrix[i], dataLine))
                return;
        }
    }
	
}

int RSText::width() const
{
    if (!m_pUnicode || !m_pGlyph)
        return 0;

    int idx = 0;
    int textW = 0;
    while (idx < mLength)
    {
        if (m_pUnicode[idx] >= 0xe00 && m_pUnicode[idx] <= 0xe7f)
        {
            int top = 0, above = 0, below = 0;
            displayThaiFont(m_pUnicode + idx, &top, &above, &below);
            int w = m_pGlyph[idx].advance;

            if (above)
            {
                w = w >= m_pGlyph[idx + above].advance ? w : m_pGlyph[idx + above].advance;
                idx++;
            }

            if (top)
            {
               w = w >= m_pGlyph[idx + top].advance ? w : m_pGlyph[idx + top].advance;
               idx++;
            }

            if (below)
            {
                w = w >= m_pGlyph[idx + below].advance ? w : m_pGlyph[idx + below].advance;
                idx++;
            }

            textW += w;
        }
        else
            textW += m_pGlyph[idx].advance;

        idx++;
    }

    return textW;
}

void RSText::divideText(std::deque<std::string> &textLine, int maxLineWidth)
{
    int fontLen = unicodeSize();
    Glyph* sizeInfo = fontSizeInfo();
    ushort* unicode = unicodeInfo();
    int index = 0;
    int line = 0;
    std::string subStr;

    if (m_pText[0] == '\0')
        return;

    int singleLength = 0;
    int byteSize = 0;

    
    if (hasArbic()) {
        index = fontLen - 1;
        while (index >= 0) {
            if (!subStr.empty()) {
                int prev = index - 1;
                if (prev >= 0 && unicode[prev] == 0x20) {
                    int size = nextWordSize((unicode + fontLen - 1) - prev, prev,
                                            (sizeInfo + fontLen - 1) - prev, true);
                    int curLength = singleLength + size + mColSpacing;
                    if (curLength > maxLineWidth) {
                        textLine.push_front(subStr);
                        singleLength = 0;
                        subStr.clear();
                        line++;
                    }
                }
            }

            int singleWordSize = unicodeByteSize(unicode[index]);
            singleLength += sizeInfo[index].advance + mColSpacing;
            for(int i = 0; i < singleWordSize; ++i)
                subStr += m_pText[byteSize + i];

            byteSize += singleWordSize;

            if (unicode[index] == '\n') {
                textLine.push_front(subStr.substr(0, subStr.size() - 1));
                singleLength = 0;
                subStr.clear();
                line++;
            }

            index--;
        }
    } else {
        while (index < fontLen) {
            if (isCJK(unicode[index])) {   
                if (!subStr.empty()) {
                    int curLength = singleLength + sizeInfo[index].advance + mColSpacing;
                    if (curLength > maxLineWidth) {
                        textLine.push_back(subStr);
                        singleLength = 0;
                        subStr.clear();
                        line++;
                    }
                }

                for(int i = 0; i < 3; ++i)
                    subStr += m_pText[byteSize + i];

                byteSize += unicodeByteSize(unicode[index]);
                singleLength += sizeInfo[index].advance + mColSpacing;

                 
                int next = index + 1;
                if (!subStr.empty()
                        && next < fontLen && !isCJK(unicode[next])) {
                    int curLength = singleLength + nextWordSize(&unicode[next], fontLen - next,
                                                                &sizeInfo[next], false);
                    if (curLength > maxLineWidth) {
                        textLine.push_back(subStr);
                        singleLength = 0;
                        subStr.clear();
                        line++;
                    }
                }
            } else {   
                if (index >= 1 && unicode[index - 1] == 0x20) {
                    if (!subStr.empty()) {
                        int size = nextWordSize(unicode + index, fontLen - index, sizeInfo + index, false);
                        int curLength = singleLength + size + mColSpacing;
                        if (curLength > maxLineWidth) {
                            textLine.push_back(subStr);
                            singleLength = 0;
                            subStr.clear();
                            line++;
                        }
                    }
                }

                
                if (unicode[index] >= 0xe00 && unicode[index] <= 0xe7f) {
                    int top = 0, above = 0, below = 0;
                    displayThaiFont(unicode + index, &top, &above, &below);
                    int w = sizeInfo[index].advance;

                    for(int i = 0; i < 3; ++i)
                        subStr += m_pText[byteSize + i];

                    byteSize += unicodeByteSize(unicode[index]);

                    if (above) {
                        for(int i = 0; i < 3; ++i)
                            subStr += m_pText[byteSize + i];

                        w = w >= sizeInfo[index + above].advance ? w : sizeInfo[index + above].advance;
                        byteSize += unicodeByteSize(unicode[index + above]);
                        index++;
                    }

                    if(top) {
                        for(int i = 0; i < 3; ++i)
                            subStr += m_pText[byteSize + i];

                        w = w >= sizeInfo[index + top].advance ? w : sizeInfo[index + top].advance;
                        byteSize += unicodeByteSize(unicode[index + top]);
                        index++;
                    }

                    if (below) {
                        for(int i = 0; i < 3; ++i)
                            subStr += m_pText[byteSize + i];

                        w = w >= sizeInfo[index + below].advance ? w : sizeInfo[index + below].advance;
                        byteSize += unicodeByteSize(unicode[index + below]);
                        index++;
                    }

                    singleLength += w + mColSpacing;
                } else {
                    int size = unicodeByteSize(unicode[index]);
                    singleLength += sizeInfo[index].advance + mColSpacing;
                    for(int i = 0; i < size; ++i)
                        subStr += m_pText[byteSize + i];

                    byteSize += size;
                }
            }

            if (unicode[index] == '\n') {
                textLine.push_back(subStr.substr(subStr.size() - 1));
                singleLength = 0;
                subStr.clear();
                line++;
            }

            index++;
        }
    }

    
    if (!subStr.empty()) {
        textLine.push_back(subStr);
        line++;
    }
}

int RSText::nextWordSize(ushort* unicode, int length, void *info, bool reverse)
{
    if (!unicode)
        return 0;

    Glyph* sizeInfo = reinterpret_cast<Glyph*>(info);
    int size = 0;
    if (reverse) {
        int index = length - 1;
        while (index >= 0 && unicode[index] != 0x20) {
            size += sizeInfo[index].advance + mColSpacing;
            index--;
        }
    } else {
        for (int i = 0; i < length; i++) {
            if (isCJK(unicode[i])) {
                if (i == 0) /* first char is CJK, can break */
                    size = sizeInfo[i].advance + mColSpacing;

                break;
            }

            if (unicode[i] == 0x20) /* white space */
                break;

            if (unicode[i] >= 0xe00 && unicode[i] <= 0xe7f) {
                int top = 0, above = 0, below = 0;
                displayThaiFont(&unicode[i], &top, &above, &below);

                int w = sizeInfo[i].advance;
                if (above)
                    w = w >= sizeInfo[i + above].advance ? w : sizeInfo[i + above].advance;

                if (top)
                    w = w >= sizeInfo[i + top].advance ? w : sizeInfo[i + top].advance;

                if (below)
                    w = w >= sizeInfo[i + below].advance ? w : sizeInfo[i + below].advance;

                size += w + mColSpacing;
            }  else {
                size += sizeInfo[i].advance + mColSpacing;
            }
        }
    }

    return size;
}

int RSText::unicodeByteSize(ushort unicode)
{
    int size = 0;

    
    if ((unicode >= 0xfb50 && unicode <= 0xfdff) || (unicode >= 0xfe70 && unicode <= 0xfeff)
            || (unicode >= 0x590 && unicode <= 0x6ff))
    {
        size = 2;
    }
    else
    {
        if (unicode < 0x80)
            size = 1;
        else if (unicode >= 0x80 && unicode < 0x800)
            size = 2;
        else if (unicode >= 0x800/* && unicode <= 0xffff*/)
            size = 3;
    }

    return size;
}

/*
 *******************************************************************************
 * function   : displayThaiFont
 
 
 
 *                                   -------
 
 *                                   -------
 
 *                                   -------
 
 *
  *
 
 
 *******************************************************************************
*/
void RSText::displayThaiFont(const ushort *unicode, int *top, int *above, int *below) const
{
    bool ThreeBytes = false;

    if(unicode[0] >= 0x0e01 && unicode[0] <= 0x0e2e &&  (unicode[0] != 0x0e24)
            && (unicode[0] != 0x0e26) && (unicode[1] >> 8) == 0x0e) 
    {
        if((unicode[1] & 0xff)!='\0')
        {
            switch(unicode[1] & 0xff)
            {
                case 0x38: 
                case 0x39:
                        *below = 1;
                        ThreeBytes = true;
                        break;

                case 0x31: 
                case 0x34:
                case 0x35:
                case 0x36:
                case 0x37:
                        *above = 1;
                        ThreeBytes = true;
                        break;

                case 0x48: 
                case 0x49:
                case 0x4a:
                case 0x4b:
                        *top = 1;
                        break;

                case 0x47: 
                case 0x4c:
                case 0x4d:
                case 0x4e:
                        *above = 1;
                        break;

                case 0x3a: 
                        *below = 1;
                        break;

                default:
                        break;
            }
        }

        if(ThreeBytes && ((unicode[2] & 0xff) != '\0') && ((unicode[2] >> 8)) == 0x0e)
        {
            switch(unicode[2] & 0xff)
            {
                case 0x48://TONE
                case 0x49:
                case 0x4a:
                case 0x4b:
                    *top = 2;
                    break;

                case 0x4c:// AD1
                case 0x4d:
                if(unicode[*above] == 0x0e34 || unicode[*below] == 0x0e38) // AV1 , BV1
                        *top = 2;
                    break;

                case 0x47:// AD2
                    if(unicode[*above] == 0x0e35 || unicode[*above] == 0x0e37) // AV3
                        *top = 2;
                    break;

                default:
                    break;
            }
        }
    }
}

void RSText::freeMemory()
{
    if (m_pGlyph)
    {
        free(m_pGlyph);
        m_pGlyph = NULL;
    }

    if (m_pMatrix)
    {
        for(int i=0; i<mLength; ++i)
        {
            if (m_pMatrix[i])
            {
                free(m_pMatrix[i]);
                m_pMatrix[i] = NULL;
            }
        }

        free(m_pMatrix);
    }

    if (m_pUnicode)
    {
        free(m_pUnicode);
        m_pUnicode = NULL;
    }
}

FILE *RSText::openFontFile(const char *fileName)
{
    FILE *fp = fopen(fileName, "rb");
    if (!fp) {
        DEBUG("[RSOsd]: open font(%s) failed !!!\n", fileName);
        exit(1);
    }

    Header fontHeader;
    fseek(fp, -sizeof(fontHeader), SEEK_END);
    fread(&fontHeader, 1, sizeof(fontHeader), fp);

    if (!(fontHeader.magic[0] == 'q' && fontHeader.magic[1] == 'p'
         && fontHeader.magic[2] == 'f' && fontHeader.magic[3] == '2')) {
        DEBUG("[RSOsd]: font(%s) format error !!!.\n", fileName);
        exit(1);
    }

    mPixelSize = fontHeader.pixelSize;
    DEBUG("[RSOsd]: open font(%s) success !\n", fileName);

	return fp;
}

void RSText::closeFontFile(FILE *fp)
{
	if (!fp)
		return;
	
	fclose(fp);
}

/*
 *******************************************************************************
 * function   : utf8ToUnicode
  *                    ucs2              |                 utf-8
 *              ---------------------------------------------------------
 *              0x0000----0x007f        |       0xxxxxxx
 *              0x0080----0x07ff        |       110xxxxx 10xxxxxx
 *              0x0800----0xffff        |       1110xxxx 10xxxxxx 10xxxxxx
 *
 *******************************************************************************
*/
int RSText::utf8ToUnicode(const char *utf, char *unicode)
{
    if (!utf || !unicode)
        return 0;

    int num = 0;
    int temp = 0x80;

    if ((utf[0] & temp) == 0)
    {
        unicode[0] = 0;
        unicode[1] = utf[0];
        num = 1;
    }
    else
    {
        while (utf[0] & temp)
        {
            ++num;
            temp >>= 1;
        }

        switch (num)
        {
            case 2:
                unicode[0] = ((utf[0] >> 2) & 0x07);
                unicode[1] = (((utf[0]& 0x03) <<6) |(utf[1] & 0x3F));
                break;

            case 3:
                unicode[0] = ((utf[0] & 0x0F) << 4) | ((utf[1] >> 2) & 0x0F);
                unicode[1] = ((utf[1] & 0x03) << 6) + (utf[2] & 0x3F);
                break;

        default:
            return 0;
        }
    }

    return num;
}
////////////////////////////////////////////////////////////////////////////////

picturepeculiarity_t gDefaultPicturePeculiarityType1 = { 
    0, {0, 0, 0, 0}, PCM_LEFTUP, true, false, false};
picturepeculiarity_t gDefaultPicturePeculiarityType2 = { 
    0, {0, 0, 0, 0}, PCM_LEFTUP, false, false, false};

/*********************************************************************
    Function:
    Description:
    Calls:
      Called By:
    parameter:
      Return:
      author:
********************************************************************/
COsd::COsd(unsigned char alpha)
{
    int i;

    for(i = 0; i < MAX_PICTURECACHE_NUM; i ++)
    {
        m_PictureCache[i].pPictureName = NULL;
        m_PictureCache[i].info1 = NULL;
        m_PictureCache[i].info2 = NULL;
        m_PictureCache[i].pCache = NULL;
        m_PictureCache[i].wide = 0;
        m_PictureCache[i].height = 0;
        m_PictureCache[i].Offset = 0;
        m_PictureCache[i].PictureType = PIC_UNKNOWN;
    }

    m_Alpha = alpha;

}

void COsd::SetAlpha(unsigned char alpha)
{
    m_Alpha = alpha;
}

int COsd::UnloadFont()
{
    RSText::closeFontFile(m_pFontFp);
    return OEC_SUCCESS;
}

int COsd::LoadFont(const char *fileName)
{
    m_pFontFp = RSText::openFontFile(fileName);
	
    return OEC_SUCCESS;
}
