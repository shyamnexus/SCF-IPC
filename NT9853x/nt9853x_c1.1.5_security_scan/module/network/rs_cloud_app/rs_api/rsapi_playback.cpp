#include "rsapi_playback.h"
#include "rsapi_userrights.h"
#include "filemanage.h"
#include "recordthread.h"
#include <sl/crypto/base64.h>
#include "mainthread.h"
#include "json_param_manage.h"
#include "rsapi_settings.h"
#include "intelligent.h"

namespace rs_api
{
    /* Url:/API/Playback/SearchRecordByMonth */
    void RsApi_SearchRecordByMonth(RsApi_HandleInfo_S &stRsApiHandleInfo)
    {
        std::string sTransfer;
        hl::json::document &jdRequestBodyObj = stRsApiHandleInfo.jdRequestBodyObj;
        hl::json::document jdResponseDataObj;
        jdResponseDataObj.SetObject();
        hl::json::document::AllocatorType &jdAllocator = jdResponseDataObj.GetAllocator();

        if(RS_FALSE == pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
        {
            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                          jdResponseDataObj, RAR_NotSupport, "Device not support");
            return;
        }
        RsApiArrayNode ndchannel("channel", &jdAllocator);
        RsApiStringNode ndchannelItems("", &jdAllocator);
        initChannelNode(ndchannelItems);


        RsApiStringNode ndStreamType("stream_type", list_of("MainStream"), 0, &jdAllocator);
        RsApiStringNode ndStartDate("start_date", &jdAllocator);
        RsApiArrayNode ndHasRecord("has_record", 1, 31, &jdAllocator);
        RsApiIntNode ndHasRecordItems("", 0, 1, &jdAllocator);

        if(RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
            ndStreamType.AddRangeToParent(jdResponseDataObj);
            ndStartDate.AddRangeToParent(jdResponseDataObj);
            hl::json::Value jvHasRecordItemsArr(hl::json::kArrayType);
            ndHasRecordItems.AddRangeToParent(jvHasRecordItemsArr);
            ndHasRecord.AddRangeToParent(jvHasRecordItemsArr, jdResponseDataObj);
        }
        else if(RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
            hl::json::Value jvchannelArr(hl::json::kArrayType);
            if (ndchannel.FindMemberFromParent(jvchannelArr, jdRequestBodyObj))
            {
                std::list<int> lstchannel;
                if (ndchannelItems.FindMemberFromParent(lstchannel, jvchannelArr))
                {
                    hl::json::Value jvChannelInfoObj(hl::json::kObjectType);
                    for (std::list<int>::iterator iter = lstchannel.begin(); iter != lstchannel.end(); iter++)
                    {
                        if(false == RsApiUserRights::Instance()->CheckUserRights(stRsApiHandleInfo.strUid, RsApiUserRights::UserRights_Playback, *iter))
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                        jdResponseDataObj, RAR_NoPermission, "No permission");
                            return;
                        }
                    }
                }
            }

            if(ndStartDate.FindMemberFromParent(sTransfer, jdRequestBodyObj))
            {
            	RS_U64 u64DayBitMapUsedInfo[MAX_MONTH_DAY] = {0};
                int s32Year = 0, s32Month = 0;
                sscanf(sTransfer.c_str(), "%02d/%04d", &s32Month, &s32Year);

                FSM_SEARCH_TYPE_S stSearchRecFileType {};
                stSearchRecFileType.u32RecordType = REC_ALL;
                stSearchRecFileType.u32Channel = 0xffff;
                stSearchRecFileType.stStart.year = s32Year - 2000;
				stSearchRecFileType.stStart.month = s32Month;
				stSearchRecFileType.stEnd.year = s32Year - 2000;
				stSearchRecFileType.stEnd.month = s32Month;
				
				RS_S32 as32StartMonth = CFileManage::Instance()->FSM_StartMonthSearch(&stSearchRecFileType, u64DayBitMapUsedInfo, 0, true);
                if(as32StartMonth < 0)
				{
                    RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                  jdResponseDataObj, RAR_OperationFailed, "Search failed");
                    return;
				}

				CFileManage::Instance()->FSM_StopRecSearch(as32StartMonth);
				
                hl::json::Value jvHasRecordItemsArr(hl::json::kArrayType);
				for(int i = 0; i < 31; i++)
				{
				    ndHasRecordItems.AddMemberToParent((u64DayBitMapUsedInfo[i] & REC_ALL) ? 1 : 0, jvHasRecordItemsArr);
				}
				
