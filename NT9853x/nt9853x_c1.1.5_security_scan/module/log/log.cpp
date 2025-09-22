/********************************************************
  File name: log.cpp
  Author:wz gx
  Date: 2015/03/10
  Description: ÈÕÖ¾
********************************************************/
#include "log.h"
#include "json_param_manage.h"
#include "systimemanage.h"

Log* Log::m_pInstance = NULL;
Log *Log::Instance()
{
    if(!m_pInstance)
    {
        FuncSetPriv pFunc;
        m_pInstance = new Log(pFunc);
    }

    return m_pInstance;
}

Log::Log(FuncSetPriv pFunc)
{
	m_pLogManage = new LogManage;

	if(RS_FALSE == m_pLogManage->InitLogManage(pFunc))
	{
		DEBUG("InitLogManage failed ...");
		exit(0);
	}

	m_lastWriteTime = 0;
}

Log::~Log()
{

}

RS_VOID Log::WriteLogTime(LogTimeVal_t& logTime, const DateTime_t& curTime)
{
	logTime.year = curTime.year;
	logTime.month = curTime.month;
	logTime.day = curTime.day;
	logTime.hour = curTime.hour;
	logTime.minute = curTime.minute;
	logTime.second = curTime.second;
}

RS_VOID Log::WriteLog(IpcLog_t& log)
{
	DEBUG("MainType<%d>, SubType<%d> ...", log.MainType, log.SubType);
	
    DateTime_t stCurDateTime = SysTimeManage::GetSysTime();

	WriteLogTime(log.time.time, stCurDateTime);
	if(log.MainType == LOG_SYSTEM)
	{
		WriteLogTime(log.LogInfo.SystemLog.TimeSrc, stCurDateTime);
		WriteLogTime(log.LogInfo.SystemLog.TimeDst, stCurDateTime);
	}
	else if(log.MainType == LOG_RECORD)
	{
		WriteLogTime(log.LogInfo.RecordLog.StartTime, stCurDateTime);
	}
	log.Level = PRIORITY_LEVEL_HIGH;

#ifdef _SDK_SC327DE_128M_	
	if(log.MainType == LOG_SYSTEM)
#else
	if(log.MainType == LOG_SYSTEM && (log.SubType == SYS_REBOOT || log.SubType == SYS_SHUTDOWN || log.SubType == SYS_UPGRADE))
#endif		
	{
		m_pLogManage->WriteLog(&log, RS_TRUE);
	}
	else
	{
		m_pLogManage->WriteLog(&log);
	}

	m_lastWriteTime = time(0);
}

RS_S32 Log::SearchLog(LogSearchPara_t *pParam)
{
	DEBUG("search input: maintype:%d, subType:%d,  start:%04d-%02d-%02d %02d:%02d:%02d val:0x%llx  end:%04d-%02d-%02d %02d:%02d:%02d,  val:0x%llx" , \
		                 pParam->Input.MainType,pParam->Input.SubType,\
		                 pParam->Input.Start.time.year, pParam->Input.Start.time.month,pParam->Input.Start.time.day, pParam->Input.Start.time.hour, pParam->Input.Start.time.minute,pParam->Input.Start.time.second,pParam->Input.Start.timeVal,\
		                 pParam->Input.End.time.year,   pParam->Input.End.time.month, pParam->Input.End.time.day,    pParam->Input.End.time.hour,  pParam->Input.End.time.minute, pParam->Input.End.time.second,   pParam->Input.End.timeVal);

	if((pParam->Input.MainType == LOG_SYSTEM   && pParam->Input.SubType == SYS_ALL) ||\
		(pParam->Input.MainType == LOG_NETWORK && pParam->Input.SubType == NET_ALL) ||\
		(pParam->Input.MainType == LOG_CONFIG  && pParam->Input.SubType == CFG_ALL) ||\
		(pParam->Input.MainType == LOG_ALARM   && pParam->Input.SubType == ALARM_ALL) ||\
		(pParam->Input.MainType == LOG_USER_LOCAL    && pParam->Input.SubType == USER_ALL) ||\
		(pParam->Input.MainType == LOG_RECORD  && pParam->Input.SubType == RECORD_ALL) ||\
		(pParam->Input.MainType == LOG_STORAGE && pParam->Input.SubType == STOR_ALL))
	{
		pParam->Input.SubType = 0xffff;
	}

	m_pLogManage->SearchLog(pParam);
	if(0 == pParam->Result)
	{
		DEBUG("search success!");
	}
	else 
	{
		DEBUG("search failed!");
		return -1;
	}
	DEBUG("**** total num:%d ****", pParam->Output.TotalNum);

	return 0;
}

