#include "rs_scene_manage.h"
#include "commondebug.h"
#include "service.h"
#include "json_param_manage.h"
#include "lightsiren_manager.h"
#include "alarmio.h"
#ifdef _SUPPORT_INT_V3_
#include "intelligent.h"
#endif

RsSceneManage::RsSceneManage() : TaskQueue(10)
{
	m_veScenesInfo.clear();
}

void RsSceneManage::GetChnScenesCondition(hl::json::Value &jvChnCondArr, hl::json::document &doc, int chn)
{
	if(CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_DLFD))
	{
		jvChnCondArr.PushBack("Face Detection", doc.GetAllocator());
	}
	if(CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_DLPD))
	{
		jvChnCondArr.PushBack("Pedestrian Vehicle", doc.GetAllocator());
	}
	if(CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_LPD))
	{
		jvChnCondArr.PushBack("License Plate", doc.GetAllocator());
	}
	if(CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_INTRUSION))
	{
		jvChnCondArr.PushBack("Intrusion", doc.GetAllocator());
	}
	if(CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_REGIONENTRANCE))
	{
		jvChnCondArr.PushBack("Region Entrance", doc.GetAllocator());
	}
	if(CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_REGIONEXITING))
	{
		jvChnCondArr.PushBack("Region Exiting", doc.GetAllocator());
	}
	if(CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_LCD))
	{
		jvChnCondArr.PushBack("Line Crossing", doc.GetAllocator());
	}
	if(CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_SOD))
	{
		jvChnCondArr.PushBack("Object Detection", doc.GetAllocator());
	}
	if(CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_CC))
	{
		jvChnCondArr.PushBack("Cross Counting", doc.GetAllocator());
	}
	if(CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_CD))
	{
		jvChnCondArr.PushBack("Crowd Density", doc.GetAllocator());
	}
	if(CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_QD))
	{
		jvChnCondArr.PushBack("Queue Length", doc.GetAllocator());
	}
	if(chn == 0 && pIpcJParmManage().getFuncSwitch()->SupportRSD)
	{
		jvChnCondArr.PushBack("Rare Sound", doc.GetAllocator());
	}
	if(CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_MD))
	{
		jvChnCondArr.PushBack("Motion", doc.GetAllocator());
	}
	if(CIntelligent::Instance()->IsChnSupportIntType(chn, E_INT_CONTROL_OD))
	{
		jvChnCondArr.PushBack("Video Tampering", doc.GetAllocator());
	}
#ifdef _SUPPORT_THERMAL_
	if(chn == 1)
	{
		jvChnCondArr.PushBack("FireDetection", doc.GetAllocator());
		jvChnCondArr.PushBack("Temperature Measurement", doc.GetAllocator());
	}
#endif	
}

void RsSceneManage::GetChnScenesAction(hl::json::Value &jvChnActionArr, hl::json::document &doc, int chn)
{
	if(pIpcJParmManage().getFuncSwitch()->FloodLightFlag)
    {
		const IpcSysJsonPara::CameraParam_t *pCamera = NULL;
		GetStructPtrM(pCamera, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);
		if (!(pIpcJParmManage().getFuncSwitch()->SupportFullColorMode && (pCamera[0].ImageSetting == 0 || pCamera[0].ImageSetting == 3)))
		{
			jvChnActionArr.PushBack("Spotlight", doc.GetAllocator());
		}
    }
    if(pIpcJParmManage().getFuncSwitch()->RedBlueLightEnable)
    {
        jvChnActionArr.PushBack("Red Blue Light", doc.GetAllocator());
    }
    if(pIpcJParmManage().getFuncSwitch()->AudioAlarmFlag)
    {
        jvChnActionArr.PushBack("Siren", doc.GetAllocator());
    }
}

