/***********************************************************************************
*                           ALL RIGHTS RESERVED
* FileName: filemanage.cpp
*
* History:
* Version   Date             Author                DefectNum        Description
* 1.1       2012-04-17   xiekungen                  NULL         Create this file.
***********************************************************************************/
#include "filemanage.h"
#include "commondebug.h"
#include "recordthread.h"
#include "huili.h"
#include "mainthread.h"
#include "log.h"
#include "json_param_manage.h"
#include "rfsframe_intf.h"

//#define FIND_FILE_BY_FRAME_TIME

const RS_S32 TABLE_DIRECTION_TO_FS_SEEK[DIRECTION_BUTT] =
{
	FILE_SEEK_FRNT,
	FILE_SEEK_BACK
};

#define RS_TO_FSTIME(stTime, stDvrFsTime) \
do{ \
	stDvrFsTime.year = stTime.year;\
    stDvrFsTime.month= stTime.month;\
    stDvrFsTime.day= stTime.day;\
    stDvrFsTime.hour= stTime.hour;\
    stDvrFsTime.minute= stTime.minute;\
    stDvrFsTime.second= stTime.second;\
}while(0)

#define FS_END_TIME_TO_DAY_START(stEnd, stStart) \
do{ \
	stStart.year = stEnd.year;\
	stStart.month = stEnd.month;\
	stStart.day = stEnd.day;\
	stStart.hour = 0;\
	stStart.minute = 0;\
	stStart.second = 0;\
}while(0)

#define FS_START_TIME_TO_DAY_END(stStart, stEnd) \
do{ \
	stEnd.year = stStart.year;\
	stEnd.month = stStart.month;\
	stEnd.day = stStart.day;\
	stEnd.hour = 23;\
	stEnd.minute = 59;\
	stEnd.second = 59;\
}while(0)

#define FS_START_TIME_TO_ALL_DAY(stStart, stEnd) \
do{ \
	stEnd.year = stStart.year;\
	stEnd.month = stStart.month;\
	stEnd.day = stStart.day;\
	stEnd.hour = 23;\
	stEnd.minute = 59;\
	stEnd.second = 59;\
	stStart.hour = 0;\
	stStart.minute = 0;\
	stStart.second = 0;\
}while(0)

CFileManage* CFileManage::m_pInstance = NULL;
CFileManage *CFileManage::Instance()
{
    if(!m_pInstance)
    {
        m_pInstance = new CFileManage;
    }

    return m_pInstance;
}

CFileManage::CFileManage()
{
	RS_S32 i = 0;

	for(i = 0; i < MAX_FSMANAGE_HANDLER_NUM; i++)
	{
		rs_memset_s(&m_astFsManageHandler[i], sizeof(FSM_FSMANAGE_HANDLER_S), 0, sizeof(FSM_FSMANAGE_HANDLER_S));
	}

#if !defined(SUPPORT_VE_VIRTUAL_I)

	RS_S32 j = 0;
	m_readDataThreadId = -1;
	m_bReadDataThreadRun = RS_FALSE;
	m_chnCount = 0;
	for(i=0; i<MAX_CHN_NUM; i++)
	{
		for (j=0; j<2; j++)
		{
			m_apBufBase[i][j] = NULL;
			m_apReadBuf[i][j] = NULL;
			m_aStartOffset[i][j] = 0;
			m_aDataLen[i][j] = 0;
		}
		m_apWorkBuf[i] = NULL;
		m_aWorkDataLen[i] = 0;
		m_aMaxFrameLen[i] = 0;
		m_aReadLen[i] = 0;
		m_aDvrfsRd[i] = -1;
		m_abReadByKeyFrame[i] = RS_TRUE;
		m_abFirstRead[i] = RS_FALSE;
		m_abHaveFile[i]= RS_FALSE;
		m_aRecType[i] = 0;
		m_aCurrWorkBufIndex[i] = 0;
		m_abExchangeFile[i] = RS_FALSE;
		m_abContinuousRead = RS_FALSE;
		m_aFrameNo[i] = 0;
		rs_memset_s(m_aReadStartTime, sizeof(m_aReadStartTime), 0, sizeof(m_aReadStartTime));
		rs_memset_s(m_aReadFileTime, sizeof(m_aReadFileTime), 0, sizeof(m_aReadFileTime));
		rs_memset_s(m_astRecOutPut, sizeof(m_astRecOutPut), 0, sizeof(m_astRecOutPut));
		m_abSecondBufFull[i] = RS_TRUE;
	}
#endif
}

CFileManage::~CFileManage()
{

}

RS_S32 CFileManage::FSM_StartEventSearch(FSM_SEARCH_TYPE_S *pstSearchType)
{
	RS_S32 fd, handle;
	MainThread* pMainThread = MainThread::Instance();
#if defined(SUPPORT_VE_VIRTUAL_I)
	fs_rec_input_t fs_rec_input;
	rec_output_event_t output_event;
#else
	rec_input_t rec_input = {0};
	rec_output_event_t output_event;
#endif

	 
	if (NULL == pstSearchType)
	{
		DEBUG("Search type pointer is invalid!\n");
		return RS_FAILURE;
	}

	 
	if(FSM_CheckSearchType(pstSearchType))
		return RS_FAILURE;

	 
	for(fd = 0; fd < MAX_FSMANAGE_HANDLER_NUM; fd++)
	{
		if(RS_FALSE == m_astFsManageHandler[fd].bInitialized)
		{
			break;
		}
	}

	if(MAX_FSMANAGE_HANDLER_NUM == fd)
	{
		DEBUG("NO Fsmanage node available!\n");
		return RS_FAILURE;
	}

#if defined(SUPPORT_VE_VIRTUAL_I)
    fs_rec_input.input.data_type = RFS_DATA_TYPE_REC;
    fs_rec_input.input.search_type = RFS_FIND_BY_EVENT;
    fs_rec_input.input.record_type = pstSearchType->u32RecordType;
	RS_U8 chnbitaddr = (RS_U8)pstSearchType->u32Channel;
    fs_rec_input.input.chnbitaddr = (char *)&chnbitaddr;
    TimeTypeSwitch(&pstSearchType->stStart, &fs_rec_input.input.start_time);
    TimeTypeSwitch(&pstSearchType->stEnd, &fs_rec_input.input.end_time);
    handle = rfs_find_start(&fs_rec_input.input, &output_event);
#else
	rec_input.data_type = RFS_DATA_TYPE_REC;
	rec_input.search_type = RFS_FIND_BY_EVENT;
	rec_input.record_type = pstSearchType->u32RecordType ;
	rec_input.chncount = MAX_CHN_NUM;
	#ifndef RFS_INTEGRATED_RECTYPE
	rec_input.record_and_type = 0; 	//0
	#endif
	rec_input.reserved [0] = 0;
	RS_U8 chnbitaddr = (RS_U8)pstSearchType->u32Channel;
	rec_input.chnbitaddr = (char *)&chnbitaddr;
	TimeTypeSwitch(&pstSearchType->stStart, &rec_input.start_time);
	TimeTypeSwitch(&pstSearchType->stEnd, &rec_input.end_time);

	handle = rfs_find_start(&rec_input, &output_event);
#endif
	if(handle < 0)
	{
		DEBUG("rfs find event start err\n");
		return -1;
	}
	
	 
	rs_memcpy_s(&m_astFsManageHandler[fd].stSearchType, sizeof(FSM_SEARCH_TYPE_S), pstSearchType, sizeof(FSM_SEARCH_TYPE_S));
	m_astFsManageHandler[fd].RfsHandle = handle;
	m_astFsManageHandler[fd].bInitialized = RS_TRUE;
	m_astFsManageHandler[fd].s32AllRecNum = output_event.event_nums;
	m_astFsManageHandler[fd].pstAllRecSect = output_event.buf;

	if(pIpcJParmManage().getFuncSwitch()->LogEnable)
	{
		IpcLog_t stLog{};
		stLog.MainType = LOG_RECORD;
		stLog.SubType = REC_SEARCH;
		stLog.Operation = RECORD_SEARCH;
		Log::Instance()->WriteLog(stLog);
	}
	
	return fd;
}

RS_S32 CFileManage::FSM_StartMonthSearch(FSM_SEARCH_TYPE_S *pstSearchType, RS_U64 au64BitMapUsedInfo[MAX_MONTH_DAY], RS_S32 data_type, bool bByCloud)
{
	RS_S32 i, fd, handle;
#if defined(SUPPORT_VE_VIRTUAL_I)
    fs_rec_input_t fs_rec_input;
#else
	rec_input_t rec_input;
#endif
	rec_output_mon_t mon_output;

	 
	if(NULL == pstSearchType || NULL == au64BitMapUsedInfo)
	{
		DEBUG("Pointer is invalid!\n");
		return RS_FAILURE;
	}

	 
	if(FSM_CheckSearchType(pstSearchType))
		return RS_FAILURE;

	 
	for(fd = 0; fd < MAX_FSMANAGE_HANDLER_NUM; fd++)
	{
		if(RS_FALSE == m_astFsManageHandler[fd].bInitialized)
		{
			break;
		}
	}

	if(MAX_FSMANAGE_HANDLER_NUM == fd)
	{
		DEBUG("NO Fsmanage node available!\n");
		return RS_FAILURE;
	}
	
	for(i = 0; i < MAX_MONTH_DAY; i++)
	{
		au64BitMapUsedInfo[i] = 0;
	}

	char uid[56]{};
	const IpcSysJsonPara::ConsumerInfoParam_t* pstConsumerInfo = NULL;
	GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);
	rs_strncpy_s(uid, sizeof(uid), pstConsumerInfo->user_uid, sizeof(uid) - 1);

#if defined(SUPPORT_VE_VIRTUAL_I)
	rs_memset_s(&mon_output, sizeof(rec_output_mon_t), 0, sizeof(rec_output_mon_t));

    fs_rec_input.input.data_type = data_type;
    fs_rec_input.input.search_type = RFS_FIND_BY_MON;
    fs_rec_input.input.record_type = pstSearchType->u32RecordType;
	RS_U8 chnbitaddr = (RS_U8)pstSearchType->u32Channel;
    fs_rec_input.input.chnbitaddr = (char *)&chnbitaddr;
    TimeTypeSwitch(&pstSearchType->stStart, &fs_rec_input.input.start_time);
    TimeTypeSwitch(&pstSearchType->stEnd, &fs_rec_input.input.end_time);

	if(bByCloud)
	{
		fs_rec_input.input.device = uid;
	}

    handle = rfs_find_start(&fs_rec_input.input, &mon_output);
#else
	rs_memset_s(&rec_input, sizeof(rec_input_t), 0, sizeof(rec_input_t));
	rs_memset_s(&mon_output, sizeof(rec_output_mon_t), 0, sizeof(rec_output_mon_t));

	rec_input.data_type = data_type;
	rec_input.search_type = RFS_FIND_BY_MON;
	rec_input.record_type = pstSearchType->u32RecordType;
#ifndef RFS_INTEGRATED_RECTYPE
	rec_input.record_and_type = 0; // 1
#endif	
	rec_input.reserved [0] = 0;
	rec_input.chncount = MAX_CHN_NUM;
	RS_U8 chnbitaddr = (RS_U8)pstSearchType->u32Channel;
	rec_input.chnbitaddr = (char *)&chnbitaddr;
	
	TimeTypeSwitch(&pstSearchType->stStart, &rec_input.start_time);
	TimeTypeSwitch(&pstSearchType->stEnd, &rec_input.end_time);
	
	if(bByCloud)
	{
		rec_input.device = uid;
	}

	handle = rfs_find_start(&rec_input, &mon_output);
#endif
	if(handle < 0)
	{
		DEBUG("Search mon record err\n");
		return RS_FAILURE;
	}

	//rs_memcpy_s(au64BitMapUsedInfo, sizeof(RS_U64) * MAX_MONTH_DAY, &mon_output, sizeof(RS_U64) * MAX_MONTH_DAY);
	for(int i = 0;i<MAX_MONTH_DAY;i++)
	{
		au64BitMapUsedInfo[i] = mon_output.bitmap_used_info[i];
	}
	m_astFsManageHandler[fd].RfsHandle = handle;
	m_astFsManageHandler[fd].bInitialized = RS_TRUE;
	
	return fd;
}