				ndHasRecord.AddMemberToParent(jvHasRecordItemsArr, jdResponseDataObj);
            }
        }
        else if(RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {
        }
        printJson(jdRequestBodyObj);
        printJson(jdResponseDataObj);
        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, jdResponseDataObj);
    }
    
    /* Url:/API/Playback/SearchRecordByDay */
    void RsApi_SearchRecordByDay(RsApi_HandleInfo_S &stRsApiHandleInfo)
    {
        int s32Value = 0;
        std::string sTransfer;
        hl::json::document &jdRequestBodyObj = stRsApiHandleInfo.jdRequestBodyObj;
        hl::json::document jdResponseDataObj;
        jdResponseDataObj.SetObject();
        hl::json::document::AllocatorType &jdAllocator = jdResponseDataObj.GetAllocator();
        
        if(RS_FALSE == pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
        {
            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                          jdResponseDataObj, RAR_NotSupport, "Device not support");
            return;
        }
        
        RsApiStringNode ndStartDate("start_date", &jdAllocator);
        RsApiStringNode ndStartTime("start_time", &jdAllocator);
        RsApiStringNode ndEndDate("end_date", &jdAllocator);
        RsApiStringNode ndEndTime("end_time", &jdAllocator);

        RsApiArrayNode ndChannelRequest("channel", 1, MAX_CHN_NUM, &jdAllocator);
        std::vector<RsApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, &jdAllocator);
        RsApiStringNode ndchannelItems("", &jdAllocator);
        initChannelNode(ndchannelItems);
        RsApiStringNode ndStreamType("stream_type", list_of("MainStream"), 0, &jdAllocator);
        RsApiArrayNode ndRecordTypeRequest("record_type", &jdAllocator);
        RsApiStringNode ndRecordTypeItems("", list_of("All")("Normal")("Others"), list_of(REC_ALL)(REC_NORMAL)(REC_OTHERS), &jdAllocator);
        
        RsApiArrayNode ndSearchResult("search_result", &jdAllocator);
        RsApiObjectNode ndSearchResultItems("", &jdAllocator);
        RsApiStringNode ndChannelResponse("channel", &jdAllocator);
        initChannelNode(ndChannelResponse);
        RsApiIntNode ndRecordId("record_id", &jdAllocator);
        RsApiIntNode ndDiskEventId("disk_event_id", &jdAllocator);
        RsApiIntNode ndFileSize("file_size", &jdAllocator);
        RsApiStringNode ndRecordTypeResponse("record_type", list_of("Normal"), list_of(REC_NORMAL), &jdAllocator);

        ndRecordTypeItems.AddDefinedValue("Motion", REC_MDALARM);
        ndRecordTypeResponse.AddDefinedValue("Motion", REC_MDALARM);

		if (pIpcJParmManage().getFuncSwitch()->u8IOAlarmInNum)
        {
        	 ndRecordTypeItems.AddDefinedValue("I/O", REC_IOALARM);
       		 ndRecordTypeResponse.AddDefinedValue("I/O", REC_IOALARM);
        }
        
        #ifdef _SUPPORT_INT_V3_
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLFD))
        {
            ndRecordTypeItems.AddDefinedValue("FaceDetection", REC_SMART_FD);
        	ndRecordTypeResponse.AddDefinedValue("FaceDetection", REC_SMART_FD);
		}

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_FR))
        {
            ndRecordTypeItems.AddDefinedValue("FaceAttributes", REC_FD_ATTRIBUTE);
        	ndRecordTypeResponse.AddDefinedValue("FaceAttributes", REC_FD_ATTRIBUTE);
        }

        if(CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_OD))
        {
            ndRecordTypeItems.AddDefinedValue("VideoTamping", REC_VTALARM);
        	ndRecordTypeResponse.AddDefinedValue("VideoTamping", REC_VTALARM);
        }

        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_DLPD))
        {
           ndRecordTypeItems.AddDefinedValue("PedestrianVehicle", REC_SMART_HD);
           ndRecordTypeResponse.AddDefinedValue("PedestrianVehicle", REC_SMART_HD);
		}
		{
        /*           Others 

		if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD) || CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD) || CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC) || CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD) || CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD) || pIpcJParmManage().getFuncSwitch()->SupportRSD)
		{
			ndRecordTypeItems.AddDefinedValue("Others", REC_OTHERS);
			ndRecordTypeResponse.AddDefinedValue("Others", REC_OTHERS);
		}*/
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LCD))
        {
            ndRecordTypeItems.AddDefinedValue("LineCrossing", REC_SMART_PEALINE);
        	ndRecordTypeResponse.AddDefinedValue("LineCrossing", REC_SMART_PEALINE);
		}

        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_SOD))
        {
            ndRecordTypeItems.AddDefinedValue("ObjectDetection", REC_SMART_OSC);
        	ndRecordTypeResponse.AddDefinedValue("ObjectDetection", REC_SMART_OSC);
		}
        
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CC))
        {
           ndRecordTypeItems.AddDefinedValue("CrossCounting", REC_SMART_CC);
           ndRecordTypeResponse.AddDefinedValue("CrossCounting", REC_SMART_CC);
		}

        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_CD))
        {
            ndRecordTypeItems.AddDefinedValue("CrowdDensity", REC_SMART_CD);
        	ndRecordTypeResponse.AddDefinedValue("CrowdDensity", REC_SMART_CD);
		}

        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_QD))
        {
            ndRecordTypeItems.AddDefinedValue("QueueLength", REC_SMART_QD);
        	ndRecordTypeResponse.AddDefinedValue("QueueLength", REC_SMART_QD);
		}

        if (pIpcJParmManage().getFuncSwitch()->SupportRSD)
        {
            ndRecordTypeItems.AddDefinedValue("RareSound", REC_SMART_RSD);
        	ndRecordTypeResponse.AddDefinedValue("RareSound", REC_SMART_RSD);
        }
        
        }
        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_LPD))
        {
           ndRecordTypeItems.AddDefinedValue("LicensePlate", REC_SMART_LPD);
           ndRecordTypeResponse.AddDefinedValue("LicensePlate", REC_SMART_LPD);
	  	}

        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_INTRUSION))
        {
            ndRecordTypeItems.AddDefinedValue("Intrusion", REC_INTRUSION);
        	ndRecordTypeResponse.AddDefinedValue("Intrusion", REC_INTRUSION);
		}

        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONENTRANCE))
        {
           ndRecordTypeItems.AddDefinedValue("RegionEntrance", REC_REGION_ENTRANCE);
           ndRecordTypeResponse.AddDefinedValue("RegionEntrance", REC_REGION_ENTRANCE);
		}

        if (CIntelligent::Instance()->HasChnSupportIntType(E_INT_CONTROL_REGIONEXITING))
        {
            ndRecordTypeItems.AddDefinedValue("RegionExiting", REC_REGION_EXITING);
        	ndRecordTypeResponse.AddDefinedValue("RegionExiting", REC_REGION_EXITING);
		}
        #endif
    #ifdef _SUPPORT_THERMAL_
        ndRecordTypeItems.AddDefinedValue("FireDetection", REC_THERMAL_FIREDET);
        ndRecordTypeResponse.AddDefinedValue("FireDetection", REC_THERMAL_FIREDET);
        ndRecordTypeItems.AddDefinedValue("TempMeas", REC_THERMAL_MEASURE);
        ndRecordTypeResponse.AddDefinedValue("TempMeas", REC_THERMAL_MEASURE);
    #endif
		//Person
		ndRecordTypeItems.AddDefinedValue("Person", REC_PERSON_SUB_ALARM);
        ndRecordTypeResponse.AddDefinedValue("Person", REC_PERSON_SUB_ALARM);

		//Vehicle
		ndRecordTypeItems.AddDefinedValue("Vehicle", REC_VEHICLE_SUB_ALARM);
        ndRecordTypeResponse.AddDefinedValue("Vehicle", REC_VEHICLE_SUB_ALARM);

		//NonMotorizedVehicle
		ndRecordTypeItems.AddDefinedValue("NonMotorizedVehicle", REC_NONMOTOR_SUB_ALARM);
        ndRecordTypeResponse.AddDefinedValue("NonMotorizedVehicle", REC_NONMOTOR_SUB_ALARM);
		if (pIpcJParmManage().getFuncSwitch()->SoundDetectionEnable)
		{
			ndRecordTypeItems.AddDefinedValue("Sound", REC_SOUND_ALARM);
			ndRecordTypeResponse.AddDefinedValue("Sound", REC_SOUND_ALARM);
		}

		int ch;

        if(RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
        }
        else if(RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
            std::list<int> lstChannelRequest;
            hl::json::Value jvChannelRequestArr(hl::json::kArrayType);
            if((ndChannelRequest.FindMemberFromParent(jvChannelRequestArr, jdRequestBodyObj)) && \
                (ndchannelItems.FindMemberFromParent(lstChannelRequest, jvChannelRequestArr)))
            {
                std::list<int> lstchannel;
				for (std::list<int>::iterator iter = lstchannel.begin(); iter !=lstchannel.end(); iter++)
				{
					ch  = *iter;	
				}
                if (ndchannelItems.FindMemberFromParent(lstchannel, jvChannelRequestArr))
                {
                    FSM_SEARCH_TYPE_S stSearchInfo {};

                    if(ndStartDate.FindMemberFromParent(sTransfer, jdRequestBodyObj))
                    {
                        int s32Year = 0, s32Month = 0, s32Day = 0;
                        sscanf(sTransfer.c_str(), "%02d/%02d/%04d", &s32Month, &s32Day, &s32Year);
                        stSearchInfo.stStart.year = s32Year - 2000;
                        stSearchInfo.stStart.month = s32Month;
                        stSearchInfo.stStart.day = s32Day;
                    }
                    
                    if(ndStartTime.FindMemberFromParent(sTransfer, jdRequestBodyObj))
                    {
                        int s32Hour = 0, s32Minute = 0, s32Second = 0;
                        sscanf(sTransfer.c_str(), "%02d:%02d:%02d", &s32Hour, &s32Minute, &s32Second);
                        stSearchInfo.stStart.hour = s32Hour;
                        stSearchInfo.stStart.minute = s32Minute;
                        stSearchInfo.stStart.second = s32Second;
                    }

                    if(ndEndDate.FindMemberFromParent(sTransfer, jdRequestBodyObj))
                    {
                        int s32Year = 0, s32Month = 0, s32Day = 0;
                        sscanf(sTransfer.c_str(), "%02d/%02d/%04d", &s32Month, &s32Day, &s32Year);
                        stSearchInfo.stEnd.year = s32Year - 2000;
                        stSearchInfo.stEnd.month = s32Month;
                        stSearchInfo.stEnd.day = s32Day;
                    }
                    
                    if(ndEndTime.FindMemberFromParent(sTransfer, jdRequestBodyObj))
                    {
                        int s32Hour = 0, s32Minute = 0, s32Second = 0;
                        sscanf(sTransfer.c_str(), "%02d:%02d:%02d", &s32Hour, &s32Minute, &s32Second);
                        stSearchInfo.stEnd.hour = s32Hour;
                        stSearchInfo.stEnd.minute = s32Minute;
                        stSearchInfo.stEnd.second = s32Second;
                    }
                    
                    std::list<int> lstRecordTypeRequest;
                    hl::json::Value jvRecordTypeRequestArr(hl::json::kArrayType);
                    if((ndRecordTypeRequest.FindMemberFromParent(jvRecordTypeRequestArr, jdRequestBodyObj)) && \
                        (ndRecordTypeItems.FindMemberFromParent(lstRecordTypeRequest, jvRecordTypeRequestArr)))
                    {
                        for(auto iter = lstRecordTypeRequest.begin(); iter != lstRecordTypeRequest.end(); iter++)
                        {
                            if(*iter == REC_ALL)
                            {
                                stSearchInfo.u32RecordType = REC_ALL;
                                break;
                            }
							else if(*iter == REC_OTHERS)
							{
								stSearchInfo.u32RecordType = REC_OTHERS;
							}
                            else if(*iter == REC_NORMAL)
							{
								stSearchInfo.u32RecordType = REC_NORMAL | REC_OFFLINEALARM;
							}
							else if(*iter == REC_VEHICLE_SUB_ALARM)
							{
								stSearchInfo.u32RecordType |= REC_VEHICLE_SUB_ALARM | REC_NONMOTOR_SUB_ALARM;
							}
                            else 
                            {
                                stSearchInfo.u32RecordType |= *iter;
                            }
                        }
                    }
                    
                    hl::json::Value jvSearchResultArr(hl::json::kArrayType);

                    for(auto iter = lstChannelRequest.begin(); iter != lstChannelRequest.end(); iter++)
                    {
                        if(false == RsApiUserRights::Instance()->CheckUserRights(stRsApiHandleInfo.strUid, RsApiUserRights::UserRights_Playback, *iter))
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                        jdResponseDataObj, RAR_NoPermission, "No permission");
                            return;
                        }
                        RS_U32 u32Channel = 0;
                        SET_BIT_UNINT(&u32Channel, *iter);
                        stSearchInfo.u32Channel = u32Channel;//*iter;
                        CDEBUG(DBG_COLOR_CYAN, "stSearchInfo.u32Channel = %d",stSearchInfo.u32Channel);
                        RS_S32 s32TmpFsmFd = -1;
                        rec_output_event_t stOutputInfo {};
                        s32TmpFsmFd = CFileManage::Instance()->FSM_StartTimeSearchForEvent(&stSearchInfo, &stOutputInfo, true);
                        if(s32TmpFsmFd < 0)
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                        jdResponseDataObj, RAR_OperationFailed, "Search failed");
                            return;
                        }
                        else
                        {
                            for(int i = 0; i < stOutputInfo.event_nums; i++)
                            {
                                 
                                if(!(stSearchInfo.u32RecordType & stOutputInfo.buf[i].rec_type))
                                {
                                    continue;
                                }

                                 
                                unsigned int u32RecordType = 0;
                                if ((stOutputInfo.buf[i].rec_type & REC_MDALARM) && (stSearchInfo.u32RecordType & REC_MDALARM))
                                {
                                    u32RecordType = REC_MDALARM;
                                }
								else if ((stOutputInfo.buf[i].rec_type & REC_IOALARM) && (stSearchInfo.u32RecordType & REC_IOALARM))
                                {
                                    u32RecordType = REC_IOALARM;
                                }
								else if ((stOutputInfo.buf[i].rec_type & REC_SMART_FD) && (stSearchInfo.u32RecordType & REC_SMART_FD))
                                {
                                    u32RecordType = REC_SMART_FD;
                                }
								else if ((stOutputInfo.buf[i].rec_type & REC_SMART_HD) && (stSearchInfo.u32RecordType & REC_SMART_HD))
                                {
                                    u32RecordType = REC_SMART_HD;
                                }  
                                else if ((stOutputInfo.buf[i].rec_type & REC_SMART_PEALINE) && (stSearchInfo.u32RecordType & REC_SMART_PEALINE))
                                {
                                    u32RecordType = REC_SMART_PEALINE;
                                }
                                else if ((stOutputInfo.buf[i].rec_type & REC_SMART_OSC) && (stSearchInfo.u32RecordType & REC_SMART_OSC))
                                {
                                    u32RecordType = REC_SMART_OSC;
                                }
                                else if ((stOutputInfo.buf[i].rec_type & REC_SMART_CC) && (stSearchInfo.u32RecordType & REC_SMART_CC))
                                {
                                    u32RecordType = REC_SMART_CC;
                                }
                                else if ((stOutputInfo.buf[i].rec_type & REC_SMART_CD) && (stSearchInfo.u32RecordType & REC_SMART_CD))
                                {
                                    u32RecordType = REC_SMART_CD;
                                }
                                else if ((stOutputInfo.buf[i].rec_type & REC_SMART_QD) && (stSearchInfo.u32RecordType & REC_SMART_QD))
                                {
                                    u32RecordType = REC_SMART_QD;
                                }
                                else if ((stOutputInfo.buf[i].rec_type & REC_SMART_RSD) && (stSearchInfo.u32RecordType & REC_SMART_RSD))
                                {
                                    u32RecordType = REC_SMART_RSD;
                                }
                                /*
                                else if ((stOutputInfo.buf[i].rec_type & REC_OTHERS) && (stSearchInfo.u32RecordType & REC_OTHERS))
								{
									u32RecordType = REC_OTHERS;
								}*/
								else if ((stOutputInfo.buf[i].rec_type & REC_SMART_LPD) && (stSearchInfo.u32RecordType & REC_SMART_LPD))
                                {
                                    u32RecordType = REC_SMART_LPD;
                                }
								else if ((stOutputInfo.buf[i].rec_type & REC_INTRUSION) && (stSearchInfo.u32RecordType & REC_INTRUSION))
                                {
                                    u32RecordType = REC_INTRUSION;
                                }
								else if ((stOutputInfo.buf[i].rec_type & REC_REGION_ENTRANCE) && (stSearchInfo.u32RecordType & REC_REGION_ENTRANCE))
                                {
                                    u32RecordType = REC_REGION_ENTRANCE;
                                }
								else if ((stOutputInfo.buf[i].rec_type & REC_REGION_EXITING) && (stSearchInfo.u32RecordType & REC_REGION_EXITING))
                                {
                                    u32RecordType = REC_REGION_EXITING;
                                }
								else if ((stOutputInfo.buf[i].rec_type & REC_THERMAL_FIREDET) && (stSearchInfo.u32RecordType & REC_THERMAL_FIREDET))
                                {
                                    u32RecordType = REC_THERMAL_FIREDET;
                                }
								else if ((stOutputInfo.buf[i].rec_type & REC_THERMAL_MEASURE) && (stSearchInfo.u32RecordType & REC_THERMAL_MEASURE))
                                {
                                    u32RecordType = REC_THERMAL_MEASURE;
                                }
								else if ((stOutputInfo.buf[i].rec_type & REC_SOUND_ALARM) && (stSearchInfo.u32RecordType & REC_SOUND_ALARM))
                                {
                                    u32RecordType = REC_SOUND_ALARM;
                                }
                                else if ((stOutputInfo.buf[i].rec_type & REC_VTALARM) && (stSearchInfo.u32RecordType & REC_VTALARM))
                                {
                                    u32RecordType = REC_VTALARM;
                                }
                                else if ((stOutputInfo.buf[i].rec_type & REC_FD_ATTRIBUTE) && (stSearchInfo.u32RecordType & REC_FD_ATTRIBUTE))
                                {
                                    u32RecordType = REC_FD_ATTRIBUTE;
                                }
								else if ((stOutputInfo.buf[i].rec_type & REC_PERSON_SUB_ALARM) && (stSearchInfo.u32RecordType & REC_PERSON_SUB_ALARM))
                                {
                                    u32RecordType = REC_PERSON_SUB_ALARM;
                                }
								else if (((stOutputInfo.buf[i].rec_type & REC_VEHICLE_SUB_ALARM) || (stOutputInfo.buf[i].rec_type & REC_NONMOTOR_SUB_ALARM)) && (stSearchInfo.u32RecordType & REC_VEHICLE_SUB_ALARM))
                                {
                                    u32RecordType = REC_VEHICLE_SUB_ALARM;
                                }
								else if ((stOutputInfo.buf[i].rec_type & REC_NONMOTOR_SUB_ALARM) && (stSearchInfo.u32RecordType & REC_NONMOTOR_SUB_ALARM))
                                {
                                    u32RecordType = REC_NONMOTOR_SUB_ALARM;
                                }
                                else
                                {
                                    u32RecordType = REC_NORMAL;
                                }
                                
                                hl::json::Value jvSearchResultObj(hl::json::kObjectType);
                                ndChannelResponse.AddMemberToParent(stOutputInfo.buf[i].chn, jvSearchResultObj);
                                ndRecordTypeResponse.AddMemberToParent(u32RecordType, jvSearchResultObj);
                                ndRecordId.AddMemberToParent(stOutputInfo.buf[i].record_id, jvSearchResultObj);
                                ndDiskEventId.AddMemberToParent(stOutputInfo.buf[i].disk_event_id, jvSearchResultObj);
                                ndFileSize.AddMemberToParent(stOutputInfo.buf[i].file_size, jvSearchResultObj);

                                char s8Buffer[128] {};
                                rs_memset_s(s8Buffer, sizeof(s8Buffer), 0, sizeof(s8Buffer));
                                rs_sprintf_s(s8Buffer, sizeof(s8Buffer), "%02d/%02d/%04d", \
                                            stOutputInfo.buf[i].start_time.month, stOutputInfo.buf[i].start_time.day, stOutputInfo.buf[i].start_time.year + 2000);
                                ndStartDate.AddMemberToParent(std::string(s8Buffer, strlen(s8Buffer)), jvSearchResultObj);
                                rs_memset_s(s8Buffer, sizeof(s8Buffer), 0, sizeof(s8Buffer));
                                rs_sprintf_s(s8Buffer, sizeof(s8Buffer), "%02d:%02d:%02d", \
                                            stOutputInfo.buf[i].start_time.hour, stOutputInfo.buf[i].start_time.minute, stOutputInfo.buf[i].start_time.second);
                                ndStartTime.AddMemberToParent(std::string(s8Buffer, strlen(s8Buffer)), jvSearchResultObj);
                                rs_memset_s(s8Buffer, sizeof(s8Buffer), 0, sizeof(s8Buffer));
                                rs_sprintf_s(s8Buffer, sizeof(s8Buffer), "%02d/%02d/%04d", \
                                            stOutputInfo.buf[i].end_time.month, stOutputInfo.buf[i].end_time.day, stOutputInfo.buf[i].end_time.year + 2000);
                                ndEndDate.AddMemberToParent(std::string(s8Buffer, strlen(s8Buffer)), jvSearchResultObj);
                                rs_memset_s(s8Buffer, sizeof(s8Buffer), 0, sizeof(s8Buffer));
                                rs_sprintf_s(s8Buffer, sizeof(s8Buffer), "%02d:%02d:%02d", \
                                            stOutputInfo.buf[i].end_time.hour, stOutputInfo.buf[i].end_time.minute, stOutputInfo.buf[i].end_time.second);
                                ndEndTime.AddMemberToParent(std::string(s8Buffer, strlen(s8Buffer)), jvSearchResultObj);

                                ndSearchResultItems.AddMemberToParent(jvSearchResultObj, jvSearchResultArr);
                            }

                                CFileManage::Instance()->FSM_StopRecSearch(s32TmpFsmFd);
                        }
                        
                    }
                    ndSearchResult.AddMemberToParent(jvSearchResultArr, jdResponseDataObj);             
                    
                }
            }
        }
        else if(RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {
        }
        //printJson(jdResponseDataObj);
        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, jdResponseDataObj);
    }
	
    /* Url:/API/Playback/SearchThumbnail */
