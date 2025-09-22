#ifdef _SUPPORT_THERMAL_

#include "httpapi_thermal.h"
#include "httpapi_common.h"
#include "thermalmanage.h"
#include "rsapplyparams.h"
#include "lightsiren_manager.h"
#include "usermanage.h"
#include "flashmanage.h"

namespace mini_http
{
    void action_FireDetectionConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        int nValue = 0;
        bool bFind = false;
        string Transfer = "";
        const IpcSysJsonPara::FuncSwitch_t *pstFuncSwitch = pIpcJParmManage().getFuncSwitch();
        const IpcSysJsonPara::CameraParam_t *pstCameraParam = NULL;
        GetStructPtrM(pstCameraParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

        bool isChannelPage = false;
        ApiFixedNode<string, 2> ndPageType("page_type", list_of("ChannelConfig")("AlarmConfig"), false, 0);

        if (!rep.FindMember(ndPageType, Transfer))
        {
            return rep.SetRespond(0, "The request data error!");
        }

        if (Transfer != "AlarmConfig" && Transfer != "ChannelConfig")
        {
            return rep.SetRespond(0, "The request data error!");
        }

        if (Transfer == "ChannelConfig")
        {
            isChannelPage = true;
        }

        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);
        ApiRangeNode<int> ndMaxChannel("channel_max", MAX_OPTICAL_CHN_NUM, MAX_CHN_NUM);
        ApiFixedNode<string, 2> ndStatus("status", list_of("Offline")("Online"), false, 0);

        /* Setup */
        ApiObjectNode ndDetection("detection");
        ApiNode<bool> ndtfdtswitch("switch");
        ApiRangeNode<int> ndsensitivity("sensitivity", 1, 100);
        ApiNode<bool> ndScheduleEnable("schedule_enable");

        /* Alarm */
        ApiArrayNode ndAlarmOutManage("alarm_out", 0, pstFuncSwitch->u8IOAlarmOutNum);
        ApiFixedNode<string, MAX_ALARMIO_GROUPNUM> ndAlarmChnItem("");
        initLocalNode(ndAlarmChnItem, 0, pstFuncSwitch->u8IOAlarmOutNum);
        ApiFixedNode<string, 4> ndAlarmOutTime("latch_time", list_of("5")("10")("20")("30"), list_of(0)(1)(2)(3));
        ApiFixedNode<string, 5> ndRecordDelayTime("post_recording", list_of("0")("5")("10")("20")("30"), list_of(254)(0)(1)(2)(3));
        ApiNode<bool> ndSendEmailSwitch("send_email");

        ApiArrayNode ndFtpPicUploadChannel("ftp_picture_upload_channel", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndFtpPicUploadChannelItem("");
        initChannelNode(ndFtpPicUploadChannelItem, 0, MAX_CHN_NUM);

        ApiArrayNode ndCloudPicUploadChannel("picture_cloud_channel", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndCloudPicUploadChannelItem("");
        initChannelNode(ndCloudPicUploadChannelItem, 0, MAX_CHN_NUM);
#ifdef _SUPPORT_VIDEO_UPLOAD_
        ApiArrayNode ndFtpVdUploadChannel("ftp_video_upload_channel", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndFtpVdUploadChannelItem("");
        initChannelNode(ndFtpVdUploadChannelItem, 0, MAX_CHN_NUM);

        ApiArrayNode ndCloudVdUploadChannel("video_cloud_channel", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndCloudVdUploadChannelItem("");
        initChannelNode(ndCloudVdUploadChannelItem, 0, MAX_CHN_NUM);
#endif
        ApiArrayNode ndRecordChannel("record_channel", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndRecordChannelItem("");
        initChannelNode(ndRecordChannelItem, 0, MAX_CHN_NUM);

        ApiNode<bool> ndFloodlightLinkage("light_linkage");
        ApiNode<bool> ndEnforcerLightLinkage("enforcerlight_linkage");
        ApiNode<bool> ndSirenLinkage("siren_linkage");

#ifdef _SUPPORT_EVENTPUSH_
        ApiNode<bool> ndHttpListening("http_listening");
#endif

        ApiRangeNode<int> ndDefaultTimeout("default_timeout", 1, 120000); 

        /* Schedule */
        ApiArrayNode ndCategory("schedule", 0, 5);
        ApiObjectNode ndCategoryItem("");
        ApiArrayNode ndWeek("week", 7, 7);
        ApiObjectNode ndWeekItem("");
        ApiFixedNode<string, 7> ndDay("day", list_of("Sun")("Mon")("Tue")("Wed")("Thu")("Fri")("Sat"), false, 0);
        ApiArrayNode ndTime("time", 48, 48);
        ApiFixedNode<int, 2> ndTimeItem("", list_of(0)(1), false, 0);
        ApiFixedNode<string, 16> ndType("schedule_type");

        if (pstFuncSwitch->EmailEnable)
        {
            ndType.AddValue("SendEmail", IpcSysJsonPara::JST_ELM_FIRE);
        }

        if (pstFuncSwitch->u8IOAlarmOutNum)
        {
            ndType.AddValue("AlarmOut", IpcSysJsonPara::JST_ALM_FIRE);
        }

        if (pstFuncSwitch->FtpEnable)
        {
            ndType.AddValue("FtpPicUpload", IpcSysJsonPara::JST_FTP_FIRE);
#ifdef _SUPPORT_VIDEO_UPLOAD_
            if (pstFuncSwitch->RecToFileEnable)
            {
                ndType.AddValue("FtpVdUpload", IpcSysJsonPara::JST_VDL_FIRE);
            }
#endif
        }

        if (pstFuncSwitch->DropBoxEnable)
        {
            ndType.AddValue("CloudPicUpload", IpcSysJsonPara::JST_CLD_FIRE);
#ifdef _SUPPORT_VIDEO_UPLOAD_
            if (pstFuncSwitch->RecToFileEnable)
            {
                ndType.AddValue("CloudVdUpload", IpcSysJsonPara::JST_CDV_FIRE);
            }
#endif
        }

        if (pstFuncSwitch->RecToFileEnable)
        {
            ndType.AddValue("Record", IpcSysJsonPara::JST_REC_FIRE);
        }

        if (pstFuncSwitch->FloodLightFlag)
        {
            if (pIpcJParmManage().getFuncSwitch()->SupportFullColorMode == RS_FALSE || pstCameraParam->ImageSetting == 1)
            {
                ndType.AddValue("FloodLight", IpcSysJsonPara::JST_FLT_FIRE);
            }
        }

        if (pstFuncSwitch->AudioAlarmFlag)
        {
            ndType.AddValue("Siren", IpcSysJsonPara::JST_SRN_FIRE);
        }

        if (pstFuncSwitch->RedBlueLightEnable)
        {
            ndType.AddValue("EnforcerLight", IpcSysJsonPara::JST_EFT_FIRE);
        }

        if (type == ACTION_RANGE)
        {
            int s32ThermalChn = MAX_OPTICAL_CHN_NUM;
            rep.AddMember(ndMaxChannel, MAX_THERMAL_CHN_NUM);
            bool bFind = false;
            hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
            if (!bFind)
            {
                hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);
                if (retValue != rep.GetData())
                {
                    pChannelInfo = &retValue;
                }
            }

            hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[s32ThermalChn], pChannelInfo);
            rep.AddItemsMemberRange(ndStatus, &channelItem, "Only offline channel has this variable.", "", AutoReply::MODE_R);

            if (isChannelPage)
            {
                hl::json::Value &DetectionItem = rep.AddItemsMemberRange(ndDetection, &channelItem);
                rep.AddItemsMemberRange(ndtfdtswitch, &DetectionItem);
                rep.AddItemsMemberRange(ndsensitivity, &DetectionItem);
                if (MainThread::Instance()->CheckThermalFuncSchedule())
                {
                    rep.AddItemsMemberRange(ndScheduleEnable, &DetectionItem);
                }
            }
            else
            {
                if (pstFuncSwitch->RecToFileEnable)
                {
                    rep.AddItemsMemberRange(ndRecordDelayTime, &channelItem);
                    rep.AddItemsMemberRange(ndRecordChannel, ndRecordChannelItem, &channelItem);
                }

                if (pstFuncSwitch->u8IOAlarmOutNum)
                {
                    rep.AddItemsMemberRange(ndAlarmOutManage, ndAlarmChnItem, &channelItem);
                    rep.AddItemsMemberRange(ndAlarmOutTime, &channelItem);
                }

                if (pstFuncSwitch->EmailEnable)
                {
                    rep.AddItemsMemberRange(ndSendEmailSwitch, &channelItem);
                }

                if (pstFuncSwitch->FtpEnable)
                {
                    rep.AddItemsMemberRange(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, &channelItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                    rep.AddItemsMemberRange(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, &channelItem);
#endif
                }

                if (pstFuncSwitch->DropBoxEnable)
                {
                    rep.AddItemsMemberRange(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, &channelItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                    if (pstFuncSwitch->RecToFileEnable)
                    {
                        rep.AddItemsMemberRange(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, &channelItem);
                    }
#endif
                }

                if ((pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag) &&
                    (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pstCameraParam->ImageSetting != 0))
                {
                    rep.AddItemsMemberRange(ndFloodlightLinkage, &channelItem);
                }

                if (pstFuncSwitch->RedBlueLightEnable)
                {
                    rep.AddItemsMemberRange(ndEnforcerLightLinkage, &channelItem);
                }

                if (pstFuncSwitch->AudioAlarmFlag)
                {
                    rep.AddItemsMemberRange(ndSirenLinkage, &channelItem);
                }

#ifdef _SUPPORT_EVENTPUSH_
                rep.AddItemsMemberRange(ndHttpListening, &channelItem);
#endif

                hl::json::Value &category = rep.AddItemsMemberRange(ndCategory, &channelItem);
                hl::json::Value &categoryItem = rep.AddItemsMemberRange(ndCategoryItem, &category);
                rep.AddMemberRange(ndType, &categoryItem);
                hl::json::Value &week = rep.AddMemberRange(ndWeek, &categoryItem);
                hl::json::Value &weekItem = rep.AddItemsMemberRange(ndWeekItem, &week);
                rep.AddMemberRange(ndDay, &weekItem);
                hl::json::Value &time = rep.AddMemberRange(ndTime, &weekItem);
                rep.AddItemsMemberRange(ndTimeItem, &time);
            }
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::FireDetectionParam_t *pstFireParam = NULL;
            GetStructPtrM(pstFireParam, IpcSysJsonPara::FireDetectionParam_t, IpcSysJsonPara::TYPE_ALARM_FIRE);
            const IpcSysJsonPara::DeterrenceParam_t *pstDeterrenceParam = NULL;
            GetStructPtrM(pstDeterrenceParam, IpcSysJsonPara::DeterrenceParam_t, IpcSysJsonPara::TYPE_DETERRENCEPARAM);

            int s32ThermalChn = MAX_OPTICAL_CHN_NUM;
            bool bFind = false;
            hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
            if (!bFind)
            {
                hl::json::Value objChannelInfo(hl::json::kObjectType);
                hl::json::Value &retValue = rep.AddMember(ndChannelInfo, objChannelInfo);
                if (retValue != rep.GetData())
                {
                    pChannelInfo = &retValue;
                }
            }

            hl::json::Value objChannel(hl::json::kObjectType);

            if (isChannelPage)
            {
                rep.AddMember(ndStatus, 1, &objChannel);

                hl::json::Value DetectionValue(hl::json::kObjectType);
                rep.AddMember(ndtfdtswitch, pstFireParam->ChnSwitch, &DetectionValue);
                rep.AddMember(ndsensitivity, pstFireParam->Sensitive, &DetectionValue);
                rep.AddMember(ndDetection, DetectionValue, &objChannel);
            }
            else
            {
                if (pstFuncSwitch->RecToFileEnable)
                {
                    rep.AddMember(ndRecordDelayTime, pstFireParam->RecordDelayTime, &objChannel);

                    hl::json::Value jvChnArray(hl::json::kArrayType);
                    for (int j = 0; j < MAX_CHN_NUM; j++)
                    {
                        if (CHK_BIT(&pstFireParam->RecordSwitch, j))
                            rep.AddMember(ndRecordChannelItem, j, &jvChnArray);
                    }
                    rep.AddMember(ndRecordChannel, ndRecordChannelItem, jvChnArray, &objChannel);
                }

                if (pstFuncSwitch->u8IOAlarmOutNum)
                {
                    hl::json::Value AlarmOutManage(hl::json::kArrayType);

                    for (int i = 0; i < pstFuncSwitch->u8IOAlarmOutNum; i++)
                    {
                        if (CHK_BIT(&pstFireParam->AlarmOutLinkChn, i))
                        {
                            rep.AddMember(ndAlarmChnItem, i, &AlarmOutManage);
                        }
                    }

                    rep.AddMember(ndAlarmOutManage, AlarmOutManage, &objChannel);
                    rep.AddMember(ndAlarmOutTime, pstFireParam->AlarmOutTime, &objChannel);
                }

                if (pstFuncSwitch->EmailEnable)
                {
                    rep.AddMember(ndSendEmailSwitch, pstFireParam->EmailLink, &objChannel);
                }

                if (pstFuncSwitch->FtpEnable)
                {
                    hl::json::Value jvChnArray(hl::json::kArrayType);
                    for (int j = 0; j < MAX_CHN_NUM; j++)
                    {
                        if (CHK_BIT(&pstFireParam->FtpUploadSwitch, j))
                            rep.AddMember(ndFtpPicUploadChannelItem, j, &jvChnArray);
                    }
                    rep.AddMember(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, jvChnArray, &objChannel);

#ifdef _SUPPORT_VIDEO_UPLOAD_
                    hl::json::Value jvChnArray1(hl::json::kArrayType);
                    for (int j = 0; j < MAX_CHN_NUM; j++)
                    {
                        if (CHK_BIT(&pstFireParam->FtpVdUploadSwitch, j))
                            rep.AddMember(ndFtpVdUploadChannelItem, j, &jvChnArray1);
                    }
                    rep.AddMember(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, jvChnArray1, &objChannel);
#endif
                }

                if (pstFuncSwitch->DropBoxEnable)
                {
                    hl::json::Value jvChnArray(hl::json::kArrayType);
                    for (int j = 0; j < MAX_CHN_NUM; j++)
                    {
                        if (CHK_BIT(&pstFireParam->CloudSwitch, j))
                            rep.AddMember(ndCloudPicUploadChannelItem, j, &jvChnArray);
                    }
                    rep.AddMember(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, jvChnArray, &objChannel);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                    if (pstFuncSwitch->RecToFileEnable)
                    {
                        hl::json::Value jvChnArray1(hl::json::kArrayType);
                        for (int j = 0; j < MAX_CHN_NUM; j++)
                        {
                            if (CHK_BIT(&pstFireParam->CloudVdSwitch, j))
                                rep.AddMember(ndCloudVdUploadChannelItem, j, &jvChnArray1);
                        }
                        rep.AddMember(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, jvChnArray1, &objChannel);
                    }
#endif
                }

                if ((pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag) &&
                    (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pstCameraParam->ImageSetting != 0))
                {
                    rep.AddMember(ndFloodlightLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[s32ThermalChn].FloodLightLinkSwitch, DETERRENCE_FIRE), &objChannel);
                }

                if (pstFuncSwitch->AudioAlarmFlag)
                {
                    rep.AddMember(ndSirenLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[s32ThermalChn].SirenLinkSwitch, DETERRENCE_FIRE), &objChannel);
                }

                if (pstFuncSwitch->RedBlueLightEnable)
                {
                    rep.AddMember(ndEnforcerLightLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[s32ThermalChn].WarningLightLinkSwitch, DETERRENCE_FIRE), &objChannel);
                }

#ifdef _SUPPORT_EVENTPUSH_
                const IpcSysJsonPara::EventMotionParam_t *pstEventParam = NULL;
                GetStructPtrM(pstEventParam, IpcSysJsonPara::EventMotionParam_t, IpcSysJsonPara::TYPE_ALARM_EVENT);
                rep.AddMember(ndHttpListening, pstEventParam[s32ThermalChn].LinkagePushSwitch[19], &objChannel);
#endif

                hl::json::Value arrMode(hl::json::kArrayType);
                for (int n = 0; n != ndType.GetUseCount(); n++)
                {
                    int as32Type;
                    hl::json::Value objMode(hl::json::kObjectType);
                    if (ndType.GetSrcValueByIndex(n, as32Type))
                    {
                        unsigned char u8Schedule[8][48]{};
                        pIpcJParmManage().GetScheduleParameter(as32Type, u8Schedule, s32ThermalChn);

                        hl::json::Value arrDay(hl::json::kArrayType);
                        for (int i = 0; i != 7; i++)
                        {
                            hl::json::Value objDay(hl::json::kObjectType);
                            rep.AddMember(ndDay, i, &objDay);
                            hl::json::Value arrTimeData(hl::json::kArrayType);

                            for (int j = 0; j < 48; j++)
                            {
                                rep.AddMember(ndTimeItem, u8Schedule[i][j], &arrTimeData);
                            }

                            rep.AddMember(ndTime, arrTimeData, &objDay);
                            rep.AddMember(ndWeekItem, objDay, &arrDay);
                        }

                        rep.AddMember(ndType, as32Type, &objMode);
                        rep.AddMember(ndWeek, arrDay, &objMode);
                        rep.AddMember(ndCategoryItem, objMode, &arrMode);
                    }
                }

                rep.AddMember(ndCategory, arrMode, &objChannel);
            }

            rep.AddMember(vcNdChannel[s32ThermalChn], objChannel, pChannelInfo);
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::FireDetectionParam_t stFireParam, stFireParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FIRE, stFireParam);
            rs_memcpy_s(&stFireParamBp, sizeof(stFireParamBp), &stFireParam, sizeof(stFireParam));

            IpcSysJsonPara::DeterrenceParam_t stDeterrenceParam[MAX_CHN_NUM], stDeterrenceParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_DETERRENCEPARAM, stDeterrenceParam);
            rs_memcpy_s(stDeterrenceParamBp, sizeof(stDeterrenceParamBp), stDeterrenceParam, sizeof(stDeterrenceParam));

#ifdef _SUPPORT_EVENTPUSH_
            IpcSysJsonPara::EventMotionParam_t stEventParam[MAX_CHN_NUM], stEventParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_EVENT, stEventParam);
            rs_memcpy_s(stEventParamBp, sizeof(stEventParamBp), stEventParam, sizeof(stEventParam));
#endif