RS_S32 CFileManage::FSM_StartHalfHourSearch(FSM_SEARCH_TYPE_S *pstSearchType, RS_U64 au64BitMapUsedInfo[MAX_HALF_HOUR])
{
	RS_S32	i, fd, handle;
#if defined(SUPPORT_VE_VIRTUAL_I)
	fs_rec_input_t fs_rec_input;
#else
	rec_input_t rec_input;
#endif
	rec_output_halfhour_t half_hour_output;

	 
	if (NULL == pstSearchType || NULL == au64BitMapUsedInfo)
	{
		DEBUG("Pointer is invalid!\n");
		return RS_FAILURE;
	}

	 
	if(FSM_CheckSearchType(pstSearchType))
		return RS_FAILURE;

	 
	for(fd = 0; fd < MAX_FSMANAGE_HANDLER_NUM; fd++)
	{
		if(RS_FALSE == m_astFsManageHandler[fd].bInitialized)
		{
			break;
		}
	}

	if(MAX_FSMANAGE_HANDLER_NUM == fd)
	{
		DEBUG("NO Fsmanage node available!\n");
		return RS_FAILURE;
	}

	for(i = 0; i < MAX_HALF_HOUR; i++)
	{
		au64BitMapUsedInfo[i] = 0;
	}

#if defined(SUPPORT_VE_VIRTUAL_I)
	rs_memset_s(&half_hour_output, sizeof(rec_output_halfhour_t), 0, sizeof(rec_output_halfhour_t));

	 
    fs_rec_input.input.data_type = RFS_DATA_TYPE_REC;
    fs_rec_input.input.search_type = RFS_FIND_BY_HALFHOUR;
    fs_rec_input.input.record_type = pstSearchType->u32RecordType;
	RS_U8 chnbitaddr = (RS_U8)pstSearchType->u32Channel;
    fs_rec_input.input.chnbitaddr = (char *)&chnbitaddr;
    TimeTypeSwitch(&pstSearchType->stStart, &fs_rec_input.input.start_time);
    TimeTypeSwitch(&pstSearchType->stEnd, &fs_rec_input.input.end_time);
    handle = rfs_find_start(&fs_rec_input.input, &half_hour_output);
#else
	rs_memset_s(&rec_input, sizeof(rec_input_t), 0, sizeof(rec_input_t));
	rs_memset_s(&half_hour_output, sizeof(rec_output_halfhour_t), 0, sizeof(rec_output_halfhour_t));

	 
	rec_input.data_type = RFS_DATA_TYPE_REC;
	rec_input.search_type = RFS_FIND_BY_HALFHOUR;
	rec_input.record_type = pstSearchType->u32RecordType;
#ifndef RFS_INTEGRATED_RECTYPE
	rec_input.record_and_type = 0;	// 1
#endif	
	rec_input.reserved [0] = 0;
	rec_input.chncount = MAX_CHN_NUM;
	RS_U8 chnbitaddr = (RS_U8)pstSearchType->u32Channel;
	rec_input.chnbitaddr = (char *)&chnbitaddr;
	TimeTypeSwitch(&pstSearchType->stStart, &rec_input.start_time);
	TimeTypeSwitch(&pstSearchType->stEnd, &rec_input.end_time);

	handle = rfs_find_start(&rec_input, &half_hour_output);
#endif
	if (handle < 0)
	{
		DEBUG("Search half hour record err\n");
		return RS_FAILURE;
	}

	for (int i = 0; i < RFS_HALFHOUR_ONE_DAY; i++) 
	{
		au64BitMapUsedInfo[i] = (RS_U64)half_hour_output.half_hour[i];
	}
	m_astFsManageHandler[fd].RfsHandle = handle;
	m_astFsManageHandler[fd].bInitialized = RS_TRUE;
	
	return fd;
}

#if defined(SUPPORT_LOG)
RS_S32 CFileManage::FSM_StartTimeSearchEvent(FSM_SEARCH_TYPE_S *pstSearchType, output_event_t *pstSearchResult, RS_S32 *EventNums)
{
	RS_S32 i, fd, handle, ret, chn;
#if defined(SUPPORT_VE_VIRTUAL_I)
    fs_rec_input_t fs_rec_input;
#else
	rec_input_t rec_input;
#endif
	output_event_t astCurRecSect, pre_astCurRecSect;
	record_time_t start, end;

	 
	if (NULL == pstSearchType || NULL == pstSearchResult)
	{
		DEBUG("Pointer is invalid!\n");
		return RS_FAILURE;
	}

	 
	if(FSM_CheckSearchType(pstSearchType))
		return RS_FAILURE;
		
	 
	for(fd = 0; fd < MAX_FSMANAGE_HANDLER_NUM; fd++)
	{
		if(RS_FALSE == m_astFsManageHandler[fd].bInitialized)
		{
			break;
		}
	}

	if(MAX_FSMANAGE_HANDLER_NUM == fd)
	{
		DEBUG("NO Fsmanage node available!\n");
		return RS_FAILURE;
	}

	rs_memset_s(&astCurRecSect, sizeof(output_event_t), 0, sizeof(output_event_t));
#if defined(SUPPORT_VE_VIRTUAL_I)
	rs_memset_s(&start, sizeof(start), 0, sizeof(start));
	rs_memset_s(&end, sizeof(end), 0, sizeof(end));

	 
    fs_rec_input.input.data_type = RFS_DATA_TYPE_REC;
    fs_rec_input.input.search_type = RFS_FIND_BY_TIMEPOINT;
    fs_rec_input.input.record_type = pstSearchType->u32RecordType;
	RS_U8 chnbitaddr = (RS_U8)pstSearchType->u32Channel;
    fs_rec_input.input.chnbitaddr = (char *)&chnbitaddr;
    TimeTypeSwitch(&pstSearchType->stStart, &start);
    TimeTypeSwitch(&pstSearchType->stEnd, &end);
    fs_rec_input.input.start_time = start;
    fs_rec_input.input.end_time = end;
	 
	for(i = 0; i < MAX_CHN_NUM; i++)
	{
        if((fs_rec_input.input.chncount >> i) & 0x01)
		{
			break;
		}
	}
	chn = i;
	
    handle = rfs_find_start(&fs_rec_input.input, NULL);
#else
	rs_memset_s(&rec_input, sizeof(rec_input_t), 0, sizeof(rec_input_t));
	rs_memset_s(&start, sizeof(start), 0, sizeof(start));
	rs_memset_s(&end, sizeof(end), 0, sizeof(end));

	 
	rec_input.data_type = RFS_DATA_TYPE_REC;
	rec_input.search_type = RFS_FIND_BY_TIMEPOINT;
	rec_input.record_type = pstSearchType->u32RecordType;
#ifndef RFS_INTEGRATED_RECTYPE
	rec_input.record_and_type = 0; // 1
#endif	
	rec_input.reserved [0] = 0;
	rec_input.chncount = MAX_CHN_NUM;
	RS_U8 chnbitaddr = (RS_U8)pstSearchType->u32Channel;
	rec_input.chnbitaddr = (char *)&chnbitaddr;
	TimeTypeSwitch(&pstSearchType->stStart, &start);
	TimeTypeSwitch(&pstSearchType->stEnd, &end);
	rec_input.start_time = start;
	rec_input.end_time = end;
	
	 
	for(i = 0; i < MAX_CHN_NUM; i++)
	{
		if((rec_input.chncount >> i) & 0x01)
		{
			break;
		}
	}
	chn = i;
	
	handle = rfs_find_start(&rec_input, NULL);
#endif
	if (handle < 0)
	{
		DEBUG("time point search err\n");
		return RS_FAILURE;
	}

	ret = rfs_event_seek(handle, chn, &start, &end, 0);
	if(0 == ret)
	{
		if (0 != rfs_get_current_event(handle, chn, &pre_astCurRecSect))
		{
			rfs_find_stop(handle);
			return RS_FAILURE;
		}
	}
	else
	{
		DEBUG("chn%d rfs event seek err\n", chn);
		rfs_find_stop(handle);
		return RS_FAILURE;
	}

	
	DEBUG("astCurRecSect:(%d/%d/%d_%d:%d:%d, %d/%d/%d_%d:%d:%d\n",
	pre_astCurRecSect.start_time.year, pre_astCurRecSect.start_time.month,\
	pre_astCurRecSect.start_time.day, pre_astCurRecSect.start_time.hour,\
	pre_astCurRecSect.start_time.minute, pre_astCurRecSect.start_time.second,\
	pre_astCurRecSect.end_time.year, pre_astCurRecSect.end_time.month,\
	pre_astCurRecSect.end_time.day, pre_astCurRecSect.end_time.hour,\
	pre_astCurRecSect.end_time.minute, pre_astCurRecSect.end_time.second);
	while (rfs_get_next_event(handle, chn, &astCurRecSect) == 0)
	{
		DEBUG("astCurRecSect:(%d/%d/%d_%d:%d:%d, %d/%d/%d_%d:%d:%d\n",
		astCurRecSect.start_time.year, astCurRecSect.start_time.month,\
		astCurRecSect.start_time.day, astCurRecSect.start_time.hour,\
		astCurRecSect.start_time.minute, astCurRecSect.start_time.second,\
		astCurRecSect.end_time.year, astCurRecSect.end_time.month,\
		astCurRecSect.end_time.day, astCurRecSect.end_time.hour,\
		astCurRecSect.end_time.minute, astCurRecSect.end_time.second);
		if (CompareRecordTime(astCurRecSect.start_time, start) > 0)
		{
			break;
		}
		pre_astCurRecSect = astCurRecSect;
	}
	DEBUG("result_astCurRecSect:(%d/%d/%d_%d:%d:%d, %d/%d/%d_%d:%d:%d\n",
	pre_astCurRecSect.start_time.year, pre_astCurRecSect.start_time.month,\
	pre_astCurRecSect.start_time.day, pre_astCurRecSect.start_time.hour,\
	pre_astCurRecSect.start_time.minute, pre_astCurRecSect.start_time.second,\
	pre_astCurRecSect.end_time.year, pre_astCurRecSect.end_time.month,\
	pre_astCurRecSect.end_time.day, pre_astCurRecSect.end_time.hour,\
	pre_astCurRecSect.end_time.minute, pre_astCurRecSect.end_time.second);
	rs_memcpy_s(pstSearchResult, sizeof(output_event_t), &pre_astCurRecSect, sizeof(output_event_t));
	rs_memcpy_s(&m_astFsManageHandler[fd].stSearchType, sizeof(FSM_SEARCH_TYPE_S), pstSearchType, sizeof(FSM_SEARCH_TYPE_S));
	m_astFsManageHandler[fd].RfsHandle = handle;
	m_astFsManageHandler[fd].bInitialized = RS_TRUE;
	*EventNums = 1;
	
	return fd;

}
#endif

