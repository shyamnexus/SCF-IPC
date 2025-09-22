/********************************************************
* FileName: filemanage.h
 
  Author:wz gx
  Date: 2014/11/28
  Description: 
********************************************************/

#ifndef __FILE_MANAGE_H__
#define __FILE_MANAGE_H__

#include "RSFrame.h"
#include "commontype.h"
#include "commondef.h"
#include "rfs.h"
#include "commonfunc.h"
#include "rs_securec.h"
#if defined(SUPPORT_VE_VIRTUAL_I)
#include "string.h"
#endif

/*********************************************************************
 
**********************************************************************/
#define MAX_FSMANAGE_HANDLER_NUM	10
#define MAX_MONTH_DAY           	31
#define MAX_HALF_HOUR              	48
#define MAX_REC_NUM                 23040  

#define MDEC_SEEK_TIME 120		 
#define FILE_SEEK_BACK 1		 
#define FILE_SEEK_FRNT 0		 

#if defined(SUPPORT_VE_VIRTUAL_I)
typedef struct _fs_rec_input_t_{
    rec_input_t input;
    _fs_rec_input_t_(){
        rs_memset_s(&input, sizeof(input), 0, sizeof(input));
        input.chncount = MAX_CHN_NUM;
    };
}fs_rec_input_t;
#endif

typedef struct _REC_DIRENT_S
{
	RS_S8	       d_name[MAX_FILE_NAME_LEN]; 	
	record_time_t start_time;
	record_time_t end_time;
	RS_U32 file_size;
	output_event_t event;
}REC_DIRENT_S;/*108*/

typedef struct _RECORD_FILE_NAME_S
{
	RS_S32	     fileNb; 
	REC_DIRENT_S namelist[DISPLAY_TRACK_MAX];
}RECORD_FILE_NAME_S; 


 
typedef struct _FSM_SEARCH_TYPE_S_
{
	DateTime_t			stStart;	     
	DateTime_t			stEnd;		     
	RS_U32			    u32Channel;	     
	RS_U64			    u32RecordType;	 		
	RS_U32			    u32ScreenMax;	 
	RS_U32				u32TimeSearchDst; 
   	RS_S32			    s32DiskgroupNum; 
}FSM_SEARCH_TYPE_S;

 
typedef enum FSM_PAGE_TYPE_E
{
	REC_PAGE_BEGIN = 0,
	REC_PAGE_BACKWARD,
	REC_PAGE_END,
	REC_PAGE_FORWARD,
	REC_PAGE_TYPE_BUTT
}FSM_PAGE_TYPE_E;

 
typedef struct FSM_FSMANAGE_HANDLER_S
{
	FSM_SEARCH_TYPE_S	stSearchType;	 
	RS_S32				RfsHandle;
	RS_BOOL				bInitialized;	 
	RS_S32				s32AllRecNum;	 
	output_event_t		*pstAllRecSect;	 
	RS_U8     			moFilter:1;	 
	RS_U8               mdAttrFilter:1;  
}FSM_FSMANAGE_HANDLER_S;

typedef struct FSM_Parse_Name_Result_S
{
	DateTime_t 		stStart;			 
	DateTime_t 		stEnd;				 
	RS_U32			u32Channel; 		 
	RS_U32			u32RecordType;		 
	RS_S32			s32DiskgroupNum;	 
	RS_U32			u32RecordFormat;   /**<D1/HD1/CIF*/
}FSM_Parse_Name_Result_S;


/*********************************************************************
 
**********************************************************************/
typedef enum _DIRECTION_E
{
	DIRECTION_FORWARD = 0,
	DIRECTION_BACKWARD,
	DIRECTION_BUTT
}DIRECTION_E;


typedef enum
{
	BUFFER_DATA_NOREADY,
	BUFFER_DATA_READY,
	BUFFER_BUTT
}BUFFER_STATE;

typedef enum _FILE_RET_E
{
	FILE_RET_END,
	FILE_RET_FAILURE,
	FILE_RET_SUCCESS,
}FILE_MAL_RET_E;

