/************************************************************

	FileName: snapjpgmanager.h
	Author:        Version :          Date:
	Description:
	Version:
	Function List:
	History:
	<author>  <time>   <version >   <desc>
************************************************************/

#ifndef __SNAPFUNCTIONS_H__
#define __SNAPFUNCTIONS_H__

#include <pthread.h>
#include <sgvector.h>
#include <stdlib.h>
#include <string.h>

#include "RSFrame.h"
#include "snapmanager.h"
#include "rfs.h"

#define SNAP_JPG_TIMEOUT 60

typedef struct _snappicinfo_{
	RS_U8 chn;
	RS_S8 reserved[7];
	record_time_t time;
	RS_S32 filesize;
	RS_S8  name[64];
	RS_S8  *pbuffer;
}SnapPicInfo_t;

RS_S32 GetSnapBufferSize(RS_S32 width);
bool SnapJpeg(SnapBuffer &buf, RSFrameHead &frameHead, int chn, quint32 key);

#if defined(CLOUDSTORAGEV2)
RS_S32 CloudSnapJpg(RS_S32 chn);
#endif

int SnapJpgForEventImage(int chn, RSFrameHead &frameHead, RS_U8 *pFrameData,
                         pic_info_t &picHead, RS_S8 *picBuf, RS_S32 bufLen,
                         RS_S32 picWidth, RS_S32 picHeight, RS_U8 *pVFrame = NULL);
int SnapJpgForEventImage(int chn, RSFrameHead &frameHead, RS_U8 *pFrameData,
                         pic_info_t &picHead, RS_S8 *picBuf, RS_S32 bufLen);
bool ScaleImage(RSFrameHead *pFrameHead, void *pSrcImg, int w, int h,
                void *pDstImg, int &dstImgBytes);

#if defined(PLATFORM_SHENGUANG)
int SnapJpgForSGPlatform(int chn, ALARM_TYPE_E type, SnapPicInfo_t *PicInfo);
#endif
#if defined(MINI_HTTP_SERVER)
RS_S32 SnapJpgForURL(RS_S32 chn, void *&buffer, unsigned int &size, unsigned char &StreamType);
#endif

int SnapJpgForRemote(int chn, SnapPicInfo_t *PicInfo);

#endif/*__SNAPFUNCTIONS_H__*/

