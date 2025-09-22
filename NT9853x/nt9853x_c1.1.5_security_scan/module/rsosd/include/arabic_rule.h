/*
 *
 * 	File name: arabic_rule.h
 *	Author: yunhong yang (yyhfly2008@126.com)
 *	Date: 7/19/2012
 *	Description:
 *	History: draft
 */


#ifndef  __ARBIC_RULE_H__
#define  __ARBIC_RULE_H__

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_CNT_SET1	     29
#define MAX_CNT_SET2	     41
#define MAX_CNT_SET3	     4
#define PERSIAN_AlPHABET_CNT 6


#define IS_ARABIC(letter) ((letter >= 0x600 && letter <= 0x6FF) || \
                            (letter >= 0x750 && letter <= 0x77F) || \
                            (letter >= 0xFB50 && letter <= 0xFDFF) || \
                            (letter >= 0xFE70 && letter <= 0xFEFF))

#define IS_HEBREW(letter) (letter >= 0x590 && letter <= 0x5ff)

#define IS_NUM_LETTER(letter) ((letter >= 0x41 && letter <= 0x5a) || \
                                ((letter >= 0x61 && letter <= 0x7a)) || \
                                ((letter >= 0x30 && letter <= 0x39)))

#define IS_NUM(letter) (letter >= 0x30 && letter <= 0x39)

#define IS_SPACE(letter) (letter == 0x20)

typedef unsigned short 	WORD;

enum {
    POS_LAST = 0,
    POS_FIRST,
    POS_MIDILE,
    POS_ALONE
};


bool isIncludeHebrew(const WORD *wcs, int length);
bool isIncludeArbic(const WORD *wcs, int length);
void arabicRulesConvert(ushort* pStr, int length);
void reversalHebrew(ushort *pString, int length);

#ifdef __cplusplus
}
#endif

#endif