RS_S32 CFileManage::FSM_StartTimeSearch(FSM_SEARCH_TYPE_S *pstSearchType, RS_U8 data_type)
{
	RS_S32 i, fd, handle;
#if defined(SUPPORT_VE_VIRTUAL_I)
    fs_rec_input_t fs_rec_input;
#else
	rec_input_t rec_input;
#endif
	record_time_t start, end;

	if (NULL == pstSearchType)
	{
		DEBUG("Pointer is invalid!\n");
		return RS_FAILURE;
	}

	if(FSM_CheckSearchType(pstSearchType))
		return RS_FAILURE;
		
	for(fd = 0; fd < MAX_FSMANAGE_HANDLER_NUM; fd++)
	{
		if(RS_FALSE == m_astFsManageHandler[fd].bInitialized)
		{
			break;
		}
	}

	if(MAX_FSMANAGE_HANDLER_NUM == fd)
	{
		DEBUG("NO Fsmanage node available!\n");
		return RS_FAILURE;
	}

#if defined(SUPPORT_VE_VIRTUAL_I)
	rs_memset_s(&start, sizeof(start), 0, sizeof(start));
	rs_memset_s(&end, sizeof(end), 0, sizeof(end));
	
    fs_rec_input.input.data_type = data_type;
    fs_rec_input.input.search_type = RFS_FIND_BY_TIMEPOINT;
    fs_rec_input.input.record_type = pstSearchType->u32RecordType;
    
    TimeTypeSwitch(&pstSearchType->stStart, &start);
    TimeTypeSwitch(&pstSearchType->stEnd, &end);
    fs_rec_input.input.start_time = start;
    fs_rec_input.input.end_time = end;
	RS_U8 chnbitaddr = (RS_U8)pstSearchType->u32Channel;
    fs_rec_input.input.chnbitaddr = (char *)&chnbitaddr;
	fs_rec_input.input.search_time_flag = true;
    
    handle = rfs_find_start(&fs_rec_input.input, NULL);
#else
	rs_memset_s(&rec_input, sizeof(rec_input_t), 0, sizeof(rec_input_t));
	rs_memset_s(&start, sizeof(start), 0, sizeof(start));
	rs_memset_s(&end, sizeof(end), 0, sizeof(end));

	rec_input.data_type = data_type;
	rec_input.search_type = RFS_FIND_BY_TIMEPOINT;
	rec_input.record_type = pstSearchType->u32RecordType;
	
#ifndef RFS_INTEGRATED_RECTYPE
	rec_input.record_and_type = 0;
#endif	
	rec_input.reserved [0] = 0;
	rec_input.chncount = MAX_CHN_NUM;
	RS_U8 chnbitaddr = (RS_U8)pstSearchType->u32Channel;
	rec_input.chnbitaddr = (char *)&chnbitaddr;
	
	TimeTypeSwitch(&pstSearchType->stStart, &start);
	TimeTypeSwitch(&pstSearchType->stEnd, &end);
	rec_input.start_time = start;
	rec_input.end_time = end;

	handle = rfs_find_start(&rec_input, NULL);
#endif
	if (handle < 0)
	{
		DEBUG("time point search err\n");
		return RS_FAILURE;
	}

	if (RFS_DATA_TYPE_REC == data_type)
	{
		rec_output_event_t recOutputEvent = {0};
		for(i = 0; i < MAX_CHN_NUM; i++)
		{
#if defined(SUPPORT_VE_VIRTUAL_I)
			if(CHK_BIT_UNINT(&fs_rec_input.input.chncount, i))
#else
			if(CHK_BIT_UNINT(&rec_input.chncount, i))
#endif
			{
				
				if(rfs_get_event(handle, i, &recOutputEvent) < 0)
				{
					rfs_find_stop(handle);
					return -1;
				}

				if(recOutputEvent.event_nums)
				{
					break;
				}
			}
		}

		if (i >= MAX_CHN_NUM)
		{
			rfs_find_stop(handle);
			return RS_FAILURE;
		}
	}

	rs_memcpy_s(&m_astFsManageHandler[fd].stSearchType, sizeof(FSM_SEARCH_TYPE_S), pstSearchType, sizeof(FSM_SEARCH_TYPE_S));
	m_astFsManageHandler[fd].RfsHandle = handle;
	m_astFsManageHandler[fd].bInitialized = RS_TRUE;
	
	return fd;

}
RS_S32 CFileManage::FSM_StartTimeSearchForEvent(FSM_SEARCH_TYPE_S *pstSearchType, rec_output_event_t *output_event, bool bByCloud)
{
	RS_S32 i, fd, handle;//, ret;
	MainThread* pMainThread = MainThread::Instance();
#if defined(SUPPORT_VE_VIRTUAL_I)
    fs_rec_input_t fs_rec_input;
#else
	rec_input_t rec_input;
#endif
	output_event_t astCurRecSect[MAX_CHN_NUM];
	record_time_t start, end;

	 
	if (NULL == pstSearchType)
	{
		DEBUG("Pointer is invalid!\n");
		return RS_FAILURE;
	}

	 
	if(FSM_CheckSearchType(pstSearchType))
		return RS_FAILURE;
	
	 
	for(fd = 0; fd < MAX_FSMANAGE_HANDLER_NUM; fd++)
	{
		if(RS_FALSE == m_astFsManageHandler[fd].bInitialized)
		{
			break;
		}
	}

	if(MAX_FSMANAGE_HANDLER_NUM == fd)
	{
		DEBUG("NO Fsmanage node available!\n");
		return RS_FAILURE;
	}


	for(i = 0; i < MAX_CHN_NUM; i++)
	{
		rs_memset_s(&astCurRecSect[i], sizeof(output_event_t), 0, sizeof(output_event_t));
	}

	char uid[56]{};
	const IpcSysJsonPara::ConsumerInfoParam_t* pstConsumerInfo = NULL;
	GetStructPtrM(pstConsumerInfo, IpcSysJsonPara::ConsumerInfoParam_t, IpcSysJsonPara::TYPE_CONSUMERINFO_PARAM);
	rs_strncpy_s(uid, sizeof(uid), pstConsumerInfo->user_uid, sizeof(uid) - 1);

#if defined(SUPPORT_VE_VIRTUAL_I)
	rs_memset_s(&start, sizeof(start), 0, sizeof(start));
	rs_memset_s(&end, sizeof(end), 0, sizeof(end));
	 
    fs_rec_input.input.data_type = RFS_DATA_TYPE_REC;
    fs_rec_input.input.search_type = RFS_FIND_BY_EVENT;
    fs_rec_input.input.record_type = pstSearchType->u32RecordType;
    TimeTypeSwitch(&pstSearchType->stStart, &start);
    TimeTypeSwitch(&pstSearchType->stEnd, &end);
    fs_rec_input.input.start_time = start;
    fs_rec_input.input.end_time = end;
	RS_U8 chnbitaddr = (RS_U8)pstSearchType->u32Channel;
    fs_rec_input.input.chnbitaddr = (char *)&chnbitaddr;
	if(bByCloud)
	{
		fs_rec_input.input.device = uid;
	}
    handle = rfs_find_start(&fs_rec_input.input, output_event);
#else
	rs_memset_s(&rec_input, sizeof(rec_input_t), 0, sizeof(rec_input_t));
	rs_memset_s(&start, sizeof(start), 0, sizeof(start));
	rs_memset_s(&end, sizeof(end), 0, sizeof(end));

	 
	rec_input.data_type = RFS_DATA_TYPE_REC;
	rec_input.search_type = RFS_FIND_BY_EVENT;//RFS_FIND_BY_TIMEPOINT;
	rec_input.record_type = pstSearchType->u32RecordType;
#ifndef RFS_INTEGRATED_RECTYPE
	rec_input.record_and_type = 0; // 1
#endif	
	rec_input.reserved [0] = 0;
	rec_input.chncount = MAX_CHN_NUM;
	RS_U8 chnbitaddr = (RS_U8)pstSearchType->u32Channel;
	rec_input.chnbitaddr = (char *)&chnbitaddr;
	TimeTypeSwitch(&pstSearchType->stStart, &start);
	TimeTypeSwitch(&pstSearchType->stEnd, &end);
	rec_input.start_time = start;
	rec_input.end_time = end;
	if(bByCloud)
	{
		rec_input.device = uid;
	}
	handle = rfs_find_start(&rec_input, output_event);
#endif
	if (handle < 0)
	{
		DEBUG("time point search err\n");
		return RS_FAILURE;
	}

	rs_memcpy_s(&m_astFsManageHandler[fd].stSearchType, sizeof(FSM_SEARCH_TYPE_S), pstSearchType, sizeof(FSM_SEARCH_TYPE_S));
	m_astFsManageHandler[fd].RfsHandle = handle;
	m_astFsManageHandler[fd].bInitialized = RS_TRUE;
	//lwk
	m_astFsManageHandler[fd].s32AllRecNum = output_event->event_nums;
    m_astFsManageHandler[fd].pstAllRecSect = output_event->buf;
	if(pIpcJParmManage().getFuncSwitch()->LogEnable)
	{
		IpcLog_t stLog{};
		stLog.MainType = LOG_RECORD;
		stLog.SubType = REC_SEARCH;
		stLog.Operation = RECORD_SEARCH;
		Log::Instance()->WriteLog(stLog);
	}
	return fd;
}

RS_S32 CFileManage::FSM_GetTimeSearchEvent(RS_S32 s32Fd, RS_S32 s32Chn, void *pstSearchResult, RS_U8 data_type)
{
	if(s32Fd < 0 || s32Fd >= MAX_FSMANAGE_HANDLER_NUM)
	{
		DEBUG("fsm invalid fd:%d\n", s32Fd);
		return RS_FAILURE;
	}

	if(m_astFsManageHandler[s32Fd].bInitialized == RS_FALSE)
	{
		DEBUG("fsm fd:%d not initialized\n", s32Fd);
		return RS_FAILURE;
	}
	
    if (RFS_DATA_TYPE_REC == data_type)
    {
		if(rfs_get_event(m_astFsManageHandler[s32Fd].RfsHandle, s32Chn, pstSearchResult) < 0)
		{
			DEBUG("rfs get event failed\n");
			return RS_FAILURE;
		}
    }
    else if (RFS_DATA_TYPE_PIC == data_type)
    {
        if(rfs_get_pic(m_astFsManageHandler[s32Fd].RfsHandle, s32Chn, pstSearchResult) < 0)
        {
            DEBUG("rfs get pic failed\n");
            return RS_FAILURE;
        }
    }
	return RS_SUCCESS;
}

RS_S32 CFileManage::FSM_StopRecSearch(RS_S32 s32Fd)
{
	 
    if (s32Fd < 0 || s32Fd >= MAX_FSMANAGE_HANDLER_NUM)
    {
        return RS_FAILURE;
    }

	if(m_astFsManageHandler[s32Fd].bInitialized == RS_FALSE)
	{
		return RS_FAILURE;
	}

	if (m_astFsManageHandler[s32Fd].RfsHandle)
	{
		rfs_find_stop(m_astFsManageHandler[s32Fd].RfsHandle);
	}

	bool bFilter = m_astFsManageHandler[s32Fd].moFilter || m_astFsManageHandler[s32Fd].mdAttrFilter;
    if (bFilter && m_astFsManageHandler[s32Fd].pstAllRecSect)
    {
		delete[] m_astFsManageHandler[s32Fd].pstAllRecSect;
		m_astFsManageHandler[s32Fd].pstAllRecSect = nullptr;
    }
	
	 
	rs_memset_s(&m_astFsManageHandler[s32Fd], sizeof(FSM_FSMANAGE_HANDLER_S), 0, sizeof(FSM_FSMANAGE_HANDLER_S));

	return RS_SUCCESS;
}

RS_S32 CFileManage::FSM_StopRfsWork()
{
	RS_S32 i;

	for(i = 0; i < MAX_FSMANAGE_HANDLER_NUM; i++)
	{
		 
		if(m_astFsManageHandler[i].bInitialized == RS_FALSE)
			continue;
		
		rfs_find_stop(m_astFsManageHandler[i].RfsHandle);
	}
	 
	rs_memset_s(m_astFsManageHandler, sizeof(FSM_FSMANAGE_HANDLER_S) * MAX_FSMANAGE_HANDLER_NUM, 0, sizeof(FSM_FSMANAGE_HANDLER_S) * MAX_FSMANAGE_HANDLER_NUM);

	RfsFrameInterfaceSub::getFrameprocessStop();
    CObjectLock objectLock(&m_aCMutLockRfs);
	rfs_work_stop();
	
	return RS_SUCCESS;
}

RS_S32 CFileManage::FSM_ConstructFileName(RS_S8 *FileName, output_event_t *pstSearchResult, RS_BOOL bHuiLiTime, record_time_t *p_start_time, record_time_t *p_end_time)
{
	RS_S32 tmp = 0;
	RS_S32 i = 0;
	RS_U8 tmprectype = 0;
	record_time_t start_time, end_time;	

	 
	if (NULL == FileName || NULL == pstSearchResult)
	{
		DEBUG("Pointer is invalid!\n");
		return RS_FAILURE;
	}
	start_time = pstSearchResult->start_time;
	end_time = pstSearchResult->end_time;

	if (p_start_time != NULL && p_end_time != NULL)
	{
		if (CompareRecordTime(*p_start_time, start_time) > 0)
		{
			start_time = *p_start_time;
		}
		if (CompareRecordTime(*p_end_time, end_time) < 0)
		{
			end_time = *p_end_time;
		}
	}
	
	/*ch08-20121101-150001-165959-000000000000.nvr   44Bytes*/
    rs_sprintf_s(FileName, sizeof(FileName), "ch%02d-20121201-150001-165959-000000000000.nvr", pstSearchResult->chn + 1);

    tmp = 2;
	 
	*(FileName + (tmp++)) = (pstSearchResult->chn + 1) / 10 + '0';
	*(FileName + (tmp++)) = (pstSearchResult->chn + 1) % 10 + '0';
	if(bHuiLiTime == RS_TRUE) 
	{
	tmp++;
	MiladiToShamsi(&start_time.month, &start_time.day, (unsigned char *)(&start_time.year));
	MiladiToShamsi(&end_time.month, &end_time.day, (unsigned char *)(&end_time.year));
	start_time.year += HUILI_BASE_TIME;
	*(FileName + (tmp++)) = start_time.year / 1000 + '0';
    *(FileName + (tmp++)) = (start_time.year / 100) % 10+ '0';
    *(FileName + (tmp++)) = (start_time.year % 100) / 10 + '0';
    *(FileName + (tmp++)) = start_time.year % 10 + '0';
	}
	else
	{
	tmp = 7;
     
    *(FileName + (tmp++)) = start_time.year / 10 + '0';
    *(FileName + (tmp++)) = start_time.year % 10 + '0';
	}
    *(FileName + (tmp++)) = start_time.month / 10 + '0';
    *(FileName + (tmp++)) = start_time.month % 10 + '0';
    *(FileName + (tmp++)) = start_time.day / 10 + '0';
    *(FileName + (tmp++)) = start_time.day % 10 + '0';
    
    tmp++;
     
    *(FileName + (tmp++)) = start_time.hour / 10 + '0';
    *(FileName + (tmp++)) = start_time.hour % 10 + '0';
    *(FileName + (tmp++)) = start_time.minute / 10 + '0';
    *(FileName + (tmp++)) = start_time.minute % 10 + '0';
    *(FileName + (tmp++)) = start_time.second / 10 + '0';
    *(FileName + (tmp++)) = start_time.second % 10 + '0';
    
    tmp++;
    
    *(FileName + (tmp++)) = end_time.hour / 10 + '0';
    *(FileName + (tmp++)) = end_time.hour % 10 + '0';
    *(FileName + (tmp++)) = end_time.minute / 10 + '0';
    *(FileName + (tmp++)) = end_time.minute % 10 + '0';
    *(FileName + (tmp++)) = end_time.second / 10 + '0';
    *(FileName + (tmp++)) = end_time.second % 10 + '0';
    tmp++;

     
    *(FileName + (tmp++)) = (pstSearchResult->rec_norm == REC_PAL)?'0':'1';

     
    switch(pstSearchResult->rec_resolution)
    {
        case REC_D1:
        default:
            *(FileName + (tmp++)) = '0';
            break;
        case REC_HD1:
            *(FileName + (tmp++)) = '1';
            break;
        case REC_CIF:
            *(FileName + (tmp++)) = '2';
            break;
    }

    /*record type*/
	for(i = 0; i < 8; i++)
	{
		tmprectype = (pstSearchResult->rec_type >> (4 * i)) & 0xf;
		*(FileName + (tmp++)) = (tmprectype < 10) ? (tmprectype + '0') : (tmprectype - 10 + 'A');
	}

	 
	return RS_SUCCESS;
}