typedef struct _FRAME_DATA_S
{
	RSFrameHead *pFrameHead;
	RS_U8 *pData;
 #if defined(SUPPORT_VE_VIRTUAL_I)
   bool visible;
 #endif
}FRAME_DATA_S;

typedef struct _START_READ_INFO_S
{
	Resolution_E enMaxRes;	 
	RS_U8 *pBuf;  
	RS_U32 bufLen;  
	DateTime_t stStartTime;  
	RS_BOOL bContinuousRead;  
	RECORD_TYPE_E enRecordType;  
	RS_S32 FsmFd;
	output_event_t stEvent;
}START_READ_INFO_S;

typedef struct _list_{
	char *event_name;
	record_time_t start_time;
	record_time_t end_time;
	RS_U32 file_size;
	output_event_t event;
    struct _list_ *pNext;
}list_t; 

class CFileManage
{
public:
	static CFileManage* Instance();
 	CFileManage();
	~CFileManage();

	/*********************************************************************
 
	**********************************************************************/
	FSM_FSMANAGE_HANDLER_S	m_astFsManageHandler[MAX_FSMANAGE_HANDLER_NUM];
	RS_S32 FSM_StartEventSearch(FSM_SEARCH_TYPE_S *pstSearchType);
	RS_S32 FSM_StartMonthSearch(FSM_SEARCH_TYPE_S *pstSearchType, RS_U64 au64BitMapUsedInfo[MAX_MONTH_DAY],RS_S32 data_type =0, bool bByCloud = false);
	RS_S32 FSM_StartHalfHourSearch(FSM_SEARCH_TYPE_S *pstSearchType, RS_U64 au64BitMapUsedInfo[MAX_HALF_HOUR]);
	RS_S32 FSM_StartTimeSearch(FSM_SEARCH_TYPE_S *pstSearchType, RS_U8 data_type);	
	RS_S32 FSM_StartTimeSearchForEvent(FSM_SEARCH_TYPE_S *pstSearchType, rec_output_event_t *output_event, bool bByCloud = false);
#if defined(SUPPORT_LOG)
	RS_S32 FSM_StartTimeSearchEvent(FSM_SEARCH_TYPE_S *pstSearchType, output_event_t *pstSearchResult, RS_S32 *EventNums);
#endif	
	RS_S32 FSM_GetTimeSearchEvent(RS_S32 s32Fd, RS_S32 s32Chn, void *pstSearchResult, RS_U8 data_type);
	RS_S32 FSM_StopRecSearch(RS_S32 s32Fd);
	RS_S32 FSM_StopRfsWork();
	RS_S32 FSM_ConstructFileName(RS_S8 *FileName, output_event_t *pstSearchResult, RS_BOOL bHuiLiTime, record_time_t *p_start_time = NULL, record_time_t *p_end_time = NULL);
	RS_S32 FSM_ParseFileName(RS_S8 *FileName, FSM_Parse_Name_Result_S *pstParseNameResult);
 	RS_S32 FSM_StartEventSearchByEndTimeNum(FSM_SEARCH_TYPE_S *pstSearchType,s32_t eventnum);
	
	RS_S32 CompareRecordTime(record_time_t &stSrcTime, record_time_t &stDesTime);
	RS_S32 FSM_AddAreaFilter(RS_S32 s32Fd, mo_area_t& area, rec_output_event_t *output_event);
    RS_S32 FSM_AddMDAttrFilter(RS_S32 s32Fd, RS_U32 attr, RS_U32 type);
    CMutLock m_aCMutLockRfs;  
 private:
	static CFileManage *m_pInstance;
	/*********************************************************************
 
	**********************************************************************/
	RS_S32 FSM_CheckSearchType(FSM_SEARCH_TYPE_S *pstSearchType);

public:
	RS_S32 U64ToRecTime(RS_U64 u64Time, record_time_t &stRecTime);
	RS_U64 RecTimeToU64(const record_time_t &stRecTime);
#if !defined(SUPPORT_VE_VIRTUAL_I)
public:
	/*********************************************************************
 
	**********************************************************************/
	 