void RsSceneManage::GetDevScenesAbility(hl::json::Value &jvDevScenesObj, hl::json::document &jdInfoObj)
{
	// condition
    hl::json::Value jvDevCondArr(hl::json::kArrayType);
	if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
	{
		for(int num = 0; num < pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum; num++)
		{
			std::string ioAlarmIn = std::string("IO_") + std::to_string(num + 1);
			rapidjson::Value tval(rapidjson::kStringType);
			tval.SetString(ioAlarmIn.c_str(), ioAlarmIn.size(), jdInfoObj.GetAllocator());
        	jvDevCondArr.PushBack(tval, jdInfoObj.GetAllocator());
		}
	}

	
	if(GetMaxChnNum() == 1)
	{
		GetChnScenesCondition(jvDevCondArr, jdInfoObj, 0);
	}
	jvDevScenesObj.AddMember("condition", jvDevCondArr, jdInfoObj.GetAllocator());
	
	// action
	hl::json::Value jvDevActionArr(hl::json::kArrayType);
	if(pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum)
	{
		for(int num = 0; num < pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum; num++)
		{
			std::string ioAlarmOut = std::string("IO_") + std::to_string(num + 1);
			rapidjson::Value tval(rapidjson::kStringType);
			tval.SetString(ioAlarmOut.c_str(), ioAlarmOut.size(), jdInfoObj.GetAllocator());
        	jvDevActionArr.PushBack(tval, jdInfoObj.GetAllocator());
		}
	}

	
	if(GetMaxChnNum() == 1)
	{
		GetChnScenesAction(jvDevActionArr, jdInfoObj, 0);
	}
	jvDevScenesObj.AddMember("action", jvDevActionArr, jdInfoObj.GetAllocator());
}

void RsSceneManage::GetChnScenesAbility(hl::json::Value &jvChnScenesObj, hl::json::document &jdInfoObj, int chn)
{
	// condition
	hl::json::Value jvChnCondArr(hl::json::kArrayType);
	GetChnScenesCondition(jvChnCondArr, jdInfoObj, chn);
	jvChnScenesObj.AddMember("condition", jvChnCondArr, jdInfoObj.GetAllocator());
	
	// action
	hl::json::Value jvChnActionArr(hl::json::kArrayType);
	GetChnScenesAction(jvChnActionArr, jdInfoObj, chn);
	jvChnScenesObj.AddMember("action", jvChnActionArr, jdInfoObj.GetAllocator());
}