RS_S32 CFileManage::FSM_ParseFileName(RS_S8 *FileName, FSM_Parse_Name_Result_S *pstParseNameResult)
{
	RS_S32 tmp = 0;
	RS_S32 i = 0;
	RS_U8 tmprectype = 0;

	 
	if (NULL == FileName || NULL == pstParseNameResult)
	{
		DEBUG("Pointer is invalid!\n");
		return RS_FAILURE;
	}

	rs_memset_s(pstParseNameResult, sizeof(FSM_Parse_Name_Result_S), 0, sizeof(FSM_Parse_Name_Result_S));

	tmp = 14;
	pstParseNameResult->u32Channel = (*(FileName + (tmp ++)) - '0') * 10;
	pstParseNameResult->u32Channel += (*(FileName + (tmp ++)) - '0');
	pstParseNameResult->u32Channel -= 1;
	tmp ++;

	pstParseNameResult->stStart.year = (*(FileName + (tmp ++)) - '0') * 10;
	pstParseNameResult->stStart.year += (*(FileName + (tmp ++)) - '0');
	pstParseNameResult->stEnd.year = pstParseNameResult->stStart.year;
	pstParseNameResult->stStart.month = (*(FileName + (tmp ++)) - '0') * 10;
	pstParseNameResult->stStart.month += (*(FileName + (tmp ++)) - '0');
	pstParseNameResult->stEnd.month = pstParseNameResult->stStart.month;
	pstParseNameResult->stStart.day = (*(FileName + (tmp ++)) - '0') * 10;
	pstParseNameResult->stStart.day += (*(FileName + (tmp ++)) - '0');
	pstParseNameResult->stEnd.day = pstParseNameResult->stStart.day;
	tmp ++;

	pstParseNameResult->stStart.hour = (*(FileName + (tmp ++)) - '0') * 10;
	pstParseNameResult->stStart.hour += (*(FileName + (tmp ++)) - '0');
	pstParseNameResult->stStart.minute = (*(FileName + (tmp ++)) - '0') * 10;
	pstParseNameResult->stStart.minute += (*(FileName + (tmp ++)) - '0');
	pstParseNameResult->stStart.second = (*(FileName + (tmp ++)) - '0') * 10;
	pstParseNameResult->stStart.second += (*(FileName + (tmp ++)) - '0');
	tmp ++;

	pstParseNameResult->stEnd.hour = (*(FileName + (tmp ++)) - '0') * 10;
	pstParseNameResult->stEnd.hour += (*(FileName + (tmp ++)) - '0');
	pstParseNameResult->stEnd.minute = (*(FileName + (tmp ++)) - '0') * 10;
	pstParseNameResult->stEnd.minute += (*(FileName + (tmp ++)) - '0');
	pstParseNameResult->stEnd.second = (*(FileName + (tmp ++)) - '0') * 10;
	pstParseNameResult->stEnd.second += (*(FileName + (tmp ++)) - '0');
	tmp ++;
    tmp ++;
    pstParseNameResult->u32RecordFormat = (*(FileName + (tmp ++)) - '0');

	tmp = 45;

	for(i = 0; i < 8; i++)
	{
		tmprectype = *(FileName + (tmp ++));
		tmprectype = (tmprectype < 65)?(tmprectype - '0'):(tmprectype - 'A' + 10);
		pstParseNameResult->u32RecordType |= tmprectype << (4 * i);
	}

	return RS_SUCCESS;

}

 
RS_S32 CFileManage::FSM_CheckSearchType(FSM_SEARCH_TYPE_S *pstSearchType)
{
	RS_BOOL bNewDay = RS_FALSE;

	 
	if((pstSearchType->stStart.year < 0 || pstSearchType->stStart.month > 12 || pstSearchType->stStart.month < 0 || \
		pstSearchType->stStart.day > 31 || pstSearchType->stStart.day < 0) || \
		(pstSearchType->stEnd.year < 0 || pstSearchType->stEnd.month > 12 || pstSearchType->stEnd.month < 0 || \
		pstSearchType->stEnd.day > 31 || pstSearchType->stEnd.day < 0))
	{
		DEBUG("Search date is invalid!\n");
		return RS_FAILURE;
	}

	 
	int startDaynum = pstSearchType->stStart.year * 365 + pstSearchType->stStart.month * 30 + pstSearchType->stStart.day;
	int endDaynum = pstSearchType->stEnd.year * 365 + pstSearchType->stEnd.month * 30 + pstSearchType->stEnd.day;
	if(startDaynum < endDaynum)
	{
		bNewDay = RS_TRUE;
	}

	RS_S32 starttime = pstSearchType->stStart.hour*3600 + pstSearchType->stStart.minute*60 + pstSearchType->stStart.second;
	RS_S32 endtime = pstSearchType->stEnd.hour*3600 + pstSearchType->stEnd.minute*60 + pstSearchType->stEnd.second;
	if((endtime < starttime) && (bNewDay == RS_FALSE))
	{
		DEBUG("Search type is invalid!\n");
		return RS_FAILURE;
	}

	return RS_SUCCESS;
}

RS_S32 CFileManage::CompareRecordTime(record_time_t &stSrcTime, record_time_t &stDesTime)
{
	stSrcTime.reserved = 0;
	stDesTime.reserved = 0;
	
	if (stSrcTime.datetime == stDesTime.datetime)
		return 0;
	else
		return (stSrcTime.datetime > stDesTime.datetime) ? 1 : -1;
}

RS_S32 CFileManage::FSM_AddAreaFilter(RS_S32 s32Fd, mo_area_t &area, rec_output_event_t *output_event)
{
    
    if(s32Fd < 0 || s32Fd >= MAX_FSMANAGE_HANDLER_NUM ||
       m_astFsManageHandler[s32Fd].bInitialized == RS_FALSE ||
       m_astFsManageHandler[s32Fd].moFilter ||
       m_astFsManageHandler[s32Fd].pstAllRecSect == NULL)
    {
    	DEBUG("\033[1;33m [%s]<%d>[-------]\033[0;39m\n",__func__,__LINE__);
        return RS_FAILURE;
   	}
    
    std::vector<output_event_t> filtered;
    output_event_t event;
    timeslots_of_moarea_t result;
    memset(&event, 0, sizeof(event));
    for(int i=0; i<m_astFsManageHandler[s32Fd].s32AllRecNum; i++)
    {
        
        if(rfs_read_moarea(&area, m_astFsManageHandler[s32Fd].pstAllRecSect + i, 2, &result) < 0)
        {
            DEBUG("mosearch err\n");
            continue;
        }
        
        event = m_astFsManageHandler[s32Fd].pstAllRecSect[i];
        event.file_size = 0;
        for(int j=0; j<result.num; j++)
        {
            event.start_time = result.pTimeSlots[j].time;
            U64ToRecTime(RecTimeToU64(result.pTimeSlots[j].time) + result.pTimeSlots[j].seconds * 1000000LLU,
                         event.end_time);
            filtered.push_back(event);
        }
        rfs_read_moarea_stop(&result);
    }
	DEBUG("\033[1;33m [%s]<%d>[-------]\033[0;39m\n",__func__,__LINE__);
    
    DEBUG("Event count: %d\n", filtered.size());
	DEBUG("\033[1;33m [%s]<%d>[-------]\033[0;39m\n",__func__,__LINE__);
    m_astFsManageHandler[s32Fd].moFilter = true;
    m_astFsManageHandler[s32Fd].s32AllRecNum = filtered.size();
    m_astFsManageHandler[s32Fd].pstAllRecSect =
            filtered.empty()? NULL : new output_event_t[filtered.size()];
    std::copy(filtered.begin(), filtered.end(), m_astFsManageHandler[s32Fd].pstAllRecSect);

    output_event->event_nums = m_astFsManageHandler[s32Fd].s32AllRecNum;
    output_event->buf = m_astFsManageHandler[s32Fd].pstAllRecSect;
    return RS_SUCCESS;
}

RS_S32 CFileManage::FSM_AddMDAttrFilter(RS_S32 s32Fd, RS_U32 attr, RS_U32 type)
{
	
	if(s32Fd < 0 || s32Fd >= MAX_FSMANAGE_HANDLER_NUM ||
	   m_astFsManageHandler[s32Fd].bInitialized == RS_FALSE ||
	   m_astFsManageHandler[s32Fd].mdAttrFilter ||
	   m_astFsManageHandler[s32Fd].pstAllRecSect == NULL)
		return RS_FAILURE;

	
	std::vector<output_event_t> filtered;

	for(int i=0; i<m_astFsManageHandler[s32Fd].s32AllRecNum; i++)
	{
        output_event_t &event = m_astFsManageHandler[s32Fd].pstAllRecSect[i];

        RS_U32 mdAttr = (event.rec_norm) >> 1;
        
        RS_U32 mdHumanAttr = (attr & 0x1);
        RS_U32 mdVehileAttr = (attr & (0x1 << 1));
        
        RS_U32 evHumanAttr = (event.rec_norm & (0x1 << 1));
        RS_U32 evVehileAttr = (event.rec_norm & (0x1 << 2));
		RS_U32 rType = event.rec_type;

        if (mdHumanAttr && !mdVehileAttr && (type != 4) && !evHumanAttr && evVehileAttr)
            event.rec_type = REC_NORMAL;
        if (!mdHumanAttr && mdVehileAttr && (type != 4) && evHumanAttr && !evVehileAttr)
            event.rec_type = REC_NORMAL;
        if ((rType & REC_MDALARM) && (type != 4) && (mdAttr == 0))
            event.rec_type = REC_NORMAL;
        else if((rType & REC_MDALARM) && attr && !(attr & mdAttr) && type == 4)
			continue;

		filtered.push_back(event);
	}
	
	DEBUG("filter motion detect attrbute(%#x) event count: %d\n", attr, filtered.size());
	m_astFsManageHandler[s32Fd].mdAttrFilter = true;
	m_astFsManageHandler[s32Fd].s32AllRecNum = filtered.size();
	m_astFsManageHandler[s32Fd].pstAllRecSect =
			filtered.empty()? NULL : new output_event_t[filtered.size()];
	std::copy(filtered.begin(), filtered.end(), m_astFsManageHandler[s32Fd].pstAllRecSect);
	return RS_SUCCESS;
}


#if !defined(SUPPORT_VE_VIRTUAL_I)
/*********************************************************************
	Description:       ，       ，   buf     
	input parameter:
	output parameter:
	Return:
	author: xkg 2012.6.21
	Modification:
********************************************************************/
RS_S32 CFileManage::StartFrameRead(RS_S32 chnID, START_READ_INFO_S &stInfo)
{
	CObjectLock objectLock(&m_aCMutLock[chnID]);

	if (m_aDvrfsRd[chnID] < 0)
	{
		if ((m_aDvrfsRd[chnID] = rfs_read_start(chnID)) < 0)
		{
			DEBUG("chn%d read start err\n", chnID);
			return RS_FAILURE;
		}
	}
	
	m_aFrameNo[chnID] = 0;
	m_aSeekDirection[chnID] = FILE_SEEK_FRNT;
	m_abContinuousRead = stInfo.bContinuousRead;
	RS_TO_FSTIME(stInfo.stStartTime, m_aReadStartTime[chnID]);
	m_fsmFd = stInfo.FsmFd;
	m_aReadFileTime[chnID] = DateTimeToU64(stInfo.stStartTime);
	m_aRecType[chnID] = stInfo.enRecordType;

	rs_memset_s(&m_astRecOutPut[chnID], sizeof(output_event_t), 0, sizeof(output_event_t));
	if(!m_abContinuousRead)
	{
		m_astRecOutPut[chnID] = stInfo.stEvent;
	}
#ifdef FIND_FILE_BY_FRAME_TIME
	FindNextFile(chnID, m_aReadStartTime[chnID]);
#else
	FindFileByTime(chnID);
#endif

	switch(stInfo.enMaxRes)
	{
		case RES_QCIF:
		case RES_CIF:
		case RES_WQCIF:
		case RES_FE_240:
		case RES_FE_256:
		{
			m_aMaxFrameLen[chnID] = 64*1024;
			break;
		}
		case RES_2CIF:
		case RES_HD1:
		case RES_D1:
		case RES_WCIF:
		case RES_W2CIF:
		case RES_WHD1:
		case RES_FE_480:
		case RES_FE_512:
		{
			m_aMaxFrameLen[chnID] = 128*1024;
			break;
		}
		case RES_WD1:
		{
			m_aMaxFrameLen[chnID] = 256*1024;
			break;
		}
		case RES_QVGA:
		case RES_VGA:
		case RES_XGA:
		case RES_SXGA:
		case RES_UXGA:
		case RES_3M:
		case RES_WVGA:
		case RES_WSXGA:
		case RES_WUXGA:
		case RES_WQXGA:
		case RES_720P:
		case RES_1080P:
		case RES_FE_720:
		{
			m_aMaxFrameLen[chnID] = 4*128*1024;
			break;
		}
		default:
		{
			DEBUG("enMaxRes=%d error\n",stInfo.enMaxRes);
			return RS_FAILURE;
		}
	}

	if (stInfo.bufLen < m_aMaxFrameLen[chnID]*4)
	{
		DEBUG("buf too small ch=%d maxFrame=%d burLen=%d\n",chnID, m_aMaxFrameLen[chnID], stInfo.bufLen);
		return RS_FAILURE;
	}

	m_apBufBase[chnID][0] = stInfo.pBuf;
	m_apBufBase[chnID][1] = stInfo.pBuf + (stInfo.bufLen>>1);
	m_apReadBuf[chnID][0] = NULL;
	m_apReadBuf[chnID][1] = NULL;
	m_aReadLen[chnID] = (stInfo.bufLen>>1) - m_aMaxFrameLen[chnID];
	m_aDataLen[chnID][0] = 0;
	m_aDataLen[chnID][1] = 0;
	m_apWorkBuf[chnID] = NULL;
	m_aWorkDataLen[chnID] = 0;
	m_abExchangeFile[chnID] = RS_FALSE;
	
	DateTime_t time = stInfo.stStartTime;
	time.hour = time.minute = time.second = 0;
	m_aDayTime = DateTimeToU64(time);

	if (m_chnCount <= 0)
	{
		m_aPlayChn = 0;
		m_bReadDataThreadRun = RS_TRUE;
		m_SearchNextDay = 1;
		m_readDataThreadId = CreateNormalThread(ReadDataThread, this);
	}
	m_aPlayChn |= (1 << chnID);
	m_chnCount++;
	m_abReadByKeyFrame[chnID] = RS_FALSE;
	m_abFirstRead[chnID] = RS_TRUE;

	return RS_SUCCESS;
}