            int s32ThermalChn = MAX_OPTICAL_CHN_NUM;
            unsigned int u32ChnParamBit = 0;
            bool bFind = false;

            const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
            if (bFind && objChannelInfo.IsObject())
            {
                const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[s32ThermalChn], bFind, &objChannelInfo);
                if (bFind && objChannel.IsObject())
                {
                    SET_BIT_UNINT(&u32ChnParamBit, s32ThermalChn);

                    if (isChannelPage)
                    {
                        const hl::json::Value &objDetection = rep.FindMember(ndDetection, bFind, &objChannel);
                        if (bFind && objDetection.IsObject())
                        {
                            if (rep.FindMember(ndtfdtswitch, nValue, &objDetection) && !MainThread::Instance()->CheckThermalFuncSchedule())
                            {
                                stFireParam.ChnSwitch = nValue;
                            }

                            if (rep.FindMember(ndsensitivity, nValue, &objDetection))
                            {
                                stFireParam.Sensitive = nValue;
                            }
                        }
                    }
                    else
                    {
                        if (pstFuncSwitch->RecToFileEnable)
                        {
                            if (rep.FindMember(ndRecordDelayTime, nValue, &objChannel))
                            {
                                stFireParam.RecordDelayTime = nValue;
                            }

                            std::list<int> lstRecordChannel;
                            if (rep.FindMember(ndRecordChannel, ndRecordChannelItem, lstRecordChannel, &objChannel))
                            {
                                stFireParam.RecordSwitch = 0;
                                for (BOOST_AUTO(ptr, lstRecordChannel.begin()); ptr != lstRecordChannel.end(); ptr++)
                                {
                                    SET_BIT(&stFireParam.RecordSwitch, *ptr);
                                }
                            }
                        }

                        if (pstFuncSwitch->u8IOAlarmOutNum)
                        {
                            if (rep.FindMember(ndAlarmOutTime, nValue, &objChannel))
                            {
                                stFireParam.AlarmOutTime = nValue;
                            }

                            list<int> lstAlarmOutManage;
                            if (rep.FindMember(ndAlarmOutManage, ndAlarmChnItem, lstAlarmOutManage, &objChannel))
                            {
                                stFireParam.AlarmOutLinkChn = 0;
                                for (BOOST_AUTO(ptr, lstAlarmOutManage.begin()); ptr != lstAlarmOutManage.end(); ptr++)
                                {
                                    SET_BIT(&stFireParam.AlarmOutLinkChn, *ptr);
                                }
                            }
                        }

                        if (pstFuncSwitch->EmailEnable && rep.FindMember(ndSendEmailSwitch, nValue, &objChannel))
                        {
                            stFireParam.EmailLink = nValue;
                        }

                        if (pstFuncSwitch->FtpEnable)
                        {
                            std::list<int> lstFtpUploadChannel;
                            if (rep.FindMember(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, lstFtpUploadChannel, &objChannel))
                            {
                                stFireParam.FtpUploadSwitch = 0;
                                for (BOOST_AUTO(ptr, lstFtpUploadChannel.begin()); ptr != lstFtpUploadChannel.end(); ptr++)
                                {
                                    SET_BIT(&stFireParam.FtpUploadSwitch, *ptr);
                                }
                            }
                        }

#ifdef _SUPPORT_VIDEO_UPLOAD_
                        if (pstFuncSwitch->FtpEnable)
                        {
                            std::list<int> lstFtpVdUploadChannel;
                            if (rep.FindMember(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, lstFtpVdUploadChannel, &objChannel))
                            {
                                stFireParam.FtpVdUploadSwitch = 0;
                                for (BOOST_AUTO(ptr, lstFtpVdUploadChannel.begin()); ptr != lstFtpVdUploadChannel.end(); ptr++)
                                {
                                    SET_BIT(&stFireParam.FtpVdUploadSwitch, *ptr);
                                }
                            }
                        }

                        if (pstFuncSwitch->RecToFileEnable && pstFuncSwitch->DropBoxEnable)
                        {
                            std::list<int> lstCloudVdChannel;
                            if (rep.FindMember(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, lstCloudVdChannel, &objChannel))
                            {
                                stFireParam.CloudVdSwitch = 0;
                                for (BOOST_AUTO(ptr, lstCloudVdChannel.begin()); ptr != lstCloudVdChannel.end(); ptr++)
                                {
                                    SET_BIT(&stFireParam.CloudVdSwitch, *ptr);
                                }
                            }
                        }
#endif

                        if (pstFuncSwitch->DropBoxEnable)
                        {
                            std::list<int> lstCloudPicChannel;
                            if (rep.FindMember(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, lstCloudPicChannel, &objChannel))
                            {
                                stFireParam.CloudSwitch = 0;
                                for (BOOST_AUTO(ptr, lstCloudPicChannel.begin()); ptr != lstCloudPicChannel.end(); ptr++)
                                {
                                    SET_BIT(&stFireParam.CloudSwitch, *ptr);
                                }
                            }
                        }

                        if ((pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag) &&
                            (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pstCameraParam->ImageSetting != 0) &&
                            rep.FindMember(ndFloodlightLinkage, nValue, &objChannel))
                        {
                            if (nValue)
                            {
                                SET_BIT_UNINT(&stDeterrenceParam[s32ThermalChn].FloodLightLinkSwitch, DETERRENCE_FIRE);
                            }
                            else
                            {
                                CLR_BIT_UNINT(&stDeterrenceParam[s32ThermalChn].FloodLightLinkSwitch, DETERRENCE_FIRE);
                            }
                        }

                        if (pstFuncSwitch->RedBlueLightEnable &&
                            rep.FindMember(ndEnforcerLightLinkage, nValue, &objChannel))
                        {
                            if (nValue)
                            {
                                SET_BIT_UNINT(&stDeterrenceParam[s32ThermalChn].WarningLightLinkSwitch, DETERRENCE_FIRE);
                            }
                            else
                            {
                                CLR_BIT_UNINT(&stDeterrenceParam[s32ThermalChn].WarningLightLinkSwitch, DETERRENCE_FIRE);
                            }
                        }

                        if (pstFuncSwitch->AudioAlarmFlag && rep.FindMember(ndSirenLinkage, nValue, &objChannel))
                        {
                            if (nValue)
                            {
                                SET_BIT_UNINT(&stDeterrenceParam[s32ThermalChn].SirenLinkSwitch, DETERRENCE_FIRE);
                            }
                            else
                            {
                                CLR_BIT_UNINT(&stDeterrenceParam[s32ThermalChn].SirenLinkSwitch, DETERRENCE_FIRE);
                            }
                        }

#ifdef _SUPPORT_EVENTPUSH_
                        if (rep.FindMember(ndHttpListening, nValue, &objChannel))
                        {
                            stEventParam[s32ThermalChn].LinkagePushSwitch[19] = (RS_U8)nValue;
                        }
#endif

                        const hl::json::Value &categoryArray = rep.FindMember(ndCategory, bFind, &objChannel);
                        if (bFind && categoryArray.IsArray())
                        {
                            for (unsigned int k = 0; k < categoryArray.Size(); k++)
                            {
                                int as32Type = 0;
                                const hl::json::Value &objCategory = categoryArray[k];

                                if (rep.FindMember(ndType, nValue, &objCategory))
                                {
                                    as32Type = nValue;
                                }

                                const hl::json::Value &weekArray = rep.FindMember(ndWeek, bFind, &objCategory);
                                if (bFind && weekArray.IsArray() && (weekArray.Size() == 7))
                                {
                                    unsigned char u8Schedule[8][48]{};

                                    for (unsigned int w = 0; w < weekArray.Size(); w++)
                                    {
                                        int as32DayIndex = 0;
                                        const hl::json::Value &objDay = weekArray[w];

                                        if (rep.FindMember(ndDay, nValue, &objDay))
                                        {
                                            as32DayIndex = nValue;
                                        }

                                        list<int> lstTime;
                                        int as32TimeIndex = 0;

                                        if (rep.FindMember(ndTime, ndTimeItem, lstTime, &objDay))
                                        {
                                            for (BOOST_AUTO(ptr, lstTime.begin()); ptr != lstTime.end(); ptr++)
                                            {
                                                u8Schedule[as32DayIndex][as32TimeIndex] = *ptr;
                                                ++as32TimeIndex;
                                            }
                                        }
                                    }

                                    pIpcJParmManage().SetScheduleParameter(as32Type, u8Schedule, s32ThermalChn);
                                }
                            }
                        }
                    }
                }
            }

            if (rep.HasInValidMember())
            {
                return rep.SetRespond(0, "The request data error!");
            }

            if (memcmp(stDeterrenceParam, stDeterrenceParamBp, sizeof(stDeterrenceParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_DETERRENCEPARAM, stDeterrenceParam, u32ChnParamBit, true);
            }

            if (memcmp(&stFireParam, &stFireParamBp, sizeof(stFireParam)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_FIRE, stFireParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_FIRE, &stFireParamBp, &stFireParam);
            }

#ifdef _SUPPORT_EVENTPUSH_
            if (memcmp(stEventParam, stEventParamBp, sizeof(stEventParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_EVENT, stEventParam, u32ChnParamBit, false);

                if (stFireParamBp.ChnSwitch != stFireParam.ChnSwitch)
                {
                    AlarmeventPush::Instance()->statusChangeFlag = true;
                }
            }
#endif

             
            if (u32ChnParamBit)
            {
                if ((pstFuncSwitch->FloodLightFlag) ||
                    (pstFuncSwitch->RedBlueLightEnable) ||
                    (pstFuncSwitch->AudioAlarmFlag))
                {
                    LightSiren_Manager::Instance()->update_deterrence_status(LightSiren_Manager::LSM_FIRE_E);
                }
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeFireDetectionConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_FIRE);
    }

    void action_getFireDetectionConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_FIRE);
    }

    void action_setFireDetectionConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_FIRE);
    }

    void action_MeasurementConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        int nValue = 0;
        int s32ThermalChn = MAX_OPTICAL_CHN_NUM;
        bool bFind = false;
        string Transfer = "";
        double dValue = 0.00;
        const IpcSysJsonPara::FuncSwitch_t *pstFuncSwitch = pIpcJParmManage().getFuncSwitch();
        const IpcSysJsonPara::CameraParam_t *pstCameraParam = NULL;
        GetStructPtrM(pstCameraParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

        bool isChannelPage = false;
        ApiFixedNode<string, 2> ndPageType("page_type", list_of("ChannelConfig")("AlarmConfig"), false, 0);

        if (!rep.FindMember(ndPageType, Transfer))
        {
            return rep.SetRespond(0, "The request data error!");
        }

        if (Transfer != "AlarmConfig" && Transfer != "ChannelConfig")
        {
            return rep.SetRespond(0, "The request data error!");
        }

        if (Transfer == "ChannelConfig")
        {
            isChannelPage = true;
        }

        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);
        ApiRangeNode<int> ndMaxChannel("channel_max", MAX_OPTICAL_CHN_NUM, MAX_CHN_NUM);
        ApiFixedNode<string, 2> ndStatus("status", list_of("Offline")("Online"), false, 0);

        /* Setup */
        ApiNode<bool> ndmstswitch("switch");
        ApiNode<bool> ndScheduleEnable("schedule_enable");
        ApiNode<bool> ndColorBarSwitch("colorbar_switch");
        ApiNode<bool> ndDpTempOnStreamSwitch("display_temp_on_stream");
        ApiNode<bool> ndDpTempOnOpticalChnSwitch("display_temp_on_optical");
        ApiNode<bool> ndDpMaxTempSwitch("display_max_temp");
        ApiNode<bool> ndDpMinTempSwitch("display_min_temp");
        ApiNode<bool> ndDpAverageTempSwitch("display_average_temp");
        ApiFixedNode<string, 2> ndDpPos("display_pos");
        ndDpPos.AddValue("Near Target", 0);
        ndDpPos.AddValue("Top Left", 1);

        ApiNode<bool> ndSpotMeasurementswitch("spot_measurement");
        ApiFixedNode<string, 3> ndTempUnit("temp_unit", list_of("Degree Celsius")("Degree Fahrenheit")("Degree Kelvin"), false, 0);
        ApiRangeNode<double> ndEmissivity("emissivity", 0.01, 1);
        ApiFixedNode<string, 2> ndDistanceUnit("distance_unit", list_of("Meter")("Feet"), false, 0);

        ApiObjectNode ndPos("rule_info");
        ApiObjectNode ndrule("rule_rect");
        ApiObjectNode ndPosItem("");
        ApiObjectNode ndrulenum1("rule_number1");
        ApiRangeNode<int> ndPosX1("x1", 0, 704);
        ApiRangeNode<int> ndPosX2("x2", 0, 704);
        ApiRangeNode<int> ndPosX3("x3", 0, 704);
        ApiRangeNode<int> ndPosX4("x4", 0, 704);
        ApiRangeNode<int> ndPosY1("y1", 0, 576);
        ApiRangeNode<int> ndPosY2("y2", 0, 576);
        ApiRangeNode<int> ndPosY3("y3", 0, 576);
        ApiRangeNode<int> ndPosY4("y4", 0, 576);

        /* Alarm */
        ApiArrayNode ndAlarmOutManage("alarm_out", 0, pstFuncSwitch->u8IOAlarmOutNum);
        ApiFixedNode<string, MAX_ALARMIO_GROUPNUM> ndAlarmChnItem("");
        initLocalNode(ndAlarmChnItem, 0, pstFuncSwitch->u8IOAlarmOutNum);
        ApiFixedNode<string, 4> ndAlarmOutTime("latch_time", list_of("5")("10")("20")("30"), list_of(0)(1)(2)(3));
        ApiFixedNode<string, 5> ndRecordDelayTime("post_recording", list_of("0")("5")("10")("20")("30"), list_of(254)(0)(1)(2)(3));
        ApiNode<bool> ndSendEmailSwitch("send_email");

        ApiArrayNode ndFtpPicUploadChannel("ftp_picture_upload_channel", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndFtpPicUploadChannelItem("");
        initChannelNode(ndFtpPicUploadChannelItem, 0, MAX_CHN_NUM);

        ApiArrayNode ndCloudPicUploadChannel("picture_cloud_channel", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndCloudPicUploadChannelItem("");
        initChannelNode(ndCloudPicUploadChannelItem, 0, MAX_CHN_NUM);
#ifdef _SUPPORT_VIDEO_UPLOAD_
        ApiArrayNode ndFtpVdUploadChannel("ftp_video_upload_channel", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndFtpVdUploadChannelItem("");
        initChannelNode(ndFtpVdUploadChannelItem, 0, MAX_CHN_NUM);

        ApiArrayNode ndCloudVdUploadChannel("video_cloud_channel", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndCloudVdUploadChannelItem("");
        initChannelNode(ndCloudVdUploadChannelItem, 0, MAX_CHN_NUM);
#endif
        ApiNode<bool> ndFloodlightLinkage("light_linkage");
        ApiNode<bool> ndEnforcerLightLinkage("enforcerlight_linkage");
        ApiNode<bool> ndSirenLinkage("siren_linkage");

#ifdef _SUPPORT_EVENTPUSH_
        ApiNode<bool> ndHttpListening("http_listening");
#endif

        ApiArrayNode ndRecordChannel("record_channel", 0, MAX_CHN_NUM);
        ApiFixedNode<string, MAX_CHN_NUM> ndRecordChannelItem("");
        initChannelNode(ndRecordChannelItem, 0, MAX_CHN_NUM);

        ApiRangeNode<int> ndDefaultTimeout("default_timeout", 1, 120000); 

        /* Schedule */
        ApiArrayNode ndCategory("schedule", 0, 5);
        ApiObjectNode ndCategoryItem("");
        ApiArrayNode ndWeek("week", 7, 7);
        ApiObjectNode ndWeekItem("");
        ApiFixedNode<string, 7> ndDay("day", list_of("Sun")("Mon")("Tue")("Wed")("Thu")("Fri")("Sat"), false, 0);
        ApiArrayNode ndTime("time", 48, 48);
        ApiFixedNode<int, 2> ndTimeItem("", list_of(0)(1), false, 0);
        ApiFixedNode<string, 16> ndType("schedule_type");

        if (pstFuncSwitch->EmailEnable)
        {
            ndType.AddValue("SendEmail", IpcSysJsonPara::JST_ELM_MEASURE);
        }

        if (pstFuncSwitch->u8IOAlarmOutNum)
        {
            ndType.AddValue("AlarmOut", IpcSysJsonPara::JST_ALM_MEASURE);
        }

        if (pstFuncSwitch->FtpEnable)
        {
            ndType.AddValue("FtpPicUpload", IpcSysJsonPara::JST_FTP_MEASURE);
#ifdef _SUPPORT_VIDEO_UPLOAD_
            if (pstFuncSwitch->RecToFileEnable)
            {
                ndType.AddValue("FtpVdUpload", IpcSysJsonPara::JST_VDL_MEASURE);
            }
#endif
        }

        if (pstFuncSwitch->DropBoxEnable)
        {
            ndType.AddValue("CloudPicUpload", IpcSysJsonPara::JST_CLD_MEASURE);
#ifdef _SUPPORT_VIDEO_UPLOAD_
            if (pstFuncSwitch->RecToFileEnable)
            {
                ndType.AddValue("CloudVdUpload", IpcSysJsonPara::JST_CDV_MEASURE);
            }
#endif
        }

        if (pstFuncSwitch->RecToFileEnable)
        {
            ndType.AddValue("Record", IpcSysJsonPara::JST_REC_MEASURE);
        }

        if (pstFuncSwitch->FloodLightFlag)
        {
            if (pIpcJParmManage().getFuncSwitch()->SupportFullColorMode == RS_FALSE || pstCameraParam->ImageSetting == 1)
            {
                ndType.AddValue("FloodLight", IpcSysJsonPara::JST_FLT_MEASURE);
            }
        }

        if (pstFuncSwitch->AudioAlarmFlag)
        {
            ndType.AddValue("Siren", IpcSysJsonPara::JST_SRN_MEASURE);
        }

        if (pstFuncSwitch->RedBlueLightEnable )
        {
            ndType.AddValue("EnforcerLight", IpcSysJsonPara::JST_EFT_MEASURE);
        }

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, MAX_THERMAL_CHN_NUM);

            bool bFind = false;
            hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
            if (!bFind)
            {
                hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);
                if (retValue != rep.GetData())
                {
                    pChannelInfo = &retValue;
                }
            }

            hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[s32ThermalChn], pChannelInfo);
            rep.AddItemsMemberRange(ndStatus, &channelItem, "Only offline channel has this variable.", "", AutoReply::MODE_R);

            if (isChannelPage)
            {
                rep.AddItemsMemberRange(ndmstswitch, &channelItem);
                if (MainThread::Instance()->CheckThermalFuncSchedule())
                {
                    rep.AddItemsMemberRange(ndScheduleEnable, &channelItem);
                }
                rep.AddItemsMemberRange(ndColorBarSwitch, &channelItem);
                rep.AddItemsMemberRange(ndDpTempOnStreamSwitch, &channelItem);
                rep.AddItemsMemberRange(ndDpTempOnOpticalChnSwitch, &channelItem);
                rep.AddItemsMemberRange(ndDpMaxTempSwitch, &channelItem);
                rep.AddItemsMemberRange(ndDpMinTempSwitch, &channelItem);
                rep.AddItemsMemberRange(ndDpAverageTempSwitch, &channelItem);
                rep.AddItemsMemberRange(ndDpPos, &channelItem);
                rep.AddItemsMemberRange(ndSpotMeasurementswitch, &channelItem);
                rep.AddItemsMemberRange(ndTempUnit, &channelItem);
                ndEmissivity.SetDefaultValue(0.98);
                rep.AddItemsMemberRange(ndEmissivity, &channelItem, "", "", AutoReply::MODE_R, true, true);
                rep.AddItemsMemberRange(ndDistanceUnit, &channelItem);

                ApiObjectNode ndDistance("target_distance");
                hl::json::Value &DistanceTempInfo = rep.AddItemsMemberRange(ndDistance, &channelItem);
                const char *s8DistanceUnitType[] = {"Meter", "Feet"};
                for (int i = 0; i < 2; i++)
                {
                    const BaseDistanceData_S &stBaseDisData = ThermalManage::Instance()->GetBaseDistanceData((Thermal::DistanceUnit_E)i);
                    ApiRangeNode<double> ndDistanceUnit(s8DistanceUnitType[i], stBaseDisData.fMinMeasureDis, stBaseDisData.fMaxMeasureDis);
                    ndDistanceUnit.SetDefaultValue(stBaseDisData.fDefMeasureDis);
                    rep.AddItemsMemberRange(ndDistanceUnit, &DistanceTempInfo, "", "", AutoReply::MODE_R, true, true);
                }

                const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
                GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);

                ApiObjectNode ndTempDate("reflective_temp");
                hl::json::Value &GainTempInfo = rep.AddItemsMemberRange(ndTempDate, &channelItem);
                const RS_S8 *s8TempUnitType[] = {"Degree Celsius", "Degree Fahrenheit", "Degree Kelvin"};
                for (int j = 0; j < 3; j++)
                {
                    const BaseTempData_S &stBaseTempData = ThermalManage::Instance()->GetBaseTempData((Thermal::TempUnit_E)j, (Thermal::GainMode_E)pstMeasureParam->GainMode);
                    ApiRangeNode<double> ndTempUnit(s8TempUnitType[j], stBaseTempData.fMinReflectionTemp, stBaseTempData.fMaxReflectionTemp);
                    ndTempUnit.SetDefaultValue(stBaseTempData.fDefReflectionTemp);
                    rep.AddItemsMemberRange(ndTempUnit, &GainTempInfo, "", "", AutoReply::MODE_R, true, true);
                }
            }
            else
            {
                if (pstFuncSwitch->RecToFileEnable)
                {
                    rep.AddItemsMemberRange(ndRecordDelayTime, &channelItem);
                    rep.AddItemsMemberRange(ndRecordChannel, ndRecordChannelItem, &channelItem);
                }

                if (pstFuncSwitch->u8IOAlarmOutNum)
                {
                    rep.AddItemsMemberRange(ndAlarmOutManage, ndAlarmChnItem, &channelItem);
                    rep.AddItemsMemberRange(ndAlarmOutTime, &channelItem);
                }

                if (pstFuncSwitch->EmailEnable)
                {
                    rep.AddItemsMemberRange(ndSendEmailSwitch, &channelItem);
                }

                if (pstFuncSwitch->FtpEnable)
                {
                    rep.AddItemsMemberRange(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, &channelItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                    rep.AddItemsMemberRange(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, &channelItem);
#endif
                }

                if (pstFuncSwitch->DropBoxEnable)
                {
                    rep.AddItemsMemberRange(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, &channelItem);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                    if (pstFuncSwitch->RecToFileEnable)
                    {
                        rep.AddItemsMemberRange(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, &channelItem);
                    }
#endif
                }

                if ((pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag) &&
                    (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pstCameraParam->ImageSetting != 0))
                {
                    rep.AddItemsMemberRange(ndFloodlightLinkage, &channelItem);
                }

                if (pstFuncSwitch->RedBlueLightEnable )
                {
                    rep.AddItemsMemberRange(ndEnforcerLightLinkage, &channelItem);
                }

                if (pstFuncSwitch->AudioAlarmFlag)
                {
                    rep.AddItemsMemberRange(ndSirenLinkage, &channelItem);
                }

#ifdef _SUPPORT_EVENTPUSH_
                rep.AddItemsMemberRange(ndHttpListening, &channelItem);
#endif

                hl::json::Value &category = rep.AddItemsMemberRange(ndCategory, &channelItem);
                hl::json::Value &categoryItem = rep.AddItemsMemberRange(ndCategoryItem, &category);
                rep.AddMemberRange(ndType, &categoryItem);
                hl::json::Value &week = rep.AddMemberRange(ndWeek, &categoryItem);
                hl::json::Value &weekItem = rep.AddItemsMemberRange(ndWeekItem, &week);
                rep.AddMemberRange(ndDay, &weekItem);
                hl::json::Value &time = rep.AddMemberRange(ndTime, &weekItem);
                rep.AddItemsMemberRange(ndTimeItem, &time);
            }
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
            GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);
            const IpcSysJsonPara::DeterrenceParam_t *pstDeterrenceParam = NULL;
            GetStructPtrM(pstDeterrenceParam, IpcSysJsonPara::DeterrenceParam_t, IpcSysJsonPara::TYPE_DETERRENCEPARAM);

            bool bFind = false;
            hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
            if (!bFind)
            {
                hl::json::Value objChannelInfo(hl::json::kObjectType);
                hl::json::Value &retValue = rep.AddMember(ndChannelInfo, objChannelInfo);
                if (retValue != rep.GetData())
                {
                    pChannelInfo = &retValue;
                }
            }

            hl::json::Value objChannel(hl::json::kObjectType);

            if (isChannelPage)
            {
                rep.AddMember(ndStatus, 1, &objChannel);
                rep.AddMember(ndmstswitch, pstMeasureParam->ChnSwitch, &objChannel);
                rep.AddMember(ndColorBarSwitch, pstMeasureParam->ColorBarSwitch, &objChannel);
                rep.AddMember(ndDpTempOnOpticalChnSwitch, CHK_BIT(&pstMeasureParam->DisplayTempOnPlace, 0), &objChannel);
                rep.AddMember(ndDpTempOnStreamSwitch, CHK_BIT(&pstMeasureParam->DisplayTempOnPlace, 1), &objChannel);
                rep.AddMember(ndDpMaxTempSwitch, pstMeasureParam->DisplayMaxTemp, &objChannel);
                rep.AddMember(ndDpMinTempSwitch, pstMeasureParam->DisplayMinTemp, &objChannel);
                rep.AddMember(ndDpAverageTempSwitch, pstMeasureParam->DisplayAverageTemp, &objChannel);
                rep.AddMember(ndDpPos, pstMeasureParam->DisplayPos, &objChannel);
                rep.AddMember(ndSpotMeasurementswitch, pstMeasureParam->SpotMeasurementSwitch, &objChannel);
                rep.AddMember(ndTempUnit, pstMeasureParam->TempUnit, &objChannel);
                rep.AddMember(ndEmissivity, (double)pstMeasureParam->Emissivity / 100, &objChannel);
                rep.AddMember(ndDistanceUnit, pstMeasureParam->DistanceUnit, &objChannel);

                const BaseDistanceData_S &stBaseDisData = ThermalManage::Instance()->GetBaseDistanceData((Thermal::DistanceUnit_E)pstMeasureParam->DistanceUnit);
                ApiRangeNode<double> ndDistance("target_distance", stBaseDisData.fMinMeasureDis, stBaseDisData.fMaxMeasureDis);
                rep.AddMember(ndDistance, (double)pstMeasureParam->Distance / 100, &objChannel);

                const BaseTempData_S &stBaseTempData = ThermalManage::Instance()->GetBaseTempData((Thermal::TempUnit_E)pstMeasureParam->TempUnit, (Thermal::GainMode_E)pstMeasureParam->GainMode);
                ApiRangeNode<double> ndReflectiveTempDate("reflective_temp", stBaseTempData.fMinReflectionTemp, stBaseTempData.fMaxReflectionTemp);
                rep.AddMember(ndReflectiveTempDate, (double)pstMeasureParam->ReflectiveTemp / 100, &objChannel);
            }
            else
            {
                if (pstFuncSwitch->RecToFileEnable)
                {
                    rep.AddMember(ndRecordDelayTime, pstMeasureParam->RecordDelayTime, &objChannel);

                    hl::json::Value jvChnArray(hl::json::kArrayType);
                    for (int j = 0; j < MAX_CHN_NUM; j++)
                    {
                        if (CHK_BIT(&pstMeasureParam->RecordSwitch, j))
                            rep.AddMember(ndRecordChannelItem, j, &jvChnArray);
                    }
                    rep.AddMember(ndRecordChannel, ndRecordChannelItem, jvChnArray, &objChannel);
                }

                if (pstFuncSwitch->u8IOAlarmOutNum)
                {
                    hl::json::Value AlarmOutManage(hl::json::kArrayType);

                    for (int i = 0; i < MAX_CHN_NUM; i++)
                    {
                        if (CHK_BIT(&pstMeasureParam->AlarmOutLinkChn, i))
                        {
                            rep.AddMember(ndAlarmChnItem, i, &AlarmOutManage);
                        }
                    }

                    rep.AddMember(ndAlarmOutManage, AlarmOutManage, &objChannel);
                    rep.AddMember(ndAlarmOutTime, pstMeasureParam->AlarmOutTime, &objChannel);
                }

                if (pstFuncSwitch->EmailEnable)
                {
                    rep.AddMember(ndSendEmailSwitch, pstMeasureParam->EmailLink, &objChannel);
                }

                if (pstFuncSwitch->FtpEnable)
                {
                    hl::json::Value jvChnArray(hl::json::kArrayType);
                    for (int j = 0; j < MAX_CHN_NUM; j++)
                    {
                        if (CHK_BIT(&pstMeasureParam->FtpUploadSwitch, j))
                            rep.AddMember(ndFtpPicUploadChannelItem, j, &jvChnArray);
                    }
                    rep.AddMember(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, jvChnArray, &objChannel);

#ifdef _SUPPORT_VIDEO_UPLOAD_
                    hl::json::Value jvChnArray1(hl::json::kArrayType);
                    for (int j = 0; j < MAX_CHN_NUM; j++)
                    {
                        if (CHK_BIT(&pstMeasureParam->FtpVdUploadSwitch, j))
                            rep.AddMember(ndFtpVdUploadChannelItem, j, &jvChnArray1);
                    }
                    rep.AddMember(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, jvChnArray1, &objChannel);
#endif
                }

                if (pstFuncSwitch->DropBoxEnable)
                {
                    hl::json::Value jvChnArray(hl::json::kArrayType);
                    for (int j = 0; j < MAX_CHN_NUM; j++)
                    {
                        if (CHK_BIT(&pstMeasureParam->CloudSwitch, j))
                            rep.AddMember(ndCloudPicUploadChannelItem, j, &jvChnArray);
                    }
                    rep.AddMember(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, jvChnArray, &objChannel);
#ifdef _SUPPORT_VIDEO_UPLOAD_
                    if (pstFuncSwitch->RecToFileEnable)
                    {
                        hl::json::Value jvChnArray1(hl::json::kArrayType);
                        for (int j = 0; j < MAX_CHN_NUM; j++)
                        {
                            if (CHK_BIT(&pstMeasureParam->CloudVdSwitch, j))
                                rep.AddMember(ndCloudVdUploadChannelItem, j, &jvChnArray1);
                        }
                        rep.AddMember(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, jvChnArray1, &objChannel);
                    }
#endif
                }

                
                if ((pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag) &&
                    (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pstCameraParam->ImageSetting != 0))
                {
                    rep.AddMember(ndFloodlightLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[s32ThermalChn].FloodLightLinkSwitch, DETERRENCE_MEASURE), &objChannel);
                }

                if (pstFuncSwitch->AudioAlarmFlag)
                {
                    rep.AddMember(ndSirenLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[s32ThermalChn].SirenLinkSwitch, DETERRENCE_MEASURE), &objChannel);
                }

                if (pstFuncSwitch->RedBlueLightEnable )
                {
                    rep.AddMember(ndEnforcerLightLinkage, CHK_BIT_UNINT(&pstDeterrenceParam[s32ThermalChn].WarningLightLinkSwitch, DETERRENCE_MEASURE), &objChannel);
                }

