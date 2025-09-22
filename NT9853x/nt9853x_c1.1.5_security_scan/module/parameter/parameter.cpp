/********************************************************
  File name: parameter.cpp
  Author:wz gx
  Date: 2014/11/28
  Description:     ，     
********************************************************/
#include "parameter.h"
#include "commonfunc.h"
#include "flashmanage.h"
#include "systimemanage.h"
#include "mainthread.h"
#include "rs_securec.h"
#ifdef _SUPPORT_INT_V3_
#include "intelligent.h"
#endif
#include "rscheckparams.h"
#include "cmder.h"

#if defined(_SUPPORT_PARAM_ENCRYPTION_) || defined(_SUPPORT_UPGRADE_ENCRYPTION_)
	#include "ciphermanage.h"
#endif
#if defined(_SUPPORT_PARAM_COMPRESS_) || defined(_SUPPORT_PARAM_ENCRYPTION_)
	#include "config_store.h"
	#ifdef __cplusplus
	extern "C" {
	#endif
    	extern int compress(unsigned char *dest, unsigned long *destLen, const unsigned char *source, unsigned long sourceLen);
   	 	extern int uncompress(unsigned char *dest, unsigned long *destLen, const unsigned char *source, unsigned long sourceLen);
	#ifdef __cplusplus
	}
	#endif
#endif

/* JsonParamTypeOld_E */
static const RS_S8 *pcs8JsonParamIndex[] = 
{
    "MobileInfo",   /* rspush */
    "PeeklioCfg",    
    "AiAtndnSndEmjason",     
    "HeatMapJson",   
    "Schedule",     /* ipc parameter schedule maps */
	"RecoverPwd",	 
	"FaceAttribute",  
    "OsdParam",     /* OSD */
    "AutoTestCfg",  /* Autotest Config */
	"OpdParam", 	 
	"SvdParam",      
	"FddParam", 	 
	"BbdParam",      
    "CrowdArea",	 
	"CrowdQue",		 
	"LPDParam",		 
	"RSDParam",		 
	"UserLoginInfo",  
	"AIFUNCSchedule",  
	"Ptz",           
	"PushMsgParam",	 
    "ExtendedParam", 
	"DeterrenceParam", 
	"IEEE8021X", /*IEEE8021X*/
    "UnknowIndex"
};

 
static const RS_S8 *pas8ScheduleType[JST_MAX_OLD] = {
/* record */         	"Rec_Normal", "Rec_Motion", "Rec_IO", "Rec_PIR", "Rec_Smart", "Rec_SoundDetection", "Rec_VT", "Rec_PID", "Rec_LCD", "Rec_SOD", "Rec_PD", "Rec_FD", "Rec_CC", "Rec_FR", "Rec_FATT", "Rec_CD", "Rec_QD", "Rec_LPD", "Rec_LPR", "Rec_RSD",
/* capture */        	"Cap_Normal", "Cap_Motion", "Cap_IO", "Cap_PIR", "Cap_Smart", "Cap_SoundDetection", "Cap_VT", "Cap_PID", "Cap_LCD", "Cap_SOD", "Cap_PD", "Cap_FD", "Cap_CC", "Cap_FR", "Cap_FATT", "Cap_CD", "Cap_QD", "Cap_LPD", "Cap_LPR", "Cap_RSD",
/* event */          	"Evt_Normal", "Evt_Motion", "Evt_IO", "Evt_PIR", "Evt_Smart", "Evt_SoundDetection", "Evt_VT", "Evt_PID", "Evt_LCD", "Evt_SOD", "Evt_PD", "Evt_FD", "Evt_CC", "Evt_FR", "Evt_FATT", "Evt_CD", "Evt_QD", "Evt_LPD", "Evt_LPR", "Evt_RSD",
/* alarm out */      	"Alm_Normal", "Alm_Motion", "Alm_IO", "Alm_PIR", "Alm_Smart", "Alm_SoundDetection", "Alm_VT", "Alm_PID", "Alm_LCD", "Alm_SOD", "Alm_PD", "Alm_FD", "Alm_CC", "Alm_FR", "Alm_FATT", "Alm_CD", "Alm_QD", "Alm_LPD", "Alm_LPR", "Alm_RSD",
/* sending email */  	"Elm_Normal", "Elm_Motion", "Elm_IO", "Elm_PIR", "Elm_Smart", "Elm_SoundDetection", "Elm_VT", "Elm_PID", "Elm_LCD", "Elm_SOD", "Elm_PD", "Elm_FD", "Elm_CC", "Elm_FR", "Elm_FATT", "Elm_CD", "Elm_QD", "Elm_LPD", "Elm_LPR", "Elm_RSD",
/* ftp picupload */  	"Ftp_Normal", "Ftp_Motion", "Ftp_IO", "Ftp_PIR", "Ftp_Smart", "Ftp_SoundDetection", "Ftp_VT", "Ftp_PID", "Ftp_LCD", "Ftp_SOD", "Ftp_PD", "Ftp_FD", "Ftp_CC", "Ftp_FR", "Ftp_FATT", "Ftp_CD", "Ftp_QD", "Ftp_LPD", "Ftp_LPR", "Ftp_RSD",
/* ftp video upload*/	"Vdl_Normal", "Vdl_Motion", "Vdl_IO", "Vdl_PIR", "Vdl_Smart", "Vdl_SoundDetection", "Vdl_VT", "Vdl_PID", "Vdl_LCD", "Vdl_SOD", "Vdl_PD", "Vdl_FD", "Vdl_CC", "Vdl_FR", "Vdl_FATT", "Vdl_CD", "Vdl_QD", "Vdl_LPD", "Vdl_LPR", "Vdl_RSD",
/* cloud upload*/    	"Cld_Normal", "Cld_Motion", "Cld_IO", "Cld_PIR", "Cld_Smart", "Cld_SoundDetection", "Cld_VT", "Cld_PID", "Cld_LCD", "Cld_SOD", "Cld_PD", "Cld_FD", "Cld_CC", "Cld_FR", "Cld_FATT", "Cld_CD", "Cld_QD", "Cld_LPD", "Cld_LPR", "Cld_RSD",
/* cloud video upload*/	"Cdv_Normal", "Cdv_Motion", "Cdv_IO", "Cdv_PIR", "Cdv_Smart", "Cdv_SoundDetection", "Cdv_VT", "Cdv_PID", "Cdv_LCD", "Cdv_SOD", "Cdv_PD", "Cdv_FD", "Cdv_CC", "Cdv_FR", "Cdv_FATT", "Cdv_CD", "Cdv_QD", "Cdv_LPD", "Cdv_LPR", "Cdv_RSD",
/* flood light */	 	"Flt_Normal", "Flt_Motion", "Flt_IO", "Flt_PIR", "Flt_Smart", "Flt_SoundDetection", "Flt_VT", "Flt_PID", "Flt_LCD", "Flt_SOD", "Flt_PD", "Flt_FD", "Flt_CC", "Flt_FR", "Flt_FATT", "Flt_CD", "Flt_QD", "Flt_LPD", "Flt_LPR", "Flt_RSD",
/* siren */			 	"Srn_Normal", "Srn_Motion", "Srn_IO", "Srn_PIR", "Srn_Smart", "Srn_SoundDetection", "Srn_VT", "Srn_PID", "Srn_LCD", "Srn_SOD", "Srn_PD", "Srn_FD", "Srn_CC", "Srn_FR", "Srn_FATT", "Srn_CD", "Srn_QD", "Srn_LPD", "Srn_LPR", "Srn_RSD",
/* enforcer light */ 	"Eft_Normal", "Eft_Motion", "Eft_IO", "Eft_PIR", "Eft_Smart", "Eft_SoundDetection", "Eft_VT", "Eft_PID", "Eft_LCD", "Eft_SOD", "Eft_PD", "Eft_FD", "Eft_CC", "Eft_FR", "Eft_FATT", "Eft_CD", "Eft_QD", "Eft_LPD", "Eft_LPR", "Eft_RSD",
/* full color */	 	"Image_Set",  "IRCut_Mode", "FUNC_FD", "FUNC_PVD", "FUNC_PID", "FUNC_LCD", "FUNC_SOD", "FUNC_CC", "FUNC_HM", "FUNC_CD", "FUNC_QD", "FUNC_LPD", "FUNC_RSD",
};

void printJson(const hl::json::Value &in)
{
	rapidjson::StringBuffer buffer;
	rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
	in.Accept(writer);
	
	std::cout << "\e[1;31m" << buffer.GetString() << "\e[0m" << std::endl;
}

