/******************************************************************************
File Name     : videowriter.h
Version       : V0.0.1
Author        : LiangLiCan
Created       : 2018/07/31
Description   :          
Modification:
******************************************************************************/
#ifndef __VIDEOWRITER_H__
#define __VIDEOWRITER_H__

#include <string>
//#include "rs_type.h"
#include "RSAVIRecordFile.h"
#include "RSMP4RecordFile.h"
#include "RSPrivateRecordFile.h"
//#include "RSRecordType.h"
#include "commondef.h"
//#include "rscommondatatype.h"
#define ALIGN8(n)  (((n) + 7)/8*8)


enum VIDEO_WRITE_TYPE_E
{
	VWT_NORMAL,
	VWT_MOTION,
	VWT_IO_ALARM,
	VWT_PIR,
	VWT_PID,
	VWT_LCD,
	VWT_SOD,
	VWT_PD,
	VWT_CC,
	VWT_FD,
	VWT_BUTT
};

class CVideowriter
{
private:
	CVideowriter();
	~CVideowriter();
	static CVideowriter *m_pInstance;
	RS_S32 m_aReaderId[MAX_CHN_NUM];
	RS_S32 m_aRecordTime[MAX_CHN_NUM];  
	CBaseRecordFile *m_paWriter[MAX_CHN_NUM];
	RS_BOOL m_abWriteStatus[MAX_CHN_NUM][VWT_BUTT];


public:
	static CVideowriter *Instance();
	RS_BOOL IsWriting(RS_S32 chnID, VIDEO_WRITE_TYPE_E enVWT);
	RS_VOID StopWriting(RS_S32 chnID, VIDEO_WRITE_TYPE_E enVWT);
	RS_S32 CreateVideo(RS_S32 chnID, RS_S32 StreamType, RS_S32 s32RecordTime, RS_VIDEO_TYPE_E enVideoFormat,
						VIDEO_WRITE_TYPE_E enVWT, const RS_S8 *pFilePath);
	RS_S32 Start(RS_S32 chnID, RS_S32 StreamType, RS_S32 s32RecordTime, RS_VIDEO_TYPE_E enVideoType,
							const RS_S8 *pFilePath, VIDEO_WRITE_TYPE_E video_type);
    RS_S32 Writting(RS_S32 chnID, const RS_S8 *pFilePath);
	RS_S32 Stop(RS_S32 chnID, VIDEO_WRITE_TYPE_E enVWT, RS_VIDEO_TYPE_E enVideoType, const RS_S8 *pFilePath);
};

typedef struct THREAD_PARAM_S_
{
	RS_VIDEO_TYPE_E enVideoType;
	CVideowriter *pCVideoWriter;
	RS_S8 aFilePath[128];
	RS_S32 chnID;
	RS_S32 StreamType;
	RS_S32 s32RecordTime;
	VIDEO_WRITE_TYPE_E enVWT;
}THREAD_PARAM_S;

#endif // __VIDEOWRITER_H__