#ifdef _SUPPORT_EVENTPUSH_
                const IpcSysJsonPara::EventMotionParam_t *pstEventParam = NULL;
                GetStructPtrM(pstEventParam, IpcSysJsonPara::EventMotionParam_t, IpcSysJsonPara::TYPE_ALARM_EVENT);
                rep.AddMember(ndHttpListening, pstEventParam[s32ThermalChn].LinkagePushSwitch[20], &objChannel);
#endif

                hl::json::Value arrMode(hl::json::kArrayType);
                for (int n = 0; n != ndType.GetUseCount(); n++)
                {
                    int as32Type;
                    hl::json::Value objMode(hl::json::kObjectType);
                    if (ndType.GetSrcValueByIndex(n, as32Type))
                    {
                        unsigned char u8Schedule[8][48]{};
                        pIpcJParmManage().GetScheduleParameter(as32Type, u8Schedule, s32ThermalChn);

                        hl::json::Value arrDay(hl::json::kArrayType);
                        for (int i = 0; i != 7; i++)
                        {
                            hl::json::Value objDay(hl::json::kObjectType);
                            rep.AddMember(ndDay, i, &objDay);
                            hl::json::Value arrTimeData(hl::json::kArrayType);
                            for (int j = 0; j < 48; j++)
                            {
                                rep.AddMember(ndTimeItem, u8Schedule[i][j], &arrTimeData);
                            }

                            rep.AddMember(ndTime, arrTimeData, &objDay);
                            rep.AddMember(ndWeekItem, objDay, &arrDay);
                        }

                        rep.AddMember(ndType, as32Type, &objMode);
                        rep.AddMember(ndWeek, arrDay, &objMode);
                        rep.AddMember(ndCategoryItem, objMode, &arrMode);
                    }
                }

                rep.AddMember(ndCategory, arrMode, &objChannel);
            }

            rep.AddMember(vcNdChannel[s32ThermalChn], objChannel, pChannelInfo);
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::MeasureParam_t stMeasureParam, stMeasureParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MEASURE, stMeasureParam);
            rs_memcpy_s(&stMeasureParamBp, sizeof(stMeasureParamBp), &stMeasureParam, sizeof(stMeasureParam));

            IpcSysJsonPara::DeterrenceParam_t stDeterrenceParam[MAX_CHN_NUM], stDeterrenceParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_DETERRENCEPARAM, stDeterrenceParam);
            rs_memcpy_s(stDeterrenceParamBp, sizeof(stDeterrenceParamBp), stDeterrenceParam, sizeof(stDeterrenceParam));