void RsSceneManage::SetSceneInfo(const hl::json::Value &jvSceneInfoArr)
{
	RsMuteLock::RsObjLock lock(m_ScenesInfoLock);
	m_veScenesInfo.clear();
	if(jvSceneInfoArr.IsArray() && jvSceneInfoArr.Size())
    {
        hl::json::Value jvInfoArr(hl::json::kArrayType);
        std::shared_ptr<hl::json::document> jd(std::make_shared<hl::json::document>());
        for(int i = 0; i < jvSceneInfoArr.Size(); i++)
        {
            hl::json::Value jvSceneInfoItemsObj(hl::json::kObjectType);
            jvSceneInfoItemsObj.CopyFrom(jvSceneInfoArr[i], jd->GetAllocator());

			if(jvSceneInfoItemsObj.IsObject())
            {
            	SceneInfo_t scene{};
				scene.chn = -1;
				if(jvSceneInfoItemsObj.HasMember("switch") && jvSceneInfoItemsObj["switch"].IsBool())
				{
					scene.enable = jvSceneInfoItemsObj["switch"].GetBool();
				}
				if(jvSceneInfoItemsObj.HasMember("group_id") && jvSceneInfoItemsObj["group_id"].IsString())
				{
					scene.group_id = jvSceneInfoItemsObj["group_id"].GetString();
				}
				if(jvSceneInfoItemsObj.HasMember("scene_id") && jvSceneInfoItemsObj["scene_id"].IsString())
				{
					scene.scene_id = jvSceneInfoItemsObj["scene_id"].GetString();
				}
				if(jvSceneInfoItemsObj.HasMember("instruction"))
				{
					const rapidjson::Value &instruction = jvSceneInfoItemsObj["instruction"];
					if(instruction.IsObject())
					{
						if(instruction.HasMember("condition") && instruction["condition"].IsString())
						{
							scene.condition = instruction["condition"].GetString();
						}
						if(instruction.HasMember("channel") && instruction["channel"].IsInt())
						{
							scene.chn = instruction["channel"].GetInt();
						}
					}
				}
				
				 std::vector<IpcSysJsonPara::schedule_group_data> u8Schedule;
                 u8Schedule.clear();
				if (jvSceneInfoItemsObj.HasMember("schedule") && jvSceneInfoItemsObj["schedule"].IsObject())
		        {
		            const hl::json::Value &jvscheduleInfoObj = jvSceneInfoItemsObj["schedule"];
		            if(jvscheduleInfoObj.HasMember("schedule_list") && jvscheduleInfoObj["schedule_list"].IsArray())
					{
						const hl::json::Value &jvInArray = jvscheduleInfoObj["schedule_list"];
						IpcSysJsonPara::schedule_group_data tmp_data(0,0,0,0);
						if(jvInArray.IsArray() && jvInArray.Size())
						{
							 std::shared_ptr<hl::json::document> d(std::make_shared<hl::json::document>());
							 for(int i = 0; i < jvInArray.Size(); i++)
							 {
								hl::json::Value jvscheduleitemObj(hl::json::kObjectType);
            					jvscheduleitemObj.CopyFrom(jvInArray[i], d->GetAllocator());
							  	if(jvscheduleitemObj.IsObject())
							  	{
							  		if(jvscheduleitemObj.HasMember("enable") && jvscheduleitemObj["enable"].IsBool())
							  		{
										tmp_data._enable = jvscheduleitemObj["enable"].GetBool();
							  		}
									if(jvscheduleitemObj.HasMember("weekday") && jvscheduleitemObj["weekday"].IsArray())
									{
										const hl::json::Value &jvweedayAarray = jvscheduleitemObj["weekday"];
										std::string tmp;
										tmp_data._weekday = 0;
										for (auto &v : jvweedayAarray.GetArray())
										{
											tmp = v.GetString();
											if(tmp == "Sunday")
											{
												SET_BIT_UNINT(&tmp_data._weekday, 0);
											}
											else if(tmp == "Monday")
											{
												SET_BIT_UNINT(&tmp_data._weekday, 1);
											}
											else if(tmp == "Tuesday")
											{
												SET_BIT_UNINT(&tmp_data._weekday, 2);
											}
											else if(tmp == "Wednesday")
											{
												SET_BIT_UNINT(&tmp_data._weekday, 3);
											}
											else if(tmp == "Thursday")
											{
												SET_BIT_UNINT(&tmp_data._weekday, 4);
											}
											else if(tmp == "Friday")
											{
												SET_BIT_UNINT(&tmp_data._weekday, 5);
											}
											else if(tmp == "Saturday")
											{
												SET_BIT_UNINT(&tmp_data._weekday, 6);
											}
										}
									}
									
									if(jvscheduleitemObj.HasMember("start_time") && jvscheduleitemObj["start_time"].IsInt())
									{
										tmp_data._start_time = jvscheduleitemObj["start_time"].GetInt();
									}
									if(jvscheduleitemObj.HasMember("end_time") && jvscheduleitemObj["end_time"].IsInt())
									{
										tmp_data._end_time = jvscheduleitemObj["end_time"].GetInt();
									}
							  	}
								u8Schedule.push_back(tmp_data);
							 }
						}
						
						for (int ch = 0; ch != GetMaxChnNum(); ++ch)
						{
							pIpcJParmManage().SetScheduleParameter(IpcSysJsonPara::JST_SCENARIOIZATION, u8Schedule, ch);
						}
		            }
		        }
				m_veScenesInfo.push_back(scene);
            }
        }
    }
    else
    {
        CDEBUG(DBG_COLOR_RED, "clear scene_info");
        return;
    }
}