	RS_S32 StartFrameRead(RS_S32 chnID, START_READ_INFO_S &stInfo);
	RS_S32 StopFrameRead(RS_S32 chnID);
	FILE_MAL_RET_E SeekFile(RS_S32 chnID, DIRECTION_E enDirection, const DateTime_t &stTime , RS_BOOL bReadKeyFrame = RS_FALSE);
	FILE_MAL_RET_E ReadNextFrame(RS_S32 chnID, FRAME_DATA_S *pstFrame);
	FILE_MAL_RET_E ReadIFrame(RS_S32 chnID, RS_S32 skipNum, FRAME_DATA_S *pstFrame);

	int FSM_SearchNextDay(int dir, RS_BOOL bReadKeyFrame);
	int FSM_IsContinue();
	int FSM_GetSearchNextDay();
	void FSM_SetSearchNextDay(int val);

 private:
	/*********************************************************************
 
	**********************************************************************/
	static RS_VOID * ReadDataThread(RS_VOID *pPara);
	FILE_MAL_RET_E ReadData(RS_S32 chnID, RS_S32 bufIndex, RS_S32 bufLen, RS_S32 *pDataLen, RS_S32 *pOffset);
	RS_S32 FindFileByTime(RS_S32 chnID);
	RS_S32 FindNextFile(RS_S32 chnID);
	RS_S32 FindPreFile(RS_S32 chnID);
	RS_S32 FindNextFile(RS_S32 chnID, record_time_t &stTime);
	RS_S32 FindPreFile(RS_S32 chnID, record_time_t &stTime);
	RS_S32 ExchangeBuf(RS_S32 chnID);


	/*********************************************************************
 
	**********************************************************************/
	pthread_t m_readDataThreadId;
	RS_BOOL m_bReadDataThreadRun;
	RS_S32 m_chnCount;
	RS_U8 *m_apBufBase[MAX_CHN_NUM][2];  
	RS_U8 *m_apReadBuf[MAX_CHN_NUM][2];  
	RS_U32 m_aReadLen[MAX_CHN_NUM];  
	RS_U32 m_aStartOffset[MAX_CHN_NUM][2];  
	RS_U32 m_aDataLen[MAX_CHN_NUM][2];  
	RS_S32 m_aCurrWorkBufIndex[MAX_CHN_NUM];  
	RS_U8 *m_apWorkBuf[MAX_CHN_NUM];  
	RS_U32 m_aWorkDataLen[MAX_CHN_NUM];  
	RS_U32 m_aMaxFrameLen[MAX_CHN_NUM];  
	CMutLock m_aCMutLock[MAX_CHN_NUM];  
	RS_S32 m_aDvrfsRd[MAX_CHN_NUM];  
	RS_BOOL m_abReadByKeyFrame[MAX_CHN_NUM];  
	RS_BOOL m_abFirstRead[MAX_CHN_NUM];  
	RS_BOOL m_abHaveFile[MAX_CHN_NUM];  
	record_time_t m_aReadStartTime[MAX_CHN_NUM];
	RS_U64 m_aReadFileTime[MAX_CHN_NUM]; 
	RS_U32 m_aFrameNo[MAX_CHN_NUM];
	RS_BOOL m_abContinuousRead;  
	output_event_t m_astRecOutPut[MAX_CHN_NUM];  
	RS_S32 m_aRecType[MAX_CHN_NUM];  
	RS_S32 m_aSeekDirection[MAX_CHN_NUM];  
	RS_S32 m_abExchangeFile[MAX_CHN_NUM];  
	RS_BOOL m_abSecondBufFull[MAX_CHN_NUM];
	RS_S32 m_fsmFd;
	RS_U64 m_aDayTime;
	RS_U32 m_aPlayChn;
	int m_SearchNextDay;
#endif
};

#endif