#ifdef _SUPPORT_EVENTPUSH_
            IpcSysJsonPara::EventMotionParam_t stEventParam[MAX_CHN_NUM], stEventParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_EVENT, stEventParam);
            rs_memcpy_s(stEventParamBp, sizeof(stEventParamBp), stEventParam, sizeof(stEventParam));
#endif

            unsigned int u32ChnParamBit = 0;
            bool bFind = false;

            const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
            if (bFind && objChannelInfo.IsObject())
            {
                const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[s32ThermalChn], bFind, &objChannelInfo);
                if (bFind && objChannel.IsObject())
                {
                    SET_BIT_UNINT(&u32ChnParamBit, s32ThermalChn);

                    if (isChannelPage)
                    {
                        if (rep.FindMember(ndmstswitch, nValue, &objChannel) && !MainThread::Instance()->CheckThermalFuncSchedule())
                        {
                            stMeasureParam.ChnSwitch = nValue;
                        }

                        if (rep.FindMember(ndColorBarSwitch, nValue, &objChannel))
                        {
                            stMeasureParam.ColorBarSwitch = nValue;
                        }

                        if (rep.FindMember(ndDpTempOnOpticalChnSwitch, nValue, &objChannel))
                        {
                            if (nValue)
                            {
                                SET_BIT(&stMeasureParam.DisplayTempOnPlace, 0);
                            }
                            else
                            {
                                CLR_BIT(&stMeasureParam.DisplayTempOnPlace, 0);
                            }
                        }

                        if (rep.FindMember(ndDpTempOnStreamSwitch, nValue, &objChannel))
                        {
                            if (nValue)
                            {
                                SET_BIT(&stMeasureParam.DisplayTempOnPlace, 1);
                            }
                            else
                            {
                                CLR_BIT(&stMeasureParam.DisplayTempOnPlace, 1);
                            }
                        }

                        if (rep.FindMember(ndDpMaxTempSwitch, nValue, &objChannel))
                        {
                            stMeasureParam.DisplayMaxTemp = nValue;
                        }

                        if (rep.FindMember(ndDpMinTempSwitch, nValue, &objChannel))
                        {
                            stMeasureParam.DisplayMinTemp = nValue;
                        }

                        if (rep.FindMember(ndDpAverageTempSwitch, nValue, &objChannel))
                        {
                            stMeasureParam.DisplayAverageTemp = nValue;
                        }

                        if (rep.FindMember(ndDpPos, nValue, &objChannel))
                        {
                            stMeasureParam.DisplayPos = nValue;
                        }

                        if (rep.FindMember(ndSpotMeasurementswitch, nValue, &objChannel))
                        {
                            stMeasureParam.SpotMeasurementSwitch = nValue;
                        }

                        if (rep.FindMember(ndTempUnit, nValue, &objChannel))
                        {
                            stMeasureParam.TempUnit = nValue;

                            
                            if (stMeasureParam.TempUnit != stMeasureParamBp.TempUnit)
                            {
                                for (int s32IdNum = 0; s32IdNum < MAX_MEASUREMENT_RULE_NUM; s32IdNum++)
                                {
                                    dValue = ThermalManage::ConvertTempUnit((float)stMeasureParam.RuleInfo[s32IdNum].ReflectiveTemp / 100,
                                                                            (Thermal::TempUnit_E)stMeasureParamBp.TempUnit,
                                                                            (Thermal::TempUnit_E)stMeasureParam.TempUnit);
                                    stMeasureParam.RuleInfo[s32IdNum].ReflectiveTemp = round(dValue * 100);

                                    dValue = ThermalManage::ConvertTempUnit((float)stMeasureParam.RuleInfo[s32IdNum].AlarmTemp / 100,
                                                                            (Thermal::TempUnit_E)stMeasureParamBp.TempUnit,
                                                                            (Thermal::TempUnit_E)stMeasureParam.TempUnit);
                                    stMeasureParam.RuleInfo[s32IdNum].AlarmTemp = round(dValue * 100);
                                }
                            }
                        }

                        if (rep.FindMember(ndEmissivity, dValue, &objChannel))
                        {
                            stMeasureParam.Emissivity = round(dValue * 100);
                        }

                        if (rep.FindMember(ndDistanceUnit, nValue, &objChannel))
                        {
                            stMeasureParam.DistanceUnit = nValue;

                            
                            if (stMeasureParam.DistanceUnit != stMeasureParamBp.DistanceUnit)
                            {
                                for (int s32IdNum = 0; s32IdNum < MAX_MEASUREMENT_RULE_NUM; s32IdNum++)
                                {
                                    dValue = ThermalManage::ConvertDistanceUnit((float)stMeasureParam.RuleInfo[s32IdNum].Distance / 100,
                                                                                (Thermal::DistanceUnit_E)stMeasureParamBp.DistanceUnit,
                                                                                (Thermal::DistanceUnit_E)stMeasureParam.DistanceUnit);
                                    stMeasureParam.RuleInfo[s32IdNum].Distance = round(dValue * 100);
                                }
                            }
                        }

                        const BaseDistanceData_S &stBaseDisData = ThermalManage::Instance()->GetBaseDistanceData((Thermal::DistanceUnit_E)stMeasureParam.DistanceUnit);
                        ApiRangeNode<double> ndDistance("target_distance", stBaseDisData.fMinMeasureDis, stBaseDisData.fMaxMeasureDis);
                        if (rep.FindMember(ndDistance, dValue, &objChannel))
                        {
                            stMeasureParam.Distance = round(dValue * 100);
                        }

                        const BaseTempData_S &stBaseTempData = ThermalManage::Instance()->GetBaseTempData((Thermal::TempUnit_E)stMeasureParam.TempUnit, (Thermal::GainMode_E)stMeasureParam.GainMode);
                        ApiRangeNode<double> ndReflectiveTempDate("reflective_temp", stBaseTempData.fMinReflectionTemp, stBaseTempData.fMaxReflectionTemp);
                        if (rep.FindMember(ndReflectiveTempDate, dValue, &objChannel))
                        {
                            stMeasureParam.ReflectiveTemp = round(dValue * 100);
                        }
                    }
                    else
                    {
                        if (pstFuncSwitch->RecToFileEnable)
                        {
                            if (rep.FindMember(ndRecordDelayTime, nValue, &objChannel))
                            {
                                stMeasureParam.RecordDelayTime = nValue;
                            }

                            std::list<int> lstRecordChannel;
                            if (rep.FindMember(ndRecordChannel, ndRecordChannelItem, lstRecordChannel, &objChannel))
                            {
                                stMeasureParam.RecordSwitch = 0;
                                for (BOOST_AUTO(ptr, lstRecordChannel.begin()); ptr != lstRecordChannel.end(); ptr++)
                                {
                                    SET_BIT(&stMeasureParam.RecordSwitch, *ptr);
                                }
                            }
                        }

                        if (pstFuncSwitch->u8IOAlarmOutNum)
                        {
                            if (rep.FindMember(ndAlarmOutTime, nValue, &objChannel))
                            {
                                stMeasureParam.AlarmOutTime = nValue;
                            }

                            list<int> lstAlarmOutManage;
                            if (rep.FindMember(ndAlarmOutManage, ndAlarmChnItem, lstAlarmOutManage, &objChannel))
                            {
                                stMeasureParam.AlarmOutLinkChn = 0;
                                for (BOOST_AUTO(ptr, lstAlarmOutManage.begin()); ptr != lstAlarmOutManage.end(); ptr++)
                                {
                                    SET_BIT(&stMeasureParam.AlarmOutLinkChn, *ptr);
                                }
                            }
                        }

                        if (pstFuncSwitch->EmailEnable && rep.FindMember(ndSendEmailSwitch, nValue, &objChannel))
                        {
                            stMeasureParam.EmailLink = nValue;
                        }

                        if (pstFuncSwitch->FtpEnable)
                        {
                            std::list<int> lstFtpUploadChannel;
                            if (rep.FindMember(ndFtpPicUploadChannel, ndFtpPicUploadChannelItem, lstFtpUploadChannel, &objChannel))
                            {
                                stMeasureParam.FtpUploadSwitch = 0;
                                for (BOOST_AUTO(ptr, lstFtpUploadChannel.begin()); ptr != lstFtpUploadChannel.end(); ptr++)
                                {
                                    SET_BIT(&stMeasureParam.FtpUploadSwitch, *ptr);
                                }
                            }
                        }

#ifdef _SUPPORT_VIDEO_UPLOAD_
                        if (pstFuncSwitch->FtpEnable)
                        {
                            std::list<int> lstFtpVdUploadChannel;
                            if (rep.FindMember(ndFtpVdUploadChannel, ndFtpVdUploadChannelItem, lstFtpVdUploadChannel, &objChannel))
                            {
                                stMeasureParam.FtpVdUploadSwitch = 0;
                                for (BOOST_AUTO(ptr, lstFtpVdUploadChannel.begin()); ptr != lstFtpVdUploadChannel.end(); ptr++)
                                {
                                    SET_BIT(&stMeasureParam.FtpVdUploadSwitch, *ptr);
                                }
                            }
                        }

                        if (pstFuncSwitch->RecToFileEnable && pstFuncSwitch->DropBoxEnable)
                        {
                            std::list<int> lstCloudVdChannel;
                            if (rep.FindMember(ndCloudVdUploadChannel, ndCloudVdUploadChannelItem, lstCloudVdChannel, &objChannel))
                            {
                                stMeasureParam.CloudVdSwitch = 0;
                                for (BOOST_AUTO(ptr, lstCloudVdChannel.begin()); ptr != lstCloudVdChannel.end(); ptr++)
                                {
                                    SET_BIT(&stMeasureParam.CloudVdSwitch, *ptr);
                                }
                            }
                        }
#endif

                        if (pstFuncSwitch->DropBoxEnable)
                        {
                            std::list<int> lstCloudPicChannel;
                            if (rep.FindMember(ndCloudPicUploadChannel, ndCloudPicUploadChannelItem, lstCloudPicChannel, &objChannel))
                            {
                                stMeasureParam.CloudSwitch = 0;
                                for (BOOST_AUTO(ptr, lstCloudPicChannel.begin()); ptr != lstCloudPicChannel.end(); ptr++)
                                {
                                    SET_BIT(&stMeasureParam.CloudSwitch, *ptr);
                                }
                            }
                        }

                        if ((pstFuncSwitch->FloodLightFlag || pstFuncSwitch->SMDFloodLightFlag) &&
                            (pstFuncSwitch->SupportFullColorMode == RS_FALSE || pstCameraParam->ImageSetting != 0) &&
                            rep.FindMember(ndFloodlightLinkage, nValue, &objChannel))
                        {
                            if (nValue)
                            {
                                SET_BIT_UNINT(&stDeterrenceParam[s32ThermalChn].FloodLightLinkSwitch, DETERRENCE_MEASURE);
                            }
                            else
                            {
                                CLR_BIT_UNINT(&stDeterrenceParam[s32ThermalChn].FloodLightLinkSwitch, DETERRENCE_MEASURE);
                            }
                        }

                        if (pstFuncSwitch->RedBlueLightEnable &&
                            rep.FindMember(ndEnforcerLightLinkage, nValue, &objChannel))
                        {
                            if (nValue)
                            {
                                SET_BIT_UNINT(&stDeterrenceParam[s32ThermalChn].WarningLightLinkSwitch, DETERRENCE_MEASURE);
                            }
                            else
                            {
                                CLR_BIT_UNINT(&stDeterrenceParam[s32ThermalChn].WarningLightLinkSwitch, DETERRENCE_MEASURE);
                            }
                        }

                        if (pstFuncSwitch->AudioAlarmFlag && rep.FindMember(ndSirenLinkage, nValue, &objChannel))
                        {
                            if (nValue)
                            {
                                SET_BIT_UNINT(&stDeterrenceParam[s32ThermalChn].SirenLinkSwitch, DETERRENCE_MEASURE);
                            }
                            else
                            {
                                CLR_BIT_UNINT(&stDeterrenceParam[s32ThermalChn].SirenLinkSwitch, DETERRENCE_MEASURE);
                            }
                        }

#ifdef _SUPPORT_EVENTPUSH_
                        if (rep.FindMember(ndHttpListening, nValue, &objChannel))
                        {
                            stEventParam[s32ThermalChn].LinkagePushSwitch[20] = nValue;
                        }
#endif

                        const hl::json::Value &categoryArray = rep.FindMember(ndCategory, bFind, &objChannel);
                        if (bFind && categoryArray.IsArray())
                        {
                            for (unsigned int k = 0; k < categoryArray.Size(); k++)
                            {
                                int as32Type = 0;
                                const hl::json::Value &objCategory = categoryArray[k];
                                if (rep.FindMember(ndType, nValue, &objCategory))
                                {
                                    as32Type = nValue;
                                }

                                const hl::json::Value &weekArray = rep.FindMember(ndWeek, bFind, &objCategory);
                                if (bFind && weekArray.IsArray() && (weekArray.Size() == 7))
                                {
                                    unsigned char u8Schedule[8][48]{};

                                    for (unsigned int w = 0; w < weekArray.Size(); w++)
                                    {
                                        int as32DayIndex = 0;
                                        const hl::json::Value &objDay = weekArray[w];

                                        if (rep.FindMember(ndDay, nValue, &objDay))
                                        {
                                            as32DayIndex = nValue;
                                        }

                                        list<int> lstTime;
                                        int as32TimeIndex = 0;

                                        if (rep.FindMember(ndTime, ndTimeItem, lstTime, &objDay))
                                        {
                                            for (BOOST_AUTO(ptr, lstTime.begin()); ptr != lstTime.end(); ptr++)
                                            {
                                                u8Schedule[as32DayIndex][as32TimeIndex] = *ptr;
                                                ++as32TimeIndex;
                                            }
                                        }
                                    }

                                    pIpcJParmManage().SetScheduleParameter(as32Type, u8Schedule, s32ThermalChn);
                                }
                            }
                        }
                    }
                }
            }

            if (rep.HasInValidMember())
            {
                return rep.SetRespond(0, "The request data error!");
            }

            if (memcmp(stDeterrenceParam, stDeterrenceParamBp, sizeof(stDeterrenceParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_DETERRENCEPARAM, stDeterrenceParam, u32ChnParamBit, true);
            }

            if (memcmp(&stMeasureParam, &stMeasureParamBp, sizeof(stMeasureParam)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MEASURE, stMeasureParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MEASURE, &stMeasureParamBp, &stMeasureParam);
            }

#ifdef _SUPPORT_EVENTPUSH_
            if (memcmp(stEventParam, stEventParamBp, sizeof(stEventParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_EVENT, stEventParam, u32ChnParamBit, false);

                if (stMeasureParamBp.ChnSwitch != stMeasureParam.ChnSwitch)
                {
                    AlarmeventPush::Instance()->statusChangeFlag = true;
                }
            }
#endif

             
            if (u32ChnParamBit)
            {
                if ((pstFuncSwitch->FloodLightFlag) ||
                    (pstFuncSwitch->RedBlueLightEnable) ||
                    (pstFuncSwitch->AudioAlarmFlag))
                {
                    LightSiren_Manager::Instance()->update_deterrence_status(LightSiren_Manager::LSM_MEASURE_E);
                }
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeMeasurementConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_MEASURE);
    }

    void action_getMeasurementConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_MEASURE);
    }

    void action_setMeasurementConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_MEASURE);
    }

    void action_MeasurementRulesConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip, 0, 0, ((type == ACTION_SET) ? true : false));

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        int nValue = 0;
        int s32ThermalChn = MAX_OPTICAL_CHN_NUM;
        bool bFind = false;
        string Transfer = "";
        bool bValue = false;
        double dValue = 0.00;
        const IpcSysJsonPara::FuncSwitch_t *pstFuncSwitch = pIpcJParmManage().getFuncSwitch();
        const IpcSysJsonPara::CameraParam_t *pstCameraParam = NULL;
        GetStructPtrM(pstCameraParam, IpcSysJsonPara::CameraParam_t, IpcSysJsonPara::TYPE_SYSTEM_CAMERA);

        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);
        ApiRangeNode<int> ndMaxChannel("channel_max", MAX_OPTICAL_CHN_NUM, MAX_CHN_NUM);
        ApiFixedNode<string, 2> ndStatus("status", list_of("Offline")("Online"), false, 0);

        /* Setup */
        ApiArrayNode ndIdInfo("id_info", 0, MAX_MEASUREMENT_RULE_NUM);
        ApiObjectNode ndIdInfoItem("");
        ApiRangeNode<int> ndMaxid("id_max", 0, MAX_MEASUREMENT_RULE_NUM);

        ApiNode<bool> ndIdSwitch("id_switch");
        ApiRangeNode<int> ndIdNum("Id", 0, MAX_MEASUREMENT_RULE_NUM);
        ApiRangeNode<string> ndRuleName("rule_name", 0, 127);
        ApiFixedNode<string, 4> ndRulesType("rule_type", list_of("Point")("Line")("Rect"), list_of(0)(1)(2));
        ApiRangeNode<double> ndEmissivity("emissivity", 0.01, 1);

        ApiObjectNode ndpointInfo("rule_point");
        ApiObjectNode ndlineInfo("rule_line");
        ApiObjectNode ndrectInfo("rule_rect");
        ApiRangeNode<int> ndPosX("x", -1, 704);
        ApiRangeNode<int> ndPosY("y", -1, 576);

        ApiRangeNode<int> ndLeft("left", 0, 704);
        ApiRangeNode<int> ndTop("top", 0, 576);
        ApiRangeNode<int> ndWidth("width", 0, 704);
        ApiRangeNode<int> ndHeight("height", 0, 576);

        ApiObjectNode ndPos("rule_info");
        ApiObjectNode ndPosItem("");
        ApiRangeNode<int> ndPosX1("x1", 0, 704);
        ApiRangeNode<int> ndPosX2("x2", 0, 704);
        ApiRangeNode<int> ndPosX3("x3", 0, 704);
        ApiRangeNode<int> ndPosX4("x4", 0, 704);
        ApiRangeNode<int> ndPosX5("x5", 0, 704);
        ApiRangeNode<int> ndPosX6("x6", 0, 704);
        ApiRangeNode<int> ndPosX7("x7", 0, 704);
        ApiRangeNode<int> ndPosX8("x8", 0, 704);
        ApiRangeNode<int> ndPosY1("y1", 0, 576);
        ApiRangeNode<int> ndPosY2("y2", 0, 576);
        ApiRangeNode<int> ndPosY3("y3", 0, 576);
        ApiRangeNode<int> ndPosY4("y4", 0, 576);
        ApiRangeNode<int> ndPosY5("y5", 0, 576);
        ApiRangeNode<int> ndPosY6("y6", 0, 576);
        ApiRangeNode<int> ndPosY7("y7", 0, 576);
        ApiRangeNode<int> ndPosY8("y8", 0, 576);

        const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
        GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);
        const BaseTempData_S &stBaseTempData = ThermalManage::Instance()->GetBaseTempData((Thermal::TempUnit_E)pstMeasureParam->TempUnit, (Thermal::GainMode_E)pstMeasureParam->GainMode);
        ApiRangeNode<double> ndReflectiveTempDate("reflective_temp", stBaseTempData.fMinReflectionTemp, stBaseTempData.fMaxReflectionTemp);

        const BaseDistanceData_S &stBaseDisData = ThermalManage::Instance()->GetBaseDistanceData((Thermal::DistanceUnit_E)pstMeasureParam->DistanceUnit);
        ApiRangeNode<double> ndDistance("target_distance", stBaseDisData.fMinMeasureDis, stBaseDisData.fMaxMeasureDis);

        ApiObjectNode ndAlarmRules("alarm_rules");
        ApiFixedNode<string, 2> ndAlarmRulesPoint("Point", list_of("Above Average Temp")("Below Average Temp"), list_of(4)(5));
        ApiFixedNode<string, 8> ndAlarmRulesLine("Line", list_of("Above Max Temp")("Below Max Temp")("Above Min Temp")("Below Min Temp")("Above Average Temp")("Below Average Temp")("Above Temp Diff")("Below Temp Diff"),
                                                 false, 0);
        ApiFixedNode<string, 8> ndAlarmRulesRect("Rect", list_of("Above Max Temp")("Below Max Temp")("Above Min Temp")("Below Min Temp")("Above Average Temp")("Below Average Temp")("Above Temp Diff")("Below Temp Diff"),
                                                 false, 0);
        ApiFixedNode<string, 8> ndAlarmRulesData("alarm_rules", list_of("Above Max Temp")("Below Max Temp")("Above Min Temp")("Below Min Temp")("Above Average Temp")("Below Average Temp")("Above Temp Diff")("Below Temp Diff"),
                                                 false, 0);

        ApiRangeNode<int> ndDurationTime("duration_time", 0, 200);
        ApiRangeNode<double> ndToleranceTemp("tolerance_temp", 0, 5);

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, MAX_THERMAL_CHN_NUM);
            hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
            if (!bFind)
            {
                hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);
                if (retValue != rep.GetData())
                {
                    pChannelInfo = &retValue;
                }
            }

            hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[s32ThermalChn], pChannelInfo);
            rep.AddItemsMemberRange(ndStatus, &channelItem, "Only offline channel has this variable.", "", AutoReply::MODE_R);

            hl::json::Value &idinfo = rep.AddItemsMemberRange(ndIdInfo, &channelItem);
            hl::json::Value &idItem = rep.AddItemsMemberRange(ndIdInfoItem, &idinfo);
            ndIdSwitch.SetDefaultValue(false);
            rep.AddMemberRange(ndIdSwitch, &idItem, "", "", AutoReply::MODE_R, true, true);
            rep.AddMemberRange(ndIdNum, &idItem, "", "", AutoReply::MODE_R, true, true);
            Transfer = "1";
            ndRuleName.SetDefaultValue(Transfer);
            rep.AddMemberRange(ndRuleName, &idItem, "", "", AutoReply::MODE_R, true, true);
            ndEmissivity.SetDefaultValue(0.98);
            rep.AddMemberRange(ndEmissivity, &idItem, "", "", AutoReply::MODE_R, true, true);
            ndDistance.SetDefaultValue(stBaseDisData.fDefMeasureDis);
            rep.AddMemberRange(ndDistance, &idItem, "", "", AutoReply::MODE_R, true, true);
            ndReflectiveTempDate.SetDefaultValue(stBaseTempData.fDefReflectionTemp);
            rep.AddMemberRange(ndReflectiveTempDate, &idItem, "", "", AutoReply::MODE_R, true, true);

            ApiObjectNode ndAlarmTempDate("alarm_temp");
            const RS_S8 *s8AlarmRulesType[] = {"Above Max Temp", "Below Max Temp", "Above Min Temp", "Below Min Temp",
                                               "Above Average Temp", "Below Average Temp", "Above Temp Diff", "Below Temp Diff"};
            hl::json::Value &AlarmTempInfo = rep.AddMemberRange(ndAlarmTempDate, &idItem);

            for (RS_S32 j = 0; j < 8; j++)
            {
                double dMinRangeAlarmTempDate = stBaseTempData.fMinMeasureAlarmTemp,
                       dMaxRangeAlarmTempDate = stBaseTempData.fMaxMeasureAlarmTemp;

                if (j == 6 || j == 7)
                {
                    dMinRangeAlarmTempDate = 0;
                    dMaxRangeAlarmTempDate = stBaseTempData.fMaxMeasureAlarmTemp - stBaseTempData.fMinMeasureAlarmTemp;
                }

                ApiRangeNode<double> ndTempRulesUnit(s8AlarmRulesType[j], dMinRangeAlarmTempDate, dMaxRangeAlarmTempDate);
                ndTempRulesUnit.SetDefaultValue(stBaseTempData.fDefMeasureAlarmTemp);
                rep.AddItemsMemberRange(ndTempRulesUnit, &AlarmTempInfo, "", "", AutoReply::MODE_R, true, true);
            }

            hl::json::Value &AlarmRulesTypeInfo = rep.AddMemberRange(ndAlarmRules, &idItem);
            rep.AddItemsMemberRange(ndAlarmRulesPoint, &AlarmRulesTypeInfo);
            rep.AddItemsMemberRange(ndAlarmRulesLine, &AlarmRulesTypeInfo);
            rep.AddItemsMemberRange(ndAlarmRulesRect, &AlarmRulesTypeInfo);

            ndDurationTime.SetDefaultValue(3);
            rep.AddMemberRange(ndDurationTime, &idItem, "", "", AutoReply::MODE_R, true, true);
            ndToleranceTemp.SetDefaultValue(3);
            rep.AddMemberRange(ndToleranceTemp, &idItem, "", "", AutoReply::MODE_R, true, true);

            hl::json::Value &posinfo = rep.AddMemberRange(ndPos, &idItem);
            Transfer.clear();
            Transfer = "Point";
            ndRulesType.SetDefaultValue(Transfer);
            rep.AddItemsMemberRange(ndRulesType, &posinfo, "", "", AutoReply::MODE_R, true, true);

            hl::json::Value &pointInfo = rep.AddItemsMemberRange(ndpointInfo, &posinfo);
            ndPosX.SetDefaultValue(-1);
            rep.AddItemsMemberRange(ndPosX, &pointInfo, "", "", AutoReply::MODE_R, true, true);
            ndPosY.SetDefaultValue(-1);
            rep.AddItemsMemberRange(ndPosY, &pointInfo, "", "", AutoReply::MODE_R, true, true);

            hl::json::Value &lineInfo = rep.AddItemsMemberRange(ndlineInfo, &posinfo);
            ndPosX1.SetDefaultValue(0);
            rep.AddItemsMemberRange(ndPosX1, &lineInfo, "", "", AutoReply::MODE_R, true, true);
            ndPosY1.SetDefaultValue(0);
            rep.AddItemsMemberRange(ndPosY1, &lineInfo, "", "", AutoReply::MODE_R, true, true);
            ndPosX2.SetDefaultValue(0);
            rep.AddItemsMemberRange(ndPosX2, &lineInfo, "", "", AutoReply::MODE_R, true, true);
            ndPosY2.SetDefaultValue(0);
            rep.AddItemsMemberRange(ndPosY2, &lineInfo, "", "", AutoReply::MODE_R, true, true);

            hl::json::Value &rectInfo = rep.AddItemsMemberRange(ndrectInfo, &posinfo);
            ndLeft.SetDefaultValue(0);
            rep.AddItemsMemberRange(ndLeft, &rectInfo, "", "", AutoReply::MODE_R, true, true);
            ndTop.SetDefaultValue(0);
            rep.AddItemsMemberRange(ndTop, &rectInfo, "", "", AutoReply::MODE_R, true, true);
            ndWidth.SetDefaultValue(0);
            rep.AddItemsMemberRange(ndWidth, &rectInfo, "", "", AutoReply::MODE_R, true, true);
            ndHeight.SetDefaultValue(0);
            rep.AddItemsMemberRange(ndHeight, &rectInfo, "", "", AutoReply::MODE_R, true, true);
        }
        else if (type == ACTION_GET)
        {
            hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
            if (!bFind)
            {
                hl::json::Value objChannelInfo(hl::json::kObjectType);
                hl::json::Value &retValue = rep.AddMember(ndChannelInfo, objChannelInfo);
                if (retValue != rep.GetData())
                {
                    pChannelInfo = &retValue;
                }
            }

            hl::json::Value objChannel(hl::json::kObjectType);
            rep.AddMember(ndStatus, 1, &objChannel);
            hl::json::Value idposinfo(hl::json::kArrayType);

            for (int s32IdNum = 0; s32IdNum < MAX_MEASUREMENT_RULE_NUM; s32IdNum++)
            {
                if (pstMeasureParam->RuleInfo[s32IdNum].RuleSwitch == 0xff)
                {
                    continue;
                }

                hl::json::Value objid(hl::json::kObjectType);
                rep.AddMember(ndIdSwitch, pstMeasureParam->RuleInfo[s32IdNum].RuleSwitch, &objid);

                rep.AddMember(ndIdNum, s32IdNum + 1, &objid);
                Transfer.clear();
                Transfer = pstMeasureParam->RuleInfo[s32IdNum].RuleName;
                rep.AddMember(ndRuleName, Transfer, &objid);
                rep.AddMember(ndEmissivity, (double)pstMeasureParam->RuleInfo[s32IdNum].Emissivity / 100, &objid);
                rep.AddMember(ndDistance, (double)pstMeasureParam->RuleInfo[s32IdNum].Distance / 100, &objid);
                rep.AddMember(ndReflectiveTempDate, (double)pstMeasureParam->RuleInfo[s32IdNum].ReflectiveTemp / 100, &objid);

                double dMinRangeAlarmTempDate = stBaseTempData.fMinMeasureAlarmTemp,
                       dMaxRangeAlarmTempDate = stBaseTempData.fMaxMeasureAlarmTemp;

                if (pstMeasureParam->RuleInfo[s32IdNum].AlarmRule == 6 ||
                    pstMeasureParam->RuleInfo[s32IdNum].AlarmRule == 7)
                {
                    dMinRangeAlarmTempDate = 0;
                    dMaxRangeAlarmTempDate = stBaseTempData.fMaxMeasureAlarmTemp - stBaseTempData.fMinMeasureAlarmTemp;
                }

                ApiRangeNode<double> ndAlarmTempDate("alarm_temp", dMinRangeAlarmTempDate, dMaxRangeAlarmTempDate);
                rep.AddMember(ndAlarmTempDate, (double)pstMeasureParam->RuleInfo[s32IdNum].AlarmTemp / 100, &objid);
                rep.AddMember(ndAlarmRulesData, pstMeasureParam->RuleInfo[s32IdNum].AlarmRule, &objid);
                rep.AddMember(ndDurationTime, pstMeasureParam->RuleInfo[s32IdNum].DurationTime, &objid);
                rep.AddMember(ndToleranceTemp, (double)pstMeasureParam->RuleInfo[s32IdNum].ToleranceTemp / 100, &objid);

                hl::json::Value ruleItem(hl::json::kObjectType);
                switch (pstMeasureParam->RuleInfo[s32IdNum].RuleType)
                {
                case 0: 
                {
                    Rect_t stRectSrc{pstMeasureParam->RuleInfo[s32IdNum].RulePos[0].x,
                                     pstMeasureParam->RuleInfo[s32IdNum].RulePos[0].y, 0, 0};
                    Rect_t stRectDest{};

                    if ((stRectSrc.X == -1) || (stRectSrc.Y == -1))
                    {
                        stRectDest.X = -1;
                        stRectDest.Y = -1;
                    }
                    else
                    {
                        ExchangleRect(s32ThermalChn, stRectSrc, stRectDest, RS_FALSE);
                    }

                    hl::json::Value rule_point(hl::json::kObjectType);
                    rep.AddMember(ndPosX, stRectDest.X, &rule_point);
                    rep.AddMember(ndPosY, stRectDest.Y, &rule_point);
                    rep.AddMember(ndpointInfo, rule_point, &ruleItem);
                    break;
                }
                case 1: 
                {
                    Rect_t stRectSrc1{pstMeasureParam->RuleInfo[s32IdNum].RulePos[0].x,
                                      pstMeasureParam->RuleInfo[s32IdNum].RulePos[0].y, 0, 0};
                    Rect_t stRectSrc2{pstMeasureParam->RuleInfo[s32IdNum].RulePos[1].x,
                                      pstMeasureParam->RuleInfo[s32IdNum].RulePos[1].y, 0, 0};
                    Rect_t stRectDest1{}, stRectDest2{};

                    if ((stRectSrc1.X != -1) && (stRectSrc1.Y != -1) && (stRectSrc2.X != -1) && (stRectSrc2.Y != -1))
                    {
                        ExchangleRect(s32ThermalChn, stRectSrc1, stRectDest1, RS_FALSE);
                        ExchangleRect(s32ThermalChn, stRectSrc2, stRectDest2, RS_FALSE);
                    }

                    hl::json::Value rule_line(hl::json::kObjectType);
                    rep.AddMember(ndPosX1, stRectDest1.X, &rule_line);
                    rep.AddMember(ndPosY1, stRectDest1.Y, &rule_line);
                    rep.AddMember(ndPosX2, stRectDest2.X, &rule_line);
                    rep.AddMember(ndPosY2, stRectDest2.Y, &rule_line);
                    rep.AddMember(ndlineInfo, rule_line, &ruleItem);
                    break;
                }
                case 2: 
                {
                    Rect_t stRectSrc{pstMeasureParam->RuleInfo[s32IdNum].RulePos[0].x,
                                     pstMeasureParam->RuleInfo[s32IdNum].RulePos[0].y,
                                     pstMeasureParam->RuleInfo[s32IdNum].RulePos[2].x - pstMeasureParam->RuleInfo[s32IdNum].RulePos[0].x,
                                     pstMeasureParam->RuleInfo[s32IdNum].RulePos[2].y - pstMeasureParam->RuleInfo[s32IdNum].RulePos[0].y};
                    Rect_t stRectDest{};

                    if ((stRectSrc.X != -1) && (stRectSrc.Y != -1) && (stRectSrc.Width > 0) && (stRectSrc.Height > 0))
                    {
                        ExchangleRect(s32ThermalChn, stRectSrc, stRectDest, RS_FALSE);
                    }

                    hl::json::Value rule_rect(hl::json::kObjectType);
                    rep.AddMember(ndLeft, stRectDest.X, &rule_rect);
                    rep.AddMember(ndTop, stRectDest.Y, &rule_rect);
                    rep.AddMember(ndWidth, stRectDest.Width, &rule_rect);
                    rep.AddMember(ndHeight, stRectDest.Height, &rule_rect);
                    rep.AddMember(ndrectInfo, rule_rect, &ruleItem);
                    break;
                }
                default:
                    break;
                }

                rep.AddMember(ndRulesType, pstMeasureParam->RuleInfo[s32IdNum].RuleType, &ruleItem);
                rep.AddMember(ndPos, ruleItem, &objid);
                rep.AddMember(ndIdInfoItem, objid, &idposinfo);
            }

            rep.AddMember(ndIdInfo, idposinfo, &objChannel);
            rep.AddMember(vcNdChannel[s32ThermalChn], objChannel, pChannelInfo);
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::MeasureParam_t stMeasureParam, stMeasureParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MEASURE, stMeasureParam);
            rs_memcpy_s(&stMeasureParamBp, sizeof(stMeasureParamBp), &stMeasureParam, sizeof(stMeasureParam));

            const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
            if (bFind && objChannelInfo.IsObject())
            {
                const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[s32ThermalChn], bFind, &objChannelInfo);
                if (bFind && objChannel.IsObject())
                {
                    const hl::json::Value &IdInfoArray = rep.FindMember(ndIdInfo, bFind, &objChannel);
                    if (bFind && IdInfoArray.IsArray())
                    {
                        for (unsigned int k = 0; k < IdInfoArray.Size(); k++)
                        {
                            int s32IdNum = 0;
                            const hl::json::Value &objid = IdInfoArray[k];
                            if (!rep.FindMember(ndIdNum, s32IdNum, &objid))
                            {
                                CDEBUG(DBG_COLOR_RED, "The request data error!");
                                return rep.SetRespond(0, "The request data error!");
                            }

                            s32IdNum -= 1; 

                            if (rep.FindMember(ndIdSwitch, nValue, &objid))
                            {
                                stMeasureParam.RuleInfo[s32IdNum].RuleSwitch = nValue;
                            }

                            Transfer.clear();
                            if (rep.FindMember(ndRuleName, Transfer, &objid))
                            {
                                rs_strcpy_s(stMeasureParam.RuleInfo[s32IdNum].RuleName, sizeof(stMeasureParam.RuleInfo[s32IdNum].RuleName), Transfer.c_str());
                            }

                            if (rep.FindMember(ndEmissivity, dValue, &objid))
                            {
                                stMeasureParam.RuleInfo[s32IdNum].Emissivity = round(dValue * 100);
                            }

                            if (rep.FindMember(ndDistance, dValue, &objid))
                            {
                                stMeasureParam.RuleInfo[s32IdNum].Distance = round(dValue * 100);
                            }

                            if (rep.FindMember(ndReflectiveTempDate, dValue, &objid))
                            {
                                stMeasureParam.RuleInfo[s32IdNum].ReflectiveTemp = round(dValue * 100);
                            }

                            if (rep.FindMember(ndAlarmRulesData, nValue, &objid))
                            {
                                stMeasureParam.RuleInfo[s32IdNum].AlarmRule = nValue;
                            }

                            double dMinRangeAlarmTempDate = stBaseTempData.fMinMeasureAlarmTemp,
                                   dMaxRangeAlarmTempDate = stBaseTempData.fMaxMeasureAlarmTemp;

                            if (stMeasureParam.RuleInfo[s32IdNum].AlarmRule == 6 ||
                                stMeasureParam.RuleInfo[s32IdNum].AlarmRule == 7)
                            {
                                dMinRangeAlarmTempDate = 0;
                                dMaxRangeAlarmTempDate = stBaseTempData.fMaxMeasureAlarmTemp - stBaseTempData.fMinMeasureAlarmTemp;
                            }

                            ApiRangeNode<double> ndAlarmTempDate("alarm_temp", dMinRangeAlarmTempDate, dMaxRangeAlarmTempDate);
                            if (rep.FindMember(ndAlarmTempDate, dValue, &objid))
                            {
                                stMeasureParam.RuleInfo[s32IdNum].AlarmTemp = round(dValue * 100);
                            }

                            if (rep.FindMember(ndDurationTime, nValue, &objid))
                            {
                                stMeasureParam.RuleInfo[s32IdNum].DurationTime = nValue;
                            }
                            if (rep.FindMember(ndToleranceTemp, dValue, &objid))
                            {
                                stMeasureParam.RuleInfo[s32IdNum].ToleranceTemp = round(dValue * 100);
                            }

                            const hl::json::Value &ruleInfo = rep.FindMember(ndPos, bFind, &objid);
                            if (rep.FindMember(ndRulesType, nValue, &ruleInfo))
                            {
                                stMeasureParam.RuleInfo[s32IdNum].RuleType = nValue;

                                
                                for (int i = 0; i < 8; i++)
                                {
                                    stMeasureParam.RuleInfo[s32IdNum].RulePos[i].x = -1;
                                    stMeasureParam.RuleInfo[s32IdNum].RulePos[i].y = -1;
                                }

                                switch (stMeasureParam.RuleInfo[s32IdNum].RuleType)
                                {
                                case 0: 
                                {
                                    const hl::json::Value &pointInfo = rep.FindMember(ndpointInfo, bFind, &ruleInfo);
                                    if (bFind)
                                    {
                                        Rect_t stRectSrc{};
                                        if (rep.FindMember(ndPosX, stRectSrc.X, &pointInfo) &&
                                            rep.FindMember(ndPosY, stRectSrc.Y, &pointInfo) &&
                                            (stRectSrc.X >= 0) && (stRectSrc.Y >= 0))
                                        {
                                            Rect_t stRectDest{};
                                            ExchangleRect(s32ThermalChn, stRectSrc, stRectDest, RS_FALSE, RS_TRUE);
                                            stMeasureParam.RuleInfo[s32IdNum].RulePos[0].x = stRectDest.X;
                                            stMeasureParam.RuleInfo[s32IdNum].RulePos[0].y = stRectDest.Y;
                                        }
                                    }
                                    break;
                                }
                                case 1: 
                                {
                                    const hl::json::Value &lineInfo = rep.FindMember(ndlineInfo, bFind, &ruleInfo);
                                    if (bFind)
                                    {
                                        Rect_t stRectSrc1{}, stRectSrc2{};
                                        if (rep.FindMember(ndPosX1, stRectSrc1.X, &lineInfo) &&
                                            rep.FindMember(ndPosY1, stRectSrc1.Y, &lineInfo) &&
                                            rep.FindMember(ndPosX2, stRectSrc2.X, &lineInfo) &&
                                            rep.FindMember(ndPosY2, stRectSrc2.Y, &lineInfo) &&
                                            memcmp(&stRectSrc1, &stRectSrc2, sizeof(Rect_t)))
                                        {
                                            Rect_t stRectDest1{}, stRectDest2{};
                                            ExchangleRect(s32ThermalChn, stRectSrc1, stRectDest1, RS_FALSE, RS_TRUE);
                                            ExchangleRect(s32ThermalChn, stRectSrc2, stRectDest2, RS_FALSE, RS_TRUE);
                                            stMeasureParam.RuleInfo[s32IdNum].RulePos[0].x = stRectDest1.X;
                                            stMeasureParam.RuleInfo[s32IdNum].RulePos[0].y = stRectDest1.Y;
                                            stMeasureParam.RuleInfo[s32IdNum].RulePos[1].x = stRectDest2.X;
                                            stMeasureParam.RuleInfo[s32IdNum].RulePos[1].y = stRectDest2.Y;
                                        }
                                    }
                                    break;
                                }
                                case 2: 
                                {
                                    const hl::json::Value &rectInfo = rep.FindMember(ndrectInfo, bFind, &ruleInfo);
                                    if (bFind)
                                    {
                                        Rect_t stRectSrc{};
                                        if (rep.FindMember(ndLeft, stRectSrc.X, &rectInfo) &&
                                            rep.FindMember(ndTop, stRectSrc.Y, &rectInfo) &&
                                            rep.FindMember(ndWidth, stRectSrc.Width, &rectInfo) &&
                                            rep.FindMember(ndHeight, stRectSrc.Height, &rectInfo) &&
                                            (stRectSrc.Width != 0) && (stRectSrc.Height != 0))
                                        {
                                            Rect_t stRectDest{};
                                            ExchangleRect(s32ThermalChn, stRectSrc, stRectDest, RS_FALSE, RS_TRUE);
                                            stMeasureParam.RuleInfo[s32IdNum].RulePos[0].x = stRectDest.X;
                                            stMeasureParam.RuleInfo[s32IdNum].RulePos[0].y = stRectDest.Y;
                                            stMeasureParam.RuleInfo[s32IdNum].RulePos[1].x = stRectDest.X + stRectDest.Width;
                                            stMeasureParam.RuleInfo[s32IdNum].RulePos[1].y = stRectDest.Y;
                                            stMeasureParam.RuleInfo[s32IdNum].RulePos[2].x = stRectDest.X + stRectDest.Width;
                                            stMeasureParam.RuleInfo[s32IdNum].RulePos[2].y = stRectDest.Y + stRectDest.Height;
                                            stMeasureParam.RuleInfo[s32IdNum].RulePos[3].x = stRectDest.X;
                                            stMeasureParam.RuleInfo[s32IdNum].RulePos[3].y = stRectDest.Y + stRectDest.Height;
                                        }
                                    }
                                    break;
                                }
                                default:
                                    break;
                                }
                            }
                        }
                    }
                }
            }

            if (rep.HasInValidMember())
            {
                return rep.SetRespond(0, "The request data error!");
            }

            if (memcmp(&stMeasureParam, &stMeasureParamBp, sizeof(stMeasureParam)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MEASURE, stMeasureParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MEASURE, &stMeasureParamBp, &stMeasureParam);
            }
        }
        else if (type == ACTION_ADD)
        {
            IpcSysJsonPara::MeasureParam_t stMeasureParam, stMeasureParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MEASURE, stMeasureParam);
            rs_memcpy_s(&stMeasureParamBp, sizeof(stMeasureParamBp), &stMeasureParam, sizeof(stMeasureParam));

            int s32RuleId = -1;
            for (int s32Index = 0; s32Index < MAX_MEASUREMENT_RULE_NUM; s32Index++)
            {
                if (stMeasureParam.RuleInfo[s32Index].RuleSwitch == 0xff)
                {
                    s32RuleId = s32Index;
                    break;
                }
            }

            if (s32RuleId < 0)
            {
                CDEBUG(DBG_COLOR_RED, "The request data error!");
                return rep.SetRespond(0, "The request data error!");
            }

            const BaseTempData_S &stBaseTempData = ThermalManage::Instance()->GetBaseTempData((Thermal::TempUnit_E)stMeasureParam.TempUnit, (Thermal::GainMode_E)stMeasureParam.GainMode);
            const BaseDistanceData_S &stBaseDisData = ThermalManage::Instance()->GetBaseDistanceData((Thermal::DistanceUnit_E)stMeasureParam.DistanceUnit);

            rs_memset_s(&stMeasureParam.RuleInfo[s32RuleId], sizeof(stMeasureParam.RuleInfo[s32RuleId]), 0,
                        sizeof(stMeasureParam.RuleInfo[s32RuleId]));
            stMeasureParam.RuleInfo[s32RuleId].ReflectiveTemp = round(stBaseTempData.fDefReflectionTemp * 100);
            stMeasureParam.RuleInfo[s32RuleId].AlarmTemp = round(stBaseTempData.fDefMeasureAlarmTemp * 100);
            stMeasureParam.RuleInfo[s32RuleId].RuleSwitch = 0;
            stMeasureParam.RuleInfo[s32RuleId].Emissivity = 98;
            stMeasureParam.RuleInfo[s32RuleId].Distance = stBaseDisData.fDefMeasureDis * 100;
            stMeasureParam.RuleInfo[s32RuleId].AlarmRule = 4;
            stMeasureParam.RuleInfo[s32RuleId].DurationTime = 3;
            stMeasureParam.RuleInfo[s32RuleId].ToleranceTemp = 300;
            rs_sprintf_s(stMeasureParam.RuleInfo[s32RuleId].RuleName, sizeof(stMeasureParam.RuleInfo[s32RuleId].RuleName), "%d", s32RuleId + 1);
            for (int j = 0; j < 8; j++)
            {
                stMeasureParam.RuleInfo[s32RuleId].RulePos[j].x = -1;
                stMeasureParam.RuleInfo[s32RuleId].RulePos[j].y = -1;
            }

            if (memcmp(&stMeasureParam, &stMeasureParamBp, sizeof(stMeasureParam)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MEASURE, stMeasureParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MEASURE, &stMeasureParamBp, &stMeasureParam);
            }
        }
        else if (type == ACTION_DELETE)
        {
            IpcSysJsonPara::MeasureParam_t stMeasureParam, stMeasureParamBp;
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MEASURE, stMeasureParam);
            rs_memcpy_s(&stMeasureParamBp, sizeof(stMeasureParamBp), &stMeasureParam, sizeof(stMeasureParam));

            ApiArrayNode ndId("DeleteId", 1, MAX_MEASUREMENT_RULE_NUM);
            ApiRangeNode<int> ndIdItem("", 1, MAX_MEASUREMENT_RULE_NUM);
            list<int> lstId;
            if (rep.FindMember(ndId, ndIdItem, lstId))
            {
                for (BOOST_AUTO(ptr, lstId.begin()); ptr != lstId.end(); ptr++)
                {
                    stMeasureParam.RuleInfo[*ptr - 1].RuleSwitch = 0xff;
                }
            }

            if (rep.HasInValidMember())
            {
                CDEBUG(DBG_COLOR_RED, "The request data error!");
                return rep.SetRespond(0, "The request data error!");
            }

            if (memcmp(&stMeasureParam, &stMeasureParamBp, sizeof(stMeasureParam)))
            {
                SET_JSON_PARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_ALARM_MEASURE, stMeasureParam, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_ALARM_MEASURE, &stMeasureParamBp, &stMeasureParam);
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeMeasurementRulesConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_RULES);
    }

    void action_getMeasurementRulesConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_RULES);
    }

    void action_setMeasurementRulesConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_RULES);
    }

    void action_addMeasurementRulesConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_ADD, AST_RULES);
    }

    void action_deleteMeasurementRulesConfig(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_DELETE, AST_RULES);
    }

    void action_PreviewMeasurementTempByPosConfig(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);

        ApiRangeNode<string> ndTempStr("temp_str", 0, 48);
        ApiRangeNode<int> ndShowTime("show_time", 1, 60); 
        ApiArrayNode ndFontColor("font_color", 0, 2);     
        ApiArrayNode ndBgColor("bg_color", 0, 2);         
        ApiRangeNode<int> ndPosX("x", 0, 704);
        ApiRangeNode<int> ndPosY("y", 0, 576);

        bool bFind = false;
        std::string Transfer;
        char TempStrArr[48] = {0};
        int nValue = 0, s32Chn = 0;
        int pos_x = 0, pos_y = 0;

        if ((!rep.FindMember(ndChannel, s32Chn)) ||
            (s32Chn < 0) || (s32Chn >= MAX_CHN_NUM))
        {
            return rep.SetRespond(0, "The requested channel number error!");
        }

        if (type == ACTION_GET)
        {
            const IpcSysJsonPara::MeasureParam_t *pstMeasureParam = NULL;
            GetStructPtrM(pstMeasureParam, IpcSysJsonPara::MeasureParam_t, IpcSysJsonPara::TYPE_ALARM_MEASURE);

            if (rep.FindMember(ndPosX, nValue))
            {
                pos_x = nValue;
            }
            else
            {
                return rep.SetRespond(0, "The request x error!");
            }

            if (rep.FindMember(ndPosY, nValue))
            {
                pos_y = nValue;
            }
            else
            {
                return rep.SetRespond(0, "The request y error!");
            }

            Rect_t stRect_in = {pos_x, pos_y, 0, 0};
            Rect_t stRect_out = {0};
            ExchangleRect(s32Chn, stRect_in, stRect_out, RS_FALSE, RS_TRUE);

            uint16_t point_x = (float)stRect_out.X / 704;
            uint16_t point_y = (float)stRect_out.Y / 576;

            
            float fPointValue = ThermalManage::Instance()->GetSpotMeasureTemp((float)stRect_out.X / 704, (float)stRect_out.Y / 576);
            switch (pstMeasureParam->TempUnit)
            {
            case 0:
                rs_sprintf_s(TempStrArr, 48, "%0.2f℃", fPointValue);
                Transfer.clear();
                Transfer = TempStrArr;
                break;
            case 1:
                rs_sprintf_s(TempStrArr, 48, "%0.2f℉", fPointValue);
                Transfer.clear();
                Transfer = TempStrArr;
                break;
            case 2:
                rs_sprintf_s(TempStrArr, 48, "%0.2fK", fPointValue);
                Transfer.clear();
                Transfer = TempStrArr;
                break;
            }

            rep.AddMember(ndChannel, s32Chn);
            rep.AddMember(ndPosX, pos_x);
            rep.AddMember(ndPosY, pos_y);
            rep.AddMember(ndTempStr, Transfer);
        }

        return rep.SetRespond(1);
    }

    void action_getPreviewMeasurementTempByPos(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_MesureTempByPos);
    }

    void action_ThermalFuncSchdule(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);

        if (!rep.IsValid(user_name))
        {
            return;
        }

        if (ACTION_SET == type && !UserManage::judgeAuthority(atoi(user_name.c_str()), UserManage::UA_Param))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        int nValue = 0;

        ApiFixedNode<string, MAX_CHN_NUM> ndChannel("channel");
        initChannelNode(ndChannel, 0, MAX_CHN_NUM);
        ApiObjectNode ndChannelInfo("channel_info");
        vector<ApiObjectNode> vcNdChannel;
        initChannelNode(vcNdChannel, 0, MAX_CHN_NUM);
        ApiRangeNode<int> ndMaxChannel("channel_max", 1, MAX_CHN_NUM);
        ApiFixedNode<string, 2> ndStatus("status", list_of("Offline")("Online"), false, 0);
        ApiArrayNode ndCategory("category", 0, 5);
        ApiObjectNode ndCategoryItem("");
        ApiNode<bool> ndAISchedule("AI_Schedule");
        ApiArrayNode ndWeek("week", 7, 7);
        ApiObjectNode ndWeekItem("");
        ApiFixedNode<string, 7> ndDay("day", list_of("Sun")("Mon")("Tue")("Wed")("Thu")("Fri")("Sat"), false, 0);
        ApiArrayNode ndTime("time", 48, 48);
        ApiFixedNode<int, 2> ndTimeItem("", list_of(0)(1), false, 0);
        ApiFixedNode<string, 15> ndType("schedule_type");
        ndType.AddValue("tfdt", IpcSysJsonPara::JST_FUN_FIRE);
        ndType.AddValue("tms", IpcSysJsonPara::JST_FUN_MEASURE);

        if (type == ACTION_RANGE)
        {
            rep.AddMember(ndMaxChannel, MAX_CHN_NUM - MAX_OPTICAL_CHN_NUM);
            for (int s32ThermalChn = MAX_OPTICAL_CHN_NUM; s32ThermalChn < MAX_CHN_NUM; s32ThermalChn++)
            {
                bool bFind = false;
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value &retValue = rep.AddMemberRange(ndChannelInfo);
                    if (retValue != rep.GetData())
                    {
                        pChannelInfo = &retValue;
                    }
                }

                hl::json::Value &channelItem = rep.AddItemsMemberRange(vcNdChannel[s32ThermalChn], pChannelInfo);
                rep.AddItemsMemberRange(ndStatus, &channelItem, "Only offline channel has this variable.", "", AutoReply::MODE_R);

                hl::json::Value &category = rep.AddItemsMemberRange(ndCategory, &channelItem);
                hl::json::Value &categoryItem = rep.AddItemsMemberRange(ndCategoryItem, &category);
                rep.AddItemsMemberRange(ndAISchedule, &channelItem);
                rep.AddMemberRange(ndType, &categoryItem);
                hl::json::Value &week = rep.AddMemberRange(ndWeek, &categoryItem);
                hl::json::Value &weekItem = rep.AddItemsMemberRange(ndWeekItem, &week);
                rep.AddMemberRange(ndDay, &weekItem);

                hl::json::Value &time = rep.AddMemberRange(ndTime, &weekItem);
                rep.AddItemsMemberRange(ndTimeItem, &time);
            }
        }
        else if (type == ACTION_GET)
        {
            const IpcSysJsonPara::AIFuncSchedParam_t *pstAIFuncSchedParam = NULL;
            GetStructPtrM(pstAIFuncSchedParam, IpcSysJsonPara::AIFuncSchedParam_t, IpcSysJsonPara::TYPE_AIFUNC_SCHEDULE);

            for (int s32ThermalChn = MAX_OPTICAL_CHN_NUM; s32ThermalChn < MAX_CHN_NUM; s32ThermalChn++)
            {
                bool bFind = false;
                hl::json::Value *pChannelInfo = &(rep.FindRespondMember(ndChannelInfo, bFind));
                if (!bFind)
                {
                    hl::json::Value objChannelInfo(hl::json::kObjectType);
                    hl::json::Value &retValue = rep.AddMember(ndChannelInfo, objChannelInfo);
                    if (retValue != rep.GetData())
                    {
                        pChannelInfo = &retValue;
                    }
                }

                hl::json::Value objChannel(hl::json::kObjectType);
                hl::json::Value arrMode(hl::json::kArrayType);

                int s32ScheduleType = 0;
                for (int n = 0; n != ndType.GetUseCount(); n++)
                {
                    hl::json::Value objMode(hl::json::kObjectType);
                    if (ndType.GetSrcValueByIndex(n, s32ScheduleType))
                    {
                        unsigned char u8Schedule[8][48]{};
                        pIpcJParmManage().GetScheduleParameter(s32ScheduleType, u8Schedule, s32ThermalChn);

                        hl::json::Value DayArray(hl::json::kArrayType);
                        for (int i = 0; i != 7; i++)
                        {
                            hl::json::Value objDay(hl::json::kObjectType);
                            rep.AddMember(ndDay, i, &objDay);

                            hl::json::Value DataArray(hl::json::kArrayType);
                            for (int j = 0; j < 48; j++)
                            {
                                rep.AddMember(ndTimeItem, u8Schedule[i][j], &DataArray);
                            }

                            rep.AddMember(ndTime, DataArray, &objDay);
                            rep.AddMember(ndWeekItem, objDay, &DayArray);
                        }

                        rep.AddMember(ndType, s32ScheduleType, &objMode);
                        rep.AddMember(ndWeek, DayArray, &objMode);
                        rep.AddMember(ndCategoryItem, objMode, &arrMode);
                    }
                }

                rep.AddMember(ndAISchedule, pstAIFuncSchedParam[s32ThermalChn].ThermalSwitch, &objChannel);
                rep.AddMember(ndCategory, arrMode, &objChannel);
                rep.AddMember(vcNdChannel[s32ThermalChn], objChannel, pChannelInfo);
            }
        }
        else if (type == ACTION_SET)
        {
            IpcSysJsonPara::AIFuncSchedParam_t stAIFuncSchedParam[MAX_CHN_NUM], stAIFuncSchedParamBp[MAX_CHN_NUM];
            GetStructParam(pIpcJParmManage(), IpcSysJsonPara::TYPE_AIFUNC_SCHEDULE, stAIFuncSchedParam);
            rs_memcpy_s(stAIFuncSchedParamBp, sizeof(stAIFuncSchedParamBp), stAIFuncSchedParam, sizeof(stAIFuncSchedParam));

            unsigned int u32ChnParamBit = 0;

            for (int s32ThermalChn = MAX_OPTICAL_CHN_NUM; s32ThermalChn < MAX_CHN_NUM; s32ThermalChn++)
            {
                bool bFind = false;
                const hl::json::Value &objChannelInfo = rep.FindMember(ndChannelInfo, bFind);
                if (bFind && objChannelInfo.IsObject())
                {
                    const hl::json::Value &objChannel = rep.FindMember(vcNdChannel[s32ThermalChn], bFind, &objChannelInfo);
                    if (bFind && objChannel.IsObject())
                    {
                        SET_BIT_UNINT(&u32ChnParamBit, s32ThermalChn);
                        const hl::json::Value &categoryArray = rep.FindMember(ndCategory, bFind, &objChannel);

                        if (bFind && categoryArray.IsArray())
                        {
                            for (unsigned int k = 0; k < categoryArray.Size(); ++k)
                            {
                                const hl::json::Value &objCategory = categoryArray[k];
                                const hl::json::Value &weekArray = rep.FindMember(ndWeek, bFind, &objCategory);
                                int s32ScheduleType = 0;
                                std::string str;

                                if (rep.FindMember(ndType, str, &objCategory))
                                {
                                    ndType.GetSrcValue(str, s32ScheduleType);
                                    if (bFind && weekArray.IsArray() && (7 == weekArray.Size()))
                                    {
                                        unsigned char u8Schedule[8][48]{};

                                        for (unsigned int w = 0; w < weekArray.Size(); ++w)
                                        {
                                            const hl::json::Value &objDay = weekArray[w];
                                            int dw = 0;
                                            rep.FindMember(ndDay, dw, &objDay);

                                            list<int> lstTime;
                                            int t = 0;

                                            if (rep.FindMember(ndTime, ndTimeItem, lstTime, &objDay))
                                            {
                                                for (BOOST_AUTO(ptr, lstTime.begin()); ptr != lstTime.end(); ptr++)
                                                {
                                                    u8Schedule[dw][t] = *ptr;
                                                    t++;
                                                }
                                            }
                                        }

                                        pIpcJParmManage().SetScheduleParameter(s32ScheduleType, u8Schedule, s32ThermalChn);
                                    }
                                }
                            }
                        }

                        if (rep.FindMember(ndAISchedule, nValue, &objChannel))
                        {
                            stAIFuncSchedParam[s32ThermalChn].ThermalSwitch = nValue;
                        }
                    }
                }

                if (rep.HasInValidMember())
                {
                    return rep.SetRespond(0, "The request data error!");
                }
            }

            if (memcmp(stAIFuncSchedParam, stAIFuncSchedParamBp, sizeof(stAIFuncSchedParam)))
            {
                SET_JSON_CHNPARAME(pIpcJParmManage(), IpcSysJsonPara::TYPE_AIFUNC_SCHEDULE, stAIFuncSchedParam, u32ChnParamBit, true);
                RsApplyParams::Instance()->ApplyParams(IpcSysJsonPara::TYPE_AIFUNC_SCHEDULE, stAIFuncSchedParamBp, stAIFuncSchedParam, u32ChnParamBit);
            }
        }

        return rep.SetRespond(1);
    }

    void action_rangeThermalFuncSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_RANGE, AST_TFuncSchedule);
    }

    void action_getThermalFuncSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_GET, AST_TFuncSchedule);
    }

    void action_setThermalFuncSchedules(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        postWebEvent(info, handle, ACTION_SET, AST_TFuncSchedule);
    }

    void action_ThermalCalibration(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle, int type)
    {
        HTTP_API_CALL_DBG
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                return reqDataParseFailed(handle);
            }
            v = &d;
        }
        AutoReply rep(*v, handle);

        
