#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "arabic_rule.h"
#include "rs_securec.h"

const WORD arbicPosition[][4]= /*last，first，midile，alone*/
{
    { 0xfe80, 0xfe80, 0xfe80, 0xfe80},/*0x0621*/
    { 0xfe82, 0xfe81, 0xfe82, 0xfe81},
    { 0xfe84, 0xfe83, 0xfe84, 0xfe83},
    { 0xfe86, 0xfe85, 0xfe86, 0xfe85},
    { 0xfe88, 0xfe87, 0xfe88, 0xfe87},
    { 0xfe8a, 0xfe8b, 0xfe8c, 0xfe89},/*0x0626*/
    { 0xfe8e, 0xfe8d, 0xfe8e, 0xfe8d},
    { 0xfe90, 0xfe91, 0xfe92, 0xfe8f},
    { 0xfe94, 0xfe93, 0xfe93, 0xfe93},
    { 0xfe96, 0xfe97, 0xfe98, 0xfe95},
    { 0xfe9a, 0xfe9b, 0xfe9c, 0xfe99},
    { 0xfe9e, 0xfe9f, 0xfea0, 0xfe9d},
    { 0xfea2, 0xfea3, 0xfea4, 0xfea1},
    { 0xfea6, 0xfea7, 0xfea8, 0xfea5},
    { 0xfeaa, 0xfea9, 0xfeaa, 0xfea9},
    { 0xfeac, 0xfeab, 0xfeac, 0xfeab},
    { 0xfeae, 0xfead, 0xfeae, 0xfead},
    { 0xfeb0, 0xfeaf, 0xfeb0, 0xfeaf},
    { 0xfeb2, 0xfeb3, 0xfeb4, 0xfeb1},
    { 0xfeb6, 0xfeb7, 0xfeb8, 0xfeb5},
    { 0xfeba, 0xfebb, 0xfebc, 0xfeb9},
    { 0xfebe, 0xfebf, 0xfec0, 0xfebd},/*0x0636*/
    { 0xfec2, 0xfec3, 0xfec4, 0xfec1},/*0x0637*/
    { 0xfec6, 0xfec7, 0xfec8, 0xfec5},
    { 0xfeca, 0xfecb, 0xfecc, 0xfec9},
    { 0xfece, 0xfecf, 0xfed0, 0xfecd},
    { 0x63b, 0x63b, 0x63b, 0x63b},
    { 0x63c, 0x63c, 0x63c, 0x63c},
    { 0x63d, 0x63d, 0x63d, 0x63d},
    { 0x63e, 0x63e, 0x63e, 0x63e},
    { 0x63f, 0x63f, 0x63f, 0x63f},
    { 0x640, 0x640, 0x640, 0x640},/* '-'  0x0640*/
    { 0xfed2, 0xfed3, 0xfed4, 0xfed1},
    { 0xfed6, 0xfed7, 0xfed8, 0xfed5},
    { 0xfeda, 0xfedb, 0xfedc, 0xfed9},
    { 0xfede, 0xfedf, 0xfee0, 0xfedd},
    /*{0x644, 0xfedd, 0xfedf, 0xfee0, 0xfede},dengx add*/
    { 0xfee2, 0xfee3, 0xfee4, 0xfee1},
    { 0xfee6, 0xfee7, 0xfee8, 0xfee5},
    { 0xfeea, 0xfeeb, 0xfeec, 0xfee9},
    { 0xfeee, 0xfeed, 0xfeee, 0xfeed},
    { 0xfef0, 0xfeef, 0xfef0, 0xfeef},
    {0xfef2, 0xfef3, 0xfef4, 0xfef1},/*0x64a*/
};

const WORD persianAlphabetTab[][4]=  /* last,first,midile,alone */
{
    {0xfb57, 0xfb58, 0xfb59, 0xfb56},  /*0x067e*/
    {0xfb7b, 0xfb7c, 0xfb7d, 0xfb7a},  /*0x0686*/
    {0xfb8b, 0xfb8a, 0xfb8b, 0xfb8a},  /*0x0698*/
    {0xfb8f, 0xfb90, 0xfb91, 0xfb8e},  /*0x06a9*/
    {0xfb93, 0xfb94, 0xfb95, 0xfb92},  /*0x06af*/
    {0xfbfd, 0xfbfe, 0xfbff, 0xfbfc},  /*0x06cc*/
};

static WORD theSet1[MAX_CNT_SET1] = { 
    0x626,/*0*/
    0x628,
    0x62a,
    0x62b,
    0x62c,
    0x62d,/*5*/
    0x62e,
    0x633,
    0x634,
    0x635,
    0x636,/*10*/
    0x637,
    0x638,
    0x639,
    0x63a,
    0x641,/*15*/
    0x642,
    0x643,
    0x644,
    0x645,
    0x646,/*20*/
    0x647,
    0x64a,

    0x67e,/* Persian */
    0x686,
    0x698,/*25*/
    0x6a9,
    0x6af,
    0x6cc,/*28*/
};

