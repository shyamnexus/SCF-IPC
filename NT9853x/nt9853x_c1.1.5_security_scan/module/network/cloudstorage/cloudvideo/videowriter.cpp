/********************************************************
File name: videowriter.cpp
Author: LiangLiCan
Date: 2018/07/31
Description:
********************************************************/
#include "RSFrame.h"
#include "videowriter.h"
#ifdef _SUPPORT_CLOUDSTORAGE_
#include "cloudcontroller.h"
#endif
#include "previewreader.h"
#include "mainthread.h"
#include "cmder.h"

//extern CMainThread *pgMainThread;

CVideowriter *CVideowriter::m_pInstance = NULL;
CVideowriter *CVideowriter::Instance()
{
	if (NULL == m_pInstance)
	{
		m_pInstance = new CVideowriter();
	}

	return m_pInstance;
}

CVideowriter::CVideowriter()
{
	rs_memset_s(m_aReaderId, sizeof(m_aReaderId), 0, sizeof(m_aReaderId));
	rs_memset_s(m_aRecordTime, sizeof(m_aRecordTime), 0, sizeof(m_aRecordTime));
	rs_memset_s(m_abWriteStatus, sizeof(m_abWriteStatus), 0, sizeof(m_abWriteStatus));
    for (RS_S32 i = 0; i < MAX_CHN_NUM; i++)
	{
		m_paWriter[i] = NULL;
	}
}

CVideowriter::~CVideowriter()
{

}

RS_VOID *CreateVideoThreadEntry(RS_VOID *pParam)
{
	if(!pParam)
		return NULL;

    prctl(PR_SET_NAME, (unsigned long)"CrtCldVd", 0,0,0);
	RS_S32 ret = 0;
	THREAD_PARAM_S *pstThreadParam = (THREAD_PARAM_S *)pParam;

	char pFilePathFull[128] = {0};
	rs_strcpy_s(pFilePathFull,sizeof(pFilePathFull),pstThreadParam->aFilePath);
    switch(pstThreadParam->enVideoType)
    {
        case RS_VIDEO_TYPE_H264:
			strcat_s(pFilePathFull,sizeof(pFilePathFull),".avf");
            break;
        case RS_VIDEO_TYPE_AVI:
            strcat_s(pFilePathFull,sizeof(pFilePathFull),".avi");
            break;
        case RS_VIDEO_TYPE_MP4:
            strcat_s(pFilePathFull,sizeof(pFilePathFull),".mp4");
            break;
        default:
            DEBUG("Unsupport Video type=%d!\n", pstThreadParam->enVideoType);
            return NULL;
    }

	ret = pstThreadParam->pCVideoWriter->Start(pstThreadParam->chnID, pstThreadParam->StreamType,
						pstThreadParam->s32RecordTime, pstThreadParam->enVideoType, pFilePathFull, pstThreadParam->enVWT);
	if(RS_SUCCESS == ret)
	{
        pstThreadParam->pCVideoWriter->Writting(pstThreadParam->chnID, pFilePathFull);
		pstThreadParam->pCVideoWriter->Stop(pstThreadParam->chnID, pstThreadParam->enVWT,
												pstThreadParam->enVideoType, pFilePathFull);
	}
	pstThreadParam->pCVideoWriter->StopWriting(pstThreadParam->chnID,pstThreadParam->enVWT);
	delete pstThreadParam;
	pstThreadParam = NULL;

	return NULL;
}

RS_BOOL CVideowriter::IsWriting(RS_S32 chnID, VIDEO_WRITE_TYPE_E enVWT)
{
    if(enVWT > VWT_BUTT)
	{
		DEBUG("Get Video write status err, Chn=%d enVWT=%d !!!\n", chnID, enVWT);
		return RS_TRUE;
	}

	return m_abWriteStatus[chnID][enVWT];
}