RS_BOOL IpcParameter::InitSysParam(bool isNeedReadFromFlash)
{
	m_docCurScheduleValue.SetArray();
	
	ConfigSupportJsonParamType();
	ConfigSupportScheduleType();
	
	/* back up schedule as SGMap, for default*/
	SyncMapScheduleForDefault();
	if(isNeedReadFromFlash)
	{
		rsParamManage::Instance()->InitManageSys();
		/* update all schedule to memory */
		pthread_rwlock_wrlock(&m_curScheduleLock);
		GetParameter(JPT_SCHEDULE_OLD, m_docCurScheduleValue);
		pthread_rwlock_unlock(&m_curScheduleLock);
		rsParamManage::Instance()->ParameterUpdate();
	}
	pthread_rwlock_wrlock(&m_curScheduleLock);
	GetParameter(JPT_SCHEDULE_OLD, m_docCurScheduleValue);
	pthread_rwlock_unlock(&m_curScheduleLock);
	/* back up schedule as SGMap, for check*/
	//SyncMapScheduleForCheck();

    /* get json param exchange to struct param and back up in memory, like CD/QD/LPD/RSD param */
#ifdef _SUPPORT_INT_V3_
    if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
    {
    	InitJsonParamrToStructParam(JPT_CROWDAREA_OLD);
    }
    if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
    {
    	InitJsonParamrToStructParam(JPT_CROWDQUE_OLD);
    }
    if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
    {
    	InitJsonParamrToStructParam(JPT_LPD_OLD);
    }
#endif
    if(pIpcJParmManage().getFuncSwitch()->SupportRSD)
    {
    	InitJsonParamrToStructParam(JPT_RSD_OLD);
    }

	InitJsonParamrToStructParam(JPT_USERLOGININFO_OLD);

	if(pIpcJParmManage().getFuncSwitch()->SupportAIFuncSchedule)
    {
		InitJsonParamrToStructParam(JPT_AIFUNC_SCHEDULE_OLD);
	}
	if(pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
	{
		InitJsonParamrToStructParam(JPT_PTZ_OLD);
	}
	
	InitJsonParamrToStructParam(JPT_PUSHMSGPARAM_OLD);
	InitJsonParamrToStructParam(JPT_EXTENDEDPARAM_OLD);
	InitJsonParamrToStructParam(JPT_DETERRENCEPARAM_OLD);
	#ifdef _SUPPORT_NETWORK_IEEE8021X_
	InitJsonParamrToStructParam(JPT_IEEE8021X_OLD);
	#endif
	return RS_TRUE;
}

RS_VOID IpcParameter::GetParameter(const ParamTypeOld_E type, RS_VOID* param)
{
	if(!param || type >= TYPE_MAX_OLD)
	{
		return;
	}
	
	rsParamManage::Instance()->GetstParamter(type, param);
}

RS_VOID IpcParameter::SetParameter(const char*CallerName,int line,const ParamTypeOld_E type, void* param, RS_BOOL bSaveToFlash, void (*cb)(bool))
{
	if(!param || type >= TYPE_MAX_OLD)
	{
		return;
	}
	rsParamManage::Instance()->SetstParameter(CallerName,line,type, param, (bSaveToFlash == RS_TRUE ? true: false), cb);
}

RS_VOID IpcParameter::convertToJson(hl::json::document &js, std::string &ss)
{
    if(ss.empty())
    {
        ss = "{}";
    }

    js.Parse(ss.c_str());
}

std::string IpcParameter::convertToString(hl::json::Value &js)
{
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    js.Accept(writer);
    return buffer.GetString();
}

RS_S32 IpcParameter::VerifyAllParam(RsIpcParamOld_t* pParam)
{
	if(!pParam)
	{
		return -1;
	}

	RS_S32 ret = 0, retBackup = 0;

	for(RS_S32 i = TYPE_KEY_OLD; i < TYPE_MAX_OLD; i++)
	{
		if(i <= TYPE_MULIT_ROW_OSD_OLD)
		{
			ret += CheckParameter((ParamTypeOld_E)i, (RS_S8*)pParam + pParam->Parameter[(ParamTypeOld_E)i][0], RS_TRUE);
		}
		else
		{
			ret += CheckParameter((ParamTypeOld_E)i, (RS_S8*)pParam + pParam->ParameterEx[(ParamTypeOld_E)i][0], RS_TRUE);
		}
		if(ret && (retBackup - ret == 1))
		{
			DEBUG("check struct param error! index = %d\n", i);
		}
		retBackup = ret;
	}

    hl::json::Value nonparam;
    for(RS_S32 i = JPT_MOBILEINFO_OLD; i < JPT_MAX_OLD; i++)
    {
        ret += CheckParameter((JsonParamTypeOld_E)i, nonparam, RS_TRUE);
        if(ret && (retBackup - ret == 1))
        {
            DEBUG("check json param error! index = %d\n", i);
        }
        retBackup = ret;
    }

	return ret;
}


RS_ULONG IpcParameter::GetParamBlockSize(HandleFlashType_E dataType)
{
	if(FLASH_DATA_LOG == dataType)
	{
		return 64 * 1024;
	}
	else if(FLASH_PARAM_NORMAL == dataType || FLASH_PARAM_BACKUP == dataType || FLASH_PARAM_ALL == dataType)
	{
		return NORMAL_PARAM_SIZE;
	}
	else
	{
		return 0;
	}
}

RS_BOOL IpcParameter::SaveParameter(const char *CallerName,int line,const SaveParamType_E saveParamType, RsIpcParamOld_t *pParam, void (*cb)(bool))
{
	return rsParamManage::Instance()->writeToFlash(CallerName,line,(HandleFlashType_E)saveParamType, pParam, sizeof(RsIpcParamOld_t), cb) == true ? RS_TRUE : RS_FALSE;
}

RS_S32 IpcParameter::CompatibleJsParam(void *pParam)
{
	if(pParam == NULL)
		return -1;
	
	RsIpcParamOld_t* pstParam = (RsIpcParamOld_t*)pParam;
	do
	{
		SGVector<int> rsvNeedUpdateJsonType;
		boost::shared_ptr<hl::json::document> spcltmpDom(boost::make_shared<hl::json::document>());

		if(0 == memcmp(pstParam->KeyParam.u8JsonParamMask, PARAM_JSON_MAGIC, sizeof(pstParam->KeyParam.u8JsonParamMask)))
		{
			GetParameter(spcltmpDom);

			for(int i = JPT_MOBILEINFO_OLD; i < JPT_MAX_OLD; ++i)
			{
				if(!m_vJsonParamType.contains(i))
            	{
					continue;
            	}
				BOOST_AUTO(iter, spcltmpDom->FindMember(GetJsonParamTypeValue((JsonParamTypeOld_E)i)));
				if(iter == spcltmpDom->MemberEnd())
				{
					DefaultParameter((JsonParamTypeOld_E)i, NULL, RS_FALSE);
					rsvNeedUpdateJsonType.push_back(i);
				}
			}

			
			if(!rsvNeedUpdateJsonType.contains(JPT_SCHEDULE_OLD))
			{
				DealWithJsonScheduleParam(spcltmpDom);
			}
		}
		else
		{
			for(int i = JPT_MOBILEINFO_OLD; i < JPT_MAX_OLD; ++i)
			{
				DefaultParameter((JsonParamTypeOld_E)i, NULL, RS_FALSE);
				rsvNeedUpdateJsonType.push_back(i);
			}

			rs_memcpy_s(pstParam->KeyParam.u8JsonParamMask, sizeof(pstParam->KeyParam.u8JsonParamMask), PARAM_JSON_MAGIC, sizeof(pstParam->KeyParam.u8JsonParamMask));
		}

		if(!rsvNeedUpdateJsonType.empty())
		{
			GetParameter(spcltmpDom);
		}
		
		/* migrate schedule json */
		if(rsvNeedUpdateJsonType.contains(JPT_SCHEDULE_OLD))
		{
			hl::json::Value arrMigrateScheduleValue(hl::json::kArrayType);

			if(spcltmpDom->IsObject())
			{
				BOOST_AUTO(iter_schedule, spcltmpDom->FindMember("Schedule"));
				if(iter_schedule != spcltmpDom->MemberEnd())
				{
					if(iter_schedule->value.IsArray())
					{
						arrMigrateScheduleValue.CopyFrom(iter_schedule->value, spcltmpDom->GetAllocator());
					}
					spcltmpDom->RemoveMember("Schedule");
				}
			}

			enum { JSW_SUN, JSW_MON, JSW_TUE, JSW_WED, JSW_THU, JSW_FRI, JSW_SAT, JSW_MAX};
			const RS_S8 *pas8WeekDay[JSW_MAX] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

			/* record & capture schedule */
			do
			{
				const RS_S8 *pas8ScheduleType[] = {"Rec_Normal", "Rec_Motion", "Rec_IO", "\0",
													"\0", "\0", "\0", "Rec_PIR",

													"\0", "\0", "\0", "\0",
													"\0", "\0", "\0", "\0",

													"\0", "\0", "Evt_IO", "\0",
													"\0", "\0", "\0", "\0",

													"Cap_Normal", "Cap_Motion", "Cap_IO", "\0",
													"\0", "\0", "\0", "Cap_PIR",
													};

				/* check Schedule */
				for(int i = 0; i < 32; ++i)
				{
					if(0 == *pas8ScheduleType[i])			continue;

					hl::json::Value objScheduleValue(hl::json::kObjectType);
					objScheduleValue.AddMember("schedule_type", std::string(pas8ScheduleType[i]), spcltmpDom->GetAllocator());

					BOOST_AUTO(iter, arrMigrateScheduleValue.Begin());
					do
					{
						if(iter->HasMember("schedule_type") && (*iter)["schedule_type"].IsString())
						{
							std::string scheduleType = (*iter)["schedule_type"].GetString();
							std::string scheduleKey = pas8ScheduleType[i];
							if(scheduleKey == scheduleType)
							{
								iter = arrMigrateScheduleValue.Erase(iter);
							}
							else
							{
								++iter;
							}
						}
						else
						{
							iter = arrMigrateScheduleValue.Erase(iter);
						}
					}while(iter != arrMigrateScheduleValue.End());

					hl::json::Value arrWeekValue(hl::json::kArrayType);
					for(int d = JSW_SUN; d < JSW_MAX; ++d)
					{
						hl::json::Value objWeekDayValue(hl::json::kObjectType);
						objWeekDayValue.AddMember("day", std::string(pas8WeekDay[d]), spcltmpDom->GetAllocator());

						hl::json::Value arrDayValue(hl::json::kArrayType);
						for(int j = 0; j < 48; ++j)
						{
							if(CHK_BIT_UNINT(&(pstParam->SchedulePara.Schedule[0][d][j]), i))
							{
								arrDayValue.PushBack(1, spcltmpDom->GetAllocator());
							}
							else
							{
								arrDayValue.PushBack(0, spcltmpDom->GetAllocator());
							}
						}

						objWeekDayValue.AddMember("time", arrDayValue, spcltmpDom->GetAllocator());
						arrWeekValue.PushBack(objWeekDayValue, spcltmpDom->GetAllocator());
					}

					objScheduleValue.AddMember("week", arrWeekValue, spcltmpDom->GetAllocator());
					arrMigrateScheduleValue.PushBack(objScheduleValue, spcltmpDom->GetAllocator());
				}

				/* check ScheduleEx */
				const RS_S8 *pas8ScheduleExType[] = {"Rec_Smart", "\0", "\0", "\0",
													"\0", "\0", "Rec_SoundDetection", "\0",

													"\0", "\0", "\0", "\0",
													"\0", "\0", "\0", "\0",

													"\0", "\0", "\0", "\0",
													"\0", "\0", "\0", "\0",

													"\0", "\0", "\0", "\0",
													"\0", "\0", "Cap_SoundDetection", "\0",
													};

				for(int i = 0; i < 32; ++i)
				{
					if(0 == *pas8ScheduleExType[i]) 		  continue;

					hl::json::Value objScheduleValue(hl::json::kObjectType);
					objScheduleValue.AddMember("schedule_type", std::string(pas8ScheduleExType[i]), spcltmpDom->GetAllocator());
					BOOST_AUTO(iter, arrMigrateScheduleValue.Begin());
					do
					{
						if(iter->HasMember("schedule_type") && (*iter)["schedule_type"].IsString())
						{
							std::string scheduleType = (*iter)["schedule_type"].GetString();
							std::string scheduleKey = pas8ScheduleExType[i];
							if(scheduleKey == scheduleType)
							{
								iter = arrMigrateScheduleValue.Erase(iter);
							}
							else
							{
								++iter;
							}
						}
						else
						{
							iter = arrMigrateScheduleValue.Erase(iter);
						}
					}while(iter != arrMigrateScheduleValue.End());

					hl::json::Value arrWeekValue(hl::json::kArrayType);
					for(int d = JSW_SUN; d < JSW_MAX; ++d)
					{
						hl::json::Value objWeekDayValue(hl::json::kObjectType);
						objWeekDayValue.AddMember("day", std::string(pas8WeekDay[d]), spcltmpDom->GetAllocator());

						hl::json::Value arrDayValue(hl::json::kArrayType);
						for(int j = 0; j < 48; ++j)
						{
							if(CHK_BIT(&(pstParam->SchedulePara.ScheduleExt[0][d][j]), i))
							{
								arrDayValue.PushBack(1, spcltmpDom->GetAllocator());
							}
							else
							{
								arrDayValue.PushBack(0, spcltmpDom->GetAllocator());
							}
						}

						objWeekDayValue.AddMember("time", arrDayValue, spcltmpDom->GetAllocator());
						arrWeekValue.PushBack(objWeekDayValue, spcltmpDom->GetAllocator());
					}

					objScheduleValue.AddMember("week", arrWeekValue, spcltmpDom->GetAllocator());
					arrMigrateScheduleValue.PushBack(objScheduleValue, spcltmpDom->GetAllocator());
				}
			}while(0);

			/* check Evt_FloodLight */
			do
			{
				for(RS_S32 type = JST_FLT_NORMAL_OLD; type <= JST_FLT_FATT_OLD; type++)
				{
					 
					if(!m_vScheduleType.contains(type))
					{
						continue;
					}
					
					hl::json::Value objScheduleValue(hl::json::kObjectType);
					objScheduleValue.AddMember("schedule_type", std::string(pas8ScheduleType[type]), spcltmpDom->GetAllocator());
					BOOST_AUTO(iter, arrMigrateScheduleValue.Begin());
					do
					{
						if(iter->HasMember("schedule_type") && (*iter)["schedule_type"].IsString())
						{
							std::string scheduleType = (*iter)["schedule_type"].GetString();
							if(std::string(pas8ScheduleType[type]) == scheduleType)
							{
								iter = arrMigrateScheduleValue.Erase(iter);
							}
							else
							{
								++iter;
							}
						}
						else
						{
							iter = arrMigrateScheduleValue.Erase(iter);
						}
					}while(iter != arrMigrateScheduleValue.End());

					hl::json::Value arrWeekValue(hl::json::kArrayType);
					for(int d = JSW_SUN; d < JSW_MAX; ++d)
					{
						hl::json::Value objWeekDayValue(hl::json::kObjectType);
						objWeekDayValue.AddMember("day", std::string(pas8WeekDay[d]), spcltmpDom->GetAllocator());

						hl::json::Value arrDayValue(hl::json::kArrayType);
						for(int j = 0; j < 48; ++j)
						{
							if(pstParam->DeviceParamSet.floodLight.TimeSchedule[0][d][j])
							{
								arrDayValue.PushBack(1, spcltmpDom->GetAllocator());
							}
							else
							{
								arrDayValue.PushBack(0, spcltmpDom->GetAllocator());
							}
						}

						objWeekDayValue.AddMember("time", arrDayValue, spcltmpDom->GetAllocator());
						arrWeekValue.PushBack(objWeekDayValue, spcltmpDom->GetAllocator());
					}

					objScheduleValue.AddMember("week", arrWeekValue, spcltmpDom->GetAllocator());
					arrMigrateScheduleValue.PushBack(objScheduleValue, spcltmpDom->GetAllocator());
				}
			}while(0);

			/* check Evt_SoundDetection */
			do
			{
				hl::json::Value objScheduleValue(hl::json::kObjectType);
				objScheduleValue.AddMember("schedule_type", "Evt_SoundDetection", spcltmpDom->GetAllocator());
				BOOST_AUTO(iter, arrMigrateScheduleValue.Begin());
				do
				{
					if(iter->HasMember("schedule_type") && (*iter)["schedule_type"].IsString())
					{
						std::string scheduleType = (*iter)["schedule_type"].GetString();
						if("Evt_SoundDetection" == scheduleType)
						{
							iter = arrMigrateScheduleValue.Erase(iter);
						}
						else
						{
							++iter;
						}
					}
					else
					{
						iter = arrMigrateScheduleValue.Erase(iter);
					}
				}while(iter != arrMigrateScheduleValue.End());

				hl::json::Value arrWeekValue(hl::json::kArrayType);
				for(int d = JSW_SUN; d < JSW_MAX; ++d)
				{
					hl::json::Value objWeekDayValue(hl::json::kObjectType);
					objWeekDayValue.AddMember("day", std::string(pas8WeekDay[d]), spcltmpDom->GetAllocator());

					hl::json::Value arrDayValue(hl::json::kArrayType);
					for(int j = 0; j < 48; ++j)
					{
						if(pstParam->AlarmParamSet.SoundDetection[0].TimeSchedule[0][d][j])
						{
							arrDayValue.PushBack(1, spcltmpDom->GetAllocator());
						}
						else
						{
							arrDayValue.PushBack(0, spcltmpDom->GetAllocator());
						}
					}

					objWeekDayValue.AddMember("time", arrDayValue, spcltmpDom->GetAllocator());
					arrWeekValue.PushBack(objWeekDayValue, spcltmpDom->GetAllocator());
				}

				objScheduleValue.AddMember("week", arrWeekValue, spcltmpDom->GetAllocator());
				arrMigrateScheduleValue.PushBack(objScheduleValue, spcltmpDom->GetAllocator());
			}while(0);

			/* check Evt_PIR */
			do
			{
				hl::json::Value objScheduleValue(hl::json::kObjectType);
				objScheduleValue.AddMember("schedule_type", "Evt_PIR", spcltmpDom->GetAllocator());
				BOOST_AUTO(iter, arrMigrateScheduleValue.Begin());
				do
				{
					if(iter->HasMember("schedule_type") && (*iter)["schedule_type"].IsString())
					{
						std::string scheduleType = (*iter)["schedule_type"].GetString();
						if("Evt_PIR" == scheduleType)
						{
							iter = arrMigrateScheduleValue.Erase(iter);
						}
						else
						{
							++iter;
						}
					}
					else
					{
						iter = arrMigrateScheduleValue.Erase(iter);
					}
				}while(iter != arrMigrateScheduleValue.End());

				hl::json::Value arrWeekValue(hl::json::kArrayType);
				for(int d = JSW_SUN; d < JSW_MAX; ++d)
				{
					hl::json::Value objWeekDayValue(hl::json::kObjectType);
					objWeekDayValue.AddMember("day", std::string(pas8WeekDay[d]), spcltmpDom->GetAllocator());

					hl::json::Value arrDayValue(hl::json::kArrayType);
					for(int j = 0; j < 48; ++j)
					{
						if(pstParam->AlarmParamSet.PirSchedule.TimeSchedule[0][d][j])
						{
							arrDayValue.PushBack(1, spcltmpDom->GetAllocator());
						}
						else
						{
							arrDayValue.PushBack(0, spcltmpDom->GetAllocator());
						}
					}

					objWeekDayValue.AddMember("time", arrDayValue, spcltmpDom->GetAllocator());
					arrWeekValue.PushBack(objWeekDayValue, spcltmpDom->GetAllocator());
				}

				objScheduleValue.AddMember("week", arrWeekValue, spcltmpDom->GetAllocator());
				arrMigrateScheduleValue.PushBack(objScheduleValue, spcltmpDom->GetAllocator());
			}while(0);

			spcltmpDom->AddMember(rapidjson::GenericStringRef<char>("Schedule"), arrMigrateScheduleValue, spcltmpDom->GetAllocator());
		}

		SetParameter(__func__,__LINE__,spcltmpDom);

		 
		pthread_rwlock_wrlock(&m_curScheduleLock);
		GetParameter(JPT_SCHEDULE_OLD, m_docCurScheduleValue);
		pthread_rwlock_unlock(&m_curScheduleLock);
	}while(0);
	return 0;
	
}

RS_VOID IpcParameter::DefaultParameter(const ParamTypeOld_E type, RsIpcParamOld_t* pParam)
{
	rsParamManage::Instance()->DefaultstParam(type,pParam);
}

RS_S8 IpcParameter::CheckParameter(const ParamTypeOld_E type, RS_VOID* pParam, RS_BOOL bModify)
{
	return rsParamManage::Instance()->CheckStParam(type, pParam, bModify);
}

IpcParameter::IpcParameter()
{
	try
	{
		m_pstRsIpcParam = new RsIpcParamOld_t;
		m_pstFuncSwitch = new FuncSwitch_t;
		m_pstSyncDecryptKeyInfo = new RsIpcDeviceParamOld_t;
		
	#if (defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__) || defined(__PLATFORM_AX620__)) && defined(_SUPPORT_INT_V3_)
		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
		{
			m_pstCDParam = new CDQDParamOld_t;
			rs_memset_s(m_pstCDParam, sizeof(CDQDParamOld_t), 0, sizeof(CDQDParamOld_t));
		}

		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
		{
			m_pstQDParam = new CDQDParamOld_t;
			rs_memset_s(m_pstQDParam, sizeof(CDQDParamOld_t), 0, sizeof(CDQDParamOld_t));
		}

		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
		{
			m_pstLPDParam = new LPDParamOld_t;
			rs_memset_s(m_pstLPDParam, sizeof(LPDParamOld_t), 0, sizeof(LPDParamOld_t));
		}
	#endif

	#ifdef _SUPPORT_AUDIODETECTION_
		m_pstRSDParam = new RSDParamOld_t;
		rs_memset_s(m_pstRSDParam, sizeof(RSDParamOld_t), 0, sizeof(RSDParamOld_t));
	#endif

		m_pstUserInfo = new UserInfoOld_t[MAX_USER_NUM];
		rs_memset_s(m_pstUserInfo, sizeof(UserInfoOld_t) * MAX_USER_NUM, 0,  sizeof(UserInfoOld_t) * MAX_USER_NUM);

	#if defined(_SUPPORT_INT_V3_)
		m_pstAIFuncSchedParam = new AIFuncSchedParamOld_t;
		rs_memset_s(m_pstAIFuncSchedParam, sizeof(AIFuncSchedParamOld_t), 0, sizeof(AIFuncSchedParamOld_t));
	#endif
		m_pstPushMsgParam = new PushMsgParamOld_t;
		rs_memset_s(m_pstPushMsgParam, sizeof(PushMsgParamOld_t), 0, sizeof(PushMsgParamOld_t));
	#ifdef __RS_DOME__
		m_pstDomeParam = new DomeParamOld_t;
		rs_memset_s(m_pstDomeParam, sizeof(DomeParamOld_t), 0, sizeof(DomeParamOld_t));
	#endif
        m_pstExtendedParam = new ExtendedParamOld_t;
        rs_memset_s(m_pstExtendedParam, sizeof(ExtendedParamOld_t), 0, sizeof(ExtendedParamOld_t));

		m_pstDeterrenceParam = new DeterrenceParamOld_t;
		rs_memset_s(m_pstDeterrenceParam, sizeof(DeterrenceParamOld_t), 0, sizeof(DeterrenceParamOld_t));

		m_pstNEWIEEE8021XParam = new NEW_IEEE8021XParamOld_t;
		rs_memset_s(m_pstNEWIEEE8021XParam, sizeof(NEW_IEEE8021XParamOld_t), 0, sizeof(NEW_IEEE8021XParamOld_t));
		
        rs_memset_s(m_pstRsIpcParam, sizeof(RsIpcParamOld_t), 0, sizeof(RsIpcParamOld_t));
		rs_memset_s(m_pstFuncSwitch, sizeof(FuncSwitch_t), 0, sizeof(FuncSwitch_t));
		rs_memset_s(m_pstSyncDecryptKeyInfo, sizeof(RsIpcDeviceParamOld_t), 0, sizeof(RsIpcDeviceParamOld_t));

		m_pstReadOnlyParamConfig = new readonly_param_handle;
	}
	catch(...)
	{
		DEBUG("error malloc ...");
		exit(0);
	}

	pthread_rwlock_init(&m_paraLock, NULL);
	pthread_rwlock_init(&m_paraJsonLock, NULL);
	pthread_mutex_init(&m_paraFlashLock, NULL);

	m_flashFd = -1;
	m_bDefaultKeyParam = RS_FALSE;
}

IpcParameter::~IpcParameter()
{
	pthread_rwlock_destroy(&m_paraLock);
	pthread_rwlock_destroy(&m_paraJsonLock);
	pthread_mutex_destroy(&m_paraFlashLock);

	delete m_pstRsIpcParam;
	delete m_pstFuncSwitch;
	delete m_pstSyncDecryptKeyInfo;
	delete m_pstReadOnlyParamConfig;
	if(m_flashFd > 0)
	{
		close(m_flashFd);
	}
}

RS_BOOL IpcParameter::readonly_param_handle::ReadBackupParam(ReadOnlyparam_t *pstParam)
{
	if(m_isValid && pstParam)
	{
		rs_memcpy_s(pstParam, sizeof(ReadOnlyparam_t), &m_stParam, sizeof(ReadOnlyparam_t));
	}
	else
	{
		if(!FlashManage::Instance()->ReadFlash(FlashManage::ReadOnlyParam_E, &m_stParam, sizeof(ReadOnlyparam_t)))
		{
			return RS_FALSE;
		}

		if(pstParam)
		{
			rs_memcpy_s(pstParam, sizeof(ReadOnlyparam_t), &m_stParam, sizeof(ReadOnlyparam_t));
		}

		m_isValid = true;
	}

	return RS_TRUE;
}

SGVector<unsigned int> IpcParameter::GetSupportScheduleType()
{
	return m_vScheduleType;
}

SGVector<unsigned int> IpcParameter::GetSupportJsonParamType()
{
	return m_vJsonParamType;
}

RS_VOID IpcParameter::ConfigSupportJsonParamType()
{
	m_vJsonParamType.clear();

	m_vJsonParamType.push_back(JPT_MOBILEINFO_OLD);
	m_vJsonParamType.push_back(JPT_PEEKLIOCFG_OLD);
	m_vJsonParamType.push_back(JPT_SCHEDULE_OLD);
	m_vJsonParamType.push_back(JPT_RECOVERPWD_OLD);
	m_vJsonParamType.push_back(JPT_USERLOGININFO_OLD);
	m_vJsonParamType.push_back(JPT_PUSHMSGPARAM_OLD);
    m_vJsonParamType.push_back(JPT_EXTENDEDPARAM_OLD);
	m_vJsonParamType.push_back(JPT_DETERRENCEPARAM_OLD);
#if defined(_SUPPORT_NETWORK_IEEE8021X_)
	m_vJsonParamType.push_back(JPT_IEEE8021X_OLD);
#endif

#if defined(_SUPPORT_INT_V3_)
	if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys && \
        CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
	{
		m_vJsonParamType.push_back(JPT_AIFACEATD_OLD);
		m_vJsonParamType.push_back(JPT_AIFACEATT_OLD);
	}

	if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
	{
		m_vJsonParamType.push_back(JPT_CROWDAREA_OLD);
	}

	if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
	{
		m_vJsonParamType.push_back(JPT_CROWDQUE_OLD);
	}

	if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
	{
		m_vJsonParamType.push_back(JPT_LPD_OLD);
	}

	#if defined(_SUPPORT_BEIJING_SMART_)
		m_vJsonParamType.push_back(JPT_OPD_SMART_OLD);
		m_vJsonParamType.push_back(JPT_SVD_SMART_OLD);
		m_vJsonParamType.push_back(JPT_FDD_SMART_OLD);
		m_vJsonParamType.push_back(JPT_BBD_SMART_OLD);
	#endif
	if(pIpcJParmManage().getFuncSwitch()->SupportAIFuncSchedule)
	{
		m_vJsonParamType.push_back(JPT_AIFUNC_SCHEDULE_OLD);
	}
#endif

#ifdef _SUPPORT_AUDIODETECTION_
	if(pIpcJParmManage().getFuncSwitch()->SupportRSD)
	{
		m_vJsonParamType.push_back(JPT_RSD_OLD);
	}
#endif

#ifdef __RS_DOME__
	if(pIpcJParmManage().getFuncSwitch()->IsRsDomeProduct)
	{
		m_vJsonParamType.push_back(JPT_PTZ_OLD);
	}
#endif
}

RS_VOID IpcParameter::ConfigSupportScheduleType()
{
	m_vScheduleType.clear();

#ifdef _SUPPORT_EVENT_SCHEDULE_
    if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
    {
        m_vScheduleType.push_back(JST_EVT_IO_OLD);
	}
#endif

    if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
    {
    	m_vScheduleType.push_back(JST_EVT_SD_OLD);
    }

    if(pIpcJParmManage().getFuncSwitch()->PirEnable)
    {
    	m_vScheduleType.push_back(JST_EVT_PIR_OLD);
	}

    if(pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
    {
        m_vScheduleType.push_back(JST_REC_NORMAL_OLD);
        m_vScheduleType.push_back(JST_REC_MOTION_OLD);

        if(pIpcJParmManage().getFuncSwitch()->PirEnable)
        {
            m_vScheduleType.push_back(JST_REC_PIR_OLD);
        }

        if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
        {
        	m_vScheduleType.push_back(JST_REC_IO_OLD);
        }

        if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
        {
        	m_vScheduleType.push_back(JST_REC_SD_OLD);
        }

        if(pIpcJParmManage().getFuncSwitch()->SupportRSD)
        {
        	m_vScheduleType.push_back(JST_REC_RSD_OLD);
        }

    #if defined(_SUPPORT_INT_V3_)
        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
        {
            m_vScheduleType.push_back(JST_REC_PID_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
        {
            m_vScheduleType.push_back(JST_REC_LCD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
        {
            m_vScheduleType.push_back(JST_REC_SOD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
        {
            m_vScheduleType.push_back(JST_REC_PD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
        {
            m_vScheduleType.push_back(JST_REC_FD_OLD);

            if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
            {
                m_vScheduleType.push_back(JST_REC_FR_OLD);
                m_vScheduleType.push_back(JST_REC_FATT_OLD);
            }
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
        {
            m_vScheduleType.push_back(JST_REC_CC_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
        {
            m_vScheduleType.push_back(JST_REC_CD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
        {
            m_vScheduleType.push_back(JST_REC_QD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
        {
            m_vScheduleType.push_back(JST_REC_LPD_OLD);

            if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
            {
                m_vScheduleType.push_back(JST_REC_LPR_OLD);
            }
        }
    #endif
    }

	if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum)
    {
        m_vScheduleType.push_back(JST_ALM_NORMAL_OLD);
        m_vScheduleType.push_back(JST_ALM_MOTION_OLD);

        if(pIpcJParmManage().getFuncSwitch()->PirEnable)
        {
            m_vScheduleType.push_back(JST_ALM_PIR_OLD);
        }

        if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
        {
        	m_vScheduleType.push_back(JST_ALM_IO_OLD);
        }

        if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
        {
        	m_vScheduleType.push_back(JST_ALM_SD_OLD);
        }

        if(pIpcJParmManage().getFuncSwitch()->SupportRSD)
        {
        	m_vScheduleType.push_back(JST_ALM_RSD_OLD);
        }

    #if defined(_SUPPORT_INT_V3_)
        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
        {
            m_vScheduleType.push_back(JST_ALM_PID_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
        {
            m_vScheduleType.push_back(JST_ALM_LCD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
        {
            m_vScheduleType.push_back(JST_ALM_SOD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
        {
            m_vScheduleType.push_back(JST_ALM_PD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
        {
            m_vScheduleType.push_back(JST_ALM_FD_OLD);

            if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
            {
                m_vScheduleType.push_back(JST_ALM_FR_OLD);
                m_vScheduleType.push_back(JST_ALM_FATT_OLD);
            }
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
        {
            m_vScheduleType.push_back(JST_ALM_CC_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
        {
            m_vScheduleType.push_back(JST_ALM_CD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
        {
            m_vScheduleType.push_back(JST_ALM_QD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
        {
            m_vScheduleType.push_back(JST_ALM_LPD_OLD);

            if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
            {
                m_vScheduleType.push_back(JST_ALM_LPR_OLD);
            }
        }
    #endif
    }

	if(pIpcJParmManage().getFuncSwitch()->EmailEnable)
	{
		m_vScheduleType.push_back(JST_ELM_NORMAL_OLD);
		m_vScheduleType.push_back(JST_ELM_MOTION_OLD);

		if(pIpcJParmManage().getFuncSwitch()->PirEnable)
		{
			m_vScheduleType.push_back(JST_ELM_PIR_OLD);
		}

		if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
		{
			m_vScheduleType.push_back(JST_ELM_IO_OLD);
		}

		if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
		{
			m_vScheduleType.push_back(JST_ELM_SD_OLD);
		}

		if(pIpcJParmManage().getFuncSwitch()->SupportRSD)
        {
        	m_vScheduleType.push_back(JST_ELM_RSD_OLD);
        }

    #if defined(_SUPPORT_INT_V3_)
        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
        {
            m_vScheduleType.push_back(JST_ELM_PID_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
        {
            m_vScheduleType.push_back(JST_ELM_LCD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
        {
            m_vScheduleType.push_back(JST_ELM_SOD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
        {
            m_vScheduleType.push_back(JST_ELM_PD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
        {
            m_vScheduleType.push_back(JST_ELM_FD_OLD);

            if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
            {
                m_vScheduleType.push_back(JST_ELM_FR_OLD);
                m_vScheduleType.push_back(JST_ELM_FATT_OLD);
            }
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
        {
            m_vScheduleType.push_back(JST_ELM_CC_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
        {
            m_vScheduleType.push_back(JST_ELM_CD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
        {
            m_vScheduleType.push_back(JST_ELM_QD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
        {
            m_vScheduleType.push_back(JST_ELM_LPD_OLD);

            if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
            {
                m_vScheduleType.push_back(JST_ELM_LPR_OLD);
            }
        }
    #endif
    }

    if(pIpcJParmManage().getFuncSwitch()->FtpEnable)
    {
        m_vScheduleType.push_back(JST_FTP_NORMAL_OLD);
        m_vScheduleType.push_back(JST_FTP_MOTION_OLD);

        if(pIpcJParmManage().getFuncSwitch()->PirEnable)
        {
            m_vScheduleType.push_back(JST_FTP_PIR_OLD);
        }

        if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
        {
        	m_vScheduleType.push_back(JST_FTP_IO_OLD);
        }

        if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
        {
        	m_vScheduleType.push_back(JST_FTP_SD_OLD);
        }

        if(pIpcJParmManage().getFuncSwitch()->SupportRSD)
        {
        	m_vScheduleType.push_back(JST_FTP_RSD_OLD);
        }

    #if defined(_SUPPORT_INT_V3_)
        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
        {
            m_vScheduleType.push_back(JST_FTP_PID_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
        {
            m_vScheduleType.push_back(JST_FTP_LCD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
        {
            m_vScheduleType.push_back(JST_FTP_SOD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
        {
            m_vScheduleType.push_back(JST_FTP_PD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
        {
            m_vScheduleType.push_back(JST_FTP_FD_OLD);

            if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
            {
                m_vScheduleType.push_back(JST_FTP_FR_OLD);
                m_vScheduleType.push_back(JST_FTP_FATT_OLD);
            }
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
        {
            m_vScheduleType.push_back(JST_FTP_CC_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
        {
            m_vScheduleType.push_back(JST_FTP_CD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
        {
            m_vScheduleType.push_back(JST_FTP_QD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
        {
            m_vScheduleType.push_back(JST_FTP_LPD_OLD);

            if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
            {
                m_vScheduleType.push_back(JST_FTP_LPR_OLD);
            }
        }
    #endif

	#ifdef _SUPPORT_VIDEO_UPLOAD_
        m_vScheduleType.push_back(JST_VDL_NORMAL_OLD);
        m_vScheduleType.push_back(JST_VDL_MOTION_OLD);

        if(pIpcJParmManage().getFuncSwitch()->PirEnable)
        {
            m_vScheduleType.push_back(JST_VDL_PIR_OLD);
        }

        if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
        {
        	m_vScheduleType.push_back(JST_VDL_IO_OLD);
        }

        if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
        {
        	m_vScheduleType.push_back(JST_VDL_SD_OLD);
        }

        if(pIpcJParmManage().getFuncSwitch()->SupportRSD)
        {
        	m_vScheduleType.push_back(JST_VDL_RSD_OLD);
        }

    #if defined(_SUPPORT_INT_V3_)
        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
        {
            m_vScheduleType.push_back(JST_VDL_PID_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
        {
            m_vScheduleType.push_back(JST_VDL_LCD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
        {
            m_vScheduleType.push_back(JST_VDL_SOD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
        {
            m_vScheduleType.push_back(JST_VDL_PD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
        {
            m_vScheduleType.push_back(JST_VDL_FD_OLD);

            if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
            {
                m_vScheduleType.push_back(JST_VDL_FR_OLD);
                m_vScheduleType.push_back(JST_VDL_FATT_OLD);
            }
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
        {
            m_vScheduleType.push_back(JST_VDL_CC_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
        {
            m_vScheduleType.push_back(JST_VDL_CD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
        {
            m_vScheduleType.push_back(JST_VDL_QD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
        {
            m_vScheduleType.push_back(JST_VDL_LPD_OLD);

            if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
            {
                m_vScheduleType.push_back(JST_VDL_LPR_OLD);
            }
        }
    #endif
    #endif
    }

	if(pIpcJParmManage().getFuncSwitch()->DropBoxEnable)
    {
        m_vScheduleType.push_back(JST_CLD_NORMAL_OLD);
        m_vScheduleType.push_back(JST_CLD_MOTION_OLD);

        if(pIpcJParmManage().getFuncSwitch()->PirEnable)
        {
            m_vScheduleType.push_back(JST_CLD_PIR_OLD);
        }

        if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
        {
        	m_vScheduleType.push_back(JST_CLD_IO_OLD);
        }

        if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
        {
        	m_vScheduleType.push_back(JST_CLD_SD_OLD);
        }

        if(pIpcJParmManage().getFuncSwitch()->SupportRSD)
        {
        	m_vScheduleType.push_back(JST_CLD_RSD_OLD);
        }

    #if defined(_SUPPORT_INT_V3_)
        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
        {
            m_vScheduleType.push_back(JST_CLD_PID_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
        {
            m_vScheduleType.push_back(JST_CLD_LCD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
        {
            m_vScheduleType.push_back(JST_CLD_SOD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
        {
            m_vScheduleType.push_back(JST_CLD_PD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
        {
            m_vScheduleType.push_back(JST_CLD_FD_OLD);

            if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
            {
                m_vScheduleType.push_back(JST_CLD_FR_OLD);
                m_vScheduleType.push_back(JST_CLD_FATT_OLD);
            }
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
        {
            m_vScheduleType.push_back(JST_CLD_CC_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
        {
            m_vScheduleType.push_back(JST_CLD_CD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
        {
            m_vScheduleType.push_back(JST_CLD_QD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
        {
            m_vScheduleType.push_back(JST_CLD_LPD_OLD);

            if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
            {
                m_vScheduleType.push_back(JST_CLD_LPR_OLD);
            }
        }
    #endif

	#ifdef _SUPPORT_VIDEO_UPLOAD_
        m_vScheduleType.push_back(JST_CDV_NORMAL_OLD);
        m_vScheduleType.push_back(JST_CDV_MOTION_OLD);

        if(pIpcJParmManage().getFuncSwitch()->PirEnable)
        {
            m_vScheduleType.push_back(JST_CDV_PIR_OLD);
        }

        if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
        {
        	m_vScheduleType.push_back(JST_CDV_IO_OLD);
        }

        if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
        {
        	m_vScheduleType.push_back(JST_CDV_SD_OLD);
        }

        if(pIpcJParmManage().getFuncSwitch()->SupportRSD)
        {
        	m_vScheduleType.push_back(JST_CDV_RSD_OLD);
        }

    #if defined(_SUPPORT_INT_V3_)
        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
        {
            m_vScheduleType.push_back(JST_CDV_PID_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
        {
            m_vScheduleType.push_back(JST_CDV_LCD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
        {
            m_vScheduleType.push_back(JST_CDV_SOD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
        {
            m_vScheduleType.push_back(JST_CDV_PD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
        {
            m_vScheduleType.push_back(JST_CDV_FD_OLD);

            if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
            {
                m_vScheduleType.push_back(JST_CDV_FR_OLD);
                m_vScheduleType.push_back(JST_CDV_FATT_OLD);
            }
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
        {
            m_vScheduleType.push_back(JST_CDV_CC_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
        {
            m_vScheduleType.push_back(JST_CDV_CD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
        {
            m_vScheduleType.push_back(JST_CDV_QD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
        {
            m_vScheduleType.push_back(JST_CDV_LPD_OLD);
            
            if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
            {
                m_vScheduleType.push_back(JST_CDV_LPR_OLD);
            }
        }
    #endif
    #endif
    }

    if(pIpcJParmManage().getFuncSwitch()->SupportImageSearch)
    {
        m_vScheduleType.push_back(JST_CAP_NORMAL_OLD);
        m_vScheduleType.push_back(JST_CAP_MOTION_OLD);

        if(pIpcJParmManage().getFuncSwitch()->PirEnable)
        {
            m_vScheduleType.push_back(JST_CAP_PIR_OLD);
        }

        if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
        {
        	m_vScheduleType.push_back(JST_CAP_IO_OLD);
        }

        if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
        {
        	m_vScheduleType.push_back(JST_CAP_SD_OLD);
		}

		if(pIpcJParmManage().getFuncSwitch()->SupportRSD)
        {
        	m_vScheduleType.push_back(JST_CAP_RSD_OLD);
        }
    }
	
	if(pIpcJParmManage().getFuncSwitch()->FloodLightFlag)
	{
		m_vScheduleType.push_back(JST_FLT_MOTION_OLD);

		if(pIpcJParmManage().getFuncSwitch()->PirEnable)
		{
			m_vScheduleType.push_back(JST_FLT_PIR_OLD);
		}

		if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
		{
			m_vScheduleType.push_back(JST_FLT_IO_OLD);
		}

		if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
		{
			m_vScheduleType.push_back(JST_FLT_SD_OLD);
		}

    #if defined(_SUPPORT_INT_V3_)
        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
        {
            m_vScheduleType.push_back(JST_FLT_PID_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
        {
            m_vScheduleType.push_back(JST_FLT_LCD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
        {
            m_vScheduleType.push_back(JST_FLT_SOD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
        {
            m_vScheduleType.push_back(JST_FLT_PD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
        {
            m_vScheduleType.push_back(JST_FLT_FD_OLD);

            if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
            {
                m_vScheduleType.push_back(JST_FLT_FR_OLD);
                m_vScheduleType.push_back(JST_FLT_FATT_OLD);
            }
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
        {
            m_vScheduleType.push_back(JST_FLT_CC_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
        {
            m_vScheduleType.push_back(JST_FLT_CD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
        {
            m_vScheduleType.push_back(JST_FLT_QD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
        {
            m_vScheduleType.push_back(JST_FLT_LPD_OLD);

            if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
            {
                m_vScheduleType.push_back(JST_FLT_LPR_OLD);
            }
        }
        if(pIpcJParmManage().getFuncSwitch()->SupportRSD)
        {
            m_vScheduleType.push_back(JST_FLT_RSD_OLD);
        }
    #endif
    }

	if(pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
	{
		m_vScheduleType.push_back(JST_SRN_NORMAL_OLD);
		m_vScheduleType.push_back(JST_SRN_MOTION_OLD);

		if(pIpcJParmManage().getFuncSwitch()->PirEnable)
		{
			m_vScheduleType.push_back(JST_SRN_PIR_OLD);
		}

		if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
		{
			m_vScheduleType.push_back(JST_SRN_IO_OLD);
		}

		if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
		{
			m_vScheduleType.push_back(JST_SRN_SD_OLD);
		}

    #if defined(_SUPPORT_INT_V3_)
        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
        {
            m_vScheduleType.push_back(JST_SRN_PID_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
        {
            m_vScheduleType.push_back(JST_SRN_LCD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
        {
            m_vScheduleType.push_back(JST_SRN_SOD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
        {
            m_vScheduleType.push_back(JST_SRN_PD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
        {
            m_vScheduleType.push_back(JST_SRN_FD_OLD);

            if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
            {
                m_vScheduleType.push_back(JST_SRN_FR_OLD);
                m_vScheduleType.push_back(JST_SRN_FATT_OLD);
            }
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
        {
            m_vScheduleType.push_back(JST_SRN_CC_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
        {
            m_vScheduleType.push_back(JST_SRN_CD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
        {
            m_vScheduleType.push_back(JST_SRN_QD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
        {
            m_vScheduleType.push_back(JST_SRN_LPD_OLD);

            if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
            {
                m_vScheduleType.push_back(JST_SRN_LPR_OLD);
            }
        }
        
        if(pIpcJParmManage().getFuncSwitch()->SupportRSD)
        {
            m_vScheduleType.push_back(JST_SRN_RSD_OLD);
        }
    #endif
    }

	if(pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable)
	{
		m_vScheduleType.push_back(JST_EFT_NORMAL_OLD);
		m_vScheduleType.push_back(JST_EFT_MOTION_OLD);

		if(pIpcJParmManage().getFuncSwitch()->PirEnable)
		{
			m_vScheduleType.push_back(JST_EFT_PIR_OLD);
		}

		if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
		{
			m_vScheduleType.push_back(JST_EFT_IO_OLD);
		}

		if(pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
		{
			m_vScheduleType.push_back(JST_EFT_SD_OLD);
		}

    #if defined(_SUPPORT_INT_V3_)
        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
        {
            m_vScheduleType.push_back(JST_EFT_PID_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
        {
            m_vScheduleType.push_back(JST_EFT_LCD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
        {
            m_vScheduleType.push_back(JST_EFT_SOD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
        {
            m_vScheduleType.push_back(JST_EFT_PD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
        {
            m_vScheduleType.push_back(JST_EFT_FD_OLD);

            if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
            {
                m_vScheduleType.push_back(JST_EFT_FR_OLD);
                m_vScheduleType.push_back(JST_EFT_FATT_OLD);
            }
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
        {
            m_vScheduleType.push_back(JST_EFT_CC_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
        {
            m_vScheduleType.push_back(JST_EFT_CD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
        {
            m_vScheduleType.push_back(JST_EFT_QD_OLD);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
        {
            m_vScheduleType.push_back(JST_EFT_LPD_OLD);

            if(pIpcJParmManage().getFuncSwitch()->SupportAIv2Analisys)
            {
                m_vScheduleType.push_back(JST_EFT_LPR_OLD);
            }
        }

        if(pIpcJParmManage().getFuncSwitch()->SupportRSD)
        {
            m_vScheduleType.push_back(JST_EFT_RSD_OLD);
        }
    #endif
    }

	if(pIpcJParmManage().getFuncSwitch()->SupportFullColorMode)
	{
		m_vScheduleType.push_back(JST_FLT_NORMAL_OLD);
		m_vScheduleType.push_back(JST_IMAGE_SET_OLD);
		m_vScheduleType.push_back(JST_IRCUT_MODE_OLD);
	}

	if(pIpcJParmManage().getFuncSwitch()->SupportAIFuncSchedule)
	{
    #ifdef _SUPPORT_INT_V3_
		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
		{
			m_vScheduleType.push_back(JST_FUN_FD_OLD);
		}
		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
		{
			m_vScheduleType.push_back(JST_FUN_PVD_OLD);
		}
		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_PID))
		{
			m_vScheduleType.push_back(JST_FUN_PID_OLD);
		}
		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
		{
			m_vScheduleType.push_back(JST_FUN_LCD_OLD);
		}
		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
		{
			m_vScheduleType.push_back(JST_FUN_SOD_OLD);
		}
		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
		{
			m_vScheduleType.push_back(JST_FUN_CC_OLD);
		}
		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
		{
			m_vScheduleType.push_back(JST_FUN_CD_OLD);
		}
		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
		{
			m_vScheduleType.push_back(JST_FUN_QD_OLD);
		}
		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
		{
			m_vScheduleType.push_back(JST_FUN_LPD_OLD);
		}
		if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_HEATMAP))
		{
			m_vScheduleType.push_back(JST_FUN_HM_OLD);
		}
    #endif
		if(pIpcJParmManage().getFuncSwitch()->SupportRSD)
		{
			m_vScheduleType.push_back(JST_FUN_RSD_OLD);
		}
	}
}

RS_VOID IpcParameter::SyncMapScheduleForDefault()
{
	const RS_S8 *pas8WeekDay[JSW_MAX] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
	boost::shared_ptr<hl::json::document> spcltmpDom(boost::make_shared<hl::json::document>());
	
	m_mapDefaultSchedule.clear();
	
	for(SGVector<unsigned int>::iterator m = m_vScheduleType.begin(); m != m_vScheduleType.end(); m++)
	{
		RS_U32 type = *m;
		std::string strSchedule;

		bool isDBSchedule = (type == JST_REC_FR_OLD || type == JST_CAP_FR_OLD || type == JST_EVT_FR_OLD || type == JST_ALM_FR_OLD || \
					 		 type == JST_ELM_FR_OLD || type == JST_FTP_FR_OLD || type == JST_VDL_FR_OLD || type == JST_CLD_FR_OLD || type == JST_VDL_FR_OLD || \
					 		 type == JST_REC_LPR_OLD || type == JST_CAP_LPR_OLD || type == JST_EVT_LPR_OLD || type == JST_ALM_LPR_OLD || \
					 		 type == JST_ELM_LPR_OLD || type == JST_FTP_LPR_OLD || type == JST_VDL_LPR_OLD || type == JST_CLD_LPR_OLD || type == JST_VDL_LPR_OLD);
		
		bool isFLT = (type == JST_FLT_NORMAL_OLD || type == JST_FLT_MOTION_OLD || type == JST_FLT_IO_OLD || type == JST_FLT_PIR_OLD || \
					  type == JST_FLT_SMART_OLD || type == JST_FLT_SD_OLD  || type == JST_FLT_VT_OLD || type == JST_FLT_PID_OLD || \
					  type == JST_FLT_LCD_OLD || type == JST_FLT_SOD_OLD || type == JST_FLT_PD_OLD || type == JST_FLT_FD_OLD || \
					  type == JST_FLT_CC_OLD || type == JST_FLT_FR_OLD || type == JST_FLT_FATT_OLD || type == JST_FLT_CD_OLD || \
					  type == JST_FLT_QD_OLD || type == JST_FLT_LPD_OLD || type == JST_FLT_LPR_OLD || type == JST_FLT_RSD_OLD);

		bool isEFT = (type == JST_EFT_NORMAL_OLD || type == JST_EFT_MOTION_OLD || type == JST_EFT_IO_OLD || type == JST_EFT_PIR_OLD || \
					  type == JST_EFT_SMART_OLD || type == JST_EFT_SD_OLD  || type == JST_EFT_VT_OLD || type == JST_EFT_PID_OLD || \
					  type == JST_EFT_LCD_OLD || type == JST_EFT_SOD_OLD || type == JST_EFT_PD_OLD || type == JST_EFT_FD_OLD || \
					  type == JST_EFT_CC_OLD || type == JST_EFT_FR_OLD || type == JST_EFT_FATT_OLD || type == JST_EFT_CD_OLD || \
					  type == JST_EFT_QD_OLD || type == JST_EFT_LPD_OLD || type == JST_EFT_LPR_OLD || type == JST_EFT_RSD_OLD);

		bool isSRN = (type == JST_SRN_NORMAL_OLD || type == JST_SRN_MOTION_OLD || type == JST_SRN_IO_OLD || type == JST_SRN_PIR_OLD || \
					  type == JST_SRN_SMART_OLD || type == JST_SRN_SD_OLD || type == JST_SRN_VT_OLD || type == JST_SRN_PID_OLD || \
					  type == JST_SRN_LCD_OLD || type == JST_SRN_SOD_OLD || type == JST_SRN_PD_OLD || type == JST_SRN_FD_OLD || \
					  type == JST_SRN_CC_OLD || type == JST_SRN_FR_OLD || type == JST_SRN_FATT_OLD || type == JST_SRN_CD_OLD || \
					  type == JST_SRN_QD_OLD || type == JST_SRN_LPD_OLD || type == JST_EFT_LPR_OLD || type == JST_SRN_RSD_OLD);

		bool isCAP = (type >= JST_CAP_NORMAL_OLD && type <=JST_CAP_LPR_OLD);

		bool isAIFUNC = (type == JST_FUN_FD_OLD || type == JST_FUN_PVD_OLD || type == JST_FUN_PID_OLD || type == JST_FUN_LCD_OLD || \
					  type == JST_FUN_SOD_OLD || type == JST_FUN_CC_OLD || type == JST_FUN_HM_OLD || type == JST_FUN_CD_OLD || \
					  type == JST_FUN_QD_OLD || type == JST_FUN_LPD_OLD || type == JST_FUN_RSD_OLD);
		
		hl::json::Value objScheduleValue(hl::json::kObjectType);
		objScheduleValue.AddMember("schedule_type", std::string(pas8ScheduleType[type]), spcltmpDom->GetAllocator());
		
		hl::json::Value arrWeekValue(hl::json::kArrayType);
		
		for(RS_U32 day = JSW_SUN; day < JSW_MAX; day++)
		{
			hl::json::Value objWeekDayValue(hl::json::kObjectType);
            objWeekDayValue.AddMember("day", std::string(pas8WeekDay[day]), spcltmpDom->GetAllocator());

            hl::json::Value arrDayValue(hl::json::kArrayType);

            for(RS_U32 halfhour = 0; halfhour < 48; halfhour++)
			{
				if(isDBSchedule)
                {
                	 
                    arrDayValue.PushBack(0, spcltmpDom->GetAllocator());
                }
            	else if(isFLT || isEFT)	
            	{
					
					if(halfhour > 12 && halfhour < 37)
					{
						arrDayValue.PushBack(0, spcltmpDom->GetAllocator());
					}
					else
					{
						arrDayValue.PushBack(1, spcltmpDom->GetAllocator());
					}
					
				}
				else if(isSRN)
                {
                	arrDayValue.PushBack(0, spcltmpDom->GetAllocator());
                }
				else if(isCAP || isAIFUNC)
				{
					arrDayValue.PushBack(0, spcltmpDom->GetAllocator());
				}
                else if(type == JST_IRCUT_MODE_OLD)
                {
					if(halfhour >= 12 && halfhour < 36)
					{
						arrDayValue.PushBack(1, spcltmpDom->GetAllocator());
					}
					else
					{
						arrDayValue.PushBack(0, spcltmpDom->GetAllocator());
					}
                }
            	else
            	{
                	arrDayValue.PushBack(1, spcltmpDom->GetAllocator());
				}
			}

			objWeekDayValue.AddMember("time", arrDayValue, spcltmpDom->GetAllocator());
            arrWeekValue.PushBack(objWeekDayValue, spcltmpDom->GetAllocator());
		}

		objScheduleValue.AddMember("week", arrWeekValue, spcltmpDom->GetAllocator());

		strSchedule = convertToString(objScheduleValue);
		m_mapDefaultSchedule.insert(type, strSchedule);
	}
}

RS_VOID IpcParameter::SyncMapScheduleForCheck(RS_S32 enType)
{
	/* 
 
 
	*/
	
	SGMap<unsigned int, SGVector<unsigned int>> mapWeekSchedule;
	SGVector<unsigned int> vTimeSchedule(48);
	RS_U8 u8ScheduleParam[8][48] = {0};
	
	if(enType == JST_MAX_OLD)
	{
		m_mapCheckSchedule.clear();

		for(SGVector<unsigned int>::iterator m = m_vScheduleType.begin(); m != m_vScheduleType.end(); m++)
		{
			GetScheduleParameter((JsonScheduleTypeOld)*m, u8ScheduleParam);
			
			mapWeekSchedule.clear();
			
			for(RS_S32 day = JSW_SUN; day < JSW_MAX; day++)
			{
				vTimeSchedule.clear();
				
				for(RS_S32 halfhour = 0; halfhour < 48; halfhour++)
				{
					vTimeSchedule.push_back(u8ScheduleParam[day][halfhour]);				
				}
				
				mapWeekSchedule.insert(day, vTimeSchedule);
			}
			
			m_mapCheckSchedule.insert(*m, mapWeekSchedule);
		}
	}
	else
	{
		GetScheduleParameter((JsonScheduleTypeOld)enType, u8ScheduleParam);
		
		mapWeekSchedule.clear();

		for(RS_S32 day = JSW_SUN; day < JSW_MAX; day++)
		{
			vTimeSchedule.clear();
			
			for(RS_S32 halfhour = 0; halfhour < 48; halfhour++)
			{
				vTimeSchedule.push_back(u8ScheduleParam[day][halfhour]);				
			}
			
			mapWeekSchedule.insert(day, vTimeSchedule);
		}
		
		m_mapCheckSchedule[enType] = mapWeekSchedule;
	}
}

RS_U32 IpcParameter::chkSupportsch(unsigned int type)
{
	if(m_vScheduleType.empty())
	{
		return 0;
	}

	if(!m_vScheduleType.contains(type))
	{	
		return 0;
	}

	return 1;
}


RS_U32 IpcParameter::processScheduleCheck(unsigned int type)
{
	if(m_mapCheckSchedule.empty() || m_mapCheckSchedule[type].empty())
	{
		return 0;
	}

    RS_S32 as32WeekIndex = 0;
    DateTime_t stDateTime = SysTimeManage::GetSysTime();

    if((stDateTime.week > 0) && (stDateTime.week < 7))
    {
        as32WeekIndex = stDateTime.week;
    }

	
	if(!m_mapCheckSchedule.count(type))
	{
		return 0;
	}

    RS_U32 u32HalfHourIndex = (stDateTime.minute / 30) ? (2 * stDateTime.hour + 1) : 2 * stDateTime.hour;

	SGVector<unsigned int> vTimeSchedule = m_mapCheckSchedule[type][as32WeekIndex];
	
    return vTimeSchedule.at(u32HalfHourIndex);
}

RS_U32 IpcParameter::GetTimeScheduleVaule(JsonScheduleTypeOld enScheduleType)
{
	unsigned int u32ScheduleType = (unsigned int)enScheduleType;
	
    return 0;//ipccommon::paramter::schedule_censor::check_schedule(u32ScheduleType);
}

std::string IpcParameter::GetJsonParamTypeValue(const JsonParamTypeOld_E type)
{
    return std::string(pcs8JsonParamIndex[type]);
}

RS_VOID IpcParameter::GetParameter(const JsonParamTypeOld_E type, hl::json::document &param_without_key)
{
    if(type >= JPT_MAX_OLD)
    {
        DEBUG("error json param type: %d ...", type);
        return;
    }

    boost::shared_ptr<hl::json::document> spcltmpDom(boost::make_shared<hl::json::document>());
    GetParameter(spcltmpDom);
	if(spcltmpDom->IsObject())
	{
	    BOOST_AUTO(iter_type, spcltmpDom->FindMember(pcs8JsonParamIndex[type]));
	    if((iter_type != spcltmpDom->MemberEnd()) && (iter_type->value.IsArray() || iter_type->value.IsObject()))
	    {
	        if(iter_type->value.IsArray())
	        {
	            param_without_key.SetArray();
	        }
	        else
	        {
	            param_without_key.SetObject();
	        }

	        param_without_key.CopyFrom(iter_type->value, param_without_key.GetAllocator());
	    }
	}
}

RS_VOID IpcParameter::GetParameter(const JsonParamTypeOld_E type, boost::shared_ptr<hl::json::document> &param_with_key)
{
    if(type >= JPT_MAX_OLD)
    {
        DEBUG("error json param type: %d ...", type);
        return;
    }

    param_with_key->SetObject();

    boost::shared_ptr<hl::json::document> spcltmpDom(boost::make_shared<hl::json::document>());
    GetParameter(spcltmpDom);
	if(spcltmpDom->IsObject())
	{
	    BOOST_AUTO(iter_type, spcltmpDom->FindMember(pcs8JsonParamIndex[type]));
	    if((iter_type != spcltmpDom->MemberEnd()) && (iter_type->value.IsArray() || iter_type->value.IsObject()))
	    {
	        hl::json::Value param_info;
	        if(iter_type->value.IsArray())
	        {
	            param_info.SetArray();
	        }
	        else
	        {
	            param_info.SetObject();
	        }

	        param_info.CopyFrom(iter_type->value, param_with_key->GetAllocator());
	        param_with_key->AddMember(rapidjson::GenericStringRef<char>(pcs8JsonParamIndex[type]), param_info, param_with_key->GetAllocator());
	    }
	}
}

RS_VOID IpcParameter::GetParameter(boost::shared_ptr<hl::json::document> &all_param)
{
    all_param->SetObject();

    pthread_rwlock_rdlock(&m_paraJsonLock);
	std::string srjRsIpcParam;
	rsParamManage::Instance()->GetJsParamter(srjRsIpcParam);
    if((strlen("{}") + 1) < (unsigned int)srjRsIpcParam.size())
    {
    	m_vcjRsIpcParam.resize(srjRsIpcParam.size() + 1);
		rs_memcpy_s(m_vcjRsIpcParam.data(), m_vcjRsIpcParam.size(), srjRsIpcParam.data(), srjRsIpcParam.size());
        all_param->Parse(m_vcjRsIpcParam.data());
    }
    pthread_rwlock_unlock(&m_paraJsonLock);
}

 
RS_VOID IpcParameter::InitJsonParamrToStructParam(JsonParamTypeOld_E eType)
{
	switch(eType)
	{
	#if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__)|| defined(__PLATFORM_AX620__)
		case JPT_CROWDAREA_OLD:
		{
			if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
			{
				const RS_S8 *s8RuleNumName[] = {"RuleNo1", "RuleNo2", "RuleNo3", "RuleNo4"};

				hl::json::document jsobjCDParam;
				jsobjCDParam.SetObject();
				CDQDParamOld_t stCDParam = {0};
				
				GetParameter(JPT_CROWDAREA_OLD, jsobjCDParam);

				if((jsobjCDParam.HasMember("ChnSwitch")) && (jsobjCDParam["ChnSwitch"].IsInt()))
				{
					stCDParam.ChnSwitch = jsobjCDParam["ChnSwitch"].GetInt();
				}

				if((jsobjCDParam.HasMember("Sensitive")) && (jsobjCDParam["Sensitive"].IsInt()))
				{
					stCDParam.Sensitive = jsobjCDParam["Sensitive"].GetInt();
				}
				
				if((jsobjCDParam.HasMember("IVALines")) && (jsobjCDParam["IVALines"].IsInt()))
				{
					stCDParam.IVALines = jsobjCDParam["IVALines"].GetInt();
				}

				if((jsobjCDParam.HasMember("DrawLineEnable")) && (jsobjCDParam["DrawLineEnable"].IsInt()))
				{
					stCDParam.DrawLineEnable = jsobjCDParam["DrawLineEnable"].GetInt();
				}

				if((jsobjCDParam.HasMember("MaxPixel")) && (jsobjCDParam["MaxPixel"].IsInt()))
				{
					stCDParam.MaxPixel = jsobjCDParam["MaxPixel"].GetInt();
				}

				if((jsobjCDParam.HasMember("MinPixel")) && (jsobjCDParam["MinPixel"].IsInt()))
				{
					stCDParam.MinPixel = jsobjCDParam["MinPixel"].GetInt();
				}

				if((jsobjCDParam.HasMember("MaxDetNum")) && (jsobjCDParam["MaxDetNum"].IsInt()))
				{
					stCDParam.MaxDetNum = jsobjCDParam["MaxDetNum"].GetInt();
				}

				if((jsobjCDParam.HasMember("Scene")) && (jsobjCDParam["Scene"].IsInt()))
				{
					stCDParam.Scene = jsobjCDParam["Scene"].GetInt();
				}

				if((jsobjCDParam.HasMember("RuleInfo")) && (jsobjCDParam["RuleInfo"].IsArray()))
				{
						hl::json::Value &arrRuleInfo = jsobjCDParam["RuleInfo"];

					for(RS_U32 i = 0; i < arrRuleInfo.Size(); i++)
					{
						const hl::json::Value &jsRuleInfo = arrRuleInfo[i];

						if((jsRuleInfo.HasMember(std::string(s8RuleNumName[i]))) && (jsRuleInfo[std::string(s8RuleNumName[i])].IsObject()))
						{
							hl::json::Value objRule(hl::json::kObjectType);
							objRule.CopyFrom(jsRuleInfo[std::string(s8RuleNumName[i])], jsobjCDParam.GetAllocator());

							if((objRule.HasMember("RuleSwitch")) && (objRule["RuleSwitch"].IsInt()))
							{
								RS_S32 s32RuleSwitch = objRule["RuleSwitch"].GetInt();

								if(s32RuleSwitch)
								{
									SET_BIT(&stCDParam.RuleSwitch, i);
								}
								else
								{
									CLR_BIT(&stCDParam.RuleSwitch, i);
								}
							}

							if((objRule.HasMember("RuleLine")) && (objRule["RuleLine"].IsArray()))
							{
								const hl::json::Value &arrRuleLine = objRule["RuleLine"];

								for(RS_U32 j = 0; j < CD_RULE_POINTS; j++)
								{
									stCDParam.RuleLine[i * CD_RULE_POINTS + j].x = arrRuleLine[2*j].GetInt();
									stCDParam.RuleLine[i * CD_RULE_POINTS + j].y = arrRuleLine[2*j+1].GetInt();
								}
							}
						}
					}
				}
				
				if (jsobjCDParam.HasMember("AlarmOut") && jsobjCDParam["AlarmOut"].IsArray())
		        {
		        	hl::json::Value arrAlarmOut(hl::json::kArrayType);
		        	arrAlarmOut.CopyFrom(jsobjCDParam["AlarmOut"], jsobjCDParam.GetAllocator());

		        	for(RS_U32 i = 0; i < arrAlarmOut.Size(); i++)
					{
		            	stCDParam.AlarmOutManager[i] = arrAlarmOut[i].GetInt();
					}
		        }
		        
				if((jsobjCDParam.HasMember("LatchTime")) && (jsobjCDParam["LatchTime"].IsInt()))
				{
					stCDParam.AlarmOutTime = jsobjCDParam["LatchTime"].GetInt();
				}

				if((jsobjCDParam.HasMember("RecordSwitch")) && (jsobjCDParam["RecordSwitch"].IsInt()))
				{
					stCDParam.RecordSwitch = jsobjCDParam["RecordSwitch"].GetInt();
				}

				if((jsobjCDParam.HasMember("RecordPostTime")) && (jsobjCDParam["RecordPostTime"].IsInt()))
				{
					stCDParam.RecordDelayTime = jsobjCDParam["RecordPostTime"].GetInt();
				}

				if((jsobjCDParam.HasMember("EmailSwitch")) && (jsobjCDParam["EmailSwitch"].IsInt()))
				{
					stCDParam.EmailLink = jsobjCDParam["EmailSwitch"].GetInt();
				}

				if((jsobjCDParam.HasMember("FTPPicSwitch")) && (jsobjCDParam["FTPPicSwitch"].IsInt()))
				{
					stCDParam.FtpUploadSwitch = jsobjCDParam["FTPPicSwitch"].GetInt();
				}

				if((jsobjCDParam.HasMember("FTPVdSwitch")) && (jsobjCDParam["FTPVdSwitch"].IsInt()))
				{
					stCDParam.FtpVdUploadSwitch = jsobjCDParam["FTPVdSwitch"].GetInt();
				}

				if((jsobjCDParam.HasMember("CloudPicSwitch")) && (jsobjCDParam["CloudPicSwitch"].IsInt()))
				{
					stCDParam.CloudSwitch = jsobjCDParam["CloudPicSwitch"].GetInt();
				}

				if((jsobjCDParam.HasMember("CloudVdSwitch")) && (jsobjCDParam["CloudVdSwitch"].IsInt()))
				{
					stCDParam.CloudVdSwitch = jsobjCDParam["CloudVdSwitch"].GetInt();
				}
				
				if((jsobjCDParam.HasMember("PushSwitch")) && (jsobjCDParam["PushSwitch"].IsInt()))
				{
					stCDParam.PushSwitch = jsobjCDParam["PushSwitch"].GetInt();
				}

				if((jsobjCDParam.HasMember("DeterrenceLinkSwitch")) && (jsobjCDParam["DeterrenceLinkSwitch"].IsInt()))
				{
					stCDParam.DeterrenceLinkSwitch = jsobjCDParam["DeterrenceLinkSwitch"].GetInt();
				}
				
				rs_memcpy_s(m_pstCDParam, sizeof(CDQDParamOld_t), &stCDParam, sizeof(CDQDParamOld_t));
			}
		}
			break;
		case JPT_CROWDQUE_OLD:
		{
			if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
			{
				const RS_S8 *s8RuleNumName[] = {"RuleNo1", "RuleNo2", "RuleNo3", "RuleNo4"};

				hl::json::document jsobjQDParam;
				jsobjQDParam.SetObject();
				CDQDParamOld_t stQDParam = {0};
				
				GetParameter(JPT_CROWDQUE_OLD, jsobjQDParam);

				if((jsobjQDParam.HasMember("ChnSwitch")) && (jsobjQDParam["ChnSwitch"].IsInt()))
				{
					stQDParam.ChnSwitch = jsobjQDParam["ChnSwitch"].GetInt();
				}

				if((jsobjQDParam.HasMember("Sensitive")) && (jsobjQDParam["Sensitive"].IsInt()))
				{
					stQDParam.Sensitive = jsobjQDParam["Sensitive"].GetInt();
				}
				
				if((jsobjQDParam.HasMember("IVALines")) && (jsobjQDParam["IVALines"].IsInt()))
				{
					stQDParam.IVALines = jsobjQDParam["IVALines"].GetInt();
				}

				if((jsobjQDParam.HasMember("DrawLineEnable")) && (jsobjQDParam["DrawLineEnable"].IsInt()))
				{
					stQDParam.DrawLineEnable = jsobjQDParam["DrawLineEnable"].GetInt();
				}
				
				if((jsobjQDParam.HasMember("MaxProTime")) && (jsobjQDParam["MaxProTime"].IsInt()))
				{
					stQDParam.MaxProTime = jsobjQDParam["MaxProTime"].GetInt();
				}

				if((jsobjQDParam.HasMember("MaxPixel")) && (jsobjQDParam["MaxPixel"].IsInt()))
				{
					stQDParam.MaxPixel = jsobjQDParam["MaxPixel"].GetInt();
				}

				if((jsobjQDParam.HasMember("MinPixel")) && (jsobjQDParam["MinPixel"].IsInt()))
				{
					stQDParam.MinPixel = jsobjQDParam["MinPixel"].GetInt();
				}

				if((jsobjQDParam.HasMember("MaxDetNum")) && (jsobjQDParam["MaxDetNum"].IsInt()))
				{
					stQDParam.MaxDetNum = jsobjQDParam["MaxDetNum"].GetInt();
				}

				if((jsobjQDParam.HasMember("Scene")) && (jsobjQDParam["Scene"].IsInt()))
				{
					stQDParam.Scene = jsobjQDParam["Scene"].GetInt();
				}

				if((jsobjQDParam.HasMember("RuleInfo")) && (jsobjQDParam["RuleInfo"].IsArray()))
				{
						hl::json::Value &arrRuleInfo = jsobjQDParam["RuleInfo"];

					for(RS_U32 i = 0; i < arrRuleInfo.Size(); i++)
					{
						const hl::json::Value &jsRuleInfo = arrRuleInfo[i];

						if((jsRuleInfo.HasMember(std::string(s8RuleNumName[i]))) && (jsRuleInfo[std::string(s8RuleNumName[i])].IsObject()))
						{
							hl::json::Value objRule(hl::json::kObjectType);
							objRule.CopyFrom(jsRuleInfo[std::string(s8RuleNumName[i])], jsobjQDParam.GetAllocator());

							if((objRule.HasMember("RuleSwitch")) && (objRule["RuleSwitch"].IsInt()))
							{
								RS_S32 s32RuleSwitch = objRule["RuleSwitch"].GetInt();

								if(s32RuleSwitch)
								{
									SET_BIT(&stQDParam.RuleSwitch, i);
								}
								else
								{
									CLR_BIT(&stQDParam.RuleSwitch, i);
								}
							}

							if((objRule.HasMember("RuleLine")) && (objRule["RuleLine"].IsArray()))
							{
								const hl::json::Value &arrRuleLine = objRule["RuleLine"];

								for(RS_U32 j = 0; j < QD_RULE_POINTS; j++)
								{
									stQDParam.RuleLine[i * QD_RULE_POINTS + j].x = arrRuleLine[2*j].GetInt();
									stQDParam.RuleLine[i * QD_RULE_POINTS + j].y = arrRuleLine[2*j+1].GetInt();
								}
							}
						}
					}
				}
				
				if (jsobjQDParam.HasMember("AlarmOut") && jsobjQDParam["AlarmOut"].IsArray())
		        {
		        	hl::json::Value arrAlarmOut(hl::json::kArrayType);
		        	arrAlarmOut.CopyFrom(jsobjQDParam["AlarmOut"], jsobjQDParam.GetAllocator());

		        	for(RS_U32 i = 0; i < arrAlarmOut.Size(); i++)
					{
		            	stQDParam.AlarmOutManager[i] = arrAlarmOut[i].GetInt();
					}
		        }
		        
				if((jsobjQDParam.HasMember("LatchTime")) && (jsobjQDParam["LatchTime"].IsInt()))
				{
					stQDParam.AlarmOutTime = jsobjQDParam["LatchTime"].GetInt();
				}

				if((jsobjQDParam.HasMember("RecordSwitch")) && (jsobjQDParam["RecordSwitch"].IsInt()))
				{
					stQDParam.RecordSwitch = jsobjQDParam["RecordSwitch"].GetInt();
				}

				if((jsobjQDParam.HasMember("RecordPostTime")) && (jsobjQDParam["RecordPostTime"].IsInt()))
				{
					stQDParam.RecordDelayTime = jsobjQDParam["RecordPostTime"].GetInt();
				}

				if((jsobjQDParam.HasMember("EmailSwitch")) && (jsobjQDParam["EmailSwitch"].IsInt()))
				{
					stQDParam.EmailLink = jsobjQDParam["EmailSwitch"].GetInt();
				}

				if((jsobjQDParam.HasMember("FTPPicSwitch")) && (jsobjQDParam["FTPPicSwitch"].IsInt()))
				{
					stQDParam.FtpUploadSwitch = jsobjQDParam["FTPPicSwitch"].GetInt();
				}

				if((jsobjQDParam.HasMember("FTPVdSwitch")) && (jsobjQDParam["FTPVdSwitch"].IsInt()))
				{
					stQDParam.FtpVdUploadSwitch = jsobjQDParam["FTPVdSwitch"].GetInt();
				}
				
				if((jsobjQDParam.HasMember("CloudPicSwitch")) && (jsobjQDParam["CloudPicSwitch"].IsInt()))
				{
					stQDParam.CloudSwitch = jsobjQDParam["CloudPicSwitch"].GetInt();
				}

				if((jsobjQDParam.HasMember("CloudVdSwitch")) && (jsobjQDParam["CloudVdSwitch"].IsInt()))
				{
					stQDParam.CloudVdSwitch = jsobjQDParam["CloudVdSwitch"].GetInt();
				}
				
				if((jsobjQDParam.HasMember("PushSwitch")) && (jsobjQDParam["PushSwitch"].IsInt()))
				{
					stQDParam.PushSwitch = jsobjQDParam["PushSwitch"].GetInt();
				}

				if((jsobjQDParam.HasMember("DeterrenceLinkSwitch")) && (jsobjQDParam["DeterrenceLinkSwitch"].IsInt()))
				{
					stQDParam.DeterrenceLinkSwitch = jsobjQDParam["DeterrenceLinkSwitch"].GetInt();
				}

				rs_memcpy_s(m_pstQDParam, sizeof(CDQDParamOld_t), &stQDParam, sizeof(CDQDParamOld_t));
			}
		}
			break;
		case JPT_LPD_OLD:
		{
			if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
			{
				const RS_S8 *s8RuleNumName[] = {"RuleNo1", "RuleNo2", "RuleNo3", "RuleNo4"};

				hl::json::document jsobjLPDParam;
				jsobjLPDParam.SetObject();
				LPDParamOld_t stLPDParam = {0};
				
				GetParameter(JPT_LPD_OLD, jsobjLPDParam);

				if((jsobjLPDParam.HasMember("ChnSwitch")) && (jsobjLPDParam["ChnSwitch"].IsInt()))
				{
					stLPDParam.ChnSwitch = jsobjLPDParam["ChnSwitch"].GetInt();
				}

				if (jsobjLPDParam.HasMember("AlarmOut") && jsobjLPDParam["AlarmOut"].IsArray())
		        {
		        	hl::json::Value arrAlarmOut(hl::json::kArrayType);
		        	arrAlarmOut.CopyFrom(jsobjLPDParam["AlarmOut"], jsobjLPDParam.GetAllocator());

		        	for(RS_U32 i = 0; i < arrAlarmOut.Size(); i++)
					{
		            	stLPDParam.AlarmOutManager[i] = arrAlarmOut[i].GetInt();
					}
		        }

				if((jsobjLPDParam.HasMember("AlarmOutTime")) && (jsobjLPDParam["AlarmOutTime"].IsInt()))
				{
					stLPDParam.AlarmOutTime = jsobjLPDParam["AlarmOutTime"].GetInt();
				}

				if((jsobjLPDParam.HasMember("RecordSwitch")) && (jsobjLPDParam["RecordSwitch"].IsInt()))
				{
					stLPDParam.RecordSwitch = jsobjLPDParam["RecordSwitch"].GetInt();
				}

				if((jsobjLPDParam.HasMember("RecordDelayTime")) && (jsobjLPDParam["RecordDelayTime"].IsInt()))
				{
					stLPDParam.RecordDelayTime = jsobjLPDParam["RecordDelayTime"].GetInt();
				}

				if((jsobjLPDParam.HasMember("EmailSwitch")) && (jsobjLPDParam["EmailSwitch"].IsInt()))
				{
					stLPDParam.EmailSwitch = jsobjLPDParam["EmailSwitch"].GetInt();
				}

				if((jsobjLPDParam.HasMember("FtpPicSwitch")) && (jsobjLPDParam["FtpPicSwitch"].IsInt()))
				{
					stLPDParam.FtpPicSwitch = jsobjLPDParam["FtpPicSwitch"].GetInt();
				}

				if((jsobjLPDParam.HasMember("FtpVdSwitch")) && (jsobjLPDParam["FtpVdSwitch"].IsInt()))
				{
					stLPDParam.FtpVdSwitch = jsobjLPDParam["FtpVdSwitch"].GetInt();
				}

				if((jsobjLPDParam.HasMember("CloudPicSwitch")) && (jsobjLPDParam["CloudPicSwitch"].IsInt()))
				{
					stLPDParam.CloudPicSwitch = jsobjLPDParam["CloudPicSwitch"].GetInt();
				}

				if((jsobjLPDParam.HasMember("CloudVdSwitch")) && (jsobjLPDParam["CloudVdSwitch"].IsInt()))
				{
					stLPDParam.CloudVdSwitch = jsobjLPDParam["CloudVdSwitch"].GetInt();
				}

				if((jsobjLPDParam.HasMember("DeterrenceLinkSwitch")) && (jsobjLPDParam["DeterrenceLinkSwitch"].IsInt()))
				{
					stLPDParam.DeterrenceLinkSwitch = jsobjLPDParam["DeterrenceLinkSwitch"].GetInt();
				}

				if((jsobjLPDParam.HasMember("SnapInterval")) && (jsobjLPDParam["SnapInterval"].IsInt()))
				{
					stLPDParam.SnapInterval = jsobjLPDParam["SnapInterval"].GetInt();
				}

				if((jsobjLPDParam.HasMember("DetectMode")) && (jsobjLPDParam["DetectMode"].IsInt()))
				{
					stLPDParam.DetectMode = jsobjLPDParam["DetectMode"].GetInt();
				}

				if((jsobjLPDParam.HasMember("Sensitive")) && (jsobjLPDParam["Sensitive"].IsInt()))
				{
					stLPDParam.Sensitive = jsobjLPDParam["Sensitive"].GetInt();
				}

				if((jsobjLPDParam.HasMember("DrawLineSwitch")) && (jsobjLPDParam["DrawLineSwitch"].IsInt()))
				{
					stLPDParam.DrawLineSwitch = jsobjLPDParam["DrawLineSwitch"].GetInt();
				}

				if((jsobjLPDParam.HasMember("SnapModel")) && (jsobjLPDParam["SnapModel"].IsInt()))
				{
					stLPDParam.SnapModel = jsobjLPDParam["SnapModel"].GetInt();
				}

				if((jsobjLPDParam.HasMember("SnapFrameNum")) && (jsobjLPDParam["SnapFrameNum"].IsInt()))
				{
					stLPDParam.SnapFrameNum = jsobjLPDParam["SnapFrameNum"].GetInt();
				}

				if((jsobjLPDParam.HasMember("MaxPixel")) && (jsobjLPDParam["MaxPixel"].IsInt()))
				{
					stLPDParam.MaxPixel = jsobjLPDParam["MaxPixel"].GetInt();
				}

				if((jsobjLPDParam.HasMember("MinPixel")) && (jsobjLPDParam["MinPixel"].IsInt()))
				{
					stLPDParam.MinPixel = jsobjLPDParam["MinPixel"].GetInt();
				}

				if((jsobjLPDParam.HasMember("DetectRange")) && (jsobjLPDParam["DetectRange"].IsInt()))
				{
					stLPDParam.DetectRange = jsobjLPDParam["DetectRange"].GetInt();
				}

				if((jsobjLPDParam.HasMember("DetectType")) && (jsobjLPDParam["DetectType"].IsInt()))
				{
					stLPDParam.DetectType = jsobjLPDParam["DetectType"].GetInt();
				}

				if((jsobjLPDParam.HasMember("LPDEnhance")) && (jsobjLPDParam["LPDEnhance"].IsInt()))
				{
					stLPDParam.LPDEnhance = jsobjLPDParam["LPDEnhance"].GetInt();
				}

				if((jsobjLPDParam.HasMember("DayEnhanceLevel")) && (jsobjLPDParam["DayEnhanceLevel"].IsInt()))
				{
					stLPDParam.DayEnhanceLevel = jsobjLPDParam["DayEnhanceLevel"].GetInt();
				}
				else
				{
					#ifdef __PLATFORM_NT9852X__
					stLPDParam.DayEnhanceLevel = 60;
					#elif __PLATFORM_AX620__
					stLPDParam.DayEnhanceLevel = 36;
					#else
					stLPDParam.DayEnhanceLevel = 220;
					#endif
				}

				if((jsobjLPDParam.HasMember("NightEnhanceLevel")) && (jsobjLPDParam["NightEnhanceLevel"].IsInt()))
				{
					stLPDParam.NightEnhanceLevel = jsobjLPDParam["NightEnhanceLevel"].GetInt();
				}
				else
				{
					#ifdef __PLATFORM_NT9852X__
					stLPDParam.NightEnhanceLevel = 50;
					#else
					stLPDParam.NightEnhanceLevel = 99;
					#endif
				}

				if((jsobjLPDParam.HasMember("RuleInfo")) && (jsobjLPDParam["RuleInfo"].IsArray()))
				{
						hl::json::Value &arrRuleInfo = jsobjLPDParam["RuleInfo"];

					for(RS_U32 i = 0; i < arrRuleInfo.Size(); i++)
					{
						const hl::json::Value &jsRuleInfo = arrRuleInfo[i];

						if((jsRuleInfo.HasMember(std::string(s8RuleNumName[i]))) && (jsRuleInfo[std::string(s8RuleNumName[i])].IsObject()))
						{
							hl::json::Value objRule(hl::json::kObjectType);
							objRule.CopyFrom(jsRuleInfo[std::string(s8RuleNumName[i])], jsobjLPDParam.GetAllocator());

							if((objRule.HasMember("RuleSwitch")) && (objRule["RuleSwitch"].IsInt()))
							{
								RS_S32 s32RuleSwitch = objRule["RuleSwitch"].GetInt();

								if(s32RuleSwitch)
								{
									SET_BIT(&stLPDParam.RuleSwitch, i);
								}
								else
								{
									CLR_BIT(&stLPDParam.RuleSwitch, i);
								}
							}
							if((objRule.HasMember("RuleLine")) && (objRule["RuleLine"].IsArray()))
							{
								const hl::json::Value &arrRuleLine = objRule["RuleLine"];

								for(RS_U32 j = 0; j < 4; j++)
								{
									stLPDParam.RuleLine[i * 4 + j].x = arrRuleLine[2*j].GetInt();
									stLPDParam.RuleLine[i * 4 + j].y = arrRuleLine[2*j+1].GetInt();
								}
							}
						}
					}
				}
				
				rs_memcpy_s(m_pstLPDParam, sizeof(LPDParamOld_t), &stLPDParam, sizeof(LPDParamOld_t));
			}
		}
			break;
	#endif
	#ifdef _SUPPORT_AUDIODETECTION_
		case JPT_RSD_OLD:
		{
			if(pIpcJParmManage().getFuncSwitch()->SupportRSD)
			{
				hl::json::document jsobjRSDParam;
				jsobjRSDParam.SetObject();
				RSDParamOld_t stRSDParam = {0};
				
				GetParameter(JPT_RSD_OLD, jsobjRSDParam);

				if((jsobjRSDParam.HasMember("ChnSwitch")) && (jsobjRSDParam["ChnSwitch"].IsInt()))
				{
					stRSDParam.ChnSwitch = jsobjRSDParam["ChnSwitch"].GetInt();
				}

				if (jsobjRSDParam.HasMember("AlarmOut") && jsobjRSDParam["AlarmOut"].IsArray())
		        {
		        	hl::json::Value arrAlarmOut(hl::json::kArrayType);
		        	arrAlarmOut.CopyFrom(jsobjRSDParam["AlarmOut"], jsobjRSDParam.GetAllocator());

		        	for(RS_U32 i = 0; i < arrAlarmOut.Size(); i++)
					{
		            	stRSDParam.AlarmOutManager[i] = arrAlarmOut[i].GetInt();
					}
		        }

				if((jsobjRSDParam.HasMember("AlarmOutTime")) && (jsobjRSDParam["AlarmOutTime"].IsInt()))
				{
					stRSDParam.AlarmOutTime = jsobjRSDParam["AlarmOutTime"].GetInt();
				}

				if((jsobjRSDParam.HasMember("RecordSwitch")) && (jsobjRSDParam["RecordSwitch"].IsInt()))
				{
					stRSDParam.RecordSwitch = jsobjRSDParam["RecordSwitch"].GetInt();
				}

				if((jsobjRSDParam.HasMember("RecordDelayTime")) && (jsobjRSDParam["RecordDelayTime"].IsInt()))
				{
					stRSDParam.RecordDelayTime = jsobjRSDParam["RecordDelayTime"].GetInt();
				}

				if((jsobjRSDParam.HasMember("EmailSwitch")) && (jsobjRSDParam["EmailSwitch"].IsInt()))
				{
					stRSDParam.EmailSwitch = jsobjRSDParam["EmailSwitch"].GetInt();
				}

				if((jsobjRSDParam.HasMember("FtpPicSwitch")) && (jsobjRSDParam["FtpPicSwitch"].IsInt()))
				{
					stRSDParam.FtpPicSwitch = jsobjRSDParam["FtpPicSwitch"].GetInt();
				}

				if((jsobjRSDParam.HasMember("FtpVdSwitch")) && (jsobjRSDParam["FtpVdSwitch"].IsInt()))
				{
					stRSDParam.FtpVdSwitch = jsobjRSDParam["FtpVdSwitch"].GetInt();
				}

				if((jsobjRSDParam.HasMember("CloudPicSwitch")) && (jsobjRSDParam["CloudPicSwitch"].IsInt()))
				{
					stRSDParam.CloudPicSwitch = jsobjRSDParam["CloudPicSwitch"].GetInt();
				}

				if((jsobjRSDParam.HasMember("CloudVdSwitch")) && (jsobjRSDParam["CloudVdSwitch"].IsInt()))
				{
					stRSDParam.CloudVdSwitch = jsobjRSDParam["CloudVdSwitch"].GetInt();
				}

				if((jsobjRSDParam.HasMember("DeterrenceLinkSwitch")) && (jsobjRSDParam["DeterrenceLinkSwitch"].IsInt()))
				{
					stRSDParam.DeterrenceLinkSwitch = jsobjRSDParam["DeterrenceLinkSwitch"].GetInt();
				}
				
				if((jsobjRSDParam.HasMember("Sensitive")) && (jsobjRSDParam["Sensitive"].IsInt()))
				{
					stRSDParam.Sensitive = jsobjRSDParam["Sensitive"].GetInt();
				}

				if((jsobjRSDParam.HasMember("DetectType")) && (jsobjRSDParam["DetectType"].IsInt()))
				{
					stRSDParam.DetectType = jsobjRSDParam["DetectType"].GetInt();
				}
				
				rs_memcpy_s(m_pstRSDParam, sizeof(RSDParamOld_t), &stRSDParam, sizeof(RSDParamOld_t));
			}
		}
			break;
	#endif
		case JPT_USERLOGININFO_OLD:
		{
			hl::json::document jsobjUserInfo;
			GetParameter(JPT_USERLOGININFO_OLD, jsobjUserInfo);
			string transfer;
			const RS_S8 *pcs8UserIndex[] = 
			{
			    "ADMIN",
			    "USER1",
			    "USER2",
			    "USER3",
			    "USER4",
				"USER5",
				"USER6"
			};
				
			for(int i = 0;i < MAX_USER_NUM ;i++)
			{
				if(jsobjUserInfo.HasMember(pcs8UserIndex[i]) && jsobjUserInfo[pcs8UserIndex[i]].IsObject())
				{
					const hl::json::Value &objUserInfo = jsobjUserInfo[pcs8UserIndex[i]];

					if(objUserInfo.HasMember("LoginNum") && objUserInfo["LoginNum"].IsInt())
					{
						m_pstUserInfo[i].LoginNum = objUserInfo["LoginNum"].GetInt();
					}
					const hl::json::Value &arrLoginInfo = objUserInfo["LoginInfo"];
					for(int j = 0;j < arrLoginInfo.Size() ;j++)
					{
						const hl::json::Value &objLoginInfo = arrLoginInfo[j];
						if(objLoginInfo.HasMember("LoginIp") && objLoginInfo["LoginIp"].IsString())
						{
							transfer = objLoginInfo["LoginIp"].GetString();
							rs_memcpy_s(m_pstUserInfo[i].LoginInfo[j].LoginIPAddr, sizeof(m_pstUserInfo[i].LoginInfo[j].LoginIPAddr), \
										transfer.c_str(), sizeof(m_pstUserInfo[i].LoginInfo[j].LoginIPAddr));
						}
						if(objLoginInfo.HasMember("Time") && objLoginInfo["Time"].IsString())
						{
							transfer = objLoginInfo["Time"].GetString();
							rs_memcpy_s(m_pstUserInfo[i].LoginInfo[j].Time, sizeof(m_pstUserInfo[i].LoginInfo[j].Time), \
										transfer.c_str(), sizeof(m_pstUserInfo[i].LoginInfo[j].Time));
						}
					}
				}
			}
		}
			break;
	#if defined(_SUPPORT_INT_V3_)
		case JPT_AIFUNC_SCHEDULE_OLD:
		{
			hl::json::document objAIFuncScheduleParam;
			GetParameter(JPT_AIFUNC_SCHEDULE_OLD, objAIFuncScheduleParam);
			if(objAIFuncScheduleParam.HasMember("AI_Schedule") && objAIFuncScheduleParam["AI_Schedule"].IsInt())
		    {
				m_pstAIFuncSchedParam->Switch = objAIFuncScheduleParam["AI_Schedule"].GetInt();
		    }
		}
			break;
	#endif
		case JPT_PUSHMSGPARAM_OLD:
		{
			hl::json::document objPushMsgParam;
			GetParameter(JPT_PUSHMSGPARAM_OLD, objPushMsgParam);
			if(objPushMsgParam.HasMember("hddPush") && objPushMsgParam["hddPush"].IsInt())
		    {
				m_pstPushMsgParam->hddPush = objPushMsgParam["hddPush"].GetInt();
		    }
			if(objPushMsgParam.HasMember("hddPushSub") && objPushMsgParam["hddPushSub"].IsInt())
		    {
				m_pstPushMsgParam->hddPushSub = objPushMsgParam["hddPushSub"].GetInt();
		    }
			if(objPushMsgParam.HasMember("motionAlarm") && objPushMsgParam["motionAlarm"].IsInt())
		    {
				m_pstPushMsgParam->motionAlarm = objPushMsgParam["motionAlarm"].GetInt();
		    }
			if(objPushMsgParam.HasMember("ioAlarm") && objPushMsgParam["ioAlarm"].IsInt())
		    {
				m_pstPushMsgParam->ioAlarm = objPushMsgParam["ioAlarm"].GetInt();
		    }
			if(objPushMsgParam.HasMember("smartAlarm") && objPushMsgParam["smartAlarm"].IsInt())
		    {
				m_pstPushMsgParam->smartAlarm = objPushMsgParam["smartAlarm"].GetInt();
		    }
			if(objPushMsgParam.HasMember("pirAlarm") && objPushMsgParam["pirAlarm"].IsInt())
		    {
				m_pstPushMsgParam->pirAlarm = objPushMsgParam["pirAlarm"].GetInt();
		    }
		}
			break;
		#if defined(__RS_DOME__)
		case JPT_PTZ_OLD:
		{
			if(m_pstDomeParam != nullptr)
			{
				hl::json::document objPtzParam;
				GetParameter(JPT_PTZ_OLD, objPtzParam);
				DomeParamOld_t stDomeParam = {0};
				if(objPtzParam.HasMember("PtzTrack"))
				{
					hl::json::Value& PtzTrack = objPtzParam["PtzTrack"];
					if(PtzTrack.HasMember("AutoTrackSwitch") && PtzTrack["AutoTrackSwitch"].IsInt())
					{
						stDomeParam.stDomeTrackParam.u8AutoTrackSwitch = PtzTrack["AutoTrackSwitch"].GetInt();
					}
					if(PtzTrack.HasMember("TrackPresetCusPos") && PtzTrack["TrackPresetCusPos"].IsInt())
					{
						stDomeParam.stDomeTrackParam.u8TrackPresetCusPos = PtzTrack["TrackPresetCusPos"].GetInt();
					}
					if(PtzTrack.HasMember("TrackingZoomRatio") && PtzTrack["TrackingZoomRatio"].IsInt())
					{
						stDomeParam.stDomeTrackParam.u8TrackingZoomRatio = PtzTrack["TrackingZoomRatio"].GetInt();
					}
					if(PtzTrack.HasMember("TrackingDuration") && PtzTrack["TrackingDuration"].IsInt())
					{
						stDomeParam.stDomeTrackParam.u8TrackingDuration = PtzTrack["TrackingDuration"].GetInt();
					}
					
					if(PtzTrack.HasMember("PDTrackSwitch") && PtzTrack["PDTrackSwitch"].IsInt())
					{
						stDomeParam.stDomeTrackParam.u8PDTrackSwitch = PtzTrack["PDTrackSwitch"].GetInt();
					}

					/*if(PtzTrack.HasMember("PIDTrackSwitch") && PtzTrack["PIDTrackSwitch"].IsInt())
					{
						stDomeParam.stDomeTrackParam.u8PIDTrackSwitch = PtzTrack["PIDTrackSwitch"].GetInt();
					}

					if(PtzTrack.HasMember("LCDTrackSwitch") && PtzTrack["LCDTrackSwitch"].IsInt())
					{
						stDomeParam.stDomeTrackParam.u8LCDTrackSwitch = PtzTrack["LCDTrackSwitch"].GetInt();
					}*/
					
					if(stDomeParam.stDomeTrackParam.u8TrackingDuration == 0 || stDomeParam.stDomeTrackParam.u8TrackingZoomRatio == 0)
					{
						stDomeParam.stDomeTrackParam.u8TrackingDuration = 60;
						stDomeParam.stDomeTrackParam.u8TrackingZoomRatio = 1;
					}

				}

				if(objPtzParam.HasMember("PtzWatch"))
				{
					hl::json::Value& WatchMode = objPtzParam["PtzWatch"];
					if(WatchMode.HasMember("watch_mode_time") && WatchMode["watch_mode_time"].IsInt())
					{
						stDomeParam.stDomeWatchModeParam.u8WatchModeTime = WatchMode["watch_mode_time"].GetInt();
					}
					if(WatchMode.HasMember("watch_mode_mode") && WatchMode["watch_mode_mode"].IsInt())
					{
						stDomeParam.stDomeWatchModeParam.u8WatchModeMode = WatchMode["watch_mode_mode"].GetInt();
					}
					if(WatchMode.HasMember("watch_mode_num") && WatchMode["watch_mode_num"].IsInt())
					{
						stDomeParam.stDomeWatchModeParam.u8WatchModeNum = WatchMode["watch_mode_num"].GetInt();
					}
				}

				if(objPtzParam.HasMember("PtzLineScan"))
				{
					hl::json::Value& lineScan = objPtzParam["PtzLineScan"];
					if(lineScan.HasMember("line_scan_area") && lineScan["line_scan_area"].IsInt())
					{
						stDomeParam.stDomeLineScanParam.u8lineScanArea = lineScan["line_scan_area"].GetInt();
					}
					if(lineScan.HasMember("line_scan_speed") && lineScan["line_scan_speed"].IsInt())
					{
						stDomeParam.stDomeLineScanParam.u8lineScanSpeed = lineScan["line_scan_speed"].GetInt();
					}
				}

				if(objPtzParam.HasMember("PtzTour"))
				{
					hl::json::Value& PtzTourVal = objPtzParam["PtzTour"];
					const RS_S8 *tourTraceWord[] = {"trace_1","trace_2","trace_3","trace_4"};
					for (size_t i = 0; i < 4; i++)
					{
						if(PtzTourVal.HasMember(std::string(tourTraceWord[i])) && PtzTourVal[std::string(tourTraceWord[i])].IsArray())
						{
							
							hl::json::Value arrTracePointObj1(hl::json::kArrayType);
							arrTracePointObj1 = PtzTourVal[std::string(tourTraceWord[i])].GetArray();
							for (size_t j = 0; j < 32; ++j)
							{
								if(j < arrTracePointObj1.Size())
								{
									stDomeParam.stDomeTourParam.u8Trace[i][j] = arrTracePointObj1[j].GetInt();
								}
								else
								{
									stDomeParam.stDomeTourParam.u8Trace[i][j] = 0;
								}
							}
						}
					}

					if(PtzTourVal.HasMember("trace_interval") && PtzTourVal["trace_interval"].IsInt())
					{
						stDomeParam.stDomeTourParam.u8TraceInterval = PtzTourVal["trace_interval"].GetInt();
					}
					if(PtzTourVal.HasMember("trace_state") && PtzTourVal["trace_state"].IsInt())
					{
						stDomeParam.stDomeTourParam.u8TraceState = PtzTourVal["trace_state"].GetInt();
					}
				}

				if(objPtzParam.HasMember("PtzPatternScan"))
				{
					hl::json::Value& PatternScan = objPtzParam["PtzPatternScan"];
					if(PatternScan.HasMember("pattern_track") && PatternScan["pattern_track"].IsArray())
					{
						hl::json::Value arrPatternScan(hl::json::kArrayType);
						arrPatternScan = PatternScan["pattern_track"].GetArray();
						for (size_t i = 0; i < 4; ++i)
						{
							if(i < arrPatternScan.Size())
							{
								stDomeParam.stDomePatternScanParam.u8PatternTrack[i] = arrPatternScan[i].GetBool() ? 1:0;
							}
							else
							{
								stDomeParam.stDomePatternScanParam.u8PatternTrack[i] = 0;
							}
						}
					}
					if(PatternScan.HasMember("pattern_state") && PatternScan["pattern_state"].IsInt())
					{
						stDomeParam.stDomePatternScanParam.u8PatternState = PatternScan["pattern_state"].GetInt();
					}
				}


				if(objPtzParam.HasMember("PtzPanTilt"))
				{
					hl::json::Value& PtzPanTilt = objPtzParam["PtzPanTilt"];
					if(PtzPanTilt.HasMember("save_pan_step") && PtzPanTilt["save_pan_step"].IsInt())
					{
						stDomeParam.stDomePtzPanTiltParam.s32SavePanStep = PtzPanTilt["save_pan_step"].GetInt();
					}

					if(PtzPanTilt.HasMember("save_tilt_step") && PtzPanTilt["save_tilt_step"].IsInt())
					{
						stDomeParam.stDomePtzPanTiltParam.s32SaveTiltStep = PtzPanTilt["save_tilt_step"].GetInt();
					}

					if(PtzPanTilt.HasMember("is_set_step") && PtzPanTilt["is_set_step"].IsInt())
					{
						stDomeParam.stDomePtzPanTiltParam.s32IsSetPos = PtzPanTilt["is_set_step"].GetInt();
					}
				}

				if(objPtzParam.HasMember("PtzPoint"))
				{
					hl::json::Value& PtzPoint = objPtzParam["PtzPoint"];
					if(PtzPoint.HasMember("point_times_num") && PtzPoint["point_times_num"].IsInt())
					{
						stDomeParam.stDomePointParam.u32PointTimesNum = PtzPoint["point_times_num"].GetInt();
					}
				}

				rs_memcpy_s(m_pstDomeParam, sizeof(DomeParamOld_t), &stDomeParam, sizeof(DomeParamOld_t));
			}
		}
			break;
		#endif
        case JPT_EXTENDEDPARAM_OLD:
		{
			hl::json::document objExtendedParam;
			GetParameter(JPT_EXTENDEDPARAM_OLD, objExtendedParam);
			if(objExtendedParam.HasMember("dropboxTokenEx") && objExtendedParam["dropboxTokenEx"].IsString())
		    {
				std::string tokenKey = objExtendedParam["dropboxTokenEx"].GetString();
                rs_strncpy_s(m_pstExtendedParam->DropboxtokenEx, sizeof(m_pstExtendedParam->DropboxtokenEx), tokenKey.c_str(), sizeof(m_pstExtendedParam->DropboxtokenEx)-1);
		    }
		}
			break;
        case JPT_DETERRENCEPARAM_OLD:
		{
			hl::json::document objDeterrenceParam;
			GetParameter(JPT_DETERRENCEPARAM_OLD, objDeterrenceParam);
			if(objDeterrenceParam.HasMember("FloodLightLinkSwitch") && objDeterrenceParam["FloodLightLinkSwitch"].IsInt())
		    {
				m_pstDeterrenceParam->FloodLightLinkSwitch = objDeterrenceParam["FloodLightLinkSwitch"].GetInt();
		    }

			if(objDeterrenceParam.HasMember("WarningLightLinkSwitch") && objDeterrenceParam["WarningLightLinkSwitch"].IsInt())
		    {
				m_pstDeterrenceParam->WarningLightLinkSwitch = objDeterrenceParam["WarningLightLinkSwitch"].GetInt();
		    }

			if(objDeterrenceParam.HasMember("SirenLinkSwitch") && objDeterrenceParam["SirenLinkSwitch"].IsInt())
		    {
				m_pstDeterrenceParam->SirenLinkSwitch = objDeterrenceParam["SirenLinkSwitch"].GetInt();
		    }
		}
			break;
		#ifdef _SUPPORT_NETWORK_IEEE8021X_
		case JPT_IEEE8021X_OLD:
		{
			hl::json::document objNEWIEEE8021XParam;
			GetParameter(JPT_IEEE8021X_OLD, objNEWIEEE8021XParam);
			NEW_IEEE8021XParamOld_t stNEWIEEE8021XParam = {0};
			if(objNEWIEEE8021XParam.HasMember("user_name") && objNEWIEEE8021XParam["user_name"].IsString())
		    {
				std::string tmp_username = objNEWIEEE8021XParam["user_name"].GetString();
				rs_strncpy_s(stNEWIEEE8021XParam.user_name, sizeof(stNEWIEEE8021XParam.user_name), tmp_username.c_str(), sizeof(stNEWIEEE8021XParam.user_name)-1);
		    }

			if(objNEWIEEE8021XParam.HasMember("password") && objNEWIEEE8021XParam["password"].IsString())
		    {
				std::string tmp_password = objNEWIEEE8021XParam["password"].GetString();
				rs_strncpy_s(stNEWIEEE8021XParam.password, sizeof(stNEWIEEE8021XParam.password), tmp_password.c_str(), sizeof(stNEWIEEE8021XParam.password)-1);
		    }
			
			if(objNEWIEEE8021XParam.HasMember("http_ca_cert"))
			{
				hl::json::Value& httpca_cert = objNEWIEEE8021XParam["http_ca_cert"];

				if(httpca_cert.HasMember("https_custom_size") && httpca_cert["https_custom_size"].IsArray())
				{
					hl::json::Value arrca_custom_size(hl::json::kArrayType);
					arrca_custom_size = httpca_cert["https_custom_size"].GetArray();
					for (size_t i = 0; i < 2; ++i)
					{
						stNEWIEEE8021XParam.ca_cert.https_custom_size[i] = arrca_custom_size[i].GetInt();
					}
				}
				
				if(httpca_cert.HasMember("https_custom_integrality") && httpca_cert["https_custom_integrality"].IsString())
				{
					std::string tmp_integrality = httpca_cert["https_custom_integrality"].GetString();
					rs_strncpy_s(stNEWIEEE8021XParam.ca_cert.https_custom_integrality, sizeof(stNEWIEEE8021XParam.ca_cert.https_custom_integrality), tmp_integrality.c_str(), sizeof(stNEWIEEE8021XParam.ca_cert.https_custom_integrality)-1);
				}
				if(httpca_cert.HasMember("https_custom_certificate") && httpca_cert["https_custom_certificate"].IsString())
				{
					std::string tmp_certificate = httpca_cert["https_custom_certificate"].GetString();
					rs_strncpy_s(stNEWIEEE8021XParam.ca_cert.https_custom_certificate, sizeof(stNEWIEEE8021XParam.ca_cert.https_custom_certificate), tmp_certificate.c_str(), sizeof(stNEWIEEE8021XParam.ca_cert.https_custom_certificate)-1);
				}
			}

			if(objNEWIEEE8021XParam.HasMember("http_client_cert"))
			{
				hl::json::Value& httpclient_cert = objNEWIEEE8021XParam["http_client_cert"];

				if(httpclient_cert.HasMember("https_custom_size") && httpclient_cert["https_custom_size"].IsArray())
				{
					hl::json::Value arrclicustom_size(hl::json::kArrayType);
					arrclicustom_size = httpclient_cert["https_custom_size"].GetArray();
					for (size_t i = 0; i < 2; ++i)
					{
						stNEWIEEE8021XParam.client_cert.https_custom_size[i] = arrclicustom_size[i].GetInt();
					}
				}
				
				if(httpclient_cert.HasMember("https_custom_integrality") && httpclient_cert["https_custom_integrality"].IsString())
				{
					std::string tmp_integrality = httpclient_cert["https_custom_integrality"].GetString();
					rs_strncpy_s(stNEWIEEE8021XParam.client_cert.https_custom_integrality, sizeof(stNEWIEEE8021XParam.client_cert.https_custom_integrality), tmp_integrality.c_str(), sizeof(stNEWIEEE8021XParam.client_cert.https_custom_integrality)-1);
				}
				if(httpclient_cert.HasMember("https_custom_certificate") && httpclient_cert["https_custom_certificate"].IsString())
				{
					std::string tmp_certificate = httpclient_cert["https_custom_certificate"].GetString();
					rs_strncpy_s(stNEWIEEE8021XParam.client_cert.https_custom_certificate, sizeof(stNEWIEEE8021XParam.client_cert.https_custom_certificate), tmp_certificate.c_str(), sizeof(stNEWIEEE8021XParam.client_cert.https_custom_certificate)-1);
				}
			}

			if(objNEWIEEE8021XParam.HasMember("http_private_key"))
			{
				hl::json::Value& httpprivate_key = objNEWIEEE8021XParam["http_private_key"];

				if(httpprivate_key.HasMember("https_custom_size") && httpprivate_key["https_custom_size"].IsArray())
				{
					hl::json::Value arrpricustom_size(hl::json::kArrayType);
					arrpricustom_size = httpprivate_key["https_custom_size"].GetArray();
					for (size_t i = 0; i < 2; ++i)
					{
						stNEWIEEE8021XParam.private_key.https_custom_size[i] = arrpricustom_size[i].GetInt();
					}
				}
				
				if(httpprivate_key.HasMember("https_custom_integrality") && httpprivate_key["https_custom_integrality"].IsString())
				{
					std::string tmp_integrality = httpprivate_key["https_custom_integrality"].GetString();
					rs_strncpy_s(stNEWIEEE8021XParam.private_key.https_custom_integrality, sizeof(stNEWIEEE8021XParam.private_key.https_custom_integrality), tmp_integrality.c_str(), sizeof(stNEWIEEE8021XParam.private_key.https_custom_integrality)-1);
				}
				if(httpprivate_key.HasMember("https_custom_certificate") && httpprivate_key["https_custom_certificate"].IsString())
				{
					std::string tmp_certificate = httpprivate_key["https_custom_certificate"].GetString();
					rs_strncpy_s(stNEWIEEE8021XParam.private_key.https_custom_certificate, sizeof(stNEWIEEE8021XParam.private_key.https_custom_certificate), tmp_certificate.c_str(), sizeof(stNEWIEEE8021XParam.private_key.https_custom_certificate)-1);
				}
			}

			if(objNEWIEEE8021XParam.HasMember("private_key_password") && objNEWIEEE8021XParam["private_key_password"].IsString())
		    {
				std::string tmpprivate_password = objNEWIEEE8021XParam["private_key_password"].GetString();
				rs_strncpy_s(stNEWIEEE8021XParam.private_key_password, sizeof(stNEWIEEE8021XParam.private_key_password), tmpprivate_password.c_str(), sizeof(stNEWIEEE8021XParam.private_key_password)-1);
		    }

			if(objNEWIEEE8021XParam.HasMember("ieee8021x_switch") && objNEWIEEE8021XParam["ieee8021x_switch"].IsInt())
		    {
				stNEWIEEE8021XParam.ieee8021x_switch = objNEWIEEE8021XParam["ieee8021x_switch"].GetInt();
		    }

			if(objNEWIEEE8021XParam.HasMember("auth_methods") && objNEWIEEE8021XParam["auth_methods"].IsInt())
		    {
				stNEWIEEE8021XParam.auth_methods = objNEWIEEE8021XParam["auth_methods"].GetInt();
		    }
			
			rs_memcpy_s(m_pstNEWIEEE8021XParam, sizeof(NEW_IEEE8021XParamOld_t), &stNEWIEEE8021XParam, sizeof(NEW_IEEE8021XParamOld_t));		
		}
			break;
		#endif	
		default:
			DEBUG("no such json param type: %d ...", eType);
            break;
	}
}


 
RS_VOID IpcParameter::GetJsonParamrToStructParam(const JsonParamTypeOld_E type, RS_VOID* StructParam)
{
	if(type >= JPT_MAX_OLD)
    {
        DEBUG("error json param type: %d ...", type);
        return;
    }

    switch(type)
    {
    #if defined(__PLATFORM_MTK_SSC339G__) || defined(__PLATFORM_NT9852X__)  || defined(__PLATFORM_AX620__)
		case JPT_CROWDAREA_OLD:
			rs_memcpy_s(StructParam, sizeof(CDQDParamOld_t), (RS_VOID *)m_pstCDParam, sizeof(CDQDParamOld_t));
			break;
		case JPT_CROWDQUE_OLD:
			rs_memcpy_s(StructParam, sizeof(CDQDParamOld_t), (RS_VOID *)m_pstQDParam, sizeof(CDQDParamOld_t));
			break;
		case JPT_LPD_OLD:
			rs_memcpy_s(StructParam, sizeof(LPDParamOld_t), (RS_VOID *)m_pstLPDParam, sizeof(LPDParamOld_t));
			break;
	#endif
	#ifdef _SUPPORT_AUDIODETECTION_
		case JPT_RSD_OLD:
			rs_memcpy_s(StructParam, sizeof(RSDParamOld_t), (RS_VOID *)m_pstRSDParam, sizeof(RSDParamOld_t));
			break;
	#endif
		case JPT_USERLOGININFO_OLD:
			rs_memcpy_s(StructParam, sizeof(UserInfoOld_t) * MAX_USER_NUM, (RS_VOID *)m_pstUserInfo, sizeof(UserInfoOld_t) * MAX_USER_NUM);
			break;
	#if defined(_SUPPORT_INT_V3_)
		case JPT_AIFUNC_SCHEDULE_OLD:
			rs_memcpy_s(StructParam, sizeof(AIFuncSchedParamOld_t), (RS_VOID *)m_pstAIFuncSchedParam, sizeof(AIFuncSchedParamOld_t));
			break;
	#endif
		case JPT_PUSHMSGPARAM_OLD:
			rs_memcpy_s(StructParam, sizeof(PushMsgParamOld_t), (RS_VOID *)m_pstPushMsgParam, sizeof(PushMsgParamOld_t));
			break;
		case JPT_PTZ_OLD:
			if(m_pstDomeParam != nullptr)
			{
				rs_memcpy_s(StructParam, sizeof(DomeParamOld_t), (RS_VOID *)m_pstDomeParam, sizeof(DomeParamOld_t));
			}
			break;
        case JPT_EXTENDEDPARAM_OLD:
            rs_memcpy_s(StructParam, sizeof(ExtendedParamOld_t), (RS_VOID *)m_pstExtendedParam, sizeof(ExtendedParamOld_t));
            break;
		case JPT_DETERRENCEPARAM_OLD:
            rs_memcpy_s(StructParam, sizeof(DeterrenceParamOld_t), (RS_VOID *)m_pstDeterrenceParam, sizeof(DeterrenceParamOld_t));
            break;
	#ifdef _SUPPORT_NETWORK_IEEE8021X_
		case JPT_IEEE8021X_OLD:
            rs_memcpy_s(StructParam, sizeof(NEW_IEEE8021XParamOld_t), (RS_VOID *)m_pstNEWIEEE8021XParam, sizeof(NEW_IEEE8021XParamOld_t));
            break;
	#endif
		default:
            DEBUG("no such json param type: %d ...", type);
            break;
    }
}

RS_VOID IpcParameter::SetParameter(const char *CallerName,int line,const JsonParamTypeOld_E type, hl::json::document &param_without_key, RS_BOOL bSaveToFlash, void (*cb)(bool))
{
    if(type >= JPT_MAX_OLD)
    {
        DEBUG("error json param type: %d ...", type);
        return;
    }

	CheckParameter(type, param_without_key, RS_FALSE);  

    boost::shared_ptr<hl::json::document> spcltmpDom(boost::make_shared<hl::json::document>());
    GetParameter(spcltmpDom);
    BOOST_AUTO(iter_type, spcltmpDom->FindMember(pcs8JsonParamIndex[type]));
    if(iter_type != spcltmpDom->MemberEnd())
    {
        spcltmpDom->RemoveMember(pcs8JsonParamIndex[type]);
    }
    spcltmpDom->AddMember(rapidjson::GenericStringRef<char>(pcs8JsonParamIndex[type]), param_without_key, spcltmpDom->GetAllocator());
    SetParameter(CallerName,line,spcltmpDom, bSaveToFlash, cb);
}

RS_VOID IpcParameter::SetParameter(const char *CallerName,int line,const JsonParamTypeOld_E type, boost::shared_ptr<hl::json::document> param_with_key, RS_BOOL bSaveToFlash, void (*cb)(bool))
{
    if(type >= JPT_MAX_OLD)
    {
        DEBUG("error json param type: %d ...", type);
        return;
    }
	if(param_with_key->IsObject())
	{
	    BOOST_AUTO(iter_type, param_with_key->FindMember(pcs8JsonParamIndex[type]));
	    if((iter_type == param_with_key->MemberEnd()) || (!iter_type->value.IsArray() && !iter_type->value.IsObject()))
	    {
	        DEBUG("error json param type: %d ...", type);
	        return;
	    }
	

	    hl::json::document paramDom;
	    if(iter_type->value.IsArray())
	    {
	        paramDom.SetArray();
	    }
	    else
	    {
	        paramDom.SetObject();
	    }

	    paramDom.CopyFrom(iter_type->value, paramDom.GetAllocator());
	    SetParameter(CallerName,line,type, paramDom, bSaveToFlash, cb);
	}
}

RS_VOID IpcParameter::SetParameter(const char *CallerName,int line,boost::shared_ptr<hl::json::document> all_param, RS_BOOL bSaveToFlash, void (*cb)(bool))
{
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    all_param->Accept(writer);
	std::string json_param = buffer.GetString();

    if((strlen("{}") + 1) < json_param.size())
    {
        pthread_rwlock_wrlock(&m_paraJsonLock);
        m_vcjRsIpcParam.resize(json_param.size() + 1);
        rs_memset_s(m_vcjRsIpcParam.data(), m_vcjRsIpcParam.size(), 0, m_vcjRsIpcParam.size());
        rs_memcpy_s(m_vcjRsIpcParam.data(), m_vcjRsIpcParam.size(), json_param.c_str(), json_param.size());
		std::string srjRsIpcParam = m_vcjRsIpcParam.data();
		rsParamManage::Instance()->SetJsParamter(srjRsIpcParam);
        pthread_rwlock_unlock(&m_paraJsonLock);

        if(bSaveToFlash == RS_TRUE)
        {
            SaveParameter(CallerName,line,SAVE_PARAM_ALL, NULL, cb);
        }
    }
}


RS_BOOL IpcParameter::ExchangeIRCutSchedule(TimeSet_t &StartTime, TimeSet_t &EndTime)
{
	RS_U8 u8IRCutScheduleValue[8][48] = {0};

	RS_U8 u8StartHalfHour = 0, u8EndHalfHour = 0;

	u8StartHalfHour = StartTime.Hour * 2;
	u8StartHalfHour += (StartTime.Minute / 30) ? 1 : 0;			
	u8StartHalfHour += ((StartTime.Minute % 30) > 15) ? 1 : 0;	

	u8EndHalfHour = EndTime.Hour * 2;
	u8EndHalfHour += (EndTime.Minute / 30) ? 1 : 0;			
	u8EndHalfHour += ((EndTime.Minute % 30) > 15) ? 1 : 0;	

	StartTime.Hour = u8StartHalfHour / 2;
	StartTime.Minute = (u8StartHalfHour % 2) ? 30 : 0;

	EndTime.Hour = u8EndHalfHour / 2;
	EndTime.Minute = (u8EndHalfHour % 2) ? 30 : 0;

	for(RS_U32 day = JSW_SUN; day < JSW_MAX; day++)
	{
		for(RS_U32 halfhour = 0; halfhour < 48; halfhour++)
		{
			
			if((StartTime.Hour * 60 + StartTime.Minute) > (EndTime.Hour * 60 + EndTime.Minute))
			{
				if((halfhour >= u8EndHalfHour) && (halfhour < u8StartHalfHour))
				{
					u8IRCutScheduleValue[day][halfhour] = 1;
				}
				else
				{
					u8IRCutScheduleValue[day][halfhour] = 0;
				}
			}
			else
			{
				if((halfhour >= u8StartHalfHour) && (halfhour < u8EndHalfHour))
				{
					u8IRCutScheduleValue[day][halfhour] = 0;
				}
				else
				{
					u8IRCutScheduleValue[day][halfhour] = 1;
				}
			}
		}
	}
	
	IpcParameter::Instance()->SetScheduleParameter(JST_IRCUT_MODE_OLD, u8IRCutScheduleValue);

	return RS_TRUE;
}

RS_VOID IpcParameter::GetScheduleParameter(const JsonScheduleTypeOld type, SGMap<std::string, SGVector<unsigned int> > &param)
{
    hl::json::document arrScheduleValue;
    arrScheduleValue.SetArray();

    GetScheduleParameter(type, arrScheduleValue);

    for(unsigned int i = 0; i < arrScheduleValue.Size(); ++i)
    {
        const hl::json::Value &cltmpDay = arrScheduleValue[i];
        if(cltmpDay.HasMember("day") && cltmpDay["day"].IsString() && \
            cltmpDay.HasMember("time") && cltmpDay["time"].IsArray())
        {
            std::string weekDay = cltmpDay["day"].GetString();
            const hl::json::Value &cltmpTime = cltmpDay["time"];

            SGVector<unsigned int> rsvScheduleValue(cltmpTime.Size());

            for(unsigned int k = 0; k < cltmpTime.Size(); ++k)
            {
                if(cltmpTime[k].IsInt())
                {
                    rsvScheduleValue.insert(k, cltmpTime[k].GetInt());
                }
                else
                {
                    rsvScheduleValue.insert(k, 0);
                }
            }

            param.insert(weekDay, rsvScheduleValue);
        }
    }
}

RS_VOID IpcParameter::GetScheduleParameter(const JsonScheduleTypeOld type, RS_U8 param[8][48])
{
    hl::json::document arrScheduleValue;
    arrScheduleValue.SetArray();

    GetScheduleParameter(type, arrScheduleValue);

    for(unsigned int i = 0; i < arrScheduleValue.Size(); ++i)
    {
        const hl::json::Value &cltmpDay = arrScheduleValue[i];
        
        if(cltmpDay.HasMember("day") && cltmpDay["day"].IsString())
        {
            RS_S32 as32WeekId = 0;
            std::string weekDay = cltmpDay["day"].GetString();
            
            if("Sun" == weekDay)
            {
                as32WeekId = 0;
            }
            else if("Mon" == weekDay)
            {
                as32WeekId = 1;
            }
            else if("Tue" == weekDay)
            {
                as32WeekId = 2;
            }
            else if("Wed" == weekDay)
            {
                as32WeekId = 3;
            }
            else if("Thu" == weekDay)
            {
                as32WeekId = 4;
            }
            else if("Fri" == weekDay)
            {
                as32WeekId = 5;
            }
            else if("Sat" == weekDay)
            {
                as32WeekId = 6;
            }

            if(cltmpDay.HasMember("time"))
            {
                const hl::json::Value &cltmpTime = cltmpDay["time"];
                if(cltmpTime.IsArray())
                {
                    for(unsigned int k = 0; k < cltmpTime.Size(); ++k)
                    {
                        if(cltmpTime[k].IsInt())
                        {
                            param[as32WeekId][k] = cltmpTime[k].GetInt();
                        }
                    }
                }
            }
        }
    }
}

RS_VOID IpcParameter::GetScheduleParameter(const JsonScheduleTypeOld type, hl::json::document &param)
{
    hl::json::document arrScheduleValue;
    arrScheduleValue.SetArray();

    pthread_rwlock_rdlock(&m_curScheduleLock);
	arrScheduleValue.CopyFrom(m_docCurScheduleValue, arrScheduleValue.GetAllocator());
	pthread_rwlock_unlock(&m_curScheduleLock);

    if(arrScheduleValue.IsArray())
    {
        BOOST_AUTO(iter, arrScheduleValue.Begin());
        
        do
        {
            if(iter->HasMember("schedule_type") && (*iter)["schedule_type"].IsString())
            {
                std::string scheduleType = (*iter)["schedule_type"].GetString();
                std::string scheduleKey = pas8ScheduleType[type];
                
                if(scheduleKey == scheduleType)
                {
                    if(iter->HasMember("week") && (*iter)["week"].IsArray())
                    {
                        param.CopyFrom((*iter)["week"], param.GetAllocator());
                        break;
                    }
                }
            }
        }while(++iter != arrScheduleValue.End());
    }
}

RS_VOID IpcParameter::SetMapSchedule(const JsonScheduleTypeOld type, RS_U8 param[8][48])
{
	if(m_mapCheckSchedule.empty() || m_mapCheckSchedule[type].empty())
	{
		return;
	}
	
	SGVector<unsigned int> vTimeSchedule;
	vTimeSchedule.reserve(48 * sizeof(unsigned int));

	for(RS_U32 day = JSW_SUN; day < JSW_MAX; day++)
	{
		vTimeSchedule.clear();

		for(RS_U32 halfhour = 0; halfhour < 48; halfhour++)
		{
			vTimeSchedule.push_back(param[day][halfhour]);
		}
		
		m_mapCheckSchedule[type][day] = vTimeSchedule;
	}
}

RS_VOID IpcParameter::SetMapSchedule(const JsonScheduleTypeOld type, SGMap<std::string, SGVector<unsigned int> > param)
{
	if(m_mapCheckSchedule.empty() || m_mapCheckSchedule[type].empty())
	{
		return;
	}

	const RS_S8 *pas8WeekDay[JSW_MAX] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
	
	SGVector<unsigned int> vTimeSchedule;
	vTimeSchedule.reserve(48 * sizeof(unsigned int));

	for(RS_U32 day = JSW_SUN; day < JSW_MAX; day++)
	{
		vTimeSchedule = param[pas8WeekDay[day]];
		
		m_mapCheckSchedule[type][day] = vTimeSchedule;
	}
}

RS_VOID IpcParameter::UpdateSchedule(const JsonScheduleTypeOld type, hl::json::document &docScheduleValue)
{
	hl::json::document arrScheduleValue;
	arrScheduleValue.SetArray();
	pthread_rwlock_rdlock(&m_curScheduleLock);
	arrScheduleValue.CopyFrom(m_docCurScheduleValue, arrScheduleValue.GetAllocator());
	pthread_rwlock_unlock(&m_curScheduleLock);
	if(arrScheduleValue.IsArray())
    {
		BOOST_AUTO(iter, arrScheduleValue.Begin());
        do
        {
            if(iter->HasMember("schedule_type"))
            {
            	if((*iter)["schedule_type"].IsString())
            	{
	                std::string scheduleType = (*iter)["schedule_type"].GetString();
	                std::string scheduleKey = pas8ScheduleType[type];
	                if(scheduleType == scheduleKey)
	                {
	                    iter = arrScheduleValue.Erase(iter);
	                }
	                else
	                {
	                    ++iter;
	                }
	            }
	            else
	            {
					iter = arrScheduleValue.Erase(iter);
	            }
            }
            else
            {
                ++iter;
            }
        }while(iter != arrScheduleValue.End());
        arrScheduleValue.PushBack(docScheduleValue, arrScheduleValue.GetAllocator());
        pthread_rwlock_wrlock(&m_curScheduleLock);
        m_docCurScheduleValue.GetAllocator().Clear();
    	m_docCurScheduleValue.CopyFrom(arrScheduleValue, m_docCurScheduleValue.GetAllocator());
		pthread_rwlock_unlock(&m_curScheduleLock);
    }
}

RS_VOID IpcParameter::SetScheduleParameter(const JsonScheduleTypeOld type, SGMap<std::string, SGVector<unsigned int> > param, RS_BOOL bSaveToFlash, void (*cb)(bool))
{
	hl::json::document objScheduleValue;
	objScheduleValue.SetObject();

	const RS_S8 *pas8WeekDay[JSW_MAX] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

	objScheduleValue.AddMember("schedule_type", std::string(pas8ScheduleType[type]), objScheduleValue.GetAllocator());

	hl::json::Value arrWeekValue(hl::json::kArrayType);
	
	for(int d = JSW_SUN; d < JSW_MAX; ++d)
	{
		hl::json::Value objWeekDayValue(hl::json::kObjectType);
		objWeekDayValue.AddMember("day", std::string(pas8WeekDay[d]), objScheduleValue.GetAllocator());

		hl::json::Value arrDayValue(hl::json::kArrayType);
		for(int j = 0; j < 48; ++j)
		{
			arrDayValue.PushBack(param[pas8WeekDay[d]][j], objScheduleValue.GetAllocator());
		}

		objWeekDayValue.AddMember("time", arrDayValue, objScheduleValue.GetAllocator());
		arrWeekValue.PushBack(objWeekDayValue, objScheduleValue.GetAllocator());
	}

	objScheduleValue.AddMember("week", arrWeekValue, objScheduleValue.GetAllocator());

	SetMapSchedule(type, param);	

	SetScheduleParameter(type, objScheduleValue, bSaveToFlash, cb);
}


RS_VOID IpcParameter::SetScheduleParameter(const JsonScheduleTypeOld type, RS_U8 param[8][48], RS_BOOL bSaveToFlash, void (*cb)(bool))
{
	hl::json::document objScheduleValue;
	objScheduleValue.SetObject();

	const RS_S8 *pas8WeekDay[JSW_MAX] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
	objScheduleValue.AddMember("schedule_type", std::string(pas8ScheduleType[type]), objScheduleValue.GetAllocator());
	hl::json::Value arrWeekValue(hl::json::kArrayType);
	for(int d = JSW_SUN; d < JSW_MAX; ++d)
	{
		hl::json::Value objWeekDayValue(hl::json::kObjectType);
		objWeekDayValue.AddMember("day", std::string(pas8WeekDay[d]), objScheduleValue.GetAllocator());

		hl::json::Value arrDayValue(hl::json::kArrayType);
		for(int j = 0; j < 48; ++j)
		{
			if(param[d][j])
			{
				arrDayValue.PushBack(1, objScheduleValue.GetAllocator());
			}
			else
			{
				arrDayValue.PushBack(0, objScheduleValue.GetAllocator());
			}
		}

		objWeekDayValue.AddMember("time", arrDayValue, objScheduleValue.GetAllocator());
		arrWeekValue.PushBack(objWeekDayValue, objScheduleValue.GetAllocator());
	}

	objScheduleValue.AddMember("week", arrWeekValue, objScheduleValue.GetAllocator());
	SetMapSchedule(type, param);	
	SetScheduleParameter(type, objScheduleValue, bSaveToFlash, cb);
}

RS_VOID IpcParameter::SetScheduleParameter(const JsonScheduleTypeOld type, hl::json::document &param, RS_BOOL bSaveToFlash, void (*cb)(bool))
{
	UpdateSchedule(type, param);
	hl::json::document arrScheduleValue;
	arrScheduleValue.SetArray();
	pthread_rwlock_rdlock(&m_curScheduleLock);
	arrScheduleValue.CopyFrom(m_docCurScheduleValue, arrScheduleValue.GetAllocator());
	pthread_rwlock_unlock(&m_curScheduleLock);
	SET_PARAME_CB(IpcParameter::Instance(),JPT_SCHEDULE_OLD, arrScheduleValue, bSaveToFlash, cb);
}


RS_BOOL IpcParameter::DealWithJsonScheduleParam(boost::shared_ptr<hl::json::document> &jsParam)
{
	if(jsParam->IsObject())
	{
		BOOST_AUTO(iter_schedule, jsParam->FindMember("Schedule"));

		hl::json::Value jsScheduleParam(hl::json::kArrayType);

		if(iter_schedule->value.IsArray())
		{
			jsScheduleParam.CopyFrom(iter_schedule->value, jsParam->GetAllocator());
		}
	

		std::string strFLTWeekValue;

		boost::shared_ptr<SGVector<int>> DefaultScheduleList(boost::make_shared<SGVector<int>>());
		DefaultScheduleList->clear();
		
		for(RS_S32 type = JST_REC_NORMAL_OLD; type < JST_MAX_OLD; type++)
		{
			 
			if(!m_vScheduleType.contains(type))
			{
				continue;
			}

			bool bFLTType = (type == JST_FLT_NORMAL_OLD || type == JST_FLT_MOTION_OLD || type == JST_FLT_IO_OLD || type == JST_FLT_PIR_OLD || \
						  	 type == JST_FLT_SMART_OLD || type == JST_FLT_SD_OLD  || type == JST_FLT_VT_OLD || type == JST_FLT_PID_OLD || \
						  	 type == JST_FLT_LCD_OLD || type == JST_FLT_SOD_OLD || type == JST_FLT_PD_OLD || type == JST_FLT_FD_OLD || \
						  	 type == JST_FLT_CC_OLD || type == JST_FLT_FR_OLD || type == JST_FLT_FATT_OLD || type == JST_FLT_CD_OLD || \
						  	 type == JST_FLT_QD_OLD);
			
			BOOST_AUTO(iter_type, jsScheduleParam.Begin());
			
			do
		    {
		        if(iter_type->HasMember("schedule_type") && (*iter_type)["schedule_type"].IsString())
		        {
		            std::string scheduleType = (*iter_type)["schedule_type"].GetString();
		            std::string scheduleKey(pas8ScheduleType[type]);
					
					if(bFLTType && (strFLTWeekValue == "") && (scheduleType == "Evt_FloodLight"))
					{
						if(iter_type->HasMember("week") && (*iter_type)["week"].IsArray())
						{
							hl::json::Value jsFLTWeekValue(hl::json::kArrayType);
							jsFLTWeekValue.CopyFrom((*iter_type)["week"], jsParam->GetAllocator());
							strFLTWeekValue = convertToString(jsFLTWeekValue);
						}
					}
		            
		            if(scheduleKey == scheduleType)
		            {
		                break;
		            }
		            else
		            {
		            	iter_type++;
		                
						
						if(iter_type == jsScheduleParam.End())
					    {
					    	
					    	if(bFLTType && strFLTWeekValue != "")
							{
								hl::json::document jsdocFLTWeekValue;
								jsdocFLTWeekValue.SetArray();
								convertToJson(jsdocFLTWeekValue, strFLTWeekValue);

								hl::json::Value jsFLTWeekValue(hl::json::kArrayType);
								jsFLTWeekValue.CopyFrom(jsdocFLTWeekValue, jsParam->GetAllocator());

								hl::json::document jsdocFLTSchedule;
								jsdocFLTSchedule.SetObject();
								jsdocFLTSchedule.AddMember("schedule_type", scheduleKey, jsParam->GetAllocator());
								jsdocFLTSchedule.AddMember("week", jsFLTWeekValue, jsParam->GetAllocator());
								
								SetScheduleParameter((JsonScheduleTypeOld)type, jsdocFLTSchedule);
							}
							else
							{
					    		DefaultScheduleList->append(type);
							}
					    }
		            }
		        }
		    }while(iter_type != jsScheduleParam.End());
		}
		
		if(!DefaultScheduleList->empty())
		{
			DefaultParameter(JPT_SCHEDULE_OLD, DefaultScheduleList, RS_TRUE);

			GetParameter(jsParam);
		}
	}
	
	return RS_TRUE;
}

RS_VOID IpcParameter::DefaultParameter(const JsonParamTypeOld_E type, boost::shared_ptr<SGVector<int>> DefaultScheduleList, RS_BOOL bSyncMapSchedule)
{
	if(type >= JPT_MAX_OLD)
	{
		DEBUG("error json param type: %d ...", type);
		return;
	}

	 
	if(!m_vJsonParamType.contains(type))
	{
		DEBUG("Json Param Type = %d is not support", type);
		return;
	}
	
	DEBUG("Default Json Param Type: %d", type);

	boost::shared_ptr<hl::json::document> spcltmpDom(boost::make_shared<hl::json::document>());
	GetParameter(type, spcltmpDom);

	if(spcltmpDom->IsObject())
	{
		BOOST_AUTO(iter_type, spcltmpDom->FindMember(pcs8JsonParamIndex[type]));
		if(iter_type != spcltmpDom->MemberEnd())
		{
			spcltmpDom->RemoveMember(pcs8JsonParamIndex[type]);
		}
	}

	hl::json::Value objDefaultValue;

	switch(type)
	{
		case JPT_MOBILEINFO_OLD:
		{
			objDefaultValue.SetArray();
		}
			break;
		case JPT_PEEKLIOCFG_OLD:
		{
			objDefaultValue.SetObject();
		}
			break;
		case JPT_SCHEDULE_OLD:
		{
			objDefaultValue.SetArray();

			if (DefaultScheduleList != NULL)
			{
				for (SGVector<int>::iterator m = DefaultScheduleList->begin(); m != DefaultScheduleList->end(); m++)
				{
					 
					if (!m_vScheduleType.contains(*m))
					{
						continue;
					}
					
					hl::json::document objScheduleValue;
					objScheduleValue.SetObject();
					convertToJson(objScheduleValue, m_mapDefaultSchedule[*m]);
					UpdateSchedule((JsonScheduleTypeOld)*m, objScheduleValue);
				}
				
				pthread_rwlock_rdlock(&m_curScheduleLock);
				objDefaultValue.CopyFrom(m_docCurScheduleValue, spcltmpDom->GetAllocator());
				pthread_rwlock_unlock(&m_curScheduleLock);
			}
			else
			{
				for (SGVector<unsigned int>::iterator m = m_vScheduleType.begin(); m != m_vScheduleType.end(); m++)
				{
					hl::json::Value valScheduleValue(hl::json::kObjectType);
					hl::json::document docScheduleValue;
					docScheduleValue.SetObject();
					
					convertToJson(docScheduleValue, m_mapDefaultSchedule[*m]);

					valScheduleValue.CopyFrom(docScheduleValue, spcltmpDom->GetAllocator());
					objDefaultValue.PushBack(valScheduleValue, spcltmpDom->GetAllocator());
				}
			}
		}
			break;
		case JPT_RECOVERPWD_OLD:
		{
			objDefaultValue.SetObject();
			objDefaultValue.AddMember("useAnswer", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("useEmail", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("useCertificate", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("useSuperPwd", 0, spcltmpDom->GetAllocator());

			hl::json::Value arrQuestionValue(hl::json::kArrayType);
			for(int i = 0; i < 3; ++i)
			{
				arrQuestionValue.PushBack(i + 1, spcltmpDom->GetAllocator());
			}
			objDefaultValue.AddMember("question", arrQuestionValue, spcltmpDom->GetAllocator());

			hl::json::Value arrAnswerValue(hl::json::kArrayType);
			for(int i = 0; i < 3; ++i)
			{
				arrAnswerValue.PushBack("", spcltmpDom->GetAllocator());
			}
			objDefaultValue.AddMember("answer", arrAnswerValue, spcltmpDom->GetAllocator());

			objDefaultValue.AddMember("email", "", spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("emailCode", "", spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("certificate", "", spcltmpDom->GetAllocator());
		}
			break;
		#if defined(_SUPPORT_INT_V3_)
		case JPT_AIFACEATD_OLD:
		{
			objDefaultValue.SetObject();
			objDefaultValue.AddMember("SndEab", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("SndMode", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("SndWkOrDay", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("WkDays", 0x1f, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("GrpsId", 0xffff, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("SndTm", "08:30:00", spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("OnDtTm", "08:30:00", spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("OffDtTm", "17:30:00", spcltmpDom->GetAllocator());
		}
			break;
		case JPT_HEATMAP_OLD:
		{
			objDefaultValue.SetObject();
			objDefaultValue.AddMember("ChnSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("RuleSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("RuleType", 0, spcltmpDom->GetAllocator());

			Line_t stRuleLine[8] = {0};
			hl::json::Value arrRuleLine(hl::json::kArrayType);
			for(int i = 0; i < 8; ++i)
			{
				hl::json::Value objRuleLine(hl::json::kObjectType);
				objRuleLine.AddMember("x1", stRuleLine[i].StartX, spcltmpDom->GetAllocator());
				objRuleLine.AddMember("y1", stRuleLine[i].StartY, spcltmpDom->GetAllocator());
				objRuleLine.AddMember("x2", stRuleLine[i].EndX, spcltmpDom->GetAllocator());
				objRuleLine.AddMember("y2", stRuleLine[i].EndY, spcltmpDom->GetAllocator());
				arrRuleLine.PushBack(objRuleLine, spcltmpDom->GetAllocator());
			}

			objDefaultValue.AddMember("RuleLine", arrRuleLine, spcltmpDom->GetAllocator());
		}
			break;
		case JPT_AIFACEATT_OLD:
		{
			objDefaultValue.SetObject();
			objDefaultValue.AddMember("alarm_type", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("latch_time", 5, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("record_enable", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("post_recording", 5, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("send_email", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("ftp_picture_upload", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("picture_to_cloud", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("DeterrenceLinkSwitch", 0, spcltmpDom->GetAllocator());
			
			hl::json::Value arrAlarmOut(hl::json::kArrayType);
			
			for(int i = 0; i < MAX_ALARMIO_GROUPNUM; ++i)
			{
				arrAlarmOut.PushBack(0, spcltmpDom->GetAllocator());
			}
			
			objDefaultValue.AddMember("alarm_out", arrAlarmOut, spcltmpDom->GetAllocator());
		}
			break;
		case JPT_SVD_SMART_OLD:
		case JPT_FDD_SMART_OLD:
		case JPT_BBD_SMART_OLD:
		{
			objDefaultValue.SetObject();
			objDefaultValue.AddMember("switch", 1, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("work_symbol", 2, spcltmpDom->GetAllocator());  
			
			if(type == JPT_FDD_SMART_OLD)
			{
				objDefaultValue.AddMember("human_symbol", 2, spcltmpDom->GetAllocator());
				objDefaultValue.AddMember("regional_population", 0, spcltmpDom->GetAllocator());
				objDefaultValue.AddMember("work_detection_time", 2, spcltmpDom->GetAllocator());
				objDefaultValue.AddMember("human_detection_time", 60, spcltmpDom->GetAllocator());
				objDefaultValue.AddMember("work_intensity", 10, spcltmpDom->GetAllocator());
				objDefaultValue.AddMember("work_switch", 1, spcltmpDom->GetAllocator());
				objDefaultValue.AddMember("detection_type", 0, spcltmpDom->GetAllocator()); 
				objDefaultValue.AddMember("is_full_target", 0, spcltmpDom->GetAllocator());
			}
			else if(type == JPT_BBD_SMART_OLD)
			{
				objDefaultValue.AddMember("human_symbol", 1, spcltmpDom->GetAllocator());
				objDefaultValue.AddMember("regional_population", 0, spcltmpDom->GetAllocator());
				objDefaultValue.AddMember("work_intensity", 50, spcltmpDom->GetAllocator());
				objDefaultValue.AddMember("human_detection_time", 2, spcltmpDom->GetAllocator());
				objDefaultValue.AddMember("work_detection_time", 2, spcltmpDom->GetAllocator());
				objDefaultValue.AddMember("is_full_target", 0, spcltmpDom->GetAllocator());
			}			
			else if(type == JPT_SVD_SMART_OLD)
			{
				objDefaultValue.AddMember("human_symbol", 0, spcltmpDom->GetAllocator());
				objDefaultValue.AddMember("regional_population", 1, spcltmpDom->GetAllocator());
				objDefaultValue.AddMember("work_detection_time", 300, spcltmpDom->GetAllocator());
				objDefaultValue.AddMember("human_detection_time", 300, spcltmpDom->GetAllocator());
				objDefaultValue.AddMember("work_intensity", 2, spcltmpDom->GetAllocator());
				objDefaultValue.AddMember("detection_type", 0, spcltmpDom->GetAllocator()); 
				objDefaultValue.AddMember("work_switch", 1, spcltmpDom->GetAllocator());
				objDefaultValue.AddMember("detection_type", 0, spcltmpDom->GetAllocator()); 
				objDefaultValue.AddMember("is_full_target", 1, spcltmpDom->GetAllocator());
			}

			hl::json::Value ruleItem(hl::json::kObjectType);
			
			for(int i = 0; i < 4; ++i)
			{
				hl::json::Value posItem(hl::json::kObjectType);
				hl::json::Value rulenum(hl::json::kObjectType);
				
				if(type == JPT_FDD_SMART_OLD)
				{
					if(i == 0) 
					{
						rulenum.AddMember("x1", 334, spcltmpDom->GetAllocator());
						rulenum.AddMember("y1", 259, spcltmpDom->GetAllocator());
						rulenum.AddMember("x2", 369, spcltmpDom->GetAllocator());
						rulenum.AddMember("y2", 259, spcltmpDom->GetAllocator());
						rulenum.AddMember("x3", 369, spcltmpDom->GetAllocator());
						rulenum.AddMember("y3", 316, spcltmpDom->GetAllocator());
						rulenum.AddMember("x4", 334, spcltmpDom->GetAllocator());
						rulenum.AddMember("y4", 316, spcltmpDom->GetAllocator());
					}
					else
					{
						rulenum.AddMember("x1", 0, spcltmpDom->GetAllocator());
						rulenum.AddMember("y1", 0, spcltmpDom->GetAllocator());
						rulenum.AddMember("x2", 0, spcltmpDom->GetAllocator());
						rulenum.AddMember("y2", 0, spcltmpDom->GetAllocator());
						rulenum.AddMember("x3", 0, spcltmpDom->GetAllocator());
						rulenum.AddMember("y3", 0, spcltmpDom->GetAllocator());
						rulenum.AddMember("x4", 0, spcltmpDom->GetAllocator());
						rulenum.AddMember("y4", 0, spcltmpDom->GetAllocator());
					}
				}
				else if(type == JPT_BBD_SMART_OLD)
				{
					if(i == 0) 
					{
						rulenum.AddMember("x1", 176, spcltmpDom->GetAllocator());
						rulenum.AddMember("y1", 259, spcltmpDom->GetAllocator());
						rulenum.AddMember("x2", 528, spcltmpDom->GetAllocator());
						rulenum.AddMember("y2", 259, spcltmpDom->GetAllocator());
						rulenum.AddMember("x3", 528, spcltmpDom->GetAllocator());
						rulenum.AddMember("y3", 316, spcltmpDom->GetAllocator());
						rulenum.AddMember("x4", 176, spcltmpDom->GetAllocator());
						rulenum.AddMember("y4", 316, spcltmpDom->GetAllocator());
					}
					else
					{
						rulenum.AddMember("x1", 0, spcltmpDom->GetAllocator());
						rulenum.AddMember("y1", 0, spcltmpDom->GetAllocator());
						rulenum.AddMember("x2", 0, spcltmpDom->GetAllocator());
						rulenum.AddMember("y2", 0, spcltmpDom->GetAllocator());
						rulenum.AddMember("x3", 0, spcltmpDom->GetAllocator());
						rulenum.AddMember("y3", 0, spcltmpDom->GetAllocator());
						rulenum.AddMember("x4", 0, spcltmpDom->GetAllocator());
						rulenum.AddMember("y4", 0, spcltmpDom->GetAllocator());
					}

				}	
				else if(type == JPT_SVD_SMART_OLD)
				{
					if(i == 0) 
					{
						rulenum.AddMember("x1", 30, spcltmpDom->GetAllocator());
						rulenum.AddMember("y1", 30, spcltmpDom->GetAllocator());
						rulenum.AddMember("x2", 674, spcltmpDom->GetAllocator());
						rulenum.AddMember("y2", 30, spcltmpDom->GetAllocator());
						rulenum.AddMember("x3", 674, spcltmpDom->GetAllocator());
						rulenum.AddMember("y3", 536, spcltmpDom->GetAllocator());
						rulenum.AddMember("x4", 30, spcltmpDom->GetAllocator());
						rulenum.AddMember("y4", 536, spcltmpDom->GetAllocator());
					}
					else
					{
						rulenum.AddMember("x1", 0, spcltmpDom->GetAllocator());
						rulenum.AddMember("y1", 0, spcltmpDom->GetAllocator());
						rulenum.AddMember("x2", 0, spcltmpDom->GetAllocator());
						rulenum.AddMember("y2", 0, spcltmpDom->GetAllocator());
						rulenum.AddMember("x3", 0, spcltmpDom->GetAllocator());
						rulenum.AddMember("y3", 0, spcltmpDom->GetAllocator());
						rulenum.AddMember("x4", 0, spcltmpDom->GetAllocator());
						rulenum.AddMember("y4", 0, spcltmpDom->GetAllocator());
					}
				}	  
				
				posItem.AddMember("rule_rect", rulenum, spcltmpDom->GetAllocator());

				switch(i)
				{
					case 0:
						ruleItem.AddMember("rule_number1", posItem, spcltmpDom->GetAllocator());
						break;
					case 1:
						ruleItem.AddMember("rule_number2", posItem, spcltmpDom->GetAllocator());
						break;
					case 2:
						ruleItem.AddMember("rule_number3", posItem, spcltmpDom->GetAllocator());
						break;
					case 3:
						ruleItem.AddMember("rule_number4", posItem, spcltmpDom->GetAllocator());
						break;
					default:
						break;
				}
			}
			
			objDefaultValue.AddMember("rule_info", ruleItem, spcltmpDom->GetAllocator());
		}
			break;
		case JPT_OPD_SMART_OLD:
		{
			objDefaultValue.SetObject();
			objDefaultValue.AddMember("switch", 1, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("detain_time", 100, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("opd_sensitive", 2, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("rule_number", 1, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("bike", 1, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("car", 1, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("motobike", 1, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("bus", 1, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("truck", 1, spcltmpDom->GetAllocator());	

			hl::json::Value ruleItem(hl::json::kObjectType);
			
			for(int i = 0; i < 4; ++i)
			{
				hl::json::Value posItem(hl::json::kObjectType);
				hl::json::Value rulenum(hl::json::kObjectType);

				if(i == 0) 
				{
					rulenum.AddMember("x1", 30, spcltmpDom->GetAllocator());
					rulenum.AddMember("y1", 30, spcltmpDom->GetAllocator());
					rulenum.AddMember("x2", 674, spcltmpDom->GetAllocator());
					rulenum.AddMember("y2", 30, spcltmpDom->GetAllocator());
					rulenum.AddMember("x3", 674, spcltmpDom->GetAllocator());
					rulenum.AddMember("y3", 536, spcltmpDom->GetAllocator());
					rulenum.AddMember("x4", 30, spcltmpDom->GetAllocator());
					rulenum.AddMember("y4", 536, spcltmpDom->GetAllocator());
				}
				else
				{
					rulenum.AddMember("x1", 0, spcltmpDom->GetAllocator());
					rulenum.AddMember("y1", 0, spcltmpDom->GetAllocator());
					rulenum.AddMember("x2", 0, spcltmpDom->GetAllocator());
					rulenum.AddMember("y2", 0, spcltmpDom->GetAllocator());
					rulenum.AddMember("x3", 0, spcltmpDom->GetAllocator());
					rulenum.AddMember("y3", 0, spcltmpDom->GetAllocator());
					rulenum.AddMember("x4", 0, spcltmpDom->GetAllocator());
					rulenum.AddMember("y4", 0, spcltmpDom->GetAllocator());
				}

				posItem.AddMember("rule_rect", rulenum, spcltmpDom->GetAllocator());

				switch(i)
				{
					case 0:
						ruleItem.AddMember("rule_number1", posItem, spcltmpDom->GetAllocator());
						break;
					case 1:
						ruleItem.AddMember("rule_number2", posItem, spcltmpDom->GetAllocator());
						break;
					case 2:
						ruleItem.AddMember("rule_number3", posItem, spcltmpDom->GetAllocator());
						break;
					case 3:
						ruleItem.AddMember("rule_number4", posItem, spcltmpDom->GetAllocator());
						break;
					default:
						break;
				}
			}
			
			objDefaultValue.AddMember("rule_info", ruleItem, spcltmpDom->GetAllocator());
		}
			break;
		case JPT_CROWDAREA_OLD:
		{
			const RS_S8 *s8RuleNumName[] = {"RuleNo1", "RuleNo2", "RuleNo3", "RuleNo4"};
			
			objDefaultValue.SetObject();
			objDefaultValue.AddMember("ChnSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("Sensitive", 1, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("IVALines", 1, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("MaxPixel", 640, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("MinPixel", 32, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("MaxDetNum", 50, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("Scene", 1, spcltmpDom->GetAllocator());

			 
			hl::json::Value arrRuleInfo(hl::json::kArrayType);

			for(RS_S32 n = 0; n < 1/*MAX_RULES_NUM*/; n++)
			{
				hl::json::Value objRuleInfo(hl::json::kObjectType);
				hl::json::Value objRuleNum(hl::json::kObjectType);
				
				objRuleNum.AddMember("RuleSwitch", 1, spcltmpDom->GetAllocator());
				
				hl::json::Value arrRuleLine(hl::json::kArrayType);

				RS_U32 u32PointsX[8] = {30, 240, 465, 675, 675, 465, 240, 30};
				RS_U32 u32PointsY[8] = {175, 30, 30, 175, 400, 545, 545, 400};

				 
				for(int p = 0; p < CD_RULE_POINTS; ++p)
				{
					arrRuleLine.PushBack(u32PointsX[p], spcltmpDom->GetAllocator());
					arrRuleLine.PushBack(u32PointsY[p], spcltmpDom->GetAllocator());
				}
				
				objRuleNum.AddMember("RuleLine", arrRuleLine, spcltmpDom->GetAllocator());
				
				objRuleInfo.AddMember(rapidjson::GenericStringRef<char>(s8RuleNumName[n]), objRuleNum, spcltmpDom->GetAllocator());
				arrRuleInfo.PushBack(objRuleInfo, spcltmpDom->GetAllocator());
			}
			
			objDefaultValue.AddMember("RuleInfo", arrRuleInfo, spcltmpDom->GetAllocator());
			
			hl::json::Value arrAlarmOut(hl::json::kArrayType);
			
			for(int i = 0; i < MAX_ALARMIO_GROUPNUM; ++i)
			{
				arrAlarmOut.PushBack(0, spcltmpDom->GetAllocator());
			}
			
			objDefaultValue.AddMember("AlarmOut", arrAlarmOut, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("LatchTime", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("RecordSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("RecordPostTime", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("EmailSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("FTPPicSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("CloudPicSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("FTPVdSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("CloudVdSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("PushSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("DeterrenceLinkSwitch", 0, spcltmpDom->GetAllocator());
		}
			break;
		case JPT_CROWDQUE_OLD:
		{
			const RS_S8 *s8RuleNumName[] = {"RuleNo1", "RuleNo2", "RuleNo3", "RuleNo4"};
			
			objDefaultValue.SetObject();
			objDefaultValue.AddMember("ChnSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("Sensitive", 1, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("IVALines", 1, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("MaxProTime", 60, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("MaxPixel", 640, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("MinPixel", 32, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("MaxDetNum", 10, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("Scene", 1, spcltmpDom->GetAllocator());

			 
			hl::json::Value arrRuleInfo(hl::json::kArrayType);

			for(RS_S32 n = 0; n < 1/*MAX_RULES_NUM*/; n++)
			{
				hl::json::Value objRuleInfo(hl::json::kObjectType);
				hl::json::Value objRuleNum(hl::json::kObjectType);
				
				objRuleNum.AddMember("RuleSwitch", 1, spcltmpDom->GetAllocator());
				
				hl::json::Value arrRuleLine(hl::json::kArrayType);

				RS_U32 u32PointsX[8] = {30, 240, 465, 675, 675, 465, 240, 30};
				RS_U32 u32PointsY[8] = {175, 30, 30, 175, 400, 545, 545, 400};

				 
				for(int p = 0; p < CD_RULE_POINTS; ++p)
				{
					arrRuleLine.PushBack(u32PointsX[p], spcltmpDom->GetAllocator());
					arrRuleLine.PushBack(u32PointsY[p], spcltmpDom->GetAllocator());
				}
				
				objRuleNum.AddMember("RuleLine", arrRuleLine, spcltmpDom->GetAllocator());
				
				objRuleInfo.AddMember(rapidjson::GenericStringRef<char>(s8RuleNumName[n]), objRuleNum, spcltmpDom->GetAllocator());
				arrRuleInfo.PushBack(objRuleInfo, spcltmpDom->GetAllocator());
			}
			
			objDefaultValue.AddMember("RuleInfo", arrRuleInfo, spcltmpDom->GetAllocator());
			
			hl::json::Value arrAlarmOut(hl::json::kArrayType);

			for(int i = 0; i < MAX_ALARMIO_GROUPNUM; ++i)
			{
				arrAlarmOut.PushBack(0, spcltmpDom->GetAllocator());
			}
			
			objDefaultValue.AddMember("AlarmOut", arrAlarmOut, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("LatchTime", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("RecordSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("RecordPostTime", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("EmailSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("FTPPicSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("CloudPicSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("FTPVdSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("CloudVdSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("PushSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("DeterrenceLinkSwitch", 0, spcltmpDom->GetAllocator());
		}
			break;
		case JPT_LPD_OLD:
		{
			const RS_S8 *s8RuleNumName[] = {"RuleNo1", "RuleNo2", "RuleNo3", "RuleNo4"};
			
			objDefaultValue.SetObject();
			objDefaultValue.AddMember("ChnSwitch", 0, spcltmpDom->GetAllocator());
			
			hl::json::Value arrAlarmOut(hl::json::kArrayType);
			
			for(int i = 0; i < MAX_ALARMIO_GROUPNUM; ++i)
			{
				arrAlarmOut.PushBack(0, spcltmpDom->GetAllocator());
			}
			
			objDefaultValue.AddMember("AlarmOut", arrAlarmOut, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("AlarmOutTime", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("RecordSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("RecordDelayTime", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("EmailSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("FtpPicSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("FtpVdSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("CloudPicSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("CloudVdSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("DeterrenceLinkSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("SnapInterval", 2, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("DetectMode", 1, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("Sensitive", 60, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("DrawLineSwitch", 1, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("SnapModel", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("SnapFrameNum", 1, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("MaxPixel", 640, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("MinPixel", 64, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("DetectRange", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("DetectType", 0, spcltmpDom->GetAllocator());
	#ifdef __PLATFORM_NT9852X__
			objDefaultValue.AddMember("LPDEnhance", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("DayEnhanceLevel", 60, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("NightEnhanceLevel", 50, spcltmpDom->GetAllocator());
	#else
			objDefaultValue.AddMember("LPDEnhance", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("DayEnhanceLevel", 220, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("NightEnhanceLevel", 99, spcltmpDom->GetAllocator());
	#endif

			 
			hl::json::Value arrRuleInfo(hl::json::kArrayType);

			for(RS_S32 n = 0; n < 1/*MAX_RULES_NUM*/; n++)
			{
				hl::json::Value objRuleInfo(hl::json::kObjectType);
				hl::json::Value objRuleNum(hl::json::kObjectType);
				
				objRuleNum.AddMember("RuleSwitch", 1, spcltmpDom->GetAllocator());
				
				hl::json::Value arrRuleLine(hl::json::kArrayType);

				RS_U32 u32PointsX[4] = {30, 30, 675, 675};
				RS_U32 u32PointsY[4] = {30, 545, 545, 30};

				 
				for(int p = 0; p < 4; ++p)
				{
					arrRuleLine.PushBack(u32PointsX[p], spcltmpDom->GetAllocator());
					arrRuleLine.PushBack(u32PointsY[p], spcltmpDom->GetAllocator());
				}
				objRuleNum.AddMember("RuleLine", arrRuleLine, spcltmpDom->GetAllocator());
				
				objRuleInfo.AddMember(rapidjson::GenericStringRef<char>(s8RuleNumName[n]), objRuleNum, spcltmpDom->GetAllocator());
				arrRuleInfo.PushBack(objRuleInfo, spcltmpDom->GetAllocator());
			}
			
			objDefaultValue.AddMember("RuleInfo", arrRuleInfo, spcltmpDom->GetAllocator());
		}
			break;
		case JPT_RSD_OLD:
		{
			objDefaultValue.SetObject();
			objDefaultValue.AddMember("ChnSwitch", 0, spcltmpDom->GetAllocator());
			
			hl::json::Value arrAlarmOut(hl::json::kArrayType);
			
			for(int i = 0; i < MAX_ALARMIO_GROUPNUM; ++i)
			{
				arrAlarmOut.PushBack(0, spcltmpDom->GetAllocator());
			}
			
			objDefaultValue.AddMember("AlarmOut", arrAlarmOut, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("AlarmOutTime", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("RecordSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("RecordDelayTime", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("EmailSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("FtpPicSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("FtpVdSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("CloudPicSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("CloudVdSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("DeterrenceLinkSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("DetectType", 1, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("Sensitive", 60, spcltmpDom->GetAllocator());
		}
			break;
		#endif
		case JPT_USERLOGININFO_OLD:
		{
			objDefaultValue.SetObject();
			const RS_S8 *pcs8UserIndex[] = 
			{
				"ADMIN",
				"USER1",
				"USER2",
				"USER3",
				"USER4",
				"USER5",
				"USER6"
			};
			int max_session_count = 3;
	#if defined(__PLATFORM_MTK_SSC335X__) || defined(_SDK_SC30KD_64M_)
			max_session_count = 2;
	#elif defined(_SDK_SC327DE_128M_)
			max_session_count = 2;
	#endif
			for(int i = 0;i < MAX_USER_NUM ;i++)
			{
				hl::json::Value objUserInfo(hl::json::kObjectType);
				hl::json::Value arrLoginInfo(hl::json::kArrayType);
				
				objUserInfo.AddMember("LoginNum", max_session_count, spcltmpDom->GetAllocator());
				for(int j = 0; j < 10; ++j)
				{
					hl::json::Value objLoginInfo(hl::json::kObjectType);
					objLoginInfo.AddMember("LoginIp", "", spcltmpDom->GetAllocator());
					objLoginInfo.AddMember("Time", "", spcltmpDom->GetAllocator());
					arrLoginInfo.PushBack(objLoginInfo, spcltmpDom->GetAllocator());
				}
				objUserInfo.AddMember("LoginInfo", arrLoginInfo, spcltmpDom->GetAllocator());
				objDefaultValue.AddMember(rapidjson::GenericStringRef<char>(pcs8UserIndex[i]), objUserInfo, spcltmpDom->GetAllocator());
			}
		}
			break;
		case JPT_AIFUNC_SCHEDULE_OLD:
		{
			objDefaultValue.SetObject();
			objDefaultValue.AddMember("AI_Schedule", 0, spcltmpDom->GetAllocator());
		}
			break;
		#ifdef __RS_DOME__
		case JPT_PTZ_OLD:
		{	
			objDefaultValue.SetObject();
			hl::json::Value objPtzTrackValue;
			objPtzTrackValue.SetObject();
			objPtzTrackValue.AddMember("AutoTrackSwitch", 0, spcltmpDom->GetAllocator());
			objPtzTrackValue.AddMember("TrackPresetCusPos", 255, spcltmpDom->GetAllocator());
			objPtzTrackValue.AddMember("TrackingZoomRatio", 1, spcltmpDom->GetAllocator());
			objPtzTrackValue.AddMember("TrackingDuration", 60, spcltmpDom->GetAllocator());
			objPtzTrackValue.AddMember("PDTrackSwitch", 0, spcltmpDom->GetAllocator());
			//objPtzTrackValue.AddMember("PIDTrackSwitch", 0, spcltmpDom->GetAllocator());
			//objPtzTrackValue.AddMember("LCDTrackSwitch", 0, spcltmpDom->GetAllocator());
		
	
			objDefaultValue.AddMember("PtzTrack", objPtzTrackValue, spcltmpDom->GetAllocator());
			
			hl::json::Value objPtzWatchValue;
			objPtzWatchValue.SetObject();
			objPtzWatchValue.AddMember("watch_mode_time", 20, spcltmpDom->GetAllocator());
			objPtzWatchValue.AddMember("watch_mode_mode", PTZ_WATCH_DEFAULT_CRUISE, spcltmpDom->GetAllocator());
			objPtzWatchValue.AddMember("watch_mode_num", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("PtzWatch", objPtzWatchValue, spcltmpDom->GetAllocator());

			hl::json::Value objPtzLineScan;
			objPtzLineScan.SetObject();
			objPtzLineScan.AddMember("line_scan_area", 0, spcltmpDom->GetAllocator());
			objPtzLineScan.AddMember("line_scan_speed", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("PtzLineScan", objPtzLineScan, spcltmpDom->GetAllocator());


			hl::json::Value objPtzTourValue;
			objPtzTourValue.SetObject();
			hl::json::Value arrTrace(hl::json::kArrayType);
			objPtzTourValue.AddMember("trace_1", arrTrace, spcltmpDom->GetAllocator());
			arrTrace.SetArray();
			objPtzTourValue.AddMember("trace_2", arrTrace, spcltmpDom->GetAllocator());
			arrTrace.SetArray();
			objPtzTourValue.AddMember("trace_3", arrTrace, spcltmpDom->GetAllocator());
			arrTrace.SetArray();
			objPtzTourValue.AddMember("trace_4", arrTrace, spcltmpDom->GetAllocator());
			objPtzTourValue.AddMember("trace_interval", 20, spcltmpDom->GetAllocator());
			objPtzTourValue.AddMember("trace_state", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("PtzTour", objPtzTourValue, spcltmpDom->GetAllocator());

			hl::json::Value objPtzPatternScan;
			objPtzPatternScan.SetObject();
			hl::json::Value arrPatternTrace(hl::json::kArrayType);
			bool bInitTrace = false;
			for(int i = 0; i < 4; ++i)
			{
				arrPatternTrace.PushBack(bInitTrace, spcltmpDom->GetAllocator());
			}
			objPtzPatternScan.AddMember("pattern_track", arrPatternTrace, spcltmpDom->GetAllocator());
			objPtzPatternScan.AddMember("pattern_state", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("PtzPatternScan", objPtzPatternScan, spcltmpDom->GetAllocator());

			hl::json::Value objPtzPanTilt;
			objPtzPanTilt.SetObject();
			objPtzPanTilt.AddMember("is_set_step", 0, spcltmpDom->GetAllocator());
			objPtzPanTilt.AddMember("save_pan_step", 0, spcltmpDom->GetAllocator());
			objPtzPanTilt.AddMember("save_tilt_step", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("PtzPanTilt", objPtzPanTilt, spcltmpDom->GetAllocator());

			const DomeParamOld_t* pstDomeParam = IpcParameter::Instance()->GetJsonParamrToStructParam<DomeParamOld_t>(JPT_PTZ_OLD);
			RS_U32 u32PointTimesNum = pstDomeParam->stDomePointParam.u32PointTimesNum;
			hl::json::Value objPtzPoint;
			objPtzPoint.SetObject();
			if(u32PointTimesNum != 0)
			{
				
				objPtzPoint.AddMember("point_times_num", u32PointTimesNum, spcltmpDom->GetAllocator());
			}
			else
			{
				objPtzPoint.AddMember("point_times_num", 0, spcltmpDom->GetAllocator());
			}
			objDefaultValue.AddMember("PtzPoint", objPtzPoint, spcltmpDom->GetAllocator());
		}
			break;
		#endif
		case JPT_PUSHMSGPARAM_OLD:
		{
			objDefaultValue.SetObject();
			objDefaultValue.AddMember("hddPush", 1, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("hddPushSub", 0xff, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("motionAlarm", 1, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("ioAlarm", 1, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("pirAlarm", 1, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("smartAlarm", 1, spcltmpDom->GetAllocator());
		}
			break;
		case JPT_EXTENDEDPARAM_OLD:
		{
			objDefaultValue.SetObject();
			objDefaultValue.AddMember("dropboxTokenEx", "", spcltmpDom->GetAllocator());
		}
			break;
		case JPT_DETERRENCEPARAM_OLD:
		{
			objDefaultValue.SetObject();
			objDefaultValue.AddMember("FloodLightLinkSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("WarningLightLinkSwitch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("SirenLinkSwitch", 0, spcltmpDom->GetAllocator());
		}
			break;
		#if defined(_SUPPORT_NETWORK_IEEE8021X_)
		case JPT_IEEE8021X_OLD:
		{
			objDefaultValue.SetObject();
			objDefaultValue.AddMember("user_name", "name", spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("password", "password", spcltmpDom->GetAllocator());

			hl::json::Value objhttpca_certValue;
			objhttpca_certValue.SetObject();
			hl::json::Value arrca_custom_size(hl::json::kArrayType);
			for(int i = 0; i < 2; ++i)
			{
				arrca_custom_size.PushBack(1, spcltmpDom->GetAllocator());
			}
			objhttpca_certValue.AddMember("https_custom_size", arrca_custom_size, spcltmpDom->GetAllocator());
		   
			objhttpca_certValue.AddMember("https_custom_integrality", "https_custom_integrality", spcltmpDom->GetAllocator());
			objhttpca_certValue.AddMember("https_custom_certificate", "https_custom_integrality", spcltmpDom->GetAllocator());
		
			objDefaultValue.AddMember("http_ca_cert", objhttpca_certValue, spcltmpDom->GetAllocator());

			hl::json::Value objhttpclient_certValue;
			objhttpclient_certValue.SetObject();
			hl::json::Value arrcli_custom_size(hl::json::kArrayType);
			for(int i = 0; i < 2; ++i)
			{
				arrcli_custom_size.PushBack(1, spcltmpDom->GetAllocator());
			}
			objhttpclient_certValue.AddMember("https_custom_size", arrcli_custom_size, spcltmpDom->GetAllocator());
			objhttpclient_certValue.AddMember("https_custom_integrality", "https_custom_integrality", spcltmpDom->GetAllocator());
			objhttpclient_certValue.AddMember("https_custom_certificate", "https_custom_integrality", spcltmpDom->GetAllocator());
		
			objDefaultValue.AddMember("http_client_cert", objhttpclient_certValue, spcltmpDom->GetAllocator());

			hl::json::Value objhttp_private_keyValue;
			objhttp_private_keyValue.SetObject();
			hl::json::Value arrpri_custom_size(hl::json::kArrayType);
			for(int i = 0; i < 2; ++i)
			{
				arrpri_custom_size.PushBack(1, spcltmpDom->GetAllocator());
			}
			objhttp_private_keyValue.AddMember("https_custom_size", arrpri_custom_size, spcltmpDom->GetAllocator());
			objhttp_private_keyValue.AddMember("https_custom_integrality", "https_custom_integrality", spcltmpDom->GetAllocator());
			objhttp_private_keyValue.AddMember("https_custom_certificate", "https_custom_integrality", spcltmpDom->GetAllocator());
		
			objDefaultValue.AddMember("http_private_key", objhttp_private_keyValue, spcltmpDom->GetAllocator());
			
			objDefaultValue.AddMember("private_key_password", "private_key_password", spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("ieee8021x_switch", 0, spcltmpDom->GetAllocator());
			objDefaultValue.AddMember("auth_methods", 0, spcltmpDom->GetAllocator());
			printJson(objDefaultValue);
		}
			break;
		#endif
		default:
		{
			objDefaultValue.SetObject();
			DEBUG("no such json param type: %d ...", type);
		}
			break;
	}

	spcltmpDom->AddMember(rapidjson::GenericStringRef<char>(pcs8JsonParamIndex[type]), objDefaultValue, spcltmpDom->GetAllocator());

	SET_PARAME(IpcParameter::Instance(),type, spcltmpDom,RS_FALSE);
	
	/* 
 
 
	*/
	if((type == JPT_SCHEDULE_OLD) && (DefaultScheduleList == NULL))
	{
		pthread_rwlock_wrlock(&m_curScheduleLock);
		GetParameter(JPT_SCHEDULE_OLD, m_docCurScheduleValue);
		pthread_rwlock_unlock(&m_curScheduleLock);
	}

	/*
		           map 
 	*/
	if(type == JPT_SCHEDULE_OLD && bSyncMapSchedule == RS_TRUE)
	{
		for(RS_S32 enType = JST_REC_NORMAL_OLD; enType < JST_MAX_OLD; ++enType)
		{
			 
			if(!m_vScheduleType.contains(enType))
			{
				continue;
			}
			
			if((DefaultScheduleList == NULL) || (DefaultScheduleList->contains(enType)))
			{
				SyncMapScheduleForCheck(enType);
			}
		}
	}
}

RS_S8 IpcParameter::CheckParameter(const JsonParamTypeOld_E type, hl::json::Value &param, RS_BOOL bModify)
{
    switch(type)
    {
        case JPT_MOBILEINFO_OLD:
        {
            if(!param.IsArray())
            {
                DEBUG("<%s> is not array. check failed.", pcs8JsonParamIndex[type]);
            }
        }
            break;
        case JPT_PEEKLIOCFG_OLD:
        {
            if(!param.IsObject())
            {
                DEBUG("<%s> is not object. check failed.", pcs8JsonParamIndex[type]);
            }
        }
            break;
        case JPT_AIFACEATD_OLD:
        {
            if(!param.IsObject())
            {
                DEBUG("<%s> is not object. check failed.", pcs8JsonParamIndex[type]);
            }
        }
            break;
        case JPT_HEATMAP_OLD:
        {
            if(!param.IsObject())
            {
                DEBUG("<%s> is not object. check failed.", pcs8JsonParamIndex[type]);
            }
        }
            break;
        case JPT_SCHEDULE_OLD:
        {
            if(!param.IsArray())
            {
                DEBUG("<%s> is not array. check failed.", pcs8JsonParamIndex[type]);
            }
        }
            break;
		case JPT_RECOVERPWD_OLD:
		{
			if(!param.IsObject())
            {
                DEBUG("<%s> is not object. check failed.", pcs8JsonParamIndex[type]);
            }
		}
			break;
		case JPT_AIFACEATT_OLD:
		{
			if(!param.IsObject())
            {
                DEBUG("<%s> is not object. check failed.", pcs8JsonParamIndex[type]);
            }
		}
			break;
		case JPT_SVD_SMART_OLD:	
		case JPT_FDD_SMART_OLD:	
		case JPT_BBD_SMART_OLD:
		case JPT_OPD_SMART_OLD:
		{
			if(!param.IsObject())
            {
                DEBUG("<%s> is not object. check failed.", pcs8JsonParamIndex[type]);
            }
		}
			break;
		case JPT_CROWDAREA_OLD:
		{
			if(!param.IsObject())
            {
                DEBUG("<%s> is not object. check failed.", pcs8JsonParamIndex[type]);
            }
		}
			break;
		case JPT_CROWDQUE_OLD:
		{
			if(!param.IsObject())
            {
                DEBUG("<%s> is not object. check failed.", pcs8JsonParamIndex[type]);
            }
		}
			break;
		case JPT_LPD_OLD:
		{
			if(!param.IsObject())
            {
                DEBUG("<%s> is not object. check failed.", pcs8JsonParamIndex[type]);
            }
		}
			break;
		case JPT_RSD_OLD:
		{
			if(!param.IsObject())
            {
                DEBUG("<%s> is not object. check failed.", pcs8JsonParamIndex[type]);
            }
		}
			break;
		case JPT_AIFUNC_SCHEDULE_OLD:
		{
			if(!param.IsObject())
            {
                DEBUG("<%s> is not object. check failed.", pcs8JsonParamIndex[type]);
            }
		}
			break;
		case JPT_PTZ_OLD:
		{
			if(!param.IsObject())
            {
                DEBUG("<%s> is not object. check failed.", pcs8JsonParamIndex[type]);
            }
		}
			break;
		case JPT_PUSHMSGPARAM_OLD:
		{
			if(!param.IsObject())
            {
                DEBUG("<%s> is not object. check failed.", pcs8JsonParamIndex[type]);
            }
		}
			break;
		case JPT_EXTENDEDPARAM_OLD:
		{
			if(!param.IsObject())
            {
                DEBUG("<%s> is not object. check failed.", pcs8JsonParamIndex[type]);
            }
		}
			break;
		case JPT_DETERRENCEPARAM_OLD:
		{
			if(!param.IsObject())
            {
                DEBUG("<%s> is not object. check failed.", pcs8JsonParamIndex[type]);
            }
		}
			break;
		case JPT_IEEE8021X_OLD:
		{
			if(!param.IsObject())
            {
                DEBUG("<%s> is not object. check failed.", pcs8JsonParamIndex[type]);
            }
		}
			break;
        default:
            DEBUG("no such json param type: %d ...", type);
            break;
    }

    return 0;
}