static WORD theSet2[MAX_CNT_SET2] = { 
    0x622,/*0*/
    0x623,
    0x624,
    0x625,
    0x626,
    0x627,/*5*/
    0x628,
    0x629,
    0x62a,
    0x62b,
    0x62c,/*10*/
    0x62d,
    0x62e,
    0x62f,
    0x630,
    0x631,/*15*/
    0x632,
    0x633,
    0x634,
    0x635,
    0x636,/*20*/
    0x637,
    0x638,
    0x639,
    0x63a,
    0x641,/*25*/
    0x642,
    0x643,
    0x644,
    0x645,
    0x646,/*30*/
    0x647,
    0x648,
    0x649,
    0x64a,

    0x67e,/*35*/ /* Persian */
    0x686,
    0x698,
    0x6a9,
    0x6af,
    0x6cc,/*40*/
};

static WORD arabicSpecs[][2] = { 
    {0xFEF5, 0xFEF6},
    {0xFEF7, 0xFEF8},
    {0xFEF9, 0xFEFA},
    {0xFEFB, 0xFEFC},
};

/*
 
 
 */
static int isLinkPrev(const WORD wCode)
{
    if(wCode != 0)
    {
        WORD *pwData = (WORD*)theSet1;
        int low, high, mid;

        low = 0;
        high = MAX_CNT_SET1 - 1;

        while(low <= high)
        {
            mid = (high+low)/2;
            if(pwData[mid] == wCode)
                return 1;
            else if(wCode > pwData[mid])
                low = mid + 1;
            else
                high = mid - 1;
        }
    }

    return 0;
}

/*
 
 
 */
static int isLinkNext(const WORD wCode)
{
    if(wCode != 0)
    {
        WORD *pwData = (WORD*)theSet2;
        int low, high, mid;

        low = 0;
        high = MAX_CNT_SET2 - 1;

        while(low <= high)
        {
            mid = (high+low)/2;
            if(pwData[mid] == wCode)
                return 1;
            else if(wCode > pwData[mid])
                low = mid + 1;
            else
                high = mid - 1;
        }
    }

    return 0;
}

/*
 
*/
bool isIncludeHebrew(const WORD *wcs, int length)
{
    const WORD *sc = wcs;

    for(int i = 0; i < length; i++) {
        if(IS_HEBREW(sc[i]))
            return true;
    }

    return false;
}

/*
 
 
 */
bool isIncludeArbic(const WORD *wcs, int length)
{
    const WORD *sc = wcs;

    for(int i = 0; i < length; i++) {
        if(IS_ARABIC(sc[i]))
            return true;
    }
    return false;
}

/*
 
 
 */
static int convertRule1(const WORD wPrevCode, const WORD wCurCode, const WORD wNextCode)
{
    if(wCurCode >= 0x621 && wCurCode <= 0x64a)
    {
        int nPos = POS_ALONE;

        int bLinkPrev = isLinkPrev(wPrevCode);
        int bLinkNext = isLinkNext(wNextCode);

        if(bLinkPrev && bLinkNext)
            nPos = POS_MIDILE;
        else if(bLinkPrev)
            nPos = POS_LAST;
        else if(bLinkNext)
            nPos = POS_FIRST;

        return arbicPosition[wCurCode-0x621][nPos];
    }

    return -1;
}

/*
 
 
 */
static int convertRule2(const WORD wPrevCode, const WORD wCurCode, const WORD wNextCode)
{
    if(wCurCode == 0x644)
    {
        static WORD theSet3[MAX_CNT_SET3] = {0x622, 0x623, 0x625, 0x627};
        WORD i = 0;
        for(i = 0; i < MAX_CNT_SET3; i++)
        {
            if(theSet3[i] == wNextCode)
                break;
        }
        if(i != MAX_CNT_SET3)
            return arabicSpecs[i][isLinkPrev(wPrevCode)];
    }
    return -1;
}


 
int convertRule3(const WORD wPrevCode, const WORD wCurCode, const WORD wNextCode)
{
    int i;
    WORD PersianAlphabets[] = {0x67e, 0x686, 0x698, 0x6a9, 0x6af, 0x6cc};

    if(wCurCode >= 0x600 && wCurCode <= 0x6ff)
    {
        for(i = 0; i < PERSIAN_AlPHABET_CNT; i++)
        {
            if(wCurCode == PersianAlphabets[i])
                break;
        }

        if(i < PERSIAN_AlPHABET_CNT)
        {
            int nPos = POS_ALONE;
            int bLinkPrev = isLinkPrev(wPrevCode);
            int bLinkNext = isLinkNext(wNextCode);

            if(bLinkPrev && bLinkNext)
                nPos = POS_MIDILE;
            else if(bLinkPrev)
                nPos = POS_LAST;
            else if(bLinkNext)
                nPos = POS_FIRST;

            return persianAlphabetTab[i][nPos];
        }
    }

    return -1;
}

