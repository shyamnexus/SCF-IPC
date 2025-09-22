/********************************************************
  Copyright (C), 2007-2099,SZ-STREAMING Tech. Co., Ltd.
  File name:
    osderrorcode.h
  Author:
  Date:
  Description:
  1.Date		: 2010/2/22
    Author	       : c47559
    Modification:         

********************************************************/
#ifndef __COSDDATATYPE_H__
#define __COSDDATATYPE_H__
#include "commontype.h"
#include "commondef.h"
//#include "rs_type.h"
//#include "rscommondatatype.h"

 
#define MAX_BYTES_PERFONTFILE		(1024*1024*1024)

 
#define MAX_BYTES_PERLETTER  72

#define color_t unsigned short  

typedef enum _font_{ 
    FONT_24x24_FIXED, 
    FONT_24X24_FREE, 
    FONT_16X16_FIXED,
    FONT_UNKNOWN,
    FONT_MAX
}font_t;

typedef enum _loadfontmode_{ 
    LFM_FILE, 
    LFM_MEMORY, 
    LFM_UNKNOWN
}loadfontmode_t;

typedef enum _fontchinesenglish_{ 
    FCT_HZ24x24,
    FCT_ENGLISH24x24_FIXED,
    FCT_ENGLISH24x24_FREE,
    FCT_HZ16x16,
    FCT_ENGLISH16x16_FIXED,
    FCE_UNKNOWN,
}fontchinesenglish_t;

typedef struct _fontinfo_{   
    int HzFd, EnglishFd; 
    unsigned char *pHzBuffer, *pEnglishBuffer; 
    int HzLetterSize, EnglishLetterSize; 
    int HzFileSize, EnglishFileSize;
    fontchinesenglish_t HzFont, EnglishFont;
    bool init;
}fontinfo_t;

typedef struct _textoutattr_{ 
    int x, y; 
    const char *string; 
    color_t color; 
    bool UseBgColor; 
    color_t bg; 
}textoutattr_t;


/***************************************************
 
 
 **************************************************/
typedef enum _picturecoodinatemode_{
    PCM_LEFTUP, 
    PCM_RIGHTUP, 
    PCM_LEFTBOTTOM, 
    PCM_RIGHTBOTTOM, 
    PCM_BOTTOMCENTER 
}picturecoodinatemode_t;

 
typedef struct _picturepeculiarity_{
    /*     ，            ALPHA ，        
 
           */
    color_t TransparentColor;
     
    Rect_t SubPicture;
    picturecoodinatemode_t pcm; 
    bool cache; 
    bool UseTransColor; 
    bool UseSubPic; 
    bool UseSubButtonPic;  //xiaona 2010-08-19
}picturepeculiarity_t;

extern picturepeculiarity_t gDefaultPicturePeculiarityType1;
extern picturepeculiarity_t gDefaultPicturePeculiarityType2;

/**************************************************************
 
 
 *************************************************************/

#define MAX_PICTURECACHE_NUM	 250 	//xiaona 20100820
typedef struct _picturecache_{
    char *pPictureName; 
     
    void *info1, *info2;
    int wide,height;
    unsigned short *pCache; 
    unsigned long Offset;
    PICTURE_TYPE_E PictureType; 
}picturecache_t;

enum LANG_ENC
{
    CP932 = 0,/*japan shift-jis*/
    CP936,/*CP936*/
    CP949,/*korean*/
    CP950,/*big5*/
    CP1250,/*central europe*/
    CP1251,/*cyrillic*/
    CP1252,/*latin*/
    CP1253,/*greek*/
    CP1254,/*turkish*/
    CP1255,/*hebrew*/
    CP1256,/*arabic*/
    CP1257,/*baltic*/
    CP1258,/*vietnam*/
    CP874,	/*tai*/
    ENCBUTT,
};

enum EOSDLANG
{
    OSD_ENGLISH,
    OSD_CHINESE,
    OSD_HEBREW,
    OSD_PERSION,
    OSD_ARABIC,
    OSD_LANG_BUTT
};

#endif/*__COSDDATATYPE_H__*/