void RsSceneManage::UploadCondition(AlarmType_E eMainAlarmType, unsigned int u32Index)
{
	RsMuteLock::RsObjLock lock(m_ScenesInfoLock);
	if(!pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SCENARIOIZATION, 0))
	{
		return;
	}
	for(auto it = m_veScenesInfo.begin(); it != m_veScenesInfo.end(); it++)
    {
    	if(it->enable)
		{
			std::string groupId, sceneId;
			if(	("Face Detection" == it->condition && ALARM_FD == eMainAlarmType) ||\
				("Pedestrian Vehicle" == it->condition && ALARM_PD == eMainAlarmType) ||\
				("License Plate" == it->condition && ALARM_LPD == eMainAlarmType) ||\
				("Intrusion" == it->condition && ALARM_INTRUSION == eMainAlarmType) ||\
				("Region Entrance" == it->condition && ALARM_REGIONENTRANCE == eMainAlarmType) ||\
				("Region Exiting" == it->condition && ALARM_REGIONEXITING == eMainAlarmType) ||\
				("Line Crossing" == it->condition && ALARM_PEALINE == eMainAlarmType) ||\
				("Object Detection" == it->condition && ALARM_OSC == eMainAlarmType) ||\
				("Cross Counting" == it->condition && ALARM_CC == eMainAlarmType) ||\
				("Crowd Density" == it->condition && ALARM_CD == eMainAlarmType) ||\
				("Queue Length" == it->condition && ALARM_QD == eMainAlarmType) ||\
				("Rare Sound" == it->condition && ALARM_RSD == eMainAlarmType) ||\
				("Motion" == it->condition && ALARM_MOTION == eMainAlarmType) ||\
				("Video Tampering" == it->condition && ALARM_OD == eMainAlarmType)||\
				("FireDetection" == it->condition && ALARM_FIREDETECTION == eMainAlarmType)||\
				("Temperature Measurement" == it->condition && ALARM_MEASURE == eMainAlarmType))
			{
				if(-1 == it->chn || it->chn == u32Index)
				{
					groupId = it->group_id;
			        sceneId = it->scene_id;
				}
			}
			else if(std::string::npos != it->condition.find("IO_") && ALARM_IO == eMainAlarmType)
			{
				std::string strnum = it->condition.substr(it->condition.find("_") + 1);
				if(stoi(strnum) - 1 == u32Index)
				{
					groupId = it->group_id;
			        sceneId = it->scene_id;
				}
			}
			
			if(!groupId.empty() && !sceneId.empty())
			{
				RsSceneTask_S *pstMsgTask = new RsSceneTask_S;
		        pstMsgTask->_u8TaskType = 0;
		        pstMsgTask->_groupId = groupId;
		        pstMsgTask->_sceneId = sceneId;
		        TaskQueue::addTask(pstMsgTask);
			}
		}
	}
}

void RsSceneManage::PushCondition(RsSceneTask_S *pstTask)
{
	if(pstTask == NULL)
	{
		CDEBUG(DBG_COLOR_RED, "pstTask is null");
		return;
	}
	
	hl::json::document doc;
	doc.SetObject();
	doc.AddMember("group_id", rapidjson::StringRef(pstTask->_groupId.c_str()), doc.GetAllocator());
	doc.AddMember("scene_id", rapidjson::StringRef(pstTask->_sceneId.c_str()), doc.GetAllocator());

	rapidjson::StringBuffer buffer;
	rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
	doc.Accept(writer);

	CDEBUG(DBG_COLOR_RED, "push:%s",buffer.GetString());
	const std::function<void(bool)> cb = std::bind(&RsSceneManage::PushConditionCb, this, std::placeholders::_1);
	cloud_pro::send_request("/se/dev/exec_scene_linkage", std::make_shared<std::string>(buffer.GetString()), 15, 25, cb);
}

void RsSceneManage::PushConditionCb(bool bResult)
{
    DEBUG("bResult = %d", bResult);
}

void RsSceneManage::AddActionTask(const std::string &strRequestData)
{
	RsSceneTask_S *pstMsgTask = new RsSceneTask_S;
    pstMsgTask->_u8TaskType = 1;
    pstMsgTask->_actionData = std::move(strRequestData);
    TaskQueue::addTask(pstMsgTask);
}