RS_BOOL Log::ClearLog()
{
	DEBUG("OK");
	return m_pLogManage->ClearLog();
}

RS_S32 Log::ReleaseLog(RS_S8 *pParam)
{
	LogSearchOutput_t* pOut = (LogSearchOutput_t*)pParam;
	if(pOut->pLog)
	{
		free(pOut->pLog);
        pOut->pLog = NULL;
	}
	return 0;
}

RS_VOID Log::ProcessLogCacheTimeOut()
{
	time_t stCurr = time(0);
	if(stCurr - m_lastWriteTime > LOG_CACHE_TIME_OUT)
	{
		m_lastWriteTime = time(0);
		m_pLogManage->WriteLog(NULL, RS_TRUE);
		DEBUG("## log cache time out! system will sync log cache to flash ##");
	}
}
std::string Getcodetype(RS_U8 result)
{
    switch(result)
    {
        case 0:
            return "Success";
        case 1:
            return "Invalid_Rollback";
        case 2:
            return "Invalid_Param";
        case 3:
            return "Parse_Head_Error";
        case 4:
            return "Onvif_Param_Error";
        case 5:
            return "Unknown_Fail";
        default:
            return "Unknown_Fail";
    }
}

RS_VOID Log::LogStructToJson(AutoReply& rep, LogSearchPara_t& logSearchParam, RS_S32 req_pos, RS_S32 req_num, RS_BOOL ifPaging, RS_BOOL ifFirstReq)
{
    ApiArrayNode ndLog("log", 0, MAX_LOG_NUM);
    ApiObjectNode ndLogItem("");
    ApiArrayNode ndLogData("logData", 0, MAX_LOG_NUM);

    ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
    mini_http::initChannelNode(ndChannel, 0, MAX_CHN_NUM);
    ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);
    
    ApiRangeNode<string> ndStartDate("start_date", 0, 16);
    ApiRangeNode<string> ndEndDate("end_date", 0, 16);
    ApiRangeNode<string> ndStartHour("start_time", 0, 16);
    ApiRangeNode<string> ndEndHour("end_time", 0, 16);

    ApiRangeNode<string> ndUser("user", 0, 16);
    ApiRangeNode<string> ndIp("ip", 0, 16);
    ApiRangeNode<string> nddstSTime("time_src", 0, 20);
    ApiRangeNode<string> nddstETime("time_dst", 0, 20);
    ApiRangeNode<string> ndipcIp("ipc_ip", 0, 40);
    ApiRangeNode<string> nddstUser("dst_user", 0, 16);
    ApiRangeNode<string> ndmodel("model", 0, 40);
    ApiRangeNode<string> ndserialno("serial_no", 0, 20);
    ApiRangeNode<string> nduserId("user_id", -65535, 65535);
    ApiRangeNode<string> nddstUserId("dest_userid", -65535, 65535);
    ApiRangeNode<string> ndhddId("hddid", -65535, 65535);
    ApiRangeNode<string> ndLogInfoType("log_info_type", 0, 32);
	ApiRangeNode<unsigned int> ndCurWriteCnt("cur_write_cnt", 0, 0xFFFFFFFF);
	ApiRangeNode<unsigned int> ndTotalWriteCnt("total_write_cnt", 0, 0xFFFFFFFF);
	
    ApiFixedNode<string, 9> ndMainType("main_type");
    ndMainType.AddValue("System",LOG_SYSTEM);
    ndMainType.AddValue("Operate",LOG_CONFIG);
    ndMainType.AddValue("Alarm",LOG_ALARM);
    ndMainType.AddValue("Account",LOG_USER_LOCAL);
    ndMainType.AddValue("Record",LOG_RECORD);
    ndMainType.AddValue("Storage",LOG_STORAGE);
    ndMainType.AddValue("Network",LOG_NETWORK);
	ndMainType.AddValue("Internal", LOG_INTERNAL);
    ndMainType.AddValue("All",LOG_ALL);

    ApiFixedNode<string, RE_OP_MAX> ndResultCode("result_code");
    httpoptlog::FillOpResult2ApiNode(ndResultCode);

    ApiFixedNode<string, 32> ndSubType("sub_type");
    ApiObjectNode ndSubTypeItem("");

    ApiFixedNode<string, 10> ndCodetype("code_type",list_of("StartPart_A")("StartPart_B")("CorrectPart_A")("CorrectPart_B")("Success")\
                                                            ("Invalid_Rollback")("Invalid_Param_Error")("Parse_Head_Error")("Onvif_Param_Error")\
                                                            ("Unknown_Fail"), false, 0);

    ApiFixedNode<string, 9> ndSystemSubType("sub_type", list_of("SystemStartup")("Reboot")("SystemMaintain")("Update")("ChangeTime")("Ntp")("CorrectPartCrc")("All"),\
                                                        list_of(SYS_STARTUP)(SYS_REBOOT)(SYS_MAINTAIN)(SYS_UPGRADE)(SYS_TIME_MODIFY)(SYS_NTP)(SYS_CORRECT_PART_CRC)(SYS_ALL));
    ApiFixedNode<string, CFG_MAX> ndConfigurationSubType("sub_type");
    httpoptlog::FillUserOpt2ApiNode(ndConfigurationSubType);

    /*
    *   all alarm sub type is:
    *   ("MotionStart")("MotionEnd")("IoAlarmStart")("IoAlarmEnd")("VideoLoss")
    *   ("OdStart")("OdEnd")("PidStart")("PidEnd")("LcdStart")
    *   ("LcdEnd")("SodStart")("SodEnd")("PdStart")("PdEnd")
    *   ("FdStart")("FdEnd")("CcStart")("CcEnd")("PirStart")
    *   ("PirEnd")("ShellBroken")("SdStart")("SdEnd")("All")
    */
    ApiFixedNode<string, 49> ndAlarmSubType("sub_type");
    mini_http::InitAlarmSubType(ndAlarmSubType);
    
    ApiFixedNode<string, 8> ndAccountSubType("sub_type", list_of("Login")("Logout")("Lock")("ModifyUser")("All"), \
                                                        list_of(USER_LOGIN)(USER_LOGOUT)(USER_LOCK)(USER_MODIFY)(USER_ALL));        
    ApiFixedNode<string, 10> ndRecordSubType("sub_type", list_of("RecordSearch")("Playback")("RecordBackup")("All"), \
                                                        list_of(REC_SEARCH)(REC_PLAYBACK)(REC_BACKUP)(RECORD_ALL));
    ApiFixedNode<string, 7> ndStorageSubType("sub_type", list_of("FormatHDD")("NoSpaceOnDisk")("DiskError")("All"),\
                                                        list_of(STOR_FORMAT)(STOR_NOSPACE)(STOR_ERR)(STOR_ALL));
    ApiFixedNode<string, 5> ndNetworkSubType("sub_type", list_of("NetworkDown")("NetworkConnect")("NetworkError")("NetworkChangeMode")("All"),\
                                                        list_of(NET_DOWN)(NET_UP)(NET_ERROR)(NET_CHANGEMODE)(NET_ALL));
	ApiFixedNode<string, 3> ndInternalSubType("sub_type", list_of("FlashWriteAbnormal")("FlashWriteOverCnt")("All"),
                                                 list_of(ILT_FLASH_WRITE_ABNORMAL)(ILT_FLASH_WRITE_OVER_CNT)(ILT_ALL));
	ApiFixedNode<string, 1> ndAllSubType("sub_type", list_of("All"), false, 0);

    ApiRangeNode<int> ndMinYear("minYear", 1752, 7999);
    ApiRangeNode<int> ndMaxYear("maxYear", 1752, 7999);

    ApiRangeNode<string> ndDateFormat("format", 0, 10);
    ApiRangeNode<string> ndTimeFormat("format", 0, 10);
    ApiNode<bool> ndRecord("record");
    ApiNode<bool> ndUnfinished("unfinished");
    ApiNode<bool> ndOvermax("over_max");
    ApiNode<int> ndMaxnum("max_num");
    
    ApiRangeNode<int> ndSearchLogPos("search_log_pos", 0, 16000);
    ApiRangeNode<int> ndSearchLogNum("search_log_num", 0, 1000);
    ApiObjectNode ndNextRequest("next_request");

    string Transfer;
    int nValue = 0;
    int SubTypetmp = false;

    hl::json::Value objectArray(hl::json::kArrayType);
    if(ifPaging && ifFirstReq)
    {
        hl::json::Value obj(hl::json::kObjectType);
		
		Transfer = "start date";rep.AddMember(ndStartDate, Transfer, &obj);Transfer.clear();
		Transfer = "start time";rep.AddMember(ndStartHour, Transfer, &obj);Transfer.clear();
		
        ApiRangeNode<string> ndpMainType("main_type", 0, 16);
        Transfer = "main type";rep.AddMember(ndpMainType, Transfer, &obj);Transfer.clear();
        ApiRangeNode<string> ndpSubType("sub_type", 0, 16);
        Transfer = "sub type";rep.AddMember(ndpSubType, Transfer, &obj);Transfer.clear();
        ApiRangeNode<string> ndpResultCode("result_code", 0, 16);
        Transfer = "result code";rep.AddMember(ndpResultCode, Transfer, &obj); Transfer.clear();
        ApiRangeNode<string> ndpRecord("record", 0, 16);
        Transfer = "record";rep.AddMember(ndpRecord, Transfer, &obj);Transfer.clear();
        Transfer = "user";rep.AddMember(ndUser, Transfer, &obj);Transfer.clear();
        Transfer = "ip";rep.AddMember(ndIp, Transfer, &obj);Transfer.clear();
        Transfer = "log info type";rep.AddMember(ndLogInfoType, Transfer, &obj);Transfer.clear();
        Transfer = "dst user";rep.AddMember(nddstUser, Transfer, &obj);Transfer.clear();
        Transfer = "user id";rep.AddMember(nduserId, Transfer, &obj);Transfer.clear();
        Transfer = "hddid";rep.AddMember(ndhddId, Transfer, &obj);Transfer.clear();
        rep.AddMember(ndLogItem, obj, &objectArray);
    }

    int total_num = logSearchParam.Output.TotalNum;
    for (int i = 0; i < total_num; i++)
    {
        hl::json::Value obj(hl::json::kObjectType);
        IpcLog_t *plogItem = NULL;
        bool bret_int = false, bret_str = false;
        std::string strSubType;
        plogItem = logSearchParam.Output.pLog+i;
        SubTypetmp = false;  

#define GetMemberVal(Node) \
            do{ \
            bret_int = rep.FindMember((Node), nValue); \
            bret_str = rep.FindMember((Node), strSubType); \
            /*
            DEBUG("[%s] nValue: [%s][%d], strSubType:[%s][%s]", (Node).ObjName().c_str(), \
                    bret_int?"true":"false", nValue, \
                    bret_str?"true":"false", strSubType.c_str()); */\
            }while(0);

        switch (plogItem->MainType)
        {
#define AddItemToJson(Node, tItem) \
                do{ \
                    if(strlen(tItem)>0) \
                    { \
                        Transfer = tItem; \
                        rep.AddMember(Node, Transfer, &obj); \
                    } \
                }while(0);

            case LOG_SYSTEM:
            {                           
                GetMemberVal(ndSystemSubType);
                if(bret_int && bret_str || ifPaging)
                {
                    string codetypeValue;
                    if(nValue == plogItem->SubType || "All" == strSubType || ifPaging)
                    {
                        if(plogItem->SubType == 0)
                        {
                            codetypeValue = (plogItem->LogInfo.SystemLog.ImagePart == 0) ? "StartPart_A" : "StartPart_B";
                            rep.AddMember(ndCodetype, codetypeValue, &obj);
                        }
                        else if(plogItem->SubType == 10)
                        {
                            codetypeValue = (plogItem->LogInfo.SystemLog.ImagePart == 0) ? "CorrectPart_A" : "CorrectPart_B";
                            rep.AddMember(ndCodetype, codetypeValue, &obj);
                        }
                        else if(plogItem->SubType == 4)
                        {
                            // int resultecode;
                            // resultecode = (plogItem->LogInfo.Upgradelog.UpgradeState == 0) ? RE_UPDATE_FAILED : RE_OPERATE_SUCCESS;
                            // rep.AddMember(ndResultCode, resultecode, &obj);
                            codetypeValue = Getcodetype(plogItem->LogInfo.Upgradelog.UpgradeState);
                            printf("\e[30;42m $$ <%s>(%d)\e[0m: --TTTian--  codetypeValue[%s]\r\n", __func__, __LINE__,codetypeValue.c_str());
                            rep.AddMember(ndCodetype, codetypeValue, &obj);
                        }
                        else if(plogItem->SubType == 1)
                        {
                            char client_type[MAX_NAME_LEN];
    						RS_S32 SysLogInfo = (RS_S32)plogItem->LogInfo.SystemLog.LogInfoType;
    						GetLogInfoType(SysLogInfo, client_type, LOG_SYSTEM);
    						if(strcmp("NULL", client_type))
    						{
    							AddItemToJson(ndLogInfoType, client_type);
    						}
                        }
                        SubTypetmp = true;
                        rep.AddMember(ndSystemSubType, plogItem->SubType, &obj);
                    }
                }
                break;
            }
            case LOG_CONFIG:
            {
                GetMemberVal(ndConfigurationSubType);
                if(bret_int && bret_str || ifPaging)
                {
                    if(nValue == plogItem->SubType || "All" == strSubType || ifPaging)
                    {
                        SubTypetmp = true;
                        rep.AddMember(ndConfigurationSubType, plogItem->SubType, &obj);
                        char client_type[MAX_NAME_LEN];
                        GetLogInfoType(plogItem->LogInfo.ConfigLog.LogInfoType, client_type, LOG_CONFIG);
                        if(strcmp("NULL", client_type))
                        {
                            AddItemToJson(ndLogInfoType, client_type);
                        }
                        rep.AddMember(ndResultCode, plogItem->LogInfo.ConfigLog.result, &obj);                              
                        AddItemToJson(ndUser, plogItem->LogInfo.ConfigLog.UserName);
                        if(strlen(plogItem->LogInfo.ConfigLog.UserName)>0)
                        {
                            rep.AddMember(nduserId, plogItem->LogInfo.ConfigLog.userID, &obj);
                        }
                        AddItemToJson(ndIp, plogItem->LogInfo.ConfigLog.IPaddr);
                    }
                }
                break;
            }
            case LOG_ALARM:
            {
                GetMemberVal(ndAlarmSubType);
                if(bret_int && bret_str || ifPaging)
                {
                    if(nValue == plogItem->SubType || "All" == strSubType || ifPaging)
                    {
                        SubTypetmp = true;
                        rep.AddMember(ndAlarmSubType, plogItem->SubType, &obj);
                        for(int s32Chn = 0; s32Chn < MAX_CHN_NUM; s32Chn++)
                        {
                            if(CHK_BIT_UNINT(&plogItem->LogInfo.AlarmLog.ChnID, s32Chn))
                            {
                                rep.AddMember(ndChannel, s32Chn, &obj);
                                break;
                            }
                        }
                        rep.AddMember(ndRecord, plogItem->LogInfo.AlarmLog.Record, &obj);    
                    }
                }
                break;
            }
            case LOG_USER_LOCAL:
            {
                GetMemberVal(ndAccountSubType);
                if(bret_int && bret_str || ifPaging)
                {
                    if(nValue == plogItem->SubType || "All" == strSubType || ifPaging)
                    {
                        SubTypetmp = true;
                        rep.AddMember(ndAccountSubType, plogItem->SubType, &obj);
                        rep.AddMember(ndResultCode, plogItem->LogInfo.UserLog.result, &obj);                                
                        AddItemToJson(ndUser, plogItem->LogInfo.UserLog.UserName);
                        if(strlen(plogItem->LogInfo.UserLog.UserName)>0)
                        {
                            rep.AddMember(nduserId, plogItem->LogInfo.UserLog.userID, &obj);
                        }
                        AddItemToJson(ndIp, plogItem->LogInfo.UserLog.IPaddr);
                        AddItemToJson(nddstUser, plogItem->LogInfo.UserLog.DstUser);
                    }

                }
                break;
            }
            case LOG_RECORD:
            {
                GetMemberVal(ndRecordSubType);
                if(bret_int && bret_str || ifPaging)
                {
                    if(nValue == plogItem->SubType || "All" == strSubType || ifPaging)
                    {
                        SubTypetmp = true;
                        rep.AddMember(ndRecordSubType, plogItem->SubType, &obj);
                    }
                }       
                break;
            }
            case LOG_STORAGE:
            {   
                GetMemberVal(ndStorageSubType);
                if(bret_int && bret_str || ifPaging)
                {
                    if(nValue == plogItem->SubType || "All" == strSubType || ifPaging)
                    {
                        SubTypetmp = true;
                        char LogInfo[32] = { 0 };
                        rep.AddMember(ndStorageSubType, plogItem->SubType, &obj);                           
                        rs_sprintf_s(LogInfo, sizeof(LogInfo), "NO.%d", plogItem->LogInfo.StorageLog.HddID+1);
                        Transfer = LogInfo;
                        rep.AddMember(ndhddId, Transfer, &obj); 
                        AddItemToJson(ndUser, plogItem->LogInfo.StorageLog.UserName);
                        AddItemToJson(ndIp, plogItem->LogInfo.StorageLog.IPaddr);        
                    }
                }
                break;
            }
            case LOG_NETWORK:
            {
                GetMemberVal(ndNetworkSubType);
                if(bret_int && bret_str || ifPaging)
                {
                    if(nValue == plogItem->SubType || "All" == strSubType || ifPaging)
                    {
                        SubTypetmp = true;    
                        rep.AddMember(ndNetworkSubType, plogItem->SubType, &obj);        
                    }
                }
                break;
            }
			case LOG_INTERNAL:
            {
                GetMemberVal(ndInternalSubType);
                if(bret_int && bret_str || ifPaging)
                {
                    if(nValue == plogItem->SubType || "All" == strSubType || ifPaging)
                    {
                        SubTypetmp = true;
                        rep.AddMember(ndInternalSubType, plogItem->SubType, &obj);
						if(plogItem->SubType == ILT_FLASH_WRITE_ABNORMAL)
						{
							rep.AddMember(ndCurWriteCnt, plogItem->LogInfo.InternalLog.FlashWriteFreqLog.CurWriteCnt, &obj);
						}
						rep.AddMember(ndTotalWriteCnt, plogItem->LogInfo.InternalLog.FlashWriteFreqLog.TotalWriteCnt, &obj);
                    }
                }
                break;
            }
            default:
            {
                DEBUG("\e[1;33m <%s>(%d) case default:MainType=%d \e[0m\n", 
                        __func__, __LINE__, plogItem->MainType);
                SubTypetmp = false;
                continue;
            }
        }
        if(SubTypetmp == true) 
        {
            rep.AddMember(ndMainType, plogItem->MainType, &obj);
                    
            if (dateToString(Transfer, plogItem->time.time.year-2000, plogItem->time.time.month, 
                plogItem->time.time.day, 0))
            {
                rep.AddMember(ndStartDate, Transfer, &obj);
            }

            if (timeToString(Transfer, plogItem->time.time.hour, plogItem->time.time.minute, 
                plogItem->time.time.second))
            {
                rep.AddMember(ndStartHour, Transfer, &obj);
            }
                
            rep.AddMember(ndLogItem, obj, &objectArray);
        }
    }
    if(ifPaging)
    {
        if(total_num >= MAX_LOG_NUM)
        {    
            hl::json::Value Reqobj(hl::json::kObjectType);
            rep.AddMember(ndSearchLogPos, req_pos, &Reqobj);
            rep.AddMember(ndSearchLogNum, req_num, &Reqobj);
            rep.AddMember(ndNextRequest, Reqobj);		
        }
        rep.AddMember(ndLogData, objectArray);
    }
    else
    {
        rep.AddMember(ndLog, objectArray);
    }
}

