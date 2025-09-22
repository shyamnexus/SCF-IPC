#include "rsapi_manage.h"
#include "rsapi_settings.h"
#include "rsapi_preview.h"
#include "commondebug.h"
#include "commonfunc.h"
#include <boost/format.hpp>
#include <sys/prctl.h>
#include "upgrade.h"
#include "rsapi_playback.h"
#include "ai_http_intf.h"
#include "rsapi_userrights.h"
#include "rsapi_passthrough.h"
namespace rs_api
{
    std::string RsApiManage::AnalysisRequestData(const std::string &strRequestData, RsApi_HandleInfo_S &stRsApiHandleInfo)
    {
        std::string strResult = "Ok";
		bool ignoreAction = false;
        
        hl::json::document::AllocatorType &jdAllocator = stRsApiHandleInfo.jdRequestBodyObj.GetAllocator();
        
        do
        {
            hl::json::document jdRequestDataObj;
            jdRequestDataObj.SetObject();
            if(false == rs_api::StringToJson(strRequestData, jdRequestDataObj))
            {
                strResult = "StringToJson err";
                break;
            }

            
            if(jdRequestDataObj.HasMember("url") && jdRequestDataObj["url"].IsString())
            {
                stRsApiHandleInfo.strUrl = jdRequestDataObj["url"].GetString();
            }
            else
            {
                strResult = "Request data invaild, not found member[url]";
                break;
            }

            
            if(jdRequestDataObj.HasMember("msg_id") && jdRequestDataObj["msg_id"].IsString())
            {
                stRsApiHandleInfo.strMsgId = jdRequestDataObj["msg_id"].GetString();
            }
            else
            {
                strResult = "Request data invaild, not found member[msg_id]";
                break;
            }


            
            do
            {
                bool isAiApi = false; 
                std::size_t pos = stRsApiHandleInfo.strUrl.find_last_of("/");
                std::string sApi = stRsApiHandleInfo.strUrl.substr(0, pos);
                std::string sOperation = stRsApiHandleInfo.strUrl.substr(pos + 1);

                stRsApiHandleInfo.u32OperationType = RAOT_MAX;
                
            	if(sApi == "/API/Settings/SettingsPage")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_SettingsPage;
                }
				else if(sApi == "/API/General/DeviceInfo")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_DeviceInfo;
                }
                else if (sApi == "/API/Settings/SettingsSubPage")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_SettingsSubPage;
                }
                else if (sApi == "/API/Settings/ChannelSettingsPage")/*Camera Settings*/
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_IPCSettingsPage;
                }
                else if (sApi == "/API/Settings/ChannelSettingsSubPage")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_IPCSettingsSubPage;
                }
                else if (sApi == "/API/FunctionSetting/ChannelRecordSettings")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_ChannelRecordSettings;
                }
                else if (sApi == "/API/FunctionSetting/ChannelRecordSchedule")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_ChannelRecordSchedule;
                }
                else if (sApi == "/API/FunctionSetting/CommonScheduleConfig")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_CommonScheduleConfig;
                }
                else if(sApi == "/API/General/SystemTime")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_SystemTime;
                }
				#if defined(_SUPPORT_INT_V3_)
                else if (sApi == "/API/Statistics/CCStatistics")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_CCStatistics;
                }
                else if (sApi == "/API/Statistics/HeatMapStatistics")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_HeatMapStatistics;
                }
                else if (sApi == "/API/AI/FaceDB")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_FaceDBManagement;
                    if (sOperation == "Add") 
                    {
                        stRsApiHandleInfo.u32OperationType = OT_AddGroup;
                    } else if (sOperation == "Modify") 
                    {
                        stRsApiHandleInfo.u32OperationType = OT_ModifyGroup;
                    } else if (sOperation == "Remove") 
                    {
                        stRsApiHandleInfo.u32OperationType = OT_DeleteGroup;
                    } else if (sOperation == "GetId") 
                    {
                        stRsApiHandleInfo.u32OperationType = OT_GetFaceGrpsId;
                    } else if (sOperation == "Get") 
                    {
                        stRsApiHandleInfo.u32OperationType = OT_GetGroup;
                    }
                    isAiApi = true;
                    break;
                }
                else if (sApi == "/API/AI/LicensePlateDB")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_LicensePlateDBManagement;
                    if (sOperation == "Add") 
                    {
                        stRsApiHandleInfo.u32OperationType = OT_AddPlateGroup;
                    } 
                    else if (sOperation == "Modify") 
                    {
                        stRsApiHandleInfo.u32OperationType = OT_ModifyPlateGroup;
                    } 
                    else if (sOperation == "Remove") 
                    {
                        stRsApiHandleInfo.u32OperationType = OT_DeletePlateGroup;
                    } 
                    else if (sOperation == "GetId") 
                    {
                        stRsApiHandleInfo.u32OperationType = OT_GetPlateGrpsId;
                    } 
                    else if (sOperation == "Get") 
                    {
                        stRsApiHandleInfo.u32OperationType = OT_GetPlateGroup;
                    }
                    isAiApi = true;
                    break;
                }
                else if (sApi == "/API/AI/AddedPlates")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_FaceDBQuery;
                    if (sOperation == "GetCount") 
                    {
                        stRsApiHandleInfo.u32OperationType = OT_GetDBPlateCount;
                    } 
                    else if (sOperation == "GetById") 
                    {
                        stRsApiHandleInfo.u32OperationType = OT_GetDBPlatesById;
                    } 
                    else if (sOperation == "GetId")
                    {
                        stRsApiHandleInfo.u32OperationType = OT_GetDBPlatesId;
                    }
                    isAiApi = true;
                    break;
                }
                else if (sApi == "/API/AI/AddedFaces")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_LicensePlateQuery;
                    if (sOperation == "Search")
                    {
                        stRsApiHandleInfo.u32OperationType = OT_SearchDBFaces;
                    } 
                    else if (sOperation == "GetByIndex") 
                    {
                        stRsApiHandleInfo.u32OperationType = OT_GetDBFaces;
                    } 
                    else if (sOperation == "GetById") 
                    {
                        stRsApiHandleInfo.u32OperationType = OT_GetDBFacesById;
                    } 
                    else if (sOperation == "GetId")
                    {
                        stRsApiHandleInfo.u32OperationType = OT_GetDBFacesId;
                    }
                    isAiApi = true;
                    break;
                }
                else if (sApi == "/API/AI/Faces")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_FaceConfig;
                    if (sOperation == "Add") 
                    {
                        stRsApiHandleInfo.u32OperationType = OT_AddFaces;
                    } 
                    else if (sOperation == "Modify") 
                    {
                        stRsApiHandleInfo.u32OperationType = OT_ModifyFaces;
                    } 
                    else if (sOperation == "Remove") 
                    {
                        stRsApiHandleInfo.u32OperationType = OT_DeleteFaces;
                    } 
                    isAiApi = true;
                    break;
                }
                else if (sApi == "/API/AI/Plates")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_LicensePlateConfig;
                    if (sOperation == "Add") 
                    {
                        stRsApiHandleInfo.u32OperationType = OT_AddPlates;
                    } else if (sOperation == "Modify") 
                    {
                        stRsApiHandleInfo.u32OperationType = OT_ModifyPlates;
                    } else if (sOperation == "Remove") 
                    {
                        stRsApiHandleInfo.u32OperationType = OT_DeletePlates;
                    } else if (sOperation == "ChangeGroup")
                    {
                        stRsApiHandleInfo.u32OperationType = OT_ChangePlatesGroup;
                    }
                    isAiApi = true;
                    break;
                }
                else if (sApi == "/API/AlertDetection/FDDetection")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_FDDetection;
                }
                else if (sApi == "/API/AlertDetection/LPDDetection")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_LPDDetection;
                }
                else if (sApi == "/API/AlertDetection/PDVDDetection")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_PDVDDetection;
                }
                else if (sApi == "/API/AlertDetection/Intrusion")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_IntrusionDetection;
                }
                else if (sApi == "/API/AlertDetection/RegionEntrance")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_RegionEntrance;
                }
                else if (sApi == "/API/AlertDetection/RegionExiting")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_RegionExiting;
                }
                else if (sApi == "/API/AlertDetection/SODDetection")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_SODDetection;
                }
                else if (sApi == "/API/AlertDetection/CCDetection")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_CCDetection;
                }
                else if (sApi == "/API/AlertDetection/HeatMapDetection")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_HeatmapDetection;
                }
                else if (sApi == "/API/AlertDetection/CrowdDensityDetection")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_CrowdDensityDetection;
                }
                else if (sApi == "/API/AlertDetection/QueueLengthDetection")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_QueueLengthDetection;
                }
                else if (sApi == "/API/AlertDetection/RSDDetection")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_RSDDetection;
                }
                else if (sApi == "/API/AlertDetection/SoundDetection")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_SoundDetection;
                }
                else if (sApi == "/API/AlertDetection/LCDDetection")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_LCDDetection;
                }
                #endif
            #ifdef _SUPPORT_THERMAL_
                else if (sApi == "/API/AlertDetection/FireDetection")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_FireDetection;
                }
                else if (sApi == "/API/AlertDetection/TempMeas")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_TempMeas;
                }
            #endif
            #ifdef __PLATFORM_NT9856X__
                else if(sApi == "/API/General/LedStatus")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_LedStatus;
                }
            #endif
                else if(sApi == "/API/General/WaterMark")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_WaterMark;
                }
                else if(sApi == "/API/General/WDR")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_WDR;
                }
                else if(sApi == "/API/General/VideoCover")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_VideoCover;
                }
                else if(sApi == "/API/General/LiveConfig")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_LiveConfig;
                }
                else if(sApi == "/API/General/ChannelName")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_ChannelName;
                }
				else if ((sApi == "/API/General/Storage"))
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_Storage;
                }
				else if (sApi == "/API/General/Storage/Format")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_DiskFormat;
					ignoreAction = true;
                }
                else if(sApi == "/API/General/OTA")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_OTA;
                }
                else if(sApi == "/API/AlertDetection/MotionDetection")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_MotionDetection;
                }
                else if (sApi == "/API/AlertDetection/OcclusionDetection")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_occlusionDetection;
                }
                else if(sApi == "/API/AlarmManagement/Deterrence")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_Deterrence;
                }
                else if(sApi == "/API/AlarmManagement/Siren")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_SirenConfig;
                }
                else if(sApi == "/API/AlarmManagement/MessageNotification")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_MobileNotification;
                }
            #ifdef _SUPPORT_DEVICE_SDCARD_
                else if(sApi == "/API/FunctionSetting/ContinuousRecording")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_ContinuousRecording;
                }
            #endif
                else if(sApi == "/API/FunctionSetting/AudioSettings")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_AudioSettings;
                }
            #ifdef _SUPPORT_NETWORK_WIFI_56X_
                else if(sApi == "/API/FunctionSetting/WIFISettings")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_WIFISettings;
                }
            #endif
                else if(sApi == "/API/FunctionSetting/DisarmingConfig")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_AlarmDisarming;
                }
                else if(sApi == "/API/Device/RebootDevice")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_RebootDevice;
                }
                else if(sApi == "/API/Preview/Mirror")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_Mirror;
                }
                else if(sApi == "/API/Preview/Spotlight")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_Spotlight;
                }
                else if(sApi == "/API/Preview/AlarmSiren")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_AlarmSiren;
                }
                else if(sApi == "/API/Preview/RedBlueLight")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_RedBlueLight;
                }
                else if(sApi == "/API/Preview/ManualAlarm")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_ManualAlarmControl;
                }
                else if(sApi == "/API/General/ImageControl")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_ImageControl;
                }
                else if (sApi == "/API/General/MainStream")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_MainStream;
                }
                else if (sApi == "/API/General/SubStream")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_SubStream;
                }
                else if (sApi == "/API/General/ThirdStream")
                {
                    stRsApiHandleInfo.u32FunctionType = RAFT_ThirdStream;
                }
                else if(sApi == "/API/Preview/PtzControl")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_PtzControl;
                }
