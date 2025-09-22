/*
 * 	
 * 	File name: recordthread.h
 *	Author:
 *	Date:11/23/2012 
 *	Description: 
 *	History: draft
 */

#ifndef __RECORDTHREAD_H__
#define __RECORDTHREAD_H__

#include <stdlib.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/types.h>
#include <unistd.h>
#include "commonfunc.h"
#include "commondebug.h"
#include "rfs.h"
#include "rslock.h"
#include "recordreader.h"
#include "pub_record.h"

#define MIN_PACKET_TIME       1

#define TIMEINTERVAL 30

#define MAX_PIC_INFO_NR 10

typedef enum _recordcontroltype_{ 
	RCT_IDLE,           
	RCT_WRITE_STARTING, 
	RCT_STARTSUCC,      
}recordcontroltype_t;

typedef enum _hdd_rec_status_{
	HDD_REC_STATUS_VALID,       
	HDD_REC_STATUS_NOSPACE,     
	HDD_REC_STATUS_WRITE_ERROR, 
	HDD_REC_STATUS_DISKLOST     
}HddRecStatus_e;



class CRecordThread
{
	private:
		MENC_STREAM_TYPE_E mRecMode[MAX_CHN_NUM];
		recordcontroltype_t m_RecordControl[MAX_CHN_NUM]; 
		RS_S32 m_RecordChnFd[MAX_CHN_NUM]; 
		RsMuteLock m_RecordChnLock[MAX_CHN_NUM]; 
		rec_attr_t m_RecAttr[MAX_CHN_NUM];
		RS_S32 m_FirstGetType[MAX_CHN_NUM];
		RS_BOOL m_RecordThreadRun; 

		RS_BOOL m_HddOverwrite;/*true-overwrite, false-not overwrite*/
		HddRecStatus_e m_HddStatus;  

		RsCondLock m_ThreadControlLock;

		RS_S32 m_s32LastWriteHddId;  
		record_time_t m_KeyFrameTime[MAX_CHN_NUM];
        char m_KeyFrameType[MAX_CHN_NUM];
        RS_U32 m_ErrCount[MAX_CHN_NUM];

    public:		
		RS_S32 m_RecStartTime[MAX_CHN_NUM];
		RS_S32 DiskExceptionHandler(RS_S32 exp);

	private:
        RS_S32 DoWriteStream(channelid_t chn, const RecordReader::RecDataInfo &dataInfo, RS_U32 &iframeNr);
		RS_S32 WriteStreamToFile();
		RS_S32 StopAllRecord();
		RS_S32 CloseAllRecord();    
		RS_S32 UpdateCurrentHddId();	 
		RS_S32 PreRecordSecs(int recChn);

		RS_S32 SnapFromVencForHDD(RS_S32 chn, RS_U32 type, pic_info_t *pic, RS_S8 **pic_buf, RS_U8 streamType = 0);
		

	public:
		CRecordThread();
		~CRecordThread();
		RS_VOID RecordThreadBody();
		RS_S32 StartRecordThread();
		RS_S32 StopRecordThread();
        RS_S32 StartRecord(channelid_t chn, rec_attr_t *pRecAttr, RS_S32 PreRecINum, MENC_STREAM_TYPE_E recMode);
		RS_S32 StopRecord(channelid_t channel);
        RS_S32 ResetRecord(channelid_t chn, rec_attr_t *pRecAttr, RS_S32 PreRecINum, MENC_STREAM_TYPE_E recMode);
		RS_S32 OverWriteRecord(record_time_t *pTime);
		RS_VOID SetHddOverWriteSwitch(RS_BOOL OverWrite, RS_U32 hours);
		RS_VOID SetValidHddFlag(RS_BOOL valid);
		RS_BOOL IsHddCanBeWrite();
		RS_S32 GetCurrentHddId(); 
		HddRecStatus_e GetHddRecStatus();
		RS_S32 GetCurChRecordStatus(RS_S32 Chn);
		RS_S32 WriteMoBit(RS_S32 chn, record_time_t *time, RS_U32 *pStateBuf);
        static int u64ToRecTime(RS_U64 u64Time, record_time_t &time);

		RS_S32 StartCaptureThread();
		RS_S32 StopCaptureThread();
		RS_VOID ManualCapture(RS_S32 chn = 0);
};

#endif/*__RECORDTHREAD_H__*/