RS_BOOL Log::GetAllSearchLog()
{
    return m_pLogManage->GetAllSearchLog();
}


RS_BOOL Log::ExportSearchLog(RS_VOID* pCondition, RS_S32* req_pos, RS_S32* req_num)
{
    return m_pLogManage->ExportSearchLog(pCondition, req_pos, req_num);
}

RS_VOID Log::SetLogInfoType(RS_S32& LogInfoType, char* client_type)
{ 
    rs_memset_s(&LogInfoType, sizeof(LogInfoType), 0, sizeof(LogInfoType));
   
    if(0 == strcmp("PID", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_PID;
        DEBUG("LogInfoType : PID");
    }
    else if(0 == strcmp("LCD", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_LCD;
        DEBUG("LogInfoType : LCD");
    }
    else if(0 == strcmp("SOD", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_SOD;
        DEBUG("LogInfoType : SOD");
    }
    else if(0 == strcmp("PD", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_PD;
        DEBUG("LogInfoType : PD");
    }
    else if(0 == strcmp("MULTITYPE", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_MULTITYPE;
        DEBUG("LogInfoType : MULTITYPE");
    }
    else if(0 == strcmp("FD", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_FD;
        DEBUG("LogInfoType : FD");
    }
    else if(0 == strcmp("CC", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_CC;
        DEBUG("LogInfoType : CC");
    }
    else if(0 == strcmp("HM", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_HM;
        DEBUG("LogInfoType : HM");
    }
    else if(0 == strcmp("CD", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_CD;
        DEBUG("LogInfoType : CD");
    }
    else if(0 == strcmp("QD", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_QD;
        DEBUG("LogInfoType : QD");
    }
    else if(0 == strcmp("LPD", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_LPD;
        DEBUG("LogInfoType : LPD");
    }
    else if(0 == strcmp("RSD", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_RSD;
        DEBUG("LogInfoType : RSD");
    }
    else if(0 == strcmp("WhiteLight", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_WhiteLight;
        DEBUG("LogInfoType : WhiteLight");
    }
    else if(0 == strcmp("Siren", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_Siren;
        DEBUG("LogInfoType : Siren");
    }
    else if(0 == strcmp("RedBlueLight", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_RedBlueLight;
        DEBUG("LogInfoType : RedBlueLight");
    }  
    else if(0 == strcmp("SNMP", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_SNMP;
        DEBUG("LogInfoType : SNMP");
    }
    else if(0 == strcmp("PPPOE", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_PPPOE;
        DEBUG("LogInfoType : PPPOE");
    }
    else if(0 == strcmp("Intrusion", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_INSTRUSION;
        DEBUG("LogInfoType : Intrusion");
    }  
    else if(0 == strcmp("RegionEntrance", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_REGIONENTRANCE;
        DEBUG("LogInfoType : RegionEntrance");
    }
    else if(0 == strcmp("RegionExiting", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_REGIONEXITING;
        DEBUG("LogInfoType : RegionExiting");
    }
    else if(0 == strcmp("RTMP", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_RTMP;
        DEBUG("LogInfoType : RTMP");
    }
    else if(0 == strcmp("GB/T28181", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_GB28181;
        DEBUG("LogInfoType : GB/T28181");
    }
    else if(0 == strcmp("IEEE802.1X", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_IEEE802_1X;
        DEBUG("LogInfoType : IEEE802.1X");
    }
    else if(0 == strcmp("Online Upgrade Save", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_Upgrade_Save;
        DEBUG("LogInfoType : Online Upgrade Save");
    }
    else if(0 == strcmp("Online Upgrade Detect", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_Upgrade_Detect;
        DEBUG("LogInfoType : Online Upgrade Detect");
    }
    else if(0 == strcmp("Developer Mode Save", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_Developer_Save;
        DEBUG("LogInfoType : Developer Mode Save");
    }
    else if(0 == strcmp("Developer Mode ExportDebuginfo", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_Developer_Export_Debuginfo;
        DEBUG("LogInfoType : Developer Mode ExportDebuginfo");
    }
    else if(0 == strcmp("Developer Mode ExportSearchlog", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_Developer_Export_Searchlog;
        DEBUG( "LogInfoType : Developer Mode ExportSearchlog");
    }
	else if(0 == strcmp("Video Tampering", client_type))
	{
        LogInfoType = E_LOGINFO_TYPE_VT;
		DEBUG( "LogInfoType : Video Tampering");
	}
	else if(0 == strcmp("AISchdule", client_type))
	{
        LogInfoType = E_LOGINFO_TYPE_AISCHDULE;
		DEBUG( "LogInfoType : AISchdule");
	}
	else if(0 == strcmp("Face Features", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_Face_Features;
 	    DEBUG( "LogInfoType : Face Features");
    }
	else if(0 == strcmp("Auto Reboot Save", client_type))
	{
        LogInfoType = E_LOGINFO_TYPE_AutoReboot;
		DEBUG( "LogInfoType : Auto Reboot Save");
	}
    else if(0 == strcmp("Capture Param", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_CaptureParam;
        DEBUG( "LogInfoType : Capture Param");
    }
    else if(0 == strcmp("Capture Schedule", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_CaptureSchedule;
        DEBUG( "LogInfoType : Capture Schedule");
    }
    else if(0 == strcmp("Alarm Input", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_AlarmInput;
        DEBUG( "LogInfoType : Alarm Input");
    }
    else if(0 == strcmp("Alarm Output", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_AlarmOutput;
        DEBUG( "LogInfoType : Alarm Output");
    }
    else if(0 == strcmp("Motion Detection", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_MD;
        DEBUG( "LogInfoType : Motion Detection");
    }
    else if(0 == strcmp("Cloud Service Save", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_CloudService_Save;
        DEBUG( "LogInfoType : Motion Detection");
    }
    else if(0 == strcmp("Cloud Service Unbind", client_type))
    {
        LogInfoType = E_LOGINFO_TYPE_CloudService_Unbind;
        DEBUG( "LogInfoType : Motion Detection");
    }
    else
    {
        DEBUG("LogInfoType : NULL");
    }
}

RS_VOID Log::GetLogInfoType(RS_S32& LogInfoType, char* client_type, LogMainType_E logMainType)
{
  
    rs_memset_s(client_type, MAX_NAME_LEN, 0, MAX_NAME_LEN);

	switch (logMainType)
	{
		case LOG_CONFIG :
		{
			if(LogInfoType == E_LOGINFO_TYPE_PID)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "PID", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_LCD)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "LCD", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_SOD)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "SOD", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_PD)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "PD", MAX_NAME_LEN);
		    }
            else if(LogInfoType == E_LOGINFO_TYPE_MULTITYPE)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "MULTITYPE", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_FD)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "FD", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_CC)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "CC", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_HM)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "HM", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_CD)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "CD", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_QD)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "QD", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_LPD)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "LPD", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_RSD)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "RSD", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_WhiteLight)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "WhiteLight", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_Siren)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "Siren", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_RedBlueLight)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "RedBlueLight", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_SNMP)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "SNMP", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_PPPOE)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "PPPOE", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_INSTRUSION)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "Intrusion", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_REGIONENTRANCE)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "RegionEntrance", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_REGIONEXITING)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "RegionExiting", MAX_NAME_LEN);
		    }
		     else if(LogInfoType == E_LOGINFO_TYPE_RTMP)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "RTMP", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_GB28181)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "GB/T28181", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_IEEE802_1X)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "IEEE802.1X", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_Upgrade_Save)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "Online Upgrade Save", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_Upgrade_Detect)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "Online Upgrade Detect", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_Developer_Save)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "Developer Mode Save", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_Developer_Export_Debuginfo)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "Developer Mode ExportDebuginfo", MAX_NAME_LEN);
		    }
		    else if(LogInfoType == E_LOGINFO_TYPE_Developer_Export_Searchlog)
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "Developer Mode ExportSearchlog", MAX_NAME_LEN);
		    }
			else if(LogInfoType == E_LOGINFO_TYPE_VT)
			{
				rs_strncpy_s(client_type, MAX_NAME_LEN, "Video Tampering", MAX_NAME_LEN);
			}
			else if(LogInfoType == E_LOGINFO_TYPE_AISCHDULE)
			{
				rs_strncpy_s(client_type, MAX_NAME_LEN, "AISchdule", MAX_NAME_LEN);
			}
			else if(LogInfoType == E_LOGINFO_TYPE_Face_Features)
			{
				rs_strncpy_s(client_type, MAX_NAME_LEN, "Face Features", MAX_NAME_LEN);
			}
			else if(LogInfoType == E_LOGINFO_TYPE_AutoReboot)
			{
				rs_strncpy_s(client_type, MAX_NAME_LEN, "Auto Reboot Save", MAX_NAME_LEN);
			}
		    else if(LogInfoType == E_LOGINFO_TYPE_CaptureParam)
			{
				rs_strncpy_s(client_type, MAX_NAME_LEN, "Capture Param", MAX_NAME_LEN);
			}
		    else if(LogInfoType == E_LOGINFO_TYPE_CaptureSchedule)
			{
				rs_strncpy_s(client_type, MAX_NAME_LEN, "Capture Schedule", MAX_NAME_LEN);
			}
		    else if(LogInfoType == E_LOGINFO_TYPE_AlarmInput)
			{
				rs_strncpy_s(client_type, MAX_NAME_LEN, "Alarm Input", MAX_NAME_LEN);
			}
		    else if(LogInfoType == E_LOGINFO_TYPE_AlarmOutput)
			{
				rs_strncpy_s(client_type, MAX_NAME_LEN, "Alarm Output", MAX_NAME_LEN);
			}
		    else if(LogInfoType == E_LOGINFO_TYPE_MD)
			{
				rs_strncpy_s(client_type, MAX_NAME_LEN, "Motion Detection", MAX_NAME_LEN);
			}
		    else if(LogInfoType == E_LOGINFO_TYPE_CloudService_Save)
			{
				rs_strncpy_s(client_type, MAX_NAME_LEN, "Cloud Service Save", MAX_NAME_LEN);
			}
		    else if(LogInfoType == E_LOGINFO_TYPE_CloudService_Unbind)
			{
				rs_strncpy_s(client_type, MAX_NAME_LEN, "Cloud Service Unbind", MAX_NAME_LEN);
			}
		    else
		    {
		        rs_strncpy_s(client_type, MAX_NAME_LEN, "NULL", MAX_NAME_LEN);
		    } 
		}
			break;
		case LOG_SYSTEM:
		{
			if(CHK_BIT_UNINT(&LogInfoType, E_SYS_LOGINFO_TYPE_MainStreamException))
			{
				rs_strncpy_s(client_type, MAX_NAME_LEN, "Code 1", MAX_NAME_LEN);
			}
			else if(CHK_BIT_UNINT(&LogInfoType, E_SYS_LOGINFO_TYPE_SubStreamException))
			{
				rs_strncpy_s(client_type, MAX_NAME_LEN, "Code 2", MAX_NAME_LEN);
			}
			 else if(CHK_BIT_UNINT(&LogInfoType, E_SYS_LOGINFO_TYPE_ConnectionCountException))
			{
				rs_strncpy_s(client_type, MAX_NAME_LEN, "Code 3", MAX_NAME_LEN);
			}
			 else if(CHK_BIT_UNINT(&LogInfoType, E_SYS_LOGINFO_TYPE_APIBlockDetection))
			{
				rs_strncpy_s(client_type, MAX_NAME_LEN, "Code 4", MAX_NAME_LEN);
			}
			else
			{
				rs_strncpy_s(client_type, MAX_NAME_LEN, "NULL", MAX_NAME_LEN);
			} 
		} break;
	}
}