#ifdef _SUPPORT_DEVICE_PTZ_CONSUMER_
                else if(sApi == "/API/Preview/Panorama")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_Panorama;
                }
                else if(sApi == "/API/Preview/PtzKeepWatch")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_PtzKeepWatch;
                }
                else if(sApi == "/API/FunctionSetting/AutoCalibration")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_AutoCalibration;
                }
				else if(sApi == "/API/DeviceMounted")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_DeviceMounted;
                }
            #endif
            #ifdef _SUPPORT_SYSTEM_LULLABY_
                else if(sApi == "/API/Preview/Lullaby")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_Lullaby;
                }
            #endif
                else if(sApi == "/API/Preview/PrivacyMode")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_PrivacyMode;
                }
                else if(sApi == "/API/ChannelSnap")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_ChannelSnap;
                }
                else if(sApi == "/API/Playback/SearchRecordByMonth")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_SearchRecordByMonth;
                }
                else if(sApi == "/API/Playback/SearchRecordByDay")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_SearchRecordByDay;
                }
            #ifdef _SUPPORT_STREAM_THUMBNAIL_
                else if(sApi == "/API/Playback/SearchThumbnail")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_SearchThumbnail;
                }
            #endif
            #ifdef _SUPPORT_SYSTEM_LOG_FILE_
                else if(sApi == "/API/UploadLog")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_UploadLog;
                }
            #endif
                else if(sApi == "/API/FunctionSetting/AutoMaintenance")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_AutoMaintenance;
                }
                else if(sApi == "/API/FunctionSetting/NightVision")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_NightVision;
                }
				else if(sApi == "/API/Preview/BabyMode")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_BabyMode;
                }
            #ifdef _SUPPORT_CONSUMER_DEBUG_
                else if(sApi == "/API/DeviceDebug")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_DeviceDebug;
                }
            #endif
				else if(sApi == "/API/VMSLoginInfo")
            	{
                    stRsApiHandleInfo.u32FunctionType = RAFT_VmsInfoGet;
                }
                else if (stRsApiHandleInfo.strUrl == "/API/Http/PassThrough")
                {
                    
                    stRsApiHandleInfo.u32FunctionType = RAFT_PassThrough;
                    break;
                }
                else
                {
                    strResult = boost::str(boost::format("Not match api:%1%") % sApi);
                    break;
                }

                
            	if(sOperation == "Range")
            	{
                    stRsApiHandleInfo.u32OperationType = RAOT_RANGE;
            	}
            	else if(sOperation == "Get")
            	{
                    stRsApiHandleInfo.u32OperationType = RAOT_GET;
            	}
            	else if(sOperation == "Set")
            	{
                    stRsApiHandleInfo.u32OperationType = RAOT_SET;
            	}