/*********************************************************************
	Description:       ，   buf     
	input parameter:
	output parameter:
	Return:
	author: xkg 2012.6.21
	Modification:
********************************************************************/
RS_S32 CFileManage::StopFrameRead(RS_S32 chnID)
{
	m_aCMutLock[chnID].MutLock();
	m_abReadByKeyFrame[chnID] = RS_TRUE;
	m_abFirstRead[chnID] = RS_FALSE;

	if (m_aDvrfsRd[chnID] >= 0)
	{
		rfs_read_stop(m_aDvrfsRd[chnID]);
		m_aDvrfsRd[chnID] = -1;
	}

	m_chnCount--;
	if (m_chnCount <= 0)
	{
		m_aCMutLock[chnID].UnMutLock();
		if (m_bReadDataThreadRun)
		{
			m_bReadDataThreadRun = RS_FALSE;
			WaitExitThread(m_readDataThreadId);
			m_readDataThreadId = -1;
		}
	}
	else
	{
		m_aCMutLock[chnID].UnMutLock();
	}

	return RS_SUCCESS;
}

/*********************************************************************
	Description:          ，          
	input parameter:
	output parameter:
	Return:
	author: xkg 2012.6.21
	Modification:
********************************************************************/
FILE_MAL_RET_E CFileManage::SeekFile(RS_S32 chnID, DIRECTION_E enDirection, const DateTime_t &stTime, RS_BOOL bReadKeyFrame/* = RS_FALSE*/)
{
	RS_S32 ret = RS_FAILURE;

	CObjectLock objectLock(&m_aCMutLock[chnID]);

	m_aSeekDirection[chnID] = TABLE_DIRECTION_TO_FS_SEEK[enDirection];
	RS_TO_FSTIME(stTime, m_aReadStartTime[chnID]);
	m_aReadFileTime[chnID] = DateTimeToU64(stTime);

	DEBUG("seekfile %d-%d-%d %d:%d:%d\n", m_aReadStartTime[chnID].year, m_aReadStartTime[chnID].month, \
		m_aReadStartTime[chnID].day, m_aReadStartTime[chnID].hour, m_aReadStartTime[chnID].minute, m_aReadStartTime[chnID].second);

#ifdef FIND_FILE_BY_FRAME_TIME
	ret = FindNextFile(chnID, m_aReadStartTime[chnID]);
#else
	ret = FindFileByTime(chnID);
#endif

	if(bReadKeyFrame)
	{
		m_abReadByKeyFrame[chnID] = RS_TRUE;
		m_apReadBuf[chnID][0] = m_apBufBase[chnID][0];
	}
	else
	{
		m_abReadByKeyFrame[chnID] = RS_FALSE;
		m_apWorkBuf[chnID] = NULL;
		m_aWorkDataLen[chnID] = 0;
		m_apReadBuf[chnID][0] = NULL;
		m_apReadBuf[chnID][1] = NULL;
		m_abFirstRead[chnID] = RS_TRUE;
		m_abExchangeFile[chnID] = RS_FALSE;
		m_aFrameNo[chnID] = 0;
	}

	if(ret != RS_SUCCESS)
	{
		DEBUG("find file fail \n");
		return FILE_RET_FAILURE;
	}
	else
	{
		return FILE_RET_SUCCESS;
	}
}

/*********************************************************************
	Description:          ，  buf        
	input parameter:
	output parameter:
	Return:
	author: xkg 2012.6.21
	Modification:
********************************************************************/
FILE_MAL_RET_E CFileManage::ReadNextFrame(RS_S32 chnID, FRAME_DATA_S *pstFrame)
{
	RS_S32 ret = RS_FALSE;
	RSFrameHead *pRShead = NULL;
	RS_S32 count = 0;
	RS_S32 currBufIndex = 0;
	RS_U32 frameLen = 0;

	CObjectLock objectLock(&m_aCMutLock[chnID]);
	currBufIndex = m_aCurrWorkBufIndex[chnID];
	if (m_apWorkBuf[chnID] == NULL)
	{
		if (m_apReadBuf[chnID][currBufIndex] == NULL)
		{
			if (m_abHaveFile[chnID])
			{
				DEBUG("no data ch=%d \n", chnID);
				return FILE_RET_FAILURE;
			}
			else
			{
				DEBUG("no next file ch=%d \n", chnID);
				return FILE_RET_END;
			}
		}

		//m_abExchangeFile[chnID] = RS_FALSE;
		m_apWorkBuf[chnID] = m_apReadBuf[chnID][currBufIndex] + m_aStartOffset[chnID][currBufIndex];
		m_aWorkDataLen[chnID] = m_aDataLen[chnID][currBufIndex] - m_aStartOffset[chnID][currBufIndex];
	}

	while(1)
	{
		if(m_aWorkDataLen[chnID] >= sizeof(RSFrameHead))
		{
			pRShead = (RSFrameHead *)m_apWorkBuf[chnID];
			if((memcmp(&pRShead->FrameTag, "RSFm", sizeof(UINT)) == 0) && (pRShead->Channel == chnID))
			{
				switch(pRShead->FrameType)
				{
					case RSIFrame:
						count = 0;
						break;
					case RSPFrame:
						count = 0;
						break;
				#if defined(SUPPORT_VE_VIRTUAL_I) || defined(SUPPORT_AVBR)
					case RSVirIFrame:
						count = 0;
						break;
				#endif
					case RSAFrame:
						count = 0;
						break;
					default:
						m_apWorkBuf[chnID]++;
						m_aWorkDataLen[chnID]--;
						if ((count % 2000) == 0)
						{
							DEBUG("frame parse error!, u32SrcChn=%d\n", chnID);
						}
						if (m_aWorkDataLen[chnID] >= sizeof(RSFrameHead))
						{
							continue;
						}
						else
						{
							
							ret = ExchangeBuf(chnID);
							if (RS_SUCCESS == ret)
							{
								continue;
							}
							else
							{
								if (m_abHaveFile[chnID])
								{
									DEBUG("no data ch=%d \n", chnID);
									return FILE_RET_FAILURE;
								}
								else
								{
									DEBUG("no next file ch=%d \n", chnID);
									return FILE_RET_END;
								}
							}
						}
				}

				
				frameLen = sizeof(RSFrameHead) + ((pRShead->FrameSize + 7) / 8 * 8);

				if(frameLen > m_aWorkDataLen[chnID])
				{
					if(m_aWorkDataLen[chnID] > m_aMaxFrameLen[chnID])
					{
						m_abExchangeFile[chnID] = RS_TRUE;
					}

					ret = ExchangeBuf(chnID);
					if (RS_SUCCESS == ret)
					{
						continue;
					}
					else
					{
						if (m_abHaveFile[chnID])
						{
							DEBUG("no data ch=%d \n", chnID);
							return FILE_RET_FAILURE;
						}
						else
						{
							DEBUG("no next file ch=%d \n", chnID);
							return FILE_RET_END;
						}
					}
				}

				pstFrame->pFrameHead = (RSFrameHead *)m_apWorkBuf[chnID];
				pstFrame->pData = (m_apWorkBuf[chnID] + sizeof(RSFrameHead));
				m_apWorkBuf[chnID] = m_apWorkBuf[chnID] + frameLen;
				m_aWorkDataLen[chnID] = (m_aWorkDataLen[chnID] - frameLen);
#if !defined(SUPPORT_VE_VIRTUAL_I)
				if ((pstFrame->pFrameHead->FrameType == RSPFrame) || (pstFrame->pFrameHead->FrameType == RSIFrame))
#else
				if ((pRShead->FrameType == RSPFrame) || (pRShead->FrameType == RSIFrame) ||(pRShead->FrameType == RSVirIFrame))
#endif
				{
#if !defined(SUPPORT_VE_VIRTUAL_I)
					if (pstFrame->pFrameHead->Time < m_aReadFileTime[chnID] ||
						(pstFrame->pFrameHead->Time == m_aReadFileTime[chnID] && m_aFrameNo[chnID] >= pRShead->FrameNo))
					{
						continue;
					}
					else if(pstFrame->pFrameHead->Time > 86400000000LL + m_aReadFileTime[chnID]) 
					{
						continue;
					}
#endif		
					m_aFrameNo[chnID] = pRShead->FrameNo;
					m_aReadFileTime[chnID] = pstFrame->pFrameHead->Time;
				}
				return FILE_RET_SUCCESS;
			}
			else
			{
				count++;
				m_apWorkBuf[chnID]++;
				m_aWorkDataLen[chnID]--;
				if ((count % 2000) == 0)
				{
					DEBUG("frame parse error!, u32SrcChn=%d\n", chnID);
				}
				if (m_aWorkDataLen[chnID] >= sizeof(RSFrameHead))
				{
					continue;
				}
				else
				{
					
					ret = ExchangeBuf(chnID);
					if (RS_SUCCESS == ret)
					{
						continue;
					}
					else
					{
						if (m_abHaveFile[chnID])
						{
							DEBUG("no data ch=%d \n", chnID);
							return FILE_RET_FAILURE;
						}
						else
						{
							DEBUG("no next file ch=%d \n", chnID);
							return FILE_RET_END;
						}
					}
				}
			}
		}
		else
		{
			
			ret = ExchangeBuf(chnID);
			if (RS_SUCCESS == ret)
			{
				continue;
			}
			else
			{
				if (m_abHaveFile[chnID])
				{
					DEBUG("no data ch=%d \n", chnID);
					return FILE_RET_FAILURE;
				}
				else
				{
					DEBUG("no next file ch=%d \n", chnID);
					return FILE_RET_END;
				}
			}
		}
	}

	return FILE_RET_FAILURE;
}