#ifdef _SUPPORT_STREAM_THUMBNAIL_
    void RsApi_SearchThumbnail(RsApi_HandleInfo_S &stRsApiHandleInfo)
    {
        int s32Value = 0;
        std::string sTransfer;
        hl::json::document &jdRequestBodyObj = stRsApiHandleInfo.jdRequestBodyObj;
        hl::json::document jdResponseDataObj;
        jdResponseDataObj.SetObject();
        hl::json::document::AllocatorType &jdAllocator = jdResponseDataObj.GetAllocator();

        if(RS_FALSE == pIpcJParmManage().getFuncSwitch()->RecToFileEnable)
        {
            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                          jdResponseDataObj, RAR_NotSupport, "Device not support");
            return;
        }

        RsApiStringNode ndChannel("channel", &jdAllocator);
        initChannelNode(ndChannel);
        RsApiIntNode ndRecordId("record_id", &jdAllocator);
        RsApiIntNode ndDiskEventId("disk_event_id", &jdAllocator);
        RsApiStringNode ndStartDate("start_date", &jdAllocator);
        RsApiStringNode ndStartTime("start_time", &jdAllocator);
        RsApiStringNode ndEndDate("end_date", &jdAllocator);
        RsApiStringNode ndEndTime("end_time", &jdAllocator);

        RsApiArrayNode ndRequestList("request_list", &jdAllocator);
        RsApiObjectNode ndRequestListItems("", &jdAllocator);

        RsApiArrayNode ndImageList("image_list", &jdAllocator);
        RsApiObjectNode ndImageListItems("", &jdAllocator);
        RsApiStringNode ndImageData("image_data", &jdAllocator);

        if(RAOT_RANGE == stRsApiHandleInfo.u32OperationType)
        {
            hl::json::Value jvRequestListArr(hl::json::kArrayType);
            hl::json::Value jvRequestListItemsObj(hl::json::kObjectType);
            ndChannel.AddRangeToParent(jvRequestListItemsObj);
            ndRecordId.AddRangeToParent(jvRequestListItemsObj);
            ndDiskEventId.AddRangeToParent(jvRequestListItemsObj);
            ndStartDate.AddRangeToParent(jvRequestListItemsObj);
            ndStartTime.AddRangeToParent(jvRequestListItemsObj);
            ndEndDate.AddRangeToParent(jvRequestListItemsObj);
            ndEndTime.AddRangeToParent(jvRequestListItemsObj);
            ndRequestListItems.AddMemberToParent(jvRequestListItemsObj, jvRequestListArr);
            ndRequestList.AddMemberToParent(jvRequestListArr, jdResponseDataObj);

            hl::json::Value jvImageListArr(hl::json::kArrayType);
            hl::json::Value jvImageListItemsObj(hl::json::kObjectType);
            ndChannel.AddRangeToParent(jvImageListItemsObj);
            ndRecordId.AddRangeToParent(jvImageListItemsObj);
            ndDiskEventId.AddRangeToParent(jvImageListItemsObj);
            ndImageData.AddRangeToParent(jvImageListItemsObj);
            ndImageListItems.AddMemberToParent(jvImageListItemsObj, jvImageListArr);
            ndImageList.AddMemberToParent(jvImageListArr, jdResponseDataObj);
        }
        else if(RAOT_GET == stRsApiHandleInfo.u32OperationType)
        {
            hl::json::Value jvRequestListArr(hl::json::kArrayType);
            if(ndRequestList.FindMemberFromParent(jvRequestListArr, jdRequestBodyObj))
            {
                hl::json::Value jvImageListArr(hl::json::kArrayType);
                
                for(int i = 0; i < jvRequestListArr.Size(); i++)
                {
                    hl::json::Value &jvRequestListItemsObj = jvRequestListArr[i];

                    EventIndexS stSearchInfo {};
                    
                    if(ndChannel.FindMemberFromParent(s32Value, jvRequestListItemsObj))
                    {
                        stSearchInfo.chn = s32Value;
                        if(false == RsApiUserRights::Instance()->CheckUserRights(stRsApiHandleInfo.strUid, RsApiUserRights::UserRights_Playback, stSearchInfo.chn))
                        {
                            RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                        jdResponseDataObj, RAR_NoPermission, "No permission");
                            return;
                        }
                    }
                    else
                    {
                        continue;
                    }

                    if(ndRecordId.FindMemberFromParent(s32Value, jvRequestListItemsObj))
                    {
                        stSearchInfo.record_id = s32Value;
                    }
                    else
                    {
                        continue;
                    }

                    if(ndDiskEventId.FindMemberFromParent(s32Value, jvRequestListItemsObj))
                    {
                        stSearchInfo.disk_event_id = s32Value;
                    }
                    else
                    {
                        continue;
                    }
                    
                    if(ndStartDate.FindMemberFromParent(sTransfer, jvRequestListItemsObj))
                    {
                        int s32Year = 0, s32Month = 0, s32Day = 0;
                        sscanf(sTransfer.c_str(), "%02d/%02d/%04d", &s32Month, &s32Day, &s32Year);
                        stSearchInfo.start_time.year = s32Year - 2000;
                        stSearchInfo.start_time.month = s32Month;
                        stSearchInfo.start_time.day = s32Day;
                    }
                    else
                    {
                        continue;
                    }
                    
                    if(ndStartTime.FindMemberFromParent(sTransfer, jvRequestListItemsObj))
                    {
                        int s32Hour = 0, s32Minute = 0, s32Second = 0;
                        sscanf(sTransfer.c_str(), "%02d:%02d:%02d", &s32Hour, &s32Minute, &s32Second);
                        stSearchInfo.start_time.hour = s32Hour;
                        stSearchInfo.start_time.minute = s32Minute;
                        stSearchInfo.start_time.second = s32Second;
                    }
                    else
                    {
                        continue;
                    }

                    if(ndEndDate.FindMemberFromParent(sTransfer, jvRequestListItemsObj))
                    {
                        int s32Year = 0, s32Month = 0, s32Day = 0;
                        sscanf(sTransfer.c_str(), "%02d/%02d/%04d", &s32Month, &s32Day, &s32Year);
                        stSearchInfo.end_time.year = s32Year - 2000;
                        stSearchInfo.end_time.month = s32Month;
                        stSearchInfo.end_time.day = s32Day;
                    }
                    else
                    {
                        continue;
                    }
                    
                    if(ndEndTime.FindMemberFromParent(sTransfer, jvRequestListItemsObj))
                    {
                        int s32Hour = 0, s32Minute = 0, s32Second = 0;
                        sscanf(sTransfer.c_str(), "%02d:%02d:%02d", &s32Hour, &s32Minute, &s32Second);
                        stSearchInfo.end_time.hour = s32Hour;
                        stSearchInfo.end_time.minute = s32Minute;
                        stSearchInfo.end_time.second = s32Second;
                    }
                    else
                    {
                        continue;
                    }

                    unsigned int u32ThumbnailSize = 0;
                    void *pThumbnailData = NULL;
                    int s32Ret = rfs_get_first_thumbnail(stSearchInfo, pThumbnailData, u32ThumbnailSize);
                    
                    if(pThumbnailData == NULL)
                    {
                        CDEBUG(DBG_COLOR_RED, "pThumbnailData is empty, record_id = %d, disk_event_id = %d, return %d",
                                                stSearchInfo.record_id, stSearchInfo.disk_event_id, s32Ret);
                        continue;
                    }
                    else if((((RSFrameHead *)pThumbnailData)->FrameTag != RSFrameTag) || (u32ThumbnailSize < ((RSFrameHead *)pThumbnailData)->FrameSize + sizeof(RSFrameHead)))
                    {
                        free(pThumbnailData);
                        CDEBUG(DBG_COLOR_RED, "Thumbnail data error, u32ThumbnailSize = %d, FrameSize = %d, record_id = %d, disk_event_id = %d, return %d",
                                                u32ThumbnailSize, ((RSFrameHead *)pThumbnailData)->FrameSize, stSearchInfo.record_id, stSearchInfo.disk_event_id, s32Ret);
                        continue;
                    }

                    std::vector<char> vImageData(u32ThumbnailSize - sizeof(RSFrameHead), 0x0);
                    rs_memcpy_s(vImageData.data(), vImageData.size(), (char *)pThumbnailData + sizeof(RSFrameHead), u32ThumbnailSize - sizeof(RSFrameHead));
                    free(pThumbnailData);
                    
                    if(0 != s32Ret)
                    {
                        CDEBUG(DBG_COLOR_RED, "rfs_get_event_first_iframe failed, record_id = %d, disk_event_id = %d, return %d",
                                                stSearchInfo.record_id, stSearchInfo.disk_event_id, s32Ret);
                        continue;
                    }

                    std::vector<char> vEncodeData(sl::crypto::base64::encoded_size(vImageData.size()), 0x0);
                    if(false == sl::crypto::base64::encode(vImageData.data(), vImageData.size(), vEncodeData.data(), vEncodeData.size()))
                    {
                        CDEBUG(DBG_COLOR_RED, "Encode failed, record_id = %d, disk_event_id = %d", stSearchInfo.record_id, stSearchInfo.disk_event_id);
                        continue;
                    }
                    
                    hl::json::Value jvImageListItemsObj(hl::json::kObjectType);
                    ndChannel.AddMemberToParent(stSearchInfo.chn, jvImageListItemsObj);
                    ndRecordId.AddMemberToParent(stSearchInfo.record_id, jvImageListItemsObj);
                    ndDiskEventId.AddMemberToParent(stSearchInfo.disk_event_id, jvImageListItemsObj);
                    ndImageData.AddMemberToParent(std::string(vEncodeData.data(), vEncodeData.size()), jvImageListItemsObj);

                    ndImageListItems.AddMemberToParent(jvImageListItemsObj, jvImageListArr);
                }

                ndImageList.AddMemberToParent(jvImageListArr, jdResponseDataObj);
            }
        }
        else if(RAOT_SET == stRsApiHandleInfo.u32OperationType)
        {
        }
		printJson(jdRequestBodyObj);
        // printJson(jdResponseDataObj);        
        RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, jdResponseDataObj);
    }
#endif
}