#ifdef __PLATFORM_MTK_SSC379G__
        if (false == ThermalManage::Instance()->IsModuleOk())
        {
            CDEBUG(DBG_COLOR_RED, "Module is not ok");
            return rep.SetRespond(0, "Module is not ok", "part_failed");
        }
#endif

        if (type == ACTION_GET)
        {
            ApiFixedNode<string, 3> ndResult("calibration_status", list_of("Calibrating")("First_Step_Finish")("All_Finish"), false, 0);

            int s32CurResult = 0;
            static int s32LastResult = 0xFFFFFFFF;
            struct timespec stStartTime = {};
            clock_gettime(CLOCK_MONOTONIC, &stStartTime);

            while (1)
            {
                
                s32CurResult = ThermalManage::Instance()->GetCalibResult();
                if (s32CurResult != s32LastResult)
                {
                    s32LastResult = s32CurResult;
                    break;
                }

                struct timespec stCurTime = {};
                clock_gettime(CLOCK_MONOTONIC, &stCurTime);
                if (stCurTime.tv_sec - stStartTime.tv_sec >= 8)
                {
                    break;
                }

                sleep(1);
            }

            if (s32CurResult < 0)
            {
                return rep.SetRespond(0, "Calibrate failed");
            }
            else
            {
                rep.AddMember(ndResult, s32CurResult);
            }
        }
        else if (type == ACTION_SET)
        {
            bool bFind = false;
            int nValue = 0;
            double dValue = 0;
            ApiArrayNode ndCalArray("calibration", 0, 1);
            ApiObjectNode ndCalItem("");
            ApiFixedNode<string, 1> ndCalType("calibration_type", list_of("calibration_thermography_blackbody"), false, 0);
            ApiObjectNode ndCalData("calibration_data");
            ApiFixedNode<string, 4> ndOptType("opt_type", list_of("hGainPotCalib")("lGainPotCalib")("TwopointCalib")("OnepointCalib"), false, 0);
            ApiObjectNode ndCalPointType("point_type");
            ApiFixedNode<string, 2> ndPointType("gain_type", list_of("lGain")("hGain"), list_of(Thermal::LOW_GAIN_E)(Thermal::HIGH_GAIN_E));
            ApiRangeNode<double> ndLowTemp("low_temperature", -250.0, 250.0);
            ApiRangeNode<double> ndHighTemp("high_temperature", -250.0, 250.0);

            const hl::json::Value &categoryArray = rep.FindMember(ndCalArray, bFind);
            if (bFind && categoryArray.IsArray())
            {
                for (unsigned int k = 0; k < categoryArray.Size(); k++)
                {
                    const hl::json::Value &objCategory = categoryArray[k];
                    if (!objCategory.IsObject())
                    {
                        return rep.SetRespond(0, "The request data error!");
                    }

                    if (rep.FindMember(ndCalType, nValue, &objCategory))
                    {
                        const hl::json::Value &calDataObj = rep.FindMember(ndCalData, bFind, &objCategory);
                        if (bFind && calDataObj.IsObject())
                        {
                            if (rep.FindMember(ndOptType, nValue, &calDataObj))
                            {
                                if ((nValue == 0) || (nValue == 1)) 
                                {
                                    if (false == ThermalManage::Instance()->CalibrateGG())
                                    {
                                        CDEBUG(DBG_COLOR_RED, "CalibrateGG failed");
                                        return rep.SetRespond(0, "CalibrateGG failed");
                                    }
                                }
                                else if (nValue == 2) 
                                {
                                    int s32GainMode = 0;
                                    const hl::json::Value &calPointTypeObj = rep.FindMember(ndCalPointType, bFind, &calDataObj);
                                    if (bFind && calPointTypeObj.IsObject() && rep.FindMember(ndPointType, s32GainMode, &calPointTypeObj))
                                    {
                                        float fLowTemp = 0, fHighTemp = 0;

                                        if (rep.FindMember(ndLowTemp, dValue, &calDataObj))
                                        {
                                            fLowTemp = dValue;
                                        }
                                        else if (s32GainMode == Thermal::LOW_GAIN_E)
                                        {
                                            fLowTemp = 100;
                                        }
                                        else if (s32GainMode == Thermal::HIGH_GAIN_E)
                                        {
                                            fLowTemp = 10;
                                        }

                                        if (rep.FindMember(ndHighTemp, dValue, &calDataObj))
                                        {
                                            fHighTemp = dValue;
                                        }
                                        else if (s32GainMode == Thermal::LOW_GAIN_E)
                                        {
                                            fHighTemp = 400;
                                        }
                                        else if (s32GainMode == Thermal::HIGH_GAIN_E)
                                        {
                                            fHighTemp = 120;
                                        }

                                        if (false == ThermalManage::Instance()->MeasureCalibration((Thermal::GainMode_E)s32GainMode, fLowTemp, fHighTemp))
                                        {
                                            CDEBUG(DBG_COLOR_RED, "MeasureCalibration failed");
                                            return rep.SetRespond(0, "MeasureCalibration failed");
                                        }
                                    }
                                }
                                else if (nValue == 3) 
                                {
                                    return rep.SetRespond(0, "The request data error!");
                                }
                            }
                        }
                    }
                    else
                    {
                        return rep.SetRespond(0, "The request data error!");
                    }
                }
            }
        }

        return rep.SetRespond(1);
    }