#if defined(SUPPORT_VE_VIRTUAL_I)
FILE_MAL_RET_E CFileManage::ReadIFrame(RS_S32 chnID, RS_S32 skipNum, FRAME_DATA_S *pstFrame)
{
    RS_S32 readLen = -1;
    RS_S32 ret = RS_FAILURE;
    RS_S32 offset = 0;
    record_time_t time;
    bool firstGetFlag = false;
    if(m_aDvrfsRd[chnID] < 0) {
        return FILE_RET_FAILURE;
    }
    if(!m_abReadByKeyFrame[chnID]) {
        return FILE_RET_END;
    }
    if (m_aSeekDirection[chnID] != FILE_SEEK_FRNT && m_aSeekDirection[chnID] != FILE_SEEK_BACK) {
        return FILE_RET_FAILURE;
    }
	while (1) 
	{
		if (m_abHaveFile[chnID] == RS_FALSE) 
		{
			return FILE_RET_END;
		}
		if (firstGetFlag) 
		{
			readLen = rfs_get_current_kframe(m_aDvrfsRd[chnID], m_apBufBase[chnID][0], m_aMaxFrameLen[chnID], &offset, &time);
		} 
		else if (m_aSeekDirection[chnID] == FILE_SEEK_FRNT) 
		{
			readLen = rfs_get_next_kframe(m_aDvrfsRd[chnID], m_apBufBase[chnID][0], m_aMaxFrameLen[chnID], &offset, skipNum+1, &time);
		} 
		else
		{
			readLen = rfs_get_prev_kframe(m_aDvrfsRd[chnID], m_apBufBase[chnID][0], m_aMaxFrameLen[chnID], &offset, skipNum+1, &time);
		}
		firstGetFlag = false;
		if (readLen < 0 && EFS_READ_IFRAM_ERR != readLen) {
			return FILE_RET_END;
		} 
		else if (readLen > 0) 
		{
			RSFrameHead *pFrameHead = (RSFrameHead *)(m_apReadBuf[chnID][0] + offset);
			if((memcmp(&pFrameHead->FrameTag, "RSFm", sizeof(UINT)) != 0) || pFrameHead->Channel != chnID ||
			(pFrameHead->FrameType != RSIFrame && pFrameHead->FrameType != RSVirIFrame))
			{
				return FILE_RET_FAILURE;
			}
           		int FrameLen = sizeof(RSFrameHead) + pFrameHead->FrameSize;
			if (readLen < FrameLen)
			{
				DEBUG("[%s][%d]Frame is broken,find the next frame readLen:%d FrameLen:%d\n", __FUNCTION__, __LINE__,
			      		readLen, FrameLen);
				continue;
			}
           		break;
       	} 
		else 
       	{
			if (!m_abContinuousRead)
			{
				m_abHaveFile[chnID] = RS_FALSE;
				return FILE_RET_END;
			}
			record_time_t readFileTime;
			if(m_aSeekDirection[chnID] == FILE_SEEK_FRNT) 
			{
				U64ToRecTime(m_aReadFileTime[chnID] + 1000000 * (skipNum+1), readFileTime);
				ret = FindNextFile(chnID, readFileTime);
			}
			else 
			{
				U64ToRecTime(m_aReadFileTime[chnID] - 1000000 * (skipNum+1), readFileTime);
				ret = FindPreFile(chnID, readFileTime);
			}
			if (RS_SUCCESS != ret)
			{
				return FILE_RET_END;
			}
			firstGetFlag = true;
		}
    	}
    pstFrame->pFrameHead = (RSFrameHead *)(m_apReadBuf[chnID][0] + offset);
    pstFrame->pData = m_apReadBuf[chnID][0] + offset + sizeof(RSFrameHead);

    if (time.datetime) {
        pstFrame->pFrameHead->Time = RecTimeToU64(time);
        pstFrame->pFrameHead->bHide = true;
    }
    m_aReadFileTime[chnID] = pstFrame->pFrameHead->Time;
    return FILE_RET_SUCCESS;
}
#else
/*********************************************************************
	Description:      
	input parameter:
	output parameter:
	Return:
	author: xkg 2012.6.21
	Modification:
********************************************************************/
FILE_MAL_RET_E CFileManage::ReadIFrame(RS_S32 chnID, RS_S32 skipNum, FRAME_DATA_S *pstFrame)
{
	RS_S32 readLen = -1;
	RS_S32 ret = RS_FAILURE;
	RS_S32 offset = 0;
	RS_S32 FrameLen = 0;

	CObjectLock objectLock(&m_aCMutLock[chnID]);
	if(m_abReadByKeyFrame[chnID])
	{
		if(m_aDvrfsRd[chnID] < 0)
		{
			DEBUG("ReadIFrame:please open channel %d first\n", chnID);
			return FILE_RET_FAILURE;
		}

		if (m_abHaveFile[chnID] == RS_FALSE)
		{
			return FILE_RET_END;
		}
		
		if(m_aSeekDirection[chnID] == FILE_SEEK_FRNT)
		{
			readLen = rfs_get_next_kframe(m_aDvrfsRd[chnID], m_apReadBuf[chnID][0], m_aMaxFrameLen[chnID], &offset, skipNum+1);
		}
		else if(m_aSeekDirection[chnID] == FILE_SEEK_BACK)
		{
			readLen = rfs_get_prev_kframe(m_aDvrfsRd[chnID], m_apReadBuf[chnID][0], m_aMaxFrameLen[chnID], &offset, skipNum+1);
		}
		else
		{
			DEBUG("Read IFrame:m_aDirect[%d]=%d\n", chnID, m_aSeekDirection[chnID]);
			return FILE_RET_FAILURE;
		}
	}
	else
	{
		return FILE_RET_END;
	}

	if ((0 == readLen) || EFS_READ_IFRAM_ERR == readLen)
	{
NEXT:
		if (m_abContinuousRead)
		{
			offset = 0;
			if(m_aSeekDirection[chnID] == FILE_SEEK_FRNT)
			{
#ifdef FIND_FILE_BY_FRAME_TIME
				record_time_t readFileTime;
				m_aReadFileTime[chnID] += 1000000;
				U64ToRecTime(m_aReadFileTime[chnID], readFileTime);
				ret = FindNextFile(chnID, readFileTime);
#else
				record_time_t readFileTime;
				//m_aReadFileTime[chnID] += 1000000;
				U64ToRecTime(m_aReadFileTime[chnID] + 1000000, readFileTime);
				ret = FindNextFile(chnID, readFileTime);
				//ret = FindNextFile(chnID);
#endif
				if (RS_SUCCESS != ret)
				{
					return FILE_RET_END;
				}
				readLen = rfs_get_next_kframe(m_aDvrfsRd[chnID], m_apReadBuf[chnID][0], m_aMaxFrameLen[chnID], &offset, skipNum+1);
			}
			else if(m_aSeekDirection[chnID] == FILE_SEEK_BACK)
			{
#ifdef FIND_FILE_BY_FRAME_TIME
				record_time_t readFileTime;
				m_aReadFileTime[chnID] -= 1000000;
				U64ToRecTime(m_aReadFileTime[chnID], readFileTime);
				ret = FindPreFile(chnID, readFileTime);
#else
				record_time_t readFileTime;
				//m_aReadFileTime[chnID] -= 1000000;
				U64ToRecTime(m_aReadFileTime[chnID] - 1000000, readFileTime);
				ret = FindPreFile(chnID, readFileTime);
				//ret = FindPreFile(chnID);
#endif
				if (RS_SUCCESS != ret)
				{
					return FILE_RET_END;
				}
				readLen = rfs_get_prev_kframe(m_aDvrfsRd[chnID], m_apReadBuf[chnID][0], m_aMaxFrameLen[chnID], &offset, skipNum+1);
			}
			else
			{
				DEBUG("Read IFrame:m_aDirect[%d]=%d\n", chnID, m_aSeekDirection[chnID]);
				return FILE_RET_FAILURE;
			}

			if (readLen <= 0)
			{
				DEBUG("%s %d readLen=%d\n", __FUNCTION__, __LINE__, readLen);
				goto NEXT;
				//return FILE_RET_END;
			}
			else
			{
				pstFrame->pFrameHead = (RSFrameHead *)(m_apReadBuf[chnID][0] + offset);
				pstFrame->pData = m_apReadBuf[chnID][0] + offset + sizeof(RSFrameHead);

				m_aReadFileTime[chnID] = pstFrame->pFrameHead->Time;
				return FILE_RET_SUCCESS;
			}
		}
		else
		{
			m_abHaveFile[chnID] = RS_FALSE;
			return FILE_RET_END;
		}
	}
	else if (readLen < 0)
	{
		DEBUG("Read IFrame:m_aDirect[%d]=%d readLen=%d\n", chnID, m_aSeekDirection[chnID], readLen);
		return FILE_RET_END;
	}

	pstFrame->pFrameHead = (RSFrameHead *)(m_apReadBuf[chnID][0] + offset);
	pstFrame->pData = m_apReadBuf[chnID][0] + offset + sizeof(RSFrameHead);

	if((memcmp(&pstFrame->pFrameHead->FrameTag, "RSFm", sizeof(UINT)) != 0) || (pstFrame->pFrameHead->Channel != chnID) || 
	pstFrame->pFrameHead->FrameType != RSIFrame)
	{
		return FILE_RET_FAILURE;
	}
	
	FrameLen = sizeof(RSFrameHead) + pstFrame->pFrameHead->FrameSize;
	if (readLen < FrameLen)
	{
		DEBUG("[%s][%d]Frame is broken,find the next frame readLen:%d FrameLen:%d\n", __FUNCTION__, __LINE__, 
			readLen, FrameLen);
		goto NEXT;
	}
	
	m_aReadFileTime[chnID] = pstFrame->pFrameHead->Time;
	return FILE_RET_SUCCESS;
}
#endif
RS_VOID * CFileManage::ReadDataThread(RS_VOID *pPara)
{
	RS_S32 i = 0;
	RS_S32 j = 0;
	RS_S32 dataLen = 0;
	RS_S32 offset = 0;
	RS_BOOL sleepFlg = RS_TRUE;
	FILE_MAL_RET_E readRet;
	RS_U32 aNoFileCount[MAX_CHN_NUM];
	CFileManage *pCFileManage = (CFileManage *)pPara;
	RS_S8 aPthreadName[64];
	rs_memset_s(aPthreadName, sizeof(aPthreadName), 0, sizeof(aPthreadName));
	rs_memset_s(aNoFileCount, sizeof(aNoFileCount), 0, sizeof(aNoFileCount));
	rs_sprintf_s(aPthreadName, sizeof(aPthreadName), "read_hdd");
	prctl(PR_SET_NAME, (unsigned long)aPthreadName, 0,0,0);

	prctl(PR_SET_NAME, (unsigned long)"CFileManage ReadData", 0,0,0);
	while(pCFileManage->m_bReadDataThreadRun)
	{
		sleepFlg = RS_TRUE;

		for (j=0; j<MAX_CHN_NUM; j++)
		{
			CObjectLock objectLock(&pCFileManage->m_aCMutLock[j]);
			if (pCFileManage->m_abReadByKeyFrame[j])
			{
				continue;
			}

			if (!pCFileManage->m_abHaveFile[j])
			{
				continue;
			}

			if (pCFileManage->m_apReadBuf[j][i] == NULL)
			{
				offset = 0;
				pCFileManage->m_apReadBuf[j][i] = pCFileManage->m_apBufBase[j][i] + pCFileManage->m_aMaxFrameLen[j];
				if (pCFileManage->m_abFirstRead[j])
				{
					//if (!pCFileManage->m_abHaveFile[j])
					//{
						//pCFileManage->m_apReadBuf[j][i] = NULL;
						//continue;
					//}

					readRet = pCFileManage->ReadData(j, i, pCFileManage->m_aReadLen[j], &dataLen, &offset);
					if (readRet == FILE_RET_SUCCESS)
					{
						pCFileManage->m_aCurrWorkBufIndex[j] = i;
						pCFileManage->m_aDataLen[j][i] = dataLen;
						pCFileManage->m_aStartOffset[j][i] = offset;
						sleepFlg = RS_FALSE;
						pCFileManage->m_abFirstRead[j] = RS_FALSE;
					}
					else
					{
						pCFileManage->m_apReadBuf[j][i] = NULL;
					}
				}
				else
				{
					readRet = pCFileManage->ReadData(j, i, pCFileManage->m_aReadLen[j], &dataLen, &offset);
					if (readRet == FILE_RET_SUCCESS)
					{
						pCFileManage->m_aDataLen[j][i] = dataLen;
						//pCFileManage->m_aStartOffset[j][i] = 0;
						pCFileManage->m_aStartOffset[j][i] = offset;
						sleepFlg = RS_FALSE;
					}
					else
					{
						pCFileManage->m_apReadBuf[j][i] = NULL;
					}
				}
			}
		}
		i = (i + 1) % 2;

		if (sleepFlg)
		{
			usleep(10000);
		}
	}
	return NULL;
}