void arabicRulesConvert(ushort* pStr, int length)
{
    if (!pStr)
        return;

    ushort* unicode = (ushort*)malloc((length + 1) * sizeof(ushort));
    if (!unicode) {
        DEBUG("Malloc unicode failed.\n");
        return;
    }
    bzero(unicode, (length + 1) * sizeof(ushort));
    rs_memcpy_s(unicode, (length + 1) * sizeof(ushort), pStr, length * sizeof(ushort));

    ushort prevCode = 0;
    ushort nextCode = 0;

    
    for(int i = 0; i < length; ++i) {
        if (IS_ARABIC(unicode[i])) {
            if (i > 0)
                prevCode = unicode[i - 1];
            else
                prevCode = 0;

            if (i < length - 1)
                nextCode = unicode[i + 1];
            else
                nextCode = 0;

            int destCode = convertRule2(prevCode, unicode[i], nextCode);
            if (destCode == -1) {
                destCode = convertRule3(prevCode, unicode[i], nextCode);
                if (destCode == -1)
                    destCode = convertRule1(prevCode, unicode[i], nextCode);
            }

            if (destCode != -1) // convert success
                pStr[i] = destCode;
            else
                pStr[i] = unicode[i];
        } else {
            pStr[i] = unicode[i];
        }
    }

    rs_memcpy_s(unicode, (length + 1) * sizeof(ushort), pStr, length * sizeof(ushort));

    ushort *pR1 = unicode;
    ushort *pR2 = pR1;
    ushort *pRTail = unicode + length - 1;
    ushort *pW = pStr;

    /*               ，              ，  ，    ，    
 
 
 
     */
    while (pR2 <= pRTail) {
        bool bNeedReverse = IS_ARABIC(*pR2) || (pR2 != pR1 && (IS_SPACE(*pR2) || IS_NUM(*pR2)));
        if (!bNeedReverse || pR2 == pRTail) {
            if (pR2 != pR1) {
                if (!bNeedReverse) {
                    pR2--;
                    while (pR2 > pR1 && IS_SPACE(*pR2))     
                        pR2--;
                }

                ushort *pR = pR2;
                while (pR >= pR1) {   
                    if (IS_NUM(*pR)) {
                        ushort *pRNum2 = pR;
                        ushort *pRNum1 = pRNum2 - 1;
                        while (pRNum1 >= pR1 && IS_NUM(*pRNum1))
                            pRNum1--;

                        ushort *pRNum = pRNum1 + 1;
                        while (pRNum <= pRNum2)
                            *pW++ = *pRNum++;

                        pR = pRNum1;
                    } else {
                        *pW++ = *pR--;
                    }
                }
            } else {
                *pW++ = *pR2;
            }

            pR2++;
            pR1 = pR2;
        } else {
            pR2++;
        }
    }

    free(unicode);
}

void reversalHebrew(ushort *pString, int length)
{
    if (!pString)
        return;

    ushort* unicode = (ushort*)malloc((length + 1) * sizeof(ushort));
    if (!unicode) {
        DEBUG("Malloc unicode failed.\n");
        return;
    }

    rs_memcpy_s(unicode, (length + 1) * sizeof(ushort), pString, length * sizeof(ushort));

    ushort *pR1 = unicode;
    ushort *pR2 = pR1;
    ushort *pRTail = unicode + length - 1;
    ushort *pW = pString;

     
    while (pR2 <= pRTail) {
        bool bNeedReverse = IS_HEBREW(*pR2) || (pR2 != pR1 && (IS_SPACE(*pR2) || IS_NUM(*pR2)));
        if (!bNeedReverse || pR2 == pRTail) {
            if (pR2 != pR1) {
                if (!bNeedReverse) {
                    pR2--;
                    while (pR2 > pR1 && IS_SPACE(*pR2))
                        pR2--;
                }

                ushort *pR = pR2;
                while (pR >= pR1) {
                    if (IS_NUM(*pR)) {
                        ushort *pRNum2 = pR;
                        ushort *pRNum1 = pRNum2 - 1;
                        while (pRNum1 >= pR1 && IS_NUM(*pRNum1))
                            pRNum1--;

                        ushort *pRNum = pRNum1 + 1;
                        while (pRNum <= pRNum2)
                            *pW++ = *pRNum++;

                        pR = pRNum1;
                    } else {
                        *pW++ = *pR--;
                    }
                }
            } else {
                *pW++ = *pR2;
            }

            pR2++;
            pR1 = pR2;
        } else {
            pR2++;
        }
    }

    free(unicode);
}