#ifdef __PLATFORM_MTK_SSC379G__
    void action_ThermalCfgFile(const hl::json::Value &v, const web::reply_handle_type &handle, const std::string &user_name, const std::string &remoteip, const std::string &head, ACTION_TYPE type)
    {
        HTTP_API_CALL_DBG
        AutoReply rep(v, handle, user_name, remoteip);
        if (ACTION_SET == type && !UserManage::checkAdminUser(user_name.c_str()))
        {
            return rep.SetRespond(0, "No permission!", "no_permission");
        }

        std::string sTransfer;
        ApiRangeNode<string> ndSysId("sys_id", 0, 127);
        ApiRangeNode<string> ndFileName("file_name", 0, 1024);
        ApiRangeNode<string> ndFileData("file_data", 0, 512 * 1024);

        if (type == ACTION_GET)
        {
            sTransfer = Thermal::GetSysId();
            rep.AddMember(ndSysId, sTransfer);
        }
        else if (type == ACTION_SET)
        {
            std::string sFileName;

            if (!rep.FindMember(ndFileName, sFileName))
            {
                return rep.SetRespond(0, "The request data error!");
            }

            if (rep.FindMember(ndFileData, sTransfer))
            {
                if (false == ThermalManage::Instance()->SaveCfgFileToFlash(sFileName, sTransfer))
                {
                    return rep.SetRespond(0, "SaveCfgFileToFlash failed");
                }
            }
            else
            {
                return rep.SetRespond(0, "The request data error!");
            }
        }

        return rep.SetRespond(1);
    }

    void action_getThermalCfgFile(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                return reqDataParseFailed(handle);
            }

            v = &d;
        }

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        std::string head = info->req.get_header_value("x-burn-token");
        action_ThermalCfgFile(*v, handle, user_name, remoteip, head, ACTION_GET);
    }

    void action_setThermalCfgFile(const boost::shared_ptr<web::api_req_info> &info, const web::reply_handle_type &handle)
    {
        const hl::json::Value *v = &hl::json::null_value();
        hl::json::document d;
        if (info->body.size())
        {
            if (d.Parse((char *)info->body.data(), info->body.size()).HasParseError())
            {
                return reqDataParseFailed(handle);
            }

            v = &d;
        }

        std::string user_name = info->user;
        std::string remoteip = info->remote_ip;
        std::string head = info->req.get_header_value("x-burn-token");
        action_ThermalCfgFile(*v, handle, user_name, remoteip, head, ACTION_SET);
    }
#endif
}

#endif