#ifdef SUPPORT_VE_VIRTUAL_I
RS_S32 CFileManage::ReadEventData(RS_S32 chnID, void *buf, RS_S32 bufLen, RS_S32 *pOffset/*, bool &routineData*/)
{
    RS_S32 s32ReadLenTmp = 0;
    record_time_t time;
    s32ReadLenTmp = rfs_read(m_aDvrfsRd[chnID], buf, bufLen, pOffset, &time);
    if (s32ReadLenTmp > 0 && time.datetime)
    {
        if (*pOffset + (int)sizeof(RSFrameHead) > s32ReadLenTmp)
        {
            DEBUG("===========offset:%d + hSize:%d=%d, tmp:%d\n",
                   *pOffset, (int)sizeof(RSFrameHead), *pOffset + (int)sizeof(RSFrameHead), s32ReadLenTmp);
        }
        assert(*pOffset + (int)sizeof(RSFrameHead) <= s32ReadLenTmp);
        RSFrameHead &frameHead = *(RSFrameHead *)((char *)buf + *pOffset);
        frameHead.Time = RecTimeToU64(time);
        frameHead.bHide = true;
    }
    return s32ReadLenTmp;
}
#endif
FILE_MAL_RET_E CFileManage::ReadData(RS_S32 chnID, RS_S32 bufIndex, RS_S32 bufLen, RS_S32 *pDataLen, RS_S32 *pOffset)
{
	RS_S32 ret = RS_FAILURE;
	RS_S32 s32ReadLenTmp = 0;

	*pDataLen = 0;
	*pOffset = 0;
	if ((NULL == m_apReadBuf[chnID][bufIndex]) || (bufLen <= 0))
	{
		DEBUG("m_apReadBuf or bufLen Error, m_apReadBuf=0x%x bufLen=%d",(int)m_apReadBuf[chnID][bufIndex],bufLen);
		return FILE_RET_FAILURE;
	}

#ifdef SUPPORT_VE_VIRTUAL_I
    s32ReadLenTmp = ReadEventData(chnID, m_apReadBuf[chnID][bufIndex], bufLen, pOffset/*, routineData*/);
#else
	s32ReadLenTmp = rfs_read(m_aDvrfsRd[chnID], m_apReadBuf[chnID][bufIndex], bufLen, pOffset);
#endif
	
	if((0 == s32ReadLenTmp) || (EFS_EVENT_IS_COVERED == s32ReadLenTmp))
	{
		if (m_abContinuousRead)
		{
#ifdef FIND_FILE_BY_FRAME_TIME
			record_time_t readFileTime;
			RS_U64 u64Time = RecTimeToU64(m_astRecOutPut[chnID].end_time);
			if (m_aReadFileTime[chnID] > u64Time)
			{
				if (m_abSecondBufFull[chnID])
				{
					return FILE_RET_FAILURE;
				}
				else
				{
					u64Time = m_aReadFileTime[chnID] + 1000000;
				}
			}
			else
			{
				u64Time = u64Time + 1000000;
			}
			U64ToRecTime(u64Time, readFileTime);
			ret = FindNextFile(chnID, readFileTime);
#else
			record_time_t readFileTime;
			RS_U64 u64Time = RecTimeToU64(m_astRecOutPut[chnID].end_time);
			if (m_aReadFileTime[chnID] > u64Time)
			{
				//if (m_abSecondBufFull[chnID])
				//{
					//return FILE_RET_FAILURE;
				//}
				//else
				{
					//u64Time = m_aReadFileTime[chnID] + 1000000;
					u64Time = m_aReadFileTime[chnID];
				}
			}
			else
			{
				//u64Time = u64Time + 1000000;
			}
			U64ToRecTime(u64Time, readFileTime);
			ret = FindNextFile(chnID, readFileTime);
			//ret = FindNextFile(chnID);
#endif
			if (RS_SUCCESS == ret)
			{
			#ifdef SUPPORT_VE_VIRTUAL_I
                		s32ReadLenTmp = ReadEventData(chnID, m_apReadBuf[chnID][bufIndex], bufLen, pOffset/*, routineData*/);
			#else
				s32ReadLenTmp = rfs_read(m_aDvrfsRd[chnID], m_apReadBuf[chnID][bufIndex], bufLen, pOffset);
			#endif
				if (0 == s32ReadLenTmp || EFS_EVENT_IS_COVERED == s32ReadLenTmp)
				{
					DEBUG("read file end chn=%d ret=%d\n", chnID, s32ReadLenTmp);
					return FILE_RET_END;
				}
				else if(s32ReadLenTmp < 0) 
				{
					DEBUG("read file failure chn=%d ret=%d\n", chnID, s32ReadLenTmp);
					return FILE_RET_FAILURE;
				}
			}
			else
			{
				DEBUG("read file over chn=%d \n", chnID);
				return FILE_RET_END;
			}
		}
		else
		{
			m_abHaveFile[chnID] = RS_FALSE;
			return FILE_RET_END;
		}
	}
	else if(s32ReadLenTmp < 0) 
	{
		DEBUG("read file fail chn=%d s32ReadLenTmp=%d\n",chnID, s32ReadLenTmp);
		return FILE_RET_FAILURE;
	}

	*pDataLen = s32ReadLenTmp;

	return FILE_RET_SUCCESS;
}

int CFileManage::FSM_IsContinue()
{
	if (m_abContinuousRead == RS_TRUE)
		return 1;
	else
		return 0;
}

int CFileManage::FSM_GetSearchNextDay()
{
	return m_SearchNextDay;
}

void CFileManage::FSM_SetSearchNextDay(int val)
{
	m_SearchNextDay = val;
}

int CFileManage::FSM_SearchNextDay(int dir, RS_BOOL bReadKeyFrame)
{
	int flag = 0;
	RS_S32 ret;
	int i;
	FSM_SEARCH_TYPE_S stSearchType;

	FSM_StopRecSearch(m_fsmFd);
	m_fsmFd = -1;

	if (dir == 1)
		m_aDayTime += (RS_U64)24*60*60*1000000;
	else
		m_aDayTime -= (RS_U64)24*60*60*1000000;
	U64ToDateTime(m_aDayTime, &stSearchType.stStart);
	stSearchType.stEnd = stSearchType.stStart;
	stSearchType.stEnd.hour = 23;
	stSearchType.stEnd.minute = 59;
	stSearchType.stEnd.second = 59;
	stSearchType.u32TimeSearchDst = 1;
	stSearchType.u32RecordType = REC_ALL;
	//SET_BIT_UNINT(stSearchType.channelbit, m_aPlayChn);
	stSearchType.u32ScreenMax = MAX_REC_NUM;
    m_fsmFd = FSM_StartTimeSearch(&stSearchType, RFS_DATA_TYPE_REC);
	if (m_fsmFd >= 0)
	{
		for (i = 0; i < MAX_CHN_NUM; i++)
		{
			if (CHK_BIT(&m_aPlayChn, i))
			{
				CObjectLock objectLock(&m_aCMutLock[i]);
				if (dir == 1)
					RS_TO_FSTIME(stSearchType.stStart, m_aReadStartTime[i]);
				else
					RS_TO_FSTIME(stSearchType.stEnd, m_aReadStartTime[i]);
				ret = FindFileByTime(i);
				if (ret >= 0)
				{
					if(bReadKeyFrame)
					{
						m_abReadByKeyFrame[i] = RS_TRUE;
						m_apReadBuf[i][0] = m_apBufBase[i][0];
					}
					else
					{
						m_abReadByKeyFrame[i] = RS_FALSE;
						m_apWorkBuf[i] = NULL;
						m_aWorkDataLen[i] = 0;
						m_apReadBuf[i][0] = NULL;
						m_apReadBuf[i][1] = NULL;
						m_abFirstRead[i] = RS_TRUE;
						m_abExchangeFile[i] = RS_FALSE;
						m_aFrameNo[i] = 0;
					}
					flag = 1;
				}
			}
		}
		if (flag == 0)
		{
			FSM_StopRecSearch(m_fsmFd);
			m_fsmFd = -1;
		}
	}

	if (m_fsmFd >= 0)
	{
		m_SearchNextDay = 1;
	}
	
	return m_fsmFd;
}

RS_S32 CFileManage::FindFileByTime(RS_S32 chnID)
{
	
	RS_S32 handle;
	record_time_t start_time, end_time;
	record_time_t stSeektime;

	if (m_fsmFd < 0)
		return RS_FAILURE;
	handle = m_astFsManageHandler[m_fsmFd].RfsHandle;
	
	m_abHaveFile[chnID] = RS_FALSE;
	if (m_abContinuousRead)
	{
		if (m_aSeekDirection[chnID] == FILE_SEEK_BACK)
		{
			end_time = m_aReadStartTime[chnID];
			FS_END_TIME_TO_DAY_START(end_time, start_time);
		}
		else
		{
			start_time = m_aReadStartTime[chnID];
			FS_START_TIME_TO_DAY_END(start_time, end_time);
		}

		if (rfs_event_seek(handle, chnID, &start_time, &end_time, m_aSeekDirection[chnID]))
		{
			DEBUG("chn%d event seek err\n", chnID);
			return RS_FAILURE;
		}
		
		if (rfs_get_current_event(handle, chnID, &m_astRecOutPut[chnID]))
		{
			DEBUG("chn%d get current event err\n", chnID);
			return RS_FAILURE;
		}
	}

	if (m_aSeekDirection[chnID] == FILE_SEEK_BACK)
	{
		if (CompareRecordTime(m_aReadStartTime[chnID], m_astRecOutPut[chnID].start_time) < 0)
		{
			if (m_abContinuousRead)
			{
				DEBUG("rfs_event_seek write err\n");
			}
			else
			{
				DEBUG("event end!!!!!\n");
			}
			return RS_FAILURE;
		}
		if (CompareRecordTime(m_aReadStartTime[chnID], m_astRecOutPut[chnID].end_time) > 0)
		{
			rs_memcpy_s(&stSeektime, sizeof(record_time_t), &m_astRecOutPut[chnID].end_time, sizeof(record_time_t));
		}
		else
		{
			rs_memcpy_s(&stSeektime, sizeof(record_time_t), &m_aReadStartTime[chnID], sizeof(record_time_t));
		}
		
#if defined(SUPPORT_VE_VIRTUAL_I)
		if (rfs_tseek(m_aDvrfsRd[chnID], &stSeektime, m_aSeekDirection[chnID], MDEC_SEEK_TIME, &m_astRecOutPut[chnID], true))
#else
		if (rfs_tseek(m_aDvrfsRd[chnID], &stSeektime, m_aSeekDirection[chnID], MDEC_SEEK_TIME, &m_astRecOutPut[chnID]))
#endif
		{
			DEBUG("chn%d tseek err\n", chnID);
			return RS_FAILURE;
		}
	}
	else
	{
		if (CompareRecordTime(m_aReadStartTime[chnID], m_astRecOutPut[chnID].end_time) > 0)
		{
			if (m_abContinuousRead)
			{
				DEBUG("rfs_event_seek write err\n");
			}
			else
			{
				DEBUG("event end!!!!!\n");
			}
			return RS_FAILURE;
		}
		
		if (CompareRecordTime(m_aReadStartTime[chnID], m_astRecOutPut[chnID].start_time) < 0)
		{
			rs_memcpy_s(&stSeektime, sizeof(record_time_t), &m_astRecOutPut[chnID].start_time, sizeof(record_time_t));
		}
		else
		{
			rs_memcpy_s(&stSeektime, sizeof(record_time_t), &m_aReadStartTime[chnID], sizeof(record_time_t));
		}
		
#if defined(SUPPORT_VE_VIRTUAL_I)
        if (rfs_tseek(m_aDvrfsRd[chnID], &stSeektime, m_aSeekDirection[chnID], MDEC_SEEK_TIME, &m_astRecOutPut[chnID], true))
#else
		if (rfs_tseek(m_aDvrfsRd[chnID], &stSeektime, m_aSeekDirection[chnID], MDEC_SEEK_TIME, &m_astRecOutPut[chnID]))
#endif
		{
			DEBUG("chn%d tseek err\n", chnID);
			return RS_FAILURE;
		}
	}

	DEBUG("chnID=%d start time:%d-%d-%d %d:%d:%d\n", chnID, m_astRecOutPut[chnID].start_time.year,
				m_astRecOutPut[chnID].start_time.month, m_astRecOutPut[chnID].start_time.day, m_astRecOutPut[chnID].start_time.hour, \
				m_astRecOutPut[chnID].start_time.minute, m_astRecOutPut[chnID].start_time.second);
	DEBUG("chnID=%d end time:%d-%d-%d %d:%d:%d\n", chnID, m_astRecOutPut[chnID].start_time.year,
				m_astRecOutPut[chnID].end_time.month, m_astRecOutPut[chnID].end_time.day, m_astRecOutPut[chnID].end_time.hour, \
				m_astRecOutPut[chnID].end_time.minute, m_astRecOutPut[chnID].end_time.second);

	m_abHaveFile[chnID] = RS_TRUE;
	return RS_SUCCESS;
}

RS_S32 CFileManage::FindNextFile(RS_S32 chnID, record_time_t &readFileTime)
{
    RS_S32 s32Ret = 0;
    RS_S32 handle;
    output_event_t stRecOutPut;
    record_time_t stSeektime;
    rs_memset_s(&stRecOutPut, sizeof(output_event_t), 0, sizeof(output_event_t));

	if (m_fsmFd < 0)
		return RS_FAILURE;
	handle = m_astFsManageHandler[m_fsmFd].RfsHandle;
	//U64ToRecTime(m_aReadFileTime[chnID], stSeektime);
	DEBUG("***chnID=%d seek time:%d-%d-%d %d:%d:%d\n", chnID, readFileTime.year, \
				readFileTime.month, readFileTime.day, readFileTime.hour, readFileTime.minute, readFileTime.second);
    while ((s32Ret = rfs_get_next_event(handle, chnID, &stRecOutPut)) == 0)
    {
		DEBUG("***chnID=%d start time:%d-%d-%d %d:%d:%d\n", chnID, stRecOutPut.start_time.year,
					stRecOutPut.start_time.month, stRecOutPut.start_time.day, stRecOutPut.start_time.hour, \
					stRecOutPut.start_time.minute, stRecOutPut.start_time.second);
		DEBUG("***chnID=%d end time:%d-%d-%d %d:%d:%d\n", chnID, stRecOutPut.start_time.year,
					stRecOutPut.end_time.month, stRecOutPut.end_time.day, stRecOutPut.end_time.hour, \
					stRecOutPut.end_time.minute, stRecOutPut.end_time.second);
		if (CompareRecordTime(readFileTime, stRecOutPut.end_time) <= 0)
		{
			if (CompareRecordTime(readFileTime, stRecOutPut.start_time) < 0)
			{
				 rs_memcpy_s(&stSeektime, sizeof(record_time_t), &stRecOutPut.start_time, sizeof(record_time_t));
			}
			else
			{
				rs_memcpy_s(&stSeektime, sizeof(record_time_t), &readFileTime, sizeof(record_time_t));
			}
			
			DEBUG("***chnID=%d seek time:%d-%d-%d %d:%d:%d\n", chnID, stSeektime.year, \
						stSeektime.month, stSeektime.day, stSeektime.hour, stSeektime.minute, stSeektime.second);
#if defined(SUPPORT_VE_VIRTUAL_I)
            if ((s32Ret = rfs_tseek(m_aDvrfsRd[chnID], &stSeektime, FILE_SEEK_FRNT, MDEC_SEEK_TIME, &stRecOutPut, true)))
#else
			if ((s32Ret = rfs_tseek(m_aDvrfsRd[chnID], &stSeektime, FILE_SEEK_FRNT, MDEC_SEEK_TIME, &stRecOutPut)))
#endif
			{
				DEBUG("rfs seek err ret=%d\n",s32Ret);
				continue;
			}
			else
				break;
		}
		else
		{
			DEBUG("rfs get next event too small ret=%d\n",s32Ret);
		}
	}
	
    if (s32Ret < 0)
    {
        DEBUG("rfs find next err ret=%d\n",s32Ret);
        m_abHaveFile[chnID] = RS_FALSE;
        return RS_FAILURE;
    }

    m_abExchangeFile[chnID] = RS_TRUE;
    m_abHaveFile[chnID] = RS_TRUE;
    rs_memcpy_s(&m_astRecOutPut[chnID], sizeof(output_event_t), &stRecOutPut, sizeof(output_event_t));
    return RS_SUCCESS;

   /* DEBUG("chnID=%d start time:%d-%d-%d %d:%d:%d\n", chnID, m_astRecOutPut[chnID].start_time.year,
                m_astRecOutPut[chnID].start_time.month, m_astRecOutPut[chnID].start_time.day, m_astRecOutPut[chnID].start_time.hour, \
                m_astRecOutPut[chnID].start_time.minute, m_astRecOutPut[chnID].start_time.second);
    DEBUG("chnID=%d end time:%d-%d-%d %d:%d:%d\n", chnID, m_astRecOutPut[chnID].start_time.year,
                m_astRecOutPut[chnID].end_time.month, m_astRecOutPut[chnID].end_time.day, m_astRecOutPut[chnID].end_time.hour, \
                m_astRecOutPut[chnID].end_time.minute, m_astRecOutPut[chnID].end_time.second);
    DEBUG("chnID=%d seek time:%d-%d-%d %d:%d:%d\n", chnID, stSeektime.year, \
                stSeektime.month, stSeektime.day, stSeektime.hour, stSeektime.minute, stSeektime.second);*/
}