RS_VOID CVideowriter::StopWriting(RS_S32 chnID, VIDEO_WRITE_TYPE_E enVWT)
{
	m_abWriteStatus[chnID][enVWT] = RS_FALSE;
}

/* enVWT    :      ，   VIDEO_WRITE_TYPE_E
 
 */
RS_S32 CVideowriter::CreateVideo(RS_S32 chnID, RS_S32 StreamType, RS_S32 s32RecordTime, RS_VIDEO_TYPE_E enVideoFormat,
						VIDEO_WRITE_TYPE_E enVWT, const RS_S8 *pFilePath)
{
    if (StreamType > 3 || s32RecordTime <= 0 || !pFilePath)
	{
		DEBUG("Start video write err, check!! Chn=%d streadtype=%d s32RecordTime=%d !!!\n", chnID, StreamType, s32RecordTime);
		return RS_FAILURE;
	}

	if (m_abWriteStatus[chnID][enVWT])
	{
		DEBUG("video still writing. Chn=%d streadtype=%d WRITE_TYPE=%d !!!\n", chnID, StreamType, enVWT);
		return RS_SUCCESS;
	}
	
	THREAD_PARAM_S *pstThreadParam = new THREAD_PARAM_S;
	pstThreadParam->chnID 	 = chnID;
	pstThreadParam->enVWT    = enVWT;
	pstThreadParam->pCVideoWriter = this;
	pstThreadParam->StreamType = StreamType;
    pstThreadParam->enVideoType = enVideoFormat;
	pstThreadParam->s32RecordTime = s32RecordTime;
	m_abWriteStatus[chnID][enVWT] = RS_TRUE;
    rs_strncpy_s(pstThreadParam->aFilePath, sizeof(pstThreadParam->aFilePath), pFilePath, sizeof(pstThreadParam->aFilePath)-1);
	CreateNormalThread(CreateVideoThreadEntry, pstThreadParam);
	return RS_SUCCESS;
}

RS_S32 CVideowriter::Start(RS_S32 chnID, RS_S32 StreamType, RS_S32 s32RecordTime, RS_VIDEO_TYPE_E enVideoType,
							const RS_S8 *pFilePath, VIDEO_WRITE_TYPE_E video_type)
{
    if (m_paWriter[chnID])
    {
        delete m_paWriter[chnID];
        m_paWriter[chnID] = NULL;
    }
	
	switch(enVideoType)
	{
		case RS_VIDEO_TYPE_H264:
			m_paWriter[chnID] = new CRSPrivateRecordFile;
			break;
		case RS_VIDEO_TYPE_AVI:
			m_paWriter[chnID] = new CRSAVIRecordFile;
			break;
		case RS_VIDEO_TYPE_MP4:
			m_paWriter[chnID] = new CRSMP4RecordFile;
			break;
		default:
			DEBUG("Unsupport Video type=%d!\n", enVideoType);
			return RS_FAILURE;
	}



	if (m_paWriter[chnID])
	{
        RS_S32 ret = 0;
		if(enVideoType == RS_VIDEO_TYPE_MP4)
            ret = m_paWriter[chnID]->Open(pFilePath, (int)video_type, chnID);
        else
            ret = m_paWriter[chnID]->Open(pFilePath);
		if (ret)
		{
			if (m_paWriter[chnID])
			{
				delete m_paWriter[chnID];
				m_paWriter[chnID] = NULL;
                DEBUG(" Open fail, chnID=%d File=%s\n ",chnID, pFilePath);
                return RS_FAILURE;
            }
		}
	}
	else
	{
		DEBUG("Writer is null  err, check!! Chn=%d \n", chnID);
		return RS_FAILURE;
	}
	m_aRecordTime[chnID] = s32RecordTime;
	m_aReaderId[chnID] = PreviewReader::StartCommonReader(chnID, StreamType);
	return RS_SUCCESS;
}