#if defined(_SUPPORT_THERMAL_)
				else if (sOperation == "Correction") 
				{
					stRsApiHandleInfo.u32OperationType = RAOT_Correction;
				}
#endif
				else if(ignoreAction == 1 || sOperation == "Format")
				{
					stRsApiHandleInfo.u32FunctionType = RAFT_DiskFormat_NoAuth;
				}
            	else if (!isAiApi || stRsApiHandleInfo.u32OperationType == RAOT_MAX)
            	{
                    strResult = boost::str(boost::format("Not match operation:%1%") % sOperation);
                    break;
                }
            }while(0);


            
            if(jdRequestDataObj.HasMember("body") && jdRequestDataObj["body"].IsObject())
            {
                hl::json::document jdBodyDataObj;
                jdBodyDataObj.SetObject();
                jdBodyDataObj.CopyFrom(jdRequestDataObj["body"], jdAllocator);

                if(jdBodyDataObj.HasMember("version") && jdBodyDataObj["version"].IsString())
                {
                    m_sVersion = jdBodyDataObj["version"].GetString();
                }
                else
                {
                    strResult = "Request data invaild, not found member[version]";
                    break;
                }

                if(stRsApiHandleInfo.u32FunctionType != RAFT_PassThrough)
                {
                    if(jdBodyDataObj.HasMember("data") && jdBodyDataObj["data"].IsObject())
                    {
                        stRsApiHandleInfo.jdRequestBodyObj.CopyFrom(jdBodyDataObj["data"], jdAllocator);
                    }
                    else
                    {
                        strResult = "Request data invaild, not found member[data]";
                        break;
                    }
                }
                else
                {
                    
                    stRsApiHandleInfo.jdRequestBodyObj.CopyFrom(jdBodyDataObj, jdAllocator);
                }

            }
            else
            {
                strResult = "Request data invaild, not found member[body]";
                break;
            }

        }while(0);

        if(strResult != "Ok")
        {
            CDEBUG(DBG_COLOR_RED, "%s", strResult.c_str());
        }
        
        return strResult;
    }

    void RsApiManage::AnalysisHandleFunction(RsApi_HandleInfo_S &stRsApiHandleInfo)
    {
        DEBUG("strUrl:%s, strUid:%s, strMsgId:%s", stRsApiHandleInfo.strUrl.c_str(), stRsApiHandleInfo.strUid.c_str(), stRsApiHandleInfo.strMsgId.c_str());
        
        switch(stRsApiHandleInfo.u32FunctionType)
        {
            case RAFT_IPCSettingsPage:          rs_api::RsApi_IPCSettingsPage(stRsApiHandleInfo);           break;
            case RAFT_IPCSettingsSubPage:       rs_api::RsApi_IPCSettingsSubPage(stRsApiHandleInfo);        break;
            
            case RAFT_DeviceInfo:               rs_api::RsApi_DeviceInfo(stRsApiHandleInfo);               break;
		#if defined(_SUPPORT_INT_V3_)
		#if !defined(__PLATFORM_NT9856X__)
            case RAFT_CCStatistics:             rs_api::RsApi_CCStatistics(stRsApiHandleInfo);              break;
            case RAFT_HeatMapStatistics:        rs_api::RsApi_HeatMapStatistics(stRsApiHandleInfo);         break;
            case RAFT_FaceDBManagement:         
            case RAFT_LicensePlateDBManagement: 
            case RAFT_FaceDBQuery:              
            case RAFT_LicensePlateQuery:        
            case RAFT_FaceConfig:               
            case RAFT_LicensePlateConfig:      
            {
                rs_api::RsApi_DBConfig(stRsApiHandleInfo);  
                break;
            }
		#endif
	        case RAFT_MotionDetection:          rs_api::RsApi_MotionDetection(stRsApiHandleInfo);           break;
	    #if !defined(__PLATFORM_NT9856X__)
	        case RAFT_FDDetection:              rs_api::RsApi_FDDetection(stRsApiHandleInfo);               break;
	        case RAFT_LPDDetection:             rs_api::RsApi_LPDetection(stRsApiHandleInfo);               break;
		#endif
			case RAFT_PDVDDetection:            rs_api::RsApi_PDVDDetection(stRsApiHandleInfo);             break;
	        case RAFT_IntrusionDetection:       rs_api::RsApi_IntrusionDetection(stRsApiHandleInfo);        break;
	        case RAFT_RegionEntrance:           rs_api::RsApi_RegionEntrance(stRsApiHandleInfo);            break;
	        case RAFT_RegionExiting:            rs_api::RsApi_RegionExiting(stRsApiHandleInfo);             break;
	    #if !defined(__PLATFORM_NT9856X__)
	        case RAFT_SODDetection:             rs_api::RsApi_SODDetection(stRsApiHandleInfo);              break;
	        case RAFT_CCDetection:              rs_api::RsApi_CCDetection(stRsApiHandleInfo);               break;
	        case RAFT_HeatmapDetection:         rs_api::RsApi_HeatmapDetection(stRsApiHandleInfo);          break;
	        case RAFT_CrowdDensityDetection:    rs_api::RsApi_CrowdDensityDetection(stRsApiHandleInfo);     break;
	        case RAFT_QueueLengthDetection:     rs_api::RsApi_QueueLengthDetection(stRsApiHandleInfo);      break;
	        case RAFT_RSDDetection:             rs_api::RsApi_RSDDetection(stRsApiHandleInfo);              break;
	        case RAFT_occlusionDetection:       rs_api::RsApi_occlusionDetection(stRsApiHandleInfo);        break;
	    #endif
			case RAFT_SoundDetection:           rs_api::RsApi_SoundDetection(stRsApiHandleInfo);            break;
	        case RAFT_LCDDetection:             rs_api::RsApi_LCDDetection(stRsApiHandleInfo);              break;
		#endif
	    #ifdef _SUPPORT_THERMAL_
            case RAFT_FireDetection:            rs_api::RsApi_FireDetection(stRsApiHandleInfo);             break;
            case RAFT_TempMeas:                 rs_api::RsApi_TempMeas(stRsApiHandleInfo);                  break;
        #endif

            case RAFT_ChannelRecordSettings:    rs_api::RsApi_ChannelRecordSettings(stRsApiHandleInfo);     break;
            case RAFT_ChannelRecordSchedule:    rs_api::RsApi_ChannelRecordSchedule(stRsApiHandleInfo);     break;            
            case RAFT_CommonScheduleConfig:     rs_api::RsApi_CommonScheduleConfig(stRsApiHandleInfo);      break;
            case RAFT_SystemTime:               rs_api::RsApi_SystemTime(stRsApiHandleInfo);                break;
			case RAFT_Storage:					rs_api::RsApi_Storage(stRsApiHandleInfo);				  	break;
			case RAFT_DiskFormat:				rs_api::RsApi_DiskFormat(stRsApiHandleInfo);			   	break;
			case RAFT_DiskFormat_NoAuth:		rs_api::RsApi_DiskFormat(stRsApiHandleInfo,true);			break;
			case RAFT_AudioSettings:     		rs_api::RsApi_AudioSettings(stRsApiHandleInfo);     		break;
			case RAFT_SirenConfig:              rs_api::RsApi_SirenConfig(stRsApiHandleInfo);               break;
			case RAFT_Deterrence:               rs_api::RsApi_Deterrence(stRsApiHandleInfo);                break;
			case RAFT_AlarmDisarming:     		rs_api::RsApi_AlarmDisarming(stRsApiHandleInfo);     		break;
            case RAFT_ManualAlarmControl:       rs_api::RsApi_ManualAlarmControl(stRsApiHandleInfo);     	break;
           
            case RAFT_VideoCover:               rs_api::RsApi_VideoCover(stRsApiHandleInfo);                break;
            case RAFT_LiveConfig:               rs_api::RsApi_LiveConfig(stRsApiHandleInfo);                break;
            case RAFT_MobileNotification:       rs_api::RsApi_MobileNotification(stRsApiHandleInfo);        break;
			case RAFT_OTA:                      rs_api::RsApi_OTA(stRsApiHandleInfo);                      break;
            case RAFT_Spotlight:                rs_api::RsApi_Spotlight(stRsApiHandleInfo);                 break;
            case RAFT_AlarmSiren:               rs_api::RsApi_AlarmSiren(stRsApiHandleInfo);                break;
            case RAFT_RedBlueLight:             rs_api::RsApi_RedBlueLight(stRsApiHandleInfo);              break;
		    case RAFT_ImageControl:             rs_api::RsApi_ImageControl(stRsApiHandleInfo);              break;
            case RAFT_MainStream:               rs_api::RsApi_MainStream(stRsApiHandleInfo);              break;
            case RAFT_SubStream:                rs_api::RsApi_SubStream(stRsApiHandleInfo);            break;
            case RAFT_ThirdStream:              rs_api::RsApi_ThirdStream(stRsApiHandleInfo);           break;
            case RAFT_Mirror:                   rs_api::RsApi_Mirror(stRsApiHandleInfo);   				 	break;
			case RAFT_ChannelName:                   rs_api::RsApi_ChannelName(stRsApiHandleInfo);  		break;
#ifdef __PLATFORM_NT9856X__
        #ifdef _SUPPORT_DEVICE_PTZ_CONSUMER_
            case RAFT_PtzControl:               rs_api::RsApi_PtzControl(stRsApiHandleInfo);               break;
            case RAFT_Panorama:                 rs_api::RsApi_Panorama(stRsApiHandleInfo);                 break;
            case RAFT_PtzKeepWatch:             rs_api::RsApi_PtzKeepWatch(stRsApiHandleInfo);             break;
            case RAFT_AutoCalibration:          rs_api::RsApi_AutoCalibration(stRsApiHandleInfo);          break;
			case RAFT_DeviceMounted:            rs_api::RsApi_DeviceMounted(stRsApiHandleInfo);            break;
		#endif
        #ifdef _SUPPORT_SYSTEM_LULLABY_
            case RAFT_Lullaby:                  rs_api::RsApi_Lullaby(stRsApiHandleInfo);                  break;
        #endif
			case RAFT_BabyMode:              	rs_api::RsApi_BabyMode(stRsApiHandleInfo);                 break;
#else       
			case RAFT_PtzControl:               rs_api::RsApi_PtzControl(stRsApiHandleInfo); 			   break;
#endif
			case RAFT_PrivacyMode:              rs_api::RsApi_PrivacyMode(stRsApiHandleInfo);              break;
        	case RAFT_RebootDevice:             rs_api::RsApi_RebootDevice(stRsApiHandleInfo);             break;

		#ifdef _SUPPORT_NETWORK_WIFI_56X_
            case RAFT_WIFISettings:             rs_api::RsApi_WIFISettings(stRsApiHandleInfo);             break;
			case RAFT_LedStatus:                rs_api::RsApi_LedStatus(stRsApiHandleInfo);                break;
        #endif
		#if 0
            case RAFT_SystemTime:               rs_api::RsApi_SystemTime(stRsApiHandleInfo);               break;
			case RAFT_WaterMark:                rs_api::RsApi_WaterMark(stRsApiHandleInfo);                break;
            case RAFT_WDR:                      rs_api::RsApi_WDR(stRsApiHandleInfo);                      break;
            
        #ifdef _SUPPORT_DEVICE_SDCARD_
            case RAFT_Storage:                  rs_api::RsApi_Storage(stRsApiHandleInfo);                  break;
        #endif
            case RAFT_MotionDetection:          rs_api::RsApi_MotionDetection(stRsApiHandleInfo);          break;
        #ifdef _SUPPORT_DEVICE_SOUNDDETECTION_
            case RAFT_SoundDetection:           rs_api::RsApi_SoundDetection(stRsApiHandleInfo);           break;
        #endif
            case RAFT_Deterrence:               rs_api::RsApi_Deterrence(stRsApiHandleInfo);               break;
            case RAFT_MobileNotification:       rs_api::RsApi_MobileNotification(stRsApiHandleInfo);       break;
        #ifdef _SUPPORT_DEVICE_SDCARD_
            case RAFT_ContinuousRecording:      rs_api::RsApi_ContinuousRecording(stRsApiHandleInfo);      break;
        #endif
            case RAFT_AudioSettings:            rs_api::RsApi_AudioSettings(stRsApiHandleInfo);            break;
        #ifdef _SUPPORT_NETWORK_WIFI_
            case RAFT_WIFISettings:             rs_api::RsApi_WIFISettings(stRsApiHandleInfo);             break;
        #endif
            case RAFT_ChannelSnap:              rs_api::RsApi_ChannelSnap(stRsApiHandleInfo);              break;
        #ifdef _SUPPORT_DEVICE_SDCARD_
            case RAFT_SearchRecordByMonth:      rs_api::RsApi_SearchRecordByMonth(stRsApiHandleInfo);      break;
            case RAFT_SearchRecordByDay:        rs_api::RsApi_SearchRecordByDay(stRsApiHandleInfo);        break;
        #ifdef _SUPPORT_STREAM_THUMBNAIL_
            case RAFT_SearchThumbnail:          rs_api::RsApi_SearchThumbnail(stRsApiHandleInfo);          break;
        #endif
        #endif
        #ifdef _SUPPORT_SYSTEM_LOG_FILE_
            case RAFT_UploadLog:                rs_api::RsApi_UploadLog(stRsApiHandleInfo);                break;
        #endif
            case RAFT_AutoMaintenance:          rs_api::RsApi_AutoMaintenance(stRsApiHandleInfo);          break;
            case RAFT_NightVision:              rs_api::RsApi_NightVision(stRsApiHandleInfo);              break;
	    #ifdef _SUPPORT_CONSUMER_DEBUG_
	        case RAFT_DeviceDebug:              rs_api::RsApi_DeviceDebug(stRsApiHandleInfo);              break;
	    #endif
            #endif
			case RAFT_SearchRecordByMonth:      rs_api::RsApi_SearchRecordByMonth(stRsApiHandleInfo);      break;
			case RAFT_SearchRecordByDay:        rs_api::RsApi_SearchRecordByDay(stRsApiHandleInfo);        break;
		#ifdef _SUPPORT_STREAM_THUMBNAIL_
			case RAFT_SearchThumbnail:			rs_api::RsApi_SearchThumbnail(stRsApiHandleInfo);		   break;
		#endif
			case RAFT_VmsInfoGet:				rs_api::VMSgetLoginInfo(stRsApiHandleInfo);				   break;
            case RAFT_PassThrough:              rs_api::RsApi_PassThrough(stRsApiHandleInfo);               break;
            default:
            {
                CDEBUG(DBG_COLOR_RED, "Url[%s] not match ...", stRsApiHandleInfo.strUrl.c_str());
            
                hl::json::document jdDataObj;
                jdDataObj.SetObject();
                rs_api::RsApiResponse(std::move(stRsApiHandleInfo.cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                      jdDataObj, RAR_NotSupport, "Device not implemented");
                return;
            }
        }
    }

    void RsApiManage::taskDroped(Task *t)
    {
        RsApiManageTask_S *pstTask = (RsApiManageTask_S *)t;
        RsApi_HandleInfo_S stRsApiHandleInfo {};
        AnalysisRequestData(pstTask->sRequestData, stRsApiHandleInfo);
        hl::json::document jdDataObj;
        jdDataObj.SetObject();
        rs_api::RsApiResponse(std::move(pstTask->cbResponseFunc), stRsApiHandleInfo.strUrl, 
                              jdDataObj, RAR_OperationFailed, "ApiManage task reach max num");

        CDEBUG(DBG_COLOR_RED, "taskCount = %d, strUrl:%s", TaskQueue::taskCount(), stRsApiHandleInfo.strUrl.c_str());
    }

    void RsApiManage::AddTask(const std::string &strRequestUid, const std::string &strRequestData, cloud_pro::response_type &&cbResponseFunc)
    {
        RsApiManageTask_S *pstTask = new RsApiManageTask_S;
        pstTask->sRequestUid = std::move(strRequestUid);
        pstTask->sRequestData = std::move(strRequestData);
        pstTask->cbResponseFunc = std::move(cbResponseFunc);
        TaskQueue::addTask(pstTask);
    }
    
    int RsApiManage::processTask(Task *t)
    {
        RsApiManageTask_S *pstTask = (RsApiManageTask_S *)t;
        RsApi_HandleInfo_S *pstRsApiHandleInfo = new RsApi_HandleInfo_S;
        if(pstRsApiHandleInfo == NULL)
        {
            RsApi_HandleInfo_S stRsApiHandleInfo {};
            AnalysisRequestData(pstTask->sRequestData, stRsApiHandleInfo);
            hl::json::document jdDataObj;
            jdDataObj.SetObject();
            rs_api::RsApiResponse(std::move(pstTask->cbResponseFunc), stRsApiHandleInfo.strUrl, 
                                  jdDataObj, RAR_OperationFailed, "New RsApi_HandleInfo_S failed");
            CDEBUG(DBG_COLOR_RED, "New RsApi_HandleInfo_S failed");
            return 0;
        }
        
        
        std::string strResult = AnalysisRequestData(pstTask->sRequestData, *pstRsApiHandleInfo);        
        if("Ok" != strResult)
        {
            hl::json::document jdDataObj;
            jdDataObj.SetObject();
            rs_api::RsApiResponse(std::move(pstTask->cbResponseFunc), pstRsApiHandleInfo->strUrl, 
                                  jdDataObj, RAR_ParameterError, strResult);
            delete pstRsApiHandleInfo;
            CDEBUG(DBG_COLOR_RED, "AnalysisRequestData failed, result:%s", strResult.c_str());
            return 0;
        }

        pstRsApiHandleInfo->strUid = pstTask->sRequestUid;
        pstRsApiHandleInfo->cbResponseFunc = std::move(pstTask->cbResponseFunc);
        
        
        if(pstRsApiHandleInfo->u32OperationType == RAOT_SET)
        {
            
            RsMuteLock::RsObjLock lock(m_HandleThreadMsgIdLock);
            for(auto iter = m_vHandleThreadMsgId.begin(); iter != m_vHandleThreadMsgId.end(); iter++)
            {
                if(*iter == pstRsApiHandleInfo->strMsgId)
                {
                    delete pstRsApiHandleInfo;
                    return 0;
                }
            }

            if (Upgrade::Instance()->IsUpgrading())
            {
                hl::json::document jdDataObj;
                jdDataObj.SetObject();
                rs_api::RsApiResponse(std::move(pstRsApiHandleInfo->cbResponseFunc), pstRsApiHandleInfo->strUrl, 
                                      jdDataObj, RAR_DeviceUpgrading, "Device upgrading");
                delete pstRsApiHandleInfo;
                CDEBUG(DBG_COLOR_RED, "Device upgrading");
                return 0;
            }
             if((m_vHandleThreadMsgId.size() >= 10) && (pstRsApiHandleInfo->u32FunctionType != RAFT_RebootDevice) && \
                (pstRsApiHandleInfo->u32FunctionType != RAFT_UploadLog))
            {
                hl::json::document jdDataObj;
                jdDataObj.SetObject();
                rs_api::RsApiResponse(std::move(pstRsApiHandleInfo->cbResponseFunc), pstRsApiHandleInfo->strUrl, 
                                      jdDataObj, RAR_OperationFailed, "Handle thread reach max num");

                CDEBUG(DBG_COLOR_RED, "Handle thread reach max num, strUrl:%s", pstRsApiHandleInfo->strUrl.c_str());
                delete pstRsApiHandleInfo;
                return 0;
            }

            m_vHandleThreadMsgId.push_back(pstRsApiHandleInfo->strMsgId);
            CreateDetachedThread(HandleThread, pstRsApiHandleInfo);
        }
        else
        {
            AnalysisHandleFunction(*pstRsApiHandleInfo);
            delete pstRsApiHandleInfo;
        }
        
        return 0;
    }

    void *RsApiManage::HandleThread(void *pParam)
    {
        RsApi_HandleInfo_S *pstRsApiHandleInfo = (RsApi_HandleInfo_S *)pParam;
        std::string strThreadName = boost::str(boost::format("RsApiThread_%1%") % pstRsApiHandleInfo->u32FunctionType);
        prctl(PR_SET_NAME, (unsigned long)strThreadName.c_str(), 0, 0, 0);

        
        RsApiManage::Instance()->AnalysisHandleFunction(*pstRsApiHandleInfo);

        
        RsMuteLock::RsObjLock lock(RsApiManage::Instance()->m_HandleThreadMsgIdLock);
        auto iter = RsApiManage::Instance()->m_vHandleThreadMsgId.begin();
        while(iter != RsApiManage::Instance()->m_vHandleThreadMsgId.end())
        {
            if(*iter == pstRsApiHandleInfo->strMsgId)
            {
                RsApiManage::Instance()->m_vHandleThreadMsgId.erase(iter);
            }

            
            if(iter != RsApiManage::Instance()->m_vHandleThreadMsgId.end())
            {
                iter++;
            }
        }
        
        delete pstRsApiHandleInfo;
        return NULL;
    }
}