void RsSceneManage::ExecAction(RsSceneTask_S *pstTask)
{
	if(pstTask == NULL)
	{
		CDEBUG(DBG_COLOR_RED, "pstTask is null");
		return;
	}

	hl::json::document jdInstructionDoc;
	jdInstructionDoc.Parse(pstTask->_actionData.c_str());
	if(jdInstructionDoc.HasParseError() || !jdInstructionDoc.IsObject())
	{
		CDEBUG(DBG_COLOR_RED, "error data:[%s]",pstTask->_actionData.c_str());
		return;
	}
	
	if(jdInstructionDoc.HasMember("instruction") && jdInstructionDoc["instruction"].IsObject())
    {
    	int chn = 0;
		unsigned char swt = SWITCH_INVALID;
        const hl::json::Value &jvInstructObj = jdInstructionDoc["instruction"];
		if(jvInstructObj.HasMember("channel") && jvInstructObj["channel"].IsInt())
        {
        	chn = jvInstructObj["channel"].GetInt();
		}
		
		if(jvInstructObj.HasMember("operate") && jvInstructObj["operate"].IsString())
        {
        	if(std::string("on") == jvInstructObj["operate"].GetString())
        	{
				swt = SWITCH_ON;
			}
			else if(std::string("off") == jvInstructObj["operate"].GetString())
        	{
				swt = SWITCH_OFF;
			}
		}
		
		if(jvInstructObj.HasMember("actions") && jvInstructObj["actions"].IsArray() && swt != SWITCH_INVALID)
        {
        	const hl::json::Value &jvInArray = jvInstructObj["actions"];
			std::string act;
			for (auto &v : jvInArray.GetArray())
			{
				act = v.GetString();
				if(pIpcJParmManage().GetTimeScheduleVaule(IpcSysJsonPara::JST_SCENARIOIZATION, 0))
				{
					if("Spotlight" == act)
		        	{
						LightSiren_Manager::Instance()->remote_config_floodlight(chn, swt, false);
					}
					else if("Red Blue Light" == act)
		        	{
						LightSiren_Manager::Instance()->remote_config_enforcerlight(swt, false);
					}
					else if("Siren" == act)
		        	{
						LightSiren_Manager::Instance()->remote_config_siren(swt, false);
					}
					else if(std::string::npos != act.find("IO_"))
		        	{
						std::string strnum = act.substr(act.find("_") + 1);
						int num = stoi(strnum) - 1;
						if(num < pIpcJParmManage().getFuncSwitch()->u8IOAlarmOutNum)
						{
							const IpcSysJsonPara::IOParam_t *pstIOParam = NULL;
							GetStructPtrM(pstIOParam, IpcSysJsonPara::IOParam_t, IpcSysJsonPara::TYPE_ALARM_IO);
							int s32AlarmOutTime = 5;
							switch(pstIOParam[num].AlarmOutTime)
							{
								case 0:
									s32AlarmOutTime = 5;
									break;
								case 1:
									s32AlarmOutTime = 10;
									break;
								case 2:
									s32AlarmOutTime = 20;
									break;
								case 3:
									s32AlarmOutTime = 30;
									break;
								default:
									break;
							}
							AlarmIO::Instance()->RemoteCtrlOutput(num, (swt == SWITCH_ON) ? true : false, s32AlarmOutTime);
						}
					}
				}
			}
    	}
	}
}

void RsSceneManage::taskDroped(Task *t)
{
    RsSceneTask_S *pstTask = (RsSceneTask_S *)t;
    CDEBUG(DBG_COLOR_RED, "taskCount = %d, _u8TaskType = %d, _groupId:%s, _sceneId:%s",
            TaskQueue::taskCount(), pstTask->_u8TaskType, pstTask->_groupId.c_str(), pstTask->_sceneId.c_str());
}

int RsSceneManage::processTask(Task *t)
{
    if(t == NULL)
    {
        CDEBUG(DBG_COLOR_RED, "pstTask is null");
        return -1;
    }

    RsSceneTask_S *pstTask = (RsSceneTask_S *)t;

    switch(pstTask->_u8TaskType)
    {
        case 0:
            PushCondition(pstTask);
            break;
		case 1:
			ExecAction(pstTask);
            break;
        default:
            CDEBUG(DBG_COLOR_RED, "Not match _u8TaskType = %d", pstTask->_u8TaskType);
            break;
    }
    
	return 1;
}