RS_S32 CVideowriter::Writting(RS_S32 chnID, const RS_S8 *pFilePath)
{
    if (!m_paWriter[chnID])
    {
		DEBUG("Writer is null  err, check!! Chn=%d \n", chnID);
		return RS_FAILURE;
	}

	RSFrameHead *pFrameHead = NULL;
	RS_U8 *pFrameData = NULL;
	RS_S32 s32FrameLen = 0;
	RS_S32 lastFrameSecond = 0;
	long SecondNo = -1;
    long curFrameSecond = -1;
    int s32Ret = RS_SUCCESS;

	while(SecondNo <= m_aRecordTime[chnID])
	{
		#ifdef _SUPPORT_CLOUDSTORAGE_
		if(CloudController::isBlocked())
			break;
		#endif
		
		rs_buffer::shared_buffer sb = PreviewReader::TakeCommonFrame(m_aReaderId[chnID]);
		pFrameHead = (RSFrameHead *)sb.data();

		if (!pFrameHead)
		{
			mSleep(500);
			continue;
		}		        

		curFrameSecond = pFrameHead->Time / 1000000 % 60;
		if (RSAFrame != pFrameHead->FrameType &&
			lastFrameSecond != curFrameSecond)
		{
			SecondNo++;
			lastFrameSecond = curFrameSecond;
		}
		pFrameData = (RS_U8 *)pFrameHead;
		s32FrameLen = ALIGN8(pFrameHead->FrameSize + sizeof(RSFrameHead));
		
        if(-1 == m_paWriter[chnID]->WriteFrame(pFrameData, s32FrameLen))
        {
            CDEBUG(DBG_COLOR_RED, "WriteFrame failed, pFilePath:%s, SecondNo = %d, FrameType = %c, s32FrameLen = %d, curFrameSecond = %lld", \
                    pFilePath, SecondNo, pFrameHead->FrameType, s32FrameLen, curFrameSecond);
            s32Ret = RS_FAILURE;
            break;
        }
	}

    return s32Ret;
}

RS_S32 CVideowriter::Stop(RS_S32 chnID, VIDEO_WRITE_TYPE_E enVWT, RS_VIDEO_TYPE_E enVideoType, const RS_S8 *pFilePath)
{
	PreviewReader::StopCommonReader(m_aReaderId[chnID]);
	m_aReaderId[chnID] = 0;
    if (m_paWriter[chnID])
    {
		m_paWriter[chnID]->Close();
        delete m_paWriter[chnID];
        m_paWriter[chnID] = NULL;
    }
	m_abWriteStatus[chnID][enVWT] = RS_FALSE;

    RS_S8 cmd[128];
    rs_memset_s(cmd, sizeof(cmd), 0, sizeof(cmd));
	RS_S8 newFilePath[128] = {0};
	rs_strcpy_s(newFilePath,sizeof(newFilePath),pFilePath);
    switch(enVideoType)
    {
        case RS_VIDEO_TYPE_H264:
			rs_strcpy_s(strstr(newFilePath,".avf"),sizeof(newFilePath),"_cloud.avf");
            rs_sprintf_s(cmd, sizeof(cmd), "mv %s %s", pFilePath, newFilePath);
            break;
        case RS_VIDEO_TYPE_AVI:
			rs_strcpy_s(strstr(newFilePath,".avi"),sizeof(newFilePath),"_cloud.avi");
            rs_sprintf_s(cmd, sizeof(cmd), "mv %s %s", pFilePath, newFilePath);
            break;
        case RS_VIDEO_TYPE_MP4:
			rs_strcpy_s(strstr(newFilePath,".mp4"),sizeof(newFilePath),"_cloud.mp4");
            rs_sprintf_s(cmd, sizeof(cmd), "mv %s %s", pFilePath, newFilePath);
            break;
        default:
            DEBUG("Unsupport Video type=%d!\n", enVideoType);
            return RS_FAILURE;
    }

    Cmder::system(cmd);
	return RS_SUCCESS;
}