RS_S32 CFileManage::FindPreFile(RS_S32 chnID, record_time_t &readFileTime)
{
	RS_S32 s32Ret = 0;
	RS_S32 handle;
	output_event_t stRecOutPut;
	record_time_t stSeektime;
	rs_memset_s(&stRecOutPut, sizeof(output_event_t), 0, sizeof(output_event_t));

	if (m_fsmFd < 0)
		return RS_FAILURE;
	handle = m_astFsManageHandler[m_fsmFd].RfsHandle;
	DEBUG("***chnID=%d seek time:%d-%d-%d %d:%d:%d\n", chnID, readFileTime.year, \
				readFileTime.month, readFileTime.day, readFileTime.hour, readFileTime.minute, readFileTime.second);
	while ((s32Ret = rfs_get_pre_event(handle, chnID, &stRecOutPut)) == 0)
	{
		DEBUG("***chnID=%d start time:%d-%d-%d %d:%d:%d\n", chnID, stRecOutPut.start_time.year,
					stRecOutPut.start_time.month, stRecOutPut.start_time.day, stRecOutPut.start_time.hour, \
					stRecOutPut.start_time.minute, stRecOutPut.start_time.second);
		DEBUG("***chnID=%d end time:%d-%d-%d %d:%d:%d\n", chnID, stRecOutPut.start_time.year,
					stRecOutPut.end_time.month, stRecOutPut.end_time.day, stRecOutPut.end_time.hour, \
					stRecOutPut.end_time.minute, stRecOutPut.end_time.second);


		if (CompareRecordTime(readFileTime, stRecOutPut.start_time) >= 0)
		{
			if (CompareRecordTime(readFileTime, stRecOutPut.end_time) > 0)
			{
				rs_memcpy_s(&stSeektime, sizeof(record_time_t), &stRecOutPut.end_time, sizeof(record_time_t));
			}
			else
			{
				rs_memcpy_s(&stSeektime, sizeof(record_time_t), &readFileTime, sizeof(record_time_t));
			}

			DEBUG("***chnID=%d seek time:%d-%d-%d %d:%d:%d\n", chnID, stSeektime.year, \
						stSeektime.month, stSeektime.day, stSeektime.hour, stSeektime.minute, stSeektime.second);
			if ((s32Ret = rfs_tseek(m_aDvrfsRd[chnID], &stSeektime, FILE_SEEK_FRNT, MDEC_SEEK_TIME, &stRecOutPut)) < 0)
			{
				DEBUG("rfs seek err ret=%d\n",s32Ret);
				continue;
			}
			else
				break;
		}
		else
		{
			DEBUG("rfs get next event end_time too small ret=%d\n",s32Ret);
		}
	}

	if (s32Ret < 0)
	{
		DEBUG("rfs find next err ret=%d\n",s32Ret);
		m_abHaveFile[chnID] = RS_FALSE;
		return RS_FAILURE;
	}

	m_abExchangeFile[chnID] = RS_TRUE;
	m_abHaveFile[chnID] = RS_TRUE;
	rs_memcpy_s(&m_astRecOutPut[chnID], sizeof(output_event_t), &stRecOutPut, sizeof(output_event_t));
	return RS_SUCCESS;
	/*DEBUG("chnID=%d start time:%d-%d-%d %d:%d:%d\n", chnID, m_astRecOutPut[chnID].start_time.year,\
				m_astRecOutPut[chnID].start_time.month, m_astRecOutPut[chnID].start_time.day, m_astRecOutPut[chnID].start_time.hour,\
				m_astRecOutPut[chnID].start_time.minute, m_astRecOutPut[chnID].start_time.second);
	DEBUG("chnID=%d end time:%d-%d-%d %d:%d:%d\n", chnID, m_astRecOutPut[chnID].start_time.year,
				m_astRecOutPut[chnID].end_time.month, m_astRecOutPut[chnID].end_time.day, m_astRecOutPut[chnID].end_time.hour, \
				m_astRecOutPut[chnID].end_time.minute, m_astRecOutPut[chnID].end_time.second);
	DEBUG("chnID=%d seek time:%d-%d-%d %d:%d:%d\n", chnID, stSeektime.year, \
				stSeektime.month, stSeektime.day, stSeektime.hour, stSeektime.minute, stSeektime.second);*/

}
RS_S32 CFileManage::ExchangeBuf(RS_S32 chnID)
{
	RS_S32 currBufIndex = m_aCurrWorkBufIndex[chnID];
	RS_S32 newBufIndex = (m_aCurrWorkBufIndex[chnID] + 1) % 2;

	if (m_apReadBuf[chnID][newBufIndex] != NULL)
	{
		if (m_abExchangeFile[chnID])
		{
			m_apWorkBuf[chnID] = m_apReadBuf[chnID][newBufIndex] + m_aStartOffset[chnID][newBufIndex];
			m_aWorkDataLen[chnID] = m_aDataLen[chnID][newBufIndex] - m_aStartOffset[chnID][newBufIndex];
			m_abExchangeFile[chnID] = RS_FALSE;
		}
		else
		{
			rs_memcpy_s((m_apReadBuf[chnID][newBufIndex] + m_aStartOffset[chnID][newBufIndex] - m_aWorkDataLen[chnID]), m_aWorkDataLen[chnID], m_apWorkBuf[chnID], m_aWorkDataLen[chnID]);
			m_apWorkBuf[chnID] = m_apReadBuf[chnID][newBufIndex] + m_aStartOffset[chnID][newBufIndex] - m_aWorkDataLen[chnID];
			m_aWorkDataLen[chnID] = m_aWorkDataLen[chnID] + m_aDataLen[chnID][newBufIndex] - m_aStartOffset[chnID][newBufIndex];
		}

		m_apReadBuf[chnID][currBufIndex] = NULL;
		m_aDataLen[chnID][currBufIndex] = 0;
		m_aCurrWorkBufIndex[chnID] = newBufIndex;

		m_abSecondBufFull[chnID] = RS_TRUE;
		return RS_SUCCESS;
	}

	m_abSecondBufFull[chnID] = RS_FALSE;
	return RS_FAILURE;
}
#endif

RS_S32 CFileManage::U64ToRecTime(RS_U64 u64Time, record_time_t &stRecTime)
{
	struct tm trueTime = {0};
	long tmpTvSecc = 0;

	tmpTvSecc = u64Time/1000000;
	gmtime_r(&tmpTvSecc, &trueTime);
	stRecTime.year = trueTime.tm_year - 100; //means  +2000-1970
	stRecTime.month = trueTime.tm_mon + 1;
	stRecTime.day = trueTime.tm_mday;
	stRecTime.hour = trueTime.tm_hour;
	stRecTime.minute = trueTime.tm_min;
	stRecTime.second = trueTime.tm_sec;
	return 0;
}

RS_U64 CFileManage::RecTimeToU64(const record_time_t &stRecTime)
{
	RS_U64 s32Time = 0;
	struct tm tmTime = {0};
	timeval tvTime = {0, 0};
	time_t secTime = 0;
	struct tm ptmpTime = {0};

	tmTime.tm_year = stRecTime.year + 100;
	tmTime.tm_mon = stRecTime.month -1;
	tmTime.tm_mday = stRecTime.day;
	tmTime.tm_hour = stRecTime.hour;
	tmTime.tm_min = stRecTime.minute;
	tmTime.tm_sec = stRecTime.second;

	tvTime.tv_sec = mktime(&tmTime);

	
	gmtime_r(&tvTime.tv_sec, &ptmpTime);
	secTime = mktime(&ptmpTime);
	s32Time  = ((RS_U64)(tvTime.tv_sec - (secTime - tvTime.tv_sec)) * 1000000) + (RS_U64)tvTime.tv_usec;

	return s32Time;
}


RS_S32 CFileManage::FSM_StartEventSearchByEndTimeNum(FSM_SEARCH_TYPE_S *pstSearchType,s32_t eventnum)
{
	RS_S32 fd, handle;
	MainThread* pMainThread = MainThread::Instance();
#if defined(SUPPORT_VE_VIRTUAL_I)
	fs_rec_input_t fs_rec_input;
	rec_output_event_t output_event;
#else
	rec_input_t rec_input = {0};
	rec_output_event_t output_event;
#endif

	 
	if (NULL == pstSearchType)
	{
		DEBUG("Search type pointer is invalid!\n");
		return RS_FAILURE;
	}

	 
	if(FSM_CheckSearchType(pstSearchType))
		return RS_FAILURE;

	 
	for(fd = 0; fd < MAX_FSMANAGE_HANDLER_NUM; fd++)
	{
		if(RS_FALSE == m_astFsManageHandler[fd].bInitialized)
		{
			break;
		}
	}

	if(MAX_FSMANAGE_HANDLER_NUM == fd)
	{
		DEBUG("NO Fsmanage node available!\n");
		return RS_FAILURE;
	}

#if defined(SUPPORT_VE_VIRTUAL_I)
	 fs_rec_input.input.data_type = RFS_DATA_TYPE_REC;
	 fs_rec_input.input.search_type = RFS_FIND_BY_EVENT;  
	 fs_rec_input.input.record_type = pstSearchType->u32RecordType ;
	 fs_rec_input.input.reserved[0] = 4;
	 
	 TimeTypeSwitch(&pstSearchType->stStart, &fs_rec_input.input.start_time);
	 TimeTypeSwitch(&pstSearchType->stEnd, &fs_rec_input.input.end_time);
	 
	 if(fs_rec_input.input.end_time.year == 0)
	 {
		 fs_rec_input.input.end_time.datetime = 0;
	 }
	 handle = rfs_find_start(&fs_rec_input.input, &output_event,eventnum);
#else
	rec_input.data_type = RFS_DATA_TYPE_REC;
	rec_input.search_type = RFS_FIND_BY_EVENT;
	rec_input.record_type = pstSearchType->u32RecordType ;
	#if !defined(RFS_INTEGRATED_RECTYPE)
	rec_input.record_and_type = 0;
	#endif
	rec_input.chncount = MAX_CHN_NUM;
	//rec_input.chnbitaddr = (char *)pstSearchType->channelbit;
	TimeTypeSwitch(&pstSearchType->stStart, &rec_input.start_time);
	TimeTypeSwitch(&pstSearchType->stEnd, &rec_input.end_time);
	handle = rfs_find_start(&rec_input, &output_event);
#endif
	if(handle < 0)
	{
		DEBUG("rfs find event start err\n");
		return -1;
	}
	DEBUG("output_event.event_nums = %d",output_event.event_nums);
	
	 
	rs_memcpy_s(&m_astFsManageHandler[fd].stSearchType, sizeof(FSM_SEARCH_TYPE_S), pstSearchType, sizeof(FSM_SEARCH_TYPE_S));
	m_astFsManageHandler[fd].RfsHandle = handle;
	m_astFsManageHandler[fd].bInitialized = RS_TRUE;
	m_astFsManageHandler[fd].s32AllRecNum = output_event.event_nums;
	m_astFsManageHandler[fd].pstAllRecSect = output_event.buf;

	if(pIpcJParmManage().getFuncSwitch()->LogEnable)
	{
		IpcLog_t stLog{};
		stLog.MainType = LOG_RECORD;
		stLog.SubType = REC_SEARCH;
		stLog.Operation = RECORD_SEARCH;
		Log::Instance()->WriteLog(stLog);
	}
	
	return fd;
}


