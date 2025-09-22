/************************************************************

    FileName: snapjpgmanager.cpp
    Author:        Version :          Date:
    Description:
    Version:
    Function List:
    1.
    History:
    <author>  <time>   <version >   <desc>
************************************************************/
#include "snapfunctions.h"

#include <malloc.h>
#include <math.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/mount.h>
#include <unistd.h>
#include <boost/typeof/typeof.hpp>
#include "sdkcp_api.h"
#include "recordthread.h"
#ifdef CLOUDSTORAGEV2
#include "cloudpro.h"
#endif
#include "upgrade.h"

#if defined(CLOUDSTORAGEV2)
RS_S32 CloudSnapJpg(RS_S32 chn)
{
    SnapBuffer img;
    #ifndef _SUPPORT_URMETHTTP_
	#if defined(_SDK_SC327DE_128M_) || defined(__PLATFORM_MTK_SSC335X__) || defined(_SDK_SC338Q_64M_)
	if (!SnapManager::GetImage(img, chn, 1280, 720))
    #elif defined(__PLATFORM_MTK_SSC379G__)
    if (!SnapManager::GetImage(img, chn, 3840, 2160))
	#else 
	if (!SnapManager::GetImage(img, chn, 1920, 1080))
	#endif
	#else
	if (!SnapManager::GetImage(img, chn, 1280, 720))
	#endif
	{
		return -1;
	}

    return CloudPro::instance()->write(chn, img.data(),img.size());
}
#endif

#if defined(PLATFORM_SHENGUANG)
int SnapJpgForSGPlatform(int chn, ALARM_TYPE_E type, SnapPicInfo_t *PicInfo)
{
    SnapBuffer img;
    if (SnapManager::GetImage(img, chn))
    {
        rs_memcpy_s(PicInfo->pbuffer, img.size(), img.data(), img.size());
        PicInfo->filesize = img.size();

        RS_TIME_S t;
        TimeTypeSwitch(&pgMainThread->m_RtcDateTime, &t);
        rs_sprintf_s(PicInfo->name, sizeof(PicInfo->name), "%s_20%02d_%02d_%02d_%02d_%02d_%02d.jpg", getChnFilePrefix(chn).c_str(),
                t.year, t.month, t.day, t.hour, t.minute, t.second);

        PicInfo->chn = chn;
        PicInfo->time.year   = t.year;
        PicInfo->time.month  = t.month;
        PicInfo->time.day    = t.day;
        PicInfo->time.hour   = t.hour;
        PicInfo->time.minute = t.minute;
        PicInfo->time.second = t.second;

        return RS_SUCCESS;
    }

    return RS_FAILURE;
}
#endif

int SnapJpgForRemote(int chn, SnapPicInfo_t *PicInfo)
{
    SnapBuffer img;
    if (SnapManager::GetImage(img, chn, 1280, 720))
    {
        rs_memcpy_s(PicInfo->pbuffer, img.size(), img.data(), img.size());
        PicInfo->filesize = img.size();

        return RS_SUCCESS;
    }

    return RS_FAILURE;
}

#if defined(MINI_HTTP_SERVER)
RS_S32 SnapJpgForURL(RS_S32 chn, void *&buffer, unsigned int &size, unsigned char & StreamType)
{

    SnapBuffer img;
    if(StreamType == 0)
    {
        if (!SnapManager::GetImage(img, chn, 1920,1080))
            return -1;
    }
    else if(StreamType == 1)
    {
        if (!SnapManager::GetImage(img, chn, 800,600))
            return -1;
    }
    else
    {
        return -1;
    }
    buffer = (RS_S8*)malloc(img.size());
    if (!buffer)
    {
        DEBUG("malloc size:%d error ...", img.size());
        return -1;
    }
    size = img.size();
    rs_memcpy_s(buffer, img.size(), img.data(), img.size());
    return 0;
}
#endif

/**
  */
static pthread_mutex_t gSnapCbLocker = PTHREAD_MUTEX_INITIALIZER;
bool SnapJpeg(SnapBuffer &buf, RSFrameHead &frameHead, int chn, quint32 key)
{
    quint8 quality = 75;
    bool equalRatio = true;
    Size_t stSnapSize;

    SnapManager::decomparessKey(key, (int&)stSnapSize.w, (int&)stSnapSize.h, quality, equalRatio);

    pthread_mutex_lock(&gSnapCbLocker);

    std::vector<char> snapFrameHead(sizeof(RSFrameHead), 0x0);
    std::vector<char> snapFrameBuff(MAX_SNAP_FILE_SIZE, 0x0);
    SdkCp::SnapParam_S stSnapParam{};
    stSnapParam.stResSize = SdkCp::ImgSize_S{(unsigned short)stSnapSize.w, (unsigned short)stSnapSize.h};
    stSnapParam.pFrameHead = snapFrameHead.data();
    stSnapParam.ps8PicBuf = snapFrameBuff.data();
    stSnapParam.u32BufSize = snapFrameBuff.size();

	if(Upgrade::Instance()->IsUpgrading())
	{
        pthread_mutex_unlock(&gSnapCbLocker);
        return false;
	}

    if(true != SdkCp::GetSnap(chn, &stSnapParam))
    {
        pthread_mutex_unlock(&gSnapCbLocker);
        DEBUG("SnapJpeg(chn=%d) failed !\n", chn);
        return false;
    }

    RSFrameHead *pstSnapHead = (RSFrameHead *)snapFrameHead.data();
    if(pstSnapHead->FrameSize == 0)
    {   
        pthread_mutex_unlock(&gSnapCbLocker);
        DEBUG("SnapJpeg(stSnapParam.stSnapFile.u32FileSize=0) failed!\n");
        return false;
    }
	
    buf.resize(pstSnapHead->FrameSize);
    rs_memcpy_s(buf.data(), buf.size(), snapFrameBuff.data(), buf.size());
    rs_memcpy_s(&frameHead, sizeof(RSFrameHead), snapFrameHead.data(), sizeof(RSFrameHead));

    pthread_mutex_unlock(&gSnapCbLocker);
    return true;
}

int SnapJpgForEventImage(int chn, RSFrameHead &frameHead, RS_U8 *pFrameData, pic_info_t &picHead, RS_S8 *picBuf, RS_S32 bufLen)
{
    return RS_SUCCESS;
}

int SnapJpgForEventImage(int chn, RSFrameHead &frameHead, RS_U8 *pFrameData,
                         pic_info_t &picHead, RS_S8 *picBuf, RS_S32 bufLen,
                         RS_S32 picWidth, RS_S32 picHeight, RS_U8 *pVFrame)
{
    return RS_SUCCESS;
}

bool ScaleImage(RSFrameHead *pFrameHead, void *pSrcImg, int w, int h,
                void *pDstImg, int &dstImgBytes)
{
    return true;
}
